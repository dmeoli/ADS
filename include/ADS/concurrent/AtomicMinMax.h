/*--------------------------------------------------------------------------*/
/*-------------------------- File AtomicMinMax.h ---------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * The atomic minimum and maximum of a word, beyond the book:
 * `atomicMin( a , v )` stores \f$ v \f$ into the atomic \f$ a \f$ if
 * \f$ v \f$ is less than its value, and `atomicMax( a , v )` if it is
 * greater, by a loop of compare-and-swap that ends as soon as the value
 * read is not above (below) \f$ v \f$, so that a value that does not
 * improve costs one load and no write to the line; both return whether
 * they stored. \f$ a \f$ is a `std::atomic< T >` or a `std::atomic_ref< T >`
 * (e.g., on an item of a vector shared by the threads, the distances of a
 * parallel search), and the order of the comparison is `std::less<>` or
 * one given, e.g., the "better" of an incumbent. They are the `fetch_min()`
 * and `fetch_max()` of C++26 with the answer that a search needs, whether
 * the value changed, in place of the old value, and on every type with an
 * order, not only on the integers.
 *
 * The orders of memory: a store is a compare-and-swap with the order
 * `order` given (sequentially consistent by default); the loads, the first
 * one and those of a failed compare-and-swap, have the part of `order`
 * that a load may have (acquire for `acq_rel`, relaxed for `release`), so
 * that a call that stores nothing still synchronizes as a load of that
 * order. Under contention a store may be retried, each time with a value
 * that is still above (below) \f$ v \f$; the value never increases
 * (decreases), and once the call returns it is at most (at least)
 * \f$ v \f$.
 *
 * The contracts [see `Contract.h`]: the order is a strict weak order.
 * There is no other operation to define.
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

#ifndef __ADS_AtomicMinMax
 #define __ADS_AtomicMinMax
/* self-identification: #endif constant */

/*--------------------------------------------------------------------------*/
/*------------------------------ INCLUDES ----------------------------------*/
/*--------------------------------------------------------------------------*/

#include <atomic>
#include <concepts>
#include <functional>
#include <type_traits>
#include <utility>

/*--------------------------------------------------------------------------*/
/*--------------------------- NAMESPACE ------------------------------------*/
/*--------------------------------------------------------------------------*/

namespace ADS
{

namespace detail
{

/// the part of the order o that a load may have: acquire for `acq_rel`,
/// relaxed for `release`, o itself otherwise
constexpr std::memory_order loadOrder( std::memory_order o ) noexcept
{
 return( o == std::memory_order_acq_rel ? std::memory_order_acquire
	 : o == std::memory_order_release ? std::memory_order_relaxed
					  : o );
 }

/// the atomics a of value type T: `std::atomic< T >` and
/// `std::atomic_ref< T >`
template< class A , class T >
concept AtomicOf = requires( A & a , T & c , const T & v ,
			     std::memory_order o )
{
   { a.load( o ) } -> std::convertible_to< T >;
   { a.compare_exchange_weak( c , v , o , o ) } -> std::same_as< bool >;
   };

}  // end( namespace detail )

/*--------------------------------------------------------------------------*/
/*--------------------- FUNCTIONS atomicMin, atomicMax ---------------------*/
/*--------------------------------------------------------------------------*/

/// v stored into the atomic a if `less( v , ` the value of a `)`; whether
/// it was: a compare-and-swap of order `order` for each value read that
/// v is still below
///
/// In pseudocode (beyond the book), CAS the compare-and-swap that stores
/// v if a holds c, and otherwise reads into c the value of a:
/// \f[
/// \class{pseudocode}{\begin{array}{r@{\quad}l}
/// 1 & \textbf{function}\ \mathrm{atomicMin}( a , v ) \cr
/// 2 & \quad c \gets \mathrm{load}( a ) \cr
/// 3 & \quad \textbf{while}\ v < c\ \textbf{do} \cr
/// 4 & \qquad \textbf{if}\ \mathrm{CAS}( a , c , v )\ \textbf{then return
///     true} \cr
/// 5 & \quad \textbf{return false}
/// \end{array}}
/// \f]
template< class A , class T , class Less = std::less<> >
 requires detail::AtomicOf< std::remove_reference_t< A > ,
			    typename std::remove_reference_t< A >::value_type >
bool atomicMin( A && a , const T & v ,
		std::memory_order order = std::memory_order_seq_cst ,
		Less less = Less() )
{
 using V = typename std::remove_reference_t< A >::value_type;
 const V x( v );
 const std::memory_order lo = detail::loadOrder( order );
 V c = a.load( lo );
 while( less( x , c ) )
  if( a.compare_exchange_weak( c , x , order , lo ) )
   return( true );
 return( false );
 }

/// v stored into the atomic a if `less( ` the value of a `, v )`; whether
/// it was [see `atomicMin()`]
template< class A , class T , class Less = std::less<> >
 requires detail::AtomicOf< std::remove_reference_t< A > ,
			    typename std::remove_reference_t< A >::value_type >
bool atomicMax( A && a , const T & v ,
		std::memory_order order = std::memory_order_seq_cst ,
		Less less = Less() )
{
 return( atomicMin( std::forward< A >( a ) , v , order ,
		    [ & ]( const auto & x , const auto & y ) {
		     return( less( y , x ) );
		     } ) );
 }

/*--------------------------------------------------------------------------*/

}  // end( namespace ADS )

/*--------------------------------------------------------------------------*/

#endif /* AtomicMinMax.h included */

/*--------------------------------------------------------------------------*/
/*------------------------ End File AtomicMinMax.h -------------------------*/
/*--------------------------------------------------------------------------*/
