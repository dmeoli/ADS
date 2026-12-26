/*--------------------------------------------------------------------------*/
/*-------------------- File engineered_exceptions.cpp ----------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * Tests of the guarantees of the containers under exceptions, beyond the
 * book: each operation run with a copy, a move, a hash, a comparison or an
 * allocation that throws at the k-th call, for every k [see Faults.h], and
 * the container compared after the fault with what it held before (the
 * strong guarantee) or checked consistent, with no item lost unless the
 * guarantee says so and no item leaked or destroyed twice (the count of
 * the items alive); the sizes past `max_size()`, the items with no default
 * constructor, the arguments that live in the container, and the memory
 * of a rebuild taken from the allocator of the container, which the global
 * `operator new` of this program counts, at the level 3 of the contracts;
 * the same for the stacks, the queues, the tries and the sequential
 * dictionaries, whose allocations fail at the k-th call of that
 * `operator new`, the objects moved from, and the string sorts and the
 * trie on keys long enough to overflow the stack of a thread if they
 * recursed on their length.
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
#include "Faults.h"

#include "ADS/Portable.h"

#include "ADS/backtrack/DancingLinks.h"
#include "ADS/dictionary/AdaptiveRadixTree.h"
#include "ADS/dictionary/BinaryTrie.h"
#include "ADS/dictionary/BitmapTrie.h"
#include "ADS/dictionary/BucketCuckooTable.h"
#include "ADS/dictionary/ChainedHashTable.h"
#include "ADS/dictionary/CuckooHashing.h"
#include "ADS/dictionary/FlatHashTable.h"
#include "ADS/dictionary/PositionIndex.h"
#include "ADS/dictionary/Trie.h"
#include "ADS/dictionary/XFastTrie.h"
#include "ADS/dictionary/YFastTrie.h"
#include "ADS/memory/CellHeap.h"
#include "ADS/numeric/BigInteger.h"
#include "ADS/priority/IndexedHeapPair.h"
#include "ADS/priority/LinkedHeapPriorityQueue.h"
#include "ADS/priority/ListPriorityQueue.h"
#include "ADS/queue/ArrayQueue.h"
#include "ADS/queue/MinDeque.h"
#include "ADS/queue/MinQueue.h"
#include "ADS/queue/RingDeque.h"
#include "ADS/search/DynamicPGMIndex.h"
#include "ADS/search/PackedMemoryArray.h"
#include "ADS/search/StaticSearch.h"
#include "ADS/sequence/ContiguousDeque.h"
#include "ADS/sequence/CubishArrayStack.h"
#include "ADS/sequence/List.h"
#include "ADS/sequence/OrderMaintenanceList.h"
#include "ADS/sequence/RootishArrayStack.h"
#include "ADS/sequence/SinglyList.h"
#include "ADS/sequence/XorList.h"
#include "ADS/set/LinkedHashSet.h"
#include "ADS/set/RoaringBitmap.h"
#include "ADS/sort/MergeSort.h"
#include "ADS/sort/MultikeyQuickSort.h"
#include "ADS/sort/RadixSort.h"
#include "ADS/sort/Sort.h"
#include "ADS/stack/ArrayStack.h"
#include "ADS/stack/MinStack.h"
#include "ADS/stack/MultiStack.h"
#include "ADS/tree/BTreeMap.h"
#include "ADS/tree/JoinTree.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <iterator>
#include <limits>
#include <map>
#include <memory>
#include <new>
#include <numeric>
#include <random>
#include <stdexcept>
#include <string>
#include <thread>
#include <type_traits>
#include <utility>
#include <vector>

/*--------------------------------------------------------------------------*/
/*------------------------- THE GLOBAL OPERATOR NEW ------------------------*/
/*--------------------------------------------------------------------------*/

namespace
{
long g_news = 0;        ///< the calls of the global operator new
long g_newBudget = -1;  ///< the budget of the global operator new

/// the memory of the global operator new, out of line so that the compiler
/// does not pair the call of std::free() with the operator new it inlined
ADS_NOINLINE void * take( std::size_t n )
{
 return( std::malloc( n ) );
 }

/// the memory of take() freed, out of line as take()
ADS_NOINLINE void give( void * p )
{
 std::free( p );
 }

}  // end( namespace )

void * operator new( std::size_t n )
{
 if( g_newBudget >= 0 && g_newBudget-- == 0 )
  throw( std::bad_alloc() );
 ++g_news;
 if( void * p = take( n ? n : 1 ) )
  return( p );
 throw( std::bad_alloc() );
 }

void operator delete( void * p ) noexcept
{
 give( p );
 }

void operator delete( void * p , std::size_t ) noexcept
{
 give( p );
 }

/*--------------------------------------------------------------------------*/
/*-------------------------------- TESTS -----------------------------------*/
/*--------------------------------------------------------------------------*/

using namespace ADS;
using namespace ADS::test;

namespace
{

/// a key of the tests, a string that owns its memory
std::string key( long i )
{
 return( "a key long enough to own its memory, number " +
	  std::to_string( i ) );
 }

/// the pairs of a map, in its order
template< class M >
std::vector< std::pair< typename M::Key , typename M::Value > >
pairs( const M & m )
{
 std::vector< std::pair< typename M::Key , typename M::Value > > r;
 m.forEach(
   [ & ]( const auto & k , const auto & v ) { r.emplace_back( k , v ); } );
 return( r );
 }

}  // end( namespace )

/*--------------------------------------------------------------------------*/
/*---------------------------- FlatHashTable -------------------------------*/
/*--------------------------------------------------------------------------*/

// a hash that throws during the rebuild of an insertion: the pairs move,
// since a pair of strings moves with no exception, but only once all the
// hashes are taken, so that no key is lost
ADS_TEST( "flat-hash-throwing-hash" )
{
 using FT = FlatHashTable< std::string , long , Hash< std::string > >;
 auto make = [ & ]( void ) {
  FT t;
  for( long i = 0 ; i < 27 ; ++i )
   t.insert( key( i ) , i );
  CHECK( t.capacity() == 30 );  // the next key rebuilds
  return( t );
  };
 const long faults = sweep(
   Faults::hash , make , []( FT & t ) { t.insert( key( 99 ) , 99 ); } ,
   [ & ]( FT & t , bool thrown ) {
    // after a fault, the table as it was; the hash of a postcondition
    // may throw after the insertion, at the level 3 of the contracts
    const bool in = t.contains( key( 99 ) );
    CHECK( ! thrown || ! in || kAllContracts );
    CHECK( t.size() == 27u + ( in ? 1 : 0 ) );
    for( long i = 0 ; i < 27 ; ++i )
     CHECK( t.find( key( i ) ) && *t.find( key( i ) ) == i );
    } );
 CHECK( faults >= 28 );  // a fault in the rebuild, among others
 }

