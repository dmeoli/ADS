/*--------------------------------------------------------------------------*/
/*---------------------------- File BTreeMap.h -----------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * An ordered map on a B+-tree in main memory, beyond the book: the
 * engineered ordered DICTIONARY of ADS [see `ADT.h`], the one that the
 * benchmark of the ordered dictionaries compares with `std::map`,
 * `absl::btree_map` and `tlx::btree_map`, while `BPlusTree` [see
 * `BPlusTree.h`] stays the tree of section 6.3 and `BTree` [see `BTree.h`]
 * that of Bayer and McCreight.
 *
 * The pairs are in the leaves, which hold up to \f$ L \f$ of them, the keys
 * in an array and the values in another one, so that a search reads the
 * keys alone, and which are linked in a list in both directions; an
 * internal node holds up to \f$ I \f$ keys and \f$ I + 1 \f$ children, the
 * child \f$ c[ i ] \f$ having the keys in \f$ ( k[ i - 1 ] , k[ i ] ] \f$,
 * i.e., \f$ k[ i ] \f$ is not smaller than the keys below \f$ c[ i ] \f$ and
 * smaller than those below \f$ c[ i + 1 ] \f$. \f$ L \f$ and \f$ I \f$ come
 * from the bytes \f$ B \f$ of a node (512 by default, 8 lines of cache),
 * the header of the node included (its two links and its count, since
 * 0.2.0), \f$ L = \lfloor ( B - h ) / ( \mathrm{sizeof}( K ) +
 * \mathrm{sizeof}( V ) ) \rfloor \f$ and \f$ I = \lfloor ( B - h -
 * \mathrm{sizeof}( \mathit{void}\,* ) ) / ( \mathrm{sizeof}( K ) +
 * \mathrm{sizeof}( \mathit{void}\,* ) ) \rfloor \f$, \f$ h = 2\,
 * \mathrm{sizeof}( \mathit{void}\,* ) + 4 \f$ up to the alignments,
 * each between 4 and 255 (\f$ L = I = 30 \f$ for keys and values of 64
 * bits, a node in 8 lines). The nodes keep no parent and no height: the
 * height is that of the tree, and an operation that climbs back keeps the
 * path of its descent.
 *
 * The place of a key in a node is the number of the keys smaller than it.
 * On the arithmetic keys under `std::less`, the unused places of a node hold
 * the largest value of the type (its infinity for the floating types), so
 * that the count runs on all the places at once, with no branch and no
 * dependence on the count of the node, as a few comparisons of vectors [see
 * `CountLess.h`] (three of AVX-512 and 6 single comparisons for the 30 keys
 * of 64 bits when the program
 * is compiled for it, e.g., with `-march=native` on a processor that has
 * it; the inline kernels follow the flags of the compilation, and on the
 * baseline of x86-64, SSE2, the comparison of keys of 64 bits is emulated
 * [see `SimdInline.h`]), which beats a
 * binary search on a few lines of cache, whose branches are mispredicted
 * half of the times. On the other keys the place is a binary search. On the
 * way down, the lines of the keys of the next node are all prefetched at
 * once, so that their misses overlap instead of following one another, as
 * in the prefetching B+-trees of Chen, Gibbons and Mowry; a search of a
 * value prefetches the values of the leaf too, whose line is read right
 * after the keys. The nodes come from two pools [see `ObjectPool.h`] on huge
 * pages, so that a descent misses the TLB once per 2 MB rather than once
 * per node, and the internal nodes of a level are linked in a list, as the
 * leaves are.
 *
 * An insertion into a full node splits it in two halves, the largest key of
 * the left one going up into the parent, which may split in turn, up to the
 * root. An insertion past the largest key of the tree, or before the
 * smallest one, splits the node so that the old one stays full and the new
 * one gets the new key alone (the trick of the B-trees of Abseil and of the
 * bulk loaders): the keys inserted in increasing order fill all the nodes,
 * instead of half of them; and a key larger than all the others goes into
 * the last leaf, if it has room, with no descent, since no bound of an
 * internal node lies above the largest key. A removal that leaves a node
 * with fewer than half of its places full either merges it with a sibling,
 * if the two fit in one node, or takes from the sibling half of the
 * difference, so that the two end up balanced; a merge may leave the parent
 * short in turn, and a root with a single child gives way to it. Hence,
 * with \f$ \ell = \lfloor L / 2 \rfloor \f$ and
 * \f$ a = \lfloor I / 2 \rfloor + 1 \f$, every leaf holds at least one
 * pair and every leaf but the first and the last of its level (the edge
 * ones, on the leftmost and the rightmost paths) at least \f$ \ell \f$
 * pairs; every internal node holds at least one key and every one but the
 * root and the edge ones at least \f$ a - 1 \f$ keys. A tree of
 * \f$ n \ge 2 \f$ pairs has then at most
 * \f$ 2 + \log_a( 1 + ( a - 1 ) ( n - 2 ) / ( 2 \ell ) ) \f$ levels (6 for
 * a million pairs of 64 bits, \f$ L = I = 30 \f$), and all the operations
 * take \f$ O( ( L + I ) \log n ) \f$ time, a few lines of
 * cache per level. `build()` loads a sorted sequence bottom up in
 * \f$ O( n ) \f$, the nodes as full and as even as they can be.
 *
 * With `R`, each internal node keeps the number of the pairs below each of
 * its children, \f$ \mathit{cnt}[ j ] = | \{ \text{pairs below } c[ j ] \} |
 * \f$, which an insertion or a removal adds or takes one to along its way
 * and a split, a merge or a loan counts again on the nodes it touches
 * (\f$ O( I ) \f$ children each); then `rank( k )`, the number of the keys
 * smaller than \f$ k \f$, is the sum of the counts of the children before
 * the way down plus the place in the leaf, and `select( i )`, the pair of
 * rank \f$ i \f$, goes down to the child whose counts pass \f$ i \f$, both
 * in \f$ O( ( L + I ) \log n ) \f$ time (the order-statistic tree of Cormen
 * et al. on a B-tree). The counts are not among the \f$ B \f$ bytes, so
 * that \f$ I \f$ does not change with `R` and an internal node takes
 * \f$ ( I + 1 ) \, \mathrm{sizeof}( \mathit{size\_t} ) \f$ bytes more (12
 * lines for keys of 64 bits).
 *
 * The iterators are a leaf, a place in it and the parent of the leaf,
 * bidirectional, on constant pairs of references ( key , value ); `find()`
 * gives a value to change in place. An iterator steps to the next leaf
 * through the children of the parent (and through the list of the parents),
 * so that it prefetches the leaf 4 places ahead with no chase of the links
 * between the leaves, whose misses would otherwise follow one another in a
 * scan of a tree larger than the cache. An insertion or a removal
 * invalidates all the iterators. Keys and values must be default
 * constructible, the places of a node being built with the node, and a tree
 * that shrinks keeps the memory of its pools until it is cleared.
 *
 * The guarantees when a copy, a comparison or the allocator throws, the
 * moves and the default constructors of the keys and of the values
 * throwing nothing (as those of the strings; since 0.2.0): an insertion
 * gives the strong guarantee, since it copies the key and the value, and
 * takes all the nodes of a split (a leaf and one for each full parent on
 * the way, up to a new root), before it changes anything, and copies first
 * a key or a value that lives in the leaf where it goes; a removal and
 * `erase()` give the strong guarantee, their comparisons coming before any
 * change; `build()` leaves the tree empty, and a copy constructor leaks
 * nothing; the searches change nothing; `clear()`, `swap()` and the moves
 * throw nothing.
 *
 * The nodes come from two pools [see `ObjectPool.h`] whose blocks come from
 * the allocator `A`, `HugePageAllocator` by default, with the rules of the
 * standard [see `AllocatorAware.h`]; a swap and a move exchange the pools
 * with their allocators.
 *
 * The last parameter is a subject policy [see `Modification.h`],
 * `NoObservers` by default, with which the map is the one above, with no
 * subject and no code for one; with another policy the map derives from
 * that one and tells its changes (`Inserted`, `Assigned`, `Erased`,
 * `Cleared`, `Rebuilt`) after each of them.
 *
 * The contracts [see `Contract.h`]: after `insert()` the key is there and
 * after `remove()` it is not; `build()` needs strictly increasing keys, an
 * audit; the invariant is the order of the keys in the tree and their
 * bounds, the depth of the leaves, the list of the leaves, the count and the
 * padding of the unused places, an \f$ O( n ) \f$ check at the level 3 on
 * the trees of up to 4096 pairs. The operations are defined in
 * `BTreeMap.tpp`.
 *
 * \see R. Bayer, E. M. McCreight, Organization and maintenance of large
 *      ordered indexes, Acta Informatica 1(3), 173-189, 1972,
 *      doi:10.1007/BF00288683
 * \see D. Comer, The ubiquitous B-tree, ACM Computing Surveys 11(2),
 *      121-137, 1979, doi:10.1145/356770.356776
 * \see S. Chen, P. B. Gibbons, T. C. Mowry, Improving index performance
 *      through prefetching, Proceedings of SIGMOD 2001, 235-246, 2001,
 *      doi:10.1145/375663.375688
 * \see T. H. Cormen, C. E. Leiserson, R. L. Rivest, C. Stein, Introduction
 *      to Algorithms, 4th ed., MIT Press, 2022, chapter 17 (augmenting
 *      data structures)
 * \see G. Graefe, Modern B-tree techniques, Foundations and Trends in
 *      Databases 3(4), 203-402, 2011, doi:10.1561/1900000028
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

#ifndef __ADS_BTreeMap
 #define __ADS_BTreeMap
/* self-identification: #endif constant */

