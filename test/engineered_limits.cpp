/*--------------------------------------------------------------------------*/
/*----------------------- File engineered_limits.cpp -----------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * Tests of the executors under a limit of the address space of the process,
 * beyond the book; not in tests.txt, since it reads /proc and sets
 * RLIMIT_AS, which only Linux honours for the stacks of the threads: CMake
 * builds it on Linux without the sanitizers, whose shadow memory a limit
 * of the address space forbids. pool-thread-failure lowers the limit to a
 * little above what the process maps, so that a ThreadPool of 64 threads
 * cannot start them all: the constructor throws, after stopping and
 * joining the threads it started, instead of destroying them joinable
 * (std::terminate), and with the limit raised again a pool runs.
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

#include "ADS/parallel/ThreadPool.h"

#include <sys/resource.h>

#include <atomic>
#include <fstream>
#include <unistd.h>

/*--------------------------------------------------------------------------*/
/*--------------------------------- TESTS ----------------------------------*/
/*--------------------------------------------------------------------------*/

using namespace ADS;

// the bytes that the process maps, from /proc/self/statm
static std::size_t mapped( void )
{
 std::ifstream in( "/proc/self/statm" );
 std::size_t pages = 0;
 in >> pages;
 return( pages * std::size_t( sysconf( _SC_PAGESIZE ) ) );
 }

ADS_TEST( "pool-thread-failure" )
{
 rlimit old{};
 CHECK( getrlimit( RLIMIT_AS , &old ) == 0 );
 rlimit low = old;
 low.rlim_cur = rlim_t( mapped() + ( std::size_t( 48 ) << 20 ) );
 CHECK( ( old.rlim_cur == RLIM_INFINITY ) || ( low.rlim_cur < old.rlim_cur ) );
 CHECK( setrlimit( RLIMIT_AS , &low ) == 0 );
 bool thrown = false;
 try {
  ThreadPool pool( 64 );
  }
 catch( const std::exception & ) {
  thrown = true;
  }
 CHECK( setrlimit( RLIMIT_AS , &old ) == 0 );
 CHECK( thrown );
 ThreadPool pool( 4 );
 std::atomic< std::size_t > calls{ 0 };
 pool.bulk( 100 , [ & ]( std::size_t ) { ++calls; } );
 CHECK( calls.load() == 100 );
 }

/*--------------------------------------------------------------------------*/
/*-------------------------------- MAIN ------------------------------------*/
/*--------------------------------------------------------------------------*/

int main( int argc , char ** argv )
{
 return( ADS::test::main( argc , argv ) );
 }

/*--------------------------------------------------------------------------*/
/*--------------------- End File engineered_limits.cpp ---------------------*/
/*--------------------------------------------------------------------------*/
