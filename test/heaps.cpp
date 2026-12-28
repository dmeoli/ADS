/*--------------------------------------------------------------------------*/
/*---------------------------- File heaps.cpp ------------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * Tests of the engineered priority queues beyond the d-ary heap: the radix
 * heap, the pairing heap and the heap with the working-set bound, each
 * against a reference of the standard library on random operations and on
 * the edge cases, and the capabilities of the open lists (the shift of all
 * the keys and the removal by a predicate) of the d-ary heaps, of the
 * bucket queue and of the pair of heaps, at the level 3 of the contracts.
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

#include "ADS/Capabilities.h"

#include "ADS/priority/BucketQueue.h"
#include "ADS/priority/DaryHeap.h"
#include "ADS/priority/DialQueue.h"
#include "ADS/priority/HeapPriorityQueue.h"
#include "ADS/priority/IndexedDaryHeap.h"
#include "ADS/priority/IndexedHeapPair.h"
#include "ADS/priority/LinkedHeapPriorityQueue.h"
#include "ADS/priority/MinMaxHeap.h"
#include "ADS/priority/PairingHeap.h"
#include "ADS/priority/RadixHeap.h"
#include "ADS/priority/SequenceHeap.h"
#include "ADS/priority/WorkingSetHeap.h"

#include <algorithm>
#include <bit>
#include <climits>
#include <iterator>
#include <cstdint>
#include <limits>
#include <functional>
#include <map>
#include <queue>
#include <memory>
#include <random>
#include <set>
#include <stdexcept>
#include <string>
#include <tuple>
#include <type_traits>
#include <utility>
#include <vector>

/*--------------------------------------------------------------------------*/
/*------------------------------- USING ------------------------------------*/
/*--------------------------------------------------------------------------*/

using namespace ADS;

