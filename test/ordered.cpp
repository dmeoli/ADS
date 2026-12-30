/*--------------------------------------------------------------------------*/
/*--------------------------- File ordered.cpp -----------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * Tests of the engineered ordered structures, beyond the book: the B+-tree
 * in main memory, the static searches of sorted arrays, the packed memory
 * arrays, the selection, the range minimum queries, the intersections of
 * sorted sets and the union of disjoint sets. Each one is checked against
 * a reference of the standard library on random operations and on the edge
 * cases, at the level 3 of the contracts. An oracle of the order feeds the
 * same keys of a hostile alphabet (high bytes, NUL, -0 and +0, the extreme
 * integers, many duplicates) to every ordered dictionary and index, whose
 * order must be that of `std::ranges::sort`.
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
#include "RoaringChecks.h"

#include "ADS/dictionary/AdaptiveRadixTree.h"
#include "ADS/dictionary/PatriciaTrie.h"
#include "ADS/dictionary/Trie.h"
#include "ADS/dictionary/TwoLevelDictionary.h"
#include "ADS/mfset/MFSet.h"
#include "ADS/mfset/RemUnionFind.h"
#include "ADS/priority/MinMaxHeap.h"
#include "ADS/priority/SequenceHeap.h"
#include "ADS/search/CompressedPGMIndex.h"
#include "ADS/search/CountLess.h"
#include "ADS/search/DynamicPGMIndex.h"
#include "ADS/search/NthElement.h"
#include "ADS/search/PackedMemoryArray.h"
#include "ADS/search/PGMIndex.h"
#include "ADS/search/StaticSearch.h"
#include "ADS/search/WordRangeMinimum.h"
#include "ADS/set/BoolSet.h"
#include "ADS/set/RoaringBitmap.h"
#include "ADS/set/VectorIntersection.h"
#include "ADS/sort/InsertionSort.h"
#include "ADS/sort/LearnedSort.h"
#include "ADS/sort/QuicksortAdversary.h"
#include "ADS/tree/BTreeMap.h"
#include "ADS/concurrent/ConcurrentFlatTable.h"
#include "ADS/concurrent/SingleWriterFlatTable.h"
#include "ADS/string/FrontCoding.h"
#include "ADS/string/RearCoding.h"

#include <algorithm>
#include <bit>
#include <cstdint>
#include <iterator>
#include <limits>
#include <map>
#include <numeric>
#include <random>
#include <set>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

/*--------------------------------------------------------------------------*/
/*------------------------------- USING ------------------------------------*/
/*--------------------------------------------------------------------------*/

using namespace ADS;

