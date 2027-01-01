/*--------------------------------------------------------------------------*/
/*------------------------- File Reoptimization.h --------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * The solutions that follow the changes of a graph, beyond the book: the
 * observers of an `Observable` [see `Observable.h`] that keep the tree of
 * the shortest paths from a node, the minimum spanning forest and the
 * maximum flow between two nodes, each together with a certificate of its
 * optimality, so that after a change they can often prove at once that the
 * solution is still optimal, and otherwise repair it or compute it again by
 * the algorithms of the book [see `ShortestPaths.h`,
 * `MinimumSpanningTree.h`, `MaxFlow.h`]. The certificates, the tests of
 * the events against them and the reasons of the costs are in
 * \ref theory_graph_dynamic.
 *
 * An observer models the concept `Reoptimizable`: `apply( e )` and
 * `apply( s )` give it one event or a span of them (`notify()` is the same,
 * for the `Observable`), `solve()` brings the solution up to date, and
 * `outcome()` tells how the last `solve()` with events to apply did it,
 * i.e., `Reopt::SCRATCH` (0) by the algorithm of the book,
 * `Reopt::WARM` (1) by repairing the previous solution, and
 * `Reopt::CERTIFIED` (2) with no computation at all. An observer is
 * attached as it is to a graph that tells its changes (a graph class of the
 * library, or an `ObservedGraph`), through its `on()` of each event, and to
 * an `Observable` through `notify()` and `mask()`. The events are queued in
 * a `mod::Pending` keyed by the node and by the arc, which consolidates them
 * as they arrive by the rule of the batches and keeps the union of their
 * effects, and the work is done at the next query, i.e., `solve()` or any
 * read of the solution: if the recompute policy of the observer says so
 * [see `ReoptPolicy` of `Modification.h`; by default
 * `RatioPolicy`, i.e., when its net events exceed \f$ \rho \max( m , 1 )
 * \f$, \f$ \rho \f$ of `setRecomputeRatio()`, \f$ 1 / 4 \f$ by default]
 * the solution is computed from scratch, else each event is tested against
 * the certificate in \f$ O( 1 ) \f$ expected, the arcs being found in hash
 * tables (in \f$ O( \log n ) \f$ amortized for the forest, by its
 * link-cut tree), besides the upkeep of the lists of the observers: the
 * list of the arcs into \f$ v \f$ of the shortest paths, \f$ O(
 * \mathrm{indeg}( v ) ) \f$ for a change of an arc into \f$ v \f$ once it is
 * kept, and the incidences of the forest, \f$ O( \deg u + \deg v ) \f$
 * for a change or a deletion of the edge \f$ [ u , v ] \f$ and
 * \f$ O( \deg_F u + \deg_F v ) \f$ for one of the forest; a graph with
 * no `m()` costs \f$ O( n + m ) \f$ more per query, to count its edges
 * for the policy. By \manual{14-graph,lem-14-61,Lemma 14.61} of the manual
 * the events all harmless prove the solution still optimal. The statistics
 * given to the policy at a query hold the effects of the events queued, and
 * `EffectsPolicy< RatioPolicy >` decides by those of a batch at its close.
 * A repair may be abandoned by the policy for one from scratch, on its work
 * counted in nodes, edges or
 * extractions (never a time), and each observer counts its queries by
 * cause (`byCause()`, the causes of `Reopt`) and its work (`work()`,
 * `totalWork()`); `CompetitivePolicy` abandons a repair on the work so
 * far, polled at each extraction of the shortest paths, with the ratio
 * of \manual{14-graph,thm-14-6,Theorem 14.6} of the manual; the default
 * policy decides
 * as the fixed thresholds of the observers did
 * (\manual{14-graph,lem-14-67,Lemma 14.67} of the manual), and a
 * computation from scratch in place of a repair is always correct
 * (\manual{14-graph,lem-14-68,Lemma 14.68}). An observer that gets `Rebuilt`
 * (which a graph of the library sends after an assignment, and a batch
 * instead of its events when the policy asks it at the close, with
 * `RatioPolicy::early`) forgets its queue, takes no event
 * until its next query, and computes the solution from scratch there. The
 * shortest paths are repaired after the raises and the deletions of the
 * edges of the tree as well as after the decreases, on the subtrees whose
 * distances are lost (\manual{14-graph,lem-14-62,Lemma 14.62} of the
 * manual). The maximum flow starts again from the flow there is when an
 * edge enters the residual network from a node that \f$ s \f$ reaches
 * into one that reaches \f$ t \f$ (the two sides of the certificate of
 * the network, since 0.2.0), and when a capacity falls below the flow
 * of its edge, after its excess and its deficit are routed
 * [see `FlowNetwork::setCapacity()`], by the augmenting paths or by the
 * push-relabel: a warm start that the maximum flow of OR-Tools leaves to
 * do.
 *
 * The contracts [see `Contract.h`]: the root, and the source and the sink,
 * stay nodes of the graph; the graph of `SpanningForestObserver` is
 * unoriented; the capacities are nonnegative integers; the observer reads
 * the graph it was built on, which must be the graph of the `Observable`
 * that sends it the events (or one changed in the same way). At the level
 * of the audits each `solve()` checks its result: the conditions of
 * Bellman by `isShortestPathTree()`, the forest by
 * `isMinimumSpanningForest()` on the graphs of at most 2000 edges, and its
 * total weight within \f$ 10^{-9} \f$ times the sum of the absolute weights
 * (exactly, on exact weights), and \f$ | f | = c( S , V \setminus S ) \f$
 * on the graph. The operations are
 * defined in `Reoptimization.tpp`.
 *
 * \see A. Montresor, Algoritmi e Strutture Dati, 2025, chapters 11, 14
 *      and 15, https://algoritmicamente.it/materiali/libro/capitoli/cap11.pdf
 * \see G. Ramalingam, T. Reps, An incremental algorithm for a
 *      generalization of the shortest-path problem, Journal of
 *      Algorithms 21(2), 267-305, 1996, doi:10.1006/jagm.1996.0046
 * \see R. Bauer, D. Wagner, Batch dynamic single-source shortest-path
 *      algorithms: an experimental study, Proceedings of SEA, LNCS 5526,
 *      51-62, 2009, doi:10.1007/978-3-642-02011-7_7
 * \see D. Frigioni, A. Marchetti-Spaccamela, U. Nanni, Fully dynamic
 *      algorithms for maintaining shortest paths trees, Journal of
 *      Algorithms 34(2), 251-281, 2000, doi:10.1006/jagm.1999.1048
 * \see P. M. Spira, A. Pan, On finding and updating spanning trees and
 *      shortest paths, SIAM Journal on Computing 4(3), 375-380, 1975,
 *      doi:10.1137/0204032
 * \see F. Chin, D. Houck, Algorithms for updating minimal spanning trees,
 *      Journal of Computer and System Sciences 16(3), 333-344, 1978,
 *      doi:10.1016/0022-0000(78)90022-3
 * \see R. E. Tarjan, Sensitivity analysis of minimum spanning trees and
 *      shortest path trees, Information Processing Letters 14(1), 30-33,
 *      1982, doi:10.1016/0020-0190(82)90137-5, and its corrigendum, 23(4),
 *      219, 1986, doi:10.1016/0020-0190(86)90139-0
 * \see D. D. Sleator, R. E. Tarjan, A data structure for dynamic trees,
 *      Journal of Computer and System Sciences 26(3), 362-391, 1983,
 *      doi:10.1016/0022-0000(83)90006-5
 * \see S. Kumar, P. Gupta, An incremental algorithm for the maximum flow
 *      problem, Journal of Mathematical Modelling and Algorithms 2(1),
 *      1-16, 2003, doi:10.1023/A:1023607406540
 * \see P. Kohli, P. H. S. Torr, Dynamic graph cuts for efficient inference
 *      in Markov random fields, IEEE Transactions on Pattern Analysis and
 *      Machine Intelligence 29(12), 2079-2088, 2007,
 *      doi:10.1109/TPAMI.2007.1128
 * \see A. V. Goldberg, S. Hed, H. Kaplan, P. Kohli, R. E. Tarjan,
 *      R. F. Werneck, Faster and more dynamic maximum flow by incremental
 *      breadth-first search, Proceedings of ESA, LNCS 9294, 619-630, 2015,
 *      doi:10.1007/978-3-662-48350-3_52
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

#ifndef __ADS_Reoptimization
 #define __ADS_Reoptimization
/* self-identification: #endif constant */

