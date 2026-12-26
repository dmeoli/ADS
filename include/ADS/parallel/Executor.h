/*--------------------------------------------------------------------------*/
/*---------------------------- File Executor.h -----------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * The layer of execution of the parallel algorithms of ADS, beyond the
 * book: an executor runs the calls \f$ f( 0 ) , \ldots , f( n - 1 ) \f$ of a
 * function \f$ f \f$ on its threads and returns when all have returned
 * (`bulk( n , f )`), and tells how many threads it has (`concurrency()`).
 * The parallel algorithms of ADS take one as their first argument, while the
 * sequential ones, which take none, stay what they are. The executors are
 * `Sequential`, which runs the calls in order on the calling thread,
 * `ThreadPool` [see `ThreadPool.h`], the pool of ADS on `std::thread` with a
 * deque of work stealing per thread, and, when their libraries are there,
 * `FastFlowExecutor`, `OpenMPExecutor` and `TBBExecutor` [see
 * `FastFlowExecutor.h`, `OpenMPExecutor.h` and `TBBExecutor.h`], the same
 * calls on the threads of FastFlow, of OpenMP and of oneTBB. An executor may
 * also have `invoke( f , g )`, which runs \f$ f \f$ and \f$ g \f$ in
 * parallel; the others get it from `bulk()`.
 *
 * The calls of `bulk()` are tasks: a thread may run several of them, one
 * after the other, so that a call that waits for another one may never see
 * it start. A program of long-lived workers that talk to each other (the
 * workers of a parallel search, each with its own queue and its inbox)
 * needs instead `run( p , f )`, whose \f$ p \f$ calls
 * \f$ f( 0 ) , \ldots , f( p - 1 ) \f$ all begin, each on a thread of the
 * executor that holds no other one, and run at the same time on
 * \f$ p \f$ distinct threads unless one returns before the others have
 * begun, and a lock for the data that
 * they share, `lock_type` (the concept `WorkerExecutor`), which is Lockable
 * (`try_lock()` as well, for a worker that skips a busy section):
 * `Sequential` runs one worker, the others as many as they have threads,
 * and `isRunCaller()` tells a worker whether it runs on the thread that
 * called `run()` (see \ref theory_parallel_workers). Every back-end keeps
 * the promise of `run()`, oneTBB too, whose tasks do not run at the same
 * time by themselves [see `TBBExecutor.h`], and at the level 3 of the
 * contracts each call waits before its body until all \f$ p \f$ have
 * begun, so that a run whose calls cannot all begin (e.g., on a pool whose
 * workers are not idle) throws `contract_violation` after
 * `ADS_RUN_WITNESS_MS` milliseconds instead of waiting forever. The
 * channels between the workers, the farm with feedback and the mailbox with
 * the detection of the termination are built on these [see `Channels.h`,
 * `Farm.h` and `Mailbox.h`].
 *
 * On these the header builds the patterns that the algorithms share, each a
 * function of the executor:
 *
 * - `parallelInvoke( ex , f , g )`, the fork and join of two calls;
 * - `parallelFor( ex , first , last , f )` and
 *   `parallelForBlocks( ex , first , last , f )`, the loop over
 *   \f$ [ \mathit{first} , \mathit{last} ) \f$ cut into blocks of at least
 *   \f$ g \f$ indices (the grain), which the threads claim from a counter (one
 *   at a time, or in runs on the pool), so that a faster thread takes more
 *   blocks (the dynamic schedule); the second gives \f$ f \f$ a whole block,
 *   `f( lo , hi )`, which lets the compiler vectorize its loop;
 * - `parallelReduce( ex , first , last , id , f , op )`, the reduction of
 *   the blocks by `f( lo , hi )` into partial results, combined by
 *   \f$ \oplus \f$ (`op`) in the order of the blocks, and
 *   `parallelForMin( ex , first , last , id , f )`, the loop of the calls
 *   `f( i )` with the least of their values and its first index;
 * - `parallelInclusiveScan()` and `parallelExclusiveScan()`, the prefix
 *   sums by an associative \f$ \oplus \f$, in one pass over the memory.
 *
 * The blocks depend only on the number of indices, on the grain and on the
 * most blocks \f$ \bar{B} \f$ of the call, never on the number of threads: at
 * most \f$ \bar{B} \f$ of them (`kBlocks` = 4096 by default), each of at
 * least \f$ g \f$ indices. The partition is fine, so that hundreds of
 * threads find blocks to take, while the unit of claim is not the block:
 * the pool [see `ThreadPool.h`] claims runs of consecutive calls, so that a
 * loop of \f$ B \f$ blocks on \f$ p \f$ threads makes
 * \f$ O( p \log( B / p ) ) \f$ claims rather than \f$ B \f$. A loop whose
 * calls cost very different times, e.g., one on the nodes of a frontier of
 * a graph, passes a smaller grain for a finer balance. The partial results
 * of a reduction, one per block on a line of its own, are combined by a
 * tree of two levels that depends only on their number \f$ B \f$: those of
 * each group of `kReduceFan` = 64 consecutive blocks from the first, in
 * parallel, and then the groups from `id`, in their order (a plain fold
 * when \f$ B \le 64 \f$). Hence a reduction gives the same result on every
 * executor, `Sequential` included, also with an operation that is
 * associative only up to rounding, e.g., the sum of doubles; that result is
 * the sum by blocks and groups, not the one of `std::accumulate()`.
 *
 * The prefix sums are those of Merrill and Garland, written for the
 * processors instead of the graphics cards: the input is cut into tiles of
 * about 64 KB, which the threads claim in increasing order from a counter.
 * A thread reduces its tile \f$ c \f$ into its aggregate \f$ a_c \f$ (the
 * tile then stays in its cache), publishes it, and looks back at the tiles
 * before it: from \f$ c - 1 \f$ down, it adds on the left the aggregate of
 * each tile that has published only that, and stops at the first one that
 * has published its inclusive prefix
 * \f$ P_{c'} = x_0 \oplus \cdots \oplus x_{\mathrm{end}( c' )} \f$, so that
 * \f[
 *   P_{c - 1} = P_{c'} \oplus a_{c' + 1} \oplus \cdots \oplus a_{c - 1} ;
 * \f]
 * then it publishes \f$ P_c = P_{c - 1} \oplus a_c \f$ and writes the
 * prefixes of its tile, reading it again from the cache. The input is read
 * from the memory once and the output written once, \f$ 2 n \f$ moves, where
 * the scan in two passes of Blelloch (the reduction of the blocks, then
 * their scan) reads the input twice, \f$ 3 n \f$. A tile waits only for
 * tiles claimed before it, which threads that are running hold; the first
 * tile not done has no tile to wait for, so that the scan always ends, on
 * any executor. The look-back reads \f$ O( 1 ) \f$ tiles on average when the
 * threads go at the same pace, and at most \f$ c \f$. Its grouping of the
 * aggregates depends on which tiles had published, which changes nothing
 * when \f$ \oplus \f$ is exactly associative (`exact_associative`, e.g.,
 * the sums of integers, the least and the largest value) but may change the
 * last bits of a sum of doubles from run to run; for the other operations
 * the scan is therefore chained (the StreamScan of Yan, Long and Zhang):
 * tile \f$ c \f$ waits for the inclusive prefix of tile \f$ c - 1 \f$, so
 * that always \f$ P_c = P_{c - 1} \oplus a_c \f$, and the scan gives on
 * every executor, `Sequential` included, the values of the sequential scan
 * by tiles. The chain costs one transfer of a line per tile, about
 * \f$ 10^5 \f$ of them for \f$ 10^9 \f$ doubles, while the reduction of
 * the tiles still runs in parallel.
 *
 * The algorithms take \f$ O( W / p + D ) \f$ time on \f$ p \f$ threads for
 * work \f$ W \f$ and depth \f$ D \f$, with the dynamic schedule within a
 * factor of 2 of the best when the blocks are many more than the threads
 * (the greedy schedule of Graham); the reduction and the scans have
 * \f$ W = O( n ) \f$, and \f$ D = O( n / B + 64 + B / 64 ) \f$ for the
 * reduction of \f$ B \f$ blocks, \f$ D = O( n / B + B ) \f$ for the scans
 * of \f$ B \f$ tiles.
 *
 * The contracts [see `Contract.h`]: \f$ f \f$ may run on any thread, and its
 * calls on distinct indices must not race; an exception thrown by a call
 * stops the claim of new blocks and is thrown again by the algorithm, after
 * the calls already started have returned; \f$ \oplus \f$ is associative.
 * The patterns are defined in `Executor.tpp`.
 *
 * \see R. L. Graham, Bounds on multiprocessing timing anomalies, SIAM
 *      Journal on Applied Mathematics 17(2), 416-429, 1969,
 *      doi:10.1137/0117039
 * \see R. P. Brent, The parallel evaluation of general arithmetic
 *      expressions, Journal of the ACM 21(2), 201-206, 1974,
 *      doi:10.1145/321812.321815
 * \see G. E. Blelloch, Prefix sums and their applications, Technical
 *      Report CMU-CS-90-190, Carnegie Mellon University, 1990
 * \see D. Merrill, M. Garland, Single-pass parallel prefix scan with
 *      decoupled look-back, Technical Report NVR-2016-002, NVIDIA, 2016
 * \see S. Yan, G. Long, Y. Zhang, StreamScan: fast scan algorithms for GPUs
 *      without global barrier synchronization, ACM SIGPLAN Symposium on
 *      Principles and Practice of Parallel Programming (PPoPP), 229-238,
 *      2013, doi:10.1145/2442516.2442539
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

#ifndef __ADS_Executor
 #define __ADS_Executor
/* self-identification: #endif constant */

