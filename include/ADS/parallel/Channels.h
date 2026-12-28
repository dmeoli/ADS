/*--------------------------------------------------------------------------*/
/*---------------------------- File Channels.h -----------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * The channels between the long-lived workers of an executor [see
 * `Executor.h`], beyond the book: \f$ p \f$ workers, each with an inbox,
 * where any worker pushes a batch of messages for another one and the owner
 * of the inbox drains it. All the families of channels have one interface,
 * the concept `ChannelFamily`: `tryPush( from , to , m )` pushes the
 * messages of the span \f$ m \f$ from the worker `from` to the inbox of the
 * worker `to` and returns how many it pushed (all of them but in a bounded
 * family, which pushes those that fit), `drain( me , f )` calls `f( x )` on
 * each message \f$ x \f$ found in the inbox of `me`, moved, and returns how
 * many, and `port( i )` binds both to the worker \f$ i \f$. The messages of
 * a worker to another come out in the order in which it pushed them; those
 * of different senders interleave in any order. The families differ in what
 * an inbox is (see \ref theory_parallel_channels):
 *
 * - `LockedChannels`, the portable baseline: an inbox is a vector under a
 *   lock, by default the lock of the executor (`lock_type`), which a push
 *   appends to and a drain swaps with an empty one, so that each takes the
 *   lock once per batch;
 * - `InboxChannels`: an inbox is an `MPSCInbox` [see `MPSCInbox.h`], with a
 *   lane for each thread that sends to it, found by the index of the
 *   thread, on which a push puts the batch as one message, by one store
 *   of a count, and that a drain takes whole, lane after lane; a lane and
 *   its first block are made at the first push of its thread into that
 *   inbox, so that \f$ \ell \f$ pairs that communicate take
 *   \f$ \ell ( 512 + 16 + 64 \cdot \mathrm{sizeof}( \text{vector} ) ) \f$
 *   bytes on 64-bit machines besides the blocks of a backlog and the
 *   batches, \f$ p^2 \f$ of them when all the workers send to all;
 * - `LaneChannels`: an inbox is an `MPSCQueue` [see `MPSCQueue.h`], with a
 *   lane of blocks for each sender, so that the senders never meet;
 * - `MeshChannels`: a queue `SPSCQueue` [see `SPSCQueue.h`] for each
 *   ordered pair of workers, the mesh of the farms and of the all-to-all of
 *   FastFlow, bounded, a batch pushed by one store of a tail and a queue
 *   drained by one store of a head, the drain scanning the \f$ p \f$
 *   places of its worker; a queue is made at the first push of its pair,
 *   so that \f$ \ell \f$ pairs that communicate take \f$ \ell \f$ queues
 *   and the others a pointer each, \f$ 8 p^2 \f$ bytes in all on 64-bit
 *   machines (1.2 MB at \f$ p = 384 \f$, where the \f$ p^2 \f$ queues of
 *   1024 messages of 16 bytes would take 2.4 GB). Since 0.2.0 a drain
 *   rings a doorbell and visits only the queues that it names (`Doorbell`,
 *   the default; `NoDoorbell` scans), and the queue of a pair may grow by
 *   segments of 64 places up to its capacity (`SegmentedRing`; the default
 *   `FixedRing` makes it whole).
 *
 * `DefaultChannels< Msg , E >` is the family to use on the executor `E`,
 * chosen by the measures of `bench/runtime.cpp` (see
 * \ref theory_parallel_channels): the mesh, on every executor measured.
 *
 * The contracts [see `Contract.h`]: \f$ p \ge 1 \f$ workers, the indices of
 * the workers in \f$ [ 0 , p ) \f$; only the worker `from` pushes as
 * `from`, and only the worker `me` drains its inbox. The messages are
 * movable.
 *
 * The exception contract of the family (since 0.2.0; before, `f` was
 * not to throw; see \ref theory_concurrent_exceptions), that of
 * `SPSCQueue::consume()`: a call of `f` that throws in `drain()` lets the
 * exception through after the message handed to it, and those before it,
 * have left the inbox, and the messages after it stay there, in their
 * order, for the next drain, each handed once; a `tryPush()` that throws
 * (the copy of a message, an allocation) pushes none of its messages.
 *
 * \see M. Aldinucci, M. Danelutto, P. Kilpatrick, M. Meneghin, M.
 *      Torquati, An efficient unbounded lock-free queue for multi-core
 *      systems, Euro-Par 2012, LNCS 7484, 662-673, 2012,
 *      doi:10.1007/978-3-642-32820-6_65
 * \see M. Aldinucci, M. Danelutto, P. Kilpatrick, M. Torquati, FastFlow:
 *      high-level and efficient streaming on multicore, in S. Pllana,
 *      F. Xhafa (eds.), Programming Multi-core and Many-core Computing
 *      Systems, Wiley, 261-280, 2017, doi:10.1002/9781119332015.ch13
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

#ifndef __ADS_Channels
 #define __ADS_Channels
/* self-identification: #endif constant */

