/*--------------------------------------------------------------------------*/
/*---------------------- File engineered_runtime.cpp -----------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * Tests of the runtime of the long-lived workers, beyond the book, at the
 * level 3 of the contracts: run() and the locks of every executor compiled
 * in (the workers meet at a barrier, so that a run whose calls did not all
 * run at the same time fails instead of hanging; a job nested in a worker;
 * no worker, one worker, an exception; on oneTBB, more calls than its
 * threads and two runs at once; the witness of the calls that do not
 * begin, at the level 3; the order of the locks of the pool, with calls of
 * a pool nested below those of another and crossed between two threads;
 * a task stolen by a caller that waits, in a frame of its own), the
 * groups of tasks on every executor that has them (each task once, its
 * index, its token, trees of tasks and of groups, groups nested in bulk(),
 * run() and tasks, the first exception, cancel(), wait_any() racing with
 * the tasks, a wait inside a task of its group refused, a wait that makes
 * only the tasks of its group), the families of channels (one
 * worker sending to itself, empty batches, a mesh of capacity 2 that takes
 * part of a batch, the order of the messages of each pair of workers, the
 * counts of random traffic), the farm with feedback (no task, a tree of
 * tasks against its sequential sum, a master that stops it, the farm of no
 * worker, an exception of a worker), and the mailbox with the detection of
 * the termination on every family and batch (no work at all, all the work
 * on one worker, random trees spread by hashing, against their sequential
 * count, checking that no worker sees the end before the last node); the
 * try_lock() of every lock, isRunCaller() on every executor, the indices
 * of the workers and of the master of the farm; the stop of the mailbox by
 * a worker and by another thread racing with the sends, every message
 * handed once by a poll or by leftovers(), and the sends that never wait
 * on full queues; the coalescing of the outboxes (the runs of a key closed
 * by a refused merge, the map emptied by a push that takes part of a batch
 * and kept by one that takes nothing, the merges after a stop) and the
 * shortest paths by many workers with merges on every family, against
 * Dijkstra's; the audit at a quiescent point by a Shadow and by a
 * predicate of the consumer, which catch a corrupted state; several runs
 * of one stealing frontier, the second resumed from the leftovers of the
 * first. The tests of a run that would hang end the program after a
 * watchdog (the label `hangs` of ctest).
 *
 * \author Donato Meoli \n
 *         Dipartimento di Informatica \n
 *         Università di Pisa \n
 *
 * \copyright &copy; by Donato Meoli
 */
/*--------------------------------------------------------------------------*/
/*------------------------------ INCLUDES ----------------------------------*/
/*--------------------------------------------------------------------------*/

#include "ADSTest.h"
#include "ThrowingTypes.h"

#include "ADS/Modification.h"
#include "ADS/Stopwatch.h"
#include "ADS/concurrent/AtomicMinMax.h"
#include "ADS/concurrent/Incumbent.h"
#include "ADS/concurrent/SpinBarrier.h"
#include "ADS/concurrent/StealablePriorityQueue.h"
#include "ADS/concurrent/WorkPool.h"
#include "ADS/dictionary/DenseHashMap.h"
#include "ADS/dictionary/FlatHashTable.h"
#include "ADS/parallel/Channels.h"
#include "ADS/parallel/ContextExecutor.h"
#include "ADS/parallel/Executor.h"
#include "ADS/parallel/FastFlowExecutor.h"
#include "ADS/parallel/Farm.h"
#include "ADS/parallel/Mailbox.h"
#include "ADS/parallel/OpenMPExecutor.h"
#include "ADS/parallel/TBBExecutor.h"
#include "ADS/parallel/ThreadPool.h"

#if defined( ADS_WITH_TBB )
 #include <tbb/global_control.h>
#endif

#include <algorithm>
#include <atomic>
#include <barrier>
#include <chrono>
#include <cstdint>
#include <cstdlib>
#include <functional>
#include <future>
#include <iostream>
#include <latch>
#include <mutex>
#include <optional>
#include <queue>
#include <random>
#include <set>
#include <span>
#include <stdexcept>
#include <thread>
#include <type_traits>
#include <utility>
#include <vector>

/*--------------------------------------------------------------------------*/
/*------------------------------- USING ------------------------------------*/
/*--------------------------------------------------------------------------*/

using namespace ADS;

namespace
{

#if defined( ADS_WITH_TBB )
/// the threads that the tests of TBB may ask for, at most 4
std::size_t tbbThreads( void )
{
 return(
   std::clamp< std::size_t >( std::thread::hardware_concurrency() , 1 , 4 ) );
 }
#endif

/// f( ex ) on each executor with workers: Sequential, pools of 1, 2, 3 and
/// 8 threads, a pool whose workers sleep at once, and the executors of the
/// libraries compiled in
template< class F >
void onEach( F && f )
{
 Sequential s;
 f( s );
 for( std::size_t p : { 1 , 2 , 3 , 8 } ) {
  ThreadPool pool( p );
  f( pool );
  }
 {
  ThreadPool lazy( 4 , 0 , 0 );  // workers that sleep at once
  f( lazy );
  }
 {
  ThreadPool brief( 4 , 0 , 1000000 );  // a budget from 0 to 1 ms
  f( brief );
  }
#if defined( _OPENMP )
 OpenMPExecutor omp( 4 );
 f( omp );
#endif
#if defined( ADS_WITH_FASTFLOW )
 FastFlowExecutor ff( 3 , false );
 f( ff );
#endif
#if defined( ADS_WITH_TBB )
 TBBExecutor tbb( tbbThreads() );
 f( tbb );
#endif
 }

/// a barrier of p workers that fails after 20 s instead of hanging
class Meet
{
 public:
 explicit Meet( std::size_t p ) : f_p( p ) { }
 void wait( void ) {
  f_in.fetch_add( 1 );
  const auto end =
    std::chrono::steady_clock::now() + std::chrono::seconds( 20 );
  while( f_in.load() < f_p ) {
   if( std::chrono::steady_clock::now() > end )
    throw( ADS::test::Failure( "the workers did not run together" ) );
   std::this_thread::yield();
   }
  }

 private:
 std::size_t f_p;
 std::atomic< std::size_t > f_in{ 0 };
 };

/// f() on a thread of its own, the test failed if it has not returned
/// within s seconds: the program then ends at once, since the threads that
/// hang cannot be joined
template< class F >
void within( int s , F && f )
{
 auto r = std::async( std::launch::async , std::forward< F >( f ) );
 if( r.wait_for( std::chrono::seconds( s ) ) != std::future_status::ready ) {
  std::cout << "FAILED: no return within " << s << " s" << std::endl;
  std::_Exit( 1 );
  }
 r.get();
 }

/// the mixing of 64 bits of SplitMix64
std::uint64_t mix( std::uint64_t x )
{
 x += 0x9E3779B97F4A7C15ull;
 x = ( x ^ ( x >> 30 ) ) * 0xBF58476D1CE4E5B9ull;
 x = ( x ^ ( x >> 27 ) ) * 0x94D049BB133111EBull;
 return( x ^ ( x >> 31 ) );
 }

/// a node of a random tree: its key and its depth
struct Node
{
 std::uint64_t key;
 std::uint32_t depth;
 };

/// the children of a node of the random tree of the seed: 0 to 3 of them
/// above the depth d, none at d
template< class F >
void children( const Node & v , std::uint32_t d , std::uint64_t seed , F && f )
{
 if( v.depth >= d )
  return;
 const std::uint64_t h = mix( v.key ^ seed );
 const unsigned c = unsigned( h & 3 ) + ( v.depth < 3 ? 1 : 0 );
 for( unsigned j = 0 ; j < c ; ++j )
  f( Node{ mix( h + j + 1 ) , v.depth + 1 } );
 }

/// the nodes of the random tree of the seed, counted on one thread
std::uint64_t treeSize( std::uint32_t d , std::uint64_t seed )
{
 std::vector< Node > stack{ Node{ seed , 0 } };
 std::uint64_t n = 0;
 while( ! stack.empty() ) {
  const Node v = stack.back();
  stack.pop_back();
  ++n;
  children( v , d , seed , [ & ]( Node c ) { stack.push_back( c ); } );
  }
 return( n );
 }

/// the size of an executor with run(): its threads, 1 for Sequential
template< class E >
std::size_t workersOf( E & ex )
{
 return( ex.concurrency() );
 }

}  // end( namespace )

/*--------------------------------------------------------------------------*/
/*-------------------------------- TESTS -----------------------------------*/
/*--------------------------------------------------------------------------*/

// the p calls of run() at the same time, each once; fewer workers than
// threads; none; a job nested in each worker; an exception after the
// barrier, thrown again once all have returned; runs one after another
ADS_TEST( "worker-run" )
{
 onEach( []( auto & ex ) {
  static_assert( WorkerExecutor< std::remove_reference_t< decltype( ex ) > > );
  const std::size_t P = workersOf( ex );
  for( std::size_t p :
       { P , std::size_t( 1 ) , std::size_t( 0 ) , ( P + 1 ) / 2 } )
   for( int round = 0 ; round < 3 ; ++round ) {
    Meet meet( p );
    std::vector< std::atomic< int > > calls( p );
    std::vector< long > sums( p , 0 );
    ex.run( p , [ & ]( std::size_t i ) {
     calls[ i ].fetch_add( 1 );
     meet.wait();
     // a job nested in the worker, on the same executor
     sums[ i ] = parallelReduce(
       ex , 0 , 5000 , 0L ,
       [ & ]( std::size_t lo , std::size_t hi ) {
	long s = 0;
	for( std::size_t j = lo ; j < hi ; ++j )
	 s += long( j + i );
	return( s );
        } ,
       std::plus<>() , 64 );
     } );
    for( std::size_t i = 0 ; i < p ; ++i ) {
     CHECK( calls[ i ].load() == 1 );
     CHECK( sums[ i ] == 4999L * 5000L / 2 + 5000L * long( i ) );
     }
    }
  if( P >= 2 ) {
   Meet meet( P );
   std::atomic< std::size_t > done{ 0 };
   CHECK_THROWS( ex.run( P ,
			 [ & ]( std::size_t i ) {
			  meet.wait();
			  if( i == 1 )
			   throw( std::runtime_error( "worker" ) );
			  done.fetch_add( 1 );
			  } ) ,
		 std::runtime_error );
   CHECK( done.load() == P - 1 );
   }
  } );
 }

// a run of more than one call nested in a call of the pool, which could wait
// forever for the workers that the enclosing call holds, refused by its
// precondition at every level of the contracts, 0 included: in a call of
// bulk() on any thread, in a worker of a run, in invoke(); a nested run of
// one call, and a run of another pool, allowed, the latter refused when a
// run of that pool is open (calls of bulk() that open runs at once); the
// pool still runs afterwards; under a watchdog, since the run refused would
// hang
ADS_TEST( "worker-run-nested" )
{
 within( 60 , [] {
  ThreadPool pool( 4 ) , other( 2 );
  std::atomic< int > refused{ 0 } , allowed{ 0 } , other_ran{ 0 };
  auto nested = [ & ] {
   try {
    pool.run( 2 , []( std::size_t ) { } );
    }
   catch( const contract_violation & ) {
    refused.fetch_add( 1 );
    }
   pool.run( 1 , [ & ]( std::size_t ) { allowed.fetch_add( 1 ); } );
   };
  pool.bulk( 8 , [ & ]( std::size_t ) { nested(); } );
  CHECK( ( refused.load() == 8 ) && ( allowed.load() == 8 ) );
  Meet meet( 2 );
  pool.run( 2 , [ & ]( std::size_t ) {
   meet.wait();
   nested();
   } );
  CHECK( ( refused.load() == 10 ) && ( allowed.load() == 10 ) );
  pool.invoke( nested , nested );
  CHECK( ( refused.load() == 12 ) && ( allowed.load() == 12 ) );
  pool.invoke(
    [ & ] {
     other.run( 2 , [ & ]( std::size_t ) { other_ran.fetch_add( 1 ); } );
     } ,
    [] { } );
  CHECK( other_ran.load() == 2 );
  std::atomic< int > other_refused{ 0 };
  pool.bulk( 4 , [ & ]( std::size_t ) {
   try {
    other.run( 2 , [ & ]( std::size_t ) { other_ran.fetch_add( 1 ); } );
    }
   catch( const contract_violation & ) {
    other_refused.fetch_add( 1 );
    }
   } );
  CHECK( ( other_ran.load() >= 4 ) &&
	 ( other_ran.load() + 2 * other_refused.load() == 10 ) );
  std::atomic< int > calls{ 0 };
  pool.run( 4 , [ & ]( std::size_t ) { calls.fetch_add( 1 ); } );
  CHECK( calls.load() == 4 );
  } );
 }

// the two rules of the locks of the pool, under a watchdog, since each case
// hung before: (i) a thread in a call of a pool A that runs A.run() while
// another thread waits in A.run() for the slot of the caller, refused; (ii)
// A, then B, then A on one thread, where the inner call of A keeps the slot
// of the outer one, a bulk() made and a run refused while another thread
// waits in A.run(); (iii) two threads, one in A then in B, the other in B
// then in A, each holding the slot of the caller of its first pool, whose
// inner calls are made on the caller; (iv) two threads, each in a call of
// a run of A or of B, that open a run of the other pool, both refused; the
// pools still run afterwards
ADS_TEST( "pool-lock-order" )
{
 within( 60 , [] {
  using namespace std::chrono_literals;
  ThreadPool a( 2 ) , b( 2 );
  std::atomic< int > refused{ 0 } , calls{ 0 };
  auto none = [] { };
  auto noCall = []( std::size_t ) { };
  // a thread waiting in a.run() for the slot, once go() has been called
  std::atomic< bool > in{ false } , waits{ false };
  auto other = [ & ] {
   return( std::thread( [ & ] {
    while( ! in.load() )
     std::this_thread::yield();
    waits.store( true );
    a.run( 2 , noCall );
    } ) );
   };
  auto go = [ & ] {
   in.store( true );
   while( ! waits.load() )
    std::this_thread::yield();
   std::this_thread::sleep_for( 100ms );  // the run of other() waits
   };
  auto refuse = [ & ] {
   try {
    a.run( 2 , noCall );
    }
   catch( const contract_violation & ) {
    refused.fetch_add( 1 );
    }
   };
  std::thread x = other();
  a.invoke(
    [ & ] {
     go();
     refuse();
     } ,
    none );
  x.join();
  CHECK( refused.load() == 1 );
  in.store( false );
  waits.store( false );
  x = other();
  a.invoke(
    [ & ] {
     b.invoke(
       [ & ] {
	a.bulk( 8 , [ & ]( std::size_t ) { calls.fetch_add( 1 ); } );
	go();
	refuse();
        } ,
       none );
     } ,
    none );
  x.join();
  CHECK( ( refused.load() == 2 ) && ( calls.load() == 8 ) );
  std::latch both( 2 );
  auto cross = [ & ]( ThreadPool & first , ThreadPool & second ) {
   first.invoke(
     [ & ] {
      both.arrive_and_wait();  // both slots of the callers held
      second.bulk( 4 , [ & ]( std::size_t ) { calls.fetch_add( 1 ); } );
      second.invoke( [ & ] { calls.fetch_add( 1 ); } ,
		     [ & ] { calls.fetch_add( 1 ); } );
      } ,
     none );
   };
  std::thread z( [ & ] { cross( b , a ); } );
  cross( a , b );
  z.join();
  CHECK( calls.load() == 20 );
  std::latch runs( 2 ) , tried( 2 );
  auto crossRun = [ & ]( ThreadPool & first , ThreadPool & second ) {
   first.run( 2 , [ & ]( std::size_t i ) {
    if( i != 0 )
     return;
    runs.arrive_and_wait();  // both runs open
    try {
     second.run( 2 , noCall );
     }
    catch( const contract_violation & ) {
     refused.fetch_add( 1 );
     }
    tried.arrive_and_wait();  // neither run closed before both tried
    } );
   };
  std::thread w( [ & ] { crossRun( b , a ); } );
  crossRun( a , b );
  w.join();
  CHECK( refused.load() == 4 );
  a.run( 2 , [ & ]( std::size_t ) { calls.fetch_add( 1 ); } );
  b.bulk( 4 , [ & ]( std::size_t ) { calls.fetch_add( 1 ); } );
  CHECK( calls.load() == 26 );
  } );
 }

// a task stolen by a thread that waits inside a call runs in a frame of its
// own: on a pool of 3, the call 0 of a run of 2, marked inside a call of a
// runtime that does not nest, waits in invoke() for a call that opens a
// bulk() of 64 calls, which wait until one of them runs on the caller; the
// caller steals them and sees isRunCaller() false and the mark of the
// runtime kept, and isRunCaller() true again after the invoke(); in a
// stolen call a bulk() of the pool runs its calls, a bulk() of a pool whose
// slot of the caller is taken runs them on the caller, a run() of the pool
// is refused
ADS_TEST( "stolen-task-frame" )
{
 within( 60 , [] {
  struct Tag;
  using Inside = detail::InsideCall< Tag >;
  ThreadPool a( 3 ) , b( 2 );
  const auto me = std::this_thread::get_id();
  std::atomic< bool > started{ false } , stolen{ false } , first{ true };
  std::atomic< bool > held{ false } , release{ false };
  std::atomic< int > caller{ 0 } , inside{ 0 } , mine{ 0 } , calls{ 0 };
  std::atomic< int > onMe{ 0 } , refused{ 0 };
  bool before = false , after = false;
  auto none = [] { };
  std::thread h( [ & ] {  // holds the slot of the caller of b
   b.invoke(
     [ & ] {
      held.store( true );
      while( ! release.load() )
       std::this_thread::yield();
      } ,
     none );
   } );
  while( ! held.load() )
   std::this_thread::yield();
  auto nested = [ & ] {
   a.bulk( 4 , [ & ]( std::size_t ) { calls.fetch_add( 1 ); } );
   b.bulk( 4 , [ & ]( std::size_t ) {
    if( std::this_thread::get_id() == me )
     onMe.fetch_add( 1 );
    } );
   try {
    a.run( 2 , []( std::size_t ) { } );
    }
   catch( const contract_violation & ) {
    refused.fetch_add( 1 );
    }
   };
  auto spawn = [ & ] {
   started.store( true );
   a.bulk( 64 , [ & ]( std::size_t ) {
    if( std::this_thread::get_id() != me ) {
     while( ! stolen.load() )
      std::this_thread::yield();
     return;
     }
    mine.fetch_add( 1 );
    if( isRunCaller() )
     caller.fetch_add( 1 );
    if( Inside::active() )
     inside.fetch_add( 1 );
    if( first.exchange( false ) )
     nested();
    stolen.store( true );
    } );
   };
  a.run( 2 , [ & ]( std::size_t i ) {
   if( i != 0 )
    return;
   Inside mark;
   before = isRunCaller();
   a.invoke(
     [ & ] {
      while( ! started.load() )  // the call below taken by a worker
       std::this_thread::yield();
      } ,
     spawn );
   after = isRunCaller();
   } );
  release.store( true );
  h.join();
  CHECK( before && after && ! isRunCaller() );
  CHECK( mine.load() > 0 );
  CHECK( caller.load() == 0 );
  CHECK( inside.load() == mine.load() );
  CHECK( ( calls.load() == 4 ) && ( onMe.load() == 4 ) );
  CHECK( refused.load() == 1 );
  CHECK( ! Inside::active() );
  } );
 }

// the same on every executor: in a run of 2 calls, the call 0 waits in a
// bulk() of its own while the call 1 opens a bulk() of 64 calls, which
// wait (at most 3 s) until one of them runs on the thread of the call 0;
// a call of the job of the call 1 that runs there (stolen by the pool, run
// by OpenMP at a point of scheduling; FastFlow makes no call on the
// caller) sees isRunCaller() false, and the call 0 sees the mark it had
// once its bulk() has returned; on oneTBB, an arena of 4 threads, a caller
// of a run that waits in a bulk() whose other call a thread of the arena
// holds, while another thread opens a bulk() of 64 calls in the arena
ADS_TEST( "stolen-task-frame-executors" )
{
 within( 120 , [] {
  onEach( []( auto & ex ) {
   if( ex.concurrency() < 2 )
    return;
   using clock = std::chrono::steady_clock;
   const auto end = clock::now() + std::chrono::seconds( 3 );
   std::atomic< std::thread::id > zero{};
   std::atomic< bool > stolen{ false } , ready{ false };
   std::atomic< int > caller{ 0 } , kept{ 0 };
   auto wait = [ & ] {
    while( ( ! stolen.load() ) && ( clock::now() < end ) )
     std::this_thread::yield();
    };
   ex.run( 2 , [ & ]( std::size_t i ) {
    if( i == 0 ) {
     zero.store( std::this_thread::get_id() );
     ready.store( true );
     const bool before = isRunCaller();
     ex.bulk( 2 , [ & ]( std::size_t ) {
      if( std::this_thread::get_id() != zero.load() )
       wait();
      } );
     if( isRunCaller() == before )
      kept.fetch_add( 1 );
     return;
     }
    while( ( ! ready.load() ) && ( clock::now() < end ) )
     std::this_thread::yield();
    ex.bulk( 64 , [ & ]( std::size_t ) {
     if( std::this_thread::get_id() != zero.load() ) {
      wait();
      return;
      }
     if( isRunCaller() )
      caller.fetch_add( 1 );
     stolen.store( true );
     } );
    } );
   CHECK( caller.load() == 0 );
   CHECK( kept.load() == 1 );
   CHECK( ! isRunCaller() );
   } );
#if defined( ADS_WITH_TBB )
  TBBExecutor ex( 4 );
  using clock = std::chrono::steady_clock;
  const auto end = clock::now() + std::chrono::seconds( 3 );
  const auto zero = std::this_thread::get_id();
  std::atomic< bool > stolen{ false } , held{ false };
  std::atomic< int > caller{ 0 };
  auto wait = [ & ] {
   while( ( ! stolen.load() ) && ( clock::now() < end ) )
    std::this_thread::yield();
   };
  std::thread y( [ & ] {
   while( ( ! held.load() ) && ( clock::now() < end ) )
    std::this_thread::yield();
   ex.bulk( 64 , [ & ]( std::size_t ) {
    if( std::this_thread::get_id() != zero ) {
     wait();
     return;
     }
    if( isRunCaller() )
     caller.fetch_add( 1 );
    stolen.store( true );
    } );
   } );
  Sequential s;
  s.run( 1 , [ & ]( std::size_t ) {
   ex.bulk( 2 , [ & ]( std::size_t ) {
    if( std::this_thread::get_id() != zero ) {
     held.store( true );
     wait();
     }
    else  // until a thread of the arena holds the other call
     while( ( ! held.load() ) && ( clock::now() < end ) )
      std::this_thread::yield();
    } );
   CHECK( isRunCaller() );
   } );
  y.join();
  CHECK( caller.load() == 0 );
#endif
  } );
 }

// the calls of run() on oneTBB at the same time, under a watchdog: 2 h
// calls meeting at a barrier on an arena of 2 h threads, h the hardware
// threads, more than oneTBB has; two runs of h calls at once from two
// threads, on an arena of h; with oneTBB limited to 1 thread, a run of 4
// calls at a barrier, a farm of 3 workers, whose master waits for their
// results, and a run nested in each call of a run
ADS_TEST( "tbb-run-together" )
{
#if defined( ADS_WITH_TBB )
 const std::size_t h =
   std::max< std::size_t >( std::thread::hardware_concurrency() , 1 );
 within( 10 , [ h ] {
  TBBExecutor ex( 2 * h );
  std::barrier sync( std::ptrdiff_t( 2 * h ) );
  std::atomic< std::size_t > after{ 0 };
  ex.run( 2 * h , [ & ]( std::size_t ) {
   sync.arrive_and_wait();
   after.fetch_add( 1 );
   } );
  CHECK( after.load() == 2 * h );
  } );
 within( 10 , [ h ] {
  TBBExecutor ex( h );
  std::barrier a{ std::ptrdiff_t( h ) } , b{ std::ptrdiff_t( h ) };
  std::thread t(
    [ & ] { ex.run( h , [ & ]( std::size_t ) { a.arrive_and_wait(); } ); } );
  ex.run( h , [ & ]( std::size_t ) { b.arrive_and_wait(); } );
  t.join();
  } );
 within( 10 , [] {
  tbb::global_control one( tbb::global_control::max_allowed_parallelism , 1 );
  TBBExecutor ex( 4 );
  std::barrier sync( 4 );
  std::atomic< int > met{ 0 };
  ex.run( 4 , [ & ]( std::size_t ) {
   sync.arrive_and_wait();
   met.fetch_add( 1 );
   } );
  CHECK( met.load() == 4 );
  long sum = 0;
  feedbackFarm< long , long >(
    ex , 3 ,
    []( auto emit ) {
     for( long k = 1 ; k <= 100 ; ++k )
      emit( k );
     } ,
    [ & ]( long r , auto ) {
     sum += r;
     return( true );
     } ,
    []( long t ) { return( 2 * t ); } );
  CHECK( sum == 10100 );
  std::atomic< int > inner{ 0 };
  ex.run( 2 , [ & ]( std::size_t ) {
   std::barrier mine( 2 );
   ex.run( 2 , [ & ]( std::size_t ) {
    mine.arrive_and_wait();
    inner.fetch_add( 1 );
    } );
   } );
  CHECK( inner.load() == 4 );
  } );
#else
 std::cout << "  (oneTBB not compiled in: nothing to check)" << std::endl;
#endif
 }

namespace
{

/// an executor whose run() makes its calls on 2 threads, which claim them
/// from a counter (as a loop of tasks may do), with the witness of the
/// executors [see detail::RunWitness]
struct TwoThreads
{
 template< class F >
 void run( std::size_t p , F && f ) {
  detail::RunWitness< ADS_CONTRACTS > witness( p );
  std::atomic< std::size_t > next{ 0 };
  auto loop = [ & ] {
   for( std::size_t i ; ( i = next.fetch_add( 1 ) ) < p ; )
    if( witness.arrive() )
     f( i );
   };
  std::thread t( loop );
  loop();
  t.join();
  witness.check();
  }
 };

}  // end( namespace )

// the witness of run() at the level 3 of the contracts: 2 of 3 calls
// begun, which do not make their bodies, and a call arrived later, which
// does not either, the run failed; 3 of 3, which make them; a run of 4
// calls on 2 threads that meet at a barrier, which throws instead of
// hanging
ADS_TEST( "run-witness" )
{
 if constexpr( test::kAllContracts ) {
  within( 60 , [] {
   detail::RunWitness< ADS_CONTRACTS > w( 3 );
   std::atomic< int > ran{ 0 };
   std::thread t( [ & ] {
    if( w.arrive() )
     ran.fetch_add( 1 );
    } );
   if( w.arrive() )
    ran.fetch_add( 1 );
   t.join();
   CHECK( ( ran.load() == 0 ) && w.failed() );
   CHECK( ! w.arrive() );
   CHECK_THROWS( w.check() , contract_violation );
   detail::RunWitness< ADS_CONTRACTS > all( 3 );
   std::vector< std::thread > three;
   for( int k = 0 ; k < 3 ; ++k )
    three.emplace_back( [ & ] {
     if( all.arrive() )
      ran.fetch_add( 1 );
     } );
   for( std::thread & x : three )
    x.join();
   CHECK( ( ran.load() == 3 ) && ! all.failed() );
   all.check();
   TwoThreads ex;
   std::barrier sync( 4 );
   CHECK_THROWS( ex.run( 4 ,
			 [ & ]( std::size_t ) { sync.arrive_and_wait(); } ) ,
		 contract_violation );
   // on a pool, the body of the call 0 begins only once every call has
   // been claimed, so that its nested jobs cannot keep a worker from its
   // call: a call 0 that opens a job at once, 200 times, never fails
   ThreadPool pool( 4 );
   for( int r = 0 ; r < 200 ; ++r ) {
    std::atomic< int > begun{ 0 } , sum{ 0 };
    pool.run( 4 , [ & ]( std::size_t i ) {
     begun.fetch_add( 1 );
     if( i == 0 )
      pool.bulk( 4096 , [ & ]( std::size_t ) { sum.fetch_add( 1 ); } );
     } );
    CHECK( ( begun.load() == 4 ) && ( sum.load() == 4096 ) );
    }
   } );
  }
 }

