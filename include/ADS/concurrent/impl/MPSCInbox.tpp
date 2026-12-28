/*--------------------------------------------------------------------------*/
/*--------------------------- File MPSCInbox.tpp ---------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * The operations of MPSCInbox [see MPSCInbox.h], with their contracts.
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

namespace detail
{

// the indices of the threads are in the namespace of the place of the state
// of the runtime [see Runtime.h]
ADS_CONFIG_BEGIN( shared_runtime , ADS_SHARED_RUNTIME )

/// the indices of the threads that push into the inboxes: the next one
/// never given out and those given back, under a lock taken once per thread
struct InboxIndices
{
 std::mutex m;                     ///< the lock
 std::size_t next = 0;             ///< the first index never given out
 std::vector< std::size_t > free;  ///< the indices given back
 };

/// the indices, never destroyed, since a thread may end after the statics:
/// those of the process in `ADS::runtime` with `ADS_SHARED_RUNTIME`
inline InboxIndices & inboxIndices( void )
{
 if constexpr( runtime::kShared ) {
  static InboxIndices & r =
    runtime::processWide< InboxIndices >( "ADS::detail::InboxIndices" );
  return( r );
  }
 else {
  static InboxIndices * r = new InboxIndices;
  return( *r );
  }
 }

/// a new index, the smallest given back if any; the lock orders the pushes
/// of the thread that gave it back before those of the thread that takes it
ADS_LEVEL_TAG inline std::size_t inboxTakeIndex( void )
{
 InboxIndices & r = inboxIndices();
 std::lock_guard< std::mutex > g( r.m );
 if( r.free.empty() ) {
  ADS_PRE( r.next < ( std::size_t( 1 ) << 16 ) );
  return( r.next++ );
  }
 const auto i = std::min_element( r.free.begin() , r.free.end() );
 const std::size_t t = *i;
 *i = r.free.back();
 r.free.pop_back();
 return( t );
 }

/// the index of the running thread, none until its first push, when the
/// state is in the headers
inline thread_local std::size_t t_inboxIndex = std::size_t( -1 );
/// whether the index of the running thread has been given back, when the
/// state is in the headers
inline thread_local bool t_inboxGone = false;

/// the index of the running thread, given back when the thread ends
class InboxTicket
{
 public:
 InboxTicket( void ) : f_index( inboxTakeIndex() ) { }

 ~InboxTicket() {
  t_inboxIndex = std::size_t( -1 );
  t_inboxGone = true;
  InboxIndices & r = inboxIndices();
  std::lock_guard< std::mutex > g( r.m );
  r.free.push_back( f_index );
  }

 InboxTicket( const InboxTicket & ) = delete;
 InboxTicket & operator=( const InboxTicket & ) = delete;

 [[nodiscard]] std::size_t index( void ) const { return( f_index ); }

 private:
 std::size_t f_index;
 };

/// the index of the running thread, taken at its first call; a thread whose
/// index was given back takes one that it keeps; in the state of the thread
/// in `ADS::runtime` with `ADS_SHARED_RUNTIME`, given back when the thread
/// ends
inline std::size_t inboxIndex( void )
{
 if constexpr( runtime::kShared ) {
  runtime::ThreadState & t = runtime::here();
  if( t.inboxIndex == std::size_t( -1 ) ) [[unlikely]] {
   t.inboxIndex = inboxTakeIndex();
   if( ! t.inboxGone )
    runtime::atThreadExit(
      []( void * ) {
       runtime::ThreadState & e = runtime::threadState();
       const std::size_t i = e.inboxIndex;
       e.inboxIndex = std::size_t( -1 );
       e.inboxGone = true;
       InboxIndices & r = inboxIndices();
       std::lock_guard< std::mutex > g( r.m );
       r.free.push_back( i );
       } ,
      nullptr );
   }
  return( t.inboxIndex );
  }
 else {
  if( t_inboxIndex == std::size_t( -1 ) ) [[unlikely]] {
   if( t_inboxGone )
    t_inboxIndex = inboxTakeIndex();
   else {
    static thread_local InboxTicket k;
    t_inboxIndex = k.index();
    }
   }
  return( t_inboxIndex );
  }
 }

ADS_CONFIG_END

}  // end( namespace detail )

/*--------------------------------------------------------------------------*/

