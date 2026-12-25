/*--------------------------------------------------------------------------*/
/*---------------------------- File FastHash.h -----------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * The engineered hash functions of ADS, beyond the book [see
 * `HashFunctions.h` for those of section 7.1 and `UniversalHashing.h` for
 * the universal classes]: hashes of 64 bits for the tables, the filters and
 * the perfect hash functions, made of the folded product, the product of two
 * words on 128 bits whose two halves are XORed [see `foldedProduct()`]. Each
 * bit of the folded product depends on every bit of its factors that the
 * low half of the product does not lose, and a 64-bit processor computes
 * it by one multiplication, so that a word costs one product and a string
 * one product per 16 bytes.
 *
 * - `hashWord()` is the hash of a word, its folded product with the seed
 *   XORed with a constant;
 * - `hashBytes()` is the hash of a string of \f$ n \f$ bytes, by the
 *   length: up to 8 bytes, the string is read as one word, by two loads of
 *   4 bytes at its ends (overlapping below 8) or by its first, middle and
 *   last byte below 4, and its hash is the folded product of that word XOR
 *   the seed and of a constant XOR \f$ n \f$; from 9 to 16 bytes, the
 *   product of the two words that end at its ends; from 17 to 32, the XOR
 *   of the products of its first and its last 16 bytes, two products at
 *   once; from 33 to 64, four products at once, of its first and its last
 *   32 bytes, folded by a fifth one; these are inline, with no loop. Past 64
 *   bytes, out of line, up to 256 the blocks of 16 bytes are folded into a
 *   state, each by the product of its two words, one XORed with the state,
 *   by 6 independent states over each 96 bytes, and the last 16 bytes go
 *   through a last product with the state and \f$ n \f$; past 256, the
 *   string is cut into stripes of 64 bytes, i.e., 8 lanes of a word, each
 *   adding the product of the two halves of its word XOR a constant, and
 *   its word to the other lane of its pair, scrambled every 16 stripes (the
 *   stripes of XXH3), which the vectors of the processor do 2 to 8 lanes
 *   at a time with `ADS_WITH_HIGHWAY` [see `Simd.h`], with the same result
 *   as the scalar operations, and the 8 lanes are folded by 4 products and
 *   a last one;
 * - `FastHash< T >` is the hash of the integers, the enumerations, the
 *   pointers, the floating point numbers (\f$ +0 \f$ and \f$ -0 \f$ hashing
 *   the same) and the strings (`std::string`, `std::string_view` and the C
 *   strings), by `hashWord()` and `hashBytes()`; it declares
 *   `is_avalanching` (the convention of Boost), so that `FlatHashTable`
 *   [see `FlatHashTable.h`] and the tables of Boost take its hash as it is,
 *   and its `hash64()` gives the 64 bits of the hash also where a
 *   `std::size_t` has 32, which the tables, filters and perfect hash
 *   functions of ADS take by `detail::hash64()`;
 *   `DefaultHash< K >` is `FastHash< K >` when it is defined and
 *   `std::hash< K >` otherwise, the default hash of the engineered tables
 *   and filters.
 *
 * Every bit of a hash depends on every bit of the key, the high half of a
 * product carrying the bits that its low half loses, which is what a hash
 * table needs; a single product does not give the full avalanche that the
 * statistical batteries ask (one bit of a key flips each bit of the hash
 * with probability near \f$ 1 / 2 \f$, not exactly \f$ 1 / 2 \f$), as for
 * the hashes of the short strings of Abseil. The functions are not
 * cryptographic: a string chosen to make a factor of a product 0 loses the
 * bits of the other one, and anyone who knows the seed can make collisions;
 * a table that faces adversarial keys must use a seed drawn at random. A
 * word is read in the byte order of the machine, so the hashes differ
 * between little and big endian machines.
 *
 * The contracts [see `Contract.h`]: a string of \f$ n \f$ bytes from a
 * pointer that is not nil when \f$ n > 0 \f$. The functions are defined in
 * `FastHash.tpp`.
 *
 * \see M. Thorup, High speed hashing for integers and strings, 2015,
 *      arXiv:1504.06804, doi:10.48550/arXiv.1504.06804 (the multiply-shift
 *      hashing and its analysis)
 * \see J. M. Lopez Munoz, Inside boost::unordered_flat_map, 2022 (the
 *      folded product as the mixing of a hash)
 * \see Wang Yi, wyhash, 2019, https://github.com/wangyi-fudan/wyhash (the
 *      folded product of the words of a string, the overlapping loads of
 *      its short tails)
 * \see Y. Collet, XXH3, 2019, https://github.com/Cyan4973/xxHash (the
 *      stripes of the long strings in vectors)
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

#ifndef __ADS_FastHash
 #define __ADS_FastHash
/* self-identification: #endif constant */

