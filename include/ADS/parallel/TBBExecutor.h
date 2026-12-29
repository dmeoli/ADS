/*--------------------------------------------------------------------------*/
/*--------------------------- File TBBExecutor.h ---------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * The executor [see `Executor.h`] on the threads of oneTBB, beyond the book,
 * compiled only with `ADS_WITH_TBB` (the CMake option of the same name, OFF
 * by default) and oneTBB on the path: the executor runs in a `task_arena`,
 * `bulk( n , f )` is a `parallel_for` of oneTBB on the \f$ n \f$ indices
 * with the simple partitioner (a task per index, since the patterns of ADS
 * already give it blocks), and `invoke( f , g )` is `parallel_invoke`, both
 * run in the arena, so that the parallel algorithms of ADS run on the
 * scheduler of oneTBB unchanged, and nest as its tasks do. The arena is one
 * of three: its own, of \f$ p \f$ threads (`TBBExecutor( p )`); one of the
 * program, which the executor refers to without owning it
 * (`TBBExecutor( arena )`), so that the constraints of that arena (its NUMA
 * node, its type of core, its priority, its number of threads) hold for the
 * calls of ADS too; or the arena of the thread that makes each call
 * (`TBBExecutor( TBBExecutor::current )`), so that an algorithm of ADS
 * called from inside a loop of oneTBB of the program runs in the arena of
 * that loop, whatever it is. Since the arenas of a process share the
 * workers of oneTBB, none of the three starts threads of its own for
 * `bulk()` and `invoke()`; the last two add nothing to the calls of oneTBB
 * but `execute()`. The thread that calls joins the arena and works.
 *
 * `run( p , f )` cannot be a `parallel_for` on the \f$ p \f$ calls of
 * long-lived workers: oneTBB does not promise that the tasks of a job run
 * at the same time, and gives an arena at most as many threads as it has
 * free (at most the hardware threads less one, which other arenas may hold),
 * so that \f$ p \f$ calls that meet at a barrier, or a master that spins
 * until its workers return results (the farm with feedback [see
 * `Farm.h`]), would wait forever for calls that never begin. The executor
 * makes \f$ f( 0 ) \f$ on the calling thread, as `ThreadPool` does, so that
 * `isRunCaller()` holds in it (and not in a task of another job that the
 * thread takes in a wait, which takes the mark of the frame that made it
 * [see `detail::TaskMark`]; since 0.2.0), and each of the other
 * \f$ p - 1 \f$ calls on a thread of its own, made the first time that too
 * few are idle and kept for the next runs [see `detail::RunThreads`]: the
 * \f$ p \f$ calls run at the same time whatever the load of the arena and
 * whatever \f$ p \f$, two runs at once (from two threads, or one nested
 * in a call of another) take distinct threads, and none waits for the
 * other. The jobs that a call makes on the executor (a `bulk()`, a
 * parallel algorithm of ADS) run in its arena, which the thread of the
 * call joins as any thread does (for `TBBExecutor( current )`, the arena of
 * the thread that called `run()`), so that the constraints of the arena
 * hold for them, while the calls themselves run outside it. Its lock is
 * the spin mutex of oneTBB (`tbb::spin_mutex`), for the short sections of
 * the workers.
 *
 * The contracts [see `Contract.h`]: \f$ p \ge 1 \f$; an exception thrown by
 * \f$ f \f$ is thrown again by `bulk()`, as oneTBB does, and by `run()`
 * once all the calls have returned.
 *
 * \see J. Reinders, Intel Threading Building Blocks: Outfitting C++ for
 *      Multi-core Processor Parallelism, O'Reilly, 2007
 * \see M. Voss, R. Asenjo, J. Reinders, Pro TBB: C++ Parallel Programming
 *      with Threading Building Blocks, Apress, 2019,
 *      doi:10.1007/978-1-4842-4398-5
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

#ifndef __ADS_TBBExecutor
 #define __ADS_TBBExecutor
/* self-identification: #endif constant */

#if defined( ADS_WITH_TBB )

/*--------------------------------------------------------------------------*/
/*------------------------------ INCLUDES ----------------------------------*/
/*--------------------------------------------------------------------------*/

#include "ADS/Contract.h"
#include "ADS/parallel/Executor.h"

#include <tbb/blocked_range.h>
#include <tbb/parallel_for.h>
#include <tbb/parallel_invoke.h>
#include <tbb/partitioner.h>
#include <tbb/spin_mutex.h>
#include <tbb/task_arena.h>

#include <algorithm>
#include <cstddef>
#include <memory>
#include <mutex>
#include <optional>
#include <stop_token>
#include <thread>
#include <utility>

/*--------------------------------------------------------------------------*/
/*--------------------------- NAMESPACE ------------------------------------*/
/*--------------------------------------------------------------------------*/

