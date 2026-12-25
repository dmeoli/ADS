/*--------------------------------------------------------------------------*/
/*-------------------------- File config_unit.cpp --------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * A translation unit of the test of the configurations of the backends
 * [see config_units.cpp], compiled twice into the same program, once on
 * `ADS::core` and once on `ADS::ADS`: `ADS_CONFIG_UNIT` is the name of the
 * unit (`Core` or `Full`), which ends the names of its functions. They run
 * a `parallelFor()` on a `ThreadPool` of the other unit, fill and check a
 * `FlatHashTable< int , int >` of either unit when it is the same class,
 * give the hashes of `FastHash` of an integer and of a long string, write a
 * `BitVector` by `store()` and read one by `restoreMapped()`, and tell the
 * names of the types of the unit, as the compiler gives them.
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

#include "ADS/dictionary/FastHash.h"
#include "ADS/dictionary/FlatHashTable.h"
#include "ADS/dictionary/PointerTable.h"
#include "ADS/external/Persistence.h"
#include "ADS/numeric/RandomGenerators.h"
#include "ADS/parallel/ThreadPool.h"
#include "ADS/succinct/BitVector.h"

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <typeinfo>

/*--------------------------------------------------------------------------*/
/*------------------------------ FUNCTIONS ---------------------------------*/
/*--------------------------------------------------------------------------*/

#define ADS_CONFIG_CAT2( a, b ) a##b
#define ADS_CONFIG_CAT( a, b ) ADS_CONFIG_CAT2( a, b )
#define ADS_CONFIG_FN( f ) ADS_CONFIG_CAT( f, ADS_CONFIG_UNIT )

using Table = ADS::FlatHashTable< int , int >;

/// the sum of \f$ 0 , \ldots , n - 1 \f$ by a parallelFor() on `pool`
std::uint64_t ADS_CONFIG_FN( configPool )( ADS::ThreadPool & pool ,
					   std::size_t n )
{
 std::atomic< std::uint64_t > s = 0;
 ADS::parallelFor( pool , 0 , n , [ & ]( std::size_t i ) { s += i; } , 16 );
 return( s );
 }

/// a new empty table of the unit
void * ADS_CONFIG_FN( configTableMake )( void )
{
 return( new Table );
 }

/// deletes a table of configTableMake()
void ADS_CONFIG_FN( configTableFree )( void * t )
{
 delete static_cast< Table * >( t );
 }

/// fills the table \f$ t \f$, whose type is named `type`, when it is the
/// type of the unit, and tells whether it did
bool ADS_CONFIG_FN( configTableFill )( void * t , const std::string & type )
{
 if( type != typeid( Table ).name() )
  return( false );
 for( int k = 0 ; k < 20000 ; ++k )
  static_cast< Table * >( t )->insert( k * 7919 , k );
 return( true );
 }

/// whether the table \f$ t \f$ holds what configTableFill() put in it
bool ADS_CONFIG_FN( configTableCheck )( void * t )
{
 const Table & T = *static_cast< Table * >( t );
 bool ok = ( T.size() == 20000 ) && ! T.find( 1 );
 for( int k = 0 ; ok && ( k < 20000 ) ; ++k ) {
  const int * v = T.find( k * 7919 );
  ok = v && ( *v == k );
  }
 return( ok );
 }

/// the hashes of FastHash of an integer and of a string of 1000 bytes,
/// combined
std::uint64_t ADS_CONFIG_FN( configHash )( void )
{
 std::string s( 1000 , 'a' );
 for( std::size_t i = 0 ; i < s.size() ; ++i )
  s[ i ] = char( 'a' + ( i * 7 ) % 26 );
 const std::uint64_t a = ADS::FastHash< std::uint64_t >()( 123456789 );
 const std::uint64_t b = ADS::FastHash< std::string_view >()( s );
 return( a ^ ( b * 31 ) );
 }

/// writes to the file \f$ p \f$ a BitVector of 1000 bits, those of the
/// multiples of 3 set
void ADS_CONFIG_FN( configStore )( const std::string & p )
{
 ADS::BitVector b;
 for( std::size_t i = 0 ; i < 1000 ; ++i )
  b.push_back( i % 3 == 0 );
 ADS::store( b , p );
 }

/// whether the file \f$ p \f$, mapped, holds the BitVector of configStore()
bool ADS_CONFIG_FN( configRead )( const std::string & p )
{
 const auto b = ADS::restoreMapped< ADS::BitVector >( p );
 bool ok = b.size() == 1000;
 for( std::size_t i = 0 ; ok && ( i < b.size() ) ; ++i )
  ok = ( b[ i ] == ( i % 3 == 0 ) );
 return( ok );
 }

/// the names of the types of the unit: its table, its PointerTable and its
/// Xoshiro256, with the macros that choose the code of the last two, and
/// whether the unit has Highway
std::string ADS_CONFIG_FN( configTypes )( std::string & pointer ,
					  std::string & random ,
					  int & pointerBoost ,
					  int & randomBoost , int & highway )
{
#ifdef ADS_WITH_HIGHWAY
 highway = 1;
#else
 highway = 0;
#endif
 pointer = typeid( ADS::PointerTable< int > ).name();
 random = typeid( ADS::Xoshiro256 ).name();
 pointerBoost = ADS_POINTERTABLE_BOOST;
 randomBoost = ADS_RANDOM_BOOST;
 return( typeid( Table ).name() );
 }

/// whether \f$ t \f$ is null: a function of a PointerTable of the unit,
/// which a unit with another PointerTable cannot link [see
/// config_link.cpp]
bool ADS_CONFIG_FN( configPointerNull )( const ADS::PointerTable< int > * t )
{
 return( t == nullptr );
 }

/*--------------------------------------------------------------------------*/
/*----------------------- End File config_unit.cpp -------------------------*/
/*--------------------------------------------------------------------------*/
