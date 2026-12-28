/*--------------------------------------------------------------------------*/
/*--------------------------- File EpochTable.h ----------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * A table with direct access whose places are emptied all at once in
 * \f$ O( 1 ) \f$ time, beyond the book: the keys are the integers in
 * \f$ [ 0 , m ) \f$, e.g., the values of a perfect hash of small range
 * (the ranks of the states of a small search space, the cells of a grid),
 * and each place holds its value and the epoch in which it was written, a
 * place being full only if its epoch is the current one. `clear()`
 * starts a new epoch instead of writing the places, so that a table used
 * by many short searches (one per call of a heuristic, one per iteration
 * of a deepening) costs each of them the places it touches; only when the
 * epochs of `E` are all used, once every \f$ 2^{8 \mathrm{sizeof}( E )} - 1
 * \f$ clears, are all the epochs written back to 0. The epoch 0 marks a
 * place never written, so that on an allocator `A` whose blocks are all 0
 * bits (`ZeroPageAllocator`, the default [see `HugePageAllocator.h`]) the
 * places are not written when the table is built, the system giving them
 * as 0s at their first access, and a table of many places faults in only
 * the pages that a search touches.
 *
 * `find_or_insert( k , make )` gives the value of \f$ k \f$, the one that
 * `make()` returns if \f$ k \f$ is not there, with one access, and
 * `find_or_insert( key , hash , make )` is the same with the interface of
 * `PointerTable` [see `PointerTable.h`], the hash the place and the key not
 * read (a perfect hash has no collision), so that a closed list of
 * pointers on a perfect hash is a drop-in for that table. The values are
 * of a type that is trivially copyable and destructible, since the places
 * of an old epoch are left as they are; a value that is not made is never
 * read.
 *
 * The contracts [see `Contract.h`]: every key below \f$ m \f$, and
 * `make()` of the interface of `PointerTable` returns a pointer that is not
 * nil; the invariant is that `size()` counts the places of the current
 * epoch, checked on tables of at most 1024 places only. The operations are
 * defined in `EpochTable.tpp`.
 *
 * \see P. Briggs, L. Torczon, An efficient representation for sparse
 *      sets, ACM Letters on Programming Languages and Systems 2(1-4),
 *      59-69, 1993, doi:10.1145/176454.176484 (sets cleared in
 *      \f$ O( 1 ) \f$ time)
 *
 * \author Donato Meoli \n
 *         Dipartimento di Informatica \n
 *         Università di Pisa \n
 *
 * \copyright &copy; by Donato Meoli
 */
/*--------------------------------------------------------------------------*/
/*------------------------------ DEFINITIONS -------------------------------*/
/*--------------------------------------------------------------------------*/

#ifndef __ADS_EpochTable
 #define __ADS_EpochTable
/* self-identification: #endif constant */

/*--------------------------------------------------------------------------*/
/*-------------------------------- INCLUDES --------------------------------*/
/*--------------------------------------------------------------------------*/

#include "ADS/Contract.h"
#include "ADS/dictionary/PointerTable.h"
#include "ADS/memory/HugePageAllocator.h"
#include "ADS/memory/Prefetch.h"

#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory>
#include <type_traits>
#include <utility>
#include <vector>

/*--------------------------------------------------------------------------*/
/*------------------------------- NAMESPACE --------------------------------*/
/*--------------------------------------------------------------------------*/

namespace ADS
{

/*--------------------------------------------------------------------------*/
/*---------------------------- CLASS EpochTable ----------------------------*/
/*--------------------------------------------------------------------------*/

/// the table with direct access of the keys in \f$ [ 0 , m ) \f$, each
/// place full only in the epoch in which it was written, so that `clear()`
/// takes \f$ O( 1 ) \f$ time but once every \f$ 2^{8 \mathrm{sizeof}( E
/// )} - 1 \f$ times (since 0.2.0)
template< class V , class E = std::uint8_t ,
	  class A = ZeroPageAllocator< std::byte > >
class EpochTable
{

 static_assert( std::is_trivially_copyable_v< V > &&
		  std::is_trivially_destructible_v< V > ,
		"the values of an EpochTable are trivially copyable and "
		"destructible" );
 static_assert( std::is_unsigned_v< E > , "an epoch is unsigned" );

/*--------------------------------------------------------------------------*/
 public:
 using Value = V;  ///< the type of the values
 using Epoch = E;  ///< the type of the epochs

 /// the empty table of the keys in \f$ [ 0 , m ) \f$
 explicit EpochTable( std::size_t m = 0 , const A & alloc = A() );

