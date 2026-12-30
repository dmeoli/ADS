/*--------------------------------------------------------------------------*/
/*-------------------------- File Modification.h ---------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * The typed modifications, beyond the book: the vocabulary by which a
 * structure tells the observers attached to it what changed, by small
 * values that carry the old and the new state, and the policies that
 * decide, in the type of the structure, who listens and at what cost (see
 * \ref theory_ADS_modifications).
 *
 * The events are the templates of the namespace `ADS::mod`, each an
 * aggregate with a static mask `effects` (a subset of `effect::grows`,
 * `shrinks`, `up`, `down`) and a static `role`: `Inserted< H , K , V >` and
 * `Erased< H , K , V >` of the item of handle \f$ h \f$, key \f$ k \f$ and
 * value \f$ v \f$ (no value when `V` is `void`), `Changed< A , H , V >` of
 * the attribute `A` of an item from `from` to `to` (`Assigned` and
 * `KeyChanged` for the attributes `Value` and `Key`), `Relocated`,
 * `Permuted`, `BulkInserted`, `BulkErased`, `Shifted< A , D >` (every value
 * of `A` moved by `delta`), `Replaced< A >`, `Cleared` and `Rebuilt` (anything
 * may have changed). A structure declares the events it emits as a type
 * list, `using modifications = mod::list< ... >`.
 *
 * An observer of a structure is any object with an `on( e )` for at least
 * one of its events; the other parts are optional and found at compile
 * time: `on( s )` for a `std::span` of one kind or of the variant of the
 * events, `group_begin()` and `group_end()` around a batch, `prepare( e )`,
 * which may refuse a change, `audit( s )`, `mask()`, a filter of the kinds
 * at run time, `using requires_modifications = mod::list< ... >` and
 * `using depends_on = mod::list< ... >`; an `on()` may return `Keep` to
 * leave. The subject policy is a parameter of the structure: `NoObservers`
 * (no member and no code), `Static< O... >` (references called directly,
 * in the order of the arguments), `Dynamic<>` (observers attached at run
 * time, a slot of erased type each, whose number is given again after a
 * detach, and a union of their masks) and
 * `Both< Static< O... > , Dynamic<> >`, the static ones first. A mutator
 * tests `listened< E >` at compile time and `wants< E >()` at run time
 * before it builds an event, which it sends by `tell( e )` (`live< E >()`,
 * the same test blind to the mutes, and `emit( e )` are kept as synonyms),
 * so that with `NoObservers` it compiles to the code of the plain
 * structure. `batch( s )` opens a group of RAII, nested groups only count,
 * and the outermost one sends the events coalesced into their net effect
 * per handle (by `coalesce_traits`), as one span per observer; `quiet( s )`
 * suspends the events and sends `Rebuilt` at its end
 * (nothing with `no_rebuild`); `as( s , o )` keeps the one observer o from
 * hearing the changes made while it lives, all the others hearing them;
 * `channel( s1 , s2 , ... )` is a batch over several structures, each
 * observer getting its group hooks once; `tell( e , undo )` gives the
 * strong guarantee against an observer that throws, by the undo of the
 * structure and then the inverse events (`Rebuilt` to an observer that
 * cannot hear the inverse), while at `tell( e )` and at the close of
 * a batch the observers after one that throws are told all the same, the
 * one that threw gets `Rebuilt` (or is marked as missed) and the first
 * exception goes on (the destructors of the groups of RAII throw nothing,
 * `close()` is the call that propagates it); each kind has a revision
 * counter. A
 * structure that owns other structures (inner blocks, each named by a tag,
 * a type, and by an index when the tag names an array of blocks) tells
 * their events as
 * `Inner< Tag , E >`, with the role and the effects of `E` and the tags of
 * the path in `concern_of`: the subject policy of an inner structure is
 * `Relay< Out , Tag , P >`, which sends to the outer subject `Out` each event
 * that the outer structure declares and may want, tells the observers of
 * `P` at once (a translation into the events of the outer structure), and
 * is empty when nobody may want them, while the batches of a tree are those
 * of its root, which coalesces the events of each block apart, in the order
 * of the first events of the blocks; `Unwrap` attaches an observer of an
 * inner structure to the outer one, `UnwrapAt` with the index of the block,
 * and `attachAt()` attaches an observer to one block through the root.
 * `Pending` consolidates the events of an observer online, per key, the
 * `Group` of a batch summarizes the effects of its events, on which
 * `EffectsPolicy` decides, and `now()` is the immediate path of the events
 * of the progress of an algorithm. `DynamicTranslator` turns the objects
 * of a hierarchy of classes with a virtual base into events by a table of
 * rules, `Rebuilt` for the objects that no rule classifies. `UndoLog` makes
 * any structure with `apply()` undoable, and `Shadow` checks an incremental
 * observer against one that computes from scratch, and answers the queries
 * of `Capabilities.h` by the meet of those of the two observers (one batch
 * in \f$ k \f$ with `every( k )`).
 *
 * For the observers that search or optimize (since 0.2.0): `validity()`
 * tells from the effects of a batch and the `Sense` of the problem
 * whether a solution stays feasible, a bound of a relaxation stays valid
 * and the value of the incumbent stays a bound, and `shiftedBound()` moves
 * a bound by the changes of the costs; `LabelChanged< Lb , A , V >` is the
 * change of an attribute of all the items of a label, told once and
 * delivered to the observers attached to that label alone
 * (`attachAt< Labelled< Lb > >()`); `RelaxationRelay` sends to an observer
 * that holds a relaxation the changes that loosen it at once and queues
 * the others for its recompute policy; `EventLog` keeps the net events of
 * each batch as a persistent trace, and `Deferred` lets any thread tell an
 * observer that reads the net effect later, through an inbox of many
 * producers and one consumer.
 *
 * An observer that keeps a solution decides between a repair and a
 * computation from scratch by a recompute policy (the concept
 * `ReoptPolicy`, whose `scratch()` is asked before the repair, `abandon()`
 * while it runs and `record()` after it, on counts of elementary
 * operations and never on times, so that it decides the same on every
 * machine), and counts its outcomes by their causes (`Reopt`); the default
 * `RatioPolicy` computes from scratch above \f$ \rho \f$ times the size of
 * net events, abandons a repair whose work exceeds \f$ \alpha \f$ times
 * that of a scratch or that extracts an element more than \f$ \beta \f$
 * times again, and bounds the drift of the floating values by summing them
 * again periodically or by `NeumaierSum`; `CompetitivePolicy` abandons a
 * repair by the rule of ski rental on its work so far, 2 times the work of
 * an oracle at most, \f$ e / ( e - 1 ) \f$ in expectation with a seed, or
 * by a prediction learned from the repairs that ended, and saturates past
 * its threshold the queue of an observer whose computation from scratch
 * reads the graph alone. When an observer models
 * `with_policy` and its policy asks it at the close of a batch, the
 * subject sends it `Rebuilt` instead of the events.
 *
 * Every event is delivered after its change, in a batch and out of one (an
 * erasure finds the item gone), with the state before in the event itself,
 * but by an emitter that declares that it tells an erasure before it
 * (`Timing`); an observer that must read the structure before a change
 * does so in `prepare( e )`. A list may declare which of its kinds commute
 * (`commute_traits`), so that `Pending`, `coalesceByKey()`, the run engine
 * of the batches and the order of `erasures_first` never move an event
 * across one with which it does not commute; a structure may have the net
 * events of its batches sent to every observer the erasures first or the
 * insertions first (`Linearization`), and an observer that keeps a copy of
 * the structure declares itself a `view`, which hears every kind that it
 * has no `on()` for as `Rebuilt`. A structure holds its subject as a
 * `SubjectMember`, whose copy and move have no observers and whose
 * assignment keeps those of the target, told `Rebuilt`.
 *
 * The contracts [see `Contract.h`]: `on()` of `Erased`, `BulkErased`,
 * `Cleared`, `Rebuilt` and `Replaced` is `noexcept` (checked at compile
 * time); an observer neither changes its subject nor attaches or detaches
 * from within `on()`; nobody attaches or detaches while a batch is open;
 * at the level of the audits the subject calls `audit()` of its observers
 * after each event outside a batch and after each batch, and counts the
 * events of each observer. The operations are defined in
 * `Modification.tpp`.
 *
 * \see E. Gamma, R. Helm, R. Johnson, J. Vlissides, Design Patterns:
 *      Elements of Reusable Object-Oriented Software, Addison-Wesley,
 *      1994, ISBN 0-201-63361-2, the pattern Observer
 * \see A. Alexandrescu, Modern C++ Design: Generic Programming and Design
 *      Patterns Applied, Addison-Wesley, 2001, ISBN 0-201-70431-5
 * \see D. Abrahams, Exception-safety in generic components, Generic
 *      Programming, LNCS 1766, 69-79, 2000, doi:10.1007/3-540-39953-4_6
 * \see B. Dezső, A. Jüttner, P. Kovács, LEMON - an open source C++ graph
 *      template library, Electronic Notes in Theoretical Computer Science
 *      264(5), 23-45, 2011, doi:10.1016/j.entcs.2011.06.003
 * \see D. Gregor, A. Lumsdaine, Lifting sequential graph algorithms for
 *      distributed-memory parallel computation, Proceedings of OOPSLA,
 *      423-437, 2005, doi:10.1145/1094811.1094844
 * \see T. A. Davis, Algorithm 1000: SuiteSparse:GraphBLAS: graph algorithms
 *      in the language of sparse linear algebra, ACM Transactions on
 *      Mathematical Software 45(4), 1-25, 2019, doi:10.1145/3322125
 * \see U. A. Acar, G. E. Blelloch, R. Harper, Adaptive functional
 *      programming, Proceedings of POPL, 247-259, 2002,
 *      doi:10.1145/503272.503296
 * \see J. Basch, L. J. Guibas, J. Hershberger, Data structures for mobile
 *      data, Journal of Algorithms 31(1), 1-28, 1999,
 *      doi:10.1006/jagm.1998.0988
 * \see A. Frangioni, A. Manca, A computational study of cost
 *      reoptimization for min-cost flow problems, INFORMS Journal on
 *      Computing 18(1), 61-70, 2006, doi:10.1287/ijoc.1040.0081
 * \see Y. Solodkyy, G. Dos Reis, B. Stroustrup, Open and efficient type
 *      switch for C++, Proceedings of OOPSLA, 963-982, 2012,
 *      doi:10.1145/2384616.2384686
 * \see A. Neumaier, Rundungsfehleranalyse einiger Verfahren zur Summation
 *      endlicher Summen, Zeitschrift für Angewandte Mathematik und Mechanik
 *      54(1), 39-51, 1974, doi:10.1002/zamm.19740540106
 * \see M. Budiu, T. Chajed, F. McSherry, L. Ryzhyk, V. Tannen, DBSP:
 *      automatic incremental view maintenance for rich query languages,
 *      Proceedings of the VLDB Endowment 16(7), 1601-1614, 2023,
 *      doi:10.14778/3587136.3587137
 * \see G. H. Cooper, S. Krishnamurthi, Embedding dynamic dataflow in a
 *      call-by-value language, Proceedings of ESOP, LNCS 3924, 294-308,
 *      2006, doi:10.1007/11693024_20
 * \see M. A. Hammer, K. Y. Phang, M. Hicks, J. S. Foster, Adapton:
 *      composable, demand-driven incremental computation, Proceedings of
 *      PLDI, 156-166, 2014, doi:10.1145/2594291.2594324
 * \see A. R. Karlin, M. S. Manasse, L. Rudolph, D. D. Sleator, Competitive
 *      snoopy caching, Algorithmica 3, 79-119, 1988,
 *      doi:10.1007/BF01762111
 * \see A. R. Karlin, M. S. Manasse, L. A. McGeoch, S. Owicki, Competitive
 *      randomized algorithms for nonuniform problems, Algorithmica 11(6),
 *      542-571, 1994, doi:10.1007/BF01189993
 * \see M. Purohit, Z. Svitkina, R. Kumar, Improving online algorithms via
 *      ML predictions, Advances in Neural Information Processing Systems
 *      31 (NeurIPS), 2018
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

#ifndef __ADS_Modification
 #define __ADS_Modification
/* self-identification: #endif constant */

/*--------------------------------------------------------------------------*/
/*------------------------------ INCLUDES ----------------------------------*/
/*--------------------------------------------------------------------------*/

#include "ADS/Capabilities.h"
#include "ADS/Contract.h"
#include "ADS/Portable.h"
#include "ADS/Runtime.h"
#include "ADS/dictionary/FastHash.h"
#include "ADS/dictionary/FlatHashTable.h"
#include "ADS/dictionary/RandomHashing.h"
#include "ADS/sequence/SmallVector.h"

#include <algorithm>
#include <array>
#include <atomic>
#include <bit>
#include <cmath>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <exception>
#include <functional>
#include <iterator>
#include <memory>
#include <numbers>
#include <optional>
#include <span>
#include <stdexcept>
#include <string_view>
#include <tuple>
#include <typeinfo>
#include <unordered_map>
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
/*------------------------------ THE ANSWERS -------------------------------*/
/*--------------------------------------------------------------------------*/

/// what an `on()` that returns it asks: to stay, or to be detached after
/// the event, with no exception
enum class Keep { Yes , Detach };

/// a change refused by the `prepare()` of an observer, before anything
/// changed
class Refused : public std::runtime_error
{
 public:
 using std::runtime_error::runtime_error;
 };

/// the promise of `quiet( s , no_rebuild )`: nobody needs to know
struct no_rebuild_t
{
 explicit constexpr no_rebuild_t( void ) = default;
 };

/// the promise of `quiet( s , no_rebuild )`
inline constexpr no_rebuild_t no_rebuild{};

/*--------------------------------------------------------------------------*/
/*---------------------------- THE RECOMPUTE POLICY ------------------------*/
/*--------------------------------------------------------------------------*/

/// how a query of an observer brought its solution up to date (the
/// outcomes, \f$ 0 \f$ to \f$ 2 \f$), and why (the causes, which refine
/// the outcome from scratch and the repair)
struct Reopt
{
 static constexpr int SCRATCH = 0;           ///< from scratch
 static constexpr int WARM = 1;              ///< by a repair
 static constexpr int CERTIFIED = 2;         ///< by the certificate
 static constexpr int SCRATCH_BY_SIZE = 3;   ///< from scratch, too many
					     ///< events
 static constexpr int SCRATCH_BY_ABORT = 4;  ///< from scratch, a repair
					     ///< abandoned
 static constexpr int SCRATCH_BY_EVENT = 5;  ///< from scratch, `Rebuilt`,
					     ///< a fatal event or no
					     ///< solution yet
 static constexpr int PARTIAL = 6;           ///< a repair stopped by a
					     ///< budget, the rest queued
 static constexpr int CAUSES = 7;            ///< the number of the causes

 /// the outcome of the cause \f$ c \f$
 [[nodiscard]] static constexpr int outcomeOf( int c ) {
  return( c < SCRATCH_BY_SIZE ? c : ( c == PARTIAL ? WARM : SCRATCH ) );
  }
 };

/// what a recompute policy reads: the work is a count of elementary
/// operations of the observer (nodes, edges, extractions), never a time,
/// so that a policy decides the same on every machine
struct ReoptStats
{
 std::size_t events = 0;  ///< the net events to apply
 /// the union of the effects of the events (all of them, 15, if unknown),
 /// set by the subject at the close of a batch [see `mod::Group`]
 unsigned effects = 15u;
 /// the events with each effect, grows, shrinks, up and down, if known
 std::array< std::size_t , 4 > byEffect{};
 std::size_t size = 0;          ///< the size of the instance
 double work = 0;               ///< the work of the repair so far
 double lastScratch = 0;        ///< the work of a computation from scratch
 std::size_t reinsertions = 0;  ///< the extractions of one element beyond
				///< its first, in the repair
 bool closing = false;          ///< whether asked at the close of a batch,
				///< before the events are queued
 bool running = false;          ///< whether polled while the repair runs
				///< (since 0.2.0)
 };

/// a recompute policy: whether to compute from scratch before a repair,
/// whether to abandon a repair while it runs (polled by the observer with
/// its work \f$ w \f$ so far), and the record of the outcome after it
template< class P >
concept ReoptPolicy =
  requires( P & p , const ReoptStats & s , int outcome , double w )
{
   { p.scratch( s ) } -> std::convertible_to< bool >;
   { p.abandon( s , w ) } -> std::convertible_to< bool >;
   p.record( outcome , w );
   };

/// \cond
namespace detail
{

/// whether the policy `P` declares itself `metered`, i.e., to be polled by
/// an observer at each unit of the work of a repair with the work so far
template< class P >
inline constexpr bool metered = []( void )
{
 if constexpr( requires { P::metered; } )
  return( bool( P::metered ) );
 else
  return( false );
 }();

}  // end( namespace detail )
/// \endcond

/// the default recompute policy: from scratch when the net events exceed
/// \f$ \rho \f$ times the size, a repair abandoned when its work exceeds
/// \f$ \alpha \f$ times that of a computation from scratch or when an
/// element is extracted again more than \f$ \beta \f$ times; the values
/// that are not exact (floating point) summed again after
/// \f$ \mathit{period} \f$ times the size of changes, by the compensated
/// sum of Neumaier when asked
struct RatioPolicy
{
 double rho = 0.25;         ///< the ratio of the events to the size
 double alpha = 0.5;        ///< the ratio of the work to a scratch
 int beta = 0;              ///< the reinsertions of one element, 0 off
 bool early = false;        ///< whether `scratch()` acts at the close of
			    ///< a batch, which then sends `Rebuilt`
 double period = 1;         ///< the changes between two sums, in units
			    ///< of the size, 0 never
 bool compensated = false;  ///< whether the sums are compensated
 bool saturate = false;     ///< whether the queue of an observer whose
			    ///< scratch reads the graph alone stops
			    ///< taking events past the threshold of
			    ///< `scratch()` (since 0.2.0)

 /// whether to compute from scratch: \f$ e > \rho \max( n , 1 ) \f$, with
 /// \f$ e \f$ and \f$ n \f$ the events and the size of \f$ s \f$, and at
 /// the close of a batch only if `early`
 [[nodiscard]] bool scratch( const ReoptStats & s ) const {
  if( s.closing && ! early )
   return( false );
  const std::size_t n = s.size > 1 ? s.size : 1;
  return( double( s.events ) > rho * double( n ) );
  }

 /// whether to abandon the repair after the work \f$ w \f$:
 /// \f$ w > \alpha \f$ times the work of a scratch, or more than
 /// \f$ \beta > 0 \f$ reinsertions of one element
 [[nodiscard]] bool abandon( const ReoptStats & s , double w ) const {
  return( ( w > alpha * s.lastScratch ) ||
	   ( ( beta > 0 ) && ( s.reinsertions > std::size_t( beta ) ) ) );
  }

 /// nothing: this policy keeps no history
 void record( int , double ) const { }

 /// the net events of an instance of size \f$ n \f$ past which the queue
 /// of an observer takes no more of them, with `saturate`: the least
 /// \f$ k \f$ with \f$ k > \rho \max( n , 1 ) \f$, for which `scratch()`
 /// says yes; none (the largest `std::size_t`) without it (since 0.2.0)
 [[nodiscard]] std::size_t saturation( std::size_t n ) const {
  const double t = rho * double( n > 1 ? n : 1 );
  if( ! saturate || ! ( t < 9.0e15 ) )
   return( std::size_t( -1 ) );
  return( std::size_t( t ) + 1 );
  }

 /// whether the values that are not exact are to be summed again after
 /// \f$ c \f$ changes of an instance of size \f$ n \f$:
 /// \f$ c \ge \mathit{period} \max( n , 1 ) \f$
 [[nodiscard]] bool refresh( std::size_t c , std::size_t n ) const {
  const std::size_t m = n > 1 ? n : 1;
  return( ( period > 0 ) && ( double( c ) >= period * double( m ) ) );
  }
 };

/// the competitive recompute policy (since 0.2.0): the rule of ski rental,
/// a repair of unknown work \f$ r \f$ abandoned for a computation from
/// scratch of work \f$ \ell \f$ once its work so far passes a threshold
/// \f$ \theta \f$, in the unit of \f$ \ell \f$, so that a query costs
/// \f$ r \f$ if \f$ r \le \theta \f$ and \f$ \theta + \ell \f$ otherwise,
/// against \f$ \min( r , \ell ) \f$ for an oracle; the threshold is
///
/// - \f$ \alpha \ell \f$, \f$ \alpha = 1 \f$ by default, which costs at
///   most \f$ \max\{ ( 1 + \alpha ) / \alpha , 1 + \alpha \} \f$ times the
///   oracle, 2 at \f$ \alpha = 1 \f$, the least ratio of a deterministic
///   rule (against 3 for \f$ \alpha = 1 / 2 \f$ of `RatioPolicy`);
/// - with a `seed`, \f$ x \ell \f$ with \f$ x \f$ drawn anew at each query
///   from the density \f$ e^x / ( e - 1 ) \f$ on \f$ [ 0 , 1 ] \f$, which
///   costs \f$ e / ( e - 1 ) \approx 1.582 \f$ times the oracle in
///   expectation, against an adversary that does not know the seed;
/// - with a trust \f$ \lambda \in ( 0 , 1 ) \f$, once a repair has ended,
///   from the prediction \f$ y = k \bar{w} \f$ of the repair, \f$ k \f$ the
///   events and \f$ \bar{w} \f$ the mean work per event of the repairs
///   that ended (learned by `record()`, with the weight `decay` on the
///   last one): \f$ \lambda \ell \f$ if \f$ y \ge \ell \f$, \f$ \ell /
///   \lambda \f$ otherwise, which costs at most \f$ ( 1 + \lambda ) /
///   \lambda \f$ times the oracle whatever the prediction, and
///   \f$ ( 1 + \lambda ) + \eta / ( ( 1 - \lambda ) \min( r , \ell ) ) \f$
///   times with the error \f$ \eta = | y - r | \f$ (Purohit, Svitkina and
///   Kumar).
///
/// The policy is `metered`: an observer polls it at each unit of the work
/// of a repair, the damage included, with the work so far (a policy that
/// is not is polled where the fixed thresholds were, with the work at the
/// start). From scratch at once, \f$ \rho \f$, \f$ \beta \f$, `early`,
/// `period` and `compensated` as in `RatioPolicy`, and the queue of an
/// observer whose computation from scratch reads the graph alone stops
/// taking events past the threshold of `scratch()` (`saturate`). The
/// bounds hold up to one unit, and leave out the \f$ O( k ) \f$ of the
/// tests of the \f$ k \f$ events against the certificate, which every
/// policy pays; they are bounds on the worst case, and a repair that a
/// damage beyond \f$ \ell / 2 \f$ dooms costs about \f$ 2 \ell \f$ here
/// against \f$ \lvert A \rvert + \ell \f$ with `RatioPolicy`, which
/// abandons it at the damage.
struct CompetitivePolicy : RatioPolicy
{
 std::uint64_t seed = 0;  ///< the seed of the randomized threshold, 0 the
			  ///< deterministic one
 double lambda = 0;       ///< the trust in the prediction, 0 none
 double decay = 0.25;     ///< the weight of the last repair in the mean
			  ///< work per event

 /// polled at each unit of work [see `detail::metered`]
 static constexpr bool metered = true;

 /// \f$ \alpha = 1 \f$, saturating queues
 CompetitivePolicy( void ) {
  alpha = 1;
  saturate = true;
  }

 /// as `RatioPolicy::scratch()`, the events of the query kept for the
 /// learning
 [[nodiscard]] bool scratch( const ReoptStats & s ) {
  if( ! s.closing )
   f_events = s.events;
  return( RatioPolicy::scratch( s ) );
  }

 /// whether to abandon the repair after the work \f$ w \f$ so far:
 /// \f$ w > \theta \f$, the threshold of the query, or more than
 /// \f$ \beta > 0 \f$ reinsertions of one element
 [[nodiscard]] bool abandon( const ReoptStats & s , double w ) {
  if( ( beta > 0 ) && ( s.reinsertions > std::size_t( beta ) ) )
   return( true );
  return( w > threshold( s ) );
  }

 /// the end of a query of cause \f$ c \f$ and work \f$ w \f$: the work per
 /// event of a repair learned, the threshold drawn again at the next query
 void record( int c , double w ) {
  if( ( c == Reopt::WARM ) && ( f_events > 0 ) ) {
   const double x = w / double( f_events );
   f_perEvent = f_perEvent < 0 ? x : ( 1 - decay ) * f_perEvent + decay * x;
   }
  f_theta = -1;
  f_events = 0;
  }

 /// the threshold \f$ \theta \f$ of the query, drawn at its first poll
 ///
 /// In pseudocode (the ski rental of Karlin et al., beyond the book), the
 /// threshold of a query, \f$ \ell \f$ the work of a scratch:
 /// \f[
 /// \class{pseudocode}{\begin{array}{r@{\quad}l}
 /// 1 & \textbf{function}\ \mathrm{threshold}( k , \ell ) \cr
 /// 2 & \quad \textbf{if}\ \lambda > 0\ \textbf{and}\ \bar{w}\ \text{is
 ///     known}\ \textbf{then} \cr
 /// 3 & \qquad \textbf{if}\ k \bar{w} \ge \ell\ \textbf{then return}
 ///     \ \lambda \ell\ \textbf{else return}\ \ell / \lambda \cr
 /// 4 & \quad \textbf{if}\ \mathit{seed} \ne 0\ \textbf{then}\ u \gets
 ///     \text{a uniform draw in } [ 0 , 1 );\ \textbf{return}\ \ln( 1 + u (
 ///     e - 1 ) ) \ell \cr
 /// 5 & \quad \textbf{return}\ \alpha \ell
 /// \end{array}}
 /// \f]
 [[nodiscard]] double threshold( const ReoptStats & s ) {
  if( f_theta >= 0 )
   return( f_theta );
  const double l = s.lastScratch;
  if( s.events > 0 )
   f_events = s.events;
  if( ( lambda > 0 ) && ( f_perEvent >= 0 ) ) {
   const double y =
     f_perEvent * double( f_events > 0 ? f_events : std::size_t( 1 ) );
   f_theta = y >= l ? lambda * l : l / lambda;
   }
  else if( seed != 0 ) {
   const std::uint64_t r =
     splitmix64( seed + 0x9e3779b97f4a7c15ULL * f_draws++ );
   const double u = double( r >> 11 ) * 0x1.0p-53;
   f_theta = std::log1p( u * ( std::numbers::e - 1 ) ) * l;
   }
  else
   f_theta = alpha * l;
  return( f_theta );
  }

 /// the mean work per event of the repairs that ended, negative if none
 [[nodiscard]] double perEvent( void ) const { return( f_perEvent ); }

 /// the ratio of the events to the size at which a repair is predicted to
 /// cost a scratch of work \f$ \ell \f$ on an instance of size \f$ n \f$,
 /// \f$ \rho^* = \ell / ( n \bar{w} ) \f$, negative if no repair ended
 [[nodiscard]] double learnedRatio( double l , std::size_t n ) const {
  if( f_perEvent <= 0 )
   return( -1 );
  return( l / ( double( n > 1 ? n : 1 ) * f_perEvent ) );
  }

 private:
 double f_theta = -1;        ///< the threshold of the query, -1 to draw
 double f_perEvent = -1;     ///< the mean work per event, -1 unknown
 std::size_t f_events = 0;   ///< the events of the query
 std::uint64_t f_draws = 0;  ///< the thresholds drawn
 };

/// a recompute policy that decides at the close of a batch by the union of
/// the effects of its events [see `mod::Group`], in \f$ O( 1 ) \f$ before
/// any event is read: from scratch (the subject then sends `Rebuilt` in
/// place of the events) when the batch has an effect that is not in
/// `repairs`, the effects that the observer repairs (e.g., `effect::down`
/// for the shortest paths that a decrease of a weight can only shorten),
/// and otherwise, and at every query, as the policy `P`
template< class P = RatioPolicy >
struct EffectsPolicy : P
{
 unsigned repairs = 15u;  ///< the effects repaired, all of them by default

 /// from scratch at the close of a batch with an effect not in `repairs`,
 /// else as `P`
 [[nodiscard]] bool scratch( const ReoptStats & s ) const {
  if( s.closing && ( ( s.effects & ~repairs ) != 0 ) )
   return( true );
  return( bool( P::scratch( s ) ) );
  }
 };

/// a sum of values of `T` that follows additions and subtractions, with
/// the compensation of Neumaier when `T` is floating and it is asked: the
/// error after \f$ k \f$ terms is then of the order of \f$ \varepsilon \f$
/// times the sum of their absolute values, instead of
/// \f$ k \varepsilon \f$ times
///
/// In pseudocode (beyond the book), \f$ s \f$ the sum and \f$ c \f$ the
/// compensation, the value \f$ s + c \f$:
/// \f[
/// \class{pseudocode}{\begin{array}{r@{\quad}l}
/// 1 & \textbf{procedure}\ \mathrm{add}( x ) \cr
/// 2 & \quad t \gets s + x \cr
/// 3 & \quad \textbf{if}\ | s | \ge | x |\ \textbf{then}\ c \gets c + ( ( s
///     - t ) + x )\ \textbf{else}\ c \gets c + ( ( x - t ) + s ) \cr
/// 4 & \quad s \gets t
/// \end{array}}
/// \f]
template< class T >
class NeumaierSum
{
 public:
 /// the sum \f$ 0 \f$, compensated if `compensated`
 explicit NeumaierSum( bool compensated = false ) : f_on( compensated ) { }

 /// adds \f$ x \f$
 void add( const T & x ) {
  if constexpr( std::is_floating_point_v< T > )
   if( f_on ) {
    const T t = f_s + x;
    const T as = f_s < T() ? -f_s : f_s;
    const T ax = x < T() ? -x : x;
    f_c += as >= ax ? ( f_s - t ) + x : ( x - t ) + f_s;
    f_s = t;
    return;
    }
  f_s = f_s + x;
  }

 /// subtracts \f$ x \f$
 void sub( const T & x ) {
  if constexpr( std::is_floating_point_v< T > )
   if( f_on ) {
    add( -x );
    return;
    }
  f_s = f_s - x;
  }

 /// the sum
 [[nodiscard]] T value( void ) const {
  if constexpr( std::is_floating_point_v< T > )
   return( f_s + f_c );
  else
   return( f_s );
  }

 /// the sum set to \f$ x \f$, with no compensation
 void reset( const T & x = T() ) {
  f_s = x;
  f_c = T();
  }

 /// compensated or not from now on
 void compensate( bool on ) { f_on = on; }

 /// whether the sum is compensated
 [[nodiscard]] bool compensated( void ) const { return( f_on ); }

 private:
 T f_s = T();  ///< the sum
 T f_c = T();  ///< the compensation
 bool f_on;    ///< whether compensated

 };  // end( class NeumaierSum )

