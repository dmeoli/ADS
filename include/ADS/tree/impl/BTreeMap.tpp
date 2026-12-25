/*--------------------------------------------------------------------------*/
/*--------------------------- File BTreeMap.tpp ----------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * The operations of BTreeMap [see BTreeMap.h], with their contracts. The
 * hot ones are inline: a member of a template defined out of its class is
 * not, and the compiler would call it rather than expand it in the loop of
 * the caller.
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

#include <vector>

namespace ADS
{

#define ADS_BTM_T                                                             \
 template< class K, class V, class Less, std::size_t B, bool R, class A >     \
  requires std::default_initializable< K > && std::default_initializable< V >
#define ADS_BTM BTreeMap< K, V, Less, B, R, A, NoObservers >

/*--------------------------------------------------------------------------*/
/*------------------------------ THE NODES ---------------------------------*/
/*--------------------------------------------------------------------------*/

ADS_BTM_T
template< class N >
inline N * ADS_BTM::make( void )
{
 N * x;
 if constexpr( std::is_same_v< N , Leaf > )
  x = f_leaves.make();
 else
  x = f_inners.make();
 if constexpr( FAST )
  std::fill( std::begin( x->k ) , std::end( x->k ) , pad() );
 return( x );
 }

ADS_BTM_T
inline void ADS_BTM::free( Leaf * x ) noexcept
{
 f_leaves.free( x );
 }

ADS_BTM_T
inline void ADS_BTM::free( Inner * x ) noexcept
{
 f_inners.free( x );
 }

ADS_BTM_T
inline void ADS_BTM::clean( K * a , std::size_t from , std::size_t to )
{
 for( std::size_t i = from ; i < to ; ++i )
  if constexpr( FAST )
   a[ i ] = pad();
  else
   a[ i ] = K();
 }

ADS_BTM_T
inline std::size_t ADS_BTM::total( const void * x , int h )
{
 if( h == 1 )
  return( static_cast< const Leaf * >( x )->n );
 const Inner * u = static_cast< const Inner * >( x );
 std::size_t t = 0;
 if constexpr( R )
  for( std::uint32_t j = 0 ; j <= u->n ; ++j )
   t += u->cnt[ j ];
 return( t );
 }

ADS_BTM_T
inline void ADS_BTM::recount( Inner * u , int h , std::uint32_t from ,
			      std::uint32_t to )
{
 if constexpr( R )
  for( std::uint32_t j = from ; ( j < to ) && ( j <= u->n ) ; ++j )
   u->cnt[ j ] = total( u->c[ j ] , h - 1 );
 else {
  ( void )u;
  ( void )h;
  ( void )from;
  ( void )to;
  }
 }

ADS_BTM_T
inline void ADS_BTM::fetch( const void * x , std::size_t bytes )
{
 const char * p = static_cast< const char * >( x );
 for( std::size_t o = 0 ; o < bytes ; o += 64 )
  ADS::detail::prefetchLine( p + o );
 }

ADS_BTM_T
template< std::size_t C >
inline std::size_t ADS_BTM::place( const K * a , std::uint32_t n ,
				   const K & x ) const
{
 if constexpr( FAST ) {  // all the places, padded
  ( void )n;
  return( detail::countLess< C >( a , x ) );
  }
 else
  return( std::size_t( std::lower_bound( a , a + n , x , f_less ) - a ) );
 }

ADS_BTM_T
inline bool ADS_BTM::equal( const K & a , const K & b ) const
{
 if constexpr( FAST )
  return( a == b );
 else
  return( ! f_less( b , a ) );  // a is not smaller than b
 }

ADS_BTM_T
template< bool Values >
inline auto ADS_BTM::descend( const K & x , const Inner ** up ,
			      std::uint32_t * at ) const -> const Leaf *
{
 const void * u = f_root;
 for( int h = f_height ; h > 1 ; --h ) {
  const Inner * w = static_cast< const Inner * >( u );
  const auto i = std::uint32_t( place< I >( w->k , w->n , x ) );
  u = w->c[ i ];
  fetch( u , h > 2    ? I * sizeof( K )
	    : Values ? sizeof( Leaf )
		     : L * sizeof( K ) );
  if( up && ( h == 2 ) ) {
   *up = w;
   *at = i;
   }
  }
 return( static_cast< const Leaf * >( u ) );
 }

ADS_BTM_T
auto ADS_BTM::edge( bool right ) const -> const Inner *
{
 if( f_height < 2 )
  return( nullptr );
 const Inner * u = static_cast< const Inner * >( f_root );
 for( int h = f_height ; h > 2 ; --h )
  u = static_cast< const Inner * >( u->c[ right ? u->n : 0 ] );
 return( u );
 }

ADS_BTM_T
inline auto ADS_BTM::descend( const K & x , Step * path ) const
  -> const Leaf *
{
 const void * u = f_root;
 for( int h = f_height , d = 0 ; h > 1 ; --h , ++d ) {
  Inner * w = static_cast< Inner * >( const_cast< void * >( u ) );
  const auto i = std::uint32_t( place< I >( w->k , w->n , x ) );
  path[ d ] = Step{ w , i };
  u = w->c[ i ];
  fetch( u , h > 2 ? I * sizeof( K ) : sizeof( Leaf ) );
  }
 return( static_cast< const Leaf * >( u ) );
 }

