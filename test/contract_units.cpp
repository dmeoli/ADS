/*--------------------------------------------------------------------------*/
/*------------------------- File contract_units.cpp ------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * The test of the levels of the contracts mixed in a program, beyond the
 * book: one program linked from this file and from two units of
 * `contract_unit.cpp`, the unit B at the level 0 linked before the unit A
 * at the level 3, so that the linker may take from B the code that the two
 * share. The calls of a run arrive at a witness of the level of the run,
 * so that 100 runs of each unit on a pool of 2 threads must make their 2
 * calls and throw nothing, whichever unit the code of the workers comes
 * from. A call alone at a witness of A fails it after `ADS_RUN_WITNESS_MS`,
 * makes no body and the check throws; at a witness of B it makes its body
 * and the check passes, on every compiler, since the level is an argument
 * of the witness. Where the compiler has `gnu::abi_tag`, `front()` of an
 * empty `SmallVector` must also throw in A and not in B, each unit keeping
 * the checks of its own level [see ADS_LEVEL_TAG].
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

#include "ADS/parallel/ThreadPool.h"

#include <atomic>
#include <iostream>

/*--------------------------------------------------------------------------*/
/*------------------------------ FUNCTIONS ---------------------------------*/
/*--------------------------------------------------------------------------*/

bool contractRunA( ADS::ThreadPool & pool , std::atomic< int > & calls );
bool contractRunB( ADS::ThreadPool & pool , std::atomic< int > & calls );
bool contractAloneA( bool & thrown );
bool contractAloneB( bool & thrown );
bool contractFrontA( void );
bool contractFrontB( void );

/*--------------------------------------------------------------------------*/
/*-------------------------------- MAIN ------------------------------------*/
/*--------------------------------------------------------------------------*/

int main( void )
{
 ADS::ThreadPool pool( 2 );
 std::atomic< int > a{ 0 } , b{ 0 };
 int refused = 0;
 for( int r = 0 ; r < 100 ; ++r ) {
  refused += contractRunA( pool , a ) ? 0 : 1;
  refused += contractRunB( pool , b ) ? 0 : 1;
  }
 // a call alone: the witness of A fails, that of B lets it run
 bool thrownA , thrownB;
 const bool bodyA = contractAloneA( thrownA );
 const bool bodyB = contractAloneB( thrownB );
 const bool alone = ! bodyA && thrownA && bodyB && ! thrownB;
 // the precondition of an inline function, at the level of each unit
 // where the names carry it
#if __has_cpp_attribute( gnu::abi_tag )
 constexpr bool tagged = true;
#else
 constexpr bool tagged = false;
#endif
 const bool frontA = contractFrontA() , frontB = contractFrontB();
 const bool front = ! tagged || ( frontA && ! frontB );
 const bool ok = ( refused == 0 ) && ( a.load() == 200 ) &&
		 ( b.load() == 200 ) && alone && front;
 std::cout << "unit A " << a.load() << " calls, unit B " << b.load()
	   << " calls, " << refused << " runs refused; a call alone: A "
	   << ( bodyA ? "body" : "no body" ) << ( thrownA ? ", thrown" : "" )
	   << ", B " << ( bodyB ? "body" : "no body" )
	   << ( thrownB ? ", thrown" : "" ) << "; front() of an empty vector "
	   << "throws: A " << frontA << ", B " << frontB
	   << ( tagged ? "" : " (not required, no gnu::abi_tag)" ) << '\n'
	   << ( ok ? "PASSED" : "FAILED" ) << " contract-units" << std::endl;
 return( ok ? 0 : 1 );
 }

/*--------------------------------------------------------------------------*/
/*------------------------ End File contract_units.cpp ---------------------*/
/*--------------------------------------------------------------------------*/
