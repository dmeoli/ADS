/*--------------------------------------------------------------------------*/
/*--------------------------- File Termination.h ---------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * The detection of the termination of the computations of `Mailbox` [see
 * `Mailbox.h`], beyond the book, since 0.2.0: the policies of its fourth
 * parameter. A computation of \f$ p \f$ workers that send each other
 * messages has ended when no worker is active and no message is on its way
 * (see \ref theory_parallel_quiescence). The mailbox tells the policy what
 * the workers do: `pushing( me , k )` before a push of \f$ k \f$ messages,
 * `refused( me , j )` for the \f$ j \f$ of them that the channel did not
 * take (or all of them, if the push threw), `woken( me )` when a passive
 * worker drains messages, `received( me , k )` after the handlers of
 * \f$ k \f$ messages, `passive( me )` when a worker with all its outboxes
 * pushed has no work left, which returns true if the computation has then
 * ended, and asks `ended()`; `rearm( me , a )` for each worker and then
 * `rearmed()` make it ready for the next computation, at a barrier.
 *
 * - `SharedDeficit`, the default: the deficit counting of Dijkstra and
 *   Scholten on one `PendingCounter` [see `PendingCounter.h`], the active
 *   workers plus the messages pushed and not yet handled; a batch costs one
 *   read-modify-write on that shared line at the sender and one at the
 *   receiver, and the end is a read of the counter.
 * - `Waves`: the four counters of Mattern in the shared memory, with no
 *   read-modify-write on any path. Each worker keeps, on lines of its own
 *   that only it writes, the messages it has pushed, \f$ s_w \f$, raised
 *   before each push (and lowered after it by the part refused), and the
 *   messages it had handled when it last became passive, \f$ d_w \f$,
 *   published with release at that moment, plus 1 if the worker was
 *   active at the start (a <em>virtual</em> message, which counts its first
 *   activity); the messages handled since are counted in a word of its own.
 *   A worker that becomes passive reads first all the \f$ d_w \f$ (with
 *   acquire), then all the \f$ s_w \f$, and the computation has ended if
 *   \f$ \sum_w d_w = \sum_w s_w + V \f$, \f$ V \f$ the workers active at the
 *   start; it then sets a flag that every later question reads first.
 *   A batch costs two stores to a line of the sender (one if the channel
 *   takes it all) and nothing at the receiver, and a worker that becomes
 *   passive \f$ 2 p \f$ reads of lines that their owners write only at their
 *   pushes and at their own passive edges.
 *
 * Lemma (the passes of `Waves`). If the first pass reads the sums
 * \f$ D = \sum_w d_w \f$ and the second \f$ S = \sum_w s_w \f$, every
 * message counted in \f$ D \f$ is counted in \f$ S \f$, i.e.,
 * \f$ D \le S + V \f$, and if \f$ D = S + V \f$ no message is on its way,
 * no worker is active and none will be. Proof: a message \f$ x \f$ from
 * \f$ a \f$ to \f$ b \f$ counted in the \f$ d_b \f$ read is handled before
 * the release that published it, which the read acquires; the store of
 * \f$ s_a \f$ that counts \f$ x \f$ is sequenced before its push, which the
 * drain of \f$ b \f$ acquires, so that it happens before the read of
 * \f$ s_a \f$ in the second pass, which therefore reads it or a later
 * value (the lowerings after a refusal only take away what was not
 * pushed). With \f$ D = S + V \f$ the messages counted in \f$ S \f$ and the
 * virtual ones are exactly those counted in \f$ D \f$. Suppose a message
 * \f$ x \f$ whose push the second pass does not see, the first such in
 * happens-before: its sender \f$ u \f$ was active, by a last message
 * \f$ y \f$ received before \f$ x \f$ (or its virtual one), whose push
 * the second pass sees, since it happens before that of \f$ x \f$; then
 * \f$ y \f$ is counted in the \f$ d_u \f$ read, published when \f$ u \f$
 * became passive after \f$ y \f$, hence after it sent \f$ x \f$ (a worker
 * sends only while active, and becomes active only by receiving), and
 * the read of \f$ s_u \f$ in the second pass, after that acquire, sees
 * \f$ x \f$: a contradiction. Hence every message ever sent is seen by the
 * second pass and handled in the first, and no worker is active or will
 * be. \f$ \square \f$
 *
 * This is the method of the four counters of Mattern, with the waves
 * replaced by two passes over words in the shared memory, and the
 * passivity of a worker carried by its \f$ d_w \f$ instead of a flag: an
 * active worker has received a message, or holds its virtual one, that its
 * \f$ d_w \f$ does not count yet. It needs no order stronger than release
 * and acquire, since the inclusion above rests on happens-before only.
 *
 * The contracts [see `Contract.h`]: those of `Mailbox`; `pushing()`,
 * `refused()`, `woken()`, `received()` and `passive()` with `me` are
 * called by the worker `me`; `rearm()` and `rearmed()` at a barrier.
 *
 * \see E. W. Dijkstra, C. S. Scholten, Termination detection for diffusing
 *      computations, Information Processing Letters 11(1), 1-4, 1980,
 *      doi:10.1016/0020-0190(80)90021-6
 * \see F. Mattern, Algorithms for distributed termination detection,
 *      Distributed Computing 2(3), 161-175, 1987, doi:10.1007/BF01782776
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

#ifndef __ADS_Termination
 #define __ADS_Termination
/* self-identification: #endif constant */

