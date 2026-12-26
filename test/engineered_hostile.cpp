/*--------------------------------------------------------------------------*/
/*----------------------- File engineered_hostile.cpp ----------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * Tests of the decoders and the readers of ADS on hostile inputs, beyond
 * the book, at the level 0 of the contracts, that of a release build,
 * whatever the level of the other tests: the codes of every decoder cut at
 * every length (or at a sample of them), with bits flipped, and replaced
 * by random bytes, each of which must either decode or throw
 * `malformed_input`, never read or write out of its buffers (which the
 * sanitizers of addresses and of undefined behaviour see), loop for ever
 * or divide by 0; a length too large to hold may also throw
 * `std::bad_alloc` or `std::length_error`. The cases of the studies
 * (the stack of rANS, the Kraft sum of Huffman, the exceptions of the
 * patched packing, the end of the unary code, the phrases of the
 * bicriteria LZ, the table of FSST, the escape of PPM, the universe of
 * Elias-Fano, the archives of `LAVector` and `TritArray`, the grid maps)
 * each have a test of their own.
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

// the level of a release build, so that only the checks of the inputs are
// evaluated
#undef ADS_CONTRACTS
#define ADS_CONTRACTS 0

#include "ADSTest.h"

#include "ADS/compression/ALP.h"
#include "ADS/compression/ArithmeticCoding.h"
#include "ADS/compression/BinaryPacking.h"
#include "ADS/compression/BurrowsWheeler.h"
#include "ADS/compression/CanonicalHuffman.h"
#include "ADS/compression/FMIndex.h"
#include "ADS/compression/FSST.h"
#include "ADS/compression/FastLanes.h"
#include "ADS/compression/HuffmanCoder.h"
#include "ADS/compression/HuffmanFMIndex.h"
#include "ADS/compression/IntegerCodes.h"
#include "ADS/compression/LZBicriteria.h"
#include "ADS/compression/LempelZiv.h"
#include "ADS/compression/MoveRIndex.h"
#include "ADS/compression/PPM.h"
#include "ADS/compression/RIndex.h"
#include "ADS/compression/Rans.h"
#include "ADS/compression/StreamVByte.h"
#include "ADS/compression/Tans.h"
#include "ADS/dictionary/ConsensusRecSplit.h"
#include "ADS/dictionary/FingerprintPerfectHash.h"
#include "ADS/dictionary/MinimalPerfectHash.h"
#include "ADS/dictionary/PerfectHashing.h"
#include "ADS/dictionary/PtrHash.h"
#include "ADS/dictionary/RecSplit.h"
#include "ADS/external/Persistence.h"
#include "ADS/external/RecordFile.h"
#include "ADS/graph/GridGraph.h"
#include "ADS/graph/StaticGraph.h"
#include "ADS/numeric/CsrMatrix.h"
#include "ADS/search/CompressedPGMIndex.h"
#include "ADS/search/PGMIndex.h"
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
#include "ADS/set/RibbonFilter.h"
#include "ADS/set/UltraLogLog.h"
#include "ADS/set/VectorQuotientFilter.h"
#include "ADS/succinct/BPTree.h"
#include "ADS/succinct/BVGraph.h"
#include "ADS/succinct/BalancedParentheses.h"
#include "ADS/succinct/BitStream.h"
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
#include "ADS/succinct/TinyRankSelect.h"
#include "ADS/succinct/WaveletMatrix.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <istream>
#include <limits>
#include <map>
#include <new>
#include <optional>
#include <random>
#include <span>
#include <sstream>
#include <stdexcept>
#include <streambuf>
#include <string>
#include <string_view>
#include <tuple>
#include <vector>

/*--------------------------------------------------------------------------*/
/*------------------------------- USING ------------------------------------*/
/*--------------------------------------------------------------------------*/

using namespace ADS;

/*--------------------------------------------------------------------------*/
/*------------------------------- HELPERS ----------------------------------*/
/*--------------------------------------------------------------------------*/

/// the options of the sanitizer of addresses, read by it when it is there
/// and an unused function otherwise: an allocation too large returns null,
/// hence `std::bad_alloc`, instead of stopping the program
extern "C" const char * __asan_default_options( void )
{
 return( "allocator_may_return_null=1" );
 }

namespace
{

/// true if f() decodes, or rejects its input by `malformed_input`, or by
/// `std::bad_alloc` or `std::length_error` on a length too large to hold;
/// false on any other exception
template< class F >
bool survives( F && f )
{
 try {
  ( void )f();
  return( true );
  }
 catch( const malformed_input & ) {
  return( true );
  }
 catch( const std::bad_alloc & ) {
  return( true );
  }
 catch( const std::length_error & ) {
  return( true );
  }
 catch( ... ) {
  return( false );
  }
 }

/// true if f() throws `malformed_input`
template< class F >
bool rejects( F && f )
{
 try {
  ( void )f();
  }
 catch( const malformed_input & ) {
  return( true );
  }
 catch( ... ) {
  }
 return( false );
 }

/// the texts of the coders: empty, one byte, a run, words, skewed and
/// uniform bytes
std::vector< std::vector< std::uint8_t > > texts( void )
{
 std::vector< std::vector< std::uint8_t > > T;
 T.emplace_back();
 T.emplace_back( 1 , std::uint8_t( 'a' ) );
 T.emplace_back( 700 , std::uint8_t( 'z' ) );
 std::mt19937_64 g( 0x5eed );
 const std::string words[] = { "the " ,     "of " ,    "decoder " , "stream " ,
			       "hostile " , "input " , "bytes " };
 std::vector< std::uint8_t > w;
 while( w.size() < 3000 )
  for( const char c : words[ g() % 7 ] )
   w.push_back( std::uint8_t( c ) );
 T.push_back( w );
 std::vector< std::uint8_t > s( 2500 ) , u( 2000 );
 for( auto & x : s )
  x = std::uint8_t( std::countr_zero( g() | ( 1ull << 20 ) ) );
 for( auto & x : u )
  x = std::uint8_t( g() );
 T.push_back( s );
 T.push_back( u );
 return( T );
 }

/// the lengths at which a code of m bytes is cut: all of them up to 600,
/// and beyond it 300 of them at random and the 64 nearest to each end
std::vector< std::size_t > cuts( std::size_t m , std::mt19937_64 & g )
{
 std::vector< std::size_t > k;
 for( std::size_t i = 0 ; i < m ; ++i )
  if( ( m <= 600 ) || ( i < 64 ) || ( i + 64 >= m ) || ( g() % m < 300 ) )
   k.push_back( i );
 return( k );
 }

/// the hostile variants of the code c, each given to attempt: every cut,
/// `flips` single flips of a bit (the first 512 bits all flipped), a tenth
/// as many double flips, and a twentieth as many random strings of random
/// size, each beginning with the first `keep` bytes of c; the bytes in
/// [ lo , hi ) are never changed, so that a length of the output there
/// stays small (a decoder allocates the length that the code gives, which
/// the sanitizer of addresses stops at, instead of throwing, beyond the
/// memory)
template< class F >
void hostile( const std::vector< std::uint8_t > & c , F && attempt ,
	      std::size_t keep = 0 , std::size_t lo = 0 , std::size_t hi = 0 ,
	      std::size_t flips = 2000 )
{
 std::mt19937_64 g( 0xbad + c.size() );
 for( const std::size_t k : cuts( c.size() , g ) )
  CHECK( survives( [ & ] {
   return( attempt( std::vector< std::uint8_t >(
     c.begin() , c.begin() + std::ptrdiff_t( k ) ) ) );
   } ) );
 if( c.empty() )
  return;
 auto flip = [ & ]( std::vector< std::uint8_t > & d , std::size_t b ) {
  if( ( b / 8 < lo ) || ( b / 8 >= hi ) )
   d[ b / 8 ] ^= std::uint8_t( 1u << ( b % 8 ) );
  };
 for( std::size_t t = 0 ; t < flips ; ++t ) {
  auto d = c;
  const std::size_t b = t < std::min< std::size_t >( 512 , 8 * c.size() )
			  ? t
			  : std::size_t( g() % ( 8 * c.size() ) );
  flip( d , b );
  CHECK( survives( [ & ] { return( attempt( d ) ); } ) );
  }
 for( std::size_t t = 0 ; t < flips / 10 ; ++t ) {
  auto d = c;
  flip( d , std::size_t( g() % ( 8 * c.size() ) ) );
  flip( d , std::size_t( g() % ( 8 * c.size() ) ) );
  CHECK( survives( [ & ] { return( attempt( d ) ); } ) );
  }
 for( std::size_t t = 0 ; t < flips / 20 ; ++t ) {
  std::vector< std::uint8_t > d( g() % ( 2 * c.size() + 64 ) );
  for( auto & x : d )
   x = std::uint8_t( g() );
  for( std::size_t i = 0 ;
       ( i < std::min( keep , c.size() ) ) && ( i < d.size() ) ; ++i )
   d[ i ] = c[ i ];
  CHECK( survives( [ & ] { return( attempt( d ) ); } ) );
  }
 }

/// a bit vector of the bits of b, with the bit i flipped (none if i is
/// past them) and cut at k bits
BitVector mutated( const BitVector & b , std::size_t i , std::size_t k )
{
 BitVector r;
 for( std::size_t j = 0 ; j < std::min( k , b.size() ) ; ++j )
  r.append( Word( b[ j ] != ( j == i ) ) , 1 );
 return( r );
 }

/// the bytes of x written with the checksum made right, so that only the
/// invariants of the structure can reject them
void rechecksum( std::vector< std::byte > & f )
{
 detail::PersistChecksum c;
 c.update( f.data() , f.size() - 32 );
 detail::storeLittle( f.data() + f.size() - 24 , c.value() );
 }

/// the message of the `PersistError` of f(), empty if none
template< class F >
std::string persistMessage( F && f )
{
 try {
  f();
  }
 catch( const PersistError & e ) {
  return( e.what() );
  }
 return( "" );
 }

}  // end( namespace )

