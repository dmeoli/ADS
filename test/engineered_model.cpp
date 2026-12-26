/*--------------------------------------------------------------------------*/
/*---------------------- File engineered_model.cpp -------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * Model-based tests of the subject of Modification.h, beyond the book:
 * random sequences of the operations of a subject (the changes, nested
 * batches closed or left by an exception, mutes with and without
 * `Rebuilt`, observers attached and detached, `Keep::Detach`, the guards
 * of `as()`, observers that throw at their k-th event, the checkpoints and
 * the rollbacks of `UndoLog`), run on an `ObservableArray` and on a grid of
 * arrays, its inner blocks, against a reference: the structure itself, of
 * which every observer keeps a copy by the events alone. After each step
 * out of the batches and the mutes, every observer must hold the copy of
 * the structure (it was told the events, or `Rebuilt`, or it is marked as
 * missed), every group begun must be ended, and the events of each group
 * must be as many as its `Group` says, with the union of their effects; a
 * rollback of the log must give back the structure of its checkpoint.
 * The sequences are ADS_MODEL_SEQUENCES (100 by default, 10 with
 * ADS_TEST_SMALL) of ADS_MODEL_STEPS steps (300 by default), read from the
 * environment, each from its own seed, told when a check fails.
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
#include "ADS/sequence/ObservableArray.h"

#include <algorithm>
#include <cstddef>
#include <cstdlib>
#include <map>
#include <memory>
#include <random>
#include <span>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

/*--------------------------------------------------------------------------*/
/*------------------------------- USING ------------------------------------*/
/*--------------------------------------------------------------------------*/

using namespace ADS;

namespace
{

using Set = mod::Assigned< std::size_t , int >;
using Push = mod::Inserted< std::size_t , std::size_t , int >;
using Pop = mod::Erased< std::size_t , std::size_t , int >;
using Cut = mod::BulkErased< std::size_t >;
using ArrayEvents =
  mod::list< Set , Push , Pop , Cut , mod::Cleared , mod::Rebuilt >;
static_assert(
  std::is_same_v< ArrayEvents , ObservableArray< int >::modifications > );

/// the exception that leaves a batch
struct Abort
{ };

/// the exception of an observer
struct Fault : std::runtime_error
{
 Fault( void ) : std::runtime_error( "fault" ) { }
 };

/// a number read from the environment, \f$ d \f$ if it is not there
int fromEnv( const char * name , int d )
{
 const char * s = std::getenv( name );
 return( ( s != nullptr ) && ( std::atoi( s ) > 0 ) ? std::atoi( s ) : d );
 }

/// the sequences and their steps
int sequences( void )
{
 return( fromEnv( "ADS_MODEL_SEQUENCES" , test::scaled( 100 , 10 ) ) );
 }
int steps( void )
{
 return( fromEnv( "ADS_MODEL_STEPS" , 300 ) );
 }

/*--------------------------------------------------------------------------*/
/*------------------------------- THE COPIES -------------------------------*/
/*--------------------------------------------------------------------------*/

/// a copy of an array kept by its events alone; at `Rebuilt` it forgets
/// it, ignores the events until its next read and then copies the array,
/// as the observers of the library do [see `FenwickObserver`]; it throws
/// at its fuse-th next assignment or insertion (before the change), and
/// leaves at its leave-th next assignment; it checks that each event
/// starts from its copy, and that its groups are ended
/// and hold the events and the effects that the `Group` says
struct Copy
{
 const std::vector< int > * src = nullptr;  ///< the array, for Rebuilt
 std::vector< int > v;                      ///< the copy
 int fuse = -1;       ///< the events before the throw, none if negative
 int leave = -1;      ///< the assignments before it leaves, likewise
 bool left = false;   ///< whether it left
 bool stale = false;  ///< whether Rebuilt came since the last read
 int open = 0;        ///< the groups begun and not ended
 bool threw = false;  ///< whether it threw in the group open
 std::size_t size = 0 , got = 0;   ///< the events of the group, and heard
 unsigned effects = 0 , seen = 0;  ///< their effects, and heard
 int wrong = 0;  ///< the events that do not start from the copy, the
		 ///< groups that do not hold what they say

 void group_begin( const mod::Group & g ) {
  ++open;
  threw = false;
  size = g.size;
  effects = g.effects;
  got = 0;
  seen = 0;
  }
 void group_end( void ) {
  --open;
  if( ! threw && ( ( got != size ) || ( seen != effects ) ) )
   ++wrong;
  }

