/*--------------------------------------------------------------------------*/
/*--------------------------- File Observable.h ----------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * A GRAPH that tells its changes, beyond the book: the wrapper
 * `Observable< G , O... >` routes the changes of a graph of any model
 * (`ListGraph` and `MatrixGraph`, and the weights of `ArrayGraph` and
 * `StaticGraph`) and turns each of them into an event, a value of the
 * `std::variant` `GraphEvent< W >`, which it sends to the observers that
 * want its kind (see \ref theory_graph_dynamic). The events are those of
 * every structure of `Modification.h`, with the node (an `int`) or the arc
 * (a `mod::Arc`, its ends) as the handle and the weight as the key of an arc:
 *
 * - `NodeInserted` and `NodeDeleted`, `mod::Inserted` and `mod::Erased` of
 *   the node, by `insertNode()` and `deleteNode()`;
 * - `EdgeInserted` and `EdgeDeleted`, `mod::Inserted` and `mod::Erased` of
 *   the arc, by `insertEdge()` of an edge that is not there and by
 *   `deleteEdge()`, with the weight that the edge gets or had;
 * - `WeightChanged`, `mod::Changed< mod::Cost , mod::Arc<> , W >`, by
 *   `setWeight()`, or by `insertEdge()` of an edge that is already there
 *   (which, in `ListGraph` and `MatrixGraph`, only replaces its weight),
 *   whose direction is that of the weights (`ArcRaised` and `ArcLowered`
 *   are the changes with one direction, for a list that tells them apart).
 *
 * `deleteNode( u )` sends the deletion of each edge of \f$ u \f$ before
 * that of \f$ u \f$, so that an observer is never told of an edge whose end
 * it was told gone; all of them go out after the node and its edges are
 * removed from the graph, so that a graph read in `on()` no longer has
 * them (the timing of the erasures of section 1.13), and in an
 * unoriented graph the ends of an edge in an event are in increasing order,
 * \f$ u < v \f$. The graph classes of ADS (`ArrayGraph`, `StaticGraph`,
 * `ListGraph`) tell the same events themselves, through a subject policy of
 * their own (`NoObservers` by default), with `Rebuilt` after an assignment
 * (`RebuildableGraphModifications< W >`); the wrapper stays for the graphs
 * of the other libraries and for the observers of the first form.
 *
 * The wrapper is `ObservedGraph< G , Policy >`, whose subject is a policy
 * of `Modification.h` (`NoObservers` by default, so that a change compiles
 * to the code of the graph), and whose events are the list
 * `GraphModifications< W >`, and which forwards the queries of
 * `Capabilities.h` to the graph; an observer of it is any object with an
 * `on( e )` for one of the five events (see `Modification.h` for the
 * optional parts). `Observable< G , O... >` is the wrapper of the
 * observers of the first form, which have `mask()`, the set of the kinds of
 * event that they want as a mask of bits (see `GraphEvents`), and
 * `notify( e )` for one event and `notify( s )` for a `std::span` of them
 * (the concept `GraphObserver`): it is `ObservedGraph` with the policy
 * `Both< Static< O... > , Dynamic<> >`, the observers of the first form
 * called through an adapter. Those given to the constructor are static,
 * kept in a `std::tuple` and called directly, with no indirection; those
 * attached later by `attach()` are dynamic, kept as a pointer and pointers
 * to functions that restore their type (the erasure of the type with no
 * allocation), and they can leave by `detach()`. The design follows four
 * rules: (i) no event is built when no one listens, since a change of kind
 * \f$ k \f$ tests whether someone wants \f$ k \f$ (at compile time, then in
 * the union \f$ M \f$ of the masks) before it reads anything that only the
 * event needs (the old weight of an edge, the edges of a node to delete);
 * (ii) each observer gets only the kinds in its mask, also within a batch;
 * (iii) `batch()` opens a channel of RAII, and the events of the channels,
 * which nest, are collected and sent as one span, coalesced by the rule of
 * the batches of every structure, keyed by the node or by the arc, into
 * their net effect per edge, (3) of \ref theory_graph_dynamic, when the
 * outermost one closes; (iv) an observer may defer its work to the next
 * query, as those of `Reoptimization.h` do, and an observer with a recompute
 * policy may get `Rebuilt` instead of a batch [see `mod::with_policy`]. The
 * changes of the edges have their inverses, so that `UndoLog` undoes them
 * through `apply()`, and the wrapper with observers is undoable within its
 * batches (`checkpoint()`, `rollback()`), by a trail of the changes that
 * it keeps while a batch is open, whatever the masks of the observers: a
 * batch that exits by an exception undoes its changes of the edges, and
 * the graph and the observers are as before it, whoever listens, when no
 * node was inserted or deleted (otherwise its events are sent, as on a
 * structure that cannot be undone). A change sent at once costs
 * \f$ O( 1 ) \f$ per observer that wants it, and a batch of \f$ k \f$
 * events costs \f$ O( k ) \f$ expected time to coalesce, plus
 * \f$ O( k ) \f$ for each observer that does not want all its kinds (a
 * filtered copy).
 *
 * The dynamic algorithms of the literature take a sequence of updates (see
 * the survey of Hanauer, Henzinger and Schulz), and a library that has them
 * (e.g., the dynamic algorithms of NetworKit, whose `update()` and
 * `updateBatch()` the caller feeds after changing the graph) leaves it to
 * the caller to tell each of them what changed; here the wrapper does it,
 * with the sets of interest of an event service and the coalescing of the
 * batches of Acar et al. and of Tseng, Dhulipala and Shun.
 *
 * The contracts [see `Contract.h`]: the changes of the graph go through the
 * wrapper (a change made on the graph directly is not seen); an observer is
 * neither attached nor detached while a channel is open, nor from within a
 * `notify()`; `close()` is idempotent. The operations are defined in
 * `Observable.tpp`.
 *
 * \see E. Gamma, R. Helm, R. Johnson, J. Vlissides, Design Patterns:
 *      Elements of Reusable Object-Oriented Software, Addison-Wesley,
 *      1994, ISBN 0-201-63361-2, the pattern Observer
 * \see G. Ramalingam, T. Reps, On the computational complexity of dynamic
 *      graph problems, Theoretical Computer Science 158(1-2), 233-277,
 *      1996, doi:10.1016/0304-3975(95)00079-8
 * \see U. A. Acar, D. Anderson, G. E. Blelloch, L. Dhulipala, Parallel
 *      batch-dynamic graph connectivity, Proceedings of SPAA, 381-392,
 *      2019, doi:10.1145/3323165.3323196
 * \see T. Tseng, L. Dhulipala, J. Shun, Parallel batch-dynamic minimum
 *      spanning forest and the efficiency of dynamic agglomerative graph
 *      clustering, Proceedings of SPAA, 233-245, 2022,
 *      doi:10.1145/3490148.3538584
 * \see K. Hanauer, M. Henzinger, C. Schulz, Recent advances in fully
 *      dynamic graph algorithms - a quick reference guide, ACM Journal of
 *      Experimental Algorithmics 27, 1-45, 2022, doi:10.1145/3555806
 * \see E. Angriman, A. van der Grinten, M. Hamann, H. Meyerhenke,
 *      M. Penschuck, Algorithms for large-scale network analysis and the
 *      NetworKit toolkit, Algorithms for Big Data, LNCS 13201, 3-20, 2022,
 *      doi:10.1007/978-3-031-21534-6_1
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

#ifndef __ADS_Observable
 #define __ADS_Observable
/* self-identification: #endif constant */

