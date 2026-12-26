/*--------------------------------------------------------------------------*/
/*-------------------------- File exhaustive.cpp ---------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * The exhaustive tests, beyond the book: the constants that no reader can
 * check, run over their whole domain against a reference that shares no
 * code with them. Not in tests.txt, since a run takes minutes and the
 * builds under the sanitizers and the coverage hours: CMake builds it with
 * `ADS_TEST_EXHAUSTIVE`, under the label exhaustive, and the scheduled job
 * exhaustive of the CI runs it [see .github/workflows/exhaustive.yml].
 *
 * - miller-rabin-32: `isPrime()` on every odd \f$ n < 2^{32} \f$ against a
 *   sieve of Eratosthenes by segments, which checks the table of the 1024
 *   hashed bases of the test of Miller and Rabin [see `NumberTheory.h`];
 *   the primes counted, \f$ \pi( 2^{32} ) = 203280221 \f$;
 * - miller-rabin-64: `isPrime()` on every odd \f$ n \f$ of windows of
 *   \f$ 2^{22} \f$ odd numbers around each bound of the sets of bases of 64
 *   bits (\f$ 2^{32} \f$, the bounds of the sets of 3 to 6 bases, the
 *   switch of the arithmetic at \f$ 2^{62} \f$ and the top of the words),
 *   against a sieve of the windows by all the primes below \f$ 2^{32} \f$,
 *   and on the least strong pseudoprimes \f$ \psi_k \f$ to the first
 *   \f$ k \f$ prime bases of Jaeschke that fit in a word. The sets of 64
 *   bits are published (Jaeschke, Sinclair, Forisek and Jancina) and were
 *   checked by their authors against the list of Feitsma and Galway of the
 *   strong pseudoprimes to the base 2 below \f$ 2^{64} \f$, which no CI can
 *   run; the windows check that the code applies each set below its bound.
 *
 * Both run the blocks on a `ThreadPool` of the processors of the process.
 *
 * \author Donato Meoli \n
 *         Dipartimento di Informatica \n
 *         Università di Pisa \n
 *
 * \copyright &copy; by Donato Meoli
 */
/*--------------------------------------------------------------------------*/
/*------------------------------ INCLUDES ----------------------------------*/
/*--------------------------------------------------------------------------*/

#include "ADSTest.h"

#include "ADS/numeric/NumberTheory.h"
#include "ADS/parallel/Affinity.h"
#include "ADS/parallel/Executor.h"
#include "ADS/parallel/ThreadPool.h"

#include <algorithm>
#include <atomic>
#include <cstdint>
#include <vector>

/*--------------------------------------------------------------------------*/
/*------------------------------- HELPERS ----------------------------------*/
/*--------------------------------------------------------------------------*/

using namespace ADS;

namespace
{

using U64 = std::uint64_t;

/// the odd numbers of a block of the sieve, \f$ 2^{20} \f$
constexpr U64 kOdd = U64( 1 ) << 20;

/// the odd primes below \f$ 2^{16} \f$, by the sieve of Eratosthenes
std::vector< std::uint32_t > smallOddPrimes( void )
{
 constexpr std::uint32_t N = 1U << 16;
 std::vector< bool > c( N , false );
 std::vector< std::uint32_t > P;
 for( std::uint32_t p = 3 ; p < N ; p += 2 )
  if( ! c[ p ] ) {
   P.push_back( p );
   for( std::uint32_t q = p * p ; q < N ; q += 2 * p )
    c[ q ] = true;
   }
 return( P );
 }

/// the odd numbers \f$ \mathit{lo} + 2 i + 1 \f$, \f$ i < 2^{20} \f$, of the
/// block \f$ b \f$ of \f$ [ 0 , 2^{32} ) \f$, \f$ \mathit{lo} = 2^{21} b
/// \f$: \f$ C[ i ] \f$ true if composite (or 1), by the odd primes below
/// \f$ 2^{16} \f$
void sieveBlock( U64 b , const std::vector< std::uint32_t > & P ,
		 std::vector< char > & C )
{
 const U64 lo = 2 * kOdd * b , hi = lo + 2 * kOdd;
 C.assign( kOdd , 0 );
 if( b == 0 )
  C[ 0 ] = 1;  // 1
 for( const U64 p : P ) {
  if( p * p >= hi )
   break;
  U64 s = std::max( p * p , ( lo + p - 1 ) / p * p );
  if( ( s & 1 ) == 0 )
   s += p;
  for( ; s < hi ; s += 2 * p )
   C[ ( s - lo ) >> 1 ] = 1;
  }
 }

/// the outcome of a range of blocks: the primes found by the sieve, the
/// numbers on which `isPrime()` differs from it and the first of them
struct Tally
{
 U64 primes = 0;
 U64 wrong = 0;
 U64 first = 0;
 };

Tally add( Tally a , const Tally & b )
{
 if( ( a.wrong == 0 ) && ( b.wrong > 0 ) )
  a.first = b.first;
 a.primes += b.primes;
 a.wrong += b.wrong;
 return( a );
 }

/// a pool on the processors of the process
std::size_t threads( void )
{
 return( std::max< std::size_t >( availableCpus() , 1 ) );
 }

}  // end( namespace )

/*--------------------------------------------------------------------------*/
/*-------------------------------- TESTS -----------------------------------*/
/*--------------------------------------------------------------------------*/

