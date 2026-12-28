/*--------------------------------------------------------------------------*/
/*-------------------------- File complexity.cpp ---------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * The bounds of the manual checked by counts, beyond the book: for each
 * bound that a count can show, the elementary steps that it bounds
 * (comparisons, by a key or a comparator that counts them; probes, steps
 * and relabelings, by the counters of the structures; places, blocks and
 * bits, by their accessors; bytes, by the allocations of the program) are
 * counted at two or three sizes, and the count divided by the bound must
 * not grow from the smallest size to the largest by more than a stated
 * tolerance; where the manual states a constant, the count is also checked
 * against it. A count does not depend on the load of the machine, so the
 * tests run on every build. One test per chapter of the manual, under the
 * label complexity.
 *
 * The bounds are stated at the default level 1 of the contracts, which the
 * program takes whatever the level of the other tests, since the audits of
 * the level 3 compare keys too.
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

#undef ADS_CONTRACTS
#define ADS_CONTRACTS 1

#include "ADSTest.h"

#include "ADS/compression/HuffmanFMIndex.h"
#include "ADS/compression/LZBicriteria.h"
#include "ADS/compression/PPM.h"
#include "ADS/compression/RIndex.h"
#include "ADS/dictionary/ChainedHashTable.h"
#include "ADS/dictionary/CuckooHashing.h"
#include "ADS/dictionary/KnuthHashing.h"
#include "ADS/dictionary/MinimalPerfectHash.h"
#include "ADS/dictionary/OpenHashTable.h"
#include "ADS/dictionary/RecSplit.h"
#include "ADS/dictionary/SkipList.h"
#include "ADS/external/BlockBTree.h"
#include "ADS/mfset/MFSet.h"
#include "ADS/optimization/SequenceProblems.h"
#include "ADS/parallel/ParallelPrimitives.h"
#include "ADS/parallel/ParallelSort.h"
#include "ADS/parallel/ThreadPool.h"
#include "ADS/priority/LoserTree.h"
#include "ADS/priority/SequenceHeap.h"
#include "ADS/priority/WorkingSetHeap.h"
#include "ADS/search/BinarySearch.h"
#include "ADS/search/InterpolationSearch.h"
#include "ADS/search/RangeMinimum.h"
#include "ADS/sequence/ArraySequence.h"
#include "ADS/sequence/List.h"
#include "ADS/sequence/ListSort.h"
#include "ADS/sequence/OrderMaintenanceList.h"
#include "ADS/sequence/RootishArrayStack.h"
#include "ADS/sequence/SequenceAlgorithms.h"
#include "ADS/sequence/SmallVector.h"
#include "ADS/sort/Heapsort.h"
#include "ADS/sort/InsertionSort.h"
#include "ADS/sort/KnuthSorts.h"
#include "ADS/sort/PdqSort.h"
#include "ADS/sort/SampleSort.h"
#include "ADS/string/EditDistance.h"
#include "ADS/string/Palindromes.h"
#include "ADS/succinct/EliasFano.h"
#include "ADS/succinct/HuffmanWaveletTree.h"
#include "ADS/succinct/RankSelect.h"
#include "ADS/tree/AVLTree.h"
#include "ADS/tree/BTree.h"
#include "ADS/tree/HeapByInsertion.h"
#include "ADS/tree/ScapegoatTree.h"
#include "ADS/tree/SearchTree.h"
#include "ADS/tree/SplayTree.h"
#include "ADS/tree/Treap.h"

#include <algorithm>
#include <atomic>
#include <cmath>
#include <compare>
#include <cstdint>
#include <cstdlib>
#include <map>
#include <mutex>
#include <new>
#include <numeric>
#include <random>
#include <span>
#include <string>
#include <unordered_map>
#include <vector>

/*--------------------------------------------------------------------------*/
/*------------------------- THE BYTES ALLOCATED ----------------------------*/
/*--------------------------------------------------------------------------*/

// the bytes held by the allocations of the program, their peak and their
// total, by the global operator new and delete, aligned or not, within a
// window opened by a Bytes (the memory mapped by a structure is not
// counted). A block is that of std::malloc() as it is, its size kept in a
// table apart while a window is open: where the standard library is apart
// from the program (a DLL), its new and delete are not bound to those
// below, and a block of one freed by the other is still a block of
// std::malloc(); only an aligned block has a header, the place where it
// starts, and comes back to the aligned delete only
namespace
{

std::atomic< std::size_t > gHeld{ 0 } , gPeak{ 0 } , gTotal{ 0 };
std::atomic< bool > gOpen{ false } , gTable{ false };
std::mutex gMutex;

/// the allocator of the table, on std::malloc(): not on the new below
template< class T >
struct Raw
{
 using value_type = T;

 Raw( void ) = default;

 template< class U >
 Raw( const Raw< U > & ) noexcept { }

 T * allocate( std::size_t n ) {
  if( void * p = std::malloc( n * sizeof( T ) ) )
   return( static_cast< T * >( p ) );
  throw( std::bad_alloc() );
  }

 void deallocate( T * p , std::size_t ) noexcept { std::free( p ); }

 friend bool operator==( const Raw & , const Raw & ) { return( true ); }
 };

/// the size of each block allocated in the window
std::unordered_map< void * , std::size_t , std::hash< void * > ,
		    std::equal_to< void * > ,
		    Raw< std::pair< void * const , std::size_t > > >
  gSize;

/// the bytes of the allocations made while it lives: held at their peak
/// and allocated in all
class Bytes
{
 public:
 Bytes( void ) {
  const std::lock_guard< std::mutex > l( gMutex );
  gSize.clear();
  gHeld = gPeak = gTotal = 0;
  gTable = gOpen = true;
  }

 Bytes( const Bytes & ) = delete;

 Bytes & operator=( const Bytes & ) = delete;