/*--------------------------------------------------------------------------*/
/*--------------------------- CONSTRUCTORS ---------------------------------*/
/*--------------------------------------------------------------------------*/

ADS_BTM_T
ADS_BTM::BTreeMap( Less less ) : f_less( std::move( less ) )
{ }

ADS_BTM_T
ADS_BTM::BTreeMap( Less less , const A & alloc )
    : f_less( std::move( less ) ) ,
      f_leaves( std::size_t( 1 ) << 24 ,
		typename Leaves::allocator_type( alloc ) ) ,
      f_inners( std::size_t( 1 ) << 24 ,
		typename Inners::allocator_type( alloc ) )
{ }

ADS_BTM_T
ADS_BTM::BTreeMap( const BTreeMap & o )
 requires( PLAIN )
    : f_less( o.f_less )
{
 build( o.begin() , o.end() );
 }

ADS_BTM_T
ADS_BTM::BTreeMap( const BTreeMap & o , const A & alloc )
    : BTreeMap( o.f_less , alloc )
{
 build( o.begin() , o.end() );
 }

ADS_BTM_T
ADS_BTM::BTreeMap( BTreeMap && o ) noexcept
    : f_less( o.f_less ) , f_leaves( emptyPool( o.f_leaves ) ) ,
      f_inners( emptyPool( o.f_inners ) )
{
 exchange( o );
 }

ADS_BTM_T
ADS_BTM::BTreeMap( BTreeMap && o , const A & alloc )
    : BTreeMap( o.f_less , alloc )
{
 if( get_allocator() == o.get_allocator() )
  exchange( o );
 else {
  build( o.begin() , o.end() );
  o.clear();
  }
 }

ADS_BTM_T
auto ADS_BTM::operator=( BTreeMap o ) noexcept -> BTreeMap &
 requires( PLAIN )
{
 swap( o );
 return( *this );
 }

ADS_BTM_T
ADS_BTM::~BTreeMap()
{
 clear();
 }

ADS_BTM_T
void ADS_BTM::swap( BTreeMap & o ) noexcept( detail::swapNoexcept< A > )
{
 detail::swapCheck( get_allocator() , o.get_allocator() );
 exchange( o );
 }

ADS_BTM_T
void ADS_BTM::exchange( BTreeMap & o ) noexcept
{
 std::swap( f_root , o.f_root );
 std::swap( f_first , o.f_first );
 std::swap( f_last , o.f_last );
 std::swap( f_size , o.f_size );
 std::swap( f_height , o.f_height );
 std::swap( f_less , o.f_less );
 f_leaves.swap( o.f_leaves );
 f_inners.swap( o.f_inners );
 }

ADS_BTM_T
void ADS_BTM::destroy( void * x , int h ) noexcept
{
 if( h == 1 ) {
  free( static_cast< Leaf * >( x ) );
  return;
  }
 Inner * u = static_cast< Inner * >( x );
 for( std::uint32_t i = 0 ; i <= u->n ; ++i )
  destroy( u->c[ i ] , h - 1 );
 free( u );
 }

ADS_BTM_T
void ADS_BTM::clear( void )
{
 if( f_root ) {
  if constexpr( std::is_trivially_destructible_v< K > &&
		std::is_trivially_destructible_v< V > ) {
   if constexpr( PLAIN ) {
    Leaves().swap( f_leaves );  // the blocks, all at once
    Inners().swap( f_inners );
    }
   else {
    emptyPool( f_leaves ).swap( f_leaves );
    emptyPool( f_inners ).swap( f_inners );
    }
   }
  else
   destroy( f_root , f_height );
  }
 f_root = nullptr;
 f_first = f_last = nullptr;
 f_size = 0;
 f_height = 0;
 }

/*--------------------------------------------------------------------------*/
/*------------------------------ SEARCHES ----------------------------------*/
/*--------------------------------------------------------------------------*/

ADS_BTM_T
inline const V * ADS_BTM::find( const K & k ) const
{
 if( ! f_root )
  return( nullptr );
 const Leaf * x = descend< true >( k );
 const std::size_t p = place< L >( x->k , x->n , k );
 if( ( p < x->n ) && equal( x->k[ p ] , k ) )
  return( &x->v[ p ] );
 return( nullptr );
 }

ADS_BTM_T
inline V * ADS_BTM::find( const K & k )
{
 return( const_cast< V * >( std::as_const( *this ).find( k ) ) );
 }

ADS_BTM_T
inline std::optional< V > ADS_BTM::lookup( const K & k ) const
{
 const V * v = find( k );
 return( v ? std::optional< V >( *v ) : std::nullopt );
 }

ADS_BTM_T
inline bool ADS_BTM::contains( const K & k ) const
{
 return( find( k ) != nullptr );
 }

ADS_BTM_T
std::size_t ADS_BTM::size( void ) const
{
 return( f_size );
 }

