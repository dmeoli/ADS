/*--------------------------------------------------------------------------*/
/*------------------------ File BurrowsWheeler.tpp -------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * The functions of BurrowsWheeler.h, with their contracts.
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

/// the suffix array of s$, $ smaller than every symbol: SA[ 0 ] = n, the
/// suffix $, followed by the suffix array of s, since a suffix that is a
/// prefix of another is the smaller in both orders; the suffix array of s is
/// that of the engineered SA-IS of SuffixSorting.h, of 32 bits below
/// wideFrom bytes [see bwtWideFrom] and of 64 bits beyond, with the row 0 of
/// the $ by the arithmetic of the indices, and no shift of the array; it is
/// the one suffix array of the indexes of the transform
class SentinelSuffixArray
{
 public:
 explicit SentinelSuffixArray( std::string_view s ,
			       std::size_t wideFrom = bwtWideFrom )
     : f_n( s.size() ) {
  if( f_n < std::min( wideFrom , bwtWideFrom ) )  // 32 bits fit
   f_narrow = suffixArray< std::uint32_t >( s );
  else
   f_wide = suffixArray< std::uint64_t >( s );
  }

 /// the entry of the row i, n for the row 0
 [[nodiscard]] std::size_t operator[]( std::size_t i ) const {
  if( i == 0 ) [[unlikely]]
   return( f_n );
  return( f_wide.empty() ? std::size_t( f_narrow[ i - 1 ] )
			  : std::size_t( f_wide[ i - 1 ] ) );
  }

 /// the rows, n + 1
 [[nodiscard]] std::size_t size( void ) const { return( f_n + 1 ); }

 private:
 std::size_t f_n;
 std::vector< std::uint32_t > f_narrow;
 std::vector< std::uint64_t > f_wide;
 };

/// the symbol of the row i of the last column of the matrix of s$, from
/// the suffix array sa of s$ [see SentinelSuffixArray]: 0 for the $, the
/// byte + 1 otherwise
template< class SA >
inline std::uint32_t lastSymbol( const SA & sa , std::string_view s ,
				 std::size_t i )
{
 return(
   sa[ i ] == 0
     ? 0u
     : std::uint32_t( static_cast< unsigned char >( s[ sa[ i ] - 1 ] ) ) + 1 );
 }

/// the places of the rows [ first , last ) of the suffix array of a text
/// of n symbols, each by place( r ), in increasing order; each is an
/// occurrence of P, extract( p , q ) the symbols [ p , q ) of the text
/// (audit): the locate of an FM-index on its sampled suffix array
template< class F , class X >
ADS_LEVEL_TAG inline std::vector< std::size_t > sortedPlaces(
  std::size_t first , std::size_t last , [[maybe_unused]] std::string_view P ,
  [[maybe_unused]] std::size_t n , F && place , [[maybe_unused]] X && extract )
{
 std::vector< std::size_t > R;
 R.reserve( last - first );
 for( std::size_t r = first ; r < last ; ++r )
  R.push_back( place( r ) );
 std::sort( R.begin() , R.end() );
 ADS_AUDIT( std::all_of( R.begin() , R.end() , [ & ]( std::size_t p ) {
  return( ( p + P.size() <= n ) && ( extract( p , p + P.size() ) == P ) );
  } ) );
 return( R );
 }

/// the 256 bytes in their order
inline std::string allBytes( void )
{
 std::string a( 256 , '\0' );
 for( std::size_t c = 0 ; c < 256 ; ++c )
  a[ c ] = static_cast< char >( c );
 return( a );
 }

/// the alphabet has distinct symbols
inline bool distinctSymbols( std::string_view alphabet )
{
 std::vector< bool > seen( 256 , false );
 for( char c : alphabet ) {
  const auto u = static_cast< unsigned char >( c );
  if( seen[ u ] )
   return( false );
  seen[ u ] = true;
  }
 return( true );
 }

}  // end( namespace detail )

inline BWT bwt( std::string_view s , std::size_t wideFrom )
{
 const std::size_t n = s.size();
 BWT b{ std::string() , 0 };
 if( n == 0 )
  return( b );
#if ADS_BWT_LIBSAIS
 // the column and the row of the $ as libsais writes them: the row 0 is
 // $s, and the result is the row of the $, from 1 (the error is that of an
 // allocation, the arguments being valid)
 b.last.resize( n );
 const auto * const t = reinterpret_cast< const std::uint8_t * >( s.data() );
 auto * const U = reinterpret_cast< std::uint8_t * >( b.last.data() );
 if( n < std::min( wideFrom , bwtWideFrom ) ) {  // 32 bits fit
  const auto A = std::make_unique_for_overwrite< std::int32_t[] >( n );
  const std::int32_t r =
    libsais_bwt( t , U , A.get() , std::int32_t( n ) , 0 , nullptr );
  if( r < 0 )
   throw( std::bad_alloc() );
  b.primary = std::size_t( r );
  }
 else {
  const auto A = std::make_unique_for_overwrite< std::int64_t[] >( n );
  const std::int64_t r =
    libsais64_bwt( t , U , A.get() , std::int64_t( n ) , 0 , nullptr );
  if( r < 0 )
   throw( std::bad_alloc() );
  b.primary = std::size_t( r );
  }
#else
 // the row 0 is $s, which ends with s[ n - 1 ]; the row i + 1 is the
 // suffix SA[ i ] of s, whose symbol before it is read D rows ahead
 const auto fill = [ & ]( const auto & SA ) {
  constexpr std::size_t D = 32;
  b.last.resize( n );
  char * const L = b.last.data();
  L[ 0 ] = s[ n - 1 ];
  std::size_t k = 1;
  for( std::size_t i = 0 ; i < n ; ++i ) {
   if( i + D < n )
    detail::prefetchLine( s.data() +
			  ( std::max< std::size_t >( SA[ i + D ] , 1 ) - 1 ) );
   if( const std::size_t j = SA[ i ]; j == 0 )
    b.primary = i + 1;
   else
    L[ k++ ] = s[ j - 1 ];
   }
  };
 if( n < std::min( wideFrom , bwtWideFrom ) )  // 32 bits fit
  fill( suffixArray< std::uint32_t >( s ) );
 else
  fill( suffixArray< std::uint64_t >( s ) );
#endif
 ADS_AUDIT( inverseBwt( b ) == s );
 return( b );
 }

inline std::vector< std::size_t > lfMapping( const BWT & b )
{
 const std::size_t n = b.last.size();
 ADS_REQUIRE_INPUT( ( n == 0 ) ? ( b.primary == 0 )
			       : ( ( b.primary >= 1 ) && ( b.primary <= n ) ) ,
		    "the primary index of a BWT" );
 // the symbol of row i of L, 0 for the $ and the byte + 1 otherwise
 auto sym = [ & ]( std::size_t i ) -> std::size_t {
  if( i == b.primary )
   return( 0 );
  return( std::size_t( static_cast< unsigned char >(
	     b.last[ i < b.primary ? i : i - 1 ] ) ) +
	   1 );
  };
 std::vector< std::size_t > C( 258 , 0 ) , LF( n + 1 );
 for( std::size_t i = 0 ; i <= n ; ++i )
  ++C[ sym( i ) + 1 ];
 for( std::size_t c = 1 ; c < C.size() ; ++c )
  C[ c ] += C[ c - 1 ];
 for( std::size_t i = 0 ; i <= n ; ++i )
  LF[ i ] = C[ sym( i ) ]++;
 return( LF );
 }

inline std::string inverseBwt( const BWT & b )
{
 const auto LF = lfMapping( b );
 const std::size_t n = b.last.size();
 std::string s( n , '\0' );
 std::size_t k = 0;  // the row $s
 for( std::size_t i = n ; i-- > 0 ; ) {
  ADS_REQUIRE_INPUT( k != b.primary , "a BWT of more than one cycle" );
  s[ i ] = b.last[ k < b.primary ? k : k - 1 ];
  k = LF[ k ];
  }
 ADS_REQUIRE_INPUT( k == b.primary , "a BWT of more than one cycle" );
 return( s );
 }

inline std::vector< std::uint8_t > moveToFront( std::string_view s ,
						std::string_view alphabet )
{
 ADS_PRE( detail::distinctSymbols( alphabet ) );
 std::string L( alphabet );
 std::vector< std::uint8_t > x;
 x.reserve( s.size() );
 for( char c : s ) {
  const std::size_t p = L.find( c );
  ADS_PRE( p != std::string::npos );
  x.push_back( std::uint8_t( p ) );
  std::rotate( L.begin() , L.begin() + std::ptrdiff_t( p ) ,
	       L.begin() + std::ptrdiff_t( p ) + 1 );
  }
 ADS_AUDIT( inverseMoveToFront( x , alphabet ) == s );
 return( x );
 }

inline std::vector< std::uint8_t > moveToFront( std::string_view s )
{
 return( moveToFront( s , detail::allBytes() ) );
 }

inline std::string inverseMoveToFront( const std::vector< std::uint8_t > & x ,
				       std::string_view alphabet )
{
 ADS_PRE( detail::distinctSymbols( alphabet ) );
 std::string L( alphabet ) , s;
 s.reserve( x.size() );
 for( std::uint8_t p : x ) {
  ADS_REQUIRE_INPUT( p < L.size() , "a place of move-to-front" );
  s += L[ p ];
  std::rotate( L.begin() , L.begin() + p , L.begin() + p + 1 );
  }
 return( s );
 }

inline std::string
inverseMoveToFront( const std::vector< std::uint8_t > & x )
{
 return( inverseMoveToFront( x , detail::allBytes() ) );
 }

inline std::vector< std::pair< std::size_t , char > >
runLengthEncode( std::string_view s )
{
 std::vector< std::pair< std::size_t , char > > R;
 for( std::size_t i = 0 ; i < s.size() ; ) {
  std::size_t j = i;
  while( ( j < s.size() ) && ( s[ j ] == s[ i ] ) )
   ++j;
  R.push_back( std::pair( j - i , s[ i ] ) );
  i = j;
  }
 ADS_AUDIT( runLengthDecode( R ) == s );
 return( R );
 }

inline std::string
runLengthDecode( const std::vector< std::pair< std::size_t , char > > & R )
{
 std::string s;
 for( const auto & [ l , c ] : R ) {
  ADS_REQUIRE_INPUT( l > 0 , "a run of length 0" );
  s.append( l , c );
  }
 return( s );
 }

inline std::vector< std::uint32_t >
zeroRunEncode( const std::vector< std::uint8_t > & x )
{
 std::vector< std::uint32_t > y;
 for( std::size_t i = 0 ; i < x.size() ; ) {
  if( x[ i ] != 0 ) {
   y.push_back( std::uint32_t( x[ i++ ] ) + 1 );
   continue;
   }
  std::size_t j = i;
  while( ( j < x.size() ) && ( x[ j ] == 0 ) )
   ++j;
  const std::uint64_t v = std::uint64_t( j - i ) + 1;  // the code of Wheeler
  for( int b = int( std::bit_width( v ) ) - 2 ; b >= 0 ; --b )
   y.push_back( std::uint32_t( ( v >> b ) & 1u ) );
  i = j;
  }
 ADS_AUDIT( zeroRunDecode( y ) == x );
 return( y );
 }

namespace detail
{

/// zeroRunDecode() of y, of at most m bytes
inline std::vector< std::uint8_t >
zeroRunDecode( const std::vector< std::uint32_t > & y , std::size_t m )
{
 std::vector< std::uint8_t > x;
 for( std::size_t i = 0 ; i < y.size() ; ) {
  ADS_REQUIRE_INPUT( y[ i ] <= 256 , "a symbol of the zero runs" );
  if( y[ i ] >= 2 ) {
   ADS_REQUIRE_INPUT( x.size() < m , "the zero runs past their length" );
   x.push_back( std::uint8_t( y[ i++ ] - 1 ) );
   continue;
   }
  // the leading 1 and at most 63 digits, so that v does not wrap
  std::uint64_t v = 1;
  for( int k = 0 ; ( i < y.size() ) && ( y[ i ] < 2 ) ; ++i , ++k ) {
   ADS_REQUIRE_INPUT( k < 63 , "a zero run of 64 digits" );
   v = 2 * v + y[ i ];
   }
  ADS_REQUIRE_INPUT( v - 1 <= m - x.size() ,
		     "the zero runs past their length" );
  x.insert( x.end() , std::size_t( v - 1 ) , std::uint8_t( 0 ) );
  }
 return( x );
 }

}  // end( namespace detail )

inline std::vector< std::uint8_t >
zeroRunDecode( const std::vector< std::uint32_t > & y )
{
 return(
   detail::zeroRunDecode( y , std::vector< std::uint8_t >().max_size() ) );
 }

inline std::vector< std::uint8_t > bzipCompress( std::string_view s ,
						 std::size_t block )
{
 ADS_PRE( block > 0 );
 constexpr int maxLength = 20 , lengthBits = 5;
 PackedBitWriter W;
 W.put( std::uint64_t( s.size() ) , 64 );
 for( std::size_t start = 0 ; start < s.size() ; start += block ) {
  const auto t = s.substr( start , block );
  const BWT b = bwt( t );
  const auto y = zeroRunEncode( moveToFront( b.last ) );
  std::map< std::uint32_t , std::uint64_t > freq;
  for( std::uint32_t v : y )
   ++freq[ v ];
  const CanonicalHuffman< std::uint32_t > H(
    limitedLengths( freq , maxLength ) );
  W.put( std::uint64_t( t.size() ) , 64 );
  W.put( std::uint64_t( b.primary ) , 64 );
  W.put( std::uint64_t( y.size() ) , 64 );
  for( std::uint32_t c = 0 ; c <= 256 ; ++c ) {  // the preamble
   const auto it = H.lengths().find( c );
   W.put( std::uint64_t( it == H.lengths().end() ? 0 : it->second ) ,
	  lengthBits );
   }
  for( std::uint32_t v : y )
   H.encode( v , W );
  }
 ADS_AUDIT( bzipDecompress( W.bytes() ) == s );
 return( W.bytes() );
 }

inline std::string bzipDecompress( std::span< const std::uint8_t > code )
{
 constexpr int lengthBits = 5;
 PackedBitReader R( code );
 const std::uint64_t n = R.get( 64 );
 std::string s;
 while( s.size() < n ) {
  const std::size_t m = std::size_t( R.get( 64 ) );
  const std::size_t primary = std::size_t( R.get( 64 ) );
  const std::size_t k = std::size_t( R.get( 64 ) );
  std::map< std::uint32_t , int > len;
  std::uint64_t kraft = 0;  // the sum of 2^( 31 - l ), l < 2^5
  for( std::uint32_t c = 0 ; c <= 256 ; ++c )
   if( const int l = int( R.get( lengthBits ) ); l > 0 ) {
    len[ c ] = l;
    kraft += std::uint64_t( 1 ) << ( 31 - l );
    }
  // a block within the text and the code, every symbol of a bit at least,
  // and lengths of a prefix code
  ADS_REQUIRE_INPUT( ( R.position() <= R.size() ) && ( m > 0 ) &&
		       ( m <= n - s.size() ) &&
		       ( k <= R.size() - R.position() ) && ! len.empty() &&
		       ( kraft <= ( std::uint64_t( 1 ) << 31 ) ) ,
		     "a block of bzip" );
  const CanonicalHuffman< std::uint32_t > H( len );
  std::vector< std::uint32_t > y;
  y.reserve( k );
  for( std::size_t i = 0 ; i < k ; ++i )
   y.push_back( H.decode( R ) );
  const BWT b{ inverseMoveToFront( detail::zeroRunDecode( y , m ) ) ,
	       primary };
  ADS_REQUIRE_INPUT( b.last.size() == m , "a block of bzip" );
  s += inverseBwt( b );
  }
 ADS_REQUIRE_INPUT( R.position() <= R.size() , "the end of bzip" );
 return( s );
 }

/*--------------------------------------------------------------------------*/

}  // end( namespace ADS )

/*--------------------------------------------------------------------------*/
/*---------------------- End File BurrowsWheeler.tpp -----------------------*/
/*--------------------------------------------------------------------------*/
