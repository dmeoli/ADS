/*--------------------------------------------------------------------------*/
/*----------------------- File engineered_dynamic.cpp ----------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * Tests of the graphs that change, beyond the book: the events of
 * Observable on every model of graph, their batches and coalescing, the
 * masks, the static and the dynamic observers; the observers that keep
 * the shortest paths, the minimum spanning forest and the maximum flow,
 * on the boundaries of their certificates and on long random sequences of
 * events against the algorithms of the book run from scratch; the
 * union-find with rollback and the offline dynamic connectivity against a
 * union-find built again at each question. On the edge cases (no node,
 * one node, loops, parallel edges, disconnected graphs, zero and negative
 * weights, batches that cancel out, rollback to 0 and beyond, observers
 * attached midway, events with no one listening), at the level 3 of the
 * contracts.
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

#include "ADS/graph/ArrayGraph.h"
#include "ADS/graph/Assignment.h"
#include "ADS/graph/ListGraph.h"
#include "ADS/graph/MatrixGraph.h"
#include "ADS/graph/MaxFlow.h"
#include "ADS/graph/MinimumSpanningTree.h"
#include "ADS/graph/Observable.h"
#include "ADS/graph/Reoptimization.h"
#include "ADS/graph/ShortestPaths.h"
#include "ADS/graph/StaticGraph.h"
#include "ADS/mfset/RollbackUnionFind.h"
#include "ADS/mfset/UnionFind.h"
#include "ADS/tree/LinkCutTree.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <limits>
#include <random>
#include <span>
#include <stdexcept>
#include <tuple>
#include <utility>
#include <vector>

/*--------------------------------------------------------------------------*/
/*------------------------------- USING ------------------------------------*/
/*--------------------------------------------------------------------------*/

using namespace ADS;

namespace
{

using LG = ListGraph< long long >;
using Ev = GraphEvent< long long >;
using W = long long;

/// an observer that records what it gets
struct Recorder
{
 unsigned m = GraphEvents::ALL;
 std::vector< Ev > one;
 std::vector< std::vector< Ev > > batches;
 [[nodiscard]] unsigned mask( void ) const { return( m ); }
 void notify( const Ev & e ) { one.push_back( e ); }
 void notify( std::span< const Ev > s ) {
  batches.emplace_back( s.begin() , s.end() );
  }
 };

static_assert( GraphObserver< Recorder , long long > );
static_assert( Reoptimizable< ShortestPathsObserver< LG > , long long > );
static_assert( Reoptimizable< SpanningForestObserver< LG > , long long > );
static_assert( Reoptimizable< MaxFlowObserver< LG > , long long > );

/// the total weight of a forest
long long total( const std::vector< WeightedEdge< long long > > & F )
{
 long long s = 0;
 for( const auto & e : F )
  s += e.w;
 return( s );
 }

/// the maximum flow from s to t in g by a network built from scratch
long long freshFlow( const LG & g , int s , int t )
{
 FlowNetwork N( g.bound() );
 for( int u : g.V() )
  g.forEachEdge( u , [ & ]( int v , long long w ) {
   if( g.directed() || ( u < v ) ) {
    N.addEdge( u , v , w );
    if( ! g.directed() )
     N.addEdge( v , u , w );
    }
   } );
 return( N.maxFlow( s , t ) );
 }

}  // end( namespace )

/*--------------------------------------------------------------------------*/
/*------------------------------- THE EVENTS -------------------------------*/
/*--------------------------------------------------------------------------*/

ADS_TEST( "observable-events" )
{
 // no one listening: no event is built, the graph changes all the same
 {
  LG g( 3 );
  Observable< LG > og( g );
  og.insertEdge( 0 , 1 , 5 );
  og.setWeight( 0 , 1 , 7 );
  og.deleteEdge( 0 , 1 );
  og.insertNode();
  og.deleteNode( 3 );
  CHECK( og.built() == 0 );
  CHECK( ! g.hasEdge( 0 , 1 ) && ( g.n() == 3 ) );
  CHECK( ! og.setWeight( 1 , 2 , 3 ) );  // no such edge
  }
 // an oriented graph, a static observer and a dynamic one with a mask
 {
  LG g( 3 );
  Recorder all , w;
  w.m = GraphEvents::WEIGHT;
  Observable< LG , Recorder > og( g , all );
  CHECK( og.listening() && ( og.mask() == GraphEvents::ALL ) );
  og.insertEdge( 0 , 1 , 5 );
  const int id = og.attach( w );  // attached midway
  og.insertEdge( 0 , 1 , 6 );       // only the weight changes
  og.insertEdge( 2 , 1 , 1 );
  og.setWeight( 2 , 1 , 1 );  // the same weight, still sent
  og.deleteEdge( 0 , 2 );    // not there: nothing
  CHECK( all.one.size() == 4 );
  CHECK( all.one[ 0 ] == Ev( EdgeInserted< long long >{ { 0 , 1 } , 5 } ) );
  CHECK( all.one[ 1 ] == Ev( WeightChanged< long long >{ { 0 , 1 } , 5 ,
							 6 } ) );
  CHECK( all.one[ 2 ] == Ev( EdgeInserted< long long >{ { 2 , 1 } , 1 } ) );
  CHECK( w.one.size() == 2 );
  CHECK( w.one[ 0 ] == Ev( WeightChanged< long long >{ { 0 , 1 } , 5 , 6 } ) );
  // deleteNode(): the edges out of and into the node first
  all.one.clear();
  og.deleteNode( 1 );
  CHECK( all.one.size() == 3 );
  CHECK( std::holds_alternative< EdgeDeleted< long long > >( all.one[ 0 ] ) );
  CHECK( std::holds_alternative< EdgeDeleted< long long > >( all.one[ 1 ] ) );
  CHECK( all.one[ 2 ] == Ev( NodeDeleted{ 1 , {} } ) );
  og.detach( id );
  CHECK_THROWS( og.detach( id ) , contract_violation );
  const std::size_t before = w.one.size();
  og.insertEdge( 0 , 2 , 3 );
  og.setWeight( 0 , 2 , 4 );
  CHECK( w.one.size() == before );  // detached
  CHECK( og.insertNode() == 3 );
  CHECK( all.one.back() == Ev( NodeInserted{ 3 , {} } ) );
  }
 // an unoriented graph: the ends in increasing order
 {
  LG g( 4 , false );
  Recorder r;
  Observable< LG , Recorder > og( g , r );
  og.insertEdge( 3 , 1 , 2 );
  og.setWeight( 1 , 3 , 0 );  // a zero weight
  og.deleteEdge( 3 , 1 );
  CHECK( r.one[ 0 ] == Ev( EdgeInserted< long long >{ { 1 , 3 } , 2 } ) );
  CHECK( r.one[ 1 ] == Ev( WeightChanged< long long >{ { 1 , 3 } , 2 , 0 } ) );
  CHECK( r.one[ 2 ] == Ev( EdgeDeleted< long long >{ { 1 , 3 } , 0 } ) );
  CHECK_THROWS( og.insertEdge( 2 , 2 , 1 ) , contract_violation );  // loop
  }
 // the models with fixed edges: only the weights change
 {
  ArrayGraph< long long > a( 3 , { { 0 , 1 , 4 } , { 1 , 2 , 5 } } , false );
  Recorder r;
  Observable< ArrayGraph< long long > , Recorder > oa( a , r );
  CHECK( oa.setWeight( 2 , 1 , -3 ) );  // a negative weight
  CHECK( ( a.weight( 1 , 2 ) == -3 ) && ( a.weight( 2 , 1 ) == -3 ) );
  CHECK( ! oa.setWeight( 0 , 2 , 1 ) && ( r.one.size() == 1 ) );
  CHECK( r.one[ 0 ] == Ev( WeightChanged< long long >{ { 1 , 2 } , 5 ,
						       -3 } ) );
  // parallel arcs in StaticGraph: the first one changes
  StaticGraph< long long > s( 3 ,
			      { { 0 , 1 , 4 } , { 0 , 1 , 9 } ,
				{ 1 , 2 , 1 } } ,
			      true );
  Recorder q;
  Observable< StaticGraph< long long > , Recorder > os( s , q );
  CHECK( os.setWeight( 0 , 1 , 7 ) && ( s.weight( 0 , 1 ) == 7 ) );
  CHECK( ! os.setWeight( 1 , 0 , 7 ) && ( q.one.size() == 1 ) );
  CHECK( ( s.out( 0 )[ 0 ].w == 7 ) && ( s.out( 0 )[ 1 ].w == 9 ) );
  // MatrixGraph, dynamic
  MatrixGraph< long long > mg( 2 );
  Recorder t;
  Observable< MatrixGraph< long long > , Recorder > om( mg , t );
  om.insertEdge( 0 , 1 , 1 );
  CHECK( om.setWeight( 0 , 1 , 2 ) && ( t.one.size() == 2 ) );
  // the empty graph
  LG e( 0 );
  Observable< LG > oe( e );
  CHECK( ( oe.n() == 0 ) && ( oe.insertNode() == 0 ) );
  }
 }

ADS_TEST( "observable-batch" )
{
 LG g( 4 );
 g.insertEdge( 0 , 1 , 1 );
 g.insertEdge( 1 , 2 , 2 );
 Recorder all , ins;
 ins.m = GraphEvents::EDGE_INSERT | GraphEvents::NODE_INSERT;
 Observable< LG , Recorder > og( g , all );
 og.attach( ins );
 {
  auto b = og.batch();
  og.insertEdge( 2 , 3 , 5 );  // inserted and deleted: nothing
  og.deleteEdge( 2 , 3 );
  og.setWeight( 0 , 1 , 3 );  // three changes: the last one
  og.setWeight( 0 , 1 , 4 );
  og.setWeight( 0 , 1 , 1 );  // back to 1: nothing
  og.deleteEdge( 1 , 2 );    // deleted and inserted again
  og.insertEdge( 1 , 2 , 8 );
  {
   auto inner = og.batch();  // nested: the outer one sends
   CHECK( og.depth() == 2 );
   og.insertEdge( 3 , 0 , 6 );
   }
  CHECK( all.batches.empty() && all.one.empty() );
  const int x = og.insertNode();  // a node that vanishes
  og.insertEdge( x , 0 , 1 );
  og.deleteNode( x );
  CHECK_THROWS( og.attach( all ) , contract_violation );  // channel open
  }
 CHECK( og.depth() == 0 );
 CHECK( all.batches.size() == 1 );
 const auto & B = all.batches[ 0 ];
 CHECK( B.size() == 2 );
 CHECK( B[ 0 ] == Ev( WeightChanged< long long >{ { 1 , 2 } , 2 , 8 } ) );
 CHECK( B[ 1 ] == Ev( EdgeInserted< long long >{ { 3 , 0 } , 6 } ) );
 CHECK( ins.batches.size() == 1 && ( ins.batches[ 0 ].size() == 1 ) );
 CHECK( ins.batches[ 0 ][ 0 ] == B[ 1 ] );
 // a batch that cancels out sends nothing, an empty one too
 {
  auto b = og.batch();
  og.setWeight( 0 , 1 , 9 );
  og.setWeight( 0 , 1 , 1 );
  b.close();
  b.close();  // idempotent
  }
 {
  auto b = og.batch();
  }
 CHECK( all.batches.size() == 1 );
 // a node deleted in a batch: its edges first, then the node
 {
  auto b = og.batch();
  og.deleteNode( 3 );
  }
 const auto & D = all.batches.back();
 CHECK( D.back() == Ev( NodeDeleted{ 3 , {} } ) );
 CHECK( std::holds_alternative< EdgeDeleted< long long > >( D[ 0 ] ) );
 // coalesce() on its own: weights with no == never cancel
 struct NoEq
 {
  int x;
  };
 std::vector< GraphEvent< NoEq > > E = {
  WeightChanged< NoEq >{ { 0 , 1 } , { 1 } , { 2 } } ,
  WeightChanged< NoEq >{ { 0 , 1 } , { 2 } , { 1 } }
  };
 CHECK( coalesce< NoEq >( E ).size() == 1 );
 CHECK( coalesce< long long >( std::span< const Ev >() ).empty() );
 }

