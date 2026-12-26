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
long configVectorCore( int n );
long configVectorFull( int n );
struct ConfigTypes
{
 std::string table , pointer , random , vector , inner , pool;
 int pointerBoost , randomBoost , vectorBoost , flatBoost , highway ,
   contracts;
 std::size_t observed , subject , engine;
 };
void configTypesCore( ConfigTypes & t );
void configTypesFull( ConfigTypes & t );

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
 ConfigTypes C , F;
 configTypesCore( C );
 configTypesFull( F );

 // the table of the core, filled by the full unit if it is its class,
 // which it is exactly when the two agree on the places of Boost
 void * t = configTableMakeCore();
 const bool filled = configTableFillFull( t , C.table );
 const bool table = ( filled == ( C.table == F.table ) ) &&
		    ( filled == ( C.flatBoost == F.flatBoost ) ) &&
		    ( ! filled || configTableCheckCore( t ) );
 configTableFreeCore( t );

 // the classes of a backend, distinct exactly when their code differs;
 // the classes that ADS holds, the same whatever the backends, the vectors
 // of Highway and the level of the contracts
 const bool distinct =
   ( ( C.pointer != F.pointer ) == ( C.pointerBoost != F.pointerBoost ) ) &&
   ( ( C.random != F.random ) == ( C.randomBoost != F.randomBoost ) ) &&
   ( ( C.vector != F.vector ) == ( C.vectorBoost != F.vectorBoost ) );
 const bool vectors =
   ( configVectorCore( 100 ) == 4950 ) && ( configVectorFull( 100 ) == 4950 );
 const bool same = vectors && ( C.inner == F.inner ) && ( C.pool == F.pool ) &&
		   ( C.observed == F.observed ) &&
		   ( C.subject == F.subject ) && ( C.engine == F.engine );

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

 const bool ok = shared && table && distinct && same && hash && files;
 std::cout << "vectors of Highway: core " << C.highway << ", full "
	   << F.highway << "; contracts: core " << C.contracts << ", full "
	   << F.contracts << "\nPointerTable on Boost: core " << C.pointerBoost
	   << ", full " << F.pointerBoost << "; Xoshiro256 on Boost: core "
	   << C.randomBoost << ", full " << F.randomBoost
	   << "; SmallVector on Boost: core " << C.vectorBoost << ", full "
	   << F.vectorBoost << "; FlatHashTable on Boost: core " << C.flatBoost
	   << ", full " << F.flatBoost << "\nFlatHashTable shared: " << filled
	   << "; sizes of the observed "
	   << "table, of its subject and of its Pending: core " << C.observed
	   << " " << C.subject << " " << C.engine << ", full " << F.observed
	   << " " << F.subject << " " << F.engine << '\n'
	   << ( ok ? "PASSED" : "FAILED" ) << " config-units (pool " << shared
	   << ", table " << table << ", distinct " << distinct << ", same "
	   << same << ", hash " << hash << ", files " << files << ")"
	   << std::endl;
 return( ok ? 0 : 1 );
 }

/*--------------------------------------------------------------------------*/
/*----------------------- End File config_units.cpp ------------------------*/
/*--------------------------------------------------------------------------*/
