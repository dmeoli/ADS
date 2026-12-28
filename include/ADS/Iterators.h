/*--------------------------------------------------------------------------*/
/*---------------------------- File Iterators.h ----------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * The iterators that the containers of the library have in common, beyond
 * the book: they give a container the interface of the standard library
 * (`begin()`, `end()`, the categories of the iterators), so that the
 * range-for, the algorithms of `std` and of `std::ranges`, and those of
 * Boost visit it.
 *
 * - `LinkedIterator` walks cells linked by a pointer, the member `Next`, and
 *   reads the member `Value` of each, the end being nil: a forward iterator
 *   for the singly linked lists, queues and stacks.
 * - `IndexIterator` walks cells of a vector linked by an index, the member
 *   `Next`, the end being -1: a forward iterator for the structures whose
 *   cells are a vector with a free list (the stacks sharing one space).
 * - `CircularIterator` is the random-access iterator on the items of a
 *   circular vector, the item \f$ i \f$ from the head being at the place
 *   \f$ ( \mathit{head} + i ) \bmod c \f$, \f$ c \f$ the capacity, so that
 *   the order of the items is that of the queue and not that of the places.
 *
 * - `RankIterator` is the random-access iterator of a container that reads
 *   its items by rank, `c[ i ]`, \f$ i \f$ from 0: the lists of blocks
 *   whose rank is a computation (a rootish, a dual or a cubish array), whose
 *   iterator is the rank and the container.
 *
 * - `IndirectIterator` reads through a random-access iterator on pointers
 *   (smart or not): a random-access view of a vector of pointers to the
 *   items, as the heaps of handles keep them.
 *
 * - `SlotIterator` walks the places \f$ 0 , \ldots , m - 1 \f$ of a table,
 *   skipping those that a policy `P` declares empty (or deleted, for the
 *   open addressing with lazy deletion), and reads each through `P`:
 *   `P::size()`, `P::occupied()` and `P::read()` take the owner and the
 *   place, so that a policy nested in the owner reads its private fields;
 *   the reading may build its result (a pair of references, a key computed
 *   from the place), in which case the iterator is a forward iterator of
 *   C++20 and only an input iterator for the older algorithms, as the views
 *   of `std` are. A whole visit costs \f$ \Theta( m ) \f$.
 * - `KeyIterator` reads the member `first` of what another iterator reads,
 *   the keys of a dictionary as the items of a set: by reference, or by
 *   value if that iterator reads a temporary that holds the key (since
 *   0.2.0).
 *
 * - `PairRef` is the pair of references ( key , value ) that the iterators
 *   of the dictionaries read, a `std::pair< const K & , const V & >` whose
 *   value type is the pair of the copies, `std::pair< K , V >`: the
 *   `std::ranges::range_value_t` of a dictionary is then a pair that owns
 *   its key and its value, so that `std::ranges::to< std::vector >()` and
 *   the vectors of `range_value_t` copy the items instead of keeping
 *   references into the dictionary, which a rebuilding or the end of the
 *   dictionary would leave dangling. Since C++23 the standard library gives
 *   the common reference of a pair of references and of a pair of values,
 *   and `PairRef` is the `std::pair` itself; C++20 gives none, and there
 *   (or where the value type is not that of the references, a
 *   `std::string` for a `std::string_view`) `PairRef` is a class derived
 *   from the pair that declares it, so that the iterators are iterators of
 *   the concepts of C++20, tuple-like as the pair for the structured
 *   bindings and `std::views::keys` (of C++20; that of C++23 takes only the
 *   types of the standard library).
 *
 * - `PathIterator` visits a binary tree in symmetric order keeping the path
 *   from the root to the current node, so that it needs no link to the
 *   parent and goes both ways; a policy `P` gives the root, the children and
 *   the reading of a node, as for `SlotIterator`. A prefix step costs
 *   \f$ O( 1 ) \f$ amortized over a whole visit and \f$ O( h ) \f$ at
 *   most, the path \f$ O( h ) \f$ space; a postfix step, as any copy of
 *   the iterator, also copies the path, in \f$ O( h ) \f$ time.
 *
 * - `WalkIterator` follows the nodes of a tree (pointers or indices) by a
 *   policy `P` whose `next( o , n , root )`, `o` a pointer to the owner (nil
 *   if the nodes need none), gives the node after `n` in the walk below
 *   `root`, or `P::none`: the children of a node, the preorder and the
 *   symmetric order by the links to the parents, with no stack.
 *
 * `LinkedIterator`, `IndexIterator`, `CircularIterator` and `RankIterator`
 * have a constant and a mutable form, by the parameter `Const`, and the
 * mutable one converts to the constant one; `IndirectIterator`,
 * `SlotIterator`, `KeyIterator` and `PathIterator` read constant items, and
 * `WalkIterator` gives the nodes by value. An iterator stays valid as long
 * as the cells (or the vector) it refers to do; the containers that keep an
 * invariant on their items (a heap, a set) expose only the constant form.
 * These are adaptors with no contracts of their own: the containers check
 * theirs.
 *
 * \see B. Stroustrup, The C++ Programming Language, 4th ed., Addison-Wesley,
 *      2013, chapter 33 (the iterators)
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

#ifndef __ADS_Iterators
 #define __ADS_Iterators
/* self-identification: #endif constant */

