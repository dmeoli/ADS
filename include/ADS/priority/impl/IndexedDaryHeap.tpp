/*--------------------------------------------------------------------------*/
/*------------------------ File IndexedDaryHeap.tpp ------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * The operations of IndexedDaryHeap [see IndexedDaryHeap.h], with their
 * contracts.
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

template< class K , unsigned D , class P , class A , class Sh >
template< class... O >
IndexedDaryHeap< K , D , P , A , Sh >::IndexedDaryHeap( int n , O &... o )
    : f_sub( o... )
{
 ADS_PRE( n >= 0 );
 f_pos.assign( std::size_t( n ) , -1 );
 }

template< class K , unsigned D , class P , class A , class Sh >
template< class... O >
IndexedDaryHeap< K , D , P , A , Sh >::IndexedDaryHeap( std::allocator_arg_t ,
						    const A & alloc , int n ,
						    O &... o )
    : f_A( alloc ) , f_pos( alloc ) , f_sub( o... )
{
 ADS_PRE( n >= 0 );
 f_pos.assign( std::size_t( n ) , -1 );
 }

template< class K , unsigned D , class P , class A , class Sh >
template< class F >
std::size_t IndexedDaryHeap< K , D , P , A , Sh >::forEachUpTo( std::size_t k ,
							    F && f ) const
{
 const std::size_t n = f_A.size();
 if( ( n == 0 ) || ( k == 0 ) )
  return( 0 );
 // a binary heap of places, the worst on top for the std:: heaps
 const auto worse = [ this ]( std::size_t a , std::size_t b ) {
  return( f_A[ b ].key < f_A[ a ].key );
  };
 std::vector< std::size_t > Q{ 0 };
 std::size_t m = 0;
 while( ( m < k ) && ! Q.empty() ) {
  std::pop_heap( Q.begin() , Q.end() , worse );
  const std::size_t i = Q.back();
  Q.pop_back();
  ++m;
  if constexpr( shifts ) {
   const Entry e = out( f_A[ i ] );
   if constexpr( std::is_void_v< std::invoke_result_t< F & ,
						       const Entry & > > )
    f( e );
   else if( ! f( e ) )
    break;
   }
  else if constexpr( std::is_void_v<
		       std::invoke_result_t< F & , const Entry & > > )
   f( std::as_const( f_A[ i ] ) );
  else if( ! f( std::as_const( f_A[ i ] ) ) )
   break;
  for( std::size_t c = D * i + 1 ; ( c <= D * i + D ) && ( c < n ) ; ++c ) {
   Q.push_back( c );
   std::push_heap( Q.begin() , Q.end() , worse );
   }
  }
 return( m );
 }

template< class K , unsigned D , class P , class A , class Sh >
void IndexedDaryHeap< K , D , P , A , Sh >::reset( int n )
{
 ADS_PRE( n >= 0 );
 f_A.clear();
 f_off.reset();
 f_pos.assign( std::size_t( n ) , -1 );
 if constexpr( heard< mod::Cleared > )
  if( alive< mod::Cleared >() ) {
   f_sub.emit( mod::Cleared{} );
   f_sub.audit( *this );
   }
 }

template< class K , unsigned D , class P , class A , class Sh >
void IndexedDaryHeap< K , D , P , A , Sh >::grow( int n )
{
 ADS_PRE( n >= ids() );
 const auto m = std::size_t( n );
 if( m > f_pos.capacity() )  // doubled, whatever the library
  f_pos.reserve( std::max( m , 2 * f_pos.capacity() ) );
 f_pos.resize( m , -1 );
 ADS_INVARIANT( ordered() );
 }

template< class K , unsigned D , class P , class A , class Sh >
inline bool IndexedDaryHeap< K , D , P , A , Sh >::contains( int id ) const
{
 ADS_PRE( ( id >= 0 ) && ( id < ids() ) );
 return( f_pos[ id ] >= 0 );
 }

template< class K , unsigned D , class P , class A , class Sh >
inline typename IndexedDaryHeap< K , D , P , A , Sh >::KeyRead
IndexedDaryHeap< K , D , P , A , Sh >::key( int id ) const
{
 ADS_PRE( contains( id ) );
 if constexpr( shifts )
  return( f_off.raised( f_A[ f_pos[ id ] ].key ) );
 else
  return( f_A[ f_pos[ id ] ].key );
 }

template< class K , unsigned D , class P , class A , class Sh >
inline void IndexedDaryHeap< K , D , P , A , Sh >::push( int id ,
							 const K & k0 )
{
 const auto & k = f_off.lowered( k0 );  // the key as stored
 ADS_PRE( ! contains( id ) );
 if constexpr( heard< Ins , Rel > )
  if( alive< Ins , Rel >() ) [[unlikely]] {
   if constexpr( Subject::dynamic )
    pushCold( id , k );
   else
    pushTold( id , k );
   return;
   }
 f_A.push_back( Entry{ k , id } );  // k read before the growth
 up( f_A.size() - 1 , f_A.back() );   // k may be a key the growth frees
 ADS_INVARIANT( ordered() );
 }

template< class K , unsigned D , class P , class A , class Sh >
inline void IndexedDaryHeap< K , D , P , A , Sh >::decrease( int id ,
							 const K & k0 )
{
 const auto & k = f_off.lowered( k0 );  // the key as stored
 ADS_PRE( contains( id ) && ! ( f_A[ f_pos[ id ] ].key < k ) );
 if constexpr( heard< Chg , Rel > )
  if( alive< Chg , Rel >() ) [[unlikely]] {
   if constexpr( Subject::dynamic )
    decreaseCold( id , k );
   else
    decreaseTold( id , k );
   return;
   }
 up( std::size_t( f_pos[ id ] ) , Entry{ k , id } );
 ADS_INVARIANT( ordered() );
 }

template< class K , unsigned D , class P , class A , class Sh >
inline void IndexedDaryHeap< K , D , P , A , Sh >::increase( int id ,
							 const K & k0 )
{
 const auto & k = f_off.lowered( k0 );  // the key as stored
 ADS_PRE( contains( id ) && ! ( k < f_A[ f_pos[ id ] ].key ) );
 if constexpr( heard< Chg , Rel > )
  if( alive< Chg , Rel >() ) [[unlikely]] {
   if constexpr( Subject::dynamic )
    increaseCold( id , k );
   else
    increaseTold( id , k );
   return;
   }
 down( std::size_t( f_pos[ id ] ) , Entry{ k , id } );
 ADS_INVARIANT( ordered() );
 }

template< class K , unsigned D , class P , class A , class Sh >
inline void IndexedDaryHeap< K , D , P , A , Sh >::update( int id ,
							   const K & k )
{
 ADS_PRE( contains( id ) );
 if( f_off.lowered( k ) < f_A[ f_pos[ id ] ].key )
  decrease( id , k );
 else
  increase( id , k );
 }

template< class K , unsigned D , class P , class A , class Sh >
inline void IndexedDaryHeap< K , D , P , A , Sh >::erase( int id )
{
 ADS_PRE( contains( id ) );
 if constexpr( heard< Era , Rel > )
  if( alive< Era , Rel >() ) [[unlikely]] {
   if constexpr( Subject::dynamic )
    eraseCold( id );
   else
    eraseTold( id );
   return;
   }
 const std::size_t i = std::size_t( f_pos[ id ] );
 f_pos[ id ] = -1;
 const Entry x = f_A.back();
 f_A.pop_back();
 if( i < f_A.size() ) {  // the last item into the hole
  if( ( i > 0 ) && ( x.key < f_A[ ( i - 1 ) / D ].key ) )
   up( i , x );
  else
   down( i , x );
  }
 ADS_POST( ! contains( id ) );
 ADS_INVARIANT( ordered() );
 }

template< class K , unsigned D , class P , class A , class Sh >
inline bool IndexedDaryHeap< K , D , P , A , Sh >::pushOrDecrease( int id ,
							       const K & k )
{
 ADS_PRE( ( id >= 0 ) && ( id < ids() ) );
 const int i = f_pos[ id ];
 if( i < 0 )
  push( id , k );
 else if( f_off.lowered( k ) < f_A[ i ].key )
  decrease( id , k );
 else
  return( false );
 return( true );
 }

template< class K , unsigned D , class P , class A , class Sh >
inline typename IndexedDaryHeap< K , D , P , A , Sh >::Read
IndexedDaryHeap< K , D , P , A , Sh >::top( void ) const
{
 ADS_PRE( ! f_A.empty() );
 return( out( f_A.front() ) );
 }

template< class K , unsigned D , class P , class A , class Sh >
inline typename IndexedDaryHeap< K , D , P , A , Sh >::Entry
IndexedDaryHeap< K , D , P , A , Sh >::pop( void )
{
 ADS_PRE( ! f_A.empty() );
 if constexpr( heard< Era , Rel > )
  if( alive< Era , Rel >() ) [[unlikely]] {
   Entry r = [ this ]( void ) {
    if constexpr( Subject::dynamic )
     return( popCold() );
    else
     return( popTold() );
    }();
   f_off.raise( r.key );
   return( r );
   }
 Entry x = f_A.front();
 f_pos[ x.id ] = -1;
 const Entry y = f_A.back();
 f_A.pop_back();
 if( ! f_A.empty() )
  down( 0 , y );
 ADS_INVARIANT( ordered() );
 f_off.raise( x.key );
 return( x );
 }

template< class K , unsigned D , class P , class A , class Sh >
void IndexedDaryHeap< K , D , P , A , Sh >::clear( void )
{
 for( const Entry & e : f_A )
  f_pos[ e.id ] = -1;
 f_A.clear();
 f_off.reset();
 if constexpr( heard< mod::Cleared > )
  if( alive< mod::Cleared >() ) {
   f_sub.emit( mod::Cleared{} );
   f_sub.audit( *this );
   }
 }

template< class K , unsigned D , class P , class A , class Sh >
void IndexedDaryHeap< K , D , P , A , Sh >::extract( const K & theta ,
						 std::vector< int > & out )
{
 const auto & t = f_off.lowered( theta );  // as the keys stored
 while( ! f_A.empty() && ! ( t < f_A.front().key ) )
  out.push_back( pop().id );
 }

template< class K , unsigned D , class P , class A , class Sh >
template< class F >
void IndexedDaryHeap< K , D , P , A , Sh >::rekey( F && f )
{
 for( Entry & e : f_A )
  e.key = f( e.id );
 f_off.reset();  // the keys stored as they are
 heapify();
 if constexpr( heard< mod::Rebuilt > )
  if( alive< mod::Rebuilt >() ) {
   f_sub.emit( mod::Rebuilt{} );
   f_sub.audit( *this );
   }
 ADS_INVARIANT( ordered() );
 }

template< class K , unsigned D , class P , class A , class Sh >
template< bool T >
inline void
IndexedDaryHeap< K , D , P , A , Sh >::up( std::size_t i , Entry x ,
				       [[maybe_unused]] std::size_t from )
{
 if constexpr( T && heard< Rel > )
  if( from != i )
   f_moves.push_back( Rel{ from , i } );  // x into the hole
 while( i > 0 ) {
  const std::size_t p = ( i - 1 ) / D;
  if( ! ( x.key < f_A[ p ].key ) )
   break;
  f_A[ i ] = std::move( f_A[ p ] );
  f_pos[ f_A[ i ].id ] = int( i );
  if constexpr( T && heard< Rel > )
   f_moves.push_back( Rel{ i , p } );  // x and its parent exchanged
  i = p;
  }
 f_pos[ x.id ] = int( i );
 f_A[ i ] = std::move( x );
 }

template< class K , unsigned D , class P , class A , class Sh >
template< bool T >
inline void
IndexedDaryHeap< K , D , P , A , Sh >::down( std::size_t i , Entry x ,
					 [[maybe_unused]] std::size_t from )
{
 if constexpr( T && heard< Rel > )
  if( from != i )
   f_moves.push_back( Rel{ from , i } );  // x into the hole
 const std::size_t n = f_A.size();
 for( ; ; ) {
  const std::size_t c = D * i + 1;
  if( c >= n )
   break;
  std::size_t b = c;  // the least child
  if( c + D <= n )    // all D children: no bound
   for( std::size_t k = c + 1 ; k < c + D ; ++k )
    b = f_A[ k ].key < f_A[ b ].key ? k : b;
  else
   for( std::size_t k = c + 1 ; k < n ; ++k )
    b = f_A[ k ].key < f_A[ b ].key ? k : b;
  if( ! ( f_A[ b ].key < x.key ) )
   break;
  f_A[ i ] = std::move( f_A[ b ] );
  f_pos[ f_A[ i ].id ] = int( i );
  if constexpr( T && heard< Rel > )
   f_moves.push_back( Rel{ i , b } );  // x and its child exchanged
  i = b;
  }
 f_pos[ x.id ] = int( i );
 f_A[ i ] = std::move( x );
 }

/*--------------------------------------------------------------------------*/
/*------------------------- WHEN SOMEONE LISTENS ---------------------------*/
/*--------------------------------------------------------------------------*/

