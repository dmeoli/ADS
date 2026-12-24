/*--------------------------------------------------------------------------*/
/*---------------------------- File graphs.cpp -----------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * The benchmark of the graph algorithms of the book on the structures of
 * the standard library, of Boost and of this library: each algorithm is
 * the same code [see Visit.h, ShortestPaths.h, MinimumSpanningTree.h], a
 * template on the representation of the graph and on the structures it
 * uses, run three times, once on each family of structures:
 *
 * - std: the rows in a std::vector of std::vectors, std::queue, a
 *   std::set of the pairs ( priority , node ) as the priority queue with
 *   decrease (erase and insert), and no union-find, which the standard
 *   library does not have;
 * - Boost: the compressed_sparse_row_graph of the Boost Graph Library,
 *   boost::queue, the mutable heaps of Boost.Heap (d-ary of arity 2 and 4,
 *   Fibonacci, pairing) and disjoint_sets (the union by rank with the
 *   compression of the paths);
 * - ADS: StaticGraph (the compressed rows, the heads and the weights in
 *   two arrays, and for Dijkstra on IndexedDaryHeap< 4 > also the pairs of
 *   the interleaved layout, against the separate one run again as the row
 *   A/A), ArrayQueue, the priority queues of the book with handles
 *   (HeapPriorityQueue of arity 2 and 4, FibonacciHeapPriorityQueue,
 *   PairingHeap), IndexedDaryHeap, WorkingSetHeap (the heap with the
 *   working-set bound of Haeupler et al.), and MFSet, UnionFind and
 *   DisjointSets.
 *
 * The three graphs hold the same arcs in the same order (the rows sorted
 * by head, the graphs simple), and the priorities are the pairs
 * ( distance , node ), so that every priority queue extracts the same
 * nodes in the same order: the counts of each run (the nodes taken out of
 * the structure, the arcs examined, the decreases of a priority, the
 * merges) are then the same on the three families, and the benchmark
 * stops if they or the results differ. The benchmarks and their cases:
 *
 * - bfs, distance(), the visit in breadth of the book, on random graphs
 *   G( n , 4 n ), square grids, road networks and power-law graphs
 *   (R-MAT, m = 8 n), unoriented, also on PackedGraph (the arcs as the
 *   keys of one compressed packed memory array, F-Graph) with ArrayQueue;
 * - dijkstra, shortestPaths() on a priority queue (Johnson's algorithm in
 *   the book), on the same graphs oriented and on G( n , 16 n ), costs in
 *   [ 1 , 10^5 ], and on two graphs of small working sets: the graph of
 *   Figure 1 of Haeupler et al. (fan: a path of n - t - 1 nodes from the
 *   source, arcs of costs in [ 1 , 3 ], and t = sqrt( n ) arcs from the
 *   source of costs above the length of the path, so that a heap holds t
 *   items while each node of the path is pushed and popped alone) and a
 *   comb (the same path of n / 2 nodes, each with an arc to a leaf of such
 *   a cost, so that the heap grows to n / 2 items);
 * - wsbound, the comparisons of the keys done by the queues of ADS in the
 *   runs of dijkstra on fan, comb, grid and road, against
 *   n + sum( log2 W( v ) ), W( v ) the number of the insertions made from
 *   that of v to its extraction, the term of the bound of Theorem 7.4 of
 *   Haeupler et al. that the heap controls (counts, not times);
 * - bfm, shortestPaths() on a queue (Bellman-Ford-Moore), on the grids
 *   and the road networks;
 * - prim, prim() on a priority queue, on the unoriented graphs;
 * - kruskal, kruskal() on an MFSET, on the unoriented graphs;
 * - scc, scc(), the strongly connected components of the book
 *   (Kosaraju's two visits and the transposed graph), on the oriented
 *   graphs of n / 10 nodes, and the visits of one pass, sccTarjan() and
 *   sccPearce() on the StaticGraph, against strong_components() of the
 *   Boost Graph Library (Tarjan's algorithm on its compressed rows);
 * - bcc, biconnectedComponents(), the blocks and the cut nodes by one
 *   visit in depth with no stack of edges, on the StaticGraph, also with
 *   the block of each arc written out (arcBlocks), on the unoriented graphs,
 *   against biconnected_components() of the Boost Graph Library on its
 *   adjacency_list (the visit of Hopcroft and Tarjan with a stack of
 *   edges), which writes the block of each edge and the cut nodes;
 * - euler, eulerianTrail(), the walk of Hierholzer, on a random closed walk
 *   of 4 n distinct edges among n nodes, oriented and not ("walk" and
 *   "uwalk"), the same code on the three families of graphs (the Boost
 *   Graph Library has no Eulerian trail);
 * - matching, maxCardinalityMatching(), the blossoms of Edmonds, on the
 *   unoriented graphs (G( n , 4 n ), grids, R-MAT), against
 *   MaxMatching of abLEMON (ADS_WITH_LEMON, found by default) on a SmartGraph
 *   and edmonds_maximum_cardinality_matching() of the Boost Graph Library
 *   on its adjacency_list;
 * - wmatching, maxWeightMatching(), the primal-dual blossoms (by default
 *   those of Blossom V on the graph doubled, and maxWeightMatchingGalil(),
 *   those of Galil), on G( n , 4 n ) unoriented with n / 50 nodes and costs
 *   in [ 1 , 10^5 ], against
 *   MaxWeightedMatching of abLEMON and maximum_weighted_matching() of the
 *   Boost Graph Library (within the seconds of ADS_BENCH_TIMEOUT, as in
 *   pmatching);
 * - pmatching, minCostPerfectMatching(), the blossoms of Blossom V with
 *   a tree per free node, on n / 10 nodes: G( n , 4 n ) with a random
 *   perfect matching added, the 6 nearest neighbors of random points and
 *   the grid of an even side, against MaxWeightedPerfectMatching of abLEMON
 *   (the costs negated), maximum_weighted_matching() of the Boost Graph
 *   Library (up to 2000 nodes, the weights a large constant minus the
 *   costs, the process ended if it takes more than the seconds of
 *   ADS_BENCH_TIMEOUT, 300 by default, since before its version 1.87 it
 *   loops on some graphs) and the Blossom V of Kolmogorov, with its
 *   fractional start and with the greedy one, when BLOSSOM5=<dir> gives its
 *   sources (under its licence for research, built for the comparison
 *   only);
 * - union-find, n random merges and n finds on each MFSET;
 * - grid-bfs and grid-dijkstra, distance() and shortestPaths() on an
 *   IndexedDaryHeap of arity 4 on a square map of about n cells, a fifth
 *   of them blocked, the others of cost in [ 1 , 9 ] for grid-dijkstra
 *   (the cost of the cell entered times 5 for a side and 7 for a corner),
 *   with four and with eight moves (no cut corners): the implicit
 *   GridGraph against the StaticGraph of the same grid and, for four moves,
 *   the grid_graph of the Boost Graph Library, whose cells have no cost
 *   and no obstacle of their own, the blocked cells skipped as a
 *   filtered_graph would;
 * - grid-scan, the moves out of every free cell of the same map of unit
 *   costs by forEachEdge(), with four and eight moves: GridGraph against
 *   a plain scan of the vector of the costs and, for four moves, the
 *   grid_graph of Boost.
 *
 * The road networks are those of the 9th DIMACS Implementation Challenge
 * (USA-road-d.NY.gr for n up to 300000, USA-road-d.FLA.gr above) when the
 * directory ADS_DIMACS holds them, with their own n; otherwise points in
 * the unit square joined to their 3 nearest neighbors, costs their
 * distances, whose components are many and small, and whose cells are
 * named "geometric" instead of "road". The visits start at the
 * least node of the largest component, so that they cover it on every
 * graph. Each cell is the median of r runs (of one run, if it takes
 * more than 5 s), in nanoseconds per arc (per operation for union-find),
 * the building of the graphs excluded and that of the structures of the
 * run included; the counts are rows of the benchmark "<bench>:count". The
 * contracts are off (ADS_CONTRACTS=0).
 *
 *   [ ADS_GRAPHS=b1,b2,... ] graphs [ -r runs ] [ -s seed ] n1 n2 ...
 *
 * runs the benchmarks b1, b2, ... only, if ADS_GRAPHS is set.
 *
 * \see D. Chakrabarti, Y. Zhan, C. Faloutsos, R-MAT: a recursive model for
 *      graph mining, Proceedings of the SIAM International Conference on
 *      Data Mining, 442-446, 2004, doi:10.1137/1.9781611972740.43
 * \see C. Demetrescu, A. V. Goldberg, D. S. Johnson (eds.), The Shortest
 *      Path Problem: Ninth DIMACS Implementation Challenge, DIMACS Series
 *      74, AMS, 2009, doi:10.1090/dimacs/074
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

#ifndef ADS_CONTRACTS
 #define ADS_CONTRACTS 0
#endif

#include "Bench.h"

#include "ADS/graph/Biconnectivity.h"
#include "ADS/graph/EulerianCycle.h"
#include "ADS/graph/GridGraph.h"
#include "ADS/graph/Matching.h"
#include "ADS/graph/PerfectMatching.h"
#include "ADS/graph/MinimumSpanningTree.h"
#include "ADS/graph/PackedGraph.h"
#include "ADS/graph/ShortestPaths.h"
#include "ADS/graph/StaticGraph.h"
#include "ADS/graph/Visit.h"
#include "ADS/mfset/MFSet.h"
#include "ADS/mfset/UnionFind.h"
#include "ADS/priority/FibonacciHeapPriorityQueue.h"
#include "ADS/priority/HeapPriorityQueue.h"
#include "ADS/priority/IndexedDaryHeap.h"
#include "ADS/priority/PairingHeap.h"
#include "ADS/priority/WorkingSetHeap.h"
#include "ADS/queue/ArrayQueue.h"

#if __has_include( <lemon/matching.h> ) && \
    ( defined( ADS_HAS_LEMON ) || defined( ADS_WITH_LEMON ) )
 #include <lemon/matching.h>
 #include <lemon/smart_graph.h>
 #define ADS_LEMON_MATCHING 1
#endif

// the Blossom V of Kolmogorov, from the directory of its sources
// (BLOSSOM5=<dir>), under its licence for research: it is built for the
// comparison only, and none of its code is in ADS
#ifdef ADS_HAS_BLOSSOM5
 #include "PerfectMatching.h"
#endif

#if __has_include( <boost/graph/compressed_sparse_row_graph.hpp> )
 #include <boost/property_map/property_map.hpp>
 #include <boost/graph/compressed_sparse_row_graph.hpp>
 #include <boost/graph/grid_graph.hpp>
 #include <boost/graph/adjacency_list.hpp>
 #include <boost/graph/biconnected_components.hpp>
 #include <boost/graph/max_cardinality_matching.hpp>
 #include <boost/graph/maximum_weighted_matching.hpp>
 #include <boost/graph/strong_components.hpp>
 #include <boost/heap/d_ary_heap.hpp>
 #include <boost/heap/fibonacci_heap.hpp>
 #include <boost/heap/pairing_heap.hpp>
 #include <boost/pending/disjoint_sets.hpp>
 #include <boost/pending/queue.hpp>
 #define ADS_HAS_BOOST 1
#endif

#include <algorithm>
#include <cmath>
#include <compare>
#include <cstdlib>
#include <fstream>
#include <functional>
#include <future>
#include <initializer_list>
#include <iterator>
#include <map>
#include <numeric>
#include <queue>
#include <string>
#include <set>
#include <sstream>
#include <tuple>
#include <type_traits>
#include <utility>
#include <vector>

using namespace ADS::bench;

namespace
{

/*--------------------------------------------------------------------------*/
/*--------------------------------- INPUTS ---------------------------------*/
/*--------------------------------------------------------------------------*/

