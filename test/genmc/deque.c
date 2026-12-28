/*--------------------------------------------------------------------------*/
/*------------------------------ File deque.c ------------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * A harness of the model checker GenMC for `take()` against `steal()` of
 * `WorkStealingDeque` [see `WorkStealingDeque.h`], with the orders of the
 * header: the owner pushes two items and takes twice, a thief steals
 * twice, on a ring of 4 places that does not grow. The owner writes the
 * bottom and then reads the top, the thief reads the top and then the
 * bottom, all four sequentially consistent (the form of Lê, Pop, Cohen
 * and Zappa Nardelli with the fences written on the accesses), and the
 * last item is raced for on the top by a compare-and-swap. GenMC checks
 * that each item is taken once, by the owner or by the thief, and that
 * none is lost.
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

static atomic_long top , bottom;
static atomic_int place[ 4 ];  // the ring, relaxed as in the header
static atomic_int got[ 3 ];    // the times each item 1, 2 was taken

static void push( int x )
{
 const long b = atomic_load_explicit( &bottom , memory_order_relaxed );
 atomic_store_explicit( &place[ b & 3 ] , x , memory_order_relaxed );
 atomic_store_explicit( &bottom , b + 1 , memory_order_release );
 }

/// the item taken by the owner at the bottom, 0 if none
static int take( void )
{
 const long b = atomic_load_explicit( &bottom , memory_order_relaxed ) - 1;
 atomic_store_explicit( &bottom , b , memory_order_seq_cst );
 long t = atomic_load_explicit( &top , memory_order_seq_cst );
 if( t > b ) {
  atomic_store_explicit( &bottom , b + 1 , memory_order_relaxed );
  return( 0 );
  }
 const int x = atomic_load_explicit( &place[ b & 3 ] , memory_order_relaxed );
 if( t < b )
  return( x );
 const int won = atomic_compare_exchange_strong_explicit(
   &top , &t , t + 1 , memory_order_seq_cst , memory_order_relaxed );
 atomic_store_explicit( &bottom , b + 1 , memory_order_relaxed );
 return( won ? x : 0 );
 }

/// the item stolen at the top, 0 if none
static int steal( void )
{
 long t = atomic_load_explicit( &top , memory_order_seq_cst );
 const long b = atomic_load_explicit( &bottom , memory_order_seq_cst );
 if( t >= b )
  return( 0 );
 const int y = atomic_load_explicit( &place[ t & 3 ] , memory_order_relaxed );
 if( ! atomic_compare_exchange_strong_explicit(
       &top , &t , t + 1 , memory_order_seq_cst , memory_order_relaxed ) )
  return( 0 );
 return( y );
 }

static void * owner( void * arg )
{
 ( void )arg;
 push( 1 );
 push( 2 );
 for( int i = 0 ; i < 2 ; ++i ) {
  const int x = take();
  if( x )
   atomic_fetch_add_explicit( &got[ x ] , 1 , memory_order_relaxed );
  }
 return( NULL );
 }

static void * thief( void * arg )
{
 ( void )arg;
 for( int i = 0 ; i < 2 ; ++i ) {
  const int x = steal();
  if( x )
   atomic_fetch_add_explicit( &got[ x ] , 1 , memory_order_relaxed );
  }
 return( NULL );
 }

int main( void )
{
 pthread_t o , t;
 atomic_init( &top , 0 );
 atomic_init( &bottom , 0 );
 for( int i = 0 ; i < 4 ; ++i )
  atomic_init( &place[ i ] , 0 );
 for( int i = 0 ; i < 3 ; ++i )
  atomic_init( &got[ i ] , 0 );
 pthread_create( &o , NULL , owner , NULL );
 pthread_create( &t , NULL , thief , NULL );
 pthread_join( o , NULL );
 pthread_join( t , NULL );
 // each item taken once: the two takes of the owner leave none behind,
 // since a take finds the deque empty or loses its last item to the thief
 assert( atomic_load_explicit( &got[ 1 ] , memory_order_relaxed ) == 1 );
 assert( atomic_load_explicit( &got[ 2 ] , memory_order_relaxed ) == 1 );
 return( 0 );
 }

/*--------------------------------------------------------------------------*/
/*---------------------------- End File deque.c ----------------------------*/
/*--------------------------------------------------------------------------*/