/*--------------------------------------------------------------------------*/
/*------------------------------ INCLUDES ----------------------------------*/
/*--------------------------------------------------------------------------*/

#include <compare>
#include <cstddef>
#include <iterator>
#include <tuple>
#include <type_traits>
#include <utility>
#include <vector>
#include <version>
#if defined( __cpp_lib_format_ranges )
 #include <format>
#endif

/*--------------------------------------------------------------------------*/
/*--------------------------- NAMESPACE ------------------------------------*/
/*--------------------------------------------------------------------------*/

namespace ADS
{

/*--------------------------------------------------------------------------*/
/*------------------------- CLASS LinkedIterator ---------------------------*/
/*--------------------------------------------------------------------------*/

/// a forward iterator along the cells `C` linked by the member `Next`, on
/// the items `V` in the member `Value`; nil is the end
template< class C , class V , C * C::* Next , V C::* Value ,
	  bool Const = true >
class LinkedIterator
{
 using Cell = std::conditional_t< Const , const C , C >;

 public:
 using iterator_category = std::forward_iterator_tag;  ///< forward
 using value_type = V;                                 ///< the items
 using difference_type = std::ptrdiff_t;               ///< the distances
 /// a reference to an item, constant if `Const`
 using reference = std::conditional_t< Const , const V & , V & >;
 /// a pointer to an item, constant if `Const`
 using pointer = std::conditional_t< Const , const V * , V * >;

 /// the end
 LinkedIterator( void ) = default;

 /// on the item of the cell \f$ c \f$, the end if \f$ c \f$ is nil
 explicit LinkedIterator( Cell * c ) : f_c( c ) { }

 /// the constant iterator from the mutable one
 template< bool K >
  requires( Const && ! K )
 LinkedIterator( const LinkedIterator< C , V , Next , Value , K > & o )
     : f_c( o.cell() ) { }

 /// the item
 reference operator*( void ) const { return( f_c->*Value ); }

 /// the address of the item
 pointer operator->( void ) const { return( &( f_c->*Value ) ); }

 /// to the next cell, by the link `Next`
 LinkedIterator & operator++( void ) {
  f_c = f_c->*Next;
  return( *this );
  }

 /// to the next cell, returning the iterator before the step
 LinkedIterator operator++( int ) {
  auto t = *this;
  ++*this;
  return( t );
  }

 /// equal on the same cell
 bool operator==( const LinkedIterator & o ) const = default;

 /// the cell of the item, nil at the end
 [[nodiscard]] Cell * cell( void ) const { return( f_c ); }

 private:
 Cell * f_c = nullptr;

 };  // end( class LinkedIterator )

/*--------------------------------------------------------------------------*/
/*-------------------------- CLASS IndexIterator ---------------------------*/
/*--------------------------------------------------------------------------*/

/// a forward iterator along the cells `C` of a vector linked by the index in
/// the member `Next`, on the items `V` in the member `Value`; -1 is the end
template< class C , class V , int C::* Next , V C::* Value ,
	  bool Const = true >
class IndexIterator
{
 using Cells =
   std::conditional_t< Const , const std::vector< C > , std::vector< C > >;

 public:
 using iterator_category = std::forward_iterator_tag;  ///< forward
 using value_type = V;                                 ///< the items
 using difference_type = std::ptrdiff_t;               ///< the distances
 /// a reference to an item, constant if `Const`
 using reference = std::conditional_t< Const , const V & , V & >;
 /// a pointer to an item, constant if `Const`
 using pointer = std::conditional_t< Const , const V * , V * >;

 /// the end
 IndexIterator( void ) = default;

 /// on the item of the cell \f$ A[ c ] \f$, the end if \f$ c = -1 \f$
 IndexIterator( Cells * A , int c ) : f_A( A ) , f_c( c ) { }

 /// the constant iterator from the mutable one
 template< bool K >
  requires( Const && ! K )
 IndexIterator( const IndexIterator< C , V , Next , Value , K > & o )
     : f_A( o.cells() ) , f_c( o.index() ) { }

 /// the item
 reference operator*( void ) const { return( ( *f_A )[ f_c ].*Value ); }

 /// the address of the item
 pointer operator->( void ) const { return( &**this ); }

 /// to the next cell, by the index `Next`
 IndexIterator & operator++( void ) {
  f_c = ( *f_A )[ f_c ].*Next;
  return( *this );
  }

 /// to the next cell, returning the iterator before the step
 IndexIterator operator++( int ) {
  auto t = *this;
  ++*this;
  return( t );
  }

 /// equal on the same cell; any two ends are equal
 bool operator==( const IndexIterator & o ) const {
  return( ( f_c == o.f_c ) && ( ( f_c < 0 ) || ( f_A == o.f_A ) ) );
  }

 /// the vector of the cells
 [[nodiscard]] Cells * cells( void ) const { return( f_A ); }

