/*--------------------------------------------------------------------------*/
/*--------------------------- File positions.cpp ---------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * The benchmark of the indices of the positions of objects in a vector,
 * from their addresses to positions of 32 bits: PositionIndex of ADS
 * against std::unordered_map, ADS::FlatHashTable and, if Boost is found,
 * boost::unordered_flat_map, each with its default hash, on a vector of n
 * objects of 32 bytes:
 *
 * - build: the index of the vector, from empty, with no reserve;
 * - lookup: the positions of n objects drawn at random;
 * - renumber: the erasure from the vector of a random tenth of the
 *   positions, given sorted: the keys of the positions erased go away and
 *   the others move to their new positions; ADS by renumber(), the others
 *   by erasing those keys and rewriting each position by a table from the
 *   old positions to the new ones (built in the clock);
 * - renumber-one: the same for the erasure of one position in the middle;
 * - renumber-array and renumber-array-one: the same erasures from the
 *   vector itself, the pointers after them moved back, with the index
 *   following it: "ADS::PositionIndex observer" by erase_bulk() of an
 *   ObservableArray of the pointers whose static observer is the index (the
 *   event BulkErased its renumber()), against "ADS::PositionIndex by hand",
 *   the same compaction of a std::vector and renumber() called after it,
 *   the code that the observer saves.
 *
 * Each cell is the median of r runs, in nanoseconds per object (per lookup
 * for lookup); the contracts are off (ADS_CONTRACTS=0).
 *
 *   positions [ -r runs ] [ -s seed ] n1 n2 ...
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

#include "ADS/dictionary/FlatHashTable.h"
#include "ADS/dictionary/PositionIndex.h"
#include "ADS/sequence/ObservableArray.h"

#if __has_include( <boost/unordered/unordered_flat_map.hpp> )
 #include <boost/unordered/unordered_flat_map.hpp>
 #define ADS_HAS_BOOST 1
#endif

#include <memory>
#include <unordered_map>

using namespace ADS::bench;

namespace
{

/// an object of a model
struct Row
{
 std::uint64_t w[ 4 ];
 };

using Pos = std::uint32_t;

std::vector< Row > rows;                   ///< the objects
std::vector< const Row * > v;              ///< their vector
std::vector< std::uint32_t > probe;        ///< the positions looked up
std::vector< Pos > erased , one;            ///< the positions erased
std::vector< std::size_t > erasedZ , oneZ;  ///< the same, of std::size_t

/// the pointers of v after the erasure of the sorted positions E, the
/// others moved back in their order
template< class V , class E >
void compact( V & a , const E & e )
{
 if( e.empty() )
  return;
 std::size_t w = e.front();
 for( std::size_t k = 0 ; k < e.size() ; ++k ) {
  const std::size_t end = k + 1 < e.size() ? e[ k + 1 ] : a.size();
  for( std::size_t i = std::size_t( e[ k ] ) + 1 ; i < end ; ++i )
   a[ w++ ] = a[ i ];
  }
 a.resize( w );
 }

/// the cases of a map of the standard interface, made by make()
template< class M , class Make >
void standard( const std::string & who , std::size_t n , int r , Make && make )
{
 if( skip( who ) )
  return;
 print( "positions" , "build" , n , who ,
	median( []() { return( 0 ); } ,
		[ & ]( int ) {
		 M m = make();
		 for( std::size_t i = 0 ; i < n ; ++i )
		  m.emplace( v[ i ] , Pos( i ) );
		 sink = sink + m.size();
		 } ,
		r , n ) );
 M full = make();
 for( std::size_t i = 0 ; i < n ; ++i )
  full.emplace( v[ i ] , Pos( i ) );
 print( "positions" , "lookup" , n , who ,
	median( []() { return( 0 ); } ,
		[ & ]( int ) {
		 std::uint64_t t = 0;
		 for( const std::uint32_t i : probe )
		  t += full.find( v[ i ] )->second;
		 sink = sink + t;
		 } ,
		r , n ) );
 for( const auto * E : { &erased , &one } )
  print( "positions" , E == &erased ? "renumber" : "renumber-one" , n , who ,
	 median( [ & ]() { return( full ); } ,
		 [ & ]( M & m ) {
		  std::vector< Pos > to( n );  // the old positions to the new
		  std::size_t k = 0 , d = 0;
		  for( std::size_t i = 0 ; i < n ; ++i )
		   if( ( k < E->size() ) && ( ( *E )[ k ] == i ) ) {
		    to[ i ] = Pos( -1 );
		    ++k;
		    }
		   else
		    to[ i ] = Pos( d++ );
		  for( const Pos e : *E )
		   m.erase( v[ e ] );
		  for( auto & [ p , i ] : m )
		   i = to[ i ];
		  sink = sink + m.size();
		  } ,
		 r , n ) );
 }

}  // end( namespace )

int main( int argc , char ** argv )
{
 const Options o( argc , argv , { 100000 , 1000000 } );
 for( std::size_t n : o.sizes ) {
  const int r = o.runs;
  std::mt19937_64 g( o.seed );
  rows.assign( n , Row{} );
  v.resize( n );
  for( std::size_t i = 0 ; i < n ; ++i )
   v[ i ] = &rows[ i ];
  probe.resize( n );
  for( auto & p : probe )
   p = std::uint32_t( g() % n );
  erased.clear();
  for( std::size_t i = 0 ; i < n ; ++i )
   if( g() % 10 == 0 )
    erased.push_back( Pos( i ) );
  one = { Pos( n / 2 ) };
  erasedZ.assign( erased.begin() , erased.end() );
  oneZ.assign( one.begin() , one.end() );

  using U = std::unordered_map< const Row * , Pos >;
  for( const char * who : { "std::unordered_map" , "std::unordered_map A/A" } )
   standard< U >( who , n , r , []() { return( U() ); } );
#ifdef ADS_HAS_BOOST
  using B = boost::unordered_flat_map< const Row * , Pos >;
  standard< B >( "boost::unordered_flat_map" , n , r ,
		 []() { return( B() ); } );
#endif

  // FlatHashTable: build and lookup, no update of the values in a pass
  using F = ADS::FlatHashTable< const Row * , Pos >;
  if( ! skip( "ADS::FlatHashTable" ) ) {
   print( "positions" , "build" , n , "ADS::FlatHashTable" ,
	  median( []() { return( 0 ); } ,
		  [ & ]( int ) {
		   F m;
		   for( std::size_t i = 0 ; i < n ; ++i )
		    m.insert( v[ i ] , Pos( i ) );
		   sink = sink + m.size();
		   } ,
		  r , n ) );
   {
    F m;
    for( std::size_t i = 0 ; i < n ; ++i )
     m.insert( v[ i ] , Pos( i ) );
    print( "positions" , "lookup" , n , "ADS::FlatHashTable" ,
	   median( []() { return( 0 ); } ,
		   [ & ]( int ) {
		    std::uint64_t t = 0;
		    for( const std::uint32_t i : probe )
		     t += *m.find( v[ i ] );
		    sink = sink + t;
		    } ,
		   r , n ) );
    }
   }

  using P = ADS::PositionIndex< Row >;
  if( ! skip( "ADS::PositionIndex" ) ) {
   print( "positions" , "build" , n , "ADS::PositionIndex" ,
	  median( []() { return( 0 ); } ,
		  [ & ]( int ) {
		   P m;
		   for( std::size_t i = 0 ; i < n ; ++i )
		    m.insert( v[ i ] , Pos( i ) );
		   sink = sink + m.size();
		   } ,
		  r , n ) );
   P full;
   full.assign( v );
   print( "positions" , "lookup" , n , "ADS::PositionIndex" ,
	  median( []() { return( 0 ); } ,
		  [ & ]( int ) {
		   std::uint64_t t = 0;
		   for( const std::uint32_t i : probe )
		    t += full.find( v[ i ] );
		   sink = sink + t;
		   } ,
		  r , n ) );
   for( const auto * E : { &erased , &one } )
    print( "positions" , E == &erased ? "renumber" : "renumber-one" , n ,
	   "ADS::PositionIndex" ,
	   median( [ & ]() { return( full ); } ,
		   [ & ]( P & m ) {
		    m.renumber( *E );
		    sink = sink + m.size();
		    } ,
		   r , n ) );
   }

  // the index that follows its vector: by its event, and by hand
  using A = ADS::ObservableArray< const Row * , ADS::Static< P > >;
  struct Observed
  {
   P X;
   A a;
   Observed( void ) : a( 0 , nullptr , X ) {
    X.assign( v );
    a.assign( v.begin() , v.end() );  // Rebuilt, which the index ignores
    }
   };
  struct ByHand
  {
   P X;
   std::vector< const Row * > a = v;
   ByHand( void ) { X.assign( v ); }
   };
  for( const auto * E : { &erasedZ , &oneZ } ) {
   const char * c = E == &erasedZ ? "renumber-array" : "renumber-array-one";
   if( ! skip( "ADS::PositionIndex observer" ) )
    print( "positions" , c , n , "ADS::PositionIndex observer" ,
	   median( []() { return( std::make_unique< Observed >() ); } ,
		   [ & ]( auto & o ) {
		    o->a.erase_bulk( *E );
		    sink = sink + o->X.size();
		    } ,
		   r , n ) );
   if( ! skip( "ADS::PositionIndex by hand" ) )
    print( "positions" , c , n , "ADS::PositionIndex by hand" ,
	   median( []() { return( std::make_unique< ByHand >() ); } ,
		   [ & ]( auto & o ) {
		    compact( o->a , *E );
		    o->X.renumber( E == &erasedZ ? erased : one );
		    sink = sink + o->X.size();
		    } ,
		   r , n ) );
   }
  }
 return( 0 );
 }

/*--------------------------------------------------------------------------*/
/*------------------------- End File positions.cpp -------------------------*/
/*--------------------------------------------------------------------------*/
