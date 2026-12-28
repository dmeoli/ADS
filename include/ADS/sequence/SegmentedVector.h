/*--------------------------------------------------------------------------*/
/*------------------------- File SegmentedVector.h -------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * A vector of items in segments of fixed size that never move, reached by
 * handles of 32 bits, with tombstones and compaction, beyond the book
 * (since 0.2.0): the store of the nodes of a tree kept by a search [see
 * `KeptTree.h`] and of the slots of a queue, where a handle is half a
 * pointer and an item stays where it was made while others come and go.
 *
 * The slots are in segments of \f$ 2^K \f$ items, allocated by `A` and
 * never moved, and a directory of the pointers to the segments grows as a
 * `std::vector`: a growth copies 8 bytes per segment and never an item, so
 * that the memory in use is never two copies of the items, as it is while
 * a `std::vector` reallocates. The handle of the slot \f$ j \f$ of the
 * segment \f$ s \f$ is \f$ s 2^K + j \f$, a `std::uint32_t`, and an item is
 * read by a shift, a mask and two loads. `erase( h )` destroys the item and
 * leaves a tombstone, a bit cleared in the bitmap of the live slots of its
 * segment (one word of 64 bits per 64 slots), so that the handles of the
 * other items do not change; `emplace()` takes the place of the last
 * tombstone (a stack of the free handles), `emplace_back()` always a new
 * slot at the end. `compact( f )` moves the live items down to the lowest
 * slots, in their order, calls \f$ f( \mathit{old} , \mathit{new} ) \f$ for
 * each item that moves, frees the segments left empty and drops the
 * tombstones, in \f$ O( m ) \f$ time for \f$ m \f$ slots; the handles
 * change only there. A scan of the live items skips the tombstones by the
 * bitmaps, 64 slots per word.
 *
 * The segments come from the allocator `A`, `std::allocator` by default
 * (e.g., a `PoolAllocator` on an `ArenaResource` [see `Arena.h`] gives
 * fixed blocks over an arena), the directory, the bitmaps and the free
 * handles from `A` rebound, with the rules of the standard [see
 * `AllocatorAware.h`]; the vector is moved, not copied.
 *
 * The contracts [see `Contract.h`]: a handle read or erased is that of a
 * live item; at most \f$ 2^{32} - 1 \f$ slots; the move constructor of `T`
 * does not throw, for `compact()`; the invariant, an \f$ O( m / 64 ) \f$
 * check at the level 3, is that the live items and the tombstones are the
 * slots, the bitmaps counting the live ones. The operations are defined
 * in `SegmentedVector.tpp`.
 *
 * \see A. Brodnik, S. Carlsson, E. D. Demaine, J. I. Munro, R. Sedgewick,
 *      Resizable arrays in optimal time and space, WADS 1999, LNCS 1663,
 *      37-48, doi:10.1007/3-540-48447-7_4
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

#ifndef __ADS_SegmentedVector
 #define __ADS_SegmentedVector
/* self-identification: #endif constant */

/*--------------------------------------------------------------------------*/
/*------------------------------ INCLUDES ----------------------------------*/
/*--------------------------------------------------------------------------*/

#include "ADS/Contract.h"
#include "ADS/memory/AllocatorAware.h"

#include <algorithm>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory>
#include <new>
#include <type_traits>
#include <utility>
#include <vector>

/*--------------------------------------------------------------------------*/
/*--------------------------- NAMESPACE ------------------------------------*/
/*--------------------------------------------------------------------------*/

namespace ADS
{

/*--------------------------------------------------------------------------*/
/*------------------------- CLASS SegmentedVector --------------------------*/
/*--------------------------------------------------------------------------*/

/// a vector of items of type `T` in segments of \f$ 2^K \f$ that never
/// move, by handles of 32 bits, with tombstones (since 0.2.0)
template< class T , unsigned K = 10 , class A = std::allocator< T > >
class SegmentedVector
{
 static_assert( ( K >= 6 ) && ( K <= 24 ) ,
		"SegmentedVector: a segment is 2^6 to 2^24 items" );

/*--------------------------------------------------------------------------*/
 public:
 using Item = T;                ///< the type of the items
 using value_type = T;          ///< the type of the items
 using allocator_type = A;      ///< the allocator
 using Handle = std::uint32_t;  ///< the handle of an item

 /// no handle
 static constexpr Handle kNone = std::numeric_limits< Handle >::max();

 /// the items of a segment
 static constexpr std::size_t kSegment = std::size_t( 1 ) << K;

 /// the empty vector on the allocator \f$ a \f$
 explicit SegmentedVector( const A & a = A() )
     : f_seg( detail::RebindAlloc< A , T * >( a ) ) ,
       f_live( detail::RebindAlloc< A , std::uint64_t >( a ) ) ,
       f_free( detail::RebindAlloc< A , Handle >( a ) ) , f_a( a ) { }

