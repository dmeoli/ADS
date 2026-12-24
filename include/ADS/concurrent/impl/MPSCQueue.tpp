/*--------------------------------------------------------------------------*/
/*--------------------------- File MPSCQueue.tpp ---------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * The operations of MPSCQueue [see MPSCQueue.h], with their contracts.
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

template< class T , std::size_t B >
MPSCQueue< T , B >::~MPSCQueue()
{
 for( Lane * l = f_lanes.load( std::memory_order_acquire ) ; l ; ) {
  std::size_t h = l->at;  // the items left, the blocks
  for( Block * b = l->out ; b ; h = 0 ) {
   const std::size_t f = b->filled.load( std::memory_order_acquire );
   for( ; h < f ; ++h )
    b->at( h )->~T();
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
typename MPSCQueue< T , B >::Producer MPSCQueue< T , B >::producer( void )
{
 Lane * l = new Lane( &f_wait );
 l->nextLane = f_lanes.load( std::memory_order_relaxed );
 while( ! f_lanes.compare_exchange_weak(
   l->nextLane , l , std::memory_order_release ,
   std::memory_order_relaxed ) ) {
  }
 return( Producer( l ) );
 }

template< class T , std::size_t B >
typename MPSCQueue< T , B >::Block * MPSCQueue< T , B >::fresh( Lane * l )
{
 Block * n = l->spare;
 if( ! n )
  n = l->given.exchange( nullptr , std::memory_order_acquire );
 if( ! n )
  return( new Block );
 l->spare = n->spare;
 n->filled.store( 0 , std::memory_order_relaxed );
 n->next.store( nullptr , std::memory_order_relaxed );
 return( n );
 }

template< class T , std::size_t B >
template< class... Args >
void MPSCQueue< T , B >::Producer::emplace( Args &&... args )
{
 ADS_PRE( f_lane != nullptr );
 Lane * l = f_lane;
 Block * b = l->in;
 std::size_t p = b->filled.load( std::memory_order_relaxed );  // its own
 if( p == B ) [[unlikely]] {  // full: a block given back, or
  Block * n = fresh( l );     // a new one, linked after it
  b->next.store( n , std::memory_order_release );
  l->in = b = n;
  p = 0;
  }
 ::new( b->slot( p ) ) T( std::forward< Args >( args )... );
 b->filled.store( p + 1 , std::memory_order_release );
 }

template< class T , std::size_t B >
template< class It >
void MPSCQueue< T , B >::Producer::pushMany( It first , std::size_t n )
{
 ADS_PRE( f_lane != nullptr );
 if( n == 0 )
  return;
 Lane * l = f_lane;
 Block * const b = l->in;
 const std::size_t p = b->filled.load( std::memory_order_relaxed );
 // the blocks past b, linked to it only once the items are made, and
 // back to the spares of the lane if a copy or an allocation throws
 Block * head = nullptr , * tail = nullptr;
 detail::CommitGuard spare( [ & ] {
  for( Block * x = head ; x ; ) {
   Block * y = x->next.load( std::memory_order_relaxed );
   x->spare = l->spare;
   l->spare = x;
   x = y;
   }
  } );
 for( std::size_t room = B - p ; room < n ; room += B ) {
  Block * x = fresh( l );
  if( tail )
   tail->next.store( x , std::memory_order_relaxed );
  else
   head = x;
  tail = x;
  }
 // the items made in order, from the place p of b on; those made are
 // destroyed if a copy throws
 std::size_t made = 0;
 detail::CommitGuard unmake( [ & ] {
  Block * c = b;
  for( std::size_t j = 0 , q = p ; j < made ; ++j , ++q ) {
   if( q == B ) {
    c = ( c == b ) ? head : c->next.load( std::memory_order_relaxed );
    q = 0;
    }
   c->at( q )->~T();
   }
  } );
 Block * c = b;
 std::size_t q = p;
 for( ; made < n ; ++made , ++q , ++first ) {
  if( q == B ) {
   if( c != b )  // full: published below
    c->filled.store( B , std::memory_order_relaxed );
   c = ( c == b ) ? head : c->next.load( std::memory_order_relaxed );
   q = 0;
   }
  ::new( c->slot( q ) ) T( *first );
  }
 unmake.dismiss();
 spare.dismiss();
 // the counts of the new blocks, then their link, which the consumer
 // reads with an acquire only once it has taken all of b, then the count
 // of b: all published by the two releases
 if( head ) {
  tail->filled.store( q , std::memory_order_relaxed );
  b->next.store( head , std::memory_order_release );
  l->in = tail;
  if( p < B )
   b->filled.store( B , std::memory_order_release );
  }
 else
  b->filled.store( p + n , std::memory_order_release );
 }

template< class T , std::size_t B >
void MPSCQueue< T , B >::giveBack( Lane * l , Block * b )
{
 b->spare = l->given.load( std::memory_order_relaxed );
 while( ! l->given.compare_exchange_weak(
   b->spare , b , std::memory_order_release , std::memory_order_relaxed ) ) {
  }
 }

template< class T , std::size_t B >
void MPSCQueue< T , B >::relax( void )
{
 for( int i = 0 ; i < pauses ; ++i )
  detail::spinPause();
 }

template< class T , std::size_t B >
template< class F >
std::size_t MPSCQueue< T , B >::drain( Lane * l , std::size_t n , F & f )
{
 std::size_t k = 0 , h = l->at;
 Block * b = l->out;
 // the state of the consumer committed also when f throws: the item
 // handed to f dequeued, as those before it, the others left
 detail::CommitGuard commit( [ & ] {
  l->out = b;
  l->at = h;
  l->streaming = k > 0;
  } );
 while( k < n ) {
  if( h == B ) {  // all taken: the next block,
   Block * nb = b->next.load( std::memory_order_acquire );  // if linked
   if( ! nb )
    break;
   Block * o = b;
   b = nb;
   h = 0;
   giveBack( l , o );  // after the consumer has left it
   }
  std::size_t c = b->filled.load( std::memory_order_acquire );
  if( ( c - h < want ) && ( c < B ) && l->streaming ) {
   // a few items, and the last call found some: the producer writes on,
   // and the consumer waits a moment for a batch rather than look again
   // at once, which would take from the producer the lines of the count
   // and of the items it is writing at each item
   relax();
   c = b->filled.load( std::memory_order_acquire );
   }
  const std::size_t e = ( c - h > n - k ) ? h + ( n - k ) : c;  // no wrap
  if( h == e )
   break;
  while( h < e ) {
   T * x = b->at( h );
   ++h;
   ++k;
   detail::CommitGuard kill( [ x ] { x->~T(); } );
   f( std::move( *x ) );
   }
  }
 return( k );
 }

template< class T , std::size_t B >
template< class F >
std::size_t MPSCQueue< T , B >::consume( F && f , std::size_t n )
{
 Lane * first = nullptr;  // a turn from the lane at
 for( Lane * l = f_at ; ; ) {
  if( ! l )
   l = f_lanes.load( std::memory_order_acquire );
  if( ! l || ( l == first ) )
   return( 0 );
  if( ! first )
   first = l;
  if( const std::size_t k = drain( l , n , f ) ) {
   f_at = l;  // the next call starts here
   return( k );
   }
  l = l->nextLane;
  if( ! l )
   l = f_lanes.load( std::memory_order_acquire );
  }
 }

template< class T , std::size_t B >
std::size_t MPSCQueue< T , B >::popInto( T * out , std::size_t n )
{
 std::size_t k = 0;
 return( consume( [ & ]( T && x ) { out[ k++ ] = std::move( x ); } , n ) );
 }

template< class T , std::size_t B >
bool MPSCQueue< T , B >::tryPop( T & x )
{
 return( popInto( &x , 1 ) == 1 );
 }

template< class T , std::size_t B >
bool MPSCQueue< T , B >::empty( void )
{
 for( Lane * l = f_lanes.load( std::memory_order_acquire ) ; l ;
      l = l->nextLane ) {
  std::size_t h = l->at;
  for( Block * b = l->out ; b ;
       b = b->next.load( std::memory_order_acquire ) , h = 0 )
   if( h < b->filled.load( std::memory_order_acquire ) )
    return( false );
  }
 return( true );
 }

/*--------------------------------------------------------------------------*/

}  // end( namespace ADS )

/*--------------------------------------------------------------------------*/
/*------------------------- End File MPSCQueue.tpp -------------------------*/
/*--------------------------------------------------------------------------*/