/*--------------------------------------------------------------------------*/
/*------------------------------ INCLUDES ----------------------------------*/
/*--------------------------------------------------------------------------*/

#include "ADS/Contract.h"
#include "ADS/concurrent/MPSCInbox.h"
#include "ADS/concurrent/MPSCQueue.h"
#include "ADS/concurrent/SPSCQueue.h"
#include "ADS/concurrent/impl/Spin.tpp"
#include "ADS/parallel/Executor.h"

#include <atomic>
#include <bit>
#include <concepts>
#include <cstdint>
#include <cstddef>
#include <memory>
#include <mutex>
#include <span>
#include <utility>
#include <vector>

/*--------------------------------------------------------------------------*/
/*--------------------------- NAMESPACE ------------------------------------*/
/*--------------------------------------------------------------------------*/

namespace ADS
{

/// the families of channels among \f$ p \f$ workers: `tryPush( from , to ,
/// m )` pushes a span of messages and returns how many, `drain( me , f )`
/// calls \f$ f \f$ on the messages of the inbox of `me` and returns how
/// many, `size()` is \f$ p \f$
template< class C >
concept ChannelFamily = requires( C & c , const C & k , std::size_t i ,
				  std::span< const typename C::Message > m ,
				  void ( &f )( typename C::Message && ) )
{
 { k.size() } -> std::convertible_to< std::size_t >;
 { c.tryPush( i , i , m ) } -> std::convertible_to< std::size_t >;
 { c.drain( i , f ) } -> std::convertible_to< std::size_t >;
 };

/*--------------------------------------------------------------------------*/
/*--------------------------- CLASS ChannelPort ----------------------------*/
/*--------------------------------------------------------------------------*/

/// the channels of a family seen by one worker
template< class C >
class ChannelPort
{
 public:
 /// the port of the worker \f$ i \f$ on the channels \f$ c \f$
 ChannelPort( C & c , std::size_t i ) : f_c( &c ) , f_me( i ) { }

 /// the messages of \f$ m \f$ pushed to the inbox of `to`, as many as fit
 std::size_t tryPush( std::size_t to ,
		      std::span< const typename C::Message > m ) {
  return( f_c->tryPush( f_me , to , m ) );
  }

 /// the calls `f( x )` on the messages of the inbox of the worker
 template< class F >
 std::size_t drain( F && f ) {
  return( f_c->drain( f_me , std::forward< F >( f ) ) );
  }

 /// the worker of the port
 [[nodiscard]] std::size_t index( void ) const { return( f_me ); }

 private:
 C * f_c;           ///< the channels
 std::size_t f_me;  ///< the worker
 };  // end( class ChannelPort )

/*--------------------------------------------------------------------------*/
/*-------------------------- CLASS LockedChannels --------------------------*/
/*--------------------------------------------------------------------------*/

/// the inboxes as vectors under a lock, the portable baseline
template< class Msg , class Lock = std::mutex >
class LockedChannels
{

/*--------------------------------------------------------------------------*/
 public:
 using Message = Msg;  ///< the type of the messages
 /// whether a push may push fewer messages than given
 static constexpr bool bounded = false;

 /// the inboxes of \f$ p \f$ workers
 /// \pre \f$ p \ge 1 \f$
 ADS_LEVEL_TAG explicit LockedChannels( std::size_t p ) : f_box( p ) {
  ADS_PRE( p >= 1 );
  for( auto & b : f_box )
   b = std::make_unique< Box >();
  }

 /// the number \f$ p \f$ of the workers
 [[nodiscard]] std::size_t size( void ) const { return( f_box.size() ); }