namespace mod
{

/*--------------------------------------------------------------------------*/
/*------------------------------- THE EFFECTS ------------------------------*/
/*--------------------------------------------------------------------------*/

/// the effects of an event, as bits: a bit not set is a guarantee
struct effect
{
 static constexpr unsigned grows = 1u;    ///< the structure may grow
 static constexpr unsigned shrinks = 2u;  ///< it may shrink
 static constexpr unsigned up = 4u;       ///< a value may increase
 static constexpr unsigned down = 8u;     ///< a value may decrease
 static constexpr unsigned all = 15u;     ///< all of them
 };

/// the sense of an optimization over a structure: the least value or the
/// largest one (since 0.2.0)
enum class Sense { minimize , maximize };

/// the effects that may loosen a problem of the sense \f$ s \f$, i.e., let
/// its optimum improve: `grows`, and `down` when minimizing (`up` when
/// maximizing), the values being those in which the objective does not
/// decrease (costs of the items used, say); after any other change a bound
/// of the optimum from a relaxation stays valid (since 0.2.0)
[[nodiscard]] constexpr unsigned loosening( Sense s ) noexcept
{
 return( effect::grows |
	  ( s == Sense::minimize ? effect::down : effect::up ) );
 }

/// the effects that may tighten a problem of the sense \f$ s \f$, i.e., let
/// its optimum worsen: `shrinks`, and `up` when minimizing (`down` when
/// maximizing); after any other change the value of a feasible solution
/// stays a bound of the optimum (since 0.2.0)
[[nodiscard]] constexpr unsigned tightening( Sense s ) noexcept
{
 return( effect::shrinks |
	  ( s == Sense::minimize ? effect::up : effect::down ) );
 }

/// what of the answer of an observer that optimizes stays true after
/// changes of some effects: a solution stays feasible, the bound of a
/// relaxation (from below when minimizing) stays a bound of the optimum,
/// and the value of the incumbent (from above when minimizing) stays one
/// (since 0.2.0)
struct Validity
{
 bool feasible = true;   ///< the solution stays feasible
 bool bound = true;      ///< the bound of a relaxation stays valid
 bool incumbent = true;  ///< the value of the incumbent stays a bound
 /// whether the two are the same
 bool operator==( const Validity & ) const = default;
 };

/// what stays true after changes of the effects \f$ m \f$ (a union of
/// `effect` bits, e.g., that of a batch, `mod::Group::effects`) of a
/// problem of the sense \f$ s \f$, in \f$ O( 1 ) \f$, so that an observer
/// certifies a whole batch of homogeneous changes before it reads one: a
/// solution stays feasible unless the structure may shrink, the bound of a
/// relaxation stays valid unless \f$ m \f$ meets `loosening( s )`, and the
/// value of the incumbent unless \f$ m \f$ meets `tightening( s )` (since
/// 0.2.0)
[[nodiscard]] constexpr Validity validity( unsigned m , Sense s ) noexcept
{
 return( Validity{ ( m & effect::shrinks ) == 0 , ( m & loosening( s ) ) == 0 ,
		    ( m & tightening( s ) ) == 0 } );
 }

/// the role of an event in the coalescing of a batch
enum class Role {
 Insert ,
 Erase ,
 Change ,
 Relocate ,
 Permute ,
 BulkInsert ,
 BulkErase ,
 Shift ,
 Replace ,
 Clear ,
 Rebuild ,
 Other
 };

/// \cond
namespace detail
{

template< class E >
constexpr Role declared_role( void )
{
 if constexpr( requires { E::role; } )
  return( E::role );
 else
  return( Role::Other );
 }

template< class E >
constexpr unsigned declared_effects( void )
{
 if constexpr( requires { E::effects; } )
  return( unsigned( E::effects ) );
 else
  return( effect::all );
 }

}  // end( namespace detail )
/// \endcond

/// the role of the event `E`, `Role::Other` if it declares none
template< class E >
inline constexpr Role role_of = detail::declared_role< E >();

/// the effects of the event `E`, all of them if it declares none
template< class E >
inline constexpr unsigned effects_of = detail::declared_effects< E >();

/// whether `on()` of the event `E` must not throw: the erasures, the
/// clearing, the rebuilding and the replacement, after which an observer
/// left half updated could not be repaired
template< class E >
inline constexpr bool must_not_throw =
  ( role_of< E > == Role::Erase ) || ( role_of< E > == Role::BulkErase ) ||
  ( role_of< E > == Role::Clear ) || ( role_of< E > == Role::Rebuild ) ||
  ( role_of< E > == Role::Replace );

/*--------------------------------------------------------------------------*/
/*------------------------- THE ATTRIBUTES AND LISTS -----------------------*/
/*--------------------------------------------------------------------------*/

struct Value
{ };  ///< the attribute of the value of an item
struct Key
{ };  ///< the attribute of a key that orders the items
struct Cost
{ };  ///< the cost of an arc
struct Upper
{ };  ///< the upper bound of an arc
struct Lower
{ };  ///< the lower bound of an arc
struct Supply
{ };  ///< the supply of a node
struct Parent
{ };  ///< the parent of a node in a forest, -1 at a root

/// how two changes of one attribute of one item compose in a batch: the
/// last value (`last`), the least or the largest of the two (`min`,
/// `max`), or the sum of the differences (`sum`)
namespace reduce
{
struct last
{ };  ///< the value after the second change
struct min
{ };  ///< the least of the two values after
struct max
{ };  ///< the largest of the two values after
struct sum
{ };  ///< the first value after plus the second difference
}  // end( namespace reduce )

/// the reduction of the attribute `A`: `A::reduction` if it has one,
/// `reduce::last` otherwise
template< class A >
struct reduction_of
{
 using type = reduce::last;  ///< the reduction
 };

/// the reduction of an attribute that declares one
template< class A >
 requires requires { typename A::reduction; }
struct reduction_of< A >
{
 using type = typename A::reduction;  ///< the reduction
 };

/// a list of types, the events of a structure
template< class... E >
struct list
{
 static constexpr std::size_t size = sizeof...( E );  ///< their number
 // the masks of the kinds are words of 64 bits, one bit a kind
 static_assert( size <= 64 , "a list of at most 64 events" );
 };

/// \cond
namespace detail
{

template< class E , class L >
struct index_in;

template< class E , class... T >
struct index_in< E , list< T... > >
{
 static constexpr std::size_t value = [] {
  constexpr bool same[] = { std::is_same_v< E , T >... , false };
  std::size_t i = 0;
  while( ( i < sizeof...( T ) ) && ! same[ i ] )
   ++i;
  return( i );
  }();
 };

template< class L >
struct variant_of;

template< class... T >
struct variant_of< list< T... > >
{
 using type = std::variant< T... >;
 };

}  // end( namespace detail )
/// \endcond

/// the position of `E` in the list `L`, its size if absent
template< class E , class L >
inline constexpr std::size_t index_v = detail::index_in< E , L >::value;

/// whether `E` is in the list `L`
template< class E , class L >
inline constexpr bool contains_v = index_v< E , L > < L::size;

/// the variant of the events of the list `L`, the type of a buffer
template< class L >
using variant_t = typename detail::variant_of< L >::type;

/*--------------------------------------------------------------------------*/
/*------------------------------- THE EVENTS -------------------------------*/
/*--------------------------------------------------------------------------*/

/// the item of handle \f$ h \f$, key \f$ k \f$ and value \f$ v \f$ inserted
template< class H , class K , class V = void >
struct Inserted
{
 static constexpr unsigned effects = effect::grows;  ///< it grows
 static constexpr Role role = Role::Insert;          ///< an insertion
 using handle_type = H;                              ///< the handle
 using key_type = K;                                 ///< the key
 using value_type = V;                               ///< the value
 H h;                                                ///< the handle
 K key;                                              ///< the key
 V value;                                            ///< the value
 /// whether the two events are the same
 bool operator==( const Inserted & ) const = default;
 };

/// the item of handle \f$ h \f$ and key \f$ k \f$ inserted, with no value
template< class H , class K >
struct Inserted< H , K , void >
{
 static constexpr unsigned effects = effect::grows;  ///< it grows
 static constexpr Role role = Role::Insert;          ///< an insertion
 using handle_type = H;                              ///< the handle
 using key_type = K;                                 ///< the key
 using value_type = void;                            ///< no value
 H h;                                                ///< the handle
 K key;                                              ///< the key
 /// whether the two events are the same
 bool operator==( const Inserted & ) const = default;
 };

/// the item of handle \f$ h \f$, key \f$ k \f$ and value \f$ v \f$ erased,
/// told after the removal, as every event is told after its change
template< class H , class K , class V = void >
struct Erased
{
 static constexpr unsigned effects = effect::shrinks;  ///< it shrinks
 static constexpr Role role = Role::Erase;             ///< an erasure
 using handle_type = H;                                ///< the handle
 using key_type = K;                                   ///< the key
 using value_type = V;                                 ///< the value
 H h;                                                  ///< the handle
 K key;                                                ///< the key
 V value;                                              ///< the value
 /// whether the two events are the same
 bool operator==( const Erased & ) const = default;
 };

/// the item of handle \f$ h \f$ and key \f$ k \f$ erased, with no value
template< class H , class K >
struct Erased< H , K , void >
{
 static constexpr unsigned effects = effect::shrinks;  ///< it shrinks
 static constexpr Role role = Role::Erase;             ///< an erasure
 using handle_type = H;                                ///< the handle
 using key_type = K;                                   ///< the key
 using value_type = void;                              ///< no value
 H h;                                                  ///< the handle
 K key;                                                ///< the key
 /// whether the two events are the same
 bool operator==( const Erased & ) const = default;
 };

/// the attribute `A` of the item of handle \f$ h \f$ changed from `from`
/// to `to`, in the directions `Dir` (both by default; `Raised` and
/// `Lowered` are the changes with one direction, whose static `effects`
/// is that direction, so that a list may tell them apart at compile time)
/// \pre `Dir` is `effect::up`, `effect::down` or both, and the direction of
///      the change is in `Dir`
template< class A , class H , class V ,
	  unsigned Dir = effect::up | effect::down >
struct Changed
{
 static_assert( ( Dir != 0 ) &&
		  ( ( Dir & ~( effect::up | effect::down ) ) == 0 ) ,
		"ADS: the directions of a change are up, down or both" );
 static constexpr unsigned effects = Dir;    ///< its directions
 static constexpr Role role = Role::Change;  ///< a change
 using attribute = A;                        ///< the attribute
 using handle_type = H;                      ///< the handle
 using value_type = V;                       ///< the value
 H h;                                        ///< the handle
 V from;                                     ///< the value before
 V to;                                       ///< the value after
 /// `effect::up` or `effect::down` by the order of `from` and `to`, 0 if
 /// they are equivalent, `Dir` if `V` has no order
 [[nodiscard]] constexpr unsigned direction( void ) const {
  if constexpr( std::totally_ordered< V > )
   return( to < from ? effect::down : from < to ? effect::up : 0u );
  else
   return( effects );
  }
 /// whether the two events are the same
 bool operator==( const Changed & ) const = default;
 };

/// the value of an item changed
template< class H , class V >
using Assigned = Changed< Value , H , V >;

/// the key of an item changed
template< class H , class K >
using KeyChanged = Changed< Key , H , K >;

/// the attribute that the key of the items of handle `H` is, i.e., the
/// attribute of the changes that the coalescing composes with the key of an
/// insertion or of an erasure of such an item: `Key` by default; a
/// structure whose items carry another attribute as their key specializes
/// it for its handle, as `Arc` does with `Cost`
template< class H >
struct key_attribute
{
 using type = Key;  ///< the attribute
 };

/// the attribute of the key of the items of handle `H`
template< class H >
using key_attribute_t = typename key_attribute< H >::type;

/// the arc \f$ ( u , v ) \f$ of a graph (`S` the type of its nodes), the
/// handle of the events of an arc, whose key is its cost: the insertion
/// `Inserted< Arc< S > , C >` with the cost, the erasure
/// `Erased< Arc< S > , C >`, the change `Changed< Cost , Arc< S > , C >`
/// and its directed forms `Raised` and `Lowered` [see `Observable.h`]
template< class S = int >
struct Arc
{
 S u;  ///< the tail
 S v;  ///< the head
 /// whether the two arcs are the same
 bool operator==( const Arc & ) const = default;
 };

/// the key of an arc is its cost
template< class S >
struct key_attribute< Arc< S > >
{
 using type = Cost;  ///< the attribute
 };

/// the attribute `A` of an item raised, from `from` to a larger `to`
template< class A , class H , class V >
using Raised = Changed< A , H , V , effect::up >;

/// the attribute `A` of an item lowered, from `from` to a smaller `to`
template< class A , class H , class V >
using Lowered = Changed< A , H , V , effect::down >;

/// the item of handle `from` moved to the handle `to`, for the structures
/// whose handles are not stable
template< class H >
struct Relocated
{
 static constexpr unsigned effects = 0u;       ///< no value changes
 static constexpr Role role = Role::Relocate;  ///< a relocation
 using handle_type = H;                        ///< the handle
 H from;                                       ///< the handle before
 H to;                                         ///< the handle after
 /// whether the two events are the same
 bool operator==( const Relocated & ) const = default;
 };

/// the items permuted: the handle before of each handle after
template< class H >
struct Permuted
{
 static constexpr unsigned effects = 0u;      ///< no value changes
 static constexpr Role role = Role::Permute;  ///< a permutation
 std::span< const H > old_of_new;             ///< the old handle of each
 };

/// the items of the handles `hs` inserted by one bulk operation
template< class H >
struct BulkInserted
{
 static constexpr unsigned effects = effect::grows;  ///< it grows
 static constexpr Role role = Role::BulkInsert;      ///< a bulk insertion
 std::span< const H > hs;                            ///< the handles
 };

/// the items of the handles `hs` erased by one bulk operation
template< class H >
struct BulkErased
{
 static constexpr unsigned effects = effect::shrinks;  ///< it shrinks
 static constexpr Role role = Role::BulkErase;         ///< a bulk erasure
 std::span< const H > hs;                              ///< the handles
 };

/// every value of the attribute `A` moved by `delta`
template< class A , class D >
struct Shifted
{
 static constexpr unsigned effects = effect::up | effect::down;  ///< both
 static constexpr Role role = Role::Shift;  ///< a shift of all
 using attribute = A;                       ///< the attribute
 D delta;                                   ///< the move
 /// `effect::up` or `effect::down` by the sign of `delta`
 [[nodiscard]] constexpr unsigned direction( void ) const {
  return( D() < delta ? effect::up : delta < D() ? effect::down : 0u );
  }
 /// whether the two events are the same
 bool operator==( const Shifted & ) const = default;
 };

/// every value of the attribute `A` replaced
template< class A >
struct Replaced
{
 static constexpr unsigned effects = effect::all;  ///< anything
 static constexpr Role role = Role::Replace;       ///< a replacement
 using attribute = A;                              ///< the attribute
 /// whether the two events are the same
 bool operator==( const Replaced & ) const = default;
 };

/// the structure emptied
struct Cleared
{
 static constexpr unsigned effects = effect::all;  ///< anything
 static constexpr Role role = Role::Clear;         ///< a clearing
 /// whether the two events are the same
 bool operator==( const Cleared & ) const = default;
 };

/// anything may have changed: forget and recompute
struct Rebuilt
{
 static constexpr unsigned effects = effect::all;  ///< anything
 static constexpr Role role = Role::Rebuild;       ///< a rebuilding
 /// whether the two events are the same
 bool operator==( const Rebuilt & ) const = default;
 };

/*--------------------------------------------------------------------------*/
/*------------------------------ THE INVERSES ------------------------------*/
/*--------------------------------------------------------------------------*/

/// the erasure that undoes an insertion
template< class H , class K , class V >
[[nodiscard]] constexpr Erased< H , K , V >
inverse( const Inserted< H , K , V > & e )
{
 if constexpr( std::is_void_v< V > )
  return( Erased< H , K , V >{ e.h , e.key } );
 else
  return( Erased< H , K , V >{ e.h , e.key , e.value } );
 }

/// the insertion that undoes an erasure
template< class H , class K , class V >
[[nodiscard]] constexpr Inserted< H , K , V >
inverse( const Erased< H , K , V > & e )
{
 if constexpr( std::is_void_v< V > )
  return( Inserted< H , K , V >{ e.h , e.key } );
 else
  return( Inserted< H , K , V >{ e.h , e.key , e.value } );
 }

/// the change back, in the opposite direction (`Lowered` for `Raised`)
template< class A , class H , class V , unsigned D >
[[nodiscard]] constexpr auto inverse( const Changed< A , H , V , D > & e )
{
 constexpr unsigned R = ( ( D & effect::up ) != 0 ? effect::down : 0u ) |
			( ( D & effect::down ) != 0 ? effect::up : 0u );
 return( Changed< A , H , V , R >{ e.h , e.to , e.from } );
 }

/// the move back
template< class H >
[[nodiscard]] constexpr Relocated< H > inverse( const Relocated< H > & e )
{
 return( Relocated< H >{ e.to , e.from } );
 }

/// the shift back: \f$ -\delta \f$, for a signed integer \f$ D \f$ by the
/// negation in its unsigned type, so that the least delta, whose opposite
/// \f$ D \f$ cannot hold, is its own inverse modulo \f$ 2^w \f$ (as the
/// shift of the keys by it is) instead of an overflow
template< class A , class D >
[[nodiscard]] constexpr Shifted< A , D > inverse( const Shifted< A , D > & e )
{
 if constexpr( std::is_integral_v< D > && std::is_signed_v< D > ) {
  using U = std::make_unsigned_t< D >;
  return( Shifted< A , D >{ D( U( 0 ) - U( e.delta ) ) } );
  }
 else
  return( Shifted< A , D >{ D() - e.delta } );
 }

/// an event that has an inverse
template< class E >
concept invertible = requires( const E & e )
{ inverse( e ); };

/*--------------------------------------------------------------------------*/
/*------------------------------- THE BLOCKS -------------------------------*/
/*--------------------------------------------------------------------------*/

/// \cond
namespace detail
{

template< class T >
constexpr bool declared_indexed( void )
{
 if constexpr( requires { T::indexed; } )
  return( bool( T::indexed ) );
 else
  return( false );
 }

}  // end( namespace detail )
/// \endcond

/// whether the tag `T` of an inner block names an array of inner blocks,
/// told apart by an index at run time: `T::indexed` is true
template< class T >
inline constexpr bool indexed_v = detail::declared_indexed< T >();

/// an event whose direction is known at run time: `direction()` gives the
/// subset of `effect::up | effect::down` that it has (e.g., that of a change
/// by the order of its two values), always a subset of its static `effects`
template< class E >
concept directed = requires( const E & x )
{
 { x.direction() } -> std::convertible_to< unsigned >;
 };

/// the effects of the event \f$ e \f$: its direction, when it has one,
/// its static mask `effects_of< E >` otherwise; the direction is checked to
/// be a subset of the static mask at the level of the audits
template< class E >
ADS_LEVEL_TAG [[nodiscard]] constexpr unsigned effects( const E & e )
{
 if constexpr( directed< E > ) {
  const unsigned d = unsigned( e.direction() );
  ADS_AUDIT( ( d & ~effects_of< E > ) == 0 );
  return( d );
  }
 else
  return( effects_of< E > );
 }

/// \cond
namespace detail
{

/// an event with a direction [see `mod::directed`]
template< class E >
concept directed = mod::directed< E >;

/// the index of an inner block whose tag names no array: none
struct NoIndex
{
 bool operator==( const NoIndex & ) const = default;
 };

/// the index of an inner block of the tag T
template< class T >
using index_of = std::conditional_t< indexed_v< T > , std::size_t , NoIndex >;

}  // end( namespace detail )
/// \endcond

/// the event `E` of the inner block of tag `Tag` (and of index `at` among
/// the blocks of that tag, when `Tag` names an array), as the outer
/// structure tells it: its role, its effects and its direction are those
/// of `E`, and an inner block of an inner block gives
/// `Inner< T1 , Inner< T2 , E > >`
template< class Tag , class E >
struct Inner
{
 static constexpr unsigned effects = effects_of< E >;  ///< those of `E`
 static constexpr Role role = role_of< E >;            ///< that of `E`
 using tag = Tag;                                      ///< the block
 using event = E;                                      ///< the event
 E e;                                                  ///< the event
 /// the index of the block, an empty member unless `Tag` names an array
 ADS_NO_UNIQUE_ADDRESS detail::index_of< Tag > at{};
 /// the direction of `E`
 [[nodiscard]] constexpr unsigned direction( void ) const
  requires detail::directed< E >
 {
  return( e.direction() );
  }
 /// whether the two events are the same
 bool operator==( const Inner & ) const = default;
 };

/// \cond
namespace detail
{

template< class E >
struct isInner : std::false_type
{ };

template< class T , class E >
struct isInner< Inner< T , E > > : std::true_type
{ };

template< class T , class L >
struct prepend;

template< class T , class... P >
struct prepend< T , list< P... > >
{
 using type = list< T , P... >;
 };

template< class E >
struct concern
{
 using type = list<>;
 };

template< class T , class E >
struct concern< Inner< T , E > >
{
 using type = typename prepend< T , typename concern< E >::type >::type;
 };

template< class E >
struct origin
{
 using type = E;
 };

template< class T , class E >
struct origin< Inner< T , E > > : origin< E >
{ };

}  // end( namespace detail )
/// \endcond

/// whether `E` is the event of an inner block
template< class E >
inline constexpr bool inner_v = detail::isInner< E >::value;

/// the concern of the event `E`: the list of the tags of the blocks from
/// the structure that tells it to the block where it happened, empty for an
/// event of the structure itself
template< class E >
using concern_of = typename detail::concern< E >::type;

/// the event where `E` happened, `E` itself for an event of the structure
template< class E >
using origin_t = typename detail::origin< E >::type;

/// the event of \f$ e \f$ where it happened
template< class E >
[[nodiscard]] constexpr const origin_t< E > & origin( const E & e )
{
 if constexpr( inner_v< E > )
  return( origin( e.e ) );
 else
  return( e );
 }

/// the inverse of the event of an inner block, in the same block
template< class T , class E >
 requires invertible< E >
[[nodiscard]] constexpr auto inverse( const Inner< T , E > & x )
{
 using I = decltype( inverse( x.e ) );
 return( Inner< T , I >{ inverse( x.e ) , x.at } );
 }

/// the tag of the items that share a label of the kind `Lb` (the operator
/// of the transitions of a planning task, the class of a set of arcs), as
/// an array of inner blocks, one per label, numbered by the label: an
/// observer attached to a label by `attachAt< Labelled< Lb > >( l , o )`
/// receives the events of that label alone, found by one probe, and one
/// attached to the structure receives them all (since 0.2.0)
template< class Lb >
struct Labelled
{
 static constexpr bool indexed = true;  ///< one block per label
 using label = Lb;                      ///< the kind of the labels
 };

/// the attribute `A` of every item of the label \f$ l \f$, of the kind
/// `Lb`, changed from `from` to `to`, told once for all of them instead of
/// once per item: the change of the label \f$ l \f$ as its inner block
/// tells it, the label both the handle of the change and the index of the
/// block; the directions `Dir` as in `Changed`, its role, effects and
/// coalescing those of a change of the handle \f$ l \f$ (since 0.2.0)
template< class Lb , class A , class V ,
	  unsigned Dir = effect::up | effect::down >
using LabelChanged =
  Inner< Labelled< Lb > , Changed< A , std::size_t , V , Dir > >;

/// the `Rebuilt` of the items of the labels of the kind `Lb`, which a list
/// with `LabelChanged` and `Rebuilt` declares, so that an observer of a
/// label hears the `Rebuilt` of the structure (since 0.2.0)
template< class Lb >
using LabelRebuilt = Inner< Labelled< Lb > , Rebuilt >;

/// the change of the attribute `A` of the items of the label \f$ l \f$ of
/// the kind `Lb` from \f$ a \f$ to \f$ b \f$, in the directions `Dir`
/// (since 0.2.0)
template< class Lb , class A , unsigned Dir = effect::up | effect::down ,
	  class V >
[[nodiscard]] constexpr LabelChanged< Lb , A , V , Dir >
labelChanged( std::size_t l , V a , V b )
{
 return( LabelChanged< Lb , A , V , Dir >{
   Changed< A , std::size_t , V , Dir >{ l , std::move( a ) ,
					 std::move( b ) } ,
   l } );
 }

/// \cond
namespace detail
{

/// what an event with no inverse gives in its place at a rollback: none
/// of the lists has it, so that an observer already told of the event is
/// marked as missed, and gets `Rebuilt` [see `Subject::emit()`]
struct NoInverse
{ };

/// the inverse of \f$ e \f$, `NoInverse` if it has none
template< class E >
[[nodiscard]] constexpr auto inverseOf( const E & e )
{
 if constexpr( invertible< E > )
  return( inverse( e ) );
 else
  return( NoInverse() );
 }

}  // end( namespace detail )
/// \endcond

/// the event `E` that a translator derives from the event `S` of a block,
/// with its provenance: `S` is the event of the block as the outer
/// structure tells it (`Inner< Tag , X >`, with the index of the block),
/// carried in `from`, so that an observer that receives both the source and
/// the derived event can drop one of them; the role, the effects and the
/// direction are those of `E`
template< class E , class S >
struct Derived
{
 static constexpr unsigned effects = effects_of< E >;  ///< those of `E`
 static constexpr Role role = role_of< E >;            ///< that of `E`
 using event = E;                                      ///< the event
 using source = S;                                     ///< its source
 E e;                                                  ///< the event
 S from;                                               ///< its source
 /// the direction of `E`
 [[nodiscard]] constexpr unsigned direction( void ) const
  requires detail::directed< E >
 {
  return( e.direction() );
  }
 /// whether the two events are the same
 bool operator==( const Derived & ) const = default;
 };

/// the provenance of the derived event `D`: the concern of its source
template< class D >
using provenance_t = concern_of< typename D::source >;

/// the event \f$ e \f$ derived from the event \f$ x \f$ of the block of tag
/// `Tag` and index \f$ \mathit{at} \f$ (0 if the tag names no array)
template< class Tag , class X , class E >
[[nodiscard]] constexpr Derived< E , Inner< Tag , X > >
derive( const X & x , const E & e , [[maybe_unused]] std::size_t at = 0 )
{
 Inner< Tag , X > s{ x };
 if constexpr( indexed_v< Tag > )
  s.at = at;
 return( Derived< E , Inner< Tag , X > >{ e , s } );
 }

/// \cond
namespace detail
{

template< class... L >
struct concat;

template<>
struct concat<>
{
 using type = list<>;
 };

template< class... A >
struct concat< list< A... > >
{
 using type = list< A... >;
 };

template< class... A , class... B , class... R >
struct concat< list< A... > , list< B... > , R... >
    : concat< list< A... , B... > , R... >
{ };

template< class T , class L >
struct inner_list;

template< class T , class... E >
struct inner_list< T , list< E... > >
{
 using type = list< Inner< T , E >... >;
 };

}  // end( namespace detail )
/// \endcond

/// the lists `L...` one after the other
template< class... L >
using concat_t = typename detail::concat< L... >::type;

/// the events of the list `L` of an inner block of tag `T`, as the outer
/// structure declares them: `Inner< T , E >` for each `E` of `L`
template< class T , class L >
using inner_t = typename detail::inner_list< T , L >::type;

/// \cond
namespace detail
{

/// whether the list L has events of inner blocks
template< class L >
struct nested;

template< class... E >
struct nested< list< E... > >
{
 static constexpr bool value = ( inner_v< E > || ... );
 };

/// the tags of the events of inner blocks of L, each once, in their order
template< class L , class T = list<> >
struct tags;

template< class... T >
struct tags< list<> , list< T... > >
{
 using type = list< T... >;
 };

template< class E , class... R , class... T >
struct tags< list< E , R... > , list< T... > >
{
 using type = typename tags< list< R... > , list< T... > >::type;
 };

template< class G , class E , class... R , class... T >
struct tags< list< Inner< G , E > , R... > , list< T... > >
{
 using type =
   typename tags< list< R... > ,
		  std::conditional_t< contains_v< G , list< T... > > ,
				      list< T... > ,
				      list< T... , G > > >::type;
 };

/// the events E of the events Inner< G , E > of L, in their order: the
/// list of the block G as the outer structure declares it
template< class G , class L , class B = list<> >
struct block;

template< class G , class... B >
struct block< G , list<> , list< B... > >
{
 using type = list< B... >;
 };

template< class G , class E , class... R , class... B >
struct block< G , list< E , R... > , list< B... > >
{
 using type = typename block< G , list< R... > , list< B... > >::type;
 };

template< class G , class E , class... R , class... B >
struct block< G , list< Inner< G , E > , R... > , list< B... > >
{
 using type = typename block< G , list< R... > , list< B... , E > >::type;
 };

}  // end( namespace detail )
/// \endcond

/*--------------------------------------------------------------------------*/
/*------------------------------- THE GROUPS -------------------------------*/
/*--------------------------------------------------------------------------*/

/// what a batch tells `group_begin()`: the versions of the subject before
/// and after it, and the number of its events after the coalescing
struct Group
{
 std::uint64_t from = 0;  ///< the version before the batch
 std::uint64_t to = 0;    ///< the version after it
 std::size_t size = 0;    ///< its events
 /// the union of the effects of its events, each by its direction when it
 /// has one (`effect::up` or `down`), by its static mask otherwise
 unsigned effects = 0;
 /// the events with each effect: `grows`, `shrinks`, `up` and `down`
 std::array< std::size_t , 4 > byEffect{};
 };

/// the counts of an observer kept by the subject at the level of the audits
struct Counts
{
 std::uint64_t events = 0;    ///< the events received
 std::uint64_t groups = 0;    ///< the batches received
 std::uint64_t rebuilds = 0;  ///< the `Rebuilt` received
 };

/*--------------------------------------------------------------------------*/
/*------------------------------ THE OBSERVERS -----------------------------*/
/*--------------------------------------------------------------------------*/

/// an observer of the event `E`
template< class O , class E >
concept observes = requires( O & o , const E & e )
{ o.on( e ); };

/// an observer of the spans of `E`, an event or the variant of the events
template< class O , class E >
concept observes_span =
  requires( O & o , std::span< const E > s )
{ o.on( s ); };

/// an observer told of the start and of the end of each batch
template< class O >
concept groups = requires( O & o , const Group & g )
{
 o.group_begin( g );
 o.group_end();
 } || requires( O & o )
{
 o.group_begin();
 o.group_end();
 };

/// an observer that may refuse the change `E` before it is made
template< class O , class E >
concept refuses = requires( const O & o , const E & e )
{
 { o.prepare( e ) } -> std::same_as< bool >;
 };

/// an observer that can check itself against the structure \f$ s \f$
template< class O , class S >
concept auditable = requires( const O & o , const S & s )
{
 { o.audit( s ) } -> std::convertible_to< bool >;
 };

/// an observer that queues the events and works at its next query
template< class O >
concept lazy = requires( O & o )
{ o.flush(); };

/// an observer that reports counts of its own
template< class O >
concept counted = requires( const O & o )
{ o.counts(); };

/// an observer with a recompute policy [see `ReoptPolicy`], and the
/// statistics of a query after \f$ k \f$ more events: at the close of a
/// batch the subject asks its `scratch()`, and sends `Rebuilt` instead of
/// the events when it answers yes
template< class O >
concept with_policy = requires( O & o , std::size_t k )
{
 { o.policy() } -> ReoptPolicy;
 { o.reoptStats( k ) } -> std::convertible_to< ReoptStats >;
 };

/// an observer that takes the events of a batch in the order of the
/// batch-dynamic algorithms, `static constexpr bool erasures_first = true`:
/// within each run of events of items (between two global events) the
/// erasures first, then the changes, then the insertions
template< class O >
concept erasing_first =
  requires { O::erasures_first; } && bool( O::erasures_first );

/// an observer that keeps a view of its structure, `static constexpr bool
/// view = true`: it hears every kind of the structure that changes it
/// (with effects), by its own `on()` or, for a kind that it has no `on()`
/// for, by its `on( Rebuilt )`, which it then receives in place of the
/// event (a map at compile time, with no cost at run time); a kind that it
/// names in `ignores_modifications`, a `list`, it does not hear at all,
/// and a view with no `on( Rebuilt )` that misses a kind does not compile
template< class O >
concept view = requires { O::view; } && bool( O::view );

/// \cond
namespace detail
{

/// whether the observer `O` ignores the kind `E` on purpose, by its list
/// `ignores_modifications`
template< class O , class E >
constexpr bool ignores( void )
{
 if constexpr( requires { typename O::ignores_modifications; } )
  return( contains_v< E , typename O::ignores_modifications > );
 else
  return( false );
 }

/// whether `T` is a span, the events of a batch, not an event
template< class T >
inline constexpr bool is_span = false;

template< class T , std::size_t N >
inline constexpr bool is_span< std::span< T , N > > = true;

/// whether the view `O` hears `E` by its `on( Rebuilt )` [see `view`]: an
/// event, not the span of a batch, which it hears one by one
template< class O , class E >
concept rebuilt_for =
  view< O > && ( ! is_span< E > ) && ( ! observes< O , E > ) &&
  ( ! std::is_same_v< E , Rebuilt > ) && ( effects_of< E > != 0 ) &&
  ( ! ignores< O , E >() ) && observes< O , Rebuilt >;

}  // end( namespace detail )
/// \endcond

/// when a structure tells the erasure of an item outside a batch: after
/// the item is gone (`After`, the rule of ADS and the default), or before
/// it leaves (`Before`, an emitter over a library whose notifiers tell an
/// erasure before it, e.g., those of abLEMON); a structure that tells
/// before declares `static constexpr mod::Timing erasure_timing =
/// mod::Timing::Before`, and an observer that reads the structure in its
/// `on()` of an erasure declares the time that it assumes by `static
/// constexpr mod::Timing reads_erasures`, which must be that of the
/// structure (a check at compile time, when it is attached); in a batch
/// every event is told after its change
enum class Timing {
 After ,  ///< the item gone
 Before  ///< the item still there
 };

/// \cond
namespace detail
{

/// when the structure `S` tells an erasure [see `Timing`]
template< class S >
constexpr Timing erasure_timing_of( void )
{
 if constexpr( requires { S::erasure_timing; } )
  return( Timing( S::erasure_timing ) );
 else
  return( Timing::After );
 }

/// the check that the observer `O`, if it reads the structure `S` at an
/// erasure, assumes the time at which `S` tells it
template< class S , class O >
constexpr void checkTiming( void )
{
 if constexpr( ! std::is_void_v< S > && requires { O::reads_erasures; } )
  static_assert( Timing( O::reads_erasures ) == erasure_timing_of< S >() ,
		 "ADS: the observer reads the structure at an erasure at "
		 "another time than the structure tells it [see Timing]" );
 }

}  // end( namespace detail )
/// \endcond

/// the order in which a structure has the net events of a batch sent to
/// every observer, within each run of events of items (between two global
/// events): that of the first event of each (the default), the erasures
/// first, then the changes, then the insertions (`ErasuresFirst`, a valid
/// history whenever the states that the structure allows are closed under
/// subsets, e.g., a forest, a matching), or the insertions first, then
/// the changes, then the erasures (`InsertionsFirst`, whenever they are
/// closed under supersets, e.g., a connected graph); a structure declares
/// it by `static constexpr mod::Linearization linearization`
enum class Linearization {
 First ,           ///< the order of the first event of each net event
 ErasuresFirst ,   ///< erasures, changes, insertions
 InsertionsFirst  ///< insertions, changes, erasures
 };

/// \cond
namespace detail
{

/// the order of the net events of the structure `S` [see `Linearization`]
template< class S >
constexpr Linearization linearization_of( void )
{
 if constexpr( requires { S::linearization; } )
  return( Linearization( S::linearization ) );
 else
  return( Linearization::First );
 }

}  // end( namespace detail )
/// \endcond

/// an observer that a client may keep from hearing the changes that it
/// makes itself, `static constexpr bool inhibitable = true`: as a static
/// observer it has a bit of its subject, tested at each delivery, which
/// `ADS::as()` sets [see `Unheard`]; a static observer that does not
/// declare it is tested for nothing, and every dynamic observer may be
/// kept, by its number, at no cost per delivery (its mask is set aside)
template< class O >
concept inhibitable = requires { O::inhibitable; } && bool( O::inhibitable );

/// an observer with a filter of the kinds at run time: the bit \f$ i \f$
/// of `mask()` for the \f$ i \f$-th event of the structure, read at each
/// delivery for a static observer, once at its attach for a dynamic one
/// (its slot keeps the mask: attach it again to change it)
template< class O >
concept masked = requires( const O & o )
{
 { o.mask() } -> std::convertible_to< std::uint64_t >;
 };

/// \cond
namespace detail
{

template< class O , class L >
struct any_observed;

template< class O , class... E >
struct any_observed< O , list< E... > >
{
 static constexpr bool value = ( observes< O , E > || ... );
 };

}  // end( namespace detail )
/// \endcond

/// an observer of at least one of the events of the list `L`
template< class O , class L >
concept observer_of = detail::any_observed< O , L >::value;

/*--------------------------------------------------------------------------*/
/*------------------------------ THE ADAPTERS ------------------------------*/
/*--------------------------------------------------------------------------*/

/// how a subject calls an observer: `Direct` calls `on()` and the optional
/// parts by their names; an adapter with the same static functions lets an
/// object with another interface be an observer [see `Via`]
struct Direct
{
 /// `o.on( e )`
 template< class O , class E >
  requires observes< O , E >
 static decltype( auto ) one( O & o ,
			      const E & e ) noexcept( noexcept( o.on( e ) ) ) {
  return( o.on( e ) );
  }
 /// `o.on( Rebuilt{} )` in place of \f$ e \f$, of a kind that the view
 /// \f$ o \f$ has no `on()` for [see `view`]
 template< class O , class E >
  requires detail::rebuilt_for< O , E >
 static decltype( auto )
 one( O & o , const E & ) noexcept( noexcept( o.on( Rebuilt{} ) ) ) {
  return( o.on( Rebuilt{} ) );
  }
 /// `o.on( s )`
 template< class O , class E >
  requires observes_span< O , E >
 static void many( O & o , std::span< const E > s ) {
  o.on( s );
  }
 /// `o.group_begin( g )`, or `o.group_begin()`
 template< class O >
  requires groups< O >
 static void begin( O & o , const Group & g ) {
  if constexpr( requires { o.group_begin( g ); } )
   o.group_begin( g );
  else
   o.group_begin();
  }
 /// `o.group_end()`
 template< class O >
  requires groups< O >
 static void end( O & o ) {
  o.group_end();
  }
 /// `o.prepare( e )`
 template< class O , class E >
  requires refuses< O , E >
 static bool prepare( const O & o , const E & e ) {
  return( o.prepare( e ) );
  }
 /// `o.audit( s )`
 template< class O , class S >
  requires auditable< O , S >
 static bool audit( const O & o , const S & s ) {
  return( bool( o.audit( s ) ) );
  }
 /// `o.mask()`
 template< class O >
  requires masked< O >
 static std::uint64_t mask( const O & o ) {
  return( std::uint64_t( o.mask() ) );
  }
 /// whether the policy of \f$ o \f$ wants `Rebuilt` instead of the
 /// \f$ k \f$ events of the batch \f$ g \f$, whose effects it sees
 /// [see `with_policy`]
 template< class O >
  requires( with_policy< O > && observes< O , Rebuilt > )
 static bool early( O & o , std::size_t k , const Group & g ) {
  ReoptStats s = o.reoptStats( k );
  s.closing = true;
  s.effects = g.effects;
  s.byEffect = g.byEffect;
  return( bool( o.policy().scratch( s ) ) );
  }
 /// `o.on( Rebuilt{} )`
 template< class O >
  requires( with_policy< O > && observes< O , Rebuilt > )
 static void rebuilt( O & o ) noexcept {
  o.on( Rebuilt{} );
  }
 };

/// the observer `O` called through the adapter `A`, an argument of `Static`
template< class O , class A = Direct >
struct Via
{ };

/// \cond
namespace detail
{

/// whether the adapter A calls on() of O for E
template< class A , class O , class E >
concept adapts_one = requires( O & o , const E & e )
{ A::one( o , e ); };

/// whether O may refuse E through A
template< class A , class O , class E >
concept adapts_prepare = requires( const O & o , const E & e )
{
 { A::prepare( o , e ) } -> std::same_as< bool >;
 };

/// whether O takes an event of E with its index
template< class O , class E >
concept adapts_one_at =
  requires( O & o , const E & e , std::size_t i )
{ o.on( e , i ); };

/// whether O has the group hooks through A
template< class A , class O >
concept adapts_group = requires( O & o , const Group & g )
{
 A::begin( o , g );
 A::end( o );
 };

/// whether A asks the policy of O at the close of a batch
template< class A , class O >
concept adapts_policy = requires( O & o , std::size_t k , const Group & g )
{
 { A::early( o , k , g ) } -> std::same_as< bool >;
 A::rebuilt( o );
 };

}  // end( namespace detail )
/// \endcond

/// the adapter by which an observer of the events of an inner block of tag
/// `Tag` (through the adapter `A`) observes an outer structure: the event
/// `Inner< Tag , E >` is given to it as `E`, the index of the block left
/// out, and its group hooks and its policy are those of `A`; for an inner
/// block of an inner block, `Unwrap< T1 , Unwrap< T2 > >`
template< class Tag , class A = Direct >
struct Unwrap
{
 /// `A::one( o , x.e )`
 template< class O , class E >
  requires detail::adapts_one< A , O , E >
 static decltype( auto )
 one( O & o ,
      const Inner< Tag , E > & x ) noexcept( noexcept( A::one( o , x.e ) ) ) {
  return( A::one( o , x.e ) );
  }
 /// `A::prepare( o , x.e )`
 template< class O , class E >
  requires detail::adapts_prepare< A , O , E >
 static bool prepare( const O & o , const Inner< Tag , E > & x ) {
  return( A::prepare( o , x.e ) );
  }
 /// `A::audit( o , s )`, against the outer structure \f$ s \f$
 template< class O , class S >
  requires requires( const O & o , const S & s ) { A::audit( o , s ); }
 static bool audit( const O & o , const S & s ) {
  return( bool( A::audit( o , s ) ) );
  }
 /// `A::begin( o , g )`
 template< class O >
  requires detail::adapts_group< A , O >
 static void begin( O & o , const Group & g ) {
  A::begin( o , g );
  }
 /// `A::end( o )`
 template< class O >
  requires detail::adapts_group< A , O >
 static void end( O & o ) {
  A::end( o );
  }

 /// `A::early( o , k , g )`
 template< class O >
  requires detail::adapts_policy< A , O >
 static bool early( O & o , std::size_t k , const Group & g ) {
  return( A::early( o , k , g ) );
  }
 /// `A::rebuilt( o )`
 template< class O >
  requires detail::adapts_policy< A , O >
 static void rebuilt( O & o ) noexcept {
  A::rebuilt( o );
  }
 };

/// the adapter by which an observer of the events of the blocks of the tag
/// `Tag`, an array of inner blocks, observes an outer structure with the
/// index of each block: `Inner< Tag , E >` reaches it as
/// `o.on( e , at )`, and its group hooks are its own
template< class Tag >
struct UnwrapAt
{
 /// `o.on( x.e , x.at )`
 template< class O , class E >
  requires detail::adapts_one_at< O , E >
 static decltype( auto ) one( O & o , const Inner< Tag , E > & x ) noexcept(
   noexcept( o.on( x.e , std::size_t( x.at ) ) ) ) {
  return( o.on( x.e , std::size_t( x.at ) ) );
  }
 /// `Direct::audit( o , s )`, against the outer structure \f$ s \f$
 template< class O , class S >
  requires requires( const O & o , const S & s ) { Direct::audit( o , s ); }
 static bool audit( const O & o , const S & s ) {
  return( Direct::audit( o , s ) );
  }
 /// `Direct::begin( o , g )`
 template< class O >
  requires detail::adapts_group< Direct , O >
 static void begin( O & o , const Group & g ) {
  Direct::begin( o , g );
  }
 /// `Direct::end( o )`
 template< class O >
  requires detail::adapts_group< Direct , O >
 static void end( O & o ) {
  Direct::end( o );
  }
 };

/*--------------------------------------------------------------------------*/
/*------------------------------ THE COALESCING ----------------------------*/
/*--------------------------------------------------------------------------*/

/// the net effect of the events of a batch of the structures whose events
/// are the list `L`: by default the rule of \ref theory_ADS_modifications
/// (an insertion and an erasure of one handle cancel, an erasure and an
/// insertion become changes, consecutive changes of one attribute compose,
/// everything before the last `Cleared` or `Rebuilt` is dropped, the
/// shifts add up); on a list with events of inner blocks, the events of
/// each block (by its tag and its index) are coalesced apart, by the
/// traits of the list of that block, and the blocks follow the order of
/// their first events; a structure with a rule of its own specializes it
template< class L >
struct coalesce_traits
{
 /// the default rule, which the coalescing of the blocks of a list can
 /// call with its own arguments [see `Relay`]
 using primary = void;

