/*--------------------------------------------------------------------------*/
/*-------------------- File engineered_modification.cpp --------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * Tests of the typed modifications of Modification.h, beyond the book: the
 * events, their effects, directions and inverses; every optional part of
 * an observer, found at compile time and used by the static and by the
 * dynamic subjects (spans of one kind and of the variant, group hooks with
 * and without the versions, prepare(), audit(), mask(), Keep, the events
 * required, the dependencies); the policies NoObservers, Static, Dynamic
 * and Both; nested batches and every rule of the coalescing (cancellation,
 * an erasure and an insertion into changes or not, composition and
 * reductions, the touches, the nuclear events, the shifts, the
 * replacements, the relocations as boundaries, the copies of the bulk
 * events, the handles with no hash); the strong guarantee by the inverse
 * events, the refusals, the batches that exit by an exception, UndoLog;
 * the mutes; the revisions; the audits and the counts; Shadow; and the
 * graph wrapper with the observers of the new form; the subject held as a
 * member of a structure that is copied, and the coalescing per key on
 * which a structure writes its own rule. At the level 3 of the
 * contracts.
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
#include "ADS/concurrent/MPSCInbox.h"
#include "ADS/external/Persistence.h"
#include "ADS/graph/ListGraph.h"
#include "ADS/graph/Observable.h"
#include "ADS/sequence/ObservableArray.h"

#include <algorithm>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <functional>
#include <limits>
#include <new>
#include <optional>
#include <random>
#include <span>
#include <stdexcept>
#include <string>
#include <thread>
#include <type_traits>
#include <utility>
#include <variant>
#include <vector>

/*--------------------------------------------------------------------------*/
/*------------------------- THE OPERATOR NEW -------------------------------*/
/*--------------------------------------------------------------------------*/

namespace
{

/// whether the calls of the plain operator new are counted, and how many
std::atomic< bool > countNews{ false };
std::atomic< long > news{ 0 };

}  // end( namespace )

// the plain operator new on malloc(), its calls counted on demand, its
// nothrow form (that of the temporary buffer of std::stable_sort), which
// a sanitizer would otherwise pair with a free() of another family, and
// the two deletes that go with them, none of them inlined, so that GCC
// sees a new and a delete, not a malloc() or a free() on one side alone;
// the aligned ones are those of the library

ADS_NOINLINE void * operator new( std::size_t n )
{
 if( countNews.load( std::memory_order_relaxed ) )
  news.fetch_add( 1 , std::memory_order_relaxed );
 if( void * p = std::malloc( n ? n : 1 ) )
  return( p );
 throw( std::bad_alloc() );
 }

ADS_NOINLINE void * operator new( std::size_t n ,
				  const std::nothrow_t & ) noexcept
{
 if( countNews.load( std::memory_order_relaxed ) )
  news.fetch_add( 1 , std::memory_order_relaxed );
 return( std::malloc( n ? n : 1 ) );
 }

ADS_NOINLINE void operator delete( void * p ) noexcept
{
 std::free( p );
 }

ADS_NOINLINE void operator delete( void * p , std::size_t ) noexcept
{
 std::free( p );
 }

/*--------------------------------------------------------------------------*/
/*------------------------------- USING ------------------------------------*/
/*--------------------------------------------------------------------------*/

using namespace ADS;

namespace
{

using Ins = mod::Inserted< int , int , int >;
using Era = mod::Erased< int , int , int >;
using KC = mod::KeyChanged< int , int >;
using As = mod::Assigned< int , int >;
using CC = mod::Changed< mod::Cost , int , int >;
using Sh = mod::Shifted< mod::Key , int >;
using Events =
  mod::list< Ins , Era , KC , As , CC , Sh , mod::Cleared , mod::Rebuilt >;
using Ev = mod::variant_t< Events >;

/*--------------------------------------------------------------------------*/
/*---------------------------- A KEYED STRUCTURE ---------------------------*/
/*--------------------------------------------------------------------------*/

/// n places of items with a key, a value and a cost, each with a stable
/// handle, its changes told through the subject policy `Policy`; with
/// `Undo`, checkpoints of its whole state
template< class Policy , bool Undo = false >
class Keyed
{
 public:
 using modifications = Events;
 using Subject = typename Policy::template bind< modifications , Keyed >;

 /// an item
 struct Item
 {
  bool live = false;
  int key = 0 , value = 0 , cost = 0;
  /// the same item, or both places empty
  bool operator==( const Item & y ) const {
   return( ( live == y.live ) &&
	    ( ! live || ( ( key == y.key ) && ( value == y.value ) &&
			  ( cost == y.cost ) ) ) );
   }
  };

 template< class... O >
 explicit Keyed( int n , O &... o ) : f_i( std::size_t( n ) ) ,
   f_sub( o... ) { }

 void insert( int h , int k , int v ) {
  ADS_PRE( ! at( h ).live );
  const Ins e{ h , k , v };
  f_sub.prepare( e );
  at( h ) = Item{ true , k , v , 0 };
  f_sub.emit( e , [ & ]() noexcept { at( h ).live = false; } );
  f_sub.audit( *this );
  }

 void erase( int h ) {
  ADS_PRE( at( h ).live );
  f_sub.emit( Era{ h , at( h ).key , at( h ).value } );  // before
  at( h ).live = false;
  f_sub.audit( *this );
  }

 void setKey( int h , int k ) {
  const KC e{ h , at( h ).key , k };
  f_sub.prepare( e );
  at( h ).key = k;
  f_sub.emit( e , [ & , old = e.from ]() noexcept { at( h ).key = old; } );
  f_sub.audit( *this );
  }

 void assign( int h , int v ) {
  const As e{ h , at( h ).value , v };
  at( h ).value = v;
  f_sub.emit( e , [ & , old = e.from ]() noexcept { at( h ).value = old; } );
  f_sub.audit( *this );
  }

 void setCost( int h , int c ) {
  const CC e{ h , at( h ).cost , c };
  at( h ).cost = c;
  f_sub.emit( e );
  f_sub.audit( *this );
  }

 void shift( int d ) {
  for( auto & x : f_i )
   if( x.live )
    x.key += d;
  f_sub.emit( Sh{ d } );
  f_sub.audit( *this );
  }

 void clear( void ) {
  for( auto & x : f_i )
   x.live = false;
  f_sub.emit( mod::Cleared{} );
  }

 void rebuild( void ) { f_sub.emit( mod::Rebuilt{} ); }

 /// the change of an event, for UndoLog
 void apply( const Ins & e ) { insert( e.h , e.key , e.value ); }
 void apply( const Era & e ) { erase( e.h ); }
 void apply( const KC & e ) { setKey( e.h , e.to ); }
 void apply( const As & e ) { assign( e.h , e.to ); }
 void apply( const CC & e ) { setCost( e.h , e.to ); }
 void apply( const Sh & e ) { shift( e.delta ); }

 /// a checkpoint of the whole state
 std::size_t checkpoint( void )
  requires Undo
 {
  f_snap.push_back( f_i );
  return( f_snap.size() - 1 );
  }

 /// the state of the checkpoint t
 void rollback( std::size_t t )
  requires Undo
 {
  f_i = f_snap[ t ];
  f_snap.resize( t );
  }

 [[nodiscard]] const Item & item( int h ) const {
  return( f_i[ std::size_t( h ) ] );
  }
 [[nodiscard]] const std::vector< Item > & items( void ) const {
  return( f_i );
  }

 Subject & subject( void ) { return( f_sub ); }

 private:
 Item & at( int h ) { return( f_i[ std::size_t( h ) ] ); }

 std::vector< Item > f_i;
 std::vector< std::vector< Item > > f_snap;
 ADS_NO_UNIQUE_ADDRESS Subject f_sub;
 };

/*--------------------------------------------------------------------------*/
/*------------------------------ THE OBSERVERS -----------------------------*/
/*--------------------------------------------------------------------------*/

/// records every event, one by one
struct Rec
{
 std::vector< Ev > one;
 template< class E >
  requires mod::contains_v< E , Events >
 void on( const E & e ) noexcept {
  one.push_back( Ev( e ) );
  }
 };

/// records the events one by one and the batches as spans of the variant
struct SpanRec
{
 std::vector< Ev > one;
 std::vector< std::vector< Ev > > batches;
 template< class E >
  requires mod::contains_v< E , Events >
 void on( const E & e ) noexcept {
  one.push_back( Ev( e ) );
  }
 void on( std::span< const Ev > s ) {
  batches.emplace_back( s.begin() , s.end() );
  }
 };

/// wants the insertions only, as spans of their kind, and the erasures
/// one by one
struct KindSpan
{
 std::vector< std::vector< Ins > > runs;
 std::vector< Era > erased;
 void on( const Ins & e ) { runs.push_back( { e } ); }
 void on( std::span< const Ins > s ) {
  runs.emplace_back( s.begin() , s.end() );
  }
 void on( const Era & e ) noexcept { erased.push_back( e ); }
 };

/// counts the groups, with the versions
struct Grouped
{
 int begins = 0 , ends = 0 , events = 0;
 mod::Group last;
 void on( const KC & ) { ++events; }
 void group_begin( const mod::Group & g ) {
  ++begins;
  last = g;
  }
 void group_end( void ) { ++ends; }
 };

/// counts the groups, without the versions
struct PlainGrouped
{
 int begins = 0 , ends = 0;
 void on( const As & ) { }
 void group_begin( void ) { ++begins; }
 void group_end( void ) { ++ends; }
 };

/// refuses the key 13
struct Refuser
{
 int told = 0;
 bool prepare( const KC & e ) const { return( e.to != 13 ); }
 bool prepare( const Ins & e ) const { return( e.key != 13 ); }
 void on( const KC & ) { ++told; }
 void on( const Ins & ) { ++told; }
 };

/// throws at the insertions and at the changes of key when armed
struct Thrower
{
 bool armed = false;
 int told = 0;
 void on( const Ins & ) {
  if( armed )
   throw( std::runtime_error( "thrower" ) );
  ++told;
  }
 void on( const KC & ) {
  if( armed )
   throw( std::runtime_error( "thrower" ) );
  ++told;
  }
 };

/// leaves at its first event
struct Leaver
{
 int told = 0;
 Keep on( const As & ) {
  ++told;
  return( Keep::Detach );
  }
 };

/// a filter of the kinds at run time
struct Masked
{
 std::uint64_t m = 0;
 int told = 0;
 [[nodiscard]] std::uint64_t mask( void ) const { return( m ); }
 void on( const Ins & ) { ++told; }
 void on( const KC & ) { ++told; }
 };

/// audits itself by a flag
struct Auditor
{
 bool ok = true;
 mutable int audits = 0;
 void on( const As & ) { }
 template< class S >
 bool audit( const S & ) const {
  ++audits;
  return( ok );
  }
 };

/// the sum of the values of the live items, kept by the events
struct SumIncremental
{
 long long sum = 0;
 void on( const Ins & e ) { sum += e.value; }
 void on( const Era & e ) noexcept { sum -= e.value; }
 void on( const As & e ) { sum += e.to - e.from; }
 void on( const mod::Cleared & ) noexcept { sum = 0; }
 };

/// the sum of the values of the live items, from the last values seen
struct SumScratch
{
 std::vector< std::optional< int > > v =
   std::vector< std::optional< int > >( 8 );
 bool broken = false;
 void on( const Ins & e ) { v[ std::size_t( e.h ) ] = e.value; }
 void on( const Era & e ) noexcept { v[ std::size_t( e.h ) ].reset(); }
 void on( const As & e ) { v[ std::size_t( e.h ) ] = broken ? e.from : e.to; }
 void on( const mod::Cleared & ) noexcept {
  for( auto & x : v )
   x.reset();
  }
 [[nodiscard]] long long sum( void ) const {
  long long s = 0;
  for( const auto & x : v )
   s += x.value_or( 0 );
  return( s );
  }
 void flush( void ) { }
 };

/// an observer of the insertions that its successor depends on
struct First
{
 void on( const Ins & ) { }
 };

/// depends on First
struct Second
{
 using depends_on = mod::list< First >;
 using requires_modifications = mod::list< Ins >;
 void on( const Ins & ) { }
 };

using KN = Keyed< NoObservers >;
using KD = Keyed< Dynamic<> >;

}  // end( namespace )

/*--------------------------------------------------------------------------*/
/*---------------------------------- THE EVENTS ----------------------------*/
/*--------------------------------------------------------------------------*/

ADS_TEST( "mod-events" )
{
 static_assert( Ins::effects == mod::effect::grows );
 static_assert( Era::effects == mod::effect::shrinks );
 static_assert( KC::effects == ( mod::effect::up | mod::effect::down ) );
 static_assert( mod::Cleared::effects == mod::effect::all );
 static_assert( mod::effects_of< int > == mod::effect::all );
 static_assert( mod::role_of< Ins > == mod::Role::Insert );
 static_assert( mod::role_of< int > == mod::Role::Other );
 static_assert( mod::must_not_throw< Era > &&
		mod::must_not_throw< mod::Rebuilt > );
 static_assert( mod::must_not_throw< mod::Replaced< mod::Cost > > );
 static_assert( mod::must_not_throw< mod::BulkErased< int > > );
 static_assert( ! mod::must_not_throw< Ins > && ! mod::must_not_throw< KC > );
 static_assert( sizeof( mod::Inserted< int , int > ) == 2 * sizeof( int ) );
 static_assert( mod::index_v< KC , Events > == 2 );
 static_assert( mod::index_v< double , Events > == Events::size );
 static_assert( mod::contains_v< Sh , Events > &&
		! mod::contains_v< int , Events > );
 static_assert( std::is_same_v< mod::variant_t< mod::list< int , char > > ,
				std::variant< int , char > > );
 static_assert( mod::invertible< Ins > && mod::invertible< Sh > );
 static_assert( ! mod::invertible< mod::Cleared > );
 static_assert(
   std::is_same_v< mod::reduction_of< mod::Key >::type , mod::reduce::last > );
 // the directions
 CHECK( ( KC{ 0 , 5 , 3 } ).direction() == mod::effect::down );
 CHECK( ( KC{ 0 , 3 , 5 } ).direction() == mod::effect::up );
 CHECK( ( KC{ 0 , 3 , 3 } ).direction() == 0 );
 struct NoOrder
 {
  int x;
  bool operator==( const NoOrder & ) const = default;
  };
 CHECK( ( mod::Assigned< int , NoOrder >{ 0 , { 1 } , { 2 } } ).direction() ==
	( mod::effect::up | mod::effect::down ) );
 CHECK( ( Sh{ -2 } ).direction() == mod::effect::down );
 CHECK( ( Sh{ 2 } ).direction() == mod::effect::up );
 CHECK( ( Sh{ 0 } ).direction() == 0 );
 // the inverses
 CHECK( mod::inverse( Ins{ 1 , 2 , 3 } ) == ( Era{ 1 , 2 , 3 } ) );
 CHECK( mod::inverse( Era{ 1 , 2 , 3 } ) == ( Ins{ 1 , 2 , 3 } ) );
 CHECK( mod::inverse( mod::Inserted< int , int >{ 1 , 2 } ) ==
	( mod::Erased< int , int >{ 1 , 2 } ) );
 CHECK( mod::inverse( mod::Erased< int , int >{ 4 , 2 } ) ==
	( mod::Inserted< int , int >{ 4 , 2 } ) );
 CHECK( mod::inverse( KC{ 1 , 2 , 3 } ) == ( KC{ 1 , 3 , 2 } ) );
 CHECK( mod::inverse( mod::Relocated< int >{ 1 , 2 } ) ==
	( mod::Relocated< int >{ 2 , 1 } ) );
 CHECK( mod::inverse( Sh{ 5 } ) == ( Sh{ -5 } ) );
 }

/*--------------------------------------------------------------------------*/
/*---------------------------- THE OPTIONAL PARTS --------------------------*/
/*--------------------------------------------------------------------------*/

ADS_TEST( "mod-observer-parts" )
{
 // found at compile time
 static_assert( mod::observes< KindSpan , Ins > &&
		! mod::observes< KindSpan , KC > );
 static_assert( mod::observes_span< KindSpan , Ins > &&
		! mod::observes_span< KindSpan , Era > );
 static_assert( mod::observes_span< SpanRec , Ev > );
 static_assert( mod::groups< Grouped > && mod::groups< PlainGrouped > &&
		! mod::groups< Rec > );
 static_assert( mod::refuses< Refuser , KC > && ! mod::refuses< Rec , KC > );
 static_assert( mod::auditable< Auditor , KN > && ! mod::auditable< Rec ,
								    KN > );
 static_assert( mod::masked< Masked > && ! mod::masked< Rec > );
 static_assert( mod::lazy< SumScratch > && ! mod::lazy< Rec > );
 static_assert( mod::observer_of< Rec , Events > &&
		! mod::observer_of< Rec , mod::list< int > > );
 static_assert( mod::counted< Shadow< SumIncremental , SumScratch > > );

 // a static set of every form, then the same attached dynamically
 for( int dyn = 0 ; dyn < 2 ; ++dyn ) {
  Rec r;
  SpanRec sr;
  KindSpan ks;
  Grouped gr;
  PlainGrouped pg;
  Leaver lv;
  Masked mk;
  mk.m = std::uint64_t( 1 ) << mod::index_v< KC , Events >;
  auto run = [ & ]( auto & s ) {
   s.insert( 0 , 10 , 100 );
   s.insert( 1 , 11 , 101 );
   s.setKey( 0 , 12 );
   s.assign( 0 , 7 );  // Leaver leaves here
   s.assign( 0 , 8 );
   {
    auto b = ADS::batch( s );
    s.insert( 2 , 20 , 200 );
    s.insert( 3 , 30 , 300 );
    s.erase( 1 );
    s.setKey( 0 , 13 );
    s.assign( 0 , 9 );
    }
   CHECK( r.one.size() == 10 );
   CHECK( sr.one.size() == 5 && sr.batches.size() == 1 );
   CHECK( sr.batches[ 0 ].size() == 5 );
   // the runs of the insertions: one by one outside, one span inside
   CHECK( ks.runs.size() == 3 && ks.runs[ 2 ].size() == 2 );
   CHECK( ks.erased.size() == 1 && ( ks.erased[ 0 ] == Era{ 1 , 11 , 101 } ) );
   CHECK( gr.events == 2 && gr.begins == 1 && gr.ends == 1 );
   CHECK( gr.last.size == 5 && gr.last.to > gr.last.from );
   CHECK( pg.begins == 1 && pg.ends == 1 );
   CHECK( lv.told == 1 );
   CHECK( mk.told == 2 );  // the changes of key only
   };
  if( dyn == 0 ) {
   Keyed<
     Static< Rec , SpanRec , KindSpan , Grouped , PlainGrouped , Leaver ,
	     Masked > >
     s( 8 , r , sr , ks , gr , pg , lv , mk );
   run( s );
   CHECK( s.subject().mask() != 0 );
   }
  else {
   KD s( 8 );
   for( auto * o : { &r } )
    s.subject().attach( *o );
   s.subject().attach( sr );
   s.subject().attach( ks );
   s.subject().attach( gr );
   s.subject().attach( pg );
   const int l = s.subject().attach( lv );
   s.subject().attach( mk );
   run( s );
   CHECK( ! s.subject().attached( l ) );  // it left
   }
  }

 // the dependencies and the events required, in order
 First f;
 Second g;
 Keyed< Static< First , Second > > s( 2 , f , g );
 s.insert( 0 , 1 , 1 );
 // a static observer through an adapter
 struct Counter
 {
  int n = 0;
  void bump( void ) { ++n; }
  };
 struct Bump
 {
  static void one( Counter & c , const Ins & ) { c.bump(); }
  };
 Counter c;
 Keyed< Static< mod::Via< Counter , Bump > > > t( 2 , c );
 t.insert( 0 , 1 , 1 );
 t.setKey( 0 , 2 );
 CHECK( c.n == 1 );
 static_assert( ! decltype( t )::Subject::listened< KC > );
 }

/*--------------------------------------------------------------------------*/
/*------------------------------ THE POLICIES ------------------------------*/
/*--------------------------------------------------------------------------*/

