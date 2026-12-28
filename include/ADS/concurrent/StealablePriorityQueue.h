/*--------------------------------------------------------------------------*/
/*---------------------- File StealablePriorityQueue.h ---------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * The priority queue of one worker that the other workers steal from,
 * beyond the book, and the frontier of \f$ p \f$ such queues of a parallel
 * best-first search or branch-and-bound with work stealing. Each queue
 * holds pairs \f$ ( k , x ) \f$ of a key and an item, the least key first by
 * `less`, and its owner pops them in the exact order of the keys of the
 * pairs it holds, which a search by bounds needs for its limits on the
 * nodes and for a run that the same steals make the same; a thread that
 * has no work takes about half of the pairs of another queue (see
 * \ref theory_concurrent_spq). It is neither a relaxed queue shared by all
 * [see `MultiQueue.h`] nor a deque of tasks in the order of their pushes
 * [see `WorkStealingDeque.h`].
 *
 * The pairs of a queue are kept in two 4-ary heaps of the owner [see
 * `DaryHeap.h`], \f$ H_0 \f$ and \f$ H_1 \f$, which no other thread reads: a
 * push goes into the smaller of the two (into each in turn when they are as
 * large), and a pop takes the better of their two least pairs. The pairs
 * pushed one after the other, e.g., the children of a node, are so dealt
 * to the two heaps in turn, and each heap holds about half of the pairs of
 * every range of keys, an interleaved half. A thief that finds no pair to
 * claim raises a flag of the queue (`hungry`); the owner reads it, a load
 * without order, at its next operation, and then moves the heap whose least
 * pair is not the least of the queue, in \f$ O( 1 ) \f$, into the
 * <em>offer</em> of the queue, an atomic pointer to it, which a thief claims
 * by an exchange with null and makes its own. The owner keeps its least
 * pair, and so its next pop; when the two heaps differ in size by more than
 * a factor of 4 it first deals all the pairs again to two heaps of equal
 * sizes, in \f$ O( m ) \f$ for \f$ m \f$ pairs. Until a thief claims the
 * offer, its pairs still belong to the owner: a pop whose least local key is
 * not less than the least key of the offer takes the offer back by the same
 * exchange, so that whoever of the two exchanges first gets it all, and
 * the owner never pops a pair while a better one it owns waits in the
 * offer. The common case of the owner, a push or a pop with no thief
 * hungry, costs therefore no read-modify-write and no fence, since no
 * other thread can take a pair from its heaps (an owner that raced with
 * the thieves for each pair, as in a deque of work stealing, would need
 * one of the two at each operation, by the laws of order of Attiya et
 * al.); a steal costs the thief one exchange and a store of the flag, and
 * the owner a store of a pointer, or \f$ O( m ) \f$ when it deals the pairs
 * again. The price is that a thief waits for the next operation of the
 * owner, which `serve()` brings forward in a long computation of the owner.
 * A steal moves one of the two interleaved heaps, about half of the pairs,
 * and the pairs stolen keep their keys, their bounds and their items;
 * `drain( f )` takes back the offer that no thief has claimed and empties
 * both heaps.
 *
 * With a type `Bd` of bounds (none by default), each pair carries a bound
 * besides its key, e.g., the key of selection of a branch-and-bound by
 * depth first or by best estimate and the bound by which it prunes, and
 * `minBound()` gives the least bound of the pairs that the owner holds, the
 * selection by one key and the least of another of `IndexedHeapPair` [see
 * `IndexedHeapPair.h`] on a queue that is stolen. Each heap keeps its
 * least bound while no pop takes a pair of that bound, finds it again by a
 * scan when one does, and, once the scans cost too much (the bounds that go
 * with the keys), keeps for each node the least bound of its subtree, which
 * a push lowers on its way up and a pop computes again on the paths it
 * changes, so that the least bound is at the root; the offer carries the
 * least bound
 * of its pairs, which `minBound()` counts as long as no thief has claimed
 * it, so that the value is exact at the moment it looks at the offer (see
 * \ref theory_concurrent_spq). A queue whose least bound cannot improve the
 * incumbent is dropped whole by `drain()`.
 *
 * `StealingFrontier` holds the queues of \f$ p \f$ workers, one per call
 * \f$ f( i ) \f$ of the `run( p , f )` of an executor [see `Executor.h`],
 * and their termination: `pop( i )` returns the least pair of the queue of
 * the worker \f$ i \f$ or, when it is empty, the least pair of what it
 * steals from victims drawn at random, and nothing only when no worker holds
 * a pair, or after `stop()`. A counter \f$ C \f$ shared by the workers holds
 * the number of the workers that hold pairs or work on one, plus the
 * thieves that are trying a steal: a worker leaves it when its `pop()`
 * finds its queue and its offer empty, a thief enters it before the
 * exchange that claims an offer and leaves it if the exchange fails, so
 * that \f$ C = 0 \f$ only when no pair is left (see
 * \ref theory_concurrent_spq).
 * A worker that finds nothing to steal backs off by a `Backoff` [see
 * `Backoff.h`]; once the backoff yields and no queue can give it pairs
 * before the next operation of its owner, under `IdlePolicy::PARK`, the
 * default, it sleeps on an `EventCount` of the frontier [see
 * `EventCount.h`] until an owner makes its queue ready (an offer
 * published, or a second pair), `stop()` is called or \f$ C \f$ reaches 0,
 * each of which notifies the event count. A long computation of the
 * worker that holds the only pairs (e.g., the root of a branch-and-bound)
 * thus leaves the processors of the others free. The pushes and the pops
 * that make no queue ready pay nothing for it, and those that do pay a
 * full fence and a read of the waiters when nobody sleeps;
 * `IdlePolicy::SPIN` makes the idle workers yield the processor at each
 * round instead, with no notification. The policy changes no pair
 * returned and no steal. The wait of a thief for an offer inside
 * `steal()` needs no sleep, since it lasts only as long as its `Backoff`
 * spins.
 *
 * The keys and the items must be copyable, with moves that do not throw when
 * there are bounds, whose copies do not throw either; a pair is moved or
 * copied only by its owner of the moment. The contracts [see `Contract.h`]:
 * one thread at a time, the owner, calls the operations of a queue but the
 * `steal()` that names it as the victim; a thief steals into its own queue,
 * empty or with no offer of its own waiting; the worker \f$ i \f$ alone
 * calls `push( i , ... )`, `pop( i )`, `serve( i )`, `minBound( i )` and
 * `drain( i , f )` of a frontier, and pushes only between a `pop( i )` that
 * returned a pair and the next one (or before the run); the invariant of a
 * queue is that of its two heaps, checked by `consistent()`. The operations
 * are defined in `StealablePriorityQueue.tpp`.
 *
 * \see D. Hendler, N. Shavit, Non-blocking steal-half work queues, ACM
 *      Symposium on Principles of Distributed Computing (PODC), 280-289,
 *      2002, doi:10.1145/571825.571876
 * \see U. A. Acar, A. Charguéraud, M. Rainey, Scheduling parallel programs
 *      by work stealing with private deques, ACM SIGPLAN Symposium on
 *      Principles and Practice of Parallel Programming (PPoPP), 219-228,
 *      2013, doi:10.1145/2442516.2442538
 * \see H. Attiya, R. Guerraoui, D. Hendler, P. Kuznetsov, M. M. Michael,
 *      M. Vechev, Laws of order: expensive synchronization in concurrent
 *      algorithms cannot be eliminated, ACM SIGPLAN-SIGACT Symposium on
 *      Principles of Programming Languages (POPL), 487-498, 2011,
 *      doi:10.1145/1926385.1926442
 * \see M. Wimmer, F. Versaci, J. L. Träff, D. Cederman, P. Tsigas, Data
 *      structures for task-based priority scheduling, ACM SIGPLAN Symposium
 *      on Principles and Practice of Parallel Programming (PPoPP),
 *      379-380, 2014, doi:10.1145/2555243.2555278
 * \see A. Postnikova, N. Koval, G. Nadiradze, D. Alistarh, Multi-queues can
 *      be state-of-the-art priority schedulers, ACM SIGPLAN Symposium on
 *      Principles and Practice of Parallel Programming (PPoPP), 353-367,
 *      2022, doi:10.1145/3503221.3508432
 * \see S. Tschöke, R. Lüling, B. Monien, Solving the traveling salesman
 *      problem with a distributed branch-and-bound algorithm on a 1024
 *      processor network, International Parallel Processing Symposium
 *      (IPPS), 182-189, 1995, doi:10.1109/IPPS.1995.395930
 * \see R. M. Karp, Y. Zhang, Randomized parallel algorithms for backtrack
 *      search and branch-and-bound computation, Journal of the ACM 40(3),
 *      765-789, 1993, doi:10.1145/174130.174145
 * \see R. D. Blumofe, C. E. Leiserson, Scheduling multithreaded
 *      computations by work stealing, Journal of the ACM 46(5), 720-748,
 *      1999, doi:10.1145/324133.324234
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

#ifndef __ADS_StealablePriorityQueue
 #define __ADS_StealablePriorityQueue
/* self-identification: #endif constant */