/*--------------------------------------------------------------------------*/
/*------------------------------ INCLUDES ----------------------------------*/
/*--------------------------------------------------------------------------*/

#include "ADS/Contract.h"
#include "ADS/Iterators.h"
#include "ADS/Modification.h"
#include "ADS/Portable.h"
#include "ADS/memory/AllocatorAware.h"
#include "ADS/memory/HugePageAllocator.h"
#include "ADS/memory/ObjectPool.h"
#include "ADS/memory/Prefetch.h"
#include "ADS/search/CountLess.h"

#include <algorithm>
#include <array>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <iterator>
#include <limits>
#include <new>
#include <numeric>
#include <optional>
#include <type_traits>
#include <utility>
#include <vector>

/*--------------------------------------------------------------------------*/
/*--------------------------- NAMESPACE ------------------------------------*/
/*--------------------------------------------------------------------------*/

namespace ADS
{

namespace detail
{

/// \f$ b \f$ rounded up to a multiple of \f$ a \f$
[[nodiscard]] constexpr std::size_t btreeRound( std::size_t b ,
						std::size_t a )
{
 return( ( b + a - 1 ) / a * a );
 }

/// the bytes of a leaf of `BTreeMap` with \f$ n \f$ pairs, before its
/// alignment to a line: the keys, the values, the two links and the count
template< class K , class V >
[[nodiscard]] constexpr std::size_t btreeLeafBytes( std::size_t n )
{
 constexpr std::size_t P = sizeof( void * );
 const std::size_t b =
   btreeRound( btreeRound( n * sizeof( K ) , alignof( V ) ) + n * sizeof( V ) ,
	       alignof( void * ) ) +
   2 * P + sizeof( std::uint32_t );
 return( btreeRound(
   b , std::max( { alignof( K ) , alignof( V ) , alignof( void * ) } ) ) );
 }

/// the bytes of an internal node of `BTreeMap` with \f$ n \f$ keys and no
/// counts, before its alignment to a line: the keys, the \f$ n + 1 \f$
/// children, the two links and the count
template< class K >
[[nodiscard]] constexpr std::size_t btreeInnerBytes( std::size_t n )
{
 constexpr std::size_t P = sizeof( void * );
 const std::size_t b = btreeRound( n * sizeof( K ) , alignof( void * ) ) +
		       ( n + 3 ) * P + sizeof( std::uint32_t );
 return( btreeRound( b , std::max( alignof( K ) , alignof( void * ) ) ) );
 }

/// the most pairs, between 4 and 255, of a leaf of at most \f$ B \f$
/// bytes, 4 if none fits
template< class K , class V >
[[nodiscard]] constexpr std::size_t btreeLeafFit( std::size_t B )
{
 std::size_t n = 255;
 while( ( n > 4 ) && ( btreeLeafBytes< K , V >( n ) > B ) )
  --n;
 return( n );
 }

/// the most keys, between 4 and 255, of an internal node of at most
/// \f$ B \f$ bytes without the counts, 4 if none fits
template< class K >
[[nodiscard]] constexpr std::size_t btreeInnerFit( std::size_t B )
{
 std::size_t n = 255;
 while( ( n > 4 ) && ( btreeInnerBytes< K >( n ) > B ) )
  --n;
 return( n );
 }

}  // end( namespace detail )

/*--------------------------------------------------------------------------*/
/*---------------------------- CLASS BTreeMap ------------------------------*/
/*--------------------------------------------------------------------------*/

/// an ordered map on a B+-tree of nodes of \f$ B \f$ bytes, by the order
/// `less()`, with the counts of the pairs below each child if `R` (the
/// ranks), whose changes are told through the subject policy `Policy`
/// [see `Modification.h`]: with `NoObservers`, the default, the map below,
/// which has no subject; with another policy, the map that tells them,
/// defined after it and left out of the reference of the API, as the table
/// with observers of `FlatHashTable`
template< class K , class V , class Less = std::less< K > ,
	  std::size_t B = 512 ,
	  bool R = false ,
	  class A = HugePageAllocator< std::pair< const K , V > > ,
	  class Policy = NoObservers >
 requires std::default_initializable< K > && std::default_initializable< V >
class BTreeMap;

/// the ordered map with no observers
template< class K , class V , class Less , std::size_t B , bool R , class A >
 requires std::default_initializable< K > && std::default_initializable< V >
class BTreeMap< K , V , Less , B , R , A , NoObservers >
{
 /// whether the allocators are all equal and need not be copied, as
 /// `HugePageAllocator`
 static constexpr bool PLAIN =
   detail::alwaysEqualAlloc< A > && std::is_default_constructible_v< A >;

/*--------------------------------------------------------------------------*/
 public:
 using Key = K;    ///< the type of the keys
 using Value = V;  ///< the type of the values

 /// the pairs of a leaf, the most that fit in \f$ B \f$ bytes with the
 /// links and the count of the leaf (since 0.2.0), between 4 and 255
 static constexpr std::size_t L = detail::btreeLeafFit< K , V >( B );

