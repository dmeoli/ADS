/*--------------------------------------------------------------------------*/
/*---------------------------- File MPSCInbox.h ----------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * An inbox that many producer threads fill and one consumer thread empties,
 * lock-free, beyond the book: the messages to a worker of a parallel
 * search, e.g., the nodes that the other workers send to their owner. Any
 * thread may push, with no handle: the inbox gives each thread that pushes
 * into it a lane of its own (the implicit producers of the queue of
 * Desrochers), linked at its first push to the list of the lanes by a
 * compare-and-swap (the push of Treiber) and found in a directory by a
 * small index that the thread takes when it first pushes into any inbox
 * and gives back when it ends, so that a thread that comes later takes
 * over the lanes of that index. A lane is a
 * list of blocks of \f$ B \f$ places, as in `MPSCQueue` [see
 * `MPSCQueue.h`]: the producer writes the places of its last block in
 * order and publishes the number of the messages it has sent so far, the
 * consumer reads that number once per lane and per take, moves out the
 * messages in the order of sending, block after block, and gives each
 * block back to its lane as soon as it has passed it, on a stack that the
 * producer empties at once (an exchange) when it needs a block, before it
 * allocates one. Thus a producer writes no line that another producer
 * writes, a message takes \f$ \mathrm{sizeof}( T ) \f$ bytes and no link,
 * the consumer reads the messages once and in the order of the memory, and
 * a lane whose consumer keeps up cycles over the same few blocks, which
 * stay in the caches; one shared top for all the producers (the stack of
 * Treiber) would instead make each push a compare-and-swap on one line,
 * and a take of a long stack a walk of linked cells, newest first, through
 * memory that grows with the backlog.
 *
 * A push wakes the consumer only when the consumer is about to sleep: the
 * consumer in `waitTake()`, once it has found no message, announces itself to
 * the event count and looks again, and in that last look it raises the flag of
 * each lane that it finds empty with its flag down and then reads the lane
 * once more, and the producer, after it publishes a message, reads the flag of
 * its lane and, only when raised, lowers it and calls `notify()` of the event
 * count, so that a burst of messages costs one fence of the event count
 * instead of one per message; the number published and the flag are
 * sequentially consistent, so that either the consumer sees the message or the
 * producer sees the flag. A lane is born with its flag raised. A consumer that
 * only calls `take()` never raises the flags (since 0.2.0; before, each take
 * raised the flag of every lane it found empty), so that its producers pay no
 * `notify()`, and the flag lies on a line of its own, apart from the blocks
 * given back, which the producer reads at each new block. A take that follows
 * a take that found messages and finds fewer than \f$ \min( B , 64 ) \f$ waits
 * once 64 pauses of the processor for a batch (the backtracking of B-Queue),
 * since a consumer that looks again at once, right behind its producer, takes
 * from it the lines it is writing at each message.
 *
 * Hence a push costs \f$ O( 1 ) \f$ time, a sequentially consistent store
 * and a read of a line that stays shared, and no read-modify-write but one
 * exchange per block; `take()` costs \f$ O( k + \ell ) \f$ time for the
 * \f$ k \f$ messages taken and the \f$ \ell \f$ lanes, and one
 * compare-and-swap per block given back. A lane keeps for reuse all the
 * blocks it ever held at once, \f$ \lceil m / B \rceil + 1 \f$ for the
 * most messages \f$ m \f$ it held, and the lanes live as long as the
 * inbox; the indices are at most \f$ 2^{16} \f$ threads alive at once.
 * A lane and its first block are made at the first push of an index into
 * the inbox, never before, and `lanes()` counts them; the inbox itself
 * holds only the directory of 256 chunks (\f$ 2^{11} \f$ bytes), each of
 * 256 places (\f$ 2^{11} \f$ bytes more) made at the first push of an
 * index in its range.
 * The queues on a shared fetch-and-add of Morrison and Afek and of Yang and
 * Mellor-Crummey are the alternative for many producers and many
 * consumers, where a lane per producer does not serve the consumers; with
 * one consumer the lanes need no read-modify-write on a shared line.
 *
 * The exception contract (since 0.2.0; see
 * \ref theory_concurrent_exceptions): a push whose copy or allocation
 * throws sends nothing; a take whose move of a message throws, or a call
 * of the function of `consume()` that throws, consumes that message and
 * those before it, and leaves the others in the inbox for the next take,
 * so that no message is destroyed twice nor read after it was destroyed;
 * thus `take()` and `takeInto()` lose the message whose append to the
 * vector throws, which `consume()` does not append.
 *
 * Since 0.2.0 an inbox may be closed (`close()`, `closed()`): the waits of
 * the consumer then return what is left without sleeping, and `tryPush()`
 * drops what comes after; `waitTakeFor( t )` sleeps at most \f$ t \f$;
 * `takeInto( sink )` fills any container or queue with `push_back()` or
 * `push()`. `OrderedMPSCInbox` below delivers the messages of all the
 * producers in an order consistent with happens-before, by a stamp per
 * message. The inbox is not lock-free in the strict sense: the first push
 * of a thread takes a global mutex for its index and allocates a lane, and
 * a push that fills a block with none given back allocates one; the other
 * pushes and the takes take no lock and make no system call.
 *
 * The contracts [see `Contract.h`]: \f$ B \ge 2 \f$ is a power of 2; the
 * calls of the consumer (`take()`, `takeInto()`, `consume()`, `waitTake()`,
 * `waitTakeFor()` and `empty()`) are made one at a time, each ordered by
 * happens-before with the next, by one thread or by threads that take
 * turns under a mutex of the client (since 0.2.0 the contract says so: the
 * state of the consumer is plain data, which the mutex hands over); a
 * thread does not push from the destructor of an object of its own storage
 * of threads after that of the index (it would then take an index that is
 * never given back). The operations are defined in `MPSCInbox.tpp`.
 *
 * \see C. Desrochers, moodycamel::ConcurrentQueue, a lock-free queue of
 *      many producers and many consumers for C++, 2014,
 *      https://github.com/cameron314/concurrentqueue (the implicit
 *      producers, a sub-queue of blocks for each thread)
 * \see M. Aldinucci, M. Danelutto, P. Kilpatrick, M. Meneghin, M.
 *      Torquati, An efficient unbounded lock-free queue for multi-core
 *      systems, Euro-Par 2012, LNCS 7484, 662-673, 2012,
 *      doi:10.1007/978-3-642-32820-6_65 (the list of bounded buffers and
 *      the pool that recycles them)
 * \see J. Wang, K. Zhang, X. Tang, B. Hua, B-Queue: efficient and
 *      practical queuing for fast core-to-core communication,
 *      International Journal of Parallel Programming 41(1), 137-159, 2013,
 *      doi:10.1007/s10766-012-0213-x (the wait for a batch)
 * \see R. K. Treiber, Systems programming: coping with parallelism,
 *      Technical Report RJ 5118, IBM Almaden Research Center, 1986 (the
 *      list of the lanes)
 * \see A. Morrison, Y. Afek, Fast concurrent queues for x86 processors,
 *      ACM SIGPLAN Symposium on Principles and Practice of Parallel
 *      Programming (PPoPP), 103-112, 2013, doi:10.1145/2442516.2442527
 * \see C. Yang, J. Mellor-Crummey, A wait-free queue as fast as
 *      fetch-and-add, ACM SIGPLAN Symposium on Principles and Practice of
 *      Parallel Programming (PPoPP), 1-13, 2016,
 *      doi:10.1145/2851141.2851168
 * \see R. Romanov, N. Koval, The state-of-the-art LCRQ concurrent queue
 *      algorithm does NOT require CAS2, ACM SIGPLAN Symposium on
 *      Principles and Practice of Parallel Programming (PPoPP), 14-26,
 *      2023, doi:10.1145/3572848.3577485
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

#ifndef __ADS_MPSCInbox
 #define __ADS_MPSCInbox
/* self-identification: #endif constant */

