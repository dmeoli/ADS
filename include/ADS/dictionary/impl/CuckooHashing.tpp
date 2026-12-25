/*--------------------------------------------------------------------------*/
/*------------------------- File CuckooHashing.tpp -------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * The operations of CuckooHashTable [see CuckooHashing.h], with their
 * contracts.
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

template< class K , class V , class H , class A >
CuckooHashTable< K , V , H , A >::CuckooHashTable( std::size_t m ,
						   double maxLoad ,
						std::size_t s ,
						std::uint64_t seed , H h ,
						const A & alloc )
    : f_T( m + s , alloc ) , f_m( m ) , f_m0( m ) , f_s( s ) ,
      f_maxLoad( maxLoad ) ,
      f_seeds( seed ) , f_g1( f_seeds() ) , f_g2( f_seeds() ) , f_h( h )
{
 ADS_PRE( ( m >= 2 ) && ( maxLoad > 0 ) && ( maxLoad < 0.5 ) );
 }

template< class K , class V , class H , class A >
void CuckooHashTable< K , V , H , A >::draw( void )
{
 f_g1 = TabulationHash( f_seeds() );
 f_g2 = TabulationHash( f_seeds() );
 }

template< class K , class V , class H , class A >
std::size_t CuckooHashTable< K , V , H , A >::place( const K & k ,
						     int i ) const
{
 const auto x = std::uint64_t( f_h( k ) );
 return( std::size_t( ( i ? f_g2( x ) : f_g1( x ) ) % f_m ) );
 }

template< class K , class V , class H , class A >
std::optional< std::size_t >
CuckooHashTable< K , V , H , A >::find( const K & k ) const
{
 for( int i = 0 ; i < 2 ; ++i ) {
  const std::size_t p = place( k , i );
  if( f_T[ p ].full && ( f_T[ p ].key == k ) )
   return( p );
  }
 for( std::size_t p = f_m ; p < f_T.size() ; ++p )  // the stash
  if( f_T[ p ].full && ( f_T[ p ].key == k ) )
   return( p );
 return( std::nullopt );
 }

template< class K , class V , class H , class A >
bool CuckooHashTable< K , V , H , A >::walk( Cell & c )
{
 std::size_t p = place( c.key , 0 );
 if( ! f_T[ p ].full ) {
  f_T[ p ] = std::move( c );
  return( true );
  }
 const std::size_t q = place( c.key , 1 );
 if( ! f_T[ q ].full ) {
  f_T[ q ] = std::move( c );
  return( true );
  }
 // the bound 3 log_g m of Pagh and Rodler, m >= g n with g = 1 / ( 2
 // maxLoad ) the slack of the load, at least the 8 log2 m + 16 that suits
 // the small tables
 const double g = 1 / ( 2 * f_maxLoad );
 const int maxLoop = std::max(
   8 * int( std::bit_width( f_m - 1 ) ) + 16 ,
   int( std::ceil( 3 * std::log( double( f_m ) ) / std::log( g ) ) ) );
 for( int t = 0 ; t < maxLoop ; ++t ) {
  std::swap( c , f_T[ p ] );  // c is the key evicted from p
  ++f_evictions;
  const std::size_t a = place( c.key , 0 );
  p = a == p ? place( c.key , 1 ) : a;  // to its other place
  if( ! f_T[ p ].full ) {
   f_T[ p ] = std::move( c );
   return( true );
   }
  }
 return( false );
 }

template< class K , class V , class H , class A >
bool CuckooHashTable< K , V , H , A >::settle( Cell & c )
{
 if( walk( c ) )
  return( true );
 for( std::size_t p = f_m ; p < f_T.size() ; ++p )  // the stash
  if( ! f_T[ p ].full ) {
   f_T[ p ] = std::move( c );
   return( true );
   }
 return( false );
 }

template< class K , class V , class H , class A >
void CuckooHashTable< K , V , H , A >::rebuild( std::size_t m ,
					     const Cell * extra )
{
 // the new places filled with copies of the pairs, the old ones and the
 // functions kept until the end, so that a copy, a hash or an allocation
 // that throws leaves the table as it was
 auto old = detail::emptyLike( f_T );
 old.swap( f_T );
 const std::size_t m0 = f_m;
 const TabulationHash g1 = f_g1 , g2 = f_g2;
 try {
  // at most kReseeds pairs of functions: no function separates the keys
  // of equal hashes, which then go to new places at the end of the stash
  for( int r = 1 ; ; ++r ) {
   f_m = m;
   f_T.assign( m + f_s , Cell() );
   draw();
   auto put = [ & ]( const Cell & o ) {
    Cell c = o;
    if( settle( c ) )
     return( true );
    if( r < kReseeds )
     return( false );
    f_T.push_back( std::move( c ) );
    return( true );
    };
   bool ok = true;
   for( std::size_t i = 0 ; ok && ( i < old.size() ) ; ++i )
    if( old[ i ].full )
     ok = put( old[ i ] );
   if( ok && extra )
    ok = put( *extra );
   if( ok )
    break;
   ++f_rehashes;
   }
  }
 catch( ... ) {
  f_T.swap( old );
  f_m = m0;
  f_g1 = g1;
  f_g2 = g2;
  throw;
  }
 }

template< class K , class V , class H , class A >
std::optional< V > CuckooHashTable< K , V , H ,
				    A >::lookup( const K & k ) const
{
 const auto p = find( k );
 return( p ? std::optional< V >( f_T[ *p ].value ) : std::nullopt );
 }

template< class K , class V , class H , class A >
void CuckooHashTable< K , V , H , A >::insert( const K & k , const V & v )
{
 if( const auto p = find( k ) )
  f_T[ *p ].value = v;
 else {
  if( double( f_n + 1 ) > f_maxLoad * double( f_m ) )
   rebuild( 2 * f_m , nullptr );  // the global rebuilding
  Cell c{ true , k , v };
  if( ! settle( c ) ) {          // c holds the homeless key
   if( f_T.size() > f_m + f_s )  // the functions have already failed
    f_T.push_back( std::move( c ) );
   else {
    ++f_rehashes;
    f_T.reserve( f_T.size() + 1 );  // the stash takes c if it throws
    try {
     rebuild( f_m , &c );
     }
    catch( ... ) {  // the table as it was, c in its stash
     f_T.push_back( std::move( c ) );
     ++f_n;
     throw;
     }
    }
   }
  ++f_n;
  }
 ADS_POST( contains( k ) );
 ADS_INVARIANT( placed( k ) );
 }

template< class K , class V , class H , class A >
void CuckooHashTable< K , V , H , A >::remove( const K & k )
{
 const detail::Kept k0( k );  // k may be the key removed
 if( const auto p = find( k ) ) {
  f_T[ *p ] = Cell();
  --f_n;
  if( ( f_m > f_m0 ) && ( double( f_n ) < f_maxLoad * double( f_m ) / 4 ) )
   rebuild( std::max( f_m0 , f_m / 2 ) , nullptr );
  }
 ADS_POST( ! contains( *k0 ) );
 ADS_INVARIANT( placed( *k0 ) );
 }

template< class K , class V , class H , class A >
bool CuckooHashTable< K , V , H , A >::contains( const K & k ) const
{
 return( find( k ).has_value() );
 }

template< class K , class V , class H , class A >
std::size_t CuckooHashTable< K , V , H , A >::size( void ) const
{
 return( f_n );
 }

template< class K , class V , class H , class A >
std::size_t CuckooHashTable< K , V , H , A >::capacity( void ) const
{
 return( f_m );
 }

template< class K , class V , class H , class A >
std::size_t CuckooHashTable< K , V , H , A >::rehashes( void ) const
{
 return( f_rehashes );
 }

template< class K , class V , class H , class A >
std::size_t CuckooHashTable< K , V , H , A >::evictions( void ) const
{
 return( f_evictions );
 }

template< class K , class V , class H , class A >
std::size_t CuckooHashTable< K , V , H , A >::stashed( void ) const
{
 std::size_t c = 0;
 for( std::size_t p = f_m ; p < f_T.size() ; ++p )
  c += f_T[ p ].full;
 return( c );
 }

template< class K , class V , class H , class A >
bool CuckooHashTable< K , V , H , A >::placed( const K & k ) const
{
 std::size_t c = 0;  // k at most once
 const std::size_t p1 = place( k , 0 ) , p2 = place( k , 1 );
 c += f_T[ p1 ].full && ( f_T[ p1 ].key == k );
 if( p2 != p1 )
  c += f_T[ p2 ].full && ( f_T[ p2 ].key == k );
 for( std::size_t p = f_m ; p < f_T.size() ; ++p )
  c += f_T[ p ].full && ( f_T[ p ].key == k );
 if( c > 1 )
  return( false );
 if( f_T.size() > 1024 )  // a long sequence stays linear
  return( true );
 std::size_t n = 0;
 for( std::size_t p = 0 ; p < f_T.size() ; ++p )
  if( f_T[ p ].full ) {
   const auto q = find( f_T[ p ].key );
   if( ! q || ( *q != p ) )
    return( false );
   ++n;
   }
 return( n == f_n );
 }

/*--------------------------------------------------------------------------*/

}  // end( namespace ADS )

/*--------------------------------------------------------------------------*/
/*----------------------- End File CuckooHashing.tpp -----------------------*/
/*--------------------------------------------------------------------------*/
