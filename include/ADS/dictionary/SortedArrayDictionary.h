/*--------------------------------------------------------------------------*/
/*---------------------- File SortedArrayDictionary.h ----------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * A DICTIONARY [see `ADT.h`] realized with a vector of the pairs
 * \f$ ( \mathit{key} , \mathit{value} ) \f$ sorted by key, beyond the book:
 * `lookup()` is the binary search of section 1.2 [see `BinarySearch.h`], in
 * \f$ O( \log n ) \f$ time, while `insert()` and `remove()` move the pairs
 * after the place of the key, in \f$ O( n ) \f$. It is the realization to
 * prefer when the lookups far outnumber the changes, and it also gives the
 * keys in order, and the range of keys between two values, at no further
 * cost.
 *
 * The contracts [see `Contract.h`]: `insert()` ensures that \f$ k \f$ has
 * the value \f$ v \f$, `remove()` that \f$ k \f$ is not there; the invariant
 * is that the keys are strictly increasing, checked on at most 1024 keys
 * only, so that a long sequence of operations at the level 3 stays linear
 * (since 0.2.0). The operations are defined in
 * `SortedArrayDictionary.tpp`.
 *
 * \see A. Montresor, Algoritmi e Strutture Dati, 2025, sections 1.2 and 3.2.3,
 *      https://algoritmicamente.it/materiali/libro/capitoli/cap01.pdf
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

#ifndef __ADS_SortedArrayDictionary
 #define __ADS_SortedArrayDictionary
/* self-identification: #endif constant */

/*--------------------------------------------------------------------------*/
/*------------------------------ INCLUDES ----------------------------------*/
/*--------------------------------------------------------------------------*/

#include "ADS/Contract.h"

#include <concepts>
#include <cstddef>
#include <optional>
#include <utility>
#include <vector>

/*--------------------------------------------------------------------------*/
/*--------------------------- NAMESPACE ------------------------------------*/
/*--------------------------------------------------------------------------*/

namespace ADS
{

/*--------------------------------------------------------------------------*/
/*---------------------- CLASS SortedArrayDictionary -----------------------*/
/*--------------------------------------------------------------------------*/

/// a DICTIONARY realized with a vector sorted by key
template< std::totally_ordered K , class V >
class SortedArrayDictionary
{

/*--------------------------------------------------------------------------*/
 public:
 using Key = K;    ///< the type of the keys
 using Value = V;  ///< the type of the values

 /// the value of the key \f$ k \f$, or nothing, \f$ O( \log n ) \f$
 ///
 /// In pseudocode (the binary search of section 1.2), \f$ A[ 0 .. n - 1 ] \f$
 /// the pairs by increasing key, \f$ \mathit{lo} \f$ the first place whose
 /// key is not smaller than \f$ k \f$:
 /// \f[
 /// \class{pseudocode}{\begin{array}{r@{\quad}l}
 /// 1 & \textbf{function}\ \mathrm{lookup}( k ) \cr
 /// 2 & \quad ( \mathit{lo} , \mathit{hi} ) \gets ( 0 , n )\quad
 ///     \triangleright\ \text{the keys before } \mathit{lo} \text{ are} < k
 ///     \text{, those from } \mathit{hi} \text{ are} \ge k \cr
 /// 3 & \quad \textbf{while}\ \mathit{lo} < \mathit{hi}\ \textbf{do} \cr
 /// 4 & \qquad m \gets \lfloor ( \mathit{lo} + \mathit{hi} ) / 2 \rfloor \cr
 /// 5 & \qquad \textbf{if}\ k \le A[ m ].\mathit{key}\ \textbf{then}
 ///     \ \mathit{hi} \gets m\ \textbf{else}\ \mathit{lo} \gets m + 1 \cr
 /// 6 & \quad \textbf{return}\ A[ \mathit{lo} ].\mathit{value} \text{ if }
 ///     \mathit{lo} < n \text{ and } A[ \mathit{lo} ].\mathit{key} = k
 ///     \text{, else } \textbf{nil}
 /// \end{array}}
 /// \f]
 [[nodiscard]] std::optional< V > lookup( const K & k ) const;

