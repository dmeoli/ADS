/*--------------------------------------------------------------------------*/
/*----------------------------- File Spin.tpp ------------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * What the structures of the area shared by threads use while they wait,
 * before they read and when a call throws: the pause of the processor in a
 * loop that spins, the line of cache of an address fetched ahead, the lock
 * of a byte that a short critical section takes, and the guard that commits
 * the state of a structure at the end of a scope, also when the scope is
 * left by an exception (the exception contract of the structures of the
 * area, section 24.2 of the manual).
 *
 * \author Donato Meoli \n
 *         Dipartimento di Informatica \n
 *         Università di Pisa \n
 *
 * \copyright &copy; by Donato Meoli
 */
/*--------------------------------------------------------------------------*/

#ifndef __ADS_Spin
 #define __ADS_Spin
/* self-identification: #endif constant */

#include "ADS/memory/Prefetch.h"

#include <atomic>
#include <thread>
#include <utility>

// the pause of Boost.Core, which knows the instruction of each processor
#if __has_include( <boost/core/yield_primitives.hpp> )
 #include <boost/core/yield_primitives.hpp>
 #define ADS_SPIN_BOOST 1
#else
 #define ADS_SPIN_BOOST 0
#endif

/*--------------------------------------------------------------------------*/
/*-------------------------- IMPLEMENTATION --------------------------------*/
/*--------------------------------------------------------------------------*/

namespace ADS
{

namespace detail
{

/// the hint to the processor that the thread spins on a lock: the pause
/// of Boost.Core (`pause` on x86, `yield` on ARM), or with no Boost only a
/// barrier of the compiler, so that the loop still reads memory again
inline void spinPause( void )
{
#if ADS_SPIN_BOOST
 boost::core::sp_thread_pause();
#else
 std::atomic_signal_fence( std::memory_order_seq_cst );
#endif
 }

/// the line of cache of p fetched ahead, for reading
inline void prefetch( const void * p )
{
 ADS::detail::prefetchLine( p );
 }

/// a lock of test and test-and-set on a byte, for the critical sections of
/// a few instructions of the structures of the area (e.g., the levels of a
/// pool by depth): `try_lock()` reads the byte before the exchange, so that
/// a thread that finds it taken writes nothing, `lock()` spins with the
/// pause of the processor 64 times and then yields, and `unlock()` is a
/// release store; one read-modify-write per section, against the two of a
/// `std::mutex` (its lock and its unlock). A `Lockable` of the standard
/// library, for `std::lock_guard`; not recursive and not fair
class SpinLock
{
 public:
 /// the lock if free at once, by an acquire exchange; whether it was taken
 [[nodiscard]] bool try_lock( void ) noexcept {
  return( ! f_b.load( std::memory_order_relaxed ) &&
	   ! f_b.exchange( true , std::memory_order_acquire ) );
  }
 /// the lock, waiting for it
 void lock( void ) noexcept {
  for( int n = 0 ; ! try_lock() ; )
   if( ++n < 64 )
    spinPause();
   else
    std::this_thread::yield();
  }
 /// the lock released, by a release store
 void unlock( void ) noexcept {
  f_b.store( false , std::memory_order_release );
  }

 private:
 std::atomic< bool > f_b{ false };  ///< whether the lock is taken
 };

/// the guard of a scope that calls \f$ f \f$ when the scope ends, by a
/// return or by an exception, unless `dismiss()` was called: the commit
/// of the state of a structure (the places taken, the counts, a section
/// or a lock left) that the exception contract of the structures of the
/// area asks for after a throwing callback, constructor, move, hash or
/// allocation; \f$ f \f$ does not throw, and on the path that does not
/// throw the guard costs what \f$ f \f$ costs, the stores it makes
template< class F >
class CommitGuard
{
 public:
 /// the guard of \f$ f \f$, armed
 explicit CommitGuard( F f ) noexcept : f_f( std::move( f ) ) { }
 /// no copy, since it commits once
 CommitGuard( const CommitGuard & ) = delete;
 /// no copy, since it commits once
 CommitGuard & operator=( const CommitGuard & ) = delete;
 /// \f$ f \f$ called, if armed
 ~CommitGuard() {
  if( f_on )
   f_f();
  }
 /// the guard disarmed: \f$ f \f$ is not called
 void dismiss( void ) noexcept { f_on = false; }

 private:
 F f_f;             ///< the commit
 bool f_on = true;  ///< whether it is armed
 };

}  // end( namespace detail )

}  // end( namespace ADS )

#endif /* Spin.tpp included */

/*--------------------------------------------------------------------------*/
/*--------------------------- End File Spin.tpp ----------------------------*/
/*--------------------------------------------------------------------------*/
