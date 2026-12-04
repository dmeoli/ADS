/*--------------------------------------------------------------------------*/
/*--------------------------- File hashing.cpp -----------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * The benchmark of the hashing, in seven parts, each with its competitors
 * when their headers are found (and Abseil when ADS_HAS_ABSL is defined,
 * since it is linked):
 *
 * - "hash functions": the hashes of n random words of 64 bits, each
 *   depending on the hash before it (the latency of a hash), and of n
 *   strings of fixed lengths from 3 to 4096 bytes, and of random lengths
 *   from 1 to 32, at random places of a pool of 256 KB, by FastHash of ADS
 *   against std::hash, boost::hash, absl::Hash, the hash of
 *   ankerl::unordered_dense, XXH3, wyhash and rapidhash;
 * - "hash maps": the n insertions into an empty map, n lookups of present
 *   keys in random order, n lookups of absent keys, the n removals in
 *   random order and a visit of the pairs, on keys of 64 bits and on
 *   strings of 8 to 24 characters, with values of 64 bits, by the hash
 *   tables of ADS (DenseHashMap, with its pairs in a dense vector, against
 *   the same layout of unordered_dense) against std::unordered_map,
 *   boost::unordered_map,
 *   unordered_node_map and unordered_flat_map, absl::flat_hash_map,
 *   ankerl::unordered_dense::map, tsl::robin_map and the cuckoo table of
 *   libcuckoo; each table with the default hash of its library, and those
 *   of ADS with FastHash;
 * - "filters": the build of a filter of n random keys of 64 bits (by n
 *   insertions for the dynamic ones), n queries of present and of absent
 *   keys and, for the cuckoo and the quotient filters, the n removals, by
 *   the filters of ADS against the blocked filter of Bloom, the cuckoo
 *   filter and the standard Ribbon filter (of RocksDB) of fastfilter_cpp,
 *   the xor and binary fuse filters of xor_singleheader, and the counting
 *   and vector quotient filters of their authors (cqf and vqf, at the same
 *   slots and remainders, see QuotientCompetitors.h); the prefix filter of
 *   ADS against the cuckoo filters (its pair in summary.py, of the same
 *   false positives) and the blocked filters of Bloom, since the prefix
 *   filter of fastfilter_cpp lives in its benchmark driver;
 * - "ranges": the range filters, built on n random keys of 64 bits and
 *   asked n empty ranges of \f$ \ell \f$ = 1, 32 and 1024 keys, at random
 *   (uncorrelated) and right after a key (correlated, the queries of a
 *   key-value store that defeat the heuristics), by GrafiteFilter,
 *   BucketingFilter and MementoFilter of ADS against the binary fuse filter
 *   asked the \f$ \ell \f$ points of the range (for \f$ \ell \le 32 \f$)
 *   and the Memento filter of its authors (at the same slots, mementos and
 *   fingerprints);
 * - "sketches": the sketches of a stream of n items, each built by n
 *   insertions and asked its estimate: the distinct items of n random keys
 *   by UltraLogLog (its martingale estimator, kept by the insertions as
 *   the HIP estimator of DataSketches is, its FGRA estimator and that of
 *   maximum likelihood, the build of each timed again with it) against a
 *   plain HyperLogLog of bytes and the HyperLogLog of
 *   DataSketches with registers of 8, 6 and 4 bits, timed at the
 *   precisions that pair them at the same number m of registers (p = 12
 *   for all) and at about the same error (UltraLogLog at p = 11 and 12
 *   against the HyperLogLogs at p = 12 and 13, since the standard error
 *   of UltraLogLog at m registers, \f$ \sqrt{0.6119 / m} \f$, is about
 *   that of HyperLogLog at 2 m, \f$ 1.04 / \sqrt{2 m} \f$), with the
 *   merge of the sketches of two halves; the frequencies of n items of a
 *   Zipf law over n / 10 keys, by the Count-Min sketch (plain and
 *   conservative) and the Count sketch of 5 rows of 2719 counters against
 *   the Count-Min of DataSketches, and n queries; the similarity of
 *   Jaccard of two sets of 2 n / 3 keys sharing n / 3, by the minwise
 *   hashing of 256 bins against the theta sketch of DataSketches of 2^8
 *   entries, printed beside the exact 1 / 3; an estimate that takes no
 *   item is timed over 1000 calls, through a volatile pointer, so that the
 *   compiler cannot hoist it out of the loop; the errors of the distinct
 *   items, as the mean and the root mean square of the relative errors
 *   over 32 streams, at p = 11, 12 and 13 with the bytes of each sketch, to
 *   the standard error, beside those of Ertl for the UltraLogLog of hash4j,
 *   which is in Java (the martingale of a sketch built by insertions
 *   alone, as the HIP estimate of DataSketches, whose sketches merged by
 *   its union switch to its composite estimator);
 * - "perfect hashing": the build of a minimal perfect hash function of n
 *   random keys of 64 bits and n queries, one by one and in a batch, by
 *   those of ADS (by pilots, also of 8 bits as PtrHash, whose batch is its
 *   stream with prefetching, by recursive splitting, also with the seeds
 *   of Consensus, and by levels of fingerprints, the method of BBHash)
 *   against PTHash, PHOBIC, BBHash, RecSplit and Consensus-RecSplit (the
 *   batch of a function with none is its loop of the queries);
 * - "concurrent maps": on p threads, each doing its share of the n
 *   operations, the n insertions into an empty map, n lookups of present
 *   and of absent keys, n operations of which 1 in 10 inserts a new key
 *   and the others look up present ones, and the n removals, on keys of
 *   64 bits, by the concurrent cuckoo table of ADS against the cuckoo
 *   table of libcuckoo, boost::concurrent_flat_map and a
 *   std::unordered_map under a std::shared_mutex; the case names p, and
 *   a run is timed from the start given to the p threads, already made,
 *   to the end of the last one, i.e., the time is the wall time divided
 *   by n.
 *
 * Each cell is the median of r runs, in nanoseconds per operation (per key
 * for the builds); the queries run on one structure built once, and the
 * contracts are off (ADS_CONTRACTS=0). The bits per key and the false
 * positives of the filters and of the functions go to the standard error.
 *
 *   hashing [ -r runs ] [ -s seed ] n1 n2 ...
 *
 * The environment variable PARTS, e.g. PARTS=filters,perfect, runs only
 * the parts named in it, by the first word of their names, and THREADS,
 * e.g. THREADS=1,2 (the default), gives the numbers of threads of the
 * concurrent maps.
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

#include "ADS/concurrent/ConcurrentCuckooTable.h"
#include "ADS/dictionary/BucketCuckooTable.h"
#include "ADS/dictionary/ConsensusRecSplit.h"
#include "ADS/dictionary/ChainedHashTable.h"
#include "ADS/dictionary/CuckooHashing.h"
#include "ADS/dictionary/DenseHashMap.h"
#include "ADS/dictionary/FastHash.h"
#include "ADS/dictionary/FingerprintPerfectHash.h"
#include "ADS/dictionary/FlatHashTable.h"
#include "ADS/dictionary/MinimalPerfectHash.h"
#include "ADS/dictionary/OpenHashTable.h"
#include "ADS/dictionary/PerfectHashing.h"
#include "ADS/dictionary/PtrHash.h"
#include "ADS/dictionary/RecSplit.h"
#include "ADS/dictionary/RandomHashing.h"
#include "ADS/set/BinaryFuseFilter.h"
#include "ADS/set/BlockedBloomFilter.h"
#include "ADS/set/BloomFilter.h"
#include "ADS/set/BloomVariants.h"
#include "ADS/set/CountMinSketch.h"
#include "ADS/set/CountingQuotientFilter.h"
#include "ADS/set/CuckooFilter.h"
#include "ADS/set/GrafiteFilter.h"
#include "ADS/set/MementoFilter.h"
#include "ADS/set/MinHashSketch.h"
#include "ADS/set/PrefixFilter.h"
#include "ADS/set/RibbonFilter.h"
#include "ADS/set/UltraLogLog.h"
#include "ADS/set/VectorQuotientFilter.h"

#if __has_include( <boost/unordered/unordered_flat_map.hpp> )
 #include <boost/container_hash/hash.hpp>
 #include <boost/unordered/unordered_flat_map.hpp>
 #include <boost/unordered/unordered_map.hpp>
 #include <boost/unordered/unordered_node_map.hpp>
 #define ADS_HAS_BOOST 1
#endif
#ifdef ADS_HAS_ABSL
 #include <absl/container/flat_hash_map.h>
 #include <absl/hash/hash.h>
#endif
#if __has_include( <ankerl/unordered_dense.h> )
 #include <ankerl/unordered_dense.h>
 #define ADS_HAS_ANKERL 1
#endif
#if __has_include( <tsl/robin_map.h> )
 #include <tsl/robin_map.h>
 #define ADS_HAS_TSL 1
#endif
#if __has_include( <boost/unordered/concurrent_flat_map.hpp> )
 #include <boost/unordered/concurrent_flat_map.hpp>
 #define ADS_HAS_BOOST_CONCURRENT 1
#endif
#if __has_include( <libcuckoo/cuckoohash_map.hh> )
 #include <libcuckoo/cuckoohash_map.hh>
 #define ADS_HAS_LIBCUCKOO 1
#endif
#if __has_include( <xxhash.h> )
 #define XXH_INLINE_ALL
 #include <xxhash.h>
 #define ADS_HAS_XXH 1
#endif
#if __has_include( <wyhash.h> )
 #include <wyhash.h>
 #define ADS_HAS_WYHASH 1
#endif
#if __has_include( <rapidhash.h> )
 #include <rapidhash.h>
 #define ADS_HAS_RAPIDHASH 1
#endif
// the blocked Bloom filter of fastfilter_cpp, with ADS_HAS_FASTFILTER,
// which the build defines where a unit that includes it compiles at the
// flags of the benchmark (AVX2 at least)
#ifdef ADS_HAS_FASTFILTER
 #include <bloom/simd-block.h>
#endif
// the quotient filters of their authors, with ADS_HAS_CQF, ADS_HAS_VQF and
// ADS_HAS_MEMENTO, which the build defines where their units compile
#include "QuotientCompetitors.h"
#if __has_include( <cuckoo/cuckoofilter.h> )
 #include <cuckoo/cuckoofilter.h>
 #define ADS_HAS_CUCKOOFILTER 1
#endif
#if __has_include( <ribbon/ribbon_impl.h> )
 #include <ribbon/ribbon_impl.h>
 #define ADS_HAS_RIBBON 1
#endif
#if __has_include( <binaryfusefilter.h> )
 #include <binaryfusefilter.h>
 #include <xorfilter.h>
 #define ADS_HAS_XORFILTER 1
#endif
#if __has_include( <pthash.hpp> )
 #include <pthash.hpp>
 #define ADS_HAS_PTHASH 1
#endif
#if __has_include( <BooPHF.h> )
 #include <BooPHF.h>
 #define ADS_HAS_BBHASH 1
#endif
#if __has_include( <hll.hpp> ) && __has_include( <count_min.hpp> ) && \
  __has_include( <theta_sketch.hpp> )
 #define ADS_HAS_DATASKETCHES
 #include <count_min.hpp>
 #include <hll.hpp>
 #include <theta_jaccard_similarity.hpp>
 #include <theta_sketch.hpp>
#endif
#if __has_include( <sux/function/RecSplit.hpp> )
 #include <sux/function/RecSplit.hpp>
 #define ADS_HAS_RECSPLIT 1
#endif
// ConsensusRecSplit uses std::cout and assert() without including them
#include <cassert>
#include <iostream>
#if __has_include( <ConsensusRecSplit.h> )
 #include <ConsensusRecSplit.h>
 #define ADS_HAS_CONSENSUS 1
#endif

#include <atomic>
#include <chrono>
#include <cmath>
#include <cstring>
#include <iostream>
#include <memory>
#include <mutex>
#include <shared_mutex>
#include <span>
#include <stdexcept>
#include <string>
#include <string_view>
#include <thread>
#include <unordered_map>

using namespace ADS::bench;
using Key = std::uint64_t;

namespace
{

/*--------------------------------------------------------------------------*/
/*---------------------------- HASH FUNCTIONS ------------------------------*/
/*--------------------------------------------------------------------------*/

