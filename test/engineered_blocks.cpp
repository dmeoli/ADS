/*--------------------------------------------------------------------------*/
/*----------------------- File engineered_blocks.cpp -----------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * Tests of the tree of blocks of Modification.h, beyond the book: the
 * events of the inner blocks (their roles, effects, directions, concerns,
 * origins and inverses), the policy Relay at the depths one and two, with
 * an outer subject static, dynamic or with no observers (and then an empty
 * subject), the arrays of inner blocks told apart by their index, the
 * coalescing per block in the order of the first events, the batches
 * opened at different levels and the channels, the observers at several
 * levels at once, the mutes of a block, an observer that throws outside
 * and inside a batch, the translation of the events of a block coexisting
 * with their relay, and two uses of the library: the shortest paths of
 * ShortestPathsObserver kept on a graph that is an inner block, against
 * the same observer on the graph alone, and the frontier TableHeap of a
 * table that is an inner block. At the level 3 of the contracts.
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
#include "ADS/graph/ListGraph.h"
#include "ADS/graph/Observable.h"
#include "ADS/graph/Reoptimization.h"
#include "ADS/priority/IndexedDaryHeap.h"
#include "ADS/sequence/ObservableArray.h"

#include <algorithm>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <random>
#include <stdexcept>
#include <string>
#include <tuple>
#include <type_traits>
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
/*------------------------------- THE EVENTS -------------------------------*/
/*--------------------------------------------------------------------------*/

using Set = mod::Assigned< std::size_t , int >;
using Push = mod::Inserted< std::size_t , std::size_t , int >;
using Pop = mod::Erased< std::size_t , std::size_t , int >;
using Cut = mod::BulkErased< std::size_t >;
using ArrayEvents =
  mod::list< Set , Push , Pop , Cut , mod::Cleared , mod::Rebuilt >;
static_assert(
  std::is_same_v< ArrayEvents , ObservableArray< int >::modifications > );

struct Cells
{ };  ///< the tag of the array of a model

struct Zone
{ };  ///< the tag of the model of a region

/// the tag of the rows of a grid, an array of inner blocks
struct Rows
{
 static constexpr bool indexed = true;
 };

struct Ticks
{ };  ///< the tag of the counter of a holder

/// the budget of a model changed, an event of the model itself
using Budget = mod::Changed< mod::Cost , int , long long >;

/// a cell emptied, the event into which a model translates a value of
/// its array set to 0
struct Emptied
{
 static constexpr unsigned effects = mod::effect::shrinks;  ///< it shrinks
 std::size_t cell;                                          ///< the cell
 bool operator==( const Emptied & ) const = default;
 };

// the effects of an event of the structure itself, read by the subjects
static_assert( mod::effects_of< Emptied > == mod::effect::shrinks );

/// the value of a counter changed
using Tick = mod::Assigned< int , long long >;

/// a cell emptied, with its provenance: the change of the array it comes
/// from
using Traced = mod::Derived< Emptied , mod::Inner< Cells , Set > >;

template< class X >
std::string str( X x )
{
 return( std::to_string( x ) );
 }

/// the text of an event
[[maybe_unused]] std::string show( const Set & e )
{
 return( "set " + str( e.h ) + " " + str( e.from ) + ">" + str( e.to ) );
 }
[[maybe_unused]] std::string show( const Push & e )
{
 return( "push " + str( e.h ) + " " + str( e.value ) );
 }
[[maybe_unused]] std::string show( const Pop & e )
{
 return( "pop " + str( e.h ) + " " + str( e.value ) );
 }
[[maybe_unused]] std::string show( const Cut & e )
{
 return( "cut " + str( e.hs.size() ) );
 }
[[maybe_unused]] std::string show( const mod::Cleared & )
{
 return( "cleared" );
 }
[[maybe_unused]] std::string show( const mod::Rebuilt & )
{
 return( "rebuilt" );
 }
[[maybe_unused]] std::string show( const Budget & e )
{
 return( "budget " + str( e.from ) + ">" + str( e.to ) );
 }
[[maybe_unused]] std::string show( const Emptied & e )
{
 return( "emptied " + str( e.cell ) );
 }
[[maybe_unused]] std::string show( const Traced & e )
{
 return( "emptied " + str( e.e.cell ) + " from " + str( e.from.e.h ) );
 }
[[maybe_unused]] std::string show( const Tick & e )
{
 return( "tick " + str( e.from ) + ">" + str( e.to ) );
 }
template< class W >
[[maybe_unused]] std::string show( const EdgeInserted< W > & e )
{
 return( "edge+ " + str( e.h.u ) + "," + str( e.h.v ) );
 }
template< class W >
[[maybe_unused]] std::string show( const EdgeDeleted< W > & e )
{
 return( "edge- " + str( e.h.u ) + "," + str( e.h.v ) );
 }
template< class W >
[[maybe_unused]] std::string show( const WeightChanged< W > & e )
{
 return( "weight " + str( e.h.u ) + "," + str( e.h.v ) );
 }
[[maybe_unused]] std::string show( const NodeInserted & e )
{
 return( "node+ " + str( e.h ) );
 }
[[maybe_unused]] std::string show( const NodeDeleted & e )
{
 return( "node- " + str( e.h ) );
 }

[[maybe_unused]] std::string tagName( Cells )
{
 return( "cells" );
 }
[[maybe_unused]] std::string tagName( Zone )
{
 return( "zone" );
 }
[[maybe_unused]] std::string tagName( Rows )
{
 return( "rows" );
 }
[[maybe_unused]] std::string tagName( Ticks )
{
 return( "ticks" );
 }

template< class T , class E >
[[maybe_unused]] std::string show( const mod::Inner< T , E > & x )
{
 std::string s = tagName( T() );
 if constexpr( mod::indexed_v< T > )
  s += str( x.at );
 return( s + ":" + show( x.e ) );
 }

/*--------------------------------------------------------------------------*/
/*---------------------------- THE OBSERVERS -------------------------------*/
/*--------------------------------------------------------------------------*/

/// records the text of every event, one by one (an event that has a text,
/// so that a span is never taken for one)
struct Log
{
 std::vector< std::string > seen;
 template< class E >
  requires requires( const E & x ) { show( x ); }
 void on( const E & e ) noexcept {
  seen.push_back( show( e ) );
  }
 };

/// records the text of every event and the groups, as braces
struct GLog
{
 std::vector< std::string > seen;
 int begins = 0;
 template< class E >
  requires requires( const E & x ) { show( x ); }
 void on( const E & e ) noexcept {
  seen.push_back( show( e ) );
  }
 void group_begin( void ) {
  ++begins;
  seen.push_back( "{" );
  }
 void group_end( void ) { seen.push_back( "}" ); }
 };

/// wants the budget alone, never an event of an inner block
struct BudgetOnly
{
 long long last = 0;
 void on( const Budget & e ) { last = e.to; }
 };

/// throws at each tick of a counter
struct Thrower
{
 int told = 0;
 void on( const mod::Inner< Ticks , Tick > & ) {
  ++told;
  throw( std::runtime_error( "a tick refused" ) );
  }
 };

/// translates a value of the array of a model set to 0 into `Emptied`
template< class S >
struct Translator
{
 S * out = nullptr;
 int told = 0;
 void on( const Set & e ) {
  ++told;
  if( ( e.to == 0 ) && ( e.from != 0 ) )
   if constexpr( S::template listened< Emptied > )
    if( out->template live< Emptied >() )
     out->emit( Emptied{ e.h } );
  }
 };

/// the lines of a log, for the checks
using Lines = std::vector< std::string >;

/*--------------------------------------------------------------------------*/
/*----------------------------- THE STRUCTURES -----------------------------*/
/*--------------------------------------------------------------------------*/

/// a model: a budget of its own and an array of cells, its inner block of
/// tag Cells, whose subject is Relay with the observers of `Own`
template< class Policy , class Own = NoObservers >
class Model
{
 public:
 using modifications =
   mod::concat_t< mod::list< Budget , Emptied , Traced , mod::Rebuilt > ,
		  mod::inner_t< Cells , ArrayEvents > >;
 using Subject = typename Policy::template bind< modifications >;
 using Array = ObservableArray< int , Relay< Subject , Cells , Own > >;

 /// n cells, the static observers o... of the model
 template< class... O >
 explicit Model( std::size_t n , O &... o )
     : f_sub( o... ) , f_a( n , 0 , f_sub ) { }

 /// the observers i... of the array, n cells, the static observers o...
 /// of the model
 template< class... I , class... O >
 Model( std::tuple< I &... > i , std::size_t n , O &... o )
     : f_sub( o... ) ,
       f_a( std::apply(
	 [ & ]( I &... x ) { return( Array( n , 0 , f_sub , x... ) ); } ,
	 i ) ) {
  }

 void setBudget( long long b ) {
  if constexpr( Subject::template listened< Budget > )
   if( f_sub.template live< Budget >() ) {
    const Budget e{ 0 , f_b , b };
    f_b = b;
    f_sub.emit( e );
    return;
    }
  f_b = b;
  }

 void rebuild( void ) {
  if constexpr( Subject::template listened< mod::Rebuilt > )
   if( f_sub.template live< mod::Rebuilt >() )
    f_sub.emit( mod::Rebuilt{} );
  }

 [[nodiscard]] long long budget( void ) const { return( f_b ); }
 Array & cells( void ) { return( f_a ); }
 Subject & subject( void ) { return( f_sub ); }

 private:
 long long f_b = 0;
 ADS_NO_UNIQUE_ADDRESS Subject f_sub;
 Array f_a;
 };

/// a region: a budget of its own and a model, its inner block of tag Zone,
/// whose subject is Relay with the observers of `MidOwn` (those of the
/// array of the model in `InOwn`)
template< class Policy , class MidOwn = NoObservers ,
	  class InOwn = NoObservers >
class Region
{
 public:
 using modifications = mod::concat_t<
   mod::list< Budget > ,
   mod::inner_t< Zone , typename Model< NoObservers >::modifications > >;
 using Subject = typename Policy::template bind< modifications >;
 using Inside = Model< Relay< Subject , Zone , MidOwn > , InOwn >;

 /// n cells, the observers m... of the model and i... of its array, the
 /// static observers o... of the region
 template< class... M , class... I , class... O >
 Region( std::size_t n , std::tuple< M &... > m , std::tuple< I &... > i ,
	 O &... o )
     : f_sub( o... ) ,
       f_m( std::apply(
	 [ & ]( M &... x ) { return( Inside( i , n , f_sub , x... ) ); } ,
	 m ) ) {
  }

 Inside & model( void ) { return( f_m ); }
 Subject & subject( void ) { return( f_sub ); }

 private:
 ADS_NO_UNIQUE_ADDRESS Subject f_sub;
 Inside f_m;
 };

/// a grid: r rows of c cells, an array of inner blocks of tag Rows, each
/// linked to the subject with its index
template< class Policy >
class Grid
{
 public:
 using modifications = mod::inner_t< Rows , ArrayEvents >;
 using Subject = typename Policy::template bind< modifications >;
 using Row = ObservableArray< int , Relay< Subject , Rows > >;

 template< class... O >
 Grid( std::size_t r , std::size_t c , O &... o ) : f_sub( o... ) {
  f_rows.reserve( r );
  for( std::size_t i = 0 ; i < r ; ++i ) {
   auto l = mod::link( f_sub , i );
   f_rows.emplace_back( c , 0 , l );
   }
  }

 Row & row( std::size_t i ) { return( f_rows[ i ] ); }
 Subject & subject( void ) { return( f_sub ); }

 private:
 ADS_NO_UNIQUE_ADDRESS Subject f_sub;
 std::vector< Row > f_rows;
 };

/// a counter that tells its changes with the strong guarantee
template< class Policy >
class Counter
{
 public:
 using modifications = mod::list< Tick >;
 using Subject = typename Policy::template bind< modifications >;

 template< class... O >
 explicit Counter( O &... o ) : f_sub( o... ) { }

