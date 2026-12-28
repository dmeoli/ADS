/*--------------------------------------------------------------------------*/
/*------------------------------ File board.c ------------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * A harness of the model checker GenMC for `raise()` against
 * `consistentMin()` of `MinBoard` [see `MinBoard.h`], with the orders of
 * the header: a node of bound 5 is covered by the slot 1, of key 3; the
 * worker 0 takes it and lowers its slot, of key 100, to 5 by a release
 * store, and tells the worker 1 by a flag; the worker 1, once told, raises
 * its slot to 100 between the begin and the end of a raise on the word of
 * the raises, relaxed and release; a reader takes `consistentMin()`, an
 * acquire load of the word, acquire loads of the slots 0 and 1, and a
 * second load of the word. GenMC checks that a value returned is at most
 * 5, i.e., that the board never loses the node. With `-DRELAXED` the stores
 * and the loads of the slots are relaxed, with `-DRELAXED_FIRST` the first
 * load of the word is, and with `-DNO_WORD` the reader ignores the word as
 * `min()` does: in each case GenMC finds the reader that reads the slot 0
 * before the lower and the slot 1 after the raise, and returns 100.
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

#define ENDED ( 1ull << 32 )  // the unit of the raises ended
#define NONE 100              // the key of a slot that covers nothing
#define BOUND 5               // the bound of the node

#ifdef RELAXED
 #define STORE memory_order_relaxed
 #define LOAD memory_order_relaxed
#else
 #define STORE memory_order_release
 #define LOAD memory_order_acquire
#endif

#ifdef RELAXED_FIRST
 #define FIRST memory_order_relaxed
#else
 #define FIRST memory_order_acquire
#endif

static atomic_ullong word;  // the raises ended from bit 32, running below
static atomic_int slot[ 2 ];
static atomic_int told;     // the hand-over of the node, the client's own

static void * taker( void * arg )
{
 ( void )arg;
 atomic_store_explicit( &slot[ 0 ] , BOUND , STORE );  // a lower
 atomic_store_explicit( &told , 1 , memory_order_release );
 return( NULL );
 }

static void * giver( void * arg )
{
 ( void )arg;
 while( ! atomic_load_explicit( &told , memory_order_acquire ) )
  ;
 atomic_fetch_add_explicit( &word , 1 , memory_order_relaxed );
 atomic_store_explicit( &slot[ 1 ] , NONE , STORE );
 atomic_fetch_add_explicit( &word , ENDED - 1 , memory_order_release );
 return( NULL );
 }

static void * reader( void * arg )
{
 ( void )arg;
 const unsigned long long r = atomic_load_explicit( &word , FIRST );
#ifndef NO_WORD
 if( r & ( ENDED - 1 ) )
  return( NULL );  // a raise runs
#endif
 int m = atomic_load_explicit( &slot[ 0 ] , LOAD );
 const int x = atomic_load_explicit( &slot[ 1 ] , LOAD );
 if( x < m )
  m = x;
#ifndef NO_WORD
 if( atomic_load_explicit( &word , memory_order_relaxed ) != r )
  return( NULL );  // a raise ran
#endif
 assert( m <= BOUND );
 return( NULL );
 }

int main( void )
{
 pthread_t a , b , c;
 atomic_init( &word , 0 );
 atomic_init( &slot[ 0 ] , NONE );
 atomic_init( &slot[ 1 ] , 3 );
 atomic_init( &told , 0 );
 pthread_create( &a , NULL , taker , NULL );
 pthread_create( &b , NULL , giver , NULL );
 pthread_create( &c , NULL , reader , NULL );
 pthread_join( a , NULL );
 pthread_join( b , NULL );
 pthread_join( c , NULL );
 return( 0 );
 }

/*--------------------------------------------------------------------------*/
/*---------------------------- End File board.c ----------------------------*/
/*--------------------------------------------------------------------------*/
