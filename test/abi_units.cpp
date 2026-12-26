/*--------------------------------------------------------------------------*/
/*--------------------------- File abi_units.cpp ---------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * The test of the configurations of the layouts [see `Abi.h`], beyond the
 * book: one program linked from this file and from two units of
 * `abi_unit.cpp` built with different flags, the unit A with the broadword
 * matching of the hash tables and without the compare-and-swap of 16 bytes
 * (`-DADS_FLAT_SIMD=0 -DADS_FLAT_CAS16=0`), the unit B with the defaults of
 * the target and, where the compiler has them, `-mcx16` or
 * `-march=x86-64-v3`. The tables of each unit must hold what it put in
 * them; `FlatHashTable`, `DenseHashMap` and `FastHash` must have the same
 * names in both units, and the tables filled by one must be read by the
 * code of the other, in both directions, since their layout is the same
 * with and without the vectors; and the names of the `ConcurrentFlatTable`
 * must differ exactly when the compare-and-swap of 16 bytes does.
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

#include "ADS/dictionary/DenseHashMap.h"
#include "ADS/dictionary/FlatHashTable.h"

#include <cstdint>
#include <iostream>
#include <string>

/*--------------------------------------------------------------------------*/
/*------------------------------ FUNCTIONS ---------------------------------*/
/*--------------------------------------------------------------------------*/

/// the tables of the test, filled by one unit and read by the other
using Flat = ADS::FlatHashTable< std::uint64_t , std::uint64_t >;
using Dense = ADS::DenseHashMap< std::uint64_t , std::uint64_t >;

void abiFillA( Flat & flat , Dense & dense );
void abiFillB( Flat & flat , Dense & dense );
bool abiReadA( const Flat & flat , const Dense & dense );
bool abiReadB( const Flat & flat , const Dense & dense );
bool abiWorkA( void );
bool abiWorkB( void );
int abiNamesA( std::string & shared , std::string & plain );
int abiNamesB( std::string & shared , std::string & plain );

/*--------------------------------------------------------------------------*/
/*-------------------------------- MAIN ------------------------------------*/
/*--------------------------------------------------------------------------*/

int main( void )
{
 std::string sharedA , sharedB , plainA , plainB;
 const int casA = abiNamesA( sharedA , plainA );
 const int casB = abiNamesB( sharedB , plainB );
 const bool work = abiWorkA() && abiWorkB();
 Flat fa , fb;
 Dense da , db;
 abiFillA( fa , da );
 abiFillB( fb , db );
 const bool cross = abiReadB( fa , da ) && abiReadA( fb , db );
 const bool names =
   ( plainA == plainB ) && ( ( casA != casB ) == ( sharedA != sharedB ) );
 std::cout << "CAS of 16 bytes: unit A " << casA << ", unit B " << casB
	   << "\nConcurrentFlatTable: " << sharedA << " | " << sharedB
	   << "\nFlatHashTable, DenseHashMap, FastHash "
	   << ( plainA == plainB ? "shared" : "distinct" ) << ": " << plainA
	   << "\ntables of A read by B and of B by A: "
	   << ( cross ? "yes" : "no" ) << std::endl;
 const bool ok = work && cross && names;
 std::cout << ( ok ? "PASSED" : "FAILED" ) << " abi-units" << std::endl;
 return( ok ? 0 : 1 );
 }

/*--------------------------------------------------------------------------*/
/*------------------------- End File abi_units.cpp -------------------------*/
/*--------------------------------------------------------------------------*/