namespace
{

/// the rule of the coalescing of the events of a graph before they were
/// those of every structure: the events of an edge by their state before
/// the first and after the last, the nodes inserted first and those deleted
/// last, the edges of a node both inserted and deleted dropped
std::vector< Ev > previousRule( std::span< const Ev > E )
{
 using W = long long;
 const auto before = []( const Ev & e ) -> std::optional< W > {
  if( const auto * x = std::get_if< EdgeDeleted< W > >( &e ) )
   return( x->key );
  if( const auto * x = std::get_if< WeightChanged< W > >( &e ) )
   return( x->from );
  return( std::nullopt );
  };
 const auto after = []( const Ev & e ) -> std::optional< W > {
  if( const auto * x = std::get_if< EdgeInserted< W > >( &e ) )
   return( x->key );
  if( const auto * x = std::get_if< WeightChanged< W > >( &e ) )
   return( x->to );
  return( std::nullopt );
  };
 // the edges in the order of their first event, with their two states
 std::vector< std::tuple< std::pair< int , int > , std::optional< W > ,
			  std::optional< W > > >
   N;
 std::vector< int > ins , del;
 for( const Ev & e : E ) {
  if( const auto * x = std::get_if< NodeInserted >( &e ) ) {
   ins.push_back( x->h );
   continue;
   }
  if( const auto * x = std::get_if< NodeDeleted >( &e ) ) {
   const auto i = std::find( ins.begin() , ins.end() , x->h );
   if( i != ins.end() )
    ins.erase( i );  // inserted and deleted: no trace, with its edges
   else
    del.push_back( x->h );
   continue;
   }
  const auto uv = endsOf( e );
  auto it = std::find_if( N.begin() , N.end() , [ & ]( const auto & t ) {
   return( std::get< 0 >( t ) == uv );
   } );
  if( it == N.end() )
   N.emplace_back( uv , before( e ) , after( e ) );
  else
   std::get< 2 >( *it ) = after( e );
  }
 std::vector< Ev > C;
 for( int u : ins )
  C.emplace_back( NodeInserted{ u , {} } );
 for( const auto & [ uv , b , a ] : N ) {
  const mod::Arc<> h{ uv.first , uv.second };
  if( ! b && a )
   C.emplace_back( EdgeInserted< W >{ h , *a } );
  else if( b && ! a )
   C.emplace_back( EdgeDeleted< W >{ h , *b } );
  else if( b && a && ( *b != *a ) )
   C.emplace_back( WeightChanged< W >{ h , *b , *a } );
  }
 for( int u : del )
  C.emplace_back( NodeDeleted{ u , {} } );
 return( C );
 }

/// the events of \f$ C \f$ by their handle, for a comparison that leaves
/// out their order: the index of the kind, the two ends (the node and -1)
/// and the weights
std::vector< std::tuple< std::size_t , int , int , W , W > >
canonical( std::span< const Ev > C )
{
 std::vector< std::tuple< std::size_t , int , int , W , W > > K;
 for( const Ev & e : C ) {
  const auto [ u , v ] = endsOf( e );
  W a = 0 , b = 0;
  if( const auto * x = std::get_if< EdgeInserted< W > >( &e ) )
   b = x->key;
  else if( const auto * x = std::get_if< EdgeDeleted< W > >( &e ) )
   a = x->key;
  else if( const auto * x = std::get_if< WeightChanged< W > >( &e ) ) {
   a = x->from;
   b = x->to;
   }
  const int n = std::visit(
    []( const auto & x ) -> int {
     if constexpr( requires { x.h.v; } )
      return( -1 );
     else
      return( x.h );
     } ,
    e );
  K.emplace_back( e.index() , u < 0 ? n : u , v , a , b );
  }
 std::sort( K.begin() , K.end() );
 return( K );
 }

/// whether the order of \f$ C \f$ is one that a graph can replay: each
/// edge after the insertion of its ends, and before their deletions
bool replayable( std::span< const Ev > C )
{
 std::vector< std::size_t > born( 64 , 0 ) , gone( 64 , C.size() );
 for( std::size_t i = 0 ; i < C.size() ; ++i ) {
  if( const auto * x = std::get_if< NodeInserted >( &C[ i ] ) )
   born[ std::size_t( x->h ) ] = i;
  if( const auto * x = std::get_if< NodeDeleted >( &C[ i ] ) )
   gone[ std::size_t( x->h ) ] = i;
  }
 for( std::size_t i = 0 ; i < C.size() ; ++i ) {
  const auto [ u , v ] = endsOf( C[ i ] );
  if( u < 0 )
   continue;
  for( int x : { u , v } )
   if( ( born[ std::size_t( x ) ] > i ) || ( gone[ std::size_t( x ) ] < i ) )
    return( false );
  }
 return( true );
 }

/// an observer of every event of a graph that tells its changes, each
/// recorded alone
struct Batches
{
 std::vector< std::vector< Ev > > got;
 template< class E >
  requires mod::contains_v< E , GraphModifications< W > >
 void on( const E & e ) noexcept( mod::must_not_throw< E > ) {
  got.push_back( { Ev( e ) } );
  }
 };

}  // end( namespace )

// the coalescing of the events of a graph is the rule of every structure,
// keyed by the node and by the arc: the same net events as the previous
// rule of the graphs, in an order that a graph can replay, on random
// histories of an oriented and of an unoriented graph
ADS_TEST( "graph-coalesce-previous" )
{
 std::mt19937 rng( 20261206 );
 for( int round = 0 ; round < 400 ; ++round ) {
  const bool directed = ( round % 2 ) == 0;
  LG g( 6 , directed );
  for( int u = 0 ; u < 6 ; ++u )
   for( int v = u + 1 ; v < 6 ; ++v )
    if( rng() % 3 == 0 )
     g.insertEdge( u , v , W( rng() % 5 ) );
  const LG g0 = g;
  Recorder r;
  Observable< LG , Recorder > og( g , r );
  std::vector< int > nodes = g.V();
  {
   auto b = og.batch();
   const int k = 1 + int( rng() % 24 );
   for( int i = 0 ; i < k ; ++i ) {
    const int u = nodes[ rng() % nodes.size() ];
    const int v = nodes[ rng() % nodes.size() ];
    const unsigned op = rng() % 10;
    if( ( op == 0 ) && ( og.bound() < 60 ) )
     nodes.push_back( og.insertNode() );
    else if( ( op == 1 ) && ( nodes.size() > 2 ) ) {
     og.deleteNode( u );
     nodes.erase( std::find( nodes.begin() , nodes.end() , u ) );
     }
    else if( u == v )
     continue;
    else if( op < 5 )
     og.insertEdge( u , v , W( rng() % 5 ) );
    else if( op < 7 )
     og.deleteEdge( u , v );
    else
     static_cast< void >( og.setWeight( u , v , W( rng() % 5 ) ) );
    }
   // the history, collected
   const auto H = og.subject().collected();
   const std::vector< Ev > B( H.begin() , H.end() );
   const auto C = coalesce< long long >( B );
   const auto P = previousRule( B );
   CHECK( canonical( C ) == canonical( P ) );
   CHECK( replayable( C ) );
   CHECK( C.size() <= B.size() );
   }
  // the batch sent is the coalesced one, and it leads from g0 to g
  CHECK( r.batches.size() <= 1 );
  LG h = g0;
  if( ! r.batches.empty() )
   for( const Ev & e : r.batches[ 0 ] )
    std::visit(
      [ & ]( const auto & x ) {
       using X = std::decay_t< decltype( x ) >;
       if constexpr( std::is_same_v< X , NodeInserted > ) {
	// the names of the nodes that vanished in the batch, skipped
	while( h.bound() <= x.h ) {
	 const int y = h.insertNode();
	 if( y != x.h )
	  h.deleteNode( y );
	 }
        }
       else if constexpr( std::is_same_v< X , NodeDeleted > )
	h.deleteNode( x.h );
       else if constexpr( std::is_same_v< X , EdgeDeleted< long long > > )
	h.deleteEdge( x.h.u , x.h.v );
       else if constexpr( std::is_same_v< X , EdgeInserted< long long > > )
	h.insertEdge( x.h.u , x.h.v , x.key );
       else
	h.insertEdge( x.h.u , x.h.v , x.to );
       } ,
      e );
  CHECK( h.V() == g.V() );
  for( int u : g.V() )
   for( int v : g.V() )
    CHECK( h.weight( u , v ) == g.weight( u , v ) );
  }
 }

// the graphs of ADS tell their changes themselves: the events of
// Observable.h with no wrapper, Rebuilt after an assignment, the batches
// coalesced by the same rule, the observers of Reoptimization.h attached to
// them directly
ADS_TEST( "graph-emitters" )
{
 using DG = ListGraph< long long , std::monostate , Dynamic<> >;
 DG g( 4 , false );
 Recorder r;
 Batches all;
 g.attach( r );  // of the first form, through its notify()
 g.attach( all );
 g.insertEdge( 2 , 1 , 5 );
 g.insertEdge( 1 , 2 , 6 );
 CHECK( r.one.size() == 2 );
 CHECK( r.one[ 0 ] == Ev( EdgeInserted< long long >{ { 1 , 2 } , 5 } ) );
 CHECK( r.one[ 1 ] == Ev( WeightChanged< long long >{ { 1 , 2 } , 5 , 6 } ) );
 const int x = g.insertNode();
 g.insertEdge( x , 0 , 1 );
 g.deleteNode( x );
 CHECK( r.one.back() == Ev( NodeDeleted{ x , {} } ) );
 CHECK( r.one[ r.one.size() - 2 ] ==
	Ev( EdgeDeleted< long long >{ { 0 , x } , 1 } ) );
 {
  auto b = batch( g );
  g.insertEdge( 0 , 3 , 2 );
  g.deleteEdge( 0 , 3 );
  g.deleteEdge( 1 , 2 );
  g.insertEdge( 1 , 2 , 4 );
  }
 CHECK( ( r.batches.size() == 1 ) && ( r.batches[ 0 ].size() == 1 ) );
 CHECK( r.batches[ 0 ][ 0 ] ==
	Ev( WeightChanged< long long >{ { 1 , 2 } , 6 , 4 } ) );
 CHECK( all.got.back() == r.batches[ 0 ] );
 // the weights of the static graphs
 using E = std::vector< std::tuple< int , int , long long > >;
 ArrayGraph< long long , Dynamic<> > a( 3 , E{ { 0 , 1 , 2 } } , false );
 StaticGraph< long long , ArcLayout::Separate , Dynamic<> > s(
   3 , E{ { 2 , 1 , 2 } } , false );
 Recorder ra , rs;
 a.attach( ra );
 s.attach( rs );
 CHECK( a.setWeight( 1 , 0 , 7 ) && ! a.setWeight( 0 , 2 , 1 ) );
 CHECK( s.setWeight( 2 , 1 , 3 ) );
 CHECK( ( ra.one == std::vector< Ev >{
		      WeightChanged< long long >{ { 0 , 1 } , 2 , 7 } } ) );
 CHECK( ( rs.one == std::vector< Ev >{
		      WeightChanged< long long >{ { 1 , 2 } , 2 , 3 } } ) );
 // an observer of Reoptimization.h on the graph itself, which an
 // assignment makes compute from scratch
 DG h( 4 );
 h.insertEdge( 0 , 1 , 1 );
 h.insertEdge( 1 , 2 , 1 );
 h.insertEdge( 0 , 2 , 5 );
 ShortestPathsObserver< DG > sp( h , 0 );
 h.attach( sp );
 sp.setRecomputeRatio( 1.0 );  // a repair for up to m events
 CHECK( ( sp.distance( 2 ) == 2 ) && ( sp.outcome() == Reopt::SCRATCH ) );
 h.insertEdge( 0 , 2 , 6 );  // off the tree
 CHECK( ( sp.distance( 2 ) == 2 ) && ( sp.outcome() == Reopt::CERTIFIED ) );
 h.insertEdge( 1 , 2 , 9 );  // the tree raised
 CHECK( ( sp.distance( 2 ) == 6 ) && ( sp.outcome() == Reopt::WARM ) );
 CHECK( ( sp.effects().events == 0 ) && ( sp.pending() == 0 ) );
 h.insertEdge( 0 , 1 , 3 );
 CHECK( ( sp.pending() == 1 ) && ( sp.effects().effects == mod::effect::up ) );
 DG k( 4 );
 k.insertEdge( 0 , 2 , 1 );
 h = k;  // Rebuilt: the queue forgotten, the tree from scratch
 CHECK( sp.pending() == 0 );
 CHECK( ( sp.distance( 2 ) == 1 ) && ( sp.outcome() == Reopt::SCRATCH ) &&
	( sp.cause() == Reopt::SCRATCH_BY_EVENT ) );
 // with NoObservers the graphs keep their size and give no subject
 static_assert( sizeof( ListGraph< long long > ) ==
		sizeof( ListGraph< long long , std::monostate , Static<> > ) );
 static_assert( std::is_empty_v< mod::Observed< ListGraph< long long > > > );
 static_assert( ! mod::invertible< NodeInserted > &&
		mod::invertible< EdgeInserted< long long > > );
 }

/*--------------------------------------------------------------------------*/
/*---------------------------- THE OBSERVERS -------------------------------*/
/*--------------------------------------------------------------------------*/

