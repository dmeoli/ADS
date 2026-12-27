/*--------------------------------------------------------------------------*/
/*---------------------------- File ThreadPool.h ---------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * The pool of threads of ADS, beyond the book: the executor [see
 * `Executor.h`] of the parallel algorithms on `std::thread`, built on the
 * concurrent structures of ADS. A pool of \f$ p \f$ threads starts
 * \f$ p - 1 \f$ of them, the workers; the thread that calls it is the
 * \f$ p \f$-th, which works as they do until its call returns. Each of the
 * \f$ p \f$ has a deque of work stealing of Chase and Lev [see
 * `WorkStealingDeque.h`], on which it pushes the tasks that the others may
 * take: it takes them back from the bottom, the others steal them from the
 * top (the work-first principle of Cilk, which leaves the oldest, and
 * usually largest, tasks to the thieves). A worker that finds no task in its
 * deque tries to steal one from the others, starting at a random one; if all
 * are empty it looks again for a while, its budget, and then sleeps on an
 * event count [see `EventCount.h`], which wakes it when a task is pushed and
 * costs the pusher a light fence and the read of a line when nobody sleeps.
 * A worker woken from its sleep arrives 10 to 50 microseconds late, and on
 * a core that the governor of the frequency may have slowed down meanwhile,
 * so that the next parallel phase runs up to twice as slow; a worker that
 * looks for long instead burns its core while the program runs
 * sequentially. The budget therefore follows the gaps between the parallel
 * phases that each worker sees, a gap being the time from the moment it
 * found nothing to the one it found a task: it is twice the longest gap of
 * the current window of \f$ 5 S \f$ and of the one before, kept between the
 * parameters \f$ s \le S \f$ of the pool (2 ms and 200 ms by default, the
 * second that of the runtimes of OpenMP that look for longest), and it goes
 * back to \f$ s \f$ after a gap longer than \f$ S \f$. Thus the workers of
 * a program that calls the pool at a steady pace stay awake across its
 * sequential steps, while those of a program that went sequential sleep
 * after at most \f$ S \f$, and after \f$ s \f$ from then on; all this is
 * local to the worker, and costs the callers nothing. While it looks, a
 * worker pauses ever longer between the looks, up to 64 pauses of the
 * processor, and beyond \f$ s \f$ yields its core between them to the other
 * threads of the machine.
 *
 * `bulk( n , f )` puts a job on the stack of the caller: a counter of the
 * calls \f$ f( 0 ) , \ldots , f( n - 1 ) \f$ not yet claimed, and
 * \f$ h = \min\{ p - 1 , n - 1 \} \f$ tokens of the job pushed on the deque
 * of the caller. Every thread that runs a token (a thief, or the caller
 * itself) claims calls from the counter, by a fetch-and-add, until none is
 * left, and then gives the token back by decrementing a count of the tokens
 * out; the caller claims calls as well, then takes back from the bottom of
 * its deque the tokens nobody stole and waits for the count to reach 0,
 * running in the meantime the tasks it steals, so that a call nested in
 * \f$ f( i ) \f$ on another thread is helped. Since a thread pushes and
 * takes back its tokens in the same call, the deques hold only the tokens of
 * jobs still running, and a job never outlives the frame that holds it: no
 * task is allocated. `invoke( f , g )` pushes \f$ g \f$ as a task on the
 * deque of the caller and runs \f$ f \f$; then it takes \f$ g \f$ back and
 * runs it, unless a thief stole it, in which case it waits for \f$ g \f$
 * while stealing other tasks from any deque (a random victim first, then
 * all of them in turn), a join by stealing any task, which is not the
 * leapfrogging of Wagner and Calder, where the joiner steals only from the
 * thief of \f$ g \f$. Calls
 * of `bulk()` and `invoke()` nest to any depth, on any thread of the pool;
 * a thread outside the pool takes the place of the \f$ p \f$-th, one at a
 * time (the others wait for it on a mutex).
 *
 * Each thread keeps a stack of the pools whose calls it is in, each with
 * its slot there: a worker has its pool at the bottom, and a call of a pool
 * not on the stack pushes it, with the slot of the \f$ p \f$-th, until it
 * returns. A thread is inside a call of a pool, and keeps its slot there,
 * whenever the pool is anywhere on its stack, also below a call of another
 * pool (a pool \f$ A \f$, then \f$ B \f$, then \f$ A \f$ again), so that
 * it never waits for a place that it holds. The locks obey two rules (since
 * 0.2.0): (i) `bulk()` and `invoke()` wait on the mutex of the slot of the
 * \f$ p \f$-th only on a thread whose stack is empty, i.e., that holds no
 * place of any pool, while on a thread inside a call of another pool they
 * take it if it is free and otherwise make their calls on the caller, one
 * after the other; (ii) `run()` takes the mutex of the runs before that of
 * the slot, never while it holds the slot of its own pool, since a run
 * inside a call of the pool is refused, and waits for the two only on a
 * thread whose stack is empty: on a thread inside a call of another pool it
 * takes them if they are free and is refused otherwise, since its calls,
 * which may wait for each other, cannot be made one after the other on the
 * caller. Hence a thread that holds a place of a pool never waits for a
 * mutex of a pool, and no two threads wait for each other on them.
 *
 * The entry of a call is thus one ordered protocol: `run()` takes the mutex
 * of the runs and then the slot of the \f$ p \f$-th, `bulk()` and
 * `invoke()` the slot alone, and each releases them on return. The mutex of
 * the runs is held only by the caller of a run, from its entry to its
 * return; the slot, by the caller of a call from outside the pool, for the
 * time of the call. A thread that waits for the slot holds at most the
 * mutex of the runs of the same pool (its stack is empty), and a thread that
 * holds the slot waits for no mutex at all (its stack is not empty), so that
 * a chain of waits has at most two links (a caller of `run()` waiting for
 * the mutex of the runs, held by another caller waiting for the slot, held
 * by a call that waits for nothing) and no cycle; every holder therefore
 * returns as soon as its calls do, and releases what it holds. The callers
 * waiting on one mutex are served in the order of the mutex, with no
 * fairness promised: a caller of `run()` that holds the mutex of the runs
 * may wait while further calls of `bulk()` take the slot before it.
 *
 * The groups of tasks [see `task_group`, since 0.2.0] take no slot: the
 * tasks of a group wait in a list of the group, and the groups with tasks to
 * make in a list of the pool, from which a worker idle in its loop, after
 * the calls of a run and the tasks of the deques, takes the first task of
 * the first group; the thread that waits for a group makes the tasks left
 * in its list, and only those. Both lists are under one lock of the pool,
 * held only to link and unlink a task or a group and under which no other
 * lock is taken, so that it adds no link to a chain of waits; a task runs
 * as a call of its thread, and enters the pool by the rules above if it
 * calls it.
 *
 * `run( p , f )` runs the \f$ p \f$ calls of long-lived workers (see
 * \ref theory_parallel_workers): the caller runs \f$ f( 0 ) \f$ (the call in
 * which `isRunCaller()` holds), and the other calls are claimed one at a time,
 * under a mutex, by the workers that are idle in their loop, never by a thread
 * that waits inside a call and steals (a worker that waited for a nested job
 * and took a call of a worker would hold it under its own, which may wait for
 * it forever). No thread holds two calls at once and every call begins while
 * the others wait, so that calls that do not return before all have begun
 * (e.g., that meet at a barrier) run at the same time on \f$ p \f$ distinct
 * threads; a call that returns earlier may leave its worker to claim another
 * call after it. A run is the only one of the pool for its time; while it
 * lasts the workers that are not among its \f$ p - 1 \f$ keep running the
 * tasks, the nested jobs of the calls among them. The mark of the caller
 * belongs to the frame of the call (since 0.2.0): a task that a thread
 * steals while it waits inside a call, the caller of a run included, runs
 * with `isRunCaller()` false, and the mark is back when it returns, while
 * the stack of the pools and the marks of the runtimes that do not nest
 * [see `detail::InsideCall` in `Executor.h`] are kept, since the thread
 * still holds what they describe.
 *
 * With work \f$ W \f$ and depth \f$ D \f$, the work stealing runs in
 * expected time \f$ W / p + O( D ) \f$ (Blumofe and Leiserson), and a job of
 * `bulk()` of \f$ n \f$ calls of equal cost \f$ c \f$ in at most
 * \f$ n c / p + c + ( p - 1 ) \sigma / 2 \f$ after the wake-up,
 * \f$ \sigma \f$ the time of a steal, since its \f$ h \f$ tokens are
 * stolen one at a time from the top of one deque and each thief claims
 * calls as soon as it holds one; a steal costs one compare-and-swap, and
 * so does a claim, on the line of the job. A claim takes a run of
 * \f$ \max\{ 1 , \lfloor r / ( 2 p ) \rfloor \} \f$ consecutive calls
 * when \f$ r \f$ are left (the guided schedule of Polychronopoulos and
 * Kuck, since 0.2.0; one call per claim before), so that a job makes
 * \f$ O( p \log( n / p ) ) \f$ claims instead of \f$ n \f$, and the bound
 * above still holds, since a run of \f$ k > 1 \f$ calls claimed with
 * \f$ r \ge 2 p k \f$ left ends before the others run out of calls.
 *
 * The contracts [see `Contract.h`]: \f$ p \ge 1 \f$; the pool outlives the
 * calls; an exception thrown by \f$ f \f$ in `bulk()` stops the claims and
 * is thrown again by `bulk()` once the calls already started have returned,
 * the same for \f$ f \f$ and \f$ g \f$ in `invoke()`; `run( p , f )` needs
 * \f$ p - 1 \f$ workers idle besides the caller (all of them if it is called
 * from outside the pool with \f$ p \f$ its threads), checked at the level 3
 * [see `ADS_RUN_WITNESS_MS` in `Executor.h`], and, for \f$ p > 1 \f$, a
 * caller that is not inside a call of the pool (checked at every level,
 * `NDEBUG` included: a run nested in a call of `bulk()` or of another run
 * could wait forever for the workers held by the enclosing call), and
 * throws again the first exception of its calls once all have returned;
 * the pool outlives its groups of tasks, and a wait of a group inside one
 * of its tasks is refused at every level of the contracts, as the run
 * above. The operations are defined in `ThreadPool.tpp`.
 *
 * \see D. Chase, Y. Lev, Dynamic circular work-stealing deque, ACM
 *      Symposium on Parallelism in Algorithms and Architectures (SPAA),
 *      21-28, 2005, doi:10.1145/1073970.1073974
 * \see C. D. Polychronopoulos, D. J. Kuck, Guided self-scheduling: a
 *      practical scheduling scheme for parallel supercomputers, IEEE
 *      Transactions on Computers C-36(12), 1425-1439, 1987,
 *      doi:10.1109/TC.1987.5009495
 * \see R. D. Blumofe, C. E. Leiserson, Scheduling multithreaded
 *      computations by work stealing, Journal of the ACM 46(5), 720-748,
 *      1999, doi:10.1145/324133.324234
 * \see M. Frigo, C. E. Leiserson, K. H. Randall, The implementation of the
 *      Cilk-5 multithreaded language, ACM SIGPLAN Conference on
 *      Programming Language Design and Implementation (PLDI), 212-223,
 *      1998, doi:10.1145/277650.277725
 * \see D. B. Wagner, B. G. Calder, Leapfrogging: a portable technique for
 *      implementing efficient futures, ACM SIGPLAN Symposium on Principles
 *      and Practice of Parallel Programming (PPoPP), 208-217, 1993,
 *      doi:10.1145/155332.155354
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

#ifndef __ADS_ThreadPool
 #define __ADS_ThreadPool
/* self-identification: #endif constant */

