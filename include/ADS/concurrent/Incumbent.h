/*--------------------------------------------------------------------------*/
/*--------------------------- File Incumbent.h -----------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * The incumbent of a parallel search, beyond the book: the best value
 * found so far (the least, by default, or the greatest, by the order
 * `Better`), which many threads offer and every worker reads at each
 * pruning test, with a payload that goes with it (the node of a
 * branch-and-bound, the path of a search) and that is read once the
 * workers have been joined.
 *
 * How the value is held depends on its type V, and `kind` says which:
 * - `incumbent_kind::atomic`, when `std::atomic< V >` is always free of
 *   locks: an offer is a loop of compare-and-swap from a relaxed load,
 *   which stores \f$ v \f$ only while it is better than the value read,
 *   and a read is one relaxed load, wait-free;
 * - `incumbent_kind::seqlock`, when V is trivially copyable but its
 *   atomic would take a lock (e.g., 16 bytes on most targets): the
 *   offers store under the lock of the payload, one at a time, into the
 *   seqlock of `detail::PublishedValue` [see `StealablePriorityQueue.h`],
 *   whose single writer is then whoever holds the lock, and a read is a
 *   load of the seqlock, lock-free, which never returns a value torn
 *   between two stores and never waits for a writer stopped in a store;
 * - `incumbent_kind::locked`, for any other V (e.g., the rationals of an
 *   exact arithmetic): the value is read and written under the lock.
 * In the first two kinds an offer that is not better than a value read
 * returns at once, without the lock, so that the lock is taken once per
 * improvement at most, i.e., rarely.
 *
 * The value only improves: the values stored are a chain in which each is
 * better than the one before it, and the reads of one thread never go back
 * in it. A value read late is only worse than the current one, which in a
 * search prunes less and never wrongly, every value stored having been
 * achieved; this is why relaxed loads suffice to the readers, whose
 * termination is decided by the synchronization of the scheme (a counter,
 * a barrier, the join). The payload, of any type (a vector of decisions, a
 * node, a pointer), is changed by `f( payload )` of the offer, under the
 * lock, only when \f$ v \f$ is better than the value of the payload held,
 * kept apart from the shared value; once the workers have been joined, the
 * payload is therefore the one of the best value offered and the value is
 * that value ([Lemma 24.49](24-concurrent.md#lem-24-49) of the manual).
 *
 * The shared value has a line of cache to itself, and the lock, the value
 * of the payload and the payload start the next line, so that an offer
 * that takes the lock writes no line that the readers read but the one of
 * the value, and only when it improves it.
 *
 * The contracts [see `Contract.h`]: `Better` is a strict weak order;
 * `payload()` is called only when no offer runs (e.g., after the join of
 * the workers), or inside `locked()`; `reset()` runs with no other
 * operation.
 *
 * \see M. Herlihy, N. Shavit, The Art of Multiprocessor Programming,
 *      Morgan Kaufmann, 2008 (the loops of compare-and-swap)
 * \see H.-J. Boehm, Can seqlocks get along with programming language
 *      memory models?, Proceedings of MSPC 2012, 12-20, 2012,
 *      doi:10.1145/2247684.2247688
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

#ifndef __ADS_Incumbent
 #define __ADS_Incumbent
/* self-identification: #endif constant */

/*--------------------------------------------------------------------------*/
/*------------------------------ INCLUDES ----------------------------------*/
/*--------------------------------------------------------------------------*/

#include "ADS/Portable.h"
#include "ADS/concurrent/impl/PublishedValue.tpp"

#include <atomic>
#include <cstddef>
#include <functional>
#include <mutex>
#include <type_traits>
#include <utility>

/*--------------------------------------------------------------------------*/
/*--------------------------- NAMESPACE ------------------------------------*/
/*--------------------------------------------------------------------------*/

namespace ADS
{

/// how an `Incumbent` holds its value: an atomic free of locks, a seqlock
/// written under the lock, or a value under the lock
enum class incumbent_kind {
 atomic ,   ///< a `std::atomic` free of locks, read wait-free
 seqlock ,  ///< a seqlock, read lock-free, written under the lock
 locked    ///< a value read and written under the lock
 };

namespace detail
{

/// the payload of an `Incumbent` that has none
struct NoPayload
{ };

/// the kind of the value V of an `Incumbent`
template< class V >
[[nodiscard]] consteval incumbent_kind incumbentKind( void )
{
 if constexpr( ! std::is_trivially_copyable_v< V > )
  return( incumbent_kind::locked );
 else if constexpr( std::atomic< V >::is_always_lock_free )
  return( incumbent_kind::atomic );
 else
  return( incumbent_kind::seqlock );
 }

/// what holds the value V of an `Incumbent` of the kind k: V under the
/// lock
template< class V , incumbent_kind k >
struct IncumbentCell
{
 using type = V;  ///< a plain value
 };

/// what holds the value of the kind `atomic`
template< class V >
struct IncumbentCell< V , incumbent_kind::atomic >
{
 using type = std::atomic< V >;  ///< an atomic free of locks
 };

/// what holds the value of the kind `seqlock`
template< class V >
struct IncumbentCell< V , incumbent_kind::seqlock >
{
 using type = PublishedValue< V >;  ///< a seqlock
 };

}  // end( namespace detail )

/*--------------------------------------------------------------------------*/
/*--------------------------- CLASS Incumbent ------------------------------*/
/*--------------------------------------------------------------------------*/

/// the best value of a parallel search, offered by many threads and read by
/// all, with a payload changed under a lock only when the value improves
template< class V , class Payload = void , class Better = std::less< V > >
 requires( std::is_copy_constructible_v< V > &&
	   std::is_copy_assignable_v< V > )
class Incumbent
{

/*--------------------------------------------------------------------------*/
 public:
 using Value = V;  ///< the type of the values
 /// the type of the payload, `detail::NoPayload` if none
 using Held =
   std::conditional_t< std::is_void_v< Payload > , detail::NoPayload ,
		       Payload >;

