/*--------------------------------------------------------------------------*/
/*----------------------- File ConcurrentParetoMap.h -----------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * A map shared by threads from each key to the set of its labels that no
 * other label of the key dominates, beyond the book, since 0.2.0: the
 * dominance at the owner of a parallel branch-and-bound (the key the part
 * of a node that two nodes must share to be compared, e.g., the depth of a
 * knapsack, the labels their resource and value) and the sets of labels of
 * a search with many criteria in the manner of NAMOA*. The order is a
 * preorder \f$ \preceq \f$ given by `dom( a , b )`, true when \f$ a \f$ is at
 * least as good as \f$ b \f$ in every criterion (by default
 * `std::less_equal<>`, the minimum of a single criterion), and each set is
 * an antichain of it: `insert( k , l )` drops \f$ l \f$ if a label of
 * \f$ k \f$ dominates it (or equals it), and otherwise adds \f$ l \f$ and
 * removes the labels of \f$ k \f$ that \f$ l \f$ dominates, handing each to a
 * callback of the caller (e.g., to mark its node as pruned).
 *
 * The keys are spread over \f$ s \f$ shards, \f$ s \f$ a power of 2, by the
 * high bits of their hash multiplied by an odd constant (other bits than
 * those of the table of the shard), each shard a `DenseHashMap` from the
 * keys to vectors of labels [see `DenseHashMap.h`] under a lock of test and
 * test-and-set on a byte, on lines of its own; an operation takes the lock
 * of its shard once (one read-modify-write) and costs a search of the key
 * and a scan of its labels, \f$ O( 1 + m_k ) \f$ expected for the
 * \f$ m_k \f$ labels of the key, so that two threads contend only on keys
 * of one shard. Each operation is linearizable at the lock of its shard;
 * the number of the labels is the sum of counts of the shards, each a
 * store under the lock, read without it.
 *
 * The exception contract (since 0.2.0; see
 * \ref theory_concurrent_exceptions): the lock is taken and released by a
 * guard; an insertion whose allocation or copy of the label throws leaves
 * the set as it was; the moves of the labels and the callback of the labels
 * removed do not throw.
 *
 * The contracts [see `Contract.h`]: `dom` is a preorder; `clear()` runs with
 * no other operation.
 *
 * \see L. Mandow, J. L. Pérez de la Cruz, Multiobjective A* search with
 *      consistent heuristics, Journal of the ACM 57(5), 27:1-27:25, 2010,
 *      doi:10.1145/1754399.1754400
 * \see T. Ibaraki, The power of dominance relations in branch-and-bound
 *      algorithms, Journal of the ACM 24(2), 264-279, 1977,
 *      doi:10.1145/322003.322010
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

#ifndef __ADS_ConcurrentParetoMap
 #define __ADS_ConcurrentParetoMap
/* self-identification: #endif constant */

/*--------------------------------------------------------------------------*/
/*------------------------------ INCLUDES ----------------------------------*/
/*--------------------------------------------------------------------------*/

#include "ADS/Contract.h"
#include "ADS/concurrent/impl/Spin.tpp"
#include "ADS/dictionary/DenseHashMap.h"
#include "ADS/memory/Prefetch.h"

#include <atomic>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <memory>
#include <mutex>
#include <type_traits>
#include <utility>
#include <vector>

/*--------------------------------------------------------------------------*/
/*--------------------------- NAMESPACE ------------------------------------*/
/*--------------------------------------------------------------------------*/

namespace ADS
{

/*--------------------------------------------------------------------------*/
/*----------------------- CLASS ConcurrentParetoMap ------------------------*/
/*--------------------------------------------------------------------------*/

/// a map shared by threads from the keys to the antichains of their labels
/// under the preorder `Dom`, in shards under locks of a byte
template< class K , class L , class Dom = std::less_equal<> ,
	  class H = DefaultHash< K > , class Eq = std::equal_to< K > >
class ConcurrentParetoMap
{

 static_assert( std::is_nothrow_move_constructible_v< L > &&
		  std::is_nothrow_move_assignable_v< L > ,
		"the labels move without throwing" );

/*--------------------------------------------------------------------------*/
 public:
 using Key = K;    ///< the type of the keys
 using Label = L;  ///< the type of the labels

 /// the empty map of \f$ s \f$ shards at least (a power of 2, at least
 /// 1), with the preorder dom, the hash h and the equality eq of the keys
 explicit ConcurrentParetoMap( std::size_t s = 64 , Dom dom = Dom() ,
			       H h = H() ,
			       Eq eq = Eq() )
     : f_dom( std::move( dom ) ) , f_h( h ) ,
       f_k( int( std::bit_width( std::bit_ceil( s < 1 ? 1 : s ) ) ) - 1 ) ,
       f_s( new Shard[ std::size_t( 1 ) << f_k ] ) {
  for( std::size_t i = 0 ; i < shards() ; ++i )
   f_s[ i ].m = Map( 0 , h , eq );
  }

 /// no copy, since the threads share it by its address
 ConcurrentParetoMap( const ConcurrentParetoMap & ) = delete;
 /// no copy, since the threads share it by its address
 ConcurrentParetoMap & operator=( const ConcurrentParetoMap & ) = delete;

 /// the number \f$ s \f$ of the shards
 [[nodiscard]] std::size_t shards( void ) const {
  return( std::size_t( 1 ) << f_k );
  }

