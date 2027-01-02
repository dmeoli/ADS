/*--------------------------------------------------------------------------*/
/*-------------------------- File FlatHashTable.h --------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * A hash table with open addressing and control bytes, beyond the book: the
 * engineered DICTIONARY of ADS [see `ADT.h`], the one that the benchmark of
 * the dictionaries compares with `boost::unordered_flat_map`, while
 * `OpenHashTable` [see `OpenHashTable.h`] stays the table of section 7.2.2.
 *
 * The places come in groups of 15, after the Boost table: beside the
 * vector of the pairs, each group has 16 bytes aligned to 16, one control
 * byte per place, empty (0) or full, in which case the byte is a
 * fingerprint of 8 bits of the hash of its key, never 0, and a 16th byte
 * of overflow. The 15 control bytes are compared with the fingerprint of a
 * key all at once: with `ADS_WITH_HIGHWAY` by one comparison of the
 * vectors of Google Highway at the instructions of the compiler [see
 * SimdInline.h] (one of SSE2 on x86-64, of NEON on ARM64), and otherwise
 * by broadword operations (SWAR, SIMD within a register) on two words of
 * 64 bits; `ADS_FLAT_SIMD`, defined as 0 before the header, selects the
 * broadword operations with Highway too. A key is
 * compared only in the places whose fingerprint matches, a false match
 * costing a comparison and nothing else. When some fingerprint matches,
 * the first line of cache of the pairs of the group is prefetched, as in
 * Boost: the address depends only on the group, so that the processor
 * issues the prefetch on the predicted branch while the control bytes are
 * still on their way, and the two misses of a search overlap in part.
 *
 * The hash \f$ h( k ) \f$ is mixed as in Boost: the product of
 * \f$ h( k ) \f$ by \f$ \lfloor 2^{64} / \phi \rfloor \f$ on 128 bits, its
 * two halves XORed, so that every bit of the result depends on every bit of
 * \f$ h( k ) \f$ and even the identity hash of the integers of `std::hash`
 * spreads over the table; a hash that declares the member type
 * `is_avalanching` (the convention of Boost) is taken as it is, on 64 bits
 * (by its `hash64()` where it has one, which keeps them where a
 * `std::size_t` has 32 [see `detail::hash64()`]),
 * as the default one, `DefaultHash< K >` [see `FastHash.h`], is for the
 * integers and the strings, whose hash by `FastHash` costs one product per
 * 16 bytes. The top bits of the mixed hash give the first group of the key,
 * its low 8 bits the fingerprint (1 in place of 0) and its low 3 bits the
 * bit of the key in the bytes of overflow, as in Boost, which costs no
 * shift. The number of groups is a power of 2 and the groups are inspected
 * in the triangular order
 * \f$ g_i = ( g_0 + i ( i + 1 ) / 2 ) \bmod G \f$, a permutation of the
 * \f$ G \f$ groups.
 *
 * An insertion that goes past a full group sets in its byte of overflow the
 * bit of its key, one of 8. A search stops at the first group whose
 * overflow lacks the bit of its key, after the places of that group whose
 * fingerprint matches: a search for an absent key reads one group of 16
 * bytes, one line of cache, in the common case and never touches the pairs.
 * `remove()` empties the place, with no deleted marks; but a place emptied
 * in a group whose overflow is not 0 still counts as full, since the bits
 * stay set until the next rebuild and the searches keep going past the
 * group. A removal in the first group of its key writes the 16 control
 * bytes of the group whole, at an address that depends only on the hash:
 * the store of the single byte would have an address known only once the
 * control bytes arrive from memory, and the loads of the next operations
 * could not pass it before then, so that the removals of random keys would
 * pay their misses one after the other instead of overlapping them (on a
 * Xeon Gold 5120, 55 ns against 33 ns per removal from \f$ 10^6 \f$ keys).
 * For the same reason a removal counts the places it may leave counted by a
 * bound \f$ d \f$, one more per removal, with no load: when \f$ n + d \f$
 * reaches the bound of the full places, the places counted are counted
 * exactly, in \f$ O( m / 15 ) \f$ time, and the table is rebuilt only if
 * fewer than \f$ m / 16 \f$ places are left, so that the next count comes at
 * least \f$ m / 16 \f$ operations later and costs \f$ O( 1 ) \f$ amortized.
 * An insertion takes the first empty place of the inspection of its key.
 * The full places and those still counted stay at most \f$ 7 / 8 \f$ of the
 * places: past it the table is rebuilt, twice as large if the pairs exceed
 * half of that bound, of the same size otherwise (only the bits of overflow
 * and the places counted go away), which costs \f$ O( 1 ) \f$ amortized per
 * insertion; the new pair is built in the new places before the old pairs
 * move, so that a key or a value that lives in the table is still there to
 * copy, and a pair whose move may throw is copied instead, the new pair
 * built after the copies; if the hash may throw (it is not `noexcept`), the
 * hashes of all the keys are taken first, before any pair moves. When the
 * hash of a key reads memory that the key points to, as for the strings,
 * the rebuild prefetches the memory of each key when its walk of the places
 * reaches it and moves the key 8 places later, from a ring on the stack, so
 * that the misses of the keys overlap instead of coming one at a time. The
 * rebuild only fills the new places, each group in the order of its
 * places, so that it keeps the count of the full places of each group in a
 * byte apart (on the stack up to 256 groups) and never reads the control
 * bytes it has just written (a load of a group right after the store of one
 * of its bytes waits for the store); a small table, rebuilt often as it
 * grows, then calls the allocator only for its new places. So some place
 * is always empty, and each
 * inspection ends, since it visits each group at most once. `find()` runs
 * the whole inspection in line, as Boost does: a call out of line would
 * take the registers of the loop of the caller, and the compiler would no
 * longer let a search for an absent key, which stops at the first group,
 * fall through to the top of that loop (on a Xeon Gold 5120, 5.4 ns against
 * 5.9 ns per absent key among \f$ 10^5 \f$). The search of an insertion is
 * the one of `find()` on the first group, which gives the place of a new
 * key when it has an empty one, the common case; the groups after the
 * first, and the rebuild, are out of line.
 *
 * The iterators visit the pairs in the order of the places, as constant
 * pairs of references \f$ ( \mathit{key} , \mathit{value} ) \f$, a group at
 * a time by the mask of its full places [see `const_iterator`]; `find()`
 * gives a value to change in place, and `try_emplace()` the value of a key
 * found or inserted by one search, as that of `std::unordered_map`. A
 * removal moves no other pair and keeps the iterators valid but the one on
 * the removed pair (`erase( it )` returns the next one), an insertion of a
 * new key that rebuilds the table invalidates all of them (one that does
 * not rebuild it keeps them, the new pair visited or not), and an insertion
 * of a key already there replaces its value in place. The members of
 * `std::unordered_map` that generic code calls (`operator[]`,
 * `insert_or_assign()`, `emplace()`, `erase()` and `count()` of a key,
 * `merge()`, `rehash()`, the load factors, and the free `erase_if()`) are
 * these operations under their names (since 0.2.0), and with a hash and an
 * equality that both declare `is_transparent` the searches take a key of any
 * type that both take, with no key built from it.
 *
 * The last parameter is a subject policy [see `Modification.h`],
 * `NoObservers` by default, with which the table is the one above, with no
 * subject and no code for one; with another policy the table, defined by
 * `Modification.h`, derives from that one and tells its changes
 * (`Inserted`, `Assigned`, `Erased`, `Cleared`, `Rebuilt`) after each of
 * them.
 *
 * With `ADS_FLATHASH_BOOST` defined to 1 (and `ADS_WITH_BOOST`, which the
 * option of CMake of the same name defines whenever the headers of Boost 1.83
 * or later are found, and the makefile as well), the pairs are those of
 * `boost::unordered_flat_map`, the table that the one above follows; by
 * default the code of ADS is kept, since on the benchmarks it is on a par with
 * Boost (the ratio of the times a median of 0.93 on the dictionaries and of
 * 1.03 on the hash maps). The interface and the contracts stay those above,
 * with three differences: `capacity()` is the number of places of Boost,
 * \f$ 15 \f$ times a power of 2, less 1 (one place is its sentinel), and Boost
 * fills all of them up to 29 places; `deleted()` counts the places that Boost
 * no longer offers to the insertions, the difference between its maximum load
 * after a rebuild and its maximum load now, in \f$ O( 1 ) \f$ time; and the
 * iterators are forward, those of Boost. That table is
 * `FlatHashTable< K , V , H , Eq , A , BoostPlaces >`, which the option
 * makes the default, so that its name differs from that of the table of ADS
 * and units built with and without the option may be linked together;
 * the structures of ADS hold `detail::NativeFlatHashTable`, the table of
 * ADS whatever the option [see `Abi.h`].
 *
 * The places come from the allocator `A`, rebound to lines of `ALIGN`
 * bytes, with the rules of the standard [see `AllocatorAware.h`]; with the
 * default one, `std::allocator`, they come from `operator new` aligned to
 * `ALIGN`, and with Boost the allocator is that of
 * `boost::unordered_flat_map`. The counts of the groups of a rebuild, for
 * more than 256 groups, come from `A` too.
 *
 * The guarantees when a copy, a move, a hash, an equality or the allocator
 * throws (since 0.2.0): an insertion (one that rebuilds included), a
 * removal, `reserve()` and a copy give the strong guarantee, the table as it
 * was; the searches change nothing; the moves, `swap()`, `clear()` and the
 * destructor throw nothing. A pair that cannot be copied and whose move may
 * throw is moved in a rebuild anyway, and then nothing is guaranteed but
 * that nothing leaks. `reserve( n )` and an insertion past `max_size()`
 * throw `std::length_error`.
 *
 * The contracts [see `Contract.h`]: after `insert()` the key is in the table
 * and after `remove()` it is not; the invariant is that each full place is
 * reached by the inspection of its key, the bit of the key set in the
 * overflow of each group before it, that the control bytes match the count
 * of the pairs, and that the full places and those still counted stay at
 * most \f$ 7 / 8 \f$ of the places. On a table of more than 1024 places the
 * invariant is checked on the inspection of the key of the operation only,
 * up to its first group whose overflow lacks the bit of the key. The
 * operations are defined in `FlatHashTable.tpp`.
 *
 * \see D. E. Knuth, The Art of Computer Programming, vol. 3, Sorting and
 *      Searching, 2nd ed., Addison-Wesley, 1998, section 6.4 (open
 *      addressing, the multiplicative hashing)
 * \see D. E. Knuth, The Art of Computer Programming, vol. 4A,
 *      Combinatorial Algorithms, Part 1, Addison-Wesley, 2011, section
 *      7.1.3 (the broadword computing)
 * \see M. Kulukundis, Designing a fast, efficient, cache-friendly hash
 *      table, step by step, CppCon 2017 (the Swiss tables of Abseil, the
 *      control bytes and the groups)
 * \see J. M. Lopez Munoz, Inside boost::unordered_flat_map, 2022 (the
 *      groups of 15 places with a byte of overflow, the mixing of the
 *      hash, the prefetch of the pairs),
 *      https://bannalia.blogspot.com/2022/11/inside-boostunorderedflatmap.html
 * \see Intel Corporation, Intel 64 and IA-32 Architectures Optimization
 *      Reference Manual, order number 248966 (the memory disambiguation:
 *      the loads that may pass a store whose address is not known yet),
 *      https://www.intel.com/content/www/us/en/developer/articles/
 *      technical/intel-sdm.html
 * \see S. Chen, A. Ailamaki, P. B. Gibbons, T. C. Mowry, Improving hash
 *      join performance through prefetching, Proceedings of ICDE 2004,
 *      116-127, 2004, doi:10.1109/ICDE.2004.1319989 (the prefetch of the
 *      memory of the keys some keys ahead, in the rebuild)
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

#ifndef __ADS_FlatHashTable
 #define __ADS_FlatHashTable
/* self-identification: #endif constant */