ADS_TEST( "mod-policies" )
{
 // nobody: no member, every test false at compile time
 static_assert( sizeof( KN::Subject ) == 1 );
 static_assert( ! KN::Subject::listened< Ins > && KN::Subject::none );
 static_assert( ! KN::Subject::dynamic && KD::Subject::dynamic );
 static_assert( Keyed< Static< Rec > >::Subject::listened< KC > );
 static_assert( ! Keyed< Static< KindSpan > >::Subject::listened< KC > );
 static_assert( KD::Subject::listened< KC > );
 KN n( 4 );
 n.insert( 0 , 1 , 2 );
 {
  auto b = ADS::batch( n );
  n.setKey( 0 , 3 );
  auto q = ADS::quiet( n );
  }
 CHECK( n.item( 0 ).key == 3 && n.subject().built() == 0 );
 CHECK( n.subject().version() == 0 && n.subject().depth() == 0 );

 // dynamic: attach, the mask, detach, the contracts
 KD d( 4 );
 CHECK( ! d.subject().live< Ins >() && d.subject().mask() == 0 );
 d.insert( 0 , 1 , 1 );  // nobody: nothing built
 CHECK( d.subject().version() == 0 );
 KindSpan ks;
 Rec r;
 const int a = d.subject().attach( ks );
 CHECK( d.subject().live< Ins >() && ! d.subject().live< KC >() );
 const int b = d.subject().attach( r );
 CHECK( d.subject().live< KC >() );
 d.insert( 1 , 2 , 2 );
 CHECK( ks.runs.size() == 1 && r.one.size() == 1 );
 d.subject().detach( b );
 CHECK( ! d.subject().live< KC >() );
 CHECK_THROWS( d.subject().detach( b ) , contract_violation );
 CHECK_THROWS( d.subject().detach( 7 ) , contract_violation );
 {
  auto bt = ADS::batch( d );
  CHECK_THROWS( d.subject().attach( r ) , contract_violation );
  CHECK_THROWS( d.subject().detach( a ) , contract_violation );
  }
 // an observer that attaches from within on(): refused, by a contract
 struct Attacher
 {
  KD * s = nullptr;
  Rec other;
  bool refused = false;
  void on( const As & ) {
   try {
    s->subject().attach( other );
    }
   catch( const contract_violation & ) {
    refused = true;
    }
   }
  };
 if constexpr( ADS::test::kAllContracts ) {
  Attacher at;
  at.s = &d;
  d.subject().attach( at );
  d.assign( 0 , 5 );
  CHECK( at.refused );
  }

 // both: the static ones first, then the dynamic ones
 std::vector< int > order;
 struct Tag
 {
  std::vector< int > * o;
  int id;
  void on( const Ins & ) { o->push_back( id ); }
  };
 Tag t1{ &order , 1 } , t2{ &order , 2 } , t3{ &order , 3 };
 Keyed< Both< Static< Tag , Tag > > > bo( 4 , t1 , t2 );
 bo.subject().attach( t3 );
 bo.insert( 0 , 0 , 0 );
 CHECK( ( order == std::vector< int >{ 1 , 2 , 3 } ) );
 // Dynamic< L > with the events of the structure
 Keyed< Dynamic< Events > > de( 2 );
 de.insert( 0 , 1 , 1 );

 // the names of the subject: tell() sends as emit(), with and without the
 // undo, wants() is live() while no mute is open, and a mute clears the
 // kinds of the dynamic observers that live() reads, not those of heard()
 KD t( 4 );
 SpanRec tr;
 t.subject().attach( tr );
 CHECK( t.subject().wants< Ins >() && t.subject().live< Ins >() );
 bool undone = false;
 t.subject().tell( Ins{ 0 , 1 , 1 } );
 t.subject().tell( KC{ 0 , 1 , 2 } , [ & ]() noexcept { undone = true; } );
 CHECK( ( tr.one == std::vector< Ev >{ Ins{ 0 , 1 , 1 } ,
				       KC{ 0 , 1 , 2 } } ) &&
	! undone && ( t.subject().built() == 2 ) );
 {
  auto q = ADS::quiet( t );
  CHECK( ! t.subject().wants< Ins >() && ! t.subject().live< Ins >() &&
	 t.subject().heard< Ins >() );
  t.subject().tell( Ins{ 1 , 1 , 1 } );
  }
 CHECK( ( tr.one.size() == 3 ) && ( tr.one[ 2 ] == Ev( mod::Rebuilt{} ) ) );
 KN tn( 1 );
 CHECK( ! tn.subject().wants< Ins >() );
 tn.subject().tell( Ins{ 0 , 1 , 1 } );
 tn.subject().tell( KC{ 0 , 1 , 2 } , []() noexcept { } );
 CHECK( tn.subject().built() == 0 );
 }

/*--------------------------------------------------------------------------*/
/*------------------------------ THE BATCHES -------------------------------*/
/*--------------------------------------------------------------------------*/

ADS_TEST( "mod-batch" )
{
 SpanRec sr;
 Keyed< Static< SpanRec > > s( 8 , sr );
 s.insert( 0 , 1 , 1 );
 s.insert( 1 , 2 , 2 );
 sr.one.clear();
 {
  auto b = ADS::batch( s );
  s.setKey( 0 , 5 );
  {
   auto inner = ADS::batch( s );  // nested: the outer one sends
   CHECK( s.subject().depth() == 2 );
   s.setKey( 0 , 6 );
   s.insert( 2 , 3 , 3 );
   }
  CHECK( sr.batches.empty() && sr.one.empty() );
  s.erase( 1 );
  b.close();
  b.close();  // idempotent
  CHECK( s.subject().depth() == 0 );
  }
 CHECK( sr.batches.size() == 1 );
 const auto & B = sr.batches[ 0 ];
 CHECK( B.size() == 3 );
 CHECK( B[ 0 ] == Ev( KC{ 0 , 1 , 6 } ) );
 CHECK( B[ 1 ] == Ev( Ins{ 2 , 3 , 3 } ) );
 CHECK( B[ 2 ] == Ev( Era{ 1 , 2 , 2 } ) );
 // a batch that cancels out sends nothing, an empty one too
 {
  auto b = ADS::batch( s );
  s.setKey( 0 , 9 );
  s.setKey( 0 , 6 );
  }
 {
  auto b = ADS::batch( s );
  }
 CHECK( sr.batches.size() == 1 );
 // a batch moved keeps its channel
 {
  auto b = ADS::batch( s );
  auto c = std::move( b );
  b.close();  // moved from: nothing
  CHECK( s.subject().depth() == 1 );
  s.assign( 0 , 4 );
  }
 CHECK( sr.batches.size() == 2 && sr.batches[ 1 ].size() == 1 );
 // the bulk events are copied: the span of the caller may die
 using BI = mod::BulkInserted< int >;
 using PE = mod::Permuted< int >;
 using BL = mod::list< BI , PE >;
 struct BulkRec
 {
  std::vector< std::vector< int > > seen;
  void on( const BI & e ) { seen.emplace_back( e.hs.begin() , e.hs.end() ); }
  void on( const PE & e ) {
   seen.emplace_back( e.old_of_new.begin() , e.old_of_new.end() );
   }
  };
 BulkRec br;
 Static< BulkRec >::bind< BL > sub( br );
 sub.open();
 {
  std::vector< int > hs = { 4 , 5 , 6 };
  sub.emit( BI{ std::span< const int >( hs ) } );
  std::vector< int > p = { 2 , 0 , 1 };
  sub.emit( PE{ std::span< const int >( p ) } );
  hs.assign( 3 , -1 );  // the caller changes them
  p.assign( 3 , -1 );
  }
 sub.close( 0 );
 CHECK( br.seen.size() == 2 );
 CHECK( ( br.seen[ 0 ] == std::vector< int >{ 4 , 5 , 6 } ) );
 CHECK( ( br.seen[ 1 ] == std::vector< int >{ 2 , 0 , 1 } ) );
 CHECK( sub.buffered() == 0 );
 }

/*--------------------------------------------------------------------------*/
/*----------------------------- THE COALESCING -----------------------------*/
/*--------------------------------------------------------------------------*/

namespace
{

/// the net effect of B by the default rule of Events
std::vector< Ev > net( const std::vector< Ev > & B )
{
 return(
   mod::coalesce_traits< Events >::coalesce( std::span< const Ev >( B ) ) );
 }

/// an attribute that keeps the least value of a batch
struct Low
{
 using reduction = mod::reduce::min;
 };
/// an attribute that keeps the largest
struct High
{
 using reduction = mod::reduce::max;
 };
/// an attribute whose differences add up
struct Total
{
 using reduction = mod::reduce::sum;
 };

/// a handle whose hashes are all the same
struct Clash
{
 int x;
 bool operator==( const Clash & ) const = default;
 };

}  // end( namespace )

/// the hash of a Clash, 0 for all
template<>
struct std::hash< Clash >
{
 std::size_t operator()( const Clash & ) const { return( 0 ); }
 };

ADS_TEST( "mod-coalesce" )
{
 // an insertion and an erasure cancel, with the changes between them
 CHECK( net( { Ins{ 0 , 1 , 1 } , KC{ 0 , 1 , 2 } , CC{ 0 , 0 , 5 } ,
	       As{ 0 , 1 , 3 } ,
	       Era{ 0 , 2 , 3 } } )
	  .empty() );
 // the changes of key and value fold into the insertion; the cost stays
 CHECK(
   ( net( { Ins{ 0 , 1 , 1 } , KC{ 0 , 1 , 2 } , CC{ 0 , 0 , 5 } ,
	    As{ 0 , 1 , 3 } } ) ==
     std::vector< Ev >{ Ins{ 0 , 2 , 3 } , CC{ 0 , 0 , 5 } } ) );
 // changes then an erasure: the erasure of what there was before
 CHECK( ( net( { KC{ 0 , 1 , 2 } , As{ 0 , 5 , 6 } , KC{ 0 , 2 , 3 } ,
		 Era{ 0 , 3 ,
		      6 } } ) == std::vector< Ev >{ Era{ 0 , 1 , 5 } } ) );
 // an erasure and an insertion: the changes, or nothing if equal
 CHECK( ( net( { Era{ 0 , 1 , 5 } , Ins{ 0 , 2 , 6 } } ) ==
	  std::vector< Ev >{ KC{ 0 , 1 , 2 } , As{ 0 , 5 , 6 } } ) );
 CHECK( ( net( { Era{ 0 , 1 , 5 } , Ins{ 0 , 1 , 7 } } ) ==
	  std::vector< Ev >{ As{ 0 , 5 , 7 } } ) );
 CHECK( net( { Era{ 0 , 1 , 5 } , Ins{ 0 , 1 , 5 } } ).empty() );
 // ... kept as they are when the structure has no change of that kind
 {
  using I2 = mod::Inserted< int , int >;
  using E2 = mod::Erased< int , int >;
  using L2 = mod::list< I2 , E2 >;
  using V2 = mod::variant_t< L2 >;
  const std::vector< V2 > B = { E2{ 0 , 1 } , I2{ 0 , 2 } , E2{ 1 , 4 } ,
				I2{ 1 , 4 } };
  const auto C =
    mod::coalesce_traits< L2 >::coalesce( std::span< const V2 >( B ) );
  CHECK( ( C == std::vector< V2 >{ E2{ 0 , 1 } , I2{ 0 , 2 } } ) );
  }
 // consecutive changes compose; a touch vanishes; other attributes commute
 CHECK( ( net( { KC{ 0 , 1 , 2 } , CC{ 0 , 0 , 4 } , KC{ 0 , 2 , 3 } } ) ==
	  std::vector< Ev >{ KC{ 0 , 1 , 3 } , CC{ 0 , 0 , 4 } } ) );
 CHECK( net( { KC{ 0 , 1 , 2 } , KC{ 0 , 2 , 1 } } ).empty() );
 CHECK( net( { As{ 3 , 4 , 4 } } ).empty() );
 // handles apart, in the order of their first event
 CHECK( ( net( { KC{ 1 , 1 , 2 } , KC{ 0 , 5 , 6 } , KC{ 1 , 2 , 4 } } ) ==
	  std::vector< Ev >{ KC{ 1 , 1 , 4 } , KC{ 0 , 5 , 6 } } ) );
 // the reductions of the attributes
 {
  using L3 =
    mod::list< mod::Changed< Low , int , int > ,
	       mod::Changed< High , int , int > ,
	       mod::Changed< Total , int , int > ,
	       mod::Changed< mod::Value , int , int > >;
  using V3 = mod::variant_t< L3 >;
  using CL = mod::Changed< Low , int , int >;
  using CH = mod::Changed< High , int , int >;
  using CT = mod::Changed< Total , int , int >;
  using CV = mod::Changed< mod::Value , int , int >;
  const std::vector< V3 > B = { CL{ 0 , 9 , 5 } , CL{ 0 , 9 , 7 } ,
				CH{ 1 , 0 , 5 } ,
				CH{ 1 , 0 , 3 } , CT{ 2 , 0 , 5 } ,
				CT{ 2 , 0 , 3 } ,
				CV{ 3 , 0 , 5 } , CV{ 3 , 0 , 3 } };
  const auto C =
    mod::coalesce_traits< L3 >::coalesce( std::span< const V3 >( B ) );
  CHECK( ( C == std::vector< V3 >{ CL{ 0 , 9 , 5 } , CH{ 1 , 0 , 5 } ,
				   CT{ 2 , 0 , 8 } ,
				   CV{ 3 , 0 , 3 } } ) );
  }
 // everything before the last Cleared or Rebuilt is dropped
 CHECK( ( net( { Ins{ 0 , 1 , 1 } , mod::Cleared{} , Ins{ 1 , 2 , 2 } ,
		 mod::Rebuilt{} , KC{ 1 , 2 , 3 } } ) ==
	  std::vector< Ev >{ mod::Rebuilt{} , KC{ 1 , 2 , 3 } } ) );
 CHECK( ( net( { mod::Rebuilt{} , mod::Cleared{} } ) ==
	  std::vector< Ev >{ mod::Cleared{} } ) );
 // the shifts add up, to nothing if they cancel; they bound the runs
 CHECK( ( net( { KC{ 0 , 1 , 2 } , Sh{ 2 } , Sh{ 3 } , KC{ 0 , 7 , 8 } } ) ==
	  std::vector< Ev >{ KC{ 0 , 1 , 2 } , Sh{ 5 } , KC{ 0 , 7 , 8 } } ) );
 CHECK( ( net( { Sh{ 2 } , Sh{ -2 } , KC{ 0 , 1 , 2 } } ) ==
	  std::vector< Ev >{ KC{ 0 , 1 , 2 } } ) );
 // replacements of one attribute are one; relocations bound the runs
 {
  using R = mod::Replaced< mod::Cost >;
  using RL = mod::Relocated< int >;
  using L4 = mod::list< KC , R , RL >;
  using V4 = mod::variant_t< L4 >;
  const std::vector< V4 > B = { KC{ 0 , 1 , 2 } , R{} ,           R{} ,
				RL{ 0 , 5 } ,    KC{ 0 , 2 , 3 } ,
				KC{ 0 , 3 , 4 } };
  const auto C =
    mod::coalesce_traits< L4 >::coalesce( std::span< const V4 >( B ) );
  CHECK( ( C == std::vector< V4 >{ KC{ 0 , 1 , 2 } , R{} , RL{ 0 , 5 } ,
				   KC{ 0 , 2 , 4 } } ) );
  }
 // handles with no hash are not coalesced
 {
  struct NH
  {
   int x;
   bool operator==( const NH & ) const = default;
   };
  using KN2 = mod::KeyChanged< NH , int >;
  using L5 = mod::list< KN2 >;
  using V5 = mod::variant_t< L5 >;
  const std::vector< V5 > B = { KN2{ { 0 } , 1 , 2 } , KN2{ { 0 } , 2 , 3 } };
  CHECK( mod::coalesce_traits< L5 >::coalesce( std::span< const V5 >( B ) )
	   .size() == 2 );
  }
 // values with no == never vanish
 {
  struct NoEq
  {
   int x;
   };
  using AN = mod::Assigned< int , NoEq >;
  using L6 = mod::list< AN >;
  using V6 = mod::variant_t< L6 >;
  const std::vector< V6 > B = { AN{ 0 , { 1 } , { 2 } } ,
				AN{ 0 , { 2 } , { 1 } } };
  CHECK( mod::coalesce_traits< L6 >::coalesce( std::span< const V6 >( B ) )
	   .size() == 1 );
  }
 // handles whose hashes collide stay apart, in the order of their first
 // event: two types of handle of equal hashes, and a hash that gives all
 // the handles one value
 {
  using KI = mod::KeyChanged< int , int >;
  using KL = mod::KeyChanged< long , int >;
  using L7 = mod::list< KI , KL >;
  using V7 = mod::variant_t< L7 >;
  const std::vector< V7 > B = { KI{ 5 , 1 , 2 } , KL{ 5 , 7 , 8 } ,
				KI{ 5 , 2 , 3 } ,
				KL{ 5 , 8 , 9 } };
  CHECK( ( mod::coalesce_traits< L7 >::coalesce( std::span< const V7 >(
	     B ) ) == std::vector< V7 >{ KI{ 5 , 1 , 3 } ,
					 KL{ 5 , 7 , 9 } } ) );
  }
 {
  using KX = mod::KeyChanged< Clash , int >;
  using L8 = mod::list< KX >;
  using V8 = mod::variant_t< L8 >;
  std::vector< V8 > B , want;
  for( int h = 0 ; h < 40 ; ++h )
   B.push_back( KX{ { h } , 0 , 1 } );
  for( int h = 40 ; h-- > 0 ; )
   B.push_back( KX{ { h } , 1 , 2 } );
  for( int h = 0 ; h < 40 ; ++h )
   want.push_back( KX{ { h } , 0 , 2 } );
  CHECK( mod::coalesce_traits< L8 >::coalesce( std::span< const V8 >( B ) ) ==
	 want );
  }
 CHECK( net( {} ).empty() );
 // a long random sequence: replaying the net effect gives the same state
 std::vector< std::optional< std::pair< int , int > > > s0( 16 ) , s1 , s2;
 unsigned x = 7;
 auto rnd = [ & ]( unsigned m ) {
  x = x * 1103515245u + 12345u;
  return( int( ( x >> 16 ) % m ) );
  };
 for( int round = 0 ; round < 200 ; ++round ) {
  s1 = s0;
  std::vector< Ev > B;
  for( int k = 0 ; k < 30 ; ++k ) {
   const int h = rnd( 16 );
   auto & it = s1[ std::size_t( h ) ];
   if( ! it ) {
    it = std::pair< int , int >( rnd( 5 ) , rnd( 5 ) );
    B.push_back( Ins{ h , it->first , it->second } );
    }
   else if( rnd( 3 ) == 0 ) {
    B.push_back( Era{ h , it->first , it->second } );
    it.reset();
    }
   else if( rnd( 2 ) == 0 ) {
    const int k2 = rnd( 5 );
    B.push_back( KC{ h , it->first , k2 } );
    it->first = k2;
    }
   else {
    const int v2 = rnd( 5 );
    B.push_back( As{ h , it->second , v2 } );
    it->second = v2;
    }
   }
  const auto C = net( B );
  CHECK( C.size() <= B.size() );
  s2 = s0;
  for( const auto & e : C )
   std::visit(
     [ & ]( const auto & y ) {
      using Y = std::decay_t< decltype( y ) >;
      if constexpr( ! mod::detail::element< Y > )
       CHECK( false );
      else {
       auto & it = s2[ std::size_t( y.h ) ];
       if constexpr( std::is_same_v< Y , Ins > ) {
	CHECK( ! it );
	it = std::pair< int , int >( y.key , y.value );
        }
       else if constexpr( std::is_same_v< Y , Era > ) {
	CHECK( it && ( it->first == y.key ) && ( it->second == y.value ) );
	it.reset();
        }
       else if constexpr( std::is_same_v< Y , KC > ) {
	CHECK( it && ( it->first == y.from ) );
	it->first = y.to;
        }
       else if constexpr( std::is_same_v< Y , As > ) {
	CHECK( it && ( it->second == y.from ) );
	it->second = y.to;
        }
       else
	CHECK( false );
       }
      } ,
     e );
  CHECK( s2 == s1 );
  s0 = s1;
  }
 }

/*--------------------------------------------------------------------------*/
/*------------------------------- THE ROLLBACK -----------------------------*/
/*--------------------------------------------------------------------------*/