/*--------------------------------------------------------------------------*/
/*------------------------------ INCLUDES ----------------------------------*/
/*--------------------------------------------------------------------------*/

#include "ADS/Contract.h"
#include "ADS/Runtime.h"
#include "ADS/concurrent/EventCount.h"
#include "ADS/concurrent/impl/Spin.tpp"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <mutex>
#include <new>
#include <utility>
#include <vector>

/*--------------------------------------------------------------------------*/
/*--------------------------- NAMESPACE ------------------------------------*/
/*--------------------------------------------------------------------------*/

namespace ADS
{

/*--------------------------------------------------------------------------*/
/*---------------------------- CLASS MPSCInbox -----------------------------*/
/*--------------------------------------------------------------------------*/

/// an inbox filled by many threads and emptied by one, a lane per thread
template< class T , std::size_t B = 64 >
class MPSCInbox
{
 static_assert( ( B >= 2 ) && ( ( B & ( B - 1 ) ) == 0 ) ,
		"a block has 2^k places" );

/*--------------------------------------------------------------------------*/
 public:
 using Item = T;  ///< the type of the messages

 /// the empty inbox
 MPSCInbox( void ) = default;
 /// no copy, since the threads share it by its address
 MPSCInbox( const MPSCInbox & ) = delete;
 /// no copy, since the threads share it by its address
 MPSCInbox & operator=( const MPSCInbox & ) = delete;

