/*--------------------------------------------------------------------------*/
/*------------------------- File FlatHashTable.tpp -------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * The operations of FlatHashTable [see FlatHashTable.h], with their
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

/*--------------------------------------------------------------------------*/
/*---------------------------- THE MIXED HASH ------------------------------*/
/*--------------------------------------------------------------------------*/

inline std::uint64_t detail::mulx( std::uint64_t a , std::uint64_t b )
{
 std::uint64_t h = 0;
 const std::uint64_t l = wideProduct( a , b , h );
 return( l ^ h );
 }

constexpr std::uint64_t detail::mulxPortable( std::uint64_t a ,
					      std::uint64_t b )
{
 constexpr std::uint64_t LOW = 0xFFFFFFFFULL;
 const std::uint64_t a0 = a & LOW , a1 = a >> 32 , b0 = b & LOW , b1 = b >> 32;
 const std::uint64_t p00 = a0 * b0 , p01 = a0 * b1 , p10 = a1 * b0 ,
		     p11 = a1 * b1;
 const std::uint64_t mid = ( p00 >> 32 ) + ( p01 & LOW ) + ( p10 & LOW );
 const std::uint64_t lo = ( mid << 32 ) | ( p00 & LOW );
 const std::uint64_t hi = p11 + ( p01 >> 32 ) + ( p10 >> 32 ) + ( mid >> 32 );
 return( lo ^ hi );
 }

namespace detail
{

/// the fingerprint of each low byte b of a mixed hash, b or 1 for 0, in
/// each of 4 bytes, so that SSE2 spreads it by one shuffle of words
alignas( 64 ) inline constexpr auto flatTags = []( void )
{
 std::array< std::uint32_t , 256 > t{};
 for( std::uint32_t b = 0 ; b < 256 ; ++b )
  t[ b ] = ( b ? b : 1 ) * 0x01010101U;
 return( t );
 }();

}  // end( namespace detail )

/// the table on the places of ADS, in the definitions below
#define ADS_FLAT_NATIVE FlatHashTable< K, V, H, Eq, A, NoObservers >

/// the table on the places of Boost, in the definitions below
#define ADS_FLAT_BOOSTED FlatHashTable< K, V, H, Eq, A, BoostPlaces >

/*--------------------------------------------------------------------------*/
/*---------------------- CONSTRUCTION AND DESTRUCTION ----------------------*/
/*--------------------------------------------------------------------------*/

template< class K , class V , class H , class Eq , class A >
ADS_FLAT_NATIVE::FlatHashTable( std::size_t n , H h , Eq eq )
    : f_h( std::move( h ) ) , f_eq( std::move( eq ) )
{
 if( n > 0 )
  rebuild( groups( n ) , []( FlatHashTable & , auto & ) { } );
 }

template< class K , class V , class H , class Eq , class A >
ADS_FLAT_NATIVE::FlatHashTable( std::size_t n , H h , Eq eq , const A & alloc )
    : Holder( alloc ) , f_h( std::move( h ) ) , f_eq( std::move( eq ) )
{
 if( n > 0 )
  rebuild( groups( n ) , []( FlatHashTable & , auto & ) { } );
 }

template< class K , class V , class H , class Eq , class A >
ADS_FLAT_NATIVE::FlatHashTable( const FlatHashTable & o )
    : Holder( detail::copyAlloc( o.alloc() ) ) , f_h( o.f_h ) , f_eq( o.f_eq )
{
 if constexpr( ! STD ) {  // on the allocator
  copy( o );
  return;
  }
 if( o.f_cap == 0 )
  return;
 const std::size_t G = o.f_mask + 1;
 Group * ctrl;
 Slot * const slot = allocate( G , ctrl );
 std::memcpy( static_cast< void * >( ctrl ) , o.f_ctrl , G * sizeof( Group ) );
 std::size_t n = 0;  // the pairs copied so far
 try {               // the same places, copied
  o.eachSlot( [ & ]( const Slot * p ) {
   std::construct_at( &slot[ p - o.f_slot ].kv , p->kv );
   ++n;
   } );
  }
 catch( ... ) {
  o.eachSlot( [ & ]( const Slot * p ) {
   if( n > 0 ) {
    std::destroy_at( &slot[ p - o.f_slot ].kv );
    --n;
    }
   } );
  deallocate( slot , ctrl , G );
  throw;
  }
 f_ctrl = ctrl;
 f_slot = slot;
 f_cap = o.f_cap;
 f_mask = o.f_mask;
 f_shift = o.f_shift;
 f_max = o.f_max;
 f_size = o.f_size;
 f_deleted = o.f_deleted;
 }

template< class K , class V , class H , class Eq , class A >
ADS_FLAT_NATIVE::FlatHashTable( const FlatHashTable & o , const A & alloc )
    : Holder( alloc ) , f_h( o.f_h ) , f_eq( o.f_eq )
{
 copy( o );
 }

template< class K , class V , class H , class Eq , class A >
void ADS_FLAT_NATIVE::copy( const FlatHashTable & o )
{
 if( o.f_cap == 0 )
  return;
 const std::size_t G = o.f_mask + 1;
 Group * ctrl;
 Slot * const slot = obtain( G , ctrl );
 std::memcpy( static_cast< void * >( ctrl ) , o.f_ctrl , G * sizeof( Group ) );
 std::size_t n = 0;  // the pairs copied so far
 try {               // the same places, copied
  o.eachSlot( [ & ]( const Slot * p ) {
   std::construct_at( &slot[ p - o.f_slot ].kv , p->kv );
   ++n;
   } );
  }
 catch( ... ) {
  o.eachSlot( [ & ]( const Slot * p ) {
   if( n > 0 ) {
    std::destroy_at( &slot[ p - o.f_slot ].kv );
    --n;
    }
   } );
  yield( slot , ctrl , G );
  throw;
  }
 f_ctrl = ctrl;
 f_slot = slot;
 f_cap = o.f_cap;
 f_mask = o.f_mask;
 f_shift = o.f_shift;
 f_max = o.f_max;
 f_size = o.f_size;
 f_deleted = o.f_deleted;
 }

template< class K , class V , class H , class Eq , class A >
ADS_FLAT_NATIVE::FlatHashTable( FlatHashTable && o ) noexcept
    : Holder( std::move( o.alloc() ) ) , f_ctrl( o.f_ctrl ) ,
      f_slot( o.f_slot ) ,
      f_cap( o.f_cap ) , f_mask( o.f_mask ) , f_shift( o.f_shift ) ,
      f_max( o.f_max ) , f_size( o.f_size ) , f_deleted( o.f_deleted ) ,
      f_h( std::move( o.f_h ) ) , f_eq( std::move( o.f_eq ) )
{
 o.f_ctrl = s_none;
 o.f_slot = nullptr;
 o.f_cap = o.f_mask = o.f_max = o.f_size = o.f_deleted = 0;
 o.f_shift = 63;
 }

template< class K , class V , class H , class Eq , class A >
ADS_FLAT_NATIVE::FlatHashTable( FlatHashTable && o , const A & alloc )
    : Holder( alloc ) , f_h( o.f_h ) , f_eq( o.f_eq )
{
 if( this->alloc() == o.alloc() ) {  // the places of o
  swap( o );
  return;
  }
 reserve( o.f_size );  // else the pairs, one by one
 o.eachSlot( [ & ]( Slot * p ) {
  put( std::move( p->kv.first ) , std::move( p->kv.second ) );
  } );
 o.clear();
 }