// the lock of each executor: increments of a shared counter by all the
// workers, none lost; try_lock() refused while another thread holds the
// lock and taken once it is free; workers that skip the section when it
// is busy, each success counted once
ADS_TEST( "worker-locks" )
{
 onEach( []( auto & ex ) {
  using E = std::remove_reference_t< decltype( ex ) >;
  using L = typename E::lock_type;
  L lock;
  const std::size_t p = workersOf( ex );
  long counter = 0;
  ex.run( p , [ & ]( std::size_t ) {
   for( int k = 0 ; k < 20000 ; ++k ) {
    std::lock_guard< L > g( lock );
    ++counter;
    }
   } );
  CHECK( counter == 20000L * long( p ) );
  // held by this thread: refused to another one
  lock.lock();
  bool other = true;
  std::thread( [ & ] { other = lock.try_lock(); } ).join();
  CHECK( ! other );
  lock.unlock();
  std::thread( [ & ] {
   other = lock.try_lock();
   if( other )
    lock.unlock();
   } )
    .join();
  CHECK( other );
  CHECK( lock.try_lock() );
  lock.unlock();
  // the scheme that skips a busy section
  long inside = 0;
  std::atomic< long > taken{ 0 } , skipped{ 0 };
  ex.run( p , [ & ]( std::size_t ) {
   for( int k = 0 ; k < 20000 ; ++k )
    if( lock.try_lock() ) {
     ++inside;
     taken.fetch_add( 1 , std::memory_order_relaxed );
     lock.unlock();
     }
    else
     skipped.fetch_add( 1 , std::memory_order_relaxed );
   } );
  CHECK( inside == taken.load() );
  CHECK( taken.load() + skipped.load() == 20000L * long( p ) );
  CHECK( ( p > 1 ) || ( skipped.load() == 0 ) );
  } );
 }

// the two loops of FastFlowExecutor, each built at its first call: bulk()
// and run() in turn on an executor that spins, the spinning threads put to
// sleep before each run; an executor of one worker builds none of them
ADS_TEST( "fastflow-loops" )
{
#if defined( ADS_WITH_FASTFLOW )
 for( bool spin : { true , false } ) {
  FastFlowExecutor ex( 3 , spin );
  for( int round = 0 ; round < 4 ; ++round ) {
   std::vector< long > v( 1000 , 0 );
   ex.bulk( v.size() , [ & ]( std::size_t i ) { v[ i ] = long( i ); } );
   long s = 0;
   for( long x : v )
    s += x;
   CHECK( s == 999L * 1000L / 2 );
   Meet meet( 3 );
   std::vector< int > calls( 3 , 0 );
   ex.run( 3 , [ & ]( std::size_t i ) {
    meet.wait();
    ++calls[ i ];
    } );
   CHECK( ( calls[ 0 ] == 1 ) && ( calls[ 1 ] == 1 ) && ( calls[ 2 ] == 1 ) );
   }
  }
 FastFlowExecutor one( 1 );
 int k = 0;
 one.run( 1 , [ & ]( std::size_t ) { ++k; } );
 one.bulk( 5 , [ & ]( std::size_t ) { ++k; } );
 CHECK( k == 6 );
#endif
 }

// many calls of bulk() of sizes from 2 to beyond the workers, on an executor
// that spins, each of which must wake up all the workers that its barrier
// waits for, and must not change their number
ADS_TEST( "fastflow-bulk-sizes" )
{
#if defined( ADS_WITH_FASTFLOW )
 constexpr std::size_t p = 4;
 FastFlowExecutor ex( p , true );
 std::vector< long > v( 2 * p );
 long s = 0 , expected = 0;
 for( long call = 0 ; call < 200000 ; ++call ) {
  const std::size_t n = 2 + std::size_t( call ) % ( 2 * p - 1 );
  ex.bulk( n , [ & ]( std::size_t i ) { v[ i ] = long( i ) + call; } );
  for( std::size_t i = 0 ; i < n ; ++i ) {
   s += v[ i ];
   expected += long( i ) + call;
   }
  }
 CHECK( s == expected );
#endif
 }

// isRunCaller(): false outside a run; true in the calls that run on the
// caller, i.e., f( 0 ) on Sequential, the pool, OpenMP and oneTBB, none
// on FastFlow with more than one worker; true again in
// a run nested in a worker, and false once it has returned
ADS_TEST( "run-caller" )
{
 CHECK( ! isRunCaller() );
 onEach( []( auto & ex ) {
  using E [[maybe_unused]] = std::remove_reference_t< decltype( ex ) >;
  const std::size_t P = workersOf( ex );
  for( std::size_t p : { P , std::size_t( 1 ) } ) {
   std::vector< char > caller( p , 0 );
   std::vector< char > nested( p , 0 ) , after( p , 1 );
   Meet meet( p );
   ex.run( p , [ & ]( std::size_t i ) {
    meet.wait();  // all at the same time
    caller[ i ] = isRunCaller() ? 1 : 0;
    const bool before = isRunCaller();
    Sequential s;
    s.run( 1 , [ & ]( std::size_t ) { nested[ i ] = isRunCaller(); } );
    after[ i ] = ( isRunCaller() == before ) ? 1 : 0;
    } );
   CHECK( ! isRunCaller() );
   std::size_t n = 0;
   for( std::size_t i = 0 ; i < p ; ++i ) {
    n += std::size_t( caller[ i ] );
    CHECK( nested[ i ] );
    CHECK( after[ i ] );
    }
#if defined( ADS_WITH_FASTFLOW )
   if constexpr( std::is_same_v< E , FastFlowExecutor > ) {
    CHECK( n == ( p == 1 ? 1u : 0u ) );
    continue;
    }
#endif
   CHECK( ( n == 1 ) && caller[ 0 ] );
   }
  } );
 CHECK( ! isRunCaller() );
 }

namespace
{

/// f( ex ) on each executor with groups of tasks: Sequential, pools of 1,
/// 2, 3 and 8 threads, a pool whose workers sleep at once, and OpenMP (out
/// of a region) and oneTBB if compiled in
template< class F >
void onEachGroup( F && f )
{
 Sequential s;
 f( s );
 for( std::size_t p : { 1 , 2 , 3 , 8 } ) {
  ThreadPool pool( p );
  f( pool );
  }
 {
  ThreadPool lazy( 4 , 0 , 0 );  // workers that sleep at once
  f( lazy );
  }
#if defined( _OPENMP )
 OpenMPExecutor omp( 4 );
 f( omp );
#endif
#if defined( ADS_WITH_TBB )
 TBBExecutor tbb( tbbThreads() );
 f( tbb );
#endif
 }

/// the nodes of the random tree of the seed below v, counted by a group of
/// tasks: each node a task of the same group, handed to it by its father
template< class G >
void groupTree( G & g , Node v , std::uint32_t d , std::uint64_t seed ,
		std::atomic< std::uint64_t > & n )
{
 n.fetch_add( 1 );
 children( v , d , seed , [ & ]( Node c ) {
  g.run( [ &g , c , d , seed , &n ] { groupTree( g , c , d , seed , n ); } );
  } );
 }

/// the nodes of the random tree of the seed below v, counted by a group of
/// tasks per node, each waited for by its node
template< class E >
std::uint64_t groupsTree( E & ex , Node v , std::uint32_t d ,
			  std::uint64_t seed )
{
 std::vector< Node > kids;
 children( v , d , seed , [ & ]( Node c ) { kids.push_back( c ); } );
 std::vector< std::uint64_t > n( kids.size() , 0 );
 typename E::task_group g( ex );
 for( std::size_t i = 0 ; i < kids.size() ; ++i )
  g.run( [ & , i ] { n[ i ] = groupsTree( ex , kids[ i ] , d , seed ); } );
 g.wait();
 std::uint64_t s = 1;
 for( auto k : n )
  s += k;
 return( s );
 }

}  // end( namespace )

// the models of TaskExecutor, and the executors that cannot spawn a task
// alone, which do not model it
ADS_TEST( "task-group-concept" )
{
 static_assert( TaskExecutor< Sequential > );
 static_assert( TaskExecutor< ThreadPool > );
#if defined( _OPENMP )
 static_assert( TaskExecutor< OpenMPExecutor > );
#endif
#if defined( ADS_WITH_TBB )
 static_assert( TaskExecutor< TBBExecutor > );
#endif
#if defined( ADS_WITH_FASTFLOW )
 static_assert( ! TaskExecutor< FastFlowExecutor > );
#endif
 CHECK( true );
 }

// a group on each executor: 1000 tasks, each once, with their indices in
// the order of run(); tasks that take the token; the group used again
// after wait(); a tree of tasks of one group, each node handed to it by its
// father, against its sequential count; a tree of groups, one per node;
// inside a region of OpenMP, the tasks made by the team
ADS_TEST( "task-group" )
{
 within( 300 , [] {
  onEachGroup( []( auto & ex ) {
   using E = std::remove_reference_t< decltype( ex ) >;
   typename E::task_group g( ex );
   for( int round = 0 ; round < 2 ; ++round ) {
    const std::size_t n = 1000;
    std::vector< std::atomic< int > > hit( n );
    std::atomic< std::uint64_t > sum{ 0 };
    bool order = true;
    const std::size_t base = round * ( n + 1 );
    for( std::size_t i = 0 ; i < n ; ++i )
     if( g.run( [ & , i ] {
	  hit[ i ].fetch_add( 1 );
	  sum.fetch_add( i );
	  } ) != base + i )
      order = false;
    std::atomic< int > tokens{ 0 };
    g.run( [ & ]( std::stop_token t ) {
     if( ! t.stop_requested() )
      tokens.fetch_add( 1 );
     } );
    g.wait();
    CHECK( order );
    CHECK( sum.load() == n * ( n - 1 ) / 2 );
    CHECK( tokens.load() == 1 );
    for( auto & h : hit )
     CHECK( h.load() == 1 );
    CHECK( ! g.cancelled() );
    CHECK( g.wait_any() == E::task_group::npos );
    }
   for( std::uint64_t seed : { 1u , 2u , 3u } ) {
    std::atomic< std::uint64_t > n{ 0 };
    typename E::task_group t( ex );
    t.run( [ & ] { groupTree( t , Node{ seed , 0 } , 9 , seed , n ); } );
    t.wait();
    CHECK( n.load() == treeSize( 9 , seed ) );
    CHECK( groupsTree( ex , Node{ seed , 0 } , 7 , seed ) == treeSize( 7 ,
								       seed ) );
    }
   } );
#if defined( _OPENMP )
  OpenMPExecutor team( 0 );
  std::atomic< std::uint64_t > sum{ 0 };
  #pragma omp parallel num_threads( 4 )
  {
   #pragma omp single
   {
    OpenMPExecutor::task_group g( team );
    for( std::size_t i = 0 ; i < 200 ; ++i )
     g.run( [ & , i ] { sum.fetch_add( i ); } );
    g.wait();
    }
   }
  CHECK( sum.load() == 200 * 199 / 2 );
#endif
  } );
 }

// groups nested in the calls of bulk() and of run(), and in the tasks of a
// group, each waited for in its call; in a call of run() the mark of the
// caller comes back after the wait
ADS_TEST( "task-group-nested" )
{
 within( 300 , [] {
  onEachGroup( []( auto & ex ) {
   using E = std::remove_reference_t< decltype( ex ) >;
   std::atomic< std::size_t > made{ 0 };
   ex.bulk( 16 , [ & ]( std::size_t ) {
    typename E::task_group g( ex );
    for( int k = 0 ; k < 32 ; ++k )
     g.run( [ & ] { made.fetch_add( 1 ); } );
    g.wait();
    } );
   CHECK( made.load() == 16 * 32 );
   made = 0;
   const std::size_t p = std::min< std::size_t >( ex.concurrency() , 2 );
   std::atomic< int > marks{ 0 } , inTask{ 0 };
   ex.run( p , [ & ]( std::size_t i ) {
    const bool before = isRunCaller();
    typename E::task_group g( ex );
    for( int k = 0 ; k < 64 ; ++k )
     g.run( [ & ] {
      if( isRunCaller() )
       inTask.fetch_add( 1 );
      typename E::task_group h( ex );
      for( int j = 0 ; j < 4 ; ++j )
       h.run( [ & ] { made.fetch_add( 1 ); } );
      h.wait();
      } );
    g.wait();
    if( ( isRunCaller() == before ) && ( ( i != 0 ) || before ) )
     marks.fetch_add( 1 );
    } );
   CHECK( made.load() == p * 64 * 4 );
   CHECK( marks.load() == int( p ) );
   CHECK( inTask.load() == 0 );
   CHECK( ! isRunCaller() );
   } );
  } );
 }

// the first exception of the tasks thrown again by wait(), the group
// stopped by it and used again after; a task that threw is returned by
// wait_any(), and its exception is kept for wait(); the end of a group
// not waited for drops its exceptions
ADS_TEST( "task-group-exceptions" )
{
 within( 300 , [] {
  onEachGroup( []( auto & ex ) {
   using E = std::remove_reference_t< decltype( ex ) >;
   typename E::task_group g( ex );
   std::atomic< int > made{ 0 };
   for( int i = 0 ; i < 100 ; ++i )
    g.run( [ & , i ] {
     if( ( i == 7 ) || ( i == 50 ) )
      throw( std::runtime_error( "task" ) );
     made.fetch_add( 1 );
     } );
   CHECK_THROWS( g.wait() , std::runtime_error );
   CHECK( made.load() <= 98 );
   CHECK( ! g.cancelled() );
   made = 0;
   for( int i = 0 ; i < 10 ; ++i )
    g.run( [ & ] { made.fetch_add( 1 ); } );
   g.wait();
   CHECK( made.load() == 10 );
   const std::size_t bad =
     g.run( [] { throw( std::logic_error( "only" ) ); } );
   CHECK( g.wait_any() == bad );
   CHECK( g.cancelled() );
   CHECK( g.wait_any() == E::task_group::npos );
   CHECK_THROWS( g.wait() , std::logic_error );
   {
    typename E::task_group h( ex );
    h.run( [] { throw( std::runtime_error( "dropped" ) ); } );
    }
   CHECK( true );
   } );
  } );
 }

// cancel() from a task, once another has begun (or after 0.2 s): the
// tasks not begun are never made, and those running see the stop on their
// token and return; a task handed after the
// cancel and before the wait is never made; the group used again after
// wait(); the end of a group not waited for stops its tasks
ADS_TEST( "task-group-cancel" )
{
 within( 300 , [] {
  onEachGroup( []( auto & ex ) {
   using E = std::remove_reference_t< decltype( ex ) >;
   typename E::task_group g( ex );
   using clock = std::chrono::steady_clock;
   std::atomic< int > begun{ 0 } , stopped{ 0 } , late{ 0 };
   std::atomic< bool > timeout{ false };
   const auto end = clock::now() + std::chrono::seconds( 30 );
   const std::size_t n = 64;
   g.run( [ & ] {  // first: cancels once a task has begun, or after 0.2 s
    const auto wait = clock::now() + std::chrono::milliseconds( 200 );
    while( ( begun.load() == 0 ) && ( clock::now() < wait ) )
     std::this_thread::yield();
    g.cancel();
    } );
   for( std::size_t i = 0 ; i < n ; ++i )
    g.run( [ & ]( std::stop_token t ) {
     begun.fetch_add( 1 );
     while( ! t.stop_requested() ) {
      if( clock::now() > end ) {
       timeout = true;
       return;
       }
      std::this_thread::yield();
      }
     stopped.fetch_add( 1 );
     } );
   g.wait();
   CHECK( ! timeout.load() );
   CHECK( begun.load() == stopped.load() );
   CHECK( ! g.cancelled() );
   g.cancel();
   g.run( [ & ] { late.fetch_add( 1 ); } );
   g.wait();
   CHECK( late.load() == 0 );
   g.run( [ & ] { late.fetch_add( 1 ); } );
   g.wait();
   CHECK( late.load() == 1 );
   std::atomic< int > ended{ 0 };
   {
    typename E::task_group h( ex );
    for( int i = 0 ; i < 8 ; ++i )
     h.run( [ & ]( std::stop_token t ) {
      while( ! t.stop_requested() && ( clock::now() < end ) )
       std::this_thread::yield();
      ended.fetch_add( 1 );
      } );
    }
   CHECK( ended.load() <= 8 );
   CHECK( clock::now() < end );
   } );
  } );
 }

// wait_any() returns each task once, in the order in which they return,
// and then npos, over many rounds of empty tasks racing with the waits;
// tasks handed by the tasks; the first task returned found while the
// others go on, which a cancel() then stops
ADS_TEST( "task-group-wait-any" )
{
 within( 300 , [] {
  onEachGroup( []( auto & ex ) {
   using E = std::remove_reference_t< decltype( ex ) >;
   typename E::task_group g( ex );
   std::size_t next = 0;
   for( int round = 0 ; round < 200 ; ++round ) {
    const std::size_t n = 1 + std::size_t( round % 17 );
    std::vector< char > seen( n , 0 );
    for( std::size_t i = 0 ; i < n ; ++i )
     g.run( [] { } );
    std::size_t got = 0;
    for( std::size_t i ; ( i = g.wait_any() ) != E::task_group::npos ; ) {
     CHECK( ( i >= next ) && ( i < next + n ) );
     CHECK( ! seen[ i - next ] );
     seen[ i - next ] = 1;
     ++got;
     }
    CHECK( got == n );
    next += n;
    }
   g.wait();
   std::atomic< int > spawned{ 0 };
   for( int i = 0 ; i < 8 ; ++i )
    g.run( [ & ] { g.run( [ & ] { spawned.fetch_add( 1 ); } ); } );
   std::size_t got = 0;
   while( g.wait_any() != E::task_group::npos )
    ++got;
   CHECK( ( got == 16 ) && ( spawned.load() == 8 ) );
   g.wait();
   using clock = std::chrono::steady_clock;
   std::atomic< int > made{ 0 };
   const std::size_t quick = g.run( [ & ] { made.fetch_add( 1 ); } );
   for( int i = 0 ; i < 16 ; ++i )
    g.run( [ & ]( std::stop_token t ) {
     const auto end = clock::now() + std::chrono::milliseconds( 100 );
     while( ! t.stop_requested() && ( clock::now() < end ) )
      std::this_thread::yield();
     made.fetch_add( 1 );
     } );
   const std::size_t first = g.wait_any();
   CHECK( first != E::task_group::npos );
   if( ex.concurrency() == 1 )
    CHECK( first == quick );
   g.cancel();
   g.wait();
   CHECK( ( made.load() >= 1 ) && ( made.load() <= 17 ) );
   } );
  } );
 }

// a wait of a group inside one of its tasks refused at every level of the
// contracts, wait() and wait_any() alike, instead of a wait that never
// ends; a wait of another group there allowed
ADS_TEST( "task-group-nested-wait" )
{
 within( 120 , [] {
  onEachGroup( []( auto & ex ) {
   using E = std::remove_reference_t< decltype( ex ) >;
   typename E::task_group g( ex );
   std::atomic< int > refused{ 0 } , inner{ 0 };
   g.run( [ & ] {
    try {
     g.wait();
     }
    catch( const contract_violation & ) {
     refused.fetch_add( 1 );
     }
    try {
     ( void )g.wait_any();
     }
    catch( const contract_violation & ) {
     refused.fetch_add( 1 );
     }
    typename E::task_group h( ex );
    h.run( [ & ] { inner.fetch_add( 1 ); } );
    h.wait();
    } );
   g.wait();
   CHECK( refused.load() == 2 );
   CHECK( inner.load() == 1 );
   } );
  } );
 }

// the wait of a group makes only the tasks of its group: on a pool of 3,
// the call 0 of a run of 2 waits for a group while the call 1 holds a
// bulk() of 64 calls and a group of its own whose tasks wait until the
// first group has returned; no call of the bulk() and no task of the other
// group runs on the thread of the call 0, whose tasks see isRunCaller()
// false, and which sees it true again after the wait
ADS_TEST( "task-group-isolation" )
{
 within( 120 , [] {
  ThreadPool pool( 3 );
  using clock = std::chrono::steady_clock;
  const auto end = clock::now() + std::chrono::seconds( 20 );
  std::atomic< std::thread::id > zero{};
  std::atomic< bool > ready{ false } , done{ false };
  std::atomic< int > foreign{ 0 } , mine{ 0 } , caller{ 0 } , made{ 0 };
  bool before = false , after = false;
  auto hold = [ & ] {
   if( std::this_thread::get_id() == zero.load() )
    foreign.fetch_add( 1 );
   while( ! done.load() && ( clock::now() < end ) )
    std::this_thread::yield();
   };
  pool.run( 2 , [ & ]( std::size_t i ) {
   if( i == 1 ) {
    ThreadPool::task_group h( pool );
    for( int k = 0 ; k < 8 ; ++k )
     h.run( hold );
    ready.store( true );
    pool.bulk( 64 , [ & ]( std::size_t ) { hold(); } );
    h.wait();
    return;
    }
   zero.store( std::this_thread::get_id() );
   while( ! ready.load() && ( clock::now() < end ) )
    std::this_thread::yield();
   before = isRunCaller();
   ThreadPool::task_group g( pool );
   for( int k = 0 ; k < 256 ; ++k )
    g.run( [ & ] {
     if( std::this_thread::get_id() == zero.load() ) {
      mine.fetch_add( 1 );
      if( isRunCaller() )
       caller.fetch_add( 1 );
      }
     made.fetch_add( 1 );
     } );
   g.wait();
   after = isRunCaller();
   zero.store( std::thread::id() );  // the run may steal the calls now
   done.store( true );
   } );
  CHECK( clock::now() < end );
  CHECK( made.load() == 256 );
  CHECK( foreign.load() == 0 );
  CHECK( caller.load() == 0 );
  CHECK( before && after && ! isRunCaller() );
  } );
 }

/*--------------------------------------------------------------------------*/
/*-------------------- THE SCOPES, THE TEAMS, THE WIDTHS -------------------*/
/*--------------------------------------------------------------------------*/

namespace
{

/// the labels of the tests of the scopes
int labelA = 0 , labelB = 0 , labelC = 0;

/// the handle of the client of the tests of ContextExecutor, a variable of
/// the thread which its hooks read and write
thread_local void * tl_handle = nullptr;

/// the hooks of the client on tl_handle
ContextHooks handleHooks( void )
{
 ContextHooks h;
 h.capture = []( void * ) noexcept -> void * { return( tl_handle ); };
 h.restore = []( void * , void * v ) noexcept -> void * {
  return( std::exchange( tl_handle , v ) );
  };
 return( h );
 }

/// the most threads at once in the calls that enter and leave it
class Width
{
 public:
 void enter( void ) {
  const int n = f_now.fetch_add( 1 ) + 1;
  int m = f_most.load();
  while( ( n > m ) && ! f_most.compare_exchange_weak( m , n ) ) {
   }
  }
 void leave( void ) { f_now.fetch_sub( 1 ); }
 [[nodiscard]] int most( void ) const { return( f_most.load() ); }

 private:
 std::atomic< int > f_now{ 0 } , f_most{ 0 };
 };

/// a call that lasts d of the clock: on a machine whose processors are all
/// taken, a count of yields may last whole quanta of the scheduler each,
/// while this ends once d has passed
void busy( std::chrono::microseconds d )
{
 const auto end = std::chrono::steady_clock::now() + d;
 while( std::chrono::steady_clock::now() < end ) {
  }
 }

}  // end( namespace )

// the scopes of a thread: they nest, the label on top is seen, a label
// anywhere in the stack is found, a scope that holds the thread is seen by
// those above it, and the stack is back as it was after each end; a thread
// of another runtime (a plain std::thread) sees a label only inside a scope
// of its own, and a call of bulk() on another thread does not see the scope
// of its caller
ADS_TEST( "context-scope" )
{
 CHECK( ( ContextScope::current() == nullptr ) && ! ContextScope::held() );
 {
  ContextScope a( &labelA );
  CHECK( ContextScope::current() == &labelA );
  CHECK( ( a.label() == &labelA ) && ! ContextScope::held() );
  {
   ContextScope b( &labelB , true );
   CHECK( ContextScope::current() == &labelB && ContextScope::held() );
   {
    ContextScope c( &labelC );
    CHECK( ContextScope::current() == &labelC );
    CHECK( ContextScope::held() );  // from b, below
    CHECK( ContextScope::contains( &labelA ) &&
	   ContextScope::contains( &labelB ) );
    }
   CHECK( ContextScope::current() == &labelB );
   }
  CHECK( ( ContextScope::current() == &labelA ) && ! ContextScope::held() );
  CHECK( ! ContextScope::contains( &labelB ) );
  bool outside = true , inside = false;
  std::thread foreign( [ & ] {
   outside = ContextScope::current() == nullptr;
   ContextScope s( &labelC , true );
   inside = ( ContextScope::current() == &labelC ) && ContextScope::held() &&
	    ! ContextScope::contains( &labelA );
   } );
  foreign.join();
  CHECK( outside && inside );
  ThreadPool pool( 3 );
  std::atomic< int > others{ 0 } , mine{ 0 };
  const auto me = std::this_thread::get_id();
  pool.bulk( 256 , [ & ]( std::size_t ) {
   if( std::this_thread::get_id() == me )
    mine.fetch_add( ContextScope::current() == &labelA ? 1 : 0 );
   else
    others.fetch_add( ContextScope::current() == nullptr ? 0 : 1 );
   } );
  CHECK( others.load() == 0 );
  }
 CHECK( ( ContextScope::current() == nullptr ) && ! ContextScope::held() );
 }

// a thread held by a scope never waits for the slot of the caller of a
// pool: a call of the pool makes a std::thread, held, which calls the
// pool and is joined by that call, whose bulk() and invoke() run their
// calls on the held thread while the slot is taken, whose run() is refused
// at every level of the contracts, and whose try_run() and run_upto(),
// which take no slot, run on the idle workers; the same thread unheld
// would wait forever for the slot that the call that joins it holds, hence
// the watchdog; the pool still runs afterwards
ADS_TEST( "context-scope-held" )
{
 within( 60 , [] {
  ThreadPool pool( 3 );
  std::atomic< int > calls{ 0 } , refused{ 0 } , onIt{ 0 } , width{ 9 };
  pool.invoke(
    [ & ] {
     std::thread foreign( [ & ] {
      ContextScope held( &labelA , true );
      const auto me = std::this_thread::get_id();
      pool.bulk( 16 , [ & ]( std::size_t ) {
       calls.fetch_add( 1 );
       onIt.fetch_add( std::this_thread::get_id() == me ? 1 : 0 );
       } );
      pool.invoke( [ & ] { calls.fetch_add( 1 ); } ,
		   [ & ] { calls.fetch_add( 1 ); } );
      try {
       pool.run( 2 , []( std::size_t ) { } );
       }
      catch( const contract_violation & ) {
       refused.fetch_add( 1 );
       }
      if( pool.try_run( 2 , [ & ]( std::size_t ) { calls.fetch_add( 1 ); } ) )
       refused.fetch_add( 10 );
      width.store( int( pool.run_upto(
	2 , []( std::size_t , std::size_t ) { } , RunFallback::refuse ) ) );
      } );
     foreign.join();
     } ,
    [] { } );
  CHECK( ( calls.load() == 20 ) && ( onIt.load() == 16 ) );
  CHECK( ( refused.load() == 11 ) && ( width.load() == 2 ) );
  std::atomic< int > after{ 0 };
  pool.run( 3 , [ & ]( std::size_t ) { after.fetch_add( 1 ); } );
  CHECK( after.load() == 3 );
  } );
 }