template< class K , unsigned D , class P , class A , class Sh >
void IndexedDaryHeap< K , D , P , A , Sh >::pushTold( int id ,
						      const K & k0 )
{
 const K k = k0;  // k0 may be a key of the heap, which the growth frees
 const std::size_t s = f_A.size();  // the place of the new item
 f_A.push_back( Entry{ k , id } );
 f_pos[ id ] = int( s );
 const bool rel = alive< Rel >();
 if( rel )
  up< true >( s , Entry{ k , id } , s );
 else
  up( s , Entry{ k , id } );
 if( alive< Ins >() )  // after the sift, with its moves after it
  f_sub.emit( Ins{ id , f_off.raised( k ) } );
 if( rel )
  tellMoves();
 f_sub.audit( *this );
 ADS_INVARIANT( ordered() );
 }

template< class K , unsigned D , class P , class A , class Sh >
void IndexedDaryHeap< K , D , P , A , Sh >::decreaseTold( int id ,
							  const K & k )
{
 const std::size_t i = std::size_t( f_pos[ id ] );
 const Chg e{ id , f_off.raised( f_A[ i ].key ) , f_off.raised( k ) };
 const bool rel = alive< Rel >();
 if( rel )
  up< true >( i , Entry{ k , id } , i );
 else
  up( i , Entry{ k , id } );
 if( alive< Chg >() )  // after the sift, with its moves after it
  f_sub.emit( e );
 if( rel )
  tellMoves();
 f_sub.audit( *this );
 ADS_INVARIANT( ordered() );
 }

