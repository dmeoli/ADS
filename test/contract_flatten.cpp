/*--------------------------------------------------------------------------*/
/*------------------------ File contract_flatten.cpp -----------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * Tests of the contracts [see Contract.h] inside a caller that the compiler
 * flattens, i.e., into which it inlines every call, recursively: a loop over
 * a hash table, a heap, a deque and the searches of a graph, whose
 * operations carry preconditions and postconditions. The rare path of a
 * violated contract, `detail::violated()`, is never inlined, so that each
 * contract adds to the flattened caller only its test and a call; were it
 * inlined, each site would carry the building of the message and the throw,
 * and, under the sanitizers, their instrumentation, which makes the
 * compilation of this file take gigabytes and hours. The results of the loop
 * are checked against the standard library, and a contract violated inside
 * the flattened caller still throws ADS::contract_violation. Also the
 * macros themselves: a condition with a comma outside parentheses, and the
 * handler of the violated contracts, called before the throw.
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

#include "ADSTest.h"

#include "ADS/dictionary/FlatHashTable.h"
#include "ADS/dictionary/OpenHashTable.h"
#include "ADS/graph/ListGraph.h"
#include "ADS/graph/ShortestPaths.h"
#include "ADS/graph/Visit.h"
#include "ADS/priority/DaryHeap.h"
#include "ADS/queue/RingDeque.h"

#include <cstddef>
#include <cstdint>
#include <deque>
#include <functional>
#include <queue>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <unordered_map>
#include <vector>

/*--------------------------------------------------------------------------*/
/*------------------------------- USING ------------------------------------*/
/*--------------------------------------------------------------------------*/

using namespace ADS;

