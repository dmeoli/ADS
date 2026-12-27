/*--------------------------------------------------------------------------*/
/*--------------------------- File sequences.cpp ---------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * The benchmark of the sequences and of the stacks through the standard
 * interface: the sequences of ADS against the containers of std and, if
 * Boost is found, of Boost.Container with the same structure
 * (ArraySequence against std::vector, boost::container::vector, devector
 * and small_vector; List against std::list; SinglyList and CursorList
 * against std::forward_list), on n integers. The cases are n insertions
 * at the end (at the front for the singly linked lists), a visit that sums
 * the items, std::sort or the reversal in place by the iterators, and a
 * visit by the positions of the book where it applies. The tiered vector
 * against std::vector and std::deque, at 10^5 items: n insertions at
 * random places, n reads at random places, n removals at random places.
 * The list by rank (RankedList) against std::list, TreapList and the
 * tiered vector, at 10^5 items: n insertions at random ranks, the ranks
 * of n items held by their handles, and n moves of a random range of up
 * to n / 16 items to a random place (std::list, which walks to a rank,
 * at 10^4 items only). The vectors with
 * room inside themselves (SmallVector against boost::container::small_vector
 * and std::vector): n / 8 vectors of 8 items each made and visited. The
 * stacks
 * (ArrayStack, and SequenceStack on a SinglyList) against std::stack on a
 * std::vector and on a std::deque: n pushes and then n pops. The
 * rearrangements and the sorts of the sequences against the standard
 * library: the Dutch national flag of n random colors against two passes
 * of std::partition, the sort of a vector k-sorted (each item at most
 * k = 16 places from its place) against std::sort, and the natural merge
 * sort of the book and the sort by relinking the cells of a List against
 * std::list::sort, by less (the radix sort) and by greater (the merge of
 * the natural runs).
 *
 * Each cell is the median of r runs, in nanoseconds per item; the contracts
 * are off (ADS_CONTRACTS=0).
 *
 *   sequences [ -r runs ] [ -s seed ] n1 n2 ...
 *
 * \author Donato Meoli \n
 *         Dipartimento di Informatica \n
 *         Università di Pisa \n
 *
 * \copyright &copy; by Donato Meoli
 */
/*--------------------------------------------------------------------------*/
/*-------------------------------- INCLUDES --------------------------------*/
/*--------------------------------------------------------------------------*/

#ifndef ADS_CONTRACTS
 #define ADS_CONTRACTS 0
#endif

#include "Bench.h"

#include "ADS/sequence/ArraySequence.h"
#include "ADS/sequence/CursorList.h"
#include "ADS/sequence/List.h"
#include "ADS/sequence/ListSort.h"
#include "ADS/sequence/Rearrangements.h"
#include "ADS/sequence/SequenceAlgorithms.h"
#include "ADS/sequence/SinglyList.h"
#include "ADS/sequence/SmallVector.h"
#include "ADS/sequence/RankedList.h"
#include "ADS/sequence/TieredVector.h"
#include "ADS/sequence/TreapList.h"
#include "ADS/stack/ArrayStack.h"
#include "ADS/stack/SequenceStack.h"

#if __has_include( <boost/container/devector.hpp> )
 #include <boost/container/devector.hpp>
 #include <boost/container/small_vector.hpp>
 #include <boost/container/vector.hpp>
 #define ADS_HAS_BOOST 1
#endif

#include <algorithm>
#include <deque>
#include <forward_list>
#include <list>
#include <numeric>
#include <optional>
#include <stack>

using namespace ADS::bench;

