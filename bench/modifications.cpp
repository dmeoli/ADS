/*--------------------------------------------------------------------------*/
/*------------------------- File modifications.cpp -------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * The benchmark of the typed modifications themselves [see Modification.h]:
 * the time of one change of a structure that tells its changes, by the
 * subject policy and by the observers attached, against the change of the
 * plain structure, so that the cost of the events is known both when nobody
 * listens and when somebody does. Four structures, each on n items and n
 * changes of random handles ("random") or of handles among the first 64
 * ("hot", whose changes a batch coalesces into at most 64 events):
 *
 * - modifications graph, setWeight() of a random edge of G( n , 4 n ),
 *   oriented, to a random weight, on the ListGraph alone ("plain", the code
 *   that the wrapper runs when nobody listens) and on ObservedGraph;
 * - modifications array, set() of a random index of ObservableArray, against
 *   the store into a std::vector ("plain");
 * - modifications heap, decrease() of the key of a random id of the
 *   IndexedDaryHeap of n ids, by a random amount;
 * - modifications dictionary, the removal of a random key of the
 *   DenseHashMap of n keys alternated with the insertion of a new one, on the
 *   case "insert-erase";
 * - modifications channel, n changes of three ObservableArrays with one
 *   observer attached to all of them (with group hooks), the change j to
 *   the array j mod 3, in groups of 256: under a batch on each array ("3
 *   batches 256", three groups per observer) and under one channel over
 *   the three ("channel 256", one group);
 * - modifications relay, set() of n random indices of an ObservableArray
 *   that is the inner block of an outer structure [see `Relay`], one
 *   change at a time: the array alone with no observer ("NoObservers") and
 *   with one static observer ("Static 1"), the outer structure whose static
 *   observer wants none of the events of the array ("Relay off", the code
 *   of the plain array), whose static observer adds up the values ("Relay
 *   Static 1"), the same at the depth two through a bare middle block
 *   ("Relay depth 2 Static 1"), and with one observer attached at run time
 *   to the array alone ("Dynamic 1") and to the outer structure ("Relay
 *   Dynamic 1"), the last two also in batches of 256; on the case "rows",
 *   set() of n random values of a grid of 64 rows, each an inner block with
 *   an observer of its own, attached to its row ("Relay per block 64",
 *   each change told to the observer of its row alone) or to the grid
 *   through UnwrapAt, each change told to the 64 of them ("Relay UnwrapAt
 *   64");
 * - modifications steps, n calls of a step of an algorithm that tells each
 *   (an event per call, as the expansions of a search told to a monitor),
 *   with no observer ("NoObservers", "Static<>"), whose code must be that
 *   of the step with no event ("plain"), and with one static observer
 *   ("Static 1");
 * - modifications mirror, with abLEMON (ADS_WITH_LEMON), setWeight() of n
 *   random edges of the graph of "modifications graph" that a LemonMirror
 *   keeps in step with a lemon::ListDigraph, each change a search of the
 *   arc in its table: the mirror as the static observer ("Static mirror")
 *   and attached at run time, one change at a time ("Dynamic mirror") and
 *   in batches of 256 ("Dynamic mirror batch 256");
 *
 * the first four each on the variants "NoObservers" (the default policy,
 * which must take the time of the plain structure, a check of the claim
 * that a change nobody listens to costs nothing), "Static 1" (one observer
 * called directly), "Dynamic 0", "Dynamic 1" and "Dynamic 4" (none, one and
 * four observers attached at run time), "Dynamic 1 batch 16" and "Dynamic 1
 * batch 256" (the changes in batches of 16 and of 256, each sent coalesced
 * at its close) and "Dynamic 1 quiet" (all the changes under one mute,
 * which ends with Rebuilt, or with nothing for the graph, whose events have
 * no Rebuilt); the observers add up what they are told. The cells are in
 * nanoseconds per change, the building of the structure and of its items
 * not timed. The heap and the dictionary have no plain structure other than
 * their own code with NoObservers. Each structure runs only if
 * ADS_BENCH_WHO names it, or with no such variable [see Bench.h]; the first
 * structure of each cell is run twice, the second time as "A/A". The
 * contracts are off.
 *
 *   modifications [ -r runs ] [ -s seed ] n1 n2 ...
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

#include "ADS/Modification.h"
#include "ADS/dictionary/DenseHashMap.h"
#include "ADS/graph/ListGraph.h"
#include "ADS/graph/Observable.h"
#include "ADS/priority/IndexedDaryHeap.h"
#include "ADS/sequence/ObservableArray.h"

#if defined( ADS_WITH_LEMON ) && __has_include( <lemon/list_graph.h> )
 #include "ADS/interop/lemon/Observers.h"
 #define ADS_BENCH_MIRROR 1
#endif

#include <algorithm>
#include <array>
#include <cstdint>
#include <functional>
#include <memory>
#include <random>
#include <string>
#include <tuple>
#include <type_traits>
#include <unordered_set>
#include <utility>
#include <variant>
#include <vector>

using namespace ADS;
using ADS::bench::Options;

namespace
{

using LG = ListGraph< long long >;
using Key = std::uint64_t;

/*--------------------------------------------------------------------------*/
/*------------------------------ THE OBSERVERS -----------------------------*/
/*--------------------------------------------------------------------------*/

