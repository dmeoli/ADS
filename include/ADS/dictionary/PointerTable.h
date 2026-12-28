/*--------------------------------------------------------------------------*/
/*-------------------------- File PointerTable.h ---------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * A hash table of pointers with open addressing, beyond the book: the set of
 * the objects of a search (its closed list), each found from its key, e.g.,
 * the state of a node. A place holds the pointer and the whole hash of 64
 * bits of the key of its object, so that a probe compares two keys only
 * when their hashes are equal and a growth moves the places without
 * touching the objects; the inspection is linear [see `OpenHashTable.h`],
 * i.e., along consecutive places and lines of cache, which beats the lists
 * of overflow when the table does not fit in the cache, and the first
 * place of a hash is its top bits after the product by
 * \f$ \lfloor 2^{64} / \phi \rfloor \f$ [see `fibonacciPlace()`], so that
 * hashes whose low bits are regular (e.g., the owner of a state in a
 * parallel search, \f$ h \bmod p \f$) still spread over the table. The load
 * factor stays below \f$ 7 / 10 \f$, the table doubling past it. There is no
 * removal, which a search does not need and which would cost the
 * simplicity of the probes. `find_or_insert( key , hash , make )` inserts
 * the object that `make()` returns only if the key is not there, with one
 * inspection; `prefetch( hash )` asks for the first place of a hash, so
 * that the misses of the lookups of all the successors of a node overlap.
 * On the places of ADS (since 0.2.0), `find_or_insert_at()` gives also the
 * place of the object, which `at( i )` reads until a growth moves the
 * places (e.g., a handle of the object in an open list that holds no
 * pointer), and `find_candidates( hash , out )` the places whose bits of
 * the hash are those of `hash` without reading their objects, so that a
 * search asks for the objects of the candidates of all the successors of
 * a node before it compares any of them; the step of an inspection is a
 * mask on a power of 2 of places, whatever the option of the sizing
 * below. `SplitPointerTable` (since 0.2.0) holds \f$ 2^j \f$ tables, the
 * one of a hash being its top \f$ j \f$ bits, each of which grows alone,
 * so that a growth copies \f$ 1 / 2^j \f$ of the places and its peak of
 * memory is that of the places and of \f$ 2 / 2^j \f$ of them more,
 * instead of 3 times them (the old places and the new ones, twice as
 * many).
 * The places come from the allocator `A`, which may give, e.g., huge pages
 * [see `HugePageAllocator.h`], and `slotsFor( n )` tells how many places
 * \f$ n \f$ objects take, so that a table built with them, or reserved by
 * `reserve( n )`, never grows on the way. `clear()` writes all the places;
 * `clear( hashes )`, given the hashes of all the objects, empties only
 * their places, each found from the first place of its hash, so that a
 * table emptied after a few insertions (a small search repeated many
 * times) costs those insertions instead of its places. It does not stop
 * at an empty place, since the places emptied before may break the run of
 * a later one, and an object whose hash equals that of another may take
 * its place: each hash empties one place of its bits, and all of them are
 * emptied in the end.
 *
 * Two keys are equal by `eq( p , key )`, with `p` a pointer of the table;
 * by default `p->state == key`, the canonical node of a state of a search.
 *
 * With `ADS_WITH_BOOST` defined (by the option of CMake of the same name,
 * which defines it whenever the headers of Boost 1.83 or later are found, by
 * the makefile, which does the same, or by hand), the places are those of
 * `boost::unordered_flat_set`, which on the benchmark of the dictionaries
 * inserts and finds 2 to 3 times faster than the linear inspection above,
 * and `ADS_POINTERTABLE_BOOST` defined to 0 keeps the code of ADS. The
 * interface stays the same, the members and their signatures, the
 * equality `Eq`, the allocator `A` (rebound to the places, e.g., huge
 * pages for Boost too) and the constructor from the number of places, with
 * four differences. A place holds the hash and the pointer as above, but
 * the first place of a hash and the inspection are those of Boost (groups
 * of 15 places with a byte of control each, the hash mixed again by a
 * product, since it does not declare `is_avalanching`). The load factor
 * stays below \f$ 7 / 8 \f$, the maximum load of Boost (all the places
 * up to 29 of them), and a table built with \f$ m \f$ places has room for
 * \f$ 7 m / 10 \f$ objects with no growth, as many as the places of ADS
 * hold, so that a table of `slotsFor( n )` places still takes \f$ n \f$
 * objects with no growth, in about as many bytes; `capacity()` is the
 * number of places of Boost, \f$ 15 \f$ times a power of 2, less 1, and
 * `reserve( n )` leaves room for \f$ n \f$ objects as Boost computes it.
 * Finally, `prefetch()` does nothing, since Boost has no way to ask for the
 * group of a hash, the iterator is forward, the one of Boost, and there
 * are no places to give, hence no `find_or_insert_at()`, `at()` and
 * `find_candidates()`.
 *
 * The table tells its changes through the subject policy `Policy` [see
 * `Modification.h`], `NoObservers` by default, with which every operation
 * compiles to the code of the plain table, the same with the places of ADS
 * and with those of Boost: `Inserted` by `find_or_insert()` when it
 * inserts, after the insertion, its handle the pointer of the object and
 * its key the hash, `Cleared` by `clear()` and by a move from the table,
 * and `Rebuilt` by a move into the table and at the end of a mute. There
 * is no removal, hence no `Erased`; a growth moves the places and not the
 * objects, and is not told, nor are the changes of the objects, which the
 * table does not see. The object is made before anybody is told, so that
 * an observer cannot refuse an insertion and one that throws leaves it in
 * the table, which has no removal to undo it. A table with observers is
 * not copied, and a move of a table has no observer.
 *
 * Three options change the places of ADS, the default staying as above.
 * With the policy `WithPlaces< IndexPlaces< S > , P >` (the places, then
 * the subject policy `P`, `NoObservers` by default), a place is a word of 8
 * bytes instead of 16: the high 32 bits of the hash and the index plus 1
 * of the object in a store `S` given to the constructor, which must
 * outlive the table and give `S::at( i )`, the object of the index
 * \f$ i \f$, and `S::index( p )`, the index of the object \f$ p \f$ (e.g.,
 * a pool of nodes in blocks of a power of 2); the places take half the
 * memory, but a probe that finds the high 32 bits of its hash reads the
 * object through the store, and two keys whose hashes differ only in the
 * low bits are told apart by `eq` alone. The first place is then that of
 * those 32 bits, so that a growth moves the places without touching the
 * objects, as above; there are fewer than \f$ 2^{32} - 1 \f$ objects, and
 * past \f$ 2^{32} \f$ places the first places no longer cover the table.
 * With an allocator `A` that declares the member type `is_zeroed` (its
 * blocks are all 0 bits, e.g., `ZeroPageAllocator` [see
 * `HugePageAllocator.h`], whose large blocks are pages of the system not
 * yet written, aligned to huge pages), the table and its growths write no
 * 0 over the empty places, which the system gives as 0s at the first
 * access; an empty place is then all 0 bits, the null pointer included,
 * as on every target of ADS. With the policy `WithPlaces< L , P ,
 * ExactSize >` (the third parameter, `PowerOfTwoSize` by default), the
 * places of a table built or reserved are as many as the objects need
 * instead of a power of 2: `slotsFor( n )` is
 * \f$ \max\{ 16 , \lceil 10 n / 7 \rceil \} \f$, and the first place of a
 * hash is \f$ \lfloor t m / 2^{32} \rfloor \f$ for \f$ m \f$ places,
 * \f$ t \f$ being the top 32 bits of the product of the bits that a place
 * keeps by \f$ \lfloor 2^{64} / \phi \rfloor \f$ (the reduction of
 * Lemire, a product in place of a modulo), past the last place the
 * inspection going back to the first one by a comparison instead of a
 * mask. A table past the load factor grows to the least power of 2 at
 * least \f$ 3 / 2 \f$ of its places, after which it is the table of
 * `PowerOfTwoSize`, with the same places and growths: a table built with
 * a power of 2 of places is the same as with `PowerOfTwoSize`. A table
 * built with `slotsFor( n )` places then holds \f$ n \f$ objects at the
 * load \f$ 7 / 10 \f$, against a load anywhere from \f$ 7 / 20 \f$ to
 * \f$ 7 / 10 \f$ with a power of 2, which is what a user that knows how
 * many objects it will insert saves; the price is a product instead of a
 * shift for each first place until the first growth.
 * The places of `IndexPlaces` keep their limit: past \f$ 2^{32} \f$ places
 * the first places no longer cover the table. Each option takes the places
 * of ADS also with `ADS_WITH_BOOST`, and the events are the same on every
 * place.
 *
 * The contracts [see `Contract.h`]: `make()` returns a pointer that is not
 * nil; the invariant is that the load factor stays below \f$ 7 / 10 \f$ and
 * that each object is reached from the first place of its hash with no
 * empty place in between (checked on the key of the operation), and with
 * Boost that the object of the key is found again. The operations are
 * defined in `PointerTable.tpp`.
 *
 * \see D. E. Knuth, The Art of Computer Programming, vol. 3, 2nd ed.,
 *      Addison-Wesley, 1998, section 6.4 (linear probing, the
 *      multiplicative hashing)
 * \see E. Burns, M. Hatem, M. J. Leighton, W. Ruml, Implementing fast
 *      heuristic search code, Proceedings of the 5th Symposium on
 *      Combinatorial Search (SoCS), 25-32, 2012,
 *      doi:10.1609/socs.v3i1.18245
 * \see D. Lemire, Fast random integer generation in an interval, ACM
 *      Transactions on Modeling and Computer Simulation 29(1), 3:1-3:12,
 *      2019, doi:10.1145/3230636 (the reduction by a product)
 * \see J. M. Lopez Munoz, Inside boost::unordered_flat_map, 2022 (the
 *      groups of Boost),
 *      https://bannalia.blogspot.com/2022/11/inside-boostunorderedflatmap.html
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

#ifndef __ADS_PointerTable
 #define __ADS_PointerTable
/* self-identification: #endif constant */

