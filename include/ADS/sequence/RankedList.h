/*--------------------------------------------------------------------------*/
/*---------------------------- File RankedList.h ---------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * A sequence with the interface of `std::list` and \f$ O( \log n ) \f$
 * expected time for every operation, the rank of an element and the three
 * splices included, beyond the book (since 0.2.0): the implicit treap of
 * `TreapList` [see `TreapList.h`], whose symmetric order is the order of
 * the sequence and whose nodes keep the size of their subtree, with a link
 * to the parent in each node, so that an iterator is a pointer to its node,
 * stable until the element is erased, from which the rank, the neighbors
 * and the list are reached without a search from the root.
 *
 * A node is one block: the links to the two children and to the parent, a
 * random priority of 64 bits and the size of the subtree (40 bytes on a
 * machine of 64 bits, `nodeBytes()` with the item), then the item. The list
 * holds a header with no item, whose left child is the root and which is
 * the parent of the root; `end()` is the header, so that an iterator stays
 * valid across the insertions, the erasures of other elements, the splices
 * (into another list too, as for `std::list`) and the operations that
 * relink the nodes (`sort()`, `merge()`, `reverse()`, `unique()`,
 * `remove_if()`), and `iteratorOf( p )` finds the node of an item from its
 * address.
 *
 * The costs, expected over the priorities: `rankOf()` climbs from the node
 * to the root adding the sizes of the left subtrees passed on the right;
 * `nth()` and `at()` go down by the sizes; an insertion links its node as
 * the leaf next to its position and rotates it up, an erasure rotates the
 * node down until it has one child at most, both with fewer than 2
 * rotations in expectation and the sizes of the path changed by one; a
 * splice is made of splits at a rank and joins along two spines, each
 * \f$ O( \log n ) \f$, the count of a range taken from the ranks of its
 * ends; one step of an iterator is \f$ O( \log n ) \f$ and a whole scan
 * \f$ O( n ) \f$. The operations that relink many nodes (the erasure of a
 * set of iterators, `remove_if()`, `unique()`, `reverse()`, `sort()`,
 * `merge()`, the insertion of a range) take the nodes in their new order
 * and link them into the treap of their priorities by the construction of
 * the Cartesian tree with a stack, in \f$ O( n ) \f$ time; no node moves
 * and no item is copied.
 *
 * The nodes come from the allocator `A` rebound to the node, by default a
 * `PoolAllocator` [see `PoolAllocator.h`] on the shared
 * `ConcurrentPoolResource::global()` [see `ConcurrentPool.h`], which takes
 * allocations from several threads at once (lists built in parallel) and a
 * free from any thread, the node going back to the heap of the thread that
 * made it; a list itself is used by one thread at a time. The priorities
 * come from `SplitMix64` [see `RandomHashing.h`], seeded by default with a
 * seed of its own per list; a node keeps its priority across a splice.
 *
 * The contracts [see `Contract.h`]: a rank is below `size()` (at most
 * `size()` for `nth()`), a list is not empty for `front()`, `back()` and
 * the pops, the allocators of two lists that splice are equal, an iterator
 * given to a list belongs to it (an audit, \f$ O( \log n ) \f$) and the
 * position of a splice within one list is not inside the range moved (an
 * audit, \f$ O( \log n ) \f$); the invariant, an \f$ O( n ) \f$ check at
 * the level 3, is the heap order of the priorities, the sizes and the links
 * to the parents. The operations are defined in `RankedList.tpp`.
 *
 * \see R. Seidel, C. R. Aragon, Randomized search trees, Algorithmica
 *      16(4-5), 464-497, 1996, doi:10.1007/BF01940876
 * \see J. Vuillemin, A unifying look at data structures, Communications of
 *      the ACM 23(4), 229-239, 1980, doi:10.1145/358841.358852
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

#ifndef __ADS_RankedList
 #define __ADS_RankedList
/* self-identification: #endif constant */

/*--------------------------------------------------------------------------*/
/*------------------------------ INCLUDES ----------------------------------*/
/*--------------------------------------------------------------------------*/

#include "ADS/Contract.h"
#include "ADS/dictionary/RandomHashing.h"
#include "ADS/memory/AllocatorAware.h"
#include "ADS/memory/ConcurrentPool.h"
#include "ADS/memory/PoolAllocator.h"

#include <algorithm>
#include <compare>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <initializer_list>
#include <iterator>
#include <memory>
#include <new>
#include <span>
#include <type_traits>
#include <utility>
#include <vector>

/*--------------------------------------------------------------------------*/
/*--------------------------- NAMESPACE ------------------------------------*/
/*--------------------------------------------------------------------------*/