/*--------------------------------------------------------------------------*/
/*-------------------------------- TESTS -----------------------------------*/
/*--------------------------------------------------------------------------*/

// the type of the malformed inputs, a contract_violation whatever the
// level, and its message
ADS_TEST( "malformed-input" )
{
 CHECK( ( std::is_base_of_v< contract_violation , malformed_input > ));
 std::string w;
 try {
  ADS_REQUIRE_INPUT( 1 + 1 == 3 , "a test" );
  }
 catch( const malformed_input & e ) {
  w = e.what();
  }
 CHECK( w.find( "ADS: malformed input: a test" ) == 0 );
 }

// rANS: the hostile variants of the codes of the texts, the length of the
// output kept below 2^24; the table of D118, which wrote past the two stack
// arrays of 4096 slots, rejected
ADS_TEST( "hostile-rans" )
{
 for( const auto & s : texts() ) {
  const auto c = ransCompress( s );
  hostile(
    c ,
    []( const std::vector< std::uint8_t > & d ) {
     return( ransDecompress( d ) );
     } ,
    8 , 3 , 8 );
  }
 std::vector< std::uint8_t > t( 8 + 512 + 16 + 8 , 0 );
 t[ 0 ] = 1;
 for( std::size_t s = 0 ; s < 256 ; ++s )
  t[ 9 + 2 * s ] = 0x10;  // 4096 each
 CHECK( rejects( [ & ] { return( ransDecompress( t ) ); } ) );
 }

// tANS: the hostile variants; a length of a stream of 2^64 - 1, whose bytes
// rounded up wrapped to 0 (D1.2), rejected
ADS_TEST( "hostile-tans" )
{
 for( const auto & s : texts() ) {
  const auto c = tansCompress( s );
  hostile(
    c ,
    []( const std::vector< std::uint8_t > & d ) {
     return( tansDecompress( d ) );
     } ,
    8 , 3 , 8 );
  if( s.size() > 100 ) {
   auto d = c;
   for( std::size_t k = 0 ; k < 8 ; ++k )
    d[ 8 + 512 + k ] = 0xFF;
   CHECK( rejects( [ & ] { return( tansDecompress( d ) ); } ) );
   }
  }
 }

// Huffman: the hostile variants; a length of 15 bits, which shifted the
// table by a negative count, rejected
ADS_TEST( "hostile-huffman" )
{
 for( const auto & s : texts() ) {
  const auto c = huffmanCompress( s );
  hostile(
    c ,
    []( const std::vector< std::uint8_t > & d ) {
     return( huffmanDecompress( d ) );
     } ,
    8 , 3 , 8 );
  if( c.size() > 200 ) {
   auto d = c;
   d[ 9 ] = 0xFF;
   CHECK( rejects( [ & ] { return( huffmanDecompress( d ) ); } ) );
   }
  }
 }

// the binary packing and the patched one, of n integers given by the
// caller: the hostile variants; an exception at the place 200 of a block
// of 128, written past it, rejected
ADS_TEST( "hostile-binary-packing" )
{
 std::mt19937_64 g( 3 );
 for( const std::size_t n :
      { std::size_t( 0 ) , std::size_t( 100 ) , std::size_t( 1000 ) } ) {
  std::vector< std::uint32_t > x( n );
  for( auto & v : x )
   v = std::uint32_t( g() % 1000 == 0 ? g() : g() % 300 );
  for( const bool sorted : { false , true } ) {
   auto y = x;
   if( sorted )
    std::sort( y.begin() , y.end() );
   hostile( binaryPack( y , sorted ) ,
	    [ & ]( const std::vector< std::uint8_t > & d ) {
	     return( binaryUnpack( d , n , sorted ) );
	     } );
   hostile( patchedPack( y , sorted ) ,
	    [ & ]( const std::vector< std::uint8_t > & d ) {
	     return( patchedUnpack( d , n , sorted ) );
	     } );
   }
  }
 // a block of width 0 with one exception of width 8 at the place 200
 std::vector< std::uint8_t > p = { 0 , 1 , 8 , 200 , 0xFF };
 p.resize( p.size() + 8 , 0 );
 CHECK( rejects( [ & ] { return( patchedUnpack( p , 128 , false ) ); } ) );
 }

// ALP, of n values given by the caller: the hostile variants, both schemes
ADS_TEST( "hostile-alp" )
{
 std::mt19937_64 g( 5 );
 std::vector< double > dec( 2500 ) , wild( 1500 );
 for( auto & v : dec )
  v = double( g() % 100000 ) / 100.0;
 for( auto & v : wild )
  v = std::bit_cast< double >( ( g() >> 2 ) | 0x3FF0000000000000ull );
 for( const auto & x : { dec , wild } )
  hostile( alpCompress( x ) , [ & ]( const std::vector< std::uint8_t > & d ) {
   return( alpDecompress< double >( d , x.size() ) );
   } );
 }

// FastLanes, of n values given by the caller: the hostile variants of the
// three schemes
ADS_TEST( "hostile-fastlanes" )
{
 std::mt19937_64 g( 7 );
 std::vector< std::uint32_t > x( 2100 );
 for( std::size_t i = 0 ; i < x.size() ; ++i )
  x[ i ] = std::uint32_t( i / 37 * 11 + g() % 5 );
 for( const auto s :
      { FastLanesScheme::FOR , FastLanesScheme::DELTA ,
	FastLanesScheme::RLE } )
  hostile( fastLanesEncode( x , s ) ,
	   [ & ]( const std::vector< std::uint8_t > & d ) {
	    return( fastLanesDecode< std::uint32_t >( d , x.size() , s ) );
	    } );
 }

// Stream VByte, of n integers given by the caller: the hostile variants;
// the code of 64 integers with every control byte 0xFF and no bytes after,
// which the loop of 32 at a time read past (D202), rejected
ADS_TEST( "hostile-stream-vbyte" )
{
 std::mt19937_64 g( 11 );
 for( const std::size_t n :
      { std::size_t( 0 ) , std::size_t( 7 ) , std::size_t( 300 ) } ) {
  std::vector< std::uint32_t > x( n );
  for( auto & v : x )
   v = std::uint32_t( g() >> ( 32 + g() % 32 ) );
  hostile( streamVByteEncode( x ) ,
	   [ & ]( const std::vector< std::uint8_t > & d ) {
	    return( streamVByteDecode( d , n ) );
	    } );
  }
 std::vector< std::uint8_t > c( 16 + 64 , 0xFF );
 CHECK( rejects( [ & ] { return( streamVByteDecode( c , 64 ) ); } ) );
 }