using Edge = std::tuple< int , int , int >;
using LEdge = std::tuple< int , int , long long >;

/// a graph: n nodes, its edges (an unoriented one given once), oriented or
/// not
struct Input
{
 int n = 0;
 std::vector< Edge > E;
 bool directed = true;
 std::string kind;  ///< the case of the cells, "geometric" for a road
		    ///< network whose files are missing
 std::size_t arcs( void ) const { return( ( directed ? 1 : 2 ) * E.size() ); }
 };

constexpr int MAXW = 100000;  ///< the costs are in [ 1 , MAXW ]

/// m edges of G( n , m ), no loop
Input gnm( int n , std::size_t m , bool directed , std::mt19937_64 & g )
{
 Input I{ n , {} , directed , {} };
 I.E.reserve( m );
 while( I.E.size() < m ) {
  const int u = int( g() % unsigned( n ) ) , v = int( g() % unsigned( n ) );
  if( u != v )
   I.E.emplace_back( u , v , 1 + int( g() % MAXW ) );
  }
 return( I );
 }

/// the square grid of about n nodes, its edges both ways if oriented
Input grid( int n , bool directed , std::mt19937_64 & g )
{
 const int s = std::max( 2 , int( std::sqrt( double( n ) ) ) );
 Input I{ s * s , {} , directed , {} };
 auto add = [ & ]( int u , int v ) {
  I.E.emplace_back( u , v , 1 + int( g() % MAXW ) );
  if( directed )
   I.E.emplace_back( v , u , 1 + int( g() % MAXW ) );
  };
 for( int r = 0 ; r < s ; ++r )
  for( int c = 0 ; c < s ; ++c ) {
   if( c + 1 < s )
    add( r * s + c , r * s + c + 1 );
   if( r + 1 < s )
    add( r * s + c , ( r + 1 ) * s + c );
   }
 return( I );
 }

/// R-MAT of Chakrabarti, Zhan and Faloutsos: m edges, each falling in a
/// quadrant of the matrix with probabilities 0.57, 0.19, 0.19, 0.05 at
/// each of the levels, the nodes beyond n drawn again, no loop
Input rmat( int n , std::size_t m , bool directed , std::mt19937_64 & g )
{
 int levels = 0;
 while( ( 1 << levels ) < n )
  ++levels;
 Input I{ n , {} , directed , {} };
 I.E.reserve( m );
 std::uniform_real_distribution< double > U( 0 , 1 );
 while( I.E.size() < m ) {
  int u = 0 , v = 0;
  for( int l = 0 ; l < levels ; ++l ) {
   const double x = U( g );
   u = 2 * u + ( x >= 0.76 );
   v = 2 * v + ( ( x >= 0.57 && x < 0.76 ) || x >= 0.95 );
   }
  if( ( u < n ) && ( v < n ) && ( u != v ) )
   I.E.emplace_back( u , v , 1 + int( g() % MAXW ) );
  }
 // the node names of R-MAT follow the degrees: shuffled, as in the
 // generators of Graph500
 std::vector< int > p( n );
 for( int i = 0 ; i < n ; ++i )
  p[ i ] = i;
 std::shuffle( p.begin() , p.end() , g );
 for( auto & [ u , v , w ] : I.E ) {
  u = p[ u ];
  v = p[ v ];
  }
 return( I );
 }

/// a road network of the DIMACS challenge, its arcs as they are if
/// oriented, those with u < v if not; empty if not found
Input dimacs( const std::string & path , bool directed )
{
 Input I{ 0 , {} , directed , {} };
 std::ifstream in( path );
 std::string line;
 while( std::getline( in , line ) ) {
  if( line.empty() )
   continue;
  if( line[ 0 ] == 'p' ) {
   std::istringstream s( line.substr( 4 ) );
   std::size_t m;
   s >> I.n >> m;
   I.E.reserve( m );
   }
  else if( line[ 0 ] == 'a' ) {
   int u , v , w;
   std::sscanf( line.c_str() + 2 , "%d %d %d" , &u , &v , &w );
   if( ( u != v ) && ( directed || ( u < v ) ) )
    I.E.emplace_back( u - 1 , v - 1 , w );
   }
  }
 return( I );
 }

/// points in the unit square, each joined to its k nearest neighbors
/// among those of the 9 buckets around it, by a bucket grid of about 2
/// points per bucket, costs the distances times 10^5
Input geometric( int n , bool directed , std::mt19937_64 & g , int k = 3 )
{
 std::uniform_real_distribution< double > U( 0 , 1 );
 std::vector< double > x( n ) , y( n );
 for( int i = 0 ; i < n ; ++i ) {
  x[ i ] = U( g );
  y[ i ] = U( g );
  }
 const int s = std::max( 1 , int( std::sqrt( n / 2.0 ) ) );
 std::vector< std::vector< int > > B( std::size_t( s ) * s );
 auto cell = [ & ]( double t ) { return( std::min( s - 1 , int( t * s ) ) ); };
 for( int i = 0 ; i < n ; ++i )
  B[ cell( y[ i ] ) * s + cell( x[ i ] ) ].push_back( i );
 Input I{ n , {} , directed , {} };
 std::set< std::pair< int , int > > seen;
 for( int i = 0 ; i < n ; ++i ) {
  std::vector< std::pair< double , int > > near;
  const int cx = cell( x[ i ] ) , cy = cell( y[ i ] );
  for( int dy = -1 ; dy <= 1 ; ++dy )
   for( int dx = -1 ; dx <= 1 ; ++dx ) {
    const int a = cx + dx , b = cy + dy;
    if( a < 0 || b < 0 || a >= s || b >= s )
     continue;
    for( int j : B[ b * s + a ] )
     if( j != i )
      near.emplace_back( std::hypot( x[ i ] - x[ j ] , y[ i ] - y[ j ] ) , j );
    }
  std::sort( near.begin() , near.end() );
  for( std::size_t h = 0 ; h < std::min( std::size_t( k ) , near.size() ) ;
       ++h ) {
   const int j = near[ h ].second;
   if( ! seen.emplace( std::min( i , j ) , std::max( i , j ) ).second )
    continue;
   const int w = 1 + int( near[ h ].first * 1e5 );
   I.E.emplace_back( i , j , w );
   if( directed )
    I.E.emplace_back( j , i , w );
   }
  }
 return( I );
 }

/// the road network for about n nodes
Input road( int n , bool directed , std::mt19937_64 & g )
{
 if( const char * dir = std::getenv( "ADS_DIMACS" ) ) {
  Input I =
    dimacs( std::string( dir ) +
	      ( n <= 300000 ? "/USA-road-d.NY.gr" : "/USA-road-d.FLA.gr" ) ,
	    directed );
  if( I.n > 0 )
   return( I );
  }
 Input I = geometric( n , directed , g );
 I.kind = "geometric";
 return( I );
 }

/// the graph of Figure 1 of Haeupler et al.: the path 0 -> 1 -> ... -> r
/// of costs in [ 1 , 3 ] and t = sqrt( n ) arcs from 0 of costs above the
/// length of the path; with comb, the arcs to the t = r leaves start from
/// the nodes 1 , ... , r of the path instead, one each
Input fan( int n , bool comb , bool directed , std::mt19937_64 & g )
{
 const int t = comb ? std::max( 1 , ( n - 1 ) / 2 )
		    : std::max( 1 , int( std::sqrt( double( n ) ) ) );
 const int r = comb ? t : std::max( 1 , n - t - 1 );
 Input I{ r + 1 + t , {} , directed , {} };
 for( int j = 0 ; j < r ; ++j )  // the path first: the source is 0
  I.E.emplace_back( j , j + 1 , 1 + int( g() % 3 ) );
 for( int i = 0 ; i < t ; ++i )
  I.E.emplace_back( comb ? i + 1 : 0 , r + 1 + i ,
		    3 * r + 1 + int( g() % MAXW ) );
 return( I );
 }

/// the input of a case, as generated
Input makeInput( const std::string & c , int n , bool directed ,
		 unsigned seed )
{
 std::mt19937_64 g( seed + unsigned( n ) );
 if( c == "gnm4" )
  return( gnm( n , 4 * std::size_t( n ) , directed , g ) );
 if( c == "gnm16" )
  return( gnm( n , 16 * std::size_t( n ) , directed , g ) );
 if( c == "grid" )
  return( grid( n , directed , g ) );
 if( c == "road" )
  return( road( n , directed , g ) );
 if( ( c == "fan" ) || ( c == "comb" ) )
  return( fan( n , c == "comb" , directed , g ) );
 return( rmat( n , 8 * std::size_t( n ) , directed , g ) );
 }

/// the input of a case, with the case of its cells
Input make( const std::string & c , int n , bool directed , unsigned seed )
{
 Input I = makeInput( c , n , directed , seed );
 if( I.kind.empty() )
  I.kind = c;
 return( I );
 }