namespace
{

/*--------------------------------------------------------------------------*/
/*------------------------------ THE LOOP ----------------------------------*/
/*--------------------------------------------------------------------------*/

// a caller flattened where the compiler can (an attribute it does not know
// is ignored, but warned about, hence the feature test)
#if __has_cpp_attribute( gnu::flatten )
 #define ADS_TEST_FLATTEN [[gnu::flatten]]
#else
 #define ADS_TEST_FLATTEN
#endif

/// the next of a xorshift sequence
std::uint64_t next( std::uint64_t & s )
{
 s ^= s << 13;
 s ^= s >> 7;
 s ^= s << 17;
 return( s );
 }

/// what the loop computes, by the structures of ADS and by the reference
struct Sums
{
 long long hash = 0;   ///< the values found in the hash tables
 long long heap = 0;   ///< the items popped, each by its rank
 long long deque = 0;  ///< the items popped at both ends
 long long graph = 0;  ///< the distances of the breadth first search
 };

/// the loop on the structures of ADS, flattened: n keys in two hash tables,
/// 2 n lookups and n / 2 removals, n items through a 4-ary heap and a deque,
/// and the distances from 0 of a random graph of n nodes and 2 n edges, by
/// breadth first search and by Dijkstra on a binary heap (which, on unit
/// weights, agree)
ADS_TEST_FLATTEN Sums churn( std::size_t n , std::uint64_t s )
{
 Sums r;
 const auto key = [ & ]( void ) { return( long( next( s ) % ( 8 * n ) ) ); };

 OpenHashTable< long , long > O( 4 * n + 1 , Probing::linear() );
 FlatHashTable< long , long > F;
 for( std::size_t i = 0 ; i < n ; ++i ) {
  const long k = key();
  O.insert( k , long( i ) );
  F.insert( k , long( i ) );
  }
 for( std::size_t i = 0 ; i < 2 * n ; ++i ) {
  const long k = key();
  if( auto v = O.lookup( k ) )
   r.hash += *v;
  if( auto v = F.lookup( k ) )
   r.hash -= *v;
  }
 for( std::size_t i = 0 ; i < n / 2 ; ++i ) {
  const long k = key();
  O.remove( k );
  F.remove( k );
  }
 for( std::size_t i = 0 ; i < n ; ++i ) {
  const long k = key();
  r.hash += O.contains( k ) + 2 * F.contains( k );
  }

 DaryHeap< long , std::less< long > , 4 > H;
 for( std::size_t i = 0 ; i < n ; ++i )
  H.push( key() );
 for( long rank = 0 ; ! H.empty() ; ++rank )
  r.heap += rank * H.pop();

 RingDeque< long > D;
 for( std::size_t i = 0 ; i < n ; ++i ) {
  const long k = key();
  if( k % 3 == 0 )
   D.push_front( k );
  else
   D.push_back( k );
  if( k % 5 == 0 && ! D.empty() ) {
   r.deque += D.front();
   D.pop_front();
   }
  if( k % 7 == 0 && ! D.empty() ) {
   r.deque -= D.back();
   D.pop_back();
   }
  }

 const int m = int( n );
 ListGraph< int > G( m , false );
 for( std::size_t i = 0 ; i < 2 * n ; ++i ) {
  const int u = int( next( s ) % n ) , v = int( next( s ) % n );
  if( u != v && ! G.hasEdge( u , v ) )
   G.insertEdge( u , v , 1 );
  }
 const auto d = distance( G , 0 ).first;
 const auto t = johnson( G , 0 );
 for( int u = 0 ; u < m ; ++u )
  if( d[ u ] >= 0 && d[ u ] < m ) {
   r.graph += d[ u ];
   r.graph -= ( t.d[ u ] == d[ u ] ) ? 0 : 1000000;
   }
 return( r );
 }

/// the same loop on the standard library (the graph left to the check of
/// Dijkstra against the breadth first search, made inside the loop)
Sums reference( std::size_t n , std::uint64_t s )
{
 Sums r;
 const auto key = [ & ]( void ) { return( long( next( s ) % ( 8 * n ) ) ); };

 std::unordered_map< long , long > M;
 for( std::size_t i = 0 ; i < n ; ++i )
  M[ key() ] = long( i );
 for( std::size_t i = 0 ; i < 2 * n ; ++i )
  key();
 for( std::size_t i = 0 ; i < n / 2 ; ++i )
  M.erase( key() );
 for( std::size_t i = 0 ; i < n ; ++i )
  r.hash += 3 * long( M.count( key() ) );

 std::priority_queue< long , std::vector< long > , std::greater< long > > H;
 for( std::size_t i = 0 ; i < n ; ++i )
  H.push( key() );
 for( long rank = 0 ; ! H.empty() ; ++rank ) {
  r.heap += rank * H.top();
  H.pop();
  }

 std::deque< long > D;
 for( std::size_t i = 0 ; i < n ; ++i ) {
  const long k = key();
  if( k % 3 == 0 )
   D.push_front( k );
  else
   D.push_back( k );
  if( k % 5 == 0 && ! D.empty() ) {
   r.deque += D.front();
   D.pop_front();
   }
  if( k % 7 == 0 && ! D.empty() ) {
   r.deque -= D.back();
   D.pop_back();
   }
  }
 return( r );
 }

/// a pop from an empty heap, inside a flattened caller; called only at the
/// level 3 [see CHECK_THROWS]
[[maybe_unused]] ADS_TEST_FLATTEN long popEmpty( void )
{
 DaryHeap< long , std::less< long > , 4 > H;
 H.push( 1 );
 long x = H.pop();
 return( x + H.pop() );
 }

/*--------------------------------------------------------------------------*/
/*-------------------------------- TESTS -----------------------------------*/
/*--------------------------------------------------------------------------*/

// the flattened loop against the standard library: the lookups of the two
// tables cancel out, and the keys left are in both of them
ADS_TEST( "flattened-caller" )
{
 const std::size_t n = test::scaled< std::size_t >( 20000 , 2000 );
 for( std::uint64_t seed : { 88172645463325252ull , 2463534242ull } ) {
  const Sums a = churn( n , seed ) , b = reference( n , seed );
  CHECK( a.hash == b.hash );
  CHECK( a.heap == b.heap );
  CHECK( a.deque == b.deque );
  CHECK( a.graph >= 0 );
  }
 }

// a contract violated inside a flattened caller throws as anywhere else
ADS_TEST( "flattened-violation" )
{
 CHECK_THROWS( ( void )popEmpty() , contract_violation );
 }

// a condition with a comma outside parentheses is one condition, at each
// level; at the level 3 a false one throws, with its whole text
template< class A , class B >
int sameType( void )
{
 ADS_PRE( std::is_same_v< A , B > );
 ADS_POST( std::is_same_v< A , B > || std::is_convertible_v< A , B > );
 return( 1 );
 }

ADS_TEST( "comma-condition" )
{
 CHECK( ( sameType< int , int >() == 1 ) );
 CHECK_THROWS( ( sameType< int , long >() ) , contract_violation );
 if constexpr( test::kAllContracts ) {
  try {
   ( void )sameType< int , long >();
   }
  catch( const contract_violation & e ) {
   CHECK( std::string( e.what() ).find( "std::is_same_v< A , B >" ) !=
	  std::string::npos );
   }
  }
 }

/// the violations seen by the handler of the test
std::vector< std::string > seen;

/// a handler that records the kind and the condition, and returns
void record( const contract_violation_info & v )
{
 seen.push_back( std::string( v.kind ) + ": " + v.condition );
 }

/// a handler that throws an exception of its own
void ownThrow( const contract_violation_info & )
{
 throw( std::runtime_error( "own" ) );
 }

// the handler: none at first, called before the throw with the kind and
// the condition, its own exception thrown in place of contract_violation,
// and the previous one given back when it is replaced
ADS_TEST( "violation-handler" )
{
 CHECK( get_contract_violation_handler() == nullptr );
 CHECK( set_contract_violation_handler( record ) == nullptr );
 CHECK( get_contract_violation_handler() == &record );
 CHECK_THROWS( ( void )popEmpty() , contract_violation );
 if constexpr( test::kAllContracts )
  CHECK( ( seen.size() == 1 ) &&
	 ( seen[ 0 ].rfind( "precondition: " , 0 ) == 0 ) );
 CHECK( set_contract_violation_handler( ownThrow ) == &record );
 if constexpr( test::kAllContracts )  // the violation checked
  CHECK_THROWS( ( void )popEmpty() , std::runtime_error );
 CHECK( set_contract_violation_handler( nullptr ) == &ownThrow );
 CHECK_THROWS( ( void )popEmpty() , contract_violation );
 CHECK( seen.size() == ( test::kAllContracts ? 1 : 0 ) );
 }

}  // end( namespace )

/*--------------------------------------------------------------------------*/
/*-------------------------------- MAIN ------------------------------------*/
/*--------------------------------------------------------------------------*/

int main( int argc , char ** argv )
{
 return( ADS::test::main( argc , argv ) );
 }

/*--------------------------------------------------------------------------*/
/*---------------------- End File contract_flatten.cpp ---------------------*/
/*--------------------------------------------------------------------------*/
