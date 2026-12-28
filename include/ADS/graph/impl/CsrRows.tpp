/*--------------------------------------------------------------------------*/
/*---------------------------- File CsrRows.tpp ----------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * The functions of CsrRows.h, with their contracts.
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

template< class O , class Arcs , class Put >
void scatterRows( std::size_t n , O * off , Arcs && arcs , Put && put )
{
 std::fill( off , off + n + 1 , O( 0 ) );
 arcs( [ & ]( auto u , auto &&... ) {
  ADS_PRE( std::cmp_greater_equal( u , 0 ) && std::cmp_less( u , n ) );
  ++off[ std::size_t( u ) + 1 ];
  } );
 for( std::size_t u = 1 ; u <= n ; ++u )
  off[ u ] += off[ u - 1 ];
 // off[ u ] the first free place of the row of u, then, at the end, the
 // first place of the row of u + 1
 arcs( [ & ]( auto u , auto &&... x ) {
  put( off[ std::size_t( u ) ]++ , std::forward< decltype( x ) >( x )... );
  } );
 for( std::size_t u = n ; u > 0 ; --u )
  off[ u ] = off[ u - 1 ];
 off[ 0 ] = O( 0 );
 }

/*--------------------------------------------------------------------------*/

template< class O , class Key , class A , class V >
void sortRows( std::size_t n , const O * off , Key && key , A * a , V * v )
{
 constexpr bool values = ! std::is_same_v< V , std::monostate >;
 using T = std::conditional_t< values , V , char >;
 constexpr std::size_t kInsertion = 16;
 std::vector< std::size_t > rows;  // the long rows out of order
 std::size_t L = 0;                // their arcs
 std::size_t kmax = 0;             // the largest of their keys
 for( std::size_t u = 0 ; u < n ; ++u ) {
  const std::size_t b = std::size_t( off[ u ] ) ,
		    e = std::size_t( off[ u + 1 ] );
  ADS_PRE( b <= e );
  if( e - b < 2 )
   continue;
  if( e - b > kInsertion ) {
   bool sorted = true;
   std::size_t mx = std::size_t( key( a[ b ] ) );
   for( std::size_t k = b + 1 ; k < e ; ++k ) {
    ADS_PRE( key( a[ k ] ) >= 0 );
    sorted = sorted && ! ( key( a[ k ] ) < key( a[ k - 1 ] ) );
    mx = std::max( mx , std::size_t( key( a[ k ] ) ) );
    }
   if( ! sorted ) {
    rows.push_back( u );
    L += e - b;
    kmax = std::max( kmax , mx );
    }
   continue;
   }
  // by insertion, each arc moved past those of greater key
  for( std::size_t i = b + 1 ; i < e ; ++i ) {
   if( ! ( key( a[ i ] ) < key( a[ i - 1 ] ) ) )
    continue;
   A x = std::move( a[ i ] );
   T y{};
   if constexpr( values )
    y = std::move( v[ i ] );
   // the arcs of greater key moved up by one, down to the first of the row
   // at most, which is tested once so that the loop needs no bound (a few
   // arcs: a loop rather than a call of memmove)
   const bool front = key( x ) < key( a[ b ] );
   std::size_t j = i;
   do {
    a[ j ] = std::move( a[ j - 1 ] );
    if constexpr( values )
     v[ j ] = std::move( v[ j - 1 ] );
    --j;
    } while( front ? ( j > b ) : ( key( x ) < key( a[ j - 1 ] ) ) );
   a[ j ] = std::move( x );
   if constexpr( values )
    v[ j ] = std::move( y );
   }
  }
 if( rows.empty() )
  return;
 if( ( 4 * L >= kmax + 1 ) &&
     ( std::uint64_t( rows.size() ) <=
       std::numeric_limits< std::uint32_t >::max() ) ) {
  // many arcs in long rows: the two passes of counting sort of the arcs
  // of those rows, by key into a buffer, then by row, stably, back into
  // their places, in O( kmax + L ) time
  std::vector< std::size_t > at( kmax + 2 , 0 );
  for( const std::size_t u : rows )
   for( std::size_t k = std::size_t( off[ u ] ) ;
	k < std::size_t( off[ u + 1 ] ) ; ++k )
    ++at[ std::size_t( key( a[ k ] ) ) + 1 ];
  for( std::size_t h = 1 ; h <= kmax + 1 ; ++h )
   at[ h ] += at[ h - 1 ];
  std::vector< A , MappableAllocator< A , false > > ta( L );
  std::vector< T , MappableAllocator< T , false > > tv( values ? L : 0 );
  std::vector< std::uint32_t , MappableAllocator< std::uint32_t , false > > tr(
    L );
  std::vector< std::size_t > next( rows.size() );  // the free place of each
  for( std::size_t r = 0 ; r < rows.size() ; ++r ) {
   next[ r ] = std::size_t( off[ rows[ r ] ] );
   for( std::size_t k = next[ r ] ; k < std::size_t( off[ rows[ r ] + 1 ] ) ;
	++k ) {
    const std::size_t p = at[ std::size_t( key( a[ k ] ) ) ]++;
    ta[ p ] = std::move( a[ k ] );
    if constexpr( values )
     tv[ p ] = std::move( v[ k ] );
    tr[ p ] = std::uint32_t( r );
    }
   }
  for( std::size_t p = 0 ; p < L ; ++p ) {
   const std::size_t q = next[ tr[ p ] ]++;
   a[ q ] = std::move( ta[ p ] );
   if constexpr( values )
    v[ q ] = std::move( tv[ p ] );
   }
  return;
  }
 // a few arcs in long rows: each row by an indirect stable sort
 std::vector< std::size_t > idx;
 std::vector< A > ta;
 std::vector< T > tv;
 for( const std::size_t u : rows ) {
  const std::size_t b = std::size_t( off[ u ] ) ,
		    e = std::size_t( off[ u + 1 ] );
  idx.resize( e - b );
  for( std::size_t k = 0 ; k < e - b ; ++k )
   idx[ k ] = b + k;
  std::stable_sort( idx.begin() , idx.end() ,
		    [ & ]( std::size_t x , std::size_t y ) {
		     return( key( a[ x ] ) < key( a[ y ] ) );
		     } );
  ta.clear();
  for( const std::size_t k : idx )
   ta.push_back( std::move( a[ k ] ) );
  std::move( ta.begin() , ta.end() , a + b );
  if constexpr( values ) {
   tv.clear();
   for( const std::size_t k : idx )
    tv.push_back( std::move( v[ k ] ) );
   std::move( tv.begin() , tv.end() , v + b );
   }
  }
 }

/*--------------------------------------------------------------------------*/

}  // end( namespace ADS )

/*--------------------------------------------------------------------------*/
/*-------------------------- End File CsrRows.tpp --------------------------*/
/*--------------------------------------------------------------------------*/