namespace ADS
{

/*--------------------------------------------------------------------------*/
/*---------------------------- CLASS RankedList ----------------------------*/
/*--------------------------------------------------------------------------*/

/// a sequence of items of type `T` with the interface of `std::list`, on
/// an implicit treap with links to the parents (since 0.2.0)
template< class T , class A = PoolAllocator< T , ConcurrentPoolResource<> > >
class RankedList
{

/*--------------------------------------------------------------------------*/
 private:
 /// the links of a node, and the header of the list
 struct Links
 {
  Links * left = nullptr;      ///< the left child
  Links * right = nullptr;     ///< the right child
  Links * parent = nullptr;    ///< the parent, nil for the header
  std::uint64_t priority = 0;  ///< the random priority
  std::size_t s = 0;           ///< the nodes of the subtree
  };

 /// a node: the links, then the place of the item; a class of standard
 /// layout whatever `T` is, so that `offsetof()` finds the node of an item
 struct Node
 {
  Links l;                                  ///< the links
  alignas( T ) std::byte b[ sizeof( T ) ];  ///< the item
  };

 using NodeAlloc = detail::RebindAlloc< A , Node >;
 using NodeTraits = std::allocator_traits< NodeAlloc >;

/*--------------------------------------------------------------------------*/
 public:
/*------------------------- THE STANDARD INTERFACE -------------------------*/

 /// the iterator, on items const if `Const`: a pointer to the node, the
 /// header for the end
 template< bool Const >
 class Iterator
 {
  public:
  /// the category of the iterator, bidirectional
  using iterator_category = std::bidirectional_iterator_tag;
  using value_type = T;                    ///< the type of the items
  using difference_type = std::ptrdiff_t;  ///< the type of the distances
  /// a reference to an item, constant if `Const`
  using reference = std::conditional_t< Const , const T & , T & >;
  /// a pointer to an item, constant if `Const`
  using pointer = std::conditional_t< Const , const T * , T * >;

  /// an iterator on no node
  Iterator( void ) = default;

  /// on the node \f$ x \f$, the end if \f$ x \f$ is the header
  explicit Iterator( Links * x ) : f_x( x ) { }

  /// the const iterator from the other one
  template< bool C >
   requires( Const && ! C )
  Iterator( const Iterator< C > & o ) : f_x( o.links() ) { }

  /// the item
  reference operator*( void ) const { return( item( f_x ) ); }
  /// the address of the item
  pointer operator->( void ) const { return( &item( f_x ) ); }
  /// to the next node, in symmetric order
  Iterator & operator++( void ) {
   f_x = next( f_x );
   return( *this );
   }
  /// to the next node, returning the iterator before the step
  Iterator operator++( int ) {
   auto t = *this;
   ++*this;
   return( t );
   }
  /// to the previous node, in symmetric order
  Iterator & operator--( void ) {
   f_x = prev( f_x );
   return( *this );
   }
  /// to the previous node, returning the iterator before the step
  Iterator operator--( int ) {
   auto t = *this;
   --*this;
   return( t );
   }
  /// equal on the same node
  bool operator==( const Iterator & o ) const = default;

  /// the links of the node
  [[nodiscard]] Links * links( void ) const { return( f_x ); }

  private:
  Links * f_x = nullptr;  ///< the node
  };

 using Item = T;                          ///< the type of the items
 using value_type = T;                    ///< the type of the items
 using allocator_type = A;                ///< the allocator
 using size_type = std::size_t;           ///< the type of the sizes
 using difference_type = std::ptrdiff_t;  ///< the type of the distances
 using reference = T &;                   ///< a reference to an item
 using const_reference = const T &;       ///< a constant reference
 using pointer = T *;                     ///< a pointer to an item
 using const_pointer = const T *;         ///< a constant pointer
 /// the iterator on the items
 using iterator = Iterator< false >;
 /// the iterator on the constant items
 using const_iterator = Iterator< true >;
 /// the iterator on the items, backwards
 using reverse_iterator = std::reverse_iterator< iterator >;
 /// the iterator on the constant items, backwards
 using const_reverse_iterator = std::reverse_iterator< const_iterator >;

/*---------------------- CONSTRUCTING AND DESTRUCTING ----------------------*/

 /// the empty list, its priorities drawn from the seed, by default one of
 /// its own [see `detail::instanceSeed()`]
 RankedList( void ) : RankedList( A() ) { }

 /// the empty list on the allocator \f$ a \f$
 explicit RankedList( const A & a ,
		      std::uint64_t seed = detail::instanceSeed() )
     : f_a( a ) , f_g( seed ) { }