 /// the messages of \f$ m \f$ appended to the inbox of `to` under its
 /// lock, all of them
 ///
 /// In pseudocode (beyond the book):
 /// \f[
 /// \class{pseudocode}{\begin{array}{r@{\quad}l}
 /// 1 & \textbf{function}\ \mathrm{tryPush}( \mathit{from} , \mathit{to} , m
 ///     ) \cr
 /// 2 & \quad \text{under the lock of } \mathit{to} \text{: append } m
 ///     \text{ to its vector } V_{\mathit{to}} \text{, and publish }
 ///     |V_{\mathit{to}}| \cr
 /// 3 & \quad \textbf{return}\ |m|
 /// \end{array}}
 /// \f]
 /// \pre `from` and `to` are workers
 ADS_LEVEL_TAG std::size_t tryPush( std::size_t from , std::size_t to ,
				    std::span< const Msg > m ) {
  ADS_PRE( ( from < size() ) && ( to < size() ) );
  if( m.empty() )
   return( 0 );
  Box & b = *f_box[ to ];
  std::lock_guard< Lock > g( b.lock );
  b.items.insert( b.items.end() , m.begin() , m.end() );
  b.count.store( b.items.size() , std::memory_order_release );
  return( m.size() );
  }

 /// the calls `f( x )` on the messages of the inbox of `me`, in the order
 /// of their pushes, and their number
 ///
 /// In pseudocode (beyond the book), \f$ W \f$ an empty vector of `me`:
 /// \f[
 /// \class{pseudocode}{\begin{array}{r@{\quad}l}
 /// 1 & \textbf{function}\ \mathrm{drain}( \mathit{me} , f ) \cr
 /// 2 & \quad \textbf{if}\ \text{the published size is } 0\ \textbf{then}
 ///     \ \textbf{return}\ 0\quad \triangleright\ \text{no lock taken} \cr
 /// 3 & \quad \text{under the lock of } \mathit{me} \text{: swap }
 ///     V_{\mathit{me}} \text{ and } W \text{, and publish } 0 \cr
 /// 4 & \quad \textbf{foreach}\ x \in W\ \textbf{do}\ f( x ) \cr
 /// 5 & \quad \textbf{return}\ |W| \text{, after emptying } W
 /// \end{array}}
 /// \f]
 /// \pre `me` is a worker
 template< class F >
 ADS_LEVEL_TAG std::size_t drain( std::size_t me , F && f ) {
  ADS_PRE( me < size() );
  Box & b = *f_box[ me ];
  std::size_t n = 0;
  if( ! b.taken.empty() ) {  // those that a call of f that threw left
   n = deliver( b , f );
   b.taken.clear();
   b.at = 0;
   }
  if( b.count.load( std::memory_order_acquire ) == 0 )
   return( n );
  {
   std::lock_guard< Lock > g( b.lock );
   std::swap( b.items , b.taken );
   b.count.store( 0 , std::memory_order_relaxed );
   }
  n += deliver( b , f );
  b.taken.clear();
  b.at = 0;
  return( n );
  }

 /// the channels seen by the worker \f$ i \f$
 [[nodiscard]] ChannelPort< LockedChannels > port( std::size_t i ) {
  return( ChannelPort< LockedChannels >( *this , i ) );
  }

/*--------------------------------------------------------------------------*/
 private:
 /// an inbox, on lines of its own
 struct alignas( 128 ) Box
 {
  Lock lock;                              ///< the lock of the inbox
  std::vector< Msg > items;               ///< the messages, under it
  std::atomic< std::size_t > count{ 0 };  ///< their number, published
  std::vector< Msg > taken;               ///< the owner's, drained
  std::size_t at = 0;                     ///< the first not handed
  };

 /// the calls f( x ) on the messages of `taken` from `at` on, `at` past
 /// each before its call, so that a call that throws leaves the others
 template< class F >
 static std::size_t deliver( Box & b , F & f ) {
  const std::size_t a = b.at;
  while( b.at < b.taken.size() )
   f( std::move( b.taken[ b.at++ ] ) );
  return( b.at - a );
  }

 std::vector< std::unique_ptr< Box > > f_box;  ///< one per worker
 };  // end( class LockedChannels )

/*--------------------------------------------------------------------------*/
/*-------------------------- CLASS InboxChannels ---------------------------*/
/*--------------------------------------------------------------------------*/

/// the inboxes as lanes of batches, one per sending thread [see
/// `MPSCInbox.h`]
template< class Msg >
class InboxChannels
{

/*--------------------------------------------------------------------------*/
 public:
 using Message = Msg;  ///< the type of the messages
 /// whether a push may push fewer messages than given
 static constexpr bool bounded = false;

 /// the inboxes of \f$ p \f$ workers
 /// \pre \f$ p \ge 1 \f$
 ADS_LEVEL_TAG explicit InboxChannels( std::size_t p ) : f_box( p ) {
  ADS_PRE( p >= 1 );
  for( auto & b : f_box )
   b = std::make_unique< Box >();
  }

 /// the number \f$ p \f$ of the workers
 [[nodiscard]] std::size_t size( void ) const { return( f_box.size() ); }

