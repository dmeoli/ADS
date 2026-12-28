/*--------------------------------------------------------------------------*/
/*-------------------------- File RankedList.tpp ---------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * The operations of RankedList [see `RankedList.h`], with their contracts.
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

/*------------------------------ THE SHAPE ---------------------------------*/

template< class T , class A >
auto RankedList< T , A >::leftmost( Links * x ) noexcept -> Links *
{
 while( x->left )
  x = x->left;
 return( x );
 }

template< class T , class A >
auto RankedList< T , A >::rightmost( Links * x ) noexcept -> Links *
{
 while( x->right )
  x = x->right;
 return( x );
 }

template< class T , class A >
auto RankedList< T , A >::next( Links * x ) noexcept -> Links *
{
 // the first node of the right subtree, or the first ancestor reached
 // from a left child; from the last node, the header, whose left child
 // is the root
 if( x->right )
  return( leftmost( x->right ) );
 Links * p = x->parent;
 while( p->right == x ) {
  x = p;
  p = p->parent;
  }
 return( p );
 }

template< class T , class A >
auto RankedList< T , A >::prev( Links * x ) noexcept -> Links *
{
 // from the header (no parent), the last node; otherwise the last node
 // of the left subtree, or the first ancestor reached from a right child
 if( ! x->parent )
  return( rightmost( x->left ) );
 if( x->left )
  return( rightmost( x->left ) );
 Links * p = x->parent;
 while( p->left == x ) {
  x = p;
  p = p->parent;
  }
 return( p );
 }

template< class T , class A >
void RankedList< T , A >::rotateUp( Links * x ) noexcept
{
 // x above its parent p, the child of x on the side of p given to p; the
 // size of x becomes that of p, that of p is recomputed
 Links * p = x->parent;
 Links * g = p->parent;
 if( p->left == x ) {
  p->left = x->right;
  if( x->right )
   x->right->parent = p;
  x->right = p;
  }
 else {
  p->right = x->left;
  if( x->left )
   x->left->parent = p;
  x->left = p;
  }
 p->parent = x;
 x->parent = g;
 if( g->left == p )  // the header too, whose left child is the root
  g->left = x;
 else
  g->right = x;
 x->s = p->s;
 update( p );
 }

template< class T , class A >
auto RankedList< T , A >::split( Links * t , std::size_t i ) noexcept
  -> std::pair< Links * , Links * >
{
 // down the path of the rank i, each node to the first part (with its
 // left subtree) or to the second (with its right one), the free link of
 // each part and its owner kept; the nodes of the path are the right
 // spine of the first part and the left spine of the second, whose sizes
 // are recomputed from their deepest node up the parents; the two roots
 // have no parent
 Links *a = nullptr , *b = nullptr;
 Links **la = &a , **lb = &b;
 Links *pa = nullptr , *pb = nullptr;
 while( t )
  if( i <= sz( t->left ) ) {
   Links * n = t->left;
   *lb = t;
   t->parent = pb;
   lb = &t->left;
   pb = t;
   t = n;
   }
  else {
   i -= sz( t->left ) + 1;
   Links * n = t->right;
   *la = t;
   t->parent = pa;
   la = &t->right;
   pa = t;
   t = n;
   }
 *la = nullptr;
 *lb = nullptr;
 for( ; pa ; pa = pa->parent )
  update( pa );
 for( ; pb ; pb = pb->parent )
  update( pb );
 return( std::pair< Links * , Links * >( a , b ) );
 }

template< class T , class A >
auto RankedList< T , A >::join( Links * a , Links * b ) noexcept -> Links *
{
 // down the right spine of a and the left one of b, the root of higher
 // priority first, each node linked under the one before; the sizes of
 // the path grow by the size of the subtree that the other side leaves
 // there, recomputed from the bottom by a second walk up the parents
 Links * r = nullptr;
 Links ** t = &r;
 Links * owner = nullptr;
 while( a && b )
  if( a->priority > b->priority ) {
   Links * n = a->right;
   *t = a;
   a->parent = owner;
   owner = a;
   t = &a->right;
   a = n;
   }
  else {
   Links * n = b->left;
   *t = b;
   b->parent = owner;
   owner = b;
   t = &b->left;
   b = n;
   }
 Links * rest = a ? a : b;
 *t = rest;
 if( rest )
  rest->parent = owner;
 for( Links * x = owner ; x ; x = x->parent )
  update( x );
 return( r );
 }

