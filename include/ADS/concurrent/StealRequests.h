/*--------------------------------------------------------------------------*/
/*-------------------------- File StealRequests.h --------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * The requests of the steals of \f$ p \f$ workers whose work no other
 * thread can take by itself (e.g., the stack of the frames of a recursive
 * branch-and-bound, which only its owner walks), beyond the book, since
 * 0.2.0: a thief asks a victim, the victim, at its next polling point,
 * claims the request, puts its answer (e.g., the next child of its lowest
 * frame) into the place of the thief, and answers; the thief waits for the
 * answer or withdraws its request while it is not yet claimed. It is the
 * receiver-initiated scheme of the private deques of Acar, Charguéraud and
 * Rainey, with the request of each victim in one atomic word, 0 when none,
 * \f$ t + 1 \f$ when asked by the thief \f$ t \f$, and a value of its own
 * while the victim answers.
 *
 * `ask( t , v )` is a compare-and-swap of the word of \f$ v \f$ from 0 to
 * \f$ t + 1 \f$, `claim( v )` one from \f$ t + 1 \f$ to the claim, so that
 * of a withdrawal (the compare-and-swap from \f$ t + 1 \f$ back to 0) and
 * a claim exactly one succeeds; `reply( v , t )` raises the flag of the
 * thief by a release store and frees the word of \f$ v \f$ by another, and
 * `answered( t )` reads the flag by an acquire load, so that the thief sees
 * the answer that the victim wrote before it replied. A victim that polls
 * reads its word by a relaxed load and takes no read-modify-write when no
 * thief asked (see \ref theory_concurrent_pools). Each word of the victims
 * and each flag with the place of a thief is on lines of its own.
 *
 * The contracts [see `Contract.h`]: \f$ p \ge 1 \f$; a thief has one
 * request at a time, does not ask itself, and reads its answer only after
 * `answered( t )` returned true, then calls `collect( t )`; `claim( v )`,
 * `decline( v )` and `reply( v , t )` are called by \f$ v \f$ alone, the
 * last only after a claim that returned \f$ t \f$; the place of a thief is
 * accessed by the victim that claimed its request, between the claim and
 * the reply, and by the thief, between `answered( t )` and its next
 * request, which orders its accesses before those of the next victim.
 *
 * \see U. A. Acar, A. Charguéraud, M. Rainey, Scheduling parallel programs
 *      by work stealing with private deques, ACM SIGPLAN Symposium on
 *      Principles and Practice of Parallel Programming (PPoPP), 219-228,
 *      2013, doi:10.1145/2442516.2442538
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

#ifndef __ADS_StealRequests
 #define __ADS_StealRequests
/* self-identification: #endif constant */

/*--------------------------------------------------------------------------*/
/*------------------------------ INCLUDES ----------------------------------*/
/*--------------------------------------------------------------------------*/

#include "ADS/Contract.h"
#include "ADS/memory/Prefetch.h"

#include <atomic>
#include <cstddef>
#include <memory>
#include <optional>

/*--------------------------------------------------------------------------*/
/*--------------------------- NAMESPACE ------------------------------------*/
/*--------------------------------------------------------------------------*/

namespace ADS
{

/*--------------------------------------------------------------------------*/
/*-------------------------- CLASS StealRequests ---------------------------*/
/*--------------------------------------------------------------------------*/

/// the requests of the steals of \f$ p \f$ workers, a word per victim and a
/// flag with the place of the answer per thief, on lines of their own
template< class A >
class StealRequests
{

/*--------------------------------------------------------------------------*/
 public:
 using Answer = A;  ///< the type of the answers

 /// the \f$ p \f$ workers, with no request and with the answers \f$ A() \f$
 /// \pre \f$ p \ge 1 \f$
 ADS_LEVEL_TAG explicit StealRequests( std::size_t p )
     : f_p( p ) , f_v( new Victim[ p ] ) , f_t( new Thief[ p ] ) {
  ADS_PRE( p >= 1 );
  }