/*--------------------------------------------------------------------------*/
/*------------------------------ INCLUDES ----------------------------------*/
/*--------------------------------------------------------------------------*/

#include "ADS/Contract.h"
#include "ADS/Iterators.h"
#include "ADS/Modification.h"
#include "ADS/Namespace.h"
#include "ADS/Portable.h"
#include "ADS/dictionary/RandomHashing.h"
#include "ADS/memory/AllocatorAware.h"
#include "ADS/memory/Prefetch.h"

#include <algorithm>
#include <bit>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <span>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <vector>

// the places of boost::unordered_flat_set, with ADS_WITH_BOOST
#if defined( ADS_WITH_BOOST ) && ! defined( ADS_POINTERTABLE_BOOST )
 #define ADS_POINTERTABLE_BOOST 1
#endif
/// the places of boost::unordered_flat_set in PointerTable, 1 by default
/// with ADS_WITH_BOOST, else 0, the places of ADS [see the file]
#ifndef ADS_POINTERTABLE_BOOST
 #define ADS_POINTERTABLE_BOOST 0
#endif
#if ADS_POINTERTABLE_BOOST
 #include <iterator>

 #include <boost/unordered/unordered_flat_set.hpp>
#endif

/*--------------------------------------------------------------------------*/
/*--------------------------- NAMESPACE ------------------------------------*/
/*--------------------------------------------------------------------------*/