/*--------------------------------------------------------------------------*/
/*------------------------------ INCLUDES ----------------------------------*/
/*--------------------------------------------------------------------------*/

#include "ADS/Contract.h"
#include "ADS/dictionary/FlatHashTable.h"
#include "ADS/graph/Assignment.h"
#include "ADS/graph/Graph.h"
#include "ADS/graph/MaxFlow.h"
#include "ADS/graph/MinimumSpanningTree.h"
#include "ADS/graph/Observable.h"
#include "ADS/graph/ShortestPaths.h"
#include "ADS/priority/DaryHeap.h"
#include "ADS/tree/LinkCutTree.h"

#include <concepts>
#include <cstddef>
#include <cstdint>
#include <algorithm>
#include <limits>
#include <optional>
#include <unordered_map>
#include <set>
#include <span>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <vector>

/*--------------------------------------------------------------------------*/
/*--------------------------- NAMESPACE ------------------------------------*/
/*--------------------------------------------------------------------------*/

namespace ADS
{

/*--------------------------------------------------------------------------*/
/*-------------------------------- CONCEPTS --------------------------------*/
/*--------------------------------------------------------------------------*/

/// a solution that follows the events of weights `W`
template< class R , class W >
concept Reoptimizable =
  GraphObserver< R , W > && requires( R & r , const GraphEvent< W > & e ,
				     std::span< const GraphEvent< W > > s )
{
   r.apply( e );
   r.apply( s );
   r.solve();
   { r.outcome() } -> std::convertible_to< int >;
   };

/*--------------------------------------------------------------------------*/
/*--------------------------- CLASS EventQueue -----------------------------*/
/*--------------------------------------------------------------------------*/

/// \cond
namespace detail
{

/// whether two arcs of the graph `G` may join the same nodes, as those of
/// `StaticGraph`: the observers then keep, for each pair, the least weight
/// of its arcs (the forest and the assignment) or their total (the flow)
template< class G >
concept multigraph =
  requires { G::parallel_arcs; } && bool( G::parallel_arcs );

/// the least weight of the arcs \f$ ( u , v ) \f$ of \f$ g \f$, infinite if
/// none
template< class G >
typename G::Weight leastWeight( const G & g , int u , int v )
{
 using W = typename G::Weight;
 W m = infinity< W >();
 g.forEachEdge( u , [ & ]( int x , const W & w ) {
  if( ( x == v ) && ( w < m ) )
   m = w;
  } );
 return( m );
 }

/// the key of an event of a graph in the queue of an observer: its arc,
/// \f$ 2^{32} u + v \f$, or its node, \f$ 2^{32} u + 2^{32} - 1 \f$, which
/// no arc has
template< class W >
struct GraphKey
{
 /// the key of \f$ e \f$
 std::optional< std::uint64_t > operator()( const GraphEvent< W > & e ) const {
  return( std::visit(
    []( const auto & x ) -> std::uint64_t {
     if constexpr( requires { x.h.v; } )
      return( edgeKey( x.h.u , x.h.v ) );
     else
      return( edgeKey( x.h , -1 ) );
     } ,
    e ) );
  }
 };

}  // end( namespace detail )
/// \endcond

/// the queue of the events, the recompute policy `P` [see `ReoptPolicy`]
/// and the counts that the observers share: the events are consolidated
/// as they arrive by a `mod::Pending` keyed by the node or by the arc, with
/// the rule of the batches [see `coalesce()`], which keeps the union of
/// their effects and their counts by effect for the policy
/// (`mod::EffectSummary`)
///
/// In pseudocode (beyond the book;
/// \manual{14-graph,lem-14-61,Lemma 14.61} and
/// \manual{14-graph,lem-14-68,Lemma 14.68} of the manual prove it
/// correct), the query of every observer, with \f$ Q \f$ the queue and
/// \f$ p \f$ the policy:
/// \f[
/// \class{pseudocode}{\begin{array}{r@{\quad}l}
/// 1 & \textbf{procedure}\ \mathrm{solve}() \cr
/// 2 & \quad \textbf{if}\ \text{there is no solution yet, or }
///     \mathrm{Rebuilt}\ \text{came}\ \textbf{then}
///     \ \text{compute it from scratch};\ \textbf{return} \cr
/// 3 & \quad P \gets \text{the net events of } Q;\ Q \gets \emptyset \cr
/// 4 & \quad \textbf{if}\ p.\mathrm{scratch}( |P| , m , \text{the}
///     \text{ effects of } Q )\ \textbf{then}\ \text{compute from}
///     \text{ scratch};\ \textbf{return} \cr
/// 5 & \quad \textbf{foreach}\ e \in P\ \textbf{do}\ \text{test } e
///     \text{ against the certificate} \cr
/// 6 & \quad \textbf{if}\ \text{an event is fatal, or } p.\mathrm{abandon}(
///     \text{the work})\ \textbf{then}\ \text{compute from scratch} \cr
/// 7 & \quad \textbf{else if}\ \text{an event is repairable}
///     \ \textbf{then}\ \text{repair the solution} \cr
/// 8 & \quad \textbf{else}\ \text{keep it, certified} \cr
/// 9 & \quad p.\mathrm{record}( \text{the cause} , \text{the work} )
/// \end{array}}
/// \f]
template< class W , ReoptPolicy P = RatioPolicy >
class EventQueue
{

/*--------------------------------------------------------------------------*/
 public:
 using Event = GraphEvent< W >;  ///< the type of the events
 using Policy = P;               ///< the type of the policy

 /// all the kinds of event, `Rebuilt` too
 [[nodiscard]] static constexpr unsigned mask( void ) {
  return( GraphEvents::ALL | GraphEvents::REBUILT );
  }

 /// queues \f$ e \f$, unless `Rebuilt` came since the last query or the
 /// queue is saturated
 void apply( const Event & e ) {
  if( ! f_stale ) {
   f_P.push( e );
   saturated();
   }
  }

 /// queues the events of \f$ s \f$, unless `Rebuilt` came or the queue
 /// is saturated
 void apply( std::span< const Event > s ) {
  for( const Event & e : s ) {
   if( f_stale )
    break;
   f_P.push( e );
   saturated();
   }
  }

 /// `apply( e )`, for the `Observable`
 void notify( const Event & e ) { apply( e ); }
 /// `apply( s )`, for the `Observable`
 void notify( std::span< const Event > s ) { apply( s ); }

 /// `apply( e )`, as an observer of a graph that tells its changes [see
 /// `Observable.h`], which must not throw on a deletion
 template< class E >
  requires mod::contains_v< E , GraphModifications< W > >
 void on( const E & e ) noexcept( mod::must_not_throw< E > ) {
  apply( Event( e ) );
  }

 /// forgets the queue (its memory is given back at the next query), and
 /// takes no event until the next query, which computes the solution from
 /// scratch
 void on( const mod::Rebuilt & ) noexcept { f_stale = true; }

 /// the events waiting for the next query, as they came (before they are
 /// consolidated)
 [[nodiscard]] std::size_t pending( void ) const {
  return( f_stale ? 0 : f_P.summary().events );
  }

 /// the union of the effects of the events waiting and their counts by
 /// effect [see `mod::EffectSummary`]
 [[nodiscard]] mod::EffectSummary effects( void ) const {
  return( f_stale ? mod::EffectSummary() : f_P.summary() );
  }

