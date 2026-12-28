/*--------------------------------------------------------------------------*/
/*---------------------------- File requests.c -----------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * A harness of the model checker GenMC for the requests of `StealRequests`
 * [see `StealRequests.h`], with the orders of the header: the thief 1 asks
 * the victim 0 by a compare-and-swap of its word from 0 to 2, and then
 * reads its flag, withdraws its request by a compare-and-swap from 2 back
 * to 0, or, if the victim claimed it first, waits for the flag; the victim
 * polls its word twice and, when it finds the request, claims it by a
 * compare-and-swap, writes the answer, raises the flag of the thief by a
 * release store and frees its word. GenMC checks that the thief gets the
 * answer exactly when it does not withdraw, that a request withdrawn is
 * never claimed, and that the answer read is the one written. With
 * `-DRELAXED_REPLY` the flag is raised by a relaxed store, and GenMC finds
 * the thief that reads the answer before it is written.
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

#define CLAIMED 9  // the claim of a request

#ifdef RELAXED_REPLY
 #define REPLY memory_order_relaxed
#else
 #define REPLY memory_order_release
#endif

static atomic_ulong word;  // 0, the thief plus 1, or CLAIMED
static atomic_int flag;    // the answer is there
static atomic_int answer;  // the place of the thief, relaxed
static atomic_int claims;  // the claims of the victim
static int got , withdrawn;

static void * victim( void * arg )
{
 ( void )arg;
 for( int k = 0 ; k < 2 ; ++k ) {
  unsigned long r = atomic_load_explicit( &word , memory_order_relaxed );
  if( ( r == 0 ) || ( r == CLAIMED ) ||
      ! atomic_compare_exchange_strong_explicit( &word , &r , CLAIMED ,
						 memory_order_acq_rel ,
						 memory_order_relaxed ) )
   continue;
  atomic_fetch_add_explicit( &claims , 1 , memory_order_relaxed );
  atomic_store_explicit( &answer , 42 , memory_order_relaxed );
  atomic_store_explicit( &flag , 1 , REPLY );
  atomic_store_explicit( &word , 0 , memory_order_release );
  }
 return( NULL );
 }

static void * thief( void * arg )
{
 ( void )arg;
 unsigned long z = 0;
 const int asked = atomic_compare_exchange_strong_explicit(
   &word , &z , 2 , memory_order_acq_rel , memory_order_relaxed );
 assert( asked );  // the only thief
 if( ! atomic_load_explicit( &flag , memory_order_acquire ) ) {
  unsigned long r = 2;
  if( atomic_compare_exchange_strong_explicit( &word , &r , 0 ,
					       memory_order_acq_rel ,
					       memory_order_relaxed ) ) {
   withdrawn = 1;
   return( NULL );
   }
  while( ! atomic_load_explicit( &flag , memory_order_acquire ) )
   ;
  }
 assert( atomic_load_explicit( &answer , memory_order_relaxed ) == 42 );
 got = 1;
 return( NULL );
 }

int main( void )
{
 pthread_t v , t;
 atomic_init( &word , 0 );
 atomic_init( &flag , 0 );
 atomic_init( &answer , 0 );
 atomic_init( &claims , 0 );
 pthread_create( &v , NULL , victim , NULL );
 pthread_create( &t , NULL , thief , NULL );
 pthread_join( v , NULL );
 pthread_join( t , NULL );
 const int c = atomic_load_explicit( &claims , memory_order_relaxed );
 assert( got + withdrawn == 1 );
 assert( c == got );  // a request withdrawn is never claimed
 return( 0 );
 }

/*--------------------------------------------------------------------------*/
/*-------------------------- End File requests.c ---------------------------*/
/*--------------------------------------------------------------------------*/