 /// \f$ n \f$ copies of \f$ v \f$, in \f$ O( n ) \f$ time
 RankedList( std::size_t n , const T & v , const A & a = A() );

 /// \f$ n \f$ items made by default, in \f$ O( n ) \f$ time
 explicit RankedList( std::size_t n , const A & a = A() );

 /// the items of \f$ [ first , last ) \f$, in \f$ O( n ) \f$ time
 template< std::input_iterator I , std::sentinel_for< I > S >
 RankedList( I first , S last , const A & a = A() );

 /// the items of the list \f$ l \f$, in \f$ O( n ) \f$ time
 RankedList( std::initializer_list< T > l , const A & a = A() )
     : RankedList( l.begin() , l.end() , a ) { }

 /// a copy of \f$ o \f$, on the allocator that the allocator of \f$ o \f$
 /// selects, in \f$ O( n ) \f$ time; the copy draws its own priorities
 RankedList( const RankedList & o );

 /// a copy of \f$ o \f$ on the allocator \f$ a \f$
 RankedList( const RankedList & o , const A & a );

 /// the nodes of \f$ o \f$, which is left empty, in \f$ O( 1 ) \f$ time
 RankedList( RankedList && o ) noexcept;

 /// \f$ o \f$ copied in place of the items, which are erased
 RankedList & operator=( const RankedList & o );

 /// the nodes of \f$ o \f$ in place of the items, which are erased; on
 /// unequal allocators that do not propagate, the items of \f$ o \f$ moved
 /// one by one
 RankedList & operator=( RankedList && o ) noexcept(
   detail::moveAssignNoexcept< NodeAlloc > );

 /// the items of the list \f$ l \f$ in place of the items
 RankedList & operator=( std::initializer_list< T > l ) {
  assign( l.begin() , l.end() );
  return( *this );
  }

 /// the nodes erased, in \f$ O( n ) \f$ time with no recursion
 ~RankedList();

 /// \f$ n \f$ copies of \f$ v \f$ in place of the items
 ADS_LEVEL_TAG void assign( std::size_t n , const T & v );

 /// the items of \f$ [ first , last ) \f$ in place of the items
 template< std::input_iterator I , std::sentinel_for< I > S >
 ADS_LEVEL_TAG void assign( I first , S last );

 /// the items of the list \f$ l \f$ in place of the items
 void assign( std::initializer_list< T > l ) { assign( l.begin() , l.end() ); }

 /// the allocator
 [[nodiscard]] A get_allocator( void ) const { return( A( f_a.alloc() ) ); }

/*------------------------------ THE ITEMS ---------------------------------*/

 /// the number \f$ n \f$ of items
 [[nodiscard]] std::size_t size( void ) const noexcept {
  return( sz( f_h.left ) );
  }

 /// true if there is no item
 [[nodiscard]] bool empty( void ) const noexcept { return( ! f_h.left ); }

 /// the largest number of items
 [[nodiscard]] std::size_t max_size( void ) const noexcept {
  return( NodeTraits::max_size( f_a.alloc() ) );
  }

 /// the bytes of a node, the links and the item, padded
 [[nodiscard]] static constexpr std::size_t nodeBytes( void ) noexcept {
  return( sizeof( Node ) );
  }

 /// the first item
 /// \pre the list is not empty
 ADS_LEVEL_TAG [[nodiscard]] T & front( void ) {
  ADS_PRE( ! empty() );
  return( *begin() );
  }
 /// the first item, constant
 /// \pre the list is not empty
 ADS_LEVEL_TAG [[nodiscard]] const T & front( void ) const {
  ADS_PRE( ! empty() );
  return( *begin() );
  }
 /// the last item
 /// \pre the list is not empty
 ADS_LEVEL_TAG [[nodiscard]] T & back( void ) {
  ADS_PRE( ! empty() );
  return( *--end() );
  }
 /// the last item, constant
 /// \pre the list is not empty
 ADS_LEVEL_TAG [[nodiscard]] const T & back( void ) const {
  ADS_PRE( ! empty() );
  return( *--end() );
  }

 /// the item of rank \f$ i \f$, in \f$ O( \log n ) \f$ expected time, by
 /// the descent of `nth()`
 /// \pre \f$ i < n \f$
 ADS_LEVEL_TAG [[nodiscard]] T & at( std::size_t i ) {
  ADS_PRE( i < size() );
  return( item( nodeAt( i ) ) );
  }
 /// the item of rank \f$ i \f$, constant
 /// \pre \f$ i < n \f$
 ADS_LEVEL_TAG [[nodiscard]] const T & at( std::size_t i ) const {
  ADS_PRE( i < size() );
  return( item( nodeAt( i ) ) );
  }

