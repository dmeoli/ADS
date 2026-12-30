/*--------------------------------------------------------------------------*/
/*--------------------------- File parallel.cpp ----------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * The benchmark of the parallel algorithms on t threads (-t, 1 by
 * default): each algorithm of ADS on its own pool of threads (ThreadPool,
 * "pool") and, when they are compiled in, on the executors of FastFlow,
 * OpenMP and oneTBB, against the parallel versions of the libraries:
 * - the sorts: tbb::parallel_sort, std::sort and std::stable_sort with
 *   std::execution::par (libstdc++ on oneTBB), __gnu_parallel::sort and
 *   stable_sort (the parallel mode of libstdc++, on OpenMP), the parallel
 *   IPS4o and IPS2Ra, parlay::sort_inplace, stable_sort_inplace and
 *   integer_sort_inplace of ParlayLib, on 64-bit integers, doubles and
 *   strings in the patterns of bench/sort.cpp and in "heavy" (half the
 *   items one key at random places, the others random), whose bucket of
 *   equality holds more than n / t items, the sequential ADS::sort and
 *   ADS::stableSort as well when t = 1, and the learned sorts of ADS on
 *   the numbers, on the pool;
 * - the patterns: the sum of 64-bit integers (parallelReduce against
 *   tbb::parallel_reduce, std::reduce with par, an OpenMP reduction,
 *   parlay::reduce and the ParallelForReduce of FastFlow), the inclusive
 *   prefix sums (parallelInclusiveScan against tbb::parallel_scan,
 *   std::inclusive_scan with par, parlay::scan_inclusive and a scan of
 *   OpenMP in two passes) and a loop that maps each item (parallelFor
 *   against tbb::parallel_for, std::for_each with par, an OpenMP loop,
 *   parlay::parallel_for and the ParallelFor of FastFlow);
 * - the stable merge of 4 and 64 sorted runs (multiwayMerge against
 *   __gnu_parallel::stable_multiway_merge and the parallel merge of tlx);
 * - the products of sparse matrices of 10^5 and 10^6 rows by a vector,
 *   8 nonzeros per row or rows of lengths from a power law (CsrMatrix
 *   and SellMatrix, by whole rows and on the merge path, against loops on
 *   the rows of oneTBB, OpenMP and ParlayLib and the product of Eigen on
 *   OpenMP), per nonzero;
 * - the products of dense matrices of 1024 and 2048 (gemm against
 *   OpenBLAS and Eigen on OpenMP), per multiplication;
 * - the visit in breadth from the node of largest degree and the connected
 *   components of graphs of 2^16 and 2^19 nodes and 16 edges per node, at
 *   random or of Kronecker (bfsDistances and connectedComponents against
 *   the direction-optimizing visit, Afforest and Shiloach-Vishkin of the
 *   GAP benchmark suite, and the visit of the examples of ParlayLib), per
 *   arc, the results of GAPBS counted by the check, out of the time; and
 *   the same visit brought up to date after the insertion of n / 1024 arcs
 *   at random (bfsInsertArcs, case "bfs-insert", against the visits from
 *   scratch of GAPBS and of ADS on the graph with them), per arc;
 * - the blocks and the cut nodes of the same graphs, of a sparse graph at
 *   random of 2 edges per node and of a grid of 2^16 and 2^20 nodes with
 *   30% of its edges removed (biconnectedComponents against FAST-BCC of
 *   Dong, Wang, Gu and Sun, the code of its authors on the workers of
 *   their ParlayLib when FASTBCC is given [see FastBccCompetitor.h],
 *   checked by its counts of the blocks and of the cut nodes, and when
 *   t = 1 the visit of Hopcroft and Tarjan of Biconnectivity.h; ParlayLib
 *   has no biconnectivity, and the Tarjan-Vishkin of GBBS runs as a
 *   program of its own on the graphs that ADS_BCC_DUMP writes), per arc;
 * - the shortest paths from the node of largest degree of the same graphs
 *   and of a grid of 2^16 and 2^20 nodes (a proxy of a road network), with
 *   integer costs at random in [ 1 , 255 ] (deltaStepping, Delta = 32 and
 *   256 on the grid, and rhoStepping, rho = 2^20 and 2^12 on the grid,
 *   each on the two layouts of the arcs of StaticGraph, with the row A/A
 *   of the first, against the Delta-stepping of the GAP benchmark suite,
 *   the bucketed algorithm of Dijkstra of the examples of ParlayLib and,
 *   when t = 1, johnson(), the algorithm of Dijkstra of ShortestPaths.h on
 *   a binary heap), per arc;
 * - the builds of the succinct structures: the directories of rank and
 *   select of 64 n random bits (RankSelect and CompactRankSelect against
 *   rank_support_v5 with select_support_mcl of sdsl-lite, sequential), per
 *   bit, the wavelet matrix of n random integers of 8, 16 and 32 bits,
 *   given as integers of 64 bits and as integers of their width
 *   ("narrow"), against wm_int of sdsl-lite, and the wavelet tree of
 *   Huffman of n symbols of 8 bits of a geometric law and of 16 bits at
 *   random, against wt_huff_int of sdsl-lite, per item, the sequential
 *   builds of ADS as well when t = 1 (pwm runs on the sequences that
 *   ADS_WAVELET_DUMP writes);
 * - the LCP array of texts of 10^6 and 4 10^6 symbols, of 4 letters or of
 *   words of a Zipf law, from a suffix array of 32 bits (lcpArrayPhi
 *   against the one of the examples of ParlayLib), per symbol;
 * - the suffix array of 32 bits of the same texts (-b sa: suffixArray( ex ,
 *   T ) of ADS, which is the sequential SA-IS below suffixDoublingThreads
 *   threads and the prefix doubling from them, and the prefix doubling
 *   alone on OpenMP at every t, against the suffix_array of the examples of
 *   ParlayLib, libsais_omp() when LIBSAIS_OMP is given and, when t = 1, the
 *   sequential SA-IS of ADS), per symbol;
 * - the primitives on sequences (-b primitives: filter, histogram,
 *   integerSort, radixSortBy, radixSortSoA, the construction of
 *   EliasFano, groupByKey, randomPermutation and tokens against
 *   parlay::filter, histogram_by_index, stable_integer_sort, group_by_key,
 *   random_permutation and tokens), per item;
 * - the concurrent hash tables, all driven by the same threads of the pool
 *   (ConcurrentFlatTable, as a map and as a set, each also inserting
 *   through an Inserter per block, and ConcurrentCuckooTable against
 *   tbb::concurrent_hash_map, tbb::concurrent_unordered_map, the
 *   cuckoohash_map of libcuckoo, boost::concurrent_flat_map, the hashtable
 *   of ParlayLib and the uaGrow and usGrow tables of growt), per
 *   operation, for 10^6 and 4 10^6 keys (the nodes of 10^7 keys of the
 *   tables of oneTBB take more than a GB): the insertion of distinct keys
 *   into a table made for them and into an empty one that grows, the
 *   lookups of present and of absent keys, the find-or-insert of a CLOSED
 *   set of a search (each key twice) and a mix of 90% lookups and 10%
 *   insertions; and the find-or-insert and the lookups of states of 32
 *   bytes, the CLOSED set of a search;
 * - the concurrent ordered maps (ConcurrentBTreeMap against
 *   tbb::concurrent_map and, when found, the BTreeOLC of Leis et al.),
 *   each thread of the pool with a session of its own over a slice of the
 *   operations, per operation, for 10^6 and 4 10^6 keys of 64 bits drawn
 *   uniformly: the load of the keys into an empty map, and the mixes of
 *   YCSB on the loaded map, read-heavy (95% lookups and 5% overwrites),
 *   update-heavy (50% and 50%), churn (50% insertions of absent keys and
 *   50% erasures, only for the maps that erase) and scans (95% scans, each
 *   of at most l pairs with l drawn uniformly from 1 to 100 as in YCSB,
 *   and 5% insertions, on a tenth of the operations); the scan of
 *   BTreeOLC stops at the end of its leaf, and the handles of ADS hold a
 *   pin over 64 operations at a time (-b omap);
 * - the concurrent priority queues (the MultiQueue of ADS, relaxed and exact,
 *   against tbb::concurrent_priority_queue, the reference MultiQueue of
 *   Williams, Sanders and Dementiev, the k-LSM of Wimmer et al. and the
 *   SprayList of Alistarh et al.), per pair, for 10^6 and 4 10^6 pairs: their
 *   push and then their pops, and the hold model of a search, each pop
 *   followed by the push of a greater key; and the mean and the maximum rank
 *   error of the relaxed ones in the hold model of 10^6 pairs (-b rank), from
 *   the times at which the operations return, replayed in their order;
 * - the branch-and-bound by best first of the complete binary trees of
 *   2^18 - 1 and 2^21 - 1 nodes (-b bnb), the bound of a child that of its
 *   parent plus 1 to 1024 (bnb), or minus 1 or 2 (bnb-dive, a search that
 *   dives, its frontier small), with no evaluation of a node and with 256
 *   rounds of mixing (about a microsecond), per node: the stealing frontier
 *   of ADS, a queue per worker of which a thief takes about half (also with a
 *   bound per node, the key in bnb and at random in bnb-dive, and its least
 *   bound asked after each pop, "bounds"; and with its idle workers
 *   yielding instead of parked, "spin"), against a std::priority_queue
 *   under a lock per worker, of which a thief takes the back half of the heap
 *   under the lock, and against tbb::concurrent_priority_queue and the
 *   MultiQueue of ADS shared by all, which stop at the count of the nodes
 *   known in advance.
 * Each structure runs only if ADS_BENCH_WHO names it, or with no such
 * variable, and ADS_BENCH_LIST lists them [see Bench.h], so that run.sh
 * runs each in a process of its own. Each cell is the median of r runs,
 * in nanoseconds per item, of the work on a fresh copy of the input, the
 * copy excluded, after a first run not timed that starts the threads of
 * the runtime; a result different from
 * the sequential one gets -1. The benchmark of a cell is "parallel
 * <algorithm> t<t>", so that the cells of each number of threads make a
 * table of their own; its first structure is run twice, the second time as
 * "A/A".
 *
 *   parallel [ -r runs ] [ -s seed ] [ -t threads ] [ -w family ]
 *            [ -b sort|patterns|merge|spmv|gemm|graphs|sssp|succinct|lcp|
 *                 sa|primitives|hash|closed|omap|pq|rank|bnb|bcc ]
 *            n1 n2 ...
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

#ifndef ADS_CONTRACTS
 #define ADS_CONTRACTS 0
#endif

#include "Bench.h"

#include "ADS/parallel/Executor.h"
#include "ADS/parallel/FastFlowExecutor.h"
#include "ADS/concurrent/ConcurrentBTreeMap.h"
#include "ADS/concurrent/ConcurrentCuckooTable.h"
#include "ADS/concurrent/ConcurrentFlatTable.h"
#include "ADS/concurrent/MultiQueue.h"
#include "ADS/concurrent/StealablePriorityQueue.h"
#include "ADS/graph/ShortestPaths.h"
#include "ADS/graph/StaticGraph.h"
#include "ADS/numeric/CsrMatrix.h"
#include "ADS/numeric/DenseMatrix.h"
#include "ADS/numeric/SellMatrix.h"
#include "ADS/parallel/OpenMPExecutor.h"
#include "ADS/parallel/ParallelBiconnectivity.h"
#include "ADS/parallel/ParallelGraph.h"
#include "ADS/parallel/ParallelMerge.h"
#include "ADS/parallel/ParallelNumeric.h"
#include "ADS/parallel/ParallelPrimitives.h"
#include "ADS/parallel/ParallelShortestPaths.h"
#include "ADS/parallel/ParallelSort.h"
#include "ADS/parallel/ParallelText.h"
#include "ADS/priority/MultiwayMerge.h"
#include "ADS/string/SuffixArray.h"
#include "ADS/string/SuffixSorting.h"
#include "ADS/succinct/CompactRankSelect.h"
#include "ADS/succinct/EliasFano.h"
#include "ADS/succinct/HuffmanWaveletTree.h"
#include "ADS/succinct/RankSelect.h"
#include "ADS/succinct/WaveletMatrix.h"
#include "ADS/parallel/TBBExecutor.h"
#include "ADS/parallel/ThreadPool.h"
#include "ADS/sort/Sort.h"

#if defined( ADS_WITH_FASTFLOW )
 #include <ff/dc.hpp>
#endif

#if defined( ADS_HAS_FASTBCC )
 #include "FastBccCompetitor.h"
#endif

#if defined( ADS_HAS_TBB )
 #include <tbb/concurrent_hash_map.h>
 #include <tbb/concurrent_map.h>
 #include <tbb/concurrent_priority_queue.h>
 #include <tbb/concurrent_unordered_map.h>
 #include <tbb/global_control.h>
 #include <tbb/parallel_for.h>
 #include <tbb/parallel_reduce.h>
 #include <tbb/parallel_scan.h>
 #include <tbb/parallel_sort.h>
 #include <execution>
#endif

#if defined( _OPENMP )
 #include <omp.h>
 #include <parallel/algorithm>
#endif

#if __has_include( <ips4o.hpp> ) && defined( _REENTRANT )
 #include <ips4o.hpp>
 #define ADS_HAS_IPS4O 1
#endif

#if __has_include( <ips2ra.hpp> ) && defined( _REENTRANT )
 #include <ips2ra.hpp>
 #define ADS_HAS_IPS2RA 1
#endif

#if __has_include( <parlay/primitives.h> )
 #include <parlay/hash_table.h>
 #include <parlay/parallel.h>
 #include <parlay/primitives.h>
 #define ADS_HAS_PARLAY 1
 #if __has_include( <examples/BFS_ligra.h> )
  #include <examples/BFS_ligra.h>
  #include <examples/bucketed_dijkstra.h>
  #include <examples/longest_common_prefix.h>
  #include <examples/suffix_array.h>
  #define ADS_HAS_PARLAY_EXAMPLES 1
 #endif
#endif

// libsais built with OpenMP (LIBSAIS_OMP=<prefix> of the makefile)
#if defined( ADS_HAS_LIBSAIS_OMP )
 #define LIBSAIS_OPENMP 1
 #include <libsais.h>
#endif

#if __has_include( <tlx/algorithm/parallel_multiway_merge.hpp> ) && \
    defined( _OPENMP )
 #include <tlx/algorithm/parallel_multiway_merge.hpp>
 #define ADS_HAS_TLX 1
#endif

#if __has_include( <libcuckoo/cuckoohash_map.hh> )
 #include <libcuckoo/cuckoohash_map.hh>
 #define ADS_HAS_LIBCUCKOO 1
#endif

#if __has_include( <boost/unordered/concurrent_flat_map.hpp> )
 #include <boost/unordered/concurrent_flat_map.hpp>
 #define ADS_HAS_BOOST_CONCURRENT 1
#endif

#if __has_include( <multiqueue/multiqueue.hpp> )
 #include <multiqueue/modes/random.hpp>
 #include <multiqueue/modes/stick_random.hpp>
 #include <multiqueue/multiqueue.hpp>
 #define ADS_HAS_MULTIQUEUE 1
#endif

// the k-LSM needs its source of the threads compiled in (KLSM=<dir> of the
// makefile), which defines ADS_HAS_KLSM
#if defined( ADS_HAS_KLSM ) && __has_include( <k_lsm/k_lsm.h> )
 #include <k_lsm/k_lsm.h>
 #undef V  // a macro of its counters
#else
 #undef ADS_HAS_KLSM
#endif

// the SprayList of Alistarh et al., through the wrapper of the k-LSM
// (SPRAYLIST=<lib> of the makefile, which defines ADS_HAS_SPRAYLIST); its
// header needs <cstdint> before it
#if defined( ADS_HAS_SPRAYLIST ) && __has_include( <spraylist.h> )
 #include <cstdint>
 #include <spraylist.h>
#else
 #undef ADS_HAS_SPRAYLIST
#endif

#if __has_include( <data-structures/table_config.hpp> )
 #include <allocator/alignedallocator.hpp>
 #include <data-structures/hash_table_mods.hpp>
 #include <utils/hash/murmur2_hash.hpp>
 #include <data-structures/table_config.hpp>
 #define ADS_HAS_GROWT 1
#endif

// the B+-tree with optimistic lock coupling of Leis et al., from the
// directory of BTreeOLC.h of index-microbench (BTREEOLC=<dir> of the
// makefile, which defines ADS_HAS_BTREEOLC)
#if defined( ADS_HAS_BTREEOLC ) && __has_include( <BTreeOLC.h> )
 #include <BTreeOLC.h>
#else
 #undef ADS_HAS_BTREEOLC
#endif

#if defined( ADS_HAS_SDSL ) && __has_include( <sdsl/wavelet_trees.hpp> )
 #include <sdsl/bit_vectors.hpp>
 #include <sdsl/rank_support.hpp>
 #include <sdsl/select_support.hpp>
 #include <sdsl/wavelet_trees.hpp>
#else
 #undef ADS_HAS_SDSL
#endif

#if __has_include( <Eigen/Sparse> ) && defined( _OPENMP )
 #include <Eigen/Dense>
 #include <Eigen/Sparse>
 #define ADS_HAS_EIGEN 1
#endif

#if defined( ADS_HAS_OPENBLAS )
 #include <cblas.h>
extern "C" void openblas_set_num_threads( int );
#endif

// the kernels of the GAP benchmark suite, each in a namespace of its own
// (their files define main(), and helpers of the same names)
#if __has_include( <benchmark.h> ) && __has_include( <bfs.cc> ) && \
    defined( _OPENMP )
 #include <cinttypes>
 #include <iostream>
 #include <unordered_map>
 #include <benchmark.h>
 #include <bitmap.h>
 #include <builder.h>
 #include <command_line.h>
 #include <graph.h>
 #include <platform_atomics.h>
 #include <pvector.h>
 #include <sliding_queue.h>
 #include <timer.h>
 #define main gapbsMain
namespace gapbsBfs
{
 #include <bfs.cc>
}
namespace gapbsCc
{
 #include <cc.cc>
}
namespace gapbsSv
{
 #include <cc_sv.cc>
}
namespace gapbsSssp
{
 #include <sssp.cc>
}
 #undef main
 #define ADS_HAS_GAPBS 1
#endif

#include <algorithm>
#include <array>
#include <atomic>
#include <bit>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <functional>
#include <iterator>
#include <map>
#include <memory>
#include <mutex>
#include <numeric>
#include <optional>
#include <random>
#include <span>
#include <string>
#include <tuple>
#include <utility>
#include <variant>
#include <vector>

/*--------------------------------------------------------------------------*/
/*------------------------------- INPUTS -----------------------------------*/
/*--------------------------------------------------------------------------*/

