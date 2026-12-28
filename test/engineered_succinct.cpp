/*--------------------------------------------------------------------------*/
/*---------------------- File engineered_succinct.cpp ----------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * Tests of the engineered succinct structures and codes, beyond the book:
 * the compact rank and select and the wavelet matrix, against a scan, and
 * the coders of
 * Huffman and rANS, by their round trip and their size against the
 * entropy, and Stream VByte, FastLanes, ALP and FSST, by their round trips
 * and their sizes, at the level 3 of the contracts.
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

#include "ADS/compression/ALP.h"
#include "ADS/compression/ArithmeticCoding.h"
#include "ADS/compression/BinaryPacking.h"
#include "ADS/compression/DirectAccessCodes.h"
#include "ADS/compression/Entropy.h"
#include "ADS/compression/FSST.h"
#include "ADS/compression/FastLanes.h"
#include "ADS/compression/HuffmanCoder.h"
#include "ADS/compression/FMIndex.h"
#include "ADS/compression/HuffmanFMIndex.h"
#include "ADS/compression/MoveRIndex.h"
#include "ADS/compression/RIndex.h"
#include "ADS/compression/LZ77Linear.h"
#include "ADS/compression/LZBicriteria.h"
#include "ADS/compression/Rans.h"
#include "ADS/compression/StreamVByte.h"
#include "ADS/compression/Tans.h"
#include "ADS/set/SortedIntersection.h"
#include "ADS/succinct/CompactRankSelect.h"
#include "ADS/succinct/EliasFano.h"
#include "ADS/succinct/HuffmanWaveletTree.h"
#include "ADS/succinct/InterleavedRankSelect.h"
#include "ADS/succinct/LAVector.h"
#include "ADS/succinct/MoveStructure.h"
#include "ADS/succinct/PartitionedEliasFano.h"
#include "ADS/succinct/RRRBitVector.h"
#include "ADS/succinct/RankSelect.h"
#include "ADS/succinct/SelectDirectory.h"
#include "ADS/succinct/TinyRankSelect.h"
#include "ADS/succinct/WaveletMatrix.h"

#include <algorithm>
#include <bit>
#include <cmath>
#include <cstdint>
#include <limits>
#include <list>
#include <map>
#include <numeric>
#include <random>
#include <span>
#include <string>
#include <thread>
#include <vector>

/*--------------------------------------------------------------------------*/
/*------------------------------- USING ------------------------------------*/
/*--------------------------------------------------------------------------*/

using namespace ADS;

/*--------------------------------------------------------------------------*/
/*-------------------------------- TESTS -----------------------------------*/
/*--------------------------------------------------------------------------*/

// the compact rank and select against a scan: every rank and every select
// of both bits on vectors of many sizes, around the blocks of 512 and the
// superblocks of 4096 bits, and densities; long runs of one bit; the empty
// vector and the bounds
ADS_TEST( "compact-rank-select" )
{
 std::mt19937_64 g( 2 );
 auto check = [ & ]( const std::vector< bool > & R ) {
  BitVector b;
  for( const bool x : R )
   b.push_back( x );
  const CompactRankSelect S( b );
  std::size_t ones = 0 , zeros = 0;
  for( std::size_t i = 0 ; i <= R.size() ; ++i ) {
   CHECK( S.rank1( i ) == ones && S.rank0( i ) == zeros );
   if( i == R.size() )
    break;
   if( R[ i ] )
    CHECK( S.select1( ++ones ) == i );
   else
    CHECK( S.select0( ++zeros ) == i );
   }
  CHECK( S.ones() == ones && S.zeros() == zeros && S.size() == R.size() );
  CHECK( S.directoryBits() <= R.size() / 25 + 1024 );
  CHECK_THROWS( ( void )S.select1( ones + 1 ) , contract_violation );
  CHECK_THROWS( ( void )S.select0( zeros + 1 ) , contract_violation );
  CHECK_THROWS( ( void )S.rank1( R.size() + 1 ) , contract_violation );
  // the same bits, those of the words past n set
  std::vector< Word > dirty( b.words().begin() , b.words().end() );
  dirty.resize( ( R.size() + 63 ) / 64 + 2 , ~Word( 0 ) );
  if( R.size() % 64 )
   dirty[ R.size() / 64 ] |= ~Word( 0 ) << ( R.size() % 64 );
  const InterleavedRankSelect U( dirty , R.size() );
  bool same = ( U.ones() == ones ) && ( U.zeros() == zeros );
  for( std::size_t i = 0 ; same && ( i <= R.size() ) ; i += 1 + i / 64 )
   same = U.rank1( i ) == S.rank1( i );
  for( std::size_t r = 1 ; same && ( r <= zeros ) ; r += 1 + r / 64 )
   same = U.select0( r ) == S.select0( r );
  CHECK( same );
  };
 for( const std::size_t n : { 0 , 1 , 511 , 512 , 513 , 4095 , 4096 , 4097 ,
			      70000 } )
  for( const double p : { 0.0 , 0.001 , 0.1 , 0.5 , 0.99 , 1.0 } ) {
   std::vector< bool > R( n );
   std::bernoulli_distribution B( p );
   for( std::size_t i = 0 ; i < n ; ++i )
    R[ i ] = B( g );
   check( R );
   }
 std::vector< bool > runs;
 for( int k = 0 ; k < 8 ; ++k )
  runs.insert( runs.end() , 30000 , k % 2 );
 check( runs );
 }

// the rank and select of 3* against a scan, with blocks of 512, 1024 and
// 2048 bits: every rank and every select of both bits on vectors all 0s,
// all 1s, alternating, sparse, dense and random, of the sizes 0, 1, 63,
// 64, 65 and around the lines, the blocks and the superblocks; on runs of
// one bit long enough that the samples of the top level are 16
// superblocks or more apart, which the middle and the bottom levels
// split; from words with 1s past the size, which the copy cuts; and the
// bits of the directory, about 512 for each superblock
template< unsigned L0 >
void checkTiny( void )
{
 using T = detail::BasicTinyRankSelect< L0 >;
 constexpr std::size_t L = 32 * std::size_t( L0 );  // a superblock
 std::mt19937_64 g( L0 );
 auto check = [ & ]( const std::vector< bool > & R ) {
  BitVector b;
  for( const bool x : R )
   b.push_back( x );
  const T S( b );
  std::size_t ones = 0 , zeros = 0;
  bool ok = true;
  for( std::size_t i = 0 ; i <= R.size() ; ++i ) {
   ok = ok && S.rank1( i ) == ones && S.rank0( i ) == zeros;
   if( i == R.size() )
    break;
   if( R[ i ] )
    ok = ok && S.select1( ++ones ) == i;
   else
    ok = ok && S.select0( ++zeros ) == i;
   }
  CHECK( ok );
  CHECK( S.ones() == ones && S.zeros() == zeros && S.size() == R.size() );
  // the entries, and the trees of samples at most 1% of the bits more
  CHECK( S.directoryBits() <=
	 512 * ( R.size() / L + 2 ) + R.size() / 100 + 4096 );
  CHECK_THROWS( ( void )S.select1( ones + 1 ) , contract_violation );
  CHECK_THROWS( ( void )S.select0( zeros + 1 ) , contract_violation );
  CHECK_THROWS( ( void )S.rank1( R.size() + 1 ) , contract_violation );
  };
 const std::size_t sizes[] = { 0 ,          1 ,          63 ,    64 ,     65 ,
			       511 ,        512 ,        513 ,   L0 - 1 , L0 ,
			       L0 + 1 ,     4 * L0 + 7 , L - 1 , L ,
			       L + 1 ,
			       2 * L + 65 , 3 * L - 1 };
 for( const std::size_t n : sizes ) {
  std::vector< bool > R( n );
  check( R );  // all 0s
  R.flip();
  check( R );  // all 1s
  for( std::size_t i = 0 ; i < n ; ++i )
   R[ i ] = i % 2;
  check( R );  // alternating
  for( const double p : { 0.001 , 0.02 , 0.5 , 0.98 } ) {
   std::bernoulli_distribution B( p );
   for( std::size_t i = 0 ; i < n ; ++i )
    R[ i ] = B( g );
   check( R );  // sparse, random and dense
   }
  }
 // runs of one bit between dense stretches: the top samples of the other
 // bit far apart, split by the middle level, and its middle samples far
 // apart, split by the bottom one
 for( int rep = 0 ; rep < 3 ; ++rep ) {
  std::vector< bool > R;
  for( int k = 0 ; k < 12 ; ++k ) {
   const std::size_t dense = g() % ( 4 * L ) , run = g() % ( 40 * L );
   for( std::size_t i = 0 ; i < dense ; ++i )
    R.push_back( g() & 1 );
   R.insert( R.end() , run , ( k + rep ) % 2 == 0 );
   for( std::size_t i = 0 ; i < 30 ; ++i )
    R.push_back( g() % 5 == 0 );
   }
  check( R );
  }
 // from the words, the 1s past the size cut
 for( const std::size_t n : { std::size_t( 0 ) , std::size_t( 70 ) ,
			      L + 3 } ) {
  std::vector< Word > w( ( n + 63 ) / 64 + 2 );
  for( auto & x : w )
   x = g();
  const T A( std::span< const Word >( w ) , n );
  const T C( BitVector( std::span< const Word >( w ) , n ) );
  bool ok = A.bits() == C.bits() && A.ones() == C.ones() &&
	    A.directoryBits() == C.directoryBits();
  for( std::size_t i = 0 ; ok && i <= n ; ++i )
   ok = A.rank1( i ) == C.rank1( i );
  CHECK( ok );
  }
 }

ADS_TEST( "tiny-rank-select" )
{
 checkTiny< 512 >();
 checkTiny< 1024 >();
 checkTiny< 2048 >();
 }

// the rank and select of 3* on 2^32 + 70 bits (2^22 + 70 with
// ADS_TEST_SMALL), past the places of 32 bits:
// the ranks at the ends of the superblocks around 2^32 and at random
// places, and the selects of random ranks of both bits, against the
// prefix sums of the words; a run of 0s of 2^24 bits leaves the top
// samples of the 1s far apart
ADS_TEST( "tiny-rank-select-large" )
{
 const std::size_t n = test::scaled(
			 std::size_t( std::min< std::uint64_t >(
			   std::uint64_t( 1 ) << 32 ,
			   std::numeric_limits< std::size_t >::max() / 2 ) ) ,
			 std::size_t( 1 ) << 22 ) +
		       70 ,
		   nw = n / 64 + 1;
 std::mt19937_64 g( 32 );
 std::vector< Word > w( nw );
 for( std::size_t i = 0 ; i < nw ; ++i )
  w[ i ] = ( i >> 18 ) % 97 == 5 ? 0 : g() & g() & g();
 w.back() &= detail::lowMask( int( n % 64 ) );
 std::vector< std::uint64_t > P( nw + 1 , 0 );  // the 1s before each word
 for( std::size_t i = 0 ; i < nw ; ++i )
  P[ i + 1 ] = P[ i ] + std::uint64_t( std::popcount( w[ i ] ) );
 auto rank = [ & ]( std::size_t i ) {
  return( std::size_t( P[ i / 64 ] ) +
	   std::size_t( std::popcount(
	     i % 64 ? w[ i / 64 ] & detail::lowMask( int( i % 64 ) ) : 0 ) ) );
  };
 const detail::BasicTinyRankSelect<> S( std::span< const Word >( w ) , n );
 CHECK( S.size() == n && S.ones() == P[ nw ] );
 std::vector< std::size_t > I = { 0 , n , n - 1 , n - 70 };
 constexpr std::size_t L = 65536;
 for( std::size_t s = n / L - 2 ; s * L <= n ; ++s )
  for( const std::size_t d : { std::size_t( 0 ) , std::size_t( 1 ) , L - 1 } )
   if( s * L + d <= n )
    I.push_back( s * L + d );
 for( int q = 0 ; q < 20000 ; ++q )
  I.push_back( std::size_t( g() % ( n + 1 ) ) );
 bool ok = true;
 for( const std::size_t i : I )
  ok = ok && S.rank1( i ) == rank( i );
 CHECK( ok );
 for( const bool b : { false , true } ) {
  const std::size_t c = b ? S.ones() : S.zeros();
  for( int q = 0 ; q < 20000 ; ++q ) {
   const std::size_t k = q < 2 ? ( q ? c : 1 ) : 1 + g() % c;
   const std::size_t p = b ? S.select1( k ) : S.select0( k );
   ok =
     ok && p < n && S[ p ] == b && ( b ? rank( p ) : p - rank( p ) ) == k - 1;
   }
  }
 CHECK( ok );
 }

// the inventories of LazyRankSelect built by the first select:
// 8 threads that select at once on a fresh directory, each every 1 and
// every 0, get the places of a scan; a copy made before the first select,
// one made after it and one assigned, each with its own inventories, and
// the eager directory and its copy agree; the bits of the directory are
// the same before and after the inventories are built, and eager
ADS_TEST( "rank-select-lazy" )
{
 std::mt19937_64 g( 7 );
 for( const double p : { 0.003 , 0.3 , 0.97 } ) {
  BitVector b;
  std::vector< std::size_t > one , zero;
  std::bernoulli_distribution B( p );
  for( std::size_t i = 0 ; i < 200000 ; ++i ) {
   const bool x = B( g );
   b.push_back( x );
   ( x ? one : zero ).push_back( i );
   }
  const LazyRankSelect S( b );
  const RankSelect Eager( b );
  const LazyRankSelect before( S );
  const std::size_t bits = S.directoryBits();
  std::vector< int > bad( 8 , 0 );
  {
   std::vector< std::jthread > T;
   for( int t = 0 ; t < 8 ; ++t )
    T.emplace_back( [ & , t ]() {
     for( std::size_t k = std::size_t( t ) ; k < one.size() ; k += 8 )
      bad[ t ] += S.select1( k + 1 ) != one[ k ];
     for( std::size_t k = std::size_t( t ) ; k < zero.size() ; k += 8 )
      bad[ t ] += S.select0( k + 1 ) != zero[ k ];
     } );
   }
  CHECK( std::count( bad.begin() , bad.end() , 0 ) == 8 );
  CHECK( S.directoryBits() == bits && Eager.directoryBits() == bits );
  const LazyRankSelect after( S );
  LazyRankSelect assigned;
  assigned = after;
  const RankSelect eagerCopy( Eager );
  auto same = [ & ]( const auto & C ) {
   bool ok = C.directoryBits() == bits;
   for( std::size_t k = 0 ; k < one.size() ; k += 97 )
    ok = ok && C.select1( k + 1 ) == one[ k ];
   for( std::size_t k = 0 ; k < zero.size() ; k += 97 )
    ok = ok && C.select0( k + 1 ) == zero[ k ];
   return( ok );
   };
  CHECK( same( before ) && same( after ) && same( assigned ) &&
	 same( Eager ) && same( eagerCopy ) );
  }
 }

