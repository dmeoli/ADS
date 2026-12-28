/*--------------------------------------------------------------------------*/
/*----------------------------- File Mailbox.h -----------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * The mailbox of the long-lived workers of an executor [see `Executor.h`],
 * beyond the book, on any family of channels [see `Channels.h`], with the
 * detection of the termination: a computation of \f$ p \f$ workers that
 * create work for each other by messages (the nodes of a search sent to the
 * worker that owns them, the vertices of a graph to the worker of their
 * part) ends when no worker has work and no message is on its way, a state
 * that no worker sees by itself (see \ref theory_parallel_quiescence). A
 * worker `me` sends by `send( me , to , x )`, which appends \f$ x \f$ to its
 * outbox for `to` and pushes the outbox as a batch when it holds `batch`
 * messages; `flush( me )` pushes all its outboxes; `poll( me , f )` drains
 * its inbox, calling `f( x )` on each message; `quiescent( me )`, called by a
 * worker that has no work left, flushes its outboxes and tells whether the
 * whole computation has ended. `ownerOf( k , p )` is the worker that owns
 * the key \f$ k \f$ when the keys are spread by hashing.
 *
 * No operation waits for another worker. A bounded family (the mesh) may
 * take only part of a batch, or none of it, when the queue of the pair is
 * full: the rest stays in the outbox, `send()` tries it again only when a
 * batch more has come for that destination (so that a full queue costs a
 * push per batch and not per message), and `flush()` tries all the outboxes
 * and returns false while something is left in them; `sent()` counts the
 * messages pushed and `batches()` the pushes that the channels took. A
 * worker whose `quiescent()` returns false must keep polling its inbox,
 * which empties the queues that the others are waiting to push into.
 * `pending( me )` counts the messages in the outboxes of `me`, and
 * `retained( me )` tells whether some outbox holds messages that a channel
 * refused at its last push, so that a worker expands nothing while its
 * receivers do not drain (more workers than cores); `flushAt( me , to , n )`
 * sets the batch of one outbox to \f$ n \f$, e.g., a larger one for a
 * policy that merges.
 *
 * `stop()`, from any thread, ends the computation at once, whatever the
 * messages on their way (a limit on the work, or a bound that closes the
 * search): from then on `quiescent()` and `terminated()` are true for every
 * worker, `poll()` drains nothing, `send()` only appends to the outbox and
 * `flush()` pushes nothing. Once the workers have returned from `run()`,
 * `leftovers( me , f )` hands to \f$ f \f$ the messages left to `me`, those
 * of its outboxes and those of its inbox, and `leftovers( f )` those of
 * all; every message sent is then handed to a function exactly once, by a
 * `poll()` or by `leftovers()`, also when `stop()` races with the sends
 * (see \ref theory_parallel_quiescence), so that the nodes of a search
 * stopped by a limit can go back to its frontier, where they bound the
 * optimum.
 *
 * A mailbox serves a sequence of computations separated by barriers, e.g.,
 * the phases of an episode of an incremental search, or its episodes:
 * `rearm()` makes it ready for the next one once the last has ended (or
 * has been stopped and its messages recovered by `leftovers()`), all the
 * workers active again, or those that `active( me )` tells, so that the
 * channels and the outboxes, \f$ p^2 \f$ queues in the mesh, are made
 * once. The barrier is the caller's: `rearm()` runs in one thread while no
 * worker calls the mailbox, after every worker has returned from its last
 * call and before any makes its first of the next computation (in the
 * completion function of a `std::barrier`, or between two `run()` of the
 * executor), which orders its writes with the calls of all the workers.
 * The counts of `sent()`, `batches()`, `merged()` and `received()` go on
 * across the computations.
 *
 * A mailbox of the policy `CoalesceBy< K , M >` (the third parameter,
 * `NoCoalescing` by default, which adds no member and no code) merges in
 * the outbox the messages that carry the same key: `send( me , to , x ,
 * merge )` looks up the key `K()( x )` in a map `M` of the worker for the
 * destination, from the key to the place in the outbox of its last message
 * sent so, and if there is one calls `merge( pending , x )`, which merges
 * \f$ x \f$ into it (e.g., keeps the least of two distances) and returns
 * true, or returns false and leaves both, \f$ x \f$ then becoming the last
 * of its key; a merge with no result always merges. One probe of the map
 * per send, which is emptied at each push that the channels take some of
 * the outbox from, so that no place in it outlives a shift of the outbox.
 * A merge removes a message before it is counted, so that the detection of
 * the termination, the stop and `leftovers()` stay as they are, with each
 * message sent either handed once or merged into one that is (see \ref
 * theory_parallel_quiescence); `merged()` counts the messages merged. A
 * message sent by `send( me , to , x )` closes the run of its key, as a
 * refused merge does: the map marks the key closed, by the same one probe,
 * so that a later merge appends after it and never moves a message of its
 * key ahead of it (e.g., an invalidation between two relaxations of a
 * state of a search), and the later messages of the key merge into the
 * first of them; with `NoCoalescing` the plain send has no probe and the
 * same instructions as before.
 *
 * At the level of the audits of `Contract.h`, `audit( pred )`, called by
 * one thread where `rearm()` may be called (the computation ended, or
 * stopped and its messages recovered by `leftovers()`, and no worker
 * calling the mailbox), checks the predicate of the consumer on the state
 * that the workers have left, `pred()` once or `pred( me )` for each worker,
 * e.g., the comparison of an incremental state with its recomputation from
 * scratch by `Shadow` of `Modification.h`; a predicate false is a violated
 * audit. The barrier orders every write of the workers before the call,
 * so that the predicate reads the state of all of them exactly; below the
 * level of the audits the call costs nothing.
 *
 * The termination is detected by counting: a counter \f$ C \f$ shared by the
 * workers holds the number of the workers <em>active</em> (all of them at
 * the start) plus the number of the messages pushed and not yet drained. A
 * worker adds a batch of \f$ k \f$ messages to \f$ C \f$ before it pushes
 * it, takes back an activity (adds 1) when it drains messages while passive,
 * before it calls \f$ f \f$ on the first, subtracts the \f$ k \f$ messages it
 * drained once it has called \f$ f \f$ on them, and subtracts its activity
 * when it becomes passive, i.e., when it calls `quiescent()` with all its
 * outboxes pushed. A message is counted from before its push to after its
 * call, and a worker that sends is active, so that \f$ C = 0 \f$ only when
 * no worker is active and no message exists, a state from which nothing
 * leaves \f$ C \f$ at 0: the deficit counting of Dijkstra and Scholten, on a
 * counter in the shared memory instead of the acknowledgments of each
 * message. A batch costs one atomic addition at the sender and one at the
 * receiver, so that the counter, shared by all, is touched once per batch
 * and not per message; `quiescent()` of a passive worker only reads it.
 * This is the default policy of the fourth parameter, `SharedDeficit`;
 * since 0.2.0 the parameter may be `Waves`, the four counters of Mattern
 * on words that only their owners write, with no read-modify-write [see
 * `Termination.h`, with its lemma]. Where the pseudocode below writes
 * \f$ C \f$, the policy is told the change.
 *
 * Since 0.2.0 an outbox is not shifted by a push that leaves part of it: a
 * head passes the messages pushed, and the outbox is emptied when the head
 * reaches its end, or compacted when the head passes its half, so that a
 * channel that takes a few messages at a time costs, over all the pushes,
 * a linear number of moves; `flush( me , to )` pushes one outbox and
 * `sendNow( me , to , x )` appends a message and pushes its outbox at once.
 * The fifth parameter (since 0.2.0) is `Unordered`, the default, or
 * `OrderBy< K , L >`, which sorts the live part of an outbox stably by key
 * before each push, so that each batch reaches its receiver in the order
 * of the keys (the order of one sender to one receiver across batches is
 * still that of the pushes); `route( me , k , x , local )` forwards a
 * message to the owner of its key, or hands it to the worker itself.
 *
 * The contracts [see `Contract.h`]: \f$ p \ge 1 \f$, a batch of at least 1;
 * only the worker `me` calls the operations with `me`; a worker sends only
 * while active, i.e., before its first `quiescent()` or after a `poll()` that
 * found messages, and becomes active only by receiving (its own work comes
 * from the messages, or it was there from the start), or after `stop()`;
 * `leftovers()` is called when no worker calls the mailbox any more; a
 * mailbox serves one computation between two calls of
 * `rearm()`, which needs the last one ended or stopped, the outboxes
 * empty and, after a stop, the inboxes drained by `leftovers()` (an audit,
 * which drains them), and so does `audit()`; a merge does not throw, and
 * changes neither the key of the message pending nor the mailbox.
 *
 * The exception contract (since 0.2.0; see \ref theory_concurrent_exceptions):
 * a call of `f` that throws in `poll()` or `leftovers()` lets the exception
 * through after the message handed to it, and those before it, have been
 * counted as received (the counter of the termination lowered by them), so
 * that `quiescent()` still detects the end, and the messages after it stay
 * for the next call, each handed once; a push that throws in `send()` or
 * `flush()` (the copy of a message, an allocation) pushes nothing and
 * leaves its messages, uncounted, in the outbox.
 *
 * \see E. W. Dijkstra, C. S. Scholten, Termination detection for diffusing
 *      computations, Information Processing Letters 11(1), 1-4, 1980,
 *      doi:10.1016/0020-0190(80)90021-6
 * \see F. Mattern, Algorithms for distributed termination detection,
 *      Distributed Computing 2(3), 161-175, 1987, doi:10.1007/BF01782776
 * \see F. Mattern, Global quiescence detection based on credit
 *      distribution and recovery, Information Processing Letters 30(4),
 *      195-200, 1989, doi:10.1016/0020-0190(89)90212-3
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

#ifndef __ADS_Mailbox
 #define __ADS_Mailbox
/* self-identification: #endif constant */

