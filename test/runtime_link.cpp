/*--------------------------------------------------------------------------*/
/*------------------------- File runtime_link.cpp --------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * A unit with the state of the runtime in the headers (`ADS_SHARED_RUNTIME`
 * 0) that calls a function of the library A of runtime_lib.cpp, built on
 * `ADS::runtime`, which takes a `ThreadPool`: its link must fail, since the
 * two modes give two distinct classes [see `Runtime.h`], and a program
 * never runs on two copies of the state of the threads.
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

#include "runtime_lib.h"

/*--------------------------------------------------------------------------*/
/*-------------------------------- MAIN ------------------------------------*/
/*--------------------------------------------------------------------------*/

int main( void )
{
 ADS::ThreadPool pool( 2 );
 return( runtimeLibANest( pool , false , nullptr , nullptr ) );
 }

/*--------------------------------------------------------------------------*/
/*----------------------- End File runtime_link.cpp ------------------------*/
/*--------------------------------------------------------------------------*/
