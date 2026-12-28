/*--------------------------------------------------------------------------*/
/*---------------------------- File SPSCQueue.h ----------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * A bounded queue between one producer thread and one consumer thread,
 * lock-free and wait-free, beyond the book: the circular vector of the
 * queue of section 4.3.3 [see `ArrayQueue.h`], whose head only the consumer
 * writes and whose tail only the producer writes, so that each index is an
 * atomic with the release and acquire orders and no lock is needed (the
 * queue of Lamport). Each thread keeps a copy of the index of the other
 * one, read again only when the queue looks full or empty, and each index
 * sits with the copy of its thread on a line of cache of its own (since
 * 0.2.0; four lines before), the two lines in different pairs of lines,
 * so that a thread writes one line, which the other reads only for the
 * index, and a thread that spins on a full or empty queue, rewriting its
 * copy, does not invalidate a line that the other one writes or reads
 * often (false sharing, also through the prefetch of the adjacent line).
 * A consumer that finds the queue empty asks for the line
 * of its next place before it reads the tail again, so that, when the item
 * has come, the two lines travel together and a round trip between the
 * threads costs one miss a side instead of two in a row; a consumer whose
 * last pop took an item and that finds fewer than
 * \f$ \min( 64 , c / 2 ) \f$ new ones, \f$ c \f$ the capacity, waits 64
 * pauses of the processor for a batch before it takes them (the
 * backtracking of B-Queue), while after a pop that found nothing it takes
 * at once what comes, so that a single item after a silence costs no wait.
 * The places are raw memory with a line of padding at each end, so that
 * the first and the last items share no line with other data. The
 * capacity is a power of 2 and the indices, which only grow, are reduced
 * by a mask.
 *
 * The exception contract (since 0.2.0; see
 * \ref theory_concurrent_exceptions): an item whose construction throws
 * is not pushed, and `pushMany()` pushes all the items that fit or none; a
 * pop whose move of the item throws leaves the item in the queue; a call
 * of the function of `consume()` that throws dequeues its item, as those
 * before it, and leaves the others.
 *
 * The contracts [see `Contract.h`]: the capacity is a power of 2, at least
 * 2; only one thread calls `push()` and only one calls `pop()`. The
 * operations are defined in `SPSCQueue.tpp`.
 *
 * \see L. Lamport, Specifying concurrent program modules, ACM Transactions
 *      on Programming Languages and Systems 5(2), 190-222, 1983,
 *      doi:10.1145/69624.357207
 * \see P. P. C. Lee, T. Bu, G. Chandranmenon, A lock-free, cache-efficient
 *      multi-core synchronization mechanism for line-rate network traffic
 *      monitoring, IEEE International Symposium on Parallel and
 *      Distributed Processing (IPDPS), 1-12, 2010,
 *      doi:10.1109/IPDPS.2010.5470368 (the copies of the indices)
 * \see J. Wang, K. Zhang, X. Tang, B. Hua, B-Queue: efficient and
 *      practical queuing for fast core-to-core communication,
 *      International Journal of Parallel Programming 41(1), 137-159, 2013,
 *      doi:10.1007/s10766-012-0213-x (the wait for a batch)
 * \see Intel 64 and IA-32 Architectures Optimization Reference Manual,
 *      the spatial prefetcher that fetches the pairs of lines of 128
 *      bytes, https://www.intel.com/content/www/us/en/content-details/
 *      671488/intel-64-and-ia-32-architectures-optimization-reference-
 *      manual-volume-1.html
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

#ifndef __ADS_SPSCQueue
 #define __ADS_SPSCQueue
/* self-identification: #endif constant */

/*--------------------------------------------------------------------------*/
/*------------------------------ INCLUDES ----------------------------------*/
/*--------------------------------------------------------------------------*/

#include "ADS/Contract.h"
#include "ADS/concurrent/EventCount.h"
#include "ADS/concurrent/impl/Spin.tpp"
#include "ADS/memory/Prefetch.h"

#include <algorithm>
#include <atomic>
#include <bit>
#include <cstddef>
#include <iterator>
#include <memory>
#include <new>
#include <optional>
#include <type_traits>
#include <utility>

/*--------------------------------------------------------------------------*/
/*--------------------------- NAMESPACE ------------------------------------*/
/*--------------------------------------------------------------------------*/

