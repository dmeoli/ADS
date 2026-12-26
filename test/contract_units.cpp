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
 * `ADS_RUN_WITNESS_MS` while the calls of the workers have run. On a
 * witness alone, a call of each unit both make their body; a call of A
 * alone fails it, a call of B that arrives later makes no body, and the
 * check of the caller throws at both levels.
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
#include <thread>

/*--------------------------------------------------------------------------*/
/*------------------------------ FUNCTIONS ---------------------------------*/
/*--------------------------------------------------------------------------*/

bool contractRunA( ADS::ThreadPool & pool , std::atomic< int > & calls );
bool contractRunB( ADS::ThreadPool & pool , std::atomic< int > & calls );
bool contractArriveA( ADS::detail::RunWitness & w );
bool contractArriveB( ADS::detail::RunWitness & w );
bool contractCheckA( const ADS::detail::RunWitness & w );
bool contractCheckB( const ADS::detail::RunWitness & w );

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
 // a witness of 2 calls, one of each unit: both arrive, both bodies run,
 // and the checks of both levels pass
 ADS::detail::RunWitness go( 2 );
 bool goA = false;
 std::thread t( [ & ] { goA = contractArriveA( go ); } );
 const bool goB = contractArriveB( go );
 t.join();
 const bool together =
   goA && goB && contractCheckA( go ) && contractCheckB( go );
 // a call of A alone fails the witness after its wait, and the call of B
 // that arrives later makes no body; then the caller throws at either
 // level, so that no run returns with a body skipped. Where the compiler
 // does not inline the arrival into the function of A (it does not know
 // gnu::flatten), the linker may keep for both units the arrival of B,
 // which never waits nor fails: a call of A alone that makes its body has
 // then run the code of the level 0, and the failure cannot be made
 // (the feature test of contract_flatten.cpp)
#if __has_cpp_attribute( gnu::flatten )
 constexpr bool flattened = true;
#else
 constexpr bool flattened = false;
#endif
 ADS::detail::RunWitness fail( 2 );
 const bool skipA = ! contractArriveA( fail );
 const bool skipB = ! contractArriveB( fail );
 const bool thrown =
   ( ! contractCheckA( fail ) ) && ( ! contractCheckB( fail ) );
 const bool failure = skipA ? skipB && thrown : ! flattened;
 const bool ok = ( refused == 0 ) && ( a.load() == 200 ) &&
		 ( b.load() == 200 ) && together && failure;
 std::cout << "unit A " << a.load() << " calls, unit B " << b.load()
	   << " calls, " << refused << " runs refused; witness of A and B "
	   << ( together ? "passed" : "failed" ) << ", failed by A: ";
 if( skipA )
  std::cout << ( skipB ? "no body" : "a body run" ) << ", "
	    << ( thrown ? "thrown" : "not thrown" ) << " at both levels\n";
 else
  std::cout << "not made, the arrival of A at the level 0 of B\n";
 std::cout << ( ok ? "PASSED" : "FAILED" ) << " contract-units" << std::endl;
 return( ok ? 0 : 1 );
 }

/*--------------------------------------------------------------------------*/
/*------------------------ End File contract_units.cpp ---------------------*/
/*--------------------------------------------------------------------------*/
