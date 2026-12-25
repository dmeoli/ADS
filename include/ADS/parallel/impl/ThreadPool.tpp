/*--------------------------------------------------------------------------*/
/*-------------------------- File ThreadPool.tpp ---------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * The operations of ThreadPool [see ThreadPool.h]: the workers, the jobs of
 * bulk() and the tasks of invoke().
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

namespace ADS
{

/// the slot of the caller for the time of a call
class ThreadPool::Enter
{
 public:
 explicit Enter( ThreadPool & p ) : f_pool( p ) {
  if( tl_self.pool == &p ) {  // a thread of the pool
   f_slot = tl_self.slot;
   return;
   }
  p.f_master.lock();  // the p-th, one at a time
  f_saved = tl_self;
  f_outside = true;
  tl_self = Self{ &p , 0 };
  f_slot = 0;
  }

 ~Enter() {
  if( f_outside ) {
   tl_self = f_saved;
   f_pool.f_master.unlock();
   }
  }

 Enter( const Enter & ) = delete;
 Enter & operator=( const Enter & ) = delete;

 [[nodiscard]] std::size_t slot( void ) const { return( f_slot ); }

 private:
 ThreadPool & f_pool;
 Self f_saved{ nullptr , 0 };
 std::size_t f_slot = 0;
 bool f_outside = false;
 };

/*--------------------------------------------------------------------------*/

/// a job of bulk(): the calls not claimed, the tokens out, the first error
template< class F >
struct ThreadPool::BulkJob : Task
{
 F * f;
 std::size_t n;
 std::size_t p;  ///< the threads of the pool
 alignas( 64 ) std::atomic< std::size_t > next{ 0 };
 alignas( 64 ) std::atomic< std::size_t > out{ 0 };
 std::atomic< bool > failed{ false };
 std::exception_ptr error;
 std::mutex lock;

 /// claims runs of calls until none is left: of
 /// \f$ \max\{ 1 , \lfloor r / ( 2 p ) \rfloor \} \f$ calls when
 /// \f$ r \f$ are left (the guided schedule)
 void work( void ) noexcept {
  std::size_t i = next.load( std::memory_order_relaxed );
  for( ; ; ) {
   if( i >= n )
    return;
   const std::size_t k = std::max< std::size_t >( 1 , ( n - i ) / ( 2 * p ) );
   if( ! next.compare_exchange_weak( i , i + k , std::memory_order_relaxed ,
				     std::memory_order_relaxed ) )
    continue;
   for( const std::size_t e = i + k ;
	( i < e ) && ! failed.load( std::memory_order_relaxed ) ; ++i )
    try {
     ( *f )( i );
     }
    catch( ... ) {
     std::lock_guard< std::mutex > g( lock );
     if( ! error )
      error = std::current_exception();
     failed.store( true , std::memory_order_relaxed );
     next.store( n , std::memory_order_relaxed );
     break;
     }
   i = next.load( std::memory_order_relaxed );
   }
  }

 /// a token run by a thread: its share of the calls, then the token back,
 /// the last access to the job
 static void entry( Task * t ) noexcept {
  auto * j = static_cast< BulkJob * >( t );
  j->work();
  j->out.fetch_sub( 1 , std::memory_order_release );
  }
 };

/// the task of invoke(): g, and whether it has returned
template< class G >
struct ThreadPool::InvokeTask : Task
{
 G * g;
 std::atomic< bool > done{ false };
 std::exception_ptr error;

 static void entry( Task * t ) noexcept {
  auto * k = static_cast< InvokeTask * >( t );
  try {
   ( *k->g )();
   }
  catch( ... ) {
   k->error = std::current_exception();
   }
  k->done.store( true , std::memory_order_release );
  }
 };

/*--------------------------------------------------------------------------*/

inline ThreadPool::ThreadPool( std::size_t p , std::int64_t spin ,
			       std::int64_t maxSpin )
    : f_spin( std::clamp< std::int64_t >( spin , 0 , kLongestSpin ) ) ,
      f_maxSpin(
	std::clamp< std::int64_t >( maxSpin , f_spin , kLongestSpin ) )
{
 if( p == 0 )
  p = std::max< std::size_t >( std::thread::hardware_concurrency() , 1 );
 ADS_PRE( p >= 1 );
 for( std::size_t s = 0 ; s < p ; ++s ) {
  f_slot.push_back( std::make_unique< Slot >() );
  f_slot.back()->seed = 0x9E3779B97F4A7C15ull * ( s + 1 );
  }
 f_thread.reserve( p - 1 );
 try {
  for( std::size_t s = 1 ; s < p ; ++s )
   f_thread.emplace_back( [ this , s ] { loop( s ); } );
  }
 catch( ... ) {  // a thread not started: the others stopped and joined
  stop();
  throw;
  }
 }

inline ThreadPool::~ThreadPool()
{
 stop();
 }