 /// the number \f$ p \f$ of the workers
 [[nodiscard]] std::size_t workers( void ) const { return( f_p ); }

 /// the request of the thief \f$ t \f$ to the victim \f$ v \f$, by a
 /// compare-and-swap of the word of \f$ v \f$ from 0 to \f$ t + 1 \f$;
 /// whether it was made (false if \f$ v \f$ has a request already)
 ///
 /// In pseudocode (beyond the book), \f$ Q_v \f$ the word of \f$ v \f$,
 /// \f$ \bot \f$ the claim and \f$ F_t \f$ the flag of \f$ t \f$:
 /// \f[
 /// \class{pseudocode}{\begin{array}{r@{\quad}l}
 /// 1 & \textbf{function}\ \mathrm{ask}( t , v ) \cr
 /// 2 & \quad \textbf{return}\ \mathrm{CAS}( Q_v , 0 , t + 1 )\quad
 ///     \triangleright\ \text{acquire and release} \cr
 /// 3 & \textbf{function}\ \mathrm{claim}( v ) \cr
 /// 4 & \quad r \gets Q_v\quad \triangleright\ \text{relaxed} \cr
 /// 5 & \quad \textbf{if}\ r \in \{ 0 , \bot \}\ \textbf{or not}
 ///     \ \mathrm{CAS}( Q_v , r , \bot )\ \textbf{then return nil} \cr
 /// 6 & \quad \textbf{return}\ r - 1 \cr
 /// 7 & \textbf{procedure}\ \mathrm{reply}( v , t ) \cr
 /// 8 & \quad F_t \gets \textbf{true};\ Q_v \gets 0\quad \triangleright
 ///     \ \text{release, both} \cr
 /// 9 & \textbf{function}\ \mathrm{withdraw}( t , v ) \cr
 /// 10 & \quad \textbf{return}\ \mathrm{CAS}( Q_v , t + 1 , 0 )
 /// \end{array}}
 /// \f]
 /// \pre \f$ t , v < p \f$, \f$ t \ne v \f$; \f$ t \f$ has no other
 /// request
 ADS_LEVEL_TAG bool ask( std::size_t t , std::size_t v ) {
  ADS_PRE( ( t < f_p ) && ( v < f_p ) && ( t != v ) );
  std::size_t z = 0;
  return( f_v[ v ].q.compare_exchange_strong(
    z , t + 1 , std::memory_order_acq_rel , std::memory_order_relaxed ) );
  }

 /// whether a thief asked \f$ v \f$ and its request is not claimed, by a
 /// relaxed load: the poll of the victim, which writes nothing
 /// \pre \f$ v < p \f$
 ADS_LEVEL_TAG [[nodiscard]] bool asked( std::size_t v ) const {
  ADS_PRE( v < f_p );
  const std::size_t r = f_v[ v ].q.load( std::memory_order_relaxed );
  return( ( r != 0 ) && ( r != kClaimed ) );
  }

 /// the thief whose request to \f$ v \f$ the victim claims, by a
 /// compare-and-swap, nothing if none asked or it withdrew first; the
 /// victim then writes `answer( t )` and calls `reply( v , t )`
 /// \pre \f$ v < p \f$, called by \f$ v \f$
 ADS_LEVEL_TAG [[nodiscard]] std::optional< std::size_t >
 claim( std::size_t v ) {
  ADS_PRE( v < f_p );
  std::atomic< std::size_t > & q = f_v[ v ].q;
  std::size_t r = q.load( std::memory_order_relaxed );
  if( ( r == 0 ) || ( r == kClaimed ) ||
      ! q.compare_exchange_strong( r , kClaimed , std::memory_order_acq_rel ,
				   std::memory_order_relaxed ) )
   return( std::nullopt );
  return( r - 1 );
  }

 /// the place of the answer of the thief \f$ t \f$: written by the victim
 /// that claimed its request, before `reply()`, and read by \f$ t \f$
 /// after `answered( t )`
 /// \pre \f$ t < p \f$
 ADS_LEVEL_TAG [[nodiscard]] A & answer( std::size_t t ) {
  ADS_PRE( t < f_p );
  return( f_t[ t ].a );
  }

