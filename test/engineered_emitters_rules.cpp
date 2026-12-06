/*--------------------------------------------------------------------------*/
/*-------------------- File engineered_emitters_rules.cpp ------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * The rules that every structure of ADS that tells its changes follows,
 * beyond the book, checked structure by structure: an erasure is told
 * after the removal, so that an observer that reads the structure in its
 * `on()` finds the item gone, in a batch and out of one; a copy has no
 * observers, an assignment keeps those of the target and tells them
 * `Rebuilt`, and a move has no observers while those of the source keep it
 * and are told `Rebuilt` or `Cleared`; and every list of events has
 * `Rebuilt`, which the end of a mute sends.
 *
 *   engineered_emitters_rules <test>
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

#include "ADS/Modification.h"
#include "ADS/dictionary/DenseHashMap.h"
#include "ADS/dictionary/FlatHashTable.h"
#include "ADS/graph/ArrayGraph.h"
#include "ADS/graph/GridGraph.h"
#include "ADS/graph/ListGraph.h"
#include "ADS/graph/StaticGraph.h"
#include "ADS/mfset/UnionFind.h"
#include "ADS/priority/BucketQueue.h"
#include "ADS/priority/DialQueue.h"
#include "ADS/priority/IndexedDaryHeap.h"
#include "ADS/priority/RadixHeap.h"
#include "ADS/priority/WorkingSetHeap.h"
#include "ADS/sequence/ObservableArray.h"
#include "ADS/set/RoaringBitmap.h"
#include "ADS/tree/BTree.h"
#include "ADS/tree/BTreeMap.h"
#include "ADS/tree/JoinTree.h"
#include "ADS/tree/LinkCutTree.h"

#include <cstddef>
#include <cstdint>
#include <functional>
#include <memory>
#include <ranges>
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
/*------------------------------- THE LOG ----------------------------------*/
/*--------------------------------------------------------------------------*/

/// an observer of every event of a structure: it counts the erasures, and
/// among them those for which `gone( e )`, a test that reads the
/// structure, is false; the `Rebuilt` and the `Cleared`; and the others
template< class F >
struct Log
{
 F gone;
 int erased = 0 , present = 0 , rebuilt = 0 , cleared = 0 , other = 0;
 explicit Log( F f ) : gone( std::move( f ) ) { }
 template< class E >
  requires( ! std::ranges::range< E > )  // one event, never a span
 void on( const E & e ) noexcept {
  constexpr mod::Role r = mod::role_of< E >;
  if constexpr( ( r == mod::Role::Erase ) || ( r == mod::Role::BulkErase ) ) {
   ++erased;
   present += gone( e ) ? 0 : 1;
   }
  else if constexpr( r == mod::Role::Rebuild )
   ++rebuilt;
  else if constexpr( r == mod::Role::Clear )
   ++cleared;
  else
   ++other;
  }
 };

/// an observer that ignores the structure it reads
inline const auto never = []( const auto & )
{ return( true ); };
using Counter = Log< std::decay_t< decltype( never ) > >;

/// the copy, the assignment and the move of the structures made by
/// `make()` (non empty, of the policy `Dynamic<>`), changed by `touch()`,
/// against the rule of `mod::SubjectMember`; with `copies` false only the
/// move
template< class X , class Make , class Touch >
void rule( Make make , Touch touch , bool copies = true )
{
 constexpr bool rebuilds =
   mod::contains_v< mod::Rebuilt , typename X::modifications >;
 static_assert( rebuilds , "every list has Rebuilt" );
 X a = make();
 Counter o( never );
 a.subject().attach( o );
 touch( a );
 const int seen = o.other;
 CHECK( seen > 0 );
 if constexpr( std::is_copy_constructible_v< X > )
  if( copies ) {
   X c( a );  // a copy: no observer
   touch( c );
   CHECK( o.other == seen );
   touch( a );  // the source keeps its observers
   CHECK( o.other > seen );
   X d = make();
   Counter p( never );
   d.subject().attach( p );
   const int r = p.rebuilt;
   d = a;  // an assignment: the observers of the target, told Rebuilt
   CHECK( ( p.rebuilt > r ) && ( o.rebuilt == 0 ) );
   const int q = p.other;
   touch( d );
   CHECK( p.other > q );
   }
 const int r = o.rebuilt + o.cleared , s = o.other;
 X m( std::move( a ) );  // a move: no observer, the source told
 CHECK( o.rebuilt + o.cleared > r );
 touch( m );
 CHECK( o.other == s );
 }

}  // end( namespace )