 /// the index of the cell, -1 at the end
 [[nodiscard]] int index( void ) const { return( f_c ); }

 private:
 Cells * f_A = nullptr;
 int f_c = -1;

 };  // end( class IndexIterator )

/*--------------------------------------------------------------------------*/
/*------------------------ CLASS CircularIterator --------------------------*/
/*--------------------------------------------------------------------------*/

/// the random-access iterator on the items of a circular vector of the
/// capacity \f$ c \f$ whose first item is at the place \f$ \mathit{head} \f$,
/// the item \f$ i \f$ at the place \f$ ( \mathit{head} + i ) \bmod c \f$
template< class T , bool Const = true >
class CircularIterator
{
 using Item = std::conditional_t< Const , const T , T >;

 public:
 /// random access
 using iterator_category = std::random_access_iterator_tag;
 using value_type = T;                    ///< the items
 using difference_type = std::ptrdiff_t;  ///< the distances
 using reference = Item &;                ///< a reference to an item
 using pointer = Item *;                  ///< a pointer to an item

 /// an iterator on no vector
 CircularIterator( void ) = default;

 /// on the item \f$ i \f$ from the head of the vector \f$ A \f$
 CircularIterator( Item * A , std::size_t head , std::size_t capacity ,
		   difference_type i )
     : f_A( A ) , f_head( head ) , f_cap( capacity ) , f_i( i ) { }

 /// the constant iterator from the mutable one
 template< bool K >
  requires( Const && ! K )
 CircularIterator( const CircularIterator< T , K > & o )
     : f_A( o.base() ) , f_head( o.head() ) , f_cap( o.capacity() ) ,
       f_i( o.index() ) { }

 /// the item
 reference operator*( void ) const { return( ( *this )[ 0 ] ); }

 /// the address of the item
 pointer operator->( void ) const { return( &**this ); }

 /// the item \f$ k \f$ places on, at the place
 /// \f$ ( \mathit{head} + i + k ) \bmod c \f$
 reference operator[]( difference_type k ) const {
  return( f_A[ ( f_head + std::size_t( f_i + k ) ) % f_cap ] );
  }

 /// to the next item
 CircularIterator & operator++( void ) {
  ++f_i;
  return( *this );
  }

 /// to the previous item
 CircularIterator & operator--( void ) {
  --f_i;
  return( *this );
  }

 /// to the next item, returning the iterator before the step
 CircularIterator operator++( int ) {
  auto t = *this;
  ++f_i;
  return( t );
  }

 /// to the previous item, returning the iterator before the step
 CircularIterator operator--( int ) {
  auto t = *this;
  --f_i;
  return( t );
  }

 /// \f$ k \f$ items on
 CircularIterator & operator+=( difference_type k ) {
  f_i += k;
  return( *this );
  }

 /// \f$ k \f$ items back
 CircularIterator & operator-=( difference_type k ) {
  f_i -= k;
  return( *this );
  }

 /// the iterator \f$ k \f$ items after \f$ a \f$
 friend CircularIterator operator+( CircularIterator a , difference_type k ) {
  return( a += k );
  }
 /// the iterator \f$ k \f$ items after \f$ a \f$
 friend CircularIterator operator+( difference_type k , CircularIterator a ) {
  return( a += k );
  }
 /// the iterator \f$ k \f$ items before \f$ a \f$
 friend CircularIterator operator-( CircularIterator a , difference_type k ) {
  return( a -= k );
  }
 /// the number of items from \f$ b \f$ to \f$ a \f$
 friend difference_type operator-( const CircularIterator & a ,
				   const CircularIterator & b ) {
  return( a.f_i - b.f_i );
  }

 /// equal on the same index from the head
 bool operator==( const CircularIterator & o ) const {
  return( f_i == o.f_i );
  }

 /// the order of the indices from the head
 std::strong_ordering operator<=>( const CircularIterator & o ) const {
  return( f_i <=> o.f_i );
  }

 /// the vector
 [[nodiscard]] Item * base( void ) const { return( f_A ); }

 /// the place of the first item
 [[nodiscard]] std::size_t head( void ) const { return( f_head ); }

 /// the capacity \f$ c \f$ of the vector
 [[nodiscard]] std::size_t capacity( void ) const { return( f_cap ); }

 /// the index \f$ i \f$ of the item from the head
 [[nodiscard]] difference_type index( void ) const { return( f_i ); }

 private:
 Item * f_A = nullptr;
 std::size_t f_head = 0 , f_cap = 1;
 difference_type f_i = 0;  ///< the item from the head

 };  // end( class CircularIterator )

/*--------------------------------------------------------------------------*/
/*-------------------------- CLASS RankIterator ----------------------------*/
/*--------------------------------------------------------------------------*/

/// the random-access iterator on the items of a container `C` read by rank,
/// `c[ i ]` the item \f$ i \f$, of the type `T`
template< class C , class T , bool Const = true >
class RankIterator
{
 using Owner = std::conditional_t< Const , const C , C >;
 using Item = std::conditional_t< Const , const T , T >;

