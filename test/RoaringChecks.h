/*--------------------------------------------------------------------------*/
/*-------------------------- File RoaringChecks.h --------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * The checks of `BasicRoaringBitmap` [see ADS/set/RoaringBitmap.h] that the
 * tests run on each engine, the one of ADS in ordered.cpp and the one of
 * CRoaring in interop_columnar.cpp, where its library is linked: the sets
 * against std::set (sets of few and of many items per chunk, the four
 * operations on every pair of them, insertions and removals that cross the
 * 4096 items of an array, the items 0, 65535, 65536 and the largest one,
 * the iterators, rank(), select() and lowerBound(), copies, and items not
 * sorted), and the changes told to the observers, static and dynamic.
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

#ifndef __ADS_RoaringChecks
 #define __ADS_RoaringChecks
/* self-identification: #endif constant */

/*--------------------------------------------------------------------------*/
/*------------------------------ INCLUDES ----------------------------------*/
/*--------------------------------------------------------------------------*/

#include "ADSTest.h"

#include "ADS/set/RoaringBitmap.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <iterator>
#include <random>
#include <set>
#include <type_traits>
#include <utility>
#include <vector>

/*--------------------------------------------------------------------------*/
/*--------------------------- NAMESPACE ------------------------------------*/
/*--------------------------------------------------------------------------*/

namespace ADS::roaringchecks
{

/*--------------------------------------------------------------------------*/
/*-------------------------------- THE SETS --------------------------------*/
/*--------------------------------------------------------------------------*/

/// the set `RB` (a `BasicRoaringBitmap` with no observer) against std::set
template< class RB >
void checkRoaringBitmap( void )
{
 std::mt19937_64 g( 40 );
 auto make = [ & ]( int kind ) {
  std::set< std::uint32_t > S;
  const std::size_t n = kind == 0 ? 3000 : kind == 1 ? 30000 : 9000;
  while( S.size() < n ) {
   std::uint32_t x;
   if( kind == 0 )
    x = std::uint32_t( g() );  // sparse
   else if( kind == 1 )
    x = std::uint32_t( g() % 160000 );  // dense
   else
    x = std::uint32_t( ( g() % 3 ) << 16 | ( g() % 9000 ) );
   S.insert( x );
   }
  for( std::uint32_t x : { 0u , 65535u , 65536u , 0xFFFFFFFFu } )
   S.insert( x );
  return( S );
  };
 auto items = []( const RB & R ) {
  std::vector< std::uint32_t > V( R.begin() , R.end() );
  CHECK( V == R.items() );
  CHECK( V.size() == R.size() );
  return( V );
  };
 std::vector< std::set< std::uint32_t > > S;
 std::vector< RB > R;
 for( int k = 0 ; k < 3 ; ++k ) {
  S.push_back( make( k ) );
  const std::vector< std::uint32_t > V( S.back().begin() , S.back().end() );
  R.emplace_back( V.data() , V.size() );
  CHECK( items( R.back() ) == V );
  }
 CHECK( R[ 1 ].bitmaps() > 0 );
 for( int a = 0 ; a < 3 ; ++a )
  for( int b = 0 ; b < 3 ; ++b ) {
   std::vector< std::uint32_t > u , i , d , x;
   std::set_union( S[ a ].begin() , S[ a ].end() , S[ b ].begin() ,
		   S[ b ].end() ,
		   std::back_inserter( u ) );
   std::set_intersection( S[ a ].begin() , S[ a ].end() , S[ b ].begin() ,
			  S[ b ].end() , std::back_inserter( i ) );
   std::set_difference( S[ a ].begin() , S[ a ].end() , S[ b ].begin() ,
			S[ b ].end() , std::back_inserter( d ) );
   std::set_symmetric_difference( S[ a ].begin() , S[ a ].end() ,
				  S[ b ].begin() ,
				  S[ b ].end() , std::back_inserter( x ) );
   CHECK( items( setUnion( R[ a ] , R[ b ] ) ) == u );
   CHECK( items( setIntersection( R[ a ] , R[ b ] ) ) == i );
   CHECK( items( setDifference( R[ a ] , R[ b ] ) ) == d );
   CHECK( items( setSymmetricDifference( R[ a ] , R[ b ] ) ) == x );
   }
 {  // across 4096, both ways
  RB T;
  std::set< std::uint32_t > ref;
  for( int t = 0 ; t < 30000 ; ++t ) {
   const std::uint32_t v = std::uint32_t( 70000 + g() % 9000 );
   if( t < 15000 || g() % 2 ) {
    CHECK( T.insert( v ) == ref.insert( v ).second );
    }
   else
    CHECK( T.remove( v ) == ( ref.erase( v ) == 1 ) );
   CHECK( T.size() == ref.size() );
   }
  for( std::uint32_t v = 69990 ; v < 79010 ; ++v )
   CHECK( T.contains( v ) == ( ref.count( v ) == 1 ) );
  CHECK( items( T ) ==
	 std::vector< std::uint32_t >( ref.begin() , ref.end() ) );
  for( auto v : std::vector< std::uint32_t >( ref.begin() , ref.end() ) )
   CHECK( T.remove( v ) );
  CHECK( T.empty() && ( T.containers() == 0 ) && ( T.begin() == T.end() ) );
  }
 for( int k = 0 ; k < 3 ; ++k ) {  // ranks, selections, bounds
  const std::vector< std::uint32_t > V( S[ k ].begin() , S[ k ].end() );
  for( int q = 0 ; q < 2000 ; ++q ) {
   const std::uint32_t x = q % 3
			     ? std::uint32_t( g() )
			     : V[ g() % V.size() ] + std::uint32_t( q % 2 );
   const auto lb = std::lower_bound( V.begin() , V.end() , x );
   const std::size_t r = std::size_t( lb - V.begin() );
   CHECK( R[ k ].rank( x ) == r );
   const auto it = R[ k ].lowerBound( x );
   CHECK( ( it == R[ k ].end() ) == ( lb == V.end() ) );
   if( lb != V.end() ) {
    CHECK( *it == *lb );
    CHECK( *R[ k ].select( r ) == *lb );
    }
   }
  CHECK( R[ k ].select( V.size() ) == R[ k ].end() );
  CHECK( ( *R[ k ].select( 0 ) == V.front() ) &&
	 ( *R[ k ].lowerBound( 0xFFFFFFFFu ) == 0xFFFFFFFFu ) );
  }
 RB C = R[ 1 ];  // a copy is independent
 C.remove( 0 );
 CHECK( R[ 1 ].contains( 0 ) && ! C.contains( 0 ) );
 RB E;
 CHECK( E.empty() && setIntersection( E , R[ 0 ] ).empty() );
 CHECK( setUnion( E , R[ 2 ] ).size() == R[ 2 ].size() );
 const std::vector< std::uint32_t > U = { 5 , 3 };
 CHECK_THROWS( RB( U.data() , U.size() ) , contract_violation );
 }

/*--------------------------------------------------------------------------*/
/*------------------------------- THE EVENTS -------------------------------*/
/*--------------------------------------------------------------------------*/

/// an observer that keeps the events of a set and checks, at each one,
/// that an erasure is told before the removal and an insertion after
template< class S >
struct RoaringLog
{
 const S * s = nullptr;                  ///< the set, once known
 std::vector< std::uint32_t > ins , era;  ///< the items told, in order
 int bulkIns = 0 , bulkEra = 0;           ///< the bulk events
 int cleared = 0 , rebuilt = 0;           ///< the other events
 bool order = true;                      ///< told when they should be