/// the strings of the hashes: n places of a pool of 256 KB, which stays in
/// the cache of level 2, each with its length, all of length len or, for
/// len = 0, of random lengths 1 to 32
struct Strings
{
 std::vector< unsigned char > pool;
 std::vector< std::pair< std::size_t , std::size_t > > at;

 Strings( std::size_t n , std::size_t len , unsigned seed ) {
  std::mt19937_64 g( seed );
  pool.resize( ( std::size_t( 1 ) << 18 ) + 4096 );
  for( auto & c : pool )
   c = static_cast< unsigned char >( g() );
  for( std::size_t i = 0 ; i < n ; ++i ) {
   const std::size_t l = len ? len : 1 + g() % 32;
   at.emplace_back( g() % ( std::size_t( 1 ) << 18 ) , l );
   }
  }
 };

/// the hashes of the strings of S by h( p , l ), in nanoseconds per string
template< class F >
void hashes( const char * what , const std::string & who , const Strings & S ,
	     int r , F && h )
{
 if( skip( who ) )
  return;
 print( "hash functions" , what , S.at.size() , who ,
	median( []() { return( 0 ); } ,
		[ & ]( int ) {
		 std::uint64_t s = 0;
		 for( const auto & [ p , l ] : S.at )
		  s += h( S.pool.data() + p , l );
		 sink = sink + s;
		 } ,
		r , S.at.size() ) );
 }

/// the hashes of the words of K by h( k ), each XORed with the hash before
/// it, so that a hash waits for the one before (the latency of a hash, as
/// in the search of a table, not the throughput of a loop that the
/// compiler vectorizes), in nanoseconds per word
template< class F >
void words( const std::string & who , const std::vector< Key > & K , int r ,
	    F && h )
{
 if( skip( who ) )
  return;
 print( "hash functions" , "word" , K.size() , who ,
	median( []() { return( 0 ); } ,
		[ & ]( int ) {
		 std::uint64_t s = 0;
		 for( Key k : K )
		  s = h( k ^ s );
		 sink = sink + s;
		 } ,
		r , K.size() ) );
 }

void hashFunctions( std::size_t n , const std::vector< Key > & K , int r ,
		    unsigned seed )
{
 for( const char * who : { "ADS::FastHash" , "ADS::FastHash A/A" } )
  words( who , K , r , []( Key k ) { return( ADS::hashWord( k ) ); } );
 words( "std::hash identity" , K , r ,
	[]( Key k ) { return( std::hash< Key >()( k ) ); } );
 words( "ADS::splitmix64" , K , r ,
	[]( Key k ) { return( ADS::splitmix64( k ) ); } );
#ifdef ADS_HAS_BOOST
 words( "boost::hash identity" , K , r ,
	[]( Key k ) { return( boost::hash< Key >()( k ) ); } );
#endif
#ifdef ADS_HAS_ABSL
 words( "absl::Hash" , K , r ,
	[]( Key k ) { return( absl::Hash< Key >()( k ) ); } );
#endif
#ifdef ADS_HAS_ANKERL
 words( "ankerl::hash" , K , r , []( Key k ) {
  return( ankerl::unordered_dense::hash< Key >()( k ) );
  } );
#endif
#ifdef ADS_HAS_WYHASH
 words( "wyhash" , K , r , []( Key k ) { return( wyhash64( k , 0 ) ); } );
#endif
#ifdef ADS_HAS_XXH
 words( "XXH3" , K , r ,
	[]( Key k ) { return( XXH3_64bits( &k , sizeof( k ) ) ); } );
#endif
#ifdef ADS_HAS_RAPIDHASH
 words( "rapidhash" , K , r ,
	[]( Key k ) { return( rapidhash( &k , sizeof( k ) ) ); } );
#endif

 using U = const unsigned char *;
 auto view = []( U p , std::size_t l ) {
  return( std::string_view( reinterpret_cast< const char * >( p ) , l ) );
  };
 for( std::size_t len : { 3 , 8 , 16 , 24 , 64 , 256 , 4096 , 0 } ) {
  const Strings S( len > 256 ? n / 16 : n , len , seed );
  const std::string what =
    len ? "bytes " + std::to_string( len ) : std::string( "bytes 1-32" );
  for( const char * who : { "ADS::FastHash" , "ADS::FastHash A/A" } )
   hashes( what.c_str() , who , S , r ,
	   []( U p , std::size_t l ) { return( ADS::hashBytes( p , l ) ); } );
  hashes( what.c_str() , "std::hash" , S , r , [ & ]( U p , std::size_t l ) {
   return( std::hash< std::string_view >()( view( p , l ) ) );
   } );
#ifdef ADS_HAS_BOOST
  hashes( what.c_str() , "boost::hash" , S , r , [ & ]( U p , std::size_t l ) {
   return( boost::hash< std::string_view >()( view( p , l ) ) );
   } );
#endif
#ifdef ADS_HAS_ABSL
  hashes( what.c_str() , "absl::Hash" , S , r , [ & ]( U p , std::size_t l ) {
   return( absl::Hash< std::string_view >()( view( p , l ) ) );
   } );
#endif
#ifdef ADS_HAS_ANKERL
  hashes( what.c_str() , "ankerl::hash" , S , r ,
	  [ & ]( U p , std::size_t l ) {
   return(
     ankerl::unordered_dense::hash< std::string_view >()( view( p , l ) ) );
   } );
#endif
#ifdef ADS_HAS_XXH
  hashes( what.c_str() , "XXH3" , S , r ,
	  []( U p , std::size_t l ) { return( XXH3_64bits( p , l ) ); } );
#endif
#ifdef ADS_HAS_WYHASH
  hashes( what.c_str() , "wyhash" , S , r ,
	  []( U p ,
	      std::size_t l ) { return( wyhash( p , l , 0 , _wyp ) ); } );
#endif
#ifdef ADS_HAS_RAPIDHASH
  hashes( what.c_str() , "rapidhash" , S , r ,
	  []( U p , std::size_t l ) { return( rapidhash( p , l ) ); } );
#endif
  }
 }

/*--------------------------------------------------------------------------*/
/*------------------------------- HASH MAPS --------------------------------*/
/*--------------------------------------------------------------------------*/

/// n distinct random strings of 8 to 24 letters and digits
std::vector< std::string > words( std::size_t n , unsigned seed )
{
 static const char a[] = "abcdefghijklmnopqrstuvwxyz"
			 "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789";
 std::mt19937_64 g( seed );
 std::unordered_set< std::string > seen;
 std::vector< std::string > W;
 while( W.size() < n ) {
  std::string s( 8 + g() % 17 , ' ' );
  for( auto & c : s )
   c = a[ g() % 62 ];
  if( seen.insert( s ).second )
   W.push_back( std::move( s ) );
  }
 return( W );
 }

/// the five cases on the map that make() builds, on the keys K (inserted),
/// H (K in random order) and Q (absent), by ins( d , k ) , find( d , k )
/// (the value, or 0), erase( d , k ) and sum( d ) (the sum of the values
/// by the iterators)
template< class T , class M , class I , class F , class E , class S >
void maps( const std::string & type , const std::string & who ,
	   const std::vector< T > & K , const std::vector< T > & H ,
	   const std::vector< T > & Q , int r , M && make , I && ins ,
	   F && find ,
	   E && erase , S && sum )
{
 if( skip( who ) )
  return;
 const std::size_t n = K.size();
 print( "hash maps" , "insert " + type , n , who ,
	median(
	  make ,
	  [ & ]( auto & e ) {
	   for( std::size_t i = 0 ; i < n ; ++i )
	    ins( e , K[ i ] , i + 1 );
	   } ,
	  r , n ) );
 auto d = make();
 for( std::size_t i = 0 ; i < n ; ++i )
  ins( d , K[ i ] , i + 1 );
 print( "hash maps" , "lookup hit " + type , n , who ,
	median( []() { return( 0 ); } ,
		[ & ]( int ) {
		 Key s = 0;
		 for( const T & k : H )
		  s += find( d , k );
		 sink = sink + s;
		 } ,
		r , n ) );
 print( "hash maps" , "lookup miss " + type , n , who ,
	median( []() { return( 0 ); } ,
		[ & ]( int ) {
		 Key s = 0;
		 for( const T & k : Q )
		  s += find( d , k );
		 sink = sink + s;
		 } ,
		r , n ) );
 print( "hash maps" , "visit " + type , n , who ,
	median( []() { return( 0 ); } ,
		[ & ]( int ) { sink = sink + sum( d ); } , r , n ) );
 print( "hash maps" , "erase " + type , n , who ,
	median(
	  [ & ]() {
	   auto e = make();
	   for( std::size_t i = 0 ; i < n ; ++i )
	    ins( e , K[ i ] , i + 1 );
	   return( e );
	   } ,
	  [ & ]( auto & e ) {
	   for( const T & k : H )
	    erase( e , k );
	   } ,
	  r , n ) );
 }

/// the sum of the values of a range of pairs
template< class D >
Key total( const D & d )
{
 Key s = 0;
 for( const auto & [ k , v ] : d )
  s += v;
 return( s );
 }

/// the smallest prime >= x
std::size_t prime( std::size_t x )
{
 for( ; ; ++x ) {
  bool p = x > 1;
  for( std::size_t d = 2 ; p && ( d * d <= x ) ; ++d )
   p = x % d;
  if( p )
   return( x );
  }
 }