template< class K , unsigned D , class P , class A , class Sh >
void IndexedDaryHeap< K , D , P , A , Sh >::increaseTold( int id ,
							  const K & k )
{
 const std::size_t i = std::size_t( f_pos[ id ] );
 const Chg e{ id , f_off.raised( f_A[ i ].key ) , f_off.raised( k ) };
 const bool rel = alive< Rel >();
 if( rel )
  down< true >( i , Entry{ k , id } , i );
 else
  down( i , Entry{ k , id } );
 if( alive< Chg >() )  // after the sift, with its moves after it
  f_sub.emit( e );
 if( rel )
  tellMoves();
 f_sub.audit( *this );
 ADS_INVARIANT( ordered() );
 }

template< class K , unsigned D , class P , class A , class Sh >
void IndexedDaryHeap< K , D , P , A , Sh >::eraseTold( int id )
{
 const std::size_t i = std::size_t( f_pos[ id ] );
 const K k = f_A[ i ].key;
 f_pos[ id ] = -1;
 const Entry x = f_A.back();
 f_A.pop_back();
 const std::size_t s = f_A.size();  // the place of x before
 const bool rel = alive< Rel >();
 if( i < s ) {
  if( ( i > 0 ) && ( x.key < f_A[ ( i - 1 ) / D ].key ) ) {
   if( rel )
    up< true >( i , x , s );
   else
    up( i , x );
   }
  else if( rel )
   down< true >( i , x , s );
  else
   down( i , x );
  }
 if( alive< Era >() )  // after the moves that fill i, told after it
  f_sub.emit( Era{ id , f_off.raised( k ) } );
 if( rel )
  tellMoves();
 f_sub.audit( *this );
 ADS_POST( ! contains( id ) );
 ADS_INVARIANT( ordered() );
 }