 /// the net effect of the events \f$ B \f$, in \f$ O( |B| ) \f$ expected
 /// time
 /// /// In pseudocode (beyond the book), on a list with events of inner
 /// blocks, with \f$ \beta( x ) \f$ the block of the event \f$ x \f$ (its
 /// tag and its index, \f$ \sigma \f$ for an event of the structure
 /// itself), \f$ \mathrm{plain} \f$ the rule of the events of one block
 /// and \f$ h \f$ whether a block has translators:
 /// \f[
 /// \class{pseudocode}{\begin{array}{r@{\quad}l}
 /// 1 & \textbf{function}\ \mathrm{coalesceBlocks}( B ) \cr
 /// 2 & \quad i \gets \text{the position of the last } \mathrm{Cleared}
 ///     \text{ or } \mathrm{Rebuilt} \text{ of } \sigma \text{ in } B
 ///     \text{, } 0 \text{ if none} \cr
 /// 3 & \quad \textbf{foreach}\ k \text{ with } \beta( B_k ) \ne \sigma
 ///     \text{ or } k \ge i\ \textbf{do}\ \text{append } B_k \text{ to }
 ///     B_{\beta( B_k )} \text{, numbered at its first event} \cr
 /// 4 & \quad C \gets \emptyset;\ \text{the blocks and their events taken}
 ///     \text{ from the engine, keyed by } \beta \cr
 /// 5 & \quad \textbf{foreach}\ \text{block } b \text{, by its first event
 ///     (the inner ones first if } h \text{)}\ \textbf{do} \cr
 /// 6 & \qquad \textbf{if}\ b = \sigma\ \textbf{then}
 ///     \ C \gets C \cdot \mathrm{plain}( B_b ) \cr
 /// 7 & \qquad \textbf{else}\ C \gets C \cdot \mathrm{Inner}( b ,
 ///     \mathrm{coalesce}_{L_b}( \text{the events of } B_b
 ///     \text{ unwrapped} ) ) \cr
 /// 8 & \quad \textbf{return}\ C
 /// \end{array}}
 /// \f]
 static std::vector< variant_t< L > >
 coalesce( std::span< const variant_t< L > > B );
 };

/// \cond
namespace detail
{

/// the type `X`, or `T` if `X` is `std::optional< T >`
template< class X >
struct unoptional
{
 using type = X;
 };

template< class T >
struct unoptional< std::optional< T > >
{
 using type = T;
 };

/// the key that `key` gives to an event of the list `L`, without the
/// optional that may wrap it
template< class L , class KeyOf >
using key_of_t = typename unoptional< std::remove_cvref_t<
  std::invoke_result_t< KeyOf & , const variant_t< L > & > > >::type;

}  // end( namespace detail )
/// \endcond

/*--------------------------------------------------------------------------*/
/*----------------------------- THE COMMUTATION ----------------------------*/
/*--------------------------------------------------------------------------*/

/// which kinds of the events of the list `L` commute, i.e., which two
/// events, when they concern distinct keys (or one of them no key), leave
/// the same state in either order: a list declares it by specializing this
/// trait with a member `template< class X , class Y > static constexpr bool
/// commutes`, which is read in either order (a table may give one half);
/// two events of one key never commute, since they compose. With no
/// declaration two events of items (`Inserted`, `Erased`, `Changed`)
/// commute and any other pair does not, and in `Pending` and
/// `coalesceByKey()` two events of distinct keys commute and an event with
/// no key commutes with none
template< class L >
struct commute_traits
{ };

/// \cond
namespace detail
{

template< class L >
struct first_kind;

template< class E , class... R >
struct first_kind< list< E , R... > >
{
 using type = E;
 };

/// whether the list `L` declares its commutation
template< class L >
concept declares_commutation = requires {
 {
  commute_traits< L >::template commutes< typename first_kind< L >::type ,
					  typename first_kind< L >::type >
  } -> std::convertible_to< bool >;
 };

/// whether `E` is an event of one item, by its role
template< class E >
inline constexpr bool item_role =
  ( role_of< E > == Role::Insert ) || ( role_of< E > == Role::Erase ) ||
  ( role_of< E > == Role::Change );

/// the value of `commutes_v< L , X , Y >`, by a function, since the parser
/// of the reference of the API takes no lambda as an initializer
template< class L , class X , class Y >
constexpr bool commutes( void )
{
 if constexpr( declares_commutation< L > )
  return( bool( commute_traits< L >::template commutes< X , Y > ) ||
	   bool( commute_traits< L >::template commutes< Y , X > ) );
 else
  return( item_role< X > && item_role< Y > );
 }

}  // end( namespace detail )
/// \endcond

/// whether the events of the kinds `X` and `Y` of the list `L` commute
/// when they concern distinct items or keys: as `commute_traits< L >`
/// declares, in either order, or, with no declaration, whether both are
/// events of items
template< class L , class X , class Y >
inline constexpr bool commutes_v = detail::commutes< L , X , Y >();

/// the commutation of a `Pending` and of `coalesceByKey()`: that of the
/// list, by `commute_traits`, so that a later event of a key joins the net
/// event of the key only when it commutes with every event after that net
/// event, and starts a new net event of the key otherwise (the default)
struct commute_listed
{ };

/// the commutation of a `Pending` and of `coalesceByKey()`: every later
/// event of a key joins the net event of the key, also across the events
/// that it does not commute with, which is correct only when all the
/// events of distinct keys and with no key commute (the rule of ADS before
/// `commute_listed`)
struct commute_all
{ };

/// the commutation of a `Pending` that holds only events of items, as a
/// run of the rule (1.15) [see `run_commutation`]: that of the list, by
/// `commute_traits`, among the events of items alone, so that the places
/// of the kinds that commute with every event of items are not kept
struct commute_items
{ };

/// the commutation of a `Pending` and of `coalesceByKey()` decided at run
/// time (since 0.2.0): that of the table `B` (`commute_listed` or
/// `commute_items`) first, i.e., two events whose kinds the table lets
/// commute commute, and, for the pairs of kinds that it does not, the
/// predicate `pred( x , y )` on the two events themselves, so that a
/// barrier between two kinds can be lifted case by case (e.g., a change of
/// a row and a bound of a column that the row does not hold) without a
/// kind per case. The predicate is asked only for an event \f$ x \f$ with
/// a key and an event \f$ y \f$ of a slot after the last slot of the key
/// of \f$ x \f$, i.e., of another key or of none, never for two events of
/// one key, which compose; \f$ y \f$ is the net event of its slot as it
/// stands (or each event of its chain), which may be the composition of
/// several events pushed. With the predicate false the commutation is that
/// of `B`, with the predicate true that of `commute_all`; the table alone
/// stays the default, and the fast path, of every holder that does not
/// name `commute_by`
/// \pre the predicate is symmetric, `pred( x , y ) == pred( y , x )`
///      (checked at the level of the audits on every pair asked), and it is
///      true only for two events that leave the same state in either order
///      when they concern distinct keys (or one of them none), also when
///      either of them is a composition of events of its key
template< class P , class B = commute_listed >
 requires( std::same_as< B , commute_listed > ||
	   std::same_as< B , commute_items > )
struct commute_by
{
 /// the table asked first
 using table = B;

 ADS_NO_UNIQUE_ADDRESS P pred;  ///< the predicate on two events

 /// whether the events \f$ x \f$ and \f$ y \f$ commute by the predicate
 /// \pre `pred( x , y ) == pred( y , x )`, checked at the level of the
 ///      audits
 template< class V >
 ADS_LEVEL_TAG [[nodiscard]] bool commutes( const V & x , const V & y ) const {
  const bool r = bool( std::invoke( pred , x , y ) );
  ADS_AUDIT( r == bool( std::invoke( pred , y , x ) ) );
  return( r );
  }
 };

/// the commutation by the predicate \f$ p \f$ on the table of the list
template< class P >
commute_by( P ) -> commute_by< P >;

/// \cond
namespace detail
{

/// whether `C` is a `commute_by`
template< class C >
struct is_commute_by : std::false_type
{ };

template< class P , class B >
struct is_commute_by< commute_by< P , B > > : std::true_type
{ };

/// the table of the commutation `C`: itself, or that of a `commute_by`
template< class C >
struct table_of
{
 using type = C;
 };

template< class P , class B >
struct table_of< commute_by< P , B > >
{
 using type = B;
 };

template< class C >
using table_t = typename table_of< C >::type;

}  // end( namespace detail )
/// \endcond

/// a commutation of a `Pending` and of `coalesceByKey()`: one of the
/// tables, or a `commute_by` (since 0.2.0)
template< class C >
concept commute_policy =
  std::same_as< C , commute_listed > || std::same_as< C , commute_all > ||
  std::same_as< C , commute_items > || detail::is_commute_by< C >::value;

/// a predicate of a `commute_by` on the events of the list `L` (since
/// 0.2.0): `p( x , y )`, on a `const P &`, gives whether the events
/// \f$ x \f$ and \f$ y \f$ commute
template< class P , class L >
concept commute_predicate =
  std::predicate< const P & , const variant_t< L > & ,
		  const variant_t< L > & >;

/*--------------------------------------------------------------------------*/
/*---------------------------- THE COMPOSITIONS ----------------------------*/
/*--------------------------------------------------------------------------*/

/// the chain of the net events of one key under a composition that keeps
/// several of them [see `chain_composition`], up to two inside itself
template< class L >
using Chain = ADS::detail::InlineVector< variant_t< L > , 2 >;

/// \cond
namespace detail
{

/// the type of the composition `C`, also through a reference or a
/// `std::reference_wrapper`
template< class C >
using composition_t =
  std::remove_cvref_t< std::unwrap_reference_t< std::remove_cvref_t< C > > >;

/// whether the composition `C` declares `chains` true: a trait, since a
/// nested requirement on a member that may be missing is not a constant
/// expression for every compiler
template< class C , class = void >
struct declares_chains : std::false_type
{ };

template< class C >
struct declares_chains< C , std::void_t< decltype( C::chains ) > >
    : std::bool_constant< bool( C::chains ) >
{ };

}  // end( namespace detail )
/// \endcond

/// a composition of a `Pending` (and of `coalesceByKey()`) that keeps a
/// chain of net events per key instead of one: it declares `static
/// constexpr bool chains = true`, and `compose( N , x )` pushes the event
/// \f$ x \f$ on the chain \f$ N \f$ of its key, which it may lengthen,
/// shorten or empty; the first event of a key is pushed on an empty chain.
/// The rule (1.15) of the batches is one (each event of an item pushed on
/// the net events of its handle), the grouping of the events of a tree of
/// blocks by their block another (each event appended); a composition
/// without `chains` takes two events and gives one or nothing
template< class C , class L >
concept chain_composition =
  detail::declares_chains< detail::composition_t< C > >::value &&
  std::invocable< detail::composition_t< C > & , Chain< L > & ,
		  const variant_t< L > & >;

/// the net effect of the events \f$ B \f$ of the list `L` per key, in the
/// order of the first event of each net event: `key( x )` gives the key of
/// the event \f$ x \f$ (or an empty optional for an event that is kept as
/// it is, in its place), the first event of a key is its net event, and
/// each later one \f$ x \f$ replaces the net event \f$ y \f$ of its key by
/// `compose( y , x )`, which may give an event of another kind of `L` (a
/// rise and a fall into the net direction) or nothing (the two cancel), in
/// which case the next event of the key, if any, is its net event again,
/// in the place of its first one; however, an event that does not commute
/// with an event after the net event of its key (by `Commute`, a barrier)
/// starts a new net event of the key, after the barrier, so that no event
/// moves across one that it does not commute with; \f$ O( |B| ) \f$
/// expected time, the keys found by the hash of 64 bits of `hash` and
/// compared by `==`
///
/// In pseudocode (beyond the book), \f$ N \f$ the net events in the order
/// of their first events, each one an event or nothing, and \f$ P \f$ a
/// hash table from a key to the place of its last net event in \f$ N \f$:
/// \f[
/// \class{pseudocode}{\begin{array}{r@{\quad}l}
/// 1 & \textbf{function}\ \mathrm{coalesceByKey}( B , \kappa , \circ )
///     \cr
/// 2 & \quad N \gets ();\ P \gets \emptyset \cr
/// 3 & \quad \textbf{foreach}\ x \in B\ \textbf{do} \cr
/// 4 & \qquad \textbf{if}\ \kappa( x ) = \bot\ \textbf{then}
///     \ \text{append } x \text{ to } N \cr
/// 5 & \qquad \textbf{else if}\ \kappa( x ) \notin P \text{ or }
///     x \text{ does not commute with an event of } N \text{ after }
///     P[ \kappa( x ) ]\ \textbf{then} \cr
/// 6 & \qquad \quad P[ \kappa( x ) ] \gets |N|;\ \text{append } x
///     \text{ to } N \cr
/// 7 & \qquad \textbf{else}\ i \gets P[ \kappa( x ) ];\ N[ i ] \gets
///     x\ \textbf{if}\ N[ i ] = \bot\ \textbf{else}\ N[ i ] \circ x
///     \cr
/// 8 & \quad \textbf{return}\ \text{the events of } N \text{ that are }
///     \text{not}\ \bot\text{, in order}
/// \end{array}}
/// \f]
///
/// The test of line 5 is that of the commutation `Commute` [see
/// `commute_listed`, `commute_all`], made by the kinds of the events in
/// \f$ O( 1 ) \f$ when the list declares no commutation, and in
/// \f$ O( K ) \f$, with \f$ K \f$ the kinds of `L`, when it does; with a
/// `commute_by` (since 0.2.0), when the kinds stop \f$ x \f$, its
/// predicate is asked on \f$ x \f$ and each net event of \f$ N \f$ after
/// \f$ P[ \kappa( x ) ] \f$ that the table does not let it cross, in
/// \f$ O( |N| ) \f$ calls at most, and \f$ x \f$ joins when all are
/// true; `key`
/// is called exactly once per event of \f$ B \f$, in their order, so that a
/// key with a state of its own (e.g., the number of the run of the event)
/// sees each event once. It is the fold of `Pending` on \f$ B \f$, the
/// engine of every consolidation of ADS; with a composition that keeps a
/// chain per key [see `chain_composition`], line 7 pushes \f$ x \f$ on the
/// chain of the key (lines 4 and 6 on an empty one), and line 8 gives the
/// events
/// of the chains in order
/// \pre `compose` gives nothing only when the two events together leave
///      the state of their key as it was, so that the event after them
///      starts from the state before the first (Proposition 1.2 of the
///      manual)
template< class L , class KeyOf , class Compose ,
	  class Hash = DefaultHash< detail::key_of_t< L , KeyOf > > ,
	  class Commute = commute_listed >
 requires( ! commute_policy< Hash > ) && commute_policy< Commute >
[[nodiscard]] std::vector< variant_t< L > >
coalesceByKey( std::span< const variant_t< L > > B , KeyOf && key ,
	       Compose && compose , const Hash & hash = Hash() ,
	       Commute c = Commute() );

/// the net effect of the events \f$ B \f$ of the list `L` per key, with the
/// commutation \f$ c \f$ and the default hash of the keys
template< class L , class KeyOf , class Compose , class Commute >
 requires commute_policy< Commute >
[[nodiscard]] std::vector< variant_t< L > >
coalesceByKey( std::span< const variant_t< L > > B , KeyOf && key ,
	       Compose && compose , Commute c );

/*--------------------------------------------------------------------------*/
/*------------------------------ CLASS Pending -----------------------------*/
/*--------------------------------------------------------------------------*/

/// the order of the net events that `Pending::take()` gives
enum class Order {
 First ,  ///< the order of the first event of each net event
 Keys    ///< the increasing order of the keys, for the locality
 };

/// \cond
namespace detail
{

/// the barriers of a `Pending` of the list `L` with the commutation `C`:
/// none with `commute_all`
template< class L , class C , bool D = declares_commutation< L > >
struct Barriers
{
 static constexpr bool none = true;
 Barriers( void ) = default;
 /// the barriers of the commutation, which keeps none
 explicit Barriers( const C & ) noexcept { }
 void clear( void ) { }
 };

/// the barriers of a `Pending` of a list that declares no commutation:
/// the place after the last event with no key, which commutes with none
template< class L , bool D >
 requires( ! D )
struct Barriers< L , commute_listed , D >
{
 static constexpr bool none = false;
 std::size_t wall = 0;  ///< one more than the last slot with no key
 Barriers( void ) = default;
 /// the barriers of the commutation, none yet
 explicit Barriers( const commute_listed & ) noexcept { }
 void clear( void ) { wall = 0; }
 };

/// the barriers of a `Pending` of a list that declares its commutation:
/// for each kind, one more than the last slot that holds an event of that
/// kind with a key and one with none
template< class L , bool D >
 requires( D )
struct Barriers< L , commute_listed , D >
{
 static constexpr bool none = false;
 std::array< std::size_t , L::size > keyed{};  ///< by the kind
 std::array< std::size_t , L::size > loose{};  ///< by the kind, no key
 Barriers( void ) = default;
 /// the barriers of the commutation, none yet
 explicit Barriers( const commute_listed & ) noexcept { }
 void clear( void ) {
  keyed.fill( 0 );
  loose.fill( 0 );
  }
 };

/// the barriers of a `Pending` of events of items of a list that declares
/// its commutation: as with `commute_listed`
template< class L , bool D >
 requires( D )
struct Barriers< L , commute_items , D > : Barriers< L , commute_listed , D >
{
 Barriers( void ) = default;
 /// the barriers of the commutation, none yet
 explicit Barriers( const commute_items & ) noexcept { }
 };

/// the barriers of a `Pending` with a commutation decided at run time:
/// those of its table, the commutation itself, whose predicate is asked
/// where they stop an event, and, for each kind that some kind does not
/// commute with (with no declaration, the events with no key), the slots
/// that hold an event of it, in increasing order, so that the predicate is
/// asked only on those
template< class L , class P , class B , bool D >
struct Barriers< L , commute_by< P , B > , D > : Barriers< L , B , D >
{
 commute_by< P , B > by;  ///< the commutation
 /// by the kind (one, the events with no key, with no declaration), the
 /// slots that hold an event of it, increasing
 std::array< std::vector< std::size_t > , D ? L::size : 1 > at;
 std::vector< std::uint64_t > held;  ///< by the slot, its kinds in `at`

 explicit Barriers( commute_by< P , B > c ) : by( std::move( c ) ) { }

 /// an event of the kind \f$ k \f$ (0 with no declaration) placed in the
 /// slot \f$ c \f$
 void note( std::size_t k , std::size_t c ) {
  if( held.size() <= c )
   held.resize( c + 1 , 0 );
  const std::uint64_t b = std::uint64_t( 1 ) << k;
  if( ( held[ c ] & b ) != 0 )
   return;
  held[ c ] |= b;
  auto & v = at[ k ];
  if( v.empty() || ( v.back() < c ) )
   v.push_back( c );
  else
   v.insert( std::upper_bound( v.begin() , v.end() , c ) , c );
  }

 void clear( void ) {
  Barriers< L , B , D >::clear();
  for( auto & v : at )
   v.clear();
  held.clear();
  }
 };

/// the kinds of `L` that the kind `k` does not commute with, as bits: by
/// pairs when the list declares its commutation, by the events of items
/// (which commute with each other and with nothing else) when it does not
template< class L >
inline constexpr auto noncommuting = [] {
 std::array< std::uint64_t , L::size > m{};
 if constexpr( declares_commutation< L > )
  [ & ]< class... E >( list< E... > * ) {
   std::size_t i = 0;
   (
     [ & ]< class X >( X * ) {
      std::size_t j = 0;
      ( ( m[ i ] |= std::uint64_t( commutes_v< L , X , E > ? 0 : 1 ) << j++ ) ,
	... );
      ++i;
      }( static_cast< E * >( nullptr ) ) ,
     ... );
   }( static_cast< L * >( nullptr ) );
 else
  [ & ]< class... E >( list< E... > * ) {
   std::uint64_t items = 0;
   std::size_t j = 0;
   ( ( items |= std::uint64_t( item_role< E > ? 1 : 0 ) << j++ ) , ... );
   const std::uint64_t all =
     L::size == 64 ? ~std::uint64_t( 0 )
		   : ( std::uint64_t( 1 ) << ( L::size % 64 ) ) - 1;
   std::size_t i = 0;
   ( ( m[ i++ ] = item_role< E > ? all & ~items : all ) , ... );
   }( static_cast< L * >( nullptr ) );
 return( m );
 }();

/// the kinds of `L` that the kind `k` does not commute with under the
/// commutation `C`: those of `noncommuting`, only the events of items
/// with `commute_items`
template< class L , class C >
inline constexpr auto noncommuting_by = [] {
 std::array< std::uint64_t , L::size > m = noncommuting< L >;
 if constexpr( std::same_as< C , commute_items > ) {
  std::uint64_t items = 0;
  [ & ]< class... E >( list< E... > * ) {
   std::size_t j = 0;
   ( ( items |= std::uint64_t( item_role< E > ? 1 : 0 ) << j++ ) , ... );
   }( static_cast< L * >( nullptr ) );
  for( auto & x : m )
   x &= items;
  }
 return( m );
 }();

/// the kinds of `L` that some kind does not commute with under `C`, as
/// bits: the only ones whose places a `Pending` keeps
template< class L , class C >
inline constexpr std::uint64_t barred = [] {
 std::uint64_t b = 0;
 for( const std::uint64_t x : noncommuting_by< L , C > )
  b |= x;
 return( b );
 }();

}  // end( namespace detail )
/// \endcond

/// the summary that a `Pending` keeps of the events pushed since its last
/// `take()`: none, at no cost
struct NoSummary
{
 /// the event \f$ e \f$ pushed: nothing
 template< class E >
 constexpr void add( const E & ) noexcept { }
 /// emptied: nothing
 constexpr void reset( void ) noexcept { }
 };

/// the summary that a `Pending` keeps of the events pushed since its last
/// `take()`: the union of their effects (each by `mod::effects()`, its
/// direction when it has one) and the number of the events with each
/// effect, as the `Group` of a batch has them, by one OR and at most four
/// increments per event; these are the effects of the events pushed, not
/// of the net ones (which they contain), so that the events that cancel
/// still count. A client adds a classification of its own by
/// `ClassSummary`, or derives from it calling `EffectSummary::add()` and
/// `reset()` from its own
struct EffectSummary
{
 unsigned effects = 0;                     ///< the union of the effects
 std::array< std::size_t , 4 > byEffect{};  ///< `grows`, `shrinks`, `up`,
					   ///< `down`
 std::size_t events = 0;                   ///< the events pushed
 /// the event \f$ e \f$ pushed
 template< class E >
 void add( const E & e ) noexcept {
  const unsigned f = mod::effects( e );
  effects |= f;
  for( unsigned b = 0 ; b < 4 ; ++b )
   byEffect[ b ] += ( f >> b ) & 1u;
  ++events;
  }
 /// emptied
 void reset( void ) noexcept { *this = EffectSummary(); }
 };

/// the summary of `EffectSummary` with the classes of a client: the
/// functor `Classify` gives the classes of each event of the list as bits
/// (`classify( e )`, an unsigned value, a bit per class, for each event
/// type of the list), and the summary keeps, besides the effects of ADS,
/// the union of the classes of the events pushed since the last `take()`
/// and the number of the events in each of the first `B` classes, by one
/// more OR and one increment per class of the event. The classifier may
/// hold a state (e.g., the sense of the model, on which the class of an
/// event may depend), which the holder takes at its construction and which
/// `reset()` keeps
template< class Classify , std::size_t B = 8 >
struct ClassSummary : EffectSummary
{
 static_assert( ( B >= 1 ) && ( B <= 32 ) , "ADS: from 1 to 32 classes" );

 unsigned classes = 0;                     ///< the union of the classes
 std::array< std::size_t , B > byClass{};   ///< the events of each class
 ADS_NO_UNIQUE_ADDRESS Classify classify;  ///< the classes of an event

 /// the summary with the classifier built with no argument
 ClassSummary( void )
  requires std::is_default_constructible_v< Classify >
 = default;

 /// the summary with the classifier \f$ c \f$
 explicit ClassSummary( Classify c ) : classify( std::move( c ) ) { }

 /// the event \f$ e \f$ pushed
 /// \pre `classify( e )` has no bit from the bit `B` on
 template< class E >
 ADS_LEVEL_TAG void add( const E & e ) {
  EffectSummary::add( e );
  const auto c = static_cast< unsigned >( classify( e ) );
  if constexpr( B < 32 )
   ADS_PRE( ( c >> B ) == 0 );
  classes |= c;
  for( unsigned m = c ; m != 0 ; m &= m - 1 )
   ++byClass[ std::size_t( std::countr_zero( m ) ) ];
  }

 /// emptied, the classifier kept
 void reset( void ) noexcept {
  EffectSummary::reset();
  classes = 0;
  byClass.fill( 0 );
  }
 };

/// a summary of a `Pending` [see `NoSummary`, `EffectSummary`,
/// `ClassSummary`]
template< class S , class E >
concept pending_summary = requires( S & s , const E & e )
{
 s.add( e );
 s.reset();
 };

/// the events of the list `L` that an observer keeps until its next query,
/// consolidated online, as they arrive, into the net event of each key, as
/// `coalesceByKey()` does at once on a history: `key( x )` gives the key of
/// the event \f$ x \f$ (or an empty optional for an event kept as it is,
/// in its place), the first event of a key is its net event, and each later
/// one \f$ x \f$ replaces the net event \f$ y \f$ of its key by
/// `compose( y , x )`, which may give another kind of event or nothing, in
/// which case the key vanishes until its next event (the early cutoff),
/// unless \f$ x \f$ does not commute with an event after \f$ y \f$ (a
/// barrier, by the commutation `Commute`): then \f$ x \f$ starts a new net
/// event of its key, after the barrier. `take()` gives the net events, in
/// the order of their first events or in that of the keys, and empties the
/// holder. An event costs one probe of a `FlatHashTable` on the hash of its
/// key and the test of the barriers, one comparison when `L` declares no
/// commutation and one per kind that does not commute with it when `L`
/// declares one [see `commute_traits`]; with a `commute_by`, where that
/// test stops the event, a binary search per kind that stops it and one
/// call of the predicate at most per net event of the slots after that of
/// its key that hold an event of such a kind (only the test of the kinds
/// when the predicate is not named), and the memory is that of the net
/// events since the last `take()`; `key` is called exactly once per pushed
/// event, in their order. The holder also keeps a summary `Summary` of the
/// events pushed since the last `take()`: none by default, the union of
/// their effects and their counts per effect with `EffectSummary`, and also
/// the classes of a client and their counts with `ClassSummary`. With a
/// composition that keeps a chain per key [see `chain_composition`], each
/// event is pushed on the chain of its key (the first one, and one with no
/// key, on an empty chain), and `take()` gives the events of the chains,
/// each chain in its order; this is the engine on which `coalesceByKey()`,
/// the rule (1.15) of the batches [see `coalesce_traits`] and the
/// coalescing of a tree of blocks are written, and its memory is kept by
/// `take()` for the next events, so that a holder fed batches of a size
/// already seen allocates nothing
///
/// In pseudocode (beyond the book), with \f$ N \f$ the net events in the
/// order of their first events, \f$ \kappa \f$, \f$ \circ \f$ the key and
/// the composition, and \f$ N[ \kappa( x ) ] \f$ the last net event of the
/// key of \f$ x \f$:
/// \f[
/// \class{pseudocode}{\begin{array}{r@{\quad}l}
/// 1 & \textbf{procedure}\ \mathrm{push}( x ) \cr
/// 2 & \quad \textbf{if}\ \kappa( x ) \text{ is empty}\ \textbf{then}
///     \ \text{append } x \text{ to } N \text{ with no key};
///     \ \textbf{return} \cr
/// 3 & \quad \textbf{if}\ N[ \kappa( x ) ] \text{ is absent, or } x
///     \text{ does not commute with an event after it}\ \textbf{then}
///     \cr
/// 4 & \qquad \text{append } x \text{ to } N \text{ as the net event of }
///     \kappa( x ) \cr
/// 5 & \quad \textbf{else if}\ N[ \kappa( x ) ] \text{ is cancelled}
///     \ \textbf{then}\ N[ \kappa( x ) ] \gets x \cr
/// 6 & \quad \textbf{else}\ N[ \kappa( x ) ] \gets N[ \kappa( x ) ] \circ x
///     \quad \text{(cancelled if } \circ \text{ gives nothing)}
/// \end{array}}
/// \f]
template< class L , class KeyOf , class Compose ,
	  class Hash = DefaultHash< detail::key_of_t< L , KeyOf > > ,
	  class Commute = commute_listed , class Summary = NoSummary >
class Pending
{

 static_assert( commute_policy< Commute > ,
		"ADS: commute_listed, commute_all, commute_items or "
		"commute_by" );

 /// the table of the commutation
 using Table = detail::table_t< Commute >;

 using Var = variant_t< L >;              ///< an event
 using K = detail::key_of_t< L , KeyOf >;  ///< a key
 static constexpr std::size_t NIL = std::size_t( -1 );

 /// whether the composition keeps a chain per key
 static constexpr bool chained = chain_composition< Compose , L >;

 /// the net events of a key: one, or a chain
 using Net = std::conditional_t< chained , Chain< L > , Var >;

 /// a key as a slot holds it: itself, when it can be built with no value
 /// (the slot of an event with no key then holds a key built so), in an
 /// optional otherwise
 using KeyHeld = std::conditional_t< std::is_default_constructible_v< K > , K ,
				     std::optional< K > >;

 /// the net event of a key, or of an event with no key; with one net event
 /// per key, `cancelled` tells that its events cancelled, `net` then
 /// holding the last one, which nobody reads
 struct Slot
 {
  KeyHeld key;             ///< the key, read only if `keyed`
  std::size_t next;        ///< the slot before it of the same hash
  Net net;                 ///< the net event (chain)
  bool keyed;              ///< whether the event has a key
  bool cancelled = false;  ///< whether the net event cancelled
  };

 /// the key of the slot \f$ s \f$
 /// \pre `s.keyed`
 [[nodiscard]] static const K & keyOf( const Slot & s ) {
  if constexpr( std::is_same_v< KeyHeld , K > )
   return( s.key );
  else
   return( *s.key );
  }

/*--------------------------------------------------------------------------*/
 public:
 /// the commutation
 using commutation = Commute;

 /// the holder with the key \f$ \mathit{key} \f$ and the composition
 /// \f$ \mathit{compose} \f$
 explicit Pending( KeyOf key = KeyOf() , Compose compose = Compose() ,
		   Hash hash = Hash() , Commute c = Commute() )
     : f_key( std::move( key ) ) , f_compose( std::move( compose ) ) ,
       f_hash( std::move( hash ) ) , f_bar( std::move( c ) ) { }

 /// the holder with the key, the composition, the hash and the
 /// commutation as above, and the summary \f$ \mathit{sum} \f$ (e.g., a
 /// `ClassSummary` whose classifier holds a state)
 Pending( KeyOf key , Compose compose , Hash hash , Commute c , Summary sum )
     : f_key( std::move( key ) ) , f_compose( std::move( compose ) ) ,
       f_hash( std::move( hash ) ) , f_bar( std::move( c ) ) ,
       f_sum( std::move( sum ) ) { }

 /// \f$ x \f$ consolidated with the net event of its key
 void push( const Var & x );

 /// the event \f$ e \f$ of `L` consolidated, as an observer
 template< class E >
  requires contains_v< E , L >
 void on( const E & e ) {
  push( Var( e ) );
  }

 /// the events of \f$ s \f$ consolidated, as an observer of a batch
 void on( std::span< const Var > s ) {
  for( const auto & x : s )
   push( x );
  }

 /// the net events, in the order \f$ o \f$, and the holder emptied; valid
 /// until the next `push()` or `take()`
 /// \pre with `Order::Keys`, the keys are totally ordered
 std::span< const Var > take( Order o = Order::First );

 /// the net events moved to the end of \f$ \mathit{out} \f$, in the order
 /// \f$ o \f$, and the holder emptied, in time proportional to the events
 /// since the last `take()` (sorted with `Order::Keys`): the table of the
 /// hashes is emptied key by key when they are fewer than its places over
 /// 8, so that a run of one event after a large one costs \f$ O( 1 ) \f$
 /// expected, not the places the large one left (since 0.2.0)
 /// \pre with `Order::Keys`, the keys are totally ordered
 ADS_LEVEL_TAG void take( std::vector< Var > & out , Order o = Order::First );

 /// room for the net events of \f$ n \f$ events with no allocation
 void reserve( std::size_t n ) {
  f_slots.reserve( n );
  f_at.reserve( n );
  }

 /// the memory that the holder keeps for the next events (its slots, its
 /// table and the events of the last `take()`) given back
 /// \pre no event was pushed since the last `take()`
 ADS_LEVEL_TAG void shrink( void ) {
  ADS_PRE( f_slots.empty() );
  f_slots = std::vector< Slot >();
  f_at = ADS::detail::NativeFlatHashTable< std::uint64_t , std::size_t >();
  f_out = std::vector< Var >();
  }

 /// the summary of the events pushed since the last `take()` [see
 /// `EffectSummary`], which `take()` empties
 [[nodiscard]] const Summary & summary( void ) const noexcept {
  return( f_sum );
  }

 /// the summary, whose state (e.g., that of the classifier of a
 /// `ClassSummary`) the client may change between two events
 [[nodiscard]] Summary & summary( void ) noexcept { return( f_sum ); }

 /// the net events kept (none for a key whose events cancelled)
 [[nodiscard]] std::size_t size( void ) const { return( f_live ); }

 /// whether no net event is kept
 [[nodiscard]] bool empty( void ) const { return( f_live == 0 ); }

/*--------------------------------------------------------------------------*/
 private:
 /// whether the event \f$ x \f$ with a key may join the net event of the
 /// slot \f$ c \f$ of its key, i.e., commutes with every event of the
 /// slots after it: by the kinds placed there, and, with a `commute_by`
 /// where they stop it, by the table or the predicate on each net event
 /// held there
 [[nodiscard]] bool joins( const Var & x , std::size_t c ) const;

 /// whether \f$ x \f$ commutes, by the table and the predicate of a
 /// `commute_by`, with the net events of the slots after \f$ c \f$
 [[nodiscard]] bool crosses( const Var & x , std::size_t c ) const
  requires detail::is_commute_by< Commute >::value;

 /// whether \f$ x \f$ commutes, by the table and the predicate of a
 /// `commute_by`, with the net events of the slot \f$ s \f$ (with none,
 /// if they cancelled)
 [[nodiscard]] bool passes( const Var & x , std::size_t s ) const;

 /// whether the events \f$ x \f$ and \f$ y \f$ commute by the table of
 /// their kinds (with a list that declares its commutation) or by the
 /// predicate of a `commute_by`
 [[nodiscard]] bool commutesWith( const Var & x , const Var & y ) const;

 /// the event of the kind \f$ k \f$ put in the slot \f$ c \f$, with a key
 /// or with none
 void placed( std::size_t k , std::size_t c , bool keyed );

 /// \f$ x \f$ composed into the net events of the slot \f$ s \f$, which
 /// hold one or a chain [see `chain_composition`], and the net events kept
 /// counted again
 void into( Slot & s , const Var & x );

 /// a new slot, for the first event \f$ x \f$ of its key \f$ k \f$ (none if
 /// `keyed` is false), after the slot \f$ \mathit{next} \f$ of the same
 /// hash
 void open( KeyHeld && k , bool keyed , std::size_t next , const Var & x );

