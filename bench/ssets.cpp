/*--------------------------------------------------------------------------*/
/*---------------------------- File ssets.cpp ------------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * The benchmark of the sorted sets of Open Data Structures (exercise 9.14
 * of Morin): the skip list, the scapegoat trees, the treaps, the
 * randomized search trees, the left-leaning red-black tree, the trees of
 * partial rebuilding, the binary search tree, the Red-Black tree, the AVL
 * tree, the binary trie, the x-fast and the y-fast trie, the B-tree and
 * the B-tree on a store of blocks of ADS against std::set and, with
 * ODS=<dir> (the directory cpp/ of the sources of the book, patched by
 * bench/ods.patch), the SkiplistSSet, ScapegoatTree1, Treap1,
 * RedBlackTree1, BinarySearchTree1, BinaryTrie1, XFastTrie1, YFastTrie and
 * BTree of Morin, on n distinct random keys of 31 bits, the sets of Morin
 * holding the keys alone and those of ADS a value of 4 bytes with each
 * (the tries and BlockBTree hold the keys alone too). The B-trees have
 * nodes of about the same size: at most 31 keys in BTree (its minimum
 * degree t = 16) and in BlockBTree (B = 16), at most 32 in the BTree of
 * Morin (b = 32, which his constructor makes 33).
 *
 * The defects of the code of Morin that these runs meet are patched by
 * bench/ods.patch, as the comment of ods.cpp describes: the bound q of
 * ScapegoatTree, uninitialized; the nodes of SkiplistSSet, made by malloc
 * and freed by delete (both crashed the runs of 2000 keys here); the
 * removals of BinaryTrie and XFastTrie, which read a freed leaf, set the
 * jump pointers to the wrong neighbor and, in the x-fast trie, leave the
 * prefixes of the deleted nodes in the tables; the key that the two tries
 * return when there is no successor, uninitialized; and the B-tree, which
 * merges with a sibling of B keys where the text borrows from it.
 *
 * The cases are those that the exercise asks for: the n insertions in
 * random order and in increasing order into an empty set, n searches of
 * present keys in random order, n searches of the first key not smaller
 * than an absent one (the find(x) of an SSet), and the removal of all the
 * keys in random order, in increasing order and in decreasing order from
 * a set built in random order; the two binary search trees, with no
 * balance, take Theta( n^2 ) time in the cases in order, and are left out
 * of them. Each cell is the median of r runs, in nanoseconds per
 * operation, with the contracts off; the searches are checked against
 * std::set, the keys found after the insertions and none of the first 64
 * after the removals, out of the clock, and a cell whose answers differ in
 * any run prints -1.
 *
 *   ssets [ -r runs ] [ -s seed ] n1 n2 ...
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

#include "ADS/dictionary/BinaryTrie.h"
#include "ADS/dictionary/SkipList.h"
#include "ADS/dictionary/XFastTrie.h"
#include "ADS/dictionary/YFastTrie.h"
#include "ADS/external/BlockBTree.h"
#include "ADS/tree/AVLTree.h"
#include "ADS/tree/BTree.h"
#include "ADS/tree/FingerTreap.h"
#include "ADS/tree/HashedTreap.h"
#include "ADS/tree/LeftLeaningRedBlackTree.h"
#include "ADS/tree/PartialRebuildingTree.h"
#include "ADS/tree/RandomizedSearchTree.h"
#include "ADS/tree/ScapegoatTree.h"
#include "ADS/tree/SearchTree.h"
#include "ADS/tree/Treap.h"

#if defined( ADS_HAS_ODS )
 // utils.h first, since LinearHashTable.h calls the hashCode() it declares
 #include "utils.h"
 #include "BTree.h"
 #include "BinarySearchTree.h"
 #include "BinaryTrie.h"
 #include "RedBlackTree.h"
 #include "ScapegoatTree.h"
 #include "SkiplistSSet.h"
 #include "Treap.h"
 #include "XFastTrie.h"
 #include "YFastTrie.h"
 // the definitions of hashCode() and of the tables of the tabulation
 // hashing of the x-fast trie, in this unit alone
 #include "LinearHashTable.cpp"
 #include "utils.cpp"
#endif

#include <algorithm>
#include <cstdint>
#include <memory>
#include <random>
#include <set>
#include <string>
#include <type_traits>
#include <vector>

using namespace ADS::bench;
using Key = int;

namespace
{

/// the keys of a run: K in the order of insertion, H the same in another
/// order, Q absent ones, S sorted, D sorted down; low the sum of the keys
/// that the searches of Q find in K (0 for none)
struct Data
{
 std::vector< Key > K , H , Q , S , D;
 std::uint64_t low = 0;
 };

/// the cases on the set that make() builds empty, by the operations
/// ins( d , k ), find( d , k ) (1 if present), low( d , k ) (the key found,
/// or 0; nullptr for a set with no such search) and del( d , k ); the
/// cases in order are left out if not ordered (a tree with no balance)
template< class M , class I , class F , class L , class E >
void run( const std::string & who , const Data & X , int r , M && make ,
	  I && ins ,
	  F && find , L && low , E && del , bool ordered = true )
{
 if( skip( who ) )
  return;
 const std::size_t n = X.K.size();
 const char * b = "ssets";
 auto built = [ & ]( void ) {
  auto d = make();
  for( Key k : X.K )
   ins( d , k );
  return( d );
  };
 // all the keys there, or none of the first 64
 auto all = [ & ]( auto & d ) {
  std::uint64_t c = 0;
  for( Key k : X.K )
   c += find( d , k );
  return( c == n );
  };
 auto none = [ & ]( auto & d ) {
  for( std::size_t i = 0 ; i < std::min< std::size_t >( n , 64 ) ; ++i )
   if( find( d , X.K[ i ] ) )
    return( false );
  return( true );
  };
 print( b , "insert random" , n , who ,
	checked(
	  make ,
	  [ & ]( auto & e ) {
	   for( Key k : X.K )
	    ins( e , k );
	   } ,
	  all , r , n ) );
 if( ordered )
  print( b , "insert sorted" , n , who ,
	 checked(
	   make ,
	   [ & ]( auto & e ) {
	    for( Key k : X.S )
	     ins( e , k );
	    } ,
	   all , r , n ) );
 {
  auto d = built();
  std::uint64_t got = 0;
  print( b , "find hit" , n , who ,
	 checked( []() { return( 0 ); } ,
		  [ & ]( int ) {
		   std::uint64_t s = 0;
		   for( Key k : X.H )
		    s += find( d , k );
		   got = s;
		   sink = sink + s;
		   } ,
		  [ & ]( int ) { return( got == n ); } , r , n ) );
  if constexpr( ! std::is_null_pointer_v< std::remove_cvref_t< L > > )
   print( b , "find(x) miss" , n , who ,
	  checked( []() { return( 0 ); } ,
		   [ & ]( int ) {
		    std::uint64_t s = 0;
		    for( Key k : X.Q )
		     s += std::uint64_t( low( d , k ) );
		    got = s;
		    sink = sink + s;
		    } ,
		   [ & ]( int ) { return( got == X.low ); } , r , n ) );
  }
 print( b , "remove random" , n , who ,
	checked(
	  built ,
	  [ & ]( auto & e ) {
	   for( Key k : X.H )
	    del( e , k );
	   } ,
	  none , r , n ) );
 if( ! ordered )
  return;
 print( b , "remove sorted" , n , who ,
	checked(
	  built ,
	  [ & ]( auto & e ) {
	   for( Key k : X.S )
	    del( e , k );
	   } ,
	  none , r , n ) );
 print( b , "remove sorted down" , n , who ,
	checked(
	  built ,
	  [ & ]( auto & e ) {
	   for( Key k : X.D )
	    del( e , k );
	   } ,
	  none , r , n ) );
 }

}  // end( namespace )

int main( int argc , char ** argv )
{
 const Options o( argc , argv , { 100000 , 1000000 } );
 for( std::size_t n : o.sizes ) {
  std::mt19937 g( o.seed );
  std::vector< Key > all;
  {
   const auto w = keys( 2 * n , o.seed );  // 31 bits, distinct
   std::set< Key > seen;
   for( std::uint64_t x : w ) {
    const Key k = Key( x & 0x7FFFFFFF );
    if( ( k > 0 ) && seen.insert( k ).second )
     all.push_back( k );
    }
   while( all.size() < 2 * n ) {
    const Key k = Key( g() & 0x7FFFFFFF );
    if( ( k > 0 ) && seen.insert( k ).second )
     all.push_back( k );
    }
   }
  Data X;
  X.K.assign( all.begin() , all.begin() + long( n ) );
  X.Q.assign( all.begin() + long( n ) , all.end() );
  X.H = X.K;
  std::shuffle( X.H.begin() , X.H.end() , std::mt19937_64( o.seed + 1 ) );
  X.S = X.K;
  std::sort( X.S.begin() , X.S.end() );
  X.D.assign( X.S.rbegin() , X.S.rend() );
  for( Key k : X.Q ) {
   const auto it = std::lower_bound( X.S.begin() , X.S.end() , k );
   X.low += it == X.S.end() ? 0 : std::uint64_t( *it );
   }
  const int r = o.runs;

  auto adsIns = []( auto & d , Key k ) { d.insert( k , k ); };
  auto adsFind = []( const auto & d , Key k ) {
   return( std::uint64_t( d.contains( k ) ) );
   };
  auto adsLow = []( const auto & d , Key k ) {
   const auto v = d.lowerBound( k );
   return( v ? v->first : Key( 0 ) );
   };
  auto adsDel = []( auto & d , Key k ) { d.remove( k ); };

  run(
    "std::set" , X , r , []() { return( std::set< Key >() ); } ,
    []( auto & d , Key k ) { d.insert( k ); } ,
    []( const auto & d , Key k ) { return( std::uint64_t( d.count( k ) ) ); } ,
    []( const auto & d , Key k ) {
     const auto it = d.lower_bound( k );
     return( it == d.end() ? Key( 0 ) : *it );
     } ,
    []( auto & d , Key k ) { d.erase( k ); } );
  run(
    "ADS::SkipList" , X , r ,
    []() { return( ADS::SkipList< Key , Key >() ); } ,
    adsIns , adsFind ,
    []( const auto & d , Key k ) {
     const auto it = d.lowerBound( k );
     return( it == d.end() ? Key( 0 ) : ( *it ).first );
     } ,
    adsDel );
  run(
    "ADS::ScapegoatTree" , X , r ,
    []() { return( ADS::ScapegoatTree< Key , Key >() ); } , adsIns , adsFind ,
    adsLow , adsDel );
  run(
    "ADS::ScapegoatTree sizes" , X , r ,
    []() { return( ADS::ScapegoatTree< Key , Key , true >() ); } , adsIns ,
    adsFind , adsLow , adsDel );
  run(
    "ADS::ScapegoatTree recompute" , X , r ,
    []() {
     using S = ADS::ScapegoatTree< Key , Key >;
     return( S( 1.5 , S::Sizes::RECOMPUTE ) );
     } ,
    adsIns , adsFind , adsLow , adsDel );
  run(
    "ADS::Treap" , X , r , []() { return( ADS::Treap< Key , Key >() ); } ,
    adsIns ,
    adsFind , adsLow , adsDel );
  run(
    "ADS::HashedTreap" , X , r ,
    []() { return( ADS::HashedTreap< Key , Key >() ); } , adsIns , adsFind ,
    adsLow , adsDel );
  run(
    "ADS::FingerTreap" , X , r ,
    []() { return( ADS::FingerTreap< Key , Key >() ); } , adsIns , adsFind ,
    adsLow , adsDel );
  run(
    "ADS::RandomizedSearchTree" , X , r ,
    []() { return( ADS::RandomizedSearchTree< Key , Key >() ); } , adsIns ,
    adsFind , adsLow , adsDel );
  run(
    "ADS::LeftLeaningRedBlackTree" , X , r ,
    []() { return( ADS::LeftLeaningRedBlackTree< Key , Key >() ); } , adsIns ,
    adsFind , adsLow , adsDel );
  run(
    "ADS::WeightRebuildTree" , X , r ,
    []() { return( ADS::WeightRebuildTree< Key , Key >() ); } , adsIns ,
    adsFind ,
    adsLow , adsDel );
  run(
    "ADS::CountdownTree" , X , r ,
    []() { return( ADS::CountdownTree< Key , Key >() ); } , adsIns , adsFind ,
    adsLow , adsDel );
  run(
    "ADS::DynamiteTree" , X , r ,
    []() { return( ADS::DynamiteTree< Key , Key >() ); } , adsIns , adsFind ,
    adsLow , adsDel );
  run(
    "ADS::BinarySearchTree" , X , r ,
    []() { return( ADS::BinarySearchTree< Key , Key >() ); } , adsIns ,
    adsFind ,
    adsLow , adsDel , false );
  run(
    "ADS::RedBlackTree" , X , r ,
    []() { return( ADS::RedBlackTree< Key , Key >() ); } , adsIns , adsFind ,
    adsLow , adsDel );
  run(
    "ADS::AVLTree" , X , r , []() { return( ADS::AVLTree< Key , Key >() ); } ,
    adsIns , adsFind , adsLow , adsDel );
  // the tries, on the keys as words of 32 bits
  using U = std::uint32_t;
  auto trieIns = []( auto & d , Key k ) { d.insert( U( k ) ); };
  auto trieFind = []( const auto & d , Key k ) {
   return( std::uint64_t( d.contains( U( k ) ) ) );
   };
  auto trieLow = []( const auto & d , Key k ) {
   const U * v = d.lowerBound( U( k ) );
   return( v ? Key( *v ) : Key( 0 ) );
   };
  auto trieDel = []( auto & d , Key k ) { d.remove( U( k ) ); };
  run(
    "ADS::BinaryTrie" , X , r , []() { return( ADS::BinaryTrie< U >() ); } ,
    trieIns , trieFind , trieLow , trieDel );
  run(
    "ADS::XFastTrie" , X , r , []() { return( ADS::XFastTrie< U >() ); } ,
    trieIns , trieFind , trieLow , trieDel );
  run(
    "ADS::YFastTrie" , X , r ,
    [ &o ]() { return( ADS::YFastTrie< U >( o.seed ) ); } , trieIns ,
    trieFind ,
    trieLow , trieDel );
  run(
    "ADS::BTree" , X , r , []() { return( ADS::BTree< Key , Key >( 16 ) ); } ,
    adsIns , adsFind , adsLow , adsDel );
  run(
    "ADS::BlockBTree" , X , r ,
    []() { return( ADS::BlockBTree< Key >( 16 ) ); } ,
    []( auto & d , Key k ) { d.insert( k ); } , adsFind ,
    []( const auto & d , Key k ) {
     const auto v = d.lowerBound( k );
     return( v ? *v : Key( 0 ) );
     } ,
    adsDel );
#if defined( ADS_HAS_ODS )
  auto odsIns = []( auto & d , Key k ) { d->add( k ); };
  auto odsFind = []( const auto & d , Key k ) {
   return( std::uint64_t( d->find( k ) == k ) );
   };
  auto odsLow = []( const auto & d , Key k ) { return( d->find( k ) ); };
  auto odsDel = []( auto & d , Key k ) { d->remove( k ); };
  run(
    "ods::SkiplistSSet" , X , r ,
    []() { return( std::make_unique< ods::SkiplistSSet< Key > >() ); } ,
    odsIns , odsFind , odsLow , odsDel );
  run(
    "ods::ScapegoatTree1" , X , r ,
    []() { return( std::make_unique< ods::ScapegoatTree1< Key > >() ); } ,
    odsIns , odsFind , odsLow , odsDel );
  run(
    "ods::Treap1" , X , r ,
    []() { return( std::make_unique< ods::Treap1< Key > >() ); } , odsIns ,
    odsFind , odsLow , odsDel );
  run(
    "ods::RedBlackTree1" , X , r ,
    []() { return( std::make_unique< ods::RedBlackTree1< Key > >() ); } ,
    odsIns , odsFind , odsLow , odsDel );
  run(
    "ods::BinarySearchTree1" , X , r ,
    []() { return( std::make_unique< ods::BinarySearchTree1< Key > >() ); } ,
    odsIns , odsFind , odsLow , odsDel , false );
  run(
    "ods::BinaryTrie1" , X , r ,
    []() { return( std::make_unique< ods::BinaryTrie1< Key > >() ); } ,
    odsIns ,
    odsFind , odsLow , odsDel );
  run(
    "ods::XFastTrie1" , X , r ,
    []() { return( std::make_unique< ods::XFastTrie1< Key > >() ); } , odsIns ,
    odsFind , odsLow , odsDel );
  run(
    "ods::YFastTrie" , X , r ,
    []() { return( std::make_unique< ods::YFastTrie< Key > >() ); } , odsIns ,
    odsFind , odsLow , odsDel );
  run(
    "ods::BTree" , X , r ,
    []() { return( std::make_unique< ods::BTree< Key > >( 32 ) ); } , odsIns ,
    odsFind , odsLow , odsDel );
#endif
  }
 return( 0 );
 }

/*--------------------------------------------------------------------------*/
/*-------------------------- End File ssets.cpp ----------------------------*/
/*--------------------------------------------------------------------------*/