 Keep on( const Set & e ) {
  hear( e );
  if( ! stale ) {
   if( ( e.h >= v.size() ) || ( v[ e.h ] != e.from ) )
    ++wrong;
   else
    v[ e.h ] = e.to;
   }
  if( ( leave >= 0 ) && ( leave-- == 0 ) ) {
   left = true;
   return( Keep::Detach );
   }
  return( Keep::Yes );
  }
 void on( const Push & e ) {
  hear( e );
  if( stale )
   return;
  if( e.h > v.size() )
   ++wrong;
  else
   v.insert( v.begin() + std::ptrdiff_t( e.h ) , e.value );
  }
 void on( const Pop & e ) noexcept {
  count( e );
  if( stale )
   return;
  if( ( e.h >= v.size() ) || ( v[ e.h ] != e.value ) )
   ++wrong;
  else
   v.erase( v.begin() + std::ptrdiff_t( e.h ) );
  }
 void on( const Cut & e ) noexcept {
  count( e );
  if( stale )
   return;
  std::vector< int > w;
  std::size_t k = 0;
  for( std::size_t i = 0 ; i < v.size() ; ++i )
   if( ( k < e.hs.size() ) && ( e.hs[ k ] == i ) )
    ++k;
   else
    w.push_back( v[ i ] );
  if( k != e.hs.size() )
   ++wrong;
  v = std::move( w );
  }
 void on( const mod::Cleared & e ) noexcept {
  count( e );
  if( ! stale )
   v.clear();
  }
 void on( const mod::Rebuilt & e ) noexcept {
  count( e );
  stale = true;
  }

 /// the event heard: the fuse burnt
 template< class E >
 void hear( const E & e ) {
  if( ( fuse >= 0 ) && ( fuse-- == 0 ) ) {
   threw = true;
   throw( Fault() );
   }
  count( e );
  }

 /// the event counted in the group
 template< class E >
 void count( const E & e ) noexcept {
  ++got;
  seen |= mod::effects( e );
  }

 /// a read: the copy of the array after a Rebuilt
 void read( void ) {
  if( std::exchange( stale , false ) )
   v = *src;
  }

 /// whether the copy, read, is that of the array, with nothing wrong
 [[nodiscard]] bool holds( void ) {
  read();
  return( ( v == *src ) && ( open == 0 ) && ( wrong == 0 ) );
  }
 };

/// hears the events at which an `UndoLog` forgets what it recorded: its
/// checkpoints before them are no longer the states of the array
struct Forgets
{
 bool hit = false;
 void on( const Cut & ) noexcept { hit = true; }
 void on( const mod::Cleared & ) noexcept { hit = true; }
 void on( const mod::Rebuilt & ) noexcept { hit = true; }
 };

/// the copies of the rows of a grid kept by their events, with the index
/// of each, for the observers of the grid itself
struct GridCopy
{
 std::vector< Copy > rows;  ///< a copy per row, each with its row
 int fuse = -1;             ///< as for `Copy`