template< class K , class V , class H , class Eq , class A >
ADS_FLAT_NATIVE & ADS_FLAT_NATIVE::operator=( FlatHashTable o ) noexcept
 requires detail::alwaysEqualAlloc< A >
{
 swap( o );
 return( *this );
 }

template< class K , class V , class H , class Eq , class A >
ADS_FLAT_NATIVE & ADS_FLAT_NATIVE::operator=( const FlatHashTable & o )
 requires( ! detail::alwaysEqualAlloc< A > )
{
 if( this == &o )
  return( *this );
 if constexpr( detail::copyPropagates< A > )
  if( this->alloc() != o.alloc() )
   release();  // the places go back to the allocator that gave them
 detail::copyAssignAlloc( this->alloc() , o.alloc() );
 FlatHashTable t( o , this->alloc() );
 swap( t );
 return( *this );
 }

template< class K , class V , class H , class Eq , class A >
ADS_FLAT_NATIVE & ADS_FLAT_NATIVE::operator=( FlatHashTable && o )
 requires( ! detail::alwaysEqualAlloc< A > )
{
 if( this == &o )
  return( *this );
 if( detail::stealAlloc( this->alloc() , o.alloc() ) ) {
  release();
  detail::moveAssignAlloc( this->alloc() , o.alloc() );
  swap( o );  // the allocators are now equal
  }
 else {
  FlatHashTable t( std::move( o ) , this->alloc() );
  swap( t );
  }
 return( *this );
 }

template< class K , class V , class H , class Eq , class A >
ADS_FLAT_NATIVE::~FlatHashTable()
{
 release();
 }

template< class K , class V , class H , class Eq , class A >
void ADS_FLAT_NATIVE::swap( FlatHashTable & o ) noexcept(
  detail::swapNoexcept< A > )
{
 detail::swapCheck( this->alloc() , o.alloc() );
 using std::swap;
 swap( f_ctrl , o.f_ctrl );
 swap( f_slot , o.f_slot );
 swap( f_cap , o.f_cap );
 swap( f_mask , o.f_mask );
 swap( f_shift , o.f_shift );
 swap( f_max , o.f_max );
 swap( f_size , o.f_size );
 swap( f_deleted , o.f_deleted );
 swap( f_h , o.f_h );
 swap( f_eq , o.f_eq );
 detail::swapAlloc( this->alloc() , o.alloc() );
 }

template< class K , class V , class H , class Eq , class A >
auto ADS_FLAT_NATIVE::get_allocator( void ) const -> allocator_type
{
 return( this->alloc() );
 }

/*--------------------------------------------------------------------------*/
/*---------------------------- THE DICTIONARY ------------------------------*/
/*--------------------------------------------------------------------------*/

template< class K , class V , class H , class Eq , class A >
ADS_FLAT_INLINE std::optional< V >
ADS_FLAT_NATIVE::lookup( const K & k ) const
{
 const V * v = find( k );
 if( v )
  return( *v );
 return( std::nullopt );
 }

template< class K , class V , class H , class Eq , class A >
ADS_FLAT_INLINE const V * ADS_FLAT_NATIVE::find( const K & k ) const
{
 const Slot * s = locate( mix( k ) , k );
 return( s ? &s->kv.second : nullptr );
 }

template< class K , class V , class H , class Eq , class A >
ADS_FLAT_INLINE V * ADS_FLAT_NATIVE::find( const K & k )
{
 return( const_cast< V * >( std::as_const( *this ).find( k ) ) );
 }

template< class K , class V , class H , class Eq , class A >
ADS_FLAT_INLINE bool ADS_FLAT_NATIVE::insert( const K & k , const V & v )
{
 return( put( k , v ) );
 }

template< class K , class V , class H , class Eq , class A >
ADS_FLAT_INLINE bool ADS_FLAT_NATIVE::insert( K && k , V && v )
{
 return( put( std::move( k ) , std::move( v ) ) );
 }

template< class K , class V , class H , class Eq , class A >
bool ADS_FLAT_NATIVE::remove( const K & k )
{
 // the first group alone, the common case, as in locate(): the place j
 // found there is emptied by writing the whole group, whose address
 // depends only on the hash, while that of the byte j depends on the
 // control bytes just read; a later load can then pass the store before
 // the control bytes arrive, so that the removals of distinct keys overlap
 // their misses as the searches do; k may be the key removed or live in
 // its value, which the checks after the removal would read
 const detail::Kept k0( k );
 const std::uint64_t x = mix( k );
 const std::size_t g = home( x );
 Group & c = f_ctrl[ g ];
 const std::uint8_t over = c.c[ OVER ];
 if( Mask m = match( c , tag( x ) ) ) {
  Slot * p = f_slot + g * SLOTS;
  do {
   const std::size_t j = lowest( m );
   if( f_eq( p[ j ].kv.first , k ) ) [[likely]] {
    std::destroy_at( &p[ j ].kv );
    vacate( c , j );
    ++f_deleted;  // see drop()
    --f_size;
    ADS_POST( locate( x , *k0 ) == nullptr );
    ADS_INVARIANT( consistent( x ) );
    return( true );
    }
   m &= m - 1;
   } while( m );
  }
 if( ! ( over & bit( x ) ) ) [[likely]]
  return( false );  // no key of x went past g
 Slot * s = further< K >( x , g , k );
 if( ! s )
  return( false );
 const std::size_t e = std::size_t( s - f_slot );  // the place of s
 drop( e + e / SLOTS );
 ADS_POST( locate( x , *k0 ) == nullptr );
 ADS_INVARIANT( consistent( x ) );
 return( true );
 }

template< class K , class V , class H , class Eq , class A >
ADS_FLAT_INLINE bool ADS_FLAT_NATIVE::contains( const K & k ) const
{
 return( find( k ) != nullptr );
 }

template< class K , class V , class H , class Eq , class A >
std::size_t ADS_FLAT_NATIVE::size( void ) const
{
 return( f_size );
 }

template< class K , class V , class H , class Eq , class A >
bool ADS_FLAT_NATIVE::empty( void ) const
{
 return( f_size == 0 );
 }

template< class K , class V , class H , class Eq , class A >
std::size_t ADS_FLAT_NATIVE::capacity( void ) const
{
 return( f_cap );
 }

template< class K , class V , class H , class Eq , class A >
double ADS_FLAT_NATIVE::load( void ) const
{
 return( f_cap ? double( f_size ) / f_cap : 0.0 );
 }

template< class K , class V , class H , class Eq , class A >
std::size_t ADS_FLAT_NATIVE::deleted( void ) const
{
 std::size_t d = 0;  // the empty places counted
 for( std::size_t g = 0 ; f_cap && ( g <= f_mask ) ; ++g )
  if( f_ctrl[ g ].c[ OVER ] )
   d += std::size_t( std::popcount( empties( f_ctrl[ g ] ) ) );
 return( d );
 }

template< class K , class V , class H , class Eq , class A >
bool ADS_FLAT_NATIVE::recount( void )
{
 f_deleted = deleted();
 return( f_size + f_deleted + f_cap / 16 < f_max );
 }

template< class K , class V , class H , class Eq , class A >
std::size_t ADS_FLAT_NATIVE::max_size( void ) const
{
 return( bound( mostGroups() * SLOTS ) );
 }