// the pairs whose moves may throw are copied, the new pair built after
// the copies: a copy or a move that throws leaves the table as it was,
// and no item is destroyed twice or leaked
ADS_TEST( "flat-hash-throwing-copies" )
{
 using FT = FlatHashTable< std::uint64_t , FussyItem >;
 for( long * b : { &Faults::copy , &Faults::move } ) {
  auto make = [ & ]( void ) {
   FT t;
   for( long i = 0 ; i < 27 ; ++i )
    t.insert( std::uint64_t( i ) , FussyItem( i ) );
   return( t );
   };
  const long before = Faults::live;
  sweep(
    *b , make ,
    []( FT & t ) { t.insert( std::uint64_t( 99 ) , FussyItem( 99 ) ); } ,
    [ & ]( FT & t , bool thrown ) {
     CHECK( t.size() == ( thrown ? 27u : 28u ) );
     CHECK( t.contains( 99 ) == ! thrown );
     for( long i = 0 ; i < 27 ; ++i )
      CHECK( t.find( std::uint64_t( i ) ) &&
	     *t.find( std::uint64_t( i ) ) == FussyItem( i ) );
     CHECK( Faults::live == before + long( t.size() ) );
     } );
  CHECK( Faults::live == before );
  }
 }

// an allocator that throws in a rebuild leaves the table as it was; the
// counts of the groups of a large rebuild come from the allocator, not
// from the global operator new
ADS_TEST( "flat-hash-allocator" )
{
 using U = std::uint64_t;
 using FT = FlatHashTable< U , long , DefaultHash< U > , std::equal_to< U > ,
			   Allocator< std::pair< const U , long > > >;
 std::size_t n = 0;  // the pairs before a rebuild past 256 groups
 {
  FT t;
  for( std::uint64_t i = 0 ; ; ++i ) {
   const std::size_t c = t.capacity();
   t.insert( i , long( i ) );
   if( ( t.capacity() != c ) && ( t.capacity() > 256 * 15 ) ) {
    n = std::size_t( i );
    break;
    }
   }
  }
 auto make = [ & ]( void ) {
  FT t;
  for( std::uint64_t i = 0 ; i < n ; ++i )
   t.insert( i , long( i ) );
  return( t );
  };
 {
  FT t = make();
  const long news = g_news , allocs = Faults::allocated;
  t.insert( n , long( n ) );
  CHECK( g_news == news );              // nothing from operator new
  CHECK( Faults::allocated > allocs );  // the places and the counts
  }
 sweep(
   Faults::alloc , make , [ & ]( FT & t ) { t.insert( n , long( n ) ); } ,
   [ & ]( FT & t , bool thrown ) {
    CHECK( t.size() == n + ( thrown ? 0 : 1 ) );
    for( std::uint64_t i = 0 ; i < n ; i += 97 )
     CHECK( t.find( i ) && *t.find( i ) == long( i ) );
    } );
 CHECK( Faults::allocated == Faults::freed );
 }

// a size past max_size() throws std::length_error instead of looping
ADS_TEST( "flat-hash-max-size" )
{
 FlatHashTable< std::uint64_t , std::uint64_t > t;
 CHECK( t.max_size() >= ( std::numeric_limits< std::size_t >::max() >> 24 ) );
 CHECK_THROWS( t.reserve( std::numeric_limits< std::size_t >::max() ) ,
	       std::length_error );
 CHECK_THROWS( t.reserve( std::size_t( -1 ) ) , std::length_error );
 CHECK_THROWS( t.reserve( t.max_size() + 1 ) , std::length_error );
 CHECK_THROWS( ( FlatHashTable< int , int >( std::size_t( -1 ) ) ) ,
	       std::length_error );
 CHECK( t.size() == 0 && t.capacity() == 0 );
 t.insert( 1 , 2 );
 CHECK( t.contains( 1 ) );
 }

// keys and values with no default constructor
ADS_TEST( "flat-hash-no-default" )
{
 FlatHashTable< NoDefault , NoDefault , Hash< NoDefault > ,
		Equal< NoDefault > >
   t;
 for( long i = 0 ; i < 1000 ; ++i )
  t.insert( NoDefault( i ) , NoDefault( -i ) );
 for( long i = 0 ; i < 1000 ; i += 2 )
  CHECK( t.remove( NoDefault( i ) ) );
 CHECK( t.size() == 500 );
 for( long i = 1 ; i < 1000 ; i += 2 )
  CHECK( t.find( NoDefault( i ) ) &&
	 *t.find( NoDefault( i ) ) == NoDefault( -i ) );
 }

/*--------------------------------------------------------------------------*/
/*------------------------------ BTreeMap ----------------------------------*/
/*--------------------------------------------------------------------------*/

namespace
{

/// the strong guarantee of the insertions into a BTreeMap of n keys 2 i
/// inserted in order (so that the nodes of the right edge are full), of
/// the keys `news`, under the budget `b`
template< bool R >
void btreeStrong( long & b , long n , std::vector< long > news )
{
 using BT = BTreeMap< CopyItem , CopyItem , Less< CopyItem > , 512 , R ,
		      Allocator< std::pair< const CopyItem , CopyItem > > >;
 for( const long x : news ) {
  std::map< CopyItem , CopyItem > ref;
  for( long i = 0 ; i < n ; ++i )
   ref.emplace( CopyItem( 2 * i ) , CopyItem( -i ) );
  auto make = [ & ]( void ) {
   BT t;
   for( const auto & [ k , v ] : ref )
    t.insert( k , v );
   return( t );
   };
  const long live = Faults::live;
  sweep(
    b , make , [ & ]( BT & t ) { t.insert( CopyItem( x ) , CopyItem( x ) ); } ,
    [ & ]( BT & t , bool thrown ) {
     auto r = ref;
     if( ! thrown || ( kAllContracts && t.size() == ref.size() + 1 ) )
      r.emplace( CopyItem( x ) , CopyItem( x ) );
     const auto p = pairs( t );
     CHECK( p.size() == r.size() );
     CHECK( std::equal( p.begin() , p.end() , r.begin() ,
			[]( const auto & a , const auto & c ) {
			 return( a.first == c.first && a.second == c.second );
			 } ) );
     t.insert( CopyItem( -1 ) , CopyItem( 0 ) );  // checks the invariant
     if constexpr( R ) {
      const auto below =
	std::distance( r.begin() , r.lower_bound( CopyItem( x ) ) );
      CHECK( t.rank( CopyItem( x ) ) ==
	     std::size_t( below ) +
	       ( CopyItem( -1 ) < CopyItem( x ) ? 1 : 0 ) );
      }
     } );
  CHECK( Faults::live == live );
  }
 }

}  // end( namespace )

