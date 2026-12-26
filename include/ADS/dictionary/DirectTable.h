/*--------------------------------------------------------------------------*/
/*--------------------------- File DirectTable.h ---------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * The table with direct access of chapter 7: when the keys are the
 * integers in an interval \f$ [ a , b ] \f$ of size \f$ m \f$, the function
 * \f$ H( k ) = k - a \f$ is injective, a perfect hash, and the DICTIONARY
 * [see `ADT.h`] is a vector of size \f$ m \f$, every operation in
 * \f$ O( 1 ) \f$ time.
 *
 * The contracts [see `Contract.h`]: \f$ a \le b \f$ with \f$ b - a + 1 \f$
 * places that fit in a `std::size_t`, and every key in \f$ [ a , b ] \f$,
 * checked without overflow for any `long`; the invariant is that `size()`
 * counts the places that are not empty, checked on tables of at most 1024
 * places only, so that a long sequence of operations at the level 3 stays
 * linear (since 0.2.0). The operations are defined in
 * `DirectTable.tpp`.
 *
 * \see A. Montresor, Algoritmi e Strutture Dati, 2025, chapter 7,
 *      https://algoritmicamente.it/materiali/libro/capitoli/cap07.pdf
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

#ifndef __ADS_DirectTable
 #define __ADS_DirectTable
/* self-identification: #endif constant */

/*--------------------------------------------------------------------------*/
/*------------------------------ INCLUDES ----------------------------------*/
/*--------------------------------------------------------------------------*/

#include "ADS/Contract.h"
#include "ADS/Iterators.h"

#include <cstddef>
#include <limits>
#include <optional>
#include <utility>
#include <vector>

/*--------------------------------------------------------------------------*/
/*--------------------------- NAMESPACE ------------------------------------*/
/*--------------------------------------------------------------------------*/

namespace ADS
{

/*--------------------------------------------------------------------------*/
/*--------------------------- CLASS DirectTable ----------------------------*/
/*--------------------------------------------------------------------------*/

/// the table with direct access of the keys in \f$ [ a , b ] \f$,
/// \f$ H( k ) = k - a \f$: every operation in \f$ O( 1 ) \f$ time,
/// \f$ b - a + 1 \f$ places of memory
template< class V >
class DirectTable
{

/*--------------------------------------------------------------------------*/
 public:
 using Key = long;  ///< the type of the keys
 using Value = V;   ///< the type of the values

 /// the empty table of the keys in \f$ [ a , b ] \f$
 /// \pre \f$ a \le b \f$, and \f$ b - a + 1 \f$ places fit in a `std::size_t`
 ///      (not the whole range of `long`)
 ADS_LEVEL_TAG DirectTable( long a , long b );

 /// the value of \f$ k \f$, the place \f$ A[ k - a ] \f$, or nothing
 ///
 /// In pseudocode (chapter 7), \f$ A[ 0 .. m - 1 ] \f$ the places, each
 /// empty (nil) or holding a value, and \f$ n \f$ the places not empty:
 /// \f[
 /// \class{pseudocode}{\begin{array}{r@{\quad}l}
 /// 1 & \textbf{function}\ \mathrm{lookup}( k )\quad \triangleright
 ///     \ \text{the key } k \text{ in the cell } k - a \cr
 /// 2 & \quad \textbf{return}\ A[ k - a ]\quad \triangleright\ \textbf{nil}
 ///     \text{ if } k \text{ is absent} \cr
 /// 3 & \textbf{procedure}\ \mathrm{insert}( k , v ) \cr
 /// 4 & \quad n \gets n + [ A[ k - a ] = \textbf{nil} ];\ A[ k - a ] \gets v
 ///     \cr
 /// 5 & \textbf{procedure}\ \mathrm{remove}( k ) \cr
 /// 6 & \quad n \gets n - [ A[ k - a ] \ne \textbf{nil} ];\ A[ k - a ] \gets
 ///     \textbf{nil}
 /// \end{array}}
 /// \f]
 /// \pre \f$ k \in [ a , b ] \f$
 [[nodiscard]] std::optional< V > lookup( long k ) const;

