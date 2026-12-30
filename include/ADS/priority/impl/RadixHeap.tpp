/*--------------------------------------------------------------------------*/
/*--------------------------- File RadixHeap.tpp ---------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * The operations of RadixHeap [see RadixHeap.h], with their contracts. The
 * hot ones are inline, so that the compiler expands them in the loop of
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

namespace ADS
{

template< class T , std::integral K , unsigned B , class A , class P >
inline void RadixHeap< T , K , B , A , P >::push( const T & x , K k )
{
 if constexpr( heard< Ins > )
  if( f_sub.template live< Ins >() ) [[unlikely]] {
   if constexpr( Subject::dynamic )
    pushCold( x , k );
   else
    pushTold( x , k );
   return;
   }
 const U u = encode( k );
 ADS_PRE( ( u >= f_floor ) && ( u >= f_last ) );
 place( bucket( u ) , Entry{ u , x } );
 ++f_size;
 ADS_INVARIANT( bucketed() );
 }

template< class T , std::integral K , unsigned B , class A , class P >
inline void RadixHeap< T , K , B , A , P >::pull( void )
{
 ADS_PRE( f_size > 0 );
 if( ( f_cur < R ) && ! f_B[ f_cur ].empty() )
  return;  // still the top
 unsigned i = first();
 bool up = false;  // a bucket above the row 0, which one row has not
 if constexpr( NB > R )
  up = ( i >= R );
 if( up ) {               // its least key is the new
  Bucket & b = f_B[ i ];  // last, and its items go
  f_last = f_min[ i ];    // down to the rows below
  f_min[ i ] = std::numeric_limits< U >::max();
  f_mask[ i >> 6 ] &= ~( std::uint64_t( 1 ) << ( i & 63 ) );
  for( Entry & e : b )
   place( bucket( e.key ) , std::move( e ) );
  b.clear();
  i = bucket( f_last );
  }
 else                                          // the keys of a bucket of the
  f_last = ( f_last & ~U( R - 1 ) ) | U( i );  // row 0 are equal
 f_cur = i;
 if( f_last > f_floor )
  f_floor = f_last;  // the key read or extracted
 }

template< class T , std::integral K , unsigned B , class A , class P >
inline const T & RadixHeap< T , K , B , A , P >::top( void )
{
 pull();
 return( f_B[ f_cur ].back().item );
 }

template< class T , std::integral K , unsigned B , class A , class P >
inline K RadixHeap< T , K , B , A , P >::topKey( void )
{
 pull();
 return( decode( f_last ) );
 }

template< class T , std::integral K , unsigned B , class A , class P >
inline K RadixHeap< T , K , B , A , P >::peekKey( void ) const
{
 ADS_PRE( f_size > 0 );
 const unsigned i = first();
 return( decode( i < R ? ( f_last & ~U( R - 1 ) ) | U( i ) : f_min[ i ] ) );
 }

template< class T , std::integral K , unsigned B , class A , class P >
inline T RadixHeap< T , K , B , A , P >::pop( void )
{
 if constexpr( heard< Era > )
  if( f_sub.template live< Era >() ) [[unlikely]] {
   if constexpr( Subject::dynamic )
    return( popCold() );
   else
    return( popTold() );
   }
 return( popPlain() );
 }

template< class T , std::integral K , unsigned B , class A , class P >
inline T RadixHeap< T , K , B , A , P >::popPlain( void )
{
 pull();
 Bucket & b = f_B[ f_cur ];
 T x = std::move( b.back().item );
 b.pop_back();
 if( b.empty() ) {
  f_min[ f_cur ] = std::numeric_limits< U >::max();
  f_mask[ f_cur >> 6 ] &= ~( std::uint64_t( 1 ) << ( f_cur & 63 ) );
  }
 --f_size;
 ADS_INVARIANT( bucketed() );
 return( x );
 }

template< class T , std::integral K , unsigned B , class A , class P >
template< class F >
void RadixHeap< T , K , B , A , P >::extractBelow( K limit , F && f )
{
 if constexpr( heard< Era > )
  if( f_sub.template live< Era >() ) [[unlikely]] {
   // the erasures told after the whole extraction, in its order
   std::vector< Era > E;
   extractPlain( limit , [ & ]( T && x , K k ) {
    E.push_back( Era{ x , k } );
    f( std::move( x ) , k );
    } );
   for( const Era & e : E )
    f_sub.emit( e );
   f_sub.audit( *this );
   return;
   }
 extractPlain( limit , std::forward< F >( f ) );
 }

template< class T , std::integral K , unsigned B , class A , class P >
template< class F >
void RadixHeap< T , K , B , A , P >::extractPlain( K limit , F && f )
{
 const U u = encode( limit );
 while( f_size > 0 ) {
  const unsigned i = first();
  Bucket & b = f_B[ i ];
  if( f_min[ i ] >= u )  // nothing below the limit
   break;
  if( ceiling( i ) < u ) {  // all of them, as they are
   for( Entry & e : b ) {
    if( e.key > f_floor )
     f_floor = e.key;
    f( std::move( e.item ) , decode( e.key ) );
    }
   f_size -= b.size();
   b.clear();
   f_min[ i ] = std::numeric_limits< U >::max();
   f_mask[ i >> 6 ] &= ~( std::uint64_t( 1 ) << ( i & 63 ) );
   continue;
   }
  bool up = false;  // a bucket above the row 0, which one row has not
  if constexpr( NB > R )
   up = ( i >= R );
  if( up ) {             // a bucket across the limit,
   f_last = f_min[ i ];  // above the row 0: down to the
   f_min[ i ] = std::numeric_limits< U >::max();  // rows below, for its
   f_mask[ i >> 6 ] &= ~( std::uint64_t( 1 ) << ( i & 63 ) );  // least
   for( Entry & e : b )  // key (removed next)
    place( bucket( e.key ) , std::move( e ) );
   b.clear();
   continue;
   }
  std::size_t k = 0;                      // those below, and the rest
  U m = std::numeric_limits< U >::max();  // kept in the bucket
  for( std::size_t j = 0 ; j < b.size() ; ++j )
   if( b[ j ].key < u ) {
    if( b[ j ].key > f_floor )
     f_floor = b[ j ].key;
    f( std::move( b[ j ].item ) , decode( b[ j ].key ) );
    }
   else {
    m = b[ j ].key < m ? b[ j ].key : m;
    if( k != j )
     b[ k ] = std::move( b[ j ] );
    ++k;
    }
  f_size -= b.size() - k;
  b.erase( b.begin() + std::ptrdiff_t( k ) , b.end() );
  f_min[ i ] = m;
  if( k == 0 ) {  // all below after all: on to
   f_mask[ i >> 6 ] &= ~( std::uint64_t( 1 ) << ( i & 63 ) );  // the next
   continue;
   }
  break;
  }
 f_cur = R;  // f_last and the row 0 may have changed: no top pulled
 ADS_INVARIANT( bucketed() );
 }

template< class T , std::integral K , unsigned B , class A , class P >
void RadixHeap< T , K , B , A , P >::clear( void )
{
 // the buckets in use only, by the mask: an empty one has no least key
 for( unsigned w = 0 ; w < NW ; ++w )
  for( std::uint64_t m = f_mask[ w ] ; m != 0 ; m &= m - 1 ) {
   const unsigned i = w * 64 + unsigned( std::countr_zero( m ) );
   f_B[ i ].clear();
   f_min[ i ] = std::numeric_limits< U >::max();
   }
 f_mask = {};
 f_last = 0;
 f_floor = 0;
 f_cur = R;
 f_size = 0;
 if constexpr( heard< mod::Cleared > )
  if( f_sub.template live< mod::Cleared >() ) {
   f_sub.emit( mod::Cleared{} );
   f_sub.audit( *this );
   }
 }

template< class T , std::integral K , unsigned B , class A , class P >
void RadixHeap< T , K , B , A , P >::rebase( K k )
{
 const U u = encode( k );
 std::vector< Entry > E;
 E.reserve( f_size );
 for( auto & b : f_B ) {
  for( Entry & e : b ) {
   ADS_PRE( e.key >= u );
   E.push_back( std::move( e ) );
   }
  b.clear();
  }
 f_min = fill_max();
 f_mask = {};
 f_last = u;
 f_floor = u;
 f_cur = R;
 for( Entry & e : E )
  place( bucket( e.key ) , std::move( e ) );
 ADS_INVARIANT( bucketed() );
 }

template< class T , std::integral K , unsigned B , class A , class P >
void RadixHeap< T , K , B , A , P >::extract( K theta ,
					      std::vector< T > & out )
{
 const U t = encode( theta );
 while( ( f_size > 0 ) && ( encode( peekKey() ) <= t ) )
  out.push_back( pop() );
 }

/*--------------------------------------------------------------------------*/
/*------------------------- WHEN SOMEONE LISTENS ---------------------------*/
/*--------------------------------------------------------------------------*/

