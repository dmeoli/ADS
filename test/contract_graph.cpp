/*--------------------------------------------------------------------------*/
/*------------------------ File contract_graph.cpp -------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * Tests of the contracts [see Contract.h] of the graphs: every operation
 * of the specification of the book, its result as the specification states
 * it, and the violations of its preconditions, which must throw
 * ADS::contract_violation. The tests are compiled at the level 3, so that
 * each operation also checks its postconditions, the invariant of the
 * structure and the audits (the conditions of Bellman, the minimum spanning
 * forests, the augmenting paths left), on random graphs against a
 * reference of the standard library or an enumeration.
 *
 * \see A. Montresor, Algoritmi e Strutture Dati, 2025, chapters 9 and 11,
 *      https://algoritmicamente.it/materiali/libro/capitoli/cap09.pdf
 * \see A. Montresor, Algoritmi e Strutture Dati, 2025, sections 13.5,
 *      14.3 and 15.2,
 *      https://algoritmicamente.it/materiali/libro/capitoli/cap14.pdf
 *
 * \author Donato Meoli \n
 *         Dipartimento di Informatica \n
 *         Università di Pisa \n
 *
 * \copyright &copy; by Donato Meoli
 */
/*--------------------------------------------------------------------------*/
/*-------------------------------- INCLUDES --------------------------------*/
/*--------------------------------------------------------------------------*/

#include "ADSTest.h"

#include "ADS/graph/AllPairsShortestPaths.h"
#include "ADS/graph/ArrayGraph.h"
#include "ADS/graph/Assignment.h"
#include "ADS/graph/BlossomMatching.h"
#include "ADS/graph/EulerianCycle.h"
#include "ADS/graph/FlowApplications.h"
#include "ADS/graph/Grid.h"
#include "ADS/graph/IncidenceGraph.h"
#include "ADS/graph/ListGraph.h"
#include "ADS/graph/Matching.h"
#include "ADS/graph/MatrixGraph.h"
#include "ADS/graph/MaxFlow.h"
#include "ADS/graph/MinimumSpanningTree.h"
#include "ADS/graph/Observable.h"
#include "ADS/graph/PackedGraph.h"
#include "ADS/graph/Paths.h"
#include "ADS/graph/PerfectMatching.h"
#include "ADS/graph/PointerGraph.h"
#include "ADS/graph/Properties.h"
#include "ADS/graph/Reoptimization.h"
#include "ADS/graph/ShortestPaths.h"
#include "ADS/graph/StaticGraph.h"
#include "ADS/graph/Visit.h"
#include "ADS/tree/BinaryTree.h"

#include <algorithm>
#include <limits>
#include <map>
#include <numeric>
#include <random>
#include <ranges>
#include <set>
#include <stdexcept>
#include <tuple>
#include <utility>
#include <vector>

/*--------------------------------------------------------------------------*/
/*--------------------------------- USING ----------------------------------*/
/*--------------------------------------------------------------------------*/

using namespace ADS;