/*--------------------------------------------------------------------------*/
/*------------------------------ INCLUDES ----------------------------------*/
/*--------------------------------------------------------------------------*/

#include "ADS/Abi.h"
#include "ADS/Contract.h"
#include "ADS/Portable.h"
#include "ADS/Wide.h"
#include "ADS/Simd.h"
#include "ADS/memory/Prefetch.h"

#include <array>
#include <bit>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <functional>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>

/*--------------------------------------------------------------------------*/
/*--------------------------- NAMESPACE ------------------------------------*/
/*--------------------------------------------------------------------------*/

namespace ADS
{

ADS_ABI_BEGIN

/*--------------------------------------------------------------------------*/
/*--------------------------- THE HASH FUNCTIONS ---------------------------*/
/*--------------------------------------------------------------------------*/

/// the product \f$ a b \f$ on 128 bits, its low and its high half
struct Product128
{
 std::uint64_t lo ,  ///< the low half, \f$ a b \bmod 2^{64} \f$
   hi;              ///< the high half, \f$ \lfloor a b / 2^{64} \rfloor \f$
 };

/// the product \f$ a b \f$ on 128 bits
[[nodiscard]] [[gnu::always_inline]] constexpr Product128
product128( std::uint64_t a , std::uint64_t b );

/// the folded product: the low half of \f$ a b \f$ on 128 bits XOR its
/// high half,
/// \f$ ( a b \bmod 2^{64} ) \oplus \lfloor a b / 2^{64} \rfloor \f$
[[nodiscard]] ADS_ALWAYS_INLINE constexpr std::uint64_t
foldedProduct( std::uint64_t a , std::uint64_t b );

/// the hash of the word \f$ x \f$ under the seed, the folded product of
/// \f$ x \f$ and of the seed XOR a constant
[[nodiscard]] ADS_ALWAYS_INLINE constexpr std::uint64_t
hashWord( std::uint64_t x , std::uint64_t seed = 0 );

/// the hash of the \f$ n \f$ bytes from \f$ p \f$ under the seed
///
/// In pseudocode (the folded products of wyhash and the stripes of XXH3,
/// beyond the book), \f$ g \f$ the folded product, \f$ c_i \f$ constants and
/// \f$ w( i ) \f$ the word of the 8 bytes from the byte \f$ i \f$; the cases
/// up to 64 bytes have no loop:
/// \f[
/// \class{pseudocode}{\begin{array}{r@{\quad}l}
/// 1 & \textbf{function}\ \mathrm{hashBytes}( p , n , s ) \cr
/// 2 & \quad \textbf{if}\ n \le 8\ \textbf{then return}\ g( x \oplus s ,
///     c_1 \oplus n )\quad \triangleright\ x \text{ the bytes as a word} \cr
/// 3 & \quad \textbf{if}\ n \le 16\ \textbf{then return}\ g \text{ of the }
///     \text{words } w( 0 ) \text{ and } w( n - 8 ) \cr
/// 4 & \quad \textbf{if}\ n \le 32\ \textbf{then return}\ \text{the XOR of }
///     g \text{ on the first and on the last 16 bytes} \cr
/// 5 & \quad \textbf{if}\ n \le 64\ \textbf{then return}\ g \text{ of the }
///     \text{four products of the first and the last 32 bytes} \cr
/// 6 & \quad \textbf{if}\ n \le 256\ \textbf{then} \cr
/// 7 & \qquad \text{fold the blocks of 16 bytes into 6 states, each}
///     \ h \gets g( w( i ) \oplus c , w( i + 8 ) \oplus h ) \cr
/// 8 & \qquad \textbf{return}\ g \text{ of the states, the last 16 bytes }
///     \text{and } n \cr
/// 9 & \quad \text{add to 8 lanes the stripes of 64 bytes, each lane }
///     \text{the product of the halves of its word} \cr
/// 10 & \quad \textbf{return}\ g \text{ of the lanes folded by 4 products}
/// \end{array}}
/// \f]
/// The cases up to 64 bytes are always inlined, the longer strings are
/// hashed out of line.
/// \pre \f$ p \f$ is not nil if \f$ n > 0 \f$
[[nodiscard]] ADS_ALWAYS_INLINE std::uint64_t
hashBytes( const void * p , std::size_t n , std::uint64_t seed = 0 );

/*--------------------------------------------------------------------------*/
/*---------------------------- CLASS FastHash ------------------------------*/
/*--------------------------------------------------------------------------*/

/// the hash of the values of `T`, for the integers, the enumerations, the
/// pointers, the floating point numbers (\f$ +0 \f$ and \f$ -0 \f$ the same)
/// by `hashWord()`, and the strings by `hashBytes()`
template< class T >
struct FastHash;

/// \cond
// the hash of an integer, an enumeration, a pointer or a floating point
// number, +0 and -0 the same; out of the documentation, which describes it
// with the primary template
template< class T >
 requires( std::is_integral_v< T > || std::is_enum_v< T > ||
	   std::is_pointer_v< T > ||
	   ( std::is_floating_point_v< T > && ( sizeof( T ) <= 8 ) ) )
struct FastHash< T >
{
 using is_avalanching = void;  ///< the hash needs no further mixing

