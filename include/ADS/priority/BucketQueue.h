/*--------------------------------------------------------------------------*/
/*--------------------------- File BucketQueue.h ---------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * A priority queue for small nonnegative integer keys, beyond the book: a
 * two-level bucket queue, whose outer level is a window of layers indexed
 * by the first key \f$ f \f$ and whose inner one, for each \f$ f \f$, a set
 * of LIFO lists, one per second key \f$ g \f$. `top()` is an item of least
 * \f$ f \f$ and, among those, of largest \f$ g \f$, the last one pushed (the
 * order that A* wants: least \f$ f \f$, ties broken toward the deeper
 * nodes). The least \f$ f \f$ is found by a bitmap of the layers with items,
 * a find-first-set from a bound that only moves forward between two pushes
 * of a smaller \f$ f \f$, so that the outer level costs \f$ O( 1 ) \f$
 * amortized per operation when the keys are bounded, against the
 * \f$ O( \log n ) \f$ of a heap: the queue of Dial for the shortest paths
 * with integer weights, nested as in the search code of Burns et al.
 *
 * The layers are those of a window of \f$ M = 2^k \f$ first keys (since
 * 0.2.0), \f$ M = 2^{12} \f$ by default or set by the constructor that takes
 * a `BucketWindow`: the keys \f$ f \f$ with \f$ \lfloor f / M \rfloor = b
 * \f$, \f$ b \f$ the block of the window, the key \f$ f \f$ in the layer
 * \f$ f \bmod M \f$. An item of a larger block goes to the overflow, of two
 * levels. The blocks of the superblock of the window, \f$ \lfloor b / M
 * \rfloor \f$, have a list each, in the order of the pushes, with a bit per
 * list in use; the larger superblocks are in a radix heap [see
 * `RadixHeap.h`], whose bucket \f$ r \f$ holds the items whose superblock
 * differs from that of the window first in the bit \f$ r - 1 \f$, in the
 * order of their pushes, with the least superblock of each bucket. When the
 * window empties, it moves to the first block with a list in use, whose
 * items go to the window; if there is none, the superblock moves first to
 * the least one of the first bucket in use, whose items go, in their order,
 * to the window, to the lists of their blocks or to the buckets below, the
 * other buckets staying valid for the new superblock. An item thus moves at
 * most \f$ 64 - 2 k \f$ times in the radix heap, and twice when its key is
 * in the superblock of the window, \f$ M^2 \f$ keys; the items of one key
 * keep the order of their pushes, so that the order of `pop()` is the one
 * above. A push of a block below the window moves the window down to it,
 * the items of the window and those of the overflow pushed again to the
 * overflow in their order, in \f$ O( n + M ) \f$ time: with the keys of A*
 * on a consistent heuristic, never below the least \f$ f \f$, the window
 * only moves up. The memory of the outer level is that of the \f$ M \f$
 * layers, of up to \f$ M \f$ lists and of the \f$ n \f$ items, whatever
 * the largest \f$ f \f$, where a vector of the layers would hold one per
 * first key up to the largest.
 *
 * The order among the items of one \f$ f \f$ is a policy, the third
 * parameter: `LargestSecondKey`, the default, is the one above, while
 * `LeastSecondKey` gives the item of least \f$ g \f$ first, and among those
 * the last pushed, i.e., the lexicographic order of the pairs
 * \f$ ( f , g ) \f$, the keys \f$ ( k_1 , k_2 ) \f$ of LPA* and D* Lite.
 * The two are mirror images: with the least \f$ g \f$ first the bound of
 * the dense lists is scanned forward instead of backward, the runs are
 * kept by decreasing \f$ g \f$, so that their last one is still the least,
 * and a layer gives its dense lists, all of \f$ g < D \f$ while it has
 * runs, before its runs. The default compiles to the same code as before
 * the policy existed.
 *
 * A layer (the items of one \f$ f \f$) keeps the heads of its lists in two
 * ways. The lists of \f$ g < D \f$ (\f$ D = 256 \f$) are dense: an array
 * indexed by \f$ g \f$, the first \f$ S = 4 \f$ heads in the layer itself and
 * the others in a vector, whose largest \f$ g \f$ with items is found from
 * a bound that only moves down between two pushes of a larger \f$ g \f$, by
 * a bitmap of the lists with items below \f$ D \f$ in the layer (since
 * 0.2.0) and by a scan backward above it. The lists of \f$ g \ge D \f$ are
 * sparse while they are at most \f$ R = 64 \f$: a vector of runs
 * \f$ ( g , h ) \f$, sorted by increasing \f$ g \f$, whose last run is the
 * top of the layer. A push of
 * any \f$ g \ge D \f$, new or not, into a layer of \f$ R \f$ runs turns it
 * dense on all its \f$ g \f$, moving the heads of the runs, not the items,
 * into the vector, and the layer stays dense until it empties, when it frees
 * its vector and is sparse again; the vectors of runs are kept, empty, for
 * the next layer that needs one. A layer filled with \f$ m \f$ items and
 * then emptied costs \f$ O( m + D ) \f$ if no push of a \f$ g \ge D \f$
 * meets \f$ R \f$ runs, and \f$ O( m + G_f ) \f$ otherwise, \f$ G_f \f$ the
 * largest \f$ g \f$ of the layer \f$ f \f$, paid by more than \f$ R \f$
 * pushes, where a dense array alone would cost \f$ \Theta( G_f ) \f$ at each
 * filling, even of one item; with the pushes and the pops interleaved, each
 * push that raises the bound of the scan may cost up to \f$ D \f$ (or
 * \f$ G_f \f$) steps of the scan at a later pop. The argument and the memory,
 * \f$ O( n + M + \sum_f H_f + R L ) \f$ words, are in the theory of the area
 * (see \ref theory_priority_monotone).
 *
 * The items lie in cells, each with the index of the next cell of its
 * list, and the cells freed by `pop()` form a list of their own that
 * `push()` takes from first, so that a push or a pop costs no call to the
 * allocator once the cells have grown to the largest size of the queue.
 * The cells are kept in blocks of \f$ 2^{16} \f$, the first of which grows
 * as a vector up to that size and the others are allocated whole, so that
 * a full block never moves: past the first block a growth copies no cell
 * and holds no second copy of the cells, which a vector that doubles would
 * hold while it copies them (up to three times the cells at once), at the
 * price of a load of the address of the block at each access to a cell.
 * There is no decrease-key: as in the lazy deletion of A*, an item whose key
 * improves is pushed again, and the caller skips the stale copies when they
 * come out.
 *
 * The cells and the second keys of the dense lists are numbered by 32 bits:
 * a push that would hold more than \f$ 2^{32} - 1 \f$ items at once, give
 * a dense layer a second key past \f$ 2^{32} - 2 \f$, or put one past
 * \f$ 2^{32} - 2 \f$ in the overflow, which may bring it to a dense layer,
 * throws `std::length_error` and leaves the items of the queue as they
 * were.
 *
 * `extract( theta , out )` moves to `out` the items of first key at most
 * \f$ \theta \f$, in the order of `pop()`, as the bulk-synchronous searches
 * take a band of the least \f$ f \f$ at once.
 *
 * The queue tells its changes through the subject policy `Policy` [see
 * `Modification.h`], `NoObservers` by default, with which every operation
 * compiles to the code of the plain queue: `Inserted` by `push()`, after
 * it, and `Erased` by `pop()`, `popEntry()` and `extract()`, after the
 * removal, both with the item as the handle, \f$ f \f$ as the key and
 * \f$ g \f$ as the value; `Cleared` after `clear()`, and `Rebuilt` at the
 * end of a mute. The same item may be in the queue several times (the
 * stale copies above), and a batch coalesces its events by its keys as
 * well [see `RadixHeap.h`].
 *
 * The contracts [see `Contract.h`]: the keys are nonnegative, and `top()`,
 * `topF()`, `topG()` and `pop()` need a queue that is not empty; the
 * invariant is that the counts of the layers add up to `size()`, and that the
 * runs of the layer changed are at most \f$ R \f$, of \f$ g \ge D \f$,
 * increasing (decreasing with `LeastSecondKey`) and with items, and none in
 * a dense layer. The operations are
 * defined in `BucketQueue.tpp`.
 *
 * \see R. B. Dial, Algorithm 360: shortest-path forest with topological
 *      ordering, Communications of the ACM 12(11), 632-633, 1969,
 *      doi:10.1145/363269.363610
 * \see E. Burns, M. Hatem, M. J. Leighton, W. Ruml, Implementing fast
 *      heuristic search code, Proceedings of the 5th Symposium on
 *      Combinatorial Search (SoCS), 25-32, 2012,
 *      doi:10.1609/socs.v3i1.18245
 * \see S. Koenig, M. Likhachev, D. Furcy, Lifelong Planning A*,
 *      Artificial Intelligence 155(1-2), 93-146, 2004,
 *      doi:10.1016/j.artint.2003.12.001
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

#ifndef __ADS_BucketQueue
 #define __ADS_BucketQueue
/* self-identification: #endif constant */

