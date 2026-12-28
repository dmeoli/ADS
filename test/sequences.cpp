/*--------------------------------------------------------------------------*/
/*--------------------------- File sequences.cpp ---------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * Tests of the engineered paths of the rearrangements of a vector: the
 * Dutch national flag with no branch on the items moved as bytes and the
 * sort of a k-sorted vector by one sift per item, each against the path
 * for the other types and against the standard library, and the natural
 * merge sort, the merge and the sublists of the sequences, which append
 * at a position they keep, on every realization of the SEQUENCE; on
 * random and adversarial inputs; the vector with room inside itself
 * against std::vector; the list by rank against std::list on random
 * operations, its relinking operations, its nodes freed on other threads
 * and its strong guarantee under throwing items; and the segmented vector
 * and the kept tree against a plain reference, the persistent chains
 * against a walk by the parents; at the level 3 of the
 * contracts.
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

#include "ADS/sequence/ArraySequence.h"
#include "ADS/sequence/CursorList.h"
#include "ADS/sequence/List.h"
#include "ADS/sequence/ListSort.h"
#include "ADS/sequence/PersistentChain.h"
#include "ADS/sequence/RankedList.h"
#include "ADS/sequence/Rearrangements.h"
#include "ADS/sequence/SegmentedVector.h"
#include "ADS/sequence/SequenceAlgorithms.h"
#include "ADS/sequence/SinglyList.h"
#include "ADS/sequence/SmallVector.h"
#include "ADS/sequence/TieredVector.h"
#include "ADS/tree/KeptTree.h"

#include <algorithm>
#include <cstdint>
#include <iterator>
#include <list>
#include <random>
#include <stdexcept>
#include <utility>
#include <string>
#include <thread>
#include <vector>

/*--------------------------------------------------------------------------*/
/*------------------------------- USING ------------------------------------*/
/*--------------------------------------------------------------------------*/

using namespace ADS;