namespace ADS
{

/*--------------------------------------------------------------------------*/
/*---------------------------- CLASS SPSCQueue -----------------------------*/
/*--------------------------------------------------------------------------*/

/// a bounded queue from one producer to one consumer, lock-free
template< class T >
class SPSCQueue
{

/*--------------------------------------------------------------------------*/
 public:
 using Item = T;  ///< the type of the items

 /// the empty queue of capacity \f$ c \f$
 /// \pre \f$ c \ge 2 \f$ is a power of 2
 ADS_LEVEL_TAG explicit SPSCQueue( std::size_t capacity );

 /// no copy, since the two threads share it by its address
 SPSCQueue( const SPSCQueue & ) = delete;
 /// no copy, since the two threads share it by its address
 SPSCQueue & operator=( const SPSCQueue & ) = delete;

 /// destroys the items left
 ~SPSCQueue();

 /// enqueues a copy of \f$ v \f$, false if the queue is full; only the
 /// producer calls it
 bool push( const T & v ) { return( emplace( v ) ); }

 /// enqueues \f$ v \f$, moved, false if the queue is full; only the producer
 /// calls it
 bool push( T && v ) { return( emplace( std::move( v ) ) ); }

 /// enqueues the item built from `args`, false if the queue is full (and
 /// then nothing is built); only the producer calls it
 ///
 /// In pseudocode (the queue of Lamport, beyond the book), \f$ t \f$ and
 /// \f$ h \f$ the tail and the head, which only grow, \f$ c \f$ the
 /// capacity and \f$ \mathit{seen} \f$ the copy of the head that the
 /// producer keeps:
 /// \f[
 /// \class{pseudocode}{\begin{array}{r@{\quad}l}
 /// 1 & \textbf{function}\ \mathrm{emplace}( x ) \cr
 /// 2 & \quad t' \gets t\quad \triangleright\ \text{relaxed, only this}
 ///     \text{ thread writes it} \cr
 /// 3 & \quad \textbf{if}\ t' - \mathit{seen} = c\ \textbf{then} \cr
 /// 4 & \qquad \mathit{seen} \gets h\quad \triangleright\ \text{acquire:}
 ///     \text{ the places freed are seen free} \cr
 /// 5 & \qquad \textbf{if}\ t' - \mathit{seen} = c\ \textbf{then}
 ///     \ \textbf{return false} \cr
 /// 6 & \quad A[ t' \bmod c ] \gets x \cr
 /// 7 & \quad t \gets t' + 1\quad \triangleright\ \text{release: the item}
 ///     \text{ is written before the tail} \cr
 /// 8 & \quad \textbf{return true}
 /// \end{array}}
 /// \f]
 template< class... Args >
 bool emplace( Args &&... args );

 /// dequeues an item, nothing if the queue is empty; only the consumer
 /// calls it
 ///
 /// It is `tryPop()` below, with the item returned.
 /// \f[
 /// \class{pseudocode}{\begin{array}{r@{\quad}l}
 /// 1 & \textbf{function}\ \mathrm{pop}() \cr
 /// 2 & \quad \textbf{if}\ \mathrm{tryPop}( x )\ \textbf{then return}\ x
 ///     \ \textbf{else return nil}
 /// \end{array}}
 /// \f]
 std::optional< T > pop( void );

 /// dequeues an item into \f$ x \f$, false if the queue is empty; only the
 /// consumer calls it
 ///
 /// In pseudocode (the queue of Lamport with the copies of Lee et al. and
 /// the wait for a batch of B-Queue, beyond the book), \f$ \mathit{seen} \f$
 /// the copy of the tail that the consumer keeps and
 /// \f$ \mathit{streaming} \f$ true if its last pop took an item:
 /// \f[
 /// \class{pseudocode}{\begin{array}{r@{\quad}l}
 /// 1 & \textbf{function}\ \mathrm{tryPop}( x ) \cr
 /// 2 & \quad h' \gets h\quad \triangleright\ \text{relaxed, only this}
 ///     \text{ thread writes it} \cr
 /// 3 & \quad \textbf{if}\ h' = \mathit{seen}\ \textbf{then} \cr
 /// 4 & \qquad \mathrm{prefetch}( A[ h' \bmod c ] );\ \mathit{seen} \gets
 ///     t\quad \triangleright\ \text{acquire} \cr
 /// 5 & \qquad \textbf{if}\ \mathit{streaming}\ \textbf{and}\ 0 <
 ///     \mathit{seen} - h' < \min( 64 , c / 2 )\ \textbf{then} \cr
 /// 6 & \qquad\quad \text{wait 64 pauses};\ \mathit{seen} \gets t \cr
 /// 7 & \qquad \textbf{if}\ h' = \mathit{seen}\ \textbf{then}
 ///     \ \mathit{streaming} \gets \textbf{false};\ \textbf{return false} \cr
 /// 8 & \quad x \gets A[ h' \bmod c ] \cr
 /// 9 & \quad h \gets h' + 1\quad \triangleright\ \text{release: the place}
 ///     \text{ is read before it is freed} \cr
 /// 10 & \quad \mathit{streaming} \gets \textbf{true};
 ///     \ \textbf{return true}
 /// \end{array}}
 /// \f]
 bool tryPop( T & x );