/// the battery of the maps on the keys of type T, named type
template< class T >
void hashMaps( const std::string & type , const std::vector< T > & K ,
	       const std::vector< T > & H , const std::vector< T > & Q ,
	       int r )
{
 const std::size_t n = K.size();
 using FH = ADS::FastHash< T >;
 auto stdIns = []( auto & d , const T & k , Key v ) { d.emplace( k , v ); };
 auto stdFind = []( const auto & d , const T & k ) {
  const auto it = d.find( k );
  return( it == d.end() ? Key( 0 ) : it->second );
  };
 auto stdErase = []( auto & d , const T & k ) { d.erase( k ); };
 auto adsIns = []( auto & d , const T & k , Key v ) { d.insert( k , v ); };
 auto adsLook = []( const auto & d , const T & k ) {
  const auto o = d.lookup( k );
  return( o ? *o : Key( 0 ) );
  };
 auto adsErase = []( auto & d , const T & k ) { d.remove( k ); };
 auto adsFind = []( const auto & d , const T & k ) {
  const Key * v = d.find( k );
  return( v ? *v : Key( 0 ) );
  };
 auto sum = []( const auto & d ) { return( total( d ) ); };

 for( const char * who : { "ADS::FlatHashTable" , "ADS::FlatHashTable A/A" } )
  maps(
    type , who , K , H , Q , r ,
    []() { return( ADS::FlatHashTable< T , Key , FH >() ); } , adsIns ,
    adsFind ,
    adsErase , sum );
 for( const char * who : { "ADS::DenseHashMap" , "ADS::DenseHashMap A/A" } )
  maps(
    type , who , K , H , Q , r ,
    []() { return( ADS::DenseHashMap< T , Key , FH >() ); } , adsIns ,
    adsFind ,
    adsErase , sum );
 maps(
   type , "ADS::FlatHashTable std::hash" , K , H , Q , r ,
   []() { return( ADS::FlatHashTable< T , Key , std::hash< T > >() ); } ,
   adsIns ,
   adsFind , adsErase , sum );
 maps(
   type , "std::unordered_map" , K , H , Q , r ,
   []() { return( std::unordered_map< T , Key >() ); } , stdIns , stdFind ,
   stdErase , sum );
#ifdef ADS_HAS_BOOST
 maps(
   type , "boost::unordered_map" , K , H , Q , r ,
   []() { return( boost::unordered_map< T , Key >() ); } , stdIns , stdFind ,
   stdErase , sum );
 maps(
   type , "boost::unordered_node_map" , K , H , Q , r ,
   []() { return( boost::unordered_node_map< T , Key >() ); } , stdIns ,
   stdFind ,
   stdErase , sum );
 maps(
   type , "boost::unordered_flat_map" , K , H , Q , r ,
   []() { return( boost::unordered_flat_map< T , Key >() ); } , stdIns ,
   stdFind ,
   stdErase , sum );
#endif
#ifdef ADS_HAS_ABSL
 maps(
   type , "absl::flat_hash_map" , K , H , Q , r ,
   []() { return( absl::flat_hash_map< T , Key >() ); } , stdIns , stdFind ,
   stdErase , sum );
#endif
#ifdef ADS_HAS_ANKERL
 maps(
   type , "ankerl::unordered_dense::map" , K , H , Q , r ,
   []() { return( ankerl::unordered_dense::map< T , Key >() ); } , stdIns ,
   stdFind , stdErase , sum );
#endif
#ifdef ADS_HAS_TSL
 maps(
   type , "tsl::robin_map" , K , H , Q , r ,
   []() { return( tsl::robin_map< T , Key >() ); } , stdIns , stdFind ,
   stdErase ,
   sum );
#endif
#ifdef ADS_HAS_LIBCUCKOO
 maps(
   type , "libcuckoo::cuckoohash_map" , K , H , Q , r ,
   []() { return( libcuckoo::cuckoohash_map< T , Key >() ); } ,
   []( auto & d , const T & k , Key v ) { d.insert( k , v ); } ,
   []( const auto & d , const T & k ) {
    Key v = 0;
    d.find( k , v );
    return( v );
    } ,
   []( auto & d , const T & k ) { d.erase( k ); } ,
   []( auto & d ) {
    Key s = 0;
    auto t =
      const_cast< std::remove_cvref_t< decltype( d ) > & >( d ).lock_table();
    for( const auto & [ k , v ] : t )
     s += v;
    return( s );
    } );
#endif
 maps(
   type , "ADS::BucketCuckooTable" , K , H , Q , r ,
   []() { return( ADS::BucketCuckooTable< T , Key >() ); } , adsIns , adsFind ,
   adsErase , sum );
 maps(
   type , "ADS::ChainedHashTable" , K , H , Q , r ,
   [ n ]() {
    return( ADS::ChainedHashTable< T , Key , ADS::Chain::FRONT , FH >( n ) );
    } ,
   adsIns , adsLook , adsErase , sum );
 maps(
   type , "ADS::OpenHashTable linear" , K , H , Q , r ,
   [ n ]() {
    return( ADS::OpenHashTable< T , Key , FH >( prime( 2 * n ) ,
					       ADS::Probing::linear() ) );
    } ,
   adsIns , adsLook , adsErase , sum );
 maps(
   type , "ADS::CuckooHashTable" , K , H , Q , r ,
   []() { return( ADS::CuckooHashTable< T , Key , FH >() ); } , adsIns ,
   adsLook ,
   adsErase , sum );
 }

/*--------------------------------------------------------------------------*/
/*-------------------------------- FILTERS ---------------------------------*/
/*--------------------------------------------------------------------------*/

/// the build of the filter by build( K ) and the queries of the hits H and
/// of the misses Q by has( f , k ); the bits per key by bits( f ), and the
/// false positives, to the standard error
template< class B , class F , class Z >
void filters( const std::string & who , const std::vector< Key > & K ,
	      const std::vector< Key > & H , const std::vector< Key > & Q ,
	      int r , B && build , F && has , Z && bits )
{
 if( skip( who ) )
  return;
 const std::size_t n = K.size();
 print( "filters" , "build" , n , who ,
	median( []() { return( 0 ); } ,
		[ & ]( int ) {
		 auto f = build( K );
		 sink = sink + bits( f );
		 } ,
		r , n ) );
 auto f = build( K );
 std::size_t yes = 0;
 for( Key k : Q )
  yes += has( f , k ) ? 1 : 0;
 std::cerr << "filters\t" << n << '\t' << who << "\tbits/key "
	   << double( bits( f ) ) / double( n ) << "\tfalse positives "
	   << double( yes ) / double( Q.size() ) << '\n';
 print( "filters" , "query hit" , n , who ,
	median( []() { return( 0 ); } ,
		[ & ]( int ) {
		 std::size_t s = 0;
		 for( Key k : H )
		  s += has( f , k );
		 sink = sink + s;
		 } ,
		r , n ) );
 print( "filters" , "query miss" , n , who ,
	median( []() { return( 0 ); } ,
		[ & ]( int ) {
		 std::size_t s = 0;
		 for( Key k : Q )
		  s += has( f , k );
		 sink = sink + s;
		 } ,
		r , n ) );
 }

/// the filter that make() builds, filled by ins( f , k ) as the build of
/// filters(), then the removals of the keys in the order H by
/// rem( f , k )
template< class M , class I , class F , class R , class Z >
void dynamic( const std::string & who , const std::vector< Key > & K ,
	      const std::vector< Key > & H , const std::vector< Key > & Q ,
	      int r , M && make , I && ins , F && has , R && rem , Z && bits )
{
 if( skip( who ) )
  return;
 auto fill = [ & ]( const std::vector< Key > & S ) {
  auto f = make( S.size() );
  for( Key k : S )
   ins( f , k );
  return( f );
  };
 filters( who , K , H , Q , r , fill , has , bits );
 print( "filters" , "remove" , K.size() , who ,
	median( [ & ]() { return( fill( K ) ); } ,
		[ & ]( auto & f ) {
		 std::size_t s = 0;
		 for( Key k : H )
		  s += rem( f , k );
		 sink = sink + s;
		 } ,
		r , K.size() ) );
 }

/// the filter that make() builds, filled by ins( f , k ) as the build of
/// filters(), for the filters with no removals
template< class M , class I , class F , class Z >
void dynamic( const std::string & who , const std::vector< Key > & K ,
	      const std::vector< Key > & H , const std::vector< Key > & Q ,
	      int r , M && make , I && ins , F && has , Z && bits )
{
 auto fill = [ & ]( const std::vector< Key > & S ) {
  auto f = make( S.size() );
  for( Key k : S )
   ins( f , k );
  return( f );
  };
 filters( who , K , H , Q , r , fill , has , bits );
 }

#ifdef ADS_HAS_RIBBON
/// the settings of the standard Ribbon filter of RocksDB, with
/// coefficients of 64 bits and results of C bits
template< std::uint32_t C >
struct RibbonSettings
{
 static constexpr bool kIsFilter = true;
 static constexpr bool kHomogeneous = false;
 static constexpr bool kFirstCoeffAlwaysOne = true;
 static constexpr bool kUseSmash = false;
 static constexpr bool kAllowZeroStarts = false;
 static constexpr std::uint32_t kFixedNumColumns = C;
 using CoeffRow = std::uint64_t;
 using Hash = std::uint64_t;
 using Key = std::uint64_t;
 using Seed = std::uint32_t;
 using Index = std::size_t;
 using ResultRow = std::uint32_t;

 static Hash HashFn( const Hash & k , Seed seed ) {
  return( ADS::hashWord( k , seed ) );
  }
 };

/// the standard Ribbon filter of RocksDB with the rows of RibbonFilter
template< std::uint32_t C >
class StandardRibbon
{
 IMPORT_RIBBON_IMPL_TYPES( RibbonSettings< C > );

 /// the rows of RibbonFilter for n keys
 static std::size_t rows( std::size_t n ) {
  const double eps =
    std::max( 0.01 , 0.0083 * std::log2( double( n ) ) - 0.025 );
  return( InterleavedSoln::RoundUpNumSlots(
    std::size_t( std::ceil( double( n ) * ( 1 + eps ) ) ) ) );
  }

 std::size_t f_m;
 std::size_t f_bytes;
 std::unique_ptr< char[] > f_data;
 InterleavedSoln f_soln;
 Hasher f_hasher;

 public:
 explicit StandardRibbon( const std::vector< Key > & S )
     : f_m( rows( S.size() ) ) , f_bytes( ( f_m * C + 7 ) / 8 ) ,
       f_data( new char[ f_bytes ] ) , f_soln( f_data.get() , f_bytes ) {
  Banding b( f_m );
  if( ! b.ResetAndFindSeedToSolve( f_m , S.begin() , S.end() ) )
   throw( std::runtime_error( "StandardRibbon: no seed" ) );
  f_hasher.SetOrdinalSeed( b.GetOrdinalSeed() );
  f_soln.BackSubstFrom( b );
  }

 bool contain( Key k ) const { return( f_soln.FilterQuery( k , f_hasher ) ); }

 std::size_t bits( void ) const { return( 8 * f_bytes ); }
 };
#endif

/// the identity on the keys, which are random already
struct Identity
{
 std::size_t operator()( Key k ) const { return( std::size_t( k ) ); }
 };