template< class K , class V , class H , class Eq , class A >
void ADS_FLAT_NATIVE::reserve( std::size_t n )
{
 const std::size_t G = groups( n );
 if( G * SLOTS > f_cap )
  rebuild( G , []( FlatHashTable & , auto & ) { } );
 }

template< class K , class V , class H , class Eq , class A >
void ADS_FLAT_NATIVE::clear( void )
{
 if constexpr( ! std::is_trivially_destructible_v< std::pair< K , V > > )
  eachSlot( [ & ]( Slot * p ) { std::destroy_at( &p->kv ); } );
 if( f_cap )
  std::memset( static_cast< void * >( f_ctrl ) , 0 ,
	       ( f_mask + 1 ) * sizeof( Group ) );
 f_size = f_deleted = 0;
 }

template< class K , class V , class H , class Eq , class A >
template< class F >
void ADS_FLAT_NATIVE::forEach( F && f ) const
{
 eachSlot( [ & ]( const Slot * p ) {
  f( p->kv.first , std::as_const( p->kv.second ) );
  } );
 }

template< class K , class V , class H , class Eq , class A >
template< class F >
void ADS_FLAT_NATIVE::forEach( F && f )
{
 eachSlot(
   [ & ]( Slot * p ) { f( std::as_const( p->kv.first ) , p->kv.second ); } );
 }

template< class K , class V , class H , class Eq , class A >
typename ADS_FLAT_NATIVE::const_iterator ADS_FLAT_NATIVE::begin( void ) const
{
 if( f_size == 0 )
  return( end() );
 const_iterator it( f_ctrl , f_slot , fulls( *f_ctrl ) );
 if( ! it.f_m )
  it.forward();
 return( it );
 }

template< class K , class V , class H , class Eq , class A >
typename ADS_FLAT_NATIVE::const_iterator ADS_FLAT_NATIVE::end( void ) const
{
 // a place-less table ends at the sentinel of its own `s_none`, the one
 // of the module that emptied it, so that its end is the same in every
 // module of a program that hides its symbols
 return( const_iterator( f_ctrl + ( f_cap ? f_mask + 1 : 2 ) , f_slot + f_cap ,
			  FIRST ) );
 }

template< class K , class V , class H , class Eq , class A >
typename ADS_FLAT_NATIVE::const_iterator
ADS_FLAT_NATIVE::erase( const_iterator it )
{
 const std::size_t i =
   std::size_t( it.f_g - f_ctrl ) * GROUP + lowest( it.f_m );
 ADS_PRE( ( f_cap > 0 ) && ( it.f_g >= f_ctrl ) &&
	  ( i < ( f_mask + 1 ) * GROUP ) && ( ctrl( i ) != EMPTY ) &&
	  ( slot( i ) == it.f_b + lowest( it.f_m ) ) );
 [[maybe_unused]] const std::uint64_t x =  // for the invariant only
   ADS_CONTRACTS >= 3 ? mix( slot( i )->kv.first ) : 0;
 drop( i );
 ADS_INVARIANT( consistent( x ) );
 return( ++it );
 }

template< class K , class V , class H , class Eq , class A >
auto ADS_FLAT_NATIVE::erase( const K & k ) -> size_type
{
 return( remove( k ) ? 1 : 0 );
 }

template< class K , class V , class H , class Eq , class A >
auto ADS_FLAT_NATIVE::count( const K & k ) const -> size_type
{
 return( contains( k ) ? 1 : 0 );
 }

template< class K , class V , class H , class Eq , class A >
V & ADS_FLAT_NATIVE::operator[]( const K & k )
{
 return( *place< false >( k ).first );
 }

template< class K , class V , class H , class Eq , class A >
V & ADS_FLAT_NATIVE::operator[]( K && k )
{
 return( *place< false >( std::move( k ) ).first );
 }

template< class K , class V , class H , class Eq , class A >
template< class M >
std::pair< V * , bool > ADS_FLAT_NATIVE::insert_or_assign( const K & k ,
							  M && v )
{
 return( place< true >( k , std::forward< M >( v ) ) );
 }

template< class K , class V , class H , class Eq , class A >
template< class M >
std::pair< V * , bool > ADS_FLAT_NATIVE::insert_or_assign( K && k , M && v )
{
 return( place< true >( std::move( k ) , std::forward< M >( v ) ) );
 }

template< class K , class V , class H , class Eq , class A >
template< class... Args >
std::pair< V * , bool > ADS_FLAT_NATIVE::emplace( Args &&... a )
{
 std::pair< K , V > kv( std::forward< Args >( a )... );
 return( place< false >( std::move( kv.first ) , std::move( kv.second ) ) );
 }

template< class K , class V , class H , class Eq , class A >
void ADS_FLAT_NATIVE::merge( FlatHashTable & o )
{
 if( this == &o )
  return;
 // a key moves only when it is inserted, since place() forwards it only to
 // build the new pair; the walk of o by the masks of its groups taken
 // before each group is visited is not disturbed by the removals
 o.eachSlot( [ & ]( Slot * p ) {
  if( place< false >( std::move( p->kv.first ) , std::move( p->kv.second ) )
	.second ) {
   const std::size_t e = std::size_t( p - o.f_slot );  // the place of p
   o.drop( e + e / SLOTS );
   }
  } );
 }

template< class K , class V , class H , class Eq , class A >
void ADS_FLAT_NATIVE::rehash( size_type n )
{
 if( ( f_size == 0 ) && ( n == 0 ) ) {
  release();
  return;
  }
 if( n > mostGroups() * SLOTS )
  throw( std::length_error( "FlatHashTable::rehash: more places than "
			    "max_size() needs" ) );
 std::size_t G = std::max( groups( f_size ) , std::size_t( 2 ) );
 while( G * SLOTS < n )
  G *= 2;
 rebuild( G , []( FlatHashTable & , auto & ) { } );
 }

template< class K , class V , class H , class Eq , class A >
void ADS_FLAT_NATIVE::const_iterator::forward( void )
{
 do {  // the sentinel ends it
  ++f_g;
  f_b += SLOTS;
  } while( ! ( f_m = fulls( *f_g ) ) );
 }

template< class K , class V , class H , class Eq , class A >
typename ADS_FLAT_NATIVE::const_iterator &
ADS_FLAT_NATIVE::const_iterator::operator--( void )
{
 // the full places before this one in its group, else in a group before
 Mask m = fulls( *f_g ) & ( ( f_m & ( Mask( 0 ) - f_m ) ) - 1 );
 while( ! m ) {
  --f_g;
  f_b -= SLOTS;
  m = fulls( *f_g );
  }
 const int h = std::bit_width( m ) - 1;  // the highest, and on from it
 f_m = fulls( *f_g ) >> h << h;
 return( *this );
 }

/*--------------------------------------------------------------------------*/
/*------------------------------ THE GROUPS --------------------------------*/
/*--------------------------------------------------------------------------*/

template< class K , class V , class H , class Eq , class A >
template< class Q >
ADS_FLAT_INLINE std::uint64_t ADS_FLAT_NATIVE::mix( const Q & k ) const
{
 if constexpr( AVALANCHING )
  return( detail::hash64( f_h , k ) );
 else
  return( detail::mulx( detail::hash64( f_h , k ) , 0x9e3779b97f4a7c15ULL ) );
 }