 void set( long long x ) {
  if constexpr( Subject::template listened< Tick > )
   if( f_sub.template live< Tick >() ) {
    const Tick e{ 0 , f_v , x };
    f_v = x;
    f_sub.emit( e , [ & , old = e.from ]() noexcept { f_v = old; } );
    return;
    }
  f_v = x;
  }

 [[nodiscard]] long long value( void ) const { return( f_v ); }
 Subject & subject( void ) { return( f_sub ); }

 private:
 long long f_v = 0;
 ADS_NO_UNIQUE_ADDRESS Subject f_sub;
 };

/// a holder of a counter, its inner block of tag Ticks
template< class Policy , class Own = NoObservers >
class Holder
{
 public:
 using modifications = mod::inner_t< Ticks , mod::list< Tick > >;
 using Subject = typename Policy::template bind< modifications >;
 using Inside = Counter< Relay< Subject , Ticks , Own > >;

 template< class... I , class... O >
 Holder( std::tuple< I &... > i , O &... o )
     : f_sub( o... ) ,
       f_c( std::apply(
	 [ & ]( I &... x ) { return( Inside( f_sub , x... ) ); } , i ) ) { }

 Inside & counter( void ) { return( f_c ); }
 Subject & subject( void ) { return( f_sub ); }

 private:
 ADS_NO_UNIQUE_ADDRESS Subject f_sub;
 Inside f_c;
 };

/// a network: a budget of its own and a graph, its inner block of tag Arcs
struct Arcs
{ };

[[maybe_unused]] std::string tagName( Arcs )
{
 return( "arcs" );
 }

using LG = ListGraph< long long >;

template< class Policy >
class Network
{
 public:
 using modifications =
   mod::concat_t< mod::list< Budget > ,
		  mod::inner_t< Arcs , GraphModifications< long long > > >;
 using Subject = typename Policy::template bind< modifications >;
 using Graph = ObservedGraph< LG , Relay< Subject , Arcs > >;

 explicit Network( LG & g ) : f_g( g , f_sub ) { }

 Graph & graph( void ) { return( f_g ); }
 Subject & subject( void ) { return( f_sub ); }

 private:
 ADS_NO_UNIQUE_ADDRESS Subject f_sub;
 Graph f_g;
 };

/// a search: a budget of its own and a table of distances, its inner block
/// of tag Dist
struct Dist
{ };

template< class Policy >
class Search
{
 public:
 using modifications =
   mod::concat_t< mod::list< Budget > , mod::inner_t< Dist , ArrayEvents > >;
 using Subject = typename Policy::template bind< modifications >;
 using Table = ObservableArray< int , Relay< Subject , Dist > >;

 Search( std::size_t n , int v ) : f_t( n , v , f_sub ) { }

 Table & table( void ) { return( f_t ); }
 Subject & subject( void ) { return( f_sub ); }

 private:
 ADS_NO_UNIQUE_ADDRESS Subject f_sub;
 Table f_t;
 };

/*--------------------------------------------------------------------------*/
/*-------------------------- THE EMPTY SUBJECTS ----------------------------*/
/*--------------------------------------------------------------------------*/

// a relay to which the outer structure does not listen, by its policy or
// by its observers, is the subject of NoObservers: empty, and the inner
// structure has the layout of the plain one
static_assert( std::is_empty_v< Model< NoObservers >::Array::Subject > );
static_assert(
  std::is_empty_v< Model< Static< BudgetOnly > >::Array::Subject > );
static_assert( sizeof( Model< NoObservers >::Array ) ==
	       sizeof( ObservableArray< int > ) );
static_assert( sizeof( Model< Static< BudgetOnly > >::Array ) ==
	       sizeof( ObservableArray< int > ) );
static_assert(
  std::is_empty_v< Region< NoObservers >::Inside::Array::Subject > );
static_assert( std::is_empty_v< Grid< NoObservers >::Row::Subject > );
static_assert(
  ! Model< NoObservers >::Array::Subject::template listened< Set > );
// a relay to which someone may listen holds the outer subject
static_assert( Model< Dynamic<> >::Array::Subject::template listened< Set > );
static_assert(
  Model< Static< Log > >::Array::Subject::template listened< Push > );
static_assert( ! Model< Dynamic<> >::Array::Subject::collects );

}  // end( namespace )

/*--------------------------------------------------------------------------*/
/*-------------------------------- THE TESTS -------------------------------*/
/*--------------------------------------------------------------------------*/

ADS_TEST( "mod-tree-events" )
{
 using In = mod::Inner< Cells , Set >;
 using Deep = mod::Inner< Zone , mod::Inner< Cells , Pop > >;
 using Row = mod::Inner< Rows , Push >;
 static_assert( ( mod::role_of< In > == mod::Role::Change ) &&
		( mod::effects_of< In > == mod::effects_of< Set > ));
 static_assert( ( mod::role_of< Deep > == mod::Role::Erase ) &&
		mod::must_not_throw< Deep > );
 static_assert( mod::inner_v< In > && ! mod::inner_v< Set > );
 static_assert(
   std::is_same_v< mod::concern_of< Deep > , mod::list< Zone , Cells > > );
 static_assert( std::is_same_v< mod::concern_of< Set > , mod::list<> > );
 static_assert( std::is_same_v< mod::origin_t< Deep > , Pop > );
 static_assert( mod::invertible< Deep > && mod::invertible< In > );
 static_assert(
   std::is_same_v< decltype( inverse( Deep() ) ) ,
		   mod::Inner< Zone , mod::Inner< Cells , Push > > > );
 static_assert( ! mod::indexed_v< Cells > && mod::indexed_v< Rows > );
 static_assert( std::is_same_v< mod::inner_t< Cells ,
					      mod::list< Set , Pop > > ,
				mod::list< In ,
					   mod::Inner< Cells , Pop > > > );
 static_assert(
   std::is_same_v<
     mod::concat_t< mod::list< Set > , mod::list<> ,
		    mod::list< Pop , Push > > ,
     mod::list< Set , Pop , Push > > );
 const In a{ Set{ 3 , 1 , 4 } };
 CHECK( ( a.direction() == mod::effect::up ) &&
	( a == In{ Set{ 3 , 1 , 4 } } ) );
 const Deep d{ mod::Inner< Cells , Pop >{ Pop{ 2 , 2 , 7 } } };
 CHECK( ( mod::origin( d ).value == 7 ) && ( mod::origin( a ).h == 3 ) );
 const auto inv = inverse( d );
 CHECK( ( inv.e.e.h == 2 ) && ( inv.e.e.value == 7 ) );
 const Row r{ Push{ 0 , 0 , 5 } , 9 };
 CHECK( ( r.at == 9 ) && ( inverse( r ).at == 9 ) );
 CHECK( show( d ) == "zone:cells:pop 2 7" );
 }

ADS_TEST( "mod-tree-relay" )
{
 // a dynamic outer subject: the events of the array reach it at once
 {
  Model< Dynamic<> > m( 3 );
  Log o;
  m.subject().attach( o );
  m.cells().set( 1 , 5 );
  m.setBudget( 7 );
  m.cells().push_back( 2 );
  m.cells().pop_back();
  CHECK( o.seen == Lines( { "cells:set 1 0>5" , "budget 0>7" ,
			    "cells:push 3 2" ,
			    "cells:pop 3 2" } ) );
  CHECK( ( m.cells()[ 1 ] == 5 ) && ( m.cells().size() == 3 ) );
  CHECK( ( m.cells().subject().revision< Set >() == 1 ) &&
	 ( m.cells().subject().version() == 3 ) &&
	 ( m.cells().subject().built() == 3 ) );
  CHECK( m.cells().subject().mask() == 63 );  // all the kinds of the array
  CHECK( &m.cells().subject().outer() == &m.subject() );
  }
 // a static outer observer
 {
  Log o;
  Model< Static< Log > > m( 2 , o );
  m.cells().set( 0 , 4 );
  m.cells().clear();
  CHECK( o.seen == Lines( { "cells:set 0 0>4" , "cells:cleared" } ) );
  }
 // an outer observer that wants none of the events of the array: the
 // array is the plain one, and the budget still reaches it
 {
  BudgetOnly o;
  Model< Static< BudgetOnly > > m( 2 , o );
  m.cells().set( 0 , 4 );
  m.setBudget( 3 );
  CHECK( ( o.last == 3 ) && ( m.cells()[ 0 ] == 4 ) );
  }
 // nobody at all
 {
  Model< NoObservers > m( 2 );
  m.cells().set( 1 , 9 );
  CHECK( m.cells()[ 1 ] == 9 );
  }
 // a dynamic subject with nobody attached, then detached: nothing built
 {
  Model< Dynamic<> > m( 2 );
  m.cells().set( 0 , 1 );
  Log o;
  const int id = m.subject().attach( o );
  m.subject().detach( id );
  m.cells().set( 0 , 2 );
  CHECK( o.seen.empty() && ( m.cells().subject().built() == 0 ) );
  }
 }

ADS_TEST( "mod-tree-depth2" )
{
 Region< Dynamic<> > r( 3 , std::tuple<>() , std::tuple<>() );
 GLog o;
 r.subject().attach( o );
 r.model().cells().set( 2 , 6 );
 r.model().setBudget( 4 );
 CHECK( o.seen == Lines( { "zone:cells:set 2 0>6" , "zone:budget 0>4" } ) );
 o.seen.clear();
 {
  auto b = batch( r.model().cells() );  // a batch of the leaf
  r.model().cells().set( 2 , 7 );
  r.model().cells().set( 2 , 8 );
  r.model().setBudget( 5 );
  CHECK( o.seen.empty() && ( r.subject().depth() == 1 ) );
  }
 CHECK( o.seen ==
	Lines( { "{" , "zone:cells:set 2 6>8" , "zone:budget 4>5" , "}" } ) );
 CHECK( r.model().cells().subject().depth() == 0 );
 // the concern of what reaches the root
 struct Concern
 {
  int deep = 0;
  void on( const mod::Inner< Zone , mod::Inner< Cells , Set > > & x ) {
   static_assert(
     std::is_same_v< mod::concern_of< std::decay_t< decltype( x ) > > ,
		     mod::list< Zone , Cells > > );
   deep += int( mod::origin( x ).to );
   }
  } c;
 r.subject().attach( c );
 r.model().cells().set( 0 , 3 );
 CHECK( c.deep == 3 );
 // no observer at the root: both levels compile to the plain array
 Region< NoObservers > q( 2 , std::tuple<>() , std::tuple<>() );
 q.model().cells().set( 1 , 1 );
 CHECK( q.model().cells()[ 1 ] == 1 );
 }

ADS_TEST( "mod-tree-array" )
{
 Grid< Dynamic<> > g( 3 , 4 );
 Log o;
 g.subject().attach( o );
 g.row( 2 ).set( 1 , 5 );
 g.row( 0 ).push_back( 8 );
 CHECK( o.seen == Lines( { "rows2:set 1 0>5" , "rows0:push 4 8" } ) );
 CHECK( ( g.row( 2 ).subject().at() == 2 ) &&
	( g.row( 0 ).subject().at() == 0 ) );
 o.seen.clear();
 // per block: the changes of row 1 compose, those of rows 0 and 2 stay
 // apart, the blocks in the order of their first events
 {
  auto b = batch( g );
  g.row( 1 ).set( 0 , 1 );
  g.row( 0 ).set( 0 , 2 );
  g.row( 1 ).set( 0 , 3 );
  g.row( 2 ).set( 1 , 0 );
  g.row( 0 ).pop_back();
  g.row( 1 ).set( 0 , 0 );  // back to 0: no change at all
  }
 CHECK( o.seen ==
	Lines( { "rows0:set 0 0>2" , "rows0:pop 4 8" , "rows2:set 1 5>0" } ) );
 // the index survives the growth of the vector of rows (a move)
 Grid< Dynamic<> > h( 1 , 1 );
 CHECK( h.row( 0 ).subject().at() == 0 );
 }

