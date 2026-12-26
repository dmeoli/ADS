/*--------------------------------------------------------------------------*/
/*------------------ File engineered_parallel_kokkos.cpp -------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * The tests of engineered_parallel.h on the executor of Kokkos, where
 * ADS_WITH_KOKKOS is defined; without it, the unit is empty.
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

#if defined( ADS_WITH_KOKKOS )

#define ADS_EP_FAMILY ADS_EP_KOKKOS
#include "engineered_parallel.h"

/// the mark of the unit [see engineered_parallel.h]
const bool ADS::test::kUnitKokkos = true;

#endif

/*--------------------------------------------------------------------------*/
/*---------------- End File engineered_parallel_kokkos.cpp -----------------*/
/*--------------------------------------------------------------------------*/