 /// how the last `solve()` with events to apply, or with no solution yet,
 /// did it [see `Reopt`]
 [[nodiscard]] int outcome( void ) const { return( f_outcome ); }

 /// why: the cause of the last outcome [see `Reopt`]
 [[nodiscard]] int cause( void ) const { return( f_cause ); }

 /// the solves of each outcome so far
 /// \pre \f$ \mathit{outcome} \in \{ 0 , 1 , 2 \} \f$
 ADS_LEVEL_TAG [[nodiscard]] long long count( int outcome ) const {
  ADS_PRE( ( outcome >= 0 ) && ( outcome < 3 ) );
  return( f_count[ outcome ] );
  }

 /// the solves of each cause so far
 /// \pre \f$ c \in [ 1 , \mathrm{Reopt::CAUSES} ) \f$
 ADS_LEVEL_TAG [[nodiscard]] long long byCause( int c ) const {
  ADS_PRE( ( c > 0 ) && ( c < Reopt::CAUSES ) );
  return( f_byCause[ c ] );
  }

 /// the recompute policy
 [[nodiscard]] P & policy( void ) { return( f_policy ); }
 /// the recompute policy
 [[nodiscard]] const P & policy( void ) const { return( f_policy ); }

 /// the work of the last `solve()` with events to apply, in the unit of
 /// the observer, that of the repair abandoned included (since 0.2.0)
 [[nodiscard]] double work( void ) const { return( f_work ); }

 /// the work of the solves so far (since 0.2.0)
 [[nodiscard]] double totalWork( void ) const { return( f_totalWork ); }

 /// from scratch when the events coalesced exceed \f$ \mathit{ratio} \f$
 /// times the edges: \f$ \rho \f$ of the policy
 /// \pre \f$ \mathit{ratio} \ge 0 \f$
 ADS_LEVEL_TAG void setRecomputeRatio( double ratio )
  requires requires( P & p ) { p.rho = 0.0; }
 {
  ADS_PRE( ratio >= 0 );
  f_policy.rho = ratio;
  }

/*--------------------------------------------------------------------------*/
 protected:
 /// the query \f$ f \f$: if an exception leaves it (after `take()`
 /// emptied the queue, while the solution is half repaired), the solution
 /// is stale, as after `Rebuilt`, so that the next query computes it from
 /// scratch instead of giving it as current; no cost when nothing throws
 template< class F >
 void guarded( F && f ) {
  try {
   f();
   }
  catch( ... ) {
   f_stale = true;
   throw;
   }
  }

 /// the net events of the queue, which is emptied; the summary of the
 /// events taken is kept until the next event, for `tooMany()`
 std::vector< Event > take( void ) {
  f_sum = f_P.summary();
  std::vector< Event > E;
  f_P.take( E );
  return( E );
  }

 /// the statistics of \f$ k \f$ events on \f$ m \f$ edges
 [[nodiscard]] static ReoptStats stats( std::size_t k , long long m ) {
  ReoptStats s;
  s.events = k;
  s.size = std::size_t( m > 0 ? m : 0 );
  return( s );
  }

 /// whether the policy wants \f$ k \f$ events on \f$ m \f$ edges from
 /// scratch, with the effects of the events of the last `take()`; with
 /// `saturable`, i.e., for an observer whose computation from scratch
 /// reads the graph alone, the threshold of saturation of the queue taken
 /// from the policy for \f$ m \f$ edges, if it has one [see
 /// `RatioPolicy::saturation()`]; an observer that keeps a copy of the
 /// graph needs the events, since building the copy again costs more than
 /// applying them to it
 [[nodiscard]] bool tooMany( std::size_t k , long long m ,
			     bool saturable = false ) {
  ReoptStats s = stats( k , m );
  s.effects = f_sum.effects;
  s.byEffect = f_sum.byEffect;
  if constexpr( requires( const P & p ) { p.saturation( s.size ); } )
   if( saturable )
    f_satAt = f_policy.saturation( s.size );
  return( bool( f_policy.scratch( s ) ) );
  }

 /// whether a solve from scratch is due before any event: no solution
 /// yet, `Rebuilt`, or a saturated queue; the queue then emptied, and the
 /// cause of the solve kept for `freshCause()`
 [[nodiscard]] bool fresh( bool ready ) {
  if( ready && ! f_stale )
   return( false );
  static_cast< void >( f_P.take() );
  f_freshCause =
    f_saturated ? Reopt::SCRATCH_BY_SIZE : Reopt::SCRATCH_BY_EVENT;
  f_stale = f_saturated = false;
  return( true );
  }

 /// the cause of the last solve from scratch due before any event:
 /// `SCRATCH_BY_SIZE` after a saturated queue, `SCRATCH_BY_EVENT`
 /// otherwise
 [[nodiscard]] int freshCause( void ) const { return( f_freshCause ); }

 /// the queue saturated, as after `Rebuilt` but for the cause, once its
 /// net events reach the threshold of the policy: the later events are
 /// dropped in \f$ O( 1 ) \f$ each, and the next query computes from
 /// scratch (a saturating batch)
 void saturated( void ) {
  if( f_P.size() >= f_satAt ) [[unlikely]]
   f_stale = f_saturated = true;
  }

 /// the cause of a `solve()` counted, not told to the policy
 void tally( int cause ) {
  f_cause = cause;
  f_outcome = Reopt::outcomeOf( cause );
  ++f_count[ f_outcome ];
  ++f_byCause[ cause ];
  }

 /// the cause of a `solve()` counted and told to the policy with the work
 /// \f$ w \f$
 void done( int cause , double w ) {
  tally( cause );
  f_work = w;
  f_totalWork += w;
  f_policy.record( cause , w );
  }

 /// the events queued, consolidated by node and by arc
 mod::Pending< GraphModifications< W > , detail::GraphKey< W > ,
	       mod::detail::PushNet< GraphModifications< W > > ,
	       DefaultHash< std::uint64_t > , mod::commute_listed ,
	       mod::EffectSummary >
   f_P;
 mod::EffectSummary f_sum;                    ///< that of the last take()
 P f_policy{};                                ///< the recompute policy
 bool f_stale = false;                        ///< whether `Rebuilt` came
 bool f_saturated = false;                    ///< whether saturated
 int f_freshCause = Reopt::SCRATCH_BY_EVENT;  ///< see `freshCause()`
 /// the net events from which the queue is saturated, none by default
 std::size_t f_satAt = std::size_t( -1 );
 double f_work = 0;                          ///< the work of the last solve
 double f_totalWork = 0;                     ///< the work of the solves
 int f_outcome = Reopt::SCRATCH;             ///< the last outcome
 int f_cause = Reopt::SCRATCH_BY_EVENT;      ///< the last cause
 long long f_count[ 3 ] = { 0 , 0 , 0 };       ///< the solves by outcome
 long long f_byCause[ Reopt::CAUSES ] = {};  ///< the solves by cause

 };  // end( class EventQueue )

/*--------------------------------------------------------------------------*/
/*---------------------- CLASS ShortestPathsObserver -----------------------*/
/*--------------------------------------------------------------------------*/

/// the shortest paths from \f$ r \f$ in \f$ g \f$, kept up to date, by
/// the recompute policy `P`
template< Graph G , ReoptPolicy P = RatioPolicy >
class ShortestPathsObserver : public EventQueue< typename G::Weight , P >
{

/*--------------------------------------------------------------------------*/
 public:
 using Weight = typename G::Weight;  ///< the type of the weights

 /// the shortest paths from \f$ r \f$ in \f$ g \f$, computed by `how` at
 /// the first query
 /// \pre \f$ r \f$ is a node of \f$ g \f$
 ADS_LEVEL_TAG ShortestPathsObserver( const G & g , int r ,
				      Frontier how = Frontier::HEAP );

