/*--------------------------------------------------------------------------*/
/*----------------- File engineered_parallel_stdexec2.cpp ------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * The tests of engineered_parallel.h on the executor on the senders of
 * stdexec, the second of its three slices [see ADS_EP_SLICES], where
 * ADS_WITH_STDEXEC is defined; without it, the unit is empty.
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

#if defined( ADS_WITH_STDEXEC )

#define ADS_EP_FAMILY ADS_EP_STDEXEC
#define ADS_EP_SLICE 1
#define ADS_EP_SLICES 3
#include "engineered_parallel.h"

/// the mark of the unit [see engineered_parallel.h]
const bool ADS::test::kUnitStdexec2 = true;

#endif

/*--------------------------------------------------------------------------*/
/*--------------- End File engineered_parallel_stdexec2.cpp ----------------*/
/*--------------------------------------------------------------------------*/
