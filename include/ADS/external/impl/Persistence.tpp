/*--------------------------------------------------------------------------*/
/*-------------------------- File Persistence.tpp --------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * The archives PersistWriter and PersistReader, and the functions store(),
 * restore() and restoreMapped() [see Persistence.h].
 *
 * \author Donato Meoli \n
 *         Dipartimento di Informatica \n
 *         Università di Pisa \n
 *
 * \copyright &copy; by Donato Meoli
 */
/*--------------------------------------------------------------------------*/
/*------------------------------ INCLUDES ----------------------------------*/
/*--------------------------------------------------------------------------*/

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstring>
#include <fstream>
#include <istream>
#include <limits>
#include <ostream>
#include <system_error>

/*--------------------------------------------------------------------------*/
/*-------------------------- IMPLEMENTATION --------------------------------*/
/*--------------------------------------------------------------------------*/

namespace ADS
{

namespace detail
{

/*--------------------------------------------------------------------------*/

template< class T >
inline constexpr bool persistFalse = false;

/// an item of an array, to be read
template< class E >
[[nodiscard]] E persistBlankItem( void )
{
 if constexpr( requires { E::persistEmpty(); } )
  return( E::persistEmpty() );
 else
  return( E{} );
 }

template< class T >
struct IsVector : std::false_type
{ };
template< class E , class A >
struct IsVector< std::vector< E , A > > : std::true_type
{ };

template< class T >
struct IsStdArray : std::false_type
{ };
template< class E , std::size_t N >
struct IsStdArray< std::array< E , N > > : std::true_type
{ };

template< class T >
struct IsPair : std::false_type
{ };
template< class U , class V >
struct IsPair< std::pair< U , V > > : std::true_type
{ };

template< class T >
struct IsString : std::false_type
{ };
template< class A >
struct IsString< std::basic_string< char , std::char_traits< char > , A > >
    : std::true_type
{ };

/// the numbers of the format: those written in their own width in an
/// array (an enumeration is a number of its width)
template< class E >
concept PersistNumber =
  ( std::is_arithmetic_v< E > || std::is_enum_v< E > ) &&
  ( sizeof( E ) <= 8 ) && ( ! std::is_same_v< E , long double > ) &&
  ( ! std::is_same_v< E , bool > );

/// a block that lists its fields [see `persist_layout` in Persistence.h]
template< class E >
concept HasPersistLayout = requires {
 { E::persist_layout.size() } -> std::convertible_to< std::size_t >;
 { E::persist_layout[ 0 ] } -> std::convertible_to< PersistField >;
 };

/// whether the fields of the block \f$ E \f$ follow one another from its
/// first byte to its last, each of numbers of 1, 2, 4 or 8 bytes
template< class E >
[[nodiscard]] constexpr bool persistLayoutOk( void )
{
 std::size_t at = 0;
 for( const PersistField & f : E::persist_layout ) {
  if( ( f.offset != at ) ||
      ( ( f.width != 1 ) && ( f.width != 2 ) && ( f.width != 4 ) &&
	( f.width != 8 ) ) ||
      ( f.count > ( sizeof( E ) - at ) / f.width ) )
   return( false );
  at += f.width * f.count;
  }
 return( at == sizeof( E ) );
 }

/// the items of an array written as their bytes: the numbers, the blocks
/// of numbers of one type, which name it `persist_unit`, and the blocks of
/// fields, which list them in `persist_layout`
template< class E >
concept PersistBlock =
  PersistNumber< E > ||
  ( std::is_trivially_copyable_v< E > &&
    ( ( requires { typename E::persist_unit; } &&
	PersistNumber< typename E::persist_unit > &&
	( sizeof( E ) % sizeof( typename E::persist_unit ) == 0 ) ) ||
      HasPersistLayout< E > ));

/// the number whose bytes are swapped in an item of an array
template< class E >
struct PersistUnitOf
{
 using type = E;
 };
template< class E >
 requires requires { typename E::persist_unit; }
struct PersistUnitOf< E >
{
 using type = typename E::persist_unit;
 };

/*--------------------------------------------------------------------------*/

/// the word of 8 bytes at \f$ p \f$, the first one the least significant
[[nodiscard]] inline std::uint64_t loadLittle( const std::byte * p )
{
 std::uint64_t w;
 std::memcpy( &w , p , 8 );
 if constexpr( std::endian::native == std::endian::big )
  w = byteSwap( w );
 return( w );
 }

/// the word \f$ w \f$ at \f$ p \f$, its least significant byte first
inline void storeLittle( std::byte * p , std::uint64_t w )
{
 if constexpr( std::endian::native == std::endian::big )
  w = byteSwap( w );
 std::memcpy( p , &w , 8 );
 }

/// the number \f$ x \f$ with its bytes reversed
template< class E >
[[nodiscard]] E reversed( E x )
{
 if constexpr( sizeof( E ) == 1 )
  return( x );
 else {
  using U = std::conditional_t<
    sizeof( E ) == 2 , std::uint16_t ,
    std::conditional_t< sizeof( E ) == 4 , std::uint32_t , std::uint64_t > >;
  U u;
  std::memcpy( &u , &x , sizeof( E ) );
  u = U( byteSwap( std::uint64_t( u ) << ( 64 - 8 * sizeof( E ) ) ) );
  std::memcpy( &x , &u , sizeof( E ) );
  return( x );
  }
 }

template< class E >
inline void persistSwap( E * p , std::size_t n )
{
 if constexpr( sizeof( E ) > 1 )
  for( std::size_t i = 0 ; i < n ; ++i )
   p[ i ] = reversed( p[ i ] );
 }

/// the bytes of the \f$ c \f$ numbers of \f$ w \f$ bytes at \f$ p \f$
/// reversed, each in place
inline void persistSwapRun( std::byte * p , std::size_t w , std::size_t c )
{
 const auto run = [ & ]< class U >( U ) {
  for( std::size_t i = 0 ; i < c ; ++i , p += sizeof( U ) ) {
   U u;
   std::memcpy( &u , p , sizeof( U ) );
   u = reversed( u );
   std::memcpy( p , &u , sizeof( U ) );
   }
  };
 if( w == 2 )
  run( std::uint16_t() );
 else if( w == 4 )
  run( std::uint32_t() );
 else if( w == 8 )
  run( std::uint64_t() );
 }

template< class E >
inline void persistSwapItems( std::byte * p , std::size_t n )
{
 if constexpr( HasPersistLayout< E > ) {
  static_assert( persistLayoutOk< E >() ,
		 "ADS: a persist_layout that does not cover its block" );
  for( std::size_t i = 0 ; i < n ; ++i , p += sizeof( E ) )
   for( const PersistField & f : E::persist_layout )
    persistSwapRun( p + f.offset , f.width , f.count );
  }
 else {
  using U = typename PersistUnitOf< E >::type;
  persistSwapRun( p , sizeof( U ) , n * ( sizeof( E ) / sizeof( U ) ) );
  }
 }

/*--------------------------------------------------------------------------*/
/*------------------------ CLASS PersistChecksum ---------------------------*/
/*--------------------------------------------------------------------------*/

inline void PersistChecksum::round( std::uint64_t w )
{
 std::uint64_t & a = f_acc[ f_lane ];
 a = std::rotl( a + w * P2 , 31 ) * P1;
 f_lane = ( f_lane + 1 ) & 3;
 }

/*--------------------------------------------------------------------------*/

inline void PersistChecksum::update( const std::byte * p , std::size_t m )
{
 f_bytes += m;
 while( ( f_ntail > 0 ) && ( m > 0 ) ) {  // the word begun
  f_tail[ f_ntail++ ] = *p++;
  --m;
  if( f_ntail == 8 ) {
   round( loadLittle( f_tail.data() ) );
   f_ntail = 0;
   }
  }
 while( ( f_lane != 0 ) && ( m >= 8 ) ) {  // up to the lane 0
  round( loadLittle( p ) );
  p += 8;
  m -= 8;
  }
 for( ; m >= 32 ; p += 32 , m -= 32 )  // four lanes, independent
  for( unsigned l = 0 ; l < 4 ; ++l )
   f_acc[ l ] =
     std::rotl( f_acc[ l ] + loadLittle( p + 8 * l ) * P2 , 31 ) * P1;
 for( ; m >= 8 ; p += 8 , m -= 8 )
  round( loadLittle( p ) );
 for( ; m > 0 ; --m )
  f_tail[ f_ntail++ ] = *p++;
 }

/*--------------------------------------------------------------------------*/

inline std::uint64_t PersistChecksum::value( void ) const
{
 PersistChecksum c = *this;
 if( c.f_ntail > 0 ) {
  std::fill( c.f_tail.begin() + c.f_ntail , c.f_tail.end() , std::byte( 0 ) );
  c.round( loadLittle( c.f_tail.data() ) );
  }
 std::uint64_t h =
   std::rotl( c.f_acc[ 0 ] , 1 ) + std::rotl( c.f_acc[ 1 ] , 7 ) +
   std::rotl( c.f_acc[ 2 ] , 12 ) + std::rotl( c.f_acc[ 3 ] , 18 );
 h ^= f_bytes * P4;
 h ^= h >> 33;
 h *= P2;
 h ^= h >> 29;
 h *= P3;
 h ^= h >> 32;
 return( h );
 }

/*--------------------------------------------------------------------------*/
/*---------------------------- STRUCT PersistIO ----------------------------*/
/*--------------------------------------------------------------------------*/

struct PersistIO
{
 /// \f$ x \f$ written by \f$ w \f$: header, payload, trailer
 template< class T >
 static void write( const T & x , PersistWriter & w ) {
  w.template header< T >();
  const_cast< T & >( x ).persist( w );  // which only reads it
  w.trailer();
  }