// the inventories of RankSelect, filled in the pass of the directory,
// against those of LazyRankSelect, built at the first select, and a scan:
// every select of each value asked for, on runs of 1s and of 0s longer
// than the 2^16 places of a group (sparse groups), on a 1 every few
// hundred places (each 1 sampled, g = 0), on clusters and at random, from
// a BitVector and from the words; the inventories of one value only, and
// the bits of both directories alike
ADS_TEST( "rank-select-one-pass" )
{
 std::mt19937_64 g( 23 );
 using S = RankSelect::Selects;
 for( int kind = 0 ; kind < 4 ; ++kind )
  for( const std::size_t n :
       { std::size_t( 1 ) , std::size_t( 300 ) , std::size_t( 70000 ) ,
	 std::size_t( 300001 ) } ) {
   BitVector b;
   for( std::size_t i = 0 ; i < n ; ++i )
    b.push_back( kind == 0   ? ( i / 100000 ) % 2 == 1  // long runs
		 : kind == 1 ? g() % 300 == 0           // sparse 1s
		 : kind == 2
		   ? ( i / 64 ) % 50 == 0 || g() % 9000 == 0  // clusters
		   : g() % 2 == 0 );                          // at random
   std::vector< std::size_t > at[ 2 ];
   for( std::size_t i = 0 ; i < n ; ++i )
    at[ b[ i ] ].push_back( i );
   const RankSelect E( b ) , W( std::span< const Word >( b.words() ) , n );
   const LazyRankSelect L( b );
   const RankSelect O( b , S::ONES ) , Z( b , S::ZEROS );
   bool ok = E.directoryBits() == L.directoryBits() &&
	     W.directoryBits() == E.directoryBits();
   for( std::size_t k = 0 ; ok && k < at[ 1 ].size() ; ++k )
    ok = E.select1( k + 1 ) == at[ 1 ][ k ] &&
	 W.select1( k + 1 ) == at[ 1 ][ k ] &&
	 L.select1( k + 1 ) == at[ 1 ][ k ] &&
	 O.select1( k + 1 ) == at[ 1 ][ k ];
   for( std::size_t k = 0 ; ok && k < at[ 0 ].size() ; ++k )
    ok = E.select0( k + 1 ) == at[ 0 ][ k ] &&
	 W.select0( k + 1 ) == at[ 0 ][ k ] &&
	 L.select0( k + 1 ) == at[ 0 ][ k ] &&
	 Z.select0( k + 1 ) == at[ 0 ][ k ];
   CHECK( ok );
   }
 }

// RankSelect and CompactRankSelect from the words, copied as they are
// counted, against those from a BitVector of the same words: the bits,
// every rank and select of both values, on sizes around the words and the
// blocks of 256 bits, with 1s in the words past the size (which the copy
// cuts) and at many densities
ADS_TEST( "rank-select-words" )
{
 std::mt19937_64 g( 11 );
 for( const std::size_t n :
      { 0 , 1 , 63 , 64 , 65 , 255 , 256 , 257 , 511 , 1000 , 1024 , 4099 ,
	70001 } )
  for( const double p : { 0.0 , 0.05 , 0.5 , 1.0 } ) {
   std::vector< Word > w( ( n + 63 ) / 64 + 3 );
   std::bernoulli_distribution B( p );
   for( auto & x : w )
    for( int i = 0 ; i < 64 ; ++i )
     x |= Word( B( g ) ) << i;
   w.back() = ~Word( 0 );  // past the size
   const RankSelect A( std::span< const Word >( w ) , n );
   const RankSelect C( BitVector( std::span< const Word >( w ) , n ) );
   bool ok = A.size() == n && A.ones() == C.ones() && A.bits() == C.bits() &&
	     A.directoryBits() == C.directoryBits();
   for( std::size_t i = 0 ; ok && i <= n ; ++i )
    ok = A.rank1( i ) == C.rank1( i );
   for( std::size_t k = 1 ; ok && k <= A.ones() ; ++k )
    ok = A.select1( k ) == C.select1( k );
   for( std::size_t k = 1 ; ok && k <= A.zeros() ; ++k )
    ok = A.select0( k ) == C.select0( k );
   CHECK( ok );
   const CompactRankSelect X( std::span< const Word >( w ) , n );
   const CompactRankSelect Y( BitVector( std::span< const Word >( w ) , n ) );
   ok = X.size() == n && X.ones() == Y.ones() && X.bits() == Y.bits() &&
	X.directoryBits() == Y.directoryBits() && X.ones() == A.ones();
   for( std::size_t i = 0 ; ok && i <= n ; ++i )
    ok = X.rank1( i ) == A.rank1( i );
   for( std::size_t k = 1 ; ok && k <= X.ones() ; ++k )
    ok = X.select1( k ) == A.select1( k );
   for( std::size_t k = 1 ; ok && k <= X.zeros() ; ++k )
    ok = X.select0( k ) == A.select0( k );
   CHECK( ok );
   }
 }

// the wavelet tree of Huffman against a scan, on RankSelect and on
// CompactRankSelect: every access with its rank, every rank of each symbol
// at every place and every select, on alphabets of 1 to 3000 symbols,
// uniform and skewed (geometric, so that the codes are long), with absent
// symbols in the alphabet; a code shorter for a more frequent symbol, the
// total within n ( H0 + 1 ) bits; the empty sequence and the bounds
template< class RS >
void huffmanTreeCheck( std::mt19937_64 & g )
{
 auto check = [ & ]( const std::vector< std::uint32_t > & x ) {
  const HuffmanWaveletTree< RS > T( x );
  CHECK( T.size() == x.size() );
  std::uint32_t top = 0;
  for( const auto c : x )
   top = std::max( top , c );
  std::vector< std::size_t > seen( std::size_t( top ) + 2 , 0 );
  bool ok = true;
  for( std::size_t i = 0 ; ok && ( i < x.size() ) ; ++i ) {
   const auto [ c , r ] = T.accessRank( i );
   ok = ( c == x[ i ] ) && ( r == seen[ c ] ) && ( T[ i ] == c );
   ++seen[ c ];
   ok = ok && ( T.select( c , seen[ c ] ) == i );
   }
  CHECK( ok );
  std::vector< std::size_t > cnt( std::size_t( top ) + 2 , 0 );
  for( std::size_t i = 0 ; ok && ( i <= x.size() ) ; i += 1 + i / 64 ) {
   for( std::uint32_t c = 0 ; ok && ( c <= top + 1 ) ; ++c ) {
    std::size_t r = 0;
    for( std::size_t j = 0 ; j < i ; ++j )
     r += x[ j ] == c;
    ok = T.rank( c , i ) == r;
    }
   }
  CHECK( ok );
  if( x.empty() )
   return;
  // the bits of the codes within the entropy plus 1 per item
  double h = 0;
  std::size_t bits = 0;
  for( std::uint32_t c = 0 ; c <= top ; ++c )
   if( seen[ c ] > 0 ) {
    const double p = double( seen[ c ] ) / double( x.size() );
    h -= double( seen[ c ] ) * std::log2( p );
    bits += seen[ c ] * std::size_t( T.codeLength( c ) );
    for( std::uint32_t d = 0 ; d <= top ; ++d )
     if( ( seen[ d ] > seen[ c ] ) &&
	 ( T.codeLength( d ) > T.codeLength( c ) ) )
      ok = false;
    }
  CHECK( ok && ( double( bits ) <= h + double( x.size() ) + 1e-6 ) );
  CHECK_THROWS( ( void )T.access( x.size() ) , contract_violation );
  CHECK_THROWS( ( void )T.rank( 0 , x.size() + 1 ) , contract_violation );
  CHECK_THROWS( ( void )T.select( x[ 0 ] , seen[ x[ 0 ] ] + 1 ) ,
		contract_violation );
  CHECK_THROWS( ( void )T.select( top + 1 , 1 ) , contract_violation );
  };
 check( {} );
 check( { 7 } );
 check( std::vector< std::uint32_t >( 1000 , 3 ) );
 for( const std::uint32_t sigma : { 2u , 3u , 17u , 256u , 3000u } )
  for( const std::size_t n : { 1 , 100 , 5000 } ) {
   std::vector< std::uint32_t > u( n ) , k( n );
   std::geometric_distribution< std::uint32_t > G( 0.3 );
   for( std::size_t i = 0 ; i < n ; ++i ) {
    u[ i ] = std::uint32_t( g() % sigma );
    k[ i ] = std::min( G( g ) , sigma - 1 ) * 2;  // the odd ones absent
    }
   check( u );
   check( k );
   }
 }

ADS_TEST( "huffman-wavelet-tree" )
{
 std::mt19937_64 g( 17 );
 huffmanTreeCheck< RankSelect >( g );
 huffmanTreeCheck< CompactRankSelect >( g );
 }

// the FM-index of Huffman against a scan, on RankSelect and on
// CompactRankSelect: the count and the places of every substring of
// lengths 1 to 6 of texts over alphabets of 1, 4 and 256 bytes (the byte
// 0 included), of absent patterns and of the whole text, and every extract
// of short ranges, for samples every 1, 3 and 32 places; its bits on a
// skewed text below those of the FM-index of the notes
template< class RS >
void huffmanFMCheck( std::mt19937_64 & g )
{
 for( const int sigma : { 1 , 4 , 256 } )
  for( const std::size_t mu : { 1 , 3 , 32 } ) {
   std::string s( 700 , 'a' );
   for( auto & c : s )
    c = static_cast< char >( g() % unsigned( sigma ) );
   const HuffmanFMIndex< RS > F( s , mu );
   CHECK( F.size() == s.size() );
   bool ok = true;
   for( std::size_t len = 1 ; ok && ( len <= 6 ) ; ++len )
    for( std::size_t i = 0 ; ok && ( i + len <= s.size() ) ; i += 7 ) {
     const std::string P = s.substr( i , len );
     std::vector< std::size_t > at;
     for( std::size_t j = 0 ; j + len <= s.size() ; ++j )
      if( s.compare( j , len , P ) == 0 )
       at.push_back( j );
     ok = ( F.count( P ) == at.size() ) && ( F.locate( P ) == at );
     }
   CHECK( ok );
   CHECK( F.count( s ) == 1 &&
	  F.locate( s ) == std::vector< std::size_t >{ 0 } );
   CHECK( F.count( s + "x" ) == 0 && F.locate( s + "x" ).empty() );
   for( std::size_t i = 0 ; ok && ( i <= s.size() ) ; i += 13 )
    for( std::size_t j = i ; ok && ( j <= std::min( s.size() , i + 40 ) ) ;
	 j += 5 )
     ok = F.extract( i , j ) == s.substr( i , j - i );
   CHECK( ok && F.extract( 0 , s.size() ) == s );
   CHECK_THROWS( ( void )F.count( "" ) , contract_violation );
   CHECK_THROWS( ( void )F.extract( 2 , 1 ) , contract_violation );
   }
 const HuffmanFMIndex< RS > E( "" );
 CHECK( E.size() == 0 && E.count( "a" ) == 0 && E.extract( 0 , 0 ).empty() );
 std::string t( 20000 , 'e' );
 std::geometric_distribution< int > G( 0.4 );
 for( auto & c : t )
  c = static_cast< char >( 'a' + std::min( G( g ) , 25 ) );
 CHECK( HuffmanFMIndex< RS >( t , 32 ).sizeInBits() <
	FMIndex( t , 64 , 32 ).sizeInBits() );
 }

ADS_TEST( "huffman-fm-index" )
{
 std::mt19937_64 g( 19 );
 huffmanFMCheck< RankSelect >( g );
 huffmanFMCheck< CompactRankSelect >( g );
 }

// the FM-index of Huffman on the edges of its sizes, on RankSelect and on
// CompactRankSelect: the text of one symbol, a repetitive text (a period
// of 3 bytes, whose rows group in long runs), and texts over 2 bytes whose
// last column has 1 bit less, as many, or 1 more than the blocks of 64, 256,
// 512 and 2048 bits of the rank directories; each against a scan, for the
// count and the places of every pattern of 1 to 4 symbols and every extract
template< class RS >
void huffmanFMEdges( std::mt19937_64 & g )
{
 auto check = [ & ]( const std::string & s , std::size_t mu ) {
  const HuffmanFMIndex< RS > F( s , mu );
  CHECK( F.size() == s.size() );
  bool ok = true;
  for( std::size_t len = 1 ; len <= 4 ; ++len )
   for( std::size_t i = 0 ; ok && ( i + len <= s.size() ) ;
	i += 1 + s.size() / 64 ) {
    const std::string P = s.substr( i , len );
    std::vector< std::size_t > at;
    for( std::size_t j = 0 ; j + len <= s.size() ; ++j )
     if( s.compare( j , len , P ) == 0 )
      at.push_back( j );
    ok = ( F.count( P ) == at.size() ) && ( F.locate( P ) == at );
    }
  CHECK( ok );
  CHECK( F.count( "z" ) == 0 && F.locate( "z" ).empty() );
  for( std::size_t i = 0 ; ok && ( i <= s.size() ) ; i += 1 + s.size() / 32 )
   ok = F.extract( i , s.size() ) == s.substr( i );
  CHECK( ok && F.extract( 0 , s.size() ) == s );
  };
 check( "q" , 1 );
 check( "q" , 32 );
 std::string rep;
 while( rep.size() < 3000 )
  rep += "abc";
 check( rep , 1 );
 check( rep , 32 );
 for( std::size_t B : { 64 , 256 , 512 , 2048 } )
  for( std::size_t n : { B - 2 , B - 1 , B } ) {  // n + 1 rows
   std::string s( n , 'a' );
   for( auto & c : s )
    c = static_cast< char >( 'a' + g() % 2 );
   check( s , 3 );
   }
 }

ADS_TEST( "huffman-fm-index-edges" )
{
 std::mt19937_64 g( 23 );
 huffmanFMEdges< RankSelect >( g );
 huffmanFMEdges< CompactRankSelect >( g );
 }