/// an observer of the weights of a graph, which adds them up
struct GraphSum
{
 std::uint64_t h = 0;
 void on( const WeightChanged< long long > & e ) {
  h += std::uint64_t( e.to );
  }
 };

/// an observer of the values of an array, which adds them up
struct ArraySum
{
 std::uint64_t h = 0;
 void on( const mod::Assigned< std::size_t , long long > & e ) {
  h += std::uint64_t( e.to );
  }
 void on( const mod::Rebuilt & ) noexcept { ++h; }
 };

/// an observer of the keys of a heap, which adds them up
struct HeapSum
{
 std::uint64_t h = 0;
 void on( const mod::KeyChanged< int , long long > & e ) {
  h += std::uint64_t( e.to );
  }
 void on( const mod::Rebuilt & ) noexcept { ++h; }
 };

/// an observer of the keys of a dictionary, which adds them up
struct DictSum
{
 std::uint64_t h = 0;
 void on( const mod::Inserted< Key , Key , Key > & e ) { h += e.key; }
 void on( const mod::Erased< Key , Key , Key > & e ) noexcept { h -= e.key; }
 void on( const mod::Rebuilt & ) noexcept { ++h; }
 };

/*--------------------------------------------------------------------------*/
/*------------------------------ THE VARIANTS ------------------------------*/
/*--------------------------------------------------------------------------*/

/// a variant: the policy, the observers attached, the batches or the mute
enum class Var { NONE , STATIC , DYN0 , DYN1 , DYN4 , BATCH16 , BATCH256 ,
		 QUIET };

/// the variants, by their labels, in the order of the cells
const std::vector< std::pair< Var , std::string > > VARS = {
 { Var::NONE , "NoObservers" } ,
 { Var::STATIC , "Static 1" } ,
 { Var::DYN0 , "Dynamic 0" } ,
 { Var::DYN1 , "Dynamic 1" } ,
 { Var::DYN4 , "Dynamic 4" } ,
 { Var::BATCH16 , "Dynamic 1 batch 16" } ,
 { Var::BATCH256 , "Dynamic 1 batch 256" } ,
 { Var::QUIET , "Dynamic 1 quiet" }
 };

/// the observers attached at run time in the variant v
int attachedIn( Var v )
{
 return(
   v == Var::DYN4 ? 4
   : ( ( v == Var::NONE ) || ( v == Var::STATIC ) || ( v == Var::DYN0 ) )
     ? 0
     : 1 );
 }

/// whether P is a static policy
template< class P >
inline constexpr bool isStatic = false;

template< class... O >
inline constexpr bool isStatic< Static< O... > > = true;

/// f( std::type_identity< P >() ), P the policy of the variant v, the
/// observer O for the static one
template< class O , class F >
double byPolicy( Var v , F && f )
{
 if( v == Var::NONE )
  return( f( std::type_identity< NoObservers >() ) );
 if( v == Var::STATIC )
  return( f( std::type_identity< Static< O > >() ) );
 return( f( std::type_identity< Dynamic<> >() ) );
 }

/// a structure S, the observers O that it may tell and what it needs to
/// live (the graph that a wrapper changes): the first observer given to a
/// static policy, the first k attached to a dynamic one; the observers come
/// before the structure, so that they outlive it
template< class S , class O , class B = std::monostate >
struct Held
{
 B base;                  ///< what the structure needs
 std::array< O , 4 > o{};  ///< the observers
 S s;                     ///< the structure

 template< class Make >
 Held( B b , Make && make , int k )
     : base( std::move( b ) ) , s( make( base , o[ 0 ] ) ) {
  if constexpr( S::Subject::dynamic )
   for( int i = 0 ; i < k ; ++i )
    s.attach( o[ std::size_t( i ) ] );
  }

 /// what the observers were told
 [[nodiscard]] std::uint64_t sum( void ) const {
  std::uint64_t x = 0;
  for( const auto & y : o )
   x += y.h;
  return( x );
  }
 };

/// a mute of \f$ s \f$, with Rebuilt at its end when \f$ s \f$ has it
template< class S >
auto mute( S & s )
{
 if constexpr( mod::contains_v< mod::Rebuilt , typename S::modifications > )
  return( ADS::quiet( s ) );
 else
  return( ADS::quiet( s , ADS::no_rebuild ) );
 }

/// the time of the changes mutate( s , j ), j in [ 0 , ops ), of the
/// structure that prepare() gives, on the variant v: in batches, under a
/// mute or one at a time, in nanoseconds per change
template< class P , class M >
double pass( P && prepare , M && mutate , Var v , int r , std::size_t ops )
{
 return( ADS::bench::median(
   prepare ,
   [ & ]( auto & h ) {
    auto & s = h->s;
    using S = std::remove_reference_t< decltype( s ) >;
    if constexpr( S::Subject::dynamic ) {
     if( ( v == Var::BATCH16 ) || ( v == Var::BATCH256 ) ) {
      const std::size_t b = v == Var::BATCH16 ? 16 : 256;
      for( std::size_t i = 0 ; i < ops ; i += b ) {
       auto B = ADS::batch( s );
       for( std::size_t j = i ; j < std::min( ops , i + b ) ; ++j )
	mutate( s , j );
       }
      ADS::bench::sink = h->sum();
      return;
      }
     if( v == Var::QUIET ) {
      {
       auto q = mute( s );
       for( std::size_t j = 0 ; j < ops ; ++j )
	mutate( s , j );
       }
      ADS::bench::sink = h->sum();
      return;
      }
     }
    for( std::size_t j = 0 ; j < ops ; ++j )
     mutate( s , j );
    ADS::bench::sink = h->sum();
    } ,
   r , ops ) );
 }