/*--------------------------------------------------------------------------*/
/*------------------------------ INCLUDES ----------------------------------*/
/*--------------------------------------------------------------------------*/

#include "ADS/Capabilities.h"
#include "ADS/Contract.h"
#include "ADS/Modification.h"
#include "ADS/Portable.h"
#include "ADS/dictionary/FlatHashTable.h"
#include "ADS/graph/Graph.h"

#include <concepts>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <optional>
#include <span>
#include <tuple>
#include <type_traits>
#include <utility>
#include <variant>
#include <vector>

/*--------------------------------------------------------------------------*/
/*--------------------------- NAMESPACE ------------------------------------*/
/*--------------------------------------------------------------------------*/

namespace ADS
{

/*--------------------------------------------------------------------------*/
/*-------------------------------- EVENTS ----------------------------------*/
/*--------------------------------------------------------------------------*/

/// the key of a node in its events, empty: a node carries only its name
struct NodeKey
{
 /// whether the two keys are the same, always
 bool operator==( const NodeKey & ) const = default;
 };

/// a node \f$ h \f$ inserted, the event `mod::Inserted` of the node
using NodeInserted = mod::Inserted< int , NodeKey >;

/// a node \f$ h \f$ deleted, after the deletion of its edges, the event
/// `mod::Erased` of the node
using NodeDeleted = mod::Erased< int , NodeKey >;

/// no inverse of an insertion of a node, since the names of the nodes are
/// not reused: `mod::invertible` is false, and `UndoLog` forgets its
/// records there
void inverse( const NodeInserted & ) = delete;

/// no inverse of a deletion of a node [see `inverse( const NodeInserted & )`]
void inverse( const NodeDeleted & ) = delete;

/// an arc \f$ h \f$ inserted with the weight `key`, the event
/// `mod::Inserted` of the arc, whose key is its cost
template< class W >
using EdgeInserted = mod::Inserted< mod::Arc<> , W >;

/// an arc \f$ h \f$ deleted, `key` the weight that it had, the event
/// `mod::Erased` of the arc
template< class W >
using EdgeDeleted = mod::Erased< mod::Arc<> , W >;

/// the weight of an arc \f$ h \f$ changed from `from` to `to`, the change
/// of the attribute `mod::Cost` of the arc, with both directions
template< class W >
using WeightChanged = mod::Changed< mod::Cost , mod::Arc<> , W >;

/// the weight of an arc raised, the change of `mod::Cost` with the
/// direction up [see `mod::Raised`], which a list that has it and
/// `ArcLowered` tells apart at compile time
template< class W >
using ArcRaised = mod::Raised< mod::Cost , mod::Arc<> , W >;

/// the weight of an arc lowered [see `ArcRaised`]
template< class W >
using ArcLowered = mod::Lowered< mod::Cost , mod::Arc<> , W >;

/// the inverse of an insertion of an edge, its deletion [see
/// `mod::inverse`]
template< class W >
[[nodiscard]] constexpr EdgeDeleted< W >
inverse( const EdgeInserted< W > & e )
{
 return( EdgeDeleted< W >{ e.h , e.key } );
 }

/// the inverse of a deletion of an edge, its insertion with the weight it
/// had [see `mod::inverse`]
template< class W >
[[nodiscard]] constexpr EdgeInserted< W >
inverse( const EdgeDeleted< W > & e )
{
 return( EdgeInserted< W >{ e.h , e.key } );
 }

/// the inverse of a change of a weight, the change back [see
/// `mod::inverse`]
template< class W >
[[nodiscard]] constexpr WeightChanged< W >
inverse( const WeightChanged< W > & e )
{
 return( WeightChanged< W >{ e.h , e.to , e.from } );
 }

/// the events of a graph of weights `W`, in the order of their kinds
template< class W >
using GraphModifications =
  mod::list< NodeInserted , NodeDeleted , EdgeInserted< W > ,
	     EdgeDeleted< W > ,
	     WeightChanged< W > >;

/// the events of a graph of weights `W` that can be rebuilt (an assignment,
/// a reload), those of `GraphModifications< W >` and `mod::Rebuilt`, the
/// events of the graph classes of ADS
template< class W >
using RebuildableGraphModifications =
  mod::concat_t< GraphModifications< W > , mod::list< mod::Rebuilt > >;

/// an event, whose kind is its index in the variant, the variant of
/// `GraphModifications< W >`
template< class W >
using GraphEvent = std::variant< NodeInserted , NodeDeleted ,
				 EdgeInserted< W > ,
				 EdgeDeleted< W > , WeightChanged< W > >;

/// the kinds of event as bits of a mask
struct GraphEvents
{
 static constexpr unsigned NODE_INSERT = 1u;  ///< `NodeInserted`
 static constexpr unsigned NODE_DELETE = 2u;  ///< `NodeDeleted`
 static constexpr unsigned EDGE_INSERT = 4u;  ///< `EdgeInserted`
 static constexpr unsigned EDGE_DELETE = 8u;  ///< `EdgeDeleted`
 static constexpr unsigned WEIGHT = 16u;      ///< `WeightChanged`
 static constexpr unsigned EDGES = 28u;       ///< the three on edges
 static constexpr unsigned ALL = 31u;         ///< the five of `GraphEvent`
 /// `mod::Rebuilt`, the sixth kind of `RebuildableGraphModifications`
 static constexpr unsigned REBUILT = 32u;
 };

/// the bit of the kind of \f$ e \f$
template< class W >
[[nodiscard]] constexpr unsigned kindOf( const GraphEvent< W > & e )
{
 return( 1u << e.index() );
 }

/// the ends of the edge of \f$ e \f$, \f$ ( -1 , -1 ) \f$ for an event
/// on a node
template< class W >
[[nodiscard]] std::pair< int , int > endsOf( const GraphEvent< W > & e );

/// the net effect of the events \f$ E \f$ by the rule of the batches of
/// every structure [see `mod::coalesce_traits`], keyed by the node or by
/// the arc of each event: the events of an arc compose into the event (3)
/// of \ref theory_graph_dynamic, from its state before the first to its
/// state after the last, the insertion and the deletion of a node cancel,
/// and the net events follow the order of their first events, in
/// \f$ O( |E| ) \f$ expected time
///
/// In pseudocode (beyond the book; it is correct by
/// \manual{14-graph,lem-14-60,Lemma 14.60} of the manual), \f$ N \f$ the
/// chains of the net events of the handles in the order of their first
/// events and \f$ P \f$ a hash table from a handle to its chain:
/// \f[
/// \class{pseudocode}{\begin{array}{r@{\quad}l}
/// 1 & \textbf{function}\ \mathrm{coalesce}( E ) \cr
/// 2 & \quad N \gets ();\ P \gets \text{an empty hash table on the}
///     \text{ nodes and the arcs} \cr
/// 3 & \quad \textbf{foreach}\ e \in E\ \textbf{do} \cr
/// 4 & \qquad h \gets \text{the node or the arc of } e \cr
/// 5 & \qquad \textbf{if}\ h \notin P\ \textbf{then}\ P[ h ] \gets
///     | N |;\ \text{append the chain } ( e ) \text{ to } N \cr
/// 6 & \qquad \textbf{else}\ \text{push } e \text{ on the chain }
///     N[ P[ h ] ] \text{ by the rule of the batches} \cr
/// 7 & \quad \textbf{return}\ \text{the events of the chains of } N
///     \text{, in order}
/// \end{array}}
/// \f]
template< class W >
[[nodiscard]] std::vector< GraphEvent< W > >
coalesce( std::span< const GraphEvent< W > > E );

/// an observer of the events of weights `W`: the kinds that it wants, and
/// the two ways of getting them
template< class O , class W >
concept GraphObserver = requires( O & o , const GraphEvent< W > & e ,
				  std::span< const GraphEvent< W > > s )
{
 { o.mask() } -> std::convertible_to< unsigned >;
 o.notify( e );
 o.notify( s );
 };

/// \cond
namespace detail
{

/// the adapter of an observer of the first form, with `mask()` and
/// `notify()` [see GraphObserver]; `Rebuilt`, the kind `GraphEvents::REBUILT`
/// of a graph that can rebuild, goes to its `on()` if it has one
template< class W >
struct GraphNotify
{
 /// `o.notify( e )`, which must not throw on a deletion, as the `on()` of
 /// an erasure of every observer [see `mod::must_not_throw`]
 template< class O , class E >
  requires( mod::contains_v< E , GraphModifications< W > > &&
	    requires( O & o , const GraphEvent< W > & e ) { o.notify( e ); } )
 static void one( O & o , const E & e ) noexcept( mod::must_not_throw< E > ) {
  const GraphEvent< W > x( e );
  o.notify( x );
  }
 /// `o.on( Rebuilt{} )`
 template< class O >
  requires mod::observes< O , mod::Rebuilt >
 static void one( O & o , const mod::Rebuilt & e ) noexcept {
  o.on( e );
  }
 /// `o.notify( s )`; on a graph that can rebuild, the events of \f$ s \f$
 /// copied into the variant of the five events, and `Rebuilt` (the first
 /// event of the batch when there is one) given to `o.on()` if it has one
 template< class O , class V >
  requires( ( std::same_as< V , GraphEvent< W > > ||
	      std::same_as<
		V , mod::variant_t< RebuildableGraphModifications< W > > > ) &&
	    requires( O & o , std::span< const GraphEvent< W > > s ) {
	     o.notify( s );
	     } )
 static void many( O & o , std::span< const V > s ) {
  if constexpr( std::same_as< V , GraphEvent< W > > )
   o.notify( s );
  else {
   std::vector< GraphEvent< W > > E;
   E.reserve( s.size() );
   for( const auto & x : s )
    std::visit(
      [ & ]( const auto & e ) {
       using X = std::decay_t< decltype( e ) >;
       if constexpr( ! std::is_same_v< X , mod::Rebuilt > )
	E.emplace_back( e );
       else if constexpr( mod::observes< O , mod::Rebuilt > )
	o.on( e );
       } ,
      x );
   if( ! E.empty() )
    o.notify( std::span< const GraphEvent< W > >( E ) );
   }
  }
 /// `o.mask()`, with `GraphEvents::REBUILT` if \f$ o \f$ observes
 /// `Rebuilt`
 template< class O >
 static std::uint64_t mask( const O & o ) {
  unsigned m = unsigned( o.mask() );
  if constexpr( mod::observes< O , mod::Rebuilt > )
   m |= GraphEvents::REBUILT;
  return( std::uint64_t( m ) );
  }
 /// whether the policy of \f$ o \f$ wants `Rebuilt` instead of
 /// \f$ k \f$ events [see `mod::with_policy`]
 template< class O >
  requires( mod::with_policy< O > && mod::observes< O , mod::Rebuilt > )
 static bool early( O & o , std::size_t k , const mod::Group & g ) {
  return( mod::Direct::early( o , k , g ) );
  }
 /// `o.on( Rebuilt{} )`
 template< class O >
  requires( mod::with_policy< O > && mod::observes< O , mod::Rebuilt > )
 static void rebuilt( O & o ) noexcept {
  mod::Direct::rebuilt( o );
  }
 };

/// the arc \f$ ( u , v ) \f$ of a graph, its ends in increasing order if
/// the graph is unoriented
[[nodiscard]] inline mod::Arc<> arcOf( bool directed , int u , int v )
{
 if( ! directed && ( v < u ) )
  return( mod::Arc<>{ v , u } );
 return( mod::Arc<>{ u , v } );
 }

/// the observer \f$ o \f$ attached to the subject \f$ s \f$ of a graph of
/// the weights `W` and of the events `L`: as it is if it observes one of
/// them, through `GraphNotify` if it is of the first form [see
/// GraphObserver]; its number
template< class W , class L , class S , class D >
int attachGraph( S & s , D & o )
{
 if constexpr( mod::observer_of< D , L > )
  return( s.attach( o ) );
 else {
  static_assert( GraphObserver< D , W > ,
		 "ADS: neither an observer of the events of the graph nor "
		 "one with mask() and notify()" );
  return( s.template attachVia< GraphNotify< W > >( o ) );
  }
 }

}  // end( namespace detail )
/// \endcond

/*--------------------------------------------------------------------------*/
/*-------------------------- CLASS ObservedGraph ---------------------------*/
/*--------------------------------------------------------------------------*/

/// the graph \f$ g \f$, whose changes are sent through the subject policy
/// `Policy` [see Modification.h]
template< Graph G , class Policy = NoObservers >
class ObservedGraph : public mod::Observed< ObservedGraph< G , Policy > >
{

/*--------------------------------------------------------------------------*/
 public:
 using Weight = typename G::Weight;   ///< the type of the weights
 using Event = GraphEvent< Weight >;  ///< the type of the events
 /// the events
 using modifications = GraphModifications< Weight >;
 /// the subject
 using Subject = typename Policy::template bind< modifications , G >;
 /// the channel of a batch, open while it lives [see batch()]
 using Batch = ADS::Batch< ObservedGraph >;

