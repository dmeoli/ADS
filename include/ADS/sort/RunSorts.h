/*--------------------------------------------------------------------------*/
/*---------------------------- File RunSorts.h -----------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * The natural merge sort that adapts to the runs of the input, beyond the
 * book [see `naturalMergeSort()` of `SequenceAlgorithms.h` for the plain
 * one], stable:
 *
 * - a run is a maximal non-decreasing stretch, or a strictly decreasing one
 *   that is reversed (strictly, so that the reversal keeps the sort stable); a
 *   run shorter than \f$ \mathit{minrun} = 24 \f$ items is extended to
 *   \f$ \mathit{minrun} \f$ items by a binary insertion sort, so that the
 *   merges start from runs long enough;
 * - `powerSort()` of Munro and Wild (the sort of Python from 3.11) gives each
 *   boundary between two runs a power, the first bit where the midpoints of
 *   the two runs, as fractions of \f$ n \f$, differ, and merges the runs on
 *   the stack while their power is larger than that of the new boundary: the
 *   merges then follow a nearly optimal tree of merges, at most
 *   \f$ n H + 2 n \f$ comparisons for \f$ H \f$ the entropy of the lengths of
 *   the runs, which is \f$ O( n ) \f$ on few runs and \f$ O( n \log n ) \f$
 *   always.
 *
 * A merge first skips the items of the left run already before the first item
 * of the right one, and those of the right run already after the last item of
 * the left one, both by galloping (an exponential search and then a binary
 * one), and rotates the two runs if the right one comes all before the left
 * one; it then merges with a buffer of the shorter run, from the front if it
 * is the left one and from the back otherwise, so that the buffer, made once,
 * holds half of the items, switching to galloping when one run wins 7 times in
 * a row, as McIlroy proposed, so that two interleaved runs merge in
 * \f$ O( n ) \f$ and two runs one after the other in \f$ O( \log n ) \f$
 * comparisons; as in Timsort, the 7 drops by one at each gallop that pays and
 * rises by two at each that does not. On the arithmetic types, two runs that
 * both come from runs extended to \f$ \mathit{minrun} \f$, i.e., from an input
 * in disorder whose merge no branch predictor guesses, merge with no branch on
 * the order (a conditional move and two increments); the runs of an input with
 * long runs keep the branches, which follow its patterns, and with the natural
 * order they do not gallop, whose steps cost more than the comparisons that it
 * saves.
 *
 * Besides its own use, `powerSort()` is the engine of `stableSort()` [see
 * `Sort.h`] for few runs and for the items that no faster route takes, and
 * it stays so also where Boost is found: `boost::sort::spinsort` is no
 * slower on the benchmark of the sorts, and a program that wants it calls it
 * directly.
 *
 * The contracts [see `Contract.h`]: the sort ends with the same items sorted,
 * an audit. The function is defined in `RunSorts.tpp`.
 *
 * \see T. Peters, listsort.txt, the documentation of the sort of CPython,
 *      2002
 * \see J. I. Munro, S. Wild, Nearly-optimal mergesorts: fast, practical
 *      sorting methods that optimally adapt to existing runs, Proceedings
 *      of ESA 2018, LIPIcs 112, article 63, 2018,
 *      doi:10.4230/LIPIcs.ESA.2018.63
 * \see P. M. McIlroy, Optimistic sorting and information theoretic
 *      complexity, Proceedings of the 4th ACM-SIAM Symposium on Discrete
 *      Algorithms (SODA), 467-474, 1993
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

#ifndef __ADS_RunSorts
 #define __ADS_RunSorts
/* self-identification: #endif constant */

/*--------------------------------------------------------------------------*/
/*------------------------------ INCLUDES ----------------------------------*/
/*--------------------------------------------------------------------------*/

#include "ADS/Contract.h"
#include "ADS/sort/Sorted.h"

#include <algorithm>
#include <cstddef>
#include <functional>
#include <iterator>
#include <type_traits>
#include <utility>
#include <vector>

/*--------------------------------------------------------------------------*/
/*--------------------------- NAMESPACE ------------------------------------*/
/*--------------------------------------------------------------------------*/

