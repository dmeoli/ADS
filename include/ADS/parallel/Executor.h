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
 * A group of tasks (`E::task_group`, the concept `TaskExecutor`, since
 * 0.2.0) is the third form: its `run( f )` hands it one task, from any
 * thread and from its own tasks too, and returns the index of the task, its
 * `wait()` returns when all have returned, and its `wait_any()` returns the
 * index of the first task that has returned and that it has not returned
 * before, while the others go on. A task may take the `std::stop_token` of
 * its group, which `cancel()` and the first exception of a task set, and
 * the tasks not begun are then never made; `wait()` throws again that
 * exception, as `bulk()` does. The thread that waits makes the tasks of its
 * group that no thread has begun, and no other task, so that the wait of a
 * group is isolated: unlike the wait of `bulk()`, which runs the tasks that
 * it steals, it never runs a task of another group or a call of a job (see
 * \ref theory_parallel_groups). `ThreadPool`, `TBBExecutor`,
 * `OpenMPExecutor` and `Sequential` have groups; `FastFlowExecutor`, whose
 * threads take only the calls of its loops, has none.
 *
 * Since 0.2.0 an executor may also bound and share its workers (see
 * \ref theory_parallel_teams): a run of the concept `GangExecutor` never
 * waits for them, since `try_run()` makes its calls only if \f$ p - 1 \f$
 * workers are idle at once and `run_upto()` grants the run a width,
 * \f$ p \f$ or, by a `RunFallback`, 1 or 0; `split( q )` of the concept
 * `QuotaExecutor` gives a team of at most \f$ q \f$ threads whose runs are
 * its own, so that the runs of two teams go on at once; and a
 * `ContextScope` marks a region of a thread with a label that the nested
 * calls read, and may hold the thread, so that it never waits for the
 * slots of a pool, while an `IsolationScope` makes the waits of a thread
 * isolated, as those of a group are. `ContextExecutor.h` carries the scopes
 * and an opaque handle of the client to the tasks.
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
#include "ADS/Runtime.h"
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
#include <new>
#include <optional>
#include <source_location>
#include <stop_token>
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

/// the executors with groups of tasks (since 0.2.0): `E::task_group`, made
/// on the executor, whose `run( f )` hands it the task \f$ f \f$, a call
/// `f()` or `f( token )` with the `std::stop_token` of the group, and
/// returns its index, whose `wait()` returns when all its tasks have
/// returned (throwing again the first exception of a task), whose
/// `wait_any()` returns the index of a task that has returned and that no
/// call of it has returned yet, and whose `cancel()` asks the tasks to
/// stop; `ThreadPool`, `TBBExecutor`, `OpenMPExecutor` and `Sequential`
/// model it, the executors that cannot spawn a task alone do not (see
/// \ref theory_parallel_groups)
template< class E >
concept TaskExecutor =
  Executor< E > && std::constructible_from< typename E::task_group , E & > &&
  requires( typename E::task_group & g , void ( &f )( void ) ,
	    void ( &h )( std::stop_token ) )
{
   { g.run( f ) } -> std::convertible_to< std::size_t >;
   { g.run( h ) } -> std::convertible_to< std::size_t >;
   g.wait();
   { g.wait_any() } -> std::convertible_to< std::size_t >;
   g.cancel();
   };

/// what a run of \f$ p \f$ calls does when the executor cannot give it
/// \f$ p - 1 \f$ idle workers at once [see `run_upto()` of the concept
/// `GangExecutor`] (since 0.2.0): `refuse` makes no call, `alone` makes the
/// call \f$ f( 0 , 1 ) \f$ on the caller, a run of width 1
enum class RunFallback : unsigned char { refuse , alone };

/// the executors whose runs never wait for their workers (since 0.2.0):
/// `try_run( p , f , token )` makes the \f$ p \f$ calls \f$ f( i ) \f$
/// of `run()` if it can give them \f$ p - 1 \f$ idle workers at once, and
/// otherwise none, and returns whether it made them; `run_upto( p , f ,
/// how , token )` makes the calls \f$ f( i , w ) \f$, \f$ i < w \f$, of a
/// run of the width \f$ w \f$ that it grants, \f$ p \f$ or, by `how`,
/// none or 1, and returns \f$ w \f$; a call not yet claimed when the
/// `std::stop_token` is set is never made, and a run nested in a run that
/// it would wait for is refused by both instead of throwing (see
/// \ref theory_parallel_teams); `ThreadPool`, its teams, `TBBExecutor` and
/// `Sequential` model it
template< class E >
concept GangExecutor =
  WorkerExecutor< E > &&
  requires( E & e , std::size_t p , void ( &f )( std::size_t ) ,
	    void ( &g )( std::size_t , std::size_t ) , std::stop_token s )
{
   { e.try_run( p , f , s ) } -> std::convertible_to< bool >;
   {
    e.run_upto( p , g , RunFallback::alone , s )
    } -> std::convertible_to< std::size_t >;
   };

