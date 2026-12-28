/*--------------------------------------------------------------------------*/
/*-------------------- File engineered_persistence.cpp ---------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * Tests of the persistence of Persistence.h, beyond the book: the format
 * (its header, its trailer, its checksum), the rejection of a file that
 * is not of ADS, of another structure, truncated or corrupted, with the
 * message that says which; the payload in either byte order, read on a
 * machine of the other one by swapping its numbers; the mapped files,
 * whose arrays are views over the mapping, opened with no copy, copied on
 * a copy of the structure and never written back to the file; and the
 * round trip, by a buffer, a stream, a file and a mapping, of every
 * persistent structure: the succinct ones, the indexes of texts and the
 * learned ones, the filters, the sketches of streams, the perfect hash
 * functions, and the graphs and the matrices in CSR form; the blocks of
 * fields of several widths, swapped each in its width, and the files of
 * their old version; a file replaced by store() only once complete, the
 * old one left by a failure and still read through a mapping of it; the
 * floats of a file in their range; the arrays of items that take no byte.
 * With
 * `ADS_WITH_CEREAL`, the same
 * structures in the archives of cereal, and a `BitVector` in the layout of
 * the `bit_vector` of sdsl-lite. At the level 3 of the contracts.
 *
 * \author Donato Meoli \n
 *         Dipartimento di Informatica \n
 *         Università di Pisa \n
 *
 * \copyright &copy; by Donato Meoli
 */
/*--------------------------------------------------------------------------*/
/*------------------------------ INCLUDES ----------------------------------*/
/*--------------------------------------------------------------------------*/

#include "ADSTest.h"

#include "ADS/compression/FMIndex.h"
#include "ADS/compression/HuffmanFMIndex.h"
#include "ADS/compression/MoveRIndex.h"
#include "ADS/compression/RIndex.h"
#include "ADS/external/Persistence.h"
#include "ADS/external/RecordFile.h"
#include "ADS/graph/StaticGraph.h"
#include "ADS/numeric/CsrMatrix.h"
#include "ADS/search/CompressedPGMIndex.h"
#include "ADS/search/PGMIndex.h"
#include "ADS/succinct/BPTree.h"
#include "ADS/succinct/BVGraph.h"
#include "ADS/succinct/BalancedParentheses.h"
#include "ADS/succinct/BitVector.h"
#include "ADS/succinct/CompactRankSelect.h"
#include "ADS/succinct/EliasFano.h"
#include "ADS/succinct/EliasFanoGraph.h"
#include "ADS/succinct/HuffmanWaveletTree.h"
#include "ADS/succinct/InterleavedRankSelect.h"
#include "ADS/succinct/JacobsonTree.h"
#include "ADS/succinct/K2Tree.h"
#include "ADS/succinct/LAVector.h"
#include "ADS/succinct/LoudsTree.h"
#include "ADS/succinct/MoveStructure.h"
#include "ADS/succinct/PackedArray.h"
#include "ADS/succinct/PartitionedEliasFano.h"
#include "ADS/succinct/RRRBitVector.h"
#include "ADS/succinct/RankSelect.h"
#include "ADS/succinct/SelectDirectory.h"
#include "ADS/succinct/TinyRankSelect.h"
#include "ADS/succinct/WaveletMatrix.h"
#include "ADS/dictionary/ConsensusRecSplit.h"
#include "ADS/dictionary/FingerprintPerfectHash.h"
#include "ADS/dictionary/MinimalPerfectHash.h"
#include "ADS/dictionary/PerfectHashing.h"
#include "ADS/dictionary/PtrHash.h"
#include "ADS/dictionary/RecSplit.h"
#include "ADS/set/BinaryFuseFilter.h"
#include "ADS/set/BlockedBloomFilter.h"
#include "ADS/set/BloomFilter.h"
#include "ADS/set/BloomVariants.h"
#include "ADS/set/CountMinSketch.h"
#include "ADS/set/CountingQuotientFilter.h"
#include "ADS/set/CuckooFilter.h"
#include "ADS/set/GrafiteFilter.h"
#include "ADS/set/MementoFilter.h"
#include "ADS/set/MinHashSketch.h"
#include "ADS/set/PrefixFilter.h"
#include "ADS/set/RibbonFilter.h"
#include "ADS/set/UltraLogLog.h"
#include "ADS/set/VectorQuotientFilter.h"

#if defined( ADS_WITH_CEREAL )
 #include "ADS/interop/cereal/Cereal.h"

 #include <cereal/archives/binary.hpp>
 #include <cereal/archives/json.hpp>
 #include <cereal/archives/portable_binary.hpp>
 #if defined( ADS_WITH_SDSL )
  #include <sdsl/int_vector.hpp>
 #endif
#endif

#include <algorithm>
#include <bit>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <limits>
#include <random>
#include <span>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <tuple>
#include <utility>
#include <vector>

/*--------------------------------------------------------------------------*/
/*------------------------------- USING ------------------------------------*/
/*--------------------------------------------------------------------------*/

using namespace ADS;