/// the source of the visits: the least node of the largest component of
/// the graph taken unoriented (the first of them if two are as large),
/// found by a union-find before the clock starts, so that every visit
/// covers the giant component whichever node the generator numbers first
/// (the geometric graph that stands for the road networks has small
/// components); on fan and comb, connected, it is 0
int source( const Input & I )
{
 std::vector< int > p( std::size_t( std::max( I.n , 1 ) ) );
 std::iota( p.begin() , p.end() , 0 );
 const auto find = [ & ]( int u ) {
  while( p[ u ] != u )
   u = p[ u ] = p[ p[ u ] ];  // halving
  return( u );
  };
 for( const auto & [ u , v , w ] : I.E ) {
  const int a = find( u ) , b = find( v );
  if( a != b )
   p[ std::max( a , b ) ] = std::min( a , b );
  }
 std::vector< int > size( p.size() , 0 );
 for( int u = 0 ; u < I.n ; ++u )
  ++size[ find( u ) ];
 int best = 0;
 for( int u = 1 ; u < I.n ; ++u )
  if( size[ find( u ) ] > size[ find( best ) ] )
   best = u;
 return( best );
 }

/// the arcs of I, both ways if it is unoriented, without loops and
/// parallel arcs (the lightest kept), sorted by tail and then by head: the
/// order of the rows of StaticGraph, which the other graphs get too
std::vector< Edge > arcs( const Input & I )
{
 std::vector< Edge > A;
 A.reserve( I.arcs() );
 for( const auto & [ u , v , w ] : I.E )
  if( u != v ) {
   A.emplace_back( u , v , w );
   if( ! I.directed )
    A.emplace_back( v , u , w );
   }
 std::sort( A.begin() , A.end() );
 A.erase( std::unique( A.begin() , A.end() ,
		       []( const Edge & a , const Edge & b ) {
			return( std::get< 0 >( a ) == std::get< 0 >( b ) &&
				 std::get< 1 >( a ) == std::get< 1 >( b ) );
		        } ) ,
	  A.end() );
 return( A );
 }

/// the edges of I for StaticGraph: the arcs, or those with u < v of an
/// unoriented graph (StaticGraph puts them both ways)
std::vector< Edge > edgesOf( const Input & I , const std::vector< Edge > & A )
{
 if( I.directed )
  return( A );
 std::vector< Edge > E;
 for( const auto & e : A )
  if( std::get< 0 >( e ) < std::get< 1 >( e ) )
   E.push_back( e );
 return( E );
 }

/*--------------------------------------------------------------------------*/
/*---------------------------- THE STRUCTURES ------------------------------*/
/*--------------------------------------------------------------------------*/

/// the priority of a node: ( distance , node )
using Priority = std::pair< int , int >;

// std: the rows, a queue, a priority queue on a set

/// a GRAPH on a std::vector of rows of std::pairs ( head , weight ), or of
/// heads only if not Weighted
template< bool Weighted = true >
struct StdGraph
{
 using Weight = int;
 using Arc = std::conditional_t< Weighted , std::pair< int , int > , int >;
 std::vector< std::vector< Arc > > out;
 bool dir = true;
 StdGraph( int n , const std::vector< Edge > & A , bool d )
     : out( std::size_t( n ) ) , dir( d ) {
  for( const auto & [ u , v , w ] : A )
   if constexpr( Weighted )
    out[ u ].emplace_back( v , w );
   else
    out[ u ].push_back( v );
  }
 static int head( const Arc & a ) {
  if constexpr( Weighted )
   return( a.first );
  else
   return( a );
  }
 int n( void ) const { return( int( out.size() ) ); }
 int bound( void ) const { return( n() ); }
 bool directed( void ) const { return( dir ); }
 bool hasNode( int u ) const { return( ( u >= 0 ) && ( u < n() ) ); }
 std::vector< int > V( void ) const {
  std::vector< int > R( out.size() );
  for( int u = 0 ; u < n() ; ++u )
   R[ u ] = u;
  return( R );
  }
 std::vector< int > adj( int u ) const {
  std::vector< int > R;
  R.reserve( out[ u ].size() );
  for( const auto & a : out[ u ] )
   R.push_back( head( a ) );
  return( R );
  }
 template< class F >
 void forEachAdj( int u , F && f ) const {
  for( const auto & a : out[ u ] )
   f( head( a ) );
  }
 template< class F >
 void forEachEdge( int u , F && f ) const
  requires( Weighted )
 {
  for( const auto & a : out[ u ] )
   f( a.first , a.second );
  }
 };

/// std::queue with the names of the book
struct StdQueue
{
 std::queue< int > q;
 bool empty( void ) const { return( q.empty() ); }
 void enqueue( int v ) { q.push( v ); }
 int dequeue( void ) {
  const int v = q.front();
  q.pop();
  return( v );
  }
 };

/// a priority queue of the nodes on a std::set of their priorities, the
/// decrease an erase and an insert, the node its own handle
struct StdSetQueue
{
 using Item = int;
 using Priority = std::pair< int , int >;
 using Handle = int;
 std::set< Priority > s;
 std::vector< Priority > key;
 explicit StdSetQueue( int n ) : key( std::size_t( n ) ) { }
 bool empty( void ) const { return( s.empty() ); }
 int min( void ) const { return( s.begin()->second ); }
 int deleteMin( void ) {
  const int v = s.begin()->second;
  s.erase( s.begin() );
  return( v );
  }
 Handle insert( int v , const Priority & p ) {
  key[ v ] = p;
  s.insert( p );
  return( v );
  }
 void decrease( Handle v , const Priority & p ) {
  s.erase( key[ v ] );
  key[ v ] = p;
  s.insert( p );
  }
 };

#ifdef ADS_HAS_BOOST
// Boost: the compressed rows of the Boost Graph Library, its queue, the
// mutable heaps of Boost.Heap, its disjoint sets

/// the compressed rows of Boost with nodes and offsets of 32 bits, the
/// weights in the bundle of the arcs or none
template< bool Weighted >
using BCsr = boost::compressed_sparse_row_graph<
  boost::directedS , boost::no_property ,
  std::conditional_t< Weighted , int , boost::no_property > ,
  boost::no_property ,
  unsigned , unsigned >;

/// a GRAPH on a compressed_sparse_row_graph, weighted or not
template< bool Weighted = true >
struct BoostGraph
{
 using Weight = int;
 BCsr< Weighted > g;
 bool dir = true;
 BoostGraph( int n , const std::vector< Edge > & A , bool d ) : dir( d ) {
  std::vector< std::pair< unsigned , unsigned > > P;
  std::vector< int > W;
  for( const auto & [ u , v , w ] : A ) {
   P.emplace_back( unsigned( u ) , unsigned( v ) );
   W.push_back( w );
   }
  if constexpr( Weighted )
   g = BCsr< Weighted >( boost::edges_are_sorted , P.begin() , P.end() ,
			 W.begin() , unsigned( n ) );
  else
   g = BCsr< Weighted >( boost::edges_are_sorted , P.begin() , P.end() ,
			 unsigned( n ) );
  }
 int n( void ) const { return( int( boost::num_vertices( g ) ) ); }
 int bound( void ) const { return( n() ); }
 bool directed( void ) const { return( dir ); }
 bool hasNode( int u ) const { return( ( u >= 0 ) && ( u < n() ) ); }
 std::vector< int > V( void ) const {
  std::vector< int > R( static_cast< std::size_t >( n() ) );
  for( int u = 0 ; u < n() ; ++u )
   R[ u ] = u;
  return( R );
  }
 std::vector< int > adj( int u ) const {
  std::vector< int > R;
  for( auto [ a , b ] = boost::out_edges( unsigned( u ) , g ) ; a != b ; ++a )
   R.push_back( int( boost::target( *a , g ) ) );
  return( R );
  }
 template< class F >
 void forEachAdj( int u , F && f ) const {
  for( auto [ a , b ] = boost::out_edges( unsigned( u ) , g ) ; a != b ; ++a )
   f( int( boost::target( *a , g ) ) );
  }
 template< class F >
 void forEachEdge( int u , F && f ) const
  requires( Weighted )
 {
  for( auto [ a , b ] = boost::out_edges( unsigned( u ) , g ) ; a != b ; ++a )
   f( int( boost::target( *a , g ) ) , g[ *a ] );
  }
 };

/// a GRAPH on the grid_graph of Boost, the cells of cost 0 blocked and
/// skipped, a move into a cell of cost c of weight 5 c
struct BoostGrid
{
 using Weight = int;
 boost::grid_graph< 2 > g;
 const std::vector< unsigned char > & cost;
 BoostGrid( int s , const std::vector< unsigned char > & c )
     : g( boost::array< std::size_t , 2 >{
	 { std::size_t( s ) , std::size_t( s ) } } ) ,
       cost( c ) { }
 int n( void ) const { return( int( num_vertices( g ) ) ); }
 int bound( void ) const { return( n() ); }
 bool directed( void ) const { return( true ); }
 bool hasNode( int u ) const {
  return( ( u >= 0 ) && ( u < n() ) && cost[ u ] );
  }
 std::vector< int > V( void ) const {
  std::vector< int > R;
  for( int u = 0 ; u < n() ; ++u )
   if( cost[ u ] )
    R.push_back( u );
  return( R );
  }
 template< class F >
 void forEachEdge( int u , F && f ) const {
  // the free functions of grid_graph are friends, found by ADL only
  const auto x = vertex( std::size_t( u ) , g );
  for( auto [ a , b ] = out_edges( x , g ) ; a != b ; ++a ) {
   const int v = int( get( boost::vertex_index , g , target( *a , g ) ) );
   if( cost[ v ] )
    f( v , 5 * int( cost[ v ] ) );
   }
  }
 template< class F >
 void forEachAdj( int u , F && f ) const {
  forEachEdge( u , [ & ]( int v , int ) { f( v ); } );
  }
 std::vector< int > adj( int u ) const {
  std::vector< int > R;
  forEachAdj( u , [ & ]( int v ) { R.push_back( v ); } );
  return( R );
  }
 };

/// boost::queue with the names of the book
struct BoostQueue
{
 boost::queue< int > q;
 bool empty( void ) const { return( q.empty() ); }
 void enqueue( int v ) { q.push( v ); }
 int dequeue( void ) {
  const int v = q.top();
  q.pop();
  return( v );
  }
 };

