/*--------------------------------------------------------------------------*/
/*--------------------------- File DenseHashMap.h --------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * A hash map whose pairs lie in a dense vector, beyond the book: the pairs
 * \f$ ( \mathit{key} , \mathit{value} ) \f$ are the elements
 * \f$ 0 , \ldots , n - 1 \f$ of a vector, in the order of their insertions
 * up to the removals, and a separate index of open addressing maps a key to
 * the position of its pair in the vector. A visit of the pairs is then a
 * scan of \f$ n \f$ contiguous pairs, with no empty place in between, and the
 * index is rebuilt from the vector without moving a pair; the price is one
 * more access per search (the index, then the pair) and iterators that an
 * insertion or a removal may invalidate, as for a vector [see
 * `FlatHashTable.h` for the table whose pairs never move].
 *
 * The index is made of groups of one line of cache, 64 bytes: 16 control
 * bytes, of which the first 12 are those of the 12 places of the group,
 * empty (0) or full, in which case the byte is a fingerprint of 8 bits of
 * the hash of the key, never 0, and the 16th is a byte of overflow, and 12
 * positions of 32 bits in the vector. The control bytes are compared with
 * the fingerprint of a key all at once, by the vectors of Highway or by
 * broadword operations as in `FlatHashTable`, and the positions of the
 * places that match are in the same line, so that a search costs one miss
 * in the index and one in the vector. The hash is mixed as in
 * `FlatHashTable`: the top bits give the first group, the low 8 bits the
 * fingerprint and the bits 8 to 10 the bit of the key in the bytes of
 * overflow; the \f$ G \f$ groups, a
 * power of 2, are inspected in the triangular order
 * \f$ g_i = ( g_0 + i ( i + 1 ) / 2 ) \bmod G \f$, an insertion that goes
 * past a full group sets in its byte of overflow the bit of its key, and a
 * search stops at the first group whose overflow lacks the bit of its key.
 *
 * A removal empties the place of the key in the index and moves the last
 * pair of the vector into the position left free (a swap with the last
 * and a pop), so that the vector stays dense: the place of the last pair in
 * the index is found by the inspection of its key, comparing the positions
 * and not the keys, and takes the new position. The place emptied is
 * written as a whole group, at an address that depends only on the hash,
 * so that the loads of the next operations need not wait for the control
 * bytes [see `FlatHashTable.h`]. A place emptied in a group with some
 * overflow still counts as full until the next rebuild, while one emptied
 * in a group with none is free at once; since only a full group gets some
 * overflow, the places counted are exactly those emptied in groups with
 * some, one more per removal there and one less per insertion there, with
 * no scan of the groups, and when the full places and the counted ones
 * reach \f$ 7 m / 8 \f$ of the \f$ m \f$ places the index is rebuilt,
 * twice as large if the pairs exceed half of \f$ 7 m / 8 \f$. A rebuild
 * reads the keys in the vector in order, hashes them again and fills the
 * new groups, each in the order of its places; so each operation costs
 * \f$ O( 1 ) \f$ expected amortized time, with the expected number of groups
 * inspected by a search bounded by a constant for a load at most
 * \f$ 7 / 8 \f$ and a hash that behaves as random.
 *
 * Space: 16 bytes per pair of 16 bytes in the capacity of the vector of
 * the pairs, which does not shrink (\f$ 16 n \f$ to about \f$ 32 n \f$
 * bytes with no removals, up to about \f$ 32 n^* \f$ after removals,
 * \f$ n^* \f$ the most pairs held), plus 64 bytes per 12 places of the
 * index, about \f$ 5.3 \f$ bytes per place, at a load
 * between \f$ 7 / 16 \f$ and \f$ 7 / 8 \f$ after the first growth.
 *
 * The iterators are those of the vector of the pairs, constant, in the
 * order of the positions; an insertion of a new key may move the vector
 * and invalidates them, a removal moves the last pair into the position
 * of the removed one, and an insertion of a key already there replaces its
 * value in place. `find()` gives a value to change in place, and
 * `try_emplace()` the value of a key found or inserted by one search, as
 * that of `std::unordered_map`. The keys and the values must be movable;
 * there are fewer than \f$ 2^{32} \f$ pairs.
 *
 * The map tells its changes through the subject policy `Policy` [see
 * `Modification.h`], `NoObservers` by default, with which every operation
 * compiles to the code of the plain map: `Inserted` by `insert()` and by
 * `try_emplace()` of a key that is not there (with the value built),
 * `Assigned` by `insert()` of a key that is there (the old and the new
 * value), `Erased` by `remove()` of a key that is there, told after the
 * removal with its value, `Cleared` by `clear()` and by a move from the
 * map, and `Rebuilt` by `swap()`, hence by an assignment, to the observers
 * of both maps, and at the end of a mute; the handle of an event is its
 * key. The writes through the pointers that `find()` and `try_emplace()`
 * give are not told, and an observer that needs them reads the value
 * again; a removal moves the last pair into the place of the removed one,
 * which is internal maintenance and is not told either, nor is a rebuild
 * of the index. An observer that refuses a change by `prepare()` leaves the
 * map as it was, and one that throws from `on()` of `Inserted` or
 * `Assigned` gets the change undone (the strong guarantee). A copy or a
 * move of a map has no observer, a map of static observers is not copied,
 * and a map with observers is assigned only when its allocators are all
 * equal (by the swap above).
 *
 * The pairs and the groups come from the allocator `A`, with the rules of
 * the standard [see `AllocatorAware.h`]; with the default one,
 * `std::allocator`, the groups come from `operator new` aligned to their
 * line, as they did before the map took an allocator.
 *
 * The contracts [see `Contract.h`]: after `insert()` the key is in the map
 * and after `remove()` it is not; the invariant is that each position of
 * the vector is held by exactly one full place of the index, reached by the
 * inspection of its key, and that the full places and the bound of those
 * counted stay at most \f$ 7 / 8 \f$ of the places; on an index of more than
 * 1024 places, only the inspection of the key of the operation is checked.
 * The operations are defined in `DenseHashMap.tpp`.
 *
 * \see D. E. Knuth, The Art of Computer Programming, vol. 3, Sorting and
 *      Searching, 2nd ed., Addison-Wesley, 1998, section 6.4 (open
 *      addressing, the multiplicative hashing)
 * \see M. Kulukundis, Designing a fast, efficient, cache-friendly hash
 *      table, step by step, CppCon 2017 (the control bytes and the groups)
 * \see J. M. Lopez Munoz, Inside boost::unordered_flat_map, 2022 (the
 *      groups with a byte of overflow, the mixing of the hash),
 *      https://bannalia.blogspot.com/2022/11/inside-boostunorderedflatmap.html
 * \see R. Hettinger, More compact dictionaries with faster iteration,
 *      python-dev, 2012, https://mail.python.org/pipermail/python-dev/
 *      2012-December/123028.html (the pairs in a dense vector apart from
 *      an index of positions, the layout of the dictionaries of CPython
 *      3.6)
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

#ifndef __ADS_DenseHashMap
 #define __ADS_DenseHashMap
/* self-identification: #endif constant */