// the partitioned Elias-Fano against a scan: every access, the nextGEQ
// of every value from below the first item to above the last, of random
// values and every contains, on sequences of many sizes around the blocks
// of 128 items, the 1 sampled at 64 and the superblocks of 2048 items,
// uniform (blocks by Elias-Fano), dense (blocks as vectors), of runs (full
// blocks), of a constant gap, of clusters mixing the three, and of gaps of
// about 2^40 and items near 2^64 (records of two words); fewer bits than
// Elias-Fano on the clusters; the empty sequence and the bounds; sequences
// that end at 2^64 - 1, of universe 2^64 (0), one block of range 2^64
// among them
ADS_TEST( "partitioned-elias-fano" )
{
 std::mt19937_64 g( 23 );
 std::array< std::size_t , 3 > seen{};
 auto check = [ & ]( const std::vector< std::uint64_t > & x ,
		     std::uint64_t u ) {
  const PartitionedEliasFano P( x , u );
  CHECK( P.size() == x.size() && P.universe() == u );
  bool ok = std::equal( x.begin() , x.end() , P.begin() );
  const std::uint64_t top = x.empty() ? 3 : x.back() + 3;
  const std::uint64_t step = 1 + top / 5000;
  for( std::uint64_t v = 0 ; ok && ( v <= top ) ; v += step ) {
   const std::size_t r =
     std::size_t( std::lower_bound( x.begin() , x.end() , v ) - x.begin() );
   ok = ( P.nextGEQ( v ) == r ) &&
	( P.contains( v ) == ( ( r < x.size() ) && ( x[ r ] == v ) ) );
   }
  for( std::size_t i = 0 ; ok && ( i < x.size() ) ; i += 1 + i / 100 )
   ok = ( P.nextGEQ( x[ i ] ) == i ) && P.contains( x[ i ] ) &&
	( ( x[ i ] == 0 ) || ( P.nextGEQ( x[ i ] - 1 ) <= i ) );
  for( int q = 0 ; ok && ( q < 2000 ) ; ++q ) {
   const std::uint64_t v =
     x.empty() ? g() % 8 : x.front() + g() % ( x.back() - x.front() + 2 );
   ok = P.nextGEQ( v ) ==
	std::size_t( std::lower_bound( x.begin() , x.end() , v ) - x.begin() );
   }
  CHECK( ok );
  const auto k = P.kinds();
  for( int t = 0 ; t < 3 ; ++t )
   seen[ t ] += k[ t ];
  CHECK_THROWS( ( void )P.access( x.size() ) , contract_violation );
  };
 check( {} , 0 );
 check( { 0 } , 1 );
 check( { 5 } , 100 );
 for( const std::size_t n :
      { 1 , 64 , 65 , 128 , 129 , 1000 , 2047 , 2049 , 20000 , 70000 } ) {
  std::vector< std::uint64_t > uni , dense , run , same , mix , far , top;
  std::uint64_t a = 0 , b = 0 , c = g() % 1000 , d = 0 , e = 0 ,
		h = std::uint64_t( 1 ) << 63;
  for( std::size_t i = 0 ; i < n ; ++i ) {
   a += 1 + g() % 300;  // gaps of mean 150
   b += 1 + g() % 3;    // gaps of mean 2
   c += 1;              // a run
   d += ( i / 128 ) % 3 == 0   ? 1
	: ( i / 128 ) % 3 == 1 ? 1 + g() % 2
			       : 1 + g() % 5000;
   e += 1 + ( g() >> 24 );  // gaps of about 2^40
   h += 1 + g() % ( std::uint64_t( 1 ) << 40 );
   uni.push_back( a );
   dense.push_back( b );
   run.push_back( c );
   same.push_back( 17 * i );
   mix.push_back( d );
   far.push_back( e );
   top.push_back( h );
   }
  check( uni , uni.back() + 1 );
  check( dense , dense.back() + 7 );
  check( run , run.back() + 1 );
  check( same , same.back() + 1 );
  check( mix , mix.back() + 1000 );
  check( far , far.back() + 1 );
  check( top , ~std::uint64_t( 0 ) );
  if( n == 20000 )
   CHECK( PartitionedEliasFano( mix ).sizeInBits() <
	  EliasFano( mix ).sizeInBits() / 2 );
  }
 CHECK( seen[ 0 ] > 0 && seen[ 1 ] > 0 && seen[ 2 ] > 0 );
 // ending at 2^64 - 1, the universe 2^64 (0): a block of range 2^64
 const std::uint64_t last = ~std::uint64_t( 0 );
 for( const std::vector< std::uint64_t > & x :
      { std::vector< std::uint64_t >{ last } ,
	std::vector< std::uint64_t >{ 0 , last } ,
	std::vector< std::uint64_t >{ 1 , 2 , last - 1 , last } } ) {
  const PartitionedEliasFano P( x ) , Q( x , 0 );
  bool ok = ( P.universe() == 0 ) && ( P.size() == x.size() );
  for( std::size_t i = 0 ; i < x.size() ; ++i )
   ok = ok && ( P.access( i ) == x[ i ] ) && ( Q.access( i ) == x[ i ] ) &&
	( P.nextGEQ( x[ i ] ) == i ) && P.contains( x[ i ] );
  CHECK( ok && ! P.contains( last - 2 ) );
  }
 std::vector< std::uint64_t > tail( 300 );
 std::iota( tail.begin() , tail.end() , last - 299 );  // full blocks
 tail[ 0 ] = 7;
 const PartitionedEliasFano T( tail );
 CHECK( std::equal( tail.begin() , tail.end() , T.begin() ) &&
	T.nextGEQ( 8 ) == 1 );
 }

// the binary packing against the integers: the round trip of sequences of
// many sizes around the blocks of 128 and the groups of 16 blocks, with
// widths from 0 to 32 bits, of random and of sorted sequences (up to near
// 2^32); the size, 16 bytes per group and 16 b bytes per block of width b;
// the patched code (PFor) on the same sequences, and on blocks with a few
// large integers, where it takes less than a third; the empty sequence;
// the codes cut short
ADS_TEST( "binary-packing" )
{
 std::mt19937_64 g( 29 );
 for( const std::size_t n :
      { 0 , 1 , 4 , 127 , 128 , 129 , 2047 , 2048 , 2049 , 5000 } )
  for( int t = 0 ; t < 6 ; ++t ) {
   std::vector< std::uint32_t > x( n );
   for( std::size_t i = 0 ; i < n ; ++i ) {
    const int b = t == 5 ? int( ( i / 128 ) % 33 ) : t * 6 + 2;
    x[ i ] = b == 0 ? 0 : std::uint32_t( g() ) >> ( 32 - std::min( b , 32 ) );
    }
   const auto c = binaryPack( x );
   std::size_t bytes = 16 * ( ( n + 2047 ) / 2048 );
   for( std::size_t k = 0 ; 128 * k < n ; ++k ) {
    std::uint32_t o = 0;
    for( std::size_t i = 128 * k ; i < std::min( n , 128 * k + 128 ) ; ++i )
     o |= x[ i ];
    bytes += 16 * std::size_t( std::bit_width( o ) );
    }
   CHECK( c.size() == bytes && binaryUnpack( c , n ) == x );
   // the code and the integers written in the room of the caller
   std::vector< std::uint8_t > into( 3 , 1 );
   std::vector< std::uint32_t > y( n , 7 );
   binaryPack( x , into );
   binaryUnpack( into , std::span< std::uint32_t >( y ) );
   CHECK( ( into == c ) && ( y == x ) );
   CHECK( patchedUnpack( patchedPack( x ) , n ) == x );
   CHECK( patchedPack( x ).size() <= bytes + 2 * ( ( n + 127 ) / 128 ) + 8 );
   std::sort( x.begin() , x.end() );
   CHECK( binaryUnpack( binaryPack( x , true ) , n , true ) == x );
   binaryPack( x , into , true );
   binaryUnpack( into , std::span< std::uint32_t >( y ) , true );
   CHECK( ( into == binaryPack( x , true ) ) && ( y == x ) );
   CHECK( patchedUnpack( patchedPack( x , true ) , n , true ) == x );
   }
 // a few large integers in each block: the patched code writes them apart
 std::vector< std::uint32_t > out( 5000 );
 for( std::size_t i = 0 ; i < out.size() ; ++i )
  out[ i ] = i % 50 == 7 ? std::uint32_t( g() ) : std::uint32_t( g() % 16 );
 const auto pc = patchedPack( out );
 CHECK( patchedUnpack( pc , out.size() ) == out &&
	pc.size() < binaryPack( out ).size() / 3 );
 auto pt = pc;
 pt.pop_back();
 CHECK_THROWS( ( void )patchedUnpack( pt , out.size() ) , contract_violation );
 std::vector< std::uint32_t > big( 3000 );
 for( std::size_t i = 0 ; i < big.size() ; ++i )
  big[ i ] = 0xFFFFF000u + std::uint32_t( i );
 CHECK( binaryUnpack( binaryPack( big , true ) , big.size() , true ) == big );
 CHECK( binaryPack( big , true ).size() < binaryPack( big ).size() / 4 );
 std::vector< std::uint32_t > y( 300 , 77 );
 auto c = binaryPack( y );
 c.pop_back();
 CHECK_THROWS( ( void )binaryUnpack( c , y.size() ) , contract_violation );
 }

// the r-index against a scan: the count and the places of every
// substring of lengths 1 to 8 (sampled) of random texts over 1, 2, 4 and
// 256 bytes (the byte 0 included) and of repetitive ones (copies of a
// text with a few changes, where the runs are far fewer than the bytes),
// of absent patterns and of the whole text; the empty text; the bounds
ADS_TEST( "r-index" )
{
 std::mt19937_64 g( 31 );
 auto check = [ & ]( const std::string & s ) {
  const RIndex X( s );
  CHECK( X.size() == s.size() );
  bool ok = true;
  for( std::size_t len = 1 ; ok && ( len <= 8 ) ; ++len )
   for( std::size_t i = 0 ; ok && ( i + len <= s.size() ) ;
	i += 1 + s.size() / 150 ) {
    const std::string P = s.substr( i , len );
    std::vector< std::size_t > at;
    for( std::size_t j = 0 ; j + len <= s.size() ; ++j )
     if( s.compare( j , len , P ) == 0 )
      at.push_back( j );
    ok = ( X.count( P ) == at.size() ) && ( X.locate( P ) == at );
    }
  CHECK( ok );
  if( ! s.empty() )
   CHECK( X.count( s ) == 1 &&
	  X.locate( s ) == std::vector< std::size_t >{ 0 } );
  CHECK( X.count( s + "\x7f\x7f" ) == 0 && X.locate( s + "\x7f" ).empty() );
  CHECK_THROWS( ( void )X.count( "" ) , contract_violation );
  return( X.runs() );
  };
 check( "" );
 check( "a" );
 check( std::string( 300 , 'z' ) );
 for( const int sigma : { 1 , 2 , 4 , 256 } ) {
  std::string s( 900 , 'a' );
  for( auto & c : s )
   c = static_cast< char >( 'a' + g() % unsigned( sigma ) );
  if( sigma == 256 )
   for( auto & c : s )
    c = static_cast< char >( g() % 256 );
  check( s );
  }
 std::string base( 400 , 'a' ) , rep;
 for( auto & c : base )
  c = static_cast< char >( 'a' + g() % 20 );
 for( int k = 0 ; k < 20 ; ++k ) {
  std::string copy = base;
  for( int e = 0 ; e < 2 ; ++e )
   copy[ g() % copy.size() ] = 'Z';
  rep += copy;
  }
 CHECK( check( rep ) < rep.size() / 8 );
 }

// the move structure against the permutation: random intervals of
// [ 0 , n ) moved in a random order, so that the images partition it too
// (some of them long, holding many starts, which the balance cuts); every
// move from every place with its interval, and the interval of every
// place; at most twice the intervals, with their tags kept
ADS_TEST( "move-structure" )
{
 std::mt19937_64 g( 37 );
 for( const std::size_t m : { 1 , 2 , 5 , 40 , 300 } ) {
  std::vector< std::uint64_t > len( m );
  for( auto & l : len )
   l = g() % 4 == 0 ? 1 + g() % 200 : 1 + g() % 3;
  std::vector< std::size_t > order( m );
  for( std::size_t i = 0 ; i < m ; ++i )
   order[ i ] = i;
  std::shuffle( order.begin() , order.end() , g );
  std::vector< std::uint64_t > p( m ) , q( m );
  std::vector< std::uint32_t > tag( m );
  std::uint64_t n = 0 , at = 0;
  for( std::size_t i = 0 ; i < m ; ++i ) {
   p[ i ] = n;
   n += len[ i ];
   tag[ i ] = std::uint32_t( i % 7 );
   }
  for( const auto i : order ) {  // the images in that order
   q[ i ] = at;
   at += len[ i ];
   }
  const MoveStructure M( p , q , tag , n );
  CHECK( M.size() == n && M.intervals() >= m && M.intervals() <= 2 * m );
  bool ok = true;
  for( std::uint64_t x = 0 ; ok && ( x < n ) ; ++x ) {
   const std::size_t i = M.interval( x );
   const std::size_t o =
     std::size_t( std::upper_bound( p.begin() , p.end() ,
				    x ) - p.begin() ) - 1;
   const auto [ y , j ] = M.move( x , i );
   ok = ( M.start( i ) <= x ) && ( x < M.start( i + 1 ) ) &&
	( M.tag( i ) == tag[ o ] ) && ( y == q[ o ] + ( x - p[ o ] ) ) &&
	( M.start( j ) <= y ) && ( y < M.start( j + 1 ) );
   }
  CHECK( ok );
  CHECK_THROWS( ( void )M.move( n , M.intervals() - 1 ) , contract_violation );
  }
 }

// the r-index on move structures against a scan, as the r-index: the count
// and the places of every substring of lengths 1 to 8 (sampled) of random
// and of repetitive texts, of absent patterns and of the whole text; the
// empty text; the bounds
ADS_TEST( "move-r-index" )
{
 std::mt19937_64 g( 41 );
 auto check = [ & ]( const std::string & s ) {
  const MoveRIndex X( s );
  CHECK( X.size() == s.size() );
  bool ok = true;
  for( std::size_t len = 1 ; ok && ( len <= 8 ) ; ++len )
   for( std::size_t i = 0 ; ok && ( i + len <= s.size() ) ;
	i += 1 + s.size() / 150 ) {
    const std::string P = s.substr( i , len );
    std::vector< std::size_t > at;
    for( std::size_t j = 0 ; j + len <= s.size() ; ++j )
     if( s.compare( j , len , P ) == 0 )
      at.push_back( j );
    ok = ( X.count( P ) == at.size() ) && ( X.locate( P ) == at );
    }
  CHECK( ok );
  if( ! s.empty() )
   CHECK( X.count( s ) == 1 &&
	  X.locate( s ) == std::vector< std::size_t >{ 0 } );
  CHECK( X.count( s + "\x7f\x7f" ) == 0 && X.locate( s + "\x7f" ).empty() );
  CHECK_THROWS( ( void )X.count( "" ) , contract_violation );
  };
 check( "" );
 check( "a" );
 check( std::string( 300 , 'z' ) );
 for( const int sigma : { 1 , 2 , 4 , 256 } ) {
  std::string s( 900 , 'a' );
  for( auto & c : s )
   c = static_cast< char >( 'a' + g() % unsigned( sigma ) );
  if( sigma == 256 )
   for( auto & c : s )
    c = static_cast< char >( g() % 256 );
  check( s );
  }
 std::string base( 400 , 'a' ) , rep;
 for( auto & c : base )
  c = static_cast< char >( 'a' + g() % 20 );
 for( int k = 0 ; k < 20 ; ++k ) {
  std::string copy = base;
  for( int e = 0 ; e < 2 ; ++e )
   copy[ g() % copy.size() ] = 'Z';
  rep += copy;
  }
 check( rep );
 }

// the counts inside the lines against a scan: every rank and every select
// of both bits on vectors of many sizes, around the lines of 496 bits and
// the superblocks of 63488, and densities (the guesses of select far off
// on the long runs of one bit); the vector from its words, also with 1s
// in the words past n, which count nowhere (the line of n among the fast
// ones, n from 961 to 991); the bounds
ADS_TEST( "interleaved-rank-select" )
{
 std::mt19937_64 g( 43 );
 auto check = [ & ]( const std::vector< bool > & R ) {
  BitVector b;
  for( const bool x : R )
   b.push_back( x );
  const InterleavedRankSelect S( b );
  const InterleavedRankSelect T( std::span< const Word >( b.words() ) ,
				 b.size() );
  std::size_t ones = 0 , zeros = 0;
  bool ok = ( S.size() == R.size() ) && ( T.ones() == S.ones() );
  for( std::size_t i = 0 ; ok && ( i <= R.size() ) ; ++i ) {
   ok = ( S.rank1( i ) == ones ) && ( S.rank0( i ) == zeros ) &&
	( T.rank1( i ) == ones );
   if( i == R.size() )
    break;
   ok = ok && ( S[ i ] == R[ i ] );
   if( R[ i ] )
    ok = ok && ( S.select1( ++ones ) == i );
   else
    ok = ok && ( S.select0( ++zeros ) == i );
   }
  CHECK( ok && S.ones() == ones && S.zeros() == zeros );
  CHECK( S.directoryBits() <= R.size() / 20 + 2048 );
  CHECK_THROWS( ( void )S.select1( ones + 1 ) , contract_violation );
  CHECK_THROWS( ( void )S.select0( zeros + 1 ) , contract_violation );
  CHECK_THROWS( ( void )S.rank1( R.size() + 1 ) , contract_violation );
  };
 for( const std::size_t n : { 0 , 1 , 495 , 496 , 497 , 970 , 991 , 992 ,
			      4096 , 63487 ,
			      63488 , 63489 , 140000 } )
  for( const double p : { 0.0 , 0.002 , 0.1 , 0.5 , 0.99 , 1.0 } ) {
   std::vector< bool > R( n );
   std::bernoulli_distribution B( p );
   for( std::size_t i = 0 ; i < n ; ++i )
    R[ i ] = B( g );
   check( R );
   }
 std::vector< bool > runs;
 for( int k = 0 ; k < 8 ; ++k )
  runs.insert( runs.end() , k % 2 ? 70000 : 300 , k % 2 );
 check( runs );
 }