 /// frees the messages not taken, the blocks and the lanes
 ~MPSCInbox();

 /// sends \f$ v \f$, and wakes the consumer if it sleeps in `waitTake()`
 /// and found the lane empty; any thread may call it
 ///
 /// In pseudocode (the list of bounded buffers of Aldinucci et al. on the
 /// lane of the thread, beyond the book), \f$ \ell \f$ the lane of the
 /// thread, \f$ b \f$ its last block, \f$ p \f$ its next place,
 /// \f$ \ell.s \f$ the messages sent and \f$ \ell.\mathit{idle} \f$
 /// the flag of the consumer:
 /// \f[
 /// \class{pseudocode}{\begin{array}{r@{\quad}l}
 /// 1 & \textbf{procedure}\ \mathrm{push}( v ) \cr
 /// 2 & \quad \ell \gets \text{the lane of the index of the thread, a}
 ///     \text{ new one linked to the lanes if none} \cr
 /// 3 & \quad \textbf{if}\ p = B\ \textbf{then} \cr
 /// 4 & \qquad n \gets \text{a spare block, else one of the blocks}
 ///     \text{ given back (all taken by an exchange), else a new one}
 ///     \cr
 /// 5 & \qquad b.\mathit{next} \gets n\quad \triangleright\ \text{release};
 ///     \ b \gets n;\ p \gets 0 \cr
 /// 6 & \quad b[ p ] \gets v;\ p \gets p + 1 \cr
 /// 7 & \quad \ell.s \gets \ell.s + 1\quad \triangleright\ \text{sequentially}
 ///     \text{ consistent} \cr
 /// 8 & \quad \textbf{if}\ \ell.\mathit{idle}\ \textbf{then}
 ///     \ \ell.\mathit{idle} \gets \textbf{false};\ \mathrm{notify}()
 /// \end{array}}
 /// \f]
 void push( T v );

 /// all the messages sent so far and not yet taken, those of each sender
 /// in the order of sending; only the consumer calls it
 ///
 /// In pseudocode (beyond the book), \f$ \ell.g \f$ the messages of the
 /// lane \f$ \ell \f$ taken so far:
 /// \f[
 /// \class{pseudocode}{\begin{array}{r@{\quad}l}
 /// 1 & \textbf{function}\ \mathrm{take}() \cr
 /// 2 & \quad L \gets \text{the empty list} \cr
 /// 3 & \quad \textbf{foreach}\ \text{lane } \ell\ \textbf{do} \cr
 /// 4 & \qquad s \gets \ell.s\quad \triangleright\ \text{sequentially}
 ///     \text{ consistent; once per take, after 64 pauses if the last}
 ///     \text{ take found some and } s - \ell.g < \min( B , 64 ) \cr
 /// 5 & \qquad \text{append to } L \text{ the messages } \ell.g ,
 ///     \ldots , s - 1 \text{ of } \ell \text{, giving back each block}
 ///     \text{ passed};\ \ell.g \gets s \cr
 /// 6 & \quad \textbf{return}\ L
 /// \end{array}}
 /// \f]
 [[nodiscard]] std::vector< T > take( void );

