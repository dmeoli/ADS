/*--------------------------------------------------------------------------*/
/*---------------------------- File core.cpp -------------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * The program built against ADS::core alone: a parallelFor() on a
 * ThreadPool whose calls send their squares to an MPSCInbox, which are then
 * put in a FlatHashTable and in a DaryHeap and checked. It must compile
 * with no macro of a backend, and link none of their libraries [see
 * CMakeLists.txt].
 */
/*--------------------------------------------------------------------------*/

#if ! defined( ADS_CORE_ONLY )
 #error "core.cpp is built through ADS::core"
#endif
#if defined( ADS_WITH_GMP ) || defined( ADS_WITH_BLAS ) ||                    \
  defined( ADS_WITH_BOOST ) || defined( ADS_WITH_HWLOC ) ||                   \
  defined( ADS_WITH_HIGHWAY ) || defined( ADS_WITH_HURCHALLA ) ||             \
  defined( ADS_WITH_LIBSAIS )
 #error "ADS::core carries the macro of a backend"
#endif

#include "ADS/concurrent/MPSCInbox.h"
#include "ADS/dictionary/FlatHashTable.h"
#include "ADS/parallel/ThreadPool.h"
#include "ADS/priority/DaryHeap.h"

#include <cstddef>
#include <iostream>
#include <vector>

int main()
{
 const std::size_t n = 1000;
 ADS::MPSCInbox< std::size_t > inbox;
 {
  ADS::ThreadPool pool( 4 );
  ADS::parallelFor(
    pool , 0 , n , [ & ]( std::size_t i ) { inbox.push( i * i ); } , 16 );
  }
 std::vector< std::size_t > got = inbox.take();
 ADS::FlatHashTable< std::size_t , std::size_t > table;
 ADS::DaryHeap< std::size_t > heap;  // the least on top
 for( std::size_t x : got ) {
  table.insert( x , x );
  heap.push( x );
  }
 bool ok = ( got.size() == n ) && ( table.size() == n );
 for( std::size_t i = 0 ; ok && ( i < n ) ; ++i )
  ok = table.contains( i * i ) && ( heap.pop() == i * i );
 std::cout << ( ok ? "ok" : "wrong" ) << '\n';
 return( ok ? 0 : 1 );
 }

/*--------------------------------------------------------------------------*/
/*-------------------------- End File core.cpp -----------------------------*/
/*--------------------------------------------------------------------------*/
