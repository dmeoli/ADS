/*--------------------------------------------------------------------------*/
/*----------------------- File engineered_search.cpp -----------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * Tests of the structures of the searches in large spaces of states, beyond
 * the book: the table of pointers sized in advance and on huge pages, the
 * heaps whose items are erased and raised by their handles, the pair of
 * indexed heaps by a key and by a bound, the B+-tree as an ordered
 * frontier, the arrays of packed fields and of trits built on the threads
 * of an executor, the Zobrist hash of a state of any range, the backoff of
 * the threads that wait and their placement on the processors, at the
 * level 3 of the contracts.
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

#include "ADS/concurrent/Backoff.h"
#include "ADS/dictionary/CompactKeyTable.h"
#include "ADS/dictionary/EpochTable.h"
#include "ADS/dictionary/PointerTable.h"
#include "ADS/dictionary/RandomHashing.h"
#include "ADS/memory/Arena.h"
#include "ADS/memory/HugePageAllocator.h"
#include "ADS/parallel/Affinity.h"
#include "ADS/parallel/Executor.h"
#include "ADS/parallel/ThreadPool.h"
#include "ADS/priority/IndexedDaryHeap.h"
#include "ADS/priority/IndexedHeapPair.h"
#include "ADS/priority/PairingHeap.h"
#include "ADS/succinct/PackedArray.h"
#include "ADS/tree/BTreeMap.h"

#include <algorithm>
#include <array>
#include <atomic>
#include <bit>
#include <chrono>
#include <deque>
#include <cstddef>
#include <cstdint>
#include <iterator>
#include <limits>
#include <map>
#include <random>
#include <set>
#include <stdexcept>
#include <span>
#include <string>
#include <thread>
#include <type_traits>
#include <tuple>
#include <unordered_map>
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

/// a node of a search: its state and its cost
struct Node
{
 std::uint64_t state;
 int g;
 };

// the places of slotsFor() at the edges of the load factor (0, 11 and 12
// objects, a power of 2 of them, the first n past each doubling), a table
// built with slotsFor( n ) or reserved for n that takes n objects with no
// growth, a reserve() below the size that changes nothing, the places on
// huge pages (the allocator of HugePageAllocator.h) and the hashes biased by
// an owner in their low bits, which the Fibonacci hashing spreads; on the
// places of ADS and on those of Boost
ADS_TEST( "pointer-table-presize" )
{
 using T = PointerTable< Node >;
 CHECK( T::slotsFor( 0 ) == 16 && T::slotsFor( 11 ) == 16 );
 CHECK( T::slotsFor( 12 ) == 32 && T::slotsFor( 22 ) == 32 );
 CHECK( T::slotsFor( 23 ) == 64 );
 static_assert( T::slotsFor( 1 << 20 ) == ( 1 << 21 ) );
 for( std::size_t n = 1 ; n < 100000 ; n = n * 3 + 1 ) {
  const std::size_t m = T::slotsFor( n );
  CHECK( std::has_single_bit( m ) && ( n * 10 <= m * 7 ) );
  CHECK( ( m == 16 ) || ( n * 10 > ( m / 2 ) * 7 ) );  // the least one
  }
 Arena< Node > N;
 for( std::size_t n : { std::size_t( 11 ) , std::size_t( 12 ) ,
			std::size_t( 700 ) , std::size_t( 5000 ) } ) {
  T A( T::slotsFor( n ) );
  T R;
  R.reserve( n );
  const std::size_t ca = A.capacity() , cr = R.capacity();
  // the places of ADS, or those that Boost computes [see PointerTable.h]
  CHECK( ADS_POINTERTABLE_BOOST || cr == T::slotsFor( n ) );
  for( std::uint64_t s = 0 ; s < n ; ++s )
   for( T * t : { &A , &R } )
    t->find_or_insert( s , splitmix64( s ) ,
		       [ & ]( void ) { return( N.make( Node{ s , 0 } ) ); } );
  CHECK( A.capacity() == ca && R.capacity() == cr );
  CHECK( A.size() == n && R.size() == n );
  R.reserve( 1 );  // below the size: no change
  CHECK( R.capacity() == cr && R.size() == n );
  }
 const std::size_t n = test::scaled< std::size_t >( 200000 , 5000 );
 PointerTable< Node , StateEqual , HugePageAllocator< std::byte > > H(
   T::slotsFor( n ) );
 const std::size_t c = H.capacity();
 std::vector< Node * > P( n );
 for( std::uint64_t s = 0 ; s < n ; ++s ) {  // the hashes of owner 3
  const std::uint64_t h = ( splitmix64( s ) << 3 ) | 3;  // of 8
  H.prefetch( h );
  const auto [ p , fresh ] = H.find_or_insert(
    s , h , [ & ]( void ) { return( N.make( Node{ s , 3 } ) ); } );
  CHECK( fresh && p->state == s );
  P[ s ] = p;
  }
 CHECK( H.capacity() == c && H.size() == n );
 for( std::uint64_t s = 0 ; s < n ; s += 7 ) {
  const std::uint64_t h = ( splitmix64( s ) << 3 ) | 3;
  CHECK( H.find( s , h ) == P[ s ] );
  CHECK(
    ! H.find_or_insert(
	 s , h ,
	 [ & ]( void ) { return( static_cast< Node * >( nullptr ) ); } )
	.second );
  }
 }

// the indexed heap against a map of the keys on random pushes, decreases,
// increases, updates either way and to the same key, erasures of the root,
// of the last item and of the middle, and pops; the edges: an erasure that
// empties the heap, the last item put in the hole of the root and of a leaf,
// and the contracts of increase(), update() and erase()
ADS_TEST( "indexed-heap-erase" )
{
 for( unsigned run = 0 ; run < 2 ; ++run ) {
  constexpr int n = 300;
  IndexedDaryHeap< int > H( n );
  std::map< int , int > K;  // id -> key
  std::mt19937 g( 3 + run );
  auto least = [ & ]( void ) {
   int b = K.begin()->second;
   for( const auto & e : K )
    b = std::min( b , e.second );
   return( b );
   };
  for( int op = 0 ; op < 20000 ; ++op ) {
   const int id = int( g() % n );
   const int k = int( g() % 1000 ) - 500;
   const unsigned c = g() % 7;
   if( ! H.contains( id ) ) {
    if( c < 5 ) {
     H.push( id , k );
     K[ id ] = k;
     }
    }
   else if( c == 0 ) {
    const int d = std::min( k , K[ id ] );
    H.decrease( id , d );
    K[ id ] = d;
    }
   else if( c == 1 ) {
    const int u = std::max( k , K[ id ] );
    H.increase( id , u );
    K[ id ] = u;
    }
   else if( c == 2 ) {
    H.update( id , k );
    K[ id ] = k;
    }
   else if( c == 3 ) {
    H.update( id , K[ id ] );
    }  // the same key
   else if( c == 4 ) {
    H.erase( id );
    K.erase( id );
    }
   else if( c == 5 ) {  // the root itself
    const int r = H.top().id;
    H.erase( r );
    K.erase( r );
    }
   else {
    const auto e = H.pop();
    CHECK( K.count( e.id ) && K[ e.id ] == e.key );
    K.erase( e.id );
    }
   CHECK( H.size() == K.size() );
   if( ! K.empty() ) {
    CHECK( H.top().key == least() );
    CHECK( H.key( H.top().id ) == H.top().key );
    }
   }
  for( const auto & e : K )
   CHECK( H.contains( e.first ) );
  }
 IndexedDaryHeap< int , 2 > B( 8 );                // the holes, by hand:
 for( int k : { 0 , 1 , 100 , 2 , 3 , 101 , 102 , 4 } )  // the places in
  B.push( k < 100 ? k : k - 95 , k );              // the order of the pushes
 B.erase( 6 );                                    // the key 101: the last
 CHECK( B.key( 5 ) == 100 && B.size() == 7 );     // item, 4, goes up
 std::vector< int > O;
 IndexedDaryHeap< int , 2 > C = B;
 while( ! C.empty() )
  O.push_back( C.pop().key );
 CHECK( O == std::vector< int >( { 0 , 1 , 2 , 3 , 4 , 100 , 102 } ) );
 B.erase( 7 );  // the last item itself
 B.erase( 0 );  // the root: 100 sinks
 CHECK( B.top().id == 1 && B.size() == 5 );
 while( ! B.empty() )
  B.erase( B.top().id );
 CHECK( B.empty() );
 CHECK_THROWS( B.erase( 1 ) , contract_violation );
 CHECK_THROWS( B.update( 1 , 0 ) , contract_violation );
 B.push( 1 , 5 );
 CHECK_THROWS( B.increase( 1 , 4 ) , contract_violation );
 CHECK_THROWS( B.decrease( 1 , 6 ) , contract_violation );
 B.increase( 1 , 5 );  // not less: allowed
 CHECK( B.key( 1 ) == 5 );
 B.erase( 1 );
 CHECK( B.empty() && ! B.contains( 1 ) );
 }

// the ids of the indexed heap raised by grow() while it holds items, one by
// one as a search numbers its nodes and by jumps, from an empty range:
// against a map of the keys, the items kept and the new ids absent, then
// pushed, decreased and popped; 2^16 ids added one at a time to a heap
// that holds them all; grow() to the same range keeps all, below it
// violates the contract, and reset() still empties the heap
ADS_TEST( "indexed-heap-grow" )
{
 IndexedDaryHeap< int > H;
 CHECK( H.ids() == 0 && H.empty() );
 std::map< int , int > K;  // id -> key
 std::mt19937 g( 11 );
 for( int n = 0 ; n < 20000 ; ) {
  const int m = g() % 5 ? n + 1 : n + 1 + int( g() % 300 );
  H.grow( m );
  CHECK( H.ids() == m && H.size() == K.size() );
  for( int id = n ; id < m ; ++id )
   CHECK( ! H.contains( id ) );
  n = m;
  const int id = n - 1 , k = int( g() % 1000 );
  H.push( id , k );  // the new id
  K[ id ] = k;
  const int o = int( g() % unsigned( n ) );  // an old one
  if( H.contains( o ) ) {
   const int d = std::min( K[ o ] , int( g() % 1000 ) );
   H.decrease( o , d );
   K[ o ] = d;
   }
  if( g() % 3 == 0 ) {
   const auto e = H.pop();
   CHECK( K.count( e.id ) && K[ e.id ] == e.key );
   K.erase( e.id );
   }
  if( ! K.empty() ) {
   int b = K.begin()->second;
   for( const auto & e : K )
    b = std::min( b , e.second );
   CHECK( H.top().key == b );
   }
  }
 for( const auto & e : K )
  CHECK( H.contains( e.first ) && H.key( e.first ) == e.second );
 IndexedDaryHeap< int > G( 1 );  // one id at a time
 G.push( 0 , 5 );
 constexpr int N = 1 << 16;
 for( int n = 2 ; n <= N ; ++n ) {
  G.grow( n );
  G.push( n - 1 , n % 2 ? -n : n );
  }
 CHECK( G.size() == std::size_t( N ) && G.top().key == -( N - 1 ) );
 CHECK( G.key( 0 ) == 5 && G.key( N - 1 ) == N );
 G.grow( G.ids() );  // the same range
 CHECK( G.size() == std::size_t( N ) && G.ids() == N );
 CHECK_THROWS( G.grow( 5 ) , contract_violation );
 G.reset( 3 );
 CHECK( G.empty() && G.ids() == 3 && ! G.contains( 2 ) );
 }

// the pairing heap, two-pass and auxiliary, against a set of ( priority ,
// id ) on random insertions, deletions of the minimum, decreases,
// increases, updates and erasures by handle; the erasure of the root, of
// the least item of the list beside the root, of the root when it is not
// the least, of a leaf and of the last item, an increase of the root and
// of the minimum, all at the level 3 of the contracts, which checks the
// order and the links after each operation on heaps of up to 1024 nodes
template< bool Aux >
void pairingErase( unsigned seed )
{
 using H = PairingHeap< int , int , Aux >;
 H Q;
 std::set< std::pair< int , int > > R;  // ( priority , id )
 std::unordered_map< int , typename H::Handle > h;
 std::unordered_map< int , int > p;
 std::mt19937 g( seed );
 int next = 0;
 auto drop = [ & ]( int id ) {
  R.erase( { p[ id ] , id } );
  h.erase( id );
  p.erase( id );
  };
 auto any = [ & ]( void ) {  // an id in the heap
  auto it = h.begin();
  std::advance( it , g() % h.size() );
  return( it->first );
  };
 for( int op = 0 ; op < 6000 ; ++op ) {
  const unsigned c = R.empty() ? 0 : g() % 8;
  const int k = int( g() % 200 );
  if( c <= 1 ) {
   const int id = next++;
   h[ id ] = Q.insert( id , k );
   p[ id ] = k;
   R.emplace( k , id );
   }
  else if( c == 2 ) {
   const int q = Q.minPriority();
   CHECK( q == R.begin()->first );
   const int id = Q.deleteMin();
   CHECK( p[ id ] == q );
   drop( id );
   }
  else if( c == 3 ) {
   const int id = any() , d = std::min( k , p[ id ] );
   Q.decrease( h[ id ] , d );
   R.erase( { p[ id ] , id } );
   R.emplace( p[ id ] = d , id );
   }
  else if( c == 4 ) {
   const int id = any() , u = std::max( k , p[ id ] );
   Q.increase( h[ id ] , u );
   R.erase( { p[ id ] , id } );
   R.emplace( p[ id ] = u , id );
   }
  else if( c == 5 ) {
   const int id = any();
   Q.update( h[ id ] , k );
   R.erase( { p[ id ] , id } );
   R.emplace( p[ id ] = k , id );
   }
  else if( c == 6 ) {
   const int id = any();
   CHECK( Q.erase( h[ id ] ) == id );
   drop( id );
   }
  else {  // the minimum, by handle
   const int id = Q.min();
   CHECK( p[ id ] == R.begin()->first );
   if( g() % 2 ) {
    CHECK( Q.erase( h[ id ] ) == id );
    drop( id );
    }
   else {
    Q.increase( h[ id ] , p[ id ] + 1 + k );
    R.erase( { p[ id ] , id } );
    R.emplace( p[ id ] += 1 + k , id );
    }
   }
  CHECK( std::size_t( Q.size() ) == R.size() );
  if( ! R.empty() )
   CHECK( Q.minPriority() == R.begin()->first );
  }
 while( ! R.empty() ) {  // emptied by erasures
  const int id = any();
  CHECK( Q.erase( h[ id ] ) == id );
  drop( id );
  if( ! R.empty() )
   CHECK( Q.minPriority() == R.begin()->first );
  }
 CHECK( Q.empty() );
 auto a = Q.insert( 1 , 10 );  // one item: the root
 Q.increase( a , 20 );
 CHECK( Q.minPriority() == 20 );
 auto b = Q.insert( 2 , 5 );
 auto c = Q.insert( 3 , 30 );
 CHECK( Q.erase( b ) == 2 && Q.min() == 1 );  // the least
 CHECK( Q.erase( a ) == 1 && Q.min() == 3 );  // the root, alone
 CHECK_THROWS( Q.increase( c , 29 ) , contract_violation );
 CHECK( Q.erase( c ) == 3 && Q.empty() );
 }

ADS_TEST( "pairing-heap-erase" )
{
 pairingErase< false >( 1 );
 pairingErase< true >( 2 );
 PairingHeap< int , int , true > A;  // the root not the least
 auto r = A.insert( 0 , 50 );       // the root
 auto x = A.insert( 1 , 10 );       // the least, in the list
 A.insert( 2 , 70 );
 CHECK( A.min() == 1 );
 CHECK( A.erase( r ) == 0 && A.min() == 1 );  // the list goes on
 A.increase( x , 90 );
 CHECK( A.min() == 2 && A.size() == 2 );
 auto y = A.insert( 3 , 80 );  // in the list, no child
 CHECK( A.erase( y ) == 3 && A.min() == 2 && A.size() == 2 );
 }

// the intrusive pairing heap: 8 heaps on the nodes of one array, against
// a multiset per heap, on random inserts, erasures anywhere and moves of a
// node from one heap to another; ties of the priorities, the heap of one
// node, its root erased, the extreme priorities and the contracts
ADS_TEST( "intrusive-pairing-heap" )
{
 struct N
 {
  long long priority = 0;
  N * child = nullptr;
  N * next = nullptr;
  N * prev = nullptr;
  };
 constexpr int n = 1024 , H = 8;
 std::vector< N > X( n );
 std::vector< int > in( n , -1 );  // the heap of each node
 std::vector< IntrusivePairingHeap< N > > Q( H );
 std::vector< std::multiset< std::pair< long long , int > > > R( H );
 std::mt19937 g( 23 );
 auto out = [ & ]( int i ) {
  Q[ in[ i ] ].erase( &X[ i ] );
  R[ in[ i ] ].erase( { X[ i ].priority , i } );
  in[ i ] = -1;
  };
 for( int op = 0 ; op < 200000 ; ++op ) {
  const int i = int( g() % n ) , h = int( g() % H );
  if( in[ i ] >= 0 )
   out( i );
  if( g() % 4 != 0 ) {  // into h, often a tie
   X[ i ].priority = op % 97 == 0 ? std::numeric_limits< long long >::min()
				  : ( long long )( g() % 64 );
   Q[ h ].insert( &X[ i ] );
   R[ h ].emplace( X[ i ].priority , i );
   in[ i ] = h;
   }
  for( int k = 0 ; k < H ; ++k ) {
   CHECK( Q[ k ].empty() == R[ k ].empty() );
   if( ! R[ k ].empty() )
    CHECK( Q[ k ].min()->priority == R[ k ].begin()->first );
   }
  }
 for( int k = 0 ; k < H ; ++k )  // emptied by the least
  while( ! Q[ k ].empty() )
   out( int( Q[ k ].min() - X.data() ) );
 CHECK( std::all_of( R.begin() , R.end() ,
		     []( const auto & S ) { return( S.empty() ); } ) );
 IntrusivePairingHeap< N > A;  // one node, then its root erased
 X[ 0 ].priority = std::numeric_limits< long long >::max();
 A.insert( &X[ 0 ] );
 CHECK( A.min() == &X[ 0 ] );
 A.erase( &X[ 0 ] );
 CHECK( A.empty() && ! X[ 0 ].child && ! X[ 0 ].next && ! X[ 0 ].prev );
 CHECK_THROWS( ( void )A.min() , contract_violation );
 }

// the pair of heaps against two sets, by the key and by the bound, on
// random pushes, updates, erasures, pops by the key and by the bound;
// ties of the keys and of the bounds, an update to the same values, the
// last id taken out by each way, and the contracts
ADS_TEST( "indexed-heap-pair" )
{
 constexpr int n = 200;
 IndexedHeapPair< std::pair< int , int > , int > Q( n );
 std::set< std::tuple< int , int , int > > SK;  // key , id
 std::set< std::pair< int , int > > SB;        // bound , id
 std::vector< std::pair< int , int > > key( n );
 std::vector< int > bound( n );
 std::mt19937 g( 11 );
 auto out = [ & ]( int id ) {
  SK.erase( { key[ id ].first , key[ id ].second , id } );
  SB.erase( { bound[ id ] , id } );
  };
 for( int op = 0 ; op < 20000 ; ++op ) {
  const int id = int( g() % n );
  const std::pair< int , int > k( int( g() % 20 ) , -int( g() % 5 ) );
  const int b = int( g() % 30 );
  const unsigned c = g() % 6;
  if( ! Q.contains( id ) ) {
   if( c < 4 ) {
    Q.push( id , k , b );
    key[ id ] = k;
    bound[ id ] = b;
    SK.emplace( k.first , k.second , id );
    SB.emplace( b , id );
    }
   }
  else if( c == 0 ) {
   out( id );
   Q.update( id , k , b );
   key[ id ] = k;
   bound[ id ] = b;
   SK.emplace( k.first , k.second , id );
   SB.emplace( b , id );
   }
  else if( c == 1 )
   Q.update( id , key[ id ] , bound[ id ] );
  else if( c == 2 ) {
   Q.erase( id );
   out( id );
   }
  else if( ( c == 3 ) && ! Q.empty() ) {
   const int t = Q.pop();
   CHECK(
     std::pair( key[ t ].first , key[ t ].second ) ==
     std::pair( std::get< 0 >( *SK.begin() ) ,
		std::get< 1 >( *SK.begin() ) ) );
   out( t );
   }
  else if( ! Q.empty() ) {
   const int t = Q.popMinBound();
   CHECK( bound[ t ] == SB.begin()->first );
   out( t );
   }
  CHECK( Q.size() == SK.size() && SK.size() == SB.size() );
  if( ! Q.empty() ) {
   CHECK( Q.minBound() == SB.begin()->first );
   CHECK( Q.bound( Q.minBoundId() ) == Q.minBound() );
   CHECK( Q.topKey().first == std::get< 0 >( *SK.begin() ) &&
	  Q.topKey().second == std::get< 1 >( *SK.begin() ) );
   CHECK( Q.key( Q.top() ) == Q.topKey() );
   }
  }
 Q.clear();
 CHECK( Q.empty() );
 CHECK_THROWS( ( void )Q.pop() , contract_violation );
 CHECK_THROWS( ( void )Q.popMinBound() , contract_violation );
 CHECK_THROWS( Q.erase( 3 ) , contract_violation );
 CHECK_THROWS( Q.update( 3 , { 0 , 0 } , 0 ) , contract_violation );
 Q.push( 3 , { 1 , 0 } , 9 );
 CHECK_THROWS( Q.push( 3 , { 1 , 0 } , 9 ) , contract_violation );
 CHECK_THROWS( Q.push( n , { 1 , 0 } , 9 ) , contract_violation );
 CHECK( Q.top() == 3 && Q.minBoundId() == 3 && Q.pop() == 3 );
 CHECK( Q.empty() );
 IndexedHeapPair< int > E( 0 );  // no id at all
 CHECK( E.empty() && E.ids() == 0 );
 }

// the B+-tree as the ordered frontier of a search, keyed by ( f , -g ,
// id ): the first items from the least read in order and erased by their
// iterators while reading, against a set; the erasure of the first item,
// of the last, of every item from the least on, and lowerBound() on a key
// with no item, the tree emptied and filled again
ADS_TEST( "ordered-frontier" )
{
 using Key = std::tuple< int , int , int >;
 BTreeMap< Key , char , std::less< Key > , 256 > T;
 std::set< Key > R;
 std::mt19937 g( 21 );
 int id = 0;
 for( int round = 0 ; round < 60 ; ++round ) {
  for( int i = 0 ; i < 200 ; ++i ) {
   const Key k( int( g() % 50 ) , -int( g() % 10 ) , id++ );
   CHECK( T.insert( k , 0 ) );
   R.insert( k );
   }
  auto t = T.begin();  // the first 64, every
  auto r = R.begin();  // third one erased
  for( int i = 0 ; ( i < 64 ) && ( t != T.end() ) ; ++i ) {
   CHECK( r != R.end() && ( *t ).first == *r );
   if( i % 3 == 0 ) {
    t = T.erase( t );
    r = R.erase( r );
    }
   else {
    ++t;
    ++r;
    }
   }
  CHECK( T.size() == R.size() );
  if( round % 10 == 9 ) {  // the last one
   auto l = std::ranges::prev( T.end() );
   CHECK( ( *l ).first == *R.rbegin() );
   CHECK( T.erase( l ) == T.end() );
   R.erase( std::prev( R.end() ) );
   }
  const Key probe( int( g() % 50 ) , 1 , 0 );  // g = -1: no such key
  auto lb = T.lowerBound( probe );
  auto rb = R.lower_bound( probe );
  CHECK( ( lb == T.end() ) == ( rb == R.end() ) );
  if( rb != R.end() )
   CHECK( ( *lb ).first == *rb );
  }
 while( T.begin() != T.end() ) {  // all, from the least on
  CHECK( ( *T.begin() ).first == *R.begin() );
  T.erase( T.begin() );
  R.erase( R.begin() );
  }
 CHECK( T.empty() && R.empty() );
 T.insert( Key( 1 , 2 , 3 ) , 0 );
 CHECK( T.size() == 1 && std::get< 2 >( ( *T.begin() ).first ) == 3 );
 }

/// the checks of a PackedArray< B , S > against a vector of the values
template< unsigned B , bool S >
void packedArray( void )
{
 using P = PackedArray< B , S >;
 constexpr std::uint64_t M = P::MAX;
 std::mt19937_64 g( B );
 for( std::size_t n : { std::size_t( 0 ) , std::size_t( 1 ) , P::PER - 1 ,
			P::PER ,
			P::PER + 1 , 3 * P::PER + 5 } ) {
  P A( n , M );  // all ones but past n
  CHECK( A.size() == n && A.words().size() == ( n + P::PER - 1 ) / P::PER );
  for( std::size_t i = 0 ; i < n ; ++i )
   CHECK( A[ i ] == M );
  if( n % P::PER )
   CHECK( ( A.words().back() >> ( ( n % P::PER ) * B ) ) == 0 );
  std::vector< std::uint64_t > R( n , M );
  for( int k = 0 ; k < 200 && n ; ++k ) {
   const std::size_t i = g() % n;
   const std::uint64_t v = g() & M;
   CHECK( ! A.set( i , v ) );
   R[ i ] = v;
   }
  for( std::size_t i = 0 ; i < n ; ++i )
   CHECK( A.get( i ) == R[ i ] );
  CHECK_THROWS( ( void )A.get( n ) , contract_violation );
  P C;  // the same, by push_back
  for( std::uint64_t v : R )
   C.push_back( v );
  CHECK( C == A );
  }
 if constexpr( B < 32 ) {  // a value too large
  P A( 3 );
  if constexpr( S ) {
   CHECK( A.set( 1 , M + 1 ) && A.get( 1 ) == M && A.clamped() == 1 );
   CHECK( A.get( 0 ) == 0 && A.get( 2 ) == 0 );
   A.push_back( ~std::uint64_t( 0 ) );
   CHECK( A.get( 3 ) == M && A.clamped() == 2 );
   P F( 5 , M + 7 );
   CHECK( F.get( 4 ) == M && F.clamped() == 5 );
   }
  else {
   CHECK_THROWS( A.set( 1 , M + 1 ) , contract_violation );
   CHECK_THROWS( A.push_back( M + 1 ) , contract_violation );
   CHECK_THROWS( P( 2 , M + 1 ) , contract_violation );
   CHECK( A.get( 1 ) == 0 && A.size() == 3 && A.clamped() == 0 );
   }
  }
 // the parallel construction, on executors of 1, 3 and 8 threads, equal
 // to the sequential one; the blocks of 2048 words make many of them
 const std::size_t n = test::scaled< std::size_t >( 2048 * P::PER * 9 + 3 ,
						    4096 * P::PER / 64 + 3 );
 auto f = [ & ]( std::size_t i ) {
  return( splitmix64( i ) % ( S && ( B < 32 ) ? 2 * M + 2 : M + 1 ) );
  };
 P Q;
 std::size_t over = 0;
 for( std::size_t i = 0 ; i < n ; ++i ) {
  over += f( i ) > M;
  Q.push_back( f( i ) );
  }
 CHECK( Q.clamped() == ( S ? over : 0 ) );
 Sequential s;
 CHECK( P( s , n , f ) == Q );
 for( std::size_t p : { 1 , 3 , 8 } ) {
  ThreadPool pool( p );
  P W( pool , n , f );
  CHECK( W == Q && W.clamped() == Q.clamped() );
  if constexpr( ! S && ( B < 32 ) )  // a value too large, in a
   CHECK_THROWS( P( pool , n ,
		    [ & ]( std::size_t i ) {  // worker
		     return( i == n / 2 ? M + 1 : 0 );
		     } ) ,
		 contract_violation );
  }
 P Z( s , 0 , f );
 CHECK( Z.empty() && Z.words().empty() );
 }

// the packed arrays of 1, 2, 4, 8, 16 and 32 bits, plain and saturated:
// the lengths 0, 1, a word less one, a word, a word and one, against a
// vector on random sets; the bits past the last field 0 after a fill of
// ones, push_back() equal to set(), a value too large clamped and counted
// or a violation of the contract, also in a worker of the parallel
// construction, which is equal to the sequential one on every executor
ADS_TEST( "packed-array" )
{
 packedArray< 1 , false >();
 packedArray< 2 , false >();
 packedArray< 4 , false >();
 packedArray< 8 , false >();
 packedArray< 16 , false >();
 packedArray< 32 , false >();
 packedArray< 1 , true >();
 packedArray< 4 , true >();
 packedArray< 8 , true >();
 packedArray< 32 , true >();
 CHECK( PackedArray< 2 >( 33 ).bytes() == 16 );  // 32 fields a word
 }

// the trits, five to a byte: every length up to 12 against a vector on
// random sets, a fill of 2s (the byte 242 and the digits past the end 0),
// a value 3 refused, push_back() equal to set(), 1.6 bits per value, the
// parallel construction equal to the sequential one on every executor
ADS_TEST( "trit-array" )
{
 std::mt19937 g( 5 );
 for( std::size_t n = 0 ; n <= 12 ; ++n ) {
  TritArray A( n , 2 );
  CHECK( A.size() == n && A.bytes() == ( n + 4 ) / 5 );
  if( n >= 5 )
   CHECK( A.data()[ 0 ] == 242 );
  for( std::size_t i = 0 ; i < n ; ++i )
   CHECK( A[ i ] == 2 );
  std::vector< unsigned > R( n , 2 );
  for( int k = 0 ; k < 100 && n ; ++k ) {
   const std::size_t i = g() % n;
   const unsigned v = g() % 3;
   A.set( i , v );
   R[ i ] = v;
   for( std::size_t j = 0 ; j < n ; ++j )
    CHECK( A.get( j ) == R[ j ] );
   }
  TritArray C;
  for( unsigned v : R )
   C.push_back( v );
  CHECK( C == A );
  CHECK_THROWS( ( void )A.get( n ) , contract_violation );
  }
 TritArray A( 4 );
 CHECK_THROWS( A.set( 0 , 3 ) , contract_violation );
 CHECK_THROWS( A.push_back( 3 ) , contract_violation );
 CHECK_THROWS( TritArray( 2 , 3 ) , contract_violation );
 CHECK( A.get( 0 ) == 0 && A.size() == 4 );
 const std::size_t n =
   test::scaled< std::size_t >( 16384 * 5 * 7 + 4 , 16384 * 2 + 4 );
 auto f = []( std::size_t i ) { return( unsigned( splitmix64( i ) % 3 ) ); };
 TritArray Q;
 for( std::size_t i = 0 ; i < n ; ++i )
  Q.push_back( f( i ) );
 CHECK( Q.bytes() * 5 >= n && Q.bytes() * 5 < n + 5 );
 Sequential s;
 CHECK( TritArray( s , n , f ) == Q );
 for( std::size_t p : { 1 , 3 , 8 } ) {
  ThreadPool pool( p );
  CHECK( TritArray( pool , n , f ) == Q );
  CHECK_THROWS(
    TritArray( pool , n ,
	       [ & ]( std::size_t i ) { return( i == n - 1 ? 3u : 0u ); } ) ,
    contract_violation );
  }
 }

// the Zobrist hash of a state as a vector, an array and a span, the same
// words; the update of a move of the sliding tiles (the blank and a tile
// swap places) equal to the hash computed again, and a span of the wrong
// size refused
ADS_TEST( "zobrist-ranges" )
{
 ZobristTable Z( 9 , 9 , 3 );
 std::array< std::uint8_t , 9 > S = { 1 , 2 , 3 , 4 , 5 , 6 , 7 , 8 , 0 };
 const std::vector< int > V( S.begin() , S.end() );
 const std::uint64_t h = Z.hash( S );
 CHECK( h == Z.hash( V ) && h == Z.hash( std::span( S ) ) );
 std::uint64_t u = h;  // the blank goes up
 u = Z.update( u , 8 , 0 , 6 );
 u = Z.update( u , 5 , 6 , 0 );
 std::swap( S[ 5 ] , S[ 8 ] );
 CHECK( u == Z.hash( S ) && u != h );
 CHECK_THROWS( ( void )Z.hash( std::span( S ).first( 8 ) ) ,
	       contract_violation );
 }

// the steps of the backoff: S + 1 calls that spin, then yields, a reset
// that spins again, S = 0 (one call spins) and S out of [ 0 , 16 ]; four
// threads that wait with it for a flag set by a fifth one, each counting
// once
ADS_TEST( "backoff-threads" )
{
 for( int S : { 0 , 3 , 6 } ) {
  Backoff b( S );
  for( int k = 0 ; k <= S ; ++k ) {
   CHECK( b.spinning() && b.step() == k );
   b.pause();
   }
  CHECK( ! b.spinning() );
  b.pause();  // a yield
  CHECK( ! b.spinning() && b.step() == S + 1 );
  b.reset();
  CHECK( b.spinning() && b.step() == 0 );
  }
 CHECK_THROWS( Backoff( -1 ) , contract_violation );
 CHECK_THROWS( Backoff( 17 ) , contract_violation );
 std::atomic< bool > go{ false };
 std::atomic< int > done{ 0 };
 std::vector< std::thread > T;
 for( int t = 0 ; t < 4 ; ++t )
  T.emplace_back( [ & ]( void ) {
   Backoff b;
   while( ! go.load( std::memory_order_acquire ) )
    b.pause();
   done.fetch_add( 1 , std::memory_order_relaxed );
   } );
 std::thread s( [ & ]( void ) {
  std::this_thread::sleep_for( std::chrono::milliseconds( 20 ) );
  go.store( true , std::memory_order_release );
  } );
 s.join();
 for( auto & t : T )
  t.join();
 CHECK( done.load() == 4 );
 }

// the processors of the process sorted and distinct, as many as
// availableCpus() where the placement exists (with hwloc, always); a thread
// pinned to the processor i mod c runs there, for i past the count too, and
// pinThread() is false where the placement does not exist
ADS_TEST( "affinity" )
{
 const std::vector< int > & C = affinityCpus();
#if defined( ADS_WITH_HWLOC )
 CHECK( ! C.empty() );
#endif
 CHECK( std::is_sorted( C.begin() , C.end() ) );
 CHECK( std::adjacent_find( C.begin() , C.end() ) == C.end() );
 CHECK( &C == &affinityCpus() );  // computed once
 if( C.empty() ) {
  CHECK( ! pinThread( 0 ) );
  return;
  }
 CHECK( availableCpus() == C.size() );
 for( unsigned i : { 0u , 1u , unsigned( C.size() ) , 1000u } ) {
  bool ok = false;
  int cpu = -2;
  std::thread t( [ & ]( void ) {
   ok = pinThread( i );
   cpu = currentCpu();
   } );
  t.join();
  if( ok )
   CHECK( cpu == C[ i % C.size() ] );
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

// the ternary array of the bytes of another one, five values a byte, for
// sizes around the multiples of 5 and of 32, empty included; the bytes
// refused: too few or too many, one of 243 or more, digits past the last
// value
ADS_TEST( "trit-array-bytes" )
{
 for( std::size_t n : { 0 , 1 , 4 , 5 , 6 , 31 , 32 , 33 , 1000 } ) {
  TritArray a( n );
  for( std::size_t i = 0 ; i < n ; ++i )
   a.set( i , unsigned( ( i * 7 + i / 3 ) % 3 ) );
  const TritArray b( std::span< const std::uint8_t >( a.data() ) , n );
  CHECK( ( b == a ) && ( b.size() == n ) );
  }
 const auto make = []( std::vector< std::uint8_t > y , std::size_t n ) {
  return( TritArray( std::span< const std::uint8_t >( y ) , n ) );
  };
 const TritArray c = make( { 242 , 2 } , 6 );
 CHECK( ( c.get( 0 ) == 2 ) && ( c.get( 4 ) == 2 ) && ( c.get( 5 ) == 2 ) );
 CHECK_THROWS( ( make( { 1 , 2 } , 4 ) ) , std::invalid_argument );
 CHECK_THROWS( ( make( {} , 1 ) ) , std::invalid_argument );
 CHECK_THROWS( ( make( { 243 } , 5 ) ) , std::invalid_argument );
 CHECK_THROWS( ( make( { 242 , 3 } , 6 ) ) , std::invalid_argument );
 }

// the visit of the first ids of the indexed heap pair in place: the ids of
// the k least keys in order for k from 1 past the size, a visit stopped by
// its function, the queue unchanged, an id chosen by the visit and erased,
// the keys in nondecreasing order under ties, and the empty queue
ADS_TEST( "indexed-heap-pair-visit" )
{
 IndexedHeapPair< int , int > q( 64 );
 CHECK( q.forEachUpTo( 5 , []( int ) { } ) == 0 );
 std::vector< int > byKey( 64 );
 for( int id = 0 ; id < 64 ; ++id ) {
  const int k = ( id * 37 ) % 64;  // distinct keys
  q.push( id , k , -id );
  byKey[ std::size_t( k ) ] = id;
  }
 for( std::size_t k : { 1 , 2 , 5 , 63 , 64 , 100 } ) {
  std::vector< int > seen;
  const std::size_t m =
    q.forEachUpTo( k , [ & ]( int id ) { seen.push_back( id ); } );
  CHECK( ( m == std::min< std::size_t >( k , 64 ) ) && ( seen.size() == m ) );
  for( std::size_t i = 0 ; i < m ; ++i )
   CHECK( seen[ i ] == byKey[ i ] );
  }
 std::vector< int > seen;
 const std::size_t m = q.forEachUpTo( 10 , [ & ]( int id ) {
  seen.push_back( id );
  return( seen.size() < 3 );
  } );
 CHECK( ( m == 3 ) && ( q.size() == 64 ) );
 q.erase( seen[ 2 ] );
 std::vector< int > order;
 while( ! q.empty() )
  order.push_back( q.pop() );
 std::vector< int > want( byKey );
 want.erase( want.begin() + 2 );
 CHECK( order == want );
 IndexedHeapPair< int , int > t( 16 );
 for( int id = 0 ; id < 16 ; ++id )
  t.push( id , id / 4 , 0 );
 int last = -1;
 CHECK( t.forEachUpTo( 16 , [ & ]( int id ) {
  CHECK( t.key( id ) >= last );
  last = t.key( id );
  } ) == 16 );
 }

// IndexedHeapPair grown while it holds ids: the ids kept in their places
// and the order of both heaps intact, and the mode of one heap, whose
// bound is its key, against the pair with the key as the bound
ADS_TEST( "indexed-heap-pair-grow" )
{
 IndexedHeapPair< int , int > two( 4 );
 IndexedHeapPair< int , KeyIsBound > one( 4 );
 static_assert( IndexedHeapPair< int , KeyIsBound >::single &&
		! IndexedHeapPair< int , int >::single );
 CHECK( sizeof( one ) < sizeof( two ) );
 std::mt19937 g( 5 );
 std::vector< int > key;
 const int steps = test::scaled( 20000 , 4000 );
 for( int s = 0 ; s < steps ; ++s ) {
  const unsigned c = unsigned( g() % 8 );
  if( ( c < 4 ) || two.empty() ) {  // a new id, the range grown with it
   const int id = int( key.size() );
   key.push_back( int( g() % 1000 ) );
   if( id >= two.ids() ) {
    two.grow( id + 1 );
    one.grow( id + 1 );
    }
   two.push( id , key[ id ] , key[ id ] );
   one.push( id , key[ id ] );
   }
  else if( c < 6 ) {
   const int a = two.pop() , b = one.pop();
   CHECK( key[ a ] == key[ b ] );
   if( a != b ) {  // ties: the same id out of both
    two.push( a , key[ a ] , key[ a ] );
    two.erase( b );
    }
   }
  else {
   const int id = two.top();
   key[ id ] += int( g() % 50 );
   two.update( id , key[ id ] , key[ id ] );
   one.update( id , key[ id ] );
   }
  CHECK( two.size() == one.size() && two.ids() == one.ids() );
  if( ! one.empty() )
   CHECK( one.minBound() == two.minBound() && one.topKey() == one.minBound() &&
	  one.bound( one.minBoundId() ) == one.minBound() );
  }
 // a growth by one id at a time keeps the ids in the queue
 IndexedHeapPair< int , int > q( 1 );
 q.push( 0 , 7 , 3 );
 for( int n = 2 ; n <= 1000 ; ++n ) {
  q.grow( n );
  q.push( n - 1 , 1000 - n , n );
  }
 CHECK( q.ids() == 1000 && q.size() == 1000 && q.minBound() == 2 &&
	q.contains( 0 ) && q.key( 0 ) == 7 && q.bound( 0 ) == 3 );
 int last = -1;
 while( ! q.empty() ) {
  CHECK( q.topKey() >= last );
  last = q.topKey();
  q.pop();
  }
 const std::size_t m = one.size();
 CHECK( one.drop_if( []( int , int k , int b ) { return( k == b ); } ) == m &&
	one.empty() );
 }

// SlotHeapPair against a multiset of (key, bound, item): the items moved
// in and out, the slots of the items removed taken again, so that the
// ids never exceed the largest number of items held at once, and drop_if()
// on the items
ADS_TEST( "slot-heap-pair" )
{
 using Q = SlotHeapPair< std::string , int , int , 4 , NoShift , 6 >;
 using H = Q::Handle;
 Q q;
 std::map< H , std::tuple< int , int , std::string > > M;  // the live items
 std::mt19937 g( 17 );
 std::size_t most = 0;
 const int steps = test::scaled( 30000 , 5000 );
 for( int s = 0 ; s < steps ; ++s ) {
  const unsigned c = unsigned( g() % 10 );
  if( ( c < 5 ) || M.empty() ) {
   const int k = int( g() % 100 ) , b = int( g() % 100 );
   std::string x = std::to_string( s ) + std::string( 20 , 'y' );
   const H h = q.emplace( k , b , x );
   CHECK( q.contains( h ) && q[ h ] == x && ! M.contains( h ) );
   M.emplace( h , std::tuple( k , b , std::move( x ) ) );
   most = std::max( most , M.size() );
   }
  else if( c < 7 ) {
   const H h = q.top();
   const int k = q.topKey();
   const auto it = M.find( h );
   CHECK( it != M.end() && std::get< 0 >( it->second ) == k );
   for( const auto & [ hh , e ] : M )
    CHECK( std::get< 0 >( e ) >= k );
   const std::string x = q.pop();
   CHECK( x == std::get< 2 >( it->second ) && ! q.contains( h ) );
   M.erase( it );
   }
  else if( c < 8 ) {
   const H h = q.minBoundId();
   const auto it = M.find( h );
   CHECK( std::get< 1 >( it->second ) == q.minBound() );
   CHECK( q.popMinBound() == std::get< 2 >( it->second ) );
   M.erase( it );
   }
  else if( c < 9 ) {
   auto it = M.begin();
   std::advance( it , std::ptrdiff_t( g() % M.size() ) );
   const int k = int( g() % 100 ) , b = int( g() % 100 );
   q.update( it->first , k , b );
   std::get< 0 >( it->second ) = k;
   std::get< 1 >( it->second ) = b;
   CHECK( q.key( it->first ) == k && q.bound( it->first ) == b );
   }
  else {
   auto it = M.begin();
   std::advance( it , std::ptrdiff_t( g() % M.size() ) );
   q.erase( it->first );
   M.erase( it );
   }
  CHECK( q.size() == M.size() && q.slots().size() == M.size() );
  }
 CHECK( std::size_t( q.queue().ids() ) <= most && q.slots().slots() <= most );
 // drop_if() frees the slots of the items it removes
 const std::size_t odd =
   std::size_t( std::count_if( M.begin() , M.end() , []( const auto & e ) {
    return( ( std::get< 0 >( e.second ) & 1 ) != 0 );
    } ) );
 CHECK( q.drop_if( []( H , const std::string & , int k , int ) {
  return( ( k & 1 ) != 0 );
  } ) == odd );
 CHECK( q.size() == M.size() - odd && q.slots().size() == q.size() );
 // one heap when the bound is the key, the items of least key in order
 SlotHeapPair< int , int , KeyIsBound > b;
 for( int i = 0 ; i < 100 ; ++i )
  b.emplace( ( i * 37 ) % 100 , i );
 for( int i = 0 ; i < 100 ; ++i ) {
  CHECK( b.topKey() == i && b.minBound() == i );
  CHECK( b.pop() == ( i * 73 ) % 100 );
  }
 CHECK( b.empty() );
 }

/// a store of the nodes for the places of 8 bytes of PointerTable: the
/// nodes in a deque, which does not move them, each with its index in g
struct SearchStore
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

/// find_or_insert_at(), at() and find_candidates() of the table `T` against
/// a map, `make( s )` the node of the state s: the place of each object
/// read by at() until the next growth, also from the insertion that grows,
/// the candidates of a hash holding the place of its object, and none for
/// a hash that is not there
template< class T , class Make >
void placesOf( T & t , std::uint64_t mask , Make && make )
{
 std::unordered_map< std::uint64_t , std::pair< Node * , std::size_t > > R;
 std::mt19937 gen( 23 );
 std::array< std::size_t , 4 > out{};
 for( int op = 0 ; op < 6000 ; ++op ) {
  const std::uint64_t s = gen() % 2000 , h = splitmix64( s ) & mask;
  const std::size_t c = t.capacity();
  const auto r =
    t.find_or_insert_at( s , h , [ & ]( void ) { return( make( s ) ); } );
  CHECK( r.object->state == s && t.at( r.place ) == r.object );
  if( t.capacity() != c )  // a growth moved the places
   for( auto & [ k , v ] : R )
    v.second =
      t.find_or_insert_at(
	 k , splitmix64( k ) & mask ,
	 [ & ]( void ) { return( static_cast< Node * >( nullptr ) ); } )
	.place;
  const auto it = R.find( s );
  CHECK( r.inserted == ( it == R.end() ) );
  if( r.inserted )
   R[ s ] = std::pair( r.object , r.place );
  else
   CHECK( it->second.first == r.object && it->second.second == r.place );
  const std::size_t n = t.find_candidates( h , out );
  CHECK( n >= 1 );
  CHECK( std::find( out.begin() , out.begin() + std::min( n , out.size() ) ,
		    r.place ) != out.begin() + std::min( n , out.size() ) ||
	 n > out.size() );
  }
 for( const auto & [ k , v ] : R )
  CHECK( t.at( v.second ) == v.first );
 std::size_t full = 0;
 for( std::size_t i = 0 ; i < t.capacity() ; ++i )
  full += t.at( i ) != nullptr;
 CHECK( full == R.size() && t.size() == R.size() );
 CHECK( t.find_candidates( splitmix64( 99999 ) & mask ,
			   std::span< std::size_t >() ) <= t.size() );
 CHECK_THROWS( ( void )t.at( t.capacity() ) , contract_violation );
 }

// the places given by find_or_insert_at() (since 0.2.0) on the places of
// 16 and of 8 bytes, as many as a power of 2 or as the objects need, with
// all the bits of the hashes and with the low 40 bits only, so that the
// candidates of a hash are several; a table of 24 places, whose step goes
// back from the last place to the first by a comparison, filled from the
// last place, and the same table grown to a power of 2
ADS_TEST( "pointer-table-places" )
{
 using Wide = PointerTable< Node , StateEqual , std::allocator< std::byte > ,
			    WithPlaces< WidePlaces , NoObservers ,
					ExactSize > >;
 using Index = PointerTable<
   Node , StateEqual , std::allocator< std::byte > ,
   WithPlaces< IndexPlaces< SearchStore > , NoObservers , ExactSize > >;
 for( std::uint64_t mask :
      { ~std::uint64_t( 0 ) , ( std::uint64_t( 1 ) << 40 ) - 1 } ) {
  Arena< Node > N;
  // the places of ADS, a power of 2 of them, whatever ADS_WITH_BOOST
  PointerTable< Node , StateEqual , ZeroPageAllocator< std::byte > > P;
  placesOf( P , mask ,
	    [ & ]( std::uint64_t s ) { return( N.make( Node{ s , 0 } ) ); } );
  Wide W( 24 );
  placesOf( W , mask ,
	    [ & ]( std::uint64_t s ) { return( N.make( Node{ s , 0 } ) ); } );
  SearchStore S;
  Index I( 24 , StateEqual() , std::allocator< std::byte >() ,
	   IndexPlaces< SearchStore >{ &S } );
  placesOf( I , mask , [ & ]( std::uint64_t s ) { return( S.make( s ) ); } );
  }
 std::uint64_t h = 0;  // the last of 24 places
 while( ( ( fibonacciPlace( h , 32 ) * 24 ) >> 32 ) != 23 )
  ++h;
 Arena< Node > N;
 Wide E( 24 );
 for( std::uint64_t s = 0 ; s < 16 ; ++s ) {  // past the end, from 0
  const auto r = E.find_or_insert_at(
    s , h , [ & ]( void ) { return( N.make( Node{ s , 0 } ) ); } );
  CHECK( r.inserted && r.place == ( s == 0 ? 23 : s - 1 ) );
  }
 CHECK( E.capacity() == 24 );
 for( std::uint64_t s = 0 ; s < 16 ; ++s )
  CHECK( E.find( s , h )->state == s );
 std::array< std::size_t , 32 > out{};
 CHECK( E.find_candidates( h ,
			   out ) == 16 && out[ 0 ] == 23 && out[ 1 ] == 0 &&
	out[ 15 ] == 14 );
 for( std::uint64_t s = 16 ; s < 40 ; ++s )
  E.find_or_insert( s , splitmix64( s ) ,
		    [ & ]( void ) { return( N.make( Node{ s , 0 } ) ); } );
 CHECK( E.capacity() == 64 );  // a power of 2: the step by the mask
 for( std::uint64_t s = 0 ; s < 40 ; ++s )
  CHECK( E.find( s , s < 16 ? h : splitmix64( s ) )->state == s );
 }

// the tables of a SplitPointerTable against a map, with 1 and 8 tables,
// the table of a hash its top bits, on the places of 16 and of 8 bytes; a
// reserve() that leaves each table with no growth, and the growth of one
// table alone, whose peak is one table more instead of all of them
ADS_TEST( "split-pointer-table" )
{
 for( unsigned j : { 0u , 3u } ) {
  Arena< Node > N;
  SplitPointerTable< Node > T( j , 64 );
  CHECK( T.tables() == ( std::size_t( 1 ) << j ) );
  CHECK( T.which( ~std::uint64_t( 0 ) ) == T.tables() - 1 &&
	 T.which( 0 ) == 0 );
  std::unordered_map< std::uint64_t , Node * > R;
  std::mt19937 gen( 29 + j );
  for( int op = 0 ; op < 20000 ; ++op ) {
   const std::uint64_t s = gen() % 6000 , h = splitmix64( s );
   T.prefetch( h );
   const auto [ p , fresh ] = T.find_or_insert(
     s , h , [ & ]( void ) { return( N.make( Node{ s , op } ) ); } );
   const auto it = R.find( s );
   CHECK( fresh == ( it == R.end() ) );
   if( fresh )
    R[ s ] = p;
   else
    CHECK( it->second == p );
   CHECK( T.find( s , h ) == p );
   CHECK( T.table( T.which( h ) ).find( s , h ) == p );
   }
  CHECK( T.size() == R.size() );
  std::size_t n = 0 , bytes = 0;
  T.forEach( [ & ]( Node * ) { ++n; } );
  for( std::size_t t = 0 ; t < T.tables() ; ++t )
   bytes += T.table( t ).bytes();
  CHECK( n == R.size() && bytes == T.bytes() );
  T.clear();
  CHECK( T.size() == 0 &&
	 T.find( std::uint64_t( 1 ) , splitmix64( 1 ) ) == nullptr );
  SplitPointerTable< Node > Q( j );
  Q.reserve( 5000 );
  const std::size_t c = Q.capacity();
  for( std::uint64_t s = 0 ; s < 5000 ; ++s )
   Q.find_or_insert( s , splitmix64( s ) ,
		     [ & ]( void ) { return( N.make( Node{ s , 0 } ) ); } );
  CHECK( Q.capacity() == c && Q.size() == 5000 );
  }
 SearchStore S;
 using Index = PointerTable< Node , StateEqual , std::allocator< std::byte > ,
			     WithPlaces< IndexPlaces< SearchStore > > >;
 SplitPointerTable< Node , StateEqual , std::allocator< std::byte > ,
		    WithPlaces< IndexPlaces< SearchStore > > >
   I( 2 , 16 , StateEqual() , std::allocator< std::byte >() ,
      IndexPlaces< SearchStore >{ &S } );
 static_assert( std::is_same_v< decltype( I )::Table , Index > );
 for( std::uint64_t s = 0 ; s < 3000 ; ++s ) {
  const std::size_t before = I.capacity();
  I.find_or_insert( s , splitmix64( s ) ,
		    [ & ]( void ) { return( S.make( s ) ); } );
  // a growth doubles one table, a quarter of the places at most
  CHECK( I.capacity() == before || I.capacity() - before <= before / 2 + 16 );
  }
 for( std::uint64_t s = 0 ; s < 3000 ; ++s )
  CHECK( I.find( s , splitmix64( s ) )->state == s );
 CHECK_THROWS( SplitPointerTable< Node >( 17 ) , contract_violation );
 }

/// the keys of `CompactKeyTable< B , S >` against a map, `n` random ones
/// with satellites: each found again, its key and its satellite read from
/// its handle, the handles stable while the table does not grow, a
/// satellite written again, and forEach() on all of them
template< unsigned B , unsigned S >
void compactKeys( std::size_t n , std::size_t reserve )
{
 CompactKeyTable< B , S > T( reserve );
 std::map< std::uint64_t , std::uint64_t > R;
 std::map< std::uint64_t , std::size_t > H;
 std::mt19937_64 g( B * 64 + S );
 const std::uint64_t kmask = ~std::uint64_t( 0 ) >> ( 64 - B );
 const std::uint64_t smask = ( ~std::uint64_t( 0 ) >> ( 63 - S ) ) >> 1;
 for( std::size_t i = 0 ; i < n ; ++i ) {
  const std::uint64_t k = g() & kmask , s = g() & smask;
  const std::size_t growths = T.growths();
  const auto [ h , fresh ] = T.insert( k , s );
  CHECK( fresh == ( R.find( k ) == R.end() ) );
  if( fresh )
   R[ k ] = s;
  if( T.growths() != growths )  // new handles
   for( auto & [ x , y ] : H )
    y = T.find( x );
  CHECK( T.key( h ) == k && T.satellite( h ) == R[ k ] );
  CHECK( fresh || H[ k ] == h );
  H[ k ] = h;
  }
 CHECK( T.size() == R.size() );
 for( const auto & [ k , s ] : R ) {
  const std::size_t h = T.find( k );
  CHECK( h == H[ k ] && T.key( h ) == k && T.satellite( h ) == s );
  T.set_satellite( h , ( s + 1 ) & smask );
  CHECK( T.satellite( h ) == ( ( s + 1 ) & smask ) );
  }
 std::size_t m = 0;
 T.forEach( [ & ]( std::uint64_t k , std::uint64_t s ) {
  CHECK( R.count( k ) == 1 && s == ( ( R[ k ] + 1 ) & smask ) );
  ++m;
  } );
 CHECK( m == R.size() );
 std::size_t absent = 0;
 for( int i = 0 ; i < 1000 ; ++i ) {
  const std::uint64_t k = g() & kmask;
  if( R.count( k ) == 0 ) {
   CHECK( ! T.contains( k ) && T.find( k ) == T.npos );
   ++absent;
   }
  }
 CHECK( absent > 0 || B <= 12 );
 const std::size_t q = std::size_t( std::bit_width( T.capacity() / 32 ) ) - 1;
 CHECK( T.slotBits() == std::max( std::size_t( 8 + S ) , B - q + 1 + S ) );
 }

// the quotiented keys of 64 bits and of fewer (since 0.2.0): random keys
// with satellites against a map, built small (with growths) and reserved
// (with none); all the 1024 keys of 10 bits; the load before each growth
// above 88 / 100, a place of 50 bits for 2^21 places of keys of 64 bits,
// clear(), and the contracts on a key and a satellite too large
ADS_TEST( "compact-key-table" )
{
 compactKeys< 64 , 0 >( 20000 , 0 );
 compactKeys< 64 , 0 >( 20000 , 20000 );
 compactKeys< 40 , 20 >( 20000 , 0 );
 compactKeys< 20 , 7 >( 20000 , 100 );
 compactKeys< 10 , 3 >( 3000 , 0 );
 compactKeys< 1 , 0 >( 10 , 0 );
 CompactKeyTable< 64 > R( 20000 );
 CHECK( R.growths() == 0 );
 for( std::uint64_t k = 0 ; k < 20000 ; ++k )
  R.insert( k * 0x1000 );  // regular codes, spread by the bijection
 CHECK( R.growths() == 0 && R.size() == 20000 );
 CompactKeyTable< 10 > A;
 for( std::uint64_t k = 0 ; k < 1024 ; ++k )
  CHECK( A.insert( k ).second );
 for( std::uint64_t k = 0 ; k < 1024 ; ++k )
  CHECK( A.contains( k ) && A.key( A.find( k ) ) == k );
 CompactKeyTable< 64 > L;
 std::size_t at = 1000;
 for( std::uint64_t k = 1 ; L.growths() < 9 ; ++k ) {
  const std::size_t c = L.capacity() , n = L.size();
  L.insert( splitmix64( k ) );
  if( L.capacity() != c && c >= 1024 )
   at = std::min( at , n * 1000 / c );  // the load before a growth, in 1000
  }
 CHECK( at >= 880 );
 CompactKeyTable< 64 > M( std::size_t( 7 ) << 18 );
 CHECK( M.capacity() == ( std::size_t( 1 ) << 21 ) && M.slotBits() == 49 );
 CHECK( M.bytes() * 8 <= M.capacity() * 50 + 64 );
 M.insert( 5 );
 M.clear();
 CHECK( M.size() == 0 && ! M.contains( 5 ) && M.insert( 5 ).second );
 CompactKeyTable< 20 , 4 > C;
 CHECK_THROWS( C.insert( std::uint64_t( 1 ) << 20 ) , contract_violation );
 CHECK_THROWS( C.insert( 1 , 16 ) , contract_violation );
 CHECK_THROWS( ( void )C.key( 0 ) , contract_violation );
 }

// the direct table cleared by epochs (since 0.2.0), with stamps of 8 bits,
// against a map over 700 clears, past the wrap of the epochs at 255; the
// interface of PointerTable on pointers, on the default allocator of 0s
// and on std::allocator; erase(), assign(), resize() and the contracts
template< class A >
void epochTable( void )
{
 EpochTable< int , std::uint8_t , A > T( 1000 );
 std::map< std::size_t , int > R;
 std::mt19937 g( 31 );
 for( int round = 0 ; round < 700 ; ++round ) {
  for( int op = 0 ; op < 20 ; ++op ) {
   const std::size_t k = g() % 1000;
   const int v = int( g() % 100 );
   switch( g() % 3 ) {
    case 0: {
     const auto [ p , fresh ] =
       T.find_or_insert( k , [ & ]( void ) { return( v ); } );
     CHECK( fresh == ( R.count( k ) == 0 ) );
     if( fresh )
      R[ k ] = v;
     CHECK( *p == R[ k ] );
     break;
     }
    case 1:
     CHECK( T.assign( k , v ) == ( R.count( k ) == 0 ) );
     R[ k ] = v;
     break;
    default:
     CHECK( T.erase( k ) == ( R.erase( k ) == 1 ) );
    }
   CHECK( T.size() == R.size() );
   }
  for( const auto & [ k , v ] : R )
   CHECK( T.find( k ) && *T.find( k ) == v );
  std::size_t n = 0;
  T.forEach( [ & ]( std::size_t k , int v ) {
   CHECK( R.count( k ) == 1 && R[ k ] == v );
   ++n;
   } );
  CHECK( n == R.size() && T.epoch() != 0 );
  T.clear();
  R.clear();
  CHECK( T.empty() && T.find( g() % 1000 ) == nullptr );
  }
 Arena< Node > N;
 EpochTable< Node * , std::uint16_t , A > P( 64 );
 const auto a = P.find_or_insert( std::uint64_t( 7 ) , 9 , [ & ]( void ) {
  return( N.make( Node{ 7 , 0 } ) );
  } );
 CHECK( a.second && P.find( std::uint64_t( 7 ) , 9 ) == a.first );
 CHECK( ! P.find_or_insert(
	     std::uint64_t( 7 ) , 9 ,
	     [ & ]( void ) { return( static_cast< Node * >( nullptr ) ); } )
	    .second );
 CHECK_THROWS( P.find_or_insert( std::uint64_t( 8 ) , 10 ,
				 [ & ]( void ) {
				  return( static_cast< Node * >( nullptr ) );
				  } ) ,
	       contract_violation );
 P.resize( 8 );
 CHECK( P.capacity() == 8 && P.size() == 0 && P.epoch() == 1 );
 CHECK_THROWS( ( void )T.find( 1000 ) , contract_violation );
 }

ADS_TEST( "epoch-table" )
{
 epochTable< ZeroPageAllocator< std::byte > >();
 epochTable< std::allocator< std::byte > >();
 EpochTable< std::uint32_t > Z( std::size_t( 1 ) << 20 );  // zero pages
 CHECK( Z.bytes() == ( std::size_t( 8 ) << 20 ) &&
	Z.find( 12345 ) == nullptr );
 }

// the tabulation over the bytes of a state packed in words (since 0.2.0):
// hashWords() the XOR of the words of its bytes, updateWord() equal to the
// hash computed again after random changes of one, of a few and of all the
// bytes of a word, and the contracts
ADS_TEST( "zobrist-words" )
{
 ZobristTable Z( 24 , 256 , 11 );
 std::array< std::uint64_t , 3 > W = { 0x0123456789ABCDEFU , 0 ,
				      ~std::uint64_t( 0 ) };
 std::uint64_t h = 0;
 for( std::size_t f = 0 ; f < 24 ; ++f )
  h ^= Z( f , ( W[ f / 8 ] >> ( 8 * ( f % 8 ) ) ) & 0xFF );
 CHECK( Z.hashWords( W ) == h );
 std::mt19937_64 g( 13 );
 for( int k = 0 ; k < 1000 ; ++k ) {
  const std::size_t w = g() % 3;
  const std::uint64_t old = W[ w ];
  W[ w ] =
    k % 3 == 0 ? g() : old ^ ( std::uint64_t( 0xFF ) << ( 8 * ( g() % 8 ) ) );
  h = Z.updateWord( h , w , old , W[ w ] );
  CHECK( h == Z.hashWords( W ) );
  }
 CHECK( Z.updateWord( h , 1 , W[ 1 ] , W[ 1 ] ) == h );
 CHECK_THROWS( ( void )Z.updateWord( h , 3 , 0 , 1 ) , contract_violation );
 ZobristTable Y( 8 , 9 );
 CHECK_THROWS( ( void )Y.hashWords( std::span( W ).first( 1 ) ) ,
	       contract_violation );
 }

// the allocator of the words of PackedArray and of the bytes of
// TritArray (since 0.2.0): std::allocator by default, a large array on
// HugePageAllocator aligned to a huge page, with the same values
ADS_TEST( "packed-array-allocator" )
{
 static_assert( std::is_same_v< PackedArray< 8 >::Word , std::uint64_t > );
 static_assert( std::is_same_v< TritArray , BasicTritArray<> > );
 const std::size_t n = std::size_t( 1 ) << 22;  // 4 MB of bytes
 static_assert( std::is_same_v< decltype( PackedArray< 8 >().words() ) ,
				const std::vector< std::uint64_t > & > );
 PackedArray< 8 , false , HugePageAllocator< std::uint64_t > > H( n , 7 );
 PackedArray< 8 > S( n , 7 );
 CHECK( reinterpret_cast< std::uintptr_t >( H.words().data() ) %
	  HugePageAllocator< std::uint64_t >::PAGE ==
	0 );
 H.set( 12345 , 200 );
 S.set( 12345 , 200 );
 CHECK( H.get( 12345 ) == 200 && S.get( 12345 ) == 200 &&
	std::equal( H.words().begin() , H.words().end() , S.words().begin() ,
		    S.words().end() ) );
 static_assert( std::is_same_v< decltype( TritArray().data() ) ,
				const std::vector< std::uint8_t > & > );
 TritArray T( 5 * n , 2 );
 BasicTritArray< HugePageAllocator< std::uint8_t > > U( 5 * n , 2 );
 CHECK( reinterpret_cast< std::uintptr_t >( U.data().data() ) %
	  HugePageAllocator< std::uint8_t >::PAGE ==
	0 );
 T.set( 3 , 1 );
 U.set( 3 , 1 );
 CHECK( T.get( 3 ) == 1 && U.get( 3 ) == 1 &&
	std::equal( T.data().begin() , T.data().end() , U.data().begin() ,
		    U.data().end() ) );
 }

/*--------------------------------------------------------------------------*/
/*---------------------- End File engineered_search.cpp --------------------*/
/*--------------------------------------------------------------------------*/