 /// the keys of an internal node, the most that fit in \f$ B \f$ bytes
 /// with their children, the links and the count of the node (since
 /// 0.2.0), between 4 and 255
 static constexpr std::size_t I = detail::btreeInnerFit< K >( B );

 /// the empty map, by the order `less`
 explicit BTreeMap( Less less = Less() );

 /// the empty map, by the order `less`, the blocks of its nodes from
 /// `alloc`
 BTreeMap( Less less , const A & alloc );

 /// the empty map, the blocks of its nodes from `alloc`
 explicit BTreeMap( const A & alloc ) : BTreeMap( Less() , alloc ) { }

 /// a copy of `o`, node by node
 BTreeMap( const BTreeMap & o )
  requires( PLAIN );

 /// a copy of `o`, node by node, on the allocator that
 /// `select_on_container_copy_construction()` gives
 BTreeMap( const BTreeMap & o )
  requires( ! PLAIN )
     : BTreeMap( o , detail::copyAlloc( o.get_allocator() ) ) { }

 /// a copy of `o`, node by node, on `alloc`
 BTreeMap( const BTreeMap & o , const A & alloc );

 /// the nodes of `o`, which is left empty
 BTreeMap( BTreeMap && o ) noexcept;

 /// the pairs of `o`, which is left empty, on `alloc`: its nodes if the
 /// allocators are equal, else a copy of its pairs
 BTreeMap( BTreeMap && o , const A & alloc );

 /// the pairs of `o`, by copy and swap
 BTreeMap & operator=( BTreeMap o ) noexcept
  requires( PLAIN );

 /// the copy assignment, with the allocator of `o` if it propagates
 BTreeMap & operator=( const BTreeMap & o )
  requires( ! PLAIN )
 {
  return( detail::copyAssign( *this , o ) );
  }

 /// the move assignment: the nodes of `o` if its allocator propagates or is
 /// equal, else a copy of its pairs
 BTreeMap & operator=( BTreeMap && o )
  requires( ! PLAIN )
 {
  return( detail::moveAssign( *this , std::move( o ) ) );
  }

 /// frees the nodes
 ~BTreeMap();

/*--------------------------------------------------------------------------*/

 /// the value of \f$ k \f$, if there
 ///
 /// In pseudocode (the search of a B+-tree, Comer, with the prefetching of
 /// Chen, Gibbons and Mowry, beyond the book), \f$ h \f$ the height:
 /// \f[
 /// \class{pseudocode}{\begin{array}{r@{\quad}l}
 /// 1 & \textbf{function}\ \mathrm{lookup}( k ) \cr
 /// 2 & \quad u \gets \mathit{root} \cr
 /// 3 & \quad \textbf{for}\ h' \gets h\ \textbf{downto}\ 2\ \textbf{do} \cr
 /// 4 & \qquad u \gets u.c[ \mathrm{place}( u , k ) ];\ \text{prefetch the }
 ///     \text{keys of } u \cr
 /// 5 & \quad p \gets \mathrm{place}( u , k ) \cr
 /// 6 & \quad \textbf{if}\ p < u.n\ \textbf{and}\ u.k[ p ] = k
 ///     \ \textbf{then return}\ u.v[ p ]\ \textbf{else return nil}
 /// \end{array}}
 /// \f]
 /// where \f$ \mathrm{place}( u , k ) \f$ is the number of the keys of
 /// \f$ u \f$ smaller than \f$ k \f$, counted on all the padded places at
 /// once on the arithmetic keys, by a binary search on the others.
 [[nodiscard]] std::optional< V > lookup( const K & k ) const;

 /// the value of \f$ k \f$, to change in place, or `nullptr`, by the
 /// descent of `lookup()`
 [[nodiscard]] const V * find( const K & k ) const;

 /// the value of \f$ k \f$, to change in place, or `nullptr`, by the
 /// descent of `lookup()`
 [[nodiscard]] V * find( const K & k );

 /// gives \f$ k \f$ the value \f$ v \f$; true if \f$ k \f$ was not there
 ///
 /// In pseudocode (the insertion of a B+-tree, Comer, beyond the book),
 /// \f$ \pi \f$ the path of the descent, the places \f$ ( u , i ) \f$ of
 /// the internal nodes:
 /// \f[
 /// \class{pseudocode}{\begin{array}{r@{\quad}l}
 /// 1 & \textbf{function}\ \mathrm{insert}( k , v ) \cr
 /// 2 & \quad \textbf{if}\ \text{the tree is empty}\ \textbf{then}
 ///     \ \mathit{root} \gets \text{a leaf with } ( k , v );
 ///     \ \textbf{return true} \cr
 /// 3 & \quad \textbf{if}\ k > \text{the largest key}\ \textbf{and}
 ///     \ \text{the last leaf has room}\ \textbf{then} \cr
 /// 4 & \qquad \text{append } ( k , v ) \text{ to the last leaf};
 ///     \ \textbf{return true}\quad \triangleright\ \text{no descent} \cr
 /// 5 & \quad x \gets \text{the leaf reached from the root, }
 ///     \text{recording the path } \pi;\ p \gets \mathrm{place}( x , k ) \cr
 /// 6 & \quad \textbf{if}\ x.k[ p ] = k\ \textbf{then}\ x.v[ p ] \gets
 ///     v;\ \textbf{return false} \cr
 /// 7 & \quad \textbf{if}\ x.n < L\ \textbf{then}\ \text{put } ( k , v )
 ///     \text{ at the place } p \text{ of } x \cr
 /// 8 & \quad \textbf{else if}\ x \text{ is the last leaf and } p = L
 ///     \ \textbf{then}\ r \gets \text{a new leaf with } ( k , v ) \text{ }
 ///     \text{alone};\ \mathrm{climb}( x.k[ L - 1 ] , r , \pi ) \cr
 /// 9 & \quad \textbf{else if}\ x \text{ is the first leaf and } p = 0
 ///     \ \textbf{then}\ l \gets \text{a new leaf with } ( k , v ) \text{ }
 ///     \text{alone, before } x;\ \mathrm{climb}( k , l , \pi ) \cr
 /// 10 & \quad \textbf{else} \cr
 /// 11 & \qquad r \gets \text{a new leaf after } x \text{ with the last }
 ///     \lfloor ( L + 1 ) / 2 \rfloor \text{ of the } L + 1 \text{ pairs} \cr
 /// 12 & \qquad \mathrm{climb}( \text{the largest key left in } x , r , \pi
 ///     ) \cr
 /// 13 & \quad \textbf{return true} \cr
 /// 14 & \textbf{procedure}\ \mathrm{climb}( s , r , \pi )\quad
 ///     \triangleright\ \text{a child split: } s \text{ bounds its left }
 ///     \text{part, } r \text{ is new} \cr
 /// 15 & \quad \textbf{foreach}\ ( u , i ) \text{ of } \pi \text{, from }
 ///     \text{the leaf up}\ \textbf{do} \cr
 /// 16 & \qquad \textbf{if}\ u.n < I\ \textbf{then}\ \text{put } s
 ///     \text{ and } r \text{ after the child } i \text{ of } u;
 ///     \ \textbf{return} \cr
 /// 17 & \qquad \text{split the } I + 1 \text{ keys and } I + 2 \text{ }
 ///     \text{children into } u \text{ and a new } w \text{ after it,} \cr
 /// & \qquad\quad \text{almost all in } u \text{ on the right edge, in }
 ///     w \text{ on the left edge, half each otherwise} \cr
 /// 18 & \qquad s \gets \text{the key between } u \text{ and } w;\ r \gets
 ///     w \cr
 /// 19 & \quad \mathit{root} \gets \text{a new node with the key } s
 ///     \text{ and the children the old root and } r
 /// \end{array}}
 /// \f]
 /// and with `R` the counts along \f$ \pi \f$ grow by 1, and those of the
 /// nodes that split are counted again.
 ADS_LEVEL_TAG bool insert( const K & k , const V & v );