// try_run() and run_upto() on the pool, on a team, on Sequential and on
// oneTBB: the calls of a run at once (they meet), each once; a run nested
// in a call of the pool or of a run of the team, refused with no call (or
// the call f( 0 , 1 ) with alone) instead of a throw, also at the level 0;
// a token set before the run, no call; a token set by the call 0 while the
// others wait for it, the calls not claimed never made and those begun
// returning; isRunCaller() in the call 0
ADS_TEST( "try-run" )
{
 within( 120 , [] {
  auto plain = [ & ]( auto & ex ) {
   const std::size_t p = std::min< std::size_t >( ex.concurrency() , 3 );
   Meet meet( p );
   std::atomic< int > calls{ 0 } , caller{ 0 };
   CHECK( ex.try_run( p , [ & ]( std::size_t i ) {
    calls.fetch_add( 1 );
    if( ( i == 0 ) && isRunCaller() )
     caller.fetch_add( 1 );
    meet.wait();
    } ) );
   CHECK( ( calls.load() == int( p ) ) && ( caller.load() == 1 ) );
   std::stop_source stopped;
   stopped.request_stop();
   CHECK( ! ex.try_run(
	    p , [ & ]( std::size_t ) { calls.fetch_add( 1 ); } ,
	    stopped.get_token() ) ||
	  ( p == 0 ) );
   CHECK( ex.run_upto(
	    p , [ & ]( std::size_t , std::size_t ) { calls.fetch_add( 1 ); } ,
	    RunFallback::alone , stopped.get_token() ) == 0 );
   CHECK( calls.load() == int( p ) );
   std::atomic< std::size_t > seen{ 0 };
   CHECK( ex.run_upto( p , [ & ]( std::size_t i , std::size_t w ) {
    if( i < w )
     seen.fetch_add( w );
    } ) == p );
   CHECK( seen.load() == p * p );
   };
  Sequential s;
  plain( s );
  CHECK( ! s.try_run( 2 , []( std::size_t ) { } ) );
  CHECK( s.run_upto( 2 , []( std::size_t , std::size_t ) { } ) == 1 );
  for( std::size_t p : { 1 , 2 , 4 } ) {
   ThreadPool pool( p );
   plain( pool );
   ThreadPool::Team team( pool , p );
   plain( team );
   }
#if defined( ADS_WITH_TBB )
  TBBExecutor tbb( tbbThreads() );
  plain( tbb );
#endif
  ThreadPool pool( 4 );
  std::atomic< int > nested{ 0 } , alone{ 0 } , made{ 0 };
  pool.bulk( 8 , [ & ]( std::size_t ) {
   if( ! pool.try_run( 2 , [ & ]( std::size_t ) { made.fetch_add( 1 ); } ) )
    nested.fetch_add( 1 );
   if( pool.run_upto( 2 , [ & ]( std::size_t i , std::size_t w ) {
	if( ( i == 0 ) && ( w == 1 ) )
	 alone.fetch_add( 1 );
        } ) == 1 )
    alone.fetch_add( 1 );
   } );
  CHECK( ( nested.load() == 8 ) && ( alone.load() == 16 ) );
  CHECK( made.load() == 0 );
  // the token set by the call 0 while the others wait for it: the calls
  // begun see it and return, those not claimed are never made
  std::stop_source stop;
  std::atomic< int > begun{ 0 };
  CHECK( pool.try_run(
    4 ,
    [ & ]( std::size_t i ) {
     begun.fetch_add( 1 );
     if( i == 0 ) {
      stop.request_stop();
      return;
      }
     while( ! stop.stop_requested() )
      std::this_thread::yield();
     } ,
    stop.get_token() ) );
  CHECK( ( begun.load() >= 1 ) && ( begun.load() <= 4 ) );
  std::atomic< int > after{ 0 };
  CHECK( pool.try_run( 4 , [ & ]( std::size_t ) { after.fetch_add( 1 ); } ) );
  CHECK( after.load() == 4 );
  } );
 }

// a team of q threads: its bulk() and invoke() use at most q threads at
// once, nested calls on the team included, and make every call; a team of
// one thread makes them on the caller; the quota given back, so that the
// team still runs afterwards; the concepts of the teams
ADS_TEST( "team-quota" )
{
 static_assert( QuotaExecutor< ThreadPool > );
 static_assert( GangExecutor< ThreadPool > );
 static_assert( GangExecutor< ThreadPool::Team > );
 static_assert( TaskExecutor< ThreadPool > );
 static_assert( QuotaExecutor< Sequential > && GangExecutor< Sequential > );
#if defined( ADS_WITH_TBB )
 static_assert( QuotaExecutor< TBBExecutor > );
 static_assert( GangExecutor< TBBExecutor > );
#endif
#if defined( _OPENMP )
 static_assert( ! QuotaExecutor< OpenMPExecutor > );
 static_assert( ! GangExecutor< OpenMPExecutor > );
#endif
#if defined( ADS_WITH_FASTFLOW )
 static_assert( ! QuotaExecutor< FastFlowExecutor > );
 static_assert( ! GangExecutor< FastFlowExecutor > );
#endif
 within( 120 , [] {
  ThreadPool pool( 8 );
  for( std::size_t q : { 1 , 2 , 3 , 5 , 8 } ) {
   ThreadPool::Team team = pool.split( q );
   CHECK( team.concurrency() == q );
   Width w;
   std::atomic< int > calls{ 0 };
   auto body = [ & ] {
    w.enter();
    for( int k = 0 ; k < 200 ; ++k )
     calls.fetch_add( k & 1 );
    std::this_thread::yield();
    w.leave();
    };
   team.bulk( 64 , [ & ]( std::size_t ) {
    body();
    team.bulk( 8 , [ & ]( std::size_t ) { body(); } );
    team.invoke( body , body );
    } );
   CHECK( calls.load() == 64 * 11 * 100 );
   // a thread that waits in a call is counted, so that the bound holds
   CHECK( w.most() <= int( q ) );
   std::atomic< int > again{ 0 };
   team.bulk( 32 , [ & ]( std::size_t ) { again.fetch_add( 1 ); } );
   CHECK( again.load() == 32 );
   }
  // a team of 1 makes everything on the caller
  ThreadPool::Team one( pool , 1 );
  const auto me = std::this_thread::get_id();
  std::atomic< int > elsewhere{ 0 };
  one.bulk( 64 , [ & ]( std::size_t ) {
   elsewhere.fetch_add( std::this_thread::get_id() == me ? 0 : 1 );
   } );
  CHECK( elsewhere.load() == 0 );
  } );
 }

// the runs of two teams at once: from two threads outside the pool, the
// 6 calls of two runs of 3 on a pool of 5 meet at one barrier, which they
// pass only if the two runs go on together; then from two calls of the
// pool, with the same barrier; a run of the pool waits for the workers that
// the runs of the teams hold, and runs once they return
ADS_TEST( "team-runs-together" )
{
 within( 120 , [] {
  ThreadPool pool( 5 );
  ThreadPool::Team a( pool , 3 ) , b( pool , 3 );
  {
   Meet meet( 6 );
   std::atomic< int > calls{ 0 };
   auto work = [ & ]( std::size_t ) {
    meet.wait();
    calls.fetch_add( 1 );
    };
   std::thread x( [ & ] { a.run( 3 , work ); } );
   b.run( 3 , work );
   x.join();
   CHECK( calls.load() == 6 );
   }
  {
   Meet meet( 4 );
   std::atomic< int > calls{ 0 } , admitted{ 0 };
   auto work = [ & ]( std::size_t ) {
    meet.wait();
    calls.fetch_add( 1 );
    };
   // two callers on the pool, each a run of 2 calls: 2 workers committed
   // besides the two callers, which hold their own threads
   pool.invoke(
     [ & ] { admitted.fetch_add( a.try_run( 2 , work ) ? 1 : 0 ); } ,
     [ & ] { admitted.fetch_add( b.try_run( 2 , work ) ? 1 : 0 ); } );
   // either both ran together, or the invoke ran on one thread, one after
   // the other, and the first run waited at the barrier: none waits forever
   // only if both were admitted at once
   CHECK( ( admitted.load() == 2 ) && ( calls.load() == 4 ) );
   }
  std::atomic< int > calls{ 0 };
  pool.run( 5 , [ & ]( std::size_t ) { calls.fetch_add( 1 ); } );
  CHECK( calls.load() == 5 );
  } );
 }

// the refusals of the runs of a team, at every level of the contracts: a
// run of the team in the call 0 of its run (the caller) and in a call of a
// worker; a run of another team inside it admitted while a worker is idle,
// refused once none is (run() throws, try_run() makes no call, run_upto()
// makes the call f( 0 , 1 ) with alone and none with refuse); the team runs
// afterwards
ADS_TEST( "team-run-nested" )
{
 within( 120 , [] {
  ThreadPool pool( 4 );
  ThreadPool::Team a( pool , 3 ) , b( pool , 2 ) , c( pool , 2 );
  std::atomic< int > refused{ 0 } , inner{ 0 } , alone{ 0 } , none{ 0 };
  Meet meet( 3 );
  std::atomic< bool > checked{ false };
  a.run( 3 , [ & ]( std::size_t i ) {
   meet.wait();  // all three calls of a begun: 2 workers reserved
   try {
    a.run( 2 , []( std::size_t ) { } );
    }
   catch( const contract_violation & ) {
    refused.fetch_add( 1 );
    }
   if( ! a.try_run( 2 , []( std::size_t ) { } ) )
    refused.fetch_add( 1 );
   if( i == 0 ) {
    // one worker free: a run of 2 of b admitted, then none free for c
    b.run( 2 , [ & ]( std::size_t j ) {
     inner.fetch_add( 1 );
     if( j != 0 ) {  // its worker held until the call 0 has checked
      while( ! checked.load() )
       std::this_thread::yield();
      return;
      }
     try {
      c.run( 2 , []( std::size_t ) { } );
      }
     catch( const contract_violation & ) {
      refused.fetch_add( 1 );
      }
     if( c.run_upto( 2 , [ & ]( std::size_t , std::size_t w ) {
	  alone.fetch_add( int( w ) );
	  } ) == 1 )
      alone.fetch_add( 1 );
     if( c.run_upto(
	   2 , []( std::size_t , std::size_t ) { } ,
	   RunFallback::refuse ) == 0 )
      none.fetch_add( 1 );
     checked.store( true );
     } );
    }
   while( ! checked.load() )  // the workers of a held as well
    std::this_thread::yield();
   } );
  CHECK( refused.load() == 7 );
  CHECK( ( inner.load() == 2 ) && ( alone.load() == 2 ) &&
	 ( none.load() == 1 ) );
  std::atomic< int > calls{ 0 };
  a.run( 3 , [ & ]( std::size_t ) { calls.fetch_add( 1 ); } );
  CHECK( calls.load() == 3 );
  } );
 }

// many threads at once on a pool and its teams, for the sanitizers: random
// bulk(), invoke(), run(), try_run() and run_upto() of three teams, from
// four threads outside the pool and from their calls, each run at a
// barrier of its width; every call made once, the commitments given back
// (a run of all the threads of the pool runs at the end)
ADS_TEST( "team-stress" )
{
 within( 300 , [] {
  ThreadPool pool( 6 );
  ThreadPool::Team t0( pool , 2 ) , t1( pool , 3 ) , t2( pool , 6 );
  ThreadPool::Team * team[ 3 ] = { &t0 , &t1 , &t2 };
  std::atomic< std::uint64_t > made{ 0 } , asked{ 0 };
  auto round = [ & ]( std::uint64_t seed ) {
   for( int r = 0 ; r < 40 ; ++r ) {
    seed = mix( seed );
    ThreadPool::Team & t = *team[ seed % 3 ];
    const std::size_t p = 1 + ( seed >> 8 ) % t.concurrency();
    switch( ( seed >> 16 ) % 4 ) {
     case 0:
      asked.fetch_add( 32 );
      t.bulk( 32 , [ & ]( std::size_t ) { made.fetch_add( 1 ); } );
      break;
     case 1: {
      Meet meet( p );
      if( t.try_run( p , [ & ]( std::size_t ) {
	   meet.wait();
	   made.fetch_add( 1 );
	   } ) )
       asked.fetch_add( p );
      break;
      }
     case 2: {
      const std::size_t w =
	t.run_upto( p , [ & ]( std::size_t , std::size_t w ) {
	 Meet meet( 1 );  // a width of 1 waits for none
	 ( void )w;
	 made.fetch_add( 1 );
	 } );
      asked.fetch_add( w );
      break;
      }
     default:
      asked.fetch_add( 2 );
      t.invoke( [ & ] { made.fetch_add( 1 ); } ,
		[ & ] { made.fetch_add( 1 ); } );
     }
    }
   };
  std::vector< std::thread > callers;
  for( std::uint64_t k = 0 ; k < 4 ; ++k )
   callers.emplace_back( [ & , k ] {
    round( k + 1 );
    pool.bulk( 4 , [ & ]( std::size_t i ) { round( 100 * k + i + 7 ); } );
    } );
  for( auto & c : callers )
   c.join();
  CHECK( made.load() == asked.load() );
  std::atomic< int > all{ 0 };
  pool.run( 6 , [ & ]( std::size_t ) { all.fetch_add( 1 ); } );
  CHECK( all.load() == 6 );
  } );
 }

// the scopes of isolation: they nest and put back the mark, isolate()
// returns the result of its call; in a scope the waits of bulk(),
// invoke(), run() and run_upto() of the pool and of a team run no task of
// another computation (here the jobs of a call of a run, which floods the
// deques), while their own calls are all made; out of the scope the mark
// is back
ADS_TEST( "isolated-waits" )
{
 CHECK( ! IsolationScope::active() );
 {
  const IsolationScope a;
  CHECK( IsolationScope::active() );
  {
   const IsolationScope b;
   CHECK( IsolationScope::active() );
   }
  CHECK( IsolationScope::active() );
  }
 CHECK( ! IsolationScope::active() );
 CHECK( isolate( [] { return( IsolationScope::active() ? 7 : 0 ); } ) == 7 );
 CHECK( ! IsolationScope::active() );
 within( 120 , [] {
  using clock = std::chrono::steady_clock;
  ThreadPool pool( 4 );
  ThreadPool::Team team( pool , 3 );
  static thread_local bool tl_isolated = false;  // the thread in a scope
  std::atomic< bool > flooding{ false } , stop{ false } , stolen{ false };
  std::atomic< int > foreign{ 0 } , own{ 0 } , floods{ 0 };
  // a foreign task of 10 us of the clock, whatever the load of the machine
  auto flood = [ & ]( std::size_t ) {
   if( tl_isolated )
    foreign.fetch_add( 1 );
   floods.fetch_add( 1 );
   busy( std::chrono::microseconds( 10 ) );
   };
  // a call that another thread makes, long enough for the caller to wait
  auto slow = [ & ] {
   stolen.store( true );
   std::this_thread::sleep_for( std::chrono::milliseconds( 20 ) );
   own.fetch_add( 1 );
   };
  // until slow is stolen, for at most 1 s: past it, the caller makes slow
  // itself after this call, and that invoke() has no wait
  auto waitStolen = [ & ] {
   const auto end = clock::now() + std::chrono::seconds( 1 );
   while( ! stolen.load() && ( clock::now() < end ) )
    std::this_thread::yield();
   };
  pool.run( 3 , [ & ]( std::size_t i ) {
   if( i == 1 ) {  // floods the deques until the isolated part ends
    while( ! stop.load() ) {
     pool.bulk( 64 , flood );
     flooding.store( true );
     }
    return;
    }
   if( i == 2 )
    return;
   while( ! flooding.load() )
    std::this_thread::yield();
   const IsolationScope scope;
   tl_isolated = true;
   for( int r = 0 ; r < 4 ; ++r ) {
    stolen.store( false );
    pool.invoke( waitStolen , slow );
    stolen.store( false );
    team.invoke( waitStolen , slow );
    pool.bulk( 16 , [ & ]( std::size_t ) {
     std::this_thread::sleep_for( std::chrono::milliseconds( 1 ) );
     own.fetch_add( 1 );
     } );
    team.bulk( 16 , [ & ]( std::size_t ) {
     std::this_thread::sleep_for( std::chrono::milliseconds( 1 ) );
     own.fetch_add( 1 );
     } );
    }
   tl_isolated = false;
   stop.store( true );
   } );
  CHECK( own.load() == 4 * ( 2 + 16 + 16 ) );
  CHECK( foreign.load() == 0 );
  CHECK( floods.load() > 0 );
  // the wait of a run, and of a run of a team, from a thread outside the
  // pool: the call 1 floods the pool with its own jobs, which the caller
  // in a scope does not help
  stop.store( false );
  foreign.store( 0 );
  {
   const IsolationScope scope;
   tl_isolated = true;
   pool.run( 2 , [ & ]( std::size_t i ) {
    if( i == 1 )
     for( int r = 0 ; r < 20 ; ++r )
      pool.bulk( 64 , flood );
    } );
   const std::size_t w =
     team.run_upto( 2 , [ & ]( std::size_t i , std::size_t ) {
      if( i == 1 )
       for( int r = 0 ; r < 20 ; ++r )
	pool.bulk( 64 , flood );
      } );
   CHECK( ( w == 1 ) || ( w == 2 ) );
   tl_isolated = false;
   }
  CHECK( foreign.load() == 0 );
  CHECK( ! IsolationScope::active() );
  } );
 }

// the nested teams: a team made from a team takes its tokens also from
// it, so that the calls of two nested teams at once use at most the quota
// of the team above them; a nested team of a team whose tokens are all
// out makes its calls on its caller, and the tokens all come back
ADS_TEST( "team-nested" )
{
 static_assert( QuotaExecutor< ThreadPool::Team > );
 within( 120 , [] {
  ThreadPool pool( 8 );
  ThreadPool::Team top = pool.split( 4 );
  ThreadPool::Team a = top.split( 3 ) , b = top.split( 3 );
  CHECK( ( a.concurrency() == 3 ) && ( a.parent() == &top ) );
  CHECK( top.parent() == nullptr );
  ThreadPool::Team c = a.split( 2 );
  CHECK( c.parent() == &a );
  Width w;
  std::atomic< int > calls{ 0 };
  auto body = [ & ]( std::size_t ) {
   w.enter();
   busy( std::chrono::microseconds( 20 ) );
   calls.fetch_add( 1 );
   w.leave();
   };
  for( int r = 0 ; r < 20 ; ++r )
   top.invoke(
     [ & ] {
      a.bulk( 32 , body );
      c.bulk( 8 , body );
      } ,
     [ & ] { b.bulk( 32 , body ); } );
  CHECK( calls.load() == 20 * 72 );
  // the two callers of top.invoke() and the tokens of top
  CHECK( w.most() <= 4 );
  // every token back: a hold() of the whole quota of top, once the
  // workers are idle again, gets it whole
  std::size_t got = 0;
  for( int k = 0 ; ( k < 2000 ) && ( got != 4 ) ; ++k ) {
   got = top.hold( 4 , []( std::size_t g ) { return( g ); } );
   if( got != 4 )
    std::this_thread::sleep_for( std::chrono::milliseconds( 1 ) );
   }
  CHECK( got == 4 );
  } );
 }

// a running bulk() of a team widens: a hold() takes every token of the
// team, a bulk() of the team on a call of the pool starts with none, and
// once the hold() ends its calls are made by more than one thread; each
// call is made once
ADS_TEST( "team-widen" )
{
 within( 120 , [] {
  using clock = std::chrono::steady_clock;
  const auto end = clock::now() + std::chrono::seconds( 20 );
  ThreadPool pool( 6 );
  ThreadPool::Team team( pool , 4 );
  std::atomic< bool > held{ false } , release{ false };
  std::atomic< int > begun{ 0 };
  std::vector< std::atomic< int > > made( 400 );
  std::mutex lock;
  std::set< std::thread::id > threads;
  pool.invoke(
    [ & ] {
     team.hold( 4 , [ & ]( std::size_t ) {
      held.store( true );
      while( ! release.load() && ( clock::now() < end ) )
       std::this_thread::yield();
      return( 0 );
      } );
     } ,
    [ & ] {
     while( ! held.load() && ( clock::now() < end ) )
      std::this_thread::yield();
     team.bulk( 400 , [ & ]( std::size_t i ) {
      if( begun.fetch_add( 1 ) == 20 )
       release.store( true );
      made[ i ].fetch_add( 1 );
      {
       std::lock_guard< std::mutex > g( lock );
       threads.insert( std::this_thread::get_id() );
       }
      std::this_thread::sleep_for( std::chrono::microseconds( 200 ) );
      } );
     } );
  CHECK( clock::now() < end );
  bool once = true;
  for( auto & m : made )
   once = once && ( m.load() == 1 );
  CHECK( once );
  CHECK( threads.size() > 1 );
  } );
 }

// a group of a team: its tasks are made by at most q threads at once (the
// thread that waits and the carriers of the q - 1 tokens), every task once,
// wait_any() and the exceptions as on the pool, a nested team bounded by
// the team above it, and a team of one thread makes every task on the
// thread that waits
ADS_TEST( "team-task-group" )
{
 static_assert( TaskExecutor< ThreadPool::Team > );
 static_assert( TaskExecutor< ContextExecutor< ThreadPool::Team > > );
 within( 120 , [] {
  ThreadPool pool( 8 );
  for( std::size_t q : { 1 , 2 , 3 , 5 } ) {
   ThreadPool::Team team( pool , q );
   ThreadPool::Team inner = team.split( q );
   Width w;
   std::atomic< int > made{ 0 };
   auto task = [ & ] {
    w.enter();
    busy( std::chrono::microseconds( 20 ) );
    made.fetch_add( 1 );
    w.leave();
    };
   {
    ThreadPool::Team::task_group g( team ) , h( inner );
    for( int k = 0 ; k < 64 ; ++k ) {
     g.run( task );
     h.run( task );
     }
    g.wait();
    h.wait();
    }
   CHECK( made.load() == 128 );
   CHECK( w.most() <= int( q ) );  // the thread that waits, q - 1 tokens
   ThreadPool::Team::task_group g( team );
   std::vector< std::atomic< int > > once( 32 );
   for( std::size_t k = 0 ; k < 32 ; ++k )
    g.run( [ & , k ] { once[ k ].fetch_add( 1 ); } );
   std::set< std::size_t > seen;
   for( std::size_t i = g.wait_any() ; i != g.npos ; i = g.wait_any() )
    seen.insert( i );
   CHECK( seen.size() == 32 );
   bool each = true;
   for( auto & o : once )
    each = each && ( o.load() == 1 );
   CHECK( each );
   g.run( [] { throw( std::runtime_error( "task" ) ); } );
   CHECK_THROWS( g.wait() , std::runtime_error );
   g.run( task );
   g.wait();
   }
  ThreadPool::Team one( pool , 1 );
  ThreadPool::Team::task_group g( one );
  const auto me = std::this_thread::get_id();
  std::atomic< int > elsewhere{ 0 };
  for( int k = 0 ; k < 32 ; ++k )
   g.run( [ & ] {
    elsewhere.fetch_add( std::this_thread::get_id() == me ? 0 : 1 );
    } );
  g.wait();
  CHECK( elsewhere.load() == 0 );
  } );
 }

// hold(): on a pool whose workers are idle it parks k - 1 of them, which
// make no call meanwhile (a bulk() of the holder runs on the free ones),
// a run that needs them is refused, and they are back once hold()
// returns, also when its call throws; on a team, the workers parked are
// also tokens of the team
ADS_TEST( "hold" )
{
 within( 120 , [] {
  ThreadPool pool( 4 );
  // the workers back to idle once their last task is over
  auto idle = [ & ]( std::size_t p ) {
   for( int k = 0 ; k < 2000 ; ++k ) {
    if( pool.try_run( p , []( std::size_t ) { } ) )
     return( true );
    std::this_thread::sleep_for( std::chrono::milliseconds( 1 ) );
    }
   return( false );
   };
  const std::size_t w = pool.hold( 3 , [ & ]( std::size_t g ) {
   CHECK( ! pool.try_run( 3 , []( std::size_t ) { } ) );
   std::mutex lock;
   std::set< std::thread::id > threads;
   pool.bulk( 256 , [ & ]( std::size_t ) {
    std::lock_guard< std::mutex > l( lock );
    threads.insert( std::this_thread::get_id() );
    } );
   CHECK( threads.size() <= 4 - ( g - 1 ) );
   return( g );
   } );
  CHECK( w == 3 );  // the workers of a pool just made are idle
  CHECK( idle( 4 ) );
  CHECK_THROWS(
    pool.hold(
      4 ,
      []( std::size_t ) -> int { throw( std::runtime_error( "hold" ) ); } ) ,
    std::runtime_error );
  CHECK( idle( 4 ) );
  CHECK( pool.hold( 1 , []( std::size_t g ) { return( g ); } ) == 1 );
  // on a team: once every worker is idle, the team gets all its quota, and
  // its tokens are then out, so that its bulk() runs on the caller
  ThreadPool::Team team( pool , 3 );
  std::size_t got = 0;
  std::atomic< int > elsewhere{ 0 };
  for( int k = 0 ; ( k < 2000 ) && ( got != 3 ) ; ++k ) {
   got = team.hold( 8 , [ & ]( std::size_t g ) {
    if( g == 3 ) {
     const auto me = std::this_thread::get_id();
     team.bulk( 64 , [ & ]( std::size_t ) {
      elsewhere.fetch_add( std::this_thread::get_id() == me ? 0 : 1 );
      } );
     }
    return( g );
    } );
   if( got != 3 )
    std::this_thread::sleep_for( std::chrono::milliseconds( 1 ) );
   }
  CHECK( got == 3 );
  CHECK( elsewhere.load() == 0 );
  CHECK( idle( 4 ) );
  } );
 }

