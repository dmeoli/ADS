/*--------------------------------------------------------------------------*/
/*--------------------------- File runtime_lib.h ---------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * The functions of the two shared libraries of the test of the state of the
 * runtime across the modules of a program [see runtime_modules.cpp]: each
 * library is runtime_lib.cpp, built with `RUNTIME_LIB_NAME` A or B, which
 * ends the names of its functions, and with the symbols that it does not
 * export hidden (`-fvisibility=hidden`, a DLL on Windows). The macro of the
 * exported functions, `RUNTIME_LIB_API`, is in `RuntimeLibExport.h`, which
 * the build writes.
 *
 * \author Donato Meoli \n
 *         Dipartimento di Informatica \n
 *         Università di Pisa \n
 *
 * \copyright &copy; by Donato Meoli
 */
/*--------------------------------------------------------------------------*/
/*----------------------------- DEFINITIONS --------------------------------*/
/*--------------------------------------------------------------------------*/

#ifndef __ADS_runtime_lib
 #define __ADS_runtime_lib
/* self-identification: #endif constant */

/*--------------------------------------------------------------------------*/
/*------------------------------ INCLUDES ----------------------------------*/
/*--------------------------------------------------------------------------*/

#include "ADS/parallel/ThreadPool.h"
#include "RuntimeLibExport.h"

#include <atomic>
#include <cstddef>

/*--------------------------------------------------------------------------*/
/*------------------------------ FUNCTIONS ---------------------------------*/
/*--------------------------------------------------------------------------*/

/// what a library tells of its nested calls [see `runtimeLibANest()`]
enum RuntimeLibNest : int {
 kNestOk = 0 ,          ///< the nested run refused, the nested bulk() made
 kNestSplit = 1 ,       ///< `isRunCaller()` not that of the caller
 kNestSkipped = 2 ,     ///< not tried: a split state would wait forever
 kNestNotRefused = 3 ,  ///< the nested run not refused
 kNestBulkShort = 4    ///< the nested bulk() did not make all its calls
 };

/// the state of the calls of `runtimeLibBProbe()`: the `isRunCaller()` of
/// the main program, the calls and those whose `isRunCaller()` differs
struct RuntimeLibProbeState
{
 bool ( *mainCaller )( void );
 std::atomic< int > calls{ 0 };
 std::atomic< int > split{ 0 };
 };

/// a call of the nested bulk(), with its state and its index
using RuntimeLibProbe = void ( * )( void * , std::size_t );

/// `ADS::isRunCaller()` in the library X; a nested run of the pool inside
/// the call that the caller makes, which must be refused, and a nested
/// bulk() whose calls call `probe( ctx , i )`, unless the library does not
/// see the call of the caller (`caller` is the `isRunCaller()` of the main
/// program); the wait of a group inside a task of that group, which must
/// be refused (0, 3 if it is not, 2 if not tried)
#define RUNTIME_LIB_DECLARE( X )                                              \
 RUNTIME_LIB_API bool runtimeLib##X##Caller( void );                          \
 RUNTIME_LIB_API int runtimeLib##X##Nest(                                     \
   ADS::ThreadPool & p, bool caller, RuntimeLibProbe probe, void * ctx );     \
 RUNTIME_LIB_API void runtimeLib##X##Probe( void * ctx, std::size_t i );      \
 RUNTIME_LIB_API int runtimeLib##X##GroupWait(                                \
   ADS::ThreadPool::task_group & g );

RUNTIME_LIB_DECLARE( A )
RUNTIME_LIB_DECLARE( B )

/*--------------------------------------------------------------------------*/

#endif /* runtime_lib.h included */

/*--------------------------------------------------------------------------*/
/*------------------------ End File runtime_lib.h --------------------------*/
/*--------------------------------------------------------------------------*/
