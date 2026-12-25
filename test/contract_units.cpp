/*--------------------------------------------------------------------------*/
/*------------------------ File contract_units.cpp -------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * The test of the levels of the contracts [see `Abi.h`], beyond the book:
 * one program linked from this file and from two units of
 * `contract_unit.cpp`, one at the level 0 of `ADS_CONTRACTS` and one at the
 * level 3, built under the sanitizers of the addresses and of the
 * undefined behavior where the compiler has them. The level changes no
 * layout, so that a `ThreadPool` made here must run the loops of both
 * units, and a `FlatHashTable< int , int >` filled in turn by the two must
 * hold what both put in it, whichever unit checks it.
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

#include <cstddef>
#include <cstdint>
#include <iostream>

/*--------------------------------------------------------------------------*/
/*------------------------------ FUNCTIONS ---------------------------------*/
/*--------------------------------------------------------------------------*/

using Table = ADS::FlatHashTable< int , int >;

std::uint64_t contractPoolOff( ADS::ThreadPool & pool , std::size_t n );
std::uint64_t contractPoolOn( ADS::ThreadPool & pool , std::size_t n );
void contractFillOff( Table & T , int lo , int hi );
void contractFillOn( Table & T , int lo , int hi );
bool contractCheckOff( const Table & T , int hi );
bool contractCheckOn( const Table & T , int hi );

/*--------------------------------------------------------------------------*/
/*-------------------------------- MAIN ------------------------------------*/
/*--------------------------------------------------------------------------*/

int main( void )
{
 // the pool of this unit, running the loops of the two in turn
 const std::size_t n = 10000;
 const std::uint64_t sum = std::uint64_t( n ) * ( n - 1 ) / 2;
 ADS::ThreadPool pool( 4 );
 bool shared = true;
 for( int r = 0 ; r < 8 ; ++r )
  shared = shared && ( contractPoolOff( pool , n ) == sum ) &&
	   ( contractPoolOn( pool , n ) == sum );

 // one table, filled by both units through its growth, checked by both
 Table T;
 contractFillOff( T , 0 , 5000 );
 contractFillOn( T , 5000 , 10000 );
 contractFillOff( T , 10000 , 20000 );
 const bool table =
   contractCheckOn( T , 20000 ) && contractCheckOff( T , 20000 );

 const bool ok = shared && table;
 std::cout << ( ok ? "PASSED" : "FAILED" ) << " contract-units (pool "
	   << shared << ", table " << table << ")" << std::endl;
 return( ok ? 0 : 1 );
 }

/*--------------------------------------------------------------------------*/
/*---------------------- End File contract_units.cpp -----------------------*/
/*--------------------------------------------------------------------------*/