ADS_TEST( "reopt-shortest-paths" )
{
 // one node
 {
  LG g( 1 );
  ShortestPathsObserver< LG > sp( g , 0 );
  Observable< LG , ShortestPathsObserver< LG > > og( g , sp );
  CHECK( ( sp.distance( 0 ) == 0 ) && ( sp.outcome() == Reopt::SCRATCH ) );
  sp.solve();
  CHECK( sp.outcome() == Reopt::SCRATCH );  // nothing to do
  }
 // the boundaries of the reduced costs: d = ( 0 , 2 , 5 )
 LG g( 3 );
 g.insertEdge( 0 , 1 , 2 );
 g.insertEdge( 1 , 2 , 3 );
 g.insertEdge( 0 , 2 , 9 );
 ShortestPathsObserver< LG > sp( g , 0 );
 sp.setRecomputeRatio( 10 );
 Observable< LG , ShortestPathsObserver< LG > > og( g , sp );
 CHECK( sp.distance( 2 ) == 5 );
 og.setWeight( 0 , 2 , 5 );  // reduced cost 0: still optimal
 CHECK( ( sp.distance( 2 ) == 5 ) && ( sp.outcome() == Reopt::CERTIFIED ) );
 og.setWeight( 0 , 2 , 4 );  // one below: repaired
 CHECK( ( sp.distance( 2 ) == 4 ) && ( sp.outcome() == Reopt::WARM ) );
 og.setWeight( 1 , 2 , 1 );  // off the tree, lower: repaired
 CHECK( ( sp.distance( 2 ) == 3 ) && ( sp.outcome() == Reopt::WARM ) );
 og.setWeight( 0 , 1 , 0 );  // a tree edge lower, to zero
 CHECK( ( sp.distance( 2 ) == 1 ) && ( sp.outcome() == Reopt::WARM ) );
 og.setWeight( 0 , 2 , 7 );  // off the tree, higher
 sp.solve();
 CHECK( sp.outcome() == Reopt::CERTIFIED );
 og.setWeight( 1 , 2 , 6 );  // a tree edge higher: repaired
 CHECK( ( sp.distance( 2 ) == 6 ) && ( sp.outcome() == Reopt::WARM ) );
 og.deleteEdge( 0 , 1 );  // most of the tree lost
 CHECK( ( sp.distance( 1 ) == infinity< long long >() ) &&
	( sp.outcome() == Reopt::SCRATCH ) );
 const int x = og.insertNode();  // a new node, unreachable
 CHECK( ( sp.distance( x ) == infinity< long long >() ) &&
	( sp.outcome() == Reopt::CERTIFIED ) );
 og.insertEdge( x , 0 , 1 );  // from an unreached node
 sp.solve();
 CHECK( sp.outcome() == Reopt::CERTIFIED );
 og.deleteNode( x );
 sp.solve();
 CHECK( sp.outcome() == Reopt::CERTIFIED );
 // negative weights, no negative cycle, then a negative cycle closed
 {
  LG h( 3 );
  h.insertEdge( 0 , 1 , 4 );
  h.insertEdge( 1 , 2 , -2 );
  ShortestPathsObserver< LG > q( h , 0 , Frontier::QUEUE );
  q.setRecomputeRatio( 10 );
  Observable< LG > oh( h );
  oh.attach( q );
  CHECK( q.distance( 2 ) == 2 );
  oh.insertEdge( 2 , 1 , 1 );  // the cycle 1 2 1 weighs -1
  CHECK( q.tree().negativeCycle && ( q.outcome() == Reopt::SCRATCH ) );
  oh.deleteEdge( 2 , 1 );
  CHECK( ! q.tree().negativeCycle && ( q.distance( 2 ) == 2 ) );
  }
 // a random sequence of events against Johnson from scratch, oriented and
 // not, with batches
 for( bool directed : { true , false } ) {
  std::mt19937 rng( directed ? 7 : 8 );
  LG h( 30 , directed );
  ShortestPathsObserver< LG > q( h , 0 );
  q.setRecomputeRatio( 0.5 );
  Observable< LG , ShortestPathsObserver< LG > > oh( h , q );
  long long seen[ 3 ] = { 0 , 0 , 0 };
  for( int step = 0 ; step < ADS::test::scaled( 3000 , 3000 / 5 ) ; ++step ) {
   const auto V = h.V();
   const int u = V[ rng() % V.size() ] , v = V[ rng() % V.size() ];
   const int k = int( rng() % 10 );
   auto b = oh.batch();
   if( ( k < 5 ) && ( u != v ) )
    oh.insertEdge( u , v , static_cast< long long >( rng() % 20 ) );
   else if( ( k < 8 ) && ( u != v ) )
    oh.deleteEdge( u , v );
   else if( k == 8 )
    oh.insertNode();
   else if( ( k == 9 ) && ( u != 0 ) && ( h.n() > 20 ) )
    oh.deleteNode( u );
   if( rng() % 3 == 0 ) {
    b.close();
    q.solve();
    ++seen[ q.outcome() ];
    const auto R = shortestPaths( h , 0 , Frontier::HEAP );
    for( int x : h.V() )
     CHECK( q.distance( x ) == R.d[ x ] );
    }
   }
  CHECK( ( seen[ 0 ] > 0 ) && ( seen[ 1 ] > 0 ) && ( seen[ 2 ] > 0 ) );
  }
 }

ADS_TEST( "reopt-shortest-paths-increase" )
{
 // the increases repaired: a tie that keeps the distance, a subtree that
 // moves, a node cut off, an oriented graph whose entering arcs are built
 // at the first increase, after nodes and arcs already inserted
 {
  LG g( 5 );
  g.insertEdge( 0 , 1 , 1 );
  g.insertEdge( 1 , 2 , 1 );
  g.insertEdge( 2 , 3 , 1 );
  g.insertEdge( 0 , 2 , 2 );  // a tie with 0 1 2
  g.insertEdge( 0 , 4 , 9 );
  ShortestPathsObserver< LG > sp( g , 0 );
  sp.setRecomputeRatio( 10 );
  Observable< LG , ShortestPathsObserver< LG > > og( g , sp );
  CHECK( sp.distance( 3 ) == 3 );
  const int x = og.insertNode();  // the arcs to it before the
  og.insertEdge( 4 , x , 1 );       // entering arcs are built
  CHECK( ( sp.distance( x ) == 10 ) && ( sp.outcome() == Reopt::WARM ) );
  const int p2 = sp.tree().T[ 2 ];
  og.setWeight( p2 , 2 , 5 );  // its tree arc up: the tie holds
  CHECK( ( sp.distance( 2 ) == 2 ) && ( sp.distance( 3 ) == 3 ) &&
	 ( sp.outcome() == Reopt::WARM ) );
  og.deleteEdge( sp.tree().T[ 2 ] , 2 );  // the other one gone too
  CHECK( ( sp.distance( 2 ) == ( p2 == 1 ? 6 : 5 ) ) &&
	 ( sp.outcome() == Reopt::WARM ) );
  og.setWeight( 0 , 4 , 3 );  // a decrease, then an increase
  CHECK( ( sp.distance( x ) == 4 ) && ( sp.outcome() == Reopt::WARM ) );
  og.deleteEdge( 4 , x );  // x cut off
  CHECK( ( sp.distance( x ) == infinity< long long >() ) &&
	 ( sp.outcome() == Reopt::WARM ) );
  og.insertEdge( 3 , x , 0 );  // back, by a zero weight
  CHECK( sp.distance( x ) == sp.distance( 3 ) );
  og.deleteNode( 3 );  // a node with a subtree deleted
  CHECK( sp.distance( x ) == infinity< long long >() );
  }
 // a raise and a decrease in one batch, on an unoriented graph, and a
 // raise of an arc off the tree, harmless
 {
  LG g( 4 , false );
  g.insertEdge( 0 , 1 , 1 );
  g.insertEdge( 1 , 2 , 1 );
  g.insertEdge( 2 , 3 , 1 );
  g.insertEdge( 0 , 3 , 5 );
  ShortestPathsObserver< LG > sp( g , 0 );
  sp.setRecomputeRatio( 10 );
  Observable< LG , ShortestPathsObserver< LG > > og( g , sp );
  CHECK( sp.distance( 3 ) == 3 );
  og.setWeight( 0 , 3 , 6 );
  CHECK( ( sp.distance( 3 ) == 3 ) && ( sp.outcome() == Reopt::CERTIFIED ) );
  {
   auto b = og.batch();
   og.setWeight( 2 , 3 , 10 );  // 3 lost, then reached from 0
   og.setWeight( 0 , 3 , 2 );
   }
  CHECK( ( sp.distance( 3 ) == 2 ) && ( sp.distance( 2 ) == 2 ) &&
	 ( sp.outcome() == Reopt::WARM ) );
  }
 // negative weights, a raise repaired by the prototype
 {
  LG g( 4 );
  g.insertEdge( 0 , 1 , 5 );
  g.insertEdge( 1 , 2 , -3 );
  g.insertEdge( 0 , 2 , 4 );
  g.insertEdge( 2 , 3 , -1 );
  ShortestPathsObserver< LG > sp( g , 0 , Frontier::QUEUE );
  sp.setRecomputeRatio( 10 );
  Observable< LG , ShortestPathsObserver< LG > > og( g , sp );
  CHECK( sp.distance( 3 ) == 1 );
  og.setWeight( 1 , 2 , 0 );
  CHECK( ( sp.distance( 3 ) == 3 ) && ( sp.outcome() == Reopt::WARM ) );
  }
 // the weights of a static graph raised and lowered, many ties
 {
  std::vector< std::tuple< int , int , long long > > E;
  std::mt19937 rng( 5 );
  const int n = 200;
  for( int i = 0 ; i < 4 * n ; ++i ) {
   const int u = int( rng() % n ) , v = int( rng() % n );
   if( u != v )
    E.emplace_back( u , v , static_cast< long long >( rng() % 3 ) );
   }
  ArrayGraph< long long > g( n , E );
  ShortestPathsObserver< ArrayGraph< long long > > sp( g , 0 );
  sp.setRecomputeRatio( 1 );
  Observable< ArrayGraph< long long > ,
	      ShortestPathsObserver< ArrayGraph< long long > > >
    og( g , sp );
  long long seen[ 3 ] = { 0 , 0 , 0 };
  for( int step = 0 ; step < ADS::test::scaled( 2000 , 2000 / 5 ) ; ++step ) {
   const auto & [ u , v , w ] = E[ rng() % E.size() ];
   ( void )w;
   og.setWeight( u , v , static_cast< long long >( rng() % 4 ) );
   sp.solve();
   ++seen[ sp.outcome() ];
   const auto R = shortestPaths( g , 0 , Frontier::HEAP );
   for( int y = 0 ; y < n ; ++y )
    CHECK( sp.distance( y ) == R.d[ y ] );
   }
  CHECK( ( seen[ 1 ] > 0 ) && ( seen[ 2 ] > 0 ) );
  }
 }

/// the shortest paths kept by a ShortestPathsObserver on weights `Wt`
/// against Bellman-Ford-Moore from scratch, on a random graph with small
/// costs (many ties and zero weights) and random batches of changes of
/// its arcs; with `negative`, oriented and the costs reduced by random
/// potentials, \f$ c( u , v ) + p( u ) - p( v ) \f$, so that many weights
/// are negative and no cycle is; with `partial`, the repairs stopped by
/// `distance( t )`, checked on \f$ t \f$, and the whole tree at times;
/// with `big`, 2000 nodes more and arcs from the root of weight 0 among
/// the changes, whose repairs hold large queues
template< class Wt >
void spCrossCheck( unsigned seed , bool directed , bool negative ,
		   bool partial ,
		   bool big = false )
{
 using G = ListGraph< Wt >;
 std::mt19937 rng( seed );
 const int n = ( big ? 2000 : 8 ) + int( rng() % 40 );
 std::vector< int > p( std::size_t( n ) , 0 );
 for( int & x : p )
  x = negative ? int( rng() % 6 ) : 0;
 auto cost = [ & ]( int u , int v ) {
  return( Wt( int( rng() % 3 ) + p[ u ] - p[ v ] ) );
  };
 G g( n , directed );
 for( int i = 0 ; i < 3 * n ; ++i ) {
  const int u = int( rng() % n ) , v = int( rng() % n );
  if( u != v )
   g.insertEdge( u , v , cost( u , v ) );
  }
 ShortestPathsObserver< G > sp( g , 0 ,
				negative ? Frontier::QUEUE : Frontier::HEAP );
 sp.setRecomputeRatio( 0.5 );
 sp.setPartialRepair( partial );
 Observable< G , ShortestPathsObserver< G > > og( g , sp );
 for( int step = 0 ; step < 40 ; ++step ) {
  {
   auto b = og.batch();
   const int k = 1 + int( rng() % 6 );
   for( int i = 0 ; i < k ; ++i ) {
    const int u = int( rng() % n ) , v = int( rng() % n );
    if( u == v )
     continue;
    if( big && ( rng() % 8 == 0 ) && ( v != 0 ) )
     og.insertEdge( 0 , v , Wt( p[ 0 ] - p[ v ] ) );
    else if( rng() % 4 == 0 )
     og.deleteEdge( u , v );
    else
     og.insertEdge( u , v , cost( u , v ) );  // or its weight changed
    }
   }
  const auto R = shortestPaths( g , 0 , Frontier::QUEUE );
  CHECK( ! R.negativeCycle );
  if( partial && ( rng() % 3 != 0 ) ) {
   const int t = int( rng() % n );
   CHECK( sp.distance( t ) == R.d[ t ] );
   }
  else {
   CHECK( isShortestPathTree( g , 0 , sp.tree() ) );
   for( int x = 0 ; x < n ; ++x )
    CHECK( sp.distance( x ) == R.d[ x ] );
   }
  }
 CHECK( isShortestPathTree( g , 0 , sp.tree() ) );
 }