/// a mutable heap of Boost.Heap as a priority queue of the nodes: the
/// least priority on top (the order std::greater), a decrease its
/// increase()
template< class H >
struct BoostHeapQueue
{
 using Item = int;
 using Priority = std::pair< int , int >;
 using Handle = typename H::handle_type;
 H h;
 explicit BoostHeapQueue( int ) { }
 bool empty( void ) const { return( h.empty() ); }
 int min( void ) const { return( h.top().second ); }
 int deleteMin( void ) {
  const int v = h.top().second;
  h.pop();
  return( v );
  }
 Handle insert( int , const Priority & p ) { return( h.push( p ) ); }
 void decrease( Handle x , const Priority & p ) { h.increase( x , p ); }
 };

using Greater = boost::heap::compare< std::greater< Priority > >;
using BoostDary2 = BoostHeapQueue<
  boost::heap::d_ary_heap< Priority , boost::heap::arity< 2 > ,
			   boost::heap::mutable_< true > , Greater > >;
using BoostDary4 = BoostHeapQueue<
  boost::heap::d_ary_heap< Priority , boost::heap::arity< 4 > ,
			   boost::heap::mutable_< true > , Greater > >;
using BoostFibonacci =
  BoostHeapQueue< boost::heap::fibonacci_heap< Priority , Greater > >;
using BoostPairing =
  BoostHeapQueue< boost::heap::pairing_heap< Priority , Greater > >;

/// disjoint_sets of Boost, the union by rank with the compression of the
/// paths, as an MFSET: merge() joins the roots and tells whether they were
/// apart
struct BoostSets
{
 using Map = boost::iterator_property_map<
   int * , boost::typed_identity_property_map< std::size_t > >;
 std::vector< int > rank , parent;
 boost::disjoint_sets< Map , Map > D;
 explicit BoostSets( int n )
     : rank( std::size_t( n ) ) , parent( std::size_t( n ) ) ,
       D( Map( rank.data() ) , Map( parent.data() ) ) {
  for( int i = 0 ; i < n ; ++i )
   D.make_set( i );
  }
 bool merge( int a , int b ) {
  const int x = D.find_set( a ) , y = D.find_set( b );
  if( x == y )
   return( false );
  D.link( x , y );
  return( true );
  }
 bool same( int a , int b ) { return( D.find_set( a ) == D.find_set( b ) ); }
 };
#endif

/*--------------------------------------------------------------------------*/
/*--------------------------------- CHECKS ---------------------------------*/
/*--------------------------------------------------------------------------*/

/// the value of the first structure of a cell, which the others match: the
/// result, or a count
struct Check
{
 std::string what;
 long long value = 0;
 bool set = false;
 void start( const std::string & c ) {
  what = c;
  set = false;
  }
 void operator()( const std::string & who , long long v ) {
  if( ! set ) {
   value = v;
   set = true;
   return;
   }
  if( v != value ) {
   std::fprintf( stderr , "MISMATCH %s: %s gives %lld, not %lld\n" ,
		 what.c_str() , who.c_str() , v , value );
   std::exit( 1 );
   }
  }
 };

/// whether any of the structures whos is measured, all of them listed
/// under ADS_BENCH_LIST: the graph they share is built only then
bool measured( std::initializer_list< const char * > whos )
{
 bool m = false;
 for( const char * w : whos )
  m = ! skip( w ) || m;
 return( m );
 }

/// the sum of the finite distances and their count, as one number
long long digest( const std::vector< int > & d , int inf )
{
 long long s = 0;
 for( int x : d )
  if( x != inf )
   s += x + 1;
 return( s );
 }

/// the counts of a run, by name
using Counts = std::vector< std::pair< const char * , long long > >;

/// the checks of the result and of each count of a cell
struct Cell
{
 const char * bench;
 std::string c;
 std::size_t n , ops;
 int r;
 Check result;
 std::vector< Check > counts;

 Cell( const char * b , const std::string & cs , std::size_t nn ,
       std::size_t o ,
       int rr )
     : bench( b ) , c( cs ) , n( nn ) , ops( o ) , r( rr ) {
  result.start( std::string( b ) + " " + cs );
  }

 /// the median of r runs of work(), which returns the result and fills
 /// the counts of its last run, in ns per op (one run if it takes more
 /// than 5 s); the result and the counts checked against the first run
 template< class W >
 void operator()( const std::string & who , W && work ) {
  if( skip( who ) )
   return;
  long long res = 0;
  Counts k;
  auto run = [ & ]( int ) {
   k.clear();
   res = work( k );
   };
  auto none = []() { return( 0 ); };
  double t = median( none , run , 1 , ops );
  if( ( r > 1 ) && ( t * double( ops ) < 5e9 ) )
   t = median( none , run , r , ops );
  result( who , res );
  if( counts.size() < k.size() )
   for( std::size_t i = counts.size() ; i < k.size() ; ++i ) {
    counts.emplace_back();
    counts.back().start( std::string( bench ) + " " + c + " " + k[ i ].first );
    }
  for( std::size_t i = 0 ; i < k.size() ; ++i ) {
   counts[ i ]( who , k[ i ].second );
   std::printf( "%s:count\t%s\t%zu\t%s %s\t%lld\n" , bench , c.c_str() , n ,
		who.c_str() , k[ i ].first , k[ i ].second );
   }
  print( bench , c , n , who , t );
  }
 };

/// the result of f(), unless f takes more than the seconds of
/// ADS_BENCH_TIMEOUT (300 by default): then the process ends with a line on
/// stderr, and the cells of who that it has not printed are missing; for
/// the codes that may not end (the weighted matching of Boost before its
/// version 1.87 loops on some graphs), each in a process of its own under
/// bench/run.sh
template< class F >
long long bounded( const char * who , F && f )
{
 static const double limit = []() {
  const char * s = std::getenv( "ADS_BENCH_TIMEOUT" );
  return( s && *s ? std::atof( s ) : 300.0 );
  }();
 auto r = std::async( std::launch::async , std::forward< F >( f ) );
 if( r.wait_for( std::chrono::duration< double >( limit ) ) ==
     std::future_status::timeout ) {
  std::fprintf( stderr , "TIMEOUT %s after %g s\n" , who , limit );
  std::fflush( stdout );
  std::fflush( stderr );
  std::_Exit( 0 );  // the thread of f cannot be stopped
  }
 return( r.get() );
 }

Counts counts( const ADS::FrontierCounts & k )
{
 return( Counts{ { "adds" , k.adds } ,
		  { "extracts" , k.extracts } ,
		  { "decreases" , k.decreases } ,
		  { "edges" , k.edges } } );
 }

/*--------------------------------------------------------------------------*/
/*------------------------------- BENCHMARKS -------------------------------*/
/*--------------------------------------------------------------------------*/

/// distance() of the book with the queue Q on the graph g
template< class G , class Q >
long long bfsRun( const G & g , int src , Q S , Counts & k )
{
 ADS::VisitCounts c;
 const auto d = ADS::distance( g , src , S , &c ).first;
 k = { { "nodes" , c.nodes } , { "edges" , c.edges } };
 return( digest( d , ADS::INF ) );
 }

void bfs( const std::string & c , int n0 , int r , unsigned seed )
{
 const Input I = make( c , n0 , false , seed );
 const int n = I.n , src = source( I );
 const auto A = arcs( I );
 Cell C( "bfs" , I.kind , std::size_t( n ) , A.size() , r );
 if( measured( { "std vector queue" , "std vector queue A/A" } ) ) {
  const StdGraph< false > G( n , A , false );
  for( const char * who : { "std vector queue" , "std vector queue A/A" } )
   C( who ,
      [ & ]( Counts & k ) { return( bfsRun( G , src , StdQueue() , k ) ); } );
  }
#ifdef ADS_HAS_BOOST
 if( measured( { "Boost csr queue" } ) ) {
  const BoostGraph< false > G( n , A , false );
  C( "Boost csr queue" ,
     [ & ]( Counts & k ) { return( bfsRun( G , src , BoostQueue() , k ) ); } );
  }
#endif
 if( measured( { "ADS PackedGraph ArrayQueue" } ) ) {
  ADS::PackedGraph<> P( n , true );  // the arcs as the others hold them
  std::vector< std::pair< int , int > > E;
  E.reserve( A.size() );
  for( const auto & [ u , v , w ] : A )
   E.emplace_back( u , v );
  P.insertEdges( E );
  C( "ADS PackedGraph ArrayQueue" , [ & ]( Counts & k ) {
   return( bfsRun( P , src , ADS::ArrayQueue< int >( std::max( n , 1 ) ) ,
		   k ) );
   } );
  }
 if( ! measured( { "ADS StaticGraph ArrayQueue" } ) )
  return;
 const ADS::StaticGraph<> S(
   ADS::StaticGraph< int >( n , edgesOf( I , A ) , false ) );
 C( "ADS StaticGraph ArrayQueue" , [ & ]( Counts & k ) {
  return( bfsRun( S , src , ADS::ArrayQueue< int >( std::max( n , 1 ) ) ,
		  k ) );
  } );
 }

/// shortestPaths() of the book on the priority queue Q or the queue Q
template< class G , class Q >
long long spRun( const G & g , int src , Q & q , Counts & k )
{
 ADS::FrontierCounts c;
 long long d = 0;
 if constexpr( requires { q.enqueue( 0 ); } ) {
  ADS::QueueFrontier F( q );
  d = digest( ADS::shortestPaths( g , src , F , &c ).d , ADS::INF );
  }
 else {
  ADS::PriorityFrontier F( q , g.bound() );
  d = digest( ADS::shortestPaths( g , src , F , &c ).d , ADS::INF );
  }
 k = counts( c );
 return( d );
 }

/// a run of an algorithm on a priority queue made for n nodes
template< class Q , class G , class Run >
auto withQueue( const G & g , int src , Run && run )
{
 return( [ &g , src , run ]( Counts & k ) {
  Q q( std::max( g.bound() , 1 ) );
  return( run( g , src , q , k ) );
  } );
 }