ADS_BTM_T
bool ADS_BTM::empty( void ) const
{
 return( f_size == 0 );
 }

ADS_BTM_T
int ADS_BTM::height( void ) const
{
 return( f_height );
 }

ADS_BTM_T
std::size_t ADS_BTM::bytes( void ) const
{
 return( sizeof( *this ) + f_leaves.bytes() + f_inners.bytes() );
 }

ADS_BTM_T
auto ADS_BTM::begin( void ) const -> const_iterator
{
 return( const_iterator( this , f_first , 0 , edge( false ) , 0 ) );
 }

ADS_BTM_T
auto ADS_BTM::end( void ) const -> const_iterator
{
 return( const_iterator( this , nullptr , 0 , nullptr , 0 ) );
 }

ADS_BTM_T
inline auto ADS_BTM::lowerBound( const K & k ) const -> const_iterator
{
 if( ! f_root )
  return( end() );
 const Inner * u = nullptr;
 std::uint32_t c = 0;
 const Leaf * x = descend< false >( k , &u , &c );
 return( const_iterator(
   this , x , std::uint32_t( place< L >( x->k , x->n , k ) ) , u , c ) );
 }

ADS_BTM_T
inline auto ADS_BTM::upperBound( const K & k ) const -> const_iterator
{
 if( ! f_root )
  return( end() );
 const Inner * u = nullptr;
 std::uint32_t c = 0;
 const Leaf * x = descend< false >( k , &u , &c );  // where k would be
 std::size_t p;
 if constexpr( FAST ) {
  p = detail::countLess< L , true >( x->k , k );
  p = std::min< std::size_t >( p , x->n );  // k may be the padding
  }
 else
  p = std::size_t( std::upper_bound( x->k , x->k + x->n , k ,
				     f_less ) - x->k );
 return( const_iterator( this , x , std::uint32_t( p ) , u , c ) );
 }

ADS_BTM_T
template< class F >
void ADS_BTM::forEach( F && f ) const
{
 for( const_iterator it = begin() ; it.f_l ; ++it )
  f( it.f_l->k[ it.f_i ] , it.f_l->v[ it.f_i ] );
 }

ADS_BTM_T
template< class F >
void ADS_BTM::forRange( const K & lo , const K & hi , F && f ) const
{
 for( const_iterator it = lowerBound( lo ) ; it.f_l ; ++it ) {
  if( ! f_less( it.f_l->k[ it.f_i ] , hi ) )
   return;
  f( it.f_l->k[ it.f_i ] , it.f_l->v[ it.f_i ] );
  }
 }

ADS_BTM_T
std::size_t ADS_BTM::rank( const K & k ) const
 requires R
{
 std::size_t r = 0;
 if( ! f_root )
  return( 0 );
 const void * x = f_root;
 for( int h = f_height ; h > 1 ; --h ) {  // the children before the way
  const Inner * u = static_cast< const Inner * >( x );
  const auto i = std::uint32_t( place< I >( u->k , u->n , k ) );
  for( std::uint32_t j = 0 ; j < i ; ++j )
   r += u->cnt[ j ];
  x = u->c[ i ];
  }
 const Leaf * l = static_cast< const Leaf * >( x );
 r += place< L >( l->k , l->n , k );
 ADS_POST( r <= f_size );
 return( r );
 }

ADS_BTM_T
auto ADS_BTM::select( std::size_t i ) const -> const_iterator
 requires R
{
 if( i >= f_size )
  return( end() );
 const void * x = f_root;
 const Inner * up = nullptr;
 std::uint32_t at = 0;
 for( int h = f_height ; h > 1 ; --h ) {  // the child that holds rank i
  const Inner * u = static_cast< const Inner * >( x );
  std::uint32_t j = 0;
  while( i >= u->cnt[ j ] ) {
   i -= u->cnt[ j ];
   ++j;
   }
  if( h == 2 ) {
   up = u;
   at = j;
   }
  x = u->c[ j ];
  }
 return( const_iterator( this , static_cast< const Leaf * >( x ) ,
			  std::uint32_t( i ) , up , at ) );
 }

/*--------------------------------------------------------------------------*/
/*----------------------------- INSERTION ----------------------------------*/
/*--------------------------------------------------------------------------*/

ADS_BTM_T
bool ADS_BTM::insert( const K & k , const V & v )
{
 if constexpr( SMALL ) {  // copies in registers, which the shift spares
  const K a = k;
  const V b = v;
  return( add( a , b ) );
  }
 else
  return( add( k , v ) );
 }