/*--------------------------------------------------------------------------*/
/*------------------------------ INCLUDES ----------------------------------*/
/*--------------------------------------------------------------------------*/

#include "ADS/Abi.h"
#include "ADS/Contract.h"
#include "ADS/Iterators.h"
#include "ADS/SimdInline.h"
#include "ADS/Portable.h"
#include "ADS/Wide.h"
#include "ADS/dictionary/FastHash.h"
#include "ADS/memory/AllocatorAware.h"
#include "ADS/memory/Prefetch.h"

#include <algorithm>
#include <array>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <functional>
#include <limits>
#include <memory>
#include <new>
#include <optional>
#include <stdexcept>
#include <tuple>
#include <type_traits>
#include <utility>
#include <vector>

// the pairs of boost::unordered_flat_map, with ADS_FLATHASH_BOOST [see Abi.h]
#if ADS_FLATHASH_BOOST
 #include <iterator>

 #include <boost/unordered/unordered_flat_map.hpp>
#endif

/// a function inlined even where the compiler would not
#define ADS_FLAT_INLINE ADS_ALWAYS_INLINE

/// a function never inlined, the rare path out of a loop
#define ADS_FLAT_NOINLINE ADS_NOINLINE

/*--------------------------------------------------------------------------*/
/*--------------------------- NAMESPACE ------------------------------------*/
/*--------------------------------------------------------------------------*/

