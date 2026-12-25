/*--------------------------------------------------------------------------*/
/*------------------------- File contract_unit.cpp -------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * A translation unit of the test of the levels of the contracts [see
 * contract_units.cpp], compiled twice into the same program, once at the
 * level 0 and once at the level 3 of `ADS_CONTRACTS`: `ADS_CONTRACT_UNIT`
 * is the name of the unit (`Off` or `On`), which ends the names of its
 * functions. They run a `parallelFor()` on a `ThreadPool` of the other unit
 * and fill or check a `FlatHashTable< int , int >` of the other unit.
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

#include "ADS/dictionary/FlatHashTable.h"
#include "ADS/parallel/ThreadPool.h"

#include <atomic>
#include <cstddef>
#include <cstdint>

/*--------------------------------------------------------------------------*/
/*------------------------------ FUNCTIONS ---------------------------------*/
/*--------------------------------------------------------------------------*/

#define ADS_CONTRACT_CAT2( a, b ) a##b
#define ADS_CONTRACT_CAT( a, b ) ADS_CONTRACT_CAT2( a, b )
#define ADS_CONTRACT_FN( f ) ADS_CONTRACT_CAT( f, ADS_CONTRACT_UNIT )

using Table = ADS::FlatHashTable< int , int >;

/// the sum of \f$ 0 , \ldots , n - 1 \f$ by a parallelFor() on `pool`
std::uint64_t ADS_CONTRACT_FN( contractPool )( ADS::ThreadPool & pool ,
					       std::size_t n )
{
 std::atomic< std::uint64_t > s = 0;
 ADS::parallelFor( pool , 0 , n , [ & ]( std::size_t i ) { s += i; } , 16 );
 return( s );
 }

/// inserts in \f$ T \f$ the keys \f$ k \cdot 7919 \f$ with the values
/// \f$ k \f$, for \f$ k \f$ from `lo` to `hi` - 1, and removes those of the
/// odd \f$ k \f$
void ADS_CONTRACT_FN( contractFill )( Table & T , int lo , int hi )
{
 for( int k = lo ; k < hi ; ++k )
  T.insert( k * 7919 , k );
 for( int k = lo ; k < hi ; ++k )
  if( k % 2 )
   T.remove( k * 7919 );
 }

/// whether \f$ T \f$ holds the even \f$ k \f$ below `hi` that
/// contractFill() put in it, and no other key
bool ADS_CONTRACT_FN( contractCheck )( const Table & T , int hi )
{
 bool ok = T.size() == std::size_t( ( hi + 1 ) / 2 );
 for( int k = 0 ; ok && ( k < hi ) ; ++k ) {
  const int * v = T.find( k * 7919 );
  ok = ( k % 2 ) ? ! v : ( v && ( *v == k ) );
  }
 return( ok );
 }

/*--------------------------------------------------------------------------*/
/*---------------------- End File contract_unit.cpp ------------------------*/
/*--------------------------------------------------------------------------*/