 /// no event, the set `t`
 void reset( const S * t ) {
  *this = RoaringLog();
  s = t;
  }

 template< class E >
 void on( const E & e ) noexcept {
  using T = std::remove_cvref_t< E >;
  if constexpr( std::is_same_v< T , typename S::Inserted > ) {
   ins.push_back( e.key );
   order = order && ( e.h == e.key ) && ( ! s || s->contains( e.key ) );
   }
  else if constexpr( std::is_same_v< T , typename S::Erased > ) {
   era.push_back( e.key );
   order = order && ( e.h == e.key ) && ( ! s || s->contains( e.key ) );
   }
  else if constexpr( std::is_same_v< T , typename S::BulkInserted > ) {
   ++bulkIns;
   for( const std::uint32_t x : e.hs ) {
    ins.push_back( x );
    order = order && ( ! s || s->contains( x ) );
    }
   }
  else if constexpr( std::is_same_v< T , typename S::BulkErased > ) {
   ++bulkEra;
   for( const std::uint32_t x : e.hs ) {
    era.push_back( x );
    order = order && ( ! s || s->contains( x ) );
    }
   }
  else if constexpr( std::is_same_v< T , mod::Cleared > )
   ++cleared;
  else if constexpr( std::is_same_v< T , mod::Rebuilt > )
   ++rebuilt;
  }
 };

/// the changes of a set on the engine `E` told to a dynamic and to a static
/// observer: an insertion and a removal only when they change the set, the
/// items that an operation with another set inserts or erases, and those
/// of an operation of a set with itself, exactly; the clear, the swap and
/// the move
template< class E >
void checkRoaringEvents( void )
{
 using D = BasicRoaringBitmap< E , Dynamic<> >;
 using U = std::vector< std::uint32_t >;
 RoaringLog< D > o;
 D a;
 o.s = &a;
 const int id = a.attach( o );
 CHECK( a.insert( 7 ) && ! a.insert( 7 ) && a.insert( 70000 ) );
 CHECK( ! a.remove( 8 ) && a.remove( 7 ) && ! a.remove( 7 ) );
 CHECK( ( o.ins == U{ 7 , 70000 } ) && ( o.era == U{ 7 } ) && o.order );
 for( std::uint32_t x = 0 ; x < 6000 ; ++x )  // a bitmap and an array
  a.insert( 2 * x );
 D b;
 for( std::uint32_t x = 5000 ; x < 7000 ; ++x )
  b.insert( 2 * x + ( x % 2 ) );
 std::set< std::uint32_t > A( a.begin() , a.end() ) , B( b.begin() , b.end() );
 auto minus = []( const std::set< std::uint32_t > & X ,
		  const std::set< std::uint32_t > & Y ) {
  U Z;
  std::set_difference( X.begin() , X.end() , Y.begin() , Y.end() ,
		       std::back_inserter( Z ) );
  return( Z );
  };
 auto both = []( const std::set< std::uint32_t > & X ,
		 const std::set< std::uint32_t > & Y ) {
  U Z;
  std::set_intersection( X.begin() , X.end() , Y.begin() , Y.end() ,
			 std::back_inserter( Z ) );
  return( Z );
  };
 o.reset( &a );
 a.unionWith( b );  // the items of b not in a, after
 CHECK( ( o.ins == minus( B , A ) ) && o.era.empty() && o.bulkIns == 1 );
 CHECK( o.order );
 A.insert( B.begin() , B.end() );
 const U before( A.begin() , A.end() );
 o.reset( &a );
 a.intersectWith( b );  // the items not in b, before
 CHECK( ( o.era == minus( A , B ) ) && o.ins.empty() && o.order );
 CHECK( a.items() == both( A , B ) );
 a = D( before.data() , before.size() );  // a Rebuilt, the observer kept
 A = std::set< std::uint32_t >( before.begin() , before.end() );
 o.reset( &a );
 a.differenceWith( b );  // the items in b, before
 CHECK( ( o.era == both( A , B ) ) && o.ins.empty() && o.order );
 A = std::set< std::uint32_t >( a.begin() , a.end() );
 for( std::uint32_t x = 0 ; x < 3000 ; ++x )
  b.insert( 3 * x );
 B = std::set< std::uint32_t >( b.begin() , b.end() );
 o.reset( &a );
 a.symmetricDifferenceWith( b );  // both: the common items, then the new
 CHECK( ( o.era == both( A , B ) ) && ( o.ins == minus( B , A ) ) );
 CHECK( ( o.bulkEra == 1 ) && ( o.bulkIns == 1 ) && o.order );
 o.reset( &a );
 a.unionWith( a );  // nothing changes, nothing is told
 a.intersectWith( a );
 CHECK( o.ins.empty() && o.era.empty() );
 const U all = a.items();
 a.differenceWith( a );  // all the items, before
 CHECK( ( o.era == all ) && a.empty() && o.order );
 a.insert( 1 );
 o.reset( &a );
 a.clear();
 CHECK( ( o.cleared == 1 ) && a.empty() );
 a.insert( 2 );
 RoaringLog< D > p;
 D c;
 c.attach( p );
 a.swap( c );  // to both
 CHECK( ( o.rebuilt == 1 ) && ( p.rebuilt == 1 ) && c.contains( 2 ) );
 o.reset( nullptr );
 D m( std::move( c ) );  // c is left empty, its observer told
 CHECK( ( p.cleared == 1 ) && c.empty() && m.contains( 2 ) );
 a.detach( id );
 a.insert( 99 );
 CHECK( o.ins.empty() );
 // a static observer, the same events
 using S = BasicRoaringBitmap< E , Static< RoaringLog< D > > >;
 RoaringLog< D > q;
 S s( q );
 CHECK( s.insert( 5 ) && ! s.insert( 5 ) && s.remove( 5 ) );
 CHECK( ( q.ins == U{ 5 } ) && ( q.era == U{ 5 } ) );
 // no observer: the plain engine, which tells nothing
 const BasicRoaringBitmap< E > n( all.data() , all.size() );
 CHECK( n.items() == all && ( n.engine().size() == all.size() ) );
 }

/*--------------------------------------------------------------------------*/

}  // end( namespace ADS::roaringchecks )

/*--------------------------------------------------------------------------*/

#endif /* RoaringChecks.h included */

/*--------------------------------------------------------------------------*/
/*------------------------ End File RoaringChecks.h ------------------------*/
/*--------------------------------------------------------------------------*/