// the kernels shared by the directories of rank and select: the rank in a
// line and in 2 and 4 lines, and the count of a line, by their scalar and
// their vector variants (the same kernel) against a scan, at every place
// of random lines; the copy and the count of the
// words of a chunk, the word cut at n among them or not; the chunks of a
// parallel directory, powers of 2 below a top region and its multiples
// above; and the checks on a concept that every directory passes
ADS_TEST( "rank-kernels" )
{
 std::mt19937_64 g( 23 );
 alignas( 64 ) Word line[ 8 ];
 for( int t = 0 ; t < 64 ; ++t ) {
  for( auto & w : line )
   w = t % 4 == 0 ? ~Word( 0 ) : t % 4 == 1 ? Word( 0 ) : g() & g();
  std::size_t c = 0;
  for( unsigned p = 0 ; p < 512 ; ++p ) {
   CHECK( detail::lineRank< false >( line , p ) == c );
   CHECK( detail::lineRank< true >( line , p ) == c );
   c += ( line[ p / 64 ] >> ( p % 64 ) ) & 1;
   }
  CHECK( detail::lineCount< false >( line ) == c );
  CHECK( detail::lineCount< true >( line ) == c );
  }
 // the kernel on 4 lines, each place of each line, against a scan
 alignas( 64 ) Word lines[ 32 ];
 for( int t = 0 ; t < 8 ; ++t ) {
  for( auto & x : lines )
   x = t % 4 == 0 ? ~Word( 0 ) : t % 4 == 1 ? Word( 0 ) : g() & g();
  std::size_t c = 0;
  for( unsigned p = 0 ; p < 2048 ; ++p ) {
   CHECK( ( detail::lineRank< false , 4 >( lines , p ) ) == c );
   CHECK( ( detail::lineRank< true , 4 >( lines , p ) ) == c );
   if( p < 1024 )
    CHECK( ( detail::lineRank< false , 2 >( lines , p ) ) == c );
   c += ( lines[ p / 64 ] >> ( p % 64 ) ) & 1;
   }
  }
 std::vector< Word > w( 40 ) , P( 48 , ~Word( 0 ) );
 for( auto & x : w )
  x = g();
 const std::size_t n = 64 * 37 + 5;  // the word 37 cut at 5 bits
 std::uint64_t all = 0;
 for( std::size_t w0 = 0 ; w0 < 48 ; w0 += 8 )
  all += detail::copyCount( P.data() , w.data() , n , w0 , w0 + 8 );
 std::uint64_t ones = 0;
 for( std::size_t i = 0 ; i < 48 ; ++i ) {
  const Word e = i < 37 ? w[ i ] : i == 37 ? w[ i ] & 31 : 0;
  CHECK( P[ i ] == e );
  ones += std::uint64_t( std::popcount( e ) );
  }
 CHECK( all == ones );
 CHECK( detail::copyCount( P.data() , nullptr , n , 0 , 48 ) == ones );
 for( std::size_t u : { 1 , 1000 , 1 << 20 , 1 << 26 } ) {
  const std::size_t c1 = detail::chunkUnits( u , 256 , 64 , 1 << 16 );
  CHECK( c1 >= 256 && c1 >= u / 64 );
  CHECK( c1 < ( 1 << 16 ) ? std::has_single_bit( c1 )
			  : c1 % ( 1 << 16 ) == 0 );
  }
 BitVector b( 5000 );
 for( std::size_t i = 0 ; i < b.size() ; ++i )
  b.set( i , g() % 3 == 0 );
 auto check = [ & ]( const auto & r ) {
  CHECK( detail::rankConsistent( r ) );
  for( std::size_t k = 1 ; k <= r.ones() ; k += 17 )
   CHECK( r[ detail::selected( r , k , true , r.select1( k ) ) ] );
  };
 static_assert( detail::RankSelectBits< RankSelect > &&
		detail::RankSelectBits< CompactRankSelect > &&
		detail::RankSelectBits< InterleavedRankSelect > &&
		detail::RankSelectBits< RRRBitVector > );
 check( RankSelect( b ) );
 check( CompactRankSelect( b ) );
 check( InterleavedRankSelect( b ) );
 check( RRRBitVector( b ) );
 }

// the compressed vector of bits of RRR against a scan: every bit, rank
// and select of both bits, on vectors of many sizes around the blocks of 63
// and the superblocks of 2016 bits (1 bit less, as many, 1 more) and of many
// densities (all 0s, all 1s in blocks of class 63), the ranks, selects and
// accesses out of range rejected; and the size within the entropy and 0.18
// bits more per bit
ADS_TEST( "rrr-bit-vector" )
{
 std::mt19937_64 g( 23 );
 for( const std::size_t n : { 0 , 1 , 62 , 63 , 64 , 65 , 2015 , 2016 , 2017 ,
			      30000 } )
  for( const double p : { 0.0 , 0.01 , 0.2 , 0.5 , 0.97 , 1.0 } ) {
   BitVector b;
   std::bernoulli_distribution B( p );
   for( std::size_t i = 0 ; i < n ; ++i )
    b.push_back( B( g ) );
   const RRRBitVector R( b );
   std::size_t ones = 0 , zeros = 0;
   for( std::size_t i = 0 ; i <= n ; ++i ) {
    CHECK( R.rank1( i ) == ones && R.rank0( i ) == zeros );
    if( i == n )
     break;
    CHECK( R[ i ] == b[ i ] );
    if( b[ i ] )
     CHECK( R.select1( ++ones ) == i );
    else
     CHECK( R.select0( ++zeros ) == i );
    }
   CHECK( R.ones() == ones && R.zeros() == zeros && R.size() == n );
   const double q = n ? double( ones ) / double( n ) : 0.0;
   const double h = ( q <= 0 || q >= 1 )
		      ? 0
		      : -q * std::log2( q ) - ( 1 - q ) * std::log2( 1 - q );
   CHECK( double( R.sizeInBits() ) <= double( n ) * ( h + 0.18 ) + 512 );
   CHECK_THROWS( ( void )R.select1( ones + 1 ) , contract_violation );
   CHECK_THROWS( ( void )R.select0( zeros + 1 ) , contract_violation );
   CHECK_THROWS( ( void )R.select1( 0 ) , contract_violation );
   CHECK_THROWS( ( void )R.select0( 0 ) , contract_violation );
   CHECK_THROWS( ( void )R.rank1( n + 1 ) , contract_violation );
   CHECK_THROWS( ( void )R.rank0( n + 1 ) , contract_violation );
   CHECK_THROWS( ( void )R[ n ] , contract_violation );
   }
 }

// the wavelet matrix against a scan: access, rank and select of every item
// and of symbols absent or beyond the width, quantile and countLess on
// random ranges, the iterators; alphabets of 1, 2, 3, 8 and 64 bits,
// a sequence of one symbol, the empty sequence, items near 2^64, and the
// bounds of the queries
ADS_TEST( "wavelet-matrix" )
{
 std::mt19937_64 g( 1 );
 auto check = [ & ]( const std::vector< std::uint64_t > & x , int w ) {
  const WaveletMatrix M( x , w );
  const std::size_t n = x.size();
  CHECK( M.size() == n && M.empty() == ( n == 0 ) );
  CHECK( std::equal( x.begin() , x.end() , M.begin() , M.end() ) );
  std::vector< std::uint64_t > C = x;  // the symbols, and two absent
  C.push_back( 0 );
  C.push_back( w < 64 ? ( std::uint64_t( 1 ) << w ) - 1 : ~0ULL );
  if( w < 64 )
   C.push_back( std::uint64_t( 1 ) << w );  // too wide
  std::sort( C.begin() , C.end() );
  C.erase( std::unique( C.begin() , C.end() ) , C.end() );
  if( C.size() > 40 )
   C.resize( 40 );
  for( const auto c : C ) {
   std::size_t r = 0;
   for( std::size_t i = 0 ; i <= n ; ++i ) {
    CHECK( M.rank( c , i ) == r );
    if( i == n )
     break;
    if( x[ i ] == c ) {
     ++r;
     CHECK( M.select( c , r ) == i );
     }
    }
   CHECK_THROWS( ( void )M.select( c , r + 1 ) , contract_violation );
   }
  for( int q = 0 ; ( q < 200 ) && ( n > 0 ) ; ++q ) {
   std::size_t i = g() % ( n + 1 ) , j = g() % ( n + 1 );
   if( i > j )
    std::swap( i , j );
   std::vector< std::uint64_t > R( x.begin() + std::ptrdiff_t( i ) ,
				   x.begin() + std::ptrdiff_t( j ) );
   std::sort( R.begin() , R.end() );
   for( std::size_t k = 0 ; k < R.size() ; k += 1 + R.size() / 7 )
    CHECK( M.quantile( i , j , k ) == R[ k ] );
   CHECK_THROWS( ( void )M.quantile( i , j , R.size() ) , contract_violation );
   const std::uint64_t c = n > 0 ? x[ g() % n ] + ( g() % 3 ) - 1 : 0;
   CHECK(
     M.countLess( i , j , c ) ==
     std::size_t( std::lower_bound( R.begin() , R.end() , c ) - R.begin() ) );
   }
  CHECK_THROWS( ( void )M.access( n ) , contract_violation );
  CHECK_THROWS( ( void )M.rank( 0 , n + 1 ) , contract_violation );
  CHECK_THROWS( ( void )M.countLess( 1 , 0 , 0 ) , contract_violation );
  };
 for( const int w : { 1 , 2 , 3 , 8 , 64 } )
  for( const std::size_t n : { 0 , 1 , 2 , 7 , 513 , 3000 } ) {
   std::vector< std::uint64_t > x( n );
   for( auto & v : x )
    v = w == 64 ? g() : g() % ( std::uint64_t( 1 ) << w );
   check( x , w );
   }
 check( std::vector< std::uint64_t >( 1000 , 5 ) , 3 );  // one symbol
 std::vector< std::uint64_t > big = { ~0ULL , 0 , ~0ULL - 1 , 1ULL << 63 };
 check( big , 64 );
 const WaveletMatrix A( big );  // the width of the largest
 CHECK( A.width() == 64 && A[ 0 ] == ~0ULL );
 const WaveletMatrix B( std::vector< std::uint64_t >{ 4 , 1 } );
 CHECK( B.width() == 3 && B.quantile( 0 , 2 , 0 ) == 1 &&
	B.countLess( 0 , 2 , 100 ) == 2 && B.rank( 9 , 2 ) == 0 );
 const WaveletMatrix E;
 CHECK( E.empty() && E.sizeInBits() == 0 );
 CHECK_THROWS( WaveletMatrix( std::vector< std::uint64_t >{ 8 } , 3 ) ,
	       contract_violation );
 CHECK_THROWS( WaveletMatrix( std::vector< std::uint64_t >{ 1 } , 65 ) ,
	       contract_violation );
 }

/// the strings of the round trips of the coders: empty, one byte, one
/// distinct byte, two, all 256, a skewed source whose codes of Huffman
/// reach the limit of 11 bits, uniform bytes, a text, and sizes around the
/// four streams and the groups of 4
std::vector< std::vector< std::uint8_t > > coderInputs( void )
{
 std::mt19937_64 g( 7 );
 std::vector< std::vector< std::uint8_t > > S = {
  {} , { 42 } , std::vector< std::uint8_t >( 1000 , 9 ) , { 0 , 255 }
  };
 std::vector< std::uint8_t > all( 256 );
 for( int i = 0 ; i < 256 ; ++i )
  all[ std::size_t( i ) ] = std::uint8_t( i );
 S.push_back( all );
 for( const std::size_t n : { 2 , 3 , 5 , 7 , 15 , 16 , 17 , 100003 } ) {
  std::vector< std::uint8_t > u( n ) , z( n );
  for( auto & c : u )
   c = std::uint8_t( g() );
  // Fibonacci-like frequencies: byte k with probability about 2^-k
  for( auto & c : z )
   c =
     std::uint8_t( std::min( 40 , std::countr_zero( g() | ( 1ULL << 40 ) ) ) );
  S.push_back( u );
  S.push_back( z );
  }
 const std::string t = "it was the best of times, it was the worst of "
		       "times, it was the age of wisdom, it was the age of "
		       "foolishness";
 std::vector< std::uint8_t > text;
 for( int r = 0 ; r < 2000 ; ++r )
  text.insert( text.end() , t.begin() , t.end() );
 S.push_back( text );
 return( S );
 }

// the code of Huffman of bytes: the round trip, the lengths within 11 bits
// and their Kraft sum, the size within the entropy and one bit per byte
// (and the header), package-merge against the code of Huffman when it fits
// and on a skewed source that it cuts, the decoder with a window of 12
// bits (from 2^18 bytes on), and the malformed inputs
ADS_TEST( "huffman-coder" )
{
 for( const auto & s : coderInputs() ) {
  const auto c = huffmanCompress( s );
  CHECK( huffmanDecompress( c ) == s );
  if( s.size() > 1000 ) {
   const double h = entropy( std::string_view(
     reinterpret_cast< const char * >( s.data() ) , s.size() ) );
   CHECK( 8.0 * double( c.size() ) <=
	  double( s.size() ) * ( h + 1 ) + 8 * 200 );
   }
  }
 std::array< std::uint64_t , 256 > f{};
 for( int k = 0 ; k < 40 ; ++k )
  f[ std::size_t( k ) ] = 1ULL << ( 40 - k );
 const auto len = limitedHuffmanLengths( f , 11 );
 std::uint64_t kraft = 0;
 for( int k = 0 ; k < 256 ; ++k ) {
  CHECK( ( len[ std::size_t( k ) ] > 0 ) == ( k < 40 ) );
  CHECK( len[ std::size_t( k ) ] <= 11 );
  if( len[ std::size_t( k ) ] > 0 )
   kraft += 1ULL << ( 11 - len[ std::size_t( k ) ] );
  }
 CHECK( kraft == 2048 );                            // complete
 const auto free = limitedHuffmanLengths( f , 40 );  // Huffman: 1, 2, ...
 CHECK( free[ 0 ] == 1 && free[ 1 ] == 2 && free[ 38 ] == 39 &&
	free[ 39 ] == 39 );
 std::array< std::uint64_t , 256 > one{};
 one[ 5 ] = 3;
 CHECK( limitedHuffmanLengths( one , 11 )[ 5 ] == 1 );
 CHECK_THROWS( ( void )huffmanDecompress( std::vector< std::uint8_t >( 5 ) ) ,
	       contract_violation );
 // the window of 12 bits, from 2^18 bytes on: skewed (codes up to 11
 // bits) and uniform bytes, at the threshold and past it
 std::mt19937_64 g( 13 );
 for( const std::size_t n :
      { std::size_t( 1 ) << 18 , std::size_t( 300001 ) } ) {
  std::vector< std::uint8_t > z( n ) , u( n );
  for( auto & x : z )
   x =
     std::uint8_t( std::min( 40 , std::countr_zero( g() | ( 1ULL << 40 ) ) ) );
  for( auto & x : u )
   x = std::uint8_t( g() );
  CHECK( huffmanDecompress( huffmanCompress( z ) ) == z &&
	 huffmanDecompress( huffmanCompress( u ) ) == u );
  }
 auto c = huffmanCompress( coderInputs().back() );
 c[ 9 ] = 0x11;  // two codes of 1 bit too many
 CHECK_THROWS( ( void )huffmanDecompress( c ) , contract_violation );
 }

