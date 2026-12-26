/*--------------------------------------------------------------------------*/
/*--------------------------- File FastHash.tpp ----------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * The hash functions of FastHash.h, with their contracts.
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

/// a function never inlined, the rare path of a long string
#define ADS_HASH_NOINLINE ADS_NOINLINE

namespace ADS
{

namespace detail
{
ADS_ABI_BEGIN

/// the constants of the hashes, the first words of the hexadecimal digits
/// of pi after the point
inline constexpr std::uint64_t kHashK[ 7 ] = {
 0x243F6A8885A308D3ULL , 0x13198A2E03707344ULL , 0xA4093822299F31D0ULL ,
 0x082EFA98EC4E6C89ULL , 0x452821E638D01377ULL , 0xBE5466CF34E90C6CULL ,
 0xC0AC29B7C97C50DDULL
 };

/// the word of 8 bytes from p, little-endian on every system, so that the
/// hash of a string is the same on every system
[[nodiscard]] ADS_ALWAYS_INLINE std::uint64_t
read64( const unsigned char * p )
{
 std::uint64_t w;
 std::memcpy( &w , p , 8 );
 if constexpr( std::endian::native == std::endian::big )
  w = byteSwap( w );
 return( w );
 }

/// the word of 4 bytes from p, little-endian on every system
[[nodiscard]] ADS_ALWAYS_INLINE std::uint64_t
read32( const unsigned char * p )
{
 std::uint32_t w;
 std::memcpy( &w , p , 4 );
 if constexpr( std::endian::native == std::endian::big )
  w = std::uint32_t( byteSwap( w ) >> 32 );
 return( w );
 }

/// the words of the stripes of the long strings, the outputs of
/// SplitMix64 from the first word of kHashK
inline constexpr auto kStripeK = []( void )
{
 std::array< std::uint64_t , 32 > k{};
 std::uint64_t x = kHashK[ 0 ];
 for( auto & w : k ) {
  x += 0x9E3779B97F4A7C15ULL;
  std::uint64_t z = x;
  z = ( z ^ ( z >> 30 ) ) * 0xBF58476D1CE4E5B9ULL;
  z = ( z ^ ( z >> 27 ) ) * 0x94D049BB133111EBULL;
  w = z ^ ( z >> 31 );
  }
 return( k );
 }();

/// the word XORed with a seed before SplitMix64 draws its key from it,
/// so that the key of a seed is not the stream of SplitMix64 from it
inline constexpr std::uint64_t kKeyDomain = 0x6A09E667F3BCC908ULL;

ADS_ABI_END
}  // end( namespace detail )

ADS_ABI_BEGIN

/*--------------------------------------------------------------------------*/

constexpr HashKey::HashKey( std::uint64_t s ) : k
{} , t{} {
 SplitMix64 g( s ^ detail::kKeyDomain );
 for( auto & w : k )
  w = g();
 for( auto & w : t )
  w = g();
 }

constexpr HashKey HashKey::published( void )
{
 HashKey K( 0 );  // every word is written below
 for( int i = 0 ; i < 7 ; ++i )
  K.k[ i ] = detail::kHashK[ i ];
 for( int i = 0 ; i < 32 ; ++i )
  K.t[ i ] = detail::kStripeK[ std::size_t( i ) ];
 return( K );
 }

ADS_ABI_END

namespace detail
{
ADS_ABI_BEGIN

/// the published key, the constants of the free hashBytes()
inline constexpr HashKey kPublishedKey = HashKey::published();

inline const HashKey & processHashKey( std::uint64_t s )
{
 thread_local std::uint64_t seed = s;
 thread_local HashKey key( s );
 if( seed != s ) {
  key = HashKey( s );
  seed = s;
  }
 return( key );
 }

ADS_ABI_END
}  // end( namespace detail )

ADS_ABI_BEGIN

/*--------------------------------------------------------------------------*/

constexpr Product128 product128( std::uint64_t a , std::uint64_t b )
{
 std::uint64_t hi = 0;
 const std::uint64_t lo = detail::wideProduct( a , b , hi );
 return( Product128{ lo , hi } );
 }

constexpr std::uint64_t foldedProduct( std::uint64_t a , std::uint64_t b )
{
 const Product128 p = product128( a , b );
 return( p.lo ^ p.hi );
 }

constexpr std::uint64_t hashWord( std::uint64_t x , std::uint64_t seed )
{
 return( foldedProduct( x , seed ^ detail::kHashK[ 1 ] ) );
 }

ADS_ABI_END

