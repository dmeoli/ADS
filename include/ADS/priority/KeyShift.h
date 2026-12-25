/*--------------------------------------------------------------------------*/
/*---------------------------- File KeyShift.h -----------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * The policies by which a priority queue moves all its keys by one offset
 * in \f$ O( 1 ) \f$, beyond the book: `NoShift`, the default of `DaryHeap`,
 * `IndexedDaryHeap` and `BucketQueue`, with which the queue holds nothing
 * for it and compiles to its plain code, and `ShiftKeys< Proj >`, with which
 * the queue keeps an offset \f$ o \f$, stores the key \f$ k - o \f$ of an item
 * pushed with the key \f$ k \f$, adds \f$ o \f$ to every key that it gives
 * back, and `shift_all( delta )` adds \f$ \delta \f$ to \f$ o \f$ (the
 * capability `shiftable_keys` of `Capabilities.h`). `Proj` gives the key of
 * an item as a reference (the item itself by default, i.e., for the queues
 * whose priorities are their keys); the order of the stored keys is the order
 * of the keys, since the comparisons of a queue are invariant under a common
 * translation of the keys (\f$ a < b \f$ if and only if \f$ a - o < b - o
 * \f$), which holds for the signed integers while \f$ k - o \f$ and
 * \f$ k \f$ stay within their range and, up to the rounding of the two
 * additions, for the floating point numbers. On the unsigned keys the
 * subtraction wraps: the order holds only while every stored key
 * \f$ k - o \f$ is not below 0, i.e., while no key pushed is below the
 * offset, which every queue with `ShiftKeys` requires of a push (as
 * `BucketQueue::shift_all()` states); a key given back,
 * \f$ ( k - o ) + o \f$, wraps as well when a shift carries it past the
 * largest value of the type. This is
 * the \f$ k_m \f$ of D* Lite (Koenig and Likhachev), taken by the queue
 * instead of by each key that its client computes.
 *
 * \see S. Koenig, M. Likhachev, Fast replanning for navigation in unknown
 *      terrain, IEEE Transactions on Robotics 21(3), 354-363, 2005,
 *      doi:10.1109/TRO.2004.838026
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

#ifndef __ADS_KeyShift
 #define __ADS_KeyShift
/* self-identification: #endif constant */

/*--------------------------------------------------------------------------*/
/*------------------------------ INCLUDES ----------------------------------*/
/*--------------------------------------------------------------------------*/

#include <functional>
#include <type_traits>

/*--------------------------------------------------------------------------*/
/*--------------------------- NAMESPACE ------------------------------------*/
/*--------------------------------------------------------------------------*/

namespace ADS
{

/*--------------------------------------------------------------------------*/
/*--------------------------- THE SHIFT POLICIES ---------------------------*/
/*--------------------------------------------------------------------------*/

/// no shift of the keys: the queue reads them as it stores them, holds
/// nothing for it and has no `shift_all()`
struct NoShift
{ };

/// the keys shifted all together by an offset that the queue adds at every
/// read of a key and subtracts at every write, `Proj` giving the key of an
/// item as a reference (the item itself by default)
template< class Proj = std::identity >
struct ShiftKeys
{ };

/// \cond
namespace detail
{

/// the offset of the keys of the items `T` of a queue under the shift
/// policy `S`: nothing with `NoShift`, the identity on the items
template< class S , class T >
struct KeyOffset
{
 static constexpr bool on = false;  ///< no offset
 /// no type of the offset
 struct type
 { };
 /// the item as stored, i.e., as it is read
 [[nodiscard]] static constexpr const T & raised( const T & x ) noexcept {
  return( x );
  }
 /// the item as given, i.e., as it is stored
 [[nodiscard]] static constexpr const T & lowered( const T & x ) noexcept {
  return( x );
  }
 /// nothing to raise
 static constexpr void raise( T & ) noexcept { }
 /// nothing to lower
 static constexpr void lower( T & ) noexcept { }
 /// nothing to forget
 static constexpr void reset( void ) noexcept { }
 };

/// the offset of the keys of the items `T` of a queue under `ShiftKeys<
/// Proj >`: the offset \f$ o \f$, added to the key of an item read and
/// subtracted from the key of an item written
template< class Proj , class T >
struct KeyOffset< ShiftKeys< Proj > , T >
{
 static constexpr bool on = true;  ///< an offset
 /// the type of the keys, and of the offset
 using type = std::remove_cvref_t< std::invoke_result_t< Proj & , T & > >;
 type off{};  ///< the offset
 /// \f$ x \f$ with its key raised by the offset, as it is read
 [[nodiscard]] T raised( T x ) const {
  raise( x );
  return( x );
  }
 /// \f$ x \f$ with its key lowered by the offset, as it is stored
 [[nodiscard]] T lowered( T x ) const {
  lower( x );
  return( x );
  }
 /// the key of \f$ x \f$ raised by the offset
 void raise( T & x ) const {
  auto & k = std::invoke( Proj() , x );
  k = k + off;
  }
 /// the key of \f$ x \f$ lowered by the offset
 void lower( T & x ) const {
  auto & k = std::invoke( Proj() , x );
  k = k - off;
  }
 /// the offset back to zero, when every key is written again
 void reset( void ) { off = type(); }
 };

}  // end( namespace detail )
/// \endcond

/*--------------------------------------------------------------------------*/

}  // end( namespace ADS )

/*--------------------------------------------------------------------------*/

#endif /* KeyShift.h included */

/*--------------------------------------------------------------------------*/
/*-------------------------- End File KeyShift.h ---------------------------*/
/*--------------------------------------------------------------------------*/
