/*--------------------------------------------------------------------------*/
/*--------------------------- File widths.cpp ------------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * Tests of the widths, beyond the book: the limits of the representations
 * that ADS checks in every build (`checkLimit()`, `narrow()` and
 * `ADS_REQUIRE_LIMIT` of Contract.h), each met on a few items through the
 * cap of the tests, `detail::limitCap`; the filters on storage of 32 and 64
 * bits, whose places must take at most the 64 bits of a hash; the counts
 * of the counting quotient filter, which saturate instead of wrapping; the
 * overhead of `ConsensusRecSplit`, whose fragments must fit in a word; the
 * random bits of the Monte Carlo algorithms. They pass at every level of
 * the contracts, since a limit is not one.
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

#include "ADS/algorithm/MonteCarlo.h"
#include "ADS/compression/FMIndex.h"
#include "ADS/compression/HuffmanFMIndex.h"
#include "ADS/compression/LZ77Linear.h"
#include "ADS/compression/LZBicriteria.h"
#include "ADS/concurrent/ConcurrentUnionFind.h"
#include "ADS/dictionary/ConsensusRecSplit.h"
#include "ADS/dictionary/FingerprintPerfectHash.h"
#include "ADS/dictionary/MinimalPerfectHash.h"
#include "ADS/dictionary/PerfectHashing.h"
#include "ADS/dictionary/PtrHash.h"
#include "ADS/dictionary/RecSplit.h"
#include "ADS/dictionary/UniversalHashing.h"
#include "ADS/graph/GraphBuilder.h"
#include "ADS/graph/GridGraph.h"
#include "ADS/graph/PackedGraph.h"
#include "ADS/graph/StaticGraph.h"
#include "ADS/mfset/RemUnionFind.h"
#include "ADS/numeric/DynamicCsr.h"
#include "ADS/numeric/RandomGenerators.h"
#include "ADS/search/CompressedPGMIndex.h"
#include "ADS/search/PGMIndex.h"
#include "ADS/search/WordRangeMinimum.h"
#include "ADS/set/BinaryFuseFilter.h"
#include "ADS/set/CountingQuotientFilter.h"
#include "ADS/set/MementoFilter.h"
#include "ADS/set/MinHashSketch.h"
#include "ADS/set/VectorQuotientFilter.h"
#include "ADS/string/SuffixArray.h"
#include "ADS/string/SuffixSorting.h"
#include "ADS/succinct/EliasFanoGraph.h"
#include "ADS/succinct/HuffmanWaveletTree.h"
#include "ADS/succinct/LAVector.h"
#include "ADS/succinct/PartitionedEliasFano.h"

#include <climits>
#include <cstdint>
#include <limits>
#include <numeric>
#include <random>
#include <stdexcept>
#include <string>
#include <tuple>
#include <vector>

/*--------------------------------------------------------------------------*/
/*--------------------------------- TESTS ----------------------------------*/
/*--------------------------------------------------------------------------*/

using namespace ADS;

// true if f() throws std::length_error with the sizes capped at cap, and
// runs with the cap lifted: the limit, not another check, stopped it
template< class F >
static bool atLimit( std::uint64_t cap , F && f )
{
 const std::uint64_t old = detail::limitCap;
 detail::limitCap = cap;
 bool thrown = false;
 try {
  f();
  }
 catch( const std::length_error & ) {
  thrown = true;
  }
 detail::limitCap = old;
 f();
 return( thrown );
 }