 void group_begin( const mod::Group & ) { }
 void group_end( void ) { }
 void on( const Set & e , std::size_t at ) {
  burn();
  static_cast< void >( rows[ at ].on( e ) );
  }
 void on( const Push & e , std::size_t at ) {
  burn();
  rows[ at ].on( e );
  }
 void on( const Pop & e , std::size_t at ) noexcept { rows[ at ].on( e ); }
 void on( const Cut & e , std::size_t at ) noexcept { rows[ at ].on( e ); }
 void on( const mod::Cleared & e , std::size_t at ) noexcept {
  rows[ at ].on( e );
  }
 void on( const mod::Rebuilt & e , std::size_t at ) noexcept {
  rows[ at ].on( e );
  }
 void burn( void ) {
  if( ( fuse >= 0 ) && ( fuse-- == 0 ) )
   throw( Fault() );
  }
 /// all the copies, from the rows, after the observer missed events,
 /// which made those it heard next wrong
 void resync( void ) {
  for( auto & r : rows ) {
   r.v = *r.src;
   r.stale = false;
   r.wrong = 0;
   }
  }
 [[nodiscard]] bool holds( void ) {
  for( auto & r : rows ) {
   r.read();
   if( ( r.v != *r.src ) || ( r.wrong != 0 ) )
    return( false );
   }
  return( true );
  }
 };

/// a check that tells the sequence and the step where it fails
#define MODEL_CHECK( c, what )                                                \
 do {                                                                         \
  if( ! ( c ) )                                                               \
   throw( test::Failure( std::string( __FILE__ ) + ":" +                      \
			 std::to_string( __LINE__ ) + ": " + ( what ) +       \
			 " (seed " + std::to_string( seed ) + ", step " +     \
			 std::to_string( step ) + ")" ) );                    \
 } while( false )

/*--------------------------------------------------------------------------*/
/*------------------------------ THE ARRAY ---------------------------------*/
/*--------------------------------------------------------------------------*/

using Arr = ObservableArray< int , Both< Static< Copy > , Dynamic<> > >;

/// one random sequence on an array, from \f$ \mathit{seed} \f$
void arraySequence( unsigned seed )
{
 std::mt19937 rng( seed );
 const auto pick = [ & ]( int n ) { return( int( rng() % unsigned( n ) ) ); };
 Copy st;  // the static observer
 Arr a( 4 , 0 , st );
 st.src = &a.values();
 st.v = a.values();
 // the dynamic copies, each with its number, and the log
 std::map< int , std::unique_ptr< Copy > > dy;
 UndoLog< ArrayEvents > log;
 Forgets fg;
 a.subject().attach( log );
 a.subject().attach( fg );
 std::map< std::size_t , std::vector< int > > snaps;  // by checkpoint
 std::vector< Batch< Arr > > bs;
 std::vector< std::unique_ptr< Quiet< Arr > > > qs;
 std::vector< bool > plain;  // whether each mute is no_rebuild
 int step = 0;
 const auto attach = [ & ]( void ) {
  auto c = std::make_unique< Copy >();
  c->src = &a.values();
  c->v = a.values();
  const int id = a.subject().attach( *c );
  dy[ id ] = std::move( c );
  };
 attach();
 attach();
 // a change of the array, at random; none that changes it for good under
 // a mute that promises no_rebuild: a value set and set back
 const auto change = [ & ]( void ) {
  const bool promise =
    std::find( plain.begin() , plain.end() , true ) != plain.end();
  const std::size_t n = a.size();
  if( promise ) {
   if( n > 0 ) {
    const std::size_t i = std::size_t( pick( int( n ) ) );
    const int old = a[ i ];
    a.set( i , old + 1 );
    a.set( i , old );
    }
   return;
   }
  switch( pick( 12 ) ) {
   case 0:
   case 1:
   case 2:
    if( n > 0 )
     a.set( std::size_t( pick( int( n ) ) ) , pick( 50 ) );
    break;
   case 3:
    if( n > 0 )
     a.add( std::size_t( pick( int( n ) ) ) , 1 + pick( 3 ) );
    break;
   case 4:
   case 5:
   case 6:
    if( n < 12 )
     a.push_back( pick( 50 ) );
    break;
   case 7:
   case 8:
    if( n > 0 )
     a.pop_back();
    break;
   case 9: {
    std::vector< std::size_t > I;
    for( std::size_t i = 0 ; i < n ; ++i )
     if( pick( 3 ) == 0 )
      I.push_back( i );
    a.erase_bulk( std::span< const std::size_t >( I ) );
    break;
    }
   case 10:
    if( pick( 4 ) == 0 )
     a.clear();
    break;
   default: {
    std::vector< int > w( std::size_t( pick( 6 ) ) );
    for( auto & x : w )
     x = pick( 50 );
    a.assign( w.begin() , w.end() );
    }
   }
  };
 // a call that an observer may leave by its exception
 const auto guarded = [ & ]( auto && f ) {
  try {
   f();
   }
  catch( const Fault & ) {
   }
  };
 for( ; step < steps() ; ++step ) {
  const bool quiet = bs.empty() && qs.empty();
  switch( pick( 20 ) ) {
   case 0:
   case 1:
   case 2:
   case 3:
   case 4:
   case 5:
    guarded( change );
    break;
   case 6:
    if( bs.size() < 3 )
     bs.push_back( ADS::batch( a ) );
    break;
   case 7:
   case 8:
    if( ! bs.empty() )
     guarded( [ & ]( void ) {
      Batch< Arr > b = std::move( bs.back() );
      bs.pop_back();
      b.close();
      } );
    break;
   case 9:
    if( ! bs.empty() )  // left by an exception: Rebuilt at the close
     try {
      Batch< Arr > b = std::move( bs.back() );
      bs.pop_back();
      guarded( change );
      throw( Abort() );
      }
     catch( const Abort & ) {
      }
    break;
   case 10:
    if( qs.size() < 2 ) {
     const bool promise = pick( 3 ) == 0;
     qs.push_back( std::make_unique< Quiet< Arr > >( a , ! promise ) );
     plain.push_back( promise );
     }
    break;
   case 11:
    if( ! qs.empty() )
     guarded( [ & ]( void ) {
      auto q = std::move( qs.back() );
      qs.pop_back();
      plain.pop_back();
      q->end();
      } );
    break;
   case 12:  // attach and detach, out of the batches
    if( bs.empty() ) {
     if( ( dy.size() < 4 ) && ( pick( 2 ) == 0 ) )
      attach();
     else if( ! dy.empty() ) {
      auto it = std::next( dy.begin() , pick( int( dy.size() ) ) );
      a.subject().detach( it->first );
      dy.erase( it );
      }
     }
    break;
   case 13: {  // a fuse, or a leave
    if( dy.empty() || ( pick( 3 ) == 0 ) )
     st.fuse = pick( 4 );
    else {
     auto & c = *std::next( dy.begin() , pick( int( dy.size() ) ) )->second;
     if( pick( 2 ) == 0 )
      c.fuse = pick( 4 );
     else
      c.leave = pick( 4 );
     }
    break;
    }
   case 14:  // a guard: the observer kept does the change itself
    if( quiet && ! dy.empty() && ( a.size() > 0 ) ) {
     auto it = std::next( dy.begin() , pick( int( dy.size() ) ) );
     const int id = it->first;
     Copy & c = *it->second;
     auto g = ADS::as( a , id );
     const std::size_t i = std::size_t( pick( int( a.size() ) ) );
     const int x = pick( 50 );
     guarded( [ & ]( void ) { a.set( i , x ); } );
     if( c.v.size() == a.size() )
      c.v[ i ] = x;
     if( pick( 3 ) == 0 ) {  // it leaves under the guard
      a.subject().detach( id );
      dy.erase( it );
      }
     g.end();
     }
    break;
   case 15:
   case 16:  // a checkpoint of the log
    if( quiet )
     snaps[ log.checkpoint() ] = a.values();
    break;
   case 17:
   case 18:  // a rollback of the log, to a checkpoint still valid
    if( quiet ) {
     const std::size_t lo = log.checkpoint() - log.size();
     std::vector< std::size_t > T;
     for( const auto & s : snaps )
      if( ( s.first >= lo ) && ( s.first <= log.checkpoint() ) )
       T.push_back( s.first );
     if( ! T.empty() ) {
      const std::size_t t = T[ std::size_t( pick( int( T.size() ) ) ) ];
      guarded( [ & ]( void ) { log.rollback( a , t ); } );
      MODEL_CHECK( a.values() == snaps[ t ] , "the rollback of the log" );
      snaps.erase( snaps.upper_bound( t ) , snaps.end() );
      }
     }
    break;
   default:
    break;
   }
  if( std::exchange( fg.hit , false ) )  // the log forgot
   snaps.clear();
  // the observers gone by Keep::Detach out of the reference
  for( auto it = dy.begin() ; it != dy.end() ; )
   if( it->second->left ) {
    MODEL_CHECK( ! a.subject().attached( it->first ) , "a leave" );
    it = dy.erase( it );
    }
   else
    ++it;
  if( ! ( bs.empty() && qs.empty() ) )
   continue;
  // out of the batches and of the mutes: every copy is the array
  MODEL_CHECK( ! a.subject().missedStatic( 0 ) && st.holds() ,
	       "the static observer" );
  for( const auto & [ id , c ] : dy ) {
   MODEL_CHECK( a.subject().attached( id ) , "an observer detached" );
   MODEL_CHECK( ! a.subject().missed( id ) && c->holds() ,
		"a dynamic observer" );
   }
  MODEL_CHECK( a.subject().buffered() == 0 , "events left collected" );
  }
 }

/*--------------------------------------------------------------------------*/
/*------------------------------- THE GRID ---------------------------------*/
/*--------------------------------------------------------------------------*/

/// the tag of the rows of a grid, an array of inner blocks
struct Rows
{
 static constexpr bool indexed = true;
 };

/// a grid: r rows, each an array of the cells of the row, an inner block
/// of tag Rows linked to the subject with its index
class Grid
{
 public:
 using modifications = mod::inner_t< Rows , ArrayEvents >;
 using Subject = Dynamic<>::bind< modifications >;
 using Row = ObservableArray< int , Relay< Subject , Rows > >;

