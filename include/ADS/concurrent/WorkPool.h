/*--------------------------------------------------------------------------*/
/*---------------------------- File WorkPool.h -----------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * The work pools of a parallel best-first search, beyond the book: the
 * concept `WorkPool` of the structures that hold the open pairs
 * \f$ ( k , x ) \f$ (or \f$ ( k , b , x ) \f$, with a bound \f$ b \f$
 * apart from the key) of \f$ p \f$ workers, so that a scheme may take its
 * pool as a parameter, as it takes its executor [see `WorkerExecutor` of
 * `Executor.h`], and the adapter `SharedWorkPool` of the queues shared by
 * all the workers through a handle each.
 *
 * A pool is indexed by the worker \f$ w < p \f$ that calls it: `push( w ,
 * k , x )` (`push( w , k , b , x )` when `bounded`), `pop( w )`, which
 * returns a pair or nothing, `minBound( w )`, the least bound (the least
 * key, when the pairs have no bound) of the pairs that \f$ w \f$ may pop
 * next, `size( w )` and `empty( w )`, `drain( w , f )`, which hands to
 * \f$ f \f$ and removes those pairs (e.g., all of them, once the bound
 * cannot improve the incumbent [see `Incumbent.h`]), and `leftovers( f )`,
 * which hands to \f$ f \f$ every pair left once no worker runs (e.g., the
 * open nodes of a search stopped by a limit, which an incremental search
 * resumes from). The termination is left to the scheme: `StealingFrontier`
 * returns nothing from `pop( w )` only when no worker holds a pair, while
 * a shared queue returns nothing when it is empty at that moment, and the
 * scheme decides by a counter of its own whether the search is over (as
 * the schemes on a `MultiQueue` do). `pop( w , choose )`, the pop that
 * chooses its victim, is a capability that a pool may have
 * (`ChoosingWorkPool`), not a part of the concept.
 *
 * The models are `StealingFrontier`, whose pairs are held by their
 * workers (`minBound( w )`, `size( w )` and `drain( w , f )` are then
 * those of the queue of \f$ w \f$, for \f$ w \f$ alone), and
 * `SharedWorkPool< MultiQueue >` and `SharedWorkPool<
 * LockFreePriorityQueue >`, whose pairs are shared (`minBound( w )` and
 * `drain( w , f )` then concern the whole pool, any worker may call them,
 * and `size( w )` counts the pushes and the pops of all the workers, read
 * by relaxed loads, exact when no operation runs). The concept is checked
 * at compile time and costs nothing: a scheme that takes its pool by a
 * template parameter calls its members directly, with no virtual call.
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

#ifndef __ADS_WorkPool
 #define __ADS_WorkPool
/* self-identification: #endif constant */

/*--------------------------------------------------------------------------*/
/*------------------------------ INCLUDES ----------------------------------*/
/*--------------------------------------------------------------------------*/

#include "ADS/Contract.h"
#include "ADS/concurrent/LockFreePriorityQueue.h"
#include "ADS/concurrent/MultiQueue.h"
#include "ADS/concurrent/StealablePriorityQueue.h"

#include <algorithm>
#include <atomic>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <type_traits>
#include <utility>
#include <vector>

/*--------------------------------------------------------------------------*/
/*--------------------------- NAMESPACE ------------------------------------*/
/*--------------------------------------------------------------------------*/