/*--------------------------------------------------------------------------*/
/*------------------------------ INCLUDES ----------------------------------*/
/*--------------------------------------------------------------------------*/

#include "ADS/Contract.h"
#include "ADS/Portable.h"
#include "ADS/Runtime.h"
#include "ADS/concurrent/EventCount.h"
#include "ADS/concurrent/WorkStealingDeque.h"
#include "ADS/memory/ConcurrentPool.h"
#include "ADS/parallel/Executor.h"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <memory>
#include <mutex>
#include <thread>
#include <vector>

/*--------------------------------------------------------------------------*/
/*--------------------------- NAMESPACE ------------------------------------*/
/*--------------------------------------------------------------------------*/

namespace ADS
{

// the pool reaches the state of the thread, in the namespace of its place
// [see Runtime.h]
ADS_CONFIG_BEGIN( shared_runtime , ADS_SHARED_RUNTIME )

/*--------------------------------------------------------------------------*/
/*---------------------------- CLASS ThreadPool ----------------------------*/
/*--------------------------------------------------------------------------*/

/// a pool of threads with work stealing, an executor
class ThreadPool
{

/*--------------------------------------------------------------------------*/
 public:
 /// a pool of \f$ p \f$ threads, the caller included (the number of the
 /// hardware threads if \f$ p = 0 \f$), whose idle workers look for tasks
 /// for between `spin` and `maxSpin` ns, after the gaps they saw, before
 /// they sleep (`maxSpin` raised to `spin` if below it)
 /// \pre \f$ p \ge 1 \f$ once the hardware threads are counted
 /// \throw the exception of std::thread if a thread cannot start, after
 /// the threads started have been stopped and joined
 ADS_LEVEL_TAG explicit ThreadPool( std::size_t p = 0 ,
				    std::int64_t spin = 2000000 ,
				    std::int64_t maxSpin = 200000000 );
 /// no copy, since the workers hold the address of the pool
 ThreadPool( const ThreadPool & ) = delete;
 /// no copy, since the workers hold the address of the pool
 ThreadPool & operator=( const ThreadPool & ) = delete;

