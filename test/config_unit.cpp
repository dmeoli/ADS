/*--------------------------------------------------------------------------*/
/*-------------------------- File config_unit.cpp --------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * A translation unit of the test of the configurations of the backends
 * [see config_units.cpp], compiled twice into the same program, once on
 * `ADS::core` and once on `ADS::ADS`: `ADS_CONFIG_UNIT` is the name of the
 * unit (`Core` or `Full`), which ends the names of its functions. They fill
 * a `FlatHashTable< int , int >` and check it, give the hashes of
 * `FastHash` of an integer and of a long string, write a `BitVector` to a
 * file by `store()` and read one by `restoreMapped()`, and tell the name of
 * the configuration of the unit and that of the type of its table, as the
 * compiler gives them.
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
#include "ADS/external/Persistence.h"
#include "ADS/succinct/BitVector.h"

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <typeinfo>

/*--------------------------------------------------------------------------*/
/*------------------------------ FUNCTIONS ---------------------------------*/
/*--------------------------------------------------------------------------*/

#define ADS_CONFIG_STR2( x ) #x
#define ADS_CONFIG_STR( x ) ADS_CONFIG_STR2( x )
#define ADS_CONFIG_CAT2( a, b ) a##b
#define ADS_CONFIG_CAT( a, b ) ADS_CONFIG_CAT2( a, b )
#define ADS_CONFIG_FN( f ) ADS_CONFIG_CAT( f, ADS_CONFIG_UNIT )

/// whether the table of the unit holds what was put in it
bool ADS_CONFIG_FN( configWork )( void )
{
 const int n = 20000;
 ADS::FlatHashTable< int , int > t;
 for( int k = 0 ; k < n ; ++k )
  t.insert( k * 7919 , k );
 bool ok = ( t.size() == std::size_t( n ) ) && ! t.find( 1 );
 for( int k = 0 ; ok && ( k < n ) ; ++k ) {
  const int * v = t.find( k * 7919 );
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

/// the name of the configuration of the unit, and that of the type of its
/// table
std::string ADS_CONFIG_FN( configName )( std::string & type )
{
 type = typeid( ADS::FlatHashTable< int , int > ).name();
 return( ADS_CONFIG_STR( ADS_CONFIG_NAME ) );
 }

/*--------------------------------------------------------------------------*/
/*----------------------- End File config_unit.cpp -------------------------*/
/*--------------------------------------------------------------------------*/