 /// brings the tree up to date
 ///
 /// In pseudocode (the algorithms of Ramalingam and Reps for the decreases
 /// and the increases, in the batch form of Bauer and Wagner, beyond the
 /// book; it is correct by \manual{14-graph,lem-14-62,Lemma 14.62} of the
 /// manual), the events \f$ P \f$ coalesced, \f$ T \f$ the tree and
 /// \f$ d \f$ the distances before them, \f$ t \f$ the node whose
 /// distance is asked, if any:
 /// \f[
 /// \class{pseudocode}{\begin{array}{r@{\quad}l}
 /// 1 & \textbf{procedure}\ \mathrm{solve}( t ) \cr
 /// 2 & \quad R \gets \text{the heads } v \text{ of the arcs } ( u , v )
 ///     \in T \text{ raised or deleted in } P \cr
 /// 3 & \quad L \gets \text{the arcs lowered or inserted in } P \cr
 /// 4 & \quad A \gets \text{the nodes of the subtrees of } T \text{ under }
 ///     R \cr
 /// 5 & \quad K \gets \text{the nodes of } A \text{ reached from } V
 ///     \setminus A \text{ by the arcs } ( u , x ) \text{ with } d[ u ]
 ///     + w( u , x ) \le d[ x ] \text{, each hung from its } u \cr
 /// 6 & \quad A^* \gets A \setminus K
 ///     \quad \triangleright\ \text{the nodes whose distance is lost} \cr
 /// 7 & \quad \textbf{if}\ p.\mathrm{abandon}( |A^*| , n )\ \textbf{then}
 ///     \ \text{from scratch};\ \textbf{return}
 ///     \quad \triangleright\ \text{by default } 2 |A^*| > n \cr
 /// 8 & \quad \textbf{foreach}\ x \in A^*\ \textbf{do}\ d[ x ] \gets
 ///     \min\{ d[ u ] + w( u , x ) : ( u , x ) \in E , u \notin A^* \};
 ///     \ T[ x ] \gets \text{that } u \cr
 /// 9 & \quad S \gets \{ x \in A^* : d[ x ] < \infty \} \cr
 /// 10 & \quad \textbf{foreach}\ ( u , v ) \in L\ \textbf{with}\ d[ u ]
 ///     + w( u , v ) < d[ v ]\ \textbf{do}\ S \gets S \cup \{ u \} \cr
 /// 11 & \quad \textbf{if}\ A = \emptyset\ \textbf{and}\ S = \emptyset
 ///     \ \textbf{then}\ \textbf{return}
 ///     \quad \triangleright\ \text{certified} \cr
 /// 12 & \quad H \gets \text{a priority queue of } S \text{ by } d
 ///     \quad \triangleright\ \text{a 4-ary heap} \cr
 /// 13 & \quad \textbf{while}\ H \ne \emptyset\ \textbf{do} \cr
 /// 14 & \qquad \textbf{if}\ t \ne \textbf{nil} \text{, no weight is}
 ///     \text{ negative and } \min H \ge d[ t ]\ \textbf{then}
 ///     \ \text{keep } H;\ \textbf{return}
 ///     \quad \triangleright\ \text{partial} \cr
 /// 15 & \qquad u \gets \mathrm{deleteMin}( H ) \cr
 /// 16 & \qquad \textbf{if}\ u \text{ was extracted more than } n
 ///     \text{ times}\ \textbf{then}\ \text{Bellman-Ford-Moore};
 ///     \ \textbf{return} \cr
 /// 17 & \qquad \textbf{if}\ u \text{ was extracted before and }
 ///     p.\mathrm{abandon}\ \text{on its reinsertions}\ \textbf{then}
 ///     \ \text{from scratch};\ \textbf{return} \cr
 /// 18 & \qquad \textbf{foreach}\ ( u , v ) \in E\ \textbf{with}
 ///     \ d[ u ] + w( u , v ) < d[ v ]\ \textbf{do} \cr
 /// 19 & \qquad\quad d[ v ] \gets d[ u ] + w( u , v );\ T[ v ] \gets u;
 ///     \ \mathrm{insert}( H , v , d[ v ] )
 /// \end{array}}
 /// \f]
 ///
 /// The line 14 is taken only by `distance( t )` with
 /// `setPartialRepair( true )`; `solve()` and `tree()` ask no \f$ t \f$.
 /// The queue \f$ H \f$ kept there is emptied by the next query, or, if
 /// events come first, its nodes are seeds of the next repair, with those
 /// of the events (since 0.2.0).
 void solve( void );

 /// the tree, up to date: the distances are exact and each parent
 /// \f$ u = T[ x ] \f$ has \f$ d[ u ] + w( u , x ) = d[ x ] \f$, which of
 /// the tied parents being unspecified (a repair may keep another one than
 /// a computation from scratch); its order is that of extraction of the
 /// last computation from scratch, and empty after a repair, which extracts
 /// only the nodes whose distance changes
 [[nodiscard]] const ShortestPathTree< Weight > & tree( void ) {
  solve();
  return( f_R );
  }

 /// the distance of \f$ v \f$, `infinity()` if not reachable
 /// \pre \f$ 0 \le v < \f$ the bound of the names of the graph
 ADS_LEVEL_TAG [[nodiscard]] Weight distance( int v ) {
  this->guarded( [ this , v ]( void ) { answer( v ); } );
  ADS_PRE( ( v >= 0 ) && ( v < int( f_R.d.size() ) ) );
  return( f_R.d[ v ] );
  }

 /// the statistics of a query after \f$ k \f$ more events, for the
 /// policy: the events queued and the edges
 [[nodiscard]] ReoptStats reoptStats( std::size_t k ) const;

 /// whether `distance( v )` may stop a repair once the distance of
 /// \f$ v \f$ is final, i.e., once the least key of its queue is not
 /// below it, on weights none negative (the cause `Reopt::PARTIAL`): the
 /// rest of the repair is done by the next query, or seeds the next
 /// repair with the events that come first; off by default (since 0.2.0)
 void setPartialRepair( bool on ) { f_partialOn = on; }

 /// whether `distance( v )` may stop a repair [see `setPartialRepair()`]
 /// (since 0.2.0)
 [[nodiscard]] bool partialRepair( void ) const { return( f_partialOn ); }

/*--------------------------------------------------------------------------*/
 private:
 /// the body of `solve()`, which marks the solution stale if it throws;
 /// \f$ t \f$ the node whose distance is asked, `NIL` for all
 ADS_LEVEL_TAG void answer( int t );

 using B = EventQueue< Weight , P >;

 /// the tree from scratch, by `how`
 void scratch( Frontier how );

 using Event = GraphEvent< Weight >;  ///< the type of the events

 /// the queue of a repair from the seeds \f$ S \f$, the 4-ary heap
 /// (that of `keep()` if any)
 void seed( const std::vector< int > & S );

 /// the prototype on the queue of `seed()`, polled with the statistics
 /// \f$ s \f$: `REPAIRED`, `CYCLE` if a node was extracted more than
 /// \f$ n \f$ times (a negative cycle), `ABANDONED` if the policy gave up
 /// on the reinsertions, `STOPPED` if \f$ t \f$ is not `NIL` and its
 /// distance is final, the queue and the counts kept for the rest
 int repair( int t , ReoptStats & s );

 /// the nodes \f$ K \f$ of \f$ A \f$ that keep their distances, from
 /// those found tight from out of \f$ A \f$, each with its tail in
 /// \f$ T \f$, by the visit of the tight arcs; \f$ | K | \f$, the
 /// others of \f$ A \f$ given their best entering arcs from \f$ K \f$
 ADS_NOINLINE std::size_t keepTight( std::vector< int > & K );

 /// the whole prototype from the seeds \f$ S \f$, without
 /// `setPartialRepair( true )`: `REPAIRED`, `CYCLE` or `ABANDONED` as
 /// `repair()`, \f$ S \f$ left as the room of the nodes extracted
 int repairAll( std::vector< int > & S , ReoptStats & s );

 /// the end of a repair: the counts of the extractions reset
 void endRepair( void );

 /// the queue of a repair stopped kept, on the 4-ary heap, for the
 /// seeds of the next repair, the repair ended
 void keep( void );