 KeyOf f_key;                  ///< the key
 Compose f_compose;            ///< the composition
 Hash f_hash;                  ///< the hash of the keys
 std::vector< Slot > f_slots;  ///< the net events
 /// the last slot of each hash
 ADS::detail::NativeFlatHashTable< std::uint64_t , std::size_t > f_at;
 std::vector< Var > f_out;  ///< the events taken
 std::size_t f_live = 0;    ///< the net events kept
 ADS_NO_UNIQUE_ADDRESS detail::Barriers< L , Commute > f_bar;  ///< the
							      ///< barriers
 ADS_NO_UNIQUE_ADDRESS Summary f_sum;  ///< the summary since the last take()

 };  // end( class Pending )

/// the holder of the events of `L` consolidated online by the key
/// \f$ \mathit{key} \f$ and the composition \f$ \mathit{compose} \f$
template< class L , class KeyOf , class Compose >
[[nodiscard]] Pending< L , std::decay_t< KeyOf > , std::decay_t< Compose > >
pending( KeyOf && key , Compose && compose )
{
 return( Pending< L , std::decay_t< KeyOf > , std::decay_t< Compose > >(
   std::forward< KeyOf >( key ) , std::forward< Compose >( compose ) ) );
 }

/// the holder of the events of `L` consolidated online by the key
/// \f$ \mathit{key} \f$, the composition \f$ \mathit{compose} \f$ and
/// the commutation `Commute`
template< class L , class KeyOf , class Compose , class Commute >
 requires commute_policy< Commute >
[[nodiscard]] Pending<
  L , std::decay_t< KeyOf > , std::decay_t< Compose > ,
  DefaultHash< detail::key_of_t< L , std::decay_t< KeyOf > > > , Commute >
pending( KeyOf && key , Compose && compose , Commute c )
{
 using KO = std::decay_t< KeyOf >;
 return( Pending< L , KO , std::decay_t< Compose > ,
		   DefaultHash< detail::key_of_t< L , KO > > , Commute >(
   std::forward< KeyOf >( key ) , std::forward< Compose >( compose ) ,
   DefaultHash< detail::key_of_t< L , KO > >() , c ) );
 }

/*--------------------------------------------------------------------------*/
/*-------------------------------- THE LINKS -------------------------------*/
/*--------------------------------------------------------------------------*/

/// the link of an inner block to the subject `Out` of the outer structure,
/// with its index among the blocks of its tag, which the constructor of the
/// inner structure takes in place of the outer subject [see `Relay`]
template< class Out >
struct Link
{
 Out * out = nullptr;  ///< the outer subject
 std::size_t at = 0;   ///< the index of the block
 };

/// the link to the outer subject \f$ o \f$ of the inner block of index
/// \f$ \mathit{at} \f$
template< class Out >
[[nodiscard]] constexpr Link< Out > link( Out & o , std::size_t at = 0 )
{
 return( Link< Out >{ &o , at } );
 }

/*--------------------------------------------------------------------------*/
/*---------------------------- THE SUBJECT PARTS ---------------------------*/
/*--------------------------------------------------------------------------*/

/// \cond
namespace detail
{

/// the object and the adapter of an argument of `Static`
template< class X >
struct held
{
 using object = X;
 using adapter = Direct;
 };

template< class O , class A >
struct held< Via< O , A > >
{
 using object = O;
 using adapter = A;
 };

/// whether the adapter `A` calls `on()` of `O` for `E`
template< class A , class O , class E >
concept calls = requires( O & o , const E & e )
{ A::one( o , e ); };

/// whether that call returns `Keep`
template< class A , class O , class E >
inline constexpr bool calls_keep = [] {
 if constexpr( calls< A , O , E > )
  return( std::same_as< decltype( A::one( std::declval< O & >() ,
					   std::declval< const E & >() ) ) ,
			 Keep > );
 else
  return( false );
 }();

/// whether that call does not throw
template< class A , class O , class E >
inline constexpr bool calls_nothrow = [] {
 if constexpr( calls< A , O , E > )
  return(
    noexcept( A::one( std::declval< O & >() ,
		      std::declval< const E & >() ) ) );
 else
  return( true );
 }();

/// whether the adapter `A` gives `O` the spans of `E`
template< class A , class O , class E >
concept calls_span =
  requires( O & o , std::span< const E > s )
{ A::many( o , s ); };

/// whether `O` has the group hooks through `A`
template< class A , class O >
concept calls_group = requires( O & o , const Group & g )
{
 A::begin( o , g );
 A::end( o );
 };

/// whether `O` may refuse `E` through `A`
template< class A , class O , class E >
concept calls_prepare = requires( const O & o , const E & e )
{
 { A::prepare( o , e ) } -> std::same_as< bool >;
 };

/// whether `O` audits itself against `S` through `A`
template< class A , class O , class S >
concept calls_audit = requires( const O & o , const S & s )
{
 { A::audit( o , s ) } -> std::convertible_to< bool >;
 };

/// whether `O` has a mask through `A`
template< class A , class O >
concept calls_mask = requires( const O & o )
{
 { A::mask( o ) } -> std::convertible_to< std::uint64_t >;
 };

/// whether the adapter `A` asks the policy of `O` at the close of a batch
template< class A , class O >
concept calls_policy = requires( O & o , std::size_t k , const Group & g )
{
 { A::early( o , k , g ) } -> std::same_as< bool >;
 A::rebuilt( o );
 };

/// the events of \f$ C \f$ of the kinds \f$ m \f$, all if \f$ \mathit{all} \f$
template< class Var >
std::size_t eventsFor( std::span< const Var > C , std::uint64_t m , bool all )
{
 if( all )
  return( C.size() );
 std::size_t k = 0;
 for( const auto & e : C )
  k += std::size_t( ( m >> e.index() ) & 1u );
 return( k );
 }

/// the kinds of the list `L` that `O` wants through `A`, as bits
template< class A , class O , class L >
struct kinds_of;

template< class A , class O , class... E >
struct kinds_of< A , O , list< E... > >
{
 static constexpr std::uint64_t value = [] {
  std::uint64_t m = 0;
  std::size_t i = 0;
  ( ( m |= ( calls< A , O , E > ? ( std::uint64_t( 1 ) << i ) : 0 ) , ++i ) ,
    ... );
  return( m );
  }();
 static constexpr bool keep = ( calls_keep< A , O , E > || ... );
 static constexpr bool nothrow_ok =
   ( ( ! must_not_throw< E > || calls_nothrow< A , O , E > ) && ... );
 /// whether `O` hears every kind with effects that it does not ignore
 static constexpr bool complete =
   ( ( calls< A , O , E > || ( effects_of< E > == 0 ) || ignores< O ,
								  E >() ) &&
     ... );
 };

/// whether every type of the list `R` is in the list `L`
template< class R , class L >
struct all_in;

template< class... R , class L >
struct all_in< list< R... > , L >
{
 static constexpr bool value = ( contains_v< R , L > && ... );
 };

/// the events `O` requires, `list<>` if none
template< class O >
struct required
{
 using type = list<>;
 };

template< class O >
 requires requires { typename O::requires_modifications; }
struct required< O >
{
 using type = typename O::requires_modifications;
 };

/// the checks of an observer `O` called through `A` by a structure of the
/// events `L`, at compile time
template< class A , class O , class L >
constexpr void check( void )
{
 static_assert( kinds_of< A , O , L >::value != 0 ,
		"ADS: the observer has an on() for none of the events of "
		"the structure" );
 static_assert( all_in< typename required< O >::type , L >::value ,
		"ADS: the observer requires an event that the structure "
		"never emits" );
 static_assert( kinds_of< A , O , L >::nothrow_ok ,
		"ADS: on() of Erased, BulkErased, Cleared, Rebuilt and "
		"Replaced must be noexcept" );
 static_assert( ! view< O > || kinds_of< A , O , L >::complete ,
		"ADS: a view has an on() for every kind of the structure "
		"with effects, or an on( Rebuilt ), or names the kind in "
		"ignores_modifications" );
 }

/// the events \f$ C \f$ in \f$ \mathit{out} \f$, within each run of events
/// of items the erasures first, then the changes, then the insertions, each
/// part in its order [see `erasing_first`], or, with \f$ \mathit{up} \f$,
/// the insertions first, then the changes, then the erasures [see
/// `Linearization`]
template< class L , class Var >
void byRole( std::span< const Var > C , std::vector< Var > & out ,
	     bool up = false );

/// calls f.template operator()< E >() for the event E of index k of L
template< class L , class F >
void visitKind( std::size_t k , F && f );

/// the events of the run R, all of kind E, given to o through A: as one
/// span when it takes them, one by one otherwise; \f$ \mathit{leave} \f$
/// set as soon as it asks to leave, also if a later event throws
template< class A , class O , class E , class Var >
void giveRun( O & o , std::span< const Var > R , bool & leave );

/// the detached static observers, as bits, kept only if one may leave
template< bool B >
struct OffBits
{
 [[nodiscard]] constexpr bool off( std::size_t ) const { return( false ); }
 constexpr void set( std::size_t ) { }
 constexpr void reset( std::size_t ) { }
 [[nodiscard]] constexpr std::uint64_t word( void ) const { return( 0 ); }
 };

template<>
struct OffBits< true >
{
 std::uint64_t bits = 0;
 [[nodiscard]] bool off( std::size_t i ) const {
  return( ( bits >> i ) & 1u );
  }
 void set( std::size_t i ) { bits |= std::uint64_t( 1 ) << i; }
 void reset( std::size_t i ) { bits &= ~( std::uint64_t( 1 ) << i ); }
 [[nodiscard]] std::uint64_t word( void ) const { return( bits ); }
 };

/// the counts of the static observers, counted only at the level of the
/// audits but there at every level, so that the layout of a subject does
/// not change with the level [see `Abi.h`]
template< std::size_t N >
struct StaticCounts
{
 std::array< Counts , N > c{};
 [[nodiscard]] Counts at( std::size_t i ) const { return( c[ i ] ); }
 ADS_LEVEL_TAG void event( std::size_t i ) {
  if constexpr( ADS_CONTRACTS >= 3 )
   ++c[ i ].events;
  }
 ADS_LEVEL_TAG void group( std::size_t i ) {
  if constexpr( ADS_CONTRACTS >= 3 )
   ++c[ i ].groups;
  }
 ADS_LEVEL_TAG void rebuild( std::size_t i ) {
  if constexpr( ADS_CONTRACTS >= 3 )
   ++c[ i ].rebuilds;
  }
 };

/// where a batch opens in the events that its subject collects: the spoils
/// of the buffer so far and the events collected, so that a rollback after
/// a spoil, which empties the buffer, keeps only its `Rebuilt` [see
/// `Subject::since()`]
struct BatchMark
{
 std::size_t spoils = 0;  ///< the spoils of the buffer before the open
 std::size_t at = 0;      ///< the events collected before the open
 };

/// where an event outside a batch got to: the static observers told, as
/// bits, the position of the dynamic slot that threw (the number of the
/// slots if none), whether an observer threw while the others were told
/// all the same (its set keeps the first exception [see `fault()`]), and
/// whether a dynamic observer left, its slot to be made free after the
/// outermost delivery [see `Slots::tidy()`]
struct Trail
{
 std::uint64_t st = 0;
 std::size_t dy = 0;
 bool failed = false;
 bool gone = false;
 };

/// what the call of an observer in a slot gave: nothing, `Keep::Detach`,
/// or an exception, which the slot keeps [see `Slots`]
enum class Told : unsigned char { Yes , Detach , Threw };

/// the first exception of the observers of a set, kept while the others
/// are told: the current one noted in \f$ x \f$ unless \f$ x \f$ has one,
/// and \f$ t \f$ marked as failed
inline void noteFault( std::exception_ptr & x , Trail & t ) noexcept
{
 if( ! x )
  x = std::current_exception();
 t.failed = true;
 }

/// the group hooks of the batches that a channel closes: the observers
/// whose `group_begin()` was called, in their order, each with its
/// `group_end()`, which the channel calls when all its batches are closed
/// [see `Channel`]
struct ChannelHooks
{
 /// an observer begun, and its `group_end()`
 struct Open
 {
  void * o;                 ///< the observer
  void ( *end )( void * );  ///< its `group_end()`
  };

 /// the observers begun, inside the channel up to 8, so that a channel
 /// over a few observers allocates nothing at its close
 ADS::detail::InlineVector< Open , 8 > open;

 /// whether the observer \f$ o \f$ was begun
 [[nodiscard]] bool begun( const void * o ) const {
  for( const auto & x : open )
   if( x.o == o )
    return( true );
  return( false );
  }
 };

// the hooks of the channel of the thread are in the namespace of the place
// of the state of the thread [see Runtime.h]
ADS_CONFIG_BEGIN( shared_runtime , ADS_SHARED_RUNTIME )

/// the hooks of the channel of this thread that is closing its batches,
/// null if none, when the state is in the headers
inline thread_local ChannelHooks * t_channel = nullptr;

/// the hooks of the channel of this thread that is closing its batches,
/// null if none: `t_channel`, or its field in `ADS::runtime` with
/// `ADS_SHARED_RUNTIME`
[[nodiscard]] inline ChannelHooks * channelHooks( void ) noexcept
{
 if constexpr( ADS::detail::runtime::kShared )
  return(
    static_cast< ChannelHooks * >( ADS::detail::runtime::here().channel ) );
 else
  return( t_channel );
 }

/// the hooks of the channel of this thread set to `c`
inline void setChannelHooks( ChannelHooks * c ) noexcept
{
 if constexpr( ADS::detail::runtime::kShared )
  ADS::detail::runtime::here().channel = c;
 else
  t_channel = c;
 }

ADS_CONFIG_END

/// `begin()` of the group of the observer \f$ o \f$, whose `group_end()`
/// is `end`, once per channel: true if the caller ends the group itself (no
/// channel is closing), false if the channel ends it
template< class B >
bool beginGroup( void * o , void ( *end )( void * ) , B && begin )
{
 ChannelHooks * const c = channelHooks();
 if( c == nullptr ) {
  begin();
  return( true );
  }
 if( ! c->begun( o ) ) {
  c->open.push_back( { o , end } );
  try {
   begin();
   }
  catch( ... ) {
   c->open.pop_back();
   throw;
   }
  }
 return( false );
 }

/// `group_end()` of an observer whose group began outside a channel,
/// called if an exception leaves the scope before `dismiss()`, its own
/// exception swallowed (the first one goes on): so that an observer that
/// throws in a group gets its `group_end()` all the same, as in a channel
class EndOnThrow
{
 public:
 /// \f$ \mathit{end}( o ) \f$ on a throw, nothing if \f$ \mathit{end}
 /// \f$ is null
 EndOnThrow( void ( *end )( void * ) , void * o ) noexcept
     : f_end( end ) , f_o( o ) { }
 EndOnThrow( const EndOnThrow & ) = delete;
 EndOnThrow & operator=( const EndOnThrow & ) = delete;
 /// the group ended normally: nothing to do
 void dismiss( void ) const noexcept { f_end = nullptr; }
 ~EndOnThrow() {
  if( f_end )
   try {
    f_end( f_o );
    }
   catch( ... ) {
    }
  }

 private:
 mutable void ( *f_end )( void * );
 void * f_o;
 };

/// the address of the observer \f$ o \f$, the key of a channel
template< class O >
void * addressOf( O & o )
{
 return( const_cast< void * >( static_cast< const void * >( &o ) ) );
 }

/// the part of a subject with no static observers
template< class L >
struct NoStatic
{
 static constexpr bool may_inhibit = false;
 template< class E >
 static constexpr bool listened = false;
 template< class E >
 static constexpr int fixed = 0;
 template< class... A >
 constexpr explicit NoStatic( A &... ) {
  static_assert( sizeof...( A ) == 0 ,
		 "ADS: observers given to a subject with no static part" );
  }
 template< class E >
 [[nodiscard]] constexpr bool live( void ) const {
  return( false );
  }
 [[nodiscard]] constexpr std::uint64_t wanted( void ) const { return( 0 ); }
 template< class E , bool T >
 constexpr void deliver( const E & , Trail & ) { }
 template< class E , class Inv >
 constexpr void undo( const Inv & , const Trail & ) noexcept { }
 template< class E >
 [[nodiscard]] constexpr bool prepare( const E & ) const {
  return( true );
  }
 template< class S >
 [[nodiscard]] constexpr bool audit( const S & ) const {
  return( true );
  }
 template< class Var >
 constexpr void deliverGroup( std::span< const Var > , std::uint64_t ,
			      const Group & , std::vector< Var > & ,
			      std::vector< Var > & , Trail & ) { }
 constexpr void heal( void ) noexcept { }
 [[nodiscard]] std::exception_ptr fault( void ) noexcept {
  return( std::exception_ptr() );
  }
 };

/// the static observers `X...` of a structure of the events `L` and of
/// the observed object `Obs`
template< class L , class Obs , class... X >
class StaticSet
{

 static constexpr std::size_t N = sizeof...( X );
 using Objects = std::tuple< typename held< X >::object &... >;
 template< std::size_t I >
 using Xi = std::tuple_element_t< I , std::tuple< X... > >;
 template< std::size_t I >
 using Oi = typename held< Xi< I > >::object;
 template< std::size_t I >
 using Ai = typename held< Xi< I > >::adapter;

 static constexpr bool may_leave =
   ( kinds_of< typename held< X >::adapter , typename held< X >::object ,
	       L >::keep ||
     ... );

 /// whether the observer I may be kept from hearing [see `inhibitable`]
 template< std::size_t I >
 static constexpr bool inh = inhibitable< Oi< I > >;

 public:
 /// the number of the observers
 static constexpr std::size_t count = N;
 /// whether some observer may be kept from hearing
 static constexpr bool may_inhibit =
   ( inhibitable< typename held< X >::object > || ... );

 template< class E >
 static constexpr bool listened =
   ( calls< typename held< X >::adapter , typename held< X >::object , E > ||
     ... );

 /// whether an observer wants `E` always (2: it calls `on()` for it, has
 /// no mask and never leaves), may want it (1) or never does (0)
 template< class E >
 static constexpr int fixed = [] {
  int f = 0;
  ( ( f = std::max(
	f ,
	! calls< typename held< X >::adapter , typename held< X >::object , E >
	  ? 0
	: ( ! calls_mask< typename held< X >::adapter ,
			  typename held< X >::object > &&
	    ! may_leave && ! inhibitable< typename held< X >::object > )
	  ? 2
	  : 1 ) ) ,
    ... );
  return( f );
  }();

 template< class... A >
 explicit StaticSet( A &... a ) : f_o( a... ) {
  static_assert( N <= 64 , "ADS: at most 64 static observers" );
  ( check< typename held< X >::adapter , typename held< X >::object , L >() ,
    ... );
  ( checkTiming< Obs , typename held< X >::object >() , ... );
  checkOrder( std::make_index_sequence< N >() );
  }

 /// whether the observer I wants E now
 template< std::size_t I , class E >
 [[nodiscard]] bool wants( void ) const {
  if constexpr( ! calls< Ai< I > , Oi< I > , E > )
   return( false );
  else {
   bool w = true;
   if constexpr( calls_mask< Ai< I > , Oi< I > > )
    w = ( Ai< I >::mask( std::get< I >( f_o ) ) >> index_v< E , L > )&1u;
   if constexpr( may_leave )
    w = w && ! f_off.off( I );
   if constexpr( inh< I > )
    w = w && ! f_as.off( I );
   return( w );
   }
  }

 template< class E >
 [[nodiscard]] bool live( void ) const {
  return( [ & ]< std::size_t... I >( std::index_sequence< I... > ) {
   return( ( wants< I , E >() || ... ) );
   }( std::make_index_sequence< N >() ) );
  }

 /// the kinds wanted now by someone, as bits
 [[nodiscard]] std::uint64_t wanted( void ) const {
  return( [ & ]< std::size_t... I >( std::index_sequence< I... > ) {
   return( ( wantedBy< I >() | ... | std::uint64_t( 0 ) ) );
   }( std::make_index_sequence< N >() ) );
  }

 template< class E , bool T >
 void deliver( const E & e , Trail & t ) {
  [ & ]< std::size_t... I >( std::index_sequence< I... > ) {
   ( step< I , T >( e , t ) , ... );
   }( std::make_index_sequence< N >() );
  }

 template< class E , class Inv >
 void undo( const Inv & e , const Trail & t ) noexcept {
  std::uint64_t leave = 0;
  [ & ]< std::size_t... I >( std::index_sequence< I... > ) {
   ( back< N - 1 - I , E >( e , t , leave ) , ... );
   }( std::make_index_sequence< N >() );
  if constexpr( may_leave )
   for( std::size_t i = 0 ; i < N ; ++i )
    if( ( leave >> i ) & 1u )
     f_off.set( i );
  }

 template< class E >
 [[nodiscard]] bool prepare( const E & e ) const {
  return( [ & ]< std::size_t... I >( std::index_sequence< I... > ) {
   return( ( prepareOne< I >( e ) && ... ) );
   }( std::make_index_sequence< N >() ) );
  }

 template< class S >
 [[nodiscard]] bool audit( const S & s ) const {
  return( [ & ]< std::size_t... I >( std::index_sequence< I... > ) {
   return( ( auditOne< I >( s ) && ... ) );
   }( std::make_index_sequence< N >() ) );
  }

 /// the net events \f$ C \f$ of a batch to every observer, with the
 /// scratch \f$ \mathit{tmp} \f$ and \f$ \mathit{ord} \f$ of the
 /// subject [see `groupOne()`]; an observer that throws is marked as
 /// missed, the others are told all the same, and \f$ t \f$ is failed
 template< class Var >
 void deliverGroup( std::span< const Var > C , std::uint64_t kinds ,
		    const Group & g , std::vector< Var > & tmp ,
		    std::vector< Var > & ord , Trail & t ) {
  [ & ]< std::size_t... I >( std::index_sequence< I... > ) {
   ( guardOne< I >(
       t , [ & ]( void ) { groupOne< I >( C , kinds , g , tmp , ord ); } ) ,
     ... );
   }( std::make_index_sequence< N >() );
  }

 /// `Rebuilt` to each observer marked as missed that hears it, which is
 /// then no longer missed; one that throws again stays missed
 void heal( void ) noexcept {
  if( f_miss != 0 ) [[unlikely]]
   [ & ]< std::size_t... I >( std::index_sequence< I... > ) {
    ( healOne< I >() , ... );
    }( std::make_index_sequence< N >() );
  }

 /// the first exception of an observer since the last call, if any
 [[nodiscard]] std::exception_ptr fault( void ) noexcept {
  return( std::exchange( f_fault , nullptr ) );
  }

 /// whether the observer \f$ i \f$ missed events, by an exception of its
 /// own, with no `Rebuilt` since
 [[nodiscard]] bool missed( std::size_t i ) const {
  return( ( f_miss >> i ) & 1u );
  }

 /// the observer \f$ i \f$ no longer missed, e.g., brought up to date by
 /// the caller
 void clearMissed( std::size_t i ) { f_miss &= ~( std::uint64_t( 1 ) << i ); }

 [[nodiscard]] Counts counts( std::size_t i ) const {
  return( f_counts.at( i ) );
  }

 /// the index of the observer at \f$ p \f$ that may be kept from
 /// hearing, \f$ N \f$ if none is
 [[nodiscard]] std::size_t indexOf( const void * p ) const {
  std::size_t r = N;
  [ & ]< std::size_t... I >( std::index_sequence< I... > ) {
   ( ( r = ( inh< I > && ( r == N ) &&
	     ( addressOf( std::get< I >( f_o ) ) == p ) )
	     ? I
	     : r ) ,
     ... );
   }( std::make_index_sequence< N >() );
  return( r );
  }

 /// the observers kept from hearing, as bits
 [[nodiscard]] std::uint64_t inhibited( void ) const {
  return( f_as.word() );
  }

 /// the observer \f$ i \f$ kept from hearing (\f$ \mathit{on} \f$) or
 /// not
 void inhibit( std::size_t i , bool on ) {
  if( on )
   f_as.set( i );
  else
   f_as.reset( i );
  }

 /// the kinds that the observer \f$ i \f$ wants, were it not kept
 [[nodiscard]] std::uint64_t wantedOf( std::size_t i ) const {
  std::uint64_t m = 0;
  [ & ]< std::size_t... I >( std::index_sequence< I... > ) {
   ( ( m = ( I == i ) ? wantedBy< I , true >() : m ) , ... );
   }( std::make_index_sequence< N >() );
  return( m );
  }

 /// the net events \f$ C \f$ of a batch to the observer \f$ i \f$
 /// alone, were it not kept
 template< class Var >
 void deliverGroupTo( std::size_t i , std::span< const Var > C ,
		      std::uint64_t kinds , const Group & g ,
		      std::vector< Var > & tmp , Trail & t ) {
  std::vector< Var > ord;
  [ & ]< std::size_t... I >( std::index_sequence< I... > ) {
   ( ( I == i ? guardOne< I >( t ,
			       [ & ]( void ) {
				groupOne< I , true >( C , kinds , g , tmp ,
						      ord );
			        } )
	      : void() ) ,
     ... );
   }( std::make_index_sequence< N >() );
  }

 private:
 /// the kinds that the observer I wants now (with `Held`, were it not
 /// kept from hearing)
 template< std::size_t I , bool Held = false >
 [[nodiscard]] std::uint64_t wantedBy( void ) const {
  std::uint64_t m = kinds_of< Ai< I > , Oi< I > , L >::value;
  if constexpr( calls_mask< Ai< I > , Oi< I > > )
   m &= Ai< I >::mask( std::get< I >( f_o ) );
  if constexpr( may_leave )
   if( f_off.off( I ) )
    m = 0;
  if constexpr( inh< I > && ! Held )
   if( f_as.off( I ) )
    m = 0;
  return( m );
  }

 /// \f$ f() \f$, the delivery to the observer I: if it throws, the
 /// observer is marked as missed, the first exception kept and \f$ t \f$
 /// failed, so that the next observers are told all the same
 template< std::size_t I , class F >
 void guardOne( Trail & t , F && f ) {
  try {
   f();
   }
  catch( ... ) {
   if( ! f_off.off( I ) )  // one that left is not missed
    f_miss |= std::uint64_t( 1 ) << I;
   noteFault( f_fault , t );
   }
  }

 /// \f$ e \f$ to the observer I, if it wants it: with \f$ T \f$ (the
 /// strong guarantee) its exception goes on at once, else it is kept
 /// [see `guardOne()`] and the next observers are told
 template< std::size_t I , bool T , class E >
 void step( const E & e , Trail & t ) {
  if constexpr( calls< Ai< I > , Oi< I > , E > ) {
   if( ! wants< I , E >() )
    return;
   f_counts.event( I );
   if constexpr( std::is_same_v< E , Rebuilt > )
    f_counts.rebuild( I );
   const auto one = [ & ]( void ) {
    if constexpr( calls_keep< Ai< I > , Oi< I > , E > ) {
     if( Ai< I >::one( std::get< I >( f_o ) , e ) == Keep::Detach )
      f_off.set( I );
     }
    else
     Ai< I >::one( std::get< I >( f_o ) , e );
    };
   if constexpr( T ) {
    one();
    t.st |= std::uint64_t( 1 ) << I;
    }
   else
    guardOne< I >( t , one );
   }
  }

 /// `Rebuilt` to the observer I if it is missed and hears it
 template< std::size_t I >
 void healOne( void ) noexcept {
  if constexpr( calls< Ai< I > , Oi< I > , Rebuilt > ) {
   if( ( ( f_miss >> I ) & 1u ) == 0 )
    return;
   if( ! wants< I , Rebuilt >() )
    return;
   try {
    f_counts.event( I );
    f_counts.rebuild( I );
    if constexpr( calls_keep< Ai< I > , Oi< I > , Rebuilt > ) {
     if( Ai< I >::one( std::get< I >( f_o ) , Rebuilt{} ) == Keep::Detach )
      f_off.set( I );
     }
    else
     Ai< I >::one( std::get< I >( f_o ) , Rebuilt{} );
    f_miss &= ~( std::uint64_t( 1 ) << I );
    }
   catch( ... ) {
    }  // still missed
   }
  }

 /// the inverse \f$ e \f$ to the observer I if it was told the event:
 /// one that has no `on()` for it (or no inverse, `NoInverse`) is marked
 /// as missed, so that it gets `Rebuilt` [see `heal()`]
 template< std::size_t I , class E , class Inv >
 void back( [[maybe_unused]] const Inv & e , const Trail & t ,
	    [[maybe_unused]] std::uint64_t & leave ) noexcept {
  if( ( ( t.st >> I ) & 1u ) == 0 )
   return;
  if( f_off.off( I ) )
   return;  // it left at the event, as a dynamic one that left
  if constexpr( std::is_same_v< Inv , detail::NoInverse > ||
		! calls< Ai< I > , Oi< I > , Inv > )
   f_miss |= std::uint64_t( 1 ) << I;
  else {
   try {
    if constexpr( calls_keep< Ai< I > , Oi< I > , Inv > ) {
     if( Ai< I >::one( std::get< I >( f_o ) , e ) == Keep::Detach )
      leave |= std::uint64_t( 1 ) << I;
     }
    else
     Ai< I >::one( std::get< I >( f_o ) , e );
    }
   catch( ... ) {
    f_miss |= std::uint64_t( 1 ) << I;  // the first exception wins
    }
   }
  }

 template< std::size_t I , class E >
 [[nodiscard]] bool prepareOne( const E & e ) const {
  if constexpr( calls_prepare< Ai< I > , Oi< I > , E > ) {
   if( ! wants< I , E >() )
    return( true );
   return( Ai< I >::prepare( std::get< I >( f_o ) , e ) );
   }
  else
   return( true );
  }

 template< std::size_t I , class S >
 [[nodiscard]] bool auditOne( const S & s ) const {
  if constexpr( inh< I > )
   if( f_as.off( I ) )
    return( true );  // kept from hearing: behind on purpose
  if( ( f_miss >> I ) & 1u )
   return( true );  // missed events: behind, and known to be
  if constexpr( calls_audit< Ai< I > , Oi< I > , S > )
   return( Ai< I >::audit( std::get< I >( f_o ) , s ) );
  else
   return( true );
  }

 /// the net events \f$ C_0 \f$ to the observer I: \f$ \mathit{tmp} \f$
 /// holds those of the kinds it wants, \f$ \mathit{ord} \f$ the erasures
 /// first, if it asks them, both cleared and filled again here, so that
 /// the subject keeps them from one batch to the next
 template< std::size_t I , bool Held = false , class Var >
 void groupOne( std::span< const Var > C0 , std::uint64_t kinds ,
		const Group & g , std::vector< Var > & tmp ,
		std::vector< Var > & ord ) {
  const std::uint64_t m = wantedBy< I , Held >();
  if( ( m & kinds ) == 0 )
   return;
  std::span< const Var > C = C0;
  if constexpr( erasing_first< Oi< I > > ) {
   byRole< L >( C0 , ord );
   C = std::span< const Var >( ord );
   }
  auto & o = std::get< I >( f_o );
  f_counts.group( I );
  if constexpr( calls_policy< Ai< I > , Oi< I > > )
   if( Ai< I >::early( o , eventsFor( C , m , ( kinds & ~m ) == 0 ) , g ) ) {
    rebuiltOne< I >( g );  // Rebuilt instead of the events
    return;
    }
  bool ends = true;
  if constexpr( calls_group< Ai< I > , Oi< I > > )
   ends = beginGroup( addressOf( o ) , &endOf< I > ,
		      [ & ]( void ) { Ai< I >::begin( o , g ); } );
  bool leave = false;
  // group_end() also when an on() throws, outside a channel (which ends
  // the groups it began itself)
  const EndOnThrow closing(
    ( calls_group< Ai< I > , Oi< I > > && ends ) ? &endOf< I > : nullptr ,
    addressOf( o ) );
  if constexpr( calls_span< Ai< I > , Oi< I > , Var > ) {
   if( ( kinds & ~m ) == 0 )
    Ai< I >::many( o , C );
   else {
    tmp.clear();
    for( const auto & e : C )
     if( ( m >> e.index() ) & 1u )
      tmp.push_back( e );
    Ai< I >::many( o , std::span< const Var >( tmp ) );
    }
   }
  else {
   std::size_t i = 0;
   try {
    while( i < C.size() ) {
     const std::size_t k = C[ i ].index();
     std::size_t j = i + 1;
     while( ( j < C.size() ) && ( C[ j ].index() == k ) )
      ++j;
     if( ( m >> k ) & 1u )
      visitKind< L >( k , [ & ]< class E >() {
       if constexpr( calls< Ai< I > , Oi< I > , E > )
	giveRun< Ai< I > , Oi< I > , E >( o , C.subspan( i , j - i ) , leave );
       } );
     i = j;
     }
    }
   catch( ... ) {
    if constexpr( may_leave )
     if( leave )
      f_off.set( I );  // it asked to leave before it threw
    throw;
    }
   }
  closing.dismiss();
  if constexpr( calls_group< Ai< I > , Oi< I > > )
   if( ends )
    Ai< I >::end( o );
  if constexpr( may_leave )
   if( leave )
    f_off.set( I );
  }

 template< std::size_t I >
 ADS_COLD_PATH void rebuiltOne( const Group & g ) {
  auto & o = std::get< I >( f_o );
  f_counts.rebuild( I );
  bool ends = true;
  if constexpr( calls_group< Ai< I > , Oi< I > > )
   ends = beginGroup( addressOf( o ) , &endOf< I > ,
		      [ & ]( void ) { Ai< I >::begin( o , g ); } );
  {
   const EndOnThrow closing(
     ( calls_group< Ai< I > , Oi< I > > && ends ) ? &endOf< I > : nullptr ,
     addressOf( o ) );
   Ai< I >::rebuilt( o );
   closing.dismiss();
   }
  if constexpr( calls_group< Ai< I > , Oi< I > > )
   if( ends )
    Ai< I >::end( o );
  }

 /// `group_end()` of the observer I at \f$ p \f$, for a channel
 template< std::size_t I >
 static void endOf( void * p ) {
  if constexpr( calls_group< Ai< I > , Oi< I > > )
   Ai< I >::end( *static_cast< Oi< I > * >( p ) );
  }

 template< std::size_t... I >
 static constexpr void checkOrder( std::index_sequence< I... > ) {
  ( checkDeps< I >() , ... );
  }

 template< std::size_t I >
 static constexpr void checkDeps( void ) {
  if constexpr( requires { typename Oi< I >::depends_on; } )
   static_assert( precede< I >( typename Oi< I >::depends_on() ) ,
		  "ADS: a static observer precedes one it depends on" );
  }

 template< std::size_t I , class... D >
 static constexpr bool precede( list< D... > ) {
  return( ( before< I , D >() && ... ) );
  }

 template< std::size_t I , class D >
 static constexpr bool before( void ) {
  return( []< std::size_t... J >( std::index_sequence< J... > ) {
   return( ( std::is_same_v< Oi< J > , D > || ... ) );
   }( std::make_index_sequence< I >() ) );
  }

 Objects f_o;
 ADS_NO_UNIQUE_ADDRESS OffBits< may_leave > f_off;
 StaticCounts< N > f_counts;
 /// the observers kept from hearing, kept only if one may be
 ADS_NO_UNIQUE_ADDRESS OffBits< may_inhibit > f_as;
 /// the observers that missed events by an exception of their own, with
 /// no `Rebuilt` since, as bits
 std::uint64_t f_miss = 0;
 std::exception_ptr f_fault;  ///< the first exception not yet taken

 };  // end( class StaticSet )

/// the part of a subject with no dynamic observers
template< class L >
struct NoSlots
{
 static constexpr bool slots = false;
 template< class E >
 static constexpr bool listened = false;
 template< class E >
 [[nodiscard]] constexpr bool live( void ) const {
  return( false );
  }
 [[nodiscard]] constexpr std::uint64_t wanted( void ) const { return( 0 ); }
 template< class E , bool T >
 constexpr void deliver( const E & , Trail & ) { }
 template< class E , class Inv >
 constexpr void undo( const Inv & , const Trail & ) noexcept { }
 template< class E >
 [[nodiscard]] constexpr bool prepare( const E & ) const {
  return( true );
  }
 template< class S >
 [[nodiscard]] constexpr bool audit( const S & ) const {
  return( true );
  }
 template< class Var >
 constexpr void deliverGroup( std::span< const Var > , std::uint64_t ,
			      const Group & , std::vector< Var > & ,
			      std::vector< Var > & , Trail & ) { }
 constexpr bool heal( void ) noexcept { return( false ); }
 constexpr void tidy( void ) { }
 [[nodiscard]] std::exception_ptr fault( void ) noexcept {
  return( std::exception_ptr() );
  }
 };

/// the dynamic observers of a structure of the events `L` and of the
/// observed object `Obs`, each in a slot of erased type, told in the order
/// of their attachment; the number of a detached observer is given again
/// to the next one attached, so that the slots are at most the observers
/// attached at once, and an event costs the observers attached now, not
/// all those ever attached
template< class L , class Obs >
class Slots
{

 static constexpr std::size_t K = L::size;
 using Var = variant_t< L >;

 /// an observer, its type erased: one function per kind of event
 struct Slot
 {
  void * o = nullptr;      ///< the observer, null if gone
  std::uint64_t mask = 0;  ///< the kinds it wants
  /// its `on( e )` of each kind, which keeps its exception in the third
  /// argument, if empty, and throws nothing
  std::array< Told ( * )( void * , const void * , std::exception_ptr & ) , K >
    one{};
  /// its `prepare( e )` of each kind
  std::array< bool ( * )( const void * , const void * ) , K > prep{};
  /// a run of events of each kind
  std::array< void ( * )( void * , std::span< const Var > , bool & ) ,
	      K > run{};
  /// its `on( s )` of the variant
  void ( *all )( void * , std::span< const Var > ) = nullptr;
  /// its group hooks
  void ( *begin )( void * , const Group & ) = nullptr;
  void ( *end )( void * ) = nullptr;  ///< its `group_end()`
  /// its `audit( s )`
  bool ( *audit )( const void * , const void * ) = nullptr;
  /// whether its policy wants `Rebuilt` instead of \f$ k \f$ events
  bool ( *early )( void * , std::size_t , const Group & ) = nullptr;
  void ( *rebuilt )( void * ) = nullptr;  ///< its `Rebuilt`
  bool byRole = false;     ///< whether it takes the erasures first
  Counts counts;           ///< its counts
  int as = 0;              ///< the guards that keep it from hearing
  std::uint64_t held = 0;  ///< its mask, set aside while it is kept
  /// whether it missed events by an exception of its own, with no
  /// `Rebuilt` since
  bool missed = false;
  /// whether it is the slot of an observer gone while guards kept it,
  /// out of the observers and not yet free, until its last guard ends
  bool parked = false;
  };

 public:
 static constexpr bool slots = true;

 template< class E >
 static constexpr bool listened = contains_v< E , L >;

 template< class E >
 [[nodiscard]] bool live( void ) const {
  return( ( f_mask >> index_v< E , L > )&1u );
  }

 [[nodiscard]] std::uint64_t wanted( void ) const { return( f_mask ); }

 template< class A , class D >
 int attach( D & o );

 /// detaches the observer number \f$ \mathit{id} \f$: its slot made free
 /// at once with \f$ \mathit{now} \f$, else left to `tidy()`, e.g.,
 /// while a delivery reads the slots
 void detach( int id , bool now = true );

 /// the slots of the observers gone since the last `prune()` made free:
 /// none of them is freed while a delivery runs, since the delivery reads
 /// the list of the observers by position
 void tidy( void ) {
  if( f_gone ) [[unlikely]]
   prune();
  }

 [[nodiscard]] bool attached( int id ) const {
  return( ( id >= 0 ) && ( id < int( f_s.size() ) ) &&
	   ( f_s[ std::size_t( id ) ].o != nullptr ) );
  }

 template< class E , bool T >
 ADS_LEVEL_TAG void deliver( const E & e , Trail & t );

 template< class E , class Inv >
 void undo( const Inv & inv , const Trail & t ) noexcept;

 template< class E >
 [[nodiscard]] bool prepare( const E & e ) const;

 template< class S >
 [[nodiscard]] bool audit( const S & s ) const;

 void deliverGroup( std::span< const Var > C , std::uint64_t kinds ,
		    const Group & g , std::vector< Var > & tmp ,
		    std::vector< Var > & ord , Trail & t );

 [[nodiscard]] Counts counts( int id ) const {
  return( f_s[ std::size_t( id ) ].counts );
  }