// the decorator on every executor: each call of bulk(), invoke(), run(),
// try_run() and run_upto(), and each task of a group, sees the stack of the
// scopes and the handle of the frame that handed it, on whatever thread it
// runs, and the thread has its own back after it (also after a call that
// throws); a task stolen while a call waits sees its own context
ADS_TEST( "context-executor" )
{
 static_assert( TaskExecutor< ContextExecutor< ThreadPool > > );
 static_assert( GangExecutor< ContextExecutor< ThreadPool > > );
 static_assert( WorkerExecutor< ContextExecutor< Sequential > > );
#if defined( ADS_WITH_FASTFLOW )
 static_assert( ! TaskExecutor< ContextExecutor< FastFlowExecutor > > );
#endif
 within( 120 , [] {
  auto check = [ & ]( auto & e ) {
   using E = std::remove_reference_t< decltype( e ) >;
   ContextExecutor< E > ex( e , handleHooks() );
   int handle = 0;
   std::atomic< int > wrong{ 0 } , calls{ 0 };
   auto look = [ & ] {
    calls.fetch_add( 1 );
    if( ( ContextScope::current() != &labelB ) ||
	! ContextScope::contains( &labelA ) || ( tl_handle != &handle ) )
     wrong.fetch_add( 1 );
    };
   {
    ContextScope a( &labelA );
    ContextScope b( &labelB );
    tl_handle = &handle;
    ex.bulk( 64 , [ & ]( std::size_t ) { look(); } );
    ex.invoke( look , look );
    if constexpr( WorkerExecutor< E > ) {
     ex.run( std::min< std::size_t >( e.concurrency() , 2 ) ,
	     [ & ]( std::size_t ) { look(); } );
     }
    if constexpr( GangExecutor< E > ) {
     ( void )ex.try_run( 1 , [ & ]( std::size_t ) { look(); } );
     ( void )ex.run_upto( 1 , [ & ]( std::size_t , std::size_t ) { look(); } );
     }
    if constexpr( TaskExecutor< E > ) {
     // a group keeps a copy of the scope on top only, since the frame
     // that hands a task may end before it
     auto top = [ & ] {
      calls.fetch_add( 1 );
      if( ( ContextScope::current() != &labelB ) ||
	  ContextScope::contains( &labelA ) || ( tl_handle != &handle ) )
       wrong.fetch_add( 1 );
      };
     typename ContextExecutor< E >::task_group g( ex );
     for( int k = 0 ; k < 16 ; ++k )
      g.run( top );
     g.run( [ & ]( std::stop_token ) { top(); } );
     g.wait();
     }
    try {
     ex.bulk( 4 , [ & ]( std::size_t ) { throw( 1 ); } );
     }
    catch( int ) {
     }
    CHECK( ( ContextScope::current() == &labelB ) &&
	   ( tl_handle == &handle ) );
    tl_handle = nullptr;
    }
   CHECK( wrong.load() == 0 );
   CHECK( calls.load() >= 66 );
   // the threads of the executor have their own context back
   std::atomic< int > left{ 0 };
   e.bulk( 64 , [ & ]( std::size_t ) {
    if( ( tl_handle != nullptr ) || ( ContextScope::current() != nullptr ) )
     left.fetch_add( 1 );
    } );
   CHECK( left.load() == 0 );
   };
  onEach( check );
  // a task stolen while a call of another context waits: on a pool of 2,
  // the caller of a run of 2 under the label A waits in invoke() for a call
  // of the worker under the label B, whose bulk() of 64 calls, each of
  // which waits until one has run elsewhere, the caller may steal; each
  // sees B
  ThreadPool pool( 2 );
  ContextExecutor< ThreadPool > ex( pool , handleHooks() );
  std::atomic< int > wrong{ 0 };
  ContextScope a( &labelA );
  ex.run( 2 , [ & ]( std::size_t i ) {
   if( i == 0 ) {
    ContextScope c( &labelC );
    std::this_thread::sleep_for( std::chrono::milliseconds( 20 ) );
    return;
    }
   ContextScope b( &labelB );
   ex.bulk( 64 , [ & ]( std::size_t ) {
    if( ContextScope::current() != &labelB )
     wrong.fetch_add( 1 );
    } );
   } );
  CHECK( wrong.load() == 0 );
  } );
 }

namespace
{

/// a message of the tests of the channels: its sender, its receiver and
/// its number among those of the pair
struct Msg
{
 std::uint32_t from = 0;
 std::uint32_t to = 0;
 std::uint64_t seq = 0;
 };

/// one worker: empty batches, a push to itself, a drain of nothing; the
/// bounded mesh pushes what fits
template< class C >
void channelsAlone( C & c )
{
 const std::vector< Msg > none;
 CHECK( c.tryPush( 0 , 0 , std::span< const Msg >( none ) ) == 0 );
 CHECK( c.drain( 0 , []( Msg && ) { throw( 0 ); } ) == 0 );
 std::vector< Msg > m( 5 );
 for( std::size_t i = 0 ; i < m.size() ; ++i )
  m[ i ].seq = i;
 const std::size_t k = c.tryPush( 0 , 0 , std::span< const Msg >( m ) );
 CHECK( C::bounded ? ( k >= 1 ) : ( k == 5 ) );
 std::uint64_t next = 0;
 auto port = c.port( 0 );
 CHECK( port.drain( [ & ]( Msg && x ) { CHECK( x.seq == next++ ); } ) == k );
 CHECK( next == k );
 CHECK( port.drain( []( Msg && ) { } ) == 0 );
 }

/// p workers on a pool send random batches to random workers, retrying
/// what a bounded family refuses and draining while they send, until each
/// has received all its messages; the messages of each pair in order
template< class C , class... A >
void channelsTraffic( std::size_t p , std::uint64_t seed , A... args )
{
 C c( p , args... );
 const std::size_t N = 3000;
 // the messages of each pair, known in advance
 std::vector< std::vector< std::uint32_t > > dest( p );
 std::vector< std::uint64_t > expect( p , 0 );
 for( std::size_t i = 0 ; i < p ; ++i ) {
  std::mt19937_64 g( seed + i );
  for( std::size_t k = 0 ; k < N ; ++k ) {
   dest[ i ].push_back( std::uint32_t( g() % p ) );
   ++expect[ dest[ i ].back() ];
   }
  }
 ThreadPool pool( p );
 std::vector< std::vector< std::uint64_t > > seen(
   p , std::vector< std::uint64_t >( p , 0 ) );
 std::atomic< bool > bad{ false };
 pool.run( p , [ & ]( std::size_t me ) {
  std::mt19937_64 g( seed * 7 + me );
  std::vector< std::uint64_t > seq( p , 0 );
  std::uint64_t got = 0;
  auto take = [ & ]( Msg && x ) {
   if( ( x.to != me ) || ( x.seq != seen[ me ][ x.from ]++ ) )
    bad.store( true );
   ++got;
   };
  std::size_t k = 0;
  std::vector< Msg > batch;
  while( ( k < N ) && ! bad.load() ) {
   // a batch of 0 to 7 messages to the destination of the next one
   const std::uint32_t to = dest[ me ][ k ];
   const std::size_t b = std::size_t( g() % 8 );
   batch.clear();
   while( ( batch.size() < b ) && ( k < N ) && ( dest[ me ][ k ] == to ) ) {
    batch.push_back( Msg{ std::uint32_t( me ) , to , seq[ to ]++ } );
    ++k;
    }
   // a worker that finds nothing to push nor to drain leaves its processor
   // to the receiver it waits for, which with more workers than processors
   // may not be running, and stops when another has failed, whose inbox
   // nobody drains any more
   std::size_t sent = 0;
   unsigned spin = 0;
   while( ( sent < batch.size() ) && ! bad.load() ) {
    const std::size_t j =
      c.tryPush( me , to , std::span< const Msg >( batch ).subspan( sent ) );
    sent += j;
    if( ( c.drain( me , take ) == 0 ) && ( j == 0 ) )
     detail::longPause( spin );
    else
     spin = 0;
    }
   if( b == 0 )
    c.drain( me , take );
   }
  const auto end =
    std::chrono::steady_clock::now() + std::chrono::seconds( 20 );
  while( ( got < expect[ me ] ) && ! bad.load() ) {
   if( c.drain( me , take ) == 0 ) {
    if( std::chrono::steady_clock::now() > end ) {
     bad.store( true );
     return;
     }
    std::this_thread::yield();
    }
   }
  } );
 CHECK( ! bad.load() );
 for( std::size_t i = 0 ; i < p ; ++i ) {
  std::uint64_t s = 0;
  for( std::size_t j = 0 ; j < p ; ++j )
   s += seen[ i ][ j ];
  CHECK( s == expect[ i ] );
  }
 }

/// the tests of a family, with the arguments of its constructor
template< class C , class... A >
void channelsFamily( A... args )
{
 static_assert( ChannelFamily< C > );
 {
  C c( 1 , args... );
  channelsAlone( c );
  }
 for( std::size_t p : { 1 , 2 , 3 , 5 } )
  for( std::uint64_t seed : { 1 , 2 } )
   channelsTraffic< C >( p , seed , args... );
 }

/// the 3 preconditions of a family: no worker refused, and a worker out of
/// [ 0 , p ) refused by a push, as sender or as receiver, and by a drain
template< class C , class... A >
void channelsContracts( A... args )
{
 CHECK_THROWS( C( 0 , args... ) , contract_violation );
 C c( 2 , args... );
 const std::vector< Msg > one( 1 );
 const std::span< const Msg > m( one );
 CHECK_THROWS( c.tryPush( 2 , 0 , m ) , contract_violation );
 CHECK_THROWS( c.tryPush( 0 , 2 , m ) , contract_violation );
 CHECK_THROWS( c.drain( 2 , []( Msg && ) { } ) , contract_violation );
 CHECK( c.tryPush( 1 , 0 , m ) == 1 && c.drain( 0 , []( Msg && ) { } ) == 1 );
 }

}  // end( namespace )

// each family alone and under random traffic of 1 to 5 workers
ADS_TEST( "channels" )
{
 channelsFamily< LockedChannels< Msg > >();
 channelsFamily< LockedChannels< Msg , ThreadPool::lock_type > >();
#if defined( _OPENMP )
 channelsFamily< LockedChannels< Msg , OpenMPLock > >();
#endif
#if defined( ADS_WITH_TBB )
 channelsFamily< LockedChannels< Msg , TBBExecutor::lock_type > >();
#endif
#if defined( ADS_WITH_FASTFLOW )
 channelsFamily< LockedChannels< Msg , FastFlowLock > >();
#endif
 channelsFamily< InboxChannels< Msg > >();
 channelsFamily< LaneChannels< Msg > >();
 channelsFamily< LaneChannels< Msg , 2 > >();
 channelsFamily< MeshChannels< Msg > >( std::size_t( 2 ) );
 channelsFamily< MeshChannels< Msg > >( std::size_t( 1024 ) );
 channelsFamily< DefaultChannels< Msg , ThreadPool > >();
 // the bounded mesh refuses what does not fit
 MeshChannels< Msg > mesh( 2 , 2 );
 const std::vector< Msg > five( 5 );
 CHECK( mesh.tryPush( 0 , 1 , std::span< const Msg >( five ) ) == 2 );
 CHECK( mesh.tryPush( 0 , 1 , std::span< const Msg >( five ) ) == 0 );
 CHECK( mesh.tryPush( 1 , 1 , std::span< const Msg >( five ) ) == 2 );
 CHECK( mesh.drain( 1 , []( Msg && ) { } ) == 4 );
 CHECK( mesh.drain( 0 , []( Msg && ) { } ) == 0 );
 }

// the lanes of InboxChannels made only by the first push of a thread into
// an inbox: none before any push, one per inbox reached by one thread, and
// on a ring of p workers, each sending to the next one only, at least one
// and at most the threads of the pool in each inbox, with all the batches
// received; the precondition of lanes()
ADS_TEST( "channels-inbox-lazy" )
{
 const std::vector< Msg > one( 1 );
 const std::span< const Msg > m( one );
 {
  InboxChannels< Msg > c( 4 );
  for( std::size_t i = 0 ; i < 4 ; ++i )
   CHECK( c.lanes( i ) == 0 );
  CHECK( c.tryPush( 0 , 2 , m ) == 1 );
  CHECK( c.tryPush( 1 , 2 , m ) == 1 );  // the same thread, the same lane
  CHECK( ( c.lanes( 0 ) == 0 ) && ( c.lanes( 1 ) == 0 ) );
  CHECK( ( c.lanes( 2 ) == 1 ) && ( c.lanes( 3 ) == 0 ) );
  CHECK( c.drain( 2 , []( Msg && ) { } ) == 2 );
  CHECK( c.lanes( 2 ) == 1 );  // a lane lives as long as its inbox
  CHECK_THROWS( ( void )c.lanes( 4 ) , contract_violation );
  }
 for( const std::size_t p : { 2 , 3 , 6 } ) {
  InboxChannels< Msg > c( p );
  const std::size_t N =
    ADS::test::scaled( std::size_t( 2000 ) , std::size_t( 200 ) );
  std::vector< std::uint64_t > got( p , 0 );
  std::atomic< bool > bad{ false };
  ThreadPool pool( p );
  pool.run( p , [ & ]( std::size_t me ) {
   const std::size_t to = ( me + 1 ) % p;
   auto take = [ & ]( Msg && ) { ++got[ me ]; };
   // a refused push with nothing to drain leaves the processor to the
   // receiver, and a worker stops once another has given up its wait
   for( std::size_t k = 0 ; ( k < N ) && ! bad.load() ; ++k ) {
    const Msg x{ std::uint32_t( me ) , std::uint32_t( to ) , k };
    unsigned spin = 0;
    while( ( c.tryPush( me , to , std::span< const Msg >( &x , 1 ) ) == 0 ) &&
	   ! bad.load() )
     if( c.drain( me , take ) == 0 )
      detail::longPause( spin );
     else
      spin = 0;
    c.drain( me , take );
    }
   const auto end =
     std::chrono::steady_clock::now() + std::chrono::seconds( 20 );
   while( ( got[ me ] < N ) && ! bad.load() )
    if( c.drain( me , take ) == 0 ) {
     if( std::chrono::steady_clock::now() > end )
      bad.store( true );
     std::this_thread::yield();
     }
   } );
  CHECK( ! bad.load() );
  for( std::size_t i = 0 ; i < p ; ++i ) {
   CHECK( got[ i ] == N );
   CHECK( ( c.lanes( i ) >= 1 ) && ( c.lanes( i ) <= p ) );
   }
  }
 }

// the queues of MeshChannels made only by the first push of a pair: none
// before any push, one per pair that pushed, an empty push making none,
// nothing lost by a drain that meets the places still empty; on a ring of
// p workers, each sending to the next one only, p queues in all, with all
// the batches received
ADS_TEST( "channels-mesh-lazy" )
{
 const std::vector< Msg > one( 1 );
 const std::span< const Msg > m( one );
 {
  MeshChannels< Msg > c( 4 , 2 );
  CHECK( c.queues() == 0 );
  CHECK( c.drain( 2 , []( Msg && ) { } ) == 0 );
  CHECK( c.tryPush( 0 , 2 , std::span< const Msg >() ) == 0 );
  CHECK( c.queues() == 0 );
  CHECK( c.tryPush( 0 , 2 , m ) == 1 );
  CHECK( c.tryPush( 0 , 2 , m ) == 1 );  // the same pair, the same queue
  CHECK( c.tryPush( 1 , 2 , m ) == 1 );
  CHECK( c.tryPush( 0 , 2 , m ) == 0 );  // full, of capacity 2
  CHECK( c.queues() == 2 );
  CHECK( c.drain( 2 , []( Msg && ) { } ) == 3 );
  CHECK( c.queues() == 2 );  // a queue lives as long as the channels
  }
 for( const std::size_t p : { 2 , 3 , 6 } ) {
  MeshChannels< Msg > c( p );
  const std::size_t N =
    ADS::test::scaled( std::size_t( 2000 ) , std::size_t( 200 ) );
  std::vector< std::uint64_t > got( p , 0 );
  std::atomic< bool > bad{ false };
  ThreadPool pool( p );
  pool.run( p , [ & ]( std::size_t me ) {
   const std::size_t to = ( me + 1 ) % p;
   auto take = [ & ]( Msg && ) { ++got[ me ]; };
   // a refused push with nothing to drain leaves the processor to the
   // receiver, and a worker stops once another has given up its wait
   for( std::size_t k = 0 ; ( k < N ) && ! bad.load() ; ++k ) {
    const Msg x{ std::uint32_t( me ) , std::uint32_t( to ) , k };
    unsigned spin = 0;
    while( ( c.tryPush( me , to , std::span< const Msg >( &x , 1 ) ) == 0 ) &&
	   ! bad.load() )
     if( c.drain( me , take ) == 0 )
      detail::longPause( spin );
     else
      spin = 0;
    c.drain( me , take );
    }
   const auto end =
     std::chrono::steady_clock::now() + std::chrono::seconds( 20 );
   while( ( got[ me ] < N ) && ! bad.load() )
    if( c.drain( me , take ) == 0 ) {
     if( std::chrono::steady_clock::now() > end )
      bad.store( true );
     std::this_thread::yield();
     }
   } );
  CHECK( ! bad.load() );
  for( std::size_t i = 0 ; i < p ; ++i )
   CHECK( got[ i ] == N );
  CHECK( c.queues() == p );
  }
 }

// the 12 preconditions of the 4 families, and the capacity of the queues
// of the mesh, a power of 2 of at least 2
ADS_TEST( "channels-contracts" )
{
 channelsContracts< LockedChannels< Msg > >();
 channelsContracts< InboxChannels< Msg > >();
 channelsContracts< LaneChannels< Msg > >();
 channelsContracts< MeshChannels< Msg > >( std::size_t( 2 ) );
 for( const std::size_t c : { 0 , 1 , 3 , 1000 } )
  CHECK_THROWS( MeshChannels< Msg >( 2 , c ) , contract_violation );
 }

// the tree of tasks 1 .. L, each task t with the children 2t and 2t + 1,
// against its sum; no task; a master that stops after K results; an
// exception of a worker
ADS_TEST( "feedback-farm" )
{
 onEach( []( auto & ex ) {
#if defined( ADS_WITH_FASTFLOW )
  using E = std::remove_reference_t< decltype( ex ) >;
  constexpr bool ff = std::is_same_v< E , FastFlowExecutor >;
#else
  constexpr bool ff = false;
#endif
  const std::size_t P = ex.concurrency();
  for( std::size_t w : { std::size_t( 0 ) , ff ? P : P - 1 } ) {
   const long L = 5000;
   long sum = 0 , results = 0;
   feedbackFarm< long , long >(
     ex , w , []( auto emit ) { emit( 1L ); } ,
     [ & ]( long r , auto emit ) {
      sum += r;
      ++results;
      if( 2 * r <= L )
       emit( 2 * r );
      if( 2 * r + 1 <= L )
       emit( 2 * r + 1 );
      return( true );
      } ,
     []( long t ) { return( t ); } );
   CHECK( results == L );
   CHECK( sum == L * ( L + 1 ) / 2 );
   // no task
   bool called = false;
   feedbackFarm< long , long >(
     ex , w , []( auto ) { } ,
     [ & ]( long , auto ) {
      called = true;
      return( true );
      } ,
     []( long t ) { return( t ); } );
   CHECK( ! called );
   // stopped after K results, with many tasks left
   const long K = 37;
   results = 0;
   feedbackFarm< long , long >(
     ex , w ,
     []( auto emit ) {
      for( long t = 0 ; t < 1000 ; ++t )
       emit( t );
      } ,
     [ & ]( long , auto ) { return( ++results < K ); } ,
     []( long t ) { return( t + 1 ); } );
   CHECK( results == K );
   // an exception of a worker
   CHECK_THROWS( ( feedbackFarm< long , long >(
		   ex , w ,
		   []( auto emit ) {
		    for( long t = 0 ; t < 100 ; ++t )
		     emit( t );
		    } ,
		   []( long , auto ) { return( true ); } ,
		   []( long t ) -> long {
		    if( t == 42 )
		     throw( std::runtime_error( "work" ) );
		    return( t );
		    } ) ) ,
		 std::runtime_error );
   }
  } );
 }

// the indices of the farm: work( t , i ) with i in [ 0 , w ), each index on
// one thread for the whole farm and distinct indices on distinct threads;
// start( emit , m ) with m = w, the master on a thread of its own, the
// caller on the emulations of the pool, of OpenMP and of Sequential; the
// tree of tasks still summed right
ADS_TEST( "farm-indices" )
{
 onEach( []( auto & ex ) {
  using E [[maybe_unused]] = std::remove_reference_t< decltype( ex ) >;
#if defined( ADS_WITH_FASTFLOW )
  constexpr bool ff = std::is_same_v< E , FastFlowExecutor >;
#else
  constexpr bool ff = false;
#endif
  const std::size_t P = ex.concurrency();
  for( std::size_t w : { std::size_t( 0 ) , ff ? P : P - 1 } ) {
   const std::size_t slots = std::max< std::size_t >( w , 1 );
   std::mutex m;
   std::vector< std::set< std::thread::id > > who( slots );
   std::thread::id master;
   std::size_t index = 99;
   bool masterCaller = false;
   std::atomic< bool > bad{ false };
   const long L = 3000;
   long sum = 0;
   feedbackFarm< long , long >(
     ex , w ,
     [ & ]( auto emit , std::size_t i ) {
      index = i;
      master = std::this_thread::get_id();
      masterCaller = isRunCaller();
      emit( 1L );
      } ,
     [ & ]( long r , auto emit ) {
      sum += r;
      if( 2 * r <= L )
       emit( 2 * r );
      if( 2 * r + 1 <= L )
       emit( 2 * r + 1 );
      return( true );
      } ,
     [ & ]( long t , std::size_t i ) {
      if( i >= slots )
       bad.store( true );
      else {
       std::lock_guard< std::mutex > g( m );
       who[ i ].insert( std::this_thread::get_id() );
       }
      return( t );
      } );
   CHECK( ! bad.load() );
   CHECK( sum == L * ( L + 1 ) / 2 );
   CHECK( index == w );
   std::set< std::thread::id > all;
   std::size_t used = 0;
   for( const auto & s : who ) {
    CHECK( s.size() <= 1 );
    used += s.size();
    all.insert( s.begin() , s.end() );
    }
   CHECK( all.size() == used );
   if( w == 0 ) {
    CHECK( masterCaller );
    CHECK( ( used == 1 ) &&
	   ( *who[ 0 ].begin() == std::this_thread::get_id() ) );
    }
   else {
    CHECK( all.count( master ) == 0 );
    if( ff )
     CHECK( ! masterCaller );
    else
     CHECK( masterCaller && ( master == std::this_thread::get_id() ) );
    }
   }
  } );
 }

namespace
{

/// the random tree of the seed explored by the p workers of ex over the
/// mailbox of the channels C with batches of b messages, each node sent to
/// the worker that owns its key; every worker checks, when it sees the
/// end, that all the nodes were explored
template< class C , class Te = SharedDeficit , class E , class... A >
void mailboxTree( E & ex , std::size_t p , std::size_t b , std::uint32_t d ,
		  std::uint64_t seed , bool root , A... args )
{
 const std::uint64_t n = root ? treeSize( d , seed ) : 0;
 Mailbox< Node , C , NoCoalescing , Te > mb( p , b , args... );
 std::atomic< std::uint64_t > done{ 0 };
 std::vector< std::uint64_t > atEnd( p , ~0ull );
 ex.run( p , [ & ]( std::size_t me ) {
  std::vector< Node > stack;
  if( root && ( ownerOf( seed , p ) == me ) )
   stack.push_back( Node{ seed , 0 } );
  unsigned k = 0;
  for( ; ; ) {
   mb.poll( me , [ & ]( Node && v ) { stack.push_back( v ); } );
   if( ! stack.empty() ) {
    for( int j = 0 ; ( j < 16 ) && ! stack.empty() ; ++j ) {
     const Node v = stack.back();
     stack.pop_back();
     done.fetch_add( 1 , std::memory_order_relaxed );
     children( v , d , seed , [ & ]( Node c ) {
      const std::size_t o = ownerOf( c.key , p );
      if( o == me )
       stack.push_back( c );
      else
       mb.send( me , o , c );
      } );
     }
    k = 0;
    continue;
    }
   if( mb.quiescent( me ) )
    break;
   detail::spinPause( k );
   }
  atEnd[ me ] = done.load( std::memory_order_relaxed );
  } );
 CHECK( done.load() == n );
 for( std::size_t i = 0 ; i < p ; ++i )
  CHECK( atEnd[ i ] == n );
 CHECK( mb.terminated() );
 std::uint64_t sent = 0 , received = 0;
 for( std::size_t i = 0 ; i < p ; ++i ) {
  sent += mb.sent( i );
  received += mb.received( i );
  CHECK( mb.batches( i ) <= mb.sent( i ) );
  CHECK( ( mb.sent( i ) == 0 ) || ( mb.batches( i ) >= 1 ) );
  }
 CHECK( sent == received );
 // nothing is left after a termination
 CHECK( mb.leftovers( []( Node && ) { } ) == 0 );
 }

/// the random tree of the seed explored by the p workers of a pool over the
/// mailbox of the channels C with batches of b messages, stopped by the
/// worker 0 after it has explored `limit` nodes, or by another thread
/// after `delay` microseconds, racing with the sends; every message sent
/// is handed once, by a poll or by leftovers(), as the counts and the sums
/// of the keys of the sends tell
template< class C , class Te = SharedDeficit , class... A >
void mailboxStop( std::size_t p , std::size_t b , std::uint64_t seed ,
		  long limit ,
		  long delay , A... args )
{
 const std::uint32_t d = 14;
 Mailbox< Node , C , NoCoalescing , Te > mb( p , b , args... );
 std::atomic< std::uint64_t > sends{ 0 } , sendSum{ 0 } , polls{ 0 } ,
   pollSum{ 0 };
 ThreadPool pool( p );
 std::thread stopper;
 if( delay >= 0 )
  stopper = std::thread( [ & ] {
   std::this_thread::sleep_for( std::chrono::microseconds( delay ) );
   mb.stop();
   } );
 pool.run( p , [ & ]( std::size_t me ) {
  std::vector< Node > stack;
  if( ownerOf( seed , p ) == me )
   stack.push_back( Node{ seed , 0 } );
  std::uint64_t n = 0 , s = 0 , k = 0 , ks = 0;
  long done = 0;
  unsigned spin = 0;
  auto take = [ & ]( Node && v ) {
   ++k;
   ks += mix( v.key );
   stack.push_back( v );
   };
  while( ! mb.stopped() ) {
   mb.poll( me , take );
   if( ! stack.empty() ) {
    for( int j = 0 ; ( j < 16 ) && ! stack.empty() ; ++j ) {
     const Node v = stack.back();
     stack.pop_back();
     if( ( me == 0 ) && ( ++done == limit ) )
      mb.stop();
     children( v , d , seed , [ & ]( Node c ) {
      const std::size_t o = ownerOf( c.key , p );
      if( o == me )
       stack.push_back( c );
      else {
       ++n;
       s += mix( c.key );
       mb.send( me , o , c );
       }
      } );
     }
    spin = 0;
    continue;
    }
   if( mb.quiescent( me ) )
    break;
   detail::spinPause( spin );
   }
  sends.fetch_add( n );
  sendSum.fetch_add( s );
  polls.fetch_add( k );
  pollSum.fetch_add( ks );
  } );
 if( stopper.joinable() )
  stopper.join();
 CHECK( mb.terminated() );
 for( std::size_t i = 0 ; i < p ; ++i )
  CHECK( mb.quiescent( i ) || ! mb.stopped() );
 std::uint64_t left = 0 , leftSum = 0;
 const std::size_t got = mb.leftovers( [ & ]( Node && v ) {
  ++left;
  leftSum += mix( v.key );
  } );
 CHECK( got == left );
 CHECK( sends.load() == polls.load() + left );
 CHECK( sendSum.load() == pollSum.load() + leftSum );
 CHECK( mb.leftovers( []( Node && ) { } ) == 0 );
 std::uint64_t pushed = 0 , received = 0;
 for( std::size_t i = 0 ; i < p ; ++i ) {
  pushed += mb.sent( i );
  received += mb.received( i );
  }
 CHECK( received == polls.load() );
 CHECK( pushed <= sends.load() );
 }

/// the stops of a family on 1, 2 and 4 workers, batches of 1 and 16, by a
/// worker after few and many nodes, at once, and by another thread
template< class C , class Te = SharedDeficit , class... A >
void stopFamily( A... args )
{
 for( std::size_t p : { 1 , 2 , 4 } )
  for( std::size_t b : { 1 , 16 } ) {
   for( long limit : { 1L , 50L , 5000L } )
    mailboxStop< C , Te >( p , b , 3 + limit , limit , -1 , args... );
   for( long delay : { 0L , 200L , 2000L } )
    mailboxStop< C , Te >( p , b , 7 + delay , -1 , delay , args... );
   }
 }

/// the trees of a family on pools of 1, 2 and 4 workers, batches of 1, 7
/// and 64, with no root and with random roots
template< class C , class Te = SharedDeficit , class... A >
void mailboxFamily( A... args )
{
 for( std::size_t p : { 1 , 2 , 4 } ) {
  ThreadPool pool( p );
  for( std::size_t b : { 1 , 7 , 64 } ) {
   mailboxTree< C , Te >( pool , p , b , 12 , 5 , false , args... );
   for( std::uint64_t seed : { 1 , 2 , 3 } )
    mailboxTree< C , Te >( pool , p , b , 12 , seed , true , args... );
   }
  }
 }

/// the random trees of the seeds 1 , 2 , ... explored one after the other
/// by p threads on one mailbox of the channels C with batches of b
/// messages, a phase per tree, separated by a std::barrier whose
/// completion checks the phase and rearms the mailbox for the next: all the
/// workers active, or only the owner of the root; every third phase is
/// stopped by the worker 0 after a few nodes, and its messages recovered by
/// leftovers() before the mailbox is rearmed
template< class C , class Te = SharedDeficit , class... A >
void mailboxPhases( std::size_t p , std::size_t b , A... args )
{
 const std::uint32_t d = 11;
 const int phases = 12;
 Mailbox< Node , C , NoCoalescing , Te > mb( p , b , args... );
 std::atomic< std::uint64_t > done{ 0 } , sends{ 0 } , sendSum{ 0 } ,
   polls{ 0 } ,
   pollSum{ 0 };
 int phase = 0 , bad = 0;
 auto stopped = []( int t ) { return( t % 3 == 2 ); };
 auto seed = []( int t ) { return( std::uint64_t( t + 1 ) ); };
 auto check = [ & ]( void ) noexcept {  // the phase, by one thread
  std::uint64_t left = 0 , leftSum = 0;
  mb.leftovers( [ & ]( Node && v ) {
   ++left;
   leftSum += mix( v.key );
   } );
  if( stopped( phase ) )
   bad += ! mb.stopped() || ( sends != polls + left ) ||
	  ( sendSum != pollSum + leftSum );
  else
   bad += mb.stopped() || ( left != 0 ) || ( sends != polls ) ||
	  ( sendSum != pollSum ) || ( done != treeSize( d , seed( phase ) ) );
  done = sends = sendSum = polls = pollSum = 0;
  const std::size_t owner = ownerOf( seed( ++phase ) , p );
  if( phase % 2 )
   mb.rearm( [ & ]( std::size_t me ) { return( me == owner ); } );
  else
   mb.rearm();
  bad += mb.stopped() || mb.terminated();
  };
 std::barrier sync( std::ptrdiff_t( p ) , check );
 std::vector< std::thread > T;
 for( std::size_t me = 0 ; me < p ; ++me )
  T.emplace_back( [ & , me ] {
   for( int t = 0 ; t < phases ; ++t ) {
    std::vector< Node > stack;
    if( ownerOf( seed( t ) , p ) == me )
     stack.push_back( Node{ seed( t ) , 0 } );
    std::uint64_t n = 0 , s = 0 , k = 0 , ks = 0 , x = 0;
    long work = 0;
    unsigned spin = 0;
    auto take = [ & ]( Node && v ) {
     ++k;
     ks += mix( v.key );
     stack.push_back( v );
     };
    for( ; ; ) {
     mb.poll( me , take );
     if( ! stack.empty() && ! mb.stopped() ) {
      for( int j = 0 ; ( j < 16 ) && ! stack.empty() ; ++j ) {
       const Node v = stack.back();
       stack.pop_back();
       ++x;
       if( ( me == 0 ) && stopped( t ) && ( ++work == 40 ) )
	mb.stop();
       children( v , d , seed( t ) , [ & ]( Node c ) {
	const std::size_t o = ownerOf( c.key , p );
	if( o == me )
	 stack.push_back( c );
	else {
	 ++n;
	 s += mix( c.key );
	 mb.send( me , o , c );
	 }
        } );
       }
      spin = 0;
      continue;
      }
     if( mb.quiescent( me ) )
      break;
     detail::spinPause( spin );
     }
    done += x;
    sends += n;
    sendSum += s;
    polls += k;
    pollSum += ks;
    sync.arrive_and_wait();
    }
   } );
 for( auto & t : T )
  t.join();
 CHECK( bad == 0 );
 CHECK( phase == phases );
 }

}  // end( namespace )

