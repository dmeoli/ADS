/*--------------------------------------------------------------------------*/
/*----------------------- File engineered_limits.cpp -----------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * Tests under the limits of the process, beyond the book; not in tests.txt,
 * since it reads /proc and sets RLIMIT_AS, which only Linux honours for the
 * stacks of the threads, and RLIMIT_FSIZE: CMake builds it on Linux without
 * the sanitizers, whose shadow memory a limit of the address space
 * forbids. pool-thread-failure lowers the limit to a little above what the
 * process maps, so that a ThreadPool of 64 threads cannot start them all:
 * the constructor throws, after stopping and joining the threads it
 * started, instead of destroying them joinable (std::terminate), and with
 * the limit raised again a pool runs. record-file-failed-append lowers the
 * size of a file that the process may write, so that a write of a
 * RecordWriter stops in the middle of its records: the append throws and
 * cuts the file back, the writer keeps its buffer, and its flush with the
 * limit raised writes each record once.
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

#include "ADS/external/RecordFile.h"
#include "ADS/parallel/ThreadPool.h"

#include <sys/resource.h>

#include <atomic>
#include <csignal>
#include <cstdint>
#include <fstream>
#include <numeric>
#include <stdexcept>
#include <vector>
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

ADS_TEST( "record-file-failed-append" )
{
 // files of at most 4000 bytes: the append of 1000 records of 8 bytes
 // writes 500 of them and fails (SIGXFSZ ignored, the write gives EFBIG)
 TempDirectory dir;
 RecordFile< std::uint64_t > f( dir / "r.dat" );
 const std::uint64_t first = 7;
 f.append( &first , 1 );
 const auto old = std::signal( SIGXFSZ , SIG_IGN );
 rlimit lim{};
 CHECK( getrlimit( RLIMIT_FSIZE , &lim ) == 0 );
 rlimit low = lim;
 low.rlim_cur = 4000;
 CHECK( setrlimit( RLIMIT_FSIZE , &low ) == 0 );
 RecordWriter< std::uint64_t > w( f , 1000 );
 for( std::uint64_t i = 0 ; i < 999 ; ++i )
  w.push( i );
 bool thrown = false;
 try {
  w.push( 999 );  // the buffer full: written
  }
 catch( const std::runtime_error & ) {
  thrown = true;
  }
 const std::size_t after = f.size();
 CHECK( setrlimit( RLIMIT_FSIZE , &lim ) == 0 );
 std::signal( SIGXFSZ , old );
 CHECK( thrown && ( after == 1 ) && ( w.pending() == 1000 ) );
 w.flush();
 std::vector< std::uint64_t > expect( 1001 );
 expect[ 0 ] = 7;
 std::iota( expect.begin() + 1 , expect.end() , std::uint64_t( 0 ) );
 CHECK( f.readAll() == expect );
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