namespace
{

/// a random graph on n nodes, oriented or not, each edge with probability
/// p percent and a weight in [ lo , hi ]
template< class G >
G random_graph( int n , bool directed , int p , long lo , long hi ,
		std::mt19937 & g )
{
 G h( n , directed );
 for( int u = 0 ; u < n ; ++u )
  for( int v = directed ? 0 : u + 1 ; v < n ; ++v )
   if( ( u != v ) && ( int( g() % 100 ) < p ) )
    h.insertEdge( u , v , lo + long( g() % ( hi - lo + 1 ) ) );
 return( h );
 }

/// GRAPH on G: random insertions and deletions of nodes and edges against
/// a set of pairs, the preconditions violated
template< class G >
void dynamic_graph( bool directed , std::mt19937 & g )
{
 G h( 4 , directed );
 CHECK( h.insertNode() == 4 && h.n() == 5 && h.bound() == 5 );
 CHECK_THROWS( h.insertEdge( 1 , 1 ) , contract_violation );  // a loop
 CHECK_THROWS( h.insertEdge( 0 , 9 ) , contract_violation );
 CHECK_THROWS( h.deleteEdge( -1 , 0 ) , contract_violation );
 CHECK_THROWS( ( void )h.adj( 7 ) , contract_violation );
 CHECK_THROWS( ( void )h.label( 7 ) , contract_violation );
 h.deleteNode( 2 );
 CHECK_THROWS( h.deleteNode( 2 ) , contract_violation );
 CHECK_THROWS( h.insertEdge( 0 , 2 ) , contract_violation );
 CHECK_THROWS( G( -1 ) , contract_violation );
 CHECK( ! h.hasEdge( 0 , 2 ) && ! h.weight( 0 , 2 ) );  // queries only
 std::set< std::pair< int , int > > E;
 std::vector< bool > alive( h.bound() , true );
 alive[ 2 ] = false;
 auto key = [ & ]( int u , int v ) {
  return( directed ? std::pair( u , v )
		    : std::pair( std::min( u , v ) , std::max( u , v ) ) );
  };
 for( int op = 0 ; op < 600 ; ++op ) {
  const int k = int( g() % 10 );
  const int u = int( g() % h.bound() ) , v = int( g() % h.bound() );
  if( k == 0 ) {
   alive.push_back( true );
   CHECK( h.insertNode() == int( alive.size() ) - 1 );
   }
  else if( ( k == 1 ) && alive[ u ] && ( h.n() > 2 ) ) {
   h.deleteNode( u );
   alive[ u ] = false;
   for( auto it = E.begin() ; it != E.end() ; )
    it = ( it->first == u ) || ( it->second == u ) ? E.erase( it )
						   : std::next( it );
   }
  else if( ( u != v ) && alive[ u ] && alive[ v ] ) {
   if( k < 7 ) {
    h.insertEdge( u , v , int( g() % 10 ) );
    E.insert( key( u , v ) );
    }
   else {
    h.deleteEdge( u , v );
    E.erase( key( u , v ) );
    }
   }
  CHECK( h.m() == int( E.size() ) );
  }
 for( int u : h.V() )
  for( int v : h.V() )
   CHECK( h.hasEdge( u , v ) == ( ( u != v ) && E.count( key( u , v ) ) ) );
 }

/// the reachable nodes of an oriented graph with a negative cycle from 0
ListGraph< long > negative_cycle( void )
{
 ListGraph< long > h( 4 );
 h.insertEdge( 0 , 1 , 2 );
 h.insertEdge( 1 , 2 , -3 );
 h.insertEdge( 2 , 1 , 1 );
 h.insertEdge( 2 , 3 , 1 );
 return( h );
 }

/*--------------------------------------------------------------------------*/
/*--------------------------------- TESTS ----------------------------------*/
/*--------------------------------------------------------------------------*/

// GRAPH on lists and on a matrix, oriented or not
ADS_TEST( "graphs" )
{
 std::mt19937 g( 1 );
 for( int t = 0 ; t < 5 ; ++t )
  for( bool directed : { true , false } ) {
   dynamic_graph< ListGraph< int > >( directed , g );
   dynamic_graph< MatrixGraph< int > >( directed , g );
   }
 ListGraph< int , char > L( 2 );
 L.setLabel( 1 , 'b' );
 CHECK( L.label( 1 ) == 'b' );
 CHECK_THROWS( L.setLabel( 5 , 'c' ) , contract_violation );
 }

// the static graph: wrong edges refused, the same adjacency as its source
ADS_TEST( "array-graph" )
{
 using E = std::vector< std::tuple< int , int , int > >;
 CHECK_THROWS( ArrayGraph< int >( -1 , E() ) , contract_violation );
 CHECK_THROWS( ArrayGraph< int >( 3 , E{ { 0 , 3 , 1 } } ) ,
	       contract_violation );
 CHECK_THROWS( ArrayGraph< int >( 3 , E{ { 1 , 1 , 1 } } ) ,
	       contract_violation );
 std::mt19937 g( 2 );
 for( bool directed : { true , false } ) {
  const auto h = random_graph< ListGraph< int > >( 30 , directed , 20 , 1 , 9 ,
						   g );
  const ArrayGraph< int > a( h );
  CHECK( a.m() == h.m() && a.n() == h.n() );
  for( int u : h.V() ) {
   auto x = a.adj( u ) , y = h.adj( u );
   std::sort( x.begin() , x.end() );
   std::sort( y.begin() , y.end() );
   CHECK( x == y );
   }
  CHECK_THROWS( ( void )a.adj( 30 ) , contract_violation );
  }
 // the copies of the graphs with no weights, which have no forEachEdge()
 PackedGraph<> p( 4 , false );
 p.insertEdge( 0 , 1 );
 p.insertEdge( 1 , 3 );
 IncidenceGraph q( 3 );
 q.insertEdge( 0 , 2 );
 const ArrayGraph<> ap( p ) , aq( q );
 CHECK( ( ap.n() == 4 ) && ( ap.m() == 2 ) && ! ap.directed() &&
	ap.weight( 3 , 1 ).has_value() );
 CHECK( ( aq.n() == 3 ) && ( aq.m() == q.m() ) &&
	( aq.directed() == q.directed() ) && aq.weight( 0 , 2 ).has_value() );
 }

// the visits: from a node, dfs() from one not visited with a vector large
// enough, the breadth first trees and the topological orders audited on
// random graphs
ADS_TEST( "visits" )
{
 std::mt19937 g( 3 );
 const auto h = random_graph< ListGraph< int > >( 40 , true , 8 , 1 , 1 , g );
 auto none = []( auto... ) { };
 CHECK_THROWS( bfs( h , 40 , none , none ) , contract_violation );
 CHECK_THROWS( ( void )distance( h , -1 ) , contract_violation );
 std::vector< bool > small( 3 , false ) , seen( 40 , false );
 CHECK_THROWS( dfs( h , 0 , small , none , none , none ) ,
	       contract_violation );
 seen[ 5 ] = true;
 CHECK_THROWS( dfs( h , 5 , seen , none , none , none ) , contract_violation );
 CHECK_THROWS( ( void )path( 0 , 99 , std::vector< int >( 3 , NIL ) ) ,
	       contract_violation );
 DfsSchema< ListGraph< int > > D( h );
 D.visit( 0 , none );
 CHECK_THROWS( D.visit( 0 , none ) , contract_violation );
 CHECK_THROWS( ( void )D.dt( 41 ) , contract_violation );
 for( int t = 0 ; t < 30 ; ++t ) {
  // a random acyclic graph: the edges from smaller to larger names, the
  // names shuffled
  const int n = 2 + int( g() % 30 );
  std::vector< int > pi( n );
  std::iota( pi.begin() , pi.end() , 0 );
  std::shuffle( pi.begin() , pi.end() , g );
  ListGraph<> a( n );
  for( int u = 0 ; u < n ; ++u )
   for( int v = u + 1 ; v < n ; ++v )
    if( g() % 5 == 0 )
     a.insertEdge( pi[ u ] , pi[ v ] );
  CHECK( ! hasCycle( a ) );
  CHECK( isTopologicalOrder( a , topsort( a ) ) );
  CHECK( isTopologicalOrder( a , topsortKahn( a ) ) );
  auto S = topsort( a );
  if( a.m() > 0 ) {  // a wrong order
   std::reverse( S.begin() , S.end() );
   CHECK( ! isTopologicalOrder( a , S ) );
   }
  const auto [ d , p ] = distance( a , pi[ 0 ] );
  CHECK( d[ pi[ 0 ] ] == 0 );
  const auto c = scc( a );  // each node alone
  CHECK( std::set< int >( c.begin() , c.end() ).size() == std::size_t( n ) );
  }
 }

// the shortest paths: every frontier gives a tree that satisfies the
// conditions of Bellman; a negative cycle is found by every frontier;
// dagShortestPaths() needs an acyclic graph
ADS_TEST( "shortest-paths" )
{
 std::mt19937 g( 4 );
 const Frontier all[] = { Frontier::LIST ,      Frontier::HEAP ,
			  Frontier::FIBONACCI , Frontier::QUEUE ,
			  Frontier::STACK ,     Frontier::DEQUE };
 for( int t = 0 ; t < 20 ; ++t ) {
  const auto h = random_graph< ListGraph< long > >( 25 , true , 15 , 0 , 20 ,
						    g );
  const auto ref = shortestPaths( h , 0 , Frontier::HEAP );
  for( Frontier f : all ) {
   const auto R = shortestPaths( h , 0 , f );
   CHECK( isShortestPathTree( h , 0 , R ) && ( R.d == ref.d ) );
   }
  auto bad = ref;  // a tree that is not optimal
  for( int v : h.V() )
   if( ( v != 0 ) && ( bad.d[ v ] != infinity< long >() ) ) {
    bad.d[ v ] += 1;
    break;
    }
  CHECK( ( bad.d == ref.d ) || ! isShortestPathTree( h , 0 , bad ) );
  }
 const auto c = negative_cycle();
 CHECK( reachesNegativeCycle( c , 0 ) && ! reachesNegativeCycle( c , 3 ) );
 CHECK( shortestPaths( c , 0 , Frontier::QUEUE ).negativeCycle );
 for( Frontier f : all )  // every frontier finds it
  CHECK( shortestPaths( c , 0 , f ).negativeCycle );
 CHECK_THROWS( shortestPaths( c , 4 , Frontier::QUEUE ) , contract_violation );
 CHECK_THROWS( dagShortestPaths( c , 0 ) , contract_violation );  // a cycle
 ListGraph< long > a( 4 );  // negative costs, no cycle
 a.insertEdge( 0 , 1 , 4 );
 a.insertEdge( 0 , 2 , 1 );
 a.insertEdge( 2 , 1 , -3 );
 a.insertEdge( 1 , 3 , 2 );
 const auto R = dagShortestPaths( a , 0 );
 CHECK( R.d[ 1 ] == -2 && R.d[ 3 ] == 0 && isShortestPathTree( a , 0 , R ) );
 }

// all the pairs: the rows of Floyd-Warshall are the shortest paths from
// each node; addEdge() refuses a negative cycle and an edge out of the
// matrix, and keeps the distances closed
ADS_TEST( "all-pairs" )
{
 std::mt19937 g( 5 );
 for( int t = 0 ; t < 10 ; ++t ) {
  auto h = random_graph< ListGraph< long > >( 12 , true , 25 , -2 , 10 , g );
  auto R = floydWarshall( h );
  if( R.negativeCycle )
   continue;
  for( int u : h.V() )
   CHECK( shortestPaths( h , u , Frontier::QUEUE ).d == R.d[ u ] );
  for( int k = 0 ; k < 10 ; ++k ) {
   const int a = int( g() % 12 ) , b = int( g() % 12 );
   long w = long( g() % 10 );
   if( ( a != b ) && ( R.d[ b ][ a ] != infinity< long >() ) )
    w = std::max( w , -R.d[ b ][ a ] );  // no negative cycle
   if( a == b ) {
    CHECK_THROWS( addEdge( R , a , b , w ) , contract_violation );
    continue;
    }
   addEdge( R , a , b , w );
   h.insertEdge( a , b , std::min( w , h.weight( a , b ).value_or( w ) ) );
   CHECK( floydWarshall( h ).d == R.d );
   }
  CHECK_THROWS( addEdge( R , 0 , 12 , 1L ) , contract_violation );
  }
 auto C = floydWarshall( negative_cycle() );
 CHECK( C.negativeCycle );
 ListGraph< long > two( 2 );
 two.insertEdge( 0 , 1 , 3 );
 auto T = floydWarshall( two );
 CHECK_THROWS( addEdge( T , 1 , 0 , -4L ) , contract_violation );
 addEdge( T , 1 , 0 , -3L );  // a cycle of cost 0
 CHECK( T.d[ 1 ][ 0 ] == -3 );
 }

// the shortest paths at the documented limit, every path from r of a cost
// strictly below infinity< D >(): for int, edges near INT_MAX / 2 whose
// paths of two edges reach INT_MAX - 1 and a node left unreachable, by
// every frontier, by the acyclic scan and by Floyd-Warshall (whose sums of
// two distances are paths too); the same graph on unsigned, long long,
// float and double weights, with the distances of the 64-bit run
template< class D >
void checkPathsExtremes( D big )
{
 const Frontier all[] = { Frontier::LIST ,      Frontier::HEAP ,
			  Frontier::FIBONACCI , Frontier::QUEUE ,
			  Frontier::STACK ,     Frontier::DEQUE };
 ListGraph< D > h( 5 );  // 0 -> 1 -> 2, 0 -> 2, 0 -> 3 -> 2; 4 alone
 h.insertEdge( 0 , 1 , big );
 h.insertEdge( 1 , 2 , big );
 h.insertEdge( 0 , 2 , D( big + big ) );
 h.insertEdge( 0 , 3 , D( 1 ) );
 h.insertEdge( 3 , 2 , D( big + big - D( 1 ) ) );
 const D INF = infinity< D >();
 for( Frontier f : all ) {
  const auto R = shortestPaths( h , 0 , f );
  CHECK( isShortestPathTree( h , 0 , R ) && R.d[ 0 ] == D( 0 ) &&
	 R.d[ 1 ] == big && R.d[ 2 ] == D( big + big ) && R.d[ 3 ] == D( 1 ) &&
	 R.d[ 4 ] == INF && R.T[ 4 ] < 0 );
  }
 const auto A = dagShortestPaths( h , 0 );
 CHECK( A.d[ 2 ] == D( big + big ) && A.d[ 4 ] == INF &&
	isShortestPathTree( h , 0 , A ) );
 const auto F = floydWarshall( h );
 CHECK( ! F.negativeCycle && F.d[ 0 ][ 2 ] == D( big + big ) &&
	F.d[ 3 ][ 2 ] == D( big + big - D( 1 ) ) && F.d[ 2 ][ 0 ] == INF &&
	F.d[ 4 ][ 0 ] == INF && F.d[ 1 ][ 2 ] == big );
 for( int u = 0 ; u < 5 ; ++u )
  CHECK( shortestPaths( h , u , Frontier::HEAP ).d == F.d[ u ] );
 }

static_assert( infinity< int >() == std::numeric_limits< int >::max() &&
	       infinity< unsigned >() == ~0u &&
	       infinity< double >() ==
		 std::numeric_limits< double >::infinity() &&
	       infinity< float >() > std::numeric_limits< float >::max() );

ADS_TEST( "shortest-paths-extremes" )
{
 const int half = std::numeric_limits< int >::max() / 2;  // 2 half < INT_MAX
 checkPathsExtremes< int >( half );
 checkPathsExtremes< unsigned >( std::numeric_limits< unsigned >::max() / 2 );
 checkPathsExtremes< long long >( std::numeric_limits< long long >::max() /
				  2 );
 checkPathsExtremes< float >( 1e37f );
 checkPathsExtremes< double >( 1e307 );
 // a fractional weight, and a path of float that loses the 1 of its edge
 ListGraph< double > d( 3 );
 d.insertEdge( 0 , 1 , 0.1 );
 d.insertEdge( 1 , 2 , 0.2 );
 d.insertEdge( 0 , 2 , 0.30000000000000004 );
 for( Frontier f : { Frontier::HEAP , Frontier::QUEUE , Frontier::DEQUE } )
  CHECK( isShortestPathTree( d , 0 , shortestPaths( d , 0 , f ) ) );
 }

// the minimum spanning trees: Kruskal and Prim with each priority queue
// audited by the property of the cycles; the preconditions violated
ADS_TEST( "spanning-tree" )
{
 std::mt19937 g( 6 );
 for( int t = 0 ; t < 10 ; ++t ) {
  const auto h = random_graph< ListGraph< long > >( 30 , false , 20 , 0 , 50 ,
						    g );
  const auto T = kruskal( h );
  CHECK( isMinimumSpanningForest( h.bound() , edges( h ) , T ) );
  CHECK( kruskal( h , 51 ).size() == T.size() );  // by counting
  for( Frontier f : { Frontier::LIST , Frontier::HEAP , Frontier::FIBONACCI } )
   ( void )prim( h , 0 , f );  // audited
  auto E = edges( h );       // T and one more edge: a cycle
  for( const auto & e : E )
   if( std::find( T.begin() , T.end() , e ) == T.end() ) {
    auto U = T;
    U.push_back( e );
    CHECK( ! isMinimumSpanningForest( h.bound() , E , U ) );
    break;
    }
  }
 const auto o = random_graph< ListGraph< long > >( 5 , true , 50 , 1 , 9 , g );
 CHECK_THROWS( ( void )edges( o ) , contract_violation );
 CHECK_THROWS( ( void )prim( o , 0 ) , contract_violation );
 ListGraph< long > u( 3 , false );
 u.insertEdge( 0 , 1 , 5 );
 CHECK_THROWS( ( void )prim( u , 3 ) , contract_violation );
 CHECK_THROWS( ( void )prim( u , 0 , Frontier::QUEUE ) , contract_violation );
 using WE = std::vector< WeightedEdge< long > >;
 CHECK_THROWS( ( void )kruskal( 2 , WE{ { 0 , 2 , 1 } } ) ,
	       contract_violation );
 CHECK_THROWS( ( void )kruskal( 2 , WE{ { 0 , 1 , 7 } } , 5 ) ,
	       contract_violation );
 }

// the maximum flow: the three ways agree with the capacity of the minimum
// cut, the circulations audited; the preconditions violated
ADS_TEST( "max-flow" )
{
 CHECK_THROWS( FlowNetwork( -1 ) , contract_violation );
 FlowNetwork N( 3 );
 CHECK_THROWS( N.addEdge( 0 , 1 , -1 ) , contract_violation );
 CHECK_THROWS( N.addEdge( 0 , 3 , 1 ) , contract_violation );
 CHECK_THROWS( N.maxFlow( 1 , 1 ) , contract_violation );
 CHECK_THROWS( ( void )N.flow( 0 ) , contract_violation );
 CHECK_THROWS( ( void )N.minCut( 5 ) , contract_violation );
 std::mt19937 g( 7 );
 for( int t = 0 ; t < 30 ; ++t ) {
  const int n = 2 + int( g() % 10 );
  std::vector< std::tuple< int , int , long > > E;
  for( int k = 0 ; k < 3 * n ; ++k ) {
   const int u = int( g() % n ) , v = int( g() % n );
   if( u != v )
    E.emplace_back( u , v , long( g() % 10 ) );
   }
  long ref = -1;
  for( Augment a : { Augment::FORD_FULKERSON , Augment::EDMONDS_KARP ,
		     Augment::DINIC , Augment::PUSH_RELABEL } ) {
   FlowNetwork F( n );
   std::vector< int > id;
   for( auto [ u , v , c ] : E )
    id.push_back( F.addEdge( u , v , c ) );
   const long f = F.maxFlow( 0 , n - 1 , a );
   const auto S = F.minCut( 0 );
   long cut = 0;
   for( std::size_t k = 0 ; k < E.size() ; ++k )
    if( S[ std::get< 0 >( E[ k ] ) ] && ! S[ std::get< 1 >( E[ k ] ) ] )
     cut += std::get< 2 >( E[ k ] );
   CHECK( f == cut && ( ref < 0 || f == ref ) );
   ref = f;
   }
  std::vector< BoundedEdge > B;
  for( auto [ u , v , c ] : E )
   B.push_back( { u , v , c / 3 , c } );
  std::vector< long long > flows;
  ( void )feasibleCirculation( n , B , &flows );  // audited
  }
 CHECK_THROWS( ( void )feasibleCirculation( 2 , { { 0 , 2 , 0 , 1 } } ) ,
	       contract_violation );
 }

// the maximum flow near LLONG_MAX, by each way: two parallel edges of
// LLONG_MAX / 2 (a flow of LLONG_MAX - 1), an edge of LLONG_MAX alone, three
// paths of LLONG_MAX / 3 through a middle layer whose entry is unbounded,
// and a flow that LLONG_MAX - 1 bounds at the sink; the cut of the same
// capacity, and the flows within the capacities
ADS_TEST( "max-flow-extremes" )
{
 const long long M = std::numeric_limits< long long >::max();
 using Edges = std::vector< std::tuple< int , int , long long > >;
 const std::vector< std::tuple< int , Edges , long long > > cases = {
  { 2 , { { 0 , 1 , M / 2 } , { 0 , 1 , M / 2 } } , 2 * ( M / 2 ) } ,
  { 2 , { { 0 , 1 , M } } , M } ,
  { 3 , { { 0 , 1 , M } , { 1 , 2 , M } } , M } ,
  { 5 ,
    { { 0 , 1 , M } ,
      { 0 , 2 , M } ,
      { 0 , 3 , M } ,
      { 1 , 4 , M / 3 } ,
      { 2 , 4 , M / 3 } ,
      { 3 , 4 , M / 3 } } ,
    3 * ( M / 3 ) } ,
  { 4 ,
    { { 0 , 1 , M } ,
      { 0 , 2 , M } ,
      { 1 , 2 , M } ,
      { 1 , 3 , M / 2 } ,
      { 2 , 3 , M / 2 } } ,
    2 * ( M / 2 ) }
  };
 for( const auto & [ n , E , value ] : cases )
  for( Augment a : { Augment::FORD_FULKERSON , Augment::EDMONDS_KARP ,
		     Augment::DINIC , Augment::PUSH_RELABEL } ) {
   FlowNetwork F( n );
   for( const auto & [ u , v , c ] : E )
    F.addEdge( u , v , c );
   CHECK( F.maxFlow( 0 , n - 1 , a ) == value );
   const auto S = F.minCut( 0 );
   long long cut = 0;
   for( std::size_t k = 0 ; k < E.size() ; ++k ) {
    CHECK( F.flow( 2 * int( k ) ) >= 0 &&
	   F.flow( 2 * int( k ) ) <= std::get< 2 >( E[ k ] ) );
    if( S[ std::get< 0 >( E[ k ] ) ] && ! S[ std::get< 1 >( E[ k ] ) ] )
     cut += std::get< 2 >( E[ k ] );
    }
   CHECK( cut == value );
   CHECK( F.maxFlow( 0 , n - 1 , a ) == 0 );  // nothing more
   }
 }

// the Eulerian cycles of random unions of cycles, audited; an unoriented
// graph with no edge, and a start that is not a node refused
ADS_TEST( "eulerian" )
{
 std::mt19937 g( 8 );
 for( int t = 0 ; t < 30 ; ++t ) {
  const int n = 3 + int( g() % 8 );
  ListGraph<> h( n );
  for( int c = 0 ; c < 3 ; ++c ) {  // a cycle on a random subset
   std::vector< int > S( n );
   std::iota( S.begin() , S.end() , 0 );
   std::shuffle( S.begin() , S.end() , g );
   S.resize( 2 + g() % ( n - 1 ) );
   bool fresh = true;
   for( std::size_t i = 0 ; i < S.size() ; ++i )
    fresh = fresh && ! h.hasEdge( S[ i ] , S[ ( i + 1 ) % S.size() ] );
   if( fresh )
    for( std::size_t i = 0 ; i < S.size() ; ++i )
     h.insertEdge( S[ i ] , S[ ( i + 1 ) % S.size() ] );
   }
  const auto c = eulerianCycle( h );
  if( c )
   CHECK( isEulerianCycle( h , *c ) );
  }
 ListGraph<> u( 3 , false );
 CHECK( eulerianCycle( u )->empty() );
 CHECK_THROWS( ( void )eulerianTrail( u , 3 ) , contract_violation );
 ListGraph<> d( 3 );
 d.insertEdge( 0 , 1 );
 d.insertEdge( 1 , 0 );
 CHECK( ! isEulerianCycle( d , { 0 , 1 , 0 , 1 , 0 } ) );
 CHECK( isEulerianCycle( d , { 1 , 0 , 1 } ) );
 }

// the graph with pointers: nil and the nodes of another graph refused,
// random insertions and deletions against a set of pairs
ADS_TEST( "pointer-graph" )
{
 PointerGraph< int > G , H;
 auto a = G.insertNode( 0 ) , b = G.insertNode( 1 );
 auto x = H.insertNode( 9 );
 CHECK_THROWS( G.insertEdge( a , nullptr ) , contract_violation );
 CHECK_THROWS( G.insertEdge( a , x ) , contract_violation );  // foreign
 CHECK_THROWS( G.dfs( nullptr , []( auto * ) { } ) , contract_violation );
 CHECK_THROWS( ( void )G.deleteNode( x ) , contract_violation );
 G.insertEdge( a , b );
 CHECK( G.hasEdge( a , b ) && a->degree == 1 && b->degree == 1 );
 std::mt19937 g( 9 );
 std::vector< PointerGraph< int >::Node * > V = { a , b };
 for( int i = 2 ; i < 12 ; ++i )
  V.push_back( G.insertNode( i ) );
 std::set< std::pair< int , int > > E = { { 0 , 1 } };
 for( int op = 0 ; op < 500 ; ++op ) {
  const int u = int( g() % V.size() ) , v = int( g() % V.size() );
  if( g() % 2 ) {
   G.insertEdge( V[ u ] , V[ v ] );
   E.insert( { u , v } );
   }
  else {
   G.deleteEdge( V[ u ] , V[ v ] );
   E.erase( { u , v } );
   }
  }
 for( std::size_t u = 0 ; u < V.size() ; ++u )
  for( std::size_t v = 0 ; v < V.size() ; ++v )
   CHECK( G.hasEdge( V[ u ] , V[ v ] ) ==
	  bool( E.count( { int( u ) , int( v ) } ) ) );
 G.forceDeleteNode( V[ 3 ] );
 CHECK( G.n() == 11 );
 using N = PointerGraph< int >::Node;
 CHECK_THROWS( ( void )G.hasEdge( nullptr , a ) , contract_violation );
 CHECK_THROWS( ( void )G.hasEdge( a , ( N * )nullptr ) , contract_violation );
 CHECK_THROWS( G.insertEdge( nullptr , a ) , contract_violation );
 CHECK_THROWS( G.deleteEdge( a , nullptr ) , contract_violation );
 CHECK_THROWS( G.deleteEdge( nullptr , a ) , contract_violation );
 CHECK_THROWS( ( void )G.deleteNode( nullptr ) , contract_violation );
 CHECK_THROWS( G.forceDeleteNode( nullptr ) , contract_violation );
 CHECK_THROWS( ( void )G.adjacent( nullptr ) , contract_violation );
 CHECK_THROWS( G.bfs( nullptr , []( auto * ) { } ) , contract_violation );
 PointerGraph< int > One;  // one node, no edge
 auto o = One.insertNode( 7 );
 int seen = 0;
 One.dfs( o , [ & ]( auto * ) { ++seen; } );
 One.bfs( o , [ & ]( auto * ) { ++seen; } );
 CHECK( seen == 2 && One.adjacent( o ).empty() && One.deleteNode( o ) &&
	One.n() == 0 );
 }

// the other headers of graphs, each bound just inside and just outside:
// the nodes -1 and n of the array graph, the flow network, the paths, the
// grids, the matchings; the unoriented graphs refused where an oriented
// one is needed and vice versa; the trees with no node, a cycle and a
// disconnected graph; the decrease of a capacity on an edge of capacity
// 0, s = t, u = v; the bounds of the grid at -1 and at the size, a source
// on a wall; one node, no edge, the empty grid
ADS_TEST( "other-graphs" )
{
 using E = std::vector< std::tuple< int , int , int > >;
 const ArrayGraph< int > a( 3 , E{ { 0 , 2 , 5 } } ) , a0( 0 , E{} );
 const auto none1 = []( const auto & ) { };
 const auto none2 = []( const auto &... ) { };
 a.forEachAdj( 2 , none1 );
 a.forEachEdge( 0 , none2 );
 CHECK( a.neighbors( 0 ).size() == 1 && a.neighbors( 2 ).empty() &&
	a0.n() == 0 );
 CHECK_THROWS( a.forEachAdj( 3 , none1 ) , contract_violation );
 CHECK_THROWS( a.forEachEdge( -1 , none2 ) , contract_violation );
 CHECK_THROWS( ( void )a.neighbors( 3 ) , contract_violation );
 CHECK_THROWS( ( void )a0.adj( 0 ) , contract_violation );
 CHECK_THROWS( ( ArrayGraph< int >( 2 , E{ { -1 , 0 , 1 } } ) ) ,
	       contract_violation );

 ListGraph<> d( 3 ) , u( 3 , false ) , one( 1 ) , none( 0 );
 d.insertEdge( 0 , 1 );
 d.insertEdge( 1 , 2 );
 u.insertEdge( 0 , 1 );
 u.insertEdge( 1 , 2 );
 CHECK_THROWS( ( void )adjFromIncidence( incidence( d ) , 3 , true ) ,
	       contract_violation );
 CHECK_THROWS( ( void )adjFromIncidence( incidence( d ) , -1 , true ) ,
	       contract_violation );
 CHECK( adjFromIncidence( incidence( d ) , 2 , true ).empty() &&
	adjFromIncidence( incidence( u ) , 2 , false ).size() == 1 );
 CHECK_THROWS( ( void )genericVisit( d , 3 , Choice::NEWEST ) ,
	       contract_violation );
 ( void )genericVisit( one , 0 , Choice::OLDEST );
 DfsSchema< ListGraph<> > D( d );
 D.visitAll( none2 );
 CHECK( D.ft( 2 ) > 0 && D.dt( 0 ) > 0 );
 CHECK_THROWS( ( void )D.ft( 3 ) , contract_violation );
 CHECK_THROWS( ( void )D.ft( -1 ) , contract_violation );
 CHECK_THROWS( D.visit( 1 , none2 ) , contract_violation );  // visited
 CHECK_THROWS( ( void )path( -1 , 0 , std::vector< int >( 3 , NIL ) ) ,
	       contract_violation );
 CHECK( path( 0 , 0 , std::vector< int >( 1 , NIL ) ) ==
	std::vector< int >( { 0 } ) );

 FlowNetwork F( 2 ) , F0( 0 );
 const int e = F.addEdge( 0 , 1 , 0 );  // capacity 0: just inside
 CHECK( F.maxFlow( 0 , 1 ) == 0 && F.capacity( e ) == 0 && F.flow( e ) == 0 );
 CHECK_THROWS( ( void )F.capacity( e + 2 ) , contract_violation );
 CHECK_THROWS( ( void )F.capacity( -1 ) , contract_violation );
 CHECK_THROWS( ( void )F.flow( -1 ) , contract_violation );
 CHECK_THROWS( F.addEdge( -1 , 0 , 1 ) , contract_violation );
 CHECK_THROWS( F.maxFlow( 0 , 2 ) , contract_violation );
 CHECK_THROWS( F.maxFlow( -1 , 1 ) , contract_violation );
 CHECK_THROWS( ( void )F.minCut( -1 ) , contract_violation );
 CHECK_THROWS( F0.addEdge( 0 , 0 , 1 ) , contract_violation );
 CHECK_THROWS( ( void )feasibleCirculation( -1 , {} ) , contract_violation );
 CHECK_THROWS( ( void )feasibleCirculation( 2 , { { -1 , 0 , 0 , 1 } } ) ,
	       contract_violation );
 CHECK( feasibleCirculation( 0 , {} ) &&
	feasibleCirculation( 2 , { { 0 , 1 , 0 , 1 } } ) &&
	! feasibleCirculation( 2 , { { 0 , 1 , 1 , 1 } } ) );

 CHECK_THROWS( ( void )edgeDisjointPaths( d , 0 , 0 ) , contract_violation );
 CHECK_THROWS( ( void )edgeDisjointPaths( d , 0 , 3 ) , contract_violation );
 CHECK_THROWS( ( void )edgeDisjointPaths( d , 0 , 2 , -1 ) ,
	       contract_violation );
 CHECK( edgeDisjointPaths( d , 0 , 2 , 0 ).empty() &&
	edgeDisjointPaths( d , 0 , 2 ).size() == 1 &&
	edgeDisjointPaths( d , 2 , 0 ).empty() );
 using M = std::vector< std::vector< long > >;
 M c = { { 0 , 1 } , { 0 , 0 } } , f = { { 0 , 1 } , { -1 , 0 } };
 CHECK_THROWS( ( void )decreaseCapacity( c , f , 0 , 0 , 0 , 1 ) ,
	       contract_violation );
 CHECK_THROWS( ( void )decreaseCapacity( c , f , 0 , 1 , 1 , 1 ) ,
	       contract_violation );
 CHECK_THROWS( ( void )decreaseCapacity( c , f , 0 , 1 , 1 , 0 ) ,
	       contract_violation );  // capacity 0
 CHECK_THROWS( ( void )decreaseCapacity( c , f , 0 , 2 , 0 , 1 ) ,
	       contract_violation );
 M ragged = { { 0 , 1 } };
 CHECK_THROWS( ( void )decreaseCapacity( ragged , f , 0 , 1 , 0 , 1 ) ,
	       contract_violation );
 M fbad = { { 0 , 0 } , { 0 , 0 } };  // not a maximum flow
 CHECK_THROWS( ( void )decreaseCapacity( c , fbad , 0 , 1 , 0 , 1 ) ,
	       contract_violation );
 CHECK( decreaseCapacity( c , f , 0 , 1 , 0 , 1 ) == CapacityDecrease::PATH &&
	c[ 0 ][ 1 ] == 0 && f[ 0 ][ 1 ] == 0 );

 const auto free = []( GridCell ) { return( true ); };
 const auto wall = []( GridCell x ) { return( x != GridCell( 0 , 0 ) ); };
 CHECK( gridDistances( 0 , 0 , {} , free ).empty() );
 CHECK( gridDistances( 2 , 2 , { { 1 , 1 } } , free )[ 0 ][ 0 ] == 2 );
 CHECK_THROWS( gridDistances( -1 , 2 , {} , free ) , contract_violation );
 CHECK_THROWS( gridDistances( 2 , 2 , { { 2 , 0 } } , free ) ,
	       contract_violation );
 CHECK_THROWS( gridDistances( 2 , 2 , { { 0 , -1 } } , free ) ,
	       contract_violation );
 CHECK_THROWS( gridDistances( 2 , 2 , { { 0 , 0 } } , wall ) ,
	       contract_violation );
 CHECK( gridDistance( 2 , 2 , { 0 , 0 } , { 0 , 0 } , free ) == 0 &&
	gridDistance( 1 , 3 , { 0 , 0 } , { 0 , 2 } , free ) == 2 &&
	gridDistance( 2 , 2 , { 0 , 1 } , { 0 , 0 } , wall ) == INF );
 CHECK_THROWS( gridDistance( 2 , 2 , { 0 , 0 } , { 2 , 2 } , free ) ,
	       contract_violation );
 CHECK_THROWS( gridDistance( 2 , 2 , { 0 , 0 } , { 1 , 1 } , wall ) ,
	       contract_violation );
 CHECK_THROWS( gridDistance( 2 , -2 , { 0 , 0 } , { 0 , 0 } , free ) ,
	       contract_violation );
 std::vector< std::vector< int > > P = { { 1 , 1 } , { 2 , 1 } } ,
				   R = { { 1 , 1 } , { 1 } };
 CHECK( floodFill( P , 0 , 0 , 1 ) == 0 && floodFill( P , 1 , 1 , 3 ) == 3 &&
	P[ 1 ][ 0 ] == 2 );
 CHECK_THROWS( floodFill( P , 2 , 0 , 5 ) , contract_violation );
 CHECK_THROWS( floodFill( P , 0 , -1 , 5 ) , contract_violation );
 CHECK_THROWS( floodFill( R , 0 , 0 , 5 ) , contract_violation );
 CHECK( knightDistance( 1 , { 0 , 0 } , { 0 , 0 } ) == 0 &&
	knightDistance( 2 , { 0 , 0 } , { 1 , 1 } ) == INF &&
	knightDistance( 3 , { 0 , 0 } , { 2 , 1 } ) == 1 );
 CHECK_THROWS( knightDistance( 0 , { 0 , 0 } , { 0 , 0 } ) ,
	       contract_violation );
 CHECK_THROWS( knightDistance( 3 , { 0 , 0 } , { 3 , 0 } ) ,
	       contract_violation );

 using A = std::vector< std::vector< int > >;
 using L = std::vector< long long >;
 CHECK( bipartiteBMatching( A{} , 0 , L{} , L{} ).empty() );
 CHECK( bipartiteBMatching( A{ { 0 } } , 1 , L{ 0 } , L{ 1 } ).empty() &&
	bipartiteBMatching( A{ { 0 } } , 1 , L{ 2 } , L{ 2 } ).size() == 1 );
 CHECK_THROWS( ( void )bipartiteBMatching( A{ { 0 } } , -1 , L{ 1 } , L{} ) ,
	       contract_violation );
 CHECK_THROWS( ( void )bipartiteBMatching( A{ { 0 } } , 1 , L{} , L{ 1 } ) ,
	       contract_violation );
 CHECK_THROWS( ( void )bipartiteBMatching( A{ { 0 } } , 1 , L{ 1 } , L{} ) ,
	       contract_violation );
 CHECK_THROWS( ( void )bipartiteBMatching( A{ { 0 } } , 1 , L{ -1 } ,
					   L{ 1 } ) ,
	       contract_violation );
 CHECK_THROWS( ( void )bipartiteBMatching( A{ { 1 } } , 1 , L{ 1 } , L{ 1 } ) ,
	       contract_violation );
 CHECK_THROWS( ( void )bipartiteBMatching( A{ { -1 } } , 1 , L{ 1 } ,
					   L{ 1 } ) ,
	       contract_violation );
 CHECK_THROWS( ( void )bipartiteBMatching( A{ { 0 } } , 1 , L{ 1 } ,
					   L{ -1 } ) ,
	       contract_violation );
 using WE = std::vector< std::tuple< int , int , long > >;
 CHECK( maxWeightMatching( 0 , WE{} ).first == 0 &&
	maxWeightMatching( 2 , WE{ { 0 , 1 , 4 } } ).first == 4 );
 CHECK_THROWS( ( void )maxWeightMatching( -1 , WE{} ) , contract_violation );
 CHECK_THROWS( ( void )maxWeightMatching( 2 , WE{ { 0 , 2 , 1 } } ) ,
	       contract_violation );
 CHECK_THROWS( ( void )maxWeightMatching( 2 , WE{ { -1 , 0 , 1 } } ) ,
	       contract_violation );

 CHECK_THROWS( ( void )countShortestPaths( d , 3 ) , contract_violation );
 CHECK( countShortestPaths( d , 0 )[ 2 ] == 1 &&
	countShortestPaths( d , 2 )[ 0 ] == 0 );
 CHECK_THROWS( ( void )multiSourceDistance( d , { 0 , 3 } ) ,
	       contract_violation );
 CHECK( multiSourceDistance( d , {} ).first[ 0 ] == INF );
 CHECK_THROWS( ( void )setDistance( d , { true } , { false , false , true } ) ,
	       contract_violation );
 CHECK(
   setDistance( d , { true , false , false } ,
		{ false , false , true } ) == 2 &&
   setDistance( d , { false , false , false } ,
		{ true , true , true } ) == INF );
 ListGraph<> cyc( 2 );
 cyc.insertEdge( 0 , 1 );
 cyc.insertEdge( 1 , 0 );
 CHECK_THROWS( ( void )longestPathLayering( cyc ) , contract_violation );
 CHECK_THROWS( ( void )dagLongestPaths( cyc ) , contract_violation );
 CHECK( longestPathLayering( none ).empty() &&
	dagLongestPaths( none ).empty() );
 CHECK_THROWS( simpleCycles( u , 0 , none1 ) , contract_violation );
 CHECK_THROWS( simpleCycles( d , 3 , none1 ) , contract_violation );
 int cycles = 0;
 simpleCycles( cyc , 0 , [ & ]( const auto & ) { ++cycles; } );
 CHECK( cycles == 1 );
 using V = std::vector< long >;
 CHECK( refuelingStops( V{} , 0L , 0L ) && ! refuelingStops( V{} , 1L , 0L ) &&
	refuelingStops( V{ 5 } , 10L , 5L )->size() == 1 );
 CHECK_THROWS( ( void )refuelingStops( V{} , -1L , 0L ) , contract_violation );
 CHECK_THROWS( ( void )refuelingStops( V{} , 1L , -1L ) , contract_violation );
 CHECK_THROWS( ( void )refuelingStops( V{ 11 } , 10L , 5L ) ,
	       contract_violation );
 CHECK_THROWS( ( void )refuelingStops( V{ 3 , 2 } , 10L , 5L ) ,
	       contract_violation );
 CHECK_THROWS( ( void )refuelingStops( V{ -1 } , 10L , 5L ) ,
	       contract_violation );

 CHECK_THROWS( ( void )isTree( d ) , contract_violation );
 CHECK_THROWS( ( void )isTree( none ) , contract_violation );
 ListGraph<> u1( 1 , false ) , u2( 2 , false ) , tri( 3 , false );
 tri.insertEdge( 0 , 1 );
 tri.insertEdge( 1 , 2 );
 tri.insertEdge( 2 , 0 );
 CHECK( isTree( u1 ) && ! isTree( u2 ) && isTree( u ) && ! isTree( tri ) );
 CHECK_THROWS( ( void )diameter( none ) , contract_violation );
 CHECK_THROWS( ( void )diameter( u2 ) , contract_violation );  // apart
 CHECK_THROWS( ( void )diameter( d ) , contract_violation );   // not all
 CHECK( diameter( u1 ) == 0 && diameter( u ) == 2 );
 CHECK_THROWS( ( void )treeDiameter( tri ) , contract_violation );
 CHECK( treeDiameter( u1 ) == 0 && treeDiameter( u ) == 2 );
 CHECK_THROWS( ( void )treeVertexCover( d ) , contract_violation );
 CHECK_THROWS( ( void )treeVertexCover( tri ) , contract_violation );
 CHECK( treeVertexCover( u1 ).empty() && treeVertexCover( u ).size() == 1 );
 CHECK_THROWS( ( void )countTriangles( d ) , contract_violation );
 CHECK( countTriangles( tri ) == 1 && countTriangles( u1 ) == 0 );
 CHECK_THROWS( ( void )twoColoring( d ) , contract_violation );
 CHECK( ! twoColoring( tri ) && twoColoring( u ) &&
	twoColoring( ListGraph<>( 0 , false ) ) );
 CHECK_THROWS( ( void )universalSink(
		 std::vector< std::vector< int > >{ { 0 , 1 } , { 0 } } ) ,
	       contract_violation );
 CHECK( universalSink( std::vector< std::vector< int > >{ { 0 } } ) == 0 &&
	universalSink(
	  std::vector< std::vector< int > >{ { 0 , 1 } , { 0 , 0 } } ) == 1 );
 CHECK_THROWS( ( void )uniqueTopologicalOrder( u ) , contract_violation );
 CHECK( uniqueTopologicalOrder( d ) && ! uniqueTopologicalOrder( cyc ) &&
	uniqueTopologicalOrder( none ) );
 }


// Floyd-Warshall on parallel arcs, which a StaticGraph allows: the
// lightest copy in either order, against the prototype on every source of
// random multigraphs; the audit refuses a matrix that took the heavier
// copy, which it read from the graph and not from a matrix of its own; on
// the complete digraph of 34 nodes and costs -1 the rounds stop at the
// negative cycle with every entry the cost of a path or of two, while the
// n rounds would reach about -2^33 and overflow an int
ADS_TEST( "all-pairs-parallel" )
{
 using E = std::vector< std::tuple< int , int , long long > >;
 for( const E & A :
      { E{ { 0 , 1 , 5 } , { 0 , 1 , 1 } } ,
	E{ { 0 , 1 , 1 } , { 0 , 1 , 5 } } } ) {
  const StaticGraph< long long > g( 2 , A , true );
  const auto R = floydWarshall( g );
  CHECK( ! R.negativeCycle && R.d[ 0 ][ 1 ] == 1 && R.p[ 0 ][ 1 ] == 0 );
  auto bad = R;
  bad.d[ 0 ][ 1 ] = 5;  // the heavier copy
  CHECK( ! detail::allPairsOk( g , bad ) );
  bad = R;
  bad.d[ 0 ][ 1 ] = 0;  // below every copy: no edge realizes it
  CHECK( ! detail::allPairsOk( g , bad ) );
  }
 std::mt19937 g( 62 );
 for( int t = 0 ; t < 20 ; ++t ) {
  const int n = 2 + int( g() % 10 );
  E A;
  for( int k = 0 ; k < 4 * n ; ++k ) {
   const int u = int( g() % unsigned( n ) ) , v = int( g() % unsigned( n ) );
   if( u != v )
    A.push_back( { u , v , 1 + ( long long )( g() % 20 ) } );
   }
  const StaticGraph< long long > h( n , A , true );
  const auto R = floydWarshall( h );
  for( int u = 0 ; u < n ; ++u )
   CHECK( shortestPaths( h , u , Frontier::QUEUE ).d == R.d[ u ] );
  }
 const int n = 34;
 ListGraph< int > K( n );
 for( int u = 0 ; u < n ; ++u )
  for( int v = 0 ; v < n ; ++v )
   if( u != v )
    K.insertEdge( u , v , -1 );
 const auto C = floydWarshall( K );
 CHECK( C.negativeCycle );
 for( int u = 0 ; u < n ; ++u )
  for( int v = 0 ; v < n ; ++v )
   CHECK( C.d[ u ][ v ] >= -2 * n );
 }

// Kruskal by counting on weights that are not integers: 0.9 and 0.5 in the
// bucket [ 0 , 1 ) give the lighter edge, and random weights in [ 0 , k )
// give the forest of the sort
ADS_TEST( "kruskal-buckets" )
{
 using WE = std::vector< WeightedEdge< double > >;
 const auto T = kruskal( 2 , WE{ { 0 , 1 , 0.9 } , { 0 , 1 , 0.5 } } , 1 );
 CHECK( T.size() == 1 && T[ 0 ].w == 0.5 );
 std::mt19937 g( 85 );
 std::uniform_real_distribution< double > w( 0 , 4 );
 for( int t = 0 ; t < 50 ; ++t ) {
  const int n = 2 + int( g() % 30 );
  WE A;
  for( int k = 0 ; k < 3 * n ; ++k )
   A.push_back(
     { int( g() % unsigned( n ) ) , int( g() % unsigned( n ) ) , w( g ) } );
  double a = 0 , b = 0;
  for( const auto & e : kruskal( n , A , 4 ) )
   a += e.w;
  for( const auto & e : kruskal( n , A ) )
   b += e.w;
  CHECK( a == b );
  }
 }

/// whether the flow of N is conserved at every node but s and t, and the
/// net flow into each node
std::pair< bool , std::vector< long long > > flowOf( const FlowNetwork & N ,
						    int s , int t )
{
 std::vector< long long > in( std::size_t( N.n() ) , 0 );
 for( int e = 0 ; e < N.places() ; e += 2 ) {
  in[ std::size_t( N.head( e ) ) ] += N.flow( e );
  in[ std::size_t( N.tail( e ) ) ] -= N.flow( e );
  }
 for( int v = 0 ; v < N.n() ; ++v )
  if( ( v != s ) && ( v != t ) && ( in[ std::size_t( v ) ] != 0 ) )
   return( std::pair( false , in ) );
 return( std::pair( true , in ) );
 }

// a maximum flow for other ends than those of the flow there is: 0 -> 1 ->
// 2 of capacity 1, the flow to 1 and then to 2; random networks solved for
// ( 0 , 3 ) and then for ( 1 , 2 ), by every way, against a fresh network,
// the flow conserved but at the new ends; a flow given by assignFlow()
// that is not conserved, made a maximum one
ADS_TEST( "max-flow-terminals" )
{
 const Augment all[] = { Augment::FORD_FULKERSON , Augment::EDMONDS_KARP ,
			 Augment::DINIC , Augment::PUSH_RELABEL };
 for( Augment how : all ) {
  FlowNetwork F( 3 );
  F.addEdge( 0 , 1 , 1 );
  F.addEdge( 1 , 2 , 1 );
  CHECK( F.maxFlow( 0 , 1 , how ) == 1 );
  CHECK( F.maxFlow( 0 , 2 , how ) == 1 );
  const auto [ ok , in ] = flowOf( F , 0 , 2 );
  CHECK( ok && ( in[ 2 ] == 1 ) );
  }
 std::mt19937 g( 87 );
 for( int t = 0 ; t < 40 ; ++t ) {
  const int n = 4 + int( g() % 8 );
  std::vector< std::tuple< int , int , long long > > A;
  for( int k = 0 ; k < 4 * n ; ++k )
   A.push_back( { int( g() % unsigned( n ) ) , int( g() % unsigned( n ) ) ,
		  ( long long )( g() % 10 ) } );
  for( Augment how : all ) {
   FlowNetwork N( n ) , M( n );
   for( auto [ u , v , c ] : A ) {
    N.addEdge( u , v , c );
    M.addEdge( u , v , c );
    }
   N.maxFlow( 0 , 3 , how );
   const long long before = flowOf( N , 0 , 3 ).second[ 2 ];
   const long long d = N.maxFlow( 1 , 2 , how );
   const auto [ ok , in ] = flowOf( N , 1 , 2 );
   CHECK( ok && ( in[ 2 ] == M.maxFlow( 1 , 2 , how ) ) );
   CHECK( d == in[ 2 ] - before );  // the change of the net flow into 2
   }
  }
 FlowNetwork F( 4 );  // 0 -> 1 -> 3, 0 -> 2 -> 3, the flow only on 0 -> 1
 F.addEdge( 0 , 1 , 2 );
 F.addEdge( 1 , 3 , 2 );
 F.addEdge( 0 , 2 , 2 );
 F.addEdge( 2 , 3 , 2 );
 F.assignFlow( { 2 , 0 , 0 , 0 } );
 CHECK( F.maxFlow( 0 , 3 ) == 4 );
 const auto [ ok , in ] = flowOf( F , 0 , 3 );
 CHECK( ok && ( in[ 3 ] == 4 ) );
 }

// a negative cycle on every frontier of the prototype, without the audit
// that refused it, and none found where the costs are negative but every
// cycle is not, by potentials; the observer of the shortest paths on a
// path 0 -> 1 -> 2 of unit costs, at the default ratio, after the arc
// 2 -> 1 of cost -5, whose solve from scratch by the heap of its default
// ran on forever
ADS_TEST( "shortest-paths-negative-cycle" )
{
 const Frontier all[] = { Frontier::LIST ,      Frontier::HEAP ,
			  Frontier::FIBONACCI , Frontier::QUEUE ,
			  Frontier::STACK ,     Frontier::DEQUE };
 std::mt19937 g( 156 );
 for( int t = 0 ; t < 20 ; ++t ) {
  const int n = 3 + int( g() % 20 );
  std::vector< long > pi( n );
  for( auto & x : pi )
   x = long( g() % 50 );
  ListGraph< long > h( n );
  for( int u = 0 ; u < n ; ++u )
   for( int v = 0 ; v < n ; ++v )
    if( ( u != v ) && ( g() % 100 < 30 ) )  // w + pi( u ) - pi( v ), w >= 0
     h.insertEdge( u , v , long( g() % 10 ) + pi[ u ] - pi[ v ] );
  const auto ref = shortestPaths( h , 0 , Frontier::QUEUE );
  CHECK( ! ref.negativeCycle );
  for( Frontier f : all ) {
   const auto R = shortestPaths( h , 0 , f );
   CHECK( ! R.negativeCycle && R.d == ref.d );
   }
  const int a = 1 + int( g() % unsigned( n - 1 ) );
  if( ( ref.d[ a ] == infinity< long >() ) || h.hasEdge( a , 0 ) )
   continue;
  h.insertEdge( a , 0 , -ref.d[ a ] - 1 );  // a cycle of cost -1 through 0
  for( Frontier f : all )
   CHECK( shortestPaths( h , 0 , f ).negativeCycle );
  }
 using LG = ListGraph< long long >;
 LG p( 3 );
 p.insertEdge( 0 , 1 , 1 );
 p.insertEdge( 1 , 2 , 1 );
 ShortestPathsObserver< LG > sp( p , 0 );
 Observable< LG , ShortestPathsObserver< LG > > op( p , sp );
 CHECK( sp.distance( 2 ) == 2 );
 op.insertEdge( 2 , 1 , -5 );  // 1 event > 0.25 * 3: from scratch
 CHECK( sp.tree().negativeCycle );
 }

// the costs of an Assignment are of a signed type: an unsigned one, whose
// potentials wrap and whose repair missed the costs lowered below the
// reduced cost 0, is refused; the instance on which it did, signed
template< class W >
concept AssignmentOf = requires { typename Assignment< W >; };

ADS_TEST( "assignment-signed" )
{
 CHECK( AssignmentOf< long long > && AssignmentOf< int > &&
	AssignmentOf< double > && ! AssignmentOf< unsigned > &&
	! AssignmentOf< std::size_t > );
 Assignment< long long > A( 2 , { 3 , 5 , 5 , 3 } );
 CHECK( A.total() == 6 );
 A.setCost( 0 , 1 , 0 );
 A.setCost( 1 , 0 , 0 );
 CHECK( A.total() == 0 && A.column( 0 ) == 1 && A.column( 1 ) == 0 );
 }

// the routing of what setCapacity() leaves by phases of Dinic: random
// networks whose capacities are cut and raised between the solves, the
// value that of a fresh network, the flow conserved, and at most n + 1
// visits in breadth per solve; a chain cut at its middle, whose excess
// and deficit go back to the ends
ADS_TEST( "max-flow-rebalance" )
{
 std::mt19937 g( 63 );
 for( int t = 0 ; t < 30 ; ++t ) {
  const int n = 4 + int( g() % 12 );
  std::vector< std::tuple< int , int , long long > > A;
  for( int k = 0 ; k < 4 * n ; ++k )
   A.push_back( { int( g() % unsigned( n ) ) , int( g() % unsigned( n ) ) ,
		  ( long long )( g() % 20 ) } );
  FlowNetwork N( n );
  std::vector< int > num;
  for( auto [ u , v , c ] : A )
   num.push_back( N.addEdge( u , v , c ) );
  N.maxFlow( 0 , n - 1 );
  for( int r = 0 ; r < 20 ; ++r ) {
   const std::size_t k = g() % A.size();
   std::get< 2 >( A[ k ] ) = ( long long )( g() % 20 );
   N.setCapacity( num[ k ] , std::get< 2 >( A[ k ] ) );
   const std::size_t before = N.rebalanceVisits();
   N.maxFlow( 0 , n - 1 );
   // k = 2 nodes listed, two routings of at most 4 k + n visits
   CHECK( N.rebalanceVisits() - before <= 2 * std::size_t( n + 8 ) );
   FlowNetwork M( n );
   for( auto [ u , v , c ] : A )
    M.addEdge( u , v , c );
   const auto [ ok , in ] = flowOf( N , 0 , n - 1 );
   CHECK( ok && ( in[ std::size_t( n - 1 ) ] == M.maxFlow( 0 , n - 1 ) ) );
   }
  }
 const int n = 1000;  // the chain 0 -> ... -> n - 1 of capacity 10^6
 FlowNetwork C( n );
 std::vector< int > num;
 for( int v = 0 ; v + 1 < n ; ++v )
  num.push_back( C.addEdge( v , v + 1 , 1000000 ) );
 CHECK( C.maxFlow( 0 , n - 1 ) == 1000000 );
 C.setCapacity( num[ n / 2 ] , 1 );
 C.maxFlow( 0 , n - 1 );
 const auto [ ok , in ] = flowOf( C , 0 , n - 1 );
 CHECK( ok && ( in[ std::size_t( n - 1 ) ] == 1 ) &&
	( C.rebalanceVisits() <= 2 * std::size_t( n + 8 ) ) );
 }

// the overflows refused by the contracts: the bounds of
// feasibleCirculation() whose difference or whose sum at a node leaves
// long long; the weights of the matchings beyond the range of the duals;
// the NaN weights of the spanning trees and of the shortest paths; the
// outcome and the node out of range of the observers of the paths
ADS_TEST( "graph-overflows" )
{
 constexpr long long MAX = std::numeric_limits< long long >::max() ,
		     MIN = std::numeric_limits< long long >::min();
 CHECK_THROWS( ( void )feasibleCirculation( 2 , { { 0 , 1 , MIN , MAX } } ) ,
	       contract_violation );
 CHECK_THROWS(
   ( void )feasibleCirculation(
     3 , { { 0 , 1 , MAX / 2 + 1 , MAX } , { 2 , 1 , MAX / 2 + 1 , MAX } } ) ,
   contract_violation );
 CHECK( feasibleCirculation( 2 ,
			     { { 0 , 1 , 0 , MAX } , { 1 , 0 , 0 , MAX } } ) );
 using WE = std::vector< std::tuple< int , int , long long > >;
 using WI = std::vector< std::tuple< int , int , int > >;
 CHECK_THROWS( ( void )minCostPerfectMatching( 2 ,
					       WE{ { 0 , 1 , MAX / 4 } } ) ,
	       contract_violation );
 constexpr int IMAX = std::numeric_limits< int >::max();
 CHECK_THROWS( ( void )minCostPerfectMatching( 2 ,
					       WI{ { 0 , 1 , IMAX / 2 } } ) ,
	       contract_violation );
 CHECK( minCostPerfectMatching( 2 , WI{ { 0 , 1 , 1000 } } ).cost == 1000 );
 CHECK_THROWS( ( void )maxWeightMatchingGalil( 2 ,
					       WE{ { 0 , 1 , MAX / 2 } } ) ,
	       contract_violation );
 CHECK( maxWeightMatchingGalil( 2 , WE{ { 0 , 1 , MAX / 8 } } ).first ==
	MAX / 8 );
 const double nan = std::numeric_limits< double >::quiet_NaN();
 // a StaticGraph, since the invariant of ListGraph compares the weights
 // of the two arcs of an edge, and refuses a NaN first
 const StaticGraph< double > u( 3 , { { 0 , 1 , 1.0 } , { 1 , 2 , nan } } ,
				false );
 CHECK_THROWS( ( void )kruskal( u ) , contract_violation );
 CHECK_THROWS( ( void )prim( u , 0 ) , contract_violation );
 CHECK_THROWS( ( void )shortestPaths( u , 0 , Frontier::HEAP ) ,
	       contract_violation );
 using LG = ListGraph< long long >;
 LG p( 3 );
 p.insertEdge( 0 , 1 , 1 );
 ShortestPathsObserver< LG > sp( p , 0 );
 CHECK( sp.distance( 1 ) == 1 );
 CHECK_THROWS( ( void )sp.distance( 3 ) , contract_violation );
 CHECK_THROWS( ( void )sp.distance( -1 ) , contract_violation );
 CHECK_THROWS( ( void )sp.count( 3 ) , contract_violation );
 }

// the capacities that a long long does not hold, refused by the observer
// of the flows with std::invalid_argument at every level of the contracts:
// a negative one, an unsigned one beyond LLONG_MAX, parallel arcs whose
// total is beyond it; the query after the change that makes them right
// computes from scratch
ADS_TEST( "max-flow-observer-capacities" )
{
 using LG = ListGraph< long long >;
 LG g( 2 );
 g.insertEdge( 0 , 1 , -1 );
 MaxFlowObserver< LG > mf( g , 0 , 1 );
 CHECK_THROWS( ( void )mf.value() , std::invalid_argument );
 using LU = ListGraph< unsigned long long >;
 LU h( 2 );
 h.insertEdge( 0 , 1 , std::numeric_limits< unsigned long long >::max() );
 MaxFlowObserver< LU > mu( h , 0 , 1 );
 CHECK_THROWS( ( void )mu.value() , std::invalid_argument );
 LU k( 2 );
 k.insertEdge( 0 , 1 , 5 );
 MaxFlowObserver< LU > mk( k , 0 , 1 );
 Observable< LU , MaxFlowObserver< LU > > ok( k , mk );
 CHECK( mk.value() == 5 );
 ok.setWeight( 0 , 1 , std::numeric_limits< unsigned long long >::max() );
 CHECK_THROWS( ( void )mk.value() , std::invalid_argument );
 ok.setWeight( 0 , 1 , 7 );
 CHECK( mk.value() == 7 );
 }

// the visits that were quadratic on a star of 2 * 10^5 nodes: the
// transpose of a star into 0, a star out of 0, and the components of the
// star; the check of a tree of the shortest paths on the star out of 0,
// right and wrong
ADS_TEST( "graph-stars" )
{
 // 2 10^5 below the level 3, whose audits of the visits and of the lists
 // take minutes on it (the CI runs the levels 0 and 1 too)
 const int n =
   ADS::test::kAllContracts ? 20000 : ADS::test::scaled( 200000 , 2000 );
 std::vector< std::tuple< int , int , int > > In , Out;
 for( int v = 1 ; v < n ; ++v ) {
  In.emplace_back( v , 0 , v % 7 + 1 );
  Out.emplace_back( 0 , v , v % 7 + 1 );
  }
 const StaticGraph< int > si( n , In , true ) , so( n , Out , true );
 const ListGraph<> t = transpose( si );
 std::vector< int > hit( std::size_t( n ) , 0 );
 t.forEachAdj( 0 , [ & ]( int v ) { ++hit[ std::size_t( v ) ]; } );
 bool in = ( t.n() == n ) && ( t.m() == n - 1 ) && ( hit[ 0 ] == 0 );
 for( int v = 1 ; v < n ; ++v )  // the lists of the leaves are empty
  in = in && ( hit[ std::size_t( v ) ] == 1 ) && ! t.hasEdge( v , 0 );
 CHECK( in );
 CHECK( ! unilaterallyConnected( si ) && ! unilaterallyConnected( so ) );
 auto R = shortestPaths( so , 0 , Frontier::HEAP );
 CHECK( isShortestPathTree( so , 0 , R ) );
 R.d[ std::size_t( n / 2 ) ] += 1;
 CHECK( ! isShortestPathTree( so , 0 , R ) );
 }

// the visits made iterative, on long chains: the diameter of a binary tree
// that is a path, the simple cycles of a cycle; and on small graphs
// against their answers: the depth-first visit of a pointer graph
ADS_TEST( "graph-deep-chains" )
{
 // 10^6 below the level 3, where the audit of each insertion climbs to
 // the root, in Theta( n ) (the CI runs the levels 0 and 1 too)
 const int n =
   ADS::test::kAllContracts ? 20000 : ADS::test::scaled( 1000000 , 2000 );
 auto * root = new BinaryTree< int >( 0 );
 BinaryTree< int > * x = root;
 for( int i = 1 ; i < n ; ++i ) {
  auto * y = new BinaryTree< int >( i );
  if( i % 2 )
   x->insertLeft( y );
  else
   x->insertRight( y );
  x = y;
  }
 CHECK( treeDiameter( root ) == std::pair( n - 1 , n - 1 ) );
 delete root;
 std::vector< std::tuple< int , int , int > > E;
 for( int v = 0 ; v < n ; ++v )
  E.emplace_back( v , ( v + 1 ) % n , 1 );
 const StaticGraph< int > c( n , E );
 long cycles = 0;
 std::size_t length = 0;
 simpleCycles( c , 0 , [ & ]( const auto & C ) {
  ++cycles;
  length = std::size_t( std::ranges::distance( C ) );
  } );
 // the n nodes, s again at the end or not
 CHECK( ( cycles == 1 ) && ( length >= std::size_t( n ) ) &&
	( length <= std::size_t( n + 1 ) ) );
 PointerGraph< int > G;
 std::vector< PointerGraph< int >::Node * > V;
 const int m = 300;
 for( int i = 0 ; i < m ; ++i )
  V.push_back( G.insertNode( i ) );
 for( int i = 0 ; i + 1 < m ; ++i )
  G.insertEdge( V[ i ] , V[ i + 1 ] );
 G.insertEdge( V[ 0 ] , V[ m - 1 ] );  // visited last from 0
 std::vector< int > order;
 G.dfs( V[ 0 ] , [ & ]( PointerGraph< int >::Node * u ) {
  order.push_back( u->label );
  } );
 std::vector< int > chain( m );
 std::iota( chain.begin() , chain.end() , 0 );
 CHECK( order == chain );
 }

}  // end( namespace )

/*--------------------------------------------------------------------------*/
/*---------------------------------- MAIN ----------------------------------*/
/*--------------------------------------------------------------------------*/

int main( int argc , char ** argv )
{
 return( ADS::test::main( argc , argv ) );
 }

/*--------------------------------------------------------------------------*/
/*---------------------- End File contract_graph.cpp -----------------------*/
/*--------------------------------------------------------------------------*/