/*--------------------------------------------------------------------------*/
/*------------------------------ INCLUDES ----------------------------------*/
/*--------------------------------------------------------------------------*/

#include "ADS/Contract.h"
#include "ADS/Modification.h"
#include "ADS/Portable.h"
#include "ADS/memory/Prefetch.h"
#include "ADS/priority/KeyShift.h"

#include <algorithm>
#include <array>
#include <bit>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <iterator>
#include <memory>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <vector>

/*--------------------------------------------------------------------------*/
/*--------------------------- NAMESPACE ------------------------------------*/
/*--------------------------------------------------------------------------*/

namespace ADS
{

/*--------------------------------------------------------------------------*/
/*------------------------ THE POLICIES OF THE TIES ------------------------*/
/*--------------------------------------------------------------------------*/

/// the order of `BucketQueue` among the items of one \f$ f \f$: the largest
/// \f$ g \f$ first (A*, toward the deeper nodes), the default
struct LargestSecondKey
{
 static constexpr bool least = false;  ///< not the least g first
 };

/// the order of `BucketQueue` among the items of one \f$ f \f$: the least
/// \f$ g \f$ first, i.e., the lexicographic order of the pairs
/// \f$ ( f , g ) \f$ (the keys of LPA*)
struct LeastSecondKey
{
 static constexpr bool least = true;  ///< the least g first
 };

/// a policy of the ties of `BucketQueue`: whether the least \f$ g \f$ comes
/// first
template< class P >
concept BucketTie = requires {
 { P::least } -> std::convertible_to< bool >;
 };

/// the width of the window of the first keys of a `BucketQueue`, rounded
/// up to a power of 2 of at least 64 (since 0.2.0)
struct BucketWindow
{
 std::size_t width = std::size_t( 1 ) << 12;  ///< the first keys
 };

/*--------------------------------------------------------------------------*/
/*-------------------------- CLASS BucketQueue -----------------------------*/
/*--------------------------------------------------------------------------*/

/// a two-level bucket queue: least \f$ f \f$ first, then largest (or, by
/// the policy `Tie`, least) \f$ g \f$, then LIFO; the first keys shifted
/// all together by `Sh` [see `KeyShift.h`]
template< class T , std::integral K = int , BucketTie Tie = LargestSecondKey ,
	  class Policy = NoObservers , class Sh = NoShift >
class BucketQueue
    : public mod::Observed< BucketQueue< T , K , Tie , Policy , Sh > >
{

/*--------------------------------------------------------------------------*/
 using Off = detail::KeyOffset< Sh , K >;  ///< the offset of the first keys

 public:
 using Item = T;    ///< the type of the items
 using Key = K;     ///< the type of the keys
 using Ties = Tie;  ///< the order among the items of one f

 /// whether the first keys can be shifted all together [see `shift_all()`]
 static constexpr bool shifts = Off::on;

 /// the type of the offset of the first keys (an empty type without a
 /// shift)
 using Offset = typename Off::type;

 /// the events: an item inserted or erased with its keys \f$ f \f$ and
 /// \f$ g \f$, the queue emptied or rebuilt, and, when the first keys
 /// shift, every \f$ f \f$ moved by \f$ \delta \f$
 using modifications = std::conditional_t<
   shifts ,
   mod::list< mod::Inserted< T , K , K > , mod::Erased< T , K , K > ,
	      mod::Cleared ,
	      mod::Rebuilt , mod::Shifted< mod::Key , K > > ,
   mod::list< mod::Inserted< T , K , K > , mod::Erased< T , K , K > ,
	      mod::Cleared ,
	      mod::Rebuilt > >;
 /// the subject
 using Subject = typename Policy::template bind< modifications , BucketQueue >;

 /// the empty queue, its window of \f$ 2^{12} \f$ first keys
 BucketQueue( void ) = default;

 /// the empty queue, its window of \f$ w \f$ first keys, rounded up to a
 /// power of 2 of at least 64 (since 0.2.0)
 /// \pre \f$ w \le 2^{30} \f$
 ADS_LEVEL_TAG explicit BucketQueue( BucketWindow w );

 /// the empty queue, the static observers `o...`
 template< class... O >
  requires( ( sizeof...( O ) > 0 ) &&
	    ( ! std::is_base_of_v< BucketQueue , O > && ... ) )
 explicit BucketQueue( O &... o ) : f_sub( o... ) { }

 /// pushes \f$ x \f$ with the keys \f$ f \f$ and \f$ g \f$
 ///
 /// In pseudocode (the bucket queue of Dial nested as in Burns et al.,
 /// beyond the book), \f$ \ell \f$ the layer of \f$ f \f$ and \f$ v \f$ its
 /// runs:
 /// \f[
 /// \class{pseudocode}{\begin{array}{r@{\quad}l}
 /// 1 & \textbf{procedure}\ \mathrm{push}( x , f , g ) \cr
 /// 2 & \quad \textbf{if}\ f \text{ is in a block above the window}
 ///     \ \textbf{then}\ \text{put } ( x , f , g ) \text{ in the}
 ///     \text{ overflow};\ \textbf{return}\quad \triangleright
 ///     \ \text{below it, the window moved down first} \cr
 /// 3 & \quad \ell \gets \text{the layer of } f \text{ in the window} \cr
 /// 4 & \quad \textbf{if}\ g \ge D\ \textbf{and}\ \ell \text{ is sparse}
 ///     \ \textbf{and}\ |v| = R\ \textbf{then}\quad \triangleright\ \text{to}
 ///     \text{ dense} \cr
 /// 5 & \qquad \textbf{foreach}\ ( g' , h ) \in v\ \textbf{do}
 ///     \ \ell.\mathit{head}[ g' ] \gets h \cr
 /// 6 & \qquad v \gets \emptyset;\ \ell.\mathit{topG} \gets \text{the }
 ///     \text{largest } g' \cr
 /// 7 & \quad \textbf{if}\ g < D\ \textbf{or}\ \ell \text{ is dense}
 ///     \ \textbf{then} \cr
 /// 8 & \qquad \text{prepend } x \text{ to the list of }
 ///     \ell.\mathit{head}[ g ];\ \ell.\mathit{topG} \gets \max\{
 ///     \ell.\mathit{topG} , g \} \cr
 /// 9 & \quad \textbf{else if}\ v = \emptyset\ \textbf{or}\ g > \text{the }
 ///     \text{last } g' \text{ of } v\ \textbf{then}\ \text{append the run }
 ///     ( g , ( x ) ) \text{ to } v \cr
 /// 10 & \quad \textbf{else}\ \text{find the run of } g \text{ in } v
 ///     \text{ by binary search, or insert it;}\ \text{prepend } x
 ///     \text{ to it} \cr
 /// 11 & \quad \ell.\mathit{count} \gets \ell.\mathit{count} + 1;
 ///     \ \mathit{minF} \gets \min\{ \mathit{minF} , f \}
 /// \end{array}}
 /// \f]
 /// With `LeastSecondKey` the runs are kept by decreasing \f$ g \f$ (line 9
 /// appends a run of a \f$ g \f$ less than the last), and line 8 lowers
 /// \f$ \ell.\mathit{topG} \f$ to \f$ g \f$ instead of raising it.
 /// \pre \f$ f \ge 0 \f$ and \f$ g \ge 0 \f$
 ADS_LEVEL_TAG void push( const T & x , K f , K g );

 /// an item of least \f$ f \f$ and, among those, of largest \f$ g \f$ (of
 /// least \f$ g \f$ with `LeastSecondKey`), the last pushed
 ///
 /// In pseudocode, the two scans moving only forward in \f$ f \f$ and
 /// backward in \f$ g \f$ between two pushes, both by the bits of the
 /// layers and of the dense lists with items:
 /// \f[
 /// \class{pseudocode}{\begin{array}{r@{\quad}l}
 /// 1 & \textbf{function}\ \mathrm{top}() \cr
 /// 2 & \quad \textbf{if}\ \text{the window is empty}\ \textbf{then}
 ///     \ \text{move it to the least block of the overflow} \cr
 /// 3 & \quad \mathit{minF} \gets \text{the first layer in use from }
 ///     \mathit{minF}\text{, by the bits} \cr
 /// 4 & \quad \ell \gets \text{the layer of } \mathit{minF} \cr
 /// 5 & \quad \textbf{if}\ \ell \text{ has runs}\ \textbf{then return}
 ///     \ \text{the head of its last run} \cr
 /// 6 & \quad \ell.\mathit{topG} \gets \text{the last list in use up to }
 ///     \ell.\mathit{topG}\text{, by the bits below } D \cr
 /// 7 & \quad \textbf{return}\ \text{the item of } \ell.\mathit{head}[
 ///     \ell.\mathit{topG} ]
 /// \end{array}}
 /// \f]
 /// With `LeastSecondKey`, line 6 moves \f$ \ell.\mathit{topG} \f$
 /// forward, up to the dense lists' end, and the runs are looked at, line 5,
 /// only if no dense list has items.
 /// \pre the queue is not empty
 [[nodiscard]] const T & top( void );

 /// the \f$ f \f$ of `top()`, i.e., the least \f$ f \f$ in the queue
 /// \pre the queue is not empty
 [[nodiscard]] K topF( void );

 /// the \f$ g \f$ of `top()`, i.e., the largest (by `LeastSecondKey`, the
 /// least) \f$ g \f$ of the least \f$ f \f$
 /// \pre the queue is not empty
 [[nodiscard]] K topG( void );

 /// removes `top()` and returns it
 ///
 /// In pseudocode, \f$ \ell \f$ the layer of `top()` found as there:
 /// \f[
 /// \class{pseudocode}{\begin{array}{r@{\quad}l}
 /// 1 & \textbf{function}\ \mathrm{pop}() \cr
 /// 2 & \quad \ell \gets \text{the layer of } \mathrm{top}() \cr
 /// 3 & \quad \textbf{if}\ \ell \text{ has runs}\ \textbf{then} \cr
 /// 4 & \qquad x \gets \text{the item unlinked from the head of the last run}
 ///     \cr
 /// 5 & \qquad \textbf{if}\ \text{its list is empty}\ \textbf{then}
 ///     \ \text{drop the run, and spare the vector if no run is left} \cr
 /// 6 & \quad \textbf{else}\ x \gets \text{the item unlinked from }
 ///     \ell.\mathit{head}[ \ell.\mathit{topG} ] \cr
 /// 7 & \quad \text{its cell to the list of the free cells};
 ///     \ \ell.\mathit{count} \gets \ell.\mathit{count} - 1 \cr
 /// 8 & \quad \textbf{if}\ \ell.\mathit{count} = 0\ \textbf{then}
 ///     \ \text{free the dense heads of } g \ge S;\ \ell.\mathit{topG} \gets 0
 ///     \cr
 /// 9 & \quad \textbf{return}\ x
 /// \end{array}}
 /// \f]
 /// \pre the queue is not empty
 T pop( void );

 /// an item with its keys
 struct Entry
 {
  T item;  ///< the item
  K f ,     ///< its first key
    g;     ///< its second key
  };

 /// removes `top()` and returns it with its keys \f$ f \f$ and \f$ g \f$,
 /// finding the top once instead of three times through `topF()`, `topG()`
 /// and `pop()`
 /// \pre the queue is not empty
 Entry popEntry( void );

 /// the item of `top()` with its keys, read in place
 struct TopEntry
 {
  const T & item;  ///< the item, valid up to the next change of the queue
  K f ,             ///< its first key
    g;             ///< its second key
  };

 /// `top()` with its keys \f$ f \f$ and \f$ g \f$, finding the top once
 /// instead of three times through `top()`, `topF()` and `topG()`; the
 /// queue is unchanged
 /// \pre the queue is not empty
 [[nodiscard]] TopEntry topEntry( void );

 /// whether the queue has no item
 [[nodiscard]] bool empty( void ) const;

 /// the number of items, the stale ones included
 [[nodiscard]] std::size_t size( void ) const;

 /// removes all the items and frees the layers
 void clear( void );

 /// every item of first key at most \f$ \theta \f$ appended to `out`, in
 /// the order of `pop()`, each extracted as by it
 void extract( K theta , std::vector< T > & out );

 /// every first key \f$ f \f$ moved by \f$ \delta \f$ in \f$ O( 1 ) \f$,
 /// by the offset that the queue subtracts from the \f$ f \f$ of a push
 /// and adds to every \f$ f \f$ that it gives (`topF()`, `topEntry()`,
 /// `popEntry()`, the events), as `shiftable_keys` asks; `Shifted` to the
 /// observers. The layers stay where they are, since a common translation
 /// keeps the order of the keys; a push of \f$ f \f$ needs \f$ f \f$ not
 /// less than the offset, i.e., a stored key that is nonnegative
 void shift_all( const Offset & delta )
  requires shifts;

 /// the offset of the first keys, which `shift_all()` moves and `clear()`
 /// sets to zero
 [[nodiscard]] const Offset & offset( void ) const
  requires shifts
 {
  return( f_off.off );
  }

 /// the prefetch of the first \f$ d \f$ items of the list of `top()`,
 /// i.e., of the next items of `pop()` while that list lasts: of the
 /// objects that they point to when `T` is a pointer, of their cells
 /// otherwise; it moves the lazy bounds as `top()` does, and changes
 /// nothing else (cf. \ref theory_priority_monotone)
 void prefetch( std::size_t d = 1 );

 /// the calls `f( x )` on the first \f$ d \f$ items \f$ x \f$ of the
 /// list of `top()`, in the order of `pop()`, for the caller to prefetch
 /// what they refer to (e.g., the node of an arena whose index is the
 /// item); the queue as by `prefetch( d )`
 template< class F >
 void prefetch( std::size_t d , F && f );

 /// the memory of the queue, in bytes: the vectors of the cells, of the
 /// layers of the window, of their dense heads, of the runs and of the
 /// overflow, at their capacity, in \f$ O( M + L ) \f$ time for the
 /// \f$ M \f$ layers of the window and \f$ L \f$ vectors of runs
 [[nodiscard]] std::size_t bytes( void ) const;

 /// the width \f$ M \f$ of the window of the first keys (since 0.2.0)
 [[nodiscard]] std::size_t window( void ) const {
  return( std::size_t( 1 ) << f_k );
  }

 /// the number of items in the overflow, beyond the window (since 0.2.0)
 [[nodiscard]] std::size_t overflow( void ) const { return( f_overSize ); }

 /// the bytes of a cell, i.e., of an item in the queue: 8 for an item of
 /// 4 bytes (an index into an arena of the nodes, cf. `Arena::at()`),
 /// since the next cell is an index of 32 bits
 [[nodiscard]] static constexpr std::size_t cellBytes( void ) {
  return( sizeof( Cell ) );
  }

/*--------------------------- THE OBSERVERS --------------------------------*/

 // subject(), attach() and detach(): those of mod::Observed

 /// the \f$ g \f$ below which the lists of a layer are always dense
 static constexpr std::size_t D = 256;

 /// the runs of \f$ g \ge D \f$ that a layer keeps sparse, at most
 static constexpr std::size_t R = 64;

/*--------------------------------------------------------------------------*/
 private:
 using Index = std::uint32_t;
 static constexpr Index NIL = ~Index( 0 );  ///< no cell
 static constexpr std::size_t S = 4;        ///< the heads in a layer

 /// a cell: an item and the next cell of its list
 struct Cell
 {
  T item;
  Index next;
  };

 /// the cells, in blocks of \f$ 2^{16} \f$ that never move once full [see
 /// the file]
 class Cells
 {
  public:
  /// the cell \f$ i \f$
  Cell & operator[]( std::size_t i ) {
   return( f_b[ i >> B ][ i & ( N - 1 ) ] );
   }
  /// the cell \f$ i \f$, constant
  const Cell & operator[]( std::size_t i ) const {
   return( f_b[ i >> B ][ i & ( N - 1 ) ] );
   }
  /// the number of cells
  std::size_t size( void ) const {
   return( f_b.empty() ? 0
			: ( ( f_b.size() - 1 ) << B ) + f_b.back().size() );
   }
  /// the cells that the blocks hold room for
  std::size_t capacity( void ) const {
   std::size_t c = 0;
   for( const std::vector< Cell > & b : f_b )
    c += b.capacity();
   return( c );
   }
  /// the cell \f$ c \f$ appended; a block but the first is allocated
  /// whole, so that it never moves
  void push_back( const Cell & c ) {
   if( f_b.empty() || ( f_b.back().size() == N ) ) {
    std::vector< Cell > b;
    if( ! f_b.empty() )
     b.reserve( N );
    f_b.push_back( std::move( b ) );
    }
   f_b.back().push_back( c );
   }

  private:
  static constexpr unsigned B = 16;                        ///< log2 of N
  static constexpr std::size_t N = std::size_t( 1 ) << B;  ///< a block
  std::vector< std::vector< Cell > > f_b;                  ///< the blocks
  };

 /// a sparse list: its g and its head
 struct Run
 {
  K g;
  Index head;
  };

 using Runs = std::vector< Run >;  ///< the runs of a layer, by g

 /// the items of one f
 struct Layer
 {
  Index count = 0;                            ///< the items in the layer
  Index topG = 0;                             ///< no dense list above (below,
					      ///< least g first) has items
  Index runs = NIL;                           ///< its runs in f_runs, if any
  Index small[ S ] = { NIL , NIL , NIL , NIL };  ///< the heads, g < S
  std::vector< Index > big;                   ///< the dense heads, g >= S
  std::uint64_t bits[ D / 64 ] = {};          ///< the dense lists of g < D
					      ///< with items

  Index & head( std::size_t g ) {
   return( g < S ? small[ g ] : big[ g - S ] );
   }
  Index head( std::size_t g ) const {
   return( g < S ? small[ g ] : g - S < big.size() ? big[ g - S ] : NIL );
   }
  /// the dense lists, S at least
  std::size_t lists( void ) const { return( S + big.size() ); }
  /// whether the lists of g >= D are dense too
  bool dense( void ) const { return( big.size() > D - S ); }
  };

 /// an item beyond the window, with its keys
 struct Over
 {
  T item;
  K f , g;
  };

 /// the buckets of the overflow, by the highest bit in which the
 /// superblock of an item differs from that of the window
 static constexpr std::size_t kOver = 64;

 public:
/*------------------------- THE STANDARD INTERFACE -------------------------*/

 // a constant view of the items in the order of the extractions (by f
 // increasing, then by g decreasing, or increasing by LeastSecondKey, each
 // list from the last item pushed), forward: in a layer the runs from the
 // last, then the dense lists from the last (the dense lists from the
 // first, then the runs from the last); it skips the empty lists without
 // touching the lazy bounds that top() moves

 class const_iterator
 {
  public:
  using iterator_category = std::forward_iterator_tag;  ///< forward
  using value_type = T;                    ///< the type of the items
  using difference_type = std::ptrdiff_t;  ///< the distances
  using reference = const T &;             ///< a constant reference to an item
  using pointer = const T *;               ///< a constant pointer to an item

  /// the singular iterator
  const_iterator( void ) = default;
  /// on the first item of the layers from \f$ f \f$ of the queue `q`
  const_iterator( const BucketQueue * q , std::size_t f ) : f_q( q ) ,
    f_f( f ) {
   settle();
   }

  /// the item
  reference operator*( void ) const {
   if( f_f < f_q->f_layers.size() )
    return( f_q->f_cells[ f_c ].item );
   return( ( *f_snap )[ f_o ]->item );
   }
  /// the address of the item
  pointer operator->( void ) const { return( &**this ); }

  /// on the next item in the order of the extractions
  const_iterator & operator++( void ) {
   if( f_f >= f_q->f_layers.size() ) {  // in the overflow
    ++f_o;
    return( *this );
    }
   f_c = f_q->f_cells[ f_c ].next;
   if( f_c == NIL ) {
    ++f_g;
    settle();
    }
   return( *this );
   }
  /// on the next item, returning the iterator before
  const_iterator operator++( int ) {
   auto t = *this;
   ++*this;
   return( t );
   }

  /// whether on the same item, or both at the end
  bool operator==( const const_iterator & o ) const {
   return( ( f_f == o.f_f ) && ( f_g == o.f_g ) && ( f_c == o.f_c ) &&
	    ( f_o == o.f_o ) );
   }

  private:
  friend class BucketQueue;

  /// the end of the queue `q`
  const_iterator( const BucketQueue * q , std::size_t f , std::size_t o )
      : f_q( q ) , f_f( f ) , f_o( o ) { }

  /// on the head of the list f_g from the top of the layer f_f (the runs
  /// first, then the dense lists), or at the end ( size of the layers , 0
  /// , NIL )
  void settle( void ) {
   const auto & L = f_q->f_layers;
   for( ; f_f < L.size() ; ++f_f , f_g = 0 ) {
    const Layer & l = L[ f_f ];
    const std::size_t r = l.runs == NIL ? 0 : f_q->f_runs[ l.runs ].size();
    if( l.count )
     for( ; f_g < r + l.lists() ; ++f_g ) {
      if constexpr( Tie::least )
       f_c = f_g < l.lists()
	       ? l.head( f_g )
	       : f_q->f_runs[ l.runs ][ r + l.lists() - 1 - f_g ].head;
      else
       f_c = f_g < r ? f_q->f_runs[ l.runs ][ r - 1 - f_g ].head
		     : l.head( r + l.lists() - 1 - f_g );
      if( f_c != NIL )
       return;
      }
    }
   f_g = 0;
   f_c = NIL;
   if( ( f_q->f_overSize > 0 ) && ! f_snap )  // the overflow in order
    f_snap = f_q->sortedOverflow();
   }

  const BucketQueue * f_q = nullptr;
  std::size_t f_f = 0 , f_g = 0;
  Index f_c = NIL;
  std::size_t f_o = 0;  ///< the place in the overflow, past the window
  /// the items of the overflow in the order of the extractions
  std::shared_ptr< const std::vector< const Over * > > f_snap;
  };

 using value_type = T;                    ///< the type of the items
 using size_type = std::size_t;           ///< the type of the sizes
 using difference_type = std::ptrdiff_t;  ///< the distances of iterators
 using reference = const T &;             ///< a constant reference
 using const_reference = const T &;       ///< a constant reference
 using iterator = const_iterator;         ///< the same as `const_iterator`

 /// on the item of `top()`
 [[nodiscard]] const_iterator begin( void ) const {
  return( const_iterator( this , 0 ) );
  }
 /// past the last item
 [[nodiscard]] const_iterator end( void ) const {
  return( const_iterator( this , f_layers.size() , f_overSize ) );
  }
 /// `begin()`
 [[nodiscard]] const_iterator cbegin( void ) const { return( begin() ); }
 /// `end()`
 [[nodiscard]] const_iterator cend( void ) const { return( end() ); }

 private:
 using Ins = mod::Inserted< T , K , K >;  ///< an insertion
 using Era = mod::Erased< T , K , K >;    ///< an erasure

 /// whether someone may want `E`, at compile time
 template< class E >
 static constexpr bool heard = Subject::template listened< E >;

 /// `push()` and `pop()` with no event
 ADS_LEVEL_TAG void pushPlain( const T & x , K f , K g );
 ADS_LEVEL_TAG T popPlain( void );  ///< as pushPlain()

 /// the changes when someone listens, out of the hot code
 ADS_TOLD_PATH void pushCold( const T & x , K f , K g );
 ADS_TOLD_PATH T popCold( void );  ///< as pushCold()

 /// the layer of the least f, its topG moved to its largest dense g if
 /// it has no run; the window moved to the overflow if it is empty
 ADS_LEVEL_TAG Layer & front( void );

 /// the least f of the window, after front()
 [[nodiscard]] K minF( void ) const {
  return( K( ( f_block << f_k ) | std::uint64_t( f_minF ) ) );
  }

 /// the push of x with the keys f and g out of the window, in the list of
 /// its block, in the overflow or, below it, into the window moved down
 ADS_LEVEL_TAG ADS_NOINLINE void pushFar( const T & x , K f , K g );

 /// x pushed into the window with the keys F (of its block) and g, the
 /// size of the queue not counted
 ADS_LEVEL_TAG void pushWindow( const T & x , std::uint64_t F , K g );

 /// e, beyond the window, put in the list of its block if it is in the
 /// superblock of the window, in its bucket of the overflow otherwise
 ADS_ALWAYS_INLINE void pushOver( Over && e );

 /// the window, empty, moved to the least block beyond it: the least
 /// superblock of the overflow first if no list of a block has items, its
 /// items in the lists of their blocks and the others of its bucket in the
 /// buckets below, then the first list with items emptied into the window
 void drain( void );

 /// the window moved down to the block j, its items and those of the
 /// overflow put again in the overflow, in their order
 void lower( std::uint64_t j );

 /// the items of the list of head h, keys f and g, appended to out from
 /// the first pushed, their cells freed
 void spill( Index & h , K f , K g , std::vector< Over > & out );

 /// the items of the overflow in the order of the extractions
 [[nodiscard]] std::shared_ptr< const std::vector< const Over * > >
 sortedOverflow( void ) const;

 /// whether top() is in the runs of l, after front()
 [[nodiscard]] static bool inRuns( const Layer & l );

 /// the head of the list of top() in l, after front()
 Index & top( Layer & l );

 /// the g of top() in l, after front()
 [[nodiscard]] K topKey( const Layer & l ) const;

 /// a cell with the item x, its next to be set
 Index cell( const T & x );

 /// x pushed with g >= D to the runs of the sparse layer l and true, or
 /// l turned dense and false if it has R runs
 bool pushRun( Layer & l , const T & x , K g );

 /// the head of the list of g >= D in the runs v, a new run if there is
 /// none
 static Index & run( Runs & v , K g );

 /// pop() from the last run of l, the layer of the least f
 ADS_LEVEL_TAG T popRun( Layer & l );

 /// the item of the head h, unlinked and its cell freed
 T take( Index & h );

 /// one item fewer in l, which frees its dense heads if it empties
 void taken( Layer & l );

 /// l dense on all its g: the heads of the runs moved to the vector
 void densify( Layer & l );

 /// the runs of l, empty, back to the spare ones
 void release( Layer & l );

 /// the counts of the layers and of the overflow add up to size(),
 /// \f$ O( M ) \f$
 [[nodiscard]] bool counted( void ) const;

 /// the runs of l are at most R, of g >= D, increasing (decreasing,
 /// least g first) and with items, and none if l is dense, \f$ O( R ) \f$
 [[nodiscard]] bool ordered( const Layer & l ) const;

 std::vector< Layer > f_layers;        ///< a layer per f of the window
 Cells f_cells;                        ///< the cells of the items
 Index f_free = NIL;                   ///< the cells freed, the last first
 std::size_t f_minF = 0;               ///< no layer of the window below it
				       ///< has items
 std::size_t f_size = 0;               ///< the number of items
 unsigned f_k = 12;                    ///< the window of 2^k first keys
 std::uint64_t f_block = 0;            ///< the block of the window, f >> k
 std::size_t f_inWindow = 0;           ///< the items in the window
 std::vector< std::uint64_t > f_used;  ///< a bit per layer with items
 std::vector< std::vector< Over > > f_mid;  ///< the items of the blocks of
					    ///< the superblock, by block
 std::vector< std::uint64_t > f_midUsed;    ///< a bit per block with items
 std::size_t f_midSize = 0;                 ///< the items in f_mid
 std::array< std::vector< Over > , kOver > f_over;  ///< the overflow
 std::array< std::uint64_t , kOver > f_overMin{};   ///< the least
 ///< superblock of each bucket
 std::uint64_t f_overUsed = 0;     ///< a bit per bucket in use
 std::size_t f_overSize = 0;       ///< the items beyond the window
 ADS_NO_UNIQUE_ADDRESS Off f_off;  ///< the offset of the first keys
 std::vector< Runs > f_runs;       ///< the runs of the layers that have
 std::vector< Index > f_spare;     ///< the runs of no layer, empty
 friend class mod::Observed< BucketQueue< T , K , Tie , Policy , Sh > >;
 ADS_NO_UNIQUE_ADDRESS mod::SubjectMember< Policy , modifications ,
					   BucketQueue >
   f_sub;  ///< the observers

 };  // end( class BucketQueue )

/*--------------------------------------------------------------------------*/
/*-------------------------------- FUNCTIONS -------------------------------*/
/*--------------------------------------------------------------------------*/

/// the key of 64 bits of the pair \f$ ( f , g ) \f$, \f$ f \f$ in the high
/// half and the complement of \f$ g \f$ in the low one, so that the keys
/// under `std::less` come by least \f$ f \f$ and then largest \f$ g \f$, the
/// order of a BucketQueue
[[nodiscard]] constexpr std::uint64_t packFG( std::uint32_t f ,
					      std::uint32_t g ) noexcept
{
 return( ( std::uint64_t( f ) << 32 ) | std::uint32_t( ~g ) );
 }

/// the \f$ f \f$ of a key of `packFG()`
[[nodiscard]] constexpr std::uint32_t keyF( std::uint64_t k ) noexcept
{
 return( std::uint32_t( k >> 32 ) );
 }

/// the \f$ g \f$ of a key of `packFG()`
[[nodiscard]] constexpr std::uint32_t keyG( std::uint64_t k ) noexcept
{
 return( ~std::uint32_t( k ) );
 }

/*--------------------------------------------------------------------------*/
/*--------------------------- CLASS BucketHeap -----------------------------*/
/*--------------------------------------------------------------------------*/

/// a BucketQueue behind the interface of a heap of pairs \f$ ( k , x ) \f$,
/// the key \f$ k \f$ of `packFG()`: the inner queue of a MultiQueue over
/// such keys [see `MultiQueue.h`], whose pushes and pops take \f$ O( 1 ) \f$
/// amortized time with bounded keys where those of a heap take
/// \f$ O( \log n ) \f$. The queue keeps the items and their \f$ f \f$ and
/// \f$ g \f$, the pair is made again when it comes out; E is an aggregate of
/// a key and an item, in this order, and the order C, which a heap is given,
/// must be the one of `std::less` on the keys, the one of the queue
template< class E , class C >
class BucketHeap
{