/*--------------------------------------------------------------------------*/
/*-------------------------------- THE TESTS -------------------------------*/
/*--------------------------------------------------------------------------*/

// each structure: an observer that reads it in on() of an erasure finds
// the item gone, out of a batch and at the close of one
ADS_TEST( "rule-after" )
{
 {
  IndexedDaryHeap< int , 4 , Dynamic<> > h( 8 );
  Log o( [ & ]( const auto & e ) { return( ! h.contains( e.h ) ); } );
  h.attach( o );
  for( int i = 0 ; i < 8 ; ++i )
   h.push( i , 10 - i );
  h.erase( 3 );
  h.pop();
  {
   auto b = batch( h );
   h.erase( 1 );
   h.pop();
   }
  CHECK( ( o.erased == 4 ) && ( o.present == 0 ) );
  }
 {
  WorkingSetHeap< int , Dynamic<> > h( 8 );
  Log o( [ & ]( const auto & e ) { return( ! h.contains( e.h ) ); } );
  h.attach( o );
  for( int i = 0 ; i < 8 ; ++i )
   h.push( i , 10 - i );
  h.erase( 3 );
  h.pop();
  CHECK( ( o.erased == 2 ) && ( o.present == 0 ) );
  }
 {
  // a graph: an edge deleted, and a node with its edges
  ListGraph< int , std::monostate , Dynamic<> > g( 4 );
  Log o( [ & ]( const auto & e ) {
   if constexpr( requires { e.h.v; } )
    return( ! g.hasNode( e.h.u ) || ! g.hasNode( e.h.v ) ||
	     ! g.hasEdge( e.h.u , e.h.v ) );
   else
    return( ! g.hasNode( e.h ) );
   } );
  g.attach( o );
  g.insertEdge( 0 , 1 , 1 );
  g.insertEdge( 2 , 1 , 1 );
  g.insertEdge( 1 , 3 , 1 );
  g.deleteEdge( 0 , 1 );
  g.deleteNode( 1 );  // two edges, then the node
  {
   auto b = batch( g );
   g.insertEdge( 0 , 2 , 1 );
   g.deleteNode( 2 );
   }
  CHECK( ( o.erased == 5 ) && ( o.present == 0 ) );
  }
 // the queues with no handles: the size already less by one
 std::size_t n = 0;
 const auto smaller = [ & ]( const auto & q ) {
  return( [ &n , p = &q ]( const auto & ) { return( p->size() + 1 == n ); } );
  };
 {
  DialQueue< int , std::uint32_t , Dynamic<> > q( 31 );
  Log o( smaller( q ) );
  q.attach( o );
  for( int i = 0 ; i < 6 ; ++i )
   q.push( i , std::uint32_t( i ) );
  for( int i = 0 ; i < 3 ; ++i ) {
   n = q.size();
   q.pop();
   }
  CHECK( ( o.erased == 3 ) && ( o.present == 0 ) );
  }
 {
  RadixHeap< int , std::uint32_t , 4 , std::allocator< int > , Dynamic<> > q;
  Log o( smaller( q ) );
  q.attach( o );
  for( int i = 0 ; i < 6 ; ++i )
   q.push( i , std::uint32_t( i ) );
  for( int i = 0 ; i < 3 ; ++i ) {
   n = q.size();
   q.pop();
   }
  CHECK( ( o.erased == 3 ) && ( o.present == 0 ) );
  // extractBelow(): each erasure told after the whole extraction
  Log x( [ & ]( const auto & ) { return( q.size() == 1 ); } );
  q.attach( x );
  q.extractBelow( 5 , []( int , std::uint32_t ) { } );
  CHECK( ( x.erased == 2 ) && ( x.present == 0 ) );
  }
 {
  BucketQueue< int , int , LargestSecondKey , Dynamic<> > q;
  Log o( smaller( q ) );
  q.attach( o );
  for( int i = 0 ; i < 6 ; ++i )
   q.push( i , i , 0 );
  for( int i = 0 ; i < 3 ; ++i ) {
   n = q.size();
   q.pop();
   }
  CHECK( ( o.erased == 3 ) && ( o.present == 0 ) );
  }
 {
  ObservableArray< int , Dynamic<> > a( 4 , 1 );
  Log o( [ & ]( const auto & e ) {
   if constexpr( requires { e.h; } )
    return( a.size() == e.h );
   else
    return( true );
   } );
  a.attach( o );
  a.pop_back();
  {
   auto b = batch( a );
   a.pop_back();
   }
  CHECK( ( o.erased == 2 ) && ( o.present == 0 ) );
  }
 {
  BTree< int , int , Dynamic<> > t( 2 );
  Log o( [ & ]( const auto & e ) { return( ! t.contains( e.h ) ); } );
  t.attach( o );
  for( int i = 0 ; i < 20 ; ++i )
   t.insert( i , i );
  for( int i = 0 ; i < 20 ; i += 3 )
   t.remove( i );
  CHECK( ( o.erased == 7 ) && ( o.present == 0 ) );
  }
 {
  using M =
    DenseHashMap< int , int , DefaultHash< int > , std::equal_to< int > ,
		  std::allocator< std::pair< const int , int > > , Dynamic<> >;
  M m;
  Log o( [ & ]( const auto & e ) { return( ! m.contains( e.h ) ); } );
  m.attach( o );
  for( int i = 0 ; i < 20 ; ++i )
   m.insert( i , i );
  for( int i = 0 ; i < 20 ; i += 4 )
   m.remove( i );
  CHECK( ( o.erased == 5 ) && ( o.present == 0 ) );
  }
 {
  using M =
    FlatHashTable< int , int , DefaultHash< int > , std::equal_to< int > ,
		   std::allocator< std::pair< const int , int > > ,
		   Dynamic<> >;
  M m;
  Log o( [ & ]( const auto & e ) { return( ! m.contains( e.h ) ); } );
  m.attach( o );
  for( int i = 0 ; i < 20 ; ++i )
   m.insert( i , i );
  for( int i = 0 ; i < 20 ; i += 4 )
   m.remove( i );
  {
   auto t = batch( m );
   m.remove( 1 );
   }
  CHECK( ( o.erased == 6 ) && ( o.present == 0 ) );
  }
 {
  using M =
    BTreeMap< int , int , std::less< int > , 512 , false ,
	      HugePageAllocator< std::pair< const int , int > > , Dynamic<> >;
  M m;
  Log o( [ & ]( const auto & e ) { return( ! m.contains( e.h ) ); } );
  m.attach( o );
  for( int i = 0 ; i < 200 ; ++i )
   m.insert( i , i );
  for( int i = 0 ; i < 200 ; i += 4 )
   m.remove( i );
  {
   auto t = batch( m );
   m.remove( 1 );
   m.erase( m.lowerBound( 2 ) );
   }
  CHECK( ( o.erased == 52 ) && ( o.present == 0 ) );
  }
 {
  BasicRoaringBitmap< detail::RoaringEngine , Dynamic<> > r , s;
  Log o( [ & ]( const auto & e ) {
   if constexpr( requires { e.h; } )
    return( ! r.contains( e.h ) );
   else {
    for( const std::uint32_t x : e.hs )
     if( r.contains( x ) )
      return( false );
    return( true );
    }
   } );
  r.attach( o );
  for( std::uint32_t i = 0 ; i < 20 ; ++i )
   r.insert( i );
  for( std::uint32_t i = 10 ; i < 30 ; ++i )
   s.insert( i );
  r.remove( 3 );
  r.differenceWith( s );  // the items 10 to 19 leave
  CHECK( ( o.erased == 2 ) && ( o.present == 0 ) && ( r.size() == 9 ) );
  }
 {
  JoinTree< int , int , AVLBalance , NoAugmentation , Dynamic<> > t( 7 );
  Log o( [ & ]( const auto & e ) { return( ! t.contains( e.h ) ); } );
  t.subject().attach( o );
  for( int i = 0 ; i < 20 ; ++i )
   t.insert( i , i );
  for( int i = 0 ; i < 20 ; i += 5 )
   t.remove( i );
  CHECK( ( o.erased == 4 ) && ( o.present == 0 ) );
  }
 {
  LinkCutTree< long long , std::plus< long long > , Dynamic<> > f( 6 );
  std::vector< int > cuts;
  Log o( [ & ]( const auto & e ) {
   cuts.push_back( e.key.first );
   return( true );
   } );
  f.attach( o );
  f.link( 1 , 0 );
  f.link( 2 , 1 );
  f.cut( 2 , 1 );
  CHECK( ( o.erased == 1 ) && ! f.connected( 2 , 1 ) && ( cuts.size() == 1 ) );
  }
 }