/// the cells of a structure on a case: plain() the plain structure first,
/// if there is one, then run( v ) on each variant v; the first one twice,
/// the second time as "A/A"
template< class Plain , class Run >
void cells( const char * bench , const char * c , std::size_t n ,
	    bool hasPlain ,
	    Plain && plain , Run && run )
{
 std::vector< std::pair< int , std::string > > L;  // -1 the plain one
 if( hasPlain )
  L.emplace_back( -1 , "plain" );
 for( std::size_t i = 0 ; i < VARS.size() ; ++i )
  L.emplace_back( int( i ) , VARS[ i ].second );
 for( std::size_t i = 0 ; i < L.size() ; ++i )
  for( int twice = 0 ; twice < ( i == 0 ? 2 : 1 ) ; ++twice ) {
   const std::string who = L[ i ].second + ( twice ? " A/A" : "" );
   if( ADS::bench::skip( who ) )
    continue;
   const double ns = L[ i ].first < 0
		       ? plain()
		       : run( VARS[ std::size_t( L[ i ].first ) ].first );
   ADS::bench::print( bench , c , n , who , ns );
   }
 }

/// n handles in [ 0 , range ), at random, or among the first 64 if hot
std::vector< std::size_t > handles( std::size_t n , std::size_t range ,
				    bool hot ,
				    unsigned seed )
{
 std::mt19937_64 g( seed );
 const std::size_t w = hot ? std::min< std::size_t >( range , 64 ) : range;
 std::vector< std::size_t > H( n );
 for( auto & h : H )
  h = std::size_t( g() % w );
 return( H );
 }

/*--------------------------------------------------------------------------*/
/*------------------------------ THE STRUCTURES ----------------------------*/
/*--------------------------------------------------------------------------*/

/// the edges ( u , v , w ) of G( n , 4 n ), oriented, no loop, no
/// repetition
std::vector< std::tuple< int , int , long long > > gnm( int n , unsigned seed )
{
 std::mt19937_64 g( seed );
 std::unordered_set< std::uint64_t > seen;
 std::vector< std::tuple< int , int , long long > > E;
 while( int( E.size() ) < 4 * n ) {
  const int u = int( g() % std::uint64_t( n ) ) ,
	    v = int( g() % std::uint64_t( n ) );
  if( ( u == v ) ||
      ! seen.insert( std::uint64_t( u ) << 32 | std::uint64_t( v ) ).second )
   continue;
  E.emplace_back( u , v , 1 + static_cast< long long >( g() % 1000 ) );
  }
 return( E );
 }

/// the cells of the graph: setWeight() of n random edges
void graph( std::size_t n , int r , unsigned seed )
{
 const auto E = gnm( int( n ) , seed );
 LG g0( int( n ) , true );
 for( const auto & [ u , v , w ] : E )
  g0.insertEdge( u , v , w );
 std::mt19937_64 g( seed + 1 );
 std::vector< long long > X( n );
 for( auto & x : X )
  x = 1 + static_cast< long long >( g() % 1000 );
 for( const bool hot : { false , true } ) {
  const auto H = handles( n , E.size() , hot , seed + 2 );
  auto mutate = [ & ]( auto & s , std::size_t j ) {
   const auto & [ u , v , w0 ] = E[ H[ j ] ];
   ( void )w0;
   ( void )s.setWeight( u , v , X[ j ] );
   };
  cells(
    "modifications graph" , hot ? "hot" : "random" , n , true ,
    [ & ]( void ) {
     return( ADS::bench::median(
       [ & ]( void ) { return( std::make_unique< LG >( g0 ) ); } ,
       [ & ]( auto & p ) {
	for( std::size_t j = 0 ; j < n ; ++j ) {
	 // the code of ObservedGraph::setWeight() when nobody listens
	 const auto & [ u , v , w0 ] = E[ H[ j ] ];
	 ( void )w0;
	 if( p->weight( u , v ) )
	  p->insertEdge( u , v , X[ j ] );
	 }
	ADS::bench::sink = std::uint64_t( p->n() );
        } ,
       r , n ) );
     } ,
    [ & ]( Var v ) {
     return( byPolicy< GraphSum >( v , [ & ]( auto t ) {
      using P = typename decltype( t )::type;
      using S = ObservedGraph< LG , P >;
      using Hd = Held< S , GraphSum , LG >;
      return( pass(
	[ & ]( void ) {
	 return( std::make_unique< Hd >(
	   g0 ,
	   []( LG & b , GraphSum & o ) {
	    if constexpr( isStatic< P > )
	     return( S( b , o ) );
	    else {
	     ( void )o;
	     return( S( b ) );
	     }
	    } ,
	   attachedIn( v ) ) );
	 } ,
	mutate , v , r , n ) );
      } ) );
     } );
  }
 }