// a copy of the key, a comparison or an allocation that throws in an
// insertion, also in one that splits a leaf and its parents up to a new
// root, leaves the tree as it was, the counts of the ranks included
ADS_TEST( "btree-map-insert-faults" )
{
 // the keys 2 i of 13 full leaves under a full root (8 pairs a leaf and
 // 12 bounds a node), so that the odd ones are new: in a full leaf, which
 // splits up to a new root, past the largest key and before the smallest
 // one (the string of -3)
 const std::vector< long > news = { 1 , 101 , 205 , 99 , -3 };
 for( long * b : { &Faults::copy , &Faults::compare , &Faults::alloc } ) {
  btreeStrong< false >( *b , 104 , news );
  btreeStrong< true >( *b , 104 , news );
  }
 }

// a key or a value that lives in the leaf where it goes, read before the
// shift of the leaf
ADS_TEST( "btree-map-insert-alias" )
{
 BTreeMap< int , int > m;
 m.insert( 10 , 15 );
 m.insert( 20 , 1 );
 m.insert( *m.find( 20 ) , 0 );  // the key 1, a value that the shift moves
 CHECK( m.size() == 3 && m.find( 1 ) && *m.find( 1 ) == 0 );
 CHECK( ! m.find( 15 ) );
 m.insert( 5 , *m.find( 20 ) );  // the value 1, shifted by the insertion
 CHECK( *m.find( 5 ) == 1 && *m.find( 10 ) == 15 && *m.find( 20 ) == 1 );
 BTreeMap< int , int > s;  // and in the leaves that split
 for( int i = 0 ; i < 1000 ; ++i )
  s.insert( 2 * i , 2 * i + 1 );
 for( int i = 0 ; i < 1000 ; i += 7 )
  s.insert( *s.find( 2 * i ) , *s.find( 2 * i ) );
 for( int i = 0 ; i < 1000 ; i += 7 )
  CHECK( s.find( 2 * i + 1 ) && *s.find( 2 * i + 1 ) == 2 * i + 1 );
 CHECK( s.size() == 1000 + 143 );
 }

/*--------------------------------------------------------------------------*/
/*-------------------------- Copies of structures --------------------------*/
/*--------------------------------------------------------------------------*/

namespace
{

/// the copy of `c` under each budget of the copies: after a fault, no item
/// of the copy is left alive
template< class C >
void copyLeaks( const C & c )
{
 const long live = Faults::live;
 sweep(
   Faults::copy , [ & ]( void ) { return( 0 ); } ,
   [ & ]( int & ) {
    C d( c );
    CHECK( d.size() == c.size() );
    } ,
   [ & ]( int & , bool ) { CHECK( Faults::live == live ); } );
 }

}  // end( namespace )

// a copy constructor that throws midway frees what it built
ADS_TEST( "copy-constructors-faults" )
{
 {
  RingDeque< FussyItem > d;
  for( long i = 0 ; i < 50 ; ++i )
   d.push_back( FussyItem( i ) );
  copyLeaks( d );
  }
 {
  ContiguousDeque< FussyItem > d;
  for( long i = 0 ; i < 50 ; ++i )
   d.push_back( FussyItem( i ) );
  copyLeaks( d );
  }
 {
  RootishArrayStack< FussyItem > d;
  for( long i = 0 ; i < 50 ; ++i )
   d.push_back( FussyItem( i ) );
  copyLeaks( d );
  }
 {
  SinglyList< FussyItem > d;
  for( long i = 0 ; i < 50 ; ++i )
   d.push_back( FussyItem( i ) );
  copyLeaks( d );
  }
 {
  XorList< FussyItem > d;
  for( long i = 0 ; i < 50 ; ++i )
   d.push_back( FussyItem( i ) );
  copyLeaks( d );
  }
 {
  AdaptiveRadixTree< FussyItem > d;
  for( long i = 0 ; i < 50 ; ++i )
   d.insert( key( i ) , FussyItem( i ) );
  copyLeaks( d );
  }
 {
  JoinTree< long , FussyItem > d;
  for( long i = 0 ; i < 50 ; ++i )
   d.insert( i , FussyItem( i ) );
  copyLeaks( d );
  }
 {
  BTreeMap< CopyItem , CopyItem > d;
  for( long i = 0 ; i < 500 ; ++i )
   d.insert( CopyItem( i ) , CopyItem( i ) );
  copyLeaks( d );
  }
 CHECK( Faults::live == 0 );
 }

/*--------------------------------------------------------------------------*/
/*--------------------------- Relocating deques ----------------------------*/
/*--------------------------------------------------------------------------*/

namespace
{

/// `op( d )` on a deque of the n items i, then `prep( d )`, under each
/// budget of the copies: after a fault the deque as it was, no item
/// destroyed twice or leaked
template< class D , class Prep , class Op >
void relocation( long n , Prep && prep , Op && op , long added )
{
 const long live = Faults::live;
 auto make = [ & ]( void ) {
  D d;
  for( long i = 0 ; i < n ; ++i )
   d.push_back( FussyItem( i ) );
  prep( d );
  return( d );
  };
 sweep( Faults::copy , make , op , [ & ]( D & d , bool thrown ) {
  CHECK( long( d.size() ) == n + ( thrown ? 0 : added ) );
  for( long i = 0 ; i < n ; ++i )
   CHECK( d[ std::size_t( i ) ] == FussyItem( i ) );
  CHECK( Faults::live == live + long( d.size() ) );
  } );
 CHECK( Faults::live == live );
 }

}  // end( namespace )

