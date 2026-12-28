/*--------------------------------------------------------------------------*/
/*--------------------------- File Executor.tpp ----------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * The patterns of Executor.h: the fork and join, the loops, the reduction
 * and the prefix sums by decoupled look-back.
 *
 * \author Donato Meoli \n
 *         Dipartimento di Informatica \n
 *         Università di Pisa \n
 *
 * \copyright &copy; by Donato Meoli
 */
/*--------------------------------------------------------------------------*/
/*-------------------------- IMPLEMENTATION --------------------------------*/
/*--------------------------------------------------------------------------*/

#include <chrono>
#include <condition_variable>
#include <deque>
#include <limits>
#include <thread>

namespace ADS
{

namespace detail
{

/// the first exception thrown by the calls of a pattern, and the flag that
/// stops the claim of new blocks
class FirstError
{
 public:
 /// true once a call has thrown
 [[nodiscard]] bool failed( void ) const noexcept {
  return( f_failed.load( std::memory_order_relaxed ) );
  }

 /// keeps the current exception if it is the first
 void keep( void ) noexcept {
  std::lock_guard< std::mutex > g( f_lock );
  if( ! f_error )
   f_error = std::current_exception();
  f_failed.store( true , std::memory_order_relaxed );
  }

 /// throws the exception kept, if any
 void rethrow( void ) const {
  if( f_error )
   std::rethrow_exception( f_error );
  }

 private:
 std::atomic< bool > f_failed{ false };
 std::mutex f_lock;
 std::exception_ptr f_error;
 };

/// a pause of the processor in a loop that waits for another thread
inline void spinPause( unsigned & k ) noexcept
{
 if( ++k < 1024 )
  detail::spinPause();
 else
  std::this_thread::yield();
 }

/// a pause in a loop that may wait long for other threads (a run that
/// waits for its workers to be free): the pauses of `spinPause()`, then a
/// sleep of 100 microseconds at a time, which leaves the processor to the
/// threads that it waits for
inline void longPause( unsigned & k ) noexcept
{
 if( k < 2048 )
  spinPause( k );
 else
  std::this_thread::sleep_for( std::chrono::microseconds( 100 ) );
 }

/// the witness that the \f$ p \f$ calls of a `run()` begin together, at the
/// level `Level` of the contracts, that of the unit that makes the run:
/// each call arrives before its body by one increment of a counter, and
/// makes its body unless the run has failed; at the level 3 it then waits
/// until all \f$ p \f$ have arrived, or until `ADS_RUN_WITNESS_MS`
/// milliseconds have passed since its arrival, when it fails the run if the
/// calls arrived are still fewer than \f$ p \f$. The failure is a bit of
/// the same counter, set by a compare-and-swap from a count below
/// \f$ p \f$, so that every call sees either all the arrivals or the
/// failure. The level is an argument of the template, and the calls of a
/// run arrive through the function that the run builds on the witness, so
/// that all of them arrive at the level of the run, also where the units of
/// a program have different levels. After a failure no call makes its
/// body, those that arrive later included, so that a run whose calls cannot
/// all begin (e.g., \f$ p - 1 \f$ workers of a pool not idle) returns and
/// its executor throws `contract_violation` by `check()`, instead of
/// waiting forever for the calls that never begin. The wait spins, then
/// sleeps 100 microseconds at a time, so that the calls that it waits for
/// get the processor also where the threads outnumber the processors
template< int Level >
class RunWitness
{
 public:
 /// the witness of \f$ p \f$ calls, whose wait ends without the body
 /// once the token at `stop`, if any, is set (the calls not claimed then
 /// never arrive)
 explicit RunWitness( std::size_t p ,
		      const std::stop_token * stop = nullptr ) noexcept
     : f_p( p ) , f_stop( stop ) { }

 /// the arrival of a call, before its body; whether the body may run
 [[nodiscard]] bool arrive( void ) noexcept {
  if( f_in.fetch_add( 1 , std::memory_order_acq_rel ) & kFail )
   return( false );
  if constexpr( Level < 3 )
   return( true );
  else
   return( wait() );
  }

 /// true if the calls did not all begin within the wait
 [[nodiscard]] bool failed( void ) const noexcept {
  return( ( f_in.load( std::memory_order_acquire ) & kFail ) != 0 );
  }

