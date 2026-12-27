/*--------------------------------------------------------------------------*/
/*--------------------------- File KeptTree.tpp ----------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * The operations of KeptTree [see `KeptTree.h`], with their contracts.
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

template< class V , class B , unsigned K , class A >
auto KeptTree< V , B , K , A >::addRoot( V v , B b ) -> Handle
{
 // the node made and its leaf added before any link changes, so that a
 // throw leaves the forest as it was
 const Handle h = f_v.emplace( Node{ std::move( v ) , b } );
 try {
  addLeaf( h );
  }
 catch( ... ) {
  f_v.erase( h );
  throw;
  }
 Node & x = f_v[ h ];
 x.next = f_root;
 if( f_root != kNone )
  f_v[ f_root ].prev = h;
 f_root = h;
 ADS_INVARIANT( valid() );
 return( h );
 }

template< class V , class B , unsigned K , class A >
auto KeptTree< V , B , K , A >::addChild( Handle p , V v , B b ) -> Handle
{
 ADS_PRE( alive( p ) );
 const Handle h = f_v.emplace( Node{ std::move( v ) , b , p } );
 try {
  addLeaf( h );
  }
 catch( ... ) {
  f_v.erase( h );
  throw;
  }
 Node & q = f_v[ p ];  // the nodes never move: a reference is stable
 if( q.child == kNone )
  dropLeaf( p );
 else
  f_v[ q.child ].prev = h;
 f_v[ h ].next = q.child;
 q.child = h;
 ADS_INVARIANT( valid() );
 return( h );
 }

template< class V , class B , unsigned K , class A >
void KeptTree< V , B , K , A >::setBound( Handle h , B b )
{
 ADS_PRE( alive( h ) );
 Node & x = f_v[ h ];
 if( ( x.child == kNone ) && ( Key( b , h ) != Key( x.bound , h ) ) ) {
  f_leaf.insert( Key( b , h ) , 0 );  // the new key first, then the old
  dropLeaf( h );                    // one away
  }
 x.bound = b;
 ADS_INVARIANT( valid() );
 }

template< class V , class B , unsigned K , class A >
std::size_t KeptTree< V , B , K , A >::prune( Handle h )
{
 ADS_PRE( alive( h ) );
 Node & x = f_v[ h ];
 const Handle p = x.parent;
 if( ( p != kNone ) && ( f_v[ p ].child == h ) && ( x.next == kNone ) )
  addLeaf( p );  // first: a throw changes nothing
 // h unlinked from its siblings and its parent
 if( x.prev != kNone )
  f_v[ x.prev ].next = x.next;
 else if( p != kNone )
  f_v[ p ].child = x.next;
 else
  f_root = x.next;
 if( x.next != kNone )
  f_v[ x.next ].prev = x.prev;
 // the leaves of the subtree out of the map, by a walk in preorder along
 // the links, with no stack
 for( Handle y = h ; ; ) {
  const Node & n = f_v[ y ];
  if( n.child != kNone ) {
   y = n.child;
   continue;
   }
  dropLeaf( y );
  while( ( y != h ) && ( f_v[ y ].next == kNone ) )
   y = f_v[ y ].parent;
  if( y == h )
   break;
  y = f_v[ y ].next;
  }
 // the nodes erased in postorder: down the first children to a node with
 // none, erased, then its next sibling or its parent, which has lost it
 std::size_t k = 0;
 for( Handle y = h ; ; ) {
  while( f_v[ y ].child != kNone )
   y = f_v[ y ].child;
  const Handle nx = f_v[ y ].next , py = f_v[ y ].parent;
  f_v.erase( y );
  ++k;
  if( y == h )
   break;
  f_v[ py ].child = nx;
  y = ( nx != kNone ) ? nx : py;
  }
 ADS_INVARIANT( valid() );
 return( k );
 }

template< class V , class B , unsigned K , class A >
template< class F >
std::size_t KeptTree< V , B , K , A >::compact( F && f )
{
 // the moves recorded, the links renumbered by them, the leaves keyed
 // again
 std::vector< Handle > R( f_v.slots() );
 for( std::size_t i = 0 ; i < R.size() ; ++i )
  R[ i ] = Handle( i );
 const std::size_t m = f_v.compact( [ & ]( Handle o , Handle n ) {
  R[ o ] = n;
  f( o , n );
  } );
 auto map = [ &R ]( Handle & h ) {
  if( h != kNone )
   h = R[ h ];
  };
 for( Handle h = f_v.firstAlive() ; h != kNone ; h = f_v.nextAlive( h + 1 ) ) {
  Node & x = f_v[ h ];
  map( x.parent );
  map( x.child );
  map( x.next );
  map( x.prev );
  }
 map( f_root );
 f_leaf.clear();
 for( Handle h = f_v.firstAlive() ; h != kNone ; h = f_v.nextAlive( h + 1 ) )
  if( f_v[ h ].child == kNone )
   addLeaf( h );
 ADS_INVARIANT( valid() );
 return( m );
 }

template< class V , class B , unsigned K , class A >
template< class Keep , class F >
void KeptTree< V , B , K , A >::visit( Keep && keep , F && f ) const
{
 std::vector< Handle > S;
 for( Handle r = f_root ; r != kNone ; r = f_v[ r ].next )
  S.push_back( r );
 std::reverse( S.begin() , S.end() );
 while( ! S.empty() ) {
  const Handle h = S.back();
  S.pop_back();
  const Node & x = f_v[ h ];
  if( ! keep( h , x ) )
   continue;
  f( h , x );
  const std::size_t s = S.size();
  for( Handle c = x.child ; c != kNone ; c = f_v[ c ].next )
   S.push_back( c );
  std::reverse( S.begin() + std::ptrdiff_t( s ) , S.end() );
  }
 }

template< class V , class B , unsigned K , class A >
template< class F >
void KeptTree< V , B , K , A >::leaves( B lo , B hi , F && f ) const
{
 f_leaf.forRange( Key( lo , 0 ) , Key( hi , 0 ) ,
		  [ & ]( const Key & k , char ) {
  f( k.second , f_v[ k.second ] );
  } );
 }

template< class V , class B , unsigned K , class A >
auto KeptTree< V , B , K , A >::minLeaf( void ) const -> Handle
{
 return( f_leaf.empty() ? kNone : ( *f_leaf.begin() ).first.second );
 }

template< class V , class B , unsigned K , class A >
bool KeptTree< V , B , K , A >::valid( void ) const
{
 std::size_t leaves = 0;
 bool ok = true;
 f_v.forEach( [ & ]( Handle h , const Node & x ) {
  if( ( x.parent != kNone ) && ! f_v.alive( x.parent ) )
   ok = false;
  if( ( x.next != kNone ) &&
      ( ( ! f_v.alive( x.next ) ) || ( f_v[ x.next ].prev != h ) ||
	( f_v[ x.next ].parent != x.parent ) ) )
   ok = false;
  if( ( x.prev == kNone ) && ( x.parent != kNone ) &&
      ( f_v[ x.parent ].child != h ) )
   ok = false;
  if( ( x.prev == kNone ) && ( x.parent == kNone ) && ( f_root != h ) )
   ok = false;
  if( x.child == kNone ) {
   ++leaves;
   if( ! f_leaf.contains( Key( x.bound , h ) ) )
    ok = false;
   }
  else if( ( ! f_v.alive( x.child ) ) || ( f_v[ x.child ].parent != h ) ||
	   ( f_v[ x.child ].prev != kNone ) )
   ok = false;
  } );
 return( ok && ( leaves == f_leaf.size() ) &&
	  ( ( f_root == kNone ) ||
	    ( f_v.alive( f_root ) && ( f_v[ f_root ].parent == kNone ) ) ) );
 }

/*--------------------------------------------------------------------------*/

}  // end( namespace ADS )

/*--------------------------------------------------------------------------*/
/*------------------------- End File KeptTree.tpp --------------------------*/
/*--------------------------------------------------------------------------*/
