/*--------------------------------------------------------------------------*/
/*--------------------------- File aliasing.cpp ----------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * Tests of the arguments that alias the container [see section 1.7.1 of
 * the manual]: every mutator that takes an item or a key by reference is
 * called with an item of the structure itself, as `std` allows
 * (`v.push_back( v[ 0 ] )`, `s.erase( *s.begin() )`), so that a mutator
 * that reads its argument after the change destroyed, moved or overwrote
 * that item is caught by the sanitizer of addresses, by a wrong value or by
 * its own postcondition. The items are strings longer than the buffer of a
 * short string, so that a stale reference reads freed memory: each
 * dictionary by `findKey()`, each set by `find()` and each container by its
 * first item, then the heaps with their least or largest item and the
 * merge of ranges that are one range.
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

#include "ADS/Modification.h"
#include "ADS/dictionary/BucketCuckooTable.h"
#include "ADS/dictionary/ChainedHashTable.h"
#include "ADS/dictionary/CuckooHashing.h"
#include "ADS/dictionary/DenseHashMap.h"
#include "ADS/dictionary/FlatHashTable.h"
#include "ADS/dictionary/IndexedSkipList.h"
#include "ADS/dictionary/OpenHashTable.h"
#include "ADS/dictionary/SkipList.h"
#include "ADS/dictionary/SortedArrayDictionary.h"
#include "ADS/priority/DaryHeap.h"
#include "ADS/priority/IndexedDaryHeap.h"
#include "ADS/priority/MinMaxHeap.h"
#include "ADS/priority/MultiwayMerge.h"
#include "ADS/set/Bag.h"
#include "ADS/set/DictionarySet.h"
#include "ADS/set/HashMultiset.h"
#include "ADS/set/ListSet.h"
#include "ADS/set/SetInterfaces.h"
#include "ADS/set/SortedListSet.h"
#include "ADS/set/SpaceEfficientSortedSet.h"
#include "ADS/tree/AVLTree.h"
#include "ADS/tree/BPlusTree.h"
#include "ADS/tree/BTree.h"
#include "ADS/tree/BTreeMap.h"
#include "ADS/tree/FingerTreap.h"
#include "ADS/tree/HashedTreap.h"
#include "ADS/tree/JoinTree.h"
#include "ADS/tree/LeftLeaningRedBlackTree.h"
#include "ADS/tree/MeasuredSearchTree.h"
#include "ADS/tree/PartialRebuildingTree.h"
#include "ADS/tree/RandomizedSearchTree.h"
#include "ADS/tree/ScapegoatTree.h"
#include "ADS/tree/SearchTree.h"
#include "ADS/tree/SplayTree.h"
#include "ADS/tree/Treap.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <random>
#include <string>
#include <utility>
#include <vector>

/*--------------------------------------------------------------------------*/
/*------------------------------- USING ------------------------------------*/
/*--------------------------------------------------------------------------*/

using namespace ADS;