/// the cells of the array: set() of n random indices
void array( std::size_t n , int r , unsigned seed )
{
 std::mt19937_64 g( seed + 3 );
 std::vector< long long > X( n );
 for( auto & x : X )
  x = static_cast< long long >( g() % 1000000 );
 for( const bool hot : { false , true } ) {
  const auto H = handles( n , n , hot , seed + 4 );
  auto mutate = [ & ]( auto & s ,
		       std::size_t j ) { s.set( H[ j ] , X[ j ] ); };
  cells(
    "modifications array" , hot ? "hot" : "random" , n , true ,
    [ & ]( void ) {
     return( ADS::bench::median(
       [ & ]( void ) {
	return( std::make_unique< std::vector< long long > >( n , 0 ) );
        } ,
       [ & ]( auto & p ) {
	auto & a = *p;
	for( std::size_t j = 0 ; j < n ; ++j )
	 a[ H[ j ] ] = X[ j ];
	ADS::bench::sink = std::uint64_t( a[ H[ 0 ] ] );
        } ,
       r , n ) );
     } ,
    [ & ]( Var v ) {
     return( byPolicy< ArraySum >( v , [ & ]( auto t ) {
      using P = typename decltype( t )::type;
      using S = ObservableArray< long long , P >;
      using Hd = Held< S , ArraySum >;
      return( pass(
	[ & ]( void ) {
	 return( std::make_unique< Hd >(
	   std::monostate() ,
	   [ n ]( std::monostate & , ArraySum & o ) {
	    if constexpr( isStatic< P > )
	     return( S( n , 0 , o ) );
	    else {
	     ( void )o;
	     return( S( n , 0 ) );
	     }
	    } ,
	   attachedIn( v ) ) );
	 } ,
	mutate , v , r , n ) );
      } ) );
     } );
  }
 }

/// the cells of the heap: decrease() of n random ids
void heap( std::size_t n , int r , unsigned seed )
{
 std::mt19937_64 g( seed + 5 );
 std::vector< long long > K0( n );
 for( auto & k : K0 )
  k = ( 1LL << 40 ) + static_cast< long long >( g() % ( 1u << 20 ) );
 for( const bool hot : { false , true } ) {
  const auto H = handles( n , n , hot , seed + 6 );
  // the new keys, each below the key of its id at that point
  std::vector< long long > X( n ) , cur( K0 );
  for( std::size_t j = 0 ; j < n ; ++j )
   X[ j ] = cur[ H[ j ] ] -= 1 + static_cast< long long >( g() % 1000 );
  auto mutate = [ & ]( auto & s , std::size_t j ) {
   s.decrease( int( H[ j ] ) , X[ j ] );
   };
  cells(
    "modifications heap" , hot ? "hot" : "random" , n , false ,
    []( void ) { return( 0.0 ); } ,
    [ & ]( Var v ) {
     return( byPolicy< HeapSum >( v , [ & ]( auto t ) {
      using P = typename decltype( t )::type;
      using S = IndexedDaryHeap< long long , 4 , P >;
      using Hd = Held< S , HeapSum >;
      return( pass(
	[ & ]( void ) {
	 auto h = std::make_unique< Hd >(
	   std::monostate() ,
	   [ n ]( std::monostate & , HeapSum & o ) {
	    if constexpr( isStatic< P > )
	     return( S( int( n ) , o ) );
	    else {
	     ( void )o;
	     return( S( int( n ) ) );
	     }
	    } ,
	   attachedIn( v ) );
	 for( std::size_t i = 0 ; i < n ; ++i )
	  h->s.push( int( i ) , K0[ i ] );
	 return( h );
	 } ,
	mutate , v , r , n ) );
      } ) );
     } );
  }
 }

/// the dictionary of the policy P
template< class P >
using Dict = DenseHashMap< Key , Key , DefaultHash< Key > ,
			   std::equal_to< Key > ,
			   std::allocator< std::pair< const Key , Key > > ,
			   P >;

/// the cells of the dictionary: n / 2 removals of random keys alternated
/// with n / 2 insertions of new ones
void dictionary( std::size_t n , int r , unsigned seed )
{
 const auto K = ADS::bench::keys( n + n / 2 , seed + 7 );
 // the keys removed, a random half of the first n
 std::vector< Key > out( K.begin() , K.begin() + std::ptrdiff_t( n ) );
 std::shuffle( out.begin() , out.end() , std::mt19937_64( seed + 8 ) );
 auto mutate = [ & ]( auto & s , std::size_t j ) {
  if( j % 2 )
   ( void )s.insert( K[ n + j / 2 ] , Key( j ) );
  else
   ( void )s.remove( out[ j / 2 ] );
  };
 cells(
   "modifications dictionary" , "insert-erase" , n , false ,
   []( void ) { return( 0.0 ); } ,
   [ & ]( Var v ) {
    return( byPolicy< DictSum >( v , [ & ]( auto t ) {
     using P = typename decltype( t )::type;
     using S = Dict< P >;
     using Hd = Held< S , DictSum >;
     return( pass(
       [ & ]( void ) {
	auto h = std::make_unique< Hd >(
	  std::monostate() ,
	  [ n ]( std::monostate & , DictSum & o ) {
	   if constexpr( isStatic< P > )
	    return( S( n , DefaultHash< Key >() , std::equal_to< Key >() ,
			std::allocator< std::pair< const Key , Key > >() ,
			o ) );
	   else {
	    ( void )o;
	    return( S( n ) );
	    }
	   } ,
	  attachedIn( v ) );
	for( std::size_t i = 0 ; i < n ; ++i )
	 ( void )h->s.insert( K[ i ] , Key( i ) );
	return( h );
        } ,
       mutate , v , r , n ) );
     } ) );
    } );
 }