namespace ADS
{

/// the default equality of `PointerTable`: `p->state == key`
struct StateEqual
{
 /// whether the state of the object \f$ p \f$ is `key`
 template< class P , class K >
 bool operator()( const P * p , const K & key ) const {
  return( p->state == key );
  }
 };

/// the places of 16 bytes of `PointerTable`, the default: the whole hash
/// and the pointer to the object
struct WidePlaces
{ };

/// the places of 8 bytes of `PointerTable`: the high 32 bits of the hash
/// and the index plus 1 of the object in the store \f$ S \f$, which gives
/// `at( i )` and `index( p )` [see the file]
template< class S >
struct IndexPlaces
{
 const S * store = nullptr;  ///< the store of the objects
 };

/// the number of places of `PointerTable`, the default: a power of 2, which
/// doubles past the load factor
struct PowerOfTwoSize
{ };

/// the number of places of `PointerTable` that the objects need when it is
/// built or reserved, a power of 2 after a growth [see the file]
struct ExactSize
{ };

/// the subject policy `P` [see `Modification.h`] of a `PointerTable` on
/// the places `L`, `WidePlaces` or `IndexPlaces< S >`, as many as `Z` says,
/// `PowerOfTwoSize` or `ExactSize`
template< class L , class P = NoObservers , class Z = PowerOfTwoSize >
struct WithPlaces : P
{
 using places = L;  ///< the places
 using sizing = Z;  ///< their number
 };

namespace detail
{

/// the places of the policy `P`: those of a `WithPlaces`, `WidePlaces`
/// otherwise
template< class P >
struct PlacesOf
{
 using type = WidePlaces;
 };

template< class P >
 requires requires { typename P::places; }
struct PlacesOf< P >
{
 using type = typename P::places;
 };

/// the number of places of the policy `P`: that of a `WithPlaces`,
/// `PowerOfTwoSize` otherwise
template< class P >
struct SizingOf
{
 using type = PowerOfTwoSize;
 };

template< class P >
 requires requires { typename P::sizing; }
struct SizingOf< P >
{
 using type = typename P::sizing;
 };

/// true if the blocks of the allocator `A` are all 0 bits, i.e., if it
/// declares the member type `is_zeroed` [see `PointerTable.h`]
template< class A >
inline constexpr bool kZeroedAllocator = requires { typename A::is_zeroed; };

/// the allocator `B` whose construction of an object with no argument
/// leaves its memory as `B` gives it, all 0 bits [see `kZeroedAllocator`]
template< class B >
struct NoInitAllocator : B
{
 using B::B;
 /// the allocator over `b`
 NoInitAllocator( const B & b ) noexcept : B( b ) { }
 /// the same over the objects of type `U`
 template< class U >
 struct rebind
 {
  using other = NoInitAllocator<
    typename std::allocator_traits< B >::template rebind_alloc< U > >;
  };
 /// nothing: the object of all 0 bits is there
 template< class U >
 void construct( U * ) noexcept { }
 /// the object built from `a` at \f$ p \f$
 template< class U , class... Args >
 void construct( U * p , Args &&... a ) {
  std::allocator_traits< B >::construct( static_cast< B & >( *this ) , p ,
					 std::forward< Args >( a )... );
  }
 };

/// true if a `PointerTable` on the allocator `A` and the policy `P` takes
/// the places of Boost: the default places, as many as a power of 2, on an
/// allocator that does not give 0s
template< class A , class P >
concept BoostPointerPlaces =
  ( ADS_POINTERTABLE_BOOST != 0 ) && ( ! kZeroedAllocator< A > ) &&
  std::is_same_v< typename PlacesOf< P >::type , WidePlaces > &&
  std::is_same_v< typename SizingOf< P >::type , PowerOfTwoSize >;

}  // end( namespace detail )

/*--------------------------------------------------------------------------*/
/*-------------------------- CLASS PointerTable ----------------------------*/
/*--------------------------------------------------------------------------*/

// the class, on the places of ADS or of Boost, in the inline namespace of
// ADS_POINTERTABLE_BOOST [see Namespace.h]
ADS_CONFIG_BEGIN( pointertable_boost , ADS_POINTERTABLE_BOOST )

/// a hash table of pointers to objects found by their keys, on the places
/// of ADS (the inspection above), its insertions told through `Policy`
template< class T , class Eq = StateEqual ,
	  class A = std::allocator< std::byte > , class Policy = NoObservers >
class PointerTable : public mod::Observed< PointerTable< T , Eq , A ,
							 Policy > >
{
 /// the places, `WidePlaces` or `IndexPlaces< S >` [see `WithPlaces`]
 using L = typename detail::PlacesOf< Policy >::type;

 /// whether a place is a word of 8 bytes [see `IndexPlaces`]
 static constexpr bool kIndex = ! std::is_same_v< L , WidePlaces >;

 /// whether the places are as many as the objects need [see `ExactSize`]
 static constexpr bool kExact =
   std::is_same_v< typename detail::SizingOf< Policy >::type , ExactSize >;

/*--------------------------------------------------------------------------*/
 public:
 /// an insertion of an object, its pointer the handle and its hash the
 /// key
 using Inserted = mod::Inserted< T * , std::uint64_t >;

 /// the events: an object inserted, the table emptied or rebuilt
 using modifications = mod::list< Inserted , mod::Cleared , mod::Rebuilt >;
 /// the subject
 using Subject = typename Policy::template bind< modifications ,
						 PointerTable >;

 /// a table of at least `capacity` places, at least 16, a power of 2 but
 /// with `ExactSize`, the static observers `o...`
 template< class... O >
  requires( ! kIndex )
 explicit PointerTable( std::size_t capacity = 16 , Eq eq = Eq() ,
			const A & alloc = A() , O &... o )
     : f_S( sized( capacity ) , SA( alloc ) ) , f_eq( std::move( eq ) ) ,
       f_sub( o... ) {
  f_mask = f_S.size() - 1;
  f_bits = std::countr_zero( f_S.size() );
  }

 /// the same on the store of `places`, with `IndexPlaces`
 template< class... O >
  requires( kIndex )
 ADS_LEVEL_TAG PointerTable( std::size_t capacity , Eq eq , const A & alloc ,
			     L places , O &... o )
     : f_S( sized( capacity ) , SA( alloc ) ) , f_eq( std::move( eq ) ) ,
       f_L( places ) , f_sub( o... ) {
  ADS_PRE( f_L.store != nullptr );
  f_mask = f_S.size() - 1;
  f_bits = std::countr_zero( f_S.size() );
  }

 /// a copy of the places, the objects shared
 PointerTable( const PointerTable & ) = default;

 /// a copy of the places, the objects shared
 PointerTable & operator=( const PointerTable & ) = default;

 /// the table of `o`, which is left empty, with no places until an
 /// insertion
 PointerTable( PointerTable && o ) noexcept;

 /// the table of `o`, which is left empty, as the constructor above
 /// \throw what an allocation throws, only for an allocator that neither
 /// propagates on a move assignment nor is always equal, whose unequal
 /// instances make the places move one by one
 PointerTable &
 operator=( PointerTable && o ) noexcept( detail::moveAssignNoexcept< A > );

 /// no object, the places kept; the objects are not touched
 void clear( void );

 /// the same, given the hashes of all the objects, one per object in any
 /// order: only their places are emptied, each found from the first place
 /// of its hash, in the time of their inspections instead of that of all
 /// the places; if they are not as many as the objects, or one of them is
 /// held by no place, it is `clear()`
 ADS_LEVEL_TAG void clear( std::span< const std::uint64_t > hashes );

 /// room for \f$ n \f$ objects with no growth, i.e., at least
 /// `slotsFor( n )` places
 ADS_LEVEL_TAG void reserve( std::size_t n );

 /// the places that \f$ n \f$ objects need with no growth: the least
 /// power of 2, at least 16, above \f$ 10 n / 7 \f$, or with `ExactSize`
 /// \f$ \max\{ 16 , \lceil 10 n / 7 \rceil \} \f$, so that a table built
 /// with it, or reserved for \f$ n \f$, takes them all
 [[nodiscard]] static constexpr std::size_t slotsFor( std::size_t n ) {
  if constexpr( kExact )
   return( std::max( std::size_t( 16 ) , ( n * 10 + 6 ) / 7 ) );
  else {
   std::size_t m = 16;
   while( n * 10 > m * 7 )
    m *= 2;
   return( m );
   }
  }

 /// the object of the key, whose hash is `hash`, and false; if there is
 /// none, the object that `make()` returns, now in the table, and true
 ///
 /// In pseudocode (the linear inspection of section 6.4 of TAOCP, beyond the
 /// book), \f$ S[ 0 .. m - 1 ] \f$ the places, \f$ m \f$ a power of 2, each
 /// with a hash and a pointer:
 /// \f[
 /// \class{pseudocode}{\begin{array}{r@{\quad}l}
 /// 1 & \textbf{function}\ \mathrm{findOrInsert}( \mathit{key} , h ,
 ///     \mathit{make} ) \cr
 /// 2 & \quad i \gets \mathrm{fibonacciPlace}( h , \log_2 m ) \cr
 /// 3 & \quad \textbf{while}\ S[ i ].p \ne \textbf{nil}\ \textbf{do} \cr
 /// 4 & \qquad \textbf{if}\ S[ i ].h = h\ \textbf{and}\ \mathrm{eq}( S[ i ].p
 ///     , \mathit{key} )\ \textbf{then return}\ ( S[ i ].p , \textbf{false} )
 ///     \cr
 /// 5 & \qquad i \gets ( i + 1 ) \bmod m \cr
 /// 6 & \quad S[ i ] \gets ( h , \mathit{make}() );\ n \gets n + 1 \cr
 /// 7 & \quad \textbf{if}\ 10 n > 7 m\ \textbf{then}\ \text{double the }
 ///     \text{places, each reinserted from the first place of its hash} \cr
 /// 8 & \quad \textbf{return}\ ( S[ i ].p , \textbf{true} )
 /// \end{array}}
 /// \f]
 /// \post the result is not nil
 template< class K , class Make >
 ADS_LEVEL_TAG std::pair< T * , bool >
 find_or_insert( const K & key , std::uint64_t hash , Make && make );

 /// the object of the key, nil if there is none: the inspection of
 /// `find_or_insert()` up to the first empty place
 template< class K >
 [[nodiscard]] T * find( const K & key , std::uint64_t hash ) const;

 /// the result of `find_or_insert_at()`: the object, its place and
 /// whether it was inserted (since 0.2.0)
 struct Probe
 {
  T * object;         ///< the object of the key, not nil
  std::size_t place;  ///< its place, until the next growth
  bool inserted;      ///< whether `make()` gave it
  };

 /// as `find_or_insert()`, with the place of the object, which `at()`
 /// reads until an insertion grows the table (since 0.2.0); a growth
 /// moves the places, and the place of an object that grows the table is
 /// found again in its new places
 /// \post the object is not nil, and `at( place )` is the object
 template< class K , class Make >
 Probe find_or_insert_at( const K & key , std::uint64_t hash , Make && make );

 /// the object of the place \f$ i \f$, nil if it is empty, without
 /// reading the object (since 0.2.0)
 /// \pre \f$ i \f$ is below `capacity()`
 ADS_LEVEL_TAG [[nodiscard]] T * at( std::size_t i ) const;

 /// the places, from the first place of `hash` to the first empty one,
 /// whose bits of the hash are those of `hash`, i.e., the only ones that
 /// may hold the object of a key of that hash: the first `out.size()` of
 /// them written in `out`, in the order of the inspection, and their
 /// number returned, which may be larger (since 0.2.0); no object is
 /// read, so that a search can bring in the cache the objects of the
 /// candidates of several keys before it compares any of them
 [[nodiscard]] std::size_t
 find_candidates( std::uint64_t hash , std::span< std::size_t > out ) const;

 /// brings in the cache the first place of `hash`
 void prefetch( std::uint64_t hash ) const;

 /// the number of objects
 [[nodiscard]] std::size_t size( void ) const;

 /// the number of places
 [[nodiscard]] std::size_t capacity( void ) const;

 /// the memory of the places, in bytes
 [[nodiscard]] std::size_t bytes( void ) const;

 /// `f( p )` on each object, in the order of the places
 template< class F >
 void forEach( F && f ) const;

/*--------------------------- THE OBSERVERS --------------------------------*/

 // subject(), attach() and detach(): those of mod::Observed

/*------------------------- THE STANDARD INTERFACE -------------------------*/

 // a view of the pointers to the objects, in the order of the places,
 // bidirectional; the key of an object must not change through it, and an
 // insertion that grows the table invalidates it

 /// the places of the table, for `SlotIterator`
 struct Places
 {
  /// the number of places
  static std::size_t size( const auto & o ) { return( o.f_S.size() ); }
  /// whether the place \f$ i \f$ holds an object
  static bool occupied( const auto & o , std::size_t i ) {
   return( o.full( o.f_S[ i ] ) );
   }
  /// the pointer of the place \f$ i \f$
  static auto read( const auto & o , std::size_t i ) {
   return( o.object( o.f_S[ i ] ) );
   }
  };

 /// the type of the items, for the standard library
 using value_type = T *;
 /// the type of the sizes
 using size_type = std::size_t;
 /// the type of the distances between two iterators
 using difference_type = std::ptrdiff_t;
 /// a reference to an item
 using reference = T *;
 /// a constant reference to an item
 using const_reference = T *;
 /// the iterator on the items, constant
 using const_iterator = SlotIterator< PointerTable , Places >;
 /// the iterator on the items
 using iterator = const_iterator;

 /// the iterator on the first item
 [[nodiscard]] const_iterator begin( void ) const;
 /// the iterator past the last item
 [[nodiscard]] const_iterator end( void ) const;
 /// the constant iterator on the first item
 [[nodiscard]] const_iterator cbegin( void ) const { return( begin() ); }
 /// the constant iterator past the last item
 [[nodiscard]] const_iterator cend( void ) const { return( end() ); }

/*--------------------------------------------------------------------------*/
 private:
 /// `find_or_insert_at()` when nobody listens, by the places in use
 template< class K , class Make >
 ADS_LEVEL_TAG Probe findOrInsertPlain( const K & key , std::uint64_t hash ,
					Make && make );

 /// `find_or_insert_at()` when someone listens
 template< class K , class Make >
 Probe insertTold( const K & key , std::uint64_t hash , Make & make );

 /// the same, out of the hot code
 template< class K , class Make >
 ADS_TOLD_PATH Probe insertCold( const K & key , std::uint64_t hash ,
				 Make & make ) {
  return( insertTold( key , hash , make ) );
  }

 /// `f( step )`, `step( i )` the place after \f$ i \f$: by the mask on a
 /// power of 2 of places, by a comparison only with `ExactSize` on
 /// another number, so that the inspections of a table grown to a power
 /// of 2 take one instruction a step whatever its sizing
 template< class F >
 decltype( auto ) stepped( F && f ) const {
  if constexpr( kExact )
   if( ( f_mask & ( f_mask + 1 ) ) != 0 ) {
    const std::size_t last = f_mask;
    return( f( [ last ]( std::size_t i ) {
     return( i == last ? std::size_t( 0 ) : i + 1 );
     } ) );
    }
  const std::size_t mask = f_mask;
  return( f( [ mask ]( std::size_t i ) { return( ( i + 1 ) & mask ); } ) );
  }


 /// `Cleared` to whoever wants it, with the audit
 void tellClearedAudited( void );

 /// `Cleared` and `Rebuilt` to whoever wants them, with no audit
 void tellCleared( void ) noexcept;
 void tellRebuilt( void ) noexcept;  ///< as tellCleared()

 /// a place of 16 bytes: the hash and the object, nil if the place is
 /// empty
 struct WideSlot
 {
  std::uint64_t hash = 0;  ///< the hash of the key of the object
  T * p = nullptr;         ///< the object, nil if empty
  };

 /// a place: a `WideSlot`, or the high 32 bits of the hash and the index
 /// plus 1 of the object, 0 if the place is empty
 using Slot = std::conditional_t< kIndex , std::uint64_t , WideSlot >;

 /// the allocator of the places, which builds nothing over the 0s of an
 /// allocator that declares them
 using SA = std::conditional_t<
   detail::kZeroedAllocator< A > ,
   detail::NoInitAllocator<
     typename std::allocator_traits< A >::template rebind_alloc< Slot > > ,
   typename std::allocator_traits< A >::template rebind_alloc< Slot > >;

 /// the bits of `hash` that a place keeps and that give its first place:
 /// all of them, or the high 32 with `IndexPlaces`
 [[nodiscard]] static std::uint64_t bits( std::uint64_t hash ) {
  if constexpr( kIndex )
   return( hash >> 32 );
  else
   return( hash );
  }

 /// the bits of the hash kept by the place \f$ s \f$ [see `bits()`]
 [[nodiscard]] static std::uint64_t bitsOf( const Slot & s ) {
  if constexpr( kIndex )
   return( s >> 32 );
  else
   return( s.hash );
  }

 /// whether the place \f$ s \f$ holds an object
 [[nodiscard]] static bool full( const Slot & s ) {
  if constexpr( kIndex )
   return( s != 0 );
  else
   return( s.p != nullptr );
  }

 /// the object of the full place \f$ s \f$
 [[nodiscard]] T * object( const Slot & s ) const {
  if constexpr( kIndex )
   return( f_L.store->at( std::size_t( std::uint32_t( s ) ) - 1 ) );
  else
   return( s.p );
  }

 /// the place of the object \f$ p \f$, whose key has the hash `hash`
 [[nodiscard]] Slot slot( std::uint64_t hash , T * p ) const;

 /// the place of the full place \f$ s \f$, whose bits of the hash are
 /// \f$ b \f$ [see `bits()`]
 [[nodiscard]] std::size_t locate( std::uint64_t b , const Slot & s ) const;

 /// the first place of the bits \f$ b \f$ of a hash [see `bits()`]
 [[nodiscard]] std::size_t place( std::uint64_t b ) const;

 /// the place after \f$ i \f$, the first one after the last
 [[nodiscard]] std::size_t next( std::size_t i ) const {
  if constexpr( kExact )
   return( i == f_mask ? 0 : i + 1 );
  else
   return( ( i + 1 ) & f_mask );
  }

 /// the places of a table built with `capacity`: at least 16, a power of 2
 /// but with `ExactSize`
 [[nodiscard]] static std::size_t sized( std::size_t capacity ) {
  const std::size_t m = std::max( std::size_t( 16 ) , capacity );
  if constexpr( kExact )
   return( m );
  else
   return( std::bit_ceil( m ) );
  }

 /// \f$ m \f$ empty places, a power of 2 but with `ExactSize`
 void reset( std::size_t m );

 /// the places of `old` moved into the places, which are empty
 void move( const std::vector< Slot , SA > & old );

 /// twice the places, or with `ExactSize` the least power of 2 at least
 /// \f$ 3 / 2 \f$ of them
 void grow( void );

 /// the object of the key is reached from the first place of `hash` with no
 /// empty place before it
 template< class K >
 [[nodiscard]] bool reached( const K & key , std::uint64_t hash ) const;

 std::vector< Slot , SA > f_S;  ///< the places
 std::size_t f_mask = 0;       ///< places - 1
 int f_bits = 0;               ///< log2 of the places, if a power of 2
 std::size_t f_size = 0;       ///< the number of objects
 Eq f_eq;                      ///< the equality of a key and an object
 ADS_NO_UNIQUE_ADDRESS L f_L;  ///< the store, with `IndexPlaces`
 friend class mod::Observed< PointerTable< T , Eq , A , Policy > >;
 ADS_NO_UNIQUE_ADDRESS
 mod::SubjectMember< Policy , modifications , PointerTable >
   f_sub;  ///< the observers

 };  // end( class PointerTable )

/*--------------------------------------------------------------------------*/
/*---------------------- CLASS PointerTable OF BOOST -----------------------*/
/*--------------------------------------------------------------------------*/

#if ADS_POINTERTABLE_BOOST
/// a hash table of pointers to objects found by their keys, on the places
/// of `boost::unordered_flat_set`: the default places of 16 bytes, on an
/// allocator that does not give 0s [see the file]
template< class T , class Eq , class A , class Policy >
 requires detail::BoostPointerPlaces< A , Policy >
class PointerTable< T , Eq , A , Policy >
    : public mod::Observed< PointerTable< T , Eq , A , Policy > >
{

/*--------------------------------------------------------------------------*/
 public:
 /// an insertion of an object, its pointer the handle and its hash the
 /// key
 using Inserted = mod::Inserted< T * , std::uint64_t >;

 /// the events: an object inserted, the table emptied or rebuilt
 using modifications = mod::list< Inserted , mod::Cleared , mod::Rebuilt >;
 /// the subject
 using Subject = typename Policy::template bind< modifications ,
						 PointerTable >;

 /// a table of at least `capacity` places, as those of ADS [see the file],
 /// the static observers `o...`
 template< class... O >
 explicit PointerTable( std::size_t capacity = 16 , Eq eq = Eq() ,
			const A & alloc = A() , O &... o );

 /// a copy of the places, the objects shared
 PointerTable( const PointerTable & ) = default;

 /// a copy of the places, the objects shared
 PointerTable & operator=( const PointerTable & ) = default;

 /// the table of `o`, which is left empty
 PointerTable( PointerTable && o ) noexcept;

 /// the table of `o`, which is left empty
 /// \throw what an allocation throws, only for an allocator that neither
 /// propagates on a move assignment nor is always equal, whose unequal
 /// instances make the places move one by one
 PointerTable &
 operator=( PointerTable && o ) noexcept( detail::moveAssignNoexcept< A > );

 /// no object, the places kept; the objects are not touched
 void clear( void );

 /// `clear()`, the hashes of the objects not needed
 void clear( std::span< const std::uint64_t > hashes );

 /// room for \f$ n \f$ objects with no growth, as Boost computes it
 ADS_LEVEL_TAG void reserve( std::size_t n );

 /// the places that \f$ n \f$ objects need with no growth on the places
 /// of ADS, which those of Boost take too [see the file]
 [[nodiscard]] static constexpr std::size_t slotsFor( std::size_t n ) {
  std::size_t m = 16;
  while( n * 10 > m * 7 )
   m *= 2;
  return( m );
  }

 /// the object of the key, whose hash is `hash`, and false; if there is
 /// none, the object that `make()` returns, now in the table, and true
 /// \post the result is not nil
 template< class K , class Make >
 ADS_LEVEL_TAG std::pair< T * , bool >
 find_or_insert( const K & key , std::uint64_t hash , Make && make );

 /// the object of the key, nil if there is none
 template< class K >
 [[nodiscard]] T * find( const K & key , std::uint64_t hash ) const;

 /// nothing, since Boost has no way to ask for the group of a hash
 void prefetch( std::uint64_t hash ) const;

 /// the number of objects
 [[nodiscard]] std::size_t size( void ) const;

 /// the number of places
 [[nodiscard]] std::size_t capacity( void ) const;

 /// the memory of the places, in bytes
 [[nodiscard]] std::size_t bytes( void ) const;

 /// `f( p )` on each object, in the order of the places
 template< class F >
 void forEach( F && f ) const;

/*--------------------------- THE OBSERVERS --------------------------------*/

 // subject(), attach() and detach(): those of mod::Observed

/*------------------------- THE STANDARD INTERFACE -------------------------*/

 /// the type of the items, for the standard library
 using value_type = T *;
 /// the type of the sizes
 using size_type = std::size_t;
 /// the type of the distances between two iterators
 using difference_type = std::ptrdiff_t;
 /// a reference to an item
 using reference = T *;
 /// a constant reference to an item
 using const_reference = T *;
 /// the iterator on the items, constant: the one of Boost on the places
 class const_iterator;
 /// the iterator on the items
 using iterator = const_iterator;

 /// the iterator on the first item
 [[nodiscard]] const_iterator begin( void ) const;
 /// the iterator past the last item
 [[nodiscard]] const_iterator end( void ) const;
 /// the constant iterator on the first item
 [[nodiscard]] const_iterator cbegin( void ) const { return( begin() ); }
 /// the constant iterator past the last item
 [[nodiscard]] const_iterator cend( void ) const { return( end() ); }

/*--------------------------------------------------------------------------*/
 private:
 /// `find_or_insert()` when nobody listens, by the places in use
 template< class K , class Make >
 ADS_LEVEL_TAG std::pair< T * , bool >
 findOrInsertPlain( const K & key , std::uint64_t hash , Make && make );

 /// `find_or_insert()` when someone listens
 template< class K , class Make >
 std::pair< T * , bool > insertTold( const K & key , std::uint64_t hash ,
				    Make & make );

 /// the same, out of the hot code
 template< class K , class Make >
 ADS_TOLD_PATH std::pair< T * , bool >
 insertCold( const K & key , std::uint64_t hash , Make & make ) {
  return( insertTold( key , hash , make ) );
  }

 /// `Cleared` to whoever wants it, with the audit
 void tellClearedAudited( void );

 /// `Cleared` and `Rebuilt` to whoever wants them, with no audit
 void tellCleared( void ) noexcept;
 void tellRebuilt( void ) noexcept;  ///< as tellCleared()

 /// a place: the hash and the object
 struct Slot
 {
  std::uint64_t hash = 0;  ///< the hash of the key of the object
  T * p = nullptr;         ///< the object
  };

 /// a key, its hash and the maker of its object, the argument of the
 /// searches and of the insertions in the set of Boost
 template< class K , class Make >
 struct Probe
 {
  const K & key;       ///< the key
  std::uint64_t hash;  ///< its hash
  Make * make;         ///< the maker of the object, nil for a search
  };

 /// a place of the set of Boost: a `Slot` built from a `Probe` by its
 /// maker, so that the object is made only if the key is not there
 struct Entry : Slot
 {
  /// the place of the hash and of the object that `make()` returns
  template< class K , class Make >
  ADS_LEVEL_TAG explicit Entry( const Probe< K , Make > & q );
  };

 /// the hash of a place or of a probe: the one given, which Boost mixes
 struct Hash
 {
  using is_transparent = void;  ///< probes compared to the places
  /// the hash of the place
  std::size_t operator()( const Entry & e ) const {
   return( std::size_t( e.hash ) );
   }
  /// the hash of the probe
  template< class K , class Make >
  std::size_t operator()( const Probe< K , Make > & q ) const {
   return( std::size_t( q.hash ) );
   }
  };

 /// the equality of two places, or of a probe and a place: the hashes
 /// first, then `Eq` on the object and the key
 struct Equal
 {
  using is_transparent = void;  ///< probes compared to the places
  /// on the equality `e` of a key and an object
  explicit Equal( Eq e ) : eq( std::move( e ) ) { }
  Eq eq;  ///< the equality of a key and an object
  /// the same object
  bool operator()( const Entry & a , const Entry & b ) const {
   return( a.p == b.p );
   }
  /// the key of the probe is that of the object of the place
  template< class K , class Make >
  bool operator()( const Probe< K , Make > & q , const Entry & e ) const {
   return( ( e.hash == q.hash ) && eq( e.p , q.key ) );
   }
  /// the same, the operands exchanged
  template< class K , class Make >
  bool operator()( const Entry & e , const Probe< K , Make > & q ) const {
   return( ( *this )( q , e ) );
   }
  };

 using SA =
   typename std::allocator_traits< A >::template rebind_alloc< Entry >;
 /// the set of Boost
 using Set = boost::unordered_flat_set< Entry , Hash , Equal , SA >;

 Set f_set;  ///< the places
 friend class mod::Observed< PointerTable< T , Eq , A , Policy > >;
 ADS_NO_UNIQUE_ADDRESS
 mod::SubjectMember< Policy , modifications , PointerTable >
   f_sub;  ///< the observers

 };  // end( class PointerTable )

/*--------------------------------------------------------------------------*/
/*-------------------- CLASS PointerTable::const_iterator ------------------*/
/*--------------------------------------------------------------------------*/

/// the iterator of the set of Boost, on the pointers of its places: forward
template< class T , class Eq , class A , class Policy >
 requires detail::BoostPointerPlaces< A , Policy >
class PointerTable< T , Eq , A , Policy >::const_iterator
{
 public:
 using value_type = T *;                  ///< the items
 using reference = T *;                   ///< what `*it` gives
 using difference_type = std::ptrdiff_t;  ///< the distances
 /// forward for the concepts of C++20
 using iterator_concept = std::forward_iterator_tag;
 /// input for the older algorithms, as `*it` is not a reference
 using iterator_category = std::input_iterator_tag;

