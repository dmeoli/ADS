/*--------------------------------------------------------------------------*/
/*------------------------- File ContextExecutor.h -------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * The executor that carries a context from the frame that hands a task to
 * the task, beyond the book (since 0.2.0): `ContextExecutor< E >` decorates
 * any executor \f$ E \f$ [see `Executor.h`], whose operations it forwards,
 * and wraps each task that they make, the calls of `bulk()` and of `run()`,
 * the two calls of `invoke()` and the tasks of a group, between a
 * restoration of the context of the frame that handed it and the
 * restoration of the context of the thread that runs it. The context is
 * opaque to ADS: it is (i) the stack of the scopes of the frame [see
 * `ContextScope` in `Executor.h`], which the task sees as the stack of its
 * thread for its time (the stack of the thread that runs it is put aside),
 * or, for a task of a group, which may outlive the frame, a copy of the
 * scope on top, its label and whether a scope holds the thread; and (ii) a
 * handle
 * of the client, a pointer that ADS never reads, which two hooks of the
 * client make: `capture()` on the frame that hands the tasks, once per
 * operation, and `restore( h )` on the thread that runs a task, before its
 * body with the handle captured and after it with the handle that the
 * first call returned, i.e., the one that it replaced. A client keeps, e.g.,
 * the owners of its locks, a trace or a scope of cancellation in a variable
 * of the thread of its own, and installs the two functions that read and
 * write it; with no hook the decorator carries the label alone.
 *
 * A task that a thread runs while it waits (a task stolen by `ThreadPool`,
 * taken by oneTBB in a wait, run by OpenMP at a point of scheduling) thus
 * sees the context of its own frame and not that of the waiting thread,
 * whose context is back when the task returns; a task of an executor not
 * decorated, or a call of a thread of another runtime, sees the context of
 * its thread, i.e., the scopes that the client set on it. The decorator
 * costs, per task, the store and the restore of the top of the scopes of
 * the thread, two calls of the hooks if they are installed, and per
 * operation the capture; the state of the thread that it reaches is in
 * `ADS::runtime` with `ADS_SHARED_RUNTIME` [see `Runtime.h`], so that the
 * modules of a program see one context. The decorator holds a reference to
 * the executor, which must outlive it, and is an executor of the same
 * concepts (`WorkerExecutor`, `GangExecutor`, `TaskExecutor`) as \f$ E \f$.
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

#ifndef __ADS_ContextExecutor
 #define __ADS_ContextExecutor
/* self-identification: #endif constant */

/*--------------------------------------------------------------------------*/
/*------------------------------ INCLUDES ----------------------------------*/
/*--------------------------------------------------------------------------*/

#include "ADS/parallel/Executor.h"

#include <cstddef>
#include <stop_token>
#include <type_traits>
#include <utility>

/*--------------------------------------------------------------------------*/
/*--------------------------- NAMESPACE ------------------------------------*/
/*--------------------------------------------------------------------------*/