 /// `Rebuilt` to each observer marked as missed that hears it, which is
 /// then no longer missed; one that throws again stays missed; whether
 /// one left, its slot left to `tidy()`
 ADS_LEVEL_TAG bool heal( void ) noexcept;

 /// the first exception of an observer since the last call, if any
 [[nodiscard]] std::exception_ptr fault( void ) noexcept {
  return( std::exchange( f_fault , nullptr ) );
  }

 /// whether the observer number \f$ \mathit{id} \f$ missed events, by
 /// an exception of its own, with no `Rebuilt` since
 [[nodiscard]] bool missed( int id ) const {
  return( attached( id ) && f_s[ std::size_t( id ) ].missed );
  }

 /// the observer number \f$ \mathit{id} \f$ no longer missed, e.g.,
 /// brought up to date by the caller
 void clearMissed( int id ) { f_s[ std::size_t( id ) ].missed = false; }

 /// the slots, those of the observers attached and the free ones: at most
 /// the observers attached at once
 [[nodiscard]] std::size_t capacity( void ) const { return( f_s.size() ); }

 /// the observer number \f$ \mathit{id} \f$ kept from hearing
 /// (\f$ \mathit{on} \f$), its mask set aside, or a guard of it
 /// released, its mask given back when none is left
 ADS_LEVEL_TAG void inhibit( int id , bool on );

 /// the numbers of the observers kept from hearing, in \f$ \mathit{out}
 /// \f$
 void inhibited( std::vector< int > & out ) const {
  if( f_kept > 0 )
   for( const auto i : f_on )
    if( f_s[ i ].as > 0 )
     out.push_back( int( i ) );
  }

 /// the kinds that the observer number \f$ \mathit{id} \f$ wants, were
 /// it not kept
 [[nodiscard]] std::uint64_t wantedOf( int id ) const {
  const Slot & s = f_s[ std::size_t( id ) ];
  return( s.o == nullptr ? 0 : s.as > 0 ? s.held : s.mask );
  }

 /// the net events \f$ C \f$ of a batch to the observer number
 /// \f$ \mathit{id} \f$ alone, were it not kept
 void deliverGroupTo( int id , std::span< const Var > C , std::uint64_t kinds ,
		      const Group & g , std::vector< Var > & tmp , Trail & t );

 private:
 /// the net events \f$ C_0 \f$ to the slot number \f$ \mathit{id} \f$,
 /// with its mask \f$ m \f$ (\f$ \mathit{ord} \f$ the erasures first,
 /// made once if asked), the slot read again after each call of the
 /// observer, which may attach another one; whether it left
 ADS_LEVEL_TAG bool groupSlot( std::uint32_t id , std::uint64_t m ,
			       std::span< const Var > C0 ,
			       std::vector< Var > & ord , std::uint64_t kinds ,
			       const Group & g , std::vector< Var > & tmp );

 /// the functions of the kind I of the observer D called through A
 template< class A , class D , std::size_t I >
 static void fill( Slot & s );

 /// the union of the masks
 void remask( void );

 /// the slots of the observers gone (by `Keep::Detach`) made free, and the
 /// union of the masks
 void prune( void );

 std::vector< Slot > f_s;  ///< the slots, by number
 /// the numbers of the observers attached, in the order of attachment
 std::vector< std::uint32_t > f_on;
 std::vector< std::uint32_t > f_free;  ///< the numbers of the free slots
 std::uint64_t f_mask = 0;             ///< the union of their masks
 std::size_t f_kept = 0;               ///< the slots kept from hearing
 std::exception_ptr f_fault;           ///< the first exception not taken
 bool f_gone = false;                  ///< whether some slot awaits prune()

 };  // end( class Slots )

/// the net effect of the events \f$ B \f$ of a list with events of inner
/// blocks, the inner blocks first when `heights` holds [see Modification.tpp]
template< class L >
std::vector< variant_t< L > >
coalesceBlocks( std::span< const variant_t< L > > B , bool heights );

/// the part of a subject with no observers of its inner blocks
struct NoBlockSlots
{
 [[nodiscard]] constexpr std::uint64_t wanted( void ) const { return( 0 ); }
 template< class E >
 [[nodiscard]] constexpr bool live( void ) const {
  return( false );
  }
 template< class E , bool T >
 constexpr void deliver( const E & , Trail & ) { }
 constexpr void rebuilt( Trail & ) { }
 template< class E >
 [[nodiscard]] constexpr bool prepare( const E & ) const {
  return( true );
  }
 template< class S >
 [[nodiscard]] constexpr bool audit( const S & ) const {
  return( true );
  }
 template< class E , class Inv >
 constexpr void undo( const E & , const Inv & , const Trail & ) noexcept { }
 template< class Var >
 constexpr void deliverGroup( std::span< const Var > , const Group & ,
			      Trail & ) { }
 constexpr bool heal( void ) noexcept { return( false ); }
 constexpr void tidy( void ) { }
 [[nodiscard]] std::exception_ptr fault( void ) noexcept {
  return( std::exception_ptr() );
  }
 };

/// the observers of the inner blocks of a structure of the events `L`
/// (with events of inner blocks), attached to one block, by its tag and its
/// index: a table of the slots of each tag by index, so that an event of a
/// block reaches the observers of that block alone, by one probe, as the
/// events of its list (the tag and the index left out)
template< class L , class Obs = void >
class BlockSlots
{

 using Tags = typename tags< L >::type;
 template< class T >
 using BL = typename block< T , L >::type;
 template< class T >
 using Table = std::unordered_map< std::size_t , Slots< BL< T > , Obs > >;

 template< class T >
 struct tables;

 template< class... T >
 struct tables< list< T... > >
 {
  using type = std::tuple< Table< T >... >;
  };

 /// the index of an event of the block T as the key of the table
 template< class X >
 static std::size_t keyOf( const X & x ) {
  if constexpr( indexed_v< typename X::tag > )
   return( x.at );
  else
   return( 0 );
  }

 /// the tag (its position in Tags, their number if none) and the index of
 /// the event \f$ x \f$
 static std::pair< std::size_t , std::size_t >
 blockOf( const variant_t< L > & x ) {
  using P = std::pair< std::size_t , std::size_t >;
  return( std::visit(
    []( const auto & e ) -> P {
     using E = std::decay_t< decltype( e ) >;
     if constexpr( inner_v< E > )
      return( P( index_v< typename E::tag , Tags > , keyOf( e ) ) );
     else
      return( P( Tags::size , 0 ) );
     } ,
    x ) );
  }

 /// the kinds of L of the kinds of the list of the block T in the mask m
 template< class T >
 static std::uint64_t outer( std::uint64_t m ) {
  return( [ & ]< class... E >( list< E... > * ) {
   std::uint64_t r = 0;
   std::size_t j = 0;
   ( ( r |= ( ( m >> j ) & 1u )
	      ? ( std::uint64_t( 1 ) << index_v< Inner< T , E > , L > )
	      : 0 ,
       ++j ) ,
     ... );
   return( r );
   }( static_cast< BL< T > * >( nullptr ) ) );
  }

/*--------------------------------------------------------------------------*/
 public:
 /// the kinds of L wanted by some observer of a block, as bits
 [[nodiscard]] std::uint64_t wanted( void ) const { return( f_mask ); }

 /// whether some observer of a block wants `E`
 template< class E >
 [[nodiscard]] bool live( void ) const {
  return( ( f_mask >> index_v< E , L > )&1u );
  }

 /// attaches the observer \f$ o \f$, called through `A`, to the block of
 /// tag `T` and index \f$ \mathit{at} \f$, and gives its number there
 template< class T , class A , class D >
 int attach( std::size_t at , D & o ) {
  auto & s = std::get< index_v< T , Tags > >( f_t )[ at ];
  const int id = s.template attach< A >( o );
  remask();
  return( id );
  }

 /// detaches the observer number \f$ \mathit{id} \f$ of the block of tag
 /// `T` and index \f$ \mathit{at} \f$, its slot made free at once with
 /// \f$ \mathit{now} \f$ [see `Slots::detach()`]
 template< class T >
 ADS_LEVEL_TAG void detach( std::size_t at , int id , bool now = true ) {
  auto & t = std::get< index_v< T , Tags > >( f_t );
  const auto it = t.find( at );
  ADS_PRE( ( it != t.end() ) && it->second.attached( id ) );
  it->second.detach( id , now );
  remask();
  }

 /// the slots of the observers gone made free in every block [see
 /// `Slots::tidy()`]
 void tidy( void ) {
  [ & ]< class... T >( list< T... > * ) {
   ( tidyTag< T >() , ... );
   }( static_cast< Tags * >( nullptr ) );
  remask();
  }

 /// whether the observer number \f$ \mathit{id} \f$ of the block of tag
 /// `T` and index \f$ \mathit{at} \f$ is attached
 template< class T >
 [[nodiscard]] bool attached( std::size_t at , int id ) const {
  const auto & t = std::get< index_v< T , Tags > >( f_t );
  const auto it = t.find( at );
  return( ( it != t.end() ) && it->second.attached( id ) );
  }

 /// \f$ x \f$, an event of a block, to the observers of that block that
 /// want it, as its event, with the strong guarantee if \f$ S \f$ [see
 /// `Slots::deliver()`]
 template< class E , bool S >
 void deliver( const E & x , Trail & t ) {
  if constexpr( inner_v< E > ) {
   using T = typename E::tag;
   auto & tab = std::get< index_v< T , Tags > >( f_t );
   const auto it = tab.find( keyOf( x ) );
   if( it != tab.end() )
    it->second.template deliver< typename E::event , S >( x.e , t );
   }
  else if constexpr( std::is_same_v< E , Rebuilt > )
   rebuilt( t );
  }

 /// `Rebuilt` of the structure itself, which may have changed every
 /// block: to each observer of a block that hears the `Rebuilt` of its
 /// list, as that event
 void rebuilt( Trail & t ) {
  [ & ]< class... T >( list< T... > * ) {
   ( rebuiltTag< T >( t ) , ... );
   }( static_cast< Tags * >( nullptr ) );
  }

 /// the `prepare( x.e )` of the observers of the block of \f$ x \f$, an
 /// event of a block: whether none refuses it
 template< class E >
 [[nodiscard]] bool prepare( const E & x ) const {
  if constexpr( inner_v< E > ) {
   using T = typename E::tag;
   const auto & tab = std::get< index_v< T , Tags > >( f_t );
   const auto it = tab.find( keyOf( x ) );
   return( ( it == tab.end() ) ||
	    it->second.template prepare< typename E::event >( x.e ) );
   }
  else
   return( true );
  }

 /// the `audit( s )` of the observers of every block that have one for
 /// the structure \f$ s \f$: whether each holds
 template< class S >
 [[nodiscard]] bool audit( const S & s ) const {
  bool ok = true;
  [ & ]< class... T >( list< T... > * ) {
   ( ( ok = ok && auditTag< T >( s ) ) , ... );
   }( static_cast< Tags * >( nullptr ) );
  return( ok );
  }

 /// `Rebuilt` of its block to each observer marked as missed [see
 /// `Slots::heal()`]; whether one left
 bool heal( void ) noexcept {
  bool gone = false;
  [ & ]< class... T >( list< T... > * ) {
   ( ( gone = healTag< T >() || gone ) , ... );
   }( static_cast< Tags * >( nullptr ) );
  return( gone );
  }

 /// the first exception of an observer of a block since the last call
 [[nodiscard]] std::exception_ptr fault( void ) noexcept {
  std::exception_ptr x;
  [ & ]< class... T >( list< T... > * ) {
   ( faultTag< T >( x ) , ... );
   }( static_cast< Tags * >( nullptr ) );
  return( x );
  }

 /// the inverse \f$ x \f$ of \f$ e \f$, an event of a block, to the
 /// observers of that block already told; with no inverse (`NoInverse`)
 /// they are marked as missed [see `Slots::undo()`]
 template< class E , class Inv >
 void undo( const E & e , const Inv & x , const Trail & t ) noexcept {
  if constexpr( inner_v< E > ) {
   using T = typename E::tag;
   auto & tab = std::get< index_v< T , Tags > >( f_t );
   const auto it = tab.find( keyOf( e ) );
   if( it == tab.end() )
    return;
   if constexpr( inner_v< Inv > )
    it->second.template undo< typename E::event >( x.e , t );
   else
    it->second.template undo< typename E::event >( detail::NoInverse() , t );
   }
  }

 /// the net events \f$ C \f$ of a batch, in which the events of each block
 /// are contiguous, to the observers of each block, as one group of the
 /// events of its list
 void deliverGroup( std::span< const variant_t< L > > C , const Group & g ,
		    Trail & t );

 private:
 template< class T >
 bool healTag( void ) noexcept {
  bool gone = false;
  for( auto & x : std::get< index_v< T , Tags > >( f_t ) )
   gone = x.second.heal() || gone;
  return( gone );
  }

 template< class T >
 void tidyTag( void ) {
  for( auto & x : std::get< index_v< T , Tags > >( f_t ) )
   x.second.tidy();
  }

 template< class T >
 void faultTag( std::exception_ptr & e ) noexcept {
  for( auto & x : std::get< index_v< T , Tags > >( f_t ) )
   if( auto y = x.second.fault(); y && ! e )
    e = std::move( y );
  }

 /// the union of the masks of the blocks, as kinds of L
 void remask( void ) {
  f_mask = 0;
  [ & ]< class... T >( list< T... > * ) {
   ( remaskTag< T >() , ... );
   }( static_cast< Tags * >( nullptr ) );
  }

 template< class T >
 void remaskTag( void ) {
  for( const auto & x : std::get< index_v< T , Tags > >( f_t ) ) {
   const std::uint64_t m = x.second.wanted();
   f_mask |= outer< T >( m );
   // the Rebuilt of the structure itself, which reaches the block
   if constexpr( contains_v< Rebuilt , L > && contains_v< Rebuilt , BL< T > > )
    if( ( m >> index_v< Rebuilt , BL< T > > )&1u )
     f_mask |= std::uint64_t( 1 ) << index_v< Rebuilt , L >;
   }
  }

 template< class T >
 void rebuiltTag( Trail & t ) {
  if constexpr( contains_v< Rebuilt , BL< T > > )
   for( auto & x : std::get< index_v< T , Tags > >( f_t ) )
    x.second.template deliver< Rebuilt , false >( Rebuilt() , t );
  }

 template< class T , class S >
 [[nodiscard]] bool auditTag( const S & s ) const {
  for( const auto & x : std::get< index_v< T , Tags > >( f_t ) )
   if( ! x.second.audit( s ) )
    return( false );
  return( true );
  }

 typename tables< Tags >::type f_t;  ///< the slots of each tag by index
 std::uint64_t f_mask = 0;           ///< the union of their masks
 };  // end( class BlockSlots )

/*--------------------------------------------------------------------------*/
/*------------------------------- THE SUBJECTS -----------------------------*/
/*--------------------------------------------------------------------------*/

/// the subject of `NoObservers`: no member and no code
template< class L >
struct NoSubject
{
 static constexpr bool none = true;           ///< nobody may listen
 static constexpr bool dynamic = false;       ///< no attachment
 static constexpr bool collects = false;      ///< no buffer of a batch
 using modifications = L;                     ///< the events
 static constexpr bool root_dynamic = false;  ///< no attachment
 template< class E >
 static constexpr int fixed = 0;
 template< class X >
 using rooted = X;
 using root_modifications = L;
 [[nodiscard]] constexpr const std::uint64_t * rootWord( void ) const {
  return( nullptr );
  }
 template< class E >
 [[nodiscard]] constexpr bool liveStatic( void ) const {
  return( false );
  }
 constexpr void derived( void ) { }
 template< class E >
 static constexpr bool listened = false;
 constexpr NoSubject( void ) = default;
 template< class E >
 [[nodiscard]] constexpr bool live( void ) const {
  return( false );
  }
 template< class E >
 [[nodiscard]] constexpr bool wants( void ) const {
  return( false );
  }
 template< class E >
 constexpr void emit( const E & ) { }
 template< class E , class U >
 constexpr void emit( const E & , U && ) { }
 template< class E >
 constexpr void tell( const E & ) { }
 template< class E , class U >
 constexpr void tell( const E & , U && ) { }
 template< class E >
 constexpr void now( const E & ) { }
 template< class E >
 constexpr void prepare( const E & ) const { }
 template< class S >
 constexpr void audit( const S & ) const { }
 constexpr void open( void ) { }
 template< class S >
 constexpr void close( const S & ) { }
 [[nodiscard]] constexpr std::size_t buffered( void ) const { return( 0 ); }
 [[nodiscard]] constexpr BatchMark mark( void ) const {
  return( BatchMark() );
  }
 [[nodiscard]] constexpr std::size_t since( const BatchMark & ) const {
  return( 0 );
  }
 constexpr void discard( std::size_t ) { }
 template< class P >
 constexpr void discard( std::size_t , P && ) { }
 constexpr void spoil( void ) { }
 constexpr void mute( bool ) { }
 template< class S >
 constexpr void unmute( const S & ) { }
 [[nodiscard]] constexpr int depth( void ) const { return( 0 ); }
 [[nodiscard]] constexpr bool muted( void ) const { return( false ); }
 [[nodiscard]] constexpr std::size_t built( void ) const { return( 0 ); }
 [[nodiscard]] constexpr std::uint64_t mask( void ) const { return( 0 ); }
 template< class E >
 [[nodiscard]] constexpr std::uint64_t revision( void ) const {
  return( 0 );
  }
 [[nodiscard]] constexpr std::uint64_t version( void ) const { return( 0 ); }
 constexpr void shrink( void ) { }
 };

/// the subject of a relay to which the outer structure does not listen and
/// that has no observers of its own: that of `NoObservers`, which takes the
/// outer subject (or a `Link` to it) and forgets it [see `Relay`]
template< class L >
struct RelayOff : NoSubject< L >
{
 /// the subject of nobody, whatever the outer subject
 template< class... A >
 constexpr explicit RelayOff( A &... ) { }
 };

template< class L >
struct HandleKey;
template< class L >
struct PushNet;
template< class L >
struct HandleHash;

/// the commutation of the runs of events of items of the list `L`: that
/// of the list among its events of items when it declares one
/// [`commute_items`, see `commute_traits`], so that an event never joins
/// the net event of its handle across one that it does not commute with,
/// else every event of items commutes with every other
template< class L >
using run_commutation =
  std::conditional_t< declares_commutation< L > , commute_items ,
		      commute_all >;

/// the table of the net events of a run of changes of one kind whose
/// handles are integers [see `coalesceRun()`]: the place of the net event
/// of each handle in the run, in open addressing by the product of the
/// handle and of \f$ 2^{64} / \phi \f$ (Fibonacci hashing), with at least
/// two places per event; each place holds the run that wrote it, so that a
/// new run empties the table in \f$ O( 1 ) \f$ (Briggs and Torczon), and
/// the table is made smaller when 16 runs in a row use less than 1/64 of
/// it, so that its memory follows the largest of the recent runs
class RunTable
{
 public:
 /// a new run of \f$ n \f$ events, the places of the last run dropped
 void open( std::size_t n ) {
  std::size_t c = 16;
  while( c < 2 * n )
   c *= 2;
  if( ( c > f_c.size() ) ||
      ( ( 64 * c < f_c.size() ) && ( ++f_small >= 16 ) ) ) {
   f_c = std::vector< Cell >( c );
   f_shift = 64 - std::countr_zero( c );
   f_run = 1;
   f_small = 0;
   return;
   }
  if( 64 * c >= f_c.size() )
   f_small = 0;
  if( ++f_run == 0 ) {  // the runs wrapped around: every place emptied
   std::fill( f_c.begin() , f_c.end() , Cell{} );
   f_run = 1;
   }
  }

 /// the place of the net event of the handle \f$ h \f$ in this run, with
 /// `fresh` true if \f$ h \f$ had none (the caller then writes it), or
 /// null if \f$ h \f$ meets more than 64 places of other handles (keys
 /// built against the hash), which the caller then coalesces otherwise
 [[nodiscard]] std::uint32_t * find( std::uint64_t h , bool & fresh ) {
  const std::size_t m = f_c.size() - 1;
  std::size_t i = std::size_t( ( h * 0x9E3779B97F4A7C15ULL ) >> f_shift );
  for( int k = 0 ; k < 64 ; ++k , i = ( i + 1 ) & m ) {
   Cell & c = f_c[ i ];
   if( c.run != f_run ) {
    c.run = f_run;
    c.key = h;
    fresh = true;
    return( &c.at );
    }
   if( c.key == h ) {
    fresh = false;
    return( &c.at );
    }
   }
  return( nullptr );
  }

 /// the memory given back
 void shrink( void ) {
  f_c = std::vector< Cell >();
  f_run = 0;
  f_small = 0;
  }

 /// the bytes held
 [[nodiscard]] std::size_t bytes( void ) const {
  return( f_c.capacity() * sizeof( Cell ) );
  }

 private:
 /// a place: the handle, the run that wrote it and its net event
 struct Cell
 {
  std::uint64_t key = 0;  ///< the handle
  std::uint32_t run = 0;  ///< the run that wrote it, 0 for none
  std::uint32_t at = 0;   ///< the net event in the run
  };

 std::vector< Cell > f_c;  ///< the places, a power of two
 int f_shift = 64;         ///< 64 minus the bits of a place
 std::uint32_t f_run = 0;  ///< the run open
 int f_small = 0;          ///< the runs in a row on 1/64 of the places
 };

/// the engine of the runs of events of items of the rule (1.15): a
/// `Pending` keyed by the handle, with the composition of `pushNet()`, in
/// which every event joins the chain of its handle, by the commutation of
/// the list [see `run_commutation`], and the table of the runs of changes
/// of one kind with integer handles, which need no chain [see
/// `coalesceRun()`]
template< class L >
struct RunEngine
{
 /// the engine of every run
 Pending< L , HandleKey< L > , PushNet< L > , HandleHash< L > ,
	  run_commutation< L > >
   pending;
 RunTable table;                     ///< the places of the runs of changes
 std::vector< std::uint8_t > state;  ///< the state of their net events

 /// the memory kept for the next runs given back
 void shrink( void ) {
  pending.shrink();
  table.shrink();
  state = std::vector< std::uint8_t >();
  }
 };

/// the copies of the handles of the bulk events of a batch, when they are
/// trivially copyable, in chunks of bytes that the subject keeps from one
/// batch to the next: a copy is a bump of an offset, and `reset()` makes
/// the chunks one, of their total size, so that a batch whose copies fit in
/// those of a batch already seen allocates nothing; a copy of the arena
/// is empty, as the subject that holds it has no batch open when it is
/// copied
class BulkArena
{
 public:
 BulkArena( void ) = default;
 BulkArena( const BulkArena & ) noexcept { }
 BulkArena( BulkArena && ) noexcept = default;
 BulkArena & operator=( const BulkArena & ) noexcept { return( *this ); }
 BulkArena & operator=( BulkArena && ) noexcept = default;

 /// a copy of \f$ s \f$ in the arena, valid until the next `reset()`
 template< class H >
 [[nodiscard]] std::span< const H > copy( std::span< const H > s ) {
  static_assert( std::is_trivially_copyable_v< H > &&
		 std::is_trivially_destructible_v< H > );
  if( s.empty() )
   return( std::span< const H >() );
  void * p = room( s.size_bytes() , alignof( H ) );
  std::memcpy( p , s.data() , s.size_bytes() );
  return( std::span< const H >( static_cast< const H * >( p ) , s.size() ) );
  }

 /// every copy dropped, the memory kept as one chunk
 void reset( void ) {
  if( f_c.size() > 1 ) {
   std::size_t total = 0;
   for( const Chunk & c : f_c )
    total += c.size;
   f_c.clear();
   f_c.push_back( Chunk{ std::make_unique< std::byte[] >( total ) , total } );
   }
  f_i = f_off = 0;
  }

 /// every copy dropped, and the memory given back
 void release( void ) {
  f_c = std::vector< Chunk >();
  f_i = f_off = 0;
  }

 /// the bytes held
 [[nodiscard]] std::size_t bytes( void ) const {
  std::size_t b = 0;
  for( const Chunk & c : f_c )
   b += c.size;
  return( b );
  }

 private:
 /// a chunk of bytes
 struct Chunk
 {
  std::unique_ptr< std::byte[] > p;  ///< the bytes
  std::size_t size;                  ///< their number
  };

 /// the place of \f$ n \f$ bytes aligned to \f$ a \f$: in the present
 /// chunk or in a later one, or in a new chunk of at least twice the last
 [[nodiscard]] void * room( std::size_t n , std::size_t a ) {
  for( ; f_i < f_c.size() ; ++f_i , f_off = 0 ) {
   const auto base = reinterpret_cast< std::uintptr_t >( f_c[ f_i ].p.get() );
   const std::size_t pad = std::size_t( ( a - ( base + f_off ) % a ) % a );
   if( f_off + pad + n <= f_c[ f_i ].size ) {
    void * p = f_c[ f_i ].p.get() + f_off + pad;
    f_off += pad + n;
    return( p );
    }
   }
  const std::size_t last = f_c.empty() ? 0 : f_c.back().size;
  const std::size_t size = std::max( { n + a , 2 * last ,
				       std::size_t( 256 ) } );
  f_c.push_back( Chunk{ std::make_unique< std::byte[] >( size ) , size } );
  f_i = f_c.size() - 1;
  f_off = 0;
  return( room( n , a ) );
  }

 std::vector< Chunk > f_c;  ///< the chunks
 std::size_t f_i = 0;       ///< the chunk in use
 std::size_t f_off = 0;     ///< the bytes used in it
 };

/// nothing: the place of a member that a subject does not need
struct NoScratch
{
 void shrink( void ) { }
 };

/// a subject of the events `L` and of the observed object `Obs`, with the
/// static part `St` and the dynamic part `Dy` [see `Static`, `Dynamic`,
/// `Both`]
template< class L , class Obs , class St , class Dy >
class Subject
{

 static constexpr std::size_t K = L::size;
 static_assert( K <= 64 , "ADS: at most 64 kinds of event" );

 /// whether the events have blocks, and the observers of the blocks
 static constexpr bool blocks = nested< L >::value;
 using Bl = std::conditional_t< Dy::slots && blocks , BlockSlots< L , Obs > ,
				NoBlockSlots >;

 /// whether an observer may be kept from hearing [see `ADS::as()`]
 static constexpr bool inhibits = St::may_inhibit || Dy::slots;

 /// whether the batches are coalesced by the rule (1.15) of a list with no
 /// blocks, by an engine that the subject keeps
 static constexpr bool plain =
   ! blocks && requires { typename coalesce_traits< L >::primary; };

 /// the observers kept from hearing some events: the static ones as bits,
 /// the dynamic ones by their numbers
 struct Who
 {
  std::uint64_t st = 0;
  std::vector< int > dy;
  [[nodiscard]] bool empty( void ) const {
   return( ( st == 0 ) && dy.empty() );
   }
  [[nodiscard]] bool has( int id ) const {
   return( std::find( dy.begin() , dy.end() , id ) != dy.end() );
   }
  };

 /// the observers kept from hearing each event of a batch: the index in
 /// `who` of the set kept when it was collected (0 for none), one per event
 /// collected once some observer has been kept, none before
 struct Kept
 {
  std::vector< std::uint32_t > tag;  ///< per event, the set kept
  std::vector< Who > who;            ///< the sets, the first empty
  std::uint32_t cur = 0;             ///< the set kept now
  };

 /// nobody can be kept from hearing
 struct NoKept
 { };

 public:
 static constexpr bool none = false;         ///< someone may listen
 static constexpr bool dynamic = Dy::slots;  ///< attachment allowed
 static constexpr bool collects = true;      ///< the buffer of a batch
 using modifications = L;                    ///< the events
 using Event = variant_t< L >;               ///< one of them

 /// whether someone may want `E`, at compile time
 template< class E >
 static constexpr bool listened =
   St::template listened< E > || Dy::template listened< E >;

 /// whether a static observer wants `E` always (2), may want it (1) or
 /// never does (0) [see `Relay`]
 template< class E >
 static constexpr int fixed = St::template fixed< E >;

 /// whether the subject has observers attached at run time, whose kinds
 /// are the word of `rootWord()` [see `Relay`]
 static constexpr bool root_dynamic = dynamic;

 /// the event `X` as the root of a tree tells it: itself
 template< class X >
 using rooted = X;

 /// the events of the root of the tree: these
 using root_modifications = L;

 /// the subject of the static observers `o...`
 template< class... A >
 explicit Subject( A &... a ) : f_st( a... ) { }

 /// not copied
 Subject( const Subject & ) = delete;
 /// not assigned
 Subject & operator=( const Subject & ) = delete;

 /// whether an event \f$ E \f$ told now goes anywhere: someone wants it
 /// now and no mute is open (also inside a batch, which collects only the
 /// events that someone wants)
 template< class E >
 [[nodiscard]] bool wants( void ) const {
  return( ( f_quiet == 0 ) && live< E >() );
  }

 /// whether \f$ E \f$ may go somewhere: a static observer wants it now,
 /// or one attached at run time wants it and no mute is open, since a mute
 /// clears the word of the kinds of the latter (the test of the hot path of
 /// a structure, which with no static observer and a mute open takes the
 /// plain store and builds no event); false only if nobody hears
 /// \f$ E \f$ now
 template< class E >
 [[nodiscard]] bool live( void ) const {
  if constexpr( dynamic )
   return( f_st.template live< E >() ||
	    ( ( f_live >> index_v< E , L > )&1u ) != 0 );
  else
   return( f_st.template live< E >() );
  }

 /// whether someone wants `E` now, whatever the mutes (the test of
 /// `now()`, which tells also in a mute)
 template< class E >
 [[nodiscard]] bool heard( void ) const {
  return( f_st.template live< E >() || f_dy.template live< E >() ||
	   f_bl.template live< E >() );
  }

 /// whether a static observer wants `E` now
 template< class E >
 [[nodiscard]] bool liveStatic( void ) const {
  return( f_st.template live< E >() );
  }

 /// the kinds wanted now by the observers attached at run time, to the
 /// structure or to its blocks, as bits: a word that the relays of the
 /// blocks read, null with no such observers [see `Relay`]
 [[nodiscard]] const std::uint64_t * rootWord( void ) const {
  if constexpr( dynamic )
   return( &f_word );
  else
   return( nullptr );
  }

 /// the coalescing of a batch orders the inner blocks before the
 /// structure itself, since a block has observers that may derive events
 /// of the structure from its own [see `Relay`]
 void derived( void ) { f_derived = true; }

 /// tells \f$ e \f$, or collects it in a batch; nothing when muted.
 /// Inside a delivery (an observer that changes the structure from its
 /// `on()`) \f$ e \f$ is collected as in a batch, which is sent coalesced
 /// right after the delivery, so that every observer hears it after the
 /// event that caused it
 template< class E >
 void emit( const E & e ) {
  static_assert( contains_v< E , L > ,
		 "ADS: an event that the structure does not declare" );
  ++f_built;
  if( ( f_hold | f_quiet ) != 0 ) [[unlikely]] {
   if( live< E >() )
    defer( e );
   return;
   }
  if( ! live< E >() )
   return;
  ++f_rev[ index_v< E , L > ];
  ++f_ver;
  Trail t;
  {
   const Telling telling( *this );
   f_st.template deliver< E , false >( e , t );
   if constexpr( dynamic ) {
    f_dy.template deliver< E , false >( e , t );
    if constexpr( blocks )
     f_bl.template deliver< E , false >( e , t );
    }
   }
  if( ( f_hold != 0 ) | t.failed | t.gone ) [[unlikely]]
   after( t );
  }

 /// tells \f$ e \f$ at once to the observers that want it (those of the
 /// inner blocks too, for an event of a block), also inside a batch or a
 /// mute, with no revision: an event of the progress of an
 /// algorithm (e.g., a node expanded by a search), never a change of a
 /// structure, which batches and mutes are for; with static observers that
 /// have no mask and never leave, a direct call of each, with no test at
 /// run time
 template< class E >
 void now( const E & e ) {
  static_assert( contains_v< E , L > ,
		 "ADS: an event that the structure does not declare" );
  if constexpr( listened< E > ) {
   if( ! heard< E >() )
    return;
   Trail t;
   {
    const Telling telling( *this );
    f_st.template deliver< E , false >( e , t );
    if constexpr( dynamic ) {
     f_dy.template deliver< E , false >( e , t );
     if constexpr( blocks )
      f_bl.template deliver< E , false >( e , t );
     }
    }
   if( ( f_hold != 0 ) | t.failed | t.gone ) [[unlikely]]
    after( t );
   }
  }

 /// tells \f$ e \f$ with the strong guarantee: if an observer throws,
 /// `undo()` (which must not throw) undoes the change of the structure,
 /// the inverse of \f$ e \f$ goes to those already told, in reverse
 /// order, after it, and the exception goes on; one told that cannot hear
 /// the inverse (\f$ e \f$ has none, or the observer has no `on()` for
 /// it) gets `Rebuilt` instead, or is marked as missed if it does not
 /// hear `Rebuilt` [see `missed()`]
 template< class E , class U >
 void emit( const E & e , U && undo );

 /// tells \f$ e \f$: `emit( e )`, of which it is the name shared with
 /// `SubjectMember`
 template< class E >
 void tell( const E & e ) {
  emit( e );
  }

 /// tells \f$ e \f$ with the strong guarantee: `emit( e , undo )`
 template< class E , class U >
 void tell( const E & e , U && undo ) {
  emit( e , std::forward< U >( undo ) );
  }

 /// the `prepare( e )` of every observer, before the change: `Refused` if
 /// one refuses, and nothing changed
 template< class E >
 void prepare( const E & e ) const {
  if constexpr( listened< E > )
   if( ! ( f_st.prepare( e ) && f_dy.prepare( e ) && f_bl.prepare( e ) ) )
    throw( Refused( "ADS: a change refused by an observer" ) );
  }

 /// `audit( s )` of every observer that has it, at the level of the
 /// audits, outside batches and mutes
 template< class S >
 ADS_LEVEL_TAG void audit( [[maybe_unused]] const S & s ) const {
  if constexpr( ADS_CONTRACTS >= 3 ) {
   if( ( f_hold | f_quiet ) != 0 )
    return;
   const bool ok = f_st.audit( s ) && f_dy.audit( s ) && f_bl.audit( s );
   ADS_AUDIT( ok );
   }
  }

/*-------------------------------- BATCHES ---------------------------------*/

 /// opens a batch: the events are collected until it is closed
 void open( void ) {
  ++f_depth;
  ++f_hold;
  }

 /// closes a batch: the outermost one sends the events, coalesced, and
 /// audits the observers against \f$ s \f$
 template< class S >
 ADS_LEVEL_TAG void close( const S & s );

 /// the events collected so far
 [[nodiscard]] std::size_t buffered( void ) const { return( f_buf.size() ); }

 /// the events collected so far, in their order
 [[nodiscard]] std::span< const Event > collected( void ) const {
  return( std::span< const Event >( f_buf ) );
  }

 /// closes a batch, dropping the events collected after the first
 /// \f$ m \f$
 ADS_LEVEL_TAG void discard( std::size_t m );

 /// closes a batch, dropping the events \f$ e \f$ collected after the first
 /// \f$ m \f$ for which \f$ \mathit{drop}( e ) \f$ holds (called on each
 /// event as its own type), those of one inner block [see `Relay`]
 template< class P >
 ADS_LEVEL_TAG void discard( std::size_t m , P && drop );

 /// drops the events collected, and collects `Rebuilt` in their place,
 /// which goes to every observer (also to one kept from hearing, since the
 /// events before it are gone)
 void spoil( void ) {
  f_buf.clear();
  if( ! f_sending ) {  // else the events being sent refer to the copies
   f_keep.clear();
   f_arena.reset();
   }
  if constexpr( inhibits )
   f_kept.tag.clear();
  if constexpr( contains_v< Rebuilt , L > )
   f_buf.emplace_back( Rebuilt{} );
  ++f_spoils;
  f_spoiled = f_buf.size();
  if( f_hold != 0 )
   f_hold |= leftover;  // sent at the close, or after the delivery
  }

 /// where a batch opens in the events collected: the spoils so far and the
 /// events collected [see `since()`]
 [[nodiscard]] BatchMark mark( void ) const {
  return( BatchMark{ f_spoils , f_buf.size() } );
  }

 /// the events collected before the mark \f$ m \f$ that are still there:
 /// those before it, unless a spoil emptied the buffer since, when only
 /// its `Rebuilt` is left of them
 [[nodiscard]] std::size_t since( const BatchMark & m ) const {
  return( m.spoils == f_spoils ? m.at : f_spoiled );
  }

 /// the depth of the batches open, \f$ 0 \f$ if none
 [[nodiscard]] int depth( void ) const { return( f_depth ); }

 /// the memory that the subject keeps from one batch to the next given
 /// back: the buffer of the events collected, the net events, the scratch
 /// of the delivery, the copies of the handles of the bulk events and the
 /// engine of the coalescing; the next batch allocates them again
 /// \pre no batch is open
 ADS_LEVEL_TAG void shrink( void ) {
  ADS_PRE( f_hold == 0 );
  f_buf = std::vector< Event >();
  f_keep = std::vector< std::shared_ptr< const void > >();
  f_net = std::vector< Event >();
  f_tmp = std::vector< Event >();
  f_ord = std::vector< Event >();
  f_arena.release();
  f_run.shrink();
  }

/*--------------------------------- MUTES ----------------------------------*/

 /// suspends the events; with `rebuild`, `Rebuilt` at the end
 void mute( bool rebuild );

 /// ends a mute: `Rebuilt` if asked by one of the mutes nested (collected
 /// in place of the events before, if a batch or a delivery is open, also
 /// one opened after the mute began), the audit against \f$ s \f$
 /// otherwise
 template< class S >
 ADS_LEVEL_TAG void unmute( const S & s );

 /// whether the events are suspended
 [[nodiscard]] bool muted( void ) const { return( f_quiet > 0 ); }

/*-------------------------- THE OBSERVERS KEPT ----------------------------*/

