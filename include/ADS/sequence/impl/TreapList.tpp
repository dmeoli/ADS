/*--------------------------------------------------------------------------*/
/*--------------------------- File TreapList.tpp ---------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * The operations of TreapList [see `TreapList.h`], with their contracts.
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

template< class T >
void TreapList< T >::rotateRight( Ptr & t )
{
 Ptr l = std::move( t->left );
 t->left = std::move( l->right );
 update( t );
 l->right = std::move( t );
 t = std::move( l );
 update( t );
 }

template< class T >
void TreapList< T >::rotateLeft( Ptr & t )
{
 Ptr r = std::move( t->right );
 t->right = std::move( r->left );
 update( t );
 r->left = std::move( t );
 t = std::move( r );
 update( t );
 }

template< class T >
auto TreapList< T >::nodeAt( std::size_t i ) const -> Node *
{
 Node * t = f_root.get();
 for( std::size_t l ; i != ( l = sz( t->left ) ) ; )
  if( i < l )
   t = t->left.get();
  else {
   i -= l + 1;
   t = t->right.get();
   }
 return( t );
 }

template< class T >
const T & TreapList< T >::get( std::size_t i ) const
{
 ADS_PRE( i < size() );
 return( nodeAt( i )->item );
 }

template< class T >
void TreapList< T >::set( std::size_t i , const T & v )
{
 ADS_PRE( i < size() );
 nodeAt( i )->item = v;
 }

template< class T >
void TreapList< T >::add( Ptr & root , std::size_t i , const T & v )
{
 // down by the sizes to the leaf between the items i - 1 and i, the links
 // of the path kept, then the new node rotated up: no recursion, so that a
 // sequence of any shape is served, each link with its side (left)
 ADS::detail::InlineVector< std::pair< Ptr * , bool > , kPath > P;
 Ptr * t = &root;
 while( *t ) {
  Node * u = t->get();
  const bool left = i <= sz( u->left );
  P.emplace_back( t , left );
  if( left )
   t = &u->left;
  else {
   i -= sz( u->left ) + 1;
   t = &u->right;
   }
  }
 *t = std::make_unique< Node >( Node{ v , f_g() , 1 , nullptr , nullptr } );
 std::size_t j = P.size();
 for( ; j > 0 ; --j ) {  // up the heap
  Ptr & p = *P[ j - 1 ].first;
  if( P[ j - 1 ].second ) {
   if( p->left->priority <= p->priority )
    break;
   rotateRight( p );
   }
  else {
   if( p->right->priority <= p->priority )
    break;
   rotateLeft( p );
   }
  }
 for( ; j > 0 ; --j )  // the nodes above, one more each
  ++( *P[ j - 1 ].first )->s;
 }

template< class T >
void TreapList< T >::add( std::size_t i , const T & v )
{
 ADS_PRE( i <= size() );
 add( f_root , i , v );
 ADS_INVARIANT( valid( f_root ) );
 }

template< class T >
T TreapList< T >::remove( Ptr & root , std::size_t i )
{
 // down by the sizes to the node of index i, then the node rotated down
 // until it has a child at most; the sizes of the path recomputed from
 // the bottom
 ADS::detail::InlineVector< Ptr * , kPath > P;
 Ptr * t = &root;
 for( std::size_t l ; i != ( l = sz( ( *t )->left ) ) ; ) {
  P.push_back( t );
  if( i < l )
   t = &( *t )->left;
  else {
   i -= l + 1;
   t = &( *t )->right;
   }
  }
 T v = std::move( ( *t )->item );
 for( ; ; ) {
  Node * u = t->get();
  if( ! u->left ) {  // one child at most: away
   *t = std::move( u->right );
   break;
   }
  if( ! u->right ) {
   *t = std::move( u->left );
   break;
   }
  P.push_back( t );
  if( u->left->priority > u->right->priority ) {  // down, the child of
   rotateRight( *t );                             // larger priority up
   t = &( *t )->right;
   }
  else {
   rotateLeft( *t );
   t = &( *t )->left;
   }
  }
 for( std::size_t j = P.size() ; j > 0 ; --j )
  update( *P[ j - 1 ] );
 return( v );
 }

template< class T >
T TreapList< T >::remove( std::size_t i )
{
 ADS_PRE( i < size() );
 T v = remove( f_root , i );
 ADS_INVARIANT( valid( f_root ) );
 return( v );
 }

template< class T >
auto TreapList< T >::split( Ptr t , std::size_t i ) -> std::pair< Ptr , Ptr >
{
 // down the path of the index i, each node to the first part (with its
 // left subtree) or to the second (with its right one); the sizes of the
 // path recomputed from the bottom
 Ptr a , b;
 Ptr *la = &a , *lb = &b;  // the free links of the two parts
 ADS::detail::InlineVector< Node * , kPath > P;
 while( t ) {
  Node * u = t.get();
  P.push_back( u );
  if( i <= sz( u->left ) ) {
   Ptr n = std::move( u->left );
   *lb = std::move( t );
   lb = &u->left;
   t = std::move( n );
   }
  else {
   i -= sz( u->left ) + 1;
   Ptr n = std::move( u->right );
   *la = std::move( t );
   la = &u->right;
   t = std::move( n );
   }
  }
 for( std::size_t j = P.size() ; j > 0 ; --j )
  P[ j - 1 ]->s = 1 + sz( P[ j - 1 ]->left ) + sz( P[ j - 1 ]->right );
 return( std::pair< Ptr , Ptr >( std::move( a ) , std::move( b ) ) );
 }

template< class T >
auto TreapList< T >::join( Ptr a , Ptr b ) -> Ptr
{
 // down the right spine of a and the left one of b, the root of higher
 // priority first; the sizes of the path recomputed from the bottom
 Ptr r;
 Ptr * t = &r;
 ADS::detail::InlineVector< Node * , kPath > P;
 while( a && b ) {
  if( a->priority > b->priority ) {
   Ptr n = std::move( a->right );
   *t = std::move( a );
   a = std::move( n );
   P.push_back( t->get() );
   t = &( *t )->right;
   }
  else {
   Ptr n = std::move( b->left );
   *t = std::move( b );
   b = std::move( n );
   P.push_back( t->get() );
   t = &( *t )->left;
   }
  }
 *t = a ? std::move( a ) : std::move( b );
 for( std::size_t j = P.size() ; j > 0 ; --j )
  P[ j - 1 ]->s = 1 + sz( P[ j - 1 ]->left ) + sz( P[ j - 1 ]->right );
 return( r );
 }

template< class T >
auto TreapList< T >::truncate( std::size_t i ) -> TreapList
{
 ADS_PRE( i <= size() );
 TreapList r( f_g() );
 auto [ a , b ] = split( std::move( f_root ) , i );
 f_root = std::move( a );
 r.f_root = std::move( b );
 ADS_INVARIANT( valid( f_root ) && valid( r.f_root ) );
 return( r );
 }

template< class T >
void TreapList< T >::absorb( TreapList & s )
{
 if( &s == this )
  return;
 f_root = join( std::move( f_root ) , std::move( s.f_root ) );
 ADS_INVARIANT( valid( f_root ) );
 }

template< class T >
bool TreapList< T >::valid( const Ptr & t )
{
 std::vector< const Node * > S;  // no recursion
 if( t )
  S.push_back( t.get() );
 while( ! S.empty() ) {
  const Node * u = S.back();
  S.pop_back();
  if( ( u->left && ( u->left->priority > u->priority ) ) ||
      ( u->right && ( u->right->priority > u->priority ) ) ||
      ( u->s != 1 + sz( u->left ) + sz( u->right ) ) )
   return( false );
  if( u->left )
   S.push_back( u->left.get() );
  if( u->right )
   S.push_back( u->right.get() );
  }
 return( true );
 }

template< class T >
void TreapList< T >::release( Ptr & t )
{
 while( t ) {  // by rotations, with no stack
  if( t->left ) {
   Ptr l = std::move( t->left );
   t->left = std::move( l->right );
   l->right = std::move( t );
   t = std::move( l );
   }
  else
   t = std::move( t->right );
  }
 }

template< class T >
TreapList< T >::~TreapList()
{
 release( f_root );
 }

template< class T >
auto TreapList< T >::operator=( TreapList && o ) noexcept -> TreapList &
{
 if( this != &o ) {
  release( f_root );
  f_root = std::move( o.f_root );
  f_g = o.f_g;
  }
 return( *this );
 }

/*--------------------------------------------------------------------------*/

}  // end( namespace ADS )

/*--------------------------------------------------------------------------*/
/*------------------------- End File TreapList.tpp -------------------------*/
/*--------------------------------------------------------------------------*/
