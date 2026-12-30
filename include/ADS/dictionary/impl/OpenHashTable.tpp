/*--------------------------------------------------------------------------*/
/*------------------------- File OpenHashTable.tpp -------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * The operations of Probing and of OpenHashTable [see OpenHashTable.h],
 * with their contracts.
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

/*--------------------------------------------------------------------------*/
/*------------------------------- PROBING ----------------------------------*/
/*--------------------------------------------------------------------------*/

inline Probing::Probing( Kind k , long c1 , long c2 )
    : f_kind( k ) , f_c1( c1 ) , f_c2( c2 )
{ }

inline Probing Probing::linear( long delta )
{
 return( Probing( Kind::LINEAR , delta , 0 ) );
 }

inline Probing Probing::quadratic( long c1 , long c2 )
{
 return( Probing( Kind::QUADRATIC , c1 , c2 ) );
 }

inline Probing Probing::double_hashing( void )
{
 return( Probing( Kind::DOUBLE , 0 , 0 ) );
 }

inline Probing Probing::double_hashing( Step g )
{
 Probing p( Kind::DOUBLE , 0 , 0 );
 p.f_g = std::move( g );
 return( p );
 }

inline Probing Probing::triangular( void )
{
 return( Probing( Kind::TRIANGULAR , 0 , 0 ) );
 }

inline Probing Probing::pseudo_random( unsigned long seed )
{
 Probing p( Kind::RANDOM , 0 , 0 );
 p.f_seed = seed;
 return( p );
 }

inline Probing::Kind Probing::kind( void ) const
{
 return( f_kind );
 }

inline std::size_t Probing::at( std::size_t h , std::size_t i ,
				std::size_t m ) const
{
 ADS_PRE( m > 0 );
 const std::size_t h0 = h % m;
 std::size_t r;
 // the products modulo m exact also past 2^32 places [see product()]
 switch( f_kind ) {
  case( Kind::LINEAR ):
   r = ( h0 + product( mod( f_c1 , m ) , i % m , m ) ) % m;
   break;
  case( Kind::QUADRATIC ): {
   const std::size_t j = i % m;
   r = ( h0 + product( mod( f_c1 , m ) , j , m ) ) % m;
   r = ( r + product( mod( f_c2 , m ) , product( j , j , m ) , m ) ) % m;
   break;
   }
  case( Kind::TRIANGULAR ): {  // j ( j + 1 ) / 2, the even factor halved
   const std::size_t j = i % ( 2 * m );
   r = ( h0 + ( j % 2 ? product( j , ( j + 1 ) / 2 , m )
		      : product( j / 2 , j + 1 , m ) ) ) %
       m;
   break;
   }
  case( Kind::RANDOM ):
   r = ( h0 + permutation( m )[ i % m ] ) % m;
   break;
  default:
   r = ( h0 + product( step( f_g ? f_g( h ) : h , m ) % m , i % m , m ) ) % m;
  }
 ADS_POST( r < m );
 return( r );
 }

inline std::size_t Probing::step( std::size_t h , std::size_t m )
{
 ADS_PRE( m > 0 );
 if( m == 1 )
  return( 1 );
 if( is_pow2( m ) )
  return( ( ( h / m ) % m ) | 1 );
 return( 1 + h % ( m - 1 ) );
 }

inline std::size_t Probing::stride( std::size_t h , std::size_t m ) const
{
 ADS_PRE( m > 0 );
 switch( f_kind ) {
  case( Kind::LINEAR ):
   return( mod( f_c1 , m ) );
  case( Kind::DOUBLE ):
   return( step( f_g ? f_g( h ) : h , m ) % m );
  default:
   return( 0 );
  }
 }

inline bool Probing::works( std::size_t m ) const
{
 if( m == 0 )
  return( false );
 switch( f_kind ) {
  case( Kind::LINEAR ):
   return( std::gcd( mod( f_c1 , m ) , m ) == 1 );
  case( Kind::QUADRATIC ):
   return( is_prime( m ) );
  case( Kind::TRIANGULAR ):
   return( is_pow2( m ) );
  case( Kind::RANDOM ):
   return( true );
  default:
   return( ( m == 1 ) || is_prime( m ) || is_pow2( m ) );
  }
 }