// isPrime() on the 2^31 odd numbers below 2^32 against the sieve by
// segments: no difference, and pi( 2^32 ) - 1 odd primes
ADS_TEST( "miller-rabin-32" )
{
 const auto P = smallOddPrimes();
 ThreadPool pool( threads() );
 constexpr U64 blocks = ( U64( 1 ) << 32 ) / ( 2 * kOdd );
 const Tally t = parallelReduce(
   pool , 0 , blocks , Tally() ,
   [ & ]( std::size_t lo , std::size_t hi ) {
    Tally r;
    std::vector< char > C;
    for( U64 b = lo ; b < hi ; ++b ) {
     sieveBlock( b , P , C );
     const U64 base = 2 * kOdd * b + 1;
     for( U64 i = 0 ; i < kOdd ; ++i ) {
      const bool prime = ! C[ i ];
      r.primes += prime;
      if( isPrime( base + 2 * i ) != prime )
       r = add( r , Tally{ 0 , 1 , base + 2 * i } );
      }
     }
    return( r );
    } ,
   add , 1 );
 if( t.wrong > 0 )
  std::cout << "isPrime() wrong on " << t.wrong << " numbers, the first "
	    << t.first << std::endl;
 CHECK( t.wrong == 0 );
 CHECK( t.primes + 1 == 203280221 );
 }

// isPrime() on every odd number of windows of 2^22 odd numbers around the
// bounds of the sets of bases of 64 bits, against a sieve of the windows by
// the primes below 2^32 (each found by the sieve by segments and crossing
// out its odd multiples in every window); and on the strong pseudoprimes
// psi_k of Jaeschke below 2^64, all composite
ADS_TEST( "miller-rabin-64" )
{
 constexpr U64 kSpan = U64( 1 ) << 23;  // the numbers of a window
 constexpr U64 bounds[] = { 350269456337ULL , 55245642489451ULL ,
			    7999252175582851ULL , 585226005592931977ULL ,
			    U64( 1 ) << 62 };
 // the windows, each by the even number below its first odd one: above
 // 2^32, at the top of the words and across each bound
 std::vector< U64 > W = { U64( 1 ) << 32 , 0 - kSpan };
 for( const U64 b : bounds )
  W.push_back( ( b - kSpan / 2 ) & ~U64( 1 ) );
 const std::size_t nw = W.size() , words = kSpan / 2 / 64;
 std::vector< U64 > C( nw * words , 0 );  // the composites, a bit each
 const auto P = smallOddPrimes();
 ThreadPool pool( threads() );
 constexpr U64 blocks = ( U64( 1 ) << 32 ) / ( 2 * kOdd );
 parallelFor(
   pool , 0 , blocks ,
   [ & ]( std::size_t b ) {
    std::vector< char > S;
    sieveBlock( b , P , S );
    const U64 base = 2 * kOdd * b + 1;
    for( U64 i = 0 ; i < kOdd ; ++i ) {
     if( S[ i ] )
      continue;
     const U64 p = base + 2 * i;  // an odd prime
     for( std::size_t w = 0 ; w < nw ; ++w ) {
      const U64 lo = W[ w ];  // even; its window holds lo + 1, lo + 3, ...
      U64 o = ( p - lo % p ) % p;  // the first multiple at lo + o
      if( ( ( lo + o ) & 1 ) == 0 )
       o += p;
      for( ; o < kSpan ; o += 2 * p ) {
       const U64 j = w * words * 64 + ( o >> 1 );
       std::atomic_ref< U64 >( C[ j >> 6 ] )
	 .fetch_or( U64( 1 ) << ( j & 63 ) , std::memory_order_relaxed );
       }
      }
     }
    } ,
   1 );
 const Tally t = parallelReduce(
   pool , 0 , nw * 64 , Tally() ,
   [ & ]( std::size_t lo , std::size_t hi ) {
    Tally r;
    for( std::size_t k = lo ; k < hi ; ++k ) {  // 1/64 of a window
     const std::size_t w = k / 64 , part = k % 64;
     const U64 odd = kSpan / 2 / 64;
     for( U64 i = part * odd ; i < ( part + 1 ) * odd ; ++i ) {
      const U64 j = w * words * 64 + i , n = W[ w ] + 2 * i + 1;
      const bool prime = ! ( ( C[ j >> 6 ] >> ( j & 63 ) ) & 1 );
      r.primes += prime;
      if( isPrime( n ) != prime )
       r = add( r , Tally{ 0 , 1 , n } );
      }
     }
    return( r );
    } ,
   add , 1 );
 if( t.wrong > 0 )
  std::cout << "isPrime() wrong on " << t.wrong << " numbers, the first "
	    << t.first << std::endl;
 CHECK( t.wrong == 0 );
 CHECK( t.primes > 0 );
 // the least strong pseudoprimes to the first k prime bases, k = 1 to 9
 // (psi_8 = psi_9)
 for( const U64 n :
      { 2047ULL , 1373653ULL , 25326001ULL , 3215031751ULL , 2152302898747ULL ,
	3474749660383ULL , 341550071728321ULL , 3825123056546413051ULL } )
  CHECK( ! isPrime( n ) );
 CHECK( isPrime( 18446744073709551557ULL ) );  // the largest prime word
 }

/*--------------------------------------------------------------------------*/
/*-------------------------------- MAIN ------------------------------------*/
/*--------------------------------------------------------------------------*/

int main( int argc , char ** argv )
{
 return( ADS::test::main( argc , argv ) );
 }

/*--------------------------------------------------------------------------*/
/*------------------------ End File exhaustive.cpp -------------------------*/
/*--------------------------------------------------------------------------*/