template< class K , class V , class H , class Eq , class A >
ADS_FLAT_INLINE std::uint32_t ADS_FLAT_NATIVE::tag( std::uint64_t x )
{
 return( detail::flatTags[ x & 0xFF ] );
 }

template< class K , class V , class H , class Eq , class A >
ADS_FLAT_INLINE std::uint8_t ADS_FLAT_NATIVE::bit( std::uint64_t x )
{
 return( std::uint8_t( 1 << ( x & 7 ) ) );
 }

template< class K , class V , class H , class Eq , class A >
ADS_FLAT_INLINE std::size_t ADS_FLAT_NATIVE::home( std::uint64_t x ) const
{
 return( std::size_t( x >> f_shift ) );
 }

template< class K , class V , class H , class Eq , class A >
ADS_FLAT_INLINE std::uint64_t ADS_FLAT_NATIVE::word( const std::uint8_t * c )
{
 std::uint64_t w;
 std::memcpy( &w , c , 8 );
 if constexpr( std::endian::native == std::endian::big ) {
  std::uint64_t r = 0;  // the byte 0 in the low bits
  for( int j = 0 ; j < 8 ; ++j , w >>= 8 )
   r = ( r << 8 ) | ( w & 0xFF );
  w = r;
  }
 return( w );
 }

template< class K , class V , class H , class Eq , class A >
ADS_FLAT_INLINE std::uint64_t ADS_FLAT_NATIVE::zeros( std::uint64_t w )
{
 // the low 7 bits of a byte plus 0x7F carry into its bit 7 unless they
 // are 0, and never into the next byte
 constexpr std::uint64_t L7 = 0x7F7F7F7F7F7F7F7FULL;
 return( ~( ( ( w & L7 ) + L7 ) | w | L7 ) );
 }

template< class K , class V , class H , class Eq , class A >
ADS_FLAT_INLINE typename ADS_FLAT_NATIVE::Mask
ADS_FLAT_NATIVE::gather( std::uint64_t z )
{
 // the bit 8 j of z >> 7 times 2^( 56 - 7 j ) lands on the bit 56 + j, and
 // no two products share a bit
 return( Mask( ( ( z >> 7 ) * 0x0102040810204080ULL ) >> 56 ) );
 }

template< class K , class V , class H , class Eq , class A >
ADS_FLAT_INLINE typename ADS_FLAT_NATIVE::Mask
ADS_FLAT_NATIVE::match( const Group & c , std::uint32_t t )
{
 // the same mask by the vectors of Highway and by broadword operations
#if ADS_FLAT_SIMD == 1
 return( Mask( detail::simd::here::bytesEqual16( c.c , std::uint8_t( t ) ) ) &
	  0x7FFF );
#else
 const std::uint64_t b = ( std::uint64_t( t ) << 32 ) | t;
 return( ( gather( zeros( word( c.c ) ^ b ) ) |
	    ( gather( zeros( word( c.c + 8 ) ^ b ) ) << 8 ) ) &
	  0x7FFF );
#endif
 }

template< class K , class V , class H , class Eq , class A >
ADS_FLAT_INLINE typename ADS_FLAT_NATIVE::Mask
ADS_FLAT_NATIVE::empties( const Group & c )
{
 return( match( c , EMPTY ) );
 }

template< class K , class V , class H , class Eq , class A >
ADS_FLAT_INLINE typename ADS_FLAT_NATIVE::Mask
ADS_FLAT_NATIVE::fulls( const Group & c )
{
 return( empties( c ) ^ 0x7FFF );
 }

template< class K , class V , class H , class Eq , class A >
ADS_FLAT_INLINE std::size_t ADS_FLAT_NATIVE::lowest( Mask m )
{
 return( std::size_t( std::countr_zero( m ) ) >> STRIDE );
 }

template< class K , class V , class H , class Eq , class A >
ADS_FLAT_INLINE std::uint8_t & ADS_FLAT_NATIVE::ctrl( std::size_t i ) const
{
 return( f_ctrl[ i / GROUP ].c[ i % GROUP ] );
 }

template< class K , class V , class H , class Eq , class A >
ADS_FLAT_INLINE typename ADS_FLAT_NATIVE::Slot *
ADS_FLAT_NATIVE::slot( std::size_t i ) const
{
 return( f_slot + ( i - i / GROUP ) );
 }

template< class K , class V , class H , class Eq , class A >
std::size_t ADS_FLAT_NATIVE::offset( std::size_t G )
{
 return( ( G * SLOTS * sizeof( Slot ) + ALIGN - 1 ) / ALIGN * ALIGN );
 }

template< class K , class V , class H , class Eq , class A >
typename ADS_FLAT_NATIVE::Slot * ADS_FLAT_NATIVE::allocate( std::size_t G ,
							    Group *& c )
{
 // no cookie before the array, unlike new Slot[ n ] with a destructor; the
 // groups are implicit-lifetime bytes
 const std::size_t at = offset( G ) , bytes = ( G + 1 ) * sizeof( Group );
 const bool join = G <= JOIN;
 void * const b =
   ::operator new( join ? at + bytes : at , std::align_val_t( ALIGN ) );
 if( join )
  c = reinterpret_cast< Group * >( static_cast< unsigned char * >( b ) + at );
 else
  try {
   c = static_cast< Group * >(
     ::operator new( bytes , std::align_val_t( ALIGN ) ) );
   }
  catch( ... ) {
   ::operator delete( b , std::align_val_t( ALIGN ) );
   throw;
   }
 auto * s = static_cast< Slot * >( b );
 for( std::size_t i = 0 ; i < G * SLOTS ; ++i )
  ::new( static_cast< void * >( s + i ) ) Slot;
 std::memset( static_cast< void * >( c ) , 0 , bytes );
 c[ G ].c[ 0 ] = 1;  // the sentinel, full
 return( s );
 }

template< class K , class V , class H , class Eq , class A >
void ADS_FLAT_NATIVE::deallocate( Slot * s , Group * c ,
				  std::size_t G ) noexcept
{
 if( G > JOIN )
  ::operator delete( static_cast< void * >( c ) , std::align_val_t( ALIGN ) );
 ::operator delete( static_cast< void * >( s ) , std::align_val_t( ALIGN ) );
 }

template< class K , class V , class H , class Eq , class A >
typename ADS_FLAT_NATIVE::Slot * ADS_FLAT_NATIVE::obtain( std::size_t G ,
							  Group *& c )
{
 using Traits = std::allocator_traits< LineAlloc >;
 LineAlloc la( this->alloc() );
 const std::size_t at = offset( G ) , bytes = ( G + 1 ) * sizeof( Group );
 const bool join = G <= JOIN;
 Line * const b = Traits::allocate( la , lines( join ? at + bytes : at ) );
 if( join )
  c = reinterpret_cast< Group * >( reinterpret_cast< unsigned char * >( b ) +
				   at );
 else
  try {
   c = reinterpret_cast< Group * >( Traits::allocate( la , lines( bytes ) ) );
   }
  catch( ... ) {
   Traits::deallocate( la , b , lines( at ) );
   throw;
   }
 auto * s = reinterpret_cast< Slot * >( b );
 for( std::size_t i = 0 ; i < G * SLOTS ; ++i )
  ::new( static_cast< void * >( s + i ) ) Slot;
 std::memset( static_cast< void * >( c ) , 0 , bytes );
 c[ G ].c[ 0 ] = 1;  // the sentinel, full
 return( s );
 }