/// the priority queues of each family on the run given
template< class Run >
void priorityQueues( Cell & C , const Input & I ,
		     const std::vector< Edge > & A ,
		     int src , Run && run )
{
 const int n = I.n;
 using P = Priority;
 if( measured( { "std vector set" , "std vector set A/A" } ) ) {
  const StdGraph<> G( n , A , I.directed );
  C( "std vector set" , withQueue< StdSetQueue >( G , src , run ) );
  C( "std vector set A/A" , withQueue< StdSetQueue >( G , src , run ) );
  }
#ifdef ADS_HAS_BOOST
 if( measured( { "Boost csr d_ary_heap<4>" , "Boost csr d_ary_heap<2>" ,
		 "Boost csr pairing_heap" , "Boost csr fibonacci_heap" } ) ) {
  const BoostGraph<> G( n , A , I.directed );
  C( "Boost csr d_ary_heap<4>" , withQueue< BoostDary4 >( G , src , run ) );
  C( "Boost csr d_ary_heap<2>" , withQueue< BoostDary2 >( G , src , run ) );
  C( "Boost csr pairing_heap" , withQueue< BoostPairing >( G , src , run ) );
  C( "Boost csr fibonacci_heap" ,
     withQueue< BoostFibonacci >( G , src , run ) );
  }
#endif
 if( ! measured( { "ADS StaticGraph HeapPriorityQueue<4>" ,
		   "ADS StaticGraph HeapPriorityQueue<2>" ,
		   "ADS StaticGraph IndexedDaryHeap<4>" ,
		   "ADS StaticGraph IndexedDaryHeap<4> A/A" ,
		   "ADS StaticGraph interleaved IndexedDaryHeap<4>" ,
		   "ADS StaticGraph IndexedDaryHeap<2>" ,
		   "ADS StaticGraph PairingHeap" ,
		   "ADS StaticGraph FibonacciHeapPriorityQueue" ,
		   "ADS StaticGraph WorkingSetHeap" } ) )
  return;
 const ADS::StaticGraph< int > S( n , edgesOf( I , A ) , I.directed );
 C( "ADS StaticGraph HeapPriorityQueue<4>" ,
    withQueue< ADS::HeapPriorityQueue< int , P , 4 > >( S , src , run ) );
 C( "ADS StaticGraph HeapPriorityQueue<2>" ,
    withQueue< ADS::HeapPriorityQueue< int , P , 2 > >( S , src , run ) );
 C( "ADS StaticGraph IndexedDaryHeap<4>" ,
    withQueue< ADS::IndexedDaryHeap< P , 4 > >( S , src , run ) );
 // the two layouts of the arcs, the separate one again as the row A/A
 C( "ADS StaticGraph IndexedDaryHeap<4> A/A" ,
    withQueue< ADS::IndexedDaryHeap< P , 4 > >( S , src , run ) );
 if( measured( { "ADS StaticGraph interleaved IndexedDaryHeap<4>" } ) ) {
  const ADS::StaticGraph< int , ADS::ArcLayout::Interleaved > SI(
    n , edgesOf( I , A ) , I.directed );
  C( "ADS StaticGraph interleaved IndexedDaryHeap<4>" ,
     withQueue< ADS::IndexedDaryHeap< P , 4 > >( SI , src , run ) );
  }
 C( "ADS StaticGraph IndexedDaryHeap<2>" ,
    withQueue< ADS::IndexedDaryHeap< P , 2 > >( S , src , run ) );
 C( "ADS StaticGraph PairingHeap" , [ & ]( Counts & k ) {
  ADS::PairingHeap< int , P > q;
  return( run( S , src , q , k ) );
  } );
 C( "ADS StaticGraph FibonacciHeapPriorityQueue" , [ & ]( Counts & k ) {
  ADS::FibonacciHeapPriorityQueue< int , P > q;
  return( run( S , src , q , k ) );
  } );
 C( "ADS StaticGraph WorkingSetHeap" ,
    withQueue< ADS::WorkingSetHeap< P > >( S , src , run ) );
 }

void dijkstra( const std::string & c , int n0 , int r , unsigned seed )
{
 const Input I = make( c , n0 , true , seed );
 const auto A = arcs( I );
 Cell C( "dijkstra" , I.kind , std::size_t( I.n ) , A.size() , r );
 priorityQueues( C , I , A , source( I ) ,
		 []( const auto & g , int s , auto & q , Counts & k ) {
		  return( spRun( g , s , q , k ) );
		  } );
 }

/// a priority ( distance , node ) whose comparisons are counted
struct CountedPriority
{
 using first_type = int;
 int first = 0;                      ///< the distance
 int second = 0;                     ///< the node
 static inline long long count = 0;  ///< the comparisons
 CountedPriority( void ) = default;
 CountedPriority( int d , int v ) : first( d ) , second( v ) { }
 friend bool operator<( const CountedPriority & a ,
			const CountedPriority & b ) {
  ++count;
  return( ( a.first < b.first ) ||
	   ( ( a.first == b.first ) && ( a.second < b.second ) ) );
  }
 friend bool operator==( const CountedPriority & a ,
			 const CountedPriority & b ) {
  return( ( a.first == b.first ) && ( a.second == b.second ) );
  }
 friend std::strong_ordering operator<=>( const CountedPriority & a ,
					  const CountedPriority & b ) {
  ++count;
  return( std::tie( a.first , a.second ) <=> std::tie( b.first , b.second ) );
  }
 };

/// the frontier F that records the sum of log2 W( v ) over the nodes
/// extracted, W( v ) the insertions made from that of v to its extraction
template< class F >
struct WorkingSets
{
 F & f;
 std::vector< long long > at;
 long long ins = 0;
 double logs = 0;
 WorkingSets( F & ff , int n ) : f( ff ) , at( std::size_t( n ) , 0 ) { }
 template< class D >
 void add( int v , const D & d , bool b ) {
  at[ std::size_t( v ) ] = ++ins;
  f.add( v , d , b );
  }
 int extract( void ) {
  const int v = f.extract();
  logs += std::log2( double( ins - at[ std::size_t( v ) ] + 1 ) );
  return( v );
  }
 template< class D >
 void update( int v , const D & d ) {
  f.update( v , d );
  }
 bool empty( void ) const { return( f.empty() ); }
 };

/// the comparisons of the queues of ADS in Dijkstra on the case c, against
/// n + sum( log2 W( v ) ); the distances checked equal
void wsbound( const std::string & c , int n0 , unsigned seed )
{
 const Input I = make( c , n0 , true , seed );
 const auto A = arcs( I );
 const int n = I.n , src = source( I );
 const ADS::StaticGraph< int > S( n , edgesOf( I , A ) , true );
 using CP = CountedPriority;
 long long ref = -1;
 auto run = [ & ]( const char * who , auto & q , bool bound ) {
  if( skip( who ) )
   return;
  ADS::PriorityFrontier F( q , n );
  WorkingSets W( F , n );
  CP::count = 0;
  const long long d = digest( ADS::shortestPaths( S , src , W ).d , ADS::INF );
  const long long k = CP::count;
  if( ref < 0 )
   ref = d;
  else if( d != ref ) {
   std::fprintf( stderr , "wsbound %s: %s differs\n" , I.kind.c_str() ,
		 who );
   std::exit( 1 );
   }
  if( bound )
   std::printf( "wsbound:count\t%s\t%d\tn + sum log2 W\t%lld\n" ,
		I.kind.c_str() , n ,
		n + ( long long )W.logs );
  std::printf( "wsbound:count\t%s\t%d\t%s comparisons\t%lld\n" ,
	       I.kind.c_str() , n ,
	       who , k );
  std::fflush( stdout );
  };
 {
  ADS::IndexedDaryHeap< CP , 4 > q( std::max( n , 1 ) );
  run( "ADS IndexedDaryHeap<4>" , q , true );
  }
 {
  ADS::IndexedDaryHeap< CP , 2 > q( std::max( n , 1 ) );
  run( "ADS IndexedDaryHeap<2>" , q , false );
  }
 {
  ADS::PairingHeap< int , CP > q;
  run( "ADS PairingHeap" , q , false );
  }
 {
  ADS::FibonacciHeapPriorityQueue< int , CP > q;
  run( "ADS FibonacciHeapPriorityQueue" , q , false );
  }
 {
  ADS::WorkingSetHeap< CP > q( std::max( n , 1 ) );
  run( "ADS WorkingSetHeap" , q , false );
  }
 }

void bfm( const std::string & c , int n0 , int r , unsigned seed )
{
 const Input I = make( c , n0 , true , seed );
 const int n = I.n , src = source( I );
 const auto A = arcs( I );
 Cell C( "bfm" , I.kind , std::size_t( n ) , A.size() , r );
 if( measured( { "std vector queue" , "std vector queue A/A" } ) ) {
  const StdGraph<> G( n , A , true );
  for( const char * who : { "std vector queue" , "std vector queue A/A" } )
   C( who , [ & ]( Counts & k ) {
    StdQueue q;
    return( spRun( G , src , q , k ) );
    } );
  }
#ifdef ADS_HAS_BOOST
 if( measured( { "Boost csr queue" } ) ) {
  const BoostGraph<> G( n , A , true );
  C( "Boost csr queue" , [ & ]( Counts & k ) {
   BoostQueue q;
   return( spRun( G , src , q , k ) );
   } );
  }
#endif
 if( ! measured( { "ADS StaticGraph ArrayQueue" } ) )
  return;
 const ADS::StaticGraph< int > S( n , edgesOf( I , A ) , true );
 C( "ADS StaticGraph ArrayQueue" , [ & ]( Counts & k ) {
  ADS::ArrayQueue< int > q( std::max( n , 1 ) );
  return( spRun( S , src , q , k ) );
  } );
 }

/// prim() of the book on the priority queue q: a digest of the parents,
/// the same on every queue since the priorities break the ties
template< class G , class Q >
long long primRun( const G & g , int src , Q & q , Counts & k )
{
 ADS::FrontierCounts c;
 const auto p = ADS::prim( g , src , q , &c );
 long long s = 0;
 for( int v = 0 ; v < g.bound() ; ++v )
  s += ( long long )( v + 1 ) * ( p[ v ] + 1 );
 k = counts( c );
 return( s );
 }

void prim( const std::string & c , int n0 , int r , unsigned seed )
{
 const Input I = make( c , n0 , false , seed );
 const auto A = arcs( I );
 Cell C( "prim" , I.kind , std::size_t( I.n ) , A.size() , r );
 priorityQueues( C , I , A , source( I ) ,
		 []( const auto & g , int s , auto & q , Counts & k ) {
		  return( primRun( g , s , q , k ) );
		  } );
 }

/// kruskal() of the book on the MFSET M: the weight of the forest
template< class M >
long long kruskalRun( int n ,
		      const std::vector< ADS::WeightedEdge< int > > & E ,
		      Counts & k )
{
 M sets( std::max( n , 1 ) );
 ADS::MergeCounts c;
 long long s = 0;
 for( const auto & e : ADS::kruskal( n , E , sets , 0 , &c ) )
  s += e.w;
 k = { { "merges" , c.merges } , { "unions" , c.unions } };
 return( s );
 }