 /// the value of \f$ k \f$, nil if \f$ k \f$ is not there
 /// \pre \f$ k < m \f$
 ADS_LEVEL_TAG [[nodiscard]] const V * find( std::size_t k ) const;

 /// the same, the value writable
 /// \pre \f$ k < m \f$
 ADS_LEVEL_TAG [[nodiscard]] V * find( std::size_t k );

 /// the value of \f$ k \f$ and false; if \f$ k \f$ is not there, the value
 /// that `make()` returns, now in the table, and true
 /// \pre \f$ k < m \f$
 template< class Make >
 ADS_LEVEL_TAG std::pair< V * , bool > find_or_insert( std::size_t k ,
						      Make && make );

 /// the interface of `PointerTable`: the value of the place `hash`, a
 /// pointer, and false; if the place is empty, the pointer that `make()`
 /// returns, now in it, and true; the key is not read [see the file]
 /// \pre `hash` is below \f$ m \f$
 /// \post the result is not nil
 template< class K , class Make >
  requires std::is_pointer_v< V >
 ADS_LEVEL_TAG std::pair< V , bool >
 find_or_insert( const K & key , std::uint64_t hash , Make && make );

 /// the value of the place `hash`, nil if it is empty, with the interface
 /// of `PointerTable`
 /// \pre `hash` is below \f$ m \f$
 template< class K >
  requires std::is_pointer_v< V >
 ADS_LEVEL_TAG [[nodiscard]] V find( const K & key ,
				     std::uint64_t hash ) const;

 /// \f$ v \f$ the value of \f$ k \f$, whether it is there or not; true if
 /// it was not
 /// \pre \f$ k < m \f$
 ADS_LEVEL_TAG bool assign( std::size_t k , const V & v );

 /// \f$ k \f$ removed, if it is there; true if it was
 /// \pre \f$ k < m \f$
 ADS_LEVEL_TAG bool erase( std::size_t k );

 /// no key, in \f$ O( 1 ) \f$ time by a new epoch, in \f$ O( m ) \f$ when
 /// the epochs are all used
 ADS_LEVEL_TAG void clear( void );

 /// \f$ m \f$ places, all of them empty
 void resize( std::size_t m );

 /// brings in the cache the place of \f$ k \f$
 void prefetch( std::size_t k ) const;

 /// the number of keys
 [[nodiscard]] std::size_t size( void ) const { return( f_size ); }

 /// whether there is no key
 [[nodiscard]] bool empty( void ) const { return( f_size == 0 ); }

 /// the number of places, \f$ m \f$
 [[nodiscard]] std::size_t capacity( void ) const { return( f_C.size() ); }

 /// the current epoch, never 0
 [[nodiscard]] E epoch( void ) const { return( f_epoch ); }

 /// the memory of the places, in bytes
 [[nodiscard]] std::size_t bytes( void ) const {
  return( f_C.size() * sizeof( Cell ) );
  }

 /// `f( k , v )` on each key and its value, by increasing key,
 /// \f$ O( m ) \f$ time
 template< class F >
 void forEach( F && f ) const;

/*--------------------------------------------------------------------------*/
 private:
 /// a place: its value and the epoch in which it was written
 struct Cell
 {
  V value;  ///< the value, read only in the epoch of the place
  E epoch;  ///< the epoch of the value, 0 if never written
  };

 /// the allocator of the places, which builds nothing over the 0s of an
 /// allocator that declares them
 using CA = std::conditional_t<
   detail::kZeroedAllocator< A > ,
   detail::NoInitAllocator<
     typename std::allocator_traits< A >::template rebind_alloc< Cell > > ,
   typename std::allocator_traits< A >::template rebind_alloc< Cell > >;

 /// `size()` counts the places of the current epoch, \f$ O( m ) \f$
 [[nodiscard]] bool counted( void ) const;

 std::vector< Cell , CA > f_C;  ///< the places
 std::size_t f_size = 0;       ///< the number of keys
 E f_epoch = 1;                ///< the current epoch

 };  // end( class EpochTable )

/*--------------------------------------------------------------------------*/

}  // end( namespace ADS )

/*--------------------------------------------------------------------------*/
/*----------------------------- IMPLEMENTATION -----------------------------*/
/*--------------------------------------------------------------------------*/

#include "ADS/dictionary/impl/EpochTable.tpp"

/*--------------------------------------------------------------------------*/

#endif /* EpochTable.h included */

/*--------------------------------------------------------------------------*/
/*------------------------- End File EpochTable.h --------------------------*/
/*--------------------------------------------------------------------------*/
