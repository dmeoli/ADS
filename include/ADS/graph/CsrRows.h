/*--------------------------------------------------------------------------*/
/*----------------------------- File CsrRows.h -----------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * The rows of a graph in compressed sparse rows (CSR) built from a list of
 * its arcs, the step that every static graph of the library in rows shares
 * (`ArrayGraph`, `StaticGraph`, `DynamicCsrGraph`) [see `ArrayGraph.h`,
 * `StaticGraph.h` and `DynamicCsrGraph.h`]: the counting sort by tail of
 * section 9.4 of the book, in one pass that counts the arcs of each tail and
 * one that writes each arc in the first free place of its row, then, where
 * the rows must be sorted by head, a sort of each row on its own.
 *
 * `scatterRows()` takes the arcs from a function that enumerates them, twice,
 * and the offsets \f$ \mathit{off}[ 0 .. n ] \f$ to fill: the first pass
 * counts the arcs of the tail \f$ u \f$ in \f$ \mathit{off}[ u + 1 ] \f$,
 * the prefix sums make \f$ \mathit{off}[ u ] \f$ the first place of the row
 * of \f$ u \f$, the second pass writes each arc at
 * \f$ \mathit{off}[ u ] \f$ and increments it, so that at the end
 * \f$ \mathit{off}[ u ] \f$ is the first place of the row of \f$ u + 1 \f$,
 * and the offsets shifted by one place are those of the rows. No array is
 * needed beyond the offsets and the arrays of the arcs, which the caller
 * allocates with no initialization, since every place is written once; the
 * arcs of a row keep the order of the enumeration. `sortRows()` then sorts
 * each row by a key of its arcs, stably, by insertion up to 16 arcs (the
 * rows of the sparse graphs, a few comparisons each); the longer rows, a
 * row already sorted costing one scan, by the two passes of counting sort
 * below when their arcs are at least a quarter of the largest key, as on the
 * graphs whose degrees follow a power law, and each by an indirect stable
 * sort otherwise. The order of the arcs of equal key, i.e., of the parallel
 * arcs, is that of the enumeration.
 *
 * Against the two passes of counting sort of the radix sort, by head and
 * then stably by tail, which give the rows sorted with no comparison, the
 * scatter writes each arc once instead of twice, and with the rows sorted
 * afterwards it touches three random places per arc (the count, the offset
 * and the place of the arc, the weight beside the head) instead of six
 * (the compressed sparse rows of the GAP benchmark suite of Beamer,
 * Asanović and Patterson, and the builder of the compressed rows of
 * Boost.Graph from unsorted edges, which does not sort the rows); the sort
 * of a row of \f$ d \le 16 \f$ arcs costs \f$ O( d^2 ) \f$ comparisons, on
 * memory that the scatter has just written. The longer rows, of \f$ L \f$
 * arcs in all, cost \f$ O( L + K ) \f$ by the counting sort, \f$ K \f$ the
 * largest key, which is used when \f$ 4 L \ge K + 1 \f$, and
 * \f$ O( L \log \Delta ) \f$ otherwise, \f$ \Delta \f$ the largest degree,
 * i.e., \f$ O( K \log \Delta ) \f$ at most; with the keys the heads, below
 * \f$ n \f$, the build takes \f$ O( n \log \Delta + a ) \f$ time, and
 * \f$ \Theta( n + a ) \f$ when the degrees are bounded or the long rows hold
 * at least \f$ n / 4 \f$ arcs.
 *
 * The contracts [see `Contract.h`]: the tails are below \f$ n \f$, and the
 * number of arcs fits the type of the offsets, a limit that the caller
 * checks before the first pass. The functions are defined in `CsrRows.tpp`.
 *
 * \see A. Montresor, Algoritmi e Strutture Dati, 2025, section 9.4,
 *      https://algoritmicamente.it/materiali/libro/capitoli/cap09.pdf
 * \see S. Beamer, K. Asanović, D. Patterson, The GAP benchmark suite,
 *      arXiv:1508.03619, 2015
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

#ifndef __ADS_CsrRows
 #define __ADS_CsrRows
/* self-identification: #endif constant */