 ~Bytes() {
  gOpen = false;
  const std::lock_guard< std::mutex > l( gMutex );
  gSize.clear();
  gTable = false;
  }

 [[nodiscard]] std::size_t peak( void ) const { return( gPeak.load() ); }

 [[nodiscard]] std::size_t total( void ) const { return( gTotal.load() ); }
 };

void * counted( void * p , std::size_t n )
{
 if( ! gOpen.load() )
  return( p );
 const std::lock_guard< std::mutex > l( gMutex );
 gSize[ p ] = n;
 gTotal += n;
 const std::size_t h = gHeld += n;
 if( h > gPeak )
  gPeak = h;
 return( p );
 }

void uncounted( void * p ) noexcept
{
 if( ! p || ! gTable.load() )
  return;
 const std::lock_guard< std::mutex > l( gMutex );
 if( const auto i = gSize.find( p ); i != gSize.end() ) {
  gHeld -= i->second;
  gSize.erase( i );
  }
 }

void * allocate( std::size_t n )
{
 void * p = std::malloc( n ? n : 1 );
 if( ! p )
  throw( std::bad_alloc() );
 return( counted( p , n ) );
 }

void * allocate( std::size_t n , std::align_val_t al )
{
 const std::size_t a = std::max( std::size_t( al ) , sizeof( void * ) );
 char * b = static_cast< char * >( std::malloc( n + a + sizeof( void * ) ) );
 if( ! b )
  throw( std::bad_alloc() );
 const std::uintptr_t u =
   reinterpret_cast< std::uintptr_t >( b ) + sizeof( void * );
 char * p = b + sizeof( void * ) + ( ( u + a - 1 ) / a * a - u );
 reinterpret_cast< char ** >( p )[ -1 ] = b;
 return( counted( p , n ) );
 }

void release( void * p ) noexcept
{
 uncounted( p );
 std::free( p );
 }

void release( void * p , std::align_val_t ) noexcept
{
 if( ! p )
  return;
 uncounted( p );
 std::free( static_cast< char ** >( p )[ -1 ] );
 }

}  // end( namespace )

void * operator new( std::size_t n )
{
 return( allocate( n ) );
 }
void * operator new[]( std::size_t n )
{
 return( allocate( n ) );
 }
void * operator new( std::size_t n , std::align_val_t a )
{
 return( allocate( n , a ) );
 }
void * operator new[]( std::size_t n , std::align_val_t a )
{
 return( allocate( n , a ) );
 }
void * operator new( std::size_t n , const std::nothrow_t & ) noexcept
{
 try {
  return( allocate( n ) );
  }
 catch( ... ) {
  return( nullptr );
  }
 }
void * operator new[]( std::size_t n , const std::nothrow_t & ) noexcept
{
 return( operator new( n , std::nothrow ) );
 }
void * operator new( std::size_t n , std::align_val_t a ,
		     const std::nothrow_t & ) noexcept
{
 try {
  return( allocate( n , a ) );
  }
 catch( ... ) {
  return( nullptr );
  }
 }
void * operator new[]( std::size_t n , std::align_val_t a ,
		       const std::nothrow_t & ) noexcept
{
 return( operator new( n , a , std::nothrow ) );
 }
void operator delete( void * p ) noexcept
{
 release( p );
 }
void operator delete[]( void * p ) noexcept
{
 release( p );
 }
void operator delete( void * p , std::size_t ) noexcept
{
 release( p );
 }
void operator delete[]( void * p , std::size_t ) noexcept
{
 release( p );
 }
void operator delete( void * p , std::align_val_t a ) noexcept
{
 release( p , a );
 }
void operator delete[]( void * p , std::align_val_t a ) noexcept
{
 release( p , a );
 }
void operator delete( void * p , std::size_t , std::align_val_t a ) noexcept
{
 release( p , a );
 }
void operator delete[]( void * p , std::size_t , std::align_val_t a ) noexcept
{
 release( p , a );
 }
void operator delete( void * p , const std::nothrow_t & ) noexcept
{
 release( p );
 }
void operator delete[]( void * p , const std::nothrow_t & ) noexcept
{
 release( p );
 }
void operator delete( void * p , std::align_val_t a ,
		      const std::nothrow_t & ) noexcept
{
 release( p , a );
 }
void operator delete[]( void * p , std::align_val_t a ,
			const std::nothrow_t & ) noexcept
{
 release( p , a );
 }

/*--------------------------------------------------------------------------*/
/*------------------------------- HELPERS ----------------------------------*/
/*--------------------------------------------------------------------------*/

using namespace ADS;

namespace
{

/// the comparisons of the keys `Key` and of the comparators `Less`
std::atomic< std::uint64_t > gCmp{ 0 };

/// a key that counts its comparisons
struct Key
{
 std::uint64_t v = 0;

 friend bool operator==( const Key & a , const Key & b ) {
  gCmp.fetch_add( 1 , std::memory_order_relaxed );
  return( a.v == b.v );
  }