template< class K , class V , class H , class Eq , class A >
void ADS_FLAT_NATIVE::yield( Slot * s , Group * c , std::size_t G ) noexcept
{
 using Traits = std::allocator_traits< LineAlloc >;
 LineAlloc la( this->alloc() );
 const std::size_t at = offset( G ) , bytes = ( G + 1 ) * sizeof( Group );
 if( G > JOIN ) {
  Traits::deallocate( la , reinterpret_cast< Line * >( c ) , lines( bytes ) );
  Traits::deallocate( la , reinterpret_cast< Line * >( s ) , lines( at ) );
  }
 else
  Traits::deallocate( la , reinterpret_cast< Line * >( s ) ,
		      lines( at + bytes ) );
 }

/*--------------------------------------------------------------------------*/
/*------------------------------ THE PLACES --------------------------------*/
/*--------------------------------------------------------------------------*/

template< class K , class V , class H , class Eq , class A >
template< class Q >
ADS_FLAT_INLINE typename ADS_FLAT_NATIVE::Slot *
ADS_FLAT_NATIVE::scan( std::size_t g , Mask m , const Q & k ) const
{
 Slot * p = f_slot + g * SLOTS;
 ADS::detail::prefetchLine( p );  // issued while m is predicted
 do {
  const std::size_t j = lowest( m );
  if( f_eq( p[ j ].kv.first , k ) ) [[likely]]
   return( p + j );
  m &= m - 1;
  } while( m );
 return( nullptr );
 }

template< class K , class V , class H , class Eq , class A >
template< class Q >
ADS_FLAT_INLINE typename ADS_FLAT_NATIVE::Slot *
ADS_FLAT_NATIVE::locate( std::uint64_t x , const Q & k ) const
{
 // the whole inspection in line, with no call: a call would take the
 // registers that the loop of the caller keeps its values in, and the
 // compiler would no longer place the search for an absent key, which
 // stops at the first group, on the way back to the top of that loop
 std::size_t g = home( x );
 const std::uint32_t t = tag( x );
 for( std::size_t i = 0 ; ; ) {
  const Group & c = f_ctrl[ g ];
  if( const Mask m = match( c , t ) )
   if( Slot * p = scan( g , m , k ) ) [[likely]]
    return( p );
  if( ! ( c.c[ OVER ] & bit( x ) ) ) [[likely]]
   return( nullptr );  // no key of x went past g
  if( ++i > f_mask ) [[unlikely]]
   return( nullptr );  // all the groups seen
  g = ( g + i ) & f_mask;
  }
 }

template< class K , class V , class H , class Eq , class A >
template< class Q >
typename ADS_FLAT_NATIVE::Slot *
ADS_FLAT_NATIVE::further( std::uint64_t x , std::size_t g ,
			  ArgOf< Q > k ) const
{
 const std::uint32_t t = tag( x );
 for( std::size_t i = 1 ; i <= f_mask ; ++i ) {
  g = ( g + i ) & f_mask;
  const Group & c = f_ctrl[ g ];
  if( const Mask m = match( c , t ) )
   if( Slot * p = scan( g , m , k ) )
    return( p );
  if( ! ( c.c[ OVER ] & bit( x ) ) )
   return( nullptr );
  }
 return( nullptr );  // all the groups seen
 }

template< class K , class V , class H , class Eq , class A >
std::size_t ADS_FLAT_NATIVE::claim( std::uint64_t x )
{
 std::size_t g = home( x );
 for( std::size_t i = 1 ; ; ++i ) {
  if( const Mask m = empties( f_ctrl[ g ] ) )
   return( g * GROUP + lowest( m ) );
  f_ctrl[ g ].c[ OVER ] |= bit( x );  // x goes past g
  g = ( g + i ) & f_mask;
  }
 }

template< class K , class V , class H , class Eq , class A >
template< class KK , class VV >
ADS_FLAT_INLINE bool ADS_FLAT_NATIVE::put( KK && k , VV && v )
{
 return(
   place< true >( std::forward< KK >( k ) , std::forward< VV >( v ) ).second );
 }

template< class K , class V , class H , class Eq , class A >
template< class... Args >
ADS_FLAT_INLINE std::pair< V * , bool >
ADS_FLAT_NATIVE::try_emplace( const K & k , Args &&... a )
{
 return( place< false >( k , std::forward< Args >( a )... ) );
 }

template< class K , class V , class H , class Eq , class A >
template< class... Args >
ADS_FLAT_INLINE std::pair< V * , bool >
ADS_FLAT_NATIVE::try_emplace( K && k , Args &&... a )
{
 return( place< false >( std::move( k ) , std::forward< Args >( a )... ) );
 }

template< class K , class V , class H , class Eq , class A >
template< bool Assign , class KK , class... Args >
ADS_FLAT_INLINE std::pair< V * , bool > ADS_FLAT_NATIVE::place( KK && k ,
							       Args &&... a )
{
 // the search of locate(), whose first group also gives the place of a
 // new key when it has an empty one, the common case
 const std::uint64_t x = mix( k );
 const std::size_t g = home( x );
 Group & c = f_ctrl[ g ];
 const std::uint8_t over = c.c[ OVER ];
 Slot * s = nullptr;
 if( const Mask m = match( c , tag( x ) ) )
  s = scan( g , m , k );
 if( ! s && ( over & bit( x ) ) ) [[unlikely]]
  s = further< K >( x , g , k );
 if( s ) {
  if constexpr( Assign )  // replaced in place
   ( ( s->kv.second = std::forward< Args >( a ) ) , ... );
  ADS_INVARIANT( consistent( x ) );
  return( std::pair< V * , bool >( &s->kv.second , false ) );
  }
 if( ( f_size + f_deleted >= f_max ) && ! recount() ) [[unlikely]]
  s = grow( x , std::forward< KK >( k ) , std::forward< Args >( a )... );
 else {
  // the place by its group and its lane, the first group of x when it has
  // an empty place, the common case, whose overflow is the one read above
  std::size_t h = g , j;
  std::uint8_t o = over;
  if( const Mask e = empties( c ) ) [[likely]]
   j = lowest( e );
  else {
   const std::size_t i = claim( x );
   h = i / GROUP;
   j = i % GROUP;
   o = f_ctrl[ h ].c[ OVER ];
   }
  s = f_slot + h * SLOTS + j;
  std::construct_at( &s->kv , std::piecewise_construct ,
		     std::forward_as_tuple( std::forward< KK >( k ) ) ,
		     std::forward_as_tuple( std::forward< Args >( a )... ) );
  // a place counted, with no branch: an empty place of a group with some
  // overflow was emptied by a removal after the group was full, so that
  // then the bound is at least 1
  f_deleted -= std::size_t( o != 0 );
  f_ctrl[ h ].c[ j ] = std::uint8_t( tag( x ) );
  ++f_size;
  }
 ADS_POST( locate( x , s->kv.first ) == s );
 ADS_INVARIANT( consistent( x ) );
 return( std::pair< V * , bool >( &s->kv.second , true ) );
 }