 public:
 /// random access
 using iterator_category = std::random_access_iterator_tag;
 using value_type = T;                    ///< the items
 using difference_type = std::ptrdiff_t;  ///< the distances
 using reference = Item &;                ///< a reference to an item
 using pointer = Item *;                  ///< a pointer to an item

 /// an iterator on no container
 RankIterator( void ) = default;

 /// on the item of rank \f$ i \f$ of `c`
 RankIterator( Owner * c , std::size_t i ) : f_c( c ) , f_i( i ) { }

 /// the constant iterator from the mutable one
 template< bool K >
  requires( Const && ! K )
 RankIterator( const RankIterator< C , T , K > & o )
     : f_c( o.owner() ) , f_i( o.rank() ) { }

 /// the item
 reference operator*( void ) const { return( ( *f_c )[ f_i ] ); }

 /// the address of the item
 pointer operator->( void ) const { return( &**this ); }

 /// the item \f$ k \f$ ranks on
 reference operator[]( difference_type k ) const {
  return( ( *f_c )[ f_i + std::size_t( k ) ] );
  }

 /// to the next item
 RankIterator & operator++( void ) {
  ++f_i;
  return( *this );
  }

 /// to the previous item
 RankIterator & operator--( void ) {
  --f_i;
  return( *this );
  }

 /// to the next item, returning the iterator before the step
 RankIterator operator++( int ) {
  auto t = *this;
  ++f_i;
  return( t );
  }

 /// to the previous item, returning the iterator before the step
 RankIterator operator--( int ) {
  auto t = *this;
  --f_i;
  return( t );
  }

 /// \f$ k \f$ items on
 RankIterator & operator+=( difference_type k ) {
  f_i += std::size_t( k );
  return( *this );
  }

 /// \f$ k \f$ items back
 RankIterator & operator-=( difference_type k ) {
  f_i -= std::size_t( k );
  return( *this );
  }

 /// the iterator \f$ k \f$ items after \f$ a \f$
 friend RankIterator operator+( RankIterator a , difference_type k ) {
  return( a += k );
  }
 /// the iterator \f$ k \f$ items after \f$ a \f$
 friend RankIterator operator+( difference_type k , RankIterator a ) {
  return( a += k );
  }
 /// the iterator \f$ k \f$ items before \f$ a \f$
 friend RankIterator operator-( RankIterator a , difference_type k ) {
  return( a -= k );
  }
 /// the number of items from \f$ b \f$ to \f$ a \f$
 friend difference_type operator-( const RankIterator & a ,
				   const RankIterator & b ) {
  return( difference_type( a.f_i - b.f_i ) );
  }

 /// equal on the same rank
 bool operator==( const RankIterator & o ) const { return( f_i == o.f_i ); }

 /// the order of the ranks
 std::strong_ordering operator<=>( const RankIterator & o ) const {
  return( f_i <=> o.f_i );
  }

 /// the container
 [[nodiscard]] Owner * owner( void ) const { return( f_c ); }

 /// the rank \f$ i \f$ of the item
 [[nodiscard]] std::size_t rank( void ) const { return( f_i ); }

 private:
 Owner * f_c = nullptr;
 std::size_t f_i = 0;  ///< the rank of the item

 };  // end( class RankIterator )

/*--------------------------------------------------------------------------*/
/*------------------------ CLASS IndirectIterator --------------------------*/
/*--------------------------------------------------------------------------*/

/// the random-access iterator `I` on pointers read through them, `*it`
/// being `**base`; the items are constant
template< std::random_access_iterator I >
class IndirectIterator
{
 public:
 /// random access
 using iterator_category = std::random_access_iterator_tag;
 /// the items, those pointed to
 using value_type = std::remove_cvref_t< decltype( **std::declval< I >() ) >;
 /// the distances, those of `I`
 using difference_type = std::iter_difference_t< I >;
 using reference = const value_type &;  ///< a constant reference to an item
 using pointer = const value_type *;    ///< a constant pointer to an item

 /// an iterator on nothing
 IndirectIterator( void ) = default;

 /// on the item pointed to by `*i`
 explicit IndirectIterator( I i ) : f_i( i ) { }

 /// the item pointed to
 reference operator*( void ) const { return( **f_i ); }

 /// the address of the item pointed to
 pointer operator->( void ) const { return( &**f_i ); }

 /// the item pointed to \f$ k \f$ places on
 reference operator[]( difference_type k ) const { return( *f_i[ k ] ); }

 /// to the next pointer
 IndirectIterator & operator++( void ) {
  ++f_i;
  return( *this );
  }

 /// to the previous pointer
 IndirectIterator & operator--( void ) {
  --f_i;
  return( *this );
  }

 /// to the next pointer, returning the iterator before the step
 IndirectIterator operator++( int ) {
  auto t = *this;
  ++f_i;
  return( t );
  }

 /// to the previous pointer, returning the iterator before the step
 IndirectIterator operator--( int ) {
  auto t = *this;
  --f_i;
  return( t );
  }

 /// \f$ k \f$ pointers on
 IndirectIterator & operator+=( difference_type k ) {
  f_i += k;
  return( *this );
  }

