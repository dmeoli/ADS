/*--------------------------------------------------------------------------*/
/*-------------------- File engineered_parallel_tbb.cpp --------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * The tests of engineered_parallel.h on the executors of oneTBB, alone and
 * on the arenas of the program, where ADS_WITH_TBB is defined; without it,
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

#if defined( ADS_WITH_TBB )

#define ADS_EP_FAMILY ADS_EP_TBB
#include "engineered_parallel.h"

/// the mark of the unit [see engineered_parallel.h]
const bool ADS::test::kUnitTBB = true;

#endif

/*--------------------------------------------------------------------------*/
/*------------------ End File engineered_parallel_tbb.cpp ------------------*/
/*--------------------------------------------------------------------------*/