void allFilters( const std::vector< Key > & K , const std::vector< Key > & H ,
		 const std::vector< Key > & Q , int r )
{
 const std::size_t n = K.size();
 for( const char * who : { "ADS::BloomFilter" , "ADS::BloomFilter A/A" } )
  filters(
    who , K , H , Q , r ,
    [ n ]( const auto & S ) {
     ADS::BloomFilter< Key , Identity > f( 10 * n , 7 );
     for( Key k : S )
      f.insert( k );
     return( f );
     } ,
    []( const auto & f , Key k ) { return( f.maybe( k ) ); } ,
    []( const auto & f ) { return( f.bits() ); } );
 filters(
   "ADS::PartitionedBloomFilter" , K , H , Q , r ,
   [ n ]( const auto & S ) {
    ADS::PartitionedBloomFilter< Key , Identity > f( 10 * n , 7 );
    for( Key k : S )
     f.insert( k );
    return( f );
    } ,
   []( const auto & f , Key k ) { return( f.maybe( k ) ); } ,
   []( const auto & f ) { return( f.bits() ); } );
 {
  // the blocked filters of Bloom of 2^b bytes, about 10 bits per key, the
  // size of the one of fastfilter, whose blocks are a power of 2
  const int b =
    std::max( 5 , int( std::lround( std::log2( 10.0 * double( n ) / 8 ) ) ) );
  const double bits = double( std::size_t( 8 ) << b ) / double( n );
  filters(
    "ADS::BlockedBloomFilter" , K , H , Q , r ,
    [ & ]( const auto & S ) {
     ADS::BlockedBloomFilter< Key > f( n , bits );
     for( Key k : S )
      f.insert( k );
     return( f );
     } ,
    []( const auto & f , Key k ) { return( f.maybe( k ) ); } ,
    []( const auto & f ) { return( f.bits() ); } );
#ifdef ADS_HAS_FASTFILTER
  filters(
    "fastfilter::SimdBlockFilter" , K , H , Q , r ,
    [ b ]( const auto & S ) {
     auto f = std::make_unique< SimdBlockFilter<> >( b );
     for( Key k : S )
      f->Add( k );
     return( f );
     } ,
    []( const auto & f , Key k ) { return( f->Find( k ) ); } ,
    [ b ]( const auto & ) { return( std::size_t( 8 ) << b ); } );
#endif
  }
 filters(
   "ADS::BinaryFuseFilter 8" , K , H , Q , r ,
   []( const auto & S ) {
    return( ADS::BinaryFuseFilter< Key , std::uint8_t >( S ) );
    } ,
   []( const auto & f , Key k ) { return( f.maybe( k ) ); } ,
   []( const auto & f ) { return( f.bits() ); } );
 filters(
   "ADS::BinaryFuseFilter 16" , K , H , Q , r ,
   []( const auto & S ) {
    return( ADS::BinaryFuseFilter< Key , std::uint16_t >( S ) );
    } ,
   []( const auto & f , Key k ) { return( f.maybe( k ) ); } ,
   []( const auto & f ) { return( f.bits() ); } );
#ifdef ADS_HAS_XORFILTER
 {
  struct Fuse8
  {
   binary_fuse8_t f;
   explicit Fuse8( std::vector< Key > S ) {
    binary_fuse8_allocate( std::uint32_t( S.size() ) , &f );
    binary_fuse8_populate( S.data() , std::uint32_t( S.size() ) , &f );
    }
   ~Fuse8() { binary_fuse8_free( &f ); }
   };
  struct Fuse16
  {
   binary_fuse16_t f;
   explicit Fuse16( std::vector< Key > S ) {
    binary_fuse16_allocate( std::uint32_t( S.size() ) , &f );
    binary_fuse16_populate( S.data() , std::uint32_t( S.size() ) , &f );
    }
   ~Fuse16() { binary_fuse16_free( &f ); }
   };
  struct Xor8
  {
   xor8_t f;
   explicit Xor8( std::vector< Key > S ) {
    xor8_allocate( std::uint32_t( S.size() ) , &f );
    xor8_buffered_populate( S.data() , std::uint32_t( S.size() ) , &f );
    }
   ~Xor8() { xor8_free( &f ); }
   };
  filters(
    "xorfilter::binary_fuse8" , K , H , Q , r ,
    []( const auto & S ) { return( std::make_unique< Fuse8 >( S ) ); } ,
    []( const auto & f , Key k ) {
     return( binary_fuse8_contain( k , &f->f ) );
     } ,
    []( const auto & f ) {
     return( 8 * binary_fuse8_size_in_bytes( &f->f ) );
     } );
  filters(
    "xorfilter::binary_fuse16" , K , H , Q , r ,
    []( const auto & S ) { return( std::make_unique< Fuse16 >( S ) ); } ,
    []( const auto & f , Key k ) {
     return( binary_fuse16_contain( k , &f->f ) );
     } ,
    []( const auto & f ) {
     return( 8 * binary_fuse16_size_in_bytes( &f->f ) );
     } );
  filters(
    "xorfilter::xor8" , K , H , Q , r ,
    []( const auto & S ) { return( std::make_unique< Xor8 >( S ) ); } ,
    []( const auto & f , Key k ) { return( xor8_contain( k , &f->f ) ); } ,
    []( const auto & f ) { return( 8 * xor8_size_in_bytes( &f->f ) ); } );
  }
#endif
 filters(
   "ADS::RibbonFilter 8" , K , H , Q , r ,
   []( const auto & S ) {
    return( ADS::RibbonFilter< Key , std::uint8_t >( S ) );
    } ,
   []( const auto & f , Key k ) { return( f.maybe( k ) ); } ,
   []( const auto & f ) { return( f.bits() ); } );
 filters(
   "ADS::RibbonFilter 16" , K , H , Q , r ,
   []( const auto & S ) {
    return( ADS::RibbonFilter< Key , std::uint16_t >( S ) );
    } ,
   []( const auto & f , Key k ) { return( f.maybe( k ) ); } ,
   []( const auto & f ) { return( f.bits() ); } );
#ifdef ADS_HAS_RIBBON
 filters(
   "fastfilter::StandardRibbon 8" , K , H , Q , r ,
   []( const auto & S ) {
    return( std::make_unique< StandardRibbon< 8 > >( S ) );
    } ,
   []( const auto & f , Key k ) { return( f->contain( k ) ); } ,
   []( const auto & f ) { return( f->bits() ); } );
 filters(
   "fastfilter::StandardRibbon 16" , K , H , Q , r ,
   []( const auto & S ) {
    return( std::make_unique< StandardRibbon< 16 > >( S ) );
    } ,
   []( const auto & f , Key k ) { return( f->contain( k ) ); } ,
   []( const auto & f ) { return( f->bits() ); } );
#endif
 dynamic(
   "ADS::CuckooFilter 8" , K , H , Q , r ,
   []( std::size_t m ) {
    return( ADS::CuckooFilter< Key , std::uint8_t >( m ) );
    } ,
   []( auto & f , Key k ) { f.insert( k ); } ,
   []( const auto & f , Key k ) { return( f.maybe( k ) ); } ,
   []( auto & f , Key k ) { return( f.remove( k ) ); } ,
   []( const auto & f ) { return( f.bits() ); } );
 dynamic(
   "ADS::CuckooFilter 16" , K , H , Q , r ,
   []( std::size_t m ) {
    return( ADS::CuckooFilter< Key , std::uint16_t >( m ) );
    } ,
   []( auto & f , Key k ) { f.insert( k ); } ,
   []( const auto & f , Key k ) { return( f.maybe( k ) ); } ,
   []( auto & f , Key k ) { return( f.remove( k ) ); } ,
   []( const auto & f ) { return( f.bits() ); } );
 dynamic(
   "ADS::PrefixFilter" , K , H , Q , r ,
   []( std::size_t m ) {  // the class, not its deprecated alias
    return( ADS::detail::PrefixFilter< Key >( m ) );
    } ,
   []( auto & f , Key k ) { f.insert( k ); } ,
   []( const auto & f , Key k ) { return( f.maybe( k ) ); } ,
   []( const auto & f ) { return( f.bits() ); } );
#ifdef ADS_HAS_CUCKOOFILTER
 dynamic(
   "fastfilter::CuckooFilter 8" , K , H , Q , r ,
   []( std::size_t m ) {
    return( std::make_unique< cuckoofilter::CuckooFilter< Key , 8 > >( m ) );
    } ,
   []( auto & f , Key k ) { f->Add( k ); } ,
   []( const auto & f , Key k ) { return( f->Contain( k ) == 0 ); } ,
   []( auto & f , Key k ) { return( f->Delete( k ) == 0 ); } ,
   []( const auto & f ) { return( 8 * f->SizeInBytes() ); } );
 dynamic(
   "fastfilter::CuckooFilter 16" , K , H , Q , r ,
   []( std::size_t m ) {
    return( std::make_unique< cuckoofilter::CuckooFilter< Key , 16 > >( m ) );
    } ,
   []( auto & f , Key k ) { f->Add( k ); } ,
   []( const auto & f , Key k ) { return( f->Contain( k ) == 0 ); } ,
   []( auto & f , Key k ) { return( f->Delete( k ) == 0 ); } ,
   []( const auto & f ) { return( 8 * f->SizeInBytes() ); } );
#endif
 for( const char * who : { "ADS::CountingQuotientFilter 8" ,
			   "ADS::CountingQuotientFilter 8 A/A" } )
  dynamic(
    who , K , H , Q , r ,
    []( std::size_t m ) {
     return( ADS::CountingQuotientFilter< Key , std::uint8_t >( m ) );
     } ,
    []( auto & f , Key k ) { f.insert( k ); } ,
    []( const auto & f , Key k ) { return( f.maybe( k ) ); } ,
    []( auto & f , Key k ) { return( f.remove( k ) ); } ,
    []( const auto & f ) { return( f.bits() ); } );
 dynamic(
   "ADS::CountingQuotientFilter 16" , K , H , Q , r ,
   []( std::size_t m ) {
    return( ADS::CountingQuotientFilter< Key , std::uint16_t >( m ) );
    } ,
   []( auto & f , Key k ) { f.insert( k ); } ,
   []( const auto & f , Key k ) { return( f.maybe( k ) ); } ,
   []( auto & f , Key k ) { return( f.remove( k ) ); } ,
   []( const auto & f ) { return( f.bits() ); } );
 dynamic(
   "ADS::VectorQuotientFilter 8" , K , H , Q , r ,
   []( std::size_t m ) {
    return( ADS::VectorQuotientFilter< Key , std::uint8_t >( m ) );
    } ,
   []( auto & f , Key k ) { f.insert( k ); } ,
   []( const auto & f , Key k ) { return( f.maybe( k ) ); } ,
   []( auto & f , Key k ) { return( f.remove( k ) ); } ,
   []( const auto & f ) { return( f.bits() ); } );
 dynamic(
   "ADS::VectorQuotientFilter 16" , K , H , Q , r ,
   []( std::size_t m ) {
    return( ADS::VectorQuotientFilter< Key , std::uint16_t >( m ) );
    } ,
   []( auto & f , Key k ) { f.insert( k ); } ,
   []( const auto & f , Key k ) { return( f.maybe( k ) ); } ,
   []( auto & f , Key k ) { return( f.remove( k ) ); } ,
   []( const auto & f ) { return( f.bits() ); } );
#ifdef ADS_HAS_CQF
 {  // of its authors, at the slots and the remainders of 8 bits of ADS
  struct Cqf
  {
   void * f;
   explicit Cqf( std::size_t m ) {
    const auto s = std::max< std::size_t >(
      64 , std::bit_ceil( std::size_t( std::ceil( double( m ) / 0.95 ) ) ) );
    f = cqfNew( s , std::countr_zero( s ) + 8 );
    }
   ~Cqf() { cqfFree( f ); }
   };
  dynamic(
    "cqf::QF 8" , K , H , Q , r ,
    []( std::size_t m ) { return( std::make_unique< Cqf >( m ) ); } ,
    []( auto & f , Key k ) { cqfInsert( f->f , k ); } ,
    []( const auto & f , Key k ) { return( cqfCount( f->f , k ) > 0 ); } ,
    []( auto & f , Key k ) { return( cqfRemove( f->f , k ) != 0 ); } ,
    []( const auto & f ) { return( 8 * cqfBytes( f->f ) ); } );
  }
#endif
#ifdef ADS_HAS_VQF
 {  // of its authors, at the slots of ADS
  struct Vqf
  {
   void * f;
   explicit Vqf( std::size_t m )
       : f( vqfNew( std::uint64_t( std::ceil( double( m ) / 0.9 ) ) ) ) { }
   ~Vqf() { vqfFree( f ); }
   };
  dynamic(
    "vqf::vqf 8" , K , H , Q , r ,
    []( std::size_t m ) { return( std::make_unique< Vqf >( m ) ); } ,
    []( auto & f , Key k ) { vqfInsert( f->f , k ); } ,
    []( const auto & f , Key k ) { return( vqfContains( f->f , k ) != 0 ); } ,
    []( auto & f , Key k ) { return( vqfRemove( f->f , k ) != 0 ); } ,
    []( const auto & f ) { return( 8 * vqfBytes( f->f ) ); } );
  }
#endif
 }

