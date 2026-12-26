/*--------------------------------------------------------------------------*/
/*----------------------------- File Treap.tpp -----------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * The operations of Treap [see Treap.h], with their contracts.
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

template< std::totally_ordered K , class V >
Treap< K , V >::Treap( std::uint64_t seed ) : f_g( seed )
{ }

template< std::totally_ordered K , class V >
std::optional< V > Treap< K , V >::lookup( const K & k ) const
{
 return( searchTreeLookup( f_root.get() , k ) );
 }

template< std::totally_ordered K , class V >
void Treap< K , V >::rotateRight( Ptr & t )
{
 Ptr l = std::move( t->left );
 t->left = std::move( l->right );
 update( t );
 l->right = std::move( t );
 t = std::move( l );
 update( t );
 }

template< std::totally_ordered K , class V >
void Treap< K , V >::rotateLeft( Ptr & t )
{
 Ptr r = std::move( t->right );
 t->right = std::move( r->left );
 update( t );
 r->left = std::move( t );
 t = std::move( r );
 update( t );
 }

template< std::totally_ordered K , class V >
bool Treap< K , V >::insert( Ptr & root , const K & k , const V & v )
{
 // down to the place of k, the links of the path kept, then the new node
 // rotated up while its priority beats its parent's: no recursion, so that
 // a treap of any shape is served
 ADS::detail::InlineVector< Ptr * , kPath > P;
 Ptr * t = &root;
 while( *t ) {
  Node * u = t->get();
  if( k < u->key ) {
   P.push_back( t );
   t = &u->left;
   }
  else if( u->key < k ) {
   P.push_back( t );
   t = &u->right;
   }
  else {
   u->value = v;
   return( false );
   }
  }
 *t = std::make_unique< Node >( Node{ k , v , f_g() , 1 , nullptr ,
				      nullptr } );
 std::size_t i = P.size();
 for( ; i > 0 ; --i ) {  // up the heap
  Ptr & p = *P[ i - 1 ];
  if( k < p->key ) {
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
 for( ; i > 0 ; --i )  // the nodes above, one more each
  ++( *P[ i - 1 ] )->s;
 return( true );
 }

template< std::totally_ordered K , class V >
void Treap< K , V >::insert( const K & k , const V & v )
{
 if( insert( f_root , k , v ) )
  ++f_size;
 ADS_POST( contains( k ) );
 ADS_INVARIANT( valid( f_root , nullptr , nullptr ) );
 }

template< std::totally_ordered K , class V >
bool Treap< K , V >::remove( Ptr & root , const K & k )
{
 // down to the node of k, then the node rotated down, the child of higher
 // priority up, until it has a child at most; the sizes of the path
 // recomputed from the bottom
 ADS::detail::InlineVector< Ptr * , kPath > P;
 Ptr * t = &root;
 while( *t && ( k < ( *t )->key || ( *t )->key < k ) ) {
  P.push_back( t );
  t = k < ( *t )->key ? &( *t )->left : &( *t )->right;
  }
 if( ! *t )
  return( false );
 for( ; ; ) {
  Node * u = t->get();
  if( ! u->left ) {  // a leaf, or one child: away
   *t = std::move( u->right );
   break;
   }
  if( ! u->right ) {
   *t = std::move( u->left );
   break;
   }
  P.push_back( t );
  if( u->left->priority > u->right->priority ) {  // down, the child of
   rotateRight( *t );                             // higher priority up
   t = &( *t )->right;
   }
  else {
   rotateLeft( *t );
   t = &( *t )->left;
   }
  }
 for( std::size_t i = P.size() ; i > 0 ; --i )
  update( *P[ i - 1 ] );
 return( true );
 }

template< std::totally_ordered K , class V >
void Treap< K , V >::remove( const K & k )
{
 const detail::Kept k0( k );  // k may be the key removed
 if( remove( f_root , k ) )
  --f_size;
 ADS_POST( ! contains( *k0 ) );
 ADS_INVARIANT( valid( f_root , nullptr , nullptr ) );
 }

template< std::totally_ordered K , class V >
void Treap< K , V >::release( Ptr & t )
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

template< std::totally_ordered K , class V >
Treap< K , V >::~Treap()
{
 release( f_root );
 }

template< std::totally_ordered K , class V >
auto Treap< K , V >::operator=( Treap && o ) noexcept -> Treap &
{
 if( this != &o ) {
  release( f_root );
  f_root = std::move( o.f_root );
  f_size = std::exchange( o.f_size , 0 );
  f_g = o.f_g;
  }
 return( *this );
 }

template< std::totally_ordered K , class V >
bool Treap< K , V >::contains( const K & k ) const
{
 return( lookup( k ).has_value() );
 }

template< std::totally_ordered K , class V >
std::size_t Treap< K , V >::size( void ) const
{
 return( f_size );
 }

template< std::totally_ordered K , class V >
int Treap< K , V >::height( const Ptr & t )
{
 int h = -1;
 std::vector< std::pair< const Node * , int > > S;  // no recursion
 if( t )
  S.emplace_back( t.get() , 0 );
 while( ! S.empty() ) {
  const auto [ u , d ] = S.back();
  S.pop_back();
  h = std::max( h , d );
  if( u->left )
   S.emplace_back( u->left.get() , d + 1 );
  if( u->right )
   S.emplace_back( u->right.get() , d + 1 );
  }
 return( h );
 }

template< std::totally_ordered K , class V >
int Treap< K , V >::height( void ) const
{
 return( height( f_root ) );
 }

template< std::totally_ordered K , class V >
template< class F >
void Treap< K , V >::forEach( F && f ) const
{
 visit( f_root , f );
 }

template< std::totally_ordered K , class V >
template< class F >
void Treap< K , V >::visit( const Ptr & t , F & f )
{
 std::vector< const Node * > S;  // the in-order visit, with no recursion
 for( const Node * u = t.get() ; u || ! S.empty() ; ) {
  if( u ) {
   S.push_back( u );
   u = u->left.get();
   }
  else {
   u = S.back();
   S.pop_back();
   f( u->key , u->value );
   u = u->right.get();
   }
  }
 }

template< std::totally_ordered K , class V >
bool Treap< K , V >::valid( const Ptr & t , const K * lo , const K * hi )
{
 struct Item
 {
  const Node * u;
  const K *lo , *hi;
  };
 // no recursion, and no allocation below a depth of kPath: the check of
 // an operation does not throw where the operation itself would not
 ADS::detail::InlineVector< Item , kPath > S;
 if( t )
  S.push_back( Item{ t.get() , lo , hi } );
 while( ! S.empty() ) {
  const Item e = S.back();
  S.pop_back();
  const Node * u = e.u;
  if( ( e.lo && ! ( *e.lo < u->key ) ) || ( e.hi && ! ( u->key < *e.hi ) ) )
   return( false );
  if( ( u->left && ( u->left->priority > u->priority ) ) ||
      ( u->right && ( u->right->priority > u->priority ) ) ||
      ( u->s != 1 + sz( u->left ) + sz( u->right ) ) )
   return( false );
  if( u->left )
   S.push_back( Item{ u->left.get() , e.lo , &u->key } );
  if( u->right )
   S.push_back( Item{ u->right.get() , &u->key , e.hi } );
  }
 return( true );
 }

template< std::totally_ordered K , class V >
auto Treap< K , V >::lowerBound( const K & k ) const
  -> std::optional< std::pair< K , V > >
{
 return( searchTreeLowerBoundEntry( f_root.get() , k ) );
 }

template< std::totally_ordered K , class V >
const K * Treap< K , V >::findKey( const K & k ) const
{
 return( searchTreeFindKey( f_root.get() , k ) );
 }

template< std::totally_ordered K , class V >
const K * Treap< K , V >::lowerBoundKey( const K & k ) const
{
 return( searchTreeLowerBoundKey( f_root.get() , k ) );
 }

template< std::totally_ordered K , class V >
std::pair< K , V > Treap< K , V >::select( std::size_t i ) const
{
 const Node * t = searchTreeSelect( f_root.get() , i );
 return( std::pair< K , V >( t->key , t->value ) );
 }

template< std::totally_ordered K , class V >
std::size_t Treap< K , V >::rank( const K & k ) const
{
 return( searchTreeRank( f_root.get() , k ) );
 }

template< std::totally_ordered K , class V >
auto Treap< K , V >::fromSorted( const std::vector< std::pair< K , V > > & A ,
				std::uint64_t seed ) -> Treap
{
 ADS_PRE( std::adjacent_find( A.begin() , A.end() ,
			      []( const auto & a , const auto & b ) {
			       return( ! ( a.first < b.first ) );
			       } ) == A.end() );
 Treap T( seed );
 std::vector< Ptr > S;               // the right spine, the root
 for( const auto & [ k , v ] : A ) {  // first; a node owns its left
  Ptr u = std::make_unique< Node >(  // subtree, and its right one
    Node{ k , v , T.f_g() , 1 , nullptr , nullptr } );  // once popped
  Ptr l;
  while( ! S.empty() && ( S.back()->priority < u->priority ) ) {
   Ptr top = std::move( S.back() );
   S.pop_back();
   top->right = std::move( l );  // the spine below it, done
   update( top );
   l = std::move( top );
   }
  u->left = std::move( l );
  S.push_back( std::move( u ) );
  }
 Ptr l;
 while( ! S.empty() ) {
  Ptr top = std::move( S.back() );
  S.pop_back();
  top->right = std::move( l );
  update( top );
  l = std::move( top );
  }
 T.f_root = std::move( l );
 T.f_size = A.size();
 ADS_INVARIANT( T.valid( T.f_root , nullptr , nullptr ) );
 return( T );
 }

/*--------------------------------------------------------------------------*/
/*------------------------------ TreapNodes --------------------------------*/
/*--------------------------------------------------------------------------*/

