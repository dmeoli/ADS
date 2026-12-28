/*--------------------------------------------------------------------------*/
/*---------------------------- File MinBoard.h -----------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * A board of the least keys of \f$ p \f$ threads, beyond the book: each
 * thread \f$ i \f$ owns a slot, where `publish( i , k )` writes its key
 * \f$ k \f$ (e.g., the least \f$ f \f$ of the OPEN list of a worker of a
 * parallel search), and any thread reads by `min()` the least of the
 * slots (the bound that the workers compare their own with). The slots are
 * atomic words on lines of cache of their own, so that a publish writes
 * one line that no other slot shares, and `publish()` stores only when the
 * key changes, so that a worker whose key stays leaves its line in the
 * caches of the readers; every access is relaxed, with no read-modify-write
 * and no fence, so that a publish costs a load and at most a store, and a
 * `min()` \f$ p \f$ loads.
 *
 * The board gives coherence only. Each slot has one writer, its owner, and
 * a modification order, that of its publishes; a read of a slot reads one
 * of its values, not older than any value of the slot whose publish
 * happens before the read (in particular, the last one of the reader
 * itself, if it is the owner), and two reads of one slot by one thread
 * never read the second older than the first. `min()` returns the least of
 * the \f$ p \f$ values that it reads, one per slot and not at the same
 * time, so that it need not be the least of the slots at any instant; when
 * the keys of each slot only decrease (or only grow), the value returned
 * lies between the least key of the board at the end of the call and that
 * at its start (resp. the reverse), and the values returned to one thread
 * only decrease (resp. grow). The relaxed accesses order nothing else: a
 * thread that reads \f$ k \f$ in a slot does not see by that read the writes
 * that the owner made before publishing it, which need their own
 * synchronization (see \ref theory_concurrent_board).
 *
 * A board whose slots also grow keeps them by `raise( i , k )` (since
 * 0.2.0), whose readers want a bound that holds at one moment rather than
 * the least of values read at different ones: e.g., the slot of a worker
 * of a parallel branch-and-bound, at most the bound of every node that the
 * worker covers, lowered at once when the worker takes a node and raised
 * only once the nodes it no longer counts are covered by another slot.
 * `raise()` lowers a slot, or keeps its key, by a release store, and
 * raises it between two read-modify-writes of a word of the board that
 * counts the raises running (its low half) and those ended (its high
 * half); `consistentMin()` reads that word, by an acquire load, before and
 * after its acquire loads of the slots, and returns the least key read
 * only if no raise ran in between, nothing otherwise. With the slots
 * written by `raise()` alone, a value returned is at most the least key
 * that each slot held when the call began, and so a lower bound on every
 * node covered then (see \ref theory_concurrent_board). A publish that
 * lowers costs one store, as before; a raise two read-modify-writes on the
 * line of the word, and `consistentMin()` two loads of that line more
 * than `min()`.
 *
 * A key \f$ K \f$ that no atomic word holds without a lock (e.g., a pair
 * of 16 bytes on a processor without a compare-and-swap of 16 bytes) is
 * kept in slots of plain memory under one lock of the board (since 0.2.0):
 * every operation then takes the lock, `min()` and `consistentMin()` return
 * the exact least key of the board at the moment of the lock, and
 * `lockFree` is false.
 *
 * The contracts [see `Contract.h`]: \f$ p \ge 1 \f$; a slot \f$ i < p \f$
 * is written only by one thread at a time (its owner); `reset()` runs with
 * no other operation.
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

#ifndef __ADS_MinBoard
 #define __ADS_MinBoard
/* self-identification: #endif constant */

/*--------------------------------------------------------------------------*/
/*------------------------------ INCLUDES ----------------------------------*/
/*--------------------------------------------------------------------------*/

#include "ADS/Contract.h"
#include "ADS/Portable.h"
#include "ADS/memory/Prefetch.h"