/*--------------------------------------------------------------------------*/
/*----------------------------- RANGE FILTERS ------------------------------*/
/*--------------------------------------------------------------------------*/

/// the range filter build( K ), its bits per key and its queries by
/// may( f , a , b ) of the empty ranges of l keys, at random and right
/// after the keys; the false positives to the standard error
template< class B , class F , class Z >
void ranges( const std::string & who , const std::vector< Key > & K , int r ,
	     std::uint64_t seed , B && build , F && may , Z && bits ,
	     std::uint64_t maxLength = ~std::uint64_t( 0 ) )
{
 if( skip( who ) )
  return;
 const std::size_t n = K.size();
 std::vector< Key > S = K;
 std::sort( S.begin() , S.end() );
 print( "ranges" , "build" , n , who ,
	median( []() { return( 0 ); } ,
		[ & ]( int ) {
		 auto f = build( K );
		 sink = sink + bits( f );
		 } ,
		r , n ) );
 auto f = build( K );
 std::cerr << "ranges\t" << n << '\t' << who << "\tbits/key "
	   << double( bits( f ) ) / double( n ) << '\n';
 for( std::uint64_t l : { 1 , 32 , 1024 } ) {
  if( l > maxLength )
   continue;
  // the empty ranges [ a , a + l - 1 ], at random and right after a key
  std::vector< Key > U , C;
  std::mt19937_64 g( seed + l );
  while( U.size() < n ) {
   const Key a = g() >> 1;
   const auto it = std::lower_bound( S.begin() , S.end() , a );
   if( ( it == S.end() ) || ( *it > a + l - 1 ) )
    U.push_back( a );
   }
  for( std::size_t i = 0 ; ( i + 1 < n ) && ( C.size() < n ) ; ++i )
   if( S[ i + 1 ] - S[ i ] > l )
    C.push_back( S[ i ] + 1 );
  std::shuffle( C.begin() , C.end() , g );
  for( const auto & [ what , A ] :
       { std::pair( "uncorrelated" , &U ) ,
	 std::pair( "correlated" , &C ) } ) {
   std::size_t yes = 0;
   for( Key a : *A )
    yes += may( f , a , a + l - 1 ) ? 1 : 0;
   const std::string cell =
     std::string( "query " ) + what + " l=" + std::to_string( l );
   std::cerr << "ranges\t" << n << '\t' << who << '\t' << cell
	     << "\tfalse positives " << double( yes ) / double( A->size() )
	     << '\n';
   print( "ranges" , cell , n , who ,
	  median( []() { return( 0 ); } ,
		  [ & ]( int ) {
		   std::size_t s = 0;
		   for( Key a : *A )
		    s += may( f , a , a + l - 1 );
		   sink = sink + s;
		   } ,
		  r , A->size() ) );
   }
  }
 }

void rangeFilters( const std::vector< Key > & K , int r , std::uint64_t seed )
{
 auto bits = []( const auto & f ) { return( f.sizeInBits() ); };
 auto may = []( const auto & f , Key a , Key b ) {
  return( f.mayContain( a , b ) );
  };
 for( const char * who :
      { "ADS::GrafiteFilter 16" , "ADS::GrafiteFilter 16 A/A" } )
  ranges(
    who , K , r , seed ,
    []( const auto & S ) { return( ADS::GrafiteFilter< Key >( S , 16 ) ); } ,
    may , bits );
 ranges(
   "ADS::GrafiteFilter 12" , K , r , seed ,
   []( const auto & S ) { return( ADS::GrafiteFilter< Key >( S , 12 ) ); } ,
   may , bits );
 ranges(
   "ADS::GrafiteFilter 20" , K , r , seed ,
   []( const auto & S ) { return( ADS::GrafiteFilter< Key >( S , 20 ) ); } ,
   may , bits );
 ranges(
   "ADS::BucketingFilter 16" , K , r , seed ,
   []( const auto & S ) { return( ADS::BucketingFilter< Key >( S , 16 ) ); } ,
   may , bits );
 // the Memento filters of slots of 16 bits, mementos of 5 bits (the ranges
 // of 1 to 32 keys in at most two partitions, those of 1024 keys in 33)
 // and of slots of 32 bits, mementos of 10 bits and fingerprints of 14
 ranges(
   "ADS::MementoFilter 16 r=5" , K , r , seed ,
   []( const auto & S ) {
    ADS::MementoFilter< Key , std::uint16_t > f( S.size() , 5 );
    for( Key k : S )
     f.insert( k );
    return( f );
    } ,
   may , []( const auto & f ) { return( f.bits() ); } );
 ranges(
   "ADS::MementoFilter 32 r=10" , K , r , seed ,
   []( const auto & S ) {
    ADS::MementoFilter< Key , std::uint32_t > f( S.size() , 10 , 14 );
    for( Key k : S )
     f.insert( k );
    return( f );
    } ,
   may , []( const auto & f ) { return( f.bits() ); } );
#ifdef ADS_HAS_MEMENTO
 {  // of its authors, at the slots, the mementos and the fingerprints of
    // ADS, by insertions
  struct Memento
  {
   void * f;
   Memento( const std::vector< Key > & S , int rb , int fb ) {
    const auto s = std::max< std::size_t >(
      64 ,
      std::bit_ceil( std::size_t( std::ceil( double( S.size() ) / 0.95 ) ) ) );
    f = mementoNew( s , std::countr_zero( s ) + fb , rb );
    for( Key k : S )
     mementoInsert( f , k );
    }
   ~Memento() { mementoFree( f ); }
   };
  auto mayM = []( const auto & f , Key a , Key b ) {
   return( mementoRange( f->f , a , b ) != 0 );
   };
  auto bitsM = []( const auto & f ) { return( 8 * mementoBytes( f->f ) ); };
  ranges(
    "Memento::QF 16 r=5" , K , r , seed ,
    []( const auto & S ) {
     return( std::make_unique< Memento >( S , 5 , 11 ) );
     } ,
    mayM , bitsM );
  ranges(
    "Memento::QF 24 r=10" , K , r , seed ,
    []( const auto & S ) {
     return( std::make_unique< Memento >( S , 10 , 14 ) );
     } ,
    mayM , bitsM );
  }
#endif
 // a filter of points asked the l points of the range
 ranges(
   "ADS::BinaryFuseFilter 16 (points)" , K , r , seed ,
   []( const auto & S ) {
    return( ADS::BinaryFuseFilter< Key , std::uint16_t >( S ) );
    } ,
   []( const auto & f , Key a , Key b ) {
    for( Key x = a ; ; ++x ) {
     if( f.maybe( x ) )
      return( true );
     if( x == b )
      return( false );
     }
    } ,
   []( const auto & f ) { return( f.bits() ); } , 32 );
 }

/*--------------------------------------------------------------------------*/
/*-------------------------------- SKETCHES --------------------------------*/
/*--------------------------------------------------------------------------*/

/// the plain HyperLogLog of Flajolet et al., a byte per register with the
/// highest level seen, the estimate of the harmonic mean and the linear
/// counting below 5 m / 2, on the hash of the sketches of ADS
struct PlainHyperLogLog
{
 std::vector< std::uint8_t > R;  ///< the registers
 unsigned p;                     ///< the precision

 explicit PlainHyperLogLog( unsigned q )
     : R( std::size_t( 1 ) << q , 0 ) , p( q ) { }

 void insert( Key k ) {
  const std::uint64_t h = ADS::detail::sketchHash( ADS::FastHash< Key >() ,
						   k );
  const std::size_t i = std::size_t( h >> ( 64 - p ) );
  const auto l = std::uint8_t(
    std::countl_zero( ( h << p ) | ( ( std::uint64_t( 1 ) << p ) - 1 ) ) + 1 );
  R[ i ] = std::max( R[ i ] , l );
  }

 void merge( const PlainHyperLogLog & o ) {
  for( std::size_t i = 0 ; i < R.size() ; ++i )
   R[ i ] = std::max( R[ i ] , o.R[ i ] );
  }

 double estimate( void ) const {
  const double m = double( R.size() );
  double s = 0;
  std::size_t z = 0;
  for( const std::uint8_t r : R ) {
   s += std::ldexp( 1.0 , -int( r ) );
   z += r == 0;
   }
  const double e = 0.7213 / ( 1 + 1.079 / m ) * m * m / s;
  return( ( e <= 2.5 * m ) && ( z > 0 ) ? m * std::log( m / double( z ) )
					 : e );
  }
 };

/// the number of calls of an estimate that takes no item in the run of a
/// query, so that the run lasts far more than a tick of the timer
constexpr std::size_t estimates = 1000;

/// the build of a sketch of the stream X by make() and ins( s , x ), in
/// nanoseconds per item, and the query of every item of Q by ask( s , q ),
/// in nanoseconds per query, or, if Q is empty, `estimates` calls of
/// ask( s , 0 ), in nanoseconds per call, each through a volatile pointer
/// to the sketch, so that the compiler cannot take the call out of the loop
template< class M , class I , class A >
void sketch( const char * what , const std::string & who ,
	     const std::vector< Key > & X , const std::vector< Key > & Q ,
	     int r ,
	     M && make , I && ins , A && ask )
{
 if( skip( who ) )
  return;
 const auto fill = [ & ]() {
  auto s = make();
  for( Key x : X )
   ins( s , x );
  return( s );
  };
 print( "sketches" , std::string( what ) + " build" , X.size() , who ,
	median( []() { return( 0 ); } ,
		[ & ]( int ) {
		 auto s = fill();
		 sink = sink + std::uint64_t( ask( s , X[ 0 ] ) );
		 } ,
		r , X.size() ) );
 const auto s = fill();
 print( "sketches" , std::string( what ) + " query" , X.size() , who ,
	median( [ & ]() { return( s ); } ,
		[ & ]( auto & t ) {
		 double z = 0;
		 if( Q.empty() ) {
		  const auto * volatile v = &t;
		  for( std::size_t i = 0 ; i < estimates ; ++i )
		   z += double( ask( *v , 0 ) );
		  }
		 for( Key q : Q )
		  z += double( ask( t , q ) );
		 sink = sink + std::uint64_t( z );
		 } ,
		r , Q.empty() ? estimates : Q.size() ) );
 }

/// the number of streams of the errors of the distinct items
constexpr int trials = 32;

/// the relative errors of the estimate est( s ) of the distinct items of a
/// sketch of precision p and of the given bytes, made by make() and filled
/// by ins( s , x ) with each of `trials` streams of n random keys (of the
/// seeds after seed, distinct but with a probability below n^2 / 2^64):
/// their mean, i.e., the bias, and their root mean square, to the standard
/// error
template< class M , class I , class E >
void distinctError( const std::string & who , std::size_t n ,
		    std::uint64_t seed ,
		    unsigned p , std::size_t bytes , M && make , I && ins ,
		    E && est )
{
 if( skip( who ) || listing() )
  return;
 double s = 0 , q = 0;
 for( int t = 0 ; t < trials ; ++t ) {
  std::mt19937_64 g( seed + 1 + std::uint64_t( t ) );
  auto h = make();
  for( std::size_t i = 0 ; i < n ; ++i )
   ins( h , Key( g() >> 1 ) );
  const double e = est( h ) / double( n ) - 1;
  s += e;
  q += e * e;
  }
 std::cerr << "sketches\t" << n << '\t' << who << "\tp " << p << "\tm "
	   << ( std::size_t( 1 ) << p ) << "\tbytes " << bytes
	   << "\tmean relative error " << s / trials << "\trms relative error "
	   << std::sqrt( q / trials ) << '\n';
 }