namespace
{

/// the pairs of a map in the order of its iterators, forward
template< class M >
auto forward( const M & m )
{
 std::vector< std::pair< typename M::Key , typename M::Value > > P;
 for( const auto & [ k , v ] : m )
  P.emplace_back( k , v );
 return( P );
 }

/// the pairs of a map in the order of its iterators, backward
template< class M >
auto backward( const M & m )
{
 std::vector< std::pair< typename M::Key , typename M::Value > > P;
 for( auto it = m.end() ; it != m.begin() ; ) {
  --it;
  P.emplace_back( ( *it ).first , ( *it ).second );
  }
 std::reverse( P.begin() , P.end() );
 return( P );
 }

template< class R >
auto pairs( const R & r )
{
 using K = std::remove_cv_t< typename R::key_type >;
 std::vector< std::pair< K , typename R::mapped_type > > P( r.begin() ,
							   r.end() );
 return( P );
 }

/// random insertions, removals and searches on M against std::map, with
/// keys in [ 0 , u )
template< class M >
void against( std::mt19937 & g , int ops , int u )
{
 M m;
 std::map< int , int > ref;
 std::uniform_int_distribution< int > key( 0 , u - 1 ) , op( 0 , 9 );
 for( int t = 0 ; t < ops ; ++t ) {
  const int k = key( g ) , o = op( g );
  if( o < 5 ) {
   CHECK( m.insert( k , t ) == ( ref.find( k ) == ref.end() ) );
   ref[ k ] = t;
   }
  else if( o < 8 ) {
   CHECK( m.remove( k ) == ( ref.erase( k ) == 1 ) );
   }
  else {
   const auto it = ref.find( k );
   const auto v = m.lookup( k );
   CHECK( v.has_value() == ( it != ref.end() ) );
   if( v )
    CHECK( *v == it->second );
   const auto lb = m.lowerBound( k );
   const auto rl = ref.lower_bound( k );
   CHECK( ( lb == m.end() ) == ( rl == ref.end() ) );
   if( rl != ref.end() )
    CHECK( ( *lb ).first == rl->first );
   const auto ub = m.upperBound( k );
   const auto ru = ref.upper_bound( k );
   CHECK( ( ub == m.end() ) == ( ru == ref.end() ) );
   if( ru != ref.end() )
    CHECK( ( *ub ).first == ru->first );
   if constexpr( requires { m.rank( k ); } ) {  // the order statistics
    const auto r = std::size_t( std::distance( ref.begin() , rl ) );
    CHECK( m.rank( k ) == r );
    const auto s = m.select( r );
    CHECK( ( s == m.end() ) == ( rl == ref.end() ) );
    if( rl != ref.end() )
     CHECK( ( *s ).first == rl->first );
    CHECK( m.select( ref.size() ) == m.end() );
    }
   }
  CHECK( m.size() == ref.size() );
  }
 CHECK( forward( m ) == pairs( ref ) );
 CHECK( backward( m ) == pairs( ref ) );
 for( const auto & [ k , v ] : ref )  // all out, the tree shrinks
  CHECK( m.remove( k ) );
 CHECK( m.empty() && ( m.height() == 0 ) && ( m.begin() == m.end() ) );
 }

/*--------------------------------------------------------------------------*/
/*-------------------------------- TESTS -----------------------------------*/
/*--------------------------------------------------------------------------*/

// the counts of the children of a tree of 4 places per node and at least
// 4 levels, kept by moving them with the children in the splits, the
// merges and the borrows: the rank and the selection of every key against
// std::map after each insertion and removal, the invariant checking the
// counts as well
ADS_TEST( "btree-map-counts" )
{
 std::mt19937 g( 37 );
 BTreeMap< int , int , std::less< int > , 16 , true > T;
 std::map< int , int > M;
 int tallest = 0;
 for( int op = 0 ; op < 6000 ; ++op ) {
  const int k = int( g() % 2000 );
  if( g() % 4 ) {
   T.insert( k , op );
   M[ k ] = op;
   }
  else {
   CHECK( T.remove( k ) == ( M.erase( k ) == 1 ) );
   }
  tallest = std::max( tallest , T.height() );
  if( op % 97 == 0 ) {
   std::size_t r = 0;
   for( const auto & [ x , v ] : M ) {
    CHECK( T.rank( x ) == r );
    CHECK( ( *T.select( r ) ).first == x );
    ++r;
    }
   CHECK( T.select( r ) == T.end() );
   }
  }
 CHECK( tallest >= 4 && T.size() == M.size() );
 }

// whether the leaves and the internal nodes of the B+-tree T of nodes of
// 512 bytes hold the most pairs and keys that fit in them
template< class T >
constexpr bool mostThatFit()
{
 using K = typename T::Key;
 using V = typename T::Value;
 return( ( ADS::detail::btreeLeafBytes< K , V >( T::L ) <= 512 ) &&
	  ( ADS::detail::btreeLeafBytes< K , V >( T::L + 1 ) > 512 ) &&
	  ( ADS::detail::btreeInnerBytes< K >( T::I ) <= 512 ) &&
	  ( ADS::detail::btreeInnerBytes< K >( T::I + 1 ) > 512 ) );
 }

// the B+-tree against std::map on random operations (with the ranks and
// the selections of the counted tree too), with nodes of 4
// places (every operation splits or merges) and of the default size, on
// few and on many distinct keys; the empty tree, one key, the keys in
// increasing and decreasing order (the nodes of the edges filled, and
// their bytes), the largest and the smallest integer as keys (the
// padding), an infinite key, strings (the binary search), build() from
// sorted pairs, copies, moves, swaps, erase( it ), forRange(), a value of
// the tree inserted again, and a key not sorted in build()
ADS_TEST( "btree-map" )
{
 // the nodes of the default 512 bytes in 8 lines, the header included:
 // on any ABI the most pairs and keys that fit, and with the links of 64
 // bits 30 pairs or keys of 64 bits, the counts of R on top (the links of
 // 32 bits leave room for more)
 using M64 = BTreeMap< std::uint64_t , std::uint64_t >;
 using MR64 = BTreeMap< std::uint64_t , std::uint64_t ,
			std::less< std::uint64_t > , 512 , true >;
 using MInt = BTreeMap< int , int >;
 static_assert( mostThatFit< M64 >() && mostThatFit< MR64 >() &&
		mostThatFit< MInt >() );
 constexpr bool P64 = sizeof( void * ) == 8;
 static_assert( ! P64 || ( ( M64::L == 30 ) && ( M64::I == 30 ) ) );
 static_assert( ! P64 || ( MR64::I == 30 ) );
 static_assert( ! P64 || ( ( MInt::L == 61 ) && ( MInt::I == 40 ) ) );
 static_assert( BTreeMap< int , int , std::less< int > , 16 >::L == 4 );
 std::mt19937 g( 31 );
 against< BTreeMap< int , int , std::less< int > , 16 > >( g , 20000 , 50 );
 against< BTreeMap< int , int , std::less< int > , 16 > >( g , 20000 , 5000 );
 against< BTreeMap< int , int > >( g , 30000 , 3000 );
 against< BTreeMap< int , int , std::less<> , 64 > >( g , 20000 , 400 );
 against< BTreeMap< int , int , std::less< int > , 16 , true > >( g , 20000 ,
								  3000 );
 against< BTreeMap< int , int , std::less< int > , 512 , true > >( g , 20000 ,
							       5000 );

 BTreeMap< int , int > e;
 CHECK( e.empty() && ! e.lookup( 1 ) && ! e.remove( 1 ) );
 CHECK( ( e.begin() == e.end() ) && ( e.lowerBound( 0 ) == e.end() ) &&
	( e.upperBound( 0 ) == e.end() ) && ( e.height() == 0 ) &&
	( e.bytes() >= sizeof( e ) ) );
 CHECK( e.insert( 7 , 70 ) && ! e.insert( 7 ,
					  71 ) && ( *e.lookup( 7 ) == 71 ) );
 CHECK( ( e.size() == 1 ) && ( e.height() == 1 ) );
 CHECK( ( ( *e.begin() ).first == 7 ) && ( e.upperBound( 7 ) == e.end() ) );
 CHECK( ( *--e.end() ).first == 7 );
 CHECK( e.remove( 7 ) && e.empty() && ( e.begin() == e.end() ) );
 // the names of std::map: lower_bound(), upper_bound(), equal_range() and
 // count(), the same iterators as lowerBound() and upperBound()
 for( int k = 0 ; k < 100 ; k += 2 )
  e.insert( k , -k );
 for( int k = -1 ; k < 102 ; ++k ) {
  const auto [ lo , hi ] = e.equal_range( k );
  CHECK( ( lo == e.lowerBound( k ) ) && ( hi == e.upperBound( k ) ) &&
	 ( lo == e.lower_bound( k ) ) && ( hi == e.upper_bound( k ) ) );
  CHECK( ( e.count( k ) ==
	   std::size_t( ( k >= 0 ) && ( k < 100 ) && ( k % 2 == 0 ) ) ) &&
	 ( std::distance( lo , hi ) == std::ptrdiff_t( e.count( k ) ) ) );
  }
 e.clear();

 for( int dir = 0 ; dir < 2 ; ++dir ) {            // in order: full nodes
  BTreeMap< int , int , std::less< int > , 64 > m;  // 8 pairs, 7 keys
  const int n = 5000;
  for( int i = 0 ; i < n ; ++i ) {
   const int k = dir ? n - 1 - i : i;
   CHECK( m.insert( k , -k ) );
   }
  CHECK( m.size() == std::size_t( n ) );
  CHECK( m.bytes() >= sizeof( m ) + std::size_t( n ) / 8 * 64 );
  int h = 1;  // the height of full nodes
  for( long c = 8 ; c < n ; c *= 8 )
   ++h;
  CHECK( m.height() <= h + 1 );
  int i = 0;
  for( const auto & [ k , v ] : m ) {
   CHECK( ( k == i ) && ( v == -i ) );
   ++i;
   }
  for( int k = 0 ; k < n ; k += 2 )
   CHECK( m.remove( k ) );
  for( int k = 0 ; k < n ; ++k )
   CHECK( m.contains( k ) == ( k % 2 == 1 ) );
  }

 {  // the limits of the type
  BTreeMap< std::int64_t , int , std::less< std::int64_t > , 16 > m;
  const auto M = std::numeric_limits< std::int64_t >::max();
  const auto m0 = std::numeric_limits< std::int64_t >::min();
  for( std::int64_t k : { M , m0 , std::int64_t( 0 ) , M - 1 , m0 + 1 } )
   CHECK( m.insert( k , 1 ) );
  for( int k = -20 ; k <= 20 ; ++k )
   m.insert( k , 2 );
  CHECK( m.contains( M ) && m.contains( m0 ) );
  CHECK( ( *m.lowerBound( M ) ).first == M );
  CHECK( m.upperBound( M ) == m.end() );
  CHECK( ( *m.upperBound( M - 1 ) ).first == M );
  CHECK( ( *m.begin() ).first == m0 );
  CHECK( m.remove( M ) && ! m.contains( M ) && m.contains( M - 1 ) );
  CHECK( m.lowerBound( M ) == m.end() );
  }

 {  // the infinity as a key
  BTreeMap< double , int , std::less< double > , 32 > m;
  const double inf = std::numeric_limits< double >::infinity();
  m.insert( inf , 1 );
  m.insert( -inf , 2 );
  for( int k = 0 ; k < 30 ; ++k )
   m.insert( k * 0.5 , k );
  CHECK( m.contains( inf ) && m.contains( -inf ) && ! m.contains( 0.25 ) );
  CHECK( ( *m.lowerBound( 100.0 ) ).first == inf );
  CHECK( m.upperBound( inf ) == m.end() );
  }

 {  // strings: the binary search
  BTreeMap< std::string , int , std::less< std::string > , 128 > m;
  std::map< std::string , int > ref;
  for( int t = 0 ; t < 3000 ; ++t ) {
   const std::string k = "key" + std::to_string( g() % 700 );
   if( g() % 3 ) {
    m.insert( k , t );
    ref[ k ] = t;
    }
   else
    CHECK( m.remove( k ) == ( ref.erase( k ) == 1 ) );
   }
  CHECK( forward( m ) == pairs( ref ) );
  CHECK( ( *m.lowerBound( "key5" ) ).first ==
	 ref.lower_bound( "key5" )->first );
  }

 {  // build, copies, erase( it )
  std::vector< std::pair< int , int > > P;
  for( int i = 0 ; i < 1000 ; ++i )
   P.emplace_back( 3 * i , i );
  BTreeMap< int , int , std::less< int > , 64 > m;
  m.build( P.begin() , P.end() );
  CHECK( ( m.size() == 1000 ) && ( forward( m ) == P ) );
  auto c = m;  // a copy is independent
  CHECK( forward( c ) == P );
  c.remove( 0 );
  CHECK( m.contains( 0 ) && ! c.contains( 0 ) );
  auto d = std::move( c );
  CHECK( ( d.size() == 999 ) && c.empty() );
  d.swap( c );
  CHECK( ( c.size() == 999 ) && d.empty() );
  d = c;
  CHECK( forward( d ) == forward( c ) );
  auto it = m.lowerBound( 1 );  // the pair of 3, erased
  it = m.erase( it );
  CHECK( ( ( *it ).first == 6 ) && ! m.contains( 3 ) );
  std::vector< int > R;
  m.forRange( 10 , 31 , [ & ]( int k , int ) { R.push_back( k ); } );
  CHECK( R == std::vector< int >( { 12 , 15 , 18 , 21 , 24 , 27 , 30 } ) );
  R.clear();
  m.forRange( 5000 , 6000 , [ & ]( int k , int ) { R.push_back( k ); } );
  CHECK( R.empty() );
  m.build( P.begin() , P.begin() );  // empty
  CHECK( m.empty() && ( m.begin() == m.end() ) );
  m.build( P.begin() , P.begin() + 1 );
  CHECK( ( m.size() == 1 ) && ( m.height() == 1 ) );
  std::swap( P[ 4 ] , P[ 5 ] );
  CHECK_THROWS( m.build( P.begin() , P.end() ) , contract_violation );
  }

 {  // a value of the tree itself
  BTreeMap< int , std::string , std::less< int > , 64 > m;
  for( int i = 0 ; i < 200 ; i += 2 )
   m.insert( i , std::string( 40 , char( 'a' + i % 26 ) ) );
  for( int i = 1 ; i < 200 ; i += 2 ) {
   const std::string * v = m.find( i - 1 );
   m.insert( i , *v );
   CHECK( *m.find( i ) == *m.find( i - 1 ) );
   }
  *m.find( 0 ) = "zero";
  CHECK( *m.lookup( 0 ) == "zero" );
  }
 }


// the static searches against std::lower_bound and std::upper_bound: the
// empty array, one item, every size up to 300 (the partial nodes of each
// level), many equal items, the limits of the type (the padding) as
// items and as keys, doubles with the infinities, strings and a reversed
// order (the scan in place of the count), copies, and an unsorted array
ADS_TEST( "static-search" )
{
 std::mt19937 g( 32 );
 auto check = [ & ]< class T , class C >( const std::vector< T > & A ,
					 const std::vector< T > & Q ,
					 C less ) {
  const SPlusTree< T , C > S( A , less );
  const SPlusTree< T , C > S2 = S;  // a copy
  CHECK( ( S.size() == A.size() ) && ( S.empty() == A.empty() ) );
  for( std::size_t i = 0 ; i < A.size() ; ++i )
   CHECK( ! ( less( S[ i ] , A[ i ] ) || less( A[ i ] , S[ i ] ) ) );
  for( const T & q : Q ) {
   const auto lo = std::size_t(
     std::lower_bound( A.begin() , A.end() , q , less ) - A.begin() );
   const auto up = std::size_t(
     std::upper_bound( A.begin() , A.end() , q , less ) - A.begin() );
   CHECK( S.lowerBound( q ) == lo );
   CHECK( S2.lowerBound( q ) == lo );
   CHECK( S.upperBound( q ) == up );
   CHECK( S.contains( q ) == ( lo < up ) );
   CHECK( branchlessLowerBound( A , q , less ) == lo );
   }
  };
 for( std::size_t n = 0 ; n <= 300 ; n += ( n < 80 ? 1 : 29 ) ) {
  std::vector< std::uint32_t > A( n ) , Q;
  for( auto & a : A )
   a = g() % ( 3 * n + 1 );
  std::sort( A.begin() , A.end() );
  for( std::uint32_t q = 0 ; q <= 3 * n + 2 ; ++q )
   Q.push_back( q );
  check( A , Q , std::less< std::uint32_t >() );
  }
 {  // a few levels, the limits
  std::vector< std::uint64_t > A( 20000 ) , Q;
  for( auto & a : A )
   a = g() % 5000;
  const auto M = std::numeric_limits< std::uint64_t >::max();
  A[ 0 ] = 0;
  A[ 1 ] = M;
  A[ 2 ] = M;
  std::sort( A.begin() , A.end() );
  for( int t = 0 ; t < 3000 ; ++t )
   Q.push_back( g() % 5100 );
  for( std::uint64_t q : { std::uint64_t( 0 ) , M , M - 1 } )
   Q.push_back( q );
  check( A , Q , std::less< std::uint64_t >() );
  std::vector< std::uint64_t > E( 20000 , 7 );  // all equal
  check( E , std::vector< std::uint64_t >( { 6 , 7 , 8 } ) ,
	 std::less< std::uint64_t >() );
  }
 {
  const double inf = std::numeric_limits< double >::infinity();
  std::vector< double > A = { -inf , -1.5 , 0 , 0 , 2.5 , inf , inf };
  check( A , std::vector< double >( { -inf , -2 , 0 , 1 , 3 , inf } ) ,
	 std::less< double >() );
  std::vector< int > R( 1000 );  // a reversed order
  for( int i = 0 ; i < 1000 ; ++i )
   R[ i ] = 2000 - 2 * i;
  std::vector< int > QR;
  for( int q = -3 ; q < 2004 ; ++q )
   QR.push_back( q );
  check( R , QR , std::greater< int >() );
  std::vector< std::int64_t > N( 777 );  // negative keys, std::less<>
  for( int i = 0 ; i < 777 ; ++i )
   N[ i ] = 3 * i - 1000;
  std::vector< std::int64_t > QN;
  for( int q = -1005 ; q < 1340 ; ++q )
   QN.push_back( q );
  check( N , QN , std::less<>() );
  }
 const SPlusTree< int > E0;
 CHECK( E0.empty() && ( E0.lowerBound( 5 ) == 0 ) && ( E0.height() == 0 ) );
 std::vector< int > U = { 1 , 3 , 2 };
 CHECK_THROWS( SPlusTree< int >( U ) , contract_violation );
 CHECK_THROWS( ( void )branchlessLowerBound( U , 2 ) , contract_violation );
 }

// the selection against std::nth_element on random, sorted, reversed,
// equal, few distinct and organ-pipe inputs of every size up to 100 and of
// 10^4 and 10^5 items (the sampling of Floyd and Rivest), every rank of
// the small ones, doubles, strings with a reversed order, the adversary
// that keeps the pivot at the end (the fallback to the median of the
// medians), and a rank out of the range
ADS_TEST( "nth-element" )
{
 std::mt19937 g( 33 );
 auto check = [ & ]( std::vector< int > A , std::size_t k ) {
  std::vector< int > B = A;
  std::sort( B.begin() , B.end() );
  CHECK( nthElement( A , k ) == B[ k ] );
  std::sort( A.begin() , A.end() );  // the same items
  CHECK( A == B );
  };
 for( std::size_t n = 1 ; n <= 100 ; ++n )
  for( int p = 0 ; p < 6 ; ++p ) {
   std::vector< int > A( n );
   for( std::size_t i = 0 ; i < n ; ++i )
    A[ i ] = p == 0   ? int( g() % 1000 )
	     : p == 1 ? int( i )
	     : p == 2 ? int( n - i )
	     : p == 3 ? 5
	     : p == 4 ? int( g() % 3 )
		      : int( std::min( i , n - 1 - i ) );
   for( std::size_t k = 0 ; k < n ; ++k )
    check( A , k );
   }
 for( std::size_t n : { 10000 , 100000 } )
  for( int p = 0 ; p < 6 ; ++p ) {
   std::vector< int > A( n );
   for( std::size_t i = 0 ; i < n ; ++i )
    A[ i ] = p == 0   ? int( g() )
	     : p == 1 ? int( i )
	     : p == 2 ? int( n - i )
	     : p == 3 ? 5
	     : p == 4 ? int( g() % 3 )
		      : int( std::min( i , n - 1 - i ) );
   for( std::size_t k : { std::size_t( 0 ) , n / 10 , n / 2 , n - 1 } )
    check( A , k );
   }
 {
  std::vector< double > D( 5000 );
  for( auto & d : D )
   d = double( g() % 100000 ) / 7;
  auto E = D;
  std::sort( E.begin() , E.end() );
  CHECK( nthElement( D , 1234 ) == E[ 1234 ] );
  std::vector< std::string > S;
  for( int i = 0 ; i < 3000 ; ++i )
   S.push_back( std::to_string( g() ) );
  auto T = S;
  std::sort( T.begin() , T.end() , std::greater<>() );
  CHECK( nthElement( S , 100 , std::greater<>() ) == T[ 100 ] );
  }
 {  // the pivot always the largest
  std::size_t calls = 0;
  std::vector< int > A( 3000 );
  for( int i = 0 ; i < 3000 ; ++i )
   A[ i ] = i;
  auto rigged = [ & ]( int a , int b ) {
   ++calls;
   return( a < b );
   };
  nthElement( A.begin() , A.begin() , A.end() , rigged );
  CHECK( A[ 0 ] == 0 );
  }
 std::vector< int > Z;
 nthElement( Z.begin() , Z.begin() , Z.end() );  // an empty range
 CHECK_THROWS( nthElement( Z , 0 ) , contract_violation );
 }

// the selection against the adversary of McIlroy, which fixes the order of
// the items while they are compared: the budget of 4 n items keeps the
// comparisons linear, below 16 n for n = 2^12 to 2^18 and the ranks n / 2
// and n / 10, where a budget of rounds let them grow with log n (38 n at
// 2^16); the item put at its place is the right one for the values given;
// the same with 2, 10 and 100 copies of each value given, where a round of
// the median of the medians may find many items equal to its pivot
ADS_TEST( "nth-element-adversary" )
{
 for( std::size_t n : { std::size_t( 1 ) << 12 , std::size_t( 1 ) << 16 ,
			std::size_t( 1 ) << 18 } )
  for( std::size_t k : { n / 2 , n / 10 } ) {
   QuicksortAdversary a( n );
   std::vector< std::size_t > A = a.items();
   const auto nth = A.begin() + std::ptrdiff_t( k );
   nthElement( A.begin() , nth , A.end() , a.less() );
   CHECK( a.comparisons() <= 16 * n );
   const auto v = a.input();
   CHECK( v[ *nth ] == k );
   }
 constexpr std::size_t gas = std::size_t( -1 );
 for( std::size_t r : { 2 , 10 , 100 } )
  for( std::size_t n : { std::size_t( 1 ) << 12 , std::size_t( 1 ) << 16 ,
			 std::size_t( 1 ) << 18 } )
   for( std::size_t k : { n / 2 , n / 10 } ) {
    std::vector< std::size_t > v( n , gas );  // the values, gas the largest
    std::size_t solid = 0 , candidate = 0 , calls = 0;
    auto less = [ & ]( std::size_t x , std::size_t y ) {
     ++calls;
     if( ( v[ x ] == gas ) && ( v[ y ] == gas ) )
      v[ x == candidate ? x : y ] = solid++ / r;  // r copies of a value
     if( v[ x ] == gas )
      candidate = x;
     else if( v[ y ] == gas )
      candidate = y;
     return( v[ x ] < v[ y ] );
     };
    std::vector< std::size_t > A( n );
    for( std::size_t i = 0 ; i < n ; ++i )
     A[ i ] = i;
    const auto nth = A.begin() + std::ptrdiff_t( k );
    nthElement( A.begin() , nth , A.end() , less );
    CHECK( calls <= 16 * n );
    std::size_t below = 0 , upto = 0;  // the rank of the value put
    for( std::size_t x = 0 ; x < n ; ++x ) {
     below += v[ x ] < v[ *nth ];
     upto += v[ x ] <= v[ *nth ];
     }
    CHECK( ( below <= k ) && ( k < upto ) );
    }
 }

// the range minima against a scan: the empty array, one item, sizes around
// the blocks of 64 (63, 64, 65, 128, 129), all the ranges of the small
// arrays, random ranges of 10^5 items, equal items (the leftmost one),
// increasing and decreasing arrays, another order, and a range out of it
ADS_TEST( "word-range-minimum" )
{
 std::mt19937 g( 34 );
 auto scan = []( const std::vector< int > & A , std::size_t i , std::size_t j ,
		 auto less ) {
  std::size_t r = i;
  for( std::size_t t = i + 1 ; t <= j ; ++t )
   if( less( A[ t ] , A[ r ] ) )
    r = t;
  return( r );
  };
 for( std::size_t n : { 1 , 2 , 63 , 64 , 65 , 128 , 129 , 200 } )
  for( int p = 0 ; p < 4 ; ++p ) {
   std::vector< int > A( n );
   for( std::size_t i = 0 ; i < n ; ++i )
    A[ i ] = p == 0   ? int( g() % 50 )
	     : p == 1 ? int( i )
	     : p == 2 ? -int( i )
		      : 3;
   const WordRangeMinimum< int > R( A );
   const WordRangeMinimum< int , std::greater< int > > M(
     A , std::greater< int >() );
   for( std::size_t i = 0 ; i < n ; ++i )
    for( std::size_t j = i ; j < n ; ++j ) {
     CHECK( R.query( i , j ) == scan( A , i , j , std::less< int >() ) );
     CHECK( M.query( i , j ) == scan( A , i , j , std::greater< int >() ) );
     }
   }
 std::vector< int > A( 100000 );
 for( auto & a : A )
  a = int( g() % 1000 );
 const WordRangeMinimum< int > R( A );
 CHECK( ( R.size() == A.size() ) && ( R[ 5 ] == A[ 5 ] ) );
 for( int t = 0 ; t < 2000 ; ++t ) {
  std::size_t i = g() % A.size() , j = g() % A.size();
  if( i > j )
   std::swap( i , j );
  CHECK( R.query( i , j ) == scan( A , i , j , std::less< int >() ) );
  }
 const WordRangeMinimum< int > E( std::vector< int >{} );
 CHECK( E.size() == 0 );
 CHECK_THROWS( ( void )R.query( 5 , 4 ) , contract_violation );
 CHECK_THROWS( ( void )R.query( 0 , A.size() ) , contract_violation );
 }

// the range minima on the other types against a scan: words of 64 bits near
// 2^64 (unsigned) and near -2^63 (signed), doubles of both signs with the
// infinities and the zeros of both signs (equal, the leftmost one), all the
// ranges of arrays of 64 and of 1, 63, 65 and 130 items, and random ranges
// of 10^4 items
template< class T >
void wordRangeMinimumOf( std::mt19937_64 & g , const std::vector< T > & V )
{
 for( std::size_t n : { 1 , 63 , 64 , 65 , 130 } ) {
  std::vector< T > A( n );
  for( auto & a : A )
   a = V[ g() % V.size() ];
  const WordRangeMinimum< T > R( A );
  bool ok = true;
  for( std::size_t i = 0 ; i < n ; ++i ) {
   std::size_t r = i;
   for( std::size_t j = i ; j < n ; ++j ) {
    if( A[ j ] < A[ r ] )
     r = j;
    ok = ok && ( R.query( i , j ) == r );
    }
   }
  CHECK( ok );
  }
 std::vector< T > A( 10000 );
 for( auto & a : A )
  a = V[ g() % V.size() ];
 const WordRangeMinimum< T > R( A );
 for( int t = 0 ; t < 1000 ; ++t ) {
  std::size_t i = g() % A.size() , j = g() % A.size();
  if( i > j )
   std::swap( i , j );
  CHECK( R.query( i , j ) ==
	 std::size_t( std::min_element( A.begin() + std::ptrdiff_t( i ) ,
					A.begin() + std::ptrdiff_t( j ) + 1 ) -
		      A.begin() ) );
  }
 }

ADS_TEST( "word-range-minimum-types" )
{
 std::mt19937_64 g( 36 );
 const std::uint64_t M = ~std::uint64_t( 0 );
 wordRangeMinimumOf< std::uint64_t >(
   g , { 0 , 1 , M , M - 1 , M - 2 , M >> 1 , ( M >> 1 ) + 1 } );
 const std::int64_t L = std::numeric_limits< std::int64_t >::min();
 wordRangeMinimumOf< std::int64_t >(
   g ,
   { L , L + 1 , -1 , 0 , 1 , std::numeric_limits< std::int64_t >::max() } );
 const double inf = std::numeric_limits< double >::infinity();
 wordRangeMinimumOf< double >(
   g , { -inf , -1e300 , -0.5 , -0.0 , 0.0 , 1e-300 , 2.5 , inf } );
 }

// detail::countLess() and detail::greaterBits() against a scan, on N of 1,
// 7, 8, 16, 33, 63 and 64 items of 8, 32 and 64 bits, signed and unsigned,
// with their extremes, and of floats and doubles with the infinities and a
// NaN (which counts as in the scan: not smaller and not larger), for every
// x among the values the items are drawn from
template< std::size_t N , class T >
void countLessOf( std::mt19937_64 & g , const std::vector< T > & V )
{
 for( int t = 0 ; t < 20 ; ++t ) {
  T a[ N ];
  for( auto & x : a )
   x = V[ g() % V.size() ];
  for( const T & x : V ) {
   std::size_t less = 0 , notMore = 0;
   std::uint64_t more = 0;
   for( std::size_t i = 0 ; i < N ; ++i ) {
    less += a[ i ] < x;
    notMore += ! ( x < a[ i ] );
    more |= std::uint64_t( x < a[ i ] ) << i;
    }
   CHECK( detail::countLess< N >( a , x ) == less );
   CHECK( ( detail::countLess< N , true >( a , x ) ) == notMore );
   CHECK( detail::greaterBits< N >( a , x ) == more );
   }
  }
 }

template< class T >
void countLessAll( std::mt19937_64 & g , const std::vector< T > & V )
{
 countLessOf< 1 >( g , V );
 countLessOf< 7 >( g , V );
 countLessOf< 8 >( g , V );
 countLessOf< 16 >( g , V );
 countLessOf< 33 >( g , V );
 countLessOf< 63 >( g , V );
 countLessOf< 64 >( g , V );
 }

ADS_TEST( "count-less" )
{
 std::mt19937_64 g( 37 );
 countLessAll< std::uint8_t >( g , { 0 , 1 , 127 , 128 , 254 , 255 } );
 countLessAll< std::int8_t >( g , { -128 , -127 , -1 , 0 , 1 , 127 } );
 countLessAll< std::uint32_t >(
   g , { 0 , 1 , 0x7fffffff , 0x80000000 , 0xfffffffe , 0xffffffff } );
 countLessAll< std::int32_t >(
   g , { std::numeric_limits< std::int32_t >::min() , -1 , 0 , 1 ,
	std::numeric_limits< std::int32_t >::max() } );
 const std::uint64_t M = ~std::uint64_t( 0 );
 countLessAll< std::uint64_t >( g , { 0 , 1 , M >> 1 , ( M >> 1 ) + 1 , M } );
 countLessAll< std::int64_t >(
   g , { std::numeric_limits< std::int64_t >::min() , -1 , 0 , 1 ,
	std::numeric_limits< std::int64_t >::max() } );
 const float fi = std::numeric_limits< float >::infinity();
 countLessAll< float >( g , { -fi , -1.5f , -0.0f , 0.0f , 3.0f , fi ,
			     std::numeric_limits< float >::quiet_NaN() } );
 const double di = std::numeric_limits< double >::infinity();
 countLessAll< double >( g , { -di , -1e300 , 0.0 , 1e-300 , di ,
			      std::numeric_limits< double >::quiet_NaN() } );
 }

// the intersection against std::set_intersection, with nothing written
// past the room of its contract: empty lists, one item,
// equal and disjoint lists, lengths around the blocks of 8 (7, 8, 9, 16,
// 17), every ratio of lengths from 1 to 1000 (the merge by blocks and the
// galloping), common items at the ends, the largest and the smallest
// values (signed and unsigned), 64-bit integers and doubles (the merge
// with no branch), the vector form, and lists not sorted
ADS_TEST( "vector-intersection" )
{
 std::mt19937 g( 35 );
 auto check = [ & ]< class T >( const std::vector< T > & A ,
				const std::vector< T > & B ) {
  std::vector< T > C;
  std::set_intersection( A.begin() , A.end() , B.begin() , B.end() ,
			 std::back_inserter( C ) );
  // the room of the contract, min( n , m ) + 8, and 8 more that no
  // store of a whole vector may reach
  const std::size_t room = std::min( A.size() , B.size() ) + 8;
  std::vector< T > out( room + 8 , T( 77 ) );
  const std::size_t k =
    intersect( A.data() , A.size() , B.data() , B.size() , out.data() );
  CHECK( std::all_of( out.begin() + std::ptrdiff_t( room ) , out.end() ,
		      []( const T & x ) { return( x == T( 77 ) ); } ) );
  out.resize( k );
  CHECK( out == C );
  CHECK( intersect( B , A ) == C );
  };
 auto list = [ & ]< class T >( std::size_t n , std::uint64_t u , T ) {
  std::set< T > S;
  while( S.size() < n )
   S.insert( T( g() % u ) );
  return( std::vector< T >( S.begin() , S.end() ) );
  };
 check( std::vector< std::uint32_t >() , std::vector< std::uint32_t >() );
 check( std::vector< std::uint32_t >( { 5 } ) ,
	std::vector< std::uint32_t >() );
 check( std::vector< std::uint32_t >( { 5 } ) ,
	std::vector< std::uint32_t >( { 5 } ) );
 for( std::size_t n : { 1 , 7 , 8 , 9 , 16 , 17 , 100 , 1000 } )
  for( std::size_t m : { 1 , 7 , 8 , 9 , 16 , 17 , 100 , 1000 } ) {
   check( list( n , 3 * ( n + m ) , std::uint32_t() ) ,
	  list( m , 3 * ( n + m ) , std::uint32_t() ) );
   check( list( n , 3 * ( n + m ) , std::int32_t() ) ,
	  list( m , 3 * ( n + m ) , std::int32_t() ) );
   }
 for( std::size_t r : { 1 , 2 , 31 , 32 , 33 , 100 , 1000 } ) {
  const auto A = list( 20000 , 60000 , std::uint32_t() );
  const auto B = list( 20000 / r , 60000 , std::uint32_t() );
  check( A , B );
  }
 {
  std::vector< std::uint32_t > A( 5000 );
  std::iota( A.begin() , A.end() , 0u );
  check( A , A );  // equal
  std::vector< std::uint32_t > B( 5000 );
  std::iota( B.begin() , B.end() , 5000u );
  check( A , B );     // disjoint
  B.front() = 4999;  // one in common, at the ends
  check( A , B );
  const std::vector< std::uint32_t > E = { 0 , 1 , 2 ,          3 ,         4 ,
					   5 , 6 , 0xFFFFFFFE , 0xFFFFFFFF };
  check( E , std::vector< std::uint32_t >( { 0 , 0xFFFFFFFF } ) );
  const std::vector< std::int32_t > S = { INT32_MIN , -5 , -1 , 0 ,        3 ,
					  9 ,         11 , 12 , INT32_MAX };
  check( S ,
	 std::vector< std::int32_t >( { INT32_MIN , -1 , 12 , INT32_MAX } ) );
  }
 check( list( 3000 , 9000 , std::uint64_t() ) ,
	list( 2000 , 9000 , std::uint64_t() ) );
 check( std::vector< double >( { -1.5 , 0 , 2 , 7.25 } ) ,
	std::vector< double >( { -2 , 0 , 7.25 , 9 } ) );
 std::vector< int > U = { 3 , 1 } , V = { 1 , 3 };
 CHECK_THROWS( intersect( U , V ) , contract_violation );
 }

// the contracts of merge() leave the forest as the algorithm of Rem makes
// it: after each of random merges, also of elements in the same set, the
// parents are those of the splicing alone, run on a vector beside it, with
// no halving of a path by the check of the postcondition
ADS_TEST( "rem-union-find-contracts" )
{
 const std::uint32_t n = 300;
 RemUnionFind U( n );
 std::vector< std::uint32_t > p( n );
 std::iota( p.begin() , p.end() , 0u );
 auto merge = [ & ]( std::uint32_t a , std::uint32_t b ) {  // Rem's
  while( p[ a ] != p[ b ] ) {
   if( p[ a ] > p[ b ] )
    std::swap( a , b );
   if( a == p[ a ] ) {
    p[ a ] = p[ b ];
    return;
    }
   const std::uint32_t z = p[ a ];
   p[ a ] = p[ b ];
   a = z;
   }
  };
 std::mt19937 g( 47 );
 bool same = true;
 for( int t = 0 ; t < 2000 ; ++t ) {
  const std::uint32_t x = g() % n , y = g() % n;
  U.merge( x , y );
  merge( x , y );
  for( std::uint32_t v = 0 ; v < n ; ++v )
   same = same && ( U.parent( v ) == p[ v ] );
  }
 CHECK( same );
 }

// the union of disjoint sets against MFSet on random merges and queries,
// on 1, 2 and 3000 elements, merges of an element with itself, of
// elements already together, chains in increasing and decreasing order,
// the count of the sets, and an element out of the range
ADS_TEST( "rem-union-find" )
{
 std::mt19937 g( 36 );
 for( std::size_t n : { 1 , 2 , 3000 } ) {
  RemUnionFind U( n );
  MFSet M{ int( n ) };
  CHECK( ( U.n() == n ) && ( U.count() == n ) );
  for( int t = 0 ; t < 6000 ; ++t ) {
   const auto x = std::uint32_t( g() % n ) , y = std::uint32_t( g() % n );
   if( g() % 2 )
    CHECK( U.merge( x , y ) == M.merge( int( x ) , int( y ) ) );
   else
    CHECK( U.same( x , y ) == M.same( int( x ) , int( y ) ) );
   CHECK( U.count() == std::size_t( M.count() ) );
   const std::uint32_t r = U.find( x );
   CHECK( U.parent( r ) == r );
   }
  }
 for( int dir = 0 ; dir < 2 ; ++dir ) {  // chains
  const std::uint32_t n = 5000;
  RemUnionFind U( n );
  for( std::uint32_t i = 0 ; i + 1 < n ; ++i ) {
   const std::uint32_t a = dir ? n - 1 - i : i;
   const std::uint32_t b = dir ? a - 1 : a + 1;
   CHECK( U.merge( a , b ) );
   CHECK( ! U.merge( b , a ) );
   }
  CHECK( ( U.count() == 1 ) && U.same( 0 , n - 1 ) );
  CHECK( U.find( 0 ) == U.find( n - 1 ) );
  }
 RemUnionFind U( 4 );
 CHECK( ! U.merge( 2 , 2 ) && ( U.count() == 4 ) );
 RemUnionFind Z( 0 );
 CHECK( Z.count() == 0 );
 CHECK_THROWS( U.find( 4 ) , contract_violation );
 CHECK_THROWS( U.merge( 0 , 4 ) , contract_violation );
 // grow() and add() append roots, which keep p[ x ] >= x (U307)
 CHECK( U.merge( 0 , 3 ) && ( U.grow( 3 ) == 4 ) && ( U.add() == 7 ) );
 CHECK( ( U.n() == 8 ) && ( U.count() == 7 ) && ( U.grow( 0 ) == 8 ) );
 CHECK( U.merge( 7 , 0 ) && U.merge( 4 , 6 ) && U.same( 3 , 7 ) );
 CHECK( ( U.count() == 5 ) && ! U.same( 4 , 5 ) );
 for( std::uint32_t x = 0 ; x < 8 ; ++x )
  CHECK( U.parent( x ) >= x );
 CHECK( Z.add() == 0 && Z.count() == 1 );
 }

// the boolean vector on words against std::set: the dimensions around the
// words of 64 bits (0, 1, 63, 64, 65, 128, 129), the four operations on
// sets of different dimensions, min(), max(), forEach() and the iterators
// on the empty set, on the first and on the last item
ADS_TEST( "bool-set-words" )
{
 std::mt19937 g( 37 );
 auto items = []( const BoolSet & S ) {
  std::vector< long > V;
  S.forEach( [ & ]( long x ) { V.push_back( x ); } );
  CHECK( std::vector< long >( S.begin() , S.end() ) == V );
  return( V );
  };
 for( long N : { 0 , 1 , 63 , 64 , 65 , 128 , 129 } )
  for( long M : { 0 , 1 , 63 , 64 , 65 , 128 , 129 } ) {
   BoolSet A( N ) , B( M );
   std::set< long > a , b;
   for( long t = 0 ; t < N / 2 ; ++t ) {
    const long x = long( g() % std::uint32_t( N ) );
    A.insert( x );
    a.insert( x );
    }
   for( long t = 0 ; t < M / 2 ; ++t ) {
    const long x = long( g() % std::uint32_t( M ) );
    B.insert( x );
    b.insert( x );
    }
   if( N > 0 ) {  // the two ends
    A.insert( N - 1 );
    a.insert( N - 1 );
    }
   CHECK( items( A ) == std::vector< long >( a.begin() , a.end() ) );
   CHECK( A.size() == a.size() );
   CHECK( A.min() ==
	  ( a.empty() ? std::nullopt : std::optional< long >( *a.begin() ) ) );
   CHECK( A.max() == ( a.empty() ? std::nullopt
				 : std::optional< long >( *a.rbegin() ) ) );
   std::vector< long > u , i , d , x;
   std::set_union( a.begin() , a.end() , b.begin() , b.end() ,
		   std::back_inserter( u ) );
   std::set_intersection( a.begin() , a.end() , b.begin() , b.end() ,
			  std::back_inserter( i ) );
   std::set_difference( a.begin() , a.end() , b.begin() , b.end() ,
			std::back_inserter( d ) );
   std::set_symmetric_difference( a.begin() , a.end() , b.begin() , b.end() ,
				  std::back_inserter( x ) );
   const BoolSet U = setUnion( A , B ) , I = setIntersection( A , B ) ,
		 D = setDifference( A , B ) ,
		 X = setSymmetricDifference( A , B );
   CHECK( ( items( U ) == u ) && ( U.size() == u.size() ) );
   CHECK( ( items( I ) == i ) && ( I.size() == i.size() ) );
   CHECK( ( items( D ) == d ) && ( D.size() == d.size() ) );
   CHECK( ( items( X ) == x ) && ( X.size() == x.size() ) );
   CHECK( ( U.dim() == std::max( N , M ) ) && ( I.dim() == std::min( N ,
								     M ) ) &&
	  ( D.dim() == N ) );
   CHECK( ( A.intersects( B ) == ! i.empty() ) &&
	  ( B.intersects( A ) == ! i.empty() ) );
   CHECK( ( A.intersectionSize( B ) == i.size() ) &&
	  ( B.intersectionSize( A ) == i.size() ) );
   }
 }

// FixedBoolSet of 1, 2 and 3 words against std::set: the items, the size,
// min() and max(), the operators in place and by value, intersects() and
// intersectionSize(), the value copied and compared, and a set of a
// dimension of its own
ADS_TEST( "bool-set-fixed" )
{
 std::mt19937 g( 41 );
 auto run = [ & ]< std::size_t W >(
	      std::integral_constant< std::size_t , W > ) {
  using F = FixedBoolSet< W >;
  static_assert( std::is_trivially_copyable_v< F > &&
		 ( sizeof( F ) == 8 * W ) && ( F::dim() == long( 64 * W ) ) );
  auto items = []( const F & S ) {
   std::vector< long > V;
   S.forEach( [ & ]( long x ) { V.push_back( x ); } );
   return( V );
   };
  for( int r = 0 ; r < 200 ; ++r ) {
   F A , B;
   std::set< long > a , b;
   const long n = long( g() % ( 64 * W ) );
   for( long t = 0 ; t < n ; ++t ) {
    const long x = long( g() % ( 64 * W ) ) , y = long( g() % ( 64 * W ) );
    A.insert( x );
    a.insert( x );
    B.insert( y );
    b.insert( y );
    }
   if( r % 7 == 0 ) {  // a removal, and one out of the dimension
    A.remove( 5 );
    a.erase( 5 );
    A.remove( -1 );
    A.remove( F::dim() );
    }
   CHECK( items( A ) == std::vector< long >( a.begin() , a.end() ) );
   CHECK( ( A.size() == a.size() ) && ( A.empty() == a.empty() ) );
   CHECK( A.min() ==
	  ( a.empty() ? std::nullopt : std::optional< long >( *a.begin() ) ) );
   CHECK( A.max() == ( a.empty() ? std::nullopt
				 : std::optional< long >( *a.rbegin() ) ) );
   CHECK( ! A.contains( -1 ) && ! A.contains( F::dim() ) );
   std::vector< long > u , i , d , x;
   std::set_union( a.begin() , a.end() , b.begin() , b.end() ,
		   std::back_inserter( u ) );
   std::set_intersection( a.begin() , a.end() , b.begin() , b.end() ,
			  std::back_inserter( i ) );
   std::set_difference( a.begin() , a.end() , b.begin() , b.end() ,
			std::back_inserter( d ) );
   std::set_symmetric_difference( a.begin() , a.end() , b.begin() , b.end() ,
				  std::back_inserter( x ) );
   CHECK( items( A | B ) == u );
   CHECK( items( A & B ) == i );
   CHECK( items( A - B ) == d );
   CHECK( items( A ^ B ) == x );
   F C = A;  // a copy, then in place
   C &= B;
   CHECK( ( C == ( A & B ) ) && ( C.size() == i.size() ) );
   C |= A;
   CHECK( C == A );
   C -= A;
   CHECK( C.empty() && ( C == F() ) );
   C ^= B;
   CHECK( C == B );
   CHECK( ( A.intersects( B ) == ! i.empty() ) &&
	  ( A.intersectionSize( B ) == i.size() ) );
   A.clear();
   CHECK( A.empty() && ! A.intersects( B ) &&
	  ( A.intersectionSize( B ) == 0 ) );
   }
  F E;
  CHECK_THROWS( E.insert( F::dim() ) , contract_violation );
  CHECK_THROWS( E.insert( -1 ) , contract_violation );
  };
 run( std::integral_constant< std::size_t , 1 >() );
 run( std::integral_constant< std::size_t , 2 >() );
 run( std::integral_constant< std::size_t , 3 >() );
 }

// a map from strings to integers T against std::map on random
// insertions, removals and searches: keys on 2 letters (long shared paths,
// keys that are prefixes of others), keys of 0 to 40 bytes on all the 256
// values (null bytes, the four layouts of the nodes growing and
// shrinking), prefixes longer than the bytes kept in a node, the empty
// key, the visits in order by the iterators, forEach() and forPrefix(),
// copies and moves, and all the keys removed
template< class T >
void stringMap( void )
{
 std::mt19937 g( 38 );
 auto key = [ & ]( int sigma , int maxlen , const std::string & base ) {
  std::string k = base;
  for( int i = int( g() % std::uint32_t( maxlen + 1 ) ) ; i > 0 ; --i )
   k += char( sigma == 256 ? int( g() % 256 ) : 'a' + int( g() % 2 ) );
  return( k );
  };
 auto pairs = []( const auto & t ) {
  std::vector< std::pair< std::string , int > > P;
  for( const auto & [ k , v ] : t )
   P.emplace_back( std::string( k ) , v );
  return( P );
  };
 for( int round = 0 ; round < 4 ; ++round ) {
  const int sigma = round % 2 ? 256 : 2;
  const std::string base = round >= 2 ? std::string( 20 , 'x' ) : "";
  T t;
  std::map< std::string , int > ref;
  for( int op = 0 ; op < 6000 ; ++op ) {
   const std::string k = key( sigma , sigma == 2 ? 12 : 3 , base );
   const int o = int( g() % 10 );
   if( o < 5 ) {
    CHECK( t.insert( k , op ) == ( ref.find( k ) == ref.end() ) );
    ref[ k ] = op;
    }
   else if( o < 8 )
    CHECK( t.remove( k ) == ( ref.erase( k ) == 1 ) );
   else {
    const auto v = t.lookup( k );
    const auto it = ref.find( k );
    CHECK( v.has_value() == ( it != ref.end() ) );
    if( v )
     CHECK( *v == it->second );
    }
   CHECK( t.size() == ref.size() );
   }
  std::vector< std::pair< std::string , int > > R( ref.begin() , ref.end() );
  CHECK( pairs( t ) == R );
  std::vector< std::pair< std::string , int > > F;
  t.forEach( [ & ]( std::string_view k , int v ) {
   F.emplace_back( std::string( k ) , v );
   } );
  CHECK( F == R );
  for( int q = 0 ; q < 200 ; ++q ) {  // the prefixes
   const std::string p = key( sigma , sigma == 2 ? 6 : 2 , base );
   std::vector< std::string > E;
   for( auto it = ref.lower_bound( p ) ;
	( it != ref.end() ) && ( it->first.compare( 0 , p.size() , p ) == 0 ) ;
	++it )
    E.push_back( it->first );
   CHECK( t.keysWithPrefix( p ) == E );
   }
  CHECK( t.keysWithPrefix( "" ).size() == ref.size() );
  auto c = t;  // a copy is independent
  CHECK( pairs( c ) == R );
  if( ! ref.empty() ) {
   c.remove( ref.begin()->first );
   CHECK( t.contains( ref.begin()->first ) );
   }
  auto m = std::move( c );
  CHECK( c.empty() );
  for( const auto & [ k , v ] : ref )  // all out
   CHECK( t.remove( k ) );
  CHECK( t.empty() && ( t.begin() == t.end() ) );
  }
 T t;
 CHECK( ! t.lookup( "" ) && ! t.remove( "a" ) && ( t.begin() == t.end() ) );
 CHECK( t.insert( "" , 1 ) && t.insert( std::string( "a\0b" , 3 ) , 2 ) );
 CHECK( t.insert( "a" , 3 ) && ! t.insert( "" , 4 ) );
 CHECK( ( *t.lookup( "" ) == 4 ) && ! t.contains( std::string( "a\0" , 2 ) ) );
 CHECK( ( *t.begin() ).first == "" );
 *t.find( "a" ) = 5;
 CHECK( *t.lookup( "a" ) == 5 );
 for( int b = 0 ; b < 256 ; ++b )  // a node of 256 children
  t.insert( std::string( 1 , char( b ) ) + "tail" , b );
 for( int b = 0 ; b < 256 ; b += 2 )
  CHECK( t.remove( std::string( 1 , char( b ) ) + "tail" ) );
 for( int b = 1 ; b < 256 ; b += 2 )
  CHECK( *t.lookup( std::string( 1 , char( b ) ) + "tail" ) == b );
 for( int b = 1 ; b < 256 ; b += 2 ) {  // down to 4 children, and 1
  CHECK( t.remove( std::string( 1 , char( b ) ) + "tail" ) );
  for( int c = b + 2 ; c < 256 ; c += 2 )
   CHECK( *t.lookup( std::string( 1 , char( c ) ) + "tail" ) == c );
  }
 CHECK( ( t.size() == 3 ) && ( *t.lookup( "a" ) == 5 ) );
 }

// the adaptive radix tree [see stringMap()], and values with a destructor
// of their own (strings), replaced, removed and left in the tree
ADS_TEST( "adaptive-radix-tree" )
{
 stringMap< AdaptiveRadixTree< int > >();
 AdaptiveRadixTree< std::string > t;
 for( int i = 0 ; i < 3000 ; ++i )
  t.insert( "k" + std::to_string( i % 1000 ) ,
	    std::string( 30 , char( 'a' + i % 26 ) ) );
 CHECK( t.size() == 1000 );
 for( int i = 0 ; i < 1000 ; i += 2 )
  CHECK( t.remove( "k" + std::to_string( i ) ) );
 CHECK( ( t.size() == 500 ) && ( t.lookup( "k1" )->size() == 30 ) );
 auto c = t;
 CHECK( c.size() == 500 );
 }

// the PGM-index against std::lower_bound: the empty array, one item, two,
// random keys of 64 bits (the extremes included), consecutive keys (one
// segment), keys in clusters, many repeated keys (the gallop past the
// window), signed keys, doubles with the infinities, the errors 1 and 1
// (a segment every few keys, many levels), and an unsorted array
ADS_TEST( "pgm-index" )
{
 std::mt19937_64 g( 39 );
 auto check = [ & ]< class I >( const std::vector< typename I::Item > & A ,
				const std::vector< typename I::Item > & Q ) {
  const I P( A );
  CHECK( P.size() == A.size() );
  for( const auto & q : Q ) {
   const auto r =
     std::size_t( std::lower_bound( A.begin() , A.end() , q ) - A.begin() );
   CHECK( P.lowerBound( q ) == r );
   CHECK( P.contains( q ) == ( ( r < A.size() ) && ! ( q < A[ r ] ) ) );
   }
  return( P.segments() );
  };
 using U = std::uint64_t;
 check.operator()< PGMIndex< U > >( {} , { 0 , 5 } );
 check.operator()< PGMIndex< U > >( { 7 } , { 0 , 7 , 8 } );
 check.operator()< PGMIndex< U > >( { 7 , 9 } , { 0 , 7 , 8 , 9 , 10 } );
 for( int t = 0 ; t < 3 ; ++t ) {
  std::vector< U > A( 50000 ) , Q;
  for( std::size_t i = 0 ; i < A.size() ; ++i )
   A[ i ] = t == 0   ? g()
	    : t == 1 ? 1000 + i
		     : ( i / 500 ) * 1000000 + g() % 1000;  // clusters
  A.push_back( 0 );
  A.push_back( ~U( 0 ) );
  std::sort( A.begin() , A.end() );
  for( int q = 0 ; q < 20000 ; ++q )
   Q.push_back( q % 2 ? A[ g() % A.size() ] + ( q % 4 == 1 ? 0 : 1 )
		      : g() % ( A[ A.size() - 2 ] + 2 ) );
  Q.push_back( 0 );
  Q.push_back( ~U( 0 ) );
  const std::size_t s = check.operator()< PGMIndex< U > >( A , Q );
  if( t == 1 )
   CHECK( s <= 3 );  // a line, and the extremes
  check.operator()< PGMIndex< U , 1 , 1 > >( A , Q );
  }
 {  // repeated keys
  std::vector< U > A;
  for( U k = 0 ; k < 50 ; ++k )
   A.insert( A.end() , std::size_t( 1 + g() % 3000 ) , 10 * k );
  std::vector< U > Q;
  for( U q = 0 ; q < 510 ; ++q )
   Q.push_back( q );
  check.operator()< PGMIndex< U , 4 , 2 > >( A , Q );
  check.operator()< PGMIndex< U > >( A , Q );
  }
 {  // signed and floating keys
  std::vector< std::int32_t > A( 20000 ) , Q;
  for( auto & a : A )
   a = std::int32_t( g() );
  std::sort( A.begin() , A.end() );
  for( int q = 0 ; q < 5000 ; ++q )
   Q.push_back( std::int32_t( g() ) );
  Q.push_back( INT32_MIN );
  Q.push_back( INT32_MAX );
  check.operator()< PGMIndex< std::int32_t , 8 , 2 > >( A , Q );
  const double inf = std::numeric_limits< double >::infinity();
  std::vector< double > D = {
   -inf , -3.5 , -0.0 , 0.0 , 1e-300 , 2.25 , 1e300 , inf
   };
  for( int i = 0 ; i < 3000 ; ++i )
   D.push_back( double( g() % 100000 ) / 7 - 5000 );
  std::sort( D.begin() , D.end() );
  check.operator()< PGMIndex< double , 2 , 1 > >(
    D , { -inf , -1e301 , -3.5 , 0.0 , 1.0 , 2.25 , 1e299 , inf , -0.5 } );
  }
 std::vector< U > W = { 3 , 1 , 2 };
 CHECK_THROWS( PGMIndex< U >( W ) , contract_violation );
 }

// the compressed PGM-index against std::lower_bound on the cases of the
// PGM-index: the empty array, one item, two, random keys of 64 bits with
// the extremes 0 and 2^64 - 1 (the last first key out of the universe of
// Elias-Fano), consecutive keys, clusters, many repeated keys, signed keys,
// doubles with the infinities, the errors 1, 8 and 64; one slope for the
// consecutive keys, at most as many slopes as segments, and fewer bytes
// than the PGM-index when the segments are many; an unsorted array
ADS_TEST( "pgm-compressed" )
{
 std::mt19937_64 g( 41 );
 auto check = [ & ]< class I >( const std::vector< typename I::Item > & A ,
				const std::vector< typename I::Item > & Q ) {
  const I P( A );
  CHECK( P.size() == A.size() );
  CHECK( P.empty() == A.empty() );
  CHECK( P.slopes() <= P.segments() + ( A.empty() ? 0 : 1 ) );
  for( std::size_t i = 0 ; i < A.size() ; i += 97 )
   CHECK( P[ i ] == A[ i ] );
  for( const auto & q : Q ) {
   const auto r =
     std::size_t( std::lower_bound( A.begin() , A.end() , q ) - A.begin() );
   CHECK( P.lowerBound( q ) == r );
   CHECK( P.contains( q ) == ( ( r < A.size() ) && ! ( q < A[ r ] ) ) );
   }
  return( P.slopes() );
  };
 using U = std::uint64_t;
 check.operator()< CompressedPGMIndex< U > >( {} , { 0 , 5 } );
 check.operator()< CompressedPGMIndex< U > >( { 7 } , { 0 , 7 , 8 } );
 check.operator()< CompressedPGMIndex< U > >( { 7 , 9 } ,
					      { 0 , 7 , 8 , 9 , 10 } );
 check.operator()< CompressedPGMIndex< U > >( { 0 , ~U( 0 ) } ,
					      { 0 , 1 , ~U( 0 ) - 1 ,
						~U( 0 ) } );
 for( int t = 0 ; t < 3 ; ++t ) {
  std::vector< U > A( 50000 ) , Q;
  for( std::size_t i = 0 ; i < A.size() ; ++i )
   A[ i ] = t == 0   ? g()
	    : t == 1 ? 1000 + i
		     : ( i / 500 ) * 1000000 + g() % 1000;  // clusters
  A.push_back( 0 );
  A.push_back( ~U( 0 ) );
  std::sort( A.begin() , A.end() );
  for( int q = 0 ; q < 20000 ; ++q )
   Q.push_back( q % 2 ? A[ g() % A.size() ] + ( q % 4 == 1 ? 0 : 1 )
		      : g() % ( A[ A.size() - 2 ] + 2 ) );
  Q.push_back( 0 );
  Q.push_back( ~U( 0 ) );
  Q.push_back( ~U( 0 ) - 1 );
  check.operator()< CompressedPGMIndex< U > >( A , Q );
  check.operator()< CompressedPGMIndex< U , 1 > >( A , Q );
  const std::size_t s = check.operator()< CompressedPGMIndex< U , 8 > >( A ,
									 Q );
  if( t == 1 )
   CHECK( s <= 3 );  // a line, and the extremes
  }
 {  // many segments: fewer bytes
  std::vector< U > A( 200000 );
  for( auto & a : A )
   a = g() >> ( 1 + g() % 40 );
  std::sort( A.begin() , A.end() );
  const CompressedPGMIndex< U , 8 > C( A );
  const PGMIndex< U , 8 , 4 > P( A );
  CHECK( C.segments() == P.segments() );
  CHECK( 3 * C.bytes() < 2 * P.bytes() );
  }
 {  // repeated keys
  std::vector< U > A;
  for( U k = 0 ; k < 50 ; ++k )
   A.insert( A.end() , std::size_t( 1 + g() % 3000 ) , 10 * k );
  std::vector< U > Q;
  for( U q = 0 ; q < 510 ; ++q )
   Q.push_back( q );
  check.operator()< CompressedPGMIndex< U , 4 > >( A , Q );
  check.operator()< CompressedPGMIndex< U > >( A , Q );
  }
 {  // signed and floating keys
  std::vector< std::int32_t > A( 20000 ) , Q;
  for( auto & a : A )
   a = std::int32_t( g() );
  std::sort( A.begin() , A.end() );
  for( int q = 0 ; q < 5000 ; ++q )
   Q.push_back( std::int32_t( g() ) );
  Q.push_back( INT32_MIN );
  Q.push_back( INT32_MAX );
  check.operator()< CompressedPGMIndex< std::int32_t , 8 > >( A , Q );
  const double inf = std::numeric_limits< double >::infinity();
  std::vector< double > D = {
   -inf , -3.5 , -0.0 , 0.0 , 1e-300 , 2.25 , 1e300 , inf
   };
  for( int i = 0 ; i < 3000 ; ++i )
   D.push_back( double( g() % 100000 ) / 7 - 5000 );
  std::sort( D.begin() , D.end() );
  check.operator()< CompressedPGMIndex< double , 2 > >(
    D , { -inf , -1e301 , -3.5 , 0.0 , 1.0 , 2.25 , 1e299 , inf , -0.5 } );
  }
 std::vector< U > W = { 3 , 1 , 2 };
 CHECK_THROWS( CompressedPGMIndex< U >( W ) , contract_violation );
 }

// the dynamic PGM-index against std::map: random insertions, overwrites,
// removals (of keys present and absent), finds and lower bounds on fewer
// keys than the buffer holds, on a few more (one level, the tombstones
// dropped there), on many more (merges of every level) and on keys
// spread over 64 bits with 0 and 2^64 - 1, with the ratios 2, 4 and 8, the
// errors 1, 4, 8 and 16, and the PGM-index on every level, on the large
// ones only and on none; forEach() on random ranges and on all the keys,
// the map built from sorted pairs, signed and floating keys, the empty
// map; unsorted pairs break the contracts
ADS_TEST( "pgm-dynamic" )
{
 std::mt19937_64 g( 43 );
 auto run = [ & ]< class D >( D & P , std::uint64_t mod , int ops ) {
  std::map< std::uint64_t , int > M;
  auto key = [ & ]( void ) {
   const std::uint64_t r = g();
   return( r % 50 == 0 ? ( r % 100 == 0 ? 0 : ~std::uint64_t( 0 ) )
	    : mod       ? r % mod
			: r );
   };
  for( int it = 0 ; it < ops ; ++it ) {
   const std::uint64_t k = key();
   const int op = int( g() % 10 );
   if( op < 5 ) {
    P.insert( k , it );
    M[ k ] = it;
    }
   else if( op < 7 ) {
    P.erase( k );
    M.erase( k );
    }
   else {
    const int * f = P.find( k );
    const auto m = M.find( k );
    CHECK( ( f == nullptr ) == ( m == M.end() ) );
    CHECK( ( f == nullptr ) || ( *f == m->second ) );
    CHECK( P.contains( k ) == ( m != M.end() ) );
    const auto lb = P.lowerBound( k );
    const auto ml = M.lower_bound( k );
    CHECK( lb.has_value() == ( ml != M.end() ) );
    CHECK( ! lb ||
	   ( ( lb->first == ml->first ) && ( lb->second == ml->second ) ) );
    }
   if( it % 997 == 0 ) {  // a range
    std::uint64_t a = key() , b = key();
    if( b < a )
     std::swap( a , b );
    std::vector< std::pair< std::uint64_t , int > > R , E;
    P.forEach( a , b ,
	       [ & ]( std::uint64_t x , int v ) { R.emplace_back( x , v ); } );
    for( auto i = M.lower_bound( a ) ; ( i != M.end() ) && ( i->first < b ) ;
	 ++i )
     E.emplace_back( *i );
    CHECK( R == E );
    }
   }
  std::vector< std::pair< std::uint64_t , int > > R;
  P.forEach( 0 , ~std::uint64_t( 0 ) ,
	     [ & ]( std::uint64_t x , int v ) { R.emplace_back( x , v ); } );
  const auto f = P.find( ~std::uint64_t( 0 ) );
  if( f )
   R.emplace_back( ~std::uint64_t( 0 ) , *f );
  const std::vector< std::pair< std::uint64_t , int > > E( M.begin() ,
							   M.end() );
  CHECK( R == E );
  CHECK( P.entries() >= M.size() );
  };
 {
  DynamicPGMIndex< std::uint64_t , int > P;
  CHECK( ! P.find( 5 ) && ! P.lowerBound( 0 ) && ( P.entries() == 0 ) );
  run( P , 60 , 5000 );  // all in the buffer
  CHECK( ( P.levels() == 0 ) && ( P.entries() <= 62 ) );
  }
 {
  DynamicPGMIndex< std::uint64_t , int > P;
  run( P , 300 , 20000 );  // one level, and the buffer
  CHECK( P.levels() >= 1 );
  }
 {
  DynamicPGMIndex< std::uint64_t , int , 1 , 2 > P;
  run( P , 5000 , 60000 );  // many merges
  CHECK( P.levels() >= 3 );
  }
 {
  DynamicPGMIndex< std::uint64_t , int , 16 , 8 > P;
  run( P , 0 , 60000 );  // 64 bits
  }
 {  // every level with an index
  DynamicPGMIndex< std::uint64_t , int , 4 , 4 , 1 > P;
  run( P , 20000 , 60000 );
  }
 {  // levels with and without
  DynamicPGMIndex< std::uint64_t , int , 8 , 2 , 1000 > P;
  run( P , 0 , 60000 );
  }
 {  // from sorted pairs
  std::vector< std::pair< std::int32_t , double > > S;
  for( std::int32_t i = -5000 ; i < 5000 ; ++i )
   S.emplace_back( 3 * i , i / 2.0 );
  DynamicPGMIndex< std::int32_t , double > P( S );
  CHECK( P.find( -15 ) && ( *P.find( -15 ) == -2.5 ) && ! P.find( -14 ) );
  P.erase( -15 );
  P.insert( -14 , 1.0 );
  CHECK( ! P.find( -15 ) && ( *P.find( -14 ) == 1.0 ) );
  CHECK( P.lowerBound( -16 )->first == -14 );
  CHECK( ! P.lowerBound( 15000 ) );
  CHECK_THROWS(
    ( DynamicPGMIndex< std::int32_t ,
		       double >( { { 2 , 0.0 } , { 1 , 0.0 } } ) ) ,
    contract_violation );
  }
 {  // floating keys
  DynamicPGMIndex< double , int > P;
  const double inf = std::numeric_limits< double >::infinity();
  for( int i = 0 ; i < 1000 ; ++i )
   P.insert( double( i ) / 3 , i );
  P.insert( -inf , -1 );
  P.insert( inf , -2 );
  CHECK( ( *P.find( -inf ) == -1 ) && ( *P.find( inf ) == -2 ) );
  CHECK( P.lowerBound( 1e300 )->second == -2 );
  CHECK( P.lowerBound( -1e300 )->first == 0.0 );
  }
 }

// the packed memory array and its compressed version against std::set: the
// empty set and the set of one key, random insertions, removals and
// searches with the least and the largest key of the type, the visits of
// ranges and the scans, on keys of 16, 32 and 64 bits, signed and floating
// keys for the array not compressed, sets built at and around the sizes
// where a leaf and the number of the leaves change, and the batches in
// order, in reverse order, at random and clustered, with keys twice and
// removals of absent keys, of fewer than 64 keys (a key at a time), of at
// least n / 8 (a new building) and in between (the three phases), each
// result against std::set and the order of the array checked
ADS_TEST( "packed-memory-array" )
{
 std::mt19937_64 g( 47 );
 auto same = [ & ]< class P , class K >( const P & p ,
					const std::set< K > & s ) {
  CHECK( p.wellFormed() && ( p.size() == s.size() ) &&
	 ( p.empty() == s.empty() ) );
  std::vector< K > v;
  p.forEach( [ & ]( const K & k ) { v.push_back( k ); } );
  CHECK( std::equal( v.begin() , v.end() , s.begin() , s.end() ) );
  };
 auto random = [ & ]< class P , class K >( P & p , std::set< K > & s , K mod ,
					  int ops ) {
  const K top = std::numeric_limits< K >::max();
  auto key = [ & ]( void ) {
   const std::uint64_t r = g();
   if( r % 61 == 0 )
    return( r % 122 == 0 ? std::numeric_limits< K >::lowest() : top );
   return( K( r % std::uint64_t( mod ) ) );
   };
  for( int it = 0 ; it < ops ; ++it ) {
   const K x = key();
   const int op = int( g() % 10 );
   if( op < 5 )
    CHECK( p.insert( x ) == s.insert( x ).second );
   else if( op < 8 )
    CHECK( p.erase( x ) == ( s.erase( x ) > 0 ) );
   else {
    CHECK( p.contains( x ) == ( s.count( x ) > 0 ) );
    const auto lb = p.lowerBound( x );
    const auto it2 = s.lower_bound( x );
    CHECK( lb.has_value() == ( it2 != s.end() ) );
    CHECK( ! lb || ( *lb == *it2 ) );
    }
   if( it % 1009 == 0 ) {  // a range and a scan of 5 keys
    K a = key() , b = key();
    if( b < a )
     std::swap( a , b );
    std::vector< K > R , E;
    p.forEach( a , b , [ & ]( const K & k ) { R.push_back( k ); } );
    for( auto i = s.lower_bound( a ) ; ( i != s.end() ) && ( *i < b ) ; ++i )
     E.push_back( *i );
    CHECK( R == E );
    R.clear();
    E.clear();
    p.scan( a , [ & ]( const K & k ) {
     R.push_back( k );
     return( R.size() < 5 );
     } );
    for( auto i = s.lower_bound( a ) ; ( i != s.end() ) && ( E.size() < 5 ) ;
	 ++i )
     E.push_back( *i );
    CHECK( R == E );
    }
   if( it % 9973 == 0 )
    same( p , s );
   }
  same( p , s );
  };
 auto batches = [ & ]< class P ,
   class K >( P & p , std::set< K > & s , K mod ) {
  for( std::size_t k :
       { std::size_t( 1 ) , std::size_t( 63 ) , std::size_t( 64 ) ,
	 std::size_t( 200 ) , std::size_t( 3000 ) , s.size() / 8 + 1 ,
	 std::size_t( 20000 ) } )
   for( int kind = 0 ; kind < 4 ; ++kind )
    for( const bool in : { true , false } ) {
     std::vector< K > B;
     const K c = K( g() % std::uint64_t( mod ) );  // the centre of a cluster
     for( std::size_t i = 0 ; i < k ; ++i )
      B.push_back( kind == 3 ? K( c + K( g() % 64 ) )
			     : K( g() % std::uint64_t( mod ) ) );
     if( kind == 1 )
      std::sort( B.begin() , B.end() );
     if( kind == 2 )
      std::sort( B.rbegin() , B.rend() );
     if( k > 1 )
      B.push_back( B[ k / 2 ] );  // a key twice
     std::size_t want = 0;
     for( const K & x : B )
      want += in ? ( s.insert( x ).second ? 1 : 0 ) : s.erase( x );
     CHECK( ( in ? p.insertBatch( B ) : p.eraseBatch( B ) ) == want );
     same( p , s );
     }
  };
 auto all = [ & ]< class P , class K >( K mod ) {
  {  // empty and one key
   P p;
   CHECK( p.wellFormed() && p.empty() && ( p.leaves() == 0 ) );
   CHECK( ! p.contains( K( 3 ) ) && ! p.lowerBound( K( 0 ) ) &&
	  ! p.erase( K( 3 ) ) );
   CHECK( p.eraseBatch( std::vector< K >( 100 , K( 1 ) ) ) == 0 );
   CHECK( p.insert( K( 5 ) ) && ! p.insert( K( 5 ) ) && ( p.size() == 1 ) );
   CHECK( p.contains( K( 5 ) ) && ! p.contains( K( 4 ) ) );
   CHECK( ( *p.lowerBound( K( 0 ) ) == K( 5 ) ) && ! p.lowerBound( K( 6 ) ) );
   CHECK( p.erase( K( 5 ) ) && p.empty() && p.wellFormed() );
   CHECK( p.insertBatch( std::vector< K >( 70 , K( 2 ) ) ) == 1 );
   p.clear();
   CHECK( p.empty() && p.wellFormed() && ( p.bytes() == sizeof( P ) ) );
   }
  {  // random operations, and batches
   P p;
   std::set< K > s;
   random( p , s , mod , test::scaled( 60000 , 6000 ) );
   batches( p , s , mod );
   random( p , s , mod , test::scaled( 20000 , 2000 ) );
   }
  {  // few keys, removed and inserted again many times
   P p;
   std::set< K > s;
   random( p , s , K( 40 ) , 4000 );
   }
  // around the sizes where a leaf, and the number of leaves, change
  for( std::size_t n : { 15 , 16 , 17 , 63 , 64 , 65 , 255 , 256 , 257 , 1023 ,
			 1024 ,
			 1025 , 4095 , 4096 , 4097 } ) {
   if( n > std::size_t( mod ) )
    continue;
   std::vector< K > S;
   std::set< K > s;
   for( std::size_t i = 0 ; i < n ; ++i ) {
    S.push_back( K( i * ( std::uint64_t( mod ) / n ) ) );
    s.insert( S.back() );
    }
   P p( S );
   same( p , s );
   CHECK( std::has_single_bit( p.leaves() ) &&
	  ( p.leaves() * p.leafUnits() >= 2 * n ) );
   for( std::size_t i = 0 ; i < n ; i += 2 )  // half out, in order
    CHECK( p.erase( S[ i ] ) && ( s.erase( S[ i ] ) == 1 ) );
   same( p , s );
   for( std::size_t i = n ; i-- > 0 ; )  // back, in reverse order
    CHECK( p.insert( S[ i ] ) == s.insert( S[ i ] ).second );
   same( p , s );
   CHECK( p.eraseBatch( S ) == n );
   CHECK( p.empty() && p.wellFormed() );
   }
  };
 all.template operator()< PackedMemoryArray< std::uint64_t > >(
   std::uint64_t( 1 ) << 40 );
 all.template operator()< PackedMemoryArray< std::uint32_t > >(
   std::uint32_t( 100000 ) );
 all.template operator()< PackedMemoryArray< std::int64_t > >(
   std::int64_t( 1 ) << 50 );
 all.template operator()< CompressedPackedMemoryArray< std::uint64_t > >(
   std::uint64_t( 1 ) << 40 );
 all.template operator()< CompressedPackedMemoryArray< std::uint64_t > >(
   std::numeric_limits< std::uint64_t >::max() );
 all.template operator()< CompressedPackedMemoryArray< std::uint32_t > >(
   std::uint32_t( 4000000000u ) );
 all.template operator()< CompressedPackedMemoryArray< std::uint16_t > >(
   std::uint16_t( 60000 ) );
 {  // floating keys, the two zeros one key
  PackedMemoryArray< double > p;
  for( int i = 0 ; i < 3000 ; ++i )
   CHECK( p.insert( i / 7.0 ) );
  CHECK( ! p.insert( -0.0 ) && p.contains( -0.0 ) );
  const double inf = std::numeric_limits< double >::infinity();
  CHECK( p.insert( inf ) && p.insert( -inf ) );
  CHECK( ( *p.lowerBound( 1e300 ) == inf ) &&
	 ( *p.lowerBound( -1e300 ) == 0.0 ) && p.wellFormed() );
  }
 {  // the compression of close keys
  CompressedPackedMemoryArray< std::uint64_t > c;
  PackedMemoryArray< std::uint64_t > u;
  std::vector< std::uint64_t > B;
  for( std::uint64_t i = 0 ; i < 100000 ; ++i )
   B.push_back( ( std::uint64_t( 1 ) << 50 ) + 3 * i );
  c.insertBatch( B );
  u.insertBatch( B );
  CHECK( ( c.size() == u.size() ) && ( 3 * c.bytes() < u.bytes() ) );
  }
 }

// the Roaring bitmap against std::set: the kernels of two arrays of every
// length up to 70 (the blocks of 8 and their tails) on few and many values,
// sets of few and of many items per chunk (the arrays and the bitmaps), the
// four operations on every pair of them (results that change kind both
// ways), insertions and removals that cross the 4096 items of an array, the
// items 0, 65535, 65536 and the largest one, the iterators and forEach(),
// rank(), select() and lowerBound(), copies, and items not sorted
ADS_TEST( "roaring-bitmap" )
{
 {  // the kernels of the arrays
  std::mt19937_64 h( 41 );
  auto list = [ & ]( std::size_t n , unsigned u ) {
   std::set< std::uint16_t > S;
   while( S.size() < n )
    S.insert( std::uint16_t( h() % u ) );
   return( std::vector< std::uint16_t >( S.begin() , S.end() ) );
   };
  for( std::size_t na = 0 ; na < 70 ; na += 1 + na / 8 )
   for( std::size_t nb = 0 ; nb < 70 ; nb += 1 + nb / 8 )
    for( unsigned u : { 80u , 400u , 65536u } ) {
     if( ( na > u ) || ( nb > u ) )
      continue;
     for( int rep = 0 ; rep < 3 ; ++rep ) {
      const auto A = list( na , u ) , B = list( nb , u );
      std::vector< std::uint16_t > E , O( na + nb + 8 );
      std::set_union( A.begin() , A.end() , B.begin() , B.end() ,
		      std::back_inserter( E ) );
      O.resize( detail::union16( A.data() , na , B.data() , nb , O.data() ) );
      CHECK( O == E );
      E.clear();
      O.assign( na + 8 , 0 );
      std::set_difference( A.begin() , A.end() , B.begin() , B.end() ,
			   std::back_inserter( E ) );
      O.resize( detail::difference16( A.data() , na , B.data() , nb ,
				      O.data() ) );
      CHECK( O == E );
      E.clear();
      O.assign( std::min( na , nb ) + 8 , 0 );
      std::set_intersection( A.begin() , A.end() , B.begin() , B.end() ,
			     std::back_inserter( E ) );
      O.resize( detail::intersect16( A.data() , na , B.data() , nb ,
				     O.data() ) );
      CHECK( O == E );
      }
     }
  }
 roaringchecks::checkRoaringBitmap<
   RoaringBitmap >();  // [see RoaringChecks.h]
 }

// the changes of the Roaring bitmap told to an observer [see RoaringChecks.h]
ADS_TEST( "roaring-bitmap-events" )
{
 roaringchecks::checkRoaringEvents< RoaringBitmap::Engine >();
 }

}  // end( namespace )

