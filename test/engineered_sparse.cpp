/*--------------------------------------------------------------------------*/
/*---------------------- File engineered_sparse.cpp ------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * Tests of the engineered structures of the rows of a model, beyond the
 * book: the index of the positions of objects against std::unordered_map,
 * with its renumbering after the erasure of positions, under good and
 * adversarial hashes, and as an observer of an ObservableArray of pointers;
 * the assembly of the compressed forms from triplets
 * against an assembly by std::map; the compressed rows that grow and
 * shrink against a vector of rows; and the fingerprints of the rows with
 * their zeros and NaNs, at the level 3 of the contracts.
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

#include "ADS/dictionary/PositionIndex.h"
#include "ADS/dictionary/RowFingerprint.h"
#include "ADS/numeric/DynamicCsr.h"
#include "ADS/numeric/SparseAssembly.h"
#include "ADS/sequence/ObservableArray.h"

#include <algorithm>
#include <bit>
#include <cmath>
#include <cstdint>
#include <limits>
#include <map>
#include <random>
#include <set>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

/*--------------------------------------------------------------------------*/
/*------------------------------- USING ------------------------------------*/
/*--------------------------------------------------------------------------*/

using namespace ADS;

namespace
{

/// an object of a model
struct Row
{
 int id = 0;
 };

/// the worst hash: every key at home 7
struct Constant
{
 std::size_t operator()( const Row * ) const { return( 7 ); }
 };

/// a hash of few homes, the address over 64: long runs that wrap
struct Coarse
{
 std::size_t operator()( const Row * p ) const {
  return( std::size_t( reinterpret_cast< std::uintptr_t >( p ) >> 6 ) );
  }
 };

/// the index of v rebuilt by hand
template< class H , class V >
bool indexes( const PositionIndex< Row , H > & X , const V & v )
{
 if( X.size() != v.size() )
  return( false );
 for( std::size_t i = 0 ; i < v.size() ; ++i )
  if( X.find( v[ i ] ) != i )
   return( false );
 std::size_t n = 0;
 bool ok = true;
 X.forEach( [ & ]( const Row * p , std::uint32_t i ) {
  ++n;
  ok = ok && ( i < v.size() ) && ( v[ i ] == p );
  } );
 return( ok && ( n == v.size() ) );
 }

/// random erasures of positions from a vector of n objects and its index,
/// in rounds, the index renumbered and compared with the vector
template< class H >
void erasures( std::size_t n , unsigned seed )
{
 std::mt19937_64 g( seed );
 std::vector< Row > rows( 2 * n );
 std::vector< Row * > v;
 for( std::size_t i = 0 ; i < n ; ++i )
  v.push_back( &rows[ i ] );
 PositionIndex< Row , H > X;
 X.assign( v );
 CHECK( indexes( X , v ) );
 std::size_t next = n;
 for( int round = 0 ; round < 12 && ! v.empty() ; ++round ) {
  std::vector< std::uint32_t > E;
  switch( round % 6 ) {
   case 0:
    E = { 0 };
    break;  // the first
   case 1:
    E = { std::uint32_t( v.size() - 1 ) };
    break;  // the last
   case 2:  // a block
    for( std::size_t i = v.size() / 3 ; i < v.size() / 2 ; ++i )
     E.push_back( std::uint32_t( i ) );
    break;
   case 3:
    break;   // none
   default:  // a random half
    for( std::size_t i = 0 ; i < v.size() ; ++i )
     if( g() % 2 )
      E.push_back( std::uint32_t( i ) );
   }
  for( auto e = E.rbegin() ; e != E.rend() ; ++e )
   v.erase( v.begin() + *e );
  X.renumber( E );
  CHECK( indexes( X , v ) );
  for( std::size_t k = 0 ; k < n / 8 && next < rows.size() ; ++k ) {
   X.insert( &rows[ next ] , std::uint32_t( v.size() ) );  // appended
   v.push_back( &rows[ next++ ] );
   }
  CHECK( indexes( X , v ) );
  }
 std::vector< std::uint32_t > all( v.size() );  // everything erased
 for( std::size_t i = 0 ; i < all.size() ; ++i )
  all[ i ] = std::uint32_t( i );
 X.renumber( all );
 CHECK( X.empty() && ( X.find( &rows[ 0 ] ) == X.NONE ) );
 }

/// the compressed form of triplets by std::map, by major index
std::map< std::pair< long , long > , double >
byMap( const std::vector< long > & major , const std::vector< long > & minor ,
       const std::vector< double > & value )
{
 std::map< std::pair< long , long > , double > M;
 for( std::size_t k = 0 ; k < major.size() ; ++k )
  M[ { major[ k ] , minor[ k ] } ] += value[ k ];
 return( M );
 }

/// true if beg, ind and val are the compressed form of M, the minor
/// indices increasing in each major one
template< class I >
bool compressed( const std::map< std::pair< long , long > , double > & M ,
		 std::size_t nmajor , const std::vector< I > & beg ,
		 const std::vector< I > & ind ,
		 const std::vector< double > & val , std::size_t z )
{
 if( ( beg.size() != nmajor + 1 ) || ( beg[ 0 ] != 0 ) ||
     ( std::size_t( beg[ nmajor ] ) != z ) || ( z != M.size() ) )
  return( false );
 auto it = M.begin();
 for( std::size_t i = 0 ; i < nmajor ; ++i )
  for( I k = beg[ i ] ; k < beg[ i + 1 ] ; ++k , ++it )
   if( ( it == M.end() ) || ( it->first.first != long( i ) ) ||
       ( it->first.second != long( ind[ std::size_t( k ) ] ) ) ||
       ( std::abs( it->second - val[ std::size_t( k ) ] ) > 1e-9 ) )
    return( false );
 return( it == M.end() );
 }

}  // end( namespace )