 friend std::strong_ordering operator<=>( const Key & a , const Key & b ) {
  gCmp.fetch_add( 1 , std::memory_order_relaxed );
  return( a.v <=> b.v );
  }
 };

/// a comparator that counts its calls
struct Less
{
 template< class T >
 bool operator()( const T & a , const T & b ) const {
  gCmp.fetch_add( 1 , std::memory_order_relaxed );
  return( a < b );
  }
 };

/// the hash of a `Key`, its value, as `std::hash` of an integer gives it:
/// no mixing
struct KeyHash
{
 std::size_t operator()( const Key & k ) const {
  return( std::size_t( k.v ) );
  }
 };

/// the count of the comparisons made by f()
template< class F >
std::uint64_t comparisons( F && f )
{
 const std::uint64_t c = gCmp.load();
 f();
 return( gCmp.load() - c );
 }

double lg( double x )
{
 return( std::log2( x ) );
 }

/// \f$ c( n ) / b( n ) \f$ at each size, printed, and at the largest size
/// at most \f$ 1 + \mathit{tol} \f$ times the one at the smallest: the
/// count grows no faster than the bound
template< class C , class B >
void grows( const char * what , std::initializer_list< std::size_t > N ,
	    C && count , B && bound , double tol = 0.25 )
{
 std::vector< double > r;
 std::cout << "COUNT " << what;
 for( const std::size_t n : N ) {
  r.push_back( double( count( n ) ) / double( bound( n ) ) );
  std::cout << "  n=" << n << " " << r.back();
  }
 std::cout << std::endl;
 CHECK( r.back() <= ( 1 + tol ) * r.front() );
 }

/// the numbers 0 to n - 1 in the random order of the seed s
std::vector< std::uint64_t > permutation( std::size_t n , unsigned s )
{
 std::vector< std::uint64_t > P( n );
 std::iota( P.begin() , P.end() , 0 );
 std::mt19937_64 g( s );
 std::shuffle( P.begin() , P.end() , g );
 return( P );
 }

/// n random words of the seed s
std::vector< std::uint64_t > words( std::size_t n , unsigned s )
{
 std::mt19937_64 g( s );
 std::vector< std::uint64_t > W( n );
 for( auto & w : W )
  w = g();
 return( W );
 }

/// the comparisons of n insertions in a random order and of the n lookups,
/// over n log2 n: the rows O( log n ) of Table 1.4 and Table 7.1
template< class D >
void searchTree( const char * what , auto make )
{
 auto run = [ & ]( std::size_t n , bool lookups ) {
  const auto P = permutation( n , unsigned( n ) );
  D T = make();
  const std::uint64_t i = comparisons( [ & ] {
   for( const auto k : P )
    T.insert( Key{ k } , 0 );
   } );
  if( ! lookups )
   return( i );
  return( comparisons( [ & ] {
   for( const auto k : P )
    CHECK( T.contains( Key{ k } ) );
   } ) );
  };
 const auto b = []( std::size_t n ) { return( double( n ) * lg( n ) ); };
 grows( ( std::string( what ) + " insert" ).c_str() , { 1024 , 16384 } ,
	[ & ]( std::size_t n ) { return( run( n , false ) ); } , b );
 grows( ( std::string( what ) + " lookup" ).c_str() , { 1024 , 16384 } ,
	[ & ]( std::size_t n ) { return( run( n , true ) ); } , b );
 }

}  // end( namespace )

/*--------------------------------------------------------------------------*/
/*-------------------------------- TESTS -----------------------------------*/
/*--------------------------------------------------------------------------*/

// chapter 1, Table 1.4 (and Table 7.1, Table 8.10, the glossary): the
// O( log n ) expected or worst comparisons of the search trees and of the
// skip list for an insertion and a lookup; the O( 1 ) expected probes of
// the hash tables of chaining (1 + alpha / 2 for a key found) and of linear
// probing at the load 1/2 ((1 + 1 / (1 - alpha)) / 2 = 1.5); the O( 1 )
// amortized copies of the doubling vector, at most 2 n for n insertions
ADS_TEST( "ch01" )
{
 searchTree< SkipList< Key , int > >(
   "SkipList" , [] { return( SkipList< Key , int >( 1 ) ); } );
 searchTree< Treap< Key , int > >( "Treap" ,
				  [] { return( Treap< Key , int >( 1 ) ); } );
 searchTree< ScapegoatTree< Key , int > >(
   "ScapegoatTree" , [] { return( ScapegoatTree< Key , int >() ); } );
 searchTree< RedBlackTree< Key , int > >(
   "RedBlackTree" , [] { return( RedBlackTree< Key , int >() ); } );
 searchTree< AVLTree< Key , int > >( "AVLTree" ,
				    [] { return( AVLTree< Key , int >() ); } );
 searchTree< SplayTree< Key , int > >(
   "SplayTree" , [] { return( SplayTree< Key , int >() ); } );
 searchTree< BTree< Key , int > >( "BTree" ,
				  [] { return( BTree< Key , int >( 8 ) ); } );

 auto probes = [ & ]( auto & T , const std::vector< std::uint64_t > & K ) {
  std::uint64_t p = 0;
  for( const auto k : K ) {
   CHECK( T.lookup( k ).has_value() );
   p += T.probes();
   }
  return( p );
  };
 double chained = 0 , open = 0;
 grows(
   "ChainedHashTable probes, load 1" , { 1024 , 65536 } ,
   [ & ]( std::size_t n ) {
    const auto K = words( n , unsigned( n ) );
    ChainedHashTable< std::uint64_t , int > T( n );
    for( const auto k : K )
     T.insert( k , 0 );
    const auto p = probes( T , K );
    chained = double( p ) / double( n );
    return( p );
    } ,
   []( std::size_t n ) { return( double( n ) ); } , 0.1 );
 CHECK( chained < 1.6 );
 grows(
   "OpenHashTable probes, linear, load 1/2" , { 1024 , 65536 } ,
   [ & ]( std::size_t n ) {
    const auto K = words( n , unsigned( n ) + 1 );
    OpenHashTable< std::uint64_t , int > T( 2 * n , Probing::linear() );
    for( const auto k : K )
     T.insert( k , 0 );
    const auto p = probes( T , K );
    open = double( p ) / double( n );
    return( p );
    } ,
   []( std::size_t n ) { return( double( n ) ); } , 0.1 );
 CHECK( open < 1.7 );

 for( const std::size_t n : { std::size_t( 1000 ) , std::size_t( 100000 ) } ) {
  ArraySequence< int > S;
  std::size_t copies = 0;
  auto cap = S.capacity();
  for( std::size_t i = 0 ; i < n ; ++i ) {
   S.push_back( int( i ) );
   if( S.capacity() != cap ) {
    copies += i;
    cap = S.capacity();
    }
   }
  CHECK( copies <= 2 * n );
  }
 }