#include <atomic>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory>
#include <mutex>
#include <optional>
#include <type_traits>

/*--------------------------------------------------------------------------*/
/*--------------------------- NAMESPACE ------------------------------------*/
/*--------------------------------------------------------------------------*/

namespace ADS
{

/*--------------------------------------------------------------------------*/
/*---------------------------- CLASS MinBoard ------------------------------*/
/*--------------------------------------------------------------------------*/

/// the least of the keys of \f$ p \f$ threads, one slot of a line of cache
/// per thread, published and read by relaxed accesses, raised under a word
/// of the raises; under one lock for keys without a lock-free atomic
template< class K >
 requires( std::totally_ordered< K > && std::is_trivially_copyable_v< K > )
class MinBoard
{

/*--------------------------------------------------------------------------*/
 public:
 using Key = K;  ///< the type of the keys

 /// the bytes of a slot, a line of cache
 static constexpr std::size_t kLine = kCacheLine;

 /// whether the slots are atomic words without locks; else they are plain
 /// keys under one lock of the board (since 0.2.0)
 static constexpr bool lockFree = std::atomic< K >::is_always_lock_free;

 /// the board of \f$ p \f$ slots, each holding \f$ k \f$ (by default the
 /// largest key, which no published key is above)
 /// \pre \f$ p \ge 1 \f$
 ADS_LEVEL_TAG explicit MinBoard( std::size_t p ,
				  K k = std::numeric_limits< K >::max() )
     : f_p( p ) , f_s( new Slot[ p ] ) {
  ADS_PRE( p >= 1 );
  for( std::size_t i = 0 ; i < p ; ++i )
   put< std::memory_order_relaxed >( f_s[ i ] , k );
  }

 /// the number \f$ p \f$ of the slots
 [[nodiscard]] std::size_t size( void ) const { return( f_p ); }

 /// \f$ k \f$ in the slot \f$ i \f$, by a relaxed store made only if the
 /// slot holds another key, read by a relaxed load
 ///
 /// In pseudocode (beyond the book):
 /// \f[
 /// \class{pseudocode}{\begin{array}{r@{\quad}l}
 /// 1 & \textbf{procedure}\ \mathrm{publish}( i , k ) \cr
 /// 2 & \quad \textbf{if}\ S[ i ] \ne k\ \textbf{then}\ S[ i ] \gets k
 ///     \quad \triangleright\ \text{relaxed, the line written only then}
 /// \end{array}}
 /// \f]
 /// \pre \f$ i < p \f$; the caller is the only writer of the slot
 ADS_LEVEL_TAG void publish( std::size_t i , K k ) {
  ADS_PRE( i < f_p );
  if constexpr( lockFree ) {
   std::atomic< K > & s = f_s[ i ].k;
   if( s.load( std::memory_order_relaxed ) != k )
    s.store( k , std::memory_order_relaxed );
   }
  else {
   const std::lock_guard< std::mutex > g( f_m.m );
   f_s[ i ].k = k;
   }
  }