template< class T , std::size_t B >
typename MPSCInbox< T , B >::Lane * MPSCInbox< T , B >::lane( std::size_t t )
{
 auto & d = f_dir[ t / kChunk ];
 std::atomic< Lane * > * c = d.load( std::memory_order_acquire );
 if( ! c ) [[unlikely]] {  // a new chunk, unless another thread put one
  auto * n = new std::atomic< Lane * >[ kChunk ] { };
  if( d.compare_exchange_strong( c , n , std::memory_order_acq_rel ,
				 std::memory_order_acquire ) )
   c = n;
  else
   delete[] n;
  }
 // only the threads of the index t write the place, one after the other
 Lane * l = c[ t % kChunk ].load( std::memory_order_relaxed );
 if( ! l ) [[unlikely]] {
  l = new Lane;
  c[ t % kChunk ].store( l , std::memory_order_relaxed );
  l->nextLane = f_lanes.load( std::memory_order_relaxed );
  while( ! f_lanes.compare_exchange_weak(
    l->nextLane , l , std::memory_order_release ,
    std::memory_order_relaxed ) ) {
   }
  }
 return( l );
 }

template< class T , std::size_t B >
typename MPSCInbox< T , B >::Block * MPSCInbox< T , B >::fresh( Lane & l )
{
 Block * n = l.spare;
 if( ! n )
  n = l.given.exchange( nullptr , std::memory_order_acquire );
 if( n ) {
  l.spare = n->spare;
  n->next.store( nullptr , std::memory_order_relaxed );
  return( n );
  }
 return( new Block );
 }

template< class T , std::size_t B >
void MPSCInbox< T , B >::giveBack( Lane & l , Block * b )
{
 b->spare = l.given.load( std::memory_order_relaxed );
 while( ! l.given.compare_exchange_weak(
   b->spare , b , std::memory_order_release , std::memory_order_relaxed ) ) {
  }
 }

template< class T , std::size_t B >
template< class F >
void MPSCInbox< T , B >::drain( Lane & l , std::size_t s , F && f )
{
 Block * b = l.out;
 // the count of the messages taken is gb + h, gb that of those before b
 std::size_t h = l.at , gb = l.got - h;
 // the state of the consumer committed also when f throws: the message
 // handed to f consumed, as those before it, the others left
 detail::CommitGuard commit( [ & ] {
  l.out = b;
  l.at = h;
  l.got = gb + h;
  } );
 while( gb + h < s ) {
  if( h == B ) {  // all taken: the next block, linked before its messages
   Block * o = b;
   b = b->next.load( std::memory_order_acquire );
   gb += B;
   h = 0;
   giveBack( l , o );  // after the consumer has left it
   }
  const std::size_t e = std::min( B , s - gb );
  while( h < e ) {
   T * v = b->at( h );
   ++h;
   detail::CommitGuard kill( [ v ] { v->~T(); } );
   f( *v );
   }
  }
 }

template< class T , std::size_t B >
template< bool Arm , class F >
void MPSCInbox< T , B >::takeAll( F && f )
{
 bool waited = false;  // at most one wait for a batch per take
 for( Lane * l = f_lanes.load( std::memory_order_acquire ) ; l ;
      l = l->nextLane ) {
  std::size_t s = l->sent.load( std::memory_order_seq_cst );
  if( l->streaming && ( s - l->got < want ) && ! waited ) {
   // a few messages, and the last take found some: the producer writes
   // on, and the consumer waits a moment for a batch rather than take
   // from it the lines it is writing at each message
   waited = true;
   for( int i = 0 ; i < pauses ; ++i )
    detail::spinPause();
   s = l->sent.load( std::memory_order_seq_cst );
   }
  const std::size_t before = l->got;
  drain( *l , s , f );
  if constexpr( Arm )
   if( ! l->idle.load( std::memory_order_seq_cst ) ) {
    // found empty by a consumer about to sleep: the flag first, then a
    // last look, so that a message sent meanwhile is either seen here or
    // makes its producer notify
    l->idle.store( true , std::memory_order_seq_cst );
    drain( *l , l->sent.load( std::memory_order_seq_cst ) , f );
    }
  l->streaming = l->got > before;
  }
 }

