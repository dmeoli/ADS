/*--------------------------------------------------------------------------*/
/*--------------------------- File EliasFano.tpp ---------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * The functions of EliasFano.h, with their contracts.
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

/// \cond
namespace detail
{

/// the items of 64 bits
template<>
struct EfItem< std::uint64_t >
{
 /// \f$ \lceil \log_2( u / n ) \rceil \f$, 0 if \f$ u \le n \f$
 static int ell( std::size_t n , std::uint64_t u ) {
  const std::uint64_t c = u / n + ( u % n ? 1 : 0 );
  return( c <= 1 ? 0 : lambda( c - 1 ) + 1 );
  }
 /// \f$ \lfloor x / 2^\ell \rfloor \f$
 static std::uint64_t high( std::uint64_t x , int l ) {
  return( l >= 64 ? 0 : x >> l );
  }
 /// \f$ x \bmod 2^\ell \f$
 static std::uint64_t low( std::uint64_t x , int l ) {
  return( x & lowMask( l ) );
  }
 /// \f$ h 2^\ell + y \f$
 static std::uint64_t join( std::uint64_t h , std::uint64_t y , int l ) {
  return( l >= 64 ? y : ( h << l ) | y );
  }
 /// the low bits \f$ y \f$ appended to \f$ L \f$
 static void append( BitVector & L , std::uint64_t y , int l ) {
  L.append( y , l );
  }
 /// the low bits of the field from the place \f$ p \f$ of \f$ L \f$, by
 /// one load of 8 bytes up to 57 bits
 static std::uint64_t get( const BitVector & L , std::size_t p , int l ) {
  return( l <= 57 ? L.getUnaligned( p , l ) : L.get( p , l ) );
  }
 /// the low bits \f$ y \f$ written from the place \f$ p \f$ of the words
 /// \f$ W \f$, all 0 there
 static void put( Word * W , std::size_t p , std::uint64_t y , int l ) {
  putBits( W , p , y , l );
  }
 /// the bits of \f$ y \f$, \f$ \mathit{len} \le 64 \f$ of them, ORed into
 /// the words \f$ W \f$ from the place \f$ p \f$
 static void putBits( Word * W , std::size_t p , std::uint64_t y , int len ) {
  if( len == 0 )
   return;
  const std::size_t w = p / 64;
  const int o = int( p % 64 );
  W[ w ] |= y << o;
  if( o + len > 64 )
   W[ w + 1 ] |= y >> ( 64 - o );
  }
 };

/// the items of 128 bits
template<>
struct EfItem< Word128 >
{
 /// \f$ \lceil \log_2( u / n ) \rceil \f$, 0 if \f$ u \le n \f$: the
 /// quotient \f$ c = \lceil u / n \rceil \f$ by two divisions of two
 /// words by one [see `Wide.h`], and the bits of \f$ c - 1 \f$
 static int ell( std::size_t n , Word128 u ) {
  const std::uint64_t d = n;
  const std::uint64_t qh = u.hi / d;
  std::uint64_t r = 0;
  const std::uint64_t ql = wideDivide( u.hi % d , u.lo , d , r );
  const Word128 c = Word128( qh , ql ) + Word128( r ? 1 : 0 );
  return( c <= Word128( 1 ) ? 0 : bitWidth( c - Word128( 1 ) ) );
  }
 /// \f$ \lfloor x / 2^\ell \rfloor \f$, below \f$ n \f$ for an item
 static std::uint64_t high( Word128 x , int l ) {
  return( l >= 128 ? 0 : std::uint64_t( x >> l ) );
  }
 /// \f$ x \bmod 2^\ell \f$
 static Word128 low( Word128 x , int l ) {
  if( l >= 128 )
   return( x );
  if( l >= 64 )
   return( Word128( x.hi & lowMask( l - 64 ) , x.lo ) );
  return( Word128( 0 , x.lo & lowMask( l ) ) );
  }
 /// \f$ h 2^\ell + y \f$
 static Word128 join( std::uint64_t h , Word128 y , int l ) {
  return( l >= 128 ? y : ( Word128( h ) << l ) | y );
  }
 /// the low bits \f$ y \f$ appended to \f$ L \f$, in two fields past 64
 static void append( BitVector & L , Word128 y , int l ) {
  if( l <= 64 )
   L.append( y.lo , l );
  else {
   L.append( y.lo , 64 );
   L.append( y.hi , l - 64 );
   }
  }
 /// the low bits of the field from the place \f$ p \f$ of \f$ L \f$
 static Word128 get( const BitVector & L , std::size_t p , int l ) {
  if( l <= 64 )
   return( Word128( L.get( p , l ) ) );
  return( Word128( L.get( p + 64 , l - 64 ) , L.get( p , 64 ) ) );
  }
 /// the low bits \f$ y \f$ written from the place \f$ p \f$ of the words
 /// \f$ W \f$, all 0 there
 static void put( Word * W , std::size_t p , Word128 y , int l ) {
  if( l <= 64 )
   EfItem< std::uint64_t >::putBits( W , p , y.lo , l );
  else {
   EfItem< std::uint64_t >::putBits( W , p , y.lo , 64 );
   EfItem< std::uint64_t >::putBits( W , p + 64 , y.hi , l - 64 );
   }
  }
 };

}  // end( namespace detail )
/// \endcond

template< bool Lazy , class U , class H >
inline BasicEliasFano< Lazy , U , H >::BasicEliasFano(
  const std::vector< U > & x )
    : BasicEliasFano( std::span< const U >( x ) )
{ }

template< bool Lazy , class U , class H >
inline BasicEliasFano< Lazy , U , H >::BasicEliasFano(
  const std::vector< U > & x , U u )
    : BasicEliasFano( std::span< const U >( x ) , u )
{ }

template< bool Lazy , class U , class H >
inline BasicEliasFano< Lazy , U , H >::BasicEliasFano( std::span< const U > x )
    : BasicEliasFano( x , x.empty() ? U( 0 ) : x.back() + U( 1 ) )
{ }

template< bool Lazy , class U , class H >
inline BitVector BasicEliasFano< Lazy , U , H >::shape( std::size_t n , U u )
{
 // a universe of 0 holds no item: that of a sequence ending at the largest
 // value of U, x_{n-1} + 1 wrapped, rejected before the bits of H are
 // counted from it
 ADS_REQUIRE_INPUT( ( n == 0 ) || ( u > U( 0 ) ) ,
		    "an item at the largest value of the universe type" );
 f_n = n;
 f_u = u;
 f_l = n > 0 ? Item::ell( n , u ) : 0;  // ell = ceil( log2( u / n ) )
 return(
   BitVector( n == 0 ? 0 : n + std::size_t( bucket( u - U( 1 ) ) ) + 1 ) );
 }

template< bool Lazy , class U , class H >
inline BasicEliasFano< Lazy , U , H >::BasicEliasFano( std::span< const U > x ,
						     U u )
    : BasicEliasFano( x.begin() , x.end() , u )
{ }

template< bool Lazy , class U , class H >
template< std::forward_iterator I , std::sentinel_for< I > S >
 requires std::convertible_to< std::iter_reference_t< I > , U >
inline BasicEliasFano< Lazy , U , H >::BasicEliasFano( I first , S last , U u )
{
 ADS_AUDIT( std::ranges::is_sorted( first , last ) );
 BitVector Hb =
   shape( std::size_t( std::ranges::distance( first , last ) ) , u );
 // L in a local, which the writes of the loop cannot alias, so that its
 // fields stay in registers when the constructor is not inlined
 BitVector L;
 L.reserve( f_n * std::size_t( f_l ) );
 const int l = f_l;
 std::size_t i = 0;
 for( I it = first ; it != last ; ++it , ++i ) {
  const U y = *it;
  ADS_REQUIRE_INPUT( y < u , "an item not below the universe" );
  Item::append( L , Item::low( y , l ) , l );
  Hb.set( std::size_t( Item::high( y , l ) ) + i );
  }
 f_low = std::move( L );
 f_high = H( std::move( Hb ) );
 ADS_AUDIT(
   std::ranges::equal( decode() , std::ranges::subrange( first , last ) ) );
 }

template< bool Lazy , class U , class H >
template< Executor E >
inline BasicEliasFano< Lazy , U , H >::BasicEliasFano( E & ex ,
						     std::span< const U > x )
    : BasicEliasFano( ex , x , x.empty() ? U( 0 ) : x.back() + U( 1 ) )
{ }

template< bool Lazy , class U , class H >
template< Executor E >
BasicEliasFano< Lazy , U , H >::BasicEliasFano( E & ex ,
						std::span< const U > x ,
					      U u )
{
 ADS_AUDIT( std::is_sorted( x.begin() , x.end() ) );
 const std::size_t hn = shape( x.size() , u ).size();
 const int l = f_l;
 const std::size_t n = f_n;
 // the words of H and of L, written in place; a chunk of C items fills
 // C l bits of L, whole words since C is a multiple of 64
 std::vector< Word > HW( hn / 64 + 2 , 0 );
 std::vector< Word > LW( n * std::size_t( l ) / 64 + 2 , 0 );
 constexpr std::size_t C = std::size_t( 1 ) << 14;
 const std::size_t chunks = ( n + C - 1 ) / C;
 // the first and the last word of H of each chunk, and their bits
 struct Edge
 {
  std::size_t fw = 0 , lw = 0;
  Word fm = 0 , lm = 0;
  };
 std::vector< Edge > edge( chunks );
 parallelFor(
   ex , 0 , chunks ,
   [ & ]( std::size_t c ) {
    const std::size_t a = c * C , b = std::min( n , a + C );
    ADS_REQUIRE_INPUT( ( x[ a ] < u ) && ( x[ b - 1 ] < u ) ,
		       "an item not below the universe" );
    Edge & g = edge[ c ];
    g.fw = ( std::size_t( Item::high( x[ a ] , l ) ) + a ) / 64;
    g.lw = ( std::size_t( Item::high( x[ b - 1 ] , l ) ) + b - 1 ) / 64;
    for( std::size_t i = a ; i < b ; ++i ) {
     ADS_REQUIRE_INPUT( x[ i ] < u , "an item not below the universe" );
     Item::put( LW.data() , i * std::size_t( l ) , Item::low( x[ i ] , l ) ,
		l );
     const std::size_t q = std::size_t( Item::high( x[ i ] , l ) ) + i;
     const Word bit = Word( 1 ) << ( q % 64 );
     if( q / 64 == g.fw )
      g.fm |= bit;
     else if( q / 64 == g.lw )
      g.lm |= bit;
     else
      HW[ q / 64 ] |= bit;
     }
    } ,
   1 );
 for( const Edge & g : edge ) {  // the words that two chunks may share
  HW[ g.fw ] |= g.fm;
  HW[ g.lw ] |= g.lm;
  }
 f_low = BitVector( std::span< const Word >( LW ) , n * std::size_t( l ) );
 f_high = H( ex , BitVector( std::span< const Word >( HW ) , hn ) );
 ADS_AUDIT( std::ranges::equal( decode() , x ) );
 }

template< bool Lazy , class U , class H >
inline std::uint64_t BasicEliasFano< Lazy , U , H >::bucket( U x ) const
{
 return( Item::high( x , f_l ) );
 }

template< bool Lazy , class U , class H >
inline U BasicEliasFano< Lazy , U , H >::lowOf( std::size_t i ) const
{
 return( Item::get( f_low , i * std::size_t( f_l ) , f_l ) );
 }

template< bool Lazy , class U , class H >
inline std::size_t BasicEliasFano< Lazy , U , H >::size( void ) const
{
 return( f_n );
 }

template< bool Lazy , class U , class H >
inline bool BasicEliasFano< Lazy , U , H >::empty( void ) const
{
 return( f_n == 0 );
 }

template< bool Lazy , class U , class H >
inline U BasicEliasFano< Lazy , U , H >::universe( void ) const
{
 return( f_u );
 }

template< bool Lazy , class U , class H >
inline U BasicEliasFano< Lazy , U , H >::access( std::size_t i ) const
{
 ADS_PRE( i < f_n );
 const std::uint64_t h = f_high.select1( i + 1 ) - i;
 return( Item::join( h , lowOf( i ) , f_l ) );
 }

template< bool Lazy , class U , class H >
inline U BasicEliasFano< Lazy , U , H >::operator[]( std::size_t i ) const
{
 return( access( i ) );
 }

template< bool Lazy , class U , class H >
template< bool Place >
inline auto BasicEliasFano< Lazy , U , H >::inBucket( std::size_t i ,
						    std::size_t q ,
						    std::uint64_t h ,
						    U xl ) const -> Found
{
 // the items of the bucket share the high bits of x: their low bits
 // decide, and the first item of a later bucket is above x; the items of
 // the bucket are the 1s of H from q, counted by the trailing 1s of the
 // word, or by the 0 that closes the bucket if they reach its end
 const Word * const W = f_high.bits().words().data();
 const int o = int( q % 64 );
 std::size_t c = std::size_t( std::countr_one( W[ q / 64 ] >> o ) );
 if( c == std::size_t( 64 - o ) )
  c = f_high.select0( std::size_t( h ) + 1 ) - q;
 std::size_t t = 0;
 if( c <= 8 )  // a few items one by one
  for( ; ( t < c ) && ( lowOf( i + t ) < xl ) ; ++t )
   ;
 else {  // a long bucket: a binary search on the low bits, sorted in it
  std::size_t b = c;
  while( t < b ) {
   const std::size_t mid = t + ( b - t ) / 2;
   if( lowOf( i + mid ) < xl )
    t = mid + 1;
   else
    b = mid;
   }
  }
 Found f{ i + t , q + t };
 if( Place && ( t == c ) && ( f.i < f_n ) ) {
  // past the bucket: the next 1 of H after the 0 that closes it
  std::size_t w = ( f.q + 1 ) / 64;
  Word x = W[ w ] & ( ~Word( 0 ) << ( ( f.q + 1 ) % 64 ) );
  while( x == 0 )
   x = W[ ++w ];
  f.q = 64 * w + std::size_t( std::countr_zero( x ) );
  }
 return( f );
 }

template< bool Lazy , class U , class H >
template< bool Place >
inline auto BasicEliasFano< Lazy , U , H >::geq( U x ) const -> Found
{
 if( ( f_n == 0 ) || ! ( x < f_u ) )
  return( Found{ f_n , 0 } );
 const std::uint64_t h = bucket( x );
 // the first item of the bucket of x and the place of its 1 in H
 const std::size_t q = h == 0 ? 0 : f_high.select0( std::size_t( h ) ) + 1;
 return(
   inBucket< Place >( q - std::size_t( h ) , q , h , Item::low( x , f_l ) ) );
 }

template< bool Lazy , class U , class H >
inline std::size_t BasicEliasFano< Lazy , U , H >::nextGEQ( U x ) const
{
 const std::size_t p = geq< false >( x ).i;
 ADS_POST( ( p == f_n ) || ! ( access( p ) < x ) );
 ADS_POST( ( p == 0 ) || ( access( p - 1 ) < x ) );
 return( p );
 }

template< bool Lazy , class U , class H >
inline bool BasicEliasFano< Lazy , U , H >::contains( U x ) const
{
 const Cursor c = cursorGEQ( x );  // the place and the item by one search
 return( c.valid() && ( c.value() == x ) );
 }

template< bool Lazy , class U , class H >
inline int BasicEliasFano< Lazy , U , H >::lowWidth( void ) const
{
 return( f_l );
 }

template< bool Lazy , class U , class H >
inline const BitVector & BasicEliasFano< Lazy , U , H >::low( void ) const
{
 return( f_low );
 }

template< bool Lazy , class U , class H >
inline const H & BasicEliasFano< Lazy , U , H >::high( void ) const
{
 return( f_high );
 }

template< bool Lazy , class U , class H >
inline std::size_t BasicEliasFano< Lazy , U , H >::codeBits( void ) const
{
 return( f_low.size() + f_high.size() );
 }

template< bool Lazy , class U , class H >
inline std::size_t BasicEliasFano< Lazy , U , H >::sizeInBits( void ) const
{
 return( codeBits() + f_high.directoryBits() );
 }

template< bool Lazy , class U , class H >
inline std::vector< U > BasicEliasFano< Lazy , U , H >::decode( void ) const
{
 std::vector< U > x;
 x.reserve( f_n );
 for( Cursor c = cursor() ; c.valid() ; c.next() )
  x.push_back( c.value() );
 return( x );
 }

/*------------------------------- THE CURSOR -------------------------------*/