 /// the rest of a repair stopped, up to the distance of \f$ t \f$ or
 /// all of it if \f$ t \f$ is `NIL`
 ADS_LEVEL_TAG void resume( int t );

 /// whether no weight is negative, the arcs counted at the first call
 /// after a computation from scratch due before any event
 bool monotone( void );

 /// the count of the negative weights after the events \f$ C \f$, if
 /// there is one
 void countNegative( std::span< const Event > C );

 static constexpr int REPAIRED = 0;   ///< the repair ended
 static constexpr int CYCLE = 1;      ///< a negative cycle found
 static constexpr int ABANDONED = 2;  ///< the repair abandoned
 static constexpr int STOPPED = 3;    ///< the repair stopped


 /// the lists of the children of \f$ T \f$, from the parents
 void buildTree( void );

 /// the vectors of the nodes up to `bound()` of the graph
 void grow( void );

 /// \f$ x \f$ the first child of \f$ p \f$
 ADS_ALWAYS_INLINE void link( int x , int p );

 /// \f$ x \f$ out of the children of its parent
 ADS_ALWAYS_INLINE void unlink( int x );

 /// \f$ u \f$ the parent of \f$ v \f$, `NIL` for none
 ADS_ALWAYS_INLINE void setParent( int v , int u );

 /// the arcs that enter each node, from the graph
 void buildIn( void );

 /// the events \f$ C \f$ on the arcs that enter each node
 void applyIn( std::span< const Event > C );

 /// `f( u , w )` for each arc \f$ ( u , x ) \f$ of weight \f$ w \f$
 template< class F >
 void forEachIn( int x , F && f ) const;

 const G & f_g;                   ///< the graph
 int f_r;                         ///< the root
 Frontier f_how;                  ///< the algorithm from scratch
 bool f_ready = false;            ///< whether there is a tree
 ShortestPathTree< Weight > f_R;  ///< the tree
 std::vector< int > f_child;      ///< the first child in \f$ T \f$
 std::vector< int > f_next;       ///< the next sibling in \f$ T \f$
 std::vector< int > f_prev;       ///< the previous sibling in \f$ T \f$
 std::vector< int > f_pops;       ///< the extractions of a repair
 std::vector< int > f_seeds;      ///< the seeds of a repair, its room kept
 /// the 4-ary heap of the pairs \f$ ( d , u ) \f$ of a repair, with its
 /// stale pairs, kept from one repair to the next with its room
 DaryHeap< std::pair< Weight , int > > f_heap;
 /// the 4-ary heap of the partial repairs, kept by `keep()` (a type of
 /// its own, so that the code of `f_heap` is that of the whole repairs
 /// alone)
 DaryHeap< std::pair< Weight , int > , std::less< std::pair< Weight , int > > ,
	   4 ,
	   true >
   f_queue;
 bool f_mono = false;          ///< whether its weights are known none negative
 std::vector< int > f_popped;  ///< the nodes extracted by the repair
 std::size_t f_again = 0;      ///< its extractions beyond the first
 /// the negative weights, those of an unoriented graph twice, \f$ -1 \f$
 /// if not counted
 long long f_neg = -1;
 bool f_partialOn = false;  ///< see `setPartialRepair()`
 bool f_partial = false;    ///< whether a repair is stopped
 bool f_kept = false;       ///< whether `f_queue` is that of `keep()`
 ReoptStats f_st;           ///< the statistics of the repair stopped
 /// the nodes of \f$ A \f$, 1 lost and 2 kept (in \f$ K \f$), then the
 /// seeds; 0 for the others, cleared after each use
 std::vector< char > f_inA;
 /// the distance before the repair of each node of \f$ A \f$, while
 /// \f$ K \f$ is found
 std::vector< Weight > f_cd;

 bool f_inOk = false;  ///< whether `f_in` is up to date
 /// the arcs \f$ ( u , x ) \f$ that enter each node \f$ x \f$ with their
 /// weights, kept for an oriented graph from the first increase on
 std::vector< std::vector< std::pair< int , Weight > > > f_in;

 };  // end( class ShortestPathsObserver )

/*--------------------------------------------------------------------------*/
/*---------------------- CLASS SpanningForestObserver ----------------------*/
/*--------------------------------------------------------------------------*/

/// the minimum spanning forest of an unoriented \f$ g \f$, kept up to
/// date, by the recompute policy `P`
template< Graph G , ReoptPolicy P = RatioPolicy >
class SpanningForestObserver : public EventQueue< typename G::Weight , P >
{

/*--------------------------------------------------------------------------*/
 public:
 using Weight = typename G::Weight;  ///< the type of the weights

 /// the forest of \f$ g \f$, computed by Kruskal at the first query;
 /// \f$ \alpha = 1 \f$ if the policy is a `RatioPolicy`
 /// \pre \f$ g \f$ is unoriented
 ADS_LEVEL_TAG explicit SpanningForestObserver( const G & g );

 /// brings the forest up to date
 ///
 /// In pseudocode (Sleator and Tarjan for the cycles, beyond the book),
 /// the events \f$ P \f$ coalesced applied one at a time to the forest
 /// \f$ F \f$ kept by a link-cut tree [see `LinkCutTree.h`], each by (4)
 /// of \ref theory_graph_dynamic, as follows:
 /// \f[
 /// \class{pseudocode}{\begin{array}{r@{\quad}l}
 /// 1 & \textbf{procedure}\ \mathrm{solve}() \cr
 /// 2 & \quad \textbf{foreach}\ e = [ u , v ] \text{ from } w \text{ to }
 ///     w' \text{ in } P\ \textbf{do} \cr
 /// 3 & \qquad \textbf{if}\ e \in F \textbf{ and } w' \le w\ \textbf{then}
 ///     \ \text{set its weight in } F \quad \triangleright
 ///     \ \text{harmless} \cr
 /// 4 & \qquad \textbf{else if}\ e \in F\ \textbf{then} \cr
 /// 5 & \qquad\quad \mathrm{cut}( u , v );\ X \gets \text{the smaller of}
 ///     \text{ the two trees, by two visits of } F \text{ in turn} \cr
 /// 6 & \qquad\quad f \gets \text{the lightest edge out of } X \text{ ($e$
 ///     with } w' \text{ among them, unless deleted)} \cr
 /// 7 & \qquad\quad \textbf{if}\ f \ne \textbf{nil}\ \textbf{then}
 ///     \ \mathrm{link}( f ) \cr
 /// 8 & \qquad \textbf{else if}\ w' \ne \bot \textbf{ and } ( w' < w
 ///     \textbf{ or } w = \bot )\ \textbf{then} \cr
 /// 9 & \qquad\quad \textbf{if}\ \textbf{not}\ \mathrm{connected}( u , v )
 ///     \ \textbf{then}\ \mathrm{link}( e ) \cr
 /// 10 & \qquad\quad \textbf{else}\ f \gets \text{the heaviest edge of }
 ///     F( u , v ) \text{ by } \mathrm{aggregate}( u , v ) \cr
 /// 11 & \qquad\qquad \textbf{if}\ w' < w( f )\ \textbf{then}
 ///     \ \mathrm{cut}( f );\ \mathrm{link}( e )
 /// \end{array}}
 /// \f]
 /// When the cuts of \f$ P \f$ (the edges of \f$ F \f$ raised or deleted)
 /// are many, i.e., when the policy abandons the replacements one at a
 /// time on their work, the number of the cuts times the mean work of the
 /// replacements so far, against that of `join()`, \f$ n \f$ plus the
 /// edges off \f$ F \f$ (by default with \f$ \alpha = 1 \f$, which this
 /// observer sets), the lines 5 to 7 only cut, the edges of the lines 8 to
 /// 11 wait, and `join()` joins the trees again before those edges are
 /// taken one at a time.
 void solve( void );

 /// the edges of the forest, up to date, in no given order
 [[nodiscard]] std::vector< WeightedEdge< Weight > > forest( void );

