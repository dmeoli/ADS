/*--------------------------------------------------------------------------*/
/*-------------------------- File SpinBarrier.h ----------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * The barrier of \f$ n \f$ threads that wait by spinning, beyond the book:
 * `arriveAndWait()` returns once all the \f$ n \f$ threads have called it,
 * and the last one to arrive runs the completion \f$ f \f$ before any of
 * them returns (e.g., the next bound of an iterative deepening, computed
 * once from what the threads found), as `std::barrier` does; the barrier
 * then serves the next phase. A waiting thread reads the generation of the
 * barrier with the backoff of `Backoff.h`, its pauses first and then the
 * yields to the system, so that a phase that ends soon costs no system
 * call, where `std::barrier` may put the thread to sleep; the price is a
 * processor kept busy by each waiter, which suits phases that are short
 * and threads that are no more than the processors.
 *
 * The barrier is the one of the sense reversal (Mellor-Crummey and Scott):
 * a counter of the arrivals and a generation, read by each thread before it
 * arrives; the last arrival runs \f$ f \f$, sets the counter to 0 and moves
 * the generation on by a store with release, which the waiters read with
 * acquire, so that whatever a thread wrote before its arrival, and what
 * \f$ f \f$ wrote, is seen by every thread after its return. The counter
 * and the generation are on lines of their own [see `kCacheLine` of
 * `Prefetch.h`].
 *
 * The contracts [see `Contract.h`]: \f$ n \ge 1 \f$, the completion does
 * not throw, and exactly \f$ n \f$ threads call `arriveAndWait()` in each
 * phase. There is no other operation to define.
 *
 * \see J. M. Mellor-Crummey, M. L. Scott, Algorithms for scalable
 *      synchronization on shared-memory multiprocessors, ACM Transactions
 *      on Computer Systems 9(1), 21-65, 1991, doi:10.1145/103727.103729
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

#ifndef __ADS_SpinBarrier
 #define __ADS_SpinBarrier
/* self-identification: #endif constant */

/*--------------------------------------------------------------------------*/
/*------------------------------ INCLUDES ----------------------------------*/
/*--------------------------------------------------------------------------*/

#include "ADS/Contract.h"
#include "ADS/Portable.h"
#include "ADS/concurrent/Backoff.h"
#include "ADS/memory/Prefetch.h"

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <type_traits>
#include <utility>

/*--------------------------------------------------------------------------*/
/*--------------------------- NAMESPACE ------------------------------------*/
/*--------------------------------------------------------------------------*/

namespace ADS
{

/// the completion of a barrier that does nothing
struct NoCompletion
{
 /// nothing
 void operator()( void ) const noexcept { }
 };

/*--------------------------------------------------------------------------*/
/*-------------------------- CLASS SpinBarrier -----------------------------*/
/*--------------------------------------------------------------------------*/

/// the barrier of \f$ n \f$ threads that wait by spinning, with the
/// completion `F` run by the last one to arrive at each phase
template< class F = NoCompletion >
class SpinBarrier
{

 static_assert( std::is_nothrow_invocable_v< F & > ,
		"the completion does not throw" );

/*--------------------------------------------------------------------------*/
 public:
 /// the barrier of \f$ n \f$ threads with the completion f
 /// \pre \f$ n \ge 1 \f$
 ADS_LEVEL_TAG explicit SpinBarrier( std::size_t n , F f = F() )
     : f_n( n ) , f_f( std::move( f ) ) {
  ADS_PRE( n >= 1 );
  }

 /// no copy, since the threads share it by its address
 SpinBarrier( const SpinBarrier & ) = delete;
 /// no copy, since the threads share it by its address
 SpinBarrier & operator=( const SpinBarrier & ) = delete;

 /// the arrival of a thread, which returns once the \f$ n \f$ threads of
 /// the phase have arrived and the last one has run the completion
 ///
 /// In pseudocode (Mellor-Crummey and Scott, beyond the book), \f$ c \f$
 /// the arrivals and \f$ g \f$ the generation:
 /// \f[
 /// \class{pseudocode}{\begin{array}{r@{\quad}l}
 /// 1 & \textbf{procedure}\ \mathrm{arriveAndWait}() \cr
 /// 2 & \quad h \gets g\quad \triangleright\ \text{acquire} \cr
 /// 3 & \quad \textbf{if}\ \mathrm{fetchAdd}( c , 1 ) + 1 = n
 ///     \ \textbf{then} \cr
 /// 4 & \qquad f();\ c \gets 0;\ g \gets h + 1\quad \triangleright
 ///     \ \text{release} \cr
 /// 5 & \quad \textbf{else while}\ g = h\ \textbf{do}\ \text{back off}
 /// \end{array}}
 /// \f]
 void arriveAndWait( void ) {
  const std::uint64_t h = f_g.load( std::memory_order_acquire );
  if( f_c.fetch_add( 1 , std::memory_order_acq_rel ) + 1 == f_n ) {
   f_f();
   f_c.store( 0 , std::memory_order_relaxed );
   f_g.store( h + 1 , std::memory_order_release );
   return;
   }
  Backoff b;
  while( f_g.load( std::memory_order_acquire ) == h )
   b.pause();
  }

 /// the number of the threads, \f$ n \f$
 [[nodiscard]] std::size_t threads( void ) const { return( f_n ); }

 /// the phases completed so far
 [[nodiscard]] std::uint64_t phases( void ) const {
  return( f_g.load( std::memory_order_acquire ) );
  }

/*--------------------------------------------------------------------------*/
 private:
 /// the arrivals of the phase, \f$ c \f$
 alignas( kCacheLine ) std::atomic< std::size_t > f_c{ 0 };
 /// the generation, \f$ g \f$
 alignas( kCacheLine ) std::atomic< std::uint64_t > f_g{ 0 };
 std::size_t f_n;              ///< the threads, \f$ n \f$
 ADS_NO_UNIQUE_ADDRESS F f_f;  ///< the completion

 };  // end( class SpinBarrier )

/*--------------------------------------------------------------------------*/

}  // end( namespace ADS )

/*--------------------------------------------------------------------------*/

#endif /* SpinBarrier.h included */

/*--------------------------------------------------------------------------*/
/*------------------------- End File SpinBarrier.h -------------------------*/
/*--------------------------------------------------------------------------*/