template< class T , std::integral K , unsigned B , class A , class P >
void RadixHeap< T , K , B , A , P >::pushTold( const T & x , K k )
{
 const U u = encode( k );
 ADS_PRE( ( u >= f_floor ) && ( u >= f_last ) );
 const Ins e{ x , k };  // before: x may be an item of the heap
 place( bucket( u ) , Entry{ u , x } );
 ++f_size;
 f_sub.emit( e );
 f_sub.audit( *this );
 ADS_INVARIANT( bucketed() );
 }

template< class T , std::integral K , unsigned B , class A , class P >
T RadixHeap< T , K , B , A , P >::popTold( void )
{
 const K k = topKey();
 T x = popPlain();
 f_sub.emit( Era{ x , k } );
 f_sub.audit( *this );
 return( x );
 }

template< class T , std::integral K , unsigned B , class A , class P >
bool RadixHeap< T , K , B , A , P >::bucketed( void ) const
{
 if( f_size > 1024 )
  return( true );
 std::size_t n = 0;
 for( unsigned i = 0 ; i < NB ; ++i ) {
  const bool used = ( f_mask[ i >> 6 ] >> ( i & 63 ) ) & 1;
  if( used == f_B[ i ].empty() )
   return( false );
  U m = std::numeric_limits< U >::max();
  for( const Entry & e : f_B[ i ] ) {
   if( ( e.key < f_last ) || ( bucket( e.key ) != i ) )
    return( false );
   if( e.key < m )
    m = e.key;
   }
  if( m != f_min[ i ] )
   return( false );
  n += f_B[ i ].size();
  }
 return( n == f_size );
 }

/*--------------------------------------------------------------------------*/

}  // end( namespace ADS )

/*--------------------------------------------------------------------------*/
/*------------------------ End File RadixHeap.tpp --------------------------*/
/*--------------------------------------------------------------------------*/