 /// the messages of `take()` appended to `out`, which keeps its room from
 /// call to call, and their number; only the consumer calls it
 std::size_t takeInto( std::vector< T > & out );

 /// the messages of `take()` handed to `sink.push_back( x )`, or to
 /// `sink.push( x )` if it has no `push_back()`, each moved, and their
 /// number (since 0.2.0): any container or queue of the consumer; only
 /// the consumer calls it
 template< class S >
  requires(
    requires( S & s , T && x ) { s.push_back( std::move( x ) ); } ||
    requires( S & s , T && x ) { s.push( std::move( x ) ); } )
 std::size_t takeInto( S & sink ) {
  return( consume( [ & ]( T && x ) {
   if constexpr( requires { sink.push_back( std::move( x ) ); } )
    sink.push_back( std::move( x ) );
   else
    sink.push( std::move( x ) );
   } ) );
  }

 /// sends \f$ v \f$ as `push()` does, unless the inbox is closed, and
 /// returns whether it sent it (since 0.2.0): a message offered after
 /// `close()` is dropped, and one offered while `close()` runs may be sent
 /// or dropped; any thread may call it
 bool tryPush( T v ) {
  if( closed() )
   return( false );
  push( std::move( v ) );
  return( true );
  }

 /// closes the inbox (since 0.2.0): no more messages will come, so that
 /// `waitTake()` and `waitTakeFor()` return the messages left, or none,
 /// without sleeping, and the consumer asleep in them wakes up; `tryPush()`
 /// drops its message from then on, while `push()` still sends. Any thread
 /// may call it, once or more; a store sequentially consistent, then the
 /// `notify()` of the event count, against the announcement and the look
 /// of the consumer [see `EventCount.h`]
 void close( void ) {
  f_closed.store( true , std::memory_order_seq_cst );
  f_wait.notify();
  }

 /// true once `close()` has been called (since 0.2.0); any thread may ask
 [[nodiscard]] bool closed( void ) const {
  return( f_closed.load( std::memory_order_acquire ) );
  }

 /// the calls `f( x )` on the messages of `take()`, each moved, in the
 /// same order and with no vector in between, and their number (since
 /// 0.2.0); only the consumer calls it. A call of \f$ f \f$ that throws
 /// consumes its message, as those before it, and leaves those after it
 /// in the inbox, for the next take (see \ref theory_concurrent_exceptions)
 template< class F >
 std::size_t consume( F && f );

 /// the messages of `take()`, sleeping until at least one comes [see
 /// `EventCount.h`]; only the consumer calls it
 ///
 /// In pseudocode (beyond the book), \f$ E \f$ the event count:
 /// \f[
 /// \class{pseudocode}{\begin{array}{r@{\quad}l}
 /// 1 & \textbf{function}\ \mathrm{waitTake}() \cr
 /// 2 & \quad \textbf{repeat}\ L \gets \mathrm{take}();\ \textbf{if}
 ///     \ L \ne \emptyset\ \textbf{then return}\ L;\ \text{a pause}
 ///     \ \textbf{until}\ 20\ \mu\text{s have passed} \cr
 /// 3 & \quad \textbf{loop} \cr
 /// 4 & \qquad k \gets \mathrm{prepareWait}( E );\ L \gets \mathrm{take}()
 ///     \text{, which also, for each lane } \ell \text{ found empty:} \cr
 /// 5 & \qquad\quad \textbf{if}\ \textbf{not}\ \ell.\mathit{idle}
 ///     \ \textbf{then}\ \ell.\mathit{idle} \gets \textbf{true};
 ///     \ \text{append the messages up to } \ell.s \text{ read again}
 ///     \quad \triangleright\ \text{sequentially consistent} \cr
 /// 6 & \qquad \textbf{if}\ L \ne \emptyset\ \textbf{then}
 ///     \ \mathrm{cancelWait}( E , k );\ \textbf{return}\ L \cr
 /// 7 & \qquad \mathrm{commitWait}( E , k );\ L \gets \mathrm{take}();
 ///     \ \textbf{if}\ L \ne \emptyset\ \textbf{then return}\ L
 /// \end{array}}
 /// \f]
 [[nodiscard]] std::vector< T > waitTake( void );