/*--------------------------------------------------------------------------*/
/*-------------------------------- TESTS -----------------------------------*/
/*--------------------------------------------------------------------------*/

// PositionIndex against std::unordered_map: random insertions, replaced
// positions, erasures and lookups of keys present and absent, across many
// doublings, with the hash of ADS, a constant hash and a coarse one; the
// empty index, clear(), reserve(), the copies and moves, the contracts
ADS_TEST( "position-index" )
{
 PositionIndex< Row > E;
 Row a;
 CHECK( E.empty() && E.capacity() == 0 && E.find( &a ) == E.NONE &&
	! E.erase( &a ) && ! E.contains( &a ) );
 CHECK_THROWS( E.insert( nullptr , 0 ) , contract_violation );
 CHECK_THROWS( E.insert( &a , E.NONE ) , contract_violation );
 CHECK_THROWS( ( void )E.find( nullptr ) , contract_violation );
 CHECK( E.insert( &a , 5 ) && ! E.insert( &a , 6 ) && E.find( &a ) == 6 &&
	E.size() == 1 && E.capacity() >= 1 );
 CHECK( E.erase( &a ) && E.empty() && ! E.erase( &a ) );
 E.reserve( 1000 );
 CHECK( E.capacity() >= 1000 && E.empty() );
 auto random = [ & ]< class H >( H , std::size_t keys , int steps ) {
  std::mt19937_64 g( keys );
  std::vector< Row > rows( keys );
  PositionIndex< Row , H > X;
  std::unordered_map< const Row * , std::uint32_t > U;
  for( int t = 0 ; t < steps ; ++t ) {
   const Row * p = &rows[ g() % keys ];
   const std::uint32_t i = std::uint32_t( g() % 1000000 );
   switch( g() % 4 ) {
    case 0:
    case 1:
     CHECK( X.insert( p , i ) == U.insert_or_assign( p , i ).second );
     break;
    case 2:
     CHECK( X.erase( p ) == ( U.erase( p ) == 1 ) );
     break;
    default: {
     const auto it = U.find( p );
     CHECK( X.find( p ) == ( it == U.end() ? X.NONE : it->second ) );
     }
    }
   CHECK( X.size() == U.size() );
   }
  for( const auto & [ p , i ] : U )
   CHECK( X.find( p ) == i );
  PositionIndex< Row , H > Y( X ) , Z;
  Z = std::move( X );
  CHECK( X.empty() && Y.size() == U.size() && Z.size() == U.size() );
  for( const auto & [ p , i ] : U )
   CHECK( Y.find( p ) == i && Z.find( p ) == i );
  Z.clear();
  CHECK( Z.empty() && Z.capacity() == Y.capacity() &&
	 Z.find( U.begin()->first ) == Z.NONE );
  };
 random( FastHash< const Row * >() , 50 , 20000 );
 random( FastHash< const Row * >() , 5000 , 200000 );
 random( Constant() , 300 , 20000 );
 random( Coarse() , 3000 , 100000 );
 }

// renumber(): the erasure of the first, the last, a block, nothing, a
// random half and everything, the appended keys between, on small and
// large indices, with the hash of ADS and the adversarial ones whose runs
// cover most of the table and wrap; the contracts of the positions
ADS_TEST( "position-index-renumber" )
{
 erasures< FastHash< const Row * > >( 1 , 1 );
 erasures< FastHash< const Row * > >( 100 , 2 );
 erasures< FastHash< const Row * > >( 30000 , 3 );
 erasures< Constant >( 200 , 4 );
 erasures< Coarse >( 5000 , 5 );
 Row r[ 3 ];
 PositionIndex< Row > X;
 X.insert( &r[ 0 ] , 10 );
 X.insert( &r[ 1 ] , 20 );
 X.insert( &r[ 2 ] , 3 );
 X.renumber( std::vector< std::uint32_t >{ 4 , 5 } );  // past the last
 CHECK( X.find( &r[ 0 ] ) == 8 && X.find( &r[ 1 ] ) == 18 &&
	X.find( &r[ 2 ] ) == 3 );
 X.renumber( std::vector< std::uint32_t >{} );
 CHECK( X.size() == 3 && X.find( &r[ 2 ] ) == 3 );
 CHECK_THROWS( X.renumber( std::vector< std::uint32_t >{ 2 , 1 } ) ,
	       contract_violation );
 CHECK_THROWS( X.renumber( std::vector< std::uint32_t >{ 1 , 1 } ) ,
	       contract_violation );
 PositionIndex< Row > E;  // nothing to renumber
 E.renumber( std::vector< std::uint32_t >{ 0 , 7 } );
 CHECK( E.empty() );
 }

