/*--------------------------------------------------------------------------*/
/*--------------------------- File rankerror.cpp ---------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * The rank error of the MultiQueue [see MultiQueue.h], a count and not a
 * time, in the sequential simulation of Rihani, Sanders and Dementiev
 * (SPAA 2015, section 6.2 and Table 1): one thread drives a MultiQueue of
 * c p queues with no stickiness (s = 1), filled with n0 pairs whose keys
 * are uniform in [ 0 , 10^8 ], and then makes m operations alternating a
 * push of a key uniform in [ 0 , 10^8 ] and a pop; an order-statistic
 * B-tree of ADS [see BTreeMap.h] keeps the pairs present on the side, and
 * the rank error of a pop that returns the key k is the number of the
 * pairs present with a key less than k, 0 for an exact pop. For each c and
 * p it prints the quartiles (the item of place floor( q ( d - 1 ) ) of the
 * d errors sorted, for q = 0, 1/4, 1/2, 3/4, 1) and the mean, next to the
 * quartiles of Table 1 of the paper where it gives them (p = 56 and 256),
 * as a Markdown table:
 *
 *   rankerror [ -s seed ] [ -m ops ] [ -n prefill ] [ -c c... ] p...
 *
 * with m = 10^7, n0 = 10^6, c = 2 4 and p = 56 256 by default (the
 * parameters of the paper). The queues of ADS are drawn as two distinct
 * ones, those of the paper by two independent draws.
 *
 * \see H. Rihani, P. Sanders, R. Dementiev, MultiQueues: simple relaxed
 *      concurrent priority queues, Proceedings of the 27th ACM Symposium on
 *      Parallelism in Algorithms and Architectures (SPAA), 80-82, 2015,
 *      doi:10.1145/2755573.2755616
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

#include "ADS/concurrent/MultiQueue.h"
#include "ADS/tree/BTreeMap.h"

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <functional>
#include <random>
#include <string>
#include <utility>
#include <vector>

namespace
{

/// the quartiles of Table 1 of the paper: c , p , 0% , 25% , 50% , 75% ,
/// 100%
const long kPaper[][ 7 ] = { { 2 , 56 , 0 , 17 , 46 , 111 , 1522 } ,
			     { 4 , 56 , 0 , 34 , 92 , 223 , 3035 } ,
			     { 2 , 256 , 0 , 79 , 213 , 513 , 7043 } ,
			     { 4 , 256 , 0 , 158 , 427 , 1028 , 15224 } };

/// the rank errors of the m operations after a fill of n0, on c p queues
std::vector< std::uint32_t > errors( std::size_t c , std::size_t p ,
				     std::size_t m , std::size_t n0 ,
				     unsigned seed )
{
 using Key = std::pair< std::uint32_t , std::uint64_t >;  // key , id
 ADS::BTreeMap< Key , char , std::less< Key > , 512 , true > S;
 ADS::MultiQueue< std::uint32_t , std::uint64_t > Q( c * p , 1 , seed );
 auto h = Q.handle();
 std::mt19937_64 g( seed );
 std::uniform_int_distribution< std::uint32_t > key( 0 , 100000000 );
 std::uint64_t id = 0;
 const auto push = [ & ]( void ) {
  const std::uint32_t k = key( g );
  ++id;  // from 1, so that ( k , 0 ) is below every pair of key k
  h.push( k , id );
  S.insert( Key( k , id ) , 0 );
  };
 for( std::size_t i = 0 ; i < n0 ; ++i )
  push();
 std::vector< std::uint32_t > E;
 E.reserve( m / 2 + 1 );
 for( std::size_t i = 0 ; i < m ; ++i )
  if( i % 2 == 0 )
   push();
  else {
   const auto e = h.tryPop();
   if( ! e )
    continue;
   E.push_back( std::uint32_t( S.rank( Key( e->key , 0 ) ) ) );
   S.remove( Key( e->key , e->item ) );
   }
 return( E );
 }

}  // end( namespace )

/*--------------------------------------------------------------------------*/

int main( int argc , char ** argv )
{
 unsigned seed = 1;
 std::size_t m = 10000000 , n0 = 1000000;
 std::vector< std::size_t > C , P;
 for( int i = 1 ; i < argc ; ++i ) {
  const std::string a = argv[ i ];
  if( ( a == "-s" ) && ( i + 1 < argc ) )
   seed = unsigned( std::atoi( argv[ ++i ] ) );
  else if( ( a == "-m" ) && ( i + 1 < argc ) )
   m = std::size_t( std::atoll( argv[ ++i ] ) );
  else if( ( a == "-n" ) && ( i + 1 < argc ) )
   n0 = std::size_t( std::atoll( argv[ ++i ] ) );
  else if( ( a == "-c" ) && ( i + 1 < argc ) )
   C.push_back( std::size_t( std::atoll( argv[ ++i ] ) ) );
  else
   P.push_back( std::size_t( std::atoll( a.c_str() ) ) );
  }
 if( C.empty() )
  C = { 2 , 4 };
 if( P.empty() )
  P = { 56 , 256 };
 std::printf( "rank errors of %zu operations after %zu pushes, seed %u\n\n" ,
	      m ,
	      n0 , seed );
 std::printf( "| c | p | | 0%% | 25%% | 50%% | 75%% | 100%% | mean |\n" );
 std::printf( "|--:|--:|---|--:|--:|--:|--:|--:|--:|\n" );
 for( std::size_t p : P )
  for( std::size_t c : C ) {
   std::vector< std::uint32_t > E = errors( c , p , m , n0 , seed );
   std::sort( E.begin() , E.end() );
   double mean = 0;
   for( auto x : E )
    mean += double( x );
   const std::size_t d = E.size();
   mean = d ? mean / double( d ) : 0;
   const auto at = [ & ]( double q ) -> long {
    return( d ? long( E[ std::size_t( q * double( d - 1 ) ) ] ) : 0 );
    };
   std::printf( "| %zu | %zu | ADS | %ld | %ld | %ld | %ld | %ld | %.1f |\n" ,
		c , p , at( 0 ) , at( 0.25 ) , at( 0.5 ) , at( 0.75 ) ,
		at( 1 ) ,
		mean );
   for( const auto & r : kPaper )
    if( ( std::size_t( r[ 0 ] ) == c ) && ( std::size_t( r[ 1 ] ) == p ) )
     std::printf( "| %zu | %zu | paper | %ld | %ld | %ld | %ld | %ld | |\n" ,
		  c ,
		  p , r[ 2 ] , r[ 3 ] , r[ 4 ] , r[ 5 ] , r[ 6 ] );
   std::fflush( stdout );
   }
 return( 0 );
 }

/*--------------------------------------------------------------------------*/
/*------------------------- End File rankerror.cpp -------------------------*/
/*--------------------------------------------------------------------------*/