/*--------------------------------------------------------------------------*/
/*------------------------ THE ORDER OF THE KEYS ---------------------------*/
/*--------------------------------------------------------------------------*/

// the cross-structure oracle of the order: the same keys of a hostile
// alphabet (the bytes NUL, 0x7F, 0x80, 0xC3 and 0xFF among ASCII, many
// duplicates) into every ordered dictionary of strings, whose order and
// ranks must be those of std::ranges::sort, i.e., of std::string
ADS_TEST( "order-oracle-strings" )
{
 std::mt19937_64 g( 324 );
 const char sigma[] = { '\0' , 'a' , 'b' , '\x7F' , '\x80' , '\xC3' , '\xFF' };
 auto word = [ & ]( void ) {
  std::string w( std::size_t( g() % 5 ) , 'a' );
  for( char & c : w )
   c = sigma[ g() % std::size( sigma ) ];
  return( w );
  };
 for( int t = 0 ; t < 20 ; ++t ) {
  std::vector< std::string > S( 1 + g() % 300 );
  for( auto & w : S )
   w = word();
  std::ranges::sort( S );
  std::vector< std::string > D = S;
  D.erase( std::unique( D.begin() , D.end() ) , D.end() );
  // the tries iterate in the order of std::string, and list the keys
  // with a prefix in it
  Trie< int > T;
  RadixTree< int > R;
  for( const auto & w : S ) {
   T.insert( w , 1 );
   R.insert( w , 1 );
   }
  std::vector< std::string > KT , KR;
  for( const auto & [ k , v ] : T )
   KT.push_back( k );
  for( const auto & [ k , v ] : R )
   KR.push_back( k );
  CHECK( KT == D && KR == D );
  CHECK( T.keysWithPrefix( "" ) == D && R.keysWithPrefix( "" ) == D );
  const std::string P( 1 , sigma[ g() % std::size( sigma ) ] );
  std::vector< std::string > DP;
  for( const auto & w : D )
   if( w.starts_with( P ) )
    DP.push_back( w );
  CHECK( T.keysWithPrefix( P ) == DP && R.keysWithPrefix( P ) == DP );
  // the static dictionaries rank every query as std::lower_bound, on the
  // distinct strings and on the strings with their duplicates
  const PatriciaTrie Q( D );
  const auto F = FrontCodedDictionary::bucketed( S , 1 + g() % 4 );
  const RearCodedDictionary E( S , 1 + g() % 4 );
  const TwoLevelDictionary W( FrontCodedDictionary::bucketed( S , 1 ) );
  for( int q = 0 ; q < 50 ; ++q ) {
   const std::string x = word();
   const auto rD =
     std::size_t( std::lower_bound( D.begin() , D.end() , x ) - D.begin() );
   const auto rS =
     std::size_t( std::lower_bound( S.begin() , S.end() , x ) - S.begin() );
   const auto pS = std::size_t(
     std::partition_point( S.begin() , S.end() ,
			   [ & ]( const std::string & w ) {
			    return( ( w < x ) || w.starts_with( x ) );
			    } ) -
     S.begin() );
   CHECK( Q.lexicographicPosition( x ) == rD );
   CHECK( F.lexicographicPosition( x ) == rS );
   CHECK( E.lexicographicPosition( x ) == rS );
   CHECK( W.lexicographicPosition( x ) == rS && W.prefixEnd( x ) == pS );
   }
  for( std::size_t i = 0 ; i < S.size() ; ++i )
   CHECK( F.access( i ) == S[ i ] && W.access( i ) == S[ i ] );
  }
 // equal anchors, which the trie of the upper level takes once
 const std::vector< std::string > A = { "a" , "a" , "a" , "b" , "b" };
 const TwoLevelDictionary W( FrontCodedDictionary::bucketed( A , 1 ) );
 CHECK( W.upper().size() == 2 );
 CHECK( W.lexicographicPosition( "a" ) == 0 &&
	W.lexicographicPosition( "ab" ) == 3 &&
	W.lexicographicPosition( "b" ) == 3 && W.prefixEnd( "a" ) == 3 &&
	W.prefixEnd( "b" ) == 5 && W.prefixEnd( "c" ) == 5 );
 }