// each structure of the policy Dynamic<>: a copy has no observers, an
// assignment keeps those of the target and tells them Rebuilt, a move has
// no observers and its source is told Rebuilt or Cleared; with
// NoObservers, the copies and the moves are those of the plain structure
ADS_TEST( "rule-copy" )
{
 using H = IndexedDaryHeap< int , 4 , Dynamic<> >;
 rule< H >(
   [] {
    H h( 8 );
    h.push( 0 , 1 );
    return( h );
    } ,
   []( H & h ) { h.push( int( h.size() ) , 2 ); } );
 using W = WorkingSetHeap< int , Dynamic<> >;
 rule< W >(
   [] {
    W h( 8 );
    h.push( 0 , 1 );
    return( h );
    } ,
   []( W & h ) { h.push( int( h.size() ) , 2 ); } );
 using D = DialQueue< int , std::uint32_t , Dynamic<> >;
 rule< D >(
   [] {
    D q( 31 );
    q.push( 0 , 1 );
    return( q );
    } ,
   []( D & q ) { q.push( 1 , 2 ); } );
 using R =
   RadixHeap< int , std::uint32_t , 4 , std::allocator< int > , Dynamic<> >;
 rule< R >(
   [] {
    R q;
    q.push( 0 , 1 );
    return( q );
    } ,
   []( R & q ) { q.push( 1 , 2 ); } );
 using B = BucketQueue< int , int , LargestSecondKey , Dynamic<> >;
 rule< B >(
   [] {
    B q;
    q.push( 0 , 1 , 0 );
    return( q );
    } ,
   []( B & q ) { q.push( 1 , 2 , 0 ); } );
 using A = ObservableArray< int , Dynamic<> >;
 rule< A >( [] { return( A( 3 , 0 ) ); } , []( A & a ) { a.push_back( 1 ); } );
 using T = BTree< int , int , Dynamic<> >;
 rule< T >(
   [] {
    T t( 2 );
    t.insert( 0 , 0 );
    return( t );
    } ,
   []( T & t ) { t.insert( int( t.size() ) , 1 ); } , false );
 using M =
   DenseHashMap< int , int , DefaultHash< int > , std::equal_to< int > ,
		 std::allocator< std::pair< const int , int > > , Dynamic<> >;
 rule< M >(
   [] {
    M m;
    m.insert( 0 , 0 );
    return( m );
    } ,
   []( M & m ) { m.insert( int( m.size() ) , 1 ); } );
 using FM =
   FlatHashTable< int , int , DefaultHash< int > , std::equal_to< int > ,
		  std::allocator< std::pair< const int , int > > , Dynamic<> >;
 rule< FM >(
   [] {
    FM m;
    m.insert( 0 , 0 );
    return( m );
    } ,
   []( FM & m ) { m.insert( int( m.size() ) , 1 ); } );
 using BM =
   BTreeMap< int , int , std::less< int > , 512 , false ,
	     HugePageAllocator< std::pair< const int , int > > , Dynamic<> >;
 rule< BM >(
   [] {
    BM m;
    m.insert( 0 , 0 );
    return( m );
    } ,
   []( BM & m ) { m.insert( int( m.size() ) , 1 ); } );
 using RB = BasicRoaringBitmap< detail::RoaringEngine , Dynamic<> >;
 rule< RB >(
   [] {
    RB r;
    r.insert( 0 );
    return( r );
    } ,
   []( RB & r ) { r.insert( std::uint32_t( r.size() ) ); } );
 using J = JoinTree< int , int , AVLBalance , NoAugmentation , Dynamic<> >;
 rule< J >(
   [] {
    J t( 7 );
    t.insert( 0 , 0 );
    return( t );
    } ,
   []( J & t ) { t.insert( int( t.size() ) , 1 ); } );
 using U = DisjointSets< Union::SIZE , Compression::HALVING , Dynamic<> >;
 int k = 0;
 rule< U >( [] { return( U( 40 ) ); } ,
	    [ & ]( U & u ) {
	     ++k;
	     u.merge( 0 , k );
	     } );
 using F = LinkCutTree< long long , std::plus< long long > , Dynamic<> >;
 int l = 0;
 rule< F >( [] { return( F( 40 ) ); } ,
	    [ & ]( F & f ) {
	     ++l;
	     f.link( l , 0 );
	     } );
 using G = GridGraph< int , int , Dynamic<> >;
 int c = 0;
 rule< G >( [] { return( G( 2 , 3 , std::vector< int >( 6 , 1 ) ) ); } ,
	    [ & ]( G & g ) { g.setCost( 0 , 2 + ( c++ ) ); } );
 // the graphs, each touch a change of a weight
 using LGr = ListGraph< int , std::monostate , Dynamic<> >;
 int w = 0;
 rule< LGr >(
   [] {
    LGr g( 3 );
    g.insertEdge( 0 , 1 , 1 );
    return( g );
    } ,
   [ & ]( LGr & g ) { g.insertEdge( 0 , 1 , 2 + ( w++ ) ); } );
 using Edges = std::vector< std::tuple< int , int , int > >;
 using AGr = ArrayGraph< int , Dynamic<> >;
 rule< AGr >( [] { return( AGr( 3 , Edges{ { 0 , 1 , 1 } } ) ); } ,
	      [ & ]( AGr & g ) { g.setWeight( 0 , 1 , 2 + ( w++ ) ); } );
 using SGr = StaticGraph< int , ArcLayout::Separate , Dynamic<> >;
 rule< SGr >( [] { return( SGr( 3 , Edges{ { 0 , 1 , 1 } } , false ) ); } ,
	      [ & ]( SGr & g ) { g.setWeight( 1 , 0 , 2 + ( w++ ) ); } );

 // with NoObservers the subject takes no storage and the copies stay
 static_assert(
   std::is_empty_v< mod::SubjectMember< NoObservers , A::modifications > > );
 static_assert( std::is_trivially_copyable_v<
		mod::SubjectMember< NoObservers , A::modifications > > );
 static_assert(
   std::is_copy_constructible_v< ObservableArray< int > > &&
   std::is_nothrow_move_constructible_v< ObservableArray< int > > );

 // the members of the subject come from mod::Observed, an empty base that
 // adds no storage: the structure is as large as its data
 static_assert( std::is_empty_v< mod::Observed< A > > &&
		std::is_base_of_v< mod::Observed< A > , A > );
 static_assert( sizeof( ObservableArray< int > ) ==
		sizeof( std::vector< int > ) );
 static_assert(
   std::is_same_v< decltype( std::declval< A & >().subject() ) ,
		   A::Subject & > &&
   std::is_same_v< decltype( std::declval< const A & >().subject() ) ,
		   const A::Subject & > );
 A x;
 Counter o( never );
 const int id = x.attach( o );
 x.push_back( 1 );
 CHECK( o.other == 1 );
 x.detach( id );
 x.push_back( 2 );
 CHECK( o.other == 1 );
 }

