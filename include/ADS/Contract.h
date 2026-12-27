/*--------------------------------------------------------------------------*/
/*---------------------------- File Contract.h -----------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * The contracts of ADS: the preconditions, the postconditions and the
 * invariants of the operations, checked at run time by four macros that
 * mirror the contracts of C++26 (`pre`, `post` and `contract_assert`), so
 * that they can be replaced by them when the compilers support them:
 *
 * - `ADS_PRE( c )`, at the start of an operation, what the caller must
 *   ensure (e.g., `! empty()` before `deleteMin()`);
 * - `ADS_POST( c )`, at the end, what the operation ensures, when it costs
 *   no more than the operation itself;
 * - `ADS_INVARIANT( c )`, at the end of the operations that change a
 *   structure, its invariant (e.g., the order of a heap), which usually
 *   costs \f$ O( n ) \f$ and is meant for the tests;
 * - `ADS_AUDIT( c )`, a precondition or a postcondition that costs more
 *   than the operation (e.g., a sorted vector before a binary search),
 *   checked with the invariants.
 *
 * The level `ADS_CONTRACTS` chooses which are checked: 0 none, 1 the
 * preconditions (the default, 0 when `NDEBUG` is defined, as for `assert`),
 * 2 also the postconditions, 3 also the invariants and the audits. A
 * violated contract throws `ADS::contract_violation`, a `std::logic_error`
 * whose message names the kind of contract, the condition, the function and
 * the place in the source. The conditions are compiled at every level, so
 * that they stay correct C++, but they are not evaluated above the level
 * chosen; hence they must have no side effects.
 *
 * A third class of checks is not a contract: `ADS_REQUIRE_INPUT( c , what )`
 * tests the bytes or the text that a decoder or a reader takes from outside
 * the program (a file, a stream, a buffer of another process), which the
 * caller cannot check without decoding them. It is evaluated at every level,
 * `NDEBUG` included, and throws `ADS::malformed_input`, a
 * `contract_violation` (so that the code that caught the preconditions these
 * checks once were still catches them), on the header fields of a code, its
 * lengths, its distances and its end; its cost is that of reading the header,
 * plus at most a comparison per symbol where a symbol of the code indexes a
 * table or a buffer.
 *
 * The contracts that compare a result with its recomputation in another
 * order (the value of a dynamic program with the sum of the solution read
 * back, a fast product with the naive one) are exact on the exact types and
 * hold within the rounding of the sums on the floating point ones, by
 * `detail::sameValue()` (since 0.2.0): an algorithm templated on its values
 * is exact on integers and checked within a stated tolerance on `float` and
 * `double`, and one that indexes a table by a value takes integers only.
 *
 * \see J. Berne, T. Doumler, A. Krzemienski et al., Contracts for C++,
 *      P2900R14, ISO/IEC JTC1/SC22/WG21, 2025
 * \see B. Meyer, Applying "design by contract", Computer 25(10), 40-51,
 *      1992, doi:10.1109/2.161279
 * \see Y. Collet, M. Kucherawy, Zstandard compression and the
 *      'application/zstd' media type, RFC 8878, 2021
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

#ifndef __ADS_Contract
 #define __ADS_Contract
/* self-identification: #endif constant */

/*--------------------------------------------------------------------------*/
/*------------------------------ INCLUDES ----------------------------------*/
/*--------------------------------------------------------------------------*/

#include <concepts>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <optional>
#include <source_location>
#include <stdexcept>
#include <string>
#include <type_traits>

#include "ADS/Portable.h"

/*--------------------------------------------------------------------------*/
/*--------------------------- NAMESPACE ------------------------------------*/
/*--------------------------------------------------------------------------*/