// rANS of order 0: the round trip, the size within a percent of the
// entropy (and the header) on the large strings, the scaled frequencies
// (sum, positive ones kept positive, a single byte), and the malformed
// inputs
ADS_TEST( "rans-coder" )
{
 for( const auto & s : coderInputs() ) {
  const auto c = ransCompress( s );
  CHECK( ransDecompress( c ) == s );
  if( s.size() > 10000 ) {
   const double h = entropy( std::string_view(
     reinterpret_cast< const char * >( s.data() ) , s.size() ) );
   CHECK( 8.0 * double( c.size() ) <=
	  double( s.size() ) * h * 1.01 + 8 * 600 );
   }
  }
 std::array< std::uint64_t , 256 > f{};
 f[ 0 ] = 1000000;
 for( int k = 1 ; k < 256 ; ++k )
  f[ std::size_t( k ) ] = 1;
 const auto g = scaleFrequencies( f , 12 );
 std::uint64_t sum = 0;
 for( const auto x : g ) {
  CHECK( x >= 1 );
  sum += x;
  }
 CHECK( sum == 4096 && g[ 0 ] == 4096 - 255 );
 std::array< std::uint64_t , 256 > one{};
 one[ 200 ] = 1;
 CHECK( scaleFrequencies( one , 12 )[ 200 ] == 4096 );
 CHECK_THROWS( ( void )scaleFrequencies( {} , 12 ) , contract_violation );
 CHECK_THROWS( ( void )ransDecompress( std::vector< std::uint8_t >( 20 ) ) ,
	       contract_violation );
 auto c = ransCompress( coderInputs().back() );
 c[ 8 ] ^= 1;  // the frequencies sum wrong
 CHECK_THROWS( ( void )ransDecompress( c ) , contract_violation );
 }

// rANS on malformed streams, each in a vector of its own size, so that
// AddressSanitizer sees a read past it: every cut of the padding, of the
// words or of the header is rejected; a bit of a state flipped, or a slot
// moved from the most frequent byte to another (the sum still M), either
// is rejected or gives n bytes, and reads no byte out of the input
ADS_TEST( "rans-corrupted" )
{
 auto safe = []( const std::vector< std::uint8_t > & c , std::size_t n ) {
  try {
   return( ransDecompress( c ).size() == n );
   }
  catch( const contract_violation & ) {
   return( true );
   }
  };
 for( const auto & s : coderInputs() ) {
  const auto c = ransCompress( s );
  for( const std::size_t k :
       { std::size_t( 1 ) , std::size_t( 2 ) , std::size_t( 8 ) ,
	 std::size_t( 9 ) , ( c.size() - 536 ) / 2 , c.size() - 536 ,
	 c.size() - 535 , c.size() } ) {
   if( ( k == 0 ) || ( k > c.size() ) )
    continue;
   const std::vector< std::uint8_t > t( c.begin() ,
					c.end() - std::ptrdiff_t( k ) );
   CHECK_THROWS( ( void )ransDecompress( t ) , contract_violation );
   }
  if( s.empty() )
   continue;
  for( std::size_t b = 0 ; b < 128 ; b += 5 ) {  // the four states
   auto d = c;
   d[ 8 + 512 + b / 8 ] ^= std::uint8_t( 1u << ( b % 8 ) );
   CHECK( safe( d , s.size() ) );
   }
  std::size_t top = 0;  // the most frequent byte
  for( std::size_t x = 1 ; x < 256 ; ++x )
   if( c[ 8 + 2 * x ] + 256 * c[ 9 + 2 * x ] >
       c[ 8 + 2 * top ] + 256 * c[ 9 + 2 * top ] )
    top = x;
  for( const std::size_t x :
       { std::size_t( 0 ) , std::size_t( 39 ) , std::size_t( 255 ) } ) {
   if( ( x == top ) || ( c[ 8 + 2 * top ] + 256 * c[ 9 + 2 * top ] < 2 ) )
    continue;
   auto d = c;
   d[ 8 + 2 * top ] = std::uint8_t( d[ 8 + 2 * top ] - 1 );
   if( d[ 8 + 2 * top ] == 0xFF )
    --d[ 9 + 2 * top ];
   if( ++d[ 8 + 2 * x ] == 0 )
    ++d[ 9 + 2 * x ];
   CHECK( safe( d , s.size() ) );
   }
  }
 }

// tANS of order 0: the round trip, the size within a percent of the
// entropy (and the header) on the large strings, and the malformed inputs
ADS_TEST( "tans-coder" )
{
 for( const auto & s : coderInputs() ) {
  const auto c = tansCompress( s );
  CHECK( tansDecompress( c ) == s );
  if( s.size() > 10000 ) {
   const double h = entropy( std::string_view(
     reinterpret_cast< const char * >( s.data() ) , s.size() ) );
   CHECK( 8.0 * double( c.size() ) <=
	  double( s.size() ) * h * 1.01 + 8 * 600 );
   }
  }
 CHECK_THROWS( ( void )tansDecompress( std::vector< std::uint8_t >( 20 ) ) ,
	       contract_violation );
 auto c = tansCompress( coderInputs().back() );
 c[ 8 ] ^= 1;  // the frequencies sum wrong
 CHECK_THROWS( ( void )tansDecompress( c ) , contract_violation );
 auto d = tansCompress( coderInputs().back() );
 d[ 8 + 512 ] ^= 0x40;  // a wrong length of the stream
 CHECK_THROWS( ( void )tansDecompress( d ) , contract_violation );
 }

// the reciprocals of the entropy coders against the divisions they replace:
// C( s , y ) of rANS for every frequency f in [ 1 , 4096 ] (the cumulative
// frequency 0 and M - f) on the lowest and the highest 2 f states that the
// encoder divides, every residue at the top, where the reciprocal alone
// failed for 383 frequencies; the bits of tANS for every frequency in
// [ 1 , 2048 ] and every state in [ L , 2 L )
ADS_TEST( "coder-reciprocals" )
{
 constexpr std::uint32_t M = 1u << 12 , L = 1u << 11;
 std::size_t wrong = 0;
 for( std::uint32_t f = 1 ; f <= M ; ++f )
  for( const std::uint32_t c : { 0u , M - f } ) {
   const auto z = detail::ransSymbol( f , c );
   const std::uint32_t lo = 16 * f , hi = z.max;
   auto check = [ & ]( std::uint32_t y ) {
    const std::uint64_t want = std::uint64_t( M ) * ( y / f ) + c + y % f;
    wrong += detail::ransEncodeStep( y , z ) != want;
    };
   for( std::uint32_t y = lo ; y < lo + 2 * f ; ++y )
    check( y );
   for( std::uint32_t y = hi - ( 2 * f - 1 ) ; ; ++y ) {
    check( y );
    if( y == hi )
     break;
    }
   }
 CHECK( wrong == 0 );
 wrong = 0;
 for( std::uint32_t f = 1 ; f <= L ; ++f ) {
  const std::uint32_t delta = detail::tansDelta( f );
  for( std::uint32_t x = L ; x < 2 * L ; ++x ) {
   const std::uint32_t k = ( x + delta ) >> 16 , y = x >> k;
   wrong += ( y < f ) || ( y >= 2 * f );
   }
  }
 CHECK( wrong == 0 );
 }

// every entropy coder round-tripped on 10^6 bytes of sources of 2 to 5
// symbols, the first of probability p and the others sharing 1 - p, from
// p = 0.5 to 0.9999, the scaled frequencies near M of the reciprocals that
// were not exact: rANS wrote wrong bytes on them at p = 0.999 (frequencies
// 4092 and 4); the round trip is checked here, so that it fails at the
// contract level 0 too, where no audit of the encoder decodes
ADS_TEST( "entropy-coders-sweep" )
{
 std::mt19937_64 g( 65 );
 std::uniform_real_distribution< double > u( 0 , 1 );
 constexpr std::size_t n = 1000000;
 for( const double p : { 0.5 , 0.7 , 0.72 , 0.75 , 0.9 , 0.99 , 0.999 ,
			 0.9999 } )
  for( int m = 2 ; m <= 5 ; ++m ) {
   std::vector< std::uint8_t > s( n );
   for( auto & x : s ) {
    const double r = u( g );
    const int j =
      r < p ? 0
	    : std::min( m - 1 , 1 + int( ( r - p ) / ( 1 - p ) * ( m - 1 ) ) );
    x = std::uint8_t( 3 + 61 * j );  // apart, with bytes between
    }
   CHECK( ransDecompress( ransCompress( s ) ) == s );
   CHECK( tansDecompress( tansCompress( s ) ) == s );
   CHECK( huffmanDecompress( huffmanCompress( s ) ) == s );
   std::map< std::uint8_t , std::uint64_t > counts;
   for( const auto x : s )
    ++counts[ x ];
   const std::span< const std::uint8_t > t( s );
   const auto a = arithmeticEncode( t , counts );
   CHECK( arithmeticDecode( std::span< const std::uint8_t >( a ) , n ,
			    counts ) == s );
   }
 }

// the directly addressable codes: every item of sequences of geometric,
// uniform and skewed integers, of all zeros, of one item, of the largest
// integers; the widths cover the bits of the largest item, and the bits
// stay within those of a plain array of fixed width (and its ranks) and
// below those of a split in bytes on a skewed sequence; the levels of a
// fixed width; the bound on the number of levels
ADS_TEST( "direct-access-codes" )
{
 std::mt19937_64 g( 13 );
 auto check = [ & ]( const std::vector< std::uint64_t > & x ) {
  const DirectAccessCodes D( x );
  CHECK( D.size() == x.size() && D.empty() == x.empty() );
  CHECK( std::equal( x.begin() , x.end() , D.begin() , D.end() ) );
  std::uint64_t m = 0;
  for( const auto v : x )
   m |= v;
  int sum = 0;
  for( const int b : D.widths() ) {
   CHECK( b >= 1 );
   sum += b;
   }
  if( ! x.empty() )
   CHECK( sum == std::max( 1 , int( std::bit_width( m ) ) ) );
  CHECK( D.sizeInBits() <=
	 std::size_t( 1.05 * double( x.size() ) * std::max( 1 , sum ) ) +
	   2048 );
  CHECK_THROWS( ( void )D.access( x.size() ) , contract_violation );
  return( D.sizeInBits() );
  };
 std::geometric_distribution< std::uint64_t > G( 0.01 );
 for( const std::size_t n : { 1 , 2 , 100 , 5000 } ) {
  std::vector< std::uint64_t > a( n ) , b( n ) , c( n );
  for( auto & v : a )
   v = G( g );
  for( auto & v : b )
   v = g() >> ( g() % 64 );
  for( auto & v : c )
   v = g() % 4;
  check( a );
  check( b );
  check( c );
  }
 check( std::vector< std::uint64_t >( 300 , 0 ) );
 check( std::vector< std::uint64_t >( 300 , ~0ULL ) );
 check( std::vector< std::uint64_t >{ 1ULL << 63 , 0 , 5 } );
 check( {} );
 for( const int b : { 1 , 4 , 8 , 64 } ) {  // the levels of fixed width
  std::vector< std::uint64_t > a( 3000 );
  for( auto & v : a )
   v = G( g ) << ( g() % 20 );
  const DirectAccessCodes D( a , b );
  CHECK( std::equal( a.begin() , a.end() , D.begin() , D.end() ) );
  const auto W = D.widths();
  for( std::size_t k = 0 ; k + 1 < W.size() ; ++k )
   CHECK( W[ k ] == b );
  CHECK( W.back() <= b );
  }
 CHECK_THROWS( DirectAccessCodes( std::vector< std::uint64_t >{ 1 } , 0 ) ,
	       contract_violation );
 std::vector< std::uint64_t > z( 20000 );  // 3 bits but a few of 40
 for( std::size_t i = 0 ; i < z.size() ; ++i )
  z[ i ] = i % 1000 == 0 ? ( 1ULL << 40 ) + i : i % 8;
 CHECK( check( z ) < 20000 * 5 );
 // the bound on the levels: at most h of them, never fewer bits than with
 // no bound, and more bits for fewer levels
 std::vector< std::uint64_t > y( 20000 );
 for( auto & v : y )
  v = G( g ) * ( g() % 64 == 0 ? 1000 : 1 );
 using L = DirectAccessCodes::Levels;
 const DirectAccessCodes U( y , L::UNCAPPED );
 CHECK( std::equal( y.begin() , y.end() , U.begin() , U.end() ) );
 CHECK( DirectAccessCodes( y ).widths().size() <= 3 );
 std::size_t prev = 0;
 for( const int h : { 1 , 2 , 3 , 4 , 64 } ) {
  const DirectAccessCodes D( y , L( h ) );
  CHECK( std::equal( y.begin() , y.end() , D.begin() , D.end() ) );
  CHECK( D.widths().size() <= std::size_t( h ) );
  CHECK( D.sizeInBits() + 2048 >= U.sizeInBits() );
  if( prev )
   CHECK( D.sizeInBits() <= prev + 2048 );
  prev = D.sizeInBits();
  }
 CHECK( DirectAccessCodes( y , L( 64 ) ).widths() == U.widths() );
 CHECK_THROWS( DirectAccessCodes( y , L( -1 ) ) , contract_violation );
 }

// the parse of LZ77 in linear time: the same lengths as the parse of the
// notes with no window, and the round trip, on random texts of small and
// large alphabets, on runs (copies that overlap their source), on texts of
// one symbol, on the empty text and on one symbol
ADS_TEST( "lz77-linear" )
{
 std::mt19937 g( 17 );
 auto check = [ & ]( const std::string & s ) {
  const auto L = lz77ParseLinear( s ) , B = lz77Parse( s );
  CHECK( lz77Decode( L ) == s );
  CHECK( L.size() == B.size() );
  for( std::size_t k = 0 ; k < std::min( L.size() , B.size() ) ; ++k )
   CHECK( L[ k ].length == B[ k ].length && L[ k ].next == B[ k ].next );
  };
 for( const int sigma : { 1 , 2 , 4 , 26 } )
  for( const std::size_t n : { 1 , 2 , 3 , 10 , 200 , 3000 } ) {
   std::string s;
   for( std::size_t i = 0 ; i < n ; ++i )
    s += char( 'a' + g() % sigma );
   check( s );
   }
 check( "" );
 check( "abababababababababab" );
 check( "aaaaaaaaaaaaaaaaaaaaaaaaab" );
 check( "abracadabra abracadabra abracadabra" );
 const auto P = lz77ParseLinear( "aaaa" );
 CHECK( P.size() == 2 && P[ 1 ].distance == 1 && P[ 1 ].length == 3 &&
	! P[ 1 ].next );
 }