// PositionIndex as an observer of an ObservableArray of pointers: static,
// with the changes one at a time (push_back(), pop_back(), set(),
// erase_bulk() of the first, of the last, of none, of all), and attached at
// run time, with random changes in batches of up to 32, whose net events
// come by handle in the order of their first one; the positions of a
// BulkErased not sorted, with repetitions, of 32 and of 64 bits, sorted in
// a copy; clear(); the contracts of erase_bulk()
ADS_TEST( "position-index-observer" )
{
 std::vector< Row > rows( 4096 );
 std::size_t next = 0;
 PositionIndex< Row > X;
 ObservableArray< const Row * , Static< PositionIndex< Row > > > a( 0 ,
								    nullptr ,
								   X );
 for( int i = 0 ; i < 10 ; ++i )
  a.push_back( &rows[ next++ ] );
 CHECK( indexes( X , a.values() ) && ( X.size() == 10 ) );
 a.set( 3 , &rows[ next++ ] );
 a.pop_back();
 CHECK( indexes( X , a.values() ) && ( X.find( &rows[ 9 ] ) == X.NONE ) );
 const Row * gone = a[ 0 ];
 a.erase_bulk( std::vector< std::size_t >{ 0 , 4 , 8 } );
 CHECK( indexes( X , a.values() ) && ( a.size() == 6 ) &&
	( X.find( gone ) == X.NONE ) );
 a.erase_bulk( std::vector< std::size_t >{} );
 a.erase_bulk( std::vector< std::size_t >{ a.size() - 1 } );
 CHECK( indexes( X , a.values() ) && ( a.size() == 5 ) );
 CHECK_THROWS( a.erase_bulk( std::vector< std::size_t >{ 2 , 1 } ) ,
	       contract_violation );
 CHECK_THROWS( a.erase_bulk( std::vector< std::size_t >{ 5 } ) ,
	       contract_violation );
 a.erase_bulk( std::vector< std::size_t >{ 0 , 1 , 2 , 3 , 4 } );
 CHECK( a.empty() && X.empty() );
 a.push_back( &rows[ next++ ] );
 a.clear();
 CHECK( X.empty() );

 // attached at run time, the changes in batches
 std::mt19937_64 g( 7 );
 ObservableArray< const Row * , Dynamic<> > b;
 PositionIndex< Row > Y;
 b.attach( Y );
 for( int round = 0 ; ( round < 200 ) && ( next + 64 < rows.size() ) ;
      ++round ) {
  {
   auto B = batch( b );
   const int k = int( g() % 32 );
   for( int t = 0 ; t < k ; ++t )
    switch( g() % 5 ) {
     case 0:
     case 1:
      b.push_back( &rows[ next++ ] );
      break;
     case 2:
      if( ! b.empty() )
       b.pop_back();
      break;
     case 3:
      if( ! b.empty() )
       b.set( g() % b.size() , &rows[ next++ ] );
      break;
     default: {
      std::vector< std::size_t > E;
      for( std::size_t i = 0 ; i < b.size() ; ++i )
       if( g() % 4 == 0 )
	E.push_back( i );
      b.erase_bulk( E );
      }
     }
   }
  CHECK( indexes( Y , b.values() ) );
  }

 // the positions of BulkErased not sorted, with repetitions
 std::vector< const Row * > v;
 for( int i = 0 ; i < 8 ; ++i )
  v.push_back( &rows[ i ] );
 PositionIndex< Row > Z;
 Z.assign( v );
 const std::vector< std::size_t > E64{ 6 , 1 , 6 , 3 };
 Z.on(
   mod::BulkErased< std::size_t >{ std::span< const std::size_t >( E64 ) } );
 v = { &rows[ 0 ] , &rows[ 2 ] , &rows[ 4 ] , &rows[ 5 ] , &rows[ 7 ] };
 CHECK( indexes( Z , v ) );
 const std::vector< std::uint32_t > E32{ 4 , 0 };
 Z.on( mod::BulkErased< std::uint32_t >{
   std::span< const std::uint32_t >( E32 ) } );
 v = { &rows[ 2 ] , &rows[ 4 ] , &rows[ 5 ] };
 CHECK( indexes( Z , v ) );
 }