/*--------------------------------------------------------------------------*/
/*------------------------------ INCLUDES ----------------------------------*/
/*--------------------------------------------------------------------------*/

#include "ADS/Contract.h"
#include "ADS/Portable.h"
#include "ADS/concurrent/Backoff.h"
#include "ADS/concurrent/EventCount.h"
#include "ADS/concurrent/impl/PublishedValue.tpp"
#include "ADS/memory/HugePageAllocator.h"
#include "ADS/memory/Prefetch.h"
#include "ADS/priority/DaryHeap.h"

#include <algorithm>
#include <array>
#include <atomic>
#include <bit>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <exception>
#include <functional>
#include <iterator>
#include <memory>
#include <new>
#include <optional>
#include <type_traits>
#include <utility>
#include <vector>

/// a function of the common path of the owner, inlined even where the
/// compiler would not
#define ADS_SPQ_INLINE ADS_ALWAYS_INLINE

/// a function never inlined, the rare path out of the common one
#define ADS_SPQ_NOINLINE ADS_NOINLINE

/*--------------------------------------------------------------------------*/
/*--------------------------- NAMESPACE ------------------------------------*/
/*--------------------------------------------------------------------------*/

namespace ADS
{

namespace detail
{

/// the bound of the pairs of a queue without bounds, a type with no value
struct SpqNoBound
{ };

/// a pair of a `StealablePriorityQueue` with bounds: its key, its bound and
/// its item
template< class K , class T , class Bd >
struct SpqEntry
{
 K key;     ///< the key, the least popped first
 Bd bound;  ///< the bound, whose least `minBound()` gives
 T item;    ///< the item
 };

/// a pair of a `StealablePriorityQueue` without bounds: its key and its item
template< class K , class T >
struct SpqEntry< K , T , void >
{
 K key;   ///< the key, the least popped first
 T item;  ///< the item
 };

/// a heap of the pairs of a `StealablePriorityQueue` by their keys, which
/// also knows the least bound of its pairs: a 4-ary heap on a vector, as
/// `DaryHeap` [see `DaryHeap.h`], with the least bound known as long as no
/// pop takes a pair of that bound, and found again by a scan of the pairs
/// when one does; once the scans cost more than twice the pops and the
/// pairs held, on 64 pairs at least (bounds that go with the keys, as in a
/// search by best first, whose pops take the least bound each time; on
/// fewer pairs a scan costs no more than the upkeep below), the heap keeps
/// instead, in a vector apart, the least bound \f$ \mu( i ) \f$ of the
/// pairs of the subtree of each node \f$ i \f$, so that the least bound is
/// \f$ \mu( 0 ) \f$: a push lowers \f$ \mu \f$ from its place up while its
/// bound is less, and a pop computes it again on the paths it changes (see
/// \ref theory_concurrent_spq); a heap built again from the pairs of
/// others (the deal of the two halves, the merge of an offer taken back,
/// a steal) keeps \f$ \mu \f$ if one of them did, by `follow()`, so that
/// the scans do not start again at each steal
template< class E , class By , class Bd , class BdLess >
class SpqHalf
{

 static_assert( std::is_nothrow_copy_constructible_v< Bd > &&
		  std::is_nothrow_move_constructible_v< E > &&
		  std::is_nothrow_move_assignable_v< E > ,
		"the moves of the pairs and the copies of the bounds do not "
		"throw" );

 public:
 /// whether the pairs have bounds
 static constexpr bool bounded = true;

 /// the empty heap of the orders by and bl
 SpqHalf( By by , BdLess bl ) : f_by( by ) , f_bl( bl ) { }

 /// pushes the pair e, \f$ O( \log m ) \f$: the hole of a new leaf moved up
 /// while e goes before its parent; with \f$ \mu \f$, \f$ \mu \f$ computed
 /// again on the way of the hole, whose nodes got the pairs of their
 /// parents, and lowered from the place of e up while its bound is less;
 /// no change if it throws
 void push( const E & e ) { put( e ); }

 /// `push( e )` with e moved into the heap, which throws only if a vector
 /// grows (and the orders throw)
 void push( E && e ) { put( std::move( e ) ); }

 /// the pair of least key, removed, \f$ O( \log m ) \f$: the last pair
 /// moved down from the root by the best children; with \f$ \mu \f$, it is
 /// computed again on the path of the last leaf, as long as it may change,
 /// and on the path the pair went down
 E pop( void ) {
  E r = std::move( f_E.front() );
  E z = std::move( f_E.back() );
  const Bd bz = z.bound;
  f_E.pop_back();
  if( f_sub )
   f_M.pop_back();
  const std::size_t n = f_E.size();
  ++f_pops;
  if( f_known && ! f_bl( f_least , r.bound ) )
   f_known = false;  // the least bound may be gone
  if( n == 0 )
   return( r );
  std::size_t i = 0;
  for( ; ; ) {
   const std::size_t c = 4 * i + 1;
   if( c >= n )
    break;
   std::size_t b = c;
   const std::size_t last = c + 4 < n ? c + 4 : n;
   for( std::size_t k = c + 1 ; k < last ; ++k )
    if( f_by( f_E[ k ] , f_E[ b ] ) )
     b = k;
   if( ! f_by( f_E[ b ] , z ) )
    break;
   f_E[ i ] = std::move( f_E[ b ] );
   i = b;
   }
  f_E[ i ] = std::move( z );
  if( f_sub ) {
   // the path of the old last leaf a and the path down b, from their ends
   // up, the node of larger index first, so that the children of a node
   // are fixed before it and a node of both is fixed once: a node off the
   // path down lost z alone, and keeps its least bound, as all those above
   // it off the path down, if that bound is less than the one of z
   std::size_t a = ( n - 1 ) / 4 , b = i;
   bool leaf = true;
   for( ; ; ) {
    if( leaf && ( a > b ) ) {  // a is not on the path down
     if( f_bl( f_M[ a ] , bz ) )
      leaf = false;
     else {
      fix( a );
      a = ( a - 1 ) / 4;
      }
     continue;
     }
    leaf = leaf && ( a != b );  // the paths meet: the one down goes on
    fix( b );
    if( b == 0 )
     break;
    b = ( b - 1 ) / 4;
    }
   }
  return( r );
  }

 /// the pair of least key
 [[nodiscard]] const E & top( void ) const { return( f_E.front() ); }

 /// the least bound of the pairs: \f$ \mu( 0 ) \f$, or the one known, both
 /// \f$ O( 1 ) \f$, or that of a scan of the pairs, \f$ O( m ) \f$, after
 /// which \f$ \mu \f$ is built, \f$ O( m ) \f$, if the scans cost too much
 /// \pre the heap is not empty
 [[nodiscard]] Bd minBound( void ) const {
  if( f_sub )
   return( f_M.front() );
  if( f_known )
   return( f_least );
  return( rescan() );
  }

 /// whether the heap keeps \f$ \mu \f$
 [[nodiscard]] bool subtrees( void ) const { return( f_sub ); }

 /// the way of o, \f$ \mu \f$ kept or the scans, and its counts of the
 /// scans and of the pops, for an empty heap that is then given the pairs
 /// of o, or of a part of them, by `assign()`
 /// \pre the heap is empty
 ADS_LEVEL_TAG void follow( const SpqHalf & o ) {
  ADS_PRE( empty() );
  f_sub = f_sub || o.f_sub;
  f_scanned = std::max( f_scanned , o.f_scanned );
  f_pops = std::max( f_pops , o.f_pops );
  }

 /// the number of the pairs
 [[nodiscard]] std::size_t size( void ) const { return( f_E.size() ); }
 /// whether the heap has no pair
 [[nodiscard]] bool empty( void ) const { return( f_E.empty() ); }
 /// the first pair of the view of the heap
 [[nodiscard]] const E * begin( void ) const { return( f_E.data() ); }
 /// the end of the view of the heap
 [[nodiscard]] const E * end( void ) const {
  return( f_E.data() + f_E.size() );
  }

 /// removes all the pairs
 void clear( void ) {
  f_E.clear();
  f_M.clear();
  f_known = false;
  }