 /// associates the value \f$ v \f$ to the key \f$ k \f$, \f$ O( n ) \f$
 ///
 /// In pseudocode (section 3.2.3), \f$ \mathit{lo} \f$ found as in
 /// `lookup()`:
 /// \f[
 /// \class{pseudocode}{\begin{array}{r@{\quad}l}
 /// 1 & \textbf{procedure}\ \mathrm{insert}( k , v ) \cr
 /// 2 & \quad \mathit{lo} \gets
 ///     \text{the first place whose key is not smaller than } k
 ///     \text{, by a binary search} \cr
 /// 3 & \quad \textbf{if}\ \mathit{lo} = n\ \textbf{or}\ A[ \mathit{lo}
 ///     ].\mathit{key} \ne k\ \textbf{then}\ \text{shift } A[ \mathit{lo} ..
 ///     n - 1 ] \text{ one place right};\ n \gets n + 1 \cr
 /// 4 & \quad A[ \mathit{lo} ] \gets ( k , v )\quad \triangleright
 ///     \ \text{a new pair, or a new value}
 /// \end{array}}
 /// \f]
 /// \post \f$ k \f$ has the value \f$ v \f$
 ADS_LEVEL_TAG void insert( const K & k , const V & v );

 /// removes the key \f$ k \f$, if it is there, moving the pairs after it
 /// one place back, \f$ O( n ) \f$
 /// \post \f$ k \f$ is not there
 ADS_LEVEL_TAG void remove( const K & k );

 /// true if the key \f$ k \f$ is there, by the binary search of `lookup()`
 [[nodiscard]] bool contains( const K & k ) const;

 /// the smallest key not smaller than \f$ k \f$ and its value, or nothing
 /// (the `find( x )` of an SSet of Morin), in \f$ O( \log n ) \f$ time
 [[nodiscard]] std::optional< std::pair< K , V > >
 lowerBound( const K & k ) const;

 /// the address of the key \f$ k \f$, nil if absent, in \f$ O( \log n ) \f$
 /// time: the `find( x )` of a USet of Morin [see `DictionarySet`]; valid
 /// until the key is removed
 [[nodiscard]] const K * findKey( const K & k ) const;

 /// the address of the smallest key not smaller than \f$ k \f$, nil if none,
 /// in \f$ O( \log n ) \f$ time: the `find( x )` of an SSet of Morin [see
 /// `DictionarySet`]; valid until the next change
 [[nodiscard]] const K * lowerBoundKey( const K & k ) const;

 /// true if there are no keys
 [[nodiscard]] bool empty( void ) const;

 /// the number of keys
 [[nodiscard]] std::size_t size( void ) const;

 /// the pairs, sorted by key
 [[nodiscard]] const std::vector< std::pair< K , V > > & pairs( void ) const;

/*------------------------- THE STANDARD INTERFACE -------------------------*/

 // a constant view of the pairs by increasing key, contiguous

 /// the type of the items, for the standard library
 using value_type = std::pair< K , V >;
 /// the type of the sizes
 using size_type = std::size_t;
 /// the type of the distances between two iterators
 using difference_type = std::ptrdiff_t;
 /// a reference to an item
 using reference = const std::pair< K , V > &;
 /// a constant reference to an item
 using const_reference = const std::pair< K , V > &;
 /// the iterator on the items, constant
 using const_iterator = const std::pair< K , V > *;
 /// the iterator on the items
 using iterator = const_iterator;

 /// the iterator on the first item
 [[nodiscard]] const_iterator begin( void ) const { return( f_A.data() ); }
 /// the iterator past the last item
 [[nodiscard]] const_iterator end( void ) const {
  return( f_A.data() + f_A.size() );
  }
 /// the constant iterator on the first item
 [[nodiscard]] const_iterator cbegin( void ) const { return( begin() ); }
 /// the constant iterator past the last item
 [[nodiscard]] const_iterator cend( void ) const { return( end() ); }

/*--------------------------------------------------------------------------*/
 private:
 /// the place of the first key not smaller than \f$ k \f$, by binary search
 [[nodiscard]] std::size_t place( const K & k ) const;

 /// the keys are strictly increasing, \f$ O( n ) \f$
 [[nodiscard]] bool sorted( void ) const;

 std::vector< std::pair< K , V > > f_A;  ///< the pairs, sorted by key

 };  // end( class SortedArrayDictionary )

/*--------------------------------------------------------------------------*/

}  // end( namespace ADS )

/*--------------------------------------------------------------------------*/
/*-------------------------- IMPLEMENTATION --------------------------------*/
/*--------------------------------------------------------------------------*/

#include "ADS/dictionary/impl/SortedArrayDictionary.tpp"

/*--------------------------------------------------------------------------*/

#endif /* SortedArrayDictionary.h included */

/*--------------------------------------------------------------------------*/
/*-------------------- End File SortedArrayDictionary.h --------------------*/
/*--------------------------------------------------------------------------*/
