/*--------------------------------------------------------------------------*/
/*----------------------- File engineered_parallel.h -----------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * The tests of engineered_parallel that run on every executor, shared by
 * the units of the program, one per family of executors: Sequential and
 * the pools of ADS [see engineered_parallel.cpp], OpenMP, FastFlow, oneTBB,
 * the parallel algorithms of the library, stdexec, Taskflow and Kokkos
 * [see engineered_parallel_<family>.cpp]. A unit defines ADS_EP_FAMILY
 * before it includes this header, and its onEach() makes the call on the
 * executors of its family alone; a test is the run of its parts, one for
 * each unit compiled with the runtime of its family, in the order of the
 * families, each part on its own data (the same seeds), so that no unit
 * compiles the tests on all the executors at once; the tests of stdexec,
 * whose unit would take the most memory, are dealt to three units, one per
 * slice [see ADS_EP_SLICES].
 *
 * \author Donato Meoli \n
 *         Dipartimento di Informatica \n
 *         Università di Pisa \n
 *
 * \copyright &copy; by Donato Meoli
 */
/*--------------------------------------------------------------------------*/
/*----------------------------- DEFINITIONS --------------------------------*/
/*--------------------------------------------------------------------------*/

#ifndef __ADS_engineered_parallel
 #define __ADS_engineered_parallel
/* self-identification: #endif constant */

/*--------------------------------------------------------------------------*/
/*------------------------------ INCLUDES ----------------------------------*/
/*--------------------------------------------------------------------------*/

#define ADS_RANKSELECT_CHUNK 2
#define ADS_COMPACT_CHUNK 1
#define ADS_WAVELET_SLICE 64

#include "ADSTest.h"
#include "InteropExecutors.h"
#include "ThrowingTypes.h"

#include "ADS/parallel/Executor.h"
#include "ADS/parallel/FastFlowExecutor.h"
#include "ADS/concurrent/ConcurrentUnionFind.h"
#include "ADS/concurrent/WorkStealingDeque.h"
#include "ADS/graph/ArrayGraph.h"
#include "ADS/graph/ListGraph.h"
#include "ADS/graph/ShortestPaths.h"
#include "ADS/graph/StaticGraph.h"
#include "ADS/numeric/CsrMatrix.h"
#include "ADS/numeric/DenseMatrix.h"
#include "ADS/numeric/SellMatrix.h"
#include "ADS/parallel/OpenMPExecutor.h"
#include "ADS/parallel/ParallelGraph.h"
#include "ADS/parallel/ParallelMerge.h"
#include "ADS/parallel/ParallelNumeric.h"
#include "ADS/parallel/ParallelPrimitives.h"
#include "ADS/parallel/ParallelShortestPaths.h"
#include "ADS/parallel/ParallelSort.h"
#include "ADS/parallel/ParallelText.h"
#include "ADS/parallel/Scratch.h"
#include "ADS/search/PackedMemoryArray.h"
#include "ADS/string/SuffixArray.h"
#include "ADS/succinct/CompactRankSelect.h"
#include "ADS/succinct/EliasFano.h"
#include "ADS/succinct/HuffmanWaveletTree.h"
#include "ADS/succinct/RankSelect.h"
#include "ADS/succinct/TinyRankSelect.h"
#include "ADS/succinct/WaveletMatrix.h"
#include "ADS/parallel/TBBExecutor.h"
#include "ADS/parallel/ThreadPool.h"

#include <algorithm>
#include <array>
#include <bit>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <functional>
#include <span>
#include <tuple>
#include <limits>
#include <map>
#include <new>
#include <numeric>
#include <queue>
#include <random>
#include <set>
#include <stdexcept>
#include <string>
#include <thread>
#include <utility>
#include <vector>

/*--------------------------------------------------------------------------*/
/*------------------------------- MACROS -----------------------------------*/
/*--------------------------------------------------------------------------*/

/// the families of the executors, one unit of the program each, whose
/// parts of the tests run in this order
#define ADS_EP_POOLS 0
#define ADS_EP_OPENMP 1
#define ADS_EP_FASTFLOW 2
#define ADS_EP_TBB 3
#define ADS_EP_STDPAR 4
#define ADS_EP_STDEXEC 5
#define ADS_EP_TASKFLOW 6
#define ADS_EP_KOKKOS 7
#define ADS_EP_FAMILIES 8

#if ! defined( ADS_EP_FAMILY )
 #error "engineered_parallel.h: define ADS_EP_FAMILY before including it"
#endif

/// the slice of the tests of the unit, ADS_EP_SLICE of ADS_EP_SLICES: a
/// test is in the slice of its __COUNTER__ modulo ADS_EP_SLICES, so that
/// the tests of a family whose unit would take too much memory to compile
/// are dealt to several units, one per slice; all of them by default
#if ! defined( ADS_EP_SLICES )
 #define ADS_EP_SLICE 0
 #define ADS_EP_SLICES 1
#endif

/// defines and registers the part of the test of the given name that runs
/// on the executors of the family of the unit, compiled only in the unit of
/// its slice
#define ADS_EACH_TEST( name )                                                 \
 template< int >                                                              \
 struct ADS_CAT( ads_part_, __LINE__ )                                        \
 {                                                                            \
  static void run( void );                                                    \
 };                                                                           \
 const RegisterPart< ADS_CAT( ads_part_, __LINE__ ), __COUNTER__ > ADS_CAT(   \
   ads_preg_, __LINE__ )( name );                                             \
 template< int AdsPart >                                                      \
 void ADS_CAT( ads_part_, __LINE__ )< AdsPart >::run( void )

/*--------------------------------------------------------------------------*/
/*------------------------------- USING ------------------------------------*/
/*--------------------------------------------------------------------------*/

using namespace ADS;

/*--------------------------------------------------------------------------*/
/*------------------------------ FUNCTIONS ---------------------------------*/
/*--------------------------------------------------------------------------*/

namespace ADS::test
{

/// the parts of the tests that run on every executor, by name, one for
/// each family, null where the unit of the family has none
inline std::map< std::string ,
		 std::array< void ( * )( void ) , ADS_EP_FAMILIES > > &
parts( void )
{
 static std::map< std::string ,
		  std::array< void ( * )( void ) , ADS_EP_FAMILIES > >
   p;
 return( p );
 }

/// registers the part of a test of a family, and the test as the run of
/// all its parts in the order of the families
inline void addPart( const char * name , int family , void ( *f )( void ) )
{
 parts()[ name ][ family ] = f;
 registry()[ name ] = [ n = std::string( name ) ] {
  for( const auto g : parts()[ n ] )
   if( g )
    g();
  };
 }

/// the marks of the units of the families but the pools, each defined by
/// its unit where the runtime of the family is compiled in, and read there
/// by the unit of the pools, so that the program does not link without one
/// of them [see engineered_parallel.cpp]
extern const bool kUnitOpenMP , kUnitFastFlow , kUnitTBB , kUnitStdPar ,
  kUnitStdexec , kUnitStdexec2 , kUnitStdexec3 , kUnitTaskflow , kUnitKokkos;

}  // end( namespace ADS::test )

namespace
{

/// true in the unit of the pools, which alone runs the steps of a test
/// that are not on every executor
constexpr bool kPoolsUnit = ADS_EP_FAMILY == ADS_EP_POOLS;

/// registers P< 0 >::run(), the part of the I-th test of this header, if
/// the slice of the unit holds it [see ADS_EP_SLICES], which alone then
/// instantiates it, and so compiles it
template< template< int > class P , int I >
struct RegisterPart
{
 explicit RegisterPart( const char * name ) {
  if constexpr( I % ADS_EP_SLICES == ADS_EP_SLICE )
   test::addPart( name , ADS_EP_FAMILY , &P< 0 >::run );
  else
   ( void )name;
  }
 };

/// f( ex ) on each executor of the family of the unit: Sequential, pools
/// of 1, 2, 3 and 8 threads, a pool whose workers sleep at once and one
/// whose budget is drawn from 0 to 1 ms; OpenMP, alone and inside a region;
/// FastFlow; oneTBB, alone and on the arenas of the program; the parallel
/// algorithms of the library, stdexec, Taskflow or Kokkos [see
/// InteropExecutors.h]
template< class F >
void onEach( [[maybe_unused]] F && f )
{
#if ADS_EP_FAMILY == ADS_EP_POOLS
 Sequential s;
 f( s );
 for( std::size_t p : { 1 , 2 , 3 , 8 } ) {
  ThreadPool pool( p );
  f( pool );
  }
 {
  ThreadPool lazy( 4 , 0 , 0 );  // workers that sleep at once
  f( lazy );
  }
 {
  ThreadPool brief( 4 , 0 , 1000000 );  // a budget from 0 to 1 ms
  f( brief );
  }
#elif ADS_EP_FAMILY == ADS_EP_OPENMP
 #if defined( _OPENMP )
 OpenMPExecutor omp( 4 );
 f( omp );
 #endif
 test::onOpenMPTeam( f );
#elif ADS_EP_FAMILY == ADS_EP_FASTFLOW
 #if defined( ADS_WITH_FASTFLOW )
 FastFlowExecutor ff( 3 , false );
 f( ff );
 #endif
#elif ADS_EP_FAMILY == ADS_EP_TBB
 #if defined( ADS_WITH_TBB )
 TBBExecutor tbb( 4 );
 f( tbb );
 #endif
 test::onTBBArenas( f );
#elif ADS_EP_FAMILY == ADS_EP_STDPAR
 test::onStdPar( f );
#elif ADS_EP_FAMILY == ADS_EP_STDEXEC
 test::onStdexec( f );
#elif ADS_EP_FAMILY == ADS_EP_TASKFLOW
 test::onTaskflow( f );
#elif ADS_EP_FAMILY == ADS_EP_KOKKOS
 test::onKokkos( f );
#endif
 }


/// the number of Fibonacci by the fork and join of its recursion
template< class E >
std::uint64_t fib( E & ex , int n )
{
 if( n < 2 )
  return( std::uint64_t( n ) );
 if( n < 12 )
  return( fib( ex , n - 1 ) + fib( ex , n - 2 ) );
 std::uint64_t a = 0 , b = 0;
 parallelInvoke(
   ex , [ & ] { a = fib( ex , n - 1 ); } , [ & ] { b = fib( ex , n - 2 ); } );
 return( a + b );
 }

/// a record with a key and the position it came from, to check stability
struct Rec
{
 std::uint32_t key;
 std::uint32_t pos;
 bool operator==( const Rec & ) const = default;
 };

struct ByKey
{
 bool operator()( const Rec & a , const Rec & b ) const {
  return( a.key < b.key );
  }
 };

}  // end( namespace )

/*--------------------------------------------------------------------------*/
/*-------------------------------- TESTS -----------------------------------*/
/*--------------------------------------------------------------------------*/