// the assembly of the triplets against std::map: random matrices with
// repetitions, by columns and by rows, with indices of 32 and 64 bits,
// signed and unsigned, a workspace kept across calls; no triplets, one,
// all on one place (summed to 0), a column of 1000 places each twice in
// the reverse order, empty rows and columns, a matrix of no rows, the
// contracts of the indices
ADS_TEST( "sparse-assembly" )
{
 std::mt19937_64 g( 11 );
 AssemblyWorkspace< int , double > W;
 auto check =
   [ & ]( std::size_t m , std::size_t n , const std::vector< long > & R ,
	  const std::vector< long > & C , const std::vector< double > & V ) {
    const std::size_t z = R.size();
    std::vector< int > beg( n + 1 ) , ind( z + 1 );
    std::vector< double > val( z + 1 );
    std::size_t k = assembleCsc( m , n , z , R.data() , C.data() , V.data() ,
				 beg.data() , ind.data() , val.data() , W );
    CHECK( compressed( byMap( C , R , V ) , n , beg , ind , val , k ) );
    std::vector< unsigned > beg2( m + 1 ) , ind2( z + 1 );
    AssemblyWorkspace< unsigned , double > W2;
    k = assembleCsr( m , n , z , R.data() , C.data() , V.data() , beg2.data() ,
		     ind2.data() , val.data() , W2 );
    CHECK( compressed( byMap( R , C , V ) , m , beg2 , ind2 , val , k ) );
    std::vector< std::int64_t > beg3( m + 1 ) , ind3( z + 1 );
    k = compressTriplets( m , n , z , R.data() , C.data() , V.data() ,
			  beg3.data() ,
			  ind3.data() , val.data() );
    CHECK( compressed( byMap( R , C , V ) , m , beg3 , ind3 , val , k ) );
    };
 for( int round = 0 ; round < 30 ; ++round ) {
  const std::size_t m = 1 + g() % 60 , n = 1 + g() % 60 , z = g() % 2000;
  std::vector< long > R( z ) , C( z );
  std::vector< double > V( z );
  for( std::size_t k = 0 ; k < z ; ++k ) {
   R[ k ] = long( g() % ( m / 2 + 1 ) );  // half the rows empty
   C[ k ] = long( g() % n );
   V[ k ] = double( long( g() % 21 ) - 10 );
   }
  check( m , n , R , C , V );
  }
 check( 5 , 7 , {} , {} , {} );
 check( 0 , 3 , {} , {} , {} );
 check( 3 , 0 , {} , {} , {} );
 check( 1 , 1 , { 0 } , { 0 } , { 2.5 } );
 check( 4 , 4 , { 3 , 3 , 3 , 3 } , { 2 , 2 , 2 , 2 } ,
	{ 1 , -1 , 2 , -2 } );  // summed to 0, kept
 {                           // one long column, reversed
  std::vector< long > R , C;
  std::vector< double > V;
  for( long i = 999 ; i >= 0 ; --i )
   for( int c = 0 ; c < 2 ; ++c ) {
    R.push_back( i );
    C.push_back( 0 );
    V.push_back( double( i + c ) );
    }
  check( 1000 , 1 , R , C , V );
  }
 std::vector< long > R( 100000 ) , C( 100000 );
 std::vector< double > V( 100000 , 1 );
 for( std::size_t k = 0 ; k < R.size() ; ++k ) {
  R[ k ] = long( g() % 3000 );
  C[ k ] = long( g() % 3000 );
  }
 check( 3000 , 3000 , R , C , V );
 int beg[ 3 ] , ind[ 2 ];
 double val[ 2 ];
 const long r[ 2 ] = { 0 , 2 } , c[ 2 ] = { 0 , 0 } , neg[ 2 ] = { 0 , -1 };
 const double v[ 2 ] = { 1 , 1 };
 CHECK_THROWS( assembleCsr( 2 , 2 , 2 , r , c , v , beg , ind , val , W ) ,
	       contract_violation );
 CHECK_THROWS( assembleCsr( 2 , 2 , 2 , c , neg , v , beg , ind , val , W ) ,
	       contract_violation );
 }

// DynamicCsr against a vector of rows: random appends of single rows and
// of batches, removals of random sets, of the first and the last row, of
// ranges and of everything, with rows of no entries; the arrays beg, ind
// and val always the compressed form; the contracts
ADS_TEST( "dynamic-csr" )
{
 using Entries = std::vector< std::pair< int , double > >;
 std::mt19937_64 g( 5 );
 DynamicCsr<> D;
 std::vector< Entries > V;
 CHECK( D.empty() && D.rows() == 0 && D.nonzeros() == 0 && D.beg()[ 0 ] == 0 );
 auto same = [ & ]( void ) {
  if( D.rows() != V.size() )
   return( false );
  std::size_t z = 0;
  for( std::size_t i = 0 ; i < V.size() ; ++i ) {
   if( std::size_t( D.beg()[ i ] ) != z )
    return( false );
   const auto x = D.indices( i );
   const auto y = D.values( i );
   if( x.size() != V[ i ].size() )
    return( false );
   for( std::size_t k = 0 ; k < x.size() ; ++k )
    if( ( x[ k ] != V[ i ][ k ].first ) || ( y[ k ] != V[ i ][ k ].second ) )
     return( false );
   z += x.size();
   }
  return( ( std::size_t( D.beg()[ V.size() ] ) == z ) &&
	   ( D.nonzeros() == z ) );
  };
 auto row = [ & ]( void ) {
  Entries e;
  const std::size_t k = g() % 4 == 0 ? 0 : g() % 30;
  for( std::size_t j = 0 ; j < k ; ++j )
   e.emplace_back( int( g() % 1000 ) , double( g() % 100 ) );
  return( e );
  };
 for( int t = 0 ; t < 3000 ; ++t ) {
  const unsigned c = unsigned( g() % 6 );
  if( c <= 1 ) {  // one row
   const Entries e = row();
   std::vector< int > x;
   std::vector< double > y;
   for( auto [ j , v ] : e ) {
    x.push_back( j );
    y.push_back( v );
    }
   CHECK( D.append( x , y ) == V.size() );
   V.push_back( e );
   }
  else if( c == 2 ) {  // a batch, offset in its arrays
   const std::size_t r = g() % 5;
   std::vector< int > beg{ 3 } , x( 3 , -1 );
   std::vector< double > y( 3 , -1 );
   for( std::size_t k = 0 ; k < r ; ++k ) {
    const Entries e = row();
    for( auto [ j , v ] : e ) {
     x.push_back( j );
     y.push_back( v );
     }
    beg.push_back( int( x.size() ) );
    V.push_back( e );
    }
   D.append( r , beg.data() , x.data() , y.data() );
   }
  else if( c == 3 && ! V.empty() ) {  // a random set
   std::vector< std::uint32_t > R;
   for( std::size_t i = 0 ; i < V.size() ; ++i )
    if( g() % 3 == 0 )
     R.push_back( std::uint32_t( i ) );
   D.remove( R );
   for( auto i = R.rbegin() ; i != R.rend() ; ++i )
    V.erase( V.begin() + *i );
   }
  else if( c == 4 && ! V.empty() ) {  // the first or the last
   const std::size_t i = g() % 2 ? 0 : V.size() - 1;
   const std::vector< std::size_t > R{ i };
   D.remove( std::span< const std::size_t >( R ) );
   V.erase( V.begin() + i );
   }
  else if( ! V.empty() ) {  // a range
   const std::size_t a = g() % V.size() , b = a + g() % ( V.size() - a + 1 );
   D.remove( a , b );
   V.erase( V.begin() + a , V.begin() + b );
   }
  CHECK( same() );
  }
 std::vector< int > all( V.size() );
 for( std::size_t i = 0 ; i < all.size() ; ++i )
  all[ i ] = int( i );
 D.remove( all );
 CHECK( D.empty() && D.nonzeros() == 0 );
 D.append( std::vector< int >{ 1 } , std::vector< double >{ 2 } );
 D.values( 0 )[ 0 ] = 3;
 CHECK( D.val()[ 0 ] == 3 );
 D.clear();
 CHECK( D.empty() && D.beg()[ 0 ] == 0 );
 CHECK_THROWS( D.append( std::vector< int >{ 1 } , std::vector< double >{} ) ,
	       contract_violation );
 D.append( std::vector< int >{} , std::vector< double >{} );
 CHECK_THROWS( D.remove( std::span< const int >( std::vector< int >{ 1 } ) ) ,
	       contract_violation );
 CHECK_THROWS( D.remove( 0 , 2 ) , contract_violation );
 CHECK_THROWS( ( void )D.indices( 1 ) , contract_violation );
 }