 /// \f$ k \f$ pointers back
 IndirectIterator & operator-=( difference_type k ) {
  f_i -= k;
  return( *this );
  }

 /// the iterator \f$ k \f$ items after \f$ a \f$
 friend IndirectIterator operator+( IndirectIterator a , difference_type k ) {
  return( a += k );
  }
 /// the iterator \f$ k \f$ items after \f$ a \f$
 friend IndirectIterator operator+( difference_type k , IndirectIterator a ) {
  return( a += k );
  }
 /// the iterator \f$ k \f$ items before \f$ a \f$
 friend IndirectIterator operator-( IndirectIterator a , difference_type k ) {
  return( a -= k );
  }
 /// the number of items from \f$ b \f$ to \f$ a \f$
 friend difference_type operator-( const IndirectIterator & a ,
				   const IndirectIterator & b ) {
  return( a.f_i - b.f_i );
  }

 /// equal on the same pointer
 bool operator==( const IndirectIterator & o ) const = default;

 /// the order of the iterators on the pointers
 auto operator<=>( const IndirectIterator & o ) const = default;

 /// the iterator on the pointers
 [[nodiscard]] I base( void ) const { return( f_i ); }

 private:
 I f_i{};

 };  // end( class IndirectIterator )

/*--------------------------------------------------------------------------*/
/*---------------------------- CLASS PairRef -------------------------------*/
/*--------------------------------------------------------------------------*/

namespace detail
{

/// a pair \f$ ( a , b ) \f$ whose value type is \f$ ( V_A , V_B ) \f$, the
/// `PairRef` that the standard library cannot take as the pair itself
template< class A , class B , class VA , class VB >
class PairProxy : public std::pair< A , B >
{
 public:
 /// the pair of the copies, the value type of the iterators
 using value_type = std::pair< VA , VB >;

 using std::pair< A , B >::pair;  ///< the constructors of the pair

 /// the pair of the copies, also where the pair does not convert by
 /// itself (a `std::string_view` to a `std::string`)
 [[nodiscard]] operator value_type( void ) const {
  return( value_type( VA( this->first ) , VB( this->second ) ) );
  }

 };  // end( class PairProxy )

/// whether \f$ ( V_A , V_B ) \f$ are \f$ ( A , B ) \f$ without references and
/// qualifiers, and the standard library declares the common reference of
/// the two pairs (C++23)
template< class A , class B , class VA , class VB >
inline constexpr bool plainPair =
#if defined( __cpp_lib_ranges_zip )
  std::is_same_v< VA , std::remove_cvref_t< A > > &&
  std::is_same_v< VB , std::remove_cvref_t< B > >;
#else
  false;
#endif

}  // end( namespace detail )

/// the pair \f$ ( a , b ) \f$ that an iterator reads by value, in general
/// two references into the container, whose value type is the pair of the
/// copies \f$ ( V_A , V_B ) \f$, what `std::ranges::range_value_t` gives:
/// the `std::pair` itself where the standard library declares the common
/// reference of the two pairs (C++23, with \f$ V_A \f$ and \f$ V_B \f$ the
/// types of \f$ a \f$ and \f$ b \f$), a class derived from it that declares
/// it otherwise
template< class A , class B , class VA = std::remove_cvref_t< A > ,
	  class VB = std::remove_cvref_t< B > >
using PairRef =
  std::conditional_t< detail::plainPair< A , B , VA , VB > ,
		      std::pair< A , B > ,
		      detail::PairProxy< A , B , VA , VB > >;

namespace detail
{

/// the value type of the items that an iterator reads as `R`: the pair of
/// the copies for a `PairRef`, `R` without references and qualifiers
/// otherwise
template< class R >
struct ItemValue
{
 using type = std::remove_cvref_t< R >;  ///< the value type
 };

template< class A , class B , class VA , class VB >
struct ItemValue< PairProxy< A , B , VA , VB > >
{
 using type = std::pair< VA , VB >;  ///< the pair of the copies
 };

#if defined( __cpp_lib_ranges_zip )
template< class A , class B >
struct ItemValue< std::pair< A , B > >
{
 /// the pair of the copies
 using type = std::pair< std::remove_cvref_t< A > , std::remove_cvref_t< B > >;
 };
#endif

}  // end( namespace detail )

/*--------------------------------------------------------------------------*/
/*-------------------------- CLASS SlotIterator ----------------------------*/
/*--------------------------------------------------------------------------*/

/// a bidirectional iterator on the occupied places of the table `O`, by the
/// policy `P` with the static functions `size( o )`, `occupied( o , i )` and
/// `read( o , i )`; the items are constant
template< class O , class P >
class SlotIterator
{
 public:
 /// what `P::read()` gives
 using reference = decltype( P::read( std::declval< const O & >() , 0 ) );
 /// the items, the pair of the copies for a `PairRef`
 using value_type = typename detail::ItemValue< reference >::type;
 using difference_type = std::ptrdiff_t;  ///< the distances
 /// bidirectional for the concepts of C++20
 using iterator_concept = std::bidirectional_iterator_tag;
 /// bidirectional for the older algorithms if `P::read()` gives a
 /// reference, input otherwise
 using iterator_category =
   std::conditional_t< std::is_reference_v< reference > ,
		       std::bidirectional_iterator_tag ,
		       std::input_iterator_tag >;