ADS_TEST( "mod-tree-coalesce" )
{
 Model< Dynamic<> > m( 3 );
 GLog o;
 m.subject().attach( o );
 {
  auto b = batch( m );
  m.cells().set( 0 , 5 );
  m.setBudget( 1 );
  m.cells().set( 0 , 7 );
  m.cells().set( 1 , 3 );
  m.setBudget( 2 );
  m.cells().push_back( 9 );
  m.cells().pop_back();  // cancels the push
  }
 CHECK( o.seen == Lines( { "{" , "cells:set 0 0>7" , "cells:set 1 0>3" ,
			   "budget 0>2" , "}" } ) );
 o.seen.clear();
 // a Rebuilt of the model drops its own events before it, not those of
 // the array, which an observer of the array alone still receives
 Log plain;
 m.subject().attachVia< mod::Unwrap< Cells > >( plain );
 {
  auto b = batch( m );
  m.cells().set( 2 , 4 );
  m.setBudget( 3 );
  m.rebuild();
  m.cells().set( 2 , 6 );
  }
 CHECK( o.seen == Lines( { "{" , "cells:set 2 0>6" , "rebuilt" , "}" } ) );
 CHECK( plain.seen == Lines( { "set 2 0>6" } ) );
 o.seen.clear();
 // a Rebuilt of the array drops only the events of the array before it
 {
  auto b = batch( m );
  m.setBudget( 4 );
  m.cells().set( 0 , 1 );
  const std::vector< int > v = { 1 , 2 };
  m.cells().assign( v.begin() , v.end() );
  m.cells().push_back( 3 );
  }
 CHECK( o.seen == Lines( { "{" , "budget 3>4" , "cells:rebuilt" ,
			   "cells:push 2 3" , "}" } ) );
 CHECK( plain.seen.back() == "push 2 3" );
 o.seen.clear();
 // the bulk events of a block keep a copy of their handles
 {
  auto b = batch( m );
  std::vector< std::size_t > I = { 0 , 2 };
  m.cells().erase_bulk( I );
  I.assign( { 7 , 7 } );
  }
 CHECK( o.seen == Lines( { "{" , "cells:cut 2" , "}" } ) );
 }

/// an observer of the rows of a grid with their index
struct RowLog
{
 std::vector< std::string > seen;
 void on( const Set & e , std::size_t at ) {
  seen.push_back( str( at ) + ":" + show( e ) );
  }
 };

ADS_TEST( "mod-tree-per-block" )
{
 // observers attached to one block: each gets the events of its block
 // alone, as the events of the array, at once and per block in a batch
 Grid< Dynamic<> > g( 64 , 4 );
 Log r1 , r2;
 const int i1 = g.subject().attachAt< Rows >( 1 , r1 );
 const int i2 = g.subject().attachAt< Rows >( 2 , r2 );
 CHECK( g.subject().attachedAt< Rows >( 1 , i1 ) &&
	! g.subject().attachedAt< Rows >( 3 , i1 ) );
 g.row( 1 ).set( 0 , 5 );
 g.row( 2 ).set( 3 , 7 );
 g.row( 9 ).set( 1 , 1 );  // a block with no observer
 CHECK( ( r1.seen == Lines( { "set 0 0>5" } ) ) &&
	( r2.seen == Lines( { "set 3 0>7" } ) ) );
 {
  auto b = batch( g );
  g.row( 2 ).set( 3 , 8 );
  g.row( 1 ).set( 0 , 6 );
  g.row( 2 ).set( 3 , 9 );
  CHECK( r2.seen.size() == 1 );
  }
 CHECK( ( r1.seen.back() == "set 0 5>6" ) &&
	( r2.seen.back() == "set 3 7>9" ) && ( r2.seen.size() == 2 ) );
 // the index with each event, for an observer of all the rows
 RowLog all;
 g.subject().attachVia< mod::UnwrapAt< Rows > >( all );
 g.row( 7 ).set( 2 , 4 );
 CHECK( ( all.seen == Lines( { "7:set 2 0>4" } ) ) &&
	( r1.seen.size() == 2 ) );
 // detached: nothing more, and the rows nobody observes are not told
 g.subject().detachAt< Rows >( 1 , i1 );
 g.row( 1 ).set( 0 , 0 );
 CHECK( r1.seen.size() == 2 );
 g.subject().detachAt< Rows >( 2 , i2 );
 CHECK( ! g.subject().attachedAt< Rows >( 2 , i2 ) );
 // an observer of one block makes its kinds live for every block of the
 // tag, whose events the root collects in a batch and drops at its close
 Grid< Dynamic<> > h( 4 , 4 );
 Log only;
 h.subject().attachAt< Rows >( 0 , only );
 CHECK( h.row( 3 ).subject().live< Set >() );
 {
  auto b = batch( h );
  h.row( 0 ).clear();
  h.row( 1 ).push_back( 2 );
  CHECK( h.subject().buffered() == 2 );
  }
 CHECK( only.seen == Lines( { "cleared" } ) );
 // a batch collects no event that nobody wants
 Model< Dynamic<> > m( 2 );
 BudgetOnly bo;
 m.subject().attach( bo );
 {
  auto b = batch( m );
  m.cells().set( 0 , 1 );
  m.subject().emit( Emptied{ 1 } );  // told with no test, not collected
  CHECK( m.subject().buffered() == 0 );
  m.setBudget( 4 );
  CHECK( m.subject().buffered() == 1 );
  }
 CHECK( bo.last == 4 );
 }

ADS_TEST( "mod-tree-live" )
{
 // the liveness of a block at the depth two is one load of the word of
 // the root, which follows the attachments
 Region< Dynamic<> > r( 2 , std::tuple<>() , std::tuple<>() );
 auto & leaf = r.model().cells().subject();
 CHECK( ! leaf.live< Set >() &&
	( leaf.rootWord() == r.subject().rootWord() ) );
 Log o;
 const int id = r.subject().attach( o );
 CHECK( leaf.live< Set >() && leaf.live< Pop >() );
 r.subject().detach( id );
 CHECK( ! leaf.live< Set >() );
 // a static observer at the root with no mask: always, at compile time
 static_assert(
   Region< Static< Log > >::Inside::Array::Subject::fixed< Set > == 2 );
 // with translators the inner blocks come first at the close of a batch,
 // without them the blocks follow their first events
 Model< Dynamic<> > plain( 2 );
 GLog p;
 plain.subject().attach( p );
 {
  auto b = batch( plain );
  plain.setBudget( 1 );
  plain.cells().set( 0 , 2 );
  }
 CHECK( p.seen == Lines( { "{" , "budget 0>1" , "cells:set 0 0>2" , "}" } ) );
 using TS = Dynamic<>::bind< Model< NoObservers >::modifications >;
 using TM = Model< Dynamic<> , Static< Translator< TS > > >;
 Translator< TS > tr;
 TM t( std::tuple< Translator< TS > & >( tr ) , 2 );
 tr.out = &t.subject();
 GLog q;
 t.subject().attach( q );
 {
  auto b = batch( t );
  t.setBudget( 1 );
  t.cells().set( 0 , 2 );
  t.cells().set( 0 , 0 );  // emptied, derived from the array
  t.cells().set( 1 , 3 );
  }
 CHECK( q.seen ==
	Lines( { "{" , "cells:set 1 0>3" , "budget 0>1" , "emptied 0" ,
		 "}" } ) );
 }

ADS_TEST( "mod-tree-batches" )
{
 Model< Dynamic<> > m( 3 );
 GLog o;
 m.subject().attach( o );
 // a batch of the array is one of the model
 {
  auto b = batch( m.cells() );
  m.cells().set( 0 , 1 );
  m.cells().set( 0 , 2 );
  CHECK( m.subject().depth() == 1 );
  }
 CHECK( o.seen == Lines( { "{" , "cells:set 0 0>2" , "}" } ) );
 o.seen.clear();
 // a batch of the array inside one of the model only counts
 {
  auto outer = batch( m );
  m.setBudget( 5 );
  {
   auto inner = batch( m.cells() );
   m.cells().set( 1 , 4 );
   }
  CHECK( o.seen.empty() );
  m.cells().set( 1 , 6 );
  }
 CHECK( o.seen == Lines( { "{" , "budget 0>5" , "cells:set 1 0>6" , "}" } ) );
 o.seen.clear();
 // and one of the model inside one of the array
 {
  auto inner = batch( m.cells() );
  {
   auto outer = batch( m );
   m.setBudget( 6 );
   }
  CHECK( o.seen.empty() );
  m.cells().set( 2 , 9 );
  }
 CHECK( o.seen == Lines( { "{" , "budget 5>6" , "cells:set 2 0>9" , "}" } ) );
 o.seen.clear();
 // a channel over the model and its array: one group
 {
  auto ch = channel( m , m.cells() );
  m.cells().set( 2 , 1 );
  m.setBudget( 7 );
  }
 CHECK( o.seen == Lines( { "{" , "cells:set 2 9>1" , "budget 6>7" , "}" } ) );
 CHECK( o.begins == 4 );
 o.seen.clear();
 // a batch of the array left by an exception inside one of the model:
 // the array cannot go back, its Rebuilt replaces its events, and those of
 // the model stay
 {
  auto outer = batch( m );
  m.setBudget( 8 );
  try {
   auto inner = batch( m.cells() );
   m.cells().set( 0 , 3 );
   throw( std::runtime_error( "out" ) );
   }
  catch( const std::runtime_error & ) {
   }
  CHECK( m.subject().depth() == 1 );
  }
 CHECK( o.seen == Lines( { "{" , "budget 7>8" , "cells:rebuilt" , "}" } ) );
 CHECK( m.subject().depth() == 0 );
 }

ADS_TEST( "mod-tree-levels" )
{
 // an observer of the array, one of the model inside the region, one of
 // the region: the first two at once, the third at the close of a batch
 using R = Region< Dynamic<> , Static< Log > , Static< Log > >;
 Log mid , leaf;
 R r( 2 , std::tuple< Log & >( mid ) , std::tuple< Log & >( leaf ) );
 GLog root;
 r.subject().attach( root );
 {
  auto b = batch( r );
  r.model().cells().set( 0 , 1 );
  r.model().cells().set( 0 , 2 );
  CHECK( ( leaf.seen == Lines( { "set 0 0>1" , "set 0 1>2" } ) ) &&
	 ( mid.seen == Lines( { "cells:set 0 0>1" , "cells:set 0 1>2" } ) ) &&
	 root.seen.empty() );
  }
 CHECK( root.seen == Lines( { "{" , "zone:cells:set 0 0>2" , "}" } ) );
 // the observers of the leaf alone: the relay holds them, and nothing
 // goes up to a root with no observers
 using Q = Region< NoObservers , NoObservers , Static< Log > >;
 Log only;
 Q q( 1 , std::tuple<>() , std::tuple< Log & >( only ) );
 q.model().cells().set( 0 , 5 );
 CHECK( only.seen == Lines( { "set 0 0>5" } ) );
 // the mutes of a block: nothing while it lasts, its Rebuilt at the end
 Model< Dynamic<> > m( 2 );
 GLog o;
 m.subject().attach( o );
 {
  auto q2 = quiet( m.cells() );
  m.cells().set( 0 , 4 );
  m.setBudget( 1 );
  CHECK( m.cells().subject().muted() && ! m.subject().muted() );
  }
 CHECK( o.seen == Lines( { "budget 0>1" , "cells:rebuilt" } ) );
 o.seen.clear();
 // inside a batch, the Rebuilt of the mute drops the events of the block
 {
  auto b = batch( m );
  m.cells().set( 1 , 2 );
  {
   auto q3 = quiet( m.cells() );
   m.cells().set( 1 , 3 );
   }
  m.cells().set( 0 , 6 );
  }
 CHECK( o.seen == Lines( { "{" , "cells:rebuilt" , "cells:set 0 4>6" ,
			   "}" } ) );
 }