template< class K , unsigned D , class P , class A , class Sh >
typename IndexedDaryHeap< K , D , P , A , Sh >::Entry
IndexedDaryHeap< K , D , P , A , Sh >::popTold( void )
{
 const Entry x = f_A.front();
 f_pos[ x.id ] = -1;
 const Entry y = f_A.back();
 f_A.pop_back();
 const bool rel = alive< Rel >();
 if( ! f_A.empty() ) {
  if( rel )
   down< true >( 0 , y , f_A.size() );  // y from the last place
  else
   down( 0 , y );
  }
 if( alive< Era >() )  // after the moves that fill 0, told after it
  f_sub.emit( Era{ x.id , f_off.raised( x.key ) } );
 if( rel )
  tellMoves();
 f_sub.audit( *this );
 ADS_INVARIANT( ordered() );
 return( x );
 }

template< class K , unsigned D , class P , class A , class Sh >
void IndexedDaryHeap< K , D , P , A , Sh >::tellMoves( void )
{
 // the moves taken out, since an observer may change the heap, whose
 // sifts collect their own moves
 if constexpr( heard< Rel > ) {
  std::vector< Rel > M;
  M.swap( f_moves );
  for( const Rel & r : M )
   f_sub.emit( r );
  M.clear();
  if( f_moves.empty() )
   f_moves.swap( M );  // the room kept for the next operation
  }
 }

