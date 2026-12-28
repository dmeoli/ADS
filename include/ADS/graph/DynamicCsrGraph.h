/*--------------------------------------------------------------------------*/
/*------------------------- File DynamicCsrGraph.h -------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * An oriented GRAPH in compressed sparse rows that takes new nodes and new
 * arcs, beyond the book [see `Graph.h`]: the rows of `StaticGraph` [see
 * `StaticGraph.h`], the arcs out of each node sorted by head, with the rows
 * of the arcs into each node beside them, and an overflow for the arcs added
 * since the last build, merged into the rows by `rebuild()`.
 *
 * The arcs have names, the places \f$ 0 , \ldots , a - 1 \f$: the
 * \f$ a_0 \f$ arcs of the rows are the places of their heads in the rows out,
 * and the \f$ k \f$-th arc added since is \f$ a_0 + k \f$, so that the name
 * of an arc indexes its weight and holds until `rebuild()`, which renames
 * the arcs as the places of the new rows, tells it by the event
 * `mod::Rebuilt` and gives, on request, the new name of each old one. The
 * rows into a node hold the name and the tail of each arc into it, by tail;
 * an arc added goes at the front of two lists of the overflow, that of the
 * arcs out of its tail and that of the arcs into its head, so that it costs
 * \f$ O( 1 ) \f$ time and the arcs out of a node are those of its row, by
 * head, and then those of its list, the last added first. With \f$ a_0 \f$
 * arcs in the rows and \f$ k \f$ in the overflow, the graph takes
 * \f$ 2 o ( n + 1 ) + ( 8 + o + s ) a_0 \f$ bytes for the rows, \f$ o \f$
 * the size of an offset and \f$ s \f$ that of a weight, i.e., 16 bytes for
 * an arc of an `int` weight against the 40 or more of a list of adjacency
 * per node each way, and \f$ 2 o n + ( 8 + 2 o + s ) k \f$ for the
 * overflow once it is made. There may be parallel arcs, whose order is
 * that of their insertion.
 *
 * The scan of the arcs out of a node reads its row and then its list,
 * which is empty for every node right after `rebuild()`; the overflow is
 * therefore meant to stay short against the rows, and `rebuild()`, in the
 * time of the build of `CsrRows.h` (\f$ \Theta( n + a ) \f$ on the graphs
 * of bounded degree), is the step that a program takes when it is long
 * (for instance, when it has as many arcs as a fraction of the rows).
 *
 * The changes are told through the subject policy `Policy` of
 * `Modification.h` (`NoObservers` by default, with which the operations
 * compile to the code with no observer) as the events of `Observable.h`:
 * `NodeInserted` for a node added, `EdgeInserted` for an arc added,
 * `WeightChanged` for a weight set, and `mod::Rebuilt` after `rebuild()`
 * and after an assignment; the arc of an event is its pair of ends, which a
 * parallel arc shares.
 *
 * The contracts [see `Contract.h`]: the graph has n >= 0 nodes and fewer
 * arcs than the largest `Offset`, a limit checked at every level
 * (`std::length_error`), its arcs join two distinct nodes, and the
 * operations on a node or an arc need one. The operations are defined in
 * `DynamicCsrGraph.tpp`.
 *
 * \see A. Montresor, Algoritmi e Strutture Dati, 2025, section 9.4,
 *      https://algoritmicamente.it/materiali/libro/capitoli/cap09.pdf
 * \see Y. Saad, Iterative Methods for Sparse Linear Systems, 2nd ed.,
 *      SIAM, 2003, section 3.4, doi:10.1137/1.9780898718003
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

#ifndef __ADS_DynamicCsrGraph
 #define __ADS_DynamicCsrGraph
/* self-identification: #endif constant */

/*--------------------------------------------------------------------------*/
/*------------------------------ INCLUDES ----------------------------------*/
/*--------------------------------------------------------------------------*/