ADS_TEST( "reopt-shortest-paths-ties" )
{
 // a grid of unit costs, the arc of the root to its child of the larger
 // subtree raised: the subtree, at least half of the other nodes, keeps
 // its distances by the ties but for the line of the child, so that the
 // repair counts only the nodes whose distance grows, not the subtree
 {
  const int k = 20 , n = k * k;
  LG g( n );
  for( int i = 0 ; i < k ; ++i )
   for( int j = 0 ; j < k ; ++j ) {
    const int u = i * k + j;
    if( j + 1 < k ) {
     g.insertEdge( u , u + 1 , 1 );
     g.insertEdge( u + 1 , u , 1 );
     }
    if( i + 1 < k ) {
     g.insertEdge( u , u + k , 1 );
     g.insertEdge( u + k , u , 1 );
     }
    }
  ShortestPathsObserver< LG > sp( g , 0 );
  Observable< LG , ShortestPathsObserver< LG > > og( g , sp );
  const auto T0 = sp.tree();
  auto under = [ & ]( int b ) {  // the nodes of the subtree under b
   int c = 0;
   for( int x = 0 ; x < n ; ++x ) {
    int y = x;
    while( ( y != NIL ) && ( y != b ) )
     y = T0.T[ y ];
    c += ( y == b );
    }
   return( c );
   };
  const int b = under( 1 ) >= under( k ) ? 1 : k;
  const int A = under( b );
  CHECK( 2 * A >= n - 1 );
  og.setWeight( 0 , b , 2 );
  sp.solve();
  const auto R = shortestPaths( g , 0 , Frontier::HEAP );
  int lost = 0;  // the nodes whose distance grows, the line of b
  for( int x = 0 ; x < n ; ++x ) {
   CHECK( sp.distance( x ) == R.d[ x ] );
   lost += ( R.d[ x ] != T0.d[ x ] );
   }
  CHECK( ( lost == k - 1 ) && ( sp.cause() == Reopt::WARM ) );
  CHECK( sp.work() <= 2.0 * lost );  // A* and its extractions, not A
  CHECK( isShortestPathTree( g , 0 , sp.tree() ) );
  // all the subtree lost: the root cut off from the grid but for b
  {
   auto B = og.batch();
   og.deleteEdge( 0 , b == 1 ? k : 1 );
   og.setWeight( 0 , b , 1000 );
   }
  CHECK( ( sp.distance( n - 1 ) == 1000 + 2 * ( k - 1 ) - 1 ) &&
	 ( sp.cause() == Reopt::SCRATCH_BY_ABORT ) );
  }
 // a cycle of zero weights in the subtree, tight on itself but not from
 // out of it: lost, not kept
 {
  LG g( 4 );
  g.insertEdge( 0 , 1 , 1 );
  g.insertEdge( 1 , 2 , 0 );
  g.insertEdge( 2 , 3 , 0 );
  g.insertEdge( 3 , 2 , 0 );
  g.insertEdge( 0 , 3 , 5 );
  ShortestPathsObserver< LG > sp( g , 0 );
  sp.setRecomputeRatio( 10 );
  sp.policy().alpha = 10;  // never abandoned
  Observable< LG , ShortestPathsObserver< LG > > og( g , sp );
  CHECK( ( sp.distance( 2 ) == 1 ) && ( sp.distance( 3 ) == 1 ) );
  og.setWeight( 0 , 1 , 10 );
  CHECK( ( sp.distance( 1 ) == 10 ) && ( sp.distance( 2 ) == 5 ) &&
	 ( sp.distance( 3 ) == 5 ) && ( sp.cause() == Reopt::WARM ) );
  CHECK( isShortestPathTree( g , 0 , sp.tree() ) );
  og.setWeight( 0 , 1 , 5 );  // a tie with ( 0 , 3 ): 2 and 3 keep 5
  CHECK( ( sp.distance( 2 ) == 5 ) && ( sp.distance( 3 ) == 5 ) );
  og.setWeight( 0 , 3 , 6 );  // 3 and 2 kept through 1
  CHECK( ( sp.distance( 2 ) == 5 ) && ( sp.distance( 3 ) == 5 ) &&
	 ( sp.cause() == Reopt::WARM ) && ( sp.work() == 0 ) );
  CHECK( isShortestPathTree( g , 0 , sp.tree() ) );
  }
 // negative weights: a raise whose subtree keeps its distances through a
 // negative arc, and one that loses them
 {
  LG g( 4 );
  g.insertEdge( 0 , 1 , 2 );
  g.insertEdge( 0 , 2 , 5 );
  g.insertEdge( 2 , 1 , -3 );
  g.insertEdge( 1 , 3 , 1 );
  ShortestPathsObserver< LG > sp( g , 0 , Frontier::QUEUE );
  sp.setRecomputeRatio( 10 );
  Observable< LG , ShortestPathsObserver< LG > > og( g , sp );
  CHECK( ( sp.distance( 1 ) == 2 ) && ( sp.distance( 3 ) == 3 ) );
  og.setWeight( 0 , 1 , 4 );  // 1 kept by 5 - 3
  CHECK( ( sp.distance( 1 ) == 2 ) && ( sp.distance( 3 ) == 3 ) &&
	 ( sp.cause() == Reopt::WARM ) && ( sp.work() == 0 ) );
  og.setWeight( 2 , 1 , -1 );  // now lost: 4 through ( 0 , 1 ) or 2 - 1
  CHECK( ( sp.distance( 1 ) == 4 ) && ( sp.distance( 3 ) == 5 ) );
  CHECK( isShortestPathTree( g , 0 , sp.tree() ) );
  }
 // the repairs against Bellman-Ford-Moore from scratch, on many seeds:
 // oriented and not, integer weights and floating ones,
 // negative weights, partial repairs
 const unsigned S = ADS::test::scaled( 150u , 30u );
 for( unsigned s = 1 ; s <= S ; ++s ) {
  spCrossCheck< long long >( s , true , false , false );
  spCrossCheck< long long >( s , false , false , false );
  spCrossCheck< long long >( s , true , true , false );
  spCrossCheck< long long >( s , true , false , true );
  spCrossCheck< long long >( s , false , false , true );
  spCrossCheck< long long >( s , true , true , true );
  spCrossCheck< double >( s , true , false , false );
  spCrossCheck< double >( s , true , false , true );
  spCrossCheck< int >( s , false , false , false );
  if( s % 10 == 0 ) {
   spCrossCheck< long long >( s , true , false , false , true );
   spCrossCheck< long long >( s , false , false , true , true );
   spCrossCheck< long long >( s , true , true , false , true );
   }
  }
 }

ADS_TEST( "reopt-shortest-paths-partial" )
{
 // a chain 0 1 ... 9 of weights 5 and the arc ( 0 , 9 ) of 100: the
 // first arc lowered, the distance of 2 asked, then that of 9, then an
 // event while a repair is stopped
 LG g( 10 );
 for( int u = 0 ; u + 1 < 10 ; ++u )
  g.insertEdge( u , u + 1 , 5 );
 g.insertEdge( 0 , 9 , 100 );
 ShortestPathsObserver< LG > sp( g , 0 );
 sp.setRecomputeRatio( 10 );
 CHECK( ! sp.partialRepair() );
 sp.setPartialRepair( true );
 CHECK( sp.partialRepair() );
 Observable< LG , ShortestPathsObserver< LG > > og( g , sp );
 CHECK( sp.distance( 9 ) == 45 );
 og.setWeight( 0 , 1 , 1 );
 CHECK( ( sp.distance( 2 ) == 6 ) && ( sp.cause() == Reopt::PARTIAL ) &&
	( sp.outcome() == Reopt::WARM ) );
 const double w = sp.work();
 CHECK( w < 9 );                   // not all the chain yet
 CHECK( sp.distance( 5 ) == 21 );  // more of the same repair
 CHECK( sp.work() > w );
 CHECK( sp.distance( 2 ) == 6 );  // final already
 og.setWeight( 6 , 7 , 50 );        // while the repair is stopped
 CHECK( sp.distance( 6 ) == 26 );
 CHECK( sp.distance( 9 ) == 86 );  // 76 , 81 , 86 along the chain
 const auto R = shortestPaths( g , 0 , Frontier::HEAP );
 CHECK( isShortestPathTree( g , 0 , sp.tree() ) );  // the whole repair
 for( int x = 0 ; x < 10 ; ++x )
  CHECK( sp.distance( x ) == R.d[ x ] );
 CHECK( R.d[ 9 ] == 86 );
 CHECK( sp.byCause( Reopt::PARTIAL ) >= 1 );
 // negative weights: no partial repair, the distances all final
 og.insertEdge( 0 , 5 , -100 );
 CHECK( ( sp.distance( 1 ) == 1 ) && ( sp.cause() != Reopt::PARTIAL ) );
 CHECK( sp.distance( 9 ) == shortestPaths( g , 0 , Frontier::QUEUE ).d[ 9 ] );
 // Rebuilt while a repair is stopped: from scratch
 og.deleteEdge( 0 , 5 );
 og.setWeight( 0 , 1 , 2 );
 CHECK( sp.distance( 1 ) == 2 );
 og.setWeight( 0 , 1 , 1 );
 CHECK( ( sp.distance( 2 ) == 6 ) && ( sp.cause() == Reopt::PARTIAL ) );
 sp.on( mod::Rebuilt{} );
 CHECK( ( sp.distance( 9 ) == shortestPaths( g , 0 ,
					     Frontier::HEAP ).d[ 9 ] ) &&
	( sp.cause() == Reopt::SCRATCH_BY_EVENT ) );
 // partial repairs turned off while a repair is stopped: its queue is
 // the start of the next repair, which is whole
 og.setWeight( 0 , 1 , 0 );
 CHECK( ( sp.distance( 2 ) == 5 ) && ( sp.cause() == Reopt::PARTIAL ) );
 sp.setPartialRepair( false );
 og.setWeight( 8 , 9 , 4 );
 sp.solve();
 CHECK( sp.cause() != Reopt::PARTIAL );
 const auto R2 = shortestPaths( g , 0 , Frontier::HEAP );
 CHECK( isShortestPathTree( g , 0 , sp.tree() ) );
 for( int x = 0 ; x < 10 ; ++x )
  CHECK( sp.tree().d[ x ] == R2.d[ x ] );
 }

ADS_TEST( "reopt-spanning-forest" )
{
 CHECK_THROWS( SpanningForestObserver< LG >( LG( 2 , true ) ) ,
	       contract_violation );
 // the empty graph and a single node
 {
  LG g( 0 , false );
  SpanningForestObserver< LG > f( g );
  CHECK( f.forest().empty() && ( f.weight() == 0 ) );
  Observable< LG , SpanningForestObserver< LG > > og( g , f );
  og.insertNode();
  CHECK( f.forest().empty() );
  }
 // a path 0 - 1 - 2 of weights 2 and 5, the edge [ 0 , 2 ] of weight 7,
 // and the node 3 apart
 LG g( 4 , false );
 g.insertEdge( 0 , 1 , 2 );
 g.insertEdge( 1 , 2 , 5 );
 g.insertEdge( 0 , 2 , 7 );
 SpanningForestObserver< LG > f( g );
 f.setRecomputeRatio( 10 );
 Observable< LG , SpanningForestObserver< LG > > og( g , f );
 CHECK( f.weight() == 7 );
 og.setWeight( 0 , 2 , 5 );  // as the maximum of its path
 CHECK( ( f.weight() == 7 ) && ( f.outcome() == Reopt::CERTIFIED ) );
 og.setWeight( 0 , 2 , 4 );  // below it: swapped in
 CHECK( ( f.weight() == 6 ) && ( f.outcome() == Reopt::WARM ) &&
	f.inForest( 2 , 0 ) && ! f.inForest( 1 , 2 ) );
 og.setWeight( 0 , 2 , 5 );       // a tree edge up to its
 CHECK( ( f.weight() == 7 ) &&  // replacement: kept
	( f.outcome() == Reopt::CERTIFIED ) && f.inForest( 0 , 2 ) );
 og.setWeight( 0 , 2 , 6 );  // beyond it: swapped out
 CHECK( ( f.weight() == 7 ) && ( f.outcome() == Reopt::WARM ) &&
	f.inForest( 1 , 2 ) );
 og.setWeight( 1 , 2 , -1 );  // a tree edge lower, negative
 CHECK( ( f.weight() == 1 ) && ( f.outcome() == Reopt::CERTIFIED ) );
 og.insertEdge( 2 , 3 , 0 );  // joins the node apart
 CHECK( ( f.weight() == 1 ) && ( f.outcome() == Reopt::WARM ) );
 og.deleteEdge( 2 , 3 );  // no replacement: it splits
 CHECK( ( f.weight() == 1 ) && ( f.outcome() == Reopt::CERTIFIED ) &&
	( f.forest().size() == 2 ) );
 og.deleteEdge( 0 , 1 );  // replaced by [ 0 , 2 ]
 CHECK( ( f.weight() == 5 ) && ( f.outcome() == Reopt::WARM ) );
 {
  auto b = og.batch();       // two edges of F up and one
  og.setWeight( 0 , 2 , 50 );  // inserted, one at a time
  og.setWeight( 1 , 2 , 50 );
  og.insertEdge( 0 , 1 , 1 );
  }
 CHECK( ( f.weight() == 51 ) && ( f.outcome() == Reopt::WARM ) );
 og.setWeight( 1 , 2 , 50 );  // the same weight: no event
 og.setWeight( 0 , 1 , 50 );  // a tie with [ 0 , 2 ]: kept
 CHECK( ( f.weight() == 100 ) && ( f.outcome() == Reopt::CERTIFIED ) &&
	f.inForest( 0 , 1 ) );
 {
  auto b = og.batch();    // a tree edge deleted and
  og.deleteEdge( 0 , 1 );  // inserted again lighter
  og.insertEdge( 0 , 1 , 3 );
  }
 CHECK( ( f.weight() == 53 ) && f.inForest( 0 , 1 ) );
 const int y = og.insertNode();  // a new node, joined at once
 og.insertEdge( y , 3 , 7 );
 og.insertEdge( y , 0 , 9 );
 CHECK( ( f.weight() == 69 ) && ( f.outcome() == Reopt::WARM ) &&
	( f.forest().size() == 4 ) );
 og.deleteNode( 0 );  // its edges and its node out
 CHECK( ( f.forest().size() == 2 ) && ( f.weight() == 57 ) );
 // random sequences against Kruskal, with ties, batches and nodes
 for( unsigned seed : { 1u , 2u , 3u } ) {
  std::mt19937 rng( seed );
  LG h( 25 , false );
  SpanningForestObserver< LG > q( h );
  q.setRecomputeRatio( seed == 3 ? 0 : 0.5 );  // 0: always scratch
  Observable< LG > oh( h );
  oh.attach( q );
  long long seen[ 3 ] = { 0 , 0 , 0 };
  for( int step = 0 ; step < ADS::test::scaled( 1500 , 1500 / 5 ) ; ++step ) {
   const auto V = h.V();
   const int u = V[ rng() % V.size() ] , v = V[ rng() % V.size() ];
   const int k = int( rng() % 12 );
   auto b = oh.batch();
   const int many = rng() % 4 == 0 ? 3 : 1;
   for( int j = 0 ; j < many ; ++j ) {
    if( ( k < 6 ) && ( u != v ) )
     oh.insertEdge( u , v , static_cast< long long >( rng() % 10 ) - 2 );
    else if( ( k < 10 ) && ( u != v ) )
     oh.deleteEdge( u , v );
    else if( k == 10 )
     oh.insertNode();
    else if( ( k == 11 ) && ( h.n() > 15 ) ) {
     oh.deleteNode( u );
     break;
     }
    }
   b.close();
   if( rng() % 2 == 0 ) {
    q.solve();
    ++seen[ q.outcome() ];
    const auto K = kruskal( h );
    CHECK( ( q.weight() == total( K ) ) && ( q.forest().size() == K.size() ) );
    }
   }
  if( seed == 3 )
   CHECK( ( seen[ 1 ] == 0 ) && ( seen[ 0 ] > 0 ) );
  else
   CHECK( ( seen[ 0 ] > 0 ) && ( seen[ 1 ] > 0 ) && ( seen[ 2 ] > 0 ) );
  }
 // batches of many cuts, after single changes that teach the observer
 // the cost of a replacement: the cuts joined again all together, then
 // the cycles of the edges lowered, against Kruskal
 {
  std::mt19937 rng( 9 );
  const int n = 300;
  LG h( n , false );
  std::vector< std::pair< int , int > > E;
  for( int i = 0 ; i < 4 * n ; ++i ) {
   const int u = int( rng() % n ) , v = int( rng() % n );
   if( ( u != v ) && ! h.hasEdge( u , v ) ) {
    h.insertEdge( u , v , static_cast< long long >( rng() % 1000 ) );
    E.emplace_back( u , v );
    }
   }
  SpanningForestObserver< LG > q( h );
  q.setRecomputeRatio( 1 );
  Observable< LG > oh( h );
  oh.attach( q );
  for( int step = 0 ; step < ADS::test::scaled( 300 , 60 ) ; ++step ) {
   const auto [ u , v ] = E[ rng() % E.size() ];
   oh.setWeight( u , v , static_cast< long long >( rng() % 1000 ) );
   q.solve();
   }
  for( int round = 0 ; round < ADS::test::scaled( 30 , 6 ) ; ++round ) {
   {
    auto b = oh.batch();
    for( int j = 0 ; j < 60 ; ++j ) {
     const auto [ u , v ] = E[ rng() % E.size() ];
     const int k = int( rng() % 4 );
     if( ! h.hasEdge( u , v ) )
      oh.insertEdge( u , v , static_cast< long long >( rng() % 1000 ) );
     else if( k == 0 )
      oh.deleteEdge( u , v );
     else if( k == 1 )
      oh.setWeight( u , v , 2000 + static_cast< long long >( rng() % 100 ) );
     else
      oh.setWeight( u , v , static_cast< long long >( rng() % 1000 ) );
     }
    }
   const auto K = kruskal( h );
   CHECK( ( q.weight() == total( K ) ) && ( q.forest().size() == K.size() ) );
   }
  }
 // a larger graph, beyond the audits, one change at a time against
 // Kruskal: the link-cut tree on deep forests and the replacements found
 // from the smaller side
 {
  std::mt19937 rng( 4 );
  const int n = 400;
  LG h( n , false );
  for( int i = 0 ; i < 3 * n ; ++i ) {
   const int u = int( rng() % n ) , v = int( rng() % n );
   if( u != v )
    h.insertEdge( u , v , static_cast< long long >( rng() % 1000 ) );
   }
  SpanningForestObserver< LG > q( h );
  Observable< LG > oh( h );
  oh.attach( q );
  long long seen[ 3 ] = { 0 , 0 , 0 };
  for( int step = 0 ; step < ADS::test::scaled( 4000 , 800 ) ; ++step ) {
   const int u = int( rng() % n ) , v = int( rng() % n );
   if( u == v )
    continue;
   if( rng() % 4 )
    oh.insertEdge( u , v , static_cast< long long >( rng() % 1000 ) );
   else
    oh.deleteEdge( u , v );
   q.solve();
   ++seen[ q.outcome() ];
   if( step % 40 == 0 ) {
    const auto K = kruskal( h );
    CHECK( ( q.weight() == total( K ) ) && ( q.forest().size() == K.size() ) );
    }
   }
  CHECK( ( seen[ 1 ] > 0 ) && ( seen[ 2 ] > 0 ) );
  }
 }