template< class K , class V , class H , class Eq , class A >
template< class KK , class... Args >
typename ADS_FLAT_NATIVE::Slot *
ADS_FLAT_NATIVE::grow( std::uint64_t x , KK && k , Args &&... a )
{
 const std::size_t G = f_cap ? f_mask + 1 : 0;
 const bool twice = f_size + 1 > f_max / 2;
 if( twice && ( G == mostGroups() ) ) [[unlikely]]
  throw( std::length_error( "FlatHashTable::grow: more pairs than "
			    "max_size()" ) );
 std::size_t i = 0;  // the place in the new table
 rebuild(
   twice ? ( G ? 2 * G : 2 ) : G , [ & ]( FlatHashTable & o , auto & place ) {
    i = place( x );
    std::construct_at( &o.slot( i )->kv , std::piecewise_construct ,
		       std::forward_as_tuple( std::forward< KK >( k ) ) ,
		       std::forward_as_tuple( std::forward< Args >( a )... ) );
    o.ctrl( i ) = std::uint8_t( tag( x ) );
    ++o.f_size;
    } );
 return( slot( i ) );  // the new places are those of this table now
 }

template< class K , class V , class H , class Eq , class A >
void ADS_FLAT_NATIVE::drop( std::size_t i )
{
 std::destroy_at( &slot( i )->kv );
 ctrl( i ) = EMPTY;
 ++f_deleted;  // a bound, see f_deleted
 --f_size;
 }

template< class K , class V , class H , class Eq , class A >
ADS_FLAT_INLINE void ADS_FLAT_NATIVE::vacate( Group & c , std::size_t j )
{
#if ADS_FLAT_SIMD == 1
 detail::simd::here::clearByte16( c.c , j );
#else
 c.c[ j ] = EMPTY;
#endif
 }

template< class K , class V , class H , class Eq , class A >
template< class F >
void ADS_FLAT_NATIVE::rebuild( std::size_t G , F && first )
{
 FlatHashTable o( 0 , f_h , f_eq , this->alloc() );  // the new places, in o
 if constexpr( STD )
  o.f_slot = allocate( G , o.f_ctrl );
 else
  o.f_slot = o.obtain( G , o.f_ctrl );
 o.f_cap = G * SLOTS;
 o.f_mask = G - 1;
 o.f_shift = 64 - std::countr_zero( G );
 o.f_max = bound( o.f_cap );
 // the places of the new table are only filled, in the order of each
 // group: the first empty place of the group g is its place n[ g ], and the
 // control bytes are written and never read, where reading them would wait
 // for the byte just written in the same group; the counts of up to 256
 // groups on the stack, with no call to the allocator, those of more from
 // the allocator of the table
 constexpr std::size_t SMALL = 256;
 std::uint8_t local[ SMALL ];
 using Counts = detail::RebindAlloc< A , std::uint8_t >;
 using Traits = std::allocator_traits< Counts >;
 struct Big  // the counts from the allocator, freed at the end
 {
  Counts a;
  std::size_t G;
  std::uint8_t * p;
  ~Big() {
   if( p )
    Traits::deallocate( a , p , G );
   }
  } big{ Counts( this->alloc() ) , G , nullptr };
 if( G > SMALL )
  big.p = Traits::allocate( big.a , G );
 std::uint8_t * const n = big.p ? big.p : local;
 std::memset( n , 0 , G );
 auto group = [ & ]( std::uint64_t x ) {  // the group of claim( x ) on o
  std::size_t g = o.home( x );
  for( std::size_t r = 1 ; n[ g ] == SLOTS ; ++r ) {
   o.f_ctrl[ g ].c[ OVER ] |= bit( x );  // x goes past g
   g = ( g + r ) & o.f_mask;
   }
  return( g );
  };
 auto place = [ & ]( std::uint64_t x ) {  // claim( x ) on o, by n
  const std::size_t g = group( x );
  return( g * GROUP + n[ g ]++ );
  };
 // a pair that moves with no exception is destroyed at once, while its
 // memory is in the cache, instead of by a walk of the old places after,
 // and the new pair of `first` is built before, so that a key or a value
 // that lives in the table is still there to copy; if the hash may throw,
 // the hashes of all the keys are taken first, before any pair moves. A
 // pair that may throw when it moves is copied, the new pair built after
 // the copies, which leave the old places as they were. So a hash, a copy
 // or an allocation that throws leaves this table as it was
 constexpr bool MOVES =
   std::is_nothrow_move_constructible_v< std::pair< K , V > >;
 constexpr bool HASHES =
   noexcept( std::declval< const H & >()( std::declval< const K & >() ) );
 constexpr bool FIRST = MOVES && ! HASHES;  // the hashes first
 struct None
 { };
 auto X = [ & ]( void ) {  // the hashes taken first, if FIRST
  if constexpr( FIRST )
   return( detail::AllocVector< A , std::uint64_t >(
     detail::RebindAlloc< A , std::uint64_t >( this->alloc() ) ) );
  else
   return( None() );
  }();
 std::size_t q = 0;
 // the old and the new place by their slots, the new one by its group and
 // its lane, with no index of a place to turn into a slot
 auto move = [ & ]( Slot * p ) {
  auto & kv = p->kv;
  std::uint64_t x;
  if constexpr( FIRST )
   x = X[ q++ ];
  else
   x = mix( kv.first );
  const std::size_t g = group( x ) , j = n[ g ]++;
  std::construct_at( &o.f_slot[ g * SLOTS + j ].kv ,
		     std::move_if_noexcept( kv ) );
  if constexpr( MOVES )
   std::destroy_at( &kv );
  o.f_ctrl[ g ].c[ j ] = std::uint8_t( tag( x ) );
  };
 // when the hash of a key reads memory at a random place, a miss per key in
 // the order of the places, the memory of a key is prefetched when the walk
 // of the places reaches it, and f( p ) (the hash or the move of the key)
 // runs AHEAD places later, from a ring of the places in between on the
 // stack, so that the misses overlap with no list of the places
 auto walk = [ & ]( auto && f ) {
  if constexpr( detail::kIndirectKey< K > ) {
   constexpr std::size_t AHEAD = 8;
   Slot * ring[ AHEAD ];
   std::size_t r = 0;
   eachSlot( [ & ]( Slot * p ) {
    detail::prefetchKey( p->kv.first );
    if( r >= AHEAD )
     f( ring[ r % AHEAD ] );
    ring[ r++ % AHEAD ] = p;
    } );
   for( std::size_t p = r > AHEAD ? r - AHEAD : 0 ; p < r ; ++p )
    f( ring[ p % AHEAD ] );
   }
  else
   eachSlot( f );
  };
 if constexpr( FIRST ) {
  X.reserve( f_size );
  walk( [ & ]( const Slot * p ) { X.push_back( mix( p->kv.first ) ); } );
  }
 if constexpr( MOVES )
  first( o , place );
 walk( move );
 o.f_size += f_size;
 if constexpr( ! MOVES )
  first( o , place );
 if constexpr( MOVES )
  release( false );  // the old places alone
 swap( o );
 }

template< class K , class V , class H , class Eq , class A >
std::size_t ADS_FLAT_NATIVE::groups( std::size_t n )
{
 if( n == 0 )
  return( 0 );
 if( n > bound( mostGroups() * SLOTS ) )  // else G * SLOTS would wrap
  throw( std::length_error( "FlatHashTable::groups: more pairs than "
			    "max_size()" ) );
 std::size_t G = 2;
 while( n > bound( G * SLOTS ) )
  G *= 2;
 return( G );
 }

