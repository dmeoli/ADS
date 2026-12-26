/*--------------------------------------------------------------------------*/
/*------------------ File engineered_parallel_stdpar.cpp -------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * The tests of engineered_parallel.h on the executor on the parallel
 * algorithms of the library, where ADS_WITH_STDPAR is defined; without it,
 * the unit is empty.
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

#if defined( ADS_WITH_STDPAR )

#define ADS_EP_FAMILY ADS_EP_STDPAR
#include "engineered_parallel.h"

/// the mark of the unit [see engineered_parallel.h]
const bool ADS::test::kUnitStdPar = true;

#endif

/*--------------------------------------------------------------------------*/
/*---------------- End File engineered_parallel_stdpar.cpp -----------------*/
/*--------------------------------------------------------------------------*/