// the bicriteria parse of LZ77: on small texts, with a search of the
// sources that is never cut, the lower bound against the optimum of every
// parse found by a dynamic program on the bounded quantity, and the parse
// against the optimum plus the proven gap, for both goals and many bounds;
// on larger texts (empty, one byte, one symbol repeated, random bytes, DNA
// with repeats, words) of sizes around 64, 128, 8192 and 16384, the round
// trip, the bound, the weights reported and the gap; the bounds out of
// reach, and the decoder on copies that overlap their source
ADS_TEST( "lz-bicriteria" )
{
 std::mt19937_64 g( 23 );
 const LZBicriteriaModel M{ 3 , 1 , { 0 , 5 , 20 , 100 , 200 } , 100000 ,
			    128 };
 // the least minimized quantity over the parses within the bound, by a
 // dynamic program on the place and the bounded quantity, the copies from
 // their closest source
 auto exact = [ & ]( const std::string & s , LZBicriteriaGoal goal ,
		     std::uint64_t bound ) {
  const std::size_t n = s.size();
  const std::uint64_t head = std::uint64_t( vbyteLength( n ) );
  const bool onTime = goal == LZBicriteriaGoal::time;
  if( onTime && ( bound < head ) )
   return( std::numeric_limits< std::uint64_t >::max() );
  const std::uint64_t R = onTime ? bound - head : bound ,
		      inf = std::numeric_limits< std::uint64_t >::max();
  std::vector< std::vector< std::uint64_t > > best(
    n + 1 , std::vector< std::uint64_t >( R + 1 , inf ) );
  best[ 0 ][ 0 ] = 0;
  for( std::size_t i = 0 ; i < n ; ++i ) {
   std::vector< LZBicriteriaPhrase > out;
   for( std::size_t k = 1 ; ( k <= 64 ) && ( i + k <= n ) ; ++k )
    out.push_back( { 0 , k } );
   for( std::size_t l = 1 ; i + l <= n ; ++l )
    for( std::size_t d = 1 ; d <= i ; ++d ) {
     std::size_t k = 0;
     while( ( k < l ) && ( s[ i - d + k ] == s[ i + k ] ) )
      ++k;
     if( k == l ) {
      out.push_back( { d , l } );
      break;
      }
     }
   for( const auto & f : out ) {
    const std::uint64_t fs = std::uint64_t(
			  f.distance == 0
			    ? vbyteLength( 2 * ( f.length - 1 ) ) + f.length
			    : vbyteLength( 2 * ( f.length - 1 ) + 1 ) +
				vbyteLength( f.distance - 1 ) ) ,
			ft = lzBicriteriaTime( { f } , M ) ,
			c = onTime ? ft : fs , w = onTime ? fs : ft;
    for( std::uint64_t r = 0 ; r + w <= R ; ++r )
     if( best[ i ][ r ] != inf )
      best[ i + f.length ][ r + w ] =
	std::min( best[ i + f.length ][ r + w ] , best[ i ][ r ] + c );
    }
   }
  const std::uint64_t z =
    *std::min_element( best[ n ].begin() , best[ n ].end() );
  return( ( ( z == inf ) || onTime ) ? z : z + head );
  };
 // the parse checked against its contracts, and its minimized quantity
 auto check = [ & ]( const std::string & s , LZBicriteriaGoal goal ,
		     std::uint64_t bound , std::uint64_t slack ,
		     const LZBicriteriaModel & m ) {
  const auto P = lzBicriteriaParse( s , goal , bound , m , slack );
  const auto C = lzBicriteriaEncode( s , P.phrases );
  CHECK( lzBicriteriaDecode( C ) == s );
  CHECK( C.size() == P.space );
  CHECK( lzBicriteriaTime( P.phrases , m ) == P.time );
  for( const auto & f : P.phrases )
   CHECK( ( f.distance > 0 ) ||
	  ( ( f.length >= 1 ) && ( f.length <= lzBicriteriaMaxLiterals ) ) );
  const bool onTime = goal == LZBicriteriaGoal::time;
  const double c = double( onTime ? P.time : P.space );
  const std::uint64_t r = onTime ? P.space : P.time;
  if( P.feasible ) {
   CHECK( r <= bound + slack );
   // a parse past the bound may well be below the lower bound
   CHECK( ( r > bound ) || ( P.lowerBound <= c + 1e-6 ) );
   CHECK( c <= P.lowerBound + P.gapBound + 1e-6 );
   }
  return( P );
  };
 auto random = [ & ]( std::size_t n , int sigma ) {
  std::string s;
  for( std::size_t i = 0 ; i < n ; ++i )
   s += char( 'a' + g() % unsigned( sigma ) );
  return( s );
  };
 // the small texts against the dynamic program
 for( const int sigma : { 1 , 2 , 4 } )
  for( const std::size_t n : { 1 , 2 , 5 , 17 , 40 , 150 } ) {
   // past 128 the copies of distance 129 to 16384 weigh 5 more in time
   const std::string s = random( n , sigma );
   for( const auto goal :
	{ LZBicriteriaGoal::time , LZBicriteriaGoal::space } ) {
    const bool onTime = goal == LZBicriteriaGoal::time;
    // the range of the bounded quantity, from its least to the one of the
    // parse of least minimized quantity
    const auto lo = lzBicriteriaParse( s , goal , 0 , M );
    const auto hi = lzBicriteriaParse(
      s , goal , std::numeric_limits< std::uint32_t >::max() , M );
    CHECK( ! lo.feasible || ( onTime ? lo.space : lo.time ) == 0 );
    const std::uint64_t a = onTime ? lo.space : lo.time ,
			b = onTime ? hi.space : hi.time;
    CHECK( hi.feasible && ( hi.gapBound == 0 ) );
    CHECK( double( onTime ? hi.time : hi.space ) ==
	   double( exact( s , goal , b ) ) );
    const std::uint64_t step = n > 100 ? ( b - a ) / 5 + 1 : 1;
    for( std::uint64_t R = a ; R <= b + 1 ; R += step ) {
     const std::uint64_t z = exact( s , goal , R );
     for( const std::uint64_t slack :
	  { std::uint64_t( 0 ) , std::uint64_t( 200 ) } ) {
      const auto P = check( s , goal , R , slack , M );
      CHECK( P.feasible ==
	     ( z != std::numeric_limits< std::uint64_t >::max() ) );
      if( P.feasible ) {
       CHECK( P.lowerBound <= double( z ) + 1e-6 );
       if( slack == 0 )
	CHECK( ( onTime ? P.time : P.space ) >= z );
       }
      }
     }
    }
   }
 // the larger texts, with the default model
 const LZBicriteriaModel D;
 std::vector< std::string > texts = { "" , "x" , std::string( 1 , '\0' ) ,
				      "abracadabra abracadabra abracadabra" };
 for( const std::size_t n : { 63 , 64 , 65 , 127 , 128 , 129 , 8191 , 8192 ,
			      8193 ,
			      16383 , 16384 , 16385 , 40000 } ) {
  texts.push_back( std::string( n , 'a' ) );
  texts.push_back( random( n , 256 ) );
  // DNA: random bases, then copies of earlier stretches with mutations
  std::string dna;
  while( dna.size() < n ) {
   if( ( dna.size() > 200 ) && ( g() % 3 != 0 ) ) {
    const std::size_t at = g() % ( dna.size() - 100 ) , len = 20 + g() % 80;
    std::string piece = dna.substr( at , len );
    piece[ g() % piece.size() ] = "ACGT"[ g() % 4 ];
    dna += piece;
    }
   else
    for( int k = 0 ; k < 50 ; ++k )
     dna += "ACGT"[ g() % 4 ];
   }
  dna.resize( n );
  texts.push_back( dna );
  // words of a Zipf law
  std::string words;
  while( words.size() < n ) {
   const std::size_t w =
     std::size_t( 1.0 / ( 1e-3 + double( g() % 1000 ) / 1000.0 ) );
   words += "w" + std::to_string( w % 300 ) + ( g() % 9 == 0 ? "\n" : " " );
   }
  words.resize( n );
  texts.push_back( words );
  }
 for( const auto & s : texts )
  for( const auto goal :
       { LZBicriteriaGoal::time , LZBicriteriaGoal::space } ) {
   const bool onTime = goal == LZBicriteriaGoal::time;
   const auto lo = check( s , goal , 0 , 0 , D );
   const auto hi =
     check( s , goal , std::numeric_limits< std::uint64_t >::max() / 2 , 0 ,
	    D );
   const std::uint64_t a = onTime ? lo.space : lo.time ,
		       b = onTime ? hi.space : hi.time;
   CHECK( a <= b );
   for( const double f : { 0.0 , 0.1 , 0.5 , 0.9 } ) {
    const std::uint64_t R = a + std::uint64_t( f * double( b - a ) );
    const auto P = check( s , goal , R , 0 , D );
    CHECK( P.feasible );
    const auto Q = check( s , goal , R , 2 * 200 + 2 * 65 , D );
    CHECK( Q.feasible );
    }
   // a bound below the least space or time: the parse of least of it
   if( a > 0 ) {
    const auto P = check( s , goal , a - 1 , 0 , D );
    CHECK( ! P.feasible && ( ( onTime ? P.space : P.time ) == a ) );
    }
   }
 // the decoder on copies that overlap their source, of every distance below
 // 16 and past it, and into a buffer of the exact size
 for( std::size_t d = 1 ; d <= 20 ; ++d ) {
  std::string s;
  for( std::size_t i = 0 ; i < d ; ++i )
   s += char( 'a' + i );
  const std::vector< LZBicriteriaPhrase > P = { { 0 , d } , { d , 100 } };
  for( std::size_t i = 0 ; i < 100 ; ++i )
   s += s[ i ];
  const auto C = lzBicriteriaEncode( s , P );
  CHECK( lzBicriteriaDecode( C ) == s );
  std::string out( s.size() , '?' );
  CHECK( lzBicriteriaDecode( C , std::span< char >( out ) ) == s.size() );
  CHECK( out == s );
  CHECK( lzBicriteriaSize( C ) == s.size() );
  }
 CHECK_THROWS( lzBicriteriaEncode( "ab" , { { 1 , 2 } } ) ,
	       contract_violation );
 }

// Stream VByte: the round trip and the size of every count of integers
// from 0 to 41 (the groups of 4 and the integers one at a time at the end)
// on the bounds of the lengths 1 to 4, and of 10^5 random ones of random
// lengths, against the variable-byte code; and the malformed inputs
ADS_TEST( "stream-vbyte" )
{
 std::mt19937_64 g( 11 );
 const std::uint32_t edge[] = { 0 ,     1 ,        255 ,      256 ,
				65535 ,
				65536 , 16777215 , 16777216 , 4294967295u };
 auto bytes = []( std::uint32_t v ) {
  return(
    std::size_t( 1 + ( v > 0xFF ) + ( v > 0xFFFF ) + ( v > 0xFFFFFF ) ) );
  };
 auto check = [ & ]( const std::vector< std::uint32_t > & x ) {
  const auto c = streamVByteEncode( x );
  std::size_t size = ( x.size() + 3 ) / 4;
  for( const auto v : x )
   size += bytes( v );
  CHECK( c.size() == size );
  CHECK( streamVByteDecode( c , x.size() ) == x );
  };
 for( std::size_t n = 0 ; n < 42 ; ++n ) {
  std::vector< std::uint32_t > x( n );
  for( auto & v : x )
   v = edge[ g() % 9 ];
  check( x );
  }
 std::vector< std::uint32_t > x( 100000 );
 for( auto & v : x )
  v = std::uint32_t( g() ) >> ( 8 * ( g() % 4 ) );
 check( x );
 const auto c = streamVByteEncode( x );
 CHECK_THROWS(
   ( void )streamVByteDecode( std::span( c ).first( c.size() - 1 ) ,
			      x.size() ) ,
   contract_violation );
 CHECK_THROWS( ( void )streamVByteDecode( c , x.size() - 1 ) ,
	       contract_violation );
 }

// the LA-vector against the sorted vector: every access and select, and the
// nextGEQ, rank and contains of each item, of the values next to them, of
// random values and of 0 and 2^64 - 1, for every width c of the
// corrections from 0 to 63 and for the tuned one, on the empty sequence, a
// single item, all items equal, the bounds 0 and 2^64 - 1 together, a line,
// noisy lines, runs of equal items, clusters, random gaps and random 64-bit
// items; one segment and at most a bit per item for the line, fewer bits
// than Elias-Fano on the line and on the clusters, the decoding and the
// iterators; random items of the whole range at the widths 62 and 63; an
// unsorted sequence and a width of 64 break the contracts
ADS_TEST( "la-vector" )
{
 std::mt19937_64 g( 61 );
 using U = std::uint64_t;
 auto check = [ & ]( const std::vector< U > & x , const LAVector & v ) {
  CHECK( v.size() == x.size() );
  CHECK( v.empty() == x.empty() );
  for( std::size_t i = 0 ; i < x.size() ; ++i ) {
   CHECK( v.access( i ) == x[ i ] );
   CHECK( v[ i ] == x[ i ] );
   CHECK( v.select( i + 1 ) == x[ i ] );
   }
  std::vector< U > Q = { 0 , 1 , ~U( 0 ) , ~U( 0 ) - 1 };
  for( const U a : x ) {
   Q.push_back( a );
   Q.push_back( a + 1 );
   Q.push_back( a - 1 );
   }
  for( int q = 0 ; q < 200 ; ++q )
   Q.push_back( g() );
  for( const U q : Q ) {
   const std::size_t r =
     std::size_t( std::lower_bound( x.begin() , x.end() , q ) - x.begin() );
   CHECK( v.nextGEQ( q ) == r );
   CHECK( v.rank( q ) == r );
   CHECK( v.contains( q ) == ( ( r < x.size() ) && ( x[ r ] == q ) ) );
   }
  CHECK( v.decode() == x );
  CHECK( std::vector< U >( v.begin() , v.end() ) == x );
  };
 std::vector< std::vector< U > > cases = {
  {} , { 0 } , { ~U( 0 ) } , { 0 , ~U( 0 ) } , std::vector< U >( 1000 , 42 )
  };
 for( int t = 0 ; t < 6 ; ++t ) {
  std::vector< U > x( 3000 );
  for( std::size_t i = 0 ; i < x.size() ; ++i )
   switch( t ) {
    case 0:
     x[ i ] = 7 + 13 * i;
     break;  // a line
    case 1:
     x[ i ] = 5 * i + g() % 9;
     break;  // noisy
    case 2:
     x[ i ] = ( i / 4 ) * 3;
     break;  // runs
    case 3:
     x[ i ] = ( i / 300 ) * 1000000 + g() % 1000;
     break;
    case 4:
     x[ i ] = g() % ( 128 * x.size() );
     break;  // random gaps
    default:
     x[ i ] = g();
     break;  // 64 bits
    }
  std::sort( x.begin() , x.end() );
  cases.push_back( x );
  }
 for( const auto & x : cases ) {
  for( int c = 0 ; c <= 63 ; c += ( c < 12 ? 1 : 17 ) )
   check( x , LAVector( x , c ) );
  check( x , LAVector( x , 63 ) );
  check( x , LAVector::tuned( x ) );
  }
 // the widest corrections, 62 and 63 bits, on random items of the whole
 // [ 0 , 2^64 ), packed near both ends too, where a correction against the
 // first item of a segment may pass 2^63 - 1 as a signed integer
 for( int t = 0 ; t < 24 ; ++t ) {
  std::vector< U > x( 1 + g() % 5000 );
  for( auto & a : x )
   switch( t % 3 ) {
    case 0:
     a = g();
     break;
    case 1:
     a = g() % 2 ? ~U( 0 ) - g() % 4096 : g() % 4096;
     break;
    default:
     a = g() >> ( g() % 64 );
     break;
    }
  std::sort( x.begin() , x.end() );
  for( const int c : { 62 , 63 } ) {
   const LAVector v( x , c );
   CHECK( v.decode() == x );
   for( std::size_t i = 0 ; i < x.size() ; i += 1 + x.size() / 64 )
    CHECK( v.access( i ) == x[ i ] );
   }
  }
 {  // a line: one segment
  const LAVector v( cases[ 5 ] , 2 );
  CHECK( v.segments() == 1 );
  CHECK( v.correctionsInBits() <= v.size() );
  }
 for( const std::size_t k : { std::size_t( 5 ) , std::size_t( 8 ) } ) {
  const LAVector v = LAVector::tuned( cases[ k ] );  // a line, clusters
  CHECK( v.sizeInBits() < EliasFano( cases[ k ] ).sizeInBits() );
  }
 CHECK_THROWS( LAVector( std::vector< U >{ 3 , 1 } ) , contract_violation );
 CHECK_THROWS( LAVector( cases[ 5 ] , 64 ) , contract_violation );
 CHECK_THROWS( ( void )LAVector( cases[ 5 ] ).access( 3000 ) ,
	       contract_violation );
 }

