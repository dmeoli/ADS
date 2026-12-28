/*--------------------------------------------------------------------------*/
/*------------------------ File ChainedHashTable.h -------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * The hash table with lists of overflow of section 7.2.1, a realization of
 * the DICTIONARY [see `ADT.h`]: the place \f$ i \f$ of a vector of size
 * \f$ m \f$ holds a LIST with the pairs whose keys have \f$ H( k ) = i \f$,
 * `insert()` puts a new key at the head of its list, `lookup()` and
 * `remove()` go along it. A list may also bring to its head the key just
 * found, so that the keys looked up often stay close to it (exercise 7.5),
 * or be kept sorted, so that an unsuccessful search stops at the first
 * larger key (exercise 7.10) [see `Chain`].
 *
 * With the load factor \f$ \alpha = n / m \f$, an unsuccessful search
 * accesses \f$ 1 + \alpha \f$ cells on average and a successful one
 * \f$ 1 + \alpha / 2 \f$; `probes()` gives the cells that the last
 * operation examined, the nil that ends an unsuccessful search included.
 * The count is a policy, the last parameter: `std::size_t` by default,
 * which a search writes, so that for the threads a search is a write, as is
 * `lookup()` with `Chain::MOVE_TO_FRONT`, which relinks its list; with
 * `NoCount` [see `Count.h`] the table has neither the count nor `probes()`,
 * and several threads may search a table that no one changes at once, as
 * with the const members of `std`, unless its lists move to the front
 * (since 0.2.0).
 * The table may restructure itself (section 7.4), doubling \f$ m \f$ when
 * \f$ \alpha > 2 \f$ and halving it, down to the initial size, when
 * \f$ \alpha < 1 / 2 \f$: the two thresholds are 4 times apart, so that
 * between two restructurings there are at least \f$ m / 4 \f$ operations and
 * the cost stays \f$ O( 1 ) \f$ amortized [see `TableSize.h`]; any other
 * two loads \f$ g > 2 s \f$ may be given, e.g., the 1 and \f$ 1 / 3 \f$ of
 * the `ChainedHashTable` of section 5.1 of Morin's book. A hash that is a
 * `PlaceHash` [see `TableSize.h`], e.g., the multiplicative hashing of
 * Morin's book [see `MultiplicativeHash` in `UniversalHashing.h`], gives
 * the place itself on a table of \f$ 2^d \f$ lists, which with
 * \f$ g = 1 \f$ and \f$ s = 1 / 3 \f$ is the table of the book, its
 * lists in the `List` of ADS instead of an array each.
 *
 * The contracts [see `Contract.h`]: \f$ m > 0 \f$ and a list that exists for
 * `chain()`; after `insert()` the key is in the table and after `remove()`
 * it is not; the invariant is that each key is in the list of its own
 * place, that the lists are sorted when they must be, that `size()` counts
 * the keys, and that the key of the operation is in its list at most once.
 * On a table of more than 1024 lists the invariant is checked on the list
 * of that key only, so that a long sequence of operations at the level 3
 * stays linear; the checks do not change `probes()`. The operations are
 * defined in `ChainedHashTable.tpp`.
 *
 * The guarantees when a copy, a hash or an allocation throws (since 0.2.0):
 * an insertion and a removal give the strong guarantee, but for the rebuild
 * of a restructuring table that may follow them, after which the change
 * stays and the table is consistent; the rebuild copies the pairs into the
 * new lists and keeps the old ones until the end, so that it leaves the
 * table as it was.
 *
 * \see A. Montresor, Algoritmi e Strutture Dati, 2025, sections 7.2-7.4,
 *      https://algoritmicamente.it/materiali/libro/capitoli/cap07.pdf
 * \see P. Morin, Open Data Structures (in C++), Edition 0.1G, 2013,
 *      https://opendatastructures.org/ods-cpp.pdf, section 5.1
 * \see W. W. Peterson, Addressing for random-access storage, IBM Journal
 *      of Research and Development 1(2), 130-146, 1957,
 *      doi:10.1147/rd.12.0130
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

#ifndef __ADS_ChainedHashTable
 #define __ADS_ChainedHashTable
/* self-identification: #endif constant */

/*--------------------------------------------------------------------------*/
/*------------------------------ INCLUDES ----------------------------------*/
/*--------------------------------------------------------------------------*/

#include "ADS/Contract.h"
#include "ADS/Count.h"
#include "ADS/Portable.h"
#include "ADS/dictionary/TableSize.h"
#include "ADS/sequence/List.h"

