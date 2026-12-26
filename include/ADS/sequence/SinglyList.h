/*--------------------------------------------------------------------------*/
/*--------------------------- File SinglyList.h ----------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * A SEQUENCE [see `ADT.h`] realized as a singly linked list, not circular
 * and with no sentinel (exercise 4.6 of the book). The position
 * \f$ \mathit{pos}_i \f$ is the address of the cell of \f$ s_{i-1} \f$ for
 * \f$ i > 0 \f$ and nil for \f$ i = 0 \f$, so that the cell before an item,
 * which `insert()` and `remove()` change, is always at hand: every operation
 * takes \f$ O( 1 ) \f$ time but `tail()` and `prev()`, which scan the list
 * and take \f$ O( n ) \f$. \f$ \mathit{pos}_n \f$ is the address of the last
 * cell (nil if the list is empty), and \f$ \mathit{pos}_{-1} \f$ a
 * distinguished address of the list itself. This is the convention of the
 * realizations of a list with pointers or with cursors in which a position
 * is the cell that precedes the item, e.g., in the book by Aho, Hopcroft and
 * Ullman.
 *
 * The contracts [see `Contract.h`]: `read()`, `write()` and `remove()` need
 * a position that holds an item, i.e., one that is not `finished()`;
 * `insert()` and `write()` ensure that \f$ v \f$ is read back in its
 * position. A list is copied cell by cell and moved in \f$ O( 1 ) \f$ time,
 * the one moved from left empty. Beyond the book, the cells come from an
 * `ObjectPool` [see `ObjectPool.h`] of the list, which takes back the cell
 * of `remove()` for the next `insert()`, so that a cell costs no call to the
 * allocator, the cells made one after another are next to each other in
 * memory, and a list of items with a trivial destructor dies in one step per
 * block; the price is that the list keeps the memory of its largest size
 * until it dies. The operations are defined in `SinglyList.tpp`.
 *
 * Against Morin's `SLList`, the claim for the benchmarks: the cells come
 * from the pool, where Morin's are each a `new` and a `delete`.
 *
 * It is also the `SLList` of section 3.1 of Morin's book: the list keeps
 * its last cell and its size, so that `push_back()` (Morin's `add( x )`),
 * `push_front()` and `pop_front()` (his `push( x )`, `pop()` and
 * `remove()`) and `size()` take \f$ O( 1 ) \f$ time, and it has the
 * operations of the exercises of chapter 3 of Morin: `get( i )`,
 * `set( i , x )`, `add( i , x )` and `erase( i )` by rank in
 * \f$ O( 1 + i ) \f$ (exercise 3.3), `secondLast()` by a walk that needs
 * neither the size nor the last cell (exercise 3.2), `reverse()` in place
 * by relinking the cells (exercise 3.4) and `checkSize()`, which counts
 * the cells against the size (exercise 3.5). A dummy cell before the first
 * one cannot remove the special cases of the queue as it does for a doubly
 * linked list (exercise 3.1): the operations at the back need the cell
 * before the last one to remove it, which a singly linked list does not
 * reach in \f$ O( 1 ) \f$, and an empty list must still set the last cell
 * apart from the dummy.
 *
 * \see A. Montresor, Algoritmi e Strutture Dati, 2025, exercise 4.6,
 *      https://algoritmicamente.it/materiali/libro/capitoli/cap04.pdf
 * \see A. V. Aho, J. E. Hopcroft, J. D. Ullman, Data Structures and
 *      Algorithms, Addison-Wesley, 1983, section 2.2
 * \see P. Morin, Open Data Structures (in C++), Edition 0.1G, 2013,
 *      https://opendatastructures.org/ods-cpp.pdf, section 3.1 and exercises
 *      3.1 to 3.5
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

#ifndef __ADS_SinglyList
 #define __ADS_SinglyList
/* self-identification: #endif constant */

/*--------------------------------------------------------------------------*/
/*------------------------------ INCLUDES ----------------------------------*/
/*--------------------------------------------------------------------------*/

#include "ADS/Contract.h"
#include "ADS/memory/ObjectPool.h"

#include <cstddef>
#include <initializer_list>
#include <iterator>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>