 /// the wrapper of \f$ g \f$, the static observers `o...`; \f$ g \f$
 /// must stay alive, and change only through the wrapper
 template< class... O >
 explicit ObservedGraph( G & g , O &... o ) : f_g( g ) , f_sub( o... ) { }

 /// not copied
 ObservedGraph( const ObservedGraph & ) = delete;
 /// not assigned
 ObservedGraph & operator=( const ObservedGraph & ) = delete;

 /// the graph
 [[nodiscard]] const G & graph( void ) const { return( f_g ); }

 /// the answer to the forwarded query of the tag `T` [see
 /// `Capabilities.h`]: that of the graph, but for the events, which are
 /// those of the wrapper
 template< forwarding_query_tag T >
 [[nodiscard]] static constexpr auto query( T ) noexcept {
  if constexpr( std::same_as< T , event_set_t > )
   return( std::type_identity< modifications >() );
  else
   return( query_v< G , T > );
  }

 /// the union of the masks of the observers
 [[nodiscard]] unsigned mask( void ) const {
  return( unsigned( f_sub.mask() ) );
  }

 /// whether anyone listens to one of the kinds \f$ k \f$
 [[nodiscard]] bool listening( unsigned k = GraphEvents::ALL ) const {
  return( ( mask() & k ) != 0 );
  }