namespace
{

/// the bytes \f$ b \f$ written to the file \f$ p \f$
void spill( const std::filesystem::path & p , std::span< const std::byte > b )
{
 std::ofstream out( p , std::ios::binary | std::ios::trunc );
 out.write( reinterpret_cast< const char * >( b.data() ) ,
	    std::streamsize( b.size() ) );
 }

/// the message of the PersistError that \f$ f \f$ throws, empty if none
template< class F >
std::string message( F && f )
{
 try {
  f();
  }
 catch( const PersistError & e ) {
  return( e.what() );
  }
 return( "" );
 }

/// \f$ x \f$ written and read back by a buffer, a stream, a file and a
/// mapping, in both byte orders, each copy the same as \f$ x \f$ by
/// \f$ \mathit{same} \f$; its bytes corrupted, truncated, or given to
/// another structure \f$ O \f$, rejected
template< class T , class O = BitVector , class S >
void roundTrip( const T & x , S && same )
{
 for( const ByteOrder o : { ByteOrder::little , ByteOrder::big } ) {
  const auto b = store( x , o );
  CHECK( same( x , restore< T >( std::span< const std::byte >( b ) ) ) );
  std::stringstream s;
  store( x , s , o );
  CHECK( same( x , restore< T >( s ) ) );
  }
 TempDirectory d;
 const auto p = d.path() / "x.ads";
 store( x , p );
 CHECK( same( x , restore< T >( p ) ) );
 {
  const T m = restoreMapped< T >( p );
  CHECK( same( x , m ) );
  const T c = m;  // a copy, on new memory
  CHECK( same( x , c ) );
  }
 CHECK( same( x , restoreMapped< T >( p , true ) ) );
 store( x , p ,
	ByteOrder::big == ByteOrder::native ? ByteOrder::little
					    : ByteOrder::big );
 CHECK( same( x , restoreMapped< T >( p , true ) ) );  // copied, swapped
 // a byte of the payload changed, the last byte cut, half of the file cut
 const auto b = store( x );
 auto bad = b;
 bad[ 128 + ( b.size() - 160 ) / 2 ] ^= std::byte( 0x10 );
 CHECK( message( [ & ] {
	 ( void )restore< T >( std::span< const std::byte >( bad ) );
	 } )
	  .find( "checksum" ) != std::string::npos );
 spill( p , bad );  // a stream finds the checksum at its end, or before
		   // a member that the change makes wrong
 CHECK( ! message( [ & ] { ( void )restore< T >( p ); } ).empty() );
 CHECK( message( [ & ] { ( void )restoreMapped< T >( p , true ); } )
	  .find( "checksum" ) != std::string::npos );
 for( const std::size_t cut :
      { b.size() - 1 , b.size() / 2 , std::size_t( 100 ) } ) {
  const std::span< const std::byte > t( b.data() , cut );
  CHECK( message( [ & ] { ( void )restore< T >( t ); } ).find( "truncated" ) !=
	 std::string::npos );
  spill( p , t );
  CHECK( message( [ & ] { ( void )restoreMapped< T >( p ); } )
	   .find( "truncated" ) != std::string::npos );
  CHECK( ! message( [ & ] { ( void )restore< T >( p ); } ).empty() );
  std::stringstream s(
    std::string( reinterpret_cast< const char * >( t.data() ) , t.size() ) );
  CHECK( ! message( [ & ] { ( void )restore< T >( s ); } ).empty() );
  }
 if constexpr( ! std::is_same_v< T , O > )
  CHECK( message( [ & ] {
	  ( void )restore< O >( std::span< const std::byte >( b ) );
	  } )
	   .find( "it holds a " ) != std::string::npos );
 }

/// \f$ n \f$ random bits, each 1 with probability \f$ 1 / k \f$
BitVector randomBits( std::size_t n , unsigned k , std::uint64_t seed )
{
 std::mt19937_64 g( seed );
 BitVector b;
 for( std::size_t i = 0 ; i < n ; ++i )
  b.push_back( g() % k == 0 );
 return( b );
 }

/// \f$ n \f$ sorted random integers below \f$ u \f$
std::vector< std::uint64_t > sortedRandom( std::size_t n , std::uint64_t u ,
					   std::uint64_t seed )
{
 std::mt19937_64 g( seed );
 std::vector< std::uint64_t > x( n );
 for( auto & v : x )
  v = g() % u;
 std::sort( x.begin() , x.end() );
 return( x );
 }

/// whether two structures of bits answer the same ranks and selects
template< class R >
bool sameRanks( const R & a , const R & b )
{
 if( ( a.size() != b.size() ) || ( a.ones() != b.ones() ) )
  return( false );
 for( std::size_t i = 0 ; i <= a.size() ; i += 37 )
  if( a.rank1( i ) != b.rank1( i ) )
   return( false );
 for( std::size_t k = 1 ; k <= a.ones() ; k += 29 )
  if( a.select1( k ) != b.select1( k ) )
   return( false );
 for( std::size_t k = 1 ; k <= a.size() - a.ones() ; k += 29 )
  if( a.select0( k ) != b.select0( k ) )
   return( false );
 return( true );
 }

/// whether two sequences have the same items by `[]`
const auto sameItems = []( const auto & a , const auto & b )
{
 if( a.size() != b.size() )
  return( false );
 for( std::size_t i = 0 ; i < a.size() ; ++i )
  if( a[ i ] != b[ i ] )
   return( false );
 return( true );
 };

/// a random text of \f$ n \f$ characters of an alphabet of \f$ s \f$
std::string randomText( std::size_t n , unsigned s , std::uint64_t seed )
{
 std::mt19937_64 g( seed );
 std::string t( n , 'a' );
 for( auto & c : t )
  c = char( 'a' + g() % s );
 return( t );
 }

/// a random tree of \f$ n \f$ nodes, by the lists of the children
std::vector< std::vector< std::size_t > > randomTree( std::size_t n ,
						      std::uint64_t seed )
{
 std::mt19937_64 g( seed );
 std::vector< std::vector< std::size_t > > c( n );
 for( std::size_t v = 1 ; v < n ; ++v )
  c[ g() % v ].push_back( v );
 return( c );
 }


/// a BinaryFuseFilter of 8 bits of the 64 keys of a std::mt19937_64 of the
/// seed 71, in a file of the version 1, little-endian, as the release
/// 0.1.0 writes it
constexpr unsigned char kFuseVersion1[] = {
 0x89 , 0x41 , 0x44 , 0x53 , 0x0D , 0x0A , 0x1A , 0x0A , 0x01 , 0x00 , 0x01 ,
 0x00 , 0x01 ,
 0x00 , 0x00 , 0x00 , 0x1A , 0x3C , 0x41 , 0x5F , 0x56 , 0x58 , 0x5C , 0x12 ,
 0x10 , 0x00 ,
 0x00 , 0x00 , 0x42 , 0x69 , 0x6E , 0x61 , 0x72 , 0x79 , 0x46 , 0x75 , 0x73 ,
 0x65 , 0x46 ,
 0x69 , 0x6C , 0x74 , 0x65 , 0x72 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 ,
 0x00 , 0x00 ,
 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 ,
 0x00 , 0x00 ,
 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 ,
 0x00 , 0x00 ,
 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 ,
 0x00 , 0x00 ,
 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 ,
 0x00 , 0x00 ,
 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 ,
 0x00 , 0x00 ,
 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 ,
 0x80 , 0x00 ,
 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x01 , 0x00 , 0x00 , 0x00 , 0x00 ,
 0x00 , 0x00 ,
 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 ,
 0x00 , 0x00 ,
 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 ,
 0x00 , 0x00 ,
 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 ,
 0x00 , 0x00 ,
 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 ,
 0x00 , 0xAB ,
 0x00 , 0x00 , 0x00 , 0x00 , 0x6B , 0x00 , 0x54 , 0x40 , 0x00 , 0x00 , 0x00 ,
 0x00 , 0x00 ,
 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0xD4 , 0x00 , 0x00 ,
 0xE8 , 0xDC ,
 0x00 , 0xBC , 0x68 , 0xE3 , 0x00 , 0x93 , 0x00 , 0x00 , 0x00 , 0xD5 , 0x55 ,
 0x52 , 0x00 ,
 0x00 , 0x2F , 0x26 , 0x00 , 0x98 , 0x9D , 0x00 , 0x00 , 0x00 , 0xEA , 0xC1 ,
 0x00 , 0x1F ,
 0xB3 , 0x38 , 0x00 , 0x00 , 0x00 , 0xAE , 0x28 , 0x00 , 0x00 , 0x00 , 0x02 ,
 0x52 , 0x09 ,
 0xDE , 0xDE , 0xD0 , 0x00 , 0x00 , 0x96 , 0xA5 , 0xBD , 0x00 , 0x40 , 0x0D ,
 0x00 , 0x00 ,
 0x00 , 0x65 , 0x42 , 0x1A , 0x00 , 0x00 , 0xAA , 0x00 , 0x9A , 0x72 , 0x00 ,
 0x00 , 0x49 ,
 0xA7 , 0xA4 , 0x00 , 0x00 , 0x21 , 0xCD , 0xCE , 0x8A , 0x22 , 0x00 , 0xD6 ,
 0xE2 , 0x00 ,
 0x00 , 0xF8 , 0x00 , 0x38 , 0x00 , 0x9A , 0xFA , 0xB0 , 0xD7 , 0xD7 , 0x00 ,
 0x00 , 0x00 ,
 0x00 , 0x00 , 0x23 , 0x00 , 0x0A , 0xC3 , 0x00 , 0x94 , 0x45 , 0x73 , 0x70 ,
 0x03 , 0x2E ,
 0x8A , 0x19 , 0x13 , 0x20 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 ,
 0x40 , 0x00 ,
 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x40 , 0x00 , 0x00 , 0x00 , 0x00 ,
 0x00 , 0x00 ,
 0x00 , 0x01 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 ,
 0x00 , 0x00 ,
 0x00 , 0x00 , 0x00 , 0x00 , 0xF0 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 ,
 0x00 , 0x71 ,
 0x3A , 0xDD , 0x39 , 0xAB , 0x3F , 0x27 , 0x3E , 0x00 , 0x00 , 0x00 , 0x00 ,
 0x00 , 0x00 ,
 0x00 , 0x00 , 0x41 , 0x44 , 0x53 , 0x2D , 0x45 , 0x4E , 0x44 , 0x0A
 };

/// a RibbonFilter of 8 bits of the same keys, in a file of the version 1
constexpr unsigned char kRibbonVersion1[] = {
 0x89 , 0x41 , 0x44 , 0x53 , 0x0D , 0x0A , 0x1A , 0x0A , 0x01 , 0x00 , 0x01 ,
 0x00 , 0x01 ,
 0x00 , 0x00 , 0x00 , 0x1A , 0x3C , 0x41 , 0x5F , 0x56 , 0x58 , 0x5C , 0x12 ,
 0x0C , 0x00 ,
 0x00 , 0x00 , 0x52 , 0x69 , 0x62 , 0x62 , 0x6F , 0x6E , 0x46 , 0x69 , 0x6C ,
 0x74 , 0x65 ,
 0x72 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 ,
 0x00 , 0x00 ,
 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 ,
 0x00 , 0x00 ,
 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 ,
 0x00 , 0x00 ,
 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 ,
 0x00 , 0x00 ,
 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 ,
 0x00 , 0x00 ,
 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 ,
 0x00 , 0x00 ,
 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 ,
 0x03 , 0x00 ,
 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x40 , 0x00 , 0x00 , 0x00 , 0x00 ,
 0x00 , 0x00 ,
 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 ,
 0x00 , 0x00 ,
 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 ,
 0x00 , 0x00 ,
 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 ,
 0x00 , 0x00 ,
 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0xF6 ,
 0xE1 , 0xAB ,
 0xB3 , 0x25 , 0x38 , 0xA4 , 0xDD , 0x60 , 0xD9 , 0xCC , 0x15 , 0x37 , 0xC2 ,
 0xE2 , 0xCA ,
 0xA4 , 0x87 , 0xE0 , 0xC9 , 0xA5 , 0xC4 , 0x68 , 0x3A , 0x90 , 0xE2 , 0x00 ,
 0xC7 , 0xB2 ,
 0x89 , 0x32 , 0x6D , 0x2C , 0x4F , 0xEE , 0xFF , 0x30 , 0x43 , 0x48 , 0x42 ,
 0x44 , 0x5A ,
 0x11 , 0x90 , 0x71 , 0xCE , 0xBD , 0x20 , 0x74 , 0x52 , 0x10 , 0x0B , 0x86 ,
 0xB6 , 0x5D ,
 0xB3 , 0xAC , 0x60 , 0x00 , 0x83 , 0x91 , 0xF0 , 0x0F , 0x7F , 0xB4 , 0xAB ,
 0xAA , 0xAA ,
 0xAA , 0xAA , 0xAA , 0xAA , 0xAD , 0xCC , 0xCC , 0xCC , 0xCC , 0xCC , 0xCC ,
 0xCC , 0xA6 ,
 0xF8 , 0xF0 , 0xF0 , 0xF0 , 0xF0 , 0xF0 , 0xF0 , 0x40 , 0xFE , 0x00 , 0xFF ,
 0x00 , 0xFF ,
 0x00 , 0xFF , 0x17 , 0x00 , 0xFF , 0xFF , 0x00 , 0x00 , 0xFF , 0xFF , 0x12 ,
 0x08 , 0x00 ,
 0x00 , 0xFF , 0xFF , 0xFF , 0xFF , 0x82 , 0xFF , 0xFF , 0xFF , 0xFF , 0xFF ,
 0xFF , 0xFF ,
 0x44 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 ,
 0x00 , 0x00 ,
 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 ,
 0x00 , 0x00 ,
 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 ,
 0x00 , 0x00 ,
 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 ,
 0x00 , 0x00 ,
 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 ,
 0x00 , 0x00 ,
 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x80 , 0x00 , 0x00 , 0x00 ,
 0x00 , 0x00 ,
 0x00 , 0x00 , 0x45 , 0x73 , 0x70 , 0x03 , 0x2E , 0x8A , 0x19 , 0x13 , 0x40 ,
 0x00 , 0x00 ,
 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x01 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 ,
 0x00 , 0x00 ,
 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x28 , 0x01 , 0x00 ,
 0x00 , 0x00 ,
 0x00 , 0x00 , 0x00 , 0x60 , 0xEF , 0x36 , 0x65 , 0xEB , 0xF6 , 0x3C , 0x23 ,
 0x00 , 0x00 ,
 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x41 , 0x44 , 0x53 , 0x2D , 0x45 ,
 0x4E , 0x44 ,
 0x0A
 };

/// the answers of the two filters of the version 1 to the 10^5 items
/// q 0x9E3779B97F4A7C15, folded, and their number, as the release 0.1.0
/// gives them
constexpr std::uint64_t kFuseVersion1Answers = 13119650926928983129ULL ,
			kRibbonVersion1Answers = 1522152355713341166ULL;
constexpr std::size_t kFuseVersion1Count = 395 , kRibbonVersion1Count = 386;


/// a BlockedBloomFilter, a BinaryFuseFilter and a RecSplit of the 64
/// strings of stringKeys(), of 1 to 316 bytes, in files of the version 1 of
/// the format, little-endian, as the release 0.1.0 writes them, with the
/// hashes of the published key
constexpr unsigned char kBloomStrings1[] = {
 0x89 , 0x41 , 0x44 , 0x53 , 0x0D , 0x0A , 0x1A , 0x0A , 0x01 , 0x00 , 0x01 ,
 0x00 , 0x01 ,
 0x00 , 0x00 , 0x00 , 0x37 , 0x17 , 0x94 , 0x67 , 0x4F , 0xCD , 0xD4 , 0xDB ,
 0x12 , 0x00 ,
 0x00 , 0x00 , 0x42 , 0x6C , 0x6F , 0x63 , 0x6B , 0x65 , 0x64 , 0x42 , 0x6C ,
 0x6F , 0x6F ,
 0x6D , 0x46 , 0x69 , 0x6C , 0x74 , 0x65 , 0x72 , 0x00 , 0x00 , 0x00 , 0x00 ,
 0x00 , 0x00 ,
 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 ,
 0x00 , 0x00 ,
 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 ,
 0x00 , 0x00 ,
 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 ,
 0x00 , 0x00 ,
 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 ,
 0x00 , 0x00 ,
 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 ,
 0x00 , 0x00 ,
 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 ,
 0x03 , 0x00 ,
 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x20 , 0x00 , 0x00 , 0x00 , 0x00 ,
 0x00 , 0x00 ,
 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 ,
 0x00 , 0x00 ,
 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 ,
 0x00 , 0x00 ,
 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 ,
 0x00 , 0x00 ,
 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x28 ,
 0xE9 , 0xF2 ,
 0x5C , 0x1A , 0x4B , 0x89 , 0x1D , 0xC9 , 0x1A , 0xAA , 0x2E , 0x33 , 0x36 ,
 0x34 , 0xE0 ,
 0x27 , 0x50 , 0xC4 , 0x4E , 0x8C , 0xB2 , 0xA9 , 0xBB , 0xA0 , 0xFD , 0x55 ,
 0x22 , 0x4E ,
 0x50 , 0xD5 , 0xC1 , 0xF8 , 0xDA , 0xF1 , 0x0F , 0xED , 0xCF , 0x07 , 0xE2 ,
 0x1A , 0x49 ,
 0x73 , 0x78 , 0x44 , 0xDA , 0xF2 , 0x0C , 0xE6 , 0x83 , 0xC4 , 0x0E , 0x4C ,
 0x4C , 0xAD ,
 0xE9 , 0x3F , 0x49 , 0x62 , 0xF4 , 0xEA , 0xAA , 0x52 , 0x1B , 0x66 , 0x2C ,
 0xBA , 0xB8 ,
 0x7B , 0xC1 , 0xC6 , 0xC1 , 0xB2 , 0x84 , 0x3F , 0xB6 , 0x3A , 0xE5 , 0x02 ,
 0xD4 , 0x59 ,
 0x34 , 0x98 , 0xD7 , 0x8B , 0x17 , 0x38 , 0xF4 , 0xC9 , 0xD1 , 0xB5 , 0x86 ,
 0xF9 , 0xC5 ,
 0x13 , 0xBB , 0x40 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 ,
 0x00 , 0x00 ,
 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0xB0 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 ,
 0x00 , 0x00 ,
 0xF3 , 0x7C , 0xA3 , 0xFC , 0xCA , 0x54 , 0x38 , 0x1C , 0x00 , 0x00 , 0x00 ,
 0x00 , 0x00 ,
 0x00 , 0x00 , 0x00 , 0x41 , 0x44 , 0x53 , 0x2D , 0x45 , 0x4E , 0x44 , 0x0A
 };
constexpr unsigned char kFuseStrings1[] = {
 0x89 , 0x41 , 0x44 , 0x53 , 0x0D , 0x0A , 0x1A , 0x0A , 0x01 , 0x00 , 0x01 ,
 0x00 , 0x02 ,
 0x00 , 0x00 , 0x00 , 0xF4 , 0x66 , 0xA5 , 0x2D , 0x3D , 0x73 , 0x81 , 0xE3 ,
 0x10 , 0x00 ,
 0x00 , 0x00 , 0x42 , 0x69 , 0x6E , 0x61 , 0x72 , 0x79 , 0x46 , 0x75 , 0x73 ,
 0x65 , 0x46 ,
 0x69 , 0x6C , 0x74 , 0x65 , 0x72 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 ,
 0x00 , 0x00 ,
 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 ,
 0x00 , 0x00 ,
 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 ,
 0x00 , 0x00 ,
 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 ,
 0x00 , 0x00 ,
 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 ,
 0x00 , 0x00 ,
 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 ,
 0x00 , 0x00 ,
 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 ,
 0x80 , 0x00 ,
 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x01 , 0x00 , 0x00 , 0x00 , 0x00 ,
 0x00 , 0x00 ,
 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 ,
 0x00 , 0x00 ,
 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 ,
 0x00 , 0x00 ,
 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 ,
 0x00 , 0x00 ,
 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x46 ,
 0x00 , 0x00 ,
 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x92 , 0x00 , 0x00 , 0x00 ,
 0xC8 , 0xB5 ,
 0x07 , 0x00 , 0x00 , 0x00 , 0x5C , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 ,
 0x00 , 0x9F ,
 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0xDB , 0xA2 , 0x00 , 0x2E , 0x00 , 0x00 ,
 0x4D , 0x90 ,
 0x4D , 0x00 , 0x00 , 0x62 , 0xE5 , 0x14 , 0x00 , 0xBF , 0x89 , 0x00 , 0x9F ,
 0x00 , 0x00 ,
 0x00 , 0x00 , 0x92 , 0xC6 , 0x00 , 0x00 , 0x4B , 0x00 , 0x00 , 0x63 , 0x7F ,
 0x00 , 0x85 ,
 0x73 , 0x00 , 0x8A , 0x17 , 0xED , 0x00 , 0xD7 , 0xC2 , 0x00 , 0x00 , 0x5A ,
 0x00 , 0x41 ,
 0x00 , 0x01 , 0x7B , 0xF7 , 0x8C , 0x00 , 0xBE , 0x39 , 0x00 , 0x00 , 0x64 ,
 0x0A , 0x00 ,
 0x26 , 0xAC , 0x00 , 0x2B , 0x8D , 0x00 , 0x69 , 0xFD , 0xC1 , 0xFF , 0x00 ,
 0x74 , 0xFA ,
 0x00 , 0x9A , 0xED , 0x00 , 0xAF , 0x00 , 0x34 , 0x00 , 0x93 , 0xBB , 0x7C ,
 0x47 , 0x00 ,
 0x63 , 0x1B , 0x10 , 0x32 , 0x00 , 0x00 , 0x00 , 0x23 , 0x45 , 0x73 , 0x70 ,
 0x03 , 0x2E ,
 0x8A , 0x19 , 0x13 , 0x20 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 ,
 0x40 , 0x00 ,
 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x40 , 0x00 , 0x00 , 0x00 , 0x00 ,
 0x00 , 0x00 ,
 0x00 , 0x01 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x80 , 0x00 , 0x00 ,
 0x00 , 0x00 ,
 0x00 , 0x00 , 0x00 , 0x00 , 0xF0 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 ,
 0x00 , 0xBE ,
 0x96 , 0x86 , 0x62 , 0xB4 , 0x19 , 0x92 , 0xED , 0x00 , 0x00 , 0x00 , 0x00 ,
 0x00 , 0x00 ,
 0x00 , 0x00 , 0x41 , 0x44 , 0x53 , 0x2D , 0x45 , 0x4E , 0x44 , 0x0A
 };
constexpr unsigned char kRecSplitStrings1[] = {
 0x89 , 0x41 , 0x44 , 0x53 , 0x0D , 0x0A , 0x1A , 0x0A , 0x01 , 0x00 , 0x01 ,
 0x00 , 0x01 ,
 0x00 , 0x00 , 0x00 , 0x75 , 0x7A , 0xB1 , 0x31 , 0x13 , 0xF6 , 0x9B , 0x9D ,
 0x08 , 0x00 ,
 0x00 , 0x00 , 0x52 , 0x65 , 0x63 , 0x53 , 0x70 , 0x6C , 0x69 , 0x74 , 0x00 ,
 0x00 , 0x00 ,
 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 ,
 0x00 , 0x00 ,
 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 ,
 0x00 , 0x00 ,
 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 ,
 0x00 , 0x00 ,
 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 ,
 0x00 , 0x00 ,
 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 ,
 0x00 , 0x00 ,
 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 ,
 0x00 , 0x00 ,
 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 ,
 0x01 , 0x00 ,
 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x40 , 0x00 , 0x00 , 0x00 , 0x00 ,
 0x00 , 0x00 ,
 0x00 , 0x01 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x04 , 0x00 ,
 0x00 , 0x00 ,
 0x00 , 0x00 , 0x00 , 0x00 , 0x08 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 ,
 0x00 , 0x00 ,
 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 ,
 0x00 , 0x00 ,
 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0xE6 ,
 0x36 , 0x9B ,
 0x6C , 0x95 , 0x0C , 0xB5 , 0xF2 , 0x6B , 0xCF , 0xF0 , 0x7C , 0x12 , 0x00 ,
 0x00 , 0x00 ,
 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 ,
 0x00 , 0x00 ,
 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 ,
 0x02 , 0x00 ,
 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x08 , 0x00 , 0x00 , 0x00 , 0x00 ,
 0x00 , 0x00 ,
 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 ,
 0x00 , 0x00 ,
 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 ,
 0x00 , 0x02 ,
 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x08 , 0x00 , 0x00 , 0x00 ,
 0x00 , 0x00 ,
 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 ,
 0x00 , 0x00 ,
 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 ,
 0x00 , 0x00 ,
 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x03 , 0x00 , 0x00 ,
 0x00 , 0x00 ,
 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 ,
 0x01 , 0x00 ,
 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x08 , 0x00 , 0x00 , 0x00 , 0x00 ,
 0x00 , 0x00 ,
 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 ,
 0x00 , 0x00 ,
 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 ,
 0x00 , 0x00 ,
 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 ,
 0x00 , 0x00 ,
 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x02 ,
 0x00 , 0x00 ,
 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x08 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 ,
 0x00 , 0x00 ,
 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 ,
 0x00 , 0x00 ,
 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 ,
 0x00 , 0x00 ,
 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 ,
 0x00 , 0x00 ,
 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x02 , 0x00 ,
 0x00 , 0x00 ,
 0x00 , 0x00 , 0x00 , 0x00 , 0x08 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 ,
 0x00 , 0x00 ,
 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 ,
 0x00 , 0x00 ,
 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 ,
 0x00 , 0x00 ,
 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x03 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 ,
 0x00 , 0x00 ,
 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x01 , 0x00 , 0x00 ,
 0x00 , 0x00 ,
 0x00 , 0x00 , 0x00 , 0x08 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 ,
 0x00 , 0x00 ,
 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 ,
 0x00 , 0x00 ,
 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 ,
 0x00 , 0x00 ,
 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 ,
 0x00 , 0x40 ,
 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 ,
 0x00 , 0x00 ,
 0x00 , 0x00 , 0x00 , 0x94 , 0x01 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x01 ,
 0x00 , 0x00 ,
 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 ,
 0x00 , 0x00 ,
 0xF0 , 0x01 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0xC1 , 0x04 , 0x5F ,
 0xDC , 0x57 ,
 0xA3 , 0xE6 , 0x21 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 ,
 0x41 , 0x44 ,
 0x53 , 0x2D , 0x45 , 0x4E , 0x44 , 0x0A
 };

/// the answers of the two filters of the version 1 to the 10^4 strings of
/// stringQuery(), folded, their number, and the values of the RecSplit on
/// the keys, folded, as the release 0.1.0 gives them
constexpr std::uint64_t kBloomStrings1Answers = 2967414868101528322ULL ,
			kFuseStrings1Answers = 12227170519089895254ULL ,
			kRecSplitStrings1Values = 8723018694642496281ULL;
constexpr std::size_t kBloomStrings1Count = 36 , kFuseStrings1Count = 42;

/// the 64 keys of the files of strings of the version 1: the key i of
/// 1 + 5 i bytes, its letter i mod 26 after the digits of i
std::vector< std::string > stringKeys( void )
{
 std::vector< std::string > K;
 for( int i = 0 ; i < 64 ; ++i ) {
  std::string k( std::size_t( 1 + 5 * i ) , char( 'a' + i % 26 ) );
  const std::string d = std::to_string( i );
  for( std::size_t j = 0 ; ( j < d.size() ) && ( j < k.size() ) ; ++j )
   k[ j ] = d[ j ];
  K.push_back( k );
  }
 return( K );
 }

/// the query q of the files of strings: "q" and the digits of q, to
/// 1 + q mod 300 bytes
std::string stringQuery( unsigned q )
{
 std::string s = "q" + std::to_string( q );
 s.resize( 1 + q % 300 , char( 'A' + q % 26 ) );
 return( s );
 }

/// a structure whose writing throws midway if `fail`, its array on the
/// allocator of the views of a mapping
struct Flaky
{
 static constexpr std::string_view persistName = "Flaky";
 std::vector< std::uint64_t , MappableAllocator< std::uint64_t > > v;
 bool fail = false;