// chapter 2: Lemma 2.6 on the vector of Boost with a small buffer, its
// capacity doubled, so log2( n / 8 ) growths for n insertions past the 8
// places of the buffer; the rootish
// array stack in O( sqrt n ) blocks; the order-maintenance list, O( log n )
// amortized labels written per insertion, all of them after the first
// element (its worst place); the natural merge sort of a list, n - 1
// comparisons on a sorted or reversed list (Lemma 2.21); lowerBound(), at
// most n + 1 comparisons, n + 1 on the last item (Lemma 2.31)
ADS_TEST( "ch02" )
{
 for( const std::size_t n :
      { std::size_t( 1 ) , std::size_t( 2 ) , std::size_t( 1000 ) } )
  for( const bool reversed : { false , true } ) {
   List< Key > L;
   for( std::size_t i = 0 ; i < n ; ++i )
    L.push_back( Key{ reversed ? n - i : i } );
   const auto c = comparisons( [ & ] { listSort( L ); } );
   CHECK( c == n - 1 );
   }
 for( const std::size_t n : { std::size_t( 1 ) , std::size_t( 1000 ) } ) {
  ArraySequence< Key > S;
  for( std::size_t i = 0 ; i < n ; ++i )
   S.push_back( Key{ i } );
  CHECK( comparisons( [ & ] { ( void )lowerBound( S , Key{ n - 1 } ); } ) ==
	 n + 1 );
  CHECK( comparisons( [ & ] { ( void )lowerBound( S , Key{ n } ); } ) <=
	 n + 1 );
  }
 grows(
   "SmallVector growths" , { 1024 , 1 << 20 } ,
   []( std::size_t n ) {
    SmallVector< int > V;
    std::size_t g = 0 , cap = V.capacity();
    for( std::size_t i = 0 ; i < n ; ++i ) {
     V.push_back( int( i ) );
     g += V.capacity() != cap;
     cap = V.capacity();
     }
    return( g );
    } ,
   []( std::size_t n ) { return( lg( double( n ) / 8 ) ); } , 0.05 );
 grows(
   "RootishArrayStack blocks" , { 1024 , 1 << 20 } ,
   []( std::size_t n ) {
    RootishArrayStack< int > R;
    for( std::size_t i = 0 ; i < n ; ++i )
     R.push_back( int( i ) );
    return( R.blocks() );
    } ,
   []( std::size_t n ) { return( std::sqrt( double( n ) ) ); } , 0.1 );
 grows(
   "OrderMaintenanceList labels written" , { 4096 , 262144 } ,
   []( std::size_t n ) {
    OrderMaintenanceList< int > L;
    const auto f = L.addAfter( nullptr , 0 );
    for( std::size_t i = 1 ; i < n ; ++i )
     L.addAfter( f , int( i ) );
    return( L.relabelWork().second );
    } ,
   []( std::size_t n ) { return( double( n ) * lg( double( n ) ) ); } );
 }

// chapter 6 (and the glossary): the binary search in at most
// floor( log2 n ) + 1 probes; the interpolation search in O( log log n )
// expected probes on uniform keys; the query of the sparse table in O( 1 )
// comparisons; the Cartesian tree in O( n ) comparisons
ADS_TEST( "ch06" )
{
 for( const std::size_t n : { std::size_t( 1000 ) ,
			      std::size_t( 1 ) << 20 } ) {
  std::vector< std::uint64_t > A( n );
  std::iota( A.begin() , A.end() , 0 );
  std::size_t worst = 0;
  for( std::size_t i = 0 ; i < n ; i += 7 ) {
   std::size_t p = 0;
   CHECK( binarySearch( A , A[ i ] , [ & ]( auto &&... ) { ++p; } ) ==
	  long( i ) );
   worst = std::max( worst , p );
   }
  CHECK( worst <= std::size_t( std::floor( lg( double( n ) ) ) ) + 1 );
  }
 grows(
   "interpolationSearch probes, uniform keys" , { 1024 , 1 << 20 } ,
   []( std::size_t n ) {
    auto A = words( n , unsigned( n ) );
    std::sort( A.begin() , A.end() );
    std::size_t p = 0;
    for( std::size_t i = 0 ; i < n ; i += n / 1024 )
     CHECK( interpolationSearch( A , A[ i ] , [ & ]( auto &&... ) { ++p; } ) >=
	    0 );
    return( p );
    } ,
   []( std::size_t n ) { return( 1024 * lg( lg( double( n ) ) ) ); } , 0.15 );
 grows(
   "SparseTable comparisons per query" , { 1024 , 65536 } ,
   []( std::size_t n ) {
    const auto A = words( n , unsigned( n ) );
    SparseTable< std::uint64_t , Less > S( A );
    std::mt19937_64 g( 5 );
    return( comparisons( [ & ] {
     for( int q = 0 ; q < 10000 ; ++q ) {
      std::size_t i = g() % n , j = g() % n;
      ( void )S.query( std::min( i , j ) , std::max( i , j ) );
      }
     } ) );
    } ,
   []( std::size_t ) { return( 10000.0 ); } , 0.0 );
 grows(
   "cartesianTree comparisons" , { 1024 , 1 << 20 } ,
   []( std::size_t n ) {
    const auto A = words( n , unsigned( n ) );
    return( comparisons( [ & ] { ( void )cartesianTree( A , Less() ); } ) );
    } ,
   []( std::size_t n ) { return( double( n ) ); } , 0.05 );
 }