 /// the items of \f$ o \f$, which is left empty
 SegmentedVector( SegmentedVector && o ) noexcept
     : f_seg( std::move( o.f_seg ) ) , f_live( std::move( o.f_live ) ) ,
       f_free( std::move( o.f_free ) ) , f_a( o.f_a.alloc() ) ,
       f_m( std::exchange( o.f_m , 0 ) ) , f_n( std::exchange( o.f_n , 0 ) ) {
  o.f_seg.clear();
  o.f_live.clear();
  o.f_free.clear();
  }

 /// the items of \f$ o \f$ in place of those of the vector, which are
 /// destroyed; \f$ o \f$ is left empty
 /// \pre the allocators are equal, if they do not propagate on a move
 ADS_LEVEL_TAG SegmentedVector & operator=( SegmentedVector && o );

 SegmentedVector( const SegmentedVector & ) = delete;
 SegmentedVector & operator=( const SegmentedVector & ) = delete;

 /// the items destroyed, the segments freed
 ~SegmentedVector() { release(); }

/*------------------------------ THE ITEMS ---------------------------------*/

 /// the number of live items
 [[nodiscard]] std::size_t size( void ) const noexcept { return( f_n ); }

 /// true if there is no live item
 [[nodiscard]] bool empty( void ) const noexcept { return( f_n == 0 ); }

 /// the number \f$ m \f$ of slots, the live items and the tombstones: the
 /// handle of the next `emplace_back()`
 [[nodiscard]] std::size_t slots( void ) const noexcept { return( f_m ); }

 /// the number of tombstones
 [[nodiscard]] std::size_t tombstones( void ) const noexcept {
  return( f_m - f_n );
  }

 /// the number of segments allocated
 [[nodiscard]] std::size_t segments( void ) const noexcept {
  return( f_seg.size() );
  }

 /// the bytes of the segments, of the directory, of the bitmaps and of
 /// the free handles
 [[nodiscard]] std::size_t bytes( void ) const noexcept {
  return( ( f_seg.size() * kSegment * sizeof( T ) ) +
	   ( f_seg.capacity() * sizeof( T * ) ) +
	   ( f_live.capacity() * sizeof( std::uint64_t ) ) +
	   ( f_free.capacity() * sizeof( Handle ) ) );
  }

 /// true if \f$ h \f$ is the handle of a live item
 [[nodiscard]] bool alive( Handle h ) const noexcept {
  return( ( h < f_m ) && ( ( f_live[ h >> 6 ] >> ( h & 63 ) ) & 1 ) );
  }

 /// the item of the handle \f$ h \f$, in \f$ O( 1 ) \f$ time
 /// \pre \f$ h \f$ is the handle of a live item
 ADS_LEVEL_TAG [[nodiscard]] T & operator[]( Handle h ) {
  ADS_PRE( alive( h ) );
  return( *place( h ) );
  }
 /// the item of the handle \f$ h \f$, constant
 /// \pre \f$ h \f$ is the handle of a live item
 ADS_LEVEL_TAG [[nodiscard]] const T & operator[]( Handle h ) const {
  ADS_PRE( alive( h ) );
  return( *place( h ) );
  }

 /// the handle of the first live item, `kNone` if there is none
 [[nodiscard]] Handle firstAlive( void ) const noexcept {
  return( f_m ? nextAlive( 0 ) : kNone );
  }

 /// the handle of the first live item from \f$ h \f$ on, `kNone` if there
 /// is none, by the bitmaps, in \f$ O( 1 + d / 64 ) \f$ time for a
 /// distance \f$ d \f$ to it
 [[nodiscard]] Handle nextAlive( Handle h ) const noexcept;

 /// \f$ f( h , x ) \f$ on each live item \f$ x \f$ of handle \f$ h \f$, in
 /// the order of the handles, in \f$ O( m / 64 + n ) \f$ time
 template< class F >
 void forEach( F && f ) const;

/*--------------------------- THE MODIFICATIONS ----------------------------*/

 /// an item made of \f$ \mathit{args} \f$ in a new slot at the end, in
 /// \f$ O( 1 ) \f$ time (a segment allocated every \f$ 2^K \f$); its handle
 ///
 /// In pseudocode (beyond the book), \f$ S \f$ the directory and
 /// \f$ L \f$ the bitmaps:
 /// \f[
 /// \class{pseudocode}{\begin{array}{r@{\quad}l}
 /// 1 & \textbf{function}\ \mathrm{emplaceBack}( x ) \cr
 /// 2 & \quad h \gets m;\ s \gets \lfloor h / 2^K \rfloor \cr
 /// 3 & \quad \textbf{if}\ s = |S|\ \textbf{then}\ \text{append a new
 ///     segment of } 2^K \text{ places to } S \cr
 /// 4 & \quad S[ s ][ h \bmod 2^K ] \gets x;\ \text{set the bit } h
 ///     \text{ of } L;\ m \gets m + 1 \cr
 /// 5 & \quad \textbf{return}\ h
 /// \end{array}}
 /// \f]
 /// \pre fewer than \f$ 2^{32} - 1 \f$ slots
 template< class... Args >
 ADS_LEVEL_TAG Handle emplace_back( Args &&... args );

