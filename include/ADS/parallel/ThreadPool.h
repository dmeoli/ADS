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
 * calls \f$ f( 0 ) , \ldots , f( n - 1 ) \f$ not yet claimed, and \f$ h =
 * \min\{ p - 1 , n - 1 \} \f$ places in the job, given out as the seats of the
 * job on the board of the pool, a word that the idle threads read before the
 * deques, or, when the job of another call holds the board (a job nested in a
 * call of a job), as tokens of the job pushed on the deque of the caller
 * (since 0.2.0; before, always as tokens). Every thread that takes a seat or
 * runs a token (or the caller itself) claims calls from the counter until none
 * is left, and then gives its place back by decrementing a count of the places
 * out; the caller claims calls as well, then withdraws the board with the
 * seats nobody took, or takes back from the bottom of its deque the tokens
 * nobody stole, and waits for the count to reach 0, running in the meantime
 * the tasks it steals, so that a call nested in \f$ f( i ) \f$ on another
 * thread is helped. Since a thread publishes and withdraws its places in the
 * same call, the board and the deques hold only the places of jobs still
 * running, and a job never outlives the frame that holds it: no task is
 * allocated. A seat is taken by a compare-and-swap on the word of the board,
 * which holds the number of the publication besides the seats left, so that a
 * seat belongs to the job read with the word: a start costs one read and one
 * compare-and-swap on one line, against a look through the deques for a token.
 * `invoke( f , g )` pushes \f$ g \f$ as a task on the deque of the caller and
 * runs \f$ f \f$; then it takes \f$ g \f$ back and runs it, unless a thief
 * stole it, in which case it waits for \f$ g \f$ while stealing other tasks
 * from any deque (a random victim first, then all of them in turn), a join by
 * stealing any task, which is not the leapfrogging of Wagner and Calder, where
 * the joiner steals only from the thief of \f$ g \f$. Calls of `bulk()` and
 * `invoke()` nest to any depth, on any thread of the pool; a thread outside
 * the pool takes the place of the \f$ p \f$-th, one at a time (the others wait
 * for it on a mutex).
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
 * Since 0.2.0 a run may also never wait (see \ref theory_parallel_teams):
 * `try_run()` and `run_upto()` take no slot and wait for no mutex and no
 * worker; each worker has a state (busy, idle in its loop, held, or the
 * call of a run that it must make), and an admission turns \f$ p - 1 \f$
 * states from idle to held by a compare-and-swap under the lock of the
 * claims, then gives each its call, or lets them all go. A worker takes a
 * task or a call of `run()` only from the state idle, and puts back on its
 * deque a task that it stole while it was being held, so that a reserved
 * worker begins its call as soon as it sees it. A `Team` of \f$ q \f$
 * threads [see `split()`] gives out at most \f$ q - 1 \f$ tokens at once
 * and runs its runs as admissions under a mutex of its own; a thread
 * waits for that mutex and for idle workers only if it holds nothing of
 * any pool, i.e., no place, no call of a run of a team (a stack of the
 * runs of the teams, beside that of the pools) and no `ContextScope` that
 * holds it, and a held thread enters a pool as a thread inside a call of
 * another pool does, by rule (i) above. A worker that waits inside a call
 * is never reserved, so that a run never waits for a call that waits.
 *
 * Since 0.2.0, besides: (i) a team made from a team takes its tokens also
 * from the teams above it, a thread gives back the token of a job of a
 * team once it has made its share of the calls, and the caller of the job
 * publishes more places between its claims while tokens are free, so that
 * a running `bulk()` of a team widens; (ii) a group of tasks of a team
 * [see `Team::task_group`] is made by workers that hold tokens of the
 * team; (iii) `hold( k , f )` parks up to \f$ k - 1 \f$ idle workers, a
 * fourth state of a worker in which it sleeps, while \f$ f \f$ runs a
 * runtime with threads of its own; and (iv) in an `IsolationScope` [see
 * `Executor.h`] the waits of `bulk()`, `invoke()` and the runs steal no
 * task: the caller makes only the calls of its own job, and waits for
 * the others by pauses.
 *
 * With work \f$ W \f$ and depth \f$ D \f$, the work stealing runs in
 * expected time \f$ W / p + O( D ) \f$ (Blumofe and Leiserson), and a job of
 * `bulk()` of \f$ n \f$ calls of equal cost \f$ c \f$ in at most
 * \f$ n c / p + c + ( p - 1 ) \sigma / 2 \f$ after the wake-up,
 * \f$ \sigma \f$ the time of a seat or of a steal, since its \f$ h \f$
 * places are taken one at a time from one word or from the top of one deque
 * and each thread claims calls as soon as it holds one; a seat or a steal
 * costs one compare-and-swap, and so does a claim, on the line of the
 * job. A claim takes a run of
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
#include <stop_token>
#include <thread>
#include <type_traits>
#include <utility>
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
 /// \f$ p \f$-th is taken (since 0.2.0); the \f$ h \f$ places of the job
 /// are the seats of the board of the pool if no other job holds it (since
 /// 0.2.0), else tokens on the deque of the caller, whose room is made
 /// before the first is pushed, so that an allocation that throws leaves no
 /// token of the job, which lives in the frame of the call, behind it (since
 /// 0.2.0; see \ref theory_concurrent_exceptions)
 ///
 /// In pseudocode (a job of seats on the board, or of tokens on the deques
 /// of Chase and Lev, beyond the book), \f$ D_s \f$ the deque of the slot
 /// \f$ s \f$ of the caller, \f$ B \f$ the board, a word of its holder bit,
 /// the number \f$ g \f$ of its publication and its seats:
 /// \f[
 /// \class{pseudocode}{\begin{array}{r@{\quad}l}
 /// 1 & \textbf{procedure}\ \mathrm{bulk}( n , f ) \cr
 /// 2 & \quad \textbf{if}\ p = 1\ \textbf{or}\ n = 1\ \textbf{then}
 ///     \ \textbf{for}\ i \gets 0\ \textbf{to}\ n - 1\ \textbf{do}\ f( i );
 ///     \ \textbf{return} \cr
 /// 3 & \quad J \gets \text{a job on the stack};\ J.\mathit{next} \gets 0;
 ///     \ h \gets \min\{ p - 1 , n - 1 \};\ J.\mathit{out} \gets h \cr
 /// 4 & \quad \textbf{if}\ B \text{ not held and }
 ///     \mathrm{CAS}( B , ( 0 , g , 0 ) , ( 1 , g + 1 , 0 ) )\ \textbf{then}
 ///     \ \text{the job of } B \gets J;\ B \gets ( 1 , g + 1 , h )
 ///     \quad \triangleright\ \text{release} \cr
 /// 5 & \quad \textbf{else}\ \text{room for } h \text{ items in } D_s;
 ///     \ \text{push } h \text{ tokens of } J \text{ on } D_s \cr
 /// 6 & \quad \text{wake the threads that sleep};\ \mathrm{work}( J ) \cr
 /// 7 & \quad \textbf{if}\ J \text{ holds } B\ \textbf{then}\ ( \cdot ,
 ///     \cdot , r ) \gets \mathrm{exchange}( B , ( 0 , g + 1 , 0 ) );
 ///     \ J.\mathit{out} \gets J.\mathit{out} - r\quad \triangleright
 ///     \ \text{else take back from } D_s \text{ the tokens of } J
 ///     \text{ at its bottom} \cr
 /// 8 & \quad \textbf{while}\ J.\mathit{out} \ne 0\ \textbf{do}\ \text{steal }
 ///     \text{a task and run it, or pause} \cr
 /// 9 & \quad \text{throw again the first exception of the calls, if any} \cr
 /// 10 & \textbf{procedure}\ \mathrm{work}( J )\quad \triangleright
 ///     \ \text{also run by a thread with a seat or a token, which then}
 ///     \text{ decrements } J.\mathit{out} \cr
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

 /// the calls \f$ f( 0 ) , \ldots , f( p - 1 ) \f$ of `run()` if
 /// \f$ p - 1 \f$ workers of the pool are idle in their loop, which it
 /// reserves, and none otherwise; true if it made them (since 0.2.0). It
 /// never waits for a worker nor for a mutex, takes no slot of the pool,
 /// and makes no call where `run()` throws (a run nested in a call of the
 /// pool or in a run of the pool by `try_run()` or `run_upto()`, the runs
 /// of the pool taken); a call whose worker finds the token set is never
 /// made, and a call that waits for the others (at a barrier) must read the
 /// token, which the caller gives it, to return [see `run_upto()` for the
 /// pseudocode]
 /// \pre \f$ p \le \f$ `concurrency()`
 template< class F >
 ADS_LEVEL_TAG bool try_run( std::size_t p , F && f ,
			     std::stop_token token = {} );

 /// the calls \f$ f( i , w ) \f$, \f$ i < w \f$, of a run of the width
 /// \f$ w \f$ granted: \f$ p \f$ if \f$ p - 1 \f$ workers of the pool are
 /// idle in their loop, otherwise 1 (the call \f$ f( 0 , 1 ) \f$ on the
 /// caller) if `how` is `alone` and 0 (no call) if it is `refuse`; returns
 /// \f$ w \f$, 0 also if `token` is set first (since 0.2.0). The width is
 /// fixed when the run is admitted and never waited for, and the refusals
 /// are those of `try_run()`; a run of a team the same, on its team. The
 /// admission holds the idle workers, by a compare-and-swap of the state
 /// of each from idle, and then gives each its call, or lets them all go
 /// if they are fewer than \f$ p - 1 \f$, all under the lock of the claims;
 /// a worker held or reserved takes no task (one that it stole meanwhile
 /// goes back on its deque), so that the \f$ p - 1 \f$ calls begin as soon
 /// as their workers see them
 ///
 /// In pseudocode (beyond the book), \f$ m \f$ the mutex of the runs of
 /// the team (of the pool for its own runs) and \f$ \sigma_s \f$ the state
 /// of the worker \f$ s \f$: busy, idle, held, or a call to make:
 /// \f[
 /// \class{pseudocode}{\begin{array}{r@{\quad}l}
 /// 1 & \textbf{function}\ \mathrm{runUpto}( p , f , \mathit{how} ,
 ///     \mathit{tok} ) \cr
 /// 2 & \quad \textbf{if}\ \mathit{tok} \text{ is set}\ \textbf{then}
 ///     \ \textbf{return}\ 0 \cr
 /// 3 & \quad \textbf{if}\ p \le 1\ \textbf{then}\ \textbf{for}\ i
 ///     \gets 0\ \textbf{to}\ p - 1\ \textbf{do}\ f( i , 1 );
 ///     \ \textbf{return}\ p \cr
 /// 4 & \quad \textbf{if}\ \text{the caller is in a run of the team, or}
 ///     \text{ in a call of the pool for its own runs}\ \textbf{then}
 ///     \ \textbf{goto}\ 11 \cr
 /// 5 & \quad \textbf{if}\ \textbf{not}\ \mathrm{tryLock}( m )
 ///     \ \textbf{then}\ \textbf{goto}\ 11 \cr
 /// 6 & \quad \text{under the lock of the claims: } \sigma_s \gets
 ///     \text{held for each idle } s \text{ until } p - 1;\ \textbf{if}
 ///     \text{ fewer then } \sigma_s \gets \text{idle};\ \mathrm{unlock}(
 ///     m );\ \textbf{goto}\ 11 \cr
 /// 7 & \quad \textbf{else}\ \sigma_s \gets \text{the call } i \text{ of
 ///     the run},\ i = 1 , \ldots , p - 1;\ \text{wake the threads that }
 ///     \text{sleep} \cr
 /// 8 & \quad f( 0 , p );\ \textbf{while}\ \text{a call has not returned}
 ///     \ \textbf{do}\ \text{steal a task and run it (on a slot of the}
 ///     \text{ pool), or pause} \cr
 /// 9 & \quad \mathrm{unlock}( m );\ \text{throw again the first}
 ///     \text{ exception of the calls, if any} \cr
 /// 10 & \quad \textbf{return}\ p \cr
 /// 11 & \quad \textbf{if}\ \mathit{how} = \mathrm{alone}\ \textbf{then}
 ///     \ f( 0 , 1 );\ \textbf{return}\ 1\ \textbf{else return}\ 0 \cr
 /// 12 & \textbf{procedure}\ \mathrm{worker}( s )\quad \triangleright
 ///     \ \text{in its loop, idle} \cr
 /// 13 & \quad \textbf{if}\ \sigma_s \text{ is the call } i \text{ of a
 ///     run}\ \textbf{then}\ \sigma_s \gets \text{busy};
 ///     \ \textbf{if}\ \mathit{tok} \text{ is not set}\ \textbf{then}
 ///     \ f( i , p );\ \text{count it};\ \sigma_s \gets \text{idle} \cr
 /// 14 & \quad \textbf{else if}\ \sigma_s = \text{idle}\ \textbf{then}
 ///     \ \text{take a task};\ \textbf{if}\ \mathrm{CAS}( \sigma_s ,
 ///     \text{idle} , \text{busy} )\ \textbf{then}\ \text{run it};
 ///     \ \sigma_s \gets \text{idle}\ \textbf{else}\ \text{push it back}
 /// \end{array}}
 /// \f]
 /// \pre \f$ p \le \f$ `concurrency()`
 template< class F >
 ADS_LEVEL_TAG std::size_t run_upto( std::size_t p , F && f ,
				     RunFallback how = RunFallback::alone ,
				     std::stop_token token = {} );

 /// a team of at most \f$ q \f$ threads of the pool [see the concept
 /// `QuotaExecutor` in `Executor.h`] (since 0.2.0)
 class Team;

 /// a team of at most \f$ q \f$ threads of the pool, which must outlive it
 /// (since 0.2.0)
 /// \pre \f$ 1 \le q \le \f$ `concurrency()`
 [[nodiscard]] Team split( std::size_t q );

 /// a group of tasks on the pool [see the concept `TaskExecutor` in
 /// `Executor.h`]: its tasks are made by the workers idle in their loop
 /// and by the thread that waits for the group, which makes only the tasks
 /// of this group (since 0.2.0)
 class task_group;

 /// the call \f$ f( w ) \f$, and its result, with \f$ w - 1 \f$ workers of
 /// the pool held for its time (since 0.2.0): \f$ w \le k \f$ counts the
 /// caller and the workers idle in their loop that it finds at once, at
 /// most \f$ k - 1 \f$, which it parks, so that they sleep and take no
 /// task, no seat and no call of a run until \f$ f \f$ returns (or
 /// throws), while \f$ f \f$ runs a runtime that starts \f$ w - 1 \f$
 /// threads of its own (the threads of an engine, a region of OpenMP); it
 /// waits for no worker and for no mutex, and a run admitted meanwhile
 /// finds the parked workers taken
 /// \pre \f$ k \ge 1 \f$
 template< class F >
 ADS_LEVEL_TAG std::invoke_result_t< F & , std::size_t > hold( std::size_t k ,
							      F && f );