// chapter 7: Brent's method below 2.5 probes per lookup in a full table
// (Knuth), under a random hash; the minimal perfect hash of about 3 bits
// per key and RecSplit of about 1.8 bits per key for l = 8 and b = 100;
// the cuckoo table after removals (section 7.7)
ADS_TEST( "ch07" )
{
 // the cuckoo table after removals: at most max{ m_0 , 4 ( n + 1 ) /
 // maxLoad } places, and the places moved by its halvings O( 1 ) amortized
 // per removal
 grows(
   "CuckooHashTable places moved by the removals" , { 1024 , 16384 } ,
   []( std::size_t n ) {
    CuckooHashTable< std::uint64_t , int > T( 16 , 0.4 );
    const auto K = words( n , unsigned( n ) + 5 );
    for( const auto k : K )
     T.insert( k , 0 );
    std::size_t moved = 0 , m = T.capacity();
    for( const auto k : K ) {
     T.remove( k );
     CHECK( double( T.capacity() ) <=
	    std::max( 16.0 , 4.0 * double( T.size() + 1 ) / 0.4 ) );
     if( T.capacity() != m )
      moved += m;
     m = T.capacity();
     }
    return( moved + n );
    } ,
   []( std::size_t n ) { return( double( n ) ); } );
 for( const std::size_t m : { std::size_t( 1021 ) , std::size_t( 65521 ) } ) {
  const auto K = words( m - 1 , unsigned( m ) );
  BrentHashTable< std::uint64_t , int > T( m );
  for( const auto k : K )
   T.insert( k , 0 );
  std::uint64_t p = 0;
  for( const auto k : K ) {
   CHECK( T.lookup( k ).has_value() );
   p += T.probes();
   }
  std::cout << "COUNT BrentHashTable probes m=" << m << " "
	    << double( p ) / double( K.size() ) << std::endl;
  CHECK( double( p ) < 2.5 * double( K.size() ) );
  }
 for( const std::size_t n :
      { std::size_t( 10000 ) , std::size_t( 1000000 ) } ) {
  const auto K = words( n , unsigned( n ) + 3 );
  const MinimalPerfectHash< std::uint64_t > M( K );
  const RecSplit< std::uint64_t > R( K );
  const double m = double( M.bits() ) / double( n ) ,
	       r = double( R.bits() ) / double( n );
  std::cout << "COUNT bits per key n=" << n << " MinimalPerfectHash " << m
	    << " RecSplit " << r << std::endl;
  CHECK( m < 3.5 && ( ( n < 1000000 ) || ( r < 1.9 ) ) );
  }
 }

// chapter 8: the heap built by insertions, about 2.28 n comparisons on a
// random permutation, and by Floyd, about 1.88 n (Hayward and McDiarmid);
// the union of two treaps and the removal of m keys from n, by the joins,
// in O( m log( n / m + 1 ) ) comparisons (JoinAlgorithms.h)
ADS_TEST( "ch08" )
{
 const std::size_t n = 1 << 16;
 double ins = 0 , floyd = 0;
 for( unsigned s = 1 ; s <= 8 ; ++s ) {
  auto A = permutation( n , s ) , B = A;
  ins += double( comparisons( [ & ] { heapBuildByInsertion( A ,
							    Less() ); } ) );
  floyd += double( comparisons( [ & ] { heapBuild( B , Less() ); } ) );
  }
 ins /= 8.0 * double( n );
 floyd /= 8.0 * double( n );
 std::cout << "COUNT heap builds per item, insertions " << ins << " Floyd "
	   << floyd << std::endl;
 CHECK( std::abs( ins - 2.28 ) < 0.1 && std::abs( floyd - 1.88 ) < 0.1 );

 const std::size_t big = 1 << 16;
 auto treap = []( const std::vector< std::uint64_t > & K , std::uint64_t s ) {
  Treap< Key , int > T( s );
  for( const auto k : K )
   T.insert( Key{ k } , 0 );
  return( T );
  };
 const auto bound = [ & ]( std::size_t m ) {
  return( double( m ) * lg( double( big ) / double( m ) + 1 ) );
  };
 grows(
   "Treap unionWith, n = 2^16" , { 16 , 256 , 4096 } ,
   [ & ]( std::size_t m ) {
    std::vector< std::uint64_t > A , B;
    for( std::size_t i = 0 ; i < big ; ++i )
     A.push_back( 2 * i );
    const auto P = permutation( big , unsigned( m ) );
    for( std::size_t i = 0 ; i < m ; ++i )
     B.push_back( 2 * P[ i ] + 1 );
    auto x = treap( A , 1 );
    auto y = treap( B , 2 );
    return( comparisons( [ & ] { x.unionWith( std::move( y ) ); } ) );
    } ,
   bound , 0.5 );
 grows(
   "Treap multiRemove, n = 2^16" , { 16 , 256 , 4096 } ,
   [ & ]( std::size_t m ) {
    std::vector< std::uint64_t > A;
    for( std::size_t i = 0 ; i < big ; ++i )
     A.push_back( i );
    auto P = permutation( big , unsigned( m ) + 7 );
    P.resize( m );
    std::sort( P.begin() , P.end() );
    std::vector< Key > R;
    for( const auto k : P )
     R.push_back( Key{ k } );
    auto x = treap( A , 3 );
    return(
      comparisons( [ & ] { x.multiRemove( std::span< const Key >( R ) ); } ) );
    } ,
   bound , 0.5 );
 }