template< class K , unsigned D , class P , class A , class Sh >
void IndexedDaryHeap< K , D , P , A , Sh >::heapify( void )
{
 const std::size_t s = f_A.size();
 if( s > 1 )
  for( std::size_t i = ( s - 2 ) / D + 1 ; i-- > 0 ; )
   down( i , f_A[ i ] );
 }

template< class K , unsigned D , class P , class A , class Sh >
void IndexedDaryHeap< K , D , P , A , Sh >::shift_all( const Offset & delta )
 requires shifts
{
 f_off.off = f_off.off + delta;
 if constexpr( heard< mod::Shifted< mod::Key , K > > )
  if( alive< mod::Shifted< mod::Key , K > >() ) {
   f_sub.emit( mod::Shifted< mod::Key , K >{ delta } );
   f_sub.audit( *this );
   }
 }

template< class K , unsigned D , class P , class A , class Sh >
template< class Pr >
std::size_t IndexedDaryHeap< K , D , P , A , Sh >::drop_if( Pr pred )
{
 constexpr bool told = heard< Era , Rel , mod::Rebuilt >;
 [[maybe_unused]] bool tell = false;
 std::vector< Entry > gone;  // the items removed, if someone listens
 if constexpr( told )
  tell = alive< Era >();
 const std::size_t n = f_A.size();
 std::size_t w = 0;
 for( std::size_t i = 0 ; i < n ; ++i ) {
  const Entry e = f_A[ i ];
  const auto & v = out( e );  // as top() gives it
  if( pred( v ) ) {
   f_pos[ e.id ] = -1;
   if constexpr( told )
    if( tell )
     gone.push_back( e );
   }
  else {
   f_A[ w ] = e;
   f_pos[ e.id ] = int( w );
   ++w;
   }
  }
 const std::size_t r = n - w;
 if( r > 0 ) {
  f_A.erase( f_A.begin() + std::ptrdiff_t( w ) , f_A.end() );
  heapify();
  if constexpr( told ) {
   for( const Entry & e : gone )
    f_sub.emit( Era{ e.id , f_off.raised( e.key ) } );
   if constexpr( heard< mod::Rebuilt > )
    if( alive< Rel >() && alive< mod::Rebuilt >() )
     f_sub.emit( mod::Rebuilt{} );
   f_sub.audit( *this );
   }
  }
 ADS_INVARIANT( ordered() );
 return( r );
 }

template< class K , unsigned D , class P , class A , class Sh >
bool IndexedDaryHeap< K , D , P , A , Sh >::ordered( void ) const
{
 const std::size_t n = f_A.size();
 if( n > 1024 ) {  // the root and the last item
  for( std::size_t i : { std::size_t( 0 ) , n - 1 } )
   if( f_pos[ f_A[ i ].id ] != int( i ) )
    return( false );
  for( std::size_t i = 1 ; ( i <= D ) && ( i < n ) ; ++i )
   if( f_A[ i ].key < f_A[ 0 ].key )
    return( false );
  return( ! ( f_A[ n - 1 ].key < f_A[ ( n - 2 ) / D ].key ) );
  }
 for( std::size_t i = 0 ; i < f_A.size() ; ++i )
  if( ( f_pos[ f_A[ i ].id ] != int( i ) ) ||
      ( ( i > 0 ) && ( f_A[ i ].key < f_A[ ( i - 1 ) / D ].key ) ) )
   return( false );
 std::size_t in = 0;
 for( int p : f_pos )
  in += p >= 0;
 return( in == f_A.size() );
 }

/*--------------------------------------------------------------------------*/

}  // end( namespace ADS )

/*--------------------------------------------------------------------------*/
/*---------------------- End File IndexedDaryHeap.tpp ----------------------*/
/*--------------------------------------------------------------------------*/
