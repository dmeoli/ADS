/*--------------------------------------------------------------------------*/
/*---------------------------- File Observers.h ----------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * The changes of a graph of abLEMON told to the observers of ADS, and a graph
 * of abLEMON kept in step with one of ADS, beyond the book (see
 * \ref theory_graph_lemon):
 *
 * - `LemonTap< GR , Item , CostMap , Policy >`, an observer of the alteration
 *   notifier of abLEMON for the nodes or for the arcs of `GR` (an
 *   `ObserverBase` of `GR::NodeNotifier` or of `GR::ArcNotifier`) that tells
 *   each change through the subject policy `Policy` of ADS [see
 *   `Modification.h`]: `Inserted` after `add()`, `Erased` before the item
 *   leaves (`erase()`), `Rebuilt` after `build()` and `Cleared` before
 *   `clear()`, the handle being the id of the item, so that the parallel arcs
 *   of abLEMON stay distinct, and the key of an arc its ends ( u , v ), read
 *   at both times since abLEMON tells an insertion after it and an erasure
 *   before it. With a `CostMap` the erasure of an arc carries its cost, read
 *   before abLEMON removes it, and the insertion the cost that the map holds
 *   at `add()`, which in the idiom of abLEMON,
 *   `a = g.addArc( u , v ); cost[ a ] = c;`, is still the default, so that a
 *   write that must be seen goes through an `ObservedMap` [see `Maps.h`]. An
 *   insertion is told with the strong guarantee of ADS [see `Modification.h`]:
 *   if an observer of ADS throws, those already told receive its erasure, and
 *   the exception reaches abLEMON, which removes the item again (LEMON 1.3
 *   leaves it in the graph). The vector form of `add()`, which abLEMON calls
 *   with the two arcs of a new edge of an undirected graph, tells its items
 *   one by one with the strong guarantee of the whole (an exception at an
 *   item sends the erasures of the items before it to all the observers),
 *   and the vector form of `erase()` opens a batch of ADS [see
 *   `ADS::batch()`], whose events are coalesced into their net effect per
 *   id. abLEMON calls its observers in an order that its header does not
 *   state, and that we read in the code of the notifier: the oldest
 *   first on `add()` and `build()`, the newest first on `erase()` and
 *   `clear()`; a tap that reads a map must therefore be constructed after that
 *   map, so that at `add()` the map has grown and at `erase()` the value is
 *   still there. The `erase()` and `clear()` of abLEMON must not throw, and an
 *   exception of an observer of ADS within them is caught and marks the tap
 *   `spoiled()`. The operations of abLEMON that the notifier does not tell
 *   (`changeTarget()`, `changeSource()`, `reverseArc()`, the moves of
 *   `contract()` and `split()`), the writes of the maps that bypass
 *   `ObservedMap`, and the changes through an adaptor of abLEMON are not seen.
 *   Its cost is that of one more map of abLEMON, a virtual call per item
 *   inserted or erased, and one test of the subject when nobody of ADS
 *   listens;
 * - `LemonMirror< G >`, an observer of an `ObservedGraph` of ADS [see
 *   `Observable.h`] that keeps a `lemon::ListDigraph` and its map of the
 *   weights in step with the graph \f$ g \f$ of ADS, in \f$ O( 1 ) \f$
 *   expected time per event (a vector from the names of ADS to the nodes of
 *   abLEMON, a `FlatHashTable` from the pairs ( u , v ) to the arcs, with no
 *   node allocated per arc; an unoriented edge is mirrored by its two arcs),
 *   and that records the kinds of the events since the last `clearKinds()`
 *   (nodes, arcs, weights, and whether a weight fell or an arc left), so
 *   that the caller knows whether an algorithm of abLEMON that keeps a state
 *   must be built again. The events of ADS name an edge by its ends; on a
 *   graph with parallel arcs (`StaticGraph`, a multigraph of Boost.Graph
 *   through `FromBGL`, which declare `parallel_arcs`) the mirror has an
 *   arc for each of them, and an event of a pair reaches the first one,
 *   which is the arc that `StaticGraph::setWeight()` changes; a deletion
 *   through `FromBGL` removes that arc, and the pair then names the first
 *   of the arcs left, as the edge that `FromBGL` finds next (since 0.2.0,
 *   before which the other arcs of the pair were reached again only after
 *   the next `Rebuilt`), in \f$ O( \deg( u ) ) \f$ time on a graph that
 *   declares `parallel_arcs`. `Rebuilt` (which a graph of ADS
 *   sends after an assignment) marks every kind changed, and the mirror is
 *   built again from the graph at its next read, the events before that
 *   read being in the graph already.
 *
 * The contracts [see `Contract.h`]: the graph observed outlives the tap and
 * the mirror; the mirror sees the graph as it is at its construction and
 * then every change through the wrapper. The classes are defined in this
 * file.
 *
 * \see B. Dezső, A. Jüttner, P. Kovács, LEMON - an open source C++ graph
 *      template library, Electronic Notes in Theoretical Computer Science
 *      264(5), 23-45, 2011, doi:10.1016/j.entcs.2011.06.003
 * \see E. Gamma, R. Helm, R. Johnson, J. Vlissides, Design Patterns:
 *      Elements of Reusable Object-Oriented Software, Addison-Wesley,
 *      1994, ISBN 0-201-63361-2, the pattern Observer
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

#ifndef __ADS_interop_lemon_Observers
 #define __ADS_interop_lemon_Observers
/* self-identification: #endif constant */