 /// the total weight of the forest, kept as it changes when the weights
 /// subtract, \f$ O( 1 ) \f$ after the query, and summed otherwise; a
 /// floating total is summed again after `period` times \f$ |F| \f$
 /// changes, and compensated if `compensated`, when the policy has them
 /// [see `RatioPolicy`]
 [[nodiscard]] Weight weight( void );

 /// whether \f$ [ u , v ] \f$ is in the forest
 [[nodiscard]] bool inForest( int u , int v );

 /// the statistics of a query after \f$ k \f$ more events, for the
 /// policy: the events queued and the edges
 [[nodiscard]] ReoptStats reoptStats( std::size_t k ) const;

/*--------------------------------------------------------------------------*/
 private:
 /// the body of `solve()`, which marks the solution stale if it throws
 ADS_LEVEL_TAG void answer( void );

 using B = EventQueue< Weight , P >;
 using Event = GraphEvent< Weight >;  ///< the type of the events

 /// an edge of the copy: its weight, its node in the link-cut tree if it
 /// is in the forest (`NIL` if not) and its place in `f_F`
 struct Rec
 {
  Weight w;           ///< the weight
  int node = NIL;     ///< its node in `f_lct`
  int at = -1;        ///< its place in `f_F`
  bool held = false;  ///< lowered in a batch,
		      ///< left to after `join()`
  };

 /// the value of a node of the link-cut tree: the weight of its edge and
 /// the node, none for the nodes of the graph
 struct Heavy
 {
  bool has = false;     ///< whether an edge
  Weight w = Weight();  ///< its weight
  int node = NIL;       ///< its node
  /// whether the two values are the same
  bool operator==( const Heavy & h ) const {
   return( ( has == h.has ) && ( node == h.node ) );
   }
  };

 /// the heavier of two values, the maximum of the paths
 struct Heavier
 {
  /// the heavier of \f$ a \f$ and \f$ b \f$, by the weight and then by
  /// the node
  Heavy operator()( const Heavy & a , const Heavy & b ) const {
   if( ! a.has )
    return( b );
   if( ! b.has )
    return( a );
   if( a.w < b.w )
    return( b );
   if( b.w < a.w )
    return( a );
   return( a.node < b.node ? b : a );
   }
  };

 /// the key of \f$ [ u , v ] \f$
 static std::uint64_t key( int u , int v ) {
  if( v < u )
   std::swap( u , v );
  return( detail::edgeKey( u , v ) );
  }

 /// the ends of the key \f$ k \f$
 static std::pair< int , int > ends( std::uint64_t k ) {
  return( std::pair< int , int >( int( k >> 32 ) , int( k & 0xffffffffu ) ) );
  }

 /// the copy of the edges from the graph, and Kruskal on it
 void scratch( bool fromGraph );

 /// the nodes up to \f$ n \f$
 void grow( int n );

 /// the edge \f$ k \f$ into the forest
 void addTree( std::uint64_t k );

 /// the edge \f$ k \f$ out of the forest
 void removeTree( std::uint64_t k );

 /// the lightest edge between the two trees of \f$ u \f$ and \f$ v \f$,
 /// just split, into `best`; false if none
 ///
 /// In pseudocode (beyond the book), \f$ F \f$ the forest, \f$ N( x ) \f$
 /// the edges of the copy at \f$ x \f$ and \f$ L \f$ the edges out of
 /// \f$ F \f$ by increasing weight; the two searches run in turn, a few
 /// steps each, and the first one that ends answers:
 /// \f[
 /// \class{pseudocode}{\begin{array}{r@{\quad}l}
 /// 1 & \textbf{function}\ \mathrm{replacement}( u , v ) \cr
 /// 2 & \quad \text{search 1: visit } F \text{ from } u \text{ and from } v
 ///     \text{, one node of each in turn, until one visit ends} \cr
 /// 3 & \qquad X \gets \text{the nodes of the visit that ended} \cr
 /// 4 & \qquad \textbf{return}\ \text{the lightest } [ x , y ] \in N( x )
 ///     \text{ with } x \in X ,\ y \notin X \cr
 /// 5 & \quad \text{search 2: } \textbf{foreach}\ [ a , b ] \in L
 ///     \text{ in order}\ \textbf{do} \cr
 /// 6 & \qquad \textbf{if}\ \mathrm{findRoot}( a ) = \mathrm{findRoot}( u )
 ///     \text{ for one end only}\ \textbf{then}\ \textbf{return}\ [ a , b ]
 ///     \cr
 /// 7 & \quad \textbf{return}\ \textbf{nil} \quad \triangleright
 ///     \ \text{search 2 found no edge across}
 /// \end{array}}
 /// \f]
 bool replacement( int u , int v , std::uint64_t & best );

 /// the trees of \f$ F \f$ joined by the lightest edges off \f$ F \f$,
 /// after the cuts of a batch
 ///
 /// In pseudocode (Kruskal on the trees of \f$ F \f$ contracted, beyond
 /// the book), \f$ L \f$ the edges between two trees of \f$ F \f$ by
 /// increasing weight, found in the lists of the edges at the nodes:
 /// \f[
 /// \class{pseudocode}{\begin{array}{r@{\quad}l}
 /// 1 & \textbf{procedure}\ \mathrm{join}() \cr
 /// 2 & \quad \tau( x ) \gets \text{the tree of } F \text{ of } x
 ///     \text{, by a union-find on the edges of } F \cr
 /// 3 & \quad \textbf{foreach}\ [ u , v ] \in L\ \textbf{do}
 ///     \ \textbf{if}\ \mathrm{merge}( \tau( u ) , \tau( v ) )\ \textbf{then}
 ///     \ F \gets F \cup \{ [ u , v ] \}
 /// \end{array}}
 /// \f]
 void join( void );

 const G & f_g;         ///< the graph
 bool f_ready = false;  ///< whether there is
			///< \f$ F \f$
 int f_n = 0;           ///< the bound of the nodes
 /// the copy of the edges, by their keys
 ADS::detail::NativeFlatHashTable< std::uint64_t , Rec > f_E;

 /// the record of the edge of key \f$ k \f$, valid until the next
 /// insertion of an edge
 /// \pre the edge is in the copy
 ADS_LEVEL_TAG Rec & rec( std::uint64_t k ) {
  Rec * const r = f_E.find( k );
  ADS_PRE( r != nullptr );
  return( *r );
  }

 /// the record of the edge of key \f$ k \f$, constant
 /// \pre the edge is in the copy
 ADS_LEVEL_TAG const Rec & rec( std::uint64_t k ) const {
  const Rec * const r = f_E.find( k );
  ADS_PRE( r != nullptr );
  return( *r );
  }

 /// an edge of the copy at a node: its other end, its weight and whether
 /// it is set aside by a batch, so that the scans of `replacement()` and
 /// of `join()` read no table
 struct Inc
 {
  int y;      ///< the other end
  bool held;  ///< set aside
  Weight w;   ///< the weight
  };

 /// the edge \f$ [ a , b ] \f$ in the list of \f$ a \f$
 Inc & inc( int a , int b );

 /// the change of an edge \f$ [ u , v ] \f$ from the weight \f$ w_0 \f$
 /// to \f$ w_1 \f$ (none for an insertion and a deletion) made on the
 /// weights of its pair when the pair has parallel edges, and turned into
 /// the change of the least of them, which the forest sees: whether the
 /// least changes (else nothing is left of it)
 ADS_LEVEL_TAG bool fold( int u , int v , std::optional< Weight > & w0 ,
			  std::optional< Weight > & w1 );

 /// the weights of the pairs with parallel edges, all of them, the least
 /// being that of the copy
 std::unordered_map< std::uint64_t , std::vector< Weight > > f_par;

 /// the change of the edge \f$ [ u , v ] \f$ from \f$ w_0 \f$ to
 /// \f$ w_1 \f$ (none for an insertion and a deletion)
 struct Change
 {
  int u , v;                        ///< the ends
  std::optional< Weight > w0 , w1;  ///< the weights before and after
  };
 std::vector< Change > f_edits;  ///< those of a query