namespace
{

// the executors: no call, one call, fewer calls than threads, each call
// once, nested jobs on all the threads, the fork and join of a recursion,
// an exception thrown by one call (and the executor still works after
// it), two threads outside a pool calling it at once
ADS_EACH_TEST( "parallel-executors" )
{
 onEach( []( auto & ex ) {
  int calls = 0;
  ex.bulk( 0 , [ & ]( std::size_t ) { ++calls; } );
  CHECK( calls == 0 );
  ex.bulk( 1 , [ & ]( std::size_t i ) { calls += int( i ) + 1; } );
  CHECK( calls == 1 );
  for( std::size_t n : { 2 , 3 , 7 , 100 , 5000 } ) {
   std::vector< std::atomic< int > > hit( n );
   ex.bulk( n , [ & ]( std::size_t i ) {
    hit[ i ].fetch_add( 1 , std::memory_order_relaxed );
    } );
   CHECK( std::all_of( hit.begin() , hit.end() ,
		       []( auto & h ) { return( h.load() == 1 ); } ) );
   }
  // nested: 20 x 30 calls
  std::vector< std::atomic< int > > grid( 600 );
  ex.bulk( 20 , [ & ]( std::size_t i ) {
   ex.bulk( 30 , [ & ]( std::size_t j ) {
    grid[ 30 * i + j ].fetch_add( 1 , std::memory_order_relaxed );
    } );
   } );
  CHECK( std::all_of( grid.begin() , grid.end() ,
		      []( auto & h ) { return( h.load() == 1 ); } ) );
  CHECK( fib( ex , 25 ) == 75025 );
  // an exception: thrown again, then the executor still runs jobs
  bool thrown = false;
  try {
   parallelFor(
     ex , 0 , 10000 ,
     [ & ]( std::size_t i ) {
      if( i == 7777 )
       throw( std::runtime_error( "x" ) );
      } ,
     10 );
   }
  catch( const std::runtime_error & ) {
   thrown = true;
   }
  CHECK( thrown );
  thrown = false;
  try {
   parallelInvoke( ex , [] { } , [] { throw( std::logic_error( "y" ) ); } );
   }
  catch( const std::logic_error & ) {
   thrown = true;
   }
  CHECK( thrown );
  std::atomic< int > after{ 0 };
  ex.bulk( 50 , [ & ]( std::size_t ) { after.fetch_add( 1 ); } );
  CHECK( after.load() == 50 );
  } );
 // two threads outside the pool at once: one at a time takes the place
 // of the caller, in the unit of the pools
 if constexpr( kPoolsUnit ) {
  ThreadPool pool( 4 );
  std::atomic< long > sum{ 0 };
  auto user = [ & ] {
   for( int k = 0 ; k < 50 ; ++k )
    pool.bulk( 64 , [ & ]( std::size_t i ) {
     sum.fetch_add( long( i ) , std::memory_order_relaxed );
     } );
   };
  std::thread a( user ) , b( user );
  a.join();
  b.join();
  CHECK( sum.load() == 2 * 50 * ( 63 * 64 / 2 ) );
  }
 }

// the loops, the reductions and the scans: empty, one item, fewer items
// than threads, sizes around the tiles; the reduction of doubles equal on
// every executor (the blocks do not depend on the threads); the scans with
// an operation that does not commute (the composition of the affine maps
// x -> a x + b modulo a prime), in place and not, inclusive and exclusive
ADS_EACH_TEST( "parallel-patterns" )
{
 std::mt19937_64 g( 7 );
 std::vector< double > D( 300001 );
 for( auto & x : D )
  x = std::ldexp( double( g() >> 11 ) , int( g() % 40 ) - 20 );
 Sequential seq;
 const double ref = parallelReduce(
   seq , 0 , D.size() , 0.0 ,
   [ & ]( std::size_t lo , std::size_t hi ) {
    double s = 0;
    for( std::size_t i = lo ; i < hi ; ++i )
     s += D[ i ];
    return( s );
    } ,
   std::plus<>() );
 using Affine = std::pair< std::uint64_t , std::uint64_t >;
 constexpr std::uint64_t P = 1000000007;
 auto compose = []( const Affine & f , const Affine & h ) {
  // h after f: x -> h.a ( f.a x + f.b ) + h.b
  return(
    Affine( h.first * f.first % P , ( h.first * f.second + h.second ) % P ) );
  };
 onEach( [ & ]( auto & ex ) {
  for( std::size_t n : { std::size_t( 0 ) , std::size_t( 1 ) ,
			 std::size_t( 3 ) ,
			 std::size_t( 1000 ) , std::size_t( 4095 ) ,
			 std::size_t( 4096 ) , std::size_t( 4097 ) ,
			 std::size_t( 100000 ) , std::size_t( 262145 ) } ) {
   std::vector< std::uint64_t > A( n );
   for( auto & x : A )
    x = g() % 1000;
   // the loop and the blocks
   std::vector< std::uint64_t > B( n , 0 );
   parallelFor( ex , 0 , n , [ & ]( std::size_t i ) { B[ i ] = 2 * A[ i ]; } ,
		7 );
   bool ok = true;
   for( std::size_t i = 0 ; i < n ; ++i )
    ok = ok && ( B[ i ] == 2 * A[ i ] );
   CHECK( ok );
   std::vector< std::atomic< int > > seen( n );
   parallelForBlocks(
     ex , 0 , n ,
     [ & ]( std::size_t lo , std::size_t hi ) {
      for( std::size_t i = lo ; i < hi ; ++i )
       seen[ i ].fetch_add( 1 );
      } ,
     1 );
   CHECK( std::all_of( seen.begin() , seen.end() ,
		       []( auto & h ) { return( h.load() == 1 ); } ) );
   // the reduction
   const std::uint64_t s = parallelReduce(
     ex , 0 , n , std::uint64_t( 5 ) ,
     [ & ]( std::size_t lo , std::size_t hi ) {
      return( std::accumulate( A.begin() + std::ptrdiff_t( lo ) ,
				A.begin() + std::ptrdiff_t( hi ) ,
				std::uint64_t( 0 ) ) );
      } ,
     std::plus<>() , 3 );
   CHECK( s == std::accumulate( A.begin() , A.end() , std::uint64_t( 5 ) ) );
   // the scans of integers, in place and not
   std::vector< std::uint64_t > In( n ) , Ex( n ) , C = A;
   std::inclusive_scan( A.begin() , A.end() , In.begin() , std::plus<>() ,
			std::uint64_t( 9 ) );
   std::exclusive_scan( A.begin() , A.end() , Ex.begin() ,
			std::uint64_t( 9 ) );
   const std::uint64_t t =
     parallelInclusiveScan( ex , C.begin() , n , C.begin() ,
			    std::uint64_t( 9 ) );
   CHECK( ( C == In ) && ( t == ( n ? In.back() : 9 ) ) );
   std::vector< std::uint64_t > E( n );
   const std::uint64_t u =
     parallelExclusiveScan( ex , A.begin() , n , E.begin() ,
			    std::uint64_t( 9 ) );
   CHECK( ( E == Ex ) && ( u == ( n ? In.back() : 9 ) ) );
   // the scan of the affine maps, which do not commute
   std::vector< Affine > M( n ) , R( n ) , S( n );
   for( auto & m : M )
    m = Affine( g() % P , g() % P );
   const Affine id( 1 , 0 );
   Affine run = id;
   for( std::size_t i = 0 ; i < n ; ++i )
    R[ i ] = run = compose( run , M[ i ] );
   parallelInclusiveScan( ex , M.begin() , n , S.begin() , id , compose );
   CHECK( S == R );
   }
  // the same sum of doubles on every executor
  const double s = parallelReduce(
    ex , 0 , D.size() , 0.0 ,
    [ & ]( std::size_t lo , std::size_t hi ) {
     double r = 0;
     for( std::size_t i = lo ; i < hi ; ++i )
      r += D[ i ];
     return( r );
     } ,
    std::plus<>() );
  CHECK( s == ref );
  } );
 }

// the fine partition of the default loops: up to 4096 blocks of at least
// the grain, never depending on the threads; the calls of a job of the pool
// claimed by runs of consecutive calls, at most 4 p ( ln( n / ( 4 p ) ) + 2
// ) of them for n calls on p threads, each call made once, an exception
// still stopping the claims; the tree of two levels of the reduction,
// whose grouping a non-associative operation shows: the groups of 64
// blocks folded from their first, then the groups folded from id, the same
// on every executor
ADS_EACH_TEST( "parallel-blocks-runs" )
{
 CHECK( kBlocks == 4096 );
 CHECK( blocksOf( 0 , 10000000 ).first == 4096 );
 CHECK( blocksOf( 0 , 4096 * kGrain ) ==
	std::make_pair( std::size_t( 4096 ) , kGrain ) );
 CHECK( blocksOf( 0 , 100 * kGrain + 1 ).first == 101 );
 for( const std::size_t p : { 2 , 8 } ) {
  ThreadPool pool( p );
  const std::size_t n = 100000;
  std::vector< std::thread::id > who( n );
  std::vector< std::atomic< int > > made( n );
  pool.bulk( n , [ & ]( std::size_t i ) {
   who[ i ] = std::this_thread::get_id();
   made[ i ].fetch_add( 1 , std::memory_order_relaxed );
   } );
  std::size_t runs = 1;
  for( std::size_t i = 1 ; i < n ; ++i )
   runs += who[ i ] != who[ i - 1 ];
  const double bound = 4.0 * double( p ) *
		       ( std::log( double( n ) / ( 4.0 * double( p ) ) ) + 2 );
  CHECK( double( runs ) <= bound );
  CHECK( std::all_of( made.begin() , made.end() ,
		      []( auto & h ) { return( h.load() == 1 ); } ) );
  std::atomic< std::size_t > after{ 0 };
  CHECK_THROWS( pool.bulk( n ,
			   [ & ]( std::size_t i ) {
			    if( i == 0 )
			     throw( std::runtime_error( "call" ) );
			    after.fetch_add( 1 , std::memory_order_relaxed );
			    } ) ,
		std::runtime_error );
  CHECK( after.load() < n - 1 );
  }
 // the grouping of the reduction of b blocks of one index each
 auto grouped = []( std::size_t b ) {
  auto cat = []( const std::string & a , const std::string & c ) {
   return( "(" + a + c + ")" );
   };
  std::vector< std::string > part( b );
  for( std::size_t i = 0 ; i < b ; ++i )
   part[ i ] = std::to_string( i ) + ",";
  std::string r = "id,";
  if( b <= 64 ) {
   for( auto & x : part )
    r = cat( r , x );
   return( r );
   }
  for( std::size_t f = 0 ; f < b ; f += 64 ) {
   std::string g = part[ f ];
   for( std::size_t i = f + 1 ; i < std::min( b , f + 64 ) ; ++i )
    g = cat( g , part[ i ] );
   r = cat( r , g );
   }
  return( r );
  };
 onEach( [ & ]( auto & ex ) {
  for( const std::size_t b : { std::size_t( 1 ) , std::size_t( 64 ) ,
			       std::size_t( 65 ) , std::size_t( 200 ) } ) {
   const std::string r = parallelReduce(
     ex , 0 , b , std::string( "id," ) ,
     []( std::size_t lo , std::size_t ) {
      return( std::to_string( lo ) + "," );
      } ,
     []( const std::string & a , const std::string & c ) {
      return( "(" + a + c + ")" );
      } ,
     1 , b );
   CHECK( r == grouped( b ) );
   }
  } );
 }

/// a sum of doubles declared exactly associative
struct DeclaredExact
{
 static constexpr bool exact_associative = true;
 double operator()( double a , double b ) const { return( a + b ); }
 };

/// a sum of integers declared not exactly associative
struct DeclaredInexact
{
 static constexpr bool exact_associative = false;
 int operator()( int a , int b ) const { return( a + b ); }
 };

// the scans of doubles, an operation associative only up to rounding,
// chained: 100 scans of 300000 doubles of very different magnitudes, inclusive
// and exclusive, in place and not, give on each executor the values of
// Sequential bit for bit; the scans of integers and of the affine maps keep
// the look-back; the trait of the exactness
ADS_EACH_TEST( "parallel-scan-doubles" )
{
 static_assert( exact_associative_v< std::plus<> , std::uint64_t > );
 static_assert( exact_associative_v< std::plus<> , int > );
 static_assert( ! exact_associative_v< std::plus<> , double > );
 static_assert( ! exact_associative_v< std::plus<> , float > );
 static_assert( ! exact_associative_v< std::plus<> ,
				       std::pair< int , int > > );
 static_assert( exact_associative_v< DeclaredExact , double > );
 static_assert( ! exact_associative_v< DeclaredInexact , int > );
 const std::size_t n =
   ADS::test::scaled( std::size_t( 300000 ) , std::size_t( 40000 ) );
 std::mt19937_64 g( 11 );
 std::vector< double > D( n );
 for( auto & x : D )
  x = std::ldexp( double( g() >> 11 ) , int( g() % 60 ) - 30 ) *
      ( ( g() & 1 ) ? 1.0 : -1.0 );
 Sequential seq;
 std::vector< double > refIn( n ) , refEx( n );
 const double tIn =
   parallelInclusiveScan( seq , D.begin() , n , refIn.begin() , 0.5 );
 const double tEx =
   parallelExclusiveScan( seq , D.begin() , n , refEx.begin() , 0.5 );
 CHECK( std::memcmp( &tIn , &tEx , sizeof( double ) ) == 0 );
 auto same = []( const std::vector< double > & a ,
		 const std::vector< double > & b ) {
  return( std::memcmp( a.data() , b.data() , a.size() * sizeof( double ) ) ==
	   0 );
  };
 onEach( [ & ]( auto & ex ) {
  const int rounds =
    ex.concurrency() > 1 ? int( ADS::test::scaled( 100 , 10 ) ) : 1;
  bool ok = true;
  std::vector< double > Y( n ) , Z;
  for( int r = 0 ; r < rounds ; ++r ) {
   const double t = parallelInclusiveScan( ex , D.begin() , n , Y.begin() ,
					   0.5 );
   ok = ok && same( Y , refIn ) &&
	( std::memcmp( &t , &tIn , sizeof( double ) ) == 0 );
   Z = D;
   const double u = parallelExclusiveScan( ex , Z.begin() , n , Z.begin() ,
					   0.5 );
   ok = ok && same( Z , refEx ) &&
	( std::memcmp( &u , &tEx , sizeof( double ) ) == 0 );
   }
  CHECK( ok );
  } );
 }

// the parallel sorts against std::sort and std::stable_sort: sizes below,
// at and above kParallelSort; integers, doubles with -0 and +0, doubles of
// few values with one of -0 and +0 (counted by the stable sort), strings,
// records by key (stability); random keys, all equal, two values, few
// distinct (the buckets of equality), sorted, reversed, strictly reversed
// with ties (which the stable sort may not reverse), organ pipe, skewed
// (a power law: one bucket of the radix holds most items), the extremes
// of the type, a few runs with ties (merged, stably), runs up and down,
// few keys with a rare one that the sample misses, and a heavy key, a
// bucket of equality larger than the others, with a large bucket at the
// end of the range after it
ADS_EACH_TEST( "parallel-sort" )
{
 std::mt19937_64 g( 11 );
 const std::size_t K = kParallelSort;
 const std::vector< std::size_t > sizes = {
  0 ,     1 ,          2 ,
  100 ,   K - 1 ,      K ,
  K + 1 , 3 * K + 17 , test::scaled< std::size_t >( 200000 , 2 * K + 5 )
  };
 auto keys = [ & ]( int pattern , std::size_t n ) {
  std::vector< std::uint64_t > k( n );
  for( std::size_t i = 0 ; i < n ; ++i )
   switch( pattern ) {
    case( 0 ):
     k[ i ] = g();
     break;
    case( 1 ):
     k[ i ] = 42;
     break;
    case( 2 ):
     k[ i ] = g() & 1 ? std::numeric_limits< std::uint64_t >::max() : 0;
     break;
    case( 3 ):
     k[ i ] = g() % 16;
     break;
    case( 4 ):
     k[ i ] = i;
     break;
    case( 5 ):
     k[ i ] = n - i;
     break;
    case( 6 ):
     k[ i ] = ( n - i ) / 3;
     break;
    case( 7 ):
     k[ i ] = std::min( i , n - 1 - i );
     break;
    case( 8 ):
     k[ i ] =
       std::uint64_t( std::pow( double( g() % 1000000 + 1 ) , -2.0 ) * 1e18 );
     break;
    case( 9 ):
     k[ i ] = g() % 3 ? std::uint64_t( 1 ) << 63 : g();
     break;
    case( 10 ):  // 5 non-decreasing runs, ties
     k[ i ] = std::uint64_t( ( i % ( n / 5 + 1 ) ) / 7 ) << 40;
     break;
    case( 11 ):  // few keys, and a rare one
     k[ i ] = ( i % 50000 == 49999 ) ? 1000 : g() % 16;
     break;      // far off
    case( 13 ):  // a heavy key, a large bucket at the end of the range of
		 // the sample, and a rare key below it
     k[ i ] = i % 50000 == 777 ? 0
	      : i % 10 < 5     ? 100
	      : i % 10 < 8     ? 50
			       : 50 + g() % 200;
     break;
    default: {  // 6 runs, up and down in turn
     const std::size_t r = i / ( n / 6 + 1 ) , o = i % ( n / 6 + 1 );
     k[ i ] = std::uint64_t( ( r % 2 ? n - o : o ) + r * 3 ) << 40;
     }
    }
  return( k );
  };
 onEach( [ & ]( auto & ex ) {
  for( std::size_t n : sizes )
   for( int pattern = 0 ; pattern < 14 ; ++pattern ) {
    const auto k = keys( pattern , n );
    // 64-bit integers, signed and not
    {
     std::vector< std::uint64_t > A = k , B = k;
     ADS::sort( ex , A );
     std::sort( B.begin() , B.end() );
     CHECK( A == B );
     std::vector< std::int64_t > S( n ) , T;
     for( std::size_t i = 0 ; i < n ; ++i )
      S[ i ] = std::int64_t( k[ i ] );
     T = S;
     ADS::stableSort( ex , S );
     std::sort( T.begin() , T.end() );
     CHECK( S == T );
     }
    // doubles with -0 and +0 among them: the stable sort keeps their
    // order, that of the pairs ( item , index ) sorted (not that of
    // std::stable_sort, which in libc++ sorts the parts of 1024 to 32768
    // doubles by a radix sort that puts -0 before +0)
    {
     std::vector< double > A( n );
     for( std::size_t i = 0 ; i < n ; ++i )
      A[ i ] = ( k[ i ] % 5 == 0 ) ? ( i % 2 ? -0.0 : 0.0 )
				   : double( std::int64_t( k[ i ] ) ) / 7;
     std::vector< double > C = A , D = A , A0 = A;
     std::vector< std::size_t > ix( n );
     std::iota( ix.begin() , ix.end() , std::size_t( 0 ) );
     std::sort( ix.begin() , ix.end() ,
		[ & ]( std::size_t a , std::size_t b ) {
      return( ( A0[ a ] < A0[ b ] ) ||
	       ( ! ( A0[ b ] < A0[ a ] ) && ( a < b ) ) );
      } );
     ADS::stableSort( ex , A );
     bool same = true;
     for( std::size_t i = 0 ; i < n ; ++i )
      same = same && ( std::bit_cast< std::uint64_t >( A[ i ] ) ==
		       std::bit_cast< std::uint64_t >( A0[ ix[ i ] ] ) );
     CHECK( same );
     ADS::sort( ex , C , std::greater<>() );
     std::sort( D.begin() , D.end() , std::greater<>() );
     CHECK( C == D );
     // the natural order: sorted, and the same bits (-0 and +0 kept)
     std::vector< double > N = A0;
     ADS::sort( ex , N );
     CHECK( std::is_sorted( N.begin() , N.end() ) );
     std::vector< std::uint64_t > bn , ba;
     for( double x : N )
      bn.push_back( std::bit_cast< std::uint64_t >( x ) );
     for( double x : A0 )
      ba.push_back( std::bit_cast< std::uint64_t >( x ) );
     std::sort( bn.begin() , bn.end() );
     std::sort( ba.begin() , ba.end() );
     CHECK( bn == ba );
     }
    // doubles of at most 16 values, one of -0 and +0 among them: the
    // stable sort counts them, the items of a value being equal in all
    // their bits, and equals std::stable_sort bit by bit
    for( const double z : { 0.0 , -0.0 } ) {
     std::vector< double > A( n );
     for( std::size_t i = 0 ; i < n ; ++i )
      A[ i ] = k[ i ] % 16 == 0 ? z : double( k[ i ] % 16 ) - 7.5;
     std::vector< double > B = A;
     ADS::stableSort( ex , A );
     std::stable_sort( B.begin() , B.end() );
     bool same = true;
     for( std::size_t i = 0 ; i < n ; ++i )
      same = same && ( std::bit_cast< std::uint64_t >( A[ i ] ) ==
		       std::bit_cast< std::uint64_t >( B[ i ] ) );
     CHECK( same );
     }
    // records by key: the stable sort equals std::stable_sort, the other
    // has the same keys in order and the same records
    {
     std::vector< Rec > A( n );
     for( std::size_t i = 0 ; i < n ; ++i )
      A[ i ] = Rec{ std::uint32_t( k[ i ] >> 40 ) , std::uint32_t( i ) };
     std::vector< Rec > B = A , C = A;
     ADS::stableSort( ex , A , ByKey() );
     std::stable_sort( B.begin() , B.end() , ByKey() );
     CHECK( A == B );
     ADS::sort( ex , C , ByKey() );
     CHECK( std::is_sorted( C.begin() , C.end() , ByKey() ) );
     std::sort( C.begin() , C.end() , []( const Rec & a , const Rec & b ) {
      return( a.pos < b.pos );
      } );
     bool same = true;
     for( std::size_t i = 0 ; i < n ; ++i )
      same = same && ( C[ i ].pos == i ) &&
	     ( C[ i ].key == std::uint32_t( k[ i ] >> 40 ) );
     CHECK( same );
     }
    // strings, on the smaller sizes
    if( n <= K + 1 ) {
     std::vector< std::string > A( n );
     for( std::size_t i = 0 ; i < n ; ++i )
      A[ i ] = "k" + std::to_string( k[ i ] % 100000 );
     std::vector< std::string > B = A;
     ADS::sort( ex , A );
     std::sort( B.begin() , B.end() );
     CHECK( A == B );
     }
    }
  } );
 }

// the parallel learned sorts against the sequential sort on each
// executor: the sizes around kParallelSort, keys of smooth laws (the
// model taken), few keys and a heavy tail (the model left), the ends of
// the integers, doubles with -0, +0 and the infinities, whose stable sort
// keeps the order of -0 and +0, that of the pairs ( item , index ) sorted
ADS_EACH_TEST( "learned-parallel-sort" )
{
 std::mt19937_64 g( 12 );
 const std::size_t K = kParallelSort;
 auto key = [ & ]( int p , std::size_t i , std::size_t n ) {
  const double u = double( g() >> 11 ) * 0x1p-53;
  switch( p ) {
   case( 0 ):
    return( g() );
   case( 1 ):
    return( std::uint64_t( -std::log( 1 - u ) * 1e12 ) );
   case( 2 ):
    return( g() % 16 );
   case( 3 ):
    return( std::uint64_t( 1e6 / std::pow( 1 - u , 1 / 1.2 ) ) );
   case( 4 ):
    return( ( ( g() % 8 ) << 52 ) + g() % 1000 );
   case( 5 ):
    return( g() % 2 ? std::uint64_t( 7 ) << 40 : g() >> 1 );
   case( 6 ):
    return( std::uint64_t( std::min( i , n - 1 - i ) ) << 20 );
   default: {
    const std::uint64_t r = g() % 4;
    return( r == 0   ? std::uint64_t( 1 ) << 63
	     : r == 1 ? ( std::uint64_t( 1 ) << 63 ) - 1
		      : g() );
    }
   }
  };
 onEach( [ & ]( auto & ex ) {
  for( std::size_t n :
       { std::size_t( 0 ) , std::size_t( 1 ) , std::size_t( 2 ) , K - 1 , K ,
	 K + 1 ,
	 test::scaled< std::size_t >( 200000 , 2 * K + 5 ) } )
   for( int p = 0 ; p < 8 ; ++p ) {
    std::vector< std::uint64_t > k( n );
    for( std::size_t i = 0 ; i < n ; ++i )
     k[ i ] = key( p , i , n );
    {
     std::vector< std::uint64_t > A = k , B = k , C = k;
     learnedSort( ex , A );
     learnedStableSort( ex , B );
     std::sort( C.begin() , C.end() );
     CHECK( ( A == C ) && ( B == C ) );
     std::vector< std::int64_t > S( n );
     for( std::size_t i = 0 ; i < n ; ++i )
      S[ i ] = std::int64_t( k[ i ] );
     std::vector< std::int64_t > T = S;
     learnedSort( ex , S );
     std::sort( T.begin() , T.end() );
     CHECK( S == T );
     std::vector< float > F( n );
     for( std::size_t i = 0 ; i < n ; ++i )
      F[ i ] = float( std::int64_t( k[ i ] ) );
     std::vector< float > G = F;
     learnedSort( ex , F );
     std::sort( G.begin() , G.end() );
     CHECK( F == G );
     }
    {
     constexpr double inf = std::numeric_limits< double >::infinity();
     std::vector< double > A( n );
     for( std::size_t i = 0 ; i < n ; ++i )
      A[ i ] = ( k[ i ] % 5 == 0 )    ? ( i % 2 ? -0.0 : 0.0 )
	       : ( k[ i ] % 97 == 1 ) ? ( i % 2 ? -inf : inf )
	       : p == 0               ? double( std::int64_t( k[ i ] ) ) / 7
				      : double( k[ i ] );
     const std::vector< double > A0 = A;
     std::vector< std::size_t > ix( n );
     std::iota( ix.begin() , ix.end() , std::size_t( 0 ) );
     std::sort( ix.begin() , ix.end() ,
		[ & ]( std::size_t a , std::size_t b ) {
      return( ( A0[ a ] < A0[ b ] ) ||
	       ( ! ( A0[ b ] < A0[ a ] ) && ( a < b ) ) );
      } );
     learnedStableSort( ex , A );
     bool same = true;
     for( std::size_t i = 0 ; i < n ; ++i )
      same = same && ( std::bit_cast< std::uint64_t >( A[ i ] ) ==
		       std::bit_cast< std::uint64_t >( A0[ ix[ i ] ] ) );
     CHECK( same );
     std::vector< double > N = A0;  // sorted, the same bits
     learnedSort( ex , N );
     CHECK( std::is_sorted( N.begin() , N.end() ) );
     std::vector< std::uint64_t > bn , ba;
     for( double x : N )
      bn.push_back( std::bit_cast< std::uint64_t >( x ) );
     for( double x : A0 )
      ba.push_back( std::bit_cast< std::uint64_t >( x ) );
     std::sort( bn.begin() , bn.end() );
     std::sort( ba.begin() , ba.end() );
     CHECK( bn == ba );
     }
    }
  } );
 }

// the parallel merge against the sequential one: no range, empty ranges,
// one range, many short ranges, few long ones with many equal items
// across the ranges (the order of the ranges on ties), records whose
// position tells the range they came from; the splits sum to their rank
ADS_EACH_TEST( "parallel-merge" )
{
 std::mt19937_64 g( 3 );
 onEach( [ & ]( auto & ex ) {
  for( const auto & shape :
       std::vector< std::pair< std::size_t , std::size_t > >{ { 0 , 0 } ,
							     { 1 , 0 } ,
							     { 1 , 100000 } ,
							     { 5 , 0 } ,
							     { 2 , 40000 } ,
							     { 7 , 30000 } ,
							     { 64 , 3000 } ,
							     { 3 ,
							       70000 } } ) {
   const std::size_t k = shape.first , len = shape.second;
   for( std::uint32_t mod : { 4u , 1000000u } ) {
    std::vector< std::vector< Rec > > S( k );
    std::size_t N = 0;
    for( std::size_t i = 0 ; i < k ; ++i ) {
     const std::size_t m = len ? g() % ( 2 * len ) : 0;
     for( std::size_t j = 0 ; j < m ; ++j )
      S[ i ].push_back(
	Rec{ std::uint32_t( g() % mod ) , std::uint32_t( i ) } );
     std::sort( S[ i ].begin() , S[ i ].end() , ByKey() );
     N += m;
     }
    std::vector< std::pair< Rec * , Rec * > > R;
    for( auto & v : S )
     R.emplace_back( v.data() , v.data() + v.size() );
    std::vector< Rec > A( N ) , B( N );
    multiwayMerge( R , A.begin() , ByKey() );
    CHECK( multiwayMerge( ex , R , B.begin() , ByKey() ) == B.end() );
    CHECK( A == B );
    for( std::size_t r : { std::size_t( 0 ) , N / 3 , N } ) {
     const auto s = multisequenceSplit( R , r , ByKey() );
     CHECK( std::accumulate( s.begin() , s.end() , std::size_t( 0 ) ) == r );
     }
    }
   }
  } );
 }

// the batches of the packed memory arrays on every executor against the
// same batches on the calling thread and against std::set: a set of 2^16
// keys and one of 2^20 (where the batches between 64 keys and n / 8 run the
// three phases over many blocks), batches at random, sorted, clustered
// (most of them in one leaf, which overflows by much) and of removals that
// empty whole runs of leaves, with the same counts, the same keys and an
// array in order after each one
template< class P >
void checkParallelPMA( void )
{
 for( const std::size_t n :
      { std::size_t( 1 ) << 16 ,
	std::size_t( test::scaled( 1 << 20 , 1 << 17 ) ) } ) {
  std::mt19937_64 g( 51 );
  std::vector< std::uint64_t > S( n );
  for( auto & x : S )
   x = g() % ( std::uint64_t( 1 ) << 44 );
  // the batches, the same on every executor
  std::vector< std::pair< bool , std::vector< std::uint64_t > > > Bs;
  for( int r = 0 ; r < 24 ; ++r ) {
   const std::size_t k = std::size_t( 100 ) << ( r % 7 );
   std::vector< std::uint64_t > B( k );
   const std::uint64_t c = g() % ( std::uint64_t( 1 ) << 44 );
   for( auto & x : B )
    x = r % 4 == 1
	  ? c + g() % 4096
	  : ( r % 4 == 3 ? S[ g() % n ] : g() % ( std::uint64_t( 1 ) << 44 ) );
   if( r % 4 == 2 )
    std::sort( B.begin() , B.end() );
   if( r % 8 == 7 )  // the keys of a run of leaves, out
    B.assign( S.begin() + n / 3 , S.begin() + n / 3 + n / 9 );
   Bs.emplace_back( r % 3 != 2 , std::move( B ) );
   }
  P ref( S );
  std::set< std::uint64_t > s( S.begin() , S.end() );
  std::vector< std::size_t > want;
  std::vector< std::vector< std::uint64_t > > keys;
  for( const auto & [ in , B ] : Bs ) {
   std::size_t w = 0;
   for( const auto x : B )
    w += in ? ( s.insert( x ).second ? 1 : 0 ) : s.erase( x );
   CHECK( ( in ? ref.insertBatch( B ) : ref.eraseBatch( B ) ) == w );
   want.push_back( w );
   std::vector< std::uint64_t > v;
   ref.forEach( [ & ]( std::uint64_t x ) { v.push_back( x ); } );
   CHECK( std::equal( v.begin() , v.end() , s.begin() , s.end() ) );
   keys.push_back( std::move( v ) );
   }
  onEach( [ & ]( auto & ex ) {
   P p( S );
   for( std::size_t i = 0 ; i < Bs.size() ; ++i ) {
    const auto & [ in , B ] = Bs[ i ];
    CHECK( ( in ? p.insertBatch( ex , B ) : p.eraseBatch( ex , B ) ) ==
	   want[ i ] );
    CHECK( p.wellFormed() && ( p.size() == keys[ i ].size() ) );
    std::size_t j = 0;
    bool eq = true;
    p.forEach(
      [ & ]( std::uint64_t x ) { eq = eq && ( x == keys[ i ][ j++ ] ); } );
    CHECK( eq );
    }
   } );
  }
 }

ADS_EACH_TEST( "parallel-packed-memory-array" )
{
 checkParallelPMA< PackedMemoryArray< std::uint64_t > >();
 checkParallelPMA< CompressedPackedMemoryArray< std::uint64_t > >();
 }

// the products of sparse and dense matrices against the sequential ones,
// bit for bit: an empty matrix, a single row, rows of very different
// lengths (one row with half the nonzeros, empty rows), a square random
// matrix; the products of dense matrices, small, square, thin and flat,
// with alpha and beta, by the rows of each thread, bit for bit, and by
// one call of the CBLAS under ADS_WITH_BLAS, whose threads may change the
// order of its sums from a call to the next, so that the dense products
// are then compared within the rounding
ADS_EACH_TEST( "parallel-numeric" )
{
 std::mt19937_64 g( 5 );
 auto value = [ & ] {
  return( double( std::int64_t( g() % 2001 ) - 1000 ) / 7.0 );
  };
 std::vector< CsrMatrix > M;
 M.emplace_back( 0 , 5 );
 for( const auto & dims : std::vector< std::pair< std::size_t ,
						  std::size_t > >{
	{ 1 , 50000 } , { 60000 , 300 } , { 20000 , 20000 } } ) {
  const std::size_t m = dims.first , n = dims.second;
  std::vector< CsrMatrix::Triplet > T;
  for( std::size_t e = 0 ; e < 4 * std::max( m , n ) ; ++e )
   T.emplace_back( g() % m , g() % n , value() );
  if( m > 1000 )  // a row with half of them
   for( std::size_t e = 0 ; e < 4 * std::max( m , n ) ; ++e )
    T.emplace_back( m / 2 , g() % n , value() );
  M.emplace_back( m , n , T );
  }
 std::vector< DenseMatrix< double > > DA , DB;
 for( const auto & d :
      std::vector< std::array< std::size_t , 3 > >{ { 5 , 7 , 3 } ,
						   { 100 , 120 , 90 } ,
						   { 600 , 500 , 400 } ,
						   { 70 , 900 , 300 } ,
						   { 1000 , 64 , 300 } ,
						   { 900 , 700 , 5 } ,
						   { 3 , 800 , 600 } } ) {
  DenseMatrix< double > A( d[ 0 ] , d[ 2 ] ) , B( d[ 2 ] , d[ 1 ] );
  for( std::size_t i = 0 ; i < d[ 0 ] ; ++i )
   for( std::size_t j = 0 ; j < d[ 2 ] ; ++j )
    A( i , j ) = value();
  for( std::size_t i = 0 ; i < d[ 2 ] ; ++i )
   for( std::size_t j = 0 ; j < d[ 1 ] ; ++j )
    B( i , j ) = value();
  DA.push_back( A );
  DB.push_back( B );
  }
 onEach( [ & ]( auto & ex ) {
  for( const auto & A : M ) {
   std::vector< double > x( A.cols() );
   for( auto & v : x )
    v = value();
   CHECK( multiply( ex , A , x ) == A.multiply( x ) );
   if( A.rows() > 0 ) {
    const SellMatrix<> S( A );
    CHECK( multiply( ex , S , x ) == S.multiply( x ) );
    }
   }
  for( std::size_t t = 0 ; t < DA.size() ; ++t ) {
   const auto C = multiply( ex , DA[ t ] , DB[ t ] ) ,
	      D = multiply( DA[ t ] , DB[ t ] );
   // equal, or within the rounding of the sums of k terms on the CBLAS
   auto near = [ & ]( double x , double y ) {
    return( ADS_GEMM_BLAS
	       ? std::abs( x - y ) <=
		   1e-9 * double( DA[ t ].cols() ) * ( 1 + std::abs( y ) )
	       : x == y );
    };
   bool same = true;
   for( std::size_t i = 0 ; i < C.rows() ; ++i )
    for( std::size_t j = 0 ; j < C.cols() ; ++j )
     same = same && near( C( i , j ) , D( i , j ) );
   CHECK( same );
   // alpha and beta on a C already there
   auto X = D , Y = D;
   const std::size_t m = DA[ t ].rows() , n = DB[ t ].cols() ,
		     k = DA[ t ].cols();
   gemm( ex , m , n , k , 0.5 , DA[ t ].data() , k , DB[ t ].data() , n ,
	 -2.0 ,
	 X.data() , n );
   gemm( m , n , k , 0.5 , DA[ t ].data() , k , DB[ t ].data() , n , -2.0 ,
	 Y.data() ,
	 n );
   CHECK( std::equal( X.data() , X.data() + m * n , Y.data() , near ) );
   }
  } );
 }

// the product of a CSR of int and of std::int64_t indices on each executor
// against the sequential product of CsrMatrix, bit for bit, on a matrix
// with a row of half the nonzeros
ADS_EACH_TEST( "parallel-numeric-index" )
{
 std::mt19937_64 g( 11 );
 const std::size_t m = 30000 , n = 5000;
 std::vector< CsrMatrix::Triplet > T;
 for( std::size_t e = 0 ; e < 4 * m ; ++e )
  T.emplace_back( g() % m , g() % n , double( g() % 2001 ) / 7.0 );
 for( std::size_t e = 0 ; e < 4 * m ; ++e )
  T.emplace_back( m / 2 , g() % n , 1.0 );
 const CsrMatrix A( m , n , T );
 const BasicCsrMatrix< double , int > AI( m , n , T );
 const BasicCsrMatrix< double , std::int64_t > AL( m , n , T );
 std::vector< double > x( n );
 for( auto & v : x )
  v = double( g() % 101 ) - 50;
 const auto y = A.multiply( x );
 onEach( [ & ]( auto & ex ) {
  CHECK( multiply( ex , AI , x ) == y );
  CHECK( multiply( ex , AL , x ) == y );
  } );
 }

// the parallel products against the sequential ones, bit for bit (by
// std::memcmp, which tells apart even the zeros of opposite signs), on
// values of 53 random bits, whose products and sums round, so that a term
// contracted into the FMA in one loop and not in the other would show: a
// CSR of rows of very different lengths, of doubles and of floats, and its
// SellMatrix, split by whole rows, and the products of dense matrices of
// doubles and of floats by the loops of gemm() (not under a CBLAS, which
// may change the order of its sums); and mulAdd() equal to std::fma()
// where FP_FAST_FMA says that the processor has it
ADS_EACH_TEST( "parallel-numeric-fma" )
{
 // ( 1 + 2^-30 ) ( 1 - 2^-30 ) = 1 - 2^-60, which a product rounds to 1
 const double a = 1 + std::ldexp( 1.0 , -30 ) ,
   b = 1 - std::ldexp( 1.0 , -30 );
 if constexpr( detail::kFastFma )
  CHECK( detail::mulAdd( a , b , -1.0 ) == -std::ldexp( 1.0 , -60 ) );
 auto same = []( const auto * x , const auto * y , std::size_t k ) {
  return( std::memcmp( x , y , k * sizeof( *x ) ) == 0 );
  };
 std::mt19937_64 g( 23 );
 std::uniform_real_distribution< double > u( -1 , 1 );
 const std::size_t m = 40000 , n = 3000;
 std::vector< CsrMatrix::Triplet > T;
 std::vector< BasicCsrMatrix< float >::Triplet > TF;
 for( std::size_t e = 0 ; e < 8 * m ; ++e ) {
  // a fourth of them in one row
  const std::size_t i = e % 4 == 0 ? m / 3 : g() % m , j = g() % n;
  const double v = u( g );
  T.emplace_back( i , j , v );
  TF.emplace_back( i , j , float( v ) );
  }
 const CsrMatrix A( m , n , T );
 const BasicCsrMatrix< float > AF( m , n , TF );
 const SellMatrix<> S( A );
 std::vector< double > x( n );
 std::vector< float > xf( n );
 for( std::size_t j = 0 ; j < n ; ++j )
  xf[ j ] = float( x[ j ] = u( g ) );
 const auto y = A.multiply( x ) , ys = S.multiply( x );
 const auto yf = AF.multiply( xf );
 DenseMatrix< double > DA( 300 , 200 ) , DB( 200 , 500 );
 DenseMatrix< float > FA( 300 , 200 ) , FB( 200 , 500 );
 for( std::size_t i = 0 ; i < 300 ; ++i )
  for( std::size_t j = 0 ; j < 200 ; ++j )
   FA( i , j ) = float( DA( i , j ) = u( g ) );
 for( std::size_t i = 0 ; i < 200 ; ++i )
  for( std::size_t j = 0 ; j < 500 ; ++j )
   FB( i , j ) = float( DB( i , j ) = u( g ) );
 const auto D = multiply( DA , DB );
 const auto F = multiply( FA , FB );
 onEach( [ & ]( auto & ex ) {
  CHECK( same( multiply( ex , A , x ).data() , y.data() , m ) );
  CHECK( same( multiply( ex , S , x ).data() , ys.data() , m ) );
  CHECK( same( multiply( ex , AF , xf ).data() , yf.data() , m ) );
  if constexpr( ! ADS_GEMM_BLAS ) {
   CHECK( same( multiply( ex , DA , DB ).data() , D.data() , 300 * 500 ) );
   CHECK( same( multiply( ex , FA , FB ).data() , F.data() , 300 * 500 ) );
   }
  } );
 }

// the merge-based products of SpmvSplit::merge against the sequential
// ones, on integers in doubles, whose sums are exact in any order: a matrix
// of rows of lengths from a power law, one whose single row holds all the
// nonzeros, one of many empty rows around a long one, a single column, and
// matrices just above the threshold of the parallel product; each also as
// a SellMatrix, and the rows of int indices
ADS_EACH_TEST( "parallel-spmv-merge" )
{
 std::mt19937_64 g( 13 );
 auto value = [ & ] { return( double( std::int64_t( g() % 201 ) - 100 ) ); };
 std::vector< CsrMatrix > M;
 std::vector< BasicCsrMatrix< double , int > > MI;
 auto add = [ & ]( std::size_t m , std::size_t n , auto length ) {
  std::vector< CsrMatrix::Triplet > T;
  for( std::size_t i = 0 ; i < m ; ++i )
   for( std::size_t e = length( i ) ; e > 0 ; --e )
    T.emplace_back( i , g() % n , value() );
  M.emplace_back( m , n , T );
  MI.emplace_back( m , n , T );
  };
 std::uniform_real_distribution< double > u( 0 , 1 );
 add( 20000 , 20000 , [ & ]( std::size_t ) {  // a power law
  return( std::min< std::size_t >(
    5000 , std::size_t( 4 * std::pow( 1 - u( g ) , -2.0 / 3 ) ) ) );
  } );
 add( 1 , 70000 , []( std::size_t ) { return( 70000 ); } );  // one row
 add( 40000 , 300 , []( std::size_t i ) {  // empty rows around a long one
  return( i == 20000 ? 60000 : i % 7 == 0 ? 1 : 0 );
  } );
 add( 40000 , 1 , []( std::size_t ) { return( 1 ); } );  // one column
 for( std::size_t m : { 16383 , 16384 , 16385 } )         // m + nnz near 2^15
  add( m , 1000 , []( std::size_t i ) { return( i % 2 ); } );
 onEach( [ & ]( auto & ex ) {
  for( std::size_t t = 0 ; t < M.size() ; ++t ) {
   const CsrMatrix & A = M[ t ];
   std::vector< double > x( A.cols() );
   for( auto & v : x )
    v = value();
   const auto y = A.multiply( x );
   CHECK( multiply( ex , A , x , SpmvSplit::merge ) == y );
   CHECK( multiply( ex , A , x , SpmvSplit::rows ) == y );
   CHECK( multiply( ex , MI[ t ] , x , SpmvSplit::merge ) == y );
   const SellMatrix<> S( A );
   const SellMatrix< 8 > S8( A , 1 );
   CHECK( multiply( ex , S , x , SpmvSplit::merge ) == y );
   CHECK( multiply( ex , S8 , x , SpmvSplit::merge ) == y );
   }
  } );
 }

// the visit in breadth and the components against a sequential visit by a
// queue: a graph with no arc, a path (one level per node: the visit stays
// from the top down), a star (one level with all the nodes: from the
// bottom up), a random graph of small diameter in several components,
// oriented (with and without its transpose) and not, a source isolated
ADS_EACH_TEST( "parallel-graph" )
{
 std::mt19937_64 g( 17 );
 using Graph = StaticGraph<>;
 std::vector< std::pair< int , std::vector< std::pair< int , int > > > > I;
 I.push_back( { 1000 , {} } );
 {
  std::vector< std::pair< int , int > > E;
  for( int i = 0 ; i + 1 < 50000 ; ++i )
   E.emplace_back( i , i + 1 );
  I.push_back( { 50000 , E } );
  }
 {
  std::vector< std::pair< int , int > > E;
  for( int i = 1 ; i < 60000 ; ++i )
   E.emplace_back( 0 , i );
  I.push_back( { 60000 , E } );
  }
 {
  const int n = 100000;
  std::vector< std::pair< int , int > > E;
  for( int e = 0 ; e < 4 * n ; ++e ) {
   // three blocks of nodes with no arc between them, and isolated nodes
   const int b = int( g() % 3 ) , lo = b * 30000;
   const int u = lo + int( g() % 30000 ) , v = lo + int( g() % 30000 );
   if( u != v )
    E.emplace_back( u , v );
   }
  I.push_back( { n , E } );
  }
 auto reference = []( const Graph & G , int s ) {
  std::vector< int > d( std::size_t( G.n() ) , -1 );
  std::queue< int > Q;
  d[ std::size_t( s ) ] = 0;
  Q.push( s );
  while( ! Q.empty() ) {
   const int u = Q.front();
   Q.pop();
   for( int v : G.out( u ) )
    if( d[ std::size_t( v ) ] < 0 ) {
     d[ std::size_t( v ) ] = d[ std::size_t( u ) ] + 1;
     Q.push( v );
     }
   }
  return( d );
  };
 onEach( [ & ]( auto & ex ) {
  for( const auto & [ n , E ] : I )
   for( bool directed : { false , true } ) {
    const Graph G( n , E , directed ) , GT = G.transpose();
    for( int s : { 0 , n / 2 , n - 1 } ) {
     const auto d = reference( G , s );
     CHECK( bfsDistances( ex , G , s , directed ? &GT : nullptr ) == d );
     if( directed )
      CHECK( bfsDistances( ex , G , s ) == d );
     }
    // the least node of each component, by the visits of the unoriented
    // graph
    const Graph U( n , E , false );
    std::vector< int > label( std::size_t( n ) , -1 );
    for( int v = 0 ; v < n ; ++v )
     if( label[ std::size_t( v ) ] < 0 ) {
      const auto d = reference( U , v );
      for( int w = 0 ; w < n ; ++w )
       if( d[ std::size_t( w ) ] >= 0 )
	label[ std::size_t( w ) ] = v;
      }
    CHECK( connectedComponents( ex , G ) == label );
    }
  } );
 }

// the two layouts of a weighted StaticGraph on the parallel algorithms:
// the visits in breadth (with the transpose, from the bottom up), the
// connected components, the delta-stepping and the rho-stepping of the
// interleaved pairs against those of the two arrays, on a random graph of
// int weights, oriented and not
ADS_EACH_TEST( "parallel-layouts" )
{
 std::mt19937_64 g( 23 );
 const int n = 3000;
 std::vector< std::tuple< int , int , int > > E;
 for( int k = 0 ; k < 6 * n ; ++k ) {
  const int u = int( g() % n ) , v = int( g() % n );
  if( u != v )
   E.emplace_back( u , v , int( g() % 100 ) );
  }
 using S = StaticGraph< int >;
 using P = StaticGraph< int , ArcLayout::Interleaved >;
 for( bool directed : { true , false } ) {
  const S a( n , E , directed ) , at = a.transpose();
  const P b( n , E , directed ) , bt = b.transpose();
  onEach( [ & ]( auto & ex ) {
   for( int s : { 0 , n / 2 } ) {
    const auto d = bfsDistances( ex , a , s , directed ? &at : nullptr );
    CHECK( bfsDistances( ex , b , s , directed ? &bt : nullptr ) == d );
    const auto r = deltaStepping( ex , a , s , 16 );
    CHECK( deltaStepping( ex , b , s , 16 ) == r );
    CHECK( rhoStepping( ex , b , s , std::size_t( 64 ) ) == r );
    }
   CHECK( connectedComponents( ex , b ) == connectedComponents( ex , a ) );
   } );
  }
 }

// the distances of a visit in breadth brought up to date after the
// insertion of arcs, against the visit from scratch of the graph with them:
// no arc, arcs that lower nothing (none lowered), an arc that joins a
// component not reached, an arc repeated, a chain of shortcuts that lowers
// a node twice, arcs at random on a graph of small diameter, oriented and
// not, a single node; and the contracts on the distances and on the ends
ADS_EACH_TEST( "parallel-bfs-insert" )
{
 std::mt19937_64 g( 29 );
 using Graph = StaticGraph<>;
 using Arcs = std::vector< std::pair< int , int > >;
 auto check = [ & ]( auto & ex , int n , const Arcs & E , const Arcs & A ,
		     bool directed , int s ) {
  Arcs E2 = E;
  E2.insert( E2.end() , A.begin() , A.end() );
  const Graph G( n , E , directed ) , H( n , E2 , directed );
  std::vector< int > d = bfsDistances( ex , G , s );
  const std::vector< int > h = bfsDistances( ex , H , s );
  std::size_t fell = 0;
  for( std::size_t v = 0 ; v < d.size() ; ++v )
   fell += ( d[ v ] < 0 ? h[ v ] >= 0 : h[ v ] < d[ v ] );
  const std::size_t lowered =
    bfsInsertArcs( ex , H , std::span< const std::pair< int , int > >( A ) ,
		   d );
  CHECK( d == h );
  CHECK( lowered >= fell );
  CHECK( ( fell > 0 ) || ( lowered == 0 ) );
  };
 onEach( [ & ]( auto & ex ) {
  for( bool directed : { false , true } ) {
   // a path 0 - 1 - ... - 999 and a component 1000 ... 1099 not reached
   Arcs P;
   for( int i = 0 ; i + 1 < 1000 ; ++i )
    P.emplace_back( i , i + 1 );
   for( int i = 1000 ; i + 1 < 1100 ; ++i )
    P.emplace_back( i , i + 1 );
   check( ex , 1100 , P , {} , directed , 0 );
   check( ex , 1100 , P , { { 0 , 1 } , { 5 , 3 } } , directed , 0 );
   check( ex , 1100 , P , { { 500 , 1000 } } , directed , 0 );
   check( ex , 1100 , P , { { 0 , 700 } , { 0 , 700 } } , directed , 0 );
   // 0 -> 900 lowers 900 and its successors, 0 -> 400 lowers them again
   check( ex , 1100 , P , { { 0 , 900 } , { 0 , 400 } , { 401 , 800 } } ,
	  directed , 0 );
   Arcs E , A;
   const int n = 20000;
   for( int k = 0 ; k < 3 * n ; ++k ) {
    const int u = int( g() % n ) , v = int( g() % n );
    if( u != v )
     ( k % 64 == 0 ? A : E ).emplace_back( u , v );
    }
   for( int s : { 0 , n - 1 } )
    check( ex , n , E , A , directed , s );
   check( ex , 1 , {} , {} , directed , 0 );
   }
  } );
 // the contracts, in the unit of the pools
 if constexpr( kPoolsUnit ) {
  Sequential seq;
  const Graph G( 3 , Arcs{ { 0 , 1 } } , false );
  std::vector< int > d = { 0 , 1 , -1 } , e = { 0 , 1 };
  CHECK_THROWS( ( void )bfsInsertArcs(
		  seq , G , std::span< const std::pair< int , int > >() , e ) ,
		contract_violation );
  const Arcs out = { { 0 , 3 } };
  CHECK_THROWS( ( void )bfsInsertArcs(
		  seq , G , std::span< const std::pair< int , int > >( out ) ,
		  d ) ,
		contract_violation );
  }
 }

// the parallel LCP arrays against the sequential ones: texts shorter than
// the threshold, random texts on 2 and 26 letters, a periodic text and a
// text of one letter (the longest lcp), on bytes and on symbols, and by
// the permuted LCP on indices of 32 bits
ADS_EACH_TEST( "parallel-lcp" )
{
 std::mt19937_64 g( 19 );
 std::vector< std::string > texts = { "" , "a" , "banana" };
 for( int sigma : { 2 , 26 } ) {
  std::string t( 100000 , 'a' );
  for( auto & c : t )
   c = char( 'a' + g() % unsigned( sigma ) );
  texts.push_back( t );
  }
 {
  std::string t;
  while( t.size() < 70000 )
   t += "abracadabra";
  texts.push_back( t );
  texts.push_back( std::string( 40000 , 'z' ) );
  }
 onEach( [ & ]( auto & ex ) {
  for( const auto & t : texts ) {
   const auto SA = suffixArraySais( t );
   CHECK( lcpArray( ex , t , SA ) == lcpArray( t , SA ) );
   const Symbols S = toSymbols( t );
   CHECK( lcpArray( ex , S , SA ) == lcpArray( S , SA ) );
   const auto SA32 = suffixArray< std::uint32_t >( t );
   CHECK( lcpArrayPhi( ex , t , SA32 ) == lcpArrayPhi( t , SA32 ) );
   }
  } );
 }

// the directories of rank and select built on each executor against the
// sequential ones, with chunks of 2 blocks (ADS_RANKSELECT_CHUNK) and the
// tiny one by superblocks: every
// rank and every select of both bits, from a vector and from words, on
// vectors empty, of one bit, of all 0s and all 1s, around the sizes of a
// word, of a block and of a line, dense and sparse, and with groups of
// select that span more than 2^16 bits
ADS_EACH_TEST( "parallel-rank-select" )
{
 std::mt19937_64 g( 23 );
 std::vector< std::vector< bool > > V;
 for( std::size_t n : { 0 , 1 , 63 , 64 , 65 , 255 , 256 , 257 , 511 , 512 ,
			4095 , 4096 ,
			4097 , 20000 , 100003 } )
  for( double p : { 0.0 , 1.0 , 0.5 , 0.02 , 0.98 } ) {
   std::vector< bool > R( n );
   for( std::size_t i = 0 ; i < n ; ++i )
    R[ i ] = std::uniform_real_distribution<>( 0 , 1 )( g ) < p;
   V.push_back( R );
   }
 {
  std::vector< bool > R( 400000 , false );  // sparse groups of both bits
  for( std::size_t i = 0 ; i < R.size() ; i += 70001 )
   R[ i ] = true;
  V.push_back( R );
  R.flip();
  V.push_back( R );
  }
 auto bitsOf = []( const std::vector< bool > & R ) {
  BitVector b( R.size() );
  for( std::size_t i = 0 ; i < R.size() ; ++i )
   if( R[ i ] )
    b.set( i );
  return( b );
  };
 auto same = []( const auto & a , const auto & b ) {
  bool ok = ( a.size() == b.size() ) && ( a.ones() == b.ones() ) &&
	    ( a.directoryBits() == b.directoryBits() );
  for( std::size_t i = 0 ; ok && ( i <= a.size() ) ; ++i )
   ok = a.rank1( i ) == b.rank1( i );
  for( std::size_t k = 1 ; ok && ( k <= a.ones() ) ; ++k )
   ok = a.select1( k ) == b.select1( k );
  for( std::size_t k = 1 ; ok && ( k <= a.zeros() ) ; ++k )
   ok = a.select0( k ) == b.select0( k );
  return( ok );
  };
 onEach( [ & ]( auto & ex ) {
  for( const auto & R : V ) {
   const BitVector b = bitsOf( R );
   const std::span< const Word > w( b.words().data() ,
				    ( R.size() + 63 ) / 64 );
   const RankSelect ref( b );
   CHECK( same( RankSelect( ex , b ) , ref ) );
   CHECK( same( RankSelect( ex , w , R.size() ) , ref ) );
   CHECK( same( LazyRankSelect( ex , b ) , ref ) );
   const RankSelect one( ex , b , RankSelect::Selects::ONES );
   CHECK( one.directoryBits() ==
	  RankSelect( b , RankSelect::Selects::ONES ).directoryBits() );
   const CompactRankSelect cref( b );
   CHECK( same( CompactRankSelect( ex , b ) , cref ) );
   CHECK( same( CompactRankSelect( ex , w , R.size() ) , cref ) );
   const detail::BasicTinyRankSelect<> tref( b );
   CHECK( same( detail::BasicTinyRankSelect<>( ex , b ) , tref ) );
   CHECK( same( detail::BasicTinyRankSelect<>( ex , w , R.size() ) , tref ) );
   CHECK( same( detail::BasicTinyRankSelect< 512 >( ex , b ) ,
		detail::BasicTinyRankSelect< 512 >( b ) ) );
   }
  } );
 }

// the wavelet matrices built on each executor, by passes of up to 8
// levels on slices of 64 items (ADS_WAVELET_SLICE): the width, the size
// and the bits of the sequential ones, every item, and the ranks, selects,
// quantiles and counts of the values of the sequence and of values out of
// it against a scan of the sequence, on sequences empty, of one item, of
// one value, of widths around the passes (1, 7, 8, 9, 16, 17, 31, 32, 33
// and 64 bits) and of a skewed law
ADS_EACH_TEST( "parallel-wavelet-matrix" )
{
 std::mt19937_64 g( 29 );
 std::vector< std::pair< std::vector< std::uint64_t > , int > > X;
 X.push_back( { {} , 0 } );
 X.push_back( { { 5 } , 0 } );
 X.push_back( { std::vector< std::uint64_t >( 1000 , 77 ) , 0 } );
 X.push_back( { std::vector< std::uint64_t >( 300 , 0 ) , 3 } );
 for( int w : { 1 , 7 , 8 , 9 , 16 , 17 , 31 , 32 , 33 , 64 } )
  for( std::size_t n : { 100 , 5000 } ) {
   std::vector< std::uint64_t > x( n );
   for( auto & v : x )
    v = w == 64 ? g() : g() & ( ( 1ULL << w ) - 1 );
   X.push_back( { x , w } );
   X.push_back( { x , 0 } );
   }
 {
  std::vector< std::uint64_t > x( 20000 );  // a geometric law
  for( auto & v : x )
   v = std::uint64_t( std::countr_zero( g() | 1ULL << 40 ) );
  X.push_back( { x , 0 } );
  }
 onEach( [ & ]( auto & ex ) {
  // no structured binding, which clang 18 does not capture in the lambda
  // below when it runs in a region of OpenMP
  for( const auto & xw : X ) {
   const auto & x = xw.first;
   const int w = xw.second;
   const WaveletMatrix ref( x , w ) , par( ex , x , w );
   CHECK( ( par.width() == ref.width() ) && ( par.size() == ref.size() ) &&
	  ( par.sizeInBits() == ref.sizeInBits() ) );
   // the same from the items of 8, 16 and 32 bits, where they fit
   auto narrow = [ & ]< class U >( U * ) {
    if( std::any_of( x.begin() , x.end() , []( std::uint64_t v ) {
	 return( v >> ( 8 * sizeof( U ) ) );
	 } ) )
     return;
    const std::vector< U > y( x.begin() , x.end() );
    const WaveletMatrix a( std::span< const U >( y ) , w ) ,
      b( ex , std::span< const U >( y ) , w );
    CHECK( ( a.width() == ref.width() ) && ( b.width() == ref.width() ) &&
	   ( a.sizeInBits() == ref.sizeInBits() ) &&
	   ( b.sizeInBits() == ref.sizeInBits() ) );
    CHECK( std::equal( x.begin() , x.end() , a.begin() , a.end() ) );
    CHECK( std::equal( x.begin() , x.end() , b.begin() , b.end() ) );
    };
   narrow( ( std::uint8_t * )nullptr );
   narrow( ( std::uint16_t * )nullptr );
   narrow( ( std::uint32_t * )nullptr );
   CHECK( std::equal( x.begin() , x.end() , par.begin() , par.end() ) );
   std::vector< std::uint64_t > vals( x.begin() , x.end() );
   std::sort( vals.begin() , vals.end() );
   vals.erase( std::unique( vals.begin() , vals.end() ) , vals.end() );
   if( vals.size() > 20 )
    vals.resize( 20 );
   const int W = ref.width();
   if( W < 64 )
    vals.push_back( std::uint64_t( 1 ) << W );  // out of it
   const std::size_t n = x.size();
   // the queries against a scan of x
   for( const auto c : vals ) {
    std::vector< std::size_t > at;  // the places of c
    for( std::size_t i = 0 ; i < n ; ++i )
     if( x[ i ] == c )
      at.push_back( i );
    for( std::size_t i : { std::size_t( 0 ) , n / 3 , n } )
     CHECK( par.rank( c , i ) ==
	    std::size_t( std::lower_bound( at.begin() , at.end() , i ) -
			 at.begin() ) );
    for( std::size_t k : { std::size_t( 1 ) , at.size() / 2 + 1 , at.size() } )
     if( ( k >= 1 ) && ( k <= at.size() ) )
      CHECK( par.select( c , k ) == at[ k - 1 ] );
    CHECK( par.countLess( n / 4 , n , c ) ==
	   std::size_t( std::count_if(
	     x.begin() + std::ptrdiff_t( n / 4 ) , x.end() ,
	     [ c ]( std::uint64_t v ) { return( v < c ); } ) ) );
    }
   std::vector< std::uint64_t > sorted( x.begin() , x.end() );
   std::sort( sorted.begin() , sorted.end() );
   for( std::size_t k = 0 ; k < n ; k += 1 + n / 7 )
    CHECK( par.quantile( 0 , n , k ) == sorted[ k ] );
   }
  } );
 }

// the wavelet trees of Huffman built on each executor, on slices of at
// least 64 items (ADS_WAVELET_SLICE), against the sequential ones, on the
// two directories, with and without select: the same codes and bits, every
// item, and the ranks and the selects of each symbol, on sequences empty,
// of one item, of one symbol, of 2 and 3 symbols, of a Zipf law on 5000
// and of symbols far apart, with absent symbols between them
template< class RS >
void checkParallelHuffman( void )
{
 std::mt19937_64 g( 31 );
 std::vector< std::vector< std::uint32_t > > X;
 X.push_back( {} );
 X.push_back( { 9 } );
 X.push_back( std::vector< std::uint32_t >( 500 , 3 ) );
 for( std::uint32_t sigma : { 2u , 3u , 256u } ) {
  std::vector< std::uint32_t > x( 7000 );
  for( auto & c : x )
   c = std::uint32_t( g() % sigma );
  X.push_back( x );
  }
 {
  std::vector< std::uint32_t > x( 30000 );
  for( auto & c : x )
   c = std::uint32_t(
	 std::pow( 5000.0 ,
		   std::uniform_real_distribution<>( 0 , 1 )( g ) ) ) -
       1;
  X.push_back( x );
  std::vector< std::uint32_t > y( 3000 );
  for( auto & c : y )
   c = std::uint32_t( ( g() % 4 ) * 1000 );
  X.push_back( y );
  }
 onEach( [ & ]( auto & ex ) {
  for( const auto & x : X )
   for( bool sel : { true , false } ) {
    const HuffmanWaveletTree< RS > ref( x , sel ) , par( ex , x , sel );
    CHECK( ( par.size() == ref.size() ) && ( par.sigma() == ref.sigma() ) &&
	   ( par.sizeInBits() == ref.sizeInBits() ) );
    bool ok = true;
    for( std::size_t i = 0 ; ok && ( i < x.size() ) ; ++i )
     ok = par[ i ] == x[ i ];
    CHECK( ok );
    const std::size_t n = x.size();
    for( std::uint32_t c = 0 ; c <= ref.sigma() ; c += 1 + c / 3 ) {
     CHECK( par.codeLength( c ) == ref.codeLength( c ) );
     for( std::size_t i : { std::size_t( 0 ) , n / 2 , n } )
      CHECK( par.rank( c , i ) == ref.rank( c , i ) );
     const std::size_t r = ref.rank( c , n );
     if( sel && ( r > 0 ) )
      for( std::size_t k : { std::size_t( 1 ) , ( r + 1 ) / 2 , r } )
       CHECK( par.select( c , k ) == ref.select( c , k ) );
     }
    }
  } );
 }

ADS_EACH_TEST( "parallel-huffman-wavelet-tree" )
{
 checkParallelHuffman< RankSelect >();
 checkParallelHuffman< CompactRankSelect >();
 checkParallelHuffman< detail::BasicTinyRankSelect<> >();
 }

namespace
{

/// the distances from s by the algorithm of Dijkstra on a heap of the
/// standard library, the reference of the stepping algorithms
template< class D >
std::vector< D > dijkstraReference( const StaticGraph< D > & g , int s )
{
 std::vector< D > d( std::size_t( g.n() ) , infinity< D >() );
 using Q = std::pair< D , int >;
 std::priority_queue< Q , std::vector< Q > , std::greater< Q > > H;
 d[ std::size_t( s ) ] = D( 0 );
 H.push( { D( 0 ) , s } );
 while( ! H.empty() ) {
  const auto [ du , u ] = H.top();
  H.pop();
  if( du > d[ std::size_t( u ) ] )
   continue;
  for( const auto & a : g.out( u ) )
   if( D( du + a.w ) < d[ std::size_t( a.to ) ] ) {
    d[ std::size_t( a.to ) ] = D( du + a.w );
    H.push( { d[ std::size_t( a.to ) ] , a.to } );
    }
  }
 return( d );
 }

/// the graphs of the stepping tests with costs of type D from cost( g ):
/// a node alone, a path, a star, a grid, two random graphs with no arc
/// between them, and a graph of Kronecker with a few nodes of large degree
template< class D , class C >
std::vector< std::pair< int , std::vector< std::tuple< int , int , D > > > >
steppingGraphs( std::mt19937_64 & g , C && cost )
{
 std::vector< std::pair< int ,
			 std::vector< std::tuple< int , int , D > > > > I;
 I.push_back( { 1 , {} } );
 {
  std::vector< std::tuple< int , int , D > > E;
  const int n = test::scaled( 2000 , 300 );
  for( int i = 0 ; i + 1 < n ; ++i )
   E.emplace_back( i , i + 1 , cost( g ) );
  I.push_back( { n , E } );
  }
 {
  std::vector< std::tuple< int , int , D > > E;
  const int n = test::scaled( 5000 , 500 );
  for( int i = 1 ; i < n ; ++i )
   E.emplace_back( 0 , i , cost( g ) );
  I.push_back( { n , E } );
  }
 {
  const int r = test::scaled( 50 , 15 );  // a grid of r x r nodes
  std::vector< std::tuple< int , int , D > > E;
  for( int i = 0 ; i < r ; ++i )
   for( int j = 0 ; j < r ; ++j ) {
    if( j + 1 < r )
     E.emplace_back( i * r + j , i * r + j + 1 , cost( g ) );
    if( i + 1 < r )
     E.emplace_back( i * r + j , i * r + j + r , cost( g ) );
    }
  I.push_back( { r * r , E } );
  }
 {
  const int n = test::scaled( 6000 , 600 ) , h = n / 2;
  std::vector< std::tuple< int , int , D > > E;
  for( int e = 0 ; e < 6 * n ; ++e ) {
   const int b = int( g() % 2 ) , lo = b * h;
   const int u = lo + int( g() % unsigned( h ) ) ,
	     v = lo + int( g() % unsigned( h ) );
   if( u != v )
    E.emplace_back( u , v , cost( g ) );
   }
  I.push_back( { n , E } );
  }
 {
  const int scale = test::scaled( 12 , 9 ) , n = 1 << scale;
  std::vector< std::tuple< int , int , D > > E;
  for( int e = 0 ; e < 8 * n ; ++e ) {
   int a = 0 , b = 0;
   for( int l = 0 ; l < scale ; ++l ) {
    const double x = std::uniform_real_distribution<>( 0 , 1 )( g );
    a = 2 * a + int( x >= 0.76 );
    b = 2 * b + int( ( ( x >= 0.57 ) && ( x < 0.76 ) ) || ( x >= 0.95 ) );
    }
   if( a != b )
    E.emplace_back( a , b , cost( g ) );
   }
  I.push_back( { n , E } );
  }
 return( I );
 }

/// the stepping algorithms on each executor against the reference, on the
/// graphs above oriented and not, from three sources, with deltas from the
/// least cost to more than any distance and rhos from 1 to more than the
/// nodes; on ArrayGraph against `johnson()` of ShortestPaths.h
template< class D , class C >
void checkStepping( C && cost , std::vector< D > deltas )
{
 std::mt19937_64 g( 37 );
 const auto I = steppingGraphs< D >( g , cost );
 // the graphs, oriented and not, with the distances of the reference
 // from three sources, and those of johnson() on ArrayGraph from one
 struct Case
 {
  StaticGraph< D > G;
  ArrayGraph< D > H;
  std::vector< std::vector< D > > ref;
  std::vector< D > john;
  };
 std::vector< Case > K;
 for( const auto & [ n , E ] : I )
  for( bool directed : { true , false } ) {
   Case c{ StaticGraph< D >( n , E , directed ) ,
	   ArrayGraph< D >( n , E , directed ) ,
	   {} ,
	   {} };
   for( int s : { 0 , n / 2 , n - 1 } )
    c.ref.push_back( dijkstraReference( c.G , s ) );
   if( n <= 2500 )  // the audits of johnson(): n m
    c.john = johnson( c.H , n / 2 ).d;
   K.push_back( std::move( c ) );
   }
 onEach( [ & ]( auto & ex ) {
  for( const auto & c : K ) {
   const int n = c.G.n();
   const int S[ 3 ] = { 0 , n / 2 , n - 1 };
   for( int j = 0 ; j < 3 ; ++j ) {
    for( const D delta : deltas )
     CHECK( deltaStepping( ex , c.G , S[ j ] , delta ) == c.ref[ j ] );
    // a node a step only from one source, the slowest
    for( std::size_t rho :
	 { std::size_t( 1 ) , std::size_t( 50 ) , std::size_t( 1 ) << 20 } )
     if( ( rho > 1 ) || ( j == 1 ) )
      CHECK( rhoStepping( ex , c.G , S[ j ] , rho ) == c.ref[ j ] );
    }
   if( ! c.john.empty() ) {
    CHECK( c.john == c.ref[ 1 ] );
    CHECK( deltaStepping( ex , c.H , n / 2 , deltas[ 1 ] ) == c.john );
    CHECK( rhoStepping( ex , c.H , n / 2 , 64 ) == c.john );
    }
   }
  } );
 }

}  // end( namespace )

ADS_EACH_TEST( "parallel-stepping" )
{
 // with the distances last relaxed kept from the decision of the steps
 // (some thousand entries), then from the start, on the same graphs
 for( const std::size_t from : { std::size_t( 4096 ) , std::size_t( 0 ) } ) {
  detail::keepFrom = from;
  // integer costs from 0 (ties and zero arcs), long costs up to 10^12,
  // and real costs
  checkStepping< int >(
    []( std::mt19937_64 & g ) { return( int( g() % 101 ) ); } ,
    { 1 , 16 , 1 << 30 } );
  checkStepping< long long >(
    []( std::mt19937_64 & g ) {
     return( ( long long )( g() % 1000000000000ULL ) );
     } ,
    { 1 , 1000000000LL , 1LL << 60 } );
  checkStepping< double >(
    []( std::mt19937_64 & g ) {
     return( std::uniform_real_distribution<>( 0 , 1 )( g ) );
     } ,
    { 1e-9 , 0.1 , 1e300 } );
  }
 detail::keepFrom = 4096;
 }

ADS_EACH_TEST( "parallel-stepping-holes" )
{
 // a graph with deleted nodes, whose names run up to bound() > n(): the
 // distances have bound() places, infinity() at the unused names
 const int INF = infinity< int >();
 ListGraph< int > h( 5 );
 h.insertEdge( 0 , 2 , 2 );
 h.insertEdge( 2 , 4 , 3 );
 h.insertEdge( 0 , 4 , 7 );
 h.deleteNode( 1 );
 h.deleteNode( 3 );
 const std::vector< int > e{ 0 , INF , 2 , INF , 5 };
 // on 2000 names, one in three deleted, against dijkstra()
 std::mt19937_64 r( 41 );
 ListGraph< int > g( 2000 );
 for( int k = 0 ; k < 8000 ; ++k ) {
  const int u = int( r() % 2000 ) , v = int( r() % 2000 );
  if( u != v )
   g.insertEdge( u , v , int( r() % 100 ) );
  }
 for( int v = 1 ; v < 2000 ; v += 3 )
  g.deleteNode( v );
 const auto ref = dijkstra( g , 0 ).d;
 onEach( [ & ]( auto & ex ) {
  for( const int delta : { 1 , 16 , 1 << 30 } ) {
   CHECK( deltaStepping( ex , h , 0 , delta ) == e );
   CHECK( deltaStepping( ex , g , 0 , delta ) == ref );
   }
  for( const std::size_t rho : { std::size_t( 1 ) , std::size_t( 50 ) } ) {
   CHECK( rhoStepping( ex , h , 0 , rho ) == e );
   CHECK( rhoStepping( ex , g , 0 , rho ) == ref );
   }
  } );
 }

// the parallel construction of Elias-Fano on every executor, against the
// sequential one: sizes around 64 and around the chunks of 2^14 items,
// dense universes with many repeats and sparse ones, both kinds of
// inventory and the items of 128 bits; the same items, codes and queries
ADS_EACH_TEST( "parallel-elias-fano" )
{
 std::mt19937_64 g( 17 );
 std::vector< std::pair< std::vector< std::uint64_t > ,
			 std::uint64_t > > cases;
 for( std::size_t n : { 0 , 1 , 63 , 64 , 65 , 16383 , 16384 , 16385 ,
			50000 } )
  for( std::uint64_t u : { std::uint64_t( 7 ) , std::uint64_t( 1 ) << 40 } ) {
   std::vector< std::uint64_t > x( n );
   for( auto & y : x )
    y = g() % u;
   std::sort( x.begin() , x.end() );
   cases.emplace_back( std::move( x ) , u );
   }
 onEach( [ & ]( auto & ex ) {
  for( const auto & c : cases ) {
   const std::vector< std::uint64_t > & x = c.first;
   const std::span< const std::uint64_t > sx( x );
   const EliasFano s( x , c.second );
   const EliasFano p( ex , sx , c.second );
   CHECK( ( p.decode() == x ) && ( p.codeBits() == s.codeBits() ) &&
	  ( p.lowWidth() == s.lowWidth() ) );
   for( std::size_t i = 0 ; i < x.size() ; i += 1 + x.size() / 13 ) {
    CHECK( p.access( i ) == x[ i ] );
    CHECK( p.nextGEQ( x[ i ] ) == s.nextGEQ( x[ i ] ) );
    }
   const LazyEliasFano q( ex , sx , c.second );
   CHECK( q.decode() == x );
   const std::vector< Word128 > w( x.begin() , x.end() );
   const WideEliasFano pw( ex , std::span< const Word128 >( w ) ,
			   Word128( c.second ) );
   CHECK( pw.decode() == w );
   if( ! x.empty() )
    CHECK( EliasFano( ex , sx ).universe() == x.back() + 1 );
   }
  } );
 }

// the parallel radixSortBy() on every executor against a stable sort, on
// keys of 0 to 64 bits, of 32 and of 8, and a pair of words sorted by two
// calls; radixSortSoA() on the keys and two arrays, one of strings; and
// parallelForMin() with many ties, an identity below every value, the
// largest by the opposite order, and the calls on every index
ADS_EACH_TEST( "parallel-radix-soa-min" )
{
 std::mt19937_64 g( 19 );
 onEach( [ & ]( auto & ex ) {
  for( std::size_t n : { 0 , 1 , 2 , 1000 , 70000 } ) {
   for( int b : { 0 , 1 , 8 , 32 , 64 } ) {
    const std::uint64_t mask =
      b == 64 ? ~std::uint64_t( 0 ) : ( std::uint64_t( 1 ) << b ) - 1;
    std::vector< std::pair< std::uint64_t , std::size_t > > A( n );
    for( std::size_t i = 0 ; i < n ; ++i )
     A[ i ] = { g() & mask , i };
    auto B = A;
    std::stable_sort(
      B.begin() , B.end() ,
      []( const auto & x , const auto & y ) { return( x.first < y.first ); } );
    radixSortBy( ex , A , []( const auto & x ) { return( x.first ); } );
    CHECK( A == B );
    }
   std::vector< std::uint32_t > v( n );
   std::vector< std::uint8_t > w( n );
   for( std::size_t i = 0 ; i < n ; ++i ) {
    v[ i ] = std::uint32_t( g() );
    w[ i ] = std::uint8_t( g() );
    }
   auto sv = v;
   auto sw = w;
   std::sort( sv.begin() , sv.end() );
   std::sort( sw.begin() , sw.end() );
   radixSortBy( ex , v , []( std::uint32_t x ) { return( x ); } );
   radixSortBy( ex , w , []( std::uint8_t x ) { return( x ); } );
   CHECK( ( v == sv ) && ( w == sw ) );
   // a pair of words: the low word first, then the high one
   std::vector< std::pair< std::uint64_t , std::uint64_t > > P( n );
   for( auto & x : P )
    x = { g() % 4 , g() };
   auto SP = P;
   std::sort( SP.begin() , SP.end() );
   radixSortBy( ex , P , []( const auto & x ) { return( x.second ); } );
   radixSortBy( ex , P , []( const auto & x ) { return( x.first ); } );
   CHECK( P == SP );
   // the structure of arrays
   std::vector< std::uint64_t > k( n );
   std::vector< std::size_t > at( n );
   std::vector< std::string > str( n );
   for( std::size_t i = 0 ; i < n ; ++i ) {
    k[ i ] = g() % 97;
    at[ i ] = i;
    str[ i ] = std::to_string( i );
    }
   std::vector< std::size_t > ref( n );
   for( std::size_t i = 0 ; i < n ; ++i )
    ref[ i ] = i;
   std::stable_sort(
     ref.begin() , ref.end() ,
     [ & ]( std::size_t a , std::size_t c ) { return( k[ a ] < k[ c ] ); } );
   const auto k0 = k;
   radixSortSoA( ex , std::span< std::uint64_t >( k ) ,
		 std::span< std::size_t >( at ) ,
		 std::span< std::string >( str ) );
   for( std::size_t i = 0 ; i < n ; ++i )
    CHECK( ( at[ i ] == ref[ i ] ) && ( k[ i ] == k0[ ref[ i ] ] ) &&
	   ( str[ i ] == std::to_string( ref[ i ] ) ) );
   // the least value and its first index
   std::vector< std::uint64_t > val( n );
   for( auto & x : val )
    x = 10 + g() % 50;
   std::vector< char > hit( n , 0 );
   const auto r =
     parallelForMin( ex , 0 , n , std::uint64_t( 1000 ) ,
		     [ & ]( std::size_t i ) {
      hit[ i ] = 1;
      return( val[ i ] );
      } );
   if( n == 0 )
    CHECK( ( r.first == 1000 ) && ( r.second == 0 ) );
   else {
    const auto it = std::min_element( val.begin() , val.end() );
    CHECK( ( r.first == *it ) &&
	   ( r.second == std::size_t( it - val.begin() ) ) );
    }
   CHECK( std::count( hit.begin() , hit.end() , 1 ) == std::ptrdiff_t( n ) );
   const auto z =
     parallelForMin( ex , 0 , n , std::uint64_t( 0 ) ,
		     [ & ]( std::size_t i ) { return( val[ i ] ); } );
   CHECK( ( z.first == 0 ) && ( z.second == n ) );
   const auto mx = parallelForMin(
     ex , 0 , n , std::uint64_t( 0 ) ,
     [ & ]( std::size_t i ) { return( val[ i ] ); } , std::greater<>() );
   if( n > 0 ) {
    const auto it = std::max_element( val.begin() , val.end() );
    CHECK( ( mx.first == *it ) &&
	   ( mx.second == std::size_t( it - val.begin() ) ) );
    }
   }
  } );
 }

}  // end( namespace )

/*--------------------------------------------------------------------------*/

#endif /* engineered_parallel.h included */

/*--------------------------------------------------------------------------*/
/*--------------------- End File engineered_parallel.h ---------------------*/
/*--------------------------------------------------------------------------*/
