/*--------------------------------------------------------------------------*/
/*-------------------------- File ThreadPool.tpp ---------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * The operations of ThreadPool [see ThreadPool.h]: the workers, the jobs of
 * bulk(), the tasks of invoke() and the list of the groups of tasks.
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

/// the slot of the caller for the time of a call: that of the pool on its
/// stack, else the p-th, waited for only by a thread in no call of any pool
/// and held by no scope, and taken if free by the others; none if not
/// taken, and then bulk() and invoke() make their calls on the caller while
/// run() is refused (the rules of the locks, see ThreadPool.h)
class ThreadPool::Enter
{
 public:
 explicit Enter( ThreadPool & p ) : f_pool( p ) {
  Self & st = ThreadPool::top();
  if( st.pool == &p ) {  // the pool on top, the usual case
   f_slot = st.slot;
   return;
   }
  // in no call of any pool: the p-th, one at a time, waited for only by
  // a thread that is the caller of no run of a team and held by no scope
  if( st.pool == nullptr ) {
   if( ! p.f_master.try_lock() ) {
    if( ! ThreadPool::waits() ) {  // no slot
     f_how = kNone;
     return;
     }
    p.f_master.lock();
    }
   f_how = kFirst;
   st.pool = &p;  // the empty stack has slot 0 and nothing below
   return;
   }
  inside();
  }

 ~Enter() {
  if( f_how == kFirst ) {
   top().pool = nullptr;
   f_pool.f_master.unlock();
   }
  else if( ( f_how == kBelow ) || ( f_how == kAbove ) ) {
   top() = f_saved;
   if( f_how == kAbove )
    f_pool.f_master.unlock();
   }
  }

 Enter( const Enter & ) = delete;
 Enter & operator=( const Enter & ) = delete;

 [[nodiscard]] std::size_t slot( void ) const { return( f_slot ); }

 /// true if the caller has no slot, and makes the calls by itself
 [[nodiscard]] bool none( void ) const { return( f_how == kNone ); }

 private:
 /// the entry of a thread inside a call of another pool, a rare path
 ADS_COLD_PATH void inside( void ) {
  if( const Self * s = f_pool.onStack() ) {  // below that call
   f_slot = s->slot;
   f_how = kBelow;
   }
  else {
   if( ! f_pool.f_master.try_lock() ) {  // held: no slot
    f_how = kNone;
    return;
    }
   f_how = kAbove;
   }
  Self & st = ThreadPool::top();
  f_saved = st;
  st = Self{ &f_pool , f_slot , &f_saved };
  }

 /// how the caller entered: the pool on top of its stack, the p-th taken
 /// on an empty stack, the pool found below, the p-th taken above another
 /// pool, or no slot
 enum How : unsigned char { kTop , kFirst , kBelow , kAbove , kNone };

 ThreadPool & f_pool;
 Self f_saved;  ///< the top before, for kBelow and kAbove
 std::size_t f_slot = 0;
 How f_how = kTop;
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
 /// the first error: held only to store it, never across a wait or a
 /// call of the user
 std::mutex lock;
 Team * team = nullptr;  ///< the team of the job, if any

 /// claims runs of calls until none is left: of
 /// \f$ \max\{ 1 , \lfloor r / ( 2 p ) \rfloor \} \f$ calls when
 /// \f$ r \f$ are left (the guided schedule)
 void work( void ) noexcept {
  work( []( std::size_t ) noexcept { } );
  }

 /// `work()`, with `grow( r )` called after each claim, \f$ r \f$ the
 /// calls left to claim (the caller of a job of a team, which widens it)
 template< class G >
 void work( G && grow ) noexcept {
  std::size_t i = next.load( std::memory_order_relaxed );
  for( ; ; ) {
   if( i >= n )
    return;
   const std::size_t k = std::max< std::size_t >( 1 , ( n - i ) / ( 2 * p ) );
   if( ! next.compare_exchange_weak( i , i + k , std::memory_order_relaxed ,
				     std::memory_order_relaxed ) )
    continue;
   grow( n - i - k );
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

 /// a token of a job of a team run by a thread: its share of the calls,
 /// then the token given back to the team, and the place to the job, the
 /// last access to the job
 static void teamEntry( Task * t ) noexcept {
  auto * j = static_cast< BulkJob * >( t );
  j->work();
  j->team->release( 1 );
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

inline ThreadPool::Task * ThreadPool::join( void ) noexcept
{
 std::uint64_t b = f_board.load( std::memory_order_acquire );
 while( ( b & kSeats ) != 0 ) {
  // the job read before the seat: a seat taken with the word b belongs to
  // the job published with b, since the board is published again only
  // after its holder withdraws it, which changes the word
  Task * const j = f_boardJob.load( std::memory_order_relaxed );
  if( f_board.compare_exchange_weak( b , b - 1 , std::memory_order_acquire ,
				     std::memory_order_acquire ) )
   return( j );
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
   // not a call of the run whose caller the thread may be: the mark of
   // the caller cleared for the task, and put back after it; the stack of
   // the pools is kept, since the thread still holds their places
   detail::RunCaller frame( false );
   t->run( t );
   return( true );
   }
  }
 // then a seat of the job on the board, as a token of a deque
 if( f_board.load( std::memory_order_relaxed ) & kSeats )
  if( Task * const j = join() ) {
   detail::RunCaller frame( false );
   j->run( j );
   return( true );
   }
 return( false );
 }

inline bool ThreadPool::claim( std::size_t s )
{
 std::size_t i;
 void ( *call )( void * , std::size_t );
 void * ctx;
 {
  std::lock_guard< std::mutex > g( f_runLock );
  if( ( ! f_runOpen.load( std::memory_order_relaxed ) ) ||
      ( f_runNext >= f_runN ) )
   return( false );
  // a worker reserved meanwhile makes its own call first
  if( f_slot[ s ]->state.load( std::memory_order_relaxed ) != kIdle )
   return( false );
  f_slot[ s ]->state.store( kBusy , std::memory_order_relaxed );
  i = f_runNext++;
  if( f_runNext == f_runN )
   f_runOpen.store( false , std::memory_order_relaxed );
  call = f_runCall;
  ctx = f_runCtx;
  }
 call( ctx , i );
 f_runDone.fetch_add( 1 , std::memory_order_release );
 f_slot[ s ]->state.store( kIdle , std::memory_order_release );
 return( true );
 }

inline bool ThreadPool::reserve( GangJob & j , std::size_t w )
{
 const std::size_t p = f_slot.size();
 std::size_t got = 0;
 {
  std::lock_guard< std::mutex > g( f_runLock );
  // the idle workers held, then each given its call, or all let go
  for( std::size_t s = 1 ; ( s < p ) && ( got < w ) ; ++s ) {
   std::uintptr_t e = kIdle;
   if( f_slot[ s ]->state.compare_exchange_strong(
	 e , kHeld , std::memory_order_acq_rel , std::memory_order_relaxed ) )
    ++got;
   }
  std::size_t i = 1;
  for( std::size_t s = 1 ; s < p ; ++s ) {
   Slot & t = *f_slot[ s ];
   if( t.state.load( std::memory_order_relaxed ) != kHeld )
    continue;
   if( got == w ) {
    t.index = i++;
    t.state.store( reinterpret_cast< std::uintptr_t >( &j ) ,
		   std::memory_order_release );
    }
   else
    t.state.store( kIdle , std::memory_order_release );
   }
  }
 if( got != w )
  return( false );
 f_event.notify();
 return( true );
 }

inline void ThreadPool::gangCall( std::size_t s )
{
 Slot & me = *f_slot[ s ];
 auto * const j =
   reinterpret_cast< GangJob * >( me.state.load( std::memory_order_acquire ) );
 const std::size_t i = me.index;
 me.state.store( kBusy , std::memory_order_relaxed );
 // a call not begun when the token is set is never made; the others see
 // the run they are in, so that a run of the same team in them is refused
 if( ( j->stop == nullptr ) || ! j->stop->stop_requested() ) {
  const detail::runtime::RunEntry here{ j->key , detail::runsTop() };
  detail::runsTop() = &here;
  j->call( j->ctx , i );
  detail::runsTop() = here.below;
  }
 // the last access to the run, which its caller may then end
 j->done.fetch_add( 1 , std::memory_order_release );
 me.state.store( kIdle , std::memory_order_release );
 }

inline std::size_t ThreadPool::park( std::size_t m )
{
 std::size_t got = 0;
 std::lock_guard< std::mutex > g( f_runLock );
 for( std::size_t s = 1 ; ( s < f_slot.size() ) && ( got < m ) ; ++s ) {
  std::uintptr_t e = kIdle;
  if( f_slot[ s ]->state.compare_exchange_strong(
	e , kParked , std::memory_order_acq_rel , std::memory_order_relaxed ) )
   ++got;
  }
 return( got );
 }

inline void ThreadPool::unpark( std::size_t m ) noexcept
{
 if( m == 0 )
  return;
 {
  std::lock_guard< std::mutex > g( f_runLock );
  // the parked workers are alike: any m of them go back to idle
  for( std::size_t s = 1 ; ( s < f_slot.size() ) && ( m > 0 ) ; ++s ) {
   std::uintptr_t e = kParked;
   if( f_slot[ s ]->state.compare_exchange_strong(
	 e , kIdle , std::memory_order_acq_rel , std::memory_order_relaxed ) )
    --m;
   }
  }
 f_event.notify();
 }

inline void ThreadPool::groupFilled( void * c ,
				     detail::TaskGroupCore * g ) noexcept
{
 auto & p = *static_cast< ThreadPool * >( c );
 g->f_prev = p.f_groupTail;
 g->f_next = nullptr;
 if( p.f_groupTail != nullptr )
  p.f_groupTail->f_next = g;
 else
  p.f_groupHead = g;
 p.f_groupTail = g;
 p.f_groupAny.store( true , std::memory_order_release );
 }

inline void ThreadPool::groupEmptied( void * c ,
				      detail::TaskGroupCore * g ) noexcept
{
 auto & p = *static_cast< ThreadPool * >( c );
 if( g->f_prev != nullptr )
  g->f_prev->f_next = g->f_next;
 else
  p.f_groupHead = g->f_next;
 if( g->f_next != nullptr )
  g->f_next->f_prev = g->f_prev;
 else
  p.f_groupTail = g->f_prev;
 g->f_prev = g->f_next = nullptr;
 p.f_groupAny.store( p.f_groupHead != nullptr , std::memory_order_release );
 }

inline bool ThreadPool::groupTask( void )
{
 detail::TaskGroupCore * g;
 detail::GroupTask * t;
 {
  std::lock_guard< std::mutex > l( f_groupLock );
  g = f_groupHead;
  if( g == nullptr )
   return( false );
  t = g->popLocked();  // the group out of the list if it has no task left
  if( ( f_groupHead == g ) && ( g->f_next != nullptr ) ) {  // then last
   f_groupHead = g->f_next;
   f_groupHead->f_prev = nullptr;
   g->f_prev = f_groupTail;
   g->f_next = nullptr;
   f_groupTail->f_next = g;
   f_groupTail = g;
   }
  }
 g->execute( t );  // the last access to the group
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
 Self & st = ThreadPool::top();
 const Self below = st;
 st = Self{ this , s , &below };
 Slot & me = *f_slot[ s ];  // idle from its construction
 // the longest gaps of the current window and of the one before
 const auto window = std::chrono::nanoseconds( 5 * f_maxSpin );
 std::int64_t cur = 0 , prev = 0;
 auto opened = clock::now();
 for( ; ; ) {
  Task * t = nullptr;
  bool mine = false , open = false , board = false , group = false ,
       parked = false;
  auto ready = [ & ] {
   // the call reserved for the worker first; while an admission holds
   // it, nothing else, and while a hold() parks it, a sleep
   const std::uintptr_t v = me.state.load( std::memory_order_acquire );
   if( v > kParked )
    return( mine = true );
   if( v == kHeld )
    return( false );
   if( v == kParked )
    return( parked = true );
   // a call of a run then: only an idle worker takes one
   if( ( open = f_runOpen.load( std::memory_order_acquire ) ) )
    return( true );
   // a seat of the job on the board, read on one line before the deques
   if( ( board =
	   ( f_board.load( std::memory_order_relaxed ) & kSeats ) != 0 ) )
    return( true );
   if( ( t = find( s ) ) != nullptr )
    return( true );
   // then a task of a group, which only an idle worker takes
   if( ( group = f_groupAny.load( std::memory_order_acquire ) ) )
    return( true );
   return( f_stop.load( std::memory_order_acquire ) );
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
  if( mine ) {
   gangCall( s );
   continue;
   }
  if( parked ) {  // asleep until the hold() ends, or the pool stops
   f_event.await(
     [ & ] {
      return( ( me.state.load( std::memory_order_acquire ) != kParked ) ||
	       f_stop.load( std::memory_order_acquire ) );
      } ,
     0 );
   if( me.state.load( std::memory_order_acquire ) == kParked )
    return;  // stopped while parked
   continue;
   }
  if( open ) {
   claim( s );
   continue;
   }
  // busy, unless an admission reserved the worker meanwhile: then the
  // task it took goes back on its deque, from which the thread that waits
  // for it, or another one, steals it
  std::uintptr_t idle = kIdle;
  if( t ) {
   if( ! me.state.compare_exchange_strong( idle , kBusy ,
					   std::memory_order_acq_rel ,
					   std::memory_order_relaxed ) ) {
    me.deque.push( t );
    continue;
    }
   t->run( t );
   me.state.store( kIdle , std::memory_order_release );
   continue;
   }
  if( board ) {  // the seats taken meanwhile, if none is left
   if( ! me.state.compare_exchange_strong(
	 idle , kBusy , std::memory_order_acq_rel ,
	 std::memory_order_relaxed ) )
    continue;
   if( Task * const j = join() )
    j->run( j );
   me.state.store( kIdle , std::memory_order_release );
   continue;
   }
  if( group ) {  // taken meanwhile by another thread, if none is found
   if( ! me.state.compare_exchange_strong(
	 idle , kBusy , std::memory_order_acq_rel ,
	 std::memory_order_relaxed ) )
    continue;
   groupTask();
   me.state.store( kIdle , std::memory_order_release );
   continue;
   }
  return;  // stopped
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
 spread( n , f , std::min( p - 1 , n - 1 ) );
 }

template< class F , bool kTeam >
void ThreadPool::spread( std::size_t n , F & f , std::size_t h , Team * team )
{
 Enter e( *this );
 if( e.none() ) {
  if constexpr( kTeam )
   team->release( h );
  for( std::size_t i = 0 ; i < n ; ++i )
   f( i );
  return;
  }
 auto & d = f_slot[ e.slot() ]->deque;
 using Job = BulkJob< F >;
 Job j;
 j.f = &f;
 j.n = n;
 if constexpr( kTeam ) {
  j.run = &Job::teamEntry;
  j.team = team;
  // the runs of the guided schedule on the threads that the job may reach
  // by widening, the h + 1 that it has when h = q - 1
  j.p = std::min( team->f_q , n );
  }
 else {
  j.run = &Job::entry;
  // the runs of the guided schedule on the h + 1 threads of the job, the
  // same as on all the p threads when h = min{ p - 1 , n - 1 }, since then
  // n < p gives runs of one call either way
  j.p = h + 1;
  }
 j.out.store( h , std::memory_order_relaxed );
 // the h seats of j on the board, if no other job holds it (a job nested
 // in a call of this one, or of another caller): the idle workers read
 // one word instead of looking through the deques; else the h tokens on
 // the deque, whose room is made first, so that a doubling that throws
 // leaves no token of j, which lives in this frame, in the deque
 std::uint64_t b = f_board.load( std::memory_order_relaxed );
 const std::uint64_t next =
   ( ( b & ~kSeats ) + ( kSeats + 1 ) ) & ~( kBoardHeld | kSeats );
 const bool board =
   ( h > 0 ) && ( h <= kSeats ) && ( ( b & kBoardHeld ) == 0 ) &&
   f_board.compare_exchange_strong( b , next | kBoardHeld ,
				    std::memory_order_relaxed );
 if( board ) {
  f_boardJob.store( &j , std::memory_order_relaxed );
  f_board.store( next | kBoardHeld | h , std::memory_order_release );
  }
 else if( h > 0 ) {
  if constexpr( kTeam ) {
   try {
    d.reserve( h );
    }
   catch( ... ) {  // the tokens of the team back, none pushed
    team->release( h );
    throw;
    }
   }
  else
   d.reserve( h );
  for( std::size_t k = 0 ; k < h ; ++k )
   d.push( &j );
  }
 if( h > 0 )
  f_event.notify();
 std::size_t placed = h;  // the places of j given out
 if constexpr( kTeam ) {
  // between its claims the caller gives out more places, as many tokens of
  // the team as it finds free, up to the calls left and to q - 1 places not
  // returned: on the board if j holds it, by a compare-and-swap that adds
  // seats (the word keeps the number of its publication), else on the
  // bottom of the deque, above the tokens of j not stolen
  auto widen = [ & ]( std::size_t r ) noexcept {
   const std::size_t live = j.out.load( std::memory_order_relaxed );
   const std::size_t want = std::min( r , team->f_q - 1 );
   if( want <= live )
    return;
   const std::size_t k = team->reserve( want - live );
   if( k == 0 )
    return;
   j.out.fetch_add( k , std::memory_order_relaxed );
   bool given = true;
   if( board ) {
    std::uint64_t w = f_board.load( std::memory_order_relaxed );
    do
     given = ( w & kSeats ) + k <= kSeats;
    while( given && ! f_board.compare_exchange_weak(
		      w , w + k , std::memory_order_release ,
		      std::memory_order_relaxed ) );
    }
   else {
    try {
     d.reserve( k );
     }
    catch( ... ) {  // no room: no place given out
     given = false;
     }
    if( given )
     for( std::size_t c = 0 ; c < k ; ++c )
      d.push( &j );
    }
   if( ! given ) {
    j.out.fetch_sub( k , std::memory_order_relaxed );
    team->release( k );
    return;
    }
   placed += k;
   f_event.notify();
   };
  // the test of the tokens inlined in the claims
  j.work( [ & ]( std::size_t r ) noexcept {
   if( ( r > 0 ) && ! team->full() )
    widen( r );
   } );
  }
 else
  j.work();
 std::size_t back = 0;
 if( board )  // the board withdrawn with the seats nobody took
  back = std::size_t( f_board.exchange( next , std::memory_order_acq_rel ) &
		      kSeats );
 else  // the tokens nobody stole, from the bottom of the deque; below
  while( back < placed ) {  // them only the tasks of the enclosing calls
   auto t = d.take();
   if( ! t )
    break;
   if( *t != &j ) {
    d.push( *t );
    break;
    }
   ++back;
   }
 if( back > 0 ) {
  j.out.fetch_sub( back , std::memory_order_relaxed );
  if constexpr( kTeam )
   team->release( back );
  }
 // the places taken, waited for: by running the tasks that the caller
 // steals, or, in an IsolationScope, by pauses alone
 if( j.out.load( std::memory_order_acquire ) != 0 ) {
  const bool isolated = detail::isolatedMark();
  unsigned k = 0;
  do
   if( isolated || ! help( e.slot() ) )
    detail::spinPause( k );
  while( j.out.load( std::memory_order_acquire ) != 0 );
  }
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
 if( e.none() ) {
  f();
  g();
  return;
  }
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
  // g stolen, waited for by stealing tasks, or by pauses alone in an
  // IsolationScope
  if( ! k.done.load( std::memory_order_acquire ) ) {
   const bool isolated = detail::isolatedMark();
   unsigned w = 0;
   do
    if( isolated || ! help( e.slot() ) )
     detail::spinPause( w );
   while( ! k.done.load( std::memory_order_acquire ) );
   }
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
 // a thread inside a call of another pool, the caller of a run of a team
 // or a thread held by a scope waits for no mutex: the calls of a run may
 // wait for each other, so that they cannot be made on it
 if( unheld() )
  f_runOne.lock();
 else if( ! f_runOne.try_lock() )
  busy( __FILE__ , __LINE__ );
 std::lock_guard< std::mutex > one( f_runOne , std::adopt_lock );
 Enter e( *this );
 if( e.none() )
  busy( __FILE__ , __LINE__ );
 detail::FirstError error;
 detail::RunWitness< ADS_CONTRACTS > witness( p );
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
 // the witness failed: the calls not claimed yet are not made (below the
 // level 3 a call of a unit at the level 3 may fail it later, and then the
 // calls are claimed by the workers once idle and make no body)
 std::size_t n = p;
 if( witness.failed() ) {
  std::lock_guard< std::mutex > g( f_runLock );
  f_runOpen.store( false , std::memory_order_relaxed );
  n = f_runNext;
  }
 // the calls of the workers waited for by stealing tasks, or by pauses
 // alone in an IsolationScope
 const bool isolated = detail::isolatedMark();
 unsigned k = 0;
 while( f_runDone.load( std::memory_order_acquire ) != n - 1 )
  if( isolated || ! help( e.slot() ) )
   detail::spinPause( k );
 witness.check();
 error.rethrow();
 }

template< class F >
std::size_t ThreadPool::gang( std::mutex & one , const void * key ,
			      std::size_t p , F & f , Gang how ,
			      const std::stop_token & token )
{
 if( token.stop_requested() )
  return( 0 );
 detail::RunCaller caller;
 if( p <= 1 ) {
  if( p == 1 )
   f( std::size_t( 0 ) , std::size_t( 1 ) );
  return( p );
  }
 // the refusals: by a throw at every level of the contracts for run(),
 // by no call or by the call f( 0 , 1 ) for the others, made once the
 // locks taken are released
 auto refuse = [ & ]( const char * cond ) -> bool {
  if( how == Gang::kWait )
   detail::violated( "precondition" , cond , "run" , __FILE__ , __LINE__ );
  return( false );
  };
 const bool waits = ( how == Gang::kWait ) && unheld();
 auto body = [ & ]( void ) -> bool {
  // a run of the team inside its own run, or of the pool inside a call of
  // the pool, would wait forever for itself
  if( inRun( key ) || ( ( key == static_cast< const void * >( this ) ) &&
			( onStack() != nullptr ) ) )
   return( refuse( "! runNestedInARunOfTheTeam()" ) );
  if( waits )
   one.lock();
  else if( ! one.try_lock() )
   return( refuse( "no run of the team open, for a caller inside a call "
		    "of a pool, of a run of a team, or held" ) );
  std::lock_guard< std::mutex > g( one , std::adopt_lock );
  detail::FirstError error;
  // the witness, whose wait ends with no body once the token is set
  const std::stop_token * const stop =
    token.stop_possible() ? &token : nullptr;
  detail::RunWitness< ADS_CONTRACTS > witness( p , stop );
  auto call = [ & ]( std::size_t i ) noexcept {
   try {
    if( witness.arrive() )
     f( i , p );
    }
   catch( ... ) {
    error.keep();
    }
   };
  using C = decltype( call );
  GangJob j;
  j.call = []( void * c , std::size_t i ) {
   ( *static_cast< C * >( c ) )( i );
   };
  j.ctx = &call;
  j.stop = stop;
  j.key = key;
  // p - 1 workers idle at once, waited for only by a thread that holds
  // nothing of any pool
  for( unsigned k = 0 ; ! reserve( j , p - 1 ) ; detail::longPause( k ) )
   if( ! waits )
    return( refuse( "p - 1 idle workers, for a caller inside a call of a "
		     "pool, of a run of a team, or held" ) );
  // the caller of the run, seen by the runs of the team nested in f( 0 )
  const detail::runtime::RunEntry here{ key , detail::runsTop() };
  struct Pop
  {
   const detail::runtime::RunEntry & e;
   ~Pop() { detail::runsTop() = e.below; }
   } pop{ here };
  detail::runsTop() = &here;
  // the slot of the caller, if it holds one, on which it helps while it
  // waits unless an IsolationScope isolates its waits; a thread outside
  // the pool waits without one
  const Self * const s = detail::isolatedMark() ? nullptr : onStack();
  call( 0 );
  unsigned k = 0;
  while( j.done.load( std::memory_order_acquire ) != p - 1 )
   if( ( s == nullptr ) || ! help( s->slot ) )
    detail::longPause( k );
  witness.check();
  error.rethrow();
  return( true );
  };
 if( body() )
  return( p );
 if( how != Gang::kAlone )
  return( 0 );
 f( std::size_t( 0 ) , std::size_t( 1 ) );
 return( 1 );
 }

template< class F >
bool ThreadPool::try_run( std::size_t p , F && f , std::stop_token token )
{
 ADS_PRE( p <= f_slot.size() );
 auto g = [ & ]( std::size_t i , std::size_t ) { f( i ); };
 return( gang( f_runOne , this , p , g , Gang::kRefuse , token ) == p );
 }

template< class F >
std::size_t ThreadPool::run_upto( std::size_t p , F && f , RunFallback how ,
				  std::stop_token token )
{
 ADS_PRE( p <= f_slot.size() );
 return( gang( f_runOne , this , p , f ,
		how == RunFallback::alone ? Gang::kAlone : Gang::kRefuse ,
		token ) );
 }

inline ThreadPool::Team ThreadPool::split( std::size_t q )
{
 return( Team( *this , q ) );
 }

/// the workers parked by hold() let go at its end, also when f throws, and
/// the tokens of its team given back
class ThreadPool::Unpark
{
 public:
 Unpark( ThreadPool & p , std::size_t g , Team * t ) noexcept
     : f_pool( p ) , f_g( g ) , f_team( t ) { }
 Unpark( const Unpark & ) = delete;
 Unpark & operator=( const Unpark & ) = delete;
 ~Unpark() {
  f_pool.unpark( f_g );
  if( ( f_team != nullptr ) && ( f_g > 0 ) )
   f_team->release( f_g );
  }

 /// the workers parked
 [[nodiscard]] std::size_t parked( void ) const { return( f_g ); }

 private:
 ThreadPool & f_pool;
 std::size_t f_g;
 Team * f_team;
 };

template< class F >
std::invoke_result_t< F & , std::size_t > ThreadPool::hold( std::size_t k ,
							   F && f )
{
 ADS_PRE( k >= 1 );
 const Unpark back( *this , k > 1 ? park( k - 1 ) : 0 , nullptr );
 return( f( back.parked() + 1 ) );
 }

/*--------------------------------------------------------------------------*/

