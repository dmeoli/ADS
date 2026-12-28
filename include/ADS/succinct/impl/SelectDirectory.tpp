/*--------------------------------------------------------------------------*/
/*------------------------ File SelectDirectory.tpp ------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * The functions of SelectDirectory.h, with their contracts.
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

inline SelectDirectory::SelectDirectory( BitVector b , Selects s )
    : f_b( std::move( b ) )
{
 f_has[ 1 ] = ( s == Selects::ONES ) || ( s == Selects::BOTH );
 f_has[ 0 ] = ( s == Selects::ZEROS ) || ( s == Selects::BOTH );
 build();
 }

inline void SelectDirectory::build( void )
{
 constexpr std::size_t G = std::size_t( 1 ) << kGroupLog;
 const std::size_t n = f_b.size() , nw = ( n + 63 ) / 64;
 const Word * const W = f_b.words().data();
 // in one pass on the words, the 1s and the place of the first bit b of
 // each group of each value asked
 std::vector< std::size_t > g[ 2 ];
 std::size_t c[ 2 ] = { 0 , 0 } , next[ 2 ] = { 0 , 0 };
 for( const bool v : { false , true } )
  if( f_has[ v ] )
   g[ v ].reserve( n / ( 2 * G ) + 2 );
 auto sample = [ & ]( std::size_t w , Word x , bool v ) {
  const std::size_t k = std::size_t( std::popcount( x ) );
  if( f_has[ v ] )
   for( ; next[ v ] < c[ v ] + k ; next[ v ] += G )
    g[ v ].push_back(
      64 * w + std::size_t( selectInWord( x , int( next[ v ] - c[ v ] ) ) ) );
  c[ v ] += k;
  };
 for( std::size_t w = 0 ; w < nw ; ++w ) {
  const Word x = W[ w ];
  sample( w , x , true );
  // the 0s of the last word only up to the size
  sample( w ,
	  ( w + 1 < nw ) || ( n % 64 == 0 )
	    ? ~x
	    : ~x & detail::lowMask( int( n % 64 ) ) ,
	  false );
  }
 f_ones = c[ 1 ];
 for( const bool v : { false , true } ) {
  f_inv[ v ] = Inventory();
  if( f_has[ v ] && ( c[ v ] > 0 ) ) {
   // one past the last bit v, which closes the last group
   std::size_t w = nw;
   Word x = 0;
   while( x == 0 ) {
    --w;
    x = v ? W[ w ] : ~W[ w ];
    if( ( w + 1 == nw ) && ( n % 64 != 0 ) )
     x &= detail::lowMask( int( n % 64 ) );
    }
   g[ v ].push_back( 64 * w + std::size_t( 64 - std::countl_zero( x ) ) );
   layout( v , g[ v ] , c[ v ] );
   }
  }
 }

inline void SelectDirectory::layout( bool b ,
				     const std::vector< std::size_t > & g ,
				     std::size_t total )
{
 Inventory & I = f_inv[ b ];
 const Word * const W = f_b.words().data();
 constexpr std::size_t G = std::size_t( 1 ) << kGroupLog;
 constexpr std::size_t S = std::size_t( 1 ) << kSpanLog;
 const std::size_t groups = g.size() - 1 , blocks = ( groups + 15 ) / 16;
 I.entry.assign( kEntry * blocks , 0 );
 for( std::size_t j = 0 ; j < blocks ; ++j ) {
  const std::size_t a = 16 * j , e = std::min( groups , a + 16 );
  Word * const E = I.entry.data() + kEntry * j;
  if( g[ e ] - g[ a ] <= S ) {  // 16 offsets below 2^16
   E[ 0 ] = Word( g[ a ] );
   for( std::size_t t = a ; t < e ; ++t )
    E[ 1 + ( t - a ) / 4 ] |= Word( g[ t ] - g[ a ] )
			      << ( 16 * ( ( t - a ) % 4 ) );
   continue;
   }
  // a sparse block: the places of its groups in full, and those of the
  // bits b of each sparse group
  E[ 0 ] = kFlag | Word( I.group.size() / 16 );
  for( std::size_t t = a ; t < a + 16 ; ++t ) {
   if( ( t >= e ) || ( g[ t + 1 ] - g[ t ] <= S ) ) {
    I.group.push_back( t < e ? Word( g[ t ] ) : 0 );
    continue;
    }
   I.group.push_back( kFlag | Word( I.exact.size() / G ) );
   const std::size_t q = std::min( G , total - G * t );  // its bits b
   std::size_t w = g[ t ] / 64;
   Word x = ( b ? W[ w ] : ~W[ w ] ) & ( ~Word( 0 ) << ( g[ t ] % 64 ) );
   for( std::size_t h = 0 ; h < q ; ++h ) {
    while( x == 0 )
     x = b ? W[ ++w ] : ~W[ ++w ];
    I.exact.push_back( Word( 64 * w + std::size_t( std::countr_zero( x ) ) ) );
    x &= x - 1;
    }
   I.exact.resize( I.exact.size() + G - q , 0 );
   }
  }
 }

template< bool B >
ADS_ALWAYS_INLINE std::size_t SelectDirectory::select( std::size_t r ) const
{
 const Inventory & I = f_inv[ B ];
 const Word * const E = I.entry.data() + kEntry * ( r >> kBlockLog );
 const std::size_t t = ( r >> kGroupLog ) & 15;
 std::size_t p;
 if( ( E[ 0 ] & kFlag ) == 0 ) [[likely]]
  p = std::size_t( E[ 0 ] +
		   ( ( E[ 1 + t / 4 ] >> ( 16 * ( t % 4 ) ) ) & 0xFFFF ) );
 else {
  const Word q = I.group[ 16 * std::size_t( E[ 0 ] & ~kFlag ) + t ];
  if( q & kFlag )
   return( std::size_t(
     I.exact[ ( std::size_t( q & ~kFlag ) << kGroupLog ) +
	      ( r & ( ( std::size_t( 1 ) << kGroupLog ) - 1 ) ) ] ) );
  p = std::size_t( q );
  }
 // the bits b to skip from the first of the group, word by word
 std::size_t k = r & ( ( std::size_t( 1 ) << kGroupLog ) - 1 );
 const Word * const W = f_b.words().data();
 std::size_t w = p / 64;
 Word x = ( B ? W[ w ] : ~W[ w ] ) & ( ~Word( 0 ) << ( p % 64 ) );
 for( ; ; ) {
  const std::size_t c = std::size_t( std::popcount( x ) );
  if( k < c )
   break;
  k -= c;
  ++w;
  x = B ? W[ w ] : ~W[ w ];
  }
 return( 64 * w + std::size_t( selectInWord( x , int( k ) ) ) );
 }

inline std::size_t SelectDirectory::select1( std::size_t k ) const
{
 ADS_PRE( ( k >= 1 ) && ( k <= f_ones ) && f_has[ 1 ] );
 const std::size_t p = select< true >( k - 1 );
 ADS_POST( f_b[ p ] );
 return( p );
 }

inline std::size_t SelectDirectory::select0( std::size_t k ) const
{
 ADS_PRE( ( k >= 1 ) && ( k <= zeros() ) && f_has[ 0 ] );
 const std::size_t p = select< false >( k - 1 );
 ADS_POST( ! f_b[ p ] );
 return( p );
 }

inline std::size_t SelectDirectory::directoryBits( void ) const
{
 std::size_t s = 0;
 for( const Inventory & I : f_inv )
  s += 64 * ( I.entry.size() + I.group.size() + I.exact.size() );
 return( s );
 }

/*--------------------------------------------------------------------------*/

template< class A >
inline void SelectDirectory::persist( A & a )
{
 a( f_b , f_has );
 if constexpr( A::loading ) {
  build();
  }
 }

inline bool SelectDirectory::persistAudit( void ) const
{
 return( ADS::persistAudit( f_b ) );
 }

/*--------------------------------------------------------------------------*/

}  // end( namespace ADS )

/*--------------------------------------------------------------------------*/
/*---------------------- End File SelectDirectory.tpp ----------------------*/
/*--------------------------------------------------------------------------*/