template< bool Lazy , class U , class H >
inline auto BasicEliasFano< Lazy , U , H >::cursor( std::size_t i ) const
  -> Cursor
{
 ADS_PRE( i <= f_n );
 return( Cursor( this , i ) );
 }

template< bool Lazy , class U , class H >
inline auto BasicEliasFano< Lazy , U , H >::cursorGEQ( U x ) const -> Cursor
{
 const Found f = geq< true >( x );
 const Cursor c = f.i < f_n ? Cursor( this , f.i , f.q ) : Cursor( this ,
								   f_n );
 ADS_POST( ! c.valid() || ! ( c.value() < x ) );
 ADS_POST( ( c.index() == 0 ) || ( access( c.index() - 1 ) < x ) );
 return( c );
 }

template< bool Lazy , class U , class H >
inline BasicEliasFano< Lazy , U ,
		       H >::Cursor::Cursor( const BasicEliasFano * e ,
						     std::size_t i )
    : f_e( e ) , f_i( i )
{
 if( f_i < f_e->f_n )
  place( f_i , f_e->f_high.select1( f_i + 1 ) );
 }

template< bool Lazy , class U , class H >
inline BasicEliasFano< Lazy , U ,
		       H >::Cursor::Cursor( const BasicEliasFano * e ,
						     std::size_t i ,
						     std::size_t q )
    : f_e( e )
{
 place( i , q );
 }