 /// the pairs of \f$ [ \mathit{first} , \mathit{last} ) \f$ in place of
 /// those of the heap, by the construction of Floyd and then, if kept,
 /// \f$ \mu \f$ from the leaves up, \f$ O( n ) \f$; no change if a copy
 /// throws
 template< std::forward_iterator I , std::sentinel_for< I > S >
 void assign( I first , S last ) {
  std::vector< E , HugePageAllocator< E > > A( first , last );
  std::vector< Bd , HugePageAllocator< Bd > > M( f_sub ? A.size() : 0 );
  f_E.swap( A );  // nothing thrown from here on
  f_M.swap( M );
  f_known = false;
  const std::size_t n = f_E.size();
  if( n > 1 )
   for( std::size_t i = ( n - 2 ) / 4 + 1 ; i-- > 0 ; ) {
    E x = std::move( f_E[ i ] );
    std::size_t h = i;
    for( ; ; ) {
     const std::size_t c = 4 * h + 1;
     if( c >= n )
      break;
     std::size_t b = c;
     const std::size_t end = c + 4 < n ? c + 4 : n;
     for( std::size_t k = c + 1 ; k < end ; ++k )
      if( f_by( f_E[ k ] , f_E[ b ] ) )
       b = k;
     if( ! f_by( f_E[ b ] , x ) )
      break;
     f_E[ h ] = std::move( f_E[ b ] );
     h = b;
     }
    f_E[ h ] = std::move( x );
    }
  if( f_sub )
   for( std::size_t i = n ; i-- > 0 ; )
    fix( i );
  }

 /// the order of the heap, and \f$ \mu \f$ of each node the least bound of
 /// its subtree or the least bound known right, \f$ O( m ) \f$, for the
 /// tests
 [[nodiscard]] bool consistent( void ) const {
  const std::size_t n = f_E.size();
  for( std::size_t i = 1 ; i < n ; ++i )
   if( f_by( f_E[ i ] , f_E[ ( i - 1 ) / 4 ] ) )
    return( false );
  if( f_sub ) {
   if( f_M.size() != n )
    return( false );
   for( std::size_t i = 0 ; i < n ; ++i ) {
    Bd m = f_E[ i ].bound;
    for( std::size_t c = 4 * i + 1 ; ( c < n ) && ( c <= 4 * i + 4 ) ; ++c )
     if( f_bl( f_M[ c ] , m ) )
      m = f_M[ c ];
    if( f_bl( m , f_M[ i ] ) || f_bl( f_M[ i ] , m ) )
     return( false );
    }
   }
  else if( f_known && ( n > 0 ) ) {
   Bd m = f_E.front().bound;
   for( const E & e : f_E )
    if( f_bl( e.bound , m ) )
     m = e.bound;
   if( f_bl( m , f_least ) || f_bl( f_least , m ) )
    return( false );
   }
  return( true );
  }

 private:
 /// the body of the two pushes, e copied or moved into a new leaf
 template< class U >
 void put( U && e ) {
  const Bd b = e.bound;  // e may be moved from below
  std::size_t i = f_E.size();
  f_E.push_back( std::forward< U >( e ) );  // the only throws, no change
  if( f_sub )
   try {
    f_M.push_back( b );
    }
   catch( ... ) {
    f_E.pop_back();
    throw;
    }
  const std::size_t leaf = i;
  if( i > 0 ) {
   E x = std::move( f_E[ i ] );
   while( i > 0 ) {
    const std::size_t p = ( i - 1 ) / 4;
    if( ! f_by( x , f_E[ p ] ) )
     break;
    f_E[ i ] = std::move( f_E[ p ] );
    i = p;
    }
   f_E[ i ] = std::move( x );
   }
  if( f_sub ) {
   for( std::size_t j = leaf ; j != i ; j = ( j - 1 ) / 4 )
    fix( j );  // the nodes the hole passed
   for( std::size_t j = i ; ; j = ( j - 1 ) / 4 ) {
    if( j != leaf ) {
     if( ! f_bl( b , f_M[ j ] ) )
      break;  // and so all those above
     f_M[ j ] = b;
     }
    if( j == 0 )
     break;
    }
   }
  else if( f_known && f_bl( b , f_least ) )
   f_least = b;
  }

 /// the least bound by a scan of the pairs, and \f$ \mu \f$ built if the
 /// scans cost too much, out of the way of `minBound()`
 ADS_SPQ_NOINLINE Bd rescan( void ) const {
  const std::size_t n = f_E.size();
  Bd m = f_E.front().bound;
  for( std::size_t k = 1 ; k < n ; ++k ) {
   const Bd x = f_E[ k ].bound;
   m = f_bl( x , m ) ? x : m;
   }
  f_least = m;
  f_known = true;
  f_scanned += n;
  if( ( n >= 64 ) && ( f_scanned > 2 * ( f_pops + n ) ) )
   try {              // to the least bounds of the
    f_M.resize( n );  // subtrees, if there is room
    for( std::size_t k = n ; k-- > 0 ; )
     fix( k );
    f_sub = true;
    }
   catch( const std::bad_alloc & ) {  // the scans go on
    f_M.clear();
    }
  return( m );
  }

 /// \f$ \mu( j ) \f$ from the bound of its pair and the \f$ \mu \f$ of its
 /// children
 void fix( std::size_t j ) const {
  const std::size_t n = f_E.size();
  Bd m = f_E[ j ].bound;
  const std::size_t c = 4 * j + 1;
  const std::size_t last = c + 4 < n ? c + 4 : n;
  // one load per child, in a chain of selects: a vector load of the four
  // would wait for the stores of their bounds, just written, which cannot
  // be forwarded to a wider load
  const Bd * M = f_M.data();
  if( last == c + 4 ) {  // four children, the common case, with no loop
   const Bd x0 = load( M[ c ] ) , x1 = load( M[ c + 1 ] );
   const Bd x2 = load( M[ c + 2 ] ) , x3 = load( M[ c + 3 ] );
   const Bd y0 = f_bl( x1 , x0 ) ? x1 : x0;
   const Bd y1 = f_bl( x3 , x2 ) ? x3 : x2;
   const Bd y = f_bl( y1 , y0 ) ? y1 : y0;
   m = f_bl( y , m ) ? y : m;
   }
  else
   for( std::size_t k = c ; k < last ; ++k ) {
    const Bd x = load( M[ k ] );
    m = f_bl( x , m ) ? x : m;
    }
  f_M[ j ] = m;
  }

 /// the bound \f$ x \f$ by a load of its own, which the compiler may not
 /// merge with those of the other children into one of a vector: a
 /// volatile access of a scalar is performed as the program writes it, and
 /// a bound of a class type is copied as it is
 static Bd load( const Bd & x ) {
  if constexpr( std::is_scalar_v< Bd > )
   return( static_cast< const volatile Bd & >( x ) );
  else
   return( x );
  }

 std::vector< E , HugePageAllocator< E > > f_E;  ///< the pairs
 /// their \f$ \mu \f$, if kept
 mutable std::vector< Bd , HugePageAllocator< Bd > > f_M;
 By f_by;                            ///< the order of the pairs
 BdLess f_bl;                        ///< the order of the bounds
 mutable Bd f_least{};               ///< the least bound, when known
 mutable bool f_known = false;       ///< whether f_least is it
 mutable bool f_sub = false;         ///< whether \f$ \mu \f$ is kept
 mutable std::size_t f_scanned = 0;  ///< the pairs scanned so far
 std::size_t f_pops = 0;             ///< the pops so far
 };

/// whether two bounds of type `B` add to a `B`, the condition of
/// `StealingFrontier::bandable`, which Breathe could not read in place
template< class B >
constexpr bool spqAdds( void )
{
 return( requires( const B & a ) {
  { a + a } -> std::convertible_to< B >;
  } );
 }

/// a heap of the pairs of a `StealablePriorityQueue` without bounds, a
/// 4-ary heap [see `DaryHeap.h`]
template< class E , class By , class BdLess >
class SpqHalf< E , By , void , BdLess > : public DaryHeap< E , By , 4 >
{
 public:
 /// whether the pairs have bounds
 static constexpr bool bounded = false;
 /// the empty heap of the order by
 SpqHalf( By by , BdLess ) : DaryHeap< E , By , 4 >( by ) { }
 /// the order of the heap, checked by its own operations
 [[nodiscard]] bool consistent( void ) const { return( true ); }
 /// nothing to follow, the heap keeping no bound
 void follow( const SpqHalf & ) { }
 };

}  // end( namespace detail )

/*--------------------------------------------------------------------------*/
/*--------------------- CLASS StealablePriorityQueue -----------------------*/
/*--------------------------------------------------------------------------*/

/// the exact PRIORITY QUEUE of one owner, of which a thief takes about half
/// of the pairs, offered by the owner at its next operation; with a bound
/// per pair of the type `Bd` (none if void), ordered by `BdLess`, it also
/// knows the least bound of the pairs that its owner holds
template< class K , class T , class Less = std::less< K > , class Bd = void ,
	  class BdLess = std::less<> >
class StealablePriorityQueue
{

/*--------------------------------------------------------------------------*/
 public:
 using Key = K;   ///< the type of the keys
 using Item = T;  ///< the type of the items

 /// whether the pairs have bounds
 static constexpr bool bounded = ! std::is_void_v< Bd >;

 /// the type of the bounds, `detail::SpqNoBound` if none
 using Bound = std::conditional_t< bounded , Bd , detail::SpqNoBound >;