// a growth or a shrink whose items are copied, since their moves may
// throw: a copy that throws leaves the deque as it was
ADS_TEST( "deque-relocation-faults" )
{
 const FussyItem x( 99 );
 auto none = []( auto & ) { };
 auto push = [ & ]( auto & d ) { d.push_back( x ); };
 for( long n = 1 ; n <= 33 ; ++n ) {  // the growths among them
  relocation< RingDeque< FussyItem > >( n , none , push , 1 );
  relocation< ContiguousDeque< FussyItem > >( n , none , push , 1 );
  }
 relocation< RingDeque< FussyItem > >(
   20 ,
   []( RingDeque< FussyItem > & d ) {
    for( int i = 0 ; i < 40 ; ++i )
     d.push_back( FussyItem( 1000 + i ) );
    for( int i = 0 ; i < 40 ; ++i )
     d.pop_back();
    } ,
   []( RingDeque< FussyItem > & d ) { d.shrink_to_fit(); } , 0 );
 }

/*--------------------------------------------------------------------------*/
/*--------------------------- Textbook tables ------------------------------*/
/*--------------------------------------------------------------------------*/

namespace
{

/// the insertions of the keys n to 3 n into a table of the keys 0 to
/// n - 1, under the budget `b`: after a fault, every key inserted before
/// it is there, and the size is the number of the keys there
template< class T , class Make >
void rehashes( long & b , long n , Make && make )
{
 long done = 0;
 const long live = Faults::live;
 auto build = [ & ]( void ) {
  T t = make();
  for( long i = 0 ; i < n ; ++i )
   t.insert( i , CopyItem( i ) );
  return( t );
  };
 sweep(
   b , build ,
   [ & ]( T & t ) {
    done = n;
    for( long i = n ; i < 3 * n ; ++i , ++done )
     t.insert( i , CopyItem( i ) );
    } ,
   [ & ]( T & t , bool thrown ) {
    for( long i = 0 ; i < done ; ++i )
     CHECK( t.lookup( i ) && *t.lookup( i ) == CopyItem( i ) );
    const bool last = thrown && t.contains( done );
    CHECK( long( t.size() ) == done + ( last ? 1 : 0 ) );
    } );
 CHECK( Faults::live == live );
 }

}  // end( namespace )

// a rehash whose copies, hashes or allocations throw keeps every pair
// and a size that matches them
ADS_TEST( "textbook-tables-rehash-faults" )
{
 using CT = ChainedHashTable< long , CopyItem , Chain::FRONT , Hash< long > >;
 for( long * b : { &Faults::copy , &Faults::hash } )
  rehashes< CT >( *b , 20 , []( void ) { return( CT( 4 , true ) ); } );
 using KT = CuckooHashTable< long , CopyItem , Hash< long > >;
 rehashes< KT >( Faults::copy , 20 , []( void ) { return( KT( 8 ) ); } );
 using BT =
   BucketCuckooTable< long , CopyItem , Hash< long > , Equal< long > ,
		      Allocator< std::pair< const long , CopyItem > > >;
 for( long * b : { &Faults::copy , &Faults::hash , &Faults::alloc } )
  rehashes< BT >( *b , 20 , []( void ) { return( BT() ); } );
 }

/*--------------------------------------------------------------------------*/
/*----------------------------- The others ---------------------------------*/
/*--------------------------------------------------------------------------*/

// a collection triggered by cons( a , d ) keeps a and d, which the caller
// holds but has not made roots
ADS_TEST( "cell-heap-temporary-roots" )
{
 CellHeap h( 3 );
 const auto a = h.cons( CellHeap::atom( 1 ) , CellHeap::nil );
 const auto d = h.cons( CellHeap::atom( 2 ) , CellHeap::nil );
 h.cons( CellHeap::atom( 3 ) , CellHeap::nil );  // garbage
 const auto c = h.cons( a , d );                 // collects
 CHECK( c != a && c != d );
 CHECK( h.car( c ) == a && h.cdr( c ) == d );
 CHECK( h.car( a ) == CellHeap::atom( 1 ) );
 CHECK( h.car( d ) == CellHeap::atom( 2 ) );
 h.addRoot( c );
 CHECK( h.collect() == 0 );
 }

// the removal of an item by a reference to the item itself
ADS_TEST( "linked-hash-set-remove-alias" )
{
 LinkedHashSet< std::string > s;
 for( long i = 0 ; i < 100 ; ++i )
  s.insert( key( i ) );
 for( long i = 0 ; i < 100 ; ++i ) {
  CHECK( *s.begin() == key( i ) );
  s.remove( *s.begin() );
  CHECK( s.size() == std::size_t( 99 - i ) && ! s.contains( key( i ) ) );
  }
 }

namespace
{

/// an item whose default constructor may throw
struct Loud
{
 Loud( void ) noexcept( false ) { }
 };

}  // end( namespace )

// a move of a list throws nothing, its sentinel holding no item; the
// digits of a number kept when an assignment throws
ADS_TEST( "minor-guarantees" )
{
 static_assert( std::is_nothrow_move_constructible_v< List< int > > );
 static_assert( std::is_nothrow_move_constructible_v< List< Loud > > );
 detail::Limbs l( 3 , 7 );
 g_newBudget = 0;
 CHECK_THROWS( l.assign( 1000 , 1 ) , std::bad_alloc );
 g_newBudget = -1;
 CHECK( l.size() == 3 && l[ 0 ] == 7 && l[ 2 ] == 7 );
 }

/*--------------------------------------------------------------------------*/
/*---------------------- THE SEQUENTIAL STRUCTURES -------------------------*/
/*--------------------------------------------------------------------------*/

namespace
{

/// the items of a test, 0 .. n - 1
std::vector< CopyItem > items( long n )
{
 std::vector< CopyItem > r;
 for( long i = 0 ; i < n ; ++i )
  r.emplace_back( i );
 return( r );
 }

/// op( *make() ) with the global operator new failing at its k-th call,
/// for every k until op() runs; check( c , thrown ) after each
template< class Make , class Op , class Check >
void newSweep( Make && make , Op && op , Check && check )
{
 for( long k = 0 ; ; ++k ) {
  auto c = make();
  bool thrown = false;
  g_newBudget = k;
  try {
   op( *c );
   }
  catch( const std::bad_alloc & ) {
   thrown = true;
   }
  g_newBudget = -1;
  check( *c , thrown );
  if( ! thrown )
   return;
  }
 }

}  // end( namespace )

