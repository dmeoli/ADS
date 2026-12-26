/*--------------------------------------------------------------------------*/
/*------------------------- File contract_unit.cpp -------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * A translation unit of the test of the levels of the contracts mixed in a
 * program [see contract_units.cpp], compiled twice into the same program:
 * `ADS_CONTRACT_UNIT` is the letter of the unit (`A` at the level 3, `B`
 * at the level 0), which names its functions. Both make a `run()` of 2
 * calls on a pool with the same type of function, a call alone at a
 * witness of a run of their own level, and a precondition of an inline
 * function of ADS.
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
#include "ADS/sequence/SmallVector.h"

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
/// false if the run threw `contract_violation`
bool ADS_CONTRACT_FN( contractRun )( ADS::ThreadPool & pool ,
				     std::atomic< int > & calls )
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

/// one call alone at the witness of a run of 2 calls at the level of the
/// unit: whether its body may run, and in `thrown` whether the check of the
/// caller then throws `contract_violation`
bool ADS_CONTRACT_FN( contractAlone )( bool & thrown )
{
 ADS::detail::RunWitness< ADS_CONTRACTS > w( 2 );
 const bool body = w.arrive();
 thrown = false;
 try {
  w.check();
  }
 catch( const ADS::contract_violation & ) {
  thrown = true;
  }
 return( body );
 }

/// whether `front()` of an empty SmallVector throws `contract_violation`, a
/// precondition of an inline function, made at the level of the unit where
/// its name carries the level [see ADS_LEVEL_TAG]
bool ADS_CONTRACT_FN( contractFront )( void )
{
 ADS::SmallVector< int , 8 > v;
 try {
  [[maybe_unused]] const int * p = &v.front();
  }
 catch( const ADS::contract_violation & ) {
  return( true );
  }
 return( false );
 }

/*--------------------------------------------------------------------------*/
/*------------------------- End File contract_unit.cpp ---------------------*/
/*--------------------------------------------------------------------------*/