inline void Probing::check( std::size_t m ) const
{
 ADS_PRE( works( m ) );
 }

inline void Probing::prepare( std::size_t m )
{
 if( f_kind == Kind::RANDOM )
  static_cast< void >( permutation( m ) );
 }

inline const std::vector< std::size_t > &
Probing::permutation( std::size_t m ) const
{
 if( f_m != m ) {  // Fisher-Yates on 1 , ... , m - 1
  f_p.resize( m );
  for( std::size_t i = 0 ; i < m ; ++i )
   f_p[ i ] = i;
  std::mt19937_64 g( f_seed ^ ( 0x9e3779b97f4a7c15ULL * m ) );
  for( std::size_t i = m - 1 ; i > 1 ; --i )
   std::swap( f_p[ i ] , f_p[ 1 + detail::uniformIndex( g , i ) ] );
  f_m = m;
  }
 return( f_p );
 }

inline std::size_t Probing::mod( long c , std::size_t m )
{
 // in std::size_t, which a long need not hold (32 bits where size_t has
 // 64), and by | c | - 1 for a negative c, which does not overflow
 if( c >= 0 )
  return( std::size_t( c ) % m );
 const std::size_t r = std::size_t( -( c + 1 ) ) % m;
 return( m - 1 - r );
 }

/*--------------------------------------------------------------------------*/
/*---------------------------- THE DICTIONARY ------------------------------*/
/*--------------------------------------------------------------------------*/

template< class K , class V , class H >
OpenHashTable< K , V , H >::OpenHashTable( std::size_t m , Probing probe ,
					 bool restructure , H h )
    : f_T( m ) , f_probe( probe ) , f_m0( m ) , f_restructure( restructure ) ,
      f_h( h )
{
 ADS_PRE( ( m > 0 ) && f_probe.works( m ) );
 // a place( k , m ) needs a power of two, and so does every size that the
 // table grows to, which the inspection must then work with as well
 if constexpr( PlaceHash< H , K > )
  ADS_PRE( is_pow2( m ) && f_probe.works( 2 * m ) );
 if( f_probe.kind() == Probing::Kind::LINEAR )
  f_linear = f_probe.stride( 0 , m );
 f_probe.prepare( m );  // the const lookups only read it
 }

template< class K , class V , class H >
std::optional< V > OpenHashTable< K , V , H >::lookup( const K & k ) const
{
 const auto i = scan< false >( k );
 if( is( i , k ) )
  return( f_T[ i ].value );
 return( std::nullopt );
 }

template< class K , class V , class H >
void OpenHashTable< K , V , H >::insert( const K & k , const V & v )
{
 const auto i = scan< true >( k );
 auto & c = f_T[ i ];
 if( c.slot == Slot::FULL && ! ( c.key == k ) )
  throw( std::overflow_error( "ADS::OpenHashTable::insert: no place" ) );
 if( c.slot != Slot::FULL ) {
  if( c.slot == Slot::DELETED )
   --f_deleted;
  ++f_size;
  }
 c = { Slot::FULL , k , v };
 if( f_restructure && ( 2 * ( f_size + f_deleted ) > f_T.size() ) )
  // the deleted places go away; the size doubles unless the keys are at
  // most a quarter of it
  rebuild( 4 * f_size > f_T.size() ? resized( f_T.size() , true , f_m0 )
				   : f_T.size() );
 ADS_POST( where( k ) < f_T.size() );
 ADS_INVARIANT( consistent( k ) );
 }

template< class K , class V , class H >
void OpenHashTable< K , V , H >::remove( const K & k )
{
 const detail::Kept k0( k );  // k may be the key removed
 const auto i = scan< false >( k );
 if( ! is( i , k ) )
  return;
 f_T[ i ].slot = Slot::DELETED;
 --f_size;
 ++f_deleted;
 if( f_restructure && ( f_T.size() > f_m0 ) && ( 8 * f_size < f_T.size() ) )
  rebuild( resized( f_T.size() , false , f_m0 ) );
 ADS_POST( where( *k0 ) == f_T.size() );
 ADS_INVARIANT( consistent( *k0 ) );
 }