 /// \f$ v \f$ in a new slot at the end; its handle
 Handle push_back( const T & v ) { return( emplace_back( v ) ); }
 /// \f$ v \f$ moved into a new slot at the end; its handle
 Handle push_back( T && v ) { return( emplace_back( std::move( v ) ) ); }

 /// an item made of \f$ \mathit{args} \f$ in the slot of the last
 /// tombstone, or at the end if there is none, in \f$ O( 1 ) \f$ time; its
 /// handle
 template< class... Args >
 ADS_LEVEL_TAG Handle emplace( Args &&... args );

 /// the item of \f$ h \f$ destroyed, a tombstone left in its slot, in
 /// \f$ O( 1 ) \f$ time; the other handles do not change
 /// \pre \f$ h \f$ is the handle of a live item
 ADS_LEVEL_TAG void erase( Handle h );

 /// the live items moved down to the lowest slots in their order, the
 /// tombstones dropped and the segments left empty freed, in
 /// \f$ O( m ) \f$ time; \f$ f( \mathit{old} , \mathit{new} ) \f$ called
 /// for each item that moves, in increasing order; the number of slots,
 /// equal to the live items
 ///
 /// In pseudocode (beyond the book):
 /// \f[
 /// \class{pseudocode}{\begin{array}{r@{\quad}l}
 /// 1 & \textbf{function}\ \mathrm{compact}( f ) \cr
 /// 2 & \quad d \gets 0 \cr
 /// 3 & \quad \textbf{foreach}\ \text{live slot } h \text{ in increasing
 ///     order}\ \textbf{do} \cr
 /// 4 & \qquad \textbf{if}\ h \ne d\ \textbf{then}\ \text{move the item of
 ///     } h \text{ to } d;\ f( h , d ) \cr
 /// 5 & \qquad d \gets d + 1 \cr
 /// 6 & \quad m \gets d;\ \text{free the segments after }
 ///     \lceil m / 2^K \rceil;\ \text{no tombstone} \cr
 /// 7 & \quad \textbf{return}\ m
 /// \end{array}}
 /// \f]
 /// \pre the move constructor of `T` does not throw, nor does \f$ f \f$
 template< class F >
 ADS_LEVEL_TAG std::size_t compact( F && f );

 /// the same, with no call
 std::size_t compact( void ) {
  return( compact( []( Handle , Handle ) noexcept { } ) );
  }

 /// all the items destroyed and the segments freed
 void clear( void ) noexcept { release(); }

 /// the allocator
 [[nodiscard]] A get_allocator( void ) const { return( A( f_a.alloc() ) ); }

/*--------------------------------------------------------------------------*/
 private:
 using Traits = std::allocator_traits< A >;

 T * place( Handle h ) const noexcept {
  return( std::launder( f_seg[ h >> K ] + ( h & ( kSegment - 1 ) ) ) );
  }
 void setBit( Handle h ) noexcept {
  f_live[ h >> 6 ] |= std::uint64_t( 1 ) << ( h & 63 );
  }
 void clearBit( Handle h ) noexcept {
  f_live[ h >> 6 ] &= ~( std::uint64_t( 1 ) << ( h & 63 ) );
  }
 template< class V >
 static void room( V & v , std::size_t k );
 void grow( void );
 void trim( std::size_t keep ) noexcept;
 void release( void ) noexcept;
 bool valid( void ) const;

 detail::AllocVector< A , T * > f_seg;             ///< the segments
 detail::AllocVector< A , std::uint64_t > f_live;  ///< the live bits
 detail::AllocVector< A , Handle > f_free;         ///< the tombstones
 detail::AllocHolder< A > f_a;                    ///< the allocator
 std::size_t f_m = 0;                             ///< the slots
 std::size_t f_n = 0;                             ///< the live items

 };  // end( class SegmentedVector )

/*--------------------------------------------------------------------------*/

}  // end( namespace ADS )

/*--------------------------------------------------------------------------*/
/*-------------------------- IMPLEMENTATION --------------------------------*/
/*--------------------------------------------------------------------------*/

#include "ADS/sequence/impl/SegmentedVector.tpp"

/*--------------------------------------------------------------------------*/

#endif /* SegmentedVector.h included */

/*--------------------------------------------------------------------------*/
/*----------------------- End File SegmentedVector.h -----------------------*/
/*--------------------------------------------------------------------------*/