template< class T , class A >
auto RankedList< T , A >::build( std::span< Links * const > V ) -> Links *
{
 // the Cartesian tree of the nodes in the order of V by their
 // priorities, with a stack of its right spine (Vuillemin): the nodes of
 // the spine of lower priority than the new one become its left subtree;
 // a node popped has its right subtree complete, and its size is set
 std::vector< Links * > S;
 S.reserve( V.size() );  // first, so that a throw changes no link
 for( Links * x : V ) {
  Links * last = nullptr;
  while( ( ! S.empty() ) && ( S.back()->priority < x->priority ) ) {
   last = S.back();
   S.pop_back();
   update( last );
   }
  x->left = last;
  x->right = nullptr;
  if( last )
   last->parent = x;
  if( ! S.empty() ) {
   S.back()->right = x;
   x->parent = S.back();
   }
  S.push_back( x );
  }
 for( std::size_t j = S.size() ; j > 0 ; --j )
  update( S[ j - 1 ] );
 if( S.empty() )
  return( nullptr );
 S.front()->parent = nullptr;
 return( S.front() );
 }

template< class T , class A >
auto RankedList< T , A >::nodeAt( std::size_t i ) const noexcept -> Links *
{
 Links * t = f_h.left;
 for( std::size_t l ; i != ( l = sz( t->left ) ) ; )
  if( i < l )
   t = t->left;
  else {
   i -= l + 1;
   t = t->right;
   }
 return( t );
 }

template< class T , class A >
bool RankedList< T , A >::owns( const Links * x ) const noexcept
{
 while( x && x->parent )
  x = x->parent;
 return( x == &f_h );
 }

template< class T , class A >
bool RankedList< T , A >::distinct( std::span< const const_iterator > S )
{
 std::vector< const Links * > V;
 V.reserve( S.size() );
 for( const_iterator p : S )
  V.push_back( p.links() );
 std::sort( V.begin() , V.end() );
 return( std::adjacent_find( V.begin() , V.end() ) == V.end() );
 }

/*------------------------------ THE NODES ---------------------------------*/

template< class T , class A >
template< class... Args >
auto RankedList< T , A >::make( Args &&... args ) -> Links *
{
 // the node allocated, then the item made in it; the node freed if the
 // item throws
 NodeAlloc & a = f_a.alloc();
 Node * n = NodeTraits::allocate( a , 1 );
 try {
  ::new( static_cast< void * >( n->b ) ) T( std::forward< Args >( args )... );
  }
 catch( ... ) {
  NodeTraits::deallocate( a , n , 1 );
  throw;
  }
 ::new( static_cast< void * >( &n->l ) ) Links();
 n->l.priority = f_g();
 n->l.s = 1;
 return( &n->l );
 }

template< class T , class A >
void RankedList< T , A >::destroy( Links * x ) noexcept
{
 std::destroy_at( &item( x ) );
 NodeTraits::deallocate( f_a.alloc() , reinterpret_cast< Node * >( x ) , 1 );
 }

template< class T , class A >
void RankedList< T , A >::destroyAll( Links * t ) noexcept
{
 while( t ) {  // by rotations, with no stack
  if( t->left ) {
   Links * l = t->left;
   t->left = l->right;
   l->right = t;
   t = l;
   }
  else {
   Links * r = t->right;
   destroy( t );
   t = r;
   }
  }
 }

template< class T , class A >
void RankedList< T , A >::link( Links * x , Links * p ) noexcept
{
 // x, a node of one item, as the leaf before p, then the sizes of its
 // ancestors grown by one, then x rotated up by its priority
 x->left = x->right = nullptr;
 x->s = 1;
 if( ! f_h.left ) {
  setRoot( x );
  return;
  }
 if( p == &f_h ) {
  Links * q = rightmost( f_h.left );
  q->right = x;
  x->parent = q;
  }
 else if( ! p->left ) {
  p->left = x;
  x->parent = p;
  }
 else {
  Links * q = rightmost( p->left );
  q->right = x;
  x->parent = q;
  }
 for( Links * q = x->parent ; q != &f_h ; q = q->parent )
  ++q->s;
 while( ( x->parent != &f_h ) && ( x->priority > x->parent->priority ) )
  rotateUp( x );
 }