template< std::totally_ordered K , class V >
struct TreapNodes
{
 using T = Treap< K , V >;
 using Node = typename T::Node;
 using Key = K;
 using Value = V;
 using Rank = int;

 static Node * nil( void ) { return( nullptr ); }
 static Node * left( const Node * t ) { return( t->left.get() ); }
 static Node * right( const Node * t ) { return( t->right.get() ); }
 static const K & key( const Node * t ) { return( t->key ); }
 static V & value( Node * t ) { return( t->value ); }
 static std::size_t size( const Node * t ) { return( t ? t->s : 0 ); }
 static std::uint64_t priority( const Node * t ) { return( t->priority ); }
 static void expose( Node * t , Node *& l , Node *& r ) {
  l = t->left.release();
  r = t->right.release();
  }
 static Node * connect( Node * m , Node * l , Node * r ) {
  m->left.reset( l );
  m->right.reset( r );
  m->s = 1 + size( l ) + size( r );
  return( m );
  }
 static void dispose( Node * t ) { delete t; }
 static Rank rank( const Node * ) { return( 0 ); }
 static Rank childRank( const Node * , Rank , const Node * ) { return( 0 ); }
 static std::pair< Node * , Rank > join( Node * l , Rank , Node * m ,
					 Node * r ,
					Rank ) {
  return(
    std::pair< Node * , Rank >( TreapJoin< TreapNodes >::join( l , m , r ) ,
				0 ) );
  }

 static Node * take( T & t ) {
  t.f_size = 0;
  return( t.f_root.release() );
  }
 static void put( T & t , Node * r ) {
  T::release( t.f_root );
  t.f_root.reset( r );
  t.f_size = size( r );
  }
 static Node * peek( const T & t ) { return( t.f_root.get() ); }
 static T fresh( T & t ) { return( T( t.f_g() ) ); }
 static bool valid( const T & t ) {
  return( t.valid( t.f_root , nullptr , nullptr ) &&
	   ( t.f_size == size( t.f_root.get() ) ) );
  }
 static std::uint64_t salt( T & t ) { return( t.f_g() ); }
 static Node * make( const K & k , const V & v , std::uint64_t s ,
		     std::size_t i ) {
  return( new Node{
    k , v , splitmix64( s + 0x9e3779b97f4a7c15ULL * std::uint64_t( i ) ) , 1 ,
    nullptr , nullptr } );
  }
 };

/*--------------------------------------------------------------------------*/

}  // end( namespace ADS )

/*--------------------------------------------------------------------------*/
/*--------------------------- End File Treap.tpp ---------------------------*/
/*--------------------------------------------------------------------------*/