/*--------------------------------------------------------------------------*/
/*------------------------------ INCLUDES ----------------------------------*/
/*--------------------------------------------------------------------------*/

#if ! __has_include( <lemon/core.h> )
 #error "the interoperation with abLEMON needs the headers of abLEMON"
#endif

#include "ADS/Contract.h"
#include "ADS/Modification.h"
#include "ADS/dictionary/FlatHashTable.h"
#include "ADS/graph/Graph.h"
#include "ADS/graph/Observable.h"

#include <lemon/bits/alteration_notifier.h>
#include <lemon/bits/traits.h>
#include <lemon/core.h>
#include <lemon/list_graph.h>

#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <type_traits>
#include <vector>

/*--------------------------------------------------------------------------*/
/*--------------------------- NAMESPACE ------------------------------------*/
/*--------------------------------------------------------------------------*/

namespace ADS::lemon_interop
{

/*--------------------------------------------------------------------------*/
/*---------------------------- CLASS LemonTap ------------------------------*/
/*--------------------------------------------------------------------------*/

/// the ends of an arc, the key of its events
struct Ends
{
 int u;  ///< the tail
 int v;  ///< the head
 /// whether the two pairs are the same
 bool operator==( const Ends & ) const = default;
 };

/// \cond
namespace detail
{

/// the type of the values of the map `M`, as `std::type_identity` gives it
template< class M >
struct ValueOf
{
 using type = typename M::Value;  ///< the values
 };

/// the events of a tap of the items `Item` of `GR`, with the costs of the
/// arcs read from `CostMap` (none if `void`)
template< class GR , class Item , class CostMap >
struct TapEvents
{
 static constexpr bool arcs = std::is_same_v< Item , typename GR::Arc >;
 static constexpr bool cost = arcs && ! std::is_void_v< CostMap >;
 using Key = std::conditional_t< arcs , Ends , int >;
 /// the value of the events, `void` without costs
 using V = typename std::conditional_t< cost , ValueOf< CostMap > ,
					std::type_identity< void > >::type;
 using Ins = mod::Inserted< int , Key , V >;
 using Era = mod::Erased< int , Key , V >;
 };

}  // end( namespace detail )
/// \endcond

/// the alteration notifier of abLEMON for the items `Item` of `GR` told as
/// events of ADS, through `Policy`
template< class GR , class Item = typename GR::Arc , class CostMap = void ,
	  class Policy = Dynamic<> >
class LemonTap
    : public ::lemon::ItemSetTraits< GR , Item >::ItemNotifier::ObserverBase
{

 using Notifier = typename ::lemon::ItemSetTraits< GR , Item >::ItemNotifier;
 using Base = typename Notifier::ObserverBase;
 using T = detail::TapEvents< GR , Item , CostMap >;

 static constexpr bool withCost = ! std::is_void_v< CostMap >;

/*--------------------------------------------------------------------------*/
 public:
 using Key = typename T::Key;  ///< the key of an item: its ends, or its id
 using Inserted = typename T::Ins;  ///< an insertion
 using Erased = typename T::Era;    ///< an erasure
 /// \deprecated use `Inserted`, the name of the other emitters
 using Insert [[deprecated( "use Inserted" )]] = Inserted;
 /// \deprecated use `Erased`, the name of the other emitters
 using Erase [[deprecated( "use Erased" )]] = Erased;
 /// the events
 using modifications =
   mod::list< Inserted , Erased , mod::Cleared , mod::Rebuilt >;
 /// the subject
 using Subject = typename Policy::template bind< modifications , LemonTap >;
 /// an erasure told before the item leaves, as abLEMON tells it [see
 /// `mod::Timing`]
 static constexpr mod::Timing erasure_timing = mod::Timing::Before;

 /// the tap of the items of \f$ g \f$, the static observers `o...`;
 /// \f$ g \f$ must outlive it
 template< class... O >
 explicit LemonTap( const GR & g , O &... o )
  requires( ! withCost )
     : f_g( g ) , f_c( nullptr ) , f_sub( o... ) {
  Base::attach( g.notifier( Item() ) );
  }

 /// the tap of the arcs of \f$ g \f$ with the costs \f$ c \f$, the static
 /// observers `o...`; it must be constructed after \f$ c \f$ [see the
 /// order of the observers above], and both must outlive it
 template< class C , class... O >
 LemonTap( const GR & g , const C & c , O &... o )
  requires( withCost && std::is_same_v< C , CostMap > )
     : f_g( g ) , f_c( &c ) , f_sub( o... ) {
  Base::attach( g.notifier( Item() ) );
  }

 /// whether an observer of ADS threw within `erase()` or `clear()`, which
 /// abLEMON forbids: its state may no longer match the graph
 [[nodiscard]] bool spoiled( void ) const { return( f_spoiled ); }

 /// the subject, for `ADS::batch()` and `ADS::quiet()`
 [[nodiscard]] Subject & subject( void ) { return( f_sub ); }
 /// the subject
 [[nodiscard]] const Subject & subject( void ) const { return( f_sub ); }

 /// attaches the observer \f$ o \f$ and gives its number
 /// \pre no batch is open
 template< class O >
 int attach( O & o )
  requires( Subject::dynamic )
 {
  return( f_sub.attach( o ) );
  }

 /// detaches the observer number \f$ \mathit{id} \f$
 /// \pre it is attached, no batch is open
 void detach( int id )
  requires( Subject::dynamic )
 {
  f_sub.detach( id );
  }

/*--------------------------------------------------------------------------*/
 protected:
 /// `Inserted` after the insertion of \f$ x \f$
 void add( const Item & x ) override {
  if constexpr( Subject::template listened< Inserted > )
   if( f_sub.template live< Inserted >() )
    f_sub.emit( inserted( x ) , []( void ) noexcept { } );
  }

 /// `Inserted` after the insertion of each item of \f$ X \f$, in its
 /// order, with the strong guarantee of the whole: if an observer throws at
 /// the item \f$ X_i \f$, those already told of it receive its erasure, all
 /// receive that of \f$ X_{i-1} , \ldots , X_0 \f$, and the exception goes
 /// on to abLEMON, which removes the items again (an exception of an
 /// erasure marks the tap `spoiled()`)
 void add( const std::vector< Item > & X ) override {
  if constexpr( Subject::template listened< Inserted > )
   if( f_sub.template live< Inserted >() ) {
    std::size_t i = 0;
    try {
     for( ; i < X.size() ; ++i )
      add( X[ i ] );
     }
    catch( ... ) {
     while( i-- > 0 )
      try {
       f_sub.emit( erased( X[ i ] ) );
       }
      catch( ... ) {
       f_spoiled = true;
       }
     throw;
     }
    }
  }

 /// `Erased` before the removal of \f$ x \f$, with its cost
 void erase( const Item & x ) noexcept override {
  if constexpr( Subject::template listened< Erased > )
   if( f_sub.template live< Erased >() )
    try {
     f_sub.emit( erased( x ) );
     }
    catch( ... ) {
     f_spoiled = true;
     }
  }

 /// the erasures of \f$ X \f$, in a batch
 void erase( const std::vector< Item > & X ) noexcept override {
  if constexpr( Subject::template listened< Erased > )
   if( f_sub.template live< Erased >() )
    try {
     auto b = ADS::batch( *this );
     for( const Item & x : X )
      f_sub.emit( erased( x ) );
     }
    catch( ... ) {
     f_spoiled = true;
     }
  }

 /// `Rebuilt` after the items were built anew
 void build( void ) override {
  if( f_sub.template live< mod::Rebuilt >() )
   f_sub.emit( mod::Rebuilt{} );
  }

 /// `Cleared` before all the items leave
 void clear( void ) noexcept override {
  if( f_sub.template live< mod::Cleared >() )
   try {
    f_sub.emit( mod::Cleared{} );
    }
   catch( ... ) {
    f_spoiled = true;
    }
  }

/*--------------------------------------------------------------------------*/
 private:
 /// the key of \f$ x \f$
 [[nodiscard]] Key key( const Item & x ) const {
  if constexpr( T::arcs )
   return( Key{ f_g.id( f_g.source( x ) ) , f_g.id( f_g.target( x ) ) } );
  else
   return( f_g.id( x ) );
  }

 /// the erasure of \f$ x \f$, its cost read now
 [[nodiscard]] Erased erased( const Item & x ) const {
  if constexpr( withCost && T::arcs )
   return( Erased{ f_g.id( x ) , key( x ) , ( *f_c )[ x ] } );
  else
   return( Erased{ f_g.id( x ) , key( x ) } );
  }

 /// the insertion of \f$ x \f$, with the cost in the map now
 [[nodiscard]] Inserted inserted( const Item & x ) const {
  if constexpr( withCost && T::arcs )
   return( Inserted{ f_g.id( x ) , key( x ) , ( *f_c )[ x ] } );
  else
   return( Inserted{ f_g.id( x ) , key( x ) } );
  }

 /// the type of the costs read, or a placeholder
 using CM = std::conditional_t< withCost , CostMap , int >;

 const GR & f_g;          ///< the graph
 const CM * f_c;          ///< the costs, if any
 bool f_spoiled = false;  ///< whether an erasure threw
 ADS_NO_UNIQUE_ADDRESS mod::SubjectMember< Policy , modifications , LemonTap >
   f_sub;  ///< the observers of ADS

 };  // end( class LemonTap )

/*--------------------------------------------------------------------------*/
/*--------------------------- CLASS LemonMirror ----------------------------*/
/*--------------------------------------------------------------------------*/

/// a `lemon::ListDigraph` and its weights kept in step with a graph of ADS,
/// as an observer of its `ObservedGraph`
template< Graph G >
class LemonMirror
{

/*--------------------------------------------------------------------------*/
 public:
 using Weight = typename G::Weight;       ///< the type of the weights
 using LG = ::lemon::ListDigraph;         ///< the digraph of abLEMON
 using WeightMap = LG::ArcMap< Weight >;  ///< its weights

