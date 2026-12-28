/*--------------------------------------------------------------------------*/
/*------------------------------ File inbox.c ------------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * A harness of the model checker GenMC for the handshake of the idle flag
 * of `MPSCInbox` [see `MPSCInbox.h`]: a producer sends a message (it
 * publishes the count of its lane, sequentially consistent, and then, if
 * the flag of the lane is raised, lowers it and notifies), while the
 * consumer, about to sleep in `waitTake()`, finds the lane empty with its
 * flag down, raises the flag and looks at the count once more, both
 * sequentially consistent. GenMC checks that the consumer either finds the
 * message or is notified by the producer, so that it never sleeps with a
 * message in its inbox.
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

static atomic_long sent;     // the messages published by the producer
static atomic_int idle;      // the flag of the lane
static atomic_int notified;  // the producer called notify()
static int found;            // the consumer found the message

static void * producer( void * arg )
{
 ( void )arg;
 atomic_store_explicit( &sent , 1 , memory_order_seq_cst );
 if( atomic_load_explicit( &idle , memory_order_seq_cst ) ) {
  atomic_store_explicit( &idle , 0 , memory_order_seq_cst );
  atomic_store_explicit( &notified , 1 , memory_order_relaxed );
  }
 return( NULL );
 }

static void * consumer( void * arg )
{
 ( void )arg;
 // the last look of takeAll< true >(): the count, then the flag raised
 // and the count read again
 found = atomic_load_explicit( &sent , memory_order_seq_cst ) > 0;
 if( ! found && ! atomic_load_explicit( &idle , memory_order_seq_cst ) ) {
  atomic_store_explicit( &idle , 1 , memory_order_seq_cst );
  found = atomic_load_explicit( &sent , memory_order_seq_cst ) > 0;
  }
 return( NULL );
 }

int main( void )
{
 pthread_t p , c;
 atomic_init( &sent , 0 );
 atomic_init( &idle , 0 );  // lowered by an earlier message
 atomic_init( &notified , 0 );
 pthread_create( &p , NULL , producer , NULL );
 pthread_create( &c , NULL , consumer , NULL );
 pthread_join( p , NULL );
 pthread_join( c , NULL );
 assert( found || atomic_load_explicit( &notified , memory_order_relaxed ) );
 return( 0 );
 }

/*--------------------------------------------------------------------------*/
/*---------------------------- End File inbox.c ----------------------------*/
/*--------------------------------------------------------------------------*/