namespace detail
{
ADS_ABI_BEGIN

/// the mixed product: the product \f$ a b \f$ on 128 bits, its low half
/// XOR \f$ c \f$ and its high half XOR \f$ d \f$ folded by a second
/// product, the two steps of wyhash and rapidhash, so that a difference of
/// \f$ a \f$ or \f$ b \f$ in any bit reaches every bit of the result (one
/// folded product is close to linear in a factor, and the hashes of the
/// keys that differ in some bits only lie on a lattice)
[[nodiscard]] ADS_ALWAYS_INLINE constexpr std::uint64_t
mixedProduct( std::uint64_t a , std::uint64_t b , std::uint64_t c ,
	      std::uint64_t d )
{
 const Product128 p = product128( a , b );
 return( foldedProduct( p.lo ^ c , p.hi ^ d ) );
 }

/// the last product of a hash of a string, of the factors a and b: mixed
/// by the words 5 and 6 of the key K if kMixed (the keyed hashes, since
/// 0.2.0), folded otherwise (the published ones, those of 0.1.0)
template< bool kMixed >
[[nodiscard]] ADS_ALWAYS_INLINE constexpr std::uint64_t
lastProduct( std::uint64_t a , std::uint64_t b , const HashKey & K )
{
 if constexpr( kMixed )
  return( mixedProduct( a , b , K.k[ 5 ] , K.k[ 6 ] ) );
 else
  return( foldedProduct( a , b ) );
 }

/// the 8 lanes of the stripes of 64 bytes: each adds the product of the
/// two halves of its word XOR a word of the key (kStripeK in the published
/// one), and its word to the
/// other lane of its pair ( 2 i , 2 i + 1 ), which a processor with
/// vectors of 4 or 8 words does by one product of 32 bits per lane; the
/// words go to a sum of their own, added across the pairs only before a
/// scrambling and at the end, so that a stripe moves no word across its
/// lanes. Every 16 stripes a lane is scrambled by a shift, an XOR and a
/// product. The kernel of Highway [see Simd.h] gives the same words as
/// these scalar operations, so that the hash does not depend on the
/// instructions of the machine
struct Lanes
{
 std::uint64_t a[ 8 ] , d[ 8 ];  ///< the lanes and the sums of the words
 const std::uint64_t * K;       ///< the 32 words of the key

 Lanes( std::uint64_t seed , const std::uint64_t * k ) : K( k ) {
  for( int i = 0 ; i < 8 ; ++i ) {
   a[ i ] = K[ i ] ^ seed;
   d[ i ] = 0;
   }
  }

 void stripe( const unsigned char * p , int t ) {
  for( int i = 0 ; i < 8 ; ++i ) {
   const std::uint64_t w = read64( p + 8 * i ) , x = w ^ K[ i + t ];
   d[ i ] += w;
   a[ i ] += ( x & 0xFFFFFFFFULL ) * ( x >> 32 );
   }
  }

 void flush( void ) {
  for( int i = 0 ; i < 8 ; ++i ) {
   a[ i ] += d[ i ^ 1 ];
   d[ i ^ 1 ] = 0;
   }
  }

 void scramble( void ) {
  flush();
  for( int i = 0 ; i < 8 ; ++i )
   a[ i ] = ( a[ i ] ^ ( a[ i ] >> 47 ) ^ K[ 16 + i ] ) * 0x9E3779B1ULL;
  }

 void store( std::uint64_t * w ) {
  flush();
  for( int i = 0 ; i < 8 ; ++i )
   w[ i ] = a[ i ];
  }
 };

/// the hashes of the strings of more than 64 bytes, out of line, under
/// the seed and the key K
struct LongHash
{

