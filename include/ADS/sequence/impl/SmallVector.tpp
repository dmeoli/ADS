/*--------------------------------------------------------------------------*/
/*-------------------------- File SmallVector.tpp --------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * The operations of SmallVector [see SmallVector.h], with their contracts.
 * The hot ones are inline, so that the compiler expands them in the loop
 * of the caller.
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

namespace cfg_smallvector_boost0
{

template< class T , std::size_t N , class A >
SmallVector< T , N , A >::SmallVector( std::size_t n , const T & x )
    : SmallVector()
{
 resize( n , x );
 }

template< class T , std::size_t N , class A >
SmallVector< T , N , A >::SmallVector( std::initializer_list< T > items )
    : SmallVector( items.begin() , items.end() )
{ }

template< class T , std::size_t N , class A >
template< std::input_iterator I , std::sentinel_for< I > S >
SmallVector< T , N , A >::SmallVector( I first , S last ) : SmallVector()
{
 // if a push throws, the vector made by the delegation is destroyed
 if constexpr( std::forward_iterator< I > )
  reserve( std::size_t( std::ranges::distance( first , last ) ) );
 for( ; first != last ; ++first )
  emplace_back( *first );
 }

template< class T , std::size_t N , class A >
SmallVector< T , N , A >::SmallVector( const SmallVector & other )
 requires( PLAIN )
    : SmallVector( other.begin() , other.end() )
{ }

template< class T , std::size_t N , class A >
SmallVector< T , N , A >::SmallVector( const SmallVector & other ,
				     const A & alloc )
    : SmallVector( alloc )
{
 reserve( other.size() );
 for( const T & x : other )
  emplace_back( x );
 }

template< class T , std::size_t N , class A >
void SmallVector< T , N , A >::take( SmallVector & o )
{
 if( ! o.small() ) {  // its memory
  f_A = std::exchange( o.f_A , o.inner() );
  f_cap = std::exchange( o.f_cap , N );
  f_n = std::exchange( o.f_n , 0 );
  }
 else {                                         // its items, one by one,
  const std::size_t k = o.f_n < N ? o.f_n : N;  // at most N of them
  std::uninitialized_move( o.f_A , o.f_A + k , f_A );
  f_n = k;
  o.clear();
  }
 }

template< class T , std::size_t N , class A >
SmallVector< T , N , A >::SmallVector( SmallVector && other ) noexcept(
  std::is_nothrow_move_constructible_v< T > )
    : Holder( std::move( other.alloc() ) ) , f_A( inner() )
{
 take( other );
 }

template< class T , std::size_t N , class A >
SmallVector< T , N , A >::SmallVector( SmallVector && other , const A & alloc )
    : SmallVector( alloc )
{
 if( this->alloc() == other.alloc() )
  take( other );
 else {  // the items, one by one
  reserve( other.size() );
  for( T & x : other )
   emplace_back( std::move( x ) );
  other.clear();
  }
 }

template< class T , std::size_t N , class A >
SmallVector< T , N , A > &
SmallVector< T , N , A >::operator=( const SmallVector & other )
 requires( PLAIN )
{
 if( this != &other ) {
  SmallVector t( other );
  *this = std::move( t );
  }
 return( *this );
 }

template< class T , std::size_t N , class A >
SmallVector< T , N , A > & SmallVector< T , N , A >::operator=(
  SmallVector && other ) noexcept( std::is_nothrow_move_constructible_v< T > )
 requires( PLAIN )
{
 if( this != &other ) {
  this->~SmallVector();
  ::new( static_cast< void * >( this ) ) SmallVector();
  take( other );
  }
 return( *this );
 }

template< class T , std::size_t N , class A >
SmallVector< T , N , A >::~SmallVector()
{
 std::destroy( f_A , f_A + f_n );
 if( ! small() )
  Traits::deallocate( this->alloc() , f_A , f_cap );
 }

template< class T , std::size_t N , class A >
void SmallVector< T , N , A >::swap( SmallVector & other )
{
 SmallVector t( std::move( other ) );
 other = std::move( *this );
 *this = std::move( t );
 }

template< class T , std::size_t N , class A >
void SmallVector< T , N , A >::grow( std::size_t c )
{
 ADS_PRE( c > f_cap );
 T * B = Traits::allocate( this->alloc() , c );
 try {
  if constexpr( std::is_nothrow_move_constructible_v< T > ||
		! std::is_copy_constructible_v< T > )
   std::uninitialized_move( f_A , f_A + f_n , B );
  else
   std::uninitialized_copy( f_A , f_A + f_n , B );
  }
 catch( ... ) {
  Traits::deallocate( this->alloc() , B , c );
  throw;
  }
 std::destroy( f_A , f_A + f_n );
 if( ! small() )
  Traits::deallocate( this->alloc() , f_A , f_cap );
 f_A = B;
 f_cap = c;
 }

template< class T , std::size_t N , class A >
template< class... Args >
inline T & SmallVector< T , N , A >::emplace_back( Args &&... args )
{
 if( f_n == f_cap ) {                      // the item first, since the
  T x( std::forward< Args >( args )... );  // arguments may live here
  // twice the room, which the invariant f_cap >= N keeps above f_n; the
  // bound 2 N states it where the invariant is not checked, so that no
  // path of the code allocates less room than the item needs
  grow( f_cap < N ? 2 * N : 2 * f_cap );
  ::new( static_cast< void * >( f_A + f_n ) ) T( std::move( x ) );
  }
 else
  ::new( static_cast< void * >( f_A + f_n ) )
    T( std::forward< Args >( args )... );
 ++f_n;
 ADS_INVARIANT( ( f_n <= f_cap ) && ( f_cap >= N ) );
 return( f_A[ f_n - 1 ] );
 }

template< class T , std::size_t N , class A >
inline void SmallVector< T , N , A >::pop_back( void )
{
 ADS_PRE( f_n > 0 );
 std::destroy_at( f_A + --f_n );
 }

template< class T , std::size_t N , class A >
void SmallVector< T , N , A >::reserve( std::size_t n )
{
 if( n > f_cap )
  grow( n );
 }

template< class T , std::size_t N , class A >
void SmallVector< T , N , A >::resize( std::size_t n , const T & x )
{
 if( n < f_n ) {
  std::destroy( f_A + n , f_A + f_n );
  f_n = n;
  return;
  }
 if( n > f_cap ) {
  const T y = x;  // x may be an item
  grow( std::max( n , 2 * f_cap ) );
  std::uninitialized_fill( f_A + f_n , f_A + n , y );
  }
 else
  std::uninitialized_fill( f_A + f_n , f_A + n , x );
 f_n = n;
 }

template< class T , std::size_t N , class A >
void SmallVector< T , N , A >::clear( void )
{
 std::destroy( f_A , f_A + f_n );
 f_n = 0;
 }

}  // end( namespace cfg_smallvector_boost0 )

#if ADS_SMALLVECTOR_BOOST

inline namespace cfg_smallvector_boost1
{

template< class T , std::size_t N , class A >
SmallVector< T , N , A >::SmallVector( std::size_t n , const T & x )
    : f_v( n , x )
{ }

template< class T , std::size_t N , class A >
SmallVector< T , N , A >::SmallVector( std::initializer_list< T > items )
    : f_v( items )
{ }

template< class T , std::size_t N , class A >
template< std::input_iterator I , std::sentinel_for< I > S >
SmallVector< T , N , A >::SmallVector( I first , S last )
{
 if constexpr( std::forward_iterator< I > )
  f_v.reserve( std::size_t( std::ranges::distance( first , last ) ) );
 for( ; first != last ; ++first )
  f_v.emplace_back( *first );
 }

template< class T , std::size_t N , class A >
SmallVector< T , N , A >::SmallVector( const SmallVector & other )
 requires( PLAIN )
    : f_v( other.f_v )
{ }

template< class T , std::size_t N , class A >
SmallVector< T , N , A >::SmallVector( const SmallVector & other ,
				     const A & alloc )
    : f_v( other.f_v , typename Vector::allocator_type( alloc ) )
{ }

template< class T , std::size_t N , class A >
SmallVector< T , N , A >::SmallVector( SmallVector && other , const A & alloc )
    : f_v( typename Vector::allocator_type( alloc ) )
{
 // not the constructor of Boost with an allocator, which frees the memory
 // of other twice when the allocators differ (Boost 1.90)
 if( f_v.get_allocator() == other.f_v.get_allocator() )
  f_v = std::move( other.f_v );
 else {
  f_v.reserve( other.f_v.size() );
  for( T & x : other.f_v )
   f_v.emplace_back( std::move( x ) );
  }
 other.renew();
 }

template< class T , std::size_t N , class A >
SmallVector< T , N , A >::SmallVector( SmallVector && other ) noexcept(
  std::is_nothrow_move_constructible_v< T > )
    : f_v( std::move( other.f_v ) )
{
 other.renew();
 }

template< class T , std::size_t N , class A >
SmallVector< T , N , A > &
SmallVector< T , N , A >::operator=( const SmallVector & other )
 requires( PLAIN )
{
 f_v = other.f_v;
 return( *this );
 }

template< class T , std::size_t N , class A >
SmallVector< T , N , A > & SmallVector< T , N , A >::operator=(
  SmallVector && other ) noexcept( std::is_nothrow_move_constructible_v< T > )
 requires( PLAIN )
{
 if( this != &other ) {
  f_v = std::move( other.f_v );
  other.renew();
  }
 return( *this );
 }

template< class T , std::size_t N , class A >
SmallVector< T , N , A >::~SmallVector()
{ }

template< class T , std::size_t N , class A >
void SmallVector< T , N , A >::renew( void ) noexcept
{
 if constexpr( PLAIN ) {
  std::destroy_at( &f_v );  // Boost may leave it on no room at all
  std::construct_at( &f_v );
  }
 else {
  const auto a = f_v.get_allocator();
  std::destroy_at( &f_v );
  std::construct_at( &f_v , a );
  }
 }

template< class T , std::size_t N , class A >
void SmallVector< T , N , A >::swap( SmallVector & other )
{
 f_v.swap( other.f_v );
 }

template< class T , std::size_t N , class A >
template< class... Args >
T & SmallVector< T , N , A >::emplace_back( Args &&... args )
{
 if( f_v.size() == f_v.capacity() ) {      // the item first, since the
  T x( std::forward< Args >( args )... );  // arguments may live here
  f_v.emplace_back( std::move( x ) );
  }
 else
  f_v.emplace_back( std::forward< Args >( args )... );
 ADS_INVARIANT( ( size() <= capacity() ) && ( capacity() >= N ) );
 return( f_v.back() );
 }

template< class T , std::size_t N , class A >
void SmallVector< T , N , A >::pop_back( void )
{
 ADS_PRE( ! empty() );
 f_v.pop_back();
 }

template< class T , std::size_t N , class A >
void SmallVector< T , N , A >::reserve( std::size_t n )
{
 f_v.reserve( n );
 }

template< class T , std::size_t N , class A >
void SmallVector< T , N , A >::resize( std::size_t n , const T & x )
{
 if( n > f_v.capacity() ) {
  const T y = x;  // x may be an item
  f_v.resize( n , y );
  }
 else
  f_v.resize( n , x );
 ADS_INVARIANT( ( size() <= capacity() ) && ( capacity() >= N ) );
 }

template< class T , std::size_t N , class A >
void SmallVector< T , N , A >::clear( void )
{
 f_v.clear();
 }

}  // end( namespace cfg_smallvector_boost1 )

#endif

/*--------------------------------------------------------------------------*/

}  // end( namespace ADS )

/*--------------------------------------------------------------------------*/
/*----------------------- End File SmallVector.tpp -------------------------*/
/*--------------------------------------------------------------------------*/
