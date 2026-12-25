/*--------------------------------------------------------------------------*/
/*--------------------------- File SampleSort.h ----------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * The in-place super scalar samplesort, beyond the book: `sampleSort()` splits
 * the vector into up to 256 buckets by splitters drawn from a sample, in place
 * with \f$ O( k b ) \f$ extra items for \f$ k \f$ buckets and blocks of
 * \f$ b \f$ items (about 2 KiB), and sorts each bucket in the same way, those
 * of at most 64 items by insertion. It sorts by comparisons alone, so that it
 * takes any order, and it is not stable.
 *
 * - The splitters: a sample of \f$ \alpha k - 1 \f$ items, with
 *   \f$ \alpha = \max\{ 1 , \lfloor 0.2 \log_2 n \rfloor \} \f$, is drawn
 *   at random into the front of the part and sorted, and every
 *   \f$ \alpha \f$-th item of it is a splitter; the \f$ k - 1 \f$ splitters
 *   \f$ s_1 \leq \dots \leq s_{k-1} \f$, \f$ k \f$ a power of 2, are laid out
 *   as a complete binary search tree in an array \f$ t[ 1 .. k - 1 ] \f$, the
 *   children of \f$ t[ j ] \f$ in \f$ t[ 2 j ] \f$ and \f$ t[ 2 j + 1 ] \f$.
 *   An item \f$ x \f$ finds its bucket \f$ i = | \{ h : s_h \leq x \} | \f$ by
 *   \f$ \log_2 k \f$ steps \f$ j \leftarrow 2 j + [ t_j \leq x ] \f$ from
 *   \f$ j = 1 \f$, \f$ i = j - k \f$ at the end: an addition per step and no
 *   branch, so that no comparison is mispredicted, and 4 items go down the
 *   tree together, so that their loads overlap (the super scalar sample sort
 *   of Sanders and Winkel). The number of buckets aims at buckets of 16 items
 *   after the last level: \f$ k = 2^\ell \f$ with
 *   \f$ \ell = \lfloor \log_2( n / 16 ) \rfloor \f$ if at most 8, half of it
 *   (rounded up) if at most 16, so that two levels split alike, and 8
 *   otherwise. If the sample has equal splitters, they are kept once and each
 *   bucket \f$ i > 0 \f$ is split into the items equal to \f$ s_i \f$, which
 *   are done, and the others.
 * - The classification in place: the items are read in order, and each goes
 *   into a buffer of \f$ b \f$ items of its bucket; a full buffer is written
 *   back to the front of the part as a block, which never overtakes the
 *   reading since the items written and buffered are those read. Then the
 *   part is a sequence of blocks of one bucket each, followed by free room,
 *   and each bucket has its count.
 * - The permutation of the blocks: the area of bucket \f$ i \f$ is the blocks
 *   from the first boundary of a block at or after its start; for each
 *   bucket, its blocks not yet placed are read from the back of its area, and
 *   each goes to the next place of its own bucket, swapping out the block
 *   there if not yet placed, which then goes to its own bucket in turn, so
 *   that each block moves once (twice through the two blocks of room).
 * - The cleanup: each bucket gets, in the places of its range that no block of
 *   it covers, the items of its buffer and those of its last block that went
 *   past its end; the buckets are done in order, so that the places that a
 *   bucket frees at the start of the next one are taken by the latter. A
 *   bucket of at most 64 items is then sorted at once, while it is in the
 *   cache, by an insertion sort that first compares an item with the front and
 *   otherwise needs no test of the front.
 *
 * Each item is read and written about twice per level, and with
 * \f$ k = 256 \f$ there are about \f$ \lceil \log_{256}( n / 16 ) \rceil \f$
 * levels; the expected number of comparisons is \f$ n \log_2 n + O( n ) \f$,
 * of which none is a branch in the classification. The buckets differ from
 * \f$ n / k \f$ by a factor \f$ 1 + \epsilon \f$ with a probability that grows
 * with \f$ \alpha \f$; a bucket larger than half the part, which only an
 * unlucky sample gives, is sorted by `pdqSort()`, so that the worst case is
 * \f$ O( n \log n ) \f$.
 *
 * The contracts [see `Contract.h`]: the vector ends with the same items
 * sorted, an audit. The functions are defined in `SampleSort.tpp`.
 *
 * \see P. Sanders, S. Winkel, Super scalar sample sort, Proceedings of ESA
 *      2004, LNCS 3221, 784-796, 2004, doi:10.1007/978-3-540-30140-0_69
 * \see M. Axtmann, S. Witt, D. Ferizovic, P. Sanders, In-place parallel
 *      super scalar samplesort (IPSSSSo), Proceedings of ESA 2017, LIPIcs
 *      87, 9:1-9:14, 2017, doi:10.4230/LIPIcs.ESA.2017.9
 * \see M. Axtmann, S. Witt, D. Ferizovic, P. Sanders, Engineering in-place
 *      (shared-memory) sorting algorithms, ACM Transactions on Parallel
 *      Computing 9(1), 1-62, 2022, doi:10.1145/3505286
 * \see W. D. Frazer, A. C. McKellar, Samplesort: a sampling approach to
 *      minimal storage tree sorting, Journal of the ACM 17(3), 496-507,
 *      1970, doi:10.1145/321592.321600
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

#ifndef __ADS_SampleSort
 #define __ADS_SampleSort
/* self-identification: #endif constant */

