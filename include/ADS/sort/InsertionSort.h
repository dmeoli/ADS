/*--------------------------------------------------------------------------*/
/*-------------------------- File InsertionSort.h --------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * Insertion Sort (section 2.7.2), as one sorts a hand of cards: \f$ A[ i ] \f$
 * is inserted in the sorted prefix \f$ A[ 0 .. i - 1 ] \f$, the larger items
 * moving one place to the right. \f$ \Theta( n ) \f$ time on a sorted vector,
 * \f$ \Theta( n^2 ) \f$ on a reversed one and on average
 * (\f$ n ( n - 1 ) / 4 \f$ moves, one per inversion), \f$ O( 1 ) \f$ space,
 * stable; with its simple inner loop it is the fastest on few items, hence the
 * base case of the hybrid sorts.
 *
 * The contracts [see `Contract.h`]: \f$ \mathit{lo} \le \mathit{hi} \le n \f$,
 * and the range ends sorted with the same items, an audit. The functions are
 * defined in `InsertionSort.tpp`.
 *
 * \see A. Montresor, Algoritmi e Strutture Dati, 2025, section 2.7.2,
 *      https://algoritmicamente.it/materiali/libro/capitoli/cap02.pdf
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

#ifndef __ADS_InsertionSort
 #define __ADS_InsertionSort
/* self-identification: #endif constant */

/*--------------------------------------------------------------------------*/
/*------------------------------ INCLUDES ----------------------------------*/
/*--------------------------------------------------------------------------*/

#include "ADS/Contract.h"
#include "ADS/sort/Sorted.h"

#include <algorithm>
#include <cstddef>
#include <functional>
#include <utility>
#include <vector>

/*--------------------------------------------------------------------------*/
/*--------------------------- NAMESPACE ------------------------------------*/
/*--------------------------------------------------------------------------*/

