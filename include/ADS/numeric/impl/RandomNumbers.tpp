/*--------------------------------------------------------------------------*/
/*------------------------- File RandomNumbers.tpp -------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * The functions of RandomNumbers.h, with their contracts.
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

inline LinearCongruential::LinearCongruential( std::uint64_t a ,
					       std::uint64_t c ,
					       std::uint64_t m ,
					       std::uint64_t seed )
    : f_a( a ) , f_c( c ) , f_m( m ) , f_x( seed )
{
 ADS_PRE( ( m == 0 ) || ( ( a < m ) && ( c < m ) && ( seed < m ) ) );
 }

inline LinearCongruential LinearCongruential::minstd( std::uint64_t seed )
{
 return( LinearCongruential( 16807 , 0 , 2147483647 , seed ) );
 }

inline LinearCongruential LinearCongruential::mmix( std::uint64_t seed )
{
 return( LinearCongruential( 6364136223846793005ULL , 1442695040888963407ULL ,
			      0 , seed ) );
 }

namespace detail
{

/// ( a x + c ) mod m, m = 0 meaning 2^64
constexpr std::uint64_t congruentialStep( std::uint64_t a , std::uint64_t c ,
					  std::uint64_t m , std::uint64_t x )
{
 if( m == 0 )  // modulo 2^64 by overflow
  return( a * x + c );
 x = mulMod( a , x , m );  // + c without overflow
 return( x >= m - c ? x - ( m - c ) : x + c );
 }

}  // end( namespace detail )

inline std::uint64_t LinearCongruential::operator()( void )
{
 f_x = detail::congruentialStep( f_a , f_c , f_m , f_x );
 return( f_x );
 }

inline std::uint64_t LinearCongruential::period( std::uint64_t limit ) const
{
 // the sequence is eventually periodic, after a tail of at most
 // log2 m < 64 numbers: Brent's cycle detection from past the tail
 LinearCongruential g = *this;
 for( int i = 0 ; i < 64 ; ++i )
  ( void )g();
 const std::uint64_t start = g();
 std::uint64_t power = 1 , lambda = 1 , tort = start , hare = g();
 while( tort != hare ) {  // detection
  if( power == lambda ) {
   tort = hare;
   power *= 2;
   lambda = 0;
   }
  hare = g();
  ++lambda;
  if( lambda > limit )
   return( 0 );
  }
 return( lambda );
 }

template< std::uint64_t a , std::uint64_t c , std::uint64_t m >
constexpr LinearCongruentialT< a , c , m >::LinearCongruentialT(
  std::uint64_t seed )
    : f_x( seed )
{
 ADS_PRE( ( m == 0 ) || ( seed < m ) );
 }

template< std::uint64_t a , std::uint64_t c , std::uint64_t m >
constexpr std::uint64_t LinearCongruentialT< a , c , m >::operator()( void )
{
 f_x = detail::congruentialStep( a , c , m , f_x );
 return( f_x );
 }

inline double chiSquare( const std::vector< long > & Y ,
			 const std::vector< double > & p )
{
 ADS_PRE( Y.size() == p.size() );
 double n = 0;
 for( long y : Y )
  n += double( y );
 double V = 0;
 for( std::size_t s = 0 ; s < Y.size() ; ++s ) {
  const double e = n * p[ s ];
  ADS_PRE( e > 0 );
  V += ( double( Y[ s ] ) - e ) * ( double( Y[ s ] ) - e ) / e;
  }
 return( V );
 }

inline std::pair< double , double >
kolmogorovSmirnov( std::vector< double > U )
{
 ADS_PRE( ! U.empty() );
 std::sort( U.begin() , U.end() );
 const double n = double( U.size() );
 double plus = 0 , minus = 0;                    // max( j / n - F( x_j ) ) and
 for( std::size_t j = 0 ; j < U.size() ; ++j ) {  // max( F( x_j ) -
  plus = std::max( plus , double( j + 1 ) / n - U[ j ] );  // ( j - 1 ) / n )
  minus = std::max( minus , U[ j ] - double( j ) / n );
  }
 return( std::pair( std::sqrt( n ) * plus , std::sqrt( n ) * minus ) );
 }

inline double serialTest( const std::vector< double > & U , int d )
{
 ADS_PRE( ( d >= 2 ) && ( U.size() >= 2 ) );
 std::vector< long > Y( std::size_t( d ) * std::size_t( d ) , 0 );
 for( std::size_t j = 0 ; j + 1 < U.size() ; j += 2 ) {
  const auto a = std::size_t( U[ j ] * d ) , b = std::size_t( U[ j + 1 ] * d );
  ++Y[ std::min( a , std::size_t( d - 1 ) ) * std::size_t( d ) +
       std::min( b , std::size_t( d - 1 ) ) ];
  }
 return( chiSquare(
   Y , std::vector< double >( Y.size() , 1.0 / double( Y.size() ) ) ) );
 }

/// \cond
namespace detail
{

/// the magnitude of \f$ x \f$, below \f$ 2^{64} \f$, its sign in `neg`
ADS_LEVEL_TAG inline std::uint64_t magnitude( Int128 x , bool & neg )
{
 neg = std::int64_t( x.hi ) < 0;
 if( neg )
  x = Int128( 0 ) - x;
 ADS_INVARIANT( x.hi == 0 );
 return( x.lo );
 }

/// \f$ u^2 + v^2 \f$, exact, for \f$ | u | , | v | < 2^{64} \f$ and a sum
/// below \f$ 2^{128} \f$
inline Word128 squaredNorm( Int128 u , Int128 v )
{
 bool s;
 const std::uint64_t x = magnitude( u , s ) , y = magnitude( v , s );
 std::uint64_t h1 , h2;
 const std::uint64_t l1 = wideProduct( x , x , h1 ) ,
		     l2 = wideProduct( y , y , h2 );
 return( Word128( h1 , l1 ) + Word128( h2 , l2 ) );
 }

/// \f$ u_1 u_2 + v_1 v_2 \f$, exact, as a magnitude below \f$ 2^{128} \f$
/// and its sign in `neg`, for components below \f$ 2^{64} \f$
inline Word128 dotProduct( Int128 u1 , Int128 v1 , Int128 u2 , Int128 v2 ,
			   bool & neg )
{
 bool s1 , s2 , s3 , s4;
 std::uint64_t h1 , h2;
 const std::uint64_t a = magnitude( u1 , s1 ) , b = magnitude( u2 , s2 ) ,
		     c = magnitude( v1 , s3 ) , d = magnitude( v2 , s4 );
 // the low words first: the order of the arguments of a call is not fixed
 const std::uint64_t l1 = wideProduct( a , b , h1 ) ,
		     l2 = wideProduct( c , d , h2 );
 const Word128 p( h1 , l1 ) , q( h2 , l2 );
 const bool np = s1 != s2 , nq = s3 != s4;
 if( np == nq ) {
  neg = np;
  return( p + q );
  }
 neg = ( p < q ) ? nq : np;  // the sign of the larger
 return( p < q ? q - p : p - q );
 }

/// \f$ \lfloor n / d \rceil \f$, rounded half away from 0, by shifts and
/// subtractions
/// \pre \f$ d > 0 \f$ and \f$ n / d < 2^{64} - 1 / 2 \f$
ADS_LEVEL_TAG inline std::uint64_t roundedQuotient( Word128 n , Word128 d )
{
 ADS_PRE( d != Word128( 0 ) );
 std::uint64_t q = 0;
 for( int i = std::min( bitWidth( n ) - bitWidth( d ) , 63 ) ; i >= 0 ; --i )
  if( const Word128 t = d << i; t <= n ) {
   n = n - t;
   q |= std::uint64_t( 1 ) << i;
   }
 return( q + ( n >= d - n ? 1 : 0 ) );  // the remainder at least d / 2
 }

/// the signed integer of 128 bits of the magnitude \f$ x \f$ and of the
/// sign `neg`
inline Int128 signedOf( std::uint64_t x , bool neg )
{
 return( neg ? Int128( 0 ) - Int128( x ) : Int128( x ) );
 }

}  // end( namespace detail )
/// \endcond

inline double spectralTest2( std::uint64_t a , std::uint64_t m )
{
 ADS_PRE( ( a > 0 ) && ( ( m == 0 ) || ( ( m >= 2 ) && ( a < m ) ) ) );
 if( ( m != 0 ) && ( m <= ( std::uint64_t( 1 ) << 31 ) ) ) {
  // the reduction of Gauss on integers of 64 bits: a step never makes a
  // vector longer, so the squared norms and the dot products stay within
  // m^2 <= 2^62
  std::int64_t u1 = std::int64_t( m ) , v1 = 0 , u2 = -std::int64_t( a ) ,
    v2 = 1;
  auto norm = []( std::int64_t u , std::int64_t v ) {
   return( u * u + v * v );
   };
  for( ; ; ) {
   if( norm( u1 , v1 ) < norm( u2 , v2 ) ) {
    std::swap( u1 , u2 );
    std::swap( v1 , v2 );
    }
   const std::int64_t d = u1 * u2 + v1 * v2 , n = norm( u2 , v2 );
   std::int64_t q = d / n;  // rounded half away from 0
   if( const std::int64_t r = d % n; r < 0 ? -r >= n + r : r >= n - r )
    q += r < 0 ? -1 : 1;
   u1 -= q * u2;
   v1 -= q * v2;
   if( norm( u1 , v1 ) >= norm( u2 , v2 ) )
    break;  // ( u2 , v2 ) is the shortest
   }
  return( double( std::sqrt( ( long double )( norm( u2 , v2 ) ) ) ) );
  }
 using detail::Int128;
 // the first step of the reduction of Gauss, on b1 = ( m , 0 ), which may
 // be ( 2^64 , 0 ), and b2 = ( -a , 1 ), shorter: b1 + q b2 with q = [ a m
 // / ( a^2 + 1 ) ]; from then on the components are below 2^64 and the
 // squared norms below 2^128, since the area of the basis is m, so that
 // integers of 128 bits make every step exact
 // the low words first: the order of the arguments of a call is not fixed
 std::uint64_t h = 0;
 const std::uint64_t lm = m ? detail::wideProduct( a , m , h ) : 0;
 const Word128 am = m ? Word128( h , lm ) : Word128( a , 0 );
 const std::uint64_t la = detail::wideProduct( a , a , h );
 const Word128 a2( h , la );
 const std::uint64_t q0 = detail::roundedQuotient( am , a2 + Word128( 1 ) );
 Int128 M;  // m as an integer of 128 bits
 M.lo = m;
 M.hi = m ? 0 : 1;
 Int128 u1 = M - Int128( q0 ) * Int128( a ) , v1 = Int128( q0 ) ,
	u2 = Int128( 0 ) - Int128( a ) , v2 = Int128( 1 );
 while( detail::squaredNorm( u1 , v1 ) < detail::squaredNorm( u2 , v2 ) ) {
  std::swap( u1 , u2 );
  std::swap( v1 , v2 );
  bool neg;
  const Word128 d = detail::dotProduct( u1 , v1 , u2 , v2 , neg );
  const Int128 q = detail::signedOf(
    detail::roundedQuotient( d , detail::squaredNorm( u2 , v2 ) ) , neg );
  u1 = u1 - q * u2;
  v1 = v1 - q * v2;
  }
 const Word128 n = detail::squaredNorm( u2 , v2 );  // the shortest
 return(
   double( std::sqrt( ( long double )( n.hi ) * 18446744073709551616.0L +
		      ( long double )( n.lo ) ) ) );
 }

namespace detail
{

/// an integer uniform in [ 0 , s ) from the generator g of the numbers in
/// [ g.min() , g.max() ], whatever its range r + 1 = g.max() - g.min() + 1:
/// on a full word the method of Lemire [see uniformBelow() of
/// RandomGenerators.h], h of \f$ x s = h 2^{64} + l \f$ with the l below
/// \f$ 2^{64} \bmod s \f$ rejected; when \f$ s \le r + 1 < 2^{64} \f$,
/// \f$ \lfloor x / q \rfloor \f$ with \f$ q = \lfloor ( r + 1 ) / s
/// \rfloor \f$ and the x from \f$ q s \f$ on rejected; when
/// \f$ s > r + 1 \f$, \f$ ( r + 1 ) y + x \f$ with y uniform below
/// \f$ \lceil s / ( r + 1 ) \rceil \f$, rejected from s on
/// \pre s >= 1
template< class R >
ADS_LEVEL_TAG std::uint64_t uniformIndex( R & g , std::uint64_t s )
{
 ADS_PRE( s >= 1 );
 const std::uint64_t lo = std::uint64_t( g.min() ) ,
		     r = std::uint64_t( g.max() ) - lo;
 std::uint64_t x;
 if( r == std::numeric_limits< std::uint64_t >::max() ) {
  std::uint64_t l = detail::mul128( std::uint64_t( g() ) - lo , s , x );
  if( l < s ) {                            // a rejection is possible
   const std::uint64_t t = ( 0 - s ) % s;  // 2^64 mod s
   while( l < t )
    l = detail::mul128( std::uint64_t( g() ) - lo , s , x );
   }
  }
 else if( r >= s - 1 ) {  // one draw, by rejection
  const std::uint64_t q = ( r + 1 ) / s , past = q * s;
  do
   x = std::uint64_t( g() ) - lo;
  while( x >= past );
  x /= q;
  }
 else {  // several draws
  const std::uint64_t w = r + 1;
  std::uint64_t y;
  do {
   y = w * uniformIndex( g , ( s - 1 ) / w + 1 );
   x = y + ( std::uint64_t( g() ) - lo );
   } while( ( x >= s ) || ( x < y ) );  // past s, or wrapped
  }
 ADS_POST( x < s );
 return( x );
 }

}  // end( namespace detail )

template< class T , class R >
void shuffle( std::vector< T > & A , R & g )
{
 for( std::size_t j = A.size() ; j > 1 ; --j ) {  // P2-P3
  const std::size_t k = std::size_t( detail::uniformIndex( g , j ) );
  std::swap( A[ j - 1 ] , A[ k ] );
  }
 }

template< class R >
std::vector< std::size_t > selectionSampling( std::size_t n , std::size_t N ,
					      R & g )
{
 ADS_PRE( n <= N );
 std::vector< std::size_t > out;
 for( std::size_t t = 0 ; out.size() < n ; ++t ) {  // t seen, m chosen
  // t taken with probability ( n - m ) / ( N - t ), by an integer uniform
  // in [ 0 , N - t ): exact, and certain once n - m = N - t, so that the
  // loop ends at t = N at the latest whatever the generator
  if( detail::uniformIndex( g , std::uint64_t( N - t ) ) < n - out.size() )
   out.push_back( t );
  }
 return( out );
 }

template< class T , class R >
std::vector< T > reservoirSampling( const std::vector< T > & S ,
				    std::size_t n ,
				    R & g )
{
 std::vector< T > res;
 for( std::size_t t = 0 ; t < S.size() ; ++t )
  if( t < n )
   res.push_back( S[ t ] );  // the first n fill it
  else {
   const std::size_t M = std::size_t( detail::uniformIndex( g , t + 1 ) );
   if( M < n )
    res[ M ] = S[ t ];  // R4: replace with prob. n/t
   }
 return( res );
 }

/*--------------------------------------------------------------------------*/

}  // end( namespace ADS )

/*--------------------------------------------------------------------------*/
/*----------------------- End File RandomNumbers.tpp -----------------------*/
/*--------------------------------------------------------------------------*/