 /// the messages of \f$ m \f$ pushed to the inbox of `to` as one batch,
 /// all of them
 ///
 /// In pseudocode (the push of a lane, beyond the book):
 /// \f[
 /// \class{pseudocode}{\begin{array}{r@{\quad}l}
 /// 1 & \textbf{function}\ \mathrm{tryPush}( \mathit{from} , \mathit{to} , m
 ///     ) \cr
 /// 2 & \quad \mathrm{push}( I_{\mathit{to}} , \text{a copy of } m )\quad
 ///     \triangleright\ \text{one message, one store} \cr
 /// 3 & \quad \textbf{return}\ |m|
 /// \end{array}}
 /// \f]
 /// \pre `from` and `to` are workers
 ADS_LEVEL_TAG std::size_t tryPush( std::size_t from , std::size_t to ,
				    std::span< const Msg > m ) {
  ADS_PRE( ( from < size() ) && ( to < size() ) );
  if( m.empty() )
   return( 0 );
  f_box[ to ]->inbox.push( std::vector< Msg >( m.begin() , m.end() ) );
  return( m.size() );
  }

 /// the calls `f( x )` on the messages of the inbox of `me`, the batches
 /// of each sender in the order of their pushes, and their number
 ///
 /// In pseudocode (beyond the book):
 /// \f[
 /// \class{pseudocode}{\begin{array}{r@{\quad}l}
 /// 1 & \textbf{function}\ \mathrm{drain}( \mathit{me} , f ) \cr
 /// 2 & \quad L \gets \mathrm{take}( I_{\mathit{me}} )\quad \triangleright
 ///     \ \text{lane after lane, the oldest batch first} \cr
 /// 3 & \quad \textbf{foreach}\ \text{batch } b \in L\ \textbf{do}
 ///     \ \textbf{foreach}\ x \in b\ \textbf{do}\ f( x ) \cr
 /// 4 & \quad \textbf{return}\ \text{the messages of } L
 /// \end{array}}
 /// \f]
 /// \pre `me` is a worker
 template< class F >
 ADS_LEVEL_TAG std::size_t drain( std::size_t me , F && f ) {
  ADS_PRE( me < size() );
  Box & b = *f_box[ me ];
  std::size_t n = 0;
  if( b.at < b.rest.size() ) {  // the batch that a call of f that threw left
   while( b.at < b.rest.size() ) {
    ++n;
    f( std::move( b.rest[ b.at++ ] ) );
    }
   b.rest.clear();
   }
  if( b.inbox.empty() )
   return( n );
  b.inbox.consume( [ & ]( std::vector< Msg > && v ) {
   std::size_t i = 0;
   detail::CommitGuard keep( [ & ] {  // the rest of v, after a throw
    if( i < v.size() ) {
     b.rest = std::move( v );
     b.at = i;
     }
    } );
   while( i < v.size() ) {
    ++n;
    f( std::move( v[ i++ ] ) );
    }
   } );
  return( n );
  }

 /// the channels seen by the worker \f$ i \f$
 [[nodiscard]] ChannelPort< InboxChannels > port( std::size_t i ) {
  return( ChannelPort< InboxChannels >( *this , i ) );
  }

 /// the lanes of the inbox of `me`, one for each thread that pushed into
 /// it, made at its first push [see `MPSCInbox::lanes()`]
 /// \pre `me` is a worker
 ADS_LEVEL_TAG [[nodiscard]] std::size_t lanes( std::size_t me ) const {
  ADS_PRE( me < size() );
  return( f_box[ me ]->inbox.lanes() );
  }

/*--------------------------------------------------------------------------*/
 private:
 /// an inbox, on lines of its own
 struct alignas( 128 ) Box
 {
  MPSCInbox< std::vector< Msg > > inbox;  ///< the batches
  std::vector< Msg > rest;  ///< a batch left by a call that threw
  std::size_t at = 0;       ///< its first message not handed
  };

 std::vector< std::unique_ptr< Box > > f_box;  ///< one per worker
 };  // end( class InboxChannels )

/*--------------------------------------------------------------------------*/
/*--------------------------- CLASS LaneChannels ---------------------------*/
/*--------------------------------------------------------------------------*/

/// the inboxes as queues with a lane per sender [see `MPSCQueue.h`]
template< class Msg , std::size_t B = 256 >
class LaneChannels
{

/*--------------------------------------------------------------------------*/
 public:
 using Message = Msg;  ///< the type of the messages
 /// whether a push may push fewer messages than given
 static constexpr bool bounded = false;