template< bool Lazy , class U , class H >
inline void BasicEliasFano< Lazy , U , H >::Cursor::place( std::size_t i ,
							 std::size_t q )
{
 f_i = i;
 f_w = q / 64;
 // the bits of the word after q: 0 if q is its last one
 f_b =
   f_e->f_high.bits().words()[ f_w ] & ~( ( Word( 2 ) << ( q % 64 ) ) - 1 );
 f_x = Item::join( q - i , f_e->lowOf( i ) , f_e->f_l );
 }

template< bool Lazy , class U , class H >
inline void BasicEliasFano< Lazy , U , H >::Cursor::next( void )
{
 ADS_PRE( valid() );
 if( ++f_i == f_e->f_n )
  return;
 const auto & W = f_e->f_high.bits().words();
 while( f_b == 0 )  // the next 1 of H, which exists
  f_b = W[ ++f_w ];
 const std::size_t pos = 64 * f_w + std::size_t( std::countr_zero( f_b ) );
 f_b &= f_b - 1;
 f_x = Item::join( pos - f_i , f_e->lowOf( f_i ) , f_e->f_l );
 }

template< bool Lazy , class U , class H >
inline void BasicEliasFano< Lazy , U , H >::Cursor::advance_to( U x )
{
 const BasicEliasFano & e = *f_e;
 if( ( f_i >= e.f_n ) || ! ( f_x < x ) )
  return;
 if( ! ( x < e.f_u ) ) {
  f_i = e.f_n;
  return;
  }
 const std::uint64_t h = e.bucket( x ) , hc = e.bucket( f_x );
 const std::size_t c = std::size_t( hc ) + f_i;  // the current 1 of H
 std::size_t q = c + 1;  // the first 1 of the bucket of x, or its 0
 if( h != hc ) {
  // the ( h - hc )-th 0 after c closes the bucket before that of x: in
  // the word of c or in the next one, else by a select
  const Word * const W = e.f_high.bits().words().data();
  std::size_t d = std::size_t( h - hc ) , w = c / 64;
  Word z = ~W[ w ] & ( ~Word( 0 ) << ( c % 64 ) );
  std::size_t k = std::size_t( std::popcount( z ) );
  if( k < d ) {
   d -= k;
   z = ~W[ ++w ];
   k = std::size_t( std::popcount( z ) );
   }
  q = k >= d ? 64 * w + std::size_t( selectInWord( z , int( d - 1 ) ) ) + 1
	     : e.f_high.select0( std::size_t( h ) ) + 1;
  }
 const Found f = e.template inBucket< true >( q - std::size_t( h ) , q , h ,
					      Item::low( x , e.f_l ) );
 if( f.i < e.f_n )
  place( f.i , f.q );
 else
  f_i = e.f_n;
 ADS_POST( ! valid() || ! ( f_x < x ) );
 }