 template< class A >
 void persist( A & a ) {
  a( v );
  if constexpr( ! A::loading )
   if( fail )
    throw( std::runtime_error( "midway" ) );
  }
 };

/// a number written as a double, and the same read as a float
struct Wide
{
 static constexpr std::string_view persistName = "Real";
 double x = 0;
 template< class A >
 void persist( A & a ) {
  a( x );
  }
 };
struct Narrow
{
 static constexpr std::string_view persistName = "Real";
 float x = 0;
 template< class A >
 void persist( A & a ) {
  a( x );
  }
 };

/// an item with no member, which takes no byte of a file
struct Nil
{
 template< class A >
 void persist( A & ) { }
 };

/// many of them, and a number after them
struct Nils
{
 static constexpr std::string_view persistName = "Nils";
 std::vector< Nil > v;
 std::uint64_t tail = 0;
 template< class A >
 void persist( A & a ) {
  a( v , tail );
  }
 };

}  // end( namespace )

/*--------------------------------------------------------------------------*/
/*-------------------------------- THE FORMAT ------------------------------*/
/*--------------------------------------------------------------------------*/

ADS_TEST( "persistence-format" )
{
 const BitVector b( "1011001110001111" );
 const auto f = store( b );
 // the header, the payload and the trailer
 CHECK( f.size() % 8 == 0 );
 CHECK( std::memcmp( f.data() ,
		     "\x89"
		     "ADS\r\n\x1A\n" ,
		     8 ) == 0 );
 CHECK( std::memcmp( f.data() + f.size() - 8 , "ADS-END\n" , 8 ) == 0 );
 CHECK( std::memcmp( f.data() + 28 , "BitVector" , 9 ) == 0 );
 CHECK( unsigned( f[ 10 ] ) == unsigned( ByteOrder::native ) );
 CHECK( restore< BitVector >( std::span< const std::byte >( f ) ) == b );
 // an empty structure, and one more payload than one structure reads
 CHECK( restore< BitVector >( std::span< const std::byte >(
	  store( BitVector() ) ) ) == BitVector() );
 // not a file of ADS, another version of the format, another structure
 auto g = f;
 g[ 1 ] = std::byte( 'X' );
 CHECK( message( [ & ] {
	 ( void )restore< BitVector >( std::span< const std::byte >( g ) );
	 } )
	  .find( "not a file of ADS" ) != std::string::npos );
 g = f;
 g[ 8 ] = std::byte( 3 );
 CHECK( message( [ & ] {
	 ( void )restore< BitVector >( std::span< const std::byte >( g ) );
	 } )
	  .find( "version 3 of the format" ) != std::string::npos );
 CHECK( message( [ & ] {
	 ( void )restore< RankSelect >( std::span< const std::byte >( f ) );
	 } )
	  .find( "it holds a BitVector, not a RankSelect" ) !=
	std::string::npos );
 // a payload that breaks an invariant (a bit past the size), with a
 // checksum made right: rejected as corrupted
 g = f;
 g[ 192 + 3 ] = std::byte( 0xFF );  // the words start at the byte 192
 detail::PersistChecksum c;
 c.update( g.data() , g.size() - 32 );
 detail::storeLittle( g.data() + g.size() - 24 , c.value() );
 CHECK( message( [ & ] {
	 ( void )restore< BitVector >( std::span< const std::byte >( g ) );
	 } )
	  .find( "corrupted: the words of a BitVector" ) !=
	std::string::npos );
 // a file that cannot be opened
 CHECK( message( [ & ] {
	 ( void )restoreMapped< BitVector >( "/nonexistent/x.ads" );
	 } )
	  .find( "/nonexistent/x.ads" ) != std::string::npos );
 // the checksum of a buffer does not depend on how it is cut
 std::vector< std::byte > z( 1000 );
 for( std::size_t i = 0 ; i < z.size() ; ++i )
  z[ i ] = std::byte( i * 7 + 3 );
 detail::PersistChecksum all , parts;
 all.update( z.data() , z.size() );
 for( std::size_t i = 0 , k = 1 ; i < z.size() ; i += k , k = k % 13 + 1 )
  parts.update( z.data() + i , std::min( k , z.size() - i ) );
 CHECK( all.value() == parts.value() );
 roundTrip< BitVector , RankSelect >( randomBits( 5000 , 3 , 1 ) ,
				     std::equal_to<>() );
 }