 /// a pair of the queue: its key, its bound if any, and its item
 using Entry = detail::SpqEntry< K , T , Bd >;

 /// the empty queue of the orders `less` of the keys and `bl` of the
 /// bounds
 explicit StealablePriorityQueue( Less less = Less() , BdLess bl = BdLess() );

 /// no copy, since the thieves share it by its address
 StealablePriorityQueue( const StealablePriorityQueue & ) = delete;
 /// no copy, since the thieves share it by its address
 StealablePriorityQueue & operator=( const StealablePriorityQueue & ) = delete;

 /// the free of the offer not claimed
 ~StealablePriorityQueue();

 /// pushes \f$ ( k , x ) \f$ into the smaller heap, \f$ O( \log m ) \f$,
 /// then answers a thief that asked
 ///
 /// In pseudocode (beyond the book), \f$ H_0 \f$ and \f$ H_1 \f$ the two
 /// heaps and \f$ \tau \f$ the turn of the pushes:
 /// \f[
 /// \class{pseudocode}{\begin{array}{r@{\quad}l}
 /// 1 & \textbf{procedure}\ \mathrm{push}( k , x ) \cr
 /// 2 & \quad \textbf{if}\ |H_0| \ne |H_1|\ \textbf{then}\ j \gets
 ///     \text{the smaller}\ \textbf{else}\ \tau \gets 1 - \tau;\ j \gets
 ///     \tau \cr
 /// 3 & \quad \mathrm{push}( H_j , ( k , x ) );\ \mathrm{serve}()
 /// \end{array}}
 /// \f]
 void push( K k , T x )
  requires( ! bounded )
 {
  place( Entry{ std::move( k ) , std::move( x ) } );
  }

 /// pushes \f$ ( k , b , x ) \f$, the pair of the key \f$ k \f$ with the
 /// bound \f$ b \f$, as `push( k , x )` above, and \f$ b \f$ into the
 /// bounds of its heap
 void push( K k , Bound b , T x )
  requires bounded
 {
  place( Entry{ std::move( k ) , std::move( b ) , std::move( x ) } );
  }

 /// the least bound of the pairs that the owner holds, nothing if it holds
 /// none: those of its two heaps and, while no thief has claimed it, those
 /// of its offer, whose least bound the owner keeps from the moment it made
 /// it; exact at the moment of the load of the offer
 /// (\manual{24-concurrent,lem-24-28,Lemma 24.28} of the manual),
 /// \f$ O( \log m ) \f$ amortized
 ///
 /// In pseudocode (beyond the book), \f$ \beta( H ) \f$ the least bound
 /// of the heap \f$ H \f$ and \f$ b_O \f$ that of the offer:
 /// \f[
 /// \class{pseudocode}{\begin{array}{r@{\quad}l}
 /// 1 & \textbf{function}\ \mathrm{minBound}() \cr
 /// 2 & \quad b \gets \min\{ \beta( H_j ) : H_j \ne \emptyset \} \cr
 /// 3 & \quad \textbf{if}\ \mathit{offered}\ \textbf{and}\ O \ne
 ///     \textbf{nil}\ \textbf{then}\ b \gets \min\{ b , b_O \}\quad
 ///     \triangleright\ \text{acquire} \cr
 /// 4 & \quad \textbf{return}\ b\quad \triangleright\ \textbf{nil}
 ///     \text{ if there is no pair} \cr
 /// 5 & \textbf{function}\ \beta( H )\quad \triangleright\ \ell
 ///     \text{ the least bound known, } \mu \text{ those of the}
 ///     \text{ subtrees} \cr
 /// 6 & \quad \textbf{if}\ \mu \text{ is kept}\ \textbf{then return}
 ///     \ \mu( 0 ) \cr
 /// 7 & \quad \textbf{if}\ \ell \text{ is known}\ \textbf{then return}
 ///     \ \ell\quad \triangleright\ \text{no pop took a pair of bound }
 ///     \ell \cr
 /// 8 & \quad \ell \gets \text{the least bound of the pairs of } H
 ///     \text{, by a scan} \cr
 /// 9 & \quad \textbf{if}\ |H| \ge 64\ \textbf{and}\ \text{the pairs}
 ///     \text{ scanned} > 2 ( \text{pops} + |H| )\ \textbf{then}
 ///     \ \text{build } \mu\quad \triangleright\ \text{kept by the}
 ///     \text{ heaps built from } H \cr
 /// 10 & \quad \textbf{return}\ \ell
 /// \end{array}}
 /// \f]
 [[nodiscard]] std::optional< Bound > minBound( void ) const
  requires bounded;

 /// the least key of the pairs that the owner holds, nothing if it holds
 /// none: those of its two heaps and, while no thief has claimed it, the
 /// least key of its offer, which the owner keeps from the moment it made
 /// it (a key below it after a `popBest()` that took a pair of the
 /// offer); \f$ O( 1 ) \f$, for the owner
 [[nodiscard]] std::optional< K > minKey( void ) const {
  std::optional< K > k;
  for( int j = 0 ; j < 2 ; ++j )
   if( ( f_n[ j ] > 0 ) && ( ! k || f_less.less( f_h[ j ].top().key , *k ) ) )
    k.emplace( f_h[ j ].top().key );
  if( f_offered && ( f_offer.load( std::memory_order_acquire ) != nullptr ) &&
      ( ! k || f_less.less( *f_offerKey , *k ) ) )
   k = f_offerKey;
  return( k );
  }

 /// the least pair of the queue, removed, nothing if it is empty, after
 /// answering a thief that asked; \f$ O( \log m ) \f$ but for the offer
 /// taken back
 ///
 /// In pseudocode (beyond the book), \f$ O \f$ the offer, \f$ k_O \f$ its
 /// least key and \f$ \mathit{offered} \f$ the knowledge of the owner that
 /// it made it:
 /// \f[
 /// \class{pseudocode}{\begin{array}{r@{\quad}l}
 /// 1 & \textbf{function}\ \mathrm{pop}() \cr
 /// 2 & \quad \mathrm{serve}();\ \mathrm{settle}() \cr
 /// 3 & \quad \textbf{if}\ H_0 = H_1 = \emptyset\ \textbf{then return nil}
 ///     \cr
 /// 4 & \quad \textbf{return}\ \mathrm{pop}( H_j ) \text{ for the } j
 ///     \text{ of the least top, } 0 \text{ on a tie} \cr
 /// 5 & \textbf{procedure}\ \mathrm{settle}() \cr
 /// 6 & \quad \textbf{if}\ \mathit{offered}\ \textbf{and}\ ( H_0 = H_1 =
 ///     \emptyset\ \textbf{or}\ k_O < \text{the least local key} )
 ///     \ \textbf{then} \cr
 /// 7 & \qquad G \gets \mathrm{exchange}( O , \textbf{nil} );
 ///     \ \mathit{offered} \gets \textbf{false}\quad \triangleright
 ///     \ \text{acquire and release} \cr
 /// 8 & \qquad \textbf{if}\ G \ne \textbf{nil}\ \textbf{then}\ \text{the}
 ///     \text{ pairs of } G \text{ and of the smaller heap into one heap}
 /// \end{array}}
 /// \f]
 ADS_LEVEL_TAG std::optional< Entry > pop( void );

 /// the least pair of the queue, the offer taken back if it holds it
 /// \pre the queue is not empty
 ADS_LEVEL_TAG const Entry & top( void );