 /// keeps the static observer \f$ o \f$ from hearing the changes from now
 /// on, in a batch and out of one, all the others hearing them as before;
 /// false if it was kept already (a nested guard, which then does nothing)
 /// \pre \f$ o \f$ is a static observer of the subject that models
 ///      `mod::inhibitable`
 template< class O >
 ADS_LEVEL_TAG bool inhibit( O & o )
  requires( St::may_inhibit )
 {
  static_assert( inhibitable< O > ,
		 "ADS: a static observer kept from hearing declares "
		 "static constexpr bool inhibitable = true" );
  const std::size_t i = f_st.indexOf( addressOf( o ) );
  ADS_PRE( i < St::count );
  if( ( f_st.inhibited() >> i ) & 1u )
   return( false );
  f_st.inhibit( i , true );
  try {
   retag();
   }
  catch( ... ) {  // nothing changed
   f_st.inhibit( i , false );
   throw;
   }
  return( true );
  }

 /// hears again the changes from now on, after `inhibit( o )` gave true;
 /// if it throws (`std::bad_alloc`), nothing changed
 template< class O >
 void release( O & o )
  requires( St::may_inhibit )
 {
  const std::size_t i = f_st.indexOf( addressOf( o ) );
  f_st.inhibit( i , false );
  try {
   retag();
   }
  catch( ... ) {
   f_st.inhibit( i , true );
   throw;
   }
  }

 /// keeps the observer number \f$ \mathit{id} \f$ from hearing the
 /// changes from now on (the guards of one observer nest)
 /// \pre it is attached, no observer is being told
 ADS_LEVEL_TAG void inhibitAt( int id )
  requires dynamic
 {
  ADS_PRE( f_dy.attached( id ) && ! telling() );
  f_dy.inhibit( id , true );
  try {
   retag();
   }
  catch( ... ) {  // nothing changed
   f_dy.inhibit( id , false );
   throw;
   }
  reword();
  }

 /// releases one guard of `inhibitAt( id )`, also after the observer
 /// detached (its slot, kept while a guard holds it, is then made free);
 /// if it throws (`std::bad_alloc`), nothing changed
 /// \pre no observer is being told
 ADS_LEVEL_TAG void releaseAt( int id )
  requires dynamic
 {
  ADS_PRE( ! telling() );
  if( ! f_dy.attached( id ) ) {  // gone under the guard
   f_dy.inhibit( id , false );
   try {
    retag();
    }
   catch( ... ) {
    }  // a set that names one gone, which nobody hears: a cost only
   reword();
   return;
   }
  f_dy.inhibit( id , false );
  try {
   retag();
   }
  catch( ... ) {
   f_dy.inhibit( id , true );
   throw;
   }
  reword();
  }

/*------------------------------- THE COUNTS -------------------------------*/

 /// the events built so far, sent, collected or muted
 [[nodiscard]] std::size_t built( void ) const { return( f_built ); }

 /// the kinds wanted now by someone, as bits
 [[nodiscard]] std::uint64_t mask( void ) const {
  return( f_st.wanted() | f_dy.wanted() | f_bl.wanted() );
  }

 /// the revision of the kind `E`: the events of that kind delivered to
 /// someone
 template< class E >
 [[nodiscard]] std::uint64_t revision( void ) const {
  return( f_rev[ index_v< E , L > ] );
  }

 /// the revision of the kind \f$ k \f$
 [[nodiscard]] std::uint64_t revision( std::size_t k ) const {
  return( f_rev[ k ] );
  }

 /// the version: the events delivered to someone, of every kind, i.e.,
 /// the sum of the revisions, kept as a counter of its own
 [[nodiscard]] std::uint64_t version( void ) const { return( f_ver ); }

 /// the counts of the static observer \f$ i \f$ (zero below the level of
 /// the audits)
 [[nodiscard]] Counts staticCounts( std::size_t i ) const
  requires( ! std::is_same_v< St , NoStatic< L > > )
 {
  return( f_st.counts( i ) );
  }

/*---------------------------- THE OBSERVERS MISSED ------------------------*/

 /// whether the static observer \f$ i \f$ missed events: it threw, while
 /// the others were told, and was not told `Rebuilt` since (the structure
 /// has no `Rebuilt`, or the observer threw at it too); it is the caller
 /// that brings it up to date then, e.g., from the structure at
 /// `version()`
 [[nodiscard]] bool missedStatic( std::size_t i ) const
  requires( ! std::is_same_v< St , NoStatic< L > > )
 {
  return( f_st.missed( i ) );
  }

 /// the static observer \f$ i \f$ no longer missed
 void clearMissedStatic( std::size_t i )
  requires( ! std::is_same_v< St , NoStatic< L > > )
 {
  f_st.clearMissed( i );
  }

 /// whether the observer number \f$ \mathit{id} \f$ missed events [see
 /// `missedStatic()`]
 [[nodiscard]] bool missed( int id ) const
  requires dynamic
 {
  return( f_dy.missed( id ) );
  }

 /// the observer number \f$ \mathit{id} \f$ no longer missed
 /// \pre it is attached
 ADS_LEVEL_TAG void clearMissed( int id )
  requires dynamic
 {
  ADS_PRE( f_dy.attached( id ) );
  f_dy.clearMissed( id );
  }

/*--------------------------- THE DYNAMIC OBSERVERS ------------------------*/

 /// attaches the observer \f$ o \f$ and gives its number
 /// \pre no batch is open, no observer is being told
 template< class D >
 ADS_LEVEL_TAG int attach( D & o )
  requires dynamic
 {
  ADS_PRE( f_hold == 0 );
  const int id = f_dy.template attach< Direct >( o );
  reword();
  return( id );
  }

 /// attaches the observer \f$ o \f$ called through the adapter `A`
 template< class A , class D >
 ADS_LEVEL_TAG int attachVia( D & o )
  requires dynamic
 {
  ADS_PRE( f_hold == 0 );
  const int id = f_dy.template attach< A >( o );
  reword();
  return( id );
  }

 /// detaches the observer number \f$ \mathit{id} \f$
 /// \pre it is attached, no batch is open, no observer is being told
 ADS_LEVEL_TAG void detach( int id )
  requires dynamic
 {
  ADS_PRE( ( f_hold == 0 ) && f_dy.attached( id ) );
  f_dy.detach( id , f_hold == 0 );  // else freed after the delivery
  if( f_hold != 0 ) [[unlikely]]
   gone();
  reword();
  }

 /// attaches the observer \f$ o \f$ to the inner block of tag `T` and
 /// index \f$ \mathit{at} \f$ (0 if `T` names no array), and gives its
 /// number there: it receives the events of that block alone, as the
 /// events of its list (the tag and the index left out), at once outside a
 /// batch and as the net effect of the block at the close of a batch
 /// \pre no batch is open, no observer is being told
 template< class T , class D >
 int attachAt( std::size_t at , D & o )
  requires( dynamic && blocks )
 {
  return( attachAtVia< T , Direct >( at , o ) );
  }

 /// attaches the observer \f$ o \f$, called through the adapter `A`, to
 /// the inner block of tag `T` and index \f$ \mathit{at} \f$
 template< class T , class A , class D >
 ADS_LEVEL_TAG int attachAtVia( std::size_t at , D & o )
  requires( dynamic && blocks )
 {
  static_assert( ! contains_v< Rebuilt , L > ||
		   contains_v< Rebuilt , typename block< T , L >::type > ,
		 "ADS: an observer of a block whose list has no Rebuilt "
		 "cannot be told that the structure was rebuilt" );
  ADS_PRE( f_hold == 0 );
  const int id = f_bl.template attach< T , A >( at , o );
  reword();
  return( id );
  }

 /// detaches the observer number \f$ \mathit{id} \f$ of the inner block
 /// of tag `T` and index \f$ \mathit{at} \f$
 /// \pre it is attached, no batch is open, no observer is being told
 template< class T >
 ADS_LEVEL_TAG void detachAt( std::size_t at , int id )
  requires( dynamic && blocks )
 {
  ADS_PRE( f_hold == 0 );
  f_bl.template detach< T >( at , id , f_hold == 0 );
  if( f_hold != 0 ) [[unlikely]]
   gone();
  reword();
  }

 /// whether the observer number \f$ \mathit{id} \f$ of the inner block of
 /// tag `T` and index \f$ \mathit{at} \f$ is attached
 template< class T >
 [[nodiscard]] bool attachedAt( std::size_t at , int id ) const
  requires( dynamic && blocks )
 {
  return( f_bl.template attached< T >( at , id ) );
  }

 /// whether the observer number \f$ \mathit{id} \f$ is attached
 [[nodiscard]] bool attached( int id ) const
  requires dynamic
 {
  return( f_dy.attached( id ) );
  }

 /// the counts of the dynamic observer \f$ \mathit{id} \f$
 [[nodiscard]] Counts slotCounts( int id ) const
  requires dynamic
 {
  return( f_dy.counts( id ) );
  }

 /// the slots of the dynamic observers, those attached and the free ones:
 /// at most the observers attached at once, since the number of a
 /// detached observer is given to the next one attached
 [[nodiscard]] std::size_t slotCapacity( void ) const
  requires dynamic
 {
  return( f_dy.capacity() );
  }

/*--------------------------------------------------------------------------*/
 private:
 /// collects \f$ e \f$ in the batch, unless muted, out of the hot code
 template< class E >
 ADS_COLD_PATH void defer( const E & e );

 /// sends the batch coalesced
 void flush( void );

 /// the net effect of the events \f$ B \f$
 std::vector< Event > net( std::span< const Event > B ) const;

 /// the net effect of the events \f$ B \f$ in `f_net`, by the engine that
 /// the subject keeps when the list has no blocks and the rule (1.15)
 void netInto( std::span< const Event > B );

 /// sends the net events \f$ C \f$ of a batch to every observer that
 /// wants them, \f$ \mathit{rev} \f$ the kinds whose revisions count
 /// them (none: those of the observers that want them), with the scratch
 /// \f$ \mathit{tmp} \f$ and \f$ \mathit{ord} \f$
 void send( std::span< const Event > C , std::uint64_t rev , Group & g ,
	    std::vector< Event > & tmp , std::vector< Event > & ord ,
	    Trail & t );

 /// a delivery running, while it lives: the events emitted meanwhile are
 /// collected, as in a batch [see `emit()`]
 struct Telling
 {
  Subject & s;
  explicit Telling( Subject & x ) : s( x ) { ++s.f_hold; }
  Telling( const Telling & ) = delete;
  Telling & operator=( const Telling & ) = delete;
  ~Telling() {
   --s.f_hold;
   s.reword();
   }
  };

 /// whether a delivery is running
 [[nodiscard]] bool telling( void ) const {
  return( ( f_hold & ~leftover ) != f_depth );
  }

 /// a slot of an observer gone, to be made free after the outermost
 /// delivery
 void gone( void ) {
  f_gone = true;
  f_hold |= leftover;
  }

 /// after a delivery that left something to do: the slots of the
 /// observers gone and the events collected meanwhile, by the outermost
 /// delivery [see `finish()`], then, if an observer threw, `settle()`
 ADS_COLD_PATH void after( const Trail & t );

 /// at the end of the outermost delivery or batch, with `leftover`
 /// set: the slots of the observers gone made free, and the events
 /// collected sent coalesced
 void finish( void );

 /// after an observer threw while the others were told: `Rebuilt` to
 /// every observer marked as missed that hears it [see `heal()`], then the
 /// first exception goes on
 ADS_COLD_PATH void settle( void );

 /// `Rebuilt` to every observer marked as missed that hears it, as a
 /// delivery
 void heal( void ) noexcept;

 /// the first exception of the observers goes on, if any
 void raise( void );

 /// sends the batch coalesced when some observer was kept from hearing
 /// some of its events, or is kept now: to each such observer the net
 /// effect of the events it may hear, to the others that of all
 void flushKept( Trail & t );

 /// the set of the observers kept now, as the set of the next events
 void retag( void );

 /// the end of the sets of a batch: only the set kept now is left, and
 /// those of the events collected meanwhile by a delivery
 void untag( void );

 /// sends `Rebuilt` to everyone who wants it
 void rebuilt( void );

 /// the word of the kinds wanted by the dynamic observers and by those of
 /// the blocks, after a change of their masks
 void reword( void ) {
  if constexpr( dynamic ) {
   const std::uint64_t w = f_dy.wanted() | f_bl.wanted();
   if( w != f_word ) [[unlikely]] {
    f_word = w;
    f_live = f_quiet != 0 ? 0 : w;
    }
   }
  }

 ADS_NO_UNIQUE_ADDRESS St f_st;  ///< the static observers
 ADS_NO_UNIQUE_ADDRESS Dy f_dy;  ///< the dynamic ones
 ADS_NO_UNIQUE_ADDRESS Bl f_bl;  ///< those of the inner blocks
 std::uint64_t f_word = 0;       ///< the kinds of f_dy and f_bl
 std::uint64_t f_live = 0;       ///< f_word, 0 while a mute is open
 bool f_derived = false;         ///< whether blocks derive events
 int f_depth = 0;                ///< the batches open
 /// the batches open and the deliveries running: while it is not 0 the
 /// events are collected; with the bit `leftover`, the outermost delivery
 /// or batch has something left to do: events collected, or slots of
 /// observers gone [see `finish()`]
 int f_hold = 0;
 static constexpr int leftover = 1 << 30;  ///< the bit of f_hold
 bool f_gone = false;         ///< whether a slot of an observer gone awaits
 int f_quiet = 0;             ///< the mutes open
 bool f_rebuild = false;      ///< whether a mute asked Rebuilt
 std::size_t f_built = 0;     ///< the events built
 std::size_t f_spoils = 0;    ///< the spoils of the buffer so far
 std::size_t f_spoiled = 0;   ///< the events left by the last spoil
 std::vector< Event > f_buf;  ///< the events collected
 /// the copies of the handles of the bulk events collected
 std::vector< std::shared_ptr< const void > > f_keep;
 std::array< std::uint64_t , K > f_rev{};  ///< the revisions
 std::uint64_t f_ver = 0;                 ///< their sum, the version
 /// the observers kept from hearing, and those of each event collected
 ADS_NO_UNIQUE_ADDRESS std::conditional_t< inhibits , Kept , NoKept > f_kept;
 // the memory of a flush, kept from one batch to the next [see shrink()]
 std::vector< Event > f_net;  ///< the net events
 std::vector< Event > f_tmp;  ///< the events of the kinds one wants
 std::vector< Event > f_ord;  ///< the erasures first
 bool f_sending = false;      ///< whether a flush is sending its events
 BulkArena f_arena;           ///< the copies of the bulk handles
 /// the engine of the runs of the rule (1.15), if the subject uses it
 ADS_NO_UNIQUE_ADDRESS
 std::conditional_t< plain , RunEngine< L > , NoScratch > f_run;

 };  // end( class Subject )

/// the static part of the subject S of a policy
template< class S >
struct static_part;

template< class L >
struct static_part< NoSubject< L > >
{
 using type = NoStatic< L >;
 };

template< class L , class Obs , class St , class Dy >
struct static_part< Subject< L , Obs , St , Dy > >
{
 using type = St;
 };

/// whether the outer subject Out may want the event E of the inner block
/// Tag: it declares `Inner< Tag , E >`, and someone may listen to it
template< class Out , class Tag , class E >
inline constexpr bool relayed =
  contains_v< Inner< Tag , E > , typename Out::modifications > &&
  Out::template listened< Inner< Tag , E > >;

/// whether Out may want some event of the list L of the inner block Tag
template< class Out , class Tag , class L >
struct relays;

template< class Out , class Tag , class... E >
struct relays< Out , Tag , list< E... > >
{
 static constexpr bool value = ( relayed< Out , Tag , E > || ... );
 };

/// the subject of an inner block of tag `Tag`, of the events `L` and of
/// the observed object `Obs`, whose outer structure has the subject `Out`:
/// the static observers `St` of the block are told at once, and each event
/// that the outer structure may want goes to `Out` as `Inner< Tag , E >`,
/// so that the batches, the mutes of the outer structure and the coalescing
/// of a batch are those of the root of the tree [see `Relay`]
template< class L , class Obs , class Out , class Tag , class St >
class RelaySubject
{

 /// whether the outer structure may want E
 template< class E >
 static constexpr bool up = relayed< Out , Tag , E >;

 using Index = index_of< Tag >;  ///< the index of the block

 /// the events of the block among those of the outer structure, after the
 /// first \f$ m \f$ collected, for which `p` holds (each, if no `p`)
 template< class P >
 struct Mine
 {
  Index at;  ///< the index of the block
  P * p;     ///< the test of an event of the block, null for all
  template< class X >
  bool operator()( const X & x ) const {
   if constexpr( inner_v< X > ) {
    if constexpr( std::is_same_v< typename X::tag , Tag > &&
		  contains_v< typename X::event , L > ) {
     if( ! ( x.at == at ) )
      return( false );
     if constexpr( std::is_same_v< P , void > )
      return( true );
     else
      return( bool( ( *p )( x.e ) ) );
     }
    else
     return( false );
    }
   else
    return( false );
   }
  };

/*--------------------------------------------------------------------------*/
 public:
 static constexpr bool none = false;      ///< someone may listen
 static constexpr bool dynamic = false;   ///< no attachment
 static constexpr bool collects = false;  ///< the root collects
 using modifications = L;                 ///< the events
 using outer_subject = Out;               ///< the subject of the outer one

 /// whether someone may want `E`, at compile time: a static observer of
 /// the block, or someone at the outer structure
 template< class E >
 static constexpr bool listened = St::template listened< E > || up< E >;

 /// whether a static observer of the block or of a level above wants `E`
 /// always (2), may want it (1) or never does (0)
 template< class E >
 static constexpr int fixed =
   std::max( St::template fixed< E > ,
	     up< E > ? Out::template fixed< Inner< Tag , E > > : 0 );

 /// whether the root of the tree has observers attached at run time
 static constexpr bool root_dynamic = Out::root_dynamic;

 /// the event `X` of the block as the root of the tree tells it
 template< class X >
 using rooted = typename Out::template rooted< Inner< Tag , X > >;

 /// the events of the root of the tree
 using root_modifications = typename Out::root_modifications;

 /// the subject of the inner block of index 0 of the outer subject
 /// \f$ o \f$, with the static observers `a...` of the block
 template< class... A >
 explicit RelaySubject( Out & o , A &... a ) : f_st( a... ) , f_out( &o ) {
  linked();
  }

 /// the subject of the inner block of the link \f$ l \f$, with the static
 /// observers `a...` of the block
 /// \pre \f$ l \f$ links an outer subject
 template< class... A >
 ADS_LEVEL_TAG explicit RelaySubject( const Link< Out > & l , A &... a )
     : f_st( a... ) , f_out( l.out ) {
  ADS_PRE( l.out != nullptr );
  setAt( l.at );
  linked();
  }

 /// the block linked to the outer subject \f$ o \f$, at the index
 /// \f$ \mathit{at} \f$, e.g., after the outer structure has moved
 void relink( Out & o , std::size_t at = 0 ) {
  f_out = &o;
  setAt( at );
  linked();
  }

 /// the outer subject
 [[nodiscard]] Out & outer( void ) const { return( *f_out ); }

 /// the index of the block among those of its tag, 0 if they are no array
 [[nodiscard]] std::size_t at( void ) const {
  if constexpr( indexed_v< Tag > )
   return( f_at );
  else
   return( 0 );
  }

 /// whether an event \f$ E \f$ told now goes anywhere: someone wants it
 /// now and the block is not muted
 template< class E >
 [[nodiscard]] bool wants( void ) const {
  return( ( f_quiet == 0 ) && live< E >() );
  }

 /// whether someone wants `E` now, whatever the mutes of the block: a
 /// static observer of the block, or someone that wants `Inner< Tag , E >`
 /// at the outer structure, by one load of the word of the root and the
 /// static observers on the path
 template< class E >
 [[nodiscard]] bool live( void ) const {
  if constexpr( fixed< E > == 2 )
   return( true );
  else {
   bool w = false;
   if constexpr( up< E > && root_dynamic &&
		 contains_v< rooted< E > , root_modifications > )
    w = ( ( *f_word >> index_v< rooted< E > , root_modifications > )&1u ) != 0;
   if constexpr( fixed< E > == 1 )
    w = w || liveStatic< E >();
   return( w );
   }
  }

 /// whether a static observer of the block or of a level above wants `E`
 /// now
 template< class E >
 [[nodiscard]] bool liveStatic( void ) const {
  if constexpr( up< E > )
   return( f_st.template live< E >() ||
	    f_out->template liveStatic< Inner< Tag , E > >() );
  else
   return( f_st.template live< E >() );
  }

 /// the word of the kinds wanted by the observers attached at run time to
 /// the root of the tree, read by `live()` in one load at any depth
 [[nodiscard]] const std::uint64_t * rootWord( void ) const {
  return( f_word );
  }

 /// the root orders the inner blocks first at the close of a batch
 void derived( void ) { f_out->derived(); }

 /// tells \f$ e \f$ to the static observers of the block, at once, and to
 /// the outer subject as `Inner< Tag , E >`, which collects it in its
 /// batch, if one is open; nothing when the block is muted
 ///
 /// In pseudocode (beyond the book), with \f$ q \f$ the mutes of the block
 /// open, \f$ S \f$ its static observers and \f$ \mathit{out} \f$ the
 /// subject of the outer structure, whose test \f$ \ell_E \f$ (whether
 /// someone may want `Inner< Tag , E >`) is a constant of the type:
 /// \f[
 /// \class{pseudocode}{\begin{array}{r@{\quad}l}
 /// 1 & \textbf{procedure}\ \mathrm{relay}( e ) \cr
 /// 2 & \quad \textbf{if}\ q > 0\ \textbf{then}\ \textbf{return} \cr
 /// 3 & \quad \textbf{foreach}\ o \in S \text{ that wants } E
 ///     \ \textbf{do}\ o.\mathrm{on}( e ) \cr
 /// 4 & \quad \textbf{if}\ \ell_E\ \textbf{then}
 ///     \ \mathit{out}.\mathrm{emit}( \mathrm{Inner}( \mathit{Tag} ,
 ///     e , \mathit{at} ) )
 /// \end{array}}
 /// \f]
 template< class E >
 void emit( const E & e ) {
  static_assert( contains_v< E , L > ,
		 "ADS: an event that the structure does not declare" );
  ++f_built;
  if( f_quiet != 0 ) [[unlikely]]
   return;
  Trail t;
  f_st.template deliver< E , false >( e , t );
  if( t.failed ) [[unlikely]] {
   relayFailed( e );
   return;
   }
  if constexpr( up< E > )
   f_out->emit( wrap( e ) );
  }

 /// tells \f$ e \f$ with the strong guarantee: if a static observer of the
 /// block or an observer of the outer structure throws, `undo()` undoes the
 /// change, the inverse of \f$ e \f$ goes to those of the block already
 /// told (`Rebuilt` to one that cannot hear it), and the exception goes on
 template< class E , class U >
 void emit( const E & e , U && undo ) {
  static_assert( contains_v< E , L > ,
		 "ADS: an event that the structure does not declare" );
  ++f_built;
  if( f_quiet != 0 )
   return;
  Trail t;
  try {
   f_st.template deliver< E , true >( e , t );
   }
  catch( ... ) {
   undo();
   back< E >( e , t );
   f_st.heal();  // Rebuilt to those missed, on the block as it was
   throw;
   }
  if constexpr( up< E > )
   f_out->emit( wrap( e ) , [ & ]( void ) noexcept {
    undo();
    back< E >( e , t );
    f_st.heal();
    } );
  }

 /// tells \f$ e \f$: `emit( e )`, of which it is the name shared with
 /// `SubjectMember`
 template< class E >
 void tell( const E & e ) {
  emit( e );
  }

 /// tells \f$ e \f$ with the strong guarantee: `emit( e , undo )`
 template< class E , class U >
 void tell( const E & e , U && undo ) {
  emit( e , std::forward< U >( undo ) );
  }

 /// the `prepare( e )` of the static observers of the block and of the
 /// observers of the outer structure: `Refused` if one refuses
 template< class E >
 void prepare( const E & e ) const {
  if constexpr( St::template listened< E > )
   if( ! f_st.prepare( e ) )
    throw( Refused( "ADS: a change refused by an observer" ) );
  if constexpr( up< E > )
   f_out->prepare( wrap( e ) );
  }

 /// `audit( s )` of the static observers of the block, at the level of the
 /// audits, outside batches and mutes
 template< class S >
 ADS_LEVEL_TAG void audit( [[maybe_unused]] const S & s ) const {
  if constexpr( ADS_CONTRACTS >= 3 ) {
   if( ( f_out->depth() != 0 ) || ( f_quiet != 0 ) )
    return;
   const bool ok = f_st.audit( s );
   ADS_AUDIT( ok );
   }
  }

/*-------------------------------- BATCHES ---------------------------------*/

 /// opens a batch: one on the outer subject, up to the root
 void open( void ) { f_out->open(); }

 /// closes a batch: one of the outer subject, whose outermost batch sends
 /// the events of the whole tree
 template< class S >
 void close( const S & s ) {
  f_out->close( s );
  }

 /// the events collected so far by the root
 [[nodiscard]] std::size_t buffered( void ) const {
  return( f_out->buffered() );
  }

 /// where a batch opens in the events of the root [see `Subject::mark()`]
 [[nodiscard]] BatchMark mark( void ) const { return( f_out->mark() ); }

 /// the events of the root collected before the mark \f$ m \f$ that are
 /// still there [see `Subject::since()`]
 [[nodiscard]] std::size_t since( const BatchMark & m ) const {
  return( f_out->since( m ) );
  }

 /// closes a batch, dropping the events of the block collected after the
 /// first \f$ m \f$
 void discard( std::size_t m ) {
  f_out->discard( m , Mine< void >{ f_at , nullptr } );
  }

 /// closes a batch, dropping the events \f$ e \f$ of the block collected
 /// after the first \f$ m \f$ for which \f$ \mathit{drop}( e ) \f$ holds
 template< class P >
 void discard( std::size_t m , P && drop ) {
  using D = std::remove_reference_t< P >;
  f_out->discard( m , Mine< D >{ f_at , &drop } );
  }

 /// `Rebuilt` of the block in place of its events collected: to its
 /// static observers, and to the outer subject, which collects it
 void spoil( void ) {
  if constexpr( contains_v< Rebuilt , L > ) {
   Trail t;
   f_st.template deliver< Rebuilt , false >( Rebuilt() , t );
   if constexpr( up< Rebuilt > ) {
    if( t.failed ) [[unlikely]]
     try {
      f_out->emit( wrap( Rebuilt() ) );
      }
     catch( ... ) {
      }  // the first exception wins
    else
     f_out->emit( wrap( Rebuilt() ) );
    }
   if( t.failed ) [[unlikely]]
    std::rethrow_exception( f_st.fault() );  // those that threw stay missed
   }
  }

 /// the depth of the batches open at the root, \f$ 0 \f$ if none
 [[nodiscard]] int depth( void ) const { return( f_out->depth() ); }
 /// the memory of the batches given back, that of the root
 void shrink( void ) { f_out->shrink(); }

/*--------------------------------- MUTES ----------------------------------*/

 /// suspends the events of the block; with `rebuild`, `Rebuilt` at the end
 void mute( bool rebuild ) {
  if( f_quiet++ == 0 )
   f_rebuild = false;
  f_rebuild = f_rebuild || rebuild;
  }

 /// ends a mute: `Rebuilt` of the block if asked by one of the mutes
 /// nested (collected by the root, if a batch is open there), then the
 /// audit against \f$ s \f$
 template< class S >
 ADS_LEVEL_TAG void unmute( const S & s ) {
  ADS_PRE( f_quiet > 0 );
  if( --f_quiet > 0 )
   return;
  if constexpr( contains_v< Rebuilt , L > )
   if( std::exchange( f_rebuild , false ) )
    emit( Rebuilt() );
  audit( s );
  }

 /// whether the events of the block are suspended
 [[nodiscard]] bool muted( void ) const { return( f_quiet > 0 ); }

/*------------------------------- THE COUNTS -------------------------------*/

 /// the events built so far, sent, relayed or muted
 [[nodiscard]] std::size_t built( void ) const { return( f_built ); }

 /// the kinds wanted now by someone, as bits
 [[nodiscard]] std::uint64_t mask( void ) const {
  return( [ & ]< class... E >( list< E... > * ) {
   std::uint64_t m = 0;
   std::size_t i = 0;
   ( ( m |= ( live< E >() ? std::uint64_t( 1 ) << i : 0 ) , ++i ) , ... );
   return( m );
   }( static_cast< L * >( nullptr ) ) );
  }

 /// the revision of the kind `E`: that of `Inner< Tag , E >` at the outer
 /// structure, over all the blocks of the tag
 template< class E >
 [[nodiscard]] std::uint64_t revision( void ) const {
  if constexpr( up< E > )
   return( f_out->template revision< Inner< Tag , E > >() );
  else
   return( 0 );
  }

 /// the version: the sum of the revisions
 [[nodiscard]] std::uint64_t version( void ) const {
  return( [ & ]< class... E >( list< E... > * ) {
   return( ( revision< E >() + ... + std::uint64_t( 0 ) ) );
   }( static_cast< L * >( nullptr ) ) );
  }

 /// the counts of the static observer \f$ i \f$ of the block
 [[nodiscard]] Counts staticCounts( std::size_t i ) const
  requires( ! std::is_same_v< St , NoStatic< L > > )
 {
  return( f_st.counts( i ) );
  }

 /// whether the static observer \f$ i \f$ of the block missed events
 /// [see `Subject::missedStatic()`]
 [[nodiscard]] bool missedStatic( std::size_t i ) const
  requires( ! std::is_same_v< St , NoStatic< L > > )
 {
  return( f_st.missed( i ) );
  }

 /// the static observer \f$ i \f$ of the block no longer missed
 void clearMissedStatic( std::size_t i )
  requires( ! std::is_same_v< St , NoStatic< L > > )
 {
  f_st.clearMissed( i );
  }

/*--------------------------------------------------------------------------*/
 private:
 /// the event \f$ e \f$ of the block, as the outer structure tells it
 template< class E >
 [[nodiscard]] Inner< Tag , E > wrap( const E & e ) const {
  return( Inner< Tag , E >{ e , f_at } );
  }

 /// after a static observer of the block threw at \f$ e \f$, the others
 /// told all the same: `Rebuilt` to those missed, \f$ e \f$ to the outer
 /// subject, then the first exception goes on
 template< class E >
 ADS_COLD_PATH void relayFailed( const E & e ) {
  f_st.heal();
  if constexpr( up< E > )
   try {
    f_out->emit( wrap( e ) );
    }
   catch( ... ) {
    }  // the first exception wins
  std::rethrow_exception( f_st.fault() );
  }

 /// the inverse of \f$ e \f$ to the static observers already told,
 /// those that cannot hear it marked as missed
 template< class E >
 void back( const E & e , const Trail & t ) noexcept {
  f_st.template undo< E >( inverseOf( e ) , t );
  }

 /// the word of the root read, and the root told that the block has
 /// observers that may derive events (translators)
 void linked( void ) {
  f_word = f_out->rootWord();
  if constexpr( ! std::is_same_v< St , NoStatic< L > > )
   f_out->derived();
  }

 /// the index set to \f$ \mathit{at} \f$, if the tag names an array
 void setAt( [[maybe_unused]] std::size_t at ) {
  if constexpr( indexed_v< Tag > )
   f_at = at;
  }

 ADS_NO_UNIQUE_ADDRESS St f_st;  ///< the static observers of the block
 Out * f_out;                    ///< the outer subject
 const std::uint64_t * f_word = nullptr;  ///< the word of the root
 ADS_NO_UNIQUE_ADDRESS Index f_at{};      ///< the index of the block
 int f_quiet = 0;                         ///< the mutes open
 bool f_rebuild = false;                  ///< whether a mute asked Rebuilt
 std::size_t f_built = 0;                 ///< the events built

 };  // end( class RelaySubject )

/// the subject of the policy `Static< O... >` for the events `L`: that of
/// `NoObservers` with no observer
template< class L , class Obs , class... O >
struct static_bind
{
 using type = Subject< L , Obs , StaticSet< L , Obs , O... > , NoSlots< L > >;
 };

template< class L , class Obs >
struct static_bind< L , Obs >
{
 using type = NoSubject< L >;
 };

/// the subject of the policy `Relay< Out , Tag , P >` for the events `L`:
/// `RelayOff` when the outer subject wants none of them and `P` has no
/// observers, `RelaySubject` otherwise
template< class L , class Obs , class Out , class Tag , class P >
struct relay_bind
{
 using Own = typename P::template bind< L , Obs >;  ///< that of `P`
 static_assert(
   ! Own::dynamic ,
   "ADS: the observers of an inner block are static (Static< O... "
   ">), the dynamic ones are attached at the root" );
 /// the subject
 using type = std::conditional_t<
   ! relays< Out , Tag , L >::value && Own::none , RelayOff< L > ,
   RelaySubject< L , Obs , Out , Tag , typename static_part< Own >::type > >;
 };

/// the events `M` of a structure, checked against the list `L` given to
/// `Dynamic`, if any
template< class L , class M >
struct events_of
{
 static_assert( std::is_void_v< L > || std::is_same_v< L , M > ,
		"ADS: Dynamic< L > on a structure whose events are not L" );
 using type = M;
 };

/// the type of the checkpoints of \f$ s \f$, `int` if it has none
template< class S >
struct checkpoint_of
{
 using type = int;
 };

template< class S >
 requires ADS::undoable< S >
struct checkpoint_of< S >
{
 using type = decltype( std::declval< S & >().checkpoint() );
 };

/// what the audits of the observers of \f$ s \f$ receive: `s.observed()`
/// if it has it, \f$ s \f$ otherwise
template< class S >
decltype( auto ) observed( S & s )
{
 if constexpr( requires { s.observed(); } )
  return( s.observed() );
 else
  return( std::as_const( s ) );
 }

}  // end( namespace detail )
/// \endcond

}  // end( namespace mod )

/*--------------------------------------------------------------------------*/
/*------------------------------ THE POLICIES ------------------------------*/
/*--------------------------------------------------------------------------*/

/// nobody listens: the subject is empty and every test is false at compile
/// time, so that the structure compiles to its plain code
struct NoObservers
{
 /// the subject of a structure of the events `L`
 template< class L , class Obs = void >
 using bind = mod::detail::NoSubject< L >;
 };

/// the static observers `O...` (or `mod::Via< O , A >`), references called
/// directly in the order of the arguments
template< class... O >
struct Static
{
 /// the subject of a structure of the events `L`: that of `NoObservers`
 /// when there is no observer, so that `Static<>` holds no member (no
 /// buffer, no counter) and every test is false at compile time
 template< class L , class Obs = void >
 using bind = typename mod::detail::static_bind< L , Obs , O... >::type;
 };

/// observers attached at run time, the events those of the structure (or
/// the list `L`, which must be them)
template< class L = void >
struct Dynamic
{
 /// the subject of a structure of the events `M`
 template< class M , class Obs = void >
 using bind =
   mod::detail::Subject< typename mod::detail::events_of< L , M >::type , Obs ,
			 mod::detail::NoStatic< M > ,
			 mod::detail::Slots< M , Obs > >;
 };

/// the static observers of `St`, then those attached at run time
template< class St , class Dy = Dynamic<> >
struct Both;

/// the static observers `O...`, then those attached at run time
template< class... O , class L >
struct Both< Static< O... > , Dynamic< L > >
{
 /// the subject of a structure of the events `M`
 template< class M , class Obs = void >
 using bind =
   mod::detail::Subject< typename mod::detail::events_of< L , M >::type , Obs ,
			 mod::detail::StaticSet< M , Obs , O... > ,
			 mod::detail::Slots< M , Obs > >;
 };

/// the policy of an inner block of tag `Tag` of an outer structure whose
/// subject is `Out`: each event `E` of the block that the outer structure
/// may want, i.e., `Inner< Tag , E >` is one of its events and someone may
/// listen to it, goes to the outer subject as `Inner< Tag , E >` (by
/// default as it is, a relay), and the observers of the policy `P`
/// (`NoObservers` or `Static< O... >`) are told at once, which is how an
/// outer structure translates the events of a block into its own; the
/// constructor of the inner structure takes the outer subject, or a
/// `mod::Link` to it with the index of the block when `Tag` names an array
/// (`Tag::indexed`), then the observers of `P`. When the outer structure
/// wants none of the events of the block and `P` has no observers, the
/// subject is that of `NoObservers`, empty, and the block compiles to its
/// plain code
template< class Out , class Tag , class P = NoObservers >
struct Relay
{
 /// the subject of an inner block of the events `L`
 template< class L , class Obs = void >
 using bind = typename mod::detail::relay_bind< L , Obs , Out , Tag ,
						P >::type;
 };

/*--------------------------------------------------------------------------*/
/*--------------------------- CLASS SubjectMember --------------------------*/
/*--------------------------------------------------------------------------*/

