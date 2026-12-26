/*--------------------------------------------------------------------------*/
/*---------------------------- File ListGraph.h ----------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * The GRAPH with lists of adjacency of section 9.4 [see `Graph.h`]: for each
 * node the LIST of its adjacent nodes and of the weights of the edges,
 * \f$ \Theta( n + m ) \f$ space, adj( u ) in
 * \f$ \Theta( |\mathrm{adj}( u )| ) \f$, hasEdge( u , v ) in
 * \f$ O( |\mathrm{adj}( u )| ) \f$, all the edges in \f$ \Theta( n + m ) \f$,
 * `deleteNode()` in \f$ O( \mathit{bound} + m ) \f$. `insertNode()` may move
 * the lists, so that the iterators and the references of `neighbors()`
 * and those that `forEachAdj()` passes are no longer valid after it.
 *
 * The contracts [see `Contract.h`]: `insertEdge()` and `deleteEdge()` need two
 * distinct nodes, `deleteNode()`, `adj()`, `forEachAdj()` and `forEachEdge()`
 * a node; the invariant is that the lists hold only nodes of the graph,
 * without loops nor repetitions, `m()` edges in all, and that an unoriented
 * edge is in the lists of both its ends with the same weight. The insertions
 * and the deletions of edges check it on the lists of the two ends, in
 * \f$ O( d \log d ) \f$ for d adjacent nodes, `deleteNode()` on the whole
 * graph. The operations are defined in `ListGraph.tpp`.
 *
 * Beyond the book, the graph tells its changes through the subject policy
 * `Policy` of `Modification.h` (`NoObservers` by default, with which every
 * change compiles to the code of the book), with the events of
 * `Observable.h`, `RebuildableGraphModifications< W >`: `NodeInserted` and
 * `NodeDeleted`, `EdgeInserted` and `EdgeDeleted`, `WeightChanged` when
 * `insertEdge()` finds the edge, each told after its change, the
 * deletions of the edges of a node before the deletion of the node, and
 * `Rebuilt` after an assignment.
 *
 * \see A. Montresor, Algoritmi e Strutture Dati, 2025, section 9.4,
 *      https://algoritmicamente.it/materiali/libro/capitoli/cap09.pdf
 * \see P. Morin, Open Data Structures (in C++), Edition 0.1G, 2013,
 *      https://opendatastructures.org/ods-cpp.pdf, section 12.2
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

#ifndef __ADS_ListGraph
 #define __ADS_ListGraph
/* self-identification: #endif constant */

/*--------------------------------------------------------------------------*/
/*------------------------------ INCLUDES ----------------------------------*/
/*--------------------------------------------------------------------------*/

#include "ADS/Contract.h"
#include "ADS/Iterators.h"
#include "ADS/Modification.h"
#include "ADS/Portable.h"
#include "ADS/graph/Graph.h"
#include "ADS/graph/Observable.h"
#include "ADS/sequence/List.h"

#include <algorithm>
#include <concepts>
#include <optional>
#include <ranges>
#include <utility>
#include <variant>
#include <vector>

/*--------------------------------------------------------------------------*/
/*--------------------------- NAMESPACE ------------------------------------*/
/*--------------------------------------------------------------------------*/