/*--------------------------------------------------------------------------*/
/*--------------------------- NAMESPACE ------------------------------------*/
/*--------------------------------------------------------------------------*/

namespace ADS
{

/*--------------------------------------------------------------------------*/
/*-------------------------- CLASS SinglyList ------------------------------*/
/*--------------------------------------------------------------------------*/

/// a SEQUENCE realized as a singly linked list with no sentinel
template< class T >
class SinglyList
{

/*--------------------------------------------------------------------------*/
 public:
 /// a cell of the list
 struct Cell
 {
  T value;      ///< the item
  Cell * next;  ///< the next cell, nil after the last one
  };

 using Item = T;      ///< the type of the items
 using Pos = Cell *;  ///< the cell before the item, nil for the first one

 /// the empty list
 SinglyList( void ) = default;

 /// the list of the given items, in their order
 SinglyList( std::initializer_list< T > items );

 /// a copy of `other`, cell by cell
 SinglyList( const SinglyList & other );

 /// the cells of `other`, which is left empty
 SinglyList( SinglyList && other ) noexcept;

 /// the items of `other`, by copy and swap
 SinglyList & operator=( SinglyList other ) noexcept;

 /// frees the cells
 ~SinglyList();

 /// exchanges the cells with `other`
 void swap( SinglyList & other ) noexcept;

/*--------------------------------------------------------------------------*/
/*-------------------------- THE SEQUENCE ----------------------------------*/
/*--------------------------------------------------------------------------*/

 /// true if there is no item
 [[nodiscard]] bool empty( void ) const;

 /// true on \f$ \mathit{pos}_{-1} \f$ and on \f$ \mathit{pos}_n \f$, the
 /// address of the last cell (nil if the list is empty)
 [[nodiscard]] bool finished( Pos p ) const;

 /// \f$ \mathit{pos}_0 \f$, i.e., nil
 [[nodiscard]] Pos head( void ) const;

 /// the position of the last item, \f$ O( n ) \f$
 ///
 /// In pseudocode (exercise 4.6), the cell before the last one found by a
 /// scan:
 /// \f[
 /// \class{pseudocode}{\begin{array}{r@{\quad}l}
 /// 1 & \textbf{function}\ \mathrm{tail}() \cr
 /// 2 & \quad \textbf{if}\ \mathit{first} = \textbf{nil}
 ///     \ \textbf{then return}\ \mathit{pos}_{-1}\quad \triangleright
 ///     \ \text{no item} \cr
 /// 3 & \quad p \gets \textbf{nil}\quad \triangleright
 ///     \ \text{the position of the first item} \cr
 /// 4 & \quad \textbf{while not}\ \mathrm{finished}( \mathrm{next}( p ) )
 ///     \ \textbf{do}\ p \gets \mathrm{next}( p ) \cr
 /// 5 & \quad \textbf{return}\ p
 /// \end{array}}
 /// \f]
 [[nodiscard]] Pos tail( void ) const;

 /// the position that follows \f$ p \f$
 /// \pre \f$ p \f$ is not \f$ \mathit{pos}_n \f$
 ADS_LEVEL_TAG [[nodiscard]] Pos next( Pos p ) const;

 /// the position that precedes \f$ p \f$, \f$ O( n ) \f$
 ///
 /// In pseudocode (exercise 4.6), a scan for the cell whose successor is
 /// \f$ p \f$, since no link goes back:
 /// \f[
 /// \class{pseudocode}{\begin{array}{r@{\quad}l}
 /// 1 & \textbf{function}\ \mathrm{prev}( p ) \cr
 /// 2 & \quad \textbf{if}\ p = \textbf{nil}\ \textbf{then return}
 ///     \ \mathit{pos}_{-1};\ \textbf{if}\ p = \mathit{first}
 ///     \ \textbf{then return nil} \cr
 /// 3 & \quad q \gets \text{the cell of the list whose } \mathit{next}
 ///     \text{ is } p \text{, by a scan from } \mathit{first} \cr
 /// 4 & \quad \textbf{return}\ q
 /// \end{array}}
 /// \f]
 [[nodiscard]] Pos prev( Pos p ) const;

