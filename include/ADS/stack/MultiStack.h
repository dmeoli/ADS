/*--------------------------------------------------------------------------*/
/*--------------------------- File MultiStack.h ----------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * \f$ k \f$ STACKs in one structure [see `ADT.h`], beyond the book: the
 * items of all the stacks are cells of a single vector, each linked to the
 * cell below it in its stack, and the free cells form a further list, so
 * that the stacks share the space and none is full while the others have
 * room (the vector, a `std::vector`, grows by a constant factor when all
 * the cells are used). `push()`, `pop()` and `top()` on the stack
 * \f$ i \f$ take \f$ O( 1 ) \f$ amortized time; the stacks are numbered
 * from 0. It generalizes the two stacks in one vector of exercise 4.7.
 *
 * The contracts [see `Contract.h`]: \f$ k > 0 \f$, a stack \f$ i \f$ in
 * \f$ [ 0 , k ) \f$, and a stack that is not empty for `top()` and `pop()`;
 * the invariant is that each cell is in exactly one stack or in the free
 * list, and that the sizes count the cells of each stack. The operations
 * are defined in `MultiStack.tpp`.
 *
 * The guarantees when a copy or an allocation throws (since 0.2.0):
 * `push()` and `pop()` give the strong guarantee, the stacks as they were;
 * a free cell holds no item, so that `T` need not have a default
 * constructor.
 *
 * \see A. Montresor, Algoritmi e Strutture Dati, 2025, exercise 4.7,
 *      https://algoritmicamente.it/materiali/libro/capitoli/cap04.pdf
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

#ifndef __ADS_MultiStack
 #define __ADS_MultiStack
/* self-identification: #endif constant */

/*--------------------------------------------------------------------------*/
/*------------------------------ INCLUDES ----------------------------------*/
/*--------------------------------------------------------------------------*/

#include "ADS/Contract.h"
#include "ADS/Iterators.h"

#include <memory>
#include <ranges>
#include <type_traits>
#include <utility>
#include <vector>

/*--------------------------------------------------------------------------*/
/*--------------------------- NAMESPACE ------------------------------------*/
/*--------------------------------------------------------------------------*/

namespace ADS
{

/*--------------------------------------------------------------------------*/
/*---------------------------- CLASS MultiStack ----------------------------*/
/*--------------------------------------------------------------------------*/

/// \f$ k \f$ stacks sharing a vector of linked cells
template< class T >
class MultiStack
{

/*--------------------------------------------------------------------------*/
 public:
 using Item = T;  ///< the type of the items

 /// \f$ k \f$ empty stacks
 /// \pre \f$ k > 0 \f$
 ADS_LEVEL_TAG explicit MultiStack( int k );

 /// a copy of the stacks, cell by cell
 MultiStack( const MultiStack & ) = default;

 /// the stacks of `o`, which is left with no cell
 MultiStack( MultiStack && ) noexcept = default;

 /// the stacks of `o`, by copy and move
 MultiStack & operator=( const MultiStack & o ) {
  MultiStack c( o );
  return( *this = std::move( c ) );
  }

 /// the stacks of `o`, which is left with no cell
 MultiStack & operator=( MultiStack && ) noexcept = default;

 /// the number \f$ k \f$ of stacks
 [[nodiscard]] int stacks( void ) const;

 /// true if the stack \f$ i \f$ has no item
 /// \pre \f$ 0 \le i < k \f$
 ADS_LEVEL_TAG [[nodiscard]] bool empty( int i ) const;

 /// the number of items of the stack \f$ i \f$
 /// \pre \f$ 0 \le i < k \f$
 ADS_LEVEL_TAG [[nodiscard]] int size( int i ) const;

 /// the item on top of the stack \f$ i \f$
 /// \pre \f$ 0 \le i < k \f$, the stack \f$ i \f$ is not empty
 ADS_LEVEL_TAG [[nodiscard]] const T & top( int i ) const;

 /// \f$ v \f$ on the stack \f$ i \f$; \f$ v \f$ may be an item of the
 /// stacks, e.g., `top( j )`
 ///
 /// In pseudocode (exercise 4.7, with a free list as in Knuth, section
 /// 2.2.3), \f$ C \f$ the cells, \f$ \mathit{top}[ i ] \f$ the top cell of
 /// the stack \f$ i \f$, -1 for none:
 /// \f[
 /// \class{pseudocode}{\begin{array}{r@{\quad}l}
 /// 1 & \textbf{procedure}\ \mathrm{push}( i , v ) \cr
 /// 2 & \quad \textbf{if}\ \mathit{free} = -1\ \textbf{then}\ c \gets
 ///     \text{a new cell at the end of } C\quad \triangleright
 ///     \ \text{enlarging } C \text{ if full} \cr
 /// 3 & \quad \textbf{else}\ c \gets \mathit{free};\ \mathit{free} \gets
 ///     C[ c ].\mathit{below} \cr
 /// 4 & \quad C[ c ] \gets ( v , \mathit{top}[ i ] );\ \mathit{top}[ i ]
 ///     \gets c
 /// \end{array}}
 /// \f]
 /// \pre \f$ 0 \le i < k \f$
 /// \post one item more in the stack \f$ i \f$
 ADS_LEVEL_TAG void push( int i , const T & v );

