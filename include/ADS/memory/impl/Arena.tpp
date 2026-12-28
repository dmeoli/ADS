/*--------------------------------------------------------------------------*/
/*----------------------------- File Arena.tpp -----------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * The operations of Arena and ArenaResource [see Arena.h], with their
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

template< class T , class A >
Arena< T , A >::Arena( std::size_t n , const A & alloc )
    : f_n( n ) , f_alloc( alloc ) ,
      f_shift( std::has_single_bit( n ) ? std::countr_zero( n ) : -1 )
{
 ADS_PRE( n >= 1 );
 }

template< class T , class A >
Arena< T , A >::~Arena()
{
 const std::size_t u = used();
 for( std::size_t b = 0 ; b < f_blocks.size() ; ++b ) {
  // the blocks after the one in use hold no object: clear() destroyed
  // them, and they may still be forbidden to the sanitizer
  ADS_UNPOISON( f_blocks[ b ] , f_n * sizeof( T ) );
  if( b <= f_cur )
   std::destroy_n( f_blocks[ b ] , b < f_cur ? f_n : u );
  std::allocator_traits< A >::deallocate( f_alloc , f_blocks[ b ] , f_n );
  }
 }

template< class T , class A >
void Arena< T , A >::next( void )
{
 if( f_cur + 1 < f_blocks.size() )  // a block kept by clear()
  ++f_cur;
 else {
  T * const b = std::allocator_traits< A >::allocate( f_alloc , f_n );
  try {
   f_blocks.push_back( b );
   try {  // the block in the directory, in the order of the addresses
    const Chunk c{ b , f_blocks.size() - 1 };
    f_dir.insert( std::upper_bound( f_dir.begin() , f_dir.end() , c ,
				    []( const Chunk & x , const Chunk & y ) {
				     return( std::less< const T * >()(
				       x.first , y.first ) );
				     } ) ,
		  c );
    }
   catch( ... ) {
    f_blocks.pop_back();
    throw;
    }
   }
  catch( ... ) {  // the block not kept, freed
   std::allocator_traits< A >::deallocate( f_alloc , b , f_n );
   throw;
   }
  f_cur = f_blocks.size() - 1;
  }
 f_place = f_blocks[ f_cur ];
 f_end = f_place + f_n;
 }

template< class T , class A >
template< class... Args >
T * Arena< T , A >::make( Args &&... args )
{
 if( f_place == f_end )
  next();
 ADS_UNPOISON( f_place , sizeof( T ) );
 T * p = ::new( static_cast< void * >( f_place ) )
   T( std::forward< Args >( args )... );
 ++f_place;
 ++f_size;
 ADS_INVARIANT( f_size == f_cur * f_n + used() );
 return( p );
 }

template< class T , class A >
void Arena< T , A >::clear( void ) noexcept
{
 if( f_blocks.empty() )
  return;
 if constexpr( ! std::is_trivially_destructible_v< T > ) {
  const std::size_t u = used();
  for( std::size_t b = 0 ; b <= f_cur ; ++b )
   std::destroy_n( f_blocks[ b ] , b < f_cur ? f_n : u );
  }
 // the places of the epoch, under the sanitizer (otherwise a loop of no
 // code, which the compiler drops)
 for( std::size_t b = 0 ; b <= f_cur ; ++b )
  ADS_POISON( f_blocks[ b ] , f_n * sizeof( T ) );
 f_cur = 0;
 f_place = f_blocks.front();
 f_end = f_place + f_n;
 f_size = 0;
 ADS_INVARIANT( f_size == f_cur * f_n + used() );
 }

template< class T , class A >
std::size_t Arena< T , A >::block( const T * p ) const
{
 const std::less< const T * > lt;
 // the last block whose first place is not after p
 auto it = std::upper_bound(
   f_dir.begin() , f_dir.end() , p ,
   [ & ]( const T * q , const Chunk & c ) { return( lt( q , c.first ) ); } );
 if( it == f_dir.begin() )
  return( f_blocks.size() );
 --it;
 return( lt( p , it->first + f_n ) ? it->second : f_blocks.size() );
 }

template< class T , class A >
bool Arena< T , A >::fresh( const T * p ) const
{
 const std::size_t b = block( p );
 if( ( b >= f_blocks.size() ) || ( b > f_cur ) )
  return( false );
 return( ( b < f_cur ) || std::less< const T * >()( p , f_place ) );
 }

template< class T , class A >
std::size_t Arena< T , A >::index( const T * p ) const
{
 const std::less< const T * > lt;
 if( ! f_blocks.empty() ) {  // the block in use first
  const T * x = f_blocks[ f_cur ];
  if( ! lt( p , x ) && lt( p , f_place ) )
   return( f_cur * f_n + std::size_t( p - x ) );
  }
 const std::size_t b = block( p );
 ADS_PRE( b < f_cur );  // an object of the epoch
 if( b >= f_cur )
  return( f_size );
 return( b * f_n + std::size_t( p - f_blocks[ b ] ) );
 }

template< class T , class A >
std::size_t Arena< T , A >::size( void ) const
{
 return( f_size );
 }

template< class T , class A >
std::size_t Arena< T , A >::bytes( void ) const
{
 return( reservedBytes() );
 }

template< class T , class A >
std::size_t Arena< T , A >::usedBytes( void ) const
{
 return( f_size * sizeof( T ) );
 }

template< class T , class A >
std::size_t Arena< T , A >::reservedBytes( void ) const
{
 return( f_blocks.size() * f_n * sizeof( T ) );
 }

/*--------------------------------------------------------------------------*/
/*---------------------------- ArenaResource -------------------------------*/
/*--------------------------------------------------------------------------*/