// the oracle on numbers: the keys of the extremes (INT_MIN, 2^64 - 1, the
// infinities, -0 and +0 together), many duplicates, sorted by std::less,
// into the PGM indexes and the learned sort, which must agree with the
// order of <
ADS_TEST( "order-oracle-numbers" )
{
 std::mt19937_64 g( 3241 );
 constexpr double inf = std::numeric_limits< double >::infinity();
 const double reals[] = { -inf , -1.5 , -0.0 , 0.0 , 1e-310 , 2.5 , inf };
 const std::int64_t ints[] = { std::numeric_limits< std::int64_t >::min() ,
			       -1 ,
			       0 , 1 ,
			       std::numeric_limits< std::int64_t >::max() };
 const std::uint64_t words[] = { 0 , 1 , std::uint64_t( 1 ) << 63 ,
				 ~std::uint64_t( 0 ) };
 auto pgm = [ & ]< class K >( std::vector< K > A , const auto & alphabet ) {
  std::ranges::sort( A );
  const PGMIndex< K , 1 , 1 > P( A );
  const CompressedPGMIndex< K > C( A );
  for( const K q : alphabet ) {
   const auto r =
     std::size_t( std::lower_bound( A.begin() , A.end() , q ) - A.begin() );
   CHECK( P.lowerBound( q ) == r && C.lowerBound( q ) == r );
   }
  };
 for( std::size_t n :
      { std::size_t( 4 ) , std::size_t( 100 ) , std::size_t( 5000 ) } ) {
  std::vector< double > R( n );
  std::vector< std::int64_t > I( n );
  std::vector< std::uint64_t > U( n );
  for( std::size_t i = 0 ; i < n ; ++i ) {
   R[ i ] = reals[ g() % std::size( reals ) ];
   I[ i ] = ints[ g() % std::size( ints ) ];
   U[ i ] = words[ g() % std::size( words ) ];
   }
  pgm( R , reals );
  pgm( I , ints );
  pgm( U , words );
  }
 // the zeros of D181, which std::is_sorted accepts in any order
 const PGMIndex< double , 1 , 1 > Z( { 0.0 , -0.0 , 0.0 , -0.0 } );
 CHECK( Z.lowerBound( -0.0 ) == 0 && Z.lowerBound( 1.0 ) == 4 &&
	Z.lowerBound( -1.0 ) == 0 );
 const PGMIndex< double , 1 , 1 > Y( { -1.0 , 0.0 , -0.0 , 1.0 } );
 CHECK( Y.lowerBound( 0.0 ) == 1 && Y.lowerBound( 0.5 ) == 3 );
 // the learned sort, on the model (many keys) and off it: sorted by <, the
 // same bits
 for( std::size_t n : { std::size_t( 1000 ) , std::size_t( 200000 ) } ) {
  std::vector< double > A( n );
  for( std::size_t i = 0 ; i < n ; ++i )
   A[ i ] = i % 3 ? double( std::int64_t( g() % 2000 ) - 1000 )
		  : ( g() % 2 ? -0.0 : 0.0 );
  auto B = A;
  learnedSort( A );
  CHECK( std::is_sorted( A.begin() , A.end() ) );
  auto bits = []( const std::vector< double > & V ) {
   std::vector< std::uint64_t > W;
   for( const double x : V )
    W.push_back( std::bit_cast< std::uint64_t >( x ) );
   std::ranges::sort( W );
   return( W );
   };
  CHECK( bits( A ) == bits( B ) );
  }
 }