void kruskal( const std::string & c , int n0 , int r , unsigned seed )
{
 const Input I = make( c , n0 , false , seed );
 const int n = I.n;
 std::vector< ADS::WeightedEdge< int > > E;
 for( const auto & [ u , v , w ] : edgesOf( I , arcs( I ) ) )
  E.push_back( { u , v , w } );
 Cell C( "kruskal" , I.kind , std::size_t( n ) , E.size() , r );
 using ADS::Union;
 using ADS::Compression;
#ifdef ADS_HAS_BOOST
 for( const char * who : { "Boost disjoint_sets" ,
			   "Boost disjoint_sets A/A" } )
  C( who ,
     [ & ]( Counts & k ) { return( kruskalRun< BoostSets >( n , E , k ) ); } );
#endif
 C( "ADS UnionFind" , [ & ]( Counts & k ) {
  return( kruskalRun< ADS::UnionFind >( n , E , k ) );
  } );
 C( "ADS DisjointSets rank full" , [ & ]( Counts & k ) {
  return( kruskalRun< ADS::DisjointSets< Union::RANK , Compression::FULL > >(
    n , E , k ) );
  } );
 C( "ADS MFSet" ,
    [ & ]( Counts & k ) { return( kruskalRun< ADS::MFSet >( n , E , k ) ); } );
 }

/// the components of scc of the graph g by one of scc() of the book,
/// sccTarjan() and sccPearce(): the number of components
template< class G , class F >
long long sccRun( const G & g , Counts & k , F && scc )
{
 const auto c = scc( g );
 const long long K = c.empty() ? 0 : *std::max_element( c.begin() , c.end() );
 k = { { "components" , K } };
 return( K );
 }

/// scc() of the book on the graph g
template< class G >
long long sccRun( const G & g , Counts & k )
{
 return( sccRun( g , k , []( const auto & h ) { return( ADS::scc( h ) ); } ) );
 }

void scc( const std::string & c , int n0 , int r , unsigned seed )
{
 const Input I = make( c , n0 , true , seed );
 const int n = I.n;
 const auto A = arcs( I );
 Cell C( "scc" , I.kind , std::size_t( n ) , A.size() , r );
 if( measured( { "std vector" , "std vector A/A" } ) ) {
  const StdGraph< false > G( n , A , true );
  for( const char * who : { "std vector" , "std vector A/A" } )
   C( who , [ & ]( Counts & k ) { return( sccRun( G , k ) ); } );
  }
#ifdef ADS_HAS_BOOST
 if( measured( { "Boost csr" } ) ) {
  const BoostGraph< false > G( n , A , true );
  C( "Boost csr" , [ & ]( Counts & k ) { return( sccRun( G , k ) ); } );
  }
 if( measured( { "Boost csr strong_components" } ) ) {
  const BoostGraph< false > G( n , A , true );
  C( "Boost csr strong_components" , [ & ]( Counts & k ) {
   std::vector< unsigned > c( static_cast< std::size_t >( n ) );
   const long long K =
     n == 0 ? 0
	    : ( long long )boost::strong_components(
		G.g , boost::make_iterator_property_map(
		       c.begin() , boost::get( boost::vertex_index , G.g ) ) );
   k = { { "components" , K } };
   return( K );
   } );
  }
#endif
 if( ! measured( { "ADS StaticGraph" , "ADS StaticGraph sccTarjan" ,
		   "ADS StaticGraph sccPearce" } ) )
  return;
 const ADS::StaticGraph<> S(
   ADS::StaticGraph< int >( n , edgesOf( I , A ) , true ) );
 C( "ADS StaticGraph" , [ & ]( Counts & k ) { return( sccRun( S , k ) ); } );
 C( "ADS StaticGraph sccTarjan" , [ & ]( Counts & k ) {
  return(
    sccRun( S , k ,
	    []( const auto & h ) { return( ADS::sccTarjan( h ) ); } ) );
  } );
 C( "ADS StaticGraph sccPearce" , [ & ]( Counts & k ) {
  return(
    sccRun( S , k ,
	    []( const auto & h ) { return( ADS::sccPearce( h ) ); } ) );
  } );
 }

/// the blocks and the cut nodes of a decomposition, as one number
long long bccDigest( long long blocks , long long cuts , Counts & k )
{
 k = { { "blocks" , blocks } , { "cuts" , cuts } };
 return( blocks * 1000003 + cuts );
 }

void bcc( const std::string & c , int n0 , int r , unsigned seed )
{
 const Input I = make( c , n0 , false , seed );
 const int n = I.n;
 const auto A = arcs( I );
 Cell C( "bcc" , I.kind , std::size_t( n ) , A.size() , r );
#ifdef ADS_HAS_BOOST
 if( measured( { "Boost adjacency_list" , "Boost adjacency_list A/A" } ) ) {
  using BG = boost::adjacency_list<
    boost::vecS , boost::vecS , boost::undirectedS , boost::no_property ,
    boost::property< boost::edge_index_t , std::size_t > >;
  BG G{ std::size_t( n ) };
  std::size_t m = 0;
  for( const auto & [ u , v , w ] : edgesOf( I , A ) )
   boost::add_edge( std::size_t( u ) , std::size_t( v ) , m++ , G );
  for( const char * who :
       { "Boost adjacency_list" , "Boost adjacency_list A/A" } )
   C( who , [ & ]( Counts & k ) {
    std::vector< std::size_t > comp( m );
    std::vector< std::size_t > art;
    const auto b = boost::biconnected_components(
      G ,
      boost::make_iterator_property_map( comp.begin() ,
					 boost::get( boost::edge_index ,
						     G ) ) ,
      std::back_inserter( art ) );
    return( bccDigest( ( long long )b.first , ( long long )art.size() , k ) );
    } );
  }
#endif
 if( ! measured( { "ADS StaticGraph" , "ADS StaticGraph arcBlocks" } ) )
  return;
 const ADS::StaticGraph<> S(
   ADS::StaticGraph< int >( n , edgesOf( I , A ) , false ) );
 C( "ADS StaticGraph" , [ & ]( Counts & k ) {
  const ADS::BiconnectedComponents B = ADS::biconnectedComponents( S );
  return( bccDigest( B.blocks() , ( long long )B.cutNodes().size() , k ) );
  } );
 // the block of each arc written out, as Boost writes that of each edge
 C( "ADS StaticGraph arcBlocks" , [ & ]( Counts & k ) {
  const ADS::BiconnectedComponents B = ADS::biconnectedComponents( S );
  const std::vector< int > a = B.arcBlocks( S );
  // a simple graph: every arc in a block
  if( std::count( a.begin() , a.end() , -1 ) != 0 )
   return( -1LL );
  return( bccDigest( B.blocks() , ( long long )B.cutNodes().size() , k ) );
  } );
 }

/// a closed walk of m distinct edges among n nodes, oriented or not, each
/// step to a random node by an edge not yet used: an Eulerian graph
Input closedWalk( int n , std::size_t m , bool directed , std::mt19937_64 & g )
{
 Input I{ n , {} , directed , {} };
 std::set< std::pair< int , int > > used;
 auto key = [ & ]( int u , int v ) {
  return( directed ? std::pair( u , v )
		    : std::pair( std::min( u , v ) , std::max( u , v ) ) );
  };
 int at = 0;
 for( ; ; ) {
  const bool close =
    ( I.E.size() + 1 >= m ) && ( at != 0 ) && ! used.count( key( at , 0 ) );
  const int v = close ? 0 : int( g() % unsigned( n ) );
  if( ( v == at ) || used.count( key( at , v ) ) )
   continue;
  used.insert( key( at , v ) );
  I.E.emplace_back( at , v , 1 );
  at = v;
  if( ( at == 0 ) && ( I.E.size() >= m ) )
   return( I );
  }
 }

/// eulerianTrail() on the graph g: a digest of the trail
template< class G >
long long eulerRun( const G & g , Counts & k )
{
 const auto T = ADS::eulerianTrail( g );
 long long s = 0;
 if( T )
  for( std::size_t i = 0 ; i < T->size() ; ++i )
   s += ( long long )( i % 7 + 1 ) * ( ( *T )[ i ] + 1 );
 k = { { "nodes" , T ? ( long long )T->size() : -1 } };
 return( s );
 }

void euler( const std::string & c , int n , int r , unsigned seed )
{
 if( n < 3 )
  return;
 std::mt19937_64 g( seed + unsigned( n ) );
 const Input I = closedWalk( n , 4 * std::size_t( n ) , c == "walk" , g );
 const auto A = arcs( I );
 Cell C( "euler" , c , std::size_t( n ) , I.E.size() , r );
 if( measured( { "std vector" , "std vector A/A" } ) ) {
  const StdGraph< false > G( n , A , I.directed );
  for( const char * who : { "std vector" , "std vector A/A" } )
   C( who , [ & ]( Counts & k ) { return( eulerRun( G , k ) ); } );
  }
#ifdef ADS_HAS_BOOST
 if( measured( { "Boost csr" } ) ) {
  const BoostGraph< false > G( n , A , I.directed );
  C( "Boost csr" , [ & ]( Counts & k ) { return( eulerRun( G , k ) ); } );
  }
#endif
 if( ! measured( { "ADS StaticGraph" } ) )
  return;
 const ADS::StaticGraph<> S(
   ADS::StaticGraph< int >( n , edgesOf( I , A ) , I.directed ) );
 C( "ADS StaticGraph" , [ & ]( Counts & k ) { return( eulerRun( S , k ) ); } );
 }

/// maxCardinalityMatching() on the graph g: the size of the matching
template< class G >
long long matchingRun( const G & g , Counts & k )
{
 long long s = 0;
 for( int v : ADS::maxCardinalityMatching( g ) )
  s += v != ADS::NIL;
 k = { { "matched" , s } };
 return( s / 2 );
 }