ADS_TEST( "mod-tree-throw" )
{
 // outside a batch: the counter undone, the observer of the block told
 // the inverse, the exception goes on
 {
  Log leaf;
  Thrower t;
  Holder< Static< Thrower > , Static< Log > > h( std::tuple< Log & >( leaf ) ,
						t );
  bool thrown = false;
  try {
   h.counter().set( 3 );
   }
  catch( const std::runtime_error & ) {
   thrown = true;
   }
  CHECK( thrown && ( h.counter().value() == 0 ) && ( t.told == 1 ) );
  CHECK( leaf.seen == Lines( { "tick 0>3" , "tick 3>0" } ) );
  }
 // at the close of a batch of the root: the change stays (a batch sends
 // after the changes), the exception goes on from close(), and the root
 // is closed
 {
  Thrower t;
  Holder< Static< Thrower > > h( std::tuple<>() , t );
  bool thrown = false;
  try {
   auto b = batch( h.counter() );
   h.counter().set( 4 );
   h.counter().set( 5 );
   b.close();
   }
  catch( const std::runtime_error & ) {
   thrown = true;
   }
  CHECK( thrown && ( h.counter().value() == 5 ) && ( t.told == 1 ) );
  CHECK( ( h.subject().depth() == 0 ) && ( h.subject().buffered() == 0 ) );
  thrown = false;
  try {
   h.counter().set( 6 );
   }
  catch( const std::runtime_error & ) {
   thrown = true;
   }
  CHECK( thrown && ( h.counter().value() == 5 ) && ( t.told == 2 ) );
  }
 }

ADS_TEST( "mod-tree-translate" )
{
 // the model translates a value set to 0 into Emptied, from an observer
 // of its array, while the array relays its events as they are
 using TS = Dynamic<>::bind< Model< NoObservers >::modifications >;
 using TM = Model< Dynamic<> , Static< Translator< TS > > >;
 static_assert( std::is_same_v< TM::Subject , TS > );
 Translator< TS > tr;
 TM m( std::tuple< Translator< TS > & >( tr ) , 3 );
 tr.out = &m.subject();
 GLog o;
 Log plain;  // the events of the array alone, as the array tells them
 m.subject().attach( o );
 m.subject().attachVia< mod::Unwrap< Cells > >( plain );
 m.cells().set( 1 , 5 );
 m.cells().set( 1 , 0 );
 CHECK( o.seen ==
	Lines( { "cells:set 1 0>5" , "emptied 1" , "cells:set 1 5>0" } ) );
 CHECK( plain.seen == Lines( { "set 1 0>5" , "set 1 5>0" } ) );
 CHECK( tr.told == 2 );
 o.seen.clear();
 // in a batch the translator is told at once, and its events are
 // coalesced with those of the model, the blocks by their first events
 {
  auto b = batch( m );
  m.cells().set( 0 , 7 );
  m.cells().set( 2 , 4 );
  m.cells().set( 2 , 0 );
  m.setBudget( 2 );
  CHECK( ( tr.told == 5 ) && o.seen.empty() );
  }
 CHECK( o.seen ==
	Lines( { "{" , "cells:set 0 0>7" , "emptied 2" , "budget 0>2" ,
		 "}" } ) );
 }

ADS_TEST( "mod-tree-reopt" )
{
 // the shortest paths on a graph that is an inner block of a network,
 // against the same observer on a copy of the graph alone: the same
 // distances and the same causes, step by step
 auto build = []( LG & g ) {
  for( int u = 0 ; u + 1 < 5 ; ++u )
   g.insertEdge( u , u + 1 , 1 );
  g.insertEdge( 0 , 4 , 9 );
  };
 LG g1( 5 ) , g2( 5 );
 build( g1 );
 build( g2 );
 Network< Dynamic<> > net( g1 );
 ShortestPathsObserver< LG > sp( g1 , 0 ) , ref( g2 , 0 );
 sp.setRecomputeRatio( 10 );
 ref.setRecomputeRatio( 10 );
 net.subject().attachVia< NotifyFrom< Arcs , long long > >( sp );
 Observable< LG , ShortestPathsObserver< LG > > og( g2 , ref );
 auto same = [ & ]( void ) {
  for( int v = 0 ; v < 5 ; ++v )
   if( sp.distance( v ) != ref.distance( v ) )
    return( false );
  return( sp.cause() == ref.cause() );
  };
 CHECK( same() && ( sp.distance( 4 ) == 4 ) );
 net.graph().setWeight( 0 , 4 , 8 );  // off the tree, harmless
 og.setWeight( 0 , 4 , 8 );
 CHECK( same() && ( sp.cause() == Reopt::CERTIFIED ) );
 net.graph().setWeight( 3 , 4 , 0 );  // a decrease
 og.setWeight( 3 , 4 , 0 );
 CHECK( same() && ( sp.cause() == Reopt::WARM ) );
 {
  auto b = batch( net );
  net.graph().setWeight( 0 , 1 , 3 );
  net.graph().insertEdge( 1 , 3 , 1 );
  net.graph().deleteEdge( 0 , 4 );
  net.graph().setWeight( 0 , 1 , 2 );
  }
 {
  auto b = og.batch();
  og.setWeight( 0 , 1 , 3 );
  og.insertEdge( 1 , 3 , 1 );
  og.deleteEdge( 0 , 4 );
  og.setWeight( 0 , 1 , 2 );
  }
 CHECK( same() && ( sp.distance( 4 ) == 3 ) );
 CHECK( ( sp.count( Reopt::SCRATCH ) == ref.count( Reopt::SCRATCH ) ) &&
	( sp.count( Reopt::WARM ) == ref.count( Reopt::WARM ) ) &&
	( sp.count( Reopt::CERTIFIED ) == ref.count( Reopt::CERTIFIED ) ) );
 // the graph of a network that nobody observes is the plain wrapper
 static_assert( std::is_empty_v< Network< NoObservers >::Graph::Subject > );
 static_assert( undoable< ObservedGraph< LG , Dynamic<> > > &&
		! undoable< Network< Dynamic<> >::Graph > );
 }

ADS_TEST( "mod-tree-frontier" )
{
 // the frontier of a search, a TableHeap of its table of distances,
 // which is an inner block: the queue follows the table through the
 // relay, one change at a time and in batches
 using S = Search< Dynamic<> >;
 S s( 6 , 100 );
 TableHeap< S::Table > q( s.table() , 6 );
 s.subject().attachVia< mod::Unwrap< Dist > >( q );
 s.table().set( 3 , 5 );
 s.table().set( 1 , 7 );
 CHECK( ( q.size() == 2 ) && ( q.min() == 3 ) && ( q.key( 1 ) == 7 ) );
 {
  auto b = batch( s );
  s.table().set( 1 , 2 );
  s.table().set( 4 , 9 );
  s.table().set( 1 , 1 );
  CHECK( q.key( 1 ) == 7 );  // nothing before the close
  }
 CHECK( ( q.size() == 3 ) && ( q.min() == 1 ) && ( q.key( 1 ) == 1 ) );
 s.table().push_back( 0 );
 CHECK( ( q.min() == 6 ) && ( q.size() == 4 ) );
 s.table().pop_back();
 CHECK( ( q.min() == 1 ) && ( q.size() == 3 ) );
 const std::vector< int > v = { 4 , 3 , 2 };
 s.table().assign( v.begin() , v.end() );  // Rebuilt: the keys read again
 CHECK( ( q.size() == 1 ) && ( q.min() == 1 ) && ( q.key( 1 ) == 3 ) );
 static_assert( std::is_empty_v< Search< NoObservers >::Table::Subject > );
 }

/*--------------------------------------------------------------------------*/
/*--------------------------- AN EVENT AT EACH STEP ------------------------*/
/*--------------------------------------------------------------------------*/

namespace
{

/// a node expanded by a search, an event at each step
struct Expanded
{
 int u;        ///< the node
 long long g;  ///< its cost
 };

/// a node generated by a search
struct Generated
{
 int u;  ///< the node
 };

using SearchEvents = mod::list< Expanded , Generated >;

/// a toy search of n steps that tells each expansion and each generation
template< class Policy >
struct Toy
{
 long long cost = 0;
 ADS_NO_UNIQUE_ADDRESS mod::SubjectMember< Policy , SearchEvents > sub;

 Toy( void ) = default;
 template< class O >
 explicit Toy( O & o ) : sub( o ) { }

 void run( int n ) {
  for( int u = 0 ; u < n ; ++u ) {
   cost += u;
   sub.now( Expanded{ u , cost } );
   sub.now( Generated{ u + 1 } );
   }
  }
 };

/// a monitor of the expansions alone
struct Monitor
{
 std::vector< int > order;
 long long last = 0;
 void on( const Expanded & e ) {
  order.push_back( e.u );
  last = e.g;
  }
 };

static_assert(
  std::is_empty_v< mod::SubjectMember< NoObservers , SearchEvents > > &&
  std::is_empty_v< mod::SubjectMember< Static<> , SearchEvents > > );
static_assert(
  std::is_empty_v< Static<>::bind< SearchEvents > > &&
  ! Static<>::bind< SearchEvents >::template listened< Expanded > );
static_assert(
  Static< Monitor >::bind< SearchEvents >::template listened< Expanded > &&
  ! Static< Monitor >::bind< SearchEvents >::template listened< Generated > );

/*--------------------------------------------------------------------------*/
/*------------------------- A HIERARCHY OF CLASSES -------------------------*/
/*--------------------------------------------------------------------------*/

/// the base of the changes of a client, with a type id of its own
struct Change
{
 int kind = 0;
 virtual ~Change( void ) = default;
 };

/// a value of the client changed
struct ValueChange : Change
{
 int i = 0;
 long long from = 0 , to = 0;
 ValueChange( int i0 , long long f , long long t )
     : i( i0 ) , from( f ) , to( t ) {
  kind = 1;
  }
 };

/// a part of the client emptied
struct PartCleared : Change
{
 PartCleared( void ) { kind = 2; }
 };

/// a change that no rule knows
struct Unknown : Change
{ };

struct Part
{ };  ///< the tag of the part of the client

/// a value of the client changed, as an event
using ClientValue = mod::Assigned< int , long long >;

using ClientEvents =
  mod::list< ClientValue , mod::Inner< Part , mod::Cleared > , mod::Rebuilt >;

/// a log of the events of the client
struct ClientLog
{
 std::vector< std::string > seen;
 void on( const ClientValue & e ) {
  seen.push_back( "value " + str( e.h ) + " " + str( e.from ) + ">" +
		  str( e.to ) );
  }
 void on( const mod::Inner< Part , mod::Cleared > & ) noexcept {
  seen.push_back( "part:cleared" );
  }
 void on( const mod::Rebuilt & ) noexcept { seen.push_back( "rebuilt" ); }
 };

}  // end( namespace )

ADS_TEST( "mod-tree-steps" )
{
 // nobody may listen: no member, no event built
 Toy< NoObservers > a;
 Toy< Static<> > b;
 a.run( 100 );
 b.run( 100 );
 CHECK( ( a.cost == b.cost ) && ( a.cost == 4950 ) );
 // one static monitor: one call per expansion, in order, none for the
 // generations, which it does not want
 Monitor m;
 Toy< Static< Monitor > > c( m );
 c.run( 5 );
 CHECK( ( m.order == std::vector< int >( { 0 , 1 , 2 , 3 , 4 } ) ) &&
	( m.last == 10 ) );
 // the events of a step go at once, also inside a batch, which is for the
 // changes of a model
 m.order.clear();
 {
  auto t = batch( c.sub );
  c.run( 3 );
  CHECK( m.order == std::vector< int >( { 0 , 1 , 2 } ) );
  }
 CHECK( m.order.size() == 3 );
 // a copy of the search has no observer
 Toy< Static<> > d = b;
 d.run( 1 );
 CHECK( d.cost == b.cost );
 }