 /// stops the workers, which first finish their tasks
 ~ThreadPool();

 /// the number of threads, the caller included
 [[nodiscard]] std::size_t concurrency( void ) const {
  return( f_slot.size() );
  }

 /// the calls \f$ f( 0 ) , \ldots , f( n - 1 ) \f$ on the threads of the
 /// pool, returning when all have returned; on the caller, one after the
 /// other, if it is inside a call of another pool and the slot of the
 /// \f$ p \f$-th is taken (since 0.2.0); the room of the \f$ h \f$ tokens
 /// is made in the deque before the first is pushed, so that an allocation
 /// that throws leaves no token of the job, which lives in the frame of the
 /// call, behind it (since 0.2.0; see \ref theory_concurrent_exceptions)
 ///
 /// In pseudocode (a job of tokens on the deques of Chase and Lev, beyond
 /// the book), \f$ D_s \f$ the deque of the slot \f$ s \f$ of the caller:
 /// \f[
 /// \class{pseudocode}{\begin{array}{r@{\quad}l}
 /// 1 & \textbf{procedure}\ \mathrm{bulk}( n , f ) \cr
 /// 2 & \quad \textbf{if}\ p = 1\ \textbf{or}\ n = 1\ \textbf{then}
 ///     \ \textbf{for}\ i \gets 0\ \textbf{to}\ n - 1\ \textbf{do}\ f( i );
 ///     \ \textbf{return} \cr
 /// 3 & \quad J \gets \text{a job on the stack};\ J.\mathit{next} \gets 0;
 ///     \ h \gets \min\{ p - 1 , n - 1 \};\ J.\mathit{out} \gets h \cr
 /// 4 & \quad \text{room for } h \text{ items in } D_s;\ \text{push } h
 ///     \text{ tokens of } J \text{ on } D_s;\ \text{wake the threads}
 ///     \text{ that sleep} \cr
 /// 5 & \quad \mathrm{work}( J ) \cr
 /// 6 & \quad \textbf{while}\ \text{the bottom of } D_s \text{ is a token }
 ///     \text{of } J\ \textbf{do} \cr
 /// 7 & \qquad \mathrm{take}( D_s );\ J.\mathit{out} \gets J.\mathit{out} - 1
 ///     \cr
 /// 8 & \quad \textbf{while}\ J.\mathit{out} \ne 0\ \textbf{do}\ \text{steal }
 ///     \text{a task and run it, or pause} \cr
 /// 9 & \quad \text{throw again the first exception of the calls, if any} \cr
 /// 10 & \textbf{procedure}\ \mathrm{work}( J )\quad \triangleright
 ///     \ \text{also run by a thief of a token, which then decrements }
 ///     J.\mathit{out} \cr
 /// 11 & \quad \textbf{loop} \cr
 /// 12 & \qquad i \gets J.\mathit{next};\ \textbf{if}\ i \ge n
 ///     \ \textbf{then return} \cr
 /// 13 & \qquad k \gets \max\{ 1 , \lfloor ( n - i ) / ( 2 p ) \rfloor
 ///     \};\ \textbf{if}\ \textbf{not}\ \mathrm{CAS}( J.\mathit{next} ,
 ///     i , i + k )\ \textbf{then continue} \cr
 /// 14 & \qquad \textbf{for}\ j \gets i\ \textbf{to}\ i + k - 1
 ///     \ \textbf{do}\ f( j )\quad \triangleright\ \text{if it throws,}
 ///     \text{ keep the exception and set } J.\mathit{next} \gets n
 /// \end{array}}
 /// \f]
 template< class F >
 void bulk( std::size_t n , F && f );

