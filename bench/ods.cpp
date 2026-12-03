/*--------------------------------------------------------------------------*/
/*----------------------------- File ods.cpp -------------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * The benchmark of the structures of Open Data Structures that are not
 * sorted sets (those are in ssets.cpp): the lists, the hash tables, the
 * heaps, the sorts and the graphs of ADS against the standard library and,
 * with ODS=<dir> (the directory cpp/ of the sources of the book, patched by
 * bench/ods.patch), against the code of Morin, each class of his next to
 * the class of ADS that realizes the same interface:
 *
 * - the lists (part lists), on n integers: ArrayStack and FastArrayStack
 *   against ArraySequence, ArrayQueue and ArrayDeque against RingDeque,
 *   DualArrayDeque, RootishArrayStack, SEList (blocks of b + 1 = 64 places
 *   in both) and SkiplistList against DualArrayDeque, RootishArrayStack,
 *   SEList and SkipListSequence, SLList against SinglyList and DLList
 *   against List, with std::deque (run twice, the second time as A/A) and
 *   std::vector; the cases are n additions at the back and at the front
 *   of an empty list, n removals from the back and from the front of a
 *   list of n, gets and sets at random ranks, and additions and removals
 *   at random ranks, each case run only by the lists whose interface has
 *   it in o( n ) amortized time (the stacks have no case at the front, the
 *   queues ArrayQueue and SLList only the cases at the ends); a get or a
 *   set at a random rank is one of n operations, or of min( n , 1024 )
 *   where it takes linear time (DLList, List and the two SELists), and an
 *   addition or a removal at a random rank one of min( n , 1024 );
 * - the hash tables (part hash), on n distinct random keys of 31 bits:
 *   ChainedHashTable, whose lists are arrays, against the ChainedHashTable
 *   of ADS, whose lists are linked, both with the multiplicative hashing
 *   and the loads 1 and 1/3, LinearHashTable against OpenHashTable, both
 *   with linear probing and tabulation hashing, and the FlatHashTable of
 *   ADS as the table that ADS uses where the speed counts, with
 *   std::unordered_set (and A/A); the cases are n insertions into an empty
 *   table, n searches of present keys and n of absent ones, and n removals
 *   in random order;
 * - the heaps (part heaps), on n random keys of 31 bits: BinaryHeap
 *   against DaryHeap with 2 and 4 children per node, MeldableHeap against
 *   MeldableHeap, with std::priority_queue (and A/A); the cases are n
 *   insertions into an empty heap, n removals of the minimum from a heap of
 *   n, and n operations of the hold model (a removal of the minimum and the
 *   insertion of it plus a random increment below 2^20) on a heap of n;
 * - the sorts (part sort), on n integers, random of 31 bits and random
 *   below n: the mergeSort, quickSort, heapSort, countingSort (on the keys
 *   below n alone) and radixSort of Algorithms.h against mergeSort,
 *   quickSort, heapsort, countingSort and radixSort of ADS, with
 *   quickSortTuned, the engineered quicksort of ADS, and std::sort (and
 *   A/A);
 * - the graphs (part graphs), directed, on n nodes and 8 n distinct random
 *   edges: AdjacencyMatrix against MatrixGraph and AdjacencyLists against
 *   ListGraph (with A/A), with the bfs() and the recursive dfs() of
 *   Algorithms.h against the bfs() and the dfs() of ADS; the cases are the
 *   insertion of the edges into a graph with no edge (per edge), 8 n
 *   queries of an edge, half of them present (per query), and a visit in
 *   breadth and one in depth from the node 0 (per node and edge).
 *
 * The code of Morin is patched by bench/ods.patch, in the step that
 * fetches it, where it has a defect that a run meets, the same ones of
 * ssets.cpp included: the bound q that the constructor of ScapegoatTree
 * leaves uninitialized, and its rebuild of the empty tree after the
 * removal of the last key, which reads the parent of the null root; the
 * nodes of SkiplistSSet, made by malloc, freed by
 * delete; BinaryTrie::remove(), which reads the links of the leaf after it
 * frees it and sets the jump pointers above the cut to the wrong
 * neighbor, and XFastTrie::remove(), which does the same and removes
 * from the tables of the prefixes the prefix w - i in place of those of
 * the nodes it deletes, so that a later search follows a freed node; the
 * value that BinaryTrie and XFastTrie return for a key with no successor,
 * uninitialized; BlockStore::placeBlock(), which takes a free index one
 * past its stack and does not store the block there; the B-tree, which
 * leaves its count of keys uninitialized (a root with no key may then not
 * give way to its child) and the keys of a new node too, where its size()
 * takes the first null key as the end of the node, and which merges a node
 * with a sibling of B keys where the text of the book borrows from it, and is
 * patched to borrow, as the BlockBTree of ADS does; the marks of bfs()
 * and dfs(), uninitialized; array::copyOfRange(),
 * which copies the first j - i items in place of those from i, so that
 * mergeSort() sorts two copies of the first half; Algorithms.h, which
 * uses ArrayStack and BinaryHeap without including them; the directive
 * using namespace std at the global scope of LinearHashTable.h; and the
 * call of size() in SEList::BDeque, a member of its base that a compiler
 * of C++20 does not find without this->. SkiplistSSet and SkiplistList
 * share one more defect: once a removal has emptied the list, its height h
 * is -1, and the clear() of the destructor zeroes h links of the sentinel,
 * a memset() of a negative size, where h + 1 links are in use.
 * The leaks of the code (the blocks of RootishArrayStack, the nodes of
 * the B-tree and of the meldable heap, the treaps of the y-fast trie) are
 * left as they are, since they change no answer and no time of a cell.
 *
 * Where the code of Morin is expected to win, tie or lose, from its source
 * (the reasons are those of the headers of ADS, and the campaign checks
 * them): the arrays of ADS move their items by memmove() and grow by moving
 * them, where his copy them one by one through an array whose operator[]
 * asserts its index (ArrayStack, ArrayDeque), so that ADS should win on
 * the shifts and the growths and tie on a get, apart from RingDeque, which
 * reduces a rank by a mask where ArrayDeque divides by % (a win at every
 * access) and does not shrink, and FastArrayStack, whose shifts are
 * std::copy() as those of ArraySequence (a tie but for the growth); the
 * linked lists of ADS take their cells from a pool (SinglyList, List) or
 * hold raw places (SEList), where his call new and delete for each cell and
 * build every place of a block, so that ADS should win at the ends and tie
 * at a random rank, where the walk dominates; the skip list of ADS keeps a
 * link and its width in one line where his node is three blocks (a win on
 * every walk); the meldable heap of ADS merges by a loop with one random
 * word per 64 coins where his recurses with one rand() per coin, and the
 * d-ary heap moves a hole where his BinaryHeap swaps, so that ADS should
 * win on both; the sorts of ADS run on a vector with no allocation per
 * level, where his mergeSort() allocates two arrays at every call and his
 * radixSort() an array per pass, so that ADS should win on mergeSort and
 * radixSort and tie on quickSort, heapsort and countingSort; his visits
 * copy the neighbors of each node into a new ArrayStack, so that ADS should
 * win on both visits and tie on the queries of an edge. ADS is expected to
 * lose where its structure does more than the book asks, by design: the
 * OpenHashTable of ADS chooses its probing at run time and keeps a key, a
 * value and a state in each place, where his LinearHashTable keeps the key
 * alone in an array of int, so that his should win on the searches; the
 * ChainedHashTable of ADS links a cell of a pair per key, where his
 * appends the key to an array per list, so that the two should tie on the
 * searches, his paying an allocation per list at each resize and ADS one
 * per key. FlatHashTable is the table that ADS uses for speed, and it
 * should win over both. The tabulation hashing of ADS, of 8 bytes, skips
 * the 4 high bytes of a key below 2^32 [see `RandomHashing.h`], so that it
 * reads the same 4 tables as the hashing of 4 bytes of Morin.
 *
 * Each cell is the median of r runs, in nanoseconds per operation, with
 * the contracts off; after each run the contents left are compared, out of
 * the clock, with those that the same operations leave in a std::vector
 * (the items and their order for the lists, the size for the tables, the
 * order of the removals for the heaps, the sorted keys for the sorts, the
 * nodes reached by the visits of ADS), and a cell whose contents differ in
 * any run prints -1. A structure that has no operation for a case is left
 * out of it.
 *
 *   ods [ lists | hash | heaps | sort | graphs ] [ -r runs ] [ -s seed ]
 *       n1 n2 ...
 *
 * where the part may stand anywhere, with all of them when none is given,
 * each at its sizes by default (10^4 and 10^5 for the lists, 10^3 and
 * 10^4 for the graphs, 10^5 and 10^6 for the others).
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

#include "ADS/dictionary/ChainedHashTable.h"
#include "ADS/dictionary/FlatHashTable.h"
#include "ADS/dictionary/OpenHashTable.h"
#include "ADS/dictionary/RandomHashing.h"
#include "ADS/dictionary/UniversalHashing.h"
#include "ADS/graph/ListGraph.h"
#include "ADS/graph/MatrixGraph.h"
#include "ADS/graph/Visit.h"
#include "ADS/priority/DaryHeap.h"
#include "ADS/priority/MeldableHeap.h"
#include "ADS/queue/RingDeque.h"
#include "ADS/sequence/ArraySequence.h"
#include "ADS/sequence/DualArrayDeque.h"
#include "ADS/sequence/List.h"
#include "ADS/sequence/RootishArrayStack.h"
#include "ADS/sequence/SEList.h"
#include "ADS/sequence/SinglyList.h"
#include "ADS/sequence/SkipListSequence.h"
#include "ADS/sort/CountingSort.h"
#include "ADS/sort/Heapsort.h"
#include "ADS/sort/MergeSort.h"
#include "ADS/sort/QuickSort.h"
#include "ADS/sort/RadixSort.h"

#if defined( ADS_HAS_ODS )
 // utils.h first, since LinearHashTable.h calls the hashCode() it declares
 #include "utils.h"
 #include "AdjacencyLists.h"
 #include "AdjacencyMatrix.h"
 #include "Algorithms.h"
 #include "ArrayDeque.h"
 #include "ArrayQueue.h"
 #include "ArrayStack.h"
 #include "BinaryHeap.h"
 #include "ChainedHashTable.h"
 #include "DLList.h"
 #include "DualArrayDeque.h"
 #include "FastArrayStack.h"
 #include "LinearHashTable.h"
 #include "MeldableHeap.h"
 #include "RootishArrayStack.h"
 #include "SEList.h"
 #include "SLList.h"
 #include "SkiplistList.h"
 // the few definitions of the code of the book that are not in a header,
 // in this unit alone: hashCode(), the tables of the tabulation hashing
 // and the constructors and destructors of the two graphs
 #include "AdjacencyLists.cpp"
 #include "AdjacencyMatrix.cpp"
 #include "LinearHashTable.cpp"
 #include "utils.cpp"
#endif

#include <algorithm>
#include <climits>
#include <cstdint>
#include <deque>
#include <memory>
#include <queue>
#include <random>
#include <set>
#include <string>
#include <unordered_set>
#include <vector>

using namespace ADS::bench;

namespace
{

using Key = int;
using Keys = std::vector< Key >;

/// the operations of the cases at random ranks that take linear time
constexpr std::size_t Q = 1024;

/// n distinct random keys of 31 bits, other than 0
Keys distinct( std::size_t n , unsigned seed )
{
 Keys K;
 K.reserve( n );
 std::set< Key > seen;
 for( std::uint64_t x : keys( n , seed ) ) {
  const Key k = Key( x & 0x7FFFFFFF );
  if( ( k > 0 ) && seen.insert( k ).second )
   K.push_back( k );
  }
 std::mt19937 g( seed + 7 );
 while( K.size() < n ) {
  const Key k = Key( g() & 0x7FFFFFFF );
  if( ( k > 0 ) && seen.insert( k ).second )
   K.push_back( k );
  }
 return( K );
 }

/// the contents of the structure d, through its iterators
template< class S >
Keys items( const S & d )
{
 Keys E;
 for( const auto & x : d )
  E.push_back( x );
 return( E );
 }

/*--------------------------------------------------------------------------*/
/*-------------------------------- LISTS -----------------------------------*/
/*--------------------------------------------------------------------------*/

