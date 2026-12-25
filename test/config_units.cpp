/*--------------------------------------------------------------------------*/
/*------------------------- File config_units.cpp --------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * The test of the configurations of the backends [see `Namespace.h`],
 * beyond the book: one program linked from this file and from two units of
 * `config_unit.cpp`, one on `ADS::core` and one on `ADS::ADS`. A
 * `ThreadPool` of each unit must run the work of the other; a
 * `FlatHashTable< int , int >` made by the core must be filled by the full
 * unit and read back by the core exactly when it is the same class in both
 * (its name of `Abi.h` being the same), which it must be when the two
 * agree on Highway, as `ADS::core` and `ADS::ADS` do; a `PointerTable`
 * and a `Xoshiro256` must be distinct classes exactly when the macros that
 * choose their code differ; the hashes of `FastHash` must be the same in
 * both, and a file written by `store()` in one must be read by
 * `restoreMapped()` in the other.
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

#include "ADS/parallel/ThreadPool.h"

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <iostream>
#include <string>

/*--------------------------------------------------------------------------*/
/*------------------------------ FUNCTIONS ---------------------------------*/
/*--------------------------------------------------------------------------*/

std::uint64_t configPoolCore( ADS::ThreadPool & pool , std::size_t n );
std::uint64_t configPoolFull( ADS::ThreadPool & pool , std::size_t n );
void * configTableMakeCore( void );
void configTableFreeCore( void * t );
bool configTableFillFull( void * t , const std::string & type );
bool configTableCheckCore( void * t );
std::uint64_t configHashCore( void );
std::uint64_t configHashFull( void );
void configStoreCore( const std::string & p );
void configStoreFull( const std::string & p );
bool configReadCore( const std::string & p );
bool configReadFull( const std::string & p );
std::string configTypesCore( std::string & pointer , std::string & random ,
			     int & pointerBoost , int & randomBoost ,
			     int & highway );
std::string configTypesFull( std::string & pointer , std::string & random ,
			     int & pointerBoost , int & randomBoost ,
			     int & highway );

/*--------------------------------------------------------------------------*/
/*-------------------------------- MAIN ------------------------------------*/
/*--------------------------------------------------------------------------*/

int main( void )
{
 // the pool and its executors, the same class in both units
 const std::size_t n = 10000;
 const std::uint64_t sum = std::uint64_t( n ) * ( n - 1 ) / 2;
 ADS::ThreadPool pool( 4 );
 const bool shared = ( configPoolCore( pool , n ) == sum ) &&
		     ( configPoolFull( pool , n ) == sum );

 // the types of each unit
 std::string pC , pF , rC , rF;
 int pbC , pbF , rbC , rbF , hC , hF;
 const std::string tC = configTypesCore( pC , rC , pbC , rbC , hC );
 const std::string tF = configTypesFull( pF , rF , pbF , rbF , hF );

 // the table of the core, filled by the full unit if it is its class
 void * t = configTableMakeCore();
 const bool filled = configTableFillFull( t , tC );
 const bool table = ( filled == ( tC == tF ) ) && ( filled || ( hC != hF ) ) &&
		    ( ! filled || configTableCheckCore( t ) );
 configTableFreeCore( t );

 // the classes of a backend, distinct exactly when their code differs
 const bool distinct =
   ( ( pC != pF ) == ( pbC != pbF ) ) && ( ( rC != rF ) == ( rbC != rbF ) );

 // the values that outlive a program
 const bool hash = configHashCore() == configHashFull();
 const auto dir = std::filesystem::temp_directory_path();
 const std::string fc = ( dir / "ads-config-core.ads" ).string() ,
		   ff = ( dir / "ads-config-full.ads" ).string();
 configStoreCore( fc );
 configStoreFull( ff );
 const bool files = configReadFull( fc ) && configReadCore( ff );
 std::filesystem::remove( fc );
 std::filesystem::remove( ff );

 const bool ok = shared && table && distinct && hash && files;
 std::cout << "Highway: core " << hC << ", full " << hF
	   << "; PointerTable on Boost: core " << pbC << ", full " << pbF
	   << "; Xoshiro256 on Boost: core " << rbC << ", full " << rbF
	   << "; FlatHashTable shared: " << filled << '\n'
	   << ( ok ? "PASSED" : "FAILED" ) << " config-units (pool " << shared
	   << ", table " << table << ", distinct " << distinct << ", hash "
	   << hash << ", files " << files << ")" << std::endl;
 return( ok ? 0 : 1 );
 }

/*--------------------------------------------------------------------------*/
/*----------------------- End File config_units.cpp ------------------------*/
/*--------------------------------------------------------------------------*/
