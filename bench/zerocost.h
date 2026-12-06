/*--------------------------------------------------------------------------*/
/*----------------------------- File zerocost.h ----------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * The variants of the check of zero cost [see zerocost.py], shared by its two
 * translation units, zerocost.cpp (counted by callgrind) and zerocost_asm.cpp
 * (disassembled): the same change of a structure written on the plain
 * structure and on the structure that tells its changes, with nobody
 * listening, with a static observer that does not want the kind of the change,
 * with a static observer that counts the decreases, and with a dynamic subject
 * to which nobody is attached. The structures are ArrayGraph (`setWeight()`),
 * ListGraph (`insertEdge()` of an edge that is there, i.e., a change of
 * weight, and `insertEdge()` followed by `deleteEdge()`), an array of keys
 * written on the subject policies of Modification.h with the pattern of the
 * mutators of the library, ArrayGraph, ListGraph and StaticGraph telling
 * their changes themselves, with a static observer that wants none of them,
 * against the same graphs with `NoObservers`, GridGraph (`setCost()`), whose
 * plain variant is the
 * grid with `NoObservers`, since the grid had no change before its subject,
 * ObservableArray (`set()`) against a plain vector, IndexedDaryHeap
 * (`update()`, `pop()` and `push()`), whose plain variant is the heap with
 * `NoObservers`, and JoinTree (`insert()` of a new key and its `remove()`,
 * `insert()` of a key that is there, `assign()`), whose variant none is the
 * tree of the default policy, and the ObservableArray as the inner block of an
 * outer structure (`set()` through `Relay`), against the plain vector, with an
 * outer structure that has no observers, one whose static observer wants none
 * of the events of the array, one whose dynamic subject declares none of them,
 * one whose static observer counts the decreases, and one whose dynamic
 * subject has nobody attached, and a step of an algorithm that tells it (an
 * event at each call, as the expansions of a search) with no observer and with
 * `Static<>`, against the step with no event. The variants on the subject
 * policies exist only when Modification.h does, and those of the heap, of the
 * array and of the tree only when their headers have them: with `ZC_BEFORE`
 * (the build on the headers of an older revision, see the option --before of
 * zerocost.py) only the heap and the tree with no observer, and only the
 * operations of that revision. The allocation paths of Arena and ObjectPool,
 * with and without their epochs, are counted by zerocost.cpp alone.
 *
 * \author Donato Meoli \n
 *         Dipartimento di Informatica \n
 *         Università di Pisa \n
 *
 * \copyright &copy; by Donato Meoli
 */

#ifndef __ZEROCOST_H
 #define __ZEROCOST_H

/*--------------------------------------------------------------------------*/
/*-------------------------------- INCLUDES --------------------------------*/
/*--------------------------------------------------------------------------*/

#ifndef ADS_CONTRACTS
 #define ADS_CONTRACTS 0
#endif

#include "ADS/graph/ArrayGraph.h"
#include "ADS/graph/GridGraph.h"
#include "ADS/graph/ListGraph.h"
#include "ADS/graph/Observable.h"
#include "ADS/graph/StaticGraph.h"
#include "ADS/memory/Arena.h"
#include "ADS/memory/ObjectPool.h"
#include "ADS/tree/JoinTree.h"

#if __has_include( "ADS/Modification.h" )
 #include "ADS/Modification.h"
 #define ZC_POLICIES 1
#endif

#include "ADS/dictionary/DenseHashMap.h"
#include "ADS/dictionary/FlatHashTable.h"
#include "ADS/dictionary/PointerTable.h"
#include "ADS/intractable/BranchAndBound.h"
#include "ADS/mfset/UnionFind.h"
#include "ADS/priority/BucketQueue.h"
#include "ADS/priority/DialQueue.h"
#include "ADS/priority/IndexedDaryHeap.h"
#include "ADS/priority/RadixHeap.h"
#include "ADS/tree/BTree.h"
#include "ADS/tree/BTreeMap.h"
#include "ADS/tree/LinkCutTree.h"

#if defined( ZC_POLICIES ) && ! defined( ZC_BEFORE ) &&                       \
  __has_include( "ADS/sequence/ObservableArray.h" )
 #include "ADS/sequence/ObservableArray.h"
 #define ZC_EMITTERS 1
#endif

#include <cstddef>
#include <cstdint>
#include <span>
#include <type_traits>
#include <utility>
#include <vector>