/*--------------------------------------------------------------------------*/

ADS_TEST( "persistence-layout" )
{
 // the blocks of a VectorQuotientFilter, words of metadata and slots of
 // F, each number swapped in its own width in a file of the other order
 std::mt19937_64 g( 57 );
 std::vector< std::uint64_t > keys( 2000 );
 for( auto & k : keys )
  k = g();
 const auto check = [ & ]< class F >( F ) {
  using Q = VectorQuotientFilter< std::uint64_t , F >;
  Q q( keys.size() );
  for( const auto k : keys )
   ( void )q.insert( k );
  const auto same = [ & ]( const Q & a ) {
   bool r = true;
   for( std::size_t i = 0 ; i < keys.size() ; ++i )
    r = r && a.maybe( keys[ i ] ) &&
	( a.maybe( keys[ i ] ^ 0x5555 ) == q.maybe( keys[ i ] ^ 0x5555 ) );
   return( r && ( a.size() == q.size() ) );
   };
  const auto L = store( q , ByteOrder::little ) ,
    B = store( q , ByteOrder::big );
  CHECK( L.size() == B.size() );
  // the blocks from the byte 192, after the size and the width of the
  // array; S the bytes of a slot, W the words of the metadata
  constexpr std::size_t S = sizeof( F ) , W = S == 1 ? 2 : 1;
  const std::size_t n = std::size_t( detail::loadLittle( L.data() + 128 ) );
  CHECK( n > 0 );
  auto old = B;  // as the writer of the version 1 made it
  bool swapped = true;
  for( std::size_t b = 0 ; b < n ; ++b ) {
   const std::size_t o = 192 + 64 * b;
   for( std::size_t i = 0 ; i < 64 ; ++i ) {
    const std::size_t w = i < 8 * W ? 8 : S;  // the width of its number
    swapped = swapped && ( B[ o + i ] == L[ o + i / w * w + w - 1 - i % w ] );
    if( i < 8 * W )
     old[ o + i ] = L[ o + i / S * S + S - 1 - i % S ];
    }
   }
  CHECK( swapped );
  CHECK( same( restore< Q >( std::span< const std::byte >( L ) ) ) );
  CHECK( same( restore< Q >( std::span< const std::byte >( B ) ) ) );
  // the files of the version 1: of the other order, swapped as that
  // version swapped them, and of the same order, as they are
  const auto version1 = []( std::vector< std::byte > & f ) {
   f[ 12 ] = std::byte( 1 );
   detail::PersistChecksum c;
   c.update( f.data() , f.size() - 32 );
   detail::storeLittle( f.data() + f.size() - 24 , c.value() );
   };
  auto same1 = L;
  version1( old );
  version1( same1 );
  CHECK( same( restore< Q >( std::span< const std::byte >( old ) ) ) );
  CHECK( same( restore< Q >( std::span< const std::byte >( same1 ) ) ) );
  CHECK( std::to_integer< int >( store( q )[ 12 ] ) == 2 );
  };
 check( std::uint8_t() );
 check( std::uint16_t() );
 }

/*--------------------------------------------------------------------------*/

ADS_TEST( "persistence-store-replace" )
{
 // a file replaced only once the new one is complete: a mapping of the
 // old one keeps reading it, and a writing that throws leaves it
 TempDirectory d;
 const auto p = d.path() / "f.ads";
 Flaky a;
 a.v.assign( 1000 , 3 );
 store( a , p );
 Flaky b;
 b.v.assign( 5000 , 7 );
 {
  const Flaky m = restoreMapped< Flaky >( p );
  store( b , p );  // while the old file is mapped
  CHECK( ( m.v.size() == 1000 ) &&
	 std::all_of( m.v.begin() , m.v.end() ,
		      []( std::uint64_t x ) { return( x == 3 ); } ) );
  }
 Flaky c;
 c.v.assign( 10 , 9 );
 c.fail = true;
 CHECK_THROWS( store( c , p ) , std::runtime_error );
 const Flaky r = restore< Flaky >( p );
 CHECK( ( r.v.size() == 5000 ) && ( r.v[ 4999 ] == 7 ) );
 std::size_t files = 0;  // nothing left beside the file
 for( const auto & e : std::filesystem::directory_iterator( d.path() ) ) {
  ( void )e;
  ++files;
  }
 CHECK( files == 1 );
 CHECK( message( [ & ] { store( a , d.path() / "no" / "f.ads" ); } )
	  .find( "cannot write the file" ) != std::string::npos );
 }

/*--------------------------------------------------------------------------*/