/*--------------------------------------------------------------------------*/
/*------------------------------ INCLUDES ----------------------------------*/
/*--------------------------------------------------------------------------*/

#include "ADS/Contract.h"
#include "ADS/concurrent/impl/Spin.tpp"

#include <algorithm>
#include <atomic>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <functional>
#include <iterator>
#include <memory>
#include <mutex>
#include <optional>
#include <type_traits>
#include <utility>
#include <vector>

/*--------------------------------------------------------------------------*/
/*--------------------------- NAMESPACE ------------------------------------*/
/*--------------------------------------------------------------------------*/

namespace ADS
{

/// the largest number of blocks into which the loops and the reductions cut
/// their indices, by default (since 0.2.0; 64 before)
inline constexpr std::size_t kBlocks = 4096;

/// the partial results of a reduction folded in each group of its tree of
/// two levels (since 0.2.0)
inline constexpr std::size_t kReduceFan = 64;

/// the least number of indices of a block of the loops, by default
inline constexpr std::size_t kGrain = 1024;

/// the most milliseconds that a call of `run( p , f )` waits, at the level
/// 3 of the contracts, for the other \f$ p - 1 \f$ to begin, before the run
/// throws `contract_violation` instead of waiting forever (since 0.2.0)
#ifndef ADS_RUN_WITNESS_MS
 #define ADS_RUN_WITNESS_MS 10000
#endif

/// the executors, whose `bulk( n , f )` runs
/// \f$ f( 0 ) , \ldots , f( n - 1 ) \f$ on their threads and returns when
/// they have returned, and whose `concurrency()` is the number of their
/// threads
template< class E >
concept Executor =
  requires( E & e , std::size_t n , void ( &f )( std::size_t ) )
{
   { e.concurrency() } -> std::convertible_to< std::size_t >;
   e.bulk( n , f );
   };

/// the executors that also run long-lived workers: `run( p , f )` runs
/// \f$ f( 0 ) , \ldots , f( p - 1 ) \f$, at the same time on \f$ p \f$
/// distinct threads unless one returns before the others have begun, and
/// returns when they have returned, and `lock_type`
/// is a mutex of the executor with the semantics of the named requirement
/// Lockable of the standard (`lock()`, `unlock()`, and `try_lock()`, which
/// takes the lock only if it is free and never waits)
template< class E >
concept WorkerExecutor =
  Executor< E > && requires( E & e , std::size_t p ,
			     void ( &f )( std::size_t ) ,
			     typename E::lock_type & l )
{
   e.run( p , f );
   l.lock();
   l.unlock();
   { l.try_lock() } -> std::convertible_to< bool >;
   };

namespace detail
{

/// the flag `Op::exact_associative`, if `Op` declares it
template< class Op >
constexpr int exactFlag( void )
{
 if constexpr( requires {
		{ Op::exact_associative } -> std::convertible_to< bool >;
	        } )
  return( bool( Op::exact_associative ) ? 1 : 0 );
 else
  return( -1 );
 }

}  // end( namespace detail )

/// whether \f$ \oplus \f$ (`Op`) is exactly associative on the values
/// `T`, i.e., \f$ ( a \oplus b ) \oplus c \f$ and \f$ a \oplus ( b \oplus
/// c ) \f$ are the same value, not only up to rounding: the flag
/// `Op::exact_associative` when `Op` declares it, otherwise true for the
/// integral, enumeration and pointer types and false for the others (the
/// floating point types, and the classes, which a specialization may
/// declare exact); the scans combine the aggregates of their tiles in any
/// grouping only when it holds (since 0.2.0)
template< class Op , class T >
struct exact_associative
    : std::bool_constant< detail::exactFlag< Op >() >= 0
			    ? detail::exactFlag< Op >() == 1
			    : ( std::is_integral_v< T > ||
				std::is_enum_v< T > ||
				std::is_pointer_v< T > ) >
{ };

/// the value of `exact_associative< Op , T >`
template< class Op , class T >
inline constexpr bool exact_associative_v =
  exact_associative< std::remove_cvref_t< Op > ,
		     std::remove_cvref_t< T > >::value;

namespace detail
{

/// whether the frame that runs on the thread is in the call of a caller of
/// a run that has not returned
inline thread_local bool tl_runCaller = false;

/// sets, for its scope, the mark of the caller of a run: true for the
/// caller, false for a task that a thread runs while it waits inside a call
/// (a task stolen by `ThreadPool`, which is not a call of the run whose
/// caller the thread may be), so that the mark is that of the frame
class RunCaller
{
 public:
 /// the mark set to `b`, the previous one kept
 explicit RunCaller( bool b = true ) : f_old( tl_runCaller ) {
  tl_runCaller = b;
  }
 /// no copy
 RunCaller( const RunCaller & ) = delete;
 /// no copy
 RunCaller & operator=( const RunCaller & ) = delete;
 /// the previous mark back
 ~RunCaller() { tl_runCaller = f_old; }