ADS_TEST( "reopt-max-flow" )
{
 // s = 0, t = 3; 0 -> 1 -> 3 of capacities 4 and 2, 0 -> 2 -> 3 of 1, 5
 LG g( 4 );
 g.insertEdge( 0 , 1 , 4 );
 g.insertEdge( 1 , 3 , 2 );
 g.insertEdge( 0 , 2 , 1 );
 g.insertEdge( 2 , 3 , 5 );
 MaxFlowObserver< LG > mf( g , 0 , 3 );
 mf.setRecomputeRatio( 10 );
 Observable< LG , MaxFlowObserver< LG > > og( g , mf );
 CHECK( mf.value() == 3 );
 og.setWeight( 0 , 1 , 2 );  // down to its flow: kept
 CHECK( ( mf.value() == 3 ) && ( mf.outcome() == Reopt::CERTIFIED ) );
 og.setWeight( 2 , 3 , 1 );  // down to its flow, 1
 CHECK( ( mf.value() == 3 ) && ( mf.outcome() == Reopt::CERTIFIED ) );
 og.setWeight( 1 , 3 , 1 );  // below its flow: rerouted
 CHECK( ( mf.value() == 2 ) && ( mf.outcome() == Reopt::WARM ) );
 const auto S = mf.minCut();
 og.setWeight( 1 , 3 , 9 );  // a cut arc up: augmented
 CHECK( ( mf.value() == 3 ) && ( mf.outcome() == Reopt::WARM ) );
 og.insertEdge( 3 , 0 , 7 );  // from the sink: kept
 CHECK( ( mf.value() == 3 ) && ( mf.outcome() == Reopt::CERTIFIED ) );
 og.setWeight( 3 , 0 , 0 );  // a zero capacity
 og.deleteEdge( 3 , 0 );
 CHECK( ( mf.value() == 3 ) && ( mf.outcome() == Reopt::CERTIFIED ) );
 const int x = og.insertNode();  // a new path through x
 og.insertEdge( 0 , x , 5 );
 og.insertEdge( x , 3 , 5 );
 CHECK( ( mf.value() == 8 ) && ( mf.outcome() == Reopt::WARM ) );
 ( void )S;
 og.insertEdge( 0 , 1 ,
		-1 );  // a negative capacity, seen
 CHECK_THROWS( mf.solve() , std::invalid_argument );  // at the query
 // the two-sided test: an arc out of S into a node that does not reach
 // t keeps the flow, and grows S, so that the arc that then joins it to
 // t is a repair
 {
  LG h( 4 );
  h.insertEdge( 0 , 1 , 5 );
  h.insertEdge( 1 , 3 , 2 );
  MaxFlowObserver< LG > q( h , 0 , 3 );
  q.setRecomputeRatio( 10 );
  Observable< LG , MaxFlowObserver< LG > > oh( h , q );
  CHECK( q.value() == 2 );
  oh.insertEdge( 1 , 2 , 4 );  // into the middle
  CHECK( ( q.value() == 2 ) && ( q.outcome() == Reopt::CERTIFIED ) &&
	 q.minCut()[ 2 ] );
  oh.insertEdge( 2 , 3 , 1 );  // from S, grown, into T
  CHECK( ( q.value() == 3 ) && ( q.outcome() == Reopt::WARM ) );
  oh.insertEdge( 3 , 2 , 6 );  // out of t, into S: harmless
  CHECK( ( q.value() == 3 ) && ( q.outcome() == Reopt::CERTIFIED ) );
  }
 // a graph with no path from s to t
 {
  LG h( 2 );
  MaxFlowObserver< LG > q( h , 0 , 1 );
  CHECK( ( q.value() == 0 ) && q.minCut()[ 0 ] && ! q.minCut()[ 1 ] );
  CHECK_THROWS( MaxFlowObserver< LG >( h , 0 , 0 ) , contract_violation );
  }
 // random sequences against a network from scratch, oriented and not,
 // by the augmenting paths and by the push-relabel
 for( Augment how : { Augment::DINIC , Augment::PUSH_RELABEL } )
  for( bool directed : { true , false } ) {
   std::mt19937 rng( directed ? 11 : 12 );
   const int n = 12;
   LG h( n , directed );
   MaxFlowObserver< LG > q( h , 0 , n - 1 , how );
   q.setRecomputeRatio( 0.5 );
   Observable< LG , MaxFlowObserver< LG > > oh( h , q );
   long long seen[ 3 ] = { 0 , 0 , 0 };
   for( int step = 0 ; step < ADS::test::scaled( 3000 , 3000 / 5 ) ; ++step ) {
    const int u = int( rng() % n ) , v = int( rng() % n );
    if( u == v )
     continue;
    if( rng() % 3 )
     oh.insertEdge( u , v , static_cast< long long >( rng() % 10 ) );
    else
     oh.deleteEdge( u , v );
    if( rng() % 2 ) {
     q.solve();
     ++seen[ q.outcome() ];
     CHECK( q.value() == freshFlow( h , 0 , n - 1 ) );
     }
    }
   CHECK( ( seen[ 0 ] > 0 ) && ( seen[ 1 ] > 0 ) && ( seen[ 2 ] > 0 ) );
   }
 }

ADS_TEST( "max-flow-warm" )
{
 // the net flow into each node of N
 auto net = []( const FlowNetwork & N ,
		const std::vector< std::tuple< int , int , int > > & id ) {
  std::vector< long long > x( std::size_t( N.n() ) , 0 );
  for( const auto & [ u , v , e ] : id ) {
   x[ v ] += N.flow( e );
   x[ u ] -= N.flow( e );
   }
  return( x );
  };
 // the push-relabel on the boundaries: no arc, t unreachable, a loop,
 // capacities near the largest long long / 4, a chain of 3000 nodes
 {
  FlowNetwork N( 2 );
  CHECK( N.maxFlow( 0 , 1 , Augment::PUSH_RELABEL ) == 0 );
  const int e = N.addEdge( 1 , 0 , 5 );  // only away from t
  N.addEdge( 0 , 0 , 7 );
  CHECK( ( N.maxFlow( 0 , 1 , Augment::PUSH_RELABEL ) == 0 ) &&
	 ( N.flow( e ) == 0 ) );
  const long long big = std::numeric_limits< long long >::max() / 4;
  FlowNetwork B( 3 );
  B.addEdge( 0 , 1 , big );
  B.addEdge( 0 , 1 , big );
  B.addEdge( 1 , 2 , 2 * big );
  CHECK( B.maxFlow( 0 , 2 , Augment::PUSH_RELABEL ) == 2 * big );
  const int n = ADS::test::scaled( 3000 , 600 );
  FlowNetwork C( n );
  for( int i = 0 ; i + 1 < n ; ++i )
   C.addEdge( i , i + 1 , 1 + ( i % 5 ) );
  CHECK( C.maxFlow( 0 , n - 1 , Augment::PUSH_RELABEL ) == 1 );
  }
 // a capacity cut below the flow, by every way: the excess and the
 // deficit rerouted, through s, through t, or between the two ends
 for( Augment how : { Augment::FORD_FULKERSON , Augment::EDMONDS_KARP ,
		      Augment::DINIC , Augment::PUSH_RELABEL } ) {
  FlowNetwork N( 4 );
  const int a = N.addEdge( 0 , 1 , 5 ) , b = N.addEdge( 1 , 3 , 5 );
  N.addEdge( 0 , 2 , 3 );
  const int c = N.addEdge( 2 , 3 , 3 );
  N.addEdge( 1 , 2 , 4 );
  CHECK( N.maxFlow( 0 , 3 , how ) == 8 );
  N.setCapacity( b , 1 );  // 1 -> 3 cut by at least 1
  CHECK( N.maxFlow( 0 , 3 , how ) == -4 );
  N.setCapacity( b , 0 );  // 1 -> 3 gone
  N.setCapacity( c , 0 );  // and 2 -> 3: nothing reaches t
  CHECK( N.maxFlow( 0 , 3 , how ) == -4 );
  CHECK( ( N.flow( a ) == 0 ) && ( N.flow( b ) == 0 ) );
  N.setCapacity( b , 9 );
  N.setCapacity( c , 9 );
  CHECK( N.maxFlow( 0 , 3 , how ) == 8 );
  N.setCapacity( a , 0 );  // the first arc, at s
  CHECK( N.maxFlow( 0 , 3 , how ) == -5 );
  }
 // random networks, random changes of the capacities, below the flows
 // too, each solved from the flow there is and against Dinic from zero;
 // the flow conserved and within the capacities
 std::mt19937 rng( 21 );
 for( int round = 0 ; round < ADS::test::scaled( 200 , 40 ) ; ++round ) {
  const int n = 2 + int( rng() % 30 ) , m = int( rng() % ( 4 * n ) );
  const Augment how = round % 2 ? Augment::PUSH_RELABEL : Augment::DINIC;
  FlowNetwork N( n );
  std::vector< std::tuple< int , int , int > > id;
  std::vector< long long > cap;
  for( int i = 0 ; i < m ; ++i ) {
   const int u = int( rng() % n ) , v = int( rng() % n );
   cap.push_back( static_cast< long long >( rng() % 20 ) );
   id.emplace_back( u , v , N.addEdge( u , v , cap.back() ) );
   }
  long long value = N.maxFlow( 0 , n - 1 , how );
  for( int step = 0 ; step < 20 ; ++step ) {
   const int k = 1 + int( rng() % 3 );
   for( int j = 0 ; ( j < k ) && ( m > 0 ) ; ++j ) {
    const std::size_t i = rng() % std::size_t( m );
    cap[ i ] = static_cast< long long >( rng() % 20 );
    N.setCapacity( std::get< 2 >( id[ i ] ) , cap[ i ] );
    }
   value += N.maxFlow( 0 , n - 1 , how );
   FlowNetwork F( n );
   for( int i = 0 ; i < m ; ++i )
    F.addEdge( std::get< 0 >( id[ i ] ) , std::get< 1 >( id[ i ] ) ,
	       cap[ i ] );
   CHECK( value == F.maxFlow( 0 , n - 1 ) );
   const auto x = net( N , id );
   for( int v = 1 ; v + 1 < n ; ++v )
    CHECK( x[ v ] == 0 );
   CHECK( ( n == 2 ) || ( x[ n - 1 ] == value ) || ( n - 1 == 0 ) );
   for( int i = 0 ; i < m ; ++i )
    CHECK( N.flow( std::get< 2 >( id[ i ] ) ) <= cap[ i ] );
   }
  }
 }