 /// `contract_violation` if the calls did not all begin, at every level,
 /// since a failure leaves calls without their body
 void check( void ) const {
  if( failed() )
   detail::violated( "audit" , "the p calls of run() begin together" , "run" ,
		     __FILE__ , __LINE__ );
  }

 private:
 /// the bit of the failure, above any count of calls
 static constexpr std::size_t kFail =
   std::size_t( 1 ) << ( std::numeric_limits< std::size_t >::digits - 1 );

 /// the wait of the level 3 for the other arrivals; whether the body may run
 bool wait( void ) noexcept {
  using clock = std::chrono::steady_clock;
  const auto end =
    clock::now() + std::chrono::milliseconds( ADS_RUN_WITNESS_MS );
  unsigned k = 0;
  std::size_t c = f_in.load( std::memory_order_acquire );
  for( ; ; ) {
   if( c & kFail )
    return( false );
   if( c >= f_p )
    return( true );
   if( ( f_stop != nullptr ) && f_stop->stop_requested() )
    return( false );           // the run stopped: no failure, and no body
   if( clock::now() >= end ) {  // c below p: the failure, unless it moved
    if( f_in.compare_exchange_weak( c , c | kFail , std::memory_order_acq_rel ,
				    std::memory_order_acquire ) )
     return( false );
    continue;
    }
   if( k < kSpin )
    detail::spinPause( k );
   else
    std::this_thread::sleep_for( std::chrono::microseconds( 100 ) );
   c = f_in.load( std::memory_order_acquire );
   }
  }

 /// the rounds of the wait that spin (the pauses, then the yields), after
 /// which it sleeps: where the threads outnumber the processors, a waiter
 /// that only yields may keep the processor from the calls that it waits
 /// for (a yield of Windows gives it only to a thread ready on the same
 /// processor), so that each run waits for the end of a quantum
 static constexpr unsigned kSpin = 2048;

 std::size_t f_p;                       ///< the calls
 const std::stop_token * f_stop;        ///< the stop of the run, if any
 std::atomic< std::size_t > f_in{ 0 };  ///< the calls arrived, and kFail
 };

/// threads of an executor kept for the calls of its `run()`, for the
/// runtimes that do not run the tasks of a job at the same time (oneTBB,
/// whose `parallel_for` may run all its indices on fewer threads than
/// they are): `run( p , call )` makes `call( 0 )` on the calling thread and
/// each of `call( 1 )`, ..., `call( p - 1 )` on a thread of its own, idle
/// before, made the first time that too few are idle and kept for the next
/// runs, so that the \f$ p \f$ calls run at the same time whatever the
/// load of the runtime, and returns when all have returned; two runs at
/// once, from two threads or one nested in a call of another, take
/// distinct threads, so that neither waits for the other
class RunThreads
{
 public:
 RunThreads( void ) = default;
 /// no copy, since the threads refer to it
 RunThreads( const RunThreads & ) = delete;
 /// no copy, since the threads refer to it
 RunThreads & operator=( const RunThreads & ) = delete;

 /// the threads told to stop, and joined, once idle
 ~RunThreads() {
  {
   std::lock_guard< std::mutex > g( f_lock );
   f_stop = true;
   }
  f_work.notify_all();
  for( std::thread & t : f_thread )
   t.join();
  }

 /// the threads made so far
 [[nodiscard]] std::size_t threads( void ) const {
  std::lock_guard< std::mutex > g( f_lock );
  return( f_thread.size() );
  }

 /// the calls `call( i )`, \f$ 0 \le i < p \f$, at the same time, the
 /// first on the calling thread, each other on a thread of its own
 /// \pre `call` does not throw
 template< class C >
 void run( std::size_t p , C & call ) {
  if( p == 0 )
   return;
  std::size_t done = 0;
  Job job{ []( void * c , std::size_t i ) {
	   ( *static_cast< C * >( c ) )( i );
	   } ,
	   &call , &done , p - 1 };
  {
   std::lock_guard< std::mutex > g( f_lock );
   // the threads first, so that a failure leaves no call queued
   while( f_idle < f_queue.size() + p - 1 ) {
    f_thread.emplace_back( [ this ] { loop(); } );
    ++f_idle;
    }
   for( std::size_t i = 1 ; i < p ; ++i )
    f_queue.push_back( Call{ &job , i } );
   }
  for( std::size_t i = 1 ; i < p ; ++i )
   f_work.notify_one();
  call( 0 );
  std::unique_lock< std::mutex > l( f_lock );
  f_done.wait( l , [ & ] { return( done == job.n ); } );
  }