/*--------------------------------------------------------------------------*/
/*------------------------------ INCLUDES ----------------------------------*/
/*--------------------------------------------------------------------------*/

#include "ADS/Contract.h"
#include "ADS/Portable.h"
#include "ADS/concurrent/impl/Spin.tpp"
#include "ADS/dictionary/FlatHashTable.h"
#include "ADS/parallel/Channels.h"
#include "ADS/parallel/Termination.h"

#include <algorithm>
#include <atomic>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <memory>
#include <span>
#include <type_traits>
#include <utility>
#include <vector>

/*--------------------------------------------------------------------------*/
/*--------------------------- NAMESPACE ------------------------------------*/
/*--------------------------------------------------------------------------*/

namespace ADS
{

/// the owner of the key \f$ k \f$ among \f$ p \f$ workers or processes,
/// \f$ h( k ) \bmod p \f$ for the hash function \f$ h \f$
/// \pre \f$ p \ge 1 \f$
template< class K , class H = std::hash< K > >
ADS_LEVEL_TAG [[nodiscard]] std::size_t ownerOf( const K & k , std::size_t p ,
						 const H & h = H() )
{
 ADS_PRE( p >= 1 );
 return( std::size_t( h( k ) ) % p );
 }

/*--------------------------------------------------------------------------*/
/*--------------------- THE POLICIES OF THE COALESCING ---------------------*/
/*--------------------------------------------------------------------------*/

/// no coalescing of the messages in the outboxes of `Mailbox`: no member
/// and no code, and no `send()` with a merge; the default
struct NoCoalescing
{ };

/// the coalescing of the messages of one key in an outbox of `Mailbox`:
/// `K()( x )` the key of the message \f$ x \f$, and `M` the map from a key
/// to the place of its last message in an outbox (`try_emplace()`,
/// `clear()` and `empty()` as those of `std::unordered_map`, or of
/// `DenseHashMap` and `FlatHashTable`, which allocate no node per key), by
/// default (`void`) a `FlatHashTable` of the keys to `std::size_t`
template< class K , class M = void >
struct CoalesceBy
{
 using KeyOf = K;  ///< the function of the key
 using Map = M;    ///< the map, or void for the default
 };

namespace detail
{

/// the function of the key and the map of the policy C, if it merges
template< class C >
struct CoalescePolicy
{
 static constexpr bool on = false;
 };

/// those of CoalesceBy< K , M >
template< class K , class M >
struct CoalescePolicy< CoalesceBy< K , M > >
{
 static constexpr bool on = true;
 using KeyOf = K;
 };

/// the coalescing of the policy C for the messages Msg: none
template< class C , class Msg >
struct Coalescing
{
 static constexpr bool on = false;
 struct Slots
 { };  ///< no map
 };

/// the coalescing of CoalesceBy< K , M >: the key, the map, a map per
/// outbox
template< class K , class M , class Msg >
struct Coalescing< CoalesceBy< K , M > , Msg >
{
 static constexpr bool on = true;
 using KeyOf = K;
 using Key =
   std::remove_cvref_t< std::invoke_result_t< const K & , const Msg & > >;
 using Map =
   std::conditional_t< std::is_void_v< M > ,
		       ADS::detail::NativeFlatHashTable< Key , std::size_t > ,
		       M >;
 using Slots = std::vector< Map >;
 };

/// the value that `try_emplace()` of a map gives: the second member of
/// the iterator of a map of the standard, or the value a pointer of a flat
/// map of ADS points to [see `DenseHashMap`, `FlatHashTable`]
template< class I >
[[nodiscard]] constexpr auto & mappedOf( const I & it )
{
 if constexpr( std::is_pointer_v< I > )
  return( *it );
 else
  return( it->second );
 }

}  // end( namespace detail )

/// a policy of the coalescing of `Mailbox` for the messages `Msg`:
/// `NoCoalescing`, or `CoalesceBy< K , M >` with `K` a function object made
/// by default that gives the key of a message, and a map from the key to a
/// place of `std::size_t` by `try_emplace()`, `clear()` and `empty()`
template< class C , class Msg >
concept MailboxCoalescing =
  std::same_as< C , NoCoalescing > ||
  ( detail::CoalescePolicy< C >::on &&
    std::default_initializable<
      typename detail::CoalescePolicy< C >::KeyOf > &&
    std::invocable< const typename detail::CoalescePolicy< C >::KeyOf & ,
		    const Msg & > &&
    requires( typename detail::Coalescing< C , Msg >::Map & m ,
	      const typename detail::Coalescing< C , Msg >::Key & k ,
	      std::size_t i )
{
     {
      detail::mappedOf( m.try_emplace( k , i ).first )
      } -> std::same_as< std::size_t & >;
     { m.try_emplace( k , i ).second } -> std::convertible_to< bool >;
     m.clear();
     { m.empty() } -> std::convertible_to< bool >;
     } );

/*--------------------------------------------------------------------------*/
/*---------------------- THE POLICIES OF THE OUTBOXES ----------------------*/
/*--------------------------------------------------------------------------*/

/// the outboxes of `Mailbox` pushed in the order of the sends; the default
struct Unordered
{ };

/// the outboxes of `Mailbox` sorted, before each push, by the key `K()( x )`
/// of their messages under `L`, stably, so that a receiver gets each batch
/// in the order of the keys and the messages of equal keys in the order of
/// their sends (since 0.2.0), e.g., the labels of a best-first search by
/// their bound
template< class K , class L = std::less<> >
struct OrderBy
{
 using KeyOf = K;  ///< the function of the key
 using Less = L;   ///< the order of the keys
 };

/// a policy of the outboxes of `Mailbox` for the messages `Msg`:
/// `Unordered`, or `OrderBy< K , L >` with `K` and `L` function objects
/// made by default, the key of a message and a strict weak order on keys,
/// for messages that move without throwing; the key and the order do not
/// throw, so that the sort before a push leaves every message whole
template< class O , class Msg >
concept MailboxOrder =
  std::same_as< O , Unordered > ||
  requires( const typename O::KeyOf & k , const typename O::Less & l ,
	    const Msg & x )
{
   requires std::is_nothrow_move_constructible_v< Msg > &&
	      std::is_nothrow_move_assignable_v< Msg >;
   requires std::default_initializable< typename O::KeyOf >;
   requires std::default_initializable< typename O::Less >;
   { l( k( x ) , k( x ) ) } -> std::convertible_to< bool >;
   };

/*--------------------------------------------------------------------------*/
/*----------------------------- CLASS Mailbox ------------------------------*/
/*--------------------------------------------------------------------------*/

/// the mailbox of \f$ p \f$ workers on the channels `Ch` (by default the
/// mesh, the family that `DefaultChannels` gives every executor), with
/// outboxes of batches, the detection of the termination, the stop and the
/// recovery of the messages left, and the coalescing of the messages of one
/// key in an outbox by the policy `Co`
template< class Msg , ChannelFamily Ch = MeshChannels< Msg > ,
	  class Co = NoCoalescing , MailboxTermination Te = SharedDeficit ,
	  MailboxOrder< Msg > Or = Unordered >
class Mailbox
{

