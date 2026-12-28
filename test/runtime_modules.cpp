/*--------------------------------------------------------------------------*/
/*------------------------ File runtime_modules.cpp ------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * The state of the runtime across the modules of a program [see
 * `Runtime.h`]: a `ThreadPool` of this program used by the code of two
 * shared libraries built with their symbols hidden [see runtime_lib.cpp],
 * in a run whose calls ask `isRunCaller()` here and in both libraries,
 * which must agree, and from which the library A makes a nested run, which
 * must be refused, and a nested `bulk()` whose calls are made by the
 * library B, which asks `isRunCaller()` again; a `bulk()` of this program
 * whose calls are made by B; and the wait of a group inside a task of that
 * group, made by A, which must be refused; a Red-Black tree of this program
 * filled by A, by B and here, whose sentinel leaf must be the same in the
 * three modules. With `ADS_SHARED_RUNTIME` 0 each library reads its own
 * copy of the state of the threads, and the test fails (the caller of the
 * run is not seen by the libraries, and the leaves of the tree differ),
 * which is the reason of `ADS::runtime`; with 1 it passes. The nested calls
 * that a split state would make wait forever are not tried where the split
 * cannot be seen.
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

#include <atomic>
#include <cstddef>
#include <iostream>

/*--------------------------------------------------------------------------*/
/*------------------------------ FUNCTIONS ---------------------------------*/
/*--------------------------------------------------------------------------*/

/// `isRunCaller()` in this program
static bool mainCaller( void )
{
 return( ADS::isRunCaller() );
 }

/*--------------------------------------------------------------------------*/
/*-------------------------------- MAIN ------------------------------------*/
/*--------------------------------------------------------------------------*/

int main( void )
{
 ADS::ThreadPool pool( 4 );
 RuntimeLibProbeState probe;
 probe.mainCaller = &mainCaller;

 // a run: isRunCaller() here and in the libraries, and the nested calls
 std::atomic< int > split{ 0 } , status[ 5 ] = {};
 pool.run( 4 , [ & ]( std::size_t ) {
  const bool c = ADS::isRunCaller();
  if( ( runtimeLibACaller() != c ) || ( runtimeLibBCaller() != c ) )
   split.fetch_add( 1 );
  status[ runtimeLibANest( pool , c , &runtimeLibBProbe , &probe ) ].fetch_add(
    1 );
  } );

 // a bulk() of this program whose calls are made by B
 pool.bulk( 64 , [ & ]( std::size_t i ) { runtimeLibBProbe( &probe , i ); } );

 // the wait of a group inside its task, made by A
 ADS::ThreadPool::task_group g( pool );
 std::atomic< int > wait{ -1 };
 g.run( [ & ] { wait = runtimeLibAGroupWait( g ); } );
 g.wait();

 // a tree of this program filled by A, then by B, then here, and emptied
 // here of the keys of A
 RuntimeLibTree t;
 const void * nil = ADS::SearchTreeNodes< int , int , true >::nil();
 const int treeA = runtimeLibATree( t , nil , 0 , 100 );
 const int treeB = runtimeLibBTree( t , nil , 100 , 100 );
 int tree = ( treeA != kNestOk ) ? treeA : treeB;
 if( tree == kNestOk ) {
  for( int k = 200 ; k < 300 ; ++k )
   t.insert( k , -k );
  for( int k = 0 ; k < 100 ; ++k )
   t.remove( k );
  for( int k = 0 ; k < 300 ; ++k )
   if( t.contains( k ) != ( k >= 100 ) )
    tree = kTreeWrong;
  if( t.size() != 200 )
   tree = kTreeWrong;
  }

 // the scope of this program seen by A on this thread, and by B in the
 // calls of a bulk() of the decorator, on whatever thread they run; a run
 // of a team nested in a call of its run, refused by A
 int scopeLabel = 0;
 std::atomic< int > scope{ 0 } , teamNest{ 0 };
 {
  ADS::ContextScope s( &scopeLabel );
  if( runtimeLibAScope() == &scopeLabel )
   scope.fetch_add( 1 );
  ADS::ContextExecutor< ADS::ThreadPool > ex( pool );
  ex.bulk( 64 , [ & ]( std::size_t ) {
   if( runtimeLibBScope() == &scopeLabel )
    scope.fetch_add( 1 );
   } );
  }
 ADS::ThreadPool::Team team( pool , 3 );
 team.run( 3 , [ & ]( std::size_t ) {
  teamNest.fetch_add( runtimeLibATeamNest( team ) == kNestOk ? 0 : 1 );
  } );

 const bool shared = ADS::detail::runtime::kShared;
 const bool ok =
   ( split == 0 ) && ( probe.split == 0 ) && ( status[ kNestSplit ] == 0 ) &&
   ( status[ kNestNotRefused ] == 0 ) && ( status[ kNestBulkShort ] == 0 ) &&
   ( tree == kNestOk ) &&
   ( ! shared ||
     ( ( status[ kNestOk ] == 4 ) && ( probe.calls == 64 + 4 * 8 ) &&
       ( wait == kNestOk ) && ( scope == 65 ) && ( teamNest == 0 ) ) );
 std::cout << "shared runtime " << shared << ": isRunCaller split in " << split
	   << " calls of 4 and in " << probe.split << " calls of "
	   << probe.calls << " of B; nested ok " << status[ kNestOk ]
	   << ", split " << status[ kNestSplit ] << ", skipped "
	   << status[ kNestSkipped ] << ", not refused "
	   << status[ kNestNotRefused ] << ", bulk short "
	   << status[ kNestBulkShort ] << "; wait of the group " << wait
	   << "; tree across the modules " << tree << "; scope seen in "
	   << scope << " of 65; nested team runs not refused " << teamNest
	   << "\n"
	   << ( ok ? "PASSED" : "FAILED" ) << " runtime-modules" << std::endl;
 return( ok ? 0 : 1 );
 }

/*--------------------------------------------------------------------------*/
/*---------------------- End File runtime_modules.cpp ----------------------*/
/*--------------------------------------------------------------------------*/
