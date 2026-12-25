/*--------------------------------------------------------------------------*/
/*------------------------- File contract_unit.cpp -------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * A translation unit of the test of the levels of the contracts mixed in a
 * program [see contract_units.cpp], compiled twice into the same program:
 * `ADS_CONTRACT_UNIT` is the letter of the unit (`A` at the level 3, `B`
 * at the level 0), which names its functions. Both make a `run()` of 2
 * calls on a pool with the same type of function, so that the code that
 * the two units share (the call of a worker) may come from either, and
 * each arrives at a witness of a run, and checks it, at its own level.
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
#include <cstddef>
#include <functional>

/*--------------------------------------------------------------------------*/
/*------------------------------ FUNCTIONS ---------------------------------*/
/*--------------------------------------------------------------------------*/

#define ADS_CONTRACT_CAT2( a, b ) a##b
#define ADS_CONTRACT_CAT( a, b ) ADS_CONTRACT_CAT2( a, b )
#define ADS_CONTRACT_FN( f ) ADS_CONTRACT_CAT( f, ADS_CONTRACT_UNIT )

/// the calls of a run of 2 on `pool` made by the unit, counted in `calls`;
/// false if the run threw `contract_violation`; inlined whole where the
/// compiler can, so that the run of the unit is its own code while the
/// call of a worker, whose address the run takes, may be that of the other
/// unit
[[gnu::flatten]] bool ADS_CONTRACT_FN( contractRun )(
  ADS::ThreadPool & pool , std::atomic< int > & calls )
{
 std::function< void( std::size_t ) > f = [ & ]( std::size_t ) {
  calls.fetch_add( 1 );
  };
 try {
  pool.run( 2 , f );
  }
 catch( const ADS::contract_violation & ) {
  return( false );
  }
 return( true );
 }

/// the arrival of a call at the witness `w` of a run, at the level of the
/// unit: whether its body may run
[[gnu::flatten]] bool ADS_CONTRACT_FN( contractArrive )(
  ADS::detail::RunWitness & w )
{
 return( w.arrive() );
 }

/// the check of the witness `w` that the caller of a run makes once all
/// its calls have returned, at the level of the unit: false if it threw
/// `contract_violation`
[[gnu::flatten]] bool ADS_CONTRACT_FN( contractCheck )(
  const ADS::detail::RunWitness & w )
{
 try {
  w.check();
  }
 catch( const ADS::contract_violation & ) {
  return( false );
  }
 return( true );
 }

/*--------------------------------------------------------------------------*/
/*------------------------- End File contract_unit.cpp ---------------------*/
/*--------------------------------------------------------------------------*/