void matching( const std::string & c , int n0 , int r , unsigned seed )
{
 const Input I = make( c , n0 , false , seed );
 const int n = I.n;
 const auto A = arcs( I );
 const auto E = edgesOf( I , A );
 Cell C( "matching" , I.kind , std::size_t( n ) , E.size() , r );
#ifdef ADS_LEMON_MATCHING
 if( measured( { "LEMON MaxMatching" } ) ) {
  lemon::SmartGraph G;
  for( int u = 0 ; u < n ; ++u )
   G.addNode();
  for( const auto & [ u , v , w ] : E )
   G.addEdge( G.nodeFromId( u ) , G.nodeFromId( v ) );
  C( "LEMON MaxMatching" , [ & ]( Counts & k ) {
   lemon::MaxMatching< lemon::SmartGraph > M( G );
   M.run();
   const long long s = M.matchingSize();
   k = { { "matched" , 2 * s } };
   return( s );
   } );
  }
#endif
#ifdef ADS_HAS_BOOST
 if( measured( { "Boost adjacency_list edmonds" } ) ) {
  using BG =
    boost::adjacency_list< boost::vecS , boost::vecS , boost::undirectedS >;
  BG G( static_cast< std::size_t >( n ) );
  for( const auto & [ u , v , w ] : E )
   boost::add_edge( std::size_t( u ) , std::size_t( v ) , G );
  C( "Boost adjacency_list edmonds" , [ & ]( Counts & k ) {
   std::vector< std::size_t > mate( static_cast< std::size_t >( n ) );
   boost::edmonds_maximum_cardinality_matching( G , mate.data() );
   const long long s = ( long long )boost::matching_size( G , mate.data() );
   k = { { "matched" , 2 * s } };
   return( s );
   } );
  }
#endif
 if( measured( { "std vector" , "std vector A/A" } ) ) {
  const StdGraph< false > G( n , A , false );
  for( const char * who : { "std vector" , "std vector A/A" } )
   C( who , [ & ]( Counts & k ) { return( matchingRun( G , k ) ); } );
  }
 if( ! measured( { "ADS StaticGraph" } ) )
  return;
 const ADS::StaticGraph<> S( ADS::StaticGraph< int >( n , E , false ) );
 C( "ADS StaticGraph" ,
    [ & ]( Counts & k ) { return( matchingRun( S , k ) ); } );
 }

void wmatching( int n , int r , unsigned seed )
{
 if( n < 2 )
  return;
 std::mt19937_64 g( seed + unsigned( n ) );
 const Input I = gnm( n , 4 * std::size_t( n ) , false , g );
 const auto E = edgesOf( I , arcs( I ) );
 Cell C( "wmatching" , "gnm4" , std::size_t( n ) , E.size() , r );
 std::vector< std::tuple< int , int , long long > > L;
 for( const auto & [ u , v , w ] : E )
  L.emplace_back( u , v , w );
 for( const char * who : { "ADS" , "ADS A/A" } )
  C( who , [ & ]( Counts & k ) {
   const auto M = ADS::maxWeightMatching( n , L );
   k = { { "edges" , ( long long )M.second.size() } };
   return( M.first );
   } );
 C( "ADS Galil" , [ & ]( Counts & k ) {
  const auto M = ADS::maxWeightMatchingGalil( n , L );
  k = { { "edges" , ( long long )M.second.size() } };
  return( M.first );
  } );
#ifdef ADS_LEMON_MATCHING
 if( measured( { "LEMON MaxWeightedMatching" } ) ) {
  lemon::SmartGraph G;
  lemon::SmartGraph::EdgeMap< long long > W( G );
  for( int u = 0 ; u < n ; ++u )
   G.addNode();
  for( const auto & [ u , v , w ] : L )
   W.set( G.addEdge( G.nodeFromId( u ) , G.nodeFromId( v ) ) , w );
  C( "LEMON MaxWeightedMatching" , [ & ]( Counts & k ) {
   lemon::MaxWeightedMatching< lemon::SmartGraph ,
			       lemon::SmartGraph::EdgeMap< long long > >
     M( G , W );
   M.run();
   k = { { "edges" , ( long long )M.matchingSize() } };
   return( ( long long )M.matchingWeight() );
   } );
  }
#endif
#ifdef ADS_HAS_BOOST
 if( measured( { "Boost adjacency_list" } ) ) {
  using BG = boost::adjacency_list<
    boost::vecS , boost::vecS , boost::undirectedS , boost::no_property ,
    boost::property< boost::edge_weight_t , long long > >;
  BG G( static_cast< std::size_t >( n ) );
  for( const auto & [ u , v , w ] : L )
   boost::add_edge( std::size_t( u ) , std::size_t( v ) , w , G );
  C( "Boost adjacency_list" , [ & ]( Counts & k ) {
   return( bounded( "Boost adjacency_list" , [ & ]() {
    std::vector< boost::graph_traits< BG >::vertex_descriptor > mate(
      static_cast< std::size_t >( n ) );
    boost::maximum_weighted_matching( G , mate.data() );
    long long s = 0 , e = 0;
    for( const auto & [ u , v , w ] : L )
     if( mate[ std::size_t( u ) ] == std::size_t( v ) ) {
      s += w;
      ++e;
      }
    k = { { "edges" , e } };
    return( s );
    } ) );
   } );
  }
#endif
 }

/// the perfect matching of least cost on n nodes: G( n , 4 n ) with a
/// random perfect matching added (gnm4), the 6 nearest neighbors of random
/// points (geom6) and the grid of an even side (grid)
void pmatching( const std::string & c , int n0 , int r , unsigned seed )
{
 std::mt19937_64 g( seed + unsigned( n0 ) );
 Input I;
 if( c == "gnm4" ) {
  const int n = std::max( 2 , n0 - n0 % 2 );
  I = gnm( n , 4 * std::size_t( n ) , false , g );
  std::vector< int > P( static_cast< std::size_t >( n ) );
  std::iota( P.begin() , P.end() , 0 );
  std::shuffle( P.begin() , P.end() , g );
  for( std::size_t i = 0 ; i + 1 < P.size() ; i += 2 )
   I.E.emplace_back( P[ i ] , P[ i + 1 ] , 1 + int( g() % MAXW ) );
  }
 else if( c == "geom6" )
  I = geometric( std::max( 2 , n0 - n0 % 2 ) , false , g , 6 );
 else {
  int s = std::max( 2 , int( std::sqrt( double( n0 ) ) ) );
  I = grid( ( s + s % 2 ) * ( s + s % 2 ) , false , g );
  }
 const int n = I.n;
 std::vector< std::tuple< int , int , long long > > L;
 for( const auto & [ u , v , w ] : I.E )
  L.emplace_back( u , v , w );
 Cell C( "pmatching" , c , std::size_t( n ) , L.size() , r );
 for( const char * who : { "ADS" , "ADS A/A" } )
  C( who , [ & ]( Counts & k ) {
   const auto R = ADS::minCostPerfectMatching( n , L );
   k = { { "blossoms" , ( long long )( R.parent.size() ) - n } };
   return( R.perfect ? ( long long )R.cost : -1LL );
   } );
#ifdef ADS_LEMON_MATCHING
 if( measured( { "LEMON MaxWeightedPerfectMatching" } ) ) {
  lemon::SmartGraph G;
  lemon::SmartGraph::EdgeMap< long long > W( G );
  for( int u = 0 ; u < n ; ++u )
   G.addNode();
  for( const auto & [ u , v , w ] : L )
   W.set( G.addEdge( G.nodeFromId( u ) , G.nodeFromId( v ) ) , -w );
  C( "LEMON MaxWeightedPerfectMatching" , [ & ]( Counts & ) {
   lemon::MaxWeightedPerfectMatching< lemon::SmartGraph ,
				      lemon::SmartGraph::EdgeMap< long long > >
     M( G , W );
   return( M.run() ? -( long long )M.matchingWeight() : -1LL );
   } );
  }
#endif
#ifdef ADS_HAS_BLOSSOM5
 for( const char * who : { "Blossom V" , "Blossom V greedy" } )
  C( who , [ & ]( Counts & ) {  // its fractional start, or the greedy one
   PerfectMatching M( n , int( L.size() ) );
   M.options.verbose = false;
   M.options.fractional_jumpstart = std::string( who ) == "Blossom V";
   for( const auto & [ u , v , w ] : L )
    M.AddEdge( u , v , PerfectMatching::REAL( w ) );
   M.Solve();
   long long s = 0;
   for( std::size_t e = 0 ; e < L.size() ; ++e )
    if( M.GetSolution( int( e ) ) )
     s += std::get< 2 >( L[ e ] );
   return( s );
   } );
#endif
#ifdef ADS_HAS_BOOST
 // up to 2000 nodes, on which it takes some seconds, the weights a large
 // constant minus the costs, so that a matching of largest weight has the
 // largest size, the parallel edges but the lightest left out; bounded in
 // time, as it may not end
 if( ( n <= 2000 ) && measured( { "Boost adjacency_list" } ) ) {
  using BG = boost::adjacency_list<
    boost::vecS , boost::vecS , boost::undirectedS , boost::no_property ,
    boost::property< boost::edge_weight_t , long long > >;
  const long long big = ( long long )n * MAXW + 1;
  std::map< std::pair< int , int > , long long > P;  // the lightest of
  for( const auto & [ u , v , w ] : L ) {            // the parallel edges
   const std::pair< int , int > k( std::min( u , v ) , std::max( u , v ) );
   const auto it = P.find( k );
   if( ( it == P.end() ) || ( w < it->second ) )
    P[ k ] = w;
   }
  BG G( static_cast< std::size_t >( n ) );
  for( const auto & [ k , w ] : P )
   boost::add_edge( std::size_t( k.first ) , std::size_t( k.second ) ,
		    big - w ,
		    G );
  C( "Boost adjacency_list" , [ & ]( Counts & ) {
   return( bounded( "Boost adjacency_list" , [ & ]() {
    std::vector< boost::graph_traits< BG >::vertex_descriptor > mate(
      static_cast< std::size_t >( n ) );
    boost::maximum_weighted_matching( G , mate.data() );
    long long s = 0 , e = 0;
    for( const auto & [ k , w ] : P )
     if( mate[ std::size_t( k.first ) ] == std::size_t( k.second ) ) {
      s += w;
      ++e;
      }
    return( 2 * e == n ? s : -1LL );
    } ) );
   } );
  }
#endif
 }

/// n random merges and n finds on the MFSET M
template< class M >
long long setsRun( int n , const std::vector< std::pair< int , int > > & U ,
		   const std::vector< std::pair< int , int > > & F ,
		   Counts & k )
{
 M sets( n );
 long long unions = 0 , s = 0;
 for( const auto & [ a , b ] : U )
  unions += sets.merge( a , b );
 for( const auto & [ a , b ] : F )
  s += sets.same( a , b );
 k = { { "unions" , unions } };
 return( s );
 }