 /// what the events since the last `clearKinds()` changed
 struct Kinds
 {
  bool nodes = false;    ///< a node inserted or deleted
  bool arcs = false;     ///< an arc inserted or deleted
  bool weights = false;  ///< a weight changed
  bool down = false;     ///< a weight fell, or an arc left
  /// whether anything changed
  [[nodiscard]] bool any( void ) const { return( nodes || arcs || weights ); }
  };

 /// a view of the graph [see `mod::view`]
 static constexpr bool view = true;

 /// the mirror of \f$ g \f$ as it is now, in \f$ O( n + m ) \f$ expected
 /// time
 explicit LemonMirror( const G & g );

 /// not copied: the maps of abLEMON are bound to their digraph
 LemonMirror( const LemonMirror & ) = delete;
 /// not assigned
 LemonMirror & operator=( const LemonMirror & ) = delete;

 /// the node \f$ u \f$ inserted
 void on( const NodeInserted & e );
 /// the node \f$ u \f$ deleted, after its edges
 void on( const NodeDeleted & e ) noexcept;
 /// the edge inserted, with its weight
 void on( const EdgeInserted< Weight > & e );
 /// the edge deleted
 void on( const EdgeDeleted< Weight > & e ) noexcept;
 /// the weight of an edge changed
 void on( const WeightChanged< Weight > & e );
 /// anything changed: the mirror built again from the graph at its next
 /// read
 void on( const mod::Rebuilt & ) noexcept {
  f_dirty = true;
  f_kinds = Kinds{ true , true , true , true };
  }

