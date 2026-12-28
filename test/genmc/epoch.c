/*--------------------------------------------------------------------------*/
/*------------------------------ File epoch.c ------------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * A harness of the model checker GenMC for the guard against the label and
 * the advance of the epochs of Fraser [see `EpochReclaim.h`]: a reader
 * reads the epoch E, announces it by a sequentially consistent exchange,
 * reads the word of the structure and uses the node A it finds, while a
 * writer unlinks A by a compare-and-swap, reads its label E, raises E twice
 * when the announce allows it (as the guards of any thread do) and frees A
 * once E is 2 past the label. The label is read after a sequentially
 * consistent fence, as `EpochDomain::seal()` does; with `-DNO_FENCE` it is
 * not, and with an `acq_rel` unlink (the default, `UNLINK`) the reader may
 * then read E after the first raise and still see A (store buffering), so
 * that the second raise passes it and A is freed in use, which GenMC
 * reports under RC11 and IMM. With the fence no execution does.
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

#ifndef UNLINK
 #define UNLINK memory_order_acq_rel
#endif

static int A , B;              // the nodes, A in the word at the start
static atomic_intptr_t word;   // the word of the structure
static atomic_long epoch;      // E, from 2
static atomic_long announce;   // 2 e + 1 inside the guard of the reader
static atomic_int freed;       // A freed

static void * reader( void * arg )
{
 ( void )arg;
 const long e = atomic_load_explicit( &epoch , memory_order_seq_cst );
 atomic_exchange_explicit( &announce , 2 * e + 1 , memory_order_seq_cst );
 if( atomic_load_explicit( &word , memory_order_seq_cst ) == ( intptr_t )&A )
  assert( ! atomic_load_explicit( &freed , memory_order_relaxed ) );
 atomic_store_explicit( &announce , 0 , memory_order_release );
 return( NULL );
 }

/// E raised by one if the reader is not inside an older epoch
static void advance( void )
{
 long e = atomic_load_explicit( &epoch , memory_order_seq_cst );
 const long v = atomic_load_explicit( &announce , memory_order_seq_cst );
 if( ( v & 1 ) && ( v != 2 * e + 1 ) )
  return;
 atomic_compare_exchange_strong_explicit( &epoch , &e , e + 1 ,
					  memory_order_seq_cst ,
					  memory_order_seq_cst );
 }

static void * writer( void * arg )
{
 ( void )arg;
 intptr_t a = ( intptr_t )&A;
 atomic_compare_exchange_strong_explicit( &word , &a , ( intptr_t )&B ,
					  UNLINK , memory_order_relaxed );
#ifndef NO_FENCE
 atomic_thread_fence( memory_order_seq_cst );  // the seal of the label
#endif
 const long label = atomic_load_explicit( &epoch , memory_order_seq_cst );
 advance();
 advance();
 if( atomic_load_explicit( &epoch , memory_order_seq_cst ) >= label + 2 )
  atomic_store_explicit( &freed , 1 , memory_order_relaxed );
 return( NULL );
 }

int main( void )
{
 pthread_t r , w;
 atomic_init( &word , ( intptr_t )&A );
 atomic_init( &epoch , 2 );
 atomic_init( &announce , 0 );
 atomic_init( &freed , 0 );
 pthread_create( &r , NULL , reader , NULL );
 pthread_create( &w , NULL , writer , NULL );
 pthread_join( r , NULL );
 pthread_join( w , NULL );
 return( 0 );
 }

/*--------------------------------------------------------------------------*/
/*---------------------------- End File epoch.c ----------------------------*/
/*--------------------------------------------------------------------------*/