 /// the inboxes of \f$ p \f$ workers, with the \f$ p \f$ lanes of each
 /// \pre \f$ p \ge 1 \f$
 ADS_LEVEL_TAG explicit LaneChannels( std::size_t p )
     : f_box( p ) , f_lane( p * p ) {
  ADS_PRE( p >= 1 );
  for( auto & b : f_box )
   b = std::make_unique< Box >();
  for( std::size_t to = 0 ; to < p ; ++to )
   for( std::size_t from = 0 ; from < p ; ++from )
    f_lane[ from * p + to ] = f_box[ to ]->queue.producer();
  }

 /// the number \f$ p \f$ of the workers
 [[nodiscard]] std::size_t size( void ) const { return( f_box.size() ); }

 /// the messages of \f$ m \f$ pushed to the lane of `from` in the inbox of
 /// `to`, all of them
 ///
 /// In pseudocode (beyond the book):
 /// \f[
 /// \class{pseudocode}{\begin{array}{r@{\quad}l}
 /// 1 & \textbf{function}\ \mathrm{tryPush}( \mathit{from} , \mathit{to} , m
 ///     ) \cr
 /// 2 & \quad \mathrm{pushMany}( \text{the lane of } \mathit{from}
 ///     \text{ in } Q_{\mathit{to}} , m )\quad \triangleright\ \text{one}
 ///     \text{ store per block filled} \cr
 /// 3 & \quad \textbf{return}\ |m|
 /// \end{array}}
 /// \f]
 /// \pre `from` and `to` are workers
 ADS_LEVEL_TAG std::size_t tryPush( std::size_t from , std::size_t to ,
				    std::span< const Msg > m ) {
  ADS_PRE( ( from < size() ) && ( to < size() ) );
  f_lane[ from * size() + to ].pushMany( m.begin() , m.size() );
  return( m.size() );
  }

 /// the calls `f( x )` on the messages of the inbox of `me`, lane by lane,
 /// and their number
 ///
 /// In pseudocode (beyond the book):
 /// \f[
 /// \class{pseudocode}{\begin{array}{r@{\quad}l}
 /// 1 & \textbf{function}\ \mathrm{drain}( \mathit{me} , f ) \cr
 /// 2 & \quad n \gets 0 \cr
 /// 3 & \quad \textbf{repeat} \cr
 /// 4 & \qquad k \gets \mathrm{consume}( Q_{\mathit{me}} , f , B );
 ///     \ n \gets n + k\quad \triangleright\ f \text{ on the items in}
 ///     \text{ place} \cr
 /// 5 & \quad \textbf{until}\ k = 0 \cr
 /// 6 & \quad \textbf{return}\ n
 /// \end{array}}
 /// \f]
 /// \pre `me` is a worker
 template< class F >
 ADS_LEVEL_TAG std::size_t drain( std::size_t me , F && f ) {
  ADS_PRE( me < size() );
  Box & b = *f_box[ me ];
  std::size_t n = 0;
  while( const std::size_t k = b.queue.consume( f , B ) )
   n += k;
  return( n );
  }

 /// the channels seen by the worker \f$ i \f$
 [[nodiscard]] ChannelPort< LaneChannels > port( std::size_t i ) {
  return( ChannelPort< LaneChannels >( *this , i ) );
  }

/*--------------------------------------------------------------------------*/
 private:
 /// an inbox, on lines of its own
 struct alignas( 128 ) Box
 {
  MPSCQueue< Msg , B > queue;  ///< the lanes
  };

