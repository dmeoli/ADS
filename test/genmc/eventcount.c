/*--------------------------------------------------------------------------*/
/*--------------------------- File eventcount.c ----------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * A harness of the model checker GenMC for the fence form of `EventCount`
 * [see `EventCount.h`], which the sanitizer of threads does not check: two
 * notifiers each put an item and call `notify()`, two waiters each take an
 * item by `await()`, with the word of the epoch and of the waiters, the
 * copy of the epoch on which the waiters sleep, the fences of both sides
 * and the raise of the copy as in the header. Run with `--check-liveness`,
 * GenMC finds no execution in which a waiter sleeps for ever (a lost
 * wake-up), each waiter takes an item, and the assertion of
 * `prepareWait()` that the waiters announced are never more than the
 * waiting threads holds. With `-DLAGGING_WAIT`,
 * `commitWait( k )` returns as soon as the copy is not \f$ k \f$, as it did
 * before 0.2.0: a waiter that read the epoch \f$ k \f$ of a notifier that
 * has not yet raised the copy then announces itself again without being
 * withdrawn, and GenMC reports the assertion. With `-DNO_FENCE` the
 * waiter runs no fence after its announcement, and GenMC finds the lost
 * wake-up that the fence prevents. With `-DRMW_FORM` the harness checks
 * the form of `ADS_EVENTCOUNT_RMW` instead.
 *
 * \author Donato Meoli \n
 *         Dipartimento di Informatica \n
 *         Università di Pisa \n
 *
 * \copyright &copy; by Donato Meoli
 */
/*--------------------------------------------------------------------------*/

#include <assert.h>
#include <pthread.h>
#include <stdatomic.h>
#include <stdint.h>

#define WAITERS 2
#define ROUNDS 3
#define MASK 0xFFFFFFFFull

static atomic_ullong state;  // the epoch in the high half, the waiters low
static atomic_uint copy;     // the copy of the epoch, slept on
static atomic_int items;     // the condition: an item to take

static unsigned prepareWait( void )
{
 const unsigned long long v =
   atomic_fetch_add_explicit( &state , 1 , memory_order_seq_cst );
#if ! defined( RMW_FORM ) && ! defined( NO_FENCE )
 atomic_thread_fence( memory_order_seq_cst );
#endif
 assert( ( v & MASK ) + 1 <= WAITERS );
 return( ( unsigned )( v >> 32 ) );
 }

static void cancelWait( unsigned k )
{
 for( ; ; ) {
  unsigned long long v =
    atomic_load_explicit( &state , memory_order_relaxed );
  if( ( unsigned )( v >> 32 ) != k )
   return;
  if( atomic_compare_exchange_strong_explicit( &state , &v , v - 1 ,
					       memory_order_relaxed ,
					       memory_order_relaxed ) )
   return;
  }
 }

static void commitWait( unsigned k )
{
#ifdef LAGGING_WAIT
 while( atomic_load_explicit( &copy , memory_order_acquire ) == k ) {
  }
#else
 // the sleeps on the older values of the copy, one loop for GenMC
 while( ( int )( atomic_load_explicit( &copy , memory_order_acquire ) - k ) <=
	0 ) {
  }
#endif
 }

static void raiseCopy( unsigned e )
{
 for( ; ; ) {
  unsigned c = atomic_load_explicit( &copy , memory_order_relaxed );
  if( ( int )( e - c ) <= 0 )
   return;
  if( atomic_compare_exchange_strong_explicit( &copy , &c , e ,
					       memory_order_release ,
					       memory_order_relaxed ) )
   return;
  }
 }

static void notify( void )
{
#ifndef RMW_FORM
 atomic_thread_fence( memory_order_seq_cst );
 unsigned long long v = atomic_load_explicit( &state , memory_order_relaxed );
#else
 unsigned long long v =
   atomic_fetch_add_explicit( &state , 0 , memory_order_seq_cst );
#endif
 // the loops of compare-and-swap leave on a fresh read, never on the
 // value of a failed compare-and-swap, so that the transformation of GenMC
 // that blocks a failed iteration loses no execution
 for( int first = 1 ; ; first = 0 ) {
  if( ! first )
   v = atomic_load_explicit( &state , memory_order_relaxed );
  if( ! ( v & MASK ) )
   return;
  unsigned long long w = v;
  if( atomic_compare_exchange_strong_explicit(
	&state , &w , ( ( v >> 32 ) + 1 ) << 32 , memory_order_acq_rel ,
	memory_order_relaxed ) ) {
   raiseCopy( ( unsigned )( ( v >> 32 ) + 1 ) );
   return;
   }
  }
 }

/// an item taken, if there is one
static int take( void )
{
 for( ; ; ) {
  int n = atomic_load_explicit( &items , memory_order_relaxed );
  if( n <= 0 )
   return( 0 );
  if( atomic_compare_exchange_strong_explicit( &items , &n , n - 1 ,
					       memory_order_relaxed ,
					       memory_order_relaxed ) )
   return( 1 );
  }
 }

static void * waiter( void * arg )
{
 ( void )arg;
 for( int i = 0 ; i < ROUNDS ; ++i ) {  // the loop of await()
  if( take() )
   return( NULL );
  const unsigned k = prepareWait();
  if( take() ) {
   cancelWait( k );
   return( NULL );
   }
  commitWait( k );
  }
 return( NULL );
 }

static void * notifier( void * arg )
{
 ( void )arg;
 atomic_fetch_add_explicit( &items , 1 , memory_order_relaxed );
 notify();
 return( NULL );
 }

int main( void )
{
 pthread_t w[ WAITERS ] , n[ 2 ];
 atomic_init( &state , 0 );
 atomic_init( &copy , 0 );
 atomic_init( &items , 0 );
 for( int i = 0 ; i < WAITERS ; ++i )
  pthread_create( &w[ i ] , NULL , waiter , NULL );
 for( int i = 0 ; i < 2 ; ++i )
  pthread_create( &n[ i ] , NULL , notifier , NULL );
 for( int i = 0 ; i < WAITERS ; ++i )
  pthread_join( w[ i ] , NULL );
 for( int i = 0 ; i < 2 ; ++i )
  pthread_join( n[ i ] , NULL );
 // each waiter took an item within its rounds
 assert( atomic_load_explicit( &items , memory_order_relaxed ) == 0 );
 return( 0 );
 }

/*--------------------------------------------------------------------------*/
/*------------------------- End File eventcount.c --------------------------*/
/*--------------------------------------------------------------------------*/