// DynamicCsr of other types of indices and values against a vector of
// rows: 8-bit indices without sign up to their 255 entries, signed 16-bit
// ones and 64-bit ones with integer values; appends of rows and of
// batches, removals by sets (of indices of another type) and by ranges;
// the entry beyond the index a violation of the contract
template< class I , class V >
void checkDynamicCsrTypes( std::size_t cap , std::uint64_t seed )
{
 using Entries = std::vector< std::pair< I , V > >;
 std::mt19937_64 g( seed );
 DynamicCsr< I , V > D;
 std::vector< Entries > W;
 std::size_t z = 0;
 auto same = [ & ]( void ) {
  if( ( D.rows() != W.size() ) || ( D.nonzeros() != z ) )
   return( false );
  for( std::size_t i = 0 ; i < W.size() ; ++i ) {
   const auto x = D.indices( i );
   const auto y = D.values( i );
   if( x.size() != W[ i ].size() )
    return( false );
   for( std::size_t k = 0 ; k < x.size() ; ++k )
    if( ( x[ k ] != W[ i ][ k ].first ) || ( y[ k ] != W[ i ][ k ].second ) )
     return( false );
   }
  return( std::size_t( D.beg()[ W.size() ] ) == z );
  };
 for( int t = 0 ; t < 2000 ; ++t ) {
  const unsigned c = unsigned( g() % 5 );
  const std::size_t k = g() % 6;
  if( ( c <= 1 ) && ( z + k <= cap ) ) {  // one row
   Entries e;
   std::vector< I > x;
   std::vector< V > y;
   for( std::size_t j = 0 ; j < k ; ++j ) {
    e.emplace_back( I( g() % 100 ) , V( g() % 50 ) );
    x.push_back( e.back().first );
    y.push_back( e.back().second );
    }
   CHECK( D.append( x , y ) == W.size() );
   W.push_back( e );
   z += k;
   }
  else if( ( c == 2 ) && ( z + 2 * k <= cap ) ) {  // two rows, offset
   std::vector< I > beg{ I( 1 ) , I( 1 + k ) , I( 1 + 2 * k ) } ,
     x( 1 , I( 0 ) );
   std::vector< V > y( 1 , V( 0 ) );
   for( int r = 0 ; r < 2 ; ++r ) {
    Entries e;
    for( std::size_t j = 0 ; j < k ; ++j ) {
     e.emplace_back( I( g() % 100 ) , V( g() % 50 ) );
     x.push_back( e.back().first );
     y.push_back( e.back().second );
     }
    W.push_back( e );
    }
   D.append( 2 , beg.data() , x.data() , y.data() );
   z += 2 * k;
   }
  else if( ( c == 3 ) && ! W.empty() ) {  // a random set
   std::vector< std::int16_t > R;
   for( std::size_t i = 0 ; i < W.size() ; ++i )
    if( g() % 3 == 0 )
     R.push_back( std::int16_t( i ) );
   D.remove( R );
   for( auto i = R.rbegin() ; i != R.rend() ; ++i ) {
    z -= W[ std::size_t( *i ) ].size();
    W.erase( W.begin() + *i );
    }
   }
  else if( ! W.empty() ) {  // a range
   const std::size_t a = g() % W.size() , b = a + g() % ( W.size() - a + 1 );
   D.remove( a , b );
   for( std::size_t i = a ; i < b ; ++i )
    z -= W[ i ].size();
   W.erase( W.begin() + std::ptrdiff_t( a ) ,
	    W.begin() + std::ptrdiff_t( b ) );
   }
  CHECK( same() );
  }
 D.clear();
 std::vector< I > x( cap , I( 7 ) );
 std::vector< V > y( cap , V( 1 ) );
 D.append( x , y );  // the entries filling the index
 CHECK( D.nonzeros() == cap && std::size_t( D.beg()[ 1 ] ) == cap );
 if( cap < std::size_t( std::numeric_limits< I >::max() ) )
  return;
 CHECK_THROWS(
   D.append( std::vector< I >{ I( 1 ) } , std::vector< V >{ V( 1 ) } ) ,
   std::length_error );
 const I beg[ 2 ] = { I( 0 ) , I( 1 ) };
 CHECK_THROWS( D.append( 1 , beg , x.data() , y.data() ) , std::length_error );
 D.remove( 0 , 1 );
 CHECK( D.empty() && D.nonzeros() == 0 );
 }