// the keys of the queues on pairs with -0 and +0: the first items equal by
// <, the second decides, as std::less on the pairs (D190)
ADS_TEST( "order-key-zeros" )
{
 using P = std::pair< float , int >;
 CHECK( detail::orderKey( P( -0.f , 5 ) ) > detail::orderKey( P( 0.f , 1 ) ) );
 CHECK( detail::orderKey( P( -0.f , 1 ) ) == detail::orderKey( P( 0.f ,
								  1 ) ) );
 CHECK( detail::orderKey( -0.0 ) + 1 == detail::orderKey( 0.0 ) );  // a tie
 std::mt19937 g( 190 );
 std::vector< P > V;
 for( int i = 0 ; i < 2000 ; ++i )
  V.emplace_back( g() % 3 == 0 ? ( g() % 2 ? -0.f : 0.f )
			       : float( int( g() % 7 ) - 3 ) ,
		  int( g() % 100 ) );
 auto E = V;
 std::ranges::sort( E );
 SequenceHeap< P > S;
 MinMaxHeap< P > M;
 for( const P & p : V ) {
  S.push( p );
  M.push( p );
  }
 for( const P & e : E ) {
  const P s = S.pop() , m = M.popMin();
  CHECK( ! ( s < e ) && ! ( e < s ) && ! ( m < e ) && ! ( e < m ) );
  }
 SequenceHeap< P > T;
 T.push( P( -0.f , 5 ) );
 T.push( P( 0.f , 1 ) );
 CHECK( T.top().second == 1 );
 }

