/*--------------------------------------------------------------------------*/
/*------------------------ File SegmentedVector.tpp ------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * The operations of SegmentedVector [see `SegmentedVector.h`], with their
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

template< class T , unsigned K , class A >
template< class V >
void SegmentedVector< T , K , A >::room( V & v , std::size_t k )
{
 // the capacity doubled when it lacks, so that k items at a time cost
 // O( k ) amortized
 if( v.size() + k > v.capacity() )
  v.reserve( std::max( v.size() + k , 2 * v.capacity() ) );
 }

template< class T , unsigned K , class A >
void SegmentedVector< T , K , A >::grow( void )
{
 // the room in the directory and in the bitmaps first, then the segment,
 // so that a throw leaves the vector as it was
 room( f_seg , 1 );
 room( f_live , kSegment / 64 );
 A & a = f_a.alloc();
 T * s = Traits::allocate( a , kSegment );
 f_seg.push_back( s );
 f_live.resize( f_live.size() + kSegment / 64 , 0 );
 }

template< class T , unsigned K , class A >
void SegmentedVector< T , K , A >::trim( std::size_t keep ) noexcept
{
 // the segments from keep on freed, their items already gone
 A & a = f_a.alloc();
 while( f_seg.size() > keep ) {
  Traits::deallocate( a , f_seg.back() , kSegment );
  f_seg.pop_back();
  }
 f_live.resize( f_seg.size() * ( kSegment / 64 ) );
 }

template< class T , unsigned K , class A >
void SegmentedVector< T , K , A >::release( void ) noexcept
{
 if constexpr( ! std::is_trivially_destructible_v< T > )
  for( Handle h = firstAlive() ; h != kNone ; h = nextAlive( h + 1 ) )
   std::destroy_at( place( h ) );
 trim( 0 );
 f_free.clear();
 f_m = f_n = 0;
 }

template< class T , unsigned K , class A >
bool SegmentedVector< T , K , A >::valid( void ) const
{
 std::size_t n = 0;
 for( std::uint64_t w : f_live )
  n += std::size_t( std::popcount( w ) );
 if( ( n != f_n ) || ( f_n + f_free.size() != f_m ) ||
     ( f_seg.size() * kSegment < f_m ) ||
     ( f_live.size() != f_seg.size() * ( kSegment / 64 ) ) )
  return( false );
 for( Handle h : f_free )
  if( ( h >= f_m ) || alive( h ) )
   return( false );
 return( true );
 }

template< class T , unsigned K , class A >
auto SegmentedVector< T , K , A >::operator=( SegmentedVector && o )
  -> SegmentedVector &
{
 if( this == &o )
  return( *this );
 ADS_PRE( detail::stealAlloc( f_a.alloc() , o.f_a.alloc() ) );
 release();
 detail::moveAssignAlloc( f_a.alloc() , o.f_a.alloc() );
 f_seg = std::move( o.f_seg );
 f_live = std::move( o.f_live );
 f_free = std::move( o.f_free );
 f_m = std::exchange( o.f_m , 0 );
 f_n = std::exchange( o.f_n , 0 );
 o.f_seg.clear();
 o.f_live.clear();
 o.f_free.clear();
 return( *this );
 }

template< class T , unsigned K , class A >
auto SegmentedVector< T , K , A >::nextAlive( Handle h ) const noexcept
  -> Handle
{
 if( h >= f_m )
  return( kNone );
 std::size_t w = h >> 6;
 std::uint64_t b = f_live[ w ] & ( ~std::uint64_t( 0 ) << ( h & 63 ) );
 const std::size_t W = ( f_m + 63 ) >> 6;
 while( ! b ) {
  if( ++w >= W )
   return( kNone );
  b = f_live[ w ];
  }
 const std::size_t r = ( w << 6 ) + std::size_t( std::countr_zero( b ) );
 return( ( r < f_m ) ? Handle( r ) : kNone );
 }

template< class T , unsigned K , class A >
template< class F >
void SegmentedVector< T , K , A >::forEach( F && f ) const
{
 const std::size_t W = ( f_m + 63 ) >> 6;
 for( std::size_t w = 0 ; w < W ; ++w )
  for( std::uint64_t b = f_live[ w ] ; b ; b &= b - 1 ) {
   const Handle h =
     Handle( ( w << 6 ) + std::size_t( std::countr_zero( b ) ) );
   f( h , std::as_const( *place( h ) ) );
   }
 }

template< class T , unsigned K , class A >
template< class... Args >
auto SegmentedVector< T , K , A >::emplace_back( Args &&... args ) -> Handle
{
 ADS_PRE( f_m < kNone );
 const Handle h = Handle( f_m );
 if( ( h >> K ) == f_seg.size() )
  grow();
 ::new( static_cast< void * >( f_seg[ h >> K ] + ( h & ( kSegment - 1 ) ) ) )
   T( std::forward< Args >( args )... );
 setBit( h );
 ++f_m;
 ++f_n;
 ADS_INVARIANT( valid() );
 return( h );
 }

template< class T , unsigned K , class A >
template< class... Args >
auto SegmentedVector< T , K , A >::emplace( Args &&... args ) -> Handle
{
 if( f_free.empty() )
  return( emplace_back( std::forward< Args >( args )... ) );
 const Handle h = f_free.back();
 ::new( static_cast< void * >( f_seg[ h >> K ] + ( h & ( kSegment - 1 ) ) ) )
   T( std::forward< Args >( args )... );
 f_free.pop_back();
 setBit( h );
 ++f_n;
 ADS_INVARIANT( valid() );
 return( h );
 }

template< class T , unsigned K , class A >
void SegmentedVector< T , K , A >::erase( Handle h )
{
 ADS_PRE( alive( h ) );
 room( f_free , 1 );  // first: a throw changes nothing
 std::destroy_at( place( h ) );
 clearBit( h );
 f_free.push_back( h );
 --f_n;
 ADS_INVARIANT( valid() );
 }

template< class T , unsigned K , class A >
template< class F >
std::size_t SegmentedVector< T , K , A >::compact( F && f )
{
 static_assert( std::is_nothrow_move_constructible_v< T > ,
		"SegmentedVector::compact: T moved with no throw" );
 // the live items in increasing order of their handles, each moved to
 // the lowest free slot d, whose bit is set; the bits from d on cleared
 Handle d = 0;
 for( Handle h = firstAlive() ; h != kNone ; h = nextAlive( h + 1 ) , ++d )
  if( h != d ) {
   T * s = place( h );
   ::new( static_cast< void * >( f_seg[ d >> K ] + ( d & ( kSegment - 1 ) ) ) )
     T( std::move( *s ) );
   std::destroy_at( s );
   clearBit( h );
   setBit( d );
   f( h , d );
   }
 f_m = d;
 f_free.clear();
 trim( ( f_m + kSegment - 1 ) >> K );
 ADS_POST( f_m == f_n );
 ADS_INVARIANT( valid() );
 return( f_m );
 }

/*--------------------------------------------------------------------------*/

}  // end( namespace ADS )

/*--------------------------------------------------------------------------*/
/*---------------------- End File SegmentedVector.tpp ----------------------*/
/*--------------------------------------------------------------------------*/
