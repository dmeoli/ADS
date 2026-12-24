/*--------------------------------------------------------------------------*/
/*--------------------------- File CountedNew.h ----------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * The plain operator new of a test program replaced by one on malloc()
 * whose calls and bytes are counted on demand, for the tests that count
 * the allocations of an operation at a few sizes; included by one source
 * of a program only, since it defines the global operators.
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

#ifndef __ADS_CountedNew
 #define __ADS_CountedNew
/* self-identification: #endif constant */

/*--------------------------------------------------------------------------*/
/*------------------------------ INCLUDES ----------------------------------*/
/*--------------------------------------------------------------------------*/

#include "ADS/Portable.h"  // ADS_NOINLINE

#include <atomic>
#include <cstddef>
#include <cstdlib>
#include <new>

/*--------------------------------------------------------------------------*/
/*------------------------------ COUNTERS ----------------------------------*/
/*--------------------------------------------------------------------------*/

namespace ADS::test
{

/// the calls and the bytes of the plain operator new while `on` is set
struct CountedNew
{
 static inline std::atomic< bool > on{ false };
 static inline std::atomic< long > calls{ 0 };
 static inline std::atomic< long > bytes{ 0 };

 /// the counts zeroed and the counting started
 static void start( void ) {
  calls = 0;
  bytes = 0;
  on = true;
  }

 /// the counting stopped
 static void stop( void ) { on = false; }
 };

}  // end( namespace ADS::test )

/*--------------------------------------------------------------------------*/
/*------------------------- THE OPERATOR NEW -------------------------------*/
/*--------------------------------------------------------------------------*/

// the plain operator new on malloc(), its calls and bytes counted on
// demand, its nothrow form, and the two deletes that go with them, none of
// them inlined, so that GCC sees a new and a delete, not a malloc() or a
// free() on one side alone; the aligned ones are those of the library

ADS_NOINLINE void * operator new( std::size_t n )
{
 if( ADS::test::CountedNew::on.load( std::memory_order_relaxed ) ) {
  ADS::test::CountedNew::calls.fetch_add( 1 , std::memory_order_relaxed );
  ADS::test::CountedNew::bytes.fetch_add( long( n ) ,
					  std::memory_order_relaxed );
  }
 if( void * p = std::malloc( n ? n : 1 ) )
  return( p );
 throw( std::bad_alloc() );
 }

ADS_NOINLINE void * operator new( std::size_t n ,
				  const std::nothrow_t & ) noexcept
{
 if( ADS::test::CountedNew::on.load( std::memory_order_relaxed ) ) {
  ADS::test::CountedNew::calls.fetch_add( 1 , std::memory_order_relaxed );
  ADS::test::CountedNew::bytes.fetch_add( long( n ) ,
					  std::memory_order_relaxed );
  }
 return( std::malloc( n ? n : 1 ) );
 }

ADS_NOINLINE void operator delete( void * p ) noexcept
{
 std::free( p );
 }

ADS_NOINLINE void operator delete( void * p , std::size_t ) noexcept
{
 std::free( p );
 }

/*--------------------------------------------------------------------------*/

#endif /* CountedNew.h included */

/*--------------------------------------------------------------------------*/
/*------------------------- End File CountedNew.h --------------------------*/
/*--------------------------------------------------------------------------*/
