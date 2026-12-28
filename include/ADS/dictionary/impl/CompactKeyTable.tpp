/*--------------------------------------------------------------------------*/
/*------------------------ File CompactKeyTable.tpp ------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * The operations of CompactKeyTable [see CompactKeyTable.h], with their
 * contracts.
 *
 * \author Donato Meoli \n
 *         Dipartimento di Informatica \n
 *         Università di Pisa \n
 *
 * \copyright &copy; by Donato Meoli
 */
/*--------------------------------------------------------------------------*/
/*----------------------------- IMPLEMENTATION -----------------------------*/
/*--------------------------------------------------------------------------*/

namespace ADS
{

namespace detail
{

/// the low \f$ n \f$ bits, \f$ 0 \le n \le 64 \f$
[[nodiscard]] constexpr std::uint64_t lowBits( unsigned n )
{
 return( n == 0 ? 0 : ~std::uint64_t( 0 ) >> ( 64 - n ) );
 }

/// the field \f$ i \f$ of \f$ w \f$ bits of the words \f$ W \f$, which
/// have a word more past the last field
[[nodiscard]] inline std::uint64_t readField( const std::uint64_t * W ,
					      std::size_t i , unsigned w )
{
 const std::size_t p = i * w , k = p / 64;
 const unsigned o = unsigned( p % 64 );
 std::uint64_t v = W[ k ] >> o;
 if( o + w > 64 )
  v |= W[ k + 1 ] << ( 64 - o );
 return( v & lowBits( w ) );
 }

/// \f$ v \f$, of \f$ w \f$ bits, the field \f$ i \f$ of the words \f$ W \f$
inline void writeField( std::uint64_t * W , std::size_t i , unsigned w ,
			std::uint64_t v )
{
 const std::size_t p = i * w , k = p / 64;
 const unsigned o = unsigned( p % 64 );
 const std::uint64_t m = lowBits( w );
 W[ k ] = ( W[ k ] & ~( m << o ) ) | ( v << o );
 if( o + w > 64 ) {
  const unsigned s = 64 - o;
  W[ k + 1 ] = ( W[ k + 1 ] & ~( m >> s ) ) | ( v >> s );
  }
 }

/// the bits of the bytes of \f$ x \f$ equal to \f$ t \f$, the bit
/// \f$ j \f$ for the byte \f$ j \f$ in the memory, by operations on the word
[[nodiscard]] inline unsigned matchBytes( std::uint64_t x , std::uint8_t t )
{
 constexpr std::uint64_t L = 0x7F7F7F7F7F7F7F7FU;
 const std::uint64_t y = x ^ ( std::uint64_t( t ) * 0x0101010101010101U );
 // 0x80 in each byte of y that is 0, exactly: no borrow crosses a byte
 const std::uint64_t z = ~( ( ( y & L ) + L ) | y | L );
 unsigned m = unsigned( ( ( z >> 7 ) * 0x0102040810204080U ) >> 56 );
 if constexpr( std::endian::native == std::endian::big ) {
  unsigned r = 0;  // the byte j of the memory is the byte 7 - j of x
  for( int j = 0 ; j < 8 ; ++j )
   r |= ( ( m >> j ) & 1 ) << ( 7 - j );
  m = r;
  }
 return( m );
 }

}  // end( namespace detail )

template< unsigned B , unsigned S , class A >
CompactKeyTable< B , S , A >::CompactKeyTable( std::size_t n ,
					       const A & alloc )
    : f_W( alloc ) , f_T( alloc ) , f_O( alloc )
{
 reset( blocksFor( n ) );
 }

template< unsigned B , unsigned S , class A >
std::uint64_t CompactKeyTable< B , S , A >::mix( std::uint64_t k )
{
 std::uint64_t x = k & kMask;
 x ^= x >> kShift;
 x = ( x * 0xBF58476D1CE4E5B9U ) & kMask;
 x ^= x >> kShift;
 x = ( x * 0x94D049BB133111EBU ) & kMask;
 return( x ^ ( x >> kShift ) );
 }

template< unsigned B , unsigned S , class A >
std::uint64_t CompactKeyTable< B , S , A >::unmix( std::uint64_t x )
{
 // each shift by ceil( B / 2 ) is its own inverse on B bits
 x ^= x >> kShift;
 x = ( x * inverse( 0x94D049BB133111EBU ) ) & kMask;
 x ^= x >> kShift;
 x = ( x * inverse( 0xBF58476D1CE4E5B9U ) ) & kMask;
 return( x ^ ( x >> kShift ) );
 }

template< unsigned B , unsigned S , class A >
std::uint64_t CompactKeyTable< B , S , A >::code( std::size_t i ) const
{
 const unsigned h = f_w - S;  // the bits of the code past the tag
 return( f_T[ i ] |
	  ( ( detail::readField( f_W.data() , i ,
				 f_w ) & detail::lowBits( h ) )
	    << 8 ) );
 }

template< unsigned B , unsigned S , class A >
void CompactKeyTable< B , S , A >::write( std::size_t i , std::uint64_t t ,
					std::uint64_t s )
{
 f_T[ i ] = std::uint8_t( t );
 std::uint64_t v = t >> 8;
 if constexpr( S > 0 )
  v |= s << ( f_w - S );
 detail::writeField( f_W.data() , i , f_w , v );
 }

template< unsigned B , unsigned S , class A >
auto CompactKeyTable< B , S , A >::look( std::size_t b ,
					 std::uint64_t t ) const
  -> Handle
{
 const std::uint8_t * const g = f_T.data() + b * WAYS;
 std::uint32_t u = 0;  // the places of the tag of t
 for( unsigned k = 0 ; k < WAYS / 8 ; ++k ) {
  std::uint64_t x;
  std::memcpy( &x , g + 8 * k , 8 );
  u |= std::uint32_t( detail::matchBytes( x , std::uint8_t( t ) ) )
       << ( 8 * k );
  }
 for( u &= f_O[ b ] ; u != 0 ; u &= u - 1 ) {
  const std::size_t i = b * WAYS + std::size_t( std::countr_zero( u ) );
  if( code( i ) == t )
   return( i );
  }
 return( npos );
 }

template< unsigned B , unsigned S , class A >
auto CompactKeyTable< B , S , A >::find( std::uint64_t k ) const -> Handle
{
 ADS_PRE( k <= kMask );
 const unsigned r = B - f_q;
 const std::uint64_t x = mix( k ) , rho = x & detail::lowBits( r );
 const std::size_t b = std::size_t( x >> r );
 const Handle h = look( b , rho );
 return( h != npos
	    ? h
	    : look( other( b , rho ) , rho | ( std::uint64_t( 1 ) << r ) ) );
 }

template< unsigned B , unsigned S , class A >
bool CompactKeyTable< B , S , A >::place( std::uint64_t x , std::uint64_t s ,
					Handle & h )
{
 const unsigned r = B - f_q;
 const std::uint64_t rho = x & detail::lowBits( r );
 const std::size_t b1 = std::size_t( x >> r ) , b2 = other( b1 , rho );
 // the block with more empty places, the first one on a tie
 const bool c = std::popcount( f_O[ b2 ] ) < std::popcount( f_O[ b1 ] );
 const std::size_t b = c ? b2 : b1;
 if( f_O[ b ] == ~std::uint32_t( 0 ) )  // both full
  return( false );
 const unsigned j = unsigned( std::countr_one( f_O[ b ] ) );
 f_O[ b ] |= std::uint32_t( 1 ) << j;
 h = b * WAYS + j;
 write( h , rho | ( std::uint64_t( c ) << r ) , s );
 return( true );
 }

template< unsigned B , unsigned S , class A >
auto CompactKeyTable< B , S , A >::insert( std::uint64_t k , std::uint64_t s )
  -> std::pair< Handle , bool >
{
 ADS_PRE( ( k <= kMask ) && ( ( s >> S ) == 0 ) );
 if( const Handle h = find( k ); h != npos )
  return( std::pair( h , false ) );
 const std::uint64_t x = mix( k );
 Handle h = npos;
 while( ! place( x , s , h ) ) {  // both blocks full: twice the blocks
  rebuild( f_q + 1 );
  ++f_growths;
  }
 ++f_size;
 ADS_POST( key( h ) == k );
 ADS_INVARIANT( reached( h ) );
 return( std::pair( h , true ) );
 }

template< unsigned B , unsigned S , class A >
std::uint64_t CompactKeyTable< B , S , A >::key( Handle h ) const
{
 ADS_PRE( ( h < capacity() ) && ( ( f_O[ h / WAYS ] >> ( h % WAYS ) ) & 1U ) );
 const unsigned r = B - f_q;
 const std::uint64_t v = code( h ) , rho = v & detail::lowBits( r );
 std::size_t b = h / WAYS;
 if( ( v >> r ) & 1 )  // in its second block
  b = other( b , rho );
 return( unmix( ( std::uint64_t( b ) << r ) | rho ) );
 }

template< unsigned B , unsigned S , class A >
std::uint64_t CompactKeyTable< B , S , A >::satellite( Handle h ) const
{
 ADS_PRE( ( h < capacity() ) && ( ( f_O[ h / WAYS ] >> ( h % WAYS ) ) & 1U ) );
 if constexpr( S == 0 )
  return( 0 );
 else
  return( detail::readField( f_W.data() , h , f_w ) >> ( f_w - S ) );
 }

template< unsigned B , unsigned S , class A >
void CompactKeyTable< B , S , A >::set_satellite( Handle h , std::uint64_t s )
{
 ADS_PRE( ( h < capacity() ) && ( ( f_O[ h / WAYS ] >> ( h % WAYS ) ) & 1U ) &&
	  ( ( s >> S ) == 0 ) );
 if constexpr( S > 0 )
  write( h , code( h ) , s );
 ADS_POST( satellite( h ) == s );
 }

template< unsigned B , unsigned S , class A >
void CompactKeyTable< B , S , A >::reserve( std::size_t n )
{
 const unsigned q = blocksFor( n );
 if( q > f_q )
  rebuild( q );
 }

template< unsigned B , unsigned S , class A >
void CompactKeyTable< B , S , A >::clear( void )
{
 std::fill( f_O.begin() , f_O.end() , std::uint32_t( 0 ) );
 f_size = 0;
 }

template< unsigned B , unsigned S , class A >
template< class F >
void CompactKeyTable< B , S , A >::forEach( F && f ) const
{
 for( std::size_t b = 0 ; b < f_O.size() ; ++b )
  for( std::uint32_t u = f_O[ b ] ; u != 0 ; u &= u - 1 ) {
   const Handle h = b * WAYS + std::size_t( std::countr_zero( u ) );
   f( key( h ) , satellite( h ) );
   }
 }

template< unsigned B , unsigned S , class A >
void CompactKeyTable< B , S , A >::reset( unsigned q )
{
 if( q + 6 > unsigned( std::numeric_limits< std::size_t >::digits ) )
  throw( std::length_error( "CompactKeyTable: too many blocks" ) );
 f_q = q;
 f_w = ( B - q + 1 > 8 ? B - q - 7 : 0 ) + S;  // the code past its tag
 const std::size_t n = WAYS << q;
 // a word more, which the read of the last place may touch
 f_W.assign( ( n / 64 ) * f_w + ( ( n % 64 ) * f_w + 63 ) / 64 + 1 , 0 );
 f_T.assign( n , std::uint8_t( 0 ) );
 f_O.assign( std::size_t( 1 ) << q , std::uint32_t( 0 ) );
 f_size = 0;
 }

template< unsigned B , unsigned S , class A >
void CompactKeyTable< B , S , A >::rebuild( unsigned q )
{
 const Words W( std::move( f_W ) );
 const Bytes G( std::move( f_T ) );
 const Uses O( std::move( f_O ) );
 const unsigned oq = f_q , ow = f_w , orr = B - oq , oh = ow - S;
 const std::size_t n = f_size;
 for( ; ; ++q ) {  // a key that finds both its blocks full: more of them
  reset( q );
  bool done = true;
  for( std::size_t b = 0 ; done && ( b < O.size() ) ; ++b )
   for( std::uint32_t u = O[ b ] ; u != 0 ; u &= u - 1 ) {
    const std::size_t i = b * WAYS + std::size_t( std::countr_zero( u ) );
    const std::uint64_t f = detail::readField( W.data() , i , ow ) ,
			v = G[ i ] | ( ( f & detail::lowBits( oh ) ) << 8 ) ,
			rho = v & detail::lowBits( orr );
    std::size_t c = b;
    if( ( v >> orr ) & 1 )
     c = std::size_t( ( splitmix64( rho ) >> ( 64 - oq ) ) ^ b );
    const std::uint64_t x = ( std::uint64_t( c ) << orr ) | rho;
    std::uint64_t s = 0;
    if constexpr( S > 0 )
     s = f >> oh;
    Handle h;
    if( ! place( x , s , h ) ) {
     done = false;
     break;
     }
    }
  if( done )
   break;
  }
 f_size = n;
 }

template< unsigned B , unsigned S , class A >
unsigned CompactKeyTable< B , S , A >::blocksFor( std::size_t n )
{
 unsigned q = kLeastQ;
 // 7 / 8 of the places at least n, with no overflow of the places
 while( ( q < B ) && ( n > ( std::size_t( 28 ) << q ) ) &&
	( q + 7 < unsigned( std::numeric_limits< std::size_t >::digits ) ) )
  ++q;
 return( q );
 }

template< unsigned B , unsigned S , class A >
bool CompactKeyTable< B , S , A >::reached( Handle h ) const
{
 return( find( key( h ) ) == h );
 }

/*--------------------------------------------------------------------------*/

}  // end( namespace ADS )

/*--------------------------------------------------------------------------*/
/*---------------------- End File CompactKeyTable.tpp ----------------------*/
/*--------------------------------------------------------------------------*/
