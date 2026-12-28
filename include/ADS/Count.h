/*--------------------------------------------------------------------------*/
/*------------------------------ File Count.h ------------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * The counter that counts nothing, `NoCount`, the policy of the counts of
 * an operation that asks for none: an empty type whose assignments and
 * increments are no operation, so that an algorithm or a structure written
 * once on its counters costs nothing for them by construction and not by
 * the inliner. The runs of the graphs take it in `NoCounts` [see
 * `Graph.h`], the hash tables of the book as the type of the count of
 * `probes()` [see `ChainedHashTable.h` and `KnuthHashing.h`], where it
 * also leaves the searches with no write (since 0.2.0).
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

#ifndef __ADS_Count
 #define __ADS_Count
/* self-identification: #endif constant */

/*--------------------------------------------------------------------------*/
/*-------------------------- NAMESPACE and USING ---------------------------*/
/*--------------------------------------------------------------------------*/

/// namespace for the Algorithms and Data Structures
namespace ADS
{

/*--------------------------------------------------------------------------*/
/*------------------------------- THE COUNTS -------------------------------*/
/*--------------------------------------------------------------------------*/

/// a counter that counts nothing: an empty type whose assignments and
/// increments are no operation
struct NoCount
{
 /// the assignment of a count, no operation
 constexpr NoCount & operator=( long long ) noexcept { return( *this ); }
 /// the increment, no operation
 constexpr NoCount & operator++( void ) noexcept { return( *this ); }
 /// the addition of a count, no operation
 constexpr NoCount & operator+=( long long ) noexcept { return( *this ); }
 };

/*--------------------------------------------------------------------------*/

}  // end( namespace ADS )

/*--------------------------------------------------------------------------*/

#endif /* Count.h included */

/*--------------------------------------------------------------------------*/
/*-------------------------- End File Count.h ------------------------------*/
/*--------------------------------------------------------------------------*/