 private:
 bool f_old;  ///< the mark before
 };

/// the mark of the caller of a run that a task takes from the frame that
/// made it: the mark of that frame if the task runs on its thread, false on
/// any other, so that a task that a runtime runs on a thread while it waits
/// (oneTBB in the wait of a job, OpenMP at a point of scheduling) does not
/// see the mark of a call of a run in which that thread waits; the body of
/// the task runs under a `TaskFrame` of it, and a thread is told by the
/// address of its mark, which is of the thread
class TaskMark
{
 public:
 /// the mark of the running frame: the mark of its thread if it is set
 TaskMark( void ) : f_where( tl_runCaller ? &tl_runCaller : nullptr ) { }

 /// the mark of a task made in that frame on the thread whose mark is at
 /// `where`
 [[nodiscard]] bool here( const bool * where ) const {
  return( f_where == where );
  }

 private:
 const bool * f_where;  ///< the mark of the thread of the frame, if set
 };

/// the mark of a `TaskMark` set for the scope of a task, and that of the
/// thread put back after it; both stores are skipped when the two are the
/// same, as they are for a task that runs on a thread that is not the
/// caller of a run
class TaskFrame
{
 public:
 /// the mark of the task set, if it is not that of the thread
 explicit TaskFrame( const TaskMark & m )
     : f_mark( &tl_runCaller ) , f_old( *f_mark ) {
  const bool b = m.here( f_mark );
  f_set = b != f_old;
  if( f_set )
   *f_mark = b;
  }
 /// no copy
 TaskFrame( const TaskFrame & ) = delete;
 /// no copy
 TaskFrame & operator=( const TaskFrame & ) = delete;
 /// the mark of the thread back
 ~TaskFrame() {
  if( f_set )
   *f_mark = f_old;
  }