template< class T , std::size_t B >
void MPSCInbox< T , B >::waitFill(
  std::vector< T > & v , bool timed ,
  std::chrono::steady_clock::time_point deadline )
{
 auto look = [ & ] {
  takeInto( v );
  return( ! v.empty() );
  };
 // the looks of EventCount::await(), the flags raised only by the last
 // look before the sleep, after the announcement [see EventCount.h]
 if( look() || closed() )
  return;
 using Clock = std::chrono::steady_clock;
 const auto end = std::min(
   deadline , Clock::now() + std::chrono::duration_cast< Clock::duration >(
			      std::chrono::nanoseconds( kWaitSpin ) ) );
 for( unsigned i = 1 ; ; ++i ) {  // the clock every 64 looks
  detail::spinPause();
  if( look() || closed() )
   return;
  if( ( ( i & 63 ) == 0 ) && ( std::chrono::steady_clock::now() >= end ) )
   break;
  }
 for( ; ; ) {
  const EventCount::Key k = f_wait.prepareWait();
  {
   detail::CommitGuard cancel( [ & ] { f_wait.cancelWait( k ); } );
   takeAll< true >( [ & ]( T & x ) { v.push_back( std::move( x ) ); } );
   // the flag of the close read after the announcement: a close() that
   // comes later in the order S sees the waiter and wakes it
   if( ( ! v.empty() ) || f_closed.load( std::memory_order_seq_cst ) ||
       ( timed && ( std::chrono::steady_clock::now() >= deadline ) ) )
    return;
   cancel.dismiss();
   }
  if( timed ) {
   if( ! f_wait.commitWaitFor( k , deadline ) ) {
    f_wait.cancelWait( k );
    look();
    return;
    }
   }
  else
   f_wait.commitWait( k );
  if( look() || closed() )
   return;
  }
 }

template< class T , std::size_t B >
std::vector< T > MPSCInbox< T , B >::waitTake( void )
{
 std::vector< T > v;
 waitFill( v , false , std::chrono::steady_clock::time_point::max() );
 return( v );
 }

/*--------------------------------------------------------------------------*/

template< class T , std::size_t B >
MPSCInbox< T , B >::~MPSCInbox()
{
 for( auto & c : f_dir )
  delete[] c.load( std::memory_order_acquire );
 for( Lane * l = f_lanes.load( std::memory_order_acquire ) ; l ; ) {
  drain( *l , l->sent.load( std::memory_order_acquire ) , []( T & ) { } );
  for( Block * b = l->out ; b ; ) {
   Block * n = b->next.load( std::memory_order_acquire );
   delete b;
   b = n;
   }
  for( Block * s : { l->spare , l->given.load( std::memory_order_acquire ) } )
   while( s ) {
    Block * n = s->spare;
    delete s;
    s = n;
    }
  Lane * n = l->nextLane;
  delete l;
  l = n;
  }
 }

template< class T , std::size_t B >
void MPSCInbox< T , B >::push( T v )
{
 Lane & l = *lane( detail::inboxIndex() );
 Block * b = l.in;
 std::size_t p = l.pos;
 if( p == B ) [[unlikely]] {  // full: a block given back, or a new one,
  Block * n = fresh( l );     // linked after it
  b->next.store( n , std::memory_order_release );
  l.in = b = n;
  l.pos = p = 0;  // the place of the new block, also if the copy throws
  }
 ::new( b->slot( p ) ) T( std::move( v ) );
 l.pos = p + 1;
 // the count and the flag both sequentially consistent: a consumer that
 // raised the flag and then missed this message is seen here
 l.sent.store( l.sent.load( std::memory_order_relaxed ) + 1 ,
	       std::memory_order_seq_cst );
 if( l.idle.load( std::memory_order_seq_cst ) ) {
  l.idle.store( false , std::memory_order_seq_cst );
  f_wait.notify();
  }
 }

template< class T , std::size_t B >
std::size_t MPSCInbox< T , B >::takeInto( std::vector< T > & out )
{
 const std::size_t before = out.size();
 takeAll< false >( [ & ]( T & v ) { out.push_back( std::move( v ) ); } );
 return( out.size() - before );
 }

template< class T , std::size_t B >
template< class F >
std::size_t MPSCInbox< T , B >::consume( F && f )
{
 std::size_t n = 0;
 takeAll< false >( [ & ]( T & v ) {
  ++n;
  f( std::move( v ) );
  } );
 return( n );
 }

template< class T , std::size_t B >
std::vector< T > MPSCInbox< T , B >::take( void )
{
 std::vector< T > out;
 takeInto( out );
 return( out );
 }

template< class T , std::size_t B >
bool MPSCInbox< T , B >::empty( void ) const
{
 for( Lane * l = f_lanes.load( std::memory_order_acquire ) ; l ;
      l = l->nextLane )
  if( l->sent.load( std::memory_order_acquire ) != l->got )
   return( false );
 return( true );
 }

/*--------------------------------------------------------------------------*/

}  // end( namespace ADS )

/*--------------------------------------------------------------------------*/
/*------------------------- End File MPSCInbox.tpp -------------------------*/
/*--------------------------------------------------------------------------*/