 /// the digraph of abLEMON
 [[nodiscard]] const LG & digraph( void ) const {
  sync();
  return( f_lg );
  }

 /// the weights of its arcs
 [[nodiscard]] const WeightMap & weights( void ) const {
  sync();
  return( f_w );
  }

 /// the node of abLEMON of the name \f$ u \f$ of ADS, `INVALID` if none
 [[nodiscard]] LG::Node node( int u ) const {
  sync();
  return( ( u >= 0 ) && ( std::size_t( u ) < f_node.size() )
	     ? f_node[ std::size_t( u ) ]
	     : LG::Node( ::lemon::INVALID ) );
  }

 /// the arc of abLEMON of the arc \f$ ( u , v ) \f$ of ADS, `INVALID` if
 /// none
 [[nodiscard]] LG::Arc arc( int u , int v ) const {
  sync();
  const LG::Arc * const a = f_arc.find( key( u , v ) );
  return( a ? *a : LG::Arc( ::lemon::INVALID ) );
  }

 /// the kinds of the events since the last `clearKinds()`
 [[nodiscard]] const Kinds & kinds( void ) const { return( f_kinds ); }

 /// whether something changed since the last `clearKinds()`
 [[nodiscard]] bool stale( void ) const { return( f_kinds.any() ); }