ADS_TEST( "persistence-float-range" )
{
 // a float is read only if its number is in its range, an infinity or a
 // NaN; a double past the range is a corrupted file
 Wide w;
 const auto narrow = [ & ]( double x ) {
  w.x = x;
  return( restore< Narrow >( std::span< const std::byte >( store( w ) ) ).x );
  };
 CHECK( narrow( 1.5 ) == 1.5f );
 CHECK( narrow( -double( std::numeric_limits< float >::max() ) ) ==
	-std::numeric_limits< float >::max() );
 CHECK( std::isinf( narrow( std::numeric_limits< double >::infinity() ) ) );
 CHECK( std::isnan( narrow( std::numeric_limits< double >::quiet_NaN() ) ) );
 CHECK( message( [ & ] { ( void )narrow( 1e300 ); } )
	  .find( "out of the range of its type" ) != std::string::npos );
 CHECK( message( [ & ] { ( void )narrow( -1e39 ); } )
	  .find( "out of the range of its type" ) != std::string::npos );
 w.x = 1e300;
 CHECK( restore< Wide >( std::span< const std::byte >( store( w ) ) ).x ==
	1e300 );
 }

/*--------------------------------------------------------------------------*/

ADS_TEST( "persistence-empty-items" )
{
 // 100000 items that take no byte, more than the bytes left, read back
 // by a buffer and by a stream
 Nils x;
 x.v.resize( 100000 );
 x.tail = 9;
 const auto b = store( x );
 const Nils r = restore< Nils >( std::span< const std::byte >( b ) );
 CHECK( ( r.v.size() == 100000 ) && ( r.tail == 9 ) );
 std::stringstream s;
 store( x , s );
 const Nils t = restore< Nils >( s );
 CHECK( ( t.v.size() == 100000 ) && ( t.tail == 9 ) );
 }

/*--------------------------------------------------------------------------*/

ADS_TEST( "persistence-byte-order" )
{
 // the same structure in the two orders: the headers differ in the order
 // alone, and each number of the payload has its bytes reversed
 BitVector b;
 b.append( 0x0102030405060708ULL , 64 );
 const auto L = store( b , ByteOrder::little ) ,
   B = store( b , ByteOrder::big );
 CHECK( L.size() == B.size() );
 CHECK( unsigned( L[ 10 ] ) == 1 && unsigned( B[ 10 ] ) == 2 );
 CHECK( unsigned( L[ 128 ] ) == 64 && unsigned( B[ 128 + 7 ] ) == 64 );
 for( std::size_t i = 0 ; i < 8 ; ++i )  // the first word of the bits
  CHECK( L[ 192 + i ] == std::byte( 8 - i ) &&
	 B[ 192 + i ] == std::byte( i + 1 ) );
 CHECK( restore< BitVector >( std::span< const std::byte >( L ) ) == b );
 CHECK( restore< BitVector >( std::span< const std::byte >( B ) ) == b );
 // numbers of every width, swapped back
 const PackedArray< 2 > p( 1000 , 3 );
 const TritArray t( 999 , 2 );
 const auto P = store( p , ByteOrder::big );
 const auto T = store( t , ByteOrder::big );
 CHECK( restore< PackedArray< 2 > >( std::span< const std::byte >( P ) ) ==
	p );
 CHECK( restore< TritArray >( std::span< const std::byte >( T ) ) == t );
 }

/*--------------------------------------------------------------------------*/

ADS_TEST( "persistence-mapped" )
{
 TempDirectory d;
 const auto p = d.path() / "bits.ads";
 // 2^24 bits, 2 MB of words: a copy of them would lie on a huge page,
 // their view lies where the file has them, at its byte 192
 const BitVector b = randomBits( std::size_t( 1 ) << 24 , 2 , 7 );
 store( b , p );
 {
  BitVector m = restoreMapped< BitVector >( p );
  const auto at = reinterpret_cast< std::uintptr_t >( m.words().data() );
  CHECK( at % 64 == 0 && at % 4096 == 192 );
  CHECK( m == b );
  // a write lands in the memory of the process, never in the file
  m.set( 0 , ! m[ 0 ] );
  CHECK( m[ 0 ] != b[ 0 ] );
  CHECK( restore< BitVector >( p ) == b );
  // a copy is on new memory, a move keeps the view
  const BitVector c = m;
  CHECK( c.words().data() != m.words().data() && c == m );
  const auto * w = m.words().data();
  BitVector v = std::move( m );
  CHECK( v.words().data() == w );
  // the view outlives the name of the file
  std::filesystem::remove( p );
  CHECK( v.size() == b.size() && v[ 1 ] == b[ 1 ] );
  // the vector grows past the mapping, onto new memory
  for( int i = 0 ; i < 1000 ; ++i )
   v.push_back( true );
  CHECK( v.size() == b.size() + 1000 && v[ b.size() ] && v[ 1 ] == b[ 1 ] );
  }
 // a directory on top of the bits, each array a view
 const RankSelect r( randomBits( std::size_t( 1 ) << 22 , 5 , 8 ) );
 store( r , p );
 const RankSelect m = restoreMapped< RankSelect >( p );
 CHECK( reinterpret_cast< std::uintptr_t >( m.bits().words().data() ) % 4096 !=
	0 );
 CHECK( sameRanks( m , r ) );
 }

/*--------------------------------------------------------------------------*/
/*------------------------- THE SUCCINCT STRUCTURES ------------------------*/
/*--------------------------------------------------------------------------*/

ADS_TEST( "persistence-succinct" )
{
 for( const std::size_t n : { std::size_t( 0 ) , std::size_t( 1 ) ,
			      std::size_t( 777 ) , std::size_t( 70000 ) } ) {
  const BitVector b = randomBits( n , 3 , n + 1 );
  roundTrip< BitVector , RankSelect >( b , std::equal_to<>() );
  roundTrip< RankSelect , LazyRankSelect >( RankSelect( b ) ,
					   sameRanks< RankSelect > );
  // a lazy directory with one inventory built, and with none
  LazyRankSelect l( b );
  roundTrip< LazyRankSelect , RankSelect >( l , sameRanks< LazyRankSelect > );
  if( b.count() > 0 )
   ( void )l.select1( 1 );
  roundTrip< LazyRankSelect , RankSelect >( l , sameRanks< LazyRankSelect > );
  roundTrip< RankSelect >( RankSelect( b , RankSelect::Selects::ONES ) ,
			   []( const RankSelect & x , const RankSelect & y ) {
			    for( std::size_t k = 1 ; k <= x.ones() ; k += 7 )
			     if( x.select1( k ) != y.select1( k ) )
			      return( false );
			    return( x.size() == y.size() );
			    } );
  roundTrip< CompactRankSelect >( CompactRankSelect( b ) ,
				  sameRanks< CompactRankSelect > );
  roundTrip< InterleavedRankSelect >( InterleavedRankSelect( b ) ,
				      sameRanks< InterleavedRankSelect > );
  roundTrip< detail::BasicTinyRankSelect<> >(
    detail::BasicTinyRankSelect<>( b ) ,
    sameRanks< detail::BasicTinyRankSelect<> > );
  roundTrip< RRRBitVector >( RRRBitVector( b ) , sameRanks< RRRBitVector > );
  // the bits alone, the directory built again when they are read
  roundTrip< SelectDirectory , RankSelect >(
    SelectDirectory( b ) ,
    []( const SelectDirectory & x , const SelectDirectory & y ) {
     for( std::size_t k = 1 ; k <= x.ones() ; k += 7 )
      if( x.select1( k ) != y.select1( k ) )
       return( false );
     for( std::size_t k = 1 ; k <= x.zeros() ; k += 7 )
      if( x.select0( k ) != y.select0( k ) )
       return( false );
     return( ( x.size() == y.size() ) &&
	      ( x.directoryBits() == y.directoryBits() ) );
     } );
  }
 for( const std::size_t n :
      { std::size_t( 0 ) , std::size_t( 1 ) , std::size_t( 3000 ) } ) {
  auto x = sortedRandom( n , 1000000 , n + 3 );
  x.erase( std::unique( x.begin() , x.end() ) , x.end() );
  roundTrip< EliasFano , LazyEliasFano >(
    EliasFano( x ) , []( const EliasFano & a , const EliasFano & b ) {
     return( a.decode() == b.decode() && a.universe() == b.universe() );
     } );
  roundTrip< LazyEliasFano >( LazyEliasFano( x ) , sameItems );
  roundTrip< SelectEliasFano , EliasFano >( SelectEliasFano( x ) , sameItems );
  roundTrip< PartitionedEliasFano >( PartitionedEliasFano( x ) , sameItems );
  roundTrip< LAVector >( LAVector( x ) , sameItems );
  }
 roundTrip< PackedArray< 4 > >( PackedArray< 4 >( 3000 , 9 ) ,
				std::equal_to<>() );
 roundTrip< TritArray >( TritArray( 3001 , 1 ) , std::equal_to<>() );
 }

/*--------------------------------------------------------------------------*/

ADS_TEST( "persistence-wavelet" )
{
 std::mt19937_64 g( 11 );
 std::vector< std::uint64_t > x( 5000 );
 std::vector< std::uint32_t > y( 5000 );
 for( std::size_t i = 0 ; i < x.size() ; ++i )
  y[ i ] = std::uint32_t( x[ i ] = g() % ( i % 7 == 0 ? 300 : 9 ) );
 const auto same = []( const auto & a , const auto & b ) {
  if( a.size() != b.size() )
   return( false );
  for( std::size_t i = 0 ; i < a.size() ; i += 3 )
   if( ( a.access( i ) != b.access( i ) ) ||
       ( a.rank( a.access( i ) , i ) != b.rank( b.access( i ) , i ) ) )
    return( false );
  return( true );
  };
 roundTrip< WaveletMatrix >( WaveletMatrix( x ) , same );
 roundTrip< WaveletMatrix >( WaveletMatrix() , same );
 roundTrip< HuffmanWaveletTree<> >( HuffmanWaveletTree<>( y ) , same );
 roundTrip< HuffmanWaveletTree< CompactRankSelect > , HuffmanWaveletTree<> >(
   HuffmanWaveletTree< CompactRankSelect >( y ) , same );
 }

/*--------------------------------------------------------------------------*/

ADS_TEST( "persistence-trees" )
{
 const auto c = randomTree( 3000 , 5 );
 roundTrip< LoudsTree >(
   LoudsTree( c ) , []( const LoudsTree & a , const LoudsTree & b ) {
    return( a.bits() == b.bits() && a.size() == b.size() );
    } );
 roundTrip< BPTree >( BPTree( c ) , []( const BPTree & a , const BPTree & b ) {
  if( a.size() != b.size() )
   return( false );
  return( a.parentheses().bits().bits() == b.parentheses().bits().bits() );
  } );
 roundTrip< BalancedParentheses >(
   BalancedParentheses( BitVector( "1101100100" ) ) ,
   []( const BalancedParentheses & a , const BalancedParentheses & b ) {
    for( std::size_t i = 0 ; i < a.size() ; ++i )
     if( a.excess( i ) != b.excess( i ) )
      return( false );
    return( a.findClose( 0 ) == b.findClose( 0 ) );
    } );
 roundTrip< JacobsonTree >(
   JacobsonTree( BitVector( "11011000100" ) ) ,
   []( const JacobsonTree & a , const JacobsonTree & b ) {
    return( a.bits() == b.bits() );
    } );
 }