ADS_TEST( "mod-rollback" )
{
 // an observer throws: those told before get the inverse, in reverse
 // order, the structure undoes its change, the exception goes on
 Rec r1 , r3;
 Thrower th;
 Keyed< Both< Static< Rec , Thrower > > > s( 4 , r1 , th );
 s.subject().attach( r3 );
 s.insert( 0 , 1 , 1 );
 th.armed = true;
 CHECK_THROWS( s.insert( 1 , 2 , 2 ) , std::runtime_error );
 CHECK( ! s.item( 1 ).live );
 CHECK( r1.one.size() == 3 && r3.one.size() == 1 );  // r3 never told
 CHECK( r1.one[ 1 ] == Ev( Ins{ 1 , 2 , 2 } ) );
 CHECK( r1.one[ 2 ] == Ev( Era{ 1 , 2 , 2 } ) );
 CHECK_THROWS( s.setKey( 0 , 5 ) , std::runtime_error );
 CHECK( s.item( 0 ).key == 1 );
 CHECK( r1.one.back() == Ev( KC{ 0 , 5 , 1 } ) );
 // a dynamic observer told before the one that throws
 {
  Rec a;
  Thrower t;
  KD d( 4 );
  d.subject().attach( a );
  d.subject().attach( t );
  t.armed = true;
  CHECK_THROWS( d.insert( 0 , 1 , 1 ) , std::runtime_error );
  CHECK( a.one.size() == 2 && ( a.one[ 1 ] == Ev( Era{ 0 , 1 , 1 } ) ) );
  CHECK( ! d.item( 0 ).live );
  }
 // a Keep::Detach returned by the inverse is honored after the rollback
 {
  struct LeaveOnUndo
  {
   int told = 0;
   void on( const KC & ) { ++told; }
   Keep on( const As & ) { return( Keep::Detach ); }
   };
  struct ThrowAs
  {
   void on( const As & ) { throw( std::runtime_error( "as" ) ); }
   };
  LeaveOnUndo lu;
  ThrowAs ta;
  KD d( 2 );
  const int id = d.subject().attach( lu );
  d.subject().attach( ta );
  d.insert( 0 , 1 , 1 );
  CHECK_THROWS( d.assign( 0 , 9 ) , std::runtime_error );
  CHECK( d.item( 0 ).value == 1 && ! d.subject().attached( id ) );
  }
 // a refusal: nothing changes and nobody is told
 Refuser rf;
 Keyed< Static< Refuser > > p( 4 , rf );
 p.insert( 0 , 1 , 1 );
 CHECK_THROWS( p.setKey( 0 , 13 ) , Refused );
 CHECK_THROWS( p.insert( 1 , 13 , 1 ) , Refused );
 CHECK( p.item( 0 ).key == 1 && ! p.item( 1 ).live && rf.told == 1 );
 {
  KD d( 2 );
  Refuser rd;
  d.subject().attach( rd );
  CHECK_THROWS( d.insert( 0 , 13 , 0 ) , Refused );
  CHECK( ! d.item( 0 ).live );
  }
 // a batch that exits by an exception, on an undoable structure: back to
 // its checkpoint, and the observers see nothing
 {
  SpanRec sr;
  Keyed< Static< SpanRec > , true > u( 4 , sr );
  u.insert( 0 , 1 , 1 );
  const auto before = u.items();
  try {
   auto b = ADS::batch( u );
   u.setKey( 0 , 4 );
   u.insert( 1 , 2 , 2 );
   throw( std::runtime_error( "abort" ) );
   }
  catch( const std::runtime_error & ) {
   }
  CHECK( u.items() == before && sr.batches.empty() );
  CHECK( u.subject().depth() == 0 );
  // Batch::rollback(), also nested: the outer batch keeps its events
  {
   auto outer = ADS::batch( u );
   u.assign( 0 , 7 );
   {
    auto inner = ADS::batch( u );
    u.setKey( 0 , 9 );
    inner.rollback();
    }
   CHECK( u.item( 0 ).key == 1 );
   }
  CHECK( sr.batches.size() == 1 && sr.batches[ 0 ].size() == 1 );
  CHECK( sr.batches[ 0 ][ 0 ] == Ev( As{ 0 , 1 , 7 } ) );
  }
 // ... on one that is not: Rebuilt for the observers
 {
  SpanRec sr;
  Keyed< Static< SpanRec > > u( 4 , sr );
  try {
   auto b = ADS::batch( u );
   u.insert( 0 , 1 , 1 );
   throw( std::runtime_error( "abort" ) );
   }
  catch( const std::runtime_error & ) {
   }
  CHECK( u.item( 0 ).live && u.subject().depth() == 0 );
  CHECK( sr.batches.size() == 1 &&
	 ( sr.batches[ 0 ] == std::vector< Ev >{ mod::Rebuilt{} } ) );
  }
 // UndoLog: any structure with apply() becomes undoable
 {
  UndoLog< Events > log;
  SpanRec other;
  Keyed< Static< UndoLog< Events > , SpanRec > > u( 4 , log , other );
  u.insert( 0 , 1 , 10 );
  const std::size_t t = log.checkpoint();
  const auto before = u.items();
  u.setKey( 0 , 2 );
  u.assign( 0 , 20 );
  u.insert( 1 , 3 , 30 );
  u.erase( 0 );
  u.shift( 4 );
  CHECK( log.size() == 6 );
  other.one.clear();
  log.rollback( u , t );
  CHECK( u.items() == before );
  CHECK( log.checkpoint() == t && log.size() == 1 );
  // the other observer gets the net effect of the undo, in one batch
  CHECK( other.one.empty() && other.batches.size() == 1 );
  CHECK( log.size() == 1 );  // the undo is not recorded
  CHECK_THROWS( log.rollback( u , t + 5 ) , contract_violation );
  u.clear();  // no rollback before a Cleared
  CHECK( log.size() == 0 && log.checkpoint() == t );
  CHECK_THROWS( log.rollback( u , t - 1 ) , contract_violation );
  log.rollback( u , t );  // nothing to undo
  }
 }

/*--------------------------------------------------------------------------*/
/*-------------------------------- THE MUTES -------------------------------*/
/*--------------------------------------------------------------------------*/

ADS_TEST( "mod-quiet" )
{
 SpanRec sr;
 Auditor au;
 Keyed< Static< SpanRec , Auditor > > s( 4 , sr , au );
 // a mute: no event, Rebuilt at its end
 {
  auto q = ADS::quiet( s );
  s.insert( 0 , 1 , 1 );
  s.setKey( 0 , 2 );
  CHECK( sr.one.empty() && s.subject().muted() );
  }
 CHECK( ( sr.one == std::vector< Ev >{ mod::Rebuilt{} } ) );
 CHECK( ! s.subject().muted() );
 // no_rebuild: nothing, and the audits at its end
 const int audits = au.audits;
 {
  auto q = ADS::quiet( s , no_rebuild );
  s.setKey( 0 , 3 );
  q.end();
  q.end();  // idempotent
  }
 CHECK( sr.one.size() == 1 &&
	au.audits == audits + int( ADS::test::kAllContracts ) );
 // nested mutes: one Rebuilt at the outermost end, if any asked for it
 {
  auto q1 = ADS::quiet( s , no_rebuild );
  {
   auto q2 = ADS::quiet( s );
   s.setKey( 0 , 4 );
   }
  CHECK( sr.one.size() == 1 );
  }
 CHECK( sr.one.size() == 2 && ( sr.one.back() == Ev( mod::Rebuilt{} ) ) );
 // a mute in a batch: the events collected dropped, Rebuilt at the close
 {
  auto b = ADS::batch( s );
  s.setKey( 0 , 5 );
  {
   auto q = ADS::quiet( s );
   s.setKey( 0 , 6 );
   }
  s.setKey( 0 , 7 );  // after the mute: kept
  }
 CHECK(
   sr.batches.size() == 1 &&
   ( sr.batches[ 0 ] == std::vector< Ev >{ mod::Rebuilt{} ,
					   KC{ 0 , 6 , 7 } } ) );
 // a mute with no_rebuild in a batch keeps what came before it
 {
  auto b = ADS::batch( s );
  s.setKey( 0 , 8 );
  {
   auto q = ADS::quiet( s , no_rebuild );
   s.setKey( 0 , 9 );
   }
  }
 CHECK( sr.batches.size() == 2 &&
	( sr.batches[ 1 ] == std::vector< Ev >{ KC{ 0 , 7 , 8 } } ) );
 // the built events count the muted ones too
 CHECK( s.subject().built() == 9 );
 }

/*--------------------------------------------------------------------------*/
/*------------------------------ THE REVISIONS -----------------------------*/
/*--------------------------------------------------------------------------*/

ADS_TEST( "mod-revisions" )
{
 KindSpan ks;
 Grouped gr;
 Keyed< Both< Static< KindSpan , Grouped > > > s( 8 , ks , gr );
 CHECK( s.subject().version() == 0 );
 s.insert( 0 , 1 , 1 );
 s.insert( 1 , 2 , 2 );
 s.assign( 0 , 5 );  // nobody wants it: no revision
 CHECK( s.subject().revision< Ins >() == 2 );
 CHECK( s.subject().revision< As >() == 0 );
 CHECK( s.subject().version() == 2 );
 s.setKey( 0 , 3 );
 CHECK( s.subject().revision< KC >() == 1 && s.subject().version() == 3 );
 CHECK( s.subject().revision( mod::index_v< KC , Events > ) == 1 );
 // a batch: the revisions of its net events, the range in the group
 {
  auto b = ADS::batch( s );
  s.setKey( 0 , 4 );
  s.setKey( 0 , 5 );
  s.insert( 2 , 3 , 3 );
  s.insert( 3 , 3 , 3 );
  }
 CHECK( s.subject().revision< KC >() == 2 );
 CHECK( s.subject().revision< Ins >() == 4 );
 CHECK( gr.last.from == 3 && gr.last.to == 6 && gr.last.size == 3 );
 // a dynamic observer attached late reads the version
 Rec r;
 s.subject().attach( r );
 const auto v = s.subject().version();
 s.assign( 0 , 6 );
 CHECK( s.subject().version() == v + 1 );
 // the version, a counter of its own, is the sum of the revisions after
 // single events, a batch and the Rebuilt of a mute
 const auto sum = [ & ]( void ) {
  std::uint64_t w = 0;
  for( std::size_t k = 0 ; k < Events::size ; ++k )
   w += s.subject().revision( k );
  return( w );
  };
 CHECK( s.subject().version() == sum() );
 const std::size_t told = r.one.size();
 {
  auto b = ADS::batch( s );
  s.setKey( 1 , 7 );
  s.assign( 1 , 7 );
  s.setCost( 1 , 2 );
  }
 CHECK( ( r.one.size() > told ) &&
	( s.subject().version() == v + 1 + ( r.one.size() - told ) ) &&
	( s.subject().version() == sum() ) );
 const auto w = s.subject().version();
 {
  auto q = ADS::quiet( s );
  s.setKey( 1 , 8 );
  }
 CHECK( ( s.subject().revision< mod::Rebuilt >() == 1 ) &&
	( s.subject().version() == w + 1 ) &&
	( s.subject().version() == sum() ) );
 }

/*--------------------------------------------------------------------------*/
/*------------------------- THE AUDITS AND THE COUNTS ----------------------*/
/*--------------------------------------------------------------------------*/

ADS_TEST( "mod-audit" )
{
 if constexpr( ! ADS::test::kAllContracts )  // the audits, at 3 alone
  return;
 Auditor au;
 Rec r;
 Keyed< Both< Static< Auditor , Rec > > > s( 4 , au , r );
 Auditor ad;
 const int id = s.subject().attach( ad );
 s.insert( 0 , 1 , 1 );
 CHECK( au.audits == 1 && ad.audits == 1 );  // after each event
 {
  auto b = ADS::batch( s );
  s.assign( 0 , 2 );
  s.assign( 0 , 3 );
  CHECK( au.audits == 1 );  // not inside a batch
  }
 CHECK( au.audits == 2 );  // after the batch
 au.ok = false;
 CHECK_THROWS( s.assign( 0 , 4 ) , contract_violation );
 au.ok = true;
 ad.ok = false;
 CHECK_THROWS( s.assign( 0 , 5 ) , contract_violation );
 ad.ok = true;
 // the counts of each observer, at the level of the audits
 const mod::Counts c = s.subject().staticCounts( 1 );
 CHECK( c.events == 3 && c.groups == 1 && c.rebuilds == 0 );
 CHECK( s.subject().staticCounts( 0 ).events == 2 );
 CHECK( s.subject().slotCounts( id ).events == 2 );
 CHECK( s.subject().slotCounts( id ).groups == 1 );
 s.rebuild();
 CHECK( s.subject().staticCounts( 1 ).rebuilds == 1 );
 }

/*--------------------------------------------------------------------------*/
/*------------------------------- CLASS Shadow -----------------------------*/
/*--------------------------------------------------------------------------*/

ADS_TEST( "mod-shadow" )
{
 SumIncremental inc;
 SumScratch scr;
 using Sd = Shadow< SumIncremental , SumScratch >;
 Sd sd( inc , scr );
 Keyed< Static< Sd > > s( 8 , sd );
 s.insert( 0 , 1 , 10 );
 s.insert( 1 , 1 , 20 );
 s.assign( 0 , 15 );
 {
  auto b = ADS::batch( s );
  s.erase( 1 );
  s.insert( 2 , 1 , 7 );
  }
 auto incSum = []( SumIncremental & x ) { return( x.sum ); };
 auto both = [ & ]( auto & o ) {
  if constexpr( std::is_same_v< std::decay_t< decltype( o ) > ,
				SumIncremental > )
   return( o.sum );
  else
   return( o.sum() );
  };
 CHECK( sd.query( both ) == 22 && sd.agree( both ) );
 ( void )( incSum );
 sd.flush();
 CHECK( sd.counts().events == 5 && sd.counts().queries == 2 );
 // a broken observer from scratch: the mismatch is found
 scr.broken = true;
 s.assign( 0 , 30 );
 CHECK( ! sd.agree( both ) );
 CHECK_THROWS( sd.query( both ) , contract_violation );
 CHECK( sd.counts().mismatches == ( ADS::test::kAllContracts ? 2 : 1 ) );
 CHECK( sd.audit( s ) );
 s.clear();
 CHECK( &sd.incremental() == &inc && &sd.scratch() == &scr );
 }

/*--------------------------------------------------------------------------*/
/*------------------------- THE GRAPH OF THE NEW FORM ----------------------*/
/*--------------------------------------------------------------------------*/

ADS_TEST( "mod-observed-graph" )
{
 using LG = ListGraph< long long >;
 using W = WeightChanged< long long >;
 struct Lower
 {
  int n = 0;
  void on( const W & e ) { n += ( e.to < e.from ) ? 1 : 0; }
  };
 struct Nodes
 {
  int n = 0;
  void on( const NodeInserted & ) { ++n; }
  };
 // static, of the new form: only the kinds it wants are built
 LG g( 3 );
 Lower lo;
 ObservedGraph< LG , Static< Lower > > og( g , lo );
 og.insertEdge( 0 , 1 , 5 );
 og.insertEdge( 0 , 1 , 3 );  // a lower weight
 og.setWeight( 0 , 1 , 4 );
 og.insertNode();
 CHECK( lo.n == 1 && og.built() == 2 );
 // nobody: the plain graph, and batch() and quiet() still compile
 ObservedGraph< LG > none( g );
 none.setWeight( 0 , 1 , 1 );
 {
  auto b = ADS::batch( none );
  auto q = ADS::quiet( none , no_rebuild );
  none.insertEdge( 1 , 2 , 1 );
  }
 CHECK( none.built() == 0 && none.mask() == 0 && ! none.listening() );
 CHECK( g.weight( 0 , 1 ) == 1 );
 // dynamic, both forms attached
 struct Old
 {
  int n = 0;
  [[nodiscard]] unsigned mask( void ) const { return( GraphEvents::ALL ); }
  void notify( const GraphEvent< long long > & ) { ++n; }
  void notify( std::span< const GraphEvent< long long > > s ) {
   n += int( s.size() );
   }
  };
 Old old;
 Nodes nd;
 ObservedGraph< LG , Dynamic<> > dg( g );
 dg.attach( old );
 dg.attach( nd );
 dg.insertNode();
 {
  auto b = dg.batch();
  dg.insertNode();
  dg.deleteEdge( 1 , 2 );
  }
 CHECK( old.n == 3 && nd.n == 2 );
 // an observer of the new form attached to the old alias
 Observable< LG > ob( g );
 Nodes n2;
 ob.attach( n2 );
 ob.insertNode();
 CHECK( n2.n == 1 );
 }

// a channel over several structures: one group per observer, whatever the
// structures it observes, the net effect of each, the nesting, and the
// exceptions in the scope and in an observer at the close
ADS_TEST( "mod-channel" )
{
 using Arr = ObservableArray< int , Dynamic<> >;
 using AS = mod::Assigned< std::size_t , int >;
 using LG = ListGraph< long long >;
 using W = WeightChanged< long long >;
 struct Grouped
 {
  int begins = 0 , ends = 0 , depth = 0 , events = 0 , outside = 0 ,
  rebuilt = 0;
  std::vector< std::size_t > sizes;
  void group_begin( const mod::Group & g ) {
   ++begins;
   ++depth;
   sizes.push_back( g.size );
   }
  void group_end( void ) {
   ++ends;
   --depth;
   }
  void seen( void ) {
   ++events;
   outside += depth == 0 ? 1 : 0;
   }
  void on( const AS & ) { seen(); }
  void on( const W & ) { seen(); }
  void on( const KC & ) { seen(); }
  void on( const Ins & ) { seen(); }
  void on( const mod::Rebuilt & ) noexcept { ++rebuilt; }
  };
 // three structures of two kinds, an observer on all of them (also as a
 // static one), another on one
 Grouped x , y;
 Arr a( 4 ) , b( 4 );
 ObservableArray< int , Static< Grouped > > c( 4 , 0 , x );
 LG g( 3 );
 g.insertEdge( 0 , 1 , 5 );
 ObservedGraph< LG , Dynamic<> > og( g );
 a.attach( x );
 b.attach( x );
 og.attach( x );
 a.attach( y );
 {
  auto ch = ADS::channel( a , b , c , og );
  a.set( 0 , 1 );
  a.set( 0 , 2 );  // one net change
  b.set( 1 , 3 );
  c.set( 2 , 4 );
  og.setWeight( 0 , 1 , 7 );
  {
   auto inner = ADS::batch( b );  // nested: it only counts
   b.set( 2 , 4 );
   }
  {
   auto ch2 = ADS::channel( a , og );  // nested too
   a.set( 3 , 5 );
   }
  CHECK( ( x.events == 0 ) && ( x.begins == 0 ) && ( y.events == 0 ) );
  ch.close();
  ch.close();  // idempotent
  }
 CHECK( ( x.begins == 1 ) && ( x.ends == 1 ) && ( x.depth == 0 ) );
 CHECK( ( x.events == 6 ) && ( x.outside == 0 ) );
 CHECK( ( x.sizes.size() == 1 ) && ( x.sizes[ 0 ] == 2 ) );  // that of a
 CHECK( ( y.begins == 1 ) && ( y.ends == 1 ) && ( y.events == 2 ) );
 CHECK( ( a[ 0 ] == 2 ) && ( b[ 2 ] == 4 ) && ( g.weight( 0 , 1 ) == 7 ) );
 // separate batches: a group each
 {
  auto ba = ADS::batch( a );
  auto bb = ADS::batch( b );
  a.set( 1 , 1 );
  b.set( 1 , 1 );
  }
 CHECK( ( x.begins == 3 ) && ( x.ends == 3 ) && ( y.begins == 2 ) );
 // a channel with no change sends nothing; one on a structure that a
 // batch already holds leaves its events to that batch
 {
  auto ch = ADS::channel( a , b );
  }
 CHECK( x.begins == 3 );
 {
  auto outer = ADS::batch( b );
  {
   auto ch = ADS::channel( a , b );
   a.set( 2 , 7 );
   b.set( 3 , 7 );
   }
  CHECK( ( x.begins == 4 ) && ( x.events == 9 ) );  // a alone
  }
 CHECK( ( x.begins == 5 ) && ( x.events == 10 ) && ( x.depth == 0 ) );
 // nobody listens: no member and no code
 static_assert(
   Channel< Keyed< NoObservers > , Keyed< NoObservers > >::silent );
 static_assert( ! Channel< Keyed< NoObservers > , Arr >::silent );
 {
  Keyed< NoObservers > p( 2 ) , q( 2 );
  auto ch = ADS::channel( p , q );
  p.insert( 0 , 1 , 1 );
  q.insert( 1 , 2 , 2 );
  }
 // the scope exits by an exception: the undoable structures go back to
 // their checkpoints and tell nothing, the others send Rebuilt, in one
 // group
 using KU = Keyed< Dynamic<> , true >;
 using KN = Keyed< Dynamic<> >;
 KU u1( 2 ) , u2( 2 );
 KN n1( 2 );
 Grouped z;
 u1.subject().attach( z );
 u2.subject().attach( z );
 n1.subject().attach( z );
 try {
  auto ch = ADS::channel( u1 , u2 , n1 );
  u1.insert( 0 , 1 , 1 );
  u2.insert( 1 , 2 , 2 );
  n1.insert( 0 , 3 , 3 );
  throw( std::runtime_error( "abort" ) );
  }
 catch( const std::runtime_error & ) {
  }
 CHECK( ! u1.item( 0 ).live && ! u2.item( 1 ).live );
 CHECK( ( z.events == 0 ) && ( z.rebuilt == 1 ) );
 CHECK( ( z.begins == 1 ) && ( z.ends == 1 ) );
 // an observer throws at the close: the batches not yet closed go back to
 // their checkpoints, the groups begun end, and the exception goes on
 struct Thrower
 {
  void on( const Ins & ) { throw( std::runtime_error( "observer" ) ); }
  };
 Thrower t;
 KU v1( 2 ) , v2( 2 );
 Grouped w;
 v1.subject().attach( w );
 v1.subject().attach( t );
 v2.subject().attach( w );
 bool thrown = false;
 try {
  auto ch = ADS::channel( v1 , v2 );
  v1.insert( 0 , 1 , 1 );
  v2.insert( 0 , 2 , 2 );
  ch.close();
  }
 catch( const std::runtime_error & ) {
  thrown = true;
  }
 CHECK( thrown && ! v2.item( 0 ).live );
 CHECK( ( w.begins == 1 ) && ( w.ends == 1 ) && ( w.depth == 0 ) );
 }

/*--------------------------------------------------------------------------*/

int main( int argc , char ** argv )
{
 return( ADS::test::main( argc , argv ) );
 }

/*--------------------------------------------------------------------------*/
/*----------------------- THE SUBJECT AS A MEMBER --------------------------*/
/*--------------------------------------------------------------------------*/