void unionFind( int n , int r , unsigned seed )
{
 std::mt19937_64 g( seed + unsigned( n ) );
 std::vector< std::pair< int , int > > U( n ) , F( n );
 for( auto & [ a , b ] : U ) {
  a = int( g() % n );
  b = int( g() % n );
  }
 for( auto & [ a , b ] : F ) {
  a = int( g() % n );
  b = int( g() % n );
  }
 Cell C( "union-find" , "random" , std::size_t( n ) , 2 * std::size_t( n ) ,
	 r );
 using ADS::Union;
 using ADS::Compression;
#ifdef ADS_HAS_BOOST
 for( const char * who : { "Boost disjoint_sets" ,
			   "Boost disjoint_sets A/A" } )
  C( who ,
     [ & ]( Counts & k ) { return( setsRun< BoostSets >( n , U , F ,
							 k ) ); } );
#endif
 C( "ADS UnionFind" , [ & ]( Counts & k ) {
  return( setsRun< ADS::UnionFind >( n , U , F , k ) );
  } );
 C( "ADS DisjointSets rank full" , [ & ]( Counts & k ) {
  return( setsRun< ADS::DisjointSets< Union::RANK , Compression::FULL > >(
    n , U , F , k ) );
  } );
 C( "ADS MFSet" ,
    [ & ]( Counts & k ) { return( setsRun< ADS::MFSet >( n , U , F ,
							 k ) ); } );
 }

/// the costs of a square map of side s, a fifth of the cells blocked
/// (cost 0), the others of cost 1 if unit, in [ 1 , 9 ] otherwise
std::vector< unsigned char > gridMap( int s , bool unit , unsigned seed )
{
 std::mt19937_64 g( seed + unsigned( s ) );
 std::vector< unsigned char > c( std::size_t( s ) * std::size_t( s ) );
 for( auto & x : c )
  x = ( g() % 5 == 0 ) ? 0 : unit ? 1 : ( unsigned char )( 1 + g() % 9 );
 return( c );
 }

/// distance() (grid-bfs) or shortestPaths() on IndexedDaryHeap< P , 4 >
/// (grid-dijkstra) on the implicit grid and on its explicit graph
void gridSearch( const char * bench , int n0 , bool eight , int r ,
		 unsigned seed )
{
 const bool sp = std::string( bench ) == "grid-dijkstra";
 const int s = std::max( 2 , int( std::sqrt( double( n0 ) ) ) );
 const auto cost = gridMap( s , ! sp , seed );
 using Grid = ADS::GridGraph< int , unsigned char >;
 const Grid G( s , s , cost ,
	       eight ? ADS::GridMoves::EIGHT : ADS::GridMoves::FOUR ,
	       ADS::Corners::NO_CUT , 5 , 7 );
 // the source: the free cell nearest to the center
 int src = G.V().front();
 for( int d = 0 , c = s / 2 ; d < s ; ++d )
  if( G.hasNode( c * s + c + d ) ) {
   src = c * s + c + d;
   break;
   }
 std::size_t arcs = 0;
 for( int u : G.V() )
  G.forEachAdj( u , [ & ]( int ) { ++arcs; } );
 const std::string c = eight ? "8 moves" : "4 moves";
 Cell C( bench , c , std::size_t( s ) * std::size_t( s ) , arcs , r );
 auto run = [ & ]( const auto & g , Counts & k ) -> long long {
  if( ! sp )
   return(
     bfsRun( g , src , ADS::ArrayQueue< int >( std::max( g.n() , 1 ) ) , k ) );
  ADS::IndexedDaryHeap< Priority , 4 > q( std::max( g.bound() , 1 ) );
  return( spRun( g , src , q , k ) );
  };
 for( const char * who : { "ADS GridGraph" , "ADS GridGraph A/A" } )
  C( who , [ & ]( Counts & k ) { return( run( G , k ) ); } );
 if( measured( { "ADS StaticGraph" } ) ) {
  const ADS::StaticGraph< int > S( G );
  C( "ADS StaticGraph" , [ & ]( Counts & k ) { return( run( S , k ) ); } );
  }
#ifdef ADS_HAS_BOOST
 if( ! eight && measured( { "Boost grid_graph" } ) ) {
  const BoostGrid B( s , cost );
  C( "Boost grid_graph" , [ & ]( Counts & k ) { return( run( B , k ) ); } );
  }
#endif
 }

/// the moves of a square map of side s as a plain code would scan them:
/// the bounds, the four sides read once, a corner when its two sides are
/// free (no cut corners), 5 for a side and 7 for a corner
struct PlainGrid
{
 int s;
 bool eight;
 const std::vector< unsigned char > & c;
 template< class F >
 void forEachEdge( int u , F && f ) const {
  const int r = u / s , q = u - r * s;
  const bool up = r > 0 , dn = r + 1 < s , lf = q > 0 , rt = q + 1 < s;
  const bool n = up && c[ u - s ] , so = dn && c[ u + s ];
  const bool w = lf && c[ u - 1 ] , e = rt && c[ u + 1 ];
  if( eight && n && w && c[ u - s - 1 ] )
   f( u - s - 1 , 7 );
  if( n )
   f( u - s , 5 );
  if( eight && n && e && c[ u - s + 1 ] )
   f( u - s + 1 , 7 );
  if( w )
   f( u - 1 , 5 );
  if( e )
   f( u + 1 , 5 );
  if( eight && so && w && c[ u + s - 1 ] )
   f( u + s - 1 , 7 );
  if( so )
   f( u + s , 5 );
  if( eight && so && e && c[ u + s + 1 ] )
   f( u + s + 1 , 7 );
  }
 };

/// grid-scan: the moves out of every free cell of a map of unit costs, a
/// fifth of the cells blocked, by forEachEdge(), with four and eight moves
/// (no cut corners): GridGraph against the plain scan above and, for four
/// moves, the grid_graph of Boost; the sum of the heads and of the weights
/// is the result, the same for all
void gridScan( int n0 , bool eight , int r , unsigned seed )
{
 const int s = std::max( 2 , int( std::sqrt( double( n0 ) ) ) );
 const auto cost = gridMap( s , true , seed );
 using Grid = ADS::GridGraph< int , unsigned char >;
 const Grid G( s , s , cost ,
	       eight ? ADS::GridMoves::EIGHT : ADS::GridMoves::FOUR ,
	       ADS::Corners::NO_CUT , 5 , 7 );
 const std::vector< int > V = G.V();
 std::size_t arcs = 0;
 for( int u : V )
  G.forEachAdj( u , [ & ]( int ) { ++arcs; } );
 const std::string c = eight ? "8 moves" : "4 moves";
 Cell C( "grid-scan" , c , std::size_t( s ) * std::size_t( s ) , arcs , r );
 auto run = [ & ]( const auto & g , Counts & ) -> long long {
  long long t = 0;
  for( int u : V )
   g.forEachEdge( u , [ & ]( int v , int w ) { t += v + w; } );
  return( t );
  };
 for( const char * who : { "ADS GridGraph" , "ADS GridGraph A/A" } )
  C( who , [ & ]( Counts & k ) { return( run( G , k ) ); } );
 const PlainGrid P{ s , eight , cost };
 C( "plain" , [ & ]( Counts & k ) { return( run( P , k ) ); } );
#ifdef ADS_HAS_BOOST
 if( ! eight && measured( { "Boost grid_graph" } ) ) {
  const BoostGrid B( s , cost );
  C( "Boost grid_graph" , [ & ]( Counts & k ) { return( run( B , k ) ); } );
  }
#endif
 }

}  // end( namespace )

/*--------------------------------------------------------------------------*/

int main( int argc , char ** argv )
{
 const Options o( argc , argv , { 100000 , 1000000 } );
 const int r = o.runs;
 // ADS_GRAPHS, if set, the benchmarks to run, separated by commas
 const char * only = std::getenv( "ADS_GRAPHS" );
 auto want = [ & ]( const std::string & b ) {
  if( ! only )
   return( true );
  const std::string l = std::string( "," ) + only + ",";
  return( l.find( "," + b + "," ) != std::string::npos );
  };
 for( std::size_t n0 : o.sizes ) {
  const int n = int( n0 );
  if( want( "bfs" ) )
   for( const char * c : { "gnm4" , "grid" , "road" , "rmat" } )
    bfs( c , n , r , o.seed );
  if( want( "dijkstra" ) )
   for( const char * c :
	{ "gnm4" , "gnm16" , "grid" , "road" , "rmat" , "fan" , "comb" } )
    dijkstra( c , n , r , o.seed );
  if( want( "wsbound" ) && ! listing() )
   for( const char * c : { "fan" , "comb" , "grid" , "road" } )
    wsbound( c , n , o.seed );
  if( want( "bfm" ) )
   for( const char * c : { "grid" , "road" } )
    bfm( c , n , r , o.seed );
  if( want( "prim" ) )
   for( const char * c : { "gnm4" , "grid" , "road" , "rmat" } )
    prim( c , n , r , o.seed );
  if( want( "kruskal" ) )
   for( const char * c : { "gnm4" , "grid" , "road" , "rmat" } )
    kruskal( c , n , r , o.seed );
  if( want( "scc" ) )
   for( const char * c : { "gnm4" , "road" , "rmat" } )
    scc( c , n / 10 , r , o.seed );
  if( want( "bcc" ) )
   for( const char * c : { "gnm4" , "grid" , "road" , "rmat" } )
    bcc( c , n , r , o.seed );
  if( want( "euler" ) )
   for( const char * c : { "walk" , "uwalk" } )
    euler( c , n , r , o.seed );
  if( want( "matching" ) )
   for( const char * c : { "gnm4" , "grid" , "rmat" } )
    matching( c , n , r , o.seed );
  if( want( "wmatching" ) )
   wmatching( n / 50 , r , o.seed );
  if( want( "pmatching" ) )
   for( const char * c : { "gnm4" , "geom6" , "grid" } )
    pmatching( c , n / 10 , r , o.seed );
  if( want( "union-find" ) )
   unionFind( n , r , o.seed );
  for( const char * b : { "grid-bfs" , "grid-dijkstra" } )
   if( want( b ) )
    for( bool eight : { false , true } )
     gridSearch( b , n , eight , r , o.seed );
  if( want( "grid-scan" ) )
   for( bool eight : { false , true } )
    gridScan( n , eight , r , o.seed );
  }
 return( 0 );
 }

/*--------------------------------------------------------------------------*/
/*--------------------------- End File graphs.cpp --------------------------*/
/*--------------------------------------------------------------------------*/
