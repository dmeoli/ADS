/*--------------------------------------------------------------------------*/
/*---------------------------- File Stopwatch.h ----------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * The stopwatch of a computation, beyond the book: started when it is
 * made, or again by `restart()`, it gives the time passed since, by
 * `elapsed()` as a duration of `std::chrono` and by `seconds()` as a
 * number. It reads `std::chrono::steady_clock`, which never goes back
 * (a change of the time of the system does not move it), so that a time
 * measured is never negative; it measures the time of the wall, the time
 * of the processors spent by the threads included, e.g., the limit of
 * time of a search or the time of a phase that a program reports.
 *
 * The contracts [see `Contract.h`]: there is none to state, the clock
 * being monotone by the standard.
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

#ifndef __ADS_Stopwatch
 #define __ADS_Stopwatch
/* self-identification: #endif constant */

/*--------------------------------------------------------------------------*/
/*------------------------------ INCLUDES ----------------------------------*/
/*--------------------------------------------------------------------------*/

#include <chrono>

/*--------------------------------------------------------------------------*/
/*--------------------------- NAMESPACE ------------------------------------*/
/*--------------------------------------------------------------------------*/

namespace ADS
{

/*--------------------------------------------------------------------------*/
/*--------------------------- CLASS Stopwatch ------------------------------*/
/*--------------------------------------------------------------------------*/

/// a stopwatch on the steady clock, started when it is made
class Stopwatch
{

/*--------------------------------------------------------------------------*/
 public:
 using Clock = std::chrono::steady_clock;  ///< the clock read
 using Duration = Clock::duration;          ///< a time measured

 /// the stopwatch, started
 Stopwatch( void ) : f_start( Clock::now() ) { }

 /// started again, from now
 void restart( void ) { f_start = Clock::now(); }

 /// the time passed since the start
 [[nodiscard]] Duration elapsed( void ) const {
  return( Clock::now() - f_start );
  }

 /// the seconds passed since the start
 [[nodiscard]] double seconds( void ) const {
  return( std::chrono::duration< double >( elapsed() ).count() );
  }

/*--------------------------------------------------------------------------*/
 private:
 Clock::time_point f_start;  ///< the start

 };  // end( class Stopwatch )

/*--------------------------------------------------------------------------*/

}  // end( namespace ADS )

/*--------------------------------------------------------------------------*/

#endif /* Stopwatch.h included */

/*--------------------------------------------------------------------------*/
/*-------------------------- End File Stopwatch.h --------------------------*/
/*--------------------------------------------------------------------------*/