namespace mod
{

/// \cond
namespace detail
{

/// whether the subject of the policy `P` is made with no observer, and so
/// can be made again for a copy: `NoObservers`, `Dynamic`, `Static<>`
template< class P >
inline constexpr bool unbound = false;

template<>
inline constexpr bool unbound< NoObservers > = true;

template<>
inline constexpr bool unbound< Static<> > = true;

template< class L >
inline constexpr bool unbound< Dynamic< L > > = true;

template< class L >
inline constexpr bool unbound< Both< Static<> , Dynamic< L > > > = true;

}  // end( namespace detail )
/// \endcond

/// the subject of the policy `Policy` for the events `L` (and the observed
/// object `Obs`), as a member of a structure that is copied, moved and
/// assigned, with one rule for all of them (\ref theory_ADS_modifications):
/// a copy or a move of the holder has no observers; an assignment, by copy
/// or by move, keeps the observers of the target, which are told `Rebuilt`
/// when `L` has it, since anything may have changed; and the source of a
/// move keeps its observers, which are told `Rebuilt` likewise, since the
/// move may have emptied it. The holder is the subject itself (a class
/// derived from it), so that a structure calls `tell()`, `wants()`,
/// `prepare()` and `audit()` on it as on its subject (and `emit()` and
/// `live()`, kept as their synonyms); with `NoObservers` it
/// is an empty class, which takes no storage when the structure holds it as
/// a member with `ADS_NO_UNIQUE_ADDRESS`, is copied and moved trivially, and
/// `tell()` and `wants()` compile to nothing. A policy whose subject needs
/// its observers to be built, i.e., `Static< O... >` and `Both`, gives no
/// copy and no move
/// \pre the holder is the last data member of its structure, so that the
///      structure is in its final state when `Rebuilt` is told by an
///      assignment or a move
template< class Policy , class L , class Obs = void >
class SubjectMember : public Policy::template bind< L , Obs >
{

 /// whether `Rebuilt` may be told
 static constexpr bool rebuilds = [] {
  if constexpr( contains_v< Rebuilt , L > )
   return( Policy::template bind< L , Obs >::template listened< Rebuilt > );
  else
   return( false );
  }();

/*--------------------------------------------------------------------------*/
 public:
 /// the subject of the policy
 using Subject = typename Policy::template bind< L , Obs >;
 /// the events
 using modifications = L;

 /// whether someone may want `E`, at compile time
 template< class E >
 static constexpr bool listened = Subject::template listened< E >;

 /// the subject with no observer
 SubjectMember( void )
  requires std::is_default_constructible_v< Subject >
 = default;

 /// the subject of the static observers `o...`
 template< class... O >
  requires( ( sizeof...( O ) > 0 ) &&
	    ( ! std::is_base_of_v< SubjectMember , std::remove_cv_t< O > > &&
	      ... ) )
 explicit SubjectMember( O &... o ) : Subject( o... ) { }

 /// the subject of nobody, trivially
 SubjectMember( const SubjectMember & )
  requires( Subject::none )
 = default;

 /// the subject with no observer: the observers of the other are not
 /// copied
 SubjectMember( const SubjectMember & ) noexcept(
   std::is_nothrow_default_constructible_v< Subject > )
  requires( detail::unbound< Policy > && ! Subject::none )
     : Subject() { }

 /// a copy of the subject of a policy bound to other objects (e.g., the
 /// link of an inner block to the outer subject), when it has one
 SubjectMember( const SubjectMember & o )
  requires( ! detail::unbound< Policy > && ! Subject::none &&
	    std::is_copy_constructible_v< Subject > )
     : Subject( o ) { }

 /// the subject of nobody, trivially
 SubjectMember( SubjectMember && )
  requires( Subject::none )
 = default;

 /// the subject with no observer, and `Rebuilt` to the observers of the
 /// other, which keeps them
 SubjectMember( SubjectMember && o )
  requires( detail::unbound< Policy > && ! Subject::none )
     : Subject() {
  o.rebuiltBy();
  }

 /// the subject of a policy bound to other objects, moved, when it can be
 SubjectMember( SubjectMember && o )
  requires( ! detail::unbound< Policy > && ! Subject::none &&
	    std::is_move_constructible_v< Subject > )
     : Subject( std::move( o ) ) { }

 /// nothing to assign
 SubjectMember & operator=( const SubjectMember & )
  requires( Subject::none )
 = default;

 /// the observers left as they are, and told `Rebuilt` (the subject of a
 /// policy bound to other objects assigned, when it can be)
 SubjectMember & operator=( const SubjectMember & o )
  requires( ! Subject::none )
 {
  if constexpr( ! detail::unbound< Policy > &&
		std::is_copy_assignable_v< Subject > )
   Subject::operator=( o );
  else
   rebuiltBy();
  return( *this );
  }

 /// nothing to assign
 SubjectMember & operator=( SubjectMember && )
  requires( Subject::none )
 = default;

 /// the observers left as they are, and told `Rebuilt`, as those of the
 /// other (the subject of a policy bound to other objects moved, when it
 /// can be)
 SubjectMember & operator=( SubjectMember && o )
  requires( ! Subject::none )
 {
  if constexpr( ! detail::unbound< Policy > &&
		std::is_move_assignable_v< Subject > )
   Subject::operator=( std::move( o ) );
  else {
   rebuiltBy();
   if( &o != this )
    o.rebuiltBy();
   }
  return( *this );
  }

 /// the subject, to attach the observers and for `ADS::batch()`
 [[nodiscard]] Subject & subject( void ) noexcept { return( *this ); }
 /// the subject
 [[nodiscard]] const Subject & subject( void ) const noexcept {
  return( *this );
  }

 /// whether an event \f$ E \f$ told now goes anywhere: someone may want
 /// it at compile time and wants it now (also inside a batch, which
 /// collects only the events that someone wants), with no mute; false at
 /// compile time if nobody may want it
 template< class E >
 [[nodiscard]] bool wants( void ) const {
  if constexpr( listened< E > )
   return( ! Subject::muted() && Subject::template live< E >() );
  else
   return( false );
  }

 /// \f$ e \f$ sent to the observers that want it, or collected in the
 /// open batch; nothing at compile time if nobody may want it
 template< class E >
 void tell( const E & e ) {
  if constexpr( listened< E > )
   Subject::emit( e );
  }

 /// \f$ e \f$ told with the strong guarantee [see `Subject::emit( e ,
 /// undo )`]; nothing at compile time if nobody may want it
 template< class E , class U >
 void tell( const E & e , U && undo ) {
  if constexpr( listened< E > )
   Subject::emit( e , std::forward< U >( undo ) );
  }

 /// \f$ e \f$ sent at once to the observers that want it, also inside a
 /// batch or a mute [see `Subject::now()`]: the path of the events of the
 /// progress of an algorithm, nothing at compile time if nobody may want
 /// it, a direct call of each static observer with no mask
 template< class E >
 void now( const E & e ) {
  if constexpr( listened< E > )
   Subject::now( e );
  }

 /// attaches the observer \f$ o \f$ and gives its number
 /// \pre no batch is open
 template< class O >
 int attach( O & o )
  requires( Subject::dynamic )
 {
  return( Subject::attach( o ) );
  }

 /// detaches the observer number \f$ \mathit{id} \f$
 /// \pre it is attached, no batch is open
 void detach( int id )
  requires( Subject::dynamic )
 {
  Subject::detach( id );
  }

/*--------------------------------------------------------------------------*/
 private:
 /// `Rebuilt` to the observers that want it, the content of the holder
 /// having been replaced by an assignment or emptied by a move
 void rebuiltBy( void ) {
  if constexpr( rebuilds )
   if( Subject::template live< Rebuilt >() )
    Subject::emit( Rebuilt{} );
  }

 };  // end( class SubjectMember )

/*--------------------------------------------------------------------------*/
/*----------------------------- CLASS Observed -----------------------------*/
/*--------------------------------------------------------------------------*/

/// the members by which the clients of a structure `Self` reach its
/// subject, written once for every structure that tells its changes:
/// `subject()`, for `ADS::batch()`, `ADS::quiet()` and `ADS::as()`, and,
/// when the subject takes observers at run time, `attach()` and `detach()`.
/// A non-virtual base with no data, so that a structure that derives from
/// it has the size and the code it has without it, while the subject stays
/// a `SubjectMember`, the last data member of the structure, by which the
/// rule of the copies is that of `SubjectMember` (a base would be assigned
/// before the members, and would tell `Rebuilt` before the content changed)
/// \pre `Self` derives from `Observed< Self >`, names its subject `Subject`
///      and holds it as the member `f_sub`, a `SubjectMember` of that
///      subject, to which `Observed< Self >` is a friend
template< class Self >
class Observed
{

/*--------------------------------------------------------------------------*/
 public:
 /// the subject, for `ADS::batch()`, `ADS::quiet()` and `ADS::as()`
 [[nodiscard]] auto & subject( void ) noexcept {
  return( static_cast< typename Self::Subject & >( self().f_sub ) );
  }

 /// the subject
 [[nodiscard]] const auto & subject( void ) const noexcept {
  return( static_cast< const typename Self::Subject & >( self().f_sub ) );
  }

 /// attaches the observer \f$ o \f$ and gives its number
 /// \pre no batch is open
 template< class O >
 int attach( O & o )
  requires( Self::Subject::dynamic )
 {
  return( self().f_sub.attach( o ) );
  }

 /// detaches the observer number \f$ \mathit{id} \f$
 /// \pre it is attached, no batch is open
 void detach( int id )
  requires( Self::Subject::dynamic )
 {
  self().f_sub.detach( id );
  }

/*--------------------------------------------------------------------------*/
 protected:
 /// nothing to build, copy or move: the subject is a member of `Self`
 Observed( void ) = default;

 private:
 [[nodiscard]] Self & self( void ) noexcept {
  return( static_cast< Self & >( *this ) );
  }

 [[nodiscard]] const Self & self( void ) const noexcept {
  return( static_cast< const Self & >( *this ) );
  }

 };  // end( class Observed )

}  // end( namespace mod )

/*--------------------------------------------------------------------------*/
/*----------------------------- BATCHES AND MUTES --------------------------*/
/*--------------------------------------------------------------------------*/

/// a batch of RAII on the structure \f$ s \f$ [see batch()]
template< class S >
class Batch
{

 using T = typename mod::detail::checkpoint_of< S >::type;

 /// a channel abandons its batches [see `Channel`]
 template< class... C >
 friend class Channel;

 public:
 /// opens a batch on \f$ s \f$
 explicit Batch( S & s )
     : f_s( &s ) , f_ex( std::uncaught_exceptions() ) ,
       f_mark( s.subject().mark() ) {
  if constexpr( undoable< S > )
   f_t = s.checkpoint();
  s.subject().open();
  }

 /// the batch of \f$ b \f$, which no longer has it
 Batch( Batch && b ) noexcept
     : f_s( std::exchange( b.f_s , nullptr ) ) , f_ex( b.f_ex ) ,
       f_mark( b.f_mark ) , f_t( b.f_t ) { }

 /// not copied
 Batch( const Batch & ) = delete;
 /// not assigned
 Batch & operator=( const Batch & ) = delete;
 /// not assigned
 Batch & operator=( Batch && ) = delete;

 /// closes the batch, if still open; if its scope exits by an exception,
 /// the structure goes back to the checkpoint when it is undoable and the
 /// events are dropped, else the observers get `Rebuilt` (or the events,
 /// if the structure has no `Rebuilt`). It throws nothing: an exception of
 /// an observer at the close is not propagated (the observers are told all
 /// the same, and the one that threw gets `Rebuilt` or is marked as
 /// missed), so that a batch and a mute or another batch can unwind
 /// together; `close()` is the call that propagates it
 ~Batch() {
  if( ! f_s )
   return;
  if( std::uncaught_exceptions() > f_ex )
   abandon();
  else
   try {
    close();
    }
   catch( ... ) {
    }  // close() is the call that propagates it
  }

 /// closes the batch: the outermost one sends the events, coalesced;
 /// idempotent. If an observer throws, the observers after it are told all
 /// the same, each that threw gets `Rebuilt` (if the structure has it,
 /// else it is marked as missed [see `missed()` of the subject]), and the
 /// first exception goes on
 ///
 /// In pseudocode (beyond the book), with \f$ d \f$ the depth of the
 /// batches, \f$ B \f$ the events collected and \f$ M_o \f$ the kinds that
 /// the observer \f$ o \f$ wants:
 /// \f[
 /// \class{pseudocode}{\begin{array}{r@{\quad}l}
 /// 1 & \textbf{procedure}\ \mathrm{close}() \cr
 /// 2 & \quad d \gets d - 1;\ \textbf{if}\ d > 0\ \textbf{then}
 ///     \ \textbf{return} \cr
 /// 3 & \quad C \gets \mathrm{coalesce}( B );\ B \gets \emptyset \cr
 /// 4 & \quad \textbf{foreach}\ \text{observer } o\ \textbf{do} \cr
 /// 5 & \qquad C_o \gets \text{the events of } C \text{ whose kind is in }
 ///     M_o \cr
 /// 6 & \qquad \textbf{if}\ C_o = \emptyset\ \textbf{then}
 ///     \ \textbf{continue} \cr
 /// 7 & \qquad o.\mathrm{group\_begin}() \cr
 /// 8 & \qquad \textbf{if}\ o \text{ has a policy } p \textbf{ and }
 ///     p.\mathrm{scratch}( o.\mathrm{reoptStats}( |C_o| ) )
 ///     \ \textbf{then}\ o.\mathrm{on}( \mathrm{Rebuilt} ) \cr
 /// 9 & \qquad \textbf{else}\ o.\mathrm{on}( C_o ) \cr
 /// 10 & \qquad o.\mathrm{group\_end}()
 /// \end{array}}
 /// \f]
 void close( void ) {
  if( f_s ) {
   S * s = std::exchange( f_s , nullptr );
   s->subject().close( mod::detail::observed( *s ) );
   }
  }

 /// brings the structure back to where it was when the batch opened, and
 /// drops its events: the observers see nothing
 /// \pre the structure can go back to the checkpoint (`revertible()`,
 ///      when it has it)
 ADS_LEVEL_TAG void rollback( void )
  requires undoable< S >
 {
  if( f_s ) {
   ADS_PRE( revertible( *f_s ) );
   undo( *std::exchange( f_s , nullptr ) );
   }
  }

 /// whether `rollback()` may be called: the batch is open, on a structure
 /// that is undoable and can go back to the checkpoint of the batch
 [[nodiscard]] bool reverts( void ) const {
  if constexpr( undoable< S > )
   return( ( f_s != nullptr ) && revertible( *f_s ) );
  else
   return( false );
  }

 private:
 /// whether \f$ s \f$ can go back to the checkpoint of the batch: always,
 /// unless it tells otherwise by `revertible( t )`
 bool revertible( const S & s ) const {
  if constexpr( requires { s.revertible( f_t ); } )
   return( s.revertible( f_t ) );
  else
   return( true );
  }

 void abandon( void ) noexcept {
  S * s = std::exchange( f_s , nullptr );
  using L =
    typename std::remove_cvref_t< decltype( s->subject() ) >::modifications;
  if constexpr( undoable< S > )
   if( revertible( *s ) ) {
    undo( *s );
    return;
    }
  if constexpr( mod::contains_v< mod::Rebuilt , L > )
   s->subject().spoil();
  try {
   s->subject().close( mod::detail::observed( *s ) );
   }
  catch( ... ) {
   }  // the first exception wins
  }

 void undo( S & s ) noexcept {
  auto & sub = s.subject();
  sub.mute( false );  // the undo tells nobody
  try {
   s.rollback( f_t );
   }
  catch( ... ) {
   }
  try {
   sub.unmute( mod::detail::observed( s ) );  // in the batch: silent
   }
  catch( ... ) {
   }
  sub.discard( sub.since( f_mark ) );
  }

 S * f_s;   ///< the structure, if open
 int f_ex;  ///< the exceptions in flight at the open
 /// the events collected before the open, and the spoils of the buffer
 mod::detail::BatchMark f_mark;
 T f_t{};  ///< the checkpoint, if undoable

 };  // end( class Batch )

/// a batch on the structure \f$ s \f$, open while it lives: its events are
/// collected, and the outermost batch sends their net effect at its end
template< class S >
[[nodiscard]] Batch< S > batch( S & s )
{
 return( Batch< S >( s ) );
 }

/// a mute of RAII on the structure \f$ s \f$ [see quiet()]
template< class S >
class Quiet
{
 public:
 /// suspends the events of \f$ s \f$
 Quiet( S & s , bool rebuild ) : f_s( &s ) { s.subject().mute( rebuild ); }

 /// not copied
 Quiet( const Quiet & ) = delete;
 /// not assigned
 Quiet & operator=( const Quiet & ) = delete;

 /// ends the mute, if not yet ended; it throws nothing, as `~Batch()`
 /// [see `end()`]
 ~Quiet() {
  try {
   end();
   }
  catch( ... ) {
   }  // end() is the call that propagates it
  }

 /// ends the mute: `Rebuilt`, or the audit; idempotent; an exception of
 /// an observer goes on, the others told all the same
 void end( void ) {
  if( f_s ) {
   S * s = std::exchange( f_s , nullptr );
   s->subject().unmute( mod::detail::observed( *s ) );
   }
  }

 private:
 S * f_s;  ///< the structure, if muted

 };  // end( class Quiet )

/// a mute on the structure \f$ s \f$: no event while it lives, `Rebuilt`
/// to every observer at its end (inside a batch, the events collected
/// before are dropped, and the batch sends `Rebuilt` and the events
/// after the mute)
template< class S >
[[nodiscard]] Quiet< S > quiet( S & s )
{
 using L =
   typename std::remove_cvref_t< decltype( s.subject() ) >::modifications;
 static_assert( mod::contains_v< mod::Rebuilt , L > ,
		"ADS: quiet( s ) sends Rebuilt, which the structure does not "
		"emit; quiet( s , no_rebuild ) promises that nobody needs to "
		"know" );
 return( Quiet< S >( s , true ) );
 }

/// a mute on the structure \f$ s \f$ that nobody needs to know: no event,
/// and at the level of the audits the observers audited at its end
template< class S >
[[nodiscard]] Quiet< S > quiet( S & s , no_rebuild_t )
{
 return( Quiet< S >( s , false ) );
 }

/*--------------------------------------------------------------------------*/
/*------------------------------ CLASS Unheard -----------------------------*/
/*--------------------------------------------------------------------------*/

/// a guard of RAII under which the changes of the structure \f$ s \f$ are
/// not told to one observer, and are told to all the others as before
/// [see `as()`]: the static observer \f$ o \f$ (of a type that models
/// `mod::inhibitable`), or the dynamic one of number `id` when `O` is
/// `int`
template< class S , class O >
class Unheard
{
 public:
 /// keeps the static observer \f$ o \f$ of \f$ s \f$ from hearing
 Unheard( S & s , O & o )
  requires( ! std::is_same_v< O , int > )
     : f_s( &s ) , f_o( &o ) {
  if( ! s.subject().inhibit( o ) )
   f_s = nullptr;  // kept already, by an outer guard
  }

 /// keeps the observer number \f$ \mathit{id} \f$ of \f$ s \f$ from
 /// hearing
 Unheard( S & s , int id )
  requires( std::is_same_v< O , int > )
     : f_s( &s ) , f_id( id ) {
  s.subject().inhibitAt( id );
  }

 /// not copied
 Unheard( const Unheard & ) = delete;
 /// not assigned
 Unheard & operator=( const Unheard & ) = delete;

 /// the observer hears again, if not yet
 ~Unheard() { end(); }

 /// the observer hears the changes from now on; idempotent; the set of
 /// the observers kept may allocate: if it throws (`std::bad_alloc`), the
 /// observer is still kept and `end()` may be called again (in the
 /// destructor, which throws nothing, the program terminates)
 void end( void ) {
  if( f_s ) {
   if constexpr( std::is_same_v< O , int > )
    f_s->subject().releaseAt( f_id );
   else
    f_s->subject().release( *f_o );
   f_s = nullptr;
   }
  }

 private:
 S * f_s;            ///< the structure, while the observer is kept
 O * f_o = nullptr;  ///< the static observer
 int f_id = -1;      ///< the number of the dynamic one
 };  // end( class Unheard )

/// the changes of the structure \f$ s \f$ made while the guard lives are
/// not told to its static observer \f$ o \f$, in a batch and out of one,
/// and are told to all the others as before: e.g., an algorithm that
/// observes a model and changes it during its own run (a dive, a cut), and
/// so has no work of its own to repair, while the other observers of the
/// model hear of the change (\ref theory_ADS_modifications); the type of
/// \f$ o \f$ declares `static constexpr bool inhibitable = true`, and a
/// static observer that does not is tested for nothing at each delivery
template< class S , class O >
 requires( ! std::is_integral_v< O > )
[[nodiscard]] Unheard< S , O > as( S & s , O & o )
{
 return( Unheard< S , O >( s , o ) );
 }

/// the changes of \f$ s \f$ made while the guard lives are not told to
/// its dynamic observer of number \f$ \mathit{id} \f$, whose mask is set
/// aside meanwhile (no test per delivery); the guards of one observer nest
template< class S >
[[nodiscard]] Unheard< S , int > as( S & s , int id )
{
 return( Unheard< S , int >( s , id ) );
 }

/*--------------------------------------------------------------------------*/
/*------------------------------ CLASS Channel -----------------------------*/
/*--------------------------------------------------------------------------*/

/// \cond
namespace mod::detail
{

/// whether nobody may listen to the structure S (`NoObservers`)
template< class S >
inline constexpr bool silent =
  std::remove_cvref_t< decltype( std::declval< S & >().subject() ) >::none;

/// an empty member
struct NoHooks
{ };

/// the state of an open channel: its group hooks, the exceptions in flight
/// at its open, and whether it is open
struct OpenChannel
{
 ChannelHooks hooks;  ///< the group hooks begun
 int ex = 0;          ///< the exceptions in flight at the open
 bool live = true;    ///< whether open
 };

}  // end( namespace mod::detail )
/// \endcond

/// a batch of RAII over the structures \f$ s_1 , \ldots , s_k \f$, one
/// change of several structures told as one [see channel()]: a batch is
/// opened on each, and at the close of the channel the outermost batch of
/// each structure sends its net effect, in the order of the structures,
/// while every observer with group hooks gets one `group_begin()`, before
/// its first events of the channel, and one `group_end()`, after the last
/// batch has sent its events, however many of the structures it observes
/// (an observer is the same if it has the same address); the `Group` of
/// its `group_begin()` is that of the first structure that sends it
/// events. A channel or a batch opened inside a channel only counts, as a
/// batch inside a batch does. If the scope of the channel exits by an
/// exception, each batch is left as `Batch` leaves it (the structure back
/// to its checkpoint when it is undoable, `Rebuilt` otherwise); if an
/// observer throws at the close, the batches not yet closed are left in
/// the same way, the group hooks begun are ended, and the exception goes
/// on from `close()` (the destructor throws nothing). With `NoObservers` on
/// every structure the channel holds nothing and
/// does nothing (`silent`)
///
/// In pseudocode (beyond the book), \f$ H \f$ the observers begun:
/// \f[
/// \class{pseudocode}{\begin{array}{r@{\quad}l}
/// 1 & \textbf{procedure}\ \mathrm{close}() \cr
/// 2 & \quad H \gets \emptyset \cr
/// 3 & \quad \textbf{foreach}\ s_i\ \textbf{do}\ \text{close the batch of }
///     s_i \text{, a } \mathrm{group\_begin}( o ) \text{ only for }
///     o \notin H \text{, then } H \gets H \cup \{ o \} \text{, and no }
///     \mathrm{group\_end} \cr
/// 4 & \quad \textbf{foreach}\ o \in H \text{, the last begun first}
///     \ \textbf{do}\ o.\mathrm{group\_end}()
/// \end{array}}
/// \f]
template< class... S >
class Channel
{

 /// whether nobody may listen to any of the structures
 static constexpr bool none = ( mod::detail::silent< S > && ... );

 /// the batches, none if nobody may listen
 using Batches =
   std::conditional_t< none , std::tuple<> , std::tuple< Batch< S >... > >;

 /// the hooks, none if nobody may listen
 using Hooks =
   std::conditional_t< none , mod::detail::NoHooks ,
		       mod::detail::OpenChannel >;

 public:
 /// whether the channel holds nothing and does nothing: nobody may listen
 /// to any of its structures
 static constexpr bool silent = none;

 /// opens a batch on each of the structures \f$ s \f$
 explicit Channel( S &... s ) : f_b( open( s... ) ) {
  if constexpr( ! none )
   f_hooks.ex = std::uncaught_exceptions();
  }

 /// not copied
 Channel( const Channel & ) = delete;
 /// not assigned
 Channel & operator=( const Channel & ) = delete;

 /// closes the channel, if still open; if its scope exits by an
 /// exception, each batch is abandoned [see `Batch`]; it throws nothing,
 /// as `~Batch()`, and `close()` is the call that propagates an exception
 /// of an observer
 ~Channel() {
  if constexpr( ! none )
   if( std::exchange( f_hooks.live , false ) )
    try {
     finish( std::uncaught_exceptions() > f_hooks.ex );
     }
    catch( ... ) {
     }  // close() is the call that propagates it
  }

 /// closes the channel: each outermost batch sends its net effect, and
 /// each observer gets its group hooks once; idempotent
 void close( void ) {
  if constexpr( ! none )
   if( std::exchange( f_hooks.live , false ) )
    finish( false );
  }

 private:
 /// a batch on each structure, if anyone may listen
 static Batches open( S &... s ) {
  if constexpr( none ) {
   ( ( void )s , ... );
   return( Batches() );
   }
  else
   return( Batches( Batch< S >( s )... ) );
  }

 /// closes the batches, abandoned if failing or after an exception, then
 /// ends the groups begun
 void finish( bool failing ) {
  mod::detail::ChannelHooks * const outer = mod::detail::channelHooks();
  if( outer == nullptr )
   mod::detail::setChannelHooks( &f_hooks.hooks );
  std::exception_ptr first;
  std::apply( [ & ]( auto &... b ) { ( closeOne( b , failing , first ) ,
				       ... ); } ,
	      f_b );
  if( outer == nullptr ) {
   mod::detail::setChannelHooks( nullptr );
   for( std::size_t i = f_hooks.hooks.open.size() ; i-- > 0 ; )
    try {
     f_hooks.hooks.open[ i ].end( f_hooks.hooks.open[ i ].o );
     }
    catch( ... ) {
     if( ! first )
      first = std::current_exception();
     }
   f_hooks.hooks.open.clear();
   }
  if( first && ! failing )
   std::rethrow_exception( first );
  }

 /// closes the batch \f$ b \f$, or abandons it if failing or after the
 /// exception `first`
 template< class B >
 static void closeOne( B & b , bool failing , std::exception_ptr & first ) {
  if( failing || first ) {
   b.abandon();
   return;
   }
  try {
   b.close();
   }
  catch( ... ) {
   first = std::current_exception();
   }
  }

 ADS_NO_UNIQUE_ADDRESS Batches f_b;    ///< the batches
 ADS_NO_UNIQUE_ADDRESS Hooks f_hooks;  ///< the hooks and the state

 };  // end( class Channel )

/// a channel over the structures \f$ s \f$, open while it lives: their
/// events are collected, and at its end each outermost batch sends its net
/// effect, every observer getting its group hooks once [see `Channel`]
template< class... S >
[[nodiscard]] Channel< S... > channel( S &... s )
{
 return( Channel< S... >( s... ) );
 }

/*--------------------------------------------------------------------------*/
/*------------------------------ CLASS UndoLog -----------------------------*/
/*--------------------------------------------------------------------------*/

/// an observer that records the invertible events of `L`, which carry the
/// old values, and brings a structure back to a checkpoint by replaying
/// their inverses through its `apply()`, in one batch: any structure with
/// `apply()` becomes undoable, at one event per change
///
/// In pseudocode (beyond the book), with \f$ R \f$ the events recorded:
/// \f[
/// \class{pseudocode}{\begin{array}{r@{\quad}l}
/// 1 & \textbf{procedure}\ \mathrm{rollback}( s , t ) \cr
/// 2 & \quad \text{open a batch on } s;\ \text{stop recording} \cr
/// 3 & \quad \textbf{while}\ |R| > t\ \textbf{do} \cr
/// 4 & \qquad e \gets \text{the last event of } R;
///     \ s.\mathrm{apply}( e^{-1} );\ \text{remove it from } R \cr
/// 5 & \quad \text{close the batch};\ \text{record again}
/// \end{array}}
/// \f]
template< class L >
class UndoLog
{
 public:
 using Event = mod::variant_t< L >;  ///< an event recorded

 /// records \f$ e \f$
 template< class E >
  requires( mod::contains_v< E , L > && mod::invertible< E > )
 void on( const E & e ) noexcept( mod::must_not_throw< E > ) {
  if( f_replay )
   return;
  if constexpr( mod::must_not_throw< E > ) {
   try {
    f_log.push_back( Event( e ) );
    }
   catch( ... ) {  // a hole: no rollback before it
    forget();
    ++f_base;
    f_floor = f_base;
    }
   }
  else
   f_log.push_back( Event( e ) );
  }

 /// forgets the events recorded, which can no longer be undone: an event
 /// with no inverse (the deletion of a node of a graph) is a hole
 template< class E >
  requires( mod::contains_v< E , L > && ! mod::invertible< E > )
 void on( const E & ) noexcept {
  if( ! f_replay )
   forget();
  }

 /// forgets the events recorded, which can no longer be undone
 void on( const mod::Cleared & ) noexcept { forget(); }
 /// forgets the events recorded
 void on( const mod::Rebuilt & ) noexcept { forget(); }
 /// forgets the events recorded
 template< class A >
 void on( const mod::Replaced< A > & ) noexcept {
  forget();
  }

 /// the checkpoint of now
 [[nodiscard]] std::size_t checkpoint( void ) const {
  return( f_base + f_log.size() );
  }

 /// the events recorded since the oldest checkpoint still valid
 [[nodiscard]] std::size_t size( void ) const { return( f_log.size() ); }

 /// \f$ s \f$ back to the checkpoint \f$ t \f$, by `s.apply()` of the
 /// inverses, in one batch, so that the other observers get their net
 /// effect; if an `apply()` throws, the batch goes back to its open when
 /// the structure is undoable, the log kept whole, else the events whose
 /// inverses were applied leave it, so that a later rollback undoes the
 /// others; the exception goes on
 /// \pre \f$ t \f$ is a checkpoint of this log, not older than its last
 ///      `Cleared`, `Rebuilt` or `Replaced`
 template< class S >
 ADS_LEVEL_TAG void rollback( S & s , std::size_t t );

 private:
 /// the events after the first \f$ k \f$, undone, out of the log
 void forgetAfter( std::size_t k ) noexcept {
  f_log.erase( f_log.begin() + std::ptrdiff_t( k ) , f_log.end() );
  }

 void forget( void ) noexcept {
  f_base += f_log.size();
  f_log.clear();
  f_floor = f_base;
  }

 std::vector< Event > f_log;  ///< the events recorded
 std::size_t f_base = 0;      ///< the checkpoint of the first of them
 std::size_t f_floor = 0;     ///< the oldest checkpoint valid
 bool f_replay = false;       ///< whether a rollback is replaying

 };  // end( class UndoLog )

/*--------------------------------------------------------------------------*/
/*------------------------------ CLASS Shadow ------------------------------*/
/*--------------------------------------------------------------------------*/

/// an observer that forwards every event to an incremental observer and
/// to one that computes from scratch, and compares their answers at each
/// query by `Eq`: an audit of the incremental one by recomputation, at a
/// cost of about twice the work; with `every( k )`, \f$ k > 1 \f$, the
/// observer from scratch hears no event and is told `Rebuilt` after one
/// batch in \f$ k \f$ (an event out of a batch counts as one), and only the
/// queries after it, before the next event, are compared, so that the audit
/// costs about \f$ 1 + 1 / k \f$ times the work and can stay on in a long
/// run (since 0.2.0)
template< class Inc , class Scratch , class Eq = std::equal_to<> >
class Shadow
{

 /// whether \f$ O \f$ hears `E`, by its `on()` or, if a view, by its
 /// `on( Rebuilt )` [see `mod::view`]
 template< class O , class E >
 static constexpr bool hears = mod::detail::calls< mod::Direct , O , E >;

 template< class E >
 static constexpr bool forwarded = hears< Inc , E > || hears< Scratch , E >;

 template< class E >
 static constexpr bool nothrow_for =
   ( ! hears< Inc , E > ||
     mod::detail::calls_nothrow< mod::Direct , Inc , E > ) &&
   ( ! hears< Scratch , E > ||
     mod::detail::calls_nothrow< mod::Direct , Scratch , E > );

 public:
 /// what a shadow counts
 struct Counts
 {
  std::uint64_t events = 0;      ///< the events forwarded
  std::uint64_t queries = 0;     ///< the queries compared
  std::uint64_t mismatches = 0;  ///< the queries whose answers differ
  /// the queries not compared, the observer from scratch being behind
  /// (since 0.2.0)
  std::uint64_t skipped = 0;
  /// the `Rebuilt` told to the observer from scratch by `every()` (since
  /// 0.2.0)
  std::uint64_t rebuilds = 0;
  };

 /// the shadow of \f$ i \f$ by \f$ s \f$, compared by \f$ \mathit{eq} \f$
 Shadow( Inc & i , Scratch & s , Eq eq = Eq() )
     : f_inc( i ) , f_scr( s ) , f_eq( std::move( eq ) ) { }

 /// forwards \f$ e \f$ to both, to those that want it
 template< class E >
  requires( forwarded< E > )
 void on( const E & e ) noexcept( nothrow_for< E > ) {
  ++f_counts.events;
  if constexpr( hears< Inc , E > )
   mod::Direct::one( f_inc , e );
  if( f_every == 1 ) {
   if constexpr( hears< Scratch , E > )
    mod::Direct::one( f_scr , e );
   }
  else {
   f_fresh = false;
   if( ! f_open )
    tick();
   }
  }

 /// the group hooks of both, where they have them (of the incremental one
 /// alone with `every( k )`, \f$ k > 1 \f$)
 void group_begin( const mod::Group & g ) {
  f_open = true;
  begin( f_inc , g );
  if( f_every == 1 )
   begin( f_scr , g );
  }

 /// the end of a group for both, and with `every( k )` the count of the
 /// batches
 void group_end( void ) {
  f_open = false;
  if constexpr( mod::groups< Inc > )
   f_inc.group_end();
  if( f_every == 1 ) {
   if constexpr( mod::groups< Scratch > )
    f_scr.group_end();
   }
  else
   tick();
  }

 /// the observer from scratch told one batch in \f$ k \f$ alone, by
 /// `Rebuilt`, \f$ k = 1 \f$ (the default) every event; the count of the
 /// batches starts again (since 0.2.0)
 /// \pre \f$ k \ge 1 \f$, no batch is open; the observer from scratch
 ///      hears `Rebuilt` (recomputes from the structure), unless
 ///      \f$ k = 1 \f$
 ADS_LEVEL_TAG void every( std::size_t k ) {
  ADS_PRE( ( k >= 1 ) && ! f_open );
  if constexpr( ! hears< Scratch , mod::Rebuilt > ) {
   ADS_PRE( k == 1 );
   }
  if( ( k > 1 ) && ( f_every == 1 ) )
   f_fresh = true;  // it has heard every event so far
  if( ( k == 1 ) && ! f_fresh )
   rebuildScratch();
  f_every = k;
  f_seen = 0;
  }

 /// the \f$ k \f$ of `every( k )` (since 0.2.0)
 [[nodiscard]] std::size_t every( void ) const { return( f_every ); }

 /// whether the observer from scratch has heard every change so far, so
 /// that a query is compared (since 0.2.0)
 [[nodiscard]] bool fresh( void ) const { return( f_fresh ); }

 /// `flush()` of both, where they have it
 void flush( void ) {
  if constexpr( mod::lazy< Inc > )
   f_inc.flush();
  if constexpr( mod::lazy< Scratch > )
   f_scr.flush();
  }

 /// the answer of the incremental observer to \f$ f \f$, compared with
 /// that of the other one (a violation at the level of the audits if they
 /// differ)
 template< class F >
  requires( ! forwarding_query_tag< std::remove_cvref_t< F > > )
 ADS_LEVEL_TAG auto query( F && f ) {
  auto a = f( f_inc );
  if( ! f_fresh ) {
   ++f_counts.skipped;
   return( a );
   }
  const bool same = agreeOn( a , f( f_scr ) );
  ADS_AUDIT( same );
  return( a );
  }

 /// the answer of the composition of the two observers to the forwarded
 /// query of the tag `T` [see `Capabilities.h`], the meet of theirs
 template< meetable_query T >
 [[nodiscard]] static constexpr auto query( T ) noexcept {
  return( query_meet_v< Inc , Scratch , T > );
  }

 /// whether the two observers give the same answer to \f$ f \f$, true
 /// (and counted as skipped) when the observer from scratch is behind
 template< class F >
 [[nodiscard]] bool agree( F && f ) {
  if( ! f_fresh ) {
   ++f_counts.skipped;
   return( true );
   }
  return( agreeOn( f( f_inc ) , f( f_scr ) ) );
  }

 /// the audits of both, where they have them
 template< class S >
 [[nodiscard]] bool audit( const S & s ) const {
  bool ok = true;
  if constexpr( mod::auditable< Inc , S > )
   ok = ok && bool( f_inc.audit( s ) );
  if constexpr( mod::auditable< Scratch , S > )
   ok = ok && bool( f_scr.audit( s ) );
  return( ok );
  }

 /// the counts
 [[nodiscard]] const Counts & counts( void ) const { return( f_counts ); }

 /// the incremental observer
 [[nodiscard]] Inc & incremental( void ) { return( f_inc ); }
 /// the observer from scratch
 [[nodiscard]] Scratch & scratch( void ) { return( f_scr ); }

 private:
 template< class O >
 static void begin( O & o , const mod::Group & g ) {
  if constexpr( mod::groups< O > )
   mod::Direct::begin( o , g );
  }

 template< class A , class B >
 bool agreeOn( const A & a , const B & b ) {
  ++f_counts.queries;
  const bool same = f_eq( a , b );
  if( ! same )
   ++f_counts.mismatches;
  return( same );
  }

 /// one more batch with `every( k )`: the observer from scratch rebuilt
 /// at the \f$ k \f$-th
 void tick( void ) noexcept {
  if( ++f_seen >= f_every ) {
   f_seen = 0;
   rebuildScratch();
   }
  }

 /// `Rebuilt` to the observer from scratch, which is then fresh
 void rebuildScratch( void ) noexcept {
  if constexpr( hears< Scratch , mod::Rebuilt > ) {
   mod::Direct::one( f_scr , mod::Rebuilt() );
   ++f_counts.rebuilds;
   f_fresh = true;
   }
  }

