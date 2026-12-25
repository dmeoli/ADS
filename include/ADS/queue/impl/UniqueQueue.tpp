/*--------------------------------------------------------------------------*/
/*-------------------------- File UniqueQueue.tpp --------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * The operations of UniqueQueue [see UniqueQueue.h], with their contracts.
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

template< std::equality_comparable T , Duplicate D , class H >
UniqueQueue< T , D , H >::UniqueQueue( const UniqueQueue & o )
    : f_L( o.f_L ) , f_size( o.f_size )
{
 reindex();
 }

template< std::equality_comparable T , Duplicate D , class H >
UniqueQueue< T , D , H >::UniqueQueue( UniqueQueue && o ) noexcept
    : f_L( std::move( o.f_L ) ) , f_size( std::exchange( o.f_size , 0 ) ) ,
      f_index( std::move( o.f_index ) )
{
 if constexpr( hashed )
  o.f_index.clear();
 }

template< std::equality_comparable T , Duplicate D , class H >
UniqueQueue< T , D , H > &
UniqueQueue< T , D , H >::operator=( UniqueQueue && o ) noexcept
{
 if( this != &o ) {
  f_L = std::move( o.f_L );
  f_size = std::exchange( o.f_size , 0 );
  f_index = std::move( o.f_index );
  if constexpr( hashed )
   o.f_index.clear();
  }
 return( *this );
 }

template< std::equality_comparable T , Duplicate D , class H >
UniqueQueue< T , D , H > &
UniqueQueue< T , D , H >::operator=( const UniqueQueue & o )
{
 if( this != &o ) {
  UniqueQueue c( o );  // the copy first: o kept if it throws
  *this = std::move( c );
  }
 return( *this );
 }

template< std::equality_comparable T , Duplicate D , class H >
void UniqueQueue< T , D , H >::reindex( void )
{
 if constexpr( hashed ) {
  f_index.clear();
  f_index.reserve( f_size );
  for( auto p = f_L.head() ; ! f_L.finished( p ) ; p = f_L.next( p ) )
   f_index.insert( f_L.read( p ) , p );
  }
 }

template< std::equality_comparable T , Duplicate D , class H >
bool UniqueQueue< T , D , H >::empty( void ) const
{
 return( f_L.empty() );
 }

template< std::equality_comparable T , Duplicate D , class H >
void UniqueQueue< T , D , H >::enqueue( const T & v )
{
 const auto p = find( v );
 if( f_L.finished( p ) ) {  // a new item
  const auto q = f_L.insert( f_L.next( f_L.tail() ) , v );
  if constexpr( hashed ) {
   try {
    f_index.insert( v , q );
    }
   catch( ... ) {  // the queue as it was
    f_L.remove( q );
    throw;
    }
   }
  ++f_size;
  ADS_POST( contains( v ) &&
	    ( D == Duplicate::IGNORE_NEW || f_L.read( f_L.tail() ) == v ) );
  }
 else if constexpr( D == Duplicate::FORGET_OLD ) {
  // the copy at the back before the old one goes, which v may be (as in
  // enqueue( top() )), so that a throw leaves the queue as it was; no
  // second scan
  const auto q = f_L.insert( f_L.next( f_L.tail() ) , v );
  f_L.remove( p );
  const T & w = f_L.read( q );
  if constexpr( hashed )
   *f_index.find( w ) = q;
  ADS_POST( contains( w ) && ( f_L.read( f_L.tail() ) == w ) );
  }
 ADS_INVARIANT( unique() );
 }

template< std::equality_comparable T , Duplicate D , class H >
T UniqueQueue< T , D , H >::dequeue( void )
{
 ADS_PRE( ! empty() );
 T v = f_L.read( f_L.head() );
 if constexpr( hashed )
  f_index.remove( v );
 f_L.remove( f_L.head() );
 --f_size;
 return( v );
 }

template< std::equality_comparable T , Duplicate D , class H >
const T & UniqueQueue< T , D , H >::top( void ) const
{
 ADS_PRE( ! empty() );
 return( f_L.read( f_L.head() ) );
 }

template< std::equality_comparable T , Duplicate D , class H >
bool UniqueQueue< T , D , H >::contains( const T & v ) const
{
 return( ! f_L.finished( find( v ) ) );
 }

template< std::equality_comparable T , Duplicate D , class H >
std::size_t UniqueQueue< T , D , H >::size( void ) const
{
 return( f_size );
 }

template< std::equality_comparable T , Duplicate D , class H >
typename List< T >::Pos UniqueQueue< T , D , H >::find( const T & v ) const
{
 if constexpr( hashed ) {
  if( const auto * q = f_index.find( v ) )
   return( *q );
  return( f_L.next( f_L.tail() ) );  // past the back, finished
  }
 else {
  auto p = f_L.head();
  while( ! f_L.finished( p ) && ! ( f_L.read( p ) == v ) )
   p = f_L.next( p );
  return( p );
  }
 }

template< std::equality_comparable T , Duplicate D , class H >
bool UniqueQueue< T , D , H >::unique( void ) const
{
 for( auto p = f_L.head() ; ! f_L.finished( p ) ; p = f_L.next( p ) )
  for( auto q = f_L.next( p ) ; ! f_L.finished( q ) ; q = f_L.next( q ) )
   if( f_L.read( p ) == f_L.read( q ) )
    return( false );
 return( true );
 }

/*--------------------------------------------------------------------------*/

}  // end( namespace ADS )

/*--------------------------------------------------------------------------*/
/*------------------------ End File UniqueQueue.tpp ------------------------*/
/*--------------------------------------------------------------------------*/
