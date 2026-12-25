/*--------------------------------------------------------------------------*/
/*------------------------- File contract_units.cpp ------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * The test of the levels of the contracts mixed in a program, beyond the
 * book: one program linked from this file and from two units of
 * `contract_unit.cpp`, the unit B at the level 0 linked before the unit A
 * at the level 3, so that the linker may take from B the code that the two
 * share. The arrival of the calls of a run at its witness is made at every
 * level, so that a run of A whose workers come from B still sees them
 * arrive: 100 runs of each unit on a pool of 2 threads must make their 2
 * calls and throw nothing, instead of failing the witness after
 * `ADS_RUN_WITNESS_MS` while the calls of the workers have run.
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
 const bool ok = ( refused == 0 ) && ( a.load() == 200 ) &&
		 ( b.load() == 200 );
 std::cout << "unit A " << a.load() << " calls, unit B " << b.load()
	   << " calls, " << refused << " runs refused\n"
	   << ( ok ? "PASSED" : "FAILED" ) << " contract-units" << std::endl;
 return( ok ? 0 : 1 );
 }

/*--------------------------------------------------------------------------*/
/*------------------------ End File contract_units.cpp ---------------------*/
/*--------------------------------------------------------------------------*/