 /// the events built so far, sent or collected (none when no one listens)
 [[nodiscard]] std::size_t built( void ) const { return( f_sub.built() ); }

 /// what the audits of the observers read: the graph
 [[nodiscard]] const G & observed( void ) const { return( f_g ); }

/*---------------------------- THE GRAPH -----------------------------------*/

 /// whether the graph is oriented
 [[nodiscard]] bool directed( void ) const { return( f_g.directed() ); }
 /// the number of nodes
 [[nodiscard]] int n( void ) const { return( f_g.n() ); }
 /// a bound of the numbers of the nodes
 [[nodiscard]] int bound( void ) const { return( f_g.bound() ); }
 /// whether \f$ u \f$ is a node
 [[nodiscard]] bool hasNode( int u ) const { return( f_g.hasNode( u ) ); }
 /// the nodes
 [[nodiscard]] std::vector< int > V( void ) const { return( f_g.V() ); }
 /// the nodes adjacent to \f$ u \f$
 [[nodiscard]] std::vector< int > adj( int u ) const {
  return( f_g.adj( u ) );
  }
 /// `f( v )` for each node \f$ v \f$ adjacent to \f$ u \f$
 template< class F >
 ADS_ALWAYS_INLINE void forEachAdj( int u , F && f ) const {
  f_g.forEachAdj( u , std::forward< F >( f ) );
  }
 /// `f( v , w )` for each edge \f$ ( u , v ) \f$ of weight \f$ w \f$
 template< class F >
 ADS_ALWAYS_INLINE void forEachEdge( int u , F && f ) const {
  f_g.forEachEdge( u , std::forward< F >( f ) );
  }
 /// the weight of \f$ ( u , v ) \f$, nothing if there is no such edge
 [[nodiscard]] std::optional< Weight > weight( int u , int v ) const {
  return( f_g.weight( u , v ) );
  }

/*---------------------------- THE CHANGES ---------------------------------*/