 private:
 bool * f_mark;  ///< the mark of the thread
 bool f_old;     ///< its value before the task
 bool f_set;     ///< whether the mark of the task differs from it
 };

/// marks the running thread, for its scope, as inside a call made by an
/// executor of the tag \f$ T \f$, so that a call of `bulk()` nested in it
/// runs inline: for the runtimes whose wait for a job holds the thread
/// that waits (a `sync_wait` of the senders, a dispatch of Kokkos), where a
/// nested job would hold all the threads of the runtime. Unlike the mark of
/// the caller of a run, it describes the thread and not the frame: a task
/// that the thread runs while it waits (a task stolen by `ThreadPool`)
/// keeps it, since the thread is still held by the runtime
template< class T >
class InsideCall
{
 public:
 /// the mark set, the previous one kept
 InsideCall( void ) : f_old( tl_inside ) { tl_inside = true; }
 /// no copy
 InsideCall( const InsideCall & ) = delete;
 /// no copy
 InsideCall & operator=( const InsideCall & ) = delete;
 /// the previous mark back
 ~InsideCall() { tl_inside = f_old; }

 /// whether the running thread is inside a call of an executor of the tag
 [[nodiscard]] static bool active( void ) { return( tl_inside ); }

 private:
 static inline thread_local bool tl_inside = false;  ///< the mark
 bool f_old;                                         ///< the mark before
 };

}  // end( namespace detail )

/// true if the running thread is the thread that called a `run()` of an
/// executor (or a `feedbackFarm()` [see `Farm.h`]) which has not returned
/// yet, and the running code is in that call, not in a task that the
/// thread runs while it waits (a task stolen by `ThreadPool`, taken by
/// oneTBB in a wait, run by OpenMP at a point of scheduling, which sees
/// false; since 0.2.0): asked in the call \f$ f( i ) \f$ of a worker, it
/// tells whether that worker runs on the caller, e.g., \f$ f( 0 ) \f$ on
/// `ThreadPool`, `OpenMPExecutor`, `TBBExecutor` and `Sequential`, none on
/// `FastFlowExecutor` with \f$ p > 1 \f$ (see
/// \ref theory_parallel_workers), so that a worker that pins itself to a
/// processor can leave the caller as it found it
[[nodiscard]] inline bool isRunCaller( void )
{
 return( detail::tl_runCaller );
 }

/*--------------------------------------------------------------------------*/
/*---------------------------- CLASS Sequential ----------------------------*/
/*--------------------------------------------------------------------------*/

/// the executor of the calling thread alone, which makes the calls in their
/// order
class Sequential
{
 public:
 /// the number of threads, 1
 [[nodiscard]] static constexpr std::size_t concurrency( void ) {
  return( 1 );
  }