 /// the calls `f()` and `g()` in parallel, returning when both have
 /// returned; on the caller, `f()` then `g()`, if it is inside a call of
 /// another pool and the slot of the \f$ p \f$-th is taken (since 0.2.0)
 ///
 /// In pseudocode (a join by stealing any task, beyond the book):
 /// \f[
 /// \class{pseudocode}{\begin{array}{r@{\quad}l}
 /// 1 & \textbf{procedure}\ \mathrm{invoke}( f , g ) \cr
 /// 2 & \quad \textbf{if}\ p = 1\ \textbf{then}\ f();\ g();\ \textbf{return}
 ///     \cr
 /// 3 & \quad \text{push the task } g \text{ on } D_s;\ \text{wake the }
 ///     \text{threads that sleep} \cr
 /// 4 & \quad f() \cr
 /// 5 & \quad t \gets \mathrm{take}( D_s ) \cr
 /// 6 & \quad \textbf{if}\ t = g\ \textbf{then}\ g()\quad \triangleright
 ///     \ \text{not stolen: here} \cr
 /// 7 & \quad \textbf{else} \cr
 /// 8 & \qquad \textbf{if}\ t \ne \textbf{nil}\ \textbf{then}\ \mathrm{push}(
 ///     D_s , t )\quad \triangleright\ \text{a task of an enclosing call} \cr
 /// 9 & \qquad \textbf{while}\ g \text{ has not returned}\ \textbf{do}
 ///     \ \text{steal a task and run it, or pause} \cr
 /// 10 & \quad \text{throw again the exception of } f \text{, else that of }
 ///     g \text{, if any}
 /// \end{array}}
 /// \f]
 template< class F , class G >
 void invoke( F && f , G && g );