namespace ADS
{

/// the hooks of the client that make and install the handle of a context
/// [see `ContextExecutor`]: `capture( user )`, on the frame that hands the
/// tasks, gives the handle of its context; `restore( user , h )`, on the
/// thread that runs a task, installs the handle `h` and returns the one
/// that it replaced. Both may be `nullptr`, and then no handle is carried;
/// neither may throw. ADS never reads `user` nor a handle
struct ContextHooks
{
 void * ( *capture )( void * user ) noexcept = nullptr;  ///< on handing
 void * ( *restore )( void * user , void * h ) noexcept = nullptr;  ///< run
 void * user = nullptr;  ///< the argument of both
 };

namespace detail
{

// the decorator reaches the state of the thread, in the namespace of its
// place [see Runtime.h]
ADS_CONFIG_BEGIN( shared_runtime , ADS_SHARED_RUNTIME )

/// the context of the frame that hands a task: the top of the stack of
/// its scopes, and the handle of the client
struct Context
{
 const runtime::ScopeEntry * scope;  ///< the top of the scopes, if any
 void * handle;                      ///< the handle of the client
 };

/// the context `c` installed for the scope of a task, and that of the
/// thread put back after it, the exception of the task included: the
/// stack of the scopes of the frame, which outlives the task (`bulk()`,
/// `invoke()` and `run()`), or a copy of the scope on top, for a task of a
/// group, which may outlive it
class ContextFrame
{
 public:
 /// the context `c` of a frame that outlives the task
 ContextFrame( const ContextHooks & h , const Context & c ) noexcept
     : f_scope( c.scope ) , f_hooks( h ) ,
       f_old( h.restore != nullptr ? h.restore( h.user , c.handle )
				   : nullptr ) { }
 /// the context `c` whose scope on top is `top`, a copy
 ContextFrame( const ContextHooks & h , const Context & c ,
	       const runtime::ScopeEntry & top ) noexcept
     : f_scope( top.label , top.held ) , f_hooks( h ) ,
       f_old( h.restore != nullptr ? h.restore( h.user , c.handle )
				   : nullptr ) { }
 ContextFrame( const ContextFrame & ) = delete;
 ContextFrame & operator=( const ContextFrame & ) = delete;
 ~ContextFrame() {
  if( f_hooks.restore != nullptr )
   f_hooks.restore( f_hooks.user , f_old );
  }

 private:
 ScopeFrame f_scope;            ///< the label and the hold of the task
 const ContextHooks & f_hooks;  ///< the hooks
 void * f_old;                  ///< the handle of the thread before
 };

/// the lock of the workers of the decorator of `E`, if `E` has one
template< class E >
struct ContextLock
{ };

/// the lock of the workers of `E`
template< class E >
 requires requires { typename E::lock_type; }
struct ContextLock< E >
{
 /// the lock of the data shared by the workers of `run()`, that of `E`
 using lock_type = typename E::lock_type;
 };

/// the groups of tasks of the decorator `D` of `E`, if `E` has groups
template< class D , class E >
struct ContextGroups
{ };

/// the groups of tasks of the decorator `D` of `E`
template< class D , class E >
 requires TaskExecutor< E >
struct ContextGroups< D , E >
{
 /// a group of tasks of `E`, each of which takes the context of the frame
 /// that hands it to the group by `run()`
 class task_group
 {
  public:
  /// the index of no task, returned by `wait_any()` when none is left
  static constexpr std::size_t npos = std::size_t( -1 );

  /// a group on the executor of the decorator `d`
  explicit task_group( D & d ) : f_d( d ) , f_group( d.inner() ) { }

  /// `run( f )` of the group of `E`, the task with the context of the
  /// calling frame
  template< class F >
  std::size_t run( F && f ) {
   const Context c = f_d.capture();
   const runtime::ScopeEntry top =
     c.scope != nullptr ? *c.scope
			: runtime::ScopeEntry{ nullptr , nullptr , false };
   const ContextHooks * const h = &f_d.hooks();
   if constexpr( std::is_invocable_v< std::decay_t< F > & , std::stop_token > )
    return( f_group.run(
      [ c , top , h ,
	g = std::forward< F >( f ) ]( std::stop_token t ) mutable {
       const ContextFrame frame( *h , c , top );
       g( std::move( t ) );
       } ) );
   else
    return(
      f_group.run( [ c , top , h ,
		     g = std::forward< F >( f ) ]( void ) mutable {
       const ContextFrame frame( *h , c , top );
       g();
       } ) );
   }

  /// `wait()` of the group of `E`
  void wait( void ) { f_group.wait(); }

  /// `wait_any()` of the group of `E`
  [[nodiscard]] std::size_t wait_any( void ) { return( f_group.wait_any() ); }

  /// `cancel()` of the group of `E`
  void cancel( void ) noexcept { f_group.cancel(); }

  /// `cancelled()` of the group of `E`
  [[nodiscard]] bool cancelled( void ) const noexcept {
   return( f_group.cancelled() );
   }