ADS_BTM_T
bool ADS_BTM::add( const K & k , const V & v )
{
 if( ! f_root ) {
  Leaf * x = make< Leaf >();
  try {
   x->k[ 0 ] = k;
   x->v[ 0 ] = v;
   }
  catch( ... ) {
   free( x );
   throw;
   }
  x->n = 1;
  f_root = f_first = f_last = x;
  f_height = 1;
  f_size = 1;
  ADS_POST( contains( k ) );
  return( true );
  }
 if constexpr( ! R )        // past the largest key, in a
  if( ( f_last->n < L ) &&  // leaf with room: no descent,
      f_less( f_last->k[ f_last->n - 1 ] , k ) ) {  // no bound to change
   Leaf * const x = f_last;
   try {
    x->k[ x->n ] = k;
    x->v[ x->n ] = v;
    }
   catch( ... ) {  // the place unused again
    clean( x->k , x->n , x->n + 1 );
    x->v[ x->n ] = V();
    throw;
    }
   ++x->n;
   ++f_size;
   ADS_POST( contains( k ) );
   ADS_INVARIANT( ( f_size > 4096 ) || valid() );
   return( true );
   }
 Step path[ DEPTH ];
 Leaf * x = const_cast< Leaf * >( descend( k , path ) );
 const auto p = std::uint32_t( place< L >( x->k , x->n , k ) );
 if( ( p < x->n ) && equal( x->k[ p ] , k ) ) {
  x->v[ p ] = v;
  return( false );
  }
 if constexpr( ! SMALL )
  if( inside( x , &k ) || inside( x , &v ) ) [[unlikely]]
   return( add( K( k ) , V( v ) ) );  // copies that the shift spares
 if( x->n < L ) [[likely]] {
  std::move_backward( x->k + p , x->k + x->n , x->k + x->n + 1 );
  std::move_backward( x->v + p , x->v + x->n , x->v + x->n + 1 );
  try {
   x->k[ p ] = k;
   x->v[ p ] = v;
   }
  catch( ... ) {  // the shift undone
   std::move( x->k + p + 1 , x->k + x->n + 1 , x->k + p );
   std::move( x->v + p + 1 , x->v + x->n + 1 , x->v + p );
   clean( x->k , x->n , x->n + 1 );
   x->v[ x->n ] = V();
   throw;
   }
  ++x->n;
  if constexpr( R )  // one pair more below the way
   for( int d = 0 ; d + 1 < f_height ; ++d )
    ++path[ d ].u->cnt[ path[ d ].i ];
  }
 else
  split( x , p , k , v , path , f_height - 2 );
 ++f_size;
 ADS_POST( contains( k ) );
 ADS_INVARIANT( ( f_size > 4096 ) || valid() );
 return( true );
 }

ADS_BTM_T
inline bool ADS_BTM::inside( const Leaf * x , const void * a )
{
 const std::less< const void * > lt;
 return( ! lt( a , x ) && lt( a , x + 1 ) );
 }

ADS_BTM_T
void ADS_BTM::split( Leaf * x , std::uint32_t p , const K & k , const V & v ,
		     Step * path , int d )
{
 // all that may throw first, so that a throw leaves the tree as it was:
 // the copies of the pair and of the bound that goes up into the parent,
 // and the new nodes, a leaf and one for each full parent on the way, up
 // to a new root; then only moves
 constexpr std::uint32_t m = ( L + 1 ) / 2;   // L + 1 pairs, m of them in x
 const bool last = ( p == L ) && ! x->next;   // past the largest key
 const bool first = ( p == 0 ) && ! x->prev;  // before the smallest key
 K j = k;
 V w = v;
 K s = last    ? x->k[ L - 1 ]
       : first ? k
       : p < m ? ( p + 1 == m ? k : x->k[ m - 2 ] )
	       : x->k[ m - 1 ];
 int e = d;  // the full parents on the way, which split
 while( ( e >= 0 ) && ( path[ e ].u->n == I ) )
  --e;
 const int need = d - e + ( e < 0 ? 1 : 0 );  // and a new root if all
 Spare spare;
 Leaf * r = make< Leaf >();
 try {
  while( spare.n < need ) {
   spare.u[ spare.n ] = make< Inner >();
   ++spare.n;
   }
  }
 catch( ... ) {
  while( spare.n )
   free( spare.take() );
  free( r );
  throw;
  }
 if constexpr( R )  // one pair more below the way
  for( int e = 0 ; e <= d ; ++e )
   ++path[ e ].u->cnt[ path[ e ].i ];
 if( last ) {
  r->k[ 0 ] = std::move( j );
  r->v[ 0 ] = std::move( w );
  r->n = 1;
  r->prev = x;
  x->next = r;
  f_last = r;
  climb( std::move( s ) , r , path , d , 1 , spare );
  return;
  }
 if( first ) {
  Leaf * l = r;
  l->k[ 0 ] = std::move( j );
  l->v[ 0 ] = std::move( w );
  l->n = 1;
  l->next = x;
  x->prev = l;
  f_first = l;
  climb( std::move( s ) , l , path , d , -1 , spare );
  return;
  }
 if( p < m ) {
  std::move( x->k + m - 1 , x->k + L , r->k );
  std::move( x->v + m - 1 , x->v + L , r->v );
  r->n = L - m + 1;
  std::move_backward( x->k + p , x->k + m - 1 , x->k + m );
  std::move_backward( x->v + p , x->v + m - 1 , x->v + m );
  x->k[ p ] = std::move( j );
  x->v[ p ] = std::move( w );
  }
 else {
  std::move( x->k + m , x->k + L , r->k );
  std::move( x->v + m , x->v + L , r->v );
  const std::uint32_t q = p - m;
  std::move_backward( r->k + q , r->k + L - m , r->k + L - m + 1 );
  std::move_backward( r->v + q , r->v + L - m , r->v + L - m + 1 );
  r->k[ q ] = std::move( j );
  r->v[ q ] = std::move( w );
  r->n = L - m + 1;
  }
 x->n = m;
 clean( x->k , m , L );
 r->next = x->next;
 r->prev = x;
 if( x->next )
  x->next->prev = r;
 else
  f_last = r;
 x->next = r;
 climb( std::move( s ) , r , path , d , 0 , spare );
 }