 /// the pair of least `score( e )` among the first \f$ k \f$ pairs that
 /// `pop()` would give (all of them if fewer), the first of them among
 /// equal scores, removed, nothing if the queue is empty, in
 /// \f$ O( k \log m ) \f$ time (e.g., the node of a branch-and-bound
 /// nearest to the last one among those of the least bounds); `score` is
 /// called once per pair. The pairs are taken in their order from the two
 /// heaps and from the offer, taken back as by `pop()` but kept apart and
 /// offered again at the end, and the others are put back where they came
 /// from, into the room that they left there; the only memory taken is
 /// that of the pairs taken, before any change. Hence the strong guarantee:
 /// if `score` (or the memory) throws, the queue holds the pairs it held,
 /// none lost and none added, provided that the moves and the orders of the
 /// pairs do not throw, as with bounds (Remark 24.1 of the manual)
 ///
 /// In pseudocode (beyond the book), \f$ H_2 \f$ the offer taken back, if
 /// any:
 /// \f[
 /// \class{pseudocode}{\begin{array}{r@{\quad}l}
 /// 1 & \textbf{function}\ \mathrm{popBest}( k , \sigma ) \cr
 /// 2 & \quad \mathrm{serve}();\ n \gets \min\{ k , \text{the pairs held}
 ///     \};\ \text{room for } n \text{ pairs in } S \cr
 /// 3 & \quad \textbf{while}\ |S| < n\ \textbf{do} \cr
 /// 4 & \qquad \text{take the offer back into } H_2 \text{ when }
 ///     \mathrm{settle}() \text{ would take it back} \cr
 /// 5 & \qquad \textbf{if}\ H_0 = H_1 = H_2 = \emptyset\ \textbf{then break}
 ///     \cr
 /// 6 & \qquad S \gets S \cdot ( \mathrm{pop}( H_j ) , j ) \text{ for the }
 ///     j \text{ of the least top, the lower one on a tie} \cr
 /// 7 & \quad \textbf{if}\ S = ()\ \textbf{then return nil} \cr
 /// 8 & \quad b \gets \text{the first } ( e , j ) \in S \text{ of least }
 ///     \sigma( e ) \cr
 /// 9 & \quad \textbf{foreach}\ ( e , j ) \in S \setminus \{ b \}
 ///     \ \textbf{do}\ \mathrm{push}( H_j , e )\quad \triangleright
 ///     \ \text{by a move, into its room} \cr
 /// 10 & \quad \text{offer } H_2 \text{ again if not empty};\ \textbf{return}
 ///     \text{ the pair of } b
 /// \end{array}}
 /// \f]
 /// and, if line 6 or 8 throws, the pairs of \f$ S \f$ pushed back as at
 /// line 9, \f$ H_2 \f$ offered again, and the exception thrown again.
 /// \pre \f$ k \ge 1 \f$, and `score` does not call the queue
 template< class S >
 ADS_LEVEL_TAG std::optional< Entry > popBest( std::size_t k , S && score );

 /// answers a thief that asked, offering about half of the pairs if there
 /// are at least two and no offer waits; \f$ O( 1 ) \f$, or \f$ O( m ) \f$
 /// when the pairs are dealt again, and a load without order when no thief
 /// asked
 ///
 /// In pseudocode (beyond the book):
 /// \f[
 /// \class{pseudocode}{\begin{array}{r@{\quad}l}
 /// 1 & \textbf{procedure}\ \mathrm{serve}() \cr
 /// 2 & \quad \textbf{if not}\ \mathit{hungry}\ \textbf{then return}
 ///     \quad \triangleright\ \text{relaxed} \cr
 /// 3 & \quad \textbf{if}\ \mathit{offered}\ \textbf{and}\ O \ne
 ///     \textbf{nil}\ \textbf{then return}\quad \triangleright\ \text{one}
 ///     \text{ offer at a time} \cr
 /// 4 & \quad \mathit{offered} \gets \textbf{false};\ \mathit{hungry}
 ///     \gets \textbf{false} \cr
 /// 5 & \quad \textbf{if}\ |H_0| + |H_1| < 2\ \textbf{then return} \cr
 /// 6 & \quad j \gets \text{the heap whose top is not the least};
 ///     \ m \gets |H_0| + |H_1| \cr
 /// 7 & \quad \textbf{if}\ 5 |H_j| < m\ \textbf{or}\ 5 |H_j| > 4 m
 ///     \ \textbf{then} \cr
 /// 8 & \qquad \text{deal the pairs of } H_0 \text{ and } H_1
 ///     \text{ in turn to two new heaps};\ j \gets \text{as at line } 6
 ///     \cr
 /// 9 & \quad k_O \gets \text{the key of } \mathrm{top}( H_j );\ O \gets
 ///     H_j;\ H_j \gets \emptyset;\ \mathit{offered} \gets \textbf{true}
 ///     \quad \triangleright\ \text{release}
 /// \end{array}}
 /// \f]
 void serve( void );

 /// steals into this queue, empty, the offer of the queue \f$ v \f$, or
 /// asks \f$ v \f$ for one and waits a little for it (as long as a
 /// `Backoff` spins); the number of the pairs stolen, 0 if none; called by
 /// the owner of this queue, a thief of \f$ v \f$. The offer is one of the
 /// two interleaved heaps of \f$ v \f$, about half of its pairs, and the
 /// pairs stolen keep their keys, their bounds and their items: from the
 /// exchange on they are of this queue, and `minBound()` of \f$ v \f$ no
 /// longer counts them
 ///
 /// In pseudocode (beyond the book), \f$ O_v \f$ the offer of \f$ v \f$:
 /// \f[
 /// \class{pseudocode}{\begin{array}{r@{\quad}l}
 /// 1 & \textbf{function}\ \mathrm{steal}( v ) \cr
 /// 2 & \quad \textbf{if}\ O_v = \textbf{nil}\ \textbf{then} \cr
 /// 3 & \qquad \textbf{if}\ v \text{ holds less than two pairs}
 ///     \ \textbf{then return}\ 0\quad \triangleright\ \text{a hint of }
 ///     v \cr
 /// 4 & \qquad \mathit{hungry}_v \gets \textbf{true};\ \text{wait a little}
 ///     \text{ while } O_v = \textbf{nil} \cr
 /// 5 & \qquad \textbf{if}\ O_v = \textbf{nil}\ \textbf{then return}\ 0 \cr
 /// 6 & \quad G \gets \mathrm{exchange}( O_v , \textbf{nil} )\quad
 ///     \triangleright\ \text{acquire and release} \cr
 /// 7 & \quad \textbf{if}\ G = \textbf{nil}\ \textbf{then return}\ 0
 ///     \quad \triangleright\ \text{another thread was first} \cr
 /// 8 & \quad \text{deal the pairs of } G \text{ in turn to } H_0 \text{ and }
 ///     H_1;\ \textbf{return}\ |G|
 /// \end{array}}
 /// \f]
 /// A queue that holds pairs steals too (since 0.2.0), e.g., under the band
 /// policy of `StealingFrontier`: the pairs stolen are then joined to those
 /// of its smaller heap, in \f$ O( m ) \f$, and if a copy throws they become
 /// the offer of this queue, so that none is lost
 /// \pre \f$ v \f$ is not this queue, and this queue is empty or offers
 /// nothing (`offering()` is false)
 ADS_LEVEL_TAG std::size_t steal( StealablePriorityQueue & v );

 /// the number of the pairs of the queue, those of the offer included
 /// while no thief has claimed it; for the owner
 [[nodiscard]] std::size_t size( void ) const;

 /// whether `size()` is 0
 [[nodiscard]] bool empty( void ) const { return( size() == 0 ); }

 /// whether the queue offers pairs or holds at least two, a hint read
 /// with no order; any thread may call it, e.g., a thief that chooses its
 /// victim
 [[nodiscard]] bool stealable( void ) const {
  return( ( f_offer.load( std::memory_order_relaxed ) != nullptr ) ||
	   f_canGive.load( std::memory_order_relaxed ) );
  }

 /// whether an offer of the owner waits for a thief, for the owner
 [[nodiscard]] bool offering( void ) const;

 /// the pairs that the two heaps hold, \f$ |H_0| \f$ and \f$ |H_1| \f$
 [[nodiscard]] std::pair< std::size_t , std::size_t > halves( void ) const {
  return( std::make_pair( f_h[ 0 ].size() , f_h[ 1 ].size() ) );
  }

 /// whether the two heaps keep the least bounds of their subtrees,
 /// \f$ \mu \f$ of `minBound()`, in place of the scans: once one of them
 /// does, the heaps built from it after a steal or a deal do too
 [[nodiscard]] std::pair< bool , bool > subtrees( void ) const
  requires bounded
 {
  return( std::make_pair( f_h[ 0 ].subtrees() , f_h[ 1 ].subtrees() ) );
  }

 /// the two heaps ordered, and the hint of the thieves equal to their
 /// size; for the owner
 [[nodiscard]] bool consistent( void ) const;

 /// the calls `f( e )` on the pairs of the queue, removed, in increasing
 /// order of the keys: the offer still held is taken back first, and both
 /// heaps are emptied, so that the queue holds nothing afterwards (e.g., a
 /// queue pruned whole by its `minBound()`); their number
 template< class F >
 std::size_t drain( F && f );

/*--------------------------------------------------------------------------*/
 private:
 /// a before b, by the keys
 struct ByKey
 {
  Less less;  ///< the order of the keys
  /// whether the key of a is less than that of b
  bool operator()( const Entry & a , const Entry & b ) const {
   return( less( a.key , b.key ) );
   }
  };

 /// a heap of the owner, the least pair on top, with its bounds
 using Heap = detail::SpqHalf< Entry , ByKey , Bd , BdLess >;

 /// pushes the pair e into the smaller heap, the body of `push()`
 ADS_LEVEL_TAG void place( Entry && e );

 /// the heap with the least top, 0 on a tie or if \f$ H_1 \f$ is empty
 [[nodiscard]] int best( void ) const;

 /// the offer taken back if it may hold the least pair
 void settle( void );

 /// the pairs of g joined to those of the smaller heap, the result in its
 /// place, with no change if a copy throws
 void merge( Heap & g );

 /// the pairs of the two heaps dealt in turn to two new ones
 void deal( void );