/// the cases of a list: the ones that a list runs are the bits of caps
enum : unsigned {
 ADD_BACK = 1 ,   ///< n additions at the back
 DEL_BACK = 2 ,   ///< n removals from the back
 ADD_FRONT = 4 ,  ///< n additions at the front
 DEL_FRONT = 8 ,  ///< n removals from the front
 GET = 16 ,       ///< gets and sets at random ranks
 FAST_GET = 32 ,  ///< n of them, not min( n , Q )
 MIDDLE = 64 ,    ///< additions and removals at random ranks
 STACK = ADD_BACK | DEL_BACK ,
 DEQUE = STACK | ADD_FRONT | DEL_FRONT ,
 ARRAY = STACK | GET | FAST_GET | MIDDLE ,
 RANKED = DEQUE | GET | FAST_GET | MIDDLE ,
 LINKED = DEQUE | GET | MIDDLE
 };

/// the input of the lists and the contents that each case leaves
struct ListData
{
 Keys K;     ///< the items, in the order of the additions
 Keys F;     ///< the same reversed, after the additions at 0
 Keys none;  ///< the empty list
 std::vector< std::size_t > G;  ///< the ranks of the gets and the sets
 Keys V;                        ///< the items of the sets and of the additions
 std::vector< std::size_t > A , D;  ///< the ranks of the additions and
				   ///< of the removals at random ranks
 Keys SN , SQ;                      ///< after n and after min( n , Q ) sets
 Keys EA , ED;                      ///< after the additions and the removals
 std::uint64_t gN = 0 , gQ = 0;     ///< the sums of the gets
 };

