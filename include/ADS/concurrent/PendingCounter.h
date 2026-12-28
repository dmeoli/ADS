/*--------------------------------------------------------------------------*/
/*------------------------- File PendingCounter.h --------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * The count of the work still open in a parallel computation whose
 * workers share their work through a relaxed structure (a `MultiQueue`, a
 * `WorkPool`), beyond the book, since 0.2.0: the termination by a deficit
 * counter in the shared memory, the scheme of Dijkstra and Scholten
 * without the acknowledgments of the messages. The count \f$ m \f$ holds
 * the items (nodes, tasks) made and not yet processed: a worker that
 * processes an item and makes \f$ k \f$ of it replaces it by them in one
 * step, `replace( k )`, before it publishes them, so that the count never
 * misses an item still to process; an item dropped unprocessed is
 * `drop()`; `add( k )` counts \f$ k \f$ items made from outside; the
 * computation is over when a worker finds the structure empty and `none()`
 * is true. Each change is one atomic read-modify-write with acquire and
 * release on a line of its own, and `replace( 1 )` none.
 *
 * A worker that makes many changes keeps back its decrements in a
 * `PendingCounter::Share`, `share( b )`: `change( a , r )` adds \f$ a \f$
 * items and removes \f$ r \f$, applying at once a net increase (so that the
 * count never misses an item) and gathering the net decreases up to
 * \f$ b \f$ before it applies them; `flush()` applies those kept back, and
 * `settled()` flushes and reads the count. The count then exceeds the
 * items open by the decrements kept back, never less, so that
 * \f$ m = 0 \f$ read after a flush still means that no item is left, and a
 * share of batch 1 applies every change at once. With \f$ b \f$ the
 * read-modify-writes on the shared line fall from one per item processed
 * to one per \f$ b \f$ items that make no child.
 *
 * The same counter is the policy `SharedDeficit` of the termination of
 * `Mailbox` [see `Termination.h`], where the items are the activities of
 * the workers and the messages on their way.
 *
 * The contracts [see `Contract.h`]: the count never goes below 0, i.e., a
 * worker removes only items it counted or was given; a share is used by one
 * thread and outlived by its counter.
 *
 * \see E. W. Dijkstra, C. S. Scholten, Termination detection for diffusing
 *      computations, Information Processing Letters 11(1), 1-4, 1980,
 *      doi:10.1016/0020-0190(80)90021-6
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

#ifndef __ADS_PendingCounter
 #define __ADS_PendingCounter
/* self-identification: #endif constant */

/*--------------------------------------------------------------------------*/
/*------------------------------ INCLUDES ----------------------------------*/
/*--------------------------------------------------------------------------*/

#include "ADS/Contract.h"

#include <algorithm>
#include <atomic>
#include <cstddef>

/*--------------------------------------------------------------------------*/
/*--------------------------- NAMESPACE ------------------------------------*/
/*--------------------------------------------------------------------------*/

namespace ADS
{

/*--------------------------------------------------------------------------*/
/*------------------------- CLASS PendingCounter ---------------------------*/
/*--------------------------------------------------------------------------*/

/// the count of the items still open, shared by the workers on a line of
/// its own, with shares that keep back their decrements
class PendingCounter
{

/*--------------------------------------------------------------------------*/
 public:
 class Share;

 /// the count of the \f$ n \f$ first items
 explicit PendingCounter( std::size_t n = 0 ) : f_n( n ) { }
 /// no copy, since the workers share it by its address
 PendingCounter( const PendingCounter & ) = delete;
 /// no copy, since the workers share it by its address
 PendingCounter & operator=( const PendingCounter & ) = delete;

 /// the count set to \f$ n \f$, before the workers start or at a barrier
 void set( std::size_t n ) { f_n.store( n , std::memory_order_release ); }

 /// \f$ k \f$ items more, e.g., given to another worker or spawned
 void add( std::size_t k ) { f_n.fetch_add( k , std::memory_order_acq_rel ); }

 /// \f$ k \f$ items less, and the count after them
 /// \pre at least \f$ k \f$ items are counted
 ADS_LEVEL_TAG std::size_t remove( std::size_t k ) {
  const std::size_t v = f_n.fetch_sub( k , std::memory_order_acq_rel );
  ADS_PRE( v >= k );
  return( v - k );
  }