/*--------------------------------------------------------------------------*/

ADS_TEST( "persistence-text-indexes" )
{
 const std::string t = randomText( 4000 , 4 , 13 );
 const std::string P[] = { "ab" , "cab" , "dddd" , "a" , "zz" };
 const auto same = [ & ]( const auto & a , const auto & b ) {
  for( const auto & p : P )
   if( ( a.count( p ) != b.count( p ) ) || ( a.locate( p ) != b.locate( p ) ) )
    return( false );
  return( a.size() == b.size() );
  };
 roundTrip< FMIndex >( FMIndex( t , 32 , 8 ) , same );
 roundTrip< HuffmanFMIndex<> >( HuffmanFMIndex<>( t , 16 ) , same );
 roundTrip< RIndex >( RIndex( t ) , same );
 roundTrip< MoveRIndex >( MoveRIndex( t ) , same );
 roundTrip< RIndex >( RIndex() , same );
 }

/*--------------------------------------------------------------------------*/

ADS_TEST( "persistence-learned" )
{
 const auto x = sortedRandom( 20000 , std::uint64_t( 1 ) << 40 , 17 );
 const auto same = [ & ]( const auto & a , const auto & b ) {
  for( std::size_t i = 0 ; i < x.size() ; i += 13 )
   if( a.lowerBound( x[ i ] + 1 ) != b.lowerBound( x[ i ] + 1 ) )
    return( false );
  return( a.size() == b.size() );
  };
 roundTrip< PGMIndex< std::uint64_t > >( PGMIndex< std::uint64_t >( x ) ,
					 same );
 roundTrip< CompressedPGMIndex< std::uint64_t > >(
   CompressedPGMIndex< std::uint64_t >( x ) , same );
 // the parameters are in the file
 const auto f = store( PGMIndex< std::uint64_t >( x ) );
 CHECK( message( [ & ] {
	 ( void )restore< PGMIndex< std::uint64_t , 32 > >(
	   std::span< const std::byte >( f ) );
	 } )
	  .find( "of other parameters" ) != std::string::npos );
 std::vector< double > d( 1000 );
 for( std::size_t i = 0 ; i < d.size() ; ++i )
  d[ i ] = double( i ) * 0.5;
 roundTrip< PGMIndex< double > >(
   PGMIndex< double >( d ) ,
   []( const PGMIndex< double > & a , const PGMIndex< double > & b ) {
    return( a.lowerBound( 100.25 ) == b.lowerBound( 100.25 ) );
    } );
 }

/*--------------------------------------------------------------------------*/

ADS_TEST( "persistence-succinct-graphs" )
{
 const auto c = randomTree( 500 , 19 );
 std::vector< std::pair< std::size_t , std::size_t > > e;
 for( std::size_t v = 0 ; v < c.size() ; ++v )
  for( const auto w : c[ v ] )
   e.emplace_back( v , w );
 roundTrip< K2Tree >( K2Tree( c.size() , e ) ,
		      []( const K2Tree & a , const K2Tree & b ) {
		       for( std::size_t v = 0 ; v < a.order() ; v += 3 )
			if( a.neighbors( v ) != b.neighbors( v ) )
			 return( false );
		       return( a.edges() == b.edges() );
		       } );
 const auto same = []( const auto & a , const auto & b ) {
  for( std::size_t v = 0 ; v < a.order() ; ++v )
   if( a.successors( v ) != b.successors( v ) )
    return( false );
  return( a.edges() == b.edges() );
  };
 roundTrip< BVGraph >( BVGraph( c ) , same );
 roundTrip< EliasFanoGraph >( EliasFanoGraph( c ) , same );
 const std::vector< std::uint64_t > p{ 0 , 3 , 5 , 9 } , q{ 4 , 0 , 7 , 2 };
 const std::vector< std::uint32_t > tg{ 1 , 2 , 3 , 4 };
 roundTrip< MoveStructure >(
   MoveStructure( p , q , tg , 12 ) ,
   []( const MoveStructure & a , const MoveStructure & b ) {
    for( std::size_t i = 0 ; i < a.intervals() ; ++i )
     if( ( a.start( i ) != b.start( i ) ) || ( a.tag( i ) != b.tag( i ) ) )
      return( false );
    return( a.size() == b.size() );
    } );
 }

/*--------------------------------------------------------------------------*/
/*--------------------------------- THE FILTERS ----------------------------*/
/*--------------------------------------------------------------------------*/

ADS_TEST( "persistence-filters" )
{
 std::mt19937_64 g( 23 );
 std::vector< std::uint64_t > keys( 3000 ) , other( 3000 );
 for( auto & k : keys )
  k = g() >> 20;
 for( auto & k : other )
  k = g() >> 20;
 // the same answers on the keys and on other items
 const auto same = [ & ]( const auto & a , const auto & b ) {
  for( std::size_t i = 0 ; i < keys.size() ; ++i )
   if( ( a.maybe( keys[ i ] ) != b.maybe( keys[ i ] ) ) ||
       ( a.maybe( other[ i ] ) != b.maybe( other[ i ] ) ) )
    return( false );
  return( true );
  };
 const auto fill = [ & ]( auto f ) {
  for( const auto k : keys )
   f.insert( k );
  return( f );
  };
 roundTrip< BloomFilter< std::uint64_t > >(
   fill( BloomFilter< std::uint64_t >( 30000 , 5 ) ) , same );
 roundTrip< BlockedBloomFilter< std::uint64_t > >(
   fill( BlockedBloomFilter< std::uint64_t >( keys.size() ) ) , same );
 roundTrip< SpectralBloomFilter< std::uint64_t > >(
   fill( SpectralBloomFilter< std::uint64_t >( 30000 , 4 ) ) , same );
 roundTrip< PartitionedBloomFilter< std::uint64_t > >(
   fill( PartitionedBloomFilter< std::uint64_t >( 30000 , 4 ) ) , same );
 auto C = CuckooFilter< std::uint64_t >( keys.size() );
 for( const auto k : keys )
  ( void )C.insert( k );
 roundTrip< CuckooFilter< std::uint64_t > >( C , same );
 // the class itself, not the alias ADS::PrefixFilter, deprecated
 roundTrip< detail::PrefixFilter< std::uint64_t > >(
   fill( detail::PrefixFilter< std::uint64_t >( keys.size() ) ) , same );
 roundTrip< CountingQuotientFilter< std::uint64_t > >(
   fill( CountingQuotientFilter< std::uint64_t >( keys.size() ) ) , same );
 roundTrip< VectorQuotientFilter< std::uint64_t > >(
   fill( VectorQuotientFilter< std::uint64_t >( keys.size() ) ) , same );
 roundTrip< VectorQuotientFilter< std::uint64_t , std::uint16_t > >(
   fill( VectorQuotientFilter< std::uint64_t ,
			       std::uint16_t >( keys.size() ) ) ,
   same );
 roundTrip< RibbonFilter< std::uint64_t > >(
   RibbonFilter< std::uint64_t >( keys ) , same );
 roundTrip< BinaryFuseFilter< std::uint64_t > >(
   BinaryFuseFilter< std::uint64_t >( keys ) , same );
 roundTrip< BinaryFuseFilter< std::uint64_t , std::uint16_t > >(
   BinaryFuseFilter< std::uint64_t , std::uint16_t >( keys ) , same );
 roundTrip< BinaryFuseFilter< std::uint64_t > >(
   BinaryFuseFilter< std::uint64_t >() , same );
 // the range filters, on ranges around the keys
 const auto ranges = [ & ]( const auto & a , const auto & b ) {
  for( std::size_t i = 0 ; i < keys.size() ; ++i )
   if( a.mayContain( other[ i ] , other[ i ] + 100 ) !=
       b.mayContain( other[ i ] , other[ i ] + 100 ) )
    return( false );
  return( same( a , b ) );
  };
 roundTrip< GrafiteFilter<> >( GrafiteFilter<>( keys ) , ranges );
 roundTrip< BucketingFilter<> >( BucketingFilter<>( keys ) , ranges );
 roundTrip< MementoFilter<> >( fill( MementoFilter<>( keys.size() ) ) ,
			       ranges );
 // a filter of 16 bits of fingerprint is not one of 8
 const auto f = store( BinaryFuseFilter< std::uint64_t >( keys ) );
 CHECK( message( [ & ] {
	 ( void )restore< BinaryFuseFilter< std::uint64_t , std::uint16_t > >(
	   std::span< const std::byte >( f ) );
	 } )
	  .find( "of other parameters" ) != std::string::npos );
 }

// the sketches of streams, each the same after the round trip, empty and
// filled
ADS_TEST( "persistence-sketches" )
{
 std::mt19937_64 g( 29 );
 std::vector< std::uint64_t > keys( 20000 );
 for( auto & k : keys )
  k = g() >> 12;
 UltraLogLog< std::uint64_t > U( 10 );
 CountMinSketch< std::uint64_t > C( 500 , 4 ) ,
   Cc( 500 , 4 , CountMinUpdate::conservative );
 CountSketch< std::uint64_t > S( 500 , 5 );
 MinHashSketch< std::uint64_t > M( 128 , 9 );
 const auto eq = std::equal_to<>();
 // the registers and the martingale estimate
 const auto ull = []( const auto & a , const auto & b ) {
  return( a == b && a.estimate() == b.estimate() );
  };
 roundTrip< UltraLogLog< std::uint64_t > >( U , ull );
 roundTrip< MinHashSketch< std::uint64_t > >( M , eq );
 for( const auto k : keys ) {
  U.insert( k );
  C.insert( k , k % 5 );
  Cc.insert( k , k % 5 );
  S.insert( k , std::int64_t( k % 7 ) - 3 );
  M.insert( k );
  }
 roundTrip< UltraLogLog< std::uint64_t > >( U , ull );
 roundTrip< CountMinSketch< std::uint64_t > >( C , eq );
 roundTrip< CountMinSketch< std::uint64_t > >( Cc , eq );
 roundTrip< CountSketch< std::uint64_t > >( S , eq );
 roundTrip< MinHashSketch< std::uint64_t > >( M , eq );
 }