 /// \f$ k \f$ in the slot \f$ i \f$, for `consistentMin()` (since 0.2.0):
 /// a key not above that of the slot by a release store (none if the key
 /// stays), a key above it between the begin and the end of a raise on the
 /// word \f$ R \f$ of the raises, read-modify-writes whose end is a
 /// release; whether the slot was raised
 ///
 /// In pseudocode (beyond the book), \f$ E = 2^{32} \f$ the unit of the
 /// raises ended:
 /// \f[
 /// \class{pseudocode}{\begin{array}{r@{\quad}l}
 /// 1 & \textbf{function}\ \mathrm{raise}( i , k ) \cr
 /// 2 & \quad \textbf{if}\ k \le S[ i ]\ \textbf{then}\ \textbf{if}\ k \ne
 ///     S[ i ]\ \textbf{then}\ S[ i ] \gets k\quad \triangleright
 ///     \ \text{release};\ \textbf{return false} \cr
 /// 3 & \quad R \gets R + 1\quad \triangleright\ \text{a raise begins,}
 ///     \text{ relaxed} \cr
 /// 4 & \quad S[ i ] \gets k\quad \triangleright\ \text{release} \cr
 /// 5 & \quad R \gets R + E - 1\quad \triangleright\ \text{and ends,}
 ///     \text{ release} \cr
 /// 6 & \quad \textbf{return true}
 /// \end{array}}
 /// \f]
 /// \pre \f$ i < p \f$; the caller is the only writer of the slot
 ADS_LEVEL_TAG bool raise( std::size_t i , K k ) {
  ADS_PRE( i < f_p );
  if constexpr( lockFree ) {
   std::atomic< K > & s = f_s[ i ].k;
   const K c = s.load( std::memory_order_relaxed );
   if( ! ( c < k ) ) {
    if( c != k )
     s.store( k , std::memory_order_release );
    return( false );
    }
   f_raise.n.fetch_add( 1 , std::memory_order_relaxed );
   s.store( k , std::memory_order_release );
   f_raise.n.fetch_add( kEnded - 1 , std::memory_order_release );
   return( true );
   }
  else {
   const std::lock_guard< std::mutex > g( f_m.m );
   const bool up = f_s[ i ].k < k;
   f_s[ i ].k = k;
   return( up );
   }
  }

 /// the key of the slot \f$ i \f$, by a relaxed load
 /// \pre \f$ i < p \f$
 ADS_LEVEL_TAG [[nodiscard]] K at( std::size_t i ) const {
  ADS_PRE( i < f_p );
  if constexpr( lockFree )
   return( f_s[ i ].k.load( std::memory_order_relaxed ) );
  else {
   const std::lock_guard< std::mutex > g( f_m.m );
   return( f_s[ i ].k );
   }
  }

 /// the least of the keys read in the slots, one relaxed load each: a
 /// value of each slot not older than those that happen before the call,
 /// not a snapshot of the board
 ///
 /// In pseudocode (beyond the book):
 /// \f[
 /// \class{pseudocode}{\begin{array}{r@{\quad}l}
 /// 1 & \textbf{function}\ \mathrm{min}() \cr
 /// 2 & \quad m \gets S[ 0 ] \cr
 /// 3 & \quad \textbf{for}\ i \gets 1\ \textbf{to}\ p - 1\ \textbf{do}
 ///     \ m \gets \min( m , S[ i ] )\quad \triangleright\ \text{relaxed} \cr
 /// 4 & \quad \textbf{return}\ m
 /// \end{array}}
 /// \f]
 [[nodiscard]] K min( void ) const {
  if constexpr( lockFree )
   return( least< std::memory_order_relaxed >() );
  else {
   const std::lock_guard< std::mutex > g( f_m.m );
   return( least< std::memory_order_relaxed >() );
   }
  }

 /// the least of the keys read in the slots by acquire loads, between two
 /// loads of the word \f$ R \f$ of the raises, or nothing if a raise ran
 /// in between (since 0.2.0): with the slots written by `raise()`, a value
 /// returned is at most the key that each slot held when the call began
 /// (\manual{24-concurrent,lem-24-51,Lemma 24.51} of the manual)
 ///
 /// In pseudocode (beyond the book):
 /// \f[
 /// \class{pseudocode}{\begin{array}{r@{\quad}l}
 /// 1 & \textbf{function}\ \mathrm{consistentMin}() \cr
 /// 2 & \quad r \gets R\quad \triangleright\ \text{acquire} \cr
 /// 3 & \quad \textbf{if}\ r \bmod E \ne 0\ \textbf{then return nil}
 ///     \quad \triangleright\ \text{a raise runs} \cr
 /// 4 & \quad m \gets \min_i S[ i ]\quad \triangleright\ \text{acquire}
 ///     \text{ loads} \cr
 /// 5 & \quad \textbf{if}\ R \ne r\ \textbf{then return nil} \cr
 /// 6 & \quad \textbf{return}\ m
 /// \end{array}}
 /// \f]
 [[nodiscard]] std::optional< K > consistentMin( void ) const {
  if constexpr( lockFree ) {
   const std::uint64_t r = f_raise.n.load( std::memory_order_acquire );
   if( ( r & ( kEnded - 1 ) ) != 0 )
    return( std::nullopt );
   const K m = least< std::memory_order_acquire >();
   if( f_raise.n.load( std::memory_order_relaxed ) != r )
    return( std::nullopt );
   return( m );
   }
  else {
   const std::lock_guard< std::mutex > g( f_m.m );
   return( least< std::memory_order_relaxed >() );
   }
  }