 static_assert( MailboxCoalescing< Co , Msg > ,
		"the policy of the coalescing is NoCoalescing or a "
		"CoalesceBy with a key and a map" );

 /// the coalescing of the policy
 using Coalesce = detail::Coalescing< Co , Msg >;

 /// whether the policy merges
 static constexpr bool coalescing = Coalesce::on;

 /// whether the outboxes are sorted before a push
 static constexpr bool ordered = ! std::same_as< Or , Unordered >;

 /// whether \f$ f \f$ merges a message into one pending
 template< class F >
 static constexpr bool merges = std::invocable< F & , Msg & , const Msg & >;

/*--------------------------------------------------------------------------*/
 public:
 using Message = Msg;     ///< the type of the messages
 using Channels = Ch;     ///< the family of the channels
 using Coalescing = Co;   ///< the policy of the coalescing
 using Order = Or;        ///< the policy of the order of the outboxes
 using Termination = Te;  ///< the policy of the termination

 /// the mailbox of \f$ p \f$ workers, all active, pushing batches of
 /// `batch` messages, on channels built from \f$ p \f$ and `args`
 /// \pre \f$ p \ge 1 \f$, \f$ \mathit{batch} \ge 1 \f$
 template< class... A >
 ADS_LEVEL_TAG explicit Mailbox( std::size_t p , std::size_t batch = 64 ,
				 A &&... args )
     : f_ch( p , std::forward< A >( args )... ) , f_worker( p ) ,
       f_batch( batch ) , f_term( p ) {
  ADS_PRE( ( p >= 1 ) && ( batch >= 1 ) );
  for( auto & w : f_worker ) {
   w = std::make_unique< Worker >();
   w->out.resize( p );
   w->head.assign( p , 0 );
   w->next.assign( p , batch );
   w->batch.assign( p , batch );
   w->listed.assign( p , 0 );
   w->refused.assign( p , 0 );
   if constexpr( coalescing )
    w->slots.resize( p );
   }
  }

 /// the number \f$ p \f$ of the workers
 [[nodiscard]] std::size_t size( void ) const { return( f_worker.size() ); }