 /// the hint of the thieves set again, if changed
 void hint( void );

 /// the sizes of the two heaps counted again, and the hint
 void recount( void );

 /// the answer to a thief that asked, the body of `serve()`
 void answer( void );

 /// the notification of the idle workers of the frontier, if they park,
 /// after a store that makes the queue stealable (an offer published, or
 /// the hint raised to two pairs)
 void wake( void ) noexcept {
  if( f_wake != nullptr ) [[unlikely]]
   notifyIdle();
  }

 /// the notification of `wake()`, out of the common path of the owner
 ADS_SPQ_NOINLINE void notifyIdle( void ) noexcept { f_wake->notify(); }

 /// whether a thief may find pairs before the next operation of the
 /// owner: an offer, or two pairs at least with no thief hungry (one that
 /// is gets an offer at that operation); hints read with no order, by an
 /// idle worker of the frontier before it parks
 [[nodiscard]] bool ready( void ) const {
  return( ( f_offer.load( std::memory_order_relaxed ) != nullptr ) ||
	   ( f_canGive.load( std::memory_order_relaxed ) &&
	     ! f_hungry.load( std::memory_order_relaxed ) ) );
  }

 /// \cond
 template< class , class , class , class , class >
 friend class StealingFrontier;  // sets f_wake, reads ready()
 /// \endcond

 /// the hint of the thieves equal to the size of the heaps, the invariant
 /// checked after each operation (the order of the heaps is checked by
 /// their own operations)
 [[nodiscard]] bool hinted( void ) const;


 // of the owner alone
 Heap f_h[ 2 ];  ///< the two heaps
 ByKey f_less;   ///< the order of the pairs
 BdLess f_bl;    ///< the order of the bounds
 /// the least key of the offer, or a key below it after a `popBest()`
 /// that took a pair of the offer
 std::optional< K > f_offerKey;
 std::optional< Bound > f_offerBound;  ///< the least bound of the offer
 std::size_t f_offerSize = 0;          ///< the pairs of the offer
 std::size_t f_n[ 2 ] = { 0 , 0 };      ///< the sizes of the two heaps
 bool f_offered = false;               ///< an offer was made
 bool f_can = false;                   ///< the last hint
 unsigned char f_turn = 1;             ///< the turn of the pushes
 /// the event count of the workers parked in the frontier, nothing if
 /// they do not park or the queue is alone
 EventCount * f_wake = nullptr;

 // shared with the thieves, on lines of their own (the alignment of the
 // first rounds the size of the queue up to a multiple of two lines)
 /// the offer
 alignas( 2 * kCacheLine ) std::atomic< Heap * > f_offer{ nullptr };
 std::atomic< bool > f_hungry{ false };   ///< a thief asked
 std::atomic< bool > f_canGive{ false };  ///< at least two pairs, a hint

 };  // end( class StealablePriorityQueue )

/*--------------------------------------------------------------------------*/
/*------------------------ CLASS StealingFrontier --------------------------*/
/*--------------------------------------------------------------------------*/

/// what an idle worker of a `StealingFrontier` does once the spinning of
/// its `Backoff` is over and no queue can be stolen from: it sleeps until
/// a queue may give pairs or the search ends, or it yields the processor
/// again and again
enum class IdlePolicy {
 PARK ,  ///< sleeps on an `EventCount` of the frontier, the default
 SPIN   ///< yields the processor at each round, as `Backoff` does
 };

/// the frontier of a best-first search of \f$ p \f$ workers, a
/// `StealablePriorityQueue` each, with the steals from random victims and
/// the detection of the termination; with the bounds `Bd` of the pairs, if
/// not void, ordered by `BdLess`
template< class K , class T , class Less = std::less< K > , class Bd = void ,
	  class BdLess = std::less<> >
class StealingFrontier
{

/*--------------------------------------------------------------------------*/
 public:
 using Key = K;   ///< the type of the keys
 using Item = T;  ///< the type of the items
 /// the queue of a worker
 using Queue = StealablePriorityQueue< K , T , Less , Bd , BdLess >;
 /// a pair of a queue
 using Entry = typename Queue::Entry;
 /// the type of the bounds, `detail::SpqNoBound` if none
 using Bound = typename Queue::Bound;
 /// what `lastBound()` gives: the bound of a pair, or its key if the pairs
 /// have no bound
 using Peek = std::conditional_t< Queue::bounded , Bound , K >;

 /// whether the pairs have bounds
 static constexpr bool bounded = Queue::bounded;

 /// whether `peekBound()` is there: the pairs have bounds, trivially
 /// copyable, which `peekBound()` reads with no lock whatever their size
 /// [see `detail::PublishedValue`]
 static constexpr bool peekable =
   Queue::bounded && std::is_trivially_copyable_v< Bound >;

 /// whether `band()` is there: the bounds of `peekBound()`, which add
 /// (since 0.2.0)
 static constexpr bool bandable = peekable && detail::spqAdds< Bound >();

 /// the frontier of \f$ p \f$ empty queues, the victims drawn from the
 /// seed `seed`, its idle workers parked or spinning by `idle`; the
 /// policy changes no pair returned and no steal, only the use of the
 /// processors by the workers that wait
 /// \pre \f$ p \ge 1 \f$
 ADS_LEVEL_TAG explicit StealingFrontier( std::size_t p ,
					  std::uint64_t seed = 1 ,
					  Less less = Less() ,
					  BdLess bl = BdLess() ,
					  IdlePolicy idle = IdlePolicy::PARK );

 /// no copy, since the workers share it by its address
 StealingFrontier( const StealingFrontier & ) = delete;
 /// no copy, since the workers share it by its address
 StealingFrontier & operator=( const StealingFrontier & ) = delete;

 /// the frees of the queues and of their offers
 ~StealingFrontier();

 /// the number of the workers, \f$ p \f$
 [[nodiscard]] std::size_t workers( void ) const { return( f_p ); }

 /// the queue of the worker \f$ i \f$
 /// \pre \f$ i < p \f$
 ADS_LEVEL_TAG [[nodiscard]] Queue & queue( std::size_t i ) {
  ADS_PRE( i < workers() );
  return( f_w[ i ].q );
  }

 /// pushes \f$ ( k , x ) \f$ into the queue of the worker \f$ i \f$
 /// \pre \f$ i < p \f$
 ADS_LEVEL_TAG void push( std::size_t i , K k , T x )
  requires( ! Queue::bounded )
 {
  ADS_PRE( i < workers() );
  f_w[ i ].q.push( std::move( k ) , std::move( x ) );
  }

 /// pushes \f$ ( k , b , x ) \f$, with the bound \f$ b \f$, into the
 /// queue of the worker \f$ i \f$
 /// \pre \f$ i < p \f$
 ADS_LEVEL_TAG void push( std::size_t i , K k , Bound b , T x )
  requires Queue::bounded
 {
  ADS_PRE( i < workers() );
  f_w[ i ].q.push( std::move( k ) , std::move( b ) , std::move( x ) );
  publish( i );
  }

 /// pushes the pairs of \f$ [ \mathit{first} , \mathit{last} ) \f$, which
 /// convert to `Entry` (e.g., the children of a node), into the queue of
 /// the worker \f$ i \f$, as many `push( i , ... )`, but with the least
 /// bound published once, at the end
 /// \pre \f$ i < p \f$
 template< std::forward_iterator It >
 ADS_LEVEL_TAG void pushAll( std::size_t i , It first , It last ) {
  ADS_PRE( i < workers() );
  Queue & q = f_w[ i ].q;
  for( ; first != last ; ++first ) {
   Entry e( *first );
   if constexpr( Queue::bounded )
    q.push( std::move( e.key ) , std::move( e.bound ) , std::move( e.item ) );
   else
    q.push( std::move( e.key ) , std::move( e.item ) );
   }
  publish( i );
  }

 /// pushes \f$ ( k , x ) \f$ from a thread that is not a worker (e.g., the
 /// root of a search) into the queue of the worker 0, as the program may
 /// do before the run (Lemma 24.25 of the manual)
 /// \pre no worker runs
 void seed( K k , T x )
  requires( ! Queue::bounded )
 {
  push( 0 , std::move( k ) , std::move( x ) );
  }

 /// pushes \f$ ( k , b , x ) \f$ as `seed( k , x )` above
 /// \pre no worker runs
 void seed( K k , Bound b , T x )
  requires Queue::bounded
 {
  push( 0 , std::move( k ) , std::move( b ) , std::move( x ) );
  }

 /// the least bound of the pairs that the worker \f$ i \f$ holds, its offer
 /// not yet claimed included, nothing if it holds none [see
 /// `StealablePriorityQueue::minBound()`]
 /// \pre \f$ i < p \f$
 ADS_LEVEL_TAG [[nodiscard]] std::optional< Bound >
 minBound( std::size_t i ) const
  requires Queue::bounded
 {
  ADS_PRE( i < workers() );
  return( f_w[ i ].q.minBound() );
  }