/// an observer of the values of several arrays, with group hooks
struct GroupSum
{
 std::uint64_t h = 0;
 void on( const mod::Assigned< std::size_t , long long > & e ) {
  h += std::uint64_t( e.to );
  }
 void group_begin( const mod::Group & ) { ++h; }
 void group_end( void ) { ++h; }
 };

/// three arrays of n values, one observer attached to all of them
struct Three
{
 GroupSum o;
 ObservableArray< long long , Dynamic<> > a , b , c;

 explicit Three( std::size_t n ) : a( n , 0 ) , b( n , 0 ) , c( n , 0 ) {
  a.attach( o );
  b.attach( o );
  c.attach( o );
  }
 };

/// the cells of the channels: n changes of three arrays, the change j to
/// the array j mod 3, in groups of 256 under a batch on each array or
/// under one channel over the three
void channels( std::size_t n , int r , unsigned seed )
{
 std::mt19937_64 g( seed + 9 );
 std::vector< long long > X( n );
 for( auto & x : X )
  x = static_cast< long long >( g() % 1000000 );
 const auto H = handles( n , n , false , seed + 10 );
 for( const std::string who :
      { "3 batches 256" , "3 batches 256 A/A" , "channel 256" } ) {
  if( ADS::bench::skip( who ) )
   continue;
  const bool chan = who == "channel 256";
  const double ns = ADS::bench::median(
    [ & ]( void ) { return( std::make_unique< Three >( n ) ); } ,
    [ & ]( auto & t ) {
     for( std::size_t i = 0 ; i < n ; i += 256 ) {
      const std::size_t e = std::min( n , i + 256 );
      auto body = [ & ]( void ) {
       for( std::size_t j = i ; j < e ; ++j ) {
	auto & x = j % 3 == 0 ? t->a : ( j % 3 == 1 ? t->b : t->c );
	x.set( H[ j ] , X[ j ] );
        }
       };
      if( chan ) {
       auto ch = ADS::channel( t->a , t->b , t->c );
       body();
       }
      else {
       auto ba = ADS::batch( t->a );
       auto bb = ADS::batch( t->b );
       auto bc = ADS::batch( t->c );
       body();
       }
      }
     ADS::bench::sink = t->o.h;
     } ,
    r , n );
  ADS::bench::print( "modifications channel" , "random" , n , who , ns );
  }
 }

/*--------------------------------------------------------------------------*/
/*------------------------------ THE RELAYS --------------------------------*/
/*--------------------------------------------------------------------------*/

struct Cells
{ };  ///< the tag of the array as an inner block

struct Zone
{ };  ///< the tag of the middle block of the depth two

/// the events of the array
using ArrayEvents = ObservableArray< long long >::modifications;

/// the value of the array written, as an outer structure tells it
using InnerSet = mod::Inner< Cells ,
			     mod::Assigned< std::size_t , long long > >;

/// the events of an outer structure that owns the array: one of its own and
/// those of the array
using OuterEvents = mod::concat_t< mod::list< mod::Cleared > ,
				   mod::inner_t< Cells , ArrayEvents > >;

/// the events of the root of the depth two
using RootEvents = mod::concat_t< mod::list< mod::Cleared > ,
				  mod::inner_t< Zone , OuterEvents > >;

/// an observer of the outer structure that adds up the values of the array
struct OuterSum
{
 std::uint64_t h = 0;
 void on( const InnerSet & x ) { h += std::uint64_t( x.e.to ); }
 };

/// an observer of the outer structure that wants none of the events of the
/// array
struct OuterOwn
{
 std::uint64_t h = 0;
 void on( const mod::Cleared & ) noexcept { ++h; }
 };

/// an observer of the root of the depth two that adds up the values of the
/// array
struct RootSum
{
 std::uint64_t h = 0;
 void on( const mod::Inner< Zone , InnerSet > & x ) {
  h += std::uint64_t( x.e.e.to );
  }
 };

/// an outer subject of the policy P, its observer O (static, or attached
/// at run time) and the array of n values, its inner block
template< class P , class O >
struct Owner
{
 using S = typename P::template bind< OuterEvents >;  ///< the subject
 O o{};                                               ///< the observer
 S s;                                                 ///< the subject
 ObservableArray< long long , Relay< S , Cells > > a;   ///< the array

