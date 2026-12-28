/*--------------------------------------------------------------------------*/
/*------------------------- File IndexedHeapPair.h -------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * A priority queue of the integers \f$ [ 0 , n ) \f$ by a key of selection
 * that also knows the least of a second key, the bound, among the ids it
 * holds, beyond the book: two heaps of `IndexedDaryHeap` [see
 * `IndexedDaryHeap.h`] on the same ids, one by the keys and one by the
 * bounds, so that `top()` is the id of least key and `minBound()` the least
 * bound in \f$ O( 1 ) \f$, and every change, `pop()` included, is made on
 * both heaps by the places of the id, in \f$ O( D \log_D s ) \f$. It is the
 * frontier of the searches that choose a node by one value and must know
 * the least of another one over the whole frontier: the bounded
 * suboptimal searches, which expand by a key of their own (the distance
 * to the goal, or an inflated cost) and need the least lower bound
 * \f$ f_{\mathrm{min}} \f$ to stop or to certify a factor of
 * suboptimality (the focal search of Pearl and Kim, the explicit
 * estimation search of Thayer and Ruml), and the branch and bound by best
 * estimate, which selects by the estimate of a node and prunes and stops
 * by the least bound of the open nodes.
 *
 * The alternative is a heap by the bounds with lazy deletion, in which the
 * ids popped by the key stay until they reach its top: it saves the
 * second walk of `pop()`, but `minBound()` must skip the stale ones and
 * an id pushed again needs a stamp to tell its copies apart, while here
 * the bound of an id is always the one it has, and `erase()` and
 * `update()` take an id out or change it anywhere in both orders (see
 * \ref theory_priority_heaps).
 *
 * The contracts [see `Contract.h`]: the ids are in \f$ [ 0 , n ) \f$,
 * `push()` needs an id not in the queue, `update()`, `erase()`, `key()` and
 * `bound()` one in it, `top()`, `topKey()`, `minBound()`, `minBoundId()`
 * and `pop()` a queue that is not empty; the invariant is that of the two
 * heaps, with the same ids in both. The operations are defined in
 * `IndexedHeapPair.tpp`.
 *
 * When the key of selection is the bound (a best-first search, or a
 * branch and bound by the least bound), `IndexedHeapPair< K , KeyIsBound >`
 * keeps one heap (since 0.2.0): `bound()` and `minBound()` read the keys,
 * `push( id , k )` and `update( id , k )` take the key alone, and an id
 * costs half the memory and half the moves of the two heaps. `grow( n )`
 * raises the range of the ids to \f$ [ 0 , n ) \f$ and keeps the ids in
 * the queue where they are, in \f$ O( 1 ) \f$ amortized time per new id
 * [see `IndexedDaryHeap::grow()`], so that a frontier whose ids appear one
 * by one never pushes its ids again into a larger queue.
 *
 * `SlotHeapPair< T , K , Bd >` (since 0.2.0) is the frontier with its
 * items: the items in the slots of a `SegmentedVector` [see
 * `SegmentedVector.h`], whose handles are the ids of the queue, so that
 * `emplace( k , b , args... )` builds the item in the slot of the last
 * one removed (or in a new slot, growing the queue with it) and `pop()`
 * moves out the item of least key and frees its slot. The ids are those
 * of the live items plus the tombstones, so that the vectors of the
 * places of the two heaps never exceed the largest number of items held
 * at once, and a growth copies neither an item nor a place: the slots
 * never move, and the heaps keep their order.
 *
 * The guarantees when a copy or an allocation throws (since 0.2.0):
 * `push()` and `update()` give the strong guarantee, the key put back if
 * the bound cannot take it, since the two heaps copy an item before they
 * change and move it after; a comparison that throws may leave a heap out
 * of order.
 *
 * \see J. Pearl, J. H. Kim, Studies in semi-admissible heuristics, IEEE
 *      Transactions on Pattern Analysis and Machine Intelligence 4(4),
 *      392-399, 1982, doi:10.1109/TPAMI.1982.4767270
 * \see J. T. Thayer, W. Ruml, Bounded suboptimal search: a direct approach
 *      using inadmissible estimates, Proceedings of the 22nd International
 *      Joint Conference on Artificial Intelligence (IJCAI), 674-679, 2011,
 *      doi:10.5591/978-1-57735-516-8/IJCAI11-119
 * \see D. B. Johnson, Priority queues with update and finding minimum
 *      spanning trees, Information Processing Letters 4(3), 53-57, 1975,
 *      doi:10.1016/0020-0190(75)90001-0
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

#ifndef __ADS_IndexedHeapPair
 #define __ADS_IndexedHeapPair
/* self-identification: #endif constant */