// the codes of integers on a BitReader: unary, gamma, delta, Rice and
// Golomb read up to the end of every cut and flip of their bits, which
// must throw at the end instead of looping (D118, the unary code at the
// end of the bits read for ever); 64 zeros of gamma, which shifted by 64,
// rejected; the variable-byte, dense, bounded and PForDelta codes
ADS_TEST( "hostile-integer-codes" )
{
 std::mt19937_64 g( 13 );
 std::vector< std::uint64_t > x( 60 );
 for( auto & v : x )
  v = ( g() >> ( g() % 64 ) ) | 1;
 auto all = [ & ]( auto put , auto get ) {
  BitWriter w;
  for( const auto v : x )
   put( w , v );
  const BitVector b = w.bits();
  for( std::size_t t = 0 ; t < 300 ; ++t ) {
   const std::size_t i = t < 100 ? b.size() : std::size_t( g() % b.size() );
   const std::size_t k =
     t % 3 == 0 ? std::size_t( g() % ( b.size() + 1 ) ) : b.size();
   const BitVector m = mutated( b , i , k );
   CHECK( survives( [ & ] {
    BitReader r( m );
    std::uint64_t s = 0;
    while( ! r.atEnd() )
     s += get( r );
    return( s );
    } ) );
   }
  };
 all( []( BitWriter & w ,
	  std::uint64_t v ) { encodeUnary( w , v % 999 + 1 ); } ,
      []( BitReader & r ) { return( decodeUnary( r ) ); } );
 all( []( BitWriter & w , std::uint64_t v ) { encodeGamma( w , v ); } ,
      []( BitReader & r ) { return( decodeGamma( r ) ); } );
 all( []( BitWriter & w , std::uint64_t v ) { encodeDelta( w , v ); } ,
      []( BitReader & r ) { return( decodeDelta( r ) ); } );
 all(
   []( BitWriter & w ,
       std::uint64_t v ) { encodeRice( w , v % 5000 + 1 , 5 ); } ,
   []( BitReader & r ) { return( decodeRice( r , 5 ) ); } );
 all( []( BitWriter & w ,
	  std::uint64_t v ) { encodeGolomb( w , v % 5000 + 1 , 37 ); } ,
      []( BitReader & r ) { return( decodeGolomb( r , 37 ) ); } );
 BitVector z;
 z.append( 0 , 3 );
 CHECK( rejects( [ & ] {
  BitReader r( z );
  return( decodeUnary( r ) );
  } ) );
 BitVector sixty;
 sixty.append( 0 , 64 );
 sixty.append( 0 , 6 );
 sixty.append( 1 , 1 );
 sixty.append( ~Word( 0 ) , 64 );
 sixty.append( ~Word( 0 ) , 64 );
 CHECK( rejects( [ & ] {
  BitReader r( sixty );
  return( decodeGamma( r ) );
  } ) );
 // the variable-byte code cut inside a codeword
 std::vector< std::uint8_t > vb;
 encodeVByte( vb , 1ull << 40 );
 vb.pop_back();
 CHECK( rejects( [ & ] {
  std::size_t p = 0;
  return( decodeVByte( vb , p ) );
  } ) );
 // a dense code past s + c, and one cut
 std::vector< std::uint32_t > dn = { 9 , 2 };
 CHECK( rejects( [ & ] {
  std::size_t p = 0;
  return( decodeDense( dn , p , 3 , 4 ) );
  } ) );
 dn = { 5 };
 CHECK( rejects( [ & ] {
  std::size_t p = 0;
  return( decodeDense( dn , p , 3 , 4 ) );
  } ) );
 // a bounded code above its bound
 BitVector bd;
 bd.append( 7 , 3 );
 CHECK( rejects( [ & ] {
  BitReader r( bd );
  return( decodeBounded( r , 0 , 4 ) );
  } ) );
 // PForDelta: a width of 0, an escape with no exception, an exception
 // left over
 std::vector< std::uint64_t > px( 100 );
 for( auto & v : px )
  v = g() % 50 == 0 ? g() : g() % 60;
 const auto P = encodePForDelta( px , 6 );
 auto Q = P;
 Q.b = 0;
 CHECK( rejects( [ & ] { return( decodePForDelta( Q ) ); } ) );
 if( ! P.exceptions.empty() ) {
  Q = P;
  Q.exceptions.pop_back();
  CHECK( rejects( [ & ] { return( decodePForDelta( Q ) ); } ) );
  }
 Q = P;
 Q.exceptions.push_back( 1 );
 CHECK( rejects( [ & ] { return( decodePForDelta( Q ) ); } ) );
 }

// the bicriteria LZ: the hostile variants of the codes of the texts; the
// two codes of D127, a run of 100 literals into a text of 1 byte and a
// copy at distance 128 after 1 byte, and a distance of 2^64 - 1, which
// wrapped to 0 (D1.3), rejected
ADS_TEST( "hostile-lz-bicriteria" )
{
 for( const auto & t : texts() ) {
  const std::string s( t.begin() , t.end() );
  const auto P = lzBicriteriaParse(
    s , LZBicriteriaGoal::space ,
    std::numeric_limits< std::uint64_t >::max() );
  const auto C = lzBicriteriaEncode( s , P.phrases );
  std::size_t h = 0;  // the bytes of the length of the text
  ( void )decodeVByte( C , h );
  hostile(
    C ,
    []( const std::vector< std::uint8_t > & d ) {
     return( lzBicriteriaDecode( d ) );
     } ,
    h , 0 , h );
  }
 // the 3 bytes of the codes, then 100 literals, all made at once (GCC 15
 // warns, wrongly, of a write out of bounds in the resize() of 3 bytes)
 std::vector< std::uint8_t > a( 103 , std::uint8_t( 'x' ) );
 a[ 0 ] = 0x01;
 a[ 1 ] = 0x81;
 a[ 2 ] = 0x46;
 CHECK( rejects( [ & ] { return( lzBicriteriaDecode( a ) ); } ) );
 // 2 bytes: the literal x, then a copy of 1 at distance 128
 const std::vector< std::uint8_t > b = { 0x02 , 0x00 , 'x' , 0x01 , 0x80 ,
					 0x7F };
 CHECK( rejects( [ & ] { return( lzBicriteriaDecode( b ) ); } ) );
 std::vector< std::uint8_t > c = { 0x02 , 0x00 , 'x' , 0x01 };
 encodeVByte( c , ~std::uint64_t( 0 ) );
 CHECK( rejects( [ & ] { return( lzBicriteriaDecode( c ) ); } ) );
 }

// FSST: the hostile variants of the serialized table and of the codes of
// a table; the table { 1 , 12 , 'a' } of D128, a symbol of 12 bytes, and
// a final escape, rejected; tables of n symbols of 1 byte, the bytes 0 to
// n - 1, for n on both sides of 128, where the test of 4 codes at a time
// changes its form: each byte c at each place of the first two runs of 4
// codes of 0, decoded as itself below n, as the escape of the byte after
// it at 255, and rejected in between
ADS_TEST( "hostile-fsst" )
{
 std::vector< std::string > S;
 for( int i = 0 ; i < 400 ; ++i )
  S.push_back( "https://www.example.org/hostile/" + std::to_string( i * i ) );
 const FSSTTable T( S );
 hostile( T.serialize() , []( const std::vector< std::uint8_t > & d ) {
  return( FSSTTable::deserialize( d ).symbols() );
  } );
 std::vector< std::uint8_t > c;
 for( const auto & s : S )
  T.encode( s , c );
 hostile( c , [ & ]( const std::vector< std::uint8_t > & d ) {
  return( T.decode( d ) );
  } );
 const std::vector< std::uint8_t > bad = { 1 , 12 , 'a' };
 CHECK( rejects( [ & ] { return( FSSTTable::deserialize( bad ) ); } ) );
 const std::vector< std::uint8_t > esc = { 0xFF };
 CHECK( rejects( [ & ] { return( T.decode( esc ) ); } ) );
 for( const unsigned n :
      { 1u , 2u , 100u , 127u , 128u , 129u , 200u , 254u , 255u } ) {
  std::vector< std::uint8_t > t( 1 + n , 1 );
  t[ 0 ] = std::uint8_t( n );
  for( unsigned c = 0 ; c < n ; ++c )
   t.push_back( std::uint8_t( c ) );
  const FSSTTable U = FSSTTable::deserialize( t );
  for( unsigned c = 0 ; c < 256 ; ++c )
   for( std::size_t i = 0 ; i < 8 ; ++i ) {
    std::vector< std::uint8_t > y( 12 , 0 );
    y[ i ] = std::uint8_t( c );
    if( c < n ) {
     std::string s( 12 , '\0' );
     s[ i ] = char( c );
     CHECK( U.decode( y ) == s );
     }
    else if( c == FSSTTable::ESCAPE )
     CHECK( U.decode( y ) == std::string( 11 , '\0' ) );
    else
     CHECK( rejects( [ & ] { return( U.decode( y ) ); } ) );
    }
  }
 }