template< class T , class A >
void RankedList< T , A >::unlink( Links * x ) noexcept
{
 // x rotated down, the child of larger priority up, until it has one
 // child at most, which takes its place; the sizes of the ancestors
 // shrunk by one
 while( x->left && x->right )
  rotateUp( ( x->left->priority > x->right->priority ) ? x->left : x->right );
 Links * c = x->left ? x->left : x->right;
 Links * p = x->parent;
 if( p->left == x )
  p->left = c;
 else
  p->right = c;
 if( c )
  c->parent = p;
 for( ; p != &f_h ; p = p->parent )
  --p->s;
 x->left = x->right = x->parent = nullptr;
 }

template< class T , class A >
void RankedList< T , A >::relink( std::span< Links * const > V )
{
 setRoot( build( V ) );
 }

template< class T , class A >
auto RankedList< T , A >::nodes( void ) const -> std::vector< Links * >
{
 std::vector< Links * > V;
 V.reserve( size() );
 for( Links * x = first() ; x != &f_h ; x = next( x ) )
  V.push_back( x );
 return( V );
 }

template< class T , class A >
template< std::input_iterator I , std::sentinel_for< I > S >
auto RankedList< T , A >::makeAll( I first , S last ) -> std::vector< Links * >
{
 // all the nodes made before any is linked: if an item throws, those
 // made are freed and the list is unchanged
 std::vector< Links * > V;
 try {
  for( ; first != last ; ++first )
   V.push_back( make( *first ) );
  }
 catch( ... ) {
  for( Links * x : V )
   destroy( x );
  throw;
  }
 return( V );
 }

template< class T , class A >
bool RankedList< T , A >::valid( void ) const
{
 if( f_h.parent || f_h.right || ( f_h.left && ( f_h.left->parent != &f_h ) ) )
  return( false );
 std::vector< const Links * > S;  // no recursion
 if( f_h.left )
  S.push_back( f_h.left );
 while( ! S.empty() ) {
  const Links * u = S.back();
  S.pop_back();
  if( ( u->s != 1 + sz( u->left ) + sz( u->right ) ) )
   return( false );
  for( const Links * c : { u->left , u->right } )
   if( c ) {
    if( ( c->parent != u ) || ( c->priority > u->priority ) )
     return( false );
    S.push_back( c );
    }
  }
 return( true );
 }

/*---------------------- CONSTRUCTING AND DESTRUCTING ----------------------*/

template< class T , class A >
RankedList< T , A >::RankedList( std::size_t n , const T & v , const A & a )
    : RankedList( a )
{
 assign( n , v );
 }

template< class T , class A >
RankedList< T , A >::RankedList( std::size_t n , const A & a )
    : RankedList( a )
{
 resize( n );
 }

template< class T , class A >
template< std::input_iterator I , std::sentinel_for< I > S >
RankedList< T , A >::RankedList( I first , S last , const A & a )
    : RankedList( a )
{
 relink( makeAll( std::move( first ) , std::move( last ) ) );
 }

template< class T , class A >
RankedList< T , A >::RankedList( const RankedList & o )
    : RankedList( o , A( detail::copyAlloc( o.f_a.alloc() ) ) )
{ }

template< class T , class A >
RankedList< T , A >::RankedList( const RankedList & o , const A & a )
    : RankedList( a )
{
 relink( makeAll( o.begin() , o.end() ) );
 }

template< class T , class A >
RankedList< T , A >::RankedList( RankedList && o ) noexcept
    : f_a( o.f_a.alloc() ) , f_g( o.f_g )
{
 setRoot( o.f_h.left );
 o.f_h.left = nullptr;
 }

template< class T , class A >
auto RankedList< T , A >::operator=( const RankedList & o ) -> RankedList &
{
 if( this != &o ) {
  if constexpr( detail::alwaysEqualAlloc< NodeAlloc > ||
		! detail::copyPropagates< NodeAlloc > ) {
   RankedList t( o , A( f_a.alloc() ) );
   swap( t );
   }
  else {
   RankedList t( o , A( o.f_a.alloc() ) );
   clear();
   f_a.alloc() = t.f_a.alloc();
   setRoot( t.f_h.left );
   t.f_h.left = nullptr;
   }
  }
 return( *this );
 }

template< class T , class A >
auto RankedList< T , A >::operator=( RankedList && o ) noexcept(
  detail::moveAssignNoexcept< NodeAlloc > ) -> RankedList &
{
 if( this == &o )
  return( *this );
 if( detail::stealAlloc( f_a.alloc() , o.f_a.alloc() ) ) {
  clear();
  detail::moveAssignAlloc( f_a.alloc() , o.f_a.alloc() );
  setRoot( o.f_h.left );
  o.f_h.left = nullptr;
  }
 else {  // the items moved into nodes of the allocator of the list
  RankedList t( A( f_a.alloc() ) );
  for( T & v : o )
   t.push_back( std::move( v ) );
  o.clear();
  clear();
  setRoot( t.f_h.left );
  t.f_h.left = nullptr;
  }
 return( *this );
 }