 /// enqueues the first of the \f$ n \f$ items from `first` that fit, and
 /// returns how many, publishing them all by one store of the tail; only
 /// the producer calls it
 ///
 /// In pseudocode (the queue of Lamport for a batch, beyond the book), as
 /// `emplace()`:
 /// \f[
 /// \class{pseudocode}{\begin{array}{r@{\quad}l}
 /// 1 & \textbf{function}\ \mathrm{pushMany}( x_0 , \ldots , x_{n - 1} )
 ///     \cr
 /// 2 & \quad t' \gets t;\ \textbf{if}\ t' - \mathit{seen} < n
 ///     \ \textbf{then}\ \mathit{seen} \gets h\quad \triangleright
 ///     \ \text{acquire} \cr
 /// 3 & \quad k \gets \min\{ n , c - ( t' - \mathit{seen} ) \} \cr
 /// 4 & \quad \textbf{for}\ j \gets 0\ \textbf{to}\ k - 1\ \textbf{do}
 ///     \ A[ ( t' + j ) \bmod c ] \gets x_j \cr
 /// 5 & \quad t \gets t' + k\quad \triangleright\ \text{release};
 ///     \ \textbf{return}\ k
 /// \end{array}}
 /// \f]
 template< class It >
 std::size_t pushMany( It first , std::size_t n );

 /// the calls `f( x )` on the items \f$ x \f$ in the queue, at most
 /// \f$ n \f$, each dequeued after its call, which may move it, with no
 /// wait for a batch; how many, all freed by one store of the head; only
 /// the consumer calls it
 ///
 /// In pseudocode (the queue of Lamport for a batch, beyond the book):
 /// \f[
 /// \class{pseudocode}{\begin{array}{r@{\quad}l}
 /// 1 & \textbf{function}\ \mathrm{consume}( f , n ) \cr
 /// 2 & \quad h' \gets h;\ \textbf{if}\ h' = \mathit{seen}\ \textbf{then}
 ///     \ \mathit{seen} \gets t\quad \triangleright\ \text{acquire} \cr
 /// 3 & \quad k \gets \min\{ n , \mathit{seen} - h' \} \cr
 /// 4 & \quad \textbf{for}\ j \gets 0\ \textbf{to}\ k - 1\ \textbf{do}
 ///     \ f( A[ ( h' + j ) \bmod c ] ) \cr
 /// 5 & \quad h \gets h' + k\quad \triangleright\ \text{release};
 ///     \ \textbf{return}\ k
 /// \end{array}}
 /// \f]
 /// If a call throws, the items before it and its own are dequeued.
 template< class F >
 std::size_t consume( F && f , std::size_t n = std::size_t( -1 ) );

 /// wakes the consumer if it sleeps in `waitPop()`, after pushes: a fence
 /// and the read of a line when it does not; only the producer calls it
 void notify( void ) noexcept { f_wait.notify(); }

 /// dequeues an item into \f$ x \f$, sleeping until one comes [see
 /// `EventCount.h`], the producer calling `notify()` after its pushes; only
 /// the consumer calls it
 ///
 /// In pseudocode (beyond the book), on the wait of `EventCount`:
 /// \f[
 /// \class{pseudocode}{\begin{array}{r@{\quad}l}
 /// 1 & \textbf{procedure}\ \mathrm{waitPop}( x ) \cr
 /// 2 & \quad \mathrm{await}( \mathrm{tryPop}( x ) )
 /// \end{array}}
 /// \f]
 void waitPop( T & x ) {
  f_wait.await( [ & ] { return( tryPop( x ) ); } );
  }

