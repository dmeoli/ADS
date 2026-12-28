/*--------------------------------------------------------------------------*/
/*----------------------------- File hazard.c ------------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * A harness of the model checker GenMC for the protect against the scan of
 * the hazard pointers [see `HazardPointer.h`]: a reader protects the node
 * A of a word (it reads the word, publishes A in its slot and reads the
 * word again, both sequentially consistent) and uses it, while a writer
 * unlinks A by a compare-and-swap and frees it if its scan finds no slot
 * holding A. The scan begins with a sequentially consistent fence, as
 * `HazardDomain::scan()` does; with `-DNO_FENCE` it does not, and with an
 * `acq_rel` unlink (the default, `UNLINK`) the reader may then see A while
 * the scan misses its slot (store buffering), a use after free that GenMC
 * reports under RC11 and IMM. With the fence no execution frees A while it
 * is in use, whatever the order of the unlink.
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
static atomic_intptr_t slot;   // the slot of the reader
static atomic_int freed;       // A freed

static void * reader( void * arg )
{
 ( void )arg;
 const intptr_t p = atomic_load_explicit( &word , memory_order_relaxed );
 atomic_store_explicit( &slot , p , memory_order_seq_cst );
 if( ( atomic_load_explicit( &word , memory_order_seq_cst ) == p ) &&
     ( p == ( intptr_t )&A ) )  // protected: A must not be freed
  assert( ! atomic_load_explicit( &freed , memory_order_relaxed ) );
 atomic_store_explicit( &slot , 0 , memory_order_release );
 return( NULL );
 }

static void * writer( void * arg )
{
 ( void )arg;
 intptr_t e = ( intptr_t )&A;
 atomic_compare_exchange_strong_explicit( &word , &e , ( intptr_t )&B ,
					  UNLINK , memory_order_relaxed );
#ifndef NO_FENCE
 atomic_thread_fence( memory_order_seq_cst );  // the top of the scan
#endif
 if( atomic_load_explicit( &slot , memory_order_seq_cst ) != ( intptr_t )&A )
  atomic_store_explicit( &freed , 1 , memory_order_relaxed );
 return( NULL );
 }

int main( void )
{
 pthread_t r , w;
 atomic_init( &word , ( intptr_t )&A );
 atomic_init( &slot , 0 );
 atomic_init( &freed , 0 );
 pthread_create( &r , NULL , reader , NULL );
 pthread_create( &w , NULL , writer , NULL );
 pthread_join( r , NULL );
 pthread_join( w , NULL );
 return( 0 );
 }

/*--------------------------------------------------------------------------*/
/*--------------------------- End File hazard.c ----------------------------*/
/*--------------------------------------------------------------------------*/