  private:
  D & f_d;                         ///< the decorator
  typename E::task_group f_group;  ///< the group of E
  };
 };

ADS_CONFIG_END

}  // end( namespace detail )

ADS_CONFIG_BEGIN( shared_runtime , ADS_SHARED_RUNTIME )

/*--------------------------------------------------------------------------*/
/*------------------------- CLASS ContextExecutor --------------------------*/
/*--------------------------------------------------------------------------*/

/// the executor `E` whose tasks take the context of the frame that hands
/// them [see the file]
template< Executor E >
class ContextExecutor : public detail::ContextLock< E > ,
			public detail::ContextGroups< ContextExecutor< E > ,
						      E >
{
 public:
 /// the decorator of `e`, which must outlive it, with the hooks `h`
 explicit ContextExecutor( E & e , ContextHooks h = {} ) noexcept
     : f_e( e ) , f_hooks( h ) { }

 /// the executor decorated
 [[nodiscard]] E & inner( void ) const noexcept { return( f_e ); }

 /// the hooks of the client
 [[nodiscard]] const ContextHooks & hooks( void ) const noexcept {
  return( f_hooks );
  }

 /// the context of the calling frame, as a task takes it
 [[nodiscard]] detail::Context capture( void ) const noexcept {
  return( detail::Context{
    detail::scopeTop() ,
    f_hooks.capture != nullptr ? f_hooks.capture( f_hooks.user ) : nullptr } );
  }

 /// the number of threads of `E`
 [[nodiscard]] std::size_t concurrency( void ) const {
  return( f_e.concurrency() );
  }

 /// `bulk( n , f )` of `E`, each call with the context of the caller
 template< class F >
 void bulk( std::size_t n , F && f ) {
  const detail::Context c = capture();
  f_e.bulk( n , [ & ]( std::size_t i ) {
   const detail::ContextFrame frame( f_hooks , c );
   f( i );
   } );
  }

 /// `invoke( f , g )` of `E` (or `bulk()` of two calls, if it has none),
 /// both calls with the context of the caller
 template< class F , class G >
 void invoke( F && f , G && g ) {
  const detail::Context c = capture();
  auto ff = [ & ]( void ) {
   const detail::ContextFrame frame( f_hooks , c );
   f();
   };
  auto gg = [ & ]( void ) {
   const detail::ContextFrame frame( f_hooks , c );
   g();
   };
  parallelInvoke( f_e , ff , gg );
  }

 /// `run( p , f )` of `E`, each call with the context of the caller
 template< class F >
  requires WorkerExecutor< E >
 void run( std::size_t p , F && f ) {
  const detail::Context c = capture();
  f_e.run( p , [ & ]( std::size_t i ) {
   const detail::ContextFrame frame( f_hooks , c );
   f( i );
   } );
  }

 /// `try_run( p , f , token )` of `E`, each call with the context of the
 /// caller
 template< class F >
  requires GangExecutor< E >
 bool try_run( std::size_t p , F && f , std::stop_token token = {} ) {
  const detail::Context c = capture();
  return( f_e.try_run(
    p ,
    [ & ]( std::size_t i ) {
     const detail::ContextFrame frame( f_hooks , c );
     f( i );
     } ,
    std::move( token ) ) );
  }

 /// `run_upto( p , f , how , token )` of `E`, each call with the context
 /// of the caller
 template< class F >
  requires GangExecutor< E >
 std::size_t run_upto( std::size_t p , F && f ,
		       RunFallback how = RunFallback::alone ,
		       std::stop_token token = {} ) {
  const detail::Context c = capture();
  return( f_e.run_upto(
    p ,
    [ & ]( std::size_t i , std::size_t w ) {
     const detail::ContextFrame frame( f_hooks , c );
     f( i , w );
     } ,
    how , std::move( token ) ) );
  }

 private:
 E & f_e;               ///< the executor decorated
 ContextHooks f_hooks;  ///< the hooks of the client
 };

ADS_CONFIG_END

}  // end( namespace ADS )

/*--------------------------------------------------------------------------*/

#endif /* ContextExecutor.h included */

/*--------------------------------------------------------------------------*/
/*---------------------- End File ContextExecutor.h ------------------------*/
/*--------------------------------------------------------------------------*/
