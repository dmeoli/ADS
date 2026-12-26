/*--------------------------------------------------------------------------*/
/*------------------------- File dispatch_unit.cpp -------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * A translation unit of the test of the dispatch of the vector kernels
 * mixed in a program [see dispatch_units.cpp], compiled twice into the same
 * program: `ADS_DISPATCH_UNIT` is the letter of the unit, `A` with the
 * kernels chosen when the program runs (`ADS_SIMD_DISPATCH` 1) and `B` with
 * those of the flags of the compiler (0), which names its functions. They
 * give the hash of `FastHash` of a long string, and fill or read a
 * `FlatHashTable< std::string , int >` of long keys, hashed by the same
 * kernels.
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

// the dispatch of the unit, whatever the flags of the target
#undef ADS_SIMD_DISPATCH
#define ADS_SIMD_DISPATCH ADS_DISPATCH_VALUE

#include "ADS/dictionary/FastHash.h"
#include "ADS/dictionary/FlatHashTable.h"

#include <cstdint>
#include <string>
#include <string_view>

/*--------------------------------------------------------------------------*/
/*------------------------------ FUNCTIONS ---------------------------------*/
/*--------------------------------------------------------------------------*/

#define ADS_DISPATCH_CAT2( a, b ) a##b
#define ADS_DISPATCH_CAT( a, b ) ADS_DISPATCH_CAT2( a, b )
#define ADS_DISPATCH_FN( f ) ADS_DISPATCH_CAT( f, ADS_DISPATCH_UNIT )

/// the table of the test
using Table = ADS::FlatHashTable< std::string , int >;

/// the key \f$ k \f$ of the test, of 300 bytes
static std::string key( int k )
{
 std::string s( 300 , 'a' );
 for( std::size_t i = 0 ; i < s.size() ; ++i )
  s[ i ] = char( 'a' + ( i * 7 + std::size_t( k ) ) % 26 );
 return( s + std::to_string( k ) );
 }

/// the hash of FastHash of a string of 1000 bytes, by the kernels of the
/// unit
std::uint64_t ADS_DISPATCH_FN( dispatchHash )( void )
{
 std::string s( 1000 , 'a' );
 for( std::size_t i = 0 ; i < s.size() ; ++i )
  s[ i ] = char( 'a' + ( i * 7 ) % 26 );
 return( ADS::FastHash< std::string_view >()( s ) );
 }

/// the keys \f$ 0 , \ldots , 999 \f$ of the test with their values, put
/// in a table of the other unit
void ADS_DISPATCH_FN( dispatchFill )( Table & t )
{
 for( int k = 0 ; k < 1000 ; ++k )
  t.insert( key( k ) , k );
 }

/// whether a table of the other unit holds the keys of dispatchFill() and
/// no other, by the code of this unit
bool ADS_DISPATCH_FN( dispatchRead )( const Table & t )
{
 bool ok = ( t.size() == 1000 ) && ! t.find( key( 1000 ) );
 for( int k = 0 ; ok && ( k < 1000 ) ; ++k ) {
  const int * v = t.find( key( k ) );
  ok = v && ( *v == k );
  }
 return( ok );
 }

/*--------------------------------------------------------------------------*/
/*----------------------- End File dispatch_unit.cpp -----------------------*/
/*--------------------------------------------------------------------------*/