 /// `insertNode()` of the graph, and `NodeInserted`
 int insertNode( void )
  requires DynamicGraph< G >
 {
  const int u = f_g.insertNode();
  if constexpr( Subject::template listened< NodeInserted > )
   if( f_sub.template live< NodeInserted >() ) [[unlikely]]
    tell( NodeInserted{ u , {} } );
  record( NodeInserted{ u , {} } );
  return( u );
  }

 /// `insertEdge()` of the graph, and `EdgeInserted`, or `WeightChanged` if
 /// the edge was there
 /// \pre \f$ u \f$ and \f$ v \f$ are distinct nodes
 void insertEdge( int u , int v , const Weight & w = Weight() )
  requires DynamicGraph< G >
 {
  if constexpr( Subject::template listened< EdgeInserted< Weight > > ||
		Subject::template listened< WeightChanged< Weight > > ||
		Subject::collects )
   if( f_sub.template live< EdgeInserted< Weight > >() ||
       f_sub.template live< WeightChanged< Weight > >() || recording() )
     [[unlikely]] {
    if constexpr( Subject::dynamic ||
		  ! ( Subject::template listened< EdgeInserted< Weight > > ||
		      Subject::template listened< WeightChanged< Weight > > ))
     insertEdgeCold( u , v , w );
    else
     insertEdgeTold( u , v , w );
    return;
    }
  f_g.insertEdge( u , v , w );
  }

