/*--------------------------------------------------------------------------*/
/*---------------------------- File DepthPool.h ----------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * The pool of the tasks of one worker of a parallel depth-first search or
 * branch-and-bound, by their depth, beyond the book, since 0.2.0: the owner
 * takes a task of the deepest level, as a depth-first search would, and a
 * thief one of the shallowest, the root of the largest subtree that the
 * worker holds, as the stealing of Rao and Kumar and of the parallel
 * branch-and-bounds by depth does; each level is first in, first out. The
 * levels are rings of their own [see `RingDeque.h`], under a lock of
 * test and test-and-set on a byte, which each operation takes once (one
 * read-modify-write, the unlock being a release store), and the pool keeps
 * the least and the greatest level that may hold a task, so that a pop
 * finds its level in \f$ O( 1 ) \f$ time amortized over the pushes (each
 * level skipped is empty and was made empty by a pop), \f$ O( 1 ) \f$ for
 * a push into a level that exists and \f$ O( d ) \f$ for one that makes
 * the levels up to \f$ d \f$. The number of the tasks, and the least level
 * that may hold one, are mirrored in words that any thread reads without
 * the lock (e.g., a thief that picks the victim of the shallowest task),
 * each a store under the lock, so that a pop of an empty pool takes no lock.
 * The pool decides nothing on the termination, which the scheme counts
 * apart [see `PendingCounter.h`]: a pop that finds no task means that the
 * pool was empty at that moment.
 *
 * The exception contract (since 0.2.0; see
 * \ref theory_concurrent_exceptions): the lock is taken and released by a
 * guard; a push whose copy or allocation throws leaves the pool as it was,
 * and a pop whose move throws leaves the task in its level.
 *
 * The contracts [see `Contract.h`]: any thread calls any operation; the
 * invariant, checked under the lock after each change, is that the levels
 * outside the range kept are empty and that the count is the sum of their
 * sizes.
 *
 * \see V. N. Rao, V. Kumar, Parallel depth first search. Part I:
 *      implementation, International Journal of Parallel Programming
 *      16(6), 479-499, 1987, doi:10.1007/BF01389000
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

#ifndef __ADS_DepthPool
 #define __ADS_DepthPool
/* self-identification: #endif constant */

/*--------------------------------------------------------------------------*/
/*------------------------------ INCLUDES ----------------------------------*/
/*--------------------------------------------------------------------------*/

#include "ADS/Contract.h"
#include "ADS/concurrent/impl/Spin.tpp"
#include "ADS/memory/Prefetch.h"
#include "ADS/queue/RingDeque.h"

#include <atomic>
#include <cstddef>
#include <mutex>
#include <optional>
#include <utility>
#include <vector>

/*--------------------------------------------------------------------------*/
/*--------------------------- NAMESPACE ------------------------------------*/
/*--------------------------------------------------------------------------*/

namespace ADS
{

/*--------------------------------------------------------------------------*/
/*---------------------------- CLASS DepthPool -----------------------------*/
/*--------------------------------------------------------------------------*/

/// the tasks of a worker by their depth, the deepest for the owner and the
/// shallowest for a thief, first in first out in each level, under one
/// lock of a byte
template< class T >
class DepthPool
{

/*--------------------------------------------------------------------------*/
 public:
 using Item = T;  ///< the type of the tasks

 /// the level of no task, given by `shallowest()` of an empty pool
 static constexpr std::size_t npos = ~std::size_t( 0 );

 /// the empty pool
 DepthPool( void ) = default;

 /// no copy, since the threads share it by its address
 DepthPool( const DepthPool & ) = delete;
 /// no copy, since the threads share it by its address
 DepthPool & operator=( const DepthPool & ) = delete;

 /// the task x at the depth d, after the others of its level
 ADS_LEVEL_TAG void push( std::size_t d , T x ) {
  const std::lock_guard< detail::SpinLock > g( f_lock );
  if( d >= f_level.size() )
   f_level.resize( d + 1 );
  f_level[ d ].push_back( std::move( x ) );
  if( f_n == 0 ) {
   f_lo = d;
   f_hi = d + 1;
   }
  else {
   if( d < f_lo )
    f_lo = d;
   if( d >= f_hi )
    f_hi = d + 1;
   }
  mirror( f_n + 1 );
  ADS_INVARIANT( consistent() );
  }

 /// the first task of the deepest level, removed, nothing if the pool is
 /// empty; for the owner
 std::optional< T > popDeepest( void ) { return( take( true ) ); }