namespace ADS
{

namespace detail
{

/// the high 64 bits of the product \f$ a b \f$ on 128 bits XOR its low 64
/// bits
[[nodiscard]] ADS_ALWAYS_INLINE std::uint64_t mulx( std::uint64_t a ,
						    std::uint64_t b );

/// `mulx( a , b )` by products of 32 bits, on any machine
[[nodiscard]] constexpr std::uint64_t mulxPortable( std::uint64_t a ,
						    std::uint64_t b );

}  // end( namespace detail )

/// nobody listens [see `Modification.h`]
struct NoObservers;

/// the places of `boost::unordered_flat_map`, the policy of the table that
/// keeps its pairs in the map of Boost with no observers [see the file]
struct BoostPlaces;

namespace detail
{
/// the policy of `FlatHashTable` by default: `BoostPlaces` with
/// `ADS_FLATHASH_BOOST`, `NoObservers` otherwise, so that the name of the
/// table tells which places it has
using DefaultPlaces =
  std::conditional_t< ADS_FLATHASH_BOOST , BoostPlaces , NoObservers >;

/// true if the hash `H` and the equality `Eq` both declare `is_transparent`
template< class H , class Eq >
concept TransparentHashEq = requires {
 typename H::is_transparent;
 typename Eq::is_transparent;
 };
}  // end( namespace detail )


/*--------------------------------------------------------------------------*/
/*-------------------------- CLASS FlatHashTable ---------------------------*/
/*--------------------------------------------------------------------------*/

/// a hash table with open addressing and control bytes in groups of 15,
/// whose changes are told through the subject policy `Policy` [see
/// `Modification.h`]: with `NoObservers`, the default, the table below,
/// which has no subject; with `BoostPlaces`, the default with
/// `ADS_FLATHASH_BOOST`, the same table on the map of Boost; with another
/// policy, the table that tells them, defined by `Modification.h` [see
/// `impl/ObservedFlatHashTable.tpp`]
template< class K , class V , class H = DefaultHash< K > ,
	  class Eq = std::equal_to< K > ,
	  class A = std::allocator< std::pair< const K , V > > ,
	  class Policy = detail::DefaultPlaces >
class FlatHashTable;

namespace detail
{
/// the table on the places of ADS whatever `ADS_FLATHASH_BOOST`, the one
/// that the structures of ADS hold, so that their layout does not change
/// with the option [see `Abi.h`]
template< class K , class V , class H = DefaultHash< K > ,
	  class Eq = std::equal_to< K > ,
	  class A = std::allocator< std::pair< const K , V > > >
using NativeFlatHashTable = FlatHashTable< K , V , H , Eq , A , NoObservers >;
}  // end( namespace detail )

/// the hash table with no observers
template< class K , class V , class H , class Eq , class A >
class FlatHashTable< K , V , H , Eq , A , NoObservers >
    : private detail::AllocHolder< A >
{
 /// the allocator, held as a base, of the places of ADS
 using Holder = detail::AllocHolder< A >;

/*--------------------------------------------------------------------------*/
 public:
 using Key = K;    ///< the type of the keys
 using Value = V;  ///< the type of the values

 /// the empty table, with room for \f$ n \f$ pairs before it grows
 explicit FlatHashTable( std::size_t n = 0 , H h = H() , Eq eq = Eq() );

 /// the empty table, with room for \f$ n \f$ pairs before it grows, its
 /// places from `alloc`
 FlatHashTable( std::size_t n , H h , Eq eq , const A & alloc );

 /// the empty table, its places from `alloc`
 explicit FlatHashTable( const A & alloc )
     : FlatHashTable( 0 , H() , Eq() , alloc ) { }

 /// a copy of `other`, on the allocator that
 /// `select_on_container_copy_construction()` gives
 FlatHashTable( const FlatHashTable & o );

 /// a copy of `other`, on `alloc`
 FlatHashTable( const FlatHashTable & o , const A & alloc );

 /// the pairs of `o`, which is left empty, with no places
 FlatHashTable( FlatHashTable && o ) noexcept;

 /// the pairs of `o`, on `alloc`: its places if the allocators are equal,
 /// else the pairs moved one by one to places of `alloc`
 FlatHashTable( FlatHashTable && o , const A & alloc );

 /// the assignment, by copy and swap, when the allocators are all equal
 FlatHashTable & operator=( FlatHashTable o ) noexcept
  requires detail::alwaysEqualAlloc< A >;

 /// the copy assignment, with the allocator of `o` if it propagates
 FlatHashTable & operator=( const FlatHashTable & o )
  requires( ! detail::alwaysEqualAlloc< A > );

 /// the move assignment: the places of `o` if its allocator propagates or
 /// is equal, else its pairs moved one by one
 FlatHashTable & operator=( FlatHashTable && o )
  requires( ! detail::alwaysEqualAlloc< A > );

 /// frees the memory of the structure
 ~FlatHashTable();

/*--------------------------------------------------------------------------*/

 /// the value of the key \f$ k \f$, or nothing
 ///
 /// In pseudocode (the Swiss tables of Kulukundis and the overflow of Lopez
 /// Munoz, beyond the book), \f$ x \f$ the mixed hash of \f$ k \f$, \f$ t \f$
 /// its fingerprint and \f$ \beta \f$ its bit of overflow; the 15 control
 /// bytes of a group are compared with \f$ t \f$ at once:
 /// \f[
 /// \class{pseudocode}{\begin{array}{r@{\quad}l}
 /// 1 & \textbf{function}\ \mathrm{lookup}( k ) \cr
 /// 2 & \quad g \gets \text{the top bits of } x;\ i \gets 0 \cr
 /// 3 & \quad \textbf{loop} \cr
 /// 4 & \qquad \textbf{foreach}\ \text{place } j \text{ of the group } g
 ///     \text{ whose control byte is } t\ \textbf{do} \cr
 /// 5 & \qquad\quad \textbf{if}\ \text{the key of } j \text{ is } k
 ///     \ \textbf{then return}\ \text{its value} \cr
 /// 6 & \qquad \textbf{if}\ \text{the overflow of } g \text{ lacks } \beta
 ///     \ \textbf{then return nil} \cr
 /// 7 & \qquad i \gets i + 1;\ g \gets ( g + i ) \bmod G\quad
 ///     \triangleright\ \text{the triangular order}
 /// \end{array}}
 /// \f]
 [[nodiscard]] std::optional< V > lookup( const K & k ) const;

 /// the value of the key \f$ k \f$, nil if it is not there
 [[nodiscard]] const V * find( const K & k ) const;

 /// the value of the key \f$ k \f$, to change in place, nil if it is not
 /// there
 [[nodiscard]] V * find( const K & k );

 /// associates the value \f$ v \f$ to the key \f$ k \f$; true if \f$ k \f$
 /// was not there
 ///
 /// In pseudocode (beyond the book), the inspection of `lookup()`, \f$ m \f$
 /// the places and \f$ d \f$ the bound of those emptied but still counted:
 /// \f[
 /// \class{pseudocode}{\begin{array}{r@{\quad}l}
 /// 1 & \textbf{function}\ \mathrm{insert}( k , v ) \cr
 /// 2 & \quad \textbf{if}\ k \text{ is there }\ \textbf{then}\ \text{give it }
 ///     \text{the value } v;\ \textbf{return false} \cr
 /// 3 & \quad \textbf{if}\ n + d \ge 7 m / 8\ \textbf{and}\ \text{the exact }
 ///     \text{count leaves fewer than } m / 16 \text{ places}\ \textbf{then}
 ///     \cr
 /// 4 & \qquad \text{rebuild, twice as large if } n \text{ exceeds half of }
 ///     7 m / 8 \cr
 /// 5 & \quad j \gets \text{the first empty place of the inspection, with }
 ///     \beta \text{ set in the overflow of the full groups passed} \cr
 /// 6 & \quad \textbf{if}\ d > 0 \text{ and the overflow of the group of }
 ///     j \text{ is not } 0\ \textbf{then}\ d \gets d - 1 \cr
 /// 7 & \quad \text{the control byte of } j \gets t;\ \text{build } ( k , v )
 ///     \text{ in } j;\ n \gets n + 1;\ \textbf{return true}
 /// \end{array}}
 /// \f]
 /// \post \f$ k \f$ is in the table
 bool insert( const K & k , const V & v );

 /// as `insert( k , v )`, moving the key and the value
 bool insert( K && k , V && v );

 /// the value of the key \f$ k \f$, built from `a` if \f$ k \f$ was not
 /// there, and true in that case; a key already there keeps its value and
 /// `a` is not touched. The search is the one of `insert()`, so that a
 /// value read and then changed costs one inspection; the pointer is
 /// valid until the next removal of this pair or rebuild of the table
 /// \post \f$ k \f$ is in the table
 template< class... Args >
 std::pair< V * , bool > try_emplace( const K & k , Args &&... a );

 /// as `try_emplace( k , a )`, moving the key
 template< class... Args >
 std::pair< V * , bool > try_emplace( K && k , Args &&... a );

 /// removes the key \f$ k \f$, if it is there, emptying its place, with no
 /// deleted mark, and adding 1 to the bound \f$ d \f$ of the places still
 /// counted; true if it was
 /// \post \f$ k \f$ is not in the table
 ADS_LEVEL_TAG bool remove( const K & k );

 /// true if the key \f$ k \f$ is there
 [[nodiscard]] bool contains( const K & k ) const;

 /// the number \f$ n \f$ of pairs
 [[nodiscard]] std::size_t size( void ) const;

 /// true if there are no pairs
 [[nodiscard]] bool empty( void ) const;

 /// the number of places, 15 times 0 or a power of 2 at least 2
 [[nodiscard]] std::size_t capacity( void ) const;

 /// the load factor \f$ n / m \f$, 0 with no places
 [[nodiscard]] double load( void ) const;

 /// the places emptied by `remove()` in groups that some inspection went
 /// past, which count as full until the table is rebuilt; \f$ O( m ) \f$ time,
 /// by a scan of the groups
 [[nodiscard]] std::size_t deleted( void ) const;

 /// room for \f$ n \f$ pairs before the table grows
 /// \throw std::length_error if \f$ n > \f$ `max_size()`
 void reserve( std::size_t n );

 /// the most pairs that a table can hold, those of the largest number of
 /// groups whose places have a size in bytes that a `std::ptrdiff_t` holds
 /// (since 0.2.0)
 [[nodiscard]] std::size_t max_size( void ) const;

 /// removes all the pairs, keeping the places
 void clear( void );

 /// `f( k , v )` on the pairs, place after place
 template< class F >
 void forEach( F && f ) const;

 /// `f( k , v )` on the pairs, place after place, \f$ v \f$ to change in
 /// place
 template< class F >
 void forEach( F && f );

 /// exchanges the contents with `other` in \f$ O( 1 ) \f$, and the
 /// allocators if they propagate on a swap
 /// \pre the allocators are equal, if they do not propagate
 void swap( FlatHashTable & o ) noexcept( detail::swapNoexcept< A > );

/*------------------------- THE STANDARD INTERFACE -------------------------*/

 // a constant view of the pairs ( key , value ), in the order of the
 // places, bidirectional (forward with Boost); a removal invalidates only
 // the iterators on the removed pair, an insertion that rebuilds the table
 // all of them

 /// the type of the items, for the standard library
 using value_type = std::pair< K , V >;
 /// the type of the keys
 using key_type = K;
 /// the type of the values
 using mapped_type = V;
 /// the type of the sizes
 using size_type = std::size_t;
 /// the type of the distances between two iterators
 using difference_type = std::ptrdiff_t;
 /// a reference to an item
 using reference = PairRef< const K & , const V & >;
 /// a constant reference to an item
 using const_reference = PairRef< const K & , const V & >;

 /// the iterator on the full places [see below]
 class const_iterator;

 /// the iterator on the items
 using iterator = const_iterator;

 /// the type of the allocator
 using allocator_type = A;

 /// the allocator of the places
 [[nodiscard]] allocator_type get_allocator( void ) const;

 /// the iterator on the first item
 [[nodiscard]] const_iterator begin( void ) const;
 /// the iterator past the last item
 [[nodiscard]] const_iterator end( void ) const;
 /// the constant iterator on the first item
 [[nodiscard]] const_iterator cbegin( void ) const { return( begin() ); }
 /// the constant iterator past the last item
 [[nodiscard]] const_iterator cend( void ) const { return( end() ); }

 /// removes the pair of `it`, and returns the iterator on the next one
 /// \pre `it` is on a pair of the table
 ADS_LEVEL_TAG const_iterator erase( const_iterator it );

 /// removes the key \f$ k \f$ as `remove( k )`; 1 if it was there, 0
 /// otherwise (since 0.2.0)
 size_type erase( const K & k );

 /// the number of pairs of the key \f$ k \f$, 1 or 0 (since 0.2.0)
 [[nodiscard]] size_type count( const K & k ) const;

 /// true if the hash and the equality both declare `is_transparent`, so
 /// that the searches take a key of any type that both take, as those of
 /// the unordered containers of C++20 (since 0.2.0)
 static constexpr bool TRANSPARENT = detail::TransparentHashEq< H , Eq >;

 /// `find( k )` for a key \f$ q \f$ of another type, with no `K` built
 /// from it: the hash of \f$ q \f$ is that of the key equal to it (since
 /// 0.2.0)
 template< class Q >
  requires( TRANSPARENT )
 [[nodiscard]] ADS_FLAT_INLINE const V * find( const Q & q ) const {
  const Slot * s = locate( mix( q ) , q );
  return( s ? &s->kv.second : nullptr );
  }

 /// `find( k )`, to change in place, for a key \f$ q \f$ of another type
 /// (since 0.2.0)
 template< class Q >
  requires( TRANSPARENT )
 [[nodiscard]] ADS_FLAT_INLINE V * find( const Q & q ) {
  return( const_cast< V * >( std::as_const( *this ).find( q ) ) );
  }

 /// `lookup( k )` for a key \f$ q \f$ of another type (since 0.2.0)
 template< class Q >
  requires( TRANSPARENT )
 [[nodiscard]] std::optional< V > lookup( const Q & q ) const {
  const V * v = find( q );
  return( v ? std::optional< V >( *v ) : std::nullopt );
  }

 /// `contains( k )` for a key \f$ q \f$ of another type (since 0.2.0)
 template< class Q >
  requires( TRANSPARENT )
 [[nodiscard]] bool contains( const Q & q ) const {
  return( find( q ) != nullptr );
  }

 /// `count( k )` for a key \f$ q \f$ of another type (since 0.2.0)
 template< class Q >
  requires( TRANSPARENT )
 [[nodiscard]] size_type count( const Q & q ) const {
  return( contains( q ) ? 1 : 0 );
  }

 /// the value of the key \f$ k \f$, built by default if \f$ k \f$ was
 /// not there, as `*try_emplace( k ).first` (since 0.2.0)
 V & operator[]( const K & k );

 /// as `operator[]( k )`, moving the key (since 0.2.0)
 V & operator[]( K && k );

 /// as `insert( k , v )`, the value built or assigned from \f$ v \f$ of
 /// any type: the value of \f$ k \f$ and true if \f$ k \f$ was not there,
 /// as `try_emplace()` (since 0.2.0)
 template< class M >
 std::pair< V * , bool > insert_or_assign( const K & k , M && v );

 /// as `insert_or_assign( k , v )`, moving the key (since 0.2.0)
 template< class M >
 std::pair< V * , bool > insert_or_assign( K && k , M && v );

 /// the pair built from `a` inserted if its key is not there, else
 /// dropped: the value of its key and true if it was inserted, as
 /// `try_emplace()` (since 0.2.0)
 template< class... Args >
 std::pair< V * , bool > emplace( Args &&... a );

 /// the pairs of `o` whose keys are not here, moved here and removed
 /// from `o`, the others left in `o`; if an insertion throws, the pairs
 /// moved so far stay here and the others in `o` (since 0.2.0)
 void merge( FlatHashTable & o );

 /// as `merge( o )` (since 0.2.0)
 void merge( FlatHashTable && o ) { merge( o ); }

 /// the table rebuilt, also of the same size, with at least \f$ n \f$
 /// places and room for its pairs, the fewest groups that do: the places
 /// counted go away, and `rehash( 0 )` gives a table with no pair the
 /// memory of its places back (since 0.2.0)
 /// \throw std::length_error if \f$ n > \f$ the places of `max_size()`
 void rehash( size_type n );

 /// the number of places, as `capacity()` (since 0.2.0)
 [[nodiscard]] size_type bucket_count( void ) const { return( capacity() ); }

 /// the load factor, as `load()` (since 0.2.0)
 [[nodiscard]] float load_factor( void ) const { return( float( load() ) ); }

 /// the largest load factor, \f$ 7 / 8 \f$ (since 0.2.0)
 [[nodiscard]] float max_load_factor( void ) const { return( 0.875f ); }

 /// no effect: the largest load factor is \f$ 7 / 8 \f$, as in Boost
 /// (since 0.2.0)
 void max_load_factor( float ) { }

/*--------------------------------------------------------------------------*/
 private:
 static constexpr std::uint8_t EMPTY = 0;  ///< a place never used
 static constexpr std::size_t GROUP = 16;  ///< the bytes of a group
 static constexpr std::size_t SLOTS = 15;  ///< the places of a group
 static constexpr std::size_t OVER = 15;   ///< the byte of overflow

 /// the control bytes of the 15 places of a group and its byte of overflow
 struct alignas( 16 ) Group
 {
  std::uint8_t c[ GROUP ];  ///< the control bytes and the overflow
  };

 /// the places of a group whose control bytes satisfy a test, the bit j
 /// for the place j
 using Mask = std::uint32_t;
 static constexpr int STRIDE = 0;  ///< log2 of the bits of j

 /// the mask of the place 0 alone
 static constexpr Mask FIRST = Mask( 1 ) << ( ( 1 << STRIDE ) - 1 );

 /// a place, whose pair lives only while its control byte is full
 union Slot
 {
  /// no pair built
  Slot( void ) { }
  /// no pair destroyed: the table does it
  ~Slot() { }
  std::pair< K , V > kv;  ///< the pair
  };

 /// the alignment of the slots, at least a line of cache, so that no
 /// slot of 16 , 32 or 64 bytes straddles two lines
 static constexpr std::size_t ALIGN = alignof( Slot ) > 64 ? alignof( Slot )
							   : 64;

 /// the most groups whose control bytes share the block of memory of the
 /// slots: a small table, rebuilt often as it grows, then calls the
 /// allocator once per rebuild, as Boost does, while a large one keeps its
 /// slots in a block of their own, a size that the allocator recycles
 static constexpr std::size_t JOIN = 4096;

 /// the bytes of the \f$ 15 G \f$ slots of \f$ G \f$ groups, rounded up to
 /// `ALIGN`, where their groups of control bytes begin if \f$ G \le \f$
 /// `JOIN`
 [[nodiscard]] static std::size_t offset( std::size_t G );

 /// the \f$ 15 G \f$ slots of \f$ G \f$ groups, aligned to `ALIGN`, no pair
 /// built, and in \f$ c \f$ their \f$ G + 1 \f$ groups, aligned to `ALIGN`,
 /// all empty with their overflow 0 but the last, the sentinel [see
 /// `const_iterator`]: after the slots in the same block of memory if
 /// \f$ G \le \f$ `JOIN`, in a block of their own otherwise
 [[nodiscard]] static Slot * allocate( std::size_t G , Group *& c );

 /// frees the slots \f$ s \f$ and the groups \f$ c \f$ of
 /// `allocate( G , c )`
 static void deallocate( Slot * s , Group * c , std::size_t G ) noexcept;

 /// whether the places come from `operator new`, as with no allocator
 static constexpr bool STD = detail::isStdAllocator< A >;

 /// a line of the places, the unit of the allocator
 struct alignas( ALIGN ) Line
 {
  unsigned char b[ ALIGN ];  ///< its bytes
  };

 /// the allocator of the lines
 using LineAlloc = detail::RebindAlloc< A , Line >;

 /// the lines of \f$ b \f$ bytes
 [[nodiscard]] static std::size_t lines( std::size_t b ) {
  return( ( b + ALIGN - 1 ) / ALIGN );
  }

 /// `allocate( G , c )`, from the allocator of the table, if it is not a
 /// `std::allocator`
 Slot * obtain( std::size_t G , Group *& c );

 /// `deallocate( s , c , G )`, to the allocator of the table, if it is not
 /// a `std::allocator`
 void yield( Slot * s , Group * c , std::size_t G ) noexcept;

 /// the places and the pairs of `o` copied, on the allocator of the table,
 /// as by the copy constructor
 void copy( const FlatHashTable & o );

 /// the hash taken as it is, if it declares `is_avalanching` on 64 bits
 /// [see `detail::kAvalanching64`]
 static constexpr bool AVALANCHING = detail::kAvalanching64< H , K >;

 /// the 2 groups of a place-less table, all empty, their overflow 0, and
 /// its sentinel; never written
 inline static Group s_none[ 3 ] = { {} , {} , { { 1 } } };

 /// the mixed hash of \f$ k \f$, a key or one of another type that the
 /// hash takes [see the file]
 template< class Q >
 [[nodiscard]] std::uint64_t mix( const Q & k ) const;

 /// the fingerprint of a mixed hash, never `EMPTY`, in each of 4 bytes
 [[nodiscard]] static std::uint32_t tag( std::uint64_t x );

 /// the bit of a mixed hash in the bytes of overflow, one of 8
 [[nodiscard]] static std::uint8_t bit( std::uint64_t x );

 /// the first group of a mixed hash
 [[nodiscard]] std::size_t home( std::uint64_t x ) const;

 /// the places of the group \f$ c \f$ whose control byte is the fingerprint
 /// \f$ t \f$ [see `tag()`], exactly
 [[nodiscard]] static Mask match( const Group & c , std::uint32_t t );

 /// the empty places of the group \f$ c \f$
 [[nodiscard]] static Mask empties( const Group & c );

 /// the full places of the group \f$ c \f$
 [[nodiscard]] static Mask fulls( const Group & c );

 /// the place \f$ j \f$ of the lowest bit of a mask
 [[nodiscard]] static std::size_t lowest( Mask m );

 // the broadword matching, declared whatever ADS_FLAT_SIMD, so that the
 // class is the same in every unit [see Abi.h]

 /// the 8 bytes from \f$ c \f$, the byte \f$ c[ j ] \f$ in the bits
 /// \f$ 8 j \f$ to \f$ 8 j + 7 \f$
 [[nodiscard]] static std::uint64_t word( const std::uint8_t * c );

 /// the bit \f$ 8 j + 7 \f$ for each byte \f$ j \f$ of \f$ w \f$ that is 0,
 /// exactly
 [[nodiscard]] static std::uint64_t zeros( std::uint64_t w );

 /// the bits \f$ 8 j + 7 \f$ of \f$ z \f$ gathered in the bits \f$ j \f$
 [[nodiscard]] static Mask gather( std::uint64_t z );

 /// the control byte of the place \f$ i \f$, the place \f$ j \f$ of the
 /// group \f$ i / 16 \f$
 [[nodiscard]] std::uint8_t & ctrl( std::size_t i ) const;

 /// the slot of the place \f$ i \f$
 [[nodiscard]] Slot * slot( std::size_t i ) const;

 /// the place of \f$ k \f$, whose mixed hash is \f$ x \f$, nil if \f$ k \f$
 /// is not there; \f$ k \f$ a key or one of another type that the
 /// equality takes
 template< class Q >
 [[nodiscard]] Slot * locate( std::uint64_t x , const Q & k ) const;

 /// the place of \f$ k \f$ among the places \f$ m \f$ of the group \f$ g \f$,
 /// those whose fingerprint matches, nil if \f$ k \f$ is not there
 template< class Q >
 [[nodiscard]] Slot * scan( std::size_t g , Mask m , const Q & k ) const;

 /// a key of type \f$ Q \f$ passed out of line: by value if it is a small
 /// trivial type and not an array, so that the common path never stores it
 /// to memory to take its address
 template< class Q >
 using ArgOf = std::conditional_t< std::is_trivially_copyable_v< Q > &&
				     ! std::is_array_v< Q > &&
				     ( sizeof( Q ) <= 2 * sizeof( void * ) ) ,
				   Q , const Q & >;

 /// `locate( x , k )` past the first group \f$ g \f$ of \f$ x \f$, whose
 /// overflow has the bit of \f$ x \f$
 template< class Q >
 ADS_FLAT_NOINLINE Slot * further( std::uint64_t x , std::size_t g ,
				   ArgOf< Q > k ) const;

 /// the first empty place of the inspection of \f$ x \f$, the bit of
 /// \f$ x \f$ set in the overflow of the full groups before it
 std::size_t claim( std::uint64_t x );

 /// the insertion of a pair, the key and the value forwarded
 template< class KK , class VV >
 bool put( KK && k , VV && v );

 /// the search of \f$ k \f$ and, if it is not there, the insertion of
 /// the pair of \f$ k \f$ and the value built from `a`; if it is there,
 /// its value assigned from `a` (a single value) when `Assign`; the value
 /// and true if \f$ k \f$ was not there
 template< bool Assign , class KK , class... Args >
 ADS_LEVEL_TAG std::pair< V * , bool > place( KK && k , Args &&... a );

 /// the table rebuilt for one more pair, the pair of \f$ k \f$ and the
 /// value built from `a`, of mixed hash \f$ x \f$, built in the new
 /// places before the old pairs move; its slot
 template< class KK , class... Args >
 ADS_FLAT_NOINLINE Slot * grow( std::uint64_t x , KK && k , Args &&... a );

 /// empties the place \f$ i \f$, whose pair is destroyed
 void drop( std::size_t i );

 /// `f_deleted` set to `deleted()`; true if the table has room for
 /// `f_cap` / 16
 /// more pairs or places counted before the next recount, false if it is
 /// to be rebuilt
 ADS_FLAT_NOINLINE bool recount( void );

 /// the group \f$ c \f$ with the control byte of its place \f$ j \f$
 /// `EMPTY`, written whole at the address of \f$ c \f$ [see `remove()`]
 static void vacate( Group & c , std::size_t j );

 /// the table rebuilt with \f$ G \f$ groups, a power of 2 at least 2,
 /// `first( o )` called on the new table `o` before the pairs move there
 template< class F >
 void rebuild( std::size_t G , F && first );

 /// the groups for \f$ n \f$ pairs, 0 or a power of 2 at least 2
 /// \throw std::length_error if \f$ n > \f$ `max_size()`
 [[nodiscard]] static std::size_t groups( std::size_t n );

 /// the most groups, a power of 2, whose places and control bytes have a
 /// size in bytes that a `std::ptrdiff_t` holds
 [[nodiscard]] static constexpr std::size_t mostGroups( void );

 /// at most \f$ 7 / 8 \f$ of \f$ m \f$ places, the most that can be full or
 /// counted
 [[nodiscard]] static constexpr std::size_t bound( std::size_t m );

 /// `f( i )` on each full place \f$ i \f$, group after group
 template< class F >
 void each( F && f ) const;

 /// `f( s )` on the slot \f$ s \f$ of each full place, group after group,
 /// by the slot of the place 0 of each group and the lane of the place
 template< class F >
 void eachSlot( F && f ) const;

 /// destroys the pairs, unless `pairs` is false (they were destroyed
 /// already), and frees the places
 void release( bool pairs = true ) noexcept;

 /// each pair found by the inspection of its key, the count right and at
 /// most \f$ 7 / 8 \f$ of the places full or deleted; on more than 1024
 /// places only the pairs on the inspection of the mixed hash \f$ x \f$, up
 /// to its first group whose overflow lacks the bit of \f$ x \f$
 [[nodiscard]] bool consistent( std::uint64_t x ) const;

 Group * f_ctrl = s_none;  ///< the groups of control bytes
 Slot * f_slot = nullptr;  ///< the places, 15 per group
 std::size_t f_cap = 0;    ///< the number of places
 std::size_t f_mask = 0;   ///< the groups - 1
 int f_shift = 63;         ///< 64 - log2 of the groups
 std::size_t f_max = 0;    ///< `bound( f_cap )`
 std::size_t f_size = 0;   ///< the full places
 /// a bound of `deleted()` [see `recount()`]
 std::size_t f_deleted = 0;
 H f_h;    ///< the hash of the keys
 Eq f_eq;  ///< the equality of the keys

/*--------------------------------------------------------------------------*/
 public:
 /// the iterator on the full places, by its group, the slot of the first
 /// place of the group and the mask of the full places of the group from
 /// its own on, the lowest bit its place: a step clears that bit and
 /// keeps the places still full in the control bytes, so that the next
 /// place depends on the previous one by two operations on the mask and
 /// a place emptied meanwhile is skipped; past the group it skips the
 /// empty groups whole, up to a sentinel group after the last, whose byte 0
 /// is full and whose first place is the end, so that a step tests no
 /// bound
 class const_iterator
 {
  public:
  /// the type of the items, for the standard library
  using value_type = std::pair< K , V >;
  /// a reference to an item
  using reference = PairRef< const K & , const V & >;
  /// the type of the distances between two iterators
  using difference_type = std::ptrdiff_t;
  /// the concept of the iterator, for C++20
  using iterator_concept = std::bidirectional_iterator_tag;
  /// the category of the iterator
  using iterator_category = std::input_iterator_tag;

  /// an iterator on no table
  const_iterator( void ) = default;

  /// the pair of the place
  reference operator*( void ) const {
   const auto & kv = f_b[ lowest( f_m ) ].kv;
   return( reference( kv.first , kv.second ) );
   }

  /// to the next full place
  ///
  /// In pseudocode (beyond the book), \f$ M \f$ the mask of the full places
  /// of the group \f$ g \f$ from the current one on, its lowest bit the
  /// current place:
  /// \f[
  /// \class{pseudocode}{\begin{array}{r@{\quad}l}
  /// 1 & \textbf{procedure}\ \mathrm{next}() \cr
  /// 2 & \quad M \gets M \land ( M - 1 ) \land \text{the full places of }
  ///     g\quad \triangleright\ \text{the lowest bit cleared} \cr
  /// 3 & \quad \textbf{if}\ M = 0\ \textbf{then}\ \text{go to the first full }
  ///     \text{place of the groups after } g \text{, maybe the sentinel}
  /// \end{array}}
  /// \f]
  const_iterator & operator++( void ) {
   f_m &= ( f_m - 1 ) & fulls( *f_g );
   if( ! f_m ) [[unlikely]]
    forward();
   return( *this );
   }

  /// to the previous full place
  const_iterator & operator--( void );

  /// to the next full place, returning the iterator before the step
  const_iterator operator++( int ) {
   auto t = *this;
   ++*this;
   return( t );
   }

  /// to the previous full place, returning the iterator before the step
  const_iterator operator--( int ) {
   auto t = *this;
   --*this;
   return( t );
   }

  /// equal on the same place
  bool operator==( const const_iterator & o ) const {
   return( f_b + lowest( f_m ) == o.f_b + lowest( o.f_m ) );
   }

  private:
  friend class FlatHashTable;

  /// on the place of the lowest bit of \f$ m \f$ in the group \f$ g \f$,
  /// whose first slot is \f$ b \f$
  const_iterator( const Group * g , const Slot * b , Mask m )
      : f_g( g ) , f_b( b ) , f_m( m ) { }

  /// to the first full place of the groups after `f_g`, maybe the sentinel
  void forward( void );

  const Group * f_g = nullptr;  ///< the group of the place
  const Slot * f_b = nullptr;   ///< the slot of the place 0 of `f_g`
  Mask f_m = FIRST;             ///< the full places from this one on

  };  // end( class const_iterator )

 };  // end( class FlatHashTable )

#if ADS_FLATHASH_BOOST
/// the hash table with no observers on the places of
/// `boost::unordered_flat_map`, with the operations of the table above
template< class K , class V , class H , class Eq , class A >
class FlatHashTable< K , V , H , Eq , A , BoostPlaces >
    : private detail::AllocHolder< std::allocator< char > >
{
 using Holder = detail::AllocHolder< std::allocator< char > >;
/*--------------------------------------------------------------------------*/
 public:
 // the operations of the table on the places of ADS [see above]
 using Key = K;    ///< the type of the keys
 using Value = V;  ///< the type of the values
 explicit FlatHashTable( std::size_t n = 0 , H h = H() , Eq eq = Eq() );
 FlatHashTable( std::size_t n , H h , Eq eq , const A & alloc );
 explicit FlatHashTable( const A & alloc )
     : FlatHashTable( 0 , H() , Eq() , alloc ) { }
 FlatHashTable( const FlatHashTable & o );
 FlatHashTable( const FlatHashTable & o , const A & alloc );
 FlatHashTable( FlatHashTable && o ) noexcept;
 FlatHashTable( FlatHashTable && o , const A & alloc );
 FlatHashTable & operator=( FlatHashTable o ) noexcept
  requires detail::alwaysEqualAlloc< A >;
 FlatHashTable & operator=( const FlatHashTable & o )
  requires( ! detail::alwaysEqualAlloc< A > );
 FlatHashTable & operator=( FlatHashTable && o )
  requires( ! detail::alwaysEqualAlloc< A > );
 ~FlatHashTable();

/*--------------------------------------------------------------------------*/
 [[nodiscard]] std::optional< V > lookup( const K & k ) const;
 [[nodiscard]] const V * find( const K & k ) const;
 [[nodiscard]] V * find( const K & k );
 ADS_LEVEL_TAG bool insert( const K & k , const V & v );
 ADS_LEVEL_TAG bool insert( K && k , V && v );
 template< class... Args >
 ADS_LEVEL_TAG std::pair< V * , bool > try_emplace( const K & k ,
						    Args &&... a );
 template< class... Args >
 ADS_LEVEL_TAG std::pair< V * , bool > try_emplace( K && k , Args &&... a );
 ADS_LEVEL_TAG bool remove( const K & k );
 [[nodiscard]] bool contains( const K & k ) const;
 [[nodiscard]] std::size_t size( void ) const;
 [[nodiscard]] bool empty( void ) const;
 [[nodiscard]] std::size_t capacity( void ) const;
 [[nodiscard]] double load( void ) const;
 [[nodiscard]] std::size_t deleted( void ) const;
 void reserve( std::size_t n );
 [[nodiscard]] std::size_t max_size( void ) const;
 void clear( void );
 template< class F >
 void forEach( F && f ) const;
 template< class F >
 void forEach( F && f );
 void swap( FlatHashTable & o ) noexcept( detail::swapNoexcept< A > );

/*------------------------- THE STANDARD INTERFACE -------------------------*/
 // a constant view of the pairs ( key , value ), in the order of the
 // places, bidirectional (forward with Boost); a removal invalidates only
 // the iterators on the removed pair, an insertion that rebuilds the table
 // all of them
 using value_type = std::pair< K , V >;
 using key_type = K;
 using mapped_type = V;
 using size_type = std::size_t;
 using difference_type = std::ptrdiff_t;
 using reference = PairRef< const K & , const V & >;
 using const_reference = PairRef< const K & , const V & >;
 class const_iterator;
 using iterator = const_iterator;
 using allocator_type = A;
 [[nodiscard]] allocator_type get_allocator( void ) const;
 [[nodiscard]] const_iterator begin( void ) const;
 [[nodiscard]] const_iterator end( void ) const;
 [[nodiscard]] const_iterator cbegin( void ) const { return( begin() ); }
 [[nodiscard]] const_iterator cend( void ) const { return( end() ); }
 ADS_LEVEL_TAG const_iterator erase( const_iterator it );
 size_type erase( const K & k ) { return( remove( k ) ? 1 : 0 ); }
 [[nodiscard]] size_type count( const K & k ) const {
  return( f_map.count( k ) );
  }
 static constexpr bool TRANSPARENT = detail::TransparentHashEq< H , Eq >;
 template< class Q >
  requires( TRANSPARENT )
 [[nodiscard]] const V * find( const Q & q ) const {
  const auto it = f_map.find( q );
  return( it == f_map.end() ? nullptr : &it->second );
  }
 template< class Q >
  requires( TRANSPARENT )
 [[nodiscard]] V * find( const Q & q ) {
  const auto it = f_map.find( q );
  return( it == f_map.end() ? nullptr : &it->second );
  }
 template< class Q >
  requires( TRANSPARENT )
 [[nodiscard]] std::optional< V > lookup( const Q & q ) const {
  const V * v = find( q );
  return( v ? std::optional< V >( *v ) : std::nullopt );
  }
 template< class Q >
  requires( TRANSPARENT )
 [[nodiscard]] bool contains( const Q & q ) const {
  return( f_map.contains( q ) );
  }
 template< class Q >
  requires( TRANSPARENT )
 [[nodiscard]] size_type count( const Q & q ) const {
  return( f_map.count( q ) );
  }
 V & operator[]( const K & k ) { return( f_map[ k ] ); }
 V & operator[]( K && k ) { return( f_map[ std::move( k ) ] ); }
 template< class M >
 std::pair< V * , bool > insert_or_assign( const K & k , M && v ) {
  const auto [ it , fresh ] =
    f_map.insert_or_assign( k , std::forward< M >( v ) );
  return( std::pair( &it->second , fresh ) );
  }
 template< class M >
 std::pair< V * , bool > insert_or_assign( K && k , M && v ) {
  const auto [ it , fresh ] =
    f_map.insert_or_assign( std::move( k ) , std::forward< M >( v ) );
  return( std::pair( &it->second , fresh ) );
  }
 template< class... Args >
 std::pair< V * , bool > emplace( Args &&... a ) {
  const auto [ it , fresh ] = f_map.emplace( std::forward< Args >( a )... );
  return( std::pair( &it->second , fresh ) );
  }
 void merge( FlatHashTable & o ) { f_map.merge( o.f_map ); }
 void merge( FlatHashTable && o ) { f_map.merge( o.f_map ); }
 void rehash( size_type n ) {
  if( n > f_map.max_size() )
   throw( std::length_error( "FlatHashTable::rehash: more places than "
			     "max_size() needs" ) );
  f_map.rehash( n );
  }
 [[nodiscard]] size_type bucket_count( void ) const {
  return( f_map.bucket_count() );
  }
 [[nodiscard]] float load_factor( void ) const {
  return( f_map.load_factor() );
  }
 [[nodiscard]] float max_load_factor( void ) const {
  return( f_map.max_load_factor() );
  }
 void max_load_factor( float ) { }

/*--------------------------------------------------------------------------*/
 private:
 /// the map of Boost
 using Map = boost::unordered_flat_map<
   K , V , H , Eq , detail::RebindAlloc< A , std::pair< const K , V > > >;

 /// the maximum load of Boost on its places with no removal: all of them
 /// up to 29, \f$ 7 / 8 \f$ of them beyond
 [[nodiscard]] std::size_t fullLoad( void ) const;

 Map f_map;  ///< the pairs

/*--------------------------------------------------------------------------*/
 public:
 /// the iterator of the map of Boost, forward, on the pairs as constant
 /// pairs of references
 class const_iterator
 {
  public:
  /// the type of the items, for the standard library
  using value_type = std::pair< K , V >;
  /// a reference to an item
  using reference = PairRef< const K & , const V & >;
  /// the type of the distances between two iterators
  using difference_type = std::ptrdiff_t;
  /// the concept of the iterator, for C++20
  using iterator_concept = std::forward_iterator_tag;
  /// the category of the iterator
  using iterator_category = std::input_iterator_tag;

  /// an iterator on no table
  const_iterator( void ) = default;

  /// the pair of the place
  reference operator*( void ) const {
   return( reference( f_i->first , f_i->second ) );
   }

  /// to the next pair
  const_iterator & operator++( void ) {
   ++f_i;
   return( *this );
   }

  /// to the next pair, returning the iterator before the step
  const_iterator operator++( int ) {
   auto t = *this;
   ++f_i;
   return( t );
   }

  /// equal on the same place
  bool operator==( const const_iterator & o ) const {
   return( f_i == o.f_i );
   }

  private:
  friend class FlatHashTable;

  /// on the pair of `i`
  explicit const_iterator( typename Map::const_iterator i ) : f_i( i ) { }

  typename Map::const_iterator f_i;  ///< the place

  };  // end( class const_iterator )

 };  // end( class FlatHashTable )
#endif

/// removes the pairs \f$ ( k , v ) \f$ of \f$ t \f$ for which
/// \f$ p( ( k , v ) ) \f$ is true, the pair given as by the iterators; the
/// number of pairs removed, as `std::erase_if()` (since 0.2.0)
template< class K , class V , class H , class Eq , class A , class Policy ,
	  class Pred >
typename FlatHashTable< K , V , H , Eq , A , Policy >::size_type
erase_if( FlatHashTable< K , V , H , Eq , A , Policy > & t , Pred p );

/*--------------------------------------------------------------------------*/

}  // end( namespace ADS )

/*--------------------------------------------------------------------------*/
/*-------------------------- IMPLEMENTATION --------------------------------*/
/*--------------------------------------------------------------------------*/

#include "ADS/dictionary/impl/FlatHashTable.tpp"

/*--------------------------------------------------------------------------*/

#endif /* FlatHashTable.h included */

/*--------------------------------------------------------------------------*/
/*------------------------ End File FlatHashTable.h ------------------------*/
/*--------------------------------------------------------------------------*/
