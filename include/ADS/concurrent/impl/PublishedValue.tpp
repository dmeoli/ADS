/*--------------------------------------------------------------------------*/
/*------------------------ File PublishedValue.tpp -------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * A value of a trivially copyable type that one writer stores and any
 * thread loads with no lock, whatever its size: the atomic of the type
 * when it is free of locks, a seqlock on two copies otherwise. A detail
 * of the structures of the area shared by threads [see
 * `StealablePriorityQueue.h` and `Incumbent.h`].
 *
 * \author Donato Meoli \n
 *         Dipartimento di Informatica \n
 *         Università di Pisa \n
 *
 * \copyright &copy; by Donato Meoli
 */
/*--------------------------------------------------------------------------*/

#ifndef __ADS_PublishedValue
 #define __ADS_PublishedValue
/* self-identification: #endif constant */

#include "ADS/concurrent/impl/Spin.tpp"

#include <array>
#include <atomic>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <type_traits>

namespace ADS
{
ADS_CONFIG_BEGIN

namespace detail
{

/// the object of the trivially copyable type T whose bytes are all zero
template< class T >
[[nodiscard]] inline T zeroValue( void ) noexcept
{
 static_assert( sizeof( std::array< unsigned char , sizeof( T ) > ) ==
		sizeof( T ) );
 return( std::bit_cast< T >( std::array< unsigned char , sizeof( T ) >{} ) );
 }

/// a value of the trivially copyable type T that one writer at a time
/// stores (one thread, or the threads that hold a lock in turn, so that
/// each store happens before the next) and that any thread loads with no
/// lock, all the bytes of T zero at the start (T needs no default
/// constructor). When `std::atomic< T >`
/// is always free of locks, the value is that atomic, and its loads and
/// stores keep the order they are given (`plain`). Otherwise (e.g., 16
/// bytes on most targets, where `std::atomic< T >` would take a lock and
/// GCC would call libatomic), it is a seqlock of Boehm on two copies of T,
/// each in atomic words free of locks with a counter: `store()` writes the
/// two copies one after the other, each between an odd and an even value
/// of its counter, by stores with release, and `load()` reads a copy by
/// loads with acquire between two reads of its counter, so that every
/// access is atomic and none is a data race. A store is then wait-free,
/// \f$ 2 ( w + 2 ) \f$ stores for \f$ w \f$ words, and a load is
/// lock-free: it returns, whole, the value of one store (never a mix of
/// two), not older than the last store that happens before it nor than
/// the value of an earlier load of the same thread, and it fails on a copy
/// only when the writer was in that copy, so that a writer stopped in a
/// store never blocks it (Remark 24.2 of the manual).
/// Its loads acquire and its stores release, whatever the order given;
/// with words of 32 bits, a load that stays in one copy across
/// \f$ 2^{31} \f$ stores could see its counter wrap
/// \see H.-J. Boehm, Can seqlocks get along with programming language
///      memory models?, Proceedings of MSPC 2012, 12-20, 2012,
///      doi:10.1145/2247684.2247688
template< class T , bool = std::atomic< T >::is_always_lock_free >
 requires std::is_trivially_copyable_v< T >
class PublishedValue
{
 public:
 /// whether the value is a plain `std::atomic< T >`
 static constexpr bool plain = true;
 /// the value T with all its bytes zero
 PublishedValue( void ) noexcept : f_v( zeroValue< T >() ) { }
 /// x stored, by the writer alone, with the order o
 void store( const T & x ,
	     std::memory_order o ) noexcept { f_v.store( x , o ); }
 /// the value, loaded with the order o
 [[nodiscard]] T load( std::memory_order o ) const noexcept {
  return( f_v.load( o ) );
  }

 private:
 std::atomic< T > f_v;  ///< the value
 };

/// the seqlock of `PublishedValue` for a T that `std::atomic` would lock
template< class T >
 requires std::is_trivially_copyable_v< T >
class PublishedValue< T , false >
{
 public:
 /// whether the value is a plain `std::atomic< T >`
 static constexpr bool plain = false;
 /// the value T with all its bytes zero
 PublishedValue( void ) noexcept = default;

 /// x stored, by the writer alone: each copy in turn, its counter odd
 /// while its words change; the order is release whatever o
 void store( const T & x , std::memory_order ) noexcept {
  std::array< Word , w > b{};
  std::memcpy( b.data() , &x , sizeof( T ) );
  for( Copy & c : f_c ) {
   const Word s = c.seq.load( std::memory_order_relaxed );
   // the odd counter with release, so that a load that reads it sees
   // every store before it, the other copy included
   c.seq.store( s + 1 , std::memory_order_release );
   // each word with release, so that a load that reads it sees the odd
   // counter at its second read of the counter
   for( std::size_t j = 0 ; j < w ; ++j )
    c.v[ j ].store( b[ j ] , std::memory_order_release );
   c.seq.store( s + 2 , std::memory_order_release );
   }
  }

 /// the value of a store, whole: the first copy whose counter is even and
 /// the same before and after its words; the order is acquire whatever o
 [[nodiscard]] T load( std::memory_order ) const noexcept {
  std::array< Word , w > b;
  for( ; ; ) {
   for( const Copy & c : f_c ) {
    const Word s = c.seq.load( std::memory_order_acquire );
    if( s & 1 )
     continue;  // the writer is in this copy
    for( std::size_t j = 0 ; j < w ; ++j )
     b[ j ] = c.v[ j ].load( std::memory_order_acquire );
    if( c.seq.load( std::memory_order_acquire ) == s ) {
     std::array< unsigned char , sizeof( T ) > r;
     std::memcpy( r.data() , b.data() , sizeof( T ) );
     return( std::bit_cast< T >( r ) );
     }
    }
   spinPause();  // the writer has finished a copy meanwhile
   }
  }

 private:
 /// the word of the copies, the largest free of locks
 using Word =
   std::conditional_t< std::atomic< std::uint64_t >::is_always_lock_free ,
		       std::uint64_t , std::uint32_t >;
 static_assert( std::atomic< Word >::is_always_lock_free );
 /// the words of a copy
 static constexpr std::size_t w =
   ( sizeof( T ) + sizeof( Word ) - 1 ) / sizeof( Word );
 /// a copy of the value and its counter, odd while the writer is in it
 struct Copy
 {
  std::atomic< Word > seq{ 0 };  ///< the counter
  std::atomic< Word > v[ w ]{};  ///< the bytes of the value
  };
 Copy f_c[ 2 ];  ///< the two copies
 };

}  // end( namespace detail )

ADS_CONFIG_END
}  // end( namespace ADS )

#endif /* PublishedValue.tpp included */

/*--------------------------------------------------------------------------*/
/*---------------------- End File PublishedValue.tpp -----------------------*/
/*--------------------------------------------------------------------------*/