 /// how the value is held [see `incumbent_kind`]
 static constexpr incumbent_kind kind = detail::incumbentKind< V >();

 /// whether there is a payload
 static constexpr bool carries = ! std::is_void_v< Payload >;

 /// the bytes of a line of cache
 static constexpr std::size_t kLine = 64;

 /// the incumbent of the value \f$ v \f$ (the worst of the search, e.g.,
 /// the infinity of a minimization), with the payload built by default
 explicit Incumbent( V v , Better better = Better() )
     : f_line( v , std::move( better ) ) , f_guard( v ) { }

 /// no copy, since the threads share it by its address
 Incumbent( const Incumbent & ) = delete;
 /// no copy, since the threads share it by its address
 Incumbent & operator=( const Incumbent & ) = delete;

 /// whether \f$ a \f$ is better than \f$ b \f$
 [[nodiscard]] bool better( const V & a , const V & b ) const {
  return( f_line.better( a , b ) );
  }

 /// the value: one relaxed load (`atomic`), a load of the seqlock
 /// (`seqlock`), or a read under the lock (`locked`); any thread may call
 /// it at any time, and the values that it returns to one thread never
 /// get worse
 [[nodiscard]] V value( void ) const {
  if constexpr( kind == incumbent_kind::atomic )
   return( f_line.v.load( std::memory_order_relaxed ) );
  else if constexpr( kind == incumbent_kind::seqlock )
   return( f_line.v.load( std::memory_order_acquire ) );
  else {
   std::lock_guard< std::mutex > g( f_guard.m );
   return( f_line.v );
   }
  }

 /// \f$ v \f$ offered, with no payload: stored if better than the value,
 /// and true then
 bool offer( const V & v )
  requires( ! carries )
 {
  return( offer( v , []( detail::NoPayload & ) { } ) );
  }

 /// \f$ v \f$ offered: stored if better than the value, and true then; the
 /// call `f( payload )` under the lock follows the store, if \f$ v \f$ is
 /// still better than the value of the payload held, which becomes
 /// \f$ v \f$. If `f` throws, the value stays \f$ v \f$, the value of the
 /// payload stays the one before, and the payload is as `f` left it
 ///
 /// In pseudocode (beyond the book), for the kind `atomic`, \f$ X \f$ the
 /// shared value, \f$ \tilde v \f$ the value of the payload \f$ P \f$ and
 /// \f$ L \f$ the lock:
 /// \f[
 /// \class{pseudocode}{\begin{array}{r@{\quad}l}
 /// 1 & \textbf{function}\ \mathrm{offer}( v , f ) \cr
 /// 2 & \quad c \gets X\quad \triangleright\ \text{relaxed} \cr
 /// 3 & \quad \textbf{loop} \cr
 /// 4 & \qquad \textbf{if}\ \textbf{not}\ \mathrm{better}( v , c )
 ///     \ \textbf{then return false} \cr
 /// 5 & \qquad \textbf{if}\ \mathrm{CAS}( X , c , v )\ \textbf{then break}
 ///     \quad \triangleright\ \text{relaxed; } c \gets X \text{ if it fails}
 ///     \cr
 /// 6 & \quad \textbf{if}\ \text{there is a payload}\ \textbf{then} \cr
 /// 7 & \qquad \mathrm{lock}( L ) \cr
 /// 8 & \qquad \textbf{if}\ \mathrm{better}( v , \tilde v )\ \textbf{then}
 ///     \ f( P );\ \tilde v \gets v \cr
 /// 9 & \qquad \mathrm{unlock}( L ) \cr
 /// 10 & \quad \textbf{return true}
 /// \end{array}}
 /// \f]
 /// For the kinds `seqlock` and `locked`, lines 2-5 become a test of
 /// \f$ v \f$ against a load of \f$ X \f$ without the lock (for the kind
 /// `seqlock` only), then the lock, a test of \f$ v \f$ against
 /// \f$ X \f$ under it, and the store of \f$ v \f$ (by the seqlock, or as
 /// a plain value); line 8 follows under the same lock, its test always
 /// true
 template< class F >
 bool offer( const V & v , F && f ) {
  if constexpr( kind == incumbent_kind::atomic ) {
   V c = f_line.v.load( std::memory_order_relaxed );
   do
    if( ! f_line.better( v , c ) )
     return( false );
   while( ! f_line.v.compare_exchange_weak( c , v , std::memory_order_relaxed ,
					    std::memory_order_relaxed ) );
   if constexpr( carries )
    record( v , std::forward< F >( f ) );
   return( true );
   }
  else {
   if constexpr( kind == incumbent_kind::seqlock )
    if( ! f_line.better( v , value() ) )
     return( false );  // not better than a value read, no lock
   return( store( v , std::forward< F >( f ) ) );
   }
  }