 /// `deleteEdge()` of the graph, and `EdgeDeleted` if the edge was there
 /// \pre \f$ u \f$ and \f$ v \f$ are distinct nodes
 void deleteEdge( int u , int v )
  requires DynamicGraph< G >
 {
  if constexpr( Subject::template listened< EdgeDeleted< Weight > > ||
		Subject::collects )
   if( f_sub.template live< EdgeDeleted< Weight > >() || recording() )
     [[unlikely]] {
    if constexpr( Subject::dynamic ||
		  ! Subject::template listened< EdgeDeleted< Weight > > )
     deleteEdgeCold( u , v );
    else
     deleteEdgeTold( u , v );
    return;
    }
  f_g.deleteEdge( u , v );
  }

 /// `EdgeDeleted` for each edge of \f$ u \f$, `deleteNode()` of the graph,
 /// and `NodeDeleted`
 /// \pre \f$ u \f$ is a node
 ADS_LEVEL_TAG void deleteNode( int u )
  requires DynamicGraph< G >;

 /// the weight of the edge \f$ ( u , v ) \f$ set to \f$ w \f$, and
 /// `WeightChanged`; false, and nothing, if there is no such edge
 ///
 /// In pseudocode (beyond the book), the pattern of every change, with
 /// \f$ k \f$ the kind of its event, \f$ M \f$ the union of the masks,
 /// \f$ d \f$ the depth of the channels and \f$ B \f$ the events collected:
 /// \f[
 /// \class{pseudocode}{\begin{array}{r@{\quad}l}
 /// 1 & \textbf{function}\ \mathrm{setWeight}( u , v , w ) \cr
 /// 2 & \quad \textbf{if}\ k \notin M\ \textbf{then}\ \text{change } g;
 ///     \ \textbf{return} \cr
 /// 3 & \quad w_0 \gets \text{the weight of } ( u , v ) \text{ in } g;
 ///     \ \text{change } g \cr
 /// 4 & \quad e \gets \mathrm{WeightChanged}( u , v , w_0 , w ) \cr
 /// 5 & \quad \textbf{if}\ d > 0\ \textbf{then}\ \text{append } e
 ///     \text{ to } B \cr
 /// 6 & \quad \textbf{else foreach}\ \text{observer } o\ \textbf{with}
 ///     \ k \in M_o\ \textbf{do}\ o.\mathrm{notify}( e )
 /// \end{array}}
 /// \f]
 /// The test of line 2 is false at compile time when nobody may listen
 /// and no batch may open (`NoObservers`, or an inner block), and the
 /// change is then the code of the graph; with static observers that do
 /// not want \f$ k \f$ it is the test of an open batch, whose trail the
 /// rollback needs, and the rest is out of the hot code.
 /// \pre \f$ u \f$ and \f$ v \f$ are nodes
 ADS_LEVEL_TAG bool setWeight( int u , int v , const Weight & w ) {
  ADS_PRE( f_g.hasNode( u ) && f_g.hasNode( v ) );
  if constexpr( Subject::template listened< WeightChanged< Weight > > ||
		Subject::collects )
   if( f_sub.template live< WeightChanged< Weight > >() || recording() )
     [[unlikely]] {
    if constexpr( Subject::dynamic ||
		  ! Subject::template listened< WeightChanged< Weight > > )
     return( setWeightCold( u , v , w ) );
    else
     return( setWeightTold( u , v , w ) );
    }
  if constexpr( requires { f_g.setWeight( u , v , w ); } )
   return( f_g.setWeight( u , v , w ) );
  else {
   if( ! f_g.weight( u , v ) )
    return( false );
   f_g.insertEdge( u , v , w );  // only the weight changes
   return( true );
   }
  }

/*---------------------------- THE UNDO ------------------------------------*/