// chapter 9: the loser tree, at most ceil( log2 k ) comparisons per item
// merged; the sequence heap and the working-set heap, O( log n ) amortized
// comparisons per operation, and the latter O( log w ) for an item that
// leaves w operations after it came (Theorem 9.5), a queue of 16 items
ADS_TEST( "ch09" )
{
 for( const std::size_t k :
      { std::size_t( 2 ) , std::size_t( 16 ) , std::size_t( 100 ) } ) {
  std::vector< std::vector< std::uint64_t > > R( k );
  std::mt19937_64 g{ unsigned( k ) };
  std::size_t total = 0;
  for( auto & r : R ) {
   r.resize( 1000 + g() % 1000 );
   for( auto & x : r )
    x = g() % 1000000;
   std::sort( r.begin() , r.end() );
   total += r.size();
   }
  std::vector< std::uint64_t > out;
  const std::uint64_t c =
    comparisons( [ & ] { out = kWayMerge( R , Less() ); } );
  CHECK( out.size() == total );
  const double l = std::ceil( lg( double( k ) ) );
  std::cout << "COUNT LoserTree k=" << k << " per item "
	    << double( c ) / double( total ) << " bound " << l << std::endl;
  CHECK( double( c ) <= l * double( total ) + double( k ) );
  }
 grows(
   "SequenceHeap push and pop" , { 4096 , 1 << 18 } ,
   []( std::size_t n ) {
    const auto W = words( n , unsigned( n ) );
    SequenceHeap< std::uint64_t , Less > H{ Less() };
    return( comparisons( [ & ] {
     for( const auto w : W )
      H.push( w );
     while( ! H.empty() )
      ( void )H.pop();
     } ) );
    } ,
   []( std::size_t n ) { return( double( n ) * lg( double( n ) ) ); } );
 grows(
   "WorkingSetHeap, a queue of 16" , { 4096 , 1 << 18 } ,
   []( std::size_t n ) {
    WorkingSetHeap< Key > H{ int( n + 16 ) };
    return( comparisons( [ & ] {
     for( std::size_t i = 0 ; i < 16 ; ++i )
      H.push( int( i ) , Key{ i } );
     for( std::size_t i = 16 ; i < n + 16 ; ++i ) {
      H.push( int( i ) , Key{ i } );
      ( void )H.pop();
      }
     } ) );
    } ,
   []( std::size_t n ) { return( double( n ) ); } );
 }

// chapter 11: the steps up the trees of the union by rank with the
// compression, O( m alpha( m , n ) ) for m operations
ADS_TEST( "ch11" )
{
 grows(
   "MFSet steps, rank and compression" , { 4096 , 1 << 20 } ,
   []( std::size_t n ) {
    MFSet S{ int( n ) };
    std::mt19937_64 g{ unsigned( n ) };
    for( std::size_t i = 0 ; i < 4 * n ; ++i ) {
     const int x = int( g() % n ) , y = int( g() % n );
     if( i % 2 )
      S.merge( x , y );
     else
      ( void )S.find( x );
     }
    return( S.steps() );
    } ,
   []( std::size_t n ) { return( 4.0 * double( n ) ); } );
 }

// chapter 12: sampleSort in n log2 n + O( n ) expected comparisons on
// distinct keys (Lemma 12.28); pdqSort in O( n log k ) on k distinct keys;
// heapsort in at most 2 n log2 n; the insertion sort in about n^2 / 4
// comparisons on a random permutation, and its moves (Lemma 12.6)
ADS_TEST( "ch12" )
{
 std::vector< double > extra;
 for( const std::size_t n :
      { std::size_t( 1 ) << 14 , std::size_t( 1 ) << 18 } ) {
  auto A = permutation( n , unsigned( n ) );
  const double c = double( comparisons( [ & ] { sampleSort( A ,
							    Less() ); } ) );
  extra.push_back( ( c - double( n ) * lg( double( n ) ) ) / double( n ) );
  std::cout << "COUNT sampleSort n=" << n << " (c - n lg n) / n "
	    << extra.back() << std::endl;
  }
 CHECK( std::abs( extra[ 1 ] - extra[ 0 ] ) < 1.0 );
 for( const std::size_t k : { std::size_t( 4 ) , std::size_t( 64 ) } )
  grows(
    ( "pdqSort, k = " + std::to_string( k ) ).c_str() , { 1 << 14 , 1 << 20 } ,
    [ & ]( std::size_t n ) {
     auto A = words( n , unsigned( n ) );
     for( auto & a : A )
      a %= k;
     return( comparisons( [ & ] { pdqSort( A , Less() ); } ) );
     } ,
    [ & ]( std::size_t n ) { return( double( n ) * lg( double( k ) ) ); } );
 for( const std::size_t n : { std::size_t( 1000 ) ,
			      std::size_t( 1 ) << 18 } ) {
  auto A = permutation( n , unsigned( n ) );
  const double c = double( comparisons( [ & ] { heapsort( A , Less() ); } ) );
  CHECK( c <= 2 * double( n ) * lg( double( n ) ) );
  }
 const std::size_t n = 4000;
 auto A = permutation( n , 9 );
 const double c =
   double( comparisons( [ & ] { insertionSort( A , Less() ); } ) );
 std::cout << "COUNT insertionSort / n^2 " << c / double( n * n ) << std::endl;
 CHECK( std::abs( c / double( n * n ) - 0.25 ) < 0.02 );
 // and in exactly I( A ) + 2 ( n - 1 ) moves (Lemma 12.6), I( A ) the
 // inversions
 struct Moved
 {
  std::uint64_t k = 0;
  std::uint64_t * moves = nullptr;
  Moved( std::uint64_t x , std::uint64_t * m ) : k( x ) , moves( m ) { }
  Moved( Moved && o ) noexcept : k( o.k ) , moves( o.moves ) { ++*moves; }
  Moved & operator=( Moved && o ) noexcept {
   k = o.k;
   moves = o.moves;
   ++*moves;
   return( *this );
   }
  Moved( const Moved & ) = default;
  Moved & operator=( const Moved & ) = default;
  bool operator<( const Moved & o ) const { return( k < o.k ); }
  };
 for( const unsigned s : { 1u , 2u } ) {
  const std::size_t m = 1000;
  const auto P = permutation( m , s );
  std::uint64_t moves = 0 , inversions = 0;
  std::vector< Moved > B;
  B.reserve( m );
  for( const auto p : P )
   B.emplace_back( p , &moves );
  for( std::size_t i = 0 ; i < m ; ++i )
   for( std::size_t j = i + 1 ; j < m ; ++j )
    inversions += P[ i ] > P[ j ];
  moves = 0;
  insertionSort( B );
  CHECK( moves == inversions + 2 * ( m - 1 ) );
  }
 // listInsertionSort() in n moves on a vector and 2 n on a span (Lemma
 // 12.7), as its counter says
 for( const bool span : { false , true } ) {
  const std::size_t m = 1000;
  const auto P = permutation( m , 3 );
  std::uint64_t moves = 0;
  std::vector< Moved > B;
  B.reserve( m );
  for( const auto p : P )
   B.emplace_back( p , &moves );
  moves = 0;
  std::size_t said = 0;
  if( span )
   listInsertionSort( std::span< Moved >( B ) , std::less<>() , &said );
  else
   listInsertionSort( B , std::less<>() , &said );
  CHECK( ( moves == ( span ? 2 : 1 ) * m ) && ( said == moves ) );
  }
 }