ADS_BTM_T
void ADS_BTM::climb( K s , void * r , Step * path , int d , int edge ,
		     Spare & spare )
{
 // the child c[ i ] of path[ d ] split, s is the bound of the left part
 // and r the new node, on the right of c[ i ] or, on the left edge of the
 // tree, on its left
 bool before = ( edge < 0 );
 for( ; ; --d ) {
  if( d < 0 ) {  // a new root
   Inner * u = spare.take();
   u->k[ 0 ] = std::move( s );
   u->c[ 0 ] = before ? r : f_root;
   u->c[ 1 ] = before ? f_root : r;
   u->n = 1;
   recount( u , f_height + 1 );
   f_root = u;
   ++f_height;
   return;
   }
  Inner * u = path[ d ].u;
  const std::uint32_t i = path[ d ].i;
  if( u->n < I ) [[likely]] {
   std::move_backward( u->k + i , u->k + u->n , u->k + u->n + 1 );
   std::move_backward( u->c + i + 1 , u->c + u->n + 1 , u->c + u->n + 2 );
   if constexpr( R )  // the counts with the children
    std::copy_backward( u->cnt.begin() + i + 1 , u->cnt.begin() + u->n + 1 ,
			u->cnt.begin() + u->n + 2 );
   u->k[ i ] = std::move( s );
   u->c[ i + 1 ] = r;
   if( before )
    std::swap( u->c[ i ] , u->c[ i + 1 ] );
   ++u->n;
   recount( u , f_height - d , i , i + 2 );  // only the two parts
   return;
   }
  K t[ I + 1 ];  // I + 1 keys, I + 2 children
  void * c[ I + 2 ];
  std::move( u->k , u->k + i , t );
  t[ i ] = std::move( s );
  std::move( u->k + i , u->k + I , t + i + 1 );
  std::copy( u->c , u->c + i + 1 , c );
  c[ i + 1 ] = r;
  std::copy( u->c + i + 1 , u->c + I + 1 , c + i + 2 );
  if( before )
   std::swap( c[ i ] , c[ i + 1 ] );
  // and their counts, those of the two parts of the child split summed
  [[maybe_unused]] std::size_t q[ R ? I + 2 : 1 ];
  if constexpr( R ) {
   std::copy( u->cnt.begin() , u->cnt.begin() + i , q );
   std::copy( u->cnt.begin() + i + 1 , u->cnt.begin() + I + 1 , q + i + 2 );
   q[ i ] = total( c[ i ] , f_height - d - 1 );
   q[ i + 1 ] = total( c[ i + 1 ] , f_height - d - 1 );
   }
  // u keeps m keys, t[ m ] goes up, the new node on its right takes the
  // I - m others; on the edges of the tree u stays almost full, or almost
  // empty, so that the keys inserted in order fill the nodes
  const std::uint32_t m = edge > 0   ? std::uint32_t( I - 1 )
			  : edge < 0 ? 1
				     : std::uint32_t( ( I + 1 ) / 2 );
  Inner * w = spare.take();
  w->prev = u;  // w after u on its level
  w->next = u->next;
  if( u->next )
   u->next->prev = w;
  u->next = w;
  std::move( t + m + 1 , t + I + 1 , w->k );
  std::copy( c + m + 1 , c + I + 2 , w->c );
  w->n = std::uint32_t( I - m );
  std::move( t , t + m , u->k );
  std::copy( c , c + m + 1 , u->c );
  u->n = m;
  clean( u->k , m , I );
  if constexpr( R ) {
   std::copy( q + m + 1 , q + I + 2 , w->cnt.begin() );
   std::copy( q , q + m + 1 , u->cnt.begin() );
   }
  s = std::move( t[ m ] );
  r = w;
  before = false;
  }
 }

/*--------------------------------------------------------------------------*/
/*------------------------------ REMOVAL -----------------------------------*/
/*--------------------------------------------------------------------------*/

ADS_BTM_T
bool ADS_BTM::remove( const K & k )
{
 const detail::Kept k0( k );  // k may be the key removed
 if( ! f_root )
  return( false );
 Step path[ DEPTH ];
 Leaf * x = const_cast< Leaf * >( descend( k , path ) );
 const auto p = std::uint32_t( place< L >( x->k , x->n , k ) );
 if( ( p >= x->n ) || ! equal( x->k[ p ] , k ) )
  return( false );
 if constexpr( R )  // one pair less below the way
  for( int d = 0 ; d + 1 < f_height ; ++d )
   --path[ d ].u->cnt[ path[ d ].i ];
 std::move( x->k + p + 1 , x->k + x->n , x->k + p );
 std::move( x->v + p + 1 , x->v + x->n , x->v + p );
 --x->n;
 clean( x->k , x->n , x->n + 1 );
 x->v[ x->n ] = V();
 --f_size;
 if( f_height == 1 ) {
  if( x->n == 0 ) {
   free( x );
   f_root = nullptr;
   f_first = f_last = nullptr;
   f_height = 0;
   }
  }
 else if( x->n < L / 2 )
  shrink( x , path , f_height - 2 );
 ADS_POST( f_root == nullptr || ! contains( *k0 ) );
 ADS_INVARIANT( ( f_size > 4096 ) || valid() );
 return( true );
 }