template< class K , class V , class H , class Eq , class A >
constexpr std::size_t ADS_FLAT_NATIVE::mostGroups( void )
{
 // the slots and the G + 1 groups of allocate( G ), with the padding of
 // the slots to ALIGN and of the groups to a line
 constexpr std::size_t most =
   std::size_t( std::numeric_limits< std::ptrdiff_t >::max() );
 constexpr std::size_t per = SLOTS * sizeof( Slot ) + sizeof( Group );
 return( std::bit_floor( ( most - 2 * ALIGN - sizeof( Group ) ) / per ) );
 }

template< class K , class V , class H , class Eq , class A >
constexpr std::size_t ADS_FLAT_NATIVE::bound( std::size_t m )
{
 return( m - m / 8 );
 }

template< class K , class V , class H , class Eq , class A >
template< class F >
void ADS_FLAT_NATIVE::each( F && f ) const
{
 if( f_cap == 0 )
  return;
 for( std::size_t g = 0 ; g <= f_mask ; ++g )
  for( Mask m = fulls( f_ctrl[ g ] ) ; m ; m &= m - 1 )
   f( g * GROUP + lowest( m ) );
 }

template< class K , class V , class H , class Eq , class A >
template< class F >
void ADS_FLAT_NATIVE::eachSlot( F && f ) const
{
 if( f_cap == 0 )
  return;
 Slot * b = f_slot;  // the slot of the place 0 of the group g
 for( std::size_t g = 0 ; g <= f_mask ; ++g , b += SLOTS )
  for( Mask m = fulls( f_ctrl[ g ] ) ; m ; m &= m - 1 )
   f( b + lowest( m ) );
 }

template< class K , class V , class H , class Eq , class A >
void ADS_FLAT_NATIVE::release( bool pairs ) noexcept
{
 if( f_cap == 0 )
  return;
 if constexpr( ! std::is_trivially_destructible_v< std::pair< K , V > > )
  if( pairs )
   eachSlot( [ & ]( Slot * p ) { std::destroy_at( &p->kv ); } );
 if constexpr( STD )
  deallocate( f_slot , f_ctrl , f_mask + 1 );
 else
  yield( f_slot , f_ctrl , f_mask + 1 );
 f_ctrl = s_none;
 f_slot = nullptr;
 f_cap = f_mask = f_max = f_size = f_deleted = 0;
 f_shift = 63;
 }

template< class K , class V , class H , class Eq , class A >
bool ADS_FLAT_NATIVE::consistent( std::uint64_t x ) const
{
 if( ( f_size + f_deleted > f_max ) || ( f_max != bound( f_cap ) ) )
  return( false );
 // the place i reached by the inspection of its key: the bit of the key
 // set in each group before it
 auto reached = [ & ]( std::size_t i ) {
  const std::uint64_t y = mix( slot( i )->kv.first );
  if( ctrl( i ) != std::uint8_t( tag( y ) ) )
   return( false );
  std::size_t g = home( y );
  for( std::size_t r = 1 ; r <= f_mask + 1 ; ++r ) {
   if( g == i / GROUP )
    return( true );
   if( ! ( f_ctrl[ g ].c[ OVER ] & bit( y ) ) )
    return( false );
   g = ( g + r ) & f_mask;
   }
  return( false );
  };
 if( f_cap > 1024 ) {
  std::size_t g = home( x );
  for( std::size_t r = 1 ; r <= f_mask + 1 ; ++r ) {
   for( Mask m = fulls( f_ctrl[ g ] ) ; m ; m &= m - 1 )
    if( ! reached( g * GROUP + lowest( m ) ) )
     return( false );
   if( ! ( f_ctrl[ g ].c[ OVER ] & bit( x ) ) )
    break;
   g = ( g + r ) & f_mask;
   }
  return( true );
  }
 std::size_t full = 0;
 bool ok = true;
 each( [ & ]( std::size_t i ) {
  ++full;
  ok = ok && reached( i );
  } );
 return( ok && ( full == f_size ) );
 }

#if ADS_FLATHASH_BOOST

/*--------------------------------------------------------------------------*/
/*------------------------- THE PAIRS OF BOOST -----------------------------*/
/*--------------------------------------------------------------------------*/

template< class K , class V , class H , class Eq , class A >
ADS_FLAT_BOOSTED::FlatHashTable( std::size_t n , H h , Eq eq )
    : f_map( 0 , std::move( h ) , std::move( eq ) )
{
 if( n > 0 )
  f_map.reserve( n );
 }

template< class K , class V , class H , class Eq , class A >
ADS_FLAT_BOOSTED::FlatHashTable( std::size_t n , H h , Eq eq ,
				 const A & alloc )
    : f_map( 0 , std::move( h ) , std::move( eq ) ,
	     typename Map::allocator_type( alloc ) )
{
 if( n > 0 )
  f_map.reserve( n );
 }

template< class K , class V , class H , class Eq , class A >
ADS_FLAT_BOOSTED::FlatHashTable( const FlatHashTable & o )
    : Holder() ,
      f_map( o.f_map.bucket_count() , o.f_map.hash_function() ,
	     o.f_map.key_eq() ,
	     detail::copyAlloc( o.f_map.get_allocator() ) )
{
 f_map.insert( o.f_map.begin() , o.f_map.end() );  // the same places
 }

template< class K , class V , class H , class Eq , class A >
ADS_FLAT_BOOSTED::FlatHashTable( const FlatHashTable & o , const A & alloc )
    : f_map( o.f_map.bucket_count() , o.f_map.hash_function() ,
	     o.f_map.key_eq() ,
	     typename Map::allocator_type( alloc ) )
{
 f_map.insert( o.f_map.begin() , o.f_map.end() );  // the same places
 }

template< class K , class V , class H , class Eq , class A >
ADS_FLAT_BOOSTED::FlatHashTable( FlatHashTable && o ) noexcept
    : f_map( std::move( o.f_map ) )
{
 o.f_map.clear();
 }

template< class K , class V , class H , class Eq , class A >
ADS_FLAT_BOOSTED::FlatHashTable( FlatHashTable && o , const A & alloc )
    : f_map( std::move( o.f_map ) , typename Map::allocator_type( alloc ) )
{
 o.f_map.clear();
 }

template< class K , class V , class H , class Eq , class A >
ADS_FLAT_BOOSTED & ADS_FLAT_BOOSTED::operator=( FlatHashTable o ) noexcept
 requires detail::alwaysEqualAlloc< A >
{
 swap( o );
 return( *this );
 }

template< class K , class V , class H , class Eq , class A >
ADS_FLAT_BOOSTED & ADS_FLAT_BOOSTED::operator=( const FlatHashTable & o )
 requires( ! detail::alwaysEqualAlloc< A > )
{
 f_map = o.f_map;
 return( *this );
 }

template< class K , class V , class H , class Eq , class A >
ADS_FLAT_BOOSTED & ADS_FLAT_BOOSTED::operator=( FlatHashTable && o )
 requires( ! detail::alwaysEqualAlloc< A > )
{
 if( this != &o ) {
  f_map = std::move( o.f_map );
  o.f_map.clear();
  }
 return( *this );
 }

template< class K , class V , class H , class Eq , class A >
ADS_FLAT_BOOSTED::~FlatHashTable()
{ }

template< class K , class V , class H , class Eq , class A >
void ADS_FLAT_BOOSTED::swap( FlatHashTable & o ) noexcept(
  detail::swapNoexcept< A > )
{
 f_map.swap( o.f_map );
 }