namespace ADS
{

/*--------------------------------------------------------------------------*/
/*--------------------------- CONCEPT WorkPool -----------------------------*/
/*--------------------------------------------------------------------------*/

/// the type of the bounds of the pool P: `P::Bound` if its pairs have
/// bounds, its keys otherwise
template< class P >
using work_pool_bound_t =
  std::conditional_t< P::bounded , typename P::Bound , typename P::Key >;

/// the work pools of \f$ p \f$ workers indexed by the worker: the pushes
/// of a pair \f$ ( k , x ) \f$ (\f$ ( k , b , x ) \f$ when `bounded`), the
/// pops, which return a pair or nothing, the least bound that a worker may
/// pop next, the size and the emptiness seen by a worker, the drain of what
/// a worker may pop and the leftovers once no worker runs
template< class P >
concept WorkPool =
  requires( P & p , std::size_t w , typename P::Key k , typename P::Item x ,
	    const typename P::Entry & e ,
	    void ( &f )( typename P::Entry && ) )
{
   { P::bounded } -> std::convertible_to< bool >;
   { p.workers() } -> std::convertible_to< std::size_t >;
   { p.pop( w ) } -> std::same_as< std::optional< typename P::Entry > >;
   {
    p.minBound( w )
    } -> std::same_as< std::optional< work_pool_bound_t< P > > >;
   { p.size( w ) } -> std::convertible_to< std::size_t >;
   { p.empty( w ) } -> std::convertible_to< bool >;
   { p.drain( w , f ) } -> std::convertible_to< std::size_t >;
   { p.leftovers( f ) } -> std::convertible_to< std::size_t >;
   { e.key } -> std::convertible_to< typename P::Key >;
   { e.item } -> std::convertible_to< typename P::Item >;
   } &&
  ( ( ! P::bounded &&
      requires( P & p , std::size_t w , typename P::Key k ,
		typename P::Item x )
{
       p.push( w , k , x );
       } ) ||
    ( P::bounded && requires( P & p , std::size_t w , typename P::Key k ,
			      work_pool_bound_t< P > b , typename P::Item x ,
			      const typename P::Entry & e )
{
     p.push( w , k , b , x );
     { e.bound } -> std::convertible_to< work_pool_bound_t< P > >;
     } ) );

/// the work pools whose pop may choose the victim of its steals:
/// `pop( w , choose )`, `choose( w )` a worker or \f$ p \f$ for one at
/// random [see `StealingFrontier::pop()`]
template< class P >
concept ChoosingWorkPool =
  WorkPool< P > &&
  requires( P & p , std::size_t w , std::size_t ( &choose )( std::size_t ) )
{
   {
    p.pop( w , choose )
    } -> std::same_as< std::optional< typename P::Entry > >;
   };

/*--------------------------------------------------------------------------*/
/*------------------------- CLASS SharedWorkPool ---------------------------*/
/*--------------------------------------------------------------------------*/

/// the `WorkPool` of a priority queue Q shared by \f$ p \f$ workers through
/// a handle each, a `MultiQueue` or a `LockFreePriorityQueue`, which it
/// refers to: the handle of each worker, and its counts of the pushes and
/// of the pops, on a line of their own
template< class Q >
class SharedWorkPool
{

/*--------------------------------------------------------------------------*/
 public:
 using Queue = Q;                        ///< the queue
 using Key = typename Q::Key;            ///< the type of the keys
 using Item = typename Q::Item;          ///< the type of the items
 using Entry = typename Q::Entry;        ///< a pair, its key and its item
 using Bound = Key;                      ///< the bound of a pair, its key
 static constexpr bool bounded = false;  ///< the pairs have no bound

 /// the pool of \f$ p \f$ workers on the queue q, which must outlive it
 /// \pre \f$ p \ge 1 \f$
 SharedWorkPool( Q & q , std::size_t p ) : f_q( &q ) {
  ADS_PRE( p >= 1 );
  f_w.reserve( p );
  for( std::size_t i = 0 ; i < p ; ++i )
   f_w.emplace_back( q.handle() );
  }

 /// no copy, since the workers share it by its address
 SharedWorkPool( const SharedWorkPool & ) = delete;
 /// no copy, since the workers share it by its address
 SharedWorkPool & operator=( const SharedWorkPool & ) = delete;

 /// the queue
 [[nodiscard]] Q & queue( void ) { return( *f_q ); }

 /// the number of the workers, \f$ p \f$
 [[nodiscard]] std::size_t workers( void ) const { return( f_w.size() ); }

 /// pushes \f$ ( k , x ) \f$ by the handle of the worker \f$ w \f$
 /// \pre \f$ w < p \f$
 void push( std::size_t w , Key k , Item x ) {
  ADS_PRE( w < workers() );
  Worker & h = f_w[ w ];
  if constexpr( c_multi )
   h.h.push( std::move( k ) , std::move( x ) );
  else
   h.h.insert( std::move( k ) , std::move( x ) );
  h.pushed.store( h.pushed.load( std::memory_order_relaxed ) + 1 ,
		  std::memory_order_relaxed );
  }

