/*--------------------------------------------------------------------------*/
/*---------------------- File ConcurrentBTreeMap.tpp -----------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * The operations of ConcurrentBTreeMap [see ConcurrentBTreeMap.h], with
 * their contracts.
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

#include "ADS/concurrent/Backoff.h"

/*--------------------------------------------------------------------------*/
/*-------------------------- IMPLEMENTATION --------------------------------*/
/*--------------------------------------------------------------------------*/

namespace ADS
{
ADS_CONFIG_BEGIN

/*-------------------------------- THE NODES -------------------------------*/

template< class K , class V , class Less , std::size_t B ,
	  reclamation_policy R ,
	  class P >
ConcurrentBTreeMap< K , V , Less , B , R ,
		    P >::Node::Node( bool l ) : leaf( l )
{
 this->reclaim = &ConcurrentBTreeMap::destroy;
 }

template< class K , class V , class Less , std::size_t B ,
	  reclamation_policy R ,
	  class P >
void * ConcurrentBTreeMap< K , V , Less , B , R , P >::destroy(
  Retirable * p , Retirable::Op op ) noexcept
{
 Node * n = static_cast< Node * >( p );
 if( op == Retirable::Op::address )
  return( n );
 if( n->leaf )
  delete static_cast< Leaf * >( n );
 else
  delete static_cast< Inner * >( n );
 return( nullptr );
 }

template< class K , class V , class Less , std::size_t B ,
	  reclamation_policy R ,
	  class P >
void ConcurrentBTreeMap< K , V , Less , B , R , P >::destroyTree(
  Node * n ) noexcept
{
 if( ! n->leaf ) {
  Inner * in = static_cast< Inner * >( n );
  for( int i = 0 , c = count( in ) ; i <= c ; ++i )
   destroyTree( in->child[ i ].load( std::memory_order_relaxed ) );
  }
 destroy( n , Retirable::Op::free );
 }

template< class K , class V , class Less , std::size_t B ,
	  reclamation_policy R ,
	  class P >
int ConcurrentBTreeMap< K , V , Less , B , R , P >::count( const Node * n )
{
 // a count read in a state being changed is still one of the node, and
 // within its capacity; the clamp keeps the reads in the arrays anyway
 return( std::clamp( ld( n->count ) , 0 , n->leaf ? kLeaf : kInner ) );
 }

template< class K , class V , class Less , std::size_t B ,
	  reclamation_policy R ,
	  class P >
template< bool Strict >
int ConcurrentBTreeMap< K , V , Less , B , R , P >::place(
  const std::atomic< K > * a , int n , const K & k ,
  const std::atomic< V > * v ) const
{
 // the search of Khuong and Morin: the answer is in [ b , b + n ], and
 // a[ b - 1 ] precedes k when b > 0; the next probe is at b + h' or at
 // b + h + h', with h' = ( n - h ) / 2, both prefetched before the probe
 // of this step, so that two steps share the wait of a line
 if( n <= 0 )
  return( 0 );
 constexpr int kLine = int( 64 / sizeof( K ) > 0 ? 64 / sizeof( K ) : 1 );
 int b = 0;
 bool told = ( v == nullptr );
 while( n > 1 ) {
  const int h = n >> 1 , g = ( n - h ) >> 1;
  detail::prefetchLine( a + b + g );
  detail::prefetchLine( a + b + h + g );
  if( ( ! told ) && ( n <= kLine ) ) {
   // down to a line of keys: the values of its places asked too
   detail::prefetchLine( v + b );
   detail::prefetchLine( v + b + n - 1 );
   told = true;
   }
  const K x = ld( a[ b + h ] );
  const bool right = Strict ? ! f_less( k , x ) : f_less( x , k );
  b = right ? b + h : b;
  n -= h;
  }
 const K x = ld( a[ b ] );
 return( b + int( Strict ? ! f_less( k , x ) : f_less( x , k ) ) );
 }

/*------------------------------ THE VERSIONS ------------------------------*/

template< class K , class V , class Less , std::size_t B ,
	  reclamation_policy R ,
	  class P >
bool ConcurrentBTreeMap< K , V , Less , B , R , P >::stable( const Node * n ,
							std::uint64_t & v )
{
 Backoff b;
 for( ; ; b.pause() ) {
  v = n->version.load( std::memory_order_acquire );
  if( ! ( v & kLocked ) )
   return( ! ( v & kObsolete ) );
  }
 }

template< class K , class V , class Less , std::size_t B ,
	  reclamation_policy R ,
	  class P >
bool ConcurrentBTreeMap< K , V , Less , B , R , P >::check( const Node * n ,
						       std::uint64_t v )
{
 // sequentially consistent, so that a check that passes precedes, in the
 // total order of the sequentially consistent operations, the lock of a
 // writer that unlinks a child read before it [see `EpochReclaim.h`];
 // the fields were read with acquire before it, so that a field written
 // under a lock taken after v makes the check fail
 return( n->version.load( std::memory_order_seq_cst ) == v );
 }

template< class K , class V , class Less , std::size_t B ,
	  reclamation_policy R ,
	  class P >
bool ConcurrentBTreeMap< K , V , Less , B , R , P >::lock( Node * n ,
						      std::uint64_t v )
{
 return( n->version.compare_exchange_strong(
   v , v + kLocked , std::memory_order_seq_cst , std::memory_order_relaxed ) );
 }

template< class K , class V , class Less , std::size_t B ,
	  reclamation_policy R ,
	  class P >
void ConcurrentBTreeMap< K , V , Less , B , R , P >::unlock( Node * n )
{
 // the lock cleared and the count raised by one, in one addition
 n->version.fetch_add( kLocked , std::memory_order_release );
 }

template< class K , class V , class Less , std::size_t B ,
	  reclamation_policy R ,
	  class P >
void ConcurrentBTreeMap< K , V , Less , B , R , P >::unlockObsolete( Node * n )
{
 n->version.fetch_add( kLocked + kObsolete , std::memory_order_release );
 }

/*--------------------------------- THE MAP --------------------------------*/

template< class K , class V , class Less , std::size_t B ,
	  reclamation_policy R ,
	  class P >
ConcurrentBTreeMap< K , V , Less , B , R , P >::ConcurrentBTreeMap( Less less )
    : f_less( std::move( less ) ) , f_root( new Leaf )
{ }

template< class K , class V , class Less , std::size_t B ,
	  reclamation_policy R ,
	  class P >
ConcurrentBTreeMap< K , V , Less , B , R , P >::~ConcurrentBTreeMap()
{
 destroyTree( f_root.load( std::memory_order_acquire ) );
 }

template< class K , class V , class Less , std::size_t B ,
	  reclamation_policy R ,
	  class P >
template< class... O >
auto ConcurrentBTreeMap< K , V , Less , B , R ,
			 P >::handle( O &... o ) -> Handle
{
 return( Handle( *this , o... ) );
 }

template< class K , class V , class Less , std::size_t B ,
	  reclamation_policy R ,
	  class P >
template< class F >
void ConcurrentBTreeMap< K , V , Less , B , R , P >::forEach( F && f ) const
{
 // a walk in depth by a stack, the children pushed from the last one, so
 // that the leaves come out from the left
 std::vector< const Node * > S{ f_root.load( std::memory_order_acquire ) };
 while( ! S.empty() ) {
  const Node * n = S.back();
  S.pop_back();
  const int c = count( n );
  if( n->leaf ) {
   const Leaf * l = static_cast< const Leaf * >( n );
   for( int i = 0 ; i < c ; ++i )
    f( ld( l->key[ i ] ) , ld( l->value[ i ] ) );
   }
  else
   for( int i = c ; i >= 0 ; --i )
    S.push_back( ld( static_cast< const Inner * >( n )->child[ i ] ) );
  }
 }

template< class K , class V , class Less , std::size_t B ,
	  reclamation_policy R ,
	  class P >
std::size_t ConcurrentBTreeMap< K , V , Less , B , R , P >::size( void ) const
{
 std::size_t n = 0;
 forEach( [ &n ]( const K & , const V & ) { ++n; } );
 return( n );
 }

template< class K , class V , class Less , std::size_t B ,
	  reclamation_policy R ,
	  class P >
bool ConcurrentBTreeMap< K , V , Less , B , R , P >::empty( void ) const
{
 return( size() == 0 );
 }

template< class K , class V , class Less , std::size_t B ,
	  reclamation_policy R ,
	  class P >
int ConcurrentBTreeMap< K , V , Less , B , R , P >::height( void ) const
{
 int h = 1;
 for( const Node * n = f_root.load( std::memory_order_acquire ) ; ! n->leaf ;
      ++h )
  n = ld( static_cast< const Inner * >( n )->child[ 0 ] );
 return( h );
 }

template< class K , class V , class Less , std::size_t B ,
	  reclamation_policy R ,
	  class P >
bool ConcurrentBTreeMap< K , V , Less , B , R , P >::consistent( void ) const
{
 int depth = -1;
 const Leaf * last = nullptr;
 return( consistent( f_root.load( std::memory_order_acquire ) , nullptr ,
		      nullptr , 1 , depth , last ) &&
	  ( ld( last->next ) == nullptr ) );
 }

template< class K , class V , class Less , std::size_t B ,
	  reclamation_policy R ,
	  class P >
bool ConcurrentBTreeMap< K , V , Less , B , R , P >::consistent(
  const Node * n , const K * lo , const K * hi , int d , int & depth ,
  const Leaf *& last ) const
{
 if( n->version.load( std::memory_order_acquire ) & ( kLocked | kObsolete ) )
  return( false );
 const int c = ld( n->count );
 if( ( c < 0 ) || ( c > ( n->leaf ? kLeaf : kInner ) ) )
  return( false );
 const std::atomic< K > * key = n->leaf
				  ? static_cast< const Leaf * >( n )->key
				  : static_cast< const Inner * >( n )->key;
 for( int i = 0 ; i < c ; ++i ) {
  const K k = ld( key[ i ] );
  if( ( lo && ! f_less( *lo , k ) ) || ( hi && f_less( *hi , k ) ) )
   return( false );  // out of ( lo , hi ]
  if( ( i > 0 ) && ! f_less( ld( key[ i - 1 ] ) , k ) )
   return( false );  // not increasing
  }
 if( n->leaf ) {
  // the leaves met from the left, each the next of the one before
  const Leaf * l = static_cast< const Leaf * >( n );
  if( last && ( ld( last->next ) != l ) )
   return( false );
  last = l;
  if( depth < 0 )
   depth = d;
  return( depth == d );
  }
 const Inner * in = static_cast< const Inner * >( n );
 std::vector< K > ks( static_cast< std::size_t >( c ) );
 for( int i = 0 ; i < c ; ++i )
  ks[ std::size_t( i ) ] = ld( in->key[ i ] );
 for( int i = 0 ; i <= c ; ++i ) {
  const K * a = ( i == 0 ) ? lo : &ks[ std::size_t( i - 1 ) ];
  const K * b = ( i == c ) ? hi : &ks[ std::size_t( i ) ];
  const Node * ch = ld( in->child[ i ] );
  if( ( ! ch ) || ! consistent( ch , a , b , d + 1 , depth , last ) )
   return( false );
  }
 return( true );
 }

/*-------------------------------- THE HANDLE ------------------------------*/

template< class K , class V , class Less , std::size_t B ,
	  reclamation_policy R ,
	  class P >
ConcurrentBTreeMap< K , V , Less , B , R , P >::Handle::~Handle()
{
 ADS_PRE( f_pins == 0 );
 delete f_leaf;
 delete f_inner;
 }

template< class K , class V , class Less , std::size_t B ,
	  reclamation_policy R ,
	  class P >
template< class E >
void ConcurrentBTreeMap< K , V , Less , B , R ,
			 P >::Handle::tell( const E & e )
{
 if constexpr( Subject::template listened< E > )
  if( f_sub.template live< E >() ) [[unlikely]]
   f_sub.emit( e );
 }

template< class K , class V , class Less , std::size_t B ,
	  reclamation_policy R ,
	  class P >
bool ConcurrentBTreeMap< K , V , Less , B , R , P >::Handle::insert( K k ,
								     V x )
{
 return( put< false >( k , x ) );
 }

template< class K , class V , class Less , std::size_t B ,
	  reclamation_policy R ,
	  class P >
bool ConcurrentBTreeMap< K , V , Less , B , R , P >::Handle::assign( K k ,
								     V x )
{
 return( put< true >( k , x ) );
 }

template< class K , class V , class Less , std::size_t B ,
	  reclamation_policy R ,
	  class P >
template< bool Assign >
bool ConcurrentBTreeMap< K , V , Less , B , R , P >::Handle::put( const K & k ,
							     const V & x )
{
 ConcurrentBTreeMap & m = *f_m;
 V old{};
 bool fresh = false;
 {
  Pin g( *this );
  for( ; ; ++f_c.restarts ) {
   Node * n = m.f_root.load( std::memory_order_seq_cst );
   std::uint64_t v = 0;
   if( ( ! stable( n , v ) ) ||
       ( n != m.f_root.load( std::memory_order_seq_cst ) ) )
    continue;
   Inner * p = nullptr;
   std::uint64_t vp = 0;
   int ip = 0;
   bool again = false;
   while( ! n->leaf ) {
    Inner * in = static_cast< Inner * >( n );
    const int c = count( in );
    if( c == kInner ) {  // full: split on the way down
     split( p , vp , ip , in , v );
     again = true;
     break;
     }
    const int i = m.template place< false >( in->key , c , k );
    Node * ch = ld( in->child[ i ] );
    std::uint64_t w = 0;
    if( ( ! check( in , v ) ) || ( ! stable( ch , w ) ) ||
	( ! check( in , v ) ) ) {
     again = true;
     break;
     }
    p = in;
    vp = v;
    ip = i;
    n = ch;
    v = w;
    }
   if( again )
    continue;
   Leaf * l = static_cast< Leaf * >( n );
   const int c = count( l );
   const int i = m.template place< false >( l->key , c , k , l->value );
   const bool there = ( i < c ) && ( ! m.f_less( k , ld( l->key[ i ] ) ) );
   if constexpr( ! Assign )
    if( there ) {
     if( check( l , v ) )
      return( false );
     continue;
     }
   if( ( c == kLeaf ) && ( ! there ) ) {
    split( p , vp , ip , l , v );
    continue;
    }
   if( ! lock( l , v ) )
    continue;
   // the linearization point: c, i and there are those of the state
   // locked
   if( there ) {
    if constexpr( Subject::template listened< Assigned > )
     old = ld( l->value[ i ] );
    st( l->value[ i ] , x );
    unlock( l );
    break;
    }
   // the keys, then the values, each array in a loop of its own
   for( int j = c ; j > i ; --j )
    st( l->key[ j ] , ld( l->key[ j - 1 ] ) );
   for( int j = c ; j > i ; --j )
    st( l->value[ j ] , ld( l->value[ j - 1 ] ) );
   st( l->key[ i ] , k );
   st( l->value[ i ] , x );
   st( l->count , c + 1 );
   unlock( l );
   fresh = true;
   break;
   }
  }
 // told out of the locks and of the pin, in the order of the operations
 // of the handle
 if( fresh )
  tell( Inserted{ k , k , x } );
 else
  tell( Assigned{ k , old , x } );
 return( fresh );
 }

template< class K , class V , class Less , std::size_t B ,
	  reclamation_policy R ,
	  class P >
bool ConcurrentBTreeMap< K , V , Less , B , R , P >::Handle::split(
  Inner * p , std::uint64_t vp , int i , Node * n , std::uint64_t v )
{
 ConcurrentBTreeMap & m = *f_m;
 // the new nodes allocated before any lock is taken, so that an
 // exception of the allocation leaves no node locked
 if( n->leaf ? ( ! f_leaf ) : ( ! f_inner ) ) {
  if( n->leaf )
   f_leaf = new Leaf;
  else
   f_inner = new Inner;
  }
 Inner * root = p ? nullptr : new Inner;
 auto fail = [ root ] {
  delete root;
  return( false );
  };
 if( p && ( ! lock( p , vp ) ) )
  return( fail() );
 if( ! lock( n , v ) ) {
  if( p )
   unlock( p );
  return( fail() );
  }
 if( ( ! p ) && ( n != m.f_root.load( std::memory_order_seq_cst ) ) ) {
  unlock( n );
  return( fail() );
  }
 K s{};
 Node * r = nullptr;
 if( n->leaf ) {
  // the left half keeps the first ceil( c / 2 ) pairs, the right half
  // takes the link of the leaf, and the leaf links to it
  Leaf * a = static_cast< Leaf * >( n );
  Leaf * b = f_leaf;
  f_leaf = nullptr;
  const int c = count( a ) , h = ( c + 1 ) / 2;
  for( int j = h ; j < c ; ++j ) {
   st( b->key[ j - h ] , ld( a->key[ j ] ) );
   st( b->value[ j - h ] , ld( a->value[ j ] ) );
   }
  st( b->count , c - h );
  st( b->next , ld( a->next ) );
  st( a->next , b );
  st( a->count , h );
  s = ld( a->key[ h - 1 ] );
  r = b;
  }
 else {
  // the key in the middle goes up, the keys after it go right
  Inner * a = static_cast< Inner * >( n );
  Inner * b = f_inner;
  f_inner = nullptr;
  const int c = count( a ) , h = c / 2;
  s = ld( a->key[ h ] );
  for( int j = h + 1 ; j < c ; ++j )
   st( b->key[ j - h - 1 ] , ld( a->key[ j ] ) );
  for( int j = h + 1 ; j <= c ; ++j )
   st( b->child[ j - h - 1 ] , ld( a->child[ j ] ) );
  st( b->count , c - h - 1 );
  st( a->count , h );
  r = b;
  }
 if( p ) {
  // p has room: it was not full at vp, the version locked
  const int c = count( p );
  ADS_INVARIANT( c < kInner );
  for( int j = c ; j > i ; --j )
   st( p->key[ j ] , ld( p->key[ j - 1 ] ) );
  for( int j = c + 1 ; j > i + 1 ; --j )
   st( p->child[ j ] , ld( p->child[ j - 1 ] ) );
  st( p->key[ i ] , s );
  st( p->child[ i + 1 ] , r );
  st( p->count , c + 1 );
  }
 else {
  st( root->key[ 0 ] , s );
  st( root->child[ 0 ] , n );
  st( root->child[ 1 ] , r );
  st( root->count , 1 );
  m.f_root.store( static_cast< Node * >( root ) , std::memory_order_seq_cst );
  }
 unlock( n );
 if( p )
  unlock( p );
 ++f_c.splits;
 return( true );
 }

template< class K , class V , class Less , std::size_t B ,
	  reclamation_policy R ,
	  class P >
bool ConcurrentBTreeMap< K , V , Less , B , R , P >::Handle::erase( K k )
{
 ConcurrentBTreeMap & m = *f_m;
 V old{};
 {
  Pin g( *this );
  for( ; ; ++f_c.restarts ) {
   Node * n = m.f_root.load( std::memory_order_seq_cst );
   std::uint64_t v = 0;
   if( ( ! stable( n , v ) ) ||
       ( n != m.f_root.load( std::memory_order_seq_cst ) ) )
    continue;
   if( ( ! n->leaf ) && ( count( n ) == 0 ) ) {
    // a root with one child gives way to it
    Inner * in = static_cast< Inner * >( n );
    if( lock( in , v ) ) {
     if( n == m.f_root.load( std::memory_order_seq_cst ) ) {
      m.f_root.store( ld( in->child[ 0 ] ) , std::memory_order_seq_cst );
      unlockObsolete( in );
      f_l.retire( in );
      }
     else
      unlock( in );
     }
    continue;
    }
   bool again = false;
   while( ! n->leaf ) {
    Inner * in = static_cast< Inner * >( n );
    const int c = count( in );
    const int i = m.template place< false >( in->key , c , k );
    Node * ch = ld( in->child[ i ] );
    std::uint64_t w = 0;
    if( ( ! check( in , v ) ) || ( ! stable( ch , w ) ) ||
	( ! check( in , v ) ) ) {
     again = true;
     break;
     }
    if( ( c > 0 ) && ( count( ch ) < ( ch->leaf ? kLeaf : kInner ) / 4 ) ) {
     // the child is short: merged with, or evened with, a sibling, the
     // version of the sibling read before any lock is taken
     const int j = ( i < c ) ? i : i - 1;
     Node * a = ld( in->child[ j ] );
     Node * b = ld( in->child[ j + 1 ] );
     std::uint64_t va = w , vb = w , vs = 0;
     again = true;
     if( ( ! check( in , v ) ) || ( ! stable( a == ch ? b : a , vs ) ) ||
	 ( ! check( in , v ) ) )
      break;
     ( a == ch ? vb : va ) = vs;
     if( ! lock( in , v ) )
      break;
     if( ! lock( a , va ) ) {
      unlock( in );
      break;
      }
     if( ! lock( b , vb ) ) {
      unlock( a );
      unlock( in );
      break;
      }
     rebalance( in , j , a , b );
     break;
     }
    n = ch;
    v = w;
    }
   if( again )
    continue;
   Leaf * l = static_cast< Leaf * >( n );
   const int c = count( l );
   const int i = m.template place< false >( l->key , c , k , l->value );
   if( ( i >= c ) || m.f_less( k , ld( l->key[ i ] ) ) ) {
    if( check( l , v ) )
     return( false );
    continue;
    }
   if( ! lock( l , v ) )
    continue;
   // the linearization point: c and i are those of the state locked
   if constexpr( Subject::template listened< Erased > )
    old = ld( l->value[ i ] );
   for( int j = i + 1 ; j < c ; ++j )
    st( l->key[ j - 1 ] , ld( l->key[ j ] ) );
   for( int j = i + 1 ; j < c ; ++j )
    st( l->value[ j - 1 ] , ld( l->value[ j ] ) );
   st( l->count , c - 1 );
   unlock( l );
   break;
   }
  }
 tell( Erased{ k , k , old } );
 return( true );
 }

template< class K , class V , class Less , std::size_t B ,
	  reclamation_policy R ,
	  class P >
void ConcurrentBTreeMap< K , V , Less , B , R ,
			 P >::Handle::rebalance( Inner * n ,
								   int j ,
								   Node * a ,
								   Node * b )
{
 const int cn = count( n ) , ca = count( a ) , cb = count( b );
 const bool leaf = a->leaf;
 const int cap = leaf ? kLeaf : kInner;
 // the keys of the two, with the separator between them if internal
 const int t = ca + cb + ( leaf ? 0 : 1 );
 if( 4 * t <= 3 * cap ) {
  // b moved into a, and dropped from n with its separator; a leaf a
  // takes the link of b, which is the next of a, both being children of
  // n one after the other
  if( leaf ) {
   Leaf * x = static_cast< Leaf * >( a );
   Leaf * y = static_cast< Leaf * >( b );
   ADS_INVARIANT( ld( x->next ) == y );
   for( int q = 0 ; q < cb ; ++q ) {
    st( x->key[ ca + q ] , ld( y->key[ q ] ) );
    st( x->value[ ca + q ] , ld( y->value[ q ] ) );
    }
   st( x->next , ld( y->next ) );
   }
  else {
   Inner * x = static_cast< Inner * >( a );
   Inner * y = static_cast< Inner * >( b );
   st( x->key[ ca ] , ld( n->key[ j ] ) );
   for( int q = 0 ; q < cb ; ++q )
    st( x->key[ ca + 1 + q ] , ld( y->key[ q ] ) );
   for( int q = 0 ; q <= cb ; ++q )
    st( x->child[ ca + 1 + q ] , ld( y->child[ q ] ) );
   }
  st( a->count , t );
  for( int q = j + 1 ; q < cn ; ++q )
   st( n->key[ q - 1 ] , ld( n->key[ q ] ) );
  for( int q = j + 2 ; q <= cn ; ++q )
   st( n->child[ q - 1 ] , ld( n->child[ q ] ) );
  st( n->count , cn - 1 );
  unlock( a );
  unlockObsolete( b );
  unlock( n );
  f_l.retire( b );
  ++f_c.merges;
  return;
  }
 // the keys (and the children) of the two in one sequence, then split
 // evenly: a gets the first h keys, and, if internal, the next one goes up
 K key[ 2 * 255 + 1 ];
 const int h = leaf ? t / 2 : ( t - 1 ) / 2;
 if( leaf ) {
  Leaf * x = static_cast< Leaf * >( a );
  Leaf * y = static_cast< Leaf * >( b );
  V value[ 2 * 255 ];
  for( int q = 0 ; q < ca ; ++q ) {
   key[ q ] = ld( x->key[ q ] );
   value[ q ] = ld( x->value[ q ] );
   }
  for( int q = 0 ; q < cb ; ++q ) {
   key[ ca + q ] = ld( y->key[ q ] );
   value[ ca + q ] = ld( y->value[ q ] );
   }
  for( int q = 0 ; q < t ; ++q )
   if( q < h ) {
    st( x->key[ q ] , key[ q ] );
    st( x->value[ q ] , value[ q ] );
    }
   else {
    st( y->key[ q - h ] , key[ q ] );
    st( y->value[ q - h ] , value[ q ] );
    }
  st( a->count , h );
  st( b->count , t - h );
  st( n->key[ j ] , key[ h - 1 ] );
  }
 else {
  Inner * x = static_cast< Inner * >( a );
  Inner * y = static_cast< Inner * >( b );
  Node * child[ 2 * 255 + 2 ];
  for( int q = 0 ; q < ca ; ++q )
   key[ q ] = ld( x->key[ q ] );
  key[ ca ] = ld( n->key[ j ] );
  for( int q = 0 ; q < cb ; ++q )
   key[ ca + 1 + q ] = ld( y->key[ q ] );
  for( int q = 0 ; q <= ca ; ++q )
   child[ q ] = ld( x->child[ q ] );
  for( int q = 0 ; q <= cb ; ++q )
   child[ ca + 1 + q ] = ld( y->child[ q ] );
  for( int q = 0 ; q < h ; ++q )
   st( x->key[ q ] , key[ q ] );
  for( int q = 0 ; q <= h ; ++q )
   st( x->child[ q ] , child[ q ] );
  for( int q = h + 1 ; q < t ; ++q )
   st( y->key[ q - h - 1 ] , key[ q ] );
  for( int q = h + 1 ; q <= t ; ++q )
   st( y->child[ q - h - 1 ] , child[ q ] );
  st( a->count , h );
  st( b->count , t - h - 1 );
  st( n->key[ j ] , key[ h ] );
  }
 unlock( a );
 unlock( b );
 unlock( n );
 ++f_c.shares;
 }

template< class K , class V , class Less , std::size_t B ,
	  reclamation_policy R ,
	  class P >
template< bool Strict >
bool ConcurrentBTreeMap< K , V , Less , B , R , P >::Handle::leafOf(
  const K & x , Leaf *& l , std::uint64_t & w )
{
 ConcurrentBTreeMap & m = *f_m;
 Node * n = m.f_root.load( std::memory_order_seq_cst );
 std::uint64_t v = 0;
 if( ( ! stable( n , v ) ) ||
     ( n != m.f_root.load( std::memory_order_seq_cst ) ) )
  return( false );
 while( ! n->leaf ) {
  Inner * in = static_cast< Inner * >( n );
  const int c = count( in );
  const int i = m.template place< Strict >( in->key , c , x );
  Node * ch = ld( in->child[ i ] );
  std::uint64_t u = 0;
  if( ( ! check( in , v ) ) || ( ! stable( ch , u ) ) || ( ! check( in ,
								    v ) ) )
   return( false );
  n = ch;
  v = u;
  }
 l = static_cast< Leaf * >( n );
 w = v;
 return( true );
 }

template< class K , class V , class Less , std::size_t B ,
	  reclamation_policy R ,
	  class P >
bool ConcurrentBTreeMap< K , V , Less , B , R , P >::Handle::nextOf(
  const Leaf * l , std::uint64_t w , Leaf *& nx , std::uint64_t & u )
{
 nx = ld( l->next );
 u = 0;
 if( nx ) {
  if( ! stable( nx , u ) )
   return( false );
  }
 // the coupling: nx was the next of l in the state w, and its version u
 // was read while it was
 return( check( l , w ) );
 }

template< class K , class V , class Less , std::size_t B ,
	  reclamation_policy R ,
	  class P >
auto ConcurrentBTreeMap< K , V , Less , B , R , P >::Handle::find( K k )
  -> std::optional< V >
{
 ConcurrentBTreeMap & m = *f_m;
 Pin g( *this );
 for( ; ; ++f_c.restarts ) {
  Leaf * l = nullptr;
  std::uint64_t w = 0;
  if( ! leafOf< false >( k , l , w ) )
   continue;
  const int c = count( l );
  const int i = m.template place< false >( l->key , c , k , l->value );
  const bool there = ( i < c ) && ( ! m.f_less( k , ld( l->key[ i ] ) ) );
  const V x = there ? ld( l->value[ i ] ) : V{};
  if( ! check( l , w ) )
   continue;
  if( there )
   return( x );
  return( std::nullopt );
  }
 }

template< class K , class V , class Less , std::size_t B ,
	  reclamation_policy R ,
	  class P >
template< bool Strict >
auto ConcurrentBTreeMap< K , V , Less , B , R ,
			 P >::Handle::bound( const K & k )
  -> std::optional< std::pair< K , V > >
{
 ConcurrentBTreeMap & m = *f_m;
 Pin g( *this );
 for( ; ; ++f_c.restarts ) {
  f_read.clear();
  Leaf * l = nullptr;
  std::uint64_t w = 0;
  if( ! leafOf< Strict >( k , l , w ) )
   continue;
  int i = m.template place< Strict >( l->key , count( l ) , k );
  bool again = false;
  std::optional< std::pair< K , V > > e;
  for( ; ; ) {
   const int c = count( l );
   Leaf * nx = nullptr;
   std::uint64_t u = 0;
   if( i < c )
    e.emplace( ld( l->key[ i ] ) , ld( l->value[ i ] ) );
   if( e ? ( ! check( l , w ) ) : ( ! nextOf( l , w , nx , u ) ) ) {
    again = true;
    break;
    }
   f_read.emplace_back( l , w );
   if( e || ( ! nx ) )
    break;
   // every key of the next leaf is greater than those of the range of l
   l = nx;
   w = u;
   i = 0;
   }
  if( again )
   continue;
  // the linearization point: the first of these checks, at which all the
  // leaves read still hold the states read; with one leaf, its check
  if( ( f_read.size() == 1 ) ||
      std::all_of( f_read.begin() , f_read.end() , []( const auto & r ) {
       return( check( r.first , r.second ) );
       } ) )
   return( e );
  }
 }

template< class K , class V , class Less , std::size_t B ,
	  reclamation_policy R ,
	  class P >
auto ConcurrentBTreeMap< K , V , Less , B , R , P >::Handle::lowerBound( K k )
  -> std::optional< std::pair< K , V > >
{
 return( bound< false >( k ) );
 }

template< class K , class V , class Less , std::size_t B ,
	  reclamation_policy R ,
	  class P >
auto ConcurrentBTreeMap< K , V , Less , B , R , P >::Handle::upperBound( K k )
  -> std::optional< std::pair< K , V > >
{
 return( bound< true >( k ) );
 }

template< class K , class V , class Less , std::size_t B ,
	  reclamation_policy R ,
	  class P >
template< class F >
std::size_t ConcurrentBTreeMap< K , V , Less , B , R ,
				P >::Handle::scan( K from ,
								     F && f )
{
 constexpr int W = 16;  // the pairs of a run
 ConcurrentBTreeMap & m = *f_m;
 std::pair< K , V > run[ W ];
 std::size_t calls = 0;
 K x = from;  // the last key handed to f, where a restart starts
 bool strict = false;
 // one pin over the whole scan, so that a leaf reached stays allocated
 // while f, which may call the handle, runs
 Pin g( *this );
 for( ; ; ++f_c.restarts ) {
  Leaf * l = nullptr;
  std::uint64_t w = 0;
  if( ! ( strict ? leafOf< true >( x , l , w ) : leafOf< false >( x , l ,
								  w ) ) )
   continue;
  int i = strict ? m.template place< true >( l->key , count( l ) , x )
		 : m.template place< false >( l->key , count( l ) , x );
  bool fresh = true;  // no run of l read yet
  for( ; ; ) {
   const int c = count( l );
   const int got = std::max( 0 , std::min( W , c - i ) );
   const bool last = i + got >= c;
   if( fresh ) {
    // the next leaf asked for at the first run of a leaf, so that its
    // lines are on their way if the scan gets there
    fresh = false;
    if( const Leaf * p = ld( l->next ) ) {
     detail::prefetchLine( p );
     detail::prefetchLine( p->key );
     detail::prefetchLine( p->value );
     }
    }
   for( int q = 0 ; q < got ; ++q )
    run[ q ] = { ld( l->key[ i + q ] ) , ld( l->value[ i + q ] ) };
   Leaf * nx = nullptr;
   std::uint64_t u = 0;
   if( last ? ( ! nextOf( l , w , nx , u ) ) : ( ! check( l , w ) ) )
    break;  // a restart from x
   for( int q = 0 ; q < got ; ++q ) {
    ++calls;
    x = run[ q ].first;
    strict = true;
    if constexpr( std::is_same_v<
		    std::invoke_result_t< F & , const K & , const V & > ,
		    bool > ) {
     if( ! f( run[ q ].first , run[ q ].second ) )
      return( calls );
     }
    else
     f( run[ q ].first , run[ q ].second );
    }
   if( ! last )
    i += got;
   else if( ! nx )
    return( calls );
   else {
    l = nx;
    w = u;
    i = 0;
    fresh = true;
    }
   }
  }
 }

/*--------------------------------------------------------------------------*/

ADS_CONFIG_END
}  // end( namespace ADS )

/*--------------------------------------------------------------------------*/
/*-------------------- End File ConcurrentBTreeMap.tpp ---------------------*/
/*--------------------------------------------------------------------------*/