// the sentinel of the insertion sort by a rotation: equal items keep their
// order (D194)
ADS_TEST( "insertion-sentinel-stable" )
{
 using P = std::pair< int , int >;
 auto first = []( const P & a , const P & b ) { return( a.first < b.first ); };
 std::vector< P > A = { { 2 , 0 } , { 2 , 1 } , { 1 , 2 } };
 insertionSortSentinel( A , first );
 CHECK( A == std::vector< P >( { { 1 , 2 } , { 2 , 0 } , { 2 , 1 } } ) );
 std::mt19937 g( 194 );
 for( int t = 0 ; t < 200 ; ++t ) {
  std::vector< P > B( g() % 40 );
  for( std::size_t i = 0 ; i < B.size() ; ++i )
   B[ i ] = P( int( g() % 5 ) , int( i ) );
  auto C = B;
  insertionSortSentinel( B , first );
  std::ranges::stable_sort( C , first );
  CHECK( B == C );
  }
 }

// the flat tables of the threads on the floating point zeros: -0 and +0
// one key, as by ==
ADS_TEST( "flat-tables-zeros" )
{
 SingleWriterFlatTable< double , int > S;
 CHECK( S.insert( 0.0 , 1 ) && ! S.insert( -0.0 , 2 ) );
 CHECK( S.find( -0.0 ) == std::optional< int >( 1 ) && S.size() == 1 );
 SingleWriterFlatTable< double , int > T;
 CHECK( T.insert( -0.0 , 3 ) && T.contains( 0.0 ) && T.size() == 1 );
 ConcurrentFlatTable< double , int > C;
 CHECK( C.insert( 0.0 , 1 ) && ! C.insert( -0.0 , 2 ) );
 CHECK( C.find( -0.0 ) == std::optional< int >( 1 ) && C.size() == 1 );
 ConcurrentFlatTable< float , float > F;
 CHECK( F.insert( -0.f , 1.f ) && F.contains( 0.f ) && F.size() == 1 );
 }

/*--------------------------------------------------------------------------*/
/*-------------------------------- MAIN ------------------------------------*/
/*--------------------------------------------------------------------------*/

int main( int argc , char ** argv )
{
 return( ADS::test::main( argc , argv ) );
 }

/*--------------------------------------------------------------------------*/
/*--------------------------- End File ordered.cpp -------------------------*/
/*--------------------------------------------------------------------------*/
