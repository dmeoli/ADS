/*--------------------------------------------------------------------------*/
/*------------------------ File CRoaringContainers.h -----------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * The engine of CRoaring (https://github.com/RoaringBitmap/CRoaring) of
 * `BasicRoaringBitmap` [see RoaringBitmap.h]: the containers are those of a
 * `roaring_bitmap_t` of its C interface, kept by value in the engine (with
 * no allocation of its own, as the class `roaring::Roaring` of its C++
 * interface keeps it), and each operation is the function of CRoaring that
 * does it. The interface is that of `RoaringContainers`, so that the class
 * that tells the changes is the same on both engines; three of its answers
 * differ, since CRoaring has the containers of runs, which ADS lacks:
 * `containers()` counts them too, `bitmaps()` does not, and `bytes()` is
 * the sum of the bytes that CRoaring gives for the three kinds.
 *
 * The functions that the header of CRoaring defines inline (e.g.,
 * `roaring_bitmap_contains()`, `roaring_bitmap_init_cleared()`) are not
 * called: their inline definitions of C99 become in C++ definitions of
 * their own, which some linkers (that of MinGW) find twice, here and in the
 * library; their equivalents that the library alone defines are called
 * instead (`roaring_bitmap_contains_range()` on one item,
 * `roaring_bitmap_init_with_capacity()` with no capacity).
 *
 * `rank( x )` is the count of CRoaring of the items not larger than
 * \f$ x - 1 \f$, and `select( i )` the item of rank \f$ i \f$ of CRoaring,
 * where the iterator then starts. A reading in the portable format first
 * asks CRoaring for the bytes of the set at the start of the input, which
 * are 0 for an input that is not a set in that format or is truncated,
 * then reads them, and then validates the containers read, so that it
 * throws `PersistError` on the same inputs as the engine of ADS. This file
 * is included by `RoaringBitmap.h` when `ADS_WITH_CROARING` is defined,
 * i.e., when the program links the target `ADS::CRoaring` of CMake (or
 * the makefile finds CRoaring), and it is not a header of its own.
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

#ifndef __ADS_CRoaringContainers
 #define __ADS_CRoaringContainers
/* self-identification: #endif constant */

/*--------------------------------------------------------------------------*/
/*------------------------------ INCLUDES ----------------------------------*/
/*--------------------------------------------------------------------------*/

#include "ADS/Contract.h"
#include "ADS/external/MappedFile.h"

#include <roaring/roaring.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <iterator>
#include <new>
#include <span>
#include <string>
#include <utility>
#include <vector>

/*--------------------------------------------------------------------------*/
/*--------------------------- NAMESPACE ------------------------------------*/
/*--------------------------------------------------------------------------*/

namespace ADS
{
ADS_CONFIG_BEGIN

namespace detail
{

/*--------------------------------------------------------------------------*/
/*------------------------ CLASS CRoaringContainers ------------------------*/
/*--------------------------------------------------------------------------*/

/// the containers of a set of integers of 32 bits as a bitmap of CRoaring,
/// the engine of CRoaring of `BasicRoaringBitmap`, which tells no change
class CRoaringContainers
{

/*--------------------------------------------------------------------------*/
 public:
 /// the operation of two sets
 using Op = RoaringOp;

 /// the empty set, with no allocation
 CRoaringContainers( void ) noexcept {
  ::roaring::api::roaring_bitmap_init_with_capacity( &f_r , 0 );
  }

 /// a copy, with containers of its own
 /// \throws std::bad_alloc if CRoaring cannot allocate them
 CRoaringContainers( const CRoaringContainers & o ) : CRoaringContainers() {
  if( ! ::roaring::api::roaring_bitmap_overwrite( &f_r , &o.f_r ) )
   throw( std::bad_alloc() );
  }

 /// the containers of `o`, which is left empty
 CRoaringContainers( CRoaringContainers && o ) noexcept : f_r( o.f_r ) {
  ::roaring::api::roaring_bitmap_init_with_capacity( &o.f_r , 0 );
  }

