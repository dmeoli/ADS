/*--------------------------------------------------------------------------*/
/*---------------------- File AllPairsShortestPaths.h ----------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * The shortest paths between all the pairs of nodes, section 13.5: with the
 * nodes \f$ v_0 , \ldots , v_{n-1} \f$, a path is \f$ k \f$-bound if it passes
 * through no node of { v_k , ... , v_{n-1} } but its ends, and the least cost
 * of the k-bound paths from u to v is
 * \f[
 *   d^k[ u ][ v ] = \min\{ d^{k-1}[ u ][ v ] , d^{k-1}[ u ][ k - 1 ] +
 *                   d^{k-1}[ k - 1 ][ v ] \} ,
 * \f]
 * from \f$ d^0 \f$ the costs of the edges, 0 on the diagonal and
 * \f$ +\infty \f$ elsewhere, with p[ u ][ v ] the predecessor of v on the path
 * from u. `floydWarshall()` overwrites d and p for k = 1 , ... , n,
 * \f$ \Theta( n^3 ) \f$ time and \f$ \Theta( n^2 ) \f$ space, with costs of
 * any sign; of parallel edges \f$ d^0 \f$ takes the lightest, and of a loop
 * only a negative cost. There is a negative cycle through u if and only if
 * d[ u ][ u ] < 0 after the rounds of its nodes: then negativeCycle is true
 * and the rounds stop there, since beyond it the entries may fall
 * exponentially in n (Hougardy, 2010) and overflow D, while up to it each
 * entry is the cost of a path or the sum of two, which must stay strictly
 * between -infinity< D >() and infinity< D >(). The row u of p is the tree
 * of the shortest paths from u, as a vector of parents. The matrices have
 * `bound()` rows, and those of a deleted node, its column and its place on
 * the diagonal too, stay at \f$ +\infty \f$ and `NIL`.
 *
 * `addEdge()` updates d and p after the insertion of an edge ( a , b ) of
 * cost w in \f$ O( n^2 ) \f$, since a path that improves goes through it once:
 * \f$ d[ u ][ v ] = \min\{ d[ u ][ v ] , d[ u ][ a ] + w + d[ b ][ v ] \}
 * \f$, which needs that the edge closes no negative cycle, i.e., that
 * w + d[ b ][ a ] >= 0 (exercise 13.5). A deletion has no such update: the
 * paths that used the edge may need any other one.
 *
 * The contracts [see `Contract.h`]: `addEdge()` needs two distinct nodes of
 * the matrix and an edge that closes no negative cycle; at the level of
 * the audits, unless there is a negative cycle, each row of the distances
 * found meets the conditions of Bellman on the edges of the graph, every
 * parallel copy included, and its predecessors lead back to the source
 * along edges that realize the distances, and `addEdge()` leaves the
 * distances closed under the triangle inequality. The functions are
 * defined in `AllPairsShortestPaths.tpp`.
 *
 * \see A. Montresor, Algoritmi e Strutture Dati, 2025, section 13.5,
 *      https://algoritmicamente.it/materiali/libro/capitoli/cap13.pdf
 * \see R. W. Floyd, Algorithm 97: Shortest path, Communications of the ACM
 *      5(6), 345, 1962, doi:10.1145/367766.368168
 * \see S. Warshall, A theorem on Boolean matrices, Journal of the ACM 9(1),
 *      11-12, 1962, doi:10.1145/321105.321107
 * \see S. Hougardy, The Floyd-Warshall algorithm on graphs with negative
 *      cycles, Information Processing Letters 110(8-9), 279-281, 2010,
 *      doi:10.1016/j.ipl.2010.02.001
 *
 * \author Donato Meoli \n
 *         Dipartimento di Informatica \n
 *         Università di Pisa \n
 *
 * \copyright &copy; by Donato Meoli
 */
/*--------------------------------------------------------------------------*/
/*----------------------------- DEFINITIONS --------------------------------*/
/*--------------------------------------------------------------------------*/

#ifndef __ADS_AllPairsShortestPaths
 #define __ADS_AllPairsShortestPaths
/* self-identification: #endif constant */

/*--------------------------------------------------------------------------*/
/*------------------------------ INCLUDES ----------------------------------*/
/*--------------------------------------------------------------------------*/

#include "ADS/Contract.h"
#include "ADS/graph/Graph.h"
#include "ADS/graph/ShortestPaths.h"

#include <algorithm>
#include <vector>

/*--------------------------------------------------------------------------*/
/*--------------------------- NAMESPACE ------------------------------------*/
/*--------------------------------------------------------------------------*/