template< class F >
void ThreadPool::Team::bulk( std::size_t n , F && f )
{
 if( n == 0 )
  return;
 const bool alone =
   ( n == 1 ) || ( f_q == 1 ) || ( f_pool.concurrency() == 1 );
 const std::size_t h = alone ? 0 : reserve( n - 1 );
 // with no token free, a job of no place, which widens when tokens come
 // back, only for a caller on a slot of the pool, which waits for no mutex
 // to enter it; the others make the calls alone
 if( ( h == 0 ) && ( alone || ( f_pool.onStack() == nullptr ) ) ) {
  for( std::size_t i = 0 ; i < n ; ++i )
   f( i );
  return;
  }
 // each token given back by the thread that runs it, or by spread()
 f_pool.template spread< std::remove_reference_t< F > , true >( n , f , h ,
								this );
 }

template< class F , class G >
void ThreadPool::Team::invoke( F && f , G && g )
{
 if( ( f_pool.concurrency() == 1 ) || ( reserve( 1 ) == 0 ) ) {
  f();
  g();
  return;
  }
 Tokens back( *this , 1 );
 f_pool.invoke( f , g );
 }

template< class F >
void ThreadPool::Team::run( std::size_t p , F && f )
{
 ADS_PRE( p <= f_q );
 auto g = [ & ]( std::size_t i , std::size_t ) { f( i ); };
 f_pool.gang( f_runOne , this , p , g , Gang::kWait , std::stop_token() );
 }