namespace
{

/*--------------------------------------------------------------------------*/
/*-------------------------------- TESTS -----------------------------------*/
/*--------------------------------------------------------------------------*/

// the bucket queue on its cells: g on both sides of the heads kept in the
// layer (0 to 3) and in its vector (4 and beyond, up to 200), against a
// set by least f, largest g and last pushed, the visit of the standard
// interface in the same order, the cells freed and taken again, strings
// that move out of their cells, and a layer emptied and filled again with
// a smaller g
ADS_TEST( "bucket-queue-cells" )
{
 BucketQueue< std::string > Q;
 std::set< std::tuple< int , int , int , std::string > > R;
 std::mt19937 g( 11 );
 for( int t = 0 ; t < 6000 ; ++t )
  if( R.empty() || ( g() % 5 < 3 ) ) {
   const int f = int( g() % 30 );
   const int h = ( g() % 2 ) ? int( g() % 6 ) : int( g() % 200 );
   const std::string x = std::to_string( t ) + std::string( 20 , 'x' );
   Q.push( x , f , h );
   R.emplace( f , -h , -t , x );
   }
  else {
   CHECK( Q.top() == std::get< 3 >( *R.begin() ) );
   CHECK( Q.pop() == std::get< 3 >( *R.begin() ) );
   R.erase( R.begin() );
   }
 CHECK( Q.size() == R.size() );
 auto it = Q.begin();  // the order of the extractions
 for( const auto & e : R ) {
  CHECK( it != Q.end() && *it == std::get< 3 >( e ) );
  ++it;
  }
 CHECK( it == Q.end() );
 while( ! R.empty() ) {
  const auto e = Q.popEntry();
  CHECK( e.item == std::get< 3 >( *R.begin() ) );
  CHECK( e.f == std::get< 0 >( *R.begin() ) &&
	 e.g == -std::get< 1 >( *R.begin() ) );
  R.erase( R.begin() );
  }
 CHECK( Q.empty() && Q.begin() == Q.end() );
 Q.push( "a" , 2 , 150 );    // a layer with a large g,
 CHECK( Q.pop() == "a" );  // emptied, and filled again
 Q.push( "b" , 2 , 0 );
 Q.push( "c" , 2 , 4 );
 CHECK( Q.topG() == 4 && Q.pop() == "c" && Q.topG() == 0 );
 CHECK( Q.pop() == "b" && Q.empty() );
 }

// the cells of the bucket queue in more than one block of 2^16: three
// blocks and more pushed and popped against a set, interleaved, the cells
// freed and taken again across the blocks (more than 2 blocks left, more
// than 1 with ADS_TEST_SMALL), a copy and a move of a queue of several
// blocks that pop the same items, bytes() at least the cells, and clear()
// that frees them all
ADS_TEST( "bucket-queue-blocks" )
{
 using Q = BucketQueue< std::uint32_t >;
 const std::uint32_t n = test::scaled< std::uint32_t >( 3 * 65536 + 5 ,
							90000 );
 const std::uint32_t blocks = test::scaled< std::uint32_t >( 2 , 1 );
 Q q;
 std::set< std::tuple< int , int , std::uint32_t > > R;
 std::mt19937 g( 23 );
 for( std::uint32_t x = 0 ; x < n ; ++x ) {
  const int f = int( g() % 40 ) , h = int( g() % 300 );
  q.push( x , f , h );
  R.emplace( f , -h , ~x );
  if( g() % 4 == 0 ) {  // a cell freed, taken by a later push
   CHECK( q.pop() == ~std::get< 2 >( *R.begin() ) );
   R.erase( R.begin() );
   }
  }
 CHECK( q.size() == R.size() && R.size() > blocks * 65536 );
 CHECK( q.bytes() >= q.size() * Q::cellBytes() );
 Q c( q );
 Q m( std::move( c ) );
 for( const auto & e : R ) {
  const std::uint32_t x = ~std::get< 2 >( e );
  CHECK( q.pop() == x && m.pop() == x );
  }
 CHECK( q.empty() && m.empty() );
 q.push( 1 , 0 , 0 );
 q.clear();
 CHECK( q.empty() && q.bytes() == 0 );
 }

// the limits of the 32 bits of the bucket queue: a second key past
// 2^32 - 2 refused when a layer turns dense with it and when it comes into
// a dense layer, the items left as they were, with both policies of ties
template< class Q >
void bucketLimits( void )
{
 const std::int64_t big = std::int64_t( 1 ) << 32;
 {  // dense by the 65th run
  Q q;
  for( std::int64_t g = 256 ; g < 256 + 63 ; ++g )
   q.push( int( g ) , 0 , g );
  q.push( -1 , 0 , big );  // the 64th run
  bool thrown = false;
  try {
   q.push( -2 , 0 , 500 );
   }
  catch( const std::length_error & ) {
   thrown = true;
   }
  CHECK( thrown && ( q.size() == 64 ) );
  std::size_t n = 0;
  while( ! q.empty() ) {
   const auto e = q.popEntry();
   CHECK( e.item != -2 );
   ++n;
   }
  CHECK( n == 64 );
  }
 {  // into a dense layer
  Q q;
  for( std::int64_t g = 256 ; g < 256 + 65 ; ++g )
   q.push( int( g ) , 0 , g );
  bool thrown = false;
  try {
   q.push( -1 , 0 , big );
   }
  catch( const std::length_error & ) {
   thrown = true;
   }
  CHECK( thrown && ( q.size() == 65 ) );
  q.push( 7 , 0 , 400 );  // a dense key still taken
  CHECK( q.size() == 66 );
  std::size_t n = 0;
  while( ! q.empty() ) {
   CHECK( q.pop() != -1 );
   ++n;
   }
  CHECK( n == 66 );
  }
 }

ADS_TEST( "bucket-queue-limits" )
{
 bucketLimits< BucketQueue< int , std::int64_t > >();
 bucketLimits< BucketQueue< int , std::int64_t , LeastSecondKey > >();
 }

// the window of the bucket queue against a model of its order (least f,
// then g by the policy, then the last pushed): pushes and pops interleaved
// with first keys within the window, far beyond it (through the overflow,
// up to 2^40) and below it (the window moved down), on windows of 64 and
// 4096 first keys; the view in the order of the pops, the overflow counted
// apart, the memory of the layers bounded by the window
template< class Tie >
void bucketWindow( unsigned seed , std::size_t w , std::int64_t spread ,
		   int steps )
{
 using Q = BucketQueue< int , std::int64_t , Tie >;
 Q q( BucketWindow{ w } );
 CHECK( q.window() == std::max< std::size_t >( std::bit_ceil( w ) , 64 ) );
 std::map< std::pair< std::int64_t , std::int64_t > , std::vector< int > > R;
 std::size_t n = 0;
 auto rank = []( std::int64_t g ) { return( Tie::least ? g : -g ); };
 std::mt19937_64 r( seed );
 std::int64_t base = spread;
 auto check = [ & ]( void ) {  // the view against the model
  std::vector< int > v( q.begin() , q.end() ) , m;
  for( const auto & [ k , s ] : R )
   m.insert( m.end() , s.rbegin() , s.rend() );
  CHECK( v == m );
  };
 for( int t = 0 ; t < steps ; ++t ) {
  if( ( n == 0 ) || ( r() % 5 < 3 ) ) {
   std::int64_t f = base + std::int64_t( r() % std::uint64_t( spread ) );
   if( r() % 50 == 0 )  // far beyond the window
    f = base + std::int64_t( r() % ( std::uint64_t( 1 ) << 40 ) );
   else if( ( r() % 100 == 0 ) && ( base > 0 ) )  // below it
    f = std::int64_t( r() % std::uint64_t( base ) );
   const auto g = std::int64_t( r() % ( r() % 8 == 0 ? 400 : 6 ) );
   q.push( t , f , g );
   R[ { f , rank( g ) } ].push_back( t );
   ++n;
   }
  else {
   auto it = R.begin();
   const auto e = q.popEntry();
   CHECK( ( e.f == it->first.first ) && ( rank( e.g ) == it->first.second ) &&
	  ( e.item == it->second.back() ) );
   it->second.pop_back();
   if( it->second.empty() )
    R.erase( it );
   --n;
   base = std::max( base , e.f );
   }
  CHECK( q.size() == n );
  if( t % 997 == 0 )
   check();
  }
 check();
 CHECK( q.overflow() <= q.size() );
 while( ! R.empty() ) {
  auto it = R.begin();
  CHECK( q.topF() == it->first.first && q.pop() == it->second.back() );
  it->second.pop_back();
  if( it->second.empty() )
   R.erase( it );
  }
 CHECK( q.empty() && ( q.overflow() == 0 ) );
 }

ADS_TEST( "bucket-queue-window" )
{
 for( unsigned seed = 1 ; seed <= 4 ; ++seed ) {
  bucketWindow< LargestSecondKey >( seed , 64 , 300 , 20000 );
  bucketWindow< LeastSecondKey >( seed , 64 , 300 , 20000 );
  bucketWindow< LargestSecondKey >( seed , 4096 , 100000 , 20000 );
  bucketWindow< LeastSecondKey >( seed , 10 , 50 , 20000 );
  }
 BucketQueue< int , std::int64_t > q( BucketWindow{ 64 } );
 q.push( 1 , 1000 , 0 );                     // the window of the block 15
 q.push( 2 , std::int64_t( 1 ) << 40 , 0 );  // beyond it
 CHECK( q.overflow() == 1 );
 q.push( 3 , 5 , 0 );  // below: the window moves down to the block 0
 CHECK( q.overflow() == 2 && q.topF() == 5 && q.pop() == 3 );
 CHECK( q.pop() == 1 && q.overflow() == 1 );
 CHECK( q.topF() == ( std::int64_t( 1 ) << 40 ) && q.pop() == 2 );
 CHECK( q.empty() );
 // the layers of the window only, whatever the first keys
 BucketQueue< int , std::int64_t > a;
 for( int i = 0 ; i < 1000 ; ++i )
  a.push( i , std::int64_t( i ) * 1000003 , 0 );
 CHECK( a.bytes() < 128 * a.window() + 64 * 1000 + 4096 );
 for( int i = 0 ; i < 1000 ; ++i )
  CHECK( a.pop() == i );
 }

/// the Dial queue of window for c against a multiset, the keys pushed up
/// to C above the last one extracted
template< class K >
void dial( unsigned seed , std::size_t c , std::uint64_t C , int steps )
{
 DialQueue< int , K > Q( c );
 std::multiset< K > R;
 std::mt19937_64 g( seed );
 K last = std::is_signed_v< K > ? K( -1000000 ) : K( 0 );
 for( int t = 0 ; t < steps ; ++t )
  if( R.empty() || ( g() % 5 < 3 ) ) {
   const K k = K( last + K( g() % ( C + 1 ) ) );
   Q.push( t , k );
   R.insert( k );
   }
  else {
   CHECK( Q.topKey() == *R.begin() );
   last = Q.topKey();
   Q.pop();
   R.erase( R.begin() );
   }
 CHECK( Q.size() == R.size() );
 while( ! R.empty() ) {
  CHECK( Q.topKey() == *R.begin() );
  Q.pop();
  R.erase( R.begin() );
  }
 CHECK( Q.empty() );
 }

// the Dial queue against a multiset: keys within the window (never the
// overflow), up to 10 and 1000 times beyond it (through the overflow), on
// windows of 64 and 1024 buckets, signed and unsigned keys; the edge
// cases: an empty queue violates the contracts, a key below the last
// read (extracted, or read by top() and topKey(), not by peekKey()) as
// well, equal keys come out last pushed first, a key just
// at the edge of the window, any key after clear(), a window of one word
// of bits and the wrap around the circle
ADS_TEST( "dial-queue" )
{
 DialQueue< int > E( 10 );
 CHECK( E.window() == 64 );
 CHECK_THROWS( ( void )E.top() , contract_violation );
 CHECK_THROWS( E.pop() , contract_violation );
 E.push( 0 , 50u );  // the window from 50
 CHECK( E.pop() == 0 );
 E.push( 1 , 100u );
 E.push( 2 , 100u );
 E.push( 3 , 113u );  // the last bucket of the window
 E.push( 4 , 114u );  // the first beyond it
 CHECK( E.top() == 2 && E.pop() == 2 && E.pop() == 1 );
 CHECK_THROWS( E.push( 5 , 99u ) , contract_violation );
 CHECK( E.topKey() == 113u && E.pop() == 3 && E.pop() == 4 );
 CHECK( E.empty() );
 E.clear();
 E.push( 6 , 7u );  // any key after clear()
 E.push( 7 , 7u + 64u * 5u );
 CHECK( E.pop() == 6 && E.topKey() == 7u + 320u && E.pop() == 7 );
 // a key read by topKey() or top() counts as one extracted, one read by
 // peekKey() does not
 E.clear();
 E.push( 1 , 5u );
 CHECK( E.peekKey() == 5u );
 E.push( 2 , 3u );
 CHECK( E.topKey() == 3u );
 CHECK_THROWS( E.push( 3 , 2u ) , contract_violation );
 CHECK( E.pop() == 2 && E.top() == 1 );
 CHECK_THROWS( E.push( 4 , 4u ) , contract_violation );
 E.push( 5 , 5u );
 CHECK( E.size() == 2 );
 dial< std::uint32_t >( 1 , 63 , 63 , 5000 );   // in the window
 dial< std::uint32_t >( 2 , 63 , 640 , 5000 );  // overflow
 dial< std::uint32_t >( 3 , 1023 , 1000 , 5000 );
 dial< std::uint64_t >( 4 , 1023 , 1000000 , 5000 );
 dial< std::int32_t >( 5 , 100 , 1000 , 5000 );
 dial< std::uint32_t >( 6 , 255 , 255 , 30000 );  // past 1024 items
 dial< std::uint32_t >( 7 , 63 , 0 , 2000 );      // all equal
 }

/// the radix heap of digits of B bits against a multiset of ( key , id ),
/// on keys pushed at most C above the last one extracted
template< class K , unsigned B >
void radix( unsigned seed , std::uint64_t C , int steps )
{
 RadixHeap< int , K , B > H;
 std::multiset< K > R;
 std::mt19937_64 g( seed );
 K last = std::is_signed_v< K > ? std::numeric_limits< K >::min() / 2 : 0;
 for( int t = 0 ; t < steps ; ++t )
  if( R.empty() || ( g() % 5 < 3 ) ) {
   const K k = K( last + K( g() % ( C + 1 ) ) );
   H.push( t , k );
   R.insert( k );
   }
  else {
   CHECK( H.peekKey() == *R.begin() && H.topKey() == *R.begin() );
   last = H.topKey();
   H.pop();
   R.erase( R.begin() );
   }
 CHECK( H.size() == R.size() );
 while( ! R.empty() ) {
  CHECK( H.topKey() == *R.begin() );
  H.pop();
  R.erase( R.begin() );
  }
 CHECK( H.empty() );
 }

/// pushes, pops, reads by top() and topKey() and extractBelow() mixed at
/// random against a multiset, the items being the keys: the top is the
/// least key, also after an extractBelow() that leaves the bucket of the
/// last top refilled
template< class K , unsigned B >
void radixMixed( unsigned seed , std::uint64_t C , int steps )
{
 RadixHeap< K , K , B > H;
 std::multiset< K > R;
 std::mt19937_64 g( seed );
 const K start =
   std::is_signed_v< K > ? std::numeric_limits< K >::min() / 2 : 0;
 K floor = start;              // the largest key extracted or read
 auto above = [ & ]( void ) {  // a key not below floor, C at most above
  return( K( floor + K( g() % ( C + 1 ) ) ) );
  };
 auto room = [ & ]( void ) {  // the keys above floor
  using UK = std::make_unsigned_t< K >;
  return( std::uint64_t(
    UK( UK( std::numeric_limits< K >::max() ) - UK( floor ) ) ) );
  };
 for( int t = 0 ; t < steps ; ++t ) {
  const auto op = g() % 8;
  if( R.empty() || ( op < 4 ) ) {
   if( room() <= C ) {
    H.clear();  // near the largest key: once more from the start
    R.clear();
    floor = start;
    }
   const K k = above();
   H.push( k , k );
   R.insert( k );
   }
  else if( op == 4 ) {
   CHECK( H.topKey() == *R.begin() && H.top() == *R.begin() );
   floor = std::max( floor , *R.begin() );
   }
  else if( op == 5 ) {
   CHECK( H.pop() == *R.begin() );
   floor = std::max( floor , *R.begin() );
   R.erase( R.begin() );
   }
  else if( room() > C ) {
   const K limit = above();
   std::multiset< K > out;
   H.extractBelow( limit , [ & ]( K && x , K k ) {
    CHECK( x == k );
    out.insert( k );
    } );
   const auto end = R.lower_bound( limit );
   CHECK( out == std::multiset< K >( R.begin() , end ) );
   if( ! out.empty() )
    floor = std::max( floor , *out.rbegin() );
   R.erase( R.begin() , end );
   }
  CHECK( H.size() == R.size() );
  }
 while( ! R.empty() ) {
  CHECK( H.topKey() == *R.begin() && H.pop() == *R.begin() );
  R.erase( R.begin() );
  }
 CHECK( H.empty() );
 }

// the top after extractBelow(): the trace of a row-0 bucket of the last
// top refilled by the extraction (B = 4: 5 pushed and popped, 34, 36 and
// 37 pushed, the keys below 35 extracted), whose key 37 came out before
// 36 with topKey() 34, already extracted; then the mix of all the
// operations at random, with the keys of 8 bits in one row of 2^8 buckets
ADS_TEST( "radix-heap-extract-top" )
{
 RadixHeap< unsigned , unsigned , 4 > D;
 D.push( 5 , 5u );
 CHECK( D.pop() == 5 );
 for( const unsigned k : { 34u , 36u , 37u } )
  D.push( k , k );
 std::vector< unsigned > out;
 D.extractBelow( 35u ,
		 [ & ]( unsigned && x , unsigned ) { out.push_back( x ); } );
 CHECK( out == std::vector< unsigned >{ 34 } );
 CHECK( D.topKey() == 36u && D.top() == 36u );
 CHECK( D.pop() == 36u && D.pop() == 37u && D.empty() );
 radixMixed< std::uint32_t , 4 >( 1 , 40 , 20000 );
 radixMixed< std::uint32_t , 1 >( 2 , 1000 , 20000 );
 radixMixed< std::uint64_t , 8 >( 3 , 5000 , 20000 );
 radixMixed< std::int32_t , 3 >( 4 , 300 , 20000 );
 radixMixed< std::uint8_t , 8 >( 5 , 20 , 20000 );
 radixMixed< std::uint8_t , 3 >( 6 , 20 , 20000 );
 }

// the keys extracted by extractBelow() count for the precondition of
// push() as those of pop(): no key below the largest of them may come
// after it, its equal may, and any key after clear()
ADS_TEST( "radix-heap-floor" )
{
 RadixHeap< int , unsigned > Q;
 Q.push( 1 , 3u );
 Q.push( 2 , 5u );
 Q.push( 3 , 9u );
 std::vector< unsigned > out;
 Q.extractBelow( 8u , [ & ]( int , unsigned k ) { out.push_back( k ); } );
 CHECK( out.size() == 2 && Q.size() == 1 );
 CHECK_THROWS( Q.push( 4 , 4u ) , contract_violation );
 Q.push( 5 , 5u );
 CHECK( Q.topKey() == 5u && Q.pop() == 5 && Q.pop() == 3 );
 CHECK_THROWS( Q.push( 6 , 8u ) , contract_violation );
 Q.clear();
 Q.push( 7 , 0u );
 CHECK( Q.pop() == 7 );
 }

// the radix heap against a multiset, for digits of 1, 3, 4 and 8 bits, on
// keys of 8, 32 and 64 bits, signed and unsigned, in bands of width 0
// (all equal), 1, 1000 and the whole type; the edge cases: an empty heap
// violates the contracts, a key below the last extracted as well, equal
// keys come out last pushed first, the extremes of the types, clear()
// lets any key in again, items with a destructor, and extractBelow() of
// nothing, of whole buckets and of a part of a bucket
ADS_TEST( "radix-heap" )
{
 RadixHeap< int > E;
 CHECK_THROWS( ( void )E.top() , contract_violation );
 CHECK_THROWS( E.pop() , contract_violation );
 E.push( 1 , 10u );
 E.push( 2 , 10u );
 E.push( 3 , 10u );
 CHECK( E.top() == 3 && E.topKey() == 10u );
 CHECK( E.pop() == 3 && E.pop() == 2 );
 CHECK_THROWS( E.push( 4 , 9u ) , contract_violation );
 E.push( 4 , 10u );
 CHECK( E.pop() == 4 );
 E.push( 8 , 20u );                             // peekKey() keeps the base,
 CHECK( E.pop() == 1 && E.peekKey() == 20u );  // so 15 may come next
 E.push( 9 , 15u );
 CHECK( E.topKey() == 15u && E.pop() == 9 && E.pop() == 8 );
 E.clear();
 E.push( 5 , 0u );  // any key after clear()
 CHECK( E.topKey() == 0u && E.size() == 1 );

 RadixHeap< char , std::int64_t , 4 > X;  // the extremes
 X.push( 'c' , LLONG_MAX );
 X.push( 'a' , LLONG_MIN );
 X.push( 'b' , 0 );
 CHECK( X.pop() == 'a' && X.pop() == 'b' && X.topKey() == LLONG_MAX );
 CHECK( X.pop() == 'c' && X.empty() );
 RadixHeap< int , std::uint8_t , 3 > S;  // a type of 8 bits, rows of
 for( int k = 255 ; k >= 0 ; --k )       // 3 + 3 + 2 bits
  S.push( k , std::uint8_t( k ) );
 for( int k = 0 ; k < 256 ; ++k )
  CHECK( S.topKey() == k && S.pop() == k );

 RadixHeap< std::string , unsigned > N;  // items with a destructor
 for( int i = 0 ; i < 100 ; ++i )
  N.push( std::string( 40 , char( 'a' + i % 26 ) ) , unsigned( i % 7 ) );
 CHECK( N.pop().size() == 40 && N.size() == 99 );

 for( unsigned limit : { 0u , 1u , 37u , 500u , 4096u , 100000u } ) {
  RadixHeap< int , unsigned > Q;  // extractBelow() against a
  std::multiset< unsigned > R;   // multiset, after some pops
  std::mt19937 g( limit + 1 );
  for( int i = 0 ; i < 3000 ; ++i ) {
   const unsigned k = unsigned( g() % 5000 );
   Q.push( i , k );
   R.insert( k );
   }
  for( int i = 0 ; i < 10 ; ++i ) {
   CHECK( Q.topKey() == *R.begin() );
   Q.pop();
   R.erase( R.begin() );
   }
  std::multiset< unsigned > out;
  Q.extractBelow( *R.begin() + limit ,
		  [ & ]( int , unsigned k ) { out.insert( k ); } );
  std::multiset< unsigned > want( R.begin() ,
				  R.lower_bound( *R.begin() + limit ) );
  CHECK( out == want && Q.size() == R.size() - want.size() );
  R.erase( R.begin() , R.lower_bound( *R.begin() + limit ) );
  while( ! R.empty() ) {
   CHECK( Q.topKey() == *R.begin() );
   Q.pop();
   R.erase( R.begin() );
   }
  CHECK( Q.empty() );
  }
 radix< std::uint32_t , 1 >( 1 , 1000 , 4000 );
 radix< std::uint32_t , 4 >( 2 , 0 , 2000 );
 radix< std::uint32_t , 4 >( 3 , 1 , 4000 );
 radix< std::uint32_t , 4 >( 4 , 1000 , 4000 );
 radix< std::uint64_t , 8 >( 5 , 1000 , 4000 );
 radix< std::uint64_t , 3 >( 6 , std::uint64_t( 1 ) << 40 , 4000 );
 radix< std::int32_t , 4 >( 7 , 1000 , 4000 );
 radix< std::int64_t , 4 >( 8 , std::uint64_t( 1 ) << 40 , 4000 );
 radix< std::uint64_t , 4 >( 9 , 100 , 20000 );  // past 1024 items
 }

/// the heap H against a map of the priorities by
/// handle, on random inserts, deleteMin()s and decreases to a random
/// priority, to the minimum and to the same priority
template< class H >
void handled( unsigned seed , int steps , int range )
{
 H Q;
 std::map< typename H::Handle , int > R;  // handle -> priority
 std::set< std::pair< int , typename H::Handle > > O;
 std::mt19937 g( seed );
 for( int t = 0 ; t < steps ; ++t ) {
  const unsigned c = g() % 10;
  if( R.empty() || ( c < 4 ) ) {
   const int p = int( g() % unsigned( range ) );
   auto h = Q.insert( t , p );
   R[ h ] = p;
   O.insert( { p , h } );
   }
  else if( c < 7 ) {
   auto it = R.begin();
   std::advance( it , g() % R.size() );
   auto h = it->first;
   const int p = it->second;
   const int q = ( c == 4 ) ? O.begin()->first - 1 :  // a new minimum
		   ( c == 5 ) ? p
			      :  // the same
		   p - int( g() % unsigned( range ) );
   O.erase( { p , h } );
   Q.decrease( h , q );
   it->second = q;
   O.insert( { q , h } );
   }
  else {
   CHECK( Q.minPriority() == O.begin()->first );
   const int v = Q.min();
   auto h = std::find_if( R.begin() , R.end() , [ & ]( auto & e ) {
    return( e.first->value == v && e.second == O.begin()->first );
    } );
   CHECK( h != R.end() );
   CHECK( Q.deleteMin() == v );
   O.erase( { h->second , h->first } );
   R.erase( h );
   }
  CHECK( Q.size() == int( R.size() ) );
  }
 while( ! O.empty() ) {
  CHECK( Q.minPriority() == O.begin()->first );
  Q.deleteMin();
  O.erase( O.begin() );
  }
 CHECK( Q.empty() );
 }

// the pairing heap, two-pass and auxiliary two-pass, against a map of the
// handles, with decreases to a new minimum, to the same priority and to a
// random lower one; the edge cases: the empty heap violates the
// contracts, an increase as well, one item, all equal priorities, sorted
// and reverse sorted inserts, a decrease of the root and of a node of the
// list, a move, items with a destructor left in the heap
template< class H , class HS >
void handled_edges( void )
{
 H E;
 CHECK_THROWS( ( void )E.min() , contract_violation );
 CHECK_THROWS( E.deleteMin() , contract_violation );
 auto h = E.insert( 7 , 5 );
 CHECK_THROWS( E.decrease( h , 6 ) , contract_violation );
 E.decrease( h , 5 );  // the root, to the same
 E.decrease( h , 1 );
 CHECK( E.min() == 7 && E.minPriority() == 1 && E.size() == 1 );
 CHECK( E.deleteMin() == 7 && E.empty() );
 for( int dir = 0 ; dir < 3 ; ++dir ) {  // sorted, reversed, equal
  H Q;
  std::vector< typename H::Handle > hs;
  for( int i = 0 ; i < 300 ; ++i )
   hs.push_back( Q.insert( i , dir == 0 ? i : dir == 1 ? 300 - i : 4 ) );
  Q.decrease( hs[ 150 ] , -1 );  // a node of the list (Aux)
  CHECK( Q.min() == 150 && Q.deleteMin() == 150 );
  int last = INT_MIN;
  while( ! Q.empty() ) {
   CHECK( Q.minPriority() >= last );
   last = Q.minPriority();
   Q.deleteMin();
   }
  }
 HS S;                          // a move, and items with a
 for( int i = 0 ; i < 50 ; ++i )  // destructor left in it
  S.insert( std::string( 30 , char( 'a' + i % 26 ) ) , i % 9 );
 S.deleteMin();
 HS M( std::move( S ) );
 CHECK( S.empty() && M.size() == 49 && M.minPriority() == 0 );
 }

ADS_TEST( "pairing-heap" )
{
 handled_edges< PairingHeap< int , int > ,
		PairingHeap< std::string , int > >();
 handled_edges< PairingHeap< int , int , true > ,
		PairingHeap< std::string , int , true > >();
 using P2 = PairingHeap< int , int >;
 using PA = PairingHeap< int , int , true >;
 handled< P2 >( 1 , 3000 , 100 );
 handled< PA >( 2 , 3000 , 100 );
 handled< P2 >( 3 , 3000 , 3 );  // many ties
 handled< PA >( 4 , 3000 , 3 );
 handled< P2 >( 5 , 6000 , 1000000 );  // past 1024 nodes
 handled< PA >( 6 , 6000 , 1000000 );
 }

/// the heap with the working-set bound H, of n ids, against a set of the
/// pairs ( key , id ) on steps random pushes, pops, decreases (to a new
/// minimum, to the same key, to a random lower one), increases, updates,
/// erasures and pushOrDecrease()s, the keys in [ lo , lo + range ), so
/// that equal keys abound when range is small
template< class K >
void workingSet( unsigned seed , int n , int steps , K lo , K range )
{
 WorkingSetHeap< K > H( n );
 std::set< std::pair< K , int > > R;
 std::vector< K > key( std::size_t( n ) , K{} );
 std::mt19937_64 g( seed );
 auto draw = [ & ]() {
  return( K( lo + K( g() % std::uint64_t( range ) ) ) );
  };
 for( int t = 0 ; t < steps ; ++t ) {
  const int id = int( g() % unsigned( n ) );
  const unsigned c = unsigned( g() % 16 );
  const auto I = std::size_t( id );
  if( ! H.contains( id ) ) {
   if( c < 10 ) {
    const K k = draw();
    H.push( id , k );
    key[ I ] = k;
    R.emplace( k , id );
    }
   }
  else if( c < 4 ) {
   const K k = ( c == 0 )   ? R.begin()->first  // to the minimum
	       : ( c == 1 ) ? key[ I ]          // to the same
			    : std::min( key[ I ] , draw() );
   R.erase( { key[ I ] , id } );
   H.decrease( id , k );
   key[ I ] = k;
   R.emplace( k , id );
   }
  else if( c < 5 ) {
   const K k = std::max( key[ I ] , draw() );
   R.erase( { key[ I ] , id } );
   H.increase( id , k );
   key[ I ] = k;
   R.emplace( k , id );
   }
  else if( c < 6 ) {
   const K k = draw();
   R.erase( { key[ I ] , id } );
   H.update( id , k );
   key[ I ] = k;
   R.emplace( k , id );
   }
  else if( c < 7 ) {
   R.erase( { key[ I ] , id } );
   H.erase( id );
   }
  else if( c < 8 ) {
   const K k = draw();
   const bool down = k < key[ I ];
   CHECK( H.pushOrDecrease( id , k ) == down );
   if( down ) {
    R.erase( { key[ I ] , id } );
    key[ I ] = k;
    R.emplace( k , id );
    }
   }
  if( ! R.empty() && ( g() % 3 == 0 ) ) {
   CHECK( H.top().key == R.begin()->first );
   const auto e = H.pop();  // a least key, ties any id
   CHECK( e.key == R.begin()->first );
   CHECK( R.erase( { e.key , e.id } ) == 1 );
   }
  CHECK( H.size() == R.size() );
  CHECK( H.heaps() <= 5 );
  }
 while( ! R.empty() ) {
  const auto e = H.pop();
  CHECK( e.key == R.begin()->first );
  CHECK( R.erase( { e.key , e.id } ) == 1 );
  }
 CHECK( H.empty() );
 }

// the heap with the working-set bound against a set, on int, 64-bit and
// floating keys, with many ties and past 1024 items; the edge cases: no
// ids, the empty heap and the contracts, one item, the extremes of 32 and
// 64 bits, fills and drains of sizes around the powers of 2 and the bounds
// 2^(2^i) of the inner heaps, sorted, reversed and equal keys, a clear(),
// a reset() and a grow(), extract(), and the concepts of PriorityQueue.h
ADS_TEST( "working-set-heap" )
{
 static_assert( AddressablePriorityQueue< WorkingSetHeap< int > > );
 static_assert( FrontierQueue< WorkingSetHeap< int > > );
 static_assert( decrease_key_of< WorkingSetHeap< int > >() ==
		decrease_key_kind::native );
 workingSet< int >( 1 , 300 , 20000 , 0 , 1000 );
 workingSet< int >( 2 , 300 , 20000 , -5 , 4 );  // many ties
 workingSet< std::int64_t >( 3 , 3000 , 40000 , INT64_C( -1 ) << 40 ,
			     INT64_C( 1 ) << 41 );  // past 1024 items
 workingSet< double >( 4 , 100 , 5000 , -50.0 , 100.0 );
 WorkingSetHeap< int > Z( 0 );
 CHECK( Z.empty() && ( Z.ids() == 0 ) && ( Z.size() == 0 ) );
 CHECK_THROWS( ( void )Z.top() , contract_violation );
 CHECK_THROWS( Z.pop() , contract_violation );
 CHECK_THROWS( ( void )Z.contains( 0 ) , contract_violation );
 WorkingSetHeap< int > E( 4 );
 E.push( 2 , 5 );  // one item
 CHECK( ( E.min() == 2 ) && ( E.key( 2 ) == 5 ) && ( E.size() == 1 ) );
 CHECK_THROWS( E.push( 2 , 1 ) , contract_violation );
 CHECK_THROWS( E.decrease( 2 , 6 ) , contract_violation );
 CHECK_THROWS( E.increase( 2 , 4 ) , contract_violation );
 CHECK_THROWS( E.decrease( 1 , 1 ) , contract_violation );
 CHECK_THROWS( E.erase( 0 ) , contract_violation );
 E.decrease( 2 , 5 );  // the same key
 E.decrease( 2 , INT_MIN );
 CHECK( E.deleteMin() == 2 && E.empty() && ! E.contains( 2 ) );
 E.push( 0 , INT_MAX );  // the extremes of 32 bits
 E.push( 1 , INT_MIN );
 E.push( 3 , INT_MAX );
 CHECK( E.pop().key == INT_MIN );
 E.increase( 0 , INT_MAX );
 CHECK( ( E.pop().key == INT_MAX ) && ( E.pop().key == INT_MAX ) );
 WorkingSetHeap< std::uint64_t > U( 3 );  // and of 64 bits unsigned
 U.push( 0 , std::numeric_limits< std::uint64_t >::max() );
 U.push( 1 , 0 );
 U.push( 2 , std::uint64_t( 1 ) << 63 );
 CHECK( ( U.pop().id == 1 ) && ( U.pop().id == 2 ) && ( U.pop().id == 0 ) );
 for( int n : { 1 , 2 , 3 , 4 , 5 , 15 , 16 , 17 , 255 , 256 , 257 , 1023 ,
		1024 , 1025 ,
		65535 , 65536 , 65537 } )
  for( int dir = 0 ; dir < 3 ; ++dir ) {  // sorted, reversed, equal
   WorkingSetHeap< int > H( n );
   for( int i = 0 ; i < n ; ++i )
    H.push( i , dir == 0 ? i : dir == 1 ? n - i : 7 );
   CHECK( ( H.size() == std::size_t( n ) ) && ( H.heaps() <= 5 ) );
   int last = INT_MIN;
   bool sorted = true;
   for( int i = 0 ; i < n ; ++i ) {
    const auto e = H.pop();
    sorted = sorted && ( e.key >= last );
    last = e.key;
    }
   CHECK( sorted && H.empty() );
   }
 WorkingSetHeap< int > C( 40 );
 for( int i = 0 ; i < 40 ; ++i )
  C.push( i , ( i * 7 ) % 13 );
 C.decrease( 39 , -1 );
 std::vector< int > out;
 C.extract( 2 , out );  // the keys -1, 0, 1, 2
 CHECK( ( out.size() == 10 ) && ( out.front() == 39 ) );
 C.clear();
 CHECK( C.empty() && ! C.contains( 5 ) );
 C.push( 5 , 3 );
 C.grow( 100 );
 C.push( 99 , 1 );
 CHECK( ( C.ids() == 100 ) && ( C.min() == 99 ) && C.contains( 5 ) );
 C.reset( 10 );
 CHECK( C.empty() && ( C.ids() == 10 ) );
 }

/// the comparisons of the keys of a run, counted; == and <=> are there for
/// std::totally_ordered, which PairingHeap asks of its keys
struct CountedKey
{
 long long v = 0;
 static inline long long count = 0;
 friend bool operator<( const CountedKey & a , const CountedKey & b ) {
  ++count;
  return( a.v < b.v );
  }
 [[maybe_unused]] friend bool operator==( const CountedKey & a ,
					  const CountedKey & b ) {
  return( a.v == b.v );
  }
 [[maybe_unused]] friend auto operator<=>( const CountedKey & a ,
					   const CountedKey & b ) {
  ++count;
  return( a.v <=> b.v );
  }
 };

/// the comparisons per round of t items of large keys pushed first, then
/// r rounds of a push of a key below them all and of a pop, which returns
/// it: the working set of each item of the rounds is 1, and that of the
/// first ones at most t + r
template< class Make >
double roundsCost( int t , int r , Make && make )
{
 auto H = make( t + 1 );
 for( int i = 0 ; i < t ; ++i )
  H.insert( i , CountedKey{ 1000000 + ( i * 7919LL ) % t } );
 CountedKey::count = 0;
 for( int j = 0 ; j < r ; ++j ) {
  H.insert( t , CountedKey{ j } );
  CHECK( H.deleteMin() == t );
  }
 return( double( CountedKey::count ) / r );
 }

// the working-set bound on the comparisons: in rounds of a push and a pop of
// an item below the t items already in the heap, the comparisons per round
// of the heap with the working-set bound do not grow with t, those of the
// 4-ary heap grow with log t, and those of the two-pass pairing heap, which
// has the bound without decrease-key (Iacono), do not grow either; the
// heaps hold more than 1024 items, so that the invariants, which compare
// keys too, are not checked
ADS_TEST( "working-set-bound" )
{
 auto ws = []( int n ) { return( WorkingSetHeap< CountedKey >( n ) ); };
 auto dary = []( int n ) { return( IndexedDaryHeap< CountedKey , 4 >( n ) ); };
 const int t1 = 1 << 11 , t2 = 1 << 18 , r = 4000;
 const double w1 = roundsCost( t1 , r , ws ) , w2 = roundsCost( t2 , r , ws ) ,
	      d1 = roundsCost( t1 , r , dary ) ,
	      d2 = roundsCost( t2 , r , dary );
 CHECK( ( w2 <= w1 + 1 ) && ( w2 <= 10 ) );
 CHECK( d2 >= d1 + 8 );
 double p[ 2 ];
 for( int i = 0 ; i < 2 ; ++i ) {
  const int t = i ? t2 : t1;
  PairingHeap< int , CountedKey > P;
  for( int j = 0 ; j < t ; ++j )
   P.insert( j , CountedKey{ 1000000 + ( j * 7919LL ) % t } );
  CountedKey::count = 0;
  for( int j = 0 ; j < r ; ++j ) {
   P.insert( t , CountedKey{ j } );
   CHECK( P.deleteMin() == t );
   }
  p[ i ] = double( CountedKey::count ) / r;
  }
 CHECK( p[ 1 ] <= p[ 0 ] + 1 );
 }

/// the sequence heap against std::priority_queue on steps random pushes
/// and pops, the pushes a fraction push of 10, the keys in [ 0 , range )
void sequence( unsigned seed , int steps , unsigned push , int range )
{
 SequenceHeap< int > H;
 std::priority_queue< int , std::vector< int > , std::greater<> > R;
 std::mt19937 g( seed );
 for( int t = 0 ; t < steps ; ++t )
  if( R.empty() || ( g() % 10 < push ) ) {
   const int x = int( g() % unsigned( range ) );
   H.push( x );
   R.push( x );
   }
  else {
   CHECK( H.top() == R.top() && H.pop() == R.top() );
   R.pop();
   }
 CHECK( H.size() == R.size() );
 while( ! R.empty() ) {
  CHECK( H.pop() == R.top() );
  R.pop();
  }
 CHECK( H.empty() );
 }

/// a bulk of n pushes of keys in [ 0 , range ) to a fresh heap, a pop by
/// the scan, k more pushes into the bulk, and then random pushes and pops
/// (the bulk by the incremental quicksort, the rest by the sequences)
/// against std::priority_queue, down to empty and once more
template< class T , class Make >
void bulk( unsigned seed , std::size_t n , int k , Make && make )
{
 SequenceHeap< T > H;
 std::priority_queue< T , std::vector< T > , std::greater<> > R;
 std::mt19937 g( seed );
 for( int round = 0 ; round < 2 ; ++round ) {
  for( std::size_t i = 0 ; i < n ; ++i ) {
   const T x = make( g );
   H.push( x );
   R.push( x );
   }
  CHECK( H.pop() == R.top() );  // the scan of the bulk
  R.pop();
  for( int i = 0 ; i < k ; ++i ) {  // still in the bulk
   const T x = make( g );
   H.push( x );
   R.push( x );
   }
  CHECK( H.top() == R.top() );  // the bulk closed
  for( std::size_t t = 0 ; t < 2 * n ; ++t )
   if( g() % 2 ) {
    const T x = make( g );
    H.push( x );
    R.push( x );
    }
   else if( ! R.empty() ) {
    CHECK( H.pop() == R.top() );
    R.pop();
    }
  while( ! R.empty() ) {
   CHECK( H.pop() == R.top() );
   R.pop();
   }
  CHECK( H.empty() );
  }
 }

// the sequence heap against std::priority_queue: a bulk of pushes to an
// empty heap (one scan for a first look, then the incremental quicksort,
// on random keys, on 3 keys, on strings, within one buffer); with few
// items (all in the insertion heap), past one insertion heap (a sequence
// in the group 1, merged with the deletion buffer), past k sequences
// (the group 2), with the pops between, with many equal keys and with all
// equal; the edge
// cases: the empty heap violates the contracts, sorted and reversed
// pushes, pops that empty the deletion buffer while the groups have
// items, strings, a pushed item of the heap itself, clear(), and a max
// heap by std::greater
ADS_TEST( "sequence-heap" )
{
 SequenceHeap< int > E;
 CHECK_THROWS( ( void )E.top() , contract_violation );
 CHECK_THROWS( E.pop() , contract_violation );
 E.push( 3 );
 CHECK( E.top() == 3 && E.pop() == 3 && E.empty() );
 sequence( 1 , 500 , 6 , 1000 );
 sequence( 2 , 3000 , 7 , 1000 );
 sequence( 3 , 3000 , 7 , 2 );         // many equal
 sequence( 4 , 3000 , 7 , 1 );         // all equal
 sequence( 5 , 60000 , 9 , 1000000 );  // past the group 1
 sequence( 6 , 200000 , 6 , 100000 );  // pops all along
 const std::size_t big = SequenceHeap< int >::M * SequenceHeap< int >::K * 3;
 for( int dir = 0 ; dir < 2 ; ++dir ) {  // sorted, reversed
  SequenceHeap< int > S;
  for( std::size_t i = 0 ; i < big ; ++i )
   S.push( dir ? int( big - i ) : int( i ) );
  for( std::size_t i = 0 ; i < big ; ++i )
   CHECK( S.pop() == ( dir ? int( i + 1 ) : int( i ) ) );
  CHECK( S.empty() );
  }
 SequenceHeap< std::string > T;   // strings, and an item of
 for( int i = 0 ; i < 1000 ; ++i )  // the heap pushed again
  T.push( std::to_string( 100000 + i * 7919 % 1000 ) );
 for( int i = 0 ; i < 600 ; ++i )
  T.push( T.top() );
 std::string last;
 while( ! T.empty() ) {
  const std::string x = T.pop();
  CHECK( last <= x );
  last = x;
  }
 bulk< int >( 7 , 100000 , 10 , []( auto & g ) {  // a bulk of random
  return( int( g() % 1000000 ) );
  } );                                        // keys, of 3 keys,
 bulk< int >( 8 , 50000 , 0 , []( auto & g ) {  // and of strings
  return( int( g() % 3 ) );
  } );
 bulk< std::string >( 9 , 20000 , 5 , []( auto & g ) {
  return( std::to_string( g() % 100000 ) );
  } );
 bulk< int >( 10 , 3000 , 3 , []( auto & g ) {  // within one buffer
  return( int( g() % 100 ) );
  } );
 {                                               // the keys of OrderKey.h:
  SequenceHeap< std::pair< int , short > > A;     // a pair with negative
  SequenceHeap< double , std::greater<> > B;      // items, doubles largest
  std::priority_queue< std::pair< int , short > ,  // first
		       std::vector< std::pair< int , short > > ,
			 std::greater<> >
    RA;
  std::priority_queue< double > RB;
  std::mt19937 g( 12 );
  for( int t = 0 ; t < 30000 ; ++t )
   if( RA.empty() || ( g() % 3 ) ) {
    const std::pair< int , short > p( int( g() % 2001 ) - 1000 ,
				     short( int( g() % 201 ) - 100 ) );
    const double d = double( int( g() % 2001 ) - 1000 ) / 7;
    A.push( p );
    RA.push( p );
    B.push( d );
    RB.push( d );
    }
   else {
    CHECK( A.pop() == RA.top() && B.pop() == RB.top() );
    RA.pop();
    RB.pop();
    }
  }
 SequenceHeap< int , std::greater<> > X;  // the largest first
 for( int i = 0 ; i < 2000 ; ++i )
  X.push( i % 777 );
 CHECK( X.top() == 776 && X.size() == 2000 );
 X.clear();
 CHECK( X.empty() );
 X.push( 1 );
 CHECK( X.pop() == 1 );
 }

// the heap of the book with its items in a pool: the slot of deleteMin()
// taken by the next insert(), a move that keeps the handles valid, a
// move-assignment over a queue with items, strings left in the queue
// (destroyed with it), and the capacity 0
ADS_TEST( "heap-priority-queue-pool" )
{
 HeapPriorityQueue< std::string , int , 4 > Q( 100 );
 std::vector< HeapPriorityQueue< std::string , int , 4 >::Handle > hs;
 for( int i = 0 ; i < 50 ; ++i )
  hs.push_back( Q.insert( std::string( 30 , char( 'a' + i % 26 ) ) ,
			  100 - i ) );
 const std::string m = Q.min();
 auto * slot = hs[ 49 ];
 CHECK( Q.deleteMin() == m );
 auto h = Q.insert( "new" , 1000 );  // the slot freed last
 CHECK( h == slot && h->value == "new" );
 hs[ 49 ] = h;
 HeapPriorityQueue< std::string , int , 4 > M( std::move( Q ) );
 CHECK( Q.empty() && M.size() == 50 );
 M.decrease( hs[ 0 ] , -5 );  // a handle of the moved one
 CHECK( M.minPriority() == -5 && M.min() == hs[ 0 ]->value );
 HeapPriorityQueue< std::string , int , 4 > N( 10 );
 N.insert( "x" , 1 );
 N = std::move( M );
 CHECK( N.size() == 50 && N.minPriority() == -5 );
 HeapPriorityQueue< int > Z( 0 );
 CHECK( Z.empty() && Z.capacity() == 0 );
 CHECK_THROWS( Z.insert( 1 , 1 ) , contract_violation );
 }

/// the heap with pointers of L, its nodes in a pool, against a multiset:
/// random inserts and deleteMin()s, a move, a move-assignment over a heap
/// with items, strings left in the heap
template< bool L >
void linked( void )
{
 LinkedHeapPriorityQueue< std::string , int , L > Q;
 std::multiset< int > R;
 std::mt19937 g( L ? 7 : 8 );
 for( int t = 0 ; t < 3000 ; ++t )
  if( R.empty() || ( g() % 3 ) ) {
   const int p = int( g() % 500 );
   Q.insert( std::string( 20 , char( 'a' + p % 26 ) ) , p );
   R.insert( p );
   }
  else {
   CHECK( Q.minPriority() == *R.begin() );
   Q.deleteMin();
   R.erase( R.begin() );
   }
 LinkedHeapPriorityQueue< std::string , int , L > M( std::move( Q ) );
 CHECK( Q.empty() && M.size() == int( R.size() ) );
 LinkedHeapPriorityQueue< std::string , int , L > N;
 N.insert( "x" , -1 );
 N = std::move( M );
 CHECK( N.size() == int( R.size() ) && N.minPriority() == *R.begin() );
 Q.insert( "again" , 3 );  // the one moved from, reused
 CHECK( Q.min() == "again" && Q.deleteMin() == "again" && Q.empty() );
 }

// the heap with pointers, both ways of finding the last leaf, its nodes in
// a pool: against a multiset, with moves and items left in it
ADS_TEST( "linked-heap-pool" )
{
 linked< false >();
 linked< true >();
 }

/// the double-ended queue H against a multiset on random pushes and pops
/// of both ends, the keys in [ 0 , range )
template< class H >
void ends( unsigned seed , int steps , int range )
{
 H Q;
 std::multiset< int > R;
 std::mt19937 g( seed );
 for( int t = 0 ; t < steps ; ++t ) {
  const unsigned c = g() % 10;
  if( R.empty() || ( c < 5 ) ) {
   const int x = int( g() % unsigned( range ) );
   Q.push( x );
   R.insert( x );
   }
  else if( c < 7 ) {
   CHECK( Q.min() == *R.begin() && Q.popMin() == *R.begin() );
   R.erase( R.begin() );
   }
  else {
   CHECK( Q.max() == *R.rbegin() && Q.popMax() == *R.rbegin() );
   R.erase( std::prev( R.end() ) );
   }
  CHECK( Q.size() == R.size() );
  }
 while( ! R.empty() ) {  // from both ends in turn
  if( R.size() % 2 ) {
   CHECK( Q.popMax() == *R.rbegin() );
   R.erase( std::prev( R.end() ) );
   }
  else {
   CHECK( Q.popMin() == *R.begin() );
   R.erase( R.begin() );
   }
  }
 CHECK( Q.empty() );
 }

/// the edge cases of the double-ended queue H of strings S
template< template< class , class > class H >
void ends_edges( void )
{
 H< int , std::less< int > > E;
 CHECK_THROWS( ( void )E.min() , contract_violation );
 CHECK_THROWS( ( void )E.max() , contract_violation );
 CHECK_THROWS( E.popMin() , contract_violation );
 CHECK_THROWS( E.popMax() , contract_violation );
 E.push( 5 );  // one item: both ends
 CHECK( E.min() == 5 && E.max() == 5 && E.popMax() == 5 && E.empty() );
 E.push( 2 );
 E.push( 1 );  // two, three items
 CHECK( E.min() == 1 && E.max() == 2 );
 E.push( 3 );
 CHECK( E.popMin() == 1 && E.popMax() == 3 && E.popMin() == 2 );
 for( int i = 0 ; i < 100 ; ++i )
  E.push( 7 );  // all equal
 for( int i = 0 ; i < 100 ; ++i )
  CHECK( ( i % 2 ? E.popMin() : E.popMax() ) == 7 );
 for( int i = 0 ; i < 500 ; ++i )
  E.push( i );  // sorted, reversed
 for( int i = 500 ; i-- > 0 ; )
  E.push( i );
 CHECK( E.min() == 0 && E.max() == 499 && E.size() == 1000 );
 E.clear();
 CHECK( E.empty() );
 H< std::string , std::greater<> > S;  // strings, reversed order
 for( int i = 0 ; i < 200 ; ++i )
  S.push( std::to_string( i * 7919 % 1000 ) );
 std::string last = S.min();
 S.popMin();
 while( S.size() > 1 ) {
  CHECK( ! ( std::greater<>()( S.min() , last ) ) );
  last = S.popMin();
  CHECK( ! ( std::greater<>()( S.max() , S.min() ) ) );
  S.popMax();
  }
 }

// the min-max heap and the interval heap against a multiset, with pops of
// both ends and their edge cases: the empty queue violates the contracts,
// one, two and three items, all equal, sorted and reversed pushes, past
// 1024 items, strings in the order of std::greater, and runs of removals
// that sort the items followed by the pushes that make them a heap again
ADS_TEST( "double-ended-heaps" )
{
 ends_edges< MinMaxHeap >();
 ends_edges< IntervalHeap >();
 ends< MinMaxHeap< int > >( 1 , 5000 , 1000 );
 ends< IntervalHeap< int > >( 2 , 5000 , 1000 );
 ends< MinMaxHeap< int > >( 3 , 5000 , 3 );  // many equal
 ends< IntervalHeap< int > >( 4 , 5000 , 3 );
 for( int k = 0 ; k < 2 ; ++k ) {  // a run of removals sorts
  MinMaxHeap< int > A;           // the items, a push makes a
  IntervalHeap< int > B;         // heap again
  std::multiset< int > R;
  std::mt19937 g( 30 + k );
  for( int round = 0 ; round < 3 ; ++round ) {
   for( int i = 0 ; i < 3000 ; ++i ) {
    const int x = int( g() % 500 );
    A.push( x );
    B.push( x );
    R.insert( x );
    }
   for( int i = 0 ; i < 1500 ; ++i ) {
    const bool lo = ( i + k ) % 3 != 0;
    const int want = lo ? *R.begin() : *R.rbegin();
    CHECK( A.min() == *R.begin() && A.max() == *R.rbegin() );
    CHECK( B.min() == *R.begin() && B.max() == *R.rbegin() );
    CHECK( ( lo ? A.popMin() : A.popMax() ) == want );
    CHECK( ( lo ? B.popMin() : B.popMax() ) == want );
    R.erase( lo ? R.begin() : std::prev( R.end() ) );
    }
   CHECK( A.size() == R.size() && B.size() == R.size() );
   }
  while( ! R.empty() ) {
   CHECK( A.popMin() == *R.begin() && B.popMin() == *R.begin() );
   R.erase( R.begin() );
   }
  CHECK( A.empty() && B.empty() );
  }
 ends< MinMaxHeap< int > >( 5 , 20000 , 1000000 );  // past 1024 items
 ends< IntervalHeap< int > >( 6 , 20000 , 1000000 );
 }

/// the d-ary heap with the bottom-up pop against std::priority_queue on
/// random pushes and pops of keys in [ 0 , range )
template< unsigned D >
void bottomUp( unsigned seed , int steps , int range )
{
 DaryHeap< int , std::less< int > , D , true > H;
 std::priority_queue< int , std::vector< int > , std::greater<> > R;
 std::mt19937 g( seed );
 for( int t = 0 ; t < steps ; ++t )
  if( R.empty() || ( g() % 3 ) ) {
   const int x = int( g() % unsigned( range ) );
   H.push( x );
   R.push( x );
   }
  else {
   CHECK( H.top() == R.top() && H.pop() == R.top() );
   R.pop();
   }
 while( ! R.empty() ) {
  CHECK( H.pop() == R.top() );
  R.pop();
  }
 CHECK( H.empty() );
 }

// the d-ary heap with the bottom-up pop (the hole down to a leaf, the last
// item up from there), for D = 2, 3, 4 and 8, against std::priority_queue:
// random keys, many equal keys, past 1024 items, one item popped onto
// itself, all equal, and the empty heap violating the contracts
ADS_TEST( "dary-heap-bottom-up" )
{
 bottomUp< 2 >( 1 , 5000 , 1000 );
 bottomUp< 3 >( 2 , 5000 , 3 );
 bottomUp< 4 >( 3 , 20000 , 1000000 );
 bottomUp< 8 >( 4 , 5000 , 100 );
 DaryHeap< int , std::less< int > , 4 , true > E;
 CHECK_THROWS( E.pop() , contract_violation );
 E.push( 1 );
 CHECK( E.pop() == 1 && E.empty() );
 for( int i = 0 ; i < 100 ; ++i )
  E.push( 5 );
 for( int i = 0 ; i < 100 ; ++i )
  CHECK( E.pop() == 5 );
 }

// the audits of the order at the level 3 of the contracts, which on more
// than 1024 items look at the ends of the heap only: 2^17 items pushed and
// popped in DaryHeap, IndexedDaryHeap, MinMaxHeap and IntervalHeap (the
// latter two from both ends, through their runs of removals on sorted
// items too), which a check of all of them at each operation would make
// quadratic
ADS_TEST( "large-heap-audits" )
{
 const int n = 1 << 17;
 std::mt19937 g( 77 );
 std::vector< int > x( n );
 for( auto & v : x )
  v = int( g() % 1000000 );
 DaryHeap< int , std::less< int > , 4 > A;
 IndexedDaryHeap< int , 4 > B( n );
 MinMaxHeap< int > C;
 IntervalHeap< int > E;
 for( int i = 0 ; i < n ; ++i ) {
  A.push( x[ i ] );
  B.push( i , x[ i ] );
  C.push( x[ i ] );
  E.push( x[ i ] );
  }
 std::vector< int > s = x;
 std::sort( s.begin() , s.end() );
 bool ok = true;
 for( int i = 0 ; i < n ; ++i ) {
  ok = ok && ( A.pop() == s[ i ] ) && ( B.pop().key == s[ i ] );
  }
 for( int i = 0 , lo = 0 , hi = n - 1 ; i < n ; ++i )
  if( i % 3 != 0 ) {
   ok = ok && ( C.popMin() == s[ lo ] ) && ( E.popMin() == s[ lo ] );
   ++lo;
   }
  else {
   ok = ok && ( C.popMax() == s[ hi ] ) && ( E.popMax() == s[ hi ] );
   --hi;
   }
 CHECK( ok && A.empty() && B.empty() && C.empty() && E.empty() );
 }

}  // end( namespace )

