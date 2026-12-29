/*--------------------------------------------------------------------------*/
/*----------------------------- File Runtime.h -----------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * The state of the runtime of ADS that is not in an object: the state of
 * each thread (the stack of the pools of threads on which it runs, the mark
 * of the caller of a run, the stack of the groups of tasks whose tasks it
 * makes, the stack of the scopes of the client and that of the runs of the
 * teams whose caller it is, the mark of its isolated waits, the marks of
 * the calls of the executors, the hooks of the channel of modifications
 * that it closes, its bin of hazard pointers and its index in the inboxes)
 * and the objects of the whole process (the domain of the hazard pointers,
 * the indices of the inboxes, the pools of size classes of `global()` and
 * the counters that give the identities of the pools and of the concurrent
 * tables).
 *
 * By default (`ADS_SHARED_RUNTIME` 0) each of them is an `inline
 * thread_local` variable, or a static object of an inline function, of the
 * header that uses it, and the program is made of headers alone. An inline
 * variable is one for the whole program only where the linker merges its
 * copies: a shared library built with `-fvisibility=hidden` (or with a
 * script of versions that hides them), and every DLL of Windows, whose
 * `thread_local` data cannot be imported, keep a copy of their own. A pool
 * of threads made in one module and used by the code of another then loses
 * the protocol of the nested calls: a worker that runs the code of the
 * other module sees an empty stack of pools, enters the pool as an
 * external thread, waits for the slot that its own call holds, and the
 * refusal of a nested run, `isRunCaller()` and the refusal of a wait
 * inside a task of its group no longer see the calls made in the first
 * module.
 *
 * With `ADS_SHARED_RUNTIME` 1 the state is in the library `ADS::runtime`,
 * always a shared library (a static copy in each module would split the
 * state again), which the targets `ADS::ADS` and `ADS::core` link and
 * which exports the functions below: `threadState()`, a reference to the
 * one `ThreadState` of the calling thread, `tagIndex()` for the marks of
 * the executors of a tag, `processObject()` for the objects of the process
 * and `atThreadExit()` for what a thread gives back when it ends. The
 * headers then reach the state only through them: each module keeps, in a
 * variable of the thread of its own, the address of the `ThreadState`
 * [see `here()`], whose copies all point to the one state, and keeps no
 * other variable of the thread nor static object of the runtime that is
 * used, but the caches whose copies change no result (the heap of a thread
 * in a pool of size classes, found again by the identity of the pool,
 * which is of the process). The macro is the same
 * in every unit of a program: the classes whose code depends on it (the
 * pool of threads, the executors, the marks of the calls, the groups of
 * tasks, the pools of size classes and the hazard pointers) are in the
 * inline namespace `cfg_shared_runtime< b >` [see `Namespace.h`], so that
 * a function of a unit of one mode that takes such a class from a unit of
 * the other fails to link instead of running on two copies of the state,
 * and a unit of mode 1 does not link without `ADS::runtime`.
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

#ifndef __ADS_Runtime
 #define __ADS_Runtime
/* self-identification: #endif constant */

/*--------------------------------------------------------------------------*/
/*------------------------------ INCLUDES ----------------------------------*/
/*--------------------------------------------------------------------------*/

#include <cstddef>
#include <cstdint>

#include "ADS/Namespace.h"

/// 1 when the state of the runtime is in the shared library `ADS::runtime`,
/// 0 (the default) when it is in the headers; the targets of ADS define it
/// in every unit that links them, from the option of the build
#ifndef ADS_SHARED_RUNTIME
 #define ADS_SHARED_RUNTIME 0
#endif

/// the macro of the functions that ADS::runtime exports, written by the
/// build of the library (GenerateExportHeader of CMake, or the makefile):
/// the import of a DLL, or the default visibility of a shared object
#if ADS_SHARED_RUNTIME
 #include "ADS/RuntimeExport.h"
#endif
#ifndef ADS_RUNTIME_API
 #define ADS_RUNTIME_API
#endif

/*--------------------------------------------------------------------------*/
/*--------------------------- NAMESPACE ------------------------------------*/
/*--------------------------------------------------------------------------*/