namespace ADS
{
ADS_CONFIG_BEGIN

/// Powersort; the number of runs found goes to `*runs`, if given
///
/// In pseudocode (Munro and Wild, beyond the book), the power of the boundary
/// between two adjacent runs \f$ [ s_1 , s_2 ) \f$ and \f$ [ s_2 , e_2 ) \f$
/// being the least \f$ p \f$ such that \f$ ( s_1 + s_2 ) / 2 n \f$ and
/// \f$ ( s_2 + e_2 ) / 2 n \f$ differ in their \f$ p \f$-th bit after the
/// point:
/// \f[
/// \class{pseudocode}{\begin{array}{r@{\quad}l}
/// 1 & \textbf{procedure}\ \mathrm{powerSort}( A , n ) \cr
/// 2 & \quad S \gets \text{an empty stack};\ [ s , e ) \gets \text{the first }
///     \text{run} \cr
/// 3 & \quad \textbf{while}\ e < n\ \textbf{do} \cr
/// 4 & \qquad [ e , e_2 ) \gets \text{the next run};\ p \gets \text{the }
///     \text{power of the boundary } e \cr
/// 5 & \qquad \textbf{while}\ S \ne \emptyset\ \textbf{and}\ \text{the power }
///     \text{of } \mathrm{top}( S ) > p\ \textbf{do} \cr
/// 6 & \qquad\quad [ s' , s ) \gets \mathrm{pop}( S );\ \text{merge } [ s' , s
///     ) \text{ and } [ s , e );\ s \gets s' \cr
/// 7 & \qquad \mathrm{push}( S , ( [ s , e ) , p ) );\ [ s , e ) \gets [ e ,
///     e_2 ) \cr
/// 8 & \quad \textbf{while}\ S \ne \emptyset\ \textbf{do}\ \text{merge }
///     \mathrm{pop}( S ) \text{ with } [ s , e )
/// \end{array}}
/// \f]
/// where a run is ascending, or strictly descending and reversed, and is
/// extended to \f$ \mathit{minrun} \f$ items by binary insertion if shorter.
/// The power is found with no fraction, on the doubled midpoints, one bit at
/// a time:
/// \f[
/// \class{pseudocode}{\begin{array}{r@{\quad}l}
/// 1 & \textbf{function}\ \mathrm{nodePower}( s_1 , s_2 , e_2 , n ) \cr
/// 2 & \quad l \gets s_1 + s_2;\ r \gets s_2 + e_2;\ k \gets 0 \cr
/// 3 & \quad \textbf{while}\ [ l \ge n ] = [ r \ge n ]\ \textbf{do}\quad
///     \triangleright\ \text{the same } ( k + 1 ) \text{-th bit} \cr
/// 4 & \qquad k \gets k + 1;\ \textbf{if}\ l \ge n\ \textbf{then}
///     \ l \gets l - n;\ r \gets r - n \cr
/// 5 & \qquad l \gets 2 l;\ r \gets 2 r \cr
/// 6 & \quad \textbf{return}\ k + 1
/// \end{array}}
/// \f]
/// \post \f$ A \f$ is sorted, with the same items (audit)
template< SortStore Store ,
	  class T = std::ranges::range_value_t< std::remove_cvref_t< Store > > ,
	  class C = std::less<> >
void powerSort( Store && A , C less = C() , std::size_t * runs = nullptr );

/// `powerSort()` above on a vector
template< class T , class C = std::less<> >
void powerSort( std::vector< T > & A , C less = C() ,
		std::size_t * runs = nullptr );

/*--------------------------------------------------------------------------*/
/*------------------------- THE SORTS OF A RANGE ---------------------------*/
/*--------------------------------------------------------------------------*/

/// `powerSort()` on the range \f$ A \f$ [see `SortRange`], the other arguments
/// as for a vector: in place on the span of its items if \f$ A \f$ is
/// contiguous, through a vector of its items otherwise, since the code of the
/// sort reads the items by their addresses
template< SortRange R , class... P >
 requires requires( std::vector< std::ranges::range_value_t< R > > & v ,
		    P &&... p )
{ powerSort( v , std::forward< P >( p )... ); }
decltype( auto ) powerSort( R && A , P &&... p )
{
 const auto f = [ & ]( auto & v ) -> decltype( auto ) {
  return( powerSort( v , std::forward< P >( p )... ) );
  };
 return( detail::sortRange( A , f ) );
 }

/*--------------------------------------------------------------------------*/

ADS_CONFIG_END
}  // end( namespace ADS )

/*--------------------------------------------------------------------------*/
/*-------------------------- IMPLEMENTATION --------------------------------*/
/*--------------------------------------------------------------------------*/

#include "ADS/sort/impl/RunSorts.tpp"

/*--------------------------------------------------------------------------*/

#endif /* RunSorts.h included */

/*--------------------------------------------------------------------------*/
/*-------------------------- End File RunSorts.h ---------------------------*/
/*--------------------------------------------------------------------------*/