namespace ADS
{

/*--------------------------------------------------------------------------*/
/*---------------------------- CLASS TBBExecutor ---------------------------*/
/*--------------------------------------------------------------------------*/

// the executor reaches the state of the thread, in the namespace of its
// place [see Runtime.h]
ADS_CONFIG_BEGIN( shared_runtime , ADS_SHARED_RUNTIME )

/// the executor on an arena of oneTBB
class TBBExecutor
{

/*--------------------------------------------------------------------------*/
 public:
 /// the tag of the executor on the arena of the calling thread
 struct Current
 { };

 /// the executor on the arena of the thread that makes each call [see
 /// `TBBExecutor( Current )`]
 static constexpr Current current{};

 /// the executor of an arena of its own, of \f$ p \f$ threads (the
 /// hardware threads if \f$ p = 0 \f$)
 /// \pre \f$ p \ge 1 \f$ once the hardware threads are counted
 ADS_LEVEL_TAG explicit TBBExecutor( std::size_t p = 0 )
     : f_p( p ? p
	      : std::max< std::size_t >( std::thread::hardware_concurrency() ,
					 1 ) ) ,
       f_own( std::in_place , int( f_p ) ) {
  ADS_PRE( f_p >= 1 );
  }

 /// the executor on the arena of the program, which it does not own and
 /// which must outlive it; its threads are those of the arena
 explicit TBBExecutor( tbb::task_arena & arena )
     : f_p( 0 ) , f_user( &arena ) { }

 /// the executor on the arena of the thread that makes each call (the
 /// arena of a loop of oneTBB that calls an algorithm of ADS, the implicit
 /// arena of the process elsewhere); its threads are those of that arena
 explicit TBBExecutor( Current ) : f_p( 0 ) { }

 /// a copy, on a copy of its own arena (one of the same settings) or on
 /// the same arena of the program, with no thread of `run()` yet
 TBBExecutor( const TBBExecutor & o )
     : f_p( o.f_p ) , f_own( o.f_own ) , f_user( o.f_user ) { }

 /// the number of threads of the arena: \f$ p \f$ for its own, the
 /// concurrency of the arena of the program, or of the current one
 [[nodiscard]] std::size_t concurrency( void ) const {
  if( f_p )
   return( f_p );
  tbb::task_arena * const a = threadArena();
  const int c = f_user ? f_user->max_concurrency()
		: a    ? a->max_concurrency()
		       : tbb::this_task_arena::max_concurrency();
  return( std::size_t( c > 0 ? c : 1 ) );
  }

 /// the calls \f$ f( 0 ) , \ldots , f( n - 1 ) \f$ on the threads of the
 /// arena
 ///
 /// In pseudocode (beyond the book):
 /// \f[
 /// \class{pseudocode}{\begin{array}{r@{\quad}l}
 /// 1 & \textbf{procedure}\ \mathrm{bulk}( n , f ) \cr
 /// 2 & \quad \textbf{if}\ n \le 1\ \textbf{or}\ p = 1\ \textbf{then}
 ///     \ \textbf{for}\ i \gets 0\ \textbf{to}\ n - 1\ \textbf{do}\ f( i ) \cr
 /// 3 & \quad \textbf{else}\ \text{in the arena, the } \mathrm{parallel\_for}
 ///     \text{ of oneTBB on } [ 0 , n ) \text{, a task per index}
 /// \end{array}}
 /// \f]
 template< class F >
 void bulk( std::size_t n , F && f ) {
  if( ( n <= 1 ) || ( concurrency() == 1 ) ) {
   for( std::size_t i = 0 ; i < n ; ++i )
    f( i );
   return;
   }
  // a thread that waits in the arena may take a task of another job, which
  // must not see the mark of the frame in which the thread waits
  const detail::TaskMark mark;
  execute( [ & ] {
   tbb::parallel_for(
     tbb::blocked_range< std::size_t >( 0 , n , 1 ) ,
     [ & ]( const tbb::blocked_range< std::size_t > & r ) {
      const detail::TaskFrame frame( mark );
      for( std::size_t i = r.begin() ; i < r.end() ; ++i )
       f( i );
      } ,
     tbb::simple_partitioner() );
   } );
  }

 /// the calls `f()` and `g()` in parallel, by the `parallel_invoke` of
 /// oneTBB in the arena
 template< class F , class G >
 void invoke( F && f , G && g ) {
  if( concurrency() == 1 ) {
   f();
   g();
   return;
   }
  const detail::TaskMark mark;  // as in bulk()
  execute( [ & ] {
   tbb::parallel_invoke(
     [ & ] {
      const detail::TaskFrame frame( mark );
      f();
      } ,
     [ & ] {
      const detail::TaskFrame frame( mark );
      g();
      } );
   } );
  }