namespace
{

/// a model of n values that tells their changes through a SubjectMember
/// of the policy `Policy`, copied and assigned as a value
template< class Policy >
struct Member
{
 using modifications = mod::list< As , mod::Cleared >;
 explicit Member( std::size_t n ) : v( n , 0 ) { }
 std::vector< int > v;
 ADS_NO_UNIQUE_ADDRESS mod::SubjectMember< Policy , modifications > s;
 auto & subject( void ) { return( s.subject() ); }
 void set( std::size_t i , int x ) {
  if( s.template wants< As >() )
   s.tell( As{ int( i ) , v[ i ] , x } );
  v[ i ] = x;
  }
 };

/// an observer that keeps the changes it is told
struct Seen
{
 std::vector< As > got;
 void on( const As & e ) { got.push_back( e ); }
 };

/// the events of a domain whose edges change cost and whose states are
/// blocked and freed, with a note that has no key
struct Raise
{
 int u , v , from , to;
 bool operator==( const Raise & ) const = default;
 };
struct Fall
{
 int u , v , from , to;
 bool operator==( const Fall & ) const = default;
 };
struct Block
{
 int s;
 bool operator==( const Block & ) const = default;
 };
struct Free
{
 int s;
 bool operator==( const Free & ) const = default;
 };
struct Note
{
 int x;
 bool operator==( const Note & ) const = default;
 };
using Net = mod::list< Raise , Fall , Block , Free , Note >;
using NetEv = mod::variant_t< Net >;

/// the key of an event: its edge or its state, none for a note
std::optional< std::uint64_t > netKey( const NetEv & x )
{
 return( std::visit(
   []( const auto & e ) -> std::optional< std::uint64_t > {
    using E = std::decay_t< decltype( e ) >;
    if constexpr( std::is_same_v< E , Raise > || std::is_same_v< E , Fall > )
     return( ( ( std::uint64_t( e.u ) << 32 ) | std::uint32_t( e.v ) ) << 1 );
    else if constexpr( std::is_same_v< E , Block > ||
		       std::is_same_v< E , Free > )
     return( ( std::uint64_t( e.s ) << 1 ) | 1 );
    else
     return( std::nullopt );
    } ,
   x ) );
 }

/// the edge ( u , v ) from a to b, typed by its direction, none if a = b
std::optional< NetEv > netEdge( int u , int v , int a , int b )
{
 if( b > a )
  return( NetEv( Raise{ u , v , a , b } ) );
 if( b < a )
  return( NetEv( Fall{ u , v , a , b } ) );
 return( std::nullopt );
 }

/// the net event of y followed by x of the same key: the edge from the
/// cost before y to the cost after x, a block and a free cancel
std::optional< NetEv > netCompose( const NetEv & y , const NetEv & x )
{
 if( const auto * r = std::get_if< Raise >( &y ) )
  return( netEdge( r->u , r->v , r->from ,
		    std::visit(
		      []( const auto & e ) -> int {
		       if constexpr( requires { e.to; } )
			return( e.to );
		       else
			return( 0 );
		       } ,
		      x ) ) );
 if( const auto * f = std::get_if< Fall >( &y ) )
  return( netEdge( f->u , f->v , f->from ,
		    std::visit(
		      []( const auto & e ) -> int {
		       if constexpr( requires { e.to; } )
			return( e.to );
		       else
			return( 0 );
		       } ,
		      x ) ) );
 if( y.index() == x.index() )
  return( y );            // blocked or freed twice
 return( std::nullopt );  // blocked and freed
 }

/// a hash of the keys that sends them all to one chain
struct Collide
{
 std::size_t operator()( std::uint64_t ) const { return( 0 ); }
 };

/// the key of an event of the domain as a type with no default
/// constructor, which a slot of Pending holds in an optional
struct HardKey
{
 std::uint64_t k;
 explicit HardKey( std::uint64_t x ) : k( x ) { }
 bool operator==( const HardKey & ) const = default;
 auto operator<=>( const HardKey & ) const = default;
 };

/// the key of netKey() as a HardKey
struct HardKeyOf
{
 std::optional< HardKey > operator()( const NetEv & x ) const {
  if( const auto k = netKey( x ) )
   return( HardKey( *k ) );
  return( std::nullopt );
  }
 };

/// the hash of a HardKey
struct HardHash
{
 std::size_t operator()( const HardKey & h ) const {
  return( std::size_t( h.k * 0x9e3779b97f4a7c15ULL ) );
  }
 };

/// the key of netKey(), and the composition of netCompose(), as functors
struct NetKeyOf
{
 std::optional< std::uint64_t > operator()( const NetEv & x ) const {
  return( netKey( x ) );
  }
 };
struct NetComposeOf
{
 std::optional< NetEv > operator()( const NetEv & y , const NetEv & x ) const {
  return( netCompose( y , x ) );
  }
 };

/// an observer of the domain that keeps the events it is told
struct NetSeen
{
 std::vector< NetEv > got;
 void on( const Raise & e ) { got.emplace_back( e ); }
 void on( const Fall & e ) { got.emplace_back( e ); }
 void on( const Block & e ) { got.emplace_back( e ); }
 void on( const Free & e ) { got.emplace_back( e ); }
 void on( const Note & e ) { got.emplace_back( e ); }
 };

}  // end( namespace )

namespace ADS::mod
{

/// the net effect of a batch of the domain below, by coalesceByKey()
template<>
struct coalesce_traits< Net >
{
 static std::vector< NetEv > coalesce( std::span< const NetEv > B ) {
  return( coalesceByKey< Net >( B , netKey , netCompose ) );
  }
 };

}  // end( namespace ADS::mod )

namespace
{

/// a domain whose batches coalesce by its coalesce_traits above
struct Domain
{
 using modifications = Net;
 mod::SubjectMember< Dynamic<> , Net > s;
 auto & subject( void ) { return( s.subject() ); }
 };

}  // end( namespace )

// the subject as a member: with NoObservers no storage and no event; with
// Dynamic<> an observer attached, a copy, a move and an assignment that
// leave the observers where they were, wants() true in a batch for the
// kinds that someone wants, false in a mute and after the detach, the two
// writes of a batch coalesced; with Static< O > the observer called and no
// copy
ADS_TEST( "mod-subject-member" )
{
 using L = mod::list< As , mod::Cleared >;
 static_assert( sizeof( Member< NoObservers > ) ==
		sizeof( std::vector< int > ) );
 static_assert( ! mod::SubjectMember< NoObservers , L >::listened< As > );
 static_assert(
   std::is_copy_constructible_v< mod::SubjectMember< Dynamic<> , L > > );
 static_assert(
   ! std::is_copy_constructible_v< mod::SubjectMember< Static< Seen > ,
						       L > > );
 Member< NoObservers > none( 2 );
 CHECK( ! none.s.wants< As >() );
 none.set( 1 , 3 );
 CHECK( none.v[ 1 ] == 3 );

 Member< Dynamic<> > m( 3 );
 Seen o;
 const int id = m.s.attach( o );
 CHECK( m.s.wants< As >() && ! m.s.wants< mod::Cleared >() );
 m.set( 1 , 7 );
 CHECK( ( o.got.size() == 1 ) && ( o.got[ 0 ].h == 1 ) &&
	( o.got[ 0 ].from == 0 ) && ( o.got[ 0 ].to == 7 ) );
 Member< Dynamic<> > c = m;  // a copy: no observer
 c.set( 2 , 5 );
 CHECK( ( o.got.size() == 1 ) && ! c.s.wants< As >() && ( c.v[ 1 ] == 7 ) );
 Member< Dynamic<> > d( 1 );
 d = m;  // an assignment: the values, not the observers
 d.set( 0 , 4 );
 CHECK( ( o.got.size() == 1 ) && ( d.v.size() == 3 ) );
 m = d;  // m keeps its observer
 m.set( 0 , 6 );
 CHECK( ( o.got.size() == 2 ) && ( o.got[ 1 ].from == 4 ) );
 Member< Dynamic<> > e = std::move( c );  // a move is a copy
 e.set( 0 , 1 );
 CHECK( o.got.size() == 2 );
 {
  auto b = batch( m );
  // a batch collects only the events that someone wants
  CHECK( ! m.s.wants< mod::Cleared >() && m.s.wants< As >() );
  m.set( 2 , 1 );
  m.set( 2 , 2 );
  CHECK( o.got.size() == 2 );
  }
 CHECK( ( o.got.size() == 3 ) && ( o.got[ 2 ].from == 0 ) &&
	( o.got[ 2 ].to == 2 ) );
 {
  auto q = quiet( m , no_rebuild );
  CHECK( ! m.s.wants< As >() );
  m.set( 2 , 9 );
  }
 CHECK( ( o.got.size() == 3 ) && ( m.v[ 2 ] == 9 ) );
 m.s.detach( id );
 CHECK( ! m.s.wants< As >() );

 Seen so;
 mod::SubjectMember< Static< Seen > , L > st( so );
 CHECK( st.wants< As >() && ! st.wants< mod::Cleared >() );
 st.tell( As{ 4 , 0 , 1 } );
 st.tell( mod::Cleared{} );
 CHECK( ( so.got.size() == 1 ) && ( so.got[ 0 ].h == 4 ) );
 // the names of the subject on the member: tell() with the undo, emit()
 // and live() as synonyms, wants() of the subject equal to that of the
 // member
 bool undone = false;
 st.tell( As{ 5 , 1 , 2 } , [ & ]() noexcept { undone = true; } );
 st.emit( As{ 6 , 2 , 3 } );
 CHECK( ( so.got.size() == 3 ) && ( so.got[ 1 ].h == 5 ) &&
	( so.got[ 2 ].h == 6 ) && ! undone );
 CHECK( st.live< As >() && st.subject().wants< As >() &&
	! st.subject().wants< mod::Cleared >() );
 }

// coalesceByKey() with commute_all against the net effect computed by
// hand: the changes of one edge into one, typed by its direction,
// cancelled when they bring the cost back and started again after; a block
// and a free cancel; the notes kept in place; the empty batch and the
// batch of one event; random batches on few edges and states, with the
// keys all in one chain of the hash, whose net effect leads to the same
// costs and states, each key at most once, in the order of its first
// event; a domain whose coalesce_traits is written on it with the
// commutation of its list, attached by a SubjectMember, whose notes are
// barriers
ADS_TEST( "mod-coalesce-by-key" )
{
 const auto run = []( const std::vector< NetEv > & B ) {
  return(
    mod::coalesceByKey< Net >( B , netKey , netCompose ,
			       mod::commute_all() ) );
  };
 CHECK( run( {} ).empty() );
 const std::vector< NetEv > one{ NetEv( Raise{ 0 , 1 , 1 , 2 } ) };
 CHECK( ( run( one ).size() == 1 ) &&
	( std::get< Raise >( run( one )[ 0 ] ).to == 2 ) );
 const std::vector< NetEv > B{ Raise{ 0 , 1 , 1 , 5 } , Block{ 3 } ,
			       Note{ 7 } ,           Fall{ 0 , 1 , 5 , 2 } ,
			       Free{ 3 } ,           Raise{ 2 , 3 , 0 , 4 } ,
			       Fall{ 0 , 1 , 2 , 1 } ,
			       Raise{ 0 , 1 , 1 , 9 } };
 const std::vector< NetEv > C = run( B );
 CHECK( C.size() == 3 );
 CHECK( std::holds_alternative< Raise >( C[ 0 ] ) &&
	( std::get< Raise >( C[ 0 ] ).from == 1 ) &&
	( std::get< Raise >( C[ 0 ] ).to == 9 ) );
 CHECK( std::holds_alternative< Note >( C[ 1 ] ) &&
	( std::get< Note >( C[ 1 ] ).x == 7 ) );
 CHECK( std::holds_alternative< Raise >( C[ 2 ] ) &&
	( std::get< Raise >( C[ 2 ] ).u == 2 ) );

 std::mt19937_64 g( 29 );
 for( std::size_t n : { 1 , 2 , 7 , 64 , 1000 } )
  for( int round = 0 ; round < 4 ; ++round ) {
   // the history: 4 edges of costs 0 to 5 and 3 states, from all 0 and
   // free; each event starts from the state that the ones before leave
   int cost[ 4 ] = { 0 , 0 , 0 , 0 };
   bool blocked[ 3 ] = { false , false , false };
   const int cost0[ 4 ] = { 0 , 0 , 0 , 0 };
   std::vector< NetEv > H;
   while( H.size() < n ) {
    const int k = int( g() % 8 );
    if( k < 4 ) {
     const int to = int( g() % 6 );
     if( const auto e = netEdge( k , k + 1 , cost[ k ] , to ) ) {
      H.push_back( *e );
      cost[ k ] = to;
      }
     }
    else if( k < 7 ) {
     const int st = k - 4;
     H.push_back( blocked[ st ] ? NetEv( Free{ st } ) : NetEv( Block{ st } ) );
     blocked[ st ] = ! blocked[ st ];
     }
    else
     H.push_back( Note{ int( H.size() ) } );
    }
   for( int collide = 0 ; collide < 2 ; ++collide ) {
    const std::vector< NetEv > N =
      collide ? mod::coalesceByKey< Net >( H , netKey , netCompose ,
					   Collide{} ,
					   mod::commute_all() )
	      : run( H );
    CHECK( N.size() <= H.size() );
    int c[ 4 ] = { cost0[ 0 ] , cost0[ 1 ] , cost0[ 2 ] , cost0[ 3 ] };
    bool b[ 3 ] = { false , false , false };
    std::vector< std::uint64_t > keys;
    std::size_t notes = 0;
    for( const NetEv & x : N ) {
     if( const auto k = netKey( x ) ) {
      CHECK( std::find( keys.begin() , keys.end() , *k ) == keys.end() );
      keys.push_back( *k );
      }
     else
      ++notes;
     std::visit(
       [ & ]( const auto & e ) {
	using E = std::decay_t< decltype( e ) >;
	if constexpr( std::is_same_v< E , Raise > ||
		      std::is_same_v< E , Fall > ) {
	 CHECK( c[ e.u ] == e.from );
	 c[ e.u ] = e.to;
	 }
	else if constexpr( std::is_same_v< E , Block > ) {
	 CHECK( ! b[ e.s ] );
	 b[ e.s ] = true;
	 }
	else if constexpr( std::is_same_v< E , Free > ) {
	 CHECK( b[ e.s ] );
	 b[ e.s ] = false;
	 }
        } ,
       x );
     }
    for( int k = 0 ; k < 4 ; ++k )
     CHECK( c[ k ] == cost[ k ] );
    for( int k = 0 ; k < 3 ; ++k )
     CHECK( b[ k ] == blocked[ k ] );
    // the order of the first events of the keys
    std::vector< std::uint64_t > first;
    for( const NetEv & x : H )
     if( const auto k = netKey( x ) )
      if( std::find( first.begin() , first.end() , *k ) == first.end() )
       first.push_back( *k );
    std::size_t at = 0;
    for( std::uint64_t k : keys ) {
     while( ( at < first.size() ) && ( first[ at ] != k ) )
      ++at;
     CHECK( at < first.size() );
     }
    std::size_t h = 0;
    for( const NetEv & x : H )
     h += netKey( x ) ? 0 : 1;
    CHECK( notes == h );
    }
   }

 Domain dm;
 NetSeen ns;
 dm.s.attach( ns );
 {
  auto bt = batch( dm );
  for( const NetEv & x : B )
   std::visit( [ & ]( const auto & e ) { dm.s.tell( e ); } , x );
  CHECK( ns.got.empty() );
  }
 // the note, with no key, is a barrier: the edge 0 and the state 3 start
 // again after it, and the block and the free no longer cancel
 CHECK( ns.got.size() == 6 );
 CHECK( std::holds_alternative< Raise >( ns.got[ 0 ] ) &&
	std::holds_alternative< Block >( ns.got[ 1 ] ) &&
	std::holds_alternative< Note >( ns.got[ 2 ] ) &&
	std::holds_alternative< Raise >( ns.got[ 3 ] ) &&
	std::holds_alternative< Free >( ns.got[ 4 ] ) &&
	std::holds_alternative< Raise >( ns.got[ 5 ] ) );
 CHECK( ( std::get< Raise >( ns.got[ 0 ] ).to == 5 ) &&
	( std::get< Raise >( ns.got[ 3 ] ).from == 5 ) &&
	( std::get< Raise >( ns.got[ 3 ] ).to == 9 ) &&
	( std::get< Raise >( ns.got[ 5 ] ).u == 2 ) );

 // the slots of a key with no default constructor, held in an optional,
 // against those of a key held as it is: the same net events in both
 // orders, the barriers of the note, the keys that cancel and come back,
 // twice on the same holders
 mod::Pending< Net , NetKeyOf , NetComposeOf , DefaultHash< std::uint64_t > >
   plain;
 mod::Pending< Net , HardKeyOf , NetComposeOf , HardHash > hard;
 for( int round = 0 ; round < 2 ; ++round ) {
  for( const mod::Order o : { mod::Order::First , mod::Order::Keys } ) {
   for( const NetEv & x : B ) {
    plain.push( x );
    hard.push( x );
    }
   CHECK( ( plain.size() == hard.size() ) && ! hard.empty() );
   std::vector< NetEv > P;
   plain.take( P , o );
   const auto Q = hard.take( o );
   CHECK( std::equal( P.begin() , P.end() , Q.begin() , Q.end() ) );
   }
  }
 }

// a Pending reused: a run of 2^16 keys, then 3000 runs of one event, each
// of which empties the table key by key (fewer slots than its places over
// 8), new keys and keys of the large run alike, then a large run again;
// the net event of each run, the one pushed, and the large ones complete
ADS_TEST( "mod-pending-reuse" )
{
 mod::Pending< Net , NetKeyOf , NetComposeOf ,
	       DefaultHash< std::uint64_t > > p;
 for( int round = 0 ; round < 2 ; ++round ) {
  for( int i = 0 ; i < 65536 ; ++i )
   p.push( NetEv( Raise{ i , i + 1 , 0 , 1 } ) );
  std::vector< NetEv > big;
  p.take( big );
  CHECK( big.size() == 65536 );
  bool one = true;
  for( int r = 0 ; r < 3000 ; ++r ) {
   const int u = r % 2 ? r : 100000 + r;
   p.push( NetEv( Fall{ u , u + 1 , 1 , 0 } ) );
   std::vector< NetEv > out;
   p.take( out );
   one = one && ( out.size() == 1 ) &&
	 ( out[ 0 ] == NetEv( Fall{ u , u + 1 , 1 , 0 } ) );
   }
  CHECK( one && p.empty() );
  }
 }

namespace
{

using Up = mod::Raised< mod::Cost , int , int >;
using Down = mod::Lowered< mod::Cost , int , int >;
using Both2 = mod::Changed< mod::Cost , int , int >;
using KeyUp = mod::Raised< mod::Key , int , int >;
using KeyDown = mod::Lowered< mod::Key , int , int >;
using Typed = mod::list< Up , Down >;
using Keys = mod::list< mod::Inserted< int , int > , mod::Erased< int , int > ,
			KeyUp , KeyDown >;

/// an observer that keeps the variants of the events of `L` it receives,
/// and the summary of each batch
template< class L >
struct Kept
{
 std::vector< mod::variant_t< L > > got;
 std::vector< mod::Group > groups;
 template< class E >
  requires mod::contains_v< E , L >
 void on( const E & e ) noexcept {
  got.emplace_back( e );
  }
 void group_begin( const mod::Group & g ) { groups.push_back( g ); }
 void group_end( void ) { }
 };

/// the key of a typed change, its handle
struct TypedKey
{
 std::optional< int > operator()( const mod::variant_t< Typed > & x ) const {
  return( std::visit( []( const auto & e ) { return( e.h ); } , x ) );
  }
 };

/// two changes of one handle composed into the net one, nothing if they
/// cancel
struct TypedCompose
{
 std::optional< mod::variant_t< Typed > >
 operator()( const mod::variant_t< Typed > & y ,
	     const mod::variant_t< Typed > & x ) const {
  const auto ends = []( const auto & z ) {
   return( std::visit(
     []( const auto & e ) {
      return( std::pair< int , int >( e.from , e.to ) );
      } ,
     z ) );
   };
  const int h = std::visit( []( const auto & e ) { return( e.h ); } , y );
  const int a = ends( y ).first , b = ends( x ).second;
  if( a < b )
   return( Up{ h , a , b } );
  if( b < a )
   return( Down{ h , a , b } );
  return( std::nullopt );
  }
 };

}  // end( namespace )