 Inc & f_inc;              ///< the incremental observer
 Scratch & f_scr;          ///< the observer from scratch
 Eq f_eq;                  ///< the equality of the answers
 Counts f_counts;          ///< the counts
 std::size_t f_every = 1;  ///< one batch in f_every to the one from scratch
 std::size_t f_seen = 0;   ///< the batches since the last Rebuilt
 bool f_fresh = true;      ///< whether the one from scratch is up to date
 bool f_open = false;      ///< whether a batch is open

 };  // end( class Shadow )

/*--------------------------------------------------------------------------*/
/*-------------------------- CLASS RelaxationRelay -------------------------*/
/*--------------------------------------------------------------------------*/

namespace mod
{

/// \cond
namespace detail
{

/// whether the event `E` declares `self_contained`, true if it does not
template< class E >
constexpr bool declared_self_contained( void )
{
 if constexpr( inner_v< E > )
  return( declared_self_contained< typename E::event >() );
 else if constexpr( requires { E::self_contained; } )
  return( bool( E::self_contained ) );
 else
  return( true );
 }

}  // end( namespace detail )
/// \endcond

/// whether the event `E` holds nothing that its structure owns, and so may
/// be kept after the call that tells it, on another thread or in a file:
/// not a bulk event or a permutation, whose spans point into the structure
/// (or the subject), and not an event that declares `self_contained` false
/// (one of a client that holds a pointer, say) (since 0.2.0)
template< class E >
inline constexpr bool self_contained_v =
  ( role_of< E > != Role::BulkInsert ) &&
  ( role_of< E > != Role::BulkErase ) && ( role_of< E > != Role::Permute ) &&
  detail::declared_self_contained< E >();

/// whether the event `E` may be written as its bytes and read back on a
/// machine of the same byte order: self-contained and trivially copyable
/// (since 0.2.0)
template< class E >
inline constexpr bool loggable_v =
  self_contained_v< E > && std::is_trivially_copyable_v< E >;

/// a bound of the optimum of a problem of the sense `S` after the changes
/// \f$ s \f$ of the values of its items, from a bound \f$ b \f$ valid
/// before them, with no solve, in \f$ O( |s| ) \f$ time: for an objective
/// \f$ \sum_e c_e x_e \f$ over a feasible set that does not change, each
/// \f$ x_e \in [ 0 , u ] \f$ (\f$ u = 1 \f$ for the items of a path, a
/// selection, a tour), \f$ b - u \sum_{e : c'_e < c_e} ( c_e - c'_e ) \f$
/// when minimizing and \f$ b + u \sum_{e : c'_e > c_e} ( c'_e - c_e ) \f$
/// when maximizing, by weak duality on the old certificate (the bound of
/// a stored dual vector moved by the changes of the costs it prices); the
/// changes that only worsen the optimum leave \f$ b \f$ as it is [see
/// `validity()`], and two changes of one item in \f$ s \f$ are counted
/// apart, which keeps the bound valid (since 0.2.0)
/// \pre the events of \f$ s \f$ have `from` and `to` (a `Changed`, a
///      `LabelChanged` whose items number at most \f$ u \f$ in a solution),
///      and the objective is that sum
template< Sense S , class E , class V >
[[nodiscard]] constexpr V shiftedBound( V b , std::span< const E > s ,
					V u = V( 1 ) )
{
 V d = V();
 for( const E & e : s ) {
  const auto & c = origin( e );
  if constexpr( S == Sense::minimize ) {
   if( c.to < c.from )
    d += V( c.from - c.to );
   }
  else if( c.from < c.to )
   d += V( c.to - c.from );
  }
 if constexpr( S == Sense::minimize )
  return( b - u * d );
 else
  return( b + u * d );
 }

}  // end( namespace mod )

/// an observer that keeps the observer \f$ o \f$ of the events `L`, which
/// holds a relaxation of a problem of the sense `S` (a heuristic, an
/// abstraction, a bound), valid at the least work: an event that may loosen
/// the problem [see `mod::loosening()`] reaches \f$ o \f$ at once, since
/// without it the relaxation could pass the optimum, after the queue when
/// the queue holds an event of its handle or of a kind that it does not
/// commute with [see `mod::commute_traits`] (and always, for an event that
/// names no item), so that \f$ o \f$ reads every value in its order; one
/// that cannot loosen the problem, which leaves the relaxation valid
/// though looser, is queued, and the queue reaches \f$ o \f$ as its net
/// effect [see `mod::coalesce_traits`] when the recompute policy `P` finds
/// it too long for an instance of size \f$ n \f$ (its `scratch()` on the
/// events queued), at `flush()`, or never, by `drop()`. So a relaxation
/// whose costs only rise (an abstraction whose arc costs are the least over
/// their preimages, `mod::reduce::min`) hears no raise until it is asked to
/// be tighter, and a decrease at once. The events reach \f$ o \f$ one at a
/// time, out of any batch, and only those of the kinds that it hears; the
/// bulk events and the permutations, whose spans live only as long as the
/// call [see `mod::self_contained_v`], are never queued (since 0.2.0)
///
/// In pseudocode (beyond the book), with \f$ Q \f$ the queue and
/// \f$ \lambda \f$ the effects that loosen:
/// \f[
/// \class{pseudocode}{\begin{array}{r@{\quad}l}
/// 1 & \textbf{procedure}\ \mathrm{on}( e ) \cr
/// 2 & \quad \textbf{if}\ \mathrm{effects}( e ) \cap \lambda \ne \emptyset
///     \ \textbf{or}\ e \text{ is not self-contained}\ \textbf{then}
///     \ \textbf{if}\ Q \text{ holds an event that } e \text{ does
///     not commute with}\ \textbf{then}\ \mathrm{flush}();
///     \ o.\mathrm{on}( e ) \cr
/// 3 & \quad \textbf{else}\ Q \gets Q \cdot e;\ \textbf{if}
///     \ P.\mathrm{scratch}( |Q| , n )\ \textbf{then}\ \mathrm{flush}()
///     \cr
/// 4 & \textbf{procedure}\ \mathrm{flush}() \cr
/// 5 & \quad \textbf{foreach}\ x \in \mathrm{coalesce}( Q )\ \textbf{do}
///     \ o.\mathrm{on}( x );\quad Q \gets \emptyset
/// \end{array}}
/// \f]
template< class O , class L , mod::Sense S = mod::Sense::minimize ,
	  class P = RatioPolicy >
class RelaxationRelay
{

 using Var = mod::variant_t< L >;  ///< an event

 /// whether \f$ o \f$ hears `E`
 template< class E >
 static constexpr bool hears = mod::detail::calls< mod::Direct , O , E >;

 /// whether \f$ o \f$ may hear `Rebuilt`, its fallback after a fault
 static constexpr bool rebuilds = hears< mod::Rebuilt >;

/*--------------------------------------------------------------------------*/
 public:
 /// what a relay counts
 struct Counts
 {
  std::uint64_t forwarded = 0;  ///< the events that loosen, sent at once
  std::uint64_t deferred = 0;   ///< the events queued
  std::uint64_t flushes = 0;    ///< the queues sent
  std::uint64_t delivered = 0;  ///< the net events of the queues sent
  std::uint64_t dropped = 0;    ///< the events queued and dropped
  };

 /// the relay to \f$ o \f$, of an instance of size \f$ n \f$, with the
 /// policy \f$ p \f$
 RelaxationRelay( O & o , std::size_t n , P p = P() )
     : f_o( o ) , f_n( n ) , f_p( std::move( p ) ) , f_hs( words( n ) ) { }

 /// \f$ e \f$ to \f$ o \f$ at once if it may loosen the problem (or is not
 /// self-contained), after the queue, else queued; an event that must not
 /// throw [see `mod::must_not_throw`] whose queue cannot be sent or kept
 /// leaves the relaxation to be rebuilt, by `Rebuilt` at the next
 /// `flush()`
 template< class E >
  requires( mod::contains_v< E , L > && hears< E > )
 void on( const E & e ) noexcept( mod::must_not_throw< E > ) {
  if constexpr( mod::must_not_throw< E > ) {
   try {
    take( e );
    }
   catch( ... ) {
    forget();
    f_lost = true;
    }
   if constexpr( ( mod::role_of< E > == mod::Role::Clear ) ||
		 ( mod::role_of< E > == mod::Role::Rebuild ) )
    f_lost = false;  // o forgets all it knew
   }
  else
   take( e );
  }

 /// the queue sent to \f$ o \f$ as its net effect, and emptied; after a
 /// fault, `Rebuilt` in its place
 void flush( void ) {
  if( f_lost ) [[unlikely]] {
   forget();
   f_lost = false;
   if constexpr( rebuilds )
    mod::Direct::one( f_o , mod::Rebuilt() );
   return;
   }
  if( f_q.empty() )
   return;
  ++f_counts.flushes;
  std::vector< Var > C =
    mod::coalesce_traits< L >::coalesce( std::span< const Var >( f_q ) );
  forget();
  try {
   for( const Var & x : C ) {
    std::visit(
      [ & ]( const auto & y ) {
       using Y = std::decay_t< decltype( y ) >;
       if constexpr( hears< Y > ) {
	++f_counts.delivered;
	mod::Direct::one( f_o , y );
        }
       } ,
      x );
    }
   }
  catch( ... ) {
   f_lost = true;  // o missed the rest
   throw;
   }
  }

 /// the queue dropped: the relaxation stays valid, and as loose as now
 void drop( void ) noexcept {
  f_counts.dropped += f_q.size();
  forget();
  }

 /// the events queued
 [[nodiscard]] std::size_t queued( void ) const noexcept {
  return( f_q.size() );
  }

 /// the size of the instance set to \f$ n \f$, the queue sent first if
 /// the filter of its handles must change
 void resize( std::size_t n ) {
  if( words( n ) != f_hs.size() ) {
   flush();
   f_hs.assign( words( n ) , 0 );
   }
  f_n = n;
  }

 /// the recompute policy
 [[nodiscard]] P & policy( void ) noexcept { return( f_p ); }

 /// the counts
 [[nodiscard]] const Counts & counts( void ) const noexcept {
  return( f_counts );
  }

 /// the observer of the relaxation
 [[nodiscard]] O & target( void ) noexcept { return( f_o ); }

/*--------------------------------------------------------------------------*/
 private:
 /// \f$ e \f$ sent or queued
 template< class E >
 void take( const E & e ) {
  if( ! mod::self_contained_v< E > ||
      ( ( mod::effects( e ) & mod::loosening( S ) ) != 0 ) ) {
   if( ! passes( e ) )
    flush();
   ++f_counts.forwarded;
   mod::Direct::one( f_o , e );
   return;
   }
  if constexpr( mod::self_contained_v< E > ) {
   f_q.push_back( Var( e ) );
   ++f_counts.deferred;
   f_kinds |= std::uint64_t( 1 ) << mod::index_v< E , L >;
   if constexpr( keyed< E > )
    mark( e.h );
   ReoptStats s;
   s.events = f_q.size();
   s.size = f_n;
   if( bool( f_p.scratch( s ) ) )
    flush();
   }
  }

 /// the queue emptied, with its kinds and its handles
 void forget( void ) noexcept {
  f_q.clear();
  f_kinds = 0;
  std::fill( f_hs.begin() , f_hs.end() , std::uint64_t( 0 ) );
  }

 /// whether the event `E` names an item by its handle `h`, which the filter
 /// of the handles queued can hash
 template< class E >
 static constexpr bool keyed =
   ! mod::inner_v< E > && mod::detail::item_role< E > &&
   requires( const E & x ) {
    typename E::handle_type;
    DefaultHash< typename E::handle_type >()( x.h );
    };

 /// whether the event \f$ e \f$ may reach \f$ o \f$ before the queue:
 /// the queue is empty, or \f$ e \f$ is an event of an item that commutes
 /// with every kind queued (by the list, see `mod::commute_traits`) and no
 /// event of its handle is queued, by a filter of the handles, exact for
 /// the integral handles below the bits of the filter, whose false
 /// positives only send the queue first
 template< class E >
 [[nodiscard]] bool passes( const E & e ) const {
  if( f_q.empty() )
   return( true );
  if constexpr( keyed< E > ) {
   constexpr std::uint64_t bar =
     mod::detail::noncommuting< L >[ mod::index_v< E , L > ];
   if( ( f_kinds & bar ) != 0 )
    return( false );
   const std::uint64_t b = bit( e.h );
   return( ( ( f_hs[ ( b >> 6 ) & ( f_hs.size() - 1 ) ] >> ( b & 63 ) ) &
	      1u ) == 0 );
   }
  else
   return( false );
  }

 /// the place of the handle \f$ h \f$ in the filter: an integral handle
 /// itself, so that the handles of an instance of size \f$ n \f$ in
 /// \f$ [ 0 , n ) \f$ never share a bit, any other its hash under a fixed
 /// seed, so that a run sends the queue at the same events as any other
 template< class H >
 [[nodiscard]] static std::uint64_t bit( const H & h ) {
  if constexpr( std::is_integral_v< H > )
   return( std::uint64_t( h ) );
  else {
   static const DefaultHash< H > c_h = detail::fixedHash< DefaultHash< H > >();
   return( std::uint64_t( c_h( h ) ) );
   }
  }

 /// the handle \f$ h \f$ marked as queued
 template< class H >
 void mark( const H & h ) {
  const std::uint64_t b = bit( h );
  f_hs[ ( b >> 6 ) & ( f_hs.size() - 1 ) ] |= std::uint64_t( 1 ) << ( b & 63 );
  }

 /// the words of a filter of the handles of an instance of size \f$ n \f$:
 /// a bit per item, rounded up to a power of 2, at least one word
 [[nodiscard]] static std::size_t words( std::size_t n ) {
  return( std::bit_ceil( n < 64 ? std::size_t( 64 ) : n ) / 64 );
  }

 O & f_o;                    ///< the observer of the relaxation
 std::size_t f_n;            ///< the size of the instance
 P f_p;                      ///< the recompute policy
 std::vector< Var > f_q;     ///< the events queued
 Counts f_counts;            ///< the counts
 bool f_lost = false;        ///< whether o missed events, to be rebuilt
 std::uint64_t f_kinds = 0;  ///< the kinds queued, as bits
 /// the filter of the handles queued, a bit per item
 std::vector< std::uint64_t > f_hs;

 };  // end( class RelaxationRelay )

/*--------------------------------------------------------------------------*/
/*----------------------------- CLASS EventLog -----------------------------*/
/*--------------------------------------------------------------------------*/

namespace mod
{

/// the net events of the batches of a structure of the events `L`, one
/// record per batch, as an observer and a persistent structure [see
/// `Persistent` in `external/Persistence.h`]: a trace of the changes that
/// a copy of the structure replays by `replay()` and its `apply()`, the
/// same for every program that reads it (the benchmarks of an incremental
/// algorithm), and that a process sends to another as bytes. A record is
/// the kinds of its events, one byte each, and their bytes; an event of a
/// kind that is not loggable [see `loggable_v`] is written as `Rebuilt`,
/// which `L` must then have, so that a replay tells that anything may have
/// changed. A batch costs \f$ 16 \f$ bytes and an event of the kind `E`
/// \f$ 1 + \mathrm{sizeof}( E ) \f$; the bytes of an event are those of the
/// machine (its padding included), and a log is read on a machine of the
/// byte order that wrote it (since 0.2.0)
template< class L >
class EventLog
{

 using Var = variant_t< L >;  ///< an event
 static constexpr std::size_t K = L::size;
 static_assert( K <= 255 , "ADS: at most 255 kinds of event in a log" );

 /// the bytes of each kind, 0 for a kind that is not loggable
 static constexpr std::array< std::size_t , K > c_bytes =
   []< std::size_t... I >( std::index_sequence< I... > ) {
    return( std::array< std::size_t , K >{
      ( loggable_v< std::variant_alternative_t< I , Var > >
	  ? sizeof( std::variant_alternative_t< I , Var > )
	  : std::size_t( 0 ) )... } );
    }( std::make_index_sequence< K >() );

 /// the maker of an event from its bytes
 using Maker = Var ( * )( const std::uint8_t * );

 /// the byte order of the machine, 1 little and 2 big
 static constexpr std::uint8_t c_order =
   std::endian::native == std::endian::little ? 1 : 2;

/*--------------------------------------------------------------------------*/
 public:
 /// the name of the structure in a file
 static constexpr std::string_view persistName = "EventLog";

 /// the tag of the kinds of the events and of their bytes, so that a log
 /// of another list is not read as one of `L`
 [[nodiscard]] static constexpr std::uint64_t persistTag( void ) {
  std::uint64_t h = 0xcbf29ce484222325ull;  // FNV-1a
  for( std::size_t i = 0 ; i <= K ; ++i ) {
   h ^= std::uint64_t( i < K ? c_bytes[ i ] : K );
   h *= 0x100000001b3ull;
   }
  return( h );
  }

 /// \f$ e \f$, out of a batch, as a batch of one event
 template< class E >
  requires contains_v< E , L >
 void on( const E & e ) noexcept( must_not_throw< E > ) {
  if constexpr( must_not_throw< E > ) {
   try {
    one( e );
    close();
    }
   catch( ... ) {
    lost();
    }
   }
  else {
   one( e );
   close();
   }
  }

 /// the net events \f$ s \f$ of a batch, as one record
 void on( std::span< const Var > s ) { append( s ); }

 /// the events \f$ s \f$ appended as one batch
 void append( std::span< const Var > s ) {
  const std::size_t k = f_kind.size() , d = f_data.size();
  try {
   for( const Var & x : s )
    std::visit( [ & ]( const auto & e ) { one( e ); } , x );
   close();
   }
  catch( ... ) {  // no half batch
   f_kind.resize( k );
   f_data.resize( d );
   throw;
   }
  }

 /// the batches
 [[nodiscard]] std::size_t batches( void ) const { return( f_end.size() ); }

 /// the events
 [[nodiscard]] std::size_t events( void ) const { return( f_kind.size() ); }

 /// the bytes of the records, those of a file but for its header and its
 /// alignment
 [[nodiscard]] std::size_t bytes( void ) const {
  return( f_kind.size() + f_data.size() + 16 * f_end.size() );
  }

 /// the batches that a fault of memory left out, at an event that must
 /// not throw
 [[nodiscard]] std::size_t holes( void ) const { return( f_holes ); }

 /// the calls `f( x )` on the events of the batch \f$ b \f$, in their order
 /// \pre \f$ b < \f$ `batches()`
 template< class F >
 ADS_LEVEL_TAG void replay( std::size_t b , F && f ) const {
  ADS_PRE( b < f_end.size() );
  std::size_t j = b == 0 ? 0 : std::size_t( f_at[ b - 1 ] );
  for( std::size_t i = b == 0 ? 0 : std::size_t( f_end[ b - 1 ] ) ;
       i < std::size_t( f_end[ b ] ) ; ++i ) {
   const std::size_t k = f_kind[ i ];
   f( make( k , f_data.data() + j ) );
   j += c_bytes[ k ];
   }
  }

 /// the calls `f( s )` on the events \f$ s \f$ of each batch, a span, in
 /// the order of the batches: `f` may tell them to a structure by its
 /// `apply()`, in a batch of its own
 template< class F >
 void replay( F && f ) const {
  std::vector< Var > v;
  for( std::size_t b = 0 ; b < f_end.size() ; ++b ) {
   v.clear();
   replay( b , [ & ]( Var && x ) { v.push_back( std::move( x ) ); } );
   f( std::span< const Var >( v ) );
   }
  }

 /// the log emptied
 void clear( void ) noexcept {
  f_kind.clear();
  f_data.clear();
  f_end.clear();
  f_at.clear();
  f_holes = 0;
  }

 /// the members, for `Persistence.h`
 template< class A >
 void persist( A & a ) {
  std::uint8_t o = c_order;
  a( f_kind , f_data , f_end , f_at , f_holes , o );
  if constexpr( A::loading ) {
   a.require( o == c_order , "an EventLog of another byte order" );
   a.require( f_end.size() == f_at.size() , "the batches of an EventLog" );
   std::uint64_t e = 0 , d = 0;
   std::size_t i = 0;
   for( std::size_t b = 0 ; b < f_end.size() ; ++b ) {
    a.require( ( f_end[ b ] >= e ) && ( f_end[ b ] <= f_kind.size() ) ,
	       "the events of an EventLog" );
    for( ; i < f_end[ b ] ; ++i ) {
     a.require( ( f_kind[ i ] < K ) && ( c_bytes[ f_kind[ i ] ] > 0 ) ,
		"the kinds of an EventLog" );
     d += c_bytes[ f_kind[ i ] ];
     }
    a.require( f_at[ b ] == d , "the bytes of an EventLog" );
    e = f_end[ b ];
    }
   a.require( ( e == f_kind.size() ) && ( d == f_data.size() ) ,
	      "the end of an EventLog" );
   }
  }

/*--------------------------------------------------------------------------*/
 private:
 /// the event \f$ e \f$ written, `Rebuilt` if it is not loggable
 template< class E >
 void one( const E & e ) {
  if constexpr( loggable_v< E > ) {
   f_kind.push_back( std::uint8_t( index_v< E , L > ) );
   const auto * p = reinterpret_cast< const std::uint8_t * >( &e );
   f_data.insert( f_data.end() , p , p + sizeof( E ) );
   }
  else {
   static_assert( contains_v< Rebuilt , L > ,
		  "ADS: an event that cannot be logged is logged as Rebuilt, "
		  "which the list must have" );
   one( Rebuilt() );
   }
  }

 /// the end of a batch
 void close( void ) {
  f_end.push_back( f_kind.size() );
  f_at.push_back( f_data.size() );
  }

 /// a batch left out by a fault of memory
 void lost( void ) noexcept {
  f_kind.resize( f_end.empty() ? 0 : std::size_t( f_end.back() ) );
  f_data.resize( f_at.empty() ? 0 : std::size_t( f_at.back() ) );
  ++f_holes;
  }

 /// the event of the kind \f$ k \f$ from its bytes at \f$ p \f$
 static Var make( std::size_t k , const std::uint8_t * p ) {
  static constexpr std::array< Maker , K > c_make =
    makers( std::make_index_sequence< K >() );
  return( c_make[ k ]( p ) );
  }

 /// the makers of the kinds
 template< std::size_t... I >
 static constexpr std::array< Maker , K >
 makers( std::index_sequence< I... > ) {
  return( std::array< Maker , K >{ &makeOf< I >... } );
  }

 /// the event of the kind I from its bytes at \f$ p \f$
 template< std::size_t I >
 static Var makeOf( const std::uint8_t * p ) {
  using E = std::variant_alternative_t< I , Var >;
  if constexpr( loggable_v< E > ) {
   std::array< std::uint8_t , sizeof( E ) > b;
   std::memcpy( b.data() , p , sizeof( E ) );
   return( Var( std::in_place_index< I > , std::bit_cast< E >( b ) ) );
   }
  else
   return( Var( Rebuilt() ) );  // never: such a kind is never written
  }

 std::vector< std::uint8_t > f_kind;  ///< the kind of each event
 std::vector< std::uint8_t > f_data;  ///< the bytes of the events
 std::vector< std::uint64_t > f_end;  ///< the events at the end of each batch
 std::vector< std::uint64_t > f_at;   ///< the bytes at the end of each batch
 std::uint64_t f_holes = 0;           ///< the batches left out

 };  // end( class EventLog )

/*--------------------------------------------------------------------------*/
/*----------------------------- CLASS Deferred -----------------------------*/
/*--------------------------------------------------------------------------*/

/// an observer of the events `L` that any thread may tell, and that the
/// thread of its consumer reads later: `on( e )` stores \f$ e \f$ in the
/// inbox `Inbox`, a queue of many producers and one consumer of
/// `variant_t< L >` with `push()` and `consume( f )` (`MPSCInbox` or
/// `OrderedMPSCInbox` of `concurrent/MPSCInbox.h`), at the cost of its
/// push, and `take( f )` gives \f$ f \f$ the net effect of the events
/// taken [see `coalesce_traits`] as one span: the changer pays a store per
/// event instead of the work of the observer, and the observer, e.g., a
/// search that repairs its answer at its own pace, reads the changes made
/// while it ran. The events of one producer keep their order; those of two
/// producers keep it only in an inbox that orders them (`OrderedMPSCInbox`),
/// so that with `MPSCInbox` the net effect of a handle is right when one
/// producer changes it. An event that is not self-contained [see
/// `self_contained_v`] is stored as `Rebuilt`, which `L` must then have.
/// The observer runs later than the change, so it has no `prepare()`, no
/// inverse events and no strong guarantee, and an event must carry what
/// the observer reads of the state before it, as every event does (its old
/// values) (since 0.2.0)
template< class L , class Inbox >
class Deferred
{

 using Var = variant_t< L >;  ///< an event

/*--------------------------------------------------------------------------*/
 public:
 /// \f$ e \f$ stored, from any thread; an event that must not throw [see
 /// `must_not_throw`] that cannot be stored (a fault of memory) makes the
 /// next take `Rebuilt` alone
 template< class E >
  requires contains_v< E , L >
 void on( const E & e ) noexcept( must_not_throw< E > ) {
  if constexpr( must_not_throw< E > ) {
   try {
    store( e );
    }
   catch( ... ) {
    f_lost.store( true , std::memory_order_release );
    }
   }
  else
   store( e );
  }

 /// the net effect of the events stored since the last take given to
 /// \f$ f \f$ as one span (no call if none), and the number of the
 /// events taken; only the consumer calls it
 template< class F >
 std::size_t take( F && f ) {
  f_raw.clear();
  const std::size_t n = f_in.consume( [ & ]( auto && x ) {
   f_raw.push_back( Var( std::forward< decltype( x ) >( x ) ) );
   } );
  if( f_lost.exchange( false , std::memory_order_acq_rel ) ) [[unlikely]] {
   if constexpr( contains_v< Rebuilt , L > ) {
    const Var r[ 1 ] = { Var( Rebuilt() ) };
    f( std::span< const Var >( r ) );
    }
   return( n );
   }
  if( f_raw.empty() )
   return( n );
  const std::vector< Var > C =
    coalesce_traits< L >::coalesce( std::span< const Var >( f_raw ) );
  f( std::span< const Var >( C ) );
  return( n );
  }

 /// the inbox
 [[nodiscard]] Inbox & inbox( void ) noexcept { return( f_in ); }

/*--------------------------------------------------------------------------*/
 private:
 /// \f$ e \f$ pushed, `Rebuilt` if it is not self-contained
 template< class E >
 void store( const E & e ) {
  if constexpr( self_contained_v< E > )
   f_in.push( Var( e ) );
  else {
   static_assert( contains_v< Rebuilt , L > ,
		  "ADS: an event that is not self-contained is deferred as "
		  "Rebuilt, which the list must have" );
   f_in.push( Var( Rebuilt() ) );
   }
  }

 Inbox f_in;                           ///< the events stored
 std::vector< Var > f_raw;             ///< the events of a take
 std::atomic< bool > f_lost{ false };  ///< whether an event was lost

 };  // end( class Deferred )

}  // end( namespace mod )

/*--------------------------------------------------------------------------*/
/*------------------------- CLASS DynamicTranslator ------------------------*/
/*--------------------------------------------------------------------------*/

namespace mod
{

/// \cond
namespace detail
{

/// the test of a rule by `dynamic_cast`
struct ByCast
{ };

}  // end( namespace detail )
/// \endcond

/// a rule of `DynamicTranslator`: an object of the dynamic class `D` is
/// translated into the event `f( d )`; whether an object is a `D` is found
/// by `dynamic_cast`, or by the test `is` of the object as its base (e.g., a
/// type id of the client), after which it is reached by `static_cast`
template< class D , class F , class Is = detail::ByCast >
struct Rule
{
 ADS_NO_UNIQUE_ADDRESS Is is;  ///< the test, none for `dynamic_cast`
 F f;                          ///< the translation

 /// the object \f$ m \f$ as a `D`, null if it is not one
 template< class Base >
 [[nodiscard]] const D * match( const Base & m ) const {
  if constexpr( std::is_same_v< Is , detail::ByCast > )
   return( dynamic_cast< const D * >( &m ) );
  else
   return( bool( is( m ) ) ? static_cast< const D * >( &m ) : nullptr );
  }
 };

/// the rule of the class `D`, found by `dynamic_cast`, translated by `f`
template< class D , class F >
[[nodiscard]] constexpr Rule< D , std::decay_t< F > > rule( F && f )
{
 return(
   Rule< D , std::decay_t< F > >{ detail::ByCast() ,
				  std::forward< F >( f ) } );
 }

/// the rule of the class `D`, found by the test `is` of the base,
/// translated by `f`
template< class D , class Is , class F >
[[nodiscard]] constexpr Rule< D , std::decay_t< F > , std::decay_t< Is > >
rule( Is && is , F && f )
{
 return( Rule< D , std::decay_t< F > , std::decay_t< Is > >{
   std::forward< Is >( is ) , std::forward< F >( f ) } );
 }

}  // end( namespace mod )

/// the translator of the objects of a hierarchy of classes with the base
/// `Base` (e.g., the changes of another library, told as objects of a base
/// with virtual members) into the events of the subject `S`, by the rules
/// `R...` [see `mod::rule()`]: the first rule whose class the object has
/// gives the event, of any kind of `S` (an event of an inner block too, with
/// its concern, its role and its effects), and an object that no rule
/// classifies gives `Fallback`, `Rebuilt` by default, after which an
/// observer forgets what it knew; `ADS::batch( t )` opens a batch of `S`,
/// so that the groups of the objects of the client are batches of `S`, and
/// `translate( first , last )` translates a sequence in one batch. When
/// nobody may listen to `S`, no event is built. With `remember()` the rule
/// of each dynamic class is found once and kept (the memoized type switch
/// of Solodkyy, Dos Reis and Stroustrup): an object of a class already seen
/// costs one probe of a table on the address of its `typeid` and one test
/// of its rule, in place of a test of each rule before it; a class is kept
/// only when its rules up to the one it has (all of them, when it has none)
/// test by `dynamic_cast`, since a test of the client may depend on the
/// object, and the index of the rule is kept, not the offset of a cast, so
/// that a class with a virtual base is translated right (since 0.2.0)
template< class Base , class S , class Fallback = mod::Rebuilt , class... R >
class DynamicTranslator
{

 static constexpr std::size_t K = sizeof...( R );  ///< the rules

 /// whether a class whose first rule is that of index \f$ i \f$
 /// (\f$ K \f$ for none) may be kept: every rule up to it tests by a cast
 static constexpr std::array< bool , K + 1 > c_keep = [] {
  constexpr std::array< bool , K + 1 > cast{
   std::is_same_v< decltype( R::is ) , mod::detail::ByCast >... , true
   };
  std::array< bool , K + 1 > a{};
  bool all = true;
  for( std::size_t i = 0 ; i <= K ; ++i ) {
   all = all && cast[ i ];
   a[ i ] = all;
   }
  return( a );
  }();

 static_assert(
   mod::contains_v< Fallback , typename S::modifications > ,
   "ADS: the event of the objects that no rule classifies must be "
   "an event of the subject" );

/*--------------------------------------------------------------------------*/
 public:
 /// the translator into the subject \f$ s \f$, by the rules \f$ r \f$
 explicit DynamicTranslator( S & s , R... r )
     : f_s( &s ) , f_r( std::move( r )... ) { }

 /// tells the event of \f$ m \f$: that of the first rule that classifies
 /// it, `Fallback` if none
 ///
 /// In pseudocode (beyond the book), with \f$ ( D_j , f_j ) \f$ the rules
 /// in their order and \f$ \mathit{s} \f$ the subject:
 /// \f[
 /// \class{pseudocode}{\begin{array}{r@{\quad}l}
 /// 1 & \textbf{procedure}\ \mathrm{translate}( m ) \cr
 /// 2 & \quad \textbf{for}\ j \gets 1\ \textbf{to}\ k\ \textbf{do} \cr
 /// 3 & \qquad \textbf{if}\ m \text{ is a } D_j\ \textbf{then}
 ///     \ s.\mathrm{emit}( f_j( m ) );\ \textbf{return} \cr
 /// 4 & \quad u \gets u + 1;\ s.\mathrm{emit}( \mathrm{Fallback} )
 /// \end{array}}
 /// \f]
 void translate( const Base & m ) {
  if( f_remember ) {
   const auto key = reinterpret_cast< std::uintptr_t >( &typeid( m ) );
   if( const auto it = f_memo.find( key ); it != f_memo.end() ) {
    if( ! ruleAt( it->second , m ) )
     fallback();
    return;
    }
   std::size_t j = 0;
   const bool done = std::apply(
     [ & ]( const auto &... r ) {
      return( ( ( tryRule( r , m ) || ( ++j , false ) ) || ... ) );
      } ,
     f_r );
   if( c_keep[ j ] )
    f_memo.emplace( key , j );
   if( ! done )
    fallback();
   return;
   }
  const bool done = std::apply(
    [ & ]( const auto &... r ) { return( ( tryRule( r , m ) || ... ) ); } ,
    f_r );
  if( ! done )
   fallback();
  }

 /// the rule of each dynamic class found once and kept (\f$ \mathit{on}
 /// \f$), or found at each object, the classes kept forgotten (since
 /// 0.2.0)
 void remember( bool on = true ) {
  f_remember = on;
  if( ! on )
   f_memo.clear();
  }

 /// the dynamic classes whose rule is kept (since 0.2.0)
 [[nodiscard]] std::size_t remembered( void ) const {
  return( f_memo.size() );
  }

 /// the tests of a rule on an object so far, a `dynamic_cast` or a test
 /// of the client each (since 0.2.0)
 [[nodiscard]] std::size_t tests( void ) const { return( f_tests ); }

 /// translates the objects of \f$ [ \mathit{first} , \mathit{last} ) \f$
 /// (or those they point to) in one batch of the subject
 template< std::input_iterator I >
 void translate( I first , I last ) {
  auto b = ADS::batch( *this );
  for( ; first != last ; ++first ) {
   if constexpr( std::is_convertible_v< decltype( *first ) , const Base & > )
    translate( static_cast< const Base & >( *first ) );
   else
    translate( static_cast< const Base & >( **first ) );
   }
  b.close();
  }

 /// the objects that no rule classified so far
 [[nodiscard]] std::size_t unclassified( void ) const {
  return( f_unclassified );
  }

 /// the subject, for `ADS::batch()`
 [[nodiscard]] S & subject( void ) { return( *f_s ); }
 /// the subject
 [[nodiscard]] const S & subject( void ) const { return( *f_s ); }

/*--------------------------------------------------------------------------*/
 private:
 /// tells the event of \f$ m \f$ by the rule \f$ r \f$, if it classifies
 /// it
 template< class Rr >
 bool tryRule( const Rr & r , const Base & m ) {
  ++f_tests;
  if( const auto * d = r.template match< Base >( m ) ) {
   tell( r.f( *d ) );
   return( true );
   }
  return( false );
  }

 /// tells the event of \f$ m \f$ by the rule of index \f$ j \f$ alone,
 /// none if \f$ j = K \f$; whether it classified it
 bool ruleAt( std::size_t j , const Base & m ) {
  return( [ & ]< std::size_t... I >( std::index_sequence< I... > ) {
   return( ( ( ( j == I ) && tryRule( std::get< I >( f_r ) , m ) ) || ... ) );
   }( std::index_sequence_for< R... >() ) );
  }

 /// an object of no rule: `Fallback`
 void fallback( void ) {
  ++f_unclassified;
  tell( Fallback() );
  }

 /// tells \f$ e \f$, if someone may want it
 template< class E >
 void tell( const E & e ) {
  static_assert( mod::contains_v< E , typename S::modifications > ,
		 "ADS: a rule gives an event that the subject does not "
		 "declare" );
  if constexpr( S::template listened< E > )
   f_s->emit( e );
  }

 S * f_s;                         ///< the subject
 std::tuple< R... > f_r;          ///< the rules
 std::size_t f_unclassified = 0;  ///< the objects of no rule
 std::size_t f_tests = 0;         ///< the tests of a rule
 bool f_remember = false;         ///< whether the rules are kept
 /// the rule of each class kept, by the address of its `typeid`
 std::unordered_map< std::uintptr_t , std::size_t > f_memo;

 };  // end( class DynamicTranslator )

/// the translator into the subject \f$ s \f$ of the objects of the base
/// `Base`, by the rules \f$ r \f$, `Rebuilt` for the others
template< class Base , class S , class... R >
[[nodiscard]] DynamicTranslator< Base , S , mod::Rebuilt , R... >
translator( S & s , R... r )
{
 return(
   DynamicTranslator< Base , S , mod::Rebuilt , R... >( s ,
							std::move( r )... ) );
 }

/*--------------------------------------------------------------------------*/

}  // end( namespace ADS )

/// \cond
namespace std
{

// the hash of an arc [see ADS::mod::Arc], that of the pair of its ends, by
// which the coalescing keys the events of an arc
template< class S >
struct hash< ADS::mod::Arc< S > >
{
 std::size_t operator()( const ADS::mod::Arc< S > & a ) const noexcept {
  const std::size_t h = std::hash< S >{}( a.u );
  return( h ^
	   ( std::hash< S >{}( a.v ) + std::size_t( 0x9e3779b97f4a7c15ull ) +
	     ( h << 6 ) + ( h >> 2 ) ) );
  }
 };

}  // end( namespace std )
/// \endcond

/*--------------------------------------------------------------------------*/
/*-------------------------- IMPLEMENTATION --------------------------------*/
/*--------------------------------------------------------------------------*/

#include "ADS/impl/Modification.tpp"

// the hash table of FlatHashTable.h that tells its changes, which needs the
// subjects above, while they need the table with no observers
#include "ADS/dictionary/impl/ObservedFlatHashTable.tpp"

/*--------------------------------------------------------------------------*/

#endif /* Modification.h included */

/*--------------------------------------------------------------------------*/
/*------------------------ End File Modification.h -------------------------*/
/*--------------------------------------------------------------------------*/