 /// the messages of `take()`, sleeping until at least one comes, the inbox
 /// is closed or \f$ t \f$ has passed (since 0.2.0), none in the last two
 /// cases if none was there; the sleep is that of
 /// `EventCount::commitWaitFor()`, which sees a notification within 1 ms;
 /// only the consumer calls it
 template< class Rep , class Period >
 [[nodiscard]] std::vector< T >
 waitTakeFor( std::chrono::duration< Rep , Period > t ) {
  std::vector< T > v;
  waitFill(
    v , true ,
    std::chrono::steady_clock::now() +
      std::chrono::duration_cast< std::chrono::steady_clock::duration >( t ) );
  return( v );
  }

 /// true if no message was waiting at some moment of the call; only the
 /// consumer calls it
 [[nodiscard]] bool empty( void ) const;

 /// the number of the lanes, one for each index of the threads that pushed
 /// into the inbox, made at the first push of that index; any thread may
 /// call it, and a lane linked meanwhile may or may not be counted
 [[nodiscard]] std::size_t lanes( void ) const {
  std::size_t k = 0;
  for( const Lane * l = f_lanes.load( std::memory_order_acquire ) ; l ;
       l = l->nextLane )
   ++k;
  return( k );
  }

/*--------------------------------------------------------------------------*/
 private:
 static constexpr std::size_t line = 64;  ///< a line of cache
 /// the batch below which a take after one that found some waits, and the
 /// pauses of the processor of the wait
 static constexpr std::size_t want = B < 64 ? B : 64;
 static constexpr int pauses = 64;
 /// the ns for which `waitTake()` looks before it sleeps, as
 /// `EventCount::await()`
 static constexpr std::int64_t kWaitSpin = 20000;
 /// the lanes of a chunk of the directory, and the chunks
 static constexpr std::size_t kChunk = 256;

 /// a block of B places and the link to the next block of the lane
 struct Block
 {
  /// the next block of the lane, published with a release
  std::atomic< Block * > next{ nullptr };
  Block * spare = nullptr;  ///< in the stacks of the lane
  /// the room of the messages
  alignas( T ) unsigned char raw[ B * sizeof( T ) ];
  /// the message \f$ i \f$
  [[nodiscard]] T * at( std::size_t i ) {
   return( std::launder( reinterpret_cast< T * >( raw ) ) + i );
   }
  /// the room of the message \f$ i \f$
  [[nodiscard]] void * slot( std::size_t i ) {
   return( raw + i * sizeof( T ) );
   }
  };

 /// the lane of an index of threads: the producer's block, place and
 /// count, the consumer's block, place and count, and the flag and the
 /// blocks given back, each on lines of their own
 struct Lane
 {
  alignas( 2 * line ) Block * in;  ///< the producer's block
  std::size_t pos = 0;             ///< its next place
  Block * spare = nullptr;         ///< its blocks to reuse
  /// the messages sent, published sequentially consistent
  std::atomic< std::size_t > sent{ 0 };
  alignas( 2 * line ) Block * out;  ///< the consumer's block
  std::size_t at = 0;               ///< its next place
  std::size_t got = 0;              ///< the messages taken
  bool streaming = false;           ///< the last take found some
  Lane * nextLane = nullptr;        ///< in the list of the lanes
  /// raised by the consumer about to sleep, and at the birth of the lane
  alignas( 2 * line ) std::atomic< bool > idle{ true };
  /// the blocks that the consumer gave back
  alignas( 2 * line ) std::atomic< Block * > given{ nullptr };
  /// the lane of one empty block
  Lane( void ) : in( new Block ) , out( in ) { }
  };

 /// the lane of the index t, a new one if none
 Lane * lane( std::size_t t );

 /// a block for the lane l to fill: one of its own, one given back, or a
 /// new one
 static Block * fresh( Lane & l );

 /// gives the block b, all taken, back to the lane l
 static void giveBack( Lane & l , Block * b );