 /// removes \f$ k \f$; true if it was there
 ///
 /// In pseudocode (the removal of a B+-tree, Comer, beyond the book),
 /// \f$ \pi \f$ the path of the descent:
 /// \f[
 /// \class{pseudocode}{\begin{array}{r@{\quad}l}
 /// 1 & \textbf{function}\ \mathrm{remove}( k ) \cr
 /// 2 & \quad x \gets \text{the leaf reached from the root, }
 ///     \text{recording the path } \pi;\ p \gets \mathrm{place}( x , k ) \cr
 /// 3 & \quad \textbf{if}\ x.k[ p ] \ne k\ \textbf{then return false} \cr
 /// 4 & \quad \text{take the pair of place } p \text{ out of } x \cr
 /// 5 & \quad \textbf{if}\ x \text{ is the root and empty}
 ///     \ \textbf{then}\ \text{the tree is empty} \cr
 /// 6 & \quad \textbf{else if}\ x.n < L / 2\ \textbf{then}
 ///     \ \mathrm{shrink}( x , \pi ) \cr
 /// 7 & \quad \textbf{return true} \cr
 /// 8 & \textbf{procedure}\ \mathrm{shrink}( x , \pi )\quad
 ///     \triangleright\ x \text{ is less than half full} \cr
 /// 9 & \quad ( u , i ) \gets \text{the last place of } \pi;\ l , r \gets
 ///     \text{the children of } u \text{ around } x \cr
 /// 10 & \quad \textbf{if}\ l \text{ and } r \text{ fit in one node}
 ///     \ \textbf{then} \cr
 /// 11 & \qquad \text{move } r \text{ (and, if internal, the bound of } u
 ///     \text{ between them) into } l;\ \text{take } r \text{ out of } u \cr
 /// 12 & \qquad \textbf{if}\ u \text{ is the root with no key}
 ///     \ \textbf{then}\ \mathit{root} \gets l \cr
 /// 13 & \qquad \textbf{else if}\ u \text{ is less than half full}
 ///     \ \textbf{then}\ \mathrm{shrink}( u , \pi \text{ without its last }
 ///     \text{place} ) \cr
 /// 14 & \quad \textbf{else}\ \text{move items between } l \text{ and } r
 ///     \text{ until they hold half each, and set the bound of } u
 /// \end{array}}
 /// \f]
 /// and with `R` the counts along \f$ \pi \f$ fall by 1, and those of the
 /// nodes that change are counted again.
 ADS_LEVEL_TAG bool remove( const K & k );

 /// whether \f$ k \f$ is there, by the descent of `lookup()`
 [[nodiscard]] bool contains( const K & k ) const;

 /// the number \f$ n \f$ of pairs
 [[nodiscard]] std::size_t size( void ) const;

 /// true if there is no pair
 [[nodiscard]] bool empty( void ) const;

 /// the levels of the tree, 0 if empty, 1 if a single leaf
 [[nodiscard]] int height( void ) const;

 /// the bytes of the map: the object and the blocks of the two pools of
 /// its nodes, the slots freed included
 [[nodiscard]] std::size_t bytes( void ) const;

 /// removes the pairs, the pools keeping their memory
 void clear( void );

 /// replaces the pairs with those of `[ first , last )`, pairs ( key ,
 /// value ) by strictly increasing keys, the nodes as full and as even as
 /// they can be, \f$ O( n ) \f$
 ///
 /// In pseudocode (the bulk loading of a B+-tree, Graefe, beyond the book):
 /// \f[
 /// \class{pseudocode}{\begin{array}{r@{\quad}l}
 /// 1 & \textbf{procedure}\ \mathrm{build}( P )\quad \triangleright
 ///     \ P \text{ the } n \text{ pairs, by increasing keys} \cr
 /// 2 & \quad \mathit{level} \gets \lceil n / L \rceil \text{ leaves, each }
 ///     \text{with } \lfloor n / \lceil n / L \rceil \rfloor \text{ or one }
 ///     \text{more pairs of } P \text{ in order, linked} \cr
 /// 3 & \quad \textbf{while}\ \mathit{level} \text{ has more than one }
 ///     \text{node}\ \textbf{do} \cr
 /// 4 & \qquad g \gets \lceil |\mathit{level}| / ( I + 1 ) \rceil \cr
 /// 5 & \qquad \mathit{level} \gets g \text{ internal nodes, each with }
 ///     \text{the next nodes of } \mathit{level} \text{ as children,} \cr
 /// 6 & \qquad\quad \text{as evenly as possible, and the largest key }
 ///     \text{below each child} \cr
 /// & \qquad\quad \text{but the last as a bound} \cr
 /// 7 & \quad \mathit{root} \gets \text{the node of } \mathit{level}
 /// \end{array}}
 /// \f]
 /// \pre the keys are strictly increasing (an audit)
 template< std::input_iterator It >
 ADS_LEVEL_TAG void build( It first , It last );

 /// `f( key , value )` on each pair, by increasing keys, along the
 /// iterators
 template< class F >
 void forEach( F && f ) const;

 /// `f( key , value )` on each pair of key in
 /// \f$ [ \mathit{lo} , \mathit{hi} ) \f$, by increasing keys,
 /// \f$ O( ( L + I ) \log n + k ) \f$ for \f$ k \f$ pairs
 ///
 /// In pseudocode (the scan of the leaves of a B+-tree, Comer, beyond the
 /// book):
 /// \f[
 /// \class{pseudocode}{\begin{array}{r@{\quad}l}
 /// 1 & \textbf{procedure}\ \mathrm{forRange}( \mathit{lo} , \mathit{hi} ,
 ///     f ) \cr
 /// 2 & \quad \textbf{foreach}\ ( k , v ) \text{ from }
 ///     \mathrm{lowerBound}( \mathit{lo} ) \text{ on}\ \textbf{do} \cr
 /// 3 & \qquad \textbf{if}\ k \ge \mathit{hi}\ \textbf{then return} \cr
 /// 4 & \qquad f( k , v )
 /// \end{array}}
 /// \f]
 template< class F >
 void forRange( const K & lo , const K & hi , F && f ) const;

 /// exchanges the nodes and the pools with `o`, each pool with its
 /// allocator
 /// \pre the allocators are equal, if they do not propagate on a swap
 void swap( BTreeMap & o ) noexcept( detail::swapNoexcept< A > );

/*------------------------- THE STANDARD INTERFACE -------------------------*/

 // a constant view of the pairs ( key , value ) by increasing keys,
 // bidirectional, a leaf and a place in it

 class const_iterator;