template< class F >
bool ThreadPool::Team::try_run( std::size_t p , F && f ,
				std::stop_token token )
{
 ADS_PRE( p <= f_q );
 auto g = [ & ]( std::size_t i , std::size_t ) { f( i ); };
 return( f_pool.gang( f_runOne , this , p , g , Gang::kRefuse , token ) == p );
 }

template< class F >
std::size_t ThreadPool::Team::run_upto( std::size_t p , F && f ,
					RunFallback how ,
					std::stop_token token )
{
 ADS_PRE( p <= f_q );
 return( f_pool.gang(
   f_runOne , this , p , f ,
   how == RunFallback::alone ? Gang::kAlone : Gang::kRefuse , token ) );
 }

template< class F >
std::invoke_result_t< F & ,
		      std::size_t > ThreadPool::Team::hold( std::size_t k ,
								 F && f )
{
 ADS_PRE( k >= 1 );
 // the tokens first, then as many workers as can be parked, the tokens
 // left over given back at once
 const std::size_t t = k > 1 ? reserve( k - 1 ) : 0;
 const std::size_t g = t > 0 ? f_pool.park( t ) : 0;
 if( g < t )
  release( t - g );
 const Unpark back( f_pool , g , this );
 return( f( g + 1 ) );
 }

/*--------------------------------------------------------------------------*/