 /// puts \f$ v \f$ in the position \f$ p \f$, i.e., before the item in
 /// \f$ p \f$; the new item takes the position \f$ p \f$
 ///
 /// In pseudocode (exercise 4.6), the new cell after the cell \f$ p \f$,
 /// or first if \f$ p \f$ is nil:
 /// \f[
 /// \class{pseudocode}{\begin{array}{r@{\quad}l}
 /// 1 & \textbf{function}\ \mathrm{insert}( p , v ) \cr
 /// 2 & \quad \ell \gets \mathit{first} \text{ if } p = \textbf{nil}
 ///     \text{, else } p.\mathit{next}\quad \triangleright
 ///     \ \text{the link to change} \cr
 /// 3 & \quad \ell \gets \text{a new cell of value } v \text{ whose }
 ///     \mathit{next} \text{ is the old } \ell \cr
 /// 4 & \quad \textbf{return}\ p
 /// \end{array}}
 /// \f]
 /// \pre \f$ p \f$ is not \f$ \mathit{pos}_{-1} \f$
 /// \post `read( p )` is \f$ v \f$
 ADS_LEVEL_TAG Pos insert( Pos p , const T & v );

 /// removes the item in the position \f$ p \f$, whose successor takes the
 /// position \f$ p \f$
 ///
 /// In pseudocode (exercise 4.6), the cell after \f$ p \f$ unlinked:
 /// \f[
 /// \class{pseudocode}{\begin{array}{r@{\quad}l}
 /// 1 & \textbf{function}\ \mathrm{remove}( p ) \cr
 /// 2 & \quad \ell \gets \mathit{first} \text{ if } p = \textbf{nil}
 ///     \text{, else } p.\mathit{next};\ t \gets \text{the cell } \ell
 ///     \text{ points to} \cr
 /// 3 & \quad \ell \gets t.\mathit{next};\ \text{free the cell } t \cr
 /// 4 & \quad \textbf{return}\ p\quad \triangleright
 ///     \ \text{now before the next item}
 /// \end{array}}
 /// \f]
 /// \pre \f$ p \f$ holds an item
 ADS_LEVEL_TAG Pos remove( Pos p );

 /// the item in the position \f$ p \f$
 /// \pre \f$ p \f$ holds an item
 ADS_LEVEL_TAG [[nodiscard]] const T & read( Pos p ) const;

 /// writes \f$ v \f$ in the position \f$ p \f$
 /// \pre \f$ p \f$ holds an item
 /// \post `read( p )` is \f$ v \f$
 ADS_LEVEL_TAG void write( Pos p , const T & v );

/*--------------------------------------------------------------------------*/
/*---------------------------- BEYOND THE BOOK -----------------------------*/
/*--------------------------------------------------------------------------*/

 /// the same items in the same order
 [[nodiscard]] bool operator==( const SinglyList & o ) const;

/*------------------------- THE STANDARD INTERFACE -------------------------*/

 // a forward iterator holds the cell of its item, not the cell before it
 // as a position does, so that the end is nil; it stays valid until its
 // cell is removed, and a change made through it bypasses the audits of
 // write()

 /// the iterator, on items const if `Const`
 template< bool Const >
 class Iterator
 {
  public:
  /// the category of the iterator, forward
  using iterator_category = std::forward_iterator_tag;
  using value_type = T;                    ///< the type of the items
  using difference_type = std::ptrdiff_t;  ///< the type of the distances
  /// a reference to an item, constant if `Const`
  using reference = std::conditional_t< Const , const T & , T & >;
  /// a pointer to an item, constant if `Const`
  using pointer = std::conditional_t< Const , const T * , T * >;

  /// the end
  Iterator( void ) = default;

  /// on the item of the cell \f$ c \f$, the end if \f$ c \f$ is nil
  explicit Iterator( Cell * c ) : f_c( c ) { }

  /// the const iterator from the other one
  template< bool C >
   requires( Const && ! C )
  Iterator( const Iterator< C > & o ) : f_c( o.f_c ) { }