/*--------------------------------------------------------------------------*/
/*------------------------------ INCLUDES ----------------------------------*/
/*--------------------------------------------------------------------------*/

#include "ADS/Contract.h"
#include "ADS/sort/EngineeredQuickSorts.h"
#include "ADS/sort/Sorted.h"

#include <algorithm>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <memory>
#include <utility>
#include <vector>

/*--------------------------------------------------------------------------*/
/*--------------------------- NAMESPACE ------------------------------------*/
/*--------------------------------------------------------------------------*/

namespace ADS
{
ADS_CONFIG_BEGIN

/// the in-place super scalar samplesort of \f$ A \f$ by `less`
///
/// In pseudocode (Sanders and Winkel, and Axtmann et al. for the work in
/// place, beyond the book):
/// \f[
/// \class{pseudocode}{\begin{array}{r@{\quad}l}
/// 1 & \textbf{procedure}\ \mathrm{sampleSort}( A , \mathit{lo} , \mathit{hi}
///     ) \cr
/// 2 & \quad \textbf{if}\ \mathit{hi} - \mathit{lo} \le 64\ \textbf{then}
///     \ \mathrm{insertionSort}( A , \mathit{lo} , \mathit{hi} );
///     \ \textbf{return} \cr
/// 3 & \quad \text{draw and sort a sample};\ t \gets \text{the tree of its }
///     k - 1 \text{ splitters} \cr
/// 4 & \quad \text{classify each item } x \text{ into a buffer of its bucket,}
///     \text{ by } j \gets 2 j + [ t_j \le x ] \text{ from } j = 1 \cr
/// 5 & \quad \text{flush each full buffer as a block to the front of } A[
///     \mathit{lo} .. \mathit{hi} - 1 ] \cr
/// 6 & \quad \text{permute the blocks into the areas of their buckets} \cr
/// 7 & \quad \text{move the buffers and the overflow into the gaps of the }
///     \text{buckets} \cr
/// 8 & \quad \textbf{foreach}\ \text{bucket } [ b , e ) \text{ not of items }
///     \text{equal to a splitter}\ \textbf{do} \cr
/// 9 & \qquad \textbf{if}\ e - b > ( \mathit{hi} - \mathit{lo} ) / 2
///     \ \textbf{then}\ \mathrm{pdqSort}( A , b , e )\ \textbf{else}
///     \ \mathrm{sampleSort}( A , b , e )
/// \end{array}}
/// \f]
/// \post \f$ A \f$ is sorted, with the same items (audit)
template< SortStore Store ,
	  class T = std::ranges::range_value_t< std::remove_cvref_t< Store > > ,
	  class C = std::less<> >
void sampleSort( Store && A , C less = C() );

/// `sampleSort()` above on a vector
template< class T , class C = std::less<> >
void sampleSort( std::vector< T > & A , C less = C() );

/*--------------------------------------------------------------------------*/
/*------------------------- THE SORTS OF A RANGE ---------------------------*/
/*--------------------------------------------------------------------------*/

/// `sampleSort()` on the range \f$ A \f$ [see `SortRange`], the other
/// arguments as for a vector: in place on the span of its items if \f$ A \f$
/// is contiguous, through a vector of its items otherwise, since the code of
/// the sort reads the items by their addresses
template< SortRange R , class... P >
 requires requires( std::vector< std::ranges::range_value_t< R > > & v ,
		    P &&... p )
{ sampleSort( v , std::forward< P >( p )... ); }
decltype( auto ) sampleSort( R && A , P &&... p )
{
 const auto f = [ & ]( auto & v ) -> decltype( auto ) {
  return( sampleSort( v , std::forward< P >( p )... ) );
  };
 return( detail::sortRange( A , f ) );
 }

/*--------------------------------------------------------------------------*/

ADS_CONFIG_END
}  // end( namespace ADS )

/*--------------------------------------------------------------------------*/
/*-------------------------- IMPLEMENTATION --------------------------------*/
/*--------------------------------------------------------------------------*/

#include "ADS/sort/impl/SampleSort.tpp"

/*--------------------------------------------------------------------------*/

#endif /* SampleSort.h included */

/*--------------------------------------------------------------------------*/
/*------------------------- End File SampleSort.h --------------------------*/
/*--------------------------------------------------------------------------*/