 std::vector< std::vector< Inc > > f_inc;   ///< the edges of the copy
					    ///< at each node
 std::vector< std::vector< int > > f_adjF;  ///< those of the forest
 std::vector< std::uint64_t > f_F;          ///< the edges of \f$ F \f$
 LinkCutTree< Heavy , Heavier > f_lct;       ///< \f$ F \f$, a node per
					    ///< node and per edge
 std::vector< int > f_vid;                  ///< the node of `f_lct`
					    ///< of each node
 std::vector< std::uint64_t > f_edgeOf;     ///< the edge of a node
					    ///< of `f_lct`
 std::vector< int > f_free;                 ///< the nodes of `f_lct`
					    ///< free for the edges
 std::vector< int > f_mark;                 ///< the visits of
					    ///< `replacement()`
 std::vector< int > f_side[ 2 ];            ///< the queues of its two sides
 /// the edges out of \f$ F \f$ by increasing weight
 std::set< std::pair< Weight , std::uint64_t > > f_off;
 /// whether the weights subtract, so that the total is kept as they change
 static constexpr bool SUBTRACT = requires( Weight a , Weight b ) {
  { a - b } -> std::convertible_to< Weight >;
  };
 double f_replAvg = 0;           ///< the mean work of
				 ///< `replacement()`
 double f_steps = 0;             ///< the work of the
				 ///< replacements of now
 NeumaierSum< Weight > f_total;  ///< the total weight of
				 ///< \f$ F \f$, if they do
 std::size_t f_changes = 0;      ///< the changes since the
				 ///< total was summed
 int f_stamp = 0;                ///< the visit of now

 /// the total summed again from \f$ F \f$ after \f$ \mathit{changes} \f$
 /// more, when it drifts (floating weights) and the policy asks it
 void refreshTotal( std::size_t changes );

 /// whether the policy asks the total compensated
 [[nodiscard]] bool compensated( void ) const;

 /// whether the total is that of \f$ F \f$: exactly, or within
 /// \f$ 10^{-9} \f$ times the sum of the absolute weights if floating
 [[nodiscard]] bool totalHolds( void ) const;

 };  // end( class SpanningForestObserver )

/*--------------------------------------------------------------------------*/
/*------------------------- CLASS MaxFlowObserver --------------------------*/
/*--------------------------------------------------------------------------*/

/// the engines of the solves of a `MaxFlowObserver`, objects that the
/// observer keeps: `scratch( net , s , t , how )` gives the value of a
/// maximum flow of `net` from the zero flow, and `warm( net , s , t , how ,
/// v )` that of a maximum flow from the flow that `net` keeps, of value
/// \f$ v \f$ before the capacities changed (a capacity cut below its flow
/// leaving the excess and the deficit that `FlowNetwork::maxFlow()` routes
/// first); each leaves a maximum flow in `net`, whose minimum cut the
/// observer reads. It is the point where a solve by another library plugs
/// in, which runs on a copy of `net` and gives its flow back by
/// `FlowNetwork::assignFlow()` [see `PreflowEngine` of
/// `ADS/interop/lemon/Warm.h` and \ref theory_graph_lemon]
template< class E >
concept FlowEngine = std::default_initializable< E > &&
		     requires( E & x , FlowNetwork & net , int s , int t ,
			       Augment how , long long v )
{
		      {
		       x.scratch( net , s , t , how )
		       } -> std::convertible_to< long long >;
		      {
		       x.warm( net , s , t , how , v )
		       } -> std::convertible_to< long long >;
		      };

/// the engine of ADS, both solves by the augmentations `how` of
/// `FlowNetwork::maxFlow()` [see `MaxFlow.h`]
struct AugmentEngine
{
 /// the value of a maximum flow from the zero flow
 static long long scratch( FlowNetwork & net , int s , int t , Augment how ) {
  return( net.maxFlow( s , t , how ) );
  }
 /// the value of a maximum flow from the flow of `net`, of value \f$ v \f$
 static long long warm( FlowNetwork & net , int s , int t , Augment how ,
			long long v ) {
  return( v + net.maxFlow( s , t , how ) );
  }
 };

/// the maximum flow from \f$ s \f$ to \f$ t \f$ in \f$ g \f$, the weights
/// the capacities, kept up to date, the solves made by the engine `E`, the
/// augmentations of ADS by default
template< Graph G , ReoptPolicy P = RatioPolicy ,
	  FlowEngine E = AugmentEngine >
 requires std::is_integral_v< typename G::Weight >
class MaxFlowObserver : public EventQueue< typename G::Weight , P >
{

/*--------------------------------------------------------------------------*/
 public:
 using Weight = typename G::Weight;  ///< the type of the weights

 /// the flow from \f$ s \f$ to \f$ t \f$ in \f$ g \f$, computed at the
 /// first query; the repairs from the flow there is by `how`, the solves
 /// from scratch by `cold`; a query throws `std::invalid_argument` on a
 /// capacity below 0 or beyond `LLONG_MAX` (an unsigned weight that a
 /// `long long` does not hold), or on parallel arcs whose total is beyond
 /// it, and the next query computes from scratch
 /// \pre \f$ s \f$ and \f$ t \f$ are distinct nodes of \f$ g \f$
 ADS_LEVEL_TAG MaxFlowObserver( const G & g , int s , int t ,
				Augment how = Augment::DINIC ,
				Augment cold = Augment::PUSH_RELABEL );

 /// brings the flow up to date
 ///
 /// In pseudocode (beyond the book), the tests of the events \f$ P \f$
 /// coalesced, each in turn, against the two sides of the certificate of
 /// the network, \f$ S \f$ reached from \f$ s \f$ and \f$ T \f$ reaching
 /// \f$ t \f$ (by Picard and Queyranne, all the minimum cuts lie between
 /// them) [see `FlowNetwork::certified()`]; a capacity cut below the flow
 /// of its edge leaves an excess and a deficit that `maxFlow()` routes
 /// first [see `FlowNetwork::setCapacity()`]:
 /// \f[
 /// \class{pseudocode}{\begin{array}{r@{\quad}l}
 /// 1 & \textbf{procedure}\ \mathrm{solve}() \cr
 /// 2 & \quad \mathit{warm} \gets \textbf{false} \cr
 /// 3 & \quad \textbf{foreach}\ ( u , v ) \text{ from } c \text{ to } c'
 ///     \text{ in } P\ \textbf{do} \cr
 /// 4 & \qquad \textbf{if}\ c' < f( u , v )\ \textbf{then}\ \mathit{warm}
 ///     \gets \textbf{true} \cr
 /// 5 & \qquad \textbf{else if}\ c_f( u , v ) \text{ grows from } 0
 ///     \ \textbf{then} \cr
 /// 6 & \qquad\quad \textbf{if}\ u \in S \textbf{ and } v \in T
 ///     \ \textbf{then}\ \mathit{warm} \gets \textbf{true}\quad
 ///     \triangleright\ s \leadsto u \to v \leadsto t \cr
 /// 7 & \qquad\quad \textbf{else if}\ u \in S\ \textbf{then}\ S \gets
 ///     S \cup \{ x : v \leadsto x \}\ \textbf{else if}\ v \in T
 ///     \ \textbf{then}\ T \gets T \cup \{ x : x \leadsto u \} \cr
 /// 8 & \qquad \text{set the capacity of } ( u , v ) \cr
 /// 9 & \quad \textbf{if}\ \mathit{warm}\ \textbf{then}\ | f | \gets | f |
 ///     + \mathrm{maxFlow}( s , t ) \text{ from } f \text{, and } S
 ///     \text{ and } T \text{ at their next need}
 /// \end{array}}
 /// \f]
 /// With more events than the policy repairs, the network is kept: the
 /// capacities of \f$ P \f$ moved by the numbers of their arcs, the flow
 /// set to zero, and a solve from scratch by `cold` on it, in
 /// \f$ O( k + n + m ) \f$ besides the solve, instead of a network and
 /// a table of its arcs built again from \f$ g \f$, which happens only at
 /// the first query and after `Rebuilt`.
 void solve( void );