 /// the lock of the data shared by the workers of `run()`
 using lock_type = std::mutex;

 /// the calls \f$ f( 0 ) , \ldots , f( p - 1 ) \f$ of long-lived workers,
 /// each begun by a thread of the pool that holds no other one, and all at
 /// the same time on \f$ p \f$ distinct threads if none returns before all
 /// have begun; returns when all have returned
 ///
 /// In pseudocode (beyond the book), \f$ c \f$ the next call to claim and
 /// \f$ d \f$ the calls of the workers returned:
 /// \f[
 /// \class{pseudocode}{\begin{array}{r@{\quad}l}
 /// 1 & \textbf{procedure}\ \mathrm{run}( p , f ) \cr
 /// 2 & \quad \textbf{if}\ p \le 1\ \textbf{then}\ \textbf{for}\ i \gets 0
 ///     \ \textbf{to}\ p - 1\ \textbf{do}\ f( i );\ \textbf{return} \cr
 /// 3 & \quad \text{under the mutex of the runs: } c \gets 1;\ d \gets 0;
 ///     \ \text{open the run};\ \text{wake the threads that sleep} \cr
 /// 4 & \quad f( 0 ) \cr
 /// 5 & \quad \textbf{while}\ d \ne p - 1\ \textbf{do}\ \text{steal a task}
 ///     \text{ and run it, or pause} \cr
 /// 6 & \quad \text{throw again the first exception of the calls, if any}
 ///     \cr
 /// 7 & \textbf{procedure}\ \mathrm{claim}()\quad \triangleright
 ///     \ \text{by an idle worker, in its loop only} \cr
 /// 8 & \quad \text{under the mutex: } \textbf{if}\ \text{the run is }
 ///     \text{open}\ \textbf{then}\ i \gets c;\ c \gets c + 1;
 ///     \ \text{close it if } c = p \cr
 /// 9 & \quad f( i );\ \mathrm{fetchAndAdd}( d , 1 )
 /// \end{array}}
 /// \f]
 /// \pre \f$ p \le \f$ `concurrency()`, with \f$ p - 1 \f$ workers idle,
 /// checked at the level 3 of the contracts by the calls, which wait for
 /// each other before their bodies [see `ADS_RUN_WITNESS_MS`] (since 0.2.0)
 /// \pre for \f$ p > 1 \f$, the caller is not inside a call of the pool
 /// (a worker, or a call of `bulk()`, `invoke()` or `run()` not returned),
 /// checked at every level of the contracts, `NDEBUG` included (since
 /// 0.2.0): a run nested there may wait forever
 /// \pre for \f$ p > 1 \f$, a caller inside a call of another pool finds
 /// no run of this pool open and the slot of the \f$ p \f$-th free,
 /// checked at every level of the contracts (since 0.2.0): two runs of two
 /// pools, each in a call of the other, would wait for each other forever
 template< class F >
 ADS_LEVEL_TAG void run( std::size_t p , F && f );