 explicit Owner( std::size_t n )
  requires( isStatic< P > )
     : s( o ) , a( n , 0 , s ) { }

 explicit Owner( std::size_t n )
  requires( ! isStatic< P > )
     : a( n , 0 , s ) {
  if constexpr( S::dynamic )
   s.attach( o );
  }

 /// what the observer was told
 [[nodiscard]] std::uint64_t sum( void ) const { return( o.h ); }
 };

/// the root of the policy Static< RootSum >, a middle block that is a bare
/// relay, and the array of n values, inner block of the middle one
struct Deep
{
 using R = Static< RootSum >::bind< RootEvents >;    ///< the root
 using M = Relay< R , Zone >::bind< OuterEvents >;    ///< the middle block
 RootSum o;                                          ///< the observer
 R r;                                                ///< the root
 M m;                                                ///< the middle block
 ObservableArray< long long , Relay< M , Cells > > a;  ///< the array

 explicit Deep( std::size_t n ) : r( o ) , m( r ) , a( n , 0 , m ) { }

 /// what the observer was told
 [[nodiscard]] std::uint64_t sum( void ) const { return( o.h ); }
 };

/// an array of n values of the policy P alone, its observer O (static, or
/// attached at run time)
template< class P , class O >
struct Alone
{
 O o{};                              ///< the observer
 ObservableArray< long long , P > a;  ///< the array

 explicit Alone( std::size_t n )
  requires( isStatic< P > )
     : a( n , 0 , o ) { }

 explicit Alone( std::size_t n )
  requires( ! isStatic< P > )
     : a( n , 0 ) {
  if constexpr( ObservableArray< long long , P >::Subject::dynamic )
   a.attach( o );
  }

 /// what the observer was told
 [[nodiscard]] std::uint64_t sum( void ) const { return( o.h ); }
 };

/// the tag of the rows of a grid, an array of inner blocks
struct Rows
{
 static constexpr bool indexed = true;
 };

/// the events of a grid of 64 rows, its inner blocks
using GridEvents = mod::inner_t< Rows , ArrayEvents >;

/// an observer of one row, which adds up its values
struct RowSum
{
 std::uint64_t h = 0;
 void on( const mod::Assigned< std::size_t , long long > & e ) {
  h += std::uint64_t( e.to );
  }
 };

/// an observer of all the rows, which adds up the values of its own row
/// (it is told those of every row, with their index, and keeps one)
struct RowFilter
{
 std::size_t mine = 0;
 std::uint64_t h = 0;
 void on( const mod::Assigned< std::size_t , long long > & e ,
	  std::size_t at ) {
  if( at == mine )
   h += std::uint64_t( e.to );
  }
 };

/// a grid of 64 rows of n / 64 values, a dynamic subject, and 64 observers,
/// one per row: attached to their rows (by attachAt()) when `per`, else to
/// the grid, each told every row with its index (by UnwrapAt)
template< bool per >
struct Rowed
{
 using S = Dynamic<>::bind< GridEvents >;  ///< the subject
 using O = std::conditional_t< per , RowSum , RowFilter >;
 std::array< O , 64 > o{};  ///< the observers
 S s;                      ///< the subject
 std::vector< ObservableArray< long long , Relay< S , Rows > > > a;  ///< rows

 explicit Rowed( std::size_t n ) {
  a.reserve( 64 );
  for( std::size_t i = 0 ; i < 64 ; ++i ) {
   auto l = mod::link( s , i );
   a.emplace_back( std::max< std::size_t >( n / 64 , 1 ) , 0 , l );
   if constexpr( per )
    s.attachAt< Rows >( i , o[ i ] );
   else {
    o[ i ].mine = i;
    s.attachVia< mod::UnwrapAt< Rows > >( o[ i ] );
    }
   }
  }

 /// what the observers were told
 [[nodiscard]] std::uint64_t sum( void ) const {
  std::uint64_t x = 0;
  for( const auto & y : o )
   x += y.h;
  return( x );
  }
 };

/// the cells of the rows: set() of n random values of a grid of 64 rows,
/// each with an observer of its own, attached to its row or to the grid
void rows( std::size_t n , int r , unsigned seed )
{
 std::mt19937_64 g( seed + 14 );
 std::vector< long long > X( n );
 std::vector< std::size_t > R( n ) , C( n );
 const std::size_t w = std::max< std::size_t >( n / 64 , 1 );
 for( std::size_t j = 0 ; j < n ; ++j ) {
  X[ j ] = static_cast< long long >( g() % 1000000 );
  R[ j ] = std::size_t( g() % 64 );
  C[ j ] = std::size_t( g() % w );
  }
 auto time = [ & ]< class T >( std::type_identity< T > ) {
  return( ADS::bench::median(
    [ & ]( void ) { return( std::make_unique< T >( n ) ); } ,
    [ & ]( auto & h ) {
     for( std::size_t j = 0 ; j < n ; ++j )
      h->a[ R[ j ] ].set( C[ j ] , X[ j ] );
     ADS::bench::sink = h->sum();
     } ,
    r , n ) );
  };
 for( const char * who : { "Relay per block 64" , "Relay per block 64 A/A" } )
  if( ! ADS::bench::skip( who ) )
   ADS::bench::print( "modifications relay" , "rows" , n , who ,
		      time( std::type_identity< Rowed< true > >() ) );
 if( ! ADS::bench::skip( "Relay UnwrapAt 64" ) )
  ADS::bench::print( "modifications relay" , "rows" , n , "Relay UnwrapAt 64" ,
		     time( std::type_identity< Rowed< false > >() ) );
 }