// the termination of the trees on every family, and on every executor with
// the default family of its own
ADS_TEST( "mailbox-termination" )
{
 mailboxFamily< LockedChannels< Node > >();
 mailboxFamily< InboxChannels< Node > >();
 mailboxFamily< LaneChannels< Node > >();
 mailboxFamily< MeshChannels< Node > >( std::size_t( 2 ) );
 mailboxFamily< MeshChannels< Node > >( std::size_t( 1024 ) );
 onEach( []( auto & ex ) {
  using E = std::remove_reference_t< decltype( ex ) >;
  const std::size_t p = ex.concurrency();
  mailboxTree< DefaultChannels< Node , E > >( ex , p , 8 , 12 , 9 , true );
  mailboxTree< DefaultChannels< Node , E > >( ex , p , 8 , 12 , 9 , false );
  } );
 }

// the stop on every family, the mesh also of capacity 2, whose full queues
// leave messages in the outboxes when the stop comes
ADS_TEST( "mailbox-stop" )
{
 stopFamily< LockedChannels< Node > >();
 stopFamily< InboxChannels< Node > >();
 stopFamily< LaneChannels< Node > >();
 stopFamily< MeshChannels< Node > >( std::size_t( 2 ) );
 stopFamily< MeshChannels< Node > >( std::size_t( 1024 ) );
 // a stop before any work, and one called twice
 Mailbox< Node > mb( 3 , 4 );
 mb.stop();
 mb.stop();
 CHECK( mb.stopped() && mb.terminated() );
 for( std::size_t i = 0 ; i < 3 ; ++i ) {
  CHECK( mb.quiescent( i ) );
  mb.send( i , ( i + 1 ) % 3 , Node{ i , 0 } );
  CHECK( mb.poll( i , []( Node && ) { } ) == 0 );
  CHECK( ! mb.flush( i ) );
  CHECK( mb.sent( i ) == 0 );
  }
 std::uint64_t keys = 0;
 CHECK( mb.leftovers( [ & ]( Node && v ) { keys += v.key + 1; } ) == 3 );
 CHECK( keys == 6 );
 }

// the sends never wait: a mesh of capacity 2 between two workers, batches
// of 4, driven by one thread; the part of a batch that does not fit stays
// in the outbox, send() tries it again only a batch later, flush() and
// quiescent() say false while something is left, and the messages come in
// their order, each once
ADS_TEST( "mailbox-full" )
{
 Mailbox< std::uint64_t > mb( 2 , 4 , std::size_t( 2 ) );
 std::vector< std::uint64_t > got;
 auto take = [ & ]( std::uint64_t && x ) { got.push_back( x ); };
 for( std::uint64_t k = 0 ; k < 4 ; ++k )
  mb.send( 0 , 1 , k );
 CHECK( ( mb.sent( 0 ) == 2 ) && ( mb.batches( 0 ) == 1 ) );
 for( std::uint64_t k = 4 ; k < 8 ; ++k )
  mb.send( 0 , 1 , k );  // a push at 6 left, refused
 CHECK( ( mb.sent( 0 ) == 2 ) && ( mb.batches( 0 ) == 1 ) );
 CHECK( ! mb.flush( 0 ) );
 CHECK( ! mb.quiescent( 0 ) );
 CHECK( ! mb.terminated() );
 CHECK( mb.poll( 1 , take ) == 2 );
 int rounds = 0;
 while( ! mb.flush( 0 ) ) {
  CHECK( mb.poll( 1 , take ) == 2 );
  ++rounds;
  }
 CHECK( rounds == 2 );
 CHECK( ( mb.sent( 0 ) == 8 ) && ( mb.batches( 0 ) == 4 ) );
 CHECK( ! mb.quiescent( 0 ) );  // passive, two on their way
 CHECK( ! mb.terminated() );
 CHECK( mb.poll( 1 , take ) == 2 );
 CHECK( mb.quiescent( 1 ) && mb.quiescent( 0 ) && mb.terminated() );
 CHECK( got.size() == 8 );
 for( std::size_t i = 0 ; i < got.size() ; ++i )
  CHECK( got[ i ] == i );
 CHECK( mb.received( 1 ) == 8 );
 CHECK( mb.leftovers( []( std::uint64_t && ) { } ) == 0 );
 }

namespace
{

// the exception contract of the channels, on every family: a drain whose
// call of f throws at the n-th message, of 5 pushed in two batches, leaves
// the others, which the next drain hands in their order, each once; a push
// whose copy of a message throws pushes none of them; no message is used
// after it was destroyed nor destroyed twice (the canary of Probe)
template< class C , class... A >
void channelsThrow( A... args )
{
 using test::Probe;
 const long base = Probe::alive().load();
 for( long n = 0 ; n < 6 ; ++n ) {
  C c( 2 , args... );
  const std::vector< Probe > m{ 0 , 1 , 2 , 3 , 4 };
  CHECK( c.tryPush( 1 , 0 , std::span< const Probe >( m ).first( 2 ) ) == 2 );
  CHECK( c.tryPush( 1 , 0 , std::span< const Probe >( m ).last( 3 ) ) == 3 );
  std::vector< int > got;
  long calls = 0;
  try {
   c.drain( 0 , [ & ]( Probe && x ) {
    got.push_back( x.id );
    if( calls++ == n )
     throw( std::runtime_error( "handler" ) );
    } );
   }
  catch( const std::runtime_error & ) {
   }
  c.drain( 0 , [ & ]( Probe && x ) { got.push_back( x.id ); } );
  CHECK( got == ( std::vector< int >{ 0 , 1 , 2 , 3 , 4 } ) );
  Probe::arm( n );
  bool thrown = false;
  try {
   c.tryPush( 1 , 0 , std::span< const Probe >( m ) );
   }
  catch( const std::runtime_error & ) {
   thrown = true;
   }
  Probe::disarm();
  got.clear();
  c.drain( 0 , [ & ]( Probe && x ) { got.push_back( x.id ); } );
  CHECK( got.size() == ( thrown ? 0u : 5u ) );
  }
 CHECK( Probe::alive().load() == base );
 }

// a handler of poll() that throws at the n-th of 3 messages, on one thread
// driving 2 workers: the messages handed are uncounted, so that the next
// poll hands the others and the termination is detected; a flush whose
// push throws leaves its messages, uncounted, in the outbox, which a later
// flush pushes; then the same on a pool of 2 threads under a watchdog
template< class C , class... A >
void mailboxThrow( A... args )
{
 using test::Probe;
 for( long n = 0 ; n < 3 ; ++n ) {
  Mailbox< Probe , C > mb( 2 , 8 , args... );
  for( int i = 0 ; i < 3 ; ++i )
   mb.send( 1 , 0 , Probe( i ) );
  CHECK( ! mb.quiescent( 1 ) );  // pushed, passive
  std::vector< int > got;
  long calls = 0;
  try {
   mb.poll( 0 , [ & ]( Probe && x ) {
    got.push_back( x.id );
    if( calls++ == n )
     throw( std::runtime_error( "handler" ) );
    } );
   }
  catch( const std::runtime_error & ) {
   }
  mb.poll( 0 , [ & ]( Probe && x ) { got.push_back( x.id ); } );
  CHECK( got == ( std::vector< int >{ 0 , 1 , 2 } ) );
  CHECK( ( mb.received( 0 ) == 3 ) && mb.quiescent( 0 ) && mb.terminated() );
  }
 for( long n = 0 ; n < 4 ; ++n ) {
  Mailbox< Probe , C > mb( 2 , 8 , args... );
  for( int i = 0 ; i < 4 ; ++i )
   mb.send( 0 , 1 , Probe( i ) );
  Probe::arm( n );
  bool thrown = false;
  try {
   mb.flush( 0 );
   }
  catch( const std::runtime_error & ) {
   thrown = true;
   }
  Probe::disarm();
  CHECK( mb.pending( 0 ) == ( thrown ? 4u : 0u ) );
  CHECK( ! mb.quiescent( 0 ) );
  std::vector< int > got;
  mb.poll( 1 , [ & ]( Probe && x ) { got.push_back( x.id ); } );
  CHECK( got == ( std::vector< int >{ 0 , 1 , 2 , 3 } ) );
  CHECK( mb.quiescent( 1 ) && mb.quiescent( 0 ) && mb.terminated() );
  }
 test::withinSeconds( 60 , [ & ] {
  ThreadPool pool( 2 );
  Mailbox< Probe , C > mb( 2 , 2 , args... );
  std::vector< int > got;
  pool.run( 2 , [ & ]( std::size_t me ) {
   if( me == 1 )
    for( int i = 0 ; i < 3 ; ++i )
     mb.send( 1 , 0 , Probe( i ) );
   long calls = 0;
   while( ! mb.quiescent( me ) )
    try {
     mb.poll( me , [ & ]( Probe && x ) {
      got.push_back( x.id );
      if( calls++ == 1 )
       throw( std::runtime_error( "handler" ) );
      } );
     }
    catch( const std::runtime_error & ) {
     }
   } );
  CHECK( got == ( std::vector< int >{ 0 , 1 , 2 } ) );
  } );
 }

}  // end( namespace )

// the exception contract of the channels on every family, the mesh also
// of capacity 2 (the queue of a pair full after the second message)
ADS_TEST( "exceptions-channels" )
{
 channelsThrow< LockedChannels< test::Probe > >();
 channelsThrow< InboxChannels< test::Probe > >();
 channelsThrow< LaneChannels< test::Probe , 2 > >();
 channelsThrow< MeshChannels< test::Probe > >();
 }

// the termination of the mailbox after a handler or a push that throws, on
// every family
ADS_TEST( "exceptions-mailbox-poll" )
{
 mailboxThrow< LockedChannels< test::Probe > >();
 mailboxThrow< InboxChannels< test::Probe > >();
 mailboxThrow< LaneChannels< test::Probe , 2 > >();
 mailboxThrow< MeshChannels< test::Probe > >();
 }

// one mailbox for a sequence of computations: the phases of mailboxPhases
// on every family, 1 to 4 threads, batches of 1 and 16, the mesh also of
// capacity 2; then, on one thread, rearm() refused while an outbox holds a
// message, while a worker is active, and after a stop with messages in an
// inbox that leftovers() has not taken (the audit), and accepted after the
// end, with the workers active and passive as asked
ADS_TEST( "mailbox-rearm" )
{
 for( std::size_t p : { 1 , 2 , 4 } )
  for( std::size_t b : { 1 , 16 } ) {
   mailboxPhases< LockedChannels< Node > >( p , b );
   mailboxPhases< InboxChannels< Node > >( p , b );
   mailboxPhases< LaneChannels< Node > >( p , b );
   mailboxPhases< MeshChannels< Node > >( p , b , std::size_t( 2 ) );
   mailboxPhases< MeshChannels< Node > >( p , b , std::size_t( 1024 ) );
   }
 if constexpr( ! ADS::test::kAllContracts )  // the rest, on the contracts
  return;
 Mailbox< std::uint64_t > mb( 2 , 4 );
 auto none = []( std::uint64_t && ) { };
 mb.send( 0 , 1 , 7 );  // in the outbox
 CHECK_THROWS( mb.rearm() , contract_violation );
 CHECK( ! mb.quiescent( 0 ) );                    // pushed, 0 passive
 CHECK_THROWS( mb.rearm() , contract_violation );  // 1 active
 CHECK( mb.poll( 1 , none ) == 1 );
 CHECK( mb.quiescent( 1 ) && mb.quiescent( 0 ) && mb.terminated() );
 mb.rearm( []( std::size_t me ) { return( me == 1 ); } );
 CHECK( ! mb.terminated() && ! mb.quiescent( 0 ) );  // 0 passive
 mb.send( 1 , 0 , 8 );
 CHECK( mb.flush( 1 ) && ! mb.quiescent( 0 ) );
 CHECK( mb.poll( 0 , none ) == 1 );  // 0 active by receiving
 CHECK( ! mb.quiescent( 0 ) );
 CHECK( mb.quiescent( 1 ) && mb.terminated() );
 mb.rearm();
 mb.send( 0 , 1 , 9 );
 CHECK( mb.flush( 0 ) );
 mb.stop();  // 9 left in the inbox of 1
 CHECK_THROWS( mb.rearm() , contract_violation );
 mb.rearm();  // the audit took it
 CHECK( ! mb.stopped() && ( mb.leftovers( none ) == 0 ) );
 mb.send( 1 , 0 , 10 );
 mb.stop();
 CHECK( mb.leftovers( none ) == 1 );  // from the outbox of 1
 mb.rearm();
 CHECK( ! mb.stopped() && ! mb.terminated() && ! mb.quiescent( 0 ) );
 CHECK( mb.quiescent( 1 ) && mb.terminated() );
 CHECK( ( mb.sent( 0 ) == 2 ) && ( mb.sent( 1 ) == 1 ) &&
	( mb.received( 0 ) == 1 ) && ( mb.received( 1 ) == 1 ) );
 }

namespace
{

/// a message of the shortest paths: a relaxation of the vertex v to the
/// distance d, or a probe of v (kind 1), whose order with the relaxations
/// of v the merge keeps
struct Label
{
 std::uint32_t v;
 std::uint64_t d;
 std::uint8_t kind;
 };

/// the key of a label, its vertex
struct LabelHead
{
 std::uint32_t operator()( const Label & x ) const { return( x.v ); }
 };

/// the merge of two relaxations of one vertex by the least distance; a
/// probe is never merged
bool lowest( Label & p , const Label & x )
{
 if( ( p.kind != 0 ) || ( x.kind != 0 ) )
  return( false );
 p.d = std::min( p.d , x.d );
 return( true );
 }

/// a mailbox of labels coalesced by their vertex on the channels C, by the
/// map M (void for the default)
template< class C , class M = void >
using LabelBox = Mailbox< Label , C , CoalesceBy< LabelHead , M > >;

/// no distance
constexpr std::uint64_t kFar = ~std::uint64_t( 0 );

/// a random digraph of n vertices, 1 to 4 arcs out of each, of costs 1 to 9
using Arcs =
  std::vector< std::vector< std::pair< std::uint32_t , std::uint64_t > > >;

Arcs randomArcs( std::uint32_t n , std::uint64_t seed )
{
 Arcs a( n );
 std::mt19937_64 g( seed );
 for( std::uint32_t v = 0 ; v < n ; ++v )
  for( std::uint64_t j = 1 + g() % 4 ; j > 0 ; --j )
   a[ v ].emplace_back( std::uint32_t( g() % n ) , 1 + g() % 9 );
 return( a );
 }

/// the distances from s by Dijkstra, on one thread
std::vector< std::uint64_t > dijkstra( const Arcs & a , std::uint32_t s )
{
 std::vector< std::uint64_t > d( a.size() , kFar );
 using Item = std::pair< std::uint64_t , std::uint32_t >;
 std::priority_queue< Item , std::vector< Item > , std::greater<> > q;
 d[ s ] = 0;
 q.emplace( 0 , s );
 while( ! q.empty() ) {
  const auto [ dv , v ] = q.top();
  q.pop();
  if( dv > d[ v ] )
   continue;
  for( const auto & [ w , c ] : a[ v ] )
   if( dv + c < d[ w ] ) {
    d[ w ] = dv + c;
    q.emplace( d[ w ] , w );
    }
  }
 return( d );
 }

/// what a worker of the shortest paths counts
struct PathCounts
{
 std::uint64_t sends = 0;  ///< the calls of send()
 std::uint64_t taken = 0;  ///< the messages handed by poll()
 };

/// the loop of the worker me of p over the mailbox mb of labels, the
/// distances from s by relaxations in any order (label correcting): lower(
/// v , d ) lowers the distance of a vertex of me, true if it was larger,
/// dist( v ) is that distance; the worker 0 stops the mailbox after `stop`
/// vertices (never if negative); every seventh send is followed by a probe
template< class MB , class Lower , class Dist >
PathCounts pathWorker( MB & mb , const Arcs & a , std::uint32_t s ,
		       std::size_t me , long stop , Lower && lower ,
		       Dist && dist )
{
 const std::size_t p = mb.size();
 PathCounts c;
 std::vector< std::uint32_t > stack;
 if( ( ownerOf( s , p ) == me ) && lower( s , 0 ) )
  stack.push_back( s );
 long done = 0;
 unsigned spin = 0;
 auto take = [ & ]( Label && x ) {
  ++c.taken;
  if( ( x.kind == 0 ) && lower( x.v , x.d ) )
   stack.push_back( x.v );
  };
 for( ; ; ) {
  mb.poll( me , take );
  if( ! stack.empty() && ! mb.stopped() ) {
   for( int j = 0 ; ( j < 16 ) && ! stack.empty() ; ++j ) {
    const std::uint32_t v = stack.back();
    stack.pop_back();
    if( ( me == 0 ) && ( ++done == stop ) )
     mb.stop();
    for( const auto & [ w , cost ] : a[ v ] ) {
     const std::uint64_t nd = dist( v ) + cost;
     const std::size_t o = ownerOf( w , p );
     if( o == me ) {
      if( lower( w , nd ) )
       stack.push_back( w );
      continue;
      }
     mb.send( me , o , Label{ w , nd , 0 } , lowest );
     if( ++c.sends % 7 == 0 ) {
      mb.send( me , o , Label{ w , 0 , 1 } , lowest );
      ++c.sends;
      }
     }
    }
   spin = 0;
   continue;
   }
  if( mb.quiescent( me ) )
   break;
  detail::spinPause( spin );
  }
 return( c );
 }

/// the distances from 0 on a random digraph by the p workers of a pool over
/// a mailbox of the channels C with batches of b messages, coalesced: the
/// same as Dijkstra's, and every message sent handed once or merged; with
/// a stop by the worker 0, every message sent handed once, by a poll or by
/// leftovers(), or merged; the merges, summed into *merged
template< class C , class M = void , class... A >
void coalescedPaths( std::size_t p , std::size_t b , std::uint64_t seed ,
		     long stop , std::uint64_t * merged , A... args )
{
 const std::uint32_t n = 400;
 const Arcs a = randomArcs( n , seed );
 const auto ref = dijkstra( a , 0 );
 LabelBox< C , M > mb( p , b , args... );
 std::vector< std::uint64_t > d( n , kFar );  // d[ v ] of its owner only
 std::atomic< std::uint64_t > sends{ 0 } , taken{ 0 };
 ThreadPool pool( p );
 pool.run( p , [ & ]( std::size_t me ) {
  const PathCounts c = pathWorker(
    mb , a , 0 , me , stop ,
    [ & ]( std::uint32_t v , std::uint64_t x ) {
     if( x >= d[ v ] )
      return( false );
     d[ v ] = x;
     return( true );
     } ,
    [ & ]( std::uint32_t v ) { return( d[ v ] ); } );
  sends += c.sends;
  taken += c.taken;
  } );
 std::uint64_t got = 0 , pushed = 0 , m = 0;
 for( std::size_t i = 0 ; i < p ; ++i ) {
  got += mb.received( i );
  pushed += mb.sent( i );
  m += mb.merged( i );
  }
 const std::uint64_t left = mb.leftovers( []( Label && ) { } );
 CHECK( got == taken.load() );
 CHECK( sends.load() == got + left + m );
 CHECK( pushed <= sends.load() - m );
 if( stop < 0 ) {
  CHECK( left == 0 );
  CHECK( pushed == got );
  CHECK( d == ref );
  }
 *merged += m;
 }

/// the paths of a family on 1, 2 and 4 workers, batches of 1, 16 and 64,
/// to the end and stopped after few and many vertices, by the map M (void
/// for the default); some merge
template< class C , class M = void , class... A >
void coalescedFamily( A... args )
{
 std::uint64_t merged = 0;
 for( std::size_t p : { 1 , 2 , 4 } )
  for( std::size_t b : { 1 , 16 , 64 } )
   for( std::uint64_t seed : { 1 , 2 } ) {
    coalescedPaths< C , M >( p , b , seed , -1 , &merged , args... );
    for( long stop : { 1L , 30L } )
     coalescedPaths< C , M >( p , b , seed + 10 , stop , &merged , args... );
    }
 CHECK( merged > 0 );
 }

/// the distance of a vertex as an observer keeps it, incrementally: the
/// state of the consumer
struct LeastLabel
{
 std::vector< std::uint64_t > d;
 void on( const Label & e ) { d[ e.v ] = std::min( d[ e.v ] , e.d ); }
 };

/// the distances recomputed from scratch from all the labels seen
struct LabelLog
{
 std::size_t n = 0;
 std::vector< Label > log;
 void on( const Label & e ) { log.push_back( e ); }
 [[nodiscard]] std::vector< std::uint64_t > distances( void ) const {
  std::vector< std::uint64_t > d( n , kFar );
  for( const Label & e : log )
   d[ e.v ] = std::min( d[ e.v ] , e.d );
  return( d );
  }
 };

/// the phases of the shortest paths from the sources 0 , 7 , 14 , ... on
/// one random digraph, by p threads on one mailbox of the channels C with
/// batches of b messages, coalesced, the distances of each worker kept by
/// LeastLabel under a Shadow with LabelLog; the completion of a
/// std::barrier audits the phase by audit() before it rearms the mailbox,
/// with the predicate of each worker: the shadow agrees, and the distances
/// of its vertices are Dijkstra's. The phase 1 corrupts a distance of the
/// incremental state, which the shadow sees, the phase 2 one of both, which
/// only Dijkstra's sees, the phase 3 is stopped, its messages recovered by
/// leftovers() and audited by the shadow alone, which holds; the others
/// are kept as they are, and the audit holds
template< class C , class... A >
void auditedPhases( std::size_t p , std::size_t b , A... args )
{
 const std::uint32_t n = 300;
 const int phases = 6;
 const Arcs a = randomArcs( n , 5 );
 using Sd = Shadow< LeastLabel , LabelLog >;
 std::vector< LeastLabel > inc( p );
 std::vector< LabelLog > scr( p );
 std::vector< Sd > sd;
 for( std::size_t me = 0 ; me < p ; ++me ) {
  inc[ me ].d.assign( n , kFar );
  scr[ me ].n = n;
  sd.emplace_back( inc[ me ] , scr[ me ] );
  }
 LabelBox< C > mb( p , b , args... );
 auto source = []( int t ) { return( std::uint32_t( 7 * t ) ); };
 auto stopped = []( int t ) { return( t == 3 ); };
 auto both = []( auto & o ) {
  if constexpr( std::is_same_v< std::decay_t< decltype( o ) > , LeastLabel > )
   return( o.d );
  else
   return( o.distances() );
  };
 int phase = 0 , bad = 0;
 std::vector< std::uint64_t > ref = dijkstra( a , source( 0 ) );
 auto exact = [ & ]( std::size_t me ) {
  for( std::uint32_t v = 0 ; v < n ; ++v )
   if( ( ownerOf( v , p ) == me ) && ( inc[ me ].d[ v ] != ref[ v ] ) )
    return( false );
  return( true );
  };
 auto check = [ & ]( void ) noexcept {  // the phase, by one thread
  bool fired = false;
  try {
   if( stopped( phase ) ) {
    mb.leftovers( []( Label && ) { } );
    mb.audit( [ & ]( std::size_t me ) { return( sd[ me ].agree( both ) ); } );
    }
   else {
    // a vertex reached by its owner, other than the source
    std::uint32_t v = source( phase ) + 1;
    while( ( ref[ v % n ] == kFar ) || ( ref[ v % n ] == 0 ) )
     ++v;
    v %= n;
    const std::size_t o = ownerOf( v , p );
    if( phase == 1 )
     inc[ o ].d[ v ] -= 1;
    if( phase == 2 )
     sd[ o ].on( Label{ v , ref[ v ] - 1 , 0 } );
    mb.audit( [ & ]( std::size_t me ) {
     return( sd[ me ].agree( both ) && exact( me ) );
     } );
    }
   }
  catch( const contract_violation & ) {
   fired = true;
   }
  bad += fired != ( ( phase == 1 ) || ( phase == 2 ) );
  for( std::size_t me = 0 ; me < p ; ++me ) {
   inc[ me ].d.assign( n , kFar );
   scr[ me ].log.clear();
   }
  ref = dijkstra( a , source( ++phase ) );
  mb.rearm();
  };
 std::barrier sync( std::ptrdiff_t( p ) , check );
 std::vector< std::thread > T;
 for( std::size_t me = 0 ; me < p ; ++me )
  T.emplace_back( [ & , me ] {
   for( int t = 0 ; t < phases ; ++t ) {
    auto lower = [ & ]( std::uint32_t v , std::uint64_t x ) {
     if( x >= inc[ me ].d[ v ] )
      return( false );
     sd[ me ].on( Label{ v , x , 0 } );
     return( true );
     };
    pathWorker( mb , a , source( t ) , me , stopped( t ) ? 25 : -1 , lower ,
		[ & ]( std::uint32_t v ) { return( inc[ me ].d[ v ] ); } );
    sync.arrive_and_wait();
    }
   } );
 for( auto & t : T )
  t.join();
 CHECK( bad == 0 );
 CHECK( phase == phases );
 }

}  // end( namespace )