 /// an iterator on no table
 SlotIterator( void ) = default;

 /// on the first occupied place from \f$ i \f$, or at the end
 SlotIterator( const O * o , std::size_t i ) : f_o( o ) ,
   f_i( i ) { forward(); }

 /// the item of the place, read by `P::read()`
 reference operator*( void ) const { return( P::read( *f_o , f_i ) ); }

 /// to the next occupied place, or to the end \f$ m \f$
 ///
 /// In pseudocode (beyond the book), \f$ i \f$ the place and \f$ m \f$ the
 /// size of the table; a whole visit examines each place once:
 /// \f[
 /// \class{pseudocode}{\begin{array}{r@{\quad}l}
 /// 1 & \textbf{procedure}\ \mathrm{next}() \cr
 /// 2 & \quad i \gets i + 1 \cr
 /// 3 & \quad \textbf{while}\ i < m\ \textbf{and not}\ \mathrm{occupied}( i
 ///     )\ \textbf{do}\ i \gets i + 1
 /// \end{array}}
 /// \f]
 SlotIterator & operator++( void ) {
  ++f_i;
  forward();
  return( *this );
  }

 /// to the previous occupied place
 ///
 /// In pseudocode (beyond the book), the step of `operator++()` backwards:
 /// \f[
 /// \class{pseudocode}{\begin{array}{r@{\quad}l}
 /// 1 & \textbf{procedure}\ \mathrm{prev}() \cr
 /// 2 & \quad \textbf{repeat}\ i \gets i - 1\ \textbf{until}
 ///     \ \mathrm{occupied}( i )
 /// \end{array}}
 /// \f]
 /// \pre an occupied place precedes the current one
 SlotIterator & operator--( void ) {
  do
   --f_i;
  while( ! P::occupied( *f_o , f_i ) );
  return( *this );
  }

 /// to the next occupied place, returning the iterator before the step
 SlotIterator operator++( int ) {
  auto t = *this;
  ++*this;
  return( t );
  }

 /// to the previous occupied place, returning the iterator before the step
 SlotIterator operator--( int ) {
  auto t = *this;
  --*this;
  return( t );
  }

 /// equal on the same place
 bool operator==( const SlotIterator & o ) const { return( f_i == o.f_i ); }

 /// the place
 [[nodiscard]] std::size_t place( void ) const { return( f_i ); }

 private:
 void forward( void ) {
  const std::size_t m = P::size( *f_o );
  while( ( f_i < m ) && ! P::occupied( *f_o , f_i ) )
   ++f_i;
  }

 const O * f_o = nullptr;
 std::size_t f_i = 0;

 };  // end( class SlotIterator )

/*--------------------------------------------------------------------------*/
/*--------------------------- CLASS KeyIterator ----------------------------*/
/*--------------------------------------------------------------------------*/

/// the member `first` of what the iterator `I` reads, with the category of
/// `I` up to bidirectional; the key by reference if `first` is an lvalue
/// (`I` reads a reference, or a pair of references), and by value if `I`
/// reads a temporary that holds it, which a reference would outlive (since
/// 0.2.0)
template< std::forward_iterator I >
class KeyIterator
{
 /// the member `first` of what `I` reads
 using First = decltype( ( ( *std::declval< I >() ).first ) );

 public:
 using value_type = std::remove_cvref_t< First >;  ///< the keys
 /// a constant reference to a key, or the key if `I` reads a temporary
 using reference = std::conditional_t< std::is_lvalue_reference_v< First > ,
				       const value_type & , value_type >;
 /// the distances, those of `I`
 using difference_type = std::iter_difference_t< I >;
 /// bidirectional if `I` is, forward otherwise
 using iterator_concept = std::conditional_t< std::bidirectional_iterator< I > ,
					      std::bidirectional_iterator_tag ,
					      std::forward_iterator_tag >;
 /// as `iterator_concept` for the older algorithms, input if the key is
 /// read by value
 using iterator_category =
   std::conditional_t< std::is_reference_v< reference > , iterator_concept ,
		       std::input_iterator_tag >;

 /// an iterator on nothing
 KeyIterator( void ) = default;

 /// on the key of what `i` reads
 explicit KeyIterator( I i ) : f_i( i ) { }

 /// the key
 reference operator*( void ) const { return( ( *f_i ).first ); }

 /// the address of the key, if it is read by reference
 const value_type * operator->( void ) const
  requires( std::is_reference_v< reference > )
 {
  return( &**this );
  }

 /// to the next key
 KeyIterator & operator++( void ) {
  ++f_i;
  return( *this );
  }

 /// to the next key, returning the iterator before the step
 KeyIterator operator++( int ) {
  auto t = *this;
  ++f_i;
  return( t );
  }