ListData listData( std::size_t n , unsigned seed )
{
 ListData X;
 X.K = distinct( n , seed );
 X.F.assign( X.K.rbegin() , X.K.rend() );
 std::mt19937_64 g( seed + 1 );
 const std::size_t m = std::min( n , Q );
 for( std::size_t k = 0 ; k < n ; ++k ) {
  X.G.push_back( std::size_t( g() % n ) );
  X.V.push_back( Key( g() & 0x7FFFFFFF ) );
  }
 for( std::size_t k = 0 ; k < m ; ++k ) {
  X.A.push_back( std::size_t( g() % ( n + k + 1 ) ) );
  X.D.push_back( std::size_t( g() % ( n - k ) ) );
  }
 X.SN = X.K;
 for( std::size_t k = 0 ; k < n ; ++k ) {
  X.SN[ X.G[ k ] ] = X.V[ k ];
  X.gN += std::uint64_t( X.K[ X.G[ k ] ] );
  if( k < m )
   X.gQ += std::uint64_t( X.K[ X.G[ k ] ] );
  }
 X.SQ = X.K;
 for( std::size_t k = 0 ; k < m ; ++k )
  X.SQ[ X.G[ k ] ] = X.V[ k ];
 X.EA = X.K;
 for( std::size_t k = 0 ; k < m ; ++k )
  X.EA.insert( X.EA.begin() + long( X.A[ k ] ) , X.V[ k ] );
 X.ED = X.K;
 for( std::size_t k = 0 ; k < m ; ++k )
  X.ED.erase( X.ED.begin() + long( X.D[ k ] ) );
 return( X );
 }

/// the cases of the list that make() builds empty and that caps names, by
/// add( d , i , x ), del( d , i ), get( d , i ) and set( d , i , x ) at the
/// rank i, look( d ) giving its items from the first one
template< class M , class A , class E , class G , class S , class L >
void lists( const std::string & who , const ListData & X , int r ,
	    unsigned caps ,
	    M && make , A && add , E && del , G && get , S && set , L && look )
{
 if( skip( who ) )
  return;
 const char * b = "ods lists";
 const std::size_t n = X.K.size();
 const std::size_t m = std::min( n , Q );
 auto built = [ & ]( void ) {
  auto d = make();
  for( std::size_t i = 0 ; i < n ; ++i )
   add( d , i , X.K[ i ] );
  return( d );
  };
 auto holds = [ & ]( const Keys & want ) {
  return( [ &look , P = &want ]( auto & d ) { return( look( d ) == *P ); } );
  };
 if( caps & ADD_BACK )
  print( b , "add back" , n , who ,
	 checked(
	   make ,
	   [ & ]( auto & d ) {
	    for( std::size_t i = 0 ; i < n ; ++i )
	     add( d , i , X.K[ i ] );
	    } ,
	   holds( X.K ) , r , n ) );
 if( caps & DEL_BACK )
  print( b , "remove back" , n , who ,
	 checked(
	   built ,
	   [ & ]( auto & d ) {
	    for( std::size_t i = n ; i-- > 0 ; )
	     del( d , i );
	    } ,
	   holds( X.none ) , r , n ) );
 if( caps & ADD_FRONT )
  print( b , "add front" , n , who ,
	 checked(
	   make ,
	   [ & ]( auto & d ) {
	    for( std::size_t i = 0 ; i < n ; ++i )
	     add( d , 0 , X.K[ i ] );
	    } ,
	   holds( X.F ) , r , n ) );
 if( caps & DEL_FRONT )
  print( b , "remove front" , n , who ,
	 checked(
	   built ,
	   [ & ]( auto & d ) {
	    for( std::size_t i = 0 ; i < n ; ++i )
	     del( d , 0 );
	    } ,
	   holds( X.none ) , r , n ) );
 if( caps & GET ) {
  const std::size_t g = ( caps & FAST_GET ) ? n : m;
  const std::uint64_t want = ( caps & FAST_GET ) ? X.gN : X.gQ;
  auto d = built();
  std::uint64_t got = 0;
  print( b , "get random" , n , who ,
	 checked( []() { return( 0 ); } ,
		  [ & ]( int ) {
		   std::uint64_t t = 0;
		   for( std::size_t k = 0 ; k < g ; ++k )
		    t += std::uint64_t( get( d , X.G[ k ] ) );
		   got = t;
		   sink = sink + t;
		   } ,
		  [ & ]( int ) { return( got == want ); } , r , g ) );
  print( b , "set random" , n , who ,
	 checked(
	   built ,
	   [ & ]( auto & e ) {
	    for( std::size_t k = 0 ; k < g ; ++k )
	     set( e , X.G[ k ] , X.V[ k ] );
	    } ,
	   holds( ( caps & FAST_GET ) ? X.SN : X.SQ ) , r , g ) );
  }
 if( caps & MIDDLE ) {
  print( b , "add random" , n , who ,
	 checked(
	   built ,
	   [ & ]( auto & d ) {
	    for( std::size_t k = 0 ; k < m ; ++k )
	     add( d , X.A[ k ] , X.V[ k ] );
	    } ,
	   holds( X.EA ) , r , m ) );
  print( b , "remove random" , n , who ,
	 checked(
	   built ,
	   [ & ]( auto & d ) {
	    for( std::size_t k = 0 ; k < m ; ++k )
	     del( d , X.D[ k ] );
	    } ,
	   holds( X.ED ) , r , m ) );
  }
 }