template< class T , class A >
RankedList< T , A >::~RankedList()
{
 clear();
 }

template< class T , class A >
void RankedList< T , A >::clear( void ) noexcept
{
 Links * r = f_h.left;
 f_h.left = nullptr;
 destroyAll( r );
 }

template< class T , class A >
void RankedList< T , A >::assign( std::size_t n , const T & v )
{
 std::vector< Links * > V;
 try {
  for( std::size_t i = 0 ; i < n ; ++i )
   V.push_back( make( v ) );
  }
 catch( ... ) {
  for( Links * x : V )
   destroy( x );
  throw;
  }
 clear();
 relink( V );
 ADS_INVARIANT( valid() );
 }

template< class T , class A >
template< std::input_iterator I , std::sentinel_for< I > S >
void RankedList< T , A >::assign( I first , S last )
{
 std::vector< Links * > V = makeAll( std::move( first ) , std::move( last ) );
 clear();
 relink( V );
 ADS_INVARIANT( valid() );
 }

/*------------------------------- THE RANKS --------------------------------*/

template< class T , class A >
auto RankedList< T , A >::nth( std::size_t i ) -> iterator
{
 ADS_PRE( i <= size() );
 return( iterator( ( i == size() ) ? &f_h : nodeAt( i ) ) );
 }

template< class T , class A >
auto RankedList< T , A >::nth( std::size_t i ) const -> const_iterator
{
 ADS_PRE( i <= size() );
 return( const_iterator( ( i == size() ) ? header() : nodeAt( i ) ) );
 }

template< class T , class A >
std::size_t RankedList< T , A >::rankOf( const_iterator p ) const
{
 Links * x = p.links();
 ADS_AUDIT( owns( x ) );
 if( x == &f_h )
  return( size() );
 std::size_t r = sz( x->left );
 for( ; x->parent != &f_h ; x = x->parent )
  if( x->parent->right == x )
   r += sz( x->parent->left ) + 1;
 return( r );
 }

/*------------------------------ INSERTIONS --------------------------------*/

template< class T , class A >
template< class... Args >
auto RankedList< T , A >::emplace( const_iterator p , Args &&... args )
  -> iterator
{
 ADS_AUDIT( owns( p.links() ) );
 [[maybe_unused]] const std::size_t n = size();
 Links * x = make( std::forward< Args >( args )... );
 link( x , p.links() );
 ADS_POST( size() == n + 1 );
 ADS_INVARIANT( valid() );
 return( iterator( x ) );
 }

template< class T , class A >
auto RankedList< T , A >::insert( const_iterator p , std::size_t n ,
				  const T & v )
  -> iterator
{
 std::vector< Links * > V;
 try {
  for( std::size_t i = 0 ; i < n ; ++i )
   V.push_back( make( v ) );
  }
 catch( ... ) {
  for( Links * x : V )
   destroy( x );
  throw;
  }
 if( V.empty() )
  return( iterator( p.links() ) );
 Links * f = V.front();
 RankedList t( A( f_a.alloc() ) );
 t.relink( V );
 splice( p , t );
 return( iterator( f ) );
 }

template< class T , class A >
template< std::input_iterator I , std::sentinel_for< I > S >
auto RankedList< T , A >::insert( const_iterator p , I first , S last )
  -> iterator
{
 std::vector< Links * > V = makeAll( std::move( first ) , std::move( last ) );
 if( V.empty() )
  return( iterator( p.links() ) );
 Links * f = V.front();
 RankedList t( A( f_a.alloc() ) );
 t.relink( V );
 splice( p , t );
 return( iterator( f ) );
 }

template< class T , class A >
void RankedList< T , A >::resize( std::size_t n )
{
 if( n < size() )
  erase( nth( n ) , end() );
 else
  for( std::size_t k = n - size() ; k > 0 ; --k )
   emplace( end() );
 }

template< class T , class A >
void RankedList< T , A >::resize( std::size_t n , const T & v )
{
 if( n < size() )
  erase( nth( n ) , end() );
 else
  insert( end() , n - size() , v );
 }

/*------------------------------- ERASURES ---------------------------------*/