 std::vector< std::unique_ptr< Box > > f_box;  ///< one per worker
 /// the lane of each sender in each inbox, the sender first
 std::vector< typename MPSCQueue< Msg , B >::Producer > f_lane;
 };  // end( class LaneChannels )

/*--------------------------------------------------------------------------*/
/*--------------------------- CLASS MeshChannels ---------------------------*/
/*--------------------------------------------------------------------------*/

/// the policy of `MeshChannels` that rings a doorbell per pair: a bit per
/// sender in words of the receiver, set by a push, so that a drain visits
/// only the queues with messages (the default, since 0.2.0)
struct Doorbell
{
 static constexpr bool ring = true;  ///< the bits kept
 };

/// the policy of `MeshChannels` with no doorbell: a drain scans the
/// \f$ p \f$ queues to its worker, as before 0.2.0
struct NoDoorbell
{
 static constexpr bool ring = false;  ///< no bit kept
 };

/// the policy of `MeshChannels` whose queue of a pair is an `SPSCQueue` of
/// \f$ c \f$ places, made whole at the first push of the pair (the default)
struct FixedRing
{
 /// the queue of a pair
 template< class T >
 using queue = SPSCQueue< T >;
 };

/// the policy of `MeshChannels` whose queue of a pair is a
/// `SegmentedSPSCQueue` of segments of 64 places up to the cap \f$ c \f$
/// (since 0.2.0), so that a pair that holds few messages takes one segment
struct SegmentedRing
{
 /// the queue of a pair
 template< class T >
 using queue = SegmentedSPSCQueue< T >;
 };

/// the bounded queues of the pairs of workers [see `SPSCQueue.h`], each
/// made at the first push of its pair, with a doorbell per receiver (since
/// 0.2.0) unless `Bell` is `NoDoorbell`, and of capacity \f$ c \f$ made
/// at once, or by segments up to \f$ c \f$ if `Ring` is `SegmentedRing`
/// (since 0.2.0)
///
/// The doorbell of a receiver is \f$ \lceil p / 64 \rceil \f$ words on
/// lines of their own, a bit per sender. A push that puts messages in a
/// queue then makes a fence sequentially consistent and sets the bit of its
/// sender, if it does not read it set; a drain takes the words that are not
/// 0 by exchanges, makes a fence sequentially consistent if it took a bit,
/// and consumes only the queues of the bits taken, from a sender that turns
/// at each call. A message is never left without its bit: if the fence of
/// the push comes before that of the drain in the single total order
/// \f$ S \f$, the drain reads the tail of the queue after the push and
/// consumes the message (its bit, set before or by an earlier push, was
/// taken by the exchange or is still set); otherwise the push reads its bit
/// after the exchange, i.e., cleared or set again, and a clear bit is set.
/// A drain then costs \f$ \lceil p / 64 \rceil \f$ reads plus a consume
/// per sender that pushed, instead of \f$ p \f$ reads of the tails of the
/// queues, and a push a fence plus, at most, one read-modify-write on a
/// line of the receiver. A call of `f` that throws sets again the bits of
/// the queues not drained.
template< class Msg , class Bell = Doorbell , class Ring = FixedRing >
class MeshChannels
{

/*--------------------------------------------------------------------------*/
 public:
 using Message = Msg;  ///< the type of the messages
 /// the queue of a pair
 using Queue = typename Ring::template queue< Msg >;
 /// whether a push may push fewer messages than given
 static constexpr bool bounded = true;

 /// the channels of \f$ p \f$ workers, whose queues of capacity \f$ c \f$
 /// are made at the first push of each pair (since 0.2.0; all
 /// \f$ p^2 \f$ at once before), so that only the pairs that talk hold one
 /// \pre \f$ p \ge 1 \f$, \f$ c \ge 2 \f$ a power of 2
 ADS_LEVEL_TAG explicit MeshChannels( std::size_t p , std::size_t c = 1024 )
     : f_q( new std::atomic< Queue * >[ p * p ] { } ) , f_start( p ) ,
       f_capacity( c ) , f_words( ( p + 63 ) / 64 ) ,
       f_rows( ( f_words + kPerRow - 1 ) / kPerRow ) {
  ADS_PRE( p >= 1 );
  ADS_PRE( ( c >= 2 ) && ( ( c & ( c - 1 ) ) == 0 ) );
  if constexpr( Bell::ring ) {
   f_bell.reset( new Row[ p * f_rows ] );
   for( Start & t : f_start )
    t.got.assign( f_words , 0 );
   }
  }

 /// no copy, since the workers share the queues by their addresses
 MeshChannels( const MeshChannels & ) = delete;
 /// no copy, since the workers share the queues by their addresses
 MeshChannels & operator=( const MeshChannels & ) = delete;

 /// frees the queues made
 ~MeshChannels() {
  for( std::size_t i = 0 , m = size() * size() ; i < m ; ++i )
   delete f_q[ i ].load( std::memory_order_acquire );
  }

 /// the number \f$ p \f$ of the workers
 [[nodiscard]] std::size_t size( void ) const { return( f_start.size() ); }