/*--------------------------------------------------------------------------*/
 private:
 /// a task: the function that runs it
 struct Task
 {
  void ( *run )( Task * ) noexcept;  ///< runs the task given
  };

 /// the deque of a thread, on lines of its own, with the state of its
 /// worker, which only the worker and, under the lock of the claims, an
 /// admission of a run write
 struct alignas( 128 ) Slot
 {
  WorkStealingDeque< Task * > deque{ 256 };  ///< the tasks of the thread
  std::uint64_t seed = 0;  ///< the state of its choice of the victims
  /// `kBusy`, `kIdle`, `kHeld`, or the run whose call it must make
  std::atomic< std::uintptr_t > state{ kIdle };
  std::size_t index = 0;  ///< the call of that run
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

 /// a run whose workers were reserved [see `gang()`], in the frame of its
 /// caller: the function that makes a call, its context, the token whose
 /// stop leaves the calls not begun undone (none if `nullptr`), the key of
 /// its runs, which its calls see as the run they are in, and the calls of
 /// the workers returned
 struct GangJob
 {
  void ( *call )( void * , std::size_t ) = nullptr;  ///< makes one
  void * ctx = nullptr;                             ///< its function
  const std::stop_token * stop = nullptr;           ///< its token, if any
  const void * key = nullptr;  ///< its team, or the pool for its own runs
  std::atomic< std::size_t > done{ 0 };  ///< the calls of workers back
  };

 /// the state of a worker [see `Slot::state`]: making a task or a call,
 /// idle in its loop, held by an admission that reserves workers, or else
 /// the address of the `GangJob` whose call it must make
 static constexpr std::uintptr_t kBusy = 0;    ///< making something
 static constexpr std::uintptr_t kIdle = 1;    ///< idle in its loop
 static constexpr std::uintptr_t kHeld = 2;    ///< held by an admission
 static constexpr std::uintptr_t kParked = 3;  ///< parked by `hold()`

 /// \f$ w \f$ workers idle in their loop reserved for the run `j`, the
 /// calls \f$ 1 , \ldots , w \f$ given to them, under the lock of the
 /// claims; false, with none reserved, if fewer are idle
 bool reserve( GangJob & j , std::size_t w );

 /// the call reserved for the worker s made
 void gangCall( std::size_t s );

 /// at most \f$ m \f$ workers idle in their loop parked [see `hold()`],
 /// under the lock of the claims; their number
 std::size_t park( std::size_t m );

 /// \f$ m \f$ workers parked by `park()` let go, under the lock of the
 /// claims, and woken
 void unpark( std::size_t m ) noexcept;

 /// gives back, at the end of `hold()`, the workers that it parked (and the
 /// tokens of its team)
 class Unpark;

 /// the runs of the teams [see `gang()`] meet a refusal by throwing
 /// (`run()` of a team), by making no call (`try_run()`, `run_upto()` with
 /// `refuse`), or by the call \f$ f( 0 , 1 ) \f$ on the caller
 /// (`run_upto()` with `alone`)
 enum class Gang : unsigned char { kWait , kRefuse , kAlone };

 /// the run of \f$ p \f$ calls \f$ f( i , w ) \f$ of the team `key`
 /// (the pool, for `try_run()` and `run_upto()` of the pool) whose runs
 /// are one at a time under `one`, refused by `how`; the width granted
 template< class F >
 ADS_LEVEL_TAG std::size_t gang( std::mutex & one , const void * key ,
				 std::size_t p , F & f , Gang how ,
				 const std::stop_token & token );

 /// the job of `bulk()` with \f$ h \f$ tokens, for \f$ n \f$ calls on
 /// \f$ h + 1 \f$ threads at most (\f$ h \ge 1 \f$ for the pool); for a
 /// team (`kTeam`), its \f$ h \f$ tokens taken by its caller, each
 /// given back by the thread that runs its place once its share is made,
 /// and more places published between the claims of the caller when
 /// tokens of the team are free; inlined so that `bulk()` keeps the code of
 /// its job in its own body
 template< class F , bool kTeam = false >
 ADS_ALWAYS_INLINE void spread( std::size_t n , F & f , std::size_t h ,
				Team * team = nullptr );

 /// true if the running thread holds no place of any pool, is not the
 /// caller of a run of a team, and no scope holds it [see `ContextScope`
 /// in `Executor.h`]: the only thread that may wait for a mutex of a pool,
 /// or for its workers
 [[nodiscard]] static bool unheld( void ) noexcept {
  return( ( top().pool == nullptr ) && waits() );
  }

 /// `unheld()` on a thread that holds no place of any pool
 [[nodiscard]] static bool waits( void ) noexcept {
  return( ( detail::runsTop() == nullptr ) && ! detail::scopeHeld() );
  }

 /// true if the running thread is the caller of a run of the team `key`
 /// that has not returned, also below other calls
 [[nodiscard]] static bool inRun( const void * key ) noexcept {
  for( const detail::runtime::RunEntry * r = detail::runsTop() ; r != nullptr ;
       r = r->below )
   if( r->team == key )
    return( true );
  return( false );
  }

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

 /// a seat taken in the job of the board, and the job, or `nullptr` if
 /// the board has no seat left
 Task * join( void ) noexcept;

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

 /// claims a call of the open run for the worker s and makes it; false if
 /// none was left, or if the worker was reserved meanwhile
 bool claim( std::size_t s );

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

 /// the host of a group of tasks on the pool: the lock of the groups and
 /// the list of the groups with tasks to make if `listed` (else the group
 /// has its own lock and no worker looks for its tasks), and the memory of
 /// the tasks in any case
 [[nodiscard]] detail::TaskGroupCore::Host groupHost( bool listed ) noexcept {
  using Host = detail::TaskGroupCore::Host;
  if( listed )
   return( Host{ &f_groupLock , &groupFilled , &groupEmptied , this ,
		 &groupAlloc ,
		  &groupFree } );
  return(
    Host{ nullptr , nullptr , nullptr , nullptr , &groupAlloc , &groupFree } );
  }

 /// true if the running thread is inside a call of the pool: one of its
 /// workers, or a thread in a call of `bulk()`, `invoke()` or `run()` that
 /// has not returned, also below a call of another pool, or the caller of
 /// a run of the pool by `try_run()` or `run_upto()`, where a run of
 /// \f$ p > 1 \f$ calls could wait forever for the workers that it holds,
 /// or for the run that holds them
 [[nodiscard]] bool runNestedInACallOfThisPool( void ) const noexcept {
  return( ( onStack() != nullptr ) || inRun( this ) );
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
   return( detail::runtime::here().pools );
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
 /// the run below and the states of the workers, for a few stores (one
 /// pass over the workers to reserve them), never across a wait, a
 /// notification that blocks or a call of the user (`claim()` releases it
 /// before it makes the call)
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

 /// the board of the jobs of `bulk()`: bit 63 set while a caller holds it,
 /// its seats left in the low `kSeatBits` bits and the number of its
 /// publication in the bits between, which makes a seat taken by a
 /// compare-and-swap belong to the job read with the word; on a line of
 /// its own, which the looking workers read
 alignas( 64 ) std::atomic< std::uint64_t > f_board{ 0 };
 std::atomic< Task * > f_boardJob{ nullptr };  ///< the job on the board

 static constexpr unsigned kSeatBits = 20;  ///< the bits of the seats
 /// the most seats of a job on the board, and the mask of the seats
 static constexpr std::uint64_t kSeats =
   ( std::uint64_t( 1 ) << kSeatBits ) - 1;
 static constexpr std::uint64_t kBoardHeld = std::uint64_t( 1 ) << 63;
 };  // end( class ThreadPool )

/*--------------------------------------------------------------------------*/
/*------------------------- CLASS ThreadPool::Team -------------------------*/
/*--------------------------------------------------------------------------*/

/// a team of at most \f$ q \f$ threads of a pool, an executor on its
/// threads (since 0.2.0): its `bulk()` and `invoke()` give out at most
/// \f$ q - 1 \f$ tokens at once, taken from a count of the team by a
/// compare-and-swap before they are pushed (the calls left to a caller that
/// finds none free are made on it, as on a pool of one thread), so that a
/// computation of one caller on the team uses at most \f$ q \f$ threads of
/// the pool, nested calls on the team included; and its runs are its own,
/// one at a time under a mutex of the team, so that the runs of two teams
/// go on at once. A thread that runs a token of a job of `bulk()` gives it
/// back as soon as it has made its share of the calls, before the job
/// returns, and the caller of the job, between its claims, publishes more
/// places of the job when it finds tokens of the team free and calls left
/// to claim, so that a running `bulk()` widens when another computation of
/// the team returns its tokens; a job of a caller on a slot of the pool
/// [see `bulk()` of the pool] is made also with no token, and may widen
/// later, while a caller outside the pool that finds no token free makes the
/// calls alone, as before. A team made from a team (`split( q )`, a nested
/// team) takes each of its tokens also from every team above it, so that
/// the computations of the nested teams together use at most the quota of
/// each team above them. A run of \f$ p \f$ calls reserves \f$ p - 1 \f$
/// workers of the pool idle in their loop, as `run_upto()` of the pool, so
/// that every call begins without waiting for a task or for another run,
/// also when the run is opened in a call or a task of the pool
/// (\ref theory_parallel_teams). A run of a team inside a run of the same
/// team is refused at every level of the contracts (by `try_run()` and
/// `run_upto()` with no call, or the call \f$ f( 0 , 1 ) \f$), as is a run
/// that would wait for the mutex of the team or for idle workers on a
/// thread that holds a place of a pool, is the caller of a run of a team,
/// or is held by a `ContextScope`: only a thread that holds nothing of any
/// pool may wait for them. A team is a view: it holds no thread and no
/// slot, its jobs run on the deques of the pool, the teams of one pool may
/// overlap in their quotas, and they share the workers by the reservations
/// of their runs. The pool must outlive the team, a team the teams made
/// from it, and a team its calls
class ThreadPool::Team
{
 public:
 /// a team of at most \f$ q \f$ threads of `pool`
 /// \pre \f$ 1 \le q \le \f$ `pool.concurrency()`
 ADS_LEVEL_TAG Team( ThreadPool & pool , std::size_t q )
     : f_pool( pool ) , f_q( q ) {
  ADS_PRE( ( q >= 1 ) && ( q <= pool.concurrency() ) );
  }
 /// a team of at most \f$ q \f$ threads of the team `parent`, whose
 /// tokens it takes also from `parent` and from the teams above it (since
 /// 0.2.0)
 /// \pre \f$ 1 \le q \le \f$ `parent.concurrency()`
 ADS_LEVEL_TAG Team( Team & parent , std::size_t q )
     : f_pool( parent.f_pool ) , f_q( q ) , f_parent( &parent ) {
  ADS_PRE( ( q >= 1 ) && ( q <= parent.concurrency() ) );
  }
 /// no copy, since the calls refer to it
 Team( const Team & ) = delete;
 /// no copy, since the calls refer to it
 Team & operator=( const Team & ) = delete;

 /// the quota \f$ q \f$ of the team
 [[nodiscard]] std::size_t concurrency( void ) const { return( f_q ); }

 /// the pool of the team
 [[nodiscard]] ThreadPool & pool( void ) const { return( f_pool ); }

 /// the team of which the team was made, `nullptr` for a team of the pool
 /// (since 0.2.0)
 [[nodiscard]] Team * parent( void ) const { return( f_parent ); }

 /// a team of at most \f$ q \f$ threads of this one, nested in its quota
 /// and in those of the teams above it (since 0.2.0)
 /// \pre \f$ 1 \le q \le \f$ `concurrency()`
 [[nodiscard]] Team split( std::size_t q ) { return( Team( *this , q ) ); }

 /// the calls \f$ f( 0 ) , \ldots , f( n - 1 ) \f$ on at most
 /// \f$ \min\{ n , q \} \f$ threads of the pool, the caller and those of
 /// the tokens of the team not given out, returning when all have
 /// returned; on the caller alone, one after the other, if every token is
 /// given out and the caller holds no slot of the pool, and otherwise
 /// widening as tokens are given back (since 0.2.0)
 template< class F >
 void bulk( std::size_t n , F && f );

 /// the calls `f()` and `g()`, in parallel if a token of the team is free,
 /// and otherwise `f()` then `g()` on the caller
 template< class F , class G >
 void invoke( F && f , G && g );

 /// the lock of the data shared by the workers of `run()`
 using lock_type = std::mutex;

 /// the calls \f$ f( 0 ) , \ldots , f( p - 1 ) \f$ of long-lived workers,
 /// as `run()` of the pool, on \f$ p - 1 \f$ workers idle in their loop,
 /// which it reserves; it waits for the mutex of the team and for the idle
 /// workers only on a thread that holds nothing of any pool (no place, no
 /// run of a team, no `ContextScope` that holds it), and otherwise finds
 /// them at once or is refused
 /// \pre \f$ p \le q \f$
 /// \pre for \f$ p > 1 \f$, the caller is not the caller of a run of the
 /// team, nor in a call of such a run, checked at every level of the
 /// contracts; on a thread that holds something of a pool, the mutex of
 /// the team and \f$ p - 1 \f$ idle workers are found at once, checked at
 /// every level of the contracts
 template< class F >
 ADS_LEVEL_TAG void run( std::size_t p , F && f );

 /// `try_run()` of the pool on the team
 /// \pre \f$ p \le q \f$
 template< class F >
 ADS_LEVEL_TAG bool try_run( std::size_t p , F && f ,
			     std::stop_token token = {} );

 /// `run_upto()` of the pool on the team
 /// \pre \f$ p \le q \f$
 template< class F >
 ADS_LEVEL_TAG std::size_t run_upto( std::size_t p , F && f ,
				     RunFallback how = RunFallback::alone ,
				     std::stop_token token = {} );

 /// `hold()` of the pool on the team (since 0.2.0): the \f$ w - 1 \f$
 /// workers parked are also tokens of the team, and of the teams above
 /// it, taken for the time of \f$ f \f$, so that \f$ w \le \min\{ k , q
 /// \} \f$ and the jobs of the team give out fewer tokens meanwhile
 /// \pre \f$ k \ge 1 \f$
 template< class F >
 ADS_LEVEL_TAG std::invoke_result_t< F & , std::size_t > hold( std::size_t k ,
							      F && f );

 /// a group of tasks on the team [see the concept `TaskExecutor` in
 /// `Executor.h`]: its tasks are made by workers of the pool that hold a
 /// token of the team, at most \f$ q - 1 \f$ at once together with the
 /// jobs of the team, and by the thread that waits for the group, which
 /// makes only the tasks of this group (since 0.2.0)
 class task_group;

/*--------------------------------------------------------------------------*/
 private:
 friend class ThreadPool;

 /// at most \f$ h \f$ tokens taken on this team alone, those free; their
 /// number
 [[nodiscard]] std::size_t take( std::size_t h ) noexcept {
  std::size_t c = f_tokens.load( std::memory_order_relaxed );
  for( ; ; ) {
   const std::size_t k = std::min( h , f_q - 1 - c );
   if( k == 0 )
    return( 0 );
   if( f_tokens.compare_exchange_weak( c , c + k ,
				       std::memory_order_relaxed ) )
    return( k );
   }
  }

 /// at most \f$ h \f$ tokens taken on the team and on every team above
 /// it, those free on all of them; their number. Each team takes what it
 /// can and asks the one above for as many, giving back what that one
 /// does not grant, so that the tokens out of a team are always at least
 /// those out of the teams made from it
 [[nodiscard]] std::size_t reserve( std::size_t h ) noexcept {
  const std::size_t k = take( h );
  if( ( k == 0 ) || ( f_parent == nullptr ) )
   return( k );
  const std::size_t g = f_parent->reserve( k );
  if( g < k )
   f_tokens.fetch_sub( k - g , std::memory_order_relaxed );
  return( g );
  }

 /// \f$ k \f$ tokens given back to the team and to every team above it
 void release( std::size_t k ) noexcept {
  for( Team * t = this ; t != nullptr ; t = t->f_parent )
   t->f_tokens.fetch_sub( k , std::memory_order_relaxed );
  }

 /// true if no token of the team itself is free, read without a lock (the
 /// teams above it are asked by `reserve()`)
 [[nodiscard]] bool full( void ) const noexcept {
  return( f_tokens.load( std::memory_order_relaxed ) + 1 >= f_q );
  }

 /// the tokens taken by a call, given back at its end
 class Tokens
 {
  public:
  Tokens( Team & t , std::size_t h ) noexcept : f_t( t ) , f_h( h ) { }
  Tokens( const Tokens & ) = delete;
  Tokens & operator=( const Tokens & ) = delete;
  ~Tokens() { f_t.release( f_h ); }

  private:
  Team & f_t;
  std::size_t f_h;
  };

 ThreadPool & f_pool;                       ///< the pool
 std::size_t f_q;                           ///< the quota
 Team * f_parent = nullptr;                 ///< the team above, if any
 std::atomic< std::size_t > f_tokens{ 0 };  ///< the tokens given out
 std::mutex f_runOne;                       ///< one run at a time
 };  // end( class ThreadPool::Team )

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
     : f_pool( pool ) , f_core( pool.groupHost( pool.concurrency() > 1 ) ) { }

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

/*--------------------------------------------------------------------------*/
/*------------------- CLASS ThreadPool::Team::task_group -------------------*/
/*--------------------------------------------------------------------------*/

/// a group of tasks on a team (since 0.2.0): its tasks wait in a list of
/// the group, as those of a group of the pool, but no worker takes them
/// from there; `run( f )`, once the task is in the list, takes a token of
/// the team (and of the teams above it) if one is free, and hands the pool
/// a *carrier* that holds it, a task of a hidden group of the pool, which a
/// worker idle in its loop takes as it takes the tasks of a group of the
/// pool. A carrier makes the tasks of the list until none is left, then
/// gives its token back and looks at the list once more, taking a token
/// again if a task has come meanwhile; so that the workers that make tasks
/// of the groups and of the jobs of a team are at most \f$ q - 1 \f$, those
/// of its tokens, and a task handed while a token is free, or while a
/// carrier of the group is at work, is made by a worker. The thread that
/// waits for the group, which holds no token (it is the \f$ q \f$-th
/// thread), makes the tasks left in the list, and only those, as on the
/// pool, so that a task handed while the tokens of the team are all out
/// (e.g., to its jobs) is made by a carrier of the group or by the wait.
/// The group takes no slot of the pool and no lock but its own and that of
/// the groups of the pool; a team of one thread, or a pool of one, has no
/// carrier, and the thread that waits makes every task
///
/// In pseudocode (beyond the book), \f$ L_g \f$ the list of the tasks to
/// make of the group \f$ g \f$ of the team \f$ T \f$ and \f$ C \f$ the
/// hidden group of its carriers:
/// \f[
/// \class{pseudocode}{\begin{array}{r@{\quad}l}
/// 1 & \textbf{procedure}\ \mathrm{runInTeamGroup}( g , f ) \cr
/// 2 & \quad \text{append } f \text{ to } L_g;\ \textbf{if}\ \text{a token}
///     \text{ of } T \text{ is taken then hand } C \text{ a carrier that}
///     \text{ holds it} \cr
/// 3 & \textbf{procedure}\ \mathrm{carry}( g )\quad \triangleright\ \text{a}
///     \text{ task of } C \text{, made by a worker} \cr
/// 4 & \quad \textbf{loop} \cr
/// 5 & \qquad \textbf{while}\ L_g \ne \emptyset\ \textbf{do}
///     \ \mathrm{make}( g , \text{the first of } L_g ) \cr
/// 6 & \qquad \text{give the token back to } T;\ \textbf{if}\ L_g =
///     \emptyset\ \textbf{or not}\ \text{a token of } T \text{ is taken}
///     \ \textbf{then return}
/// \end{array}}
/// \f]
class ThreadPool::Team::task_group
    : public detail::TaskGroupFace< ThreadPool::Team::task_group >
{
 public:
 /// a group on the team, which must outlive it
 explicit task_group( Team & team );

 /// the tasks not begun dropped, those running waited for and their
 /// exceptions dropped, then the carriers that are still at their end
 ~task_group() {
  f_core.finish();
  f_carrier.finish();
  }

 /// `wait()` of the group [see `detail::TaskGroupFace`], and then the
 /// carriers that are still at their end, whose memory goes back
 void wait( void ) {
  detail::TaskGroupFace< task_group >::wait();
  f_carrier.wait();
  }

 private:
 friend class detail::TaskGroupFace< task_group >;

 detail::TaskGroupCore & core( void ) { return( f_core ); }
 const detail::TaskGroupCore & core( void ) const { return( f_core ); }

 /// a carrier handed to the pool, if a token of the team is free
 void ticket( void );

 /// a token of the team held by a carrier, given back at the latest when
 /// the carrier ends, also if it is dropped before it is made
 class Lease
 {
  public:
  explicit Lease( Team * t ) noexcept : f_t( t ) { }
  Lease( Lease && o ) noexcept : f_t( std::exchange( o.f_t , nullptr ) ) { }
  Lease & operator=( Lease && ) = delete;
  ~Lease() { drop(); }

  /// the token given back, if held
  void drop( void ) noexcept {
   if( f_t != nullptr )
    std::exchange( f_t , nullptr )->release( 1 );
   }

  /// a token of `t` taken again, if one is free; true if taken
  bool retake( Team & t ) noexcept {
   if( t.reserve( 1 ) == 0 )
    return( false );
   f_t = &t;
   return( true );
   }

  private:
  Team * f_t;  ///< the team of the token held, `nullptr` for none
  };

 /// the tasks of the group made by a carrier, which holds the token `l`
 void carry( Lease & l );

 Team & f_team;                    ///< the team
 bool f_carried;                   ///< carriers may be handed to the pool
 detail::TaskGroupCore f_carrier;  ///< the carriers, a group of the pool
 detail::TaskGroupCore f_core;     ///< the state of the group
 };  // end( class ThreadPool::Team::task_group )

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