// the stacks and the queues of chapters 3 and 4 with a copy, an assignment,
// a comparison or an allocation that throws at the k-th call: the strong
// guarantee, the structure as it was, no item leaked
ADS_TEST( "stacks-queues-faults" )
{
 using L = Less< CopyItem >;
 const auto I = items( 40 );
 const long live = Faults::live;
 // the state before or the one after, never a third: at the level 3 of
 // the contracts the invariants compare the items after an operation, and
 // a comparison that throws there comes when the operation is over
 for( long * b : { &Faults::copy , &Faults::compare } ) {
  // MinStack: the push of a new minimum and of a larger item
  for( const long x : { -1L , 99L } )
   sweep(
     *b ,
     [ & ] {
      MinStack< CopyItem , L > m;
      for( long i = 0 ; i < 20 ; ++i )
       m.push( I[ 39 - i ] );
      return( m );
      } ,
     [ & ]( auto & m ) { m.push( CopyItem( x ) ); } ,
     [ & ]( auto & m , bool thrown ) {
      const bool done = m.size() == 21u;
      CHECK( done || thrown );
      CHECK( m.size() == ( done ? 21u : 20u ) );
      CHECK( m.minima() == ( done && x < 0 ? 21u : 20u ) );
      CHECK( m.min() == ( ! done || x > 0 ? I[ 20 ] : CopyItem( x ) ) );
      for( std::size_t i = 0 ; i < 20 ; ++i )
       CHECK( m.items()[ i ] == I[ 39 - i ] );
      } );
  // MinQueue: a dequeue that moves the items to the outgoing stack
  sweep(
    *b ,
    [ & ] {
     MinQueue< CopyItem , L > q;
     for( long i = 0 ; i < 30 ; ++i )
      q.enqueue( I[ ( 7 * i ) % 40 ] );
     return( q );
     } ,
    [ & ]( auto & q ) { ( void )q.dequeue(); } ,
    [ & ]( auto & q , bool thrown ) {
     const bool done = q.size() == 29u;
     CHECK( done || thrown );
     CHECK( q.size() == ( done ? 29u : 30u ) );
     for( long i = done ? 1 : 0 ; i < 30 ; ++i )
      CHECK( q.dequeue() == I[ ( 7 * i ) % 40 ] );
     } );
  // MinDeque: a pop from an empty side deals the items of the other one
  sweep(
    *b ,
    [ & ] {
     MinDeque< CopyItem , L > d;
     for( long i = 0 ; i < 30 ; ++i )
      d.push_back( I[ ( 7 * i ) % 40 ] );
     return( d );
     } ,
    [ & ]( auto & d ) { ( void )d.pop_front(); } ,
    [ & ]( auto & d , bool thrown ) {
     const bool done = d.size() == 29u;
     CHECK( done || thrown );
     CHECK( d.size() == ( done ? 29u : 30u ) );
     for( long i = done ? 1 : 0 ; i < 30 ; ++i )
      CHECK( d.pop_front() == I[ ( 7 * i ) % 40 ] );
     } );
  }
 // ArrayStack, MultiStack and ArrayQueue: the copy or the assignment of
 // the item throws
 sweep(
   Faults::copy ,
   [ & ] {
    auto a = std::make_unique< ArrayStack< CopyItem > >( 8 );
    a->push( I[ 0 ] );
    return( a );
    } ,
   [ & ]( auto & a ) { a->push( I[ 1 ] ); } ,
   [ & ]( auto & a , bool thrown ) {
    CHECK( a->size() == ( thrown ? 1u : 2u ) &&
	   a->top() == I[ thrown ? 0 : 1 ] );
    } );
 sweep(
   Faults::copy ,
   [ & ] {
    MultiStack< CopyItem > m( 2 );
    m.push( 0 , I[ 0 ] );
    m.push( 1 , I[ 1 ] );
    ( void )m.pop( 1 );  // a free cell
    return( m );
    } ,
   [ & ]( auto & m ) { m.push( 1 , I[ 2 ] ); } ,
   [ & ]( auto & m , bool thrown ) {
    CHECK( m.size( 1 ) == ( thrown ? 0 : 1 ) && m.size( 0 ) == 1 );
    CHECK( m.top( 0 ) == I[ 0 ] );
    } );
 sweep(
   Faults::copy ,
   [ & ] {
    auto q = std::make_unique< ArrayQueue< CopyItem > >( 4 );
    q->enqueue( I[ 0 ] );
    return( q );
    } ,
   [ & ]( auto & q ) {
    q->enqueue( I[ 1 ] );
    ArrayQueue< CopyItem > c( *q );  // a copy that throws midway
    } ,
   [ & ]( auto & q , bool thrown ) {
    CHECK( q->size() >= 1 && q->top() == I[ 0 ] );
    CHECK( thrown || q->size() == 2 );
    } );
 // CubishArrayStack: an insertion or a removal whose cascade needs a leaf
 for( long n = 1 ; n < 80 ; ++n ) {
  newSweep(
    [ & ] {
     auto c = std::make_unique< CubishArrayStack< long > >();
     for( long i = 0 ; i < n ; ++i )
      c->push_back( i );
     return( c );
     } ,
    []( auto & c ) { c.insert( 0 , -1 ); } ,
    [ & ]( auto & c , bool thrown ) {
     CHECK( c.size() == std::size_t( thrown ? n : n + 1 ) );
     for( long i = 0 ; i < n ; ++i )
      CHECK( c[ std::size_t( thrown ? i : i + 1 ) ] == i );
     } );
  newSweep(
    [ & ] {
     auto c = std::make_unique< CubishArrayStack< long > >();
     for( long i = 0 ; i < n ; ++i )
      c->push_back( i );
     return( c );
     } ,
    []( auto & c ) { c.erase( 0 ); } ,
    [ & ]( auto & c , bool thrown ) {
     CHECK( c.size() == std::size_t( thrown ? n : n - 1 ) );
     for( long i = thrown ? 0 : 1 ; i < n ; ++i )
      CHECK( c[ std::size_t( thrown ? i : i - 1 ) ] == i );
     } );
  }
 CHECK( Faults::live == live );
 }

