/*--------------------------------------------------------------------------*/
/*------------------------------ File Rans.tpp -----------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * The functions of Rans.h, with their contracts.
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

#include "ADS/compression/impl/Unaligned.h"

#include <bit>
#include <memory>

namespace ADS
{

namespace detail
{

inline constexpr int kRansScale = 12;                ///< M = 2^12
inline constexpr std::uint32_t kRansLow = 1u << 16;  ///< the least state
inline constexpr std::size_t kRansWays = 4;          ///< the states
inline constexpr std::size_t kRansHead =
  8 + 512 + 4 * kRansWays;  ///< the header

/// a symbol of frequency f and cumulative frequency c for the encoder: the
/// largest state that it takes before the renormalization, the reciprocal,
/// its addend and the shift of the quotient, the bias and M - f of C( s , y )
struct RansSymbol
{
 std::uint32_t max , rcp , add , shift , bias , cmpl;
 };

/// the symbol of frequency f in [ 1 , M ] and cumulative frequency c
///
/// The division of a state y < 2^32 by f is a multiplication by a
/// reciprocal (Granlund and Montgomery), exact for every y: with
/// t = ceil( log2 f ) >= 1 and k = 31 + t, so that 2^( t - 1 ) < f <= 2^t,
/// the quotient is \f$ \lfloor ( y r + a ) / 2^k \rfloor \f$, the high
/// word of y r + a shifted by t - 1, where either
/// r = ceil( 2^k / f ) and a = 0, or r = floor( 2^k / f ) and a = r (the
/// numerator y + 1, after Robison). Writing ceil( 2^k / f ) f = 2^k + e,
/// the first
/// gives \f$ y / f + y e / ( f 2^k ) \f$, exact if y e < 2^k, i.e., for all
/// y < 2^32 if \f$ e \le 2^{t - 1} \f$; otherwise
/// \f$ 2^k - r f = f - e < f - 2^{t - 1} \le 2^{t - 1} \f$ and the second
/// gives \f$ ( y + 1 ) / f - ( y + 1 ) ( f - e ) / ( f 2^k ) \f$, exact for
/// all y < 2^32 in the same way. The first alone, as in 0.1.0, gives one
/// more near the top of the states, y close to 2^20 f, for 383 frequencies
/// in [ 2964 , 4095 ]. f = 1 takes r = a = 2^32 - 1 and no shift, i.e.,
/// \f$ \lfloor ( y + 1 ) ( 2^{32} - 1 ) / 2^{32} \rfloor = y \f$
ADS_LEVEL_TAG inline RansSymbol ransSymbol( std::uint32_t f ,
					    std::uint32_t c )
{
 ADS_PRE( ( f >= 1 ) && ( f <= ( 1u << kRansScale ) ) );
 RansSymbol y;
 y.max = ( ( kRansLow >> kRansScale ) << 16 ) * f - 1;
 y.cmpl = ( 1u << kRansScale ) - f;
 y.bias = c;
 if( f == 1 ) {
  y.rcp = ~0u;
  y.add = ~0u;
  y.shift = 0;
  return( y );
  }
 const auto t = std::uint32_t( std::bit_width( f - 1 ) );
 const std::uint64_t two = std::uint64_t( 1 ) << ( t + 31 );
 const std::uint64_t up = ( two + f - 1 ) / f;
 if( up * f - two <= ( std::uint64_t( 1 ) << ( t - 1 ) ) ) {
  y.rcp = std::uint32_t( up );
  y.add = 0;
  }
 else {
  y.rcp = std::uint32_t( two / f );
  y.add = y.rcp;
  }
 y.shift = t - 1;
 return( y );
 }

/// C( s , y ) = M floor( y / f ) + c + y mod f = y + c + q ( M - f ), q the
/// quotient of y by f
inline std::uint32_t ransEncodeStep( std::uint32_t y , const RansSymbol & z )
{
 const std::uint32_t q =
   std::uint32_t( ( std::uint64_t( y ) * z.rcp + z.add ) >> 32 ) >> z.shift;
 return( y + z.bias + q * z.cmpl );
 }

}  // end( namespace detail )

inline std::array< std::uint32_t , 256 >
scaleFrequencies( const std::array< std::uint64_t , 256 > & f , int b )
{
 std::uint64_t total = 0;
 std::size_t used = 0;
 for( const auto x : f ) {
  total += x;
  used += x > 0;
  }
 ADS_PRE( ( b >= 1 ) && ( b <= 31 ) );  // M in a frequency of 32 bits
 const std::uint64_t M = std::uint64_t( 1 ) << b;
 ADS_PRE( ( total > 0 ) && ( used <= M ) );
 std::array< std::uint32_t , 256 > g{};
 std::int64_t sum = 0;
 for( int s = 0 ; s < 256 ; ++s )
  if( f[ s ] > 0 ) {
   g[ s ] = std::uint32_t(
     std::max< std::uint64_t >( 1 , ( f[ s ] * M + total / 2 ) / total ) );
   sum += g[ s ];
   }
 // the difference to M, taken from or given to the largest ones
 while( sum != std::int64_t( M ) ) {
  const int s = int( std::max_element( g.begin() , g.end() ) - g.begin() );
  if( sum < std::int64_t( M ) ) {
   g[ s ] += std::uint32_t( std::int64_t( M ) - sum );
   sum = std::int64_t( M );
   }
  else {
   const auto d = std::min< std::int64_t >( sum - std::int64_t( M ) ,
					    std::int64_t( g[ s ] ) / 2 );
   g[ s ] -= std::uint32_t( std::max< std::int64_t >( d , 1 ) );
   sum -= std::max< std::int64_t >( d , 1 );
   }
  }
 return( g );
 }

inline std::vector< std::uint8_t >
ransCompress( std::span< const std::uint8_t > in )
{
 using namespace detail;
 const std::size_t n = in.size();
 std::vector< std::uint8_t > out( kRansHead , 0 );
 storeLE< std::uint64_t >( out.data() , n );
 if( n == 0 ) {
  out.resize( out.size() + 8 , 0 );
  return( out );
  }
 const auto g = scaleFrequencies( byteHistogram( in ) , kRansScale );
 std::array< std::uint32_t , 256 > start{};
 for( int s = 1 ; s < 256 ; ++s )
  start[ s ] = start[ s - 1 ] + g[ s - 1 ];
 for( int s = 0 ; s < 256 ; ++s )
  storeLE< std::uint16_t >( out.data() + 8 + 2 * s , std::uint16_t( g[ s ] ) );
 std::array< RansSymbol , 256 > Y{};
 for( int s = 0 ; s < 256 ; ++s )
  if( g[ s ] > 0 )
   Y[ s ] = ransSymbol( g[ s ] , start[ s ] );
 // from the last symbol to the first, the words in the reverse order
 // a word a symbol at most
 const auto words = std::make_unique_for_overwrite< std::uint16_t[] >( n + 1 );
 std::size_t nw = 0;
 std::array< std::uint32_t , kRansWays > x;
 x.fill( kRansLow );
 auto put = [ & ]( std::uint32_t & y , const RansSymbol & z ) {
  const bool emit = y > z.max;  // with no branch
  words[ nw ] = std::uint16_t( y );
  nw += emit;
  y = ransEncodeStep( emit ? y >> 16 : y , z );
  };
 std::size_t i = n;
 for( ; i % kRansWays ; --i )
  put( x[ ( i - 1 ) % kRansWays ] , Y[ in[ i - 1 ] ] );
 for( ; i > 0 ; i -= kRansWays )  // the states in registers
  for( std::size_t k = kRansWays ; k-- > 0 ; )
   put( x[ k ] , Y[ in[ i - kRansWays + k ] ] );
 for( std::size_t k = 0 ; k < kRansWays ; ++k )
  storeLE< std::uint32_t >( out.data() + 8 + 512 + 4 * k , x[ k ] );
 const std::size_t at = out.size();
 out.resize( at + 2 * nw + 8 , 0 );
 for( std::size_t j = 0 ; j < nw ; ++j )
  storeLE< std::uint16_t >( out.data() + at + 2 * j , words[ nw - 1 - j ] );
 ADS_AUDIT( std::ranges::equal( ransDecompress( out ) , in ) );
 return( out );
 }

inline std::vector< std::uint8_t >
ransDecompress( std::span< const std::uint8_t > in )
{
 using namespace detail;
 ADS_REQUIRE_INPUT( in.size() >= kRansHead + 8 , "the header of rANS" );
 const std::size_t n = std::size_t( loadLE< std::uint64_t >( in.data() ) );
 std::vector< std::uint8_t > out( n );
 if( n == 0 )
  return( out );
 // the table of the slots: the frequency of the symbol in the low 16 bits
 // and the slot less its cumulative frequency in the high ones, and the
 // symbol apart
 std::array< std::uint32_t , 1 << kRansScale > T;
 std::array< std::uint8_t , 1 << kRansScale > Z;
 std::uint32_t c = 0;
 for( std::uint32_t s = 0 ; s < 256 ; ++s ) {
  const std::uint32_t g = loadLE< std::uint16_t >( in.data() + 8 + 2 * s );
  ADS_REQUIRE_INPUT( c + g <= ( 1u << kRansScale ) ,
		     "the frequencies of rANS" );
  for( std::uint32_t j = 0 ; j < g ; ++j ) {
   T[ c + j ] = g | ( j << 16 );
   Z[ c + j ] = std::uint8_t( s );
   }
  c += g;
  }
 ADS_REQUIRE_INPUT( c == ( 1u << kRansScale ) ,
		    "the sum of the frequencies of rANS" );
 std::array< std::uint32_t , kRansWays > x;
 for( std::size_t k = 0 ; k < kRansWays ; ++k ) {
  x[ k ] = loadLE< std::uint32_t >( in.data() + 8 + 512 + 4 * k );
  ADS_REQUIRE_INPUT( x[ k ] >= kRansLow , "a state of rANS" );
  }
 const std::uint8_t * p = in.data() + kRansHead;
 const std::uint8_t * const end = in.data() + in.size() - 8;
 constexpr std::uint32_t mask = ( 1u << kRansScale ) - 1;
 auto step = [ & ]( std::uint32_t & y ) {  // a symbol, and the 16 bits
  const std::uint32_t slot = y & mask , e = T[ slot ];
  y = ( e & 0xFFFF ) * ( y >> kRansScale ) + ( e >> 16 );
  const bool r = y < kRansLow;
  const std::uint32_t v = loadLE< std::uint16_t >( p );
  y = r ? ( y << 16 ) | v : y;
  p += 2 * std::size_t( r );
  return( Z[ slot ] );
  };
 // a round of kRansWays steps from p <= end reads within the 8 bytes of
 // padding: a malformed stream stops there, at one comparison a round
 std::size_t i = 0;
 for( ; ( i + kRansWays <= n ) && ( p <= end ) ; i += kRansWays )
  for( std::size_t k = 0 ; k < kRansWays ; ++k )
   out[ i + k ] = step( x[ k ] );
 for( ; ( i < n ) && ( p <= end ) ; ++i )
  out[ i ] = step( x[ i % kRansWays ] );
 ADS_REQUIRE_INPUT( ( i == n ) && ( p <= end ) , "the words of rANS" );
 return( out );
 }

/*--------------------------------------------------------------------------*/

}  // end( namespace ADS )

/*--------------------------------------------------------------------------*/
/*---------------------------- End File Rans.tpp ---------------------------*/
/*--------------------------------------------------------------------------*/