template< class T , class A >
auto RankedList< T , A >::erase( const_iterator p ) -> iterator
{
 Links * x = p.links();
 ADS_AUDIT( ( x != &f_h ) && owns( x ) );
 [[maybe_unused]] const std::size_t n = size();
 Links * y = next( x );
 unlink( x );
 destroy( x );
 ADS_POST( size() == n - 1 );
 ADS_INVARIANT( valid() );
 return( iterator( y ) );
 }

template< class T , class A >
auto RankedList< T , A >::erase( const_iterator first , const_iterator last )
  -> iterator
{
 ADS_AUDIT( owns( first.links() ) && owns( last.links() ) &&
	    ( rankOf( first ) <= rankOf( last ) ) );
 if( first == last )
  return( iterator( last.links() ) );
 const std::size_t r1 = rankOf( first ) , r2 = rankOf( last );
 auto [ ab , c ] = split( f_h.left , r2 );
 auto [ a , b ] = split( ab , r1 );
 setRoot( join( a , c ) );
 destroyAll( b );
 ADS_INVARIANT( valid() );
 return( iterator( last.links() ) );
 }

template< class T , class A >
std::size_t RankedList< T , A >::erase( std::span< const const_iterator > S )
{
 const std::size_t n = size() , k = S.size();
 ADS_AUDIT( distinct( S ) &&
	    std::all_of( S.begin() , S.end() , [ & ]( const_iterator p ) {
	     return( ( p.links() != &f_h ) && owns( p.links() ) );
	     } ) );
 if( k == 0 )
  return( 0 );
 std::size_t lg = 1;  // ceil( log2( n ) )
 while( ( std::size_t( 1 ) << lg ) < n )
  ++lg;
 if( k * lg < n ) {  // one by one
  for( const_iterator p : S ) {
   Links * x = p.links();
   unlink( x );
   destroy( x );
   }
  }
 else {  // the ranks sorted, the survivors in one pass
  std::vector< std::size_t > R;
  R.reserve( k );
  for( const_iterator p : S )
   R.push_back( rankOf( p ) );
  std::sort( R.begin() , R.end() );
  std::vector< Links * > V , D;
  V.reserve( n - k );
  D.reserve( k );
  std::size_t j = 0 , r = 0;
  for( Links * x = first() ; x != &f_h ; x = next( x ) , ++r )
   if( ( j < k ) && ( R[ j ] == r ) ) {
    D.push_back( x );
    ++j;
    }
   else
    V.push_back( x );
  relink( V );
  for( Links * x : D )
   destroy( x );
  }
 ADS_POST( size() == n - k );
 ADS_INVARIANT( valid() );
 return( k );
 }

/*------------------------------- SPLICES ----------------------------------*/

template< class T , class A >
void RankedList< T , A >::splice( const_iterator p , RankedList & o )
{
 ADS_PRE( ( &o != this ) && ( f_a.alloc() == o.f_a.alloc() ) );
 ADS_AUDIT( owns( p.links() ) );
 if( o.empty() )
  return;
 [[maybe_unused]] const std::size_t n = size() + o.size();
 auto [ c , d ] = split( f_h.left , rankOf( p ) );
 Links * m = o.f_h.left;
 o.f_h.left = nullptr;
 m->parent = nullptr;
 setRoot( join( join( c , m ) , d ) );
 ADS_POST( ( size() == n ) && o.empty() );
 ADS_INVARIANT( valid() );
 }

template< class T , class A >
void RankedList< T , A >::splice( const_iterator p , RankedList & o ,
				 const_iterator i )
{
 ADS_PRE( f_a.alloc() == o.f_a.alloc() );
 ADS_AUDIT( owns( p.links() ) && ( i.links() != &o.f_h ) &&
	    o.owns( i.links() ) );
 Links * x = i.links();
 if( ( x == p.links() ) || ( next( x ) == p.links() ) )
  return;  // already before p
 o.unlink( x );
 link( x , p.links() );
 ADS_INVARIANT( valid() && o.valid() );
 }