 /// the lock of the data shared by the workers of `run()`
 using lock_type = tbb::spin_mutex;

 /// the calls \f$ f( 0 ) , \ldots , f( p - 1 ) \f$ of long-lived workers,
 /// at the same time on \f$ p \f$ distinct threads: \f$ f( 0 ) \f$ on the
 /// caller, the others on threads of the executor
 ///
 /// In pseudocode (beyond the book):
 /// \f[
 /// \class{pseudocode}{\begin{array}{r@{\quad}l}
 /// 1 & \textbf{procedure}\ \mathrm{run}( p , f ) \cr
 /// 2 & \quad \textbf{if}\ p \le 1\ \textbf{then}\ \textbf{for}\ i \gets 0
 ///     \ \textbf{to}\ p - 1\ \textbf{do}\ f( i );\ \textbf{return} \cr
 /// 3 & \quad \text{make threads until } p - 1 \text{ are idle, and give }
 ///     f( i ) \text{ to the } i \text{-th},\ 1 \le i < p \cr
 /// 4 & \quad f( 0 );\ \text{wait until the } p - 1 \text{ calls have}
 ///     \text{ returned} \cr
 /// 5 & \quad \text{throw again the first exception of the calls, if any}
 /// \end{array}}
 /// \f]
 /// \pre \f$ p \le \f$ `concurrency()`
 template< class F >
 ADS_LEVEL_TAG void run( std::size_t p , F && f ) {
  ADS_PRE( p <= concurrency() );
  detail::RunCaller caller;
  if( p <= 1 ) {
   if( p == 1 )
    f( 0 );
   return;
   }
  // the arena of the jobs of the calls: that of the caller for current
  tbb::task_arena * a = f_user ? f_user : f_own ? &*f_own : threadArena();
  std::optional< tbb::task_arena > here;
  if( ! a ) {
   here.emplace( tbb::task_arena::attach() );
   a = &*here;
   }
  detail::FirstError error;
  detail::RunWitness< ADS_CONTRACTS > witness( p );
  auto call = [ & ]( std::size_t i ) noexcept {
   tbb::task_arena * const old = threadArena();
   setThreadArena( a );
   try {
    if( witness.arrive() )
     f( i );
    }
   catch( ... ) {
    error.keep();
    }
   setThreadArena( old );
   };
  threads().run( p , call );
  witness.check();
  error.rethrow();
  }

 /// `run( p , f )`, which never waits for the threads of oneTBB nor
 /// refuses a run nested in another one, since each call holds a thread of
 /// the executor; false, with no call, if the token is set (since 0.2.0)
 /// \pre \f$ p \le \f$ `concurrency()`
 template< class F >
 bool try_run( std::size_t p , F && f , std::stop_token token = {} ) {
  if( token.stop_requested() )
   return( p == 0 );
  run( p , std::forward< F >( f ) );
  return( true );
  }

 /// the calls \f$ f( i , p ) \f$, \f$ i < p \f$, of `run()`, always of
 /// the width \f$ p \f$ asked; 0, with no call, if the token is set
 /// (since 0.2.0)
 /// \pre \f$ p \le \f$ `concurrency()`
 template< class F >
 std::size_t run_upto( std::size_t p , F && f ,
		       RunFallback = RunFallback::alone ,
		       std::stop_token token = {} ) {
  if( token.stop_requested() )
   return( 0 );
  run( p , [ & ]( std::size_t i ) { f( i , p ); } );
  return( p );
  }

 /// an executor on an arena of its own of \f$ \min\{ q , p \} \f$
 /// threads, \f$ p \f$ those of this one, whose runs are its own: the
 /// quota of oneTBB, an arena (since 0.2.0)
 /// \pre \f$ q \ge 1 \f$
 [[nodiscard]] TBBExecutor split( std::size_t q ) const {
  return( TBBExecutor(
    std::max< std::size_t >( std::min( q , concurrency() ) , 1 ) ) );
  }

 /// a group of tasks on the arena [see the concept `TaskExecutor` in
 /// `Executor.h`]: each task handed to it enqueues in the arena a task of
 /// oneTBB that makes the first task of the group left to make, if any,
 /// and the thread that waits for the group makes the tasks left, and no
 /// other task (since 0.2.0)
 class task_group;

/*--------------------------------------------------------------------------*/
 private:
 /// the call `body()` in the arena of the executor: its own, that of the
 /// program, or, for `current`, that of the caller of the run whose call
 /// makes it, else that of the calling thread; in an `IsolationScope`,
 /// inside `this_task_arena::isolate()` there (since 0.2.0), so that its
 /// waits run only the tasks of the body
 template< class B >
 void execute( B && body ) {
  if( detail::isolatedMark() ) {
   auto isolated = [ & ] { tbb::this_task_arena::isolate( body ); };
   enter( isolated );
   }
  else
   enter( body );
  }