 /// \f$ x \f$ appended to the outbox of `me` for `to`, which is pushed when
 /// it holds a batch more than a push left in it; never waits, and after
 /// `stop()` only appends; with a policy that merges, the run of the key of
 /// \f$ x \f$ closed by one probe of the map, so that no later merge moves
 /// a message of that key ahead of \f$ x \f$
 ///
 /// In pseudocode (beyond the book), \f$ O_{\mathit{to}} \f$ the outbox and
 /// \f$ N_{\mathit{to}} \f$ its threshold, at first \f$ \mathit{batch} \f$:
 /// \f[
 /// \class{pseudocode}{\begin{array}{r@{\quad}l}
 /// 1 & \textbf{procedure}\ \mathrm{send}( \mathit{me} , \mathit{to} , x )
 ///     \cr
 /// 2 & \quad \text{append } x \text{ to } O_{\mathit{to}} \cr
 /// 3 & \quad \textbf{if}\ \text{the policy merges}\ \textbf{then}
 ///     \ S_{\mathit{to}}[ \kappa( x ) ] \gets \bot\quad
 ///     \triangleright\ \text{the run of the key closed} \cr
 /// 4 & \quad \textbf{if}\ |O_{\mathit{to}}| \ge N_{\mathit{to}}
 ///     \ \textbf{and not stopped then}\ \mathrm{push}( \mathit{me} ,
 ///     \mathit{to} )
 /// \end{array}}
 /// \f]
 /// \pre `me` and `to` are workers, `me` is active or the mailbox stopped
 ADS_LEVEL_TAG void send( std::size_t me , std::size_t to , Msg x ) {
  ADS_PRE( ( me < size() ) && ( to < size() ) );
  Worker & w = *f_worker[ me ];
  ADS_PRE( w.active || stopped() );
  auto & o = w.out[ to ];
  if( ! w.listed[ to ] ) {  // listed once in dirty, also after a throw
   w.dirty.push_back( to );
   w.listed[ to ] = 1;
   }
  o.push_back( std::move( x ) );
  if constexpr( coalescing )  // no merge into a place before x
   detail::mappedOf(
     w.slots[ to ]
       .try_emplace( typename Coalesce::KeyOf()( o.back() ) , kClosed )
       .first ) = kClosed;
  if( ( o.size() >= w.next[ to ] ) && ! stopped() )
   push( me , to );
  }

 /// `send( me , to , x )` with the coalescing of the policy: \f$ x \f$
 /// merged into the last message of its key in the outbox sent with a
 /// merge since the last push, if there is one, no message of its key was
 /// sent without a merge after it and `merge( pending , x )` returns true
 /// (or nothing), appended otherwise; one probe of the map of the outbox
 ///
 /// In pseudocode (beyond the book), \f$ S_{\mathit{to}} \f$ the map of the
 /// outbox, from a key to a place in it or to \f$ \bot \f$ for a run
 /// closed by a plain send, and \f$ \kappa \f$ the key:
 /// \f[
 /// \class{pseudocode}{\begin{array}{r@{\quad}l}
 /// 1 & \textbf{procedure}\ \mathrm{send}( \mathit{me} , \mathit{to} , x ,
 ///     \mathit{merge} ) \cr
 /// 2 & \quad \text{append } x \text{ to } O_{\mathit{to}};\ i \gets
 ///     |O_{\mathit{to}}| \cr
 /// 3 & \quad \textbf{if}\ S_{\mathit{to}}[ \kappa( x ) ] = j \ne \bot
 ///     \ \textbf{then} \cr
 /// 4 & \qquad \textbf{if}\ \mathit{merge}( O_{\mathit{to}}[ j ] , x )
 ///     \ \textbf{then}\ \text{remove } x \text{ from } O_{\mathit{to}};
 ///     \ \mathit{merged} \gets \mathit{merged} + 1;\ \textbf{return} \cr
 /// 5 & \quad S_{\mathit{to}}[ \kappa( x ) ] \gets i\quad
 ///     \triangleright\ \text{one probe for lines 3 and 5} \cr
 /// 6 & \quad \textbf{if}\ |O_{\mathit{to}}| \ge N_{\mathit{to}}
 ///     \ \textbf{and not stopped then}\ \mathrm{push}( \mathit{me} ,
 ///     \mathit{to} )
 /// \end{array}}
 /// \f]
 /// and \f$ \mathrm{push} \f$ empties \f$ S_{\mathit{to}} \f$ when the
 /// channel takes a message.
 /// \pre as `send( me , to , x )`; `merge` does not throw and does not
 /// change the key of the message pending
 template< class F >
  requires( coalescing && merges< F > )
 ADS_LEVEL_TAG void send( std::size_t me , std::size_t to , Msg x ,
			  F && merge ) {
  ADS_PRE( ( me < size() ) && ( to < size() ) );
  Worker & w = *f_worker[ me ];
  ADS_PRE( w.active || stopped() );
  auto & o = w.out[ to ];
  if( ! w.listed[ to ] ) {  // listed once in dirty, also after a throw
   w.dirty.push_back( to );
   w.listed[ to ] = 1;
   }
  o.push_back( std::move( x ) );
  const std::size_t i = o.size() - 1;
  auto [ it , fresh ] =
    w.slots[ to ].try_emplace( typename Coalesce::KeyOf()( o.back() ) , i );
  if( ! fresh ) {
   const std::size_t j = detail::mappedOf( it );
   ADS_INVARIANT( ( j < i ) || ( j == kClosed ) );
   if( ( j != kClosed ) && absorb( merge , o[ j ] , o.back() ) ) {
    o.pop_back();  // never counted, never pushed
    ++w.merged;
    return;
    }
   detail::mappedOf( it ) = i;
   }
  if( ( o.size() >= w.next[ to ] ) && ! stopped() )
   push( me , to );
  }

 /// the outbox of `me` for `to` pushed, as by `flush( me )`, true if it is
 /// empty after it (since 0.2.0): the flush of one destination, e.g., of a
 /// message that must not wait for its batch
 /// \pre `me` and `to` are workers
 ADS_LEVEL_TAG bool flush( std::size_t me , std::size_t to ) {
  ADS_PRE( ( me < size() ) && ( to < size() ) );
  Worker & w = *f_worker[ me ];
  if( ! stopped() )
   push( me , to );
  return( live( w , to ) == 0 );
  }

 /// \f$ x \f$ sent from `me` to `to` and its outbox pushed at once, as
 /// `send( me , to , x )` followed by `flush( me , to )` (since 0.2.0);
 /// true if the outbox is empty after it
 /// \pre as `send( me , to , x )`
 bool sendNow( std::size_t me , std::size_t to , Msg x ) {
  send( me , to , std::move( x ) );
  return( flush( me , to ) );
  }