// PPM, of n bytes given by the caller: the hostile variants; the code of
// D130, the bytes 0 to 255 at order 0 and 64 bytes 0xFF after, decoded
// beyond its length, which divided by 0, decoded or rejected
ADS_TEST( "hostile-ppm" )
{
 for( const auto & t : texts() ) {
  if( t.size() > 1000 )
   continue;  // PPM is slow under the sanitizers
  const std::string s( t.begin() , t.end() );
  for( const int K : { 0 , 2 } )
   hostile(
     ppmEncode( s , K ) ,
     [ & ]( const std::vector< std::uint8_t > & d ) {
      return( ppmDecode( d , s.size() , K ) );
      } ,
     0 , 0 , 0 , 200 );
  }
 std::string all;
 for( int c = 0 ; c < 256 ; ++c )
  all += char( c );
 auto code = ppmEncode( all , 0 );
 code.resize( code.size() + 64 , 0xFF );
 CHECK( survives( [ & ] { return( ppmDecode( code , 400 , 0 ) ); } ) );
 }

// the arithmetic codes, of n symbols and a model given by the caller: the
// hostile variants of a static and of an adaptive code, and a string of
// bits that holds a 2
ADS_TEST( "hostile-arithmetic" )
{
 const auto t = texts()[ 3 ];
 std::map< std::uint8_t , std::uint64_t > counts;
 for( const auto c : t )
  ++counts[ c ];
 const std::span< const std::uint8_t > text( t );
 hostile( arithmeticEncode( text , counts , 32 ) ,
	  [ & ]( const std::vector< std::uint8_t > & d ) {
	   return( arithmeticDecode( std::span< const std::uint8_t >( d ) ,
				      t.size() , counts , 32 ) );
	   } );
 const std::string s( t.begin() , t.end() );
 hostile( adaptiveArithmeticEncode( s ) ,
	  [ & ]( const std::vector< std::uint8_t > & d ) {
	   return( adaptiveArithmeticDecode(
	     std::span< const std::uint8_t >( d ) , s.size() ) );
	   } );
 const std::map< char , Rational > prob = { { 'a' , Rational( 1 , 2 ) } ,
					   { 'b' , Rational( 1 , 2 ) } };
 CHECK( rejects( [ & ] {
  return( arithmeticDecodeExact( std::string( "0120" ) , 3 , prob ) );
  } ) );
 }

// the canonical code of Huffman: the bits of an incomplete code, which
// read past the symbols of a length, rejected; bzip, and the inverse
// transforms, on hostile inputs
ADS_TEST( "hostile-bzip" )
{
 const CanonicalHuffman< int > H( std::map< int , int >{ { 1 , 2 } ,
							 { 2 , 2 } } );
 const std::vector< std::uint8_t > ones = { 0xFF };
 CHECK( rejects( [ & ] { return( H.decode( ones , 1 ) ); } ) );
 CHECK( rejects( [ & ] { return( H.decode( ones , 9 ) ); } ) );
 for( const auto & t : texts() ) {
  if( t.size() > 2600 )
   continue;
  const std::string s( t.begin() , t.end() );
  // the length of the text in the first 8 bytes, the most significant
  // first
  hostile(
    bzipCompress( s , 900 ) ,
    []( const std::vector< std::uint8_t > & d ) {
     return( bzipDecompress( d ) );
     } ,
    8 , 0 , 5 , 300 );
  }
 CHECK( rejects( [ & ] { return( inverseBwt( BWT{ "abc" , 0 } ) ); } ) );
 CHECK( rejects( [ & ] { return( inverseBwt( BWT{ "abc" , 4 } ) ); } ) );
 // a last column of two cycles: aab with the $ at 1
 CHECK( survives( [ & ] { return( inverseBwt( BWT{ "aab" , 1 } ) ); } ) );
 CHECK( rejects( [ & ] {
  return( inverseMoveToFront( std::vector< std::uint8_t >{ 3 } , "ab" ) );
  } ) );
 CHECK( rejects( [ & ] {
  return( zeroRunDecode( std::vector< std::uint32_t >{ 300 } ) );
  } ) );
 CHECK( rejects( [ & ] {
  return( zeroRunDecode( std::vector< std::uint32_t >( 70 , 1 ) ) );
  } ) );
 CHECK( rejects( [ & ] { return( runLengthDecode( { { 0 , 'a' } } ) ); } ) );
 }

// the four decoders of the Lempel-Ziv phrases, which a program reads from
// a file: a copy before the start, an identifier past the dictionary
ADS_TEST( "hostile-lempel-ziv" )
{
 CHECK( rejects( [ & ] {
  return(
    lz77Decode( { LZ77Phrase{ 0 , 0 , 'a' } , LZ77Phrase{ 5 , 2 , 'b' } } ) );
  } ) );
 CHECK( rejects( [ & ] {
  return(
    lz77Decode( { LZ77Phrase{ 0 , 0 , 'a' } , LZ77Phrase{ 1 , 0 , 'b' } } ) );
  } ) );
 CHECK( rejects( [ & ] {
  return(
    lzssDecode( { LZSSPhrase{ 0 , 1 , 'a' } , LZSSPhrase{ 3 , 2 , 'x' } } ) );
  } ) );
 CHECK( rejects( [ & ] {
  return( lz78Decode( { LZ78Phrase{ 0 , 'a' } , LZ78Phrase{ 7 , 'b' } } ,
		      100 ) );
  } ) );
 CHECK( rejects(
   [ & ] { return( lzwDecode( std::vector< std::uint32_t >{ 300 } ) ); } ) );
 CHECK( rejects( [ & ] {
  return( lzwDecode( std::vector< std::uint32_t >{ 97 , 400 } ) );
  } ) );
 // random phrases: decoded or rejected
 std::mt19937_64 g( 17 );
 for( int t = 0 ; t < 300 ; ++t ) {
  std::vector< LZ77Phrase > A;
  std::vector< LZSSPhrase > B;
  std::vector< LZ78Phrase > C;
  std::vector< std::uint32_t > D;
  for( int k = 0 ; k < 20 ; ++k ) {
   const std::size_t d = g() % 30 , l = d == 0 ? 0 : g() % 10;
   A.push_back( LZ77Phrase{ d , l , char( 'a' + g() % 3 ) } );
   B.push_back( LZSSPhrase{ d , l , char( 'a' + g() % 3 ) } );
   C.push_back( LZ78Phrase{ std::size_t( g() % 25 ) , char( g() ) } );
   D.push_back( std::uint32_t( g() % 300 ) );
   }
  CHECK( survives( [ & ] { return( lz77Decode( A ) ); } ) );
  CHECK( survives( [ & ] { return( lzssDecode( B ) ); } ) );
  CHECK( survives( [ & ] { return( lz78Decode( C , 8 ) ); } ) );
  CHECK( survives( [ & ] { return( lzwDecode( D ) ); } ) );
  }
 }

// Elias-Fano: a sequence ending at 2^64 - 1, whose universe x_{n-1} + 1
// wrapped to 0 and whose bits were written out of the array (D1.1), and an
// item not below the universe given, rejected
ADS_TEST( "hostile-elias-fano" )
{
 CHECK( rejects( [ & ] {
  return( EliasFano( std::vector< std::uint64_t >{ 0 , ~0ull } ).size() );
  } ) );
 CHECK( rejects( [ & ] {
  return( EliasFano( std::vector< std::uint64_t >{ 1 , 5 , 9 } , 9 ).size() );
  } ) );
 CHECK( EliasFano( std::vector< std::uint64_t >{ 1 , 5 , 9 } ,
		   10 ).access( 2 ) ==
	9 );
 }