/// the lists of ADS through insert( i , x ), erase( i ) and operator[]
template< class M >
void ranked( const std::string & who , const ListData & X , int r ,
	     unsigned caps ,
	     M && make )
{
 lists(
   who , X , r , caps , make ,
   []( auto & d , std::size_t i , Key x ) { d.insert( i , x ); } ,
   []( auto & d , std::size_t i ) { d.erase( i ); } ,
   []( auto & d , std::size_t i ) { return( d[ i ] ); } ,
   []( auto & d , std::size_t i , Key x ) { d[ i ] = x; } ,
   []( const auto & d ) { return( items( d ) ); } );
 }

#if defined( ADS_HAS_ODS )

/// the items of a list of Morin by get( i ), each in O( 1 ) or O( log n )
template< class S >
Keys byGet( S & d )
{
 Keys E;
 for( int i = 0 ; i < d.size() ; ++i )
  E.push_back( d.get( i ) );
 return( E );
 }

/// the items of a list of Morin removed from the front, which empties it
template< class S >
Keys byFront( S & d )
{
 Keys E;
 while( d.size() > 0 )
  E.push_back( d.remove( 0 ) );
 return( E );
 }

/// the lists of Morin through add( i , x ), remove( i ), get( i ) and
/// set( i , x ), look( d ) giving the items of d
template< class S , class L >
void morin( const std::string & who , const ListData & X , int r ,
	    unsigned caps ,
	    L && look )
{
 lists(
   who , X , r , caps , []() { return( std::make_unique< S >() ); } ,
   []( auto & d , std::size_t i , Key x ) { d->add( int( i ) , x ); } ,
   []( auto & d , std::size_t i ) { d->remove( int( i ) ); } ,
   []( auto & d , std::size_t i ) { return( d->get( int( i ) ) ); } ,
   []( auto & d , std::size_t i , Key x ) { d->set( int( i ) , x ); } ,
   [ &look ]( auto & d ) { return( look( *d ) ); } );
 }

#endif