ADS_TEST( "dynamic-csr-types" )
{
 checkDynamicCsrTypes< std::uint8_t , float >( 255 , 1 );
 checkDynamicCsrTypes< std::int16_t , std::int64_t >( 32767 , 2 );
 checkDynamicCsrTypes< std::uint64_t , int >( 4000 , 3 );
 }

// the fingerprints: +0 and -0, the NaNs of any sign and payload, equal;
// the lengths across the blocks of 64 words; the rows that differ in one
// value, the seeds, the dense and the sparse rows; no collision among
// 10^5 random rows; sameRow() on the same cases
ADS_TEST( "row-fingerprint" )
{
 const double nan1 = std::numeric_limits< double >::quiet_NaN();
 const double nan2 = -std::bit_cast< double >( 0x7FF0000000000123ULL );
 CHECK( std::isnan( nan2 ) && canonicalWord( nan1 ) == canonicalWord( nan2 ) &&
	canonicalWord( 0.0 ) == canonicalWord( -0.0 ) &&
	canonicalWord( 1.0 ) != canonicalWord( -1.0 ) );
 CHECK( rowFingerprint( std::vector< double >{} ) ==
	rowFingerprint( std::vector< double >{} ) );
 std::mt19937_64 g( 9 );
 for( std::size_t n : { 1 , 2 , 7 , 8 , 63 , 64 , 65 , 128 , 129 , 1000 } ) {
  std::vector< double > x( n );
  for( auto & v : x )
   v = double( g() % 1000 ) / 7 - 50;
  x[ 0 ] = 0.0;
  std::vector< double > y = x;
  y[ 0 ] = -0.0;
  x[ n - 1 ] = nan1;
  y[ n - 1 ] = nan2;
  CHECK( rowFingerprint( x ) == rowFingerprint( y ) && sameRow( x , y ) );
  CHECK( rowFingerprint( x , 1 ) != rowFingerprint( x , 2 ) );
  y[ ( n - 1 ) / 2 ] += n == 1 ? 0 : 1;  // not the NaN at the end
  if( n > 1 )
   CHECK( rowFingerprint( x ) != rowFingerprint( y ) && ! sameRow( x , y ) );
  std::vector< double > s( x.begin() , x.end() - 1 );
  CHECK( rowFingerprint( s ) != rowFingerprint( x ) && ! sameRow( s , x ) );
  std::vector< int > j( n );
  for( std::size_t k = 0 ; k < n ; ++k )
   j[ k ] = int( 3 * k );
  const auto f = rowFingerprint( n , j.data() , x.data() );
  y = x;
  if( x[ 0 ] == 0 )  // not the NaN of n = 1
   y[ 0 ] = -0.0;
  CHECK( f == rowFingerprint( n , j.data() , y.data() ) &&
	 sameRow( n , j.data() , x.data() , n , j.data() , y.data() ) );
  const std::vector< int > j0 = j;
  j[ n - 1 ] += 1;
  CHECK( f != rowFingerprint( n , j.data() , x.data() ) &&
	 ! sameRow( n , j0.data() , x.data() , n , j.data() , x.data() ) );
  CHECK( f != rowFingerprint( x ) );  // dense and sparse apart
  }
 std::unordered_set< std::uint64_t > F;
 for( int r = 0 ; r < 100000 ; ++r ) {
  std::vector< double > x( 1 + g() % 20 );
  for( auto & v : x )
   v = double( g() % 3 );  // many rows alike
  x[ 0 ] = double( r );
  F.insert( rowFingerprint( x ) );
  }
 CHECK( F.size() == 100000 );
 const int i1[ 2 ] = { 1 , 2 } , i2[ 2 ] = { 1 , 3 };
 const double v1[ 2 ] = { 1 , -0.0 } , v2[ 2 ] = { 1 , 0.0 };
 CHECK( sameRow( 2 , i1 , v1 , 2 , i1 , v2 ) && ! sameRow( 2 , i1 , v1 , 2 ,
							   i2 , v1 ) &&
	! sameRow( 2 , i1 , v1 , 1 , i1 , v1 ) &&
	sameRow< int >( 0 , nullptr , nullptr , 0 , nullptr , nullptr ) );
 CHECK_THROWS( ( void )rowFingerprint< int >( 1 , nullptr , v1 ) ,
	       contract_violation );
 }