/// the executors that split off a team (since 0.2.0): `split( q )` gives
/// an executor of at most \f$ q \f$ threads on those of `e`, which
/// `e` must outlive, whose runs are its own, so that the runs of two teams
/// go on at once (see \ref theory_parallel_teams); `ThreadPool` (its
/// `Team`), `TBBExecutor` (an arena of \f$ q \f$ threads) and
/// `Sequential` model it, `OpenMPExecutor` and `FastFlowExecutor`, whose
/// threads cannot be shared out among teams, do not
template< class E >
concept QuotaExecutor = Executor< E > && requires( E & e , std::size_t q )
{
 { e.split( q ) } -> Executor;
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

/// the flag of `Op`, if it declares one, else whether \f$ T \f$ is an
/// integral, an enumeration or a pointer type
template< class Op , class T >
constexpr bool exactDefault( void )
{
 if constexpr( exactFlag< Op >() >= 0 )
  return( exactFlag< Op >() == 1 );
 else
  return( std::is_integral_v< T > || std::is_enum_v< T > ||
	   std::is_pointer_v< T > );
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
    : std::bool_constant< detail::exactDefault< Op , T >() >
{ };

/// the value of `exact_associative< Op , T >`
template< class Op , class T >
inline constexpr bool exact_associative_v =
  exact_associative< std::remove_cvref_t< Op > ,
		     std::remove_cvref_t< T > >::value;

namespace detail
{

// the classes and the functions that reach the state of the thread are in
// the namespace of the place of that state [see Runtime.h]
ADS_CONFIG_BEGIN( shared_runtime , ADS_SHARED_RUNTIME )

/// whether the frame that runs on the thread is in the call of a caller of
/// a run that has not returned, when the state is in the headers
inline thread_local bool tl_runCaller = false;

/// the mark of the caller of a run of the running thread: `tl_runCaller`,
/// or its field in `ADS::runtime` with `ADS_SHARED_RUNTIME` [see
/// `Runtime.h`]
[[nodiscard]] inline bool & runCallerMark( void ) noexcept
{
 if constexpr( runtime::kShared )
  return( runtime::here().runCaller );
 else
  return( tl_runCaller );
 }

/// sets, for its scope, the mark of the caller of a run: true for the
/// caller, false for a task that a thread runs while it waits inside a call
/// (a task stolen by `ThreadPool`, which is not a call of the run whose
/// caller the thread may be), so that the mark is that of the frame
class RunCaller
{
 public:
 /// the mark set to `b`, the previous one kept
 explicit RunCaller( bool b = true ) : f_old( init() ) { mark() = b; }
 /// no copy
 RunCaller( const RunCaller & ) = delete;
 /// no copy
 RunCaller & operator=( const RunCaller & ) = delete;
 /// the previous mark back
 ~RunCaller() { mark() = f_old; }

 private:
 /// where the mark is kept with `ADS_SHARED_RUNTIME`, nothing otherwise:
 /// the variable of the thread of the header, which the code of the class
 /// does not reach through it
 struct None
 {
  None & operator=( bool * ) noexcept { return( *this ); }
  bool & operator*( void ) const noexcept { return( tl_runCaller ); }
  };
 using Where = std::conditional_t< runtime::kShared , bool * , None >;

 /// the mark before, its place kept with `ADS_SHARED_RUNTIME`, so that
 /// the state of the thread is reached once
 bool init( void ) {
  if constexpr( runtime::kShared )
   f_where = &runCallerMark();
  return( mark() );
  }

 /// the mark of the thread
 [[nodiscard]] bool & mark( void ) {
  if constexpr( runtime::kShared )
   return( *f_where );
  else
   return( tl_runCaller );
  }

 ADS_NO_UNIQUE_ADDRESS Where f_where{};  ///< the place of the mark
 bool f_old;                             ///< the mark before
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
 TaskMark( void ) {
  bool & m = runCallerMark();
  f_where = m ? &m : nullptr;
  }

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
     : f_mark( &runCallerMark() ) , f_old( *f_mark ) {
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
 InsideCall( void ) : f_old( get() ) { set( true ); }
 /// no copy
 InsideCall( const InsideCall & ) = delete;
 /// no copy
 InsideCall & operator=( const InsideCall & ) = delete;
 /// the previous mark back
 ~InsideCall() { set( f_old ); }

 /// whether the running thread is inside a call of an executor of the tag
 [[nodiscard]] static bool active( void ) { return( get() ); }

 private:
 /// the bit of the tag in `runtime::ThreadState::inside`, named by this
 /// function, whose name carries `T`
 [[nodiscard]] static unsigned tag( void ) {
  static const unsigned i =
    runtime::tagIndex( std::source_location::current().function_name() );
  return( i );
  }

 /// the mark of the thread
 [[nodiscard]] static bool get( void ) {
  if constexpr( runtime::kShared )
   return( ( runtime::here().inside >> tag() ) & 1 );
  else
   return( tl_inside );
  }

 /// the mark of the thread set to `b`
 static void set( bool b ) {
  if constexpr( runtime::kShared ) {
   std::uint64_t & w = runtime::here().inside;
   const std::uint64_t m = std::uint64_t( 1 ) << tag();
   w = b ? ( w | m ) : ( w & ~m );
   }
  else
   tl_inside = b;
  }

 /// the mark, when the state is in the headers
 static inline thread_local bool tl_inside = false;
 bool f_old;  ///< the mark before
 };

/// the top of the stack of the scopes of the client of the running thread
/// [see `ContextScope`], when the state is in the headers
inline thread_local const runtime::ScopeEntry * tl_scope = nullptr;

/// the top of the stack of the scopes of the client of the running thread:
/// `tl_scope`, or its field in `ADS::runtime` with `ADS_SHARED_RUNTIME`
/// [see `Runtime.h`]
[[nodiscard]] inline const runtime::ScopeEntry *& scopeTop( void ) noexcept
{
 if constexpr( runtime::kShared )
  return( runtime::here().scope );
 else
  return( tl_scope );
 }

/// whether a scope of the client holds the running thread for a
/// computation of a pool [see `ContextScope`]
[[nodiscard]] inline bool scopeHeld( void ) noexcept
{
 const runtime::ScopeEntry * const s = scopeTop();
 return( ( s != nullptr ) && s->held );
 }

/// the scope `e` pushed on the stack of the running thread, by a function
/// that is never inlined: the scope is popped by the destructor of the
/// object that holds it, which the warnings on the address of a local
/// variable left in a variable of the thread do not see
[[gnu::noinline]] inline void
scopePush( const runtime::ScopeEntry & e ) noexcept
{
 scopeTop() = &e;
 }

/// the stack of the scopes of the running thread replaced, for the scope
/// of a task, by the stack that the task took from the frame that made it,
/// and put back after it [see `ContextExecutor`]
class ScopeFrame
{
 public:
 /// the stack whose top is `top`, of a frame that outlives the task
 explicit ScopeFrame( const runtime::ScopeEntry * top ) noexcept
     : f_top( scopeTop() ) , f_old( f_top ) ,
       f_entry{ nullptr , nullptr , false } {
  f_top = top;
  }
 /// the one scope of the label `label`, which holds the thread if `held`
 /// (none if the label is `nullptr` and it does not hold the thread), for
 /// a task that may outlive the frame that made it
 ScopeFrame( const void * label , bool held ) noexcept
     : f_top( scopeTop() ) , f_old( f_top ) ,
       f_entry{ label , nullptr , held } {
  f_top = ( ( label != nullptr ) || held ) ? &f_entry : nullptr;
  }
 /// no copy
 ScopeFrame( const ScopeFrame & ) = delete;
 /// no copy
 ScopeFrame & operator=( const ScopeFrame & ) = delete;
 /// the stack of the thread back
 ~ScopeFrame() { f_top = f_old; }

 private:
 const runtime::ScopeEntry *& f_top;  ///< the top of the thread
 const runtime::ScopeEntry * f_old;   ///< the top before the task
 runtime::ScopeEntry f_entry;         ///< the scope of the task
 };

/// the top of the stack of the runs of the teams whose caller the running
/// thread is, when the state is in the headers
inline thread_local const runtime::RunEntry * tl_runs = nullptr;

/// the top of the stack of the runs of the teams whose caller the running
/// thread is: `tl_runs`, or its field in `ADS::runtime` with
/// `ADS_SHARED_RUNTIME` [see `Runtime.h`]
[[nodiscard]] inline const runtime::RunEntry *& runsTop( void ) noexcept
{
 if constexpr( runtime::kShared )
  return( runtime::here().runs );
 else
  return( tl_runs );
 }

/// the mark of the isolated waits of the running thread [see
/// `IsolationScope`], when the state is in the headers
inline thread_local bool tl_isolated = false;

/// the mark of the isolated waits of the running thread: `tl_isolated`, or
/// its field in `ADS::runtime` with `ADS_SHARED_RUNTIME` [see `Runtime.h`]
[[nodiscard]] inline bool & isolatedMark( void ) noexcept
{
 if constexpr( runtime::kShared )
  return( runtime::here().isolated );
 else
  return( tl_isolated );
 }

ADS_CONFIG_END

}  // end( namespace detail )

ADS_CONFIG_BEGIN( shared_runtime , ADS_SHARED_RUNTIME )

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
 return( detail::runCallerMark() );
 }

/*--------------------------------------------------------------------------*/
/*--------------------------- CLASS ContextScope ---------------------------*/
/*--------------------------------------------------------------------------*/

/// a region of the client on the running thread, from the construction of
/// the scope to its end (since 0.2.0): its label, an opaque pointer that ADS
/// never reads, and whether the region holds the thread for a computation
/// of a pool of threads (e.g., a thread of another runtime started by a
/// call of the pool, or a callback of a solver that such a call made). The
/// scopes of a thread form a stack, pushed by the construction and popped
/// by the end, so that they nest; the code called in the region, that of
/// ADS included, sees the label on top (`current()`) and may look for one
/// anywhere in the stack (`contains()`), and a scope that holds the thread
/// is seen by all those above it (`held()`). A thread held enters a pool as
/// a thread inside a call of another pool does [see the rules of the locks
/// in `ThreadPool.h`]: it never waits for the slot of the caller of a pool
/// nor for the mutex of its runs, so that `bulk()` and `invoke()` make
/// their calls on it when the slot is taken, and a run that would wait is
/// refused at every level of the contracts (or, by `try_run()` and
/// `run_upto()`, not made), since the computation that holds the thread may
/// be the one that holds that slot. The stack is a state of the thread, in
/// `ADS::runtime` with `ADS_SHARED_RUNTIME` [see `Runtime.h`], so that the
/// modules of a program see the same scopes; a task that another thread
/// makes does not see them, and `ContextExecutor` carries the label of the
/// top from the frame that hands a task to the task (see
/// \ref theory_parallel_teams). The scopes of a thread end in the reverse
/// order of their construction, on that thread
class ContextScope
{
 public:
 /// the scope of the label `label` pushed on the stack of the running
 /// thread, which it holds for a computation of a pool if `held`
 explicit ContextScope( const void * label , bool held = false ) noexcept
     : f_entry{ label , detail::scopeTop() , held || detail::scopeHeld() } {
  detail::scopePush( f_entry );
  }
 /// no copy, since the stack holds its address
 ContextScope( const ContextScope & ) = delete;
 /// no copy, since the stack holds its address
 ContextScope & operator=( const ContextScope & ) = delete;
 /// the scope popped, the one below back on top
 ~ContextScope() { detail::scopeTop() = f_entry.below; }

 /// the label of the scope on top of the stack of the running thread,
 /// `nullptr` if it has none
 [[nodiscard]] static const void * current( void ) noexcept {
  const detail::runtime::ScopeEntry * const s = detail::scopeTop();
  return( s != nullptr ? s->label : nullptr );
  }

 /// true if a scope of the running thread holds it for a computation of a
 /// pool
 [[nodiscard]] static bool held( void ) noexcept {
  return( detail::scopeHeld() );
  }

 /// true if a scope of the running thread has the label `label`, in
 /// \f$ O( d ) \f$ time for \f$ d \f$ scopes on its stack
 [[nodiscard]] static bool contains( const void * label ) noexcept {
  for( const detail::runtime::ScopeEntry * s = detail::scopeTop() ;
       s != nullptr ; s = s->below )
   if( s->label == label )
    return( true );
  return( false );
  }

 /// the label of this scope
 [[nodiscard]] const void * label( void ) const noexcept {
  return( f_entry.label );
  }

 private:
 detail::runtime::ScopeEntry f_entry;  ///< this scope on the stack
 };

/*--------------------------------------------------------------------------*/
/*-------------------------- CLASS IsolationScope --------------------------*/
/*--------------------------------------------------------------------------*/

/// a region of the running thread whose waits are isolated, from the
/// construction of the scope to its end (since 0.2.0): a call of `bulk()`,
/// `invoke()`, `run()`, `try_run()` or `run_upto()` of `ThreadPool` or of
/// one of its teams, made on the thread in the region, waits for the calls
/// that other threads make without running any task of the pool meanwhile,
/// i.e., the thread makes only the calls of its own job (those that it
/// claims, \f$ f() \f$ and, if nobody took it, \f$ g() \f$ of `invoke()`,
/// \f$ f( 0 ) \f$ of a run), and never a task of another job or of another
/// call, as the wait of a group of tasks already does. A thread that holds a
/// lock which a task of another computation of the pool may ask for thus
/// never runs that task below its wait, at the price of the help that the
/// wait would give. On `TBBExecutor` the waits of `bulk()` and `invoke()`
/// in the region are those of `this_task_arena::isolate()` of oneTBB,
/// which may also run the tasks spawned by the calls of the job (its runs
/// wait on their own threads); `OpenMPExecutor`, whose points of
/// scheduling run any task of the team, ignores the region, and
/// `Sequential` makes only its own calls anyway. The mark is a state of the
/// thread, in `ADS::runtime` with `ADS_SHARED_RUNTIME` [see `Runtime.h`]: the
/// calls made in the region on the thread, its own calls of a job included,
/// see it, while a call made by another thread does not (see
/// \ref theory_parallel_teams). The scopes of a thread nest, and end in the
/// reverse order of their construction, on that thread
class IsolationScope
{
 public:
 /// the waits of the running thread isolated until the end of the scope
 IsolationScope( void ) noexcept : f_old( detail::isolatedMark() ) {
  detail::isolatedMark() = true;
  }
 /// no copy, since its end puts back the mark of its thread
 IsolationScope( const IsolationScope & ) = delete;
 /// no copy, since its end puts back the mark of its thread
 IsolationScope & operator=( const IsolationScope & ) = delete;
 /// the mark of the thread back as it was before the scope
 ~IsolationScope() { detail::isolatedMark() = f_old; }

 /// true if the waits of the running thread are isolated
 [[nodiscard]] static bool active( void ) noexcept {
  return( detail::isolatedMark() );
  }

 private:
 bool f_old;  ///< the mark before the scope
 };

/// the call `f()` in an `IsolationScope` of the running thread, and its
/// result (since 0.2.0)
template< class F >
decltype( auto ) isolate( F && f )
{
 const IsolationScope scope;
 return( std::forward< F >( f )() );
 }

ADS_CONFIG_END

/*--------------------------------------------------------------------------*/
/*------------------------- THE GROUPS OF TASKS ----------------------------*/
/*--------------------------------------------------------------------------*/

namespace detail
{

/// a pause of the processor in a loop that waits for another thread [see
/// `Executor.tpp`]
inline void spinPause( unsigned & k ) noexcept;

/// the memory of a task of a group, \f$ b \f$ bytes aligned to \f$ a \f$,
/// from the allocator of an executor [see `TaskGroupCore::Host`]
using GroupAlloc = void * ( * )( std::size_t b , std::size_t a );

/// the memory \f$ p \f$ of a task, of \f$ b \f$ bytes aligned to
/// \f$ a \f$, given back to the allocator of the executor
using GroupFree = void ( * )( void * p , std::size_t b ,
			      std::size_t a ) noexcept;

/// a task of a group [see `TaskGroupCore`]: the call, kept until it is
/// made, its index, and the next task in the list of the group, first of
/// the tasks to make and then of those made
struct GroupTask
{
 /// what `act()` does to a task: its call made with the token of the
 /// source given and then destroyed (`kCall`), or the task freed with its
 /// call, if any is left (`kFree`)
 enum Act : unsigned char { kCall , kFree };

 /// does `a` to the task `t`: for `kCall` with the token of the source at
 /// `s`, for `kFree` giving its memory to `d` (to `operator delete` if
 /// `d` is `nullptr`)
 void ( *act )( GroupTask * t , Act a , const std::stop_source * s ,
		GroupFree d );
 GroupTask * next = nullptr;  ///< the next task in its list
 std::size_t index = 0;       ///< the calls of `run()` on the group before
 };

/// a task of a group whose call is \f$ f \f$, of the type `F`
template< class F >
struct GroupTaskOf : GroupTask
{
 /// the task of the call `f`
 template< class G >
 explicit GroupTaskOf( G && g ) : f( std::forward< G >( g ) ) {
  act = &GroupTaskOf::apply;
  }

 /// a task of the call `g` in the memory of `a` (of `operator new` if
 /// `a` is `nullptr`), given back to `d` if the call cannot be moved in
 template< class G >
 static GroupTaskOf * make( G && g , GroupAlloc a , GroupFree d ) {
  void * m = ( a != nullptr )
	       ? a( sizeof( GroupTaskOf ) , alignof( GroupTaskOf ) )
	       : ::operator new( sizeof( GroupTaskOf ) ,
				 std::align_val_t( alignof( GroupTaskOf ) ) );
  try {
   return( ::new( m ) GroupTaskOf( std::forward< G >( g ) ) );
   }
  catch( ... ) {
   release( m , d );
   throw;
   }
  }

 /// the memory `m` of a task given back to `d`, or to `operator delete`
 static void release( void * m , GroupFree d ) noexcept {
  if( d != nullptr )
   d( m , sizeof( GroupTaskOf ) , alignof( GroupTaskOf ) );
  else
   ::operator delete( m , std::align_val_t( alignof( GroupTaskOf ) ) );
  }

 /// does `a` to the task `t`: `f( token )` if \f$ f \f$ takes the token
 /// of the group, `f()` otherwise
 static void apply( GroupTask * t , Act a , const std::stop_source * s ,
		    GroupFree d ) {
  auto * me = static_cast< GroupTaskOf * >( t );
  if( a == kFree ) {
   me->~GroupTaskOf();
   release( me , d );
   return;
   }
  struct Reset  // the call destroyed also if it throws
  {
   std::optional< F > & f;
   ~Reset() { f.reset(); }
   } reset{ me->f };
  if constexpr( std::is_invocable_v< F & , std::stop_token > )
   ( *me->f )( s->get_token() );
  else
   ( *me->f )();
  }

 std::optional< F > f;  ///< the call, until it is made
 };

ADS_CONFIG_BEGIN( shared_runtime , ADS_SHARED_RUNTIME )

/// the state of a group of tasks, the same for every executor [see the
/// concept `TaskExecutor`]: the list of the tasks to make, in the order of
/// `run()`, the list of those made, in the order in which they returned,
/// the number of the tasks not returned yet, the source of the stop of the
/// group and its first exception. A thread makes a task by taking it out of
/// the first list (`runOne()`), so that each task is made once, by the
/// first thread that takes it: a thread of the executor, which the
/// executor sends to the group (each executor its way), or the thread that
/// waits for the group, which makes only the tasks of this group. The lock
/// of the lists is the mutex of the group, or that of the pool of threads
/// whose host it is told; it is held only to link and unlink a task (and,
/// for a pool, to link and unlink the group in its list of the groups with
/// tasks to make), never across a wait or a call of the user
class TaskGroupCore
{
 public:
 /// the index of no task, returned by `waitAny()` when none is left
 static constexpr std::size_t npos = std::size_t( -1 );

 /// the executor that sends its threads to the groups with tasks to make:
 /// its lock, under which the lists of the groups change, the calls made
 /// under it when the first task enters an empty list (`filled`) and when
 /// the last one leaves it (`emptied`), and the allocator of the tasks
 /// (`operator new` where they are `nullptr`)
 struct Host
 {
  std::mutex * lock;                                      ///< the lock
  void ( *filled )( void * , TaskGroupCore * ) noexcept;   ///< first in
  void ( *emptied )( void * , TaskGroupCore * ) noexcept;  ///< last out
  void * ctx;                                             ///< the host
  GroupAlloc allocate = nullptr;   ///< the memory of a task
  GroupFree deallocate = nullptr;  ///< and back
  };

 /// a group whose lock is its own, with no host
 TaskGroupCore( void ) = default;

 /// a group whose lock is that of the host `h` (its own if `h.lock` is
 /// `nullptr`), which it tells when its list of the tasks to make fills
 /// and empties
 explicit TaskGroupCore( const Host & h ) noexcept
     : f_lock( h.lock != nullptr ? h.lock : &f_own ) , f_filled( h.filled ) ,
       f_emptied( h.emptied ) , f_ctx( h.ctx ) , f_alloc( h.allocate ) ,
       f_free( h.deallocate ) { }

 /// no copy, since the host and the tasks hold its address
 TaskGroupCore( const TaskGroupCore & ) = delete;
 /// no copy, since the host and the tasks hold its address
 TaskGroupCore & operator=( const TaskGroupCore & ) = delete;

 /// the tasks not begun are dropped, those running waited for, their
 /// exceptions dropped
 ~TaskGroupCore() { finish(); }

 /// the task of the call \f$ f \f$ put last in the list of those to make;
 /// its index
 template< class F >
 std::size_t push( F && f ) {
  auto * t = GroupTaskOf< std::decay_t< F > >::make( std::forward< F >( f ) ,
						     f_alloc , f_free );
  f_pending.fetch_add( 1 , std::memory_order_relaxed );
  std::lock_guard< std::mutex > g( *f_lock );
  t->index = f_count++;
  if( f_tail != nullptr )
   f_tail->next = t;
  else {
   f_head = t;
   if( f_filled != nullptr )
    f_filled( f_ctx , this );
   }
  f_tail = t;
  return( t->index );
  }

 /// the first task to make, taken out of its list, or `nullptr` if none
 /// is left; under the lock of the group
 GroupTask * popLocked( void ) noexcept {
  GroupTask * t = f_head;
  if( t == nullptr )
   return( nullptr );
  f_head = t->next;
  t->next = nullptr;
  if( f_head == nullptr ) {
   f_tail = nullptr;
   if( f_emptied != nullptr )
    f_emptied( f_ctx , this );
   }
  return( t );
  }

 /// makes the task `t`, taken out of the list: its call, unless the group
 /// has been asked to stop, with the mark of the caller of a run cleared
 /// [see `isRunCaller()`] and the group on the stack of the groups of the
 /// thread; then the task pushed on the stack of those made by a
 /// compare-and-swap (or freed if its call was not made), and the count of
 /// the tasks not returned decremented, the last access of the thread to
 /// the group
 void execute( GroupTask * t ) noexcept {
  if( f_stop.stop_requested() )
   t->act( t , GroupTask::kFree , nullptr , f_free );
  else {
   {
    RunCaller frame( false );  // not a call of a run
    const Frame *& top = frames();
    const Frame here{ this , top };
    top = &here;
    try {
     t->act( t , GroupTask::kCall , &f_stop , f_free );
     }
    catch( ... ) {
     std::lock_guard< std::mutex > g( *f_lock );
     if( ! f_error )
      f_error = std::current_exception();
     f_stop.request_stop();
     }
    top = here.below;
    }
   t->next = f_done.load( std::memory_order_relaxed );
   while( ! f_done.compare_exchange_weak(
     t->next , t , std::memory_order_release , std::memory_order_relaxed ) ) {
    }
   }
  f_pending.fetch_sub( 1 , std::memory_order_release );
  }

 /// makes the first task to make, if any; false if none was left
 bool runOne( void ) {
  GroupTask * t;
  {
   std::lock_guard< std::mutex > g( *f_lock );
   t = popLocked();
   }
  if( t == nullptr )
   return( false );
  execute( t );
  return( true );
  }

 /// true if a task is left to make, read under the lock of the group
 [[nodiscard]] bool queued( void ) {
  std::lock_guard< std::mutex > g( *f_lock );
  return( f_head != nullptr );
  }

 /// makes the tasks left to make, then waits for those running, and
 /// throws again the first exception of a task; the group is then empty,
 /// the stop and the exception cleared
 void wait( void ) {
  refuseNested( "wait" );
  drain();
  std::exception_ptr e;
  {
   std::lock_guard< std::mutex > g( *f_lock );
   e = std::exchange( f_error , nullptr );
   }
  if( f_stop.stop_requested() )
   f_stop = std::stop_source();
  if( e )
   std::rethrow_exception( e );
  }

 /// the index of the first task returned that no call has returned yet,
 /// making the tasks to make while none has returned; `npos` if none is
 /// left, made or to make
 [[nodiscard]] std::size_t waitAny( void ) {
  refuseNested( "wait_any" );
  unsigned k = 0;
  for( ; ; ) {
   if( const std::size_t i = takeDone(); i != npos )
    return( i );
   if( runOne() )
    continue;
   if( f_pending.load( std::memory_order_acquire ) == 0 )
    return( takeDone() );  // made before the count fell to 0, if any
   detail::spinPause( k );
   }
  }

 /// asks the tasks to stop: those not begun are not made, and those
 /// running see it on their token
 void cancel( void ) noexcept { f_stop.request_stop(); }

 /// true if the group has been asked to stop since its last `wait()`
 [[nodiscard]] bool cancelled( void ) const noexcept {
  return( f_stop.stop_requested() );
  }

 /// the tasks not begun dropped and those running waited for, with no
 /// exception: the end of a group
 void finish( void ) noexcept {
  f_stop.request_stop();
  drain();
  }

 /// the neighbours of the group in the list of its host, which the host
 /// alone reads and writes under its lock
 TaskGroupCore * f_prev = nullptr;
 TaskGroupCore * f_next = nullptr;  ///< see f_prev

/*--------------------------------------------------------------------------*/
 private:
 /// a group whose task runs on the thread, and the entry below
 using Frame = runtime::GroupEntry;

 /// the refusal of a wait inside a task of the group, which would wait
 /// for itself: checked at every level of the contracts, `NDEBUG`
 /// included, since the alternative is a wait that never ends
 void refuseNested( const char * func ) const {
  for( const Frame * s = frames() ; s != nullptr ; s = s->below )
   if( s->group == this )
    detail::violated( "precondition" , "! waitNestedInATaskOfTheGroup()" ,
		      func ,
		      __FILE__ , __LINE__ );
  }

 /// makes the tasks to make and waits for those running, then frees the
 /// tasks made
 void drain( void ) noexcept {
  unsigned k = 0;
  for( ; ; ) {
   if( runOne() )
    continue;
   if( f_pending.load( std::memory_order_acquire ) == 0 )
    break;
   detail::spinPause( k );
   }
  GroupTask * t = std::exchange( f_mine , nullptr );
  while( t != nullptr )
   t->act( std::exchange( t , t->next ) , GroupTask::kFree , nullptr ,
	   f_free );
  t = f_done.exchange( nullptr , std::memory_order_acquire );
  while( t != nullptr )
   t->act( std::exchange( t , t->next ) , GroupTask::kFree , nullptr ,
	   f_free );
  }

 /// the index of the first task made and not taken, which is freed, or
 /// `npos` if none: the first of the tasks taken before, else of the
 /// stack of those made, taken whole by an exchange and reversed, so that
 /// they come in the order in which they returned (the stack is pushed by
 /// many threads and taken whole by one, hence no ABA)
 std::size_t takeDone( void ) {
  if( f_mine == nullptr ) {
   GroupTask * s = f_done.exchange( nullptr , std::memory_order_acquire );
   while( s != nullptr ) {
    GroupTask * n = s->next;
    s->next = f_mine;
    f_mine = s;
    s = n;
    }
   if( f_mine == nullptr )
    return( npos );
   }
  GroupTask * t = f_mine;
  f_mine = t->next;
  const std::size_t i = t->index;
  t->act( t , GroupTask::kFree , nullptr , f_free );
  return( i );
  }

 /// the top of the stack of the groups whose tasks run on the thread,
 /// when the state is in the headers
 static inline thread_local const Frame * tl_frame = nullptr;

 /// the top of the stack of the groups whose tasks run on the thread:
 /// `tl_frame`, or its field in `ADS::runtime` with `ADS_SHARED_RUNTIME`
 [[nodiscard]] static const Frame *& frames( void ) noexcept {
  if constexpr( runtime::kShared )
   return( runtime::here().groups );
  else
   return( tl_frame );
  }

 std::mutex f_own;              ///< the lock, with no host
 std::mutex * f_lock = &f_own;  ///< the lock of the lists
 void ( *f_filled )( void * , TaskGroupCore * ) noexcept = nullptr;
 void ( *f_emptied )( void * , TaskGroupCore * ) noexcept = nullptr;
 void * f_ctx = nullptr;        ///< the host
 GroupAlloc f_alloc = nullptr;  ///< the memory of a task
 GroupFree f_free = nullptr;    ///< and back
 GroupTask * f_head = nullptr;  ///< the first task to make
 GroupTask * f_tail = nullptr;  ///< the last task to make
 /// the tasks made, the last on top, pushed by the threads that made them
 std::atomic< GroupTask * > f_done{ nullptr };
 /// the tasks made taken from f_done by the thread that waits, the first
 /// returned first
 GroupTask * f_mine = nullptr;
 std::size_t f_count = 0;                    ///< the calls of run()
 std::atomic< std::size_t > f_pending{ 0 };  ///< the tasks not returned
 std::stop_source f_stop;                    ///< the stop of the group
 std::exception_ptr f_error;                 ///< its first exception
 };

/// the operations of a group of tasks, on the state that the group `D`
/// gives by `core()`, which `D::ticket()` tells the executor after each
/// task handed to the group (see \ref theory_parallel_groups)
template< class D >
class TaskGroupFace
{
 public:
 /// the index of no task, returned by `wait_any()` when none is left
 static constexpr std::size_t npos = TaskGroupCore::npos;

 /// hands the group the task \f$ f \f$, a call `f()`, or `f( token )`
 /// with the `std::stop_token` of the group, which a long task reads to
 /// return early after a `cancel()`; returns its index, the number of the
 /// calls of `run()` on the group before it; any thread may call it, a
 /// task of the group too
 template< class F >
 std::size_t run( F && f ) {
  const std::size_t i = self().core().push( std::forward< F >( f ) );
  self().ticket();
  return( i );
  }

 /// returns when all the tasks handed to the group have returned, making
 /// on the calling thread those that no thread has begun (only those of
 /// this group), and throws again the first exception of a task; the
 /// group may then be used again, its stop cleared
 /// \pre the caller is not a task of the group, checked at every level of
 /// the contracts (the wait would never end)
 void wait( void ) { self().core().wait(); }

 /// the index of a task that has returned and that no call of
 /// `wait_any()` has returned yet, the first to return, making on the
 /// calling thread the tasks that no thread has begun while none has
 /// returned; `npos` if no task is left, returned or to make; the other
 /// tasks go on (a `cancel()` stops them); a task that threw counts as
 /// returned, its exception kept for `wait()`, and a task not made after
 /// a `cancel()` is never returned
 /// \pre the caller is not a task of the group, checked at every level of
 /// the contracts
 [[nodiscard]] std::size_t wait_any( void ) {
  return( self().core().waitAny() );
  }

 /// asks the tasks to stop: those not begun are never made, and those
 /// running see it on their `std::stop_token`
 void cancel( void ) noexcept { self().core().cancel(); }

 /// true if the group has been asked to stop, by `cancel()` or by the
 /// exception of a task, since its last `wait()`
 [[nodiscard]] bool cancelled( void ) const noexcept {
  return( static_cast< const D & >( *this ).core().cancelled() );
  }

 protected:
 /// no group of its own
 TaskGroupFace( void ) = default;
 /// no copy
 TaskGroupFace( const TaskGroupFace & ) = delete;
 /// no copy
 TaskGroupFace & operator=( const TaskGroupFace & ) = delete;
 /// destroyed only as a group
 ~TaskGroupFace() = default;

 private:
 D & self( void ) { return( static_cast< D & >( *this ) ); }
 };

ADS_CONFIG_END

}  // end( namespace detail )

/*--------------------------------------------------------------------------*/
/*---------------------------- CLASS Sequential ----------------------------*/
/*--------------------------------------------------------------------------*/

ADS_CONFIG_BEGIN( shared_runtime , ADS_SHARED_RUNTIME )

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

 /// the call \f$ f( 0 ) \f$ on the calling thread if \f$ p = 1 \f$, none
 /// if \f$ p = 0 \f$, unless the token is set; false, with no call, if
 /// \f$ p > 1 \f$ or the token is set (since 0.2.0)
 template< class F >
 static bool try_run( std::size_t p , F && f , std::stop_token s = {} ) {
  if( ( p > 1 ) || s.stop_requested() )
   return( p == 0 );
  detail::RunCaller caller;
  if( p == 1 )
   f( 0 );
  return( true );
  }

 /// the call \f$ f( 0 , 1 ) \f$ on the calling thread, a run of width 1,
 /// if \f$ p = 1 \f$, or if \f$ p > 1 \f$ and `how` is `alone`; the
 /// width, 0 if no call was made (\f$ p = 0 \f$, the token set, or
 /// \f$ p > 1 \f$ refused) (since 0.2.0)
 template< class F >
 static std::size_t run_upto( std::size_t p , F && f ,
			      RunFallback how = RunFallback::alone ,
			      std::stop_token s = {} ) {
  if( ( p == 0 ) || s.stop_requested() ||
      ( ( p > 1 ) && ( how == RunFallback::refuse ) ) )
   return( 0 );
  detail::RunCaller caller;
  f( std::size_t( 0 ) , std::size_t( 1 ) );
  return( 1 );
  }

 /// the executor itself, a team of its one thread (since 0.2.0)
 [[nodiscard]] static Sequential split( std::size_t ) {
  return( Sequential() );
  }

 /// a group of tasks on the calling thread [see the concept
 /// `TaskExecutor`]: the thread that waits makes the tasks, in the order
 /// of `run()`, `wait_any()` one at a time and `wait()` all of them (since
 /// 0.2.0)
 class task_group : public detail::TaskGroupFace< task_group >
 {
  public:
  /// a group on the executor
  explicit task_group( Sequential & ) { }

  private:
  friend class detail::TaskGroupFace< task_group >;

  detail::TaskGroupCore & core( void ) { return( f_core ); }
  const detail::TaskGroupCore & core( void ) const { return( f_core ); }
  /// nothing to tell, the tasks waiting for the thread that waits
  static void ticket( void ) { }

  detail::TaskGroupCore f_core;  ///< the state of the group
  };
 };  // end( class Sequential )

ADS_CONFIG_END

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