// the coalescing of the outboxes on one thread: two relaxations of a
// vertex merged into the least, a probe that closes the run of its vertex,
// a merge with no result, the map emptied by a push and by leftovers();
// on a mesh of capacity 2, a push that takes part of the outbox empties
// the map, so that no merge reaches a place shifted, and one that takes
// nothing keeps it; a merge after a stop, the counts of merged() and
// sent(), and the plain send(), which closes the run of its key
/// the coalescing of one worker in an outbox by the map M (void for the
/// default)
template< class M >
void coalescedUnit( void )
{
 std::vector< Label > got;
 auto take = [ & ]( Label && x ) { got.push_back( x ); };
 auto is = [ & ]( std::size_t i , std::uint32_t v , std::uint64_t d ,
		  std::uint8_t k ) {
  return( ( got[ i ].v == v ) && ( got[ i ].d == d ) &&
	   ( got[ i ].kind == k ) );
  };
 {
  LabelBox< LockedChannels< Label > , M > mb( 2 , 4 );
  mb.send( 0 , 1 , Label{ 5 , 10 , 0 } , lowest );
  mb.send( 0 , 1 , Label{ 5 , 7 , 0 } , lowest );  // merged
  mb.send( 0 , 1 , Label{ 6 , 3 , 0 } , lowest );
  mb.send( 0 , 1 , Label{ 5 , 0 , 1 } , lowest );  // a probe, kept
  CHECK( ( mb.merged( 0 ) == 1 ) && ( mb.sent( 0 ) == 0 ) );
  mb.send( 0 , 1 , Label{ 5 , 3 , 0 } , lowest );  // after the probe
  CHECK( mb.sent( 0 ) == 4 );                 // pushed, 4 messages
  mb.send( 0 , 1 , Label{ 5 , 2 , 0 } , lowest );  // the map is empty
  mb.send( 0 , 1 , Label{ 5 , 1 , 0 } , lowest );
  mb.send( 0 , 1 , Label{ 6 , 9 , 0 } );  // unknown to the map
  mb.send( 0 , 1 , Label{ 6 , 8 , 0 } , lowest );
  mb.send( 0 , 1 , Label{ 6 , 4 , 0 } ,
	   []( Label & q , const Label & x ) { q.d += x.d; } );
  CHECK( mb.merged( 0 ) == 3 );
  CHECK( mb.flush( 0 ) );
  CHECK( mb.poll( 1 , take ) == 7 );
  CHECK( got.size() == 7 );
  CHECK( is( 0 , 5 , 7 , 0 ) && is( 1 , 6 , 3 , 0 ) && is( 2 , 5 , 0 , 1 ) &&
	 is( 3 , 5 , 3 , 0 ) && is( 4 , 5 , 1 , 0 ) && is( 5 , 6 , 9 , 0 ) &&
	 is( 6 , 6 , 12 , 0 ) );
  CHECK( ( mb.sent( 0 ) == 7 ) && ( mb.received( 1 ) == 7 ) );
  CHECK( ! mb.quiescent( 0 ) && mb.quiescent( 1 ) && mb.quiescent( 0 ) &&
	 mb.terminated() );
  // after a stop the merges go on in the outbox, and leftovers() hands
  // what they left and empties the map
  mb.rearm();
  mb.stop();
  mb.send( 1 , 0 , Label{ 2 , 9 , 0 } , lowest );
  mb.send( 1 , 0 , Label{ 2 , 4 , 0 } , lowest );
  got.clear();
  CHECK( mb.leftovers( take ) == 1 );
  CHECK( is( 0 , 2 , 4 , 0 ) && ( mb.merged( 1 ) == 1 ) );
  mb.rearm();
  mb.send( 1 , 0 , Label{ 2 , 8 , 0 } , lowest );  // no stale place
  CHECK( mb.flush( 1 ) );
  got.clear();
  CHECK( ( mb.poll( 0 , take ) == 1 ) && is( 0 , 2 , 8 , 0 ) );
  }
 {
  // a mesh of capacity 2, batches of 4: the push at 4 takes 1 and 2
  LabelBox< MeshChannels< Label > , M > mb( 2 , 4 , std::size_t( 2 ) );
  for( std::uint32_t v = 1 ; v <= 4 ; ++v )
   mb.send( 0 , 1 , Label{ v , 10 * v , 0 } , lowest );
  CHECK( mb.sent( 0 ) == 2 );
  mb.send( 0 , 1 , Label{ 3 , 5 , 0 } , lowest );  // places shifted
  CHECK( mb.merged( 0 ) == 0 );
  mb.send( 0 , 1 , Label{ 3 , 4 , 0 } , lowest );  // into the last 3
  CHECK( mb.merged( 0 ) == 1 );
  mb.send( 0 , 1 , Label{ 5 , 50 , 0 } , lowest );
  mb.send( 0 , 1 , Label{ 6 , 60 , 0 } , lowest );
  mb.send( 0 , 1 , Label{ 7 , 70 , 0 } , lowest );  // 6: a push refused
  CHECK( mb.sent( 0 ) == 2 );
  mb.send( 0 , 1 , Label{ 5 , 1 , 0 } , lowest );  // the map was kept
  CHECK( mb.merged( 0 ) == 2 );
  got.clear();
  while( ! mb.flush( 0 ) )
   mb.poll( 1 , take );
  mb.poll( 1 , take );
  CHECK( got.size() == 8 );
  CHECK( is( 0 , 1 , 10 , 0 ) && is( 1 , 2 , 20 , 0 ) && is( 2 , 3 , 30 ,
							     0 ) &&
	 is( 3 , 4 , 40 , 0 ) && is( 4 , 3 , 4 , 0 ) && is( 5 , 5 , 1 , 0 ) &&
	 is( 6 , 6 , 60 , 0 ) && is( 7 , 7 , 70 , 0 ) );
  CHECK( ( mb.sent( 0 ) == 8 ) && ( mb.received( 1 ) == 8 ) );
  }
 {
  // a plain send closes the run of its key: the relaxation after an
  // invalidation stays after it, and merges with the next ones
  LabelBox< LockedChannels< Label > , M > mb( 2 , 64 );
  mb.send( 0 , 1 , Label{ 6 , 8 , 0 } , lowest );
  mb.send( 0 , 1 , Label{ 6 , 0 , 1 } );          // the invalidation
  mb.send( 0 , 1 , Label{ 6 , 4 , 0 } , lowest );  // not into 8
  mb.send( 0 , 1 , Label{ 6 , 2 , 0 } , lowest );  // into 4
  mb.send( 0 , 1 , Label{ 7 , 5 , 1 } );          // a key never merged
  mb.send( 0 , 1 , Label{ 7 , 3 , 0 } , lowest );
  CHECK( mb.merged( 0 ) == 1 );
  got.clear();
  CHECK( mb.flush( 0 ) && ( mb.poll( 1 , take ) == 5 ) );
  CHECK( is( 0 , 6 , 8 , 0 ) && is( 1 , 6 , 0 , 1 ) && is( 2 , 6 , 2 , 0 ) &&
	 is( 3 , 7 , 5 , 1 ) && is( 4 , 7 , 3 , 0 ) );
  }
 }

ADS_TEST( "mailbox-coalesce" )
{
 using Dense = DenseHashMap< std::uint32_t , std::size_t >;
 using Flat = FlatHashTable< std::uint32_t , std::size_t >;
 static_assert( MailboxCoalescing< NoCoalescing , Label > &&
		MailboxCoalescing< CoalesceBy< LabelHead > , Label > &&
		MailboxCoalescing< CoalesceBy< LabelHead , Dense > , Label > &&
		MailboxCoalescing< CoalesceBy< LabelHead , Flat > , Label > &&
		! MailboxCoalescing< CoalesceBy< LabelHead > , int > );
 coalescedUnit< void >();
 coalescedUnit< Dense >();
 coalescedUnit< Flat >();
 }

// the coalescing by many workers: the shortest paths by relaxations in any
// order, merged by the least distance with probes in between, on every
// family, the mesh also of capacity 2 (pushes of part of a batch), and
// there also by the two flat maps, to the end against Dijkstra and
// stopped, every message handed once or merged
ADS_TEST( "mailbox-coalesce-paths" )
{
 coalescedFamily< LockedChannels< Label > >();
 coalescedFamily< InboxChannels< Label > >();
 coalescedFamily< LaneChannels< Label > >();
 coalescedFamily< MeshChannels< Label > >( std::size_t( 2 ) );
 coalescedFamily< MeshChannels< Label > >( std::size_t( 1024 ) );
 coalescedFamily< MeshChannels< Label > ,
		  DenseHashMap< std::uint32_t , std::size_t > >(
   std::size_t( 2 ) );
 coalescedFamily< MeshChannels< Label > ,
		  FlatHashTable< std::uint32_t , std::size_t > >(
   std::size_t( 2 ) );
 }

// the audit at a quiescent point: the phases of auditedPhases on every
// family, the predicate that fails on a corrupted state caught; on one
// thread, audit() refused while an outbox holds a message, while a worker
// is active and after a stop with messages in an inbox, and a predicate
// false of no worker caught
ADS_TEST( "mailbox-audit" )
{
 if constexpr( ! ADS::test::kAllContracts )  // the audits, at 3 alone
  return;
 for( std::size_t p : { 1 , 2 , 4 } )
  for( std::size_t b : { 1 , 16 } ) {
   auditedPhases< LockedChannels< Label > >( p , b );
   auditedPhases< InboxChannels< Label > >( p , b );
   auditedPhases< LaneChannels< Label > >( p , b );
   auditedPhases< MeshChannels< Label > >( p , b , std::size_t( 2 ) );
   }
 Mailbox< std::uint64_t > mb( 2 , 4 );
 auto none = []( std::uint64_t && ) { };
 auto yes = []( void ) { return( true ); };
 mb.send( 0 , 1 , 7 );  // in the outbox
 CHECK_THROWS( mb.audit( yes ) , contract_violation );
 CHECK( ! mb.quiescent( 0 ) );  // pushed, 1 active
 CHECK_THROWS( mb.audit( yes ) , contract_violation );
 CHECK( mb.poll( 1 , none ) == 1 );
 CHECK( mb.quiescent( 1 ) && mb.quiescent( 0 ) );
 mb.audit( yes );
 mb.audit( []( std::size_t me ) { return( me < 2 ); } );
 CHECK_THROWS( mb.audit( []( void ) { return( false ); } ) ,
	       contract_violation );
 CHECK_THROWS( mb.audit( []( std::size_t me ) { return( me == 0 ); } ) ,
	       contract_violation );
 mb.rearm();
 mb.send( 0 , 1 , 9 );
 CHECK( mb.flush( 0 ) );
 mb.stop();  // 9 left in the inbox of 1
 CHECK_THROWS( mb.audit( yes ) , contract_violation );  // drains it
 mb.audit( yes );
 }

// the owners of the keys: in range, all of them used, one worker
ADS_TEST( "owner-of" )
{
 std::set< std::size_t > used;
 for( std::uint64_t k = 0 ; k < 1000 ; ++k ) {
  const std::size_t o = ownerOf( mix( k ) , 7 );
  CHECK( o < 7 );
  used.insert( o );
  CHECK( ownerOf( k , 1 ) == 0 );
  }
 CHECK( used.size() == 7 );
 CHECK( ownerOf( 10 , 4 , []( int k ) { return( std::size_t( k * 3 ) ); } ) ==
	2 );
 }

namespace
{

/// the frontier of a best-first search of the nodes of the random tree
using Frontier = StealingFrontier< std::uint64_t , Node >;

/// the counts of a search on a frontier
struct Counts
{
 std::atomic< std::uint64_t > pushed{ 0 } , popped{ 0 } , sum{ 0 } , seen{ 0 };
 std::atomic< bool > up{ true };  // the keys of each worker
 };

/// the best-first search of the random tree of depth d on the frontier F
/// run by ex, the key of a child its parent's plus 1 to 64; the worker
/// that pops the node `limit` of all stops the search there, or throws if
/// `boom`
template< class E >
void search( E & ex , Frontier & F , std::uint32_t d , std::uint64_t seed ,
	     bool root , Counts & c , long limit = -1 , bool boom = false )
{
 if( root ) {
  F.push( 0 , 0 , Node{ seed , 0 } );
  c.pushed.fetch_add( 1 );
  }
 F.run( ex , [ & ]( std::size_t i ) {
  std::uint64_t last = 0 , n = 0 , s = 0 , pushed = 0;
  bool up = true;
  while( auto e = F.pop( i ) ) {
   ++n;
   s += mix( e->item.key );
   if( long( c.seen.fetch_add( 1 ) + 1 ) == limit ) {
    c.popped.fetch_add( n );
    c.sum.fetch_add( s );
    c.pushed.fetch_add( pushed );
    n = s = pushed = 0;
    if( boom )
     throw( std::runtime_error( "a node that throws" ) );
    F.stop();
    }
   up = up && ( e->key >= last );
   last = e->key;
   children( e->item , d , seed , [ & ]( Node v ) {
    F.push( i , e->key + 1 + ( v.key & 63 ) , v );
    ++pushed;
    } );
   }
  c.popped.fetch_add( n );
  c.sum.fetch_add( s );
  c.pushed.fetch_add( pushed );
  if( ! up )
   c.up = false;
  } );
 }

/// the sum of the mixed keys of the nodes of the random tree, on one thread
std::uint64_t treeSum( std::uint32_t d , std::uint64_t seed )
{
 std::vector< Node > stack{ Node{ seed , 0 } };
 std::uint64_t s = 0;
 while( ! stack.empty() ) {
  const Node v = stack.back();
  stack.pop_back();
  s += mix( v.key );
  children( v , d , seed , [ & ]( Node c ) { stack.push_back( c ); } );
  }
 return( s );
 }

}  // end( namespace )

// the best-first search on the stealing frontier on every executor, with
// the idle workers parked and spinning: every node of the tree once, all
// of them pushed by the worker that holds the root, so that the others
// start by stealing from one victim; a search with no root, which ends at
// once; on one worker, the order of the keys never decreases, the exact
// order of a sequential search, with no steal and no sleep
ADS_TEST( "stealing-frontier" )
{
 onEach( []( auto & ex ) {
  const std::size_t p = workersOf( ex );
  for( IdlePolicy idle : { IdlePolicy::PARK , IdlePolicy::SPIN } )
   for( std::uint64_t seed : { 1 , 2 } ) {
    const std::uint32_t d = 14;
    Frontier F( p , seed , {} , {} , idle );
    CHECK( F.idlePolicy() == idle );
    Counts c;
    search( ex , F , d , seed , true , c );
    CHECK( F.terminated() && ! F.stopped() );
    CHECK( c.popped.load() == treeSize( d , seed ) );
    CHECK( c.pushed.load() == c.popped.load() );
    CHECK( c.sum.load() == treeSum( d , seed ) );
    CHECK( ( p > 1 ) || c.up.load() );
    CHECK( F.leftovers( []( Frontier::Entry && ) { } ) == 0 );
    CHECK( ( p > 1 ) || ( ( F.steals() == 0 ) && ( F.parks() == 0 ) ) );
    CHECK( ( idle == IdlePolicy::PARK ) || ( F.parks() == 0 ) );
    }
  Frontier E( p );
  CHECK( E.idlePolicy() == IdlePolicy::PARK );
  Counts c;
  search( ex , E , 5 , 3 , false , c );
  CHECK( E.terminated() && ( c.popped.load() == 0 ) );
  } );
 CHECK_THROWS( Frontier( 0 ) , contract_violation );
 Frontier F( 2 );
 CHECK_THROWS( F.push( 2 , 0 , Node{ 0 , 0 } ) , contract_violation );
 CHECK_THROWS( F.pop( 2 ) , contract_violation );
 }

// the stop of the search by a worker after 1, 50 and 3000 nodes, and an
// exception thrown there, which run() throws again once the others have
// stopped, with the idle workers parked and spinning: every node pushed is
// either popped or handed to leftovers(), once
ADS_TEST( "stealing-frontier-stop" )
{
 onEach( []( auto & ex ) {
  const std::size_t p = workersOf( ex );
  for( IdlePolicy idle : { IdlePolicy::PARK , IdlePolicy::SPIN } )
   for( bool boom : { false , true } )
    for( long limit : { 1L , 50L , 3000L } ) {
     Frontier F( p , 7 + limit , {} , {} , idle );
     Counts c;
     bool threw = false;
     try {
      search( ex , F , 14 , 5 , true , c , limit , boom );
      }
     catch( const std::runtime_error & ) {
      threw = true;
      }
     CHECK( threw == boom );
     CHECK( F.stopped() );
     std::uint64_t left = 0;
     const std::size_t got =
       F.leftovers( [ & ]( Frontier::Entry && ) { ++left; } );
     CHECK( got == left );
     CHECK( c.pushed.load() == c.popped.load() + left );
     CHECK( F.leftovers( []( Frontier::Entry && ) { } ) == 0 );
     }
  } );
 }

// two runs of a frontier, and more, on every executor, under a watchdog:
// two searches to the end, each from its own root; a search stopped after
// 50 nodes, then resumed from its leftovers seeded back, every node once
// over the two runs
ADS_TEST( "stealing-frontier-rerun" )
{
 onEach( []( auto & ex ) {
  const std::size_t p = workersOf( ex );
  within( 60 , [ & ] {
   const std::uint32_t d = 12;
   Frontier F( p , 3 );
   for( std::uint64_t seed : { 1 , 2 } ) {
    Counts c;
    search( ex , F , d , seed , true , c );
    CHECK( F.terminated() && ! F.stopped() );
    CHECK( c.popped.load() == treeSize( d , seed ) );
    CHECK( c.sum.load() == treeSum( d , seed ) );
    }
   Counts c1 , c2;
   search( ex , F , d , 4 , true , c1 , 50 );
   CHECK( F.stopped() );
   std::vector< Frontier::Entry > left;
   F.leftovers(
     [ & ]( Frontier::Entry && e ) { left.push_back( std::move( e ) ); } );
   for( Frontier::Entry & e : left )
    F.seed( e.key , e.item );
   search( ex , F , d , 4 , false , c2 );
   CHECK( F.terminated() && ! F.stopped() );
   CHECK( c1.popped.load() + c2.popped.load() == treeSize( d , 4 ) );
   CHECK( c1.sum.load() + c2.sum.load() == treeSum( d , 4 ) );
   } );
  } );
 }

// the stealing frontier with bounds on every executor, a branch-and-bound
// of the random tree: the key of a child its depth, deepest first with the
// order of the pushes as a tie, its bound its parent's plus 1 to 64; a
// worker that finds the least bound of its queue above a cutoff drops the
// whole queue by drain(), each pair drained with a bound not below it and
// none left: every node pushed is popped or drained, once, and the search
// ends, with the idle workers parked and spinning
ADS_TEST( "stealing-frontier-bound" )
{
 using Key = std::pair< std::int64_t , std::uint64_t >;
 using F = StealingFrontier< Key , Node , std::less< Key > , std::uint64_t >;
 onEach( []( auto & ex ) {
  const std::size_t p = workersOf( ex );
  for( IdlePolicy idle : { IdlePolicy::PARK , IdlePolicy::SPIN } )
   for( std::uint64_t cutoff :
	{ std::uint64_t( 40 ) , std::uint64_t( 400 ) ,
	  ~std::uint64_t( 0 ) } ) {
    F f( p , 11 , {} , {} , idle );
    std::atomic< std::uint64_t > pushed{ 1 } , popped{ 0 } , drained{ 0 } ,
      stamp{ 0 };
    std::atomic< bool > right{ true };
    f.push( 0 , Key( 0 , 0 ) , 0 , Node{ 5 , 0 } );
    f.run( ex , [ & ]( std::size_t i ) {
     while( auto e = f.pop( i ) ) {
      popped.fetch_add( 1 );
      const std::uint64_t b = e->bound;
      children( e->item , 14 , 5 , [ & ]( Node v ) {
       const std::uint64_t s = stamp.fetch_add( 1 );
       f.push( i , Key( -std::int64_t( v.depth ) , ~s ) ,
	       b + 1 + ( v.key & 63 ) ,
	       v );
       pushed.fetch_add( 1 );
       } );
      const auto m = f.minBound( i );
      if( m && ( *m > cutoff ) ) {
       drained.fetch_add( f.drain( i , [ & ]( F::Entry && d ) {
	if( d.bound < *m )  // below the least bound
	 right = false;
        } ) );
       if( f.minBound( i ) || ! f.queue( i ).empty() )
	right = false;  // the drain left a pair
       }
      }
     } );
    CHECK( f.terminated() && right.load() );
    CHECK( pushed.load() == popped.load() + drained.load() );
    CHECK( ( cutoff != ~std::uint64_t( 0 ) ) ||
	   ( popped.load() == treeSize( 14 , 5 ) ) );
    CHECK( f.leftovers( []( F::Entry && ) { } ) == 0 );
    }
  } );
 }

// the band policy on every executor, with widths 0, 8 and 64 and the test
// every 1 and 4 pops: a worker whose least bound exceeds the least of the
// others by more than the width steals while it holds pairs, and every node
// of the tree is still popped once and the search ends; the steals of the
// band are among those counted by steals()
ADS_TEST( "stealing-frontier-band" )
{
 using Key = std::pair< std::int64_t , std::uint64_t >;
 using F = StealingFrontier< Key , Node , std::less< Key > , std::uint64_t >;
 onEach( []( auto & ex ) {
  const std::size_t p = workersOf( ex );
  for( std::uint64_t width :
       { std::uint64_t( 0 ) , std::uint64_t( 8 ) , std::uint64_t( 64 ) } )
   for( std::size_t period : { std::size_t( 1 ) , std::size_t( 4 ) } ) {
    F f( p , 13 );
    f.band( width , period );
    std::atomic< std::uint64_t > pushed{ 1 } , popped{ 0 } , stamp{ 0 };
    f.push( 0 , Key( 0 , 0 ) , 0 , Node{ 5 , 0 } );
    f.run( ex , [ & ]( std::size_t i ) {
     while( auto e = f.pop( i ) ) {
      popped.fetch_add( 1 );
      const std::uint64_t b = e->bound;
      children( e->item , 14 , 5 , [ & ]( Node v ) {
       const std::uint64_t s = stamp.fetch_add( 1 );
       f.push( i , Key( -std::int64_t( v.depth ) , ~s ) ,
	       b + 1 + ( v.key & 63 ) ,
	       v );
       pushed.fetch_add( 1 );
       } );
      }
     } );
    CHECK( f.terminated() && f.bandWidth() == std::optional( width ) );
    CHECK( pushed.load() == popped.load() &&
	   popped.load() == treeSize( 14 , 5 ) );
    CHECK( f.bandSteals() <= f.steals() );
    CHECK( ( p > 1 ) || ( f.bandSteals() == 0 ) );
    CHECK( f.leftovers( []( F::Entry && ) { } ) == 0 );
    }
  } );
 }

namespace
{

/// whether the idle workers of F, all but one of p, went to sleep within
/// 20 s, or within 200 ms if `wait` is false
bool othersAsleep( const Frontier & F , std::size_t p , bool wait )
{
 const auto end = std::chrono::steady_clock::now() +
		  std::chrono::milliseconds( wait ? 20000 : 200 );
 while( ( F.parks() < p - 1 ) && ( std::chrono::steady_clock::now() < end ) )
  std::this_thread::sleep_for( std::chrono::milliseconds( 1 ) );
 return( F.parks() >= p - 1 );
 }

/// a thread that calls F.stop() after 30 s unless told that the run is
/// over, so that a worker that is never woken fails the test instead of
/// hanging it
class Watchdog
{
 public:
 explicit Watchdog( Frontier & F )
     : f_t( [ this , &F ]() {
	const auto end =
	  std::chrono::steady_clock::now() + std::chrono::seconds( 30 );
	while( ! f_over.load() && ( std::chrono::steady_clock::now() < end ) )
	 std::this_thread::sleep_for( std::chrono::milliseconds( 1 ) );
	if( ! f_over.load() )
	 F.stop();
        } ) { }
 ~Watchdog() { over(); }
 void over( void ) {
  f_over = true;
  if( f_t.joinable() )
   f_t.join();
  }

 private:
 std::atomic< bool > f_over{ false };
 std::thread f_t;
 };

}  // end( namespace )