/// the cells of the relays: set() of n random indices of an array that is
/// the inner block of an outer structure, against the array alone, one
/// change at a time or in batches of 256 (b)
void relays( std::size_t n , int r , unsigned seed )
{
 std::mt19937_64 g( seed + 11 );
 std::vector< long long > X( n );
 for( auto & x : X )
  x = static_cast< long long >( g() % 1000000 );
 for( const bool hot : { false , true } ) {
  const auto H = handles( n , n , hot , seed + 12 );
  const char * c = hot ? "hot" : "random";
  auto time = [ & ]< class T >( std::type_identity< T > , std::size_t b ) {
   return( ADS::bench::median(
     [ & ]( void ) { return( std::make_unique< T >( n ) ); } ,
     [ & ]( auto & h ) {
      for( std::size_t i = 0 ; i < n ; i += b ) {
       const std::size_t e = std::min( n , i + b );
       if( b > 1 ) {
	auto B = ADS::batch( h->a );
	for( std::size_t j = i ; j < e ; ++j )
	 h->a.set( H[ j ] , X[ j ] );
        }
       else
	for( std::size_t j = i ; j < e ; ++j )
	 h->a.set( H[ j ] , X[ j ] );
       }
      ADS::bench::sink = h->sum();
      } ,
     r , n ) );
   };
  auto cell = [ & ]( const std::string & who , auto t , std::size_t b ) {
   if( ! ADS::bench::skip( who ) )
    ADS::bench::print( "modifications relay" , c , n , who , time( t , b ) );
   };
  cell( "NoObservers" ,
	std::type_identity< Alone< NoObservers , ArraySum > >() ,
	1 );
  cell( "NoObservers A/A" ,
	std::type_identity< Alone< NoObservers , ArraySum > >() , 1 );
  cell( "Static 1" ,
	std::type_identity< Alone< Static< ArraySum > , ArraySum > >() , 1 );
  cell( "Relay off" ,
	std::type_identity< Owner< Static< OuterOwn > , OuterOwn > >() , 1 );
  cell( "Relay Static 1" ,
	std::type_identity< Owner< Static< OuterSum > , OuterSum > >() , 1 );
  cell( "Relay depth 2 Static 1" , std::type_identity< Deep >() , 1 );
  cell( "Dynamic 1" , std::type_identity< Alone< Dynamic<> , ArraySum > >() ,
	1 );
  cell( "Relay Dynamic 1" ,
	std::type_identity< Owner< Dynamic<> , OuterSum > >() , 1 );
  cell( "Dynamic 1 batch 256" ,
	std::type_identity< Alone< Dynamic<> , ArraySum > >() , 256 );
  cell( "Relay Dynamic 1 batch 256" ,
	std::type_identity< Owner< Dynamic<> , OuterSum > >() , 256 );
  }
 }

/*--------------------------------------------------------------------------*/
/*------------------------------ THE STEPS ---------------------------------*/
/*--------------------------------------------------------------------------*/

/// the step of an algorithm, an event at each call, as the expansions of a
/// search told to a monitor
struct Step
{
 int u;        ///< the node
 long long g;  ///< its cost
 };

/// an observer of the steps, which adds up their costs
struct StepSum
{
 std::uint64_t h = 0;
 void on( const Step & e ) { h += std::uint64_t( e.g ); }
 };

/// an algorithm of n steps, each told through the subject of the policy P
/// (with the observer O when P is static with observers)
template< class P , class O >
struct Stepper
{
 O o{};                                           ///< the observer
 mod::SubjectMember< P , mod::list< Step > > sub;  ///< the subject
 std::uint64_t s = 0;                             ///< the checksum

 explicit Stepper( std::size_t )
  requires( ! isStatic< P > || std::is_same_v< P , Static<> > )
 { }

 explicit Stepper( std::size_t )
  requires( isStatic< P > && ! std::is_same_v< P , Static<> > )
     : sub( o ) { }

 void step( int u , long long g ) {
  s += std::uint64_t( g );
  if( sub.template wants< Step >() )
   sub.tell( Step{ u , g } );
  }

 /// what was computed and told
 [[nodiscard]] std::uint64_t sum( void ) const { return( s + o.h ); }
 };

/// the algorithm of n steps with no event
struct PlainStepper
{
 std::uint64_t s = 0;  ///< the checksum
 explicit PlainStepper( std::size_t ) { }
 void step( int , long long g ) { s += std::uint64_t( g ); }
 /// what was computed
 [[nodiscard]] std::uint64_t sum( void ) const { return( s ); }
 };