 /// a \f$ T \f$ read by \f$ r \f$ from bytes: header, trailer, payload
 template< class T >
 static T readBytes( PersistReader & r , bool verify ) {
  r.f_sumOn = false;  // summed at once by trailerFirst()
  r.template header< T >();
  r.trailerFirst( verify );
  T x = persistBlank< T >();
  x.persist( r );
  r.ended();
  return( x );
  }

 /// the file \f$ p \f$ of the stream of \f$ r \f$, read from its first
 /// byte, whose length bounds the sizes that \f$ r \f$ reads
 static void file( PersistReader & r , const std::filesystem::path & p ) {
  r.f_file = &p;
  }

 /// a \f$ T \f$ read by \f$ r \f$ from a stream: header, payload, trailer
 template< class T >
 static T readStream( PersistReader & r ) {
  r.template header< T >();
  T x = persistBlank< T >();
  x.persist( r );
  r.trailerLast();
  return( x );
  }
 };

}  // end( namespace detail )

/*--------------------------------------------------------------------------*/
/*-------------------------- CLASS PersistWriter ---------------------------*/
/*--------------------------------------------------------------------------*/

inline PersistWriter::PersistWriter( std::ostream & s , ByteOrder o )
    : f_s( &s ) , f_o( o )
{ }

/*--------------------------------------------------------------------------*/

inline PersistWriter::PersistWriter( std::vector< std::byte > & b ,
				     ByteOrder o )
    : f_b( &b ) , f_o( o )
{ }

/*--------------------------------------------------------------------------*/

inline void PersistWriter::bytes( const void * p , std::size_t m , bool sum )
{
 if( m == 0 )
  return;
 const auto * q = static_cast< const std::byte * >( p );
 if( sum )
  f_sum.update( q , m );
 if( f_s ) {
  if( ! f_s->write( reinterpret_cast< const char * >( q ) ,
		    std::streamsize( m ) ) )
   throw( PersistError( "ADS: the stream refused the bytes written" ) );
  }
 else
  f_b->insert( f_b->end() , q , q + m );
 f_off += m;
 }

/*--------------------------------------------------------------------------*/

inline void PersistWriter::pad( std::size_t a )
{
 static constexpr std::byte z[ 64 ] = {};
 if( const std::size_t r = f_off % a )
  bytes( z , a - r );
 }

/*--------------------------------------------------------------------------*/

inline void PersistWriter::word( std::uint64_t w )
{
 if( f_o != ByteOrder::native )
  w = detail::reversed( w );
 bytes( &w , 8 );
 }

/*--------------------------------------------------------------------------*/

template< class E >
inline void PersistWriter::numbers( const E * p , std::size_t n )
{
 if( f_o == ByteOrder::native ) {
  bytes( p , n * sizeof( E ) );
  return;
  }
 // swapped a few items at a time, each number in its width
 constexpr std::size_t B = std::max< std::size_t >( 4096 / sizeof( E ) , 1 );
 alignas( 64 ) std::byte buf[ B * sizeof( E ) ];
 for( std::size_t i = 0 ; i < n ; i += B ) {
  const std::size_t k = std::min( B , n - i );
  std::memcpy( buf , p + i , k * sizeof( E ) );
  detail::persistSwapItems< E >( buf , k );
  bytes( buf , k * sizeof( E ) );
  }
 }

/*--------------------------------------------------------------------------*/

template< class T >
inline void PersistWriter::header( void )
{
 using F = detail::PersistFormat;
 const std::string_view name = T::persistName;
 if( name.size() > F::name )
  throw( PersistError( "ADS: the name of a structure is too long" ) );
 std::array< std::byte , F::header > h{};
 std::memcpy( h.data() , F::magic.data() , 8 );
 h[ 8 ] = std::byte( F::version & 0xFF );
 h[ 9 ] = std::byte( F::version >> 8 );
 h[ 10 ] = std::byte( f_o );
 const std::uint32_t v = detail::persistVersion< T >();
 for( int i = 0 ; i < 4 ; ++i )
  h[ 12 + i ] = std::byte( ( v >> ( 8 * i ) ) & 0xFF );
 detail::storeLittle( h.data() + 16 , detail::persistTag< T >() );
 const auto len = std::uint32_t( name.size() );
 for( int i = 0 ; i < 4 ; ++i )
  h[ 24 + i ] = std::byte( ( len >> ( 8 * i ) ) & 0xFF );
 std::memcpy( h.data() + 28 , name.data() , name.size() );
 bytes( h.data() , h.size() );
 }

/*--------------------------------------------------------------------------*/

inline void PersistWriter::trailer( void )
{
 using F = detail::PersistFormat;
 pad( 8 );
 std::array< std::byte , F::trailer > t{};
 detail::storeLittle( t.data() , f_off - F::header );
 detail::storeLittle( t.data() + 8 , f_sum.value() );
 std::memcpy( t.data() + 24 , F::endMagic.data() , 8 );
 bytes( t.data() , t.size() , false );
 if( f_s && ! f_s->flush() )
  throw( PersistError( "ADS: the stream refused the bytes written" ) );
 }

/*--------------------------------------------------------------------------*/

template< class T >
inline void PersistWriter::item( T & x )
{
 using U = std::remove_cv_t< T >;
 if constexpr( std::is_same_v< U , bool > )
  word( x ? 1 : 0 );
 else if constexpr( std::is_enum_v< U > )
  word( std::uint64_t( std::underlying_type_t< U >( x ) ) );
 else if constexpr( std::is_integral_v< U > ) {
  static_assert( sizeof( U ) <= 8 , "ADS: an integer wider than 64 bits" );
  if constexpr( std::is_signed_v< U > )
   word( std::uint64_t( std::int64_t( x ) ) );
  else
   word( std::uint64_t( x ) );
  }
 else if constexpr( std::is_floating_point_v< U > ) {
  static_assert( sizeof( U ) <= 8 , "ADS: a long double is not persisted" );
  word( std::bit_cast< std::uint64_t >( double( x ) ) );
  }
 else if constexpr( detail::IsVector< U >::value ) {
  using E = typename U::value_type;
  word( x.size() );
  if constexpr( detail::PersistBlock< E > ) {
   word( sizeof( E ) );
   pad( detail::PersistFormat::align );
   numbers( x.data() , x.size() );
   pad( 8 );
   }
  else if constexpr( std::is_same_v< E , bool > ) {  // packed in words
   std::vector< std::uint64_t > w( ( x.size() + 63 ) / 64 , 0 );
   for( std::size_t i = 0 ; i < x.size() ; ++i )
    if( x[ i ] )
     w[ i / 64 ] |= std::uint64_t( 1 ) << ( i % 64 );
   item( w );
   }
  else
   for( auto & e : x )
    item( e );
  }
 else if constexpr( detail::IsString< U >::value ) {
  word( x.size() );
  bytes( x.data() , x.size() );
  pad( 8 );
  }
 else if constexpr( detail::IsStdArray< U >::value ) {
  for( auto & e : x )
   item( e );
  }
 else if constexpr( std::is_array_v< U > ) {
  for( auto & e : x )
   item( e );
  }
 else if constexpr( detail::IsPair< U >::value ) {
  item( x.first );
  item( x.second );
  }
 else if constexpr( Persistent< U > ) {
  word( detail::persistVersion< U >() );
  const_cast< U & >( x ).persist( *this );
  }
 else if constexpr( detail::HasPersist< U > )
  const_cast< U & >( x ).persist( *this );
 else
  static_assert( detail::persistFalse< U > ,
		 "ADS: a member that cannot be persisted" );
 }

/*--------------------------------------------------------------------------*/
/*-------------------------- CLASS PersistReader ---------------------------*/
/*--------------------------------------------------------------------------*/

inline PersistReader::PersistReader( std::istream & s , std::string w )
    : f_s( &s ) , f_where( std::move( w ) )
{ }

/*--------------------------------------------------------------------------*/

inline PersistReader::PersistReader( std::span< const std::byte > b ,
				     std::string w , MappedFile m )
    : f_b( b ) , f_map( std::move( m ) ) , f_where( std::move( w ) )
{ }

/*--------------------------------------------------------------------------*/

inline void PersistReader::fail( const std::string & m ) const
{
 throw( PersistError( "ADS: " + f_where + ": " + m ) );
 }

/*--------------------------------------------------------------------------*/

inline std::uint64_t PersistReader::left( void ) const
{
 if( f_s )
  return( f_end - f_off );  // the most, unknown
 return( std::min< std::uint64_t >( f_end , f_b.size() ) - f_off );
 }

/*--------------------------------------------------------------------------*/

inline bool PersistReader::fits( std::uint64_t n , std::uint64_t per )
{
 if( n > std::numeric_limits< std::size_t >::max() / per )
  return( false );  // not in memory, nor counted by a std::size_t
 if( f_s && ( ! f_sought ) && ( n > 4096 / per ) ) {
  // the bytes left in a file, or in a stream that can seek, learned once
  f_sought = true;
  if( f_file ) {
   std::error_code e;
   const std::uintmax_t m = std::filesystem::file_size( *f_file , e );
   if( ! e )
    f_end = std::uint64_t( m );
   return( n <= left() / per );
   }
  const std::istream::pos_type at = f_s->tellg();
  if( at != std::istream::pos_type( -1 ) ) {
   if( f_s->seekg( 0 , std::ios::end ) ) {
    const std::istream::pos_type end = f_s->tellg();
    if( ( end != std::istream::pos_type( -1 ) ) && ( end >= at ) )
     f_end = f_off + std::uint64_t( end - at );
    }
   f_s->clear();
   f_s->seekg( at );
   }
  }
 return( n <= left() / per );
 }

/*--------------------------------------------------------------------------*/

inline void PersistReader::bytes( void * p , std::size_t m , bool sum )
{
 if( m == 0 )
  return;
 if( m > left() )
  fail( "truncated: " + std::to_string( m ) +
	" more bytes expected at the byte " + std::to_string( f_off ) );
 if( f_s ) {
  if( ! f_s->read( static_cast< char * >( p ) , std::streamsize( m ) ) )
   fail( "truncated: the stream ended at the byte " +
	 std::to_string( f_off + std::uint64_t( f_s->gcount() ) ) );
  }
 else
  std::memcpy( p , f_b.data() + f_off , m );
 if( sum && f_sumOn )
  f_sum.update( static_cast< const std::byte * >( p ) , m );
 f_off += m;
 }

/*--------------------------------------------------------------------------*/

inline void PersistReader::skip( std::size_t a )
{
 std::byte z[ 64 ];
 if( const std::size_t r = f_off % a )
  bytes( z , a - r );
 }

/*--------------------------------------------------------------------------*/

inline std::uint64_t PersistReader::word( void )
{
 std::uint64_t w;
 bytes( &w , 8 );
 return( f_swap ? detail::reversed( w ) : w );
 }

/*--------------------------------------------------------------------------*/

template< class T >
inline void PersistReader::header( void )
{
 using F = detail::PersistFormat;
 std::array< std::byte , F::header > h;
 bytes( h.data() , h.size() );
 if( std::memcmp( h.data() , F::magic.data() , 8 ) != 0 )
  fail( "not a file of ADS (its first bytes are not those of one)" );
 const unsigned fv = unsigned( h[ 8 ] ) | ( unsigned( h[ 9 ] ) << 8 );
 if( ( fv < F::oldest ) || ( fv > F::version ) )
  fail( "version " + std::to_string( fv ) + " of the format, this build " +
	"reads the versions " + std::to_string( F::oldest ) + " to " +
	std::to_string( F::version ) );
 f_format = std::uint16_t( fv );
 const auto o = ByteOrder( h[ 10 ] );
 if( ( o != ByteOrder::little ) && ( o != ByteOrder::big ) )
  fail( "corrupted: the byte order of the header" );
 f_swap = ( o != ByteOrder::native );
 std::uint32_t len = 0 , v = 0;
 for( int i = 0 ; i < 4 ; ++i ) {
  v |= std::uint32_t( h[ 12 + i ] ) << ( 8 * i );
  len |= std::uint32_t( h[ 24 + i ] ) << ( 8 * i );
  }
 if( len > F::name )
  fail( "corrupted: the length of the name of the structure" );
 const std::string name( reinterpret_cast< const char * >( h.data() + 28 ) ,
			 len );
 if( name != T::persistName )
  fail( "it holds a " + name + ", not a " + std::string( T::persistName ) );
 if( ( v < detail::persistOldestVersion< T >() ) ||
     ( v > detail::persistVersion< T >() ) )
  fail( "version " + std::to_string( v ) + " of " + name +
	", this build reads the versions " +
	std::to_string( detail::persistOldestVersion< T >() ) + " to " +
	std::to_string( detail::persistVersion< T >() ) );
 f_version = v;
 if( detail::loadLittle( h.data() + 16 ) != detail::persistTag< T >() )
  fail( "it holds a " + name + " of other parameters" );
 }

/*--------------------------------------------------------------------------*/

inline void PersistReader::trailerFirst( bool verify )
{
 using F = detail::PersistFormat;
 const std::size_t n = f_b.size();
 if( n < F::header + F::trailer )
  fail( "truncated: " + std::to_string( n ) + " bytes, fewer than a " +
	"header and a trailer" );
 const std::byte * t = f_b.data() + n - F::trailer;
 if( std::memcmp( t + 24 , F::endMagic.data() , 8 ) != 0 )
  fail( "truncated: it does not end with the trailer of a file of ADS" );
 const std::uint64_t pay = detail::loadLittle( t );
 if( pay != n - F::header - F::trailer )
  fail( "truncated: " + std::to_string( n ) + " bytes, the trailer " +
	"gives a payload of " + std::to_string( pay ) );
 f_end = F::header + pay;
 if( verify ) {
  detail::PersistChecksum c;
  c.update( f_b.data() , std::size_t( f_end ) );
  if( c.value() != detail::loadLittle( t + 8 ) )
   fail( "corrupted: its checksum differs from that of its trailer" );
  }
 }

/*--------------------------------------------------------------------------*/

inline void PersistReader::trailerLast( void )
{
 using F = detail::PersistFormat;
 std::array< std::byte , F::trailer > t;
 const std::uint64_t pay = f_off - F::header;
 bytes( t.data() , t.size() , false );
 if( std::memcmp( t.data() + 24 , F::endMagic.data() , 8 ) != 0 )
  fail( "corrupted: no trailer after the payload" );
 if( detail::loadLittle( t.data() ) != pay )
  fail( "corrupted: the trailer gives a payload of " +
	std::to_string( detail::loadLittle( t.data() ) ) + " bytes, " +
	std::to_string( pay ) + " were read" );
 if( detail::loadLittle( t.data() + 8 ) != f_sum.value() )
  fail( "corrupted: its checksum differs from that of its trailer" );
 }

/*--------------------------------------------------------------------------*/

inline void PersistReader::ended( void ) const
{
 if( f_off != f_end )
  fail( "corrupted: " + std::to_string( f_end - f_off ) + " bytes of the " +
	"payload were not read" );
 }

/*--------------------------------------------------------------------------*/

template< class E , class A >
inline void PersistReader::numbers( std::vector< E , A > & v )
{
 const std::uint64_t n = word() , w = word();
 if( w != sizeof( E ) )
  fail( "corrupted: an array of items of " + std::to_string( w ) + " bytes, " +
	std::to_string( sizeof( E ) ) + " expected" );
 skip( detail::PersistFormat::align );
 if( ! fits( n , sizeof( E ) ) )
  fail( "truncated: an array of " + std::to_string( n ) + " items of " +
	std::to_string( sizeof( E ) ) + " bytes at the byte " +
	std::to_string( f_off ) );
 const std::size_t m = std::size_t( n ) * sizeof( E );
 if constexpr( detail::AdoptsMapping< A > ) {
  if( f_map && ( ! f_swap ) && ( n > 0 ) ) {  // a view of the mapping
   auto * p = const_cast< std::byte * >( f_b.data() + f_off );
   if( f_map.holds( p ) &&
       ( reinterpret_cast< std::uintptr_t >( p ) % alignof( E ) == 0 ) ) {
    f_map.offer( p , m );
    std::vector< E , A > u{ A( f_map ) };
    u.reserve( std::size_t( n ) );  // the bytes offered, taken
    if( static_cast< void * >( u.data() ) == p ) {
     u.resize( std::size_t( n ) );  // left as they are
     f_map.withdraw();              // the adoption ended
     v = std::move( u );
     f_off += m;
     skip( 8 );
     return;
     }
    f_map.withdraw();  // not taken
    }
   }
  }
 // by blocks of 4 KB through a buffer, so that the size in a corrupted
 // stream allocates no more than the stream holds
 static_assert( sizeof( E ) <= 4096 && alignof( E ) <= 64 ,
		"ADS: an item of an array of more than 4 KB" );
 constexpr std::size_t B = 4096 / sizeof( E );
 alignas( 64 ) std::byte buf[ 4096 ];
 v.clear();
 if( bounded() )  // n is backed by the bytes left
  v.reserve( std::size_t( n ) );
 for( std::size_t i = 0 ; i < n ; ) {
  const std::size_t k = std::min< std::size_t >( B , std::size_t( n ) - i );
  bytes( buf , k * sizeof( E ) );
  if( f_swap )
   detail::persistSwapItems< E >( buf , k );
  const E * const b = reinterpret_cast< const E * >( buf );
  v.insert( v.end() , b , b + k );
  i += k;
  }
 skip( 8 );
 }

/*--------------------------------------------------------------------------*/

template< class T >
inline void PersistReader::item( T & x )
{
 using U = std::remove_cv_t< T >;
 if constexpr( std::is_same_v< U , bool > ) {
  const std::uint64_t w = word();
  require( w <= 1 , "a bool other than 0 and 1" );
  x = ( w == 1 );
  }
 else if constexpr( std::is_enum_v< U > ) {
  using I = std::underlying_type_t< U >;
  I i;
  item( i );
  x = U( i );
  }
 else if constexpr( std::is_integral_v< U > ) {
  const std::uint64_t w = word();
  if constexpr( std::is_signed_v< U > ) {
   const auto s = std::int64_t( w );
   require( ( s >= std::int64_t( std::numeric_limits< U >::min() ) ) &&
	      ( s <= std::int64_t( std::numeric_limits< U >::max() ) ) ,
	    "an integer out of the range of its type" );
   x = U( s );
   }
  else {
   require( w <= std::uint64_t( std::numeric_limits< U >::max() ) ,
	    "an integer out of the range of its type" );
   x = U( w );
   }
  }
 else if constexpr( std::is_floating_point_v< U > ) {
  // a finite number beyond the range of U, which a file of a float holds
  // only if corrupted, rejected rather than turned into an infinity
  const double d = std::bit_cast< double >( word() );
  constexpr double M = double( std::numeric_limits< U >::max() );
  require( std::isinf( d ) || ! ( ( d > M ) || ( d < -M ) ) ,
	   "a floating number out of the range of its type" );
  x = U( d );
  }
 else if constexpr( detail::IsVector< U >::value ) {
  using E = typename U::value_type;
  if constexpr( detail::PersistBlock< E > )
   numbers( x );
  else if constexpr( std::is_same_v< E , bool > ) {
   const std::uint64_t n = word();
   std::vector< std::uint64_t > w;
   item( w );
   requireSize( w.size() , persistCount( n , 1 , 64 ) ,
		"the words of the bits" );
   require( n <= std::numeric_limits< std::size_t >::max() ,
	    "the size of the bits" );
   x.assign( std::size_t( n ) , false );
   for( std::size_t i = 0 ; i < n ; ++i )
    x[ i ] = ( w[ i / 64 ] >> ( i % 64 ) ) & 1;
   }
  else {
   const std::uint64_t n = word();
   x.clear();
   // the first item tells whether the items take bytes of the file: one
   // that takes any takes 8 at least, the numbers, the sizes and the
   // versions being words, so that the bytes left bound the size; one
   // that takes none (a structure with no member) leaves it to the memory
   for( std::uint64_t i = 0 ; i < n ; ++i ) {
    E e{};
    const std::uint64_t at = f_off;
    item( e );
    if( i == 0 )
     require( f_off != at ? fits( n - 1 , 8 )
			  : ( n <= std::uint64_t( x.max_size() ) ) ,
	      "the size of an array" );
    x.push_back( std::move( e ) );
    }
   }
  }
 else if constexpr( detail::IsString< U >::value ) {
  const std::uint64_t n = word();
  require( fits( n , 1 ) , "the size of a string" );
  // by blocks of 4 KB from a stream whose bytes left are unknown, so that
  // a size that it does not back allocates no more than it holds
  const std::size_t B = bounded() ? std::size_t( n ) : std::size_t( 4096 );
  x.clear();
  for( std::size_t i = 0 ; i < n ; ) {
   const std::size_t k = std::min< std::size_t >( B , std::size_t( n ) - i );
   x.resize( i + k );
   bytes( x.data() + i , k );
   i += k;
   }
  skip( 8 );
  }
 else if constexpr( detail::IsStdArray< U >::value || std::is_array_v< U > ) {
  for( auto & e : x )
   item( e );
  }
 else if constexpr( detail::IsPair< U >::value ) {
  item( x.first );
  item( x.second );
  }
 else if constexpr( Persistent< U > ) {
  const std::uint64_t v = word();
  if( ( v < detail::persistOldestVersion< U >() ) ||
      ( v > detail::persistVersion< U >() ) )
   fail( "version " + std::to_string( v ) + " of the " +
	 std::string( U::persistName ) + " in it, this build reads the " +
	 "versions " + std::to_string( detail::persistOldestVersion< U >() ) +
	 " to " + std::to_string( detail::persistVersion< U >() ) );
  const std::uint32_t outer = f_version;  // that of the enclosing one
  f_version = std::uint32_t( v );
  x.persist( *this );
  f_version = outer;
  }
 else if constexpr( detail::HasPersist< U > )
  x.persist( *this );
 else
  static_assert( detail::persistFalse< U > ,
		 "ADS: a member that cannot be persisted" );
 }

/*--------------------------------------------------------------------------*/
/*------------------------------- FUNCTIONS --------------------------------*/
/*--------------------------------------------------------------------------*/

template< Persistent T >
inline void store( const T & x , std::ostream & s , ByteOrder o )
{
 PersistWriter w( s , o );
 detail::PersistIO::write( x , w );
 }

/*--------------------------------------------------------------------------*/

namespace detail
{

/// a file of a name not taken next to \f$ p \f$, removed at the
/// destruction unless it was renamed to \f$ p \f$ [see `store()`]
class PersistTempFile
{
 public:
 explicit PersistTempFile( const std::filesystem::path & p ) : f_target( p ) {
  // the name of the target, a dot and 16 hexadecimal digits of the clock
  // and of a counter of the process, retried while it is taken
  static std::atomic< std::uint64_t > seq{ 0 };
  std::uint64_t h = std::uint64_t(
    std::chrono::steady_clock::now().time_since_epoch().count() );
  for( int t = 0 ; t < 64 ; ++t ) {
   h = persistMix(
     { h , seq.fetch_add( 1 , std::memory_order_relaxed ) ,
       std::uint64_t( reinterpret_cast< std::uintptr_t >( this ) ) } );
   char d[ 17 ];
   for( int i = 0 ; i < 16 ; ++i )
    d[ i ] = "0123456789abcdef"[ ( h >> ( 4 * i ) ) & 15 ];
   d[ 16 ] = 0;
   std::filesystem::path q = p;
   q += std::string( ".ads-" ) + d;
   std::error_code e;
   if( ! std::filesystem::exists( q , e ) && ! e ) {
    f_path = std::move( q );
    return;
    }
   }
  throw( PersistError( "ADS: " + p.string() +
		       ": no free name for the file being written" ) );
  }