 /// the insertion of the edge of \f$ e \f$, for `UndoLog`
 void apply( const EdgeInserted< Weight > & e )
  requires DynamicGraph< G >
 {
  insertEdge( e.h.u , e.h.v , e.key );
  }
 /// the deletion of the edge of \f$ e \f$, for `UndoLog`
 void apply( const EdgeDeleted< Weight > & e )
  requires DynamicGraph< G >
 {
  deleteEdge( e.h.u , e.h.v );
  }
 /// the change of the weight of \f$ e \f$, for `UndoLog`
 void apply( const WeightChanged< Weight > & e ) {
  setWeight( e.h.u , e.h.v , e.to );
  }

 /// a checkpoint of the batches open, the number of their changes so far
 /// in the trail that the wrapper keeps while a batch is open, every
 /// change whatever the masks of the observers (the trail of the last
 /// batches dropped when no batch is open): with `rollback()` it makes the
 /// wrapper undoable, so that a batch that exits by an exception leaves the
 /// graph and the observers as they were, whoever listens [see `Batch`];
 /// only when the subject collects the events of its batches itself, i.e.,
 /// not for an inner block [see `Relay`]
 [[nodiscard]] std::size_t checkpoint( void ) const
  requires( Subject::collects )
 {
  if( f_sub.depth() == 0 )
   f_undo.clear();
  return( f_undo.size() );
  }

 /// whether the changes since the checkpoint \f$ t \f$ can be undone: all
 /// on edges (a node has no inverse)
 [[nodiscard]] bool revertible( std::size_t t ) const
  requires( Subject::collects );

 /// back to the checkpoint \f$ t \f$ of the batches open: the changes of
 /// the trail since undone by their inverses, the last first (under the
 /// mute of the batch, which tells nobody); the graph is then the one at
 /// \f$ t \f$, up to the order of the edges in its lists
 /// \pre `revertible( t )`
 ADS_LEVEL_TAG void rollback( std::size_t t )
  requires( Subject::collects );

/*--------------------------- THE OBSERVERS --------------------------------*/

 /// attaches the observer \f$ o \f$, of either form, its mask read now,
 /// and gives its number
 /// \pre no channel is open
 template< class D >
 int attach( D & o )
  requires( Subject::dynamic )
 {
  return( detail::attachGraph< Weight , modifications >( f_sub , o ) );
  }