 /// the iterator on the item of rank \f$ i \f$, the end for \f$ i = n \f$,
 /// in \f$ O( \log n ) \f$ expected time
 ///
 /// In pseudocode (exercise 7.11 of Morin, as `TreapList::get()`),
 /// \f$ s \f$ the sizes:
 /// \f[
 /// \class{pseudocode}{\begin{array}{r@{\quad}l}
 /// 1 & \textbf{function}\ \mathrm{nth}( i ) \cr
 /// 2 & \quad \textbf{if}\ i = n\ \textbf{then return}\ \mathit{header} \cr
 /// 3 & \quad t \gets \mathit{root} \cr
 /// 4 & \quad \textbf{while}\ i \ne s( t.\mathit{left} )\ \textbf{do} \cr
 /// 5 & \qquad \textbf{if}\ i < s( t.\mathit{left} )\ \textbf{then}\ t
 ///     \gets t.\mathit{left} \cr
 /// 6 & \qquad \textbf{else}\ i \gets i - s( t.\mathit{left} ) - 1;\ t
 ///     \gets t.\mathit{right} \cr
 /// 7 & \quad \textbf{return}\ t
 /// \end{array}}
 /// \f]
 /// \pre \f$ i \le n \f$
 ADS_LEVEL_TAG [[nodiscard]] iterator nth( std::size_t i );
 /// the iterator on the item of rank \f$ i \f$, constant
 /// \pre \f$ i \le n \f$
 ADS_LEVEL_TAG [[nodiscard]] const_iterator nth( std::size_t i ) const;

 /// the rank of the item of \f$ p \f$, \f$ n \f$ for the end, in
 /// \f$ O( \log n ) \f$ expected time
 ///
 /// In pseudocode (beyond the book), \f$ s \f$ the sizes and \f$ x \f$ the
 /// node of \f$ p \f$:
 /// \f[
 /// \class{pseudocode}{\begin{array}{r@{\quad}l}
 /// 1 & \textbf{function}\ \mathrm{rankOf}( x ) \cr
 /// 2 & \quad \textbf{if}\ x = \mathit{header}\ \textbf{then return}\ n \cr
 /// 3 & \quad r \gets s( x.\mathit{left} ) \cr
 /// 4 & \quad \textbf{while}\ x.\mathit{parent} \ne \mathit{header}
 ///     \ \textbf{do} \cr
 /// 5 & \qquad \textbf{if}\ x = x.\mathit{parent}.\mathit{right}
 ///     \ \textbf{then}\ r \gets r + s( x.\mathit{parent}.\mathit{left} )
 ///     + 1 \cr
 /// 6 & \qquad x \gets x.\mathit{parent} \cr
 /// 7 & \quad \textbf{return}\ r
 /// \end{array}}
 /// \f]
 /// \pre \f$ p \f$ is an iterator of the list (an audit)
 ADS_LEVEL_TAG [[nodiscard]] std::size_t rankOf( const_iterator p ) const;

 /// the iterator on the item at the address \f$ p \f$, in \f$ O( 1 ) \f$
 /// time, by the offset of the item in its node
 /// \pre \f$ p \f$ is the address of an item of a `RankedList< T , A >`
 [[nodiscard]] static iterator iteratorOf( T * p ) noexcept {
  return( iterator( &nodeOf( p )->l ) );
  }
 /// the constant iterator on the item at the address \f$ p \f$
 /// \pre \f$ p \f$ is the address of an item of a `RankedList< T , A >`
 [[nodiscard]] static const_iterator iteratorOf( const T * p ) noexcept {
  return( const_iterator( &nodeOf( const_cast< T * >( p ) )->l ) );
  }

/*----------------------------- THE ITERATORS ------------------------------*/