namespace
{

/// the cases on the sequence that make() builds and add( s , x ) fills;
/// reorder( s ) sorts or reverses it in place
template< class M , class A , class R >
void run( const std::string & who , const std::vector< int > & X , int r ,
	  M && make , A && add , const char * what , R && reorder )
{
 if( skip( who ) )
  return;
 const std::size_t n = X.size();
 auto fill = [ & ]( void ) {
  auto s = make();
  for( int x : X )
   add( s , x );
  return( s );
  };
 print( "sequences" , "fill" , n , who ,
	median( []() { return( 0 ); } ,
		[ & ]( int ) {
		 auto s = fill();
		 sink = sink + *s.begin();
		 } ,
		r , n ) );
 const auto s = fill();
 print( "sequences" , "visit" , n , who ,
	median( []() { return( 0 ); } ,
		[ & ]( int ) {
		 sink = sink + std::uint64_t(
				 std::accumulate( s.begin() , s.end() , 0L ) );
		 } ,
		r , n ) );
 print( "sequences" , what , n , who ,
	median(
	  fill ,
	  [ & ]( auto & t ) {
	   reorder( t );
	   sink = sink + *t.begin();
	   } ,
	  r , n ) );
 }

/// the visit by the positions of the book
template< class S >
void positions( const std::string & who , const S & s , std::size_t n , int r )
{
 if( skip( who ) )
  return;
 print( "sequences" , "visit by positions" , n , who ,
	median( []() { return( 0 ); } ,
		[ & ]( int ) {
		 long t = 0;
		 for( auto p = s.head() ; ! s.finished( p ) ; p = s.next( p ) )
		  t += s.read( p );
		 sink = sink + std::uint64_t( t );
		 } ,
		r , n ) );
 }

/// n insertions, reads and removals at random places R on the sequence
/// that make() builds, by insert( s , i , x ) and erase( s , i )
template< class M , class I , class E >
void middle( const std::string & who , const std::vector< int > & X ,
	     const std::vector< std::size_t > & R , int r , M && make ,
	     I && insert , E && erase )
{
 if( skip( who ) )
  return;
 const std::size_t n = X.size();
 auto fill = [ & ]( void ) {
  auto s = make();
  for( std::size_t i = 0 ; i < n ; ++i )
   insert( s , R[ i ] % ( i + 1 ) , X[ i ] );
  return( s );
  };
 print( "sequences" , "insert anywhere" , n , who ,
	median( []() { return( 0 ); } ,
		[ & ]( int ) {
		 auto s = fill();
		 sink = sink + std::uint64_t( s[ 0 ] );
		 } ,
		r , n ) );
 const auto s = fill();
 print( "sequences" , "read anywhere" , n , who ,
	median( []() { return( 0 ); } ,
		[ & ]( int ) {
		 long t = 0;
		 for( std::size_t i = 0 ; i < n ; ++i )
		  t += s[ R[ i ] % n ];
		 sink = sink + std::uint64_t( t );
		 } ,
		r , n ) );
 print( "sequences" , "erase anywhere" , n , who ,
	median(
	  fill ,
	  [ & ]( auto & t ) {
	   for( std::size_t i = n ; i > 0 ; --i )
	    erase( t , R[ i - 1 ] % i );
	   sink = sink + std::uint64_t( t.size() );
	   } ,
	  r , n ) );
 }

/// n insertions at random ranks R, the ranks of n items held by their
/// handles (where the sequence has handles), and n moves of a random range
/// of up to n / 16 items to a random place, on the sequence that make()
/// builds, by insert( s , i , x ), rank( s , j ) (the rank of the item
/// inserted j-th, -1 for none) and move( s , a , b , p ) (the range of the
/// ranks [ a , b ) before the rank p of what is left, false for none)
template< class M , class I , class K , class V >
void ranked( const std::string & who , const std::vector< int > & X ,
	     const std::vector< std::size_t > & R , int r , M && make ,
	     I && insert , K && rank , V && move )
{
 if( skip( who ) )
  return;
 const std::size_t n = X.size();
 auto fill = [ & ]( void ) {
  auto s = make();
  for( std::size_t i = 0 ; i < n ; ++i )
   insert( s , R[ i ] % ( i + 1 ) , X[ i ] );
  return( s );
  };
 print( "sequences" , "insert by rank" , n , who ,
	median( []() { return( 0 ); } ,
		[ & ]( int ) {
		 auto s = fill();
		 sink = sink + std::uint64_t( s.size() );
		 } ,
		r , n ) );
 auto s = fill();
 if( rank( s , 0 ) >= 0 )
  print( "sequences" , "rank of a handle" , n , who ,
	 median( []() { return( 0 ); } ,
		 [ & ]( int ) {
		  long t = 0;
		  for( std::size_t i = 0 ; i < n ; ++i )
		   t += rank( s , R[ i ] % n );
		  sink = sink + std::uint64_t( t );
		  } ,
		 r , n ) );
 const std::size_t w = std::max< std::size_t >( n / 16 , 1 );
 if( move( s , 0 , 0 , 0 ) )
  print( "sequences" , "splice a range" , n , who ,
	 median( []() { return( 0 ); } ,
		 [ & ]( int ) {
		  for( std::size_t i = 0 ; i < n ; ++i ) {
		   const std::size_t a = R[ i ] % n ,
				     b = std::min( n , a + R[ ( i + 1 ) % n ] %
							    w );
		   move( s , a , b ,
			 R[ ( i + 2 ) % n ] % ( n - ( b - a ) + 1 ) );
		   }
		  sink = sink + std::uint64_t( s.size() );
		  } ,
		 r , n ) );
 }

/// n / 8 vectors V of 8 items, made one after another and then visited
template< class V >
void many( const std::string & who , const std::vector< int > & X , int r )
{
 if( skip( who ) )
  return;
 const std::size_t n = X.size() / 8 * 8;
 print( "sequences" , "8-item vectors" , X.size() , who ,
	median( []() { return( 0 ); } ,
		[ & ]( int ) {
		 std::vector< V > W( n / 8 );
		 for( std::size_t i = 0 ; i < n ; ++i )
		  W[ i / 8 ].push_back( X[ i ] );
		 long t = 0;
		 for( const V & v : W )
		  for( int x : v )
		   t += x;
		 sink = sink + std::uint64_t( t );
		 } ,
		r , X.size() ) );
 }

/// n pushes and n pops on the stack that make() builds, by push( s , x )
/// and pop( s ), which gives the top removed
template< class M , class Push , class Pop >
void stack( const std::string & who , const std::vector< int > & X , int r ,
	    M && make , Push && push , Pop && pop )
{
 if( skip( who ) )
  return;
 const std::size_t n = X.size();
 print( "sequences" , "stack" , n , who ,
	median( []() { return( 0 ); } ,
		[ & ]( int ) {
		 auto s = make();
		 for( int x : X )
		  push( s , x );
		 long t = 0;
		 for( std::size_t i = 0 ; i < n ; ++i )
		  t += pop( s );
		 sink = sink + std::uint64_t( t );
		 } ,
		r , n ) );
 }

/// a case on a copy of A, of n items, by f( copy ), the copy not timed
template< class V , class F >
void onCopy( const char * what , const std::string & who , const V & A ,
	     std::size_t n , int r , F && f )
{
 if( skip( who ) )
  return;
 print( "sequences" , what , n , who ,
	median( [ & ]() { return( A ); } ,
		[ & ]( V & B ) {
		 f( B );
		 sink = sink + std::uint64_t( *B.begin() );
		 } ,
		r , n ) );
 }

}  // end( namespace )