 /// \f$ x \f$ forwarded to the owner of the key \f$ k \f$,
 /// `ownerOf( k , p , h )`: sent to it by `send()` if it is not `me`, and
 /// handed to `local( x )` otherwise; true if sent (since 0.2.0). A worker
 /// that drains a message of a key that it does not own (e.g., after the
 /// owners changed between two phases, or a sender that guessed) routes it
 /// from the handler of `poll()`, where it is active
 ///
 /// In pseudocode (beyond the book):
 /// \f[
 /// \class{pseudocode}{\begin{array}{r@{\quad}l}
 /// 1 & \textbf{function}\ \mathrm{route}( \mathit{me} , k , x ,
 ///     \mathit{local} ) \cr
 /// 2 & \quad o \gets h( k ) \bmod p \cr
 /// 3 & \quad \textbf{if}\ o = \mathit{me}\ \textbf{then}
 ///     \ \mathit{local}( x );\ \textbf{return false} \cr
 /// 4 & \quad \mathrm{send}( \mathit{me} , o , x );\ \textbf{return true}
 /// \end{array}}
 /// \f]
 /// \pre as `send( me , o , x )`
 template< class K , class F , class H = std::hash< K > >
 ADS_LEVEL_TAG bool route( std::size_t me , const K & k , Msg x , F && local ,
			   const H & h = H() ) {
  ADS_PRE( me < size() );
  const std::size_t o = ownerOf( k , size() , h );
  if( o == me ) {
   local( std::move( x ) );
   return( false );
   }
  send( me , o , std::move( x ) );
  return( true );
  }

 /// the outboxes of `me` pushed, true if all of them are empty after it:
 /// a bounded family may refuse some messages, which stay in their outbox
 /// for a later push, and the call never waits; after `stop()` nothing is
 /// pushed
 ///
 /// In pseudocode (beyond the book), \f$ C \f$ the shared counter (of
 /// `SharedDeficit`), \f$ h_{\mathit{to}} \f$ the head of the outbox:
 /// \f[
 /// \class{pseudocode}{\begin{array}{r@{\quad}l}
 /// 1 & \textbf{function}\ \mathrm{flush}( \mathit{me} ) \cr
 /// 2 & \quad \textbf{if}\ \textbf{not}\ \text{stopped}\ \textbf{then}
 ///     \ \textbf{foreach}\ \mathit{to} \text{ with } O_{\mathit{to}}
 ///     \ne \emptyset\ \textbf{do}\ \mathrm{push}( \mathit{me} ,
 ///     \mathit{to} ) \cr
 /// 3 & \quad \textbf{return}\ \text{all the outboxes are empty} \cr
 /// 4 & \textbf{procedure}\ \mathrm{push}( \mathit{me} , \mathit{to} ) \cr
 /// 5 & \quad k \gets |O_{\mathit{to}}| - h_{\mathit{to}};\ C \gets C + k\quad
 ///     \triangleright\ \text{before the messages can be drained} \cr
 /// 6 & \quad j \gets \mathrm{tryPush}( \mathit{me} , \mathit{to} ,
 ///     O_{\mathit{to}} );\ C \gets C - ( k - j ) \cr
 /// 7 & \quad h_{\mathit{to}} \gets h_{\mathit{to}} + j;\ \text{empty or
 ///     compact } O_{\mathit{to}} \text{ if } h_{\mathit{to}} \text{ is at
 ///     its end or past its half} \cr
 /// 8 & \quad N_{\mathit{to}} \gets |O_{\mathit{to}}| + \mathit{batch}
 /// \end{array}}
 /// \f]
 /// \pre `me` is a worker
 ADS_LEVEL_TAG bool flush( std::size_t me ) {
  ADS_PRE( me < size() );
  Worker & w = *f_worker[ me ];
  const bool go = ! stopped();
  std::size_t keep = 0;
  for( std::size_t i = 0 ; i < w.dirty.size() ; ++i ) {
   const std::size_t to = w.dirty[ i ];
   if( go )
    push( me , to );
   if( live( w , to ) == 0 )
    w.listed[ to ] = 0;
   else
    w.dirty[ keep++ ] = to;
   }
  w.dirty.resize( keep );
  return( keep == 0 );
  }

 /// the calls `f( x )` on the messages of the inbox of `me`, and their
 /// number; a passive worker that finds messages becomes active; after
 /// `stop()` nothing is drained, and the messages stay for `leftovers()`
 ///
 /// In pseudocode (beyond the book):
 /// \f[
 /// \class{pseudocode}{\begin{array}{r@{\quad}l}
 /// 1 & \textbf{function}\ \mathrm{poll}( \mathit{me} , f ) \cr
 /// 2 & \quad \textbf{if}\ \text{stopped}\ \textbf{then return}\ 0 \cr
 /// 3 & \quad k \gets \mathrm{drain}( \mathit{me} , x \mapsto \textbf{if}
 ///     \ \textbf{not}\ \mathit{active}\ \textbf{then}\ C \gets C + 1;
 ///     \ \mathit{active} \gets \textbf{true}; \cr
 /// & \qquad f( x ) ) \cr
 /// 4 & \quad \textbf{if}\ k > 0\ \textbf{then}\ C \gets C - k \cr
 /// 5 & \quad \textbf{return}\ k
 /// \end{array}}
 /// \f]
 /// \pre `me` is a worker
 template< class F >
 ADS_LEVEL_TAG std::size_t poll( std::size_t me , F && f ) {
  ADS_PRE( me < size() );
  if( stopped() )
   return( 0 );
  Worker & w = *f_worker[ me ];
  // the messages handed to f uncounted also when a call of f throws, so
  // that the counter cannot stay above 0 for messages no longer anywhere
  std::size_t k = 0;
  detail::CommitGuard uncount( [ & ] {
   if( k > 0 ) {
    w.received += k;
    f_term.received( me , k );
    }
   } );
  f_ch.drain( me , [ & ]( Msg && x ) {
   if( ! w.active ) {  // back to work, counted
    f_term.woken( me );
    w.active = true;
    }
   ++k;
   f( std::move( x ) );
   } );
  return( k );
  }