 /// a group of tasks on the pool [see the concept `TaskExecutor` in
 /// `Executor.h`]: its tasks are made by the workers idle in their loop
 /// and by the thread that waits for the group, which makes only the tasks
 /// of this group (since 0.2.0)
 class task_group;

/*--------------------------------------------------------------------------*/
 private:
 /// a task: the function that runs it
 struct Task
 {
  void ( *run )( Task * ) noexcept;  ///< runs the task given
  };

 /// the deque of a thread, on lines of its own
 struct alignas( 128 ) Slot
 {
  WorkStealingDeque< Task * > deque{ 256 };  ///< the tasks of the thread
  std::uint64_t seed = 0;  ///< the state of its choice of the victims
  };

 /// a pool on the stack of the running thread, and its slot there
 using Self = detail::runtime::PoolEntry;

 /// the place of the calling thread in the pool for the time of a call:
 /// its own if the pool is on its stack, the p-th otherwise, or none if
 /// the p-th is taken and the thread is inside a call of another pool
 class Enter;

 /// the entry of this pool on the stack of the running thread, `nullptr`
 /// if it is not on it
 [[nodiscard]] const Self * onStack( void ) const noexcept {
  const Self * s = &top();
  while( ( s != nullptr ) && ( s->pool != this ) )
   s = s->below;
  return( s );
  }

 template< class F >
 struct BulkJob;
 template< class G >
 struct InvokeTask;

 /// the loop of the worker s
 void loop( std::size_t s );

 /// stops the workers started, which first finish their tasks, and joins
 /// them: the destructor, and a constructor that could not start them all
 void stop( void ) noexcept;

 /// looks for a task by `ready()` from `t0` on for `budget` ns, pausing
 /// ever longer between the looks; false if none was found
 template< class P >
 bool lookFor( P & ready , std::chrono::steady_clock::time_point t0 ,
	       std::int64_t budget );

 /// a task for the thread s: from its deque, or stolen from another
 Task * find( std::size_t s );

 /// steals a task for the thread s and runs it with the mark of the caller
 /// of a run cleared [see `isRunCaller()`]; false if none was found
 bool help( std::size_t s );

 /// the refusal of a run whose caller, inside a call of another pool,
 /// finds a run of this pool open or the slot of the p-th taken
 ADS_COLD_PATH [[noreturn]] static void busy( const char * file , int line ) {
  detail::violated( "precondition" ,
		    "no run open and the slot free, for a caller inside a "
		    "call of another pool" ,
		    "run" , file , line );
  }

 /// claims a call of the open run and makes it; false if none was left
 bool claim( void );

 /// makes a task of the first group with tasks to make, which then goes
 /// last in the list of the groups; false if none was found
 bool groupTask( void );

 /// the group `g` put last in the list of the groups with tasks to make,
 /// when its first task enters, under the lock of the groups
 static void groupFilled( void * c , detail::TaskGroupCore * g ) noexcept;

 /// the group `g` taken out of the list of the groups with tasks to make,
 /// when its last task leaves, under the lock of the groups
 static void groupEmptied( void * c , detail::TaskGroupCore * g ) noexcept;

 /// the memory of a task of a group, from the pool of size classes shared
 /// by the threads [see `ConcurrentPool.h`]
 static void * groupAlloc( std::size_t b , std::size_t a ) {
  return( ConcurrentPoolResource<>::global().allocate( b , a ) );
  }

 /// the memory of a task of a group given back, by any thread
 static void groupFree( void * p , std::size_t b , std::size_t a ) noexcept {
  ConcurrentPoolResource<>::global().deallocate( p , b , a );
  }

 /// true if the running thread is inside a call of the pool: one of its
 /// workers, or a thread in a call of `bulk()`, `invoke()` or `run()` that
 /// has not returned, also below a call of another pool, where a run of
 /// \f$ p > 1 \f$ calls could wait forever for the workers that it holds,
 /// or for the run that holds them
 [[nodiscard]] bool runNestedInACallOfThisPool( void ) const noexcept {
  return( onStack() != nullptr );
  }