namespace ADS
{

/// the distances, the predecessors and whether there is a negative cycle
template< class D >
struct AllPairs
{
 std::vector< std::vector< D > > d;    ///< the distance of each pair
 std::vector< std::vector< int > > p;  ///< the predecessor of each pair
 bool negativeCycle = false;           ///< whether a negative cycle exists
 };

/// the shortest paths between all the pairs of nodes
///
/// In pseudocode (section 13.5), d and p overwritten for k = 1 , ... , n:
/// \f[
/// \class{pseudocode}{\begin{array}{r@{\quad}l}
/// 1 & \textbf{function}\ \mathrm{floydWarshall}( G )\quad \triangleright
///     \ p[ u ][ v ] \text{ the node before } v \text{ on the path} \cr
/// 2 & \quad \textbf{foreach}\ u , v \in V\ \textbf{do}\quad \triangleright
///     \ \text{the paths with no intermediate node} \cr
/// 3 & \qquad ( d[ u ][ v ] , p[ u ][ v ] ) \gets ( 0 , \textbf{nil} )
///     \text{ if } u = v \text{, } ( \min w( u , v ) , u ) \text{ if }
///     ( u , v ) \in E \text{, else } ( \infty , \textbf{nil} )\quad
///     \triangleright\ \text{the least of } 0 \text{ and a loop} \cr
/// 4 & \quad \textbf{foreach}\ k \in V\ \textbf{do}\quad \triangleright
///     \ \text{now also through } k \cr
/// 5 & \qquad \textbf{if}\ d[ u ][ u ] < 0 \text{ for some } u
///     \ \textbf{then return}\ ( d , p , \textbf{true} )\quad
///     \triangleright\ \text{a negative cycle} \cr
/// 6 & \qquad \textbf{foreach}\ u , v \in V\ \textbf{do} \cr
/// 7 & \qquad\quad \textbf{if}\ d[ u ][ k ] + d[ k ][ v ] < d[ u ][ v ]
///     \ \textbf{then}\ ( d[ u ][ v ] , p[ u ][ v ] ) \gets ( d[ u ][ k ] +
///     d[ k ][ v ] , p[ k ][ v ] ) \cr
/// 8 & \quad \textbf{return}\ ( d , p , \text{whether } d[ u ][ u ] < 0
///     \text{ for some } u )
/// \end{array}}
/// \f]
/// \post the distances meet the conditions of Bellman on every edge of
///       \f$ G \f$ and are realized by \f$ p \f$, unless `negativeCycle`
///       (audit)
template< Graph G >
ADS_LEVEL_TAG AllPairs< typename G::Weight > floydWarshall( const G & g );

/// the insertion of the edge \f$ ( a , b ) \f$ of cost \f$ w \f$,
/// \f$ O( n^2 ) \f$
///
/// In pseudocode (exercise 13.5), a path that improves using the edge once:
/// \f[
/// \class{pseudocode}{\begin{array}{r@{\quad}l}
/// 1 & \textbf{procedure}\ \mathrm{addEdge}( d , p , a , b , w )\quad
///     \triangleright\ \text{the new edge } ( a , b ) \text{ of weight } w
///     \cr
/// 2 & \quad \textbf{if}\ d[ a ][ b ] \le w\ \textbf{then return}\quad
///     \triangleright\ \text{no path gets shorter} \cr
/// 3 & \quad ( d' , p' ) \gets ( d , p )\quad \triangleright
///     \ \text{the old tables} \cr
/// 4 & \quad \textbf{foreach}\ u , v \in V \text{ with } d'[ u ][ a ] + w +
///     d'[ b ][ v ] < d[ u ][ v ]\ \textbf{do}\quad \triangleright
///     \ \text{through } ( a , b ) \cr
/// 5 & \qquad d[ u ][ v ] \gets d'[ u ][ a ] + w + d'[ b ][ v ];\ p[ u ][ v
///     ] \gets a \text{ if } v = b \text{, else } p'[ b ][ v ]
/// \end{array}}
/// \f]
/// \pre \f$ a \f$ and \f$ b \f$ are distinct places of \f$ R \f$ that
///      are nodes of its graph (\f$ R \f$ does not know which places are
///      deleted names, and takes an edge on them as on any other), and
///      \f$ w + d[ b ][ a ] \ge 0 \f$
/// \post \f$ d[ a ][ b ] \le w \f$, and the distances are closed under the
///       triangle inequality (audit)
template< class D >
ADS_LEVEL_TAG void addEdge( AllPairs< D > & R , int a , int b , const D & w );

/*--------------------------------------------------------------------------*/

}  // end( namespace ADS )

/*--------------------------------------------------------------------------*/
/*-------------------------- IMPLEMENTATION --------------------------------*/
/*--------------------------------------------------------------------------*/

#include "ADS/graph/impl/AllPairsShortestPaths.tpp"

/*--------------------------------------------------------------------------*/

#endif /* AllPairsShortestPaths.h included */

/*--------------------------------------------------------------------------*/
/*-------------------- End File AllPairsShortestPaths.h --------------------*/
/*--------------------------------------------------------------------------*/