 std::uint64_t seed = 0;

 /// the seed written to, or read from, the archive \f$ a \f$ [see
 /// `Persistence.h`]
 template< class A >
 void persist( A & a ) {
  a( seed );
  }

 /// the 64 bits of the hash of \f$ x \f$, whatever the bits of a
 /// `std::size_t`
 [[nodiscard]] std::uint64_t hash64( T x ) const noexcept {
  if constexpr( std::is_pointer_v< T > )
   return( hashWord( std::uint64_t( reinterpret_cast< std::uintptr_t >( x ) ) ,
		      seed ) );
  else if constexpr( std::is_enum_v< T > )
   return(
     hashWord( std::uint64_t( std::underlying_type_t< T >( x ) ) , seed ) );
  else if constexpr( std::is_floating_point_v< T > ) {
   if( x == T( 0 ) )
    x = T( 0 );  // -0 == +0
   std::uint64_t w = 0;
   std::memcpy( &w , &x , sizeof( T ) );
   return( hashWord( w , seed ) );
   }
  else
   return( hashWord( std::uint64_t( x ) , seed ) );
  }

 /// the hash of \f$ x \f$, the low bits of `hash64()` that a
 /// `std::size_t` holds
 [[nodiscard]] std::size_t operator()( T x ) const noexcept {
  return( std::size_t( hash64( x ) ) );
  }
 };

/// \endcond

/// the hash of a string, by its bytes; any `std::string_view`,
/// `std::string` and C string with the same characters hash the same
template<>
struct FastHash< std::string_view >
{
 using is_avalanching = void;  ///< the hash needs no further mixing
 /// for the lookups by any string, in the tables that have them (Boost,
 /// the unordered containers of C++20); the tables of ADS look up by the
 /// key type alone
 using is_transparent = void;
 std::uint64_t seed = 0;       ///< the seed of `hashBytes()`

 /// the seed written to, or read from, the archive \f$ a \f$ [see
 /// `Persistence.h`]
 template< class A >
 void persist( A & a ) {
  a( seed );
  }