 /// true if the computation has ended or the mailbox has stopped; called
 /// by `me` with no work left, it first pushes its outboxes and, if they
 /// are all empty, becomes passive; while it returns false, `me` must keep
 /// polling its inbox, which lets the others push what they retain
 ///
 /// In pseudocode (the deficit counting of Dijkstra and Scholten on a
 /// shared counter, beyond the book):
 /// \f[
 /// \class{pseudocode}{\begin{array}{r@{\quad}l}
 /// 1 & \textbf{function}\ \mathrm{quiescent}( \mathit{me} ) \cr
 /// 2 & \quad \textbf{if}\ \text{stopped}\ \textbf{then return true} \cr
 /// 3 & \quad \textbf{if}\ \mathit{active}\ \textbf{then} \cr
 /// 4 & \qquad \textbf{if}\ \textbf{not}\ \mathrm{flush}( \mathit{me} )
 ///     \ \textbf{then}\ \textbf{return false} \cr
 /// 5 & \qquad \mathit{active} \gets \textbf{false};\ C \gets C - 1 \cr
 /// 6 & \quad \textbf{return}\ C = 0
 /// \end{array}}
 /// \f]
 /// \pre `me` is a worker
 ADS_LEVEL_TAG bool quiescent( std::size_t me ) {
  ADS_PRE( me < size() );
  if( stopped() )
   return( true );
  Worker & w = *f_worker[ me ];
  if( w.active ) {
   if( ! flush( me ) )
    return( false );
   w.active = false;
   return( f_term.passive( me ) );
   }
  return( f_term.ended() );
  }

 /// true once the computation has ended or the mailbox has stopped (any
 /// thread may ask)
 [[nodiscard]] bool terminated( void ) const {
  return( stopped() || f_term.ended() );
  }

 /// ends the computation at once, whatever the messages on their way: from
 /// then on `quiescent()` and `terminated()` are true for every worker,
 /// `poll()` drains nothing and `send()` and `flush()` push nothing, so
 /// that each message sent is either handed to \f$ f \f$ by a `poll()` or
 /// left for `leftovers()`, once; any thread may call it, any number of
 /// times (see \ref theory_parallel_quiescence)
 void stop( void ) { f_stop.value.store( true , std::memory_order_release ); }

 /// true once `stop()` has been called
 [[nodiscard]] bool stopped( void ) const {
  return( f_stop.value.load( std::memory_order_acquire ) );
  }

 /// the mailbox ready for the next computation, with the workers for
 /// which `active( me )` is true active and the others passive: the counter
 /// set to the number of the active ones, the stop withdrawn, the channels
 /// and the outboxes kept; called by one thread at a barrier, while no
 /// worker calls the mailbox
 ///
 /// In pseudocode (beyond the book):
 /// \f[
 /// \class{pseudocode}{\begin{array}{r@{\quad}l}
 /// 1 & \textbf{procedure}\ \mathrm{rearm}( \mathit{active} ) \cr
 /// 2 & \quad \textbf{foreach}\ \text{worker}\ \mathit{me}\ \textbf{do}
 ///     \ \mathit{active}_{\mathit{me}} \gets \mathit{active}(
 ///     \mathit{me} ) \cr
 /// 3 & \quad C \gets |\{ \mathit{me} : \mathit{active}_{\mathit{me}}
 ///     \}|;\ \text{stopped} \gets \textbf{false}
 /// \end{array}}
 /// \f]
 /// \pre the outboxes are empty, and the computation has ended (\f$ C = 0
 /// \f$) or the mailbox has stopped and `leftovers()` has emptied it
 /// (audit); no worker calls the mailbox meanwhile
 template< class F >
  requires std::predicate< F & , std::size_t >
 ADS_LEVEL_TAG void rearm( F && active ) {
  ADS_PRE( rearmable() );
  ADS_AUDIT( drained() );
  std::int64_t n = 0;
  for( std::size_t me = 0 ; me < size() ; ++me ) {
   Worker & w = *f_worker[ me ];
   w.active = bool( active( me ) );
   n += w.active;
   f_term.rearm( me , w.active );
   }
  f_term.rearmed( std::size_t( n ) );
  f_stop.value.store( false , std::memory_order_release );
  }

 /// `rearm()` above with all the workers active, as at the construction
 /// \pre as `rearm( active )`
 void rearm( void ) {
  rearm( []( std::size_t ) { return( true ); } );
  }

 /// at the level of the audits, the predicate of the consumer checked at a
 /// quiescent point: `pred( me )` for each worker, if it takes one, or
 /// `pred()`, a violated audit if it is false; called by one thread at a
 /// barrier, while no worker calls the mailbox, under the precondition of
 /// `rearm()`, so that the predicate reads the state that the workers left
 /// with no message on its way; nothing below the level of the audits
 ///
 /// In pseudocode (beyond the book):
 /// \f[
 /// \class{pseudocode}{\begin{array}{r@{\quad}l}
 /// 1 & \textbf{procedure}\ \mathrm{audit}( \mathit{pred} ) \cr
 /// 2 & \quad \textbf{assert}\ \text{the outboxes and the inboxes are}
 ///     \text{ empty, and } C = 0 \text{ or stopped} \cr
 /// 3 & \quad \textbf{foreach}\ \text{worker}\ \mathit{me}
 ///     \ \textbf{do}\ \textbf{assert}\ \mathit{pred}( \mathit{me} )
 /// \end{array}}
 /// \f]
 /// \pre as `rearm()`, checked at the level of the audits
 template< class P >
  requires( std::predicate< P & , std::size_t > || std::predicate< P & > )
 ADS_LEVEL_TAG void audit( [[maybe_unused]] P && pred ) {
  if constexpr( ADS_CONTRACTS >= 3 ) {
   ADS_AUDIT( rearmable() );
   ADS_AUDIT( drained() );
   if constexpr( std::predicate< P & , std::size_t > ) {
    for( std::size_t me = 0 ; me < size() ; ++me )
     ADS_AUDIT( pred( me ) );
    }
   else
    ADS_AUDIT( pred() );
   }
  }