namespace zc
{

/// the heap of the check: with `NoObservers`, or the heap of the tree before
using Heap = ADS::IndexedDaryHeap< int >;

/// the structures whose events came later, by their default types, the
/// same on the headers before them [see zerocost_asm.cpp]
using Radix = ADS::RadixHeap< int >;
using Dial = ADS::DialQueue< int >;
using Bucket = ADS::BucketQueue< int >;
using BT = ADS::BTree< int , long long >;
using DMap = ADS::DenseHashMap< int , long long >;
using BTM = ADS::BTreeMap< int , long long >;
using FHT = ADS::FlatHashTable< int , long long >;
using LCT = ADS::LinkCutTree<>;

/// a node of a search, for PointerTable
struct ZNode
{
 std::uint64_t state;  ///< its state, the key
 };
using PTable = ADS::PointerTable< ZNode >;

using AG = ADS::ArrayGraph< long long >;
using LG = ADS::ListGraph< long long >;
using Ev = ADS::GraphEvent< long long >;

/// the tree of the workloads of JoinTree, of the default policy
using JT = ADS::JoinTree< int , long long , ADS::AVLBalance ,
			  ADS::SumAugmentation< long long > >;

/*--------------------------------------------------------------------------*/
/*--------------------- THE OBSERVERS OF Observable.h ----------------------*/
/*--------------------------------------------------------------------------*/

/// an observer of the insertions of nodes only, the kind that no change of
/// the check makes
struct LegacyExcluding
{
 long long n = 0;
 [[nodiscard]] unsigned mask( void ) const {
  return( ADS::GraphEvents::NODE_INSERT );
  }
 void notify( const Ev & ) { ++n; }
 void notify( std::span< const Ev > s ) { n += ( long long )( s.size() ); }
 };

#ifdef ZC_POLICIES

/*--------------------------------------------------------------------------*/
/*---------------------- THE OBSERVERS OF THE POLICIES ---------------------*/
/*--------------------------------------------------------------------------*/

/// an observer of the insertions of nodes only
struct Excluding
{
 long long n = 0;
 void on( const ADS::NodeInserted & ) { ++n; }
 };

/// an observer that counts the weights that decrease
struct CountDecreases
{
 long long n = 0;
 void on( const ADS::WeightChanged< long long > & e ) {
  n += ( e.to < e.from ) ? 1 : 0;
  }
 };

/// the change of a key of the array
using KeySet = ADS::mod::KeyChanged< std::size_t , int >;

/// an observer of the array that wants no change of key
struct KeyExcluding
{
 long long n = 0;
 void on( const ADS::mod::Cleared & ) noexcept { ++n; }
 };

/// an observer of the array that counts the keys that decrease
struct KeyCountDecreases
{
 long long n = 0;
 void on( const KeySet & e ) { n += ( e.to < e.from ) ? 1 : 0; }
 };

/*--------------------------------------------------------------------------*/
/*---------------------------- THE ARRAY OF KEYS ---------------------------*/
/*--------------------------------------------------------------------------*/

/// an array of keys that tells its changes through the subject policy
/// `Policy`, written as a structure of the library writes its mutators
template< class Policy >
class KeyArray
{
 public:
 using modifications = ADS::mod::list< KeySet , ADS::mod::Cleared >;
 using Subject = typename Policy::template bind< modifications >;

 template< class... O >
 explicit KeyArray( std::size_t n , O &... o ) : f_k( n ) , f_sub( o... ) { }

 /// the key of h set to k
 void set( std::size_t h , int k ) {
  if constexpr( Subject::template listened< KeySet > ) {
   if( f_sub.template live< KeySet >() ) [[unlikely]] {
    if constexpr( Subject::dynamic )
     setCold( h , k );
    else
     setEmit( h , k );
    return;
    }
   }
  f_k[ h ] = k;
  }

 /// the key of h
 [[nodiscard]] int get( std::size_t h ) const { return( f_k[ h ] ); }

 /// the subject
 Subject & subject( void ) { return( f_sub ); }

 private:
 void setEmit( std::size_t h , int k ) {
  const int old = f_k[ h ];
  f_k[ h ] = k;
  f_sub.emit( KeySet{ h , old , k } );
  }

 ADS_COLD_PATH void setCold( std::size_t h , int k ) { setEmit( h , k ); }