 /// the hash of more than 64 bytes, its last product mixed if kMixed
 template< bool kMixed >
 ADS_HASH_NOINLINE static std::uint64_t
 hash( const unsigned char * s , std::size_t n , std::uint64_t seed ,
       const HashKey & K ) {
  const unsigned char * e = s + n;  // the end
  if( n > 256 )
   return( stripes( s , n , seed , K ) );
  const std::uint64_t * k = K.k;
  std::uint64_t g = seed ^ k[ 0 ];
  if( n > 96 ) {  // 6 states, 6 products at once
   std::uint64_t g1 = g , g2 = g , g3 = g , g4 = g , g5 = g;
   do {
    g = foldedProduct( read64( s ) ^ k[ 1 ] , read64( s + 8 ) ^ g );
    g1 = foldedProduct( read64( s + 16 ) ^ k[ 2 ] , read64( s + 24 ) ^ g1 );
    g2 = foldedProduct( read64( s + 32 ) ^ k[ 3 ] , read64( s + 40 ) ^ g2 );
    g3 = foldedProduct( read64( s + 48 ) ^ k[ 4 ] , read64( s + 56 ) ^ g3 );
    g4 = foldedProduct( read64( s + 64 ) ^ k[ 5 ] , read64( s + 72 ) ^ g4 );
    g5 = foldedProduct( read64( s + 80 ) ^ k[ 6 ] , read64( s + 88 ) ^ g5 );
    s += 96;
    } while( e - s > 96 );
   g ^= g1 ^ g2 ^ g3 ^ g4 ^ g5;
   }
  while( e - s > 16 ) {  // the last 16 bytes are left
   g = foldedProduct( read64( s ) ^ k[ 1 ] , read64( s + 8 ) ^ g );
   s += 16;
   }
  return( lastProduct< kMixed >( read64( e - 16 ) ^ k[ 1 ] ,
				  read64( e - 8 ) ^ n ^ g , K ) );
  }

 /// the hash of more than 256 bytes by stripes of 64 bytes
 ADS_HASH_NOINLINE static std::uint64_t stripes( const unsigned char * s ,
						 std::size_t n ,
						 std::uint64_t seed ,
						 const HashKey & K ) {
  std::uint64_t a[ 8 ];
#if ADS_SIMD
  // the lanes by the kernel of Highway [see Simd.h], which loads the words
  // in the byte order of the machine: on a big-endian one by the scalar
  // code, which reads them little-endian, so that the hash is the same
  if constexpr( std::endian::native == std::endian::little )
   simd::hashStripes( s , n , seed , K.t , a );
  else
   lanes( s , n , seed , K.t , a );
#else
  lanes( s , n , seed , K.t , a );
#endif
  const std::uint64_t * k = K.k;
  std::uint64_t h = ( seed ^ k[ 0 ] ) + n * k[ 1 ];
  for( int i = 0 ; i < 8 ; i += 2 )
   h += foldedProduct( a[ i ] ^ K.t[ 24 + i ] , a[ i + 1 ] ^ K.t[ 25 + i ] );
  return( foldedProduct( h ^ k[ 2 ] , ( h >> 32 ) ^ k[ 3 ] ) );
  }

 /// the 8 lanes of the stripes of the n > 64 bytes from s into a, by the
 /// scalar operations
 static void lanes( const unsigned char * s , std::size_t n ,
		    std::uint64_t seed ,
		    const std::uint64_t * t , std::uint64_t * a ) {
  Lanes L( seed , t );
  const std::size_t m = ( n - 1 ) / 64;  // the stripes, the last apart
  std::size_t j = 0;
  for( ; j + 16 <= m ; j += 16 ) {  // blocks of 1 KB
   for( int t = 0 ; t < 16 ; ++t ) {
    ADS::detail::prefetchLine( s + 64 * ( j + std::size_t( t ) ) + 384 );
    L.stripe( s + 64 * ( j + std::size_t( t ) ) , t );
    }
   L.scramble();
   }
  for( int t = 0 ; j + std::size_t( t ) < m ; ++t )
   L.stripe( s + 64 * ( j + std::size_t( t ) ) , t );
  L.stripe( s + n - 64 , 16 );  // the last 64 bytes
  L.store( a );
  }

 };  // end( struct LongHash )

ADS_ABI_END
}  // end( namespace detail )

ADS_ABI_BEGIN

/*--------------------------------------------------------------------------*/

ADS_ABI_END