  /// the item
  reference operator*( void ) const { return( f_c->value ); }
  /// the address of the item
  pointer operator->( void ) const { return( &**this ); }
  /// to the next cell
  Iterator & operator++( void ) {
   f_c = f_c->next;
   return( *this );
   }
  /// to the next cell, returning the iterator before the step
  Iterator operator++( int ) {
   auto t = *this;
   ++*this;
   return( t );
   }
  /// equal on the same cell
  bool operator==( const Iterator & o ) const = default;

  private:
  Cell * f_c = nullptr;  ///< the cell of the item, nil at the end

  template< bool >
  friend class Iterator;
  };

 /// the type of the items
 using value_type = T;
 /// the type of the sizes
 using size_type = std::size_t;
 /// the type of the distances
 using difference_type = std::ptrdiff_t;
 /// a reference to an item
 using reference = T &;
 /// a constant reference to an item
 using const_reference = const T &;
 /// the iterator on the items
 using iterator = Iterator< false >;
 /// the iterator on the constant items
 using const_iterator = Iterator< true >;

 /// the iterator on the first item
 [[nodiscard]] iterator begin( void ) { return( iterator( f_first ) ); }
 /// the iterator past the last item
 [[nodiscard]] iterator end( void ) { return( iterator() ); }
 /// the constant iterator on the first item
 [[nodiscard]] const_iterator begin( void ) const {
  return( const_iterator( f_first ) );
  }
 /// the constant iterator past the last item
 [[nodiscard]] const_iterator end( void ) const {
  return( const_iterator() );
  }
 /// the constant iterator on the first item
 [[nodiscard]] const_iterator cbegin( void ) const { return( begin() ); }
 /// the constant iterator past the last item
 [[nodiscard]] const_iterator cend( void ) const { return( end() ); }

 /// the list of the items of [ first , last ), in their order
 template< std::input_iterator I , std::sentinel_for< I > S >
 SinglyList( I first , S last );

 /// \f$ v \f$ at the front, for `std::front_inserter` (Morin's
 /// `push( x )`), \f$ O( 1 ) \f$
 void push_front( const T & v );

/*------------------------- THE SLList OF MORIN ----------------------------*/

 /// the number \f$ n \f$ of items, kept
 [[nodiscard]] std::size_t size( void ) const { return( f_size ); }

 /// \f$ v \f$ at the back, after the last cell (Morin's `add( x )`),
 /// \f$ O( 1 ) \f$
 void push_back( const T & v );

 /// removes the first item and returns it (Morin's `pop()` and
 /// `remove()`), \f$ O( 1 ) \f$
 /// \pre the list is not empty
 ADS_LEVEL_TAG T pop_front( void );

 /// the first item
 /// \pre the list is not empty
 ADS_LEVEL_TAG [[nodiscard]] const T & front( void ) const;

 /// the last item, from the last cell, \f$ O( 1 ) \f$
 /// \pre the list is not empty
 ADS_LEVEL_TAG [[nodiscard]] const T & back( void ) const;

 /// the item of rank \f$ i \f$, by a walk of \f$ i \f$ cells (exercise 3.3
 /// of Morin's book)
 /// \pre \f$ i < n \f$
 ADS_LEVEL_TAG [[nodiscard]] const T & get( std::size_t i ) const;

 /// \f$ x \f$ written at the rank \f$ i \f$, \f$ O( 1 + i ) \f$; the old
 /// item returned (exercise 3.3)
 /// \pre \f$ i < n \f$
 ADS_LEVEL_TAG T set( std::size_t i , const T & x );

 /// \f$ x \f$ put at the rank \f$ i \f$, after the cell of rank
 /// \f$ i - 1 \f$ reached by a walk, \f$ O( 1 + i ) \f$ (exercise 3.3)
 ///
 /// In pseudocode (Morin, exercise 3.3), \f$ \mathit{first} \f$ the first
 /// cell:
 /// \f[
 /// \class{pseudocode}{\begin{array}{r@{\quad}l}
 /// 1 & \textbf{procedure}\ \mathrm{add}( i , x ) \cr
 /// 2 & \quad \textbf{if}\ i = 0\ \textbf{then}\ \mathrm{pushFront}( x );
 ///     \ \textbf{return} \cr
 /// 3 & \quad u \gets \mathit{first};\ \textbf{repeat}\ i - 1
 ///     \ \text{ times: } u \gets u.\mathit{next} \cr
 /// 4 & \quad u.\mathit{next} \gets \text{a new cell of } x \text{ before }
 ///     u.\mathit{next};\ n \gets n + 1
 /// \end{array}}
 /// \f]
 /// \pre \f$ i \le n \f$
 /// \post one item more, \f$ x \f$ at the rank \f$ i \f$
 ADS_LEVEL_TAG void add( std::size_t i , const T & x );