namespace
{

/*--------------------------------------------------------------------------*/
/*-------------------------------- TESTS -----------------------------------*/
/*--------------------------------------------------------------------------*/

/// the flag of the colors C by the path with no branch (integers) and by
/// the one with swaps (strings): the same order and the same swaps
void flag( const std::vector< int > & C )
{
 std::vector< int > A( C );
 std::vector< std::string > S;
 for( int c : C )
  S.push_back( std::string( 1 , char( '0' + c ) ) );
 std::size_t sa = 0 , ss = 0;
 const auto a = dutchNationalFlag( A , []( int c ) { return( c ); } , &sa );
 const auto s = dutchNationalFlag(
   S , []( const std::string & x ) { return( x[ 0 ] - '0' ); } , &ss );
 CHECK( a == s && sa == ss );
 for( std::size_t h = 0 ; h < A.size() ; ++h )
  CHECK( A[ h ] == S[ h ][ 0 ] - '0' );
 std::vector< int > R( C );
 std::sort( R.begin() , R.end() );
 CHECK( A == R &&
	a.first == std::size_t( std::count( C.begin() , C.end() , 0 ) ) );
 }

// the Dutch national flag, with no branch on the integers and by swaps on
// the strings, the same order and the same number of swaps, on: no items,
// one item of each color, all of one color, sorted, reversed, the
// colors alternating, and random vectors; a color out of 0..2 violates
// the contract
ADS_TEST( "dutch-flag-branchless" )
{
 flag( {} );
 for( int c = 0 ; c < 3 ; ++c ) {
  flag( { c } );
  flag( std::vector< int >( 50 , c ) );
  }
 flag( { 0 , 0 , 1 , 1 , 2 , 2 } );
 flag( { 2 , 2 , 1 , 1 , 0 , 0 } );
 std::vector< int > Z;
 for( int i = 0 ; i < 99 ; ++i )
  Z.push_back( i % 3 );
 flag( Z );
 std::mt19937 g( 5 );
 for( int t = 0 ; t < 50 ; ++t ) {
  std::vector< int > C( g() % 300 );
  for( auto & c : C )
   c = int( g() % 3 );
  flag( C );
  }
 std::vector< int > B{ 0 , 3 , 1 };
 CHECK_THROWS( dutchNationalFlag( B , []( int c ) { return( c ); } ) ,
	       contract_violation );
 }

// the sort of a k-sorted vector by one sift per item against std::sort, on
// k = 0, 1, 2, 16 and k >= n, n = 0, 1, 2, 17, 1000, many equal items,
// strings, and the reversed order, k-sorted for k = n - 1 only
ADS_TEST( "k-sorted-sift" )
{
 std::mt19937 g( 9 );
 for( std::size_t n : { std::size_t( 0 ) , std::size_t( 1 ) ,
			std::size_t( 2 ) ,
			std::size_t( 17 ) , std::size_t( 1000 ) } )
  for( std::size_t k : { std::size_t( 0 ) , std::size_t( 1 ) ,
			 std::size_t( 2 ) ,
			 std::size_t( 16 ) , std::size_t( 5000 ) } ) {
   for( int few = 0 ; few < 2 ; ++few ) {
    std::vector< int > A( n );
    for( auto & x : A )
     x = few ? int( g() % 3 ) : int( g() % 100000 );
    std::sort( A.begin() , A.end() );
    for( std::size_t i = 0 ; i + k + 1 <= n ; i += k + 1 )  // k-sorted
     std::shuffle( A.begin() + std::ptrdiff_t( i ) ,
		   A.begin() + std::ptrdiff_t( i + k + 1 ) , g );
    std::vector< int > R( A );
    std::sort( R.begin() , R.end() );
    sortKSorted( A , k );
    CHECK( A == R );
    }
   }
 std::vector< std::string > S{ "b" , "a" , "d" , "c" , "f" , "e" };
 sortKSorted( S , 1 );
 CHECK( std::is_sorted( S.begin() , S.end() ) );
 std::vector< int > V{ 5 , 4 , 3 , 2 , 1 };
 sortKSorted( V , 4 );
 CHECK( std::is_sorted( V.begin() , V.end() ) );
 std::vector< int > W{ 5 , 4 , 3 , 2 , 1 };
 CHECK_THROWS( sortKSorted( W , 3 ) , contract_violation );
 }

/// the natural merge sort, the merge and a sublist on the sequence S of the
/// items X, against std::sort; the passes are at most ceil( log2 runs )
template< class S >
void merging( const std::vector< int > & X )
{
 S s;
 for( int x : X )
  s.insert( s.next( s.tail() ) , x );
 long passes = -1;
 naturalMergeSort( s , &passes );
 std::vector< int > R( X );
 std::sort( R.begin() , R.end() );
 std::vector< int > Y;
 for( auto p = s.head() ; ! s.finished( p ) ; p = s.next( p ) )
  Y.push_back( s.read( p ) );
 CHECK( Y == R );
 long runs = X.empty() ? 0 : 1;
 for( std::size_t i = 1 ; i < X.size() ; ++i )
  runs += X[ i ] < X[ i - 1 ];
 long expected = 0;
 for( long r = runs ; r > 1 ; r = ( r + 1 ) / 2 )
  ++expected;
 CHECK( ( passes >= 0 ) && ( passes <= expected ) );
 const S m = mergeSorted( s , s );  // every item twice
 std::vector< int > Z;
 for( auto p = m.head() ; ! m.finished( p ) ; p = m.next( p ) )
  Z.push_back( m.read( p ) );
 CHECK( Z.size() == 2 * R.size() && std::is_sorted( Z.begin() , Z.end() ) );
 if( ! X.empty() ) {  // the whole sequence
  const S t = sublist( s , s.head() , s.tail() );
  std::vector< int > W;
  for( auto p = t.head() ; ! t.finished( p ) ; p = t.next( p ) )
   W.push_back( t.read( p ) );
  CHECK( W == R );
  }
 }

template< class S >
void merging_all( void )
{
 merging< S >( {} );
 merging< S >( { 4 } );
 merging< S >( { 1 , 2 , 3 , 4 } );        // one run
 merging< S >( { 4 , 3 , 2 , 1 } );        // n runs
 merging< S >( { 2 , 2 , 2 , 1 , 1 , 1 } );  // equal items
 std::mt19937 g( 3 );
 for( int t = 0 ; t < 10 ; ++t ) {
  std::vector< int > X( g() % 400 );
  for( auto & x : X )
   x = int( g() % 50 );
  merging< S >( X );
  }
 }

// the natural merge sort, the merge and the sublists on ArraySequence,
// List, SinglyList and CursorList, which append at the position kept
// after the last item (a scan of the list at each insertion before):
// sorted as by std::sort within the passes of the analysis, on no
// items, one, one run, n runs of one item, equal items and random ones
ADS_TEST( "merge-sort-appender" )
{
 merging_all< ArraySequence< int > >();
 merging_all< List< int > >();
 merging_all< SinglyList< int > >();
 merging_all< CursorList< int > >();
 }

/// an item whose copy throws when the countdown reaches 0
struct Bomb
{
 static inline int left = -1;
 int v;
 explicit Bomb( int x ) : v( x ) { }
 Bomb( const Bomb & o ) : v( o.v ) {
  if( ( left >= 0 ) && ( left-- == 0 ) )
   throw( std::runtime_error( "copy" ) );
  }
 Bomb & operator=( const Bomb & ) = default;
 };

/// an item aligned beyond the words
struct alignas( 64 ) Wide
{
 int v;
 };

/// random pushes, pops, resizes, copies and moves of a SmallVector of
/// room N against std::vector
template< class T , std::size_t N , class Make >
void small( unsigned seed , int steps , Make && make )
{
 SmallVector< T , N > A;
 std::vector< T > R;
 std::mt19937 g( seed );
 for( int t = 0 ; t < steps ; ++t ) {
  const unsigned c = g() % 24;
  if( ( c < 12 ) || R.empty() ) {
   A.push_back( make( t ) );
   R.push_back( make( t ) );
   }
  else if( c < 16 ) {
   A.pop_back();
   R.pop_back();
   }
  else if( c < 17 ) {
   const std::size_t n = g() % ( 2 * N + 3 );
   A.resize( n , make( -t ) );
   R.resize( n , make( -t ) );
   }
  else if( c < 18 ) {  // an item of itself
   A.push_back( A[ 0 ] );
   R.push_back( R[ 0 ] );
   }
  else if( c < 19 ) {  // a copy, and a move back
   SmallVector< T , N > B( A );
   CHECK( B == A );
   A = std::move( B );
   CHECK( B.empty() && B.small() );
   }
  else if( c < 20 ) {  // a swap with a short one
   SmallVector< T , N > B{ make( 1 ) };
   A.swap( B );
   B.swap( A );
   CHECK( B.size() == 1 );
   }
  else if( c < 21 )
   A.clear() , R.clear();
  CHECK( A.size() == R.size() && A.capacity() >= std::max( A.size() , N ) );
  CHECK( A.small() == ( A.capacity() == N ) );
  }
 CHECK( std::equal( A.begin() , A.end() , R.begin() , R.end() ) );
 }

// the vector with room inside itself against std::vector, for N = 1, 4 and
// 16, on integers and strings; the edge cases: the empty vector violates
// the contracts of front(), back(), pop_back() and of an index, the items
// stay inside up to N and move out at N + 1, an item of the vector pushed
// as it moves out, copies and moves of small and large vectors, a
// self-assignment, items aligned to 64 bytes inside, and a copy that
// throws as the vector moves out, which leaves it as it was
ADS_TEST( "small-vector" )
{
 SmallVector< int , 4 > E;
 CHECK( E.empty() && E.small() && E.capacity() == 4 );
 CHECK_THROWS( ( void )E.front() , contract_violation );
 CHECK_THROWS( ( void )E.back() , contract_violation );
 CHECK_THROWS( E.pop_back() , contract_violation );
 CHECK_THROWS( ( void )E[ 0 ] , contract_violation );
 for( int i = 0 ; i < 4 ; ++i )
  E.push_back( i );
 CHECK( E.small() && E.capacity() == 4 );
 E.push_back( E[ 2 ] );  // out, with an item of its own
 CHECK( ! E.small() && E.capacity() == 8 && E.back() == 2 );
 auto & self = E;
 E = self;
 CHECK( E.size() == 5 && E[ 4 ] == 2 );
 SmallVector< int , 4 > M( std::move( E ) );  // the memory taken
 CHECK( E.empty() && E.small() && M.size() == 5 );

 small< int , 1 >( 1 , 3000 , []( int t ) { return( t ); } );
 small< int , 4 >( 2 , 3000 , []( int t ) { return( t ); } );
 small< std::string , 4 >( 3 , 3000 , []( int t ) {
  return( std::to_string( t ) + std::string( 25 , 'z' ) );
  } );
 small< std::string , 16 >( 4 , 3000 ,
			   []( int t ) { return( std::to_string( t ) ); } );

 SmallVector< Wide , 3 > W;
 for( int i = 0 ; i < 10 ; ++i ) {
  W.push_back( Wide{ i } );
  CHECK( reinterpret_cast< std::uintptr_t >( &W.back() ) % 64 == 0 );
  }
 for( int i = 0 ; i < 10 ; ++i )
  CHECK( W[ i ].v == i );

 SmallVector< Bomb , 2 > X;  // a copy that throws as the
 X.push_back( Bomb( 0 ) );  // items move out
 X.push_back( Bomb( 1 ) );
 Bomb::left = 1;
 CHECK_THROWS( X.push_back( Bomb( 9 ) ) , std::runtime_error );
 Bomb::left = -1;
 CHECK( X.small() && X.size() == 2 && X[ 0 ].v == 0 && X[ 1 ].v == 1 );
 }

/// listSort() on the items X of a List against std::stable_sort; the
/// positions of the items stay on them
template< class T , class C >
void sorted( const std::vector< T > & X , C less )
{
 List< T > L( X.begin() , X.end() );
 std::vector< typename List< T >::Pos > P;
 for( auto p = L.head() ; ! L.finished( p ) ; p = L.next( p ) )
  P.push_back( p );
 listSort( L , less );
 std::vector< T > R( X );
 std::stable_sort( R.begin() , R.end() , less );
 std::vector< T > Y;
 for( auto p = L.head() ; ! L.finished( p ) ; p = L.next( p ) )
  Y.push_back( L.read( p ) );
 CHECK( Y == R );
 for( std::size_t i = 0 ; i < X.size() ; ++i )  // the cells kept
  CHECK( P[ i ]->value == X[ i ] );
 std::vector< T > B;  // and linked both ways
 for( auto p = L.tail() ; ! L.finished( p ) ; p = L.prev( p ) )
  B.push_back( L.read( p ) );
 CHECK( std::equal( B.rbegin() , B.rend() , R.begin() , R.end() ) );
 }

/// the patterns of n items made by key( i , g )
template< class T , class C , class Key >
void patterns( std::size_t n , C less , Key key )
{
 std::mt19937 g{ unsigned( n ) };
 std::vector< T > A( n );
 for( std::size_t i = 0 ; i < n ; ++i )
  A[ i ] = key( i , g );
 sorted( A , less );  // random
 std::vector< T > S( A );
 std::stable_sort( S.begin() , S.end() , less );
 sorted( S , less );  // sorted
 std::reverse( S.begin() , S.end() );
 sorted( S , less );  // reversed (equal items too)
 }

// the sort of a List by relinking its cells against std::stable_sort, by
// the radix sort on integers (negative ones too) and doubles and by the
// merge of the natural runs on strings and on pairs ordered by their first
// item only, which checks the stability; on no items, one, two, sorted,
// reversed, all equal and random lists; the positions stay on their items
// and the predecessors are relinked
ADS_TEST( "list-sort" )
{
 for( std::size_t n :
      { std::size_t( 0 ) , std::size_t( 1 ) , std::size_t( 2 ) ,
	std::size_t( 3 ) ,
	std::size_t( 100 ) , std::size_t( 5000 ) } ) {
  patterns< int >( n , std::less<>() , []( std::size_t , auto & g ) {
   return( int( g() % 2001 ) - 1000 );
   } );
  patterns< double >( n , std::less< double >() ,
		      []( std::size_t , auto & g ) {
   return( double( int( g() % 200 ) - 100 ) / 8 );
   } );
  patterns< std::string >( n , std::less<>() , []( std::size_t , auto & g ) {
   return( std::to_string( g() % 300 ) );
   } );
  using Pair = std::pair< int , int >;
  patterns< Pair >(
    n ,
    []( const Pair & a , const Pair & b ) { return( a.first < b.first ); } ,
    []( std::size_t i , auto & g ) {
     return( Pair( int( g() % 7 ) , int( i ) ) );
     } );
  patterns< int >( n , std::greater<>() , []( std::size_t , auto & g ) {
   return( int( g() % 50 ) );
   } );  // not the natural order
  sorted( std::vector< int >( n , 4 ) , std::less<>() );  // all equal
  }
 }

/// random insertions, removals and reads of a TieredVector against
/// std::vector, the insertions a fraction ins of 10, up to steps of them
template< class T , class Make >
void tiered( unsigned seed , int steps , unsigned ins , Make && make )
{
 TieredVector< T > A;
 std::vector< T > R;
 std::mt19937 g( seed );
 for( int t = 0 ; t < steps ; ++t ) {
  const unsigned c = g() % 10;
  if( R.empty() || ( c < ins ) ) {
   const std::size_t i = g() % ( R.size() + 1 );
   const T x = make( t );
   A.insert( i , x );
   R.insert( R.begin() + std::ptrdiff_t( i ) , x );
   }
  else if( c < 9 ) {
   const std::size_t i = g() % R.size();
   A.erase( i );
   R.erase( R.begin() + std::ptrdiff_t( i ) );
   }
  else {
   const std::size_t i = g() % R.size();
   CHECK( A[ i ] == R[ i ] );
   }
  }
 CHECK( A.size() == R.size() &&
	std::equal( A.begin() , A.end() , R.begin() , R.end() ) );
 }

// the comparisons of listSort(): the cut into runs compares each pair of
// adjacent items once, n - 1 in all, so that a sorted, a reversed and an
// all-equal list of n items, a single run, cost n - 1, and the audit of
// the contracts n - 1 more
ADS_TEST( "list-sort-comparisons" )
{
 struct Item
 {
  int v;
  };
 long c = 0;
 const auto less = [ & ]( const Item & a , const Item & b ) {
  ++c;
  return( a.v < b.v );
  };
 const long passes = ADS_CONTRACTS >= 3 ? 2 : 1;  // the cut, the audit
 for( long n = 0 ; n <= 40 ; ++n )
  for( int order = 0 ; order < 3 ; ++order ) {
   List< Item > L;
   for( long i = 0 ; i < n ; ++i )  // rising, falling, all equal
    L.push_back( Item{ order == 0   ? int( i )
		       : order == 1 ? int( n - i )
				    : 7 } );
   c = 0;
   listSort( L , less );
   const long cut = n > 1 ? n - 1 : 0;
   CHECK( c == passes * cut );
   }
 }

// the tiered vector against std::vector: random insertions, removals and
// reads that grow it past the sizes where the blocks double (64, 128,
// 256 items) and shrink it back, on integers and strings; the edge cases:
// the empty vector violates the contracts of erase(), pop_back() and of an
// index, insertions at the front and at the end, an item of the vector
// inserted into it, the iterators of the standard interface (std::sort
// and a reverse walk), and clear()
ADS_TEST( "tiered-vector" )
{
 TieredVector< int > E;
 CHECK( E.empty() && E.block() == 64 && E.begin() == E.end() );
 CHECK_THROWS( E.erase( 0 ) , contract_violation );
 CHECK_THROWS( E.pop_back() , contract_violation );
 CHECK_THROWS( ( void )E[ 0 ] , contract_violation );
 CHECK_THROWS( E.insert( 1 , 5 ) , contract_violation );
 for( int i = 0 ; i < 1000 ; ++i )  // the front and the end
  if( i % 2 )
   E.insert( 0 , -i );
  else
   E.push_back( i );
 CHECK( E.size() == 1000 && E[ 0 ] == -999 && E[ 999 ] == 998 );
 E.insert( 500 , E[ 0 ] );  // an item of itself
 CHECK( E[ 500 ] == -999 && E.size() == 1001 );
 std::sort( E.begin() , E.end() );
 CHECK( std::is_sorted( E.begin() , E.end() ) );
 int prev = E[ E.size() - 1 ];
 for( auto it = E.end() ; it != E.begin() ; ) {
  --it;
  CHECK( *it <= prev );
  prev = *it;
  }
 E.pop_back();
 CHECK( E.size() == 1000 );
 E.clear();
 CHECK( E.empty() && E.block() == 64 );
 tiered< int >( 1 , 5000 , 5 , []( int t ) { return( t ); } );
 tiered< int >( 2 , 150000 , 7 , []( int t ) { return( t ); } );  // grow
 TieredVector< int > G;  // past 4 b^2 and back
 for( int i = 0 ; i < 70000 ; ++i )
  G.insert( std::size_t( i ) / 2 , i );
 CHECK( G.block() == 256 && G.size() == 70000 );
 while( G.size() > 100 )
  G.erase( G.size() / 3 );
 CHECK( G.block() == 64 && G.size() == 100 );
 tiered< std::string >( 3 , 4000 , 6 , []( int t ) {
  return( std::to_string( t ) + std::string( 20 , 'w' ) );
  } );
 }

/// the allocations made through Allocs
std::size_t allocs = 0;

/// an allocator that counts its allocations, of std::allocator otherwise
template< class T >
struct Allocs
{
 using value_type = T;
 Allocs( void ) = default;
 template< class U >
 Allocs( const Allocs< U > & ) noexcept { }
 T * allocate( std::size_t n ) {
  ++allocs;
  return( std::allocator< T >().allocate( n ) );
  }
 void deallocate( T * p , std::size_t n ) noexcept {
  std::allocator< T >().deallocate( p , n );
  }
 template< class U >
 bool operator==( const Allocs< U > & ) const noexcept {
  return( true );
  }
 };

// the ends of the tiered vector at three sizes, each a whole number of
// blocks: 1000 pairs { push_front(); pop_front() } and 1000 pairs
// { push_back(); pop_back() } allocate a block at each end at most (and
// the directory of the blocks), where a block made and freed at each
// pair took Theta( sqrt( n ) ) per pair
ADS_TEST( "tiered-vector-ends" )
{
 for( int n : { 1 << 13 , 1 << 15 , 1 << 17 } ) {  // no rebuild at n + 1
  TieredVector< int , Allocs< int > > v;
  for( int i = 0 ; i < n ; ++i )
   v.push_back( i );
  allocs = 0;
  for( int r = 0 ; r < 1000 ; ++r ) {
   v.push_front( -r );
   CHECK( v.front() == -r );
   v.pop_front();
   }
  for( int r = 0 ; r < 1000 ; ++r ) {
   v.push_back( r );
   CHECK( v.back() == r );
   v.pop_back();
   }
  CHECK( allocs <= 4 );
  CHECK( ( v.size() == std::size_t( n ) ) && ( v.front() == 0 ) &&
	 ( v.back() == n - 1 ) );
  for( int i = 0 ; i < n ; i += 97 )
   CHECK( v[ std::size_t( i ) ] == i );
  for( int r = 0 ; r < 3 * int( v.block() ) ; ++r )  // the spare blocks
   v.pop_front();                                  // freed in turn
  CHECK( v.front() == 3 * int( v.block() ) );
  }
 }

/*------------------------- THE STABLE SEQUENCES ---------------------------*/

/// the items of a RankedList, in order
template< class L >
std::vector< int > itemsOf( const L & l )
{
 return( std::vector< int >( l.begin() , l.end() ) );
 }

/// the items of a std::list, in order
std::vector< int > itemsOf( const std::list< int > & l )
{
 return( std::vector< int >( l.begin() , l.end() ) );
 }

/// true if the ranks of the items of \f$ L \f$, by rankOf() and nth(), are
/// their positions, and at() reads them, forwards and backwards
template< class L >
bool ranked( const L & l )
{
 std::size_t r = 0;
 for( auto it = l.begin() ; it != l.end() ; ++it , ++r )
  if( ( l.rankOf( it ) != r ) || ( l.nth( r ) != it ) ||
      ( &l.at( r ) != &*it ) )
   return( false );
 if( ( l.rankOf( l.end() ) != l.size() ) || ( l.nth( r ) != l.end() ) ||
     ( r != l.size() ) )
  return( false );
 for( auto it = l.end() ; it != l.begin() ; ) {
  --it;
  if( l.rankOf( it ) != --r )
   return( false );
  }
 return( true );
 }

// RankedList against std::list on random insertions, erasures and the
// three splices, within one list and between two, every item a distinct
// number whose node is remembered: after each step the items are those of
// std::list, the ranks those of the positions, and every iterator taken at
// the insertion still points to its item, wherever it has gone
ADS_TEST( "ranked-list" )
{
 using RL = RankedList< int >;
 static_assert( std::bidirectional_iterator< RL::iterator > &&
		std::bidirectional_iterator< RL::const_iterator > );
 // the three links, the priority of 64 bits and the size (40 bytes on 64
 // bits), then the item
 static_assert( RL::nodeBytes() >= 3 * sizeof( void * ) +
				     sizeof( std::uint64_t ) +
				     sizeof( std::size_t ) + sizeof( int ) );
 std::mt19937_64 g( 11 );
 RL a , b;
 std::list< int > A , B;
 std::vector< RL::iterator > at;  // the node of each item, by its number
 std::vector< bool > in;          // the item is in a list
 int next = 0;
 auto rnd = [ & ]( std::size_t n ) {
  return( std::size_t( g() % ( n ? n : 1 ) ) );
  };
 const int steps = test::scaled( 6000 , 1200 );
 for( int s = 0 ; s < steps ; ++s ) {
  const bool first = g() & 1;
  RL &l = first ? a : b , &o = first ? b : a;
  std::list< int > &L = first ? A : B , &O = first ? B : A;
  switch( g() % 9 ) {
   case 0:
   case 1:
   case 2: {  // an insertion at a random place
    const std::size_t r = rnd( l.size() + 1 );
    auto it = l.insert( l.nth( r ) , next );
    L.insert( std::next( L.begin() , std::ptrdiff_t( r ) ) , next );
    CHECK( *it == next && l.rankOf( it ) == r );
    at.push_back( it );
    in.push_back( true );
    ++next;
    break;
    }
   case 3:
   case 4:  // an erasure
    if( ! l.empty() ) {
     const std::size_t r = rnd( l.size() );
     auto it = l.nth( r );
     in[ std::size_t( *it ) ] = false;
     auto nx = l.erase( it );
     auto Lit = L.erase( std::next( L.begin() , std::ptrdiff_t( r ) ) );
     CHECK( ( nx == l.end() ) == ( Lit == L.end() ) );
     CHECK( ( nx == l.end() ) || ( *nx == *Lit ) );
     }
    break;
   case 5: {  // one item of the other list or of this one
    RL & from = ( g() & 1 ) ? o : l;
    std::list< int > & F = ( &from == &o ) ? O : L;
    if( from.empty() )
     break;
    const std::size_t r = rnd( from.size() ) , p = rnd( l.size() + 1 );
    auto i = from.nth( r );
    auto pos = l.nth( p );
    auto I = std::next( F.begin() , std::ptrdiff_t( r ) );
    auto P = std::next( L.begin() , std::ptrdiff_t( p ) );
    l.splice( pos , from , i );
    L.splice( P , F , I );
    break;
    }
   case 6: {  // a range of the other list
    const std::size_t r1 = rnd( o.size() + 1 ) ,
		      r2 = r1 + rnd( o.size() - r1 + 1 ) ,
		      p = rnd( l.size() + 1 );
    auto f = o.nth( r1 ) , e = o.nth( r2 );
    auto pos = l.nth( p );
    l.splice( pos , o , f , e );
    L.splice( std::next( L.begin() , std::ptrdiff_t( p ) ) , O ,
	      std::next( O.begin() , std::ptrdiff_t( r1 ) ) ,
	      std::next( O.begin() , std::ptrdiff_t( r2 ) ) );
    break;
    }
   case 7: {  // a range of this list, moved before or after itself
    const std::size_t n = l.size();
    const std::size_t r1 = rnd( n + 1 ) , r2 = r1 + rnd( n - r1 + 1 );
    std::size_t p = rnd( n - ( r2 - r1 ) + 1 );  // a place outside
    if( p >= r1 )
     p += r2 - r1;
    auto f = l.nth( r1 ) , e = l.nth( r2 ) , pos = l.nth( p );
    l.splice( pos , l , f , e );
    L.splice( std::next( L.begin() , std::ptrdiff_t( p ) ) , L ,
	      std::next( L.begin() , std::ptrdiff_t( r1 ) ) ,
	      std::next( L.begin() , std::ptrdiff_t( r2 ) ) );
    break;
    }
   default:  // the whole other list
    if( ( g() % 8 ) == 0 ) {
     const std::size_t p = rnd( l.size() + 1 );
     l.splice( l.nth( p ) , o );
     L.splice( std::next( L.begin() , std::ptrdiff_t( p ) ) , O );
     }
   }
  CHECK( itemsOf( a ) == itemsOf( A ) && itemsOf( b ) == itemsOf( B ) );
  if( ( s % 97 ) == 0 ) {
   CHECK( ranked( a ) && ranked( b ) );
   for( std::size_t i = 0 ; i < at.size() ; ++i )
    if( in[ i ] )
     CHECK( *at[ i ] == int( i ) && RL::iteratorOf( &*at[ i ] ) == at[ i ] );
   }
  }
 CHECK( ranked( a ) && ranked( b ) );
 // the faces of std::list: the ends, the pushes and the pops
 RL c = { 1 , 2 , 3 };
 c.push_front( 0 );
 c.emplace_back( 4 );
 CHECK( c.front() == 0 && c.back() == 4 && c.size() == 5 );
 c.pop_front();
 c.pop_back();
 CHECK( itemsOf( c ) == std::vector< int >( { 1 , 2 , 3 } ) );
 CHECK( std::vector< int >( c.rbegin() , c.rend() ) ==
	std::vector< int >( { 3 , 2 , 1 } ) );
 RL d( c );
 CHECK( d == c && ! ( d < c ) );
 d.push_back( 0 );
 CHECK( c < d && d != c );
 RL e( std::move( d ) );
 CHECK( d.empty() && e.size() == 4 && ranked( e ) );
 d = e;
 e.clear();
 CHECK( e.empty() && d.size() == 4 && ranked( d ) );
 swap( d , e );
 CHECK( d.empty() && e.size() == 4 && ranked( e ) );
 e.resize( 7 , 9 );
 CHECK( itemsOf( e ) == std::vector< int >( { 1 , 2 , 3 , 0 , 9 , 9 , 9 } ) );
 e.resize( 2 );
 CHECK( itemsOf( e ) == std::vector< int >( { 1 , 2 } ) );
 e.insert( e.nth( 1 ) , { 7 , 8 } );
 e.insert( e.end() , 2 , 5 );
 CHECK( itemsOf( e ) == std::vector< int >( { 1 , 7 , 8 , 2 , 5 , 5 } ) &&
	ranked( e ) );
 e.erase( e.nth( 1 ) , e.nth( 4 ) );
 CHECK( itemsOf( e ) == std::vector< int >( { 1 , 5 , 5 } ) );
 e.assign( { 4 , 4 } );
 CHECK( itemsOf( e ) == std::vector< int >( { 4 , 4 } ) && ranked( e ) );
 }

// the operations that link the nodes again, against std::list: the erasure
// of a set of iterators (few, by one at a time, and many, in one pass),
// remove_if(), unique(), reverse(), sort() and merge(); every node keeps
// its address, and the treaps stay valid (the invariant, at the level 3)
ADS_TEST( "ranked-list-relink" )
{
 using RL = RankedList< int >;
 std::mt19937_64 g( 5 );
 for( std::size_t n : { std::size_t( 0 ) , std::size_t( 1 ) ,
			std::size_t( 37 ) ,
			std::size_t( 1000 ) } ) {
  std::vector< int > V( n );
  for( int & v : V )
   v = int( g() % 50 );
  for( std::size_t k : { std::size_t( 0 ) , std::size_t( 2 ) , n / 2 , n } ) {
   if( k > n )
    continue;
   RL l( V.begin() , V.end() );
   std::vector< RL::const_iterator > S;
   std::vector< std::size_t > R( n );
   for( std::size_t i = 0 ; i < n ; ++i )
    R[ i ] = i;
   std::shuffle( R.begin() , R.end() , g );
   R.resize( k );
   std::vector< bool > gone( n , false );
   for( std::size_t r : R ) {
    S.push_back( l.nth( r ) );
    gone[ r ] = true;
    }
   std::vector< int > W;
   std::vector< const int * > P;  // the addresses of the survivors
   for( std::size_t i = 0 ; i < n ; ++i )
    if( ! gone[ i ] ) {
     W.push_back( V[ i ] );
     P.push_back( &l.at( i ) );
     }
   CHECK( l.erase( S ) == k && itemsOf( l ) == W && ranked( l ) );
   std::size_t i = 0;
   for( const int & x : l )
    CHECK( &x == P[ i++ ] );
   }
  RL l( V.begin() , V.end() );
  std::list< int > L( V.begin() , V.end() );
  std::vector< const int * > P;
  for( const int & x : l )
   P.push_back( &x );
  auto odd = []( int x ) { return( ( x % 2 ) == 1 ); };
  CHECK( l.remove_if( odd ) == L.remove_if( odd ) &&
	 itemsOf( l ) == itemsOf( L ) && ranked( l ) );
  l.reverse();
  L.reverse();
  CHECK( itemsOf( l ) == itemsOf( L ) && ranked( l ) );
  l.sort();
  L.sort();
  CHECK( itemsOf( l ) == itemsOf( L ) && ranked( l ) );
  CHECK( l.unique() == L.unique() && itemsOf( l ) == itemsOf( L ) &&
	 ranked( l ) );
  RL m = { 3 , 7 , 7 , 40 };
  std::list< int > M = { 3 , 7 , 7 , 40 };
  l.merge( m );
  L.merge( M );
  CHECK( m.empty() && itemsOf( l ) == itemsOf( L ) && ranked( l ) );
  for( const int * p : P )  // the survivors kept their nodes
   if( std::find_if( l.begin() , l.end() , [ p ]( const int & x ) {
	return( &x == p );
        } ) != l.end() )
    CHECK( RL::iteratorOf( p ) != l.end() && &*RL::iteratorOf( p ) == p );
  }
 }

// the nodes of RankedList from the shared pool, on several threads: four
// threads build a list each at once, the lists are spliced into one by the
// main thread, and a fifth thread erases all their nodes, each freed into
// the heap of the thread that made it (under the sanitizer of addresses,
// any node freed twice or lost is reported)
ADS_TEST( "ranked-list-threads" )
{
 using RL = RankedList< int >;
 const int n = test::scaled( 20000 , 2000 );
 std::vector< RL > L( 4 );
 std::vector< std::thread > T;
 for( int t = 0 ; t < 4 ; ++t )
  T.emplace_back( [ &L , t ]( void ) {
   for( int i = 0 ; i < n ; ++i )
    L[ std::size_t( t ) ].insert(
      L[ std::size_t( t ) ].nth( std::size_t( i ) / 2 ) , t * n + i );
   } );
 for( auto & t : T )
  t.join();
 RL all;
 for( auto & l : L )
  all.splice( all.end() , l );
 CHECK( all.size() == std::size_t( 4 * n ) && ranked( all ) );
 std::thread( [ &all ]( void ) { all.clear(); } ).join();
 CHECK( all.empty() );
 }

// an item whose copy throws on the k-th copy, and a comparison that
// throws: the insertions are all or nothing, and sort() and merge() leave
// the lists as they were
ADS_TEST( "ranked-list-exceptions" )
{
 RankedList< Bomb > l;
 for( int i = 0 ; i < 10 ; ++i )
  l.emplace_back( i );
 std::vector< Bomb > V( 5 , Bomb( 99 ) );
 Bomb::left = 3;
 CHECK_THROWS( l.insert( l.nth( 4 ) , V.begin() , V.end() ) ,
	       std::runtime_error );
 Bomb::left = 0;
 CHECK_THROWS( l.insert( l.begin() , V[ 0 ] ) , std::runtime_error );
 Bomb::left = -1;
 CHECK( l.size() == 10 );
 int i = 0;
 for( const Bomb & b : l )
  CHECK( b.v == i++ );
 int calls = 0;
 auto bad = [ &calls ]( const Bomb & x , const Bomb & y ) {
  if( ++calls == 7 )
   throw( std::runtime_error( "less" ) );
  return( x.v > y.v );
  };
 CHECK_THROWS( l.sort( bad ) , std::runtime_error );
 i = 0;
 for( const Bomb & b : l )
  CHECK( b.v == i++ );
 }

// SegmentedVector against a vector of optional items: random insertions at
// the end and in the tombstones, erasures and compactions, the handles
// stable between compactions and remapped by them, the addresses of the
// items never moved by a growth, and the scan by the bitmaps
ADS_TEST( "segmented-vector" )
{
 using SV = SegmentedVector< std::string , 6 >;  // segments of 64
 using H = SV::Handle;
 std::mt19937_64 g( 3 );
 SV v;
 std::vector< std::pair< H , std::string > > M;  // the live items
 std::vector< const std::string * > P;          // and their places
 const int steps = test::scaled( 20000 , 4000 );
 for( int s = 0 ; s < steps ; ++s ) {
  const unsigned c = unsigned( g() % 10 );
  if( ( c < 4 ) || M.empty() ) {
   const std::string x = std::to_string( s ) + std::string( 30 , 'x' );
   const H h = ( c & 1 ) ? v.emplace( x ) : v.emplace_back( x );
   CHECK( v.alive( h ) && v[ h ] == x );
   M.emplace_back( h , x );
   P.push_back( &v[ h ] );
   }
  else if( c < 9 ) {
   const std::size_t i = std::size_t( g() % M.size() );
   v.erase( M[ i ].first );
   CHECK( ! v.alive( M[ i ].first ) );
   M[ i ] = M.back();
   P[ i ] = P.back();
   M.pop_back();
   P.pop_back();
   }
  else if( ( s % 50 ) == 0 ) {
   std::vector< H > R( v.slots() , SV::kNone );
   for( std::size_t h = 0 ; h < R.size() ; ++h )
    R[ h ] = H( h );
   H last = 0;
   bool up = true;
   v.compact( [ & ]( H o , H n ) {
    up = up && ( n < o ) && ( n >= last );
    last = n;
    R[ o ] = n;
    } );
   CHECK( up && v.tombstones() == 0 && v.slots() == v.size() );
   for( std::size_t i = 0 ; i < M.size() ; ++i ) {
    M[ i ].first = R[ M[ i ].first ];
    P[ i ] = &v[ M[ i ].first ];
    }
   }
  CHECK( v.size() == M.size() );
  if( ( s % 101 ) == 0 ) {
   for( std::size_t i = 0 ; i < M.size() ; ++i )
    CHECK( v[ M[ i ].first ] == M[ i ].second &&
	   &v[ M[ i ].first ] == P[ i ] );
   std::vector< H > seen , want;
   v.forEach( [ & ]( H h , const std::string & ) { seen.push_back( h ); } );
   for( H h = v.firstAlive() ; h != SV::kNone ; h = v.nextAlive( h + 1 ) )
    want.push_back( h );
   CHECK( seen == want && seen.size() == M.size() );
   }
  }
 // a growth copies the pointers of the segments, never an item
 SegmentedVector< int , 6 > w;
 const int * first = &w[ w.emplace_back( 7 ) ];
 for( int i = 0 ; i < 100000 ; ++i )
  w.emplace_back( i );
 CHECK( first == &w[ 0 ] && *first == 7 &&
	w.segments() == ( 100001 + 63 ) / 64 );
 for( SegmentedVector< int , 6 >::Handle h = 0 ; h < 64000 ; ++h )
  w.erase( h );
 CHECK( w.compact() == 100001 - 64000 &&
	w.segments() == ( 100001 - 64000 + 63 ) / 64 && w[ 0 ] == 63999 );
 SegmentedVector< int , 6 > z( std::move( w ) );
 CHECK( w.empty() && w.slots() == 0 && z.size() == 100001 - 64000 );
 }

// PersistentChain on a random tree of chains: the depth, the ancestors by
// the jumps and the meet of two chains against a walk by the parents, the
// payloads from the last link to the root, and a new epoch that drops
// them all, the strings of the payloads destroyed
ADS_TEST( "persistent-chain" )
{
 using PC = PersistentChain< std::string >;
 using C = PC::Chain;
 PC pc( 64 );
 std::mt19937_64 g( 13 );
 std::vector< C > made{ nullptr };
 const int steps = test::scaled( 20000 , 4000 );
 for( int s = 0 ; s < steps ; ++s ) {  // a parent, mostly a recent one
  const std::size_t m = made.size();
  const std::size_t i =
    ( g() % 4 ) ? m - 1 - std::size_t( g() % std::min< std::size_t >( m , 8 ) )
		: std::size_t( g() % m );
  const C x = pc.push( made[ i ] , std::to_string( s ) );
  CHECK( PC::depth( x ) == PC::depth( made[ i ] ) + 1 &&
	 x->parent == made[ i ] && x->payload == std::to_string( s ) );
  made.push_back( x );
  }
 CHECK( pc.size() == std::size_t( steps ) );
 auto up = []( C x , std::size_t d ) {  // by the parents
  while( PC::depth( x ) > d )
   x = x->parent;
  return( x );
  };
 for( int t = 0 ; t < 2000 ; ++t ) {
  const C a = made[ std::size_t( g() % made.size() ) ];
  const C b = made[ std::size_t( g() % made.size() ) ];
  const std::size_t d = std::size_t( g() % ( PC::depth( a ) + 1 ) );
  CHECK( PC::ancestorAt( a , d ) == up( a , d ) );
  C x = up( a , std::min( PC::depth( a ) , PC::depth( b ) ) ) ,
    y = up( b , std::min( PC::depth( a ) , PC::depth( b ) ) );
  while( x != y ) {
   x = x->parent;
   y = y->parent;
   }
  CHECK( PC::meet( a , b ) == x && PC::meet( b , a ) == x &&
	 PC::meet( a , a ) == a );
  }
 // a long chain: the payloads in order, a visit stopped early
 C x = nullptr;
 for( int i = 0 ; i < 5000 ; ++i )
  x = pc.push( x , std::to_string( i ) );
 CHECK( PC::depth( x ) == 5000 && PC::ancestorAt( x , 1 )->payload == "0" &&
	PC::ancestorAt( x , 4321 )->payload == "4320" &&
	PC::ancestorAt( x , 0 ) == nullptr );
 int k = 4999 , seen = 0;
 PC::forEach( x , [ & ]( const std::string & p ) {
  CHECK( p == std::to_string( k-- ) );
  return( ++seen < 10 );
  } );
 CHECK( seen == 10 && pc.fresh( x ) && pc.fresh( nullptr ) );
 pc.clear();
 CHECK( pc.size() == 0 && ! pc.fresh( made.back() ) );
 const C r = pc.push( nullptr , "root" );
 CHECK( PC::depth( r ) == 1 && r->jump == nullptr && pc.fresh( r ) );
 }

// KeptTree on random trees: the leaves by bound against a scan of all the
// nodes, the visit pruned by a monotone test against the nodes whose
// ancestors all pass it, the subtrees pruned and the parents made leaves
// again, and the compaction, which keeps the shape under new handles
ADS_TEST( "kept-tree" )
{
 using KT = KeptTree< int , double , 6 >;
 using H = KT::Handle;
 std::mt19937_64 g( 9 );
 KT t;
 std::vector< H > live;
 auto bounded = [ & ]( H h ) {  // the bound grows down the tree
  return( ( t[ h ].parent == KT::kNone ) ? 0.0 : t[ t[ h ].parent ].bound );
  };
 const int steps = test::scaled( 3000 , 600 );
 for( int s = 0 ; s < steps ; ++s ) {
  const unsigned c = unsigned( g() % 10 );
  if( live.empty() || ( c == 0 ) )
   live.push_back( t.addRoot( s , double( g() % 100 ) ) );
  else if( c < 7 ) {
   const H p = live[ std::size_t( g() % live.size() ) ];
   live.push_back( t.addChild( p , s , t[ p ].bound + double( g() % 20 ) ) );
   }
  else if( c < 8 ) {
   const H h = live[ std::size_t( g() % live.size() ) ];
   t.setBound( h , std::max( bounded( h ) , t[ h ].bound - 1 ) );
   }
  else if( c < 9 ) {
   const H h = live[ std::size_t( g() % live.size() ) ];
   const std::size_t n = t.size();
   const std::size_t k = t.prune( h );
   CHECK( t.size() == n - k && ! t.alive( h ) );
   std::erase_if( live , [ &t ]( H x ) { return( ! t.alive( x ) ); } );
   }
  else {
   std::vector< H > R( t.slots() , KT::kNone );
   for( std::size_t h = 0 ; h < R.size() ; ++h )
    R[ h ] = H( h );
   t.compact( [ &R ]( H o , H n ) { R[ o ] = n; } );
   for( H & h : live )
    h = R[ h ];
   CHECK( t.slots() == t.size() );
   }
  CHECK( t.size() == live.size() );
  if( ( s % 37 ) == 0 ) {
   // the leaves of bound in [ 10 , 60 ), by increasing bound
   std::vector< std::pair< double , H > > want , got;
   for( H h : live )
    if( ( t[ h ].child == KT::kNone ) && ( t[ h ].bound >= 10 ) &&
	( t[ h ].bound < 60 ) )
     want.emplace_back( t[ h ].bound , h );
   std::sort( want.begin() , want.end() );
   t.leaves( 10 , 60 , [ & ]( H h , const KT::Node & x ) {
    got.emplace_back( x.bound , h );
    } );
   CHECK( got == want );
   // the visit that keeps the bounds below 50, against the nodes whose
   // path from the root is all below 50
   std::vector< H > seen , all;
   std::size_t calls = 0;
   t.visit(
     [ &calls ]( H , const KT::Node & x ) {
      ++calls;
      return( x.bound < 50 );
      } ,
     [ &seen ]( H h , const KT::Node & ) { seen.push_back( h ); } );
   for( H h : live ) {
    bool ok = true;
    for( H x = h ; x != KT::kNone ; x = t[ x ].parent )
     ok = ok && ( t[ x ].bound < 50 );
    if( ok )
     all.push_back( h );
    }
   std::sort( seen.begin() , seen.end() );
   std::sort( all.begin() , all.end() );
   CHECK( seen == all && calls <= t.size() );
   if( t.leafCount() > 0 ) {
    double least = 1e300;
    for( H h : live )
     if( t[ h ].child == KT::kNone )
      least = std::min( least , t[ h ].bound );
    CHECK( t[ t.minLeaf() ].bound == least );
    }
   }
  }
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
/*------------------------- End File sequences.cpp -------------------------*/
/*--------------------------------------------------------------------------*/
