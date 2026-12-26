/*--------------------------------------------------------------------------*/
/*------------------------ File highway_pedantic.cpp -----------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * The headers of Highway as system headers, a test of the compiler, not in
 * tests.txt: a program that includes the headers of ADS that include those
 * of Highway, compiled with -Wpedantic -Werror, must compile, since the
 * targets of ADS, its package of pkg-config and the makefiles give the
 * headers of Highway as system headers, out of the warnings (e.g., those
 * of -Wpedantic on the __int128 of hwy/base.h), whether Highway is found
 * or fetched and built with ADS. test/CMakeLists.txt and the makefile build
 * it, the headers of ADS themselves still under the warnings.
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

#include "ADS/Abi.h"
#include "ADS/Simd.h"
#include "ADS/SimdInline.h"
#include "ADS/Wide.h"
#include "ADS/memory/Prefetch.h"
#include "ADS/sort/VectorQuickSort.h"

/*--------------------------------------------------------------------------*/
/*--------------------------------- MAIN -----------------------------------*/
/*--------------------------------------------------------------------------*/

int main( void )
{
 return( 0 );
 }

/*--------------------------------------------------------------------------*/
/*--------------------- End File highway_pedantic.cpp ----------------------*/
/*--------------------------------------------------------------------------*/