 /// the answer of the victim \f$ v \f$ to the thief \f$ t \f$ given: its
 /// flag raised, then the word of \f$ v \f$ freed, both by release stores
 /// \pre \f$ v , t < p \f$, called by \f$ v \f$ after a claim that
 /// returned \f$ t \f$
 ADS_LEVEL_TAG void reply( std::size_t v , std::size_t t ) {
  ADS_PRE( ( v < f_p ) && ( t < f_p ) );
  ADS_PRE( f_v[ v ].q.load( std::memory_order_relaxed ) == kClaimed );
  f_t[ t ].done.store( true , std::memory_order_release );
  f_v[ v ].q.store( 0 , std::memory_order_release );
  }

 /// the request to \f$ v \f$ claimed and answered with the place of its
 /// thief as it is (e.g., empty, when \f$ v \f$ has nothing to give);
 /// whether there was one
 /// \pre \f$ v < p \f$, called by \f$ v \f$
 bool decline( std::size_t v ) {
  if( const std::optional< std::size_t > t = claim( v ) ) {
   reply( v , *t );
   return( true );
   }
  return( false );
  }

 /// whether the request of \f$ t \f$ was answered, by an acquire load;
 /// once true, `answer( t )` holds what the victim wrote
 /// \pre \f$ t < p \f$
 ADS_LEVEL_TAG [[nodiscard]] bool answered( std::size_t t ) const {
  ADS_PRE( t < f_p );
  return( f_t[ t ].done.load( std::memory_order_acquire ) );
  }

 /// the answer of \f$ t \f$ read: its flag lowered for the next request
 /// \pre \f$ t < p \f$, called by \f$ t \f$ after `answered( t )`
 ADS_LEVEL_TAG void collect( std::size_t t ) {
  ADS_PRE( t < f_p );
  f_t[ t ].done.store( false , std::memory_order_relaxed );
  }

 /// the request of \f$ t \f$ to \f$ v \f$ withdrawn, by a compare-and-swap
 /// of the word of \f$ v \f$ from \f$ t + 1 \f$ to 0; whether it was (false
 /// if \f$ v \f$ claimed it first, whose answer \f$ t \f$ must then wait
 /// for)
 /// \pre \f$ t , v < p \f$, called by \f$ t \f$
 ADS_LEVEL_TAG bool withdraw( std::size_t t , std::size_t v ) {
  ADS_PRE( ( t < f_p ) && ( v < f_p ) );
  std::size_t r = t + 1;
  return( f_v[ v ].q.compare_exchange_strong( r , 0 ,
					      std::memory_order_acq_rel ,
					       std::memory_order_relaxed ) );
  }

/*--------------------------------------------------------------------------*/
 private:
 /// the claim of a request
 static constexpr std::size_t kClaimed = ~std::size_t( 0 );

 /// the word of the requests of a victim, on a line of its own
 struct alignas( kCacheLine ) Victim
 {
  std::atomic< std::size_t > q{ 0 };  ///< 0, the thief plus 1, or claimed
  };

 /// the flag and the place of a thief, on lines of their own
 struct alignas( kCacheLine ) Thief
 {
  std::atomic< bool > done{ false };  ///< whether the answer is there
  A a{};                              ///< the answer
  };

 std::size_t f_p;                  ///< the workers
 std::unique_ptr< Victim[] > f_v;  ///< the words of the victims
 std::unique_ptr< Thief[] > f_t;   ///< the flags and places of the thieves

 };  // end( class StealRequests )

/*--------------------------------------------------------------------------*/

}  // end( namespace ADS )

/*--------------------------------------------------------------------------*/

#endif /* StealRequests.h included */

/*--------------------------------------------------------------------------*/
/*------------------------ End File StealRequests.h ------------------------*/
/*--------------------------------------------------------------------------*/