/// the sketches of a stream: the distinct items of the n keys K by
/// UltraLogLog and its three estimators against the plain HyperLogLog and
/// the HyperLogLog of DataSketches (registers of 8, 6 and 4 bits), timed
/// at the same m (p = 12) and at about the same error (UltraLogLog at
/// p = 11 and 12, the HyperLogLogs at p = 12 and 13), the errors over
/// `trials` streams at p = 11, 12 and 13, with the merge of two sketches
/// (one per run) at p = 12; the frequencies of n items of a Zipf law over
/// n / 10 keys by the Count-Min sketch of 5 rows of 2719 counters, plain
/// and conservative, and the Count sketch against the Count-Min of
/// DataSketches; the similarity of Jaccard of two sets of 2 n / 3 keys
/// sharing n / 3 by the minwise hashing of 256 bins against the theta
/// sketch of DataSketches of 2^8 entries, `estimates` estimates per run;
/// the errors to the standard error, those of UltraLogLog beside the ones
/// of Ertl (which hash4j, in Java, reproduces)
void sketches( const std::vector< Key > & K , int r , std::uint64_t seed )
{
 const std::size_t n = K.size();
 const std::vector< Key > none;
 const auto label = []( const std::string & who , unsigned p ) {
  return( who + " p=" + std::to_string( p ) );
  };
 const auto insert = []( auto & s , Key x ) { s.insert( x ); };
 const auto est = []( const auto & s ) { return( s.estimate() ); };
 const auto fgra = []( const auto & s ) { return( s.estimateFGRA() ); };
 const auto ml = []( const auto & s ) { return( s.estimateML() ); };
 // the distinct items, UltraLogLog at p = 11 and 12, of 2^p bytes: the
 // martingale of estimate(), then the FGRA and the ML estimators
 for( const unsigned p : { 12u , 11u } ) {
  const auto make = [ p ]() { return( ADS::UltraLogLog< Key >( p ) ); };
  sketch( "distinct" , label( "ADS::UltraLogLog" , p ) , K , none , r , make ,
	  insert ,
	  [ & ]( const auto & s , Key ) { return( est( s ) ); } );
  sketch( "distinct" , label( "ADS::UltraLogLog FGRA" , p ) , K , none , r ,
	  make ,
	  insert , [ & ]( const auto & s , Key ) { return( fgra( s ) ); } );
  sketch( "distinct" , label( "ADS::UltraLogLog ML" , p ) , K , none , r ,
	  make ,
	  insert , [ & ]( const auto & s , Key ) { return( ml( s ) ); } );
  }
 // the plain HyperLogLog at p = 12 and 13, of 2^p bytes
 for( const unsigned p : { 12u , 13u } )
  sketch(
    "distinct" , label( "PlainHyperLogLog" , p ) , K , none , r ,
    [ p ]() { return( PlainHyperLogLog( p ) ); } , insert ,
    [ & ]( const auto & s , Key ) { return( est( s ) ); } );
 for( const unsigned p : { 11u , 12u , 13u } ) {
  const std::size_t m = std::size_t( 1 ) << p;
  const auto make = [ p ]() { return( ADS::UltraLogLog< Key >( p ) ); };
  distinctError( label( "ADS::UltraLogLog" , p ) , n , seed , p , m , make ,
		 insert ,
		 est );
  distinctError( label( "ADS::UltraLogLog FGRA" , p ) , n , seed , p , m ,
		 make ,
		 insert , fgra );
  distinctError( label( "ADS::UltraLogLog ML" , p ) , n , seed , p , m , make ,
		 insert , ml );
  if( ! listing() && ! skip( label( "ADS::UltraLogLog" , p ) ) )
   std::cerr << "sketches\t" << n << "\tErtl (hash4j)\tp " << p << "\tm " << m
	     << "\tbytes " << m << "\trms relative error "
	     << std::sqrt( 0.4332 / double( m ) ) << " martingale , "
	     << std::sqrt( 0.6119 / double( m ) ) << " FGRA , "
	     << std::sqrt( 0.5789 / double( m ) ) << " ML\n";
  distinctError(
    label( "PlainHyperLogLog" , p ) , n , seed , p , m ,
    [ p ]() { return( PlainHyperLogLog( p ) ); } , insert , est );
  }
 {  // the merges of the sketches of the two halves
  const std::vector< Key > A( K.begin() , K.begin() + long( n / 2 ) ) ,
    B( K.begin() + long( n / 2 ) , K.end() );
  const auto merge = [ & ]( const std::string & who , auto make ) {
   if( skip( who ) )
    return;
   auto a = make() , b = make();
   for( Key x : A )
    a.insert( x );
   for( Key x : B )
    b.insert( x );
   print( "sketches" , "distinct merge" , n , who ,
	  median( [ & ]() { return( a ); } ,
		  [ & ]( auto & c ) {
		   c.merge( b );
		   sink = sink + std::uint64_t( c.estimate() );
		   } ,
		  r , 1 ) );
   };
  merge( label( "ADS::UltraLogLog" , 12 ) ,
	 []() { return( ADS::UltraLogLog< Key >( 12 ) ); } );
  merge( label( "PlainHyperLogLog" , 12 ) ,
	 []() { return( PlainHyperLogLog( 12 ) ); } );
#ifdef ADS_HAS_DATASKETCHES
  const char * names[] = { "datasketches::hll_sketch HLL_8" ,
			   "datasketches::hll_sketch HLL_6" ,
			   "datasketches::hll_sketch HLL_4" };
  const datasketches::target_hll_type types[] = { datasketches::HLL_8 ,
						  datasketches::HLL_6 ,
						  datasketches::HLL_4 };
  const auto update = []( auto & s , Key x ) { s.update( x ); };
  const auto get = []( const auto & s ) { return( s.get_estimate() ); };
  for( int t = 0 ; t < 3 ; ++t ) {
   const auto type = types[ t ];
   for( const unsigned p : { 11u , 12u , 13u } ) {
    const auto make = [ p , type ]() {
     return( datasketches::hll_sketch( std::uint8_t( p ) , type ) );
     };
    if( p > 11 )
     sketch( "distinct" , label( names[ t ] , p ) , K , none , r , make ,
	     update ,
	     [ & ]( const auto & s , Key ) { return( get( s ) ); } );
    // the registers of 8, 6 and 4 bits, with no auxiliary table
    distinctError( label( names[ t ] , p ) , n , seed , p ,
		   ( std::size_t( 8 - 2 * t ) << p ) / 8 , make , update ,
		   get );
    }
   }
  if( ! skip( label( names[ 0 ] , 12 ) ) ) {
   datasketches::hll_sketch a( 12 , datasketches::HLL_8 ) ,
     b( 12 , datasketches::HLL_8 );
   for( Key x : A )
    a.update( x );
   for( Key x : B )
    b.update( x );
   print( "sketches" , "distinct merge" , n , label( names[ 0 ] , 12 ) ,
	  median( []() { return( 0 ); } ,
		  [ & ]( int ) {
		   datasketches::hll_union u( 12 );
		   u.update( a );
		   u.update( b );
		   sink =
		     sink +
		     std::uint64_t(
		       u.get_result( datasketches::HLL_8 ).get_estimate() );
		   } ,
		  r , 1 ) );
   }
#endif
  }
 // the frequencies: n items of a Zipf law over n / 10 keys
 std::vector< Key > X( n );
 {
  const std::size_t u = std::max< std::size_t >( 1 , n / 10 );
  std::vector< double > c( u );
  double t = 0;
  for( std::size_t i = 0 ; i < u ; ++i )
   c[ i ] = ( t += 1.0 / double( i + 1 ) );
  std::mt19937_64 g( seed + 7 );
  std::uniform_real_distribution< double > U( 0 , t );
  for( auto & x : X )
   x = K[ std::size_t( std::lower_bound( c.begin() , c.end() , U( g ) ) -
		       c.begin() ) ];
  }
 sketch(
   "frequency" , "ADS::CountMinSketch" , X , K , r ,
   []() { return( ADS::CountMinSketch< Key >( 2719 , 5 ) ); } ,
   []( auto & s , Key x ) { s.insert( x ); } ,
   []( const auto & s , Key q ) { return( s.estimate( q ) ); } );
 sketch(
   "frequency" , "ADS::CountMinSketch conservative" , X , K , r ,
   []() {
    return( ADS::CountMinSketch< Key >( 2719 , 5 ,
					 ADS::CountMinUpdate::conservative ) );
    } ,
   []( auto & s , Key x ) { s.insert( x ); } ,
   []( const auto & s , Key q ) { return( s.estimate( q ) ); } );
 sketch(
   "frequency" , "ADS::CountSketch" , X , K , r ,
   []() { return( ADS::CountSketch< Key >( 2719 , 5 ) ); } ,
   []( auto & s , Key x ) { s.insert( x ); } ,
   []( const auto & s , Key q ) { return( s.estimate( q ) ); } );
#ifdef ADS_HAS_DATASKETCHES
 sketch(
   "frequency" , "datasketches::count_min_sketch" , X , K , r ,
   []() {
    return( datasketches::count_min_sketch< std::uint64_t >( 5 , 2719 ) );
    } ,
   []( auto & s , Key x ) { s.update( x ); } ,
   []( const auto & s , Key q ) { return( s.get_estimate( q ) ); } );
#endif
 // the similarity of two sets of 2 n / 3 keys sharing n / 3, J = 1 / 3
 {
  const std::vector< Key > A( K.begin() , K.begin() + long( 2 * n / 3 ) ) ,
    B( K.begin() + long( n / 3 ) , K.end() );
  const double J = double( 2 * n / 3 - n / 3 ) / double( n );
  const auto similarity = [ & ]( const std::string & who , auto make ,
				 auto ins ,
				 auto jac ) {
   if( skip( who ) )
    return;
   const auto fill = [ & ]( const std::vector< Key > & S ) {
    auto s = make();
    for( Key x : S )
     ins( s , x );
    return( s );
    };
   print( "sketches" , "similarity build" , n , who ,
	  median( []() { return( 0 ); } ,
		  [ & ]( int ) {
		   auto s = fill( K );
		   sink = sink + std::uint64_t( jac( s , s ) );
		   } ,
		  r , n ) );
   const auto a = fill( A ) , b = fill( B );
   print( "sketches" , "similarity query" , n , who ,
	  median( []() { return( 0 ); } ,
		  [ & ]( int ) {
		   const auto * volatile pa = &a;
		   const auto * volatile pb = &b;
		   double z = 0;
		   for( std::size_t i = 0 ; i < estimates ; ++i )
		    z += jac( *pa , *pb );
		   sink = sink + std::uint64_t( 1000 * z );
		   } ,
		  r , estimates ) );
   if( ! listing() )
    std::cerr << "sketches\t" << n << '\t' << who << "\tJaccard "
	      << jac( a , b ) << " of " << J << '\n';
   };
  similarity(
    "ADS::MinHashSketch" ,
    []() { return( ADS::MinHashSketch< Key >( 256 ) ); } ,
    []( auto & s , Key x ) { s.insert( x ); } ,
    []( const auto & a , const auto & b ) { return( a.jaccard( b ) ); } );
#ifdef ADS_HAS_DATASKETCHES
  similarity(
    "datasketches::theta_sketch" ,
    []() {
     return(
       datasketches::update_theta_sketch::builder().set_lg_k( 8 ).build() );
     } ,
    []( auto & s , Key x ) { s.update( x ); } ,
    []( const auto & a , const auto & b ) {
     return( datasketches::theta_jaccard_similarity::jaccard( a , b )[ 1 ] );
     } );
#endif
  }
 }