// the value of a flow and the room out of its source kept by counters of
// the network: the terminals changed between the calls (the flow set to
// zero, by assignFlow() or by clearFlow()), the ways mixed,
// loops and edges added out of the source, the flows assigned and
// cleared, the capacities cut below their flows; the change that
// maxFlow() gives against the net flow into t summed on the edges, and
// the value against Dinic from zero
ADS_TEST( "max-flow-counters" )
{
 struct Arc
 {
  int u , v , e;
  long long c;
  };
 std::mt19937 rng( 31 );
 for( int round = 0 ; round < ADS::test::scaled( 200 , 40 ) ; ++round ) {
  const int n = 3 + int( rng() % 20 );
  FlowNetwork N( n );
  std::vector< Arc > A;
  auto add = [ & ]( int u , int v , long long c ) {
   A.push_back( { u , v , N.addEdge( u , v , c ) , c } );
   };
  for( int i = 0 ; i < 3 * n ; ++i )
   add( int( rng() % n ) , int( rng() % n ) ,
	static_cast< long long >( rng() % 20 ) );
  auto into = [ & ]( int t ) {
   long long x = 0;
   for( const Arc & a : A )
    x += ( a.v == t ? N.flow( a.e ) : 0 ) - ( a.u == t ? N.flow( a.e ) : 0 );
   return( x );
   };
  auto fresh = [ & ]( int s , int t ) {
   FlowNetwork F( n );
   for( const Arc & a : A )
    F.addEdge( a.u , a.v , a.c );
   return( F.maxFlow( s , t ) );
   };
  int s = 0 , t = n - 1;
  for( int step = 0 ; step < 16 ; ++step ) {
   int what = int( rng() % 6 );
   if( rng() % 3 == 0 ) {  // other terminals, from the zero flow, since
    s = int( rng() % n );  // a flow of the others is not one of these
    t = int( ( s + 1 + rng() % ( n - 1 ) ) % n );
    what = int( rng() % 2 );
    }
   if( what == 0 )
    N.assignFlow( std::vector< long long >( A.size() , 0 ) );
   else if( what == 1 )
    N.clearFlow();
   const long long before = into( t );
   if( what == 2 )  // an edge out of s, or a loop at s
    add( s , rng() % 2 ? s : int( rng() % n ) ,
	 static_cast< long long >( rng() % 20 ) );
   for( int j = int( rng() % 3 ) ; j > 0 ; --j ) {
    Arc & a = A[ rng() % A.size() ];
    a.c = static_cast< long long >( rng() % 20 );
    N.setCapacity( a.e , a.c );
    }
   const Augment how = Augment( rng() % 4 );
   const long long d = N.maxFlow( s , t , how );
   CHECK( into( t ) - before == d );
   CHECK( into( t ) == fresh( s , t ) );
   CHECK( N.maxFlow( s , t , how ) == 0 );  // warm, nothing to do
   }
  }
 // the room out of s beyond a long long: the counter not kept, and the
 // push-relabel left to Dinic, both before and after a change
 const long long half = std::numeric_limits< long long >::max() / 2;
 FlowNetwork B( 3 );
 for( int i = 0 ; i < 3 ; ++i )
  B.addEdge( 0 , 1 , half );
 const int e = B.addEdge( 1 , 2 , 7 );
 CHECK( B.maxFlow( 0 , 2 , Augment::PUSH_RELABEL ) == 7 );
 B.setCapacity( e , 9 );
 CHECK( B.maxFlow( 0 , 2 , Augment::PUSH_RELABEL ) == 2 );
 B.setCapacity( e , 1 );
 CHECK( B.maxFlow( 0 , 2 , Augment::PUSH_RELABEL ) == -8 );
 }

// the certificate of the maximum flow against networks built again, over
// many seeds: after each change the flow is certified only if the maximum
// from scratch is its value, the two sides hold their ends, are closed and
// cut the value, minCut() is the nodes reached (the same for every
// maximum flow), and an arc entering the residual network with no arc
// left since the last solve drops the certificate only if the flow then
// grows; the flows of other solvers taken by assignFlow() and certify()
ADS_TEST( "max-flow-certificate" )
{
 struct Arc
 {
  int u , v , e;
  long long c;
  };
 long long kept = 0 , grown = 0;
 for( int seed = 0 ; seed < ADS::test::scaled( 400 , 80 ) ; ++seed ) {
  std::mt19937 rng( 1000u + unsigned( seed ) );
  int n = 2 + int( rng() % 24 );
  const int s = 0 , t = 1;
  FlowNetwork N( n );
  std::vector< Arc > A;
  auto add = [ & ]( int u , int v , long long c ) {
   A.push_back( { u , v , N.addEdge( u , v , c ) , c } );
   };
  for( int i = 1 + int( rng() % ( 4 * n ) ) ; i > 0 ; --i )
   add( int( rng() % n ) , int( rng() % n ) ,
	static_cast< long long >( rng() % 12 ) );
  // a network built again: its maximum flow and the nodes reached
  auto fresh = [ & ]( FlowNetwork & F ) {
   F = FlowNetwork( n );
   for( const Arc & a : A )
    F.addEdge( a.u , a.v , a.c );
   return( F.maxFlow( s , t , Augment( rng() % 4 ) ) );
   };
  // whether X has no arc of positive residual capacity out of it
  // (forward) or into it
  auto closed = [ & ]( const std::vector< bool > & X , bool forward ) {
   for( const Arc & a : A ) {
    const long long f = N.flow( a.e );
    const bool out = X[ a.u ] && ! X[ a.v ] , in = X[ a.v ] && ! X[ a.u ];
    if( ( a.c > f ) && ( forward ? out : in ) )
     return( false );
    if( ( f > 0 ) && ( forward ? in : out ) )
     return( false );
    }
   return( true );
   };
  // the capacity of the arcs from X out of it, or into X
  auto cut = [ & ]( const std::vector< bool > & X , bool forward ) {
   long long c = 0;
   for( const Arc & a : A )
    if( forward ? X[ a.u ] && ! X[ a.v ] : X[ a.v ] && ! X[ a.u ] )
     c += a.c;
   return( c );
   };
  long long value = N.maxFlow( s , t , Augment( rng() % 4 ) );
  bool left = false;  // an arc left the residual network since the solve
  for( int step = 0 ; step < 40 ; ++step ) {
   FlowNetwork F( 0 );
   CHECK( N.certified( s , t ) && ! N.certified( t , s ) );
   CHECK( value == fresh( F ) );
   CHECK( N.minCut( s ) == F.minCut( s ) );
   const std::vector< bool > S = N.sourceSide() , T = N.sinkSide();
   CHECK( S[ s ] && ! S[ t ] && T[ t ] && ! T[ s ] );
   CHECK( closed( S , true ) && closed( T , false ) );
   CHECK( ( cut( S , true ) == value ) && ( cut( T , false ) == value ) );
   // a change: a node, an arc, a capacity, or the flow of another solver
   const int what = int( rng() % 10 );
   bool up = false;
   if( what == 0 ) {
    N.addNode();
    ++n;
    }
   else if( what == 1 ) {
    add( int( rng() % n ) , int( rng() % n ) ,
	 static_cast< long long >( rng() % 12 ) );
    up = true;
    }
   else if( what == 2 ) {
    fresh( F );
    std::vector< long long > X( A.size() );
    for( std::size_t k = 0 ; k < A.size() ; ++k )
     X[ k ] = F.flow( int( 2 * k ) );
    N.assignFlow( X );
    CHECK( ! N.certified( s , t ) );
    N.certify( s , t );
    left = true;  // sides of another flow
    continue;
    }
   else {
    Arc & a = A[ rng() % A.size() ];
    const long long c = static_cast< long long >( rng() % 12 );
    up = c > a.c;
    left = left || ( ( c < a.c ) && ( a.c > N.flow( a.e ) ) &&
		     ( c <= N.flow( a.e ) ) );
    a.c = c;
    N.setCapacity( a.e , c );
    }
   if( N.certified( s , t ) ) {
    ++kept;
    CHECK( N.maxFlow( s , t , Augment( rng() % 4 ) ) == 0 );
    continue;
    }
   const long long d = N.maxFlow( s , t , Augment( rng() % 4 ) );
   if( up && ! left ) {  // the two sides exact: a path through the arc
    CHECK( d > 0 );
    ++grown;
    }
   value += d;
   left = false;
   }
  }
 CHECK( ( kept > 0 ) && ( grown > 0 ) );
 }

// the observer against networks built again over many seeds, oriented and
// not, by every way of the repairs: its value and the capacity of its cut
ADS_TEST( "reopt-max-flow-seeds" )
{
 long long seen[ 3 ] = { 0 , 0 , 0 };
 for( int seed = 0 ; seed < ADS::test::scaled( 120 , 24 ) ; ++seed ) {
  std::mt19937 rng( 2000u + unsigned( seed ) );
  const int n = 3 + int( rng() % 14 );
  const bool directed = rng() % 2;
  const Augment how = Augment( rng() % 4 );
  LG h( n , directed );
  for( int i = 0 ; i < 2 * n ; ++i ) {
   const int u = int( rng() % n ) , v = int( rng() % n );
   if( u != v )
    h.insertEdge( u , v , static_cast< long long >( rng() % 10 ) );
   }
  MaxFlowObserver< LG > q( h , 0 , n - 1 , how );
  q.setRecomputeRatio( 0.5 );
  Observable< LG , MaxFlowObserver< LG > > oh( h , q );
  for( int step = 0 ; step < 60 ; ++step ) {
   {
    auto b = oh.batch();
    for( int j = 1 + int( rng() % 3 ) ; j > 0 ; --j ) {
     const int u = int( rng() % n ) , v = int( rng() % n );
     if( u == v )
      continue;
     if( rng() % 4 )
      oh.insertEdge( u , v , static_cast< long long >( rng() % 10 ) );
     else
      oh.deleteEdge( u , v );
     }
    }
   const long long f = q.value();
   ++seen[ q.outcome() ];
   CHECK( f == freshFlow( h , 0 , n - 1 ) );
   const std::vector< bool > S = q.minCut();
   long long c = 0;
   for( int u : h.V() )
    if( S[ u ] )
     h.forEachEdge( u , [ & ]( int v , long long w ) {
      if( ! S[ v ] )
       c += w;
      } );
   CHECK( S[ 0 ] && ! S[ n - 1 ] && ( c == f ) );
   }
  }
 CHECK( ( seen[ 0 ] > 0 ) && ( seen[ 1 ] > 0 ) && ( seen[ 2 ] > 0 ) );
 }

// the solves from scratch of the observer on its network kept: a policy
// that never repairs, batches of weights changed, arcs inserted and
// erased, oriented and not, each solve from scratch by size and against a
// network built again; the ways of the repairs and of the solves from
// scratch given apart
ADS_TEST( "reopt-max-flow-cold" )
{
 for( Augment cold : { Augment::PUSH_RELABEL , Augment::DINIC } )
  for( bool directed : { true , false } ) {
   std::mt19937 rng( directed ? 41 : 42 );
   const int n = 16;
   LG h( n , directed );
   for( int i = 0 ; i < 3 * n ; ++i ) {
    const int u = int( rng() % n ) , v = int( rng() % n );
    if( u != v )
     h.insertEdge( u , v , static_cast< long long >( rng() % 10 ) );
    }
   MaxFlowObserver< LG > q( h , 0 , n - 1 , Augment::DINIC , cold );
   q.setRecomputeRatio( 0 );
   Observable< LG , MaxFlowObserver< LG > > oh( h , q );
   CHECK( q.value() == freshFlow( h , 0 , n - 1 ) );
   long long bySize = 0;
   for( int step = 0 ; step < ADS::test::scaled( 300 , 60 ) ; ++step ) {
    {
     auto b = oh.batch();
     for( int j = 1 + int( rng() % 4 ) ; j > 0 ; --j ) {
      const int u = int( rng() % n ) , v = int( rng() % n );
      if( u == v )
       continue;
      if( rng() % 4 )
       oh.insertEdge( u , v , static_cast< long long >( rng() % 10 ) );
      else
       oh.deleteEdge( u , v );
      }
     }
    q.solve();
    bySize += q.cause() == Reopt::SCRATCH_BY_SIZE;
    CHECK( q.value() == freshFlow( h , 0 , n - 1 ) );
    }
   CHECK( bySize > 0 );
   }
 }

ADS_TEST( "reopt-lazy" )
{
 LG g( 5 );
 for( int u = 0 ; u + 1 < 5 ; ++u )
  g.insertEdge( u , u + 1 , 1 );
 Observable< LG > og( g );
 og.insertEdge( 0 , 4 , 9 );  // no one listens yet
 CHECK( og.built() == 0 );
 ShortestPathsObserver< LG > sp( g , 0 );
 og.attach( sp );  // attached midway
 CHECK( ( sp.distance( 4 ) == 4 ) && ( sp.outcome() == Reopt::SCRATCH ) );
 // the queue waits for the next query, then coalesces
 og.setWeight( 0 , 4 , 1 );
 og.setWeight( 0 , 4 , 9 );
 CHECK( sp.pending() == 2 );
 CHECK( ( sp.distance( 4 ) == 4 ) && ( sp.outcome() == Reopt::CERTIFIED ) );
 CHECK( sp.pending() == 0 );
 // the threshold: 2 events on 5 edges, from scratch at a ratio below 2/5
 sp.setRecomputeRatio( 0.3 );
 og.setWeight( 0 , 4 , 2 );
 og.setWeight( 3 , 4 , 5 );
 CHECK( ( sp.distance( 4 ) == 2 ) && ( sp.outcome() == Reopt::SCRATCH ) );
 sp.setRecomputeRatio( 0.5 );
 og.setWeight( 0 , 4 , 1 );  // the tree edge lower
 og.setWeight( 3 , 4 , 7 );  // and one off the tree higher
 CHECK( ( sp.distance( 4 ) == 1 ) && ( sp.outcome() == Reopt::WARM ) );
 CHECK( sp.count( Reopt::SCRATCH ) == 2 );
 CHECK_THROWS( sp.setRecomputeRatio( -1 ) , contract_violation );
 }