 /// the least key of the pairs that the worker \f$ i \f$ holds, its offer
 /// not yet claimed included, nothing if it holds none, for a frontier
 /// without bounds: a key, not a bound, which stands for the bound in the
 /// concept `WorkPool` [see
 /// `StealablePriorityQueue::minKey()`]; for the worker \f$ i \f$
 /// \pre \f$ i < p \f$
 ADS_LEVEL_TAG [[nodiscard]] std::optional< K > minBound( std::size_t i ) const
  requires( ! Queue::bounded )
 {
  ADS_PRE( i < workers() );
  return( f_w[ i ].q.minKey() );
  }

 /// the number of the pairs that the worker \f$ i \f$ holds, its offer
 /// not yet claimed included [see `StealablePriorityQueue::size()`]; for
 /// the worker \f$ i \f$
 /// \pre \f$ i < p \f$
 ADS_LEVEL_TAG [[nodiscard]] std::size_t size( std::size_t i ) const {
  ADS_PRE( i < workers() );
  return( f_w[ i ].q.size() );
  }

 /// whether `size( i )` is 0
 /// \pre \f$ i < p \f$
 [[nodiscard]] bool empty( std::size_t i ) const { return( size( i ) == 0 ); }

 /// the calls `f( e )` on all the pairs that the worker \f$ i \f$ holds,
 /// its heaps and its offer not yet claimed, removed (e.g., the queue
 /// pruned whole when its `minBound()` cannot improve the incumbent); their
 /// number; the next `pop( i )` then steals or ends
 /// \pre \f$ i < p \f$
 template< class F >
 ADS_LEVEL_TAG std::size_t drain( std::size_t i , F && f ) {
  ADS_PRE( i < workers() );
  const std::size_t n = f_w[ i ].q.drain( std::forward< F >( f ) );
  publish( i );
  return( n );
  }

 /// lets the worker \f$ i \f$ answer a thief in a long computation
 /// \pre \f$ i < p \f$
 ADS_LEVEL_TAG void serve( std::size_t i ) {
  ADS_PRE( i < workers() );
  f_w[ i ].q.serve();
  }

 /// the least pair of the queue of the worker \f$ i \f$, or of what it
 /// steals when its queue is empty; nothing when no worker holds a pair, or
 /// after `stop()`; the call ends the work of \f$ i \f$ on the pair that
 /// its previous call returned
 ///
 /// In pseudocode (beyond the book), \f$ C \f$ the counter of the workers
 /// at work and of the thieves trying, \f$ p \f$ at the start, and
 /// \f$ \mathcal{E} \f$ the event count of the frontier, which a step that
 /// brings \f$ C \f$ to 0, `stop()` and each store that makes a queue
 /// ready (an offer, or a second pair) notify:
 /// \f[
 /// \class{pseudocode}{\begin{array}{r@{\quad}l}
 /// 1 & \textbf{function}\ \mathrm{pop}( i ) \cr
 /// 2 & \quad e \gets \mathrm{pop}( Q_i );\ \textbf{if}\ e \ne
 ///     \textbf{nil}\ \textbf{then return}\ e \cr
 /// 3 & \quad C \gets C - 1\quad \triangleright\ i \text{ holds nothing}
 ///     \cr
 /// 4 & \quad \textbf{loop} \cr
 /// 5 & \qquad \textbf{if}\ \text{stopped}\ \textbf{or}\ C = 0
 ///     \ \textbf{then return nil} \cr
 /// 6 & \qquad v \gets \text{a worker} \ne i \text{ at random} \cr
 /// 7 & \qquad \textbf{if}\ v \text{ offers, or holds two pairs at least}
 ///     \ \textbf{then} \cr
 /// 8 & \qquad\quad C \gets C + 1 \cr
 /// 9 & \qquad\quad \textbf{if}\ \mathrm{steal}( Q_i , Q_v ) > 0
 ///     \ \textbf{then return}\ \mathrm{pop}( Q_i ) \cr
 /// 10 & \qquad\quad C \gets C - 1 \cr
 /// 11 & \qquad \textbf{if}\ \text{the policy is Spin, or the backoff}
 ///     \text{ spins}\ \textbf{then}\ \text{back off};\ \textbf{continue}
 ///     \cr
 /// 12 & \qquad \kappa \gets \mathrm{prepareWait}( \mathcal{E} ) \cr
 /// 13 & \qquad \textbf{if}\ \text{stopped, or } C = 0 \text{, or a}
 ///     \text{ queue } Q_v,\ v \ne i, \text{ offers, or holds two pairs}
 ///     \text{ at least with no thief hungry}\ \textbf{then} \cr
 /// 14 & \qquad\quad \mathrm{cancelWait}( \mathcal{E} , \kappa );
 ///     \ \text{back off} \cr
 /// 15 & \qquad \textbf{else}\ \mathrm{commitWait}( \mathcal{E} ,
 ///     \kappa );\ \text{reset the backoff}
 /// \end{array}}
 /// \f]
 /// An idle worker thus sleeps, under `IdlePolicy::PARK`, once its backoff
 /// yields and no queue can give it pairs before the next operation of its
 /// owner, and no notification is lost (Lemma 24.26 of the manual)
 /// \pre \f$ i < p \f$
 ADS_LEVEL_TAG std::optional< Entry > pop( std::size_t i );

 /// `pop( i )` with the victims of the steals chosen by `choose( i )`, a
 /// worker other than \f$ i \f$, or \f$ p \f$ (or \f$ i \f$) for one at
 /// random, called before each attempt (e.g., the worker of the least
 /// `peekBound()`); the bound (the key, with no bounds) of the pair
 /// returned is published for the `lastBound()` of the others; the
 /// termination as that of `pop( i )`, whatever the choices (Proposition
 /// 24.1 of the manual)
 /// \pre \f$ i < p \f$; `choose` does not throw
 template< class C >
 ADS_LEVEL_TAG std::optional< Entry > pop( std::size_t i , C && choose );

 /// the bound (the key, with no bounds) of the last pair that the worker
 /// \f$ v \f$ took by `pop( v , choose )`, nothing if it took none or if
 /// its queue looks empty to the hint of the thieves: a hint read with no
 /// order, which may be stale by the time it is used, so that a choice by
 /// it changes which victim is tried and never what a steal takes, and
 /// never torn, whatever the size of `Peek` (as `peekBound()`); any thread
 /// may call it
 /// \pre \f$ v < p \f$
 ADS_LEVEL_TAG [[nodiscard]] std::optional< Peek >
 lastBound( std::size_t v ) const
  requires std::is_trivially_copyable_v< Peek >
 {
  ADS_PRE( v < workers() );
  const Worker & w = f_w[ v ];
  if( ! ( w.hint.set.load( std::memory_order_relaxed ) && w.q.stealable() ) )
   return( std::nullopt );
  return( w.hint.v.load( std::memory_order_relaxed ) );
  }

 /// the least bound of the pairs that the worker \f$ v \f$ holds, its
 /// offer not yet claimed included, as \f$ v \f$ published it at the end
 /// of its last push, pop or drain (by `minBound()`), nothing if it held
 /// none then; read with no lock by an acquire load, so that a thief picks
 /// its victim, or a worker reads the bound of another, without waiting for
 /// \f$ v \f$: a load of an atomic when `std::atomic< Bound >` is free of
 /// locks, else of a seqlock that never returns a bound torn between two
 /// stores and never waits for an owner stopped in a store (Remark 24.2 of
 /// the manual) [see `detail::PublishedValue`]. It may be stale, but when
 /// \f$ v \f$ is in no operation of the frontier it is never above the
 /// least bound that \f$ v \f$ holds, and equal to it unless a thief has
 /// claimed the offer of \f$ v \f$ since (Proposition 24.2 of the
 /// manual); any thread may call it
 /// \pre \f$ v < p \f$
 ADS_LEVEL_TAG [[nodiscard]] std::optional< Bound >
 peekBound( std::size_t v ) const
  requires peekable
 {
  ADS_PRE( v < workers() );
  const Worker & w = f_w[ v ];
  if( ! w.least.set.load( std::memory_order_acquire ) )
   return( std::nullopt );
  return( w.least.v.load( std::memory_order_acquire ) );
  }

 /// ends the computation: from now on `pop()` returns nothing to every
 /// worker, the parked ones woken; any thread may call it
 void stop( void ) {
  f_stop.store( true , std::memory_order_release );
  f_ec.notify();
  }

 /// whether `stop()` was called
 [[nodiscard]] bool stopped( void ) const {
  return( f_stop.load( std::memory_order_acquire ) );
  }

 /// whether no worker holds a pair, i.e., \f$ C = 0 \f$
 [[nodiscard]] bool terminated( void ) const {
  return( f_active.load( std::memory_order_acquire ) == 0 );
  }