template< class K , class V , class H >
bool OpenHashTable< K , V , H >::contains( const K & k ) const
{
 return( is( scan< false >( k ) , k ) );
 }

template< class K , class V , class H >
std::size_t OpenHashTable< K , V , H >::size( void ) const
{
 return( f_size );
 }

template< class K , class V , class H >
bool OpenHashTable< K , V , H >::empty( void ) const
{
 return( f_size == 0 );
 }

template< class K , class V , class H >
std::size_t OpenHashTable< K , V , H >::capacity( void ) const
{
 return( f_T.size() );
 }

template< class K , class V , class H >
double OpenHashTable< K , V , H >::load( void ) const
{
 return( double( f_size ) / f_T.size() );
 }

template< class K , class V , class H >
template< class F >
void OpenHashTable< K , V , H >::forEach( F && f ) const
{
 for( const auto & c : f_T )
  if( c.slot == Slot::FULL )
   f( c.key , c.value );
 }

template< class K , class V , class H >
typename OpenHashTable< K , V , H >::Slot
OpenHashTable< K , V , H >::slot( std::size_t i ) const
{
 ADS_PRE( i < f_T.size() );
 return( f_T[ i ].slot );
 }

template< class K , class V , class H >
const K & OpenHashTable< K , V , H >::keyAt( std::size_t i ) const
{
 ADS_PRE( ( i < f_T.size() ) && ( f_T[ i ].slot == Slot::FULL ) );
 return( f_T[ i ].key );
 }

template< class K , class V , class H >
std::size_t OpenHashTable< K , V , H >::probes( void ) const
{
 return( f_probes.n.load( std::memory_order_relaxed ) );
 }

template< class K , class V , class H >
std::size_t OpenHashTable< K , V , H >::restructures( void ) const
{
 return( f_rebuilds );
 }

template< class K , class V , class H >
std::size_t OpenHashTable< K , V , H >::moved( void ) const
{
 return( f_moved );
 }

/*--------------------------------------------------------------------------*/
/*------------------------------ THE PLACES --------------------------------*/
/*--------------------------------------------------------------------------*/

template< class K , class V , class H >
bool OpenHashTable< K , V , H >::is( std::size_t i , const K & k ) const
{
 return( ( f_T[ i ].slot == Slot::FULL ) && ( f_T[ i ].key == k ) );
 }

template< class K , class V , class H >
std::size_t OpenHashTable< K , V , H >::hashOf( const K & k ) const
{
 if constexpr( PlaceHash< H , K > ) {
  // the place p on m = 2^d places, and above it the d bits of the hash
  // that follow those of the place, from which Probing::step() takes the
  // step of the double hashing [see stride()]: p + 2^d s modulo 2^64,
  // whose remainder modulo m is p, and whose quotient is s modulo
  // 2^( 64 - d ); the shifts are defined also for d = 0, where s = 0
  const std::size_t m = f_T.size();
  const std::size_t p = f_h.place( k , m );
  if( f_probe.kind() != Probing::Kind::DOUBLE )
   return( p );  // the other inspections read p alone
  const int d = std::countr_zero( m );
  std::uint64_t s;
  if constexpr( std::is_invocable_r_v< std::uint64_t , const H & ,
				       const K & > )
   s = ( ( std::uint64_t( f_h( k ) ) << d ) >> ( 63 - d ) ) >> 1;
  else {
   // the places of the table of m^2 places, or of half the range of
   // std::size_t (2^63 on 64 bits) where m^2 does not fit in it
   constexpr int W = std::numeric_limits< std::size_t >::digits;
   s = f_h.place( k , d < W / 2 ? m * m : std::size_t( 1 ) << ( W - 1 ) ) % m;
   }
  return( p + std::size_t( s << d ) );
  }
 else
  return( f_h( k ) );
 }

