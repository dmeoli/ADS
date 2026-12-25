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
 * `operator new` of this program counts, at the level 3 of the contracts.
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

#include "ADS/dictionary/AdaptiveRadixTree.h"
#include "ADS/dictionary/BucketCuckooTable.h"
#include "ADS/dictionary/ChainedHashTable.h"
#include "ADS/dictionary/CuckooHashing.h"
#include "ADS/dictionary/FlatHashTable.h"
#include "ADS/memory/CellHeap.h"
#include "ADS/numeric/BigInteger.h"
#include "ADS/queue/RingDeque.h"
#include "ADS/sequence/ContiguousDeque.h"
#include "ADS/sequence/List.h"
#include "ADS/sequence/RootishArrayStack.h"
#include "ADS/sequence/SinglyList.h"
#include "ADS/sequence/XorList.h"
#include "ADS/set/LinkedHashSet.h"
#include "ADS/tree/BTreeMap.h"
#include "ADS/tree/JoinTree.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <iterator>
#include <limits>
#include <map>
#include <new>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

/*--------------------------------------------------------------------------*/
/*------------------------- THE GLOBAL OPERATOR NEW ------------------------*/
/*--------------------------------------------------------------------------*/

namespace
{
long g_news = 0;         ///< the calls of the global operator new
long g_newBudget = -1;   ///< the budget of the global operator new

/// the memory of the global operator new, out of line so that the compiler
/// does not pair the call of std::free() with the operator new it inlined
ADS_NOINLINE void * take( std::size_t n ) { return( std::malloc( n ) ); }

/// the memory of take() freed, out of line as take()
ADS_NOINLINE void give( void * p ) { std::free( p ); }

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

void operator delete( void * p ) noexcept { give( p ); }

void operator delete( void * p , std::size_t ) noexcept { give( p ); }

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
std::vector< std::pair< typename M::Key , typename M::Value > > pairs(
  const M & m )
{
 std::vector< std::pair< typename M::Key , typename M::Value > > r;
 m.forEach( [ & ]( const auto & k , const auto & v ) {
  r.emplace_back( k , v );
  } );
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
  sweep( *b , make ,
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
  CHECK( g_news == news );               // nothing from operator new
  CHECK( Faults::allocated > allocs );   // the places and the counts
  }
 sweep( Faults::alloc , make , [ & ]( FT & t ) { t.insert( n , long( n ) ); } ,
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
 CHECK( t.max_size() >= ( std::size_t( 1 ) << 40 ) );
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
		Equal< NoDefault > > t;
 for( long i = 0 ; i < 1000 ; ++i )
  t.insert( NoDefault( i ) , NoDefault( -i ) );
 for( long i = 0 ; i < 1000 ; i += 2 )
  CHECK( t.remove( NoDefault( i ) ) );
 CHECK( t.size() == 500 );
 for( long i = 1 ; i < 1000 ; i += 2 )
  CHECK( t.find( NoDefault( i ) ) && *t.find( NoDefault( i ) ) ==
	 NoDefault( -i ) );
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
  sweep( b , make ,
	 [ & ]( BT & t ) { t.insert( CopyItem( x ) , CopyItem( x ) ); } ,
	 [ & ]( BT & t , bool thrown ) {
	  auto r = ref;
	  if( ! thrown || ( kAllContracts && t.size() == ref.size() + 1 ) )
	   r.emplace( CopyItem( x ) , CopyItem( x ) );
	  const auto p = pairs( t );
	  CHECK( p.size() == r.size() );
	  CHECK( std::equal( p.begin() , p.end() , r.begin() ,
			     []( const auto & a , const auto & c ) {
			      return( a.first == c.first &&
				      a.second == c.second );
			      } ) );
	  t.insert( CopyItem( -1 ) , CopyItem( 0 ) );  // checks the invariant
	  if constexpr( R ) {
	   const auto below = std::distance( r.begin() ,
					     r.lower_bound( CopyItem( x ) ) );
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
 sweep( Faults::copy , [ & ]( void ) { return( 0 ); } ,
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
 sweep( b , build ,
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
 using BT = BucketCuckooTable<
   long , CopyItem , Hash< long > , Equal< long > ,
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

// a move of a list promises no exception only if the sentinel it builds
// throws none; the digits of a number kept when an assignment throws
ADS_TEST( "minor-guarantees" )
{
 static_assert( std::is_nothrow_move_constructible_v< List< int > > );
 static_assert( ! std::is_nothrow_move_constructible_v< List< Loud > > );
 detail::Limbs l( 3 , 7 );
 g_newBudget = 0;
 CHECK_THROWS( l.assign( 1000 , 1 ) , std::bad_alloc );
 g_newBudget = -1;
 CHECK( l.size() == 3 && l[ 0 ] == 7 && l[ 2 ] == 7 );
 }

/*--------------------------------------------------------------------------*/

int main( int argc , char ** argv )
{
 return( ADS::test::main( argc , argv ) );
 }

/*--------------------------------------------------------------------------*/
/*------------------- End File engineered_exceptions.cpp -------------------*/
/*--------------------------------------------------------------------------*/