/*--------------------------------------------------------------------------*/
/*------------------------------ INCLUDES ----------------------------------*/
/*--------------------------------------------------------------------------*/

#include "ADS/Abi.h"
#include "ADS/Contract.h"
#include "ADS/Modification.h"
#include "ADS/Portable.h"
#include "ADS/dictionary/FastHash.h"
#include "ADS/dictionary/FlatHashTable.h"
#include "ADS/memory/AllocatorAware.h"

#include <bit>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <functional>
#include <memory>
#include <new>
#include <optional>
#include <tuple>
#include <type_traits>
#include <utility>
#include <vector>

/*--------------------------------------------------------------------------*/
/*--------------------------- NAMESPACE ------------------------------------*/
/*--------------------------------------------------------------------------*/

namespace ADS
{

/*--------------------------------------------------------------------------*/
/*--------------------------- CLASS DenseHashMap ---------------------------*/
/*--------------------------------------------------------------------------*/

/// a hash map with its pairs in a dense vector and an index of positions,
/// its changes told through `Policy`
template< class K , class V , class H = DefaultHash< K > ,
	  class Eq = std::equal_to< K > ,
	  class A = std::allocator< std::pair< const K , V > > ,
	  class Policy = NoObservers >
class DenseHashMap
    : public mod::Observed< DenseHashMap< K , V , H , Eq , A , Policy > >
{

/*--------------------------------------------------------------------------*/
 public:
 using Key = K;    ///< the type of the keys
 using Value = V;  ///< the type of the values

 /// an insertion of a key, the key its handle
 using Inserted = mod::Inserted< K , K , V >;
 /// an erasure of a key, told after the removal
 using Erased = mod::Erased< K , K , V >;
 /// a change of the value of a key
 using Assigned = mod::Assigned< K , V >;

 /// the events: a key inserted or erased with its value, its value
 /// changed, the map emptied or rebuilt
 using modifications =
   mod::list< Inserted , Erased , Assigned , mod::Cleared , mod::Rebuilt >;
 /// the subject
 using Subject = typename Policy::template bind< modifications ,
						 DenseHashMap >;

 /// the empty map, with room for \f$ n \f$ pairs before it grows, its
 /// pairs and groups from `alloc`, the static observers `o...`
 template< class... O >
 explicit DenseHashMap( std::size_t n = 0 , H h = H() , Eq eq = Eq() ,
			const A & alloc = A() , O &... o );

 /// a copy of `other`, on the allocator that
 /// `select_on_container_copy_construction()` gives
 DenseHashMap( const DenseHashMap & o );

 /// a copy of `other`, on `alloc`
 DenseHashMap( const DenseHashMap & o , const A & alloc );

 /// the pairs of `o`, which is left empty, with no places
 DenseHashMap( DenseHashMap && o ) noexcept;

 /// the pairs of `o`, which is left empty, on `alloc`: moved one by one if
 /// the allocators are not equal
 DenseHashMap( DenseHashMap && o , const A & alloc );

 /// the assignment, by copy and swap, when the allocators are all equal
 DenseHashMap & operator=( DenseHashMap o ) noexcept
  requires detail::alwaysEqualAlloc< A >;

 /// the copy assignment, with the allocator of `o` if it propagates
 DenseHashMap & operator=( const DenseHashMap & o )
  requires( ! detail::alwaysEqualAlloc< A > && Subject::none )
 {
  return( detail::copyAssign( *this , o ) );
  }

 /// the move assignment: the memory of `o` if its allocator propagates or
 /// is equal, else its pairs moved one by one
 DenseHashMap & operator=( DenseHashMap && o )
  requires( ! detail::alwaysEqualAlloc< A > && Subject::none )
 {
  return( detail::moveAssign( *this , std::move( o ) ) );
  }

 /// frees the pairs and the groups
 ~DenseHashMap() = default;

/*--------------------------------------------------------------------------*/

 /// the value of the key \f$ k \f$, or nothing
 ///
 /// In pseudocode (the groups of Kulukundis and the overflow of Lopez Munoz,
 /// beyond the book), \f$ x \f$ the mixed hash of \f$ k \f$, \f$ t \f$ its
 /// fingerprint, \f$ \beta \f$ its bit of overflow and \f$ A \f$ the vector of
 /// the pairs:
 /// \f[
 /// \class{pseudocode}{\begin{array}{r@{\quad}l}
 /// 1 & \textbf{function}\ \mathrm{lookup}( k ) \cr
 /// 2 & \quad g \gets \text{the top bits of } x;\ i \gets 0 \cr
 /// 3 & \quad \textbf{loop} \cr
 /// 4 & \qquad \textbf{foreach}\ \text{place } j \text{ of the group } g
 ///     \text{ whose control byte is } t\ \textbf{do} \cr
 /// 5 & \qquad\quad \textbf{if}\ A[ g.\mathit{at}[ j ] ].\mathit{key} = k
 ///     \ \textbf{then return}\ A[ g.\mathit{at}[ j ] ].\mathit{value} \cr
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
 /// In pseudocode (beyond the book), the inspection of `lookup()`:
 /// \f[
 /// \class{pseudocode}{\begin{array}{r@{\quad}l}
 /// 1 & \textbf{function}\ \mathrm{insert}( k , v ) \cr
 /// 2 & \quad \textbf{if}\ k \text{ is there }\ \textbf{then}\ \text{give it }
 ///     \text{the value } v;\ \textbf{return false} \cr
 /// 3 & \quad \textbf{if}\ \text{the places full or counted reach }
 ///     7 m / 8\ \textbf{then}\ \text{rebuild the index} \cr
 /// 4 & \quad ( g , j ) \gets \text{the first empty place of the inspection,}
 ///     \text{ with } \beta \text{ set in the overflow of the full groups}
 ///     \text{ passed} \cr
 /// 5 & \quad \text{append } ( k , v ) \text{ to } A;
 ///     \ \text{the control byte } \text{of } j \gets t;\ g.\mathit{at}[ j ]
 ///     \gets |A| - 1 \cr
 /// 6 & \quad \textbf{return true}
 /// \end{array}}
 /// \f]
 /// \post \f$ k \f$ is in the map
 bool insert( const K & k , const V & v );

 /// as `insert( k , v )`, moving the key and the value
 bool insert( K && k , V && v );

 /// the value of the key \f$ k \f$, built from `a` if \f$ k \f$ was not
 /// there, and true in that case; a key already there keeps its value and
 /// `a` is not touched. The search is the one of `insert()`, so that a
 /// value read and then changed costs one inspection; the pointer is
 /// valid until the next insertion of a new key or removal
 /// \post \f$ k \f$ is in the map
 template< class... Args >
 std::pair< V * , bool > try_emplace( const K & k , Args &&... a );

 /// as `try_emplace( k , a )`, moving the key
 template< class... Args >
 std::pair< V * , bool > try_emplace( K && k , Args &&... a );

 /// removes the key \f$ k \f$, if it is there, moving the last pair into its
 /// position; true if it was
 ///
 /// In pseudocode (beyond the book), \f$ p \f$ the position of \f$ k \f$ in
 /// \f$ A \f$:
 /// \f[
 /// \class{pseudocode}{\begin{array}{r@{\quad}l}
 /// 1 & \textbf{function}\ \mathrm{remove}( k ) \cr
 /// 2 & \quad ( g , j ) \gets \text{the place of } k;\ \textbf{if}
 ///     \ \text{none } \textbf{then return false} \cr
 /// 3 & \quad p \gets g.\mathit{at}[ j ];\ \text{empty the place } j
 ///     \text{ of } g \cr
 /// 4 & \quad \textbf{if}\ p < |A| - 1\ \textbf{then} \cr
 /// 5 & \qquad \text{the place of } A[ |A| - 1 ]
 ///     \text{, by the inspection of } \text{its key, takes } p \cr
 /// 6 & \qquad A[ p ] \gets A[ |A| - 1 ] \cr
 /// 7 & \quad \text{remove the last pair of } A;\ \textbf{return true}
 /// \end{array}}
 /// \f]
 /// \post \f$ k \f$ is not in the map
 ADS_LEVEL_TAG bool remove( const K & k );

 /// true if the key \f$ k \f$ is there
 [[nodiscard]] bool contains( const K & k ) const;

 /// true if the hash and the equality both declare `is_transparent`, so
 /// that the searches take a key of any type that both take, as those of
 /// the unordered containers of C++20 (since 0.2.0)
 static constexpr bool TRANSPARENT = requires {
  typename H::is_transparent;
  typename Eq::is_transparent;
  };

 /// `find( k )` for a key \f$ q \f$ of another type, with no `K` built
 /// from it (since 0.2.0)
 template< class Q >
  requires( TRANSPARENT )
 [[nodiscard]] ADS_FLAT_INLINE const V * find( const Q & q ) const {
  const std::size_t p = locate( mix( q ) , q );
  return( p == ~std::size_t( 0 ) ? nullptr : &f_kv[ p ].second );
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

 /// the number \f$ n \f$ of pairs
 [[nodiscard]] std::size_t size( void ) const;

 /// true if there are no pairs
 [[nodiscard]] bool empty( void ) const;

 /// the number of places of the index, 12 times 0 or a power of 2 at
 /// least 2
 [[nodiscard]] std::size_t capacity( void ) const;

 /// the load factor \f$ n / m \f$ of the index, 0 with no places
 [[nodiscard]] double load( void ) const;

 /// the places of the index emptied by `remove()` in groups that some
 /// inspection went past, which count as full until the index is
 /// rebuilt; \f$ O( 1 ) \f$ time, the count kept by the operations
 [[nodiscard]] std::size_t deleted( void ) const;

 /// room for \f$ n \f$ pairs before the map grows
 void reserve( std::size_t n );

 /// removes all the pairs, keeping the places
 void clear( void );

 /// `f( k , v )` on the pairs, in the order of the vector
 template< class F >
 void forEach( F && f ) const;

 /// the pairs, in the order of the vector
 [[nodiscard]] const std::pair< K , V > * data( void ) const;

 /// exchanges the contents with `other` in \f$ O( 1 ) \f$, and the
 /// allocators if they propagate on a swap
 /// \pre the allocators are equal, if they do not propagate
 void swap( DenseHashMap & o ) noexcept( detail::swapNoexcept< A > );

/*--------------------------- THE OBSERVERS --------------------------------*/

 // subject(), attach() and detach(): those of mod::Observed

/*------------------------- THE STANDARD INTERFACE -------------------------*/

 // a constant view of the pairs, in the order of the vector, random
 // access; an insertion of a new key or a removal invalidates them

 /// the type of the items, for the standard library
 using value_type = std::pair< K , V >;
 /// the type of the sizes
 using size_type = std::size_t;
 /// the type of the distances between two iterators
 using difference_type = std::ptrdiff_t;
 /// a reference to an item
 using reference = const std::pair< K , V > &;
 /// a constant reference to an item
 using const_reference = const std::pair< K , V > &;
 /// the iterator on the items, constant
 using const_iterator =
   typename detail::AllocVector< A , std::pair< K , V > >::const_iterator;
 /// the iterator on the items
 using iterator = const_iterator;

 /// the type of the allocator
 using allocator_type = A;
 /// the allocator of the pairs and of the groups
 [[nodiscard]] allocator_type get_allocator( void ) const {
  return( allocator_type( f_kv.get_allocator() ) );
  }

 /// the iterator on the first item
 [[nodiscard]] const_iterator begin( void ) const { return( f_kv.cbegin() ); }
 /// the iterator past the last item
 [[nodiscard]] const_iterator end( void ) const { return( f_kv.cend() ); }
 /// the constant iterator on the first item
 [[nodiscard]] const_iterator cbegin( void ) const { return( begin() ); }
 /// the constant iterator past the last item
 [[nodiscard]] const_iterator cend( void ) const { return( end() ); }

/*--------------------------------------------------------------------------*/
 private:
 static constexpr std::uint8_t EMPTY = 0;        ///< a place never used
 static constexpr std::size_t SLOTS = 12;        ///< the places of a group
 static constexpr std::size_t OVER = 15;         ///< the byte of overflow
 static constexpr std::uint32_t PLACES = 0xFFF;  ///< the mask of the places

 /// a group, one line of cache: the control bytes of the 12 places, 3
 /// bytes never matched, the byte of overflow and the positions
 struct alignas( 64 ) Group
 {
  std::uint8_t c[ 16 ];       ///< the control bytes
  std::uint32_t at[ SLOTS ];  ///< the positions of the pairs
  };

 /// the places of a group whose control bytes satisfy a test, the bit j
 /// for the place j
 using Mask = std::uint32_t;

 /// the hash taken as it is, if it declares `is_avalanching` on 64 bits
 /// [see `detail::kAvalanching64`]
 static constexpr bool AVALANCHING = detail::kAvalanching64< H , K >;

 /// the groups of an index with no places, all empty, their overflow 0;
 /// never written
 inline static Group s_none[ 2 ] = {};

 /// the mixed hash of \f$ k \f$, a key or one of another type that the
 /// hash takes
 template< class Q >
 [[nodiscard]] std::uint64_t mix( const Q & k ) const;

 /// the bit of a mixed hash in the bytes of overflow, one of 8
 [[nodiscard]] static std::uint8_t bit( std::uint64_t x );

 /// the first group of a mixed hash
 [[nodiscard]] std::size_t home( std::uint64_t x ) const;

 /// the places of the group \f$ c \f$ whose control byte is the fingerprint
 /// \f$ t \f$ [see `detail::flatTags`], exactly
 [[nodiscard]] static Mask match( const Group & c , std::uint32_t t );

 /// the empty places of the group \f$ c \f$
 [[nodiscard]] static Mask empties( const Group & c );

 /// the group \f$ c \f$ with the control byte of its place \f$ j \f$
 /// `EMPTY`, written whole
 static void vacate( Group & c , std::size_t j );

 /// the position of \f$ k \f$, whose mixed hash is \f$ x \f$, in the
 /// vector, or -1; \f$ k \f$ a key or one of another type that the
 /// equality takes
 template< class Q >
 [[nodiscard]] std::size_t locate( std::uint64_t x , const Q & k ) const;

 /// a key of type \f$ Q \f$ passed out of line: by value if it is a small
 /// trivial type and not an array
 template< class Q >
 using ArgOf = std::conditional_t< std::is_trivially_copyable_v< Q > &&
				     ! std::is_array_v< Q > &&
				     ( sizeof( Q ) <= 2 * sizeof( void * ) ) ,
				   Q , const Q & >;

 /// the group and the place of \f$ k \f$ past the first group \f$ g \f$ of
 /// \f$ x \f$, whose overflow has the bit of \f$ x \f$; the group -1 if
 /// \f$ k \f$ is not there
 template< class Q >
 ADS_FLAT_NOINLINE std::pair< std::size_t , std::size_t >
 further( std::uint64_t x , std::size_t g , ArgOf< Q > k ) const;

 /// the first empty place of the inspection of \f$ x \f$, the bit of
 /// \f$ x \f$ set in the
 /// overflow of the full groups before it, as group * 16 + place
 std::size_t claim( std::uint64_t x );

 /// the place of the position \f$ p \f$, whose key has the mixed hash
 /// \f$ x \f$
 ADS_LEVEL_TAG std::uint32_t & holder( std::uint64_t x , std::size_t p );

 /// the insertion of a pair, the key and the value forwarded
 template< class KK , class VV >
 bool put( KK && k , VV && v );

 /// the search of \f$ k \f$ and, if it is not there, the insertion of
 /// the pair of \f$ k \f$ and the value built from `a`; if it is there,
 /// its value assigned from `a` (a single value) when `Assign`; the value
 /// and true if \f$ k \f$ was not there
 template< bool Assign , class KK , class... Args >
 ADS_LEVEL_TAG std::pair< V * , bool > place( KK && k , Args &&... a );

 /// `remove()` when nobody listens
 ADS_LEVEL_TAG bool removePlain( const K & k );

 /// the changes of `insert()`, `try_emplace()` and `remove()` when
 /// someone listens
 template< class KK , class VV >
 bool putTold( KK && k , VV && v );
 template< class KK , class... Args >
 std::pair< V * , bool > emplaceTold( KK && k ,
				     Args &&... a );  ///< as putTold()
 bool removeTold( const K & k );                      ///< as putTold()

 /// the changes when someone listens, out of the hot code
 template< class KK , class VV >
 ADS_TOLD_PATH bool putCold( KK && k , VV && v ) {
  return( putTold( std::forward< KK >( k ) , std::forward< VV >( v ) ) );
  }
 template< class KK , class... Args >
 ADS_TOLD_PATH std::pair< V * , bool > emplaceCold( KK && k , Args &&... a ) {
  return(
    emplaceTold( std::forward< KK >( k ) , std::forward< Args >( a )... ) );
  }
 ADS_TOLD_PATH bool removeCold( const K & k ) { return( removeTold( k ) ); }

 /// `Cleared` and `Rebuilt` to whoever wants them, with no audit
 void tellCleared( void ) noexcept;
 void tellRebuilt( void ) noexcept;  ///< as tellCleared()

 /// the place \f$ j \f$ of the position \f$ p \f$ emptied in the group
 /// \f$ g \f$, the last pair moved into \f$ p \f$
 void unlink( Group & g , std::size_t j , std::size_t p );

 /// the index rebuilt with \f$ G \f$ groups, a power of 2 at least 2, from
 /// the
 /// vector
 void rebuild( std::size_t G );

 /// the index rebuilt for one more pair, larger if needed
 ADS_FLAT_NOINLINE void grow( void );

 /// the groups for \f$ n \f$ pairs, 0 or a power of 2 at least 2
 [[nodiscard]] static std::size_t groups( std::size_t n );

 /// at most \f$ 7 / 8 \f$ of \f$ m \f$ places, the most that can be full or
 /// counted
 [[nodiscard]] static constexpr std::size_t bound( std::size_t m );

 /// each position held by one full place reached by the inspection of its
 /// key, the bound respected; past 1024 places only the inspection of
 /// \f$ x \f$
 [[nodiscard]] bool consistent( std::uint64_t x ) const;

 /// frees the groups
 struct Free
 {
  /// frees the groups \f$ g \f$
  void operator()( Group * g ) const noexcept;
  };

 /// whether the groups come from `operator new`, as with no allocator
 static constexpr bool STD = detail::isStdAllocator< A >;

 /// the vector of the pairs
 using Pairs = detail::AllocVector< A , std::pair< K , V > >;

 /// the groups: freed by `Free`, or a vector on the allocator
 using Groups = std::conditional_t< STD , std::unique_ptr< Group[] , Free > ,
				    detail::AllocVector< A , Group > >;

 /// no groups, on the allocator of \f$ \mathit{kv} \f$
 [[nodiscard]] static Groups noGroups( const Pairs & kv ) {
  if constexpr( STD )
   return( Groups() );
  else
   return( Groups( kv.get_allocator() ) );
  }

 /// \f$ G \f$ groups, not initialized, on the allocator of
 /// \f$ \mathit{kv} \f$
 [[nodiscard]] static Groups newGroups( std::size_t G , const Pairs & kv ) {
  if constexpr( STD )
   return( Groups( static_cast< Group * >( ::operator new(
     G * sizeof( Group ) , std::align_val_t( alignof( Group ) ) ) ) ) );
  else {
   Groups g( kv.get_allocator() );
   g.resize( G );
   return( g );
   }
  }

 /// the first group of \f$ g \f$
 [[nodiscard]] static Group * first( Groups & g ) {
  if constexpr( STD )
   return( g.get() );
  else
   return( g.data() );
  }

 /// the groups of `o` copied, the pairs already copied
 void copyGroups( const DenseHashMap & o );

 Pairs f_kv;                     ///< the pairs, dense
 Groups f_g = noGroups( f_kv );  ///< the groups, nil if none
 Group * f_ctrl = s_none;        ///< the groups, or `s_none`
 std::size_t f_mask = 0;         ///< the groups - 1, 0 with none
 std::size_t f_cap = 0;          ///< the places
 int f_shift = 63;               ///< 64 - log2 of the groups
 std::size_t f_max = 0;          ///< `bound( f_cap )`
 std::size_t f_deleted = 0;      ///< `deleted()`
 H f_h;                          ///< the hash of the keys
 Eq f_eq;                        ///< the equality of the keys
 friend class mod::Observed< DenseHashMap< K , V , H , Eq , A , Policy > >;
 ADS_NO_UNIQUE_ADDRESS
 mod::SubjectMember< Policy , modifications , DenseHashMap >
   f_sub;  ///< the observers

 };  // end( class DenseHashMap )

/*--------------------------------------------------------------------------*/

}  // end( namespace ADS )

/*--------------------------------------------------------------------------*/
/*-------------------------- IMPLEMENTATION --------------------------------*/
/*--------------------------------------------------------------------------*/

#include "ADS/dictionary/impl/DenseHashMap.tpp"

/*--------------------------------------------------------------------------*/

#endif /* DenseHashMap.h included */

/*--------------------------------------------------------------------------*/
/*------------------------ End File DenseHashMap.h -------------------------*/
/*--------------------------------------------------------------------------*/