#include <concepts>
#include <cstddef>
#include <functional>
#include <iterator>
#include <optional>
#include <utility>
#include <vector>

/*--------------------------------------------------------------------------*/
/*--------------------------- NAMESPACE ------------------------------------*/
/*--------------------------------------------------------------------------*/

namespace ADS
{

/*--------------------------------------------------------------------------*/
/*------------------------- CLASS ChainedHashTable -------------------------*/
/*--------------------------------------------------------------------------*/

/// how a `ChainedHashTable` keeps its lists
enum class Chain {
 FRONT ,          ///< a new key at the head, nothing moves
 MOVE_TO_FRONT ,  ///< `lookup()` too brings its key to the head, a write
 SORTED          ///< the keys of a list in increasing order
 };

/// a hash table with lists of overflow, which counts the cells of its
/// searches in a `P`, `std::size_t` or `NoCount` for none
template< class K , class V , Chain C = Chain::FRONT ,
	  class H = std::hash< K > ,
	  class P = std::size_t >
 requires( C != Chain::SORTED || std::totally_ordered< K > )
class ChainedHashTable
{
 static_assert( std::same_as< P , std::size_t > || std::same_as< P ,
								 NoCount > ,
		"ChainedHashTable: the count is std::size_t or NoCount" );

/*--------------------------------------------------------------------------*/
 public:
 using Key = K;    ///< the type of the keys
 using Value = V;  ///< the type of the values

 /// the empty table of \f$ m \f$ lists, which restructures itself or not,
 /// at the loads 2 and \f$ 1 / 2 \f$
 /// \pre \f$ m > 0 \f$, a power of two if \f$ H \f$ is a `PlaceHash`
 ADS_LEVEL_TAG explicit ChainedHashTable( std::size_t m ,
					  bool restructure = false ,
					  H h = H() );

 /// the empty table of \f$ m \f$ lists, which doubles when its load
 /// exceeds \f$ g \f$ and halves, down to \f$ m \f$, when it falls below
 /// \f$ s \f$; \f$ g = 1 \f$ and \f$ s = 1 / 3 \f$ are the rules of the
 /// `ChainedHashTable` of section 5.1 of Morin's book, which keep the
 /// lists shorter, \f$ 1 + \alpha \le 2 \f$ cells per unsuccessful
 /// search, at the price of a table up to twice as large
 /// \pre \f$ m > 0 \f$, a power of two if \f$ H \f$ is a `PlaceHash`;
 ///      \f$ g > 2 s \ge 0 \f$, so that a table just doubled or halved is
 ///      within the two loads
 ADS_LEVEL_TAG ChainedHashTable( std::size_t m , double g , double s ,
				 H h = H() );

/*--------------------------------------------------------------------------*/

 /// the value of the key \f$ k \f$, or nothing
 ///
 /// In pseudocode (section 7.2.1, with the move to the front of exercise
 /// 7.5), \f$ T[ 0 .. m - 1 ] \f$ the lists; with `Chain::SORTED` the scan
 /// stops also at the first key larger than \f$ k \f$ (exercise 7.10):
 /// \f[
 /// \class{pseudocode}{\begin{array}{r@{\quad}l}
 /// 1 & \textbf{function}\ \mathrm{lookup}( k ) \cr
 /// 2 & \quad L \gets T[ H( k ) ];\ c \gets \text{the cell of } L
 ///     \text{ with key } k \text{, by a scan}\quad \triangleright
 ///     \ \text{only this list} \cr
 /// 3 & \quad \textbf{if}\ c = \textbf{nil}\ \textbf{then return nil} \cr
 /// 4 & \quad \textbf{if}\ \text{the lists move to the front}
 ///     \ \textbf{then}\ \text{move } c \text{ to the head of } L \cr
 /// 5 & \quad \textbf{return}\ \text{the value of } c
 /// \end{array}}
 /// \f]
 ADS_LEVEL_TAG [[nodiscard]] std::optional< V > lookup( const K & k ) const;