// narrow() and checkLimit() at the edges of the types, in every build
ADS_TEST( "narrow" )
{
 CHECK( narrow< std::uint32_t >( std::uint64_t( UINT32_MAX ) , "" ) ==
	UINT32_MAX );
 CHECK_THROWS( ( void )narrow< std::uint32_t >(
		 std::uint64_t( UINT32_MAX ) + 1 , "" ) ,
	       std::length_error );
 CHECK( narrow< int >( std::size_t( INT_MAX ) , "" ) == INT_MAX );
 CHECK_THROWS( ( void )narrow< int >( std::size_t( INT_MAX ) + 1 , "" ) ,
	       std::length_error );
 CHECK_THROWS( ( void )narrow< std::size_t >( -1 , "" ) ,
	       std::length_error );
 CHECK( narrow< std::uint8_t >( 255 , "" ) == 255 );
 CHECK_THROWS( ( void )narrow< std::uint8_t >( 256 , "" ) ,
	       std::length_error );
 checkLimit( 5 , 5 , "" );
 checkLimit( -1 , 0 , "" );  // a negative size, left to the preconditions
 CHECK_THROWS( checkLimit( 6 , 5 , "" ) , std::length_error );
 CHECK_THROWS( [] { ADS_REQUIRE_LIMIT( 1 + 1 == 3 , "two" ); }() ,
	       std::length_error );
 bool named = false;
 try {
  checkLimit( 6 , 5 , "the limit of the test" );
  }
 catch( const std::length_error & e ) {
  named = std::string( e.what() ).find( "the limit of the test" ) !=
	  std::string::npos;
  }
 CHECK( named );
 }

// each stated limit of a width, met through the cap of the tests: the
// build throws std::length_error, and with the cap lifted it runs
ADS_TEST( "limits-every-build" )
{
 const std::string s = "abracadabra";
 std::vector< std::uint64_t > K( 40 );
 std::iota( K.begin() , K.end() , std::uint64_t( 1 ) );
 const std::uint64_t n = K.size();
 // the texts
 CHECK( atLimit( s.size() - 1 , [ & ] { FMIndex f( s ); } ) );
 CHECK( atLimit( s.size() - 1 , [ & ] { HuffmanFMIndex f( s ); } ) );
 CHECK( atLimit( s.size() - 1 ,
		 [ & ] { ( void )lz77ParseLinear( s ); } ) );
 CHECK( atLimit( s.size() - 1 , [ & ] {
  ( void )lzBicriteriaParse( s , LZBicriteriaGoal::time , 1000 );
  } ) );
 CHECK( atLimit( s.size() - 1 ,
		 [ & ] { ( void )suffixArrayDoubling( s ); } ) );
 CHECK( atLimit( s.size() - 1 ,
		 [ & ] { ( void )suffixArray< std::uint32_t >( s ); } ) );
 // the functions of the keys
 CHECK( atLimit( n - 1 ,
		 [ & ] { MinimalPerfectHash< std::uint64_t > h( K ); } ) );
 CHECK( atLimit( n - 1 , [ & ] { PtrHash< std::uint64_t > h( K ); } ) );
 CHECK( atLimit( n - 1 , [ & ] { RecSplit< std::uint64_t > h( K ); } ) );
 CHECK( atLimit( n - 1 , [ & ] {
  ConsensusRecSplit< std::uint64_t , 64 > h( K , 0.5 );
  } ) );
 CHECK( atLimit( n - 1 ,
		 [ & ] { FingerprintPerfectHash< std::uint64_t > h( K ); } ) );
 CHECK( atLimit( n - 1 , [ & ] {
  OrderedMinimalPerfectHash< std::uint64_t > h( K );
  } ) );
 CHECK( atLimit( 15 , [] { DotProductHash h( 16 , 2 ); } ) );
 // the filters and the sketches
 CHECK( atLimit( n - 1 ,
		 [ & ] { BinaryFuseFilter< std::uint64_t > f( K ); } ) );
 CHECK( atLimit( 63 ,
		 [] { CountingQuotientFilter< std::uint64_t > f( 10 ); } ) );
 CHECK( atLimit( 63 , [] { MementoFilter<> f( 10 ); } ) );
 CHECK( atLimit( 63 , [] { MinHashSketch< std::uint64_t > m( 64 ); } ) );
 CHECK( atLimit( 9 , [] { VectorQuotientFilter< std::uint64_t > f( 10 ); } ) );
 // the succinct structures
 CHECK( atLimit( n - 1 , [ & ] { LAVector v( K ); } ) );
 CHECK( atLimit( 0 , [ & ] { PartitionedEliasFano p( K ); } ) );
 CHECK( atLimit( n - 1 , [ & ] { PGMIndex< std::uint64_t > p( K ); } ) );
 CHECK( atLimit( n - 1 ,
		 [ & ] { CompressedPGMIndex< std::uint64_t > p( K ); } ) );
 CHECK( atLimit( n - 1 ,
		 [ & ] { WordRangeMinimum< std::uint64_t > w( K ); } ) );
 {
  std::vector< std::uint32_t > X( 40 );
  for( std::size_t i = 0 ; i < X.size() ; ++i )
   X[ i ] = std::uint32_t( i % 5 );
  CHECK( atLimit( X.size() - 1 , [ & ] {
   HuffmanWaveletTree w{ std::span< const std::uint32_t >( X ) };
   } ) );
  }
 {
  const std::vector< std::vector< std::size_t > > A = { { 1 } , { 2 } ,
							 { 0 } };
  CHECK( atLimit( 2 , [ & ] { EliasFanoGraph e( A ); } ) );
  }
 // the graphs, the sets and the samplers
 CHECK( atLimit( 9 , [] { RemUnionFind u( 10 ); } ) );
 CHECK( atLimit( 9 , [] { ConcurrentUnionFind u( 10 ); } ) );
 CHECK( atLimit( 9 , [] { PackedGraph< int > g( 10 ); } ) );
 CHECK( atLimit( 11 , [] { GridGraph< double > g( 3 , 4 ); } ) );
 CHECK( atLimit( 2 , [] {
  StaticGraph< int > g( 3 , { { 0 , 1 , 1 } , { 1 , 2 , 1 } } , false );
  } ) );
 CHECK( atLimit( 1 , [] {
  GraphBuilder< int > b( 4 );
  b.addEdge( 0 , 1 , 1 );
  b.addEdge( 1 , 2 , 1 );
  b.addEdge( 2 , 3 , 1 );
  } ) );
 CHECK( atLimit( 2 , [] { AliasTable t( { 1 , 2 , 3 } ); } ) );
 CHECK( atLimit( 2 , [] {
  DynamicCsr< int , double > M;
  const std::vector< int > I = { 0 , 1 , 2 };
  const std::vector< double > V = { 1 , 2 , 3 };
  M.append( std::span< const int >( I ) , std::span< const double >( V ) );
  } ) );
 }

