/*--------------------------------------------------------------------------*/
/*-------------------------- File FastBitwise.tpp --------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * The functions of FastBitwise.h, with their contracts.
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

/// the 1 bits of the words get( 0 ) , ... , get( n - 1 ), in four sums
template< class G >
inline std::uint64_t popcountScalar( G && get , std::size_t n )
{
 std::uint64_t s0 = 0 , s1 = 0 , s2 = 0 , s3 = 0;
 const std::size_t q = n / 4;
 for( std::size_t k = 0 ; k < q ; ++k ) {
  s0 += std::uint64_t( std::popcount( get( 4 * k ) ) );
  s1 += std::uint64_t( std::popcount( get( 4 * k + 1 ) ) );
  s2 += std::uint64_t( std::popcount( get( 4 * k + 2 ) ) );
  s3 += std::uint64_t( std::popcount( get( 4 * k + 3 ) ) );
  }
 for( std::size_t i = 4 * q ; i < n ; ++i )
  s0 += std::uint64_t( std::popcount( get( i ) ) );
 return( s0 + s1 + s2 + s3 );
 }

/// the words from which popcount() and popcountAnd() call the kernels of
/// Highway, whose call through a table costs as much as a few words
inline constexpr std::size_t kVectorWords = 16;

}  // end( namespace detail )

inline std::uint64_t popcount( const Word * w , std::size_t n )
{
#if ADS_SIMD
 if( n >= detail::kVectorWords )  // the kernel of Highway [see Simd.h]
  return( detail::simd::popcount( w , n ) );
#endif
 return( detail::popcountScalar(
   [ w ]( std::size_t i ) { return( w[ i ] ); } , n ) );
 }

inline std::uint64_t popcountAnd( const Word * a , const Word * b ,
				  std::size_t n )
{
#if ADS_SIMD
 if( n >= detail::kVectorWords )
  return( detail::simd::popcountAnd( a , b , n ) );
#endif
 return( detail::popcountScalar(
   [ a , b ]( std::size_t i ) { return( a[ i ] & b[ i ] ); } , n ) );
 }

inline bool fastBitDeposit( void )
{
#if ADS_SIMD
 if constexpr( detail::simd::here::kBitDeposit )
  return( detail::simd::here::kFastBitDeposit );
#endif
 return( false );
 }

namespace detail
{

/// pdep() by the loop over the 1 bits of the mask
inline Word pdepLoop( Word x , Word mask )
{
 Word r = 0;
 for( Word b = 1 ; mask ; b += b ) {  // the 1 bits of mask in order
  if( x & b )
   r |= mask & ( ~mask + 1 );
  mask &= mask - 1;
  }
 return( r );
 }

/// pext() by the loop over the 1 bits of the mask
inline Word pextLoop( Word x , Word mask )
{
 Word r = 0;
 for( Word b = 1 ; mask ; b += b ) {
  if( x & mask & ( ~mask + 1 ) )
   r |= b;
  mask &= mask - 1;
  }
 return( r );
 }

}  // end( namespace detail )

inline Word pdep( Word x , Word mask )
{
#if ADS_SIMD
 if constexpr( detail::simd::here::kBitDeposit )  // one PDEP
  if( detail::simd::here::kFastBitDeposit )
   return( detail::simd::here::depositBits( x , mask ) );
#endif
 return( detail::pdepLoop( x , mask ) );
 }

inline Word pext( Word x , Word mask )
{
#if ADS_SIMD
 if constexpr( detail::simd::here::kBitDeposit )  // one PEXT
  if( detail::simd::here::kFastBitDeposit )
   return( detail::simd::here::extractBits( x , mask ) );
#endif
 return( detail::pextLoop( x , mask ) );
 }

inline int select( Word x , int r )
{
 return( selectInWord( x , r ) );
 }

inline Word mortonEncode( std::uint32_t x , std::uint32_t y )
{
 return( interleave( x , y ) );
 }

inline std::pair< std::uint32_t , std::uint32_t > mortonDecode( Word z )
{
 return( deinterleave( z ) );
 }

/*--------------------------------------------------------------------------*/

}  // end( namespace ADS )

/*--------------------------------------------------------------------------*/
/*------------------------ End File FastBitwise.tpp ------------------------*/
/*--------------------------------------------------------------------------*/
