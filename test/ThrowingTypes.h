/*--------------------------------------------------------------------------*/
/*-------------------------- File ThrowingTypes.h --------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * What the tests of the exception contract of the concurrent structures use
 * (the tests `exceptions-*`, see the exception contract in section 24.2 of
 * the manual): `Probe`, an item that counts the objects alive, aborts on a
 * second destructor or on the use of a destroyed object, and whose copy or
 * move throws once a budget shared by all the threads runs out; and
 * `withinSeconds( s , f )`, which runs \f$ f \f$ on a thread of its own and
 * ends the program with a failure if \f$ f \f$ has not returned after
 * \f$ s \f$ seconds, so that a structure left wedged by an exception fails
 * its test instead of hanging it.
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

#ifndef __ADS_ThrowingTypes
 #define __ADS_ThrowingTypes
/* self-identification: #endif constant */

/*--------------------------------------------------------------------------*/
/*------------------------------ INCLUDES ----------------------------------*/
/*--------------------------------------------------------------------------*/

#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <future>
#include <stdexcept>
#include <utility>

/*--------------------------------------------------------------------------*/
/*--------------------------- NAMESPACE ------------------------------------*/
/*--------------------------------------------------------------------------*/

namespace ADS::test
{

/*--------------------------------------------------------------------------*/
/*------------------------------ CLASS Probe -------------------------------*/
/*--------------------------------------------------------------------------*/

/// an item that counts the objects alive and aborts on a second destructor
/// or on the copy or move of a destroyed object, whose copy and move throw
/// `std::runtime_error` at the call that runs out the budget `arm( n )`
/// (the \f$ n \f$-th from 0, counted by all the threads), and never after it
/// or with no budget
struct Probe
{
 static constexpr std::uint64_t kAlive = 0xA11CE5ULL;  ///< the canary
 static constexpr std::uint64_t kDead = 0xDEADULL;     ///< after destruction

 int id = 0;                     ///< the identity of the item
 std::uint64_t canary = kAlive;  ///< kAlive while alive

 /// the objects alive
 static std::atomic< long > & alive( void ) {
  static std::atomic< long > n{ 0 };
  return( n );
  }

 /// the copies and moves left before the one that throws, none if negative
 static std::atomic< long > & budget( void ) {
  static std::atomic< long > b{ -1 };
  return( b );
  }

 /// the copy or the move of index \f$ n \f$ from now throws, once
 static void arm( long n ) { budget().store( n ); }

 /// no copy or move throws
 static void disarm( void ) { budget().store( -1 ); }

 /// the item \f$ i \f$
 Probe( int i = 0 ) : id( i ) { alive().fetch_add( 1 ); }

 /// a copy of \f$ o \f$, which throws if the budget runs out here
 Probe( const Probe & o ) : id( o.id ) {
  check( o );
  spend();
  alive().fetch_add( 1 );
  }

 /// \f$ o \f$ moved, which throws if the budget runs out here
 Probe( Probe && o ) : id( o.id ) {
  check( o );
  spend();
  alive().fetch_add( 1 );
  }

 /// a copy of \f$ o \f$, which throws if the budget runs out here
 Probe & operator=( const Probe & o ) {
  check( *this );
  check( o );
  spend();
  id = o.id;
  return( *this );
  }

 /// \f$ o \f$ moved, which throws if the budget runs out here
 Probe & operator=( Probe && o ) {
  check( *this );
  check( o );
  spend();
  id = o.id;
  return( *this );
  }

 /// aborts if destroyed already
 ~Probe() {
  check( *this );
  canary = kDead;
  alive().fetch_sub( 1 );
  }

 /// aborts if \f$ p \f$ was destroyed
 static void check( const Probe & p ) {
  if( p.canary != kAlive ) {
   std::fprintf( stderr , "Probe: use of a destroyed object\n" );
   std::abort();
   }
  }

 /// one of the budget spent, and the exception if it ran out here
 static void spend( void ) {
  long b = budget().load();
  while( ( b >= 0 ) && ! budget().compare_exchange_weak( b , b - 1 ) ) {
   }
  if( b == 0 )
   throw( std::runtime_error( "Probe: copy or move" ) );
  }
 };

/*--------------------------------------------------------------------------*/
/*---------------------------- withinSeconds() -----------------------------*/
/*--------------------------------------------------------------------------*/

/// \f$ f() \f$ run on a thread of its own and its exception thrown again;
/// the program ended with a failure if \f$ f \f$ has not returned after
/// \f$ s \f$ seconds (a hang, which would otherwise outlive the test, as
/// the future of `std::async` waits for its thread)
template< class F >
void withinSeconds( int s , F && f )
{
 auto r = std::async( std::launch::async , std::forward< F >( f ) );
 if( r.wait_for( std::chrono::seconds( s ) ) != std::future_status::ready ) {
  std::fprintf( stderr , "withinSeconds: no return after %d s\n" , s );
  std::fflush( stderr );
  std::_Exit( 1 );
  }
 r.get();
 }

}  // end( namespace ADS::test )

/*--------------------------------------------------------------------------*/

#endif /* ThrowingTypes.h included */

/*--------------------------------------------------------------------------*/
/*------------------------ End File ThrowingTypes.h ------------------------*/
/*--------------------------------------------------------------------------*/