// every list of events has Rebuilt, and the end of a mute sends it
ADS_TEST( "rule-rebuilt" )
{
 using G = GridGraph< int , int , Dynamic<> >;
 static_assert( mod::contains_v< mod::Rebuilt , G::modifications > );
 G g( 2 , 3 , std::vector< int >( 6 , 1 ) );
 Counter o( never );
 g.subject().attach( o );
 {
  auto q = quiet( g );
  g.setCost( 1 , 5 );
  }
 CHECK( ( o.rebuilt == 1 ) && ( o.other == 0 ) );
 g.setCost( 1 , 6 );
 CHECK( o.other == 1 );
 // the graphs of ADS, whose lists have Rebuilt too
 using LGr = ListGraph< int , std::monostate , Dynamic<> >;
 static_assert( mod::contains_v< mod::Rebuilt , LGr::modifications > );
 LGr h( 3 );
 Counter p( never );
 h.subject().attach( p );
 {
  auto q = quiet( h );
  h.insertEdge( 0 , 1 , 1 );
  }
 CHECK( ( p.rebuilt == 1 ) && ( p.other == 0 ) );
 h.deleteEdge( 0 , 1 );
 CHECK( ( p.erased == 1 ) && ( p.other == 0 ) );
 }

// an observer kept from hearing by ADS::as(): the changes made under the
// guard reach the others alone, out of a batch and in one, each observer
// receiving at the close the net effect of the changes it may hear
namespace
{

/// the values written that an observer of the array received, in order
template< bool Kept >
struct Writes
{
 static constexpr bool inhibitable = Kept;
 std::vector< std::pair< std::size_t , int > > got;
 void on( const mod::Assigned< std::size_t , int > & e ) {
  got.emplace_back( e.h , e.to );
  }
 };

using Got = std::vector< std::pair< std::size_t , int > >;

/// the same history on an array a whose observer k is kept by keep( a ),
/// p never kept
template< class A , class K , class P , class Keep >
void history( A & a , K & k , P & p , Keep keep )
{
 a.set( 0 , 1 );
 {
  auto g = keep( a );
  a.set( 1 , 2 );
  }
 a.set( 2 , 3 );
 CHECK( ( k.got == Got{ { 0 , 1 } , { 2 , 3 } } ) );
 CHECK( ( p.got == Got{ { 0 , 1 } , { 1 , 2 } , { 2 , 3 } } ) );
 k.got.clear();
 p.got.clear();
 {
  auto b = batch( a );
  a.set( 0 , 5 );
  {
   auto g = keep( a );
   a.set( 0 , 6 );
   a.set( 1 , 7 );
   }
  a.set( 2 , 8 );
  CHECK( k.got.empty() && p.got.empty() );
  }
 CHECK( ( k.got == Got{ { 0 , 5 } , { 2 , 8 } } ) );
 CHECK( ( p.got == Got{ { 0 , 6 } , { 1 , 7 } , { 2 , 8 } } ) );
 k.got.clear();
 p.got.clear();
 {
  auto g = keep( a );  // a batch inside the guard: nothing to k
  auto b = batch( a );
  a.set( 3 , 9 );
  }
 CHECK( k.got.empty() && ( p.got == Got{ { 3 , 9 } } ) );
 p.got.clear();
 {
  auto b = batch( a );  // the guard still open at the close
  a.set( 3 , 10 );
  auto g = keep( a );
  a.set( 3 , 11 );
  b.close();
  }
 CHECK( ( k.got == Got{ { 3 , 10 } } ) && ( p.got == Got{ { 3 , 11 } } ) );
 k.got.clear();
 p.got.clear();
 {
  auto g = keep( a );  // nested guards: the outer one decides
  {
   auto h = keep( a );
   }
  a.set( 1 , 12 );
  }
 a.set( 1 , 13 );
 CHECK( ( k.got == Got{ { 1 , 13 } } ) &&
	( p.got == Got{ { 1 , 12 } , { 1 , 13 } } ) );
 }

}  // end( namespace )