 /// the messages of l up to the s-th to f, each block passed given back
 template< class F >
 static void drain( Lane & l , std::size_t s , F && f );

 /// the messages of all the lanes to f, as `take()`, raising the flag of
 /// each lane found empty if Arm (a consumer about to sleep)
 template< bool Arm , class F >
 void takeAll( F && f );

 /// the messages appended to v, sleeping until one comes or the inbox is
 /// closed, or, if timed, until the deadline
 void waitFill( std::vector< T > & v , bool timed ,
		std::chrono::steady_clock::time_point deadline );

 /// the directory of the lanes by the index of their thread
 std::atomic< std::atomic< Lane * > * > f_dir[ kChunk ] = {};
 std::atomic< Lane * > f_lanes{ nullptr };  ///< the list of the lanes
 EventCount f_wait;                         ///< the sleep of the consumer
 /// set by close(), read by the consumer before it sleeps
 alignas( line ) std::atomic< bool > f_closed{ false };

 };  // end( class MPSCInbox )

/*--------------------------------------------------------------------------*/
/*------------------------- CLASS OrderedMPSCInbox -------------------------*/
/*--------------------------------------------------------------------------*/

/// an inbox of many producers and one consumer whose takes deliver the
/// messages of all the producers in an order consistent with
/// happens-before (since 0.2.0), beyond the book
///
/// Each push takes a stamp from one counter, by a fetch-and-add
/// sequentially consistent, and sends the message with its stamp into an
/// `MPSCInbox` [see above], whose publication and reads are sequentially
/// consistent. A take never waits for a push in flight: it takes what is
/// published (pass 1), sets \f$ m \f$ to the largest stamp among those
/// messages and the ones it holds from the takes before, takes again what
/// is published (pass 2), sorts by stamp and delivers the messages of stamp
/// at most \f$ m \f$, holding the others for the next take. If a push
/// \f$ y \f$ happens before a push \f$ x \f$ and \f$ x \f$ is delivered,
/// then \f$ y \f$ is delivered before it, by this take or an earlier one:
/// \f$ x \f$ has a stamp at most \f$ m \f$, the stamp of a message
/// \f$ z \f$ read in pass 1 (or held), and in the single total order
/// \f$ S \f$ of the sequentially consistent operations the publication of
/// \f$ y \f$ precedes the fetch-and-add of \f$ x \f$, which precedes or is
/// that of \f$ z \f$, which precedes the publication of \f$ z \f$, its read
/// in pass 1 and every read of pass 2, which therefore sees \f$ y \f$; the
/// stamps then put \f$ y \f$ first, since its fetch-and-add precedes that
/// of \f$ x \f$. Two pushes not ordered by happens-before come out in any
/// order. The orderings are needed as stated: with a release publication
/// and acquire reads, pass 2 could miss \f$ y \f$ (store buffering).
///
/// A push costs that of `MPSCInbox::push()` and one fetch-and-add on a line
/// that all the producers share; a take of \f$ k \f$ messages costs two
/// takes of the inbox and \f$ O( k \log k ) \f$ for the sort. The
/// contracts are those of `MPSCInbox`.
template< class T , std::size_t B = 64 >
class OrderedMPSCInbox
{

/*--------------------------------------------------------------------------*/
 public:
 using Item = T;  ///< the type of the messages

 /// the empty inbox
 OrderedMPSCInbox( void ) = default;

 /// sends \f$ v \f$ with the next stamp; any thread may call it
 ///
 /// In pseudocode (beyond the book), \f$ c \f$ the counter of the stamps:
 /// \f[
 /// \class{pseudocode}{\begin{array}{r@{\quad}l}
 /// 1 & \textbf{procedure}\ \mathrm{push}( v ) \cr
 /// 2 & \quad s \gets \mathrm{fetchAdd}( c , 1 )\quad \triangleright
 ///     \ \text{sequentially consistent} \cr
 /// 3 & \quad \mathrm{push}( ( s , v ) ) \text{ into the inbox}
 /// \end{array}}
 /// \f]
 void push( T v ) {
  const std::uint64_t s = f_stamp.fetch_add( 1 , std::memory_order_seq_cst );
  f_in.push( Stamped{ s , std::move( v ) } );
  }