 /// the number of items at some moment of the call, \f$ t - h \f$
 [[nodiscard]] std::size_t size( void ) const;

 /// the capacity \f$ c \f$
 [[nodiscard]] std::size_t capacity( void ) const { return( f_mask + 1 ); }

 private:
 static constexpr std::size_t line = 64;  ///< a line of cache
 static constexpr std::size_t pad = ( line + sizeof( T ) - 1 ) / sizeof( T );

 /// the place of the index i
 [[nodiscard]] T * at( std::size_t i ) const {
  return( f_A + pad + ( i & f_mask ) );
  }

 /// the tail into the consumer's copy, when it has taken all those of
 /// the copy (h is the head): if its last pop took an item and only a few
 /// came since, it first waits 64 pauses of the processor for a batch, so
 /// that a consumer right behind a streaming producer does not take from
 /// it the lines of the tail and of the items at each item
 void refresh( std::size_t h );

 /// the batch of items that a streaming consumer waits for
 [[nodiscard]] std::size_t batch( void ) const {
  return( std::min< std::size_t >( 64 , capacity() / 2 ) );
  }

 /// the wait for a batch, 64 pauses of the processor
 static void relax( void );

 /// a hint to load the line of p, so that a consumer that finds the queue
 /// empty fetches the place and the tail together, one miss and not two
 /// in a row when the item has come
 static void prefetch( const T * p ) { ADS::detail::prefetchLine( p ); }

 // the queue begins on a pair of lines, which the processor may fetch
 // together (the adjacent line prefetcher of x86), so that each pair
 // holds the line of the places, which no thread writes, and the line of
 // the producer, its tail with its copy of the head, then the line of the
 // consumer, its head with its copy of the tail, and nothing: each thread
 // writes one line, and the copy that it rewrites while it spins shares no
 // pair with the index of the other
 alignas( 2 * line ) T * f_A;  ///< the places, padded
 std::size_t f_mask;           ///< capacity - 1
 alignas( line ) std::atomic< std::size_t > f_tail{ 0 };  ///< producer
 std::size_t f_headSeen = 0;                              ///< the head it saw
 alignas( 2 * line ) std::atomic< std::size_t > f_head{ 0 };  ///< consumer
 std::size_t f_tailSeen = 0;      ///< the tail it saw
 bool f_streaming = false;        ///< its last pop took one
 alignas( line ) char f_end = 0;  ///< no other data on that line
 EventCount f_wait;               ///< the sleep of the consumer
 };  // end( class SPSCQueue )

/*--------------------------------------------------------------------------*/
/*----------------------- CLASS SegmentedSPSCQueue -------------------------*/
/*--------------------------------------------------------------------------*/

/// a queue from one producer to one consumer on a chain of segments, each
/// an `SPSCQueue` of \f$ s \f$ places, that grows by a segment when the
/// last one is full, up to a cap (since 0.2.0), beyond the book
///
/// The producer pushes into the last segment of the chain; when a push
/// finds it full and the chain holds fewer than \f$ \lceil c / s \rceil \f$
/// segments, it links a new one with release and pushes into it. The
/// consumer drains the first segment; when it finds it empty and its link
/// set (with acquire), it drains it once more, since the producer pushed
/// into it before it linked the next, and then passes to the next and
/// gives the old one back. A segment given back is kept as the spare of
/// the producer, so that a queue that breathes allocates no more, and the
/// segments that the consumer has passed are counted, so that the producer
/// knows how many are alive. A queue that holds few items then takes one
/// segment, \f$ s \f$ places, where an `SPSCQueue` of the cap takes
/// \f$ c \f$, at the price of one link per \f$ s \f$ items when it grows.
/// A call of `pushMany()` goes on into new segments while the items are
/// built without throwing; if a build may throw it stops at the first
/// segment that takes some, so that it pushes all the items that fit there
/// or none, as `SPSCQueue` does. A call of `consume()` visits at most
/// \f$ \lceil c / s \rceil \f$ segments, those that held items when it
/// began included, so that a producer that never stops does not keep it.
///
/// The contracts [see `Contract.h`]: \f$ s \f$ and \f$ c \f$ are powers of
/// 2, \f$ 2 \le s \le c \f$; only one thread pushes and only one consumes.
///
/// \see M. Aldinucci, M. Danelutto, P. Kilpatrick, M. Meneghin, M. Torquati,
///      An efficient unbounded lock-free queue for multi-core systems,
///      Euro-Par 2012, LNCS 7484, 662-673, 2012,
///      doi:10.1007/978-3-642-32820-6_65 (the unbounded queue of segments)
template< class T >
class SegmentedSPSCQueue
{

/*--------------------------------------------------------------------------*/
 public:
 /// the queue of cap \f$ c \f$ on segments of \f$ s \f$ places, one of
 /// them made at once
 /// \pre \f$ s \f$ and \f$ c \f$ are powers of 2, \f$ 2 \le s \le c \f$
 ADS_LEVEL_TAG explicit SegmentedSPSCQueue( std::size_t c ,
					    std::size_t s = 64 )
     : f_most( c / std::min( s , c ) ) , f_size( std::min( s , c ) ) {
  ADS_PRE( ( c >= 2 ) && ( ( c & ( c - 1 ) ) == 0 ) );
  ADS_PRE( ( s >= 2 ) && ( ( s & ( s - 1 ) ) == 0 ) );
  f_last = f_first = new Segment( f_size );
  }