 /// the first messages of \f$ m \f$ that fit in the queue from `from` to
 /// `to`, pushed by one store of its tail, and their number
 ///
 /// In pseudocode (beyond the book), \f$ Q_{\mathit{from} ,
 /// \mathit{to}} \f$ the queue of the pair:
 /// \f[
 /// \class{pseudocode}{\begin{array}{r@{\quad}l}
 /// 1 & \textbf{function}\ \mathrm{tryPush}( \mathit{from} , \mathit{to} , m
 ///     ) \cr
 /// 2 & \quad \textbf{return}\ \mathrm{pushMany}( Q_{\mathit{from} ,
 ///     \mathit{to}} , m )
 /// \end{array}}
 /// \f]
 /// \pre `from` and `to` are workers
 ADS_LEVEL_TAG std::size_t tryPush( std::size_t from , std::size_t to ,
				    std::span< const Msg > m ) {
  ADS_PRE( ( from < size() ) && ( to < size() ) );
  if( m.empty() )
   return( 0 );
  // only the worker from writes the place of the pair, which its first
  // push fills and publishes with a release
  auto & a = f_q[ to * size() + from ];
  Queue * q = a.load( std::memory_order_relaxed );
  if( ! q ) [[unlikely]] {
   q = new Queue( f_capacity );
   a.store( q , std::memory_order_release );
   }
  const std::size_t k = q->pushMany( m.begin() , m.size() );
  if constexpr( Bell::ring )
   if( k > 0 ) {
    // the tail published before the bit is read, against the exchange and
    // the fence of the drain [see the class]
    std::atomic_thread_fence( std::memory_order_seq_cst );
    std::atomic< std::uint64_t > & w = word( to , from / 64 );
    const std::uint64_t bit = std::uint64_t( 1 ) << ( from % 64 );
    if( ! ( w.load( std::memory_order_relaxed ) & bit ) )
     w.fetch_or( bit , std::memory_order_relaxed );
    }
  return( k );
  }

 /// the calls `f( x )` on the messages of the \f$ p \f$ queues to `me`,
 /// from a sender that turns at each call, and their number
 ///
 /// In pseudocode (beyond the book), \f$ s \f$ the first sender of `me`:
 /// \f[
 /// \class{pseudocode}{\begin{array}{r@{\quad}l}
 /// 1 & \textbf{function}\ \mathrm{drain}( \mathit{me} , f ) \cr
 /// 2 & \quad n \gets 0 \cr
 /// 3 & \quad \textbf{for}\ j \gets 0\ \textbf{to}\ p - 1\ \textbf{do}
 ///     \ n \gets n + \mathrm{consume}( Q_{( s + j ) \bmod p , \mathit{me}}
 ///     , f ) \cr
 /// 4 & \quad s \gets ( s + 1 ) \bmod p;\ \textbf{return}\ n
 /// \end{array}}
 /// \f]
 /// \pre `me` is a worker
 template< class F >
 ADS_LEVEL_TAG std::size_t drain( std::size_t me , F && f ) {
  ADS_PRE( me < size() );
  if constexpr( Bell::ring )
   return( ring( me , f ) );
  const std::size_t p = size();
  std::size_t & s = f_start[ me ].s;
  std::size_t n = 0;
  for( std::size_t j = 0 , from = s ; j < p ;
       ++j , from = ( from + 1 == p ? 0 : from + 1 ) )
   if( Queue * q = f_q[ me * p + from ].load( std::memory_order_acquire ) )
    n += q->consume( f );
  s = ( s + 1 == p ? 0 : s + 1 );
  return( n );
  }

 /// the queues made so far, one for each pair whose sender pushed; any
 /// thread may call it, and a queue made meanwhile may or may not be counted
 [[nodiscard]] std::size_t queues( void ) const {
  std::size_t k = 0;
  for( std::size_t i = 0 , m = size() * size() ; i < m ; ++i )
   k += f_q[ i ].load( std::memory_order_acquire ) != nullptr;
  return( k );
  }

 /// the channels seen by the worker \f$ i \f$
 [[nodiscard]] ChannelPort< MeshChannels > port( std::size_t i ) {
  return( ChannelPort< MeshChannels >( *this , i ) );
  }

/*--------------------------------------------------------------------------*/
 private:
 /// the words of a doorbell per line
 static constexpr std::size_t kPerRow = 8;

 /// the first sender of the next drain of a worker and the bits it took,
 /// on lines of their own
 struct alignas( 64 ) Start
 {
  std::size_t s = 0;                 ///< the sender
  std::vector< std::uint64_t > got;  ///< the bits taken, not yet drained
  };

 /// a line of the words of a doorbell
 struct alignas( 64 ) Row
 {
  std::atomic< std::uint64_t > w[ kPerRow ] = {};  ///< the words
  };

 /// the word i of the doorbell of the receiver to
 [[nodiscard]] std::atomic< std::uint64_t > & word( std::size_t to ,
						    std::size_t i ) {
  return( f_bell[ to * f_rows + i / kPerRow ].w[ i % kPerRow ] );
  }

