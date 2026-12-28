/*--------------------------------------------------------------------------*/
/*------------------------- File RemUnionFind.tpp --------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * The operations of RemUnionFind [see RemUnionFind.h], with their contracts.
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

#include <numeric>

namespace ADS
{

inline RemUnionFind::RemUnionFind( std::size_t n )
    // the limit checked before the parents are allocated
    : f_p( narrow< std::uint32_t >( n ,
				    "RemUnionFind: 2^32 items or more" ) ) ,
      f_count( n )
{
 std::iota( f_p.begin() , f_p.end() , std::uint32_t( 0 ) );
 }

inline std::uint32_t RemUnionFind::grow( std::size_t k )
{
 const std::size_t n = f_p.size();
 checkLimit( k , ( ( std::uint64_t( 1 ) << 32 ) - 1 ) - n ,
	     "RemUnionFind: 2^32 items or more" );
 f_p.reserve( n + k );  // the only step that may throw
 for( std::size_t x = n ; x < n + k ; ++x )
  f_p.push_back( std::uint32_t( x ) );  // a root, not below its child
 f_count += k;
 ADS_INVARIANT( ( f_p.size() > 4096 ) || forest() );
 return( std::uint32_t( n ) );
 }

inline std::size_t RemUnionFind::n( void ) const
{
 return( f_p.size() );
 }

inline std::size_t RemUnionFind::count( void ) const
{
 return( f_count );
 }

inline std::uint32_t RemUnionFind::parent( std::uint32_t x ) const
{
 ADS_PRE( x < f_p.size() );
 return( f_p[ x ] );
 }

inline std::uint32_t RemUnionFind::find( std::uint32_t x )
{
 ADS_PRE( x < f_p.size() );
 std::uint32_t * p = f_p.data();
 while( p[ x ] != x ) {  // the halving of the path
  const std::uint32_t g = p[ p[ x ] ];
  p[ x ] = g;
  x = g;
  }
 ADS_POST( f_p[ x ] == x );
 return( x );
 }

inline bool RemUnionFind::merge( std::uint32_t x , std::uint32_t y )
{
 ADS_PRE( ( x < f_p.size() ) && ( y < f_p.size() ) );
 std::uint32_t * p = f_p.data();
 std::uint32_t a = x , b = y;
 bool joined = false;
 while( p[ a ] != p[ b ] ) {
  if( p[ a ] > p[ b ] )  // a has the smaller parent
   std::swap( a , b );
  if( a == p[ a ] ) {  // a root: under the other one
   p[ a ] = p[ b ];
   joined = true;
   break;
   }
  const std::uint32_t z = p[ a ];  // the splicing
  p[ a ] = p[ b ];
  a = z;
  }
 f_count -= joined ? 1 : 0;
 ADS_POST( root( x ) == root( y ) );
 ADS_INVARIANT( ( f_p.size() > 4096 ) || forest() );
 return( joined );
 }

inline bool RemUnionFind::same( std::uint32_t x , std::uint32_t y )
{
 ADS_PRE( ( x < f_p.size() ) && ( y < f_p.size() ) );
 return( find( x ) == find( y ) );
 }

inline std::uint32_t RemUnionFind::root( std::uint32_t x ) const
{
 while( f_p[ x ] != x )
  x = f_p[ x ];
 return( x );
 }

inline bool RemUnionFind::forest( void ) const
{
 std::size_t roots = 0;
 for( std::size_t x = 0 ; x < f_p.size() ; ++x ) {
  if( f_p[ x ] < x )
   return( false );
  roots += f_p[ x ] == x ? 1 : 0;
  }
 return( roots == f_count );
 }

/*--------------------------------------------------------------------------*/

}  // end( namespace ADS )

/*--------------------------------------------------------------------------*/
/*----------------------- End File RemUnionFind.tpp ------------------------*/
/*--------------------------------------------------------------------------*/
