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
 * product carrying the bits that its low half loses; but one folded
 * product of a key XOR a word and of a fixed factor is close to linear in
 * the key: on keys that differ only in some bits, e.g., the words
 * \f$ k 2^{32} \f$ or strings that differ in 4 bytes, its hashes lie on a
 * lattice, so that the bins and the fingerprints that a table or a filter
 * takes from their high and low bits are not uniform for a positive
 * fraction of the seeds (the false positives of a prefix filter up to 169
 * times the analysis), and one bit of a key flips some bits of the hash
 * always or never. The keyed hashes (since 0.2.0) therefore end with the
 * mixed product of wyhash and rapidhash [see `FastHash< T >`]: the product
 * on 128 bits of the key XOR a word and of another word, its halves XORed
 * with two more words and folded by a second product; then each bit of a
 * key flips each bit of the hash with probability \f$ 1 / 2 \f$ within the
 * noise of the measure, and the sets
 * \f$ k 2^c \f$, \f$ k s \f$, the codes of Gray and the counters in any 4
 * bytes of a string fill the bins as random keys do, under every seed
 * measured. The same holds for the strings: the paths whose last product
 * takes words of the string (up to 32 bytes, and the last 16 bytes from 65
 * to 256) mix it, those from 33 to 64 bytes and past 256 already end in a
 * product of products. The published functions keep the single product,
 * and the values of 0.1.0.
 *
 * The words XORed with those of a string, in the factors of the products
 * that the seed does not enter, are those of a `HashKey` (since 0.2.0):
 * the free function `hashBytes()` of three arguments takes the published
 * one, the hexadecimal digits of \f$ \pi \f$, under which anyone can make
 * collisions whatever the seed (a word equal to a constant makes a factor
 * 0: the \f$ 2^{64} \f$ strings of 16 bytes whose last word is the second
 * constant XOR 16 hash to 0, and longer strings lose the state by such a
 * word), so that it is the hash of the keys that nobody chooses against
 * the program; `FastHash` takes the key that `HashKey( s )` derives from
 * its seed \f$ s \f$ by SplitMix64, so that each factor of each product
 * holds a word that only the seed gives, and its default seed is
 * `processHashSeed()` [see `RandomHashing.h`], drawn from the seed of the
 * process and the same for all the hashes made by default in it. Whoever does
 * not know the seed can neither make
 * a factor 0 nor two products equal, so that the strings that collide
 * under the published key spread as random strings do; whoever knows it
 * can still make collisions, since the functions are not cryptographic.
 * `FastHash::published( s )` is the hash of the versions before 0.2.0,
 * that of the published key, which the files of the version 1 of the
 * format of `Persistence.h` hold and are read with. A word is read
 * little-endian on every machine (the vectors of the stripes only on a
 * little-endian one, the scalar code on the others), so the hashes are the
 * same on little and big endian machines.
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
#include "ADS/dictionary/RandomHashing.h"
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

/// the words of the hashes of the strings in place of the published
/// constants: 7 words for the strings up to 256 bytes and 32 for the
/// stripes of the longer ones [see `hashBytes()`] (since 0.2.0)
struct HashKey
{
 std::uint64_t k[ 7 ];   ///< the words of the products up to 256 bytes
 std::uint64_t t[ 32 ];  ///< the words of the stripes past 256 bytes

 /// the key of the seed \f$ s \f$: the 39 words that SplitMix64 draws from
 /// \f$ s \f$, which no adversary foresees if \f$ s \f$ is random
 explicit constexpr HashKey( std::uint64_t s );

 /// the published key, the hexadecimal digits of \f$ \pi \f$ and the words
 /// that SplitMix64 draws from the first of them: the constants of the
 /// hashes of the versions before 0.2.0
 [[nodiscard]] static constexpr HashKey published( void );

 /// true if the two keys have the same words
 constexpr bool operator==( const HashKey & ) const = default;
 };