 /// the containers of `o`, a copy or a move (the copy and swap idiom)
 CRoaringContainers & operator=( CRoaringContainers o ) noexcept {
  swap( o );
  return( *this );
  }

 /// the set of the \f$ n \f$ strictly increasing items of
 /// \f$ a[ 0 .. n ) \f$
 /// \pre \f$ a \f$ strictly increasing (an audit)
 CRoaringContainers( const std::uint32_t * a , std::size_t n )
     : CRoaringContainers() {
  ADS_AUDIT( std::adjacent_find( a , a + n ,
				 std::greater_equal<>() ) == a + n );
  ::roaring::api::roaring_bitmap_add_many( &f_r , n , a );
  }

 /// frees the containers
 ~CRoaringContainers() { ::roaring::api::roaring_bitmap_clear( &f_r ); }

 /// whether \f$ x \f$ is in the set
 [[nodiscard]] bool contains( std::uint32_t x ) const {
  return( ::roaring::api::roaring_bitmap_contains_range(
    &f_r , x , std::uint64_t( x ) + 1 ) );
  }

 /// \f$ x \f$ into the set; true if it was not there
 bool insert( std::uint32_t x ) {
  return( ::roaring::api::roaring_bitmap_add_checked( &f_r , x ) );
  }

 /// \f$ x \f$ out of the set; true if it was there
 bool remove( std::uint32_t x ) {
  return( ::roaring::api::roaring_bitmap_remove_checked( &f_r , x ) );
  }

 /// the number of items
 [[nodiscard]] std::size_t size( void ) const {
  return(
    std::size_t( ::roaring::api::roaring_bitmap_get_cardinality( &f_r ) ) );
  }

 /// whether the set has no item
 [[nodiscard]] bool empty( void ) const {
  return( ::roaring::api::roaring_bitmap_is_empty( &f_r ) );
  }

 /// all the items removed, and the containers freed
 void clear( void ) { ::roaring::api::roaring_bitmap_clear( &f_r ); }

 /// the items of this set and of `o` exchanged, \f$ O( 1 ) \f$
 void swap( CRoaringContainers & o ) noexcept { std::swap( f_r , o.f_r ); }

 /// the containers \f$ c \f$, those of runs included
 [[nodiscard]] std::size_t containers( void ) const {
  return( std::size_t( statistics().n_containers ) );
  }

 /// the containers that are bitmaps
 [[nodiscard]] std::size_t bitmaps( void ) const {
  return( std::size_t( statistics().n_bitset_containers ) );
  }

 /// the bytes of the containers, as CRoaring counts them
 [[nodiscard]] std::size_t bytes( void ) const {
  const ::roaring::api::roaring_statistics_t s = statistics();
  return( std::size_t( s.n_bytes_array_containers ) +
	   std::size_t( s.n_bytes_run_containers ) +
	   std::size_t( s.n_bytes_bitset_containers ) );
  }

 /// `f( x )` on the items in increasing order
 template< class F >
 void forEach( F && f ) const {
  ::roaring::api::roaring_uint32_iterator_t it;
  ::roaring::api::roaring_iterator_init( &f_r , &it );
  for( ; it.has_value ;
       ::roaring::api::roaring_uint32_iterator_advance( &it ) )
   f( it.current_value );
  }

 /// the items in increasing order
 [[nodiscard]] std::vector< std::uint32_t > items( void ) const {
  std::vector< std::uint32_t > V( size() );
  ::roaring::api::roaring_bitmap_to_uint32_array( &f_r , V.data() );
  return( V );
  }

 /// the items smaller than \f$ x \f$
 [[nodiscard]] std::size_t rank( std::uint32_t x ) const {
  return( x == 0 ? 0
		  : std::size_t(
		      ::roaring::api::roaring_bitmap_rank( &f_r , x - 1 ) ) );
  }