void runLists( const Options & o )
{
 const int r = o.runs;
 for( std::size_t n : o.sizes ) {
  const ListData X = listData( n , o.seed );
  for( const char * who : { "std::deque" , "std::deque A/A" } )
   lists(
     who , X , r , RANKED , []() { return( std::deque< Key >() ); } ,
     []( auto & d , std::size_t i , Key x ) {
      d.insert( d.begin() + long( i ) , x );
      } ,
     []( auto & d , std::size_t i ) { d.erase( d.begin() + long( i ) ); } ,
     []( auto & d , std::size_t i ) { return( d[ i ] ); } ,
     []( auto & d , std::size_t i , Key x ) { d[ i ] = x; } ,
     []( const auto & d ) { return( Keys( d.begin() , d.end() ) ); } );
  lists(
    "std::vector" , X , r , ARRAY , []() { return( Keys() ); } ,
    []( auto & d , std::size_t i , Key x ) {
     d.insert( d.begin() + long( i ) , x );
     } ,
    []( auto & d , std::size_t i ) { d.erase( d.begin() + long( i ) ); } ,
    []( auto & d , std::size_t i ) { return( d[ i ] ); } ,
    []( auto & d , std::size_t i , Key x ) { d[ i ] = x; } ,
    []( const auto & d ) { return( d ); } );
  lists(
    "ADS::ArraySequence" , X , r , ARRAY ,
    []() { return( ADS::ArraySequence< Key >() ); } ,
    []( auto & d , std::size_t i , Key x ) { d.insert( long( i ) , x ); } ,
    []( auto & d , std::size_t i ) { d.remove( long( i ) ); } ,
    []( auto & d , std::size_t i ) { return( d[ long( i ) ] ); } ,
    []( auto & d , std::size_t i , Key x ) { d[ long( i ) ] = x; } ,
    []( const auto & d ) { return( items( d ) ); } );
  ranked( "ADS::RingDeque" , X , r , RANKED ,
	  []() { return( ADS::RingDeque< Key >() ); } );
  ranked( "ADS::DualArrayDeque" , X , r , RANKED ,
	  []() { return( ADS::DualArrayDeque< Key >() ); } );
  ranked( "ADS::RootishArrayStack" , X , r , ARRAY ,
	  []() { return( ADS::RootishArrayStack< Key >() ); } );
  ranked( "ADS::SEList" , X , r , LINKED ,
	  []() { return( ADS::SEList< Key >( 63 ) ); } );
  ranked( "ADS::SkipListSequence" , X , r , RANKED ,
	  [ &o ]() { return( ADS::SkipListSequence< Key >( o.seed ) ); } );
  lists(
    "ADS::SinglyList" , X , r , ADD_BACK | ADD_FRONT | DEL_FRONT ,
    []() { return( ADS::SinglyList< Key >() ); } ,
    []( auto & d , std::size_t i , Key x ) {
     if( i == 0 )
      d.push_front( x );
     else
      d.push_back( x );
     } ,
    []( auto & d , std::size_t ) { d.pop_front(); } ,
    []( auto & , std::size_t ) { return( Key( 0 ) ); } ,
    []( auto & , std::size_t , Key ) { } ,
    []( const auto & d ) { return( items( d ) ); } );
  lists(
    "ADS::List" , X , r , LINKED , []() { return( ADS::List< Key >() ); } ,
    []( auto & d , std::size_t i , Key x ) { d.add( i , x ); } ,
    []( auto & d , std::size_t i ) { d.erase( i ); } ,
    []( auto & d , std::size_t i ) { return( d.get( i ) ); } ,
    []( auto & d , std::size_t i , Key x ) { d.set( i , x ); } ,
    []( const auto & d ) { return( items( d ) ); } );
#if defined( ADS_HAS_ODS )
  auto get = []( auto & d ) { return( byGet( d ) ); };
  auto front = []( auto & d ) { return( byFront( d ) ); };
  morin< ods::ArrayStack< Key > >( "ods::ArrayStack" , X , r , ARRAY , get );
  morin< ods::FastArrayStack< Key > >( "ods::FastArrayStack" , X , r , ARRAY ,
				       get );
  lists(
    "ods::ArrayQueue" , X , r , ADD_BACK | DEL_FRONT ,
    []() { return( std::make_unique< ods::ArrayQueue< Key > >() ); } ,
    []( auto & d , std::size_t , Key x ) { d->add( x ); } ,
    []( auto & d , std::size_t ) { d->remove(); } ,
    []( auto & , std::size_t ) { return( Key( 0 ) ); } ,
    []( auto & , std::size_t , Key ) { } ,
    []( auto & d ) {
     Keys E;
     while( d->size() > 0 )
      E.push_back( d->remove() );
     return( E );
     } );
  morin< ods::ArrayDeque< Key > >( "ods::ArrayDeque" , X , r , RANKED , get );
  morin< ods::DualArrayDeque< Key > >( "ods::DualArrayDeque" , X , r , RANKED ,
				       get );
  morin< ods::RootishArrayStack< Key > >( "ods::RootishArrayStack" , X , r ,
					  ARRAY , get );
  lists(
    "ods::SEList" , X , r , LINKED ,
    []() { return( std::make_unique< ods::SEList< Key > >( 63 ) ); } ,
    []( auto & d , std::size_t i , Key x ) { d->add( int( i ) , x ); } ,
    []( auto & d , std::size_t i ) { d->remove( int( i ) ); } ,
    []( auto & d , std::size_t i ) { return( d->get( int( i ) ) ); } ,
    []( auto & d , std::size_t i , Key x ) { d->set( int( i ) , x ); } ,
    [ &front ]( auto & d ) { return( front( *d ) ); } );
  morin< ods::SkiplistList< Key > >( "ods::SkiplistList" , X , r , RANKED ,
				     get );
  lists(
    "ods::SLList" , X , r , ADD_BACK | ADD_FRONT | DEL_FRONT ,
    []() { return( std::make_unique< ods::SLList< Key > >() ); } ,
    []( auto & d , std::size_t i , Key x ) {
     if( i == 0 )
      d->push( x );
     else
      d->add( x );
     } ,
    []( auto & d , std::size_t ) { d->remove(); } ,
    []( auto & , std::size_t ) { return( Key( 0 ) ); } ,
    []( auto & , std::size_t , Key ) { } ,
    []( auto & d ) {
     Keys E;
     while( d->size() > 0 )
      E.push_back( d->remove() );
     return( E );
     } );
  morin< ods::DLList< Key > >( "ods::DLList" , X , r , LINKED , front );
#endif
  }
 }

/*--------------------------------------------------------------------------*/
/*----------------------------- HASH TABLES --------------------------------*/
/*--------------------------------------------------------------------------*/

/// the cases of the table that make() builds empty, by ins( d , k ),
/// has( d , k ), del( d , k ) and size( d ); K the keys in the order of
/// insertion, H the same in another order, A absent keys
template< class M , class I , class F , class E , class Z >
void tables( const std::string & who , const Keys & K , const Keys & H ,
	     const Keys & A , int r , M && make , I && ins , F && has ,
	     E && del ,
	     Z && size )
{
 if( skip( who ) )
  return;
 const char * b = "ods hash";
 const std::size_t n = K.size();
 auto built = [ & ]( void ) {
  auto d = make();
  for( Key k : K )
   ins( d , k );
  return( d );
  };
 print( b , "insert" , n , who ,
	checked(
	  make ,
	  [ & ]( auto & d ) {
	   for( Key k : K )
	    ins( d , k );
	   } ,
	  [ & ]( auto & d ) { return( std::size_t( size( d ) ) == n ); } , r ,
	  n ) );
 {
  auto d = built();
  std::size_t got = 0;
  auto count = [ & ]( const Keys & S ) {
   std::size_t c = 0;
   for( Key k : S )
    c += has( d , k ) ? 1 : 0;
   got = c;
   sink = sink + c;
   };
  print( b , "find hit" , n , who ,
	 checked( []() { return( 0 ); } , [ & ]( int ) { count( H ); } ,
		  [ & ]( int ) { return( got == n ); } , r , n ) );
  print( b , "find miss" , n , who ,
	 checked( []() { return( 0 ); } , [ & ]( int ) { count( A ); } ,
		  [ & ]( int ) { return( got == 0 ); } , r , n ) );
  }
 print( b , "remove" , n , who ,
	checked(
	  built ,
	  [ & ]( auto & d ) {
	   for( Key k : H )
	    del( d , k );
	   } ,
	  [ & ]( auto & d ) { return( size( d ) == 0 ); } , r , n ) );
 }

