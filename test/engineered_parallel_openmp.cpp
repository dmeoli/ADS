/*--------------------------------------------------------------------------*/
/*------------------ File engineered_parallel_openmp.cpp -------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * The tests of engineered_parallel.h on the executors of OpenMP, alone and
 * inside a region, where _OPENMP is defined; without it, the unit is empty.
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

#if defined( _OPENMP )

#define ADS_EP_FAMILY ADS_EP_OPENMP
#include "engineered_parallel.h"

/// the mark of the unit [see engineered_parallel.h]
const bool ADS::test::kUnitOpenMP = true;

#endif

/*--------------------------------------------------------------------------*/
/*---------------- End File engineered_parallel_openmp.cpp -----------------*/
/*--------------------------------------------------------------------------*/