template< class A >
ArenaResource< A >::ArenaResource( std::size_t n , const A & alloc )
    : f_n( n ) , f_alloc( alloc )
{
 ADS_PRE( n >= 1 );
 }

template< class A >
ArenaResource< A >::~ArenaResource()
{
 release();
 }

template< class A >
void * ArenaResource< A >::allocate( std::size_t b , std::size_t a )
{
 ADS_PRE( std::has_single_bit( a ) );
 const auto up = [ a ]( unsigned char * p ) {
  const std::uintptr_t u = reinterpret_cast< std::uintptr_t >( p );
  return( p + ( ( a - ( u & ( a - 1 ) ) ) & ( a - 1 ) ) );  // a is 2^j
  };
 unsigned char * p = up( f_next );
 if( ! f_next || ( p > f_end ) || ( std::size_t( f_end - p ) < b ) ) {
  // a block of b + a bytes and its header must not overflow the size
  if( b > std::numeric_limits< std::size_t >::max() - a -
	    ( H + 1 ) * sizeof( Unit ) )
   throw( std::bad_alloc() );
  const std::size_t want = std::max( f_n , b + a );
  const std::size_t k = H + ( want + sizeof( Unit ) - 1 ) / sizeof( Unit );
  Unit * u = std::allocator_traits< UnitAlloc >::allocate( f_alloc , k );
  Block * blk = ::new( static_cast< void * >( u ) ) Block{ f_last , k };
  f_last = blk;
  f_bytes += k * sizeof( Unit );
  f_next = reinterpret_cast< unsigned char * >( u + H );
  f_end = reinterpret_cast< unsigned char * >( u + k );
  p = up( f_next );
  }
 f_next = p + b;
 ++f_size;
 return( p );
 }

template< class A >
void ArenaResource< A >::release( void ) noexcept
{
 while( f_last ) {
  Block * const prev = f_last->prev;
  const std::size_t k = f_last->k;
  std::allocator_traits< UnitAlloc >::deallocate(
    f_alloc , reinterpret_cast< Unit * >( f_last ) , k );
  f_last = prev;
  }
 f_next = f_end = nullptr;
 f_bytes = f_size = 0;
 }

/*--------------------------------------------------------------------------*/

}  // end( namespace ADS )

/*--------------------------------------------------------------------------*/
/*--------------------------- End File Arena.tpp ---------------------------*/
/*--------------------------------------------------------------------------*/