void runHash( const Options & o )
{
 const int r = o.runs;
 for( std::size_t n : o.sizes ) {
  const Keys all = distinct( 2 * n , o.seed );
  const Keys K( all.begin() , all.begin() + long( n ) );
  const Keys A( all.begin() + long( n ) , all.end() );
  Keys H = K;
  std::shuffle( H.begin() , H.end() , std::mt19937_64( o.seed + 1 ) );
  for( const char * who : { "std::unordered_set" , "std::unordered_set A/A" } )
   tables(
     who , K , H , A , r , []() { return( std::unordered_set< Key >() ); } ,
     []( auto & d , Key k ) { d.insert( k ); } ,
     []( const auto & d , Key k ) { return( d.count( k ) > 0 ); } ,
     []( auto & d , Key k ) { d.erase( k ); } ,
     []( const auto & d ) { return( d.size() ); } );
  auto adsIns = []( auto & d , Key k ) { d.insert( k , k ); };
  auto adsHas = []( const auto & d , Key k ) { return( d.contains( k ) ); };
  auto adsDel = []( auto & d , Key k ) { d.remove( k ); };
  auto adsSize = []( const auto & d ) { return( d.size() ); };
  using MH = ADS::MultiplicativeHash< Key >;
  tables(
    "ADS::ChainedHashTable" , K , H , A , r ,
    [ &o ]() {
     return( ADS::ChainedHashTable< Key , Key , ADS::Chain::FRONT , MH >(
       2 , 1.0 , 1.0 / 3 , MH( o.seed ) ) );
     } ,
    adsIns , adsHas , adsDel , adsSize );
  tables(
    "ADS::OpenHashTable" , K , H , A , r ,
    [ &o ]() {
     return( ADS::OpenHashTable< Key , Key , ADS::TabulationHash >(
       2 , ADS::Probing::linear( 1 ) , true ,
       ADS::TabulationHash( o.seed ) ) );
     } ,
    adsIns , adsHas , adsDel , adsSize );
  tables(
    "ADS::FlatHashTable" , K , H , A , r ,
    []() { return( ADS::FlatHashTable< Key , Key >() ); } , adsIns , adsHas ,
    adsDel , adsSize );
#if defined( ADS_HAS_ODS )
  auto odsIns = []( auto & d , Key k ) { d->add( k ); };
  auto odsDel = []( auto & d , Key k ) { d->remove( k ); };
  auto odsSize = []( auto & d ) { return( d->size() ); };
  tables(
    "ods::ChainedHashTable" , K , H , A , r ,
    []() { return( std::make_unique< ods::ChainedHashTable< Key > >() ); } ,
    odsIns , []( auto & d , Key k ) { return( d->find( k ) != INT_MIN ); } ,
    odsDel , odsSize );
  tables(
    "ods::LinearHashTable" , K , H , A , r ,
    []() {
     return( std::make_unique< ods::LinearHashTable< Key > >( INT_MIN ,
							       INT_MIN + 1 ) );
     } ,
    odsIns , []( auto & d , Key k ) { return( d->find( k ) != INT_MIN ); } ,
    odsDel , odsSize );
#endif
  }
 }

/*--------------------------------------------------------------------------*/
/*-------------------------------- HEAPS -----------------------------------*/
/*--------------------------------------------------------------------------*/

/// the cases of the heap that make() builds empty, by add( d , x ),
/// rem( d ), which gives the minimum removed, and size( d ); K the keys,
/// D the increments of the hold model
template< class M , class A , class E , class Z >
void heaps( const std::string & who , const Keys & K , const Keys & D , int r ,
	    M && make , A && add , E && rem , Z && size )
{
 if( skip( who ) )
  return;
 const char * b = "ods heaps";
 const std::size_t n = K.size();
 auto built = [ & ]( void ) {
  auto d = make();
  for( Key k : K )
   add( d , k );
  return( d );
  };
 print( b , "add" , n , who ,
	checked(
	  make ,
	  [ & ]( auto & d ) {
	   for( Key k : K )
	    add( d , k );
	   } ,
	  [ & ]( auto & d ) { return( std::size_t( size( d ) ) == n ); } , r ,
	  n ) );
 // the removals are in order and empty the heap
 bool sorted = true;
 print( b , "remove" , n , who ,
	checked(
	  built ,
	  [ & ]( auto & d ) {
	   Key last = 0;
	   bool up = true;
	   for( std::size_t i = 0 ; i < n ; ++i ) {
	    const Key x = rem( d );
	    up = up && ( last <= x );
	    last = x;
	    }
	   sorted = up;
	   } ,
	  [ & ]( auto & d ) { return( sorted && ( size( d ) == 0 ) ); } , r ,
	  n ) );
 // in the hold model the minima removed do not decrease
 print( b , "hold" , n , who ,
	checked(
	  built ,
	  [ & ]( auto & d ) {
	   Key last = 0;
	   bool up = true;
	   for( std::size_t i = 0 ; i < n ; ++i ) {
	    const Key x = rem( d );
	    up = up && ( last <= x );
	    last = x;
	    add( d , x + D[ i ] );
	    }
	   sorted = up;
	   } ,
	  [ & ]( auto & d ) {
	   return( sorted && ( std::size_t( size( d ) ) == n ) );
	   } ,
	  r , n ) );
 }

void runHeaps( const Options & o )
{
 const int r = o.runs;
 for( std::size_t n : o.sizes ) {
  // keys below 2^30, so that the hold model stays below 2^31
  Keys K = distinct( n , o.seed );
  for( Key & k : K )
   k >>= 1;
  Keys D( n );
  std::mt19937 g( o.seed + 2 );
  for( Key & d : D )
   d = Key( g() & 0xFFFFF );
  for( const char * who :
       { "std::priority_queue" , "std::priority_queue A/A" } )
   heaps(
     who , K , D , r ,
     []() {
      return( std::priority_queue< Key , std::vector< Key > ,
				    std::greater< Key > >() );
      } ,
     []( auto & d , Key x ) { d.push( x ); } ,
     []( auto & d ) {
      const Key x = d.top();
      d.pop();
      return( x );
      } ,
     []( const auto & d ) { return( d.size() ); } );
  auto push = []( auto & d , Key x ) { d.push( x ); };
  auto pop = []( auto & d ) { return( d.pop() ); };
  auto size = []( const auto & d ) { return( d.size() ); };
  heaps(
    "ADS::DaryHeap d=2" , K , D , r ,
    []() { return( ADS::DaryHeap< Key , std::less< Key > , 2 >() ); } , push ,
    pop , size );
  heaps(
    "ADS::DaryHeap d=4" , K , D , r ,
    []() { return( ADS::DaryHeap< Key , std::less< Key > , 4 >() ); } , push ,
    pop , size );
  heaps(
    "ADS::MeldableHeap" , K , D , r ,
    [ &o ]() {
     return( ADS::MeldableHeap< Key >( std::less< Key >() , o.seed ) );
     } ,
    push , pop , size );
#if defined( ADS_HAS_ODS )
  auto add = []( auto & d , Key x ) { d->add( x ); };
  auto rem = []( auto & d ) { return( d->remove() ); };
  auto count = []( auto & d ) { return( d->size() ); };
  heaps(
    "ods::BinaryHeap" , K , D , r ,
    []() { return( std::make_unique< ods::BinaryHeap< Key > >() ); } , add ,
    rem , count );
  heaps(
    "ods::MeldableHeap" , K , D , r ,
    []() { return( std::make_unique< ods::MeldableHeap1< Key > >() ); } , add ,
    rem , count );
#endif
  }
 }