// the filters of the files of the version 1, written by the release 0.1.0
// with the fingerprints of h ^ ( h >> 32 ): read back, they answer as
// that release did, on their keys and on 10^5 other items, and written
// again in a file of the version 2 they keep their fingerprints, while a
// filter built now has those of a product, kept by its file too; a
// version past that of the build is rejected
ADS_TEST( "persistence-filters-version1" )
{
 std::mt19937_64 g( 71 );
 std::vector< std::uint64_t > keys( 64 );
 for( auto & k : keys )
  k = g();
 const auto answers = [ & ]( const auto & f , std::uint64_t sum ,
			     std::size_t count ) {
  std::uint64_t s = 0;
  std::size_t c = 0;
  for( std::uint64_t q = 0 ; q < 100000 ; ++q ) {
   const bool m = f.maybe( q * 0x9E3779B97F4A7C15ULL );
   s = s * 3 + m;
   c += m;
   }
  bool all = true;
  for( const auto k : keys )
   all = all && f.maybe( k );
  return( all && ( s == sum ) && ( c == count ) );
  };
 const auto bytes = []( const unsigned char * p , std::size_t n ) {
  return( std::span< const std::byte >(
    reinterpret_cast< const std::byte * >( p ) , n ) );
  };
 const auto fuse = restore< BinaryFuseFilter< std::uint64_t > >(
   bytes( kFuseVersion1 , sizeof( kFuseVersion1 ) ) );
 const auto ribbon = restore< RibbonFilter< std::uint64_t > >(
   bytes( kRibbonVersion1 , sizeof( kRibbonVersion1 ) ) );
 CHECK( answers( fuse , kFuseVersion1Answers , kFuseVersion1Count ) );
 CHECK( answers( ribbon , kRibbonVersion1Answers , kRibbonVersion1Count ) );
 const auto f2 = store( fuse , ByteOrder::little );
 const auto r2 = store( ribbon , ByteOrder::little );
 CHECK( std::to_integer< int >( f2[ 12 ] ) == 2 &&
	std::to_integer< int >( r2[ 12 ] ) == 2 );
 CHECK( answers( restore< BinaryFuseFilter< std::uint64_t > >(
		   std::span< const std::byte >( f2 ) ) ,
		 kFuseVersion1Answers , kFuseVersion1Count ) );
 CHECK( answers( restore< RibbonFilter< std::uint64_t > >(
		   std::span< const std::byte >( r2 ) ) ,
		 kRibbonVersion1Answers , kRibbonVersion1Count ) );
 const BinaryFuseFilter< std::uint64_t > F( keys );
 const RibbonFilter< std::uint64_t > R( keys );
 CHECK( ! answers( F , kFuseVersion1Answers , kFuseVersion1Count ) &&
	! answers( R , kRibbonVersion1Answers , kRibbonVersion1Count ) );
 const auto Fb = store( F ) , Rb = store( R );
 const auto F2 = restore< BinaryFuseFilter< std::uint64_t > >(
   std::span< const std::byte >( Fb ) );
 const auto R2 = restore< RibbonFilter< std::uint64_t > >(
   std::span< const std::byte >( Rb ) );
 bool same = true;
 for( std::uint64_t q = 0 ; q < 100000 ; ++q ) {
  const std::uint64_t x = q * 0x9E3779B97F4A7C15ULL;
  same = same && ( F2.maybe( x ) == F.maybe( x ) ) &&
	 ( R2.maybe( x ) == R.maybe( x ) );
  }
 CHECK( same && ( F2.trials() == F.trials() ) );
 std::vector< std::byte > v3( f2 );
 v3[ 12 ] = std::byte( 3 );
 CHECK( message( [ & ] {
	 ( void )restore< BinaryFuseFilter< std::uint64_t > >(
	   std::span< const std::byte >( v3 ) );
	 } )
	  .find( "version 3" ) != std::string::npos );
 }

// the hashed structures of strings of the files of the version 1 of the
// format (since 0.2.0, the version 2 holds whether each FastHash is
// keyed): read back, they hash by the published key of their seed and
// answer as the release 0.1.0 did, and written again they keep it, while
// a structure built now has a keyed hash of a seed of its own, kept by its
// file too
ADS_TEST( "persistence-hashes-version1" )
{
 const auto K = stringKeys();
 // the tag counts a string as 32 bytes under every standard library
 CHECK( ( detail::persistKeySize< std::string >() == 32 ) &&
	( detail::persistKeySize< std::uint64_t >() == 8 ) );
 const auto answers = [ & ]( const auto & f , std::uint64_t sum ,
			     std::size_t count ) {
  std::uint64_t s = 0;
  std::size_t c = 0;
  for( unsigned q = 0 ; q < 10000 ; ++q ) {
   const bool m = f.maybe( stringQuery( q ) );
   s = s * 3 + m;
   c += m;
   }
  bool all = true;
  for( const auto & k : K )
   all = all && f.maybe( k );
  return( all && ( s == sum ) && ( c == count ) );
  };
 const auto values = [ & ]( const auto & R ) {
  std::uint64_t v = 0;
  for( const auto & k : K )
   v = v * 64 + R( k );
  return( v );
  };
 const auto bytes = []( const unsigned char * p , std::size_t n ) {
  return( std::span< const std::byte >(
    reinterpret_cast< const std::byte * >( p ) , n ) );
  };
 using Bloom = BlockedBloomFilter< std::string >;
 using Fuse = BinaryFuseFilter< std::string >;
 using Split = RecSplit< std::string >;
 const auto B =
   restore< Bloom >( bytes( kBloomStrings1 , sizeof( kBloomStrings1 ) ) );
 const auto F =
   restore< Fuse >( bytes( kFuseStrings1 , sizeof( kFuseStrings1 ) ) );
 const auto R =
   restore< Split >( bytes( kRecSplitStrings1 ,
			    sizeof( kRecSplitStrings1 ) ) );
 CHECK( answers( B , kBloomStrings1Answers , kBloomStrings1Count ) );
 CHECK( answers( F , kFuseStrings1Answers , kFuseStrings1Count ) );
 CHECK( values( R ) == kRecSplitStrings1Values );
 const auto b2 = store( B ) , f2 = store( F ) , r2 = store( R );
 CHECK( std::to_integer< int >( b2[ 8 ] ) == 2 );  // the format
 CHECK( answers( restore< Bloom >( std::span< const std::byte >( b2 ) ) ,
		 kBloomStrings1Answers , kBloomStrings1Count ) );
 CHECK( answers( restore< Fuse >( std::span< const std::byte >( f2 ) ) ,
		 kFuseStrings1Answers , kFuseStrings1Count ) );
 CHECK( values( restore< Split >( std::span< const std::byte >( r2 ) ) ) ==
	kRecSplitStrings1Values );
 // built now: keyed, of a seed of its own, and the same after its file
 Bloom B3( K.size() );
 for( const auto & k : K )
  B3.insert( k );
 const Fuse F3( K );
 const Split R3( K );
 const auto f3 = store( F3 ) , r3 = store( R3 ) , b3 = store( B3 );
 const auto F4 = restore< Fuse >( std::span< const std::byte >( f3 ) );
 const auto R4 = restore< Split >( std::span< const std::byte >( r3 ) );
 const auto B4 = restore< Bloom >( std::span< const std::byte >( b3 ) );
 bool same = values( R4 ) == values( R3 );
 for( unsigned q = 0 ; q < 10000 ; ++q ) {
  const std::string x = stringQuery( q );
  same = same && ( F4.maybe( x ) == F3.maybe( x ) ) &&
	 ( B4.maybe( x ) == B3.maybe( x ) );
  }
 CHECK( same );
 }

/*--------------------------------------------------------------------------*/
/*--------------------------- THE PERFECT HASHING --------------------------*/
/*--------------------------------------------------------------------------*/

ADS_TEST( "persistence-perfect-hash" )
{
 std::mt19937_64 g( 29 );
 std::vector< std::uint64_t > keys( 5000 );
 for( auto & k : keys )
  k = g() >> 4;
 std::sort( keys.begin() , keys.end() );
 keys.erase( std::unique( keys.begin() , keys.end() ) , keys.end() );
 // the same place for each key
 const auto same = [ & ]( const auto & a , const auto & b ) {
  for( const auto k : keys )
   if( a( k ) != b( k ) )
    return( false );
  return( a.size() == b.size() );
  };
 roundTrip< MinimalPerfectHash< std::uint64_t > >(
   MinimalPerfectHash< std::uint64_t >( keys ) , same );
 roundTrip< RecSplit< std::uint64_t > >( RecSplit< std::uint64_t >( keys ) ,
					 same );
 roundTrip< RecSplit< std::uint64_t , 5 > >(
   RecSplit< std::uint64_t , 5 >( keys ) , same );
 roundTrip< FingerprintPerfectHash< std::uint64_t > >(
   FingerprintPerfectHash< std::uint64_t >( keys ) , same );
 roundTrip< PtrHash< std::uint64_t > >( PtrHash< std::uint64_t >( keys ) ,
					same );
 using CompactPtrHash =
   PtrHash< std::uint64_t , PtrHashBucket::Cubic , PtrHashRemap::EliasFano >;
 roundTrip< CompactPtrHash >( CompactPtrHash( keys , 3.5 ) , same );
 roundTrip< ConsensusRecSplit< std::uint64_t , 256 > >(
   ConsensusRecSplit< std::uint64_t , 256 >( keys , 0.1 ) , same );
 roundTrip< OrderedMinimalPerfectHash< std::uint64_t > >(
   OrderedMinimalPerfectHash< std::uint64_t >( keys ) , same );
 std::vector< std::uint64_t > small( keys.begin() , keys.begin() + 500 );
 for( auto & k : small )
  k %= ( std::uint64_t( 1 ) << 60 );
 roundTrip< PerfectHashTable >(
   PerfectHashTable( small ) ,
   [ & ]( const PerfectHashTable & a , const PerfectHashTable & b ) {
    for( std::size_t i = 0 ; i < small.size() ; ++i )
     if( ( a.contains( small[ i ] ) != b.contains( small[ i ] ) ) ||
	 ( a.contains( small[ i ] + 1 ) != b.contains( small[ i ] + 1 ) ) )
      return( false );
    return( a.size() == b.size() );
    } );
 // a RecSplit of leaves of 8 keys is not one of 5
 const auto f = store( RecSplit< std::uint64_t >( keys ) );
 CHECK( message( [ & ] {
	 ( void )restore< RecSplit< std::uint64_t , 5 > >(
	   std::span< const std::byte >( f ) );
	 } )
	  .find( "of other parameters" ) != std::string::npos );
 }

/*--------------------------------------------------------------------------*/
/*---------------------- THE GRAPHS AND THE MATRICES -----------------------*/
/*--------------------------------------------------------------------------*/