inline void ThreadPool::stop( void ) noexcept
{
 f_stop.store( true , std::memory_order_release );
 f_event.notify();
 for( auto & t : f_thread )
  t.join();
 }

/*--------------------------------------------------------------------------*/

inline ThreadPool::Task * ThreadPool::find( std::size_t s )
{
 Slot & me = *f_slot[ s ];
 if( ! me.deque.empty() )
  if( auto t = me.deque.take() )
   return( *t );
 const std::size_t p = f_slot.size();
 if( p == 1 )
  return( nullptr );
 // a random victim, then the others in turn
 me.seed ^= me.seed << 13;
 me.seed ^= me.seed >> 7;
 me.seed ^= me.seed << 17;
 std::size_t v = std::size_t( me.seed % p );
 for( std::size_t k = 0 ; k < p ; ++k , v = ( v + 1 == p ? 0 : v + 1 ) ) {
  if( v == s )
   continue;
  Task * t;
  if( f_slot[ v ]->deque.steal( t ) )
   return( t );
  }
 return( nullptr );
 }

inline bool ThreadPool::help( std::size_t s )
{
 const std::size_t p = f_slot.size();
 Slot & me = *f_slot[ s ];
 me.seed ^= me.seed << 13;
 me.seed ^= me.seed >> 7;
 me.seed ^= me.seed << 17;
 std::size_t v = std::size_t( me.seed % p );
 for( std::size_t k = 0 ; k < p ; ++k , v = ( v + 1 == p ? 0 : v + 1 ) ) {
  if( v == s )
   continue;
  Task * t;
  if( f_slot[ v ]->deque.steal( t ) ) {
   t->run( t );
   return( true );
   }
  }
 return( false );
 }

inline bool ThreadPool::claim( void )
{
 std::size_t i;
 void ( *call )( void * , std::size_t );
 void * ctx;
 {
  std::lock_guard< std::mutex > g( f_runLock );
  if( ( ! f_runOpen.load( std::memory_order_relaxed ) ) ||
      ( f_runNext >= f_runN ) )
   return( false );
  i = f_runNext++;
  if( f_runNext == f_runN )
   f_runOpen.store( false , std::memory_order_relaxed );
  call = f_runCall;
  ctx = f_runCtx;
  }
 call( ctx , i );
 f_runDone.fetch_add( 1 , std::memory_order_release );
 return( true );
 }

template< class P >
bool ThreadPool::lookFor( P & ready ,
			  std::chrono::steady_clock::time_point t0 ,
			  std::int64_t budget )
{
 using clock = std::chrono::steady_clock;
 const auto end = t0 + std::chrono::nanoseconds( budget );
 const auto polite = t0 + std::chrono::nanoseconds( f_spin );
 unsigned pauses = 1;
 bool yield = false;
 for( unsigned i = 1 ; ; ++i ) {  // the clock every 64 looks
  if( yield )
   std::this_thread::yield();
  else
   for( unsigned k = 0 ; k < pauses ; ++k )
    detail::spinPause();
  if( ready() )
   return( true );
  if( ( i & 63 ) == 0 ) {
   const auto now = clock::now();
   if( now >= end )
    return( false );
   pauses = std::min( 2 * pauses , 64u );
   yield = now >= polite;
   }
  }
 }

inline void ThreadPool::loop( std::size_t s )
{
 using clock = std::chrono::steady_clock;
 tl_self = Self{ this , s };
 // the longest gaps of the current window and of the one before
 const auto window = std::chrono::nanoseconds( 5 * f_maxSpin );
 std::int64_t cur = 0 , prev = 0;
 auto opened = clock::now();
 for( ; ; ) {
  Task * t = nullptr;
  bool open = false;
  auto ready = [ & ] {
   // a call of a run first: only an idle worker takes one
   if( ( open = f_runOpen.load( std::memory_order_acquire ) ) )
    return( true );
   t = find( s );
   return( ( t != nullptr ) || f_stop.load( std::memory_order_acquire ) );
   };
  if( ! ready() ) {  // a gap: look for its budget, then sleep
   const auto t0 = clock::now();
   const std::int64_t budget =
     std::clamp( 2 * std::max( cur , prev ) , f_spin , f_maxSpin );
   if( ! lookFor( ready , t0 , budget ) )
    f_event.await( ready , 0 );
   const auto t1 = clock::now();
   const std::int64_t g =
     std::chrono::duration_cast< std::chrono::nanoseconds >( t1 - t0 ).count();
   if( g > f_maxSpin ) {  // idle: back to the least budget
    cur = prev = 0;
    opened = t1;
    }
   else {
    if( t1 - opened >= window ) {  // a new window
     prev = t1 - opened >= 2 * window ? 0 : cur;
     cur = 0;
     opened = t1;
     }
    cur = std::max( cur , g );
    }
   }
  if( open ) {
   claim();
   continue;
   }
  if( ! t )
   return;
  t->run( t );
  }
 }