// the direction typed in the changes: Raised and Lowered with their static
// effects, mod::effects() and mod::directed, the inverse of a raise, the
// composition of a batch into the net type (and nothing when it comes
// back), an erasure and an insertion of one item into the change of its
// key by its direction, and the summary of a Pending since its last take()
ADS_TEST( "mod-directions" )
{
 static_assert(
   ( mod::effects_of< Up > == mod::effect::up ) &&
   ( mod::effects_of< Down > == mod::effect::down ) &&
   ( mod::effects_of< Both2 > == ( mod::effect::up | mod::effect::down ) ) );
 static_assert(
   std::is_same_v< Both2 ,
		   mod::Changed< mod::Cost , int , int ,
				 mod::effect::up | mod::effect::down > > );
 static_assert( mod::directed< Up > && mod::directed< Both2 > &&
		! mod::directed< mod::Cleared > );
 static_assert(
   std::is_same_v< decltype( mod::inverse( Up{ 0 , 1 , 2 } ) ) , Down > );
 CHECK( ( mod::effects( Up{ 0 , 1 , 3 } ) == mod::effect::up ) &&
	( mod::effects( Both2{ 0 , 3 , 1 } ) == mod::effect::down ) &&
	( mod::effects( Both2{ 0 , 3 , 3 } ) == 0 ) &&
	( mod::effects( mod::Cleared{} ) == mod::effect::all ) );
 CHECK( mod::inverse( Up{ 4 , 1 , 2 } ) == ( Down{ 4 , 2 , 1 } ) );

 // a batch: a rise and a smaller fall, a rise and a larger fall, a rise
 // and the fall back
 Dynamic<>::bind< Typed > sub;
 Kept< Typed > k;
 sub.attach( k );
 sub.open();
 sub.emit( Up{ 0 , 1 , 5 } );
 sub.emit( Down{ 0 , 5 , 2 } );
 sub.emit( Up{ 1 , 1 , 5 } );
 sub.emit( Down{ 1 , 5 , 0 } );
 sub.emit( Up{ 2 , 1 , 3 } );
 sub.emit( Down{ 2 , 3 , 1 } );
 sub.close( 0 );
 CHECK( k.got.size() == 2 );
 CHECK( std::holds_alternative< Up >( k.got[ 0 ] ) &&
	( std::get< Up >( k.got[ 0 ] ) == ( Up{ 0 , 1 , 2 } ) ) );
 CHECK( std::holds_alternative< Down >( k.got[ 1 ] ) &&
	( std::get< Down >( k.got[ 1 ] ) == ( Down{ 1 , 1 , 0 } ) ) );
 CHECK( ( k.groups.size() == 1 ) &&
	( k.groups[ 0 ].effects == ( mod::effect::up | mod::effect::down ) ) &&
	( k.groups[ 0 ].byEffect[ 2 ] == 1 ) &&
	( k.groups[ 0 ].byEffect[ 3 ] == 1 ) );

 // an erasure and an insertion of one item: the change of its key, by its
 // direction
 Dynamic<>::bind< Keys > ks;
 Kept< Keys > kk;
 ks.attach( kk );
 ks.open();
 ks.emit( mod::Erased< int , int >{ 7 , 5 } );
 ks.emit( mod::Inserted< int , int >{ 7 , 9 } );
 ks.emit( mod::Erased< int , int >{ 8 , 5 } );
 ks.emit( mod::Inserted< int , int >{ 8 , 2 } );
 ks.close( 0 );
 CHECK( ( kk.got.size() == 2 ) &&
	( std::get< KeyUp >( kk.got[ 0 ] ) == ( KeyUp{ 7 , 5 , 9 } ) ) &&
	( std::get< KeyDown >( kk.got[ 1 ] ) == ( KeyDown{ 8 , 5 , 2 } ) ) );

 // the summary of a Pending: the effects of the events pushed, also of
 // those that cancel, emptied by take()
 mod::Pending< Typed , TypedKey , TypedCompose , DefaultHash< int > ,
	       mod::commute_listed , mod::EffectSummary >
   p;
 p.on( Up{ 0 , 1 , 4 } );
 p.on( Down{ 0 , 4 , 1 } );  // cancels
 p.on( Up{ 1 , 0 , 1 } );
 CHECK( ( p.size() == 1 ) && ( p.summary().events == 3 ) &&
	( p.summary().effects == ( mod::effect::up | mod::effect::down ) ) &&
	( p.summary().byEffect[ 2 ] == 2 ) &&
	( p.summary().byEffect[ 3 ] == 1 ) );
 CHECK( p.take().size() == 1 );
 CHECK( ( p.summary().events == 0 ) && ( p.summary().effects == 0 ) );
 static_assert( std::is_empty_v< mod::NoSummary > );

 // the classes of a client on top of the effects: a classifier whose class
 // of a change depends on a sense that it holds, given to the holder, the
 // union of the classes and their counts, emptied by take() with the
 // classifier kept, its sense changed between two events
 struct BySense
 {
  int sense = 1;
  unsigned operator()( const Up & ) const { return( sense > 0 ? 1u : 2u ); }
  unsigned operator()( const Down & ) const { return( sense > 0 ? 2u : 1u ); }
  };
 using CS = mod::ClassSummary< BySense , 2 >;
 static_assert( mod::pending_summary< CS , Up > );
 mod::Pending< Typed , TypedKey , TypedCompose , DefaultHash< int > ,
	       mod::commute_listed , CS >
   pc( TypedKey() , TypedCompose() , DefaultHash< int >() ,
       mod::commute_listed() ,
       CS( BySense{ -1 } ) );
 pc.on( Up{ 0 , 1 , 4 } );
 pc.on( Down{ 0 , 4 , 1 } );  // cancels
 pc.on( Up{ 1 , 0 , 1 } );
 CHECK( ( pc.size() == 1 ) && ( pc.summary().classes == 3u ) &&
	( pc.summary().byClass[ 0 ] == 1 ) &&
	( pc.summary().byClass[ 1 ] == 2 ) && ( pc.summary().events == 3 ) &&
	( pc.summary().byEffect[ 2 ] == 2 ) );
 CHECK( pc.take().size() == 1 );
 CHECK( ( pc.summary().classes == 0 ) && ( pc.summary().byClass[ 1 ] == 0 ) &&
	( pc.summary().events == 0 ) &&
	( pc.summary().classify.sense == -1 ) );
 pc.summary().classify.sense = 1;
 pc.on( Up{ 2 , 0 , 1 } );
 CHECK( ( pc.summary().classes == 1u ) && ( pc.summary().byClass[ 0 ] == 1 ) &&
	( pc.summary().byClass[ 1 ] == 0 ) );
 }

/*--------------------------------------------------------------------------*/
/*---------------------------- ONE ENGINE ----------------------------------*/
/*--------------------------------------------------------------------------*/

namespace
{

/// whether the event x of Events is of one item, with a handle
bool hasHandle( const Ev & x )
{
 return( std::visit(
   []( const auto & e ) -> bool { return( requires { e.h; } ); } , x ) );
 }

/// the handle of the event x of one item of Events
int handleOf( const Ev & x )
{
 return( std::visit(
   []( const auto & e ) -> int {
    if constexpr( requires { e.h; } )
     return( e.h );
    else
     return( -1 );
    } ,
   x ) );
 }

/// the net effect of the history B of Events by the rule (1.15), written
/// apart from the engine as the reference of the equivalence: the chains of
/// the handles of a run found by a linear scan, the rules applied by
/// pushNet() and pushGlobal() as by the batches
std::vector< Ev > reference( const std::vector< Ev > & B )
{
 std::size_t i = 0;
 bool nuclear = false;
 for( std::size_t k = 0 ; k < B.size() ; ++k )
  if( std::holds_alternative< mod::Cleared >( B[ k ] ) ||
      std::holds_alternative< mod::Rebuilt >( B[ k ] ) ) {
   i = k;
   nuclear = true;
   }
 std::vector< Ev > C;
 if( nuclear )
  C.push_back( B[ i++ ] );
 while( i < B.size() ) {
  if( ! hasHandle( B[ i ] ) ) {
   mod::detail::pushGlobal< Events >( C , B[ i++ ] );
   continue;
   }
  std::vector< std::pair< int , mod::Chain< Events > > > chains;
  for( ; ( i < B.size() ) && hasHandle( B[ i ] ) ; ++i ) {
   const int h = handleOf( B[ i ] );
   std::size_t c = 0;
   while( ( c < chains.size() ) && ( chains[ c ].first != h ) )
    ++c;
   if( c == chains.size() )
    chains.emplace_back( h , mod::Chain< Events >() );
   std::visit(
     [ & ]( const auto & e ) {
      mod::detail::pushNet< Events >( chains[ c ].second , e );
      } ,
     B[ i ] );
   }
  for( auto & ch : chains )
   for( const Ev & y : ch.second )
    C.push_back( y );
  }
 return( C );
 }

/// a random history of Events on the handles 0 to 3, with values in
/// [ 0 , 3 ), so that touches, cancellations and compositions are common,
/// and a Cleared or a Rebuilt now and then
std::vector< Ev > randomEvents( std::mt19937_64 & g , std::size_t n )
{
 std::vector< Ev > H;
 const auto v = [ & ]( void ) { return( int( g() % 3 ) ); };
 while( H.size() < n ) {
  const int h = int( g() % 4 );
  switch( g() % 16 ) {
   case 0:
   case 1:
   case 2:
    H.push_back( Ins{ h , v() , v() } );
    break;
   case 3:
   case 4:
    H.push_back( Era{ h , v() , v() } );
    break;
   case 5:
   case 6:
   case 7:
    H.push_back( KC{ h , v() , v() } );
    break;
   case 8:
   case 9:
   case 10:
    H.push_back( As{ h , v() , v() } );
    break;
   case 11:
   case 12:
    H.push_back( CC{ h , v() , v() } );
    break;
   case 13:
   case 14:
    H.push_back( Sh{ v() } );
    break;
   default:
    if( g() % 2 )
     H.push_back( mod::Cleared{} );
    else
     H.push_back( mod::Rebuilt{} );
   }
  }
 return( H );
 }

/// netCompose() as a composition that keeps a chain of at most one event
struct NetChain
{
 static constexpr bool chains = true;
 void operator()( mod::Chain< Net > & N , const NetEv & x ) const {
  if( N.empty() ) {
   N.push_back( x );
   return;
   }
  const std::optional< NetEv > y = netCompose( N[ 0 ] , x );
  N.clear();
  if( y )
   N.push_back( *y );
  }
 };

/// a random history of the domain Net: 4 edges of costs 0 to 5, 3 states
/// and the notes, each event from the state that the ones before leave
std::vector< NetEv > randomNet( std::mt19937_64 & g , std::size_t n )
{
 int cost[ 4 ] = { 0 , 0 , 0 , 0 };
 bool blocked[ 3 ] = { false , false , false };
 std::vector< NetEv > H;
 while( H.size() < n ) {
  const int k = int( g() % 8 );
  if( k < 4 ) {
   const int to = int( g() % 6 );
   if( const auto e = netEdge( k , k + 1 , cost[ k ] , to ) ) {
    H.push_back( *e );
    cost[ k ] = to;
    }
   }
  else if( k < 7 ) {
   const int st = k - 4;
   H.push_back( blocked[ st ] ? NetEv( Free{ st } ) : NetEv( Block{ st } ) );
   blocked[ st ] = ! blocked[ st ];
   }
  else
   H.push_back( Note{ int( H.size() ) } );
  }
 return( H );
 }

}  // end( namespace )

// one engine of consolidation under every entry point, on random
// histories: the rule (1.15) of the batches against a reference written
// apart from the engine (the chains of a run found by a linear scan); the
// same rule by coalesceByKey() with the composition of the chains, and by a
// Pending fed online, on the runs of events of items; and, on the domain
// with barriers (the notes, with no key), the composition of two events
// against the same written as a chain of at most one event, by
// coalesceByKey() and by a Pending, with commute_listed and commute_all,
// in the order of the first events and in that of the keys
ADS_TEST( "mod-engine" )
{
 using HK = mod::detail::HandleKey< Events >;
 using PN = mod::detail::PushNet< Events >;
 using HH = mod::detail::HandleHash< Events >;
 static_assert( mod::chain_composition< PN , Events > &&
		mod::chain_composition< NetChain , Net > &&
		! mod::chain_composition< decltype( &netCompose ) , Net > );
 std::mt19937_64 g( 37 );
 for( std::size_t n : { 0 , 1 , 2 , 3 , 8 , 31 , 200 } )
  for( int round = 0 ; round < 25 ; ++round ) {
   const std::vector< Ev > H = randomEvents( g , n );
   const std::vector< Ev > C =
     mod::coalesce_traits< Events >::coalesce( std::span< const Ev >( H ) );
   CHECK( C == reference( H ) );
   CHECK( C.size() <= H.size() );
   // a run of events of items: the batch rule, coalesceByKey() and an
   // online Pending, all on the engine
   std::vector< Ev > I;
   for( const Ev & x : H )
    if( hasHandle( x ) )
     I.push_back( x );
   const std::vector< Ev > R =
     mod::coalesce_traits< Events >::coalesce( std::span< const Ev >( I ) );
   CHECK( R == reference( I ) );
   CHECK(
     ( mod::coalesceByKey< Events >( std::span< const Ev >( I ) , HK() , PN() ,
				     HH() , mod::commute_all() ) == R ) );
   mod::Pending< Events , HK , PN , HH , mod::commute_all > p;
   for( const Ev & x : I )
    p.push( x );
   CHECK( p.size() == R.size() );
   const auto t = p.take();
   CHECK( ( std::vector< Ev >( t.begin() , t.end() ) == R ) );
   CHECK( p.empty() );
   }
 for( std::size_t n : { 0 , 1 , 2 , 7 , 64 , 500 } )
  for( int round = 0 ; round < 10 ; ++round ) {
   const std::vector< NetEv > H = randomNet( g , n );
   const std::span< const NetEv > B( H );
   for( int all = 0 ; all < 2 ; ++all ) {
    const auto one = [ & ]( auto compose , mod::Order o ) {
     std::vector< NetEv > out;
     if( all ) {
      auto q = mod::pending< Net >( netKey , compose , mod::commute_all() );
      q.on( B );
      q.take( out , o );
      }
     else {
      auto q = mod::pending< Net >( netKey , compose , mod::commute_listed() );
      q.on( B );
      q.take( out , o );
      }
     return( out );
     };
    const std::vector< NetEv > K =
      all ? mod::coalesceByKey< Net >( B , netKey , netCompose ,
				       mod::commute_all() )
	  : mod::coalesceByKey< Net >( B , netKey , netCompose );
    const std::vector< NetEv > KC2 =
      all ? mod::coalesceByKey< Net >( B , netKey , NetChain() ,
				       mod::commute_all() )
	  : mod::coalesceByKey< Net >( B , netKey , NetChain() ,
				       mod::commute_listed() );
    CHECK( K == KC2 );
    CHECK( one( netCompose , mod::Order::First ) == K );
    CHECK( one( NetChain() , mod::Order::First ) == K );
    CHECK( one( netCompose , mod::Order::Keys ) ==
	   one( NetChain() , mod::Order::Keys ) );
    }
   }
 }

/*--------------------------------------------------------------------------*/
/*------------------------ COMMUTATION AT RUN TIME -------------------------*/
/*--------------------------------------------------------------------------*/

namespace
{

/// the events of an array of cells: a cell set from a value to another,
/// with its index as key; the cells of a range mapped by v -> 2 v + 1 mod
/// 7, with no key; and a mark with a key of its own, which reads no cell
struct Put
{
 int i , from , to;
 bool operator==( const Put & ) const = default;
 };
struct Scale
{
 int lo , hi;  ///< the cells [ lo , hi )
 bool operator==( const Scale & ) const = default;
 };
struct Mark
{
 int j;
 bool operator==( const Mark & ) const = default;
 };

/// the list that declares its commutation (two cells and a mark with
/// anything) and the one that does not (the ranges are the barriers)
using CellD = mod::list< Put , Scale , Mark >;
using CellN = mod::list< Put , Scale >;

}  // end( namespace )

template<>
struct ADS::mod::commute_traits< CellD >
{
 template< class X , class Y >
 static constexpr bool commutes =
   ( std::is_same_v< X , Put > && std::is_same_v< Y , Put > ) ||
   std::is_same_v< X , Mark > || std::is_same_v< Y , Mark >;
 };

namespace
{

/// the key of a cell event: the cell, the mark beyond them, none for a
/// range
struct CellKey
{
 template< class V >
 std::optional< std::uint64_t > operator()( const V & x ) const {
  return( std::visit(
    []( const auto & e ) -> std::optional< std::uint64_t > {
     using E = std::decay_t< decltype( e ) >;
     if constexpr( std::is_same_v< E , Put > )
      return( std::uint64_t( e.i ) );
     else if constexpr( std::is_same_v< E , Mark > )
      return( std::uint64_t( 1000 + e.j ) );
     else
      return( std::nullopt );
     } ,
    x ) );
  }
 };

/// two sets of one cell into one, none when the cell is back to its value;
/// two marks into one
struct CellCompose
{
 template< class V >
 std::optional< V > operator()( const V & y , const V & x ) const {
  if( const auto * p = std::get_if< Put >( &y ) ) {
   const Put & q = std::get< Put >( x );
   if( p->from == q.to )
    return( std::nullopt );
   return( V( Put{ p->i , p->from , q.to } ) );
   }
  return( y );
  }
 };

/// CellCompose as a chain of at most one event
struct CellChain
{
 static constexpr bool chains = true;
 template< class N , class V >
 void operator()( N & n , const V & x ) const {
  if( n.empty() ) {
   n.push_back( x );
   return;
   }
  const std::optional< V > y = CellCompose()( n[ 0 ] , x );
  n.clear();
  if( y )
   n.push_back( *y );
  }
 };

/// the exact commutation of a set and a range: the cell out of the range
struct CellCommute
{
 template< class V >
 bool operator()( const V & x , const V & y ) const {
  const auto * p = std::get_if< Put >( &x );
  const auto * s = std::get_if< Scale >( &y );
  if( p == nullptr ) {
   p = std::get_if< Put >( &y );
   s = std::get_if< Scale >( &x );
   }
  return( ( p != nullptr ) && ( s != nullptr ) &&
	   ( ( p->i < s->lo ) || ( p->i >= s->hi ) ) );
  }
 };

/// a predicate of constant value
template< bool B >
struct CellConst
{
 template< class V >
 bool operator()( const V & , const V & ) const {
  return( B );
  }
 };

/// the table of CellD as a predicate on the kinds of the events
struct CellTable
{
 template< class V >
 bool operator()( const V & x , const V & y ) const {
  return( std::visit(
    []( const auto & a , const auto & b ) {
     return( mod::commutes_v< CellD , std::decay_t< decltype( a ) > ,
			       std::decay_t< decltype( b ) > > );
     } ,
    x , y ) );
  }
 };

constexpr int kCells = 6;

/// a random history of n events on kCells cells of values 0 to 6, from
/// all 0, each set from the value that the events before leave; marks
/// only if the list has them
template< class L >
std::vector< mod::variant_t< L > > randomCells( std::mt19937_64 & g ,
						std::size_t n )
{
 using V = mod::variant_t< L >;
 int v[ kCells ] = {};
 std::vector< V > H;
 while( H.size() < n ) {
  const int k = int( g() % 10 );
  if( k < kCells ) {
   const int to = int( g() % 7 );
   if( to != v[ k ] ) {
    H.push_back( V( Put{ k , v[ k ] , to } ) );
    v[ k ] = to;
    }
   }
  else if( k < 8 ) {
   const int lo = int( g() % kCells );
   const int hi = lo + 1 + int( g() % std::uint64_t( kCells - lo ) );
   H.push_back( V( Scale{ lo , hi } ) );
   for( int i = lo ; i < hi ; ++i )
    v[ i ] = ( 2 * v[ i ] + 1 ) % 7;
   }
  else if constexpr( mod::contains_v< Mark , L > )
   H.push_back( V( Mark{ int( g() % 3 ) } ) );
  }
 return( H );
 }

/// whether the events of C, from all 0, are each from the value that the
/// ones before leave, and end in the state that those of H leave
template< class V >
bool sameCells( const std::vector< V > & H , const std::vector< V > & C )
{
 const auto run = []( const std::vector< V > & E , int * v ) {
  bool ok = true;
  for( const V & x : E )
   std::visit(
     [ & ]( const auto & e ) {
      using E = std::decay_t< decltype( e ) >;
      if constexpr( std::is_same_v< E , Put > ) {
       ok = ok && ( v[ e.i ] == e.from );
       v[ e.i ] = e.to;
       }
      else if constexpr( std::is_same_v< E , Scale > )
       for( int i = e.lo ; i < e.hi ; ++i )
	v[ i ] = ( 2 * v[ i ] + 1 ) % 7;
      } ,
     x );
  return( ok );
  };
 int a[ kCells ] = {};
 int b[ kCells ] = {};
 return( run( H , a ) && run( C , b ) && std::equal( a , a + kCells , b ) );
 }

}  // end( namespace )