/*--------------------------------------------------------------------------*/
/*-------------------------------- SORTS -----------------------------------*/
/*--------------------------------------------------------------------------*/

/// the case what of the sort that runs sort( c ) on the container that
/// make( A ) fills with the keys A, look( c ) giving its items
template< class M , class S , class L >
void sorts( const char * what , const std::string & who , const Keys & A ,
	    const Keys & want , int r , M && make , S && sort , L && look )
{
 if( skip( who ) )
  return;
 print( "ods sort" , what , A.size() , who ,
	checked(
	  [ & ]() { return( make( A ) ); } , [ & ]( auto & c ) { sort( c ); } ,
	  [ & ]( auto & c ) { return( look( c ) == want ); } , r ,
	  A.size() ) );
 }

void runSorts( const Options & o )
{
 const int r = o.runs;
 for( std::size_t n : o.sizes ) {
  std::mt19937 g( o.seed + 3 );
  Keys R( n ) , B( n );
  for( std::size_t i = 0 ; i < n ; ++i ) {
   R[ i ] = Key( g() & 0x7FFFFFFF );
   B[ i ] = Key( g() % n );
   }
  for( int c = 0 ; c < 2 ; ++c ) {
   const char * what = c == 0 ? "random" : "below n";
   const Keys & A = c == 0 ? R : B;
   Keys want = A;
   std::sort( want.begin() , want.end() );
   auto copy = []( const Keys & V ) { return( V ); };
   auto self = []( const Keys & V ) { return( V ); };
   for( const char * who : { "std::sort" , "std::sort A/A" } )
    sorts(
      what , who , A , want , r , copy ,
      []( Keys & V ) { std::sort( V.begin() , V.end() ); } , self );
   sorts(
     what , "ADS::mergeSort" , A , want , r , copy ,
     []( Keys & V ) { ADS::mergeSort( V ); } , self );
   sorts(
     what , "ADS::quickSort" , A , want , r , copy ,
     []( Keys & V ) { ADS::quickSort( V ); } , self );
   sorts(
     what , "ADS::quickSortTuned" , A , want , r , copy ,
     []( Keys & V ) { ADS::quickSortTuned( V ); } , self );
   sorts(
     what , "ADS::heapsort" , A , want , r , copy ,
     []( Keys & V ) { ADS::heapsort( V ); } , self );
   if( c == 1 )
    sorts(
      what , "ADS::countingSort" , A , want , r , copy ,
      [ n ]( Keys & V ) { ADS::countingSort( V , n ); } , self );
   sorts(
     what , "ADS::radixSort" , A , want , r , copy ,
     []( Keys & V ) { ADS::radixSort( V ); } , self );
#if defined( ADS_HAS_ODS )
   using Array = ods::array< Key >;
   auto make = []( const Keys & V ) {
    auto a = std::make_unique< Array >( int( V.size() ) );
    for( std::size_t i = 0 ; i < V.size() ; ++i )
     ( *a )[ int( i ) ] = V[ i ];
    return( a );
    };
   auto look = []( auto & a ) {
    Keys V;
    for( int i = 0 ; i < a->length ; ++i )
     V.push_back( ( *a )[ i ] );
    return( V );
    };
   sorts(
     what , "ods::mergeSort" , A , want , r , make ,
     []( auto & a ) { ods::mergeSort( *a ); } , look );
   sorts(
     what , "ods::quickSort" , A , want , r , make ,
     []( auto & a ) { ods::quickSort( *a ); } , look );
   sorts(
     what , "ods::heapSort" , A , want , r , make ,
     []( auto & a ) { ods::heapSort( *a ); } , look );
   if( c == 1 )
    sorts(
      what , "ods::countingSort" , A , want , r , make ,
      [ n ]( auto & a ) { ods::countingSort( *a , int( n ) ); } , look );
   sorts(
     what , "ods::radixSort" , A , want , r , make ,
     []( auto & a ) { ods::radixSort( *a ); } , look );
#endif
   }
  }
 }

/*--------------------------------------------------------------------------*/
/*-------------------------------- GRAPHS ----------------------------------*/
/*--------------------------------------------------------------------------*/

/// the graph of the runs: the edges E, the queries of an edge, half
/// present, and the nodes that a visit from 0 reaches
struct GraphData
{
 int n = 0;
 std::vector< std::pair< int , int > > E , Q;
 std::size_t present = 0 , reached = 0;
 };

GraphData graphData( std::size_t n , unsigned seed )
{
 GraphData X;
 X.n = int( n );
 std::mt19937_64 g( seed + 4 );
 std::set< std::pair< int , int > > seen;
 std::vector< std::vector< int > > adj( n );
 while( X.E.size() < 8 * n ) {
  const int u = int( g() % n ) , v = int( g() % n );
  if( ( u != v ) && seen.insert( { u , v } ).second ) {
   X.E.emplace_back( u , v );
   adj[ std::size_t( u ) ].push_back( v );
   }
  }
 for( std::size_t k = 0 ; k < X.E.size() ; ++k )
  if( k % 2 == 0 )
   X.Q.push_back( X.E[ ( k * 7919 ) % X.E.size() ] );
  else
   X.Q.emplace_back( int( g() % n ) , int( g() % n ) );
 for( const auto & e : X.Q )
  X.present += seen.count( e );
 std::vector< bool > mark( n );
 std::vector< int > S{ 0 };
 mark[ 0 ] = true;
 while( ! S.empty() ) {
  const int u = S.back();
  S.pop_back();
  ++X.reached;
  for( int v : adj[ std::size_t( u ) ] )
   if( ! mark[ std::size_t( v ) ] ) {
    mark[ std::size_t( v ) ] = true;
    S.push_back( v );
    }
  }
 return( X );
 }