/*--------------------------------------------------------------------------*/
/*---------------------------- PERFECT HASHING -----------------------------*/
/*--------------------------------------------------------------------------*/

/// the build of the function by build( K ) and the n queries of H by
/// at( f , k ); the bits per key by bits( f ), to the standard error
template< class B , class F , class Z >
void perfect( const std::string & who , const std::vector< Key > & K ,
	      const std::vector< Key > & H , int r , B && build , F && at ,
	      Z && bits )
{
 if( skip( who ) )
  return;
 const std::size_t n = K.size();
 print( "perfect hashing" , "build" , n , who ,
	median( []() { return( 0 ); } ,
		[ & ]( int ) {
		 auto f = build( K );
		 sink = sink + bits( f );
		 } ,
		std::min( r , 5 ) , n ) );
 auto f = build( K );
 std::vector< char > seen( n , 0 );
 bool ok = true;
 for( Key k : K ) {
  const std::size_t i = at( f , k );
  ok = ok && ( i < n ) && ! seen[ i ];
  if( i < n )
   seen[ i ] = 1;
  }
 std::cerr << "perfect hashing\t" << n << '\t' << who << "\tbits/key "
	   << double( bits( f ) ) / double( n )
	   << ( ok ? "\tminimal perfect" : "\tNOT MINIMAL PERFECT" ) << '\n';
 print( "perfect hashing" , "query" , n , who ,
	median( []() { return( 0 ); } ,
		[ & ]( int ) {
		 std::size_t s = 0;
		 for( Key k : H )
		  s += at( f , k );
		 sink = sink + s;
		 } ,
		r , n ) );
 }

/// the n queries of H in one batch by batch( f , H , V ) on the function
/// build( K ), the values in V
template< class B , class F >
void perfectBatch( const std::string & who , const std::vector< Key > & K ,
		   const std::vector< Key > & H , int r , B && build ,
		   F && batch )
{
 if( skip( who ) )
  return;
 const std::size_t n = K.size();
 auto f = build( K );
 std::vector< std::size_t > V( H.size() );
 print( "perfect hashing" , "batch query" , n , who ,
	median( []() { return( 0 ); } ,
		[ & ]( int ) {
		 batch( f , H , V );
		 sink = sink + V[ n / 2 ];
		 } ,
		r , n ) );
 }

void perfectHashing( const std::vector< Key > & K ,
		     const std::vector< Key > & H , int r )
{
 // the loop of the queries one by one, the batch of the functions that
 // have none
 auto loop = []( const auto & f , const std::vector< Key > & Q ,
		 std::vector< std::size_t > & V ) {
  for( std::size_t i = 0 ; i < Q.size() ; ++i )
   V[ i ] = f( Q[ i ] );
  };
 for( const char * who : { "ADS::OrderedMinimalPerfectHash r=3" ,
			   "ADS::OrderedMinimalPerfectHash r=3 A/A" } )
  perfect(
    who , K , H , r ,
    []( const auto & S ) {
     return( ADS::OrderedMinimalPerfectHash< Key >( S , 3 ) );
     } ,
    []( const auto & f , Key k ) { return( f( k ) ); } ,
    []( const auto & f ) { return( 32 * f.vertices() ); } );
 perfect(
   "ADS::MinimalPerfectHash" , K , H , r ,
   []( const auto & S ) {
    return( ADS::MinimalPerfectHash< Key >( S , 5 , 0.99 ) );
    } ,
   []( const auto & f , Key k ) { return( f( k ) ); } ,
   []( const auto & f ) { return( f.bits() ); } );
 perfect(
   "ADS::RecSplit l=8 b=100" , K , H , r ,
   []( const auto & S ) { return( ADS::RecSplit< Key , 8 >( S , 100 ) ); } ,
   []( const auto & f , Key k ) { return( f( k ) ); } ,
   []( const auto & f ) { return( f.bits() ); } );
 perfect(
   "ADS::FingerprintPerfectHash g=2" , K , H , r ,
   []( const auto & S ) {
    return( ADS::FingerprintPerfectHash< Key >( S , 2.0 ) );
    } ,
   []( const auto & f , Key k ) { return( f( k ) ); } ,
   []( const auto & f ) { return( f.bits() ); } );
 // PtrHash in its fast (linear, lambda 3) and default (cubic, lambda 3.5,
 // Elias-Fano) configurations, and its queries in a stream
 using FastPtr = ADS::PtrHash< Key >;
 using CompactPtr = ADS::PtrHash< Key , ADS::PtrHashBucket::Cubic ,
				  ADS::PtrHashRemap::EliasFano >;
 perfect(
   "ADS::PtrHash l=3" , K , H , r ,
   []( const auto & S ) { return( FastPtr( S , 3 , 0.99 ) ); } ,
   []( const auto & f , Key k ) { return( f( k ) ); } ,
   []( const auto & f ) { return( f.bits() ); } );
 perfect(
   "ADS::PtrHash cubic l=3.5" , K , H , r ,
   []( const auto & S ) { return( CompactPtr( S , 3.5 , 0.99 ) ); } ,
   []( const auto & f , Key k ) { return( f( k ) ); } ,
   []( const auto & f ) { return( f.bits() ); } );
 perfectBatch(
   "ADS::PtrHash l=3" , K , H , r ,
   []( const auto & S ) { return( FastPtr( S , 3 , 0.99 ) ); } ,
   []( const auto & f , const std::vector< Key > & Q ,
       std::vector< std::size_t > & V ) { f.stream( Q , V ); } );
 perfectBatch(
   "ADS::PtrHash cubic l=3.5" , K , H , r ,
   []( const auto & S ) { return( CompactPtr( S , 3.5 , 0.99 ) ); } ,
   []( const auto & f , const std::vector< Key > & Q ,
       std::vector< std::size_t > & V ) { f.stream( Q , V ); } );
 // Consensus-RecSplit at two points of the front of its authors
 perfect(
   "ADS::ConsensusRecSplit k=512 e=0.03" , K , H , r ,
   []( const auto & S ) {
    return( ADS::ConsensusRecSplit< Key , 512 >( S , 0.03 ) );
    } ,
   []( const auto & f , Key k ) { return( f( k ) ); } ,
   []( const auto & f ) { return( f.bits() ); } );
 perfect(
   "ADS::ConsensusRecSplit k=4096 e=0.01" , K , H , r ,
   []( const auto & S ) {
    return( ADS::ConsensusRecSplit< Key , 4096 >( S , 0.01 ) );
    } ,
   []( const auto & f , Key k ) { return( f( k ) ); } ,
   []( const auto & f ) { return( f.bits() ); } );
 perfectBatch(
   "ADS::RecSplit l=8 b=100" , K , H , r ,
   []( const auto & S ) { return( ADS::RecSplit< Key , 8 >( S , 100 ) ); } ,
   loop );
#ifdef ADS_HAS_PTHASH
 {
  using C = pthash::build_configuration;
  auto config = []( double lambda , double alpha , std::size_t part ) {
   C c;
   c.lambda = lambda;
   c.alpha = alpha;
   c.minimal = true;
   c.verbose = false;
   c.seed = 1;
   c.num_threads = 1;
   if( part ) {
    c.avg_partition_size = part;
    c.dense_partitioning = true;
    }
   return( c );
   };
  using PT = pthash::single_phf< pthash::xxhash_64 , pthash::skew_bucketer ,
				 pthash::compact , true >;
  perfect(
    "PTHash C" , K , H , r ,
    [ & ]( const auto & S ) {
     auto f = std::make_unique< PT >();
     f->build_in_internal_memory( S.begin() , S.size() ,
				  config( 5 , 0.99 , 0 ) );
     return( f );
     } ,
    []( const auto & f , Key k ) { return( ( *f )( k ) ); } ,
    []( const auto & f ) { return( f->num_bits() ); } );
  using PH =
    pthash::dense_partitioned_phf< pthash::xxhash_128 , pthash::opt_bucketer ,
				   pthash::R_int , true >;
  perfect(
    "PHOBIC R-int" , K , H , r ,
    [ & ]( const auto & S ) {
     auto f = std::make_unique< PH >();
     f->build_in_internal_memory( S.begin() , S.size() ,
				  config( 7 , 1 , 3000 ) );
     return( f );
     } ,
    []( const auto & f , Key k ) { return( ( *f )( k ) ); } ,
    []( const auto & f ) { return( f->num_bits() ); } );
  perfectBatch(
    "PTHash C" , K , H , r ,
    [ & ]( const auto & S ) {
     auto f = std::make_unique< PT >();
     f->build_in_internal_memory( S.begin() , S.size() ,
				  config( 5 , 0.99 , 0 ) );
     return( f );
     } ,
    [ & ]( const auto & f , const std::vector< Key > & Q ,
	   std::vector< std::size_t > & V ) { loop( *f , Q , V ); } );
  perfectBatch(
    "PHOBIC R-int" , K , H , r ,
    [ & ]( const auto & S ) {
     auto f = std::make_unique< PH >();
     f->build_in_internal_memory( S.begin() , S.size() ,
				  config( 7 , 1 , 3000 ) );
     return( f );
     } ,
    [ & ]( const auto & f , const std::vector< Key > & Q ,
	   std::vector< std::size_t > & V ) { loop( *f , Q , V ); } );
  }
#endif
#ifdef ADS_HAS_CONSENSUS
 {
  // the code of the authors, which prints the time of each level on the
  // standard output (lines that bench/run.sh leaves out); its keys of 64
  // bits are taken as hashes, whose top bits pick the bucket and the
  // threshold of the bumping, so that it gets the keys finished by
  // splitmix64() (a bijection) in the build and in the queries, as RecSplit
  // of sux below, in place of keys whose top bit is always 0
  using C512 = consensus::ConsensusRecSplit< 512 , 0.03 >;
  using C4096 = consensus::ConsensusRecSplit< 4096 , 0.01 >;
  const auto hashed = []( const std::vector< Key > & S ) {
   std::vector< std::uint64_t > h;
   h.reserve( S.size() );
   for( Key k : S )
    h.push_back( ADS::splitmix64( std::uint64_t( k ) ) );
   return( h );
   };
  const auto at = []( const auto & f , Key k ) {
   return( ( *f )( ADS::splitmix64( std::uint64_t( k ) ) ) );
   };
  perfect(
    "ConsensusRecSplit k=512 e=0.03" , K , H , r ,
    [ & ]( const auto & S ) {
     const auto h = hashed( S );
     return(
       std::make_unique< C512 >( std::span< const std::uint64_t >( h ) ) );
     } ,
    at , []( const auto & f ) { return( f->getBits() ); } );
  perfect(
    "ConsensusRecSplit k=4096 e=0.01" , K , H , r ,
    [ & ]( const auto & S ) {
     const auto h = hashed( S );
     return(
       std::make_unique< C4096 >( std::span< const std::uint64_t >( h ) ) );
     } ,
    at , []( const auto & f ) { return( f->getBits() ); } );
  }
#endif
#ifdef ADS_HAS_BBHASH
 {
  using BB = boomphf::mphf< Key , boomphf::SingleHashFunctor< Key > >;
  perfect(
    "BBHash g=2" , K , H , r ,
    []( const auto & S ) {
     return( std::make_unique< BB >( S.size() , S , 1 , 2.0 , false ,
				     false ) );
     } ,
    []( const auto & f , Key k ) { return( std::size_t( f->lookup( k ) ) ); } ,
    []( const auto & f ) { return( f->totalBitSize() ); } );
  }
#endif
#ifdef ADS_HAS_RECSPLIT
 {
  using RS = sux::function::RecSplit< 8 >;
  perfect(
    "RecSplit l=8 b=100" , K , H , r ,
    []( const auto & S ) {
     std::vector< sux::function::hash128_t > h;
     for( Key k : S )
      h.push_back( sux::function::hash128_t(
	ADS::splitmix64( k ) ,
	ADS::splitmix64( k ^ 0x9E3779B97F4A7C15ULL ) ) );
     return( std::make_unique< RS >( std::span( h ) , 100 ) );
     } ,
    []( const auto & f , Key k ) {
     return( ( *f )( sux::function::hash128_t(
       ADS::splitmix64( k ) ,
       ADS::splitmix64( k ^ 0x9E3779B97F4A7C15ULL ) ) ) );
     } ,
    []( const auto & f ) { return( f->bitCount() ); } );
  }
#endif
 }