// IndexedHeapPair::update() with a copy that throws at the k-th call, also
// in the second heap: both the key and the bound of the id as they were,
// or both new, the order of the two heaps kept and no item leaked
ADS_TEST( "indexed-heap-pair-update-faults" )
{
 const auto I = items( 40 );
 const long live = Faults::live;
 const int n = 20;
 for( const int id : { 0 , 7 , 19 } )
  sweep(
    Faults::copy ,
    [ & ] {
     auto h = std::make_unique< IndexedHeapPair< CopyItem > >( n );
     for( int i = 0 ; i < n ; ++i )
      h->push( i , I[ 10 + i ] , I[ 39 - i ] );
     return( h );
     } ,
    [ & ]( auto & h ) { h->update( id , I[ 0 ] , I[ 1 ] ); } ,
    [ & ]( auto & h , bool thrown ) {
     const bool done = h->key( id ) == I[ 0 ];
     CHECK( done || thrown );
     CHECK( h->bound( id ) == ( done ? I[ 1 ] : I[ 39 - id ] ) );
     CHECK( h->size() == std::size_t( n ) );
     CHECK( h->minBound() == ( done ? I[ 1 ] : I[ 20 ] ) );
     if( done )
      CHECK( h->pop() == id );
     for( int i = 0 ; i < n ; ++i )
      if( ! done || ( i != id ) )
       CHECK( h->pop() == i );
     CHECK( h->empty() );
     } );
 CHECK( Faults::live == live );
 }

namespace
{

/// an item with no default constructor and with an order, as in
/// `struct K { explicit K( int ); }`
struct K
{
 explicit K( int x ) : v( x ) { }
 int v;  ///< the content
 bool operator<( const K & o ) const { return( v < o.v ); }
 bool operator==( const K & o ) const { return( v == o.v ); }
 };

}  // end( namespace )

// the containers and the sorts with items that have no default
// constructor, which std asks of none of them
ADS_TEST( "no-default-items" )
{
 List< NoDefault > l;
 l.push_back( NoDefault( 1 ) );
 l.push_front( NoDefault( 0 ) );
 CHECK( l.size() == 2 && *l.begin() == NoDefault( 0 ) );
 MultiStack< NoDefault > m( 2 );
 m.push( 0 , NoDefault( 3 ) );
 m.push( 1 , NoDefault( 4 ) );
 CHECK( m.pop( 0 ) == NoDefault( 3 ) && m.top( 1 ) == NoDefault( 4 ) );
 ArrayQueue< NoDefault > q( 2 );
 q.enqueue( NoDefault( 5 ) );
 q.enqueue( NoDefault( 6 ) );
 CHECK( q.dequeue() == NoDefault( 5 ) && q.top() == NoDefault( 6 ) );
 // the sorts, on more items than the threshold of the sample sort
 std::mt19937_64 g( 7 );
 std::vector< K > A;
 for( int i = 0 ; i < 5000 ; ++i )
  A.emplace_back( int( g() % 1000 ) );
 std::vector< K > B = A , C = A;
 ADS::sort( A );
 mergeSort( B );
 std::sort( C.begin() , C.end() );
 CHECK( A == C && B == C );
 }

// the tries and the dictionaries that allocate, then link: an allocation
// that fails at the k-th call leaves every key there and the new one out
ADS_TEST( "tries-allocate-then-link" )
{
 const auto word = []( long i ) {  // keys with long shared prefixes
  std::string w = "prefix";
  for( long j = i ; j > 0 ; j /= 3 )
   w += char( 'a' + j % 3 );
  return( w + std::to_string( i ) );
  };
 for( long n = 0 ; n < 40 ; ++n ) {
  const std::string x = word( 1000 + n );
  // the new key in or out, never half linked; it is in after a throw only
  // when the insertion was over (the growth of the index of LinkedHashSet,
  // or a check of the contracts that allocates)
  auto keep = [ & ]( const auto & t , bool thrown ) {
   for( long i = 0 ; i < n ; ++i )
    CHECK( t.contains( word( i ) ) );
   const bool in = t.contains( x );
   CHECK( in || thrown );
   CHECK( t.size() == std::size_t( in ? n + 1 : n ) );
   };
  newSweep(
    [ & ] {
     auto t = std::make_unique< Trie< long > >();
     for( long i = 0 ; i < n ; ++i )
      t->insert( word( i ) , i );
     return( t );
     } ,
    [ & ]( auto & t ) { t.insert( x , -1 ); } , keep );
  newSweep(
    [ & ] {
     auto t = std::make_unique< RadixTree< long > >();
     for( long i = 0 ; i < n ; ++i )
      t->insert( word( i ) , i );
     return( t );
     } ,
    [ & ]( auto & t ) { t.insert( x , -1 ); } , keep );
  newSweep(
    [ & ] {
     auto t = std::make_unique< AdaptiveRadixTree< long > >();
     for( long i = 0 ; i < n ; ++i )
      t->insert( word( i ) , i );
     return( t );
     } ,
    [ & ]( auto & t ) { t.insert( x , -1 ); } , keep );
  newSweep(
    [ & ] {
     auto t = std::make_unique< BitmapTrie< long > >();
     for( long i = 0 ; i < n ; ++i )
      t->insert( word( i ) , i );
     return( t );
     } ,
    [ & ]( auto & t ) { t.insert( x , -1 ); } , keep );
  newSweep(
    [ & ] {
     auto s = std::make_unique< LinkedHashSet< std::string > >();
     for( long i = 0 ; i < n ; ++i )
      s->insert( word( i ) );
     return( s );
     } ,
    [ & ]( auto & s ) { s.insert( x ); } , keep );
  }
 // the tries of integers, with keys spread over the bits
 for( long n = 0 ; n < 70 ; ++n ) {
  const auto key = []( long i ) {
   return( std::uint64_t( i ) * 0x9E3779B97F4A7C15ull );
   };
  auto keep = [ & ]( const auto & t , bool thrown ) {  // as above
   for( long i = 0 ; i < n ; ++i )
    CHECK( t.contains( key( i ) ) );
   const bool in = t.contains( key( 1000 ) );
   CHECK( in || thrown );
   CHECK( t.size() == std::size_t( in ? n + 1 : n ) );
   };
  auto add = [ & ]( auto & t ) { t.insert( key( 1000 ) ); };
  newSweep(
    [ & ] {
     auto t = std::make_unique< BinaryTrie< std::uint64_t > >();
     for( long i = 0 ; i < n ; ++i )
      t->insert( key( i ) );
     return( t );
     } ,
    add , keep );
  newSweep(
    [ & ] {
     auto t = std::make_unique< XFastTrie< std::uint64_t > >();
     for( long i = 0 ; i < n ; ++i )
      t->insert( key( i ) );
     return( t );
     } ,
    add , keep );
  newSweep(
    [ & ] {
     auto t = std::make_unique< YFastTrie< std::uint64_t > >();
     for( long i = 0 ; i < n ; ++i )
      t->insert( key( i ) );
     return( t );
     } ,
    add , keep );
  }
 // detail::RoaringContainers: a new container among the others
 for( long n = 0 ; n < 20 ; ++n )
  newSweep(
    [ & ] {
     auto r = std::make_unique< detail::RoaringContainers >();
     for( long i = 0 ; i < n ; ++i )
      r->insert( std::uint32_t( i ) << 16 );
     return( r );
     } ,
    []( auto & r ) { r.insert( 0xFFFF0001u ); } ,
    [ & ]( auto & r , bool thrown ) {
     for( long i = 0 ; i < n ; ++i )
      CHECK( r.contains( std::uint32_t( i ) << 16 ) );
     CHECK( r.contains( 0xFFFF0001u ) == ! thrown );
     CHECK( r.size() == std::size_t( thrown ? n : n + 1 ) );
     } );
 }