/*--------------------------------------------------------------------------*/
/*------------------------------ INCLUDES ----------------------------------*/
/*--------------------------------------------------------------------------*/

#include "ADS/Contract.h"
#include "ADS/Portable.h"
#include "ADS/priority/IndexedDaryHeap.h"
#include "ADS/sequence/SegmentedVector.h"

#include <concepts>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory>
#include <type_traits>
#include <utility>

/*--------------------------------------------------------------------------*/
/*--------------------------- NAMESPACE ------------------------------------*/
/*--------------------------------------------------------------------------*/

namespace ADS
{

/*--------------------------------------------------------------------------*/
/*---------------------------- STRUCT KeyIsBound ---------------------------*/
/*--------------------------------------------------------------------------*/

/// the bound of an `IndexedHeapPair` that is its key: one heap, by the keys
/// (since 0.2.0)
struct KeyIsBound
{ };

namespace detail
{

/// the heap by the bounds of an `IndexedHeapPair< K , KeyIsBound >`: none
struct NoBoundHeap
{
 /// nothing, for \f$ n \f$ ids
 explicit NoBoundHeap( int ) { }
 };

}  // end( namespace detail )

/*--------------------------------------------------------------------------*/
/*------------------------- CLASS IndexedHeapPair --------------------------*/
/*--------------------------------------------------------------------------*/

/// the ids \f$ [ 0 , n ) \f$ by a key, the least on top, with the least of
/// their bounds; the shift policy `Sh` [see `KeyShift.h`] goes to both
/// heaps; with `Bd` = `KeyIsBound`, one heap whose keys are the bounds
template< class K , class Bd = K , unsigned D = 4 , class Sh = NoShift >
class IndexedHeapPair
{

/*--------------------------------------------------------------------------*/
 public:
 /// whether the bound is the key, one heap (since 0.2.0)
 static constexpr bool single = std::same_as< Bd , KeyIsBound >;

 using Key = K;  ///< the type of the keys of selection
 /// the type of the bounds, the keys if `single`
 using Bound = std::conditional_t< single , K , Bd >;

 /// the heap by the keys
 using KeyHeap = IndexedDaryHeap< K , D , NoObservers , std::allocator< K > ,
				  Sh >;
 /// the heap by the bounds, that by the keys if `single`
 using BoundHeap =
   IndexedDaryHeap< Bound , D , NoObservers , std::allocator< Bound > , Sh >;

 /// whether the keys and the bounds can be shifted [see `shiftKeys()`]
 static constexpr bool shifts = KeyHeap::shifts;

 /// the empty queue of the ids \f$ [ 0 , n ) \f$
 /// \pre \f$ n \ge 0 \f$
 explicit IndexedHeapPair( int n = 0 ) : f_key( n ) , f_bound( n ) { }

 /// the empty queue of the ids \f$ [ 0 , n ) \f$, the room kept
 /// \pre \f$ n \ge 0 \f$
 void reset( int n ) {
  f_key.reset( n );
  if constexpr( ! single )
   f_bound.reset( n );
  }

 /// the ids raised to \f$ [ 0 , n ) \f$, the new ones not in the queue
 /// and the ids in it kept in their places, in \f$ O( 1 ) \f$ amortized
 /// time per new id (since 0.2.0) [see `IndexedDaryHeap::grow()`]
 /// \pre \f$ n \ge \f$ `ids()`
 ADS_LEVEL_TAG void grow( int n ) {
  ADS_PRE( n >= ids() );
  if constexpr( ! single )  // first, so that a throw leaves ids() as it was
   f_bound.grow( n );
  f_key.grow( n );
  }