ADS_TEST( "mod-tree-dynamic" )
{
 // the changes of a client, objects of a hierarchy, into the events of a
 // subject: by dynamic_cast, by the type id of the client, and Rebuilt for
 // the classes that no rule knows
 using Sub = Dynamic<>::bind< ClientEvents >;
 Sub s;
 ClientLog o;
 s.attach( o );
 auto t = translator< Change >(
   s , mod::rule< ValueChange >( []( const ValueChange & c ) {
    return( ClientValue{ c.i , c.from , c.to } );
    } ) ,
   mod::rule< PartCleared >(
     []( const Change & c ) { return( c.kind == 2 ); } ,
     []( const PartCleared & ) {
      return( mod::Inner< Part , mod::Cleared >{} );
      } ) );
 t.translate( ValueChange( 3 , 1 , 2 ) );
 t.translate( PartCleared() );
 t.translate( Unknown() );
 CHECK( o.seen == Lines( { "value 3 1>2" , "part:cleared" , "rebuilt" } ) );
 CHECK( t.unclassified() == 1 );
 o.seen.clear();
 // a group of the client is one batch: the changes of one value compose,
 // and a change that no rule knows drops what came before it
 std::vector< std::shared_ptr< Change > > G;
 G.push_back( std::make_shared< ValueChange >( 1 , 0 , 5 ) );
 G.push_back( std::make_shared< ValueChange >( 1 , 5 , 7 ) );
 G.push_back( std::make_shared< ValueChange >( 2 , 0 , 1 ) );
 t.translate( G.begin() , G.end() );
 CHECK( o.seen == Lines( { "value 1 0>7" , "value 2 0>1" } ) );
 o.seen.clear();
 G.push_back( std::make_shared< Unknown >() );
 G.push_back( std::make_shared< ValueChange >( 2 , 1 , 4 ) );
 t.translate( G.begin() , G.end() );
 CHECK( o.seen == Lines( { "rebuilt" , "value 2 1>4" } ) );
 CHECK( t.unclassified() == 2 );
 o.seen.clear();
 // groups nested by ADS::batch() on the translator
 {
  auto b = batch( t );
  t.translate( ValueChange( 4 , 0 , 1 ) );
  t.translate( G.begin() , G.begin() + 1 );
  CHECK( o.seen.empty() );
  }
 CHECK( o.seen == Lines( { "value 4 0>1" , "value 1 0>5" } ) );
 // into a subject with no observers: no event built
 NoObservers::bind< ClientEvents > none;
 auto u = translator< Change >(
   none , mod::rule< ValueChange >( []( const ValueChange & c ) {
    return( ClientValue{ c.i , c.from , c.to } );
    } ) );
 u.translate( ValueChange( 0 , 0 , 1 ) );
 u.translate( Unknown() );
 CHECK( u.unclassified() == 1 );
 // into an inner block: the events reach the outer structure wrapped
 Model< Dynamic<> > m( 2 );
 GLog g;
 m.subject().attach( g );
 auto w = translator< Change >(
   m.cells().subject() ,
   mod::rule< ValueChange >( []( const ValueChange & c ) {
    return( Set{ std::size_t( c.i ) , int( c.from ) , int( c.to ) } );
    } ) );
 w.translate( ValueChange( 1 , 0 , 3 ) );
 w.translate( Unknown() );
 CHECK( g.seen == Lines( { "cells:set 1 0>3" , "cells:rebuilt" } ) );
 }

/*--------------------------------------------------------------------------*/
/*---------------------- PROVENANCE, PENDING, EFFECTS ----------------------*/
/*--------------------------------------------------------------------------*/

namespace
{

/// translates a value set to 0 into a traced emptying, with its source
template< class S >
struct Tracer
{
 S * out = nullptr;
 void on( const Set & e ) {
  if( ( e.to == 0 ) && ( e.from != 0 ) )
   if( out->template live< Traced >() )
    out->emit( mod::derive< Cells >( e , Emptied{ e.h } ) );
  }
 };

/// an observer of the array and of the traced emptyings, which drops a
/// traced emptying whose source it has seen
struct Dedup
{
 std::vector< std::string > seen;
 std::vector< Set > sources;
 void on( const mod::Inner< Cells , Set > & x ) {
  sources.push_back( x.e );
  seen.push_back( show( x ) );
  }
 void on( const Traced & d ) {
  static_assert(
    std::is_same_v< mod::provenance_t< Traced > , mod::list< Cells > > );
  for( const auto & e : sources )
   if( e == d.from.e )
    return;  // a duplicate of a change already applied
  seen.push_back( show( d ) );
  }
 };

using RIns = mod::Inserted< int , int , int >;
using RErase = mod::Erased< int , int , int >;
using RSet = mod::Assigned< int , int >;
using RoleEvents = mod::list< RIns , RErase , RSet >;

[[maybe_unused]] std::string show( const RIns & e )
{
 return( "ins " + str( e.h ) );
 }
[[maybe_unused]] std::string show( const RErase & e )
{
 return( "era " + str( e.h ) );
 }
[[maybe_unused]] std::string show( const RSet & e )
{
 return( "set " + str( e.h ) + " " + str( e.from ) + ">" + str( e.to ) );
 }

/// a log that takes the erasures of a batch first
struct ErasuresFirst
{
 static constexpr bool erasures_first = true;
 std::vector< std::string > seen;
 template< class E >
  requires requires( const E & x ) { show( x ); }
 void on( const E & e ) noexcept {
  seen.push_back( show( e ) );
  }
 };

/// a log of the events in the order of the batch
struct InOrder
{
 std::vector< std::string > seen;
 template< class E >
  requires requires( const E & x ) { show( x ); }
 void on( const E & e ) noexcept {
  seen.push_back( show( e ) );
  }
 };

/// records the summary of the effects of each batch
struct Effects
{
 std::vector< mod::Group > groups;
 void on( const RSet & ) { }
 void on( const RIns & ) { }
 void on( const RErase & ) noexcept { }
 void group_begin( const mod::Group & g ) { groups.push_back( g ); }
 void group_end( void ) { }
 };

/// an observer with a policy on the effects: it repairs the decreases and
/// the erasures, and computes from scratch after anything else
struct Repairer
{
 EffectsPolicy<> p;
 int rebuilt = 0 , events = 0;
 Repairer( void ) { p.repairs = mod::effect::down | mod::effect::shrinks; }
 void on( const RSet & ) { ++events; }
 void on( const RErase & ) noexcept { ++events; }
 void on( const mod::Rebuilt & ) noexcept { ++rebuilt; }
 EffectsPolicy<> & policy( void ) { return( p ); }
 ReoptStats reoptStats( std::size_t k ) const {
  ReoptStats s;
  s.events = k;
  s.size = 1000;
  return( s );
  }
 };

using RoleListR = mod::list< RIns , RErase , RSet , mod::Rebuilt >;

/// the key of an event of one item, its handle; none for the others
struct HandleKey
{
 std::optional< int >
 operator()( const mod::variant_t< RoleEvents > & x ) const {
  return( std::visit(
    []( const auto & e ) { return( std::optional< int >( e.h ) ); } , x ) );
  }
 };

/// two changes of one handle composed, nothing if they cancel
struct ComposeSet
{
 std::optional< mod::variant_t< RoleEvents > >
 operator()( const mod::variant_t< RoleEvents > & y ,
	     const mod::variant_t< RoleEvents > & x ) const {
  const auto * a = std::get_if< RSet >( &y );
  const auto * b = std::get_if< RSet >( &x );
  if( ( a == nullptr ) || ( b == nullptr ) )
   return( x );
  if( a->from == b->to )
   return( std::nullopt );
  return( RSet{ a->h , a->from , b->to } );
  }
 };

}  // end( namespace )

namespace
{

// the events of a domain of the incremental searches: the cost of an edge
// raised or lowered, a state blocked or freed, a goal added or removed,
// the target moved; a goal and the target read the costs when they are
// applied, so that they do not commute with the edges
struct DRaise
{
 int e , from , to;
 };
struct DLower
{
 int e , from , to;
 };
struct DBlock
{
 int s;
 };
struct DFree
{
 int s;
 };
struct DAdd
{
 int g;
 };
struct DRemove
{
 int g;
 };
struct DMove
{
 int t;
 };
using DomEvents = mod::list< DRaise , DLower , DBlock , DFree , DAdd ,
			     DRemove ,
			     DMove , mod::Rebuilt >;
using DomEv = mod::variant_t< DomEvents >;

template< class E >
inline constexpr bool d_edge =
  std::is_same_v< E , DRaise > || std::is_same_v< E , DLower >;
template< class E >
inline constexpr bool d_state =
  std::is_same_v< E , DBlock > || std::is_same_v< E , DFree >;
template< class E >
inline constexpr bool d_goal =
  std::is_same_v< E , DAdd > || std::is_same_v< E , DRemove >;

}  // end( namespace )

/// the table of the domain: the edges commute with the edges and the
/// states, the states with all but Rebuilt, the goals with the goals
template<>
struct ADS::mod::commute_traits< DomEvents >
{
 template< class X , class Y >
 static constexpr bool commutes =
   ( d_edge< X > && ( d_edge< Y > || d_state< Y > )) ||
   ( d_state< X > && ! std::is_same_v< Y , mod::Rebuilt > ) ||
   ( d_goal< X > && d_goal< Y > );
 };

namespace
{

/// the key of an event of the domain: the edge, the state, the goal, one
/// key for the target, none for Rebuilt
struct DomKey
{
 std::optional< std::uint64_t > operator()( const DomEv & x ) const {
  return( std::visit(
    []( const auto & e ) -> std::optional< std::uint64_t > {
     using E = std::decay_t< decltype( e ) >;
     if constexpr( d_edge< E > )
      return( std::uint64_t( e.e ) << 2 );
     else if constexpr( d_state< E > )
      return( ( std::uint64_t( e.s ) << 2 ) | 1 );
     else if constexpr( d_goal< E > )
      return( ( std::uint64_t( e.g ) << 2 ) | 2 );
     else if constexpr( std::is_same_v< E , DMove > )
      return( 3 );
     else
      return( std::nullopt );
     } ,
    x ) );
  }
 };

/// the edge e from a to b, typed by its direction, none if a = b
std::optional< DomEv > domEdge( int e , int a , int b )
{
 if( b > a )
  return( DomEv( DRaise{ e , a , b } ) );
 if( b < a )
  return( DomEv( DLower{ e , a , b } ) );
 return( std::nullopt );
 }

/// the net event of y followed by x of the same key
struct DomCompose
{
 std::optional< DomEv > operator()( const DomEv & y , const DomEv & x ) const {
  const auto ends = []( const DomEv & z ) {
   return( std::visit(
     []( const auto & e ) -> std::pair< int , int > {
      if constexpr( requires { e.from; } )
       return( std::pair< int , int >( e.from , e.to ) );
      else
       return( std::pair< int , int >( 0 , 0 ) );
      } ,
     z ) );
   };
  if( std::holds_alternative< DRaise >( y ) ||
      std::holds_alternative< DLower >( y ) ) {
   const int e = std::visit(
     []( const auto & z ) -> int {
      if constexpr( requires { z.e; } )
       return( z.e );
      else
       return( 0 );
      } ,
     y );
   return( domEdge( e , ends( y ).first , ends( x ).second ) );
   }
  if( std::holds_alternative< DBlock >( y ) ||
      std::holds_alternative< DFree >( y ) )
   return( std::nullopt );  // blocked and freed, or freed and blocked
  return( x );              // the last move, the last change of a goal
  }
 };

/// the model of the domain: the costs of 4 edges, 3 states, the goals
/// with the total cost when each was added, the target with the total
/// cost when it moved
struct DomModel
{
 int cost[ 4 ] = { 0 , 0 , 0 , 0 };
 bool blocked[ 3 ] = { false , false , false };
 int goal[ 3 ] = { -1 , -1 , -1 };
 int target = 0 , tstamp = 0;
 [[nodiscard]] int total( void ) const {
  return( cost[ 0 ] + cost[ 1 ] + cost[ 2 ] + cost[ 3 ] );
  }
 void apply( const DomEv & x ) {
  std::visit(
    [ & ]( const auto & e ) {
     using E = std::decay_t< decltype( e ) >;
     if constexpr( d_edge< E > ) {
      CHECK( cost[ e.e ] == e.from );
      cost[ e.e ] = e.to;
      }
     else if constexpr( std::is_same_v< E , DBlock > )
      blocked[ e.s ] = true;
     else if constexpr( std::is_same_v< E , DFree > )
      blocked[ e.s ] = false;
     else if constexpr( std::is_same_v< E , DAdd > )
      goal[ e.g ] = total();
     else if constexpr( std::is_same_v< E , DRemove > )
      goal[ e.g ] = -1;
     else if constexpr( std::is_same_v< E , DMove > ) {
      target = e.t;
      tstamp = total();
      }
     } ,
    x );
  }
 bool operator==( const DomModel & o ) const {
  return( std::equal( cost , cost + 4 , o.cost ) &&
	   std::equal( blocked , blocked + 3 , o.blocked ) &&
	   std::equal( goal , goal + 3 , o.goal ) && ( target == o.target ) &&
	   ( tstamp == o.tstamp ) );
  }
 };

// the events of a branch-and-bound on its kept leaves: the region
// restricted (R) or enlarged (E), the objective changed (O, all the nodes,
// one key), the bounds invalidated (I), the incumbent invalidated (II) or
// revalued (IR), the nodes updated (N)
struct BR
{ };
struct BE
{ };
struct BO
{
 int delta;
 };
struct BI
{ };
struct BII
{ };
struct BIR
{ };
struct BN
{ };
using BBEvents = mod::list< BR , BE , BO , BI , BII , BIR , BN ,
			    mod::Rebuilt >;
using BBEv = mod::variant_t< BBEvents >;

/// the place of the kind E in the table below
template< class E >
inline constexpr int bbAt = int( mod::index_v< E , BBEvents > );

}  // end( namespace )