 /// opens a channel: the events are collected until it is closed
 [[nodiscard]] Batch batch( void ) { return( Batch( *this ) ); }

 /// the depth of the channels open, \f$ 0 \f$ if none
 [[nodiscard]] int depth( void ) const { return( f_sub.depth() ); }

/*--------------------------------------------------------------------------*/
 private:
 /// the key of an edge, its ends in order if unoriented
 [[nodiscard]] std::pair< int , int > key( int u , int v ) const {
  if( ! f_g.directed() && ( v < u ) )
   return( std::pair< int , int >( v , u ) );
  return( std::pair< int , int >( u , v ) );
  }

 /// sends \f$ e \f$, or collects it in a batch, then the audits
 template< class E >
 void tell( const E & e ) {
  f_sub.emit( e );
  f_sub.audit( f_g );
  }

 /// whether a batch is open, whose changes the trail keeps
 [[nodiscard]] bool recording( void ) const {
  if constexpr( Subject::collects )
   return( f_sub.depth() > 0 );
  else
   return( false );
  }

 /// the change \f$ e \f$ in the trail, if a batch is open
 template< class E >
 void record( const E & e ) {
  if constexpr( Subject::collects )
   if( f_sub.depth() > 0 ) [[unlikely]]
    f_undo.push_back( Event( e ) );
  }

 /// the trail of the changes of the batches open (none without one)
 struct NoTrail
 { };

 /// insertEdge() when someone listens
 void insertEdgeTold( int u , int v , const Weight & w );
 /// insertEdge() when someone listens, out of the hot code
 ADS_COLD_PATH void insertEdgeCold( int u , int v , const Weight & w ) {
  insertEdgeTold( u , v , w );
  }

 /// deleteEdge() when someone listens
 void deleteEdgeTold( int u , int v );
 /// deleteEdge() when someone listens, out of the hot code
 ADS_COLD_PATH void deleteEdgeCold( int u ,
				    int v ) { deleteEdgeTold( u , v ); }

 /// setWeight() when someone listens
 bool setWeightTold( int u , int v , const Weight & w );
 /// setWeight() when someone listens, out of the hot code
 ADS_COLD_PATH bool setWeightCold( int u , int v , const Weight & w ) {
  return( setWeightTold( u , v , w ) );
  }

 G & f_g;  ///< the graph
 /// the changes of the batches open, whatever the masks [see checkpoint()]
 mutable std::conditional_t< Subject::collects , std::vector< Event > ,
			     NoTrail >
   f_undo;
 friend class mod::Observed< ObservedGraph< G , Policy > >;
 ADS_NO_UNIQUE_ADDRESS mod::SubjectMember< Policy , modifications , G >
   f_sub;  ///< the observers

 };  // end( class ObservedGraph )

/*--------------------------------------------------------------------------*/
/*--------------------------- CLASS Observable -----------------------------*/
/*--------------------------------------------------------------------------*/

/// the graph \f$ g \f$, whose changes are sent to the static observers
/// `O...` of the first form [see GraphObserver] and to those attached
/// later, of either form
template< Graph G , class... O >
using Observable = ObservedGraph<
  G ,
  Both< Static< mod::Via< O ,
			  detail::GraphNotify< typename G::Weight > >... > ,
	Dynamic<> > >;

/// the adapter by which an observer of the first form [see GraphObserver]
/// of the graph of weights `W`, inner block of tag `Tag` of an outer
/// structure [see `Relay`], observes the outer structure: each event
/// `Inner< Tag , E >` of the graph reaches its `notify()` as the event
/// \f$ E \f$, and its recompute policy is asked at the close of a batch of
/// the outer structure, as at one of the graph (its mask is not read, and
/// it gets every kind of the graph that the outer structure declares)
template< class Tag , class W >
using NotifyFrom = mod::Unwrap< Tag , detail::GraphNotify< W > >;

/*--------------------------------------------------------------------------*/

}  // end( namespace ADS )

/*--------------------------------------------------------------------------*/
/*-------------------------- IMPLEMENTATION --------------------------------*/
/*--------------------------------------------------------------------------*/

#include "ADS/graph/impl/Observable.tpp"

/*--------------------------------------------------------------------------*/

#endif /* Observable.h included */

/*--------------------------------------------------------------------------*/
/*------------------------- End File Observable.h --------------------------*/
/*--------------------------------------------------------------------------*/