// MementoFilter on storage of 32 and 64 bits: by default the places take
// at most the 64 bits of the hash (a quotient of l bits and a fingerprint
// of at most 64 - l), and no inserted key is missed; a fingerprint asked
// for beyond them throws
ADS_TEST( "memento-wide-storage" )
{
 auto check = [ & ]< class S >( std::size_t n ) {
  MementoFilter< std::uint64_t , S > F( n );
  CHECK( F.fingerprintBits() + std::countr_zero( F.capacity() ) <= 64 );
  std::mt19937_64 g( 182 );
  std::vector< std::uint64_t > X( n );
  for( auto & x : X ) {
   x = g();
   CHECK( F.insert( x ) );
   }
  for( const auto x : X )
   CHECK( F.maybe( x ) );
  };
 check.template operator()< std::uint16_t >( 1000 );
 check.template operator()< std::uint32_t >( 1000 );
 check.template operator()< std::uint64_t >( 1000 );
 check.template operator()< std::uint64_t >( 100000 );
 CHECK_THROWS( ( MementoFilter< std::uint64_t , std::uint64_t >( 1000 , 8 ,
								  56 ) ) ,
	       std::length_error );
 }

// the counts of CountingQuotientFilter saturate: two insertions of 2^63
// copies leave the key there, with the count 2^64 - 1 (D183)
ADS_TEST( "cqf-count-saturates" )
{
 CountingQuotientFilter< std::uint64_t > F( 100 );
 const std::uint64_t half = std::uint64_t( 1 ) << 63;
 CHECK( F.insert( 7 , half ) && F.insert( 7 , half ) );
 CHECK( F.maybe( 7 ) && ( F.count( 7 ) == ~std::uint64_t( 0 ) ) );
 CHECK( F.insert( 7 , 5 ) && ( F.count( 7 ) == ~std::uint64_t( 0 ) ) );
 CountingQuotientFilter< std::uint64_t > G( 100 );
 CHECK( G.insert( 7 , half ) );
 CHECK( F.merge( G ) && F.maybe( 7 ) );
 }