 explicit Grid( std::size_t r ) {
  f_rows.reserve( r );
  for( std::size_t i = 0 ; i < r ; ++i ) {
   auto l = mod::link( f_sub , i );
   f_rows.emplace_back( 2 , 0 , l );
   }
  }

 Row & row( std::size_t i ) { return( f_rows[ i ] ); }
 [[nodiscard]] std::size_t rows( void ) const { return( f_rows.size() ); }
 Subject & subject( void ) { return( f_sub ); }

 private:
 Subject f_sub;
 std::vector< Row > f_rows;
 };

/// one random sequence on a grid, from \f$ \mathit{seed} \f$
void gridSequence( unsigned seed )
{
 std::mt19937 rng( seed );
 const auto pick = [ & ]( int n ) { return( int( rng() % unsigned( n ) ) ); };
 Grid g( 3 );
 // the copies of whole grid (as many as needed) and of each row
 std::map< int , std::unique_ptr< GridCopy > > all;
 std::vector< std::map< int , std::unique_ptr< Copy > > > per( g.rows() );
 std::vector< Batch< Grid > > bs;
 std::vector< Batch< Grid::Row > > rbs;  // a batch on a row, at the root
 std::vector< std::unique_ptr< Quiet< Grid::Row > > > qs;
 int step = 0;
 const auto attachAll = [ & ]( void ) {
  auto c = std::make_unique< GridCopy >();
  c->rows.resize( g.rows() );
  for( std::size_t i = 0 ; i < g.rows() ; ++i ) {
   c->rows[ i ].src = &g.row( i ).values();
   c->rows[ i ].v = g.row( i ).values();
   }
  const int id = g.subject().attachVia< mod::UnwrapAt< Rows > >( *c );
  all[ id ] = std::move( c );
  };
 const auto attachRow = [ & ]( std::size_t r ) {
  auto c = std::make_unique< Copy >();
  c->src = &g.row( r ).values();
  c->v = g.row( r ).values();
  const int id = g.subject().attachAt< Rows >( r , *c );
  per[ r ][ id ] = std::move( c );
  };
 attachAll();
 for( std::size_t r = 0 ; r < g.rows() ; ++r )
  attachRow( r );
 const auto change = [ & ]( void ) {
  auto & a = g.row( std::size_t( pick( int( g.rows() ) ) ) );
  const std::size_t n = a.size();
  switch( pick( 8 ) ) {
   case 0:
   case 1:
   case 2:
    if( n > 0 )
     a.set( std::size_t( pick( int( n ) ) ) , pick( 50 ) );
    break;
   case 3:
   case 4:
    if( n < 8 )
     a.push_back( pick( 50 ) );
    break;
   case 5:
    if( n > 0 )
     a.pop_back();
    break;
   case 6: {
    std::vector< std::size_t > I;
    for( std::size_t i = 0 ; i < n ; ++i )
     if( pick( 3 ) == 0 )
      I.push_back( i );
    a.erase_bulk( std::span< const std::size_t >( I ) );
    break;
    }
   default: {
    std::vector< int > w( std::size_t( pick( 4 ) ) );
    for( auto & x : w )
     x = pick( 50 );
    a.assign( w.begin() , w.end() );
    }
   }
  };
 const auto guarded = [ & ]( auto && f ) {
  try {
   f();
   }
  catch( const Fault & ) {
   }
  };
 for( ; step < steps() ; ++step ) {
  switch( pick( 16 ) ) {
   case 0:
   case 1:
   case 2:
   case 3:
   case 4:
   case 5:
    guarded( change );
    break;
   case 6:
    if( bs.size() + rbs.size() < 3 ) {
     if( pick( 2 ) == 0 )
      bs.push_back( ADS::batch( g ) );
     else
      rbs.push_back(
	ADS::batch( g.row( std::size_t( pick( int( g.rows() ) ) ) ) ) );
     }
    break;
   case 7:
   case 8:  // the innermost batch closed
    guarded( [ & ]( void ) {
     if( ! rbs.empty() ) {
      Batch< Grid::Row > b = std::move( rbs.back() );
      rbs.pop_back();
      b.close();
      }
     else if( ! bs.empty() ) {
      Batch< Grid > b = std::move( bs.back() );
      bs.pop_back();
      b.close();
      }
     } );
    break;
   case 9:  // left by an exception: the grid has no Rebuilt, the events go
    if( ! bs.empty() && rbs.empty() )  // out
     try {
      Batch< Grid > b = std::move( bs.back() );
      bs.pop_back();
      guarded( change );
      throw( Abort() );
      }
     catch( const Abort & ) {
      }
    break;
   case 10:
    if( qs.size() < 2 )
     qs.push_back( std::make_unique< Quiet< Grid::Row > >(
       g.row( std::size_t( pick( int( g.rows() ) ) ) ) , true ) );
    break;
   case 11:
    if( ! qs.empty() )
     guarded( [ & ]( void ) {
      auto q = std::move( qs.back() );
      qs.pop_back();
      q->end();
      } );
    break;
   case 12:  // attach and detach, out of the batches
    if( bs.empty() && rbs.empty() ) {
     const std::size_t r = std::size_t( pick( int( g.rows() ) ) );
     if( pick( 2 ) == 0 ) {
      if( per[ r ].size() < 3 )
       attachRow( r );
      else if( all.size() < 2 )
       attachAll();
      }
     else if( ! per[ r ].empty() ) {
      auto it = std::next( per[ r ].begin() , pick( int( per[ r ].size() ) ) );
      g.subject().detachAt< Rows >( r , it->first );
      per[ r ].erase( it );
      }
     }
    break;
   case 13: {  // a fuse, or a leave
    const std::size_t r = std::size_t( pick( int( g.rows() ) ) );
    if( per[ r ].empty() || ( pick( 3 ) == 0 ) ) {
     if( ! all.empty() )
      all.begin()->second->fuse = pick( 4 );
     }
    else {
     auto & c =
       *std::next( per[ r ].begin() , pick( int( per[ r ].size() ) ) )->second;
     if( pick( 2 ) == 0 )
      c.fuse = pick( 4 );
     else
      c.leave = pick( 4 );
     }
    break;
    }
   default:
    break;
   }
  for( std::size_t r = 0 ; r < g.rows() ; ++r )
   for( auto it = per[ r ].begin() ; it != per[ r ].end() ; )
    if( it->second->left ) {
     MODEL_CHECK( ! g.subject().attachedAt< Rows >( r , it->first ) ,
		  "a leave" );
     it = per[ r ].erase( it );
     }
    else
     ++it;
  if( ! ( bs.empty() && rbs.empty() && qs.empty() ) )
   continue;
  for( std::size_t r = 0 ; r < g.rows() ; ++r )
   for( const auto & [ id , c ] : per[ r ] )
    MODEL_CHECK( c->holds() , "an observer of a row" );
  for( auto & [ id , c ] : all ) {
   if( g.subject().missed( id ) ) {  // the grid has no Rebuilt: missed,
    g.subject().clearMissed( id );   // and brought up to date by us
    c->resync();
    }
   MODEL_CHECK( c->holds() , "an observer of the grid" );
   }
  MODEL_CHECK( g.subject().buffered() == 0 , "events left collected" );
  }
 }

}  // end( namespace )

/*--------------------------------------------------------------------------*/
/*------------------------------- THE TESTS --------------------------------*/
/*--------------------------------------------------------------------------*/

// an ObservableArray with a static observer, dynamic ones and an UndoLog
ADS_TEST( "model-array" )
{
 for( int s = 0 ; s < sequences() ; ++s )
  arraySequence( 1000u + unsigned( s ) );
 }

// a grid of arrays, its inner blocks, with observers of the grid and of
// each row, batches on the grid and on a row, mutes of a row
ADS_TEST( "model-blocks" )
{
 for( int s = 0 ; s < sequences() ; ++s )
  gridSequence( 2000u + unsigned( s ) );
 }

/*--------------------------------------------------------------------------*/

int main( int argc , char ** argv )
{
 return( ADS::test::main( argc , argv ) );
 }

/*--------------------------------------------------------------------------*/
/*--------------------- End File engineered_model.cpp ----------------------*/
/*--------------------------------------------------------------------------*/