/// the table of the branch-and-bound, its upper half by rows (R, E, O, I,
/// II, IR, N), Rebuilt commuting with nothing
template<>
struct ADS::mod::commute_traits< BBEvents >
{
 static constexpr const char * T[ 7 ] = { "1111100" , "-001110" , "--11100" ,
					  "---1110" , "----101" , "-----01" ,
					  "------0" };
 template< class X , class Y >
 static constexpr bool commutes = [] {
  constexpr int i = bbAt< X > , j = bbAt< Y >;
  if constexpr( ( i > 6 ) || ( j > 6 ) || ( i > j ) )
   return( false );
  else
   return( T[ i ][ j ] == '1' );
  }();
 };

namespace
{

/// the key of an event of the branch-and-bound: one for the objective,
/// none for the others
struct BBKey
{
 std::optional< int > operator()( const BBEv & x ) const {
  if( std::holds_alternative< BO >( x ) )
   return( 0 );
  return( std::nullopt );
  }
 };

/// two changes of the objective: their sum
struct BBCompose
{
 std::optional< BBEv > operator()( const BBEv & y , const BBEv & x ) const {
  return(
    BBEv( BO{ std::get< BO >( y ).delta + std::get< BO >( x ).delta } ) );
  }
 };

using RoleListD = mod::list< RErase , RIns , RSet >;

}  // end( namespace )

/// a list of items whose insertions and erasures do not commute (e.g., the
/// erasure reads a total that the insertion changes)
template<>
struct ADS::mod::commute_traits< RoleListD >
{
 template< class X , class Y >
 static constexpr bool commutes =
   ! ( ( std::is_same_v< X , RIns > && std::is_same_v< Y , RErase > ) ||
       ( std::is_same_v< X , RErase > && std::is_same_v< Y , RIns > ));
 };

ADS_TEST( "mod-tree-commute" )
{
 // the trait read in either order, and the default by the roles
 static_assert( mod::commutes_v< DomEvents , DRaise , DBlock > &&
		mod::commutes_v< DomEvents , DBlock , DRaise > &&
		! mod::commutes_v< DomEvents , DRaise , DAdd > &&
		! mod::commutes_v< DomEvents , DAdd , DMove > &&
		! mod::commutes_v< DomEvents , mod::Rebuilt , DBlock > );
 static_assert( mod::commutes_v< BBEvents , BO , BR > &&
		mod::commutes_v< BBEvents , BR , BO > &&
		! mod::commutes_v< BBEvents , BO , BE > &&
		! mod::commutes_v< BBEvents , BIR , BO > &&
		! mod::commutes_v< BBEvents , BN , BO > );
 static_assert( mod::commutes_v< RoleEvents , RIns , RErase > &&
		! mod::commutes_v< RoleListR , RIns , mod::Rebuilt > );
 static_assert( ! mod::commutes_v< RoleListD , RErase , RIns > &&
		mod::commutes_v< RoleListD , RSet , RErase > );

 // an edge, a goal, the same edge: the goal reads the cost between the
 // two changes, which stay apart; a state in between does not separate
 // them
 using P = mod::Pending< DomEvents , DomKey , DomCompose >;
 P q;
 q.push( DomEv( DRaise{ 0 , 0 , 3 } ) );
 q.push( DomEv( DAdd{ 1 } ) );
 q.push( DomEv( DLower{ 0 , 3 , 1 } ) );
 auto s = q.take();
 CHECK( ( s.size() == 3 ) && std::holds_alternative< DRaise >( s[ 0 ] ) &&
	std::holds_alternative< DAdd >( s[ 1 ] ) &&
	std::holds_alternative< DLower >( s[ 2 ] ) );
 q.push( DomEv( DRaise{ 0 , 0 , 3 } ) );
 q.push( DomEv( DBlock{ 1 } ) );
 q.push( DomEv( DRaise{ 0 , 3 , 4 } ) );
 s = q.take();
 CHECK( ( s.size() == 2 ) && ( std::get< DRaise >( s[ 0 ] ).to == 4 ) );
 // a key cancelled before a barrier starts again after it
 q.push( DomEv( DRaise{ 2 , 0 , 3 } ) );
 q.push( DomEv( DLower{ 2 , 3 , 0 } ) );
 q.push( DomEv( DMove{ 5 } ) );
 q.push( DomEv( DRaise{ 2 , 0 , 1 } ) );
 s = q.take();
 CHECK( ( s.size() == 2 ) && std::holds_alternative< DMove >( s[ 0 ] ) &&
	std::holds_alternative< DRaise >( s[ 1 ] ) );
 // with commute_all, the old order: the second change jumps the goal
 mod::Pending< DomEvents , DomKey , DomCompose , DefaultHash< std::uint64_t > ,
	       mod::commute_all >
   a;
 a.push( DomEv( DRaise{ 0 , 0 , 3 } ) );
 a.push( DomEv( DAdd{ 1 } ) );
 a.push( DomEv( DLower{ 0 , 3 , 1 } ) );
 s = a.take();
 CHECK( ( s.size() == 2 ) && std::holds_alternative< DRaise >( s[ 0 ] ) &&
	( std::get< DRaise >( s[ 0 ] ).to == 1 ) );
 // the same through the factory and coalesceByKey()
 auto f =
   mod::pending< DomEvents >( DomKey() , DomCompose() , mod::commute_all() );
 static_assert(
   std::is_same_v< decltype( f )::commutation , mod::commute_all > );
 const std::vector< DomEv > B{ DRaise{ 0 , 0 , 3 } , DAdd{ 1 } ,
			       DLower{ 0 , 3 , 1 } };
 CHECK( mod::coalesceByKey< DomEvents >( B , DomKey() ,
					 DomCompose() ).size() ==
	3 );
 CHECK( mod::coalesceByKey< DomEvents >( B , DomKey() , DomCompose() ,
					 mod::commute_all() )
	  .size() == 2 );

 // random histories: the net events applied to a model leave the state
 // that the events applied one by one leave, and commute_all does not
 std::mt19937_64 g( 41 );
 int wrong = 0;
 for( std::size_t n : { 1 , 2 , 5 , 17 , 64 , 300 } )
  for( int round = 0 ; round < 20 ; ++round ) {
   DomModel m;
   std::vector< DomEv > H;
   while( H.size() < n ) {
    const std::size_t was = H.size();
    const int k = int( g() % 9 );
    if( k < 4 ) {
     if( const auto e = domEdge( k , m.cost[ k ] , int( g() % 5 ) ) )
      H.push_back( *e );
     }
    else if( k < 6 ) {
     const int st = int( g() % 3 );
     H.push_back( m.blocked[ st ] ? DomEv( DFree{ st } )
				  : DomEv( DBlock{ st } ) );
     }
    else if( k < 8 ) {
     const int gl = int( g() % 3 );
     H.push_back( m.goal[ gl ] >= 0 ? DomEv( DRemove{ gl } )
				    : DomEv( DAdd{ gl } ) );
     }
    else
     H.push_back( ( g() % 4 ) == 0 ? DomEv( mod::Rebuilt{} )
				   : DomEv( DMove{ int( g() % 7 ) } ) );
    if( H.size() > was )
     m.apply( H.back() );
    }
   P p;
   for( const DomEv & x : H )
    p.push( x );
   DomModel r;
   for( const DomEv & x : p.take() )
    r.apply( x );
   CHECK( r == m );
   DomModel w;
   for( const DomEv & x : mod::coalesceByKey< DomEvents >(
	  H , DomKey() , DomCompose() , mod::commute_all() ) )
    w.apply( x );
   wrong += ( w == m ) ? 0 : 1;
   }
 CHECK( wrong > 0 );

 // the branch-and-bound: the objective joins its net change across R, I
 // and II, and starts again after E, IR and N
 mod::Pending< BBEvents , BBKey , BBCompose > b;
 const auto across = [ & ]( const BBEv & x ) {
  b.push( BBEv( BO{ 1 } ) );
  b.push( x );
  b.push( BBEv( BO{ 2 } ) );
  return( b.take().size() );
  };
 CHECK( across( BR{} ) == 2 );
 CHECK( across( BI{} ) == 2 );
 CHECK( across( BII{} ) == 2 );
 CHECK( across( BE{} ) == 3 );
 CHECK( across( BIR{} ) == 3 );
 CHECK( across( BN{} ) == 3 );
 CHECK( across( mod::Rebuilt{} ) == 3 );
 b.push( BBEv( BO{ 1 } ) );
 b.push( BBEv( BR{} ) );
 b.push( BBEv( BO{ 2 } ) );
 const auto t = b.take();
 CHECK( ( t.size() == 2 ) && ( std::get< BO >( t[ 0 ] ).delta == 3 ) &&
	std::holds_alternative< BR >( t[ 1 ] ) );

 // erasures first only across the events that commute: an insertion
 // before an erasure in a list where they do not commute stays before it
 Dynamic<>::bind< RoleListD > sub;
 ErasuresFirst e;
 sub.attach( e );
 sub.open();
 sub.emit( RSet{ 2 , 0 , 4 } );
 sub.emit( RIns{ 1 , 1 , 1 } );
 sub.emit( RErase{ 3 , 3 , 3 } );
 sub.emit( RIns{ 4 , 4 , 4 } );
 sub.close( 0 );
 CHECK( e.seen == Lines( { "set 2 0>4" , "ins 1" , "era 3" , "ins 4" } ) );
 }

ADS_TEST( "mod-tree-provenance" )
{
 // the source and the traced event both reach the root, the source first
 // in a batch (the order by height), and the observer drops the duplicate
 using TS = Dynamic<>::bind< Model< NoObservers >::modifications >;
 using TM = Model< Dynamic<> , Static< Tracer< TS > > >;
 Tracer< TS > tr;
 TM m( std::tuple< Tracer< TS > & >( tr ) , 2 );
 tr.out = &m.subject();
 GLog all;
 Dedup d;
 m.subject().attach( all );
 m.subject().attach( d );
 {
  auto b = batch( m );
  m.cells().set( 1 , 4 );
  m.cells().set( 0 , 2 );
  m.cells().set( 0 , 0 );  // net nothing for the cell 0, a traced emptying
  }
 CHECK( all.seen ==
	Lines( { "{" , "cells:set 1 0>4" , "emptied 0 from 0" , "}" } ) );
 CHECK( d.seen == Lines( { "cells:set 1 0>4" , "emptied 0 from 0" } ) );
 d.seen.clear();
 m.cells().set( 1 , 0 );  // at once: the traced event first, then its source
 CHECK( d.seen == Lines( { "emptied 1 from 1" , "cells:set 1 4>0" } ) );
 }