 /// an iterator on no table
 const_iterator( void ) = default;

 /// the pointer of the place
 reference operator*( void ) const { return( f_i->p ); }

 /// to the next place
 const_iterator & operator++( void ) {
  ++f_i;
  return( *this );
  }

 /// to the next place, returning the iterator before the step
 const_iterator operator++( int ) {
  auto t = *this;
  ++f_i;
  return( t );
  }

 /// equal on the same place
 bool operator==( const const_iterator & o ) const { return( f_i == o.f_i ); }

 private:
 friend class PointerTable;

 /// on the place of `i`
 explicit const_iterator( typename Set::const_iterator i ) : f_i( i ) { }

 typename Set::const_iterator f_i;  ///< the place
 };  // end( class PointerTable::const_iterator )
#endif

/*--------------------------------------------------------------------------*/
/*------------------------ CLASS SplitPointerTable -------------------------*/
/*--------------------------------------------------------------------------*/

/// \f$ 2^j \f$ tables of pointers, the table of a hash being its top
/// \f$ j \f$ bits, each of which grows alone (since 0.2.0): a growth
/// copies the places of one table only, so that the peak of the memory of
/// a growth is that of the places and of \f$ 2 / 2^j \f$ of them more,
/// instead of 3 times them, and its moves stay within a
/// table \f$ 2^j \f$ times smaller, which fits in the cache sooner; the
/// growths of the tables also fall at different sizes, so that no
/// insertion pays the move of all the places. Each table is a
/// `PointerTable< T , Eq , A , Policy >` with no observers, on any of its
/// places [see the file]; the places of 8 bytes of `IndexPlaces` keep the
/// high 32 bits of the hash, whose top \f$ j \f$ are then the same in a
/// table, so that \f$ 32 - j \f$ of them tell two keys apart before `eq`
template< class T , class Eq = StateEqual ,
	  class A = std::allocator< std::byte > , class Policy = NoObservers >
class SplitPointerTable
{

/*--------------------------------------------------------------------------*/
 public:
 /// a table, the one of the hashes of the same top bits
 using Table = PointerTable< T , Eq , A , Policy >;