 /// to the previous key
 KeyIterator & operator--( void )
  requires std::bidirectional_iterator< I >
 {
  --f_i;
  return( *this );
  }

 /// to the previous key, returning the iterator before the step
 KeyIterator operator--( int )
  requires std::bidirectional_iterator< I >
 {
  auto t = *this;
  --f_i;
  return( t );
  }

 /// equal when the iterators on the pairs are
 bool operator==( const KeyIterator & o ) const = default;

 private:
 I f_i{};

 };  // end( class KeyIterator )

/*--------------------------------------------------------------------------*/
/*-------------------------- CLASS PathIterator ----------------------------*/
/*--------------------------------------------------------------------------*/

/// a bidirectional iterator on the nodes of a binary tree of the owner `O`
/// in symmetric order, by the policy `P` with the static functions
/// `root( o )`, `left( n )`, `right( n )` (nil for no child) and
/// `read( n )`; the items are constant, and the end is the empty path
template< class O , class P >
class PathIterator
{
 using N =
   std::remove_pointer_t< decltype( P::root( std::declval< const O & >() ) ) >;

 public:
 /// what `P::read()` gives
 using reference = decltype( P::read( std::declval< N * >() ) );
 /// the items, the pair of the copies for a `PairRef`
 using value_type = typename detail::ItemValue< reference >::type;
 using difference_type = std::ptrdiff_t;  ///< the distances
 /// bidirectional for the concepts of C++20
 using iterator_concept = std::bidirectional_iterator_tag;
 /// bidirectional for the older algorithms if `P::read()` gives a
 /// reference, input otherwise
 using iterator_category =
   std::conditional_t< std::is_reference_v< reference > ,
		       std::bidirectional_iterator_tag ,
		       std::input_iterator_tag >;

 /// the end of no tree
 PathIterator( void ) = default;

 /// on the first node of the tree of `o` if `first`, at the end otherwise
 PathIterator( const O * o , bool first ) : f_o( o ) {
  if( first )
   descend( P::root( *f_o ) , true );
  }

 /// the item of the current node, read by `P::read()`
 reference operator*( void ) const { return( P::read( f_path.back() ) ); }

 /// to the next node in symmetric order, \f$ O( 1 ) \f$ amortized over a
 /// whole visit and \f$ O( h ) \f$ at most
 ///
 /// In pseudocode (beyond the book), \f$ \pi \f$ the path from the root to
 /// the current node, which is its last node: the leftmost node of the right
 /// subtree if there is one, else the lowest ancestor reached from a left
 /// child:
 /// \f[
 /// \class{pseudocode}{\begin{array}{r@{\quad}l}
 /// 1 & \textbf{procedure}\ \mathrm{next}() \cr
 /// 2 & \quad x \gets \text{the last node of } \pi \cr
 /// 3 & \quad \textbf{if}\ x.\mathit{right} \ne \textbf{nil}\ \textbf{then}
 ///     \cr
 /// 4 & \qquad y \gets x.\mathit{right} \cr
 /// 5 & \qquad \textbf{while}\ y \ne \textbf{nil}\ \textbf{do}\ \text{append }
 ///     y \text{ to } \pi;\ y \gets y.\mathit{left} \cr
 /// 6 & \quad \textbf{else} \cr
 /// 7 & \qquad \textbf{repeat} \cr
 /// 8 & \qquad\quad y \gets \text{the last node of } \pi;
 ///     \ \text{remove it from } \pi \cr
 /// 9 & \qquad \textbf{until}\ \pi \text{ is empty }\ \textbf{or}
 ///     \ y \ne ( \text{the last node of } \pi ).\mathit{right}
 /// \end{array}}
 /// \f]
 /// \pre not at the end
 PathIterator & operator++( void ) {
  step( true );
  return( *this );
  }

 /// to the previous node in symmetric order, from the end to the last node
 ///
 /// In pseudocode (beyond the book), `operator++()` with left and right
 /// swapped, the end going to the rightmost node:
 /// \f[
 /// \class{pseudocode}{\begin{array}{r@{\quad}l}
 /// 1 & \textbf{procedure}\ \mathrm{prev}() \cr
 /// 2 & \quad \textbf{if}\ \pi \text{ is empty }\ \textbf{then}
 ///     \ \text{append to } \pi \text{ the rightmost path from the root} \cr
 /// 3 & \quad \textbf{else}\ \mathrm{next}() \text{ with left and right }
 ///     \text{swapped}
 /// \end{array}}
 /// \f]
 /// \pre not on the first node
 PathIterator & operator--( void ) {
  if( f_path.empty() )
   descend( P::root( *f_o ) , false );
  else
   step( false );
  return( *this );
  }

 /// to the next node, returning the iterator before the step, a copy of
 /// the path in \f$ O( h ) \f$ time besides the step
 PathIterator operator++( int ) {
  auto t = *this;
  ++*this;
  return( t );
  }

 /// to the previous node, returning the iterator before the step, a copy
 /// of the path in \f$ O( h ) \f$ time besides the step
 PathIterator operator--( int ) {
  auto t = *this;
  --*this;
  return( t );
  }