/// the cases of the graph that make( n ) builds with no edge, by
/// edge( g , u , v ), has( g , u , v ), bfs( g ) and dfs( g ), each visit
/// giving the nodes it reaches, or 0 if it does not count them
template< class M , class E , class H , class B , class D >
void graphs( const std::string & who , const GraphData & X , int r ,
	     M && make ,
	     E && edge , H && has , B && bfs , D && dfs )
{
 if( skip( who ) )
  return;
 const char * b = "ods graphs";
 const std::size_t n = std::size_t( X.n ) , m = X.E.size();
 auto built = [ & ]( void ) {
  auto g = make( X.n );
  for( const auto & e : X.E )
   edge( g , e.first , e.second );
  return( g );
  };
 print( b , "add edge" , n , who ,
	checked( [ & ]() { return( make( X.n ) ); } ,
		 [ & ]( auto & g ) {
		  for( const auto & e : X.E )
		   edge( g , e.first , e.second );
		  } ,
		 [ & ]( auto & g ) {
		  return( has( g , X.E.back().first , X.E.back().second ) );
		  } ,
		 r , m ) );
 auto g = built();
 std::size_t got = 0;
 print( b , "has edge" , n , who ,
	checked( []() { return( 0 ); } ,
		 [ & ]( int ) {
		  std::size_t c = 0;
		  for( const auto & e : X.Q )
		   c += has( g , e.first , e.second ) ? 1 : 0;
		  got = c;
		  sink = sink + c;
		  } ,
		 [ & ]( int ) { return( got == X.present ); } , r ,
		 X.Q.size() ) );
 auto visit = [ & ]( const char * what , auto && f ) {
  print(
    b , what , n , who ,
    checked( []() { return( 0 ); } ,
	     [ & ]( int ) {
	      got = f( g );
	      sink = sink + got;
	      } ,
	     [ & ]( int ) { return( ( got == 0 ) || ( got == X.reached ) ); } ,
	     r , n + m ) );
  };
 visit( "bfs" , bfs );
 visit( "dfs" , dfs );
 }

void runGraphs( const Options & o )
{
 const int r = o.runs;
 for( std::size_t n : o.sizes ) {
  const GraphData X = graphData( n , o.seed );
  auto edge = []( auto & g , int u , int v ) { g.insertEdge( u , v ); };
  auto bfs = []( const auto & g ) {
   std::size_t c = 0;
   ADS::bfs( g , 0 , [ &c ]( int ) { ++c; } , []( int , int ) { } );
   return( c );
   };
  auto dfs = []( const auto & g ) {
   std::size_t c = 0;
   std::vector< bool > seen( std::size_t( g.bound() ) );
   ADS::dfs(
     g , 0 , seen , [ &c ]( int ) { ++c; } , []( int , int ) { } ,
     []( int ) { } );
   return( c );
   };
  for( const char * who : { "ADS::ListGraph" , "ADS::ListGraph A/A" } )
   graphs(
     who , X , r , []( int k ) { return( ADS::ListGraph<>( k ) ); } , edge ,
     []( const auto & g , int u , int v ) { return( g.hasEdge( u , v ) ); } ,
     bfs ,
     dfs );
  graphs(
    "ADS::MatrixGraph" , X , r ,
    []( int k ) { return( ADS::MatrixGraph<>( k ) ); } , edge ,
    []( const auto & g , int u , int v ) { return( g.hasEdge( u , v ) ); } ,
    bfs ,
    dfs );
#if defined( ADS_HAS_ODS )
  auto odsEdge = []( auto & g , int u , int v ) { g->addEdge( u , v ); };
  auto odsHas = []( auto & g , int u , int v ) {
   return( g->hasEdge( u , v ) );
   };
  auto odsBfs = []( auto & g ) {
   ods::bfs( *g , 0 );
   return( std::size_t( 0 ) );
   };
  auto odsDfs = []( auto & g ) {
   ods::dfs( *g , 0 );
   return( std::size_t( 0 ) );
   };
  graphs(
    "ods::AdjacencyLists" , X , r ,
    []( int k ) { return( std::make_unique< ods::AdjacencyLists >( k ) ); } ,
    odsEdge , odsHas , odsBfs , odsDfs );
  graphs(
    "ods::AdjacencyMatrix" , X , r ,
    []( int k ) { return( std::make_unique< ods::AdjacencyMatrix >( k ) ); } ,
    odsEdge , odsHas , odsBfs , odsDfs );
#endif
  }
 }

}  // end( namespace )

/*--------------------------------------------------------------------------*/
/*--------------------------------- MAIN -----------------------------------*/
/*--------------------------------------------------------------------------*/

int main( int argc , char ** argv )
{
 std::string part;  // the word may be anywhere, as in bench/run.sh
 std::vector< char * > rest;
 for( int i = 0 ; i < argc ; ++i ) {
  const std::string a = argv[ i ];
  if( ( i > 0 ) && ( ( a == "lists" ) || ( a == "hash" ) || ( a == "heaps" ) ||
		     ( a == "sort" ) || ( a == "graphs" ) ) )
   part = a;
  else
   rest.push_back( argv[ i ] );
  }
 const int c = int( rest.size() );
 char ** v = rest.data();
 if( part.empty() || ( part == "lists" ) )
  runLists( Options( c , v , { 10000 , 100000 } ) );
 if( part.empty() || ( part == "hash" ) )
  runHash( Options( c , v , { 100000 , 1000000 } ) );
 if( part.empty() || ( part == "heaps" ) )
  runHeaps( Options( c , v , { 100000 , 1000000 } ) );
 if( part.empty() || ( part == "sort" ) )
  runSorts( Options( c , v , { 100000 , 1000000 } ) );
 if( part.empty() || ( part == "graphs" ) )
  runGraphs( Options( c , v , { 1000 , 10000 } ) );
 return( 0 );
 }

/*--------------------------------------------------------------------------*/
/*--------------------------- End File ods.cpp -----------------------------*/
/*--------------------------------------------------------------------------*/