ADS_BTM_T
void ADS_BTM::shrink( Leaf * x , Step * path , int d )
{
 ( void )x;
 Inner * u = path[ d ].u;  // at least 1 key
 const std::uint32_t i = path[ d ].i;
 const std::uint32_t a = i < u->n ? i : i - 1;  // the left of the two
 Leaf * l = static_cast< Leaf * >( u->c[ a ] );
 Leaf * r = static_cast< Leaf * >( u->c[ a + 1 ] );
 if( l->n + r->n <= L ) {  // r into l
  std::move( r->k , r->k + r->n , l->k + l->n );
  std::move( r->v , r->v + r->n , l->v + l->n );
  l->n += r->n;
  l->next = r->next;
  if( r->next )
   r->next->prev = l;
  else
   f_last = l;
  free( r );
  std::move( u->k + a + 1 , u->k + u->n , u->k + a );
  std::move( u->c + a + 2 , u->c + u->n + 1 , u->c + a + 1 );
  --u->n;
  clean( u->k , u->n , u->n + 1 );
  recount( u , f_height - d );
  if( d == 0 ) {
   if( u->n == 0 ) {  // the root gives way
    f_root = u->c[ 0 ];
    --f_height;
    free( u );
    }
   }
  else if( u->n < I / 2 )
   shrink( u , path , d - 1 );
  return;
  }
 const std::uint32_t h = ( l->n + r->n ) / 2;  // l keeps h
 if( l->n < h ) {                              // from r to l
  const std::uint32_t t = h - l->n;
  std::move( r->k , r->k + t , l->k + l->n );
  std::move( r->v , r->v + t , l->v + l->n );
  std::move( r->k + t , r->k + r->n , r->k );
  std::move( r->v + t , r->v + r->n , r->v );
  clean( r->k , r->n - t , r->n );
  for( std::uint32_t j = r->n - t ; j < r->n ; ++j )
   r->v[ j ] = V();
  l->n += t;
  r->n -= t;
  }
 else {  // from l to r
  const std::uint32_t t = l->n - h;
  std::move_backward( r->k , r->k + r->n , r->k + r->n + t );
  std::move_backward( r->v , r->v + r->n , r->v + r->n + t );
  std::move( l->k + h , l->k + l->n , r->k );
  std::move( l->v + h , l->v + l->n , r->v );
  clean( l->k , h , l->n );
  for( std::uint32_t j = h ; j < l->n ; ++j )
   l->v[ j ] = V();
  l->n = h;
  r->n += t;
  }
 u->k[ a ] = l->k[ l->n - 1 ];
 recount( u , f_height - d );
 }