 /// the calls `f( x )` on the messages left to `me`: those of its outboxes,
 /// for each destination in the order of their sends, then those of its
 /// inbox; their number. Called after the workers have returned from
 /// `run()` (or have all stopped calling the mailbox), by any thread, it
 /// empties both, so that with `stop()` every message sent has been handed
 /// to \f$ f \f$ exactly once, by a `poll()` or here; after a termination
 /// detected by `quiescent()` there is none
 ///
 /// In pseudocode (beyond the book):
 /// \f[
 /// \class{pseudocode}{\begin{array}{r@{\quad}l}
 /// 1 & \textbf{function}\ \mathrm{leftovers}( \mathit{me} , f ) \cr
 /// 2 & \quad \textbf{foreach}\ \mathit{to} \text{ with } O_{\mathit{to}}
 ///     \ne \emptyset\ \textbf{do}\ \textbf{foreach}\ x \in O_{\mathit{to}}
 ///     \ \textbf{do}\ f( x );\ O_{\mathit{to}} \gets \emptyset \cr
 /// 3 & \quad \textbf{return}\ \text{those and}\ \mathrm{drain}(
 ///     \mathit{me} , f )
 /// \end{array}}
 /// \f]
 /// \pre `me` is a worker; no worker calls the mailbox meanwhile
 template< class F >
 ADS_LEVEL_TAG std::size_t leftovers( std::size_t me , F && f ) {
  ADS_PRE( me < size() );
  Worker & w = *f_worker[ me ];
  std::size_t n = 0 , d = 0;
  // the messages handed to f out of their outboxes, and the outboxes
  // emptied out of dirty, also when a call of f throws, so that no
  // message is handed twice
  detail::CommitGuard emptied( [ & ] {
   w.dirty.erase( w.dirty.begin() , w.dirty.begin() + std::ptrdiff_t( d ) );
   } );
  for( ; d < w.dirty.size() ; ++d ) {
   const std::size_t to = w.dirty[ d ];
   auto & o = w.out[ to ];
   std::size_t i = w.head[ to ];
   detail::CommitGuard handed( [ & ] {
    o.erase( o.begin() , o.begin() + std::ptrdiff_t( i ) );
    w.head[ to ] = 0;
    if constexpr( coalescing )  // the places have shifted
     w.slots[ to ].clear();
    } );
   while( i < o.size() ) {
    ++i;
    ++n;
    f( std::move( o[ i - 1 ] ) );
    }
   w.listed[ to ] = 0;
   if( w.refused[ to ] ) {
    w.refused[ to ] = 0;
    --w.held;
    }
   w.next[ to ] = w.batch[ to ];
   }
  return( n + f_ch.drain( me , [ & ]( Msg && x ) { f( std::move( x ) ); } ) );
  }

 /// `leftovers( me , f )` of every worker, in the order of the workers,
 /// and the number of all the messages
 /// \pre no worker calls the mailbox meanwhile
 template< class F >
 std::size_t leftovers( F && f ) {
  std::size_t n = 0;
  for( std::size_t me = 0 ; me < size() ; ++me )
   n += leftovers( me , f );
  return( n );
  }

 /// the messages that `me` has pushed so far
 ADS_LEVEL_TAG [[nodiscard]] std::uint64_t sent( std::size_t me ) const {
  ADS_PRE( me < size() );
  return( f_worker[ me ]->sent );
  }

 /// the batches that `me` has pushed so far, i.e., the pushes that the
 /// channels took at least one message of
 ADS_LEVEL_TAG [[nodiscard]] std::uint64_t batches( std::size_t me ) const {
  ADS_PRE( me < size() );
  return( f_worker[ me ]->batches );
  }

 /// the messages that `me` has merged so far into one pending, by
 /// `send()` with a merge; 0 with `NoCoalescing`
 ADS_LEVEL_TAG [[nodiscard]] std::uint64_t merged( std::size_t me ) const {
  ADS_PRE( me < size() );
  return( f_worker[ me ]->merged );
  }

 /// the messages that `me` has drained so far by `poll()`
 ADS_LEVEL_TAG [[nodiscard]] std::uint64_t received( std::size_t me ) const {
  ADS_PRE( me < size() );
  return( f_worker[ me ]->received );
  }

 /// the messages in the outboxes of `me`, sent and not yet pushed, in
 /// \f$ O( d ) \f$ time for the \f$ d \f$ outboxes that `me` has written
 /// since they were last empty
 /// \pre `me` is a worker; only `me` calls it, or no worker calls the
 ///      mailbox
 ADS_LEVEL_TAG [[nodiscard]] std::size_t pending( std::size_t me ) const {
  ADS_PRE( me < size() );
  const Worker & w = *f_worker[ me ];
  std::size_t n = 0;
  for( const std::size_t to : w.dirty )
   n += live( w , to );
  return( n );
  }

 /// whether some outbox of `me` holds messages that its last push left
 /// there, a channel having refused them; \f$ O( 1 ) \f$, a count that
 /// only the pushes change, so that a worker asks it at each turn of its
 /// loop and expands nothing while it holds (e.g., while its receivers do
 /// not run, more workers than cores), polling and flushing instead
 /// \pre `me` is a worker; only `me` calls it, or no worker calls the
 ///      mailbox
 ADS_LEVEL_TAG [[nodiscard]] bool retained( std::size_t me ) const {
  ADS_PRE( me < size() );
  return( f_worker[ me ]->held > 0 );
  }

 /// the batch of the outbox of `me` for `to` set to \f$ n \f$: from now on
 /// it is pushed when it holds \f$ n \f$ messages more than a push left in
 /// it, and at once if it holds as many already, so that a policy that
 /// merges keeps a message open to the merges for longer (or shorter)
 /// than `batch`; the batch stays across `rearm()` and `leftovers()`; the
 /// messages that an outbox holds below its batch count in `pending()`,
 /// and `flush()` and `quiescent()` push them, so that no worker becomes
 /// passive while it holds one
 ///
 /// In pseudocode (beyond the book), \f$ b_{\mathit{to}} \f$ the batch
 /// of the outbox, at first \f$ \mathit{batch} \f$:
 /// \f[
 /// \class{pseudocode}{\begin{array}{r@{\quad}l}
 /// 1 & \textbf{procedure}\ \mathrm{flushAt}( \mathit{me} , \mathit{to} ,
 ///     n ) \cr
 /// 2 & \quad N_{\mathit{to}} \gets N_{\mathit{to}} - b_{\mathit{to}} + n;
 ///     \ b_{\mathit{to}} \gets n \cr
 /// 3 & \quad \textbf{if}\ |O_{\mathit{to}}| \ge N_{\mathit{to}}
 ///     \ \textbf{and not stopped then}\ \mathrm{push}( \mathit{me} ,
 ///     \mathit{to} )
 /// \end{array}}
 /// \f]
 /// and line 7 of \f$ \mathrm{push} \f$ sets \f$ N_{\mathit{to}} \gets
 /// |O_{\mathit{to}}| + b_{\mathit{to}} \f$.
 /// \pre `me` and `to` are workers, \f$ n \ge 1 \f$; only `me` calls it
 ADS_LEVEL_TAG void flushAt( std::size_t me , std::size_t to ,
			     std::size_t n ) {
  ADS_PRE( ( me < size() ) && ( to < size() ) && ( n >= 1 ) );
  Worker & w = *f_worker[ me ];
  w.next[ to ] = w.next[ to ] - w.batch[ to ] + n;
  w.batch[ to ] = n;
  if( ( w.out[ to ].size() >= w.next[ to ] ) && ! stopped() )
   push( me , to );
  }