 /// the longest look, in ns, so that the windows fit their clock
 static constexpr std::int64_t kLongestSpin = std::int64_t( 1 ) << 58;

 /// the top of the stack of the pools of the running thread, `{ nullptr ,
 /// 0 , nullptr }` outside any, when the state is in the headers; the
 /// entries below live in the frames of the calls, which put them back on
 /// return
 static inline thread_local Self tl_self{ nullptr , 0 , nullptr };

 /// the top of the stack of the pools of the running thread: `tl_self`, or
 /// its field in `ADS::runtime` with `ADS_SHARED_RUNTIME` [see `Runtime.h`]
 [[nodiscard]] static Self & top( void ) noexcept {
  if constexpr( detail::runtime::kShared )
   return( detail::runtime::threadState().pools );
  else
   return( tl_self );
  }

 std::vector< std::unique_ptr< Slot > > f_slot;  ///< one per thread
 std::vector< std::thread > f_thread;            ///< the workers
 EventCount f_event;                             ///< where the idle ones sleep
 std::atomic< bool > f_stop{ false };            ///< set by stop()
 std::mutex f_master;                            ///< the slot of the caller
 std::int64_t f_spin;                            ///< least ns of looking
 std::int64_t f_maxSpin;                         ///< most ns of looking
 std::mutex f_runOne;                            ///< one run at a time
 /// the claims of the calls: held only to read and write the fields of
 /// the run below, never across a wait or a call of the user
 std::mutex f_runLock;
 std::atomic< bool > f_runOpen{ false };  ///< calls left to claim
 std::size_t f_runNext = 0;               ///< the next call to claim
 std::size_t f_runN = 0;                  ///< the calls of the run
 void ( *f_runCall )( void * , std::size_t ) = nullptr;  ///< makes one
 void * f_runCtx = nullptr;                             ///< its function
 std::atomic< std::size_t > f_runDone{ 0 };             ///< the calls returned
 /// the lists of the tasks of the groups of the pool, and the list of the
 /// groups with tasks to make: held only to link and unlink a task or a
 /// group, never across a wait or a call of the user, and no other lock
 /// is taken under it
 std::mutex f_groupLock;
 detail::TaskGroupCore * f_groupHead = nullptr;  ///< the first group
 detail::TaskGroupCore * f_groupTail = nullptr;  ///< the last group
 std::atomic< bool > f_groupAny{ false };        ///< a group in the list
 };  // end( class ThreadPool )

/*--------------------------------------------------------------------------*/
/*---------------------- CLASS ThreadPool::task_group ----------------------*/
/*--------------------------------------------------------------------------*/

/// a group of tasks on a pool: `run( f )` puts the task last in the list
/// of the group, and the group, when its list was empty, last in the list
/// of the groups of the pool with tasks to make, from which a worker idle
/// in its loop, with no task in the deques, takes the first task of the
/// first group (the group then going last); the thread that waits for the
/// group by `wait()` or `wait_any()` makes the tasks left in the list of
/// the group, and no other task, so that a wait never runs a task of
/// another group or of a job of `bulk()`. A task that returns goes on a
/// stack of the group by a compare-and-swap, from which the thread that
/// waits takes them all at once, and the memory of the tasks comes from the
/// pool of size classes shared by the threads [see `ConcurrentPool.h`]. A
/// group takes no slot of the
/// pool and waits for no mutex of the pool but the lock of the groups,
/// which nobody holds across a wait or a call of the user; its tasks run
/// on the workers as the tasks of the pool do (on their slot), and on a
/// thread that waits as calls of that thread, which enter the pool by the
/// rules of `bulk()` if they call it. A pool of one thread has no worker,
/// and the thread that waits makes all the tasks
///
/// In pseudocode (beyond the book), \f$ L_g \f$ the list of the tasks to
/// make of the group \f$ g \f$, \f$ G \f$ the list of the groups of the
/// pool with tasks to make, \f$ c_g \f$ the tasks of \f$ g \f$ not
/// returned and \f$ R_g \f$ the list of those returned:
/// \f[
/// \class{pseudocode}{\begin{array}{r@{\quad}l}
/// 1 & \textbf{procedure}\ \mathrm{runInGroup}( g , f ) \cr
/// 2 & \quad c_g \gets c_g + 1;\ \text{under the lock: append } f
///     \text{ to } L_g \text{, and } g \text{ to } G \text{ if } L_g
///     \text{ was empty};\ \text{wake the threads that sleep} \cr
/// 3 & \textbf{procedure}\ \mathrm{make}( g , t )\quad \triangleright
///     \ t \text{ taken out of } L_g \cr
/// 4 & \quad \textbf{if}\ g \text{ was asked to stop}\ \textbf{then}
///     \ \text{drop } t \cr
/// 5 & \quad \textbf{else}\ t( \text{the token of } g );\ \text{keep}
///     \text{ its first exception and ask } g \text{ to stop};
///     \ \text{append } t \text{ to } R_g \cr
/// 6 & \quad c_g \gets c_g - 1\quad \triangleright\ \text{the last}
///     \text{ access to } g \cr
/// 7 & \textbf{procedure}\ \mathrm{worker}()\quad \triangleright
///     \ \text{in its loop, with no call of a run and no task to take}
///     \cr
/// 8 & \quad \text{under the lock: } g \gets \text{the first of } G;
///     \ t \gets \text{the first of } L_g;\ \text{take } g
///     \text{ out of } G \text{ if } L_g \text{ is empty, else move it}
///     \text{ last};\ \mathrm{make}( g , t ) \cr
/// 9 & \textbf{procedure}\ \mathrm{wait}( g ) \cr
/// 10 & \quad \textbf{loop}\ \textbf{if}\ L_g \ne \emptyset
///     \ \textbf{then}\ \mathrm{make}( g , \text{the first of } L_g )
///     \ \textbf{else if}\ c_g = 0\ \textbf{then exit}\ \textbf{else}
///     \ \text{pause} \cr
/// 11 & \quad \text{throw again the first exception, if any} \cr
/// 12 & \textbf{procedure}\ \mathrm{waitAny}( g ) \cr
/// 13 & \quad \textbf{loop} \cr
/// 14 & \qquad \textbf{if}\ R_g \ne \emptyset\ \textbf{then}
///     \ \textbf{return}\ \text{the index of the first of } R_g
///     \text{, taken out} \cr
/// 15 & \qquad \textbf{if}\ L_g \ne \emptyset\ \textbf{then}
///     \ \mathrm{make}( g , \text{the first of } L_g )\ \textbf{else if}
///     \ c_g = 0\ \textbf{then return}\ \text{the first of } R_g
///     \text{, or none}\ \textbf{else}\ \text{pause}
/// \end{array}}
/// \f]
class ThreadPool::task_group
    : public detail::TaskGroupFace< ThreadPool::task_group >
{
 public:
 /// a group on the pool, which must outlive it
 explicit task_group( ThreadPool & pool )
     : f_pool( pool ) ,
       f_core( pool.concurrency() > 1
		 ? detail::TaskGroupCore::Host{ &pool.f_groupLock ,
						&ThreadPool::groupFilled ,
						&ThreadPool::groupEmptied ,
						&pool ,
						&ThreadPool::groupAlloc ,
						&ThreadPool::groupFree }
		 : detail::TaskGroupCore::Host{
		     nullptr , nullptr , nullptr , nullptr ,
		     &ThreadPool::groupAlloc , &ThreadPool::groupFree } ) { }

 /// the tasks not begun dropped, those running waited for and their
 /// exceptions dropped: a group is waited for before its end, to see them
 ~task_group() = default;

 private:
 friend class detail::TaskGroupFace< task_group >;

 detail::TaskGroupCore & core( void ) { return( f_core ); }
 const detail::TaskGroupCore & core( void ) const { return( f_core ); }

 /// the workers that sleep woken, if the pool has any
 void ticket( void ) {
  if( f_pool.concurrency() > 1 )
   f_pool.f_event.notify();
  }

 ThreadPool & f_pool;           ///< the pool
 detail::TaskGroupCore f_core;  ///< the state of the group
 };  // end( class ThreadPool::task_group )

ADS_CONFIG_END

/*--------------------------------------------------------------------------*/

}  // end( namespace ADS )

/*--------------------------------------------------------------------------*/
/*-------------------------- IMPLEMENTATION --------------------------------*/
/*--------------------------------------------------------------------------*/

#include "ADS/parallel/impl/ThreadPool.tpp"

/*--------------------------------------------------------------------------*/

#endif /* ThreadPool.h included */

/*--------------------------------------------------------------------------*/
/*------------------------ End File ThreadPool.h ---------------------------*/
/*--------------------------------------------------------------------------*/