 /// the kinds forgotten, e.g., after an algorithm of abLEMON ran again
 void clearKinds( void ) { f_kinds = Kinds{}; }

/*--------------------------------------------------------------------------*/
 private:
 /// the key of \f$ ( u , v ) \f$
 static std::uint64_t key( int u , int v ) {
  return( ADS::detail::edgeKey( u , v ) );
  }

 /// the arc of abLEMON of \f$ ( u , v ) \f$, `std::out_of_range` if none
 [[nodiscard]] LG::Arc at( int u , int v ) const {
  const LG::Arc * const a = f_arc.find( key( u , v ) );
  if( a == nullptr )
   throw( std::out_of_range( "LemonMirror::at: no arc" ) );
  return( *a );
  }

 /// the arc \f$ ( u , v ) \f$ of weight \f$ w \f$ put in the digraph
 void put( int u , int v , const Weight & w ) const;

 /// the arc \f$ ( u , v ) \f$ taken out of the digraph, if there
 void drop( int u , int v ) noexcept;

 /// the mirror of the graph as it is now, the digraph emptied first
 void build( void ) const;

 /// the mirror built again if `Rebuilt` came
 void sync( void ) const {
  if( f_dirty ) [[unlikely]] {
   build();
   f_dirty = false;
   }
  }