ADS_ABI_END

namespace detail
{
ADS_ABI_BEGIN

/// `HashKey( s )`, drawn once per thread for the last \f$ s \f$ asked,
/// the key of the hashes made by default [see `processHashSeed()`]
[[nodiscard]] const HashKey & processHashKey( std::uint64_t s );

/// the mixed product of \f$ a \f$ and \f$ b \f$ under \f$ c \f$ and
/// \f$ d \f$, the last step of the keyed hashes [see `FastHash.tpp`]
[[nodiscard]] ADS_ALWAYS_INLINE constexpr std::uint64_t
mixedProduct( std::uint64_t a , std::uint64_t b , std::uint64_t c ,
	      std::uint64_t d );

ADS_ABI_END
}  // end( namespace detail )

ADS_ABI_BEGIN

/// the hash of the \f$ n \f$ bytes from \f$ p \f$ under the seed and the
/// published key [see `HashKey`]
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

/// the hash of the \f$ n \f$ bytes from \f$ p \f$ under the seed and the
/// key \f$ K \f$, the same functions with the words of \f$ K \f$ in place
/// of the published constants, whose last product, where it takes words of
/// the string (up to 32 bytes and from 65 to 256), is mixed by the words 5
/// and 6 of \f$ K \f$ [see `FastHash.h`] (since 0.2.0): under
/// `HashKey::published()` it is not the hash of the published key
/// \pre \f$ p \f$ is not nil if \f$ n > 0 \f$
[[nodiscard]] ADS_ALWAYS_INLINE std::uint64_t hashBytes( const void * p ,
							 std::size_t n ,
							 std::uint64_t seed ,
							 const HashKey & K );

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

 /// the hash of the seed of the hashes of the process, `processHashSeed()`
 /// [see `RandomHashing.h`]
 FastHash( void ) : FastHash( processHashSeed() ) { }

 /// the hash of the seed \f$ s \f$, the same in every run:
 /// \f$ h( x ) = m( x \oplus a , b , c , d ) \f$, \f$ m \f$ the mixed
 /// product of wyhash, \f$ ( p \bmod 2^{64} ) \oplus c \f$ and
 /// \f$ \lfloor p / 2^{64} \rfloor \oplus d \f$ folded, \f$ p \f$ the
 /// product of its first two arguments on 128 bits, and \f$ a \f$,
 /// \f$ b \f$, \f$ c \f$, \f$ d \f$ the words 0, 1, 5 and 6 of
 /// `HashKey( s )`
 explicit FastHash( std::uint64_t s ) : f_seed( s ) , f_keyed( 1 ) {
  rekey();
  }

 /// the hash of the versions before 0.2.0 under the seed \f$ s \f$,
 /// `hashWord( x , s )`
 [[nodiscard]] static FastHash published( std::uint64_t s = 0 ) {
  FastHash h( s );
  h.f_keyed = 0;
  h.rekey();
  return( h );
  }

 /// the hash of the seed 0, the same in every run and in every process,
 /// the default of the structures that merge with others
 [[nodiscard]] static FastHash fixed( void ) { return( FastHash( 0 ) ); }

 /// the seed
 [[nodiscard]] std::uint64_t seed( void ) const { return( f_seed ); }

 /// true if the hash is `published()`, that of the versions before 0.2.0
 [[nodiscard]] bool isPublished( void ) const { return( f_keyed == 0 ); }

 /// true if the two hashes are the same function
 bool operator==( const FastHash & o ) const {
  return( ( f_seed == o.f_seed ) && ( f_keyed == o.f_keyed ) );
  }

 /// the seed, and whether the hash is keyed, written to, or read from, the
 /// archive \f$ a \f$ [see `Persistence.h`]; a file of the version 1 of
 /// the format has the seed only, of a `published()` hash
 template< class A >
 void persist( A & a ) {
  if constexpr( A::loading ) {
   if constexpr( requires { a.format(); } )
    if( a.format() < 2 ) {
     a( f_seed );
     f_keyed = 0;
     rekey();
     return;
     }
   a( f_seed , f_keyed );
   a.require( f_keyed <= 1 , "the kind of a FastHash" );
   rekey();
   }
  else
   a( f_seed , f_keyed );
  }

 /// the 64 bits of the hash of \f$ x \f$, whatever the bits of a
 /// `std::size_t`
 [[nodiscard]] std::uint64_t hash64( T x ) const noexcept {
  if constexpr( std::is_pointer_v< T > )
   return( word( std::uint64_t( reinterpret_cast< std::uintptr_t >( x ) ) ) );
  else if constexpr( std::is_enum_v< T > )
   return( word( std::uint64_t( std::underlying_type_t< T >( x ) ) ) );
  else if constexpr( std::is_floating_point_v< T > ) {
   if( x == T( 0 ) )
    x = T( 0 );  // -0 == +0
   std::uint64_t w = 0;
   std::memcpy( &w , &x , sizeof( T ) );
   return( word( w ) );
   }
  else
   return( word( std::uint64_t( x ) ) );
  }

 /// the hash of \f$ x \f$, the low bits of `hash64()` that a
 /// `std::size_t` holds
 [[nodiscard]] std::size_t operator()( T x ) const noexcept {
  return( std::size_t( hash64( x ) ) );
  }

 private:
 /// the words of the hash from the seed and its kind
 void rekey( void );

 /// the hash of the word \f$ w \f$
 [[nodiscard]] std::uint64_t word( std::uint64_t w ) const noexcept {
  if( f_keyed ) [[likely]]
   return( detail::mixedProduct( w ^ f_a , f_b , f_c , f_d ) );
  return( foldedProduct( w ^ f_a , f_b ) );
  }

 std::uint64_t f_a = 0;       ///< the word XORed with the key
 std::uint64_t f_b = 0;       ///< the other factor
 std::uint64_t f_c = 0;       ///< the word XORed with the low half
 std::uint64_t f_d = 0;       ///< the word XORed with the high half
 std::uint64_t f_seed = 0;    ///< the seed
 std::uint64_t f_keyed = 1;   ///< 1 if keyed, 0 if published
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

 /// the hash of the seed of the hashes of the process, `processHashSeed()`
 /// [see `RandomHashing.h`], whose key is drawn once per thread
 FastHash( void ) : FastHash( processHashSeed() , 0 ) { }

 /// the hash of the seed \f$ s \f$ and of the key `HashKey( s )`, the same
 /// in every run
 explicit FastHash( std::uint64_t s ) : f_key( s ) , f_seed( s ) { }

 /// the hash of the versions before 0.2.0 under the seed \f$ s \f$,
 /// `hashBytes()` of the published key
 [[nodiscard]] static FastHash published( std::uint64_t s = 0 ) {
  FastHash h( s );
  h.f_key = HashKey::published();
  h.f_keyed = 0;
  return( h );
  }

 /// the hash of the seed 0, the same in every run and in every process,
 /// the default of the structures that merge with others
 [[nodiscard]] static FastHash fixed( void ) { return( FastHash( 0 ) ); }

 /// the seed
 [[nodiscard]] std::uint64_t seed( void ) const { return( f_seed ); }

 /// true if the hash is `published()`, that of the versions before 0.2.0
 [[nodiscard]] bool isPublished( void ) const { return( f_keyed == 0 ); }

 /// true if the two hashes are the same function
 bool operator==( const FastHash & o ) const {
  return( ( f_seed == o.f_seed ) && ( f_keyed == o.f_keyed ) );
  }

 /// the seed, and whether the hash is keyed, written to, or read from, the
 /// archive \f$ a \f$ [see `Persistence.h`]; a file of the version 1 of
 /// the format has the seed only, of a `published()` hash
 template< class A >
 void persist( A & a ) {
  if constexpr( A::loading ) {
   if constexpr( requires { a.format(); } )
    if( a.format() < 2 ) {
     a( f_seed );
     *this = published( f_seed );
     return;
     }
   a( f_seed , f_keyed );
   a.require( f_keyed <= 1 , "the kind of a FastHash" );
   *this = f_keyed ? FastHash( f_seed ) : published( f_seed );
   }
  else
   a( f_seed , f_keyed );
  }

 /// `hashBytes()` of the characters of \f$ s \f$ under the seed and the
 /// key, on 64 bits
 [[nodiscard]] std::uint64_t hash64( std::string_view s ) const noexcept {
  if( f_keyed ) [[likely]]
   return( hashBytes( s.data() , s.size() , f_seed , f_key ) );
  return( hashBytes( s.data() , s.size() , f_seed ) );
  }

 /// the low bits of `hash64()` that a `std::size_t` holds
 [[nodiscard]] std::size_t operator()( std::string_view s ) const noexcept {
  return( std::size_t( hash64( s ) ) );
  }

 private:
 /// the hash of the seed \f$ s \f$ by the key of the thread for it
 FastHash( std::uint64_t s , int )
     : f_key( detail::processHashKey( s ) ) , f_seed( s ) { }

 HashKey f_key;              ///< the key
 std::uint64_t f_seed;       ///< the seed
 std::uint64_t f_keyed = 1;  ///< 1 if keyed, 0 if published
 };

