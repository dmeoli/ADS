/*--------------------------------------------------------------------------*/
/*------------------------ File dispatch_units.cpp -------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * The test of the dispatch of the vector kernels mixed in a program [see
 * `Simd.h` and `Abi.h`], beyond the book: one program linked from this file
 * and from two units of `dispatch_unit.cpp`, the unit A with the kernels
 * chosen when the program runs (`ADS_SIMD_DISPATCH` 1) and the unit B with
 * those of the flags of the compiler (0). Each call may run the copy of
 * either unit, with the same results: the hashes of a long string must be
 * equal, and a table filled by one unit must be read by the other, in both
 * directions.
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

#include <cstdint>
#include <iostream>
#include <string>

/*--------------------------------------------------------------------------*/
/*------------------------------ FUNCTIONS ---------------------------------*/
/*--------------------------------------------------------------------------*/

/// the table of the test
using Table = ADS::FlatHashTable< std::string , int >;

std::uint64_t dispatchHashA( void );
std::uint64_t dispatchHashB( void );
void dispatchFillA( Table & t );
void dispatchFillB( Table & t );
bool dispatchReadA( const Table & t );
bool dispatchReadB( const Table & t );

/*--------------------------------------------------------------------------*/
/*-------------------------------- MAIN ------------------------------------*/
/*--------------------------------------------------------------------------*/

int main( void )
{
 const bool hash = dispatchHashA() == dispatchHashB();
 Table a , b;
 dispatchFillA( a );
 dispatchFillB( b );
 const bool cross = dispatchReadB( a ) && dispatchReadA( b );
 const bool ok = hash && cross;
 std::cout << "hashes " << ( hash ? "equal" : "different" )
	   << ", tables of A read by B and of B by A: "
	   << ( cross ? "yes" : "no" ) << '\n'
	   << ( ok ? "PASSED" : "FAILED" ) << " simd-dispatch-units"
	   << std::endl;
 return( ok ? 0 : 1 );
 }

/*--------------------------------------------------------------------------*/
/*---------------------- End File dispatch_units.cpp -----------------------*/
/*--------------------------------------------------------------------------*/