 private:
 /// the calls of a run on the threads: the function, its context, the
 /// calls returned, counted under the lock, and their number
 struct Job
 {
  void ( *fn )( void * , std::size_t );
  void * ctx;
  std::size_t * done;
  std::size_t n;
  };

 /// a call of a run queued for a thread
 struct Call
 {
  Job * job;
  std::size_t i;
  };

 /// the loop of a thread: a call taken, made, counted, until the stop
 void loop( void ) {
  std::unique_lock< std::mutex > l( f_lock );
  for( ; ; ) {
   f_work.wait( l , [ this ] { return( f_stop || ! f_queue.empty() ); } );
   if( f_queue.empty() )
    return;  // stopped
   const Call c = f_queue.front();
   f_queue.pop_front();
   --f_idle;
   l.unlock();
   c.job->fn( c.job->ctx , c.i );
   l.lock();
   ++f_idle;
   if( ++*c.job->done == c.job->n )
    f_done.notify_all();
   }
  }

 mutable std::mutex f_lock;            ///< the queue, the counts, the stop
 std::condition_variable f_work;       ///< where the idle threads wait
 std::condition_variable f_done;       ///< where the callers wait
 std::deque< Call > f_queue;           ///< the calls not yet taken
 std::vector< std::thread > f_thread;  ///< the threads made
 std::size_t f_idle = 0;               ///< the threads with no call
 bool f_stop = false;                  ///< set by the destructor
 };

/// the state of a tile of the scan, on a line of its own: 0 nothing, 1 its
/// aggregate, 2 its inclusive prefix
template< class T >
struct alignas( 64 ) ScanTile
{
 std::atomic< std::uint8_t > flag{ 0 };
 std::optional< T > aggregate , prefix;
 };

/// the scan of the n items from in into out by decoupled look-back,
/// inclusive or not, or chained when \f$ \oplus \f$ is not exactly
/// associative on T; the total
template< bool Inclusive , class E , class I , class O , class T , class Op >
T lookBackScan( E & ex , I in , std::size_t n , O out , T init , Op & op )
{
 constexpr bool exact = exact_associative_v< Op , T >;
 const std::size_t p = ex.concurrency();
 // tiles of about 64 KB, at least 256 items
 const std::size_t tile =
   std::max< std::size_t >( 256 , ( std::size_t( 1 ) << 16 ) /
				   std::max< std::size_t >( sizeof( T ) ,
							    1 ) );
 const std::size_t tiles = ( n + tile - 1 ) / tile;
 // not exact: by tiles on one thread, grouped as the chain groups them
 if constexpr( ! exact )
  if( ( p == 1 ) || ( tiles <= 1 ) ) {
   T P = init;
   for( std::size_t lo = 0 ; lo < n ; lo += tile ) {
    const std::size_t hi = std::min( n , lo + tile );
    T run = P;
    std::optional< T > a;
    for( std::size_t i = lo ; i < hi ; ++i ) {
     T x = in[ i ];
     a = a ? op( *a , x ) : x;
     if constexpr( Inclusive ) {
      run = op( run , x );
      out[ i ] = run;
      }
     else {
      out[ i ] = run;
      run = op( run , x );
      }
     }
    P = op( P , *a );
    }
   return( P );
   }
 if( ( p == 1 ) || ( tiles <= 1 ) ) {  // one pass on one thread
  T acc = init;
  for( std::size_t i = 0 ; i < n ; ++i ) {
   T x = in[ i ];
   if constexpr( Inclusive ) {
    acc = op( acc , x );
    out[ i ] = acc;
    }
   else {
    out[ i ] = acc;
    acc = op( acc , x );
    }
   }
  return( acc );
  }
 std::unique_ptr< ScanTile< T >[] > S( new ScanTile< T >[ tiles ] );
 std::atomic< std::size_t > next{ 0 };
 FirstError error;
 ex.bulk( std::min( p , tiles ) , [ & ]( std::size_t ) {
  for( ; ; ) {
   const std::size_t c = next.fetch_add( 1 , std::memory_order_relaxed );
   if( c >= tiles )
    return;
   const std::size_t lo = c * tile , hi = std::min( n , lo + tile );
   try {
    if( error.failed() )
     throw( 0 );  // only to publish the tile
    // the aggregate of the tile, published at once
    T a = in[ lo ];
    for( std::size_t i = lo + 1 ; i < hi ; ++i )
     a = op( a , T( in[ i ] ) );
    T excl = init;
    if constexpr( ! exact ) {
     if( c > 0 ) {  // the chain: the prefix of the tile before, always
      unsigned k = 0;
      std::uint8_t f;
      while( ( f = S[ c - 1 ].flag.load( std::memory_order_acquire ) ) < 2 )
       spinPause( k );
      if( f == 3 )  // a tile that failed
       throw( 0 );
      excl = *S[ c - 1 ].prefix;
      }
     }
    else if( c > 0 ) {
     S[ c ].aggregate.emplace( a );
     S[ c ].flag.store( 1 , std::memory_order_release );
     // the look-back: aggregates on the left, until a prefix
     std::optional< T > acc;
     for( std::size_t j = c ; j-- > 0 ; ) {
      unsigned k = 0;
      std::uint8_t f;
      while( ( f = S[ j ].flag.load( std::memory_order_acquire ) ) == 0 )
       spinPause( k );
      if( f == 3 )  // a tile that failed
       throw( 0 );
      const T & v = ( f == 2 ) ? *S[ j ].prefix : *S[ j ].aggregate;
      acc = acc ? op( v , *acc ) : v;
      if( f == 2 )
       break;
      }
     excl = *acc;
     }
    else
     excl = init;
    S[ c ].prefix.emplace( op( excl , a ) );
    S[ c ].flag.store( 2 , std::memory_order_release );
    // the prefixes of the tile, from its cache
    T run = excl;
    for( std::size_t i = lo ; i < hi ; ++i ) {
     T x = in[ i ];
     if constexpr( Inclusive ) {
      run = op( run , x );
      out[ i ] = run;
      }
     else {
      out[ i ] = run;
      run = op( run , x );
      }
     }
    }
   catch( ... ) {
    if( ! error.failed() )
     error.keep();
    S[ c ].flag.store( 3 , std::memory_order_release );
    }
   }
  } );
 error.rethrow();
 return( *S[ tiles - 1 ].prefix );
 }

}  // end( namespace detail )

/*--------------------------------------------------------------------------*/

template< Executor E , class F , class G >
void parallelInvoke( E & ex , F && f , G && g )
{
 if constexpr( requires { ex.invoke( f , g ); } )
  ex.invoke( f , g );
 else {
  detail::FirstError error;
  ex.bulk( 2 , [ & ]( std::size_t i ) {
   try {
    if( i == 0 )
     f();
    else
     g();
    }
   catch( ... ) {
    error.keep();
    }
   } );
  error.rethrow();
  }
 }

/*--------------------------------------------------------------------------*/

inline std::pair< std::size_t , std::size_t > blocksOf( std::size_t first ,
						       std::size_t last ,
						       std::size_t grain ,
						       std::size_t blocks )
{
 const std::size_t n = last > first ? last - first : 0;
 if( n == 0 )
  return( std::pair< std::size_t , std::size_t >( 0 , 0 ) );
 grain = std::max< std::size_t >( grain , 1 );
 blocks = std::max< std::size_t >( blocks , 1 );
 std::size_t size = std::max( grain , ( n + blocks - 1 ) / blocks );
 return(
   std::pair< std::size_t , std::size_t >( ( n + size - 1 ) / size , size ) );
 }

/*--------------------------------------------------------------------------*/

template< Executor E , class F >
void parallelForBlocks( E & ex , std::size_t first , std::size_t last ,
			F && f ,
			std::size_t grain , std::size_t blocks )
{
 const auto cut = blocksOf( first , last , grain , blocks );
 const std::size_t b = cut.first , size = cut.second;
 if( b == 0 )
  return;
 if( ( b == 1 ) || ( ex.concurrency() == 1 ) ) {
  for( std::size_t i = 0 ; i < b ; ++i )
   f( first + i * size , std::min( last , first + ( i + 1 ) * size ) );
  return;
  }
 detail::FirstError error;
 ex.bulk( b , [ & ]( std::size_t i ) {
  if( error.failed() )
   return;
  try {
   f( first + i * size , std::min( last , first + ( i + 1 ) * size ) );
   }
  catch( ... ) {
   error.keep();
   }
  } );
 error.rethrow();
 }

/*--------------------------------------------------------------------------*/

template< Executor E , class F >
void parallelFor( E & ex , std::size_t first , std::size_t last , F && f ,
		  std::size_t grain , std::size_t blocks )
{
 parallelForBlocks(
   ex , first , last ,
   [ & ]( std::size_t lo , std::size_t hi ) {
    for( std::size_t i = lo ; i < hi ; ++i )
     f( i );
    } ,
   grain , blocks );
 }

/*--------------------------------------------------------------------------*/

template< Executor E , class T , class F , class Op >
T parallelReduce( E & ex , std::size_t first , std::size_t last , T id ,
		  F && f ,
		  Op op , std::size_t grain , std::size_t blocks )
{
 const auto cut = blocksOf( first , last , grain , blocks );
 const std::size_t b = cut.first , size = cut.second;
 if( b == 0 )
  return( id );
 // the partial results, a line each, so that their writers share none
 struct alignas( 64 ) Part
 {
  std::optional< T > v;
  };
 std::vector< Part > part( b );
 parallelForBlocks(
   ex , 0 , b ,
   [ & ]( std::size_t lo , std::size_t hi ) {
    for( std::size_t i = lo ; i < hi ; ++i )
     part[ i ].v.emplace(
       f( first + i * size , std::min( last , first + ( i + 1 ) * size ) ) );
    } ,
   1 , b );
 // the tree of two levels: the groups of kReduceFan consecutive blocks,
 // each folded from its first, then the groups folded from id
 const std::size_t groups = ( b + kReduceFan - 1 ) / kReduceFan;
 if( groups > 1 )
  parallelForBlocks(
    ex , 0 , groups ,
    [ & ]( std::size_t lo , std::size_t hi ) {
     for( std::size_t k = lo ; k < hi ; ++k ) {
      const std::size_t f = k * kReduceFan ,
      l = std::min( b , f + kReduceFan );
      T g = std::move( *part[ f ].v );
      for( std::size_t i = f + 1 ; i < l ; ++i )
       g = op( std::move( g ) , std::move( *part[ i ].v ) );
      part[ f ].v.emplace( std::move( g ) );
      }
     } ,
    1 , groups );
 T r = std::move( id );
 for( std::size_t i = 0 ; i < b ; i += ( groups > 1 ? kReduceFan : 1 ) )
  r = op( std::move( r ) , std::move( *part[ i ].v ) );
 return( r );
 }

template< Executor E , class T , class F , class Less >
std::pair< T , std::size_t >
parallelForMin( E & ex , std::size_t first , std::size_t last , T id , F && f ,
		Less less , std::size_t grain , std::size_t blocks )
{
 using R = std::pair< T , std::size_t >;
 return( parallelReduce(
   ex , first , last , R( std::move( id ) , last ) ,
   [ & ]( std::size_t lo , std::size_t hi ) {
    std::optional< R > r;
    for( std::size_t i = lo ; i < hi ; ++i ) {
     T v = f( i );
     if( ! r || less( v , r->first ) )
      r.emplace( std::move( v ) , i );
     }
    return( std::move( *r ) );
    } ,
   [ & ]( R a , R b ) { return( less( b.first , a.first ) ? b : a ); } ,
   grain ,
   blocks ) );
 }

/*--------------------------------------------------------------------------*/

template< Executor E , std::random_access_iterator I ,
	  std::random_access_iterator O , class T , class Op >
T parallelInclusiveScan( E & ex , I in , std::size_t n , O out , T init ,
			 Op op )
{
 return(
   detail::lookBackScan< true >( ex , in , n , out , std::move( init ) ,
				 op ) );
 }

template< Executor E , std::random_access_iterator I ,
	  std::random_access_iterator O , class T , class Op >
T parallelExclusiveScan( E & ex , I in , std::size_t n , O out , T init ,
			 Op op )
{
 return(
   detail::lookBackScan< false >( ex , in , n , out , std::move( init ) ,
				  op ) );
 }

/*--------------------------------------------------------------------------*/

}  // end( namespace ADS )

/*--------------------------------------------------------------------------*/
/*------------------------ End File Executor.tpp ---------------------------*/
/*--------------------------------------------------------------------------*/