 /// the call `f( payload )` under the lock, and what it returns: for what
 /// a search records with no improvement (e.g., the incumbent of an
 /// iteration of an anytime search)
 template< class F >
 decltype( auto ) locked( F && f )
  requires carries
 {
  std::lock_guard< std::mutex > g( f_guard.m );
  return( std::forward< F >( f )( f_guard.p ) );
  }

 /// the payload, that of the best value offered with a payload once every
 /// offer has returned
 /// \pre no offer runs (e.g., the workers have been joined)
 [[nodiscard]] Held & payload( void ) noexcept
  requires carries
 {
  return( f_guard.p );
  }

 /// the payload, as above
 /// \pre no offer runs
 [[nodiscard]] const Held & payload( void ) const noexcept
  requires carries
 {
  return( f_guard.p );
  }

 /// the value set to \f$ v \f$, and that of the payload, the payload kept
 /// (e.g., between the iterations of a search)
 /// \pre no other operation runs
 void reset( const V & v ) {
  if constexpr( kind == incumbent_kind::atomic )
   f_line.v.store( v , std::memory_order_relaxed );
  else if constexpr( kind == incumbent_kind::seqlock )
   f_line.v.store( v , std::memory_order_release );
  else
   f_line.v = v;
  f_guard.pv = v;
  }

/*--------------------------------------------------------------------------*/
 private:
 /// the shared value and the order, on a line of their own, which only
 /// an improvement writes
 struct alignas( kLine ) Line
 {
  /// the value, an atomic, a seqlock or a plain value
  typename detail::IncumbentCell< V , kind >::type v;
  ADS_NO_UNIQUE_ADDRESS Better better;  ///< the order of the values
  /// the line of the value \f$ x \f$
  Line( const V & x , Better b )
   requires( kind != incumbent_kind::seqlock )
      : v( x ) , better( std::move( b ) ) { }
  /// the line of the value \f$ x \f$, stored into the seqlock
  Line( const V & x , Better b )
   requires( kind == incumbent_kind::seqlock )
      : better( std::move( b ) ) {
   v.store( x , std::memory_order_relaxed );
   }
  };

 /// the lock, the value of the payload and the payload, from the next line
 struct alignas( kLine ) Guard
 {
  mutable std::mutex m;  ///< the lock of the writers and of the payload
  V pv;                  ///< the value of the payload
  Held p{};              ///< the payload
  /// the guard of the value \f$ v \f$
  explicit Guard( const V & x ) : pv( x ) { }
  };

 /// \f$ v \f$ stored if better than the value, and then the payload
 /// recorded, under the lock (the kinds `seqlock` and `locked`); whether
 /// \f$ v \f$ was better
 template< class F >
 ADS_NOINLINE bool store( const V & v , F && f ) {
  std::lock_guard< std::mutex > g( f_guard.m );
  if constexpr( kind == incumbent_kind::seqlock ) {
   if( ! f_line.better( v , f_line.v.load( std::memory_order_relaxed ) ) )
    return( false );
   f_line.v.store( v , std::memory_order_release );
   }
  else {
   if( ! f_line.better( v , f_line.v ) )
    return( false );
   f_line.v = v;
   }
  if constexpr( carries ) {
   std::forward< F >( f )( f_guard.p );
   f_guard.pv = v;
   }
  return( true );
  }

 /// the payload recorded for \f$ v \f$, stored by a compare-and-swap,
 /// under the lock, if \f$ v \f$ is better than its value (the kind
 /// `atomic`)
 template< class F >
 ADS_COLD_PATH void record( const V & v , F && f ) {
  std::lock_guard< std::mutex > g( f_guard.m );
  if( f_line.better( v , f_guard.pv ) ) {
   std::forward< F >( f )( f_guard.p );
   f_guard.pv = v;
   }
  }

 Line f_line;    ///< the shared value and the order
 Guard f_guard;  ///< the lock and the payload

 };  // end( class Incumbent )

/*--------------------------------------------------------------------------*/

}  // end( namespace ADS )

/*--------------------------------------------------------------------------*/

#endif /* Incumbent.h included */

/*--------------------------------------------------------------------------*/
/*-------------------------- End File Incumbent.h --------------------------*/
/*--------------------------------------------------------------------------*/