 /// the number of ids, \f$ n \f$
 [[nodiscard]] int ids( void ) const { return( f_key.ids() ); }

 /// whether the queue has no id
 [[nodiscard]] bool empty( void ) const { return( f_key.empty() ); }

 /// the number of ids in the queue, \f$ s \f$
 [[nodiscard]] std::size_t size( void ) const { return( f_key.size() ); }

 /// whether the id is in the queue
 /// \pre \f$ \mathit{id} \in [ 0 , n ) \f$
 [[nodiscard]] bool contains( int id ) const {
  return( f_key.contains( id ) );
  }

 /// the key of an id in the queue
 /// \pre the id is in the queue
 [[nodiscard]] typename KeyHeap::KeyRead key( int id ) const {
  return( f_key.key( id ) );
  }

 /// the bound of an id in the queue
 /// \pre the id is in the queue
 [[nodiscard]] typename BoundHeap::KeyRead bound( int id ) const {
  if constexpr( single )
   return( f_key.key( id ) );
  else
   return( f_bound.key( id ) );
  }

 /// inserts the id with the key \f$ k \f$ and the bound \f$ b \f$, in
 /// \f$ O( \log_D s ) \f$ time, amortized over the growth of the vectors
 ///
 /// In pseudocode (beyond the book), \f$ H_K \f$ and \f$ H_B \f$ the heaps
 /// by the keys and by the bounds:
 /// \f[
 /// \class{pseudocode}{\begin{array}{r@{\quad}l}
 /// 1 & \textbf{procedure}\ \mathrm{push}( \mathit{id} , k , b ) \cr
 /// 2 & \quad H_K.\mathrm{push}( \mathit{id} , k );
 ///     \ H_B.\mathrm{push}( \mathit{id} , b )
 /// \end{array}}
 /// \f]
 /// \pre \f$ \mathit{id} \in [ 0 , n ) \f$, not in the queue
 ADS_LEVEL_TAG void push( int id , const K & k , const Bd & b )
  requires( ! single );

 /// inserts the id with the key \f$ k \f$, its bound, in
 /// \f$ O( \log_D s ) \f$ time, amortized over the growth of the vectors
 /// (since 0.2.0)
 /// \pre \f$ \mathit{id} \in [ 0 , n ) \f$, not in the queue
 void push( int id , const K & k )
  requires single
 {
  f_key.push( id , k );
  }

 /// sets the key of the id to \f$ k \f$ and its bound to \f$ b \f$, each
 /// heap moving the id up or down, in \f$ O( D \log_D s ) \f$ time
 ///
 /// In pseudocode (beyond the book):
 /// \f[
 /// \class{pseudocode}{\begin{array}{r@{\quad}l}
 /// 1 & \textbf{procedure}\ \mathrm{update}( \mathit{id} , k , b ) \cr
 /// 2 & \quad H_K.\mathrm{update}( \mathit{id} , k );
 ///     \ H_B.\mathrm{update}( \mathit{id} , b )
 /// \end{array}}
 /// \f]
 /// \pre the id is in the queue
 ADS_LEVEL_TAG void update( int id , const K & k , const Bd & b )
  requires( ! single );

 /// sets the key of the id, its bound, to \f$ k \f$, in
 /// \f$ O( D \log_D s ) \f$ time (since 0.2.0)
 /// \pre the id is in the queue
 void update( int id , const K & k )
  requires single
 {
  f_key.update( id , k );
  }