 const G * f_g;                           ///< the graph
 bool f_directed;                         ///< as the graph
 mutable bool f_dirty = false;            ///< whether `Rebuilt` came
 mutable LG f_lg;                         ///< the digraph
 mutable WeightMap f_w;                   ///< its weights
 mutable std::vector< LG::Node > f_node;  ///< name to node
 /// pair to arc, with no node allocated per arc
 mutable ADS::detail::NativeFlatHashTable< std::uint64_t , LG::Arc > f_arc;
 Kinds f_kinds;  ///< the changes

 };  // end( class LemonMirror )

template< Graph G >
LemonMirror< G >::LemonMirror( const G & g )
    : f_g( &g ) , f_directed( g.directed() ) , f_w( f_lg )
{
 build();
 }

template< Graph G >
void LemonMirror< G >::build( void ) const
{
 const G & g = *f_g;
 f_lg.clear();
 f_arc.clear();
 const int n = g.bound();
 f_node.assign( std::size_t( n ) , LG::Node( ::lemon::INVALID ) );
 for( int u = 0 ; u < n ; ++u )
  if( g.hasNode( u ) )
   f_node[ std::size_t( u ) ] = f_lg.addNode();
 for( int u : g.V() )
  g.forEachEdge( u , [ & ]( int v , const Weight & w ) {
   if( f_directed || ( u < v ) )
    put( u , v , w );
   } );
 }

template< Graph G >
void LemonMirror< G >::on( const NodeInserted & e )
{
 if( f_dirty )
  return;  // in the graph, read at the rebuild
 if( f_node.size() <= std::size_t( e.h ) )
  f_node.resize( std::size_t( e.h ) + 1 , LG::Node( ::lemon::INVALID ) );
 f_node[ std::size_t( e.h ) ] = f_lg.addNode();
 f_kinds.nodes = true;
 }

template< Graph G >
void LemonMirror< G >::on( const NodeDeleted & e ) noexcept
{
 if( f_dirty )
  return;
 f_lg.erase( f_node[ std::size_t( e.h ) ] );
 f_node[ std::size_t( e.h ) ] = ::lemon::INVALID;
 f_kinds.nodes = true;
 }

template< Graph G >
void LemonMirror< G >::on( const EdgeInserted< Weight > & e )
{
 if( f_dirty )
  return;
 put( e.h.u , e.h.v , e.key );
 f_kinds.arcs = true;
 }

template< Graph G >
void LemonMirror< G >::on( const EdgeDeleted< Weight > & e ) noexcept
{
 if( f_dirty )
  return;
 drop( e.h.u , e.h.v );
 if( ! f_directed )
  drop( e.h.v , e.h.u );
 f_kinds.arcs = true;
 f_kinds.down = true;
 }

template< Graph G >
void LemonMirror< G >::on( const WeightChanged< Weight > & e )
{
 if( f_dirty )
  return;
 f_w.set( at( e.h.u , e.h.v ) , e.to );
 if( ! f_directed )
  f_w.set( at( e.h.v , e.h.u ) , e.to );
 f_kinds.weights = true;
 if( e.to < e.from )
  f_kinds.down = true;
 }

template< Graph G >
void LemonMirror< G >::put( int u , int v , const Weight & w ) const
{
 const LG::Arc a =
   f_lg.addArc( f_node[ std::size_t( u ) ] , f_node[ std::size_t( v ) ] );
 f_w.set( a , w );
 // the first of parallel arcs, the one that an event of the pair names
 if( f_arc.find( key( u , v ) ) == nullptr )
  f_arc.insert( key( u , v ) , a );
 if( ! f_directed ) {
  const LG::Arc b =
    f_lg.addArc( f_node[ std::size_t( v ) ] , f_node[ std::size_t( u ) ] );
  f_w.set( b , w );
  if( f_arc.find( key( v , u ) ) == nullptr )
   f_arc.insert( key( v , u ) , b );
  }
 }

template< Graph G >
void LemonMirror< G >::drop( int u , int v ) noexcept
{
 const std::uint64_t k = key( u , v );
 LG::Arc * const a = f_arc.find( k );
 if( a == nullptr )
  return;
 const LG::Arc gone = *a;
 // the next of the parallel arcs, the first put of those left (the
 // out-arcs of a ListDigraph run from the last put), named by the pair
 LG::Arc next = ::lemon::INVALID;
 if constexpr( requires { G::parallel_arcs; } )
  if( G::parallel_arcs ) {
   const LG::Node y = f_node[ std::size_t( v ) ];
   for( typename LG::OutArcIt c( f_lg , f_node[ std::size_t( u ) ] ) ;
	c != ::lemon::INVALID ; ++c )
    if( ( LG::Arc( c ) != gone ) && ( f_lg.target( c ) == y ) )
     next = c;
   }
 f_lg.erase( gone );
 if( next != ::lemon::INVALID )
  *a = next;
 else
  f_arc.remove( k );
 }

/*--------------------------------------------------------------------------*/

}  // end( namespace ADS::lemon_interop )

/*--------------------------------------------------------------------------*/

#endif /* Observers.h included */

/*--------------------------------------------------------------------------*/
/*-------------------------- End File Observers.h --------------------------*/
/*--------------------------------------------------------------------------*/