template< class K , class V , class H , class Eq , class A >
auto ADS_FLAT_BOOSTED::get_allocator( void ) const -> allocator_type
{
 return( allocator_type( f_map.get_allocator() ) );
 }

template< class K , class V , class H , class Eq , class A >
std::optional< V > ADS_FLAT_BOOSTED::lookup( const K & k ) const
{
 const auto it = f_map.find( k );
 if( it == f_map.end() )
  return( std::nullopt );
 return( it->second );
 }

template< class K , class V , class H , class Eq , class A >
const V * ADS_FLAT_BOOSTED::find( const K & k ) const
{
 const auto it = f_map.find( k );
 return( it == f_map.end() ? nullptr : &it->second );
 }

template< class K , class V , class H , class Eq , class A >
V * ADS_FLAT_BOOSTED::find( const K & k )
{
 const auto it = f_map.find( k );
 return( it == f_map.end() ? nullptr : &it->second );
 }

template< class K , class V , class H , class Eq , class A >
bool ADS_FLAT_BOOSTED::insert( const K & k , const V & v )
{
 const bool fresh = f_map.insert_or_assign( k , v ).second;
 ADS_POST( f_map.contains( k ) );
 ADS_INVARIANT( f_map.size() <= f_map.bucket_count() );
 return( fresh );
 }

template< class K , class V , class H , class Eq , class A >
bool ADS_FLAT_BOOSTED::insert( K && k , V && v )
{
 const auto [ it , fresh ] =
   f_map.insert_or_assign( std::move( k ) , std::move( v ) );
 ADS_POST( f_map.contains( it->first ) );
 ADS_INVARIANT( f_map.size() <= f_map.bucket_count() );
 return( fresh );
 }

template< class K , class V , class H , class Eq , class A >
template< class... Args >
auto ADS_FLAT_BOOSTED::try_emplace( const K & k , Args &&... a )
  -> std::pair< V * , bool >
{
 const auto [ it , fresh ] =
   f_map.try_emplace( k , std::forward< Args >( a )... );
 ADS_POST( f_map.contains( k ) );
 return( std::pair( &it->second , fresh ) );
 }

template< class K , class V , class H , class Eq , class A >
template< class... Args >
auto ADS_FLAT_BOOSTED::try_emplace( K && k , Args &&... a )
  -> std::pair< V * , bool >
{
 const auto [ it , fresh ] =
   f_map.try_emplace( std::move( k ) , std::forward< Args >( a )... );
 ADS_POST( f_map.contains( it->first ) );
 return( std::pair( &it->second , fresh ) );
 }

template< class K , class V , class H , class Eq , class A >
bool ADS_FLAT_BOOSTED::remove( const K & k )
{
 const detail::Kept k0( k );  // k may be the key removed
 const bool was = f_map.erase( k ) > 0;
 ADS_POST( ! f_map.contains( *k0 ) );
 return( was );
 }

template< class K , class V , class H , class Eq , class A >
bool ADS_FLAT_BOOSTED::contains( const K & k ) const
{
 return( f_map.contains( k ) );
 }

template< class K , class V , class H , class Eq , class A >
std::size_t ADS_FLAT_BOOSTED::size( void ) const
{
 return( f_map.size() );
 }

template< class K , class V , class H , class Eq , class A >
bool ADS_FLAT_BOOSTED::empty( void ) const
{
 return( f_map.empty() );
 }

template< class K , class V , class H , class Eq , class A >
std::size_t ADS_FLAT_BOOSTED::capacity( void ) const
{
 return( f_map.bucket_count() );
 }

template< class K , class V , class H , class Eq , class A >
double ADS_FLAT_BOOSTED::load( void ) const
{
 const std::size_t c = f_map.bucket_count();
 return( c ? double( f_map.size() ) / c : 0.0 );
 }

template< class K , class V , class H , class Eq , class A >
std::size_t ADS_FLAT_BOOSTED::fullLoad( void ) const
{
 const std::size_t c = f_map.bucket_count();
 return( c <= 29 ? c : std::size_t( 0.875f * float( c ) ) );
 }

template< class K , class V , class H , class Eq , class A >
std::size_t ADS_FLAT_BOOSTED::deleted( void ) const
{
 const std::size_t f = fullLoad() , m = f_map.max_load();
 return( f > m ? f - m : 0 );
 }

template< class K , class V , class H , class Eq , class A >
std::size_t ADS_FLAT_BOOSTED::max_size( void ) const
{
 return( f_map.max_size() );
 }

template< class K , class V , class H , class Eq , class A >
void ADS_FLAT_BOOSTED::reserve( std::size_t n )
{
 if( n > f_map.max_size() )
  throw( std::length_error( "FlatHashTable::reserve: more pairs than "
			    "max_size()" ) );
 if( n > f_map.max_load() )  // never a shrink
  f_map.reserve( n );
 }

template< class K , class V , class H , class Eq , class A >
void ADS_FLAT_BOOSTED::clear( void )
{
 f_map.clear();
 }

template< class K , class V , class H , class Eq , class A >
template< class F >
void ADS_FLAT_BOOSTED::forEach( F && f ) const
{
 for( const auto & kv : f_map )
  f( kv.first , kv.second );
 }

template< class K , class V , class H , class Eq , class A >
template< class F >
void ADS_FLAT_BOOSTED::forEach( F && f )
{
 for( auto & kv : f_map )
  f( std::as_const( kv.first ) , kv.second );
 }

template< class K , class V , class H , class Eq , class A >
typename ADS_FLAT_BOOSTED::const_iterator
ADS_FLAT_BOOSTED::begin( void ) const
{
 return( const_iterator( f_map.cbegin() ) );
 }

template< class K , class V , class H , class Eq , class A >
typename ADS_FLAT_BOOSTED::const_iterator ADS_FLAT_BOOSTED::end( void ) const
{
 return( const_iterator( f_map.cend() ) );
 }

template< class K , class V , class H , class Eq , class A >
typename ADS_FLAT_BOOSTED::const_iterator
ADS_FLAT_BOOSTED::erase( const_iterator it )
{
 ADS_PRE( it.f_i != f_map.cend() );
 const const_iterator next = std::next( it );  // Boost moves no other pair
 f_map.erase( it.f_i );
 return( next );
 }

#endif

#undef ADS_FLAT_NATIVE
#undef ADS_FLAT_BOOSTED

/*--------------------------------------------------------------------------*/
/*------------------------------ THE REMOVALS ------------------------------*/
/*--------------------------------------------------------------------------*/

template< class K , class V , class H , class Eq , class A , class Policy ,
	  class Pred >
typename FlatHashTable< K , V , H , Eq , A , Policy >::size_type
erase_if( FlatHashTable< K , V , H , Eq , A , Policy > & t , Pred p )
{
 // erase( it ) keeps the other iterators valid and gives the next one
 const std::size_t n = t.size();
 for( auto it = t.begin() ; it != t.end() ; )
  if( p( *it ) )
   it = t.erase( it );
  else
   ++it;
 return( n - t.size() );
 }

/*--------------------------------------------------------------------------*/

}  // end( namespace ADS )

/*--------------------------------------------------------------------------*/
/*----------------------- End File FlatHashTable.tpp -----------------------*/
/*--------------------------------------------------------------------------*/