template< class T , class A >
void RankedList< T , A >::splice( const_iterator p , RankedList & o ,
				 const_iterator first , const_iterator last )
{
 ADS_PRE( f_a.alloc() == o.f_a.alloc() );
 ADS_AUDIT( owns( p.links() ) && o.owns( first.links() ) &&
	    o.owns( last.links() ) &&
	    ( o.rankOf( first ) <= o.rankOf( last ) ) );
 ADS_AUDIT( ( &o != this ) || ( p == last ) ||
	    ( rankOf( p ) < rankOf( first ) ) ||
	    ( rankOf( p ) > rankOf( last ) ) );
 if( ( first == last ) || ( ( &o == this ) && ( p == last ) ) )
  return;
 const std::size_t r1 = o.rankOf( first ) , r2 = o.rankOf( last );
 auto [ ab , c ] = split( o.f_h.left , r2 );
 auto [ a , m ] = split( ab , r1 );
 o.setRoot( join( a , c ) );
 auto [ d , e ] = split( f_h.left , rankOf( p ) );  // read after the cut
 setRoot( join( join( d , m ) , e ) );
 ADS_INVARIANT( valid() && o.valid() );
 }

/*---------------------------- THE OPERATIONS ------------------------------*/

template< class T , class A >
template< class Q >
std::size_t RankedList< T , A >::remove_if( Q q )
{
 // the predicate called on all the items first, then the nodes linked
 // again and the others erased
 std::vector< Links * > V , D;
 V.reserve( size() );
 for( Links * x = first() ; x != &f_h ; x = next( x ) )
  ( q( std::as_const( item( x ) ) ) ? D : V ).push_back( x );
 if( D.empty() )
  return( 0 );
 relink( V );
 for( Links * x : D )
  destroy( x );
 ADS_INVARIANT( valid() );
 return( D.size() );
 }

template< class T , class A >
template< class Q >
std::size_t RankedList< T , A >::unique( Q q )
{
 std::vector< Links * > V , D;
 V.reserve( size() );
 for( Links * x = first() ; x != &f_h ; x = next( x ) )
  if( ( ! V.empty() ) &&
      q( std::as_const( item( V.back() ) ) , std::as_const( item( x ) ) ) )
   D.push_back( x );
  else
   V.push_back( x );
 if( D.empty() )
  return( 0 );
 relink( V );
 for( Links * x : D )
  destroy( x );
 ADS_INVARIANT( valid() );
 return( D.size() );
 }

template< class T , class A >
void RankedList< T , A >::reverse( void ) noexcept
{
 // the children of every node exchanged: the symmetric order reversed,
 // the heap order and the sizes kept, in one pass with no memory
 if( Links * r = f_h.left ) {
  Links * x = r;
  for( ; ; ) {  // a walk in preorder by the parents, with no stack
   std::swap( x->left , x->right );
   if( x->left )
    x = x->left;
   else if( x->right )
    x = x->right;
   else {
    for( ; ; ) {
     if( x == r )
      return;
     Links * p = x->parent;
     if( ( p->left == x ) && p->right ) {
      x = p->right;
      break;
      }
     x = p;
     }
    }
   }
  }
 }

template< class T , class A >
template< class C >
void RankedList< T , A >::sort( C c )
{
 std::vector< Links * > V = nodes();
 std::stable_sort( V.begin() , V.end() , [ &c ]( Links * x , Links * y ) {
  return( c( std::as_const( item( x ) ) , std::as_const( item( y ) ) ) );
  } );
 relink( V );
 ADS_INVARIANT( valid() );
 }

template< class T , class A >
template< class C >
void RankedList< T , A >::merge( RankedList & o , C c )
{
 ADS_PRE( f_a.alloc() == o.f_a.alloc() );
 if( &o == this )
  return;
 std::vector< Links * > X = nodes() , Y = o.nodes() , V;
 V.reserve( X.size() + Y.size() );
 std::merge( X.begin() , X.end() , Y.begin() , Y.end() ,
	     std::back_inserter( V ) ,
	     [ &c ]( Links * x , Links * y ) {
	      return(
		c( std::as_const( item( x ) ) , std::as_const( item( y ) ) ) );
	      } );
 o.f_h.left = nullptr;
 relink( V );
 ADS_INVARIANT( valid() );
 }

template< class T , class A >
void RankedList< T , A >::swap( RankedList & o ) noexcept(
  detail::swapNoexcept< NodeAlloc > )
{
 if( &o == this )
  return;
 detail::swapAlloc( f_a.alloc() , o.f_a.alloc() );
 std::swap( f_g , o.f_g );
 Links * r = f_h.left;
 setRoot( o.f_h.left );
 o.setRoot( r );
 }

/*--------------------------------------------------------------------------*/

}  // end( namespace ADS )

/*--------------------------------------------------------------------------*/
/*------------------------ End File RankedList.tpp -------------------------*/
/*--------------------------------------------------------------------------*/