 /// the call `body()` in the arena of the executor [see `execute()`]
 template< class B >
 void enter( B & body ) {
  if( f_user )
   f_user->execute( body );
  else if( f_own )
   f_own->execute( body );
  else if( tbb::task_arena * const a = threadArena() )
   a->execute( body );
  else
   body();
  }

 /// the threads of the calls of `run()`, made at its first call
 detail::RunThreads & threads( void ) {
  std::call_once(
    f_once , [ this ] { f_run = std::make_unique< detail::RunThreads >(); } );
  return( *f_run );
  }

 /// the arena of the run whose call the running thread makes, if any,
 /// when the state is in the headers
 static inline thread_local tbb::task_arena * tl_arena = nullptr;

 /// the arena of the run whose call the running thread makes, if any:
 /// `tl_arena`, or its field in `ADS::runtime` with `ADS_SHARED_RUNTIME`
 /// [see `Runtime.h`]
 [[nodiscard]] static tbb::task_arena * threadArena( void ) noexcept {
  if constexpr( detail::runtime::kShared )
   return(
     static_cast< tbb::task_arena * >( detail::runtime::here().arena ) );
  else
   return( tl_arena );
  }

 /// the arena of the running thread set to `a`
 static void setThreadArena( tbb::task_arena * a ) noexcept {
  if constexpr( detail::runtime::kShared )
   detail::runtime::here().arena = a;
  else
   tl_arena = a;
  }

 std::size_t f_p;                         ///< the threads of its own arena
 std::optional< tbb::task_arena > f_own;  ///< its own arena, if any
 tbb::task_arena * f_user = nullptr;      ///< the arena of the program
 std::once_flag f_once;                   ///< makes f_run once
 std::unique_ptr< detail::RunThreads > f_run;  ///< the threads of run()
 };  // end( class TBBExecutor )

/*--------------------------------------------------------------------------*/
/*---------------------- CLASS TBBExecutor::task_group ---------------------*/
/*--------------------------------------------------------------------------*/

/// a group of tasks on an arena of oneTBB: `run( f )` puts the task last
/// in the list of the group and enqueues in the arena (`task_arena::
/// enqueue()`) a task of oneTBB that makes the first task of the group left
/// to make, if any; the thread that waits makes the tasks left in the list
/// and waits for those running by a pause, never by a wait of oneTBB, so
/// that it takes no task of another job (the isolation of a wait). The
/// enqueued tasks share the state of the group, which the last of them
/// frees, so that a group may end before them; an executor of one thread
/// enqueues nothing, and the thread that waits makes all the tasks
class TBBExecutor::task_group
    : public detail::TaskGroupFace< TBBExecutor::task_group >
{
 public:
 /// a group on the arena of the executor (the arena of the thread for
 /// `current`), which must outlive it
 explicit task_group( TBBExecutor & ex )
     : f_core( std::make_shared< detail::TaskGroupCore >() ) ,
       f_arena( ex.f_user  ? ex.f_user
		: ex.f_own ? &*ex.f_own
			   : threadArena() ) ,
       f_par( ex.concurrency() > 1 ) {
  if( f_arena == nullptr ) {
   f_here.emplace( tbb::task_arena::attach() );
   f_arena = &*f_here;
   }
  }

 /// the tasks not begun dropped, those running waited for and their
 /// exceptions dropped: a group is waited for before its end, to see them
 ~task_group() { f_core->finish(); }

 private:
 friend class detail::TaskGroupFace< task_group >;

 detail::TaskGroupCore & core( void ) { return( *f_core ); }
 const detail::TaskGroupCore & core( void ) const { return( *f_core ); }

 /// a task of oneTBB enqueued in the arena, which makes the first task of
 /// the group left to make, if any
 void ticket( void ) {
  if( f_par )
   f_arena->enqueue( [ c = f_core ] { c->runOne(); } );
  }

 std::shared_ptr< detail::TaskGroupCore > f_core;  ///< the state, shared
 tbb::task_arena * f_arena;                        ///< the arena of the tasks
 std::optional< tbb::task_arena > f_here;          ///< the arena of the thread
 bool f_par;                                       ///< more than one thread
 };  // end( class TBBExecutor::task_group )

ADS_CONFIG_END

/*--------------------------------------------------------------------------*/

}  // end( namespace ADS )

#endif /* ADS_WITH_TBB */

/*--------------------------------------------------------------------------*/

#endif /* TBBExecutor.h included */

/*--------------------------------------------------------------------------*/
/*------------------------- End File TBBExecutor.h -------------------------*/
/*--------------------------------------------------------------------------*/
