/*--------------------------------------------------------------------------*/
/*----------------- File engineered_parallel_taskflow.cpp ------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * The tests of engineered_parallel.h on the executor of Taskflow, where
 * ADS_WITH_TASKFLOW is defined; without it, the unit is empty.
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

#if defined( ADS_WITH_TASKFLOW )

#define ADS_EP_FAMILY ADS_EP_TASKFLOW
#include "engineered_parallel.h"

/// the mark of the unit [see engineered_parallel.h]
const bool ADS::test::kUnitTaskflow = true;

#endif

/*--------------------------------------------------------------------------*/
/*--------------- End File engineered_parallel_taskflow.cpp ----------------*/
/*--------------------------------------------------------------------------*/