template< class K , class V , class H >
template< bool Insert >
std::size_t OpenHashTable< K , V , H >::scan( const K & k ) const
{
 const std::size_t m = f_T.size();
 const std::size_t h = hashOf( k );
 long firstDeleted = -1;  // tracked by an insertion only
 std::size_t i = 0;
 std::size_t j = h % m;  // H( k , 0 ) = H0( k )
 ADS_AUDIT( j == f_probe.at( h , 0 , m ) );
 const std::size_t s = f_probe.kind() == Probing::Kind::LINEAR
			 ? f_linear
			 : f_probe.stride( h , m );  // 0 if not constant
 while( ! is( j , k ) && ( f_T[ j ].slot != Slot::NIL ) && ( i < m ) ) {
  if constexpr( Insert )
   if( ( f_T[ j ].slot == Slot::DELETED ) && ( firstDeleted == -1 ) )
    firstDeleted = long( j );
  ++i;
  if( s ) {  // H( k , i - 1 ) + s mod m
   j += s;
   if( j >= m )
    j -= m;
   }
  else
   j = f_probe.at( h , i , m );
  ADS_AUDIT( j == f_probe.at( h , i , m ) );
  }
 f_probes.n.store( std::min( i + 1 , m ) , std::memory_order_relaxed );
 if( Insert && ! is( j , k ) && ( firstDeleted != -1 ) )
  return( std::size_t( firstDeleted ) );
 return( j );
 }

template< class K , class V , class H >
std::size_t OpenHashTable< K , V , H >::where( const K & k ) const
{
 const std::size_t m = f_T.size() , h = hashOf( k );
 for( std::size_t i = 0 ; i < m ; ++i ) {
  const std::size_t j = f_probe.at( h , i , m );
  if( is( j , k ) )
   return( j );
  if( f_T[ j ].slot == Slot::NIL )
   break;
  }
 return( m );
 }

template< class K , class V , class H >
bool OpenHashTable< K , V , H >::consistent( const K & k ) const
{
 const std::size_t m = f_T.size();
 if( m > 1024 ) {
  const std::size_t h = hashOf( k );
  for( std::size_t i = 0 ; i < m ; ++i ) {
   const std::size_t j = f_probe.at( h , i , m );
   if( f_T[ j ].slot == Slot::NIL )
    break;
   if( ( f_T[ j ].slot == Slot::FULL ) && ( where( f_T[ j ].key ) != j ) )
    return( false );
   }
  return( true );
  }
 std::size_t full = 0 , deleted = 0;
 for( std::size_t i = 0 ; i < m ; ++i )
  if( f_T[ i ].slot == Slot::FULL ) {
   ++full;
   if( where( f_T[ i ].key ) != i )
    return( false );
   }
  else
   deleted += f_T[ i ].slot == Slot::DELETED;
 return( ( full == f_size ) && ( deleted == f_deleted ) );
 }

template< class K , class V , class H >
void OpenHashTable< K , V , H >::rebuild( std::size_t m )
{
 while( ! f_probe.works( m ) )  // a linear step that m divides
  m = next_prime( m + 1 );
 f_probe.check( m );
 if( f_probe.kind() == Probing::Kind::LINEAR )
  f_linear = f_probe.stride( 0 , m );
 f_probe.prepare( m );  // the const lookups only read it
 std::vector< Cell > T( m );
 std::swap( f_T , T );
 f_size = f_deleted = 0;
 for( auto & c : T )
  if( c.slot == Slot::FULL ) {
   f_T[ scan< true >( c.key ) ] = c;
   ++f_size;
   }
 ++f_rebuilds;
 f_moved += f_size;
 }

template< class K , class V , class H >
const K * OpenHashTable< K , V , H >::findKey( const K & k ) const
{
 const auto i = scan< false >( k );
 return( is( i , k ) ? &f_T[ i ].key : nullptr );
 }

/*--------------------------------------------------------------------------*/

}  // end( namespace ADS )

/*--------------------------------------------------------------------------*/
/*----------------------- End File OpenHashTable.tpp -----------------------*/
/*--------------------------------------------------------------------------*/