namespace ADS
{

/// the level of the contracts checked: 0 none, 1 preconditions,
/// 2 postconditions, 3 invariants and audits; 1 by default, 0 with `NDEBUG`
#ifndef ADS_CONTRACTS
 #ifdef NDEBUG
  #define ADS_CONTRACTS 0
 #else
  #define ADS_CONTRACTS 1
 #endif
#endif

// the level as a string literal, for ADS_LEVEL_TAG
#define ADS_LEVEL_STR2( l ) #l
#define ADS_LEVEL_STR( l ) ADS_LEVEL_STR2( l )

/// the level of the contracts in the name of an inline function whose body
/// checks them, `c0` to `c3`, so that each translation unit of a program
/// keeps its own checks where the units have different levels (the
/// `abi_tag` of GCC and Clang, as libc++ does with its modes of hardening);
/// on the first declaration of every such function, as
/// `cmake/ads_level_tag.py` checks, and nothing where the compiler has no
/// such attribute (MSVC), where a call makes the checks of one of the units
#if __has_cpp_attribute( gnu::abi_tag )
 #define ADS_LEVEL_TAG [[gnu::abi_tag( "c" ADS_LEVEL_STR( ADS_CONTRACTS ) )]]
#else
 #define ADS_LEVEL_TAG
#endif

/// a contract violated: a bug of the caller (a precondition) or of ADS
class contract_violation : public std::logic_error
{
 public:
 using std::logic_error::logic_error;
 };

/// a malformed input: bytes or text from outside the program that a decoder
/// or a reader rejects at every level of the contracts, `NDEBUG` included
class malformed_input : public contract_violation
{
 public:
 using contract_violation::contract_violation;
 };

namespace detail
{

/// the throw of a violated contract: a rare path, never inlined (also into
/// a caller that the compiler flattens), so that a contract adds to its
/// site only the test and a call
[[noreturn]] ADS_COLD_PATH inline void
violated( const char * kind , const char * cond , const char * func ,
	  const char * file , int line )
{
 throw( contract_violation( std::string( "ADS: " ) + kind + " ( " + cond +
			    " ) violated in " + func + ", " + file + ":" +
			    std::to_string( line ) ) );
 }

[[noreturn]] inline void malformed( const char * what , const char * func ,
				    const char * file , int line )
{
 throw( malformed_input( std::string( "ADS: malformed input: " ) + what +
			 " in " + func + ", " + file + ":" +
			 std::to_string( line ) ) );
 }

}  // end( namespace detail )

/// the check of the condition `cond`, a contract of the kind `kind`, when
/// `ADS_CONTRACTS` is at least `level`: `contract_violation` if it is false
///
/// In pseudocode, the test of the level made at compile time:
/// \f[
/// \class{pseudocode}{\begin{array}{r@{\quad}l}
/// 1 & \textbf{procedure}\ \mathrm{check}( \mathit{level} ,
///     \mathit{kind} , \mathit{cond} ) \cr
/// 2 & \quad \textbf{if}\ \mathtt{ADS\_CONTRACTS} \ge \mathit{level}
///     \ \textbf{then}\quad \triangleright\ \mathtt{if\ constexpr} \cr
/// 3 & \qquad \textbf{if not}\ \mathit{cond}\ \textbf{then}
///     \ \mathrm{violated}( \mathit{kind} , \text{the text of }
///     \mathit{cond} , \text{the function, the file, the line} )
/// \end{array}}
/// \f]
//! [check]
#define ADS_CONTRACT_CHECK( level, kind, cond )                               \
 do {                                                                         \
  if constexpr( ADS_CONTRACTS >= ( level ) )                                  \
   if( ! ( cond ) )                                                           \
    ::ADS::detail::violated( kind, #cond, __func__, __FILE__, __LINE__ );     \
 } while( false )
//! [check]

/// a condition `cond` on an input from outside the program, `what` the
/// part of it that is tested: `malformed_input` if it is false, at every
/// level
//! [input]
#define ADS_REQUIRE_INPUT( cond, what )                                       \
 do {                                                                         \
  if( ! ( cond ) ) [[unlikely]]                                               \
   ::ADS::detail::malformed( what, __func__, __FILE__, __LINE__ );            \
 } while( false )
//! [input]

/// a precondition, checked from level 1
#define ADS_PRE( cond ) ADS_CONTRACT_CHECK( 1, "precondition", cond )

/// a postcondition, checked from level 2
#define ADS_POST( cond ) ADS_CONTRACT_CHECK( 2, "postcondition", cond )

/// an invariant, checked from level 3
#define ADS_INVARIANT( cond ) ADS_CONTRACT_CHECK( 3, "invariant", cond )

/// a precondition or a postcondition dearer than the operation, checked
/// from level 3
#define ADS_AUDIT( cond ) ADS_CONTRACT_CHECK( 3, "audit", cond )

/*--------------------------------------------------------------------------*/
/*------------------------- THE LIMITS OF THE WIDTHS -----------------------*/
/*--------------------------------------------------------------------------*/

// A condition that the caller of an operation must meet is a precondition,
// checked by `ADS_PRE` and not in a release build: an index in its range, a
// key in its universe, a vector sorted before a search. A limit of the width
// that ADS chooses for a representation is not: a size that must fit in 32
// bits (or in 31, or below 2^32 - 1, a value kept as a mark), the bits of a
// quotient and of a fingerprint that must share a word of 64, an overhead
// whose fragments must fit in a word. The caller does not see the width, a
// release build would truncate the size or shift by a count out of the word,
// with a wrong result and no message, and the check costs O( 1 ) per build;
// hence a limit of a width is checked at every level, `NDEBUG` included, by
// `ADS_REQUIRE_LIMIT( c , what )`, `checkLimit( n , m , what )` and
// `narrow< U >( n , what )`, which throw `std::length_error`, as
// `std::vector::reserve()` does beyond `max_size()`.

namespace detail
{

/// a hook of the tests: every size checked by `checkLimit()` and `narrow()`
/// is also compared with this cap, which a test lowers to meet the limit of
/// a structure on a few items; the largest value otherwise
inline std::uint64_t limitCap = std::numeric_limits< std::uint64_t >::max();

[[noreturn]] inline void exceeded( const char * what ,
				   const std::source_location & w )
{
 throw( std::length_error( std::string( "ADS: limit exceeded: " ) + what +
			   " in " + w.function_name() + ", " + w.file_name() +
			   ":" + std::to_string( w.line() ) ) );
 }

}  // end( namespace detail )

/// a condition `cond` on a limit of a width, `what` the limit:
/// `std::length_error` if it is false, at every level
//! [limit]
#define ADS_REQUIRE_LIMIT( cond, what )                                       \
 do {                                                                         \
  if( ! ( cond ) ) [[unlikely]]                                               \
   ::ADS::detail::exceeded( what, std::source_location::current() );          \
 } while( false )
//! [limit]

/// the size \f$ n \f$ against its largest value \f$ m \f$, `what` the limit:
/// `std::length_error` if \f$ n > m \f$ (or \f$ n \f$ is above the cap of
/// the tests), at every level; a negative \f$ n \f$ is left to the
/// preconditions
template< std::integral N >
inline void checkLimit(
  N n , std::uint64_t m , const char * what ,
  const std::source_location & w = std::source_location::current() ) {
 if constexpr( std::is_signed_v< N > )
  if( n < 0 )
   return;
 if( ( std::uint64_t( n ) > m ) || ( std::uint64_t( n ) > detail::limitCap ) )
   [[unlikely]]
  detail::exceeded( what , w );
 }

/// the size \f$ n \f$ as a `U`, `what` the limit: `std::length_error` if
/// it is negative or above the largest `U` (or above the cap of the tests),
/// at every level
template< std::integral U , std::integral N >
[[nodiscard]] inline U
narrow( N n , const char * what ,
	const std::source_location & w = std::source_location::current() )
{
 if constexpr( std::is_signed_v< N > )
  if( n < 0 ) [[unlikely]]
   detail::exceeded( what , w );
 checkLimit( n , std::uint64_t( std::numeric_limits< U >::max() ) , what , w );
 return( static_cast< U >( n ) );
 }

/*--------------------------------------------------------------------------*/
/*----------------------- HELPERS OF THE CONDITIONS ------------------------*/
/*--------------------------------------------------------------------------*/

namespace detail
{

/// `a == b` if `T` has an equality, true otherwise: a postcondition that
/// compares items does not restrict the types of the items; two items
/// unequal to themselves (e.g., two NaN) are equal here, so that a NaN can
/// be stored
template< class T >
bool equal( const T & a , const T & b )
{
 if constexpr( std::equality_comparable< T > )
  return( ( a == b ) || ( ! ( a == a ) && ! ( b == b ) ) );
 else
  return( true );
 }

/// whether \f$ a \f$ and \f$ b \f$, two values of a sum of \f$ n \f$ terms
/// computed in two orders (e.g., by a dynamic program and by its audit),
/// agree: exactly when `T` is not a floating point type (the integers,
/// `Rational`), and within the rounding of the sums when it is, i.e.,
/// \f$ | a - b | \le 4 n \varepsilon s \f$, \f$ s \f$ the magnitude of the
/// terms (the sum of their absolute values, of which each partial sum is
/// at most), so that a correct result never violates a contract on
/// floating values (since 0.2.0); two NaN agree, as in `equal()`
template< class T >
bool sameValue( const T & a , const T & b , std::size_t n , const T & s )
{
 if constexpr( std::is_floating_point_v< T > ) {
  if( ( a == b ) || ( ( a != a ) && ( b != b ) ) )
   return( true );  // the infinities, the NaN, the exact cases
  const T d = a < b ? b - a : a - b;
  return( d <= T( 4 ) * T( n ) * std::numeric_limits< T >::epsilon() *
		  ( s < T( 0 ) ? -s : s ) );
  }
 else
  return( equal( a , b ) );
 }

/// the same, the magnitude \f$ \max( | a | , | b | ) \f$, for the sums of
/// terms of one sign (a cost, a profit, a length)
template< class T >
bool sameValue( const T & a , const T & b , std::size_t n = 1 )
{
 if constexpr( std::is_floating_point_v< T > ) {
  const T x = a < T( 0 ) ? -a : a , y = b < T( 0 ) ? -b : b;
  return( sameValue( a , b , n , x < y ? y : x ) );
  }
 else
  return( equal( a , b ) );
 }

/// the places (the keys, for the structures that have no places) up to
/// which an invariant that scans the whole structure is checked in full;
/// beyond, only on what the operation touches, so that a sequence of
/// operations at the level 3 costs \f$ O( 1024 ) \f$ more per operation
/// and stays linear
inline constexpr std::size_t auditFull = 1024;

/// a copy of `x` for the audits that compare a structure with itself before
/// the operation (e.g., the frame of a write), made only at the level 3
/// (`std::nullopt` below it)
template< class X >
ADS_LEVEL_TAG std::optional< X > snapshot( const X & x )
{
 if constexpr( ADS_CONTRACTS >= 3 )
  return( x );
 else
  return( std::nullopt );
 }

/// the same, the copy made by `make()`, which is called only at the level
/// 3 (e.g., a vector of the items of a view), so that below it nothing is
/// built
template< std::invocable F >
ADS_LEVEL_TAG auto snapshotBy( F make )
  -> std::optional< std::invoke_result_t< F > >
{
 if constexpr( ADS_CONTRACTS >= 3 )
  return( make() );
 else
  return( std::nullopt );
 }

/// the argument `x` of a mutator, as its postcondition reads it after the
/// change: a copy from the level 2, since `x` may be an item of the
/// structure that the change destroys, moves or overwrites (e.g.,
/// `s.remove( *s.begin() )`, as `std` allows), and the argument itself below
/// it, where the postcondition is not evaluated, or when `X` has no copy;
/// built in place, `const Kept k0( k );`, and read by `*k0`; the choice is
/// an argument of the template, so that the two layouts are two classes
template< class X ,
	  bool kCopy = ( ADS_CONTRACTS >= 2 ) && std::copy_constructible< X > >
class Kept
{
 public:
 explicit Kept( const X & x ) : f_x( x ) { }
 Kept( const Kept & ) = delete;
 Kept & operator=( const Kept & ) = delete;
 [[nodiscard]] const X & operator*( void ) const noexcept { return( f_x ); }

 private:
 std::conditional_t< kCopy , const X , const X & > f_x;
 };

}  // end( namespace detail )

/*--------------------------------------------------------------------------*/

}  // end( namespace ADS )

/*--------------------------------------------------------------------------*/

#endif /* Contract.h included */

/*--------------------------------------------------------------------------*/
/*-------------------------- End File Contract.h ---------------------------*/
/*--------------------------------------------------------------------------*/