int main( int argc , char ** argv )
{
 const Options o( argc , argv , { 100000 , 10000000 } );
 for( std::size_t n : o.sizes ) {
  std::mt19937_64 g( o.seed );
  std::vector< int > X( n );
  for( auto & x : X )
   x = int( g() % 1000000 );
  const int r = o.runs;
  auto back = []( auto & s , int x ) { s.push_back( x ); };
  auto front = []( auto & s , int x ) { s.push_front( x ); };
  auto sort = []( auto & s ) { std::sort( s.begin() , s.end() ); };
  auto reverse = []( auto & s ) { std::reverse( s.begin() , s.end() ); };
  auto again = []( auto & s ) {
   sink = sink + std::uint64_t( std::accumulate( s.begin() , s.end() , 0L ) );
   };

  // the sequences

  for( const char * who : { "std::vector" , "std::vector A/A" } )
   run(
     who , X , r , []() { return( std::vector< int >() ); } , back ,
     "std::sort" ,
     sort );
#ifdef ADS_HAS_BOOST
  run(
    "boost::container::vector" , X , r ,
    []() { return( boost::container::vector< int >() ); } , back ,
    "std::sort" ,
    sort );
  run(
    "boost::container::devector" , X , r ,
    []() { return( boost::container::devector< int >() ); } , back ,
    "std::sort" , sort );
  run(
    "boost::container::small_vector" , X , r ,
    []() { return( boost::container::small_vector< int , 16 >() ); } , back ,
    "std::sort" , sort );
#endif
  run(
    "ADS::ArraySequence" , X , r ,
    []() { return( ADS::ArraySequence< int >() ); } , back , "std::sort" ,
    sort );
  run(
    "std::list" , X , r , []() { return( std::list< int >() ); } , back ,
    "reverse" , reverse );
  run(
    "ADS::List" , X , r , []() { return( ADS::List< int >() ); } , back ,
    "reverse" , reverse );
  run(
    "std::forward_list" , X , r ,
    []() { return( std::forward_list< int >() ); } ,
    front , "visit again" , again );
  run(
    "ADS::SinglyList" , X , r , []() { return( ADS::SinglyList< int >() ); } ,
    front , "visit again" , again );
  run(
    "ADS::CursorList" , X , r , []() { return( ADS::CursorList< int >() ); } ,
    front , "visit again" , again );
  std::optional< ADS::ArraySequence< int > > A;
  if( ! skip( "ADS::ArraySequence" ) )
   A.emplace( X.begin() , X.end() );
  ADS::List< int > L( X.begin() , X.end() );  // also the input of the sorts
  if( A )
   positions( "ADS::ArraySequence" , *A , n , r );
  positions( "ADS::List" , L , n , r );

  // insertions and removals anywhere, at 10^5 items at most

  if( n <= 100000 ) {
   std::vector< std::size_t > R( n );
   for( auto & i : R )
    i = std::size_t( g() );
   auto vIns = []( auto & s , std::size_t i , int x ) {
    s.insert( s.begin() + std::ptrdiff_t( i ) , x );
    };
   auto vErase = []( auto & s , std::size_t i ) {
    s.erase( s.begin() + std::ptrdiff_t( i ) );
    };
   for( const char * who : { "std::vector" , "std::vector A/A" } )
    middle(
      who , X , R , r , []() { return( std::vector< int >() ); } , vIns ,
      vErase );
   middle(
     "std::deque" , X , R , r , []() { return( std::deque< int >() ); } ,
     vIns ,
     vErase );
   middle(
     "ADS::TieredVector" , X , R , r ,
     []() { return( ADS::TieredVector< int >() ); } ,
     []( auto & s , std::size_t i , int x ) { s.insert( i , x ); } ,
     []( auto & s , std::size_t i ) { s.erase( i ); } );

   // the list by rank against std::list, TreapList and the tiered vector
   using RL = ADS::RankedList< int >;
   std::vector< RL::iterator > H;  // the handles of RankedList
   ranked(
     "ADS::RankedList" , X , R , r ,
     [ &H ]() {
      H.clear();
      return( RL() );
      } ,
     [ &H ]( RL & s , std::size_t i , int x ) {
      H.push_back( s.insert( s.nth( i ) , x ) );
      } ,
     [ &H ]( const RL & s , std::size_t j ) {
      return( long( s.rankOf( H[ j ] ) ) );
      } ,
     []( RL & s , std::size_t a , std::size_t b , std::size_t p ) {
      if( a < b ) {  // the range out, then before the rank p of the rest
       RL t;
       t.splice( t.end() , s , s.nth( a ) , s.nth( b ) );
       s.splice( s.nth( p ) , t );
       }
      return( true );
      } );
   if( n <= 10000 ) {
    std::vector< std::list< int >::iterator > G;
    using SL = std::list< int >;
    ranked(
      "std::list" , X , R , r ,
      [ &G ]() {
       G.clear();
       return( SL() );
       } ,
      [ &G ]( SL & s , std::size_t i , int x ) {
       G.push_back(
	 s.insert( std::next( s.begin() , std::ptrdiff_t( i ) ) , x ) );
       } ,
      [ &G ]( const SL & s , std::size_t j ) {
       return(
	 long( std::distance( s.begin() , SL::const_iterator( G[ j ] ) ) ) );
       } ,
      []( SL & s , std::size_t a , std::size_t b , std::size_t p ) {
       if( a < b ) {
	SL t;
	t.splice( t.end() , s , std::next( s.begin() , std::ptrdiff_t( a ) ) ,
		  std::next( s.begin() , std::ptrdiff_t( b ) ) );
	s.splice( std::next( s.begin() , std::ptrdiff_t( p ) ) , t );
        }
       return( true );
       } );
    }
   ranked(
     "ADS::TreapList" , X , R , r ,
     []() { return( ADS::TreapList< int >() ); } ,
     []( auto & s , std::size_t i , int x ) { s.add( i , x ); } ,
     []( const auto & , std::size_t ) { return( -1L ); } ,
     []( auto & s , std::size_t a , std::size_t b , std::size_t p ) {
      if( a < b ) {  // by truncate() and absorb()
       auto c = s.truncate( b );
       auto m = s.truncate( a );
       s.absorb( c );
       auto d = s.truncate( p );
       s.absorb( m );
       s.absorb( d );
       }
      return( true );
      } );
   ranked(
     "ADS::TieredVector" , X , R , r ,
     []() { return( ADS::TieredVector< int >() ); } ,
     []( auto & s , std::size_t i , int x ) { s.insert( i , x ); } ,
     []( const auto & , std::size_t ) { return( -1L ); } ,
     []( auto & , std::size_t , std::size_t , std::size_t ) {
      return( false );
      } );
   }

  // the vectors with room inside themselves

  for( const char * who : { "std::vector" , "std::vector A/A" } )
   many< std::vector< int > >( who , X , r );
#ifdef ADS_HAS_BOOST
  many< boost::container::small_vector< int , 8 > >(
    "boost::container::small_vector" , X , r );
#endif
  many< ADS::SmallVector< int , 8 > >( "ADS::SmallVector" , X , r );

  // the stacks

  auto stdPop = []( auto & s ) {
   const int x = s.top();
   s.pop();
   return( x );
   };
  auto stdPush = []( auto & s , int x ) { s.push( x ); };
  for( const char * who : { "std::stack<vector>" , "std::stack<vector> A/A" } )
   stack(
     who , X , r ,
     []() { return( std::stack< int , std::vector< int > >() ); } ,
     stdPush , stdPop );
  stack(
    "std::stack<deque>" , X , r ,
    []() { return( std::stack< int , std::deque< int > >() ); } , stdPush ,
    stdPop );
  stack(
    "ADS::ArrayStack" , X , r ,
    [ n ]() { return( ADS::ArrayStack< int >( n ) ); } , stdPush ,
    []( auto & s ) { return( s.pop() ); } );
  stack(
    "ADS::SequenceStack" , X , r ,
    []() { return( ADS::SequenceStack< ADS::SinglyList< int > >() ); } ,
    stdPush , []( auto & s ) { return( s.pop() ); } );

  // the rearrangements and the sorts

  std::vector< int > C( n );  // the colors
  for( auto & c : C )
   c = int( g() % 3 );
  auto color = []( int c ) { return( c ); };
  onCopy( "dutch flag" , "std::partition x2" , C , n , r ,
	  [ & ]( std::vector< int > & B ) {
	   auto m = std::partition( B.begin() , B.end() ,
				    []( int c ) { return( c == 0 ); } );
	   std::partition( m , B.end() , []( int c ) { return( c == 1 ); } );
	   } );
  onCopy(
    "dutch flag" , "ADS::dutchNationalFlag" , C , n , r ,
    [ & ]( std::vector< int > & B ) { ADS::dutchNationalFlag( B , color ); } );
  std::vector< int > K( X );  // 16-sorted
  std::sort( K.begin() , K.end() );
  for( std::size_t i = 0 ; i + 16 < n ; i += 16 )
   std::shuffle( K.begin() + std::ptrdiff_t( i ) ,
		 K.begin() + std::ptrdiff_t( i + 16 ) , g );
  onCopy(
    "k-sorted k=16" , "std::sort" , K , n , r ,
    [ & ]( std::vector< int > & B ) { std::sort( B.begin() , B.end() ); } );
  onCopy( "k-sorted k=16" , "ADS::sortKSorted" , K , n , r ,
	  [ & ]( std::vector< int > & B ) { ADS::sortKSorted( B , 16 ); } );
  const std::list< int > SL( X.begin() , X.end() );
  onCopy( "list sort" , "std::list::sort" , SL , n , r ,
	  []( std::list< int > & B ) { B.sort(); } );
  onCopy( "list sort" , "ADS::naturalMergeSort" , L , n , r ,
	  []( ADS::List< int > & B ) { ADS::naturalMergeSort( B ); } );
  onCopy( "list sort" , "ADS::listSort" , L , n , r ,
	  []( ADS::List< int > & B ) { ADS::listSort( B ); } );
  onCopy( "list sort by greater" , "std::list::sort" , SL , n , r ,
	  []( std::list< int > & B ) { B.sort( std::greater<>() ); } );
  onCopy(
    "list sort by greater" , "ADS::listSort" , L , n , r ,
    []( ADS::List< int > & B ) { ADS::listSort( B , std::greater<>() ); } );
  }
 return( 0 );
 }

/*--------------------------------------------------------------------------*/
/*------------------------- End File sequences.cpp -------------------------*/
/*--------------------------------------------------------------------------*/
