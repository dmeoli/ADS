/*--------------------------------------------------------------------------*/
/*------------------------- File StealableRanges.h -------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * The ranges of positions of \f$ p \f$ workers, each taken from its front
 * by its owner and stolen by halves from its back by the others, beyond
 * the book, since 0.2.0: e.g., the units of an iteration of a parallel
 * IDA*, the roots of the subtrees below a frontier made once, dealt to the
 * workers in ranges and balanced by steals. The range
 * \f$ [ b , e ) \f$ of a worker is one atomic word of 64 bits on a line of
 * cache of its own, \f$ b \f$ in its high half and \f$ e \f$ in its low
 * one, so that each change of a range is one compare-and-swap of the word.
 * `take( w )` takes the position \f$ b \f$ of the range of \f$ w \f$, and
 * `steal( w , v )` takes the upper half
 * \f$ [ m , e ) \f$, \f$ m = e - \lceil ( e - b ) / 2 \rceil \f$, of the
 * range of \f$ v \f$, keeps \f$ m \f$ for itself and makes
 * \f$ [ m + 1 , e ) \f$ the range of \f$ w \f$; `claim( w )` takes, or
 * steals from the other workers in turn, starting at \f$ w + 1 \f$, and
 * returns nothing only when every range it read was empty. A position
 * leaves a range only by a compare-and-swap that removes it, and enters
 * another only by the store of a thief whose range is empty, which no
 * other thread changes: each position of the ranges is therefore claimed
 * by exactly one call (see \ref theory_concurrent_pools), and since a
 * position is claimed once and a range holds only positions not yet
 * claimed, a word never returns to a value that a slower thread read, so
 * that the compare-and-swap suffers no ABA. A take costs one load and one
 * compare-and-swap of the line of the owner, which the thieves touch only
 * when they steal; a steal costs one compare-and-swap on the line of the
 * victim and a store on that of the thief.
 *
 * The compare-and-swaps are acquire and release, the loads acquire and the
 * store of a thief release, so that what a worker writes before it makes a
 * range is seen by whoever claims a position of it (e.g., the items of the
 * positions, written by the thread that deals the ranges of the next
 * iteration). The positions are below \f$ 2^{32} \f$.
 *
 * The contracts [see `Contract.h`]: \f$ p \ge 1 \f$; \f$ b \le e < 2^{32}
 * \f$; `take( w )`, `steal( w , v )` and `claim( w )` are called by the
 * worker \f$ w \f$ alone, `steal( w , v )` with \f$ v \ne w \f$ and the
 * range of \f$ w \f$ empty; `assign()` and `deal()` run with no other
 * operation on the ranges they change.
 *
 * \see R. E. Korf, Depth-first iterative-deepening: an optimal admissible
 *      tree search, Artificial Intelligence 27(1), 97-109, 1985,
 *      doi:10.1016/0004-3702(85)90084-0
 * \see D. Hendler, N. Shavit, Non-blocking steal-half work queues, ACM
 *      Symposium on Principles of Distributed Computing (PODC), 280-289,
 *      2002, doi:10.1145/571825.571876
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

#ifndef __ADS_StealableRanges
 #define __ADS_StealableRanges
/* self-identification: #endif constant */

/*--------------------------------------------------------------------------*/
/*------------------------------ INCLUDES ----------------------------------*/
/*--------------------------------------------------------------------------*/

#include "ADS/Contract.h"
#include "ADS/Portable.h"
#include "ADS/memory/Prefetch.h"

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>

/*--------------------------------------------------------------------------*/
/*--------------------------- NAMESPACE ------------------------------------*/
/*--------------------------------------------------------------------------*/

namespace ADS
{

/*--------------------------------------------------------------------------*/
/*------------------------- CLASS StealableRanges --------------------------*/
/*--------------------------------------------------------------------------*/

/// the ranges of positions of \f$ p \f$ workers, one word of 64 bits on a
/// line of cache each, taken from the front by the owner and stolen by
/// halves from the back
class StealableRanges
{

/*--------------------------------------------------------------------------*/
 public:
 /// the largest end of a range, \f$ 2^{32} - 1 \f$
 static constexpr std::size_t kMaxEnd = 0xFFFFFFFFu;

 /// the \f$ p \f$ empty ranges
 /// \pre \f$ p \ge 1 \f$
 ADS_LEVEL_TAG explicit StealableRanges( std::size_t p )
     : f_p( p ) , f_r( new Range[ p ] ) {
  ADS_PRE( p >= 1 );
  }

 /// the number \f$ p \f$ of the workers
 [[nodiscard]] std::size_t workers( void ) const { return( f_p ); }