// FastLanes: the kernels of every width of 8, 16, 32 and 64 bits on random
// values and bases, the transposed layout (a permutation whose chains of
// differences are runs of W consecutive values in one lane), and the round
// trip of FOR, DELTA and RLE on 0, 1 and the counts around the vectors of
// 1024, on equal, random, narrow, sorted, run and extreme values, with the
// size of FOR; truncated codes and bad widths break the contracts
template< class T >
static void fastLanesCase( std::mt19937_64 & g )
{
 constexpr unsigned W = 8 * sizeof( T );
 constexpr std::size_t L = 1024 / W;
 std::vector< T > in( 1024 ) , out( 1024 );
 std::vector< std::uint8_t > buf( 128 * W + 8 );
 for( unsigned b = 0 ; b <= W ; ++b ) {
  const T base = T( g() );
  for( auto & v : in )
   v = T( base + ( b == W ? T( g() ) : T( g() & ( ( 1ULL << b ) - 1 ) ) ) );
  fastLanesPack< T >( in.data() , buf.data() , b , base );
  fastLanesUnpack< T >( buf.data() , out.data() , b , base );
  CHECK( out == in );
  }
 // the chains of the differences: the row 8 o + s of the lane l
 for( std::size_t l = 0 ; l < L ; ++l )
  for( std::size_t r = 0 ; r < W ; ++r ) {
   const std::size_t o = r / 8 ,
		     rho = ( ( o & 1 ) << 2 ) | ( o & 2 ) | ( o >> 2 );
   const std::size_t p = 16 * rho + 128 * ( r % 8 ) + l;
   CHECK( p % L == l );
   CHECK( fastLanesTransposed( p ) == fastLanesTransposed( l ) + r );
   CHECK( fastLanesTransposed( l ) % W == 0 );
   }
 for( const std::size_t n :
      { 0 , 1 , 2 , 31 , 1023 , 1024 , 1025 , 2047 , 2048 , 2049 , 5000 } )
  for( int kind = 0 ; kind < 6 ; ++kind ) {
   std::vector< T > x( n );
   T acc = T( g() );
   for( std::size_t i = 0 ; i < n ; ++i )
    x[ i ] = kind == 0   ? T( 7 )
	     : kind == 1 ? T( g() )
	     : kind == 2 ? T( 1000 + g() % 13 )
	     : kind == 3 ? T( acc += T( g() % 5 ) )
	     : kind == 4 ? T( ( i / ( 1 + g() % 40 ) ) % 3 == 0 ? 0 : ~T( 0 ) )
			 : ( i % 2 ? T( 0 ) : T( ~T( 0 ) ) );
   for( const auto s : { FastLanesScheme::FOR , FastLanesScheme::DELTA ,
			 FastLanesScheme::RLE } ) {
    const auto c = fastLanesEncode( x , s );
    CHECK( fastLanesDecode< T >( c , n , s ) == x );
    // the code and the values written in the room of the caller
    std::vector< std::uint8_t > into( 5 , 1 );
    std::vector< T > y( n , T( 3 ) );
    fastLanesEncode( x , into , s );
    fastLanesDecode< T >( into , std::span< T >( y ) , s );
    CHECK( ( into == c ) && ( y == x ) );
    if( ( s == FastLanesScheme::FOR ) && ( kind == 0 ) )
     CHECK( c.size() == ( n + 1023 ) / 1024 * ( 1 + sizeof( T ) ) );
    if( n > 0 )
     CHECK_THROWS( ( void )fastLanesDecode< T >(
		     std::span( c ).first( c.size() - 1 ) , n , s ) ,
		   contract_violation );
    }
   }
 CHECK_THROWS( fastLanesPack< T >( in.data() , buf.data() , W + 1 ) ,
	       contract_violation );
 }

ADS_TEST( "fastlanes" )
{
 std::mt19937_64 g( 71 );
 fastLanesCase< std::uint8_t >( g );
 fastLanesCase< std::uint16_t >( g );
 fastLanesCase< std::uint32_t >( g );
 fastLanesCase< std::uint64_t >( g );
 }

// ALP: the round trip bit for bit of double and float on 0 and 1 value,
// the counts around the vectors and the row groups, equal values,
// decimals, sorted decimals, full-precision values (by ALP-RD) and the
// special values (NaNs with payloads, infinities, -0, denormals, the
// extremes) alone and mixed with decimals; decimals take fewer bits than
// random values, which take ALP-RD; truncated codes break the contracts
template< class F >
static void alpCase( std::mt19937_64 & g )
{
 using U =
   std::conditional_t< sizeof( F ) == 8 , std::uint64_t , std::uint32_t >;
 using N = std::numeric_limits< F >;
 auto bits = []( F x ) { return( std::bit_cast< U >( x ) ); };
 auto same = [ & ]( const std::vector< F > & x , const std::vector< F > & y ) {
  if( x.size() != y.size() )
   return( false );
  for( std::size_t i = 0 ; i < x.size() ; ++i )
   if( bits( x[ i ] ) != bits( y[ i ] ) )
    return( false );
  return( true );
  };
 const std::vector< F > special = {
  N::quiet_NaN() ,     -N::quiet_NaN() ,
  N::signaling_NaN() , std::bit_cast< F >( U( bits( N::quiet_NaN() ) | 5 ) ) ,
  N::infinity() ,      -N::infinity() ,
  F( -0.0 ) ,          F( 0.0 ) ,
  N::denorm_min() ,    -N::denorm_min() ,
  N::min() / 4 ,       N::max() ,
  N::lowest() ,        N::min() ,
  N::epsilon()
  };
 std::uniform_int_distribution< int > D( -99999 , 99999 );
 std::uniform_real_distribution< F > R( -1 , 1 );
 auto check = [ & ]( const std::vector< F > & x ) {
  const auto c = alpCompress( x );
  CHECK( same( alpDecompress< F >( c , x.size() ) , x ) );
  // the code and the values written in the room of the caller
  std::vector< std::uint8_t > into( 5 , 1 );
  std::vector< F > y( x.size() , F( 2 ) );
  alpCompress( x , into );
  alpDecompress< F >( into , std::span< F >( y ) );
  CHECK( ( into == c ) && same( y , x ) );
  if( ! x.empty() )
   CHECK_THROWS( ( void )alpDecompress< F >(
		   std::span( c ).first( c.size() - 1 ) , x.size() ) ,
		 contract_violation );
  return( c );
  };
 for( const std::size_t n :
      { 0 , 1 , 2 , 1023 , 1024 , 1025 , 2049 , 102399 , 102400 , 102401 } )
  for( int kind = 0 ; kind < 5 ; ++kind ) {
   std::vector< F > x( n );
   F acc = 0;
   for( std::size_t i = 0 ; i < n ; ++i )
    x[ i ] = kind == 0   ? F( 3.25 )
	     : kind == 1 ? F( D( g ) ) / F( 100 )
	     : kind == 2 ? ( acc += F( g() % 100 ) / F( 10 ) )
	     : kind == 3 ? R( g )
			 : ( i % 7 == 0 ? special[ g() % special.size() ]
					: F( D( g ) ) / F( 1000 ) );
   const auto c = check( x );
   if( ( n == 102400 ) && ( kind == 1 ) )
    CHECK( 8 * c.size() < ( sizeof( F ) == 8 ? 24 : 30 ) * n );
   if( ( n == 102400 ) && ( kind == 3 ) ) {
    CHECK( c[ 0 ] == 1 );  // ALP-RD
    CHECK( c.size() < sizeof( F ) * n );
    }
   }
 check( special );
 std::vector< F > all( 3000 );
 for( std::size_t i = 0 ; i < all.size() ; ++i )
  all[ i ] = special[ i % special.size() ];
 check( all );
 }

ADS_TEST( "alp" )
{
 std::mt19937_64 g( 73 );
 alpCase< double >( g );
 alpCase< float >( g );
 }

// FSST: the table built from repetitive strings (urls) codes them in less
// than half of their bytes, each string decoded alone by its place, the
// table serialized and read back; the strings with every byte from 0 to
// 255 (each one escaped or a symbol), the empty strings, a column of only
// empty strings, one string, the empty column, long strings over the
// sample of 16 KB; a deserialized table whose symbols of 2 bytes hold
// every byte, so that no byte can end a string; a code with an escape at
// its end or a code past the symbols breaks the contracts
ADS_TEST( "fsst" )
{
 std::mt19937_64 g( 79 );
 auto roundTrip = [ & ]( const std::vector< std::string > & S ) {
  const FSSTColumn C( S );
  CHECK( C.size() == S.size() );
  CHECK( C.empty() == S.empty() );
  std::string buf;
  for( std::size_t i = 0 ; i < S.size() ; ++i ) {
   CHECK( C[ i ] == S[ i ] );
   buf.assign( C.bound( i ) , '\0' );
   CHECK( C.decode( i , buf.data() ) == S[ i ].size() );
   CHECK( buf.compare( 0 , S[ i ].size() , S[ i ] ) == 0 );
   }
  const FSSTTable T = FSSTTable::deserialize( C.table().serialize() );
  CHECK( T.symbols() == C.table().symbols() );
  CHECK( T.symbols() <= 255 );
  for( std::size_t c = 0 ; c < T.symbols() ; ++c ) {
   CHECK( T.symbol( c ) == C.table().symbol( c ) );
   CHECK( ( T.symbol( c ).size() >= 1 ) && ( T.symbol( c ).size() <= 8 ) );
   }
  for( std::size_t i = 0 ; i < S.size() ; ++i ) {
   CHECK( T.decode( C.code( i ) ) == S[ i ] );
   CHECK( T.encode( S[ i ] ) == std::vector< std::uint8_t >(
				  C.code( i ).begin() , C.code( i ).end() ) );
   }
  // the column rebuilt in the room of another one
  FSSTColumn D( std::vector< std::string >{ "xyz" , "" , "abcabcabc" } );
  D.assign( S );
  CHECK( ( D.size() == S.size() ) && ( D.codeBytes() == C.codeBytes() ) );
  for( std::size_t i = 0 ; i < S.size() ; ++i )
   CHECK( D[ i ] == S[ i ] );
  return( C );
  };
 std::vector< std::string > urls;
 std::size_t bytes = 0;
 const char * host[] = { "www.example.com" , "en.wikipedia.org" ,
			 "github.com" ,
			 "di.unipi.it" };
 for( int i = 0 ; i < 3000 ; ++i ) {
  urls.push_back( std::string( "https://" ) + host[ g() % 4 ] + "/page/" +
		  std::to_string( g() % 5000 ) + ( g() % 3 ? ".html" : "" ) );
  bytes += urls.back().size();
  }
 const FSSTColumn C = roundTrip( urls );
 CHECK( 2 * C.codeBytes() < bytes );
 CHECK( C.table().symbols() > 0 );
 std::vector< std::string > every;
 for( int k = 0 ; k < 50 ; ++k ) {
  std::string s;
  for( int b = 0 ; b < 256 ; ++b )
   s += char( std::uint8_t( ( b + k ) % 256 ) );
  every.push_back( s );
  every.push_back( "" );
  every.push_back( std::string( 1 , char( 255 ) ) );
  every.push_back( std::string( 9 , char( 0 ) ) );
  }
 roundTrip( every );
 roundTrip( std::vector< std::string >( 10 , "" ) );
 roundTrip( { "a" } );
 roundTrip( {} );
 std::vector< std::string > longs;
 for( int k = 0 ; k < 40 ; ++k ) {
  std::string s;
  for( int i = 0 ; i < 2000 ; ++i )
   s += char( 'a' + ( g() % 4 == 0 ? g() % 26 : i % 7 ) );
  longs.push_back( s );
  }
 roundTrip( longs );
 // a table applied to strings it was not built from
 const FSSTTable T( urls );
 for( const auto & s : every )
  CHECK( T.decode( T.encode( s ) ) == s );
 std::vector< std::uint8_t > full( 1 + 128 , 2 );
 full[ 0 ] = 128;
 for( int b = 0 ; b < 256 ; ++b )
  full.push_back( std::uint8_t( b ) );
 const FSSTTable U = FSSTTable::deserialize( full );
 CHECK( U.symbols() == 128 );
 for( const auto & s : every )
  CHECK( U.decode( U.encode( s ) ) == s );
 for( const auto & s : urls )
  CHECK( U.decode( U.encode( s ) ) == s );
 const std::vector< std::uint8_t > open = { FSSTTable::ESCAPE } ,
				   past = { std::uint8_t( 254 ) };
 CHECK_THROWS( ( void )T.decode( open ) , contract_violation );
 if( T.symbols() < 255 )
  CHECK_THROWS( ( void )T.decode( past ) , contract_violation );
 CHECK_THROWS( ( void )FSSTTable().symbol( 0 ) , contract_violation );
 }

/*--------------------------------------------------------------------------*/
/*-------------------------------- MAIN ------------------------------------*/
/*--------------------------------------------------------------------------*/

int main( int argc , char ** argv )
{
 return( ADS::test::main( argc , argv ) );
 }

