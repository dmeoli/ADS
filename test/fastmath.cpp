/*--------------------------------------------------------------------------*/
/*--------------------------- File fastmath.cpp ----------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * Tests of the keys of the floating point numbers under the options of the
 * compiler that let it ignore the sign of a zero (`-fno-signed-zeros`, a
 * part of `-ffast-math`, with which the CMake files and the makefile build
 * this program): an addition \f$ x + 0 \f$ that maps \f$ -0 \f$ to
 * \f$ +0 \f$ is folded to \f$ x \f$ there, while the keys of `orderedBits()`
 * and of the PGM indexes, made on the bits, still give the two zeros one
 * key. The zeros are made from their bits, which no option changes.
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

#include "ADS/priority/OrderKey.h"
#include "ADS/search/PGMIndex.h"
#include "ADS/sort/RadixSort.h"
#include "ADS/sort/Sort.h"

#include <algorithm>
#include <bit>
#include <cstdint>
#include <limits>
#include <random>
#include <utility>
#include <vector>

/*--------------------------------------------------------------------------*/
/*--------------------------------- TESTS ----------------------------------*/
/*--------------------------------------------------------------------------*/

using namespace ADS;

// the two zeros, from their bits
static const double kNeg = std::bit_cast< double >( std::uint64_t( 1 ) << 63 );
static const float kNegF = std::bit_cast< float >( std::uint32_t( 1 ) << 31 );

// one key for -0 and +0 in orderedBits(), for double and float, and the
// order of the other numbers kept
ADS_TEST( "ordered-bits-zeros" )
{
 CHECK( std::bit_cast< std::uint64_t >( kNeg ) == std::uint64_t( 1 ) << 63 );
 CHECK( orderedBits( kNeg ) == orderedBits( 0.0 ) );
 CHECK( orderedBits( kNegF ) == orderedBits( 0.f ) );
 CHECK( orderedBits( -1e-300 ) < orderedBits( kNeg ) );
 CHECK( orderedBits( kNeg ) < orderedBits( 1e-300 ) );
 const double inf = std::numeric_limits< double >::infinity() ,
	      tiny = std::numeric_limits< double >::denorm_min() ,
	      big = std::numeric_limits< double >::max();
 CHECK( orderedBits( -inf ) < orderedBits( -big ) );
 CHECK( orderedBits( -tiny ) < orderedBits( kNeg ) );
 CHECK( orderedBits( kNeg ) < orderedBits( tiny ) );
 CHECK( orderedBits( big ) < orderedBits( inf ) );
 CHECK( radixKey( kNeg ) + 1 == radixKey( 0.0 ) );  // the order refined
 using P = std::pair< float , int >;
 CHECK( detail::orderKey( P( kNegF , 5 ) ) > detail::orderKey( P( 0.f ,
								  1 ) ) );
 }

// the PGM index on keys with many +0: -0 finds the first of them
ADS_TEST( "pgm-zeros" )
{
 std::vector< double > A;
 for( int i = -500 ; i < 500 ; ++i )
  A.push_back( i == 0 ? 0.0 : double( i ) / 7 );
 A.insert( A.begin() + 500 , 40 , 0.0 );
 std::sort( A.begin() , A.end() );
 const PGMIndex< double > P( A );
 const std::size_t z =
   std::size_t( std::lower_bound( A.begin() , A.end() , 0.0 ) - A.begin() );
 CHECK( P.lowerBound( kNeg ) == z );
 CHECK( P.lowerBound( 0.0 ) == z );
 }

// sort() on many zeros of both signs: sorted by `<`, by the keys made on
// the bits
ADS_TEST( "sort-zeros" )
{
 std::mt19937_64 g( 79 );
 std::vector< double > A( 20000 );
 for( auto & x : A )
  x = g() % 3 ? ( g() % 2 ? kNeg : 0.0 ) : double( int( g() % 2001 ) - 1000 );
 sort( A );
 CHECK( std::is_sorted( A.begin() , A.end() , []( double x , double y ) {
  return( orderedBits( x ) < orderedBits( y ) );
  } ) );
 }

/*--------------------------------------------------------------------------*/
/*-------------------------------- MAIN ------------------------------------*/
/*--------------------------------------------------------------------------*/

int main( int argc , char ** argv )
{
 return( ADS::test::main( argc , argv ) );
 }

/*--------------------------------------------------------------------------*/
/*-------------------------- End File fastmath.cpp -------------------------*/
/*--------------------------------------------------------------------------*/