 /// the operation `O` of two sets, by CRoaring
 /// \throws std::bad_alloc if CRoaring cannot allocate the result
 template< Op O >
 [[nodiscard]] static CRoaringContainers
 combine( const CRoaringContainers & A , const CRoaringContainers & B ) {
  const ::roaring::api::roaring_bitmap_t *a = &A.f_r , *b = &B.f_r;
  if constexpr( O == Op::AND )
   return( take( ::roaring::api::roaring_bitmap_and( a , b ) ) );
  else if constexpr( O == Op::OR )
   return( take( ::roaring::api::roaring_bitmap_or( a , b ) ) );
  else if constexpr( O == Op::ANDNOT )
   return( take( ::roaring::api::roaring_bitmap_andnot( a , b ) ) );
  else
   return( take( ::roaring::api::roaring_bitmap_xor( a , b ) ) );
  }

 /// the operation `O` of this set and `o`, in place, by CRoaring
 /// \pre `o` is not this set
 template< Op O >
 void combineWith( const CRoaringContainers & o ) {
  ADS_PRE( &o != this );
  if constexpr( O == Op::AND )
   ::roaring::api::roaring_bitmap_and_inplace( &f_r , &o.f_r );
  else if constexpr( O == Op::OR )
   ::roaring::api::roaring_bitmap_or_inplace( &f_r , &o.f_r );
  else if constexpr( O == Op::ANDNOT )
   ::roaring::api::roaring_bitmap_andnot_inplace( &f_r , &o.f_r );
  else
   ::roaring::api::roaring_bitmap_xor_inplace( &f_r , &o.f_r );
  }

/*-------------------------- THE PORTABLE FORMAT ---------------------------*/

 /// the bytes of the set in the portable format of Roaring
 [[nodiscard]] std::size_t portableSizeInBytes( void ) const {
  return( ::roaring::api::roaring_bitmap_portable_size_in_bytes( &f_r ) );
  }

 /// the set written at the start of \f$ \mathit{out} \f$ in the portable
 /// format of Roaring; the bytes written
 /// \pre \f$ | \mathit{out} | \ge \f$ `portableSizeInBytes()`
 std::size_t writePortable( std::span< std::byte > out ) const {
  ADS_PRE( out.size() >= portableSizeInBytes() );
  return( ::roaring::api::roaring_bitmap_portable_serialize(
    &f_r , reinterpret_cast< char * >( out.data() ) ) );
  }

 /// the set in the portable format of Roaring, in an array of its own
 [[nodiscard]] std::vector< std::byte > writePortable( void ) const {
  std::vector< std::byte > v( portableSizeInBytes() );
  writePortable( std::span< std::byte >( v ) );
  return( v );
  }

 /// the set written in the portable format of Roaring at the start of
 /// \f$ \mathit{in} \f$, its containers validated; the bytes read in
 /// `*used`, if `used` is not null
 /// \throws PersistError if \f$ \mathit{in} \f$ does not start with a set
 ///         in that format
 [[nodiscard]] static CRoaringContainers
 readPortable( std::span< const std::byte > in ,
	       std::size_t * used = nullptr ) {
  const char * b = reinterpret_cast< const char * >( in.data() );
  const std::size_t k =
    ::roaring::api::roaring_bitmap_portable_deserialize_size( b , in.size() );
  if( k == 0 )
   throw( PersistError( "ADS: not a Roaring bitmap in the portable format, "
			"or a truncated one" ) );
  ::roaring::api::roaring_bitmap_t * r =
    ::roaring::api::roaring_bitmap_portable_deserialize_safe( b , k );
  if( r == nullptr )
   throw( PersistError( "ADS: a Roaring bitmap: corrupted" ) );
  const char * why = nullptr;
  if( ! ::roaring::api::roaring_bitmap_internal_validate( r , &why ) ) {
   ::roaring::api::roaring_bitmap_free( r );
   throw( PersistError( std::string( "ADS: a Roaring bitmap: corrupted: " ) +
			( why ? why : "?" ) ) );
   }
  if( used )
   *used = k;
  return( take( r ) );
  }

/*------------------------- THE STANDARD INTERFACE -------------------------*/