/// the cells of the steps: n calls of a step of an algorithm that tells
/// each, with no observer (NoObservers, Static<>) and with one static
/// observer, against the step with no event
void steps( std::size_t n , int r , unsigned seed )
{
 std::mt19937_64 g( seed + 13 );
 std::vector< long long > X( n );
 for( auto & x : X )
  x = static_cast< long long >( g() % 1000000 );
 auto time = [ & ]< class T >( std::type_identity< T > ) {
  return( ADS::bench::median(
    [ & ]( void ) { return( std::make_unique< T >( n ) ); } ,
    [ & ]( auto & h ) {
     for( std::size_t j = 0 ; j < n ; ++j )
      h->step( int( j ) , X[ j ] );
     ADS::bench::sink = h->sum();
     } ,
    r , n ) );
  };
 auto cell = [ & ]( const std::string & who , auto t ) {
  if( ! ADS::bench::skip( who ) )
   ADS::bench::print( "modifications steps" , "calls" , n , who , time( t ) );
  };
 cell( "plain" , std::type_identity< PlainStepper >() );
 cell( "plain A/A" , std::type_identity< PlainStepper >() );
 cell( "NoObservers" ,
       std::type_identity< Stepper< NoObservers , StepSum > >() );
 cell( "Static<>" , std::type_identity< Stepper< Static<> , StepSum > >() );
 cell( "Static 1" ,
       std::type_identity< Stepper< Static< StepSum > , StepSum > >() );
 }

#if defined( ADS_BENCH_MIRROR )
/// a graph, its mirror in abLEMON and the wrapper that tells the mirror,
/// static or attached at run time by the policy P
template< class P >
struct Mirrored
{
 using S = ObservedGraph< LG , P >;
 LG base;                             ///< the graph
 lemon_interop::LemonMirror< LG > m;  ///< its mirror
 S s;                                 ///< the wrapper

 explicit Mirrored( const LG & g0 )
     : base( g0 ) , m( base ) , s( make( base , m ) ) {
  if constexpr( S::Subject::dynamic )
   s.attach( m );
  }

 /// the wrapper of b, m its static observer if P is static
 static S make( LG & b , lemon_interop::LemonMirror< LG > & o ) {
  if constexpr( isStatic< P > )
   return( S( b , o ) );
  else {
   ( void )o;
   return( S( b ) );
   }
  }

 /// what the mirror holds
 [[nodiscard]] std::uint64_t sum( void ) const {
  return( std::uint64_t( ::lemon::countArcs( m.digraph() ) ) +
	   ( m.stale() ? 1 : 0 ) );
  }
 };

/// the cells of the mirror of abLEMON: setWeight() of n random edges
void mirror( std::size_t n , int r , unsigned seed )
{
 const auto E = gnm( int( n ) , seed );
 LG g0( int( n ) , true );
 for( const auto & [ u , v , w ] : E )
  g0.insertEdge( u , v , w );
 std::mt19937_64 g( seed + 1 );
 std::vector< long long > X( n );
 for( auto & x : X )
  x = 1 + static_cast< long long >( g() % 1000 );
 using MS = lemon_interop::LemonMirror< LG >;
 for( const bool hot : { false , true } ) {
  const auto H = handles( n , E.size() , hot , seed + 2 );
  auto mutate = [ & ]( auto & s , std::size_t j ) {
   const auto & [ u , v , w0 ] = E[ H[ j ] ];
   ( void )w0;
   ( void )s.setWeight( u , v , X[ j ] );
   };
  const char * c = hot ? "hot" : "random";
  auto run = [ & ]< class P >( std::type_identity< P > , Var v ) {
   return( pass(
     [ & ]( void ) { return( std::make_unique< Mirrored< P > >( g0 ) ); } ,
     mutate , v , r , n ) );
   };
  for( const char * who : { "Static mirror" , "Static mirror A/A" } )
   if( ! ADS::bench::skip( who ) )
    ADS::bench::print(
      "modifications mirror" , c , n , who ,
      run( std::type_identity< Static< MS > >() , Var::STATIC ) );
  if( ! ADS::bench::skip( "Dynamic mirror" ) )
   ADS::bench::print( "modifications mirror" , c , n , "Dynamic mirror" ,
		      run( std::type_identity< Dynamic<> >() , Var::DYN1 ) );
  if( ! ADS::bench::skip( "Dynamic mirror batch 256" ) )
   ADS::bench::print(
     "modifications mirror" , c , n , "Dynamic mirror batch 256" ,
     run( std::type_identity< Dynamic<> >() , Var::BATCH256 ) );
  }
 }
#endif

}  // end( namespace )

/*--------------------------------------------------------------------------*/

int main( int argc , char ** argv )
{
 const Options o( argc , argv , { 100000 , 1000000 } );
 for( std::size_t n : o.sizes ) {
  graph( n , o.runs , o.seed );
  array( n , o.runs , o.seed );
  heap( n , o.runs , o.seed );
  dictionary( n , o.runs , o.seed );
  channels( n , o.runs , o.seed );
  relays( n , o.runs , o.seed );
  rows( n , o.runs , o.seed );
  steps( n , o.runs , o.seed );
#if defined( ADS_BENCH_MIRROR )
  mirror( n , o.runs , o.seed );
#endif
  }
 return( 0 );
 }

/*--------------------------------------------------------------------------*/
/*----------------------- End File modifications.cpp -----------------------*/
/*--------------------------------------------------------------------------*/