// the priority queues, DynamicPGMIndex, OrderMaintenanceList and
// PositionIndex with an allocation that fails at the k-th call
ADS_TEST( "dictionaries-allocate-then-link" )
{
 for( int n = 0 ; n < 40 ; ++n ) {
  newSweep(
    [ & ] {
     auto q = std::make_unique< LinkedHeapPriorityQueue< long > >();
     for( int i = 0 ; i < n ; ++i )
      q->insert( i , i + 1 );
     return( q );
     } ,
    []( auto & q ) { q.insert( -1 , 0 ); } ,
    [ & ]( auto & q , bool thrown ) {
     CHECK( q.size() == ( thrown ? n : n + 1 ) );
     if( ! thrown )
      CHECK( q.min() == -1 );
     for( int i = thrown ? 0 : -1 ; i < n ; ++i )
      CHECK( q.deleteMin() == i );
     } );
  newSweep(
    [ & ] {
     auto q = std::make_unique< ListPriorityQueue< long > >();
     for( int i = 0 ; i < n ; ++i )
      ( void )q->insert( i , i + 1 );
     return( q );
     } ,
    []( auto & q ) { ( void )q.insert( -1 , 0 ); } ,
    [ & ]( auto & q , bool thrown ) {
     CHECK( q.size() == ( thrown ? n : n + 1 ) );
     for( int i = thrown ? 0 : -1 ; i < n ; ++i )
      CHECK( q.deleteMin() == i );
     } );
  newSweep(
    [ & ] {
     auto h = std::make_unique< IndexedHeapPair< double > >( 64 );
     for( int i = 0 ; i < n ; ++i )
      h->push( i , double( i ) , double( n - i ) );
     return( h );
     } ,
    [ & ]( auto & h ) { h.push( n , -1.0 , -1.0 ); } ,
    [ & ]( auto & h , bool thrown ) {
     CHECK( h.size() == std::size_t( thrown ? n : n + 1 ) );
     CHECK( h.contains( n ) == ! thrown );
     for( int i = 0 ; i < n ; ++i )
      CHECK( h.contains( i ) );
     } );
  }
 // DynamicPGMIndex: the insertions around the merges of the buffer
 for( std::uint64_t n = 120 ; n < 300 ; n += 7 )
  newSweep(
    [ & ] {
     auto d =
       std::make_unique< DynamicPGMIndex< std::uint64_t , std::uint64_t > >();
     for( std::uint64_t i = 0 ; i < n ; ++i )
      d->insert( 2 * i , i );
     return( d );
     } ,
    [ & ]( auto & d ) { d.insert( 2 * n + 1 , n ); } ,
    [ & ]( auto & d , bool thrown ) {
     for( std::uint64_t i = 0 ; i < n ; ++i ) {
      const auto * v = d.find( 2 * i );
      CHECK( v && *v == i );
      }
     CHECK( d.contains( 2 * n + 1 ) == ! thrown );
     } );
 // OrderMaintenanceList: the first insertion and the splits
 for( long n = 0 ; n < 200 ; n += 13 )
  newSweep(
    [ & ] {
     auto o = std::make_unique< OrderMaintenanceList< long > >();
     auto e = o->addAfter( nullptr , 0 );
     for( long i = 1 ; i < n ; ++i )
      e = o->addAfter( e , i );
     return( o );
     } ,
    []( auto & o ) { ( void )o.addAfter( o.first() , -1 ); } ,
    [ & ]( auto & o , bool thrown ) {
     const std::size_t m = std::max< long >( n , 1 );
     CHECK( o.size() == ( thrown ? m : m + 1 ) );
     } );
 // PositionIndex::renumber(): the room of the keys to drop taken first
 std::vector< long > V( 300 );
 newSweep(
   [ & ] {
    auto x = std::make_unique< PositionIndex< long > >();
    for( std::size_t i = 0 ; i < V.size() ; ++i )
     x->insert( &V[ i ] , std::uint32_t( i ) );
    return( x );
    } ,
   []( auto & x ) {
    std::vector< std::uint32_t > E;
    for( std::uint32_t e = 0 ; e < 300 ; e += 3 )
     E.push_back( e );
    x.renumber( E );
    } ,
   [ & ]( auto & x , bool thrown ) {
    for( std::size_t i = 0 ; i < V.size() ; ++i )
     if( thrown )
      CHECK( x.find( &V[ i ] ) == std::uint32_t( i ) );
     else if( i % 3 == 0 )
      CHECK( ! x.contains( &V[ i ] ) );
     else
      CHECK( x.find( &V[ i ] ) == std::uint32_t( i - i / 3 - 1 ) );
    } );
 }