 /// the calls `f( x )` on the messages delivered, in the order of their
 /// stamps, and their number; only the consumer calls it. A call of
 /// \f$ f \f$ that throws consumes its message and those before it, and
 /// leaves the others for the next take
 ///
 /// In pseudocode (beyond the book), \f$ H \f$ the messages held:
 /// \f[
 /// \class{pseudocode}{\begin{array}{r@{\quad}l}
 /// 1 & \textbf{function}\ \mathrm{consume}( f ) \cr
 /// 2 & \quad H \gets H \cup \mathrm{take}()\quad \triangleright
 ///     \ \text{pass 1} \cr
 /// 3 & \quad \textbf{if}\ H = \emptyset\ \textbf{then return}\ 0 \cr
 /// 4 & \quad m \gets \max \{ s : ( s , x ) \in H \};\ H \gets H \cup
 ///     \mathrm{take}()\quad \triangleright\ \text{pass 2} \cr
 /// 5 & \quad \text{sort } H \text{ by stamp};\ \textbf{foreach}\ ( s , x )
 ///     \in H \text{ with } s \le m\ \textbf{do}\ f( x ) \cr
 /// 6 & \quad \text{remove them from } H
 /// \end{array}}
 /// \f]
 template< class F >
 std::size_t consume( F && f ) {
  f_in.takeInto( f_held );
  if( f_held.empty() )
   return( 0 );
  std::uint64_t m = 0;
  for( const Stamped & x : f_held )
   m = std::max( m , x.stamp );
  f_in.takeInto( f_held );
  std::sort( f_held.begin() , f_held.end() ,
	     []( const Stamped & a , const Stamped & b ) {
	      return( a.stamp < b.stamp );
	      } );
  std::size_t i = 0;
  detail::CommitGuard gone( [ & ] {
   f_held.erase( f_held.begin() , f_held.begin() + std::ptrdiff_t( i ) );
   } );
  while( ( i < f_held.size() ) && ( f_held[ i ].stamp <= m ) ) {
   ++i;
   f( std::move( f_held[ i - 1 ].item ) );
   }
  return( i );
  }

 /// the messages delivered by `consume()` appended to `out`, and their
 /// number; only the consumer calls it
 std::size_t takeInto( std::vector< T > & out ) {
  return( consume( [ & ]( T && x ) { out.push_back( std::move( x ) ); } ) );
  }

 /// the messages delivered by `consume()`; only the consumer calls it
 [[nodiscard]] std::vector< T > take( void ) {
  std::vector< T > out;
  takeInto( out );
  return( out );
  }

 /// true if no message was waiting or held at some moment of the call;
 /// only the consumer calls it
 [[nodiscard]] bool empty( void ) const {
  return( f_held.empty() && f_in.empty() );
  }

 /// the messages that the takes hold for a later one, past the largest
 /// stamp of their first pass
 [[nodiscard]] std::size_t held( void ) const { return( f_held.size() ); }

/*--------------------------------------------------------------------------*/
 private:
 /// a message and its stamp
 struct Stamped
 {
  std::uint64_t stamp;  ///< the order of its fetch-and-add
  T item;               ///< the message
  };

 MPSCInbox< Stamped , B > f_in;   ///< the messages with their stamps
 std::vector< Stamped > f_held;  ///< those taken and not yet delivered
 /// the counter of the stamps, on a line of its own
 alignas( 64 ) std::atomic< std::uint64_t > f_stamp{ 0 };

 };  // end( class OrderedMPSCInbox )

/*--------------------------------------------------------------------------*/

}  // end( namespace ADS )

/*--------------------------------------------------------------------------*/
/*-------------------------- IMPLEMENTATION --------------------------------*/
/*--------------------------------------------------------------------------*/

#include "ADS/concurrent/impl/MPSCInbox.tpp"

/*--------------------------------------------------------------------------*/

#endif /* MPSCInbox.h included */

/*--------------------------------------------------------------------------*/
/*-------------------------- End File MPSCInbox.h --------------------------*/
/*--------------------------------------------------------------------------*/
