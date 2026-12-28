/*--------------------------------------------------------------------------*/
/*------------------------- File RandomHashing.tpp -------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * The functions of RandomHashing.h, with their contracts.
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

constexpr std::uint64_t splitmix64( std::uint64_t x )
{
 x += 0x9e3779b97f4a7c15ULL;
 x = ( x ^ ( x >> 30 ) ) * 0xbf58476d1ce4e5b9ULL;
 x = ( x ^ ( x >> 27 ) ) * 0x94d049bb133111ebULL;
 return( x ^ ( x >> 31 ) );
 }

constexpr std::uint64_t fibonacciPlace( std::uint64_t h , int b )
{
 ADS_PRE( ( b >= 1 ) && ( b <= 64 ) );
 return( ( h * 0x9e3779b97f4a7c15ULL ) >> ( 64 - b ) );
 }

/*--------------------------------------------------------------------------*/

namespace detail
{

inline std::uint64_t drawProcessSeed( void )
{
 if( const char * e = std::getenv( "ADS_SEED" ); e && *e ) {
  char * end = nullptr;
  const unsigned long long v = std::strtoull( e , &end , 0 );
  if( end && ( *end == '\0' ) )
   return( std::uint64_t( v ) );
  }
 std::random_device r;
 std::uint64_t s = ( std::uint64_t( r() ) << 32 ) ^ std::uint64_t( r() );
 s ^= std::uint64_t(
   std::chrono::steady_clock::now().time_since_epoch().count() );
 static const int here = 0;  // the address, random where it is laid out
 s ^= std::uint64_t( reinterpret_cast< std::uintptr_t >( &here ) );
 return( splitmix64( s ) );
 }

inline SeedState & seedState( void )
{
 static SeedState S{ drawProcessSeed() , 0 };
 return( S );
 }

}  // end( namespace detail )

inline std::uint64_t processSeed( void )
{
 return( detail::seedState().seed.load( std::memory_order_relaxed ) );
 }

inline void setProcessSeed( std::uint64_t s )
{
 detail::SeedState & S = detail::seedState();
 S.seed.store( s , std::memory_order_relaxed );
 S.count.store( 0 , std::memory_order_relaxed );
 }

inline std::uint64_t instanceSeed( void )
{
 detail::SeedState & S = detail::seedState();
 const std::uint64_t c = S.count.fetch_add( 1 , std::memory_order_relaxed );
 return( splitmix64( S.seed.load( std::memory_order_relaxed ) +
		      c * 0x9e3779b97f4a7c15ULL ) );
 }

inline std::uint64_t processHashSeed( void )
{
 return( splitmix64( processSeed() ^ 0xBB67AE8584CAA73BULL ) );
 }

/*--------------------------------------------------------------------------*/

inline ZobristTable::ZobristTable( std::size_t n , std::size_t m ,
				   std::uint64_t seed )
    : f_n( n ) , f_m( m )
{
 ADS_PRE( ( n >= 1 ) && ( m >= 1 ) );
 SplitMix64 g( seed );
 f_R.resize( n * m );
 for( auto & r : f_R )
  r = g();
 }

inline std::uint64_t ZobristTable::operator()( std::size_t f ,
					       std::size_t v ) const
{
 ADS_PRE( ( f < f_n ) && ( v < f_m ) );
 return( f_R[ f * f_m + v ] );
 }

template< std::ranges::random_access_range S >
 requires std::ranges::sized_range< S >
std::uint64_t ZobristTable::hash( const S & s ) const
{
 ADS_PRE( std::size_t( std::ranges::size( s ) ) == f_n );
 std::uint64_t h = 0;
 auto it = std::ranges::begin( s );
 for( std::size_t f = 0 ; f < f_n ; ++f )
  h ^= ( *this )( f , std::size_t( it[ std::ptrdiff_t( f ) ] ) );
 return( h );
 }

inline std::uint64_t ZobristTable::update( std::uint64_t h , std::size_t f ,
					   std::size_t a ,
					   std::size_t b ) const
{
 return( h ^ ( *this )( f , a ) ^ ( *this )( f , b ) );
 }

inline std::uint64_t
ZobristTable::hashWords( std::span< const std::uint64_t > w ) const
{
 ADS_PRE( ( f_m == 256 ) && ( w.size() <= f_n / 8 ) );
 std::uint64_t h = 0;
 const std::uint64_t * R = f_R.data();
 for( const std::uint64_t x : w ) {
  for( int i = 0 ; i < 8 ; ++i )
   h ^= R[ 256 * i + ( ( x >> ( 8 * i ) ) & 0xFF ) ];
  R += 8 * 256;
  }
 return( h );
 }

inline std::uint64_t ZobristTable::updateWord( std::uint64_t h ,
					       std::size_t k ,
					       std::uint64_t a ,
					       std::uint64_t b ) const
{
 ADS_PRE( ( f_m == 256 ) && ( k < f_n / 8 ) );
 const std::uint64_t * R = f_R.data() + 8 * 256 * k;
 for( std::uint64_t d = a ^ b ; d != 0 ; ) {  // the bytes that differ
  const int s = std::countr_zero( d ) & ~7;
  h ^=
    R[ 32 * s + ( ( a >> s ) & 0xFF ) ] ^ R[ 32 * s + ( ( b >> s ) & 0xFF ) ];
  d &= ~( std::uint64_t( 0xFF ) << s );
  }
 return( h );
 }

inline TabulationHash::TabulationHash( std::uint64_t seed )
{
 SplitMix64 g( seed );
 for( auto & t : f_T )
  for( auto & w : t )
   w = g();
 f_Z = f_T[ 4 ][ 0 ] ^ f_T[ 5 ][ 0 ] ^ f_T[ 6 ][ 0 ] ^ f_T[ 7 ][ 0 ];
 }

inline std::uint64_t TabulationHash::operator()( std::uint64_t x ) const
{
 const std::uint64_t h = f_T[ 0 ][ x & 0xFF ] ^ f_T[ 1 ][ ( x >> 8 ) & 0xFF ] ^
			 f_T[ 2 ][ ( x >> 16 ) & 0xFF ] ^
			 f_T[ 3 ][ ( x >> 24 ) & 0xFF ];
 const std::uint64_t y = x >> 32;
 if( y == 0 )  // the 4 high bytes zero, their words f_Z
  return( h ^ f_Z );
 return( h ^ f_T[ 4 ][ y & 0xFF ] ^ f_T[ 5 ][ ( y >> 8 ) & 0xFF ] ^
	  f_T[ 6 ][ ( y >> 16 ) & 0xFF ] ^ f_T[ 7 ][ y >> 24 ] );
 }

inline std::size_t TabulationHash::place( std::uint64_t x ,
					  std::size_t m ) const
{
 ADS_PRE( ( m > 0 ) && ( ( m & ( m - 1 ) ) == 0 ) );
 const int d = std::countr_zero( std::uint64_t( m ) );
 const std::size_t r =
   d == 0 ? 0 : std::size_t( ( *this )( x ) >> ( 64 - d ) );
 ADS_POST( r < m );
 return( r );
 }

/*--------------------------------------------------------------------------*/

}  // end( namespace ADS )

/*--------------------------------------------------------------------------*/
/*----------------------- End File RandomHashing.tpp -----------------------*/
/*--------------------------------------------------------------------------*/