// the archives of LAVector and TritArray, patched with the checksum made
// right (D120): a mask that is not that of the width, integers past the
// words, a width above 56, and a last byte of trits of 255, rejected by
// their invariants instead of read past their arrays
ADS_TEST( "hostile-archives" )
{
 std::vector< std::uint64_t > x( 3000 );
 std::mt19937_64 g( 19 );
 for( std::size_t i = 0 ; i < x.size() ; ++i )
  x[ i ] = i * 1000 + g() % 900;
 const auto f = store( LAVector( x ) );
 CHECK( restore< LAVector >( std::span< const std::byte >( f ) ).size() ==
	x.size() );
 // the width, the mask and the bits of the first integers packed, three
 // numbers of 8 bytes in a row
 auto word = [ & ]( const std::vector< std::byte > & h , std::size_t o ) {
  std::uint64_t v = 0;
  for( std::size_t k = 0 ; k < 8 ; ++k )
   v |= std::uint64_t( h[ o + k ] ) << ( 8 * k );
  return( v );
  };
 auto put = [ & ]( std::vector< std::byte > & h , std::size_t o ,
		   std::uint64_t v ) {
  for( std::size_t k = 0 ; k < 8 ; ++k )
   h[ o + k ] = std::byte( v >> ( 8 * k ) );
  };
 std::size_t at = 0;
 for( std::size_t o = 0 ; ( o + 24 <= f.size() - 32 ) && ( at == 0 ) ;
      o += 8 ) {
  const std::uint64_t w = word( f , o );
  if( ( w >= 1 ) && ( w <= 56 ) && ( word( f , o + 8 ) == ( 1ull << w ) - 1 ) )
   at = o;
  }
 CHECK( at > 0 );
 if( at > 0 ) {
  auto patched = [ & ]( std::size_t o , std::uint64_t v ) {
   auto h = f;
   put( h , o , v );
   rechecksum( h );
   return( persistMessage( [ & ] {
    ( void )restore< LAVector >( std::span< const std::byte >( h ) );
    } ) );
   };
  const std::uint64_t w = word( f , at );
  CHECK( patched( at + 8 , ( 1ull << w ) - 2 )
	   .find( "the integers of a LAVector" ) != std::string::npos );
  CHECK( patched( at + 16 , word( f , at + 16 ) + 256 )
	   .find( "the integers of a LAVector" ) != std::string::npos );
  CHECK( patched( at , 60 ).find( "the integers of a LAVector" ) !=
	 std::string::npos );
  }
 // the trits 2 2 2 2 2 of a byte are 242, 200 of them from the place b:
 // the last set to 255, rejected; one before it set to 255, read in the
 // bounds of the table of the digits, as 255 modulo 243
 const TritArray t( 1000 , 2 );
 const auto h = store( t );
 std::size_t b = 0;
 while(
   ( b + 200 <= h.size() ) &&
   ! std::all_of( h.begin() + std::ptrdiff_t( b ) ,
		  h.begin() + std::ptrdiff_t( b + 200 ) ,
		  []( std::byte y ) { return( y == std::byte( 242 ) ); } ) )
  ++b;
 CHECK( b + 200 <= h.size() );
 if( b + 200 <= h.size() ) {
  auto last = h;
  last[ b + 199 ] = std::byte( 255 );
  rechecksum( last );
  CHECK( persistMessage( [ & ] {
	  ( void )restore< TritArray >( std::span< const std::byte >( last ) );
	  } )
	   .find( "the bytes of a TritArray" ) != std::string::npos );
  auto mid = h;
  mid[ b + 7 ] = std::byte( 255 );
  rechecksum( mid );
  const auto u = restore< TritArray >( std::span< const std::byte >( mid ) );
  CHECK( ( u.get( 35 ) == 0 ) && ( u.get( 36 ) == 1 ) &&
	 ( u.get( 37 ) == 1 ) && ( u.get( 40 ) == 2 ) );
  }
 }

// the grid maps of Sturtevant: a short row (which was read past its end),
// a width missing or repeated, a size below 0, too few rows, rejected; a
// right map read
ADS_TEST( "hostile-grid-map" )
{
 auto read = []( const std::string & s ) {
  std::istringstream in( s );
  return( readGridMap( in ).n() );
  };
 CHECK( read( "type octile\nheight 2\nwidth 3\nmap\n...\n.@.\n" ) == 5 );
 for( const std::string s :
      { "type octile\nheight 2\nwidth 3\nmap\n..\n...\n" ,
	"type octile\nheight 2\nheight 3\nmap\n..\n...\n" ,
	"type octile\nheight 2\nmap\n..\n...\n" ,
	"type octile\nheight -2\nwidth 3\nmap\n" ,
	"type octile\nheight 3\nwidth 3\nmap\n...\n...\n" ,
	"height 3\nwidth 3\nmap\n...\n...\n...\n" ,
	"type octile\nheight 99999\nwidth 99999\nmap\n" } )
  CHECK( rejects( [ & ] { return( read( s ) ); } ) );
 }

/*--------------------------------------------------------------------------*/
/*----------------------- THE FILES OF THE STRUCTURES ----------------------*/
/*--------------------------------------------------------------------------*/