namespace detail
{
ADS_ABI_BEGIN

/// the hash of the n bytes from s under the seed and the key K, the last
/// product of the paths whose last product takes words of the string
/// mixed if kMixed [see lastProduct()]: up to 8 bytes the word, from 9
/// to 16 the two words,
/// from 17 to 32 the first 16 bytes folded into the factor of the last 16
/// (both products of 0.1.0 XORed otherwise), from 65 to 256 the last 16
/// bytes
template< bool kMixed >
[[nodiscard]] ADS_ALWAYS_INLINE std::uint64_t
hashBytesOf( const unsigned char * s , std::size_t n , std::uint64_t seed ,
	     const HashKey & K )
{
 const std::uint64_t * k = K.k;
 const std::uint64_t h = seed ^ k[ 0 ];
 if( n <= 8 ) {
  // a product in each branch: one shared by the two is compiled by GCC as
  // a product of 128 bits, one more multiplication
  if( n >= 4 ) {
   const std::uint64_t x = ( read32( s ) << 32 ) | read32( s + n - 4 );
   if constexpr( kMixed )
    return( mixedProduct( x ^ h , k[ 1 ] ^ n , k[ 5 ] , k[ 6 ] ) );
   else
    return( foldedProduct( x ^ h , k[ 1 ] ^ n ) );
   }
  const std::uint64_t a = n == 0 ? 0
				 : ( std::uint64_t( s[ 0 ] ) << 48 ) |
				     ( std::uint64_t( s[ n >> 1 ] ) << 24 ) |
				     s[ n - 1 ];
  if constexpr( kMixed )
   return( mixedProduct( a ^ h , k[ 1 ] ^ n , k[ 5 ] , k[ 6 ] ) );
  else
   return( foldedProduct( a ^ h , k[ 1 ] ^ n ) );
  }
 if( n <= 16 )
  return( lastProduct< kMixed >( read64( s ) ^ h ,
				  read64( s + n - 8 ) ^ k[ 1 ] ^ n , K ) );
 if( n <= 32 ) {
  if constexpr( kMixed )  // the first 16 bytes into the last product
   return( mixedProduct(
     read64( s + n - 16 ) ^ k[ 3 ] ,
     read64( s + n - 8 ) ^ h ^ n ^
       foldedProduct( read64( s ) ^ k[ 2 ] , read64( s + 8 ) ^ h ) ,
     k[ 5 ] , k[ 6 ] ) );
  else  // two products at once
   return( foldedProduct( read64( s ) ^ k[ 2 ] , read64( s + 8 ) ^ h ) ^
	    foldedProduct( read64( s + n - 16 ) ^ k[ 3 ] ,
			   read64( s + n - 8 ) ^ h ^ n ) );
  }
 if( n <= 64 ) {  // four products at once
  const unsigned char * e = s + n;
  const std::uint64_t h0 = foldedProduct( read64( s ) ^ k[ 2 ] ,
					  read64( s + 8 ) ^ h ) ,
		      h1 = foldedProduct( read64( s + 16 ) ^ k[ 3 ] ,
					  read64( s + 24 ) ^ h ) ,
		      h2 = foldedProduct( read64( e - 32 ) ^ k[ 4 ] ,
					  read64( e - 24 ) ^ h ) ,
		      h3 = foldedProduct( read64( e - 16 ) ^ k[ 5 ] ,
					  read64( e - 8 ) ^ h ^ n );
  return( foldedProduct( h0 ^ h2 ^ k[ 6 ] , h1 ^ h3 ^ k[ 1 ] ) );
  }
 return( LongHash::hash< kMixed >( s , n , seed , K ) );
 }


ADS_ABI_END
}  // end( namespace detail )

ADS_ABI_BEGIN

inline std::uint64_t hashBytes( const void * p , std::size_t n ,
				std::uint64_t seed , const HashKey & K )
{
 ADS_PRE( ( p != nullptr ) || ( n == 0 ) );
 return( detail::hashBytesOf< true >(
   static_cast< const unsigned char * >( p ) , n , seed , K ) );
 }

inline std::uint64_t hashBytes( const void * p , std::size_t n ,
				std::uint64_t seed )
{
 ADS_PRE( ( p != nullptr ) || ( n == 0 ) );
 return(
   detail::hashBytesOf< false >( static_cast< const unsigned char * >( p ) ,
				 n ,
				 seed , detail::kPublishedKey ) );
 }

/*--------------------------------------------------------------------------*/

template< class T >
 requires( std::is_integral_v< T > || std::is_enum_v< T > ||
	   std::is_pointer_v< T > ||
	   ( std::is_floating_point_v< T > && ( sizeof( T ) <= 8 ) ) )
inline void FastHash< T >::rekey( void )
{
 if( f_keyed ) {  // the words 0, 1, 5 and 6 of HashKey( f_seed )
  SplitMix64 g( f_seed ^ detail::kKeyDomain );
  f_a = g();
  f_b = g();
  g();
  g();
  g();
  f_c = g();
  f_d = g();
  }
 else {  // hashWord( x , f_seed )
  f_a = 0;
  f_b = f_seed ^ detail::kHashK[ 1 ];
  f_c = f_d = 0;
  }
 }

/*--------------------------------------------------------------------------*/

ADS_ABI_END

}  // end( namespace ADS )

/*--------------------------------------------------------------------------*/
/*------------------------- End File FastHash.tpp --------------------------*/
/*--------------------------------------------------------------------------*/