 /// the first task of the shallowest level, removed, nothing if the pool
 /// is empty; for a thief
 std::optional< T > popShallowest( void ) { return( take( false ) ); }

 /// the calls `f( d , x )` on the tasks, the deepest level first and each
 /// level in its order, removed; their number
 template< class F >
 std::size_t drain( F && f ) {
  const std::lock_guard< detail::SpinLock > g( f_lock );
  std::size_t k = 0;
  const std::size_t lo = f_lo;
  for( std::size_t d = f_hi ; d-- > lo ; )
   for( RingDeque< T > & q = f_level[ d ] ; ! q.empty() ; ++k ) {
    T x( std::move( q.front() ) );
    q.pop_front();
    mirror( f_n - 1 );
    f( d , std::move( x ) );
    }
  f_lo = f_hi = 0;
  return( k );
  }

 /// the number of the tasks, by an acquire load: a hint while other
 /// threads push or pop
 [[nodiscard]] std::size_t size( void ) const {
  return( f_size.load( std::memory_order_acquire ) );
  }

 /// whether `size()` is 0
 [[nodiscard]] bool empty( void ) const { return( size() == 0 ); }

 /// the least level that may hold a task, `npos` if the pool is empty, by
 /// a relaxed load: a hint of the size of the subtree that a thief would
 /// take (e.g., to steal from the worker of the shallowest task)
 [[nodiscard]] std::size_t shallowest( void ) const {
  return( f_least.load( std::memory_order_relaxed ) );
  }

 /// the levels outside the range kept empty, and the count the sum of the
 /// sizes of the levels
 [[nodiscard]] bool consistent( void ) const {
  std::size_t n = 0;
  for( std::size_t d = 0 ; d < f_level.size() ; ++d ) {
   if( ( ( d < f_lo ) || ( d >= f_hi ) ) && ! f_level[ d ].empty() )
    return( false );
   n += f_level[ d ].size();
   }
  return( ( n == f_n ) && ( f_size.load( std::memory_order_relaxed ) == n ) );
  }

/*--------------------------------------------------------------------------*/
 private:
 /// the first task of the deepest level if deepest, else of the
 /// shallowest, removed
 ADS_LEVEL_TAG std::optional< T > take( bool deepest ) {
  if( f_size.load( std::memory_order_acquire ) == 0 )
   return( std::nullopt );  // no lock taken
  const std::lock_guard< detail::SpinLock > g( f_lock );
  if( f_n == 0 )
   return( std::nullopt );
  if( deepest )
   while( f_level[ f_hi - 1 ].empty() )
    --f_hi;
  else
   while( f_level[ f_lo ].empty() )
    ++f_lo;
  RingDeque< T > & q = f_level[ deepest ? f_hi - 1 : f_lo ];
  std::optional< T > x( std::move( q.front() ) );
  q.pop_front();
  mirror( f_n - 1 );
  if( f_n == 0 )
   f_lo = f_hi = 0;
  ADS_INVARIANT( consistent() );
  return( x );
  }

 /// n tasks, mirrored with the least level for the readers without the
 /// lock
 void mirror( std::size_t n ) {
  f_n = n;
  f_size.store( n , std::memory_order_release );
  std::size_t lo = npos;
  if( n > 0 ) {
   while( f_level[ f_lo ].empty() )
    ++f_lo;
   lo = f_lo;
   }
  if( f_least.load( std::memory_order_relaxed ) != lo )
   f_least.store( lo , std::memory_order_relaxed );
  }

 // the lock, and what it guards on the same line
 alignas( kCacheLine ) detail::SpinLock f_lock;  ///< the lock
 std::vector< RingDeque< T > > f_level;          ///< the tasks, by depth
 std::size_t f_lo = 0;                           ///< no task below this level
 std::size_t f_hi = 0;  ///< no task at this level or above
 std::size_t f_n = 0;   ///< the tasks

 // read without the lock, on a line of their own
 /// the tasks, a store under the lock
 alignas( kCacheLine ) std::atomic< std::size_t > f_size{ 0 };
 /// the least level of a task, `npos` if none, a store under the lock
 std::atomic< std::size_t > f_least{ npos };

 };  // end( class DepthPool )

/*--------------------------------------------------------------------------*/

}  // end( namespace ADS )

/*--------------------------------------------------------------------------*/

#endif /* DepthPool.h included */

/*--------------------------------------------------------------------------*/
/*-------------------------- End File DepthPool.h --------------------------*/
/*--------------------------------------------------------------------------*/