 /// the raises ended, for the statistics of a run (since 0.2.0); exact
 /// when no raise runs, 0 for the board under a lock
 [[nodiscard]] std::uint64_t raises( void ) const {
  if constexpr( lockFree )
   return( f_raise.n.load( std::memory_order_relaxed ) >> 32 );
  else
   return( 0 );
  }

 /// every slot set to \f$ k \f$
 /// \pre no other thread accesses the board
 void reset( K k = std::numeric_limits< K >::max() ) {
  for( std::size_t i = 0 ; i < f_p ; ++i )
   put< std::memory_order_relaxed >( f_s[ i ] , k );
  }

/*--------------------------------------------------------------------------*/
 private:
 /// a slot on a line of its own: an atomic word, or a plain key under the
 /// lock of the board
 struct alignas( kLine ) Slot
 {
  std::conditional_t< lockFree , std::atomic< K > , K > k;  ///< the key
  };

 static_assert( sizeof( Slot ) % kLine == 0 );

 /// the word of the raises on a line of its own
 struct alignas( kLine ) Raises
 {
  std::atomic< std::uint64_t > n{ 0 };  ///< ended from bit 32, running below
  };

 /// the lock of a board of keys without a lock-free atomic, nothing else
 struct Lock
 {
  mutable std::mutex m;  ///< the lock
  };

 /// no lock
 struct NoLock
 { };

 /// the unit of the raises ended in the word of the raises
 static constexpr std::uint64_t kEnded = std::uint64_t( 1 ) << 32;

 /// k into the slot s, by a store of the order o
 template< std::memory_order o >
 static void put( Slot & s , K k ) {
  if constexpr( lockFree )
   s.k.store( k , o );
  else
   s.k = k;
  }

 /// the least key of the slots, by loads of the order o
 template< std::memory_order o >
 [[nodiscard]] K least( void ) const {
  // the bounds read once: an acquire load would make the compiler read
  // the members again at each slot
  const Slot * x = f_s.get();
  const Slot * const end = x + f_p;
  if constexpr( lockFree ) {
   K m = x->k.load( o );
   while( ++x != end ) {
    const K y = x->k.load( o );
    if( y < m )
     m = y;
    }
   return( m );
   }
  else {
   K m = x->k;
   while( ++x != end )
    if( x->k < m )
     m = x->k;
   return( m );
   }
  }

 std::size_t f_p;                ///< the slots
 std::unique_ptr< Slot[] > f_s;  ///< the slots, on lines of their own
 Raises f_raise;                 ///< the raises
 /// the lock, for keys without a lock-free atomic
 ADS_NO_UNIQUE_ADDRESS std::conditional_t< lockFree , NoLock , Lock > f_m;

 };  // end( class MinBoard )

/*--------------------------------------------------------------------------*/

}  // end( namespace ADS )

/*--------------------------------------------------------------------------*/

#endif /* MinBoard.h included */

/*--------------------------------------------------------------------------*/
/*-------------------------- End File MinBoard.h ---------------------------*/
/*--------------------------------------------------------------------------*/