/*--------------------------------------------------------------------------*/

template< class F >
void ThreadPool::bulk( std::size_t n , F && f )
{
 if( n == 0 )
  return;
 const std::size_t p = f_slot.size();
 if( ( p == 1 ) || ( n == 1 ) ) {
  for( std::size_t i = 0 ; i < n ; ++i )
   f( i );
  return;
  }
 Enter e( *this );
 auto & d = f_slot[ e.slot() ]->deque;
 using Job = BulkJob< std::remove_reference_t< F > >;
 Job j;
 j.run = &Job::entry;
 j.f = &f;
 j.n = n;
 j.p = p;
 const std::size_t h = std::min( p - 1 , n - 1 );
 j.out.store( h , std::memory_order_relaxed );
 // the room of the h tokens made first: a doubling that throws then
 // leaves no token of j, which lives in this frame, in the deque
 d.reserve( h );
 for( std::size_t k = 0 ; k < h ; ++k )
  d.push( &j );
 f_event.notify();
 j.work();
 // the tokens nobody stole, from the bottom of the deque; below them only
 // the tasks of the calls that enclose this one
 std::size_t back = 0;
 while( back < h ) {
  auto t = d.take();
  if( ! t )
   break;
  if( *t != &j ) {
   d.push( *t );
   break;
   }
  ++back;
  }
 if( back > 0 )
  j.out.fetch_sub( back , std::memory_order_relaxed );
 unsigned k = 0;
 while( j.out.load( std::memory_order_acquire ) != 0 )
  if( ! help( e.slot() ) )
   detail::spinPause( k );
 if( j.error )
  std::rethrow_exception( j.error );
 }

/*--------------------------------------------------------------------------*/

template< class F , class G >
void ThreadPool::invoke( F && f , G && g )
{
 if( f_slot.size() == 1 ) {
  f();
  g();
  return;
  }
 Enter e( *this );
 auto & d = f_slot[ e.slot() ]->deque;
 using Inv = InvokeTask< std::remove_reference_t< G > >;
 Inv k;
 k.run = &Inv::entry;
 k.g = &g;
 d.push( &k );
 f_event.notify();
 std::exception_ptr ef;
 try {
  f();
  }
 catch( ... ) {
  ef = std::current_exception();
  }
 Task * t = nullptr;
 if( const auto o = d.take() )
  t = *o;
 if( t == &k )
  Inv::entry( &k );  // not stolen: here
 else {
  if( t )  // a task of an enclosing call
   d.push( t );
  unsigned w = 0;
  while( ! k.done.load( std::memory_order_acquire ) )
   if( ! help( e.slot() ) )
    detail::spinPause( w );
  }
 if( ef )
  std::rethrow_exception( ef );
 if( k.error )
  std::rethrow_exception( k.error );
 }

/*--------------------------------------------------------------------------*/

template< class F >
void ThreadPool::run( std::size_t p , F && f )
{
 ADS_PRE( p <= f_slot.size() );
 detail::RunCaller caller;
 if( p <= 1 ) {
  if( p == 1 )
   f( 0 );
  return;
  }
 // checked at every level of the contracts, since the run would wait
 // forever for the workers that the enclosing call holds
 if( runNestedInACallOfThisPool() )
  detail::violated( "precondition" , "! runNestedInACallOfThisPool()" ,
		    __func__ ,
		    __FILE__ , __LINE__ );
 std::lock_guard< std::mutex > one( f_runOne );
 Enter e( *this );
 detail::FirstError error;
 detail::RunWitness witness( p );
 auto call = [ & ]( std::size_t i ) noexcept {
  try {
   if( witness.arrive() )
    f( i );
   }
  catch( ... ) {
   error.keep();
   }
  };
 using C = decltype( call );
 {
  std::lock_guard< std::mutex > g( f_runLock );
  f_runCall = []( void * c , std::size_t i ) {
   ( *static_cast< C * >( c ) )( i );
   };
  f_runCtx = &call;
  f_runNext = 1;
  f_runN = p;
  f_runDone.store( 0 , std::memory_order_relaxed );
  f_runOpen.store( true , std::memory_order_release );
  }
 f_event.notify();
 call( 0 );
 // the witness failed: the calls not claimed yet are not made
 std::size_t n = p;
 if( witness.failed() ) {
  std::lock_guard< std::mutex > g( f_runLock );
  f_runOpen.store( false , std::memory_order_relaxed );
  n = f_runNext;
  }
 unsigned k = 0;
 while( f_runDone.load( std::memory_order_acquire ) != n - 1 )
  if( ! help( e.slot() ) )
   detail::spinPause( k );
 witness.check();
 error.rethrow();
 }

/*--------------------------------------------------------------------------*/

}  // end( namespace ADS )

/*--------------------------------------------------------------------------*/
/*------------------------ End File ThreadPool.tpp -------------------------*/
/*--------------------------------------------------------------------------*/