inline ThreadPool::Team::task_group::task_group( Team & team )
    : f_team( team ) ,
      f_carried( ( team.f_q > 1 ) && ( team.f_pool.concurrency() > 1 ) ) ,
      f_carrier( team.f_pool.groupHost( f_carried ) ) ,
      f_core( team.f_pool.groupHost( false ) )
{ }

inline void ThreadPool::Team::task_group::ticket( void )
{
 // a carrier only with a token of the team, taken before it is handed
 if( ( ! f_carried ) || f_team.full() || ( f_team.reserve( 1 ) == 0 ) )
  return;
 Lease l( &f_team );
 try {
  f_carrier.push( [ this , l = std::move( l ) ]() mutable { carry( l ); } );
  }
 catch( ... ) {  // no memory: the token back, the task left to the wait
  return;
  }
 f_team.f_pool.f_event.notify();
 }

inline void ThreadPool::Team::task_group::carry( Lease & l )
{
 for( ; ; ) {
  while( f_core.runOne() ) {
   }
  // the token back, then a last look: a task handed meanwhile either is
  // seen here or finds the token free at its run()
  l.drop();
  if( ( ! f_core.queued() ) || ! l.retake( f_team ) )
   return;
  }
 }

/*--------------------------------------------------------------------------*/

}  // end( namespace ADS )

/*--------------------------------------------------------------------------*/
/*------------------------ End File ThreadPool.tpp -------------------------*/
/*--------------------------------------------------------------------------*/