 /// no copy, since the two threads share it by its address
 SegmentedSPSCQueue( const SegmentedSPSCQueue & ) = delete;
 /// no copy, since the two threads share it by its address
 SegmentedSPSCQueue & operator=( const SegmentedSPSCQueue & ) = delete;

 /// frees the segments and the items left
 ~SegmentedSPSCQueue() {
  for( Segment * g = f_first ; g ; ) {
   Segment * n = g->next.load( std::memory_order_acquire );
   delete g;
   g = n;
   }
  delete f_spare.load( std::memory_order_acquire );
  }

 /// the first items of \f$ x_0 , \ldots , x_{n - 1} \f$ that fit in the
 /// last segment and in the new ones that the cap allows, and their number;
 /// only the producer calls it. If building an item may throw, the items go
 /// into one segment only, all those that fit or none if a build throws
 ///
 /// In pseudocode (beyond the book), \f$ L \f$ the last segment and
 /// \f$ m \f$ the most segments:
 /// \f[
 /// \class{pseudocode}{\begin{array}{r@{\quad}l}
 /// 1 & \textbf{function}\ \mathrm{pushMany}( x_0 , \ldots , x_{n - 1} )
 ///     \cr
 /// 2 & \quad k \gets 0 \cr
 /// 3 & \quad \textbf{loop} \cr
 /// 4 & \qquad k \gets k + \mathrm{pushMany}( L , x_k , \ldots ,
 ///     x_{n - 1} ) \cr
 /// 5 & \qquad \textbf{if}\ k = n \textbf{ or } ( k > 0 \textbf{ and }
 ///     \text{a build may throw} ) \textbf{ or } \mathit{linked} -
 ///     \mathit{passed} \ge m\ \textbf{then return}\ k\quad
 ///     \triangleright\ \text{acquire} \cr
 /// 6 & \qquad G \gets \text{the spare, or a new segment};\ L.\mathit{next}
 ///     \gets G\quad \triangleright\ \text{release};\ L \gets G
 /// \end{array}}
 /// \f]
 template< class It >
 std::size_t pushMany( It first , std::size_t n ) {
  constexpr bool safe =
    std::is_nothrow_constructible_v< T , std::iter_reference_t< It > >;
  std::size_t k = 0;
  for( ; ; ) {
   const std::size_t j = f_last->queue.pushMany( first , n - k );
   k += j;
   if( ( k == n ) || ( ( k > 0 ) && ! safe ) ||
       ( f_linked - f_passed.load( std::memory_order_acquire ) >= f_most ) )
    return( k );
   std::advance( first , std::ptrdiff_t( j ) );
   Segment * g = f_spare.exchange( nullptr , std::memory_order_acq_rel );
   if( ! g )
    g = new Segment( f_size );
   f_last->next.store( g , std::memory_order_release );
   f_last = g;
   ++f_linked;
   }
  }

 /// pushes \f$ x \f$ if there is room, as `pushMany()`; only the producer
 /// calls it
 bool push( const T & x ) { return( pushMany( &x , 1 ) == 1 ); }