 /// the pairs ( key , value ) by value, which own their copies
 using value_type = std::pair< K , V >;
 /// the type of the keys
 using key_type = K;
 /// the type of the values
 using mapped_type = V;
 using size_type = std::size_t;           ///< the type of the sizes
 using difference_type = std::ptrdiff_t;  ///< the type of the distances
 using reference = PairRef< const K & , const V & >;  ///< references, by value
 using const_reference = reference;                  ///< the same
 using iterator = const_iterator;                    ///< the constant iterator
 /// the type of the allocator
 using allocator_type = A;
 /// the allocator of the blocks of the nodes
 [[nodiscard]] allocator_type get_allocator( void ) const {
  return( allocator_type( f_leaves.get_allocator() ) );
  }

 /// the iterator on the smallest key
 [[nodiscard]] const_iterator begin( void ) const;

 /// the iterator past the largest key
 [[nodiscard]] const_iterator end( void ) const;

 /// as `begin()`
 [[nodiscard]] const_iterator cbegin( void ) const { return( begin() ); }

 /// as `end()`
 [[nodiscard]] const_iterator cend( void ) const { return( end() ); }

 /// the first pair whose key is not smaller than \f$ k \f$, the place of
 /// \f$ k \f$ in the leaf reached by the descent of `lookup()`
 [[nodiscard]] const_iterator lowerBound( const K & k ) const;

 /// the address of the key \f$ k \f$, nil if absent, in
 /// \f$ O( ( L + I ) \log n ) \f$ time: the `find( x )` of a USet of Morin
 /// [see `DictionarySet`]; valid until the key is removed
 ADS_LEVEL_TAG [[nodiscard]] const K * findKey( const K & k ) const;

 /// the address of the smallest key not smaller than \f$ k \f$, nil if none,
 /// in \f$ O( ( L + I ) \log n ) \f$ time: the `find( x )` of an SSet of
 /// Morin [see `DictionarySet`]; valid until the next change
 ADS_LEVEL_TAG [[nodiscard]] const K * lowerBoundKey( const K & k ) const;

 /// the first pair whose key is larger than \f$ k \f$, the place after the
 /// keys not larger than \f$ k \f$ in the leaf reached by the descent of
 /// `lookup()`
 [[nodiscard]] const_iterator upperBound( const K & k ) const;

 /// `lowerBound( k )`, by the name of `std::map`, so that the code
 /// written for it compiles (since 0.2.0)
 [[nodiscard]] const_iterator lower_bound( const K & k ) const {
  return( lowerBound( k ) );
  }

 /// `upperBound( k )`, by the name of `std::map` (since 0.2.0)
 [[nodiscard]] const_iterator upper_bound( const K & k ) const {
  return( upperBound( k ) );
  }

 /// the range of the pairs of key \f$ k \f$, empty or of one pair, from
 /// `lower_bound( k )` to `upper_bound( k )` (since 0.2.0)
 [[nodiscard]] std::pair< const_iterator , const_iterator >
 equal_range( const K & k ) const {
  return( std::pair( lowerBound( k ) , upperBound( k ) ) );
  }

 /// the number of pairs of the key \f$ k \f$, 1 or 0 (since 0.2.0)
 [[nodiscard]] std::size_t count( const K & k ) const {
  return( contains( k ) ? 1 : 0 );
  }

 /// removes the pair of `it`, and gives the one after it:
 /// `remove( k )` and then `lowerBound( k )`, \f$ k \f$ the key of `it`
 ADS_LEVEL_TAG const_iterator erase( const_iterator it );

 /// the pairs whose key is smaller than \f$ k \f$,
 /// \f$ O( ( L + I ) \log n ) \f$ time
 ///
 /// In pseudocode (the rank of the order-statistic trees of Cormen et al.,
 /// on a B-tree, beyond the book):
 /// \f[
 /// \class{pseudocode}{\begin{array}{r@{\quad}l}
 /// 1 & \textbf{function}\ \mathrm{rank}( k ) \cr
 /// 2 & \quad r \gets 0;\ u \gets \mathit{root} \cr
 /// 3 & \quad \textbf{while}\ u \text{ is internal}\ \textbf{do} \cr
 /// 4 & \qquad i \gets \mathrm{place}( u , k );\ r \gets r + \sum_{j < i}
 ///     u.\mathit{cnt}[ j ];\ u \gets u.c[ i ] \cr
 /// 5 & \quad \textbf{return}\ r + \mathrm{place}( u , k )
 /// \end{array}}
 /// \f]
 ADS_LEVEL_TAG [[nodiscard]] std::size_t rank( const K & k ) const
  requires R;

 /// the pair of rank \f$ i \f$ (from 0), `end()` if \f$ i \ge n \f$
 ///
 /// In pseudocode (the select of the order-statistic trees of Cormen et
 /// al., on a B-tree, beyond the book):
 /// \f[
 /// \class{pseudocode}{\begin{array}{r@{\quad}l}
 /// 1 & \textbf{function}\ \mathrm{select}( i ) \cr
 /// 2 & \quad \textbf{if}\ i \ge n\ \textbf{then return}\ \mathrm{end}()
 ///     \cr
 /// 3 & \quad u \gets \mathit{root} \cr
 /// 4 & \quad \textbf{while}\ u \text{ is internal}\ \textbf{do} \cr
 /// 5 & \qquad j \gets 0 \cr
 /// 6 & \qquad \textbf{while}\ i \ge u.\mathit{cnt}[ j ]\ \textbf{do}\ i
 ///     \gets i - u.\mathit{cnt}[ j ];\ j \gets j + 1 \cr
 /// 7 & \qquad u \gets u.c[ j ] \cr
 /// 8 & \quad \textbf{return}\ \text{the place } i \text{ of the leaf } u
 /// \end{array}}
 /// \f]
 ADS_LEVEL_TAG [[nodiscard]] const_iterator select( std::size_t i ) const
  requires R;

/*--------------------------------------------------------------------------*/
 private:
 /// the keys are counted on all the places of a node, padded
 static constexpr bool FAST =
   std::is_arithmetic_v< K > && ( std::is_same_v< Less , std::less< K > > ||
				  std::is_same_v< Less , std::less<> > );

 /// the key of the unused places, larger than every key
 [[nodiscard]] static constexpr K pad( void ) {
  if constexpr( std::numeric_limits< K >::has_infinity )
   return( std::numeric_limits< K >::infinity() );
  else
   return( std::numeric_limits< K >::max() );
  }

 /// a leaf: the keys, the values and the links to its neighbors
 struct alignas( 64 ) Leaf
 {
  K k[ L ];               ///< the keys
  V v[ L ];               ///< the values
  Leaf * prev = nullptr;  ///< the leaf before
  Leaf * next = nullptr;  ///< the leaf after
  std::uint32_t n = 0;    ///< the pairs
  };

 /// nothing, in the place of the counts with no `R`
 struct None
 { };

 /// an internal node: the bounds, the children and the links on its level
 struct alignas( 64 ) Inner
 {
  K k[ I ];                ///< the bounds of the children
  void * c[ I + 1 ];       ///< the children
  Inner * prev = nullptr;  ///< the node before, on its level
  Inner * next = nullptr;  ///< the node after, on its level
  std::uint32_t n = 0;     ///< the keys, the children - 1
  /// the pairs below each child, if R
  ADS_NO_UNIQUE_ADDRESS
  std::conditional_t< R , std::array< std::size_t , I + 1 > , None > cnt;
  };