ADS_TEST( "mod-tree-pending" )
{
 // the net event per key, online, and the early cutoff of a key
 mod::Pending< RoleEvents , HandleKey , ComposeSet > q;
 using V = mod::variant_t< RoleEvents >;
 q.push( V( RSet{ 3 , 0 , 5 } ) );
 q.push( V( RSet{ 1 , 0 , 2 } ) );
 q.push( V( RSet{ 3 , 5 , 0 } ) );  // the key 3 vanishes
 CHECK( q.size() == 1 );
 q.push( V( RSet{ 2 , 1 , 7 } ) );
 q.push( V( RSet{ 3 , 0 , 9 } ) );  // and comes back in its first place
 auto s = q.take();
 CHECK( ( s.size() == 3 ) && ( std::get< RSet >( s[ 0 ] ).h == 3 ) &&
	( std::get< RSet >( s[ 1 ] ).h == 1 ) &&
	( std::get< RSet >( s[ 2 ] ).h == 2 ) && q.empty() );
 q.push( V( RSet{ 9 , 0 , 1 } ) );
 q.push( V( RSet{ 4 , 0 , 1 } ) );
 q.on( RSet{ 6 , 0 , 1 } );
 s = q.take( mod::Order::Keys );
 CHECK( ( s.size() == 3 ) && ( std::get< RSet >( s[ 0 ] ).h == 4 ) &&
	( std::get< RSet >( s[ 2 ] ).h == 9 ) );
 // a whole batch that cancels is no batch for anyone
 Dynamic<>::bind< RoleEvents > sub;
 Effects fx;
 sub.attach( fx );
 sub.open();
 sub.emit( RSet{ 1 , 0 , 3 } );
 sub.emit( RSet{ 1 , 3 , 0 } );
 sub.close( 0 );
 CHECK( fx.groups.empty() );
 }

ADS_TEST( "mod-tree-effects" )
{
 // the union of the effects of a batch and its counts, before its events
 Dynamic<>::bind< RoleEvents > sub;
 Effects fx;
 sub.attach( fx );
 sub.open();
 sub.emit( RSet{ 0 , 0 , 5 } );
 sub.emit( RSet{ 1 , 3 , 1 } );
 sub.emit( RIns{ 2 , 2 , 7 } );
 sub.close( 0 );
 CHECK( fx.groups.size() == 1 );
 const mod::Group & g = fx.groups[ 0 ];
 CHECK( ( g.effects ==
	  ( mod::effect::up | mod::effect::down | mod::effect::grows ) ) &&
	( g.byEffect[ 0 ] == 1 ) && ( g.byEffect[ 1 ] == 0 ) &&
	( g.byEffect[ 2 ] == 1 ) && ( g.byEffect[ 3 ] == 1 ) );
 // a policy on the effects: the decreases repaired, an increase Rebuilt
 Dynamic<>::bind< RoleListR > r;
 Repairer o;
 r.attach( o );
 r.open();
 r.emit( RSet{ 0 , 5 , 1 } );
 r.close( 0 );
 CHECK( ( o.events == 1 ) && ( o.rebuilt == 0 ) );
 r.open();
 r.emit( RSet{ 0 , 1 , 2 } );
 r.emit( RSet{ 1 , 9 , 3 } );
 r.close( 0 );
 CHECK( ( o.events == 1 ) && ( o.rebuilt == 1 ) );
 }

ADS_TEST( "mod-tree-roles" )
{
 // the erasures first, the insertions last, for an observer that asks it
 Dynamic<>::bind< RoleEvents > sub;
 ErasuresFirst e;
 InOrder plain;
 sub.attach( e );
 sub.attach( plain );
 sub.open();
 sub.emit( RIns{ 1 , 1 , 1 } );
 sub.emit( RSet{ 2 , 0 , 4 } );
 sub.emit( RErase{ 3 , 3 , 3 } );
 sub.emit( RIns{ 4 , 4 , 4 } );
 sub.close( 0 );
 CHECK( e.seen == Lines( { "era 3" , "set 2 0>4" , "ins 1" , "ins 4" } ) );
 CHECK( plain.seen == Lines( { "ins 1" , "set 2 0>4" , "era 3" , "ins 4" } ) );
 // the same for a static observer
 ErasuresFirst f;
 Static< ErasuresFirst >::bind< RoleEvents > st( f );
 st.open();
 st.emit( RIns{ 1 , 1 , 1 } );
 st.emit( RErase{ 3 , 3 , 3 } );
 st.close( 0 );
 CHECK( f.seen == Lines( { "era 3" , "ins 1" } ) );
 }

/*--------------------------------------------------------------------------*/

int main( int argc , char ** argv )
{
 return( ADS::test::main( argc , argv ) );
 }

/*--------------------------------------------------------------------------*/
/*------------------------- THE ENGINE OF THE BLOCKS -----------------------*/
/*--------------------------------------------------------------------------*/

namespace
{

/// the events of a structure with a budget of its own, an array of rows
/// (an array of inner blocks) and an array of cells
using TreeEvents = mod::concat_t< mod::list< Budget , mod::Rebuilt > ,
				  mod::inner_t< Rows , ArrayEvents > ,
				  mod::inner_t< Cells , ArrayEvents > >;
using TreeEv = mod::variant_t< TreeEvents >;
using ArrayEv = mod::variant_t< ArrayEvents >;

/// the block of an event of TreeEvents: 0 for the structure itself, 1 for
/// a row and 2 for the cells, with the index of the row
std::pair< int , std::size_t > treeBlock( const TreeEv & x )
{
 return( std::visit(
   []( const auto & e ) -> std::pair< int , std::size_t > {
    using E = std::decay_t< decltype( e ) >;
    if constexpr( mod::inner_v< E > ) {
     if constexpr( std::is_same_v< typename E::tag , Rows > )
      return( std::pair< int , std::size_t >( 1 , e.at ) );
     else
      return( std::pair< int , std::size_t >( 2 , 0 ) );
     }
    else
     return( std::pair< int , std::size_t >( 0 , 0 ) );
    } ,
   x ) );
 }

/// the net effect of the history B of TreeEvents written apart from the
/// engine, as the reference of the equivalence: the events of the
/// structure before its last Rebuilt dropped, the blocks found by a linear
/// scan in the order of their first events, each coalesced apart
std::vector< TreeEv > treeReference( const std::vector< TreeEv > & B )
{
 std::size_t cut = 0;
 for( std::size_t k = 0 ; k < B.size() ; ++k )
  if( std::holds_alternative< mod::Rebuilt >( B[ k ] ) )
   cut = k;
 struct Group
 {
  std::pair< int , std::size_t > b;
  std::vector< TreeEv > ev;
  };
 std::vector< Group > G;
 for( std::size_t k = 0 ; k < B.size() ; ++k ) {
  const auto b = treeBlock( B[ k ] );
  if( ( b.first == 0 ) && ( k < cut ) )
   continue;
  std::size_t i = 0;
  while( ( i < G.size() ) && ( G[ i ].b != b ) )
   ++i;
  if( i == G.size() )
   G.push_back( Group{ b , {} } );
  G[ i ].ev.push_back( B[ k ] );
  }
 std::vector< TreeEv > C;
 for( const Group & gr : G ) {
  if( gr.b.first == 0 ) {
   for( auto & y : mod::detail::coalescePlain< TreeEvents >(
	  std::span< const TreeEv >( gr.ev ) ) )
    C.push_back( y );
   continue;
   }
  std::vector< ArrayEv > Y;
  for( const TreeEv & x : gr.ev )
   std::visit(
     [ & ]( const auto & e ) {
      if constexpr( mod::inner_v< std::decay_t< decltype( e ) > > )
       Y.emplace_back( e.e );
      } ,
     x );
  for( const ArrayEv & y : mod::coalesce_traits< ArrayEvents >::coalesce(
	 std::span< const ArrayEv >( Y ) ) )
   std::visit(
     [ & ]( const auto & e ) {
      using E = std::decay_t< decltype( e ) >;
      if( gr.b.first == 1 )
       C.emplace_back( mod::Inner< Rows , E >{ e , gr.b.second } );
      else
       C.emplace_back( mod::Inner< Cells , E >{ e } );
      } ,
     y );
  }
 return( C );
 }

/// whether the two histories of TreeEvents are the same, event by event
/// (the bulk erasures, which carry spans and have no comparison, by their
/// kind alone; the histories below have none)
bool sameTree( const std::vector< TreeEv > & a ,
	       const std::vector< TreeEv > & b )
{
 if( a.size() != b.size() )
  return( false );
 for( std::size_t i = 0 ; i < a.size() ; ++i ) {
  if( a[ i ].index() != b[ i ].index() )
   return( false );
  const bool eq = std::visit(
    [ & ]( const auto & x ) -> bool {
     using E = std::decay_t< decltype( x ) >;
     if constexpr( std::equality_comparable< E > )
      return( x == std::get< E >( b[ i ] ) );
     else
      return( true );
     } ,
    a[ i ] );
  if( ! eq )
   return( false );
  }
 return( true );
 }

/// a random event of ArrayEvents on the places 0 to 2, of values in
/// [ 0 , 3 )
ArrayEv randomArray( std::mt19937_64 & g )
{
 const std::size_t i = std::size_t( g() % 3 );
 const int a = int( g() % 3 ) , b = int( g() % 3 );
 switch( g() % 8 ) {
  case 0:
  case 1:
  case 2:
   return( Set{ i , a , b } );
  case 3:
  case 4:
   return( Push{ i , i , a } );
  case 5:
   return( Pop{ i , i , a } );
  case 6:
   return( mod::Cleared{} );
  default:
   return( mod::Rebuilt{} );
  }
 }

}  // end( namespace )

// one engine for the tree of blocks: the coalescing of a list with events
// of inner blocks, which groups the events by their blocks through the
// engine of the consolidation, against a reference that groups them by a
// linear scan, on random histories of the structure itself (with its
// Rebuilt), of three rows of an array of blocks and of the cells
ADS_TEST( "mod-tree-engine" )
{
 std::mt19937_64 g( 41 );
 for( std::size_t n : { 0 , 1 , 2 , 5 , 17 , 64 , 300 } )
  for( int round = 0 ; round < 25 ; ++round ) {
   std::vector< TreeEv > H;
   while( H.size() < n ) {
    const auto k = g() % 10;
    if( k < 2 )
     H.push_back( Budget{ int( g() % 2 ) ,
			  static_cast< long long >( g() % 3 ) ,
			  static_cast< long long >( g() % 3 ) } );
    else if( k < 3 )
     H.push_back( mod::Rebuilt{} );
    else {
     const std::size_t at = std::size_t( g() % 3 );
     const bool row = k < 8;
     std::visit(
       [ & ]( const auto & e ) {
	using E = std::decay_t< decltype( e ) >;
	if( row )
	 H.push_back( mod::Inner< Rows , E >{ e , at } );
	else
	 H.push_back( mod::Inner< Cells , E >{ e } );
        } ,
       randomArray( g ) );
     }
    }
   const std::vector< TreeEv > C =
     mod::coalesce_traits< TreeEvents >::coalesce(
       std::span< const TreeEv >( H ) );
   CHECK( sameTree( C , treeReference( H ) ) );
   CHECK( C.size() <= H.size() );
   }
 }

ADS_TEST( "mod-tree-run-commute" )
{
 // the run engine of a batch follows the commutation of the list: an
 // insertion that does not commute with an erasure between it and an
 // erasure of its handle does not join that erasure
 static_assert( std::is_same_v< mod::detail::run_commutation< RoleListD > ,
				mod::commute_items > &&
		std::is_same_v< mod::detail::run_commutation< RoleEvents > ,
				mod::commute_all > );
 Dynamic<>::bind< RoleListD > sub;
 InOrder o;
 sub.attach( o );
 sub.open();
 sub.emit( RErase{ 1 , 1 , 1 } );
 sub.emit( RErase{ 3 , 3 , 3 } );
 sub.emit( RIns{ 1 , 1 , 2 } );
 sub.close( 0 );
 CHECK( ( o.seen.size() == 3 ) && ( o.seen.back() == "ins 1" ) );
 }

namespace
{

/// an array of cells inside a structure whose subject is bound to its
/// type, so that its observers are audited against it
class Ledger
{
 public:
 using modifications = mod::concat_t< mod::list< mod::Rebuilt > ,
				      mod::inner_t< Cells , ArrayEvents > >;
 using Subject = Dynamic<>::bind< modifications , Ledger >;
 using Array = ObservableArray< int , Relay< Subject , Cells > >;

