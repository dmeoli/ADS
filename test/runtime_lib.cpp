/*--------------------------------------------------------------------------*/
/*-------------------------- File runtime_lib.cpp --------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * A shared library of the test of the state of the runtime across the
 * modules of a program [see runtime_lib.h and runtime_modules.cpp], built
 * twice, with `RUNTIME_LIB_NAME` A and B: the code of `ThreadPool` that it
 * runs is its own copy of the headers, and with `ADS_SHARED_RUNTIME` 0 so
 * is the state of the threads that it reads.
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

#include "runtime_lib.h"

#include <stdexcept>

/*--------------------------------------------------------------------------*/
/*------------------------------ FUNCTIONS ---------------------------------*/
/*--------------------------------------------------------------------------*/

#define RUNTIME_LIB_PASTE( X, F ) runtimeLib##X##F
#define RUNTIME_LIB_FN( X, F ) RUNTIME_LIB_PASTE( X, F )
#define RUNTIME_LIB( F ) RUNTIME_LIB_FN( RUNTIME_LIB_NAME, F )

bool RUNTIME_LIB( Caller )( void )
{
 return( ADS::isRunCaller() );
 }

int RUNTIME_LIB( Nest )( ADS::ThreadPool & p , bool caller ,
			 RuntimeLibProbe probe , void * ctx )
{
 // the caller of the run that the library does not see: the nested calls
 // would take the pool as an external thread and wait for themselves
 if( ADS::isRunCaller() != caller )
  return( kNestSplit );
 // on a worker the split is not seen, and the nested calls would wait for
 // the slot that the run holds: tried only on the state of ADS::runtime
 if( ! ADS::detail::runtime::kShared && ! caller )
  return( kNestSkipped );
 bool refused = false;
 try {
  p.run( 2 , []( std::size_t ) { } );
  }
 catch( const std::logic_error & ) {
  refused = true;
  }
 if( ! refused )
  return( kNestNotRefused );
 std::atomic< std::size_t > n{ 0 };
 p.bulk( 8 , [ & ]( std::size_t i ) {
  probe( ctx , i );
  n.fetch_add( 1 , std::memory_order_relaxed );
  } );
 return( n.load() == 8 ? kNestOk : kNestBulkShort );
 }

void RUNTIME_LIB( Probe )( void * ctx , std::size_t )
{
 auto & s = *static_cast< RuntimeLibProbeState * >( ctx );
 s.calls.fetch_add( 1 , std::memory_order_relaxed );
 if( ADS::isRunCaller() != s.mainCaller() )
  s.split.fetch_add( 1 , std::memory_order_relaxed );
 }

int RUNTIME_LIB( GroupWait )( ADS::ThreadPool::task_group & g )
{
 // with the state split, the wait inside its own task is not seen and
 // would wait for itself
 if( ! ADS::detail::runtime::kShared )
  return( kNestSkipped );
 try {
  g.wait();
  }
 catch( const std::logic_error & ) {
  return( kNestOk );
  }
 return( kNestNotRefused );
 }

const void * RUNTIME_LIB( TreeNil )( void )
{
 return( ADS::SearchTreeNodes< int , int , true >::nil() );
 }

int RUNTIME_LIB( Tree )( RuntimeLibTree & t , const void * nil , int b ,
			 int n )
{
 // a leaf of the program that is not that of the library: its walks
 // would not stop at the leaves of the tree
 if( nil != RUNTIME_LIB( TreeNil )() )
  return( kNestSplit );
 for( int k = b ; k < b + n ; ++k )
  t.insert( k , -k );
 for( int k = b ; k < b + n ; ++k )
  if( ! t.contains( k ) )
   return( kTreeWrong );
 return( t.contains( b + n ) ? kTreeWrong : kNestOk );
 }

const void * RUNTIME_LIB( Scope )( void )
{
 return( ADS::ContextScope::current() );
 }

int RUNTIME_LIB( TeamNest )( ADS::ThreadPool::Team & t )
{
 int made = 0;
 if( t.try_run( 2 , [ & ]( std::size_t ) { ++made; } ) || ( made != 0 ) )
  return( kNestNotRefused );
 return( kNestOk );
 }

/*--------------------------------------------------------------------------*/
/*------------------------ End File runtime_lib.cpp ------------------------*/
/*--------------------------------------------------------------------------*/