 /// removes the item of rank \f$ i \f$ and returns it, \f$ O( 1 + i ) \f$
 /// (exercise 3.3)
 /// \pre \f$ i < n \f$
 /// \post one item less
 ADS_LEVEL_TAG T erase( std::size_t i );

 /// the item before the last one, by a walk that reads neither the size
 /// nor the last cell (exercise 3.2 of Morin's book), \f$ O( n ) \f$
 ///
 /// In pseudocode (Morin, exercise 3.2):
 /// \f[
 /// \class{pseudocode}{\begin{array}{r@{\quad}l}
 /// 1 & \textbf{function}\ \mathrm{secondLast}() \cr
 /// 2 & \quad u \gets \mathit{first} \cr
 /// 3 & \quad \textbf{while}\ u.\mathit{next}.\mathit{next} \ne
 ///     \textbf{nil}\ \textbf{do}\ u \gets u.\mathit{next} \cr
 /// 4 & \quad \textbf{return}\ u.\mathit{value}
 /// \end{array}}
 /// \f]
 /// \pre two items at least
 ADS_LEVEL_TAG [[nodiscard]] const T & secondLast( void ) const;

 /// the order of the items reversed by relinking the cells, in
 /// \f$ O( n ) \f$ time and \f$ O( 1 ) \f$ space, with no cell made
 /// (exercise 3.4 of Morin's book)
 ///
 /// In pseudocode (Morin, exercise 3.4):
 /// \f[
 /// \class{pseudocode}{\begin{array}{r@{\quad}l}
 /// 1 & \textbf{procedure}\ \mathrm{reverse}() \cr
 /// 2 & \quad p \gets \textbf{nil};\ u \gets \mathit{first};
 ///     \ \mathit{last} \gets u \cr
 /// 3 & \quad \textbf{while}\ u \ne \textbf{nil}\ \textbf{do}
 ///     \ w \gets u.\mathit{next};\ u.\mathit{next} \gets p;\ p \gets u;
 ///     \ u \gets w \cr
 /// 4 & \quad \mathit{first} \gets p
 /// \end{array}}
 /// \f]
 /// \post the items in the reverse order (an audit)
 ADS_LEVEL_TAG void reverse( void );

 /// counts the cells and throws `std::logic_error` if they are not the
 /// size kept (exercise 3.5 of Morin's book), \f$ O( n ) \f$
 void checkSize( void ) const;

/*--------------------------------------------------------------------------*/
 private:
 /// the cell of the item in the position \f$ p \f$
 [[nodiscard]] Cell * cell( Pos p ) const;

 /// the cell of rank \f$ i \f$, by a walk
 [[nodiscard]] Cell * walk( std::size_t i ) const;

 Cell * f_first = nullptr;   ///< the first cell
 Cell * f_last = nullptr;    ///< the last cell
 std::size_t f_size = 0;     ///< the number of items
 ObjectPool< Cell > f_pool;  ///< the cells
 /// its address is \f$ \mathit{pos}_{-1} \f$
 mutable Cell f_before{ T() , nullptr };

 };  // end( class SinglyList )

/*--------------------------------------------------------------------------*/

}  // end( namespace ADS )

/*--------------------------------------------------------------------------*/
/*-------------------------- IMPLEMENTATION --------------------------------*/
/*--------------------------------------------------------------------------*/

#include "ADS/sequence/impl/SinglyList.tpp"

/*--------------------------------------------------------------------------*/

#endif /* SinglyList.h included */

/*--------------------------------------------------------------------------*/
/*------------------------- End File SinglyList.h --------------------------*/
/*--------------------------------------------------------------------------*/