 explicit Ledger( std::size_t n ) : f_a( n , 0 , f_sub ) { }

 Array & cells( void ) { return( f_a ); }
 Subject & subject( void ) { return( f_sub ); }

 private:
 Subject f_sub;
 Array f_a;
 };

/// an observer of the cells of a model: the values set, the Rebuilt
/// heard, the value 13 refused, its audits
struct CellWatch
{
 std::vector< std::string > seen;
 int rebuilt = 0;
 mutable int audits = 0;
 void on( const Set & e ) { seen.push_back( show( e ) ); }
 void on( const mod::Rebuilt & ) noexcept { ++rebuilt; }
 bool prepare( const Set & e ) const { return( e.to != 13 ); }
 template< class S >
 bool audit( const S & ) const {
  ++audits;
  return( true );
  }
 };

}  // end( namespace )

ADS_TEST( "mod-tree-block-rebuilt" )
{
 // an observer of a block hears the Rebuilt of the structure, outside a
 // batch, in one and at the end of a mute, and refuses and audits as
 // those of the root
 Model< Dynamic<> > m( 4 );
 CellWatch c;
 m.subject().attachAt< Cells >( 0 , c );
 CHECK( m.subject().live< mod::Rebuilt >() );
 m.cells().set( 0 , 5 );
 m.rebuild();
 CHECK( ( c.seen == Lines( { "set 0 0>5" } ) ) && ( c.rebuilt == 1 ) );
 {
  auto b = batch( m );
  m.cells().set( 1 , 2 );
  m.rebuild();
  }
 CHECK( c.rebuilt == 2 );
 const std::size_t told = c.seen.size();
 {
  auto q = ADS::quiet( m );
  m.cells().set( 2 , 3 );  // not told: Rebuilt at the end
  }
 CHECK( ( c.rebuilt == 3 ) && ( c.seen.size() == told ) );
 CHECK_THROWS( m.cells().subject().prepare( Set{ 0 , 5 , 13 } ) , Refused );
 m.cells().subject().prepare( Set{ 0 , 5 , 6 } );
 // the audits, against a structure whose subject knows its type
 Ledger l( 2 );
 CellWatch d;
 l.subject().attachAt< Cells >( 0 , d );
 {
  auto q = ADS::quiet( l , no_rebuild );
  }
 if constexpr( ADS_CONTRACTS >= 3 )
  CHECK( d.audits > 0 );
 }

namespace
{

/// an observer of a row with the group hooks: the effects of each group,
/// and the union of the effects of the events it hears in it
struct RowEffects
{
 std::vector< unsigned > told , heard;
 void group_begin( const mod::Group & g ) {
  told.push_back( g.effects );
  heard.push_back( 0 );
  }
 void group_end( void ) { }
 template< class E >
  requires mod::contains_v< E , ArrayEvents >
 void on( const E & e ) noexcept {
  if( ! heard.empty() )
   heard.back() |= mod::effects( e );
  }
 };

/// leaves at its first assignment
struct RowLeaver
{
 int told = 0;
 Keep on( const Set & ) {
  ++told;
  return( Keep::Detach );
  }
 };

}  // end( namespace )

// the observers of a block: the events of now() reach them, the Group of
// a batch carries the effects of the events of their block alone, and the
// kinds of one that leaves go out of the mask of the root
ADS_TEST( "mod-tree-block-gaps" )
{
 Grid< Dynamic<> > g( 4 , 4 );
 Log r1;
 g.subject().attachAt< Rows >( 1 , r1 );
 g.subject().now( mod::Inner< Rows , Set >{ Set{ 0 , 0 , 5 } , 1 } );
 g.subject().now( mod::Inner< Rows , Set >{ Set{ 0 , 0 , 6 } , 2 } );
 CHECK( r1.seen == Lines( { "set 0 0>5" } ) );
 RowEffects fx;
 g.subject().attachAt< Rows >( 0 , fx );
 {
  auto b = batch( g );
  g.row( 0 ).set( 1 , 3 );
  g.row( 2 ).push_back( 7 );
  g.row( 3 ).pop_back();
  }
 CHECK( ( fx.told.size() == 1 ) && ( fx.told == fx.heard ) );
 RowLeaver lv;
 g.subject().attachAt< Rows >( 3 , lv );
 constexpr std::size_t k =
   mod::index_v< mod::Inner< Rows , Set > , Grid< Dynamic<> >::modifications >;
 g.subject().detachAt< Rows >( 0 , 0 );
 g.subject().detachAt< Rows >( 1 , 0 );
 CHECK( ( g.subject().mask() >> k ) & 1u );
 g.row( 3 ).set( 0 , 1 );
 CHECK( ( lv.told == 1 ) && ( ( ( g.subject().mask() >> k ) & 1u ) == 0 ) );
 }

/*--------------------------------------------------------------------------*/
/*------------------------ THE EVENTS OF THE LABELS ------------------------*/
/*--------------------------------------------------------------------------*/

namespace
{

struct Operator
{ };  ///< the kind of the labels of a planning task

/// the change of the cost of all the transitions of an operator
using OpCost = mod::LabelChanged< Operator , mod::Cost , int >;

using LabelEvents =
  mod::list< OpCost , mod::LabelRebuilt< Operator > , mod::Rebuilt >;

/// an observer of the labels it is attached to
struct OpWatch
{
 std::vector< std::string > seen;
 void on( const mod::Changed< mod::Cost , std::size_t , int > & e ) {
  seen.push_back( "op " + str( e.h ) + " " + str( e.from ) + ">" +
		  str( e.to ) );
  }
 void on( const mod::Rebuilt & ) noexcept { seen.push_back( "rebuilt" ); }
 };

/// a holder of the subject of the labels, for ADS::batch()
template< class Sub >
struct LabelTask
{
 Sub sub;
 Sub & subject( void ) { return( sub ); }
 };

/// an observer of every label
struct AllOps
{
 std::vector< std::string > seen;
 void on( const OpCost & e ) {
  seen.push_back( "op " + str( e.at ) + " " + str( e.e.from ) + ">" +
		  str( e.e.to ) );
  }
 void on( const mod::Rebuilt & ) noexcept { seen.push_back( "rebuilt" ); }
 };

}  // end( namespace )

ADS_TEST( "mod-label-events" )
{
 static_assert( mod::indexed_v< mod::Labelled< Operator > > );
 static_assert( mod::role_of< OpCost > == mod::Role::Change );
 constexpr auto up = mod::labelChanged< Operator , mod::Cost >( 3 , 1 , 4 );
 static_assert( ( up.at == 3 ) && ( up.e.h == 3 ) &&
		( up.direction() == mod::effect::up ) );
 // the observers of a label hear its changes alone, by one probe; the
 // observer of the structure hears them all
 using Sub = Dynamic<>::bind< LabelEvents >;
 LabelTask< Sub > task;
 Sub & s = task.sub;
 OpWatch a , b;
 AllOps w;
 s.attachAt< mod::Labelled< Operator > >( 0 , a );
 const int b1 = s.attachAt< mod::Labelled< Operator > >( 1 , b );
 s.attachAt< mod::Labelled< Operator > >( 2 , b );
 s.attach( w );
 s.emit( mod::labelChanged< Operator , mod::Cost >( 1 , 1 , 5 ) );
 s.emit( mod::labelChanged< Operator , mod::Cost >( 7 , 1 , 2 ) );
 CHECK( a.seen.empty() && ( b.seen == Lines( { "op 1 1>5" } ) ) );
 CHECK( w.seen == Lines( { "op 1 1>5" , "op 7 1>2" } ) );
 a.seen.clear();
 b.seen.clear();
 w.seen.clear();
 // a batch: the changes of one label compose, each label apart
 {
  auto t = batch( task );
  s.emit( mod::labelChanged< Operator , mod::Cost >( 0 , 1 , 2 ) );
  s.emit( mod::labelChanged< Operator , mod::Cost >( 2 , 1 , 7 ) );
  s.emit( mod::labelChanged< Operator , mod::Cost >( 0 , 2 , 3 ) );
  }
 CHECK( ( a.seen == Lines( { "op 0 1>3" } ) ) &&
	( b.seen == Lines( { "op 2 1>7" } ) ) );
 CHECK( w.seen == Lines( { "op 0 1>3" , "op 2 1>7" } ) );
 a.seen.clear();
 b.seen.clear();
 w.seen.clear();
 // the Rebuilt of the structure reaches every attachment
 s.emit( mod::Rebuilt{} );
 CHECK( ( a.seen == Lines( { "rebuilt" } ) ) &&
	( b.seen == Lines( { "rebuilt" , "rebuilt" } ) ) &&
	( w.seen == Lines( { "rebuilt" } ) ) );
 b.seen.clear();
 s.detachAt< mod::Labelled< Operator > >( 1 , b1 );
 s.emit( mod::labelChanged< Operator , mod::Cost >( 1 , 5 , 6 ) );
 CHECK( b.seen.empty() );
 }

/*--------------------------------------------------------------------------*/
/*------------------------- THE REMEMBERED DISPATCH ------------------------*/
/*--------------------------------------------------------------------------*/

namespace
{

/// a value changed by a class derived from ValueChange
struct ValueChangeAgain : ValueChange
{
 using ValueChange::ValueChange;
 };

/// a change of a class derived virtually
struct VirtualBase : virtual Change
{ };

/// the class of a VirtualBase
struct VirtualChange : VirtualBase
{
 int i = 0;
 explicit VirtualChange( int i0 ) : i( i0 ) { }
 };

}  // end( namespace )

ADS_TEST( "mod-translator-remember" )
{
 using Sub = Dynamic<>::bind< ClientEvents >;
 Sub s;
 ClientLog o;
 s.attach( o );
 auto value = []( const ValueChange & c ) {
  return( ClientValue{ c.i , c.from , c.to } );
  };
 auto virt = []( const VirtualChange & c ) {
  return( ClientValue{ c.i , 0 , 1 } );
  };
 auto t = translator< Change >( s , mod::rule< VirtualChange >( virt ) ,
				mod::rule< ValueChange >( value ) );
 t.remember();
 // the first object of each class tests the rules in order, the next ones
 // one rule
 t.translate( ValueChange( 1 , 0 , 2 ) );
 CHECK( t.tests() == 2 );
 t.translate( ValueChange( 1 , 2 , 3 ) );
 CHECK( t.tests() == 3 );
 t.translate( ValueChangeAgain( 2 , 0 , 4 ) );
 t.translate( ValueChangeAgain( 2 , 4 , 5 ) );
 CHECK( t.tests() == 6 );
 t.translate( VirtualChange( 3 ) );  // through a virtual base
 t.translate( VirtualChange( 4 ) );
 CHECK( t.tests() == 8 );
 t.translate( Unknown() );
 t.translate( Unknown() );
 CHECK( ( t.tests() == 10 ) && ( t.remembered() == 4 ) &&
	( t.unclassified() == 2 ) );
 CHECK( o.seen ==
	Lines( { "value 1 0>2" , "value 1 2>3" , "value 2 0>4" ,
		 "value 2 4>5" ,
		 "value 3 0>1" , "value 4 0>1" , "rebuilt" , "rebuilt" } ) );
 o.seen.clear();
 // a rule with a test of the client keeps the classes after it from
 // being remembered, and the same answers come without remembering
 auto u =
   translator< Change >( s ,
			 mod::rule< PartCleared >(
			   []( const Change & c ) { return( c.kind == 2 ); } ,
			   []( const PartCleared & ) {
			    return( mod::Inner< Part , mod::Cleared >{} );
			    } ) ,
			 mod::rule< ValueChange >( value ) );
 u.remember();
 u.translate( PartCleared() );
 u.translate( ValueChange( 5 , 0 , 1 ) );
 CHECK( u.remembered() == 0 );
 u.remember( false );
 u.translate( PartCleared() );
 CHECK( o.seen == Lines( { "part:cleared" , "value 5 0>1" ,
			   "part:cleared" } ) );
 }

/*--------------------------------------------------------------------------*/
/*--------------------- End File engineered_blocks.cpp ---------------------*/
/*--------------------------------------------------------------------------*/