namespace
{

/*--------------------------------------------------------------------------*/
/*------------------------------- HELPERS ----------------------------------*/
/*--------------------------------------------------------------------------*/

/// the item i, longer than the buffer of a short string, so that it lives
/// on the heap and a reference to a freed one reads freed memory
std::string word( int i )
{
 std::string s = std::to_string( i );
 return( std::string( 4 - std::min< std::size_t >( s.size() , 4 ) , '0' ) + s +
	  " is an item longer than a short string" );
 }

/// a hash that gives every key the same value, so that the keys share their
/// tag and their first group, and every search compares the key asked with
/// the keys of the group whatever the seed of the process
struct SameHash
{
 std::size_t operator()( const std::string & ) const noexcept { return( 0 ); }
 };

/// the n items 0 , ... , n - 1 in a random order of the seed
std::vector< std::string > words( int n , std::uint32_t seed )
{
 std::vector< std::string > W;
 for( int i = 0 ; i < n ; ++i )
  W.push_back( word( i ) );
 std::mt19937 g( seed );
 std::shuffle( W.begin() , W.end() , g );
 return( W );
 }

/// the key of an item of a container: its first member if it is a pair
template< class X >
const auto & keyOf( const X & x )
{
 if constexpr( requires { x.first; } )
  return( x.first );
 else
  return( x );
 }

/// a DICTIONARY that gives the address of its keys: each key inserted
/// again by its own address, which overwrites its value, then each removed
/// by its own address, in a random order, every other key staying there
template< class D >
void keyedAliasing( D d , std::uint32_t seed )
{
 const auto W = words( 64 , seed );
 for( const auto & w : W )
  d.insert( w , w );
 for( const auto & w : W ) {
  d.insert( *d.findKey( w ) , word( 9999 ) );
  CHECK( d.findKey( w ) && ( *d.findKey( w ) == w ) );
  }
 for( std::size_t i = 0 ; i < W.size() ; ++i ) {
  const auto * k = d.findKey( W[ i ] );
  CHECK( k && ( *k == W[ i ] ) );
  d.remove( *k );
  CHECK( d.findKey( W[ i ] ) == nullptr );
  for( std::size_t j = i + 1 ; j < W.size() ; j += 7 )
   CHECK( d.findKey( W[ j ] ) != nullptr );
  }
 }

/// a USet of Morin: each item inserted again by its own address, which
/// adds nothing, then each removed by its own address
template< class S >
void usetAliasing( S s , std::uint32_t seed )
{
 const auto W = words( 64 , seed );
 for( const auto & w : W )
  s.insert( w );
 for( const auto & w : W )
  CHECK( ! s.insert( *s.find( w ) ) && ( s.size() == W.size() ) );
 for( std::size_t i = 0 ; i < W.size() ; ++i ) {
  CHECK( s.remove( *s.find( W[ i ] ) ) );
  CHECK( ( s.find( W[ i ] ) == nullptr ) && ( s.size() == W.size() - i - 1 ) );
  }
 }

/// a container with iterators: its first item removed by its own key until
/// it is empty, `fill` having put the items in it
template< class C , class F >
void frontAliasing( C c , F fill , std::uint32_t seed )
{
 const auto W = words( 64 , seed );
 fill( c , W );
 for( std::size_t i = 0 ; i < W.size() ; ++i ) {
  CHECK( c.begin() != c.end() );
  const std::string k = keyOf( *c.begin() );
  c.remove( keyOf( *c.begin() ) );
  CHECK( std::none_of( c.begin() , c.end() , [ & ]( const auto & x ) {
   return( keyOf( x ) == k );
   } ) );
  }
 CHECK( c.begin() == c.end() );
 }

/*--------------------------------------------------------------------------*/
/*-------------------------------- TESTS -----------------------------------*/
/*--------------------------------------------------------------------------*/

// the dictionaries that give the address of their keys: hash tables,
// search trees, skip lists and B-trees; a borrow or a merge of BTree moved
// the key asked, which then named another one
ADS_TEST( "keyed-dictionaries" )
{
 using S = std::string;
 keyedAliasing( ChainedHashTable< S , S >( 8 , true ) , 1 );
 keyedAliasing( ChainedHashTable< S , S , Chain::SORTED >( 8 ) , 2 );
 keyedAliasing( OpenHashTable< S , S >( 16 , Probing::linear() , true ) , 3 );
 keyedAliasing( SortedArrayDictionary< S , S >() , 4 );
 keyedAliasing( SkipList< S , S >( 5 ) , 5 );
 keyedAliasing( IndexedSkipList< S , S >( 6 ) , 6 );
 keyedAliasing( BinarySearchTree< S , S >() , 7 );
 keyedAliasing( RedBlackTree< S , S >() , 8 );
 keyedAliasing( AVLTree< S , S >() , 9 );
 keyedAliasing( Treap< S , S >( 10 ) , 10 );
 keyedAliasing( FingerTreap< S , S >( 11 ) , 11 );
 keyedAliasing( HashedTreap< S , S >( 12 ) , 12 );
 keyedAliasing( RandomizedSearchTree< S , S >( 13 ) , 13 );
 keyedAliasing( ScapegoatTree< S , S >() , 14 );
 keyedAliasing( LeftLeaningRedBlackTree< S , S >() , 15 );
 keyedAliasing( SplayTree< S , S >() , 16 );
 keyedAliasing( BTree< S , S >( 2 ) , 17 );
 keyedAliasing( BPlusTree< S , S >( 4 ) , 18 );
 keyedAliasing( BTreeMap< S , S >() , 19 );
 keyedAliasing( JoinAVLTree< S , S >() , 20 );
 keyedAliasing( JoinTreap< S , S >() , 21 );
 keyedAliasing( WeightBalancedTree< S , S >() , 22 );
 keyedAliasing( MeasuredSearchTree< S , S >() , 23 );
 keyedAliasing( WeightRebuildTree< S , S >( 24 ) , 24 );
 keyedAliasing( CountdownTree< S , S >( 25 ) , 25 );
 keyedAliasing( DynamiteTree< S , S >( 26 ) , 26 );
 }

// the sets of Morin on a vector, unsorted and sorted, the bag, the
// space-efficient sorted set and the sets on a dictionary: s.remove(
// *s.find( 1 ) ) on { 1 , 2 } failed the postcondition of ArrayUSet
ADS_TEST( "usets" )
{
 using S = std::string;
 usetAliasing( ArrayUSet< S >() , 21 );
 usetAliasing( ArraySSet< S >() , 22 );
 usetAliasing( SpaceEfficientSortedSet< S >( 4 ) , 23 );
 usetAliasing( ChainedHashSet< S >( 8 , true ) , 24 );
 usetAliasing( TreeSet< S >() , 25 );
 {
  ArrayUSet< S > A;  // the case of the defect, at its size
  A.insert( word( 1 ) );
  A.insert( word( 2 ) );
  CHECK( A.remove( *A.find( word( 1 ) ) ) && ( A.size() == 1 ) );
  CHECK( ! A.find( word( 1 ) ) && A.find( word( 2 ) ) );
  }
 Bag< S > B;  // a multiset: one copy goes at a time
 for( int i = 0 ; i < 8 ; ++i )
  for( int c = 0 ; c <= i % 3 ; ++c )
   B.insert( word( i ) );
 for( int i = 0 ; i < 8 ; ++i )
  for( int c = 0 ; c <= i % 3 ; ++c ) {
   CHECK( B.remove( *B.find( word( i ) ) ) );
   CHECK( ( B.find( word( i ) ) != nullptr ) == ( c < i % 3 ) );
   }
 CHECK( B.size() == 0 );
 }

// a key removed by a reference into its own value: FlatHashTable destroyed
// the pair and then compared the key, freed with the value, with those of
// the group; the keys of SameHash share the group, so that the comparison
// is made at each removal, and Bag, which keeps its items in the values,
// removed its last copy so
ADS_TEST( "keys-in-values" )
{
 using S = std::string;
 const auto W = words( 40 , 41 );
 ADS::detail::NativeFlatHashTable< S , std::vector< S > , SameHash > T;
 for( const auto & w : W )
  T.insert( w , std::vector< S >{ w } );
 for( std::size_t i = 0 ; i < W.size() ; ++i ) {
  CHECK( T.remove( T.find( W[ i ] )->front() ) );
  CHECK( ( T.find( W[ i ] ) == nullptr ) && ( T.size() == W.size() - i - 1 ) );
  }
 Bag< S , SameHash > B;
 for( const auto & w : W )
  B.insert( w );
 for( const auto & w : W ) {
  CHECK( B.remove( *B.find( w ) ) );
  CHECK( B.find( w ) == nullptr );
  }
 CHECK( B.size() == 0 );
 }

// the containers with iterators, their first item removed by its own key:
// the lists, the multiset, the hash map whose removal moves the last pair
// into the hole (DenseHashMap) and the cuckoo tables
ADS_TEST( "front-removals" )
{
 using S = std::string;
 auto set = []( auto & c , const std::vector< S > & W ) {
  for( const auto & w : W )
   c.insert( w );
  };
 auto map = []( auto & c , const std::vector< S > & W ) {
  for( const auto & w : W )
   c.insert( w , w );
  };
 frontAliasing( ListSet< S >() , set , 31 );
 frontAliasing( SortedListSet< S >() , set , 32 );
 frontAliasing( HashMultiset< S >() , set , 33 );
 frontAliasing( DenseHashMap< S , S >() , map , 34 );
 frontAliasing( CuckooHashTable< S , S >() , map , 36 );
 frontAliasing( BucketCuckooTable< S , S >() , map , 37 );
 }

// IndexedDaryHeap::push( id , h.key( u ) ) when the vector of the heap is
// full: the key was read again after the growth freed it; the same through
// pushOrDecrease() (Dijkstra on an arc of weight 0), and through the path
// of the events, whose observer must see the key pushed
ADS_TEST( "indexed-heap-push-key" )
{
 const int n = 200;
 IndexedDaryHeap< std::string > h( n );
 h.push( 0 , word( 500 ) );
 for( int id = 1 ; id < n ; ++id ) {
  h.push( id , h.key( id - 1 ) );  // a key of the heap, at every growth
  CHECK( h.key( id ) == word( 500 ) );
  }
 IndexedDaryHeap< std::string > q( n );
 q.push( 0 , word( 7 ) );
 for( int id = 1 ; id < n ; ++id )
  CHECK( q.pushOrDecrease( id , q.key( 0 ) ) && ( q.key( id ) == word( 7 ) ) );
 for( int id = 0 ; id < n ; ++id )
  CHECK( q.pop().key == word( 7 ) );
 struct Keys
 {
  std::vector< std::string > key;
  void on( const mod::Inserted< int , std::string > & e ) {
   key.push_back( e.key );
   }
  };
 Keys o;
 IndexedDaryHeap< std::string , 4 , Static< Keys > > t( n , o );
 t.push( 0 , word( 3 ) );
 for( int id = 1 ; id < n ; ++id )
  t.push( id , t.key( 0 ) );
 CHECK( o.key == std::vector< std::string >( std::size_t( n ) , word( 3 ) ) );
 }

// MinMaxHeap::push( h.min() ) on its sorted run shifted the item named by
// the reference, which then named the next one; IntervalHeap::push(
// h.min() ) read the argument after the vector grew (at size 2 = capacity
// 2) and after unsort() swapped its storage; DaryHeap, which copies first,
// alongside
ADS_TEST( "minmax-heap-push-extreme" )
{
 MinMaxHeap< std::string > h;
 for( int i = 0 ; i < 200 ; ++i )
  h.push( word( i ) );
 for( int i = 0 ; i < 64 ; ++i )  // sorted by now, its run at 64
  CHECK( h.popMin() == word( i ) );
 h.push( h.min() );
 CHECK( ( h.popMin() == word( 64 ) ) && ( h.popMin() == word( 64 ) ) );
 h.push( h.max() );
 CHECK( ( h.popMax() == word( 199 ) ) && ( h.popMax() == word( 199 ) ) );
 IntervalHeap< std::string > I;
 I.push( word( 2 ) );
 I.push( word( 3 ) );
 I.push( I.min() );  // at the capacity of the vector
 CHECK( ( I.popMin() == word( 2 ) ) && ( I.popMin() == word( 2 ) ) );
 CHECK( ( I.popMin() == word( 3 ) ) && I.empty() );
 for( int i = 0 ; i < 200 ; ++i )
  I.push( word( i ) );
 for( int i = 0 ; i < 64 ; ++i )
  ( void )I.popMin();
 I.push( I.min() );
 I.push( I.max() );
 CHECK( ( I.popMin() == word( 64 ) ) && ( I.popMin() == word( 64 ) ) );
 CHECK( ( I.popMax() == word( 199 ) ) && ( I.popMax() == word( 199 ) ) );
 DaryHeap< std::string > d;
 for( int i = 0 ; i < 100 ; ++i ) {
  d.push( word( i ) );
  d.push( d.top() );
  }
 CHECK( d.size() == 200 );
 }

// the merge of 3 and 4 ranges that are one range, of a trivially copyable
// item of 24 bytes (the path of mergeFew()): each input advanced by its
// address, so that aliased inputs advanced together and n items came out
// instead of k n
ADS_TEST( "merge-aliased-ranges" )
{
 struct Item
 {
  std::int64_t k , a , b;
  bool operator<( const Item & o ) const { return( k < o.k ); }
  };
 std::vector< Item > A;
 for( std::int64_t i = 0 ; i < 1000 ; ++i )
  A.push_back( Item{ i , i , -i } );
 for( std::size_t k :
      { std::size_t( 3 ) , std::size_t( 4 ) , std::size_t( 5 ) } ) {
  using It = std::vector< Item >::const_iterator;
  std::vector< std::pair< It , It > > R( k , { A.cbegin() , A.cend() } );
  std::vector< Item > out( k * A.size() );
  const auto e = multiwayMerge( R , out.begin() , std::less< Item >() );
  CHECK( e == out.end() );
  for( std::size_t i = 0 ; i < A.size() ; ++i )  // k copies of each
   for( std::size_t j = 0 ; j < k ; ++j )
    CHECK( out[ k * i + j ].a == A[ i ].a );
  }
 }

/*--------------------------------------------------------------------------*/

}  // end( namespace )

/*--------------------------------------------------------------------------*/
/*-------------------------------- MAIN ------------------------------------*/
/*--------------------------------------------------------------------------*/

int main( int argc , char ** argv )
{
 return( ADS::test::main( argc , argv ) );
 }

/*--------------------------------------------------------------------------*/
/*------------------------ End File aliasing.cpp ---------------------------*/
/*--------------------------------------------------------------------------*/