ADS_BTM_T
void ADS_BTM::shrink( Inner * x , Step * path , int d )
{
 ( void )x;
 Inner * u = path[ d ].u;  // at least 1 key
 const std::uint32_t i = path[ d ].i;
 const std::uint32_t a = i < u->n ? i : i - 1;
 Inner * l = static_cast< Inner * >( u->c[ a ] );
 Inner * r = static_cast< Inner * >( u->c[ a + 1 ] );
 if( l->n + 1 + r->n <= I ) {  // r and the bound into l
  l->k[ l->n ] = std::move( u->k[ a ] );
  std::move( r->k , r->k + r->n , l->k + l->n + 1 );
  std::copy( r->c , r->c + r->n + 1 , l->c + l->n + 1 );
  if constexpr( R ) {  // the counts with the children
   std::copy( r->cnt.begin() , r->cnt.begin() + r->n + 1 ,
	      l->cnt.begin() + l->n + 1 );
   u->cnt[ a ] += u->cnt[ a + 1 ];
   std::copy( u->cnt.begin() + a + 2 , u->cnt.begin() + u->n + 1 ,
	      u->cnt.begin() + a + 1 );
   }
  l->n += 1 + r->n;
  l->next = r->next;
  if( r->next )
   r->next->prev = l;
  free( r );
  std::move( u->k + a + 1 , u->k + u->n , u->k + a );
  std::move( u->c + a + 2 , u->c + u->n + 1 , u->c + a + 1 );
  --u->n;
  clean( u->k , u->n , u->n + 1 );
  if( d == 0 ) {
   if( u->n == 0 ) {
    f_root = u->c[ 0 ];
    --f_height;
    free( u );
    }
   }
  else if( u->n < I / 2 )
   shrink( u , path , d - 1 );
  return;
  }
 const std::uint32_t h = ( l->n + r->n ) / 2;  // l keeps h keys
 if( l->n < h ) {                              // through the bound, from r
  const std::uint32_t t = h - l->n;
  l->k[ l->n ] = std::move( u->k[ a ] );
  std::move( r->k , r->k + t - 1 , l->k + l->n + 1 );
  std::copy( r->c , r->c + t , l->c + l->n + 1 );
  u->k[ a ] = std::move( r->k[ t - 1 ] );
  std::move( r->k + t , r->k + r->n , r->k );
  std::copy( r->c + t , r->c + r->n + 1 , r->c );
  if constexpr( R ) {  // the counts with the children
   const auto b = r->cnt.begin();
   std::copy( b , b + t , l->cnt.begin() + l->n + 1 );
   const std::size_t moved = std::accumulate( b , b + t , std::size_t( 0 ) );
   std::copy( b + t , b + r->n + 1 , b );
   u->cnt[ a ] += moved;
   u->cnt[ a + 1 ] -= moved;
   }
  clean( r->k , r->n - t , r->n );
  l->n += t;
  r->n -= t;
  }
 else {  // through the bound, from l
  const std::uint32_t t = l->n - h;
  std::move_backward( r->k , r->k + r->n , r->k + r->n + t );
  std::copy_backward( r->c , r->c + r->n + 1 , r->c + r->n + 1 + t );
  r->k[ t - 1 ] = std::move( u->k[ a ] );
  std::move( l->k + h + 1 , l->k + l->n , r->k );
  std::copy( l->c + h + 1 , l->c + l->n + 1 , r->c );
  if constexpr( R ) {  // the counts with the children
   const auto b = l->cnt.begin();
   std::copy_backward( r->cnt.begin() , r->cnt.begin() + r->n + 1 ,
		       r->cnt.begin() + r->n + 1 + t );
   std::copy( b + h + 1 , b + l->n + 1 , r->cnt.begin() );
   const std::size_t moved =
     std::accumulate( b + h + 1 , b + l->n + 1 , std::size_t( 0 ) );
   u->cnt[ a ] -= moved;
   u->cnt[ a + 1 ] += moved;
   }
  u->k[ a ] = std::move( l->k[ h ] );
  clean( l->k , h , l->n );
  l->n = h;
  r->n += t;
  }
 }

ADS_BTM_T
auto ADS_BTM::erase( const_iterator it ) -> const_iterator
{
 const K k = ( *it ).first;
 remove( k );
 return( lowerBound( k ) );
 }

/*--------------------------------------------------------------------------*/
/*------------------------------- BUILD ------------------------------------*/
/*--------------------------------------------------------------------------*/

ADS_BTM_T
template< std::input_iterator It >
void ADS_BTM::build( It first , It last )
{
 clear();
 std::vector< std::pair< K , V > > P;  // a single pass on the input
 for( ; first != last ; ++first ) {
  auto && [ k , v ] = *first;
  P.emplace_back( k , v );
  }
 ADS_AUDIT( std::adjacent_find( P.begin() , P.end() ,
				[ & ]( const auto & a , const auto & b ) {
				 return( ! f_less( a.first , b.first ) );
				 } ) == P.end() );
 const std::size_t n = P.size();
 if( n == 0 )
  return;
 // the nodes made, linked on their levels as soon as they are made, so
 // that a throw (of the allocator, or of a copy of a key) frees them all
 // and leaves the tree empty
 Inner * heads[ DEPTH ];
 int levels = 0;
 try {
  // the leaves, as full and as even as they can be
  std::vector< void * > level;
  std::vector< K > top;  // the largest key below each
  std::size_t g = ( n + L - 1 ) / L;
  level.reserve( g );
  top.reserve( g );
  Leaf * prev = nullptr;
  for( std::size_t j = 0 , s = 0 ; j < g ; ++j ) {
   const std::size_t c = n / g + ( j < n % g ? 1 : 0 );
   Leaf * x = make< Leaf >();
   x->prev = prev;
   if( prev )
    prev->next = x;
   else
    f_first = x;
   prev = x;
   for( std::size_t q = 0 ; q < c ; ++q ) {
    x->k[ q ] = std::move( P[ s + q ].first );
    x->v[ q ] = std::move( P[ s + q ].second );
    }
   x->n = std::uint32_t( c );
   s += c;
   level.push_back( x );
   top.push_back( x->k[ c - 1 ] );
   }
  f_last = prev;
  f_height = 1;
  while( level.size() > 1 ) {  // a level of internal nodes
   const std::size_t m = level.size();
   g = ( m + I ) / ( I + 1 );
   std::vector< void * > up;
   std::vector< K > ut;
   up.reserve( g );
   ut.reserve( g );
   for( std::size_t j = 0 , s = 0 ; j < g ; ++j ) {
    const std::size_t c = m / g + ( j < m % g ? 1 : 0 );  // children
    Inner * u = make< Inner >();
    if( up.empty() )
     heads[ levels++ ] = u;
    else {
     u->prev = static_cast< Inner * >( up.back() );
     u->prev->next = u;
     }
    up.push_back( u );
    // the children, and then the c - 1 bounds between them, in two loops:
    // with the bound under a test of q in the same loop, the code that the
    // loop vectorizer of g++ 15 makes at -O3 built nodes that fail valid()
    for( std::size_t q = 0 ; q < c ; ++q )
     u->c[ q ] = level[ s + q ];
    for( std::size_t q = 0 ; q + 1 < c ; ++q )
     u->k[ q ] = top[ s + q ];
    u->n = std::uint32_t( c - 1 );
    recount( u , f_height + 1 );
    ut.push_back( top[ s + c - 1 ] );
    s += c;
    }
   level.swap( up );
   top.swap( ut );
   ++f_height;
   }
  f_root = level[ 0 ];
  }
 catch( ... ) {
  for( int h = 0 ; h < levels ; ++h )
   for( Inner * u = heads[ h ] ; u ; ) {
    Inner * const t = u->next;
    free( u );
    u = t;
    }
  for( Leaf * x = f_first ; x ; ) {
   Leaf * const t = x->next;
   free( x );
   x = t;
   }
  f_root = nullptr;
  f_first = f_last = nullptr;
  f_height = 0;
  throw;
  }
 f_size = n;
 ADS_INVARIANT( ( f_size > 4096 ) || valid() );
 }