// the overhead of ConsensusRecSplit bounded by K: the fragments of the
// largest nodes must fit in 63 bits (D220)
ADS_TEST( "consensus-epsilon-limit" )
{
 std::vector< std::uint64_t > K( 5000 );
 std::iota( K.begin() , K.end() , std::uint64_t( 1 ) );
 CHECK_THROWS( ( ConsensusRecSplit< std::uint64_t , 4096 >( K , 1.0 ) ) ,
	       std::length_error );
 CHECK_THROWS( ( ConsensusRecSplit< std::uint64_t , 65536 >( K , 0.05 ) ) ,
	       std::length_error );
 const ConsensusRecSplit< std::uint64_t , 4096 > H( K , 0.37 );
 std::vector< bool > hit( K.size() , false );
 for( const auto k : K ) {
  const std::size_t v = H( k );
  CHECK( ( v < K.size() ) && ! hit[ v ] );
  hit[ v ] = true;
  }
 const ConsensusRecSplit< std::uint64_t , 1024 > G( K , 1.0 );
 CHECK( G( K[ 0 ] ) < K.size() );
 }

// the Monte Carlo algorithms on a generator whose low bit is constant: the
// fair bits of std::bernoulli_distribution still see both values (D164)
ADS_TEST( "monte-carlo-bits" )
{
 struct EvenGenerator
 {
  using result_type = std::uint64_t;
  static constexpr result_type min( void ) { return( 0 ); }
  static constexpr result_type max( void ) { return( ~result_type( 0 ) ); }
  result_type operator()( void ) { return( g() << 1 ); }  // bit 0 always 0
  std::mt19937_64 g{ 164 };
  };
 EvenGenerator e;
 // the formula x_0: true on half of the assignments, so that a fair draw
 // finds it on some, and an even generator on none
 int seen = 0;
 auto f = [ & ]( const std::vector< bool > & x ) {
  seen += x[ 0 ];
  return( x[ 0 ] );
  };
 ( void )halfSatisfiable( f , 1 , 200 , e );
 CHECK( ( seen > 50 ) && ( seen < 150 ) );
 const std::vector< std::vector< int > > I = { { 1 , 0 } , { 0 , 1 } } ,
					   B = { { 1 , 2 } , { 3 , 4 } } ,
					   C = { { 1 , 2 } , { 3 , 5 } };
 CHECK( freivalds( I , B , B , 20 , e ) );
 CHECK( ! freivalds( I , B , C , 20 , e ) );
 // the majority with no overflow, on every outcome of a few draws
 std::mt19937_64 g( 1640 );
 CHECK( halfSatisfiable(
   []( const std::vector< bool > & ) { return( true ); } , 3 , 7 , g ) );
 CHECK( ! halfSatisfiable(
   []( const std::vector< bool > & ) { return( false ); } , 3 , 7 , g ) );
 }

/*--------------------------------------------------------------------------*/
/*-------------------------------- MAIN ------------------------------------*/
/*--------------------------------------------------------------------------*/

int main( int argc , char ** argv )
{
 return( ADS::test::main( argc , argv ) );
 }

/*--------------------------------------------------------------------------*/
/*--------------------------- End File widths.cpp --------------------------*/
/*--------------------------------------------------------------------------*/