 /// the drain of me by its doorbell
 ///
 /// In pseudocode (beyond the book), \f$ W \f$ the words of the doorbell
 /// of `me`:
 /// \f[
 /// \class{pseudocode}{\begin{array}{r@{\quad}l}
 /// 1 & \textbf{function}\ \mathrm{drain}( \mathit{me} , f ) \cr
 /// 2 & \quad G \gets \text{the bits of } W,\ \text{each word not 0
 ///     exchanged with 0}\quad \triangleright\ \text{acquire, release} \cr
 /// 3 & \quad \textbf{if}\ G = \emptyset\ \textbf{then return}\ 0 \cr
 /// 4 & \quad \text{fence}\quad \triangleright\ \text{sequentially
 ///     consistent} \cr
 /// 5 & \quad \textbf{foreach}\ \mathit{from} \in G \text{ from } s
 ///     \text{, then from } 0 \textbf{ do}\ n \gets n + \mathrm{consume}(
 ///     Q_{\mathit{from} , \mathit{me}} , f ) \cr
 /// 6 & \quad s \gets ( s + 1 ) \bmod p;\ \textbf{return}\ n
 /// \end{array}}
 /// \f]
 template< class F >
 std::size_t ring( std::size_t me , F & f ) {
  const std::size_t p = size();
  Start & t = f_start[ me ];
  const std::size_t s = t.s;
  t.s = ( s + 1 == p ? 0 : s + 1 );
  bool any = false;
  for( std::size_t i = 0 ; i < f_words ; ++i ) {
   std::atomic< std::uint64_t > & w = word( me , i );
   t.got[ i ] = w.load( std::memory_order_relaxed )
		  ? w.exchange( 0 , std::memory_order_acq_rel )
		  : 0;
   any |= t.got[ i ] != 0;
   }
  if( ! any )
   return( 0 );
  std::atomic_thread_fence( std::memory_order_seq_cst );
  // the bits not drained set again if a call of f throws
  detail::CommitGuard back( [ & ] {
   for( std::size_t i = 0 ; i < f_words ; ++i )
    if( t.got[ i ] )
     word( me , i ).fetch_or( t.got[ i ] , std::memory_order_relaxed );
   } );
  std::size_t n = 0;
  auto visit = [ & ]( std::size_t lo , std::size_t hi ) {
   for( std::size_t i = lo / 64 ; i * 64 < hi ; ++i ) {
    std::uint64_t m = t.got[ i ];
    if( i * 64 < lo )
     m &= ~std::uint64_t( 0 ) << ( lo - i * 64 );
    if( hi - i * 64 < 64 )
     m &= ( std::uint64_t( 1 ) << ( hi - i * 64 ) ) - 1;
    while( m ) {
     const unsigned b = unsigned( std::countr_zero( m ) );
     m &= m - 1;
     const std::size_t from = i * 64 + b;
     if( Queue * q = f_q[ me * p + from ].load( std::memory_order_acquire ) )
      n += q->consume( f );
     t.got[ i ] &= ~( std::uint64_t( 1 ) << b );
     }
    }
   };
  visit( s , p );
  visit( 0 , s );
  back.dismiss();
  return( n );
  }

 /// the queue from each sender to each receiver, the receiver first, none
 /// until the first push of the pair
 std::unique_ptr< std::atomic< Queue * >[] > f_q;
 std::vector< Start > f_start;  ///< one per worker
 std::size_t f_capacity;        ///< of each queue
 std::size_t f_words;           ///< the words of a doorbell
 std::size_t f_rows;            ///< the lines of a doorbell
 /// the doorbells, the lines of each receiver together; none without them
 std::unique_ptr< Row[] > f_bell;
 };  // end( class MeshChannels )

/*--------------------------------------------------------------------------*/
/*--------------------------- DEFAULT CHANNELS -----------------------------*/
/*--------------------------------------------------------------------------*/

/// the family of channels of an executor, as measured by
/// `bench/runtime.cpp` (see \ref theory_parallel_channels): the mesh on
/// every executor, which won the batches of 1 and of 64 messages and the
/// round trips on the pool, OpenMP and FastFlow, with the trees a tie; a
/// specialization may give an executor a family of its own
template< class E >
struct ChannelsOf
{
 /// the family for the messages `Msg`
 template< class Msg >
 using type = MeshChannels< Msg >;
 };

/// the family of channels to use on the executor `E`
template< class Msg , class E >
using DefaultChannels = typename ChannelsOf< E >::template type< Msg >;

/*--------------------------------------------------------------------------*/

}  // end( namespace ADS )

/*--------------------------------------------------------------------------*/

#endif /* Channels.h included */

/*--------------------------------------------------------------------------*/
/*------------------------- End File Channels.h ----------------------------*/
/*--------------------------------------------------------------------------*/