 /// `hashBytes()` of the characters of \f$ s \f$, on 64 bits
 [[nodiscard]] std::uint64_t hash64( std::string_view s ) const noexcept {
  return( hashBytes( s.data() , s.size() , seed ) );
  }

 /// the low bits of `hash64()` that a `std::size_t` holds
 [[nodiscard]] std::size_t operator()( std::string_view s ) const noexcept {
  return( std::size_t( hash64( s ) ) );
  }
 };

/// the hash of a `std::string`, that of its characters
template<>
struct FastHash< std::string > : FastHash< std::string_view >
{ };

/// the hash of a C string, that of its characters
template<>
struct FastHash< const char * > : FastHash< std::string_view >
{ };

ADS_ABI_END

namespace detail
{
ADS_ABI_BEGIN

/// `std::hash< K >`, or `FastHash< K >` if it is defined
template< class K >
struct DefaultHashOf
{
 using type = std::hash< K >;
 };

template< class K >
 requires requires { sizeof( FastHash< K > ); }
struct DefaultHashOf< K >
{
 using type = FastHash< K >;
 };

/// true if the hash `H` gives the 64 bits of its hash of a `K` by a member
/// `hash64()`, as `FastHash` does, which a `std::size_t` of 32 bits would
/// cut to their low half
template< class H , class K >
inline constexpr bool kHash64 = requires( const H & h , const K & k )
{
 { h.hash64( k ) } -> std::same_as< std::uint64_t >;
 };

/// the hash of 64 bits of \f$ k \f$ by \f$ h \f$: its `hash64()` if it has
/// one [see `kHash64`], what it returns otherwise
template< class H , class K >
[[nodiscard]] ADS_ALWAYS_INLINE constexpr std::uint64_t hash64( const H & h ,
								const K & k )
{
 if constexpr( kHash64< H , K > )
  return( h.hash64( k ) );
 else
  return( std::uint64_t( h( k ) ) );
 }

/// true if `hash64( h , k )` [see above] needs no further mixing: the hash
/// declares `is_avalanching` (the convention of Boost) and gives 64 bits,
/// by `hash64()` or by a result of 64 bits; a hash that declares it on a
/// `std::size_t` of 32 bits is mixed as any other
template< class H , class K >
inline constexpr bool kAvalanching64 =
  requires { typename H::is_avalanching; } &&
  ( kHash64< H , K > || ( sizeof( decltype( std::declval< const H & >()(
			   std::declval< const K & >() ) ) ) >= 8 ) );

/// true if the hash of a `K` reads memory that the `K` points to, as for the
/// strings: a rebuild of a table then prefetches it some keys ahead
template< class K >
inline constexpr bool kIndirectKey = requires( const K & k )
{
 { k.data() } -> std::convertible_to< const void * >;
 k.size();
 };

/// brings into the cache the first line of what the key `k` points to, if
/// its hash reads it [see `kIndirectKey`], else nothing
template< class K >
inline void prefetchKey( const K & k )
{
 if constexpr( kIndirectKey< K > )
  ADS::detail::prefetchLine( static_cast< const void * >( k.data() ) );
 else
  ( void )k;
 }

ADS_ABI_END
}  // end( namespace detail )

ADS_ABI_BEGIN

/// the hash of the engineered tables and filters of ADS: `FastHash< K >`
/// for the integers, the enumerations, the pointers, the floating point
/// numbers and the strings, `std::hash< K >` for any other `K`
template< class K >
using DefaultHash = typename detail::DefaultHashOf< K >::type;

/*--------------------------------------------------------------------------*/

ADS_ABI_END

}  // end( namespace ADS )

/*--------------------------------------------------------------------------*/
/*-------------------------- IMPLEMENTATION --------------------------------*/
/*--------------------------------------------------------------------------*/

#include "ADS/dictionary/impl/FastHash.tpp"

/*--------------------------------------------------------------------------*/

#endif /* FastHash.h included */

/*--------------------------------------------------------------------------*/
/*-------------------------- End File FastHash.h ---------------------------*/
/*--------------------------------------------------------------------------*/