// the commutation decided at run time, commute_by: a set and a range of
// cells that the set is out of cross, one in the range does not; the table
// first and the predicate only for the pairs of kinds that it stops (never
// two sets, never a mark, never the same key, always an event with a key
// against a range); a predicate that is not symmetric rejected at the
// level of the audits; on random histories, with and without the
// declaration of the list, with two events composed into one and as a
// chain, by coalesceByKey() and by a Pending in both orders: the exact
// predicate gives a history from all 0 to the final state, with fewer
// events than the table over the rounds; the predicate false (or the table
// itself as a predicate) gives the net events of the table, true those of
// commute_all, and commute_by on commute_items those of commute_items
ADS_TEST( "mod-commute-by" )
{
 using VD = mod::variant_t< CellD >;
 static_assert(
   mod::commute_policy< mod::commute_by< CellCommute > > &&
   mod::commute_policy< mod::commute_by< CellCommute ,
					 mod::commute_items > > &&
   ! mod::commute_policy< CellCommute > &&
   mod::commute_predicate< CellCommute , CellD > &&
   mod::commute_predicate< CellCommute , CellN > &&
   ! mod::commute_predicate< int , CellD > );
 static_assert( std::is_same_v< decltype( mod::commute_by{ CellCommute() } ) ,
				mod::commute_by< CellCommute > > );

 // a set of the cell 0, a range, a set of the cell 0 again: one net set
 // when the range is [ 2 , 4 ), a barrier when it is [ 0 , 2 )
 for( int in = 0 ; in < 2 ; ++in ) {
  const std::vector< VD > B{ Put{ 0 , 0 , 5 } ,
			     Scale{ in ? 0 : 2 , in ? 2 : 4 } ,
			     Put{ 0 , in ? 4 : 5 , 3 } };
  const auto C = mod::coalesceByKey< CellD >(
    B , CellKey() , CellCompose() , mod::commute_by{ CellCommute() } );
  const auto T = mod::coalesceByKey< CellD >( B , CellKey() , CellCompose() );
  CHECK( T.size() == 3 );
  CHECK( C.size() == ( in ? 3u : 2u ) );
  CHECK( sameCells( B , C ) );
  if( ! in )
   CHECK( ( std::get< Put >( C[ 0 ] ) == Put{ 0 , 0 , 3 } ) &&
	  std::holds_alternative< Scale >( C[ 1 ] ) );
  }

 // the predicate asked only where the table stops: a spy that counts the
 // pairs, each a set with a key against a range
 {
  std::size_t asked = 0 , wrong = 0;
  const auto spy = [ & ]( const auto & x , const auto & y ) {
   ++asked;
   const bool ps = std::holds_alternative< Put >( x ) &&
		   std::holds_alternative< Scale >( y );
   const bool sp = std::holds_alternative< Scale >( x ) &&
		   std::holds_alternative< Put >( y );
   wrong += ( ps || sp ) ? 0 : 1;
   return( CellCommute()( x , y ) );
   };
  std::mt19937_64 g( 41 );
  for( int round = 0 ; round < 20 ; ++round ) {
   const auto H = randomCells< CellD >( g , 64 );
   auto p =
     mod::pending< CellD >( CellKey() , CellCompose() ,
			    mod::commute_by{ spy } );
   p.on( std::span< const VD >( H ) );
   std::vector< VD > C;
   p.take( C );
   CHECK( sameCells( H , C ) );
   const auto HN = randomCells< CellN >( g , 64 );
   CHECK(
     sameCells( HN ,
		mod::coalesceByKey< CellN >( HN , CellKey() , CellCompose() ,
						 mod::commute_by{ spy } ) ) );
   }
  CHECK( ( asked > 0 ) && ( wrong == 0 ) );
  }

 // a predicate that is not symmetric (a set crosses a range, a range never
 // a set): rejected at the level of the audits, followed below it
 {
  const auto lop = []( const auto & x , const auto & ) {
   return( std::holds_alternative< Put >( x ) );
   };
  const std::vector< VD > B{ Put{ 1 , 0 , 2 } , Scale{ 0 , 3 } ,
			     Put{ 1 , 5 , 4 } };
  auto p =
    mod::pending< CellD >( CellKey() , CellCompose() ,
			   mod::commute_by{ lop } );
  p.push( B[ 0 ] );
  p.push( B[ 1 ] );
  CHECK_THROWS( p.push( B[ 2 ] ) , contract_violation );
  if constexpr( ADS_CONTRACTS < 3 ) {
   p.push( B[ 2 ] );
   CHECK( p.size() == 2 );
   }
  }

 // the random histories against the tables
 std::mt19937_64 g( 43 );
 std::size_t byTotal = 0 , tableTotal = 0;
 const auto check = [ & ]< class L >(
		      const std::vector< mod::variant_t< L > > & H ) {
  using V = mod::variant_t< L >;
  const std::span< const V > B( H );
  const auto by = []< class P >( P p ) { return( mod::commute_by{ p } ); };
  const auto K = mod::coalesceByKey< L >( B , CellKey() , CellCompose() );
  const auto A =
    mod::coalesceByKey< L >( B , CellKey() , CellCompose() ,
			     mod::commute_all() );
  const auto I = mod::coalesceByKey< L >( B , CellKey() , CellCompose() ,
					  mod::commute_items() );
  const auto X = mod::coalesceByKey< L >( B , CellKey() , CellCompose() ,
					  by( CellCommute() ) );
  CHECK( sameCells( H , K ) && sameCells( H , X ) );
  CHECK( X == mod::coalesceByKey< L >( B , CellKey() , CellChain() ,
				       by( CellCommute() ) ) );
  byTotal += X.size();
  tableTotal += K.size();
  CHECK( K == mod::coalesceByKey< L >( B , CellKey() , CellCompose() ,
				       by( CellConst< false >() ) ) );
  CHECK( K == mod::coalesceByKey< L >( B , CellKey() , CellChain() ,
				       by( CellConst< false >() ) ) );
  CHECK( A == mod::coalesceByKey< L >( B , CellKey() , CellCompose() ,
				       by( CellConst< true >() ) ) );
  CHECK( I ==
	 mod::coalesceByKey< L >(
	   B , CellKey() , CellCompose() ,
	   mod::commute_by< CellConst< false > , mod::commute_items >() ) );
  if constexpr( std::is_same_v< L , CellD > )
   CHECK( K == mod::coalesceByKey< L >( B , CellKey() , CellCompose() ,
					by( CellTable() ) ) );
  // a Pending fed online, in both orders
  for( const mod::Order o : { mod::Order::First , mod::Order::Keys } ) {
   auto p =
     mod::pending< L >( CellKey() , CellCompose() ,
			by( CellConst< false >() ) );
   auto q =
     mod::pending< L >( CellKey() , CellCompose() , mod::commute_listed() );
   auto r = mod::pending< L >( CellKey() , CellCompose() ,
			       by( CellCommute() ) );
   p.on( B );
   q.on( B );
   r.on( B );
   std::vector< V > P , Q , R;
   p.take( P , o );
   q.take( Q , o );
   r.take( R , o );
   CHECK( P == Q );
   CHECK( R.size() == X.size() );
   if( o == mod::Order::First )
    CHECK( R == X );
   }
  };
 for( std::size_t n : { 0 , 1 , 2 , 3 , 8 , 31 , 200 } )
  for( int round = 0 ; round < 25 ; ++round ) {
   check.template operator()< CellD >( randomCells< CellD >( g , n ) );
   check.template operator()< CellN >( randomCells< CellN >( g , n ) );
   }
 CHECK( byTotal < tableTotal );

 // on the domain Net, which declares no commutation (the notes, with no
 // key, the barriers): the predicate false is the table, true commute_all
 for( std::size_t n : { 0 , 1 , 7 , 64 , 500 } )
  for( int round = 0 ; round < 10 ; ++round ) {
   const std::vector< NetEv > H = randomNet( g , n );
   const std::span< const NetEv > B( H );
   CHECK( mod::coalesceByKey< Net >( B , netKey , netCompose ) ==
	  mod::coalesceByKey< Net >(
	    B , netKey , netCompose ,
	    mod::commute_by{ CellConst< false >() } ) );
   CHECK(
     mod::coalesceByKey< Net >( B , netKey , netCompose ,
				mod::commute_all() ) ==
     mod::coalesceByKey< Net >( B , netKey , netCompose ,
				mod::commute_by{ CellConst< true >() } ) );
   }
 }

/*--------------------------------------------------------------------------*/
/*------------------------ NO ALLOCATION PER BATCH -------------------------*/
/*--------------------------------------------------------------------------*/

namespace
{

using BulkIns = mod::BulkInserted< int >;
using CountedEvents = mod::list< Ins , Era , As , BulkIns , mod::Rebuilt >;

/// an observer of CountedEvents that counts the items it is told of
struct Tally
{
 std::size_t n = 0;
 void on( const Ins & ) { ++n; }
 void on( const Era & ) noexcept { ++n; }
 void on( const As & ) { ++n; }
 void on( const BulkIns & e ) { n += e.hs.size(); }
 };

/// a structure that tells CountedEvents through a SubjectMember of the
/// policy `Policy`
template< class Policy >
struct Counted
{
 using modifications = CountedEvents;
 template< class... O >
 explicit Counted( O &... o ) : s( o... ) { }
 ADS_NO_UNIQUE_ADDRESS mod::SubjectMember< Policy , CountedEvents > s;
 auto & subject( void ) { return( s.subject() ); }
 };

}  // end( namespace )

// no allocation per batch in the steady state: 1000 batches of the same
// shape (insertions, changes folded into them, erasures that cancel some,
// two bulk insertions whose handles the batch copies) with one static and
// one dynamic observer allocate nothing after the first, which leaves the
// subject the memory of its flush; shrink() gives it back, and the next
// batch takes it again and is delivered as before
ADS_TEST( "mod-no-allocation" )
{
 Tally st , dy;
 Counted< Both< Static< Tally > > > c( st );
 c.subject().attach( dy );
 std::vector< int > bulk( 16 );
 for( std::size_t i = 0 ; i < bulk.size() ; ++i )
  bulk[ i ] = int( i );
 const auto one = [ & ]( void ) {
  auto b = batch( c );
  for( int h = 0 ; h < 8 ; ++h )
   c.s.tell( Ins{ h , h , 0 } );
  for( int h = 0 ; h < 8 ; ++h )
   c.s.tell( As{ h , 0 , h + 1 } );
  for( int h = 0 ; h < 4 ; ++h )
   c.s.tell( Era{ h , h , h + 1 } );
  c.s.tell( BulkIns{ std::span< const int >( bulk ) } );
  c.s.tell( BulkIns{ std::span< const int >( bulk ).first( 8 ) } );
  };
 one();  // the memory of the flush, kept for the next batches
 const std::size_t per = 4 + 16 + 8;
 CHECK( ( st.n == per ) && ( dy.n == per ) );
 news.store( 0 );
 countNews.store( true );
 for( int k = 1 ; k < 1000 ; ++k )
  one();
 countNews.store( false );
 CHECK( news.load() == 0 );
 CHECK( ( st.n == 1000 * per ) && ( dy.n == 1000 * per ) );
 c.subject().shrink();
 one();
 CHECK( ( st.n == 1001 * per ) && ( dy.n == 1001 * per ) );
 // the shrink of NoObservers and of a holder emptied
 Counted< NoObservers > none;
 none.subject().shrink();
 auto p = mod::pending< Net >( netKey , netCompose );
 p.push( NetEv( Raise{ 0 , 1 , 0 , 3 } ) );
 CHECK( p.take().size() == 1 );
 p.shrink();
 CHECK( p.empty() );
 }

/*--------------------------------------------------------------------------*/
/*--------------------------- THE FAULTS OF THE OBSERVERS ------------------*/
/*--------------------------------------------------------------------------*/

namespace
{

/// throws at every event when armed, and counts the Rebuilt it gets
struct Faulty
{
 bool armed = true;
 int told = 0 , rebuilt = 0;
 void on( const Ins & ) { hit(); }
 void on( const KC & ) { hit(); }
 void on( const CC & ) { hit(); }
 void on( const mod::Rebuilt & ) noexcept { ++rebuilt; }
 void hit( void ) {
  if( armed )
   throw( std::runtime_error( "faulty" ) );
  ++told;
  }
 };


/// told the changes of key, which throws at the second (the inverse of
/// the first, when the observer after it throws)
struct ThrowsAtInverse
{
 int told = 0 , rebuilt = 0;
 void on( const KC & ) {
  if( ++told == 2 )
   throw( std::runtime_error( "inverse" ) );
  }
 void on( const mod::Rebuilt & ) noexcept { ++rebuilt; }
 };

/// appends its number to a log at each event
struct Logger
{
 std::vector< int > * log = nullptr;
 int me = 0;
 void on( const As & ) { log->push_back( me ); }
 };

}  // end( namespace )

// an observer that throws, attached before the others: the others are
// told all the same, in a batch and out of one, the one that threw gets
// Rebuilt (or is marked as missed if it does not hear it), the first
// exception goes on from close(), and the destructors of a batch, of a
// mute and of a channel throw nothing, so that they unwind together
ADS_TEST( "mod-faults" )
{
 static_assert( std::is_nothrow_destructible_v< Batch< KD > > );
 static_assert( std::is_nothrow_destructible_v< Quiet< KD > > );
 // dynamic, the thrower first, in a batch closed by close()
 {
  Faulty f;
  Rec r;
  KD d( 4 );
  const int idf = d.subject().attach( f );
  d.subject().attach( r );
  bool thrown = false;
  try {
   auto b = ADS::batch( d );
   d.insert( 0 , 1 , 1 );
   d.insert( 1 , 2 , 2 );
   b.close();
   }
  catch( const std::runtime_error & ) {
   thrown = true;
   }
  CHECK( thrown && ( r.one.size() == 2 ) );
  CHECK( ( f.rebuilt == 1 ) && ! d.subject().missed( idf ) );
  CHECK( d.subject().depth() == 0 );
  // the destructor: nothing goes on, the others told all the same
  {
   auto b = ADS::batch( d );
   d.setKey( 0 , 5 );
   }
  CHECK( ( r.one.size() == 3 ) && ( f.rebuilt == 2 ) );
  // out of a batch, a change with no undo: the others told, then the
  // exception
  CHECK_THROWS( d.setCost( 0 , 6 ) , std::runtime_error );
  CHECK( ( r.one.size() == 4 ) && ( f.rebuilt == 3 ) );
  CHECK( d.item( 0 ).cost == 6 );
  // a change with its undo: the strong guarantee, nobody after it told
  CHECK_THROWS( d.setKey( 0 , 7 ) , std::runtime_error );
  CHECK( ( r.one.size() == 4 ) && ( d.item( 0 ).key == 5 ) );
  }
 // static, the thrower first
 {
  Faulty f;
  Rec r;
  Keyed< Static< Faulty , Rec > > s( 4 , f , r );
  {
   auto b = ADS::batch( s );
   s.insert( 0 , 1 , 1 );
   }
  CHECK( ( r.one.size() == 1 ) && ( f.rebuilt == 1 ) );
  CHECK( ! s.subject().missedStatic( 0 ) );
  CHECK_THROWS( s.setCost( 0 , 3 ) , std::runtime_error );
  CHECK( ( r.one.size() == 2 ) && ( f.rebuilt == 2 ) );
  }
 // a thrower that does not hear Rebuilt stays missed, until cleared
 {
  Thrower t;
  Rec r;
  KD d( 4 );
  const int id = d.subject().attach( t );
  d.subject().attach( r );
  t.armed = true;
  {
   auto b = ADS::batch( d );
   d.insert( 0 , 1 , 1 );
   }
  CHECK( ( r.one.size() == 1 ) && d.subject().missed( id ) );
  d.subject().clearMissed( id );
  CHECK( ! d.subject().missed( id ) );
  }
 // the inverse that throws: the observer gets Rebuilt on the structure as
 // it was before the change
 {
  ThrowsAtInverse a;
  Thrower t;
  KD d( 2 );
  const int ida = d.subject().attach( a );
  d.subject().attach( t );
  d.insert( 0 , 1 , 1 );
  t.armed = true;
  CHECK_THROWS( d.setKey( 0 , 4 ) , std::runtime_error );
  CHECK( ( d.item( 0 ).key == 1 ) && ( a.rebuilt == 1 ) );
  CHECK( ! d.subject().missed( ida ) );
  }
 // a batch whose close throws inside a mute of another structure, and
 // an exception of the scope through a mute and a batch: nothing escapes
 // the destructors, and the exception of the scope goes on
 {
  Faulty f;
  KD d( 2 ) , e( 2 );
  d.subject().attach( f );
  {
   auto q = ADS::quiet( e );
   auto b = ADS::batch( d );
   d.insert( 0 , 1 , 1 );
   }
  CHECK( ( f.rebuilt == 1 ) && ! e.subject().muted() );
  std::string what;
  try {
   auto q = ADS::quiet( d );
   auto b = ADS::batch( d );
   d.insert( 1 , 2 , 2 );
   throw( std::runtime_error( "scope" ) );
   }
  catch( const std::runtime_error & x ) {
   what = x.what();
   }
  CHECK( ( what == "scope" ) && ( d.subject().depth() == 0 ) );
  CHECK( ! d.subject().muted() );
  }
 }

// the numbers of the observers detached are given again: the slots are at
// most the observers attached at once, and the observers are told in the
// order of their attachment
ADS_TEST( "mod-slot-reuse" )
{
 KD d( 2 );
 d.insert( 0 , 1 , 1 );
 std::vector< int > log;
 Logger a{ &log , 0 } , b{ &log , 1 } , c{ &log , 2 } , e{ &log , 3 };
 for( int i = 0 ; i < 1000 ; ++i )
  d.subject().detach( d.subject().attach( a ) );
 CHECK( d.subject().slotCapacity() == 1 );
 const int ia = d.subject().attach( a );
 const int ib = d.subject().attach( b );
 d.subject().attach( c );
 d.subject().detach( ib );
 const int ie = d.subject().attach( e );
 CHECK( ( ie == ib ) && ( d.subject().slotCapacity() == 3 ) );
 d.assign( 0 , 2 );
 CHECK( log == std::vector< int >( { 0 , 2 , 3 } ) );
 // the same in a batch
 log.clear();
 {
  auto bt = ADS::batch( d );
  d.assign( 0 , 3 );
  }
 CHECK( log == std::vector< int >( { 0 , 2 , 3 } ) );
 d.subject().detach( ia );
 CHECK( ! d.subject().attached( ia ) );
 // a Keep::Detach frees the slot as well
 Leaver lv;
 const int il = d.subject().attach( lv );
 d.assign( 0 , 4 );
 CHECK( ( lv.told == 1 ) && ! d.subject().attached( il ) );
 CHECK( d.subject().attach( a ) == il );
 }

namespace
{

/// records every event, and at the insertion of the item 2 erases it
/// through \f$ \mathit{erase} \f$, once
struct Eraser
{
 std::function< void( int ) > erase;
 std::vector< Ev > one;
 template< class E >
  requires mod::contains_v< E , Events >
 void on( const E & e ) noexcept( ! std::is_same_v< E , Ins > ) {
  one.push_back( Ev( e ) );
  if constexpr( std::is_same_v< E , Ins > )
   if( e.h == 2 )
    erase( 2 );
  }
 };

/// at its first group, changes the structure and attaches another
/// observer, against the precondition of attach()
struct Attacher
{
 KD * d = nullptr;
 Rec * b = nullptr;
 int groups = 0 , rebuilt = 0 , id = -1;
 void group_begin( const mod::Group & ) { ++groups; }
 void group_end( void ) { }
 void on( const As & ) { act(); }
 void on( std::span< const Ev > ) { act(); }
 void on( const mod::Rebuilt & ) noexcept { ++rebuilt; }
 void act( void ) {
  if( id != -1 )
   return;
  id = -2;
  d->assign( 1 , 5 );
  id = d->subject().attach( *b );
  }
 };

/// logs the assignments, and leaves at the first change of a cost
struct Quitter
{
 std::vector< int > * log = nullptr;
 int me = 0;
 Keep on( const As & ) {
  log->push_back( me );
  return( Keep::Yes );
  }
 Keep on( const CC & ) { return( Keep::Detach ); }
 };

/// logs the assignments, and at the first one tells a change of a cost at
/// once, a delivery inside the delivery
struct Teller
{
 KD * d = nullptr;
 std::vector< int > * log = nullptr;
 int me = 0;
 bool done = false;
 void on( const As & ) {
  log->push_back( me );
  if( ! std::exchange( done , true ) )
   d->subject().now( CC{ 0 , 0 , 1 } );
  }
 };

/// throws at a change of a cost
struct CostThrower
{
 int rebuilt = 0;
 void on( const CC & ) { throw( std::runtime_error( "nested" ) ); }
 void on( const mod::Rebuilt & ) noexcept { ++rebuilt; }
 };

/// at a change of a cost assigns the item 1, once
struct CostChanger
{
 KD * d = nullptr;
 bool done = false;
 void on( const CC & ) {
  if( ! std::exchange( done , true ) )
   d->assign( 1 , 7 );
  }
 };

using KU = Keyed< Dynamic<> , true >;

/// at the insertion of the item 3 changes its cost, then assigns it in a
/// batch that it rolls back
struct Undoer
{
 KU * d = nullptr;
 void on( const Ins & e ) {
  if( e.h != 3 )
   return;
  d->setCost( 3 , 9 );
  auto b = ADS::batch( *d );
  d->assign( 3 , 7 );
  b.rollback();
  }
 };

/// the kinds of the events \f$ v \f$, in their order
std::vector< std::size_t > kindsOf( const std::vector< Ev > & v )
{
 std::vector< std::size_t > k;
 for( const auto & e : v )
  k.push_back( e.index() );
 return( k );
 }

}  // end( namespace )