namespace
{

/// the inverse of the odd \f$ k \f$ modulo \f$ 2^{64} \f$, by the
/// iteration of Newton, which doubles the bits that are right
constexpr std::uint64_t inverseOdd( std::uint64_t k )
{
 std::uint64_t x = k;  // right in 3 bits
 for( int i = 0 ; i < 5 ; ++i )
  x *= 2 - k * x;
 return( x );
 }

/// the word of 8 bytes at the byte \f$ o \f$ of \f$ f \f$, little-endian
std::uint64_t wordAt( const std::vector< std::byte > & f , std::size_t o )
{
 std::uint64_t v = 0;
 for( std::size_t k = 0 ; k < 8 ; ++k )
  v |= std::uint64_t( f[ o + k ] ) << ( 8 * k );
 return( v );
 }

/// the word of 8 bytes at the byte \f$ o \f$ of \f$ f \f$ set to
/// \f$ v \f$, little-endian
void putWord( std::vector< std::byte > & f , std::size_t o , std::uint64_t v )
{
 for( std::size_t k = 0 ; k < 8 ; ++k )
  f[ o + k ] = std::byte( v >> ( 8 * k ) );
 }

/// the values to which a word \f$ w \f$ of a file is set: the counts at
/// the edges where a size computed from them wraps (\f$ 2^{64} - 1 \f$,
/// \f$ 2^{64} - 63 \f$, \f$ 2^{63} \f$, the inverses of the odd sizes of
/// the blocks, whose products by them are 1), small ones, and \f$ w \f$
/// moved
std::vector< std::uint64_t > hostileValues( std::uint64_t w )
{
 constexpr std::uint64_t M = ~std::uint64_t( 0 );
 std::vector< std::uint64_t > v{ 0 ,
				 1 ,
				 2 ,
				 63 ,
				 64 ,
				 65 ,
				 std::uint64_t( 1 ) << 32 ,
				 std::uint64_t( 1 ) << 63 ,
				 M ,
				 M - 62 ,
				 M - 63 ,
				 w + 1 ,
				 w - 1 ,
				 2 * w ,
				 w / 2 };
 for( const std::uint64_t k : { 3 , 5 , 7 , 9 , 81 } )
  v.push_back( inverseOdd( k ) );
 return( v );
 }

/// the bytes \f$ b \f$ written to the file \f$ p \f$
void spill( const std::filesystem::path & p , std::span< const std::byte > b )
{
 std::ofstream out( p , std::ios::binary | std::ios::trunc );
 out.write( reinterpret_cast< const char * >( b.data() ) ,
	    std::streamsize( b.size() ) );
 }

/// the buffer of a stream that gives the bytes of a string once and cannot
/// seek, as a pipe does
class OnePass : public std::streambuf
{
 public:
 explicit OnePass( std::string & b ) {
  setg( b.data() , b.data() , b.data() + b.size() );
  }
 };

/// the failure of the test at the place \f$ \mathit{at} \f$, by the
/// exception \f$ e \f$, which is not a `PersistError`
[[noreturn]] void escaped( const std::string & at , const std::exception & e )
{
 throw( test::Failure( at + ": not a PersistError: " + e.what() ) );
 }

/// the bytes \f$ h \f$ read as a \f$ T \f$ by a buffer, audited and, if
/// its audit holds, answering \f$ q \f$: true if read, false if rejected
/// by `PersistError`; any other exception fails the test, at the place
/// \f$ \mathit{at} \f$
template< class T , class Q >
bool readsHostile( std::span< const std::byte > h , Q & q ,
		   const std::string & at )
{
 try {
  const T y = restore< T >( h );
  if( persistAudit( y ) )
   q( y );
  return( true );
  }
 catch( const PersistError & ) {
  return( false );
  }
 catch( const std::exception & e ) {
  escaped( at , e );
  }
 }

/// the bytes \f$ h \f$ read as a \f$ T \f$ by a stream that can seek and
/// by one that cannot, which read the members before the checksum: true if
/// read by both, false if rejected by `PersistError` by both; any other
/// exception fails the test, at the place \f$ \mathit{at} \f$
template< class T >
bool readsHostileStream( std::span< const std::byte > h ,
			 const std::string & at )
{
 int read = 0;
 for( const bool seeks : { true , false } )
  try {
   std::string b( reinterpret_cast< const char * >( h.data() ) , h.size() );
   if( seeks ) {
    std::istringstream s( b );
    ( void )restore< T >( s );
    }
   else {
    OnePass u( b );
    std::istream s( &u );
    ( void )restore< T >( s );
    }
   ++read;
   }
  catch( const PersistError & ) {
   }
  catch( const std::exception & e ) {
   escaped( at , e );
   }
 CHECK( read != 1 );
 return( read == 2 );
 }

/// the file \f$ p \f$ mapped as a \f$ T \f$, checked to the depth
/// \f$ v \f$, audited and, if its audit holds, answering \f$ q \f$: true
/// if read, false if rejected by `PersistError`; any other exception fails
/// the test, at the place \f$ \mathit{at} \f$
template< class T , class Q >
bool mapsHostile( const std::filesystem::path & p , Verify v , Q & q ,
		  const std::string & at )
{
 try {
  const T y = restoreMapped< T >( p , v );
  if( persistAudit( y ) )
   q( y );
  return( true );
  }
 catch( const PersistError & ) {
  return( false );
  }
 catch( const std::exception & e ) {
  escaped( at , e );
  }
 }

/// the file of \f$ x \f$ cut at every multiple of 8 bytes, every word of
/// its payload set to each of the values of hostileValues(), every byte of
/// its payload with a bit flipped, the checksum made right after each
/// change, so that only the checks of the sizes can reject it: each read by
/// a buffer (and those of the counts that wrap also by two streams and by
/// a mapping, unchecked and deep), which must read it or throw
/// `PersistError`, never read out of an array, shift out of a word or
/// divide by 0 (which the sanitizers see), nor allocate beyond the bytes
/// of the file; read and audited, it answers the queries \f$ q \f$, which
/// must read no array out of its bounds either
template< class T , class Q >
void hostileFile( const std::string & name , const T & x , Q q )
{
 using F = detail::PersistFormat;
 const auto f = store( x );
 CHECK( readsHostile< T >( f , q , name ) );
 const std::size_t P = f.size() - F::trailer;
 TempDirectory d;
 const auto p = d.path() / "h.ads";
 for( std::size_t c = 0 ; c < f.size() ; c += 8 ) {
  const std::span< const std::byte > t( f.data() , c );
  const std::string at = name + ", cut at " + std::to_string( c );
  CHECK( ! readsHostile< T >( t , q , at ) );
  CHECK( ! readsHostileStream< T >( t , at ) );
  }
 for( std::size_t o = F::header ; o + 8 <= P ; o += 8 ) {
  const std::uint64_t w = wordAt( f , o );
  for( const std::uint64_t v : hostileValues( w ) ) {
   auto h = f;
   putWord( h , o , v );
   rechecksum( h );
   const std::string at = name + ", the word at " + std::to_string( o ) +
			  " set to " + std::to_string( v );
   ( void )readsHostile< T >( h , q , at );
   if( ( v == ~std::uint64_t( 0 ) ) || ( v == inverseOdd( 81 ) ) ) {
    ( void )readsHostileStream< T >( h , at );
    spill( p , h );
    ( void )mapsHostile< T >( p , Verify::sizes , q , at );
    ( void )mapsHostile< T >( p , Verify::deep , q , at );
    }
   }
  }
 for( std::size_t i = F::header ; i < P ; ++i ) {
  auto h = f;
  h[ i ] ^= std::byte( 1u << ( i % 8 ) );
  rechecksum( h );
  ( void )readsHostile< T >(
    h , q , name + ", a bit of the byte " + std::to_string( i ) + " flipped" );
  }
 }

/// no query, for a structure that trusts its items when its audit does not
/// check them [see `persistAudit()`]
const auto kNoQuery = []( const auto & )
{ };

}  // end( namespace )

// the counts of the sizes in exact arithmetic: the units of the bits, the
// sizes plus one, the products, and none where they wrap
ADS_TEST( "hostile-files-counts" )
{
 constexpr std::uint64_t M = ~std::uint64_t( 0 );
 CHECK( persistCount( 0 , 1 , 64 ) == 0u );
 CHECK( persistCount( 1 , 1 , 64 ) == 1u );
 CHECK( persistCount( 64 , 1 , 64 ) == 1u );
 CHECK( persistCount( 65 , 1 , 64 ) == 2u );
 CHECK( persistCount( M , 1 , 64 ) == ( M >> 6 ) + 1 );
 CHECK( persistCount( M , 1 , 1 , 1 ) == std::nullopt );
 CHECK( persistCount( M - 1 , 1 , 1 , 1 ) == M );
 CHECK( persistCount( std::uint64_t( 1 ) << 63 , 2 ) == std::nullopt );
 CHECK( persistCount( inverseOdd( 81 ) , 81 ) == std::nullopt );
 CHECK( persistCount( 1000 , 81 ) == 81000u );
 CHECK( persistCount( 1001 , 5 , 64 ) == 79u );  // ceil( 5005 / 64 )
 CHECK( persistCount( M , 64 , 64 ) == M );
 CHECK( persistCount( M , 65 , 64 ) == std::nullopt );
 CHECK( persistCount( 7 , 0 , 3 , 2 ) == 2u );
 CHECK( persistCount( 7 , 1 , 0 ) == std::nullopt );
 }

namespace
{

/// a structure of a string and of bits, as a test of the reader
struct Strings
{
 static constexpr std::string_view persistName = "Strings";
 std::string s;
 std::vector< bool > b;
 template< class A >
 void persist( A & a ) {
  a( s , b );
  }
 };

}  // end( namespace )

// the reader: a string of a size of 2^40, or of the bytes left plus 1, by
// a buffer, a stream that can seek and one that cannot, rejected with no
// allocation of its size (and, where std::size_t has 32 bits, before a
// count of the bytes read wraps); a vector of bits of 2^64 - 1 bits and no
// word rejected, as its words wrap no more
ADS_TEST( "hostile-files-reader" )
{
 Strings x;
 x.s = std::string( 300 , 'a' );
 x.b = std::vector< bool >( 70 , true );
 const auto f = store( x );
 // the size of the string, the first word of the payload
 CHECK( wordAt( f , detail::PersistFormat::header ) == 300 );
 for( const std::uint64_t n :
      { std::uint64_t( 1 ) << 40 , std::uint64_t( f.size() ) ,
	~std::uint64_t( 0 ) } ) {
  auto h = f;
  putWord( h , detail::PersistFormat::header , n );
  rechecksum( h );
  CHECK( ! readsHostile< Strings >( h , kNoQuery , "a string" ) );
  CHECK( ! readsHostileStream< Strings >( h , "a string" ) );
  }
 const Strings e;
 auto g = store( e );
 // after the size 0 of the string, the size 0 of the bits, then the size
 // 0 of their words
 const std::size_t o = detail::PersistFormat::header + 8;
 CHECK( ( wordAt( g , o ) == 0 ) && ( wordAt( g , o + 8 ) == 0 ) );
 putWord( g , o , ~std::uint64_t( 0 ) );
 rechecksum( g );
 CHECK( persistMessage( [ & ] {
	 ( void )restore< Strings >( std::span< const std::byte >( g ) );
	 } )
	  .find( "the words of the bits" ) != std::string::npos );
 hostileFile( "Strings" , x , kNoQuery );
 }