namespace ADS
{

/// the insertion sort of \f$ A[ \mathit{lo} .. \mathit{hi} - 1 ] \f$
///
/// In pseudocode (section 2.7.2), \f$ A[ \mathit{lo} .. i - 1 ] \f$ sorted
/// before each insertion:
/// \f[
/// \class{pseudocode}{\begin{array}{r@{\quad}l}
/// 1 & \textbf{procedure}\ \mathrm{insertionSort}( A , \mathit{lo} ,
///     \mathit{hi} ) \cr
/// 2 & \quad \textbf{for}\ i \gets \mathit{lo} + 1\ \textbf{to}\ \mathit{hi} -
///     1\ \textbf{do}\quad \triangleright\ \text{insert } A[ i ] \cr
/// 3 & \qquad \mathit{temp} \gets A[ i ];\ j \gets i \cr
/// 4 & \qquad \textbf{while}\ j > \mathit{lo}\ \textbf{and}\ \mathit{temp} <
///     A[ j - 1 ]\ \textbf{do} \cr
/// 5 & \qquad\quad A[ j ] \gets A[ j - 1 ];\ j \gets j - 1\quad
///     \triangleright\ \text{a larger item one step right} \cr
/// 6 & \qquad A[ j ] \gets \mathit{temp}
/// \end{array}}
/// \f]
/// \pre \f$ \mathit{lo} \le \mathit{hi} \le n \f$
/// \post \f$ A[ \mathit{lo} .. \mathit{hi} - 1 ] \f$ is sorted, with the same
///       items (audit)
template< RankStore Store ,
	  class T = std::ranges::range_value_t< std::remove_cvref_t< Store > > ,
	  class C = std::less<> >
ADS_LEVEL_TAG void insertionSort( Store && A , std::size_t lo ,
				  std::size_t hi ,
				  C less = C() );

/// `insertionSort()` above on a vector
template< class T , class C = std::less<> >
void insertionSort( std::vector< T > & A , std::size_t lo , std::size_t hi ,
		    C less = C() );

/// the insertion sort with a sentinel: the first minimum goes to
/// \f$ A[ 0 ] \f$, with \f$ n - 1 \f$ comparisons and a rotation of the
/// items before it, so that the inner loop of each insertion needs no test on
/// the index, since it stops at \f$ A[ 0 ] \f$ at the latest; stable, as the
/// rotation keeps the order of the items before the minimum, where a swap
/// would carry \f$ A[ 0 ] \f$ past its equals (since 0.2.0)
///
/// In pseudocode (section 2.7.2, with a sentinel):
/// \f[
/// \class{pseudocode}{\begin{array}{r@{\quad}l}
/// 1 & \textbf{procedure}\ \mathrm{insertionSortSentinel}( A , n ) \cr
/// 2 & \quad \textbf{if}\ n < 2\ \textbf{then return} \cr
/// 3 & \quad m \gets \text{the first } \mathrm{argmin}( A , 0 , n - 1 );
///     \ A[ 0 .. m ] \gets ( A[ m ] , A[ 0 .. m - 1 ] )\quad \triangleright
///     \ \text{the sentinel, by a rotation} \cr
/// 4 & \quad \textbf{for}\ i \gets 2\ \textbf{to}\ n - 1\ \textbf{do} \cr
/// 5 & \qquad x \gets A[ i ];\ j \gets i \cr
/// 6 & \qquad \textbf{while}\ x < A[ j - 1 ]\ \textbf{do}\ A[ j ] \gets A[ j
///     - 1 ];\ j \gets j - 1\quad \triangleright\ \text{no test on } j \cr
/// 7 & \qquad A[ j ] \gets x
/// \end{array}}
/// \f]
/// \post \f$ A \f$ is sorted, with the same items (audit)
template< RankStore Store ,
	  class T = std::ranges::range_value_t< std::remove_cvref_t< Store > > ,
	  class C = std::less<> >
ADS_LEVEL_TAG void insertionSortSentinel( Store && A , C less = C() );

/// `insertionSortSentinel()` above on a vector
template< class T , class C = std::less<> >
void insertionSortSentinel( std::vector< T > & A , C less = C() );

/// \f$ A \f$ in increasing order by `less`, the insertion sort of the whole
/// vector
/// \f[
/// \class{pseudocode}{\begin{array}{r@{\quad}l}
/// 1 & \textbf{procedure}\ \mathrm{insertionSort}( A ) \cr
/// 2 & \quad \mathrm{insertionSort}( A , 0 , n )
/// \end{array}}
/// \f]
template< RankStore Store ,
	  class T = std::ranges::range_value_t< std::remove_cvref_t< Store > > ,
	  class C = std::less<> >
void insertionSort( Store && A , C less = C() );

/// `insertionSort()` above on a vector
template< class T , class C = std::less<> >
void insertionSort( std::vector< T > & A , C less = C() );

/*--------------------------------------------------------------------------*/
/*------------------------- THE SORTS OF A RANGE ---------------------------*/
/*--------------------------------------------------------------------------*/

/// `insertionSort()` on the range \f$ A \f$ [see `SortRange`], the other
/// arguments as for a vector, in place: on the span of its items if \f$ A \f$
/// is contiguous, on its view otherwise, since the sort reads the items by
/// their ranks only
template< SortRange R , class... P >
 requires requires( std::vector< std::ranges::range_value_t< R > > & v ,
		    P &&... p )
{
  insertionSort( v , std::forward< P >( p )... );
  }
decltype( auto ) insertionSort( R && A , P &&... p )
{
 const auto f = [ & ]( auto & v ) -> decltype( auto ) {
  return( insertionSort( v , std::forward< P >( p )... ) );
  };
 return( detail::sortRange( A , f , f ) );
 }

/// `insertionSortSentinel()` on the range \f$ A \f$ [see `SortRange`], the
/// other arguments as for a vector, in place: on the span of its items if \f$
/// A \f$ is contiguous, on its view otherwise, since the sort reads the items
/// by their ranks only
template< SortRange R , class... P >
 requires requires( std::vector< std::ranges::range_value_t< R > > & v ,
		    P &&... p )
{
  insertionSortSentinel( v , std::forward< P >( p )... );
  }
decltype( auto ) insertionSortSentinel( R && A , P &&... p )
{
 const auto f = [ & ]( auto & v ) -> decltype( auto ) {
  return( insertionSortSentinel( v , std::forward< P >( p )... ) );
  };
 return( detail::sortRange( A , f , f ) );
 }

/*--------------------------------------------------------------------------*/

}  // end( namespace ADS )

/*--------------------------------------------------------------------------*/
/*-------------------------- IMPLEMENTATION --------------------------------*/
/*--------------------------------------------------------------------------*/

#include "ADS/sort/impl/InsertionSort.tpp"

/*--------------------------------------------------------------------------*/

#endif /* InsertionSort.h included */

/*--------------------------------------------------------------------------*/
/*------------------------ End File InsertionSort.h ------------------------*/
/*--------------------------------------------------------------------------*/
