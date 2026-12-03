/*--------------------------------------------------------------------------*/
/*--------------------------- File rankerror.cpp ---------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * The rank error of the MultiQueue [see MultiQueue.h], a count and not a
 * time, in the sequential simulation of Rihani, Sanders and Dementiev
 * (SPAA 2015, section 6.2, and Table 1 of the full version of their
 * paper): one thread fills c p queues with n0 pairs whose keys are uniform
 * in [ 0 , 10^8 ], each pushed to a queue at random, and then alternates a
 * push of such a key and a pop, for m operations ("ops") or for as many as
 * give m pops ("pops"). The queues are those of the MultiQueue of ADS with
 * no stickiness (s = 1), whose pop takes the better of two distinct queues,
 * or those of the sequential model in this file, exact queues on which a
 * pop takes the better of two distinct queues or of two independent draws
 * (the draws of the paper). An order-statistic B-tree of ADS [see
 * BTreeMap.h] keeps the pairs present on the side, and the rank error of a
 * pop that returns the key k is the number of the pairs present with a key
 * less than k, 0 for an exact pop. For each c, p, count and draw it prints
 * the quartiles (the error of place floor( q ( d - 1 ) ) of the d errors
 * sorted, for q = 0, 1/4, 1/2, 3/4, 1) and the mean, after the quartiles of
 * Table 1 of the paper where it gives them (p = 56 and 256), as a Markdown
 * table:
 *
 *   rankerror [ -s seed ] [ -m count ] [ -n prefill ] [ -c c... ] p...
 *
 * with m = 10^7, n0 = 10^6, c = 2 4 and p = 56 256 by default (the
 * parameters of the paper).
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
#include "ADS/priority/DaryHeap.h"
#include "ADS/tree/BTreeMap.h"

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <functional>
#include <optional>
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

/// how the two queues of a pop are drawn: by the MultiQueue of ADS (two
/// distinct queues), or by the sequential model on c p queues of its own,
/// with two distinct queues or with two independent draws (the paper)
enum class Draws { ADS , DISTINCT , INDEPENDENT };

/// the c p queues of the sequential model: an exact queue each, a push to
/// one at random, a pop from the better of two drawn as `d` says
class Model
{
 public:
 using Pair = std::pair< std::uint32_t , std::uint64_t >;

 Model( std::size_t n , Draws d , unsigned seed )
     : f_q( n ) , f_d( d ) , f_g( seed + 7919 ) { }

 void push( std::uint32_t k , std::uint64_t x ) {
  f_q[ f_g() % f_q.size() ].push( Pair( k , x ) );
  }

 /// the pair popped, nothing if every queue is empty
 std::optional< Pair > pop( void ) {
  const std::size_t n = f_q.size();
  for( int tries = 0 ; tries < 64 ; ++tries ) {
   const std::size_t i = f_g() % n;
   std::size_t j = i;
   if( n > 1 ) {
    if( f_d == Draws::INDEPENDENT )
     j = f_g() % n;
    else {
     j = f_g() % ( n - 1 );
     j += ( j >= i );
     }
    }
   const bool ei = f_q[ i ].empty() , ej = f_q[ j ].empty();
   if( ei && ej )
    continue;
   const std::size_t b = ei   ? j
			 : ej ? i
			      : ( f_q[ j ].top() < f_q[ i ].top() ? j : i );
   return( f_q[ b ].pop() );
   }
  for( auto & q : f_q )  // nearly empty: a scan
   if( ! q.empty() )
    return( q.pop() );
  return( std::nullopt );
  }

 private:
 std::vector< ADS::DaryHeap< Pair > > f_q;
 Draws f_d;
 std::mt19937_64 f_g;
 };

/// the rank errors of the pops after a fill of n0 pushes, on c p queues
/// drawn as `d` says: m operations alternating a push and a pop, or, if
/// `pops`, as many as give m pops
std::vector< std::uint32_t > errors( std::size_t c , std::size_t p ,
				     std::size_t m , std::size_t n0 ,
				     unsigned seed , Draws d , bool pops )
{
 using Key = std::pair< std::uint32_t , std::uint64_t >;  // key , id
 ADS::BTreeMap< Key , char , std::less< Key > , 512 , true > S;
 ADS::MultiQueue< std::uint32_t , std::uint64_t > Q( c * p , 1 , seed );
 auto h = Q.handle();
 Model M( c * p , d , seed );
 std::mt19937_64 g( seed );
 std::uniform_int_distribution< std::uint32_t > key( 0 , 100000000 );
 std::uint64_t id = 0;
 const auto push = [ & ]( void ) {
  const std::uint32_t k = key( g );
  ++id;  // from 1, so that ( k , 0 ) is below every pair of key k
  if( d == Draws::ADS )
   h.push( k , id );
  else
   M.push( k , id );
  S.insert( Key( k , id ) , 0 );
  };
 const auto pop = [ & ]( void ) -> std::optional< Key > {
  if( d == Draws::ADS ) {
   const auto e = h.tryPop();
   if( ! e )
    return( std::nullopt );
   return( Key( e->key , e->item ) );
   }
  return( M.pop() );
  };
 for( std::size_t i = 0 ; i < n0 ; ++i )
  push();
 const std::size_t ops = pops ? 2 * m : m;
 std::vector< std::uint32_t > E;
 E.reserve( ops / 2 + 1 );
 for( std::size_t i = 0 ; i < ops ; ++i )
  if( i % 2 == 0 )
   push();
  else if( const auto e = pop() ) {
   E.push_back( std::uint32_t( S.rank( Key( e->first , 0 ) ) ) );
   S.remove( *e );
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
 std::printf( "rank errors after %zu pushes, seed %u: %zu operations "
	      "alternating a push and a pop (ops), or as many as give %zu "
	      "pops (pops)\n\n" ,
	      n0 , seed , m , m );
 std::printf( "| c | p | count | draws | 0%% | 25%% | 50%% | 75%% | 100%% | "
	      "mean |\n" );
 std::printf( "|--:|--:|---|---|--:|--:|--:|--:|--:|--:|\n" );
 const std::pair< Draws , const char * > D[] = {
  { Draws::ADS , "ADS (distinct)" } ,
  { Draws::DISTINCT , "model, distinct" } ,
  { Draws::INDEPENDENT , "model, independent" }
  };
 for( std::size_t p : P )
  for( std::size_t c : C ) {
   for( const auto & r : kPaper )
    if( ( std::size_t( r[ 0 ] ) == c ) && ( std::size_t( r[ 1 ] ) == p ) )
     std::printf( "| %zu | %zu | | paper | %ld | %ld | %ld | %ld | %ld | "
		  "|\n" ,
		  c , p , r[ 2 ] , r[ 3 ] , r[ 4 ] , r[ 5 ] , r[ 6 ] );
   for( const bool pops : { false , true } )
    for( const auto & [ d , name ] : D ) {
     std::vector< std::uint32_t > E = errors( c , p , m , n0 , seed , d ,
					      pops );
     std::sort( E.begin() , E.end() );
     double mean = 0;
     for( auto x : E )
      mean += double( x );
     const std::size_t k = E.size();
     mean = k ? mean / double( k ) : 0;
     const auto at = [ & ]( double q ) -> long {
      return( k ? long( E[ std::size_t( q * double( k - 1 ) ) ] ) : 0 );
      };
     std::printf( "| %zu | %zu | %s | %s | %ld | %ld | %ld | %ld | %ld | "
		  "%.1f |\n" ,
		  c , p , pops ? "pops" : "ops" , name , at( 0 ) , at( 0.25 ) ,
		  at( 0.5 ) , at( 0.75 ) , at( 1 ) , mean );
     std::fflush( stdout );
     }
   }
 return( 0 );
 }

/*--------------------------------------------------------------------------*/
/*------------------------- End File rankerror.cpp -------------------------*/
/*--------------------------------------------------------------------------*/