// a change made by an observer inside a delivery is collected as in a
// batch and sent coalesced right after it, so that every observer hears
// it after the event that caused it; the deliveries inside a delivery
// (now()) free no slot and move no observer of the outer one; attach()
// stays refused until the outermost delivery ends
ADS_TEST( "mod-reentrant" )
{
 const std::vector< std::size_t > insErase{ mod::index_v< Ins , Events > ,
					    mod::index_v< Era , Events > };
 // the observer after the one that erases hears the insertion first, out
 // of a batch and in one, dynamic and static
 {
  KD d( 4 );
  Eraser x{ [ & ]( int h ) { d.erase( h ); } , {} };
  Rec r;
  d.subject().attach( x );
  d.subject().attach( r );
  d.insert( 2 , 1 , 1 );
  CHECK( kindsOf( r.one ) == insErase );
  CHECK( kindsOf( x.one ) == insErase );
  CHECK( ! d.item( 2 ).live && ( d.subject().buffered() == 0 ) );
  CHECK( ( d.subject().depth() == 0 ) && ( d.subject().version() == 2 ) );
  r.one.clear();
  {
   auto b = ADS::batch( d );
   d.insert( 2 , 3 , 3 );
   }
  CHECK( kindsOf( r.one ) == insErase );
  }
 {
  Eraser x;
  Rec r;
  Keyed< Static< Eraser , Rec > > s( 4 , x , r );
  x.erase = [ & ]( int h ) { s.erase( h ); };
  s.insert( 2 , 1 , 1 );
  CHECK( ( kindsOf( r.one ) == insErase ) && ! s.item( 2 ).live );
  }
 // a nested change, then attach() in a batch and out of one: refused when
 // the contracts are checked, else the observer attached with no slot
 // moved under the delivery, which reads the slots again after each call
 for( const bool inBatch : { true , false } ) {
  KD d( 4 );
  Rec r , b;
  Attacher a{ &d , &b };
  d.subject().attach( a );
  d.subject().attach( r );  // the slots full: one more moves them
  bool refused = false;
  try {
   if( inBatch ) {
    auto bt = ADS::batch( d );
    d.assign( 0 , 1 );
    bt.close();
    }
   else
    d.assign( 0 , 1 );
   }
  catch( const contract_violation & ) {
   refused = true;
   }
  CHECK( refused == ( ADS_CONTRACTS >= 1 ) );
  // the change, then the nested one; out of a batch, a refusal undoes the
  // change (the strong guarantee), and the nested one, which the
  // structure keeps, is told all the same
  const bool undone = refused && ! inBatch;
  CHECK( r.one.size() == ( undone ? 1u : 2u ) );
  if( ! undone )
   CHECK( std::get< As >( r.one[ 0 ] ).h == 0 );
  CHECK( std::get< As >( r.one.back() ).h == 1 );
  CHECK( ( d.item( 0 ).value == ( undone ? 0 : 1 ) ) &&
	 ( d.item( 1 ).value == 5 ) );
  if( refused )
   CHECK( ( a.id == -2 ) && ( a.rebuilt == ( inBatch ? 1 : 0 ) ) &&
	  b.one.empty() );
  else
   CHECK( d.subject().attached( a.id ) && ( b.one.size() == 1 ) );
  }
 // an observer that leaves inside a delivery inside the delivery: the
 // observers after it in the outer one are told all the same, once
 {
  KD d( 2 );
  std::vector< int > log;
  Quitter q{ &log , 0 };
  Teller t{ &d , &log , 1 };
  Logger z{ &log , 2 };
  const int iq = d.subject().attach( q );
  d.subject().attach( t );
  d.subject().attach( z );
  d.assign( 0 , 1 );
  CHECK( log == std::vector< int >( { 0 , 1 , 2 } ) );
  CHECK( ! d.subject().attached( iq ) && ( d.subject().attach( q ) == iq ) );
  }
 // an observer that throws inside the delivery inside the delivery: the
 // thrower gets Rebuilt there, and its exception goes on through the
 // observer of the outer change, which has its undo (the strong
 // guarantee: undone, nobody after it told)
 {
  KD d( 2 );
  std::vector< int > log;
  Teller t{ &d , &log , 0 };
  CostThrower c;
  Logger z{ &log , 1 };
  d.subject().attach( t );
  d.subject().attach( c );
  d.subject().attach( z );
  CHECK_THROWS( d.assign( 0 , 1 ) , std::runtime_error );
  CHECK( ( log == std::vector< int >( { 0 } ) ) && ( c.rebuilt == 1 ) );
  CHECK( ( d.item( 0 ).value == 0 ) && ( d.subject().buffered() == 0 ) );
  }
 // an observer that changes the structure inside the delivery inside the
 // delivery: the change heard after the outer event, by everyone (the
 // event of now() itself is told at once)
 {
  KD d( 2 );
  std::vector< int > log;
  Teller t{ &d , &log , 0 };
  CostChanger c{ &d };
  Rec r;
  d.subject().attach( t );
  d.subject().attach( c );
  d.subject().attach( r );
  d.assign( 0 , 1 );
  CHECK( r.one.size() == 3 );  // the cost, the assignment, the nested one
  CHECK( std::holds_alternative< CC >( r.one[ 0 ] ) );
  CHECK( std::get< As >( r.one[ 1 ] ).h == 0 );
  CHECK( std::get< As >( r.one[ 2 ] ).h == 1 );
  CHECK( ( d.item( 1 ).value == 7 ) && ( d.subject().buffered() == 0 ) );
  }
 // a batch rolled back by an observer inside a delivery: its events
 // dropped, those collected before it kept and sent after the delivery
 {
  KU d( 4 );
  Undoer u{ &d };
  Rec r;
  d.subject().attach( u );
  d.subject().attach( r );
  d.insert( 3 , 1 , 1 );
  CHECK( kindsOf( r.one ) ==
	 std::vector< std::size_t >(
	   { mod::index_v< Ins , Events > , mod::index_v< CC , Events > } ) );
  CHECK( ( d.item( 3 ).value == 1 ) && ( d.item( 3 ).cost == 9 ) );
  CHECK( d.subject().depth() == 0 );
  }
 // with an observer kept from hearing: the change made at the close of
 // the batch keeps the set of the observers kept, which does not hear it
 {
  KD d( 4 );
  Eraser x{ [ & ]( int h ) { d.erase( h ); } , {} };
  Rec r , k;
  d.subject().attach( x );
  d.subject().attach( r );
  const int ik = d.subject().attach( k );
  {
   auto b = ADS::batch( d );
   d.insert( 2 , 1 , 1 );
   d.subject().inhibitAt( ik );
   }
  CHECK( kindsOf( r.one ) == insErase );
  CHECK( kindsOf( k.one ) ==
	 std::vector< std::size_t >( { mod::index_v< Ins , Events > } ) );
  d.subject().releaseAt( ik );
  d.insert( 1 , 1 , 1 );
  CHECK( k.one.size() == 2 );
  }
 }

/*--------------------------------------------------------------------------*/
/*------------------------ THE COMPLETENESS OF EVENTS ----------------------*/
/*--------------------------------------------------------------------------*/

namespace
{

/// a view: it reads the insertions, and is told every other change that
/// it has no on() for as Rebuilt
struct View
{
 static constexpr bool view = true;
 int ins = 0 , rebuilt = 0;
 void on( const Ins & ) { ++ins; }
 void on( const mod::Rebuilt & ) noexcept { ++rebuilt; }
 };

/// a view that ignores the shifts on purpose
struct ShiftBlind
{
 static constexpr bool view = true;
 using ignores_modifications = mod::list< Sh >;
 int rebuilt = 0;
 void on( const mod::Rebuilt & ) noexcept { ++rebuilt; }
 };

/// leaves at the insertions, and counts the erasures it hears
struct LeavesAtInsertion
{
 int erased = 0;
 Keep on( const Ins & ) { return( Keep::Detach ); }
 void on( const Era & ) noexcept { ++erased; }
 };

/// reads the structure at an erasure after the item is gone
struct ReadsAfter
{
 static constexpr mod::Timing reads_erasures = mod::Timing::After;
 int erased = 0;
 void on( const Era & ) noexcept { ++erased; }
 };

}  // end( namespace )

ADS_TEST( "mod-view" )
{
 // a view hears every change: its own kinds by their on(), the others
 // as Rebuilt, but those it ignores on purpose and those of no effect
 KD d( 4 );
 View v;
 d.subject().attach( v );
 d.insert( 0 , 1 , 1 );
 d.setKey( 0 , 3 );
 d.assign( 0 , 2 );
 d.erase( 0 );
 CHECK( ( v.ins == 1 ) && ( v.rebuilt == 3 ) );
 d.insert( 1 , 1 , 1 );
 {
  auto b = ADS::batch( d );
  d.setCost( 1 , 4 );
  d.insert( 2 , 1 , 1 );
  }
 CHECK( ( v.ins == 3 ) && ( v.rebuilt == 4 ) );
 ShiftBlind s;
 d.subject().attach( s );
 d.shift( 2 );
 d.assign( 1 , 5 );
 CHECK( s.rebuilt == 1 );
 // static, the same
 View w;
 Keyed< Static< View > > p( 4 , w );
 p.insert( 0 , 1 , 1 );
 p.setKey( 0 , 2 );
 CHECK( ( w.ins == 1 ) && ( w.rebuilt == 1 ) );
 }

ADS_TEST( "mod-leave-rollback" )
{
 // a static observer that leaves at the event is not told its inverse
 // when a later one throws, as a dynamic one that leaves
 LeavesAtInsertion q;
 Thrower t;
 t.armed = true;
 Keyed< Static< LeavesAtInsertion , Thrower > > p( 4 , q , t );
 CHECK_THROWS( p.insert( 0 , 1 , 1 ) , std::runtime_error );
 CHECK( ! p.item( 0 ).live && ( q.erased == 0 ) );
 t.armed = false;
 p.insert( 0 , 1 , 1 );
 p.erase( 0 );
 CHECK( q.erased == 0 );  // gone
 }

ADS_TEST( "mod-spoil-rollback" )
{
 // an inner batch spoiled by a mute and rolled back: the outer batch
 // keeps the Rebuilt of the spoil, and nothing that the inner one did
 // after it
 SpanRec sr;
 Keyed< Static< SpanRec > , true > u( 4 , sr );
 u.insert( 0 , 1 , 1 );
 {
  auto outer = ADS::batch( u );
  u.assign( 0 , 7 );
  u.setKey( 0 , 8 );
  {
   auto inner = ADS::batch( u );
   {
    auto q = ADS::quiet( u );
    u.setKey( 0 , 9 );
    }
   u.setKey( 0 , 10 );
   u.setKey( 0 , 11 );
   inner.rollback();
   }
  CHECK( u.item( 0 ).key == 8 );
  }
 CHECK( sr.batches.size() == 1 &&
	( sr.batches[ 0 ] == std::vector< Ev >{ mod::Rebuilt{} } ) );
 // with no spoil, the events before the inner batch stay
 sr.batches.clear();
 {
  auto outer = ADS::batch( u );
  u.assign( 0 , 3 );
  {
   auto inner = ADS::batch( u );
   u.setKey( 0 , 12 );
   inner.rollback();
   }
  }
 CHECK( sr.batches.size() == 1 && ( sr.batches[ 0 ].size() == 1 ) &&
	( sr.batches[ 0 ][ 0 ] == Ev( As{ 0 , 7 , 3 } ) ) );
 }

ADS_TEST( "mod-shift-inverse" )
{
 // the inverse of the shift by the least integer is itself, modulo 2^w,
 // with no overflow (a constant expression would reject one)
 constexpr int least = std::numeric_limits< int >::min();
 static_assert( mod::inverse( Sh{ least } ).delta == least );
 static_assert( mod::inverse( Sh{ 5 } ).delta == -5 );
 static_assert(
   mod::inverse( mod::Shifted< mod::Key , double >{ 2.5 } ).delta == -2.5 );
 }

ADS_TEST( "mod-erasure-timing" )
{
 // the time of the erasures, After by default, checked at the attach of
 // an observer that reads the structure at an erasure
 static_assert( mod::detail::erasure_timing_of< KD >() == mod::Timing::After );
 KD d( 2 );
 ReadsAfter r;
 d.subject().attach( r );
 d.insert( 0 , 1 , 1 );
 d.erase( 0 );
 CHECK( r.erased == 1 );
 }

/*--------------------------------------------------------------------------*/
/*------------------------ THE FAULTS OF THE SUBJECT -----------------------*/
/*--------------------------------------------------------------------------*/

namespace
{

/// a counter bumped, an event with no inverse
struct Bumped
{
 int by = 0;  ///< the bump
 bool operator==( const Bumped & ) const = default;
 };

/// a counter that tells its bumps and its insertions with the strong
/// guarantee, and has no erasure, the inverse of an insertion
template< class Policy >
class Bumper
{
 public:
 using modifications = mod::list< Bumped , Ins , mod::Rebuilt >;
 using Subject = typename Policy::template bind< modifications , Bumper >;

 template< class... O >
 explicit Bumper( O &... o ) : f_sub( o... ) { }

 void bump( int d ) {
  v += d;
  f_sub.emit( Bumped{ d } , [ & , d ]() noexcept { v -= d; } );
  }
 void insert( int k ) {
  ++n;
  f_sub.emit( Ins{ 0 , k , 0 } , [ & ]() noexcept { --n; } );
  }

 Subject & subject( void ) { return( f_sub ); }

 int v = 0;  ///< the counter
 int n = 0;  ///< the insertions

 private:
 Subject f_sub;
 };

/// counts the bumps, the insertions and Rebuilt
struct BumpRec
{
 int bumps = 0 , ins = 0 , rebuilt = 0;
 void on( const Bumped & ) { ++bumps; }
 void on( const Ins & ) { ++ins; }
 void on( const mod::Rebuilt & ) noexcept { ++rebuilt; }
 };

/// throws at every bump and insertion
struct BumpThrower
{
 void on( const Bumped & ) { throw( std::runtime_error( "bump" ) ); }
 void on( const Ins & ) { throw( std::runtime_error( "insertion" ) ); }
 };

/// hears the insertions and Rebuilt, not the erasures, their inverses
struct InsOnly
{
 int ins = 0 , rebuilt = 0;
 void on( const Ins & ) { ++ins; }
 void on( const mod::Rebuilt & ) noexcept { ++rebuilt; }
 };

/// reads the key of the item at each change of key: whether it is the key
/// after the change, as for every event
struct ReadsKey
{
 const KD * d = nullptr;
 int told = 0;
 bool after = true;
 void on( const KC & e ) {
  ++told;
  after = after && ( d->item( e.h ).key == e.to );
  }
 };

/// has group hooks, and throws at every change of key
struct GroupThrower
{
 int begins = 0 , ends = 0;
 void on( const KC & ) { throw( std::runtime_error( "group" ) ); }
 void group_begin( void ) { ++begins; }
 void group_end( void ) { ++ends; }
 };

}  // end( namespace )

// the strong guarantee of tell( e , undo ) kept when an observer already
// told cannot hear the inverse: the event has none, the inverse is not in
// the list, or the observer has no on() for it; it gets Rebuilt, and the
// inverse goes after the undo of the structure
ADS_TEST( "mod-undo-no-inverse" )
{
 // no inverse, static and dynamic
 {
  BumpRec r;
  BumpThrower t;
  Bumper< Static< BumpRec , BumpThrower > > b( r , t );
  CHECK_THROWS( b.bump( 2 ) , std::runtime_error );
  CHECK( ( b.v == 0 ) && ( r.bumps == 1 ) && ( r.rebuilt == 1 ) );
  CHECK( ! b.subject().missedStatic( 0 ) );
  }
 {
  BumpRec r;
  BumpThrower t;
  Bumper< Dynamic<> > b;
  const int id = b.subject().attach( r );
  b.subject().attach( t );
  CHECK_THROWS( b.bump( 2 ) , std::runtime_error );
  CHECK( ( b.v == 0 ) && ( r.bumps == 1 ) && ( r.rebuilt == 1 ) );
  CHECK( ! b.subject().missed( id ) );
  // the inverse, Erased, not in the list
  CHECK_THROWS( b.insert( 1 ) , std::runtime_error );
  CHECK( ( b.n == 0 ) && ( r.ins == 1 ) && ( r.rebuilt == 2 ) );
  }
 // a static observer with no on() for the inverse
 {
  InsOnly io;
  Thrower th;
  Keyed< Static< InsOnly , Thrower > > s( 2 , io , th );
  th.armed = true;
  CHECK_THROWS( s.insert( 0 , 1 , 1 ) , std::runtime_error );
  CHECK( ! s.item( 0 ).live && ( io.ins == 1 ) && ( io.rebuilt == 1 ) );
  CHECK( ! s.subject().missedStatic( 0 ) );
  }
 // the inverse told after the undo, as every event after its change
 {
  KD d( 2 );
  ReadsKey rk{ &d };
  Thrower th;
  d.subject().attach( rk );
  d.subject().attach( th );
  d.insert( 0 , 1 , 1 );
  th.armed = true;
  CHECK_THROWS( d.setKey( 0 , 5 ) , std::runtime_error );
  CHECK( ( d.item( 0 ).key == 1 ) && ( rk.told == 2 ) && rk.after );
  }
 }

// a mute that ends inside a batch opened after it began: its Rebuilt is
// collected by the batch, and the changes after the mute follow it
ADS_TEST( "mod-mute-in-batch" )
{
 KD d( 2 );
 Rec r;
 d.subject().attach( r );
 {
  auto q = ADS::quiet( d );
  auto b = ADS::batch( d );
  d.insert( 0 , 1 , 1 );
  q.end();
  b.close();
  }
 CHECK( r.one == std::vector< Ev >{ mod::Rebuilt{} } );
 r.one.clear();
 {
  auto q = ADS::quiet( d );
  auto b = ADS::batch( d );
  d.setKey( 0 , 3 );
  q.end();
  d.assign( 0 , 4 );
  }
 CHECK( ( r.one.size() == 2 ) &&
	std::holds_alternative< mod::Rebuilt >( r.one[ 0 ] ) &&
	( r.one[ 1 ] == Ev( As{ 0 , 1 , 4 } ) ) );
 }

// a rollback of UndoLog whose apply() throws: on an undoable structure the
// batch goes back to its open and the log stays whole, so that a later
// rollback brings the structure to the checkpoint
ADS_TEST( "mod-undolog-throw" )
{
 KU d( 2 );
 UndoLog< Events > log;
 d.subject().attach( log );
 d.insert( 0 , 13 , 1 );
 const std::size_t t0 = log.checkpoint();
 d.setKey( 0 , 5 );
 d.setKey( 0 , 6 );
 Refuser rf;  // refuses the key 13, the inverse of the first change
 const int ir = d.subject().attach( rf );
 CHECK_THROWS( log.rollback( d , t0 ) , Refused );
 CHECK( ( d.item( 0 ).key == 6 ) && ( log.checkpoint() == t0 + 2 ) );
 d.subject().detach( ir );
 log.rollback( d , t0 );
 CHECK( ( d.item( 0 ).key == 13 ) && ( log.checkpoint() == t0 ) );
 }

// the small gaps of the subject: group_end() after an on() that throws
// outside a channel, the mask after a Keep::Detach, an observer detached
// under its guard of as(), and the end of a guard that may throw
ADS_TEST( "mod-subject-gaps" )
{
 static_assert( ! noexcept( std::declval< Unheard< KD , int > & >().end() ) );
 // group_end() all the same, dynamic and static
 {
  KD d( 2 );
  GroupThrower g;
  d.subject().attach( g );
  d.insert( 0 , 1 , 1 );
  bool thrown = false;
  try {
   auto b = ADS::batch( d );
   d.setKey( 0 , 2 );
   b.close();
   }
  catch( const std::runtime_error & ) {
   thrown = true;
   }
  CHECK( thrown && ( g.begins == 1 ) && ( g.ends == 1 ) );
  }
 {
  GroupThrower g;
  Keyed< Static< GroupThrower > > s( 2 , g );
  s.insert( 0 , 1 , 1 );
  bool thrown = false;
  try {
   auto b = ADS::batch( s );
   s.setKey( 0 , 2 );
   b.close();
   }
  catch( const std::runtime_error & ) {
   thrown = true;
   }
  CHECK( thrown && ( g.begins == 1 ) && ( g.ends == 1 ) );
  }
 // the kind of an observer that left out of the mask
 {
  KD d( 2 );
  Leaver lv;
  d.subject().attach( lv );
  constexpr std::size_t k = mod::index_v< As , Events >;
  CHECK( ( d.subject().mask() >> k ) & 1u );
  d.insert( 0 , 1 , 1 );
  d.assign( 0 , 2 );
  CHECK( ( lv.told == 1 ) && ( ( ( d.subject().mask() >> k ) & 1u ) == 0 ) );
  }
 // detached under its guard: its number is not given to another until
 // the guard ends, which releases it, and the batches go on
 {
  KD d( 2 );
  Rec k , z;
  const int ik = d.subject().attach( k );
  {
   auto g = ADS::as( d , ik );
   d.subject().detach( ik );
   const int iz = d.subject().attach( z );
   CHECK( iz != ik );
   d.insert( 0 , 1 , 1 );
   CHECK( k.one.empty() && ( z.one.size() == 1 ) );
   d.subject().detach( iz );
   }
  CHECK( d.subject().attach( k ) == ik );
  {
   auto b = ADS::batch( d );
   d.assign( 0 , 3 );
   }
  CHECK( k.one.size() == 1 );
  }
 }

// found by engineered_model: an observer that asks to leave and then
// throws in the same batch is gone, not missed; the net events of a batch
// of an array never erase an index before a later one, which would be no
// history of the array
ADS_TEST( "mod-model-finds" )
{
 using AS = mod::Assigned< std::size_t , int >;
 using AI = mod::Inserted< std::size_t , std::size_t , int >;
 using AE = mod::Erased< std::size_t , std::size_t , int >;
 // it leaves at its first write and throws at its first insertion
 struct LeaveThrow
 {
  int sets = 0 , pushes = 0;
  Keep on( const AS & ) {
   ++sets;
   return( Keep::Detach );
   }
  void on( const AI & ) {
   ++pushes;
   throw( std::runtime_error( "push" ) );
   }
  };
 {
  ObservableArray< int , Dynamic<> > a( 2 );
  LeaveThrow o;
  const int id = a.subject().attach( o );
  bool thrown = false;
  try {
   auto b = ADS::batch( a );
   a.set( 0 , 1 );
   a.push_back( 2 );
   b.close();
   }
  catch( const std::runtime_error & ) {
   thrown = true;
   }
  CHECK( thrown && ( o.sets == 1 ) && ( o.pushes == 1 ) );
  CHECK( ! a.subject().attached( id ) );
  a.set( 1 , 3 );
  CHECK( o.sets == 1 );
  }
 {
  LeaveThrow o;
  ObservableArray< int , Static< LeaveThrow > > a( 2 , 0 , o );
  bool thrown = false;
  try {
   auto b = ADS::batch( a );
   a.set( 0 , 1 );
   a.push_back( 2 );
   b.close();
   }
  catch( const std::runtime_error & ) {
   thrown = true;
   }
  CHECK( thrown && ! a.subject().missedStatic( 0 ) );
  a.set( 1 , 3 );
  CHECK( o.sets == 1 );
  }
 // a write of the index 2, then the erasures of 3 and of 2: the net events
 // erase 3 first, and apply() of each, in their order, makes the batch
 struct Replay
 {
  std::vector< int > * m = nullptr;
  std::vector< std::size_t > erased;
  void on( const AS & e ) { ( *m )[ e.h ] = e.to; }
  void on( const AI & e ) { m->push_back( e.value ); }
  void on( const AE & e ) noexcept {
   erased.push_back( e.h );
   if( e.h + 1 == m->size() )
    m->pop_back();
   }
  };
 ObservableArray< int , Dynamic<> > a( { 0 , 1 , 2 , 3 } );
 std::vector< int > m{ 0 , 1 , 2 , 3 };
 Replay r;
 r.m = &m;
 a.subject().attach( r );
 {
  auto b = ADS::batch( a );
  a.set( 2 , 9 );
  a.pop_back();
  a.pop_back();
  }
 CHECK( ( r.erased == std::vector< std::size_t >{ 3 , 2 } ) &&
	( m == a.values() ) );
 }

/*--------------------------------------------------------------------------*/
/*--------------------------- THE SEARCH EVENTS ----------------------------*/
/*--------------------------------------------------------------------------*/