/*--------------------------------------------------------------------------*/
/*----------------------------- THE ROLLBACK -------------------------------*/
/*--------------------------------------------------------------------------*/

namespace
{

/// the least total cost of a perfect assignment of the costs C, by the
/// permutations, infinity() if none
template< class W >
W bruteAssignment( int n , const std::vector< W > & C )
{
 std::vector< int > p( n );
 for( int i = 0 ; i < n ; ++i )
  p[ i ] = i;
 W best = infinity< W >();
 do {
  W s = W();
  bool ok = true;
  for( int i = 0 ; ( i < n ) && ok ; ++i ) {
   const W c = C[ std::size_t( i * n + p[ i ] ) ];
   ok = c != infinity< W >();
   s += ok ? c : W();
   }
  if( ok && ( s < best ) )
   best = s;
  } while( std::next_permutation( p.begin() , p.end() ) );
 return( best );
 }

}  // end( namespace )

ADS_TEST( "assignment" )
{
 const long long INF = infinity< long long >();
 // no row; one row; a forbidden pair; no perfect assignment
 {
  Assignment<> A( 0 , {} );
  CHECK( A.perfect() && ( A.total() == 0 ) );
  Assignment<> B( 1 , { -4 } );
  CHECK( ( B.column( 0 ) == 0 ) && ( B.total() == -4 ) );
  Assignment<> C( 2 , { 1 , INF , 5 , 2 } );
  CHECK( ( C.column( 0 ) == 0 ) && ( C.total() == 3 ) );
  Assignment<> D( 2 , { 1 , INF , 5 , INF } );
  CHECK( ! D.perfect() && ( D.column( 0 ) + D.column( 1 ) == -1 ) );
  D.setCost( 1 , 1 , 7 );  // now there is one
  CHECK( D.perfect() && ( D.total() == 8 ) );
  CHECK_THROWS( Assignment<>( 2 , { 1 , 2 , 3 } ) , contract_violation );
  }
 // the outcomes: a cost raised off the assignment is free, one lowered
 // below the duals frees its row, a row and a column changed whole
 {
  std::vector< long long > C = { 4 , 1 , 3 , 2 , 0 , 5 , 3 , 2 , 2 };
  Assignment<> A( 3 , C );
  CHECK( ( A.total() == 5 ) && ( A.outcome() == Reopt::SCRATCH ) );
  const int j = A.column( 0 ) == 0 ? 1 : 0;  // off the assignment
  A.setCost( 0 , j , C[ j ] = 9 );
  CHECK( ( A.total() == 5 ) && ( A.outcome() == Reopt::CERTIFIED ) );
  A.setCost( 2 , 0 , C[ 6 ] = -10 );
  CHECK( ( A.total() == bruteAssignment( 3 , C ) ) &&
	 ( A.outcome() == Reopt::WARM ) && ( A.column( 2 ) == 0 ) );
  A.setRow( 1 , { 1 , 1 , 1 } );
  C[ 3 ] = C[ 4 ] = C[ 5 ] = 1;
  CHECK( ( A.total() == bruteAssignment( 3 , C ) ) &&
	 ( A.outcome() == Reopt::WARM ) );
  A.setColumn( 2 , { 0 , 0 , 0 } );
  C[ 2 ] = C[ 5 ] = C[ 8 ] = 0;
  CHECK( ( A.total() == bruteAssignment( 3 , C ) ) &&
	 ( A.outcome() == Reopt::WARM ) );
  A.setRow( 0 , { 0 , 0 , 0 } );  // two of three changed: scratch
  A.setRow( 1 , { 0 , 0 , 0 } );
  CHECK( ( A.total() == -10 ) && ( A.outcome() == Reopt::SCRATCH ) );
  }
 // random costs, integer and real, with forbidden pairs, against the
 // permutations, then random changes of cells, rows and columns against
 // the permutations and against a solve from scratch
 std::mt19937 rng( 17 );
 for( int round = 0 ; round < ADS::test::scaled( 300 , 60 ) ; ++round ) {
  const int n = 1 + int( rng() % 7 );
  std::vector< long long > C( std::size_t( n * n ) );
  auto draw = [ & ]( void ) {
   return( rng() % 8 == 0 ? INF
			   : static_cast< long long >( rng() % 41 ) - 20 );
   };
  for( auto & c : C )
   c = draw();
  Assignment<> A( n , C );
  long long seen[ 3 ] = { 0 , 0 , 0 };
  for( int step = 0 ; step < 12 ; ++step ) {
   const long long b = bruteAssignment( n , C );
   CHECK( A.perfect() == ( b != INF ) );
   if( b != INF )
    CHECK( A.total() == b );
   ++seen[ A.outcome() ];
   const int k = int( rng() % 3 ) , x = int( rng() % n );
   if( k == 0 ) {
    const int y = int( rng() % n );
    C[ std::size_t( x * n + y ) ] = draw();
    A.setCost( x , y , C[ std::size_t( x * n + y ) ] );
    }
   else {
    std::vector< long long > R( n );
    for( auto & r : R )
     r = draw();
    for( int y = 0 ; y < n ; ++y )
     C[ std::size_t( k == 1 ? x * n + y : y * n + x ) ] = R[ y ];
    if( k == 1 )
     A.setRow( x , R );
    else
     A.setColumn( x , R );
    }
   }
  }
 {
  std::vector< double > C( 36 );
  for( auto & c : C )
   c = double( rng() % 1000 ) / 7.0;
  Assignment< double > A( 6 , C );
  const double b = bruteAssignment( 6 , C );
  CHECK( std::abs( A.total() - b ) < 1e-9 );
  C[ 7 ] = -3.5;
  A.setCost( 1 , 1 , -3.5 );
  CHECK( std::abs( A.total() - bruteAssignment( 6 , C ) ) < 1e-9 );
  }
 // a larger one, one row at a time, against a solve from scratch: the
 // augmentations are one per change
 {
  const int n = 120;
  std::vector< long long > C( std::size_t( n * n ) );
  for( auto & c : C )
   c = static_cast< long long >( rng() % 100000 );
  Assignment<> A( n , C );
  ( void )A.total();
  const long long aug = A.augmentations();
  for( int step = 0 ; step < 40 ; ++step ) {
   const int i = int( rng() % n );
   std::vector< long long > R( n );
   for( int y = 0 ; y < n ; ++y )
    C[ std::size_t( i * n + y ) ] = R[ y ] =
      static_cast< long long >( rng() % 100000 );
   A.setRow( i , R );
   CHECK( A.total() == Assignment<>( n , C ).total() );
   }
  CHECK( A.augmentations() == aug + 40 );
  }
 }

ADS_TEST( "reopt-assignment" )
{
 // 3 rows, the nodes 0 , 1 , 2, and 3 columns, the nodes 3 , 4 , 5
 LG g( 6 , false );
 const long long W[ 3 ][ 3 ] = { { 4 , 1 , 3 } , { 2 , 0 , 5 } ,
				 { 3 , 2 , 2 } };
 for( int i = 0 ; i < 3 ; ++i )
  for( int j = 0 ; j < 3 ; ++j )
   g.insertEdge( i , 3 + j , W[ i ][ j ] );
 AssignmentObserver< LG > a( g , 3 );
 Observable< LG , AssignmentObserver< LG > > og( g , a );
 CHECK( ( a.total() == 5 ) && ( a.outcome() == Reopt::SCRATCH ) );
 og.setWeight( 0 , 3 , 40 );  // off the assignment, raised
 CHECK( ( a.total() == 5 ) && ( a.outcome() == Reopt::CERTIFIED ) );
 og.deleteEdge( 1 , 3 );  // the pair of row 1 gone
 CHECK( ( a.total() ==
	  bruteAssignment< long long >(
	    3 ,
	    { 40 , 1 , 3 , infinity< long long >() , 0 , 5 , 3 , 2 , 2 } ) ) &&
	( a.outcome() == Reopt::WARM ) );
 og.deleteEdge( 0 , 3 );  // column 3 reached by row 2 only
 og.deleteEdge( 2 , 3 );  // and then by none
 CHECK( ! a.assignment().perfect() && ( a.partner( 1 ) >= 3 ) );
 og.insertEdge( 1 , 3 , 1 );
 CHECK( a.assignment().perfect() && ( a.partner( 1 ) == 3 ) );
 og.insertEdge( 0 , 1 , 1 );                       // between two rows: seen at
 CHECK_THROWS( a.solve() , contract_violation );  // the query
 }

ADS_TEST( "link-cut-tree" )
{
 // the empty forest, a single node, a value set alone
 {
  LinkCutTree<> T;
  CHECK( T.n() == 0 );
  const int a = T.addNode( 5 );
  CHECK( ( T.findRoot( a ) == a ) && T.connected( a , a ) &&
	 ( T.aggregate( a , a ) == 5 ) && ( T.lca( a , a ) == a ) &&
	 ! T.cutParent( a ) );
  T.setValue( a , 7 );
  CHECK( ( T.value( a ) == 7 ) && ( T.aggregate( a , a ) == 7 ) );
  }
 // a path 0 - 1 - 2 - 3 and a node 4 apart, the sums of the paths, the
 // roots after the everts, a cut in the middle, the contracts
 {
  LinkCutTree<> T( 5 );
  for( int v = 0 ; v < 5 ; ++v )
   T.setValue( v , v + 1 );
  T.link( 1 , 0 );
  T.link( 2 , 1 );
  T.link( 3 , 2 );
  CHECK( ( T.aggregate( 0 , 3 ) == 10 ) && ( T.aggregate( 2 , 1 ) == 5 ) );
  T.evert( 0 );
  CHECK( ( T.findRoot( 3 ) == 0 ) && ( T.lca( 3 , 1 ) == 1 ) );
  T.evert( 3 );
  CHECK( ( T.findRoot( 0 ) == 3 ) && ( T.lca( 0 , 1 ) == 1 ) );
  CHECK( ! T.connected( 0 , 4 ) );
  CHECK_THROWS( T.link( 0 , 3 ) , contract_violation );  // a cycle
  CHECK_THROWS( T.cut( 0 , 2 ) , contract_violation );   // no such edge
  CHECK_THROWS( T.aggregate( 0 , 4 ) , contract_violation );
  T.cut( 2 , 1 );
  CHECK( ! T.connected( 0 , 3 ) && ( T.aggregate( 0 , 1 ) == 3 ) &&
	 ( T.aggregate( 2 , 3 ) == 7 ) );
  T.link( 4 , 3 );
  T.evert( 2 );
  CHECK( T.cutParent( 4 ) && ! T.connected( 4 , 2 ) );
  }
 // the maxima and their places, and random links, cuts, everts and
 // queries against a vector of parents, on a forest of 60 nodes
 using P = std::pair< long long , int >;
 struct Max
 {
  P operator()( const P & a , const P & b ) const { return( a < b ? b : a ); }
  };
 // on the vector of parents, on the splay trees from the start, and on
 // both, the splay trees taken halfway
 for( int mode = 0 ; mode < 3 ; ++mode ) {
  std::mt19937 rng( 33 + mode );
  const int n = 60;
  LinkCutTree< P , Max > T( n , P( -1 , -1 ) );
  if( mode == 1 )
   T.useSplay();
  std::vector< int > par( n , -1 );
  std::vector< long long > val( n );
  for( int v = 0 ; v < n ; ++v ) {
   val[ v ] = static_cast< long long >( rng() % 100 );
   T.setValue( v , P( val[ v ] , v ) );
   }
  auto root = [ & ]( int v ) {
   while( par[ v ] >= 0 )
    v = par[ v ];
   return( v );
   };
  auto evert = [ & ]( int v ) {  // the parents along the path
   int prev = -1;                // to the root reversed
   while( v >= 0 ) {
    const int up = par[ v ];
    par[ v ] = prev;
    prev = v;
    v = up;
    }
   };
  auto pathMax = [ & ]( int u , int v ) {  // by the depths, on the parents
   std::vector< int > A , B;
   for( int x = u ; x >= 0 ; x = par[ x ] )
    A.push_back( x );
   for( int x = v ; x >= 0 ; x = par[ x ] )
    B.push_back( x );
   while( ( A.size() > 1 ) && ( B.size() > 1 ) &&
	  ( A[ A.size() - 2 ] == B[ B.size() - 2 ] ) ) {
    A.pop_back();
    B.pop_back();
    }
   P m( -1 , -1 );
   for( int x : A )
    m = std::max( m , P( val[ x ] , x ) );
   for( int x : B )
    m = std::max( m , P( val[ x ] , x ) );
   return( std::pair< P , int >( m , A.back() ) );
   };
  const int steps = ADS::test::scaled( 20000 , 4000 );
  for( int step = 0 ; step < steps ; ++step ) {
   if( ( mode == 2 ) && ( step == steps / 2 ) ) {
    CHECK( ! T.splayed() );
    T.useSplay();
    }
   const int u = int( rng() % n ) , v = int( rng() % n );
   const int k = int( rng() % 7 );
   const bool same = root( u ) == root( v );
   CHECK( T.connected( u , v ) == same );
   if( ( k <= 1 ) && ! same ) {
    T.link( u , v );
    evert( u );
    par[ u ] = v;
    }
   else if( ( k == 2 ) && ( par[ u ] >= 0 ) ) {
    if( rng() % 2 ) {
     const int w = par[ u ];  // cut() everts its first end,
     T.cut( u , w );           // then w is a child of u
     evert( u );
     par[ w ] = -1;
     }
    else {
     CHECK( T.cutParent( u ) );
     par[ u ] = -1;
     }
    }
   else if( k == 3 ) {
    T.evert( u );
    evert( u );
    }
   else if( k == 4 ) {
    val[ u ] = static_cast< long long >( rng() % 100 );
    T.setValue( u , P( val[ u ] , u ) );
    }
   else if( same ) {
    const auto [ m , a ] = pathMax( u , v );
    CHECK( T.lca( u , v ) == a );  // before aggregate() everts u
    CHECK( T.aggregate( u , v ) == m );
    evert( u );
    }
   CHECK( T.findRoot( u ) == root( u ) );
   }
  CHECK( T.splayed() == ( mode > 0 ) );
  }
 // a path of 3000 nodes: the walks on the vector long, the splay trees
 // taken by themselves, the answers the same
 {
  const int n = ADS::test::scaled( 3000 , 1000 );
  LinkCutTree<> T( n );
  for( int v = 0 ; v < n ; ++v )
   T.setValue( v , 1 );
  for( int v = 1 ; v < n ; ++v )
   T.link( v , v - 1 );  // v under v - 1: a path
  for( int i = 0 ; i < 200 ; ++i )
   CHECK( T.connected( n - 1 , i % 7 ) );
  CHECK( T.splayed() && ( T.findRoot( n - 1 ) == 0 ) &&
	 ( T.aggregate( 0 , n - 1 ) == n ) && ( T.lca( 5 , n - 1 ) == 5 ) );
  }
 }