 /// the iterator on the first item
 [[nodiscard]] iterator begin( void ) noexcept {
  return( iterator( first() ) );
  }
 /// the iterator past the last item, the header
 [[nodiscard]] iterator end( void ) noexcept { return( iterator( &f_h ) ); }
 /// the constant iterator on the first item
 [[nodiscard]] const_iterator begin( void ) const noexcept {
  return( const_iterator( first() ) );
  }
 /// the constant iterator past the last item
 [[nodiscard]] const_iterator end( void ) const noexcept {
  return( const_iterator( header() ) );
  }
 /// the constant iterator on the first item
 [[nodiscard]] const_iterator cbegin( void ) const noexcept {
  return( begin() );
  }
 /// the constant iterator past the last item
 [[nodiscard]] const_iterator cend( void ) const noexcept { return( end() ); }
 /// the iterator on the last item, backwards
 [[nodiscard]] reverse_iterator rbegin( void ) noexcept {
  return( reverse_iterator( end() ) );
  }
 /// the iterator before the first item, backwards
 [[nodiscard]] reverse_iterator rend( void ) noexcept {
  return( reverse_iterator( begin() ) );
  }
 /// the constant iterator on the last item, backwards
 [[nodiscard]] const_reverse_iterator rbegin( void ) const noexcept {
  return( const_reverse_iterator( end() ) );
  }
 /// the constant iterator before the first item, backwards
 [[nodiscard]] const_reverse_iterator rend( void ) const noexcept {
  return( const_reverse_iterator( begin() ) );
  }
 /// the constant iterator on the last item, backwards
 [[nodiscard]] const_reverse_iterator crbegin( void ) const noexcept {
  return( rbegin() );
  }
 /// the constant iterator before the first item, backwards
 [[nodiscard]] const_reverse_iterator crend( void ) const noexcept {
  return( rend() );
  }

/*------------------------------ INSERTIONS --------------------------------*/

 /// an item made of \f$ \mathit{args} \f$ inserted before \f$ p \f$, in
 /// \f$ O( \log n ) \f$ expected time; the iterator on it
 ///
 /// In pseudocode (Seidel and Aragon, by rank and with the links to the
 /// parents), \f$ x \f$ the new node and \f$ p \f$ the priorities:
 /// \f[
 /// \class{pseudocode}{\begin{array}{r@{\quad}l}
 /// 1 & \textbf{procedure}\ \mathrm{link}( x , \mathit{pos} ) \cr
 /// 2 & \quad \textbf{if}\ \mathit{pos}.\mathit{left} = \textbf{nil}
 ///     \ \textbf{then}\ \mathit{pos}.\mathit{left} \gets x \cr
 /// 3 & \quad \textbf{else}\ \text{the right child of the last node of }
 ///     \mathit{pos}.\mathit{left} \gets x \cr
 /// 4 & \quad \text{the size of each node from the parent of } x
 ///     \text{ to the root} \gets \text{that size} + 1 \cr
 /// 5 & \quad \textbf{while}\ x.\mathit{parent} \ne \mathit{header}
 ///     \ \textbf{and}\ p( x ) > p( x.\mathit{parent} )\ \textbf{do} \cr
 /// 6 & \qquad \text{rotate } x \text{ above its parent}
 /// \end{array}}
 /// \f]
 /// where the header, `end()`, has the root as its left child.
 template< class... Args >
 ADS_LEVEL_TAG iterator emplace( const_iterator p , Args &&... args );

 /// \f$ v \f$ inserted before \f$ p \f$; the iterator on it
 iterator insert( const_iterator p , const T & v ) {
  return( emplace( p , v ) );
  }
 /// \f$ v \f$ moved before \f$ p \f$; the iterator on it
 iterator insert( const_iterator p , T && v ) {
  return( emplace( p , std::move( v ) ) );
  }
 /// \f$ n \f$ copies of \f$ v \f$ inserted before \f$ p \f$, in
 /// \f$ O( n + \log m ) \f$ expected time on a list of \f$ m \f$; the
 /// iterator on the first, \f$ p \f$ if \f$ n = 0 \f$
 iterator insert( const_iterator p , std::size_t n , const T & v );
 /// the items of \f$ [ first , last ) \f$ inserted before \f$ p \f$, in
 /// \f$ O( k + \log n ) \f$ expected time for \f$ k \f$ items: their treap
 /// built in \f$ O( k ) \f$ time, then joined at the rank of \f$ p \f$
 template< std::input_iterator I , std::sentinel_for< I > S >
 iterator insert( const_iterator p , I first , S last );
 /// the items of \f$ l \f$ inserted before \f$ p \f$
 iterator insert( const_iterator p , std::initializer_list< T > l ) {
  return( insert( p , l.begin() , l.end() ) );
  }

 /// an item made of \f$ \mathit{args} \f$ appended; a reference to it
 template< class... Args >
 T & emplace_back( Args &&... args ) {
  return( *emplace( end() , std::forward< Args >( args )... ) );
  }
 /// an item made of \f$ \mathit{args} \f$ prepended; a reference to it
 template< class... Args >
 T & emplace_front( Args &&... args ) {
  return( *emplace( begin() , std::forward< Args >( args )... ) );
  }
 /// \f$ v \f$ appended
 void push_back( const T & v ) { emplace( end() , v ); }
 /// \f$ v \f$ moved to the end
 void push_back( T && v ) { emplace( end() , std::move( v ) ); }
 /// \f$ v \f$ prepended
 void push_front( const T & v ) { emplace( begin() , v ); }
 /// \f$ v \f$ moved to the front
 void push_front( T && v ) { emplace( begin() , std::move( v ) ); }

/*------------------------------- ERASURES ---------------------------------*/