/*--------------------------------------------------------------------------*/
/*------------------------------ INCLUDES ----------------------------------*/
/*--------------------------------------------------------------------------*/

#include "ADS/Contract.h"
#include "ADS/concurrent/PendingCounter.h"

#include <atomic>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <vector>

/*--------------------------------------------------------------------------*/
/*--------------------------- NAMESPACE ------------------------------------*/
/*--------------------------------------------------------------------------*/

namespace ADS
{

/// a policy of the termination of `Mailbox` for \f$ p \f$ workers
template< class T >
concept MailboxTermination =
  std::constructible_from< T , std::size_t > &&
  requires( T & t , const T & c , std::size_t i , bool a )
{
   t.pushing( i , i );
   t.refused( i , i );
   t.woken( i );
   t.received( i , i );
   { t.passive( i ) } -> std::convertible_to< bool >;
   { c.ended() } -> std::convertible_to< bool >;
   t.rearm( i , a );
   t.rearmed( i );
   };

/*--------------------------------------------------------------------------*/
/*------------------------- CLASS SharedDeficit ----------------------------*/
/*--------------------------------------------------------------------------*/

/// the termination by a deficit counter shared by the workers, the active
/// ones plus the messages on their way: the default of `Mailbox`
class SharedDeficit
{
 public:
 /// the counter of \f$ p \f$ workers, all active
 explicit SharedDeficit( std::size_t p ) : f_c( p ) { }

 /// \f$ k \f$ messages counted before their push
 void pushing( std::size_t , std::size_t k ) { f_c.add( k ); }
 /// \f$ j \f$ messages not pushed uncounted
 void refused( std::size_t , std::size_t j ) { ( void )f_c.remove( j ); }
 /// a passive worker back to work, counted
 void woken( std::size_t ) { f_c.add( 1 ); }
 /// \f$ k \f$ messages handled uncounted
 void received( std::size_t , std::size_t k ) { ( void )f_c.remove( k ); }
 /// the activity of a worker uncounted; true if the counter reached 0
 bool passive( std::size_t ) { return( f_c.remove( 1 ) == 0 ); }
 /// true if the counter is 0
 [[nodiscard]] bool ended( void ) const { return( f_c.none() ); }
 /// nothing per worker
 void rearm( std::size_t , bool ) { }
 /// the counter set to the \f$ n \f$ workers active
 void rearmed( std::size_t n ) { f_c.set( n ); }

 private:
 PendingCounter f_c;  ///< the activities and the messages on their way
 };  // end( class SharedDeficit )

/*--------------------------------------------------------------------------*/
/*------------------------------- CLASS Waves ------------------------------*/
/*--------------------------------------------------------------------------*/

/// the termination by the four counters of Mattern in the shared memory:
/// per worker the messages pushed and those handled at its last passive
/// edge, read in two passes by a worker that becomes passive; no
/// read-modify-write
class Waves
{
 public:
 /// the counters of \f$ p \f$ workers, all active
 explicit Waves( std::size_t p ) : f_w( p ) , f_virtual( p ) {
  for( auto & w : f_w )
   w.start = 1;
  }

 /// \f$ k \f$ messages counted before their push, by a store of the owner
 void pushing( std::size_t me , std::size_t k ) {
  Worker & w = f_w[ me ];
  w.pushed += k;
  w.sent.store( w.pushed , std::memory_order_relaxed );
  }

