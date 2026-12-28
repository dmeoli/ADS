/*--------------------------------------------------------------------------*/
/*----------------------------- File ranges.c ------------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * A harness of the model checker GenMC for `claim()` of `StealableRanges`
 * [see `StealableRanges.h`], with the orders of the header: the range of
 * the worker 0 is [ 0 , 3 ), those of the workers 1 and 2 are empty, and
 * each worker claims positions until a claim finds every range empty,
 * taking from the front of its own range and stealing the upper half of
 * the others, the next worker first. GenMC checks that each position is
 * claimed exactly once. With `-DEARLY_STORE` a thief stores its new range
 * before the compare-and-swap that takes it from the victim, and keeps it
 * when that fails: GenMC finds the position claimed twice.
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

#define P 3  // the workers
#define N 3  // the positions
#define MASK 0xFFFFFFFFull

static atomic_ullong range[ P ];  // b in the high half, e in the low one
static atomic_int got[ N ];       // the times each position was claimed

/// the front of the range of w, -1 if empty
static int take( int w )
{
 unsigned long long x =
   atomic_load_explicit( &range[ w ] , memory_order_acquire );
 for( ; ; ) {
  const unsigned long long b = x >> 32 , e = x & MASK;
  if( b >= e )
   return( -1 );
  if( atomic_compare_exchange_strong_explicit(
	&range[ w ] , &x , ( ( b + 1 ) << 32 ) | e , memory_order_acq_rel ,
	memory_order_acquire ) )
   return( ( int )b );
  }
 }

/// the upper half of the range of v for w, its first position, -1 if empty
static int steal( int w , int v )
{
 unsigned long long x =
   atomic_load_explicit( &range[ v ] , memory_order_acquire );
 for( ; ; ) {
  const unsigned long long b = x >> 32 , e = x & MASK;
  if( b >= e )
   return( -1 );
  const unsigned long long m = e - ( e - b + 1 ) / 2;
#ifdef EARLY_STORE
  atomic_store_explicit( &range[ w ] , ( ( m + 1 ) << 32 ) | e ,
			 memory_order_release );
#endif
  if( atomic_compare_exchange_strong_explicit(
	&range[ v ] , &x , ( b << 32 ) | m , memory_order_acq_rel ,
	memory_order_acquire ) ) {
#ifndef EARLY_STORE
   atomic_store_explicit( &range[ w ] , ( ( m + 1 ) << 32 ) | e ,
			  memory_order_release );
#endif
   return( ( int )m );
   }
  }
 }

static void * worker( void * arg )
{
 const int w = ( int )( long )arg;
 for( ; ; ) {
  int x = take( w );
  for( int k = 1 ; ( x < 0 ) && ( k < P ) ; ++k )
   x = steal( w , ( w + k ) % P );
  if( x < 0 )
   return( NULL );
  atomic_fetch_add_explicit( &got[ x ] , 1 , memory_order_relaxed );
  }
 }

int main( void )
{
 pthread_t t[ P ];
 atomic_init( &range[ 0 ] , N );  // [ 0 , N )
 for( int w = 1 ; w < P ; ++w )
  atomic_init( &range[ w ] , 0 );
 for( int i = 0 ; i < N ; ++i )
  atomic_init( &got[ i ] , 0 );
 for( long w = 0 ; w < P ; ++w )
  pthread_create( &t[ w ] , NULL , worker , ( void * )w );
 for( int w = 0 ; w < P ; ++w )
  pthread_join( t[ w ] , NULL );
 for( int i = 0 ; i < N ; ++i )
  assert( atomic_load_explicit( &got[ i ] , memory_order_relaxed ) == 1 );
 return( 0 );
 }

/*--------------------------------------------------------------------------*/
/*--------------------------- End File ranges.c ----------------------------*/
/*--------------------------------------------------------------------------*/