// the files of the hash functions and the perfect hash functions, patched,
// cut and flipped [see hostileFile()]; read and audited, they place keys
ADS_TEST( "hostile-files-hashes" )
{
 std::mt19937_64 g( 61 );
 std::vector< std::uint64_t > keys( 200 );
 for( auto & k : keys )
  k = g() >> 4;
 std::sort( keys.begin() , keys.end() );
 keys.erase( std::unique( keys.begin() , keys.end() ) , keys.end() );
 const auto place = [ & ]( const auto & h ) {
  std::uint64_t z = 0;
  for( std::size_t i = 0 ; i < keys.size() ; i += 7 )
   z += std::uint64_t( h( keys[ i ] ) );
  CHECK( z + 1 > 0 );
  };
 hostileFile( "MinimalPerfectHash" ,
	      MinimalPerfectHash< std::uint64_t >( keys ) , place );
 hostileFile( "RecSplit" , RecSplit< std::uint64_t >( keys ) , place );
 hostileFile( "FingerprintPerfectHash" ,
	      FingerprintPerfectHash< std::uint64_t >( keys ) , place );
 hostileFile( "PtrHash" , PtrHash< std::uint64_t >( keys ) , place );
 hostileFile(
   "PtrHash of Elias-Fano" ,
   PtrHash< std::uint64_t , PtrHashBucket::Cubic , PtrHashRemap::EliasFano >(
     keys , 3.5 ) ,
   place );
 hostileFile( "ConsensusRecSplit" ,
	      ConsensusRecSplit< std::uint64_t , 16 >( keys , 0.1 ) , place );
 hostileFile( "OrderedMinimalPerfectHash" ,
	      OrderedMinimalPerfectHash< std::uint64_t >( keys ) , place );
 std::vector< std::uint64_t > small( keys.begin() , keys.begin() + 40 );
 for( auto & k : small )
  k %= ( std::uint64_t( 1 ) << 60 );
 hostileFile( "PerfectHashTable" , PerfectHashTable( small ) ,
	      [ & ]( const PerfectHashTable & t ) {
	       for( const auto k : small )
		( void )t.contains( k + 1 );
	       } );
 }

// the files of the filters and of the sketches, patched, cut and flipped
// [see hostileFile()]; read and audited, they answer queries
ADS_TEST( "hostile-files-filters" )
{
 std::mt19937_64 g( 67 );
 std::vector< std::uint64_t > keys( 150 );
 for( auto & k : keys )
  k = g() >> 20;
 std::sort( keys.begin() , keys.end() );
 keys.erase( std::unique( keys.begin() , keys.end() ) , keys.end() );
 const auto fill = [ & ]( auto f ) {
  for( const auto k : keys )
   f.insert( k );
  return( f );
  };
 const auto maybe = [ & ]( const auto & f ) {
  for( std::size_t i = 0 ; i < keys.size() ; i += 5 )
   ( void )f.maybe( keys[ i ] + ( i % 2 ) );
  };
 const auto ranges = [ & ]( const auto & f ) {
  for( std::size_t i = 0 ; i < keys.size() ; i += 5 )
   ( void )f.mayContain( keys[ i ] , keys[ i ] + 100 );
  };
 hostileFile( "BloomFilter" ,
	      fill( BloomFilter< std::uint64_t >( 1000 , 5 ) ) ,
	      maybe );
 hostileFile( "BlockedBloomFilter" ,
	      fill( BlockedBloomFilter< std::uint64_t >( keys.size() ) ) ,
	      maybe );
 hostileFile( "PartitionedBloomFilter" ,
	      fill( PartitionedBloomFilter< std::uint64_t >( 1024 , 4 ) ) ,
	      maybe );
 hostileFile( "SpectralBloomFilter" ,
	      fill( SpectralBloomFilter< std::uint64_t >( 1024 , 4 ) ) ,
	      [ & ]( const auto & f ) { ( void )f.count( keys[ 0 ] ); } );
 auto C = CuckooFilter< std::uint64_t >( keys.size() );
 for( const auto k : keys )
  ( void )C.insert( k );
 hostileFile( "CuckooFilter" , C , maybe );
 hostileFile( "CountingQuotientFilter" ,
	      fill( CountingQuotientFilter< std::uint64_t >( keys.size() ) ) ,
	      [ & ]( const auto & f ) {
	       for( std::size_t i = 0 ; i < keys.size() ; i += 5 )
		( void )f.count( keys[ i ] );
	       } );
 hostileFile( "VectorQuotientFilter" ,
	      fill( VectorQuotientFilter< std::uint64_t >( keys.size() ) ) ,
	      maybe );
 hostileFile( "RibbonFilter" , RibbonFilter< std::uint64_t >( keys ) , maybe );
 hostileFile( "BinaryFuseFilter" , BinaryFuseFilter< std::uint64_t >( keys ) ,
	      maybe );
 hostileFile( "GrafiteFilter" , GrafiteFilter<>( keys ) , ranges );
 hostileFile( "BucketingFilter" , BucketingFilter<>( keys ) , ranges );
 hostileFile( "MementoFilter" , fill( MementoFilter<>( keys.size() ) ) ,
	      ranges );
 hostileFile( "CountMinSketch" ,
	      fill( CountMinSketch< std::uint64_t >( 64 , 4 ) ) ,
	      [ & ]( const auto & f ) { ( void )f.estimate( keys[ 0 ] ); } );
 hostileFile( "MinHashSketch" , fill( MinHashSketch< std::uint64_t >( 64 ) ) ,
	      [ & ]( const auto & f ) { ( void )f.jaccard( f ); } );
 hostileFile( "UltraLogLog" , fill( UltraLogLog< std::uint64_t >( 6 ) ) ,
	      [ & ]( const auto & f ) { ( void )f.estimateML(); } );
 }

// the files of the bit vectors, of the arrays of integers and of the
// structures of ranks and selects, patched, cut and flipped [see
// hostileFile()]; read and audited, they answer their queries
ADS_TEST( "hostile-files-succinct" )
{
 std::mt19937_64 g( 71 );
 BitVector b;
 for( std::size_t i = 0 ; i < 700 ; ++i )
  b.push_back( g() % 3 == 0 );
 std::vector< std::uint64_t > x( 120 );
 for( std::size_t i = 0 ; i < x.size() ; ++i )
  x[ i ] = i * 1000 + g() % 900;
 const auto items = []( const auto & y ) {
  for( std::size_t i = 0 ; i < y.size() ; i += 7 )
   ( void )y[ i ];
  };
 const auto ranks = []( const auto & y ) {
  for( std::size_t i = 0 ; i <= y.size() ; i += 13 )
   ( void )y.rank1( i );
  for( std::size_t k = 1 ; k <= y.ones() ; k += 11 )
   ( void )y.select1( k );
  for( std::size_t k = 1 ; k + y.ones() <= y.size() ; k += 11 )
   ( void )y.select0( k );
  };
 hostileFile( "BitVector" , b , items );
 hostileFile( "RankSelect" , RankSelect( b ) , ranks );
 hostileFile( "CompactRankSelect" , CompactRankSelect( b ) , ranks );
 hostileFile( "InterleavedRankSelect" , InterleavedRankSelect( b ) , ranks );
 hostileFile( "TinyRankSelect" , detail::BasicTinyRankSelect<>( b ) , ranks );
 hostileFile( "RRRBitVector" , RRRBitVector( b ) , ranks );
 hostileFile( "EliasFano" , EliasFano( x ) , items );
 hostileFile( "PartitionedEliasFano" , PartitionedEliasFano( x ) ,
	      [ & ]( const PartitionedEliasFano & y ) {
	       for( std::size_t i = 0 ; i < y.size() ; i += 7 )
		( void )y.access( i );
	       ( void )y.nextGEQ( 5000 );
	       } );
 hostileFile( "LAVector" , LAVector( x ) , items );
 hostileFile( "PackedArray" , PackedArray< 4 >( 300 , 9 ) ,
	      []( const PackedArray< 4 > & y ) {
	       for( std::size_t i = 0 ; i < y.size() ; i += 7 )
		( void )y.get( i );
	       } );
 hostileFile( "TritArray" , TritArray( 301 , 1 ) , []( const TritArray & y ) {
  for( std::size_t i = 0 ; i < y.size() ; i += 7 )
   ( void )y.get( i );
  } );
 }