// an insertion into AdaptiveRadixTree whose copy of the value throws after
// the split of a prefix: the keys before it are all still found
ADS_TEST( "art-throwing-value-copy" )
{
 sweep(
   Faults::copy ,
   [] {
    auto t = std::make_unique< AdaptiveRadixTree< CopyItem > >();
    t->insert( "abcdefgh1" , CopyItem( 1 ) );
    t->insert( "abcdefgh2" , CopyItem( 2 ) );
    return( t );
    } ,
   []( auto & t ) { t->insert( "abX" , CopyItem( 3 ) ); } ,
   []( auto & t , bool thrown ) {
    const auto * v = t->find( "abcdefgh1" );
    CHECK( v && *v == CopyItem( 1 ) );
    v = t->find( "abcdefgh2" );
    CHECK( v && *v == CopyItem( 2 ) );
    CHECK( t->contains( "abX" ) == ! thrown );
    CHECK( t->size() == ( thrown ? 2u : 3u ) );
    } );
 }

// ExactCover::solve() with a visit that throws at the first solution:
// the links restored, so that a second solve finds the same solutions
ADS_TEST( "exact-cover-visit-throws" )
{
 // the 4-queens as an exact cover: the ranks and the files primary, the
 // diagonals secondary
 ExactCover x( 8 , 14 );
 for( int r = 0 ; r < 4 ; ++r )
  for( int c = 0 ; c < 4 ; ++c )
   x.addOption( { r , 4 + c , 8 + r + c , 15 + r - c + 3 } );
 CHECK_THROWS( x.solve( []( const std::vector< int > & ) -> bool {
  throw( Injected( "visit" ) );
  } ) ,
	       Injected );
 CHECK( x.solve( []( const std::vector< int > & ) { return( false ); } ) ==
	2 );
 }

// U323: an object moved from answers its const members, is copied and is
// destroyed as an empty one
ADS_TEST( "moved-from-objects" )
{
 std::vector< int > A( 100 );
 std::iota( A.begin() , A.end() , 0 );
 {
  SPlusTree< int > t( A ) , u( std::move( t ) );
  CHECK( t.size() == 0 && t.lowerBound( 1 ) == 0 && ! t.contains( 1 ) );
  SPlusTree< int > c( t );
  CHECK( c.size() == 0 );
  }
 {
  PackedMemoryArray< int > p( A ) , q( std::move( p ) );
  CHECK( p.size() == 0 && ! p.contains( 1 ) && ! p.lowerBound( 1 ) );
  PackedMemoryArray< int > c( p );
  CHECK( c.empty() && q.size() == 100 && q.contains( 1 ) );
  p.insert( 3 );
  CHECK( p.contains( 3 ) );
  }
 {
  Trie< int > t;
  t.insert( "abc" , 1 );
  Trie< int > u( std::move( t ) );
  CHECK( t.size() == 0 && ! t.contains( "abc" ) && u.contains( "abc" ) );
  RadixTree< int > r;
  r.insert( "abc" , 1 );
  r.insert( "abd" , 2 );
  RadixTree< int > s( std::move( r ) );
  CHECK( r.size() == 0 && ! r.contains( "abc" ) && s.size() == 2 );
  }
 {
  List< int > l;
  l.push_back( 1 );
  List< int > m( std::move( l ) );
  CHECK( l.size() == 0 && l.empty() && m.size() == 1 );
  List< int > c( l );
  CHECK( c.empty() );
  }
 {
  MultiStack< int > s( 2 );
  s.push( 0 , 1 );
  MultiStack< int > t( std::move( s ) ) , c( t );
  CHECK( t.size( 0 ) == 1 && c.top( 0 ) == 1 );
  }
 {
  ArrayQueue< int > q( 4 );
  q.enqueue( 1 );
  ArrayQueue< int > r( std::move( q ) );
  CHECK( q.size() == 0 && q.empty() && ! q.contains( 1 ) && r.size() == 1 );
  ArrayQueue< int > c( q );
  CHECK( c.size() == 0 );
  }
 {
  OrderMaintenanceList< int > o;
  auto e = o.addAfter( nullptr , 1 );
  o.addAfter( e , 2 );
  OrderMaintenanceList< int > p( std::move( o ) );
  CHECK( o.size() == 0 && p.size() == 2 );
  OrderMaintenanceList< int > q;
  q = std::move( p );
  CHECK( p.size() == 0 && q.size() == 2 &&
	 q.testBefore( q.first() , q.first() ) == false );
  }
 }

// U331: the string sorts and the trie on keys with long shared prefixes,
// in a thread with its default stack, which the recursion on the length
// of the keys overflowed
ADS_TEST( "deep-keys-iterative" )
{
 bool ok = false;
 std::thread t( [ & ] {
  // the strings a^i b, i up to 8192, shuffled: one bucket of all but one
  // string per character
  std::vector< std::string > S;
  for( int i = 1 ; i <= 8192 ; ++i )
   S.push_back( std::string( std::size_t( i ) , 'a' ) + 'b' );
  std::vector< std::string > R = S;
  std::reverse( S.begin() , S.end() );
  std::vector< std::string > M = S , Q = S;
  msdRadixSort( S );
  multikeyQuickSort( M );
  std::sort( R.begin() , R.end() );
  // 11 copies of a string of 2^20 characters and its prefixes
  for( int i = 0 ; i < 11 ; ++i )
   Q.push_back( std::string( std::size_t( 1 ) << 20 , 'a' ) );
  std::vector< std::string > Q2 = Q;
  multikeyQuickSort( Q );
  msdRadixSort( Q2 );
  // a trie with a key of 2^18 characters, visited, removed and destroyed
  Trie< int > T;
  T.insert( std::string( std::size_t( 1 ) << 18 , 'a' ) , 1 );
  T.insert( std::string( std::size_t( 1 ) << 17 , 'a' ) , 2 );
  const bool found = T.keysWithPrefix( "" ).size() == 2;
  T.remove( std::string( std::size_t( 1 ) << 17 , 'a' ) );
  ok = S == R && M == R && Q == Q2 && std::is_sorted( Q.begin() , Q.end() ) &&
       found && T.size() == 1;
  } );
 t.join();
 CHECK( ok );
 }

/*--------------------------------------------------------------------------*/

int main( int argc , char ** argv )
{
 return( ADS::test::main( argc , argv ) );
 }

/*--------------------------------------------------------------------------*/
/*------------------- End File engineered_exceptions.cpp -------------------*/
/*--------------------------------------------------------------------------*/