 /// the steals that succeeded, summed over the workers, exact when no
 /// worker runs
 [[nodiscard]] std::size_t steals( void ) const;

 /// what the idle workers do, given to the constructor
 [[nodiscard]] IdlePolicy idlePolicy( void ) const { return( f_idle ); }

 /// the times an idle worker went to sleep, summed over the workers, 0
 /// under `IdlePolicy::SPIN`; exact when no worker runs
 [[nodiscard]] std::size_t parks( void ) const;

 /// the band policy of the steals (since 0.2.0): a worker that holds pairs
 /// steals also, at the start of a pop, from the worker of the least bound
 /// that the others published (by `peekBound()`) when its own least bound
 /// exceeds that one by more than \f$ w \f$, i.e., when
 /// `bl( g + w , b )` for \f$ g \f$ the least bound of the others and
 /// \f$ b \f$ its own, so that the workers expand the pairs of a band of
 /// width \f$ w \f$ above the least bound instead of the worse pairs of
 /// their own queues. The test, \f$ O( p ) \f$ loads of the lines of the
 /// bounds, is made once every \f$ \mathit{period} \f$ pops, and after
 /// each steal that takes nothing it is spaced twice as much, up to
 /// \f$ 64 \cdot \mathit{period} \f$ pops (a backoff of the attempts,
 /// which a steal that takes pairs or a test that finds the worker within
 /// the band resets); a worker whose offer waits for a thief does not
 /// steal. Off by default, and again after `noBand()`; the termination
 /// is that of `pop( i )`, since a worker that steals so holds pairs
 /// \pre no worker runs; \f$ \mathit{period} \ge 1 \f$
 ADS_LEVEL_TAG void band( Bound w , std::size_t period = 64 )
  requires bandable
 {
  ADS_PRE( period >= 1 );
  f_band.emplace( std::move( w ) );
  f_bandPeriod = period;
  for( std::size_t i = 0 ; i < f_p ; ++i ) {
   f_w[ i ].bandWait = 0;
   f_w[ i ].bandGap = period;
   }
  }

 /// the band policy off, the default (since 0.2.0)
 /// \pre no worker runs
 void noBand( void ) { f_band.reset(); }

 /// the width \f$ w \f$ of the band policy, nothing if it is off (since
 /// 0.2.0)
 [[nodiscard]] std::optional< Bound > bandWidth( void ) const
  requires bandable
 {
  return( f_band );
  }

 /// the steals of the band policy that took pairs, summed over the
 /// workers, exact when no worker runs (since 0.2.0); they are also
 /// counted by `steals()`
 [[nodiscard]] std::size_t bandSteals( void ) const;

 /// the frontier ready for a run: \f$ C \f$ back to \f$ p \f$, the stop
 /// cleared and the bounds of `peekBound()` and `lastBound()` those of the
 /// pairs held now, so that a frontier serves a run after another, e.g.,
 /// an incremental search that seeds the next run with the pairs of
 /// `leftovers()`; `run()` calls it first, and so must a program that
 /// calls `pop()` from a run of its own (since 0.2.0)
 /// \pre no worker runs
 void reset( void );

 /// the calls \f$ f( i ) \f$ of the \f$ p \f$ workers by `ex.run( p , f )`,
 /// after `reset()`; the first exception of a call stops the others,
 /// through `stop()`, and is thrown again once all have returned
 /// \pre the executor runs \f$ p \f$ workers at the same time
 /// \pre a call returns, unless it throws, only after a `pop( i )` that
 /// returned nothing: a call that leaves with pairs in its queue (e.g., at
 /// a limit of nodes of its own) keeps \f$ C > 0 \f$, and the others wait
 /// forever; to stop early, a call calls `stop()`
 template< class E , class F >
 void run( E & ex , F && f );

 /// the calls `f( e )` on the pairs left in the queues, each taken back
 /// from its offer first, in increasing order of the keys in each queue;
 /// their number
 /// \pre no worker calls the frontier
 template< class F >
 std::size_t leftovers( F && f );

/*--------------------------------------------------------------------------*/
 private:
 /// a worker: its queue, its generator and its steals, on lines of their
 /// own
 /// the least bound of `peekBound()`, on a line of its own, published
 /// by the owner, nothing if the bounds are not trivially copyable; a
 /// plain atomic, or a seqlock where the atomic would take a lock [see
 /// `detail::PublishedValue`]
 struct alignas( kCacheLine ) LeastHint
 {
  detail::PublishedValue< Bound > v;  ///< the least bound published
  std::atomic< bool > set{ false };   ///< whether the queue held a pair
  };

 /// the hint of `lastBound()`, on a line of its own, nothing if the
 /// bounds are not trivially copyable; as `LeastHint`
 struct alignas( kCacheLine ) PeekHint
 {
  detail::PublishedValue< Peek > v;  ///< the bound of the last pair taken
  std::atomic< bool > set{ false };  ///< whether there is one
  };
 struct NoHint
 { };

 struct alignas( 2 * kCacheLine ) Worker
 {
  Queue q;          ///< the queue
  std::uint64_t x;  ///< the state of the generator of victims
  std::atomic< std::size_t > steals{ 0 };  ///< the steals that succeeded
  std::atomic< std::size_t > parks{ 0 };   ///< the sleeps when idle
  /// the steals of the band policy that succeeded
  std::atomic< std::size_t > bandSteals{ 0 };
  std::size_t bandWait = 0;  ///< the pops before the next test of the band
  std::size_t bandGap = 64;  ///< the pops between two tests
  /// the hint of `lastBound()`
  std::conditional_t< std::is_trivially_copyable_v< Peek > , PeekHint ,
		      NoHint >
    hint;
  /// the least bound of `peekBound()`
  std::conditional_t< peekable , LeastHint , NoHint > least;
  /// the worker of the orders less and bl, its draws from the seed
  Worker( const Less & less , const BdLess & bl , std::uint64_t seed )
      : q( less , bl ) , x( seed ) { }
  };

 /// a random number of 64 bits for the worker w (the splitmix64 of Steele
 /// et al.)
 static std::uint64_t next( Worker & w );

 /// the least bound of the queue of the worker i published for
 /// `peekBound()`, by the owner at the end of an operation; nothing if the
 /// bounds are not trivially copyable
 void publish( std::size_t i ) {
  if constexpr( peekable ) {
   Worker & w = f_w[ i ];
   if( const std::optional< Bound > b = w.q.minBound() ) {
    w.least.v.store( *b , std::memory_order_release );
    w.least.set.store( true , std::memory_order_release );
    }
   else
    w.least.set.store( false , std::memory_order_release );
   }
  else
   static_cast< void >( i );
  }

 /// the rest of `pop( i )` when the queue of \f$ i \f$ is empty, its offer
 /// taken back or claimed: the steals until the end, from the victims of
 /// `pick( w )`, \f$ w \f$ the worker \f$ i \f$
 template< class Pick >
 std::optional< Entry > idle( std::size_t i , Pick && pick );

 /// the test of the band policy of the worker \f$ i \f$, at the start of
 /// its pop, and its steal if the band is open
 void banded( std::size_t i )
  requires bandable;

 /// one worker out of the counter \f$ C \f$, the parked ones woken when
 /// it reaches 0
 void leave( void ) {
  if( f_active.fetch_sub( 1 , std::memory_order_acq_rel ) == 1 )
   f_ec.notify();
  }

 /// the sleep of the idle worker \f$ i \f$ until a notification, unless
 /// it sees a stop, \f$ C = 0 \f$ or a queue of another worker `ready()`,
 /// first with no announcement (which writes a shared line) and then once
 /// announced; whether it slept
 bool park( std::size_t i );

 std::size_t f_p;    ///< the number of the workers
 Worker * f_w;       ///< the workers, in a row
 IdlePolicy f_idle;  ///< what the idle workers do
 BdLess f_bl;        ///< the order of the bounds
 /// the width of the band policy, nothing if it is off
 std::optional< Bound > f_band;
 std::size_t f_bandPeriod = 64;  ///< the pops between two tests of the band
 /// the counter C
 alignas( 2 * kCacheLine ) std::atomic< std::int64_t > f_active;
 alignas( 2 * kCacheLine ) std::atomic< bool > f_stop{ false };  ///< stop
 EventCount f_ec;  ///< where the idle workers park, on lines of its own

 };  // end( class StealingFrontier )

/*--------------------------------------------------------------------------*/

}  // end( namespace ADS )

/*--------------------------------------------------------------------------*/
/*-------------------------- IMPLEMENTATION --------------------------------*/
/*--------------------------------------------------------------------------*/

#include "ADS/concurrent/impl/StealablePriorityQueue.tpp"

/*--------------------------------------------------------------------------*/

#endif /* StealablePriorityQueue.h included */

/*--------------------------------------------------------------------------*/
/*------------------- End File StealablePriorityQueue.h --------------------*/
/*--------------------------------------------------------------------------*/