 /// the item of \f$ p \f$ erased, in \f$ O( \log n ) \f$ expected time; the
 /// iterator on the next item
 ///
 /// In pseudocode (Seidel and Aragon, with the links to the parents),
 /// \f$ x \f$ the node of \f$ p \f$:
 /// \f[
 /// \class{pseudocode}{\begin{array}{r@{\quad}l}
 /// 1 & \textbf{procedure}\ \mathrm{unlink}( x ) \cr
 /// 2 & \quad \textbf{while}\ x\ \text{has two children}\ \textbf{do} \cr
 /// 3 & \qquad \text{rotate the child of larger priority above } x \cr
 /// 4 & \quad c \gets \text{the child of } x \text{, or } \textbf{nil} \cr
 /// 5 & \quad c \text{ in place of } x \text{ under } x.\mathit{parent} \cr
 /// 6 & \quad \text{the size of each node from } x.\mathit{parent}
 ///     \text{ to the root} \gets \text{that size} - 1
 /// \end{array}}
 /// \f]
 /// \pre \f$ p \f$ is an iterator of the list, not the end (an audit)
 ADS_LEVEL_TAG iterator erase( const_iterator p );

 /// the items of \f$ [ first , last ) \f$ erased, \f$ k \f$ of them, in
 /// \f$ O( k + \log n ) \f$ expected time by two splits and a join; the
 /// iterator on \f$ last \f$
 /// \pre \f$ [ first , last ) \f$ is a range of the list (an audit)
 ADS_LEVEL_TAG iterator erase( const_iterator first , const_iterator last );

 /// the items of the \f$ k \f$ distinct iterators of \f$ S \f$ erased in
 /// one pass: one by one in \f$ O( k \log n ) \f$ expected time if
 /// \f$ k \lceil \log_2 n \rceil < n \f$, else in \f$ O( n + k \log k ) \f$
 /// by their ranks, sorted, and the survivors linked again; the number
 /// erased
 /// \pre the iterators of \f$ S \f$ are distinct iterators of the list, no
 ///      one the end (an audit)
 ADS_LEVEL_TAG std::size_t erase( std::span< const const_iterator > S );

 /// the first item erased
 /// \pre the list is not empty
 ADS_LEVEL_TAG void pop_front( void ) {
  ADS_PRE( ! empty() );
  erase( begin() );
  }
 /// the last item erased
 /// \pre the list is not empty
 ADS_LEVEL_TAG void pop_back( void ) {
  ADS_PRE( ! empty() );
  erase( --end() );
  }

 /// all the items erased, in \f$ O( n ) \f$ time
 void clear( void ) noexcept;

 /// the size made \f$ n \f$: the last items erased, or items made by
 /// default appended
 void resize( std::size_t n );
 /// the size made \f$ n \f$: the last items erased, or copies of \f$ v \f$
 /// appended
 void resize( std::size_t n , const T & v );

/*------------------------------- SPLICES ----------------------------------*/

 /// the items of \f$ o \f$ moved before \f$ p \f$, \f$ o \f$ left empty, in
 /// \f$ O( \log n + \log m ) \f$ expected time for \f$ m \f$ items of
 /// \f$ o \f$: a split at the rank of \f$ p \f$ and two joins
 ///
 /// In pseudocode (Seidel and Aragon, beyond the book), \f$ T \f$ the treap
 /// of the list and \f$ O \f$ that of \f$ o \f$:
 /// \f[
 /// \class{pseudocode}{\begin{array}{r@{\quad}l}
 /// 1 & \textbf{procedure}\ \mathrm{splice}( \mathit{pos} , O ) \cr
 /// 2 & \quad ( C , D ) \gets \mathrm{split}( T , \mathrm{rankOf}(
 ///     \mathit{pos} ) ) \cr
 /// 3 & \quad T \gets \mathrm{join}( \mathrm{join}( C , O ) , D );\ O \gets
 ///     \textbf{nil}
 /// \end{array}}
 /// \f]
 /// \pre the allocators are equal, \f$ o \f$ is not the list
 ADS_LEVEL_TAG void splice( const_iterator p , RankedList & o );
 /// the same, \f$ o \f$ an rvalue
 void splice( const_iterator p , RankedList && o ) { splice( p , o ); }

