/*--------------------------------------------------------------------------*/
/*------------------------ File RowFingerprint.tpp -------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * The functions of RowFingerprint [see RowFingerprint.h], with their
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

namespace detail
{

/// the words of a block of a row
inline constexpr std::size_t kRowBlock = 64;

/// the hash of the n values of x, by blocks, from the seed h, each value
/// made a word by word( x )
template< class W >
[[nodiscard]] inline std::uint64_t hashValues( const double * x ,
					       std::size_t n ,
					       std::uint64_t h , W word )
{
 alignas( 64 ) std::uint64_t b[ kRowBlock ];
 for( std::size_t i = 0 ; i < n ; i += kRowBlock ) {
  const std::size_t k = n - i < kRowBlock ? n - i : kRowBlock;
  for( std::size_t j = 0 ; j < k ; ++j )
   b[ j ] = word( x[ i + j ] );
  h = hashBytes( b , 8 * k , h );
  }
 return( h );
 }

/// the hash of the n values of x, by blocks, from the seed h
[[nodiscard]] inline std::uint64_t hashValues( const double * x ,
					       std::size_t n ,
					       std::uint64_t h )
{
 return(
   hashValues( x , n , h ,
	       []( double v ) { return( canonicalWord( v ) ); } ) );
 }

/// the double \f$ 2^e \f$, for \f$ -1022 \le e \le 1023 \f$
[[nodiscard]] constexpr double pow2( int e )
{
 return( std::bit_cast< double >( std::uint64_t( e + 1023 ) << 52 ) );
 }

/// the constants of the grid of a quantization
struct QuantizationGrid
{
 std::uint64_t half;  ///< half of the relative step, in units of the last bit
 std::uint64_t mask;  ///< the bits that the relative step keeps
 std::uint64_t top;   ///< the bits of the largest finite value of the grid
 std::uint64_t thr;   ///< the bits of 2^( minExp + keep ), where grids meet
 std::int64_t base;   ///< minExp + 1075, the shift of a biased exponent of 0
 double h;            ///< 2^minExp, the absolute step
 };

/// true if q is a valid quantization
[[nodiscard]] constexpr bool validQuantization( Quantization q )
{
 return( ( q.keep >= 1 ) && ( q.keep <= 51 ) && ( q.minExp >= -1022 ) &&
	  ( q.minExp <= 1023 - q.keep ) );
 }

/// the constants of the grid of the valid quantization q
[[nodiscard]] constexpr QuantizationGrid quantizationGrid( Quantization q )
{
 const std::uint64_t step = std::uint64_t( 1 ) << ( 52 - q.keep );
 return(
   QuantizationGrid{ step >> 1 , ~( step - 1 ) , 0x7FF0000000000000ULL - step ,
		     std::uint64_t( q.minExp + q.keep + 1023 ) << 52 ,
		     std::int64_t( q.minExp ) + 1075 , pow2( q.minExp ) } );
 }

/// x rounded on the grid g [see quantize()], by integer operations and
/// selections only, with no branch, so that a loop of them may run in the
/// vectors of the processor; the only floating point operations are exact
[[nodiscard]] inline double quantizeOn( double x ,
					const QuantizationGrid & g )
{
 constexpr std::uint64_t kInf = 0x7FF0000000000000ULL;
 constexpr std::uint64_t kUnit = std::uint64_t( 1 ) << 52;
 const std::uint64_t w = std::bit_cast< std::uint64_t >( x );
 const std::uint64_t sign = w & 0x8000000000000000ULL;
 const std::uint64_t u = w ^ sign;  // the bits of | x |
 // the relative grid: the carry may reach the exponent, and at worst
 // 2^1024, which becomes the largest finite value of the grid
 std::uint64_t r = std::min( ( u + g.half ) & g.mask , g.top );
 // the absolute grid, below thr: | x | = m 2^( e - 1075 ) with the
 // significand m of 53 bits (e = 1 for the subnormals), rounded to a
 // multiple k of 2^minExp by a shift of m by d bits, 63 at most (which
 // gives 0 as well as any longer one), and k h made a double exactly
 const std::uint64_t e = u >> 52;
 const std::uint64_t m =
   ( u & ( kUnit - 1 ) ) | ( std::uint64_t( e != 0 ) << 52 );
 const std::uint64_t d = std::uint64_t( std::min< std::int64_t >(
   std::max< std::int64_t >( g.base - std::int64_t( e | ( e == 0 ) ) , 1 ) ,
   63 ) );  // in [ 1 , 63 ], which it already is below thr
 const std::uint64_t k = ( ( m >> ( d - 1 ) ) + 1 ) >> 1;
 const double v =
   ( std::bit_cast< double >( k | 0x4330000000000000ULL ) - 0x1p52 ) * g.h;
 // the masks of the values below thr and of the finite ones
 const std::uint64_t low = std::uint64_t( 0 ) - std::uint64_t( u < g.thr );
 const std::uint64_t fin = std::uint64_t( 0 ) - std::uint64_t( u < kInf );
 r = ( std::bit_cast< std::uint64_t >( v ) & low ) | ( r & ~low );
 r |=
   sign & ( std::uint64_t( 0 ) - std::uint64_t( r != 0 ) );  // +0 below h / 2
 return( std::bit_cast< double >( ( r & fin ) | ( w & ~fin ) ) );
 }

/// the hash of the n values of x quantized on g, by blocks, from the seed
/// h, their canonical words little-endian
[[nodiscard]] inline std::uint64_t
hashQuantized( const double * x , std::size_t n , std::uint64_t h ,
	       const QuantizationGrid & g )
{
 return( hashValues( x , n , h , [ g ]( double v ) {
  std::uint64_t w = canonicalWord( quantizeOn( v , g ) );
  if constexpr( std::endian::native == std::endian::big ) {
   std::uint64_t r = 0;
   for( unsigned i = 0 ; i < 8 ; ++i , w >>= 8 )
    r = ( r << 8 ) | ( w & 0xFF );
   w = r;
   }
  return( w );
  } ) );
 }

/// true if the n values of a and b have the same quantized values on g
[[nodiscard]] inline bool sameQuantized( const double * a , const double * b ,
					 std::size_t n ,
					 const QuantizationGrid & g )
{
 if( ( n == 0 ) || ( std::memcmp( a , b , n * sizeof( double ) ) == 0 ) )
  return( true );  // the same bits, the common case
 for( std::size_t i = 0 ; i < n ; ++i )
  if( canonicalWord( quantizeOn( a[ i ] , g ) ) !=
      canonicalWord( quantizeOn( b[ i ] , g ) ) )
   return( false );
 return( true );
 }

/// true if the n values of a and b are equal as numbers, every NaN equal
[[nodiscard]] inline bool sameValues( const double * a , const double * b ,
				      std::size_t n )
{
 if( ( n == 0 ) || ( std::memcmp( a , b , n * sizeof( double ) ) == 0 ) )
  return( true );  // the same bits, the common case
 std::size_t i = 0;
 for( ; i + 8 <= n ; i += 8 ) {  // a block at a time
  bool d = false;
  for( std::size_t j = 0 ; j < 8 ; ++j ) {
   const double x = a[ i + j ] , y = b[ i + j ];
   d |= ! ( ( x == y ) | ( ( x != x ) & ( y != y ) ) );
   }
  if( d )
   return( false );
  }
 for( ; i < n ; ++i ) {
  const double x = a[ i ] , y = b[ i ];
  if( ! ( ( x == y ) || ( ( x != x ) && ( y != y ) ) ) )
   return( false );
  }
 return( true );
 }

}  // end( namespace detail )

inline std::uint64_t canonicalWord( double x )
{
 std::uint64_t w = std::bit_cast< std::uint64_t >( x );
 w = x == 0.0 ? 0 : w;                    // -0 as +0
 w = x != x ? 0x7FF8000000000000ULL : w;  // one NaN
 return( w );
 }

inline double quantize( double x , int keep , int minExp )
{
 ADS_PRE( detail::validQuantization( Quantization{ keep , minExp } ) );
 return( detail::quantizeOn(
   x , detail::quantizationGrid( Quantization{ keep , minExp } ) ) );
 }

inline std::uint64_t rowFingerprint( std::span< const double > x ,
				     std::uint64_t seed )
{
 if( x.empty() )
  return( hashBytes( nullptr , 0 , seed ) );
 return( detail::hashValues( x.data() , x.size() , seed ) );
 }

template< class I >
std::uint64_t rowFingerprint( std::size_t n , const I * ind ,
			      const double * val ,
			      std::uint64_t seed )
{
 static_assert( std::is_integral_v< I > );
 ADS_PRE( ( n == 0 ) || ( ( ind != nullptr ) && ( val != nullptr ) ) );
 if( n == 0 )
  return( hashBytes( nullptr , 0 , seed ) );
 return(
   detail::hashValues( val , n , hashBytes( ind , n * sizeof( I ) , seed ) ) );
 }

inline std::uint64_t rowFingerprint( std::span< const double > x ,
				     Quantization q , std::uint64_t seed )
{
 ADS_PRE( detail::validQuantization( q ) );
 if( x.empty() )
  return( hashBytes( nullptr , 0 , seed ) );
 return( detail::hashQuantized( x.data() , x.size() , seed ,
				 detail::quantizationGrid( q ) ) );
 }

template< class I >
std::uint64_t rowFingerprint( std::size_t n , const I * ind ,
			      const double * val ,
			      Quantization q , std::uint64_t seed )
{
 static_assert( std::is_integral_v< I > );
 ADS_PRE( ( n == 0 ) || ( ( ind != nullptr ) && ( val != nullptr ) ) );
 ADS_PRE( detail::validQuantization( q ) );
 if( n == 0 )
  return( hashBytes( nullptr , 0 , seed ) );
 return( detail::hashQuantized( val , n ,
				 hashBytes( ind , n * sizeof( I ) , seed ) ,
				 detail::quantizationGrid( q ) ) );
 }

inline bool sameRow( std::span< const double > a ,
		     std::span< const double > b )
{
 return( ( a.size() == b.size() ) &&
	  detail::sameValues( a.data() , b.data() , a.size() ) );
 }

template< class I >
bool sameRow( std::size_t na , const I * ia , const double * va ,
	      std::size_t nb ,
	      const I * ib , const double * vb )
{
 ADS_PRE( ( na == 0 ) || ( ( ia != nullptr ) && ( va != nullptr ) ) );
 ADS_PRE( ( nb == 0 ) || ( ( ib != nullptr ) && ( vb != nullptr ) ) );
 if( na != nb )
  return( false );
 if( na == 0 )
  return( true );
 return( ( std::memcmp( ia , ib , na * sizeof( I ) ) == 0 ) &&
	  detail::sameValues( va , vb , na ) );
 }

inline bool sameRow( std::span< const double > a ,
		     std::span< const double > b ,
		     Quantization q )
{
 ADS_PRE( detail::validQuantization( q ) );
 return( ( a.size() == b.size() ) &&
	  detail::sameQuantized( a.data() , b.data() , a.size() ,
				 detail::quantizationGrid( q ) ) );
 }

template< class I >
bool sameRow( std::size_t na , const I * ia , const double * va ,
	      std::size_t nb ,
	      const I * ib , const double * vb , Quantization q )
{
 ADS_PRE( ( na == 0 ) || ( ( ia != nullptr ) && ( va != nullptr ) ) );
 ADS_PRE( ( nb == 0 ) || ( ( ib != nullptr ) && ( vb != nullptr ) ) );
 ADS_PRE( detail::validQuantization( q ) );
 if( na != nb )
  return( false );
 if( na == 0 )
  return( true );
 return( ( std::memcmp( ia , ib , na * sizeof( I ) ) == 0 ) &&
	  detail::sameQuantized( va , vb , na ,
				 detail::quantizationGrid( q ) ) );
 }

/*--------------------------------------------------------------------------*/

}  // end( namespace ADS )

/*--------------------------------------------------------------------------*/
/*---------------------- End File RowFingerprint.tpp -----------------------*/
/*--------------------------------------------------------------------------*/