 /// a pair popped by the handle of the worker \f$ w \f$ (the least of the
 /// queue, or about it in a relaxed queue), nothing if the queue looked
 /// empty
 /// \pre \f$ w < p \f$
 std::optional< Entry > pop( std::size_t w ) {
  ADS_PRE( w < workers() );
  Worker & h = f_w[ w ];
  std::optional< Entry > e;
  if constexpr( c_multi )
   e = h.h.tryPop();
  else
   e = h.h.tryDeleteMin();
  if( e )
   h.popped.store( h.popped.load( std::memory_order_relaxed ) + 1 ,
		   std::memory_order_relaxed );
  return( e );
  }

 /// the least key of the queue, nothing if it looked empty: the
 /// `minKey()` of a `MultiQueue`, or the `tryMinKey()` of a
 /// `LockFreePriorityQueue` by the handle of \f$ w \f$
 /// \pre \f$ w < p \f$
 [[nodiscard]] std::optional< Key > minBound( std::size_t w ) {
  ADS_PRE( w < workers() );
  if constexpr( c_multi )
   return( f_q->minKey() );
  else
   return( f_w[ w ].h.tryMinKey() );
  }

 /// the pushes less the pops of all the workers, each count read by a
 /// relaxed load, 0 if below; exact when no operation runs
 /// \pre \f$ w < p \f$
 [[nodiscard]] std::size_t size( std::size_t w ) const {
  ADS_PRE( w < workers() );
  std::int64_t n = 0;
  for( const Worker & h : f_w )
   n += std::int64_t( h.pushed.load( std::memory_order_relaxed ) ) -
	std::int64_t( h.popped.load( std::memory_order_relaxed ) );
  return( std::size_t( std::max< std::int64_t >( n , 0 ) ) );
  }

 /// whether the queue looked empty to `minBound( w )`
 /// \pre \f$ w < p \f$
 [[nodiscard]] bool empty( std::size_t w ) { return( ! minBound( w ) ); }

 /// the calls `f( e )` on the pairs popped by the worker \f$ w \f$ until a
 /// pop finds the queue empty, each removed (e.g., the pool pruned whole
 /// when its `minBound()` cannot improve the incumbent); their number
 /// \pre \f$ w < p \f$
 template< class F >
 std::size_t drain( std::size_t w , F && f ) {
  std::size_t n = 0;
  while( std::optional< Entry > e = pop( w ) ) {
   f( std::move( *e ) );
   ++n;
   }
  return( n );
  }

 /// the calls `f( e )` on the pairs left in the queue, each removed; their
 /// number
 /// \pre no worker calls the pool
 template< class F >
 std::size_t leftovers( F && f ) {
  return( drain( 0 , std::forward< F >( f ) ) );
  }

/*--------------------------------------------------------------------------*/
 private:
 /// whether the handles are those of a `MultiQueue` (`push()`, `tryPop()`
 /// and the `minKey()` of the queue), not those of a
 /// `LockFreePriorityQueue` (`insert()`, `tryDeleteMin()`, `tryMinKey()`)
 static constexpr bool c_multi =
   requires( typename Q::Handle & h ) { h.tryPop(); };

 /// a worker: its handle and its counts, on lines of their own
 struct alignas( 64 ) Worker
 {
  typename Q::Handle h;                      ///< the handle
  std::atomic< std::uint64_t > pushed{ 0 };  ///< the pushes, its own
  std::atomic< std::uint64_t > popped{ 0 };  ///< the pops, its own
  /// the worker of the handle h
  explicit Worker( typename Q::Handle && x ) : h( std::move( x ) ) { }
  /// a move, only while the pool is built
  Worker( Worker && o ) noexcept
      : h( std::move( o.h ) ) ,
	pushed( o.pushed.load( std::memory_order_relaxed ) ) ,
	popped( o.popped.load( std::memory_order_relaxed ) ) { }
  };

 Q * f_q;                    ///< the queue
 std::vector< Worker > f_w;  ///< the workers

 };  // end( class SharedWorkPool )

/*--------------------------------------------------------------------------*/

}  // end( namespace ADS )

/*--------------------------------------------------------------------------*/

#endif /* WorkPool.h included */

/*--------------------------------------------------------------------------*/
/*-------------------------- End File WorkPool.h ---------------------------*/
/*--------------------------------------------------------------------------*/
