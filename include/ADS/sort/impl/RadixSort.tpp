/*--------------------------------------------------------------------------*/
/*--------------------------- File RadixSort.tpp ---------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * The sorts of RadixSort.h, with their contracts.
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

template< RadixKey T >
auto radixKey( T x )
{
 using U = std::conditional_t<
   sizeof( T ) == 1 , std::uint8_t ,
   std::conditional_t<
     sizeof( T ) == 2 , std::uint16_t ,
     std::conditional_t< sizeof( T ) <= 4 , std::uint32_t ,
			 std::uint64_t > > >;
 constexpr U sign = U( U( 1 ) << ( 8 * sizeof( T ) - 1 ) );
 if constexpr( std::is_floating_point_v< T > ) {
  const U u = std::bit_cast< U >( x );
  return( U( ( u & sign ) ? ~u : ( u | sign ) ) );
  }
 else if constexpr( std::is_signed_v< T > )
  return( U( U( x ) ^ sign ) );
 else
  return( U( x ) );
 }

template< RadixKey T >
auto orderedBits( T x )
{
 if constexpr( std::is_floating_point_v< T > ) {
  // the key of radixKey(), ~u for a negative u, plus one, i.e., -u: the
  // key of -0 is then that of +0, on the bits, which no option of the
  // floating point arithmetic (e.g., -fno-signed-zeros) may fold, and with
  // one subtraction more than radixKey()
  using U = decltype( radixKey( x ) );
  using S = std::make_signed_t< U >;
  constexpr U sign = U( U( 1 ) << ( 8 * sizeof( U ) - 1 ) );
  const U u = std::bit_cast< U >( x ) ,
	  m = U( S( u ) >> ( 8 * sizeof( U ) - 1 ) );  // all 1 if negative
  return( U( ( u ^ ( m | sign ) ) - m ) );
  }
 else
  return( radixKey( x ) );
 }

namespace detail
{

/// the counts of the bytes D[ 0 .. m ) of the unsigned key( x ) of the
/// items of s[ 0 .. n ) into H, in one sweep; the bytes 0 .. W - 1, all
/// those of H, by constant shifts
template< class T , class K , class N , std::size_t W >
void counts( const T * s , std::size_t n , K & key , const std::size_t * D ,
	     std::size_t m , std::array< std::array< N , 256 > , W > & H )
{
 for( std::size_t t = 0 ; ( t < m ) && ( t < W ) ; ++t )
  H[ t ].fill( 0 );
 if( ( m == W ) && ( D[ W - 1 ] == W - 1 ) )
  for( std::size_t i = 0 ; i < n ; ++i ) {
   const auto k = key( s[ i ] );
   for( std::size_t d = 0 ; d < W ; ++d )
    ++H[ d ][ std::size_t( ( k >> ( 8 * d ) ) & 0xFF ) ];
   }
 else
  for( std::size_t i = 0 ; i < n ; ++i ) {
   const auto k = key( s[ i ] );
   for( std::size_t t = 0 ; t < m ; ++t )
    ++H[ t ][ std::size_t( ( k >> ( 8 * D[ t ] ) ) & 0xFF ) ];
   }
 }

/// one pass of the LSD sort, stable, from s[ 0 .. n ) to d by the byte of
/// the unsigned key( x ) at the shift sh, whose counts are H; the starts
/// of the buckets go to S, if given
template< class T , class K , class N >
void scatter( T * s , T * d , std::size_t n , K & key , int sh , const N * H ,
	      std::size_t * S = nullptr )
{
 std::array< N , 256 > P;  // the next place in each
 N sum = 0;
 for( std::size_t c = 0 ; c < 256 ; ++c ) {
  if( S )
   S[ c ] = sum;
  P[ c ] = sum;
  sum = N( sum + H[ c ] );
  }
 auto byte = [ & ]( const T & x ) {
  return( std::size_t( ( key( x ) >> sh ) & 0xFF ) );
  };
 for( std::size_t i = 0 ; i < n ; ++i )
  d[ P[ byte( s[ i ] ) ]++ ] = std::move( s[ i ] );
 }

/// the LSD sort of s[ 0 .. n ) by the bytes D[ 0 .. m ) of the unsigned
/// key( x ), with r as the room of the passes, which go back and forth
/// between the two, and the one of the two where the items end sorted:
/// one sweep counts all the bytes, those in which the keys do not differ
/// make no pass, and at most 32 items are sorted by insertion, in s
template< class N , class T , class K >
T * lsdPasses( T * s , T * r , std::size_t n , K & key ,
	       const std::size_t * D ,
	       std::size_t m )
{
 using U = std::decay_t< decltype( key( *s ) ) >;
 if( n <= 32 ) {
  for( std::size_t i = 1 ; i < n ; ++i ) {
   T x = std::move( s[ i ] );
   const U k = key( x );
   std::size_t j = i;
   for( ; ( j > 0 ) && ( k < key( s[ j - 1 ] ) ) ; --j )
    s[ j ] = std::move( s[ j - 1 ] );
   s[ j ] = std::move( x );
   }
  return( s );
  }
 std::array< std::array< N , 256 > , sizeof( U ) > H;
 counts( s , n , key , D , m , H );
 const U k0 = key( s[ 0 ] );
 for( std::size_t t = 0 ; t < m ; ++t ) {
  const int sh = int( 8 * D[ t ] );
  const std::size_t c0 = std::size_t( ( k0 >> sh ) & 0xFF );
  if( H[ t ][ c0 ] == n )
   continue;  // all the same byte
  scatter( s , r , n , key , sh , H[ t ].data() );
  std::swap( s , r );
  }
 return( s );
 }

/// the radix sort of s[ 0 .. n ) by the bytes D[ 0 .. m ) of the unsigned
/// key( x ), with r as the room, and the one of the two where the items
/// end sorted: a part larger than the cache, with keys that differ in 3
/// bytes or more, goes first by its top byte into r, and each of its
/// parts is sorted in the same way and moved back to s, if it ends in r;
/// the others go to lsdPasses(), with the narrowest counters that hold n
template< class T , class K >
T * lsdSort( T * s , T * r , std::size_t n , K & key , const std::size_t * D ,
	     std::size_t m )
{
 if( ( m < 3 ) || ( n * sizeof( T ) < ( std::size_t( 1 ) << 20 ) ) ) {
  if( n < ( std::size_t( 1 ) << 31 ) )
   return( lsdPasses< std::uint32_t >( s , r , n , key , D , m ) );
  return( lsdPasses< std::size_t >( s , r , n , key , D , m ) );
  }
 std::array< std::array< std::size_t , 256 > , 1 > H;
 counts( s , n , key , D + m - 1 , 1 , H );
 const int sh = int( 8 * D[ m - 1 ] );
 if( H[ 0 ][ std::size_t( ( key( s[ 0 ] ) >> sh ) & 0xFF ) ] == n )
  return( lsdSort( s , r , n , key , D , m - 1 ) );  // no split there
 std::array< std::size_t , 257 > S;
 scatter( s , r , n , key , sh , H[ 0 ].data() , S.data() );
 S[ 256 ] = n;
 for( std::size_t c = 0 ; c < 256 ; ++c ) {
  const std::size_t lo = S[ c ] , k = S[ c + 1 ] - lo;
  if( k == 0 )
   continue;
  T * const e = lsdSort( r + lo , s + lo , k , key , D , m - 1 );
  if( e != s + lo )
   std::move( e , e + k , s + lo );
  }
 return( s );
 }

/// the LSD sort of A by the unsigned key( x ), through a buffer: a first
/// sweep finds the bytes in which some keys differ, and only those are
/// counted and make a pass; if Exact, i.e., the key tells the item, and
/// the keys differ in one byte alone, a counting sort writes the items
/// back from one of each value, with no buffer and no pass that moves
/// them; the rest goes to lsdSort(), the buffer of trivial items from
/// `ScratchRoom`, whose pages a call before has already faulted in
template< bool Exact , SortStore Store ,
	  class T = std::ranges::range_value_t< std::remove_cvref_t< Store > > ,
	  class K >
void lsd( Store && A , K & key )
{
 using U = std::decay_t< decltype( key( A[ 0 ] ) ) >;
 constexpr std::size_t W = sizeof( U );
 const std::size_t n = A.size();
 if( n < 2 )
  return;
 U any = 0 , all = U( ~U( 0 ) );  // the bits set in some key
 for( const auto & x : A ) {     // and those set in all
  const U k = key( x );
  any |= k;
  all &= k;
  }
 std::array< std::size_t , W > D;  // the bytes that differ
 std::size_t m = 0;
 for( std::size_t d = 0 ; d < W ; ++d )
  if( ( ( any ^ all ) >> ( 8 * d ) ) & 0xFF )
   D[ m++ ] = d;
 if( m == 0 )
  return;  // all the keys are equal
 if constexpr( Exact )
  if( m == 1 ) {
   const int s = int( 8 * D[ 0 ] );
   std::array< std::size_t , 256 > h{};
   std::array< T , 256 > R{};  // an item of each byte
   for( const auto & x : A ) {
    const std::size_t c = std::size_t( ( key( x ) >> s ) & 0xFF );
    ++h[ c ];
    R[ c ] = x;
    }
   T * p = A.data();
   for( std::size_t c = 0 ; c < 256 ; ++c )
    p = std::fill_n( p , h[ c ] , R[ c ] );
   return;
   }
 T * const a = A.data();
 auto sortWith = [ & ]( T * const b ) {
  T * const e = lsdSort( a , b , n , key , D.data() , m );
  if( e != a )
   std::move( e , e + n , a );
  };
 if constexpr( std::is_trivially_default_constructible_v< T > &&
	       std::is_trivially_copyable_v< T > ) {
  ScratchBuffer< T > B( n );  // kept between the calls, already faulted in
  sortWith( B.data() );
  }
 else if constexpr( std::is_trivially_default_constructible_v< T > )
  sortWith( std::make_unique_for_overwrite< T[] >( n ).get() );
 else {
  std::vector< T > B( n );
  sortWith( B.data() );
  }
 }

/// the sort of A[ lo .. lo + n ) by radixKey() with no further radix pass:
/// vectorQuickSort(), whose order on the floating point numbers is that of
/// IEEE 754 extended to a total order, the order of radixKey(), if the
/// registers are there; else pdqSort(), with the natural order on the
/// integers and by radixKey() on the floating point numbers
template< SortStore Store , RadixKey T = std::ranges::range_value_t<
			     std::remove_cvref_t< Store > > >
void flagGroup( Store && A , std::size_t lo , std::size_t n )
{
 if constexpr( kVectorSort && VectorKey< T > )
  vectorQuickSort( A.data() + lo , n );
 else if constexpr( std::is_integral_v< T > ) {
  std::less<> less;
  pdq( A , lo , lo + n , int( std::bit_width( n ) ) , true , less );
  }
 else {
  auto less = []( T a , T b ) { return( radixKey( a ) < radixKey( b ) ); };
  pdq( A , lo , lo + n , int( std::bit_width( n ) ) , true , less );
  }
 }

/// the MSD sort in place of A[ lo .. lo + n ) by the bytes D[ 0 .. m ) of
/// radixKey(), the most significant first: the counts of the byte, and a
/// single bucket goes on with the next byte; otherwise each item of the
/// unfinished part of a bucket is swapped to the next free place of its
/// own, the buckets in turn until all are full, so that the loads of a
/// round do not wait for each other as along a cycle; then the buckets of
/// at least kFlagSmall items go on with the next byte, the others to
/// flagGroup()
template< SortStore Store , RadixKey T = std::ranges::range_value_t<
			     std::remove_cvref_t< Store > > >
void flag( Store && A , std::size_t lo , std::size_t n , const int * D ,
	   int m )
{
 T * const a = A.data() + lo;
 for( ; ; ) {
  const int sh = 8 * D[ 0 ];
  auto byte = [ sh ]( T x ) {
   return( std::size_t( ( radixKey( x ) >> sh ) & 0xFF ) );
   };
  std::array< std::size_t , 256 > count{} , next , end;
  for( std::size_t i = 0 ; i < n ; ++i )
   ++count[ byte( a[ i ] ) ];
  std::array< unsigned char , 256 > full , todo;  // the non empty ones
  int k = 0;
  std::size_t sum = 0;
  for( std::size_t b = 0 ; b < 256 ; ++b ) {
   next[ b ] = sum;
   sum += count[ b ];
   end[ b ] = sum;
   if( count[ b ] )
    full[ k++ ] = static_cast< unsigned char >( b );
   }
  if( k == 1 ) {  // one bucket: the next byte
   if( m == 1 )
    return;
   ++D;
   --m;
   continue;
   }
  std::copy( full.begin() , full.begin() + k , todo.begin() );
  for( int left = k ; left > 1 ; ) {  // the rounds
   int w = 0;
   for( int t = 0 ; t < left ; ++t ) {
    const std::size_t b = todo[ t ];
    T * x = a + next[ b ];
    for( std::size_t c = end[ b ] - next[ b ] ; c > 0 ; --c , ++x )
     std::swap( *x , a[ next[ byte( *x ) ]++ ] );
    if( next[ b ] != end[ b ] )
     todo[ w++ ] = static_cast< unsigned char >( b );
    }
   left = w;
   }
  if( m == 1 )
   return;
  for( int t = 0 ; t < k ; ++t ) {
   const std::size_t c = count[ full[ t ] ] , start = end[ full[ t ] ] - c;
   if( c >= kFlagSmall )
    flag( A , lo + start , c , D + 1 , m - 1 );
   else if( c > 1 )
    flagGroup( A , lo + start , c );
   }
  return;
  }
 }

/// americanFlagSort() on A in disorder: a sweep finds the bytes in which
/// some keys differ; one alone, the key tells the number, and the numbers
/// are counted and written back from one of each value; otherwise A goes to
/// flagGroup() if smaller than kFlagSmall, and to flag() by those bytes
template< SortStore Store , RadixKey T = std::ranges::range_value_t<
			     std::remove_cvref_t< Store > > >
void flagSort( Store && A )
{
 using U = decltype( radixKey( T() ) );
 constexpr int W = int( sizeof( U ) );
 const std::size_t n = A.size();
 U any = 0 , all = U( ~U( 0 ) );  // the bits set in some key and
 for( const T x : A ) {          // in all
  const U k = radixKey( x );
  any |= k;
  all &= k;
  }
 std::array< int , W > D{};  // the bytes that differ, the
 int m = 0;                 // most significant first
 for( int d = W - 1 ; d >= 0 ; --d )
  if( ( ( any ^ all ) >> ( 8 * d ) ) & 0xFF )
   D[ m++ ] = d;
 if( m <= 1 ) {
  const int s = 8 * D[ 0 ];
  std::array< std::size_t , 256 > h{};
  std::array< T , 256 > R{};
  for( const T x : A ) {
   const std::size_t c = std::size_t( ( radixKey( x ) >> s ) & 0xFF );
   ++h[ c ];
   R[ c ] = x;
   }
  T * p = A.data();
  for( std::size_t c = 0 ; c < 256 ; ++c )
   p = std::fill_n( p , h[ c ] , R[ c ] );
  }
 else if( n < kFlagSmall )
  flagGroup( A , 0 , n );
 else
  flag( A , 0 , n , D.data() , m );
 }

/// the character d of s, 0 at its end, then the characters plus 1
inline std::uint16_t charAt( const std::string & s , std::size_t d )
{
 return( std::uint16_t(
   d < s.size() ? static_cast< unsigned char >( s[ d ] ) + 1 : 0 ) );
 }

/// the length of the prefix that the strings of s[ 0 .. n ), n >= 2,
/// share from their character d, which they all have, found with one
/// comparison per character: a string that keeps the whole prefix costs
/// one call of memcmp(), and only one that cuts it is compared character
/// by character; equal tells whether the strings are all equal
inline std::size_t sharedPrefix( const std::string * s , std::size_t n ,
				 std::size_t d , bool & equal )
{
 const char * f = s[ 0 ].data() + d;
 const std::size_t n0 = s[ 0 ].size();
 std::size_t l = n0 - d;
 bool same = true;  // all as long as s[ 0 ]
 std::size_t i = 1;
 for( ; ( i < n ) && ( l > 0 ) ; ++i ) {
  const char * x = s[ i ].data() + d;
  const std::size_t m = std::min( l , s[ i ].size() - d );
  if( ( m < l ) || ( std::memcmp( x , f , m ) != 0 ) )
   l = std::size_t( std::mismatch( x , x + m , f ).first - x );
  same = same && ( s[ i ].size() == n0 );
  }
 equal = ( i == n ) && same && ( d + l == n0 );
 return( l );
 }

/// the MSD sort of the strings of s[ 0 .. n ) by their characters from d
/// on, through t, with the character d of each kept in k, so that it is
/// read once per pass; the strings share their first d characters. The
/// strings go back and forth between s and t, one move per pass, and end
/// in the array sorted, s if home and t otherwise; the prefix that all of
/// them share from d is skipped [see sharedPrefix()], so that equal keys
/// and long shared prefixes make no pass of their own. The buckets wait on
/// an explicit stack, as in Kärkkäinen and Rantala, so that the depth of
/// the calls does not grow with the length of the strings
inline void msd( std::string * s , std::string * t , std::uint16_t * k ,
		 std::size_t n , std::size_t d , bool home )
{
 struct Bucket  // a bucket to sort, as the arguments of a call
 {
  std::string *s , *t;
  std::uint16_t * k;
  std::size_t n , d;
  bool home;
  };
 std::vector< Bucket > S( 1 , Bucket{ s , t , k , n , d , home } );
 while( ! S.empty() ) {
  const Bucket B = S.back();
  S.pop_back();
  s = B.s;
  t = B.t;
  k = B.k;
  n = B.n;
  d = B.d;
  home = B.home;
  if( n <= 16 ) {  // the rest of the strings
   for( std::size_t i = 1 ; i < n ; ++i )
    for( std::size_t j = i ;
	 ( j > 0 ) && ( s[ j ].compare( d , std::string::npos , s[ j - 1 ] ,
					d ,
					std::string::npos ) < 0 ) ;
	 --j )
     std::swap( s[ j ] , s[ j - 1 ] );
   if( ! home )
    std::move( s , s + n , t );
   continue;
   }
  bool equal;
  d += sharedPrefix( s , n , d , equal );
  std::array< std::size_t , 258 > c{};
  if( ! equal )
   for( std::size_t i = 0 ; i < n ; ++i ) {
    k[ i ] = charAt( s[ i ] , d );
    ++c[ k[ i ] + 1 ];
    }
  if( equal || ( c[ 1 ] == n ) ) {  // all equal
   if( ! home )
    std::move( s , s + n , t );
   continue;
   }
  for( std::size_t r = 0 ; r + 1 < c.size() ; ++r )
   c[ r + 1 ] += c[ r ];
  for( std::size_t i = 0 ; i < n ; ++i )
   t[ c[ k[ i ] ]++ ] = std::move( s[ i ] );
  for( std::size_t r = 0 ; r < 257 ; ++r ) {  // bucket r: [ b , e )
   const std::size_t b = r == 0 ? 0 : c[ r - 1 ] , e = c[ r ];
   if( ( r == 0 ) || ( e - b < 2 ) ) {  // sorted: back home
    if( home )
     std::move( t + b , t + e , s + b );
    }
   else
    S.push_back( Bucket{ t + b , s + b , k + b , e - b , d + 1 , ! home } );
   }
  }
 }

/// msd() of the strings of s[ 0 .. n ) from their first character, with
/// no buffer at the first pass: the strings are permuted into their
/// buckets in place, following the cycles of the permutation, and a
/// buffer as large as the largest bucket is made only when a bucket is not
/// all of equal strings
inline void msdInPlace( std::string * s , std::uint16_t * k , std::size_t n )
{
 if( n <= 16 ) {
  msd( s , nullptr , k , n , 0 , true );
  return;
  }
 bool equal;
 const std::size_t d = sharedPrefix( s , n , 0 , equal );
 if( equal )
  return;
 std::array< std::size_t , 258 > c{};
 for( std::size_t i = 0 ; i < n ; ++i ) {
  k[ i ] = charAt( s[ i ] , d );
  ++c[ k[ i ] + 1 ];
  }
 for( std::size_t r = 0 ; r + 1 < c.size() ; ++r )
  c[ r + 1 ] += c[ r ];
 std::array< std::size_t , 257 > next;          // bucket r: [ c[ r ] ,
 std::copy_n( c.begin() , 257 , next.begin() );  // c[ r + 1 ] )
 std::size_t most = 0;
 for( std::size_t r = 0 ; r < 257 ; ++r ) {
  most = std::max( most , c[ r + 1 ] - c[ r ] );
  while( next[ r ] < c[ r + 1 ] ) {  // the cycles into the buckets
   std::size_t x = k[ next[ r ] ];
   while( x != r ) {
    const std::size_t p = next[ x ]++;
    std::swap( s[ next[ r ] ] , s[ p ] );
    std::swap( k[ next[ r ] ] , k[ p ] );
    x = k[ next[ r ] ];
    }
   ++next[ r ];
   }
  }
 std::vector< std::string > T;
 for( std::size_t r = 1 ; r < 257 ; ++r ) {
  const std::size_t b = c[ r ] , m = c[ r + 1 ] - b;
  if( m < 2 )
   continue;
  if( m > 16 ) {
   sharedPrefix( s + b , m , d + 1 , equal );
   if( equal )
    continue;
   if( T.empty() )
    T.resize( most );
   }
  msd( s + b , T.data() , k + b , m , d + 1 , true );
  }
 }

}  // end( namespace detail )

template< SortStore Store , RadixKey T >
void radixSort( Store && A )
{
 const auto before = detail::auditCopy( A );
 auto key = []( T x ) { return( radixKey( x ) ); };
 detail::lsd< true >( A , key );
 ADS_AUDIT( detail::sortedPermutation(
   A , before ,
   []( T a , T b ) { return( radixKey( a ) < radixKey( b ) ); } ) );
 }

template< SortStore Store , class T , class K >
void radixSortBy( Store && A , K key )
{
 using U = std::decay_t< decltype( key( A[ 0 ] ) ) >;
 static_assert( std::is_unsigned_v< U > , "the key must be unsigned" );
 detail::lsd< false >( A , key );
 ADS_AUDIT( detail::contract( [ & ]( void ) {
  for( std::size_t i = 1 ; i < A.size() ; ++i )
   if( key( A[ i ] ) < key( A[ i - 1 ] ) )
    return( false );
  return( true );
  } ) );
 }

template< std::unsigned_integral K , class... V >
void radixSortSoA( std::span< K > k , std::span< V >... v )
{
 const std::size_t n = k.size();
 ADS_PRE( ( ( v.size() == n ) && ... ) );
 if( n < 2 )
  return;
 K diff = 0;  // the bits in which some key differs from the first one
 for( std::size_t i = 1 ; i < n ; ++i )
  diff |= K( k[ i ] ^ k[ 0 ] );
 int D[ sizeof( K ) ];
 int d = 0;
 for( int j = 0 ; j < int( sizeof( K ) ) ; ++j )
  if( ( diff >> ( 8 * j ) ) & 0xFF )
   D[ d++ ] = j;
 if( d == 0 )
  return;
 // the counts of all the passes, in one sweep
 const std::size_t passes = static_cast< std::size_t >( d );
 std::vector< std::array< std::size_t , 256 > > C( passes );
 for( auto & c : C )
  c.fill( 0 );
 for( std::size_t i = 0 ; i < n ; ++i )
  for( int t = 0 ; t < d ; ++t )
   ++C[ std::size_t( t ) ][ ( k[ i ] >> ( 8 * D[ t ] ) ) & 0xFF ];
 std::vector< K > kb( n );
 std::tuple< std::vector< V >... > vb{ std::vector< V >( n )... };
 K * ks = k.data();
 K * kd = kb.data();
 // the arrays and their buffers as tuples of pointers, read by the index
 // of each array, with no lambda nested in another over the pack
 using Seq = std::index_sequence_for< V... >;
 auto vs = std::make_tuple( v.data()... );
 auto vd = [ & ]< std::size_t... J >( std::index_sequence< J... > ) {
  return( std::make_tuple( std::get< J >( vb ).data()... ) );
  }( Seq() );
 const auto moveAt = []< std::size_t... J >( std::index_sequence< J... > ,
					     auto & to , auto & from ,
					     std::size_t a , std::size_t b ) {
  ( ( std::get< J >( to )[ a ] = std::move( std::get< J >( from )[ b ] ) ) ,
    ... );
  ( void )to;
  ( void )from;
  ( void )a;
  ( void )b;
  };
 for( int t = 0 ; t < d ; ++t ) {
  std::array< std::size_t , 256 > & next = C[ std::size_t( t ) ];
  std::size_t sum = 0;
  for( std::size_t & c : next ) {
   const std::size_t x = c;
   c = sum;
   sum += x;
   }
  const int sh = 8 * D[ t ];
  for( std::size_t i = 0 ; i < n ; ++i ) {
   const std::size_t p = next[ ( ks[ i ] >> sh ) & 0xFF ]++;
   kd[ p ] = ks[ i ];
   moveAt( Seq() , vd , vs , p , i );
   }
  std::swap( ks , kd );
  std::swap( vs , vd );
  }
 if( d % 2 ) {  // the result in the buffers: back to the arrays
  std::copy( ks , ks + n , k.data() );
  auto vo = std::make_tuple( v.data()... );
  for( std::size_t i = 0 ; i < n ; ++i )
   moveAt( Seq() , vo , vs , i , i );
  }
 ADS_AUDIT( std::is_sorted( k.begin() , k.end() ) );
 }

template< SortStore Store , RadixKey T >
void americanFlagSort( Store && A )
{
 const auto before = detail::auditCopy( A );
 const std::size_t n = A.size();
 auto step = [ & ]( auto rel ) {          // whether two keys in a row
  auto k = radixKey( A[ 0 ] );            // step by rel: a scan that
  for( std::size_t i = 1 ; i < n ; ++i ) {  // stops there, at once on keys
   const auto l = radixKey( A[ i ] );     // in disorder
   if( rel( l , k ) )
    return( true );
   k = l;
   }
  return( false );
  };
 if( ( n < 2 ) || ! step( std::less<>() ) )
  ;  // sorted already
 else if( ! step( std::greater<>() ) )
  std::reverse( A.begin() , A.end() );  // in reverse order
 else
  detail::flagSort( A );
 ADS_AUDIT( detail::sortedPermutation(
   A , before ,
   []( T a , T b ) { return( radixKey( a ) < radixKey( b ) ); } ) );
 }

template< StringStore Store >
void msdRadixSort( Store && A )
{
 const auto before = detail::auditCopy( A );
 const std::size_t n = A.size();
 if( n > 1 ) {
  const auto K = std::make_unique_for_overwrite< std::uint16_t[] >( n );
  detail::msdInPlace( A.data() , K.get() , n );
  }
 ADS_AUDIT( detail::sortedPermutation( A , before , std::less<>() ) );
 }

// the vectors of the book, by a call of the sort on their storage

template< RadixKey T >
ADS_SORT_FORWARD void radixSort( std::vector< T > & A )
{
 return( radixSort( std::move( A ) ) );
 }

template< class T , class K >
ADS_SORT_FORWARD void radixSortBy( std::vector< T > & A , K key )
{
 return( radixSortBy( std::move( A ) , key ) );
 }

template< RadixKey T >
ADS_SORT_FORWARD void americanFlagSort( std::vector< T > & A )
{
 return( americanFlagSort( std::move( A ) ) );
 }

ADS_SORT_FORWARD void msdRadixSort( std::vector< std::string > & A )
{
 return( msdRadixSort( std::move( A ) ) );
 }

/*--------------------------------------------------------------------------*/

}  // end( namespace ADS )

/*--------------------------------------------------------------------------*/
/*------------------------- End File RadixSort.tpp -------------------------*/
/*--------------------------------------------------------------------------*/