// chapter 13: longestChainSubsequence in Omega( n^2 ) comparisons, its
// comparison not cut short
ADS_TEST( "ch13" )
{
 for( const std::size_t n : { std::size_t( 200 ) , std::size_t( 2000 ) } ) {
  const auto S = permutation( n , unsigned( n ) );
  const double c = double(
    comparisons( [ & ] { ( void )longestChainSubsequence( S , Less() ); } ) );
  std::cout << "COUNT longestChainSubsequence / n^2 " << c / double( n * n )
	    << std::endl;
  CHECK( c >= 0.25 * double( n * n ) );
  }
 }

// chapter 15 (and the glossary): the algorithm of Manacher in O( n )
// comparisons of characters; levenshtein() in O( ceil( m / 64 ) ) words
// when n is much larger than m > 128, its diagonal transitions skipped
// since n - m bounds the distance from below (they took about n / 12
// words, and some ( n / 48 )^2 steps)
namespace
{

/// a character that counts its comparisons
struct Char
{
 char c = 0;
 friend bool operator==( const Char & a , const Char & b ) {
  gCmp.fetch_add( 1 , std::memory_order_relaxed );
  return( a.c == b.c );
  }
 };

}  // end( namespace )

ADS_TEST( "ch15" )
{
 grows(
   "longestPalindrome comparisons, 2 letters" , { 4096 , 1 << 20 } ,
   []( std::size_t n ) {
    std::vector< Char > S( n );
    std::mt19937 g( 3 );
    for( auto & s : S )
     s.c = char( 'a' + g() % 2 );
    return( comparisons( [ & ] { ( void )longestPalindrome( S ); } ) );
    } ,
   []( std::size_t n ) { return( double( n ) ); } , 0.05 );
 grows(
   "levenshtein peak bytes, m = 129" , { 1 << 14 , 1 << 18 } ,
   []( std::size_t n ) {
    std::mt19937 g( 5 );
    std::string a( 129 , 'a' ) , b( n , 'a' );
    for( auto & c : a )
     c = char( 'a' + g() % 4 );
    for( auto & c : b )
     c = char( 'e' + g() % 4 );  // no common symbol: the distance is n
    const Bytes B;
    CHECK( levenshtein( a , b ) == n );
    return( B.peak() );
    } ,
   []( std::size_t ) { return( 1.0 ); } , 0.25 );
 }

// chapter 21: the Huffman-shaped wavelet tree of the FM-index in
// n ( H_0 + 1 ) ( 1 + o( 1 ) ) bits (the samples of the index, n / mu
// places, are out of the bound); the r-index in O( r ) words on texts of
// as many runs at 16 times the length, words of log2 n bits; the
// bicriteria parse in about 8 words per character at its peak (the bytes
// it allocates, the parse returned included); the coding of PPM in time
// independent of the alphabet but for the symbols never seen, by the bytes
// it allocates per symbol on a text of 4 symbols (a table of the sigma
// symbols, cleared at every symbol, took sigma / 8 bytes)
ADS_TEST( "ch21" )
{
 auto text = []( std::size_t n , unsigned s ) {
  std::string T( n , 'a' );
  std::mt19937 g( s );
  for( auto & c : T ) {  // the probabilities 1/2, 1/4, 1/8, 1/8
   const unsigned r = g() % 8;
   c = r < 4 ? 'a' : r < 6 ? 'c' : r < 7 ? 'g' : 't';
   }
  return( T );
  };
 for( const std::size_t n :
      { std::size_t( 1 ) << 14 , std::size_t( 1 ) << 20 } ) {
  const std::string T = text( n , 1 );
  const std::vector< std::uint32_t > x( T.begin() , T.end() );
  const HuffmanWaveletTree W( x , false );
  const HuffmanFMIndex<> F( T );
  const double b = double( n ) * ( 1.75 + 1 ) ,  // H_0 = 1.75
    r = double( W.sizeInBits() ) / b;
  std::cout << "COUNT HuffmanWaveletTree bits / n ( H0 + 1 ) n=" << n << " "
	    << r << " (the index " << double( F.sizeInBits() ) / b << ")"
	    << std::endl;
  CHECK( r <= 1.05 );
  }
 grows(
   "RIndex bits per run" , { 1 << 16 , 1 << 20 } ,
   [ & ]( std::size_t n ) {  // a block of 1000 repeated
    const std::string b = text( 1000 , 2 );
    std::string T;
    while( T.size() < n )
     T += b;
    const RIndex R( T );
    std::cout << "  runs " << R.runs();
    return( R.sizeInBits() );
    } ,
   [ & ]( std::size_t n ) {
    std::string T;
    const std::string b = text( 1000 , 2 );
    while( T.size() < n )
     T += b;
    return( double( RIndex( T ).runs() ) * lg( double( n ) ) );
    } );
 grows(
   "lzBicriteriaParse peak bytes" , { 1 << 14 , 1 << 18 } ,
   [ & ]( std::size_t n ) {
    const std::string T = text( n , 3 );
    const Bytes B;
    const auto P =
      lzBicriteriaParse( T , LZBicriteriaGoal::space ,
			 std::uint64_t( 8 * n ) );
    CHECK( ! P.phrases.empty() );
    CHECK( B.peak() <= 72 * n );
    return( B.peak() );
    } ,
   []( std::size_t n ) { return( 8.0 * double( n ) ); } , 0.25 );
 grows(
   "PPM bytes allocated per symbol, by sigma" , { 1 << 8 , 1 << 16 } ,
   [ & ]( std::size_t sigma ) {
    const std::string T = text( 1 << 20 , 4 );
    PPMModel M( 2 , std::uint32_t( sigma ) );
    RangeEncoder E;
    const Bytes B;
    for( const char c : T ) {
     M.encode( std::uint32_t( static_cast< unsigned char >( c ) ) , E );
     M.update( std::uint32_t( static_cast< unsigned char >( c ) ) );
     }
    return( double( B.total() ) / double( T.size() ) );
    } ,
   []( std::size_t ) { return( 1.0 ); } , 0.25 );
 }

