/*--------------------------------------------------------------------------*/
/*-------------------------- File engineered.cpp ---------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * Tests of the engineered structures, beyond the book: the bucket queue and
 * the d-ary heap of plain items, the hash table with control bytes, the
 * hash table of pointers, the arena, the pool, the allocator on huge
 * pages, the hashing with random tables, the queues between threads, the
 * concurrent cuckoo table and the concurrent B+-tree. Each one is checked
 * against a reference of the standard library on random operations, at
 * the level 3 of the contracts, and the structures between threads on
 * real threads. The tables are those of ADS also where `ADS_WITH_BOOST`
 * delegates them to Boost, since these tests look at their places one by
 * one [see `engineered_boost.cpp` for the delegations].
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

// the code of ADS, not that of Boost
#define ADS_FLATHASH_BOOST 0
#define ADS_POINTERTABLE_BOOST 0

#include "ADSTest.h"

#include "ADS/concurrent/ConcurrentBTreeMap.h"
#include "ADS/concurrent/ConcurrentCuckooTable.h"
#include "ADS/concurrent/ConcurrentFlatTable.h"
#include "ADS/concurrent/MPSCInbox.h"
#include "ADS/concurrent/SPSCQueue.h"
#include "ADS/concurrent/SingleWriterFlatTable.h"
#include "ADS/ADT.h"
#include "ADS/dictionary/ChainedHashTable.h"
#include "ADS/dictionary/FlatHashTable.h"
#include "ADS/dictionary/KnuthHashing.h"
#include "ADS/dictionary/OpenHashTable.h"
#include "ADS/dictionary/PointerTable.h"
#include "ADS/dictionary/RandomHashing.h"
#include "ADS/memory/Arena.h"
#include "ADS/memory/HugePageAllocator.h"
#include "ADS/memory/ObjectPool.h"
#include "ADS/priority/BucketQueue.h"
#include "ADS/priority/DaryHeap.h"

#include <algorithm>
#include <atomic>
#include <bit>
#include <climits>
#include <cstdint>
#include <deque>
#include <functional>
#include <limits>
#include <map>
#include <optional>
#include <queue>
#include <random>
#include <set>
#include <span>
#include <stdexcept>
#include <string>
#include <thread>
#include <tuple>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <variant>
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

// the bucket queue against a set ordered by least f, largest g and last
// pushed; negative keys and an empty queue violate the contracts; ties on
// both keys come out last pushed first, a layer emptied and freed takes a
// lower g, a key below the lazy least f is found, the keys 0 and an
// unsigned type of keys work
ADS_TEST( "bucket-queue" )
{
 BucketQueue< int > Q;
 CHECK_THROWS( ( void )Q.top() , contract_violation );
 CHECK_THROWS( Q.pop() , contract_violation );
 CHECK_THROWS( Q.popEntry() , contract_violation );
 CHECK_THROWS( ( void )Q.topEntry() , contract_violation );
 CHECK_THROWS( Q.push( 0 , -1 , 0 ) , contract_violation );
 std::mt19937 g( 1 );
 std::set< std::tuple< int , int , int , int > > R;  // f , -g , -t , x
 for( int t = 0 ; t < 5000 ; ++t )
  if( R.empty() || ( g() % 3 ) ) {
   const int f = int( g() % 40 ) , h = int( g() % 15 );
   Q.push( t , f , h );
   R.emplace( f , -h , -t , t );
   }
  else {
   const auto [ f , mg , mt , x ] = *R.begin();
   if( t % 2 ) {  // by top() and topEntry(), and by popEntry()
    CHECK( Q.topF() == f && Q.topG() == -mg && Q.top() == x );
    const auto e = Q.topEntry();
    CHECK( &e.item == &Q.top() && e.item == x && e.f == f && e.g == -mg );
    CHECK( Q.pop() == x );
    }
   else {
    const auto e = Q.popEntry();
    CHECK( e.item == x && e.f == f && e.g == -mg );
    }
   R.erase( R.begin() );
   }
 CHECK( Q.size() == R.size() );
 Q.clear();
 CHECK( Q.empty() );
 Q.push( 7 , 3 , 1 );
 CHECK( Q.pop() == 7 && Q.empty() );
 CHECK_THROWS( Q.push( 0 , 0 , -1 ) , contract_violation );
 CHECK_THROWS( ( void )Q.topF() , contract_violation );
 CHECK_THROWS( ( void )Q.topG() , contract_violation );
 BucketQueue< int > Z;  // all ties: LIFO
 for( int x = 0 ; x < 5 ; ++x )
  Z.push( x , 0 , 0 );
 for( int x = 5 ; x-- > 0 ; )
  CHECK( Z.pop() == x );
 CHECK( Z.empty() && Z.begin() == Z.end() );
 CHECK_THROWS( Z.pop() , contract_violation );  // emptied after use
 Z.push( 1 , 3 , 4 );
 CHECK( Z.pop() == 1 );  // the layer 3 is freed
 Z.push( 2 , 3 , 1 );      // and taken again, lower g
 CHECK( Z.topF() == 3 && Z.topG() == 1 && Z.pop() == 2 );
 Z.push( 3 , 9 , 0 );
 CHECK( Z.topF() == 9 );  // the least f moved to 9
 Z.push( 4 , 2 , 0 );       // and back below it
 CHECK( Z.topF() == 2 && Z.pop() == 4 && Z.topF() == 9 && Z.pop() == 3 );
 BucketQueue< int , unsigned > U;  // unsigned keys
 U.push( 1 , 5u , 0u );
 U.push( 2 , 0u , 0u );
 U.push( 3 , 0u , 7u );
 CHECK( U.pop() == 3 && U.pop() == 2 && U.pop() == 1 && U.empty() );
 }

/// a bucket queue of the items 0 , 1 , ... in the order of their pushes,
/// with the set of ( f , -g , -t , t ) that orders them as it must, or of
/// ( f , g , -t , t ) if the least g comes first
template< class Tie >
struct BucketRef
{
 BucketQueue< int , int , Tie > q;
 std::set< std::tuple< int , int , int , int > > s;
 int t = 0;

 /// g as the set orders it, and back
 static int sg( int g ) { return( Tie::least ? g : -g ); }

 void push( int f , int g ) {
  q.push( t , f , g );
  s.emplace( f , sg( g ) , -t , t );
  ++t;
  }
 /// one pop, by popEntry() or by top(), topF(), topG() and pop()
 void pop( bool entry = true ) {
  const auto [ f , mg , mt , x ] = *s.begin();
  if( entry ) {
   const auto e = q.popEntry();
   CHECK( e.item == x && e.f == f && e.g == sg( mg ) );
   }
  else {
   CHECK( q.topF() == f && q.topG() == sg( mg ) && q.top() == x );
   CHECK( q.pop() == x );
   }
  s.erase( s.begin() );
  CHECK( q.size() == s.size() );
  }
 /// the view of the standard interface in the order of the set
 void view( void ) const {
  auto it = q.begin();
  for( const auto & e : s ) {
   CHECK( it != q.end() && *it == std::get< 3 >( e ) );
   ++it;
   }
  CHECK( it == q.end() );
  }
 void drain( void ) {
  view();
  while( ! s.empty() )
   pop( s.size() % 2 );
  CHECK( q.empty() && q.begin() == q.end() );
  }
 };

/// the reference of the default order, the largest g first
using BucketReference = BucketRef< LargestSecondKey >;

/// random operations on the bucket queue of the policy Tie against its
/// reference, from the seed: g small, around D and spread above D, so that
/// the layers keep runs, turn dense and are emptied, with the view of the
/// standard interface now and then
template< class Tie >
void bucketRandom( unsigned seed , int steps )
{
 constexpr int D = int( BucketQueue< int >::D );
 constexpr int R = int( BucketQueue< int >::R );
 BucketRef< Tie > B;
 std::mt19937 g( seed );
 const int spread = seed % 2 ? 3000 : 2 * R;
 for( int step = 0 ; step < steps ; ++step ) {
  const unsigned c = g() % 10;
  if( B.s.empty() || ( c < 6 ) ) {
   const unsigned w = g() % 4;
   const int x = w == 0   ? int( g() % 8 )
		 : w == 1 ? int( D - 3 + g() % 7 )
			  : int( D + g() % unsigned( spread ) );
   B.push( int( g() % 10 ) , x );
   }
  else
   B.pop( c % 2 );
  if( step % 1000 == 0 )
   B.view();
  if( step % 7000 == 6999 )
   B.drain();
  }
 B.drain();
 }

// the lists of large g of the bucket queue, kept as up to R sparse runs
// in a layer and then dense: g just below, at and above D, ties of f and g
// last pushed first in the runs, in the dense lists and across the
// conversion, the conversion of a layer with items in its runs and in its
// dense lists (by a new g and by the g of a run), the least f back below a
// layer freed, a layer emptied and filled again many times, crossing the
// conversion now and then, g as large as int and as long long in a run,
// and random operations against a set by least f, largest g and last
// pushed, with the view of the standard interface; each step is checked
// at the level 3 of the contracts, whose invariant covers the runs
ADS_TEST( "bucket-queue-sparse" )
{
 constexpr int D = int( BucketQueue< int >::D );
 constexpr int R = int( BucketQueue< int >::R );
 static_assert( ( D > 4 ) && ( R > 2 ) );
 {
  BucketReference B;  // empty, then one item
  CHECK_THROWS( ( void )B.q.topG() , contract_violation );
  B.push( 0 , D + 1000 );
  B.view();
  B.pop( false );
  CHECK_THROWS( B.q.pop() , contract_violation );
  B.push( 3 , std::numeric_limits< int >::max() );  // no array of g
  B.push( 3 , 0 );
  B.push( 3 , std::numeric_limits< int >::max() );
  B.drain();
  BucketQueue< int , long long > L;
  L.push( 1 , 2 , 1LL << 40 );
  L.push( 2 , 2 , 7 );
  CHECK( L.topG() == ( 1LL << 40 ) && L.topEntry().g == ( 1LL << 40 ) &&
	 L.pop() == 1 && L.topG() == 7 );
  const auto e = L.topEntry();  // a sparse layer, of a run
  CHECK( e.item == 2 && e.f == 2 && e.g == 7 && L.size() == 1 );
  BucketQueue< int , int , LeastSecondKey > S;
  S.push( 4 , 1 , 1 << 20 );
  S.push( 5 , 1 , 3 );
  const auto s = S.topEntry();
  CHECK( s.item == 5 && s.f == 1 && s.g == 3 && S.size() == 2 );
  }
 {
  BucketReference B;  // around D, with ties
  for( int g : { D - 1 , D , D + 1 , D - 1 , D , D + 1 , 0 , D } )
   B.push( 1 , g );
  B.view();
  CHECK( B.q.topG() == D + 1 );
  B.drain();
  }
 for( int how = 0 ; how < 2 ; ++how ) {  // the conversion, items in
  BucketReference B;
  std::mt19937 g( 5 + how );
  for( int x : { 0 , 3 , 4 , D - 1 , 3 , 0 } )
   B.push( 2 , x );
  std::vector< int > G;
  for( int k = 0 ; k < R ; ++k )
   G.push_back( D + 2 * k );
  std::shuffle( G.begin() , G.end() , g );
  for( int x : G ) {
   B.push( 2 , x );
   if( g() % 3 == 0 )
    B.push( 2 , x );  // a tie in a run
   }
  B.push( 7 , D + 5 );  // another layer, untouched
  B.view();
  B.push( 2 , how ? D + 4 : D + 1 );  // a run of R + 1, or a tie
  B.view();
  CHECK( B.q.topF() == 2 && B.q.topG() == D + 2 * ( R - 1 ) );
  for( int x : { D + 1 , 2 , D + 3 * R , D + 1 , D - 1 , D + 4 } )
   B.push( 2 , x );  // into the dense layer
  B.view();
  for( int k = 0 ; k < R / 2 ; ++k )
   B.pop( k % 2 );
  B.push( 2 , D + 6 );  // still dense
  B.push( 2 , D + 6 );
  B.drain();
  }
 {
  BucketReference B;  // the least f back below
  for( int k = 0 ; k < 5 ; ++k )
   B.push( 5 , D + 100 * k );
  B.push( 9 , D + 3 );
  for( int k = 0 ; k < 5 ; ++k )
   B.pop();  // the layer 5 freed
  CHECK( B.q.topF() == 9 );
  B.push( 5 , D + 50 );  // and filled again
  B.push( 3 , D + 7 );
  B.push( 5 , 1 );
  B.view();
  CHECK( B.q.topF() == 3 );
  for( int k = 0 ; k <= R ; ++k )
   B.push( 5 , D + 3 * k );  // dense
  B.pop();
  while( B.q.topF() == 5 )
   B.pop( false );     // freed when dense
  B.push( 5 , D + 8 );  // and sparse again
  B.push( 5 , D + 9 );
  B.drain();
  }
 {
  BucketReference B;  // emptied and filled again
  std::mt19937 g( 9 );
  B.push( 1 , D + 3 );  // stays below
  for( int round = 0 ; round < 3000 ; ++round ) {
   const int m = ( round % 100 == 99 ) ? R + 10 : 1 + round % 3;
   for( int k = 0 ; k < m ; ++k )
    B.push( 0 , int( D + g() % 8000 ) );
   if( round % 500 == 0 )
    B.view();
   for( int k = 0 ; k < m ; ++k )
    B.pop( k % 2 );
   CHECK( B.q.topF() == 1 );
   }
  B.drain();
  }
 for( unsigned seed = 1 ; seed <= 4 ; ++seed )  // random
  bucketRandom< LargestSecondKey >( seed , 20000 );
 }

// the bucket queue in the lexicographic order of LPA*, least f, then least
// g, then last pushed (LeastSecondKey): ties on both keys, g below, at and
// above D, the dense lists given before the runs of a layer, a layer of
// runs only, a push below the lazy bound of g, the conversion of a layer of
// R runs to dense with items in its dense lists, the layer emptied, freed
// and filled again, the keys of LPA* from a pair ( k1 , k2 ), and random
// operations against the set ordered so, with the view of the standard
// interface, at the level 3 of the contracts; the default order is that of
// bucket-queue and bucket-queue-sparse
ADS_TEST( "bucket-queue-lexicographic" )
{
 using Q = BucketQueue< int , int , LeastSecondKey >;
 constexpr int D = int( Q::D );
 constexpr int R = int( Q::R );
 static_assert( std::is_same_v< Q::Ties , LeastSecondKey > &&
		std::is_same_v< BucketQueue< int >::Ties ,
				LargestSecondKey > );
 {
  Q q;  // all ties: LIFO
  for( int x = 0 ; x < 5 ; ++x )
   q.push( x , 0 , 0 );
  for( int x = 5 ; x-- > 0 ; )
   CHECK( q.pop() == x );
  CHECK_THROWS( q.pop() , contract_violation );
  q.push( 1 , 4 , 9 );  // least g first
  q.push( 2 , 4 , 3 );
  q.push( 3 , 4 , 7 );
  q.push( 4 , 5 , 0 );
  CHECK( q.topF() == 4 && q.topG() == 3 && q.pop() == 2 );
  q.push( 5 , 4 , 1 );  // below the lazy bound
  CHECK( q.topG() == 1 && q.pop() == 5 && q.pop() == 3 && q.pop() == 1 );
  CHECK( q.topF() == 5 && q.pop() == 4 && q.empty() );
  }
 {
  BucketRef< LeastSecondKey > B;  // around D, with ties
  for( int g : { D + 1 , D , D - 1 , D + 1 , D , D - 1 , 0 , D } )
   B.push( 1 , g );
  B.view();
  CHECK( B.q.topG() == 0 );
  B.drain();
  }
 {
  BucketRef< LeastSecondKey > B;  // runs only, then dense too
  for( int k : { 5 , 2 , 9 , 2 , 7 } )
   B.push( 3 , D + k );
  B.view();
  CHECK( B.q.topG() == D + 2 );
  B.pop();
  B.push( 3 , 6 );  // before every run
  B.push( 3 , D - 1 );
  B.view();
  CHECK( B.q.topG() == 6 );
  B.pop();
  B.pop( false );                // the dense lists emptied
  CHECK( B.q.topG() == D + 2 );  // back to the runs
  B.push( 3 , 1 );
  B.drain();
  }
 for( int how = 0 ; how < 2 ; ++how ) {  // the conversion, items in
  BucketRef< LeastSecondKey > B;
  std::mt19937 g( 15 + how );
  for( int x : { 0 , 3 , 4 , D - 1 , 3 , 0 } )
   B.push( 2 , x );
  std::vector< int > G;
  for( int k = 0 ; k < R ; ++k )
   G.push_back( D + 2 * k );
  std::shuffle( G.begin() , G.end() , g );
  for( int x : G ) {
   B.push( 2 , x );
   if( g() % 3 == 0 )
    B.push( 2 , x );  // a tie in a run
   }
  B.push( 7 , D + 5 );  // another layer, untouched
  B.view();
  B.push( 2 , how ? D + 4 : D + 1 );  // a run of R + 1, or a tie
  B.view();
  CHECK( B.q.topF() == 2 && B.q.topG() == 0 );
  for( int k = 0 ; k < 6 ; ++k )
   B.pop( k % 2 );  // the dense g < D
  CHECK( B.q.topG() == D );
  for( int x : { D + 1 , 2 , D + 3 * R , D + 1 , D - 1 , D + 4 } )
   B.push( 2 , x );  // into the dense layer
  B.view();
  for( int k = 0 ; k < R / 2 ; ++k )
   B.pop( k % 2 );
  B.push( 2 , D + 6 );
  B.push( 2 , 1 );
  B.drain();
  B.push( 2 , D + 8 );  // freed, sparse again
  B.push( 2 , D + 9 );
  B.push( 2 , D + 3 );
  CHECK( B.q.topG() == D + 3 );
  B.drain();
  }
 {
  // the keys of LPA*, k1 = min( g , rhs ) + h and k2 = min( g , rhs ):
  // least k1, then least k2, against a sort of the pairs
  Q q;
  std::mt19937 g( 21 );
  std::vector< std::tuple< int , int , int > > v;
  for( int x = 0 ; x < 3000 ; ++x ) {
   const int k2 = int( g() % 400 ) , k1 = k2 + int( g() % 50 );
   q.push( x , k1 , k2 );
   v.emplace_back( k1 , k2 , -x );
   }
  std::sort( v.begin() , v.end() );
  for( const auto & [ k1 , k2 , mx ] : v ) {
   const auto e = q.popEntry();
   CHECK( e.f == k1 && e.g == k2 && e.item == -mx );
   }
  CHECK( q.empty() );
  }
 for( unsigned seed = 1 ; seed <= 4 ; ++seed )
  bucketRandom< LeastSecondKey >( seed , 20000 );
 }

// the d-ary heap of plain items for D = 2 , 3 , 4 , 8 against
// std::priority_queue, the items carrying f and g, the least f and then the
// largest g out first; the edge cases: n = 0 , 1 , D , D + 1 items, one
// item (popped onto itself), all equal items, sorted and reverse sorted
// pushes, the extremes of int, an odd D, a pushed item that lives in the
// heap while the vector grows, and the empty heap after clear(); there is
// no decrease-key to test
struct Entry
{
 int f , g , id;
 };

struct EntryBetter
{
 bool operator()( const Entry & a , const Entry & b ) const {
  return( ( a.f < b.f ) || ( ( a.f == b.f ) && ( a.g > b.g ) ) ||
	   ( ( a.f == b.f ) && ( a.g == b.g ) && ( a.id < b.id ) ) );
  }
 };

template< unsigned D >
void dary( unsigned seed )
{
 DaryHeap< Entry , EntryBetter , D > H;
 CHECK_THROWS( ( void )H.top() , contract_violation );
 CHECK_THROWS( H.pop() , contract_violation );
 auto worse = []( const Entry & a , const Entry & b ) {
  return( EntryBetter()( b , a ) );
  };
 std::priority_queue< Entry , std::vector< Entry > , decltype( worse ) > R(
   worse );
 std::mt19937 g( seed );
 H.reserve( 100 );
 for( int t = 0 ; t < 3000 ; ++t )
  if( R.empty() || ( g() % 3 ) ) {
   const Entry e{ int( g() % 50 ) , int( g() % 10 ) , t };
   H.push( e );
   R.push( e );
   }
  else {
   CHECK( H.top().id == R.top().id && H.pop().id == R.top().id );
   R.pop();
   }
 CHECK( H.size() == R.size() );
 }

/// the heap of arity D on n = 0 , 1 , D , D + 1 , D^2 + 2 items, distinct
/// and all equal, built by pushes and by assign() over items already there,
/// against std::priority_queue; the ties come out by better()
template< unsigned D >
void dary_edges( void )
{
 for( std::size_t n : { std::size_t( 0 ) , std::size_t( 1 ) ,
			std::size_t( D ) ,
			std::size_t( D + 1 ) , std::size_t( D * D + 2 ) } )
  for( int same = 0 ; same < 2 ; ++same )
   for( int built = 0 ; built < 2 ; ++built ) {
    DaryHeap< std::pair< int , int > , std::less<> , D > H;
    std::priority_queue< std::pair< int , int > ,
			 std::vector< std::pair< int , int > > ,
			 std::greater<> >
      R;
    std::vector< std::pair< int , int > > X;
    for( std::size_t i = 0 ; i < n ; ++i ) {  // reversed: all move up
     const std::pair< int , int > x( same ? 7 : int( n - i ) ,
				    same ? 0 : int( i ) );
     X.push_back( x );
     R.push( x );
     }
    if( built ) {
     H.push( { -1 , -1 } );  // replaced by assign()
     H.assign( X.begin() , X.end() );
     }
    else
     for( const auto & x : X )
      H.push( x );
    CHECK( H.size() == n && std::size_t( H.end() - H.begin() ) == n );
    while( ! R.empty() ) {
     CHECK( H.top() == R.top() && H.pop() == R.top() );
     R.pop();
     }
    CHECK( H.empty() );
    }
 }

ADS_TEST( "dary-heap" )
{
 dary< 2 >( 2 );
 dary< 3 >( 5 );
 dary< 4 >( 3 );
 dary< 8 >( 4 );
 dary_edges< 2 >();
 dary_edges< 3 >();
 dary_edges< 4 >();
 dary_edges< 8 >();
 {                            // the pushed item aliases
  DaryHeap< std::string > A;  // the heap, which grows
  A.push( "b" );
  for( int i = 0 ; i < 40 ; ++i )
   A.push( A.top() );
  A.push( "a" );
  CHECK( A.size() == 42 && A.pop() == "a" && A.top() == "b" );
  }
 for( std::size_t n = 1 ; n <= 33 ; ++n )        // an item of the heap that
  for( std::size_t k = 0 ; k < n ; ++k ) {       // moves up, pushed when the
   DaryHeap< std::string , std::less<> , 2 > A;  // vector is full or not
   std::multiset< std::string > R;
   for( std::size_t i = 0 ; i < n ; ++i ) {
    const std::string s( 24 , char( 'a' + ( i * 7 ) % 26 ) );  // no SSO
    A.push( s );
    R.insert( s );
    }
   const std::string & x = A.begin()[ k ];
   R.insert( x );
   A.push( x );
   for( const auto & s : R )
    CHECK( A.pop() == s );
   CHECK( A.empty() );
   }
 DaryHeap< int > I;  // the least first
 for( int x : { 5 , 3 , 9 , 1 } )
  I.push( x );
 CHECK( I.pop() == 1 && I.pop() == 3 && I.size() == 2 );
 I.clear();
 CHECK( I.empty() && I.begin() == I.end() );
 CHECK_THROWS( ( void )I.top() , contract_violation );
 CHECK_THROWS( I.pop() , contract_violation );
 DaryHeap< std::string > O;  // the root is the last
 O.push( "only" );
 CHECK( O.top() == "only" && O.pop() == "only" && O.empty() );
 DaryHeap< int , std::greater< int > , 3 > X;  // the largest first
 for( int x : { INT_MIN , 0 , INT_MAX , 0 , INT_MAX , INT_MIN } )
  X.push( x );
 for( int x : { INT_MAX , INT_MAX , 0 , 0 , INT_MIN , INT_MIN } )
  CHECK( X.pop() == x );
 CHECK( X.empty() );
 {  // ties by the key: the first of the best children moves up, as in
    // the textbook walk of a 4-ary heap, which the ids popped tell
  using P = std::pair< int , int >;  // ( key , id )
  const auto byKey = []( const P & a , const P & b ) {
   return( a.first < b.first );
   };
  DaryHeap< P , decltype( byKey ) , 4 > H( byKey );
  std::vector< P > R;  // the textbook heap
  const auto down = [ & ]( P x ) {
   std::size_t i = 0;
   for( ; ; ) {
    const std::size_t c = 4 * i + 1;
    if( c >= R.size() )
     break;
    std::size_t b = c;
    for( std::size_t k = c + 1 ; ( k < c + 4 ) && ( k < R.size() ) ; ++k )
     if( R[ k ].first < R[ b ].first )
      b = k;
    if( ! ( R[ b ].first < x.first ) )
     break;
    R[ i ] = R[ b ];
    i = b;
    }
   R[ i ] = x;
   };
  std::mt19937_64 g( 3 );
  bool same = true;
  for( int t = 0 ; t < 20000 ; ++t )
   if( R.empty() || ( g() % 3 != 0 ) ) {
    const P x( int( g() % 8 ) , t );
    H.push( x );
    std::size_t i = R.size();
    R.push_back( x );
    for( ; ( i > 0 ) && ( x.first < R[ ( i - 1 ) / 4 ].first ) ;
	 i = ( i - 1 ) / 4 )
     R[ i ] = R[ ( i - 1 ) / 4 ];
    R[ i ] = x;
    }
   else {
    const P y = R.back() , top = R.front();
    R.pop_back();
    if( ! R.empty() )
     down( y );
    same = same && ( H.pop() == top );
    }
  CHECK( same && ( H.size() == R.size() ) );
  }
 for( int dir = 0 ; dir < 3 ; ++dir ) {  // up, down, all equal
  DaryHeap< int , std::less< int > , 2 > H;
  H.reserve( 0 );
  for( int k = 0 ; k < 100 ; ++k )
   H.push( dir == 0 ? k : dir == 1 ? 99 - k : 42 );
  for( int k = 0 ; k < 100 ; ++k )
   CHECK( H.pop() == ( dir == 2 ? 42 : k ) );
  CHECK( H.empty() );
  }
 }

// the table of pointers to the nodes of an arena, found by their states,
// against std::unordered_map, with the hashes of a mix and with hashes
// whose low bits are all 0, which the Fibonacci hashing spreads anyway;
// the edge cases: the capacity rounded up to a power of 2 at least 16, the
// growth exactly past 7/10 of the places, the empty table, and many keys
// with the same hash, whose first place is the last one, so that the
// probes wrap around the end
struct Node
{
 std::uint64_t state;
 int g;
 };

ADS_TEST( "pointer-table" )
{
 for( int kind = 0 ; kind < 2 ; ++kind ) {
  Arena< Node > N( 64 );
  PointerTable< Node > T;
  std::unordered_map< std::uint64_t , Node * > R;
  std::mt19937 gen( 5 + kind );
  for( int op = 0 ; op < 20000 ; ++op ) {
   const std::uint64_t s = gen() % 6000;
   const std::uint64_t h = kind ? s << 20 : splitmix64( s );
   T.prefetch( h );
   const auto [ p , fresh ] = T.find_or_insert(
     s , h , [ & ]( void ) { return( N.make( Node{ s , op } ) ); } );
   const auto it = R.find( s );
   CHECK( fresh == ( it == R.end() ) );
   if( fresh )
    R[ s ] = p;
   else
    CHECK( it->second == p );
   CHECK( T.find( s , h ) == p && p->state == s );
   }
  CHECK( T.size() == R.size() && N.size() == R.size() );
  CHECK( T.size() * 10 <= T.capacity() * 7 );
  std::size_t n = 0;
  T.forEach( [ & ]( Node * ) { ++n; } );
  CHECK( n == R.size() );
  CHECK( T.find( std::uint64_t( 999999 ) , splitmix64( 999999 ) ) == nullptr );
  }
 auto byG = []( const Node * p , int g ) { return( p->g == g ); };
 Arena< Node > M;
 PointerTable< Node , decltype( byG ) > G( 4 , byG );  // any equality
 CHECK( G.capacity() == 16 );
 auto make3 = [ & ]( void ) { return( M.make( Node{ 0 , 3 } ) ); };
 const auto a = G.find_or_insert( 3 , 3 , make3 );
 CHECK( a.second && ( G.find_or_insert( 3 , 3 , make3 ).first == a.first ) );
 auto nil = []( void ) { return( static_cast< Node * >( nullptr ) ); };
 CHECK_THROWS( G.find_or_insert( 4 , 4 , nil ) , contract_violation );
 CHECK( G.size() == 1 && G.find( 4 , 4 ) == nullptr );  // not inserted
 CHECK( PointerTable< Node >( 0 ).capacity() == 16 );
 CHECK( PointerTable< Node >( 16 ).capacity() == 16 );
 CHECK( PointerTable< Node >( 17 ).capacity() == 32 );
 Arena< Node > N;
 PointerTable< Node > E;
 CHECK( E.size() == 0 && E.find( std::uint64_t( 0 ) , 0 ) == nullptr );
 CHECK( E.begin() == E.end() );
 for( std::uint64_t s = 0 ; s < 12 ; ++s ) {
  E.find_or_insert( s , splitmix64( s ) ,
		    [ & ]( void ) { return( N.make( Node{ s , 0 } ) ); } );
  CHECK( E.capacity() == ( s < 11 ? 16u : 32u ) );  // 12 > 0.7 * 16
  }
 std::uint64_t h = 0;  // the last place of 1024
 while( fibonacciPlace( h , 10 ) != 1023 )
  ++h;
 PointerTable< Node > C( 1024 );
 for( std::uint64_t s = 0 ; s < 50 ; ++s ) {
  const auto r = C.find_or_insert(
    s , h , [ & ]( void ) { return( N.make( Node{ s , 1 } ) ); } );
  CHECK( r.second && r.first->state == s );
  }
 for( std::uint64_t s = 0 ; s < 50 ; ++s )
  CHECK( C.find( s , h ) && C.find( s , h )->state == s );
 CHECK( C.find( std::uint64_t( 50 ) , h ) == nullptr );
 CHECK( C.size() == 50 && C.capacity() == 1024 );
 // moved from: empty, found nothing, refilled; clear() keeps the places,
 // reserve() leaves no growth up to its n, and no shrink below it
 PointerTable< Node > P( std::move( C ) );
 CHECK( P.size() == 50 && P.find( std::uint64_t( 7 ) , h )->state == 7 );
 CHECK( C.size() == 0 && C.find( std::uint64_t( 7 ) , h ) == nullptr );
 CHECK( C.begin() == C.end() );
 C.prefetch( h );
 const auto r = C.find_or_insert( std::uint64_t( 7 ) , h , [ & ]( void ) {
  return( N.make( Node{ 7 , 2 } ) );
  } );
 CHECK( r.second && C.size() == 1 && C.capacity() == 16 );
 PointerTable< Node > A;
 A = std::move( P );
 CHECK( A.size() == 50 && P.size() == 0 &&
	P.find( std::uint64_t( 1 ) , h ) == nullptr );
 PointerTable< Node > & self = A;
 A = std::move( self );
 CHECK( A.size() == 50 && A.find( std::uint64_t( 49 ) , h ) );
 A.clear();
 CHECK( A.size() == 0 && A.capacity() == 1024 &&
	A.find( std::uint64_t( 3 ) , h ) == nullptr );
 PointerTable< Node > R;
 R.reserve( 700 );
 CHECK( R.capacity() == 1024 );  // 700 <= 0.7 * 1024
 for( std::uint64_t s = 0 ; s < 700 ; ++s )
  R.find_or_insert( s , splitmix64( s ) ,
		    [ & ]( void ) { return( N.make( Node{ s , 3 } ) ); } );
 CHECK( R.capacity() == 1024 && R.size() == 700 );
 R.reserve( 10 );
 CHECK( R.capacity() == 1024 );
 R.reserve( 717 );  // 717 > 0.7 * 1024: 2048
 CHECK( R.capacity() == 2048 && R.size() == 700 );
 for( std::uint64_t s = 0 ; s < 700 ; ++s )
  CHECK( R.find( s , splitmix64( s ) )->state == s );
 P.reserve( 0 );
 CHECK( P.capacity() == 16 && P.size() == 0 );
 }

/// a store of the nodes for the places of 8 bytes of PointerTable: the
/// nodes in a deque, which does not move them, each with its index in g
struct NodeStore
{
 std::deque< Node > d;
 Node * at( std::size_t i ) const {
  return( const_cast< Node * >( &d[ i ] ) );
  }
 std::size_t index( const Node * p ) const { return( std::size_t( p->g ) ); }
 Node * make( std::uint64_t s ) {
  d.push_back( Node{ s , int( d.size() ) } );
  return( &d.back() );
  }
 };

// the places of PointerTable as many as the objects need (ExactSize):
// slotsFor() at the edges of the load factor and the least such number, a
// table built with slotsFor( n ) that takes n objects with no growth at the
// load 7 / 10, the growths to powers of 2, the places of 16 and of
// 8 bytes against std::unordered_map with the hashes of a mix and with
// hashes whose low 40 bits are all 0, reserve(), a move and clear(); on a
// power of 2 of places the same places as the default table
ADS_TEST( "pointer-table-exact" )
{
 using Wide = PointerTable< Node , StateEqual , std::allocator< std::byte > ,
			    WithPlaces< WidePlaces , NoObservers ,
					ExactSize > >;
 using Index = PointerTable<
   Node , StateEqual , std::allocator< std::byte > ,
   WithPlaces< IndexPlaces< NodeStore > , NoObservers , ExactSize > >;
 static_assert( Wide::slotsFor( 0 ) == 16 && Wide::slotsFor( 11 ) == 16 );
 static_assert( Wide::slotsFor( 12 ) == 18 && Index::slotsFor( 700 ) == 1000 );
 for( std::size_t n = 1 ; n < 1000000 ; n = n * 3 + 1 ) {
  const std::size_t m = Wide::slotsFor( n );
  CHECK( ( n * 10 <= m * 7 ) &&
	 ( ( m == 16 ) || ( n * 10 > ( m - 1 ) * 7 ) ) );  // the least
  }
 Arena< Node > N;
 for( std::size_t n :
      { std::size_t( 12 ) , std::size_t( 700 ) , std::size_t( 5001 ) } ) {
  Wide A( Wide::slotsFor( n ) );
  const std::size_t c = A.capacity();
  for( std::uint64_t s = 0 ; s < n ; ++s )
   A.find_or_insert( s , splitmix64( s ) ,
		     [ & ]( void ) { return( N.make( Node{ s , 0 } ) ); } );
  CHECK( A.capacity() == c && c == Wide::slotsFor( n ) && A.size() == n );
  }
 for( std::size_t c : { std::size_t( 24 ) , std::size_t( 16 ) } ) {
  // the growths: from 24 places to 64 and 128, from 16 to 32, 64 and 128
  Wide G( c );
  std::vector< std::size_t > seen{ G.capacity() };
  for( std::uint64_t s = 0 ; s < 60 ; ++s ) {
   G.find_or_insert( s , splitmix64( s ) ,
		     [ & ]( void ) { return( N.make( Node{ s , 0 } ) ); } );
   if( G.capacity() != seen.back() )
    seen.push_back( G.capacity() );
   }
  CHECK( seen == ( c == 24 ? std::vector< std::size_t >{ 24 , 64 , 128 }
			   : std::vector< std::size_t >{ 16 , 32 , 64 ,
							 128 } ) );
  }
 for( int kind = 0 ; kind < 2 ; ++kind ) {
  NodeStore S;
  Wide W;
  Index T( 16 , StateEqual() , std::allocator< std::byte >() ,
	   IndexPlaces< NodeStore >{ &S } );
  std::unordered_map< std::uint64_t , Node * > R;
  std::mt19937 gen( 19 + kind );
  for( int op = 0 ; op < 20000 ; ++op ) {
   const std::uint64_t s = gen() % 6000;
   const std::uint64_t h = kind ? s << 40 : splitmix64( s );
   T.prefetch( h );
   const auto [ p , fresh ] =
     T.find_or_insert( s , h , [ & ]( void ) { return( S.make( s ) ); } );
   const auto [ q , wfresh ] = W.find_or_insert(
     s , h , [ & ]( void ) { return( N.make( Node{ s , 0 } ) ); } );
   const auto it = R.find( s );
   CHECK( fresh == ( it == R.end() ) && wfresh == fresh );
   if( fresh )
    R[ s ] = p;
   else
    CHECK( it->second == p );
   CHECK( T.find( s , h ) == p && p->state == s && W.find( s , h ) == q );
   }
  CHECK( T.size() == R.size() && W.size() == R.size() );
  CHECK( T.size() * 10 <= T.capacity() * 7 && T.capacity() == W.capacity() &&
	 T.bytes() == 8 * T.capacity() );
  Index M( std::move( T ) );
  M.reserve( 4 * R.size() );
  CHECK( M.capacity() == Index::slotsFor( 4 * R.size() ) );
  for( const auto & [ s , p ] : R )
   CHECK( M.find( s , kind ? s << 40 : splitmix64( s ) ) == p );
  M.clear();
  CHECK( M.size() == 0 &&
	 M.find( std::uint64_t( 1 ) , splitmix64( 1 ) ) == nullptr );
  }
 {  // 1024 places: those of fibonacciPlace(), as in the default table
  Wide E( 1024 );
  PointerTable< Node > D( 1024 );
  for( std::uint64_t s = 0 ; s < 700 ; ++s ) {
   Node * p = N.make( Node{ s , 0 } );
   E.find_or_insert( s , splitmix64( s ) , [ & ]( void ) { return( p ); } );
   D.find_or_insert( s , splitmix64( s ) , [ & ]( void ) { return( p ); } );
   }
  // the places of ADS, not those of Boost [see PointerTable.h]
  CHECK( E.capacity() == 1024 && E.size() == 700 );
  CHECK( ADS_POINTERTABLE_BOOST ||
	 std::equal( E.begin() , E.end() , D.begin() , D.end() ) );
  }
 }

// clear( hashes ) of PointerTable: on the places of 16 and of 8 bytes, as
// many as a power of 2 and as the objects need, with hashes of a mix and
// with hashes shared by several keys, given in an order other than that of
// the insertions, the places kept and all empty, the table then the same as
// one emptied by clear() on the same insertions; after a growth; with the
// hashes not those of the objects, a plain clear()
ADS_TEST( "pointer-table-clear-hashes" )
{
 using Wide = PointerTable< Node , StateEqual , std::allocator< std::byte > ,
			    WithPlaces< WidePlaces , NoObservers ,
					ExactSize > >;
 using Index = PointerTable<
   Node , StateEqual , ZeroPageAllocator< std::byte > ,
   WithPlaces< IndexPlaces< NodeStore > , NoObservers , ExactSize > >;
 const auto check = [ & ]( auto make_table , auto & mk ) {
  for( int kind = 0 ; kind < 2 ; ++kind )
   for( std::size_t n : { std::size_t( 1 ) , std::size_t( 9 ) ,
			  std::size_t( 40 ) , std::size_t( 300 ) } ) {
    auto T = make_table();
    const std::size_t c = T.capacity();
    std::vector< std::uint64_t > hs;
    std::mt19937 gen( 7 + unsigned( n ) + 100 * unsigned( kind ) );
    for( int round = 0 ; round < 3 ; ++round ) {
     hs.clear();
     for( std::uint64_t s = 0 ; s < n ; ++s ) {
      const std::uint64_t k = s + 1000 * std::uint64_t( round );
      // with kind 1, the keys in groups of 4 of the same hash
      const std::uint64_t h = splitmix64( kind ? k / 4 : k );
      if( T.find_or_insert( k , h , [ & ]( void ) { return( mk( k ) ); } )
	    .second )
       hs.push_back( h );
      }
     CHECK( T.size() == n && hs.size() == n );
     const std::size_t m = T.capacity();
     CHECK( ( m == c ) == ( n * 10 <= c * 7 ) );
     auto U = T;  // the same places, emptied by clear()
     U.clear();
     std::shuffle( hs.begin() , hs.end() , gen );
     T.clear( std::span< const std::uint64_t >( hs ) );
     CHECK( T.size() == 0 && T.capacity() == m && T.begin() == T.end() );
     for( std::uint64_t s = 0 ; s < n ; ++s ) {
      const std::uint64_t k = s + 1000 * std::uint64_t( round );
      CHECK( T.find( k , splitmix64( kind ? k / 4 : k ) ) == nullptr );
      }
     // the same insertions into both: the same places
     for( std::uint64_t s = 0 ; s < n / 2 ; ++s ) {
      const std::uint64_t k = s + 500 + 1000 * std::uint64_t( round );
      Node * p = mk( k );
      const std::uint64_t h = splitmix64( kind ? k / 4 : k );
      T.find_or_insert( k , h , [ & ]( void ) { return( p ); } );
      U.find_or_insert( k , h , [ & ]( void ) { return( p ); } );
      }
     CHECK( std::equal( T.begin() , T.end() , U.begin() , U.end() ) );
     hs.clear();
     for( std::uint64_t s = 0 ; s < n / 2 ; ++s ) {
      const std::uint64_t k = s + 500 + 1000 * std::uint64_t( round );
      hs.push_back( splitmix64( kind ? k / 4 : k ) );
      }
     T.clear( std::span< const std::uint64_t >( hs ) );
     CHECK( T.size() == 0 && T.begin() == T.end() );
     }
    // the hashes of other keys: a plain clear()
    T.find_or_insert( std::uint64_t( 5 ) , splitmix64( 5 ) ,
		      [ & ]( void ) { return( mk( 5 ) ); } );
    const std::uint64_t other[] = { splitmix64( 6 ) };
    T.clear( std::span< const std::uint64_t >( other ) );
    CHECK( T.size() == 0 && T.begin() == T.end() &&
	   T.find( std::uint64_t( 5 ) , splitmix64( 5 ) ) == nullptr );
    }
  };
 Arena< Node > N;
 auto wide = [ & ]( std::uint64_t k ) { return( N.make( Node{ k , 0 } ) ); };
 check( [ & ]( void ) { return( Wide( Wide::slotsFor( 20 ) ) ); } , wide );
 check( [ & ]( void ) { return( Wide( 64 ) ); } , wide );
 check( [ & ]( void ) { return( PointerTable< Node >( 16 ) ); } , wide );
 NodeStore S;
 auto index = [ & ]( std::uint64_t k ) { return( S.make( k ) ); };
 check(
   [ & ]( void ) {
    return( Index( Index::slotsFor( 20 ) , StateEqual() ,
		    ZeroPageAllocator< std::byte >() ,
		    IndexPlaces< NodeStore >{ &S } ) );
    } ,
   index );
 }

// the options of PointerTable against std::unordered_map: the places of 8
// bytes on a store, with the hashes of a mix and with hashes whose low 40
// bits are all 0, the growth as for the places of 16 bytes, the moves, the
// views, reserve() and clear(); the places on the blocks of 0s of
// ZeroPageAllocator, of a huge page and more, alone and with the places of
// 8 bytes; the blocks of ZeroPageAllocator all 0s, aligned when large
ADS_TEST( "pointer-table-options" )
{
 using Index = PointerTable< Node , StateEqual , std::allocator< std::byte > ,
			     WithPlaces< IndexPlaces< NodeStore > > >;
 for( int kind = 0 ; kind < 2 ; ++kind ) {
  NodeStore S;
  Index T( 16 , StateEqual() , std::allocator< std::byte >() ,
	   IndexPlaces< NodeStore >{ &S } );
  std::unordered_map< std::uint64_t , Node * > R;
  std::mt19937 gen( 9 + kind );
  for( int op = 0 ; op < 20000 ; ++op ) {
   const std::uint64_t s = gen() % 6000;
   const std::uint64_t h = kind ? s << 40 : splitmix64( s );
   T.prefetch( h );
   const auto [ p , fresh ] =
     T.find_or_insert( s , h , [ & ]( void ) { return( S.make( s ) ); } );
   const auto it = R.find( s );
   CHECK( fresh == ( it == R.end() ) );
   if( fresh )
    R[ s ] = p;
   else
    CHECK( it->second == p );
   CHECK( T.find( s , h ) == p && p->state == s );
   }
  CHECK( T.size() == R.size() && S.d.size() == R.size() );
  CHECK( T.size() * 10 <= T.capacity() * 7 &&
	 T.capacity() == Index::slotsFor( T.size() ) &&
	 T.bytes() == 8 * T.capacity() );
  std::set< Node * > seen( T.begin() , T.end() );
  CHECK( seen.size() == R.size() );
  Index M( std::move( T ) );
  CHECK( M.size() == R.size() && T.size() == 0 &&
	 T.find( std::uint64_t( 1 ) , splitmix64( 1 ) ) == nullptr );
  for( const auto & [ s , p ] : R )
   CHECK( M.find( s , kind ? s << 40 : splitmix64( s ) ) == p );
  M.reserve( 4 * R.size() );
  CHECK( M.capacity() == Index::slotsFor( 4 * R.size() ) );
  for( const auto & [ s , p ] : R )
   CHECK( M.find( s , kind ? s << 40 : splitmix64( s ) ) == p );
  M.clear();
  CHECK( M.size() == 0 && M.begin() == M.end() &&
	 M.find( std::uint64_t( 1 ) , splitmix64( 1 ) ) == nullptr );
  }
 {  // a block of 0s of a huge page and more, aligned to it
  ZeroPageAllocator< std::uint64_t > Z;
  const std::size_t n = ( std::size_t( 1 ) << 19 ) + 3;
  std::uint64_t * p = Z.allocate( n );
  CHECK( reinterpret_cast< std::uintptr_t >( p ) %
	   ( std::size_t( 1 ) << 21 ) ==
	 0 );
  CHECK(
    std::all_of( p , p + n , []( std::uint64_t w ) { return( w == 0 ); } ) );
  p[ n - 1 ] = 1;
  Z.deallocate( p , n );
  std::uint64_t * q = Z.allocate( 5 );
  CHECK(
    std::all_of( q , q + 5 , []( std::uint64_t w ) { return( w == 0 ); } ) );
  Z.deallocate( q , 5 );
  }
 // the places of 16 and of 8 bytes on the blocks of 0s, grown past a huge
 // page from 16 places and reserved, against the default table
 using Zero = ZeroPageAllocator< std::byte >;
 Arena< Node > N( 64 );
 NodeStore S;
 PointerTable< Node , StateEqual , Zero > W;
 PointerTable< Node , StateEqual , Zero ,
	       WithPlaces< IndexPlaces< NodeStore > > >
   X( 16 , StateEqual() , Zero() , IndexPlaces< NodeStore >{ &S } );
 for( std::uint64_t s = 0 ; s < 200000 ; ++s ) {
  const std::uint64_t h = splitmix64( s );
  CHECK( W.find_or_insert(
	    s , h , [ & ]( void ) { return( N.make( Node{ s , 0 } ) ); } )
	   .second );
  CHECK( X.find_or_insert( s , h , [ & ]( void ) { return( S.make( s ) ); } )
	   .second );
  }
 CHECK( W.size() == 200000 && X.size() == 200000 &&
	W.capacity() == X.capacity() &&
	W.bytes() >= ( std::size_t( 1 ) << 21 ) );
 for( std::uint64_t s = 0 ; s < 200000 ; s += 7 )
  CHECK( W.find( s , splitmix64( s ) )->state == s &&
	 X.find( s , splitmix64( s ) )->state == s );
 W.reserve( 1000000 );
 CHECK( W.size() == 200000 && W.find( std::uint64_t( 5 ) , splitmix64( 5 ) ) );
 CHECK( W.find( std::uint64_t( 200000 ) , splitmix64( 200000 ) ) == nullptr );
 }
// the lookups of a const OpenHashTable from 4 threads at once, each against
// the keys inserted: the lookups write probes(), which must not race (a
// test for ThreadSanitizer), and the answers are those of one thread
ADS_TEST( "open-hash-readers" )
{
 OpenHashTable< long , long > T( 1024 , Probing::linear() );
 for( long k = 0 ; k < 500 ; ++k )
  T.insert( 2 * k , k );
 const auto & C = T;
 std::vector< int > wrong( 4 , 0 );
 std::vector< std::thread > W;
 for( int t = 0 ; t < 4 ; ++t )
  W.emplace_back( [ & , t ]( void ) {
   for( int r = 0 ; r < 50 ; ++r )
    for( long k = 0 ; k < 1000 ; ++k ) {
     const auto v = C.lookup( k );
     if( ( C.contains( k ) != ( k % 2 == 0 ) ) ||
	 ( v.has_value() != ( k % 2 == 0 ) ) || ( v && ( *v != k / 2 ) ) )
      ++wrong[ t ];
     }
   } );
 for( auto & w : W )
  w.join();
 CHECK( wrong == std::vector< int >( 4 , 0 ) );
 CHECK( C.probes() >= 1 );
 }

// the tables of the book count the probes of a search in their last
// parameter: with the default count a search writes it, so that it has a
// probes() and is a write for the threads; with NoCount it has neither
template< class T >
concept counts_probes = requires( const T & t )
{ t.probes(); };
static_assert( counts_probes< ChainedHashTable< long , long > > );
static_assert( counts_probes< CoalescedHashTable< long , long > > );
static_assert( counts_probes< BrentHashTable< long , long > > );
static_assert( ! counts_probes< ChainedHashTable<
		 long , long , Chain::FRONT , std::hash< long > ,
		   NoCount > > );
static_assert(
  ! counts_probes<
    CoalescedHashTable< long , long , std::hash< long > , NoCount > > );
static_assert( ! counts_probes<
	       BrentHashTable< long , long , std::hash< long > , NoCount > > );
static_assert(
  sizeof( BrentHashTable< long , long , std::hash< long > , NoCount > ) <
  sizeof( BrentHashTable< long , long > ) );

// the const lookups of the chained tables (FRONT and SORTED) and of the
// tables of Knuth without a count, from 4 threads at once on 1000 keys:
// they write nothing, so that they must not race (a test for
// ThreadSanitizer)
ADS_TEST( "textbook-hash-readers" )
{
 using Hash = std::hash< long >;
 const long n = 1000 , rounds = test::scaled< long >( 250 , 10 );
 ChainedHashTable< long , long , Chain::FRONT , Hash , NoCount > A( 64 );
 ChainedHashTable< long , long , Chain::SORTED , Hash , NoCount > B( 64 );
 CoalescedHashTable< long , long , Hash , NoCount > Co( 2000 , 300 );
 BrentHashTable< long , long , Hash , NoCount > Br( 2003 );
 for( long k = 0 ; k < n ; ++k ) {
  A.insert( 2 * k , k );
  B.insert( 2 * k , k );
  Co.insert( 2 * k , k );
  Br.insert( 2 * k , k );
  }
 auto readers = [ & ]( const auto & T ) {
  std::vector< int > wrong( 4 , 0 );
  std::vector< std::thread > W;
  for( int t = 0 ; t < 4 ; ++t )
   W.emplace_back( [ & , t ]( void ) {
    for( long r = 0 ; r < rounds ; ++r )
     for( long k = 0 ; k < 2 * n ; ++k ) {
      const auto v = T.lookup( k );
      if( ( v.has_value() != ( k % 2 == 0 ) ) || ( v && ( *v != k / 2 ) ) )
       ++wrong[ t ];
      }
    } );
  for( auto & w : W )
   w.join();
  CHECK( wrong == std::vector< int >( 4 , 0 ) );
  CHECK( T.size() == std::size_t( n ) );
  };
 readers( std::as_const( A ) );
 readers( std::as_const( B ) );
 readers( std::as_const( Co ) );
 readers( std::as_const( Br ) );
 }

// a fresh OpenHashTable with the pseudo-random inspection searched by 4
// threads before its first insertion, then filled and searched again
// after its restructurings: the permutation of the inspection is drawn
// when the table takes its size, never by a const search (a test for
// ThreadSanitizer)
ADS_TEST( "open-hash-random-readers" )
{
 OpenHashTable< long , long > T( 1024 , Probing::pseudo_random() , true );
 const auto & C = T;
 auto readers = [ & ]( long n ) {
  std::vector< int > wrong( 4 , 0 );
  std::vector< std::thread > W;
  for( int t = 0 ; t < 4 ; ++t )
   W.emplace_back( [ & , t ]( void ) {
    for( long k = 0 ; k < 2 * n + 100 ; ++k )
     if( C.contains( k ) != ( ( k < 2 * n ) && ( k % 2 == 0 ) ) )
      ++wrong[ t ];
    } );
  for( auto & w : W )
   w.join();
  CHECK( wrong == std::vector< int >( 4 , 0 ) );
  };
 readers( 0 );
 for( long k = 0 ; k < 3000 ; ++k )  // restructured twice on the way
  T.insert( 2 * k , k );
 CHECK( T.restructures() >= 1 );
 readers( 3000 );
 }


// the hash of FlatHashTable that declares itself avalanching, so that the
// table takes the key as its mixed hash and a test chooses the first group
// (the top bits), the fingerprint (the low 8 bits) and the bit of overflow
// (the bits 8 to 10) of each key, all its 64 bits by hash64() also where
// a std::size_t has 32 [see FastHash.h]
struct Raw
{
 using is_avalanching = void;
 std::uint64_t hash64( std::uint64_t x ) const { return( x ); }
 std::size_t operator()( std::uint64_t x ) const {
  return( std::size_t( x ) );
  }
 };

/// the key of Raw in the group g of a table of 2^lg groups, its low bits
/// low and j in the bits 11 and up
std::uint64_t raw( std::uint64_t g , int lg , std::uint64_t j ,
		   std::uint64_t low )
{
 return( ( g << ( 64 - lg ) ) | ( j << 11 ) | low );
 }

/// a hash that puts every key in one group with one fingerprint
struct Same
{
 std::size_t operator()( std::uint64_t ) const { return( 42 ); }
 };

/// a value that counts its living copies
struct Alive
{
 static long count;
 std::string s;
 Alive( void ) { ++count; }
 explicit Alive( std::string t ) : s( std::move( t ) ) { ++count; }
 Alive( const Alive & o ) : s( o.s ) { ++count; }
 Alive( Alive && o ) noexcept : s( std::move( o.s ) ) { ++count; }
 Alive & operator=( const Alive & ) = default;
 Alive & operator=( Alive && ) noexcept = default;
 ~Alive() { --count; }
 };
long Alive::count = 0;

/// a value whose copies throw once a budget runs out, and whose moves may
/// throw, so that a rebuild copies the pairs
struct Fussy
{
 static long count , budget;
 std::string s;
 explicit Fussy( std::string t ) : s( std::move( t ) ) { ++count; }
 Fussy( const Fussy & o ) : s( o.s ) {
  if( budget-- == 0 )
   throw( std::runtime_error( "copy" ) );
  ++count;
  }
 Fussy( Fussy && o ) noexcept( false ) : s( o.s ) {
  if( budget-- == 0 )
   throw( std::runtime_error( "move" ) );
  ++count;
  }
 Fussy & operator=( const Fussy & ) = default;
 ~Fussy() { --count; }
 };
long Fussy::count = 0 , Fussy::budget = -1;

/// t against r on random insertions, removals and lookups of keys in
/// [ 0 , range ), where the range keeps many deleted places
template< class T , class R , class G >
void against( T & t , R & r , std::uint64_t range , int ops , G && key ,
	      unsigned seed )
{
 std::mt19937_64 g( seed );
 for( int op = 0 ; op < ops ; ++op ) {
  const auto k = key( g() % range );
  switch( g() % 4 ) {
   case( 0 ):
   case( 1 ): {
    const auto v = key( g() % 1000 );
    CHECK( t.insert( k , v ) == ( r.find( k ) == r.end() ) );
    r[ k ] = v;
    break;
    }
   case( 2 ):
    CHECK( t.remove( k ) == ( r.erase( k ) == 1 ) );
    break;
   default: {
    const auto it = r.find( k );
    const auto o = t.lookup( k );
    CHECK( o.has_value() == ( it != r.end() ) );
    if( o )
     CHECK( *o == it->second );
    }
   }
  }
 CHECK( t.size() == r.size() );
 std::size_t n = 0;
 for( const auto & [ k , v ] : t ) {
  ++n;
  CHECK( r.count( k ) == 1 && r.at( k ) == v );
  }
 CHECK( n == r.size() );
 }

static_assert( Dictionary< FlatHashTable< int , int > > );

/// the keys of t by its iterators forward, checked against the walk
/// backward from the end, the same keys in the reverse order
template< class T >
std::vector< std::uint64_t > walk( const T & t )
{
 std::vector< std::uint64_t > f , b;
 for( const auto & [ k , v ] : t )
  f.push_back( k );
 for( auto e = t.end() ; e != t.begin() ; )
  b.push_back( ( *--e ).first );
 std::reverse( b.begin() , b.end() );
 CHECK( f == b && f.size() == t.size() );
 return( f );
 }

// the product of 128 bits by 32 bits as by the machine, at the extremes
static_assert( detail::mulxPortable( 0 , 0x9e3779b97f4a7c15ULL ) == 0 );
static_assert( detail::mulxPortable( 1ULL << 63 , 2 ) == 1 );
static_assert( detail::mulxPortable( ~0ULL , ~0ULL ) == ~0ULL );
static_assert( detail::mulxPortable( 1ULL << 32 , 1ULL << 32 ) == 1 );

// the table with control bytes against std::unordered_map, on integers
// with the identity hash, random and clustered (multiples of the places,
// of the groups and of 2^32), on keys that are their own mixed hash, all
// with one fingerprint, and on strings; the edges: the product of the
// mixing on the machine and by 32 bits, the empty table with no places, a
// table for 1 pair, the growth exactly past 7 / 8 of the places, the
// removals down to empty and the reuse, many deleted places and then
// lookups of absent keys (which end), every key in one group with one
// fingerprint, the 15 places of a group with one fingerprint and the 16th
// key past them, the fingerprint 0 taken as 1, the bit of overflow set,
// the place emptied under it counted and reused, the bits cleared by a
// rebuild of the same size, a group that wraps around the end, the
// iterators across removals and erase( it ) while iterating, a value of
// the table inserted with a new key that grows it, a copy that throws in
// the rebuild and in the copy of the table, the copies and the moves, and
// no value leaked; the walk of the groups by the iterators, forward and
// backward: no places, after reserve(), after clear() and after a move, the
// first and the last group alone, two full groups, places removed under
// an iterator and skipped, the empty groups between them, erase() from the
// end back to the beginning, every rebuild of one overflowing group, and a
// self-move; run also with ADS_FLAT_SIMD=0, the broadword fallback
ADS_TEST( "flat-hash-table" )
{
 for( std::uint64_t a :
      { 0ULL , 1ULL , 0xFFFFFFFFULL , 1ULL << 32 , 1ULL << 63 , ~0ULL ,
	0x9e3779b97f4a7c15ULL , 0x123456789abcdef0ULL } )
  for( std::uint64_t b : { 0ULL , 1ULL , 0xFFFFFFFFULL , 1ULL << 63 , ~0ULL ,
			   0x9e3779b97f4a7c15ULL } )
   CHECK( detail::mulx( a , b ) == detail::mulxPortable( a , b ) );
 {  // random, with tombstones
  FlatHashTable< std::uint64_t , std::uint64_t > T;
  std::unordered_map< std::uint64_t , std::uint64_t > R;
  against( T , R , 3000 , 60000 , []( std::uint64_t x ) { return( x ); } , 1 );
  against( T , R , 1 << 20 , 20000 , []( std::uint64_t x ) { return( x ); } ,
	   2 );
  }
 for( std::uint64_t c : { std::uint64_t( 30720 ) , std::uint64_t( 2048 ) ,
			  std::uint64_t( 1 ) << 32 } ) {  // clustered
  FlatHashTable< std::uint64_t , std::uint64_t > T;
  std::unordered_map< std::uint64_t , std::uint64_t > R;
  against(
    T , R , 40000 , 60000 , [ c ]( std::uint64_t x ) { return( x * c ); } ,
    5 );
  }
 FlatHashTable< std::uint64_t , int > E;  // empty, no places
 CHECK( E.empty() && E.capacity() == 0 && E.load() == 0.0 );
 CHECK( ! E.lookup( 0 ) && E.find( 7 ) == nullptr && ! E.contains( 7 ) );
 CHECK( ! E.remove( 7 ) && E.begin() == E.end() && E.size() == 0 );
 E.clear();
 E.reserve( 0 );
 CHECK( E.capacity() == 0 && E.deleted() == 0 );
 FlatHashTable< std::uint64_t , int > One( 1 );  // room for 1 pair
 CHECK( One.capacity() == 30 && One.insert( 5 , 50 ) && One.size() == 1 );
 CHECK( ! One.insert( 5 , 51 ) && One.lookup( 5 ) == 51 );
 *One.find( 5 ) = 52;
 CHECK( One.lookup( 5 ) == 52 && One.capacity() == 30 );
 for( std::size_t m : { 30 , 60 , 240 } ) {  // 7 / 8 of m, then one more
  FlatHashTable< std::uint64_t , int > G;
  for( std::uint64_t k = 0 ; k < m - m / 8 ; ++k )
   G.insert( k , 0 );
  CHECK( G.capacity() == m && G.size() == m - m / 8 );
  G.insert( m , 0 );
  CHECK( G.capacity() == 2 * m && G.size() == m - m / 8 + 1 );
  for( std::uint64_t k = 0 ; k <= m ; ++k )
   CHECK( G.contains( k ) == ( k < m - m / 8 || k == m ) );
  using Int = FlatHashTable< int , int >;
  CHECK( Int( m - m / 8 ).capacity() == m );
  CHECK( Int( m - m / 8 + 1 ).capacity() == 2 * m );
  }
 FlatHashTable< std::uint64_t , int , Same > S;  // one group, one tag
 for( std::uint64_t k = 0 ; k < 200 ; ++k )
  CHECK( S.insert( k , int( k ) ) );
 for( std::uint64_t k = 0 ; k < 200 ; ++k )
  CHECK( S.lookup( k ) == int( k ) );
 CHECK( ! S.contains( 200 ) );
 const std::size_t mS = S.capacity();
 for( std::uint64_t k = 0 ; k < 200 ; ++k )
  CHECK( S.remove( k ) );
 CHECK( S.empty() && S.deleted() > 0 && S.capacity() == mS );
 for( std::uint64_t k = 200 ; k < 300 ; ++k )
  CHECK( ! S.contains( k ) );
 for( std::uint64_t k = 0 ; k < 150 ; ++k )
  S.insert( k , 1 );  // reused
 CHECK( S.size() == 150 && S.capacity() == mS );
 for( std::uint64_t k = 0 ; k < 150 ; ++k )
  CHECK( S.lookup( k ) == 1 );
 {  // churn at a steady size near the bound: the
    // places counted recounted, few rebuilds
  FlatHashTable< std::uint64_t , std::uint64_t > C;
  std::unordered_map< std::uint64_t , std::uint64_t > R;
  std::mt19937_64 g( 7 );
  for( std::uint64_t k = 0 ; k < 1200 ; ++k ) {  // 1200 of 1920 places
   C.insert( k , k );
   R[ k ] = k;
   }
  const std::size_t m = C.capacity();
  CHECK( m == 1920 );
  std::vector< std::uint64_t > in( 1200 );
  for( std::uint64_t k = 0 ; k < 1200 ; ++k )
   in[ k ] = k;
  for( std::uint64_t t = 0 ; t < 100000 ; ++t ) {  // one out, one in
   const std::size_t i = g() % in.size();
   CHECK( C.remove( in[ i ] ) && R.erase( in[ i ] ) == 1 );
   in[ i ] = 1200 + t;
   CHECK( C.insert( in[ i ] , t ) );
   R[ in[ i ] ] = t;
   const std::size_t c = C.capacity();
   CHECK( C.size() + C.deleted() <= c - c / 8 );
   }
  CHECK( C.capacity() <= 2 * m && C.size() == R.size() );
  for( const auto & [ k , v ] : R )
   CHECK( C.lookup( k ) == v );
  for( const auto & [ k , v ] : C )
   CHECK( R.at( k ) == v );
  }
 {  // deleted places churned
  FlatHashTable< std::uint64_t , int , Same > D;
  for( int round = 0 ; round < 50 ; ++round ) {
   for( std::uint64_t k = 0 ; k < 20 ; ++k )
    D.insert( 100 * round + k , 0 );
   for( std::uint64_t k = 0 ; k < 20 ; ++k )
    D.remove( 100 * round + k );
   CHECK( ! D.contains( 100 * round ) && D.capacity() <= 60 );
   }
  CHECK( D.empty() );
  }
 {  // one fingerprint, 2 groups
  FlatHashTable< std::uint64_t , int , Raw > P( 1 );
  CHECK( P.capacity() == 30 );
  for( std::uint64_t j = 0 ; j < 15 ; ++j )  // group 0 full, all tag 5
   CHECK( P.insert( raw( 0 , 1 , j , 5 ) , int( j ) ) );
  CHECK( P.deleted() == 0 );
  for( std::uint64_t j = 0 ; j < 15 ; ++j )
   CHECK( P.lookup( raw( 0 , 1 , j , 5 ) ) == int( j ) );
  CHECK( ! P.contains( raw( 0 , 1 , 15 , 5 ) ) );
  CHECK( P.insert( raw( 0 , 1 , 15 , 5 ) , 15 ) );  // past group 0
  CHECK( P.lookup( raw( 0 , 1 , 15 , 5 ) ) == 15 );
  CHECK( ! P.contains( raw( 0 , 1 , 16 ,
			    5 ) ) );                           // the same bit
  CHECK( ! P.contains( raw( 0 , 1 , 16 , 5 | 0x700 ) ) );         // another
  CHECK( P.remove( raw( 0 , 1 , 3 , 5 ) ) && P.deleted() == 1 );  // under
  CHECK( P.lookup( raw( 0 , 1 , 15 ,
			5 ) ) == 15 );          // still past it
  CHECK( P.insert( raw( 0 , 1 , 20 , 0 ) , 20 ) );  // the hole, tag 1
  CHECK( P.deleted() == 0 && P.lookup( raw( 0 , 1 , 20 , 0 ) ) == 20 );
  CHECK( P.insert( raw( 0 , 1 , 21 , 1 ) , 21 ) );  // also tag 1
  CHECK( P.lookup( raw( 0 , 1 , 21 , 1 ) ) == 21 );
  CHECK( ! P.contains( raw( 0 , 1 , 22 , 0 ) ) );
  CHECK( ! P.contains( raw( 0 , 1 , 20 , 1 ) ) );
  CHECK( P.remove( raw( 0 , 1 , 21 , 1 ) ) && P.deleted() == 0 );
  std::vector< std::uint64_t > in;  // all of them out
  for( const auto & [ k , v ] : P )
   in.push_back( k );
  CHECK( in.size() == 16 );
  for( std::uint64_t k : in )
   CHECK( P.remove( k ) );
  CHECK( P.empty() && P.deleted() == 15 && P.capacity() == 30 );
  for( std::uint64_t j = 0 ; j < 12 ; ++j )  // group 1, 12 + 15 = 27
   P.insert( raw( 1 , 1 , j , 9 ) , 0 );
  CHECK( P.deleted() == 15 && P.capacity() == 30 );
  P.insert( raw( 1 , 1 , 12 , 9 ) , 0 );  // rebuilt, the same size
  CHECK( P.deleted() == 0 && P.capacity() == 30 && P.size() == 13 );
  CHECK( P.remove( raw( 1 , 1 , 0 , 9 ) ) && P.deleted() == 0 );  // none
  for( std::uint64_t j = 1 ; j < 13 ; ++j )
   CHECK( P.contains( raw( 1 , 1 , j , 9 ) ) );
  }
 if constexpr( sizeof( std::size_t ) == 8 ) {
  FlatHashTable< std::uint64_t , std::uint64_t , Raw > F;  // one tag
  std::unordered_map< std::uint64_t , std::uint64_t > R;
  against(
    F , R , 5000 , 30000 ,
    []( std::uint64_t x ) { return( ( x << 40 ) | 5 ); } ,
    3 );
  FlatHashTable< std::uint64_t , int , Raw > W( 100 );  // 8 groups
  CHECK( W.capacity() == 120 );
  for( std::uint64_t j = 0 ; j < 45 ;
       ++j )        // from the last group: 7 , 0
   W.insert( raw( 7 , 3 , j , j + 1 ) , int( j ) );  // and 2
  CHECK( W.size() == 45 && W.capacity() == 120 && W.deleted() == 0 );
  for( std::uint64_t j = 0 ; j < 45 ; ++j )
   CHECK( W.lookup( raw( 7 , 3 , j , j + 1 ) ) == int( j ) );
  CHECK( ( *W.begin() ).first >> 61 == 7 );  // place 0, wrapped
  CHECK( ( *W.begin() ).first == raw( 7 , 3 , 15 , 16 ) );
  for( std::uint64_t j = 0 ; j < 45 ; j += 2 )
   W.remove( raw( 7 , 3 , j , j + 1 ) );
  CHECK( W.deleted() == 8 + 7 );  // in the groups 7 and 0
  for( std::uint64_t j = 0 ; j < 45 ; ++j )
   CHECK( W.contains( raw( 7 , 3 , j , j + 1 ) ) == ( j % 2 == 1 ) );
  }
 {  // iterators and erase( it )
  FlatHashTable< std::uint64_t , int > I;
  for( std::uint64_t k = 0 ; k < 100 ; ++k )
   I.insert( k , int( k ) );
  auto it = I.begin();
  const std::uint64_t k0 = ( *it ).first;
  for( std::uint64_t k = 0 ; k < 100 ; ++k )
   if( k != k0 && k % 3 )
    I.remove( k );
  I.insert( k0 , -1 );  // there: no rebuild
  CHECK( ( *it ).first == k0 && ( *it ).second == -1 );
  for( auto e = I.begin() ; e != I.end() ; )
   if( ( *e ).first % 2 )
    e = I.erase( e );
   else
    ++e;
  for( std::uint64_t k = 0 ; k < 100 ; ++k )
   CHECK( I.contains( k ) == ( ( k == k0 || k % 3 == 0 ) && k % 2 == 0 ) );
  std::size_t n = 0;  // backwards, the same pairs
  for( auto e = I.end() ; e != I.begin() ; ) {
   --e;
   ++n;
   }
  CHECK( n == I.size() );
  for( auto e = I.begin() ; e != I.end() ; )
   e = I.erase( e );
  CHECK( I.empty() && I.begin() == I.end() );
  I.insert( 7 , 7 );  // reused
  CHECK( I.size() == 1 && I.lookup( 7 ) == 7 );
  }
 {  // a value of the table
  FlatHashTable< std::uint64_t , std::string > V;
  for( std::uint64_t k = 0 ; k < 27 ; ++k )
   V.insert( k , "a value long enough for the heap " + std::to_string( k ) );
  CHECK( V.capacity() == 30 );
  V.insert( 100 , *V.find( 3 ) );  // grows: copied first
  CHECK( V.capacity() == 60 && *V.find( 100 ) == *V.find( 3 ) );
  }
 {  // copies that throw
  using FT = FlatHashTable< std::uint64_t , Fussy >;
  FT T;
  for( std::uint64_t k = 0 ; k < 27 ; ++k )
   T.insert( k , Fussy( "value " + std::to_string( k ) ) );
  CHECK( T.capacity() == 30 && Fussy::count == 27 );
  for( long b : { 0L , 5L } ) {  // the new pair, an old one
   Fussy::budget = b;
   CHECK_THROWS( T.insert( 99 , Fussy( "new" ) ) , std::runtime_error );
   Fussy::budget = -1;
   CHECK( T.size() == 27 && T.capacity() == 30 && ! T.contains( 99 ) );
   CHECK( Fussy::count == 27 );
   for( std::uint64_t k = 0 ; k < 27 ; ++k )
    CHECK( T.find( k )->s == "value " + std::to_string( k ) );
   }
  Fussy::budget = 7;  // the copy of the table
  CHECK_THROWS( FT( T ) , std::runtime_error );
  Fussy::budget = -1;
  CHECK( Fussy::count == 27 );
  }
 CHECK( Fussy::count == 0 );
 {                                        // the walk of the groups
  FlatHashTable< std::uint64_t , int > N;  // no places, then no pairs
  CHECK( walk( N ).empty() && N.begin() == N.end() );
  N.reserve( 100 );
  CHECK( walk( N ).empty() && N.cbegin() == N.cend() );
  N.insert( 1 , 1 );
  N.clear();
  CHECK( walk( N ).empty() && N.capacity() > 0 );
  FlatHashTable< std::uint64_t , int > M( std::move( N ) );  // moved
  CHECK( walk( N ).empty() && walk( M ).empty() );
  }
 if constexpr( sizeof( std::size_t ) == 8 ) {
  FlatHashTable< std::uint64_t , int , Raw > W( 100 );  // 8 groups
  CHECK( W.capacity() == 120 );
  W.insert( raw( 7 , 3 , 0 , 1 ) , 0 );  // the last group alone
  CHECK( walk( W ) == std::vector< std::uint64_t >{ raw( 7 , 3 , 0 , 1 ) } );
  CHECK( W.erase( W.begin() ) == W.end() && W.empty() );
  W.insert( raw( 0 , 3 , 0 , 1 ) , 0 );  // the first group alone
  CHECK( walk( W ).size() == 1 );
  CHECK( ( *--W.end() ).first == raw( 0 , 3 , 0 , 1 ) );
  W.remove( raw( 0 , 3 , 0 , 1 ) );
  for( std::uint64_t j = 0 ; j < 15 ; ++j )  // groups 2 and 7 full
   for( std::uint64_t g : { 2 , 7 } )
    W.insert( raw( g , 3 , j , j + 1 ) , int( j ) );
  CHECK( W.capacity() == 120 && walk( W ).size() == 30 );
  auto it = W.begin();  // place 0 of group 2
  CHECK( ( *it ).first == raw( 2 , 3 , 0 , 1 ) );
  W.remove( raw( 2 , 3 , 1 , 2 ) );    // the next place, skipped
  W.remove( raw( 2 , 3 , 14 , 15 ) );  // the last of the group
  CHECK( ( *++it ).first == raw( 2 , 3 , 2 , 3 ) );
  for( int s = 0 ; s < 11 ; ++s )
   ++it;
  CHECK( ( *it ).first == raw( 2 , 3 , 13 , 14 ) );
  CHECK( ( *++it ).first == raw( 7 , 3 , 0 , 1 ) );  // groups 3 to 6
  CHECK( ( *--it ).first == raw( 2 , 3 , 13 , 14 ) );
  auto last = W.end();  // the last place full
  CHECK( ( *--last ).first == raw( 7 , 3 , 14 , 15 ) );
  CHECK( ++last == W.end() && walk( W ).size() == 28 );
  for( auto e = W.end() ; e != W.begin() ; )  // erase backwards
   e = W.erase( --e );
  CHECK( W.empty() && W.begin() == W.end() && W.capacity() == 120 );
  }
 {  // one group, overflowing
  FlatHashTable< std::uint64_t , int , Same > S;
  std::set< std::uint64_t > in;
  for( std::uint64_t k = 0 ; k < 100 ; ++k ) {
   S.insert( k , 0 );
   in.insert( k );
   const auto w = walk( S );  // across every rebuild
   CHECK( std::set< std::uint64_t >( w.begin() , w.end() ) == in );
   }
  for( std::uint64_t k = 0 ; k < 100 ; k += 3 ) {
   S.remove( k );
   in.erase( k );
   }
  const auto w = walk( S );
  CHECK( std::set< std::uint64_t >( w.begin() , w.end() ) == in );
  auto & same = S;  // self-move
  S = std::move( same );
  CHECK( S.size() == in.size() && walk( S ).size() == in.size() );
  }
 {  // strings, copies, moves
  FlatHashTable< std::string , Alive > A;
  std::unordered_map< std::string , std::string > R;
  std::mt19937 g( 4 );
  for( int op = 0 ; op < 20000 ; ++op ) {
   const std::string k = "key-of-some-length-" + std::to_string( g() % 900 );
   if( g() % 3 ) {
    A.insert( k , Alive( "value-" + std::to_string( op ) ) );
    R[ k ] = "value-" + std::to_string( op );
    }
   else
    CHECK( A.remove( k ) == ( R.erase( k ) == 1 ) );
   }
  CHECK( A.size() == R.size() && Alive::count == long( A.size() ) );
  FlatHashTable< std::string , Alive > B( A ) , C;  // copy
  CHECK( B.size() == A.size() && Alive::count == 2 * long( A.size() ) );
  CHECK( B.deleted() == A.deleted() && B.capacity() == A.capacity() );
  for( const auto & [ k , v ] : R )
   CHECK( B.find( k )->s == v );
  C = std::move( B );
  CHECK( B.empty() && B.capacity() == 0 && C.size() == A.size() );
  B.insert( "again" , Alive( "x" ) );  // a moved-from table works
  CHECK( B.lookup( "again" )->s == "x" );
  const auto & same = C;  // self-assignment
  C = same;
  A.clear();
  CHECK( A.empty() && Alive::count == long( C.size() ) + 1 );
  CHECK( A.deleted() == 0 && ! A.contains( R.begin()->first ) );
  A.insert( "after clear" , Alive( "y" ) );
  CHECK( A.size() == 1 && A.lookup( "after clear" )->s == "y" );
  FlatHashTable< std::string , Alive > M( std::move( C ) );
  CHECK( C.empty() && M.size() == R.size() );
  }
 CHECK( Alive::count == 0 );  // nothing leaked
 }

// the operations of the standard library on the table with control bytes,
// against std::unordered_map: operator[], insert_or_assign(), emplace(),
// erase() and count() of a key, erase_if(), merge() of two tables with
// common keys and of a table with itself, rehash() up, of the same size,
// down to the fewest groups and to no places, the load factors, a rehash()
// past max_size(); and the searches by keys of another type, std::string_view
// and C strings, of a table of std::string with a transparent hash and
// equality, which change the value found in place
ADS_TEST( "flat-hash-table-std" )
{
 FlatHashTable< std::uint64_t , std::uint64_t > T;
 std::unordered_map< std::uint64_t , std::uint64_t > R;
 const auto same = [ & ]( void ) {
  CHECK( T.size() == R.size() );
  for( const auto & [ k , v ] : R )
   CHECK( T.contains( k ) && ( *T.find( k ) == v ) );
  };
 for( std::uint64_t i = 0 ; i < 3000 ; ++i ) {
  T[ i ] += i;
  R[ i ] += i;
  }
 for( std::uint64_t i = 0 ; i < 4000 ; i += 3 ) {
  const auto [ v , fresh ] = T.insert_or_assign( i , 2 * i );
  CHECK( ( fresh == R.insert_or_assign( i , 2 * i ).second ) &&
	 ( *v == 2 * i ) );
  }
 CHECK( T.emplace( 5000 , 1 ).second && ! T.emplace( 5000 , 2 ).second &&
	( *T.find( 5000 ) == 1 ) );
 R.emplace( 5000 , 1 );
 CHECK( ( T.erase( std::uint64_t( 7 ) ) == 1 ) &&
	( T.erase( std::uint64_t( 7 ) ) == 0 ) && ( T.count( 7 ) == 0 ) &&
	( T.count( 8 ) == 1 ) );
 R.erase( 7 );
 const auto odd = []( const auto & r ) { return( r.first % 2 == 1 ); };
 CHECK( erase_if( T , odd ) == std::erase_if( R , odd ) );
 same();
 // the keys of S not in T move to T, the others stay in S
 FlatHashTable< std::uint64_t , std::uint64_t > S;
 std::size_t common = 0;
 for( std::uint64_t i = 0 ; i < 2000 ; ++i ) {
  S.insert( 3 * i , 7 );
  common += T.contains( 3 * i ) ? 1 : 0;
  }
 const std::size_t n = T.size();
 T.merge( S );
 CHECK( ( T.size() == n + 2000 - common ) && ( S.size() == common ) );
 S.forEach( [ & ]( std::uint64_t k , std::uint64_t v ) {
  CHECK( ( v == 7 ) && ( *T.find( k ) == R.at( k ) ) );
  } );
 for( std::uint64_t i = 0 ; i < 2000 ; ++i )
  R.try_emplace( 3 * i , 7 );
 same();
 T.merge( T );
 same();
 const std::size_t c = T.capacity();
 T.rehash( 4 * c );
 CHECK( ( T.capacity() >= 4 * c ) && ( T.bucket_count() == T.capacity() ) );
 same();
 T.rehash( T.capacity() );
 same();
 T.rehash( 0 );
 CHECK( ( T.capacity() <= c ) && ( T.load_factor() <= T.max_load_factor() ) &&
	( T.deleted() == 0 ) );
 same();
 T.max_load_factor( 0.5f );
 CHECK( T.max_load_factor() == 0.875f );
 CHECK_THROWS( T.rehash( std::numeric_limits< std::size_t >::max() ) ,
	       std::length_error );
 same();
 T.clear();
 T.rehash( 0 );
 CHECK( ( T.capacity() == 0 ) && ( T.begin() == T.end() ) );
 T[ 1 ] = 2;
 CHECK( ( T.size() == 1 ) && ( *T.find( 1 ) == 2 ) );
 // the searches by another type of key
 using W = FlatHashTable< std::string , int , DefaultHash< std::string > ,
			  std::equal_to<> >;
 static_assert( W::TRANSPARENT && ! decltype( T )::TRANSPARENT );
 W w;
 const std::string b( 40 , 'b' );
 w.insert( "alpha" , 1 );
 w[ b ] = 2;
 const std::string_view a = "alpha";
 CHECK( w.contains( a ) && ( *w.find( a ) == 1 ) &&
	( w.count( "alpha" ) == 1 ) &&
	( w.lookup( std::string_view( b ) ) == 2 ) );
 CHECK( ! w.contains( std::string_view( "beta" ) ) &&
	( w.count( "beta" ) == 0 ) && ! w.lookup( "beta" ) &&
	( std::as_const( w ).find( "beta" ) == nullptr ) );
 *w.find( a ) = 3;
 CHECK( w.lookup( std::string( "alpha" ) ) == 3 );
 }

// the arena: the addresses never change across many blocks, the objects
// are built from the arguments and destroyed with the arena; the edge
// cases: no object, blocks of one object, the last block exactly full, and
// a constructor that throws when a new block was just taken
struct Counted
{
 static int alive;
 int v;
 explicit Counted( int x ) : v( x ) {
  if( x < 0 )
   throw( std::invalid_argument( "negative" ) );
  ++alive;
  }
 ~Counted() { --alive; }
 };
int Counted::alive = 0;

ADS_TEST( "arena" )
{
 CHECK_THROWS( Arena< int >( 0 ) , contract_violation );
 {
  Arena< Counted > A( 7 );
  std::vector< Counted * > P;
  for( int i = 0 ; i < 100 ; ++i )
   P.push_back( A.make( i ) );
  for( int i = 0 ; i < 100 ; ++i )
   CHECK( P[ i ]->v == i );
  CHECK( A.size() == 100 && Counted::alive == 100 );
  CHECK( A.bytes() == 15 * 7 * sizeof( Counted ) );
  CHECK( A.reservedBytes() == A.bytes() );
  CHECK( A.usedBytes() == 100 * sizeof( Counted ) );
  for( int i = 1 ; i < 7 ; ++i )
   CHECK( P[ i ] == P[ i - 1 ] + 1 );
  }
 CHECK( Counted::alive == 0 );
 {
  Arena< Counted > E( 1 );  // nothing made
  CHECK( E.size() == 0 && E.bytes() == 0 && E.begin() == E.end() );
  Arena< Counted > O( 1 );  // a block per object
  for( int i = 0 ; i < 3 ; ++i )
   O.make( i );
  CHECK( O.bytes() == 3 * sizeof( Counted ) && Counted::alive == 3 );
  Arena< Counted > F( 4 );  // two blocks, both full
  for( int i = 0 ; i < 8 ; ++i )
   F.make( i );
  CHECK( F.bytes() == 8 * sizeof( Counted ) && Counted::alive == 11 );
  Arena< Counted > T( 2 );
  T.make( 0 );
  T.make( 1 );  // the block is full
  CHECK_THROWS( T.make( -1 ) , std::invalid_argument );
  CHECK( T.size() == 2 && Counted::alive == 13 );
  CHECK( T.make( 2 )->v == 2 && T.size() == 3 &&
	 T.bytes() == 4 * sizeof( Counted ) &&
	 T.usedBytes() == 3 * sizeof( Counted ) );  // the new block is used
  CHECK( T.begin()[ 2 ].v == 2 );
  }
 CHECK( Counted::alive == 0 );
 }

// the iterators of the arena stay valid across the appends of blocks,
// which move the array of the vector of the blocks: an iterator taken on
// the first object, and a constant one, read every object made after them
ADS_TEST( "arena-iterators" )
{
 Arena< int > A( 1 );  // a block per object
 A.make( 7 );
 const auto it = A.begin();
 const Arena< int > & C = A;
 const auto ct = C.cbegin();
 for( int i = 1 ; i < 1000 ; ++i )
  A.make( i );  // the vector reallocates
 CHECK( *it == 7 && *ct == 7 && A.end() - it == 1000 );
 bool same = true;
 for( int i = 1 ; i < 1000 ; ++i )
  same = same && ( it[ i ] == i );
 CHECK( same && ( ct + 999 )[ 0 ] == 999 );
 }

// adopt() leaves the pool with the larger of the two limits of the blocks,
// whether it had blocks (a chain hung) or not (a swap), and the other pool
// with its own: the bytes of the blocks made after it against those of
// pools that never adopted
ADS_TEST( "pool-adopt" )
{
 const auto bytes = []( std::size_t limit , int k ) {
  ObjectPool< long > r( limit );
  for( int i = 0 ; i < k ; ++i )
   r.make( i );
  return( r.bytes() );
  };
 ObjectPool< long > a( 1000 ) , b( 1 );
 b.make( 0 );
 a.adopt( b );  // a has no block: a swap
 for( int i = 1 ; i < 100 ; ++i )
  a.make( i );
 CHECK( a.size() == 100 && a.bytes() == bytes( 1000 , 100 ) );
 CHECK( b.size() == 0 && b.bytes() == 0 );
 for( int i = 0 ; i < 3 ; ++i )
  b.make( i );  // b keeps the limit 1
 CHECK( b.bytes() == bytes( 1 , 3 ) );
 ObjectPool< long > c( 1 ) , d( 1000 );
 c.make( 0 );
 d.make( 0 );
 c.adopt( d );  // c has blocks: a chain
 for( int i = 2 ; i < 100 ; ++i )
  c.make( i );
 CHECK( c.size() == 100 && c.bytes() == bytes( 1000 , 99 ) + bytes( 1 , 1 ) );
 for( int i = 0 ; i < 3 ; ++i )
  d.make( i );  // d keeps the limit 1000
 CHECK( d.bytes() == bytes( 1000 , 3 ) );
 }

// the pool: the slot freed last is the next one made, the blocks double up
// to their limit and the objects keep their addresses across them, a long
// random sequence of make() and free() against the set of the objects
// alive; the edge cases: no object, blocks of one slot, a constructor that
// throws (its slot stays free), an aggregate built from its fields, the
// pools moved and swapped with their objects, and free() of nil
ADS_TEST( "pool" )
{
 CHECK_THROWS( ObjectPool< int >( 0 ) , contract_violation );
 {
  const std::size_t z = std::max( sizeof( Counted ) , sizeof( void * ) );
  const std::size_t h = ( 2 * sizeof( void * ) + z - 1 ) / z;  // header
  const auto at = []( const Counted * x ) {  // the address of a slot
   return( reinterpret_cast< std::uintptr_t >( x ) );
   };
  ObjectPool< Counted > A( 64 );
  std::vector< Counted * > P;
  for( int i = 0 ; i < 100 ; ++i )
   P.push_back( A.make( i ) );
  for( int i = 0 ; i < 100 ; ++i )
   CHECK( P[ i ]->v == i );
  for( int i = 64 ; i < 100 ; ++i )  // blocks of 1, 2, ..., 64
   CHECK( at( P[ i ] ) == at( P[ i - 1 ] ) + z );
  CHECK( A.size() == 100 && Counted::alive == 100 );
  CHECK( A.bytes() == ( 127 + 7 * h ) * z );
  A.free( P[ 7 ] );
  A.free( P[ 3 ] );
  CHECK( A.size() == 98 && Counted::alive == 98 );
  CHECK( A.make( 1000 ) == P[ 3 ] && A.make( 1001 ) == P[ 7 ] );
  CHECK( P[ 3 ]->v == 1000 && P[ 7 ]->v == 1001 && P[ 8 ]->v == 8 );
  CHECK_THROWS( A.make( -1 ) , std::invalid_argument );
  CHECK( A.size() == 100 );  // the slot of the throw first
  CHECK( at( A.make( 5 ) ) == at( P[ 99 ] ) + z );
  CHECK( at( A.make( 6 ) ) == at( P[ 99 ] ) + 2 * z );
  for( Counted * x : P )
   A.free( x );
  CHECK( A.size() == 2 && Counted::alive == 2 );
  ObjectPool< Counted > B( std::move( A ) );  // the objects stay
  CHECK( A.size() == 0 && A.bytes() == 0 && B.size() == 2 );
  ObjectPool< Counted > C( 1 );  // a block per slot
  Counted * c = C.make( 9 );
  C.swap( B );
  CHECK( B.size() == 1 && C.size() == 2 && B.bytes() == ( 1 + h ) * z );
  B.free( c );
  CHECK( Counted::alive == 2 );
  A = std::move( C );
  CHECK( A.size() == 2 && C.size() == 0 );
  CHECK( A.make( 3 )->v == 3 && Counted::alive == 3 );
  CHECK_THROWS( A.free( nullptr ) , contract_violation );
  ObjectPool< Counted > E;  // nothing made
  CHECK( E.size() == 0 && E.bytes() == 0 );
  for( Counted * x = A.make( 4 ) ; x ; x = nullptr )
   A.free( x );
  }
 CHECK( Counted::alive == 3 );  // the pool destroys none
 Counted::alive = 0;

 struct Cell
 {
  long v;
  Cell * next;
  };  // an aggregate
 ObjectPool< Cell > L;
 Cell * h = nullptr;
 for( long i = 0 ; i < 5 ; ++i )
  h = L.make( i , h );
 long t = 0;
 for( Cell * c = h ; c ; c = c->next )
  t = 10 * t + c->v;
 CHECK( t == 43210 && L.size() == 5 );

 std::mt19937 g( 5 );
 ObjectPool< std::string > S( 100 );
 std::vector< std::string * > in;
 std::multiset< std::string > M;
 for( int op = 0 ; op < 20000 ; ++op )
  if( in.empty() || ( g() % 5 < 3 ) ) {
   const std::string x( 20 + g() % 10 , char( 'a' + g() % 26 ) );
   in.push_back( S.make( x ) );
   M.insert( x );
   }
  else {
   const std::size_t i = g() % in.size();
   M.erase( M.find( *in[ i ] ) );
   S.free( in[ i ] );
   in[ i ] = in.back();
   in.pop_back();
   }
 CHECK( S.size() == in.size() && S.size() == M.size() );
 std::multiset< std::string > N;
 for( auto * x : in )
  N.insert( *x );
 CHECK( N == M );
 for( auto * x : in )
  S.free( x );
 CHECK( S.size() == 0 );
 }

// the allocator on huge pages: a small request from std::allocator, a
// large one aligned to a huge page and wholly writable, the sizes just
// below and at one huge page, a vector that grows across the threshold
// with its items kept, the allocators equal across types, and a request
// too large for the address space
ADS_TEST( "huge-page-allocator" )
{
 using H = HugePageAllocator< long >;
 constexpr std::size_t P = H::PAGE / sizeof( long );
 H a;
 for( std::size_t n : { std::size_t( 1 ) , P - 1 , P , P + 1 , 3 * P } ) {
  long * p = a.allocate( n );
  if( n >= P )
   CHECK( reinterpret_cast< std::uintptr_t >( p ) % H::PAGE == 0 );
  for( std::size_t i = 0 ; i < n ; ++i )
   p[ i ] = long( i );
  CHECK( p[ n - 1 ] == long( n - 1 ) && p[ 0 ] == 0 );
  a.deallocate( p , n );
  }
 std::vector< long , H > V;
 for( long i = 0 ; i < long( 2 * P ) ; ++i )
  V.push_back( i );
 bool kept = true;
 for( long i = 0 ; i < long( V.size() ) ; ++i )
  kept = kept && V[ i ] == i;
 CHECK( kept && V.size() == 2 * P );
 CHECK( H() == HugePageAllocator< char >() );
 CHECK_THROWS(
   ( void )a.allocate( std::numeric_limits< std::size_t >::max() / 4 ) ,
   std::bad_array_new_length );
 }

// the hashing with random tables: the first word of SplitMix64 from 0,
// a bijection on many inputs, the places of the Fibonacci hashing within
// the table, the update of a Zobrist hash equal to the hash computed again,
// and the tabulation spreading consecutive keys; the edge cases: the
// places of 0 and of b = 1 and 64, b out of [ 1 , 64 ], a Zobrist table of
// one feature with one value, an update that does not change the value,
// and every precondition of the Zobrist table
ADS_TEST( "random-hashing" )
{
 SplitMix64 g( 0 );
 CHECK( g() == 0xe220a8397b1dcdafULL );
 std::unordered_set< std::uint64_t > S;
 for( std::uint64_t x = 0 ; x < 100000 ; ++x )
  S.insert( splitmix64( x ) );
 CHECK( S.size() == 100000 );
 for( int b : { 1 , 10 , 63 } )
  for( std::uint64_t h : { 0ULL , 12345ULL , ~0ULL } )
   CHECK( fibonacciPlace( h , b ) < ( 1ULL << b ) );
 CHECK( fibonacciPlace( ~0ULL , 64 ) != 0 );
 CHECK_THROWS( ( void )fibonacciPlace( 1 , 0 ) , contract_violation );
 ZobristTable Z( 9 , 9 , 7 );
 std::vector< int > B = { 1 , 2 , 3 , 4 , 5 , 6 , 7 , 8 , 0 };
 std::uint64_t h = Z.hash( B );
 h = Z.update( h , 7 , 8 , 0 );  // the hole moves left
 h = Z.update( h , 8 , 0 , 8 );
 std::swap( B[ 7 ] , B[ 8 ] );
 CHECK( h == Z.hash( B ) );
 CHECK_THROWS( ( void )Z( 9 , 0 ) , contract_violation );
 CHECK_THROWS( ( void )Z( 0 , 9 ) , contract_violation );
 CHECK( Z.update( h , 3 , 4 , 4 ) == h );  // a == b, no change
 CHECK_THROWS( ( void )Z.update( h , 3 , 9 , 0 ) , contract_violation );
 CHECK_THROWS( ( void )Z.update( h , 9 , 0 , 1 ) , contract_violation );
 CHECK_THROWS( ( void )Z.hash( std::vector< int >( 8 , 0 ) ) ,
	       contract_violation );
 CHECK_THROWS( ZobristTable( 0 , 1 ) , contract_violation );
 CHECK_THROWS( ZobristTable( 1 , 0 ) , contract_violation );
 ZobristTable Z1( 1 , 1 );
 CHECK( Z1.hash( std::vector< int >( { 0 } ) ) == Z1( 0 , 0 ) );
 CHECK( ZobristTable( 1 , 1 , 2 )( 0 , 0 ) != Z1( 0 , 0 ) );
 for( int b : { 1 , 32 , 64 } )
  CHECK( fibonacciPlace( 0 , b ) == 0 );
 CHECK( fibonacciPlace( 1 , 64 ) == 0x9e3779b97f4a7c15ULL );
 CHECK( fibonacciPlace( 1 , 1 ) == 1 && fibonacciPlace( 2 , 1 ) == 0 );
 CHECK_THROWS( ( void )fibonacciPlace( 1 , 65 ) , contract_violation );
 CHECK_THROWS( ( void )fibonacciPlace( 1 , -1 ) , contract_violation );
 SplitMix64 g2( 0 );
 ( void )g2();
 CHECK( g2() == splitmix64( 0x9e3779b97f4a7c15ULL ) );  // the 2nd word
 TabulationHash T( 3 );
 std::unordered_set< std::uint64_t > U;
 std::vector< int > top( 16 , 0 );
 for( std::uint64_t x = 0 ; x < 4096 ; ++x ) {
  U.insert( T( x ) );
  ++top[ T( x ) >> 60 ];
  }
 CHECK( U.size() == 4096 );
 for( int c : top )
  CHECK( c > 128 && c < 384 );                 // about 256 each
 CHECK( T( 0 ) == TabulationHash( 3 )( 0 ) );  // the same seed
 CHECK( T( 0 ) != TabulationHash( 4 )( 0 ) && T( 0 ) != T( ~0ULL ) );
 // the keys below 2^32 skip the 4 high bytes with the same hash: in the
 // simple tabulation two keys with disjoint bytes have
 // T( x | y ) = T( x ) ^ T( y ) ^ T( 0 ), across the two paths too
 for( const std::uint64_t x :
      { 0ULL , 1ULL , 0xFFULL , 0x12345678ULL , 0xFFFFFFFFULL } )
  for( const std::uint64_t y :
       { 0x100000000ULL , 0xAB00000000ULL , 0xFF00000000000000ULL ,
	 0xFFFFFFFF00000000ULL } )
   CHECK( T( x | y ) == ( T( x ) ^ T( y ) ^ T( 0 ) ) );
 CHECK( T( 0xFFFFFFFFULL ) != T( 0x1FFFFFFFFULL ) );
 }

// one producer and one consumer on real threads: the items in order, none
// lost, through a queue much smaller than their number; the edge cases:
// the capacities 0, 1 and not a power of 2, the least capacity 2, full
// and empty in turn, and the wrap-around of the indices on one thread
ADS_TEST( "spsc-queue" )
{
 CHECK_THROWS( SPSCQueue< int >( 3 ) , contract_violation );
 CHECK_THROWS( SPSCQueue< int >( 0 ) , contract_violation );
 CHECK_THROWS( SPSCQueue< int >( 1 ) , contract_violation );
 SPSCQueue< int > Q( 64 );
 CHECK( ! Q.pop() && Q.capacity() == 64 );
 const int n = 200000;
 std::thread producer( [ & ] {
  for( int i = 0 ; i < n ; )
   if( Q.push( i ) )
    ++i;
  } );
 long long sum = 0;
 bool ordered = true;
 for( int next = 0 ; next < n ; )
  if( auto v = Q.pop() ) {
   ordered = ordered && ( *v == next );
   sum += *v;
   ++next;
   }
 producer.join();
 CHECK( ordered && sum == ( long long )( n ) * ( n - 1 ) / 2 &&
	Q.size() == 0 );
 SPSCQueue< int > F( 2 );
 CHECK( F.push( 1 ) && F.push( 2 ) && ! F.push( 3 ) && F.size() == 2 );
 CHECK( F.pop() == 1 && F.push( 3 ) && ! F.push( 4 ) );  // one freed
 CHECK( F.pop() == 2 && F.pop() == 3 && ! F.pop() && F.size() == 0 );
 SPSCQueue< int > W( 4 );  // many laps of 4 places
 int in = 0 , out = 0;
 for( int lap = 0 ; lap < 1000 ; ++lap ) {
  while( W.push( in ) )
   ++in;
  CHECK( W.size() == 4 );
  for( int k = 0 ; k < 1 + lap % 4 ; ++k )
   CHECK( W.pop() == out++ );
  }
 while( auto v = W.pop() )
  CHECK( *v == out++ );
 CHECK( out == in && W.size() == 0 );
 }

// four producers and one consumer on real threads: every message taken
// once, those of each producer in the order of sending; on one thread, the
// messages in the order of sending, one message alone, and a take after
// all was taken
ADS_TEST( "mpsc-inbox" )
{
 MPSCInbox< std::pair< int , int > > I;
 CHECK( I.empty() && I.take().empty() );
 const int p = 4 , n = 20000;
 std::vector< std::thread > T;
 for( int k = 0 ; k < p ; ++k )
  T.emplace_back( [ & , k ] {
   for( int i = 0 ; i < n ; ++i )
    I.push( { k , i } );
   } );
 std::vector< int > next( p , 0 );
 bool ordered = true;
 for( int got = 0 ; got < p * n ; )
  for( auto [ k , i ] : I.take() ) {
   ordered = ordered && ( i == next[ k ] );
   ++next[ k ];
   ++got;
   }
 for( auto & t : T )
  t.join();
 CHECK( ordered && I.empty() );
 for( int k = 0 ; k < p ; ++k )
  CHECK( next[ k ] == n );
 MPSCInbox< int > S;
 S.push( 7 );
 CHECK( ! S.empty() && S.take() == std::vector< int >( { 7 } ) );
 for( int x : { 1 , 2 , 3 } )
  S.push( x );
 CHECK( S.take() == std::vector< int >( { 1 , 2 , 3 } ) );
 CHECK( S.empty() && S.take().empty() );
 MPSCInbox< int > L;  // freed if never taken
 L.push( 1 );
 L.push( 2 );
 }

/// a hash equal for every key: at most 8 keys fit in their two buckets
struct SameHash
{
 using is_avalanching = void;
 std::uint64_t operator()( std::uint64_t ) const {
  return( 0x9E3779B97F4A7C15ULL );
  }
 };

/// a hash with the same tag for every key and the key in the top bits
struct SameTag
{
 using is_avalanching = void;
 std::uint64_t operator()( std::uint64_t k ) const { return( k << 56 ); }
 };

// the concurrent cuckoo table on one thread, against std::unordered_map:
// random operations from an empty table, which grows many times; the empty
// table and one key, a duplicate that keeps its value, insertOrAssign,
// update, reserve and clear; keys whose hashes are all equal, 8 of which
// fit in their buckets and the others in the stash; keys with the same
// tag; a hash that is not avalanching; strings
ADS_TEST( "concurrent-cuckoo" )
{
 {
  ConcurrentCuckooTable< std::uint64_t , std::uint64_t > T;
  CHECK( T.empty() && T.size() == 0 && T.capacity() == 8 );
  CHECK( ! T.find( 1 ) && ! T.contains( 1 ) && ! T.erase( 1 ) );
  CHECK( ! T.update( 1 , []( std::uint64_t & v ) { ++v; } ) );
  CHECK( T.insert( 1 , 10 ) && ! T.insert( 1 , 11 ) && T.find( 1 ) == 10u );
  CHECK( ! T.insertOrAssign( 1 , 12 ) && T.find( 1 ) == 12u );
  CHECK( T.update( 1 , []( std::uint64_t & v ) { ++v; } ) );
  CHECK( T.find( 1 ) == 13u && T.size() == 1 && T.consistent() );
  CHECK( T.erase( 1 ) && ! T.contains( 1 ) && T.empty() );
  CHECK( T.insertOrAssign( 2 , 20 ) && T.size() == 1 );
  T.reserve( 1000 );
  CHECK( T.capacity() >= 1000 && T.find( 2 ) == 20u && T.consistent() );
  const std::size_t cap = T.capacity();
  T.reserve( 10 );  // no shrinking
  CHECK( T.capacity() == cap );
  T.clear();
  CHECK( T.empty() && T.capacity() == cap && ! T.contains( 2 ) &&
	 T.consistent() );
  }
 {
  ConcurrentCuckooTable< std::uint64_t , std::uint64_t > T;
  std::unordered_map< std::uint64_t , std::uint64_t > R;
  std::mt19937_64 g( 41 );
  for( int s = 0 ; s < 200000 ; ++s ) {
   const std::uint64_t k = g() % 60000 , v = g();
   switch( g() % 6 ) {
    case( 0 ):
    case( 1 ):
     CHECK( T.insert( k , v ) == R.insert( { k , v } ).second );
     break;
    case( 2 ):
     CHECK( T.insertOrAssign( k , v ) == R.insert_or_assign( k , v ).second );
     break;
    case( 3 ):
     CHECK( T.erase( k ) == ( R.erase( k ) == 1 ) );
     break;
    case( 4 ): {
     const bool in = R.count( k );
     if( in )
      R[ k ] ^= v;
     CHECK( T.update( k , [ v ]( std::uint64_t & x ) { x ^= v; } ) == in );
     break;
     }
    default: {
     const auto it = R.find( k );
     const auto o = T.find( k );
     CHECK( o.has_value() == ( it != R.end() ) );
     if( o )
      CHECK( *o == it->second );
     }
    }
   CHECK( T.size() == R.size() );
   if( s % 20000 == 0 )
    CHECK( T.consistent() );
   }
  CHECK( T.consistent() && T.rehashes() > 8 );
  std::size_t n = 0;
  T.forEach( [ & ]( const std::uint64_t & k , std::uint64_t & v ) {
   n += ( R.at( k ) == v );
   ++v;
   } );
  CHECK( n == R.size() );
  const auto & C = T;
  n = 0;
  C.forEach( [ & ]( const std::uint64_t & k , const std::uint64_t & v ) {
   n += ( R.at( k ) + 1 == v );
   } );
  CHECK( n == R.size() );
  }
 {  // all hashes equal
  ConcurrentCuckooTable< std::uint64_t , int , SameHash > T;
  for( std::uint64_t k = 0 ; k < 8 ; ++k )
   CHECK( T.insert( k , int( k ) ) );
  CHECK( T.size() == 8 && T.consistent() && T.stashed() == 0 );
  CHECK( T.insert( 8 , 8 ) && T.stashed() == 1 && T.capacity() <= 512 );
  CHECK( T.size() == 9 && T.consistent() && T.contains( 8 ) );
  for( std::uint64_t k = 0 ; k < 9 ; ++k )
   CHECK( T.find( k ) == int( k ) );
  CHECK( T.erase( 3 ) && T.erase( 8 ) && T.insert( 8 , 8 ) && T.consistent() );
  CHECK( T.size() == 8 && ! T.contains( 3 ) );
  }
 {  // all tags equal
  ConcurrentCuckooTable< std::uint64_t , int , SameTag > T;
  for( std::uint64_t k = 0 ; k < 256 ; ++k )
   CHECK( T.insert( k , int( k ) ) );
  CHECK( T.size() == 256 && T.consistent() );
  for( std::uint64_t k = 0 ; k < 256 ; ++k )
   CHECK( T.find( k ) == int( k ) );
  }
 {  // a plain hash, mixed
  ConcurrentCuckooTable< std::uint64_t , int , std::hash< std::uint64_t > > T(
    100 );
  const std::size_t cap = T.capacity();
  // the low half of the bits of a std::size_t 0, all that std::hash gives
  for( std::uint64_t k = 0 ; k < 100 ; ++k )
   CHECK( T.insert( k << ( 4 * sizeof( std::size_t ) ) , int( k ) ) );
  CHECK( T.capacity() == cap && T.rehashes() == 0 && T.consistent() );
  }
 {  // strings
  ConcurrentCuckooTable< std::string , int > T;
  std::unordered_map< std::string , int > R;
  std::mt19937 g( 43 );
  for( int s = 0 ; s < 40000 ; ++s ) {
   const std::string k( 1 + g() % 24 , char( 'a' + g() % 4 ) );
   const std::string key = k + std::to_string( g() % 3000 );
   if( g() % 3 )
    CHECK( T.insertOrAssign( key , s ) == R.insert_or_assign( key ,
							      s ).second );
   else
    CHECK( T.erase( key ) == ( R.erase( key ) == 1 ) );
   CHECK( T.size() == R.size() );
   }
  CHECK( T.consistent() );
  for( const auto & [ k , v ] : R )
   CHECK( T.find( k ) == v );
  }
 }

// the concurrent cuckoo table on real threads: 2, 4 and 8 threads insert
// disjoint keys into a table of capacity 0, which doubles under them, while
// a reader looks keys up and another reserves room, takes the size and
// visits the table; then 4 threads insert, assign, update, remove and find
// their own keys, each keeping the set it expects, and read the keys of
// the others, whose values must be ones written for that key, and at the
// end the table holds the union of the expected sets, each key in one of
// its buckets; last, values that are strings, read under the locks,
// inserted and removed by 4 threads while a reader checks them
ADS_TEST( "concurrent-cuckoo-threads" )
{
 auto key = []( std::uint64_t i ) { return( i * 0x9E3779B97F4A7C15ULL ); };
 for( int p : { 2 , 4 , 8 } ) {
  const std::uint64_t n = 40000;
  ConcurrentCuckooTable< std::uint64_t , std::uint64_t > T;
  std::atomic< bool > done{ false };
  std::atomic< int > bad{ 0 };
  std::vector< std::thread > W;
  for( int t = 0 ; t < p ; ++t )
   W.emplace_back( [ & , t ] {
    for( std::uint64_t i = std::uint64_t( t ) ; i < n ;
	 i += std::uint64_t( p ) )
     if( ! T.insert( key( i ) , i ) )
      ++bad;
    } );
  std::thread reader( [ & ] {
   std::mt19937_64 g( 45 );
   while( ! done.load() ) {
    const std::uint64_t i = g() % n;
    const auto o = T.find( key( i ) );
    if( o && *o != i )
     ++bad;
    }
   } );
  std::thread visitor( [ & ] {
   T.reserve( n / 4 );  // a doubling of its own
   while( ! done.load() ) {
    if( T.size() > n )
     ++bad;
    std::uint64_t m = 0;
    T.forEach( [ & ]( const std::uint64_t & k , std::uint64_t & v ) {
     m += ( key( v ) != k );
     } );
    if( m )
     ++bad;
    std::this_thread::yield();
    }
   } );
  for( auto & w : W )
   w.join();
  done = true;
  reader.join();
  visitor.join();
  CHECK( bad == 0 && T.size() == n && T.consistent() );
  CHECK( T.rehashes() >= 3 );  // 2 doublings past 4096
  for( std::uint64_t i = 0 ; i < n ; ++i )
   CHECK( T.find( key( i ) ) == i );
  }
 {
  const std::uint64_t p = 4 , K = 4096;
  ConcurrentCuckooTable< std::uint64_t , std::uint64_t > T( 64 );
  std::vector< std::unordered_map< std::uint64_t , std::uint64_t > > E( p );
  std::atomic< int > bad{ 0 };
  // the value of the key i written at the step s: i in its top bits
  auto value = []( std::uint64_t i , std::uint64_t s ) {
   return( ( i << 32 ) | s );
   };
  std::vector< std::thread > W;
  for( std::uint64_t t = 0 ; t < p ; ++t )
   W.emplace_back( [ & , t ] {
    std::mt19937_64 g( 47 + t );
    auto & e = E[ t ];
    for( std::uint64_t s = 0 ; s < 60000 ; ++s ) {
     const std::uint64_t r = g() % 8;
     if( r == 7 ) {  // a key of any thread
      const std::uint64_t i = g() % K;
      const auto o = T.find( key( i ) );
      if( o && ( ( *o >> 32 ) != i ) )
       ++bad;
      continue;
      }
     const std::uint64_t i = ( g() % ( K / p ) ) * p + t;  // its own
     const std::uint64_t v = value( i , s );
     bool ok = true;
     switch( r ) {
      case( 0 ):
      case( 1 ):
       ok = T.insert( key( i ) , v ) == e.insert( { i , v } ).second;
       break;
      case( 2 ):
       ok =
	 T.insertOrAssign( key( i ) , v ) == e.insert_or_assign( i ,
								 v ).second;
       break;
      case( 3 ):
      case( 4 ):
       ok = T.erase( key( i ) ) == ( e.erase( i ) == 1 );
       break;
      case( 5 ): {
       const bool in = e.count( i );
       if( in )
	e[ i ] = v;
       ok = T.update( key( i ) , [ v ]( std::uint64_t & x ) { x = v; } ) == in;
       break;
       }
      default: {
       const auto it = e.find( i );
       const auto o = T.find( key( i ) );
       ok = ( it == e.end() ) ? ! o : ( o == it->second );
       }
      }
     if( ! ok )
      ++bad;
     }
    } );
  for( auto & w : W )
   w.join();
  CHECK( bad == 0 && T.consistent() );
  std::size_t n = 0;
  for( const auto & e : E ) {
   n += e.size();
   for( const auto & [ i , v ] : e )
    CHECK( T.find( key( i ) ) == v );
   }
  CHECK( T.size() == n );
  }
 {  // values read under locks
  using CT = ConcurrentCuckooTable< std::uint64_t , std::string >;
  static_assert( ! CT::optimistic );
  static_assert( ConcurrentCuckooTable< std::uint64_t , int >::optimistic );
  const std::uint64_t n = 20000;
  CT T;
  std::atomic< bool > done{ false };
  std::atomic< int > bad{ 0 };
  std::vector< std::thread > W;
  for( std::uint64_t t = 0 ; t < 4 ; ++t )
   W.emplace_back( [ & , t ] {
    for( std::uint64_t i = t ; i < n ; i += 4 ) {
     if( ! T.insert( key( i ) , std::to_string( i ) ) )
      ++bad;
     if( ( i % 3 == 0 ) && ! T.erase( key( i ) ) )
      ++bad;
     }
    } );
  std::thread reader( [ & ] {
   std::mt19937_64 g( 49 );
   while( ! done.load() ) {
    const std::uint64_t i = g() % n;
    const auto o = T.find( key( i ) );
    if( o && ( *o != std::to_string( i ) ) )
     ++bad;
    }
   } );
  for( auto & w : W )
   w.join();
  done = true;
  reader.join();
  CHECK( bad == 0 && T.consistent() && T.size() == n - ( n + 2 ) / 3 );
  for( std::uint64_t i = 0 ; i < n ; ++i )
   CHECK( T.contains( key( i ) ) == ( i % 3 != 0 ) );
  }
 }

// the concurrent cuckoo table on a hash of one value for every key: 8 keys
// in their buckets and the others in the stash, at most 512 places, with
// lookups, updates, removals and visits against std::unordered_map, the
// keys 0 and 2^64 - 1 among them; then 4 threads that insert, look up and
// remove keys of their own while a reader looks up keys that stay and a
// visitor checks the pairs, each thread against its own map
ADS_TEST( "concurrent-cuckoo-stash" )
{
 constexpr std::uint64_t top = std::numeric_limits< std::uint64_t >::max();
 {
  ConcurrentCuckooTable< std::uint64_t , std::uint64_t , SameHash > T;
  std::unordered_map< std::uint64_t , std::uint64_t > R;
  for( std::uint64_t k = 0 ; k < 1000 ; ++k ) {
   const std::uint64_t key = k == 999 ? top : k;
   CHECK( T.insert( key , 3 * k ) && R.emplace( key , 3 * k ).second );
   }
  CHECK( T.size() == 1000 && T.stashed() == 992 && T.consistent() );
  CHECK( T.capacity() <= 512 && ! T.insert( 0 , 1 ) && T.find( 0 ) == 0 );
  CHECK( T.insertOrAssign( top , 5 ) == false && T.find( top ) == 5 );
  R[ top ] = 5;
  CHECK( T.update( 500 , []( std::uint64_t & v ) { v += 1; } ) );
  ++R[ 500 ];
  std::mt19937_64 g( 47 );
  for( int s = 0 ; s < 20000 ; ++s ) {
   const std::uint64_t r = g() % 1200;
   const std::uint64_t k = r == 1100 ? top : r , v = g();
   switch( g() % 3 ) {
    case( 0 ):
     CHECK( T.insertOrAssign( k , v ) == R.insert_or_assign( k , v ).second );
     break;
    case( 1 ):
     CHECK( T.erase( k ) == ( R.erase( k ) == 1 ) );
     break;
    default: {
     const auto o = T.find( k );
     const auto it = R.find( k );
     CHECK( o.has_value() == ( it != R.end() ) &&
	    T.contains( k ) == o.has_value() );
     if( o )
      CHECK( *o == it->second );
     }
    }
   }
  CHECK( T.size() == R.size() && T.consistent() && T.capacity() <= 512 );
  std::size_t n = 0;
  T.forEach( [ & ]( const std::uint64_t & k , std::uint64_t & v ) {
   n += ( R.at( k ) == v );
   } );
  CHECK( n == R.size() );
  T.reserve( 4096 );  // a doubling that places the stash again
  CHECK( T.size() == R.size() && T.consistent() &&
	 T.stashed() + std::min< std::size_t >( 8 , n ) == n );
  for( const auto & [ k , v ] : R )
   CHECK( T.find( k ) == v );
  T.clear();
  CHECK( T.empty() && T.stashed() == 0 && ! T.contains( 0 ) );
  }
 {
  const std::uint64_t p = 4 , K = 300;
  ConcurrentCuckooTable< std::uint64_t , std::uint64_t , SameHash > T;
  for( std::uint64_t k = 0 ; k < 64 ; ++k )  // those that stay
   T.insert( top - k , k );
  std::atomic< bool > done{ false };
  std::atomic< int > bad{ 0 };
  std::vector< std::unordered_map< std::uint64_t , std::uint64_t > > E( p );
  std::vector< std::thread > W;
  for( std::uint64_t t = 0 ; t < p ; ++t )
   W.emplace_back( [ & , t ] {
    std::mt19937_64 g( 48 + t );
    auto & M = E[ t ];
    for( int s = 0 ; s < 6000 ; ++s ) {
     const std::uint64_t k = ( g() % K ) * p + t , v = g();
     switch( g() % 3 ) {
      case( 0 ):
       if( T.insertOrAssign( k , v ) != M.insert_or_assign( k , v ).second )
	++bad;
       break;
      case( 1 ):
       if( T.erase( k ) != ( M.erase( k ) == 1 ) )
	++bad;
       break;
      default: {
       const auto o = T.find( k );
       const auto it = M.find( k );
       if( o.has_value() != ( it != M.end() ) || ( o && *o != it->second ) )
	++bad;
       }
      }
     }
    } );
  std::thread reader( [ & ] {
   for( std::uint64_t i = 0 ; ! done.load() ; i = ( i + 1 ) % 64 )
    if( T.find( top - i ) != i )
     ++bad;
   } );
  std::thread visitor( [ & ] {
   while( ! done.load() ) {
    std::uint64_t m = 0;
    T.forEach( [ & ]( const std::uint64_t & k , const std::uint64_t & v ) {
     m += ( k > top - 64 ) && ( top - k != v );
     } );
    if( m || ! T.consistent() )
     ++bad;
    std::this_thread::yield();
    }
   } );
  for( auto & w : W )
   w.join();
  done = true;
  reader.join();
  visitor.join();
  std::size_t n = 64;
  for( const auto & M : E ) {
   n += M.size();
   for( const auto & [ k , v ] : M )
    CHECK( T.find( k ) == v );
   }
  CHECK( bad == 0 && T.size() == n && T.consistent() );
  CHECK( T.capacity() <= 512 );
  }
 }

// the concurrent cuckoo table growing under 8 threads that insert their
// keys into a table of capacity 0 while 2 others look keys up: a key whose
// insertion its thread has announced is found with its value, and a key
// never inserted is never found, through the doublings, whose parts the
// threads that wait for a lock migrate with the thread that doubles, and
// through a reserve() of a reader; then the same with values that are
// strings, read under the locks
ADS_TEST( "concurrent-cuckoo-growth" )
{
 auto key = []( std::uint64_t i ) {
  return( ( i + 1 ) * 0x9E3779B97F4A7C15ULL );
  };
 {
  const std::uint64_t p = 8 , n = 400000;
  ConcurrentCuckooTable< std::uint64_t , std::uint64_t > T;
  std::vector< std::atomic< std::uint64_t > > made( p );  // per thread
  std::atomic< bool > done{ false };
  std::atomic< int > bad{ 0 };
  std::vector< std::thread > W;
  for( std::uint64_t t = 0 ; t < p ; ++t )
   W.emplace_back( [ & , t ] {
    std::uint64_t c = 0;
    for( std::uint64_t i = t ; i < n ; i += p ) {
     if( ! T.insert( key( i ) , i ) )
      ++bad;
     made[ t ].store( ++c , std::memory_order_release );
     }
    } );
  std::vector< std::thread > R;
  for( std::uint64_t r = 0 ; r < 2 ; ++r )
   R.emplace_back( [ & , r ] {
    std::mt19937_64 g( 51 + r );
    for( std::uint64_t s = 0 ; ! done.load() ; ++s ) {
     if( ( r == 0 ) && ( s == 1000 ) )
      T.reserve( n / 8 );
     const std::uint64_t t = g() % p;
     const std::uint64_t c = made[ t ].load( std::memory_order_acquire );
     if( c > 0 ) {
      const std::uint64_t i = t + ( g() % c ) * p;
      const auto o = T.find( key( i ) );
      if( ! o || ( *o != i ) || ! T.contains( key( i ) ) )
       ++bad;
      }
     if( T.find( key( n + g() % n ) ) )
      ++bad;
     }
    } );
  for( auto & w : W )
   w.join();
  done = true;
  for( auto & r : R )
   r.join();
  CHECK( bad == 0 && T.size() == n && T.consistent() );
  // however early the reader reserves for n / 8 keys, 16384 buckets, the
  // n keys take 3 doublings more at least, to 131072
  CHECK( T.rehashes() >= 3 );
  for( std::uint64_t i = 0 ; i < n ; ++i )
   CHECK( T.find( key( i ) ) == i );
  }
 {
  const std::uint64_t p = 4 , n = 100000;
  ConcurrentCuckooTable< std::uint64_t , std::string > T;
  std::vector< std::atomic< std::uint64_t > > made( p );
  std::atomic< bool > done{ false };
  std::atomic< int > bad{ 0 };
  std::vector< std::thread > W;
  for( std::uint64_t t = 0 ; t < p ; ++t )
   W.emplace_back( [ & , t ] {
    std::uint64_t c = 0;
    for( std::uint64_t i = t ; i < n ; i += p ) {
     if( ! T.insert( key( i ) , std::to_string( i ) ) )
      ++bad;
     made[ t ].store( ++c , std::memory_order_release );
     }
    } );
  std::thread reader( [ & ] {
   std::mt19937_64 g( 53 );
   while( ! done.load() ) {
    const std::uint64_t t = g() % p;
    const std::uint64_t c = made[ t ].load( std::memory_order_acquire );
    if( c > 0 ) {
     const std::uint64_t i = t + ( g() % c ) * p;
     if( T.find( key( i ) ) != std::to_string( i ) )
      ++bad;
     }
    }
   } );
  for( auto & w : W )
   w.join();
  done = true;
  reader.join();
  CHECK( bad == 0 && T.size() == n && T.consistent() );
  for( std::uint64_t i = 0 ; i < n ; ++i )
   CHECK( T.find( key( i ) ) == std::to_string( i ) );
  }
 }

// the concurrent flat table on one thread: pairs in the words (keys and
// values of 32 bits, keys of 64 bits with no value), against
// std::unordered_map, on random operations from an empty table that grows
// many times; the key of zero bytes, with the value 0 too, kept apart, and
// update() of it and of the others; pairs in nodes (values of 64 bits,
// keys that are strings), whose references stay valid while the table
// grows; the hash passed with the key, and a wrong one; all the keys on
// one place (SameHash), past the reads that make it grow; reserve(),
// clear() and the reuse of the nodes, forEach()
ADS_TEST( "concurrent-flat-table" )
{
 {
  ConcurrentFlatTable< std::uint32_t , std::uint32_t > T;
  static_assert( decltype( T )::packed );
  CHECK( T.empty() && T.capacity() == 64 && ! T.find( 1 ) &&
	 ! T.contains( 0 ) &&
	 ! T.update( 1 , []( std::uint32_t v ) { return( v + 1 ); } ) &&
	 T.consistent() );
  CHECK( T.insert( 0 , 0 ) && ! T.insert( 0 , 5 ) && T.find( 0 ) == 0u );
  CHECK( T.update( 0 , []( std::uint32_t v ) { return( v + 3 ); } ) &&
	 T.find( 0 ) == 3u && T.size() == 1 );
  const auto r = T.findOrInsert( 7 , 70 );
  CHECK( r.first == 70u && r.second );
  CHECK( T.findOrInsert( 7 , 71 ) == std::make_pair( 70u , false ) );
  CHECK( T.update( 7 , []( std::uint32_t v ) { return( v + 1 ); } ) &&
	 T.find( 7 ) == 71u && T.size() == 2 && T.consistent() );
  std::unordered_map< std::uint32_t , std::uint32_t > R{ { 0 , 3 } ,
							 { 7 , 71 } };
  std::mt19937_64 g( 71 );
  for( int s = 0 ; s < 200000 ; ++s ) {
   const auto k = std::uint32_t( g() % 50000 );
   const auto v = std::uint32_t( g() );
   switch( g() % 4 ) {
    case 0: {
     const auto o = T.find( k );
     const auto it = R.find( k );
     CHECK( it == R.end() ? ! o : ( o && *o == it->second ) );
     break;
     }
    case 1:
     CHECK( T.update( k , [ v ]( std::uint32_t ) { return( v ); } ) ==
	    ( R.count( k ) == 1 ) );
     if( R.count( k ) )
      R[ k ] = v;
     break;
    default: {
     const auto x = T.findOrInsert( k , T.hash( k ) , v );
     const bool in = R.emplace( k , v ).second;
     CHECK( x.second == in && x.first == R[ k ] );
     }
    }
   }
  CHECK( T.size() == R.size() && T.rehashes() >= 8 && T.consistent() );
  CHECK( 2 * T.size() <= T.capacity() + 64 * 64 );
  std::size_t c = 0;
  T.forEach(
    [ & ]( std::uint32_t k , std::uint32_t v ) { c += ( R.at( k ) == v ); } );
  CHECK( c == R.size() );
  }
 {
  ConcurrentFlatTable< std::uint64_t , std::monostate > S( 1000 );
  static_assert( decltype( S )::packed );
  CHECK( S.capacity() == 2048 );
  for( std::uint64_t k :
       { std::uint64_t( 0 ) , ~std::uint64_t( 0 ) ,
	 std::uint64_t( 1 ) << 63 } )
   CHECK( S.insert( k , {} ) && ! S.insert( k , {} ) && S.contains( k ) );
  CHECK( S.size() == 3 && ! S.contains( 5 ) && S.consistent() );
  S.clear();
  CHECK( S.empty() && ! S.contains( 0 ) && S.capacity() == 2048 &&
	 S.consistent() );
  }
 {  // a set of pointers compared by the objects: the key held is returned
  struct ByValue
  {
   std::uint64_t operator()( const std::uint64_t * p ) const { return( *p ); }
   };
  struct SameValue
  {
   bool operator()( const std::uint64_t * a , const std::uint64_t * b ) const {
    return( *a == *b );
    }
   };
  using S = ConcurrentFlatTable< const std::uint64_t * , std::monostate ,
				 ByValue , SameValue >;
  static_assert( S::packed );
  constexpr std::uint64_t n = 1 << 15;  // the odd steps permute it
  constexpr unsigned p = 8;
  S T;
  std::vector< std::vector< std::uint64_t > > O(
    p , std::vector< std::uint64_t >( n ) );
  std::vector< std::vector< const std::uint64_t * > > got(
    p , std::vector< const std::uint64_t * >( n ) );
  std::vector< std::atomic< unsigned > > ins( n );
  std::vector< std::thread > W;
  for( unsigned t = 0 ; t < p ; ++t )
   W.emplace_back( [ & , t ] {
    for( std::uint64_t i = 0 ; i < n ; ++i ) {
     const std::uint64_t j = ( i * ( 2 * t + 1 ) ) % n;
     O[ t ][ j ] = j * 0x9E3779B97F4A7C15ULL;
     T.prefetch( T.hash( &O[ t ][ ( j + 1 ) % n ] ) );  // not yet there
     const auto [ q , in ] =
       T.findOrInsertKey( &O[ t ][ j ] , T.hash( &O[ t ][ j ] ) );
     CHECK( *q == O[ t ][ j ] && ( ! in || q == &O[ t ][ j ] ) );
     got[ t ][ j ] = q;
     ins[ j ] += in;
     }
    } );
  for( auto & w : W )
   w.join();
  std::size_t bad = 0;
  for( std::uint64_t j = 0 ; j < n ; ++j ) {
   bad += ( ins[ j ] != 1 );
   for( unsigned t = 1 ; t < p ; ++t )
    bad += ( got[ t ][ j ] != got[ 0 ][ j ] );
   }
  CHECK( bad == 0 && T.size() == n && T.rehashes() >= 9 && T.consistent() );
  const std::uint64_t zero = 0 , other = 0;
  ConcurrentFlatTable< std::uint64_t , std::monostate > Z;
  CHECK( Z.findOrInsertKey( 0 , Z.hash( 0 ) ) ==
	   std::make_pair( std::uint64_t( 0 ) , true ) &&
	 Z.findOrInsertKey( 0 , Z.hash( 0 ) ) ==
	   std::make_pair( std::uint64_t( 0 ) , false ) );
  const auto r = T.findOrInsertKey( &other , T.hash( &other ) );
  CHECK( ! r.second && r.first != &other && *r.first == zero );
  }
 {
  using P = std::pair< std::uint64_t , std::uint64_t >;
  ConcurrentFlatTable< std::uint64_t , P > T;
  static_assert( ! decltype( T )::packed && ! decltype( T )::inlined );
  std::vector< std::pair< std::uint64_t , decltype( T )::Entry * > > E;
  for( std::uint64_t i = 0 ; i < 20000 ; ++i ) {
   const std::uint64_t k = i * 0x9E3779B97F4A7C15ULL;
   auto r = T.findOrInsert( k , T.hash( k ) , P( i , k ) );
   CHECK( r.second && r.first.key == k && r.first.value == P( i , k ) );
   E.push_back( { k , &r.first } );
   }
  CHECK( T.rehashes() >= 9 && T.consistent() );
  for( std::uint64_t i = 0 ; i < E.size() ; ++i ) {
   const auto [ k , p ] = E[ i ];
   CHECK( T.entry( k , T.hash( k ) ) == p && p->value.first == i );
   auto r = T.findOrInsert( k , P( 0 , 0 ) );
   CHECK( ! r.second && &r.first == p );
   }
  CHECK( ! T.entry( 3 , T.hash( 3 ) ) && T.find( E[ 5 ].first )->first == 5u );
  CHECK_THROWS( ( void )T.find( 1 , T.hash( 1 ) + 1 ) , contract_violation );
  T.clear();
  CHECK( T.empty() && ! T.contains( E[ 0 ].first ) && T.consistent() );
  for( std::uint64_t i = 0 ; i < 100 ; ++i )  // the nodes reused
   CHECK( T.insert( i , P( i , i ) ) );
  CHECK( T.size() == 100 && T.find( 99 )->first == 99u && T.consistent() );
  }
 {
  ConcurrentFlatTable< std::string , std::string > T;
  std::unordered_map< std::string , std::string > R;
  std::mt19937_64 g( 72 );
  for( int s = 0 ; s < 20000 ; ++s ) {
   const std::string k = "k" + std::to_string( g() % 5000 );
   const std::string v( std::size_t( g() % 40 ) , 'v' );
   const bool in = R.emplace( k , v ).second;
   auto r = T.findOrInsert( k , v );
   CHECK( r.second == in && r.first.value == R[ k ] );
   }
  CHECK( T.size() == R.size() && T.consistent() );
  std::size_t c = 0;
  T.forEach( [ & ]( const std::string & k , const std::string & v ) {
   c += ( R.at( k ) == v );
   } );
  CHECK( c == R.size() );
  }
 {
  ConcurrentFlatTable< std::uint64_t , std::uint64_t , SameHash > T;
  const std::uint64_t n = 3000;
  for( std::uint64_t i = 1 ; i <= n ; ++i )
   CHECK( T.insert( i , i ) );
  for( std::uint64_t i = 1 ; i <= n ; ++i )
   CHECK( T.find( i ) == i );
  // grown while an eighth full, then read on to the free place
  CHECK( ! T.contains( n + 1 ) && T.consistent() && T.capacity() <= 16 * n );
  }
 {
  ConcurrentFlatTable< std::uint64_t , std::uint32_t > T;
  T.reserve( 100000 );
  const std::size_t cap = T.capacity();
  CHECK( cap >= 200000 && T.rehashes() == 1 );
  T.reserve( 10 );  // no shrinking
  CHECK( T.capacity() == cap && T.consistent() );
  }
 }

/// the value of a pair returned by findOrInsert(): the copy, or that of
/// the node
template< class R >
std::uint64_t flatValue( const R & r )
{
 if constexpr( std::is_integral_v< R > )
  return( std::uint64_t( r ) );
 else if constexpr( requires { r.value.first; } )
  return( r.value.first );
 else
  return( std::uint64_t( r.value ) );
 }

/// the value of the key k in the round e of flatEpochs(), of the type V
template< class V >
V flatEpochValue( std::uint64_t k , std::uint64_t e )
{
 if constexpr( std::is_same_v< V ,
			       std::pair< std::uint64_t , std::uint64_t > > )
  return( V( k + e , e ) );
 else
  return( V( k + e ) );
 }

/// rounds of the table T, its policy of clear() of epochs, against a map:
/// in the round e the keys of a random prefix of a sequence, those of the
/// round before half overlapping, each found after its insertion with its
/// value and the others not, the key 0 included in some rounds, then a
/// clear(); the counts grow now and then, so that the table grows in a
/// later round over groups out of use, and the epochs wrap if the stamps
/// are small
template< class T >
void flatEpochs( int rounds , std::uint64_t most , unsigned seed )
{
 using K = typename T::Key;
 using V = typename T::Value;
 static_assert( T::epochs );
 T t;
 std::mt19937_64 g( seed );
 std::uint64_t e0 = t.epoch() , wraps = 0;
 for( int e = 0 ; e < rounds ; ++e ) {
  const std::uint64_t n = 1 + g() % ( e % 50 == 49 ? 4 * most : most );
  const std::uint64_t off = ( e % 2 ) * n / 2;
  std::unordered_map< K , std::uint64_t > R;
  for( std::uint64_t i = 0 ; i < n ; ++i ) {
   const auto k =
     K( ( off + i ) * 0x9E3779B97F4A7C15ULL + ( e % 3 == 0 ? 0 : 1 ) );
   const V v = flatEpochValue< V >( k , e );
   const auto x = t.findOrInsert( k , v );
   const bool in = R.emplace( k , flatValue( x.first ) ).second;
   std::uint64_t w;
   if constexpr( std::is_integral_v< V > )
    w = v;
   else
    w = v.first;
   CHECK( x.second == in && flatValue( x.first ) == w );
   }
  for( std::uint64_t i = 0 ; i < n + 50 ; ++i ) {
   const auto k =
     K( ( off + i ) * 0x9E3779B97F4A7C15ULL + ( e % 3 == 0 ? 0 : 1 ) );
   const auto o = t.find( k );
   CHECK( ( i < n ) == o.has_value() );
   const auto k2 =
     K( ( off + i ) * 0x9E3779B97F4A7C15ULL + ( e % 3 == 0 ? 1 : 0 ) );
   CHECK( ! t.contains( k2 ) );  // of the other rounds
   }
  CHECK( t.size() == R.size() && t.consistent() );
  std::size_t c = 0;
  t.forEach( [ & ]( const K & k , const V & ) { c += R.count( k ); } );
  CHECK( c == R.size() );
  const std::size_t cap = t.capacity();
  t.clear();
  CHECK( t.empty() && t.consistent() && t.capacity() == cap );
  wraps += ( t.epoch() < e0 );
  e0 = t.epoch();
  }
 CHECK( ( rounds < 300 ) || ( sizeof( typename T::Clear::Stamp ) > 1 ) ||
	( wraps >= 1 ) );
 }

// the concurrent flat table cleared in O( 1 ) by epochs (EpochClear): the
// pairs in the words, in places of two words or in nodes, and a set, over
// many rounds of insertions and clears against a map, with stamps of 32
// and of 8 bits, whose epochs wrap every 254 clears and the vector is then
// written whole; the key 0 kept apart and update() across a clear; then 2,
// 4 and 8 threads that insert the same keys at once in each round, so that
// they race to renew the same groups, while a reader checks that no key of
// the round before is found and that a key found stays found with its
// value; the table grows within the rounds over groups out of use
ADS_TEST( "concurrent-flat-table-epochs" )
{
 using P = std::pair< std::uint64_t , std::uint64_t >;
 using E8 = EpochClear< std::uint8_t >;
 using Hu32 = DefaultHash< std::uint32_t >;
 using Hu64 = DefaultHash< std::uint64_t >;
 using T32 =
   ConcurrentFlatTable< std::uint32_t , std::uint32_t , Hu32 ,
			std::equal_to< std::uint32_t > , EpochClear<> >;
 using T64 =
   ConcurrentFlatTable< std::uint64_t , std::uint64_t , Hu64 ,
			std::equal_to< std::uint64_t > , EpochClear<> >;
 using TP = ConcurrentFlatTable< std::uint64_t , P , Hu64 ,
				 std::equal_to< std::uint64_t > , E8 >;
 static_assert( T32::packed && ! TP::packed && ! TP::inlined &&
		! ConcurrentFlatTable< std::uint64_t , P >::epochs );
 flatEpochs< T32 >( 300 , 3000 , 1 );
 flatEpochs< T64 >( 300 , 3000 , 2 );
 flatEpochs< TP >( 300 , 3000 , 3 );
 flatEpochs< ConcurrentFlatTable< std::uint32_t , std::uint32_t , Hu32 ,
				  std::equal_to< std::uint32_t > , E8 > >(
   700 , 200 , 4 );
 {
  ConcurrentFlatTable< std::uint64_t , std::monostate , Hu64 ,
		       std::equal_to< std::uint64_t > , E8 >
    S;
  for( int e = 0 ; e < 600 ; ++e ) {
   for( std::uint64_t k = 0 ; k < 100 ; ++k )
    CHECK( S.insert( k * 7 + std::uint64_t( e % 2 ) , {} ) );
   CHECK( S.size() == 100 && S.contains( 7 + std::uint64_t( e % 2 ) ) &&
	  ! S.contains( 7 + std::uint64_t( 1 - e % 2 ) ) );
   CHECK( S.contains( 0 ) == ( e % 2 == 0 ) );  // the key 0, apart
   S.clear();
   CHECK( S.empty() && ! S.contains( 0 ) && S.consistent() );
   }
  }
 {
  T32 U;  // update() across a clear
  CHECK( U.insert( 5 , 1 ) && U.insert( 0 , 2 ) );
  U.clear();
  CHECK( ! U.update( 5 , []( std::uint32_t v ) { return( v + 1 ); } ) &&
	 ! U.update( 0 , []( std::uint32_t v ) { return( v + 1 ); } ) );
  CHECK( U.insert( 5 , 10 ) &&
	 U.update( 5 , []( std::uint32_t v ) { return( v + 1 ); } ) &&
	 U.find( 5 ) == 11u && U.size() == 1 );
  }
 auto key = []( std::uint64_t i , std::uint64_t e ) {
  return( ( 2 * i + ( e & 1 ) ) * 0x9E3779B97F4A7C15ULL );
  };
 for( int p : { 2 , 4 , 8 } ) {
  T64 T;
  TP N;
  for( std::uint64_t e = 0 ; e < 5 ; ++e ) {
   const std::uint64_t n = 4000 * ( e + 1 );  // growing over old groups
   std::vector< std::atomic< int > > won( n ) , wonN( n );
   for( std::uint64_t i = 0 ; i < n ; ++i )
    won[ i ] = wonN[ i ] = 0;
   std::atomic< bool > done{ false };
   std::atomic< int > bad{ 0 };
   std::vector< std::thread > W;
   for( int t = 0 ; t < p ; ++t )
    W.emplace_back( [ & , t ] {
     for( std::uint64_t j = 0 ; j < n ; ++j ) {
      const std::uint64_t i = ( j * std::uint64_t( 2 * t + 1 ) ) % n;
      const auto r = T.findOrInsert( key( i , e ) , i + e );
      won[ i ] += r.second;
      bad += ( flatValue( r.first ) != i + e );
      const auto q = N.findOrInsert( key( i , e ) , P( i , e ) );
      wonN[ i ] += q.second;
      bad += ( q.first.value.first != i ) || ( q.first.value.second != e );
      }
     } );
   std::thread reader( [ & ] {
    std::mt19937_64 g( 75 + e );
    std::vector< char > seen( n , 0 );
    while( ! done.load() ) {
     const std::uint64_t i = g() % n;
     const auto o = T.find( key( i , e ) );
     bad += o ? ( *o != i + e ) : ( seen[ i ] != 0 );
     seen[ i ] = o.has_value();
     bad += T.contains( key( i , e + 1 ) );  // of the round before
     const auto f = N.entry( key( i , e ) , N.hash( key( i , e ) ) );
     bad += f && ( f->value.first != i );
     }
    } );
   for( auto & w : W )
    w.join();
   done = true;
   reader.join();
   CHECK( bad == 0 && T.size() == n && N.size() == n );
   CHECK( T.consistent() && N.consistent() );
   CHECK(
     std::all_of( won.begin() , won.end() ,
		  []( const std::atomic< int > & x ) {
      return( x.load() == 1 );
      } ) );
   CHECK( std::all_of(
     wonN.begin() , wonN.end() ,
     []( const std::atomic< int > & x ) { return( x.load() == 1 ); } ) );
   T.clear();
   N.clear();
   CHECK( T.empty() && N.empty() && ! T.contains( key( 0 , e ) ) );
   }
  CHECK( T.rehashes() >= 5 );
  }
 }

// the concurrent flat table on 2, 4 and 8 threads, from the least vector:
// all the threads insert the same keys at once, each key inserted by one
// of them only and all of them given the same pair (the same node, or the
// same value), while a reader checks that a key found stays found with
// its value; then updates of the values by all the threads, none lost
ADS_TEST( "concurrent-flat-table-threads" )
{
 auto key = []( std::uint64_t i ) { return( i * 0x9E3779B97F4A7C15ULL ); };
 for( int p : { 2 , 4 , 8 } ) {
  const std::uint64_t n = 30000;
  using P = std::pair< std::uint64_t , std::uint64_t >;
  ConcurrentFlatTable< std::uint64_t , P > T;
  ConcurrentFlatTable< std::uint32_t , std::uint32_t > U;
  std::vector< std::atomic< int > > won( n ) , wonU( n );
  std::vector< std::atomic< const void * > > at( n );
  std::vector< std::atomic< std::uint32_t > > val( n );
  for( std::uint64_t i = 0 ; i < n ; ++i ) {
   won[ i ] = 0;
   wonU[ i ] = 0;
   at[ i ] = nullptr;
   val[ i ] = ~0u;
   }
  std::atomic< bool > done{ false };
  std::atomic< int > bad{ 0 };
  std::vector< std::thread > W;
  for( int t = 0 ; t < p ; ++t )
   W.emplace_back( [ & , t ] {
    for( std::uint64_t j = 0 ; j < n ; ++j ) {
     const std::uint64_t i = ( j * std::uint64_t( 2 * t + 1 ) ) % n;
     const auto r = T.findOrInsert( key( i ) , P( i , 0 ) );
     won[ i ] += r.second;
     const void * e = nullptr;
     if( ! at[ i ].compare_exchange_strong( e , &r.first ) &&
	 ( e != &r.first ) )
      ++bad;
     if( r.first.value.first != i )
      ++bad;
     const auto u =
       U.findOrInsert( std::uint32_t( i * 2654435761u ) , std::uint32_t( t ) );
     wonU[ i ] += u.second;
     std::uint32_t x = ~0u;
     if( ! val[ i ].compare_exchange_strong( x ,
					     u.first ) && ( x != u.first ) )
      ++bad;
     }
    } );
  std::thread reader( [ & ] {
   std::mt19937_64 g( 73 );
   std::vector< char > seen( n , 0 );
   while( ! done.load() ) {
    const std::uint64_t i = g() % n;
    const auto o = T.find( key( i ) );
    if( o ? ( o->first != i ) : ( seen[ i ] != 0 ) )
     ++bad;
    seen[ i ] = o.has_value();
    }
   } );
  for( auto & w : W )
   w.join();
  done = true;
  reader.join();
  CHECK( bad == 0 && T.size() == n && U.size() == n );
  CHECK( T.consistent() && U.consistent() && T.rehashes() >= 9 );
  CHECK(
    std::all_of( won.begin() , won.end() , []( const std::atomic< int > & x ) {
     return( x.load() == 1 );
     } ) );
  CHECK(
    std::all_of( wonU.begin() , wonU.end() ,
		 []( const std::atomic< int > & x ) {
     return( x.load() == 1 );
     } ) );
  W.clear();
  const std::uint64_t m = 512 , rounds = 200;
  ConcurrentFlatTable< std::uint32_t , std::uint32_t > C;
  for( std::uint32_t i = 0 ; i < m ; ++i )
   CHECK( C.insert( i , 0 ) );
  for( int t = 0 ; t < p ; ++t )
   W.emplace_back( [ & ] {
    for( std::uint64_t r = 0 ; r < rounds ; ++r )
     for( std::uint32_t i = 0 ; i < m ; ++i )
      C.update( i , []( std::uint32_t v ) { return( v + 1 ); } );
    // more keys meanwhile, so that the table grows under the updates
    for( std::uint32_t i = 0 ; i < 4000 ; ++i )
     C.insert( std::uint32_t( m ) + i , 1 );
    } );
  for( auto & w : W )
   w.join();
  for( std::uint32_t i = 0 ; i < m ; ++i )
   CHECK( C.find( i ) == std::uint32_t( p ) * rounds );
  CHECK( C.size() == m + 4000 && C.consistent() );
  }
 }

// the concurrent flat table of keys and values of 64 bits, in places of
// two words written by a compare-and-swap of 16 bytes where the processor
// has one (inlined), in nodes elsewhere, against std::unordered_map on
// random operations from an empty table that grows many times; the key 0
// with the value 0, kept apart, and update() of it and of the others when
// inlined; then 2, 4 and 8 threads that insert the same keys at once, each
// key inserted by one of them only and all of them given the same value,
// and that update the values of other keys while the table grows, none
// lost
ADS_TEST( "concurrent-flat-table-words" )
{
 using Table = ConcurrentFlatTable< std::uint64_t , std::uint64_t >;
 // the value of a pair returned, and update(), which an inlined table
 // has, through templates whose branches need not compile for both
 auto value = []( const auto & r ) -> std::uint64_t {
  if constexpr( std::is_same_v< std::decay_t< decltype( r ) > ,
				std::uint64_t > )
   return( r );
  else
   return( r.value );
  };
 auto update = []( auto & t , std::uint64_t k , auto f ) {
  if constexpr( std::decay_t< decltype( t ) >::inlined )
   return( t.update( k , f ) );
  else
   return( false );
  };
 {
  Table T;
  CHECK( T.insert( 0 , 0 ) && ! T.insert( 0 , 5 ) && T.find( 0 ) == 0u );
  CHECK( value( T.findOrInsert( 0 , 7 ).first ) == 0u && T.size() == 1 );
  if constexpr( Table::inlined ) {
   CHECK( update( T , 0 , []( std::uint64_t v ) { return( v + 3 ); } ) );
   CHECK( T.find( 0 ) == 3u );
   CHECK( ! update( T , 9 , []( std::uint64_t v ) { return( v ); } ) );
   }
  std::unordered_map< std::uint64_t ,
		      std::uint64_t > R{ { 0 , *T.find( 0 ) } };
  std::mt19937_64 g( 74 );
  for( int s = 0 ; s < 200000 ; ++s ) {
   const std::uint64_t k = ( g() % 60000 ) * 0x9E3779B97F4A7C15ULL;
   const std::uint64_t v = g();
   if( g() % 3 == 0 ) {
    const auto o = T.find( k );
    const auto it = R.find( k );
    CHECK( it == R.end() ? ! o : ( o && *o == it->second ) );
    continue;
    }
   const auto x = T.findOrInsert( k , T.hash( k ) , v );
   const bool in = R.emplace( k , v ).second;
   CHECK( x.second == in && value( x.first ) == R[ k ] );
   }
  CHECK( T.size() == R.size() && T.rehashes() >= 8 && T.consistent() );
  std::size_t c = 0;
  T.forEach(
    [ & ]( std::uint64_t k , std::uint64_t v ) { c += ( R.at( k ) == v ); } );
  CHECK( c == R.size() );
  T.clear();
  CHECK( T.empty() && ! T.contains( 0 ) && T.consistent() );
  }
 for( int p : { 2 , 4 , 8 } ) {
  const std::uint64_t n = 30000;
  Table T;
  std::vector< std::atomic< int > > won( n );
  std::vector< std::atomic< std::uint64_t > > val( n );
  for( std::uint64_t i = 0 ; i < n ; ++i ) {
   won[ i ] = 0;
   val[ i ] = ~std::uint64_t( 0 );
   }
  std::atomic< int > bad{ 0 };
  std::vector< std::thread > W;
  for( int t = 0 ; t < p ; ++t )
   W.emplace_back( [ & , t ] {
    for( std::uint64_t j = 0 ; j < n ; ++j ) {
     const std::uint64_t i = ( j * std::uint64_t( 2 * t + 1 ) ) % n;
     const auto r =
       T.findOrInsert( i * 0x9E3779B97F4A7C15ULL , std::uint64_t( t ) );
     won[ i ] += r.second;
     std::uint64_t x = ~std::uint64_t( 0 );
     if( ! val[ i ].compare_exchange_strong( x , value( r.first ) ) &&
	 ( x != value( r.first ) ) )
      ++bad;
     if constexpr( Table::inlined )
      if( j % 4 == 0 )  // keys inserted, under growths
       update( T , ( n + std::uint64_t( t ) ) * 0x9E3779B97F4A7C15ULL ,
	       []( std::uint64_t v ) { return( v + 1 ); } );
     if( j == 0 )
      T.insert( ( n + std::uint64_t( t ) ) * 0x9E3779B97F4A7C15ULL , 0 );
     }
    } );
  for( auto & w : W )
   w.join();
  CHECK( bad == 0 && T.size() == n + std::uint64_t( p ) && T.consistent() );
  CHECK(
    std::all_of( won.begin() , won.end() , []( const std::atomic< int > & x ) {
     return( x.load() == 1 );
     } ) );
  if constexpr( Table::inlined )
   for( int t = 0 ; t < p ; ++t )
    CHECK( T.find( ( n + std::uint64_t( t ) ) * 0x9E3779B97F4A7C15ULL ) ==
	   ( n - 1 ) / 4 );
  }
 }


/// p threads that insert the same n keys of the type of T at once, from
/// the least vector, in orders of their own, the odd ones by sessions of
/// 1000 insertions (an Inserter per batch) and the even ones key by key,
/// each key inserted by one thread only and all given the same value (by
/// value(), of the pair returned), while a reader checks that a key found
/// stays found; then every key there and n absent ones not
template< class T , class Mk , class Val >
void flatInserter( int p , std::uint64_t n , Mk mk , Val value )
{
 using K = typename T::Key;
 // distinct, never 0, and exact in a float
 auto key = []( std::uint64_t i ) {
  if constexpr( std::is_floating_point_v< K > )
   return( K( i + 1 ) );
  else
   return( K( std::uint32_t( ( i + 1 ) * 2654435761u ) ) );
  };
 T t;
 std::vector< std::atomic< int > > won( n );
 std::vector< std::atomic< std::uint64_t > > val( n );
 for( std::uint64_t i = 0 ; i < n ; ++i ) {
  won[ i ] = 0;
  val[ i ] = ~std::uint64_t( 0 );
  }
 std::atomic< bool > done{ false };
 std::atomic< int > bad{ 0 };
 std::vector< std::thread > W;
 for( int q = 0 ; q < p ; ++q )
  W.emplace_back( [ & , q ] {
   for( std::uint64_t b = 0 ; b < n ; b += 1000 ) {
    std::optional< typename T::Inserter > in;
    if( q % 2 )
     in.emplace( t );
    for( std::uint64_t j = b ; j < std::min( n , b + 1000 ) ; ++j ) {
     const std::uint64_t i = ( j * std::uint64_t( 2 * q + 1 ) ) % n;
     const auto r = in ? in->findOrInsert( key( i ) , mk( i , q ) )
		       : t.findOrInsert( key( i ) , mk( i , q ) );
     won[ i ] += r.second;
     std::uint64_t x = ~std::uint64_t( 0 );
     if( ! val[ i ].compare_exchange_strong( x , value( r.first ) ) &&
	 ( x != value( r.first ) ) )
      ++bad;
     bad += ! t.contains( key( i ) );
     }
    }
   } );
 std::thread reader( [ & ] {
  std::mt19937_64 g( 76 );
  std::vector< char > seen( n , 0 );
  while( ! done.load() ) {
   const std::uint64_t i = g() % n;
   const bool o = t.contains( key( i ) );
   bad += ! o && ( seen[ i ] != 0 );
   seen[ i ] = o;
   }
  } );
 for( auto & w : W )
  w.join();
 done = true;
 reader.join();
 CHECK( bad == 0 && t.size() == n && t.consistent() && t.rehashes() >= 9 );
 CHECK(
   std::all_of( won.begin() , won.end() , []( const std::atomic< int > & x ) {
    return( x.load() == 1 );
    } ) );
 std::size_t found = 0 , absent = 0;
 for( std::uint64_t i = 0 ; i < n ; ++i ) {
  found += t.contains( key( i ) );
  absent += t.contains( key( n + i ) );
  }
 CHECK( found == n && absent == 0 );
 }

// the Inserter of the concurrent flat table: on one thread, a session
// that inserts nothing, the key of zero bytes, a session from the least
// vector that grows the table many times, its pairs pending until it
// ends, and keys of equal hash, which make its probes crowded; then 2, 4
// and 8 threads that insert the same keys at once, half by sessions and
// half key by key, while a reader looks them up, for the pairs in the
// words (without tags, and with them for keys of floating point), in
// places of two words (with tags for keys of double) or in nodes, and
// with the epochs of EpochClear
ADS_TEST( "concurrent-flat-table-inserter" )
{
 // the value of a pair returned, 0 for a set
 auto same = []( const auto & r ) -> std::uint64_t {
  if constexpr( std::is_same_v< std::decay_t< decltype( r ) > ,
				std::monostate > )
   return( 0 );
  else
   return( flatValue( r ) );
  };
 {
  ConcurrentFlatTable< std::uint64_t , std::uint32_t > T;
  {
   decltype( T )::Inserter in( T );
   CHECK( in.pending() == 0 );
   }
  CHECK( T.empty() && T.consistent() );
  {
   decltype( T )::Inserter in( T );
   CHECK( in.insert( 0 , 5 ) && ! in.insert( 0 , 6 ) );
   const auto z = in.findOrInsert( 0 , 7 );
   CHECK( same( z.first ) == 5 && ! z.second );
   for( std::uint64_t i = 1 ; i <= 100000 ; ++i )
    CHECK( in.insert( i * 0x9E3779B97F4A7C15ULL , std::uint32_t( i ) ) );
   CHECK( in.pending() < 1024 && T.find( 7 * 0x9E3779B97F4A7C15ULL ) == 7u &&
	  ! T.contains( 1 ) );
   const auto r = in.findOrInsert( 3 * 0x9E3779B97F4A7C15ULL , 9 );
   CHECK( same( r.first ) == 3 && ! r.second );
   }
  CHECK( T.size() == 100001 && T.rehashes() >= 11 && T.consistent() &&
	 2 * T.size() <= T.capacity() + 64 * 1024 );
  T.clear();
  CHECK( T.empty() && T.consistent() );
  }
 {
  ConcurrentFlatTable< std::uint64_t , std::uint64_t , SameHash > T;
  {
   decltype( T )::Inserter in( T );
   for( std::uint64_t i = 1 ; i <= 3000 ; ++i )
    CHECK( in.insert( i , i ) );
   }
  for( std::uint64_t i = 1 ; i <= 3000 ; ++i )
   CHECK( T.find( i ) == i );
  CHECK( ! T.contains( 3001 ) && T.consistent() && T.capacity() <= 48000 );
  }
 using P = std::pair< std::uint64_t , std::uint64_t >;
 auto num = []( std::uint64_t i , int ) { return( std::uint32_t( i ) ); };
 auto wide = []( std::uint64_t i , int ) { return( i ); };
 auto set = []( std::uint64_t , int ) { return( std::monostate{} ); };
 auto pair = []( std::uint64_t i , int q ) {
  return( P( i , std::uint64_t( q ) ) );
  };
 using Hu64 = DefaultHash< std::uint64_t >;
 using E64 = std::equal_to< std::uint64_t >;
 for( int p : { 2 , 4 , 8 } ) {
  flatInserter< ConcurrentFlatTable< std::uint32_t , std::uint32_t > >(
    p , 30000 , num , same );
  flatInserter< ConcurrentFlatTable< std::uint64_t , std::monostate > >(
    p , 30000 , set , same );
  flatInserter< ConcurrentFlatTable< std::uint64_t , std::uint64_t > >(
    p , 30000 , wide , same );
  flatInserter< ConcurrentFlatTable< std::uint64_t , P > >( p , 30000 , pair ,
							   same );
  flatInserter< ConcurrentFlatTable< float , std::uint32_t > >( p , 30000 ,
								num ,
							       same );
  flatInserter< ConcurrentFlatTable< double , std::uint32_t > >( p , 30000 ,
								 num ,
								same );
  flatInserter< ConcurrentFlatTable< std::uint64_t , std::uint64_t , Hu64 ,
				     E64 ,
				     EpochClear<> > >( p , 30000 , wide ,
						       same );
  }
 static_assert( ConcurrentFlatTable< float , std::uint32_t >::packed &&
		! ConcurrentFlatTable< double , std::uint32_t >::packed &&
		ConcurrentFlatTable< std::uint64_t ,
				     std::monostate >::packed );
 }

// the phases of the concurrent flat table under observers: the keys that
// the sessions of 4 threads and insert() of the table insert, each by one
// thread only, told by endPhase() as one BulkInserted that carries exactly
// them, nothing before it and nothing by a second call; a second phase
// with its keys alone; Cleared by clear(), which drops the keys of the
// phase; no event with no observer attached (Dynamic) and none for an
// observer that wants only Cleared; the event relayed to the observer of
// an outer structure; with NoObservers no member and a session as large
// as without observers
ADS_TEST( "concurrent-flat-table-observers" )
{
 using U = std::uint64_t;
 struct Keys
 {
  std::vector< U > keys;
  int events = 0 , cleared = 0;
  void on( const mod::BulkInserted< U > & e ) {
   ++events;
   keys.assign( e.hs.begin() , e.hs.end() );
   std::sort( keys.begin() , keys.end() );
   }
  void on( const mod::Cleared & ) noexcept { ++cleared; }
  };
 struct OnlyCleared
 {
  int cleared = 0;
  void on( const mod::Cleared & ) noexcept { ++cleared; }
  };
 using H = DefaultHash< U >;
 using E = std::equal_to< U >;
 // each key of [ from , from + n ) inserted by p threads, each trying all
 // of them, half by a session and half by insert(), so that each key is
 // inserted by one thread only
 auto phase = []( auto & T , U from , U n , int p ) {
  std::vector< std::thread > t;
  for( int q = 0 ; q < p ; ++q )
   t.emplace_back( [ & , q ] {
    {
     typename std::remove_reference_t< decltype( T ) >::Inserter in( T );
     for( U i = 0 ; i < n ; ++i )
      if( ( i + U( q ) ) % 2 == 0 )
       in.insert( from + i , i );
     }
    for( U i = 0 ; i < n ; ++i )
     T.insert( from + i , i );
    } );
  for( auto & x : t )
   x.join();
  };
 auto range = []( U from , U n ) {
  std::vector< U > r( n );
  for( U i = 0 ; i < n ; ++i )
   r[ i ] = from + i;
  return( r );
  };
 const U N = ADS::test::scaled( U( 20000 ) , U( 2000 ) );
 {
  Keys o;
  ConcurrentFlatTable< U , U , H , E , ZeroingClear , Static< Keys > > T( 0 ,
									  H() ,
								     E() , o );
  static_assert( decltype( T )::told );
  phase( T , 0 , N , 4 );  // the key 0 among them, kept apart
  CHECK( o.events == 0 && T.size() == N && T.consistent() );
  T.endPhase();
  CHECK( o.events == 1 && o.keys == range( 0 , N ) );
  T.endPhase();
  CHECK( o.events == 1 );
  phase( T , N , N , 4 );
  phase( T , 0 , N , 2 );  // all there: nothing inserted
  T.endPhase();
  CHECK( o.events == 2 && o.keys == range( N , N ) );
  {
   decltype( T )::Inserter in( T );
   CHECK( in.insert( 3 * N , 1 ) );
   }
  T.clear();
  T.endPhase();
  CHECK( o.cleared == 1 && o.events == 2 && T.empty() );
  }
 {
  ConcurrentFlatTable< U , U , H , E , ZeroingClear , Dynamic<> > T;
  phase( T , 0 , N , 4 );
  T.endPhase();  // nobody attached: nothing kept, nothing told
  Keys o;
  const int id = T.attach( o );
  T.endPhase();
  CHECK( o.events == 0 );
  phase( T , N , N , 4 );
  T.endPhase();
  CHECK( o.events == 1 && o.keys == range( N , N ) );
  T.detach( id );
  }
 {
  OnlyCleared o;
  ConcurrentFlatTable< U , U , H , E , ZeroingClear ,
		       Static< OnlyCleared > > T(
    0 , H() , E() , o );
  static_assert( ! decltype( T )::told );
  phase( T , 0 , N , 2 );
  T.endPhase();
  T.clear();
  CHECK( o.cleared == 1 );
  }
 {  // the table as the inner block of tag Bag of an outer subject
  struct Bag
  { };
  struct Outer
  {
   std::vector< U > keys;
   int events = 0;
   void on( const mod::Inner< Bag , mod::BulkInserted< U > > & x ) {
    ++events;
    keys.assign( x.e.hs.begin() , x.e.hs.end() );
    std::sort( keys.begin() , keys.end() );
    }
   };
  using S = Static< Outer >::bind<
    mod::inner_t< Bag , ConcurrentFlatTable< U , U >::modifications > >;
  Outer o;
  S s( o );
  ConcurrentFlatTable< U , U , H , E , ZeroingClear , Relay< S , Bag > > T( 0 ,
									    H() ,
								      E() ,
								      s );
  static_assert( decltype( T )::told );
  phase( T , 0 , N , 4 );
  T.endPhase();
  CHECK( o.events == 1 && o.keys == range( 0 , N ) );
  }
 {
  using T = ConcurrentFlatTable< U , U >;
  static_assert( ! T::told && std::is_empty_v< T::Subject > );
  static_assert( sizeof( T::Inserter ) ==
		 3 * sizeof( void * ) + sizeof( std::uint64_t ) );
  T t;
  phase( t , 0 , 100 , 2 );
  t.endPhase();
  CHECK( t.size() == 100 );
  }
 }

// findKey() of the concurrent flat table: a set of pointers compared by
// the objects, which one thread fills while 3 others look up pointers to
// equal objects of their own, each getting nothing or the pointer held,
// and the key found staying found; then the words of 64 bits (inlined or
// in nodes) and the strings in nodes, the key 0 kept apart, and no
// insertion by findKey()
ADS_TEST( "concurrent-flat-table-find-key" )
{
 struct ByValue
 {
  std::uint64_t operator()( const std::uint64_t * p ) const { return( *p ); }
  };
 struct SameValue
 {
  bool operator()( const std::uint64_t * a , const std::uint64_t * b ) const {
   return( *a == *b );
   }
  };
 using S = ConcurrentFlatTable< const std::uint64_t * , std::monostate ,
				ByValue ,
				SameValue >;
 static_assert( S::packed );
 constexpr std::uint64_t n = 1 << 14;
 constexpr int readers = 3;
 S T;
 std::vector< std::uint64_t > O( n );
 std::vector< std::vector< std::uint64_t > > R(
   readers , std::vector< std::uint64_t >( n ) );
 for( std::uint64_t i = 0 ; i < n ; ++i ) {
  for( auto & r : R )
   r[ i ] = ( i + 1 ) * 0x9E3779B97F4A7C15ULL;
  }
 std::atomic< bool > done{ false };
 std::atomic< int > bad{ 0 };
 std::vector< std::thread > W;
 W.emplace_back( [ & ] {
  for( std::uint64_t i = 0 ; i < n ; ++i ) {
   O[ i ] = ( i + 1 ) * 0x9E3779B97F4A7C15ULL;
   if( ! T.findOrInsertKey( &O[ i ] , T.hash( &O[ i ] ) ).second )
    ++bad;
   }
  } );
 for( int t = 0 ; t < readers ; ++t )
  W.emplace_back( [ & , t ] {
   std::vector< char > seen( n , 0 );
   std::mt19937_64 g( 91 + t );
   for( bool last = false ; ! last ; ) {
    last = done.load();
    for( int r = 0 ; r < 4096 ; ++r ) {
     const std::uint64_t i = g() % n;
     const auto q = T.findKey( &R[ t ][ i ] );
     if( q ? ( *q != &O[ i ] ) : ( seen[ i ] != 0 ) )
      ++bad;
     seen[ i ] = q.has_value();
     }
    }
   for( std::uint64_t i = 0 ; i < n ; ++i )
    bad += T.findKey( &R[ t ][ i ] ) != &O[ i ];
   } );
 W[ 0 ].join();
 done = true;
 for( std::size_t t = 1 ; t < W.size() ; ++t )
  W[ t ].join();
 CHECK( bad == 0 && T.size() == n && T.rehashes() >= 8 && T.consistent() );
 {
  ConcurrentFlatTable< std::uint64_t , std::uint64_t > U;
  CHECK( ! U.findKey( 0 ) && ! U.findKey( 7 ) && U.empty() );
  U.insert( 0 , 3 );
  U.insert( 7 , 4 );
  CHECK( U.findKey( 0 ) == 0u && U.findKey( 7 ) == 7u && ! U.findKey( 8 ) &&
	 U.size() == 2 );
  ConcurrentFlatTable< std::string , int > N;
  static_assert( ! decltype( N )::packed && ! decltype( N )::inlined );
  N.insert( "state" , 1 );
  CHECK( N.findKey( "state" ) == std::string( "state" ) &&
	 ! N.findKey( "other" ) && N.size() == 1 );
  }
 }

/// the table of one writer W against std::unordered_map on random
/// operations of the keys made by key(), from an empty table that grows
/// many times, the key 0 included, cleared every 3000 operations
template< class W , class Key >
void singleWriterUnit( Key && key )
{
 W T;
 std::unordered_map< std::uint64_t , std::uint64_t > M;
 std::mt19937_64 g( 17 );
 for( int r = 0 ; r < 30000 ; ++r ) {
  const std::uint64_t k = key( g() % 5000 );
  switch( g() % 4 ) {
   case( 0 ):
   case( 1 ): {
    const auto [ v , in ] = T.findOrInsert( k , r );
    const auto [ it , in2 ] = M.try_emplace( k , std::uint64_t( r ) );
    CHECK( in == in2 && v == it->second );
    break;
    }
   case( 2 ): {
    const bool u = T.update( k , []( std::uint64_t x ) { return( x + 1 ); } );
    const auto it = M.find( k );
    CHECK( u == ( it != M.end() ) );
    if( u )
     ++it->second;
    break;
    }
   default: {
    const auto it = M.find( k );
    const auto f = T.find( k );
    CHECK( f.has_value() == ( it != M.end() ) &&
	   T.contains( k ) == f.has_value() );
    if( f )
     CHECK( *f == it->second && T.findKey( k ) == k );
    }
   }
  if( r % 3000 == 2999 ) {
   CHECK( T.size() == M.size() && T.consistent() );
   std::size_t c = 0;
   T.forEach( [ & ]( std::uint64_t a , std::uint64_t b ) {
    c += ( M.count( a ) == 1 ) && ( M[ a ] == b );
    } );
   CHECK( c == M.size() );
   T.clear();
   M.clear();
   CHECK( T.empty() && ! T.contains( key( 0 ) ) );
   }
  }
 CHECK( T.rehashes() >= 6 && T.consistent() );
 }

// the table of one writer on one thread: the pairs in two words against
// std::unordered_map, with ZeroingClear and with EpochClear of 8 bits,
// whose epochs wrap many times; the key 0 kept apart; a set of pointers
// compared by the objects, the pointer held returned; reserve()
ADS_TEST( "single-writer-flat-table" )
{
 auto mix = []( std::uint64_t i ) { return( i * 0x9E3779B97F4A7C15ULL ); };
 auto low = []( std::uint64_t i ) { return( i ); };
 using Z = SingleWriterFlatTable< std::uint64_t , std::uint64_t >;
 using E = SingleWriterFlatTable<
   std::uint64_t , std::uint64_t , DefaultHash< std::uint64_t > ,
   std::equal_to< std::uint64_t > , EpochClear< std::uint8_t > >;
 static_assert( ! Z::epochs && E::epochs );
 singleWriterUnit< Z >( mix );
 singleWriterUnit< Z >( low );
 singleWriterUnit< E >( mix );
 singleWriterUnit< E >( low );
 {
  E T;
  for( int c = 0 ; c < 600 ; ++c ) {  // the 8-bit epoch wraps twice
   for( std::uint64_t i = 0 ; i < 20 ; ++i )
    CHECK( T.insert( mix( i + std::uint64_t( c ) ) , i ) );
   CHECK( T.size() == 20 && T.consistent() &&
	  T.find( mix( std::uint64_t( c ) + 19 ) ) == 19u );
   T.clear();
   CHECK( ! T.contains( mix( std::uint64_t( c ) ) ) && T.empty() );
   }
  CHECK( T.epoch() >= 1 && T.epoch() < 255 );
  }
 {
  struct ByValue
  {
   std::uint64_t operator()( const std::uint64_t * p ) const { return( *p ); }
   };
  struct SameValue
  {
   bool operator()( const std::uint64_t * a , const std::uint64_t * b ) const {
    return( *a == *b );
    }
   };
  SingleWriterFlatTable< const std::uint64_t * , std::monostate , ByValue ,
			 SameValue >
    S( 1000 );
  const std::size_t cap = S.capacity();
  std::vector< std::uint64_t > a( 1000 ) , b( 1000 );
  for( std::uint64_t i = 0 ; i < 1000 ; ++i ) {
   a[ i ] = b[ i ] = mix( i + 1 );
   CHECK( S.findOrInsertKey( &a[ i ] , S.hash( &a[ i ] ) ).second );
   }
  for( std::uint64_t i = 0 ; i < 1000 ; ++i ) {
   const auto [ q , in ] = S.findOrInsertKey( &b[ i ] , S.hash( &b[ i ] ) );
   CHECK( ! in && q == &a[ i ] && S.findKey( &b[ i ] ) == &a[ i ] );
   }
  CHECK( S.size() == 1000 && S.capacity() == cap && S.rehashes() == 0 );
  S.reserve( 5000 );
  CHECK( S.capacity() >= 10000 && S.rehashes() == 1 && S.consistent() &&
	 S.findKey( &b[ 7 ] ) == &a[ 7 ] );
  }
 }

/// one writer that inserts n keys into T and raises their values, and p
/// readers that look them up meanwhile: a key found stays found, with the
/// value of its insertion or a later one, never less than one seen before
template< class T >
void singleWriterThreads( int p , T & tab , std::uint64_t n )
{
 auto key = []( std::uint64_t i ) { return( i * 0x9E3779B97F4A7C15ULL ); };
 std::atomic< bool > done{ false };
 std::atomic< int > bad{ 0 };
 std::vector< std::thread > R;
 for( int t = 0 ; t < p ; ++t )
  R.emplace_back( [ & , t ] {
   std::vector< std::uint64_t > seen( n , 0 );  // the value seen, plus 1
   std::mt19937_64 g( 5 + t );
   for( bool last = false ; ! last ; ) {
    last = done.load();
    for( int r = 0 ; r < 4096 ; ++r ) {
     const std::uint64_t i = g() % n;
     const auto f = tab.find( key( i ) );
     if( ! f ) {
      bad += seen[ i ] != 0;
      continue;
      }
     // the value of i is i at its insertion, raised by n at each round
     bad += ( *f % n != i ) || ( *f + 1 < seen[ i ] );
     seen[ i ] = *f + 1;
     }
    }
   } );
 for( std::uint64_t i = 0 ; i < n ; ++i )
  bad += ! tab.insert( key( i ) , i );
 for( int round = 0 ; round < 3 ; ++round )
  for( std::uint64_t i = 0 ; i < n ; ++i )
   tab.update( key( i ) , [ n ]( std::uint64_t x ) { return( x + n ); } );
 done = true;
 for( auto & r : R )
  r.join();
 CHECK( bad == 0 && tab.size() == n && tab.consistent() &&
	tab.rehashes() >= 8 );
 for( std::uint64_t i = 0 ; i < n ; ++i )
  bad += tab.find( key( i ) ) != i + 3 * n;
 CHECK( bad == 0 );
 }

// the table of one writer on 1 + p threads, p = 1, 3, 7: the writer grows
// the table from the least vector while the readers read on, and raises
// the values; with EpochClear, several rounds separated by clear()
ADS_TEST( "single-writer-flat-table-threads" )
{
 for( int p : { 1 , 3 , 7 } ) {
  SingleWriterFlatTable< std::uint64_t , std::uint64_t > T;
  singleWriterThreads( p , T , 30000 );
  SingleWriterFlatTable< std::uint64_t , std::uint64_t ,
			 DefaultHash< std::uint64_t > ,
			 std::equal_to< std::uint64_t > , EpochClear<> >
    E;
  for( int round = 0 ; round < 3 ; ++round ) {
   singleWriterThreads( p , E , 20000 );
   E.clear();
   CHECK( E.empty() && E.epoch() == std::uint64_t( round + 2 ) );
   }
  }
 }

/// the map M against std::map on random operations of keys in [ 0 , u )
/// drawn by g: insert, assign, erase, find, lowerBound, upperBound and a
/// scan of up to 8 pairs, the tree checked every 64 steps; the bad answers
template< class M , class G >
int againstStdMap( M & T , typename M::Handle & h ,
		   std::map< typename M::Key , typename M::Value > & R ,
		   G & g ,
		   std::uint64_t u , int steps )
{
 using K = typename M::Key;
 using X = typename M::Value;
 int bad = 0;
 for( int s = 0 ; s < steps ; ++s ) {
  const K k = K( g() % u );
  const X x = X( g() );
  switch( g() % 7 ) {
   case 0:
    bad += h.insert( k , x ) != R.emplace( k , x ).second;
    break;
   case 1:
    bad += h.assign( k , x ) != R.insert_or_assign( k , x ).second;
    break;
   case 2:
   case 3:
    bad += h.erase( k ) != ( R.erase( k ) == 1 );
    break;
   case 4: {
    const auto o = h.find( k );
    const auto r = R.find( k );
    bad +=
      ( r == R.end() ) ? o.has_value() : ( ( ! o ) || ( *o != r->second ) );
    break;
    }
   case 5: {
    const auto lo = h.lowerBound( k );
    const auto up = h.upperBound( k );
    const auto rl = R.lower_bound( k );
    const auto ru = R.upper_bound( k );
    bad +=
      ( rl == R.end() ) ? lo.has_value() : ( lo != std::pair< K , X >( *rl ) );
    bad +=
      ( ru == R.end() ) ? up.has_value() : ( up != std::pair< K , X >( *ru ) );
    break;
    }
   default: {
    auto r = R.lower_bound( k );
    std::size_t calls = h.scan( k , [ & ]( const K & a , const X & b ) {
     bad += ( r == R.end() ) || ( r->first != a ) || ( r->second != b );
     if( r != R.end() )
      ++r;
     return( std::distance( R.lower_bound( k ) , r ) < 8 );
     } );
    bad += calls != std::size_t( std::min< std::ptrdiff_t >(
		      8 , std::distance( R.lower_bound( k ) , R.end() ) ) );
    }
   }
  if( s % 64 == 0 )
   bad += ! T.consistent();
  }
 return( bad );
 }

// the concurrent B+-tree on one thread: the empty map, one pair, a key
// inserted twice and assigned, the extreme keys of 64 and of 32 bits,
// signed and unsigned, an order reversed, random operations against
// std::map on nodes of the least capacity (deep trees, many merges) and of
// the default one, for sizes around the powers of 2, and the erasure of
// all the keys, after which the root is a leaf again
ADS_TEST( "concurrent-btree-map" )
{
 {
  ConcurrentBTreeMap< std::uint64_t , std::uint64_t > T;
  auto h = T.handle();
  CHECK( T.empty() && T.size() == 0 && T.height() == 1 && T.consistent() );
  CHECK( ! h.find( 7 ) && ! h.contains( 0 ) && ! h.erase( 7 ) );
  CHECK( ! h.lowerBound( 0 ) && ! h.upperBound( 0 ) );
  CHECK( h.scan( 0 , []( std::uint64_t , std::uint64_t ) { } ) == 0 );
  CHECK( h.insert( 7 , 1 ) && ! h.insert( 7 , 2 ) && h.find( 7 ) == 1u );
  CHECK( ! h.assign( 7 , 3 ) && h.find( 7 ) == 3u && T.size() == 1 );
  using P = std::pair< std::uint64_t , std::uint64_t >;
  CHECK( h.lowerBound( 7 ) == P( 7 , 3 ) );
  CHECK( h.lowerBound( 0 )->first == 7 && ! h.upperBound( 7 ) );
  CHECK( h.erase( 7 ) && ! h.erase( 7 ) && T.empty() && T.consistent() );
  constexpr std::uint64_t top = ~std::uint64_t( 0 );
  CHECK( h.insert( top , 1 ) && h.insert( 0 , 2 ) && h.find( top ) == 1u );
  CHECK( h.upperBound( 0 )->first == top && ! h.upperBound( top ) );
  CHECK( h.lowerBound( top )->first == top );
  }
 {
  // signed keys of 32 bits, their extremes, on nodes of 4 places
  using I = std::int32_t;
  ConcurrentBTreeMap< I , I , std::less< I > , 64 > T;
  static_assert( decltype( T )::kLeaf == 4 && decltype( T )::kInner == 4 );
  auto h = T.handle();
  const I lo = std::numeric_limits< I >::min() ,
	  hi = std::numeric_limits< I >::max();
  for( I k : { hi , lo , I( 0 ) , I( -1 ) , I( 1 ) , hi - 1 , lo + 1 } )
   CHECK( h.insert( k , k ) );
  std::vector< I > got;
  h.scan( lo , [ &got ]( I k , I ) { got.push_back( k ); } );
  CHECK( got == std::vector< I >( { lo , lo + 1 , -1 , 0 , 1 , hi - 1 ,
				    hi } ) );
  CHECK( h.upperBound( hi - 1 )->first == hi && ! h.upperBound( hi ) );
  CHECK( h.lowerBound( lo )->first == lo && T.consistent() );
  }
 {
  // the order reversed: the scan goes down
  ConcurrentBTreeMap< std::uint32_t , std::uint32_t ,
		      std::greater< std::uint32_t > , 64 >
    T;
  auto h = T.handle();
  for( std::uint32_t k = 0 ; k < 1000 ; ++k )
   CHECK( h.insert( k , k + 1 ) );
  std::uint32_t last = 1000;
  int bad = 0;
  CHECK( h.scan( 999 , [ & ]( std::uint32_t k , std::uint32_t v ) {
   bad += ( k + 1 != last ) || ( v != k + 1 );
   last = k;
   } ) == 1000 );
  CHECK( bad == 0 && h.lowerBound( 1500 )->first == 999 &&
	 h.upperBound( 0 ) == std::nullopt && T.consistent() );
  }
 std::mt19937_64 g( 81 );
 for( std::uint64_t n : { 1ull , 2ull , 3ull , 31ull , 32ull , 33ull , 255ull ,
			  256ull , 257ull , 4095ull , 4096ull , 4097ull } ) {
  ConcurrentBTreeMap< std::uint64_t , std::uint64_t , std::less<> , 64 > S;
  ConcurrentBTreeMap< std::uint64_t , std::uint64_t > D;
  auto hs = S.handle();
  auto hd = D.handle();
  std::map< std::uint64_t , std::uint64_t > RS , RD;
  const int steps = int( std::min< std::uint64_t >( 20 * n + 64 , 30000 ) );
  CHECK( againstStdMap( S , hs , RS , g , 2 * n , steps ) == 0 );
  CHECK( againstStdMap( D , hd , RD , g , 2 * n , steps ) == 0 );
  CHECK( S.size() == RS.size() && D.size() == RD.size() );
  // the keys from 0 to n - 1 in order, then all erased
  for( std::uint64_t k = 0 ; k < n ; ++k ) {
   hs.assign( k , k );
   RS.insert_or_assign( k , k );
   }
  std::vector< std::pair< std::uint64_t , std::uint64_t > > all;
  S.forEach( [ &all ]( std::uint64_t k , std::uint64_t v ) {
   all.emplace_back( k , v );
   } );
  using P = std::pair< std::uint64_t , std::uint64_t >;
  CHECK( ( all == std::vector< P >( RS.begin() , RS.end() ) ) );
  for( const auto & [ k , v ] : RS )
   CHECK( hs.erase( k ) );
  for( int r = 0 ; r < 3 ; ++r )
   hs.erase( 0 );  // the root, with one child, gives way to it
  CHECK( S.empty() && S.consistent() && ( S.height() == 1 ) );
  if( n >= 256 )
   CHECK( hs.counts().splits > 0 && hs.counts().merges > 0 &&
	  hs.counts().shares > 0 );
  }
 }

// the concurrent B+-tree on 2, 4 and 8 threads, on nodes of 4 places and
// of the default ones: each thread inserts, assigns and erases keys of a
// small range, which all the threads share, while a reader checks that
// each scan comes out sorted; then, for each key, the successful
// insertions (by insert() or assign()) and the successful erasures of all
// the threads alternate, so that their difference is 0 or 1 and gives
// whether the key is in the map at the end, and the value of a key there
// is one that a thread wrote; then disjoint keys per thread, inserted and
// all erased but one in 16, the final map being exactly those; under the
// policy of reclamation R
template< std::size_t B , class R = FraserEpochs< 64 > >
void btreeMapThreads( int p )
{
 using M = ConcurrentBTreeMap< std::uint64_t , std::uint64_t ,
			       std::less< std::uint64_t > , B , R >;
 const std::uint64_t u = 512;
 const int steps = int( ADS::test::scaled( 40000 , 4000 ) );
 M T;
 std::vector< std::atomic< std::int64_t > > net( u );
 for( auto & x : net )
  x = 0;
 std::atomic< bool > done{ false };
 std::atomic< int > bad{ 0 };
 std::vector< std::thread > W;
 for( int t = 0 ; t < p ; ++t )
  W.emplace_back( [ & , t ] {
   auto h = T.handle();
   std::mt19937_64 g( 91 + std::uint64_t( t ) );
   for( int s = 0 ; s < steps ; ++s ) {
    const std::uint64_t k = g() % u;
    // the value carries the key, so that a value of another key is seen
    const std::uint64_t x = ( k << 32 ) | std::uint64_t( t );
    switch( g() % 4 ) {
     case 0:
      net[ k ] += h.insert( k , x );
      break;
     case 1:
      net[ k ] += h.assign( k , x );
      break;
     case 2:
      net[ k ] -= h.erase( k );
      break;
     default:
      if( const auto o = h.find( k ) )
       bad += ( *o >> 32 ) != k;
     }
    }
   } );
 std::thread reader( [ & ] {
  auto h = T.handle();
  std::mt19937_64 g( 97 );
  while( ! done.load() ) {
   std::uint64_t last = 0;
   bool first = true;
   h.scan( g() % u , [ & ]( std::uint64_t k , std::uint64_t x ) {
    bad += ( ! first && ( k <= last ) ) || ( ( x >> 32 ) != k );
    last = k;
    first = false;
    } );
   const std::uint64_t k = g() % u;
   if( const auto e = h.lowerBound( k ) )
    bad += ( e->first < k ) || ( e->first >= u );
   if( const auto e = h.upperBound( k ) )
    bad += e->first <= k;
   }
  } );
 for( auto & w : W )
  w.join();
 done = true;
 reader.join();
 CHECK( bad == 0 && T.consistent() );
 auto h = T.handle();
 std::size_t n = 0;
 for( std::uint64_t k = 0 ; k < u ; ++k ) {
  const auto o = h.find( k );
  const std::int64_t d = net[ k ].load();
  CHECK( ( d == 0 || d == 1 ) && ( o.has_value() == ( d == 1 ) ) );
  if( o )
   CHECK( ( *o >> 32 ) == k && ( *o & 0xFFFFFFFFu ) < std::uint64_t( p ) );
  n += std::size_t( d );
  }
 CHECK( T.size() == n );
 // disjoint keys, and a key range of 2^16 so that the tree deepens
 const std::uint64_t m = ADS::test::scaled( 1 << 16 , 1 << 12 );
 W.clear();
 for( int t = 0 ; t < p ; ++t )
  W.emplace_back( [ & , t ] {
   auto hh = T.handle();
   for( std::uint64_t k = std::uint64_t( t ) ; k < m ;
	k += std::uint64_t( p ) )
    bad += ! hh.insert( u + k , k );
   for( std::uint64_t k = std::uint64_t( t ) ; k < m ;
	k += std::uint64_t( p ) )
    if( k % 16 != 0 )
     bad += ! hh.erase( u + k );
   } );
 for( auto & w : W )
  w.join();
 std::vector< std::uint64_t > keys;
 T.forEach( [ & ]( std::uint64_t k , std::uint64_t x ) {
  if( k >= u ) {
   keys.push_back( k );
   bad += x != k - u;
   }
  } );
 std::vector< std::uint64_t > want;
 for( std::uint64_t k = 0 ; k < m ; k += 16 )
  want.push_back( u + k );
 CHECK( bad == 0 && keys == want && T.consistent() );
 }

// on nodes of 4 places, of 1024 bytes and of the default ones, and on
// nodes of 4 places under the epochs that try to advance at every
// retirement, which free the nodes the soonest
ADS_TEST( "concurrent-btree-map-threads" )
{
 for( int p : { 2 , 4 , 8 } ) {
  btreeMapThreads< 64 >( p );
  btreeMapThreads< 1024 >( p );
  btreeMapThreads< 4096 >( p );
  btreeMapThreads< 64 , FraserEpochs< 1 > >( p );
  }
 }

// the scans on the links of the leaves: from each key, up to a limit, on
// nodes of 4 places (one leaf after the other) and of the default ones,
// against std::map; a scan whose function erases each key it gets, which
// sees every key once and in order, and leaves the map empty; and pins
// that nest, with the operations of the handle under them
ADS_TEST( "concurrent-btree-map-scan" )
{
 using M4 =
   ConcurrentBTreeMap< std::uint64_t , std::uint64_t , std::less<> , 64 >;
 using MD = ConcurrentBTreeMap< std::uint64_t , std::uint64_t >;
 static_assert( MD::kLeaf == 253 &&
		MD::kInner == int( std::min< std::size_t >(
				255 , 4056 / ( 8 + sizeof( void * ) ) ) ) );
 auto limits = [ & ]( auto & T , auto & h ,
		      const std::map< std::uint64_t , std::uint64_t > & R ) {
  int bad = 0;
  for( std::uint64_t k = 0 ; k < 1200 ; k += 7 )
   for( std::size_t lim :
	{ std::size_t( 1 ) , std::size_t( 3 ) , std::size_t( 4 ) ,
	  std::size_t( 5 ) , std::size_t( 100 ) , std::size_t( 2000 ) } ) {
    std::vector< std::uint64_t > got , want;
    const std::size_t calls =
      h.scan( k , [ & ]( std::uint64_t a , std::uint64_t v ) {
       got.push_back( a );
       bad += v != 3 * a;
       return( got.size() < lim );
       } );
    for( auto i = R.lower_bound( k ) ;
	 ( i != R.end() ) && ( want.size() < lim ) ; ++i )
     want.push_back( i->first );
    bad += ( got != want ) || ( calls != got.size() );
    }
  return( bad + int( ! T.consistent() ) );
  };
 M4 S;
 MD D;
 auto hs = S.handle();
 auto hd = D.handle();
 std::map< std::uint64_t , std::uint64_t > R;
 for( std::uint64_t k = 0 ; k < 1024 ; k += 1 + ( k % 3 ) ) {
  CHECK( hs.insert( k , 3 * k ) && hd.insert( k , 3 * k ) );
  R.emplace( k , 3 * k );
  }
 CHECK( limits( S , hs , R ) == 0 && limits( D , hd , R ) == 0 );
 // the function erases each key it gets, the leaves merging under the
 // scan
 {
  std::vector< std::uint64_t > got , want;
  int lost = 0;
  hs.scan( 0 , [ & ]( std::uint64_t a , std::uint64_t ) {
   got.push_back( a );
   lost += ! hs.erase( a );
   return( true );
   } );
  for( const auto & [ k , v ] : R )
   want.push_back( k );
  CHECK( got == want && lost == 0 && S.empty() && S.consistent() );
  }
 // pins: nested, with the operations of the handle under them
 {
  typename M4::Handle::Pin a( hs );
  {
   typename M4::Handle::Pin b( hs );
   for( std::uint64_t k = 0 ; k < 512 ; ++k )
    CHECK( hs.insert( k , k ) );
   }
  for( std::uint64_t k = 0 ; k < 512 ; ++k )
   CHECK( hs.erase( k ) );
  CHECK( S.empty() && S.consistent() );
  }
 CHECK( hs.insert( 3 , 9 ) && hs.find( 3 ) == 9u && S.consistent() );
 }

// the observers of a handle: an insertion, an assignment of a key there
// (old and new value), an erasure with its value, nothing for the
// operations that change nothing, and a batch of the handle, which sends
// the net effect per key at its end; with NoObservers the handle holds no
// subject
ADS_TEST( "concurrent-btree-map-observers" )
{
 struct Log
 {
  std::vector< std::string > e;
  void on( const mod::Inserted< int , int , int > & x ) {
   e.push_back( "+" + std::to_string( x.key ) + "=" +
		std::to_string( x.value ) );
   }
  void on( const mod::Erased< int , int , int > & x ) noexcept {
   e.push_back( "-" + std::to_string( x.key ) + "=" +
		std::to_string( x.value ) );
   }
  void on( const mod::Assigned< int , int > & x ) {
   e.push_back( "~" + std::to_string( x.h ) + ":" + std::to_string( x.from ) +
		">" + std::to_string( x.to ) );
   }
  };
 Log o;
 using M = ConcurrentBTreeMap< int , int , std::less< int > , 64 ,
			       FraserEpochs< 64 > , Static< Log > >;
 M T;
 {
  auto h = T.handle( o );
  CHECK( h.insert( 1 , 10 ) && ! h.insert( 1 , 11 ) );
  CHECK( ! h.assign( 1 , 12 ) && h.assign( 2 , 20 ) );
  CHECK( h.erase( 1 ) && ! h.erase( 9 ) );
  CHECK( ( o.e == std::vector< std::string >{ "+1=10" , "~1:10>12" , "+2=20" ,
					      "-1=12" } ) );
  o.e.clear();
  {
   auto b = batch( h );
   h.insert( 5 , 50 );
   h.erase( 5 );
   h.assign( 2 , 21 );
   h.assign( 2 , 22 );
   CHECK( o.e.empty() );
   }
  CHECK( ( o.e == std::vector< std::string >{ "~2:20>22" } ) );
  }
 using N = ConcurrentBTreeMap< int , int >;
 static_assert( N::Handle::Subject::none &&
		std::is_move_constructible_v< N::Handle > );
 // a handle of Dynamic<> moved: no observers, Rebuilt to those of the
 // source, which tells nothing more
 struct Count
 {
  int ins = 0 , reb = 0;
  void on( const mod::Inserted< int , int , int > & ) { ++ins; }
  void on( const mod::Rebuilt & ) noexcept { ++reb; }
  };
 using D = ConcurrentBTreeMap< int , int , std::less< int > , 64 ,
			       FraserEpochs< 64 > , Dynamic<> >;
 static_assert( std::is_move_constructible_v< D::Handle > );
 D U;
 Count c;
 auto g = U.handle();
 g.attach( c );
 CHECK( g.insert( 1 , 1 ) && ( c.ins == 1 ) );
 auto g2 = std::move( g );
 CHECK( ( c.reb == 1 ) && g2.insert( 2 , 2 ) && ( c.ins == 1 ) );
 }

/// an operation of a history of the map: an insertion, an erasure, a
/// lookup or a lowerBound of the key k, with its answer r (the success, the
/// presence, or the key found, -1 for none), between the ticks of its
/// invocation and of its response
struct MapOp
{
 int kind , k , r;
 std::uint64_t inv , res;
 };

/// whether the operations not in done can be linearized after those in
/// done from the set of keys S (a mask of 8 bits), by the search of Wing
/// and Gong, the failures memoized by ( done , S )
bool mapLinearizable(
  const std::vector< MapOp > & h , std::uint32_t done , unsigned S ,
  std::set< std::pair< std::uint32_t , unsigned > > & failed )
{
 const std::uint32_t all = ( std::uint32_t( 1 ) << h.size() ) - 1;
 if( done == all )
  return( true );
 if( failed.count( { done , S } ) )
  return( false );
 std::uint64_t first = ~std::uint64_t( 0 );
 for( std::size_t i = 0 ; i < h.size() ; ++i )
  if( ! ( ( done >> i ) & 1 ) )
   first = std::min( first , h[ i ].res );
 for( std::size_t i = 0 ; i < h.size() ; ++i ) {
  if( ( ( done >> i ) & 1 ) || ( h[ i ].inv > first ) )
   continue;
  const MapOp & o = h[ i ];
  const unsigned bit = 1u << o.k;
  const bool in = S & bit;
  unsigned T = S;
  bool legal = false;
  switch( o.kind ) {
   case 0:  // insert
    legal = o.r == int( ! in );
    T = S | bit;
    break;
   case 1:  // erase
    legal = o.r == int( in );
    T = S & ~bit;
    break;
   case 2:  // find
    legal = o.r == int( in );
    break;
   default: {  // lowerBound
    const unsigned above = S & ~( bit - 1 );
    legal = o.r == ( above ? std::countr_zero( above ) : -1 );
    }
   }
  if( legal &&
      mapLinearizable( h , done | ( std::uint32_t( 1 ) << i ) , T , failed ) )
   return( true );
  }
 failed.insert( { done , S } );
 return( false );
 }

/// short histories of p threads on a fresh map of nodes of 4 places,
/// filled with half of 8 keys, each operation between two ticks of a
/// clock: a linearization exists that explains the answers
ADS_TEST( "concurrent-btree-map-linearizable" )
{
 for( int p : { 2 , 3 , 4 } )
  for( int round = 0 ; round < 300 ; ++round ) {
   const int m = 16 / p;  // operations per thread
   ConcurrentBTreeMap< std::uint64_t , std::uint64_t , std::less<> , 64 > T;
   unsigned S = 0;
   {
    auto h = T.handle();
    std::mt19937_64 g( 300 + std::uint64_t( round ) );
    for( int k = 0 ; k < 8 ; ++k )
     if( g() & 1 ) {
      h.insert( std::uint64_t( k ) , 0 );
      S |= 1u << k;
      }
    }
   std::atomic< std::uint64_t > clock{ 0 };
   std::atomic< int > ready{ 0 };
   std::vector< std::vector< MapOp > > H( static_cast< std::size_t >( p ) );
   std::vector< std::thread > W;
   for( int t = 0 ; t < p ; ++t )
    W.emplace_back( [ & , t ] {
     auto h = T.handle();
     std::mt19937_64 g( 77 + std::uint64_t( round * 8 + t ) );
     ready.fetch_add( 1 );
     while( ready.load() < p ) {
      }
     for( int i = 0 ; i < m ; ++i ) {
      MapOp o{};
      o.kind = int( g() % 4 );
      o.k = int( g() % 8 );
      const std::uint64_t k = std::uint64_t( o.k );
      o.inv = clock.fetch_add( 1 );
      switch( o.kind ) {
       case 0:
	o.r = h.insert( k , 1 );
	break;
       case 1:
	o.r = h.erase( k );
	break;
       case 2:
	o.r = h.contains( k );
	break;
       default: {
	const auto e = h.lowerBound( k );
	o.r = e ? int( e->first ) : -1;
        }
       }
      o.res = clock.fetch_add( 1 );
      H[ std::size_t( t ) ].push_back( o );
      }
     } );
   for( auto & w : W )
    w.join();
   std::vector< MapOp > h;
   for( const auto & v : H )
    h.insert( h.end() , v.begin() , v.end() );
   std::set< std::pair< std::uint32_t , unsigned > > failed;
   CHECK( mapLinearizable( h , 0 , S , failed ) && T.consistent() );
   }
 }

}  // end( namespace )

/*--------------------------------------------------------------------------*/
/*-------------------------------- MAIN ------------------------------------*/
/*--------------------------------------------------------------------------*/

int main( int argc , char ** argv )
{
 return( ADS::test::main( argc , argv ) );
 }

/*--------------------------------------------------------------------------*/
/*------------------------ End File engineered.cpp -------------------------*/
/*--------------------------------------------------------------------------*/