 /// \f$ j \f$ messages not pushed uncounted
 void refused( std::size_t me , std::size_t j ) {
  Worker & w = f_w[ me ];
  w.pushed -= j;
  w.sent.store( w.pushed , std::memory_order_relaxed );
  }

 /// nothing: the activity is carried by the messages not yet published
 void woken( std::size_t ) { }

 /// \f$ k \f$ messages handled, counted by the worker alone
 void received( std::size_t me , std::size_t k ) { f_w[ me ].handled += k; }

 /// the messages handled published, then the two passes; true if the
 /// computation has ended
 ///
 /// In pseudocode (Mattern, beyond the book):
 /// \f[
 /// \class{pseudocode}{\begin{array}{r@{\quad}l}
 /// 1 & \textbf{function}\ \mathrm{passive}( \mathit{me} ) \cr
 /// 2 & \quad d_{\mathit{me}} \gets h_{\mathit{me}} + v_{\mathit{me}}\quad
 ///     \triangleright\ \text{release} \cr
 /// 3 & \quad \textbf{return}\ \mathrm{ended}() \cr
 /// 4 & \textbf{function}\ \mathrm{ended}() \cr
 /// 5 & \quad \textbf{if}\ \mathit{flag}\ \textbf{then return true} \cr
 /// 6 & \quad D \gets \sum_w d_w\quad \triangleright\ \text{acquire};
 ///     \ S \gets \sum_w s_w\quad \triangleright\ \text{after all of}
 ///     \ D \cr
 /// 7 & \quad \textbf{if}\ D = S + V\ \textbf{then}\ \mathit{flag} \gets
 ///     \textbf{true};\ \textbf{return true} \cr
 /// 8 & \quad \textbf{return false}
 /// \end{array}}
 /// \f]
 bool passive( std::size_t me ) {
  Worker & w = f_w[ me ];
  w.done.store( w.handled + w.start , std::memory_order_release );
  return( ended() );
  }

 /// true if the computation has ended, by the two passes
 [[nodiscard]] ADS_LEVEL_TAG bool ended( void ) const {
  if( f_ended.value.load( std::memory_order_acquire ) )
   return( true );
  std::uint64_t d = 0 , s = 0;
  for( const Worker & w : f_w )
   d += w.done.load( std::memory_order_acquire );
  for( const Worker & w : f_w )
   s += w.sent.load( std::memory_order_acquire );
  ADS_INVARIANT( d <= s + f_virtual );
  if( d != s + f_virtual )
   return( false );
  f_ended.value.store( true , std::memory_order_release );
  return( true );
  }

 /// the counters of the worker me reset, active or not at the start
 void rearm( std::size_t me , bool a ) {
  Worker & w = f_w[ me ];
  w.pushed = w.handled = 0;
  w.start = a ? 1 : 0;
  w.sent.store( 0 , std::memory_order_relaxed );
  w.done.store( 0 , std::memory_order_relaxed );
  }

 /// the \f$ n \f$ workers active at the start of the next computation
 void rearmed( std::size_t n ) {
  f_virtual = n;
  f_ended.value.store( false , std::memory_order_release );
  }

 private:
 /// the counters of a worker: the published ones on a line, the owner's on
 /// another
 struct alignas( 128 ) Worker
 {
  /// the messages pushed, \f$ s_w \f$
  std::atomic< std::uint64_t > sent{ 0 };
  /// the messages handled at the last passive edge plus the start, \f$ d_w \f$
  std::atomic< std::uint64_t > done{ 0 };
  alignas( 64 ) std::uint64_t pushed = 0;  ///< the owner's copy of sent
  std::uint64_t handled = 0;               ///< the messages handled
  std::uint64_t start = 0;                 ///< 1 if active at the start
  };

 /// the flag of the end, on lines of its own
 struct alignas( 128 ) Flag
 {
  mutable std::atomic< bool > value{ false };  ///< set once by ended()
  };

 std::vector< Worker > f_w;  ///< one per worker
 std::uint64_t f_virtual;    ///< the workers active at the start, V
 Flag f_ended;               ///< the end, once found
 };  // end( class Waves )

/*--------------------------------------------------------------------------*/

}  // end( namespace ADS )

/*--------------------------------------------------------------------------*/

#endif /* Termination.h included */

/*--------------------------------------------------------------------------*/
/*------------------------- End File Termination.h -------------------------*/
/*--------------------------------------------------------------------------*/
