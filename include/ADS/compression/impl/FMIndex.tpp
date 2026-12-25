/*--------------------------------------------------------------------------*/
/*---------------------------- File FMIndex.tpp ----------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * The operations of FMIndex [see FMIndex.h], with their contracts.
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

template< class Count >
inline BasicFMIndex< Count >::BasicFMIndex( std::string_view s ,
					    std::size_t b ,
					    std::size_t mu )
    : f_n( s.size() ) , f_b( b ) , f_mu( mu ) , f_dollar( 0 )
{
 ADS_PRE( ( b > 0 ) && ( mu > 0 ) );
 checkLimit( s.size() , std::uint64_t( std::numeric_limits< Count >::max() ) ,
	     "FMIndex: a text longer than the largest count" );
 const detail::SentinelSuffixArray sa( s );
 const std::size_t rows = f_n + 1;
 f_L.assign( rows , '\0' );
 for( std::size_t i = 0 ; i < rows ; ++i )
  if( sa[ i ] == 0 )
   f_dollar = i;
  else
   f_L[ i ] = s[ sa[ i ] - 1 ];
 std::array< std::size_t , 256 > cnt{};
 for( char c : s )
  ++cnt[ static_cast< unsigned char >( c ) ];
 f_C[ 0 ] = 1;  // the $ comes first
 for( std::size_t c = 0 ; c < 256 ; ++c ) {
  f_C[ c + 1 ] = f_C[ c ] + cnt[ c ];
  f_id[ c ] = cnt[ c ] > 0 ? int( f_sigma++ ) : -1;
  }
 f_occ.assign( ( rows / f_b + 1 ) * f_sigma , 0 );  // the counts
 std::vector< Count > run( f_sigma , 0 );
 for( std::size_t i = 0 ; i <= rows ; ++i ) {
  if( i % f_b == 0 )
   std::copy( run.begin() , run.end() ,
	      f_occ.begin() + std::ptrdiff_t( i / f_b * f_sigma ) );
  if( ( i < rows ) && ( i != f_dollar ) )
   ++run[ std::size_t( f_id[ static_cast< unsigned char >( f_L[ i ] ) ] ) ];
  }
 BitVector mark( rows );  // the samples
 f_row.assign( f_n / f_mu + 1 , 0 );
 f_place.reserve( f_n / f_mu + 1 );
 for( std::size_t i = 0 ; i < rows ; ++i )
  if( sa[ i ] % f_mu == 0 ) {
   mark.set( i );
   f_place.push_back( sa[ i ] );
   f_row[ sa[ i ] / f_mu ] = i;
   }
 f_mark = RankSelect( std::move( mark ) , RankSelect::Selects::NONE );
 }

template< class Count >
inline BWT BasicFMIndex< Count >::transform( void ) const
{
 BWT t{ f_L , f_dollar };
 t.last.erase( f_dollar , 1 );
 return( t );
 }

template< class Count >
inline std::size_t BasicFMIndex< Count >::rank( char c , std::size_t k ) const
{
 ADS_PRE( k <= f_n + 1 );
 const int id = f_id[ static_cast< unsigned char >( c ) ];
 if( id < 0 )
  return( 0 );
 const std::size_t blk = k / f_b;
 std::size_t r = f_occ[ blk * f_sigma + std::size_t( id ) ];
 // the scan of the block up to k, 8 symbols at a time: the bytes equal to
 // c are the zero bytes of the word xor c, each one found exactly by its
 // high bit; the $ is stored as a 0, which a symbol 0 does not count
 const std::size_t a = blk * f_b;
 const auto * L = reinterpret_cast< const unsigned char * >( f_L.data() );
 const std::uint64_t cc =
   0x0101010101010101ULL * static_cast< unsigned char >( c );
 constexpr std::uint64_t lo7 = 0x7F7F7F7F7F7F7F7FULL;
 std::size_t i = a;
 for( ; i + 8 <= k ; i += 8 ) {
  std::uint64_t x;
  std::memcpy( &x , L + i , 8 );
  x ^= cc;
  r += std::size_t( std::popcount( ~( ( ( x & lo7 ) + lo7 ) | x | lo7 ) ) );
  }
 for( ; i < k ; ++i )
  r += ( L[ i ] == static_cast< unsigned char >( c ) );
 if( ( c == '\0' ) && ( f_dollar >= a ) && ( f_dollar < k ) )
  --r;
 return( r );
 }

template< class Count >
inline std::size_t BasicFMIndex< Count >::lf( std::size_t r ) const
{
 ADS_PRE( r != f_dollar );
 const char c = f_L[ r ];
 return( f_C[ static_cast< unsigned char >( c ) ] + rank( c , r ) );
 }

template< class Count >
inline std::pair< std::size_t , std::size_t >
BasicFMIndex< Count >::range( std::string_view P ) const
{
 ADS_PRE( ! P.empty() );
 std::size_t first = 0 , last = f_n + 1;
 for( std::size_t i = P.size() ; ( i-- > 0 ) && ( first < last ) ; ) {
  const std::size_t c = static_cast< unsigned char >( P[ i ] );
  first = f_C[ c ] + rank( P[ i ] , first );
  last = f_C[ c ] + rank( P[ i ] , last );
  }
 if( first > last )
  last = first;
 return( std::pair( first , last ) );
 }

template< class Count >
inline std::size_t BasicFMIndex< Count >::count( std::string_view P ) const
{
 const auto [ first , last ] = range( P );
 return( last - first );
 }

template< class Count >
inline std::size_t BasicFMIndex< Count >::place( std::size_t r ) const
{
 std::size_t t = 0;
 for( ; ! marked( r ) ; ++t )
  r = lf( r );  // at most mu - 1 steps
 return( f_place[ f_mark.rank1( r ) ] + t );
 }

template< class Count >
inline std::vector< std::size_t >
BasicFMIndex< Count >::locate( std::string_view P ) const
{
 const auto [ first , last ] = range( P );
 return( detail::sortedPlaces(
   first , last , P , f_n ,
   [ this ]( std::size_t r ) { return( place( r ) ); } ,
   [ this ]( std::size_t i , std::size_t j ) {
    return( extract( i , j ) );
    } ) );
 }

template< class Count >
inline std::string BasicFMIndex< Count >::extract( std::size_t i ,
						   std::size_t j ) const
{
 ADS_PRE( ( i <= j ) && ( j <= f_n ) );
 std::string out( j - i , '\0' );
 if( i == j )
  return( out );
 std::size_t p = ( j + f_mu - 1 ) / f_mu * f_mu , r;
 if( p >= f_n ) {  // the suffix $, row 0
  p = f_n;
  r = 0;
  }
 else
  r = f_row[ p / f_mu ];
 for( std::size_t t = p ; t > i ; --t ) {  // r is the row of suffix t
  if( t - 1 < j )
   out[ t - 1 - i ] = f_L[ r ];
  r = lf( r );
  }
 return( out );
 }

template< class Count >
inline std::size_t BasicFMIndex< Count >::sizeInBits( void ) const
{
 return( 8 * f_L.size() + 8 * sizeof( Count ) * f_occ.size() + f_mark.size() +
	  f_mark.directoryBits() +
	  64 * ( f_place.size() + f_row.size() + f_C.size() ) +
	  32 * f_id.size() );
 }

/*--------------------------------------------------------------------------*/

template< class Count >
template< class A >
inline void BasicFMIndex< Count >::persist( A & a )
{
 a( f_n , f_b , f_mu , f_L , f_dollar , f_C , f_id , f_sigma , f_occ , f_mark ,
    f_place ,
    f_row );
 a.require( ( f_L.size() == f_n + 1 ) && ( f_b >= 1 ) && ( f_mu >= 1 ) &&
	      ( f_dollar <= f_n ) && ( f_sigma <= 256 ) &&
	      ( f_occ.size() == ( ( f_n + 1 ) / f_b + 1 ) * f_sigma ) ,
	    "the sizes of an FMIndex" );
 }

/*--------------------------------------------------------------------------*/

}  // end( namespace ADS )

/*--------------------------------------------------------------------------*/
/*-------------------------- End File FMIndex.tpp --------------------------*/
/*--------------------------------------------------------------------------*/