// the idle workers of IdlePolicy::PARK on pools of 2 and 4 threads, and
// those of IdlePolicy::SPIN, which never sleep: (i) the worker that pops
// the root waits until the others have gone to sleep (200 ms when they
// spin) before it pushes the rest of the tree, which is then popped node
// by node once, as on one thread; (ii) a root with no child, which ends
// the search while the others sleep, and wakes them by C = 0; (iii) a
// stop() from a thread that is not a worker, once the root is held, while
// they sleep, which wakes them; a watchdog stops the frontier that would
// hang, and its stop fails the test
ADS_TEST( "stealing-frontier-park" )
{
 for( std::size_t p : { 2 , 4 } ) {
  ThreadPool pool( p );
  for( IdlePolicy idle : { IdlePolicy::PARK , IdlePolicy::SPIN } ) {
   const bool parks = idle == IdlePolicy::PARK;
   {  // (i)
    const std::uint32_t d = 12;
    const std::uint64_t seed = 6;
    Frontier F( p , seed , {} , {} , idle );
    Watchdog dog( F );
    std::atomic< bool > slept{ false };
    std::atomic< std::uint64_t > popped{ 0 } , sum{ 0 };
    F.push( 0 , 0 , Node{ seed , 0 } );
    F.run( pool , [ & ]( std::size_t i ) {
     std::uint64_t n = 0 , s = 0;
     while( auto e = F.pop( i ) ) {
      if( e->item.depth == 0 )  // the root, at the worker 0
       slept = othersAsleep( F , p , parks );
      ++n;
      s += mix( e->item.key );
      children( e->item , d , seed , [ & ]( Node v ) {
       F.push( i , e->key + 1 + ( v.key & 63 ) , v );
       } );
      }
     popped.fetch_add( n );
     sum.fetch_add( s );
     } );
    dog.over();
    CHECK( F.terminated() && ! F.stopped() );
    CHECK( slept.load() == parks );
    CHECK( parks || ( F.parks() == 0 ) );
    CHECK( popped.load() == treeSize( d , seed ) );
    CHECK( sum.load() == treeSum( d , seed ) );
    CHECK( F.leftovers( []( Frontier::Entry && ) { } ) == 0 );
    }
   {  // (ii)
    Frontier F( p , 1 , {} , {} , idle );
    Watchdog dog( F );
    std::atomic< bool > slept{ false };
    std::atomic< std::size_t > out{ 0 };
    F.push( 0 , 0 , Node{ 1 , 0 } );
    F.run( pool , [ & ]( std::size_t i ) {
     while( auto e = F.pop( i ) )
      slept = othersAsleep( F , p , parks );  // and no child
     out.fetch_add( 1 );
     } );
    dog.over();
    CHECK( F.terminated() && ! F.stopped() );
    CHECK( ( slept.load() == parks ) && ( out.load() == p ) );
    }
   {  // (iii)
    Frontier F( p , 1 , {} , {} , idle );
    std::atomic< bool > slept{ false } , held{ false };
    std::atomic< std::size_t > out{ 0 };
    F.push( 0 , 0 , Node{ 1 , 0 } );
    std::thread stopper( [ & ]() {
     while( ! held.load() )  // the root popped, so that none is left
      std::this_thread::sleep_for( std::chrono::milliseconds( 1 ) );
     slept = othersAsleep( F , p , parks );
     F.stop();
     } );
    F.run( pool , [ & ]( std::size_t i ) {
     while( auto e = F.pop( i ) ) {
      held = true;
      const auto end =  // the root held until the stop
	std::chrono::steady_clock::now() + std::chrono::seconds( 30 );
      while( ! F.stopped() && ( std::chrono::steady_clock::now() < end ) )
       std::this_thread::sleep_for( std::chrono::milliseconds( 1 ) );
      }
     out.fetch_add( 1 );
     } );
    stopper.join();
    CHECK( F.stopped() && ! F.terminated() );
    CHECK( ( slept.load() == parks ) && ( out.load() == p ) );
    CHECK( F.leftovers( []( Frontier::Entry && ) { } ) == 0 );
    }
   }
  }
 }

/*--------------------------------------------------------------------------*/
/*-------------------------------- MAIN ------------------------------------*/
/*--------------------------------------------------------------------------*/

int main( int argc , char ** argv )
{
 return( ADS::test::main( argc , argv ) );
 }

// pending() and retained() on the mesh of capacity 2, as the pushes, the
// flushes and the polls change them: the messages in the outboxes, and an
// outbox that a refused push left; flushAt() with a batch larger and then
// smaller than that of the mailbox, each message received once, and the
// end detected
ADS_TEST( "mailbox-retained" )
{
 Mailbox< std::uint64_t > mb( 2 , 4 , std::size_t( 2 ) );
 std::uint64_t got = 0;
 auto take = [ & ]( std::uint64_t && ) { ++got; };
 CHECK( ( mb.pending( 0 ) == 0 ) && ! mb.retained( 0 ) );
 for( std::uint64_t k = 0 ; k < 3 ; ++k )
  mb.send( 0 , 1 , k );
 CHECK( ( mb.pending( 0 ) == 3 ) && ! mb.retained( 0 ) );
 mb.send( 0 , 1 , 3 );  // a push of 4, of which the channel takes 2
 CHECK( ( mb.sent( 0 ) == 2 ) && ( mb.pending( 0 ) == 2 ) );
 CHECK( mb.retained( 0 ) && ! mb.retained( 1 ) );
 CHECK( ! mb.flush( 0 ) && mb.retained( 0 ) );  // the channel is full
 CHECK( mb.poll( 1 , take ) == 2 );
 CHECK( mb.flush( 0 ) && ( mb.pending( 0 ) == 0 ) && ! mb.retained( 0 ) );
 CHECK( mb.poll( 1 , take ) == 2 );
 mb.flushAt( 0 , 1 , 8 );  // a batch of 8 from now on
 for( std::uint64_t k = 10 ; k < 17 ; ++k )
  mb.send( 0 , 1 , k );
 CHECK( ( mb.pending( 0 ) == 7 ) && ( mb.sent( 0 ) == 4 ) );
 CHECK( ! mb.retained( 0 ) );
 mb.send( 0 , 1 , 17 );  // the eighth: a push of which 2 are taken
 CHECK( ( mb.sent( 0 ) == 6 ) && ( mb.pending( 0 ) == 6 ) &&
	mb.retained( 0 ) );
 mb.flushAt( 0 , 1 , 1 );  // the next push one message later
 CHECK( mb.pending( 0 ) == 6 );
 mb.send( 0 , 1 , 18 );  // a push refused whole
 CHECK( ( mb.sent( 0 ) == 6 ) && ( mb.pending( 0 ) == 7 ) &&
	mb.retained( 0 ) );
 int rounds = 0;
 while( ! mb.flush( 0 ) ) {
  CHECK( mb.poll( 1 , take ) == 2 );
  ++rounds;
  }
 CHECK( ( rounds == 4 ) && ( mb.sent( 0 ) == 13 ) );
 CHECK( ( mb.pending( 0 ) == 0 ) && ! mb.retained( 0 ) );
 CHECK( mb.poll( 1 , take ) == 1 );
 CHECK( ! mb.quiescent( 0 ) );  // passive, the worker 1 still active
 CHECK( mb.quiescent( 1 ) && mb.quiescent( 0 ) && mb.terminated() );
 CHECK( ( got == 13 ) && ( mb.received( 1 ) == 13 ) );
 CHECK_THROWS( ( void )mb.pending( 2 ) , contract_violation );
 CHECK_THROWS( ( void )mb.retained( 2 ) , contract_violation );
 CHECK_THROWS( mb.flushAt( 0 , 1 , 0 ) , contract_violation );
 CHECK_THROWS( mb.flushAt( 0 , 2 , 1 ) , contract_violation );
 }

// pop( i , choose ) on every executor, the victim the worker of least
// lastBound() or one at random when no worker publishes a bound: every
// node of the random tree once, and the end; lastBound() of a worker that
// has taken no pair, and of one whose queue is empty
ADS_TEST( "stealing-frontier-choose" )
{
 onEach( []( auto & ex ) {
  const std::size_t p = workersOf( ex );
  for( IdlePolicy idle : { IdlePolicy::PARK , IdlePolicy::SPIN } )
   for( std::uint64_t seed : { 3 , 4 } ) {
    const std::uint32_t d = 12;
    Frontier F( p , seed , {} , {} , idle );
    CHECK( ! F.lastBound( 0 ) );
    F.push( 0 , 0 , Node{ seed , 0 } );
    std::atomic< std::uint64_t > popped{ 0 } , sum{ 0 };
    F.run( ex , [ & ]( std::size_t i ) {
     const auto choose = [ & ]( std::size_t me ) {
      std::size_t best = F.workers();  // one at random if none
      std::optional< std::uint64_t > b;
      for( std::size_t v = 0 ; v < F.workers() ; ++v )
       if( v != me )
	if( const auto x = F.lastBound( v ); x && ( ! b || ( *x < *b ) ) ) {
	 b = x;
	 best = v;
	 }
      return( best );
      };
     std::uint64_t n = 0 , s = 0;
     while( auto e = F.pop( i , choose ) ) {
      ++n;
      s += mix( e->item.key );
      children( e->item , d , seed , [ & ]( Node v ) {
       F.push( i , e->key + 1 + ( v.key & 63 ) , v );
       } );
      }
     popped.fetch_add( n );
     sum.fetch_add( s );
     } );
    CHECK( F.terminated() && ! F.stopped() );
    CHECK( popped.load() == treeSize( d , seed ) );
    CHECK( sum.load() == treeSum( d , seed ) );
    for( std::size_t v = 0 ; v < p ; ++v )
     CHECK( ! F.lastBound( v ) );  // every queue empty
    }
  } );
 Frontier F( 2 );
 CHECK_THROWS( ( void )F.lastBound( 2 ) , contract_violation );
 CHECK_THROWS( F.pop( 2 , []( std::size_t ) { return( 0 ); } ) ,
	       contract_violation );
 }

// peekBound() of a frontier with bounds: on one thread, the least bound
// of the pairs held after each push, pop and drain, nothing when the queue
// is empty; on every executor, a search whose workers read their own
// peekBound() and those of the others with no lock: their own never above
// their minBound() after each of their operations (equal unless a thief
// claimed their offer), and nothing for every worker at the end
ADS_TEST( "stealing-frontier-peek" )
{
 using Key = std::pair< std::int64_t , std::uint64_t >;
 using F = StealingFrontier< Key , Node , std::less< Key > , std::uint64_t >;
 static_assert( F::peekable && ! Frontier::peekable );
 {
  F f( 2 );
  CHECK( ! f.peekBound( 0 ) && ! f.peekBound( 1 ) );
  f.push( 0 , Key( 3 , 0 ) , 30 , Node{ 1 , 0 } );
  CHECK( f.peekBound( 0 ) && ( *f.peekBound( 0 ) == 30 ) );
  f.push( 0 , Key( 1 , 1 ) , 50 , Node{ 2 , 0 } );
  f.push( 0 , Key( 2 , 2 ) , 10 , Node{ 3 , 0 } );
  CHECK( *f.peekBound( 0 ) == 10 );
  const auto e = f.pop( 0 );  // the key 1, of bound 50
  CHECK( e && ( e->bound == 50 ) && ( *f.peekBound( 0 ) == 10 ) );
  const auto g = f.pop( 0 );  // the key 2, of bound 10
  CHECK( g && ( g->bound == 10 ) && ( *f.peekBound( 0 ) == 30 ) );
  CHECK( f.peekBound( 0 ) == f.minBound( 0 ) );
  CHECK( f.drain( 0 , []( F::Entry && ) { } ) == 1 );
  CHECK( ! f.peekBound( 0 ) && ! f.peekBound( 1 ) );
  CHECK_THROWS( ( void )f.peekBound( 2 ) , contract_violation );
  }
 onEach( []( auto & ex ) {
  const std::size_t p = workersOf( ex );
  F f( p , 13 );
  std::atomic< bool > right{ true };
  std::atomic< std::uint64_t > stamp{ 0 } , popped{ 0 };
  f.push( 0 , Key( 0 , 0 ) , 0 , Node{ 7 , 0 } );
  f.run( ex , [ & ]( std::size_t i ) {
   while( auto e = f.pop( i ) ) {
    popped.fetch_add( 1 );
    const auto mine = f.peekBound( i ) , m = f.minBound( i );
    if( m && ( ! mine || ( *mine > *m ) ) )
     right = false;  // above the least bound held
    if( ! m && mine && ! f.queue( i ).empty() )
     right = false;
    for( std::size_t v = 0 ; v < p ; ++v )
     ( void )f.peekBound( v );  // the reads of the thieves
    const std::uint64_t b = e->bound;
    children( e->item , 12 , 7 , [ & ]( Node v ) {
     const std::uint64_t s = stamp.fetch_add( 1 );
     f.push( i , Key( -std::int64_t( v.depth ) , ~s ) ,
	     b + 1 + ( v.key & 63 ) ,
	     v );
     } );
    }
   } );
  CHECK( f.terminated() && right.load() );
  CHECK( popped.load() == treeSize( 12 , 7 ) );
  for( std::size_t v = 0 ; v < p ; ++v )
   CHECK( ! f.peekBound( v ) );
  } );
 }

namespace
{

/// a bound of 16 bytes, a fraction of two integers of 64 bits, by its
/// two fields (a type that `std::atomic` locks on most targets)
struct Wide64
{
 std::int64_t a;  ///< the first field
 std::int64_t b;  ///< the second field
 bool operator==( const Wide64 & ) const = default;
 bool operator<( const Wide64 & o ) const {
  return( ( a < o.a ) || ( ( a == o.a ) && ( b < o.b ) ) );
  }
 };

/// a bound of 16 bytes, two doubles, by its two fields
struct WideDbl
{
 double a;  ///< the first field
 double b;  ///< the second field
 bool operator==( const WideDbl & ) const = default;
 bool operator<( const WideDbl & o ) const {
  return( ( a < o.a ) || ( ( a == o.a ) && ( b < o.b ) ) );
  }
 };

/// the bound of the number k whose two fields are tied, \f$ ( k , -k ) \f$
template< class B >
B tied( std::int64_t k )
{
 using A = decltype( B::a );
 return( B{ A( k ) , A( -k ) } );
 }

/// whether the two fields of x are tied, i.e., x is no mix of two bounds
template< class B >
bool untorn( const B & x )
{
 return( x.b == -x.a );
 }

/// a frontier of bounds of the type B, on one thread: peekBound() equal to
/// minBound() after each push, pop and drain, lastBound() the bound of the
/// pair taken by pop( i , choose ), every value exact
template< class B >
void wideOneThread( void )
{
 using F = StealingFrontier< std::uint64_t , std::uint64_t ,
			     std::less< std::uint64_t > , B >;
 static_assert( F::peekable );
 F f( 2 );
 CHECK( ! f.peekBound( 0 ) && ! f.lastBound( 0 ) );
 bool right = true;
 for( std::int64_t k = 0 ; k < 64 ; ++k ) {
  f.push( 0 , std::uint64_t( k % 7 ) , tied< B >( 100 - k ) ,
	  std::uint64_t( k ) );
  right = right && ( f.peekBound( 0 ) == tied< B >( 100 - k ) ) &&
	  ( f.peekBound( 0 ) == f.minBound( 0 ) );
  }
 const auto self = []( std::size_t i ) { return( i ); };
 for( int r = 0 ; r < 32 ; ++r ) {
  const auto e = f.pop( 0 , self );
  right =
    right && e && ( e->bound == tied< B >( 100 - std::int64_t( e->item ) ) );
  right = right && ( f.peekBound( 0 ) == f.minBound( 0 ) );
  if( e && ( f.queue( 0 ).size() > 1 ) )  // the hint is there
   right = right && ( f.lastBound( 0 ) == e->bound );
  }
 CHECK( right );
 CHECK( f.drain( 0 , []( typename F::Entry && ) { } ) == 32 );
 CHECK( ! f.peekBound( 0 ) && ! f.peekBound( 1 ) );
 }

/// a value of the type B published by one thread, which stores the bounds
/// \f$ ( k , -k ) \f$ for increasing k, while 3 threads load it: no load
/// gives a mix of two stores, and the values that a thread loads never
/// decrease; then the same through peekBound() and lastBound() of a
/// frontier whose owner pushes and pops bounds of that form
template< class B >
void wideThreads( void )
{
 const std::int64_t n = test::scaled< std::int64_t >( 200000 , 20000 );
 {
  detail::PublishedValue< B > v;
  CHECK( v.load( std::memory_order_acquire ) == tied< B >( 0 ) );
  std::atomic< bool > done{ false } , right{ true };
  std::vector< std::thread > T;
  for( int t = 0 ; t < 3 ; ++t )
   T.emplace_back( [ & ] {
    std::int64_t last = 0;
    while( ! done.load( std::memory_order_acquire ) ) {
     const B x = v.load( std::memory_order_acquire );
     if( ! untorn( x ) || ( std::int64_t( x.a ) < last ) )
      right = false;
     last = std::int64_t( x.a );
     }
    } );
  for( std::int64_t k = 1 ; k <= n ; ++k )
   v.store( tied< B >( k ) , std::memory_order_release );
  done.store( true , std::memory_order_release );
  for( auto & t : T )
   t.join();
  CHECK( right.load() );
  CHECK( v.load( std::memory_order_relaxed ) == tied< B >( n ) );
  }
 using F = StealingFrontier< std::uint64_t , std::uint64_t ,
			     std::less< std::uint64_t > , B >;
 F f( 2 );
 std::atomic< bool > done{ false } , right{ true };
 std::vector< std::thread > T;
 for( int t = 0 ; t < 3 ; ++t )
  T.emplace_back( [ & ] {
   while( ! done.load( std::memory_order_acquire ) ) {
    const auto x = f.peekBound( 0 ) , y = f.lastBound( 0 );
    if( ( x && ! untorn( *x ) ) || ( y && ! untorn( *y ) ) )
     right = false;
    }
   } );
 // the owner alone, worker 0, which pops only while its queue holds pairs
 const auto self = []( std::size_t i ) { return( i ); };
 std::size_t held = 0;
 for( std::int64_t k = 1 ; k <= n / 4 ; ++k ) {
  f.push( 0 , std::uint64_t( k ) , tied< B >( n - k ) , 0 );
  f.push( 0 , std::uint64_t( k ) , tied< B >( k ) , 0 );
  held += 2;
  if( f.pop( 0 , self ) )
   --held;
  }
 for( ; held > 0 ; --held )
  CHECK( f.pop( 0 , self ) );
 done.store( true , std::memory_order_release );
 for( auto & t : T )
  t.join();
 CHECK( right.load() );
 }

}  // end( namespace )

// bounds of 16 bytes, which std::atomic locks on most targets: a program
// that uses peekBound() and lastBound() links with no libatomic, the
// values on one thread are exact, and the loads of other threads never
// see a bound torn between two stores, under the sanitizer of threads in
// the job of the threads; a bound that std::atomic does not lock (8 bytes
// on targets of 64 bits) keeps a plain std::atomic
ADS_TEST( "stealing-frontier-wide-bound" )
{
 static_assert( detail::PublishedValue< std::uint32_t >::plain &&
		( sizeof( detail::PublishedValue< std::uint32_t > ) ==
		  sizeof( std::atomic< std::uint32_t > ) ) );
 static_assert( ! std::atomic< double >::is_always_lock_free ||
		( detail::PublishedValue< double >::plain &&
		  ( sizeof( detail::PublishedValue< double > ) ==
		    sizeof( std::atomic< double > ) ) ) );
 static_assert( ! std::atomic< std::uint64_t >::is_always_lock_free ||
		detail::PublishedValue< std::uint64_t >::plain );
 static_assert( detail::PublishedValue< Wide64 >::plain ==
		std::atomic< Wide64 >::is_always_lock_free );
 static_assert( detail::PublishedValue< WideDbl >::plain ==
		std::atomic< WideDbl >::is_always_lock_free );
 wideOneThread< Wide64 >();
 wideOneThread< WideDbl >();
 wideThreads< Wide64 >();
 wideThreads< WideDbl >();
 }

// flushAt() with a batch larger than the messages sent: pending() counts
// the messages that the outbox holds, which no push has refused (retained()
// false), quiescent() pushes them before the worker becomes passive, and
// none is lost; the batch stays across rearm(), and leftovers() after a
// stop hands the messages held to its function
ADS_TEST( "mailbox-flush-at-held" )
{
 Mailbox< std::uint64_t > mb( 2 , 4 );
 std::uint64_t got = 0;
 auto take = [ & ]( std::uint64_t && ) { ++got; };
 mb.flushAt( 0 , 1 , 100 );
 for( std::uint64_t k = 0 ; k < 5 ; ++k )
  mb.send( 0 , 1 , k );
 CHECK( ( mb.pending( 0 ) == 5 ) && ! mb.retained( 0 ) &&
	( mb.sent( 0 ) == 0 ) );
 CHECK( ! mb.quiescent( 1 ) );  // the worker 0 still active
 CHECK( ! mb.quiescent( 0 ) );  // it pushes the 5 held, the end not yet
 CHECK( ( mb.pending( 0 ) == 0 ) && ( mb.sent( 0 ) == 5 ) );
 CHECK( mb.poll( 1 , take ) == 5 );
 CHECK( mb.quiescent( 1 ) && mb.quiescent( 0 ) && mb.terminated() );
 mb.rearm();
 for( std::uint64_t k = 0 ; k < 5 ; ++k )  // the batch of 100 kept
  mb.send( 0 , 1 , k );
 CHECK( ( mb.pending( 0 ) == 5 ) && ( mb.sent( 0 ) == 5 ) );
 mb.stop();
 CHECK( mb.leftovers( take ) == 5 );
 CHECK( ( got == 10 ) && ( mb.pending( 0 ) == 0 ) );
 }

namespace
{

/// a value of an incumbent that is not trivially copyable, as the
/// rationals of an exact arithmetic: a number held in a vector
struct Boxed
{
 std::vector< std::int64_t > v;  ///< the number, in v[ 0 ]
 bool operator<( const Boxed & o ) const { return( v[ 0 ] < o.v[ 0 ] ); }
 };

/// the value of the kind of V for the number k: k itself, its tied pair,
/// or k in a box
template< class V >
V valueOf( std::int64_t k )
{
 if constexpr( std::is_same_v< V , Boxed > )
  return( Boxed{ { k } } );
 else if constexpr( std::is_arithmetic_v< V > )
  return( V( k ) );
 else
  return( tied< V >( k ) );
 }

/// the number of the value x [see `valueOf()`]
template< class V >
std::int64_t numberOf( const V & x )
{
 if constexpr( std::is_same_v< V , Boxed > )
  return( x.v[ 0 ] );
 else if constexpr( std::is_arithmetic_v< V > )
  return( std::int64_t( x ) );
 else
  return( std::int64_t( x.a ) );
 }

/// whether x is a value of `valueOf()`, i.e., not torn between two stores
template< class V >
bool whole( const V & x )
{
 if constexpr( std::is_same_v< V , Boxed > )
  return( x.v.size() == 1 );
 else if constexpr( std::is_arithmetic_v< V > )
  return( true );
 else
  return( untorn( x ) );
 }

/// an incumbent of values V, minimized, on one thread: the offers that
/// improve and those that do not, the payload of the best value, locked(),
/// reset(); then many workers on every executor, each offering its own
/// random numbers with a payload that lists the values that its function
/// sees, and reading the value between two offers: the reads of each worker
/// never worse than the one before and never torn, the final value the
/// least number offered, and the function called once for each offer that
/// returned true and for no other, in the decreasing order of the values
template< class V >
void incumbentOf( void )
{
 using I = Incumbent< V , std::vector< std::int64_t > >;
 I inc( valueOf< V >( 1000 ) );
 auto mark = [ & ]( std::int64_t k ) {
  return( [ k ]( std::vector< std::int64_t > & p ) { p.assign( 2 , k ); } );
  };
 CHECK( inc.payload().empty() && ( numberOf( inc.value() ) == 1000 ) );
 CHECK( inc.offer( valueOf< V >( 50 ) , mark( 50 ) ) );
 CHECK( ! inc.offer( valueOf< V >( 50 ) , mark( -1 ) ) );  // no better
 CHECK( ! inc.offer( valueOf< V >( 70 ) , mark( -1 ) ) );
 CHECK( inc.offer( valueOf< V >( -3 ) , mark( -3 ) ) );
 CHECK( numberOf( inc.value() ) == -3 );
 CHECK( inc.payload() == std::vector< std::int64_t >( 2 , -3 ) );
 CHECK( inc.locked( []( std::vector< std::int64_t > & p ) {
  return( p.size() );
  } ) == 2 );
 inc.reset( valueOf< V >( 1000 ) );
 CHECK( ( numberOf( inc.value() ) == 1000 ) && ( inc.payload().size() == 2 ) );
 CHECK( inc.offer( valueOf< V >( 999 ) , mark( 999 ) ) &&
	( inc.payload().front() == 999 ) );
 onEach( []( auto & ex ) {
  const std::size_t p = workersOf( ex );
  for( std::uint64_t seed : { 1 , 2 , 3 } ) {
   I shared( valueOf< V >( std::int64_t( 1 ) << 40 ) );
   std::vector< std::int64_t > least( p , std::int64_t( 1 ) << 40 );
   std::vector< std::vector< std::int64_t > > stored( p );
   std::atomic< bool > right{ true };
   ex.run( p , [ & ]( std::size_t w ) {
    std::mt19937_64 g( seed * 1000 + w );
    std::int64_t last = std::int64_t( 1 ) << 40 , mine = last;
    for( int j = 0 ; j < 2000 ; ++j ) {
     // numbers that mostly fall, so that many offers improve
     const std::int64_t k =
       std::int64_t( g() % ( 1u << 20 ) ) + ( 2000 - j ) * 1000;
     mine = std::min( mine , k );
     // the payload, the list of the values that f sees
     if( shared.offer(
	   valueOf< V >( k ) ,
	   [ k ]( std::vector< std::int64_t > & q ) { q.push_back( k ); } ) )
      stored[ w ].push_back( k );
     const V x = shared.value();
     if( ! whole( x ) || ( numberOf( x ) > last ) || ( numberOf( x ) > k ) )
      right = false;  // torn, worse than read before, or than offered
     last = numberOf( x );
     }
    least[ w ] = mine;
    } );
   const std::int64_t m = *std::min_element( least.begin() , least.end() );
   CHECK( right.load() && ( numberOf( shared.value() ) == m ) );
   // f saw each value stored once, in decreasing order, and only those of
   // the offers that returned true
   const std::vector< std::int64_t > & seen = shared.payload();
   std::vector< std::int64_t > all;
   for( const auto & v : stored )
    all.insert( all.end() , v.begin() , v.end() );
   std::sort( all.begin() , all.end() , std::greater<>() );
   CHECK( ! seen.empty() && ( seen.back() == m ) && ( seen == all ) );
   CHECK( std::adjacent_find( seen.begin() , seen.end() ,
			      std::less_equal<>() ) == seen.end() );
   }
  } );
 }

}  // end( namespace )

// the incumbent of each kind: a value of 8 bytes in an atomic free of
// locks, a value of 16 bytes in the seqlock written under the lock, and a
// value in a vector under the lock; the value on a line of its own and the
// payload on the next one; a maximization by std::greater with no payload;
// many workers offering on every executor, under the sanitizer of threads
// in the job of the threads
ADS_TEST( "incumbent" )
{
 using A = Incumbent< std::int64_t , std::vector< std::int64_t > >;
 static_assert( A::kind == incumbent_kind::atomic );
 static_assert( ( alignof( A ) == A::kLine ) &&
		( sizeof( A ) >= 2 * A::kLine ) );
 static_assert( ! std::atomic< Wide64 >::is_always_lock_free ==
		( Incumbent< Wide64 >::kind == incumbent_kind::seqlock ) );
 static_assert( Incumbent< Boxed >::kind == incumbent_kind::locked );
 static_assert( ! Incumbent< std::int64_t >::carries && A::carries );
 Incumbent< double , void , std::greater< double > > best( 0.0 );
 CHECK( best.offer( 2.5 ) && ! best.offer( 1.0 ) && best.offer( 4.0 ) );
 CHECK( ( best.value() == 4.0 ) && best.better( 5.0 , 4.0 ) );
 incumbentOf< std::int64_t >();
 incumbentOf< Wide64 >();
 incumbentOf< WideDbl >();
 incumbentOf< Boxed >();
 }