namespace ADS::detail::runtime
{

/// true when the state of the runtime is in `ADS::runtime`
inline constexpr bool kShared = ADS_SHARED_RUNTIME != 0;

/// an entry of the stack of the pools of threads of a thread: the pool,
/// the slot of the thread in it and the entry below, `nullptr` for none;
/// the top is in the state of the thread, the entries below in the frames
/// of the calls, which put them back on return
struct PoolEntry
{
 void * pool;              ///< the pool, `nullptr` for the empty stack
 std::size_t slot;         ///< the slot in the pool
 const PoolEntry * below;  ///< the entry below, `nullptr` for none
 };

/// an entry of the stack of the groups of tasks whose tasks a thread makes:
/// the group and the entry below, `nullptr` for none, in the frames of the
/// calls of the tasks
struct GroupEntry
{
 const void * group;        ///< the group of the task
 const GroupEntry * below;  ///< the entry below, `nullptr` for none
 };

/// an entry of the stack of the scopes of the client on a thread [see
/// `ContextScope` in `Executor.h`]: its label, which ADS never reads,
/// whether a scope of the stack holds the thread for a computation of a
/// pool, and the entry below, `nullptr` for none; in the frames of the
/// scopes, which put the one below back on return
struct ScopeEntry
{
 const void * label;        ///< the label of the client
 const ScopeEntry * below;  ///< the entry below, `nullptr` for none
 bool held;                 ///< this scope, or one below, holds the thread
 };

/// an entry of the stack of the runs of the teams [see `ThreadPool::Team`]
/// whose caller a thread is: the team (the pool for a run of the pool
/// opened by `try_run()` or `run_upto()`) and the entry below, `nullptr`
/// for none, in the frames of the runs
struct RunEntry
{
 const void * team;       ///< the team of the run
 const RunEntry * below;  ///< the entry below, `nullptr` for none
 };

/// the state of a thread, one for the whole process in `ADS::runtime`: a
/// header reaches it by `here()`, once per operation; every field is made
/// by constant initialization and has no destructor
struct ThreadState
{
 PoolEntry pools{ nullptr , 0 , nullptr };  ///< the top of the pools
 const GroupEntry * groups = nullptr;     ///< the top of the groups
 const ScopeEntry * scope = nullptr;      ///< the top of the scopes
 const RunEntry * runs = nullptr;         ///< the top of the runs of teams
 bool runCaller = false;                  ///< in the call of a caller of a run
 bool farmInside = false;                 ///< in a call of `FastFlowExecutor`
 bool inboxGone = false;      ///< the index of the inboxes given back
 bool isolated = false;       ///< its waits isolated [see `IsolationScope`]
 std::uint64_t inside = 0;    ///< the marks of the tags, bit `tagIndex()`
 void * arena = nullptr;      ///< the arena of `TBBExecutor` running
 void * channel = nullptr;    ///< the hooks of the channel being closed
 void * hazardBin = nullptr;  ///< the bin of the hazard pointers
 /// the index of the thread in the inboxes, none until its first push
 std::size_t inboxIndex = std::size_t( -1 );
 };

/// the marks of the tags that `ThreadState::inside` holds
inline constexpr unsigned kTags = 64;

/// the state of the calling thread, the same in every module (in
/// `ADS::runtime` only)
[[nodiscard]] ADS_RUNTIME_API ThreadState & threadState( void ) noexcept;

/// the state of the calling thread, `threadState()` read once per thread
/// and per module and kept in a variable of the thread of the module: the
/// copies that the modules hold of that variable all point to the one
/// state of the thread, so that a module pays for an access what it pays
/// for its own variables of the thread, plus one load
[[nodiscard]] inline ThreadState & here( void ) noexcept
{
 thread_local ThreadState * s = nullptr;
 if( s == nullptr ) [[unlikely]]
  s = &threadState();
 return( *s );
 }

/// the index, smaller than `kTags`, of the tag named `name`, the same in
/// every module: the first call with a name gives it the next one (in
/// `ADS::runtime` only)
/// \throws std::length_error on the tag `kTags + 1`
[[nodiscard]] ADS_RUNTIME_API unsigned tagIndex( const char * name );

/// the object of the process named `name`: the first call, in any module,
/// makes it with `make`, and the others return it; it lives until the
/// process ends, and is never destroyed (in `ADS::runtime` only)
[[nodiscard]] ADS_RUNTIME_API void * processObject( const char * name ,
						    void * ( *make )( void ));

/// `f( a )` when the calling thread ends, in the reverse order of the
/// calls; `threadState()` is still there for `f`, the objects of the
/// process too (in `ADS::runtime` only)
ADS_RUNTIME_API void atThreadExit( void ( *f )( void * ) , void * a );

/// the object of type `T` of the process named `name`, made by `T()`, as
/// `processObject()` (in `ADS::runtime` only); the caller keeps the
/// reference in a static object of its own, and names one type by one
/// name, e.g., by `std::source_location::current().function_name()` in
/// the one function that calls it, which carries the arguments of its
/// template
template< class T >
[[nodiscard]] T & processWide( const char * name )
{
 return( *static_cast< T * >(
   processObject( name , []( void ) -> void * { return( new T() ); } ) ) );
 }

}  // end( namespace ADS::detail::runtime )

/*--------------------------------------------------------------------------*/

#endif /* Runtime.h included */

/*--------------------------------------------------------------------------*/
/*-------------------------- End File Runtime.h ----------------------------*/
/*--------------------------------------------------------------------------*/