#include "ADS/Contract.h"
#include "ADS/Modification.h"
#include "ADS/Portable.h"
#include "ADS/external/MappedFile.h"
#include "ADS/graph/CsrRows.h"
#include "ADS/graph/Graph.h"
#include "ADS/graph/Observable.h"

#include <algorithm>
#include <climits>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <optional>
#include <ranges>
#include <tuple>
#include <type_traits>
#include <variant>
#include <vector>

/*--------------------------------------------------------------------------*/
/*--------------------------- NAMESPACE ------------------------------------*/
/*--------------------------------------------------------------------------*/

namespace ADS
{

/*--------------------------------------------------------------------------*/
/*------------------------- CLASS DynamicCsrGraph --------------------------*/
/*--------------------------------------------------------------------------*/

/// an oriented graph in compressed sparse rows, out of and into each node,
/// with an overflow for the arcs added since the last build, whose changes
/// are told through the subject policy `Policy` [see Modification.h], the
/// offsets and the names of the arcs of the type `Offset`
template< class W = std::monostate , class Policy = NoObservers ,
	  class Offset = int >
class DynamicCsrGraph
    : public mod::Observed< DynamicCsrGraph< W , Policy , Offset > >
{

 static_assert( std::is_integral_v< Offset > && std::is_signed_v< Offset > &&
		  ( sizeof( Offset ) >= sizeof( int ) ) ,
		"DynamicCsrGraph: the offsets are a signed integer" );

/*--------------------------------------------------------------------------*/
 public:
 using Weight = W;  ///< the type of the weights
 /// the type of the offsets and of the names of the arcs
 using offset_type = Offset;
 /// the events [see Observable.h]
 using modifications = RebuildableGraphModifications< W >;
 /// the subject
 using Subject = typename Policy::template bind< modifications >;

 /// whether the arcs have a weight
 static constexpr bool weighted = ! std::is_same_v< W , std::monostate >;
 /// whether two arcs may join the same nodes [see `Reoptimization.h`]
 static constexpr bool parallel_arcs = true;

 /// the graph with no node
 DynamicCsrGraph( void ) : f_off( 1 , 0 ) , f_ioff( 1 , 0 ) { }

 /// the graph of the nodes \f$ 0 , \ldots , n - 1 \f$ and of the arcs
 /// \f$ E \f$, in the rows, the arc \f$ k \f$ of \f$ E \f$ named by its place
 /// in them
 /// \pre \f$ n \ge 0 \f$, each arc joins two distinct nodes
 /// \throw std::length_error if the arcs are the largest `Offset` or more
 DynamicCsrGraph( int n ,
		  const std::vector< std::tuple< int , int , W > > & E );

 /// the unweighted graph of the nodes \f$ 0 , \ldots , n - 1 \f$ and of the
 /// arcs \f$ E \f$
 /// \pre \f$ n \ge 0 \f$, each arc joins two distinct nodes
 /// \throw std::length_error as the constructor above
 DynamicCsrGraph( int n , const std::vector< std::pair< int , int > > & E )
  requires( ! weighted );

 /// the graph of the nodes and of the arcs of \f$ E \f$, with the static
 /// observers `o...` of `Policy`, which must outlive it
 /// \pre as the constructor above
 template< class... O >
  requires( sizeof...( O ) > 0 )
 DynamicCsrGraph( int n ,
		  const std::vector< std::tuple< int , int , W > > & E ,
		  O &... o );

 /// oriented, always
 [[nodiscard]] bool directed( void ) const { return( true ); }

 /// the number of nodes
 [[nodiscard]] int n( void ) const { return( int( f_off.size() ) - 1 ); }

 /// the number of arcs, those of the rows and those of the overflow
 [[nodiscard]] Offset m( void ) const { return( arcs() ); }

 /// the number of arcs, as `m()`
 [[nodiscard]] Offset arcs( void ) const {
  return( Offset( f_head.size() + f_xhead.size() ) );
  }

 /// the number of arcs of the rows, \f$ a_0 \f$
 [[nodiscard]] Offset rowArcs( void ) const {
  return( Offset( f_head.size() ) );
  }

 /// the number of arcs added since the last build
 [[nodiscard]] Offset overflow( void ) const {
  return( Offset( f_xhead.size() ) );
  }

 [[nodiscard]] int bound( void ) const { return( n() ); }

 [[nodiscard]] bool hasNode( int u ) const {
  return( ( u >= 0 ) && ( u < n() ) );
  }

 /// whether \f$ a \f$ names an arc
 [[nodiscard]] bool hasArc( Offset a ) const {
  return( ( a >= 0 ) && ( a < arcs() ) );
  }

 /// the number of arcs out of \f$ u \f$
 /// \pre \f$ u \f$ is a node
 ADS_LEVEL_TAG [[nodiscard]] Offset degree( int u ) const;

 /// the number of arcs into \f$ v \f$
 /// \pre \f$ v \f$ is a node
 ADS_LEVEL_TAG [[nodiscard]] Offset inDegree( int v ) const;

 [[nodiscard]] std::vector< int > V( void ) const;

 /// the heads of the arcs out of \f$ u \f$, those of its row and then those
 /// of the overflow
 /// \pre \f$ u \f$ is a node
 ADS_LEVEL_TAG [[nodiscard]] std::vector< int > adj( int u ) const;

 /// \f$ f( v ) \f$ on each arc \f$ ( u , v ) \f$
 /// \pre \f$ u \f$ is a node
 template< class F >
 void forEachAdj( int u , F && f ) const;

 /// \f$ f( v , w ) \f$ on each arc \f$ ( u , v ) \f$ of weight \f$ w \f$
 /// \pre \f$ u \f$ is a node
 template< class F >
 void forEachEdge( int u , F && f ) const
  requires( weighted );

 /// \f$ f( a , v ) \f$ on each arc \f$ a = ( u , v ) \f$, its name and its
 /// head
 /// \pre \f$ u \f$ is a node
 template< class F >
 ADS_LEVEL_TAG void forEachOut( int u , F && f ) const;

 /// \f$ f( a , u ) \f$ on each arc \f$ a = ( u , v ) \f$, its name and its
 /// tail: those of the row into \f$ v \f$, by tail, and then those of the
 /// overflow, the last added first
 /// \pre \f$ v \f$ is a node
 template< class F >
 ADS_LEVEL_TAG void forEachIn( int v , F && f ) const;

 /// the head of the arc \f$ a \f$, in \f$ O( 1 ) \f$
 /// \pre \f$ a \f$ is an arc
 ADS_LEVEL_TAG [[nodiscard]] int head( Offset a ) const;

 /// the tail of the arc \f$ a \f$, in \f$ O( \log n ) \f$ for an arc of the
 /// rows (a binary search of the offsets) and \f$ O( 1 ) \f$ for one of the
 /// overflow
 /// \pre \f$ a \f$ is an arc
 ADS_LEVEL_TAG [[nodiscard]] int tail( Offset a ) const;

 /// the weight of the arc \f$ a \f$
 /// \pre \f$ a \f$ is an arc
 ADS_LEVEL_TAG [[nodiscard]] const W & weightOf( Offset a ) const
  requires( weighted )
 {
  ADS_PRE( hasArc( a ) );
  return( a < rowArcs() ? f_w[ std::size_t( a ) ]
			 : f_xw[ std::size_t( a - rowArcs() ) ] );
  }

 /// the name of the first arc \f$ ( u , v ) \f$, by a binary search of the
 /// row of \f$ u \f$ and then by its list, \f$ -1 \f$ if there is none
 [[nodiscard]] Offset find( int u , int v ) const;

 /// the weight of the first arc \f$ ( u , v ) \f$, nothing if there is
 /// none [see `find()`]
 [[nodiscard]] std::optional< W > weight( int u , int v ) const
  requires( weighted );

 /// a new node, the next name, with no arc
 ///
 /// \f$ O( 1 ) \f$ amortized time
 int addNode( void );

 /// a new arc \f$ ( u , v ) \f$ of weight \f$ w \f$ in the overflow, and its
 /// name, \f$ a \f$ before the call, in \f$ O( 1 ) \f$ amortized time
 ///
 /// In pseudocode (beyond the book), \f$ X \f$ the overflow and
 /// \f$ \mathit{first} \f$, \f$ \mathit{ifirst} \f$ the fronts of the lists
 /// of each node, out and in:
 /// \f[
 /// \class{pseudocode}{\begin{array}{r@{\quad}l}
 /// 1 & \textbf{function}\ \mathrm{addArc}( u , v , w ) \cr
 /// 2 & \quad k \gets | X |;\ \text{append } ( u , v , w ,
 ///     \mathit{first}[ u ] , \mathit{ifirst}[ v ] ) \text{ to } X \cr
 /// 3 & \quad \mathit{first}[ u ] \gets k;\ \mathit{ifirst}[ v ] \gets k \cr
 /// 4 & \quad \textbf{return}\ a_0 + k
 /// \end{array}}
 /// \f]
 /// \pre \f$ u \f$ and \f$ v \f$ are two distinct nodes
 /// \throw std::length_error if the arcs would be the largest `Offset`
 ADS_LEVEL_TAG Offset addArc( int u , int v , const W & w = W() );

 /// the weight of the arc \f$ a \f$ set to \f$ w \f$, in \f$ O( 1 ) \f$ time
 /// (and \f$ O( \log n ) \f$ more for the tail of its event, when someone
 /// listens)
 /// \pre \f$ a \f$ is an arc
 void setWeightOf( Offset a , const W & w )
  requires( weighted )
 {
  if constexpr( Subject::template listened< WeightChanged< W > > )
   if( f_sub.template wants< WeightChanged< W > >() ) [[unlikely]] {
    setWeightCold( a , w );
    return;
    }
  weightAt( a ) = w;
  }

 /// the weight of the first arc \f$ ( u , v ) \f$ set to \f$ w \f$ [see
 /// `find()`]; false if there is no such arc
 /// \pre \f$ u \f$ and \f$ v \f$ are nodes
 ADS_LEVEL_TAG bool setWeight( int u , int v , const W & w )
  requires( weighted );

 /// the arcs of the overflow merged into the rows, the arcs renamed as the
 /// places of the new rows and, if \f$ \mathit{names} \f$ is given, the new
 /// name of each old arc \f$ a \f$ in \f$ \mathit{names}[ a ] \f$; told by
 /// `mod::Rebuilt`
 ///
 /// In pseudocode (beyond the book) [see `CsrRows.h`]:
 /// \f[
 /// \class{pseudocode}{\begin{array}{r@{\quad}l}
 /// 1 & \textbf{procedure}\ \mathrm{rebuild}() \cr
 /// 2 & \quad A \gets \text{the arcs of the rows, row by row, then those of}
 ///     \text{ } X \text{, each with its old name} \cr
 /// 3 & \quad \mathrm{scatterRows}( n , \mathit{off} , A );
 ///     \ \mathrm{sortRows}( n , \mathit{off} , \mathit{head} ,
 ///     ( \mathit{weight} , \mathit{name} ) ) \cr
 /// 4 & \quad \mathrm{scatterRows}( n , \mathit{ioff} , \text{the arcs } ( v ,
 ///     ( k , u ) ) \text{ for each place } k \text{ of an arc } ( u , v ) )
 ///     \cr
 /// 5 & \quad X \gets \emptyset;\ \text{tell } \mathrm{Rebuilt}
 /// \end{array}}
 /// \f]
 /// in the time of the build [see `CsrRows.h`], \f$ \Theta( n + a ) \f$ on
 /// the graphs of bounded degree; in the rows an arc of the overflow comes
 /// after the arcs of the rows of the same ends
 ADS_LEVEL_TAG void rebuild( std::vector< Offset > * names = nullptr );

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

 /// the offsets of the rows out: the arcs of the row of \f$ u \f$ are the
 /// places [ `offsets()`[ u ] , `offsets()`[ u + 1 ] ) of `heads()`,
 /// \f$ n + 1 \f$ of them
 [[nodiscard]] const Offset * offsets( void ) const {
  return( f_off.data() );
  }

 /// the heads of the arcs of the rows, row by row, `rowArcs()` of them
 [[nodiscard]] const int * heads( void ) const { return( f_head.data() ); }

 /// the nodes, \f$ 0 , \ldots , n - 1 \f$, random access
 [[nodiscard]] auto nodes( void ) const {
  return( std::views::iota( 0 , n() ) );
  }

/*--------------------------------------------------------------------------*/
 private:
 /// the rows of the arcs \f$ E \f$
 ADS_LEVEL_TAG void
 build( int n , const std::vector< std::tuple< int , int , W > > & E );

 /// the rows into the nodes, from the rows out
 void buildIn( void );

 /// the weight of the arc \f$ a \f$, to be written
 ADS_LEVEL_TAG [[nodiscard]] W & weightAt( Offset a )
  requires( weighted )
 {
  ADS_PRE( hasArc( a ) );
  return( a < rowArcs() ? f_w[ std::size_t( a ) ]
			 : f_xw[ std::size_t( a - rowArcs() ) ] );
  }

 /// setWeightOf() when someone listens, out of the hot code
 ADS_TOLD_PATH void setWeightCold( Offset a , const W & w )
  requires( weighted );

 /// the offsets do not decrease and end at the arcs of the rows, whose
 /// heads are nodes, increasing in each row, and the rows into the nodes
 /// hold each arc once, by tail
 [[nodiscard]] bool consistent( void ) const;

 template< class T >
 using Raw = std::vector< T , MappableAllocator< T , false > >;

 Raw< Offset > f_off;   ///< the arcs out of u from f_off[ u ]
 Raw< int > f_head;     ///< the heads of the arcs of the rows
 Raw< W > f_w;          ///< their weights, empty if unweighted
 Raw< Offset > f_ioff;  ///< the arcs into v from f_ioff[ v ]
 Raw< Offset > f_iarc;  ///< the names of the arcs into each node
 Raw< int > f_itail;    ///< and their tails

 std::vector< int > f_xtail;       ///< the tails of the overflow
 std::vector< int > f_xhead;       ///< its heads
 std::vector< W > f_xw;            ///< its weights, empty if unweighted
 std::vector< Offset > f_xnext;    ///< the next of the same tail, or -1
 std::vector< Offset > f_xinext;   ///< the next of the same head, or -1
 std::vector< Offset > f_xfirst;   ///< the front of each tail, or -1
 std::vector< Offset > f_xifirst;  ///< the front of each head, or -1

 friend class mod::Observed< DynamicCsrGraph< W , Policy , Offset > >;
 ADS_NO_UNIQUE_ADDRESS mod::SubjectMember< Policy , modifications >
   f_sub;  ///< the observers

 };  // end( class DynamicCsrGraph )

/*--------------------------------------------------------------------------*/

}  // end( namespace ADS )

/*--------------------------------------------------------------------------*/
/*-------------------------- IMPLEMENTATION --------------------------------*/
/*--------------------------------------------------------------------------*/

#include "ADS/graph/impl/DynamicCsrGraph.tpp"

/*--------------------------------------------------------------------------*/

#endif /* DynamicCsrGraph.h included */

/*--------------------------------------------------------------------------*/
/*----------------------- End File DynamicCsrGraph.h -----------------------*/
/*--------------------------------------------------------------------------*/