 /// the item of \f$ i \f$ of \f$ o \f$ moved before \f$ p \f$, in
 /// \f$ O( \log n + \log m ) \f$ expected time: unlinked from \f$ o \f$ and
 /// linked here; \f$ o \f$ may be the list
 /// \pre the allocators are equal, \f$ i \f$ is an iterator of \f$ o \f$,
 ///      not the end (an audit)
 ADS_LEVEL_TAG void splice( const_iterator p , RankedList & o ,
			    const_iterator i );
 /// the same, \f$ o \f$ an rvalue
 void splice( const_iterator p , RankedList && o , const_iterator i ) {
  splice( p , o , i );
  }

 /// the items of \f$ [ first , last ) \f$ of \f$ o \f$ moved before
 /// \f$ p \f$, in \f$ O( \log n + \log m ) \f$ expected time whatever their
 /// number: two splits of \f$ o \f$ at the ranks of the ends and a join,
 /// then a split here at the rank of \f$ p \f$ and two joins; \f$ o \f$ may
 /// be the list
 ///
 /// In pseudocode (Seidel and Aragon, beyond the book):
 /// \f[
 /// \class{pseudocode}{\begin{array}{r@{\quad}l}
 /// 1 & \textbf{procedure}\ \mathrm{spliceRange}( \mathit{pos} , O ,
 ///     f , l ) \cr
 /// 2 & \quad r_1 \gets \mathrm{rankOf}( f );\ r_2 \gets \mathrm{rankOf}(
 ///     l ) \cr
 /// 3 & \quad ( O , B ) \gets \mathrm{split}( O , r_2 );\ ( O , M ) \gets
 ///     \mathrm{split}( O , r_1 );\ O \gets \mathrm{join}( O , B ) \cr
 /// 4 & \quad ( C , D ) \gets \mathrm{split}( T , \mathrm{rankOf}(
 ///     \mathit{pos} ) ) \cr
 /// 5 & \quad T \gets \mathrm{join}( \mathrm{join}( C , M ) , D )
 /// \end{array}}
 /// \f]
 /// where the rank of \f$ \mathit{pos} \f$ is read after line 3, when
 /// \f$ O \f$ is the list itself.
 /// \pre the allocators are equal, \f$ [ first , last ) \f$ is a range of
 ///      \f$ o \f$ and, if \f$ o \f$ is the list, \f$ p \f$ is not in it
 ///      (audits)
 ADS_LEVEL_TAG void splice( const_iterator p , RankedList & o ,
			    const_iterator first , const_iterator last );
 /// the same, \f$ o \f$ an rvalue
 void splice( const_iterator p , RankedList && o , const_iterator first ,
	      const_iterator last ) {
  splice( p , o , first , last );
  }

/*---------------------------- THE OPERATIONS ------------------------------*/

 /// the items equal to \f$ v \f$ erased, in \f$ O( n ) \f$ time; their
 /// number
 std::size_t remove( const T & v ) {
  return( remove_if( [ &v ]( const T & x ) { return( x == v ); } ) );
  }

 /// the items for which \f$ q \f$ is true erased, in one pass and
 /// \f$ O( n ) \f$ time, the survivors linked again; their number. If
 /// \f$ q \f$ throws, the list is unchanged
 template< class Q >
 ADS_LEVEL_TAG std::size_t remove_if( Q q );

 /// each item equal to the one before it erased, in \f$ O( n ) \f$ time;
 /// their number
 std::size_t unique( void ) { return( unique( std::equal_to<>() ) ); }

 /// each item for which \f$ q( \mathit{previous} , \mathit{item} ) \f$ is
 /// true erased, the previous item kept, in \f$ O( n ) \f$ time; their
 /// number. If \f$ q \f$ throws, the list is unchanged
 template< class Q >
 ADS_LEVEL_TAG std::size_t unique( Q q );

 /// the order of the items reversed, in \f$ O( n ) \f$ time, by linking
 /// the nodes again in the reverse order
 void reverse( void ) noexcept;

 /// the items sorted by \f$ < \f$, stably, in \f$ O( n \log n ) \f$ time:
 /// the nodes sorted as pointers, then linked again
 void sort( void ) { sort( std::less<>() ); }

 /// the items sorted by \f$ c \f$, stably; if \f$ c \f$ throws, the list is
 /// unchanged
 template< class C >
 ADS_LEVEL_TAG void sort( C c );

 /// the items of \f$ o \f$, sorted, merged into the sorted list by
 /// \f$ < \f$, in \f$ O( n + m ) \f$ time, \f$ o \f$ left empty
 /// \pre the allocators are equal
 void merge( RankedList & o ) { merge( o , std::less<>() ); }
 /// the same, \f$ o \f$ an rvalue
 void merge( RankedList && o ) { merge( o , std::less<>() ); }