namespace ADS
{

namespace detail
{
struct ListGraphReverse;  // [see transpose() in Visit.h]
}

/*--------------------------------------------------------------------------*/
/*---------------------------- CLASS ListGraph -----------------------------*/
/*--------------------------------------------------------------------------*/

/// a graph with lists of adjacency, whose changes are told through the
/// subject policy `Policy` [see Modification.h]
template< class W = std::monostate , class T = std::monostate ,
	  class Policy = NoObservers >
class ListGraph : public GraphNodes< T > ,
		  public mod::Observed< ListGraph< W , T , Policy > >
{

 using B = GraphNodes< T >;

/*--------------------------------------------------------------------------*/
 public:
 using Weight = W;  ///< the type of the weights
 using Label = T;   ///< the type of the labels
 /// the events [see Observable.h]
 using modifications = RebuildableGraphModifications< W >;
 /// the subject
 using Subject = typename Policy::template bind< modifications >;

 /// the graph of the nodes \f$ 0 , \ldots , n - 1 \f$, with no edge
 /// \pre \f$ n \ge 0 \f$
 ADS_LEVEL_TAG explicit ListGraph( int n = 0 , bool directed = true );

 /// the graph of the nodes \f$ 0 , \ldots , n - 1 \f$, with no edge, and
 /// the static observers `o...` of `Policy`, which must outlive it
 /// \pre \f$ n \ge 0 \f$
 template< class... O >
  requires( sizeof...( O ) > 0 )
 ADS_LEVEL_TAG ListGraph( int n , bool directed , O &... o );

 /// a new node, with no edge, and its name
 ADS_LEVEL_TAG int insertNode( const T & t = T() );

 /// the edge \f$ ( u , v ) \f$, or \f$ [ u , v ] \f$, of weight \f$ w \f$;
 /// only the weight changes if it is there, \f$ O( \deg( u ) ) \f$ time
 /// (\f$ O( \deg( u ) + \deg( v ) ) \f$ if unoriented) for the search of
 /// the edge
 ///
 /// In pseudocode (section 9.4), \f$ L_u \f$ the list of \f$ u \f$:
 /// \f[
 /// \class{pseudocode}{\begin{array}{r@{\quad}l}
 /// 1 & \textbf{procedure}\ \mathrm{insertEdge}( u , v , w ) \cr
 /// 2 & \quad c \gets \text{the cell of } v \text{ in } L_u
 ///     \text{, by a scan} \cr
 /// 3 & \quad \textbf{if}\ c \ne \textbf{nil}\ \textbf{then}\ \text{give } c
 ///     \text{ the weight } w\quad \triangleright\ \text{and the cell of } u
 ///     \text{ in } L_v \text{ if unoriented} \cr
 /// 4 & \quad \textbf{else}\ \text{append } ( v , w ) \text{ to } L_u
 ///     \text{, and } ( u , w ) \text{ to } L_v \text{ if unoriented};\ m
 ///     \gets m + 1
 /// \end{array}}
 /// \f]
 /// \pre \f$ u \f$ and \f$ v \f$ are distinct nodes
 /// \post `hasEdge( u , v )`
 void insertEdge( int u , int v , const W & w = W() ) {
  if constexpr( Subject::template listened< EdgeInserted< W > > ||
		Subject::template listened< WeightChanged< W > > )
   if( f_sub.template wants< EdgeInserted< W > >() ||
       f_sub.template wants< WeightChanged< W > >() ) [[unlikely]] {
    insertEdgeCold( u , v , w );
    return;
    }
  put( u , v , w );
  }

 /// removes the edge \f$ ( u , v ) \f$, or \f$ [ u , v ] \f$, if it is there
 /// \pre \f$ u \f$ and \f$ v \f$ are distinct nodes
 /// \post not `hasEdge( u , v )`
 void deleteEdge( int u , int v ) {
  if constexpr( Subject::template listened< EdgeDeleted< W > > )
   if( f_sub.template wants< EdgeDeleted< W > >() ) [[unlikely]] {
    deleteEdgeCold( u , v );
    return;
    }
  cut( u , v );
  }

 /// removes the node \f$ u \f$ and its edges, \f$ O( \mathit{bound} + m )
 /// \f$ time
 ///
 /// In pseudocode:
 /// \f[
 /// \class{pseudocode}{\begin{array}{r@{\quad}l}
 /// 1 & \textbf{procedure}\ \mathrm{deleteNode}( u ) \cr
 /// 2 & \quad \textbf{foreach}\ x \in V\ \textbf{do}\  \text{remove } u
 ///     \text{ from the list of } x \cr
 /// 3 & \quad \text{empty the list of } u;\  \text{mark the name } u \text{ }
 ///     \text{unused}
 /// \end{array}}
 /// \f]
 /// \pre \f$ u \f$ is a node
 /// \post not `hasNode( u )`
 void deleteNode( int u );

 /// attaches the observer \f$ o \f$, of either form [see `Observable.h`],
 /// and gives its number (`subject()` and `detach()` are those of
 /// `mod::Observed`)
 /// \pre no batch is open
 template< class D >
 int attach( D & o )
  requires( Subject::dynamic )
 {
  return( detail::attachGraph< W , modifications >( f_sub , o ) );
  }

 /// whether \f$ ( u , v ) \f$ is an edge
 [[nodiscard]] bool hasEdge( int u , int v ) const;

 /// the weight of \f$ ( u , v ) \f$, nothing if there is no such edge
 [[nodiscard]] std::optional< W > weight( int u , int v ) const;

 /// the set of the nodes adjacent to \f$ u \f$, in the order of insertion
 /// \pre \f$ u \f$ is a node
 [[nodiscard]] std::vector< int > adj( int u ) const;

 /// the nodes with an edge to \f$ u \f$, in increasing order, by a scan of
 /// all the lists, \f$ O( n + m ) \f$ time (the `inEdges( i )` of the
 /// `AdjacencyLists` of section 12.2 of Morin's book); the lists of an
 /// unoriented graph give them in \f$ O( \deg( u ) ) \f$
 ///
 /// In pseudocode (section 12.2 of Morin's book), for an oriented graph:
 /// \f[
 /// \class{pseudocode}{\begin{array}{r@{\quad}l}
 /// 1 & \textbf{function}\ \mathrm{inAdj}( u ) \cr
 /// 2 & \quad I \gets () \cr
 /// 3 & \quad \textbf{foreach}\ v \in V\ \textbf{do} \cr
 /// 4 & \qquad \textbf{foreach}\ x \in G.\mathrm{adj}( v )\ \textbf{with}
 ///     \ x = u\ \textbf{do}\ I \gets I \cdot ( v ) \cr
 /// 5 & \quad \textbf{return}\ I
 /// \end{array}}
 /// \f]
 /// \pre \f$ u \f$ is a node
 [[nodiscard]] std::vector< int > inAdj( int u ) const;

 /// \f$ f( v ) \f$ on the nodes adjacent to \f$ u \f$
 /// \pre \f$ u \f$ is a node
 template< class F >
 void forEachAdj( int u , F && f ) const;

 /// \f$ f( v , w ) \f$ on the nodes adjacent to \f$ u \f$ and the weights of
 /// the edges
 /// \pre \f$ u \f$ is a node
 template< class F >
 void forEachEdge( int u , F && f ) const;

/*------------------------- THE STANDARD INTERFACE -------------------------*/

 /// the nodes adjacent to \f$ u \f$, in the order of its list, bidirectional
 /// \pre \f$ u \f$ is a node
 [[nodiscard]] auto neighbors( int u ) const {
  using It =
    KeyIterator< typename List< std::pair< int , W > >::const_iterator >;
  const auto & L = f_adj[ this->check( u ) ];
  return( std::ranges::subrange( It( L.begin() ) , It( L.end() ) ) );
  }

/*--------------------------------------------------------------------------*/
 private:
 bool find( int u , int v ) const;

 bool set( int u , int v , const W & w );

 bool erase( int u , int v );

 /// the lists hold `m()` edges between distinct nodes, once each, and both
 /// ends of an unoriented one, \f$ O( n + m ) \f$ for an oriented graph
 [[nodiscard]] bool consistent( void ) const;

 /// the list of \f$ u \f$ holds distinct nodes other than \f$ u \f$, and, if
 /// unoriented, the edge \f$ [ u , v ] \f$ is in both lists with the same
 /// weight or in none, \f$ O( d \log d ) \f$
 [[nodiscard]] bool consistentAt( int u , int v ) const;

 /// the edge \f$ ( u , v ) \f$ of weight \f$ w \f$ inserted, or its
 /// weight changed, as in the book
 ADS_LEVEL_TAG void put( int u , int v , const W & w );

 /// the edge \f$ ( u , v ) \f$ removed, as in the book
 ADS_LEVEL_TAG void cut( int u , int v );

 /// insertEdge() when someone listens, out of the hot code
 ADS_COLD_PATH void insertEdgeCold( int u , int v , const W & w );

 /// deleteEdge() when someone listens, out of the hot code
 ADS_COLD_PATH void deleteEdgeCold( int u , int v );

 /// the node \f$ u \f$ and its edges removed, as in the book
 ADS_LEVEL_TAG void drop( int u );

 /// deleteNode() when someone listens, out of the hot code
 ADS_COLD_PATH void deleteNodeCold( int u );

 /// this graph, with no edge, the nodes and the edges of \f$ g \f$ with
 /// the arcs reversed, of weight `W()`, in \f$ O( \mathit{bound} + m ) \f$
 /// time: the names that are not nodes of \f$ g \f$ dropped at once, and
 /// each arc \f$ ( u , v ) \f$, taken by increasing \f$ u \f$, appended to the
 /// list of \f$ v \f$ unless its tail already holds \f$ u \f$ (a parallel
 /// arc), so that no list is scanned
 template< Graph G >
 ADS_LEVEL_TAG void reverseOf( const G & g );

 /// the access of transpose() to reverseOf(), a class since the module
 /// declares transpose() again by a using declaration, which a friend
 /// cannot name
 friend struct detail::ListGraphReverse;

 std::vector< List< std::pair< int , W > > > f_adj;  ///< the lists

 friend class mod::Observed< ListGraph< W , T , Policy > >;
 ADS_NO_UNIQUE_ADDRESS mod::SubjectMember< Policy , modifications >
   f_sub;  ///< the observers

 };  // end( class ListGraph )

/*--------------------------------------------------------------------------*/

}  // end( namespace ADS )

/*--------------------------------------------------------------------------*/
/*-------------------------- IMPLEMENTATION --------------------------------*/
/*--------------------------------------------------------------------------*/

#include "ADS/graph/impl/ListGraph.tpp"

/*--------------------------------------------------------------------------*/

#endif /* ListGraph.h included */

/*--------------------------------------------------------------------------*/
/*-------------------------- End File ListGraph.h --------------------------*/
/*--------------------------------------------------------------------------*/
