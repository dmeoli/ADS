/*--------------------------------------------------------------------------*/
/*------------------------- File config_units.cpp --------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * The test of the configurations of the backends [see `Namespace.h`],
 * beyond the book: one program linked from this file and from two units of
 * `config_unit.cpp`, one on `ADS::core` and one on `ADS::ADS`. The table of
 * each unit must hold what it put in it, which it would not if the linker
 * kept the inline code of one unit for both; the hashes of `FastHash` must
 * be the same in both, and a file written by `store()` in one must be read
 * by `restoreMapped()` in the other; and the names of the types must differ
 * exactly when the configurations do, and carry the name of the
 * configuration.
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

#include <cstdint>
#include <filesystem>
#include <iostream>
#include <string>

/*--------------------------------------------------------------------------*/
/*------------------------------ FUNCTIONS ---------------------------------*/
/*--------------------------------------------------------------------------*/

bool configWorkCore( void );
bool configWorkFull( void );
std::uint64_t configHashCore( void );
std::uint64_t configHashFull( void );
void configStoreCore( const std::string & p );
void configStoreFull( const std::string & p );
bool configReadCore( const std::string & p );
bool configReadFull( const std::string & p );
std::string configNameCore( std::string & type );
std::string configNameFull( std::string & type );

/*--------------------------------------------------------------------------*/
/*-------------------------------- MAIN ------------------------------------*/
/*--------------------------------------------------------------------------*/

int main( void )
{
 std::string typeC , typeF;
 const std::string c = configNameCore( typeC ) , f = configNameFull( typeF );
 std::cout << "core: " << c << "\nfull: " << f << std::endl;
 const bool work = configWorkCore() && configWorkFull();
 const bool hash = configHashCore() == configHashFull();
 const auto dir = std::filesystem::temp_directory_path();
 const std::string pc = ( dir / "ads-config-core.ads" ).string() ,
		   pf = ( dir / "ads-config-full.ads" ).string();
 configStoreCore( pc );
 configStoreFull( pf );
 const bool files = configReadFull( pc ) && configReadCore( pf );
 std::filesystem::remove( pc );
 std::filesystem::remove( pf );
 const bool names = ( ( c != f ) == ( typeC != typeF ) ) &&
		    ( typeC.find( c ) != std::string::npos ) &&
		    ( typeF.find( f ) != std::string::npos );
 const bool ok = work && hash && files && names;
 std::cout << ( ok ? "PASSED" : "FAILED" ) << " config-units (work " << work
	   << ", hash " << hash << ", files " << files << ", names " << names
	   << ")" << std::endl;
 return( ok ? 0 : 1 );
 }

/*--------------------------------------------------------------------------*/
/*----------------------- End File config_units.cpp ------------------------*/
/*--------------------------------------------------------------------------*/