 /// the calls `f( x )` on the items, at most \f$ n \f$, each dequeued
 /// after its call, across at most \f$ \lceil c / s \rceil \f$
 /// segments, and their number; only the consumer calls it. If a call
 /// throws, the items before it and its own are dequeued
 ///
 /// In pseudocode (beyond the book), \f$ F \f$ the first segment:
 /// \f[
 /// \class{pseudocode}{\begin{array}{r@{\quad}l}
 /// 1 & \textbf{function}\ \mathrm{consume}( f , n ) \cr
 /// 2 & \quad \textbf{loop} \cr
 /// 3 & \qquad \text{consume } F \text{ once, up to } n \text{ items} \cr
 /// 4 & \qquad G \gets F.\mathit{next}\quad \triangleright\ \text{acquire};
 ///     \ \textbf{if}\ G = \mathrm{nil}\ \textbf{then return} \cr
 /// 5 & \qquad \text{consume } F \text{ until a call finds it empty or }
 ///     n \text{ items are taken} \cr
 /// 6 & \qquad \text{give } F \text{ back as the spare};\ F \gets G;
 ///     \ \mathit{passed} \gets \mathit{passed} + 1\quad \triangleright
 ///     \ \text{release} \cr
 /// 7 & \qquad \textbf{if}\ m \text{ segments visited}\ \textbf{then
 ///     return}
 /// \end{array}}
 /// \f]
 template< class F >
 std::size_t consume( F && f , std::size_t n = std::size_t( -1 ) ) {
  std::size_t got = 0;
  for( std::size_t seen = 1 ; ; ++seen ) {
   got += f_first->queue.consume( f , n - got );
   if( got == n )
    return( got );
   Segment * g = f_first->next.load( std::memory_order_acquire );
   if( ! g )
    return( got );
   // linked: what was pushed before the link, until a call finds it empty
   for( std::size_t k ;
	( got < n ) && ( ( k = f_first->queue.consume( f , n - got ) ) > 0 ) ;
	  )
    got += k;
   if( got == n )
    return( got );
   Segment * old = f_first;
   f_first = g;
   old->next.store( nullptr , std::memory_order_relaxed );
   delete f_spare.exchange( old , std::memory_order_acq_rel );
   f_passed.store( ++f_gone , std::memory_order_release );
   if( seen == f_most )  // the segments alive when it began, visited
    return( got );
   }
  }

 /// the segments alive, between 1 and \f$ \lceil c / s \rceil \f$; only
 /// the producer calls it
 [[nodiscard]] std::size_t segments( void ) const {
  return( f_linked - f_passed.load( std::memory_order_acquire ) );
  }

 /// the places of a segment, \f$ s \f$
 [[nodiscard]] std::size_t segment( void ) const { return( f_size ); }

 /// the cap of the items, \f$ s \lceil c / s \rceil \f$
 [[nodiscard]] std::size_t capacity( void ) const {
  return( f_size * f_most );
  }

/*--------------------------------------------------------------------------*/
 private:
 /// a segment and its link to the next
 struct Segment
 {
  /// the segment of \f$ s \f$ places
  explicit Segment( std::size_t s ) : queue( s ) { }
  SPSCQueue< T > queue;                      ///< the places
  std::atomic< Segment * > next{ nullptr };  ///< the next, once linked
  };

 std::size_t f_most;  ///< the most segments alive
 std::size_t f_size;  ///< the places of a segment
 /// the last segment and the segments linked, of the producer
 alignas( 64 ) Segment * f_last = nullptr;
 std::size_t f_linked = 1;  ///< the segments linked, the first included
 /// the first segment and the segments passed, of the consumer
 alignas( 64 ) Segment * f_first = nullptr;
 std::size_t f_gone = 0;  ///< the consumer's copy of f_passed
 /// the segments passed, published to the producer
 alignas( 64 ) std::atomic< std::size_t > f_passed{ 0 };
 /// a segment given back, for the next link
 alignas( 64 ) std::atomic< Segment * > f_spare{ nullptr };
 };  // end( class SegmentedSPSCQueue )

/*--------------------------------------------------------------------------*/

}  // end( namespace ADS )

/*--------------------------------------------------------------------------*/
/*-------------------------- IMPLEMENTATION --------------------------------*/
/*--------------------------------------------------------------------------*/

#include "ADS/concurrent/impl/SPSCQueue.tpp"

/*--------------------------------------------------------------------------*/

#endif /* SPSCQueue.h included */

/*--------------------------------------------------------------------------*/
/*-------------------------- End File SPSCQueue.h --------------------------*/
/*--------------------------------------------------------------------------*/