 /// removes the id from the queue, in \f$ O( D \log_D s ) \f$ time
 ///
 /// In pseudocode (beyond the book):
 /// \f[
 /// \class{pseudocode}{\begin{array}{r@{\quad}l}
 /// 1 & \textbf{procedure}\ \mathrm{erase}( \mathit{id} ) \cr
 /// 2 & \quad H_K.\mathrm{erase}( \mathit{id} );
 ///     \ H_B.\mathrm{erase}( \mathit{id} )
 /// \end{array}}
 /// \f]
 /// \pre the id is in the queue
 ADS_LEVEL_TAG void erase( int id );

 /// the id of least key
 /// \pre the queue is not empty
 [[nodiscard]] int top( void ) const { return( f_key.top().id ); }

 /// the least key, that of `top()`
 /// \pre the queue is not empty
 [[nodiscard]] typename KeyHeap::KeyRead topKey( void ) const {
  return( f_key.top().key );
  }

 /// the least bound of the ids in the queue
 /// \pre the queue is not empty
 [[nodiscard]] typename BoundHeap::KeyRead minBound( void ) const {
  if constexpr( single )
   return( f_key.top().key );
  else
   return( f_bound.top().key );
  }

 /// an id of least bound
 /// \pre the queue is not empty
 [[nodiscard]] int minBoundId( void ) const {
  if constexpr( single )
   return( f_key.top().id );
  else
   return( f_bound.top().id );
  }

 /// removes the id of least key and returns it, in
 /// \f$ O( D \log_D s ) \f$ time
 ///
 /// In pseudocode (beyond the book):
 /// \f[
 /// \class{pseudocode}{\begin{array}{r@{\quad}l}
 /// 1 & \textbf{function}\ \mathrm{pop}() \cr
 /// 2 & \quad \mathit{id} \gets H_K.\mathrm{pop}().\mathit{id};
 ///     \ H_B.\mathrm{erase}( \mathit{id} ) \cr
 /// 3 & \quad \textbf{return}\ \mathit{id}
 /// \end{array}}
 /// \f]
 /// \pre the queue is not empty
 ADS_LEVEL_TAG int pop( void );

 /// removes the id of least bound and returns it, as `pop()` by the other
 /// heap
 ///
 /// In pseudocode (beyond the book):
 /// \f[
 /// \class{pseudocode}{\begin{array}{r@{\quad}l}
 /// 1 & \textbf{function}\ \mathrm{popMinBound}() \cr
 /// 2 & \quad \mathit{id} \gets H_B.\mathrm{pop}().\mathit{id};
 ///     \ H_K.\mathrm{erase}( \mathit{id} );\ \textbf{return}
 ///     \ \mathit{id}
 /// \end{array}}
 /// \f]
 /// \pre the queue is not empty
 ADS_LEVEL_TAG int popMinBound( void );

 /// the calls `f( id )` on the ids of the \f$ k \f$ least keys (all of them
 /// if fewer), in nondecreasing order of the keys, read only: their keys
 /// and bounds by `key( id )` and `bound( id )`; a call that returns false
 /// stops the visit after it; the number of the calls, in
 /// \f$ O( k D \log( k D ) ) \f$ time [see `IndexedDaryHeap::forEachUpTo()`],
 /// so that a selection among the first ids of `pop()` (e.g., by the
 /// locality of their nodes) looks at them in place and `erase()`s the one
 /// it takes
 template< class F >
 std::size_t forEachUpTo( std::size_t k , F && f ) const {
  using Entry = typename KeyHeap::Entry;
  return( f_key.forEachUpTo( k , [ & ]( const Entry & e ) {
   if constexpr( std::is_void_v< std::invoke_result_t< F & , int > > ) {
    f( e.id );
    return( true );
    }
   else
    return( bool( f( e.id ) ) );
   } ) );
  }

 /// removes all the ids, in \f$ O( s ) \f$ time
 void clear( void ) {
  f_key.clear();
  if constexpr( ! single )
   f_bound.clear();
  }

 /// every key of selection moved by \f$ \delta \f$ in \f$ O( 1 ) \f$
 /// [see `IndexedDaryHeap::shift_all()`], the bounds as they were (a
 /// correction of the keys alone), or with them if `single`
 void shiftKeys( const typename KeyHeap::Offset & delta )
  requires shifts
 {
  f_key.shift_all( delta );
  }