 /// an item processed replaced by the \f$ k \f$ items made of it, in one
 /// step; the count after it, or 0 if \f$ k = 1 \f$ (nothing changes and
 /// nothing is read)
 std::size_t replace( std::size_t k ) {
  if( k == 1 )
   return( 0 );
  if( k == 0 )
   return( remove( 1 ) );
  return( f_n.fetch_add( k - 1 , std::memory_order_acq_rel ) + k - 1 );
  }

 /// an item dropped without being processed
 void drop( void ) { ( void )remove( 1 ); }

 /// true if no item is open
 [[nodiscard]] bool none( void ) const { return( count() == 0 ); }

 /// the count, read with acquire
 [[nodiscard]] std::size_t count( void ) const {
  return( f_n.load( std::memory_order_acquire ) );
  }

 /// the share of a worker, which keeps back up to \f$ b \f$ of its
 /// decrements (1 if \f$ b = 0 \f$)
 [[nodiscard]] Share share( std::size_t b );

/*--------------------------------------------------------------------------*/
 private:
 /// the count, alone on its pair of lines (the alignment pads the class)
 alignas( 128 ) std::atomic< std::size_t > f_n;

 };  // end( class PendingCounter )

/*--------------------------------------------------------------------------*/
/*---------------------- CLASS PendingCounter::Share -----------------------*/
/*--------------------------------------------------------------------------*/

/// the share of one worker in a `PendingCounter`, which gathers its net
/// decrements up to a batch
class PendingCounter::Share
{

/*--------------------------------------------------------------------------*/
 public:
 /// the share of c that keeps back up to \f$ b \f$ decrements
 Share( PendingCounter & c , std::size_t b ) noexcept
     : f_c( &c ) , f_batch( std::max< std::size_t >( b , 1 ) ) { }

 /// \f$ a \f$ items added and \f$ r \f$ removed by the worker: a net
 /// increase applied at once, a net decrease kept back until \f$ b \f$ of
 /// them; the count after the change if it was applied, 0 if kept back
 ///
 /// In pseudocode (beyond the book), \f$ d \f$ the decrements kept back:
 /// \f[
 /// \class{pseudocode}{\begin{array}{r@{\quad}l}
 /// 1 & \textbf{function}\ \mathrm{change}( a , r ) \cr
 /// 2 & \quad \textbf{if}\ a > r + d\ \textbf{then}\ m \gets m + ( a - r -
 ///     d );\ d \gets 0;\ \textbf{return}\ m \cr
 /// 3 & \quad d \gets d + r - a;\ \textbf{if}\ d \ge b\ \textbf{then}
 ///     \ \mathrm{flush}() \cr
 /// 4 & \quad \textbf{return}\ 0
 /// \end{array}}
 /// \f]
 std::size_t change( std::size_t a , std::size_t r ) noexcept {
  if( a > r + f_debt ) {
   const std::size_t d = a - r - f_debt;
   f_debt = 0;
   return( f_c->f_n.fetch_add( d , std::memory_order_acq_rel ) + d );
   }
  f_debt = f_debt + r - a;
  if( f_debt >= f_batch )
   flush();
  return( 0 );
  }

 /// the decrements kept back applied to the count
 void flush( void ) noexcept {
  if( f_debt > 0 ) {
   f_c->f_n.fetch_sub( f_debt , std::memory_order_acq_rel );
   f_debt = 0;
   }
  }

 /// the count read after `flush()`, 0 meaning that no item is left
 [[nodiscard]] std::size_t settled( void ) noexcept {
  flush();
  return( f_c->count() );
  }

 /// the decrements kept back
 [[nodiscard]] std::size_t kept( void ) const noexcept { return( f_debt ); }

/*--------------------------------------------------------------------------*/
 private:
 PendingCounter * f_c;    ///< the counter
 std::size_t f_batch;     ///< the decrements gathered at most
 std::size_t f_debt = 0;  ///< the decrements kept back

 };  // end( class PendingCounter::Share )

/*--------------------------------------------------------------------------*/

inline PendingCounter::Share PendingCounter::share( std::size_t b )
{
 return( Share( *this , b ) );
 }

/*--------------------------------------------------------------------------*/

}  // end( namespace ADS )

/*--------------------------------------------------------------------------*/

#endif /* PendingCounter.h included */

/*--------------------------------------------------------------------------*/
/*----------------------- End File PendingCounter.h ------------------------*/
/*--------------------------------------------------------------------------*/