namespace
{

/// the search of the random tree of depth d on the pool P, by the p
/// workers of ex, written once for every `WorkPool`: the root seeded by
/// `seed()`, before the run or, if `outside`, by another thread during it,
/// the key of a child its parent's plus 1 to 64, its bound (if the pool has
/// bounds) that key, the children of a node pushed by one `pushAll()` or
/// one by one; a
/// worker that pops nothing ends when the scheme counts no pair pending,
/// the termination of the shared queues, which on a `StealingFrontier`
/// holds whenever its pop returns nothing; the nodes popped, counted, and
/// the sum of their mixed keys
template< BatchWorkPool P , class E >
void poolSearch( E & ex , P & pool , std::uint32_t d , std::uint64_t seed ,
		 std::uint64_t & popped , std::uint64_t & sum ,
		 bool outside = false )
{
 const std::size_t p = pool.workers();
 auto entry = [ & ]( std::uint64_t k , Node v ) {
  if constexpr( P::bounded )
   return( typename P::Entry{ k , k , v } );
  else
   return( typename P::Entry{ k , v } );
  };
 auto put = [ & ]( std::size_t w , std::uint64_t k , Node v ) {
  if constexpr( P::bounded )
   pool.push( w , k , k , v );
  else
   pool.push( w , k , v );
  };
 auto root = [ & ]( void ) {
  if constexpr( P::bounded )
   pool.seed( 0 , 0 , Node{ seed , 0 } );
  else
   pool.seed( 0 , Node{ seed , 0 } );
  };
 std::atomic< std::int64_t > pending{ 1 };  // the root
 std::atomic< std::uint64_t > n{ 0 } , s{ 0 };
 std::thread seeder;
 if( outside )  // seeded during the run, by a thread that is no worker
  seeder = std::thread( [ & ] {
   std::this_thread::sleep_for( std::chrono::milliseconds( 1 ) );
   root();
   } );
 else
  root();
 ex.run( p , [ & ]( std::size_t w ) {
  std::vector< typename P::Entry > batch;
  std::uint64_t mn = 0 , ms = 0;
  for( ; ; ) {
   std::optional< typename P::Entry > e = pool.pop( w );
   if( ! e ) {
    if( pending.load() == 0 )
     break;
    std::this_thread::yield();
    continue;
    }
   ++mn;
   ms += mix( e->item.key );
   // the children of the nodes of even depth pushed by one pushAll(),
   // those of odd depth one by one
   batch.clear();
   children( e->item , d , seed , [ & ]( Node v ) {
    pending.fetch_add( 1 );
    if( e->item.depth % 2 == 0 )
     batch.push_back( entry( e->key + 1 + ( v.key & 63 ) , v ) );
    else
     put( w , e->key + 1 + ( v.key & 63 ) , v );
    } );
   pool.pushAll( w , batch.begin() , batch.end() );
   pending.fetch_sub( 1 );
   }
  n.fetch_add( mn );
  s.fetch_add( ms );
  } );
 if( seeder.joinable() )
  seeder.join();
 popped = n.load();
 sum = s.load();
 }

/// the work pool P on one worker: the least bound after the pushes, the
/// size, the drain of what the worker 0 may pop, empty after it, the
/// leftovers of the pairs pushed again
template< WorkPool P >
void poolOneWorker( P & pool )
{
 auto put = [ & ]( std::uint64_t k ) {
  if constexpr( P::bounded )
   pool.push( 0 , k , k , Node{ k , 0 } );
  else
   pool.push( 0 , k , Node{ k , 0 } );
  };
 CHECK( ! pool.minBound( 0 ) && pool.empty( 0 ) && ( pool.size( 0 ) == 0 ) );
 for( std::uint64_t k : { 9 , 4 , 7 , 4 , 12 } )
  put( k );
 CHECK( ( pool.minBound( 0 ) == std::uint64_t( 4 ) ) && ! pool.empty( 0 ) &&
	( pool.size( 0 ) == 5 ) );
 const std::optional< typename P::Entry > e = pool.pop( 0 );
 CHECK( e && ( e->key == 4 ) && ( e->item.key == 4 ) );
 std::uint64_t s = 0;
 CHECK( pool.drain( 0 , [ & ]( typename P::Entry && x ) { s += x.key; } ) ==
	4 );
 CHECK( ( s == 32 ) && pool.empty( 0 ) && ! pool.minBound( 0 ) );
 put( 3 );
 put( 1 );
 s = 0;
 CHECK( pool.leftovers( [ & ]( typename P::Entry && x ) { s += x.key; } ) ==
	2 );
 CHECK( ( s == 4 ) && ( pool.size( 0 ) == 0 ) );
 }

}  // end( namespace )

// the pools of a parallel best-first search through the concept WorkPool:
// the stealing frontier with and without bounds, and the MultiQueue and
// the lock-free priority queue shared through SharedWorkPool, which model
// it and push batches (and only the frontier the capability of the pop
// that chooses); the same search of a random tree on each of them and on
// every executor, the root seeded and the children pushed in batches or
// one by one, every node popped once; the shared queues seeded during the
// run by a thread that is not a worker; and the same operations on one
// worker
ADS_TEST( "work-pool" )
{
 using K = std::uint64_t;
 using SF = StealingFrontier< K , Node >;
 using SFB = StealingFrontier< K , Node , std::less< K > , K >;
 using MQ = MultiQueue< K , Node >;
 using LF = LockFreePriorityQueue< K , Node >;
 static_assert( WorkPool< SF > && WorkPool< SFB > &&
		WorkPool< SharedWorkPool< MQ > > &&
		WorkPool< SharedWorkPool< LF > > );
 static_assert( ChoosingWorkPool< SF > && ChoosingWorkPool< SFB > &&
		! ChoosingWorkPool< SharedWorkPool< MQ > > &&
		! ChoosingWorkPool< SharedWorkPool< LF > > );
 static_assert( BatchWorkPool< SF > && BatchWorkPool< SFB > &&
		BatchWorkPool< SharedWorkPool< MQ > > &&
		BatchWorkPool< SharedWorkPool< LF > > );
 static_assert( ! WorkPool< MQ > && ! WorkPool< LF > );
 const std::uint32_t d = 12;
 const std::uint64_t seed = 4;
 const std::uint64_t size = treeSize( d , seed ) , sum = treeSum( d , seed );
 onEach( [ & ]( auto & ex ) {
  const std::size_t p = workersOf( ex );
  std::uint64_t n = 0 , s = 0;
  auto check = [ & ]( auto & pool ) {
   n = s = 0;
   poolSearch( ex , pool , d , seed , n , s );
   CHECK( ( n == size ) && ( s == sum ) );
   CHECK( pool.leftovers( []( auto && ) { } ) == 0 );
   };
  SF a( p , 3 );
  check( a );
  SFB b( p , 5 );
  check( b );
  MQ mq( 2 * p );
  SharedWorkPool< MQ > c( mq , p );
  check( c );
  LF lf;
  SharedWorkPool< LF > l( lf , p );
  check( l );
  // the shared queues seeded by a thread that is not a worker, while the
  // workers wait for the root
  for( int j = 0 ; j < 2 ; ++j ) {
   MQ mq2( 2 * p );
   SharedWorkPool< MQ > c2( mq2 , p );
   LF lf2;
   SharedWorkPool< LF > l2( lf2 , p );
   n = s = 0;
   poolSearch( ex , c2 , d , seed , n , s , true );
   CHECK( ( n == size ) && ( s == sum ) && ( c2.size( 0 ) == 0 ) );
   n = s = 0;
   poolSearch( ex , l2 , d , seed , n , s , true );
   CHECK( ( n == size ) && ( s == sum ) && ( l2.size( 0 ) == 0 ) );
   }
  } );
 SF a( 1 );
 poolOneWorker( a );
 SFB b( 1 );
 poolOneWorker( b );
 MQ mq( 1 );
 SharedWorkPool< MQ > c( mq , 1 );
 poolOneWorker( c );
 LF lf;
 SharedWorkPool< LF > l( lf , 1 );
 poolOneWorker( l );
 CHECK_THROWS( SharedWorkPool< MQ >( mq , 0 ) , contract_violation );
 CHECK_THROWS( c.pop( 1 ) , contract_violation );
 CHECK_THROWS( c.push( 2 , 0 , Node{ 0 , 0 } ) , contract_violation );
 c.push( 1 , 5 , Node{ 5 , 0 } );  // the handle of seed()
 CHECK( ( c.size( 0 ) == 1 ) && ( c.pop( 0 )->key == 5 ) );
 }

// SharedWorkPool owning its MultiQueue, the handle of seed() taken first:
// with one worker the draws are those of a queue of the same seed whose
// caller took the first handle and the worker the second one, pop by pop;
// the default order is the one of the workers first, and the pool that
// refers to its queue does not own it
ADS_TEST( "work-pool-owning" )
{
 using K = std::uint64_t;
 using MQ = MultiQueue< K , Node >;
 std::mt19937_64 g( 61 );
 std::vector< K > keys( 3000 );
 for( K & k : keys )
  k = g() % 100000;
 auto draws = [ & ]( auto && seedPush , auto && pop ) {
  std::vector< K > r;
  for( std::size_t i = 0 ; i < keys.size() ; ++i ) {
   seedPush( keys[ i ] );
   if( i % 3 == 2 )
    r.push_back( pop() );
   }
  for( std::size_t i = keys.size() / 3 ; i < keys.size() ; ++i )
   r.push_back( pop() );
  return( r );
  };
 MQ q( 4 , 1 , 7 );
 auto out = q.handle();  // the caller first
 auto w = q.handle();
 const std::vector< K > ref =
   draws( [ & ]( K k ) { out.push( k , Node{ k , 0 } ); } ,
	  [ & ]( void ) { return( w.tryPop()->key ); } );
 SharedWorkPool< MQ > a( std::in_place , 1 , HandleOrder::SEED_FIRST , 4 , 1 ,
			 7 );
 CHECK( a.owns() && ( a.queue().queues() == 4 ) );
 const std::vector< K > got =
   draws( [ & ]( K k ) { a.seed( k , Node{ k , 0 } ); } ,
	  [ & ]( void ) { return( a.pop( 0 )->key ); } );
 CHECK( got == ref );
 CHECK( a.empty( 0 ) && ( a.size( 0 ) == 0 ) );
 // the workers first: the worker gets the first handle
 MQ q2( 4 , 1 , 7 );
 auto w2 = q2.handle();
 auto out2 = q2.handle();
 const std::vector< K > ref2 =
   draws( [ & ]( K k ) { out2.push( k , Node{ k , 0 } ); } ,
	  [ & ]( void ) { return( w2.tryPop()->key ); } );
 MQ q3( 4 , 1 , 7 );
 SharedWorkPool< MQ > b( q3 , 1 );
 CHECK( ! b.owns() );
 const std::vector< K > got2 =
   draws( [ & ]( K k ) { b.seed( k , Node{ k , 0 } ); } ,
	  [ & ]( void ) { return( b.pop( 0 )->key ); } );
 CHECK( got2 == ref2 );
 SharedWorkPool< MQ > c( std::in_place , 3 , HandleOrder::WORKERS_FIRST , 6 );
 for( K k = 0 ; k < 100 ; ++k )
  c.push( k % 3 , k , Node{ k , 0 } );
 CHECK( c.leftovers( []( auto && ) { } ) == 100 );
 CHECK_THROWS(
   SharedWorkPool< MQ >( std::in_place , 0 , HandleOrder::SEED_FIRST , 2 ) ,
   contract_violation );
 }

// atomicMin and atomicMax on std::atomic and std::atomic_ref, with the
// order by default and one given; whether they stored; 8 threads that
// offer values at random end with the least and the greatest of all, and
// the stores that succeeded strictly improve the value each time
ADS_TEST( "atomic-min-max" )
{
 std::atomic< long > a( 10 );
 CHECK( ! atomicMin( a , 10 ) && ! atomicMin( a , 11 ) && ( a == 10 ) );
 CHECK( atomicMin( a , 3 ) && ( a == 3 ) );
 CHECK( atomicMax( a , 7 , std::memory_order_acq_rel ) && ( a == 7 ) );
 CHECK( ! atomicMax( a , 7 ) && ! atomicMax( a , 2 ) );
 double d = 1.5;
 CHECK( atomicMin( std::atomic_ref< double >( d ) , 0.5 ) && ( d == 0.5 ) );
 CHECK( ! atomicMin( std::atomic_ref< double >( d ) , 0.75 ,
		     std::memory_order_relaxed ) );
 std::atomic< int > e( 5 );  // the order given: greater is "less"
 CHECK( atomicMin( e , 9 , std::memory_order_seq_cst , std::greater<>() ) &&
	( e == 9 ) );
 CHECK( atomicMax( e , 4 , std::memory_order_release , std::greater<>() ) &&
	( e == 4 ) );
 std::atomic< std::uint64_t > lo( ~std::uint64_t( 0 ) ) , hi( 0 );
 std::atomic< std::uint64_t > stores( 0 );
 std::uint64_t L[ 8 ] , H[ 8 ];
 {
  std::vector< std::thread > T;
  for( int t = 0 ; t < 8 ; ++t )
   T.emplace_back( [ & , t ] {
    std::mt19937_64 r( 101 + t );
    std::uint64_t l = ~std::uint64_t( 0 ) , h = 0 , n = 0;
    for( int i = 0 ; i < 20000 ; ++i ) {
     const std::uint64_t v = r() % 1000000;
     l = std::min( l , v );
     h = std::max( h , v );
     n += atomicMin( lo , v , std::memory_order_relaxed );
     n += atomicMax( hi , v );
     }
    L[ t ] = l;
    H[ t ] = h;
    stores.fetch_add( n );
    } );
  for( std::thread & x : T )
   x.join();
  }
 CHECK( lo == *std::min_element( L , L + 8 ) );
 CHECK( hi == *std::max_element( H , H + 8 ) );
 CHECK( ( stores >= 2 ) && ( stores < 2 * 8 * 20000 ) );
 }

// SpinBarrier: 6 threads through 1000 phases, the completion run once per
// phase by the last arrival, before any thread leaves the phase, and what
// each thread wrote before its arrival seen by all after; one thread alone
// runs the completion at each arrival
ADS_TEST( "spin-barrier" )
{
 const std::size_t n = 6;
 const int phases = 500;
 std::vector< std::uint64_t > X( n , 0 );
 std::uint64_t done = 0;  // the completions, written by the last arrival
 bool seen = true , once = true;
 std::mutex m;
 SpinBarrier b( n , [ & ]( void ) noexcept { ++done; } );
 CHECK( b.threads() == n && b.phases() == 0 );
 {
  std::vector< std::thread > T;
  for( std::size_t t = 0 ; t < n ; ++t )
   T.emplace_back( [ & , t ] {
    bool s = true , o = true;
    for( int k = 1 ; k <= phases ; ++k ) {
     X[ t ] = std::uint64_t( k );
     b.arriveAndWait();
     o = o && ( done == std::uint64_t( 2 * k - 1 ) );
     for( std::size_t u = 0 ; u < n ; ++u )
      s = s && ( X[ u ] == std::uint64_t( k ) );
     b.arriveAndWait();  // all read before the next writes
     }
    std::lock_guard< std::mutex > l( m );
    seen = seen && s;
    once = once && o;
    } );
  for( std::thread & x : T )
   x.join();
  }
 CHECK( seen && once );
 CHECK( ( done == std::uint64_t( 2 * phases ) ) &&
	( b.phases() == std::uint64_t( 2 * phases ) ) );
 int c = 0;
 SpinBarrier one( 1 , [ & ]( void ) noexcept { ++c; } );
 one.arriveAndWait();
 one.arriveAndWait();
 CHECK( ( c == 2 ) && ( one.phases() == 2 ) );
 SpinBarrier<> plain( 2 );
 std::thread u( [ & ] { plain.arriveAndWait(); } );
 plain.arriveAndWait();
 u.join();
 CHECK( plain.phases() == 1 );
 CHECK_THROWS( SpinBarrier<>( 0 ) , contract_violation );
 }

// Stopwatch on the steady clock: never negative, not decreasing, at least
// the time slept, and started again by restart()
ADS_TEST( "stopwatch" )
{
 Stopwatch w;
 const Stopwatch::Duration a = w.elapsed();
 std::this_thread::sleep_for( std::chrono::milliseconds( 20 ) );
 const Stopwatch::Duration b = w.elapsed();
 CHECK( ( a.count() >= 0 ) && ( b >= a ) );
 CHECK( b >= std::chrono::milliseconds( 20 ) );
 CHECK( w.seconds() >= 0.02 );
 w.restart();
 CHECK( w.elapsed() < b + std::chrono::seconds( 10 ) );
 CHECK( w.seconds() < w.seconds() + 1 );
 }

/*--------------------------------------------------------------------------*/
/*---------------------- End File engineered_runtime.cpp -------------------*/
/*--------------------------------------------------------------------------*/

// the termination by Waves, the four counters of Mattern with no
// read-modify-write: the trees, the stops and the phases of the families
// that the default runs, and a computation that ends with no message, one
// worker active at the start of a phase and the others passive
ADS_TEST( "mailbox-waves" )
{
 mailboxFamily< LaneChannels< Node > , Waves >();
 mailboxFamily< MeshChannels< Node > , Waves >( std::size_t( 2 ) );
 mailboxFamily< MeshChannels< Node > , Waves >( std::size_t( 1024 ) );
 stopFamily< MeshChannels< Node > , Waves >( std::size_t( 2 ) );
 for( std::size_t p : { 1 , 2 , 4 } )
  for( std::size_t b : { 1 , 16 } ) {
   mailboxPhases< InboxChannels< Node > , Waves >( p , b );
   mailboxPhases< MeshChannels< Node > , Waves >( p , b , std::size_t( 2 ) );
   }
 using Box = Mailbox< std::uint64_t , MeshChannels< std::uint64_t > ,
		      NoCoalescing , Waves >;
 Box mb( 3 , 4 );
 CHECK( ! mb.quiescent( 0 ) && ! mb.quiescent( 1 ) );
 CHECK( mb.quiescent( 2 ) && mb.terminated() );
 mb.rearm( []( std::size_t me ) { return( me == 1 ); } );
 CHECK( ! mb.terminated() );
 mb.send( 1 , 0 , 5 );
 CHECK( ! mb.quiescent( 1 ) );  // the message pushed, still on its way
 CHECK( ! mb.quiescent( 0 ) );  // nothing drained yet by 0
 std::uint64_t got = 0;
 CHECK( mb.poll( 0 , [ & ]( std::uint64_t && x ) { got = x; } ) == 1 );
 CHECK( ( got == 5 ) && mb.quiescent( 0 ) && mb.terminated() );
 }

// the doorbell of MeshChannels against the scan of NoDoorbell: the families
// of the channels and of the trees on both; 130 workers (3 words a
// doorbell), senders in each word to one receiver, every message drained
// once in the order of its sender and a second drain with nothing; a call
// of f that throws, whose bits not drained are set again so that the next
// drain hands the rest
ADS_TEST( "channels-doorbell" )
{
 using U = std::uint64_t;
 channelsFamily< MeshChannels< Msg , NoDoorbell > >( std::size_t( 2 ) );
 channelsFamily< MeshChannels< Msg , NoDoorbell > >( std::size_t( 1024 ) );
 mailboxFamily< MeshChannels< Node , NoDoorbell > >( std::size_t( 2 ) );
 channelsThrow< MeshChannels< test::Probe , NoDoorbell > >();
 const std::size_t p = 130 , to = 5;
 MeshChannels< U > c( p , 8 );
 const std::vector< std::size_t > from{ 0 , 5 , 63 , 64 , 100 , 128 , 129 };
 for( int r = 0 ; r < 3 ; ++r ) {
  for( const std::size_t f : from ) {
   const std::vector< U > m{ f * 10 , f * 10 + 1 , f * 10 + 2 };
   CHECK( c.tryPush( f , to , std::span< const U >( m ) ) == 3 );
   }
  std::vector< U > next( p , 0 );
  bool ordered = true;
  CHECK( c.drain( to , [ & ]( U && x ) {
   ordered = ordered && ( x % 10 == next[ x / 10 ]++ );
   } ) == 3 * from.size() );
  CHECK( ordered );
  CHECK( c.drain( to , []( U && ) { } ) == 0 );
  CHECK( c.drain( 0 , []( U && ) { } ) == 0 );
  }
 for( const std::size_t f : from ) {
  const std::vector< U > m{ f };
  CHECK( c.tryPush( f , to , std::span< const U >( m ) ) == 1 );
  }
 std::size_t seen = 0;
 bool threw = false;
 try {
  c.drain( to , [ & ]( U && ) {
   if( ++seen == 3 )
    throw( std::runtime_error( "f" ) );
   } );
  }
 catch( const std::runtime_error & ) {
  threw = true;
  }
 CHECK( threw && ( seen == 3 ) );
 CHECK( c.drain( to , []( U && ) { } ) == from.size() - 3 );
 CHECK( c.drain( to , []( U && ) { } ) == 0 );
 }

// flush( me , to ) and sendNow() on a mesh of capacity 2, with batches of
// 64 that never fill: each pushes one outbox, the others stay; the outbox
// passed by its head over many partial pushes, the messages in their
// order, each once
ADS_TEST( "mailbox-flush-one" )
{
 Mailbox< std::uint64_t > mb( 3 , 64 , std::size_t( 2 ) );
 std::vector< std::uint64_t > got;
 auto take = [ & ]( std::uint64_t && x ) { got.push_back( x ); };
 for( std::uint64_t k = 0 ; k < 9 ; ++k ) {
  mb.send( 0 , 1 , k );
  mb.send( 0 , 2 , 100 + k );
  }
 CHECK( mb.sent( 0 ) == 0 );
 CHECK( ! mb.flush( 0 , 1 ) );
 CHECK( ( mb.sent( 0 ) == 2 ) && ( mb.pending( 0 ) == 16 ) );
 int rounds = 0;
 while( ! mb.flush( 0 , 1 ) ) {
  CHECK( mb.poll( 1 , take ) == 2 );
  ++rounds;
  }
 CHECK( rounds == 4 );
 CHECK( mb.pending( 0 ) == 9 );  // the outbox to 2, untouched
 CHECK( mb.poll( 2 , take ) == 0 );
 CHECK( ! mb.sendNow( 0 , 2 , 109 ) );
 CHECK( mb.poll( 2 , take ) == 2 );
 while( ! mb.flush( 0 ) ) {
  mb.poll( 1 , take );
  mb.poll( 2 , take );
  }
 mb.poll( 1 , take );
 mb.poll( 2 , take );
 CHECK( got.size() == 19 );
 std::uint64_t a = 0 , b = 100;
 bool ordered = true;
 for( const std::uint64_t x : got )
  ordered = ordered && ( x < 100 ? x == a++ : x == b++ );
 CHECK( ordered && ( a == 9 ) && ( b == 110 ) );
 CHECK( ! mb.quiescent( 0 ) && ! mb.quiescent( 1 ) );
 CHECK( mb.quiescent( 2 ) && mb.terminated() );
 }

// the mesh on queues of segments: the families of the channels, of the
// trees and of the stops, of capacity 2 (one segment of 2) and 1024
// (segments of 64), and the exception contract of the channels
ADS_TEST( "channels-segmented" )
{
 channelsFamily< MeshChannels< Msg , Doorbell , SegmentedRing > >(
   std::size_t( 2 ) );
 channelsFamily< MeshChannels< Msg , Doorbell , SegmentedRing > >(
   std::size_t( 1024 ) );
 channelsThrow< MeshChannels< test::Probe , Doorbell , SegmentedRing > >();
 mailboxFamily< MeshChannels< Node , Doorbell , SegmentedRing > >(
   std::size_t( 1024 ) );
 stopFamily< MeshChannels< Node , Doorbell , SegmentedRing > >(
   std::size_t( 128 ) );
 }

namespace
{

/// the key of a message of the tests of the ordered outboxes
struct FirstOf
{
 std::uint64_t operator()( const std::pair< std::uint64_t , int > & x ) const {
  return( x.first );
  }
 };

}  // end( namespace )

// the outboxes sorted by key before each push: a batch of 8 sent in the
// order of decreasing keys, with two equal keys, reaches the receiver by
// increasing keys and the equal ones in the order of their sends; on a
// mesh of capacity 4, the part refused is sorted again with what comes
// after it; and the trees of the termination with the order on
ADS_TEST( "mailbox-ordered-outbox" )
{
 using X = std::pair< std::uint64_t , int >;
 using Box = Mailbox< X , MeshChannels< X > , NoCoalescing , SharedDeficit ,
		      OrderBy< FirstOf > >;
 {
  Box mb( 2 , 8 );
  for( int i = 0 ; i < 8 ; ++i )
   mb.send( 0 , 1 , X{ std::uint64_t( i < 2 ? 9 : 9 - i ) , i } );
  std::vector< X > got;
  CHECK( mb.poll( 1 , [ & ]( X && x ) { got.push_back( x ); } ) == 8 );
  bool sorted = got.size() == 8;
  for( std::size_t i = 1 ; sorted && ( i < got.size() ) ; ++i )
   sorted = ( got[ i - 1 ].first < got[ i ].first ) ||
	    ( ( got[ i - 1 ].first == got[ i ].first ) &&
	      ( got[ i - 1 ].second < got[ i ].second ) );
  CHECK( sorted && ( got.back().second == 1 ) );
  }
 {
  Box mb( 2 , 8 , std::size_t( 4 ) );
  for( int i = 0 ; i < 8 ; ++i )
   mb.send( 0 , 1 , X{ std::uint64_t( 20 - i ) , i } );  // 4 pushed
  mb.send( 0 , 1 , X{ 0 , 8 } );
  std::vector< std::uint64_t > keys;
  auto take = [ & ]( X && x ) { keys.push_back( x.first ); };
  CHECK( mb.poll( 1 , take ) == 4 );
  CHECK( ! mb.flush( 0 ) );  // 0, 17, 18, 19 pushed, 20 left
  CHECK( mb.poll( 1 , take ) == 4 );
  CHECK( mb.flush( 0 ) );
  CHECK( mb.poll( 1 , take ) == 1 );
  const std::vector< std::uint64_t > want{ 13 , 14 , 15 , 16 , 0 , 17 , 18 ,
					   19 , 20 };
  CHECK( keys == want );
  }
 }

// route(): a tree of 2^12 leaves whose node v belongs to ownerOf( v , p ),
// each child routed to its owner or kept by the worker; and the same tree
// with every child first sent to the next worker, which forwards it to
// the owner from its handler: every node explored once, by its owner, and
// the termination detected
ADS_TEST( "mailbox-route" )
{
 for( const bool hop : { false , true } )
  for( std::size_t p : { 1 , 2 , 4 } ) {
   Mailbox< std::uint64_t > mb( p , 7 );
   ThreadPool pool( p );
   std::atomic< long > nodes{ 0 } , wrong{ 0 };
   pool.run( p , [ & ]( std::size_t me ) {
    std::vector< std::uint64_t > S;
    if( ownerOf( std::uint64_t( 1 ) , p ) == me )
     S.push_back( 1 );
    auto keep = [ & ]( std::uint64_t && v ) { S.push_back( v ); };
    unsigned spin = 0;
    for( ; ; ) {
     mb.poll( me , [ & ]( std::uint64_t && v ) {
      mb.route( me , v , std::uint64_t( v ) , keep );
      } );
     if( S.empty() ) {
      if( mb.quiescent( me ) )
       break;
      detail::spinPause( spin );
      continue;
      }
     spin = 0;
     const std::uint64_t v = S.back();
     S.pop_back();
     ++nodes;
     wrong += ownerOf( v , p ) != me;
     if( v < ( 1u << 12 ) )
      for( std::uint64_t c : { 2 * v , 2 * v + 1 } ) {
       if( hop && ( p > 1 ) )
	mb.send( me , ( me + 1 ) % p , c );
       else
	mb.route( me , c , std::uint64_t( c ) , keep );
       }
     }
    } );
   CHECK( ( nodes.load() == ( 1L << 13 ) - 1 ) && ( wrong.load() == 0 ) );
   CHECK( mb.terminated() );
   }
 }