namespace
{

int threads = 1;  ///< -t

const char * patterns[] = { "random" , "sorted" , "reversed" , "few" ,
			    "organ" ,  "runs16" , "heavy" };

/// the key of rank i of n in the pattern p, from the generator g, as in
/// bench/sort.cpp but for "heavy", where half the items, at random, have
/// the key 0
std::uint64_t rank( int p , std::size_t i , std::size_t n ,
		    std::mt19937_64 & g )
{
 switch( p ) {
  case( 0 ):
   return( g() );
  case( 1 ):
   return( i );
  case( 2 ):
   return( n - i );
  case( 3 ):
   return( g() % 16 );
  case( 4 ):
   return( std::min( i , n - 1 - i ) );
  case( 5 ):
   return( ( i % ( n / 16 + 1 ) ) * 16 + i / ( n / 16 + 1 ) );
  default: {
   const std::uint64_t k = g();
   return( ( k & 1 ) ? k : 0 );
   }
  }
 }

template< class T >
T make( std::uint64_t k );

template<>
std::uint64_t make( std::uint64_t k )
{
 return( k );
 }
template<>
double make( std::uint64_t k )
{
 return( double( std::int64_t( k ) ) / 1e3 );
 }
template<>
std::string make( std::uint64_t k )
{
 std::string s = "item";
 for( int d = 0 ; d < 12 ; ++d , k /= 26 )
  s += char( 'a' + k % 26 );
 return( s );
 }

/// the name of a benchmark on the threads of the run
std::string bench( const std::string & what )
{
 return( "parallel " + what + " t" + std::to_string( threads ) );
 }

/// the median of r times, in nanoseconds per item, of work on copies of A,
/// or -1 if ok( copy ) is false after a run (checked untimed); a first run,
/// not timed, starts the threads of the runtime
template< class V , class W , class K >
double timeIt( const V & A , W && work , int r , K && ok )
{
 {
  V B = A;
  work( B );
  }
 std::vector< double > t;
 for( int i = 0 ; i < r ; ++i ) {
  V B = A;
  const auto a = std::chrono::steady_clock::now();
  work( B );
  const auto b = std::chrono::steady_clock::now();
  if( ! ok( B ) )
   return( -1 );
  t.push_back( std::chrono::duration< double , std::nano >( b - a ).count() /
	       double( std::max< std::size_t >( A.size() , 1 ) ) );
  }
 std::nth_element( t.begin() , t.begin() + t.size() / 2 , t.end() );
 return( t[ t.size() / 2 ] );
 }

/// -w: the family of the structures run, "" for all: pool, fastflow (the
/// executor of FastFlow), ff (the loops of FastFlow itself), openmp (with
/// the parallel mode of libstdc++), tbb (with the policies of
/// std::execution), parlay, ips (IPS4o and IPS2Ra) or seq; the runtimes
/// keep their threads between the calls, spinning for a while, so that
/// two families in one process slow each other down
std::string family;

/// whether the family f runs
bool runs( const char * f )
{
 return( family.empty() || ( family == f ) );
 }

#if defined( ADS_WITH_FASTFLOW )
/// the loops of FastFlow itself, the family ff: one object, since its
/// workers spin between the calls; t - 1 workers, the caller waits
ff::ParallelForReduce< std::uint64_t > & ffNative( void )
{
 static ff::ParallelForReduce< std::uint64_t > f( std::max( threads - 1 , 1 ) ,
						  true );
 return( f );
 }
#endif

#if defined( ADS_WITH_FASTFLOW )
/// the merge sort of A by the pattern ff_DC of FastFlow on t - 1 workers,
/// the leaves of at most n / 4t items sorted by ADS::stableSort, the two
/// sorted halves of a part merged through a buffer by std::merge; stable.
/// The pattern is built for each sort, as FastFlow uses it (its operand is
/// bound at the construction, and a pattern frozen and run again on a new
/// operand fails), so that the time includes the start of its farm
template< class T , class C >
void ffMergeSort( std::vector< T > & A , C less )
{
 struct Part
 {
  T * a;  // the items
  T * b;  // room for as many
  std::size_t n;
  };
 const std::size_t leaf =
   std::max< std::size_t >( A.size() / ( 4 * std::size_t( threads ) ) , 1024 );
 std::vector< T > room( A.size() );
 Part all{ A.data() , room.data() , A.size() } , out{};
 ff::ff_DC< Part , Part > dc(
   []( const Part & p , std::vector< Part > & sub ) {
    const std::size_t h = p.n / 2;
    sub.push_back( Part{ p.a , p.b , h } );
    sub.push_back( Part{ p.a + h , p.b + h , p.n - h } );
    } ,
   [ & ]( std::vector< Part > & r , Part & m ) {
    std::merge( r[ 0 ].a , r[ 0 ].a + r[ 0 ].n , r[ 1 ].a ,
		r[ 1 ].a + r[ 1 ].n ,
		r[ 0 ].b , less );
    std::copy( r[ 0 ].b , r[ 0 ].b + r[ 0 ].n + r[ 1 ].n , r[ 0 ].a );
    m = Part{ r[ 0 ].a , r[ 0 ].b , r[ 0 ].n + r[ 1 ].n };
    } ,
   [ & ]( const Part & p , Part & m ) {
    std::vector< T > v( p.a , p.a + p.n );
    ADS::stableSort( v , less );
    std::copy( v.begin() , v.end() , p.a );
    m = p;
    } ,
   [ & ]( const Part & p ) { return( p.n <= leaf ); } , all , out ,
   std::max( threads - 1 , 1 ) );
 dc.run_and_wait_end();
 }
#endif

/// the executors of ADS on the threads of the run, each built at its first
/// use
struct Executors
{
 ADS::ThreadPool & pool( void ) {
  if( ! f_pool )
   f_pool = std::make_unique< ADS::ThreadPool >( threads );
  return( *f_pool );
  }
#if defined( ADS_WITH_FASTFLOW )
 // the caller of FastFlow waits spinning: t - 1 workers on t cores
 ADS::FastFlowExecutor & ff( void ) {
  if( ! f_ff )
   f_ff =
     std::make_unique< ADS::FastFlowExecutor >( std::max( threads - 1 , 1 ) );
  return( *f_ff );
  }
#endif
#if defined( _OPENMP )
 ADS::OpenMPExecutor & omp( void ) {
  if( ! f_omp )
   f_omp = std::make_unique< ADS::OpenMPExecutor >( threads );
  return( *f_omp );
  }
#endif
#if defined( ADS_WITH_TBB )
 ADS::TBBExecutor & tbb( void ) {
  if( ! f_tbb )
   f_tbb = std::make_unique< ADS::TBBExecutor >( threads );
  return( *f_tbb );
  }
#endif
 private:
 std::unique_ptr< ADS::ThreadPool > f_pool;
#if defined( ADS_WITH_FASTFLOW )
 std::unique_ptr< ADS::FastFlowExecutor > f_ff;
#endif
#if defined( _OPENMP )
 std::unique_ptr< ADS::OpenMPExecutor > f_omp;
#endif
#if defined( ADS_WITH_TBB )
 std::unique_ptr< ADS::TBBExecutor > f_tbb;
#endif
 };

/// a structure of a battery and its work on a copy of the input
template< class V >
using Battery =
  std::vector< std::pair< std::string , std::function< void( V & ) > > >;

/// adds the structure of the family f to the battery, if f runs
template< class V , class W >
void add( Battery< V > & S , const char * f , const std::string & name ,
	  W && work )
{
 if( runs( f ) )
  S.emplace_back( name , std::forward< W >( work ) );
 }

/// the work of an algorithm of ADS on each executor, named "<name> pool",
/// "<name> FastFlow", "<name> OpenMP" and "<name> TBB"
template< class V , class F >
void onExecutors( Battery< V > & S , Executors & X , const std::string & name ,
		  F && f )
{
 add( S , "pool" , name + " pool" ,
      [ &X , f ]( V & A ) { f( X.pool() , A ); } );
#if defined( ADS_WITH_FASTFLOW )
 add( S , "fastflow" , name + " FastFlow" ,
      [ &X , f ]( V & A ) { f( X.ff() , A ); } );
#endif
#if defined( _OPENMP )
 add( S , "openmp" , name + " OpenMP" ,
      [ &X , f ]( V & A ) { f( X.omp() , A ); } );
#endif
#if defined( ADS_WITH_TBB )
 add( S , "tbb" , name + " TBB" , [ &X , f ]( V & A ) { f( X.tbb() , A ); } );
#endif
 }

/// runs a battery on A: its first structure twice, the second as "A/A"
template< class V , class K >
void runBattery( const std::string & b , const std::string & c , const V & A ,
		 Battery< V > & S , int r , K && ok )
{
 if( S.empty() )
  return;
 for( std::size_t i = 0 ; i < S.size() ; ++i ) {
  if( ! ADS::bench::skip( S[ i ].first ) )
   ADS::bench::print( b.c_str() , c , A.size() , S[ i ].first ,
		      timeIt( A , S[ i ].second , r , ok ) );
  if( ( i == 0 ) && ! ADS::bench::skip( S[ i ].first + " A/A" ) )
   ADS::bench::print( b.c_str() , c , A.size() , S[ i ].first + " A/A" ,
		      timeIt( A , S[ i ].second , r , ok ) );
  }
 }

/*--------------------------------------------------------------------------*/
/*-------------------------------- SORTS -----------------------------------*/
/*--------------------------------------------------------------------------*/

/// the sorts of T, the stable ones apart
template< class T >
void sorts( const char * type , const std::vector< std::size_t > & sizes ,
	    int r ,
	    unsigned seed , Executors & X )
{
 using V = std::vector< T >;
 std::less<> less;
 auto sorted = [ & ]( const V & B ) {
  return( std::is_sorted( B.begin() , B.end() , less ) );
  };
 for( const bool stable : { false , true } ) {
  Battery< V > S;
#if defined( ADS_HAS_TBB )
  if( ! stable )
   add( S , "tbb" , "tbb::parallel_sort" ,
	[ & ]( V & A ) { tbb::parallel_sort( A.begin() , A.end() , less ); } );
  else
   add( S , "tbb" , "std::stable_sort(par)" , [ & ]( V & A ) {
    std::stable_sort( std::execution::par , A.begin() , A.end() , less );
    } );
#endif
  if( ! stable )
   onExecutors( S , X , "ADS::sort" ,
		[ less ]( auto & ex ,
			  V & A ) { ADS::sort( ex , A , less ); } );
  else
   onExecutors( S , X , "ADS::stableSort" , [ less ]( auto & ex , V & A ) {
    ADS::stableSort( ex , A , less );
    } );
  if constexpr( ADS::VectorKey< T > ) {
   if( ! stable )
    add( S , "pool" , "ADS::learnedSort pool" ,
	 [ &X ]( V & A ) { ADS::learnedSort( X.pool() , A ); } );
   else
    add( S , "pool" , "ADS::learnedStableSort pool" ,
	 [ &X ]( V & A ) { ADS::learnedStableSort( X.pool() , A ); } );
   }
  if( threads == 1 )
   add( S , "seq" ,
	stable ? "ADS::stableSort (sequential)" : "ADS::sort (sequential)" ,
	[ & , stable ]( V & A ) {
	 if( stable )
	  ADS::stableSort( A , less );
	 else
	  ADS::sort( A , less );
	 } );
#if defined( ADS_HAS_TBB )
  if( ! stable )
   add( S , "tbb" , "std::sort(par)" , [ & ]( V & A ) {
    std::sort( std::execution::par , A.begin() , A.end() , less );
    } );
#endif
#if defined( _OPENMP )
  if( ! stable )
   add( S , "openmp" , "__gnu_parallel::sort" ,
	[ & ]( V & A ) { __gnu_parallel::sort( A.begin() , A.end() ,
					       less ); } );
  else
   add( S , "openmp" , "__gnu_parallel::stable_sort" , [ & ]( V & A ) {
    __gnu_parallel::stable_sort( A.begin() , A.end() , less );
    } );
#endif
#if defined( ADS_HAS_IPS4O )
  if( ! stable )
   add( S , "ips" , "ips4o::parallel::sort" , [ & ]( V & A ) {
    static ips4o::DefaultThreadPool pool( threads );
    ips4o::parallel::sort( A.begin() , A.end() , less , pool );
    } );
#endif
#if defined( ADS_HAS_IPS2RA )
  if constexpr( std::is_integral_v< T > )
   if( ! stable )
    add( S , "ips" , "ips2ra::parallel::sort" , [ & ]( V & A ) {
     ips2ra::parallel::sort(
       A.begin() , A.end() , []( const T & x ) { return( x ); } , threads );
     } );
#endif
#if defined( ADS_WITH_FASTFLOW )
  // the divide and conquer of FastFlow: a merge sort whose halves go to
  // its workers down to n / 4t items, sorted by ADS::stableSort, and whose
  // merges (std::merge, on one thread each) climb back
  add( S , "ff" , "ff_DC mergesort (ADS leaves)" ,
       [ & ]( V & A ) { ffMergeSort( A , less ); } );
#endif
#if defined( ADS_HAS_PARLAY )
  if( ! stable )
   add( S , "parlay" , "parlay::sort_inplace" ,
	[ & ]( V & A ) { parlay::sort_inplace( A , less ); } );
  else
   add( S , "parlay" , "parlay::stable_sort_inplace" ,
	[ & ]( V & A ) { parlay::stable_sort_inplace( A , less ); } );
  if constexpr( std::is_integral_v< T > )
   add( S , "parlay" , "parlay::integer_sort_inplace" ,
	[ & ]( V & A ) { parlay::integer_sort_inplace( A ); } );
#endif
  for( std::size_t n : sizes )
   for( int p = 0 ; p < int( std::size( patterns ) ) ; ++p ) {
    std::mt19937_64 g( seed );
    V A( n );
    for( std::size_t i = 0 ; i < n ; ++i )
     A[ i ] = make< T >( rank( p , i , n , g ) );
    runBattery(
      bench( std::string( stable ? "stableSort " : "sort " ) + type ) ,
      patterns[ p ] , A , S , r , sorted );
    }
  }
 }

/*--------------------------------------------------------------------------*/
/*------------------------------- PATTERNS ---------------------------------*/
/*--------------------------------------------------------------------------*/

/// the reduction, the prefix sums and the loop on 64-bit integers
void patternsOn( const std::vector< std::size_t > & sizes , int r ,
		 unsigned seed , Executors & X )
{
 using V = std::vector< std::uint64_t >;
 for( std::size_t n : sizes ) {
  std::mt19937_64 g( seed );
  V A( n );
  for( auto & x : A )
   x = g() >> 20;
  // the sum, written into the first item so that the copy carries it
  const std::uint64_t sum =
    std::accumulate( A.begin() , A.end() , std::uint64_t( 0 ) );
  {
   Battery< V > S;
   auto body = []( const V & B , std::size_t lo , std::size_t hi ) {
    std::uint64_t s = 0;
    for( std::size_t i = lo ; i < hi ; ++i )
     s += B[ i ];
    return( s );
    };
#if defined( ADS_HAS_TBB )
   add( S , "tbb" , "tbb::parallel_reduce" , [ & ]( V & B ) {
    B[ 0 ] = tbb::parallel_reduce(
      tbb::blocked_range< std::size_t >( 0 , B.size() ) , std::uint64_t( 0 ) ,
      [ & ]( const tbb::blocked_range< std::size_t > & q , std::uint64_t s ) {
       return( s + body( B , q.begin() , q.end() ) );
       } ,
      std::plus<>() );
    } );
#endif
   onExecutors( S , X , "ADS::parallelReduce" , [ body ]( auto & ex , V & B ) {
    B[ 0 ] = ADS::parallelReduce(
      ex , 0 , B.size() , std::uint64_t( 0 ) ,
      [ & ]( std::size_t lo , std::size_t hi ) {
       return( body( B , lo , hi ) );
       } ,
      std::plus<>() );
    } );
#if defined( ADS_HAS_TBB )
   add( S , "tbb" , "std::reduce(par)" , [ & ]( V & B ) {
    B[ 0 ] = std::reduce( std::execution::par , B.begin() , B.end() ,
			  std::uint64_t( 0 ) );
    } );
#endif
#if defined( _OPENMP )
   add( S , "openmp" , "omp reduction" , [ & ]( V & B ) {
    std::uint64_t s = 0;
    const long m = long( B.size() );
    #pragma omp parallel for reduction( + : s ) num_threads( threads )
    for( long i = 0 ; i < m ; ++i )
     s += B[ std::size_t( i ) ];
    B[ 0 ] = s;
    } );
#endif
#if defined( ADS_HAS_PARLAY )
   add( S , "parlay" , "parlay::reduce" ,
	[ & ]( V & B ) { B[ 0 ] = parlay::reduce( B ); } );
#endif
#if defined( ADS_WITH_FASTFLOW )
   add( S , "ff" , "ff::ParallelForReduce" , [ & ]( V & B ) {
    std::uint64_t s = 0;
    ffNative().parallel_reduce_static(
      s , std::uint64_t( 0 ) , 0 , long( B.size() ) , 1 , 0 ,
      [ & ]( const long i ,
	     std::uint64_t & t ) { t += B[ std::size_t( i ) ]; } ,
      []( std::uint64_t & t , const std::uint64_t e ) { t += e; } ,
      std::max( threads - 1 , 1 ) );
    B[ 0 ] = s;
    } );
#endif
   runBattery( bench( "reduce" ) , "uint64" , A , S , r ,
	       [ & ]( const V & B ) { return( B[ 0 ] == sum ); } );
   }
  // the prefix sums, in place
  V P( n );
  std::inclusive_scan( A.begin() , A.end() , P.begin() );
  {
   Battery< V > S;
#if defined( ADS_HAS_TBB )
   add( S , "tbb" , "tbb::parallel_scan" , [ & ]( V & B ) {
    tbb::parallel_scan(
      tbb::blocked_range< std::size_t >( 0 , B.size() ) , std::uint64_t( 0 ) ,
      [ & ]( const tbb::blocked_range< std::size_t > & q , std::uint64_t s ,
	     bool final ) {
       for( std::size_t i = q.begin() ; i < q.end() ; ++i ) {
	s += B[ i ];
	if( final )
	 B[ i ] = s;
        }
       return( s );
       } ,
      std::plus<>() );
    } );
#endif
   onExecutors( S , X , "ADS::parallelInclusiveScan" ,
		[]( auto & ex , V & B ) {
    ADS::parallelInclusiveScan( ex , B.begin() , B.size() , B.begin() ,
				std::uint64_t( 0 ) );
    } );
#if defined( ADS_HAS_TBB )
   add( S , "tbb" , "std::inclusive_scan(par)" , [ & ]( V & B ) {
    std::inclusive_scan( std::execution::par , B.begin() , B.end() ,
			 B.begin() );
    } );
#endif
#if defined( _OPENMP )
   add( S , "openmp" , "omp scan" , [ & ]( V & B ) {
    // the sums of the blocks of the threads, then each block again
    std::vector< std::uint64_t > part( std::size_t( threads ) + 1 , 0 );
    const std::size_t m = B.size();
    #pragma omp parallel num_threads( threads )
    {
     const std::size_t t = std::size_t( omp_get_thread_num() ) ,
		       q = std::size_t( omp_get_num_threads() ) ,
		       lo = m * t / q , hi = m * ( t + 1 ) / q;
     std::uint64_t s = 0;
     for( std::size_t i = lo ; i < hi ; ++i )
      s += B[ i ];
     part[ t + 1 ] = s;
     #pragma omp barrier
     #pragma omp single
     for( std::size_t i = 1 ; i <= q ; ++i )
      part[ i ] += part[ i - 1 ];
     s = part[ t ];
     for( std::size_t i = lo ; i < hi ; ++i )
      B[ i ] = s += B[ i ];
     }
    } );
#endif
#if defined( ADS_HAS_PARLAY )
   add( S , "parlay" , "parlay::scan_inclusive_inplace" ,
	[ & ]( V & B ) { parlay::scan_inclusive_inplace( B ); } );
#endif
   runBattery( bench( "scan" ) , "uint64" , A , S , r ,
	       [ & ]( const V & B ) { return( B == P ); } );
   }
  // a map: x -> a hash of x, in place
  auto mix = []( std::uint64_t x ) {
   x ^= x >> 33;
   x *= 0xFF51AFD7ED558CCDull;
   x ^= x >> 33;
   return( x );
   };
  V M( n );
  std::transform( A.begin() , A.end() , M.begin() , mix );
  {
   Battery< V > S;
#if defined( ADS_HAS_TBB )
   add( S , "tbb" , "tbb::parallel_for" , [ & ]( V & B ) {
    tbb::parallel_for( tbb::blocked_range< std::size_t >( 0 , B.size() ) ,
		       [ & ]( const tbb::blocked_range< std::size_t > & q ) {
			for( std::size_t i = q.begin() ; i < q.end() ; ++i )
			 B[ i ] = mix( B[ i ] );
		        } );
    } );
#endif
   onExecutors( S , X , "ADS::parallelForBlocks" ,
		[ mix ]( auto & ex , V & B ) {
    ADS::parallelForBlocks( ex , 0 , B.size() ,
			    [ & ]( std::size_t lo , std::size_t hi ) {
			     for( std::size_t i = lo ; i < hi ; ++i )
			      B[ i ] = mix( B[ i ] );
			     } );
    } );
#if defined( ADS_HAS_TBB )
   add( S , "tbb" , "std::for_each(par)" , [ & ]( V & B ) {
    std::for_each( std::execution::par , B.begin() , B.end() ,
		   [ & ]( std::uint64_t & x ) { x = mix( x ); } );
    } );
#endif
#if defined( _OPENMP )
   add( S , "openmp" , "omp for" , [ & ]( V & B ) {
    const long m = long( B.size() );
    #pragma omp parallel for num_threads( threads )
    for( long i = 0 ; i < m ; ++i )
     B[ std::size_t( i ) ] = mix( B[ std::size_t( i ) ] );
    } );
#endif
#if defined( ADS_HAS_PARLAY )
   add( S , "parlay" , "parlay::parallel_for" , [ & ]( V & B ) {
    parlay::parallel_for( 0 , B.size() ,
			  [ & ]( std::size_t i ) { B[ i ] = mix( B[ i ] ); } );
    } );
#endif
#if defined( ADS_WITH_FASTFLOW )
   add( S , "ff" , "ff::ParallelFor" , [ & ]( V & B ) {
    ffNative().parallel_for_static(
      0 , long( B.size() ) , 1 , 0 ,
      [ & ]( const long i ) {
       B[ std::size_t( i ) ] = mix( B[ std::size_t( i ) ] );
       } ,
      std::max( threads - 1 , 1 ) );
    } );
#endif
   runBattery( bench( "map" ) , "uint64" , A , S , r ,
	       [ & ]( const V & B ) { return( B == M ); } );
   }
  }
 }

/*--------------------------------------------------------------------------*/
/*------------------------------ NO COPIES ---------------------------------*/
/*--------------------------------------------------------------------------*/

/// the median of r runs of work(), in nanoseconds per one of n items, each
/// after an untimed prepare(), or -1 if ok() is false after a run; a first
/// run, not timed, starts the threads of the runtime
template< class P , class W , class K >
double timeRuns( std::size_t n , P && prepare , W && work , int r , K && ok )
{
 prepare();
 work();
 std::vector< double > t;
 for( int i = 0 ; i < r ; ++i ) {
  prepare();
  const auto a = std::chrono::steady_clock::now();
  work();
  const auto b = std::chrono::steady_clock::now();
  if( ! ok() )
   return( -1 );
  t.push_back( std::chrono::duration< double , std::nano >( b - a ).count() /
	       double( std::max< std::size_t >( n , 1 ) ) );
  }
 std::nth_element( t.begin() , t.begin() + t.size() / 2 , t.end() );
 return( t[ t.size() / 2 ] );
 }

/// a battery of works on inputs that need no copy
using Works =
  std::vector< std::pair< std::string , std::function< void( void ) > > >;

void addW( Works & S , const char * f , const std::string & name ,
	   std::function< void( void ) > work )
{
 if( runs( f ) )
  S.emplace_back( name , std::move( work ) );
 }

/// the work of an algorithm of ADS on each executor, f( ex )
template< class F >
void onExecutorsW( Works & S , Executors & X , const std::string & name ,
		   F && f )
{
 addW( S , "pool" , name + " pool" , [ &X , f ] { f( X.pool() ); } );
#if defined( ADS_WITH_FASTFLOW )
 addW( S , "fastflow" , name + " FastFlow" , [ &X , f ] { f( X.ff() ); } );
#endif
#if defined( _OPENMP )
 addW( S , "openmp" , name + " OpenMP" , [ &X , f ] { f( X.omp() ); } );
#endif
#if defined( ADS_WITH_TBB )
 addW( S , "tbb" , name + " TBB" , [ &X , f ] { f( X.tbb() ); } );
#endif
 }

/// runs a battery: its first structure twice, the second as "A/A"
template< class P , class K >
void runWorks( const std::string & b , const std::string & c , std::size_t n ,
	       Works & S , int r , P && prepare , K && ok )
{
 for( std::size_t i = 0 ; i < S.size() ; ++i ) {
  if( ! ADS::bench::skip( S[ i ].first ) )
   ADS::bench::print( b.c_str() , c , n , S[ i ].first ,
		      timeRuns( n , prepare , S[ i ].second , r , ok ) );
  if( ( i == 0 ) && ! ADS::bench::skip( S[ i ].first + " A/A" ) )
   ADS::bench::print( b.c_str() , c , n , S[ i ].first + " A/A" ,
		      timeRuns( n , prepare , S[ i ].second , r , ok ) );
  }
 }

/*--------------------------------------------------------------------------*/
/*-------------------------------- MERGES ----------------------------------*/
/*--------------------------------------------------------------------------*/

/// the stable merge of k sorted runs of 64-bit integers, k = 4 and 64
void merges( const std::vector< std::size_t > & sizes , int r , unsigned seed ,
	     Executors & X )
{
 using U = std::uint64_t;
 using Range = std::pair< const U * , const U * >;
 for( std::size_t n : sizes )
  for( std::size_t k : { 4 , 64 } ) {
   std::mt19937_64 g( seed );
   std::vector< std::vector< U > > R( k );
   std::vector< Range > Q;
   // the merges of libstdc++ and tlx want iterators that can write
   std::vector< std::pair< U * , U * > > Qw;
   for( std::size_t i = 0 ; i < k ; ++i ) {
    R[ i ].resize( n / k + ( i < n % k ) );
    for( auto & x : R[ i ] )
     x = g() % ( n / 2 + 1 );  // with ties
    std::sort( R[ i ].begin() , R[ i ].end() );
    Q.emplace_back( R[ i ].data() , R[ i ].data() + R[ i ].size() );
    Qw.emplace_back( R[ i ].data() , R[ i ].data() + R[ i ].size() );
    }
   std::vector< U > ref( n ) , out( n , 0 );
   ADS::multiwayMerge( Q , ref.begin() );
   Works S;
#if defined( _OPENMP )
   addW( S , "openmp" , "__gnu_parallel::stable_multiway_merge" , [ & ] {
    auto C = Qw;
    __gnu_parallel::stable_multiway_merge( C.begin() , C.end() , out.begin() ,
					   n ,
					   std::less<>() ,
					   __gnu_parallel::exact_tag() );
    } );
#endif
   onExecutorsW( S , X , "ADS::multiwayMerge" , [ & ]( auto & ex ) {
    ADS::multiwayMerge( ex , Q , out.begin() );
    } );
   if( threads == 1 )
    addW( S , "seq" , "ADS::multiwayMerge (sequential)" ,
	  [ & ] { ADS::multiwayMerge( Q , out.begin() ); } );
#if defined( ADS_HAS_TLX )
   addW( S , "openmp" , "tlx::stable_parallel_multiway_merge" , [ & ] {
    auto C = Qw;
    tlx::stable_parallel_multiway_merge(
      C.begin() , C.end() , out.begin() , std::ptrdiff_t( n ) , std::less<>() ,
      tlx::MWMA_ALGORITHM_DEFAULT , tlx::MWMSA_DEFAULT ,
      std::size_t( threads ) );
    } );
#endif
   runWorks(
     bench( "merge" ) , "k" + std::to_string( k ) , n , S , r ,
     [ & ] { std::fill( out.begin() , out.end() , 0 ); } ,
     [ & ] { return( out == ref ); } );
   }
 }

/*--------------------------------------------------------------------------*/
/*------------------------------- PRODUCTS ---------------------------------*/
/*--------------------------------------------------------------------------*/

/// the products y = A x of sparse matrices of n rows, 8 nonzeros per row
/// at random columns ("uniform") or rows of lengths from a power law
/// ("powerlaw", a Pareto law of exponent 1.5, 4 nonzeros at least), in
/// nanoseconds per nonzero
void sparse( const std::vector< std::size_t > & sizes , int r , unsigned seed ,
	     Executors & X )
{
 for( std::size_t n : sizes )
  for( int shape = 0 ; shape < 2 ; ++shape ) {
   std::mt19937_64 g( seed );
   std::uniform_real_distribution< double > u( 0 , 1 );
   std::vector< ADS::CsrMatrix::Triplet > T;
   for( std::size_t i = 0 ; i < n ; ++i ) {
    std::size_t d = 8;
    if( shape == 1 )
     d = std::min< std::size_t >(
       n / 4 , std::size_t( 4 * std::pow( 1 - u( g ) , -2.0 / 3 ) ) );
    for( std::size_t e = 0 ; e < d ; ++e )
     T.emplace_back( i , g() % n , u( g ) - 0.5 );
    }
   const ADS::CsrMatrix A( n , n , T );
   const ADS::SellMatrix<> L( A );
   std::vector< double > x( n ) , y( n ) , ref;
   for( auto & v : x )
    v = u( g );
   ref = A.multiply( x );
   const std::size_t nnz = A.nonzeros();
   Works S;
#if defined( ADS_HAS_TBB )
   addW( S , "tbb" , "tbb::parallel_for rows" , [ & ] {
    tbb::parallel_for( tbb::blocked_range< std::size_t >( 0 , n ) ,
		       [ & ]( const tbb::blocked_range< std::size_t > & q ) {
			const std::size_t * st = A.rowStart();
			for( std::size_t i = q.begin() ; i < q.end() ; ++i ) {
			 double s = 0;
			 for( std::size_t k = st[ i ] ; k < st[ i + 1 ] ; ++k )
			  s += A.values()[ k ] * x[ A.columns()[ k ] ];
			 y[ i ] = s;
			 }
		        } );
    } );
#endif
   onExecutorsW( S , X , "ADS::CsrMatrix" , [ & ]( auto & ex ) {
    ADS::multiply( ex , A , x.data() , y.data() );
    } );
   onExecutorsW( S , X , "ADS::SellMatrix" , [ & ]( auto & ex ) {
    ADS::multiply( ex , L , x.data() , y.data() );
    } );
   onExecutorsW( S , X , "ADS::CsrMatrix merge" , [ & ]( auto & ex ) {
    ADS::multiply( ex , A , x.data() , y.data() , ADS::SpmvSplit::merge );
    } );
   onExecutorsW( S , X , "ADS::SellMatrix merge" , [ & ]( auto & ex ) {
    ADS::multiply( ex , L , x.data() , y.data() , ADS::SpmvSplit::merge );
    } );
   if( threads == 1 ) {
    addW( S , "seq" , "ADS::CsrMatrix (sequential)" ,
	  [ & ] { A.multiply( x.data() , y.data() ); } );
    addW( S , "seq" , "ADS::SellMatrix (sequential)" ,
	  [ & ] { L.multiply( x.data() , y.data() ); } );
    }
#if defined( _OPENMP )
   addW( S , "openmp" , "omp for rows" , [ & ] {
    const std::size_t * st = A.rowStart();
    const long m = long( n );
    #pragma omp parallel for schedule( dynamic, 256 ) num_threads( threads )
    for( long i = 0 ; i < m ; ++i ) {
     double s = 0;
     for( std::size_t k = st[ i ] ; k < st[ i + 1 ] ; ++k )
      s += A.values()[ k ] * x[ A.columns()[ k ] ];
     y[ std::size_t( i ) ] = s;
     }
    } );
#endif
#if defined( ADS_HAS_EIGEN )
   using ES = Eigen::SparseMatrix< double , Eigen::RowMajor , std::int64_t >;
   std::shared_ptr< ES > E;
   if( runs( "openmp" ) && ! ADS::bench::skip( "Eigen::SparseMatrix" ) ) {
    E = std::make_shared< ES >( long( n ) , long( n ) );
    std::vector< Eigen::Triplet< double , std::int64_t > > ET;
    for( const auto & [ i , j , v ] : T )
     ET.emplace_back( std::int64_t( i ) , std::int64_t( j ) , v );
    E->setFromTriplets( ET.begin() , ET.end() );
    E->makeCompressed();
    }
   addW( S , "openmp" , "Eigen::SparseMatrix" , [ & ] {
    Eigen::setNbThreads( threads );
    Eigen::Map< const Eigen::VectorXd > xv( x.data() , long( n ) );
    Eigen::Map< Eigen::VectorXd > yv( y.data() , long( n ) );
    yv.noalias() = *E * xv;
    } );
#endif
#if defined( ADS_HAS_PARLAY )
   addW( S , "parlay" , "parlay::parallel_for rows" , [ & ] {
    const std::size_t * st = A.rowStart();
    parlay::parallel_for( 0 , n , [ & ]( std::size_t i ) {
     double s = 0;
     for( std::size_t k = st[ i ] ; k < st[ i + 1 ] ; ++k )
      s += A.values()[ k ] * x[ A.columns()[ k ] ];
     y[ i ] = s;
     } );
    } );
#endif
   // the products by rows sum in the same order; Eigen and the SELL
   // format may differ in the last bits
   runWorks(
     bench( "spmv" ) , shape ? "powerlaw" : "uniform" , nnz , S , r ,
     [ & ] { std::fill( y.begin() , y.end() , 0.0 ); } ,
     [ & ] {
      for( std::size_t i = 0 ; i < n ; ++i )
       if( std::abs( y[ i ] - ref[ i ] ) > 1e-9 )
	return( false );
      return( true );
      } );
   }
 }

/// the products C = A B of square dense matrices of doubles, n = 1024 and
/// 2048, in nanoseconds per multiplication of entries (n^3)
void dense( int r , unsigned seed , Executors & X )
{
 for( std::size_t n : { 1024 , 2048 } ) {
  std::mt19937_64 g( seed );
  std::uniform_real_distribution< double > u( -1 , 1 );
  ADS::DenseMatrix< double > A( n , n ) , B( n , n ) , C( n , n );
  for( std::size_t i = 0 ; i < n * n ; ++i ) {
   A.data()[ i ] = u( g );
   B.data()[ i ] = u( g );
   }
  const auto ref = ADS::multiply( A , B );
  Works S;
#if defined( ADS_HAS_OPENBLAS )
  addW( S , "blas" , "OpenBLAS dgemm" , [ & ] {
   openblas_set_num_threads( threads );
   cblas_dgemm( CblasRowMajor , CblasNoTrans , CblasNoTrans , int( n ) ,
		int( n ) ,
		int( n ) , 1.0 , A.data() , int( n ) , B.data() , int( n ) ,
		0.0 ,
		C.data() , int( n ) );
   } );
#endif
  onExecutorsW( S , X , "ADS::gemm" , [ & ]( auto & ex ) {
   ADS::gemm( ex , n , n , n , 1.0 , A.data() , n , B.data() , n , 0.0 ,
	      C.data() , n );
   } );
  if( threads == 1 )
   addW( S , "seq" , "ADS::gemm (sequential)" , [ & ] {
    ADS::gemm( n , n , n , 1.0 , A.data() , n , B.data() , n , 0.0 , C.data() ,
	       n );
    } );
#if defined( ADS_HAS_EIGEN )
  addW( S , "openmp" , "Eigen::Matrix" , [ & ] {
   using M =
     Eigen::Matrix< double , Eigen::Dynamic , Eigen::Dynamic ,
		    Eigen::RowMajor >;
   Eigen::setNbThreads( threads );
   Eigen::Map< const M > a( A.data() , long( n ) , long( n ) ) ,
     b( B.data() , long( n ) , long( n ) );
   Eigen::Map< M > c( C.data() , long( n ) , long( n ) );
   c.noalias() = a * b;
   } );
#endif
  runWorks(
    bench( "gemm" ) , "double" , n * n * n , S , r ,
    [ & ] { std::fill( C.data() , C.data() + n * n , 0.0 ); } ,
    [ & ] {
     for( std::size_t i = 0 ; i < n * n ; ++i )
      if( std::abs( C.data()[ i ] - ref.data()[ i ] ) > 1e-9 )
       return( false );
     return( true );
     } );
  }
 }

/*--------------------------------------------------------------------------*/
/*-------------------------------- GRAPHS ----------------------------------*/
/*--------------------------------------------------------------------------*/

/// the edges of an unoriented graph of 2^scale nodes and 16 edges per node:
/// at random ("uniform"), or by the recursive matrix of Kronecker with the
/// parameters of the Graph 500, a = 0.57 , b = c = 0.19 ("kronecker"), the
/// names of the nodes shuffled; no loop
std::vector< std::pair< int , int > > edges( int scale , bool kron ,
					    unsigned seed )
{
 std::mt19937_64 g( seed );
 const int n = 1 << scale;
 std::vector< int > name( static_cast< std::size_t >( n ) );
 std::iota( name.begin() , name.end() , 0 );
 std::shuffle( name.begin() , name.end() , g );
 std::vector< std::pair< int , int > > E;
 std::uniform_real_distribution< double > u( 0 , 1 );
 for( std::size_t e = 0 ; e < 16 * std::size_t( n ) ; ++e ) {
  int a = 0 , b = 0;
  if( kron )
   for( int l = 0 ; l < scale ; ++l ) {
    // the quadrant: a ( 0 , 0 ), b ( 0 , 1 ), c ( 1 , 0 ), d ( 1 , 1 )
    const double x = u( g );
    a = 2 * a + int( x >= 0.76 );
    b = 2 * b + int( ( ( x >= 0.57 ) && ( x < 0.76 ) ) || ( x >= 0.95 ) );
    }
  else {
   a = int( g() % unsigned( n ) );
   b = int( g() % unsigned( n ) );
   }
  if( a != b )
   E.emplace_back( name[ std::size_t( a ) ] , name[ std::size_t( b ) ] );
  }
 return( E );
 }

/// the visit in breadth from a node of the largest component and the
/// connected components, on graphs of 2^scale nodes, in nanoseconds per
/// arc
void graphs( const std::vector< int > & scales , int r , unsigned seed ,
	     Executors & X )
{
 using G = ADS::StaticGraph<>;
 for( int scale : scales )
  for( bool kron : { false , true } ) {
   const auto E = edges( scale , kron , seed );
   const G g( 1 << scale , E , false );
   const int n = g.n();
   const std::size_t arcs = std::size_t( g.arcs() );
   // the source: the node of largest degree
   int src = 0;
   for( int v = 0 ; v < n ; ++v )
    if( g.degree( v ) > g.degree( src ) )
     src = v;
   ADS::Sequential seq;
   const auto ref = ADS::bfsDistances( seq , g , src );
   const auto lab = ADS::connectedComponents( seq , g );
   std::size_t reached = 0 , comps = 0;
   for( int v = 0 ; v < n ; ++v ) {
    reached += ref[ std::size_t( v ) ] >= 0;
    comps += lab[ std::size_t( v ) ] == v;
    }
   const char * c = kron ? "kronecker" : "uniform";
   std::vector< int > dist , comp;
   std::size_t count = 0;
#if defined( ADS_HAS_GAPBS )
   pvector< NodeID > parents;  // the result of a program of GAPBS
   std::unique_ptr< Graph > gg;
   const bool gap = ! ADS::bench::skip( "gapbs DOBFS" ) |
		    ! ADS::bench::skip( "gapbs DOBFS A/A" ) |
		    ! ADS::bench::skip( "gapbs Afforest" ) |
		    ! ADS::bench::skip( "gapbs Afforest A/A" ) |
		    ! ADS::bench::skip( "gapbs ShiloachVishkin" );
   if( runs( "openmp" ) && gap ) {
    NodeID * neighs = new NodeID[ arcs ];
    pvector< SGOffset > off( std::size_t( n ) + 1 );
    for( int v = 0 ; v <= n ; ++v )
     off[ std::size_t( v ) ] = g.offsets()[ v ];
    std::copy( g.arcData() , g.arcData() + arcs , neighs );
    gg =
      std::make_unique< Graph >( n , Graph::GenIndex( off , neighs ) ,
				 neighs );
    }
#endif
#if defined( ADS_HAS_PARLAY_EXAMPLES )
   parlay::sequence< parlay::sequence< int > > pg;
   if( runs( "parlay" ) && ! ADS::bench::skip( "parlay BFS_ligra" ) )
    pg = parlay::tabulate( std::size_t( n ) , [ & ]( std::size_t v ) {
     return( parlay::to_sequence( g.out( int( v ) ) ) );
     } );
#endif
   {
    Works S;
#if defined( ADS_HAS_GAPBS )
    // the parents kept, and counted by the check, out of the time
    addW( S , "openmp" , "gapbs DOBFS" ,
	  [ & ] { parents = gapbsBfs::DOBFS( *gg , src ); } );
#endif
    onExecutorsW( S , X , "ADS::bfsDistances" , [ & ]( auto & ex ) {
     dist = ADS::bfsDistances( ex , g , src );
     } );
    if( threads == 1 )
     addW( S , "seq" , "ADS::bfsDistances (sequential)" ,
	   [ & ] { dist = ADS::bfsDistances( seq , g , src ); } );
#if defined( ADS_HAS_PARLAY_EXAMPLES )
    addW( S , "parlay" , "parlay BFS_ligra" , [ & ] {
     const auto F = BFS( src , pg , pg );
     count = 0;
     for( const auto & f : F )
      count += f.size();
     } );
#endif
    runWorks(
      bench( "bfs" ) , c , arcs , S , r ,
      [ & ] {
       dist.clear();
       count = 0;
#if defined( ADS_HAS_GAPBS )
       parents = pvector< NodeID >();
#endif
       } ,
      [ & ] {
#if defined( ADS_HAS_GAPBS )
       if( parents.size() > 0 )
	count =
	  std::size_t( std::count_if( parents.begin() , parents.end() ,
				      []( auto x ) { return( x >= 0 ); } ) );
#endif
       return( dist.empty() ? count == reached : dist == ref );
       } );
    }
   // the visit brought up to date after the insertion of n / 1024 arcs
   // at random, against the visits from scratch of the graph with them
   {
    std::mt19937_64 rg( seed + 1 );
    std::vector< std::pair< int , int > > A , E2 = E;
    for( int k = 0 ; k < std::max( n / 1024 , 1 ) ; ++k ) {
     const int u = int( rg() % unsigned( n ) ) ,
	       v = int( rg() % unsigned( n ) );
     if( u != v )
      A.emplace_back( u , v );
     }
    E2.insert( E2.end() , A.begin() , A.end() );
    const G h( n , E2 , false );
    const std::size_t harcs = std::size_t( h.arcs() );
    const auto href = ADS::bfsDistances( seq , h , src );
    Works S;
#if defined( ADS_HAS_GAPBS )
    std::unique_ptr< Graph > hg;
    if( runs( "openmp" ) && ! ADS::bench::skip( "gapbs DOBFS" ) ) {
     NodeID * neighs = new NodeID[ harcs ];
     pvector< SGOffset > off( std::size_t( n ) + 1 );
     for( int v = 0 ; v <= n ; ++v )
      off[ std::size_t( v ) ] = h.offsets()[ v ];
     std::copy( h.arcData() , h.arcData() + harcs , neighs );
     hg =
       std::make_unique< Graph >( n , Graph::GenIndex( off , neighs ) ,
				  neighs );
     }
    addW( S , "openmp" , "gapbs DOBFS" ,
	  [ & ] { parents = gapbsBfs::DOBFS( *hg , src ); } );
#endif
    onExecutorsW( S , X , "ADS::bfsInsertArcs" , [ & ]( auto & ex ) {
     ( void )ADS::bfsInsertArcs(
       ex , h , std::span< const std::pair< int , int > >( A ) , dist );
     } );
    onExecutorsW( S , X , "ADS::bfsDistances" , [ & ]( auto & ex ) {
     dist = ADS::bfsDistances( ex , h , src );
     } );
    runWorks(
      bench( "bfs-insert" ) , c , harcs , S , r ,
      [ & ] {
       dist = ref;  // the distances before the insertions
#if defined( ADS_HAS_GAPBS )
       parents = pvector< NodeID >();
#endif
       } ,
      [ & ] {
#if defined( ADS_HAS_GAPBS )
       if( parents.size() > 0 )
	return(
	  std::size_t(
	    std::count_if( parents.begin() , parents.end() ,
			   []( auto x ) { return( x >= 0 ); } ) ) ==
	  std::size_t( std::count_if( href.begin() , href.end() ,
				      []( int x ) { return( x >= 0 ); } ) ) );
#endif
       return( dist == href );
       } );
    }
   {
    Works S;
#if defined( ADS_HAS_GAPBS )
    // the labels kept, and their distinct values counted by the check,
    // out of the time
    auto distinct = [ & ]( const auto & p ) {
     std::vector< int > q( p.begin() , p.end() );
     std::sort( q.begin() , q.end() );
     return( std::size_t( std::unique( q.begin() , q.end() ) - q.begin() ) );
     };
    addW( S , "openmp" , "gapbs Afforest" ,
	  [ & ] { parents = gapbsCc::Afforest( *gg ); } );
#endif
    onExecutorsW( S , X , "ADS::connectedComponents" , [ & ]( auto & ex ) {
     comp = ADS::connectedComponents( ex , g );
     } );
    if( threads == 1 )
     addW( S , "seq" , "ADS::connectedComponents (sequential)" ,
	   [ & ] { comp = ADS::connectedComponents( seq , g ); } );
#if defined( ADS_HAS_GAPBS )
    addW( S , "openmp" , "gapbs ShiloachVishkin" ,
	  [ & ] { parents = gapbsSv::ShiloachVishkin( *gg ); } );
#endif
    runWorks(
      bench( "cc" ) , c , arcs , S , r ,
      [ & ] {
       comp.clear();
       count = 0;
#if defined( ADS_HAS_GAPBS )
       parents = pvector< NodeID >();
#endif
       } ,
      [ & ] {
#if defined( ADS_HAS_GAPBS )
       if( parents.size() > 0 )
	count = distinct( parents );
#endif
       return( comp.empty() ? count == comps : comp == lab );
       } );
    }
   }
 }

/*--------------------------------------------------------------------------*/
/*---------------------------- BICONNECTIVITY ------------------------------*/
/*--------------------------------------------------------------------------*/

/// the blocks and the cut nodes of graphs of 2^scale nodes: those of
/// graphs(), a sparse graph at random of 2 edges per node (many blocks and
/// bridges) and a grid of side 2^( scale / 2 ) with 30% of its edges
/// removed at random (a proxy of a road network, of large diameter), in
/// nanoseconds per arc; ADS_BCC_DUMP, if it names a directory, receives
/// each graph in the format of the adjacency graphs of GBBS, for its
/// programs
std::vector< std::pair< int , int > > grid( int side , unsigned seed );

void bcc( const std::vector< int > & scales , int r , unsigned seed ,
	  Executors & X )
{
 using G = ADS::StaticGraph<>;
 for( int scale : scales )
  for( int kind : { 0 , 1 , 2 , 3 } ) {
   std::vector< std::pair< int , int > > E;
   int n = 1 << scale;
   if( kind < 2 )
    E = edges( scale , kind == 1 , seed );
   else if( kind == 2 ) {
    std::mt19937_64 g( seed );
    for( std::size_t e = 0 ; e < 2 * std::size_t( n ) ; ++e ) {
     const int a = int( g() % unsigned( n ) ) , b = int( g() % unsigned( n ) );
     if( a != b )
      E.emplace_back( a , b );
     }
    }
   else {
    const int side = 1 << ( scale / 2 );
    n = side * side;
    std::mt19937_64 g( seed );
    for( const auto & e : grid( side , seed ) )
     if( g() % 10 >= 3 )
      E.push_back( e );
    }
   const G g( n , E , false );
   const std::size_t arcs = std::size_t( g.arcs() );
   const char * c = kind == 0   ? "uniform"
		    : kind == 1 ? "kronecker"
		    : kind == 2 ? "sparse"
				: "grid";
   if( const char * dump = std::getenv( "ADS_BCC_DUMP" ) ) {
    const std::string f =
      std::string( dump ) + "/" + c + std::to_string( scale ) + ".adj";
    if( std::FILE * o = std::fopen( f.c_str() , "w" ) ) {
     std::fprintf( o , "AdjacencyGraph\n%d\n%zu\n" , n , arcs );
     for( int v = 0 ; v < n ; ++v )
      std::fprintf( o , "%d\n" , g.offsets()[ v ] );
     for( std::size_t k = 0 ; k < arcs ; ++k )
      std::fprintf( o , "%d\n" , g.arcData()[ k ] );
     std::fclose( o );
     std::printf( "# dump\t%s\n" , f.c_str() );
     }
    }
   ADS::Sequential seq;
   const ADS::BiconnectedComponents ref = ADS::biconnectedComponents( g );
   ADS::BiconnectedComponents out;
   Works S;
   onExecutorsW( S , X , "ADS::biconnectedComponents" , [ & ]( auto & ex ) {
    out = ADS::biconnectedComponents( ex , g );
    } );
   if( threads == 1 )
    addW( S , "seq" , "ADS::biconnectedComponents (Hopcroft-Tarjan)" ,
	  [ & ] { out = ADS::biconnectedComponents( g ); } );
#if defined( ADS_HAS_FASTBCC )
   // FAST-BCC of its authors on its own copy of the graph, made once, its
   // answer checked by its counts of the blocks and of the cut nodes
   void * fb = nullptr;
   bool fast = false;
   if( runs( "parlay" ) && ! ADS::bench::skip( "FAST-BCC" ) )
    fb = fastbcc_authors::make( n , g.offsets() , g.arcData() );
   const std::size_t cuts = ref.cutNodes().size();
   addW( S , "parlay" , "FAST-BCC" , [ & ] {
    fastbcc_authors::run( fb );
    fast = true;
    } );
#endif
   runWorks(
     bench( "bcc" ) , c , arcs , S , r ,
     [ & ] {
      out = ADS::BiconnectedComponents();
#if defined( ADS_HAS_FASTBCC )
      fast = false;
      if( fb )
       fastbcc_authors::clear( fb );
#endif
      } ,
     [ & ] {
#if defined( ADS_HAS_FASTBCC )
      if( fast )
       return(
	 ( fastbcc_authors::blocks( fb ) == std::size_t( ref.blocks() ) ) &&
	 ( fastbcc_authors::cutNodes( fb ) == cuts ) );
#endif
      return( out.sameBlocks( ref ) );
      } );
#if defined( ADS_HAS_FASTBCC )
   if( fb )
    fastbcc_authors::destroy( fb );
#endif
   }
 }

/*--------------------------------------------------------------------------*/
/*---------------------------- SHORTEST PATHS ------------------------------*/
/*--------------------------------------------------------------------------*/

/// the edges of a grid of side x side nodes, each joined to the next one in
/// its row and in its column, the names of the nodes shuffled
std::vector< std::pair< int , int > > grid( int side , unsigned seed )
{
 std::mt19937_64 g( seed );
 std::vector< int > name( std::size_t( side ) * std::size_t( side ) );
 std::iota( name.begin() , name.end() , 0 );
 std::shuffle( name.begin() , name.end() , g );
 std::vector< std::pair< int , int > > E;
 for( int i = 0 ; i < side ; ++i )
  for( int j = 0 ; j < side ; ++j ) {
   const std::size_t v =
     std::size_t( i ) * std::size_t( side ) + std::size_t( j );
   if( j + 1 < side )
    E.emplace_back( name[ v ] , name[ v + 1 ] );
   if( i + 1 < side )
    E.emplace_back( name[ v ] , name[ v + std::size_t( side ) ] );
   }
 return( E );
 }

/// the shortest paths from the node of largest degree of the graphs of
/// 2^scale nodes of graphs() and of a grid, with integer costs in
/// [ 1 , 255 ], in nanoseconds per arc; ADS_SSSP_DELTA and ADS_SSSP_RHO
/// set the parameters (default 32 and 2^20, 256 and 2^12 on the grid), and
/// ADS_SSSP_CASE one graph alone (e.g., kronecker20)
void sssp( const std::vector< int > & scales , int r , unsigned seed ,
	   Executors & X )
{
 using G = ADS::StaticGraph< int >;
 const char * ed = std::getenv( "ADS_SSSP_DELTA" );
 const char * er = std::getenv( "ADS_SSSP_RHO" );
 for( int scale : scales )
  for( int kind = 0 ; kind < 3 ; ++kind ) {
   const std::string name = std::string( kind == 0   ? "uniform"
					 : kind == 1 ? "kronecker"
						     : "grid" ) +
			    std::to_string( scale );
   if( const char * only = std::getenv( "ADS_SSSP_CASE" ) )
    if( name != only )
     continue;
   const auto U = kind == 2 ? grid( 1 << ( scale / 2 ) , seed )
			    : edges( scale , kind == 1 , seed );
   const int n = kind == 2 ? 1 << ( 2 * ( scale / 2 ) ) : 1 << scale;
   std::mt19937_64 gw( seed + 1 );
   std::vector< std::tuple< int , int , int > > E;
   E.reserve( U.size() );
   for( const auto & [ a , b ] : U )
    E.emplace_back( a , b , 1 + int( gw() % 255 ) );
   const G g( n , E , false );
   const std::size_t arcs = std::size_t( g.arcs() );
   int src = 0;
   for( int v = 0 ; v < n ; ++v )
    if( g.degree( v ) > g.degree( src ) )
     src = v;
   const int delta = ed ? std::atoi( ed ) : kind == 2 ? 256 : 32;
   const std::size_t rho = er ? std::size_t( std::atoll( er ) )
			      : std::size_t( 1 ) << ( kind == 2 ? 12 : 20 );
   const auto ref = ADS::johnson( g , src ).d;
   // the graph in the format of the weighted adjacency graphs of GBBS, for
   // its programs, if ADS_SSSP_DUMP names a directory
   if( const char * dump = std::getenv( "ADS_SSSP_DUMP" ) ) {
    const std::string f = std::string( dump ) + "/" +
			  ( kind == 0   ? "uniform"
			    : kind == 1 ? "kronecker"
					: "grid" ) +
			  std::to_string( scale ) + ".adj";
    if( std::FILE * o = std::fopen( f.c_str() , "w" ) ) {
     std::fprintf( o , "WeightedAdjacencyGraph\n%d\n%zu\n" , n , arcs );
     for( int v = 0 ; v < n ; ++v )
      std::fprintf( o , "%d\n" , g.offsets()[ v ] );
     for( std::size_t k = 0 ; k < arcs ; ++k )
      std::fprintf( o , "%d\n" , g.arcData()[ k ].to );
     for( std::size_t k = 0 ; k < arcs ; ++k )
      std::fprintf( o , "%d\n" , g.arcData()[ k ].w );
     std::fclose( o );
     std::printf( "# dump\t%s\t%d\t%d\n" , f.c_str() , src , delta );
     }
    }
   const char * c = kind == 0 ? "uniform" : kind == 1 ? "kronecker" : "grid";
   std::vector< int > dist;
#if defined( ADS_HAS_GAPBS )
   std::unique_ptr< WGraph > gg;
   if( runs( "openmp" ) && ( ! ADS::bench::skip( "gapbs DeltaStep" ) ||
			     ! ADS::bench::skip( "gapbs DeltaStep A/A" ) ) ) {
    WNode * neighs = new WNode[ arcs ];
    pvector< SGOffset > off( std::size_t( n ) + 1 );
    for( int v = 0 ; v <= n ; ++v )
     off[ std::size_t( v ) ] = g.offsets()[ v ];
    for( std::size_t k = 0 ; k < arcs ; ++k )
     neighs[ k ] = WNode( g.arcData()[ k ].to , g.arcData()[ k ].w );
    gg =
      std::make_unique< WGraph >( n , WGraph::GenIndex( off , neighs ) ,
				  neighs );
    }
#endif
#if defined( ADS_HAS_PARLAY_EXAMPLES )
   parlay::sequence< parlay::sequence< std::pair< int , int > > > pg;
   if( runs( "parlay" ) && ! ADS::bench::skip( "parlay bucketed_dijkstra" ) )
    // by the offsets, since ParlayLib takes a range as random access only
    // by its legacy category, which that of the cursors of g.out() is not
    pg = parlay::tabulate( std::size_t( n ) , [ & ]( std::size_t v ) {
     const auto b = std::size_t( g.offsets()[ v ] );
     const auto d = std::size_t( g.offsets()[ v + 1 ] ) - b;
     return( parlay::tabulate( d , [ & , b ]( std::size_t k ) {
      const auto & a = g.arcData()[ b + k ];
      return( std::pair< int , int >( a.to , a.w ) );
      } ) );
     } );
#endif
   Works S;
   onExecutorsW( S , X , "ADS::deltaStepping" , [ & ]( auto & ex ) {
    dist = ADS::deltaStepping( ex , g , src , delta );
    } );
   onExecutorsW( S , X , "ADS::rhoStepping" , [ & ]( auto & ex ) {
    dist = ADS::rhoStepping( ex , g , src , rho );
    } );
   // the interleaved layout of the arcs, against the separate one above
   // and its row A/A
   const ADS::StaticGraph< int , ADS::ArcLayout::Interleaved > gi( n , E ,
								  false );
   onExecutorsW( S , X , "ADS::deltaStepping interleaved" ,
		 [ & ]( auto & ex ) {
    dist = ADS::deltaStepping( ex , gi , src , delta );
    } );
   onExecutorsW( S , X , "ADS::rhoStepping interleaved" , [ & ]( auto & ex ) {
    dist = ADS::rhoStepping( ex , gi , src , rho );
    } );
#if defined( ADS_HAS_GAPBS )
   addW( S , "openmp" , "gapbs DeltaStep" , [ & ] {
    const auto p = gapbsSssp::DeltaStep( *gg , src , delta );
    dist.assign( p.begin() , p.end() );
    for( auto & x : dist )
     if( x == gapbsSssp::kDistInf )
      x = ADS::infinity< int >();
    } );
#endif
#if defined( ADS_HAS_PARLAY_EXAMPLES )
   addW( S , "parlay" , "parlay bucketed_dijkstra" , [ & ] {
    const auto F = bucketed_dijkstra( src , pg );
    dist.assign( std::size_t( n ) , ADS::infinity< int >() );
    for( std::size_t d = 0 ; d < F.size() ; ++d )
     for( const int v : F[ d ] )
      dist[ std::size_t( v ) ] = int( d );
    } );
#endif
   if( threads == 1 )
    addW( S , "seq" , "ADS::johnson (sequential)" ,
	  [ & ] { dist = ADS::johnson( g , src ).d; } );
   runWorks(
     bench( "sssp" ) , c , arcs , S , r , [ & ] { dist.clear(); } ,
     [ & ] { return( dist == ref ); } );
   }
 }

/*--------------------------------------------------------------------------*/
/*------------------------------- SUCCINCT ---------------------------------*/
/*--------------------------------------------------------------------------*/

/// the items x, of b bytes each, into the file ADS_WAVELET_DUMP/name, for
/// the programs of pwm, if ADS_WAVELET_DUMP names a directory
template< class V >
void dumpItems( const V & x , int b , const std::string & name )
{
 const char * dir = std::getenv( "ADS_WAVELET_DUMP" );
 if( ! dir )
  return;
 const std::string f = std::string( dir ) + "/" + name;
 if( std::FILE * o = std::fopen( f.c_str() , "wb" ) ) {
  for( const auto v : x ) {
   const std::uint64_t u = std::uint64_t( v );
   std::fwrite( &u , std::size_t( b ) , 1 , o );  // little endian
   }
  std::fclose( o );
  std::printf( "# dump\t%s\n" , f.c_str() );
  }
 }

/// the builds of the directories of rank and select of 64 n random bits,
/// per bit, of the wavelet matrices of n integers and of the wavelet trees
/// of Huffman of n symbols, per item
void succinct( const std::vector< std::size_t > & sizes , int r ,
	       unsigned seed ,
	       Executors & X )
{
 for( std::size_t n : sizes ) {
  std::mt19937_64 g( seed );
  {
   const std::size_t m = 64 * n;
   ADS::BitVector b( m );
   std::vector< ADS::Word > W( n );
   for( auto & w : W )
    w = g();
   for( std::size_t i = 0 ; i < m ; ++i )
    if( ( W[ i / 64 ] >> ( i % 64 ) ) & 1 )
     b.set( i );
   const ADS::RankSelect ref( b );
   std::size_t ones = 0 , check = 0;
   auto probe = [ & ]( const auto & s ) {
    ones = s.ones();
    check = s.select1( ones / 2 + 1 ) + s.select0( s.zeros() / 3 + 1 ) +
	    s.rank1( m / 3 );
    };
   const std::size_t want = ref.select1( ref.ones() / 2 + 1 ) +
			    ref.select0( ref.zeros() / 3 + 1 ) +
			    ref.rank1( m / 3 );
   const std::span< const ADS::Word > ws( W );
   Works S;
   onExecutorsW( S , X , "ADS::RankSelect" , [ & ]( auto & ex ) {
    probe( ADS::RankSelect( ex , ws , m ) );
    } );
   onExecutorsW( S , X , "ADS::CompactRankSelect" , [ & ]( auto & ex ) {
    probe( ADS::CompactRankSelect( ex , ws , m ) );
    } );
   if( threads == 1 ) {
    addW( S , "seq" , "ADS::RankSelect (sequential)" ,
	  [ & ] { probe( ADS::RankSelect( ws , m ) ); } );
    addW( S , "seq" , "ADS::CompactRankSelect (sequential)" ,
	  [ & ] { probe( ADS::CompactRankSelect( ws , m ) ); } );
    }
#if defined( ADS_HAS_SDSL )
   sdsl::bit_vector sb( m );
   std::copy( W.begin() , W.end() , sb.data() );
   addW( S , "sdsl" , "sdsl rank_support_v5+select_support_mcl" , [ & ] {
    sdsl::bit_vector v( sb );
    sdsl::rank_support_v5<> rk( &v );
    sdsl::select_support_mcl< 1 > s1( &v );
    sdsl::select_support_mcl< 0 > s0( &v );
    ones = rk( m );
    check = s1( ones / 2 + 1 ) + s0( ( m - ones ) / 3 + 1 ) + rk( m / 3 );
    } );
#endif
   runWorks(
     bench( "build rank/select" ) , "50%" , m , S , r ,
     [ & ] { ones = check = 0; } ,
     [ & ] { return( ( ones == ref.ones() ) && ( check == want ) ); } );
   }
  for( int w : { 8 , 16 , 32 } ) {
   std::vector< std::uint64_t > x( n );
   for( auto & v : x )
    v = g() >> ( 64 - w );
   dumpItems( x , w / 8 , "wm" + std::to_string( w ) + ".bin" );
   const ADS::WaveletMatrix ref( x , w );
   std::size_t bits = 0;
   std::uint64_t probe = 0;
   const std::uint64_t want = ref.access( n / 3 ) + ref.rank( x[ 7 ] , n / 2 );
   // the items also in the type of their width, read as they are
   const std::vector< std::uint8_t > x8( x.begin() , x.end() );
   const std::vector< std::uint16_t > x16( x.begin() , x.end() );
   const std::vector< std::uint32_t > x32( x.begin() , x.end() );
   auto narrow = [ & ]( auto && make ) {
    return( w == 8    ? make( std::span< const std::uint8_t >( x8 ) )
	     : w == 16 ? make( std::span< const std::uint16_t >( x16 ) )
		       : make( std::span< const std::uint32_t >( x32 ) ) );
    };
   Works S;
   onExecutorsW( S , X , "ADS::WaveletMatrix" , [ & ]( auto & ex ) {
    const ADS::WaveletMatrix M( ex , x , w );
    bits = M.sizeInBits();
    probe = M.access( n / 3 ) + M.rank( x[ 7 ] , n / 2 );
    } );
   onExecutorsW( S , X , "ADS::WaveletMatrix narrow" , [ & ]( auto & ex ) {
    narrow( [ & ]( auto y ) {
     const ADS::WaveletMatrix M( ex , y , w );
     bits = M.sizeInBits();
     probe = M.access( n / 3 ) + M.rank( x[ 7 ] , n / 2 );
     return( 0 );
     } );
    } );
   if( threads == 1 )
    addW( S , "seq" , "ADS::WaveletMatrix (sequential)" , [ & ] {
     const ADS::WaveletMatrix M( x , w );
     bits = M.sizeInBits();
     probe = M.access( n / 3 ) + M.rank( x[ 7 ] , n / 2 );
     } );
#if defined( ADS_HAS_SDSL )
   sdsl::int_vector<> iv( n , 0 , std::uint8_t( w ) );
   for( std::size_t i = 0 ; i < n ; ++i )
    iv[ i ] = x[ i ];
   addW( S , "sdsl" , "sdsl::wm_int" , [ & ] {
    sdsl::wm_int<> M;
    sdsl::construct_im( M , iv );
    bits = ref.sizeInBits();
    probe = M[ n / 3 ] + M.rank( n / 2 , x[ 7 ] );
    } );
#endif
   runWorks(
     bench( "build wavelet matrix" ) , std::to_string( w ) + " bits" , n , S ,
     r ,
     [ & ] {
      bits = 0;
      probe = 0;
      } ,
     [ & ] { return( ( bits == ref.sizeInBits() ) && ( probe == want ) ); } );
   }
  for( int kind = 0 ; kind < 2 ; ++kind ) {
   std::vector< std::uint32_t > x( n );
   std::geometric_distribution< std::uint32_t > geo( 0.2 );
   for( auto & v : x )
    v = kind == 0 ? std::min< std::uint32_t >( geo( g ) , 255 )
		  : std::uint32_t( g() >> 48 );
   dumpItems( x , kind == 0 ? 1 : 2 , kind == 0 ? "huff8.bin" : "huff16.bin" );
   using T = ADS::HuffmanWaveletTree<>;
   const T ref( x );
   std::size_t bits = 0 , probe = 0;
   const std::size_t want = ref.access( n / 3 ) + ref.rank( x[ 7 ] , n / 2 );
   Works S;
   onExecutorsW( S , X , "ADS::HuffmanWaveletTree" , [ & ]( auto & ex ) {
    const T M( ex , x );
    bits = M.sizeInBits();
    probe = M.access( n / 3 ) + M.rank( x[ 7 ] , n / 2 );
    } );
   if( threads == 1 )
    addW( S , "seq" , "ADS::HuffmanWaveletTree (sequential)" , [ & ] {
     const T M( x );
     bits = M.sizeInBits();
     probe = M.access( n / 3 ) + M.rank( x[ 7 ] , n / 2 );
     } );
#if defined( ADS_HAS_SDSL )
   sdsl::int_vector<> iv( n , 0 , std::uint8_t( kind == 0 ? 8 : 16 ) );
   for( std::size_t i = 0 ; i < n ; ++i )
    iv[ i ] = x[ i ];
   addW( S , "sdsl" , "sdsl::wt_huff_int" , [ & ] {
    sdsl::wt_huff_int<> M;
    sdsl::construct_im( M , iv );
    bits = ref.sizeInBits();
    probe = M[ n / 3 ] + M.rank( n / 2 , x[ 7 ] );
    } );
#endif
   runWorks(
     bench( "build huffman wavelet tree" ) ,
     kind == 0 ? "8 bits skewed" : "16 bits" , n , S , r ,
     [ & ] {
      bits = 0;
      probe = 0;
      } ,
     [ & ] { return( ( bits == ref.sizeInBits() ) && ( probe == want ) ); } );
   }
  }
 }

/*--------------------------------------------------------------------------*/
/*--------------------------------- TEXTS ----------------------------------*/
/*--------------------------------------------------------------------------*/

/// n random symbols of 4 letters (kind 0, "dna") or a text of words of a
/// Zipf law (kind 1, "words")
std::string benchText( std::size_t n , int kind , unsigned seed )
{
 std::mt19937_64 g( seed );
 std::string T;
 if( kind == 0 )
  for( std::size_t i = 0 ; i < n ; ++i )
   T += "acgt"[ g() % 4 ];
 else {
  std::vector< std::string > W;
  for( int w = 0 ; w < 5000 ; ++w ) {
   std::string s;
   for( int l = 0 ; l < 2 + int( g() % 8 ) ; ++l )
    s += char( 'a' + g() % 26 );
   W.push_back( s );
   }
  while( T.size() < n ) {
   const double x = std::uniform_real_distribution<>( 0 , 1 )( g );
   T += W[ std::min< std::size_t >(
     4999 , std::size_t( std::pow( 5000.0 , x ) ) - 1 ) ];
   T += ' ';
   }
  T.resize( n );
  }
 return( T );
 }

/// the LCP array from the suffix array of n random symbols of 4 letters
/// ("dna") and of a text of words of a Zipf law ("words"), in nanoseconds
/// per symbol
void texts( const std::vector< std::size_t > & sizes , int r , unsigned seed ,
	    Executors & X )
{
 for( std::size_t n : sizes )
  for( int kind = 0 ; kind < 2 ; ++kind ) {
   const std::string T = benchText( n , kind , seed );
   const auto SA = ADS::suffixArray< std::uint32_t >( T );
   const auto ref = ADS::lcpArrayPhi( T , SA );
   std::vector< std::uint32_t > L;
   Works S;
   onExecutorsW( S , X , "ADS::lcpArrayPhi" ,
		 [ & ]( auto & ex ) { L = ADS::lcpArrayPhi( ex , T , SA ); } );
   if( threads == 1 )
    addW( S , "seq" , "ADS::lcpArrayPhi (sequential)" ,
	  [ & ] { L = ADS::lcpArrayPhi( T , SA ); } );
#if defined( ADS_HAS_PARLAY_EXAMPLES )
   addW( S , "parlay" , "parlay lcp" , [ & ] {
    const auto P = lcp( T , SA );
    L.assign( P.begin() , P.end() );
    } );
#endif
   runWorks(
     bench( "lcp" ) , kind ? "words" : "dna" , n , S , r ,
     [ & ] { L.clear(); } ,
     [ & ] { return( L == ref ); } );
   }
 }

/// the suffix array of the same texts, of 32 bits, in nanoseconds per
/// symbol: suffixArray( ex , T ) of ADS on each executor and its prefix
/// doubling alone on OpenMP, against the suffix_array of the examples of
/// ParlayLib and libsais_omp(), and the sequential SA-IS of ADS when t = 1
void suffixes( const std::vector< std::size_t > & sizes , int r ,
	       unsigned seed ,
	       Executors & X )
{
 for( std::size_t n : sizes )
  for( int kind = 0 ; kind < 2 ; ++kind ) {
   const std::string T = benchText( n , kind , seed );
   const auto ref = ADS::suffixArray< std::uint32_t >( T );
   std::vector< std::uint32_t > A;
   Works S;
   onExecutorsW( S , X , "ADS::suffixArray" ,
		 [ & ]( auto & ex ) { A = ADS::suffixArray( ex , T ); } );
#if defined( _OPENMP )
   addW( S , "openmp" , "ADS::suffixArray doubling OpenMP" , [ & ] {
    A = ADS::detail::suffixDoubling< std::uint32_t >( X.omp() , T );
    } );
#endif
   if( threads == 1 )
    addW( S , "seq" , "ADS::suffixArray (sequential)" ,
	  [ & ] { A = ADS::suffixArray< std::uint32_t >( T ); } );
#if defined( ADS_HAS_PARLAY_EXAMPLES )
   addW( S , "parlay" , "parlay suffix_array" , [ & ] {
    const auto P = suffix_array( T );
    A.assign( P.begin() , P.end() );
    } );
#endif
#if defined( ADS_HAS_LIBSAIS_OMP )
   addW( S , "openmp" , "libsais_omp" , [ & ] {
    A.resize( n );
    libsais_omp( reinterpret_cast< const std::uint8_t * >( T.data() ) ,
		 reinterpret_cast< std::int32_t * >( A.data() ) ,
		 std::int32_t( n ) , 0 , nullptr , std::int32_t( threads ) );
    } );
#endif
   runWorks(
     bench( "suffix array" ) , kind ? "words" : "dna" , n , S , r ,
     [ & ] { A.clear(); } , [ & ] { return( A == ref ); } );
   }
 }

/// the primitives of ParallelPrimitives.h on n items, in nanoseconds per
/// item, against those of ParlayLib: the filter of the multiples of 3 among
/// integers at random (filter against parlay::filter), the histogram of
/// keys in [ 0 , 256 ) and in [ 0 , n ) (histogram against
/// parlay::histogram_by_index), the stable sort of pairs of 64 bits by keys
/// of 32 bits (integerSort against parlay::stable_integer_sort), the
/// groups of the keys of a Zipf law (groupByKey against
/// parlay::group_by_key, whose results are compared as maps of the sizes),
/// the random permutation (randomPermutation against
/// parlay::random_permutation, checked as a permutation) and the tokens of
/// the text of words (tokens against parlay::tokens, checked by their count)
void primitives( const std::vector< std::size_t > & sizes , int r ,
		 unsigned seed , Executors & X )
{
 for( std::size_t n : sizes ) {
  std::mt19937_64 g( seed );
  std::vector< std::uint64_t > A( n );
  for( auto & x : A )
   x = g();
  std::size_t c = 0;
  {  // filter
   std::size_t e = 0;
   for( auto x : A )
    e += x % 3 == 0;
   Works S;
   onExecutorsW( S , X , "ADS::filter" , [ & ]( auto & ex ) {
    c = ADS::filter( ex , A , []( std::uint64_t x ) { return( x % 3 == 0 ); } )
	  .size();
    } );
#if defined( ADS_HAS_PARLAY )
   addW( S , "parlay" , "parlay::filter" , [ & ] {
    c = parlay::filter( A , []( std::uint64_t x ) { return( x % 3 == 0 ); } )
	  .size();
    } );
#endif
   runWorks(
     bench( "filter" ) , "uint64" , n , S , r , [ & ] { c = 0; } ,
     [ & ] { return( c == e ); } );
   }
  for( std::size_t m : { std::size_t( 256 ) , n } ) {  // histograms
   std::vector< std::uint32_t > K( n );
   for( std::size_t i = 0 ; i < n ; ++i )
    K[ i ] = std::uint32_t( A[ i ] % m );
   std::vector< std::size_t > e( m , 0 ) , H;
   for( auto k : K )
    ++e[ k ];
   Works S;
   onExecutorsW( S , X , "ADS::histogram" ,
		 [ & ]( auto & ex ) { H = ADS::histogram( ex , K , m ); } );
#if defined( ADS_HAS_PARLAY )
   addW( S , "parlay" , "parlay::histogram_by_index" , [ & ] {
    const auto P = parlay::histogram_by_index( K , m );
    H.assign( P.begin() , P.end() );
    } );
#endif
   runWorks(
     bench( "histogram" ) , m == 256 ? "256" : "n" , n , S , r ,
     [ & ] { H.clear(); } , [ & ] { return( H == e ); } );
   }
  {  // the integer sort
   using P = std::pair< std::uint64_t , std::uint64_t >;
   std::vector< P > B( n ) , ref , out;
   for( std::size_t i = 0 ; i < n ; ++i )
    B[ i ] = P( A[ i ] >> 32 , i );
   ref = B;
   std::stable_sort( ref.begin() , ref.end() ,
		     []( const P & a , const P & b ) {
    return( a.first < b.first );
    } );
   auto key = []( const P & x ) { return( x.first ); };
   Works S;
   onExecutorsW( S , X , "ADS::integerSort" , [ & ]( auto & ex ) {
    ADS::integerSort( ex , out , key , 32 );
    } );
#if defined( ADS_HAS_PARLAY )
   addW( S , "parlay" , "parlay::stable_integer_sort" , [ & ] {
    const auto Q = parlay::stable_integer_sort( out , key );
    out.assign( Q.begin() , Q.end() );
    } );
#endif
   runWorks(
     bench( "integerSort" ) , "pair" , n , S , r , [ & ] { out = B; } ,
     [ & ] { return( out == ref ); } );
   }
  {  // the radix sort by a key, and that of a structure of arrays
   using P = std::pair< std::uint64_t , std::uint64_t >;
   std::vector< P > B( n ) , ref , out;
   for( std::size_t i = 0 ; i < n ; ++i )
    B[ i ] = P( A[ i ] >> 32 , i );
   ref = B;
   std::stable_sort( ref.begin() , ref.end() ,
		     []( const P & a , const P & b ) {
    return( a.first < b.first );
    } );
   auto key = []( const P & x ) { return( x.first ); };
   Works S;
   onExecutorsW( S , X , "ADS::radixSortBy" ,
		 [ & ]( auto & ex ) { ADS::radixSortBy( ex , out , key ); } );
   addW( S , "seq" , "ADS::radixSortBy (sequential)" ,
	 [ & ] { ADS::radixSortBy( out , key ); } );
#if defined( ADS_HAS_PARLAY )
   addW( S , "parlay" , "parlay::stable_integer_sort" , [ & ] {
    const auto Q = parlay::stable_integer_sort( out , key );
    out.assign( Q.begin() , Q.end() );
    } );
#endif
   runWorks(
     bench( "radixSortBy" ) , "pair" , n , S , r , [ & ] { out = B; } ,
     [ & ] { return( out == ref ); } );
   // the same pairs as two arrays, the keys and the indices
   std::vector< std::uint64_t > k( n ) , v( n );
   Works T;
   onExecutorsW( T , X , "ADS::radixSortSoA" , [ & ]( auto & ex ) {
    ADS::radixSortSoA( ex , std::span< std::uint64_t >( k ) ,
		       std::span< std::uint64_t >( v ) );
    } );
   addW( T , "seq" , "ADS::radixSortSoA (sequential)" , [ & ] {
    ADS::radixSortSoA( std::span< std::uint64_t >( k ) ,
		       std::span< std::uint64_t >( v ) );
    } );
   runWorks(
     bench( "radixSortSoA" ) , "pair" , n , T , r ,
     [ & ] {
      for( std::size_t i = 0 ; i < n ; ++i ) {
       k[ i ] = B[ i ].first;
       v[ i ] = B[ i ].second;
       }
      } ,
     [ & ] {
      for( std::size_t i = 0 ; i < n ; ++i )
       if( ( k[ i ] != ref[ i ].first ) || ( v[ i ] != ref[ i ].second ) )
	return( false );
      return( true );
      } );
   }
  {  // the parallel construction of Elias-Fano
   std::vector< std::uint64_t > E( A.begin() , A.end() );
   for( auto & x : E )
    x >>= 8;
   std::sort( E.begin() , E.end() );
   const std::uint64_t u = E.empty() ? 1 : E.back() + 1;
   const ADS::EliasFano ref( E , u );
   ADS::EliasFano got;
   Works S;
   onExecutorsW( S , X , "ADS::EliasFano" , [ & ]( auto & ex ) {
    got = ADS::EliasFano( ex , std::span< const std::uint64_t >( E ) , u );
    } );
   addW( S , "seq" , "ADS::EliasFano (sequential)" ,
	 [ & ] { got = ADS::EliasFano( E , u ); } );
   runWorks(
     bench( "eliasFano" ) , "build" , n , S , r ,
     [ & ] { got = ADS::EliasFano(); } ,
     [ & ] { return( got.decode() == E ); } );
   }
  {  // the groups of the keys of a Zipf law
   using P = std::pair< std::uint64_t , std::uint64_t >;
   std::vector< P > B( n );
   for( std::size_t i = 0 ; i < n ; ++i ) {
    const double x = double( A[ i ] >> 11 ) / double( 1ULL << 53 );
    B[ i ] = P( std::uint64_t( std::pow( double( n ) , x ) ) , i );
    }
   std::map< std::uint64_t , std::size_t > e;
   for( const auto & b : B )
    ++e[ b.first ];
   // the groups kept as they are, and compared after the timed run
   std::vector< std::pair< std::uint64_t , std::vector< std::uint64_t > > > ga;
#if defined( ADS_HAS_PARLAY )
   decltype( parlay::group_by_key( B ) ) pa;
#endif
   auto same = [ & ]( void ) {
    std::map< std::uint64_t , std::size_t > got;
    for( const auto & [ k , v ] : ga )
     got[ k ] = v.size();
#if defined( ADS_HAS_PARLAY )
    for( const auto & [ k , v ] : pa )
     got[ k ] = v.size();
#endif
    return( got == e );
    };
   Works S;
   onExecutorsW( S , X , "ADS::groupByKey" ,
		 [ & ]( auto & ex ) { ga = ADS::groupByKey( ex , B ); } );
#if defined( ADS_HAS_PARLAY )
   addW( S , "parlay" , "parlay::group_by_key" ,
	 [ & ] { pa = parlay::group_by_key( B ); } );
#endif
   runWorks(
     bench( "groupByKey" ) , "zipf" , n , S , r ,
     [ & ] {
      ga.clear();
#if defined( ADS_HAS_PARLAY )
      pa.clear();
#endif
      } ,
     same );
   }
  {  // the random permutation
   std::vector< std::size_t > Q;
   auto isPerm = [ & ]( void ) {
    if( Q.size() != n )
     return( false );
    std::vector< char > seen( n , 0 );
    for( auto q : Q )
     if( ( q >= n ) || seen[ q ]++ )
      return( false );
    return( true );
    };
   Works S;
   onExecutorsW( S , X , "ADS::randomPermutation" , [ & ]( auto & ex ) {
    Q = ADS::randomPermutation( ex , n , seed );
    } );
#if defined( ADS_HAS_PARLAY )
   addW( S , "parlay" , "parlay::random_permutation" , [ & ] {
    const auto R = parlay::random_permutation( n , parlay::random( seed ) );
    Q.assign( R.begin() , R.end() );
    } );
#endif
   runWorks(
     bench( "randomPermutation" ) , "size_t" , n , S , r ,
     [ & ] { Q.clear(); } ,
     isPerm );
   }
  {  // the tokens of the text of words
   const std::string T = benchText( n , 1 , seed );
   auto sp = []( char x ) { return( x == ' ' ); };
   std::size_t e = 0;
   for( std::size_t i = 0 ; i < n ; ++i )
    e += ( T[ i ] != ' ' ) && ( ( i == 0 ) || ( T[ i - 1 ] == ' ' ) );
   Works S;
   onExecutorsW( S , X , "ADS::tokens" ,
		 [ & ]( auto & ex ) { c = ADS::tokens( ex , T ,
						       sp ).size(); } );
#if defined( ADS_HAS_PARLAY )
   addW( S , "parlay" , "parlay::tokens" ,
	 [ & ] { c = parlay::tokens( T , sp ).size(); } );
#endif
   runWorks(
     bench( "tokens" ) , "words" , n , S , r , [ & ] { c = 0; } ,
     [ & ] { return( c == e ); } );
   }
  }
 }

/*--------------------------------------------------------------------------*/
/*--------------------------------- HASHING --------------------------------*/
/*--------------------------------------------------------------------------*/

/// a counter on lines of its own, so that the lookups of the threads read
/// nothing from the line it is on
struct alignas( 128 ) Tally
{
 std::atomic< std::size_t > n{ 0 };
 };

/// the loop over [ 0 , n ) of the pool by blocks, f( i ) summed into t;
/// the arguments of f copied into each block, so that the loop reads no
/// line that another thread writes
template< class F >
void blocks( ADS::ThreadPool & pool , std::size_t n , Tally & t , F f )
{
 t.n.store( 0 , std::memory_order_relaxed );
 ADS::parallelForBlocks( pool , 0 , n ,
			 [ &t , f ]( std::size_t lo , std::size_t hi ) {
			  F g = f;
			  std::size_t s = 0;
			  for( std::size_t i = lo ; i < hi ; ++i )
			   s += g( i );
			  t.n.fetch_add( s , std::memory_order_relaxed );
			  } );
 }

/// a concurrent table of the benchmark of the hash tables: make( c ) with
/// room for c keys, ins( k , v ) true if k was absent, has( k ), foi( k ,
/// v ) the value held for k after inserting ( k , v ) if absent, and
/// whether it grows from empty while threads insert
using HK = std::uint64_t;

struct AdsCuckoo
{
 static constexpr bool grows = true;
 ADS::ConcurrentCuckooTable< HK , HK > * t = nullptr;
 void make( std::size_t c ) {
  t = new ADS::ConcurrentCuckooTable< HK , HK >( c );
  }
 void drop( void ) {
  delete t;
  t = nullptr;
  }
 bool ins( HK k , HK v ) const { return( t->insert( k , v ) ); }
 bool has( HK k ) const { return( t->contains( k ) ); }
 HK foi( HK k , HK v ) const {
  return( t->insert( k , v ) ? v : *t->find( k ) );
  }
 };

struct AdsFlat
{
 static constexpr bool grows = true;
 ADS::ConcurrentFlatTable< HK , HK > * t = nullptr;
 void make( std::size_t c ) {
  t = new ADS::ConcurrentFlatTable< HK , HK >( c );
  }
 void drop( void ) {
  delete t;
  t = nullptr;
  }
 bool ins( HK k , HK v ) const { return( t->insert( k , v ) ); }
 bool has( HK k ) const { return( t->contains( k ) ); }
 // the value held, a copy (inlined) or in the pair of a node
 template< class R >
 static HK held( const R & r ) {
  if constexpr( std::is_same_v< R , HK > )
   return( r );
  else
   return( r.value );
  }
 HK foi( HK k , HK v ) const {
  return( held( t->findOrInsert( k , v ).first ) );
  }
 };

/// the table A inserting through sessions of its own (A::Session, made
/// from A by each block of the pool, which opens it at its first
/// insertion and closes it when the block ends), or A itself
template< class A >
struct SessionOf
{
 using type = A;
 };

template< class A >
 requires requires { typename A::Session; }
struct SessionOf< A >
{
 using type = typename A::Session;
 };

/// what a block of the pool inserts through: a copy of the session of the
/// table, or of the table, so that each block opens a session of its own
template< class A >
typename SessionOf< A >::type session( const A & a )
{
 return( typename SessionOf< A >::type( a ) );
 }

/// the insertions of a ConcurrentFlatTable T through its Inserter, one per
/// block of the pool, the critical section entered once per block
template< class T , class Base >
struct FlatSession
{
 const Base * a;
 mutable std::optional< typename T::Inserter > in;
 explicit FlatSession( const Base & b ) : a( &b ) { }
 // a block opens its own
 FlatSession( const FlatSession & s ) : a( s.a ) { }
 typename T::Inserter & open( void ) const {
  if( ! in )
   in.emplace( *a->t );
  return( *in );
  }
 bool has( HK k ) const { return( a->has( k ) ); }
 };

/// the set of keys of 64 bits, the pairs in the words
struct AdsFlatSet
{
 static constexpr bool grows = true;
 ADS::ConcurrentFlatTable< HK , std::monostate > * t = nullptr;
 void make( std::size_t c ) {
  t = new ADS::ConcurrentFlatTable< HK , std::monostate >( c );
  }
 void drop( void ) {
  delete t;
  t = nullptr;
  }
 bool ins( HK k , HK ) const { return( t->insert( k , {} ) ); }
 bool has( HK k ) const { return( t->contains( k ) ); }
 HK foi( HK k , HK v ) const {
  return( t->findOrInsert( k , {} ).second ? v : k );
  }
 };

/// AdsFlat inserting through an Inserter per block
struct AdsFlatInserter : AdsFlat
{
 using T = ADS::ConcurrentFlatTable< HK , HK >;
 struct Session : FlatSession< T , AdsFlat >
 {
  using FlatSession< T , AdsFlat >::FlatSession;
  bool ins( HK k , HK v ) const { return( open().insert( k , v ) ); }
  HK foi( HK k , HK v ) const {
   return( AdsFlat::held( open().findOrInsert( k , v ).first ) );
   }
  };
 };

/// AdsFlatSet inserting through an Inserter per block
struct AdsFlatSetInserter : AdsFlatSet
{
 using T = ADS::ConcurrentFlatTable< HK , std::monostate >;
 struct Session : FlatSession< T , AdsFlatSet >
 {
  using FlatSession< T , AdsFlatSet >::FlatSession;
  bool ins( HK k , HK ) const { return( open().insert( k , {} ) ); }
  HK foi( HK k , HK v ) const {
   return( open().findOrInsert( k , {} ).second ? v : k );
   }
  };
 };

#if defined( ADS_HAS_TBB )
struct TbbHash
{
 static constexpr bool grows = true;
 using M = tbb::concurrent_hash_map< HK , HK >;
 M * t = nullptr;
 void make( std::size_t c ) { t = new M( c ); }
 void drop( void ) {
  delete t;
  t = nullptr;
  }
 bool ins( HK k , HK v ) const { return( t->insert( { k , v } ) ); }
 bool has( HK k ) const {
  M::const_accessor a;
  return( t->find( a , k ) );
  }
 HK foi( HK k , HK v ) const {
  M::const_accessor a;
  t->insert( a , { k , v } );
  return( a->second );
  }
 };

struct TbbUnordered
{
 static constexpr bool grows = true;
 using M = tbb::concurrent_unordered_map< HK , HK >;
 M * t = nullptr;
 void make( std::size_t c ) { t = new M( c ); }
 void drop( void ) {
  delete t;
  t = nullptr;
  }
 bool ins( HK k , HK v ) const { return( t->insert( { k , v } ).second ); }
 bool has( HK k ) const { return( t->find( k ) != t->end() ); }
 HK foi( HK k ,
	 HK v ) const { return( t->insert( { k , v } ).first->second ); }
 };
#endif

#if defined( ADS_HAS_LIBCUCKOO )
struct LibCuckoo
{
 static constexpr bool grows = true;
 using M = libcuckoo::cuckoohash_map< HK , HK >;
 M * t = nullptr;
 void make( std::size_t c ) { t = new M( c ); }
 void drop( void ) {
  delete t;
  t = nullptr;
  }
 bool ins( HK k , HK v ) const { return( t->insert( k , v ) ); }
 bool has( HK k ) const { return( t->contains( k ) ); }
 HK foi( HK k , HK v ) const {
  HK r = v;
  t->upsert( k , [ &r ]( HK & x ) { r = x; } , v );
  return( r );
  }
 };
#endif

#if defined( ADS_HAS_BOOST_CONCURRENT )
/// the table of Boost of 2023, groups of 15 places with their metadata of
/// SIMD and a lock of their own
struct BoostConcurrent
{
 static constexpr bool grows = true;
 using M = boost::concurrent_flat_map< HK , HK >;
 M * t = nullptr;
 void make( std::size_t c ) {
  t = new M();
  t->reserve( c );
  }
 void drop( void ) {
  delete t;
  t = nullptr;
  }
 bool ins( HK k , HK v ) const { return( t->emplace( k , v ) ); }
 bool has( HK k ) const {
  return( t->cvisit( k , []( const auto & ) { } ) != 0 );
  }
 HK foi( HK k , HK v ) const {
  HK r = v;
  t->try_emplace_or_cvisit( k , v ,
			    [ &r ]( const auto & x ) { r = x.second; } );
  return( r );
  }
 };
#endif

#if defined( ADS_HAS_PARLAY )
/// the keys alone, by linear probing; it does not grow
struct ParlayHashing
{
 using eType = HK;
 using kType = HK;
 eType empty( void ) { return( ~HK( 0 ) ); }
 kType getKey( eType v ) { return( v ); }
 std::size_t hash( kType v ) {
  return( std::size_t( ( v * 0x9E3779B97F4A7C15ull ) >> 3 ) );
  }
 int cmp( kType v , kType w ) { return( v > w ? 1 : ( v == w ? 0 : -1 ) ); }
 bool replaceQ( eType , eType ) { return( false ); }
 eType update( eType v , eType ) { return( v ); }
 bool cas( eType * p , eType o , eType nw ) {
  return( std::atomic_ref< HK >( *p ).compare_exchange_strong( o , nw ) );
  }
 };

struct ParlaySet
{
 static constexpr bool grows = false;
 using M = parlay::hashtable< ParlayHashing >;
 M * t = nullptr;
 void make( std::size_t c ) { t = new M( c , ParlayHashing() ); }
 void drop( void ) {
  delete t;
  t = nullptr;
  }
 bool ins( HK k , HK ) const { return( t->insert( k ) ); }
 bool has( HK k ) const { return( t->find( k ) != ~HK( 0 ) ); }
 HK foi( HK k , HK v ) const { return( t->insert( k ) ? v : k ); }
 };
#endif

#if defined( ADS_HAS_GROWT )
/// the tables of growt made so far, so that a handle of a thread is never
/// taken for one of another table
inline std::atomic< std::uint64_t > growtTables
{ 0 };

/// the handle of growt of this thread for the table t, the g-th made,
/// made at its first use; never destroyed, since the benchmark destroys
/// the table, which the handle refers to, before the threads end
template< class T >
typename T::handle_type & growtHandle( T * t , std::uint64_t g )
{
 thread_local std::uint64_t mine = 0;
 thread_local typename T::handle_type * h = nullptr;
 if( mine != g ) {
  h = new typename T::handle_type( *t );
  mine = g;
  }
 return( *h );
 }

/// a table of growt (Maier, Sanders and Dementiev) with the modifiers
/// Mods: growable alone is uaGrow, which marks the cells it migrates, and
/// with sync usGrow, whose growth excludes the updates
template< hmod... Mods >
struct Growt
{
 static constexpr bool grows = true;
 using M =
   typename growt::table_config< HK , HK , utils_tm::hash_tm::murmur2_hash ,
				 growt::AlignedAllocator<> ,
				 Mods... >::table_type;
 M * t = nullptr;
 std::uint64_t g = 0;
 void make( std::size_t c ) {
  t = new M( std::max< std::size_t >( c , 64 ) );
  g = growtTables.fetch_add( 1 ) + 1;
  }
 void drop( void ) {
  delete t;
  t = nullptr;
  }
 typename M::handle_type & h( void ) const { return( growtHandle( t , g ) ); }
 bool ins( HK k , HK v ) const { return( h().insert( k , v ).second ); }
 bool has( HK k ) const {
  auto & x = h();
  return( x.find( k ) != x.end() );
  }
 // the iterator of a successful insertion holds the place as it was
 // before it, the value of the pair inserted is v
 HK foi( HK k , HK v ) const {
  auto r = h().insert( k , v );
  return( r.second ? v : HK( ( *r.first ).second ) );
  }
 };
#endif

/// the works of the hash tables on the table A, for n keys: the insertion
/// of n distinct keys into a table made for them and into one made empty
/// (if A grows), the lookups of the n keys and of n absent ones, the
/// find-or-insert of a CLOSED set (each key twice, in random order, into
/// an empty table made for n keys), and a mix of 90% lookups (half of
/// present keys) and 10% insertions into a table of n / 2 keys
template< class A >
void hashTable( const std::string & who , std::size_t n , int r ,
		ADS::ThreadPool & pool , const std::vector< HK > & keys ,
		const std::vector< HK > & absent ,
		const std::vector< HK > & twice ,
		const std::vector< HK > & mixed )
{
 if( ADS::bench::skip( who ) )
  return;
 A a;
 Tally t;
 const HK * K = keys.data();
 const HK * X = absent.data();
 const HK * D = twice.data();
 const HK * M = mixed.data();
 auto cell = [ & ]( const char * what , std::size_t ops , auto && prepare ,
		    auto && work , auto && ok ) {
  ADS::bench::print( bench( what ).c_str() , "uint64" , n , who ,
		     timeRuns( ops , prepare , work , r , ok ) );
  };
 auto fill = [ & ]( std::size_t c , std::size_t m ) {
  a.drop();
  a.make( c );
  blocks( pool , m , t , [ s = session( a ) , K ]( std::size_t i ) {
   return( s.ins( K[ i ] , HK( i ) ) );
   } );
  };
 cell(
   "hash insert" , n ,
   [ & ] {
    a.drop();
    a.make( n );
    } ,
   [ & ] {
    blocks( pool , n , t , [ s = session( a ) , K ]( std::size_t i ) {
     return( s.ins( K[ i ] , HK( i ) ) );
     } );
    } ,
   [ & ] { return( t.n.load() == n ); } );
 cell(
   "hash find" , n , [] { } ,
   [ & ] {
    blocks( pool , n , t ,
	    [ a , K ]( std::size_t i ) { return( a.has( K[ i ] ) ); } );
    } ,
   [ & ] { return( t.n.load() == n ); } );
 cell(
   "hash find absent" , n , [] { } ,
   [ & ] {
    blocks( pool , n , t ,
	    [ a , X ]( std::size_t i ) { return( a.has( X[ i ] ) ); } );
    } ,
   [ & ] { return( t.n.load() == 0 ); } );
 if constexpr( A::grows )
  cell(
    "hash insert grow" , n ,
    [ & ] {
     a.drop();
     a.make( 0 );
     } ,
    [ & ] {
     blocks( pool , n , t , [ s = session( a ) , K ]( std::size_t i ) {
      return( s.ins( K[ i ] , HK( i ) ) );
      } );
     } ,
    [ & ] { return( t.n.load() == n ); } );
 // the value held for each key, the first inserted: the sum of the keys
 // of the first insertions, whichever thread did them
 cell(
   "hash find-or-insert" , 2 * n ,
   [ & ] {
    a.drop();
    a.make( n );
    } ,
   [ & ] {
    blocks( pool , 2 * n , t , [ s = session( a ) , D ]( std::size_t i ) {
     return( std::size_t( s.foi( D[ i ] , D[ i ] ) == D[ i ] ) );
     } );
    } ,
   [ & ] { return( t.n.load() == 2 * n ); } );
 // M[ i ]: a key to look up, or to insert if its top bit is set
 cell(
   "hash mixed 90/10" , n , [ & ] { fill( n , n / 2 ); } ,
   [ & ] {
    blocks( pool , n , t , [ s = session( a ) , M ]( std::size_t i ) {
     const HK k = M[ i ];
     return( std::size_t( k >> 63 ? s.ins( k & ~( HK( 1 ) << 63 ) , k )
				   : s.has( k ) ) );
     } );
    } ,
   [] { return( true ); } );
 a.drop();
 }

/// the concurrent hash tables, all driven by the threads of the pool of
/// ADS (a parallelForBlocks on blocks of 1024), so that only the tables
/// differ: ConcurrentFlatTable (a map, and a set with its keys in the
/// words, each also with an Inserter per block for its insertions) and
/// ConcurrentCuckooTable against the tables of oneTBB, libcuckoo and
/// Boost, the set of ParlayLib, which does not grow, and the tables of
/// growt
void hashing( const std::vector< std::size_t > & sizes , int r ,
	      unsigned seed ,
	      Executors & X )
{
 if( ! runs( "pool" ) )
  return;
 for( std::size_t n : sizes ) {
  auto all = ADS::bench::keys( 2 * n , seed );
  const std::vector< HK > keys( all.begin() , all.begin() + n ) ,
    absent( all.begin() + n , all.end() );
  std::mt19937_64 g( seed + 1 );
  std::vector< HK > twice( keys );
  twice.insert( twice.end() , keys.begin() , keys.end() );
  std::shuffle( twice.begin() , twice.end() , g );
  std::vector< HK > mixed( n );
  for( std::size_t i = 0 , j = n / 2 ; i < n ; ++i )
   if( ( g() % 10 == 0 ) && ( j < n ) )
    mixed[ i ] = keys[ j++ ] | ( HK( 1 ) << 63 );
   else
    mixed[ i ] = ( g() & 1 ) ? keys[ g() % ( n / 2 ) ] : absent[ g() % n ];
  auto & pool = X.pool();
  hashTable< AdsFlat >( "ADS::ConcurrentFlatTable" , n , r , pool , keys ,
			absent ,
			twice , mixed );
  hashTable< AdsFlat >( "ADS::ConcurrentFlatTable A/A" , n , r , pool , keys ,
			absent , twice , mixed );
  hashTable< AdsFlatSet >( "ADS::ConcurrentFlatTable (keys only)" , n , r ,
			   pool ,
			   keys , absent , twice , mixed );
  hashTable< AdsFlatInserter >( "ADS::ConcurrentFlatTable (Inserter)" , n , r ,
				pool , keys , absent , twice , mixed );
  hashTable< AdsFlatSetInserter >(
    "ADS::ConcurrentFlatTable (keys only, Inserter)" , n , r , pool , keys ,
    absent ,
    twice , mixed );
  hashTable< AdsCuckoo >( "ADS::ConcurrentCuckooTable" , n , r , pool , keys ,
			  absent , twice , mixed );
#if defined( ADS_HAS_TBB )
  hashTable< TbbHash >( "tbb::concurrent_hash_map" , n , r , pool , keys ,
			absent ,
			twice , mixed );
  hashTable< TbbUnordered >( "tbb::concurrent_unordered_map" , n , r , pool ,
			     keys ,
			     absent , twice , mixed );
#endif
#if defined( ADS_HAS_LIBCUCKOO )
  hashTable< LibCuckoo >( "libcuckoo::cuckoohash_map" , n , r , pool , keys ,
			  absent , twice , mixed );
#endif
#if defined( ADS_HAS_BOOST_CONCURRENT )
  hashTable< BoostConcurrent >( "boost::concurrent_flat_map" , n , r , pool ,
				keys ,
				absent , twice , mixed );
#endif
#if defined( ADS_HAS_PARLAY )
  hashTable< ParlaySet >( "parlay::hashtable (keys only)" , n , r , pool ,
			  keys ,
			  absent , twice , mixed );
#endif
#if defined( ADS_HAS_GROWT )
  hashTable< Growt< hmod::growable > >( "growt uaGrow" , n , r , pool , keys ,
					absent , twice , mixed );
  hashTable< Growt< hmod::growable , hmod::sync > >(
    "growt usGrow" , n , r , pool , keys , absent , twice , mixed );
#endif
  }
 }

/// a state of a search of 32 bytes, the key of a CLOSED set
using State = std::array< std::uint64_t , 4 >;

/// the hash of a state, its words folded by hashWord()
struct StateHash
{
 using is_avalanching = void;
 std::size_t operator()( const State & s ) const {
  std::uint64_t h = 0;
  for( std::uint64_t w : s )
   h = ADS::hashWord( h ^ w );
  return( std::size_t( h ) );
  }
 };

/// the works of the CLOSED set of a search on the table A of states: the
/// find-or-insert of each of n states twice, in random order, into an
/// empty table made for n, then the lookups of the n states
template< class A >
void closedTable( const std::string & who , std::size_t n , int r ,
		  ADS::ThreadPool & pool , const std::vector< State > & S ,
		  const std::vector< std::uint32_t > & twice )
{
 if( ADS::bench::skip( who ) )
  return;
 A a;
 Tally t;
 const State * s = S.data();
 const std::uint32_t * D = twice.data();
 ADS::bench::print(
   bench( "closed find-or-insert" ).c_str() , "state32" , n , who ,
   timeRuns(
     2 * n ,
     [ & ] {
      a.drop();
      a.make( n );
      } ,
     [ & ] {
      blocks( pool , 2 * n , t , [ a , s , D ]( std::size_t i ) {
       return( std::size_t( a.foi( s[ D[ i ] ] , D[ i ] ) == D[ i ] ) );
       } );
      } ,
     r , [ & ] { return( t.n.load() == 2 * n ); } ) );
 ADS::bench::print( bench( "closed find" ).c_str() , "state32" , n , who ,
		    timeRuns(
		      n , [] { } ,
		      [ & ] {
		       blocks( pool , n , t , [ a , s ]( std::size_t i ) {
			return( a.has( s[ i ] ) );
		        } );
		       } ,
		      r , [ & ] { return( t.n.load() == n ); } ) );
 a.drop();
 }

struct ClosedFlat
{
 using M = ADS::ConcurrentFlatTable< State , std::uint64_t , StateHash >;
 M * t = nullptr;
 void make( std::size_t c ) { t = new M( c ); }
 void drop( void ) {
  delete t;
  t = nullptr;
  }
 bool has( const State & k ) const { return( t->contains( k ) ); }
 std::uint64_t foi( const State & k , std::uint64_t v ) const {
  return( t->findOrInsert( k , v ).first.value );
  }
 };

struct ClosedCuckoo
{
 using M = ADS::ConcurrentCuckooTable< State , std::uint64_t , StateHash >;
 M * t = nullptr;
 void make( std::size_t c ) { t = new M( c ); }
 void drop( void ) {
  delete t;
  t = nullptr;
  }
 bool has( const State & k ) const { return( t->contains( k ) ); }
 std::uint64_t foi( const State & k , std::uint64_t v ) const {
  return( t->insert( k , v ) ? v : *t->find( k ) );
  }
 };

#if defined( ADS_HAS_TBB )
struct ClosedTbb
{
 struct HC
 {
  std::size_t hash( const State & s ) const { return( StateHash()( s ) ); }
  bool equal( const State & a , const State & b ) const { return( a == b ); }
  };
 using M = tbb::concurrent_hash_map< State , std::uint64_t , HC >;
 M * t = nullptr;
 void make( std::size_t c ) { t = new M( c ); }
 void drop( void ) {
  delete t;
  t = nullptr;
  }
 bool has( const State & k ) const {
  M::const_accessor x;
  return( t->find( x , k ) );
  }
 std::uint64_t foi( const State & k , std::uint64_t v ) const {
  M::const_accessor x;
  t->insert( x , { k , v } );
  return( x->second );
  }
 };
#endif

#if defined( ADS_HAS_LIBCUCKOO )
struct ClosedLibCuckoo
{
 using M = libcuckoo::cuckoohash_map< State , std::uint64_t , StateHash >;
 M * t = nullptr;
 void make( std::size_t c ) { t = new M( c ); }
 void drop( void ) {
  delete t;
  t = nullptr;
  }
 bool has( const State & k ) const { return( t->contains( k ) ); }
 std::uint64_t foi( const State & k , std::uint64_t v ) const {
  std::uint64_t r = v;
  t->upsert( k , [ &r ]( std::uint64_t & x ) { r = x; } , v );
  return( r );
  }
 };
#endif

#if defined( ADS_HAS_GROWT )
/// the table of growt of states, of arbitrary keys in nodes on the heap
struct ClosedGrowt
{
 using M = typename growt::table_config< State , std::uint64_t , StateHash ,
					 growt::AlignedAllocator<> ,
					 hmod::growable >::table_type;
 M * t = nullptr;
 std::uint64_t g = 0;
 void make( std::size_t c ) {
  t = new M( std::max< std::size_t >( c , 64 ) );
  g = growtTables.fetch_add( 1 ) + 1;
  }
 void drop( void ) {
  delete t;
  t = nullptr;
  }
 typename M::handle_type & h( void ) const { return( growtHandle( t , g ) ); }
 bool has( const State & k ) const {
  auto & x = h();
  return( x.find( k ) != x.end() );
  }
 std::uint64_t foi( const State & k , std::uint64_t v ) const {
  auto r = h().insert( k , v );
  return( r.second ? v : std::uint64_t( ( *r.first ).second ) );
  }
 };
#endif

/// the CLOSED set of a search, states of 32 bytes: ConcurrentFlatTable
/// against ConcurrentCuckooTable (which reads them under its locks) and
/// the tables of oneTBB and libcuckoo
void closed( const std::vector< std::size_t > & sizes , int r , unsigned seed ,
	     Executors & X )
{
 if( ! runs( "pool" ) )
  return;
 for( std::size_t n : sizes ) {
  const auto keys = ADS::bench::keys( n , seed );
  std::vector< State > S( n );
  for( std::size_t i = 0 ; i < n ; ++i )
   S[ i ] = { keys[ i ] , ~keys[ i ] , keys[ i ] * 3 , std::uint64_t( i ) };
  std::vector< std::uint32_t > twice( 2 * n );
  for( std::size_t i = 0 ; i < 2 * n ; ++i )
   twice[ i ] = std::uint32_t( i % n );
  std::mt19937_64 g( seed + 2 );
  std::shuffle( twice.begin() , twice.end() , g );
  auto & pool = X.pool();
  closedTable< ClosedFlat >( "ADS::ConcurrentFlatTable" , n , r , pool , S ,
			     twice );
  closedTable< ClosedFlat >( "ADS::ConcurrentFlatTable A/A" , n , r , pool ,
			     S ,
			     twice );
  closedTable< ClosedCuckoo >( "ADS::ConcurrentCuckooTable" , n , r , pool ,
			       S ,
			       twice );
#if defined( ADS_HAS_TBB )
  closedTable< ClosedTbb >( "tbb::concurrent_hash_map" , n , r , pool , S ,
			    twice );
#endif
#if defined( ADS_HAS_LIBCUCKOO )
  closedTable< ClosedLibCuckoo >( "libcuckoo::cuckoohash_map" , n , r , pool ,
				  S ,
				  twice );
#endif
#if defined( ADS_HAS_GROWT )
  closedTable< ClosedGrowt >( "growt uaGrow" , n , r , pool , S , twice );
#endif
  }
 }

/*--------------------------------------------------------------------------*/
/*------------------------------ ORDERED MAPS ------------------------------*/
/*--------------------------------------------------------------------------*/

/// a concurrent ordered map of the benchmark: make() an empty one, drop(),
/// and a session of one thread, session(), through which ins( k , v ) is
/// true if k was absent, put( k , v ) inserts or overwrites, del( k ) is
/// true if k was present (if erases), get( k ) is true if k is present,
/// and scan( k , m ) visits up to m pairs from the least key not smaller
/// than k and gives how many
struct AdsOMap
{
 static constexpr bool erases = true;
 using M = ADS::ConcurrentBTreeMap< HK , HK >;
 std::unique_ptr< M > t;
 void make( void ) { t = std::make_unique< M >(); }
 void drop( void ) { t.reset(); }
 /// a session: its handle, and a pin of it renewed every 64 operations,
 /// so that the epoch is announced once per 64 operations while the
 /// nodes retired are still freed as the session goes on
 struct Session
 {
  M::Handle h;
  std::optional< M::Handle::Pin > pin;
  unsigned ops = 0;
  void tick( void ) {
   if( ( ops++ & 63 ) == 0 ) {
    pin.reset();
    pin.emplace( h );
    }
   }
  bool ins( HK k , HK v ) {
   tick();
   return( h.insert( k , v ) );
   }
  void put( HK k , HK v ) {
   tick();
   h.assign( k , v );
   }
  bool del( HK k ) {
   tick();
   return( h.erase( k ) );
   }
  bool get( HK k ) {
   tick();
   return( h.find( k ).has_value() );
   }
  std::size_t scan( HK k , std::size_t m ) {
   tick();
   std::size_t s = 0;
   h.scan( k , [ &s , m ]( HK , HK ) { return( ++s < m ); } );
   return( s );
   }
  };
 Session session( void ) { return( Session{ t->handle() } ); }
 };

#if defined( ADS_HAS_TBB )
/// tbb::concurrent_map, a skiplist; its values atomic, so that put() may
/// overwrite one while others read it; no concurrent erasure
struct TbbOMap
{
 static constexpr bool erases = false;
 using M = tbb::concurrent_map< HK , std::atomic< HK > >;
 std::unique_ptr< M > t;
 void make( void ) { t = std::make_unique< M >(); }
 void drop( void ) { t.reset(); }
 struct Session
 {
  M * t;
  bool ins( HK k , HK v ) { return( t->emplace( k , v ).second ); }
  void put( HK k , HK v ) {
   auto r = t->emplace( k , v );
   if( ! r.second )
    r.first->second.store( v , std::memory_order_relaxed );
   }
  bool del( HK ) { return( false ); }
  bool get( HK k ) { return( t->find( k ) != t->end() ); }
  std::size_t scan( HK k , std::size_t m ) {
   std::size_t s = 0;
   for( auto i = t->lower_bound( k ) ; ( i != t->end() ) && ( s < m ) ; ++i )
    s += i->second.load( std::memory_order_relaxed ) != ~HK( 0 );
   return( s );
   }
  };
 Session session( void ) { return( Session{ t.get() } ); }
 };
#endif

#if defined( ADS_HAS_BTREEOLC )
/// the B+-tree with optimistic lock coupling of Leis et al., the code of
/// the authors (BTreeOLC.h of index-microbench): pages of 4 KB, no
/// erasure, an insertion of a key present overwrites its value, and a scan
/// that stops at the end of its leaf; its tree has no destructor, and is
/// freed here by its pages
struct OlcOMap
{
 static constexpr bool erases = false;
 using M = btreeolc::BTree< HK , HK >;
 std::unique_ptr< M > t;
 void make( void ) { t = std::make_unique< M >(); }
 static void free( btreeolc::NodeBase * n ) {
  if( n->type == btreeolc::PageType::BTreeInner ) {
   auto * in = static_cast< btreeolc::BTreeInner< HK > * >( n );
   for( unsigned i = 0 ; i <= in->count ; ++i )
    free( in->children[ i ] );
   delete in;
   }
  else
   delete static_cast< btreeolc::BTreeLeaf< HK , HK > * >( n );
  }
 void drop( void ) {
  if( t )
   free( t->root.load() );
  t.reset();
  }
 struct Session
 {
  M * t;
  HK out[ 128 ];
  bool ins( HK k , HK v ) {
   t->insert( k , v );
   return( true );
   }
  void put( HK k , HK v ) { t->insert( k , v ); }
  bool del( HK ) { return( false ); }
  // the value read, which the answer depends on (lookup() leaves its
  // flag unset when the key is absent)
  bool get( HK k ) {
   HK v = ~HK( 0 );
   t->lookup( k , v );
   return( v != ~HK( 0 ) );
   }
  std::size_t scan( HK k , std::size_t m ) {
   return( std::size_t(
     t->scan( k , int( std::min< std::size_t >( m , 128 ) ) , out ) ) );
   }
  };
 Session session( void ) { return( Session{ t.get() , {} } ); }
 };
#endif

/// an operation of a mix of the ordered maps: a lookup, an overwrite, an
/// insertion of a new key, an erasure, or a scan of at most 1 to 100 pairs
enum class OOp : std::uint8_t { get , put , ins , del , scan };

/// the works of the ordered maps on the map A, for n keys K loaded (and
/// n others X, absent), each thread i of the pool taking the i-th slice
/// of the operations through a session of its own: the load of the n
/// keys into an empty map, and the mixes of YCSB on the loaded map,
/// read-heavy (95% lookups, 5% overwrites, YCSB-B), update-heavy (50%
/// and 50%, YCSB-A), churn (50% insertions of absent keys, 50% erasures
/// of present ones, if A erases) and scans (95% scans of at most \f$ \ell
/// \f$ pairs, \f$ \ell \f$ drawn uniformly from 1 to 100 as in YCSB,
/// 5% insertions, YCSB-E, n / 10 operations), each operation of a key
/// drawn uniformly
template< class A >
void orderedMap( const std::string & who , std::size_t n , int r ,
		 ADS::ThreadPool & pool , const std::vector< HK > & K ,
		 const std::vector< HK > & X , unsigned seed )
{
 if( ADS::bench::skip( who ) )
  return;
 A a;
 Tally t;
 const std::size_t p = std::size_t( threads );
 // the slice of the thread i over m operations, run on the pool
 auto onThreads = [ & ]( std::size_t m , auto && op ) {
  t.n.store( 0 , std::memory_order_relaxed );
  pool.run( p , [ & ]( std::size_t i ) {
   auto s = a.session();
   std::size_t c = 0;
   for( std::size_t j = i * m / p , e = ( i + 1 ) * m / p ; j < e ; ++j )
    c += op( s , j );
   t.n.fetch_add( c , std::memory_order_relaxed );
   } );
  };
 auto load = [ & ] {
  a.drop();
  a.make();
  onThreads( n , [ &K ]( auto & s , std::size_t j ) {
   return( std::size_t( s.ins( K[ j ] , K[ j ] ) ) );
   } );
  };
 ADS::bench::print( bench( "omap load" ).c_str() , "uint64" , n , who ,
		    timeRuns(
		      n ,
		      [ & ] {
		       a.drop();
		       a.make();
		       } ,
		      [ & ] {
		       onThreads( n , [ &K ]( auto & s , std::size_t j ) {
			return( std::size_t( s.ins( K[ j ] , K[ j ] ) ) );
		        } );
		       } ,
		      r , [ & ] { return( t.n.load() == n ); } ) );
 // a mix: the share of each operation in percent, the operations drawn
 // once for all the runs
 auto mix = [ & ]( const char * what , std::size_t m ,
		   std::initializer_list< std::pair< OOp , int > > shares ) {
  std::mt19937_64 g( seed + 7 );
  std::vector< OOp > op( m );
  std::vector< HK > key( m );
  std::vector< std::uint8_t > len( m , 0 );
  std::size_t fresh = 0 , gone = 0;
  for( std::size_t j = 0 ; j < m ; ++j ) {
   int d = int( g() % 100 );
   OOp o = shares.begin()->first;
   for( const auto & [ x , s ] : shares )
    if( d < s ) {
     o = x;
     break;
     }
    else
     d -= s;
   op[ j ] = o;
   // the insertions take absent keys, the erasures present ones, each
   // once, so that each succeeds
   key[ j ] = ( o == OOp::ins )   ? X[ fresh++ % n ]
	      : ( o == OOp::del ) ? K[ gone++ % n ]
				  : K[ g() % n ];
   if( o == OOp::scan )  // the length of YCSB-E, uniform in [ 1 , 100 ]
    len[ j ] = std::uint8_t( 1 + g() % 100 );
   }
  ADS::bench::print(
    bench( what ).c_str() , "uint64" , n , who ,
    timeRuns(
      m , load ,
      [ & ] {
       onThreads( m , [ &op , &key , &len ]( auto & s , std::size_t j ) {
	const HK k = key[ j ];
	switch( op[ j ] ) {
	 case OOp::get:
	  return( std::size_t( s.get( k ) ) );
	 case OOp::put:
	  s.put( k , j );
	  return( std::size_t( 1 ) );
	 case OOp::ins:
	  return( std::size_t( s.ins( k , j ) ) );
	 case OOp::del:
	  return( std::size_t( s.del( k ) ) );
	 default:
	  return( std::size_t( s.scan( k , len[ j ] ) > 0 ) );
	 }
        } );
       } ,
      r , [] { return( true ); } ) );
  };
 mix( "omap read-heavy 95/5" , n , { { OOp::get , 95 } , { OOp::put , 5 } } );
 mix( "omap update-heavy 50/50" , n ,
      { { OOp::get , 50 } , { OOp::put , 50 } } );
 if constexpr( A::erases )
  mix( "omap churn 50/50" , n , { { OOp::ins , 50 } , { OOp::del , 50 } } );
 mix( "omap scan 95/5" , n / 10 , { { OOp::scan , 95 } , { OOp::ins , 5 } } );
 a.drop();
 }

/// the concurrent ordered maps, all driven by the threads of the pool of
/// ADS, one session each: ConcurrentBTreeMap against tbb::concurrent_map
/// and the BTreeOLC of Leis et al.
void orderedMaps( const std::vector< std::size_t > & sizes , int r ,
		  unsigned seed , Executors & X )
{
 if( ! runs( "pool" ) )
  return;
 for( std::size_t n : sizes ) {
  auto all = ADS::bench::keys( 2 * n , seed );
  const std::vector< HK > keys( all.begin() , all.begin() + n ) ,
    absent( all.begin() + n , all.end() );
  auto & pool = X.pool();
  orderedMap< AdsOMap >( "ADS::ConcurrentBTreeMap" , n , r , pool , keys ,
			 absent ,
			 seed );
  orderedMap< AdsOMap >( "ADS::ConcurrentBTreeMap A/A" , n , r , pool , keys ,
			 absent , seed );
#if defined( ADS_HAS_TBB )
  orderedMap< TbbOMap >( "tbb::concurrent_map" , n , r , pool , keys , absent ,
			 seed );
#endif
#if defined( ADS_HAS_BTREEOLC )
  orderedMap< OlcOMap >( "BTreeOLC (Leis et al.)" , n , r , pool , keys ,
			 absent ,
			 seed );
#endif
  }
 }

/*--------------------------------------------------------------------------*/
/*---------------------------- PRIORITY QUEUES -----------------------------*/
/*--------------------------------------------------------------------------*/

/// a concurrent priority queue of the benchmark, of pairs ( key , item ):
/// make(), per thread a handle h with push( h , k , x ) and pop( h , k ,
/// x ), true if it took a pair
using PQK = std::uint64_t;

/// the MultiQueue of ADS with q queues per thread and the stickiness s
template< std::size_t Q , unsigned S >
struct AdsMQ
{
 using M = ADS::MultiQueue< PQK , std::uint64_t >;
 using Hd = M::Handle;
 M * m = nullptr;
 void make( std::size_t p ) { m = new M( Q ? Q * p : 1 , S ); }
 void drop( void ) {
  delete m;
  m = nullptr;
  }
 Hd handle( void ) const { return( m->handle() ); }
 static void push( Hd & h , PQK k , std::uint64_t x ) { h.push( k , x ); }
 static bool pop( Hd & h , PQK & k , std::uint64_t & x ) {
  const auto e = h.tryPop();
  if( ! e )
   return( false );
  k = e->key;
  x = e->item;
  return( true );
  }
 };

#if defined( ADS_HAS_TBB )
/// the queue of oneTBB, exact, its operations combined by one thread
struct TbbPQ
{
 using E = std::pair< PQK , std::uint64_t >;
 struct Later
 {
  bool operator()( const E & a , const E & b ) const {
   return( a.first > b.first );
   }
  };
 using M = tbb::concurrent_priority_queue< E , Later >;
 struct Hd
 {
  M * m;
  };
 M * m = nullptr;
 void make( std::size_t ) { m = new M(); }
 void drop( void ) {
  delete m;
  m = nullptr;
  }
 Hd handle( void ) const { return( Hd{ m } ); }
 static void push( Hd & h , PQK k ,
		   std::uint64_t x ) { h.m->push( E( k , x ) ); }
 static bool pop( Hd & h , PQK & k , std::uint64_t & x ) {
  E e;
  if( ! h.m->try_pop( e ) )
   return( false );
  k = e.first;
  x = e.second;
  return( true );
  }
 };
#endif

#if defined( ADS_HAS_MULTIQUEUE )
/// the reference MultiQueue of Williams, Sanders and Dementiev, 2 queues
/// per thread, the better of two random queues, with the stickiness S of
/// its mode StickRandom (S = 0: its mode Random, no stickiness)
template< int S >
struct RefMQ
{
 struct Policy
 {
  using mode_type = std::conditional_t< S == 0 , multiqueue::mode::Random<> ,
					multiqueue::mode::StickRandom<> >;
  static constexpr int pop_tries = 1;
  static constexpr bool scan = true;
  };
 // the least first under std::greater, as in std::priority_queue
 using M = multiqueue::KeyValueMultiQueue< PQK , std::uint64_t ,
					   std::greater<> ,
					   Policy >;
 using Hd = typename M::handle_type;
 M * m = nullptr;
 void make( std::size_t p ) {
  typename M::config_type c{};
  if constexpr( S > 0 )
   c.stickiness = S;
  m = new M( 2 * p , c );
  }
 void drop( void ) {
  delete m;
  m = nullptr;
  }
 Hd handle( void ) const { return( m->get_handle() ); }
 static void push( Hd & h , PQK k , std::uint64_t x ) { h.push( { k , x } ); }
 static bool pop( Hd & h , PQK & k , std::uint64_t & x ) {
  const auto e = h.try_pop();
  if( ! e )
   return( false );
  k = e->first;
  x = e->second;
  return( true );
  }
 };
#endif

#if defined( ADS_HAS_KLSM )
/// the lock-free k-LSM of Wimmer, Gruber, Traff and Tsigas, relaxed by
/// R items per thread
template< int R >
struct KLsm
{
 using M = kpq::k_lsm< PQK , std::uint64_t , R >;
 struct Hd
 {
  M * m;
  };
 M * m = nullptr;
 void make( std::size_t ) { m = new M(); }
 void drop( void ) {
  delete m;
  m = nullptr;
  }
 Hd handle( void ) const { return( Hd{ m } ); }
 static void push( Hd & h , PQK k , std::uint64_t x ) { h.m->insert( k , x ); }
 // a pop of the k-LSM may fail with items in the local parts of other
 // threads, which it then spies: 64 tries before an empty answer
 static bool pop( Hd & h , PQK & k , std::uint64_t & x ) {
  for( int i = 0 ; i < 64 ; ++i )
   if( h.m->delete_min( k , x ) )
    return( true );
  return( false );
  }
 };
#endif

#if defined( ADS_HAS_SPRAYLIST )
/// the SprayList of Alistarh, Kopinsky, Li and Shavit, its threads made
/// known to it at their first handle; never destroyed, since its wrapper
/// frees on destruction the data of one thread that the others keep using.
/// The first call of init_thread() of a thread sizes its arenas, which are
/// never freed, as a share of 10 GB per thread count: a count of 1 gives
/// each thread the whole 10 GB (of virtual memory), and the second call
/// sets the true count of the threads, which the sprays use
struct Spray
{
 using M = kpqbench::spraylist;
 struct Hd
 {
  M * m;
  };
 M * m = nullptr;
 void make( std::size_t ) {
  m = new M( 1 );
  m->init_thread( std::size_t( threads ) );
  }
 void drop( void ) { m = nullptr; }
 Hd handle( void ) const {
  m->init_thread( 1 );
  m->init_thread( std::size_t( threads ) );
  return( Hd{ m } );
  }
 static void push( Hd & h , PQK k , std::uint64_t x ) {
  const std::size_t a = k , b = x;
  h.m->insert( a , b );
  }
 static bool pop( Hd & h , PQK & k , std::uint64_t & x ) {
  std::size_t a , b;
  if( ! h.m->delete_min( a , b ) )
   return( false );
  k = a;
  x = b;
  return( true );
  }
 };
#endif

/// the rank errors of the relaxed queue A on the threads of the pool, in
/// the hold model of priorityQueue() below from n pairs: each thread
/// writes the key and the time of each of its pops and pushes when they
/// return, and the events, merged by their times, are replayed on a tree of
/// Fenwick of the keys present, which gives the number of the keys less
/// than each one popped (the method of the experiments of Williams,
/// Sanders and Dementiev); the mean and the maximum over the pops
template< class A >
void rankErrors( const std::string & who , std::size_t n ,
		 ADS::ThreadPool & pool , const std::vector< PQK > & K )
{
 if( ADS::bench::skip( who ) )
  return;
 struct Event
 {
  std::int64_t t;  // the time of the return
  PQK key;
  bool pop;
  };
 A a;
 a.make( std::size_t( threads ) );
 const PQK * k = K.data();
 ADS::parallelForBlocks( pool , 0 , n ,
			 [ a , k ]( std::size_t lo , std::size_t hi ) {
			  auto h = a.handle();
			  for( std::size_t i = lo ; i < hi ; ++i )
			   A::push( h , k[ i ] , i );
			  } );
 const std::size_t blocks = ( n + ADS::kGrain - 1 ) / ADS::kGrain;
 std::vector< std::vector< Event > > log( blocks );
 auto now = [] {
  return( std::chrono::steady_clock::now().time_since_epoch().count() );
  };
 ADS::parallelForBlocks(
   pool , 0 , n , [ a , k , &log , now ]( std::size_t lo , std::size_t hi ) {
    auto h = a.handle();
    auto & L = log[ lo / ADS::kGrain ];
    L.reserve( 2 * ( hi - lo ) );
    PQK key;
    std::uint64_t x;
    for( std::size_t i = lo ; i < hi ; ++i )
     if( A::pop( h , key , x ) ) {
      L.push_back( { now() , key , true } );
      const PQK y = key + 1 + ( k[ i ] & 1023 );
      A::push( h , y , x );
      L.push_back( { now() , y , false } );
      }
    } );
 a.drop();
 std::vector< Event > E;
 for( auto & L : log )
  E.insert( E.end() , L.begin() , L.end() );
 std::stable_sort( E.begin() , E.end() ,
		   []( const Event & u , const Event & v ) {
  return( u.t < v.t );
  } );
 std::vector< PQK > U( K.begin() , K.end() );  // the keys, sorted
 for( const Event & e : E )
  if( ! e.pop )
   U.push_back( e.key );
 std::sort( U.begin() , U.end() );
 U.erase( std::unique( U.begin() , U.end() ) , U.end() );
 const std::size_t m = U.size();
 std::vector< std::int64_t > F( m + 1 , 0 ) , C( m , 0 ) , debt( m , 0 );
 auto at = [ & ]( PQK x ) {
  return(
    std::size_t( std::lower_bound( U.begin() , U.end() , x ) - U.begin() ) );
  };
 auto add = [ & ]( std::size_t i , std::int64_t d ) {
  C[ i ] += d;
  for( ++i ; i <= m ; i += i & ( 0 - i ) )
   F[ i ] += d;
  };
 auto below = [ & ]( std::size_t i ) {
  std::int64_t s = 0;
  for( ; i > 0 ; i -= i & ( 0 - i ) )
   s += F[ i ];
  return( s );
  };
 for( PQK x : K )
  add( at( x ) , 1 );
 double sum = 0;
 std::int64_t worst = 0;
 std::size_t pops = 0;
 for( const Event & e : E ) {
  const std::size_t i = at( e.key );
  if( ! e.pop ) {
   if( debt[ i ] > 0 )
    --debt[ i ];  // popped before its push returned
   else
    add( i , 1 );
   continue;
   }
  const std::int64_t r = below( i );
  sum += double( r );
  worst = std::max( worst , r );
  ++pops;
  if( C[ i ] > 0 )
   add( i , -1 );
  else
   ++debt[ i ];
  }
 ADS::bench::print( bench( "pq rank error mean" ).c_str() , "uint64" , n ,
		    who ,
		    pops ? sum / double( pops ) : -1 );
 ADS::bench::print( bench( "pq rank error max" ).c_str() , "uint64" , n , who ,
		    double( worst ) );
 }

/// the works of the priority queue A on the threads of the pool, n pairs:
/// the push of n pairs of random keys and then their pops, until each
/// thread finds the queue empty, per pair; and the hold model of the
/// monotone queues of a search (Williams, Sanders and Dementiev), n pairs
/// in the queue, each pop followed by the push of its key increased by up
/// to 2^10, n pops and pushes in all, per pair of operations
template< class A >
void priorityQueue( const std::string & who , std::size_t n , int r ,
		    ADS::ThreadPool & pool , const std::vector< PQK > & K )
{
 if( ADS::bench::skip( who ) )
  return;
 A a;
 Tally t;
 const PQK * k = K.data();
 auto cell = [ & ]( const char * what , auto && prepare , auto && work ,
		    auto && ok ) {
  ADS::bench::print( bench( what ).c_str() , "uint64" , n , who ,
		     timeRuns( n , prepare , work , r , ok ) );
  };
 auto pushAll = [ & ] {
  t.n.store( 0 , std::memory_order_relaxed );
  ADS::parallelForBlocks( pool , 0 , n ,
			  [ a , k ]( std::size_t lo , std::size_t hi ) {
			   auto h = a.handle();
			   for( std::size_t i = lo ; i < hi ; ++i )
			    A::push( h , k[ i ] , i );
			   } );
  };
 auto popAll = [ & ] {
  t.n.store( 0 , std::memory_order_relaxed );
  ADS::parallelForBlocks(
    pool , 0 , std::size_t( threads ) ,
    [ a , &t ]( std::size_t lo , std::size_t hi ) {
     auto h = a.handle();
     std::size_t c = 0;
     PQK key;
     std::uint64_t x;
     for( std::size_t j = lo ; j < hi ; ++j )
      while( A::pop( h , key , x ) )
       ++c;
     t.n.fetch_add( c , std::memory_order_relaxed );
     } ,
    1 );
  };
 cell(
   "pq fill-drain" ,
   [ & ] {
    a.drop();
    a.make( std::size_t( threads ) );
    } ,
   [ & ] {
    pushAll();
    popAll();
    } ,
   [ & ] { return( t.n.load() == n ); } );
 cell(
   "pq hold" ,
   [ & ] {
    a.drop();
    a.make( std::size_t( threads ) );
    pushAll();
    } ,
   [ & ] {
    t.n.store( 0 , std::memory_order_relaxed );
    ADS::parallelForBlocks( pool , 0 , n ,
			    [ a , k , &t ]( std::size_t lo , std::size_t hi ) {
			     auto h = a.handle();
			     std::size_t c = 0;
			     PQK key;
			     std::uint64_t x;
			     for( std::size_t i = lo ; i < hi ; ++i )
			      if( A::pop( h , key , x ) ) {
			       A::push( h , key + 1 + ( k[ i ] & 1023 ) , x );
			       ++c;
			       }
			     t.n.fetch_add( c , std::memory_order_relaxed );
			     } );
    } ,
   [ & ] { return( t.n.load() == n ); } );
 a.drop();
 }

/// the relaxed MultiQueue of ADS (2 queues per thread, stickiness 16 and
/// 1, and exact with one queue) against the exact queue of oneTBB
void priority( const std::vector< std::size_t > & sizes , int r ,
	       unsigned seed ,
	       Executors & X )
{
 if( ! runs( "pool" ) )
  return;
 for( std::size_t n : sizes ) {
  std::mt19937_64 g( seed );
  std::vector< PQK > K( n );
  for( auto & x : K )
   x = g() >> 24;
  auto & pool = X.pool();
  priorityQueue< AdsMQ< 2 , 16 > >( "ADS::MultiQueue" , n , r , pool , K );
  priorityQueue< AdsMQ< 2 , 16 > >( "ADS::MultiQueue A/A" , n , r , pool , K );
  priorityQueue< AdsMQ< 2 , 1 > >( "ADS::MultiQueue s=1" , n , r , pool , K );
  priorityQueue< AdsMQ< 4 , 64 > >( "ADS::MultiQueue c=4 s=64" , n , r , pool ,
				    K );
  priorityQueue< AdsMQ< 0 , 1 > >( "ADS::MultiQueue exact" , n , r , pool ,
				   K );
#if defined( ADS_HAS_TBB )
  priorityQueue< TbbPQ >( "tbb::concurrent_priority_queue" , n , r , pool ,
			  K );
#endif
#if defined( ADS_HAS_MULTIQUEUE )
  priorityQueue< RefMQ< 16 > >( "multiqueue (Williams et al.)" , n , r , pool ,
				K );
  priorityQueue< RefMQ< 0 > >( "multiqueue (Williams et al.) s=1" , n , r ,
			       pool ,
			       K );
#endif
#if defined( ADS_HAS_SPRAYLIST )
  priorityQueue< Spray >( "SprayList" , n , r , pool , K );
#endif
#if defined( ADS_HAS_KLSM )
  priorityQueue< KLsm< 256 > >( "k-LSM k=256" , n , r , pool , K );
  priorityQueue< KLsm< 4096 > >( "k-LSM k=4096" , n , r , pool , K );
#endif
  }
 }

/// the rank errors of the relaxed queues in the hold model, per pop
void ranks( const std::vector< std::size_t > & sizes , unsigned seed ,
	    Executors & X )
{
 if( ! runs( "pool" ) )
  return;
 for( std::size_t n : sizes ) {
  std::mt19937_64 g( seed );
  std::vector< PQK > K( n );
  for( auto & x : K )
   x = g() >> 24;
  auto & pool = X.pool();
  rankErrors< AdsMQ< 2 , 16 > >( "ADS::MultiQueue" , n , pool , K );
  rankErrors< AdsMQ< 2 , 16 > >( "ADS::MultiQueue A/A" , n , pool , K );
  rankErrors< AdsMQ< 2 , 1 > >( "ADS::MultiQueue s=1" , n , pool , K );
  rankErrors< AdsMQ< 4 , 64 > >( "ADS::MultiQueue c=4 s=64" , n , pool , K );
  rankErrors< AdsMQ< 0 , 1 > >( "ADS::MultiQueue exact" , n , pool , K );
#if defined( ADS_HAS_MULTIQUEUE )
  rankErrors< RefMQ< 16 > >( "multiqueue (Williams et al.)" , n , pool , K );
  rankErrors< RefMQ< 0 > >( "multiqueue (Williams et al.) s=1" , n , pool ,
			    K );
#endif
#if defined( ADS_HAS_SPRAYLIST )
  rankErrors< Spray >( "SprayList" , n , pool , K );
#endif
#if defined( ADS_HAS_KLSM )
  rankErrors< KLsm< 256 > >( "k-LSM k=256" , n , pool , K );
  rankErrors< KLsm< 4096 > >( "k-LSM k=4096" , n , pool , K );
#endif
  }
 }

/*--------------------------------------------------------------------------*/
/*-------------------------- BRANCH-AND-BOUND ------------------------------*/
/*--------------------------------------------------------------------------*/

/// a node of the tree of a branch-and-bound: its bound, the least first,
/// its index in the complete binary tree and its depth
struct BnbNode
{
 std::uint64_t id;
 std::uint32_t depth;
 };

/// the mixing of SplitMix64
inline std::uint64_t bnbMix( std::uint64_t x )
{
 x += 0x9E3779B97F4A7C15ull;
 x = ( x ^ ( x >> 30 ) ) * 0xBF58476D1CE4E5B9ull;
 x = ( x ^ ( x >> 27 ) ) * 0x94D049BB133111EBull;
 return( x ^ ( x >> 31 ) );
 }

/// the evaluation of a node, w rounds of mixing, and its 2 children above
/// the depth D, each with the bound of its parent plus 1 to 1024, or, if
/// dive, minus 1 or 2 (a search that dives, its frontier small)
template< class F >
inline std::uint64_t bnbExpand( std::uint64_t key , const BnbNode & v ,
				std::uint32_t D , unsigned w , bool dive ,
				F && push )
{
 std::uint64_t h = v.id;
 for( unsigned j = 0 ; j < w ; ++j )
  h = bnbMix( h );
 if( v.depth < D )
  for( std::uint64_t j = 1 ; j <= 2 ; ++j ) {
   const std::uint64_t c = 2 * v.id + j;
   push( dive ? key - 1 - ( bnbMix( c ) & 1 )
	      : key + 1 + ( bnbMix( c ) & 1023 ) ,
	 BnbNode{ c , v.depth + 1 } );
   }
 return( h );
 }

/// the counts of a run of the benchmark, on lines of their own
struct alignas( 128 ) BnbTally
{
 std::atomic< std::uint64_t > nodes{ 0 } , ids{ 0 } , sink{ 0 };
 };

/// the frontier of ADS, a stealable queue per worker, its idle workers
/// parked (the default) or spinning
struct BnbAds
{
 using F = ADS::StealingFrontier< std::uint64_t , BnbNode >;
 std::unique_ptr< F > f;
 ADS::IdlePolicy idle = ADS::IdlePolicy::PARK;
 void make( std::size_t p , std::uint64_t k0 ) {
  f = std::make_unique< F >( p , 5 , std::less< std::uint64_t >() ,
			     std::less<>() ,
			     idle );
  f->push( 0 , k0 , BnbNode{ 0 , 0 } );
  }
 template< class W >
 void run( ADS::ThreadPool & pool , std::size_t p , W && work ) {
  pool.run( p , [ & ]( std::size_t i ) {
   auto pop = [ & ]( std::uint64_t & k , BnbNode & v ) {
    auto e = f->pop( i );
    if( ! e )
     return( false );
    k = e->key;
    v = e->item;
    return( true );
    };
   auto push = [ & ]( std::uint64_t k , BnbNode v ) { f->push( i , k , v ); };
   work( pop , push );
   } );
  }
 };

/// the frontier of ADS with a bound per node, its key when the bounds grow
/// (best first, the bound the key) and at random in [ 0 , 2^20 ) when they
/// dive (the key a depth, the bound apart), and the least bound of the
/// queue of the worker asked after each pop, as a branch-and-bound that
/// dives or prunes by it does
struct BnbAdsBound
{
 using F = ADS::StealingFrontier< std::uint64_t , BnbNode ,
				  std::less< std::uint64_t > , std::uint64_t >;
 std::unique_ptr< F > f;
 std::atomic< std::uint64_t > probe{ 0 };
 bool dive = false;
 void make( std::size_t p , std::uint64_t k0 ) {
  f = std::make_unique< F >( p , 5 );
  dive = ( k0 != 0 );  // the root of a dive
  f->push( 0 , k0 , 0 , BnbNode{ 0 , 0 } );
  }
 template< class W >
 void run( ADS::ThreadPool & pool , std::size_t p , W && work ) {
  pool.run( p , [ & ]( std::size_t i ) {
   std::uint64_t acc = 0;
   auto pop = [ & ]( std::uint64_t & k , BnbNode & v ) {
    auto e = f->pop( i );
    if( ! e )
     return( false );
    k = e->key;
    v = e->item;
    if( const auto m = f->minBound( i ) )
     acc += *m;
    return( true );
    };
   auto push = [ & ]( std::uint64_t k , BnbNode v ) {
    f->push( i , k , dive ? bnbMix( v.id ^ 0x5BD1E995u ) & 0xFFFFF : k , v );
    };
   work( pop , push );
   probe.fetch_add( acc , std::memory_order_relaxed );
   } );
  }
 };

/// a std::priority_queue under a lock per worker, as a heap on a vector:
/// a thief that finds its queue empty locks a random victim of two pairs
/// at least and moves the back half of its heap, itself a heap, into its
/// own; the end by the counter of the workers at work, as in ADS
struct BnbLocked
{
 using E = std::pair< std::uint64_t , BnbNode >;
 struct Later
 {
  bool operator()( const E & a , const E & b ) const {
   return( a.first > b.first );
   }
  };
 struct alignas( 128 ) Q
 {
  std::mutex m;
  std::vector< E > h;
  std::atomic< std::size_t > n{ 0 };
  std::uint64_t x = 0;
  };
 std::vector< std::unique_ptr< Q > > q;
 alignas( 128 ) std::atomic< std::int64_t > active{ 0 };
 void make( std::size_t p , std::uint64_t k0 ) {
  q.clear();
  for( std::size_t i = 0 ; i < p ; ++i ) {
   q.push_back( std::make_unique< Q >() );
   q.back()->x = 5 + i;
   }
  q[ 0 ]->h.push_back( E( k0 , BnbNode{ 0 , 0 } ) );
  q[ 0 ]->n = 1;
  active = std::int64_t( p );
  }
 bool steal( std::size_t i ) {
  const std::size_t p = q.size();
  ADS::Backoff b;
  for( ; ; ) {
   if( active.load( std::memory_order_acquire ) == 0 )
    return( false );
   if( p > 1 ) {
    std::size_t v = std::size_t( bnbMix( q[ i ]->x++ ) % ( p - 1 ) );
    v += ( v >= i );
    Q & V = *q[ v ];
    if( V.n.load( std::memory_order_relaxed ) >= 2 ) {
     active.fetch_add( 1 , std::memory_order_acq_rel );
     std::vector< E > got;
     {
      std::lock_guard< std::mutex > l( V.m );
      const std::size_t m = V.h.size();
      if( m >= 2 ) {
       got.assign( V.h.begin() + std::ptrdiff_t( m / 2 ) , V.h.end() );
       V.h.resize( m / 2 );
       V.n.store( V.h.size() , std::memory_order_relaxed );
       }
      }
     if( ! got.empty() ) {
      std::make_heap( got.begin() , got.end() , Later() );
      std::lock_guard< std::mutex > l( q[ i ]->m );
      q[ i ]->h.swap( got );
      q[ i ]->n.store( q[ i ]->h.size() , std::memory_order_relaxed );
      return( true );
      }
     active.fetch_sub( 1 , std::memory_order_acq_rel );
     }
    }
   b.pause();
   }
  }
 template< class W >
 void run( ADS::ThreadPool & pool , std::size_t p , W && work ) {
  pool.run( p , [ & ]( std::size_t i ) {
   Q & Me = *q[ i ];
   auto pop = [ & ]( std::uint64_t & k , BnbNode & v ) {
    for( ; ; ) {
     {
      std::lock_guard< std::mutex > l( Me.m );
      if( ! Me.h.empty() ) {
       std::pop_heap( Me.h.begin() , Me.h.end() , Later() );
       k = Me.h.back().first;
       v = Me.h.back().second;
       Me.h.pop_back();
       Me.n.store( Me.h.size() , std::memory_order_relaxed );
       return( true );
       }
      }
     active.fetch_sub( 1 , std::memory_order_acq_rel );
     if( ! steal( i ) )
      return( false );
     }
    };
   auto push = [ & ]( std::uint64_t k , BnbNode v ) {
    std::lock_guard< std::mutex > l( Me.m );
    Me.h.emplace_back( k , v );
    std::push_heap( Me.h.begin() , Me.h.end() , Later() );
    Me.n.store( Me.h.size() , std::memory_order_relaxed );
    };
   work( pop , push );
   } );
  }
 };

/// a queue shared by all the workers, A of the priority queues above: a
/// worker that finds it empty stops when all the N nodes are done, which it
/// knows from the counts of the others (the end known in advance, which
/// favors the shared queues)
template< class A >
struct BnbShared
{
 A a;
 std::uint64_t N = 0;
 alignas( 128 ) std::atomic< std::uint64_t > done{ 0 };
 void make( std::size_t p , std::uint64_t k0 ) {
  a.drop();
  a.make( p );
  auto h = a.handle();
  A::push( h , k0 , 0 );
  done = 0;
  }
 ~BnbShared() { a.drop(); }
 template< class W >
 void run( ADS::ThreadPool & pool , std::size_t p , W && work ) {
  pool.run( p , [ & ]( std::size_t ) {
   auto h = a.handle();
   std::uint64_t mine = 0;
   auto pop = [ & ]( std::uint64_t & k , BnbNode & v ) {
    ADS::Backoff b;
    for( ; ; ) {
     std::uint64_t x;
     if( A::pop( h , k , x ) ) {
      v = BnbNode{ x , std::uint32_t( std::bit_width( x + 1 ) - 1 ) };
      if( ++mine == 64 ) {
       done.fetch_add( mine , std::memory_order_relaxed );
       mine = 0;
       }
      return( true );
      }
     if( mine > 0 ) {
      done.fetch_add( mine , std::memory_order_relaxed );
      mine = 0;
      }
     if( done.load( std::memory_order_relaxed ) == N )
      return( false );
     b.pause();
     }
    };
   auto push = [ & ]( std::uint64_t k ,
		      BnbNode v ) { A::push( h , k , v.id ); };
   work( pop , push );
   } );
  }
 };

/// the branch-and-bound of the complete binary tree of depth D, N nodes,
/// on the structure S, with w rounds of evaluation per node, diving or not,
/// per node
template< class S >
void bnbRun( const std::string & who , std::uint32_t D , unsigned w ,
	     bool dive ,
	     int r , ADS::ThreadPool & pool , S & s )
{
 if( ADS::bench::skip( who ) )
  return;
 const std::uint64_t N = ( std::uint64_t( 1 ) << ( D + 1 ) ) - 1;
 if constexpr( requires { s.N; } )
  s.N = N;
 BnbTally t;
 const std::size_t p = std::size_t( threads );
 auto work = [ & ]( auto & pop , auto & push ) {
  std::uint64_t k , n = 0 , ids = 0 , sink = 0;
  BnbNode v;
  while( pop( k , v ) ) {
   ++n;
   ids += v.id;
   sink += bnbExpand( k , v , D , w , dive , push );
   }
  t.nodes.fetch_add( n , std::memory_order_relaxed );
  t.ids.fetch_add( ids , std::memory_order_relaxed );
  t.sink.fetch_add( sink , std::memory_order_relaxed );
  };
 ADS::bench::print(
   bench( std::string( dive ? "bnb-dive w" : "bnb w" ) + std::to_string( w ) )
     .c_str() ,
   "uint64" , std::size_t( N ) , who ,
   timeRuns(
     std::size_t( N ) ,
     [ & ] {
      s.make( p , dive ? std::uint64_t( 1 ) << 62 : 0 );
      t.nodes = 0;
      t.ids = 0;
      } ,
     [ & ] { s.run( pool , p , work ); } , r ,
     [ & ] {
      return( ( t.nodes.load() == N ) &&
	       ( t.ids.load() == N * ( N - 1 ) / 2 ) );
      } ) );
 }

/// the branch-and-bound of trees of 2^(D+1) - 1 nodes by best first with
/// the stealing frontier of ADS against a locked priority queue per worker
/// with half stealing, the queue of oneTBB and the MultiQueue of ADS, both
/// shared; with no evaluation and with 256 rounds of mixing per node, and
/// with the bounds that grow or that dive
void bnb( const std::vector< std::uint32_t > & depths , int r , Executors & X )
{
 if( ! runs( "pool" ) )
  return;
 auto & pool = X.pool();
 for( bool dive : { false , true } )
  for( std::uint32_t D : depths )
   for( unsigned w : { 0u , 256u } ) {
    {
     BnbAds s;
     bnbRun( "ADS::StealingFrontier" , D , w , dive , r , pool , s );
     bnbRun( "ADS::StealingFrontier A/A" , D , w , dive , r , pool , s );
     }
    {
     BnbAds s;
     s.idle = ADS::IdlePolicy::SPIN;
     bnbRun( "ADS::StealingFrontier spin" , D , w , dive , r , pool , s );
     }
    {
     BnbAdsBound s;
     bnbRun( "ADS::StealingFrontier bounds" , D , w , dive , r , pool , s );
     bnbRun( "ADS::StealingFrontier bounds A/A" , D , w , dive , r , pool ,
	     s );
     }
    {
     BnbLocked s;
     bnbRun( "std::priority_queue locked, half stolen" , D , w , dive , r ,
	     pool ,
	     s );
     }
#if defined( ADS_HAS_TBB )
    {
     BnbShared< TbbPQ > s;
     bnbRun( "tbb::concurrent_priority_queue" , D , w , dive , r , pool , s );
     }
#endif
    {
     BnbShared< AdsMQ< 2 , 16 > > s;
     bnbRun( "ADS::MultiQueue" , D , w , dive , r , pool , s );
     }
    }
 }

}  // end( namespace )