 static_assert( Table::Subject::none ,
		"the tables of a SplitPointerTable have no observers" );

 /// \f$ 2^j \f$ tables of at least \f$ c / 2^j \f$ places each, at least
 /// 16, each built with `args...` after the number of its places (the
 /// equality, the allocator and, with `IndexPlaces`, the store)
 /// \pre \f$ j \le 16 \f$
 template< class... Args >
 ADS_LEVEL_TAG explicit SplitPointerTable( unsigned j , std::size_t c = 16 ,
					   const Args &... args )
     : f_j( j ) {
  ADS_PRE( j <= 16 );
  const std::size_t k = std::size_t( 1 ) << j;
  f_T.reserve( k );
  for( std::size_t t = 0 ; t < k ; ++t )
   f_T.emplace_back( ( c + k - 1 ) >> j , args... );
  }

 /// the table of `hash`, its top \f$ j \f$ bits
 [[nodiscard]] std::size_t which( std::uint64_t hash ) const {
  return( std::size_t( ( hash >> ( 63 - f_j ) ) >> 1 ) );
  }

 /// the object of the key, whose hash is `hash`, and false; if there is
 /// none, the object that `make()` returns, now in its table, and true
 /// [see `PointerTable::find_or_insert()`]
 template< class K , class Make >
 std::pair< T * , bool > find_or_insert( const K & key , std::uint64_t hash ,
					Make && make ) {
  return( f_T[ which( hash ) ].find_or_insert(
    key , hash , std::forward< Make >( make ) ) );
  }