 /// the value of the maximum flow
 [[nodiscard]] long long value( void ) {
  solve();
  return( f_value );
  }

 /// the side of \f$ s \f$ of a minimum cut, that of the certificate of
 /// the network [see `FlowNetwork::sourceSide()`]: the nodes reached from
 /// \f$ s \f$ in the residual network after a solve, grown or kept by
 /// the changes certified since
 [[nodiscard]] const std::vector< bool > & minCut( void ) {
  solve();
  return( f_net.sourceSide() );
  }

 /// the network, whose flow is maximum after a query (since 0.2.0)
 [[nodiscard]] const FlowNetwork & network( void ) const { return( f_net ); }

 /// the statistics of a query after \f$ k \f$ more events, for the
 /// policy: the events queued and the edges
 [[nodiscard]] ReoptStats reoptStats( std::size_t k ) const;

/*--------------------------------------------------------------------------*/
 private:
 /// the body of `solve()`, which marks the solution stale if it throws
 ADS_LEVEL_TAG void answer( void );

 using B = EventQueue< Weight , P >;

 /// the key of \f$ ( u , v ) \f$
 static std::uint64_t key( int u , int v ) {
  return( detail::edgeKey( u , v ) );
  }

 /// the network built from \f$ g \f$, and the flow from scratch on it
 void scratch( void );

 /// the capacity \f$ w \f$ as a `long long`
 /// \throw std::invalid_argument if \f$ w < 0 \f$ or \f$ w \f$ is beyond
 ///        `LLONG_MAX`
 static long long capacity( const Weight & w ) {
  if( std::cmp_less( w , 0 ) )
   throw( std::invalid_argument( "MaxFlowObserver: a negative capacity" ) );
  if( std::cmp_greater( w , std::numeric_limits< long long >::max() ) )
   throw(
     std::invalid_argument( "MaxFlowObserver: a capacity beyond LLONG_MAX" ) );
  return( static_cast< long long >( w ) );
  }

 /// the capacity \f$ a + b \f$ of parallel arcs, \f$ a , b \ge 0 \f$
 /// \throw std::invalid_argument if it is beyond `LLONG_MAX`
 static long long total( long long a , long long b ) {
  if( a > std::numeric_limits< long long >::max() - b )
   throw( std::invalid_argument(
     "MaxFlowObserver: parallel capacities beyond LLONG_MAX" ) );
  return( a + b );
  }

 /// the capacity of the cut \f$ ( S , V \setminus S ) \f$ in the graph
 [[nodiscard]] long long cutCapacity( const std::vector< bool > & S ) const;

 const G & f_g;           ///< the graph
 int f_s;                 ///< the source
 int f_t;                 ///< the sink
 Augment f_how;           ///< the way of the repairs
 Augment f_cold;          ///< the way of the solves from scratch
 bool f_ready = false;    ///< whether there is f
 FlowNetwork f_net{ 0 };  ///< the network
 E f_engine;              ///< the engine of the solves
 /// the number of the arc \f$ ( u , v ) \f$ in the network
 ADS::detail::NativeFlatHashTable< std::uint64_t , int > f_arc;
 long long f_value = 0;  ///< \f$ | f | \f$

 };  // end( class MaxFlowObserver )

/*--------------------------------------------------------------------------*/
/*------------------------ CLASS AssignmentObserver ------------------------*/
/*--------------------------------------------------------------------------*/

/// the assignment of least cost of the \f$ k \f$ rows \f$ 0 , \ldots ,
/// k - 1 \f$ of \f$ g \f$ to its \f$ k \f$ columns \f$ k , \ldots ,
/// 2 k - 1 \f$, the weights of the edges between them the costs, kept up
/// to date [see `Assignment.h`]
template< Graph G , ReoptPolicy P = RatioPolicy >
 requires std::is_arithmetic_v< typename G::Weight >
class AssignmentObserver : public EventQueue< typename G::Weight , P >
{

/*--------------------------------------------------------------------------*/
 public:
 using Weight = typename G::Weight;  ///< the type of the weights

 /// the assignment of the \f$ k \f$ rows of \f$ g \f$, computed at the
 /// first query; a pair with no edge is forbidden
 /// \pre \f$ k \ge 0 \f$, the nodes of \f$ g \f$ are
 ///      \f$ 0 , \ldots , 2 k - 1 \f$, each edge between a row and a
 ///      column
 AssignmentObserver( const G & g , int k );

 /// brings the assignment up to date
 ///
 /// In pseudocode (beyond the book), the events \f$ P \f$ coalesced given
 /// to the `Assignment` [see `Assignment::solve()`]:
 /// \f[
 /// \class{pseudocode}{\begin{array}{r@{\quad}l}
 /// 1 & \textbf{procedure}\ \mathrm{solve}() \cr
 /// 2 & \quad \textbf{if}\ \mathrm{Rebuilt}\ \text{came}\ \textbf{then}
 ///     \ \text{every row of } c \text{ again from } g \cr
 /// 3 & \quad \textbf{foreach}\ ( i , k + j ) \text{ from } w \text{ to }
 ///     w' \text{ in } P\ \textbf{do}\ c( i , j ) \gets w' \text{, or }
 ///     \infty \text{ if deleted} \cr
 /// 4 & \quad A.\mathrm{solve}()
 /// \end{array}}
 /// \f]
 void solve( void );

 /// the assignment, up to date
 [[nodiscard]] Assignment< Weight > & assignment( void ) {
  solve();
  return( f_A );
  }

 /// the column, in \f$ [ k , 2 k ) \f$, of the row \f$ i \f$, \f$ -1 \f$ if
 /// none
 /// \pre \f$ i \in [ 0 , k ) \f$
 [[nodiscard]] int partner( int i ) {
  solve();
  const int j = f_A.column( i );
  return( j < 0 ? -1 : f_k + j );
  }

 /// the total cost of the assignment
 [[nodiscard]] Weight total( void ) {
  solve();
  return( f_A.total() );
  }

 /// the recompute policy, one for the observer and the `Assignment`:
 /// its `scratch()` (\f$ \rho \f$ of `setRecomputeRatio()` for a
 /// `RatioPolicy`) weighs the events queued against the \f$ k^2 \f$
 /// costs, and its `abandon()` the rows and the columns that they touch,
 /// in the `Assignment`, which gets it at each `solve()`
 [[nodiscard]] P & policy( void ) { return( this->f_policy ); }
 /// the recompute policy
 [[nodiscard]] const P & policy( void ) const { return( this->f_policy ); }

 /// the statistics of a query after \f$ k \f$ more events, for the
 /// policy: the events queued and the \f$ k^2 \f$ costs
 [[nodiscard]] ReoptStats reoptStats( std::size_t k ) const;

/*--------------------------------------------------------------------------*/
 private:
 /// the body of `solve()`, which marks the solution stale if it throws
 ADS_LEVEL_TAG void answer( void );

 using B = EventQueue< Weight , P >;

 /// every row of the costs again from the graph, after `Rebuilt`
 ADS_COLD_PATH void reload( void );

 const G & f_g;                ///< the graph
 int f_k;                      ///< the rows
 Assignment< Weight , P > f_A;  ///< the assignment

 };  // end( class AssignmentObserver )

/*--------------------------------------------------------------------------*/

}  // end( namespace ADS )

/*--------------------------------------------------------------------------*/
/*-------------------------- IMPLEMENTATION --------------------------------*/
/*--------------------------------------------------------------------------*/

#include "ADS/graph/impl/Reoptimization.tpp"

/*--------------------------------------------------------------------------*/

#endif /* Reoptimization.h included */

/*--------------------------------------------------------------------------*/
/*----------------------- End File Reoptimization.h ------------------------*/
/*--------------------------------------------------------------------------*/