/*--------------------------------------------------------------------------*/

int main( int argc , char ** argv )
{
 return( ADS::test::main( argc , argv ) );
 }

// prefetch() of the bucket queue changes no order, its visitor sees the
// first items of the list of top(), and cellBytes() and bytes(): cells of
// 8 bytes for an index of 32 bits, bytes() 0 on an empty queue, growing
// with the items and back to 0 after clear(); bytes() of DaryHeap
ADS_TEST( "bucket-queue-prefetch" )
{
 static_assert( BucketQueue< std::uint32_t >::cellBytes() == 8 );
 static_assert( BucketQueue< int * >::cellBytes() == 2 * sizeof( int * ) );
 BucketQueue< std::uint32_t > q;
 CHECK( q.bytes() == 0 );
 q.prefetch( 3 );  // empty: nothing
 for( std::uint32_t x = 0 ; x < 10 ; ++x )
  q.push( x , 2 , 5 );
 q.push( 100 , 1 , 0 );
 std::vector< std::uint32_t > seen;
 const auto see = [ & ]( std::uint32_t x ) { seen.push_back( x ); };
 q.prefetch( 4 , see );
 CHECK( seen == std::vector< std::uint32_t >{ 100 } );  // a list of one
 CHECK( q.pop() == 100 );
 seen.clear();
 q.prefetch( 4 , see );
 CHECK( seen == ( std::vector< std::uint32_t >{ 9 , 8 , 7 , 6 } ) );
 seen.clear();
 q.prefetch( 20 , see );
 CHECK( seen.size() == 10 );
 q.prefetch( 2 );
 CHECK( q.bytes() >= q.size() * BucketQueue< std::uint32_t >::cellBytes() );
 for( std::uint32_t x = 10 ; x-- > 0 ; )
  CHECK( q.pop() == x );
 int a[ 3 ] = { 0 , 0 , 0 };
 BucketQueue< int * > r;
 for( int & x : a )
  r.push( &x , 0 , 0 );
 r.prefetch( 3 );
 CHECK( r.pop() == &a[ 2 ] );
 q.push( 1 , 300 , 400 );
 CHECK( q.bytes() > 0 );
 q.clear();
 CHECK( q.bytes() == 0 );
 DaryHeap< int > h;
 CHECK( h.bytes() == 0 );
 h.reserve( 100 );
 CHECK( h.bytes() >= 100 * sizeof( int ) );
 }