 /// every bound moved by \f$ \delta \f$ in \f$ O( 1 ) \f$, the keys as
 /// they were (a constant correction of the bounds, when the key is not
 /// the bound)
 void shiftBounds( const typename BoundHeap::Offset & delta )
  requires( shifts && ! single )
 {
  f_bound.shift_all( delta );
  }

 /// every key and every bound moved by \f$ \delta \f$ in \f$ O( 1 ) \f$
 /// (a search whose key is its bound, e.g., the best first), as
 /// `shiftable_keys` asks
 void shift_all( const typename KeyHeap::Offset & delta )
  requires( shifts && ( single || std::same_as< K , Bd > ))
 {
  f_key.shift_all( delta );
  if constexpr( ! single )
   f_bound.shift_all( delta );
  }

 /// removes the ids for which \f$ \mathit{pred}( \mathit{id} , k , b
 /// ) \f$ holds, \f$ k \f$ and \f$ b \f$ their key and their bound as
 /// `key()` and `bound()` give them, and returns their number, in
 /// \f$ O( s ) \f$ time: `drop_if()` of the heap by the keys, and then that
 /// of the heap by the bounds on the ids that the first removed (the
 /// capability `filterable`)
 /// \pre \f$ \mathit{pred} \f$ does not throw
 template< class Pr >
 std::size_t drop_if( Pr pred ) {
  const std::size_t r =
    f_key.drop_if( [ & ]( const typename KeyHeap::Entry & e ) {
     if constexpr( single )  // the key read from the entry
      return( bool( pred( e.id , e.key , e.key ) ) );
     else
      return( bool( pred( e.id , e.key , f_bound.key( e.id ) ) ) );
     } );
  if constexpr( ! single )
   if( r > 0 )
    f_bound.drop_if( [ & ]( const typename BoundHeap::Entry & e ) {
     return( ! f_key.contains( e.id ) );
     } );
  return( r );
  }

/*--------------------------------------------------------------------------*/
 private:
 KeyHeap f_key;  ///< the heap by the keys
 /// the heap by the bounds, none if `single`
 ADS_NO_UNIQUE_ADDRESS
 std::conditional_t< single , detail::NoBoundHeap , BoundHeap > f_bound;

 };  // end( class IndexedHeapPair )

/*--------------------------------------------------------------------------*/
/*--------------------------- CLASS SlotHeapPair ---------------------------*/
/*--------------------------------------------------------------------------*/

/// the items of type `T` by a key, the least on top, with the least of
/// their bounds: an `IndexedHeapPair< K , Bd , D , Sh >` whose ids are the
/// handles of the slots of a `SegmentedVector< T , S , A >` (since 0.2.0)
template< class T , class K , class Bd = K , unsigned D = 4 ,
	  class Sh = NoShift ,
	  unsigned S = 10 , class A = std::allocator< T > >
class SlotHeapPair
{

/*--------------------------------------------------------------------------*/
 public:
 using Queue = IndexedHeapPair< K , Bd , D , Sh >;  ///< the queue of ids
 using Slots = SegmentedVector< T , S , A >;       ///< the slots
 using Item = T;                                 ///< the items
 using Key = K;                                  ///< the keys of selection
 using Bound = typename Queue::Bound;            ///< the bounds
 using Handle = typename Slots::Handle;          ///< the handle of an item

 /// whether the bound is the key [see `KeyIsBound`]
 static constexpr bool single = Queue::single;

 /// no handle
 static constexpr Handle kNone = Slots::kNone;

 /// the empty frontier, its slots from the allocator \f$ a \f$
 explicit SlotHeapPair( const A & a = A() ) : f_slots( a ) { }

 /// the number of items, \f$ s \f$
 [[nodiscard]] std::size_t size( void ) const { return( f_q.size() ); }

 /// whether there is no item
 [[nodiscard]] bool empty( void ) const { return( f_q.empty() ); }