/*--------------------------------------------------------------------------*/
/*------------------------------ INVARIANT ---------------------------------*/
/*--------------------------------------------------------------------------*/

ADS_BTM_T
bool ADS_BTM::valid( void ) const
{
 if( ! f_root )
  return( ( f_height == 0 ) && ( f_size == 0 ) && ! f_first && ! f_last );
 const Leaf * last = nullptr;
 std::vector< const Inner * > left( std::size_t( f_height ) + 1 , nullptr );
 std::size_t count = 0;
 if( ! valid( f_root , f_height , nullptr , nullptr , last , left , count ) )
  return( false );
 for( const Inner * u : left )
  if( u && u->next )
   return( false );
 return( ( count == f_size ) && ( last == f_last ) && ! last->next &&
	  ( f_first->prev == nullptr ) );
 }

ADS_BTM_T
bool ADS_BTM::valid( const void * x , int h , const K * lo , const K * hi ,
		     const Leaf *& last , std::vector< const Inner * > & left ,
		     std::size_t & count ) const
{
 auto inside = [ & ]( const K & k ) {  // in ( lo , hi ]
  return( ( ! lo || f_less( *lo , k ) ) && ( ! hi || ! f_less( *hi , k ) ) );
  };
 if( h == 1 ) {
  const Leaf * l = static_cast< const Leaf * >( x );
  if( ( l->n > L ) || ( l->n == 0 ) )
   return( false );
  for( std::uint32_t i = 0 ; i < l->n ; ++i )
   if( ! inside( l->k[ i ] ) ||
       ( ( i > 0 ) && ! f_less( l->k[ i - 1 ] , l->k[ i ] ) ) )
    return( false );
  if constexpr( FAST )
   for( std::uint32_t i = l->n ; i < L ; ++i )
    if( ! ( l->k[ i ] == pad() ) )
     return( false );
  if( ( l->prev != last ) || ( last ? last->next != l : f_first != l ) )
   return( false );
  last = l;
  count += l->n;
  return( true );
  }
 const Inner * u = static_cast< const Inner * >( x );
 if( ( u->n > I ) || ( u->n == 0 ) || ( u->prev != left[ h ] ) ||
     ( left[ h ] && ( left[ h ]->next != u ) ) )
  return( false );
 left[ h ] = u;
 for( std::uint32_t i = 0 ; i < u->n ; ++i )
  if( ! inside( u->k[ i ] ) ||
      ( ( i > 0 ) && ! f_less( u->k[ i - 1 ] , u->k[ i ] ) ) )
   return( false );
 if constexpr( FAST )
  for( std::uint32_t i = u->n ; i < I ; ++i )
   if( ! ( u->k[ i ] == pad() ) )
    return( false );
 for( std::uint32_t i = 0 ; i <= u->n ; ++i ) {
  const std::size_t before = count;
  if( ! valid( u->c[ i ] , h - 1 , i > 0 ? &u->k[ i - 1 ] : lo ,
	       i < u->n ? &u->k[ i ] : hi , last , left , count ) )
   return( false );
  if constexpr( R )  // the counts of the children
   if( u->cnt[ i ] != count - before )
    return( false );
  }
 return( true );
 }

ADS_BTM_T
const K * ADS_BTM::findKey( const K & k ) const
{
 const K * p = lowerBoundKey( k );
 return( ( p && ! f_less( k , *p ) ) ? p : nullptr );
 }

ADS_BTM_T
const K * ADS_BTM::lowerBoundKey( const K & k ) const
{
 const const_iterator it = lowerBound( k );
 return( it == end() ? nullptr : &( *it ).first );
 }

#undef ADS_BTM
#undef ADS_BTM_T

/*--------------------------------------------------------------------------*/

}  // end( namespace ADS )

/*--------------------------------------------------------------------------*/
/*------------------------- End File BTreeMap.tpp --------------------------*/
/*--------------------------------------------------------------------------*/