 /// the channels underneath
 [[nodiscard]] Ch & channels( void ) { return( f_ch ); }

/*--------------------------------------------------------------------------*/
 private:
 /// the place of a key whose run a plain send closed, past every place
 static constexpr std::size_t kClosed = std::size_t( -1 );

 /// the state of a worker, which only the worker touches
 struct alignas( 128 ) Worker
 {
  std::vector< std::vector< Msg > > out;  ///< the outboxes
  std::vector< std::size_t > head;        ///< the first message of each
					  ///< not yet pushed
  std::vector< std::size_t > next;        ///< the size, head included, of
					  ///< the next push
  std::vector< std::size_t > batch;       ///< the batch of each outbox
  std::vector< char > listed;             ///< whether in dirty
  std::vector< char > refused;            ///< whether its last push left
					  ///< messages in it
  std::size_t held = 0;                   ///< the outboxes refused
  std::vector< std::size_t > dirty;       ///< those that may not be empty
  bool active = true;                     ///< holds an activity of C
  std::uint64_t sent = 0;                 ///< the messages pushed
  std::uint64_t batches = 0;              ///< the pushes taken
  std::uint64_t received = 0;             ///< the messages drained
  std::uint64_t merged = 0;               ///< the messages merged
  /// the maps of the outboxes, from a key to its place; nothing with
  /// NoCoalescing
  ADS_NO_UNIQUE_ADDRESS typename Coalesce::Slots slots{};
  };

 /// the flag of the stop, on lines of its own, read at each send
 struct alignas( 128 ) Flag
 {
  std::atomic< bool > value{ false };  ///< set by stop()
  };

 /// whether the computation has ended or stopped and no outbox holds a
 /// message, \f$ O( p ) \f$
 [[nodiscard]] bool rearmable( void ) const {
  for( const auto & w : f_worker )
   for( const std::size_t to : w->dirty )
    if( live( *w , to ) > 0 )
     return( false );
  return( stopped() || f_term.ended() );
  }

 /// whether no inbox holds a message; drains them, so that it is only
 /// asked where they must be empty
 [[nodiscard]] bool drained( void ) {
  std::size_t n = 0;
  for( std::size_t me = 0 ; me < size() ; ++me )
   n += f_ch.drain( me , []( Msg && ) { } );
  return( n == 0 );
  }

 /// `merge( p , x )`, true if it merged \f$ x \f$ into \f$ p \f$: its
 /// result, or true if it has none
 template< class F >
 static bool absorb( F & merge , Msg & p , const Msg & x ) {
  if constexpr( std::is_void_v<
		  std::invoke_result_t< F & , Msg & , const Msg & > > ) {
   merge( p , x );
   return( true );
   }
  else
   return( bool( merge( p , x ) ) );
  }

 /// the outbox of `me` for `to` pushed, as many messages as the channel
 /// takes; the next push when a batch more has come
 void push( std::size_t me , std::size_t to ) {
  Worker & w = *f_worker[ me ];
  auto & o = w.out[ to ];
  std::size_t & h = w.head[ to ];
  const std::size_t k = o.size() - h;
  if( k == 0 )
   return;
  if constexpr( ordered )
   if( k > 1 ) {
    // the live part sorted stably by key; the places of the coalescing
    // change with it, and the merges start again from this push
    std::stable_sort( o.begin() + std::ptrdiff_t( h ) , o.end() ,
		      []( const Msg & a , const Msg & b ) {
		       const typename Or::KeyOf key;
		       return( typename Or::Less()( key( a ) , key( b ) ) );
		       } );
    if constexpr( coalescing )
     w.slots[ to ].clear();
    }
  f_term.pushing( me , k );
  // a push that throws pushes nothing (the exception contract of the
  // channels), and its messages, uncounted, stay in the outbox
  detail::CommitGuard undo( [ & ] { f_term.refused( me , k ); } );
  const std::size_t j =
    f_ch.tryPush( me , to , std::span< const Msg >( o.data() + h , k ) );
  undo.dismiss();
  if( j < k )
   f_term.refused( me , k - j );
  if( j > 0 ) {
   w.sent += j;
   ++w.batches;
   // the messages pushed passed by the head, and the outbox emptied or
   // compacted only when it is empty or the head is past its half, so
   // that a push that leaves a few messages moves none of them
   h += j;
   if( h == o.size() ) {
    o.clear();
    h = 0;
    }
   else if( 2 * h > o.size() ) {
    o.erase( o.begin() , o.begin() + std::ptrdiff_t( h ) );
    h = 0;
    }
   if constexpr( coalescing )  // the places may have shifted
    if( ! w.slots[ to ].empty() )
     w.slots[ to ].clear();
   }
  const char r = j < k ? 1 : 0;  // a part refused, left in the outbox
  if( r != w.refused[ to ] ) {
   w.refused[ to ] = r;
   if( r )
    ++w.held;
   else
    --w.held;
   }
  // the threshold on the size of the outbox, its head included, which stays
  // until the next push or compaction
  w.next[ to ] = o.size() + w.batch[ to ];
  }

 /// the messages in the outbox of the worker w for to, past its head
 [[nodiscard]] static std::size_t live( const Worker & w , std::size_t to ) {
  return( w.out[ to ].size() - w.head[ to ] );
  }

 Ch f_ch;                                            ///< the channels
 std::vector< std::unique_ptr< Worker > > f_worker;  ///< one per worker
 std::size_t f_batch;  ///< the messages of a batch
 Te f_term;            ///< the detection of the termination
 Flag f_stop;          ///< the stop
 };  // end( class Mailbox )

/*--------------------------------------------------------------------------*/

}  // end( namespace ADS )

/*--------------------------------------------------------------------------*/

#endif /* Mailbox.h included */

/*--------------------------------------------------------------------------*/
/*-------------------------- End File Mailbox.h ----------------------------*/
/*--------------------------------------------------------------------------*/