// the quantized fingerprints: the values of quantize() on the relative
// grid, with its ties and its carry into the exponent, on the absolute one
// below 1, at the switch between the two, on the signed zeros, the NaNs,
// the infinities and the largest finite values; the rows, dense and sparse,
// that differ by less than half a step, and not by more; a pinned value;
// the contracts on keep and minExp
ADS_TEST( "row-fingerprint-quantized" )
{
 const auto bits = []( double x ) {
  return( std::bit_cast< std::uint64_t >( x ) );
  };
 const double e27 = std::ldexp( 1.0 , -27 ) , e28 = std::ldexp( 1.0 , -28 );
 // the relative grid, of step 2^-27 in [ 1 , 2 ), the ties away from 0
 CHECK( quantize( 1.0 ) == 1.0 && quantize( 1 + 1e-9 ) == 1.0 &&
	quantize( 1 - std::ldexp( 1.0 , -53 ) ) == 1.0 &&
	quantize( 1 + e28 ) == 1 + e27 &&
	quantize( -( 1 + e28 ) ) == -( 1 + e27 ) &&
	quantize( 1 + e28 - std::ldexp( 1.0 , -52 ) ) == 1.0 &&
	quantize( 1 + 3 * e28 ) == 1 + 2 * e27 && quantize( 3.0 ) == 3.0 &&
	quantize( 2 - std::ldexp( 1.0 , -29 ) ) == 2.0 &&  // the carry
	quantize( 1e6 * ( 1 + 1e-10 ) ) == 1e6 );
 // the absolute grid of step 2^-27 below 1, +0 below 2^-28
 CHECK( quantize( e28 ) == e27 && quantize( 3 * e28 ) == 2 * e27 &&
	quantize( -e28 ) == -e27 && quantize( e27 + 1e-12 ) == e27 &&
	bits( quantize( e28 - std::ldexp( 1.0 , -80 ) ) ) == 0 &&
	bits( quantize( -1e-17 ) ) == 0 && bits( quantize( 1e-17 ) ) == 0 &&
	bits( quantize( 0.0 ) ) == 0 && bits( quantize( -0.0 ) ) == 0 &&
	bits( quantize( std::numeric_limits< double >::denorm_min() ) ) == 0 &&
	quantize( 0.1 ) == std::round( 0.1 / e27 ) * e27 );
 // the switch at 2^( minExp + keep ) = 1: 2^-27 below, 2^-27 above
 CHECK( quantize( 1 - e28 ) == 1.0 &&
	quantize( 1 - 3 * std::ldexp( 1.0 , -29 ) ) == 1 - e27 &&
	quantize( 1 - e27 ) == 1 - e27 && quantize( 0.5 + e28 ) == 0.5 + e27 &&
	quantize( 0.5 + e28 - std::ldexp( 1.0 , -50 ) ) == 0.5 );
 // another grid: 10 bits, minimum step 2^-4 below 2^6
 CHECK( quantize( 1000.2 , 10 , -4 ) == 1000.0 &&
	quantize( 1000.3 , 10 , -4 ) == 1000.5 &&
	quantize( 1000.6 , 10 , -4 ) == 1000.5 &&
	quantize( 63.97 , 10 , -4 ) == 64.0 && quantize( 0.03 , 10 ,
							 -4 ) == 0.0 &&
	quantize( 0.04 , 10 , -4 ) == 0.0625 && quantize( 5.5 , 1 ,
							  0 ) == 6.0 );
 // the NaNs and the infinities as they are; the largest finite values
 // saturate to the largest finite value of the grid
 const double inf = std::numeric_limits< double >::infinity();
 const double big = std::numeric_limits< double >::max();
 // a quiet NaN, which a return in the registers of the x87 keeps as it is
 const double nan2 = std::bit_cast< double >( 0xFFF8000000000123ULL );
 CHECK( quantize( inf ) == inf && quantize( -inf ) == -inf &&
	std::isnan( quantize( nan2 ) ) &&
	bits( quantize( nan2 ) ) == bits( nan2 ) &&
	quantize( big ) == ( 2 - e27 ) * std::ldexp( 1.0 , 1023 ) &&
	quantize( -big ) == -( 2 - e27 ) * std::ldexp( 1.0 , 1023 ) &&
	quantize( big , 51 , -27 ) ==
	  ( 2 - std::ldexp( 1.0 , -51 ) ) * std::ldexp( 1.0 , 1023 ) &&
	std::isfinite( quantize( big , 1 , -27 ) ) &&
	quantize( std::ldexp( 1.0 , 1023 ) ) == std::ldexp( 1.0 , 1023 ) );
 // against the formula by std::ldexp() and std::round(), on random bits
 // and random grids, and around the switch of each grid
 std::mt19937_64 r( 13 );
 const auto formula = []( double x , int k , int m ) {
  const double a = std::fabs( x );
  const int e = std::ilogb( a );
  const double s = a >= std::ldexp( 1.0 , m + k ) ? std::ldexp( 1.0 , e - k )
						 : std::ldexp( 1.0 , m );
  double v = std::round( a / s ) * s;
  if( std::isinf( v ) )
   v = ( 2 - std::ldexp( 1.0 , -k ) ) * std::ldexp( 1.0 , 1023 );
  return( v == 0 ? 0.0 : std::copysign( v , x ) );
  };
 bool same = true;
 for( int t = 0 ; t < 200000 ; ++t ) {
  const int k = 1 + int( r() % 51 );
  const int m = t % 2 ? -1022 + int( r() % std::uint64_t( 2046 - k ) )
		      : -40 + int( r() % 40 );
  double x = std::bit_cast< double >( r() );
  const double c = double( std::int64_t( r() % 64 ) - 32 );
  const double o = double( 2 * ( r() % ( std::uint64_t( 1 ) << k ) ) + 1 );
  if( t % 4 == 1 )  // quarters of a step around the switch
   x = std::ldexp( 1 + c * std::ldexp( 1.0 , -k - 2 ) , m + k );
  else if( t % 4 == 3 )  // a midpoint of the relative grid above it
   x = std::ldexp( 1 + o * std::ldexp( 1.0 , -k - 1 ) , m + k );
  if( ! std::isfinite( x ) )
   continue;
  same &= bits( quantize( x , k , m ) ) == bits( formula( x , k , m ) );
  }
 CHECK( same );
 // the rows: equal within half a step, dense and sparse, the zeros and the
 // NaNs as for the exact fingerprints
 const Quantization q;
 std::mt19937_64 g( 11 );
 for( std::size_t n : { 1 , 7 , 64 , 65 , 200 } ) {
  std::vector< double > x( n ) , y( n );
  for( auto & v : x )
   v = quantize( double( std::int64_t( g() % 20001 ) - 10000 ) / 97 );
  for( std::size_t i = 0 ; i < n ; ++i )  // a relative noise of 10^-12
   y[ i ] = x[ i ] * ( 1 + ( i % 2 ? 1e-12 : -1e-12 ) );
  x[ 0 ] = 1e-17;
  y[ 0 ] = -0.0;
  if( n > 1 ) {
   x[ n - 1 ] = std::numeric_limits< double >::quiet_NaN();
   y[ n - 1 ] = nan2;
   }
  CHECK( rowFingerprint( x , q ) == rowFingerprint( y , q ) &&
	 sameRow( x , y , q ) );
  CHECK( n == 1 ||
	 ( rowFingerprint( x ) != rowFingerprint( y ) && ! sameRow( x ,
								    y ) ) );
  CHECK( rowFingerprint( x , q , 1 ) != rowFingerprint( x , q , 2 ) );
  std::vector< int > j( n );
  for( std::size_t k = 0 ; k < n ; ++k )
   j[ k ] = int( 5 * k + 1 );
  const auto f = rowFingerprint( n , j.data() , x.data() , q );
  CHECK( f == rowFingerprint( n , j.data() , y.data() , q ) &&
	 sameRow( n , j.data() , x.data() , n , j.data() , y.data() , q ) );
  CHECK( f != rowFingerprint( x , q ) );  // dense and sparse apart
  y[ n / 2 ] += 1e-6;                    // more than a step
  CHECK( rowFingerprint( x , q ) != rowFingerprint( y , q ) &&
	 ! sameRow( x , y , q ) &&
	 f != rowFingerprint( n , j.data() , y.data() , q ) &&
	 ! sameRow( n , j.data() , x.data() , n , j.data() , y.data() , q ) );
  }
 CHECK( rowFingerprint( std::vector< double >{} , q ) ==
	  rowFingerprint( std::vector< double >{} ) &&
	rowFingerprint< int >( 0 , nullptr , nullptr , q ) ==
	  rowFingerprint< int >( 0 , nullptr , nullptr ) );
 // a pinned value, the same on every run and every platform
 const std::vector< double > p{ 1.0 , -0.5 , 1e-17 , 3.25 , 1e300 ,
				-2.0 / 3.0 };
 CHECK( rowFingerprint( p , q ) == 0x5DD15662FC193C3AULL );
 // the contracts
 const double v1[ 1 ] = { 1 };
 const int i1[ 1 ] = { 0 };
 CHECK_THROWS( ( void )quantize( 1.0 , 0 , -27 ) , contract_violation );
 CHECK_THROWS( ( void )quantize( 1.0 , 52 , -27 ) , contract_violation );
 CHECK_THROWS( ( void )quantize( 1.0 , 27 , -1023 ) , contract_violation );
 CHECK_THROWS( ( void )quantize( 1.0 , 27 , 997 ) , contract_violation );
 CHECK( quantize( 1.0 , 27 , 996 ) == 0.0 && quantize( 1.0 , 51 ,
						       -1022 ) == 1.0 );
 CHECK_THROWS( ( void )rowFingerprint( std::span< const double >( v1 ) ,
				       Quantization{ 0 , -27 } ) ,
	       contract_violation );
 CHECK_THROWS( ( void )rowFingerprint( 1 , i1 , v1 ,
				       Quantization{ 52 , -27 } ) ,
	       contract_violation );
 CHECK_THROWS( ( void )sameRow( std::span< const double >( v1 ) ,
				std::span< const double >( v1 ) ,
				Quantization{ 52 , -27 } ) ,
	       contract_violation );
 }

/*--------------------------------------------------------------------------*/
/*-------------------------------- MAIN ------------------------------------*/
/*--------------------------------------------------------------------------*/

int main( int argc , char ** argv )
{
 return( ADS::test::main( argc , argv ) );
 }

/*--------------------------------------------------------------------------*/
/*---------------------- End File engineered_sparse.cpp --------------------*/
/*--------------------------------------------------------------------------*/