/*------------------------------- THE BUILDER ------------------------------*/

template< bool Lazy , class U , class H >
inline BasicEliasFano< Lazy , U , H >::Builder::Builder( std::size_t n , U u )
{
 BasicEliasFano e;  // n , u and ell , as for the constructors
 f_H = e.shape( n , u );
 f_n = n;
 f_u = u;
 f_l = e.f_l;
 f_L.reserve( n * std::size_t( f_l ) );
 }

template< bool Lazy , class U , class H >
inline void BasicEliasFano< Lazy , U , H >::Builder::push( U x )
{
 ADS_PRE( f_i < f_n );
 ADS_PRE( ( f_i == 0 ) || ! ( x < f_last ) );
 ADS_REQUIRE_INPUT( x < f_u , "an item not below the universe" );
 Item::append( f_L , Item::low( x , f_l ) , f_l );
 f_H.set( std::size_t( Item::high( x , f_l ) ) + f_i );
 f_last = x;
 ++f_i;
 }

template< bool Lazy , class U , class H >
inline BasicEliasFano< Lazy , U , H >
BasicEliasFano< Lazy , U , H >::Builder::finish( void ) &&
{
 ADS_PRE( f_i == f_n );
 BasicEliasFano e;
 ( void )e.shape( f_n , f_u );
 e.f_low = std::move( f_L );
 e.f_high = H( std::move( f_H ) );
 f_n = f_i = 0;
 f_L = BitVector();
 f_H = BitVector();
 return( e );
 }

