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

#include <cstddef>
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

/// the value of a counter changed
using Tick = mod::Assigned< int , long long >;

template< class X >
std::string str( X x )
{
 return( std::to_string( x ) );
 }

/// the text of an event
std::string show( const Set & e )
{
 return( "set " + str( e.h ) + " " + str( e.from ) + ">" + str( e.to ) );
 }
std::string show( const Push & e )
{
 return( "push " + str( e.h ) + " " + str( e.value ) );
 }
std::string show( const Pop & e )
{
 return( "pop " + str( e.h ) + " " + str( e.value ) );
 }
std::string show( const Cut & e )
{
 return( "cut " + str( e.hs.size() ) );
 }
std::string show( const mod::Cleared & )
{
 return( "cleared" );
 }
std::string show( const mod::Rebuilt & )
{
 return( "rebuilt" );
 }
std::string show( const Budget & e )
{
 return( "budget " + str( e.from ) + ">" + str( e.to ) );
 }
std::string show( const Emptied & e )
{
 return( "emptied " + str( e.cell ) );
 }
std::string show( const Tick & e )
{
 return( "tick " + str( e.from ) + ">" + str( e.to ) );
 }
template< class W >
std::string show( const EdgeInserted< W > & e )
{
 return( "edge+ " + str( e.u ) + "," + str( e.v ) );
 }
template< class W >
std::string show( const EdgeDeleted< W > & e )
{
 return( "edge- " + str( e.u ) + "," + str( e.v ) );
 }
template< class W >
std::string show( const WeightChanged< W > & e )
{
 return( "weight " + str( e.u ) + "," + str( e.v ) );
 }
std::string show( const NodeInserted & e )
{
 return( "node+ " + str( e.u ) );
 }
std::string show( const NodeDeleted & e )
{
 return( "node- " + str( e.u ) );
 }

std::string tagName( Cells )
{
 return( "cells" );
 }
std::string tagName( Zone )
{
 return( "zone" );
 }
std::string tagName( Rows )
{
 return( "rows" );
 }
std::string tagName( Ticks )
{
 return( "ticks" );
 }

template< class T , class E >
std::string show( const mod::Inner< T , E > & x )
{
 std::string s = tagName( T() );
 if constexpr( mod::indexed_v< T > )
  s += str( x.at );
 return( s + ":" + show( x.e ) );
 }

/*--------------------------------------------------------------------------*/
/*---------------------------- THE OBSERVERS -------------------------------*/
/*--------------------------------------------------------------------------*/

/// records the text of every event
struct Log
{
 std::vector< std::string > seen;
 template< class E >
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
   mod::concat_t< mod::list< Budget , Emptied , mod::Rebuilt > ,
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

std::string tagName( Arcs )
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
 // a Rebuilt of the model drops everything before it, the blocks too
 {
  auto b = batch( m );
  m.cells().set( 2 , 4 );
  m.setBudget( 3 );
  m.rebuild();
  m.cells().set( 2 , 6 );
  }
 CHECK( o.seen == Lines( { "{" , "rebuilt" , "cells:set 2 4>6" , "}" } ) );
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
 // after the changes), the exception goes on, and the root is closed
 {
  Thrower t;
  Holder< Static< Thrower > > h( std::tuple<>() , t );
  bool thrown = false;
  try {
   auto b = batch( h.counter() );
   h.counter().set( 4 );
   h.counter().set( 5 );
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

int main( int argc , char ** argv )
{
 return( ADS::test::main( argc , argv ) );
 }

/*--------------------------------------------------------------------------*/
/*--------------------- End File engineered_blocks.cpp ---------------------*/
/*--------------------------------------------------------------------------*/