 static_assert( ( L == 4 ) ||
		  ( sizeof( Leaf ) <= detail::btreeRound( B , 64 ) ) ,
		"ADS: a leaf of BTreeMap larger than its bytes" );
 static_assert( R || ( I == 4 ) ||
		  ( sizeof( Inner ) <= detail::btreeRound( B , 64 ) ) ,
		"ADS: a node of BTreeMap larger than its bytes" );

 /// the pairs below the node \f$ x \f$ of height \f$ h \f$
 [[nodiscard]] static std::size_t total( const void * x , int h );

 /// the counts of the children \f$ j \f$ of \f$ u \f$, of height
 /// \f$ h \f$, from \f$ \mathit{from} \le j < \mathit{to} \f$ (all by
 /// default), from the children: \f$ O( I ) \f$ time per child, \f$ O( 1 )
 /// \f$ if the children are leaves
 static void recount( Inner * u , int h , std::uint32_t from = 0 ,
		      std::uint32_t to = I + 1 );

 /// the place of an internal node on a path, and the child taken
 struct Step
 {
  Inner * u;        ///< the node
  std::uint32_t i;  ///< the child taken
  };

 static constexpr int DEPTH = 64;  ///< the largest height

 /// the internal nodes made before a split, so that it allocates nothing
 /// once it begins to change the tree
 struct Spare
 {
  Inner * u[ DEPTH + 1 ];  ///< the nodes
  int n = 0;               ///< how many
  /// the last node, taken
  Inner * take( void ) { return( u[ --n ] ); }
  };

 /// keys and values copied by `insert()` before anything, which costs
 /// less than the test of `inside()`
 static constexpr bool SMALL =
   std::is_trivially_copyable_v< K > && std::is_trivially_copyable_v< V > &&
   ( sizeof( K ) + sizeof( V ) <= 4 * sizeof( void * ) );

 /// `insert( k , v )`, \f$ k \f$ and \f$ v \f$ copied first unless
 /// `SMALL` if they live in the leaf where they go
 ADS_LEVEL_TAG bool add( const K & k , const V & v );

 /// whether the address \f$ a \f$ lies in the leaf \f$ x \f$
 ADS_LEVEL_TAG [[nodiscard]] static bool inside( const Leaf * x ,
						 const void * a );


 /// a new node of the type `N`, from its pool, its places padded
 template< class N >
 [[nodiscard]] N * make( void );

 /// gives the leaf \f$ x \f$ back to its pool
 void free( Leaf * x ) noexcept;

 /// gives the internal node \f$ x \f$ back to its pool
 void free( Inner * x ) noexcept;

 /// the places \f$ [ \mathit{from} , \mathit{to} ) \f$ of the keys
 /// \f$ a \f$ padded again, if the keys are counted on all the places
 static void clean( K * a , std::size_t from , std::size_t to );

 /// prefetches the first `bytes` of the node at \f$ x \f$
 static void fetch( const void * x , std::size_t bytes );

 /// the number of the keys of \f$ a[ 0 .. n - 1 ] \f$ (of the \f$ C \f$
 /// places, padded) smaller than \f$ x \f$
 template< std::size_t C >
 [[nodiscard]] std::size_t place( const K * a , std::uint32_t n ,
				  const K & x ) const;

 /// the leaf where \f$ x \f$ is, or would be, prefetching the values of
 /// the leaf if `Values`; the parent of the leaf and its child taken in
 /// `*up` and `*at`, if given
 template< bool Values >
 [[nodiscard]] const Leaf * descend( const K & x ,
				     const Inner ** up = nullptr ,
				     std::uint32_t * at = nullptr ) const;

 /// the parent of the leftmost leaf, or of the rightmost one
 [[nodiscard]] const Inner * edge( bool right ) const;

 /// the leaf where \f$ x \f$ is, or would be, the path of the descent in
 /// `path`
 [[nodiscard]] const Leaf * descend( const K & x , Step * path ) const;

 /// whether \f$ a \f$, not smaller than \f$ b \f$, is equal to it
 [[nodiscard]] bool equal( const K & a , const K & b ) const;

 /// \f$ ( k , v ) \f$ at the place \f$ p \f$ of the full leaf \f$ x \f$,
 /// which splits, the parents along `path` from the depth \f$ d \f$ up;
 /// the copies and the nodes taken before any change, so that a throw
 /// leaves the tree as it was
 ADS_LEVEL_TAG void split( Leaf * x , std::uint32_t p , const K & k ,
			   const V & v ,
			   Step * path , int d );

 /// the bound \f$ s \f$ and the new node \f$ r \f$ into the parent at the
 /// depth \f$ d \f$ of `path`, splitting it if full, on the right edge
 /// of the tree if `edge` is positive and on the left one if negative,
 /// the new internal nodes from `spare`
 ADS_LEVEL_TAG void climb( K s , void * r , Step * path , int d , int edge ,
			   Spare & spare );

 /// the leaf \f$ x \f$, less than half full, merged with a sibling or
 /// balanced with it
 ADS_LEVEL_TAG void shrink( Leaf * x , Step * path , int d );

 /// the internal node \f$ x \f$, less than half full, merged with a
 /// sibling or balanced with it
 ADS_LEVEL_TAG void shrink( Inner * x , Step * path , int d );

 /// frees the nodes of the subtree of \f$ x \f$, of height \f$ h \f$
 void destroy( void * x , int h ) noexcept;

 /// the invariant of the tree, \f$ O( n ) \f$
 ADS_LEVEL_TAG [[nodiscard]] bool valid( void ) const;

 /// the invariant of the subtree of \f$ x \f$, of height \f$ h \f$, its
 /// keys in \f$ ( \mathit{lo} , \mathit{hi} ] \f$
 ADS_LEVEL_TAG [[nodiscard]] bool valid( const void * x , int h ,
					 const K * lo ,
					 const K * hi , const Leaf *& last ,
					 std::vector< const Inner * > & left ,
					 std::size_t & count ) const;

 void * f_root = nullptr;            ///< the root, a leaf if f_height is 1
 Leaf * f_first = nullptr;           ///< the leftmost leaf
 Leaf * f_last = nullptr;            ///< the rightmost leaf
 std::size_t f_size = 0;             ///< the pairs
 int f_height = 0;                   ///< the levels
 ADS_NO_UNIQUE_ADDRESS Less f_less;  ///< the order of the keys
 /// the pool of the leaves
 using Leaves = ObjectPool< Leaf , detail::RebindAlloc< A , Leaf > >;
 /// the pool of the internal nodes
 using Inners = ObjectPool< Inner , detail::RebindAlloc< A , Inner > >;

 /// an empty pool of type `P` on the allocator of \f$ p \f$ (the default
 /// pool if the allocators are all equal)
 template< class P >
 [[nodiscard]] static P emptyPool( const P & p ) {
  if constexpr( PLAIN )
   return( P() );
  else
   return( P( std::size_t( 1 ) << 24 , p.get_allocator() ) );
  }

 /// the nodes and the pools exchanged with `o`, with no precondition
 void exchange( BTreeMap & o ) noexcept;