/*--------------------------------------------------------------------------*/

template< bool Lazy , class U , class H >
template< class A >
 requires std::same_as< U , std::uint64_t >
inline void BasicEliasFano< Lazy , U , H >::persist( A & a )
{
 a( f_n , f_u , f_l , f_low , f_high );
 // the width of the constructor, l low bits for each item, and a 1 of H
 // for each item and a 0 for each bucket of the universe, with the selects
 // of both, which access() and nextGEQ() read
 a.require( ( f_n == 0 ) ? ( f_l == 0 )
			 : ( f_u > 0 ) && ( f_l == Item::ell( f_n , f_u ) ) ,
	    "the sizes of an EliasFano" );
 a.requireSize( f_low.size() , persistCount( f_n , std::uint64_t( f_l ) ) ,
		"the sizes of an EliasFano" );
 const auto hb =
   f_n == 0 ? persistCount( 0 ) : persistCount( bucket( f_u - 1 ) , 1 , 1 ,
						1 );
 a.requireSize( f_high.size() , hb ? persistCount( f_n , 1 , 1 , *hb ) : hb ,
		"the sizes of an EliasFano" );
 a.require( ( f_high.ones() == f_n ) && f_high.selects( false ) &&
	      f_high.selects( true ) ,
	    "the sizes of an EliasFano" );
 }

template< bool Lazy , class U , class H >
inline bool BasicEliasFano< Lazy , U , H >::persistAudit( void ) const
{
 if( ! ( ADS::persistAudit( f_low ) && ADS::persistAudit( f_high ) ) )
  return( false );
 // the items by the cursor, not decreasing and below the universe
 U p{};
 for( Cursor c = cursor() ; c.valid() ; c.next() ) {
  if( ( c.value() < p ) || ! ( c.value() < f_u ) )
   return( false );
  p = c.value();
  }
 return( true );
 }

/*--------------------------------------------------------------------------*/

}  // end( namespace ADS )

/*--------------------------------------------------------------------------*/
/*------------------------- End File EliasFano.tpp -------------------------*/
/*--------------------------------------------------------------------------*/