 /// the label l of the key k added, unless a label of k dominates it, and
 /// then the labels of k that l dominates removed, each handed to
 /// `dropped( a )` (which does not throw) before it goes; whether l was
 /// added
 ///
 /// In pseudocode (beyond the book), \f$ A_k \f$ the labels of \f$ k \f$:
 /// \f[
 /// \class{pseudocode}{\begin{array}{r@{\quad}l}
 /// 1 & \textbf{function}\ \mathrm{insert}( k , l ) \cr
 /// 2 & \quad \text{lock the shard of } k \cr
 /// 3 & \quad \textbf{if}\ \exists a \in A_k : a \preceq l\ \textbf{then
 ///     return false} \cr
 /// 4 & \quad A_k \gets \{ a \in A_k : l \not\preceq a \} \cup \{ l \}
 ///     \quad \triangleright\ \text{each } a \text{ removed handed to}
 ///     \text{ the caller} \cr
 /// 5 & \quad \textbf{return true}
 /// \end{array}}
 /// \f]
 template< class F >
 bool insert( const K & k , const L & l , F && dropped ) {
  Shard & s = shard( k );
  const std::lock_guard< detail::SpinLock > g( s.lock );
  std::vector< L > & A = *s.m.try_emplace( k ).first;
  for( const L & a : A )
   if( f_dom( a , l ) )
    return( false );
  A.push_back( l );  // the only step that may throw
  std::size_t j = 0;
  for( std::size_t i = 0 ; i + 1 < A.size() ; ++i )
   if( f_dom( l , A[ i ] ) )
    dropped( std::as_const( A[ i ] ) );
   else {
    if( j != i )
     A[ j ] = std::move( A[ i ] );
    ++j;
    }
  if( j + 1 != A.size() ) {
   A[ j ] = std::move( A.back() );
   s.n.store( s.n.load( std::memory_order_relaxed ) - ( A.size() - j - 2 ) ,
	      std::memory_order_relaxed );
   A.resize( j + 1 );
   }
  else
   s.n.store( s.n.load( std::memory_order_relaxed ) + 1 ,
	      std::memory_order_relaxed );
  return( true );
  }

 /// `insert( k , l , dropped )` with nothing done for the labels removed
 bool insert( const K & k , const L & l ) {
  return( insert( k , l , []( const L & ) noexcept { } ) );
  }

 /// whether a label of the key k dominates l (or equals it), i.e., whether
 /// `insert( k , l )` would drop it
 [[nodiscard]] bool dominated( const K & k , const L & l ) const {
  const Shard & s = shard( k );
  const std::lock_guard< detail::SpinLock > g( s.lock );
  if( const std::vector< L > * A = s.m.find( k ) )
   for( const L & a : *A )
    if( f_dom( a , l ) )
     return( true );
  return( false );
  }

 /// the calls `f( a )` on the labels of the key k, under the lock of its
 /// shard (f does not call the map); their number
 template< class F >
 std::size_t forEach( const K & k , F && f ) const {
  const Shard & s = shard( k );
  const std::lock_guard< detail::SpinLock > g( s.lock );
  const std::vector< L > * A = s.m.find( k );
  if( A == nullptr )
   return( 0 );
  for( const L & a : *A )
   f( a );
  return( A->size() );
  }

 /// the labels of the key k removed; their number
 std::size_t erase( const K & k ) {
  Shard & s = shard( k );
  const std::lock_guard< detail::SpinLock > g( s.lock );
  const std::vector< L > * A = s.m.find( k );
  if( A == nullptr )
   return( 0 );
  const std::size_t m = A->size();
  s.m.remove( k );
  s.n.store( s.n.load( std::memory_order_relaxed ) - m ,
	     std::memory_order_relaxed );
  return( m );
  }

 /// the number of the labels, a sum of the counts of the shards read
 /// without their locks: exact when no operation runs
 [[nodiscard]] std::size_t size( void ) const {
  std::size_t n = 0;
  for( std::size_t i = 0 ; i < shards() ; ++i )
   n += f_s[ i ].n.load( std::memory_order_relaxed );
  return( n );
  }

 /// whether `size()` is 0
 [[nodiscard]] bool empty( void ) const { return( size() == 0 ); }

 /// every key removed
 /// \pre no other thread accesses the map
 void clear( void ) {
  for( std::size_t i = 0 ; i < shards() ; ++i ) {
   f_s[ i ].m.clear();
   f_s[ i ].n.store( 0 , std::memory_order_relaxed );
   }
  }

/*--------------------------------------------------------------------------*/
 private:
 /// the table of a shard
 using Map = DenseHashMap< K , std::vector< L > , H , Eq >;

 /// a shard: its lock, its table and the count of its labels, on lines
 /// of their own
 struct alignas( kCacheLine ) Shard
 {
  mutable detail::SpinLock lock;      ///< the lock
  Map m;                              ///< the labels of its keys
  std::atomic< std::size_t > n{ 0 };  ///< the labels, a store under lock
  };

 /// the shard of the key k, by the high bits of its hash times an odd
 /// constant
 [[nodiscard]] Shard & shard( const K & k ) const {
  if( f_k == 0 )
   return( f_s[ 0 ] );
  const std::uint64_t x = std::uint64_t( f_h( k ) ) * 0xD6E8FEB86659FD93ull;
  return( f_s[ std::size_t( x >> ( 64 - f_k ) ) ] );
  }

 Dom f_dom;                       ///< the preorder of the labels
 H f_h;                           ///< the hash of the keys
 int f_k;                         ///< \f$ \log_2 s \f$
 std::unique_ptr< Shard[] > f_s;  ///< the shards

 };  // end( class ConcurrentParetoMap )

/*--------------------------------------------------------------------------*/

}  // end( namespace ADS )

/*--------------------------------------------------------------------------*/

#endif /* ConcurrentParetoMap.h included */

/*--------------------------------------------------------------------------*/
/*--------------------- End File ConcurrentParetoMap.h ---------------------*/
/*--------------------------------------------------------------------------*/