/*--------------------------------------------------------------------------*/
/*------------------------------ INCLUDES ----------------------------------*/
/*--------------------------------------------------------------------------*/

#include "ADS/Contract.h"
#include "ADS/external/MappedFile.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <type_traits>
#include <utility>
#include <variant>
#include <vector>

/*--------------------------------------------------------------------------*/
/*--------------------------- NAMESPACE ------------------------------------*/
/*--------------------------------------------------------------------------*/

namespace ADS
{

/*--------------------------------------------------------------------------*/
/*------------------------------- FUNCTIONS --------------------------------*/
/*--------------------------------------------------------------------------*/

/// the offsets \f$ \mathit{off}[ 0 .. n ] \f$ of the rows of the arcs that
/// `arcs` enumerates, and each arc written in its row: `arcs( f )` calls
/// `f( u , x... )` for each arc, \f$ u \f$ its tail and \f$ x \f$ what the
/// caller wants written, in the same order at each call, and
/// `put( p , x... )` writes the arc at the place \f$ p \f$; the arcs of a
/// row keep the order of the enumeration
///
/// In pseudocode (the counting sort by tail of section 9.4, in place on the
/// offsets):
/// \f[
/// \class{pseudocode}{\begin{array}{r@{\quad}l}
/// 1 & \textbf{procedure}\ \mathrm{scatterRows}( n , \mathit{off} , A )
///     \cr
/// 2 & \quad \mathit{off}[ 0 .. n ] \gets 0;\ \textbf{foreach}\ ( u , x )
///     \in A\ \textbf{do}\ \mathit{off}[ u + 1 ] \gets \mathit{off}[ u + 1 ]
///     + 1 \cr
/// 3 & \quad \textbf{for}\ u \gets 1\ \textbf{to}\ n\ \textbf{do}
///     \ \mathit{off}[ u ] \gets \mathit{off}[ u ] + \mathit{off}[ u - 1 ]
///     \cr
/// 4 & \quad \textbf{foreach}\ ( u , x ) \in A\ \textbf{do}
///     \ \mathrm{put}( \mathit{off}[ u ] , x );\ \mathit{off}[ u ] \gets
///     \mathit{off}[ u ] + 1 \cr
/// 5 & \quad \textbf{for}\ u \gets n - 1\ \textbf{downto}\ 0\ \textbf{do}
///     \ \mathit{off}[ u + 1 ] \gets \mathit{off}[ u ];\quad
///     \mathit{off}[ 0 ] \gets 0
/// \end{array}}
/// \f]
/// \pre the tails are below \f$ n \f$, and the arcs fit the type `O`
template< class O , class Arcs , class Put >
ADS_LEVEL_TAG void scatterRows( std::size_t n , O * off , Arcs && arcs ,
				Put && put );

/// each row \f$ [ \mathit{off}[ u ] , \mathit{off}[ u + 1 ] ) \f$ of the
/// arcs \f$ a \f$ sorted by `key( a[ k ] )`, stably, the values \f$ v \f$
/// in the same places moved with them (none if `V` is `std::monostate`):
/// by insertion up to 16 arcs; the longer rows, \f$ L \f$ arcs in all,
/// by a counting sort on the keys and a stable one on the rows if
/// \f$ 4 L \f$ is at least the largest key plus one, each by an indirect
/// stable sort otherwise
/// \pre the offsets do not decrease, the keys are integers \f$ \ge 0 \f$
template< class O , class Key , class A , class V = std::monostate >
ADS_LEVEL_TAG void sortRows( std::size_t n , const O * off , Key && key ,
			     A * a ,
			     V * v = nullptr );

/*--------------------------------------------------------------------------*/

}  // end( namespace ADS )

/*--------------------------------------------------------------------------*/
/*-------------------------- IMPLEMENTATION --------------------------------*/
/*--------------------------------------------------------------------------*/

#include "ADS/graph/impl/CsrRows.tpp"

/*--------------------------------------------------------------------------*/

#endif /* CsrRows.h included */

/*--------------------------------------------------------------------------*/
/*--------------------------- End File CsrRows.h ---------------------------*/
/*--------------------------------------------------------------------------*/