 /// the items of \f$ o \f$, sorted by \f$ c \f$, merged into the list
 /// sorted by \f$ c \f$, stably (the items of the list first among the
 /// equivalent ones); if \f$ c \f$ throws, both lists are unchanged
 /// \pre the allocators are equal
 template< class C >
 ADS_LEVEL_TAG void merge( RankedList & o , C c );
 /// the same, \f$ o \f$ an rvalue
 template< class C >
 void merge( RankedList && o , C c ) {
  merge( o , std::move( c ) );
  }

 /// the items, the allocators (if they propagate) and the priorities
 /// exchanged with \f$ o \f$, in \f$ O( 1 ) \f$ time
 /// \pre the allocators are equal if they do not propagate on a swap
 void swap( RankedList & o ) noexcept( detail::swapNoexcept< NodeAlloc > );

 /// the lists exchanged
 friend void swap( RankedList & a ,
		   RankedList & b ) noexcept( noexcept( a.swap( b ) ) ) {
  a.swap( b );
  }

 /// equal on equal sizes and equal items in order
 friend bool operator==( const RankedList & a , const RankedList & b ) {
  return( ( a.size() == b.size() ) &&
	   std::equal( a.begin() , a.end() , b.begin() ) );
  }

 /// the lexicographic order of the items
 friend auto operator<=>( const RankedList & a , const RankedList & b )
  requires std::three_way_comparable< T >
 {
  return( std::lexicographical_compare_three_way( a.begin() , a.end() ,
						   b.begin() , b.end() ) );
  }

/*--------------------------------------------------------------------------*/
 private:
 static std::size_t sz( const Links * t ) noexcept { return( t ? t->s : 0 ); }
 static void update( Links * t ) noexcept {
  t->s = 1 + sz( t->left ) + sz( t->right );
  }
 static T & item( Links * x ) noexcept {
  return( *std::launder(
    reinterpret_cast< T * >( reinterpret_cast< Node * >( x )->b ) ) );
  }
 static Node * nodeOf( T * p ) noexcept {
  return( reinterpret_cast< Node * >( reinterpret_cast< std::byte * >( p ) -
				       offsetof( Node , b ) ) );
  }
 static Links * leftmost( Links * x ) noexcept;
 static Links * rightmost( Links * x ) noexcept;
 static Links * next( Links * x ) noexcept;
 static Links * prev( Links * x ) noexcept;
 static void rotateUp( Links * x ) noexcept;
 static std::pair< Links * , Links * > split( Links * t ,
					     std::size_t i ) noexcept;
 static Links * join( Links * a , Links * b ) noexcept;
 static Links * build( std::span< Links * const > V );

 Links * header( void ) const noexcept {
  return( const_cast< Links * >( &f_h ) );
  }
 Links * first( void ) const noexcept {
  return( f_h.left ? leftmost( f_h.left ) : header() );
  }
 void setRoot( Links * r ) noexcept {
  f_h.left = r;
  if( r )
   r->parent = &f_h;
  }
 Links * nodeAt( std::size_t i ) const noexcept;
 bool owns( const Links * x ) const noexcept;
 static bool distinct( std::span< const const_iterator > S );
 template< class... Args >
 Links * make( Args &&... args );
 void destroy( Links * x ) noexcept;
 void destroyAll( Links * t ) noexcept;
 void link( Links * x , Links * p ) noexcept;
 void unlink( Links * x ) noexcept;
 void relink( std::span< Links * const > V );
 std::vector< Links * > nodes( void ) const;
 template< std::input_iterator I , std::sentinel_for< I > S >
 std::vector< Links * > makeAll( I first , S last );
 bool valid( void ) const;

 Links f_h;                             ///< the header, end()
 detail::AllocHolder< NodeAlloc > f_a;  ///< the allocator of the nodes
 SplitMix64 f_g;                        ///< the generator of the priorities

 };  // end( class RankedList )

/*--------------------------------------------------------------------------*/

}  // end( namespace ADS )

/*--------------------------------------------------------------------------*/
/*-------------------------- IMPLEMENTATION --------------------------------*/
/*--------------------------------------------------------------------------*/

#include "ADS/sequence/impl/RankedList.tpp"

/*--------------------------------------------------------------------------*/

#endif /* RankedList.h included */

/*--------------------------------------------------------------------------*/
/*-------------------------- End File RankedList.h -------------------------*/
/*--------------------------------------------------------------------------*/