 /// associates \f$ v \f$ to \f$ k \f$, writing it in \f$ A[ k - a ] \f$
 /// \pre \f$ k \in [ a , b ] \f$
 /// \post `lookup( k )` is \f$ v \f$
 ADS_LEVEL_TAG void insert( long k , const V & v );

 /// removes \f$ k \f$, if it is there, emptying \f$ A[ k - a ] \f$
 /// \pre \f$ k \in [ a , b ] \f$
 /// \post `lookup( k )` is nothing
 ADS_LEVEL_TAG void remove( long k );

 /// the number of keys
 [[nodiscard]] std::size_t size( void ) const;

 /// the size \f$ m = b - a + 1 \f$ of the vector
 [[nodiscard]] std::size_t capacity( void ) const;

/*------------------------- THE STANDARD INTERFACE -------------------------*/

 // a constant view of the pairs ( key , value ) by increasing key,
 // bidirectional, the key computed from the place

 /// the places of the table, for `SlotIterator`
 struct Places
 {
  /// the number of places
  static std::size_t size( const auto & o ) { return( o.f_A.size() ); }
  /// whether the place \f$ i \f$ holds a key
  static bool occupied( const auto & o , std::size_t i ) {
   return( o.f_A[ i ].has_value() );
   }
  /// the pair of the place \f$ i \f$, its key computed as \f$ a + i \f$
  static auto read( const auto & o , std::size_t i ) {
   return( PairRef< long , const V & >( o.f_a + long( i ) , *o.f_A[ i ] ) );
   }
  };

 /// the type of the items, for the standard library
 using value_type = std::pair< long , V >;
 /// the type of the keys
 using key_type = long;
 /// the type of the values
 using mapped_type = V;
 /// the type of the sizes
 using size_type = std::size_t;
 /// the type of the distances between two iterators
 using difference_type = std::ptrdiff_t;
 /// a reference to an item
 using reference = PairRef< long , const V & >;
 /// a constant reference to an item
 using const_reference = PairRef< long , const V & >;
 /// the iterator on the items, constant
 using const_iterator = SlotIterator< DirectTable , Places >;
 /// the iterator on the items
 using iterator = const_iterator;

 /// the iterator on the first item
 [[nodiscard]] const_iterator begin( void ) const {
  return( const_iterator( this , 0 ) );
  }
 /// the iterator past the last item
 [[nodiscard]] const_iterator end( void ) const {
  return( const_iterator( this , Places::size( *this ) ) );
  }
 /// the constant iterator on the first item
 [[nodiscard]] const_iterator cbegin( void ) const { return( begin() ); }
 /// the constant iterator past the last item
 [[nodiscard]] const_iterator cend( void ) const { return( end() ); }

/*--------------------------------------------------------------------------*/
 private:
 /// \f$ H( k ) = k - a \f$
 ADS_LEVEL_TAG [[nodiscard]] std::size_t H( long k ) const;

 /// whether \f$ k \f$ is in \f$ [ a , b ] \f$
 [[nodiscard]] bool inRange( long k ) const;

 /// size() counts the places that are not empty, \f$ O( m ) \f$
 [[nodiscard]] bool counted( void ) const;

 long f_a;                               ///< the smallest key
 std::vector< std::optional< V > > f_A;  ///< the vector, nil if empty
 std::size_t f_size = 0;                 ///< the number of keys

 };  // end( class DirectTable )

/*--------------------------------------------------------------------------*/

}  // end( namespace ADS )

/*--------------------------------------------------------------------------*/
/*-------------------------- IMPLEMENTATION --------------------------------*/
/*--------------------------------------------------------------------------*/

#include "ADS/dictionary/impl/DirectTable.tpp"

/*--------------------------------------------------------------------------*/

#endif /* DirectTable.h included */

/*--------------------------------------------------------------------------*/
/*------------------------- End File DirectTable.h -------------------------*/
/*--------------------------------------------------------------------------*/