 /// the iterator on the items in increasing order, forward, the one of
 /// CRoaring
 class const_iterator
 {
  public:
  using value_type = std::uint32_t;        ///< the items
  using reference = std::uint32_t;         ///< an item, by value
  using difference_type = std::ptrdiff_t;  ///< the distances
  /// forward for the concepts of C++20
  using iterator_concept = std::forward_iterator_tag;
  /// input for the older algorithms, since `*it` is a value
  using iterator_category = std::input_iterator_tag;

  /// an iterator on no set, at its end
  const_iterator( void ) = default;

  /// the item
  reference operator*( void ) const { return( f_it.current_value ); }

  /// to the next item
  const_iterator & operator++( void ) {
   ::roaring::api::roaring_uint32_iterator_advance( &f_it );
   return( *this );
   }
  /// to the next item, returning the iterator before the step
  const_iterator operator++( int ) {
   auto t = *this;
   ++*this;
   return( t );
   }

  /// equal at the end, or on the same item
  bool operator==( const const_iterator & o ) const {
   return(
     ( f_it.has_value == o.f_it.has_value ) &&
     ( ! f_it.has_value || ( f_it.current_value == o.f_it.current_value ) ) );
   }

  private:
  friend class CRoaringContainers;

  /// the state of CRoaring
  ::roaring::api::roaring_uint32_iterator_t f_it{};

  };  // end( class const_iterator )

 /// the iterator on the smallest item
 [[nodiscard]] const_iterator begin( void ) const {
  const_iterator it;
  ::roaring::api::roaring_iterator_init( &f_r , &it.f_it );
  return( it );
  }

 /// the iterator past the largest item
 [[nodiscard]] const_iterator end( void ) const {
  return( const_iterator() );
  }

 /// the first item not smaller than \f$ x \f$, `end()` if none
 [[nodiscard]] const_iterator lowerBound( std::uint32_t x ) const {
  const_iterator it = begin();
  if( it.f_it.has_value )
   ::roaring::api::roaring_uint32_iterator_move_equalorlarger( &it.f_it , x );
  return( it );
  }

 /// the item of rank \f$ i \f$ (from 0), `end()` if
 /// \f$ i \ge \f$ `size()`
 [[nodiscard]] const_iterator select( std::size_t i ) const {
  std::uint32_t x = 0;
  if( ( i >= size() ) ||
      ! ::roaring::api::roaring_bitmap_select( &f_r , std::uint32_t( i ) ,
					       &x ) )
   return( end() );
  return( lowerBound( x ) );
  }

/*--------------------------------------------------------------------------*/
 private:
 /// the containers of the bitmap \f$ r \f$ of CRoaring, made by one of its
 /// functions, which frees \f$ r \f$ itself
 /// \throws std::bad_alloc if \f$ r \f$ is null
 static CRoaringContainers take( ::roaring::api::roaring_bitmap_t * r ) {
  if( r == nullptr )
   throw( std::bad_alloc() );
  CRoaringContainers s;
  std::swap( s.f_r , *r );  // r keeps the empty containers of s
  ::roaring::api::roaring_bitmap_free( r );
  return( s );
  }

 /// the counts of the containers, by CRoaring
 [[nodiscard]] ::roaring::api::roaring_statistics_t statistics( void ) const {
  ::roaring::api::roaring_statistics_t s;
  ::roaring::api::roaring_bitmap_statistics( &f_r , &s );
  return( s );
  }

 ::roaring::api::roaring_bitmap_t f_r;  ///< the bitmap of CRoaring

 };  // end( class CRoaringContainers )

/*--------------------------------------------------------------------------*/

}  // end( namespace detail )

ADS_CONFIG_END
}  // end( namespace ADS )

/*--------------------------------------------------------------------------*/

#endif /* CRoaringContainers.h included */

/*--------------------------------------------------------------------------*/
/*---------------------- End File CRoaringContainers.h ---------------------*/
/*--------------------------------------------------------------------------*/