 std::vector< int > f_k;
 ADS_NO_UNIQUE_ADDRESS Subject f_sub;
 };

static_assert( sizeof( KeyArray< ADS::NoObservers > ) ==
	       sizeof( std::vector< int > ) );

/// the array of keys above with its subject held by a SubjectMember, as a
/// structure that is copied holds it: the tests of wants() and tell()
/// instead of those of listened, live() and emit()
template< class Policy >
class MemberArray
{
 public:
 using modifications = ADS::mod::list< KeySet , ADS::mod::Cleared >;

 explicit MemberArray( std::size_t n ) : f_k( n ) { }

 /// the key of h set to k
 void set( std::size_t h , int k ) {
  if( f_s.template wants< KeySet >() ) [[unlikely]]
   f_s.tell( KeySet{ h , f_k[ h ] , k } );
  f_k[ h ] = k;
  }

 /// the holder of the subject
 ADS::mod::SubjectMember< Policy , modifications > & member( void ) {
  return( f_s );
  }

 private:
 std::vector< int > f_k;
 ADS_NO_UNIQUE_ADDRESS ADS::mod::SubjectMember< Policy , modifications > f_s;
 };

static_assert( sizeof( MemberArray< ADS::NoObservers > ) ==
	       sizeof( std::vector< int > ) );

/*--------------------------------------------------------------------------*/
/*------------------------------- THE GRID ---------------------------------*/
/*--------------------------------------------------------------------------*/

/// the change of the cost of a cell of the grid
using CellSet = ADS::mod::Changed< ADS::mod::Value , int , int >;

/// the grid with the subject policy `Policy`
template< class Policy >
using Grid = ADS::GridGraph< int , int , Policy >;

/// an observer of the grid that counts the costs that decrease
struct GridCountDecreases
{
 long long n = 0;
 void on( const CellSet & e ) { n += ( e.to < e.from ) ? 1 : 0; }
 };

#endif

#ifdef ZC_EMITTERS

/*--------------------------------------------------------------------------*/
/*--------------------- THE OBSERVERS OF THE EMITTERS ----------------------*/
/*--------------------------------------------------------------------------*/

/// an observer of the heap that wants only its clearing
struct HeapExcluding
{
 long long n = 0;
 void on( const ADS::mod::Cleared & ) noexcept { ++n; }
 };

/// the maps of the check with an observer that wants only their clearing,
/// so that an insertion and a removal must be the code of the default map
using BTMExcl =
  ADS::BTreeMap< int , long long , std::less< int > , 512 , false ,
		 ADS::HugePageAllocator< std::pair< const int , long long > > ,
		 ADS::Static< HeapExcluding > >;
using FHTExcl =
  ADS::FlatHashTable< int , long long , ADS::DefaultHash< int > ,
		      std::equal_to< int > ,
		      std::allocator< std::pair< const int , long long > > ,
		      ADS::Static< HeapExcluding > >;

/// the graphs of the check that tell their changes themselves, with a
/// static observer that wants only the insertions of the nodes, which no
/// change of a weight and no insertion of an edge tells, so that these must
/// be the code of the graph with no observer
using AGExcl = ADS::ArrayGraph< long long , ADS::Static< Excluding > >;
using LGExcl =
  ADS::ListGraph< long long , std::monostate , ADS::Static< Excluding > >;
using SG = ADS::StaticGraph< long long >;
using SGExcl = ADS::StaticGraph< long long , ADS::ArcLayout::Separate ,
				 ADS::Static< Excluding > >;

/// an observer of the heap that counts the keys that decrease
struct HeapCountDecreases
{
 long long n = 0;
 void on( const ADS::mod::KeyChanged< int , int > & e ) {
  n += ( e.to < e.from ) ? 1 : 0;
  }
 };

/// the array of the check
template< class Policy >
using OArray = ADS::ObservableArray< int , Policy >;

/// an observer of the array that wants only its clearing
struct ArrayExcluding
{
 long long n = 0;
 void on( const ADS::mod::Cleared & ) noexcept { ++n; }
 };

/// an observer of the array that counts the values that decrease
struct ArrayCountDecreases
{
 long long n = 0;
 void on( const ADS::mod::Assigned< std::size_t , int > & e ) {
  n += ( e.to < e.from ) ? 1 : 0;
  }
 };

/// the tag of the array of the check as the inner block of an outer
/// structure [see `ADS::Relay`]
struct ZCells
{ };

/// the event of the outer structure itself
using OuterOwn = ADS::mod::Changed< ADS::mod::Cost , int , long long >;

/// the events of an outer structure that owns the array: its own event and
/// those of the array
using OuterEvents = ADS::mod::concat_t<
  ADS::mod::list< OuterOwn > ,
  ADS::mod::inner_t< ZCells , OArray< ADS::NoObservers >::modifications > >;

/// the subject of the outer structure of the policy P
template< class P >
using Outer = typename P::template bind< OuterEvents >;

/// the subject of an outer structure of the policy P that declares no
/// event of the array
template< class P >
using OuterAlone = typename P::template bind< ADS::mod::list< OuterOwn > >;

/// an observer of the outer structure that wants its own event alone
struct OuterExcluding
{
 long long n = 0;
 void on( const OuterOwn & ) { ++n; }
 };

/// an observer of the outer structure that counts the values of the array
/// that decrease
struct OuterCountDecreases
{
 long long n = 0;
 void on(
   const ADS::mod::Inner< ZCells , ADS::mod::Assigned< std::size_t , int > > &
     x ) {
  n += ( x.e.to < x.e.from ) ? 1 : 0;
  }
 };

/// the array of the check as the inner block of an outer structure whose
/// subject is S
template< class S >
using RArray = OArray< ADS::Relay< S , ZCells > >;

static_assert( sizeof( OArray< ADS::NoObservers > ) ==
	       sizeof( std::vector< int > ) );
// a relay to which the outer structure does not listen is empty, and the
// array has the layout of the plain one
static_assert(
  std::is_empty_v< RArray< Outer< ADS::NoObservers > >::Subject > &&
  std::is_empty_v<
    RArray< Outer< ADS::Static< OuterExcluding > > >::Subject > &&
  std::is_empty_v< RArray< OuterAlone< ADS::Dynamic<> > >::Subject > );
/// an event of an algorithm at each of its steps, as a search tells each
/// of its expansions to a monitor
struct ZStep
{
 int u;        ///< the node
 long long g;  ///< its cost
 };

/// an algorithm that tells each of its steps through the subject of the
/// policy P
template< class P >
struct Stepper
{
 long long s = 0;  ///< what the steps add up
 ADS_NO_UNIQUE_ADDRESS ADS::mod::SubjectMember< P , ADS::mod::list< ZStep > >
   sub;  ///< the subject
 void step( int u , long long g ) {
  s += g;
  sub.now( ZStep{ u , g } );
  }
 };

/// a monitor of the steps, which adds up their costs
struct ZMonitor
{
 long long n = 0;
 void on( const ZStep & e ) { n += e.g; }
 };

/// the algorithm that calls its monitor by hand, the reference of the
/// immediate path with one static observer
struct DirectStepper
{
 long long s = 0;  ///< what the steps add up
 ZMonitor * m;     ///< the monitor
 void step( int u , long long g ) {
  s += g;
  m->on( ZStep{ u , g } );
  }
 };

/// the algorithm with no event
struct PlainStepper
{
 long long s = 0;  ///< what the steps add up
 void step( int , long long g ) { s += g; }
 };

static_assert(
  std::is_empty_v<
    ADS::mod::SubjectMember< ADS::NoObservers , ADS::mod::list< ZStep > > > &&
  std::is_empty_v<
    ADS::mod::SubjectMember< ADS::Static<> , ADS::mod::list< ZStep > > > );
static_assert( sizeof( RArray< Outer< ADS::NoObservers > > ) ==
	       sizeof( std::vector< int > ) );
static_assert( sizeof( Heap ) == 2 * sizeof( std::vector< int > ) );

#ifndef ZC_BEFORE

/*--------------------------------------------------------------------------*/
/*------------------------------ THE JoinTree ------------------------------*/
/*--------------------------------------------------------------------------*/

/// an observer of the tree that wants none of the events of the workloads
struct TreeExcluding
{
 long long n = 0;
 void on( const ADS::mod::Cleared & ) noexcept { ++n; }
 };

/// an observer of the tree that counts the values that decrease
struct TreeCountDecreases
{
 long long n = 0;
 void on( const JT::Assigned & e ) { n += ( e.to < e.from ) ? 1 : 0; }
 };

/// the tree of the policy P
template< class P >
using JTP = ADS::JoinTree< int , long long , ADS::AVLBalance ,
			   ADS::SumAugmentation< long long > , P >;

/// with no observer, the root and the generator of the priorities alone
static_assert( sizeof( JT ) == sizeof( void * ) + sizeof( std::uint64_t ) );

#endif

#endif

}  // end( namespace zc )

#endif /* zerocost.h included */

/*--------------------------------------------------------------------------*/
/*--------------------------- End File zerocost.h --------------------------*/
/*--------------------------------------------------------------------------*/