/*--------------------------------------------------------------------------*/
/*---------------------- THE OPEN-LIST CAPABILITIES ------------------------*/
/*--------------------------------------------------------------------------*/

namespace
{

/// a recorder of the events of an IndexedDaryHeap of long long keys that
/// shift
struct ShiftLog
{
 std::vector< int > erased;
 long long shifted = 0;
 int rebuilt = 0;
 void on( const mod::Erased< int , long long > & e ) noexcept {
  erased.push_back( e.h );
  }
 void on( const mod::Shifted< mod::Key , long long > & e ) {
  shifted += e.delta;
  }
 void on( const mod::Rebuilt & ) noexcept { ++rebuilt; }
 };

/// the same, that also wants the moves of the items
struct ShiftMoves : ShiftLog
{
 using ShiftLog::on;
 void on( const mod::Relocated< std::size_t > & ) { }
 };

}  // end( namespace )

// the capabilities of the open lists: shift_all( delta ) by an offset read
// with every key, against a heap rebuilt with the keys shifted, on DaryHeap,
// IndexedDaryHeap (with its events: Shifted, the keys of the events as they
// are read), BucketQueue (its first key) and IndexedHeapPair (keys, bounds
// or both); drop_if( pred ) in O( n ) against a filter of the content, with
// the Erased of each id removed and the Rebuilt for an observer of the
// moves; the concepts, and no member for the offset with NoShift
ADS_TEST( "open-list-shift-drop" )
{
 using LL = long long;
 static_assert( std::is_empty_v< detail::KeyOffset< NoShift , LL > > );
 static_assert(
   sizeof( DaryHeap< LL , std::less< LL > , 4 , false ,
		     std::allocator< LL > > ) ==
   sizeof( detail::AllocVector< std::allocator< LL > , LL > ) +
     sizeof( void * ) );
 using SD = DaryHeap< LL , std::less< LL > , 4 , false , std::allocator< LL > ,
		      ShiftKeys<> >;
 using SI =
   IndexedDaryHeap< LL , 4 , NoObservers , std::allocator< LL > ,
		    ShiftKeys<> >;
 using SB = BucketQueue< int , int , LeastSecondKey , NoObservers ,
			 ShiftKeys<> >;
 using SP = IndexedHeapPair< LL , LL , 4 , ShiftKeys<> >;
 static_assert( shiftable_keys< SD > && shiftable_keys< SI > &&
		shiftable_keys< SB > && shiftable_keys< SP > );
 static_assert( ! shiftable_keys< DaryHeap< LL > > &&
		! shiftable_keys< IndexedDaryHeap< LL > > &&
		! shiftable_keys< BucketQueue< int > > &&
		! shiftable_keys< IndexedHeapPair< LL > > );
 static_assert( filterable< DaryHeap< LL > > && filterable< SD > &&
		filterable< IndexedDaryHeap< LL > > && filterable< SI > &&
		filterable< IndexedHeapPair< LL > > &&
		! filterable< BucketQueue< int > > );
 std::mt19937_64 g( 43 );
 for( std::size_t n : { 0 , 1 , 2 , 5 , 64 , 1000 } ) {
  // DaryHeap: pushes and shifts interleaved, then the pops against a plain
  // heap built on the keys shifted
  SD h;
  std::vector< LL > keys;  // the keys as they are now
  for( std::size_t i = 0 ; i < n ; ++i ) {
   if( g() % 4 == 0 ) {
    const LL d = LL( g() % 21 ) - 10;
    h.shift_all( d );
    for( LL & k : keys )
     k += d;
    }
   const LL k = LL( g() % 100 ) - 50;
   h.push( k );
   keys.push_back( k );
   }
  CHECK( h.size() == keys.size() );
  if( ! keys.empty() )
   CHECK( h.top() == *std::min_element( keys.begin() , keys.end() ) );
  if( keys.size() >= 2 ) {
   std::vector< LL > s = keys;
   std::sort( s.begin() , s.end() );
   CHECK( h.secondTop() && ( *h.secondTop() == s[ 1 ] ) );
   CHECK( h.smallest( 2 ) == std::vector< LL >( s.begin() , s.begin() + 2 ) );
   }
  // drop_if against a filter of the content
  const LL cut = LL( g() % 40 ) - 20;
  const std::size_t r = h.drop_if( [ & ]( LL x ) { return( x > cut ); } );
  std::vector< LL > kept;
  for( LL k : keys )
   if( k <= cut )
    kept.push_back( k );
  CHECK( r == keys.size() - kept.size() );
  DaryHeap< LL , std::less< LL > , 4 , false , std::allocator< LL > > ref;
  ref.assign( kept.begin() , kept.end() );
  while( ! ref.empty() )
   CHECK( h.pop() == ref.pop() );
  CHECK( h.empty() );
  // drop_if of a heap with no shift
  DaryHeap< LL > p;
  for( LL k : keys )
   p.push( k );
  CHECK( p.drop_if( [ & ]( LL x ) { return( x > cut ); } ) == r );
  std::sort( kept.begin() , kept.end() );
  for( LL k : kept )
   CHECK( p.pop() == k );
  CHECK( p.empty() );

  // IndexedDaryHeap: pushes, updates and shifts, the keys of the ids and
  // the pops against a map of the keys shifted
  const int m = int( n ) + 1;
  SI x( m );
  IndexedDaryHeap< LL , 4 , Dynamic<> , std::allocator< LL > , ShiftKeys<> > y(
    m );
  ShiftLog lg;
  y.attach( lg );
  std::map< int , LL > K;
  for( int i = 0 ; i < int( n ) ; ++i ) {
   const LL k = LL( g() % 100 );
   x.push( i , k );
   y.push( i , k );
   K[ i ] = k;
   if( g() % 3 == 0 ) {
    const LL d = LL( g() % 11 ) - 5;
    x.shift_all( d );
    y.shift_all( d );
    for( auto & [ id , kk ] : K )
     kk += d;
    }
   if( ( i > 0 ) && ( g() % 3 == 0 ) ) {
    const int j = int( g() % std::uint64_t( i ) );
    const LL k2 = LL( g() % 100 );
    x.update( j , k2 );
    y.update( j , k2 );
    K[ j ] = k2;
    }
   }
  for( const auto & [ id , kk ] : K )
   CHECK( ( x.key( id ) == kk ) && ( y.key( id ) == kk ) );
  CHECK( ( lg.shifted == x.offset() ) && ( y.offset() == x.offset() ) );
  const LL cut2 = 50;
  const std::size_t r2 =
    x.drop_if( [ & ]( const SI::Entry & e ) { return( e.key > cut2 ); } );
  y.drop_if( [ & ]( const auto & e ) { return( e.key > cut2 ); } );
  std::size_t gone = 0;
  for( const auto & [ id , kk ] : K )
   if( kk > cut2 ) {
    ++gone;
    CHECK( ! x.contains( id ) && ! y.contains( id ) );
    CHECK( std::find( lg.erased.begin() , lg.erased.end() , id ) !=
	   lg.erased.end() );
    }
  CHECK( ( r2 == gone ) && ( lg.erased.size() == gone ) &&
	 ( lg.rebuilt == 0 ) );
  std::vector< std::pair< LL , int > > rest;
  for( const auto & [ id , kk ] : K )
   if( kk <= cut2 )
    rest.emplace_back( kk , id );
  std::sort( rest.begin() , rest.end() );
  for( const auto & pr : rest ) {
   const auto e = x.pop();
   CHECK( e.key == pr.first );
   CHECK( y.pop().key == pr.first );
   }
  CHECK( x.empty() && y.empty() );
  }
 // an observer of the moves gets Rebuilt after the erasures of drop_if
 {
  IndexedDaryHeap< LL , 4 , Dynamic<> , std::allocator< LL > , ShiftKeys<> > z(
    8 );
  ShiftMoves mv;
  z.attach( mv );
  for( int i = 0 ; i < 8 ; ++i )
   z.push( i , LL( 8 - i ) );
  CHECK( z.drop_if( []( const auto & e ) { return( e.key % 2 == 0 ); } ) ==
	 4 );
  CHECK( ( mv.erased.size() == 4 ) && ( mv.rebuilt == 1 ) );
  CHECK( z.drop_if( []( const auto & ) { return( false ); } ) == 0 );
  CHECK( mv.rebuilt == 1 );
  }
 // BucketQueue: the first keys shifted, the pops in the order of the
 // shifted keys, and the keys pushed after a shift
 {
  SB b;
  std::multiset< std::pair< int , int > > ref;
  int off = 0;
  for( int i = 0 ; i < 200 ; ++i ) {
   if( g() % 5 == 0 ) {
    const int d = int( g() % 7 );
    b.shift_all( d );
    off += d;
    std::multiset< std::pair< int , int > > moved;
    for( const auto & pr : ref )
     moved.emplace( pr.first + d , pr.second );
    ref.swap( moved );
    }
   const int f = off + int( g() % 30 ) , gg = int( g() % 5 );
   b.push( i , f , gg );
   ref.emplace( f , gg );
   }
  CHECK( b.offset() == off );
  while( ! ref.empty() ) {
   const auto e = b.popEntry();
   CHECK( ( e.f == ref.begin()->first ) && ( e.g == ref.begin()->second ) );
   ref.erase( ref.begin() );
   }
  b.clear();
  CHECK( b.offset() == 0 );
  }
 // IndexedHeapPair: the keys, the bounds and both shifted, and drop_if on
 // the two heaps
 {
  SP q( 16 );
  for( int i = 0 ; i < 16 ; ++i )
   q.push( i , LL( 16 - i ) , LL( i ) );
  q.shiftKeys( 100 );
  CHECK( ( q.topKey() == 101 ) && ( q.minBound() == 0 ) );
  q.shiftBounds( -3 );
  CHECK( ( q.minBound() == -3 ) && ( q.bound( 5 ) == 2 ) );
  q.shift_all( 1 );
  CHECK( ( q.key( 15 ) == 102 ) && ( q.bound( 0 ) == -2 ) );
  CHECK( q.drop_if( []( int id , LL , LL b ) {
   return( ( id % 3 == 0 ) && ( b >= -2 ) );
   } ) == 6 );
  CHECK( q.size() == 10 );
  for( int i = 0 ; i < 16 ; ++i )
   CHECK( q.contains( i ) == ( i % 3 != 0 ) );
  CHECK( ( q.top() == 14 ) && ( q.minBoundId() == 1 ) );
  }
 }

/*--------------------------------------------------------------------------*/
/*-------------------------- End File heaps.cpp ----------------------------*/
/*--------------------------------------------------------------------------*/