// the change of a LinkCutTree to the splay trees does not depend on the
// level of the contracts: on a path built by links, lca( n - 1 , 0 ), whose
// precondition asks whether the two nodes are in one tree, walks the path
// once as findRoot( 0 ) does, and the two trees take the splay trees after
// the same number of calls
ADS_TEST( "link-cut-tree-contracts" )
{
 const int n = 1000;
 LinkCutTree<> A( n ) , B( n );
 for( int v = 1 ; v < n ; ++v ) {  // v - 1 under v: a path, the
  A.link( v - 1 , v );            // root n - 1
  B.link( v - 1 , v );
  }
 CHECK( ! A.splayed() && ! B.splayed() );
 for( int i = 0 ; i < 400 ; ++i ) {
  CHECK( A.findRoot( 0 ) == n - 1 && B.lca( n - 1 , 0 ) == n - 1 );
  CHECK( A.splayed() == B.splayed() );
  }
 CHECK( A.splayed() );
 }

ADS_TEST( "rollback-union-find" )
{
 RollbackUnionFind U( 0 );
 CHECK( ( U.count() == 0 ) && ( U.checkpoint() == 0 ) );
 U.rollback( 0 );
 CHECK_THROWS( U.rollback( 1 ) , contract_violation );  // beyond
 CHECK_THROWS( U.undo() , contract_violation );
 U.reset( 1 );
 CHECK( ! U.merge( 0 , 0 ) && ( U.checkpoint() == 1 ) );  // a loop
 U.undo();
 U.reset( 6 );
 const int t0 = U.checkpoint();
 CHECK( U.merge( 0 , 1 ) && U.merge( 2 , 3 ) );
 const int t1 = U.checkpoint();
 CHECK( U.merge( 1 , 3 ) && ! U.merge( 0 , 2 ) );
 CHECK( ( U.count() == 3 ) && ( U.size( 2 ) == 4 ) && U.same( 0 , 3 ) );
 U.rollback( t1 );
 CHECK( ( U.count() == 4 ) && ! U.same( 0 , 3 ) && ( U.size( 0 ) == 2 ) );
 U.undo( 2 );
 CHECK( ( U.count() == 6 ) && ( U.checkpoint() == t0 ) );
 CHECK_THROWS( U.rollback( -1 ) , contract_violation );
 CHECK_THROWS( U.find( 6 ) , contract_violation );
 // grow() and add() append singletons, which an undo keeps; the sizes of
 // any integer type, checked (U307)
 {
  RollbackUnionFind G( std::size_t( 2 ) );
  CHECK( G.merge( 0 , 1 ) && ( G.grow( std::int64_t( 2 ) ) == 2 ) );
  CHECK( ( G.add() == 4 ) && ( G.n() == 5 ) && ( G.count() == 4 ) );
  CHECK( G.merge( 4 , 0 ) && ( G.size( 1 ) == 3 ) );
  G.rollback( 0 );
  CHECK( ( G.n() == 5 ) && ( G.count() == 5 ) && ( G.checkpoint() == 0 ) );
  CHECK_THROWS( G.grow( std::numeric_limits< int >::max() ) ,
		std::length_error );
  CHECK( ( G.n() == 5 ) && ( G.count() == 5 ) );
  CHECK_THROWS( RollbackUnionFind( std::size_t( 1 ) << 31 ) ,
		std::length_error );
  RollbackUnionFind D;
  CHECK( ( D.n() == 0 ) && ( D.add() == 0 ) );
  }
 // random merges and rollbacks against a union-find built again
 std::mt19937 rng( 5 );
 const int n = 200;
 U.reset( n );
 std::vector< std::pair< int , int > > done;
 for( int step = 0 ; step < ADS::test::scaled( 5000 , 5000 / 5 ) ; ++step ) {
  if( ( rng() % 4 == 0 ) && ! done.empty() ) {
   const int t = int( rng() % ( done.size() + 1 ) );
   U.rollback( t );
   done.resize( t );
   }
  else {
   const int x = int( rng() % n ) , y = int( rng() % n );
   U.merge( x , y );
   done.emplace_back( x , y );
   }
  if( step % 50 == 0 ) {
   UnionFind R( n );
   for( const auto & [ x , y ] : done )
    R.merge( x , y );
   CHECK( R.count() == U.count() );
   for( int x = 0 ; x < n ; ++x )
    CHECK( R.same( x , 0 ) == U.same( x , 0 ) );
   }
  // the rank bounds the height: a find in at most log2( n ) steps
  }
 }

ADS_TEST( "offline-connectivity" )
{
 using Op = ConnectivityOp;
 CHECK( offlineConnectivity( 0 , {} ).empty() );
 CHECK( offlineConnectivity( 0 , { { Op::COMPONENTS , 0 , 0 } } ) ==
	std::vector< int >{ 0 } );  // no nodes, no components
 CHECK( offlineConnectivity( 3 , { { Op::INSERT , 0 , 1 } } ).empty() );
 CHECK( offlineConnectivity( 1 , { { Op::COMPONENTS } } ) ==
	std::vector< int >{ 1 } );
 // a loop, parallel edges, a deletion of one of them
 const std::vector< Op > ops = { { Op::INSERT , 0 , 0 } ,
				 { Op::COMPONENTS } ,
				 { Op::INSERT , 0 , 1 } ,
				 { Op::INSERT , 1 , 0 } ,
				 { Op::CONNECTED , 0 , 1 } ,
				 { Op::DELETE , 0 , 1 } ,
				 { Op::CONNECTED , 1 , 0 } ,
				 { Op::DELETE , 1 , 0 } ,
				 { Op::CONNECTED , 0 , 1 } ,
				 { Op::COMPONENTS } ,
				 { Op::CONNECTED , 2 , 2 } };
 CHECK( offlineConnectivity( 3 , ops ) ==
	( std::vector< int >{ 3 , 1 , 1 , 0 , 3 , 1 } ) );
 CHECK_THROWS( offlineConnectivity( 2 , { { Op::DELETE , 0 , 1 } } ) ,
	       contract_violation );
 CHECK_THROWS( offlineConnectivity( 2 , { { Op::INSERT , 0 , 2 } } ) ,
	       contract_violation );
 CHECK_THROWS( offlineConnectivity( -1 , {} ) , contract_violation );
 // random sequences against a union-find built at each question
 for( unsigned seed : { 1u , 2u } ) {
  std::mt19937 rng( seed );
  const int n = seed == 1 ? 30 : 8;
  std::vector< Op > R;
  std::vector< std::pair< int , int > > alive;
  for( int step = 0 ; step < ADS::test::scaled( 3000 , 3000 / 5 ) ; ++step ) {
   const int k = int( rng() % 5 );
   if( k < 2 ) {
    const int u = int( rng() % n ) , v = int( rng() % n );
    R.push_back( { Op::INSERT , u , v } );
    alive.emplace_back( u , v );
    }
   else if( ( k == 2 ) && ! alive.empty() ) {
    const std::size_t i = rng() % alive.size();
    R.push_back( { Op::DELETE , alive[ i ].second , alive[ i ].first } );
    alive.erase( alive.begin() + std::ptrdiff_t( i ) );
    }
   else if( k == 3 )
    R.push_back( { Op::CONNECTED , int( rng() % n ) , int( rng() % n ) } );
   else
    R.push_back( { Op::COMPONENTS } );
   }
  const auto A = offlineConnectivity( n , R );
  std::vector< std::pair< int , int > > live;
  std::size_t q = 0;
  for( const auto & o : R ) {
   if( o.kind == Op::INSERT )
    live.emplace_back( o.u , o.v );
   else if( o.kind == Op::DELETE ) {
    for( std::size_t i = live.size() ; i-- > 0 ; )
     if( ( live[ i ] == std::pair< int , int >( o.u , o.v ) ) ||
	 ( live[ i ] == std::pair< int , int >( o.v , o.u ) ) ) {
      live.erase( live.begin() + std::ptrdiff_t( i ) );
      break;
      }
    }
   else {
    UnionFind U( n );
    for( const auto & [ u , v ] : live )
     U.merge( u , v );
    CHECK(
      A[ q++ ] ==
      ( o.kind == Op::COMPONENTS ? U.count() : int( U.same( o.u , o.v ) ) ) );
    }
   }
  CHECK( q == A.size() );
  }
 }

ADS_TEST( "reopt-forest-parallel" )
{
 // parallel edges: the forest takes the least weight of each pair, from
 // scratch and through the changes of any copy
 using SG = StaticGraph< long long >;
 SG s( 3 , { { 0 , 1 , 5 } , { 0 , 1 , 1 } , { 1 , 2 , 4 } , { 0 , 2 , 6 } } ,
       false );
 SpanningForestObserver< SG > f( s );
 f.setRecomputeRatio( 10 );
 Observable< SG , SpanningForestObserver< SG > > os( s , f );
 CHECK( ( f.weight() == 5 ) && f.inForest( 0 , 1 ) );
 os.setWeight( 0 , 1 , 7 );  // the copy of weight 5: the least stays 1
 CHECK( f.weight() == 5 );
 os.setWeight( 0 , 1 , 0 );  // now the least
 CHECK( f.weight() == 4 );
 os.setWeight( 0 , 1 , 9 );  // the least back to 1
 CHECK( ( f.weight() == 5 ) && f.inForest( 1 , 2 ) );
 CHECK( f.weight() == total( kruskal( s ) ) );
 // the lighter copy first: the least, not the last
 const SG s2( 2 , { { 0 , 1 , 3 } , { 0 , 1 , 5 } } , false );
 SpanningForestObserver< SG > f2( s2 );
 CHECK( f2.weight() == 3 );
 // the maximum flow on the total of the parallel arcs, the first of
 // them changed by setWeight()
 SG c( 2 , { { 0 , 1 , 2 } , { 0 , 1 , 3 } } , true );
 MaxFlowObserver< SG > mf( c , 0 , 1 );
 mf.setRecomputeRatio( 10 );
 Observable< SG , MaxFlowObserver< SG > > oc( c , mf );
 CHECK( mf.value() == 5 );
 oc.setWeight( 0 , 1 , 10 );
 CHECK( mf.value() == 13 );
 oc.setWeight( 0 , 1 , 0 );
 CHECK( mf.value() == 3 );
 // the assignment on the least of the parallel arcs
 SG a( 2 , { { 0 , 1 , 9 } , { 0 , 1 , 1 } } , false );
 AssignmentObserver< SG > as( a , 1 );
 as.setRecomputeRatio( 10 );
 Observable< SG , AssignmentObserver< SG > > oa( a , as );
 CHECK( as.total() == 1 );
 oa.setWeight( 0 , 1 , 0 );  // the first copy, 9, now the least
 CHECK( as.total() == 0 );
 oa.setWeight( 0 , 1 , 20 );
 CHECK( as.total() == 1 );
 }

ADS_TEST( "reopt-assignment-policy" )
{
 // one recompute policy for the observer and its Assignment: the events
 // weighed against the k^2 costs by the ratio of the observer
 LG g( 6 , false );
 const long long W[ 3 ][ 3 ] = { { 4 , 1 , 3 } , { 2 , 0 , 5 } ,
				 { 3 , 2 , 2 } };
 for( int i = 0 ; i < 3 ; ++i )
  for( int j = 0 ; j < 3 ; ++j )
   g.insertEdge( i , 3 + j , W[ i ][ j ] );
 AssignmentObserver< LG > a( g , 3 ) , b( g , 3 );
 a.setRecomputeRatio( 0.1 );
 b.setRecomputeRatio( 10 );
 CHECK( a.policy().rho == 0.1 );
 Observable< LG , AssignmentObserver< LG > , AssignmentObserver< LG > > og( g ,
									    a ,
									  b );
 CHECK( a.total() == b.total() );
 {
  auto t = og.batch();
  og.setWeight( 0 , 4 , 9 );
  og.setWeight( 1 , 4 , 7 );
  og.setWeight( 2 , 5 , 8 );
  }
 const long long best =
   bruteAssignment< long long >( 3 , { 4 , 9 , 3 , 2 , 7 , 5 , 3 , 2 , 8 } );
 CHECK( ( a.total() == best ) && ( b.total() == best ) );
 CHECK( ( a.cause() == Reopt::SCRATCH_BY_SIZE ) &&
	( b.cause() != Reopt::SCRATCH_BY_SIZE ) );
 }

/*--------------------------------------------------------------------------*/

int main( int argc , char ** argv )
{
 return( ADS::test::main( argc , argv ) );
 }

/*--------------------------------------------------------------------------*/
/*--------------------- End File engineered_dynamic.cpp --------------------*/
/*--------------------------------------------------------------------------*/