 /// the object of the key, nil if there is none
 template< class K >
 [[nodiscard]] T * find( const K & key , std::uint64_t hash ) const {
  return( f_T[ which( hash ) ].find( key , hash ) );
  }

 /// brings in the cache the first place of `hash` in its table
 void prefetch( std::uint64_t hash ) const {
  f_T[ which( hash ) ].prefetch( hash );
  }

 /// room for about \f$ n \f$ objects with no growth: each table reserved
 /// for its share \f$ s = \lceil n / 2^j \rceil \f$ and
 /// \f$ 3 \sqrt{ s } \f$ more, three standard deviations of the number
 /// of the hashes of \f$ n \f$ random ones that fall in a table
 void reserve( std::size_t n ) {
  const std::size_t k = f_T.size() , s = ( n + k - 1 ) / k;
  const std::size_t r =
    k == 1 ? s : s + 3 * std::size_t( std::ceil( std::sqrt( double( s ) ) ) );
  for( Table & t : f_T )
   t.reserve( r );
  }

 /// no object, the places kept; the objects are not touched
 void clear( void ) {
  for( Table & t : f_T )
   t.clear();
  }

 /// the number of objects
 [[nodiscard]] std::size_t size( void ) const {
  std::size_t n = 0;
  for( const Table & t : f_T )
   n += t.size();
  return( n );
  }

