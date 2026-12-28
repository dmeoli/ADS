/*--------------------------------------------------------------------------*/
/*---------------------------- File Runtime.cpp ----------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * The library `ADS::runtime`, built when `ADS_SHARED_RUNTIME` is on and
 * always shared: the one copy, for every module of a program, of the state
 * of each thread and of the objects of the process [see `Runtime.h`].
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

#include "ADS/Runtime.h"

#include <cstring>
#include <mutex>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

/*--------------------------------------------------------------------------*/
/*-------------------------- IMPLEMENTATION --------------------------------*/
/*--------------------------------------------------------------------------*/

namespace ADS::detail::runtime
{

namespace
{

/// the state of the thread: constant initialization and no destructor, so
/// that its access is that of an address in the block of the thread
thread_local ThreadState t_state;

/// the calls to make when the thread ends, the last first
struct Exits
{
 std::vector< std::pair< void ( * )( void * ) , void * > > calls;

 ~Exits() {
  while( ! calls.empty() ) {
   const auto c = calls.back();
   calls.pop_back();
   c.first( c.second );
   }
  }
 };

thread_local Exits t_exits;

/// the objects of the process and the names of the tags, under a lock;
/// never destroyed, since a thread may end after the statics. The lock is
/// recursive, since the maker of an object may ask for another (e.g., a
/// pool of size classes, for the counter of the identities)
struct Registry
{
 std::recursive_mutex m;
 std::unordered_map< std::string , void * > objects;
 std::vector< std::string > tags;
 };

Registry & registry( void )
{
 static Registry * r = new Registry;
 return( *r );
 }

}  // end( anonymous namespace )

ThreadState & threadState( void ) noexcept
{
 return( t_state );
 }

unsigned tagIndex( const char * name )
{
 Registry & r = registry();
 std::lock_guard< std::recursive_mutex > g( r.m );
 for( std::size_t i = 0 ; i < r.tags.size() ; ++i )
  if( std::strcmp( r.tags[ i ].c_str() , name ) == 0 )
   return( unsigned( i ) );
 if( r.tags.size() >= kTags )
  throw( std::length_error( "ADS::detail::runtime::tagIndex: more than "
			    "64 tags" ) );
 r.tags.emplace_back( name );
 return( unsigned( r.tags.size() - 1 ) );
 }

void * processObject( const char * name , void * ( *make )( void ))
{
 Registry & r = registry();
 std::lock_guard< std::recursive_mutex > g( r.m );
 if( const auto it = r.objects.find( name ); it != r.objects.end() )
  return( it->second );
 // made before it is put in the map, which the maker may fill meanwhile
 void * const o = make();
 r.objects.emplace( name , o );
 return( o );
 }

void atThreadExit( void ( *f )( void * ) , void * a )
{
 t_exits.calls.emplace_back( f , a );
 }

}  // end( namespace ADS::detail::runtime )

/*--------------------------------------------------------------------------*/
/*------------------------- End File Runtime.cpp ---------------------------*/
/*--------------------------------------------------------------------------*/