 PersistTempFile( const PersistTempFile & ) = delete;
 PersistTempFile & operator=( const PersistTempFile & ) = delete;

 ~PersistTempFile() {
  if( ! f_path.empty() ) {
   std::error_code e;
   std::filesystem::remove( f_path , e );
   }
  }

 /// the path of the new file
 [[nodiscard]] const std::filesystem::path & path( void ) const {
  return( f_path );
  }

 /// the new file renamed to the target, which it replaces
 void commit( void ) {
  std::error_code e;
  std::filesystem::rename( f_path , f_target , e );
  if( e )
   throw( PersistError( "ADS: " + f_target.string() +
			": cannot replace the file: " + e.message() ) );
  f_path.clear();
  }

 private:
 std::filesystem::path f_target;  ///< the file to make or replace
 std::filesystem::path f_path;    ///< the new file, empty once renamed
 };

}  // end( namespace detail )

template< Persistent T >
inline void store( const T & x , const std::filesystem::path & p ,
		   ByteOrder o )
{
 detail::PersistTempFile t( p );
 {
  std::ofstream s( t.path() , std::ios::binary | std::ios::trunc );
  if( ! s )
   throw( PersistError( "ADS: " + p.string() + ": cannot write the file" ) );
  try {
   store( x , s , o );
   s.close();
   if( ! s )
    throw( PersistError( "the stream refused the bytes written" ) );
   }
  catch( const PersistError & e ) {
   throw( PersistError( "ADS: " + p.string() +
			": cannot write the file: " + e.what() ) );
   }
  }
 t.commit();
 }

/*--------------------------------------------------------------------------*/

template< Persistent T >
inline std::vector< std::byte > store( const T & x , ByteOrder o )
{
 std::vector< std::byte > b;
 PersistWriter w( b , o );
 detail::PersistIO::write( x , w );
 return( b );
 }

/*--------------------------------------------------------------------------*/

template< Persistent T >
inline T restore( std::istream & s )
{
 PersistReader r( s , "the stream" );
 return( detail::PersistIO::readStream< T >( r ) );
 }

/*--------------------------------------------------------------------------*/

template< Persistent T >
inline T restore( std::span< const std::byte > b )
{
 PersistReader r( b , "the buffer" );
 return( detail::PersistIO::readBytes< T >( r , true ) );
 }

/*--------------------------------------------------------------------------*/

template< Persistent T >
inline T restore( const std::filesystem::path & p )
{
 std::ifstream s( p , std::ios::binary );
 if( ! s )
  throw( PersistError( "ADS: " + p.string() + ": cannot open the file" ) );
 PersistReader r( s , p.string() );
 detail::PersistIO::file( r , p );
 T x = detail::PersistIO::readStream< T >( r );
 if( s.peek() != std::ifstream::traits_type::eof() )
  throw( PersistError( "ADS: " + p.string() +
		       ": corrupted: bytes after the trailer" ) );
 return( x );
 }

/*--------------------------------------------------------------------------*/

template< Persistent T >
inline T restoreMapped( const std::filesystem::path & p , bool verify )
{
 return( restoreMapped< T >( p , verify ? Verify::checksum : Verify::sizes ) );
 }

/*--------------------------------------------------------------------------*/

template< Persistent T >
inline T restoreMapped( const std::filesystem::path & p , Verify v )
{
 MappedFile m( p );
 const std::span< const std::byte > b = m.bytes();
 PersistReader r( b , p.string() , std::move( m ) );
 T x = detail::PersistIO::readBytes< T >( r , v != Verify::sizes );
 if( ( v == Verify::deep ) && ( ! persistAudit( x ) ) )
  throw( PersistError( "ADS: " + p.string() + ": corrupted: the items " +
		       "break an invariant of the " +
		       std::string( T::persistName ) ) );
 return( x );
 }

/*--------------------------------------------------------------------------*/

}  // end( namespace ADS )

/*--------------------------------------------------------------------------*/
/*------------------------ End File Persistence.tpp ------------------------*/
/*--------------------------------------------------------------------------*/