 /// \f$ [ b , e ) \f$ the range of the worker \f$ w \f$
 /// \pre \f$ w < p \f$, \f$ b \le e \le 2^{32} - 1 \f$; no other thread
 /// changes the range of \f$ w \f$
 ADS_LEVEL_TAG void assign( std::size_t w , std::size_t b , std::size_t e ) {
  ADS_PRE( w < f_p );
  ADS_PRE( ( b <= e ) && ( e <= kMaxEnd ) );
  f_r[ w ].r.store( pack( b , e ) , std::memory_order_release );
  }

 /// the positions \f$ [ 0 , n ) \f$ dealt to the workers in \f$ p \f$
 /// ranges of sizes that differ by one at most, the worker \f$ w \f$ the
 /// range \f$ [ \lfloor w n / p \rfloor , \lfloor ( w + 1 ) n / p \rfloor )
 /// \f$
 /// \pre \f$ n \le 2^{32} - 1 \f$; no other thread accesses the ranges
 ADS_LEVEL_TAG void deal( std::size_t n ) {
  ADS_PRE( n <= kMaxEnd );
  const std::uint64_t m = n , q = f_p;
  for( std::size_t w = 0 ; w < f_p ; ++w )
   assign( w , std::size_t( w * m / q ) , std::size_t( ( w + 1 ) * m / q ) );
  }

 /// the position at the front of the range of \f$ w \f$, removed by a
 /// compare-and-swap, nothing if the range is empty
 ///
 /// In pseudocode (beyond the book), \f$ R_w \f$ the word of the range of
 /// \f$ w \f$:
 /// \f[
 /// \class{pseudocode}{\begin{array}{r@{\quad}l}
 /// 1 & \textbf{function}\ \mathrm{take}( w ) \cr
 /// 2 & \quad \textbf{loop}\ [ b , e ) \gets R_w\quad \triangleright
 ///     \ \text{acquire} \cr
 /// 3 & \qquad \textbf{if}\ b \ge e\ \textbf{then return nil} \cr
 /// 4 & \qquad \textbf{if}\ \mathrm{CAS}( R_w , [ b , e ) , [ b + 1 , e ) )
 ///     \ \textbf{then return}\ b
 /// \end{array}}
 /// \f]
 /// \pre \f$ w < p \f$, called by \f$ w \f$
 ADS_LEVEL_TAG [[nodiscard]] std::optional< std::size_t >
 take( std::size_t w ) {
  ADS_PRE( w < f_p );
  std::atomic< std::uint64_t > & r = f_r[ w ].r;
  for( std::uint64_t x = r.load( std::memory_order_acquire ) ; ; ) {
   const std::uint64_t b = x >> 32 , e = x & kMaxEnd;
   if( b >= e )
    return( std::nullopt );
   if( r.compare_exchange_weak( x , ( ( b + 1 ) << 32 ) | e ,
				std::memory_order_acq_rel ,
				std::memory_order_acquire ) )
    return( std::size_t( b ) );
   }
  }

 /// the upper half \f$ [ m , e ) \f$ of the range of \f$ v \f$, removed
 /// by a compare-and-swap: the position \f$ m \f$ for \f$ w \f$, and
 /// \f$ [ m + 1 , e ) \f$ the range of \f$ w \f$; nothing if the range of
 /// \f$ v \f$ is empty
 ///
 /// In pseudocode (beyond the book):
 /// \f[
 /// \class{pseudocode}{\begin{array}{r@{\quad}l}
 /// 1 & \textbf{function}\ \mathrm{steal}( w , v ) \cr
 /// 2 & \quad \textbf{loop}\ [ b , e ) \gets R_v\quad \triangleright
 ///     \ \text{acquire} \cr
 /// 3 & \qquad \textbf{if}\ b \ge e\ \textbf{then return nil} \cr
 /// 4 & \qquad m \gets e - \lceil ( e - b ) / 2 \rceil \cr
 /// 5 & \qquad \textbf{if}\ \mathrm{CAS}( R_v , [ b , e ) , [ b , m ) )
 ///     \ \textbf{then}\ R_w \gets [ m + 1 , e );\ \textbf{return}\ m
 ///     \quad \triangleright\ \text{release}
 /// \end{array}}
 /// \f]
 /// \pre \f$ w , v < p \f$, \f$ v \ne w \f$, called by \f$ w \f$, whose
 /// range is empty
 ADS_LEVEL_TAG [[nodiscard]] std::optional< std::size_t >
 steal( std::size_t w , std::size_t v ) {
  ADS_PRE( ( w < f_p ) && ( v < f_p ) && ( v != w ) );
  ADS_PRE( remaining( w ) == 0 );
  std::atomic< std::uint64_t > & r = f_r[ v ].r;
  for( std::uint64_t x = r.load( std::memory_order_acquire ) ; ; ) {
   const std::uint64_t b = x >> 32 , e = x & kMaxEnd;
   if( b >= e )
    return( std::nullopt );
   const std::uint64_t m = e - ( e - b + 1 ) / 2;
   if( r.compare_exchange_weak( x , ( b << 32 ) | m ,
				std::memory_order_acq_rel ,
				std::memory_order_acquire ) ) {
    f_r[ w ].r.store( ( ( m + 1 ) << 32 ) | e , std::memory_order_release );
    Range & o = f_r[ w ];
    o.steals.store( o.steals.load( std::memory_order_relaxed ) + 1 ,
		    std::memory_order_relaxed );
    o.stolen.store( o.stolen.load( std::memory_order_relaxed ) + ( e - m ) ,
		    std::memory_order_relaxed );
    return( std::size_t( m ) );
    }
   }
  }