 Leaves f_leaves;  ///< the slots of the leaves
 Inners f_inners;  ///< the slots of the internal nodes

/*--------------------------------------------------------------------------*/
 public:
 /// the iterator on the pairs by increasing keys: a leaf, a place in it
 /// and the parent of the leaf
 class const_iterator
 {
  public:
  /// the pairs ( key , value ) by value, which own their copies
  using value_type = std::pair< K , V >;
  /// a pair of references, by value
  using reference = PairRef< const K & , const V & >;
  using difference_type = std::ptrdiff_t;  ///< the type of the distances
  /// the category of the iterator for the concepts of C++20, bidirectional
  using iterator_concept = std::bidirectional_iterator_tag;
  /// input for the older algorithms, since `*it` is a value
  using iterator_category = std::input_iterator_tag;

  /// an iterator on no tree
  const_iterator( void ) = default;

  /// the pair of the place
  reference operator*( void ) const {
   return( reference( f_l->k[ f_i ] , f_l->v[ f_i ] ) );
   }

  /// to the next pair, to the next leaf through the parent at the end of
  /// a leaf
  ///
  /// In pseudocode (beyond the book), \f$ ( l , i ) \f$ the leaf and the
  /// place, \f$ ( p , c ) \f$ the parent and the child that is \f$ l \f$:
  /// \f[
  /// \class{pseudocode}{\begin{array}{r@{\quad}l}
  /// 1 & \textbf{procedure}\ \mathrm{next}() \cr
  /// 2 & \quad i \gets i + 1;\ \textbf{if}\ i < l.n\ \textbf{then return}
  ///     \cr
  /// 3 & \quad i \gets 0 \cr
  /// 4 & \quad \textbf{if}\ p = \textbf{nil}\ \textbf{then}\ l \gets
  ///     l.\mathit{next};\ \textbf{return} \cr
  /// 5 & \quad \textbf{if}\ c = p.n\ \textbf{then}\ p \gets
  ///     p.\mathit{next};\ c \gets 0\ \textbf{else}\ c \gets c + 1 \cr
  /// 6 & \quad \textbf{if}\ p = \textbf{nil}\ \textbf{then}\ l \gets
  ///     \textbf{nil}\ \textbf{else}\ l \gets p.c[ c ];\ \text{prefetch }
  ///     \text{the leaf 4 children ahead}
  /// \end{array}}
  /// \f]
  const_iterator & operator++( void ) {
   if( ++f_i == f_n ) [[unlikely]]
    step();
   return( *this );
   }

  /// to the previous pair, from the end to the last pair, through the
  /// parent at the start of a leaf
  const_iterator & operator--( void ) {
   if( ! f_l ) {  // from the end
    f_l = f_t->f_last;
    f_p = f_t->edge( true );
    f_c = f_p ? f_p->n : 0;
    f_i = f_n = f_l->n;
    }
   else if( f_i == 0 ) {
    if( f_p ) {
     if( f_c == 0 ) {
      f_p = f_p->prev;
      f_c = f_p->n;
      }
     else
      --f_c;
     f_l = static_cast< const Leaf * >( f_p->c[ f_c ] );
     }
    else
     f_l = f_l->prev;
    f_i = f_n = f_l->n;
    }
   --f_i;
   return( *this );
   }

  /// to the next pair, returning the iterator before the step
  const_iterator operator++( int ) {
   auto t = *this;
   ++*this;
   return( t );
   }

  /// to the previous pair, returning the iterator before the step
  const_iterator operator--( int ) {
   auto t = *this;
   --*this;
   return( t );
   }

  /// equal on the same place of the same leaf
  bool operator==( const const_iterator & o ) const {
   return( ( f_l == o.f_l ) && ( f_i == o.f_i ) );
   }

  private:
  friend class BTreeMap;

  /// the leaves this many places ahead are prefetched
  static constexpr std::uint32_t AHEAD = 4;

  /// on the place \f$ i \f$ of the leaf \f$ l \f$ of the tree \f$ t \f$,
  /// \f$ l \f$ the child \f$ c \f$ of \f$ p \f$; past a leaf, the next one
  const_iterator( const BTreeMap * t , const Leaf * l , std::uint32_t i ,
		  const Inner * p , std::uint32_t c )
      : f_t( t ) , f_l( l ) , f_p( p ) , f_i( i ) , f_n( l ? l->n : 0 ) ,
	f_c( c ) {
   if( f_l && ( f_i == f_n ) )  // past a leaf: the next one
    step();
   }

  /// to the first pair of the next leaf, through the parents, whose
  /// children give the leaves ahead to prefetch with no chase of the
  /// links between the leaves
  void step( void ) {
   f_i = 0;
   if( f_p ) {
    if( f_c == f_p->n ) {
     f_p = f_p->next;
     f_c = 0;
     if( f_p && f_p->next )
      fetch( f_p->next , sizeof( Inner ) );
     }
    else
     ++f_c;
    if( f_p ) {
     f_l = static_cast< const Leaf * >( f_p->c[ f_c ] );
     const Inner * q = f_p;
     std::uint32_t a = f_c + AHEAD;
     if( a > q->n ) {
      a -= q->n + 1;
      q = q->next;
      }
     if( q && ( a <= q->n ) )
      fetch( q->c[ a ] , sizeof( Leaf ) );
     }
    else
     f_l = nullptr;
    }
   else
    f_l = f_l->next;
   f_n = f_l ? f_l->n : 0;
   }