namespace
{

/// a lower bound kept by the changes of the costs, which checks that each
/// change starts from the cost it holds
struct Lower
{
 std::vector< int > cost = std::vector< int >( 8 , 0 );
 int changes = 0 , inserts = 0 , erases = 0 , rebuilds = 0;
 bool coherent = true;
 void on( const Ins & ) { ++inserts; }
 void on( const Era & ) noexcept { ++erases; }
 void on( const CC & e ) {
  coherent = coherent && ( cost[ std::size_t( e.h ) ] == e.from );
  cost[ std::size_t( e.h ) ] = e.to;
  ++changes;
  }
 void on( const mod::Rebuilt & ) noexcept { ++rebuilds; }
 };

/// the sum of the values of the live items, read again from the structure
/// at each Rebuilt, a view that hears every other event as Rebuilt
struct SumOfItems
{
 static constexpr bool view = true;
 std::function< long long( void ) > read;
 long long total = 0;
 void on( const mod::Rebuilt & ) noexcept { total = read(); }
 };

struct OpLabel
{ };  ///< the kind of the labels of a test

/// an observer with a certificate, a bound after the changes and a state
struct Certified
{
 long long bound = 10;
 [[nodiscard]] int classify( const CC & e ) const {
  return( e.to >= e.from ? Reopt::CERTIFIED : Reopt::WARM );
  }
 [[nodiscard]] std::optional< long long >
 bound_after( std::span< const CC > s ) const {
  return( mod::shiftedBound< mod::Sense::minimize >( bound , s ) );
  }
 [[nodiscard]] long long state( void ) const { return( bound ); }
 void resume( long long b ) { bound = b; }
 };

}  // end( namespace )

ADS_TEST( "mod-validity" )
{
 using mod::effect;
 using mod::Sense;
 static_assert( mod::loosening( Sense::minimize ) ==
		( effect::grows | effect::down ) );
 static_assert( mod::tightening( Sense::maximize ) ==
		( effect::shrinks | effect::down ) );
 // a raise of costs when minimizing: feasible, the bound stays, the
 // incumbent does not
 static_assert( mod::validity( effect::up , Sense::minimize ) ==
		mod::Validity{ true , true , false } );
 static_assert( mod::validity( effect::up , Sense::maximize ) ==
		mod::Validity{ true , false , true } );
 static_assert( mod::validity( effect::shrinks , Sense::minimize ) ==
		mod::Validity{ false , true , false } );
 static_assert( mod::validity( effect::grows , Sense::minimize ) ==
		mod::Validity{ true , false , true } );
 static_assert( mod::validity( 0 , Sense::maximize ) == mod::Validity{} );
 static_assert( ! mod::validity( effect::all , Sense::minimize ).bound );
 // the bound moved by the changes of the costs, by weak duality
 const std::vector< CC > s = { CC{ 0 , 5 , 3 } , CC{ 1 , 2 , 6 } ,
			       CC{ 0 , 3 , 1 } };
 CHECK( mod::shiftedBound< Sense::minimize >(
	  10LL , std::span< const CC >( s ) ) == 6 );
 CHECK( mod::shiftedBound< Sense::maximize >( 10LL ,
					      std::span< const CC >( s ) ,
					      2LL ) == 18 );
 // the bound of a label: its items at most u in a solution
 using LC = mod::LabelChanged< OpLabel , mod::Cost , int >;
 const std::vector< LC > l = { mod::labelChanged< OpLabel , mod::Cost >(
   std::size_t( 4 ) , 9 , 7 ) };
 CHECK( mod::shiftedBound< Sense::minimize >( 20 , std::span< const LC >( l ) ,
					      3 ) == 14 );
 // the capabilities of the certificates and of the state
 static_assert( certifiable< Certified , CC > &&
		bound_certified< Certified , CC > && resumable< Certified > );
 static_assert( ! certifiable< Lower , CC > && ! resumable< Lower > );
 Certified c;
 CHECK( ( c.classify( CC{ 0 , 1 , 2 } ) == Reopt::CERTIFIED ) &&
	( *c.bound_after( std::span< const CC >( s ) ) == 6 ) );
 Certified d;
 d.bound = 0;
 d.resume( c.state() );
 CHECK( d.bound == 10 );
 }

ADS_TEST( "mod-relaxation-relay" )
{
 using R = RelaxationRelay< Lower , Events >;
 Lower o;
 R r( o , 100 );
 Keyed< Static< R > > s( 8 , r );
 // a loosening event at once, the raises queued
 s.insert( 0 , 1 , 10 );
 s.insert( 1 , 1 , 10 );
 CHECK( o.inserts == 2 );
 s.setCost( 0 , 5 );
 s.setCost( 0 , 7 );
 s.setCost( 1 , 2 );
 CHECK( ( o.changes == 0 ) && ( r.queued() == 3 ) );
 // a decrease: the queue first, as its net effect, then the decrease
 s.setCost( 0 , 3 );
 CHECK( ( o.changes == 3 ) && o.coherent && ( r.queued() == 0 ) );
 CHECK( ( o.cost[ 0 ] == 3 ) && ( o.cost[ 1 ] == 2 ) );
 CHECK( ( r.counts().forwarded == 3 ) && ( r.counts().deferred == 3 ) &&
	( r.counts().delivered == 2 ) && ( r.counts().flushes == 1 ) );
 // an erasure tightens: queued, then dropped, the relaxation valid
 s.erase( 1 );
 CHECK( ( o.erases == 0 ) && ( r.queued() == 1 ) );
 r.drop();
 CHECK( ( r.queued() == 0 ) && ( r.counts().dropped == 1 ) );
 // a loosening event of another handle passes the queue
 s.setCost( 0 , 8 );
 s.insert( 4 , 1 , 1 );
 CHECK( ( r.queued() == 1 ) && ( o.inserts == 3 ) );
 r.flush();
 CHECK( ( o.cost[ 0 ] == 8 ) && o.coherent );
 // the policy sends the queue once it passes rho n events
 r.resize( 4 );
 s.setCost( 0 , 9 );
 CHECK( r.queued() == 1 );
 s.setCost( 0 , 10 );
 CHECK( ( r.queued() == 0 ) && ( o.cost[ 0 ] == 10 ) && o.coherent );
 // a batch: the raises queued, the Rebuilt at once
 r.resize( 100 );
 {
  auto b = ADS::batch( s );
  s.setCost( 0 , 12 );
  }
 CHECK( r.queued() == 1 );
 r.flush();
 CHECK( ( o.cost[ 0 ] == 12 ) && o.coherent );
 s.setCost( 0 , 13 );
 s.rebuild();
 CHECK( ( r.queued() == 0 ) && ( o.rebuilds == 1 ) && ( o.cost[ 0 ] == 13 ) );
 // when maximizing, a raise loosens
 Lower p;
 RelaxationRelay< Lower , Events , mod::Sense::maximize > q( p , 100 );
 Keyed< Static< decltype( q ) > > t( 8 , q );
 t.insert( 0 , 1 , 1 );
 t.setCost( 0 , 4 );
 t.setCost( 0 , 2 );
 CHECK( ( p.changes == 1 ) && ( q.queued() == 1 ) );
 // the filter is exact on the handles of the instance, whatever the seed
 // of the hashes: no insertion of another item sends the queue
 Lower u;
 R v( u , 8 );
 Keyed< Static< R > > w( 8 , v );
 w.insert( 0 , 1 , 1 );
 w.setCost( 0 , 5 );
 for( int h = 1 ; h < 8 ; ++h )
  w.insert( h , 1 , 1 );
 CHECK( ( v.queued() == 1 ) && ( u.inserts == 8 ) && ( u.changes == 0 ) );
 }

ADS_TEST( "mod-shadow-every" )
{
 SumIncremental inc;
 SumOfItems scr;
 using Sd = Shadow< SumIncremental , SumOfItems >;
 Sd sd( inc , scr );
 Keyed< Static< Sd > > s( 8 , sd );
 scr.read = [ & ]( void ) {
  long long t = 0;
  for( const auto & x : s.items() )
   if( x.live )
    t += x.value;
  return( t );
  };
 auto total = []( auto & o ) -> long long {
  if constexpr( std::is_same_v< std::decay_t< decltype( o ) > ,
				SumIncremental > )
   return( o.sum );
  else
   return( o.total );
  };
 // the observer from scratch rebuilt after one batch in 3, each event out
 // of a batch counted as one; the queries before it are not compared
 sd.every( 3 );
 CHECK( ( sd.every() == 3 ) && sd.fresh() );
 s.insert( 0 , 1 , 10 );
 CHECK( ! sd.fresh() && ( sd.query( total ) == 10 ) );
 s.insert( 1 , 1 , 20 );
 {
  auto b = ADS::batch( s );
  s.assign( 0 , 15 );
  s.insert( 2 , 1 , 7 );
  }
 CHECK( sd.fresh() && ( sd.counts().rebuilds == 1 ) && ( scr.total == 42 ) );
 CHECK( ( sd.query( total ) == 42 ) && ( sd.counts().queries == 1 ) &&
	( sd.counts().skipped == 1 ) );
 s.assign( 1 , 21 );
 CHECK( ! sd.fresh() );
 // back to every event: rebuilt at once, then each event heard
 sd.every( 1 );
 CHECK( sd.fresh() && ( scr.total == 43 ) && ( sd.counts().rebuilds == 2 ) );
 s.assign( 2 , 8 );
 CHECK( sd.agree( total ) && ( scr.total == 44 ) );
 }

ADS_TEST( "mod-event-log" )
{
 static_assert( mod::loggable_v< CC > && mod::loggable_v< mod::Rebuilt > &&
		! mod::loggable_v< mod::BulkErased< int > > &&
		! mod::self_contained_v< mod::Permuted< int > > );
 using Log = mod::EventLog< Events >;
 static_assert( Persistent< Log > );
 Log g;
 Keyed< Dynamic<> > s( 8 );
 s.subject().attach( g );
 s.insert( 0 , 1 , 10 );
 {
  auto b = ADS::batch( s );
  s.assign( 0 , 11 );
  s.assign( 0 , 12 );
  s.setCost( 0 , 3 );
  }
 s.clear();
 CHECK( ( g.batches() == 3 ) && ( g.events() == 4 ) );
 CHECK( g.bytes() == 4 + sizeof( Ins ) + sizeof( As ) + sizeof( CC ) +
		       sizeof( mod::Cleared ) + 16 * 3 );
 // the replay of a batch, and of all of them into a copy by its apply()
 std::vector< Ev > b1;
 g.replay( 1 , [ & ]( const Ev & x ) { b1.push_back( x ); } );
 CHECK( ( b1.size() == 2 ) && std::holds_alternative< As >( b1[ 0 ] ) &&
	( std::get< As >( b1[ 0 ] ).from == 10 ) &&
	( std::get< As >( b1[ 0 ] ).to == 12 ) );
 Keyed< NoObservers > c( 8 );
 int spans = 0;
 g.replay( [ & ]( std::span< const Ev > e ) {
  ++spans;
  for( const Ev & x : e )
   std::visit(
     [ & ]( const auto & y ) {
      using Y = std::decay_t< decltype( y ) >;
      if constexpr( std::is_same_v< Y , mod::Cleared > )
       c.clear();
      else if constexpr( requires { c.apply( y ); } )
       c.apply( y );
      } ,
     x );
  } );
 CHECK( ( spans == 3 ) && ! c.item( 0 ).live );
 // the log out to bytes and back, the same records
 const std::vector< std::byte > bytes = store( g );
 const Log h = restore< Log >( std::span< const std::byte >( bytes ) );
 CHECK( ( h.batches() == 3 ) && ( h.events() == 4 ) &&
	( h.bytes() == g.bytes() ) );
 std::vector< Ev > b2;
 h.replay( 1 , [ & ]( const Ev & x ) { b2.push_back( x ); } );
 CHECK( b2 == b1 );
 // a log of another list is refused
 using Other = mod::EventLog< mod::list< Ins , mod::Rebuilt > >;
 CHECK_THROWS(
   ( void )( restore< Other >( std::span< const std::byte >( bytes ) ) ) ,
   PersistError );
 }

ADS_TEST( "mod-deferred" )
{
 using D = mod::Deferred< Events , MPSCInbox< Ev > >;
 D d;
 // two producers, each on its own handles; the net effect taken once
 std::thread a( [ & ] {
  for( int i = 0 ; i < 1000 ; ++i )
   d.on( As{ 0 , i , i + 1 } );
  } );
 std::thread b( [ & ] {
  for( int i = 0 ; i < 1000 ; ++i )
   d.on( CC{ 1 , i , i + 2 } );
  } );
 a.join();
 b.join();
 std::vector< Ev > net;
 const std::size_t n = d.take(
   [ & ]( std::span< const Ev > s ) { net.assign( s.begin() , s.end() ); } );
 CHECK( ( n == 2000 ) && ( net.size() == 2 ) );
 bool as = false , cc = false;
 for( const Ev & x : net ) {
  if( const auto * e = std::get_if< As >( &x ) )
   as = ( e->h == 0 ) && ( e->from == 0 ) && ( e->to == 1000 );
  if( const auto * e = std::get_if< CC >( &x ) )
   cc = ( e->h == 1 ) && ( e->from == 0 ) && ( e->to == 1001 );
  }
 CHECK( as && cc );
 CHECK( d.take( []( std::span< const Ev > ) { CHECK( false ); } ) == 0 );
 // through a subject, as an observer of a structure
 Keyed< Dynamic<> > s( 8 );
 s.subject().attach( d );
 s.insert( 3 , 1 , 1 );
 s.erase( 3 );
 int calls = 0;
 d.take( [ & ]( std::span< const Ev > e ) {
  ++calls;
  CHECK( e.empty() );  // an insertion and its erasure cancel
  } );
 CHECK( calls == 1 );
 }

/*--------------------------------------------------------------------------*/

namespace
{

/// the changes and the Rebuilt of an array of int, counted
struct ArrayCount
{
 int n = 0;        ///< the changes heard one by one
 int rebuilt = 0;  ///< the Rebuilt heard
 void on( const mod::Assigned< std::size_t , int > & ) noexcept { ++n; }
 void on( const mod::Rebuilt & ) noexcept { ++rebuilt; }
 };

/// a change of a handle of 64 bits, its directed forms, and a list of them
using A64 = mod::Assigned< std::uint64_t , int >;
using Up64 = mod::Raised< mod::Value , std::uint64_t , int >;
using Dn64 = mod::Lowered< mod::Value , std::uint64_t , int >;
using L64 = mod::list< A64 ,
		       mod::Inserted< std::uint64_t , std::uint64_t , int > ,
		       mod::Rebuilt >;
using V64 = mod::variant_t< L64 >;
using LD64 = mod::list< Up64 , Dn64 >;
using VD64 = mod::variant_t< LD64 >;

/// the net changes of the changes \f$ B \f$ of one kind, by their
/// definition: per handle, in the order of its first change, the value
/// before the first change and that after the last one, none if equal
template< class E >
std::vector< E > netChanges( const std::vector< E > & B )
{
 std::vector< E > N;
 for( const E & e : B ) {
  auto it = std::find_if( N.begin() , N.end() ,
			  [ & ]( const E & x ) { return( x.h == e.h ); } );
  if( it == N.end() )
   N.push_back( E{ e.h , e.from , e.to } );
  else
   it->to = e.to;
  }
 std::erase_if( N , []( const E & x ) { return( x.from == x.to ); } );
 return( N );
 }

/// the inverse of \f$ a \f$ odd modulo \f$ 2^{64} \f$ (Newton)
std::uint64_t inverse64( std::uint64_t a )
{
 std::uint64_t x = a;
 for( int i = 0 ; i < 6 ; ++i )
  x *= 2 - a * x;
 return( x );
 }

}  // end( namespace )

// a mute clears the word of the observers attached at run time: a change
// in a mute takes the plain store and builds no event, now() still tells,
// an observer attached in the mute hears the Rebuilt at its end
ADS_TEST( "mod-mute-mask" )
{
 using Arr = ObservableArray< int , Dynamic<> >;
 using AsA = Arr::Assigned;
 ArrayCount r , s;
 Arr a( 4 , 0 );
 a.attach( r );
 CHECK( a.subject().live< AsA >() );
 const std::size_t built = a.subject().built();
 {
  auto q = ADS::quiet( a );
  CHECK( ! a.subject().live< AsA >() && a.subject().heard< AsA >() );
  a.set( 1 , 5 );
  a.add( 2 , 3 );
  CHECK( a.subject().built() == built );
  a.attach( s );
  {
   auto q2 = ADS::quiet( a , no_rebuild );
   a.set( 0 , 7 );
   }
  CHECK( ! a.subject().live< AsA >() && ( r.n == 0 ) && ( s.n == 0 ) );
  }
 CHECK( a.subject().live< AsA >() && ( r.rebuilt == 1 ) &&
	( s.rebuilt == 1 ) && ( a[ 0 ] == 7 ) && ( a[ 1 ] == 5 ) &&
	( a[ 2 ] == 3 ) );
 a.set( 3 , 1 );
 CHECK( ( r.n == 1 ) && ( s.n == 1 ) );
 // a mute in a batch: nothing collected, Rebuilt at the close
 {
  auto b = ADS::batch( a );
  a.set( 0 , 8 );
  {
   auto q = ADS::quiet( a );
   a.set( 1 , 9 );
   CHECK( ! a.subject().live< AsA >() );
   }
  CHECK( a.subject().live< AsA >() );
  a.set( 2 , 4 );
  }
 CHECK( ( r.rebuilt == 2 ) && ( r.n == 2 ) && ( a[ 1 ] == 9 ) );
 // now() tells also in a mute
 KD d( 2 );
 Rec x;
 d.subject().attach( x );
 {
  auto q = ADS::quiet( d );
  d.subject().now( As{ 0 , 0 , 1 } );
  }
 CHECK( ( x.one.size() == 2 ) && ( x.one[ 0 ] == Ev( As{ 0 , 0 , 1 } ) ) &&
	std::holds_alternative< mod::Rebuilt >( x.one[ 1 ] ) );
 }

// the runs of changes of one kind with integer handles, coalesced with no
// chain, against the definition: random histories with compositions,
// touches and cancellations, handles built to meet in one place of the
// table (coalesced by the engine of every run), runs of every size one
// after the other on the same subject, and the directed changes composed
// into the change of the net direction
ADS_TEST( "mod-kind-runs" )
{
 std::mt19937_64 g( 22 );
 for( int round = 0 ; round < 400 ; ++round ) {
  // every fifth round, 200 handles that meet in the first place
  const bool meet = round % 5 == 0;
  const std::uint64_t keys =
    meet ? 200 : 1 + g() % ( round % 4 == 1 ? 3 : 64 );
  const std::size_t n =
    meet ? 600 : std::size_t( g() % ( round % 7 == 0 ? 600 : 40 ) );
  const std::uint64_t stride = meet ? inverse64( 0x9E3779B97F4A7C15ULL ) : 1;
  std::vector< int > val( keys , 0 );
  std::vector< A64 > B;
  std::vector< V64 > W;
  for( std::size_t i = 0 ; i < n ; ++i ) {
   const std::uint64_t k = g() % keys;
   const int to = int( g() % 3 );
   B.push_back( A64{ k * stride , val[ k ] , to } );
   W.push_back( V64( B.back() ) );
   val[ k ] = to;
   }
  const auto C =
    mod::coalesce_traits< L64 >::coalesce( std::span< const V64 >( W ) );
  const auto N = netChanges( B );
  bool ok = C.size() == N.size();
  for( std::size_t i = 0 ; ok && ( i < N.size() ) ; ++i )
   ok = C[ i ] == V64( N[ i ] );
  CHECK( ok );
  }
 // the same through a subject, batch after batch, as one observer hears
 {
  using Arr = ObservableArray< int , Dynamic<> >;
  struct NetRec
  {
   std::vector< Arr::Assigned > got;
   void on( const Arr::Assigned & e ) { got.push_back( e ); }
   } o;
  Arr a( 32 , 0 );
  a.attach( o );
  for( int round = 0 ; round < 200 ; ++round ) {
   std::vector< Arr::Assigned > B;
   const std::size_t n = std::size_t( g() % ( round % 9 == 0 ? 300 : 20 ) );
   o.got.clear();
   {
    auto b = ADS::batch( a );
    for( std::size_t i = 0 ; i < n ; ++i ) {
     const std::size_t k = std::size_t( g() % 32 );
     const int to = int( g() % 3 );
     B.push_back( Arr::Assigned{ k , a[ k ] , to } );
     a.set( k , to );
     }
    }
   CHECK( o.got == netChanges( B ) );
   }
  }
 // the directed changes: two raises into one, a raise and a fall into
 // the change of the net direction, or into none
 {
  const std::vector< VD64 > B{ Up64{ 1 , 0 , 2 } , Up64{ 2 , 0 , 1 } ,
			       Up64{ 1 , 2 , 5 } , Up64{ 3 , 4 , 6 } };
  const auto C =
    mod::coalesce_traits< LD64 >::coalesce( std::span< const VD64 >( B ) );
  CHECK( ( C.size() == 3 ) && ( C[ 0 ] == VD64( Up64{ 1 , 0 , 5 } ) ) &&
	 ( C[ 1 ] == VD64( Up64{ 2 , 0 , 1 } ) ) &&
	 ( C[ 2 ] == VD64( Up64{ 3 , 4 , 6 } ) ) );
  const std::vector< VD64 > D{ Dn64{ 1 , 5 , 2 } , Dn64{ 1 , 2 , 1 } ,
			       Dn64{ 2 , 3 , 2 } };
  const auto E =
    mod::coalesce_traits< LD64 >::coalesce( std::span< const VD64 >( D ) );
  CHECK( ( E.size() == 2 ) && ( E[ 0 ] == VD64( Dn64{ 1 , 5 , 1 } ) ) &&
	 ( E[ 1 ] == VD64( Dn64{ 2 , 3 , 2 } ) ) );
  }
 }

/*--------------------------------------------------------------------------*/
/*------------------ End File engineered_modification.cpp ------------------*/
/*--------------------------------------------------------------------------*/