// the files of the wavelet structures, of the trees and of the succinct
// graphs, patched, cut and flipped [see hostileFile()]; read and audited,
// they answer their queries
ADS_TEST( "hostile-files-trees" )
{
 std::mt19937_64 g( 73 );
 std::vector< std::uint64_t > x( 150 );
 for( auto & v : x )
  v = g() % 13;
 std::vector< std::uint32_t > y( 150 );
 for( auto & v : y )
  v = std::uint32_t( g() % 9 );
 hostileFile( "WaveletMatrix" , WaveletMatrix( x ) ,
	      []( const WaveletMatrix & w ) {
	       for( std::size_t i = 0 ; i < w.size() ; i += 7 )
		( void )w.rank( w.access( i ) , i );
	       } );
 hostileFile( "HuffmanWaveletTree" , HuffmanWaveletTree<>( y ) ,
	      []( const HuffmanWaveletTree<> & w ) {
	       for( std::size_t i = 0 ; i < w.size() ; i += 7 )
		( void )w.rank( w.access( i ) , i );
	       } );
 std::vector< std::vector< std::size_t > > c( 120 );
 for( std::size_t v = 1 ; v < c.size() ; ++v )
  c[ g() % v ].push_back( v );
 hostileFile( "LoudsTree" , LoudsTree( c ) , []( const LoudsTree & t ) {
  for( std::size_t v = 0 ; v < t.size() ; v += 5 )
   ( void )t.degree( v );
  } );
 hostileFile( "BPTree" , BPTree( c ) , []( const BPTree & t ) {
  for( std::size_t v = 0 ; v < t.size() ; v += 5 )
   ( void )t.subtreeSize( v );
  } );
 hostileFile( "BalancedParentheses" ,
	      BalancedParentheses( BitVector( "1101100100" ) ) ,
	      []( const BalancedParentheses & t ) {
	       for( std::size_t i = 0 ; i < t.size() ; ++i )
		( void )t.excess( i );
	       ( void )t.findClose( 0 );
	       } );
 hostileFile( "JacobsonTree" , JacobsonTree( BitVector( "11011000100" ) ) ,
	      kNoQuery );
 std::vector< std::pair< std::size_t , std::size_t > > e;
 for( std::size_t v = 0 ; v < c.size() ; ++v )
  for( const auto w : c[ v ] )
   e.emplace_back( v , w );
 hostileFile( "K2Tree" , K2Tree( c.size() , e ) , []( const K2Tree & t ) {
  for( std::size_t v = 0 ; v + 1 < t.order() ; v += 5 )
   ( void )t.hasEdge( v , v + 1 );
  } );
 const auto successors = []( const auto & h ) {
  for( std::size_t v = 0 ; v < h.order() ; v += 5 )
   ( void )h.successors( v );
  };
 hostileFile( "BVGraph" , BVGraph( c ) , successors );
 hostileFile( "EliasFanoGraph" , EliasFanoGraph( c ) , successors );
 const std::vector< std::uint64_t > p{ 0 , 3 , 5 , 9 } , q{ 4 , 0 , 7 , 2 };
 const std::vector< std::uint32_t > tg{ 1 , 2 , 3 , 4 };
 hostileFile( "MoveStructure" , MoveStructure( p , q , tg , 12 ) ,
	      []( const MoveStructure & m ) {
	       for( std::size_t i = 0 ; i < m.intervals() ; ++i )
		( void )m.move( m.start( i ) , i );
	       } );
 }

// the files of the text indexes, of the learned indexes, of the graph and
// of the matrix in compressed rows, patched, cut and flipped [see
// hostileFile()]; read and audited, they answer their queries
ADS_TEST( "hostile-files-indexes" )
{
 std::mt19937_64 g( 79 );
 std::string t( 160 , 'a' );
 for( auto & c : t )
  c = char( 'a' + g() % 4 );
 const auto count = []( const auto & x ) {
  for( const std::string w : { "a" , "ab" , "cab" , "dddd" } )
   ( void )x.count( w );
  };
 hostileFile( "FMIndex" , FMIndex( t , 8 , 4 ) , [ & ]( const FMIndex & x ) {
  count( x );
  ( void )x.locate( "ab" );
  } );
 hostileFile( "HuffmanFMIndex" , HuffmanFMIndex<>( t , 4 ) ,
	      [ & ]( const HuffmanFMIndex<> & x ) {
	       count( x );
	       ( void )x.extract( 0 , 4 );
	       } );
 hostileFile( "RIndex" , RIndex( t ) , [ & ]( const RIndex & x ) {
  count( x );
  ( void )x.locate( "ab" );
  } );
 hostileFile( "MoveRIndex" , MoveRIndex( t ) , count );
 std::vector< std::uint64_t > k( 200 );
 for( std::size_t i = 0 ; i < k.size() ; ++i )
  k[ i ] = i * 37 + g() % 30;
 const auto bound = [ & ]( const auto & x ) {
  for( std::size_t i = 0 ; i < k.size() ; i += 9 )
   ( void )x.lowerBound( k[ i ] + 1 );
  };
 hostileFile( "PGMIndex" , PGMIndex< std::uint64_t >( k ) , bound );
 hostileFile( "CompressedPGMIndex" , CompressedPGMIndex< std::uint64_t >( k ) ,
	      bound );
 std::vector< std::pair< int , int > > E;
 for( int i = 0 ; i < 150 ; ++i ) {
  const int u = int( g() % 40 ) , v = int( g() % 40 );
  if( u != v )
   E.emplace_back( u , v );
  }
 const auto degrees = []( const auto & h ) {
  for( int v = 0 ; v < h.n() ; ++v )
   ( void )h.degree( v );
  };
 hostileFile( "StaticGraph" , StaticGraph<>( 40 , E ) , degrees );
 hostileFile( "StaticGraph, undirected" , StaticGraph<>( 40 , E , false ) ,
	      degrees );
 std::vector< std::tuple< std::size_t , std::size_t , double > > T;
 for( int i = 0 ; i < 150 ; ++i )
  T.emplace_back( g() % 30 , g() % 20 , double( i ) );
 hostileFile( "CsrMatrix" , CsrMatrix( 30 , 20 , T ) ,
	      []( const CsrMatrix & A ) {
  const std::size_t m = std::min< std::size_t >( A.rows() , 30 ) ,
		    n = std::min< std::size_t >( A.cols() , 20 );
  for( std::size_t i = 0 ; i < m ; ++i )
   for( std::size_t j = 0 ; j < n ; ++j )
    ( void )A.get( i , j );
  } );
 }

// the deep verify of a mapped file: a graph whose head is past its nodes
// and a matrix whose column is past its columns, with the checksum made
// right, mapped with their sizes checked and refused by their audits
ADS_TEST( "hostile-files-deep" )
{
 // the heads 3 3 3 and the columns 2 2 2, which no other array holds
 const StaticGraph<> G(
   4 ,
   std::vector< std::pair< int , int > >{ { 0 , 3 } , { 1 , 3 } ,
					  { 2 , 3 } } );
 const CsrMatrix A(
   3 , 3 ,
   std::vector< std::tuple< std::size_t , std::size_t , double > >{
     { 0 , 2 , 1.0 } , { 1 , 2 , 2.0 } , { 2 , 2 , 3.0 } } );
 TempDirectory d;
 const auto p = d.path() / "x.ads";
 // the first of three items v in a row, of 8 or 4 bytes, set to 9
 const auto patched = [ & ]( const auto & x , std::uint64_t v ) {
  auto f = store( x );
  for( const std::size_t w : { 8 , 4 } )
   for( std::size_t o = detail::PersistFormat::header ;
	o + 3 * w <= f.size() - detail::PersistFormat::trailer ; o += w ) {
    bool all = true;
    for( std::size_t k = 0 ; ( k < 3 * w ) && all ; ++k )
     all = ( f[ o + k ] == std::byte( k % w == 0 ? v : 0 ) );
    if( all ) {
     f[ o ] = std::byte( 9 );
     rechecksum( f );
     spill( p , f );
     return( true );
     }
    }
  return( false );
  };
 using G0 = StaticGraph<>;
 CHECK( patched( G , 3 ) );
 CHECK( restoreMapped< G0 >( p ).n() == 4 );  // its sizes are right
 CHECK( ! persistAudit( restoreMapped< G0 >( p , Verify::checksum ) ) );
 CHECK(
   persistMessage( [ & ] { ( void )restoreMapped< G0 >( p , Verify::deep ); } )
     .find( "the items break an invariant" ) != std::string::npos );
 store( G , p );
 CHECK( restoreMapped< G0 >( p , Verify::deep ).arcs() == 3 );
 CHECK( patched( A , 2 ) );
 CHECK( persistMessage(
	  [ & ] { ( void )restoreMapped< CsrMatrix >( p , Verify::deep ); } )
	  .find( "the items break an invariant" ) != std::string::npos );
 }

/*--------------------------------------------------------------------------*/
/*-------------------------------- MAIN ------------------------------------*/
/*--------------------------------------------------------------------------*/

int main( int argc , char ** argv )
{
 return( ADS::test::main( argc , argv ) );
 }

/*--------------------------------------------------------------------------*/
/*--------------------- End File engineered_hostile.cpp --------------------*/
/*--------------------------------------------------------------------------*/