// the cursor of Elias-Fano from the first item and from every place, for
// sizes around 64 and universes from 1 to that of 64 bits, against the
// items; the constructors from a span and from the iterators of a list,
// the same codes as from a vector, for both kinds of inventory; a cursor
// past the end; the braced lists of none, one and two items
ADS_TEST( "elias-fano-cursor" )
{
 std::mt19937_64 g( 11 );
 for( std::size_t n : { 0 , 1 , 2 , 63 , 64 , 65 , 1000 } )
  for( std::uint64_t u : { std::uint64_t( 1 ) , std::uint64_t( 100 ) ,
			   std::uint64_t( 1 ) << 20 , ~std::uint64_t( 0 ) } ) {
   std::vector< std::uint64_t > x( n );
   for( auto & y : x )
    y = g() % u;
   std::sort( x.begin() , x.end() );
   const EliasFano e( x , u );
   std::vector< std::uint64_t > y;
   for( auto c = e.cursor() ; c.valid() ; ++c )
    y.push_back( *c );
   CHECK( y == x );
   for( std::size_t i = 0 ; i <= n ; i += 1 + n / 7 ) {
    auto c = e.cursor( i );
    CHECK( c.index() == i );
    if( i < n ) {
     CHECK( c.value() == x[ i ] );
     c.next();
     CHECK( ( c.index() == i + 1 ) &&
	    ( ( i + 1 == n ) ? ! c.valid() : ( c.value() == x[ i + 1 ] ) ) );
     }
    else
     CHECK( ! c.valid() );
    }
   const EliasFano s( std::span< const std::uint64_t >( x ) , u );
   CHECK( ( s.decode() == x ) && ( s.codeBits() == e.codeBits() ) );
   const std::list< std::uint64_t > L( x.begin() , x.end() );
   const EliasFano t( L.begin() , L.end() , u );
   CHECK( ( t.decode() == x ) && ( t.lowWidth() == e.lowWidth() ) );
   const LazyEliasFano z( std::span< const std::uint64_t >( x ) , u );
   CHECK( z.decode() == x );
   if( n > 0 )
    CHECK( EliasFano( std::span< const std::uint64_t >( x ) ).universe() ==
	   x.back() + 1 );
   }
 const EliasFano e( std::vector< std::uint64_t >{ 1 , 2 } );
 CHECK_THROWS( ( void )e.cursor( 3 ) , contract_violation );
 // the braced lists, which pick one constructor: none, one and two items,
 // with and without the universe, and of the items of 128 bits
 const EliasFano b0( {} , 10 ) , b1( { 7 } ) , b2( { 3 , 9 } , 16 );
 const EliasFano c0( {} ) , c1( { 7 } , 8 ) , c2( { 3 , 9 } );
 CHECK( b0.empty() && ( b0.universe() == 10 ) && c0.empty() );
 CHECK( ( b1.decode() == std::vector< std::uint64_t >{ 7 } ) &&
	( b1.universe() == 8 ) && ( c1.decode() == b1.decode() ) );
 CHECK( ( b2.decode() == std::vector< std::uint64_t >( { 3 , 9 } ) ) &&
	( b2.universe() == 16 ) && ( c2.universe() == 10 ) );
 const LazyEliasFano l2( { 3 , 9 } );
 CHECK( l2.decode() == b2.decode() );
 const WideEliasFano w2( { Word128( 1 , 0 ) , Word128( 2 , 5 ) } );
 CHECK( ( w2.size() == 2 ) && ( w2.access( 1 ) == Word128( 2 , 5 ) ) );
 }

// Elias-Fano of the items of 128 bits: universes of 2^1 to 2^127 and the
// largest of 128 bits, sizes around 64, so that the low bits of an item
// are fewer than 64, 64 or more, up to 128 in two fields; access(),
// nextGEQ() and contains() against the items and against probes at
// random, the cursor, the default universe; the codes of items of 64 bits
// equal to those of EliasFano
ADS_TEST( "elias-fano-wide" )
{
 std::mt19937_64 g( 13 );
 const Word128 top( ~std::uint64_t( 0 ) , ~std::uint64_t( 0 ) );
 for( int ub : { 1 , 63 , 64 , 65 , 80 , 127 , 128 } )
  for( std::size_t n : { 1 , 2 , 64 , 65 , 500 } ) {
   const Word128 u = ub == 128 ? top : Word128( 1 ) << ub;
   std::vector< Word128 > x( n );
   for( auto & y : x ) {
    const Word128 r( g() , g() );
    y = ub == 128 ? r : ( r & ( u - Word128( 1 ) ) );
    if( y == top )
     y = top - Word128( 1 );
    }
   std::sort( x.begin() , x.end() );
   const WideEliasFano e( x , u );
   CHECK( ( e.size() == n ) && ( e.universe() == u ) && ( e.decode() == x ) );
   CHECK( e.lowWidth() <= 128 );
   std::size_t i = 0;
   for( auto c = e.cursor() ; c.valid() ; ++c , ++i )
    CHECK( ( *c == x[ i ] ) && ( e.access( i ) == x[ i ] ) );
   for( std::size_t j = 0 ; j < n ; j += 1 + n / 9 ) {
    const std::size_t lb = std::size_t(
      std::lower_bound( x.begin() , x.end() , x[ j ] ) - x.begin() );
    CHECK( ( e.nextGEQ( x[ j ] ) == lb ) && e.contains( x[ j ] ) );
    }
   for( int k = 0 ; k < 20 ; ++k ) {
    Word128 z( g() , g() );
    if( ub < 128 )
     z = z & ( u - Word128( 1 ) );
    const std::size_t lb =
      std::size_t( std::lower_bound( x.begin() , x.end() , z ) - x.begin() );
    CHECK( e.nextGEQ( z ) == lb );
    }
   CHECK( e.nextGEQ( u ) == n );
   }
 const std::vector< Word128 > w{ Word128( 5 , 7 ) , Word128( ~0ull , 3 ) };
 const WideEliasFano big( w , top );
 CHECK( ( big.lowWidth() > 64 ) && ( big.decode() == w ) );
 CHECK( WideEliasFano( w ).universe() == Word128( ~0ull , 4 ) );
 std::vector< std::uint64_t > a( 300 );
 for( auto & y : a )
  y = g() % 100000;
 std::sort( a.begin() , a.end() );
 const std::vector< Word128 > b( a.begin() , a.end() );
 const EliasFano ea( a , 100000 );
 const WideEliasFano eb( b , Word128( 100000 ) );
 CHECK( ( ea.codeBits() == eb.codeBits() ) &&
	( ea.lowWidth() == eb.lowWidth() ) );
 for( std::size_t k = 0 ; k < a.size() ; ++k )
  CHECK( eb.access( k ) == Word128( ea.access( k ) ) );
 }

// the select of SelectDirectory against a scan, on vectors of densities
// from 1/1000 to 999/1000, with runs of 2^17 and 2^20 equal bits that make
// sparse blocks and sparse groups of either value, for both selects and
// for one; its bits per bit, about 0.31 per bit selected where the bits
// are spread; the bits read back from getUnaligned() as from get()
ADS_TEST( "select-directory" )
{
 std::mt19937_64 g( 23 );
 auto check = [ & ]( const BitVector & b ) {
  std::vector< std::size_t > at[ 2 ];
  for( std::size_t i = 0 ; i < b.size() ; ++i )
   at[ b[ i ] ].push_back( i );
  const SelectDirectory d( b );
  CHECK( ( d.ones() == at[ 1 ].size() ) && ( d.zeros() == at[ 0 ].size() ) );
  for( const bool v : { false , true } )
   for( std::size_t k = 0 ; k < at[ v ].size() ;
	k += 1 + at[ v ].size() / 5000 )
    CHECK( ( v ? d.select1( k + 1 ) : d.select0( k + 1 ) ) == at[ v ][ k ] );
  for( const bool v : { false , true } )
   if( ! at[ v ].empty() )
    CHECK( ( v ? d.select1( at[ v ].size() ) : d.select0( at[ v ].size() ) ) ==
	   at[ v ].back() );
  const SelectDirectory o( b , SelectDirectory::Selects::ONES );
  CHECK( o.selects( true ) && ! o.selects( false ) );
  if( ! at[ 1 ].empty() )
   CHECK( o.select1( at[ 1 ].size() ) == at[ 1 ].back() );
  return( d );
  };
 for( const std::size_t n : { 0 , 1 , 63 , 64 , 65 , 4000 , 300000 } )
  for( const unsigned per : { 1u , 100u , 500u , 900u , 999u } ) {
   BitVector b( n );
   for( std::size_t i = 0 ; i < n ; ++i )
    b.set( i , g() % 1000 < per );
   const SelectDirectory d = check( b );
   if( ( n == 300000 ) && ( per == 500 ) )  // 0.3125 per bit and a little
    CHECK( double( d.directoryBits() ) / double( n ) < 0.33 );
   }
 for( const std::size_t run :
      { std::size_t( 1 ) << 17 , std::size_t( 1 ) << 20 } ) {
  // runs of 1s and of 0s among bits at random: sparse blocks and groups
  BitVector b;
  for( int r = 0 ; r < 6 ; ++r ) {
   for( int i = 0 ; i < 3000 ; ++i )
    b.push_back( g() % 2 );
   for( std::size_t i = 0 ; i < run ; ++i )
    b.push_back( r % 2 );
   }
  ( void )check( b );
  }
 BitVector f( 5000 );
 for( std::size_t i = 0 ; i < f.size() ; ++i )
  f.set( i , g() % 2 );
 for( int len = 0 ; len <= 57 ; ++len )
  for( std::size_t i = 0 ; i + std::size_t( len ) <= f.size() ; i += 37 )
   CHECK( f.getUnaligned( i , len ) == f.get( i , len ) );
 CHECK_THROWS(
   ( void )SelectDirectory( f , SelectDirectory::Selects::ONES ).select0( 1 ) ,
   contract_violation );
 }

// SelectEliasFano against EliasFano and the items: access(), nextGEQ(),
// contains() and the cursor, on uniform items, on clusters, on repeated
// items and on a bucket of 10^5 items (a sparse group of the 0s of H), in
// fewer bits
ADS_TEST( "elias-fano-select" )
{
 std::mt19937_64 g( 29 );
 std::vector< std::vector< std::uint64_t > > cases;
 for( const std::size_t n : { 1 , 2 , 65 , 1000 , 100000 } ) {
  std::vector< std::uint64_t > x( n );
  for( auto & y : x )
   y = g() % ( 128 * n );
  std::sort( x.begin() , x.end() );
  cases.push_back( x );
  }
 {
  std::vector< std::uint64_t > x;  // clusters, as in bench/succinct.cpp
  std::uint64_t y = 0;
  for( int i = 0 ; i < 100000 ; ++i )
   x.push_back( y += g() % 64 == 0 ? 1 + g() % 16384 : 1 + g() % 4 );
  cases.push_back( x );
  }
 {
  std::vector< std::uint64_t > x( 100000 , 77777 );  // one bucket
  for( int i = 0 ; i < 3000 ; ++i )
   x.push_back( 100000 + g() % 50000000 );
  std::sort( x.begin() , x.end() );
  cases.push_back( x );
  }
 for( const auto & x : cases ) {
  const std::uint64_t u = x.back() + 1 + g() % 1000;
  const EliasFano e( x , u );
  const SelectEliasFano s( x , u );
  CHECK( ( s.decode() == x ) && ( s.codeBits() == e.codeBits() ) );
  if( x.size() >= 1000 )
   CHECK( s.sizeInBits() < e.sizeInBits() );
  for( std::size_t i = 0 ; i < x.size() ; i += 1 + x.size() / 3000 )
   CHECK( s.access( i ) == x[ i ] );
  for( int q = 0 ; q < 3000 ; ++q ) {
   const std::uint64_t y = q % 3 == 0 ? x[ g() % x.size() ] : g() % ( u + 5 );
   const std::size_t lb =
     std::size_t( std::lower_bound( x.begin() , x.end() , y ) - x.begin() );
   CHECK( ( s.nextGEQ( y ) == lb ) && ( e.nextGEQ( y ) == lb ) );
   CHECK( s.contains( y ) == std::binary_search( x.begin() , x.end() , y ) );
   }
  }
 }

// the fused successor and the seeking cursor of both kinds of Elias-Fano:
// cursorGEQ() and Cursor::advance_to() against lower_bound on sorted
// probes near each other (the scan of the words) and far apart (the
// select), on the cases of elias-fano-select; advance_to() to a value not
// above the item, and past the universe; the builder from a stream, the
// same code as the constructor
ADS_TEST( "elias-fano-seek" )
{
 std::mt19937_64 g( 31 );
 auto run = [ & ]< class E >( const std::vector< std::uint64_t > & x ,
			      std::uint64_t u ) {
  const E e( x , u );
  for( int q = 0 ; q < 2000 ; ++q ) {
   const std::uint64_t y = g() % ( u + 3 );
   const std::size_t lb =
     std::size_t( std::lower_bound( x.begin() , x.end() , y ) - x.begin() );
   const auto c = e.cursorGEQ( y );
   CHECK( c.index() == lb );
   CHECK( ( lb == x.size() ) ? ! c.valid() : ( c.value() == x[ lb ] ) );
   }
  for( const std::uint64_t step :
       { std::uint64_t( 1 ) , std::uint64_t( 7 ) , u / 500 + 1 ,
	 u / 7 + 1 } ) {
   auto c = e.cursor();
   std::uint64_t y = 0;
   while( true ) {
    y += g() % step;
    // the first item >= y from the current one, of repeated items too
    const auto from = x.begin() + std::ptrdiff_t( c.index() );
    c.advance_to( y );
    const std::size_t lb =
      std::size_t( std::lower_bound( from , x.end() , y ) - x.begin() );
    CHECK( c.index() == lb );
    if( ! c.valid() )
     break;
    CHECK( c.value() == x[ lb ] );
    c.advance_to( y );  // no move
    CHECK( c.index() == lb );
    if( g() % 4 == 0 ) {
     c.next();
     if( ! c.valid() )
      break;
     y = c.value();
     }
    }
   }
  auto c = e.cursor();
  c.advance_to( u );
  CHECK( ! c.valid() && ( c.index() == x.size() ) );
  typename E::Builder b( x.size() , u );
  for( const std::uint64_t y : x )
   b.push( y );
  CHECK( b.size() == x.size() );
  const E f = std::move( b ).finish();
  CHECK( ( f.decode() == x ) && ( f.lowWidth() == e.lowWidth() ) &&
	 ( f.sizeInBits() == e.sizeInBits() ) );
  };
 for( const std::size_t n : { 1 , 64 , 3000 , 50000 } ) {
  std::vector< std::uint64_t > x( n );
  for( auto & y : x )
   y = g() % ( 100 * n );
  std::sort( x.begin() , x.end() );
  run.template operator()< EliasFano >( x , 100 * n );
  run.template operator()< SelectEliasFano >( x , 100 * n );
  run.template operator()< LazyEliasFano >( x , 100 * n );
  }
 std::vector< std::uint64_t > d( 20000 , 5 );  // a long bucket, repeated
 for( int i = 0 ; i < 500 ; ++i )
  d.push_back( 1000 + g() % 1000000 );
 std::sort( d.begin() , d.end() );
 run.template operator()< EliasFano >( d , 2000000 );
 run.template operator()< SelectEliasFano >( d , 2000000 );
 EliasFano::Builder b( 2 , 10 );
 b.push( 3 );
 CHECK_THROWS( b.push( 10 ) , malformed_input );
 }

// the intersection of the cursors of Elias-Fano against that of the
// vectors, for 1 to 4 sequences of different densities, some disjoint,
// the shortest first and not
ADS_TEST( "elias-fano-intersect" )
{
 std::mt19937_64 g( 37 );
 for( int r = 0 ; r < 30 ; ++r ) {
  const std::size_t k = 1 + std::size_t( r % 4 );
  std::vector< std::vector< std::uint64_t > > x( k );
  std::vector< SelectEliasFano > e;
  for( std::size_t j = 0 ; j < k ; ++j ) {
   const std::uint64_t mod = 2 + g() % 8 , u = 100000;
   for( std::uint64_t y = g() % mod ; y < u ; y += 1 + g() % mod )
    x[ j ].push_back( y );
   e.emplace_back( x[ j ] , u );
   }
  std::vector< std::uint64_t > want = x[ 0 ];
  for( std::size_t j = 1 ; j < k ; ++j )
   want = intersectMerge( want , x[ j ] );
  std::vector< SelectEliasFano::Cursor > c;
  for( const auto & f : e )
   c.push_back( f.cursor() );
  std::vector< std::uint64_t > got;
  intersectCursors( std::span< SelectEliasFano::Cursor >( c ) ,
		    [ & ]( std::uint64_t y ) { got.push_back( y ); } );
  CHECK( got == want );
  }
 }

/*--------------------------------------------------------------------------*/
/*-------------------- End File engineered_succinct.cpp --------------------*/
/*--------------------------------------------------------------------------*/