 /// associates the value \f$ v \f$ to the key \f$ k \f$
 ///
 /// In pseudocode (sections 7.2.1 and 7.4), the table doubling past the load
 /// \f$ g \f$, 2 by default, if it restructures itself [see `resized()`]:
 /// \f[
 /// \class{pseudocode}{\begin{array}{r@{\quad}l}
 /// 1 & \textbf{procedure}\ \mathrm{insert}( k , v ) \cr
 /// 2 & \quad L \gets T[ H( k ) ];\ c \gets \text{the cell of } L
 ///     \text{ with key } k \text{, by a scan} \cr
 /// 3 & \quad \textbf{if}\ c \ne \textbf{nil}\ \textbf{then}
 ///     \ \text{set the value of } c \text{ to } v;\ \textbf{return} \cr
 /// 4 & \quad \text{insert } ( k , v ) \text{ in } L
 ///     \text{, in its order if the lists are sorted, else at the head};\ n
 ///     \gets n + 1 \cr
 /// 5 & \quad \textbf{if}\ g m < n\ \textbf{then}
 ///     \ \text{rehash all the pairs into } \mathrm{resized}( m )
 ///     \text{ new lists}\quad \triangleright\ \text{the load above } g
 /// \end{array}}
 /// \f]
 /// \post \f$ k \f$ is in the table
 ADS_LEVEL_TAG void insert( const K & k , const V & v );

 /// removes the key \f$ k \f$, if it is there, from its list; the table, if
 /// it restructures itself, halves below the load \f$ s \f$,
 /// \f$ 1 / 2 \f$ by default, down to its initial size
 /// \post \f$ k \f$ is not in the table
 ADS_LEVEL_TAG void remove( const K & k );

 /// true if the key \f$ k \f$ is there
 [[nodiscard]] bool contains( const K & k ) const;

 /// the address of the key \f$ k \f$, nil if absent, in the time of a scan
 /// of its list, \f$ O( 1 + \alpha ) \f$ expected with a universal hash or a
 /// `PlaceHash`, while with the default `std::hash`, the identity on the
 /// integers, the keys \f$ 0 , m , 2 m , \ldots \f$ share one list and take
 /// \f$ \Theta( n ) \f$; it is the `find( x )` of a USet of Morin, which makes
 /// `DictionarySet` a `USet` [see `SetInterfaces.h`]; valid until the next
 /// change of the table
 [[nodiscard]] const K * findKey( const K & k ) const;

 /// the number \f$ n \f$ of keys
 [[nodiscard]] std::size_t size( void ) const;

 /// true if there are no keys
 [[nodiscard]] bool empty( void ) const;

 /// the number \f$ m \f$ of lists
 [[nodiscard]] std::size_t capacity( void ) const;

 /// the load factor \f$ n / m \f$
 [[nodiscard]] double load( void ) const;

 /// the foreach of the book: `f( k , v )` on the pairs, list after list,
 /// \f$ O( m + n ) \f$ time
 template< class F >
 void forEach( F && f ) const;

 /// the keys of the list \f$ i \f$, from its head
 /// \pre \f$ i \f$ is less than `capacity()`
 ADS_LEVEL_TAG [[nodiscard]] std::vector< K > chain( std::size_t i ) const;

 /// the cells of the list examined by the last operation, plus one for
 /// the nil that ends an unsuccessful search; none with `NoCount`
 [[nodiscard]] std::size_t probes( void ) const
  requires( ! std::same_as< P , NoCount > );

 /// the number of restructurings so far
 [[nodiscard]] std::size_t restructures( void ) const;

 /// the number of pairs moved by the restructurings so far
 [[nodiscard]] std::size_t moved( void ) const;

/*--------------------------------------------------------------------------*/
 private:
 using Pair = std::pair< K , V >;
 using Bucket = List< Pair , false >;  ///< a chain, short: no pool
 using Pos = typename Bucket::Pos;

 public:
/*------------------------- THE STANDARD INTERFACE -------------------------*/

 // a constant view of the pairs ( key , value ), list by list, forward;
 // with Chain::MOVE_TO_FRONT even a lookup moves a pair, and with the
 // restructuring an insertion or a removal rebuilds the table, both of
 // which invalidate it

 /// the iterator on the pairs, list by list
 class const_iterator
 {
  using Lists = std::vector< Bucket >;

  public:
  /// the category of the iterator
  using iterator_category = std::forward_iterator_tag;
  /// the type of the items, for the standard library
  using value_type = Pair;
  /// the type of the distances between two iterators
  using difference_type = std::ptrdiff_t;
  /// a reference to an item
  using reference = const Pair &;
  /// a pointer to an item
  using pointer = const Pair *;

  /// the end of no table
  const_iterator( void ) = default;

  /// on the first pair from the list \f$ b \f$, or at the end
  const_iterator( const Lists * T , std::size_t b ) : f_T( T ) , f_b( b ) {
   if( f_b < f_T->size() )
    f_c = ( *f_T )[ f_b ].begin();
   settle();
   }

  /// the pair
  reference operator*( void ) const { return( *f_c ); }