  const BTreeMap * f_t = nullptr;  ///< the tree
  const Leaf * f_l = nullptr;      ///< the leaf, nullptr at the end
  const Inner * f_p = nullptr;     ///< its parent, nullptr if the root
  std::uint32_t f_i = 0;           ///< the place in the leaf
  std::uint32_t f_n = 0;           ///< the pairs of the leaf
  std::uint32_t f_c = 0;           ///< the child of the parent

  };  // end( class const_iterator )

 };  // end( class BTreeMap )

/*--------------------------------------------------------------------------*/
/*---------------------- CLASS BTreeMap WITH OBSERVERS ---------------------*/
/*--------------------------------------------------------------------------*/

/// \cond
/// the ordered map that tells its changes through `Policy`, on the map with
/// no observers, whose code its operations call: `Inserted( k , k , v )` by
/// `insert()` of a new key, `Assigned( k , a , b )` by `insert()` of a key
/// that is there, `Erased( k , k , v )` by `remove()` and `erase()`,
/// `Cleared` by `clear()` and `Rebuilt` by `build()` and `swap()` (and by
/// the rule of `mod::SubjectMember` for an assignment and the source of a
/// move), each after its change, `prepare()` of the observers before it; a
/// value is changed through `insert()` alone, `find()` giving a constant
/// value, so that no change goes untold. The map with no observers is a
/// protected base, so that its operations cannot be called on the map that
/// tells its changes
template< class K , class V , class Less , std::size_t B , bool R , class A ,
	  class Policy >
 requires std::default_initializable< K > && std::default_initializable< V >
class BTreeMap
    : protected BTreeMap< K , V , Less , B , R , A , NoObservers > ,
      public mod::Observed< BTreeMap< K , V , Less , B , R , A , Policy > >
{
 /// the map with no observers
 using Base = BTreeMap< K , V , Less , B , R , A , NoObservers >;

/*--------------------------------------------------------------------------*/
 public:
 /// a key inserted, with its value (the key its handle)
 using Inserted = mod::Inserted< K , K , V >;
 /// a key erased, with its value
 using Erased = mod::Erased< K , K , V >;
 /// the value of a key changed
 using Assigned = mod::Assigned< K , V >;
 /// the events
 using modifications =
   mod::list< Inserted , Erased , Assigned , mod::Cleared , mod::Rebuilt >;
 /// the subject
 using Subject = typename Policy::template bind< modifications , BTreeMap >;

 using typename Base::Key;
 using typename Base::Value;
 using typename Base::const_iterator;
 using typename Base::value_type;
 using typename Base::key_type;
 using typename Base::mapped_type;
 using typename Base::size_type;
 using typename Base::difference_type;
 using typename Base::reference;
 using typename Base::const_reference;
 using typename Base::iterator;
 using typename Base::allocator_type;
 using Base::L;
 using Base::I;

 /// the empty map, with no observer
 explicit BTreeMap( Less less = Less() ) : Base( std::move( less ) ) { }

 /// the empty map, its nodes from `alloc`, with no observer
 BTreeMap( Less less , const A & alloc ) : Base( std::move( less ) ,
						 alloc ) { }

 /// the empty map, its nodes from `alloc`, with no observer
 explicit BTreeMap( const A & alloc ) : Base( alloc ) { }

 /// the empty map with the static observers `o...`
 template< class... O >
  requires( ( sizeof...( O ) > 0 ) &&
	    ( ! std::is_convertible_v< O & , const Less & > && ... ) &&
	    ( ! std::is_convertible_v< O & , const A & > && ... ) &&
	    ( ! std::is_base_of_v< Base , std::remove_cv_t< O > > && ... ) )
 explicit BTreeMap( O &... o ) : Base() , f_sub( o... ) { }

 /// the empty map, by `less`, its nodes from `alloc`, with the static
 /// observers `o...`
 template< class... O >
  requires( sizeof...( O ) > 0 )
 BTreeMap( Less less , const A & alloc , O &... o )
     : Base( std::move( less ) , alloc ) , f_sub( o... ) { }

 /// a copy of the pairs of o, its nodes from `alloc`, with no observer
 BTreeMap( const BTreeMap & o , const A & alloc ) : Base( o , alloc ) { }

 /// the pairs of o, its nodes from `alloc`, with no observer; those of o
 /// told `Rebuilt` if it may have been emptied
 BTreeMap( BTreeMap && o , const A & alloc ) : Base( std::move( o ) , alloc ) {
  o.tellRebuilt();
  }

 // the copies, the moves and the assignments: those of the map with no
 // observers, then the rule of mod::SubjectMember

/*--------------------------------------------------------------------------*/

 using Base::lookup;
 using Base::contains;
 using Base::size;
 using Base::empty;
 using Base::height;
 using Base::bytes;
 using Base::forEach;
 using Base::forRange;
 using Base::get_allocator;
 using Base::begin;
 using Base::end;
 using Base::cbegin;
 using Base::cend;
 using Base::lowerBound;
 using Base::findKey;
 using Base::lowerBoundKey;
 using Base::upperBound;
 using Base::lower_bound;
 using Base::upper_bound;
 using Base::equal_range;
 using Base::count;
 using Base::rank;
 using Base::select;

 /// the value of \f$ k \f$, constant, or nullptr
 [[nodiscard]] const V * find( const K & k ) const {
  return( Base::find( k ) );
  }

 /// inserts \f$ ( k , v ) \f$, or gives \f$ k \f$ the value \f$ v \f$
 /// if it is there, and tells whether \f$ k \f$ is new: `Inserted` or
 /// `Assigned` after the change
 bool insert( const K & k , const V & v ) {
  if constexpr( Subject::template listened< Inserted > ||
		Subject::template listened< Assigned > )
   if( f_sub.template live< Inserted >() || f_sub.template live< Assigned >() )
     [[unlikely]]
    return( insertTold( k , v ) );
  return( Base::insert( k , v ) );
  }

 /// removes \f$ k \f$, if there, and tells whether it was: `Erased` with
 /// its value after the removal
 bool remove( const K & k ) {
  if constexpr( Subject::template listened< Erased > )
   if( f_sub.template live< Erased >() ) [[unlikely]]
    return( removeTold( k ) );
  return( Base::remove( k ) );
  }

 /// removes the pair at `it`, and gives the next one: `Erased`
 const_iterator erase( const_iterator it ) {
  const K k = ( *it ).first;
  remove( k );
  return( lowerBound( k ) );
  }

 /// empties the map: `Cleared`
 void clear( void ) {
  Base::clear();
  tellCleared();
  }

 /// the map of the sorted pairs of \f$ [ \mathit{first} , \mathit{last}
 /// ) \f$: `Rebuilt`
 template< std::input_iterator It >
 void build( It first , It last ) {
  Base::build( first , last );
  tellRebuilt();
  }

 /// exchanges the pairs with o: `Rebuilt` to the observers of both
 void swap( BTreeMap & o ) noexcept( detail::swapNoexcept< A > ) {
  Base::swap( o );
  tellRebuilt();
  o.tellRebuilt();
  }

/*--------------------------------------------------------------------------*/
 private:
 friend class mod::Observed< BTreeMap >;

 /// `insert()` with someone listening
 bool insertTold( const K & k , const V & v ) {
  if( V * s = Base::find( k ) ) {  // an assignment, in place
   const Assigned e{ k , *s , v };
   f_sub.prepare( e );
   *s = v;
   f_sub.emit( e , [ & ]() noexcept { *s = e.from; } );
   f_sub.audit( *this );
   return( false );
   }
  const Inserted e{ k , k , v };
  f_sub.prepare( e );
  Base::insert( k , v );
  f_sub.emit( e , [ & ]() noexcept { Base::remove( e.h ); } );
  f_sub.audit( *this );
  return( true );
  }

 /// `remove()` with someone listening
 bool removeTold( const K & k ) {
  const V * s = Base::find( k );
  if( s == nullptr )
   return( false );
  const Erased e{ k , k , *s };
  f_sub.prepare( e );
  Base::remove( k );
  f_sub.emit( e );
  f_sub.audit( *this );
  return( true );
  }

 /// `Cleared` to the observers that want it
 void tellCleared( void ) noexcept {
  if constexpr( Subject::template listened< mod::Cleared > )
   if( f_sub.template live< mod::Cleared >() )
    f_sub.emit( mod::Cleared{} );
  }

 /// `Rebuilt` to the observers that want it
 void tellRebuilt( void ) noexcept {
  if constexpr( Subject::template listened< mod::Rebuilt > )
   if( f_sub.template live< mod::Rebuilt >() )
    f_sub.emit( mod::Rebuilt{} );
  }

 ADS_NO_UNIQUE_ADDRESS mod::SubjectMember< Policy , modifications , BTreeMap >
   f_sub;  ///< the observers

 };  // end( class BTreeMap )
/// \endcond

/*--------------------------------------------------------------------------*/

}  // end( namespace ADS )

/*--------------------------------------------------------------------------*/
/*-------------------------- IMPLEMENTATION --------------------------------*/
/*--------------------------------------------------------------------------*/

#include "ADS/tree/impl/BTreeMap.tpp"

/*--------------------------------------------------------------------------*/

#endif /* BTreeMap.h included */

/*--------------------------------------------------------------------------*/
/*------------------------- End File BTreeMap.h ----------------------------*/
/*--------------------------------------------------------------------------*/