// chapters 22 and 23: the directory of the rank of RankSelect, a constant
// 25 % of the bits; Elias-Fano in n ( 2 + ceil( log2( u / n ) ) ) bits
// plus o( n ); the B-tree on blocks, O( log_B n ) blocks read and written
// per insertion
ADS_TEST( "ch22" )
{
 for( const std::size_t n :
      { std::size_t( 1 ) << 16 , std::size_t( 1 ) << 22 } ) {
  BitVector B( n );
  std::mt19937_64 g( 4 );
  for( std::size_t i = 0 ; i < n ; ++i )
   B.set( i , g() & 1 );
  const RankSelect A( B );
  const RankSelect R( std::move( B ) , RankSelect::Selects::NONE );
  const double d = double( R.directoryBits() ) / double( n );
  std::cout << "COUNT RankSelect directory / n, rank " << d
	    << ", with both selects "
	    << double( A.directoryBits() ) / double( n ) << std::endl;
  CHECK( d <= 0.26 );
  auto W = words( n / 16 , unsigned( n ) );
  for( auto & w : W )
   w >>= 24;
  std::sort( W.begin() , W.end() );
  const EliasFano E( W );
  const double m = double( W.size() ) ,
	       b = m * ( 2 + std::ceil( lg( double( W.back() + 1 ) / m ) ) );
  std::cout << "COUNT EliasFano bits / bound " << double( E.sizeInBits() ) / b
	    << std::endl;
  CHECK( double( E.sizeInBits() ) <= 1.15 * b );
  }
 grows(
   "BlockBTree I/Os per insertion, B = 64" , { 4096 , 1 << 18 } ,
   []( std::size_t n ) {
    BlockBTree< std::uint64_t > T( 64 );
    for( const auto k : permutation( n , 6 ) )
     T.insert( k );
    return( T.reads() + T.writes() );
    } ,
   []( std::size_t n ) {
    return( double( n ) * std::log( double( n ) ) / std::log( 64.0 ) );
    } ,
   0.5 );
 }

// chapter 25: the semisort in O( n ) comparisons of keys expected with a
// hash that does not mix, as std::hash of an integer (the identity, whose
// top bits put all the keys in one run, which a scan per key regrouped
// before the hash was mixed: Theta( n^2 )); the parallel sort in
// O( n log n ) comparisons, and in
// O( n log k ) on k distinct keys, from 2^20 items, where its splitters are
// 256 (below, their number grows with n, and so do the comparisons per
// item, 5 at 2^16 and 9 at 2^20 for 4 distinct keys)
ADS_TEST( "ch25" )
{
 ThreadPool pool( 4 );
 grows(
   "semisort comparisons, a hash that does not mix" , { 1 << 11 , 1 << 14 } ,
   [ & ]( std::size_t n ) {
    std::vector< Key > A( n );
    for( std::size_t i = 0 ; i < n ; ++i )
     A[ i ].v = i % ( n / 2 );  // two items per key
    std::mt19937 g( 9 );
    std::shuffle( A.begin() , A.end() , g );
    return( comparisons( [ & ] {
     semisort( pool , A , []( const Key & k ) { return( k ); } , KeyHash() );
     } ) );
    } ,
   []( std::size_t n ) { return( double( n ) ); } , 0.25 );
 grows(
   "parallel sort comparisons" , { 1 << 16 , 1 << 20 } ,
   [ & ]( std::size_t n ) {
    auto A = words( n , unsigned( n ) );
    return( comparisons( [ & ] { ADS::sort( pool , A , Less() ); } ) );
    } ,
   []( std::size_t n ) { return( double( n ) * lg( double( n ) ) ); } );
 grows(
   "parallel sort comparisons, k = 4" , { 1 << 20 , 1 << 22 } ,
   [ & ]( std::size_t n ) {
    auto A = words( n , unsigned( n ) );
    for( auto & a : A )
     a %= 4;
    return( comparisons( [ & ] { ADS::sort( pool , A , Less() ); } ) );
    } ,
   []( std::size_t n ) { return( 2.0 * double( n ) ); } , 0.1 );
 }

/*--------------------------------------------------------------------------*/
/*-------------------------------- MAIN ------------------------------------*/
/*--------------------------------------------------------------------------*/

int main( int argc , char ** argv )
{
 return( ADS::test::main( argc , argv ) );
 }

/*--------------------------------------------------------------------------*/
/*------------------------ End File complexity.cpp -------------------------*/
/*--------------------------------------------------------------------------*/