  /// the address of the pair
  pointer operator->( void ) const { return( &*f_c ); }

  /// to the next pair, on the next list that is not empty after the last
  /// pair of a list
  const_iterator & operator++( void ) {
   ++f_c;
   settle();
   return( *this );
   }

  /// to the next pair, returning the iterator before the step
  const_iterator operator++( int ) {
   auto t = *this;
   ++*this;
   return( t );
   }

  /// equal on the same pair, or both at the end
  bool operator==( const const_iterator & o ) const {
   return(
     ( f_b == o.f_b ) &&
     ( ( f_T == nullptr ) || ( f_b >= f_T->size() ) || ( f_c == o.f_c ) ) );
   }

  private:
  // past the empty lists; out of line, since the optimizer of MSVC does
  // not end on its loop inlined into a copy of the table
  ADS_NOINLINE void settle( void ) {
   while( ( f_b < f_T->size() ) && ( f_c == ( *f_T )[ f_b ].end() ) )
    if( ++f_b < f_T->size() )
     f_c = ( *f_T )[ f_b ].begin();
   }

  const Lists * f_T = nullptr;
  std::size_t f_b = 0;
  typename Bucket::const_iterator f_c;
  };

 /// the type of the items, for the standard library
 using value_type = Pair;
 /// the type of the sizes
 using size_type = std::size_t;
 /// the type of the distances between two iterators
 using difference_type = std::ptrdiff_t;
 /// a reference to an item
 using reference = const Pair &;
 /// a constant reference to an item
 using const_reference = const Pair &;
 /// the iterator on the items
 using iterator = const_iterator;

 /// the iterator on the first item
 [[nodiscard]] const_iterator begin( void ) const {
  return( const_iterator( &f_T , 0 ) );
  }
 /// the iterator past the last item
 [[nodiscard]] const_iterator end( void ) const {
  return( const_iterator( &f_T , f_T.size() ) );
  }
 /// the constant iterator on the first item
 [[nodiscard]] const_iterator cbegin( void ) const { return( begin() ); }
 /// the constant iterator past the last item
 [[nodiscard]] const_iterator cend( void ) const { return( end() ); }

 private:
 /// the list of \f$ k \f$, \f$ H( k ) = h( k ) \bmod m \f$, or
 /// `h.place( k , m )` for a `PlaceHash`
 [[nodiscard]] std::size_t place( const K & k ) const;

 /// the cell of \f$ k \f$, or where the search stopped: the end of the list,
 /// or for a sorted list the first larger key
 Pos find( const Bucket & L , const K & k ) const;

 /// whether \f$ k \f$ is in the table, without counting the probes
 [[nodiscard]] bool present( const K & k ) const;

 /// each key in the list of its place, the lists sorted if they must be,
 /// `size()` their total and \f$ k \f$ at most once, \f$ O( n + m ) \f$; on
 /// more than 1024 lists, only the list of \f$ k \f$
 [[nodiscard]] bool consistent( const K & k ) const;

 /// the keys of the list \f$ i \f$ in it, sorted if they must be, \f$ k \f$ at
 /// most once; their number goes to `n`
 [[nodiscard]] bool listOk( std::size_t i , const K & k ,
			    std::size_t & n ) const;

 /// every pair moved to a table of \f$ m \f$ lists
 void rebuild( std::size_t m );

 mutable std::vector< Bucket > f_T;  ///< the lists
 std::size_t f_m0;                   ///< the initial size
 bool f_restructure;                 ///< whether it restructures
 double f_grow = 2;                  ///< the load that doubles it
 double f_shrink = 0.5;              ///< the load that halves it
 H f_h;                              ///< the hash of the keys
 std::size_t f_size = 0;             ///< the number of keys
 /// see `probes()`, no storage with `NoCount`
 ADS_NO_UNIQUE_ADDRESS mutable P f_probes{};
 std::size_t f_rebuilds = 0;  ///< see `restructures()`
 std::size_t f_moved = 0;     ///< see `moved()`

 };  // end( class ChainedHashTable )

/*--------------------------------------------------------------------------*/

}  // end( namespace ADS )

/*--------------------------------------------------------------------------*/
/*-------------------------- IMPLEMENTATION --------------------------------*/
/*--------------------------------------------------------------------------*/

#include "ADS/dictionary/impl/ChainedHashTable.tpp"

/*--------------------------------------------------------------------------*/

#endif /* ChainedHashTable.h included */

/*--------------------------------------------------------------------------*/
/*---------------------- End File ChainedHashTable.h -----------------------*/
/*--------------------------------------------------------------------------*/