 /// whether \f$ h \f$ is the handle of an item in the frontier
 [[nodiscard]] bool contains( Handle h ) const {
  return( ( h < Handle( f_q.ids() ) ) && f_q.contains( int( h ) ) );
  }

 /// the item of the handle \f$ h \f$
 /// \pre \f$ h \f$ is in the frontier
 ADS_LEVEL_TAG [[nodiscard]] T & operator[]( Handle h ) {
  ADS_PRE( contains( h ) );
  return( f_slots[ h ] );
  }

 /// the item of the handle \f$ h \f$, constant
 /// \pre \f$ h \f$ is in the frontier
 ADS_LEVEL_TAG [[nodiscard]] const T & operator[]( Handle h ) const {
  ADS_PRE( contains( h ) );
  return( f_slots[ h ] );
  }

 /// the key of the item \f$ h \f$
 /// \pre \f$ h \f$ is in the frontier
 [[nodiscard]] decltype( auto ) key( Handle h ) const {
  return( f_q.key( int( h ) ) );
  }

 /// the bound of the item \f$ h \f$
 /// \pre \f$ h \f$ is in the frontier
 [[nodiscard]] decltype( auto ) bound( Handle h ) const {
  return( f_q.bound( int( h ) ) );
  }

 /// a new item built from `args` with the key \f$ k \f$ and the bound
 /// \f$ b \f$, in the slot of the last item removed or in a new one, its
 /// handle returned, in \f$ O( \log_D s ) \f$ time, amortized over the
 /// growth of the queue; if a step throws, the frontier is as it was
 /// \pre fewer than \f$ 2^{31} - 1 \f$ slots
 template< class... Args >
 Handle emplace( const K & k , const Bound & b , Args &&... args )
  requires( ! single )
 {
  return( put( [ & ]( int id ) { f_q.push( id , k , b ); } ,
		std::forward< Args >( args )... ) );
  }

 /// a new item built from `args` with the key \f$ k \f$, its bound, as the
 /// other `emplace()`
 /// \pre fewer than \f$ 2^{31} - 1 \f$ slots
 template< class... Args >
 Handle emplace( const K & k , Args &&... args )
  requires single
 {
  return( put( [ & ]( int id ) { f_q.push( id , k ); } ,
		std::forward< Args >( args )... ) );
  }

 /// sets the key of the item \f$ h \f$ to \f$ k \f$ and its bound to
 /// \f$ b \f$, in \f$ O( D \log_D s ) \f$ time
 /// \pre \f$ h \f$ is in the frontier
 void update( Handle h , const K & k , const Bound & b )
  requires( ! single )
 {
  f_q.update( int( h ) , k , b );
  }

 /// sets the key of the item \f$ h \f$, its bound, to \f$ k \f$
 /// \pre \f$ h \f$ is in the frontier
 void update( Handle h , const K & k )
  requires single
 {
  f_q.update( int( h ) , k );
  }

 /// removes the item \f$ h \f$ and frees its slot, in
 /// \f$ O( D \log_D s ) \f$ time
 /// \pre \f$ h \f$ is in the frontier
 void erase( Handle h ) {
  f_q.erase( int( h ) );
  f_slots.erase( h );
  }

 /// the handle of the item of least key
 /// \pre the frontier is not empty
 [[nodiscard]] Handle top( void ) const { return( Handle( f_q.top() ) ); }

 /// the least key
 /// \pre the frontier is not empty
 [[nodiscard]] decltype( auto ) topKey( void ) const {
  return( f_q.topKey() );
  }

 /// the least bound of the items
 /// \pre the frontier is not empty
 [[nodiscard]] decltype( auto ) minBound( void ) const {
  return( f_q.minBound() );
  }

 /// the handle of an item of least bound
 /// \pre the frontier is not empty
 [[nodiscard]] Handle minBoundId( void ) const {
  return( Handle( f_q.minBoundId() ) );
  }

 /// removes the item of least key and returns it, moved out of its slot,
 /// which is freed, in \f$ O( D \log_D s ) \f$ time
 /// \pre the frontier is not empty
 [[nodiscard]] T pop( void ) { return( take( top() ) ); }