 using Item = decltype( E::item );

/*--------------------------------------------------------------------------*/
 public:
 /// the empty queue
 explicit BucketHeap( const C & = C() ) { }

 /// pushes e
 void push( E && e ) {
  f_q.push( std::move( e.item ) , keyF( e.key ) , keyG( e.key ) );
  }

 /// the least pair
 /// \pre the queue is not empty
 [[nodiscard]] E top( void ) const {
  const auto t = f_q.topEntry();
  return( E{ packFG( t.f , t.g ) , t.item } );
  }

 /// removes the least pair and returns it
 /// \pre the queue is not empty
 E pop( void ) {
  auto e = f_q.popEntry();
  return( E{ packFG( e.f , e.g ) , std::move( e.item ) } );
  }

 /// whether the queue has no pair
 [[nodiscard]] bool empty( void ) const { return( f_q.empty() ); }

 /// the number of the pairs
 [[nodiscard]] std::size_t size( void ) const { return( f_q.size() ); }

/*--------------------------------------------------------------------------*/
 private:
 /// the queue, whose top moves its bounds forward when read
 mutable BucketQueue< Item , std::uint32_t > f_q;

 };  // end( class BucketHeap )

/*--------------------------------------------------------------------------*/

}  // end( namespace ADS )

/*--------------------------------------------------------------------------*/
/*-------------------------- IMPLEMENTATION --------------------------------*/
/*--------------------------------------------------------------------------*/

#include "ADS/priority/impl/BucketQueue.tpp"

/*--------------------------------------------------------------------------*/

#endif /* BucketQueue.h included */

/*--------------------------------------------------------------------------*/
/*------------------------- End File BucketQueue.h -------------------------*/
/*--------------------------------------------------------------------------*/