/*--------------------------------------------------------------------------*/
/*---------------------------- CONCURRENT MAPS -----------------------------*/
/*--------------------------------------------------------------------------*/

/// the median of r runs of p threads on the map that prepare() gives, the
/// thread t doing job( m , t , p ) and returning a sum, timed from the
/// start given to all of them, after they are made, to the end of the
/// last one, in nanoseconds per one of the ops operations of a run
template< class P , class J >
double threaded( P && prepare , J && job , int r , int p , std::size_t ops )
{
 using Clock = std::chrono::steady_clock;
 std::vector< double > T;
 for( int i = 0 ; i < r ; ++i ) {
  auto m = prepare();
  std::atomic< int > ready{ 0 };
  std::atomic< bool > go{ false };
  const auto np = static_cast< std::size_t >( p );
  std::vector< Clock::time_point > end( np );
  std::vector< Key > sum( np );
  std::vector< std::thread > W;
  for( int t = 0 ; t < p ; ++t )
   W.emplace_back( [ & , t ] {
    ready.fetch_add( 1 );
    while( ! go.load( std::memory_order_acquire ) )
     std::this_thread::yield();
    sum[ std::size_t( t ) ] = job( *m , t , p );
    end[ std::size_t( t ) ] = Clock::now();
    } );
  while( ready.load() < p )
   std::this_thread::yield();
  const auto a = Clock::now();
  go.store( true , std::memory_order_release );
  for( auto & w : W )
   w.join();
  const auto b = *std::max_element( end.begin() , end.end() );
  for( Key s : sum )
   sink = sink + s;
  T.push_back( std::chrono::duration< double , std::nano >( b - a ).count() /
	       double( std::max< std::size_t >( ops , 1 ) ) );
  }
 std::nth_element( T.begin() , T.begin() + T.size() / 2 , T.end() );
 return( T[ T.size() / 2 ] );
 }

/// the share [ lo , hi ) of the thread t of p of n items
inline std::pair< std::size_t , std::size_t > share( std::size_t n , int t ,
						    int p )
{
 return( std::pair< std::size_t , std::size_t >(
   n * std::size_t( t ) / std::size_t( p ) ,
   n * std::size_t( t + 1 ) / std::size_t( p ) ) );
 }

/// the five cases on p threads on the map that make() builds (in a
/// pointer), on the keys K, H (K in random order) and Q (absent), by
/// ins( m , k , v ), find( m , k ) (the value, or 0) and erase( m , k ):
/// the n insertions into an empty map, n lookups of present and of absent
/// keys, n operations of which 1 in 10 inserts a new key and the others
/// look up present ones, and the n removals; each thread does its share
template< class M , class I , class F , class E >
void concurrent( const std::string & who , const std::vector< Key > & K ,
		 const std::vector< Key > & H , const std::vector< Key > & Q ,
		 int r , int p , M && make , I && ins , F && find ,
		 E && erase )
{
 if( skip( who ) )
  return;
 const std::size_t n = K.size();
 const std::string tp = " p=" + std::to_string( p );
 auto full = [ & ]( void ) {
  auto m = make();
  for( std::size_t i = 0 ; i < n ; ++i )
   ins( *m , K[ i ] , i + 1 );
  return( m );
  };
 auto finds = [ & ]( const std::vector< Key > & S ) {
  return( [ & , P = &S ]( auto & m , int t , int q ) {
   const auto [ lo , hi ] = share( n , t , q );
   Key s = 0;
   for( std::size_t i = lo ; i < hi ; ++i )
    s += find( m , ( *P )[ i ] );
   return( s );
   } );
  };
 print( "concurrent maps" , "insert" + tp , n , who ,
	threaded(
	  make ,
	  [ & ]( auto & m , int t , int q ) {
	   const auto [ lo , hi ] = share( n , t , q );
	   for( std::size_t i = lo ; i < hi ; ++i )
	    ins( m , K[ i ] , i + 1 );
	   return( Key( 0 ) );
	   } ,
	  r , p , n ) );
 {
  auto m = full();
  auto once = [ & ]( void ) { return( m.get() ); };
  print( "concurrent maps" , "lookup hit" + tp , n , who ,
	 threaded( once , finds( H ) , r , p , n ) );
  print( "concurrent maps" , "lookup miss" + tp , n , who ,
	 threaded( once , finds( Q ) , r , p , n ) );
  }
 print( "concurrent maps" , "90% find 10% insert" + tp , n , who ,
	threaded(
	  full ,
	  [ & ]( auto & m , int t , int q ) {
	   const auto [ lo , hi ] = share( n , t , q );
	   Key s = 0;
	   for( std::size_t i = lo ; i < hi ; ++i )
	    if( i % 10 == 0 )
	     ins( m , Q[ i ] , i + 1 );
	    else
	     s += find( m , H[ i ] );
	   return( s );
	   } ,
	  r , p , n ) );
 print( "concurrent maps" , "erase" + tp , n , who ,
	threaded(
	  full ,
	  [ & ]( auto & m , int t , int q ) {
	   const auto [ lo , hi ] = share( n , t , q );
	   for( std::size_t i = lo ; i < hi ; ++i )
	    erase( m , H[ i ] );
	   return( Key( 0 ) );
	   } ,
	  r , p , n ) );
 }

/// std::unordered_map under a lock shared by the readers
struct LockedMap
{
 std::unordered_map< Key , Key > m;
 mutable std::shared_mutex x;
 };

/// the battery of the concurrent maps on p threads, each map with the
/// default hash of its library
void concurrentMaps( const std::vector< Key > & K ,
		     const std::vector< Key > & H ,
		     const std::vector< Key > & Q , int r , int p )
{
 using CCT = ADS::ConcurrentCuckooTable< Key , Key >;
 for( const char * who :
      { "ADS::ConcurrentCuckooTable" , "ADS::ConcurrentCuckooTable A/A" } )
  concurrent(
    who , K , H , Q , r , p , []() { return( std::make_unique< CCT >() ); } ,
    []( CCT & m , Key k , Key v ) { m.insert( k , v ); } ,
    []( CCT & m , Key k ) {
     const auto o = m.find( k );
     return( o ? *o : Key( 0 ) );
     } ,
    []( CCT & m , Key k ) { m.erase( k ); } );
#ifdef ADS_HAS_LIBCUCKOO
 using LC = libcuckoo::cuckoohash_map< Key , Key >;
 concurrent(
   "libcuckoo::cuckoohash_map" , K , H , Q , r , p ,
   []() { return( std::make_unique< LC >() ); } ,
   []( LC & m , Key k , Key v ) { m.insert( k , v ); } ,
   []( LC & m , Key k ) {
    Key v = 0;
    m.find( k , v );
    return( v );
    } ,
   []( LC & m , Key k ) { m.erase( k ); } );
#endif
#ifdef ADS_HAS_BOOST_CONCURRENT
 using BC = boost::concurrent_flat_map< Key , Key >;
 concurrent(
   "boost::concurrent_flat_map" , K , H , Q , r , p ,
   []() { return( std::make_unique< BC >() ); } ,
   []( BC & m , Key k , Key v ) { m.emplace( k , v ); } ,
   []( BC & m , Key k ) {
    Key v = 0;
    m.cvisit( k , [ & ]( const auto & x ) { v = x.second; } );
    return( v );
    } ,
   []( BC & m , Key k ) { m.erase( k ); } );
#endif
 concurrent(
   "std::unordered_map std::shared_mutex" , K , H , Q , r , p ,
   []() { return( std::make_unique< LockedMap >() ); } ,
   []( LockedMap & m , Key k , Key v ) {
    std::unique_lock l( m.x );
    m.m.emplace( k , v );
    } ,
   []( LockedMap & m , Key k ) {
    std::shared_lock l( m.x );
    const auto it = m.m.find( k );
    return( it == m.m.end() ? Key( 0 ) : it->second );
    } ,
   []( LockedMap & m , Key k ) {
    std::unique_lock l( m.x );
    m.m.erase( k );
    } );
 }

/// the numbers of threads of the concurrent maps, from the environment
/// variable THREADS, e.g., THREADS=1,2 (the default)
std::vector< int > threadCounts( void )
{
 const char * e = std::getenv( "THREADS" );
 std::vector< int > P;
 for( const char * s = e ? e : "1,2" ; *s ; ) {
  char * end = nullptr;
  const long p = std::strtol( s , &end , 10 );
  if( end == s )
   break;
  if( p > 0 )
   P.push_back( int( p ) );
  s = ( *end == ',' ) ? end + 1 : end;
  }
 return( P );
 }

/// true if the part is to run
bool part( const char * name )
{
 const char * p = std::getenv( "PARTS" );
 return( ( p == nullptr ) || std::strstr( p , name ) );
 }

}  // end( namespace )

int main( int argc , char ** argv )
{
 const Options o( argc , argv , { 100000 , 1000000 } );
 for( std::size_t n : o.sizes ) {
  const int r = o.runs;
  const auto all = keys( 2 * n , o.seed );
  const std::vector< Key > K( all.begin() , all.begin() + long( n ) ) ,
    Q( all.begin() + long( n ) , all.end() );
  std::vector< Key > H = K;  // the hits in random order
  std::shuffle( H.begin() , H.end() , std::mt19937_64( o.seed + 1 ) );
  if( part( "hash" ) )
   hashFunctions( n , K , r , o.seed );
  if( part( "maps" ) )
   hashMaps( "u64" , K , H , Q , r );
  if( part( "maps" ) ) {
   const auto W = words( 2 * n , o.seed );
   const std::vector< std::string > S( W.begin() , W.begin() + long( n ) ) ,
     T( W.begin() + long( n ) , W.end() );
   std::vector< std::string > G = S;
   std::shuffle( G.begin() , G.end() , std::mt19937_64( o.seed + 1 ) );
   hashMaps( "str" , S , G , T , r );
   }
  if( part( "filters" ) )
   allFilters( K , H , Q , r );
  if( part( "ranges" ) )
   rangeFilters( K , r , o.seed );
  if( part( "sketches" ) )
   sketches( K , r , o.seed );
  if( part( "perfect" ) )
   perfectHashing( K , H , r );
  if( part( "concurrent" ) )
   for( int p : threadCounts() )
    concurrentMaps( K , H , Q , r , p );
  }
 return( 0 );
 }

/*--------------------------------------------------------------------------*/
/*------------------------- End File hashing.cpp ---------------------------*/
/*--------------------------------------------------------------------------*/