 /// the calls \f$ f( 0 ) , \ldots , f( n - 1 ) \f$, in this order, on the
 /// calling thread
 template< class F >
 static void bulk( std::size_t n , F && f ) {
  for( std::size_t i = 0 ; i < n ; ++i )
   f( i );
  }

 /// the call `f()` and then the call `g()`, on the calling thread
 template< class F , class G >
 static void invoke( F && f , G && g ) {
  f();
  g();
  }

 /// the lock of the data shared by the workers
 using lock_type = std::mutex;

 /// the call \f$ f( 0 ) \f$ on the calling thread, the only worker, if
 /// \f$ p = 1 \f$ (none if \f$ p = 0 \f$)
 /// \pre \f$ p \le 1 \f$
 template< class F >
 ADS_LEVEL_TAG static void run( std::size_t p , F && f ) {
  ADS_PRE( p <= 1 );
  detail::RunCaller caller;
  if( p == 1 )
   f( 0 );
  }
 };  // end( class Sequential )

/*--------------------------------------------------------------------------*/
/*------------------------------- PATTERNS ---------------------------------*/
/*--------------------------------------------------------------------------*/

/// the calls `f()` and `g()` in parallel, returning when both have returned
///
/// In pseudocode (the fork and join, beyond the book):
/// \f[
/// \class{pseudocode}{\begin{array}{r@{\quad}l}
/// 1 & \textbf{procedure}\ \mathrm{parallelInvoke}( \mathit{ex} , f , g ) \cr
/// 2 & \quad \textbf{if}\ \mathit{ex} \text{ has } \mathrm{invoke}
///     \ \textbf{then}\ \mathit{ex}.\mathrm{invoke}( f , g ) \cr
/// 3 & \quad \textbf{else}\ \mathit{ex}.\mathrm{bulk}( 2 , i \mapsto
///     \textbf{if}\ i = 0\ \textbf{then}\ f()\ \textbf{else}\ g() ) \cr
/// 4 & \quad \text{throw again the first exception of the calls, if any}
/// \end{array}}
/// \f]
template< Executor E , class F , class G >
void parallelInvoke( E & ex , F && f , G && g );

/// the blocks of \f$ [ \mathit{first} , \mathit{last} ) \f$, with at least
/// \f$ g \f$ indices each and at most \f$ \bar{B} \f$ of them: their number
/// \f$ b \f$, and the size \f$ s \f$ of all but the last
///
/// In pseudocode (beyond the book), the block \f$ i \f$ being
/// \f$ [ \mathit{first} + i s , \min\{ \mathit{last} , \mathit{first} +
/// ( i + 1 ) s \} ) \f$:
/// \f[
/// \class{pseudocode}{\begin{array}{r@{\quad}l}
/// 1 & \textbf{function}\ \mathrm{blocksOf}( \mathit{first} , \mathit{last}
///     , g , \bar{B} ) \cr
/// 2 & \quad n \gets \max\{ \mathit{last} - \mathit{first} , 0 \} \cr
/// 3 & \quad \textbf{if}\ n = 0\ \textbf{then return}\ ( 0 , 0 ) \cr
/// 4 & \quad s \gets \max\{ g , 1 , \lceil n / \max\{ \bar{B} , 1 \} \rceil \}
///     \cr
/// 5 & \quad \textbf{return}\ ( \lceil n / s \rceil , s )
/// \end{array}}
/// \f]
[[nodiscard]] inline std::pair< std::size_t , std::size_t >
blocksOf( std::size_t first , std::size_t last , std::size_t grain = kGrain ,
	  std::size_t blocks = kBlocks );

/// the calls `f( lo , hi )` on the blocks \f$ [ \mathit{lo} , \mathit{hi} )
/// \f$ of \f$ [ \mathit{first} , \mathit{last} ) \f$, in parallel
///
/// In pseudocode (the dynamic schedule, beyond the book), with
/// \f$ [ \mathit{lo}_i , \mathit{hi}_i ) \f$ the block \f$ i \f$ of
/// `blocksOf()`:
/// \f[
/// \class{pseudocode}{\begin{array}{r@{\quad}l}
/// 1 & \textbf{procedure}\ \mathrm{parallelForBlocks}( \mathit{ex} ,
///     \mathit{first} , \mathit{last} , f , g , \bar{B} ) \cr
/// 2 & \quad ( b , s ) \gets \mathrm{blocksOf}( \mathit{first} ,
///     \mathit{last} , g , \bar{B} ) \cr
/// 3 & \quad \textbf{if}\ b = 1\ \textbf{or}
///     \ \mathit{ex}.\mathrm{concurrency}() = 1\ \textbf{then} \cr
/// 4 & \qquad \textbf{for}\ i \gets 0\ \textbf{to}\ b - 1\ \textbf{do}\ f(
///     \mathit{lo}_i , \mathit{hi}_i ) \cr
/// 5 & \quad \textbf{else}\ \mathit{ex}.\mathrm{bulk}( b , i \mapsto
///     \textbf{if}\ \text{no call has thrown }\ \textbf{then}\ f(
///     \mathit{lo}_i , \mathit{hi}_i ) ) \cr
/// 6 & \quad \text{throw again the first exception of the calls, if any}
/// \end{array}}
/// \f]
template< Executor E , class F >
void parallelForBlocks( E & ex , std::size_t first , std::size_t last ,
			F && f ,
			std::size_t grain = kGrain ,
			std::size_t blocks = kBlocks );

/// the calls `f( i )` for each \f$ i \in [ \mathit{first} , \mathit{last} )
/// \f$, in parallel
///
/// In pseudocode (beyond the book), a loop on each block of
/// `parallelForBlocks()`:
/// \f[
/// \class{pseudocode}{\begin{array}{r@{\quad}l}
/// 1 & \textbf{procedure}\ \mathrm{parallelFor}( \mathit{ex} , \mathit{first}
///     , \mathit{last} , f , g , \bar{B} ) \cr
/// 2 & \quad \mathrm{parallelForBlocks}( \mathit{ex} , \mathit{first} ,
///     \mathit{last} , ( \mathit{lo} , \mathit{hi} ) \mapsto \textbf{for}\ i
///     \gets \mathit{lo}\ \textbf{to}\ \mathit{hi} - 1\ \textbf{do}\ f( i ) ,
///     g , \bar{B} )
/// \end{array}}
/// \f]
template< Executor E , class F >
void parallelFor( E & ex , std::size_t first , std::size_t last , F && f ,
		  std::size_t grain = kGrain , std::size_t blocks = kBlocks );

/// the reduction of \f$ [ \mathit{first} , \mathit{last} ) \f$: the
/// results of `f( lo , hi )` on the blocks, combined by \f$ \oplus \f$
/// (`op`) in the order of the blocks, starting from `id`
///
/// In pseudocode (beyond the book), the same blocks on every executor:
/// \f[
/// \class{pseudocode}{\begin{array}{r@{\quad}l}
/// 1 & \textbf{function}\ \mathrm{parallelReduce}( \mathit{ex} ,
///     \mathit{first} , \mathit{last} , \mathit{id} , f , \oplus , g ,
///     \bar{B} ) \cr
/// 2 & \quad ( b , s ) \gets \mathrm{blocksOf}( \mathit{first} ,
///     \mathit{last} , g , \bar{B} ) \cr
/// 3 & \quad \mathrm{parallelFor}( \mathit{ex} , 0 , b , i \mapsto
///     \mathit{part}[ i ] \gets f( \mathit{lo}_i , \mathit{hi}_i ) , 1 ,
///     \bar{B} )\quad \triangleright\ \mathit{part}[ i ] \text{ on a line}
///     \text{ of its own} \cr
/// 4 & \quad \textbf{if}\ b \le 64\ \textbf{then}\ \textbf{return}
///     \ \mathit{id} \oplus \mathit{part}[ 0 ] \oplus \cdots \oplus
///     \mathit{part}[ b - 1 ]\quad \triangleright\ \text{from the left}
///     \cr
/// 5 & \quad \mathrm{parallelFor}( \mathit{ex} , 0 , \lceil b / 64 \rceil ,
///     k \mapsto G[ k ] \gets \mathit{part}[ 64 k ] \oplus \cdots \oplus
///     \mathit{part}[ \min\{ b , 64 k + 64 \} - 1 ] , 1 ) \cr
/// 6 & \quad \textbf{return}\ \mathit{id} \oplus G[ 0 ] \oplus \cdots
///     \oplus G[ \lceil b / 64 \rceil - 1 ]\quad \triangleright\ \text{from}
///     \text{ the left}
/// \end{array}}
/// \f]
/// \pre \f$ \oplus \f$ is associative
template< Executor E , class T , class F , class Op >
[[nodiscard]] T parallelReduce( E & ex , std::size_t first , std::size_t last ,
				T id , F && f , Op op ,
				std::size_t grain = kGrain ,
				std::size_t blocks = kBlocks );

/// the calls `f( i )` for each \f$ i \in [ \mathit{first} , \mathit{last} )
/// \f$, in parallel, each giving a value \f$ v_i \f$, and the least of the
/// values by `less` with the least index that gives it: \f$ ( v_j , j )
/// \f$ for the least \f$ j \f$ such that no \f$ v_i \f$ is less than
/// \f$ v_j \f$ and \f$ v_j \f$ is less than `id`, or \f$ ( \mathit{id} ,
/// \mathit{last} ) \f$ if there is none; the same result on every executor,
/// as `parallelReduce()`, whose blocks it takes (e.g., the leaves of a
/// tree of a search repaired in parallel, each call repairing one and
/// giving its value, the least of which is the new incumbent)
///
/// In pseudocode (beyond the book), \f$ \prec \f$ the order `less`:
/// \f[
/// \class{pseudocode}{\begin{array}{r@{\quad}l}
/// 1 & \textbf{function}\ \mathrm{parallelForMin}( \mathit{ex} ,
///     \mathit{first} , \mathit{last} , \mathit{id} , f , \prec ) \cr
/// 2 & \quad \textbf{return}\ \mathrm{parallelReduce}( \mathit{ex} ,
///     \mathit{first} , \mathit{last} , ( \mathit{id} , \mathit{last} ) ,
///     ( \mathit{lo} , \mathit{hi} ) \mapsto \text{the first least } ( f( i
///     ) , i ) \text{ of } [ \mathit{lo} , \mathit{hi} ) , \cr
/// & \qquad ( a , b ) \mapsto b\ \textbf{if}\ b.v \prec a.v
///     \ \textbf{else}\ a )
/// \end{array}}
/// \f]
/// \pre `less` is a strict weak order
template< Executor E , class T , class F , class Less = std::less<> >
[[nodiscard]] std::pair< T , std::size_t >
parallelForMin( E & ex , std::size_t first , std::size_t last , T id , F && f ,
		Less less = Less() , std::size_t grain = kGrain ,
		std::size_t blocks = kBlocks );

/// the inclusive prefixes
/// \f$ y[ i ] = \mathit{init} \oplus x[ 0 ] \oplus \cdots \oplus x[ i ] \f$
/// of the \f$ n \f$ items \f$ x \f$ from `in`, written from `out`, which may
/// be `in`; the last prefix (`init` if \f$ n = 0 \f$)
///
/// In pseudocode (the decoupled look-back of Merrill and Garland, beyond the
/// book), with tiles of \f$ t \f$ items, the tile \f$ c \f$ being
/// \f$ [ \mathit{lo}_c , \mathit{hi}_c ) \f$, and the flag of a tile 0, 1
/// when its aggregate \f$ A[ c ] \f$ is published, 2 when its prefix
/// \f$ P[ c ] \f$ is:
/// \f[
/// \class{pseudocode}{\begin{array}{r@{\quad}l}
/// 1 & \textbf{function}\ \mathrm{parallelInclusiveScan}( \mathit{ex} , x ,
///     n , y , \mathit{init} , \oplus ) \cr
/// 2 & \quad t \gets \max\{ 256 , \lfloor 2^{16} / \text{the bytes of an }
///     \text{item} \rfloor \};\ T \gets \lceil n / t \rceil \cr
/// 3 & \quad \textbf{if}\ p = 1\ \textbf{or}\ T \le 1
///     \ \textbf{then return}\ \text{the scan of } x \text{ on one thread} \cr
/// 4 & \quad \mathit{next} \gets 0;\ \mathit{flag}[ 0 .. T - 1 ] \gets 0 \cr
/// 5 & \quad \text{on each of } \min\{ p , T \} \text{ threads}
///     \ \textbf{loop} \cr
/// 6 & \qquad c \gets \mathrm{fetchAndAdd}( \mathit{next} , 1 );
///     \ \textbf{if}\ c \ge T\ \textbf{then return} \cr
/// 7 & \qquad a \gets x[ \mathit{lo}_c ] \oplus \cdots \oplus x[
///     \mathit{hi}_c - 1 ];\ e \gets \mathit{init} \cr
/// 8 & \qquad \textbf{if}\ c > 0\ \textbf{then} \cr
/// 9 & \qquad\quad A[ c ] \gets a;\ \mathit{flag}[ c ] \gets 1;\ e \gets
///     \textbf{nil};\ j \gets c \cr
/// 10 & \qquad\quad \textbf{repeat}\quad \triangleright\ \text{the }
///     \text{look-back} \cr
/// 11 & \qquad\qquad j \gets j - 1;\ \text{wait while }
///     \mathit{flag}[ j ] = 0 \cr
/// 12 & \qquad\qquad v \gets P[ j ]\ \textbf{if}\ \mathit{flag}[ j ] = 2
///     \ \textbf{else}\ A[ j ] \cr
/// 13 & \qquad\qquad e \gets v \oplus e\quad \triangleright\ v \text{ if }
///     e = \textbf{nil} \cr
/// 14 & \qquad\quad \textbf{until}\ \mathit{flag}[ j ] = 2 \cr
/// 15 & \qquad P[ c ] \gets e \oplus a;\ \mathit{flag}[ c ] \gets 2 \cr
/// 16 & \qquad \textbf{for}\ i \gets \mathit{lo}_c\ \textbf{to}
///     \ \mathit{hi}_c - 1\ \textbf{do}\ e \gets e \oplus x[ i ];\ y[ i ]
///     \gets e \cr
/// 17 & \quad \textbf{return}\ P[ T - 1 ]
/// \end{array}}
/// \f]
/// When \f$ \oplus \f$ is not exactly associative on \f$ T \f$ [see
/// `exact_associative`], the lines 9-14 are instead the chain, \f$ e \gets
/// P[ c - 1 ] \f$ once \f$ \mathit{flag}[ c - 1 ] = 2 \f$, and the scan
/// on one thread of line 3 goes by the same tiles, so that the result is
/// the same on every executor (since 0.2.0).
/// \pre \f$ \oplus \f$ is associative
template< Executor E , std::random_access_iterator I ,
	  std::random_access_iterator O , class T , class Op = std::plus<> >
T parallelInclusiveScan( E & ex , I in , std::size_t n , O out , T init ,
			 Op op = Op() );

/// the exclusive prefixes
/// \f$ y[ i ] = \mathit{init} \oplus x[ 0 ] \oplus \cdots \oplus x[ i - 1 ]
/// \f$ of the \f$ n \f$ items \f$ x \f$ from `in`, written from `out`, which
/// may be `in`; the sum of all of them with `init`
///
/// In pseudocode (beyond the book), that of `parallelInclusiveScan()` with
/// its line 16 writing each prefix before it adds the item:
/// \f[
/// \class{pseudocode}{\begin{array}{r@{\quad}l}
/// 16 & \qquad \textbf{for}\ i \gets \mathit{lo}_c\ \textbf{to}
///     \ \mathit{hi}_c - 1\ \textbf{do}\ y[ i ] \gets e;\ e \gets e \oplus x[
///     i ]
/// \end{array}}
/// \f]
/// \pre \f$ \oplus \f$ is associative
template< Executor E , std::random_access_iterator I ,
	  std::random_access_iterator O , class T , class Op = std::plus<> >
T parallelExclusiveScan( E & ex , I in , std::size_t n , O out , T init ,
			 Op op = Op() );

/*--------------------------------------------------------------------------*/

}  // end( namespace ADS )

/*--------------------------------------------------------------------------*/
/*-------------------------- IMPLEMENTATION --------------------------------*/
/*--------------------------------------------------------------------------*/

#include "ADS/parallel/impl/Executor.tpp"

/*--------------------------------------------------------------------------*/

#endif /* Executor.h included */

/*--------------------------------------------------------------------------*/
/*------------------------- End File Executor.h ----------------------------*/
/*--------------------------------------------------------------------------*/