/// the hash of a `std::string`, that of its characters
template<>
struct FastHash< std::string > : FastHash< std::string_view >
{
 using Base = FastHash< std::string_view >;  ///< the hash of the characters
 using Base::Base;

 /// the hash of the seed of the hashes of the process [see
 /// `FastHash< std::string_view >`]
 FastHash( void ) = default;

 /// the hash of the characters \f$ h \f$
 explicit FastHash( const Base & h ) : Base( h ) { }

 /// `FastHash< std::string_view >::published( s )`
 [[nodiscard]] static FastHash published( std::uint64_t s = 0 ) {
  return( FastHash( Base::published( s ) ) );
  }

 /// `FastHash< std::string_view >::fixed()`
 [[nodiscard]] static FastHash fixed( void ) {
  return( FastHash( Base::fixed() ) );
  }
 };

/// the hash of a C string, that of its characters
template<>
struct FastHash< const char * > : FastHash< std::string_view >
{
 using Base = FastHash< std::string_view >;  ///< the hash of the characters
 using Base::Base;

 /// the hash of the seed of the hashes of the process [see
 /// `FastHash< std::string_view >`]
 FastHash( void ) = default;

 /// the hash of the characters \f$ h \f$
 explicit FastHash( const Base & h ) : Base( h ) { }

 /// `FastHash< std::string_view >::published( s )`
 [[nodiscard]] static FastHash published( std::uint64_t s = 0 ) {
  return( FastHash( Base::published( s ) ) );
  }

 /// `FastHash< std::string_view >::fixed()`
 [[nodiscard]] static FastHash fixed( void ) {
  return( FastHash( Base::fixed() ) );
  }
 };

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

/// the hash `H` of the structures that merge with others or keep no hash
/// in their files: `H::fixed()` if `H` has one [see `FastHash`], `H()`
/// otherwise
template< class H >
[[nodiscard]] H fixedHash( void )
{
 if constexpr( requires {
		{ H::fixed() } -> std::same_as< H >;
	        } )
  return( H::fixed() );
 else
  return( H() );
 }

/// the hash `H` of the files written before 0.2.0 by the structures that
/// kept none in them: `H::published()` if `H` has one, `H()` otherwise
template< class H >
[[nodiscard]] H publishedHash( void )
{
 if constexpr( requires {
		{ H::published() } -> std::same_as< H >;
	        } )
  return( H::published() );
 else
  return( H() );
 }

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