 /// the number of places of all the tables
 [[nodiscard]] std::size_t capacity( void ) const {
  std::size_t n = 0;
  for( const Table & t : f_T )
   n += t.capacity();
  return( n );
  }

 /// the memory of the places of all the tables, in bytes
 [[nodiscard]] std::size_t bytes( void ) const {
  std::size_t n = 0;
  for( const Table & t : f_T )
   n += t.bytes();
  return( n );
  }

 /// `f( p )` on each object, table by table
 template< class F >
 void forEach( F && f ) const {
  for( const Table & t : f_T )
   t.forEach( f );
  }

 /// the number of tables, \f$ 2^j \f$
 [[nodiscard]] std::size_t tables( void ) const { return( f_T.size() ); }

 /// the table \f$ t \f$, e.g., for `find_or_insert_at()` on the table of
 /// a hash
 /// \pre \f$ t < 2^j \f$
 ADS_LEVEL_TAG [[nodiscard]] Table & table( std::size_t t ) {
  ADS_PRE( t < f_T.size() );
  return( f_T[ t ] );
  }

 /// the same, constant
 /// \pre \f$ t < 2^j \f$
 ADS_LEVEL_TAG [[nodiscard]] const Table & table( std::size_t t ) const {
  ADS_PRE( t < f_T.size() );
  return( f_T[ t ] );
  }

/*--------------------------------------------------------------------------*/
 private:
 unsigned f_j;              ///< the bits of the hash that give the table
 std::vector< Table > f_T;  ///< the tables

 };  // end( class SplitPointerTable )

ADS_CONFIG_END

/*--------------------------------------------------------------------------*/

}  // end( namespace ADS )

/*--------------------------------------------------------------------------*/
/*-------------------------- IMPLEMENTATION --------------------------------*/
/*--------------------------------------------------------------------------*/

#include "ADS/dictionary/impl/PointerTable.tpp"

/*--------------------------------------------------------------------------*/

#endif /* PointerTable.h included */

/*--------------------------------------------------------------------------*/
/*------------------------ End File PointerTable.h -------------------------*/
/*--------------------------------------------------------------------------*/