ADS_TEST( "persistence-graphs" )
{
 std::mt19937_64 g( 41 );
 std::vector< std::pair< int , int > > E;
 std::vector< std::tuple< int , int , double > > W;
 for( int k = 0 ; k < 5000 ; ++k ) {
  const int u = int( g() % 700 ) , v = int( g() % 700 );
  if( u == v )
   continue;  // no loop
  E.emplace_back( u , v );
  W.emplace_back( u , v , double( g() % 1000 ) / 8 );
  }
 // the same rows, heads and weights
 const auto same = []( const auto & a , const auto & b ) {
  if( ( a.n() != b.n() ) || ( a.m() != b.m() ) || ( a.arcs() != b.arcs() ) ||
      ( a.directed() != b.directed() ) )
   return( false );
  if( ! std::equal( a.offsets() , a.offsets() + a.n() + 1 , b.offsets() ) )
   return( false );
  for( int k = 0 ; k < a.arcs() ; ++k )
   if( a.arcHeads()[ k ] != b.arcHeads()[ k ] )
    return( false );
  return( true );
  };
 roundTrip< StaticGraph<> >( StaticGraph<>( 700 , E ) , same );
 roundTrip< StaticGraph<> >( StaticGraph<>( 700 , E , false ) , same );
 roundTrip< StaticGraph<> >( StaticGraph<>() , same );
 const StaticGraph< double > G( 700 , W );
 roundTrip< StaticGraph< double > , StaticGraph<> >(
   G ,
   [ & ]( const StaticGraph< double > & a , const StaticGraph< double > & b ) {
    return( same( a , b ) &&
	     std::equal( a.weightData() , a.weightData() + a.arcs() ,
			 b.weightData() ) );
    } );
 // the three arrays of a mapped graph are views of the file
 TempDirectory d;
 store( G , d.path() / "g.ads" );
 const auto M = restoreMapped< StaticGraph< double > >( d.path() / "g.ads" );
 CHECK( reinterpret_cast< std::uintptr_t >( M.offsets() ) % 64 == 0 &&
	reinterpret_cast< std::uintptr_t >( M.heads() ) % 64 == 0 &&
	reinterpret_cast< std::uintptr_t >( M.weightData() ) % 64 == 0 );
 // the interleaved layout, in the file of the separate one: its round
 // trips, and the file of each layout read into the other
 using P = StaticGraph< double , ArcLayout::Interleaved >;
 const P GI( 700 , W , false );
 const auto sameW = [ & ]( const auto & a , const auto & b ) {
  if( ! same( a , b ) )
   return( false );
  for( int k = 0 ; k < a.arcs() ; ++k )
   if( a.arcWeights()[ k ] != b.arcWeights()[ k ] )
    return( false );
  return( true );
  };
 roundTrip< P >( GI , sameW );
 roundTrip< P >( P() , sameW );
 CHECK( sameW( G , restoreMapped< P >( d.path() / "g.ads" ) ) );
 store( GI , d.path() / "gi.ads" );
 CHECK( sameW( GI ,
	       restore< StaticGraph< double > >( d.path() / "gi.ads" ) ) );
 // the matrices, of each type of index
 std::vector< std::tuple< std::size_t , std::size_t , double > > T;
 for( int k = 0 ; k < 4000 ; ++k )
  T.emplace_back( g() % 300 , g() % 200 , double( k ) - 1000.5 );
 std::vector< double > x( 200 );
 for( std::size_t j = 0 ; j < x.size() ; ++j )
  x[ j ] = double( j ) / 3;
 const auto product = [ & ]( const auto & a , const auto & b ) {
  const std::vector< double > z(
    x.begin() ,
    x.begin() + std::ptrdiff_t( std::min( x.size() , a.cols() ) ) );
  return( a == b &&
	   ( z.size() < a.cols() || a.multiply( z ) == b.multiply( z ) ) );
  };
 roundTrip< CsrMatrix >( CsrMatrix( 300 , 200 , T ) , product );
 roundTrip< CsrMatrix >( CsrMatrix() , product );
 roundTrip< BasicCsrMatrix< double , int > >(
   BasicCsrMatrix< double , int >(
     300 , 200 ,
     std::vector< std::tuple< std::size_t , std::size_t , double > >( T ) ) ,
   product );
 const auto f = store( CsrMatrix( 300 , 200 , T ) );
 CHECK( message( [ & ] {
	 ( void )restore< BasicCsrMatrix< double , int > >(
	   std::span< const std::byte >( f ) );
	 } )
	  .find( "of other parameters" ) != std::string::npos );
 }

/*--------------------------------------------------------------------------*/
/*------------------------------- CEREAL -----------------------------------*/
/*--------------------------------------------------------------------------*/

ADS_TEST( "persistence-cereal" )
{
#if defined( ADS_WITH_CEREAL )
 // the structures in an archive of each kind, next to other data
 const BitVector b = randomBits( 9000 , 3 , 31 );
 const RankSelect r( b );
 const auto x = sortedRandom( 2000 , 1000000 , 37 );
 const EliasFano e( x );
 std::vector< std::uint64_t > keys( x.begin() , x.end() );
 keys.erase( std::unique( keys.begin() , keys.end() ) , keys.end() );
 const BinaryFuseFilter< std::uint64_t > f( keys );
 const RecSplit< std::uint64_t > h( keys );
 const auto check = [ & ]( auto out , auto in ) {
  std::stringstream s;
  {
   decltype( out( s ) ) a = out( s );
   const int before = 17;
   a( before , b , r , e , f , h );
   }
  decltype( in( s ) ) a = in( s );
  int before = 0;
  BitVector b2;
  RankSelect r2;
  EliasFano e2;
  BinaryFuseFilter< std::uint64_t > f2;
  RecSplit< std::uint64_t > h2;
  a( before , b2 , r2 , e2 , f2 , h2 );
  CHECK( before == 17 && b2 == b && sameRanks( r2 , r ) && e2.decode() == x );
  for( const auto k : keys )
   CHECK( f2.maybe( k ) && h2( k ) == h( k ) );
  };
 check(
   []( std::ostream & s ) { return( cereal::BinaryOutputArchive( s ) ); } ,
   []( std::istream & s ) { return( cereal::BinaryInputArchive( s ) ); } );
 check(
   []( std::ostream & s ) {
    return( cereal::PortableBinaryOutputArchive( s ) );
    } ,
   []( std::istream & s ) {
    return( cereal::PortableBinaryInputArchive( s ) );
    } );
 // the vector of bits in the layout of sdsl-lite: the width 1 in a byte,
 // the factor 1.5 in a float, the bits in 8 bytes, then the words
 {
  std::stringstream s;
  {
   cereal::BinaryOutputArchive a( s );
   a( b );
   }
  const std::string w = s.str();
  CHECK( w.size() == 1 + 4 + 8 + 8 * ( ( b.size() + 63 ) / 64 ) );
  float g;
  std::uint64_t n;
  std::memcpy( &g , w.data() + 1 , 4 );
  std::memcpy( &n , w.data() + 5 , 8 );
  CHECK( w[ 0 ] == 1 && g == 1.5f && n == b.size() );
  CHECK( std::memcmp( w.data() + 13 , b.words().data() ,
		      w.size() - 13 ) == 0 );
  }
 // the blocks of a VectorQuotientFilter by their fields, in a portable
 // archive of the other byte order
 {
  using Q = VectorQuotientFilter< std::uint64_t , std::uint16_t >;
  Q q( keys.size() );
  for( const auto k : keys )
   ( void )q.insert( k );
  using PO = cereal::PortableBinaryOutputArchive;
  using PI = cereal::PortableBinaryInputArchive;
  const bool big = std::endian::native == std::endian::little;
  std::stringstream s;
  {
   PO a( s , big ? PO::Options::BigEndian() : PO::Options::LittleEndian() );
   a( q );
   }
  PI a( s );  // which swaps by the order that the archive names
  Q q2;
  a( q2 );
  bool same = q2.size() == q.size();
  for( const auto k : keys )
   same = same && q2.maybe( k ) &&
	  ( q2.maybe( k ^ 0x5555 ) == q.maybe( k ^ 0x5555 ) );
  CHECK( same );
  }
 // two sketches of streams in a binary archive
 {
  UltraLogLog< std::uint64_t > u( 8 );
  CountMinSketch< std::uint64_t > c( 64 , 3 );
  for( const auto x : keys ) {
   u.insert( x );
   c.insert( x );
   }
  std::stringstream s;
  {
   cereal::BinaryOutputArchive a( s );
   a( u , c );
   }
  cereal::BinaryInputArchive a( s );
  UltraLogLog< std::uint64_t > u2;
  CountMinSketch< std::uint64_t > c2;
  a( u2 , c2 );
  CHECK( u2 == u && u2.estimate() == u.estimate() && c2 == c );
  }
 // a JSON archive, by the names of the members
 {
  std::stringstream s;
  {
   cereal::JSONOutputArchive a( s );
   a( cereal::make_nvp( "bits" , BitVector( "10110" ) ) ,
      cereal::make_nvp( "rs" , r ) );
   }
  CHECK( s.str().find( "\"m_size\": 5" ) != std::string::npos );
  cereal::JSONInputArchive a( s );
  BitVector b3;
  RankSelect r3;
  a( b3 , r3 );
  CHECK( b3 == BitVector( "10110" ) && sameRanks( r3 , r ) );
  }
 // an invariant broken: a bit past the size
 {
  std::stringstream s;
  {
   cereal::BinaryOutputArchive a( s );
   a( b );
   }
  std::string w = s.str();
  w.back() = char( 0xFF );
  std::stringstream t( w );
  cereal::BinaryInputArchive a( t );
  BitVector z;
  CHECK_THROWS( a( z ) , PersistError );
  }
 #if defined( ADS_WITH_SDSL )
 // the vectors of bits of sdsl-lite read by ADS, and the other way
 {
  sdsl::bit_vector v( 1000 , 0 );
  for( std::size_t i = 0 ; i < v.size() ; i += 3 )
   v[ i ] = 1;
  std::stringstream s;
  {
   cereal::BinaryOutputArchive a( s );
   a( v );
   a( b );
   }
  cereal::BinaryInputArchive a( s );
  BitVector u;
  sdsl::bit_vector c;
  a( u , c );
  CHECK( u.size() == v.size() && c.size() == b.size() );
  for( std::size_t i = 0 ; i < v.size() ; ++i )
   CHECK( u[ i ] == bool( v[ i ] ) );
  for( std::size_t i = 0 ; i < b.size() ; ++i )
   CHECK( bool( c[ i ] ) == b[ i ] );
  }
 #endif
#endif
 }

//@MORETESTS@

/*--------------------------------------------------------------------------*/

int main( int argc , char ** argv )
{
 return( ADS::test::main( argc , argv ) );
 }

/*--------------------------------------------------------------------------*/
/*------------------- End File engineered_persistence.cpp ------------------*/
/*--------------------------------------------------------------------------*/