 /// a position for \f$ w \f$: taken from its range, or stolen from the
 /// ranges of the others in turn from \f$ w + 1 \f$; nothing if every
 /// range read was empty, which means that no position is left when no
 /// range is assigned at the same time
 /// \pre \f$ w < p \f$, called by \f$ w \f$
 ADS_LEVEL_TAG [[nodiscard]] std::optional< std::size_t >
 claim( std::size_t w ) {
  ADS_PRE( w < f_p );
  std::atomic< std::uint64_t > & r = f_r[ w ].r;
  for( std::uint64_t x = r.load( std::memory_order_acquire ) ; ; ) {
   const std::uint64_t b = x >> 32 , e = x & kMaxEnd;
   if( b >= e )
    break;  // the take of take( w ), without the test of its result
   if( r.compare_exchange_weak( x , ( ( b + 1 ) << 32 ) | e ,
				std::memory_order_acq_rel ,
				std::memory_order_acquire ) )
    return( std::optional< std::size_t >( std::size_t( b ) ) );
   }
  return( stealAny( w ) );
  }

 /// the positions left in the range of \f$ w \f$, by an acquire load: a
 /// hint while the workers run (e.g., of the victim to try first)
 /// \pre \f$ w < p \f$
 ADS_LEVEL_TAG [[nodiscard]] std::size_t remaining( std::size_t w ) const {
  ADS_PRE( w < f_p );
  const std::uint64_t x = f_r[ w ].r.load( std::memory_order_acquire );
  const std::uint64_t b = x >> 32 , e = x & kMaxEnd;
  return( b < e ? std::size_t( e - b ) : 0 );
  }

 /// the steals of \f$ w \f$ that took a position, exact when \f$ w \f$
 /// does not run
 /// \pre \f$ w < p \f$
 ADS_LEVEL_TAG [[nodiscard]] std::size_t steals( std::size_t w ) const {
  ADS_PRE( w < f_p );
  return( std::size_t( f_r[ w ].steals.load( std::memory_order_relaxed ) ) );
  }

 /// the positions that the steals of \f$ w \f$ took, as `steals( w )`
 /// \pre \f$ w < p \f$
 ADS_LEVEL_TAG [[nodiscard]] std::size_t stolen( std::size_t w ) const {
  ADS_PRE( w < f_p );
  return( std::size_t( f_r[ w ].stolen.load( std::memory_order_relaxed ) ) );
  }

/*--------------------------------------------------------------------------*/
 private:
 /// a position stolen by \f$ w \f$ from the others in turn, out of line
 /// so that a take keeps the registers of its caller
 ADS_NOINLINE std::optional< std::size_t > stealAny( std::size_t w ) {
  for( std::size_t k = 1 ; k < f_p ; ++k ) {
   std::size_t v = w + k;
   if( v >= f_p )
    v -= f_p;
   if( const std::optional< std::size_t > x = steal( w , v ) )
    return( x );
   }
  return( std::nullopt );
  }

 /// the range of a worker and the counts of its steals, on a line of its
 /// own
 struct alignas( kCacheLine ) Range
 {
  /// \f$ b \f$ in the high half, \f$ e \f$ in the low one
  std::atomic< std::uint64_t > r{ 0 };
  std::atomic< std::uint64_t > steals{ 0 };  ///< the steals that took
  std::atomic< std::uint64_t > stolen{ 0 };  ///< the positions they took
  };

 /// the word of \f$ [ b , e ) \f$
 static std::uint64_t pack( std::size_t b , std::size_t e ) {
  return( ( std::uint64_t( b ) << 32 ) | std::uint64_t( e ) );
  }

 std::size_t f_p;                 ///< the workers
 std::unique_ptr< Range[] > f_r;  ///< the ranges, on lines of their own

 };  // end( class StealableRanges )

/*--------------------------------------------------------------------------*/

}  // end( namespace ADS )

/*--------------------------------------------------------------------------*/

#endif /* StealableRanges.h included */

/*--------------------------------------------------------------------------*/
/*----------------------- End File StealableRanges.h -----------------------*/
/*--------------------------------------------------------------------------*/