 /// equal on the same node, or both at the end
 bool operator==( const PathIterator & o ) const {
  return( f_path.empty() ? o.f_path.empty()
			  : ( ! o.f_path.empty() &&
			      ( f_path.back() == o.f_path.back() ) ) );
  }

 private:
 static N * child( N * n , bool right ) {
  return( right ? P::right( n ) : P::left( n ) );
  }

 /// from `n` down to its first node (or last, if not `first`)
 void descend( N * n , bool first ) {
  for( ; n ; n = child( n , ! first ) )
   f_path.push_back( n );
  }

 /// to the next node (or the previous one, if not `forward`)
 void step( bool forward ) {
  if( N * c = child( f_path.back() , forward ) ) {
   descend( c , forward );
   return;
   }
  N * from;  // up while coming from the
  do {       // side we move toward
   from = f_path.back();
   f_path.pop_back();
   } while( ! f_path.empty() && ( child( f_path.back() , forward ) == from ) );
  }

 const O * f_o = nullptr;
 std::vector< N * > f_path;  ///< from the root to the current node

 };  // end( class PathIterator )

/*--------------------------------------------------------------------------*/
/*-------------------------- CLASS WalkIterator ----------------------------*/
/*--------------------------------------------------------------------------*/

/// a forward iterator on the nodes `H` (pointers or indices) of the owner
/// `O`, from a first node, by the policy `P` with `next( o , n , root )` and
/// the constant `none`, the end, `o` being a pointer to the owner; `*it` is
/// the node
template< class O , class H , class P >
class WalkIterator
{
 public:
 using value_type = H;                    ///< the nodes
 using reference = H;                     ///< a node, by value
 using difference_type = std::ptrdiff_t;  ///< the distances
 /// forward for the concepts of C++20
 using iterator_concept = std::forward_iterator_tag;
 /// input for the older algorithms, since `*it` is a value
 using iterator_category = std::input_iterator_tag;

 /// the end
 WalkIterator( void ) = default;

 /// on the node `n` of the walk below `root` of the owner `o`
 WalkIterator( const O * o , H n , H root )
     : f_o( o ) , f_n( n ) , f_root( root ) { }

 /// the node
 reference operator*( void ) const { return( f_n ); }

 /// to the next node of the walk, `P::next( o , n , root )`
 WalkIterator & operator++( void ) {
  f_n = P::next( f_o , f_n , f_root );
  return( *this );
  }

 /// to the next node, returning the iterator before the step
 WalkIterator operator++( int ) {
  auto t = *this;
  ++*this;
  return( t );
  }

 /// equal on the same node
 bool operator==( const WalkIterator & o ) const { return( f_n == o.f_n ); }

 private:
 const O * f_o = nullptr;
 H f_n = P::none;
 H f_root = P::none;

 };  // end( class WalkIterator )

/*--------------------------------------------------------------------------*/

}  // end( namespace ADS )

/*--------------------------------------------------------------------------*/
/*------------------------ PairRef IN THE STANDARD -------------------------*/
/*--------------------------------------------------------------------------*/

/// \cond
/// the common reference of a `PairRef` of class type and of its value type,
/// the `PairRef`, which the standard library does not find by itself
template< class A , class B , class VA , class VB ,
	  template< class > class TQ ,
	  template< class > class UQ >
struct std::basic_common_reference< ADS::detail::PairProxy< A , B , VA , VB > ,
				    std::pair< VA , VB > , TQ , UQ >
{
 using type = ADS::detail::PairProxy< A , B , VA , VB >;  ///< the `PairRef`
 };

/// the common reference of the value type of a `PairRef` and of it
template< class A , class B , class VA , class VB ,
	  template< class > class TQ ,
	  template< class > class UQ >
struct std::basic_common_reference<
  std::pair< VA , VB > , ADS::detail::PairProxy< A , B , VA , VB > , TQ , UQ >
{
 using type = ADS::detail::PairProxy< A , B , VA , VB >;  ///< the `PairRef`
 };

/// a `PairRef` of class type has two elements, as its pair
template< class A , class B , class VA , class VB >
struct std::tuple_size< ADS::detail::PairProxy< A , B , VA , VB > >
    : std::integral_constant< std::size_t , 2 >
{ };

/// the elements of a `PairRef`, those of its pair
template< std::size_t I , class A , class B , class VA , class VB >
struct std::tuple_element< I , ADS::detail::PairProxy< A , B , VA , VB > >
    : std::tuple_element< I , std::pair< A , B > >
{ };

#if defined( __cpp_lib_format_ranges )
/// a `PairRef` formatted as its pair
template< class A , class B , class VA , class VB , class C >
struct std::formatter< ADS::detail::PairProxy< A , B , VA , VB > , C >
    : std::formatter< std::pair< A , B > , C >
{ };
#endif
/// \endcond

/*--------------------------------------------------------------------------*/

#endif /* Iterators.h included */

/*--------------------------------------------------------------------------*/
/*-------------------------- End File Iterators.h --------------------------*/
/*--------------------------------------------------------------------------*/