 /// removes the item of least bound and returns it, as `pop()`
 /// \pre the frontier is not empty
 [[nodiscard]] T popMinBound( void ) { return( take( minBoundId() ) ); }

 /// the calls `f( h )` on the handles of the \f$ k \f$ items of least key
 /// (all of them if fewer), in nondecreasing order of the keys, as
 /// `IndexedHeapPair::forEachUpTo()`; the number of the calls
 template< class F >
 std::size_t forEachUpTo( std::size_t k , F && f ) const {
  return( f_q.forEachUpTo( k , [ & ]( int id ) {
   if constexpr( std::is_void_v< std::invoke_result_t< F & , Handle > > ) {
    f( Handle( id ) );
    return( true );
    }
   else
    return( bool( f( Handle( id ) ) ) );
   } ) );
  }

 /// removes the items \f$ x \f$ of handle \f$ h \f$ for which
 /// \f$ \mathit{pred}( h , x , k , b ) \f$ holds, \f$ k \f$ and \f$ b \f$
 /// their key and their bound, frees their slots and returns their number,
 /// in \f$ O( m ) \f$ time for \f$ m \f$ slots
 /// \pre \f$ \mathit{pred} \f$ does not throw
 template< class Pr >
 std::size_t drop_if( Pr pred ) {
  const std::size_t r =
    f_q.drop_if( [ & ]( int id , const auto & k , const auto & b ) {
     return( bool( pred( Handle( id ) ,
			  std::as_const( f_slots[ Handle( id ) ] ) , k ,
			  b ) ) );
     } );
  if( r > 0 )  // the items of the ids gone
   for( Handle h = f_slots.firstAlive() ; h != kNone ;
	h = f_slots.nextAlive( h + 1 ) )
    if( ! f_q.contains( int( h ) ) )
     f_slots.erase( h );
  return( r );
  }

 /// removes all the items and frees their segments, the room of the
 /// queue kept
 void clear( void ) {
  f_q.clear();
  f_slots.clear();
  }

 /// the queue of the handles, read only
 [[nodiscard]] const Queue & queue( void ) const { return( f_q ); }

 /// the slots of the items, read only
 [[nodiscard]] const Slots & slots( void ) const { return( f_slots ); }

/*--------------------------------------------------------------------------*/
 private:
 /// a new item from `args` in a slot, its id given to `push`, which
 /// inserts it in the queue grown if needed; the slot freed if a step
 /// throws
 template< class P , class... Args >
 ADS_LEVEL_TAG Handle put( P && push , Args &&... args ) {
  ADS_PRE( f_slots.slots() <
	   std::size_t( std::numeric_limits< int >::max() ) );
  const Handle h = f_slots.emplace( std::forward< Args >( args )... );
  try {
   if( int( h ) >= f_q.ids() )
    f_q.grow( int( h ) + 1 );
   push( int( h ) );
   }
  catch( ... ) {
   f_slots.erase( h );
   throw;
   }
  return( h );
  }

 /// the item \f$ h \f$ moved out, then out of the queue and its slot freed
 T take( Handle h ) {
  T x( std::move( f_slots[ h ] ) );
  f_q.erase( int( h ) );
  f_slots.erase( h );
  return( x );
  }

 Queue f_q;      ///< the queue of the handles
 Slots f_slots;  ///< the items

 };  // end( class SlotHeapPair )

/*--------------------------------------------------------------------------*/

}  // end( namespace ADS )

/*--------------------------------------------------------------------------*/
/*-------------------------- IMPLEMENTATION --------------------------------*/
/*--------------------------------------------------------------------------*/

#include "ADS/priority/impl/IndexedHeapPair.tpp"

/*--------------------------------------------------------------------------*/

#endif /* IndexedHeapPair.h included */

/*--------------------------------------------------------------------------*/
/*----------------------- End File IndexedHeapPair.h -----------------------*/
/*--------------------------------------------------------------------------*/