/*--------------------------------------------------------------------------*/
/*--------------------------------- MAIN -----------------------------------*/
/*--------------------------------------------------------------------------*/

int main( int argc , char ** argv )
{
 // -t threads, -b battery and -w family, then the options of Bench.h
 std::vector< char * > rest{ argv[ 0 ] };
 std::string only;
 for( int i = 1 ; i < argc ; ++i ) {
  const std::string a = argv[ i ];
  if( ( a == "-t" ) && ( i + 1 < argc ) )
   threads = std::atoi( argv[ ++i ] );
  else if( ( a == "-w" ) && ( i + 1 < argc ) )
   family = argv[ ++i ];
  else if( ( a == "-b" ) && ( i + 1 < argc ) )
   only = argv[ ++i ];
  else
   rest.push_back( argv[ i ] );
  }
 threads = std::max( threads , 1 );
 ADS::bench::Options o( int( rest.size() ) , rest.data() ,
			{ 1000000 , 10000000 } );
#if defined( ADS_HAS_TBB )
 tbb::global_control gc( tbb::global_control::max_allowed_parallelism ,
			 std::size_t( threads ) );
#endif
#if defined( _OPENMP )
 omp_set_num_threads( threads );
#endif
#if defined( ADS_HAS_PARLAY )
 setenv( "PARLAY_NUM_THREADS" , std::to_string( threads ).c_str() , 1 );
#endif
 Executors X;
 if( only.empty() || ( only == "sort" ) ) {
  sorts< std::uint64_t >( "uint64" , o.sizes , o.runs , o.seed , X );
  sorts< double >( "double" , o.sizes , o.runs , o.seed , X );
  std::vector< std::size_t > small;  // the strings, 10 times fewer
  for( auto n : o.sizes )
   small.push_back( n / 10 );
  sorts< std::string >( "string" , small , o.runs , o.seed , X );
  }
 if( only.empty() || ( only == "patterns" ) )
  patternsOn( o.sizes , o.runs , o.seed , X );
 if( only.empty() || ( only == "merge" ) )
  merges( o.sizes , o.runs , o.seed , X );
 if( only.empty() || ( only == "spmv" ) )
  sparse( { 100000 , 1000000 } , o.runs , o.seed , X );
 if( only.empty() || ( only == "gemm" ) )
  dense( o.runs , o.seed , X );
 if( only.empty() || ( only == "graphs" ) )
  graphs( { 16 , 19 } , o.runs , o.seed , X );
 if( only.empty() || ( only == "bcc" ) )
  bcc( { 16 , 20 } , o.runs , o.seed , X );
 if( only.empty() || ( only == "sssp" ) )
  sssp( { 16 , 20 } , o.runs , o.seed , X );
 if( only.empty() || ( only == "succinct" ) )
  succinct( o.sizes , o.runs , o.seed , X );
 if( only.empty() || ( only == "lcp" ) )
  texts( { 1000000 , 4000000 } , o.runs , o.seed , X );
 if( only.empty() || ( only == "sa" ) )
  suffixes( { 1000000 , 4000000 } , o.runs , o.seed , X );
 if( only.empty() || ( only == "primitives" ) )
  primitives( o.sizes , o.runs , o.seed , X );
 if( only.empty() || ( only == "hash" ) )
  hashing( { 1000000 , 4000000 } , o.runs , o.seed , X );
 if( only.empty() || ( only == "closed" ) )
  closed( { 1000000 , 4000000 } , o.runs , o.seed , X );
 if( only.empty() || ( only == "omap" ) )
  orderedMaps( { 1000000 , 4000000 } , o.runs , o.seed , X );
 if( only.empty() || ( only == "pq" ) )
  priority( { 1000000 , 4000000 } , o.runs , o.seed , X );
 if( only.empty() || ( only == "rank" ) )
  ranks( { 1000000 } , o.seed , X );
 if( only.empty() || ( only == "bnb" ) )
  bnb( { 17 , 20 } , o.runs , X );
 }

/*--------------------------------------------------------------------------*/
/*-------------------------- End File parallel.cpp -------------------------*/
/*--------------------------------------------------------------------------*/