ADS_TEST( "rule-as" )
{
 {
  Writes< true > k;
  Writes< false > p;
  ObservableArray< int , Static< Writes< true > , Writes< false > > > a( 4 ,
									 0 ,
									 k ,
								       p );
  history( a , k , p , [ & ]( auto & x ) { return( as( x , k ) ); } );
  }
 {
  Writes< false > k , p;  // any dynamic observer, by its number
  ObservableArray< int , Dynamic<> > a( 4 , 0 );
  const int id = a.attach( k );
  a.attach( p );
  history( a , k , p , [ & ]( auto & x ) { return( as( x , id ) ); } );
  }
 {
  Writes< true > k;  // a static one kept, a dynamic one not
  Writes< false > p;
  ObservableArray< int , Both< Static< Writes< true > > , Dynamic<> > > a( 4 ,
									   0 ,
									 k );
  a.attach( p );
  history( a , k , p , [ & ]( auto & x ) { return( as( x , k ) ); } );
  }
 }

/*--------------------------------------------------------------------------*/

int main( int argc , char ** argv )
{
 return( ADS::test::main( argc , argv ) );
 }

/*--------------------------------------------------------------------------*/
/*----------------- End File engineered_emitters_rules.cpp -----------------*/
/*--------------------------------------------------------------------------*/