 /// removes the item on top of the stack \f$ i \f$ and returns it
 ///
 /// In pseudocode (as `push()`), the cell given back to the free list:
 /// \f[
 /// \class{pseudocode}{\begin{array}{r@{\quad}l}
 /// 1 & \textbf{function}\ \mathrm{pop}( i ) \cr
 /// 2 & \quad c \gets \mathit{top}[ i ];\ v \gets C[ c ].\mathit{value};
 ///     \ \mathit{top}[ i ] \gets C[ c ].\mathit{below} \cr
 /// 3 & \quad C[ c ].\mathit{below} \gets \mathit{free};\ \mathit{free}
 ///     \gets c\quad \triangleright\ c \text{ back on the free list} \cr
 /// 4 & \quad \textbf{return}\ v
 /// \end{array}}
 /// \f]
 /// \pre \f$ 0 \le i < k \f$, the stack \f$ i \f$ is not empty
 /// \post one item less in the stack \f$ i \f$
 ADS_LEVEL_TAG T pop( int i );

/*--------------------------------------------------------------------------*/
 private:
 /// a cell: an item and the cell below it; a free cell holds no item, so
 /// that `T` needs no default constructor and no item outlives its `pop()`
 struct Cell
 {
  union
  {
   T value;  ///< the item, built in the cells of the stacks only
   };
  /// the cell below in its stack, -1 at the bottom; in a free cell, the
  /// next free cell \f$ c \f$ as \f$ -3 - c \f$ [see `link()`]
  int below;

  /// the cell of \f$ v \f$ on the cell \f$ b \f$
  Cell( const T & v , int b ) : value( v ) , below( b ) { }

  /// a free cell, for an item that is trivial, so that the cells are
  /// trivial too and moved as bytes when the vector grows
  Cell( void )
   requires std::is_trivial_v< T >
  = default;

  /// a copy of the bytes, for an item that is trivially copyable
  Cell( const Cell & o )
   requires std::is_trivially_copyable_v< T >
  = default;

  /// a copy, with the item if the cell has one
  Cell( const Cell & o ) : below( o.below ) {
   if( o.below >= -1 )
    std::construct_at( &value , o.value );
   }

  /// a copy of the bytes, for an item that is trivially copyable
  Cell( Cell && o )
   requires std::is_trivially_copyable_v< T >
  = default;

  /// the item of `o`, if it has one, moved
  Cell( Cell && o ) noexcept( std::is_nothrow_move_constructible_v< T > )
      : below( o.below ) {
   if( o.below >= -1 )
    std::construct_at( &value , std::move( o.value ) );
   }

  Cell & operator=( const Cell & ) = delete;

  /// the item destroyed, if the cell has one
  ~Cell() {
   if( below >= -1 )
    std::destroy_at( &value );
   }

  /// nothing to destroy, for an item with a trivial destructor
  ~Cell()
   requires std::is_trivially_destructible_v< T >
  = default;
  };

 /// the link of a free cell to the next one, \f$ c \mapsto -3 - c \f$,
 /// below -1 so that it tells a free cell; its own inverse
 static constexpr int link( int c ) noexcept { return( -3 - c ); }

 public:
/*------------------------- THE STANDARD INTERFACE -------------------------*/

 // a constant view of each stack, from the top to the bottom, forward

 using value_type = T;  ///< the type of the items
 /// a constant iterator from a top down along the cells
 using const_iterator = IndexIterator< Cell , T , &Cell::below ,
				       &Cell::value >;

 /// the items of the stack \f$ i \f$, the top first
 /// \pre \f$ 0 \le i < k \f$
 ADS_LEVEL_TAG [[nodiscard]] std::ranges::subrange< const_iterator >
 stack( int i ) const {
  ADS_PRE( ( i >= 0 ) && ( i < stacks() ) );
  return( std::ranges::subrange( const_iterator( &f_C , f_top[ i ] ) ,
				  const_iterator( &f_C , -1 ) ) );
  }

 private:
 /// each cell in one stack or free, the sizes right, in
 /// \f$ O( | C | + k ) \f$, \f$ | C | \f$ the most items held so far
 [[nodiscard]] bool partitioned( void ) const;

 std::vector< Cell > f_C;    ///< the cells of all the stacks
 std::vector< int > f_top;   ///< the top cell of each stack, -1 if none
 std::vector< int > f_size;  ///< the number of items of each stack
 int f_free = -1;            ///< the first free cell

 };  // end( class MultiStack )

/*--------------------------------------------------------------------------*/

}  // end( namespace ADS )

/*--------------------------------------------------------------------------*/
/*-------------------------- IMPLEMENTATION --------------------------------*/
/*--------------------------------------------------------------------------*/

#include "ADS/stack/impl/MultiStack.tpp"

/*--------------------------------------------------------------------------*/

#endif /* MultiStack.h included */

/*--------------------------------------------------------------------------*/
/*------------------------- End File MultiStack.h --------------------------*/
/*--------------------------------------------------------------------------*/
