# --------------------------------------------------------------------------- #
#    ADSHighway.cmake                                                         #
#                                                                             #
#    Google Highway for the vector kernels [see Simd.h] and the prefetch      #
#    [see Prefetch.h]: the target ADS::Highway, with the headers and the      #
#    libraries hwy and hwy_contrib found by find_path() and find_library()    #
#    (HWY_INCLUDE_DIR, HWY_LIBRARY and HWY_CONTRIB_LIBRARY in the cache       #
#    point to another Highway, ADS_HWY_HINTS are directories to look in       #
#    first), and ADS_HWY_FOUND, true when they are found and, where C++ is    #
#    enabled, a program that dispatches a kernel at run time, compares and    #
#    counts lanes, and calls the sort of Highway compiles and links with      #
#    them. Where Highway has its package of CMake (hwy-config.cmake), the     #
#    targets hwy::hwy and hwy::hwy_contrib take the place of the libraries,   #
#    since they carry its macros (HWY_STATIC_DEFINE of a static Highway,      #
#    without which MSVC looks for its functions in a DLL). The headers of     #
#    Highway are system headers for the units that include them, also where   #
#    the importer sets NO_SYSTEM_FROM_IMPORTED, so that its warnings (e.g.,   #
#    -Wpedantic on __int128) stay out of them. CMakeLists.txt and             #
#    ADSConfig.cmake include it.                                              #
# --------------------------------------------------------------------------- #

find_path(HWY_INCLUDE_DIR hwy/highway.h HINTS ${ADS_HWY_HINTS})
find_library(HWY_LIBRARY hwy HINTS ${ADS_HWY_HINTS})
find_library(HWY_CONTRIB_LIBRARY hwy_contrib HINTS ${ADS_HWY_HINTS})
set(ADS_HWY_PREFIXES "")
foreach (ADS_HWY_HINT IN LISTS ADS_HWY_HINTS)
    get_filename_component(ADS_HWY_PREFIX "${ADS_HWY_HINT}" DIRECTORY)
    list(APPEND ADS_HWY_PREFIXES "${ADS_HWY_PREFIX}")
endforeach ()
find_package(hwy CONFIG QUIET HINTS ${ADS_HWY_PREFIXES})
set(ADS_HWY_LIBRARIES "${HWY_CONTRIB_LIBRARY};${HWY_LIBRARY}")
if (TARGET hwy::hwy AND TARGET hwy::hwy_contrib)
    set(ADS_HWY_LIBRARIES "hwy::hwy_contrib;hwy::hwy")
endif ()
set(ADS_HWY_FOUND FALSE)
if (HWY_INCLUDE_DIR AND HWY_LIBRARY AND HWY_CONTRIB_LIBRARY)
    set(ADS_HWY_FOUND TRUE)
    if (CMAKE_CXX_COMPILER_LOADED)
        include(CheckCXXSourceCompiles)
        include(CMakePushCheckState)
        cmake_push_check_state(RESET)
        # the program in the configuration that the package of Highway
        # holds, whose runtime library MSVC links (that of Debug, the
        # default of the check, does not link with a Highway of Release)
        set(ADS_HWY_TRY_CONFIG "${CMAKE_TRY_COMPILE_CONFIGURATION}")
        if (TARGET hwy::hwy)
            get_target_property(ADS_HWY_CONFIGS hwy::hwy
                    IMPORTED_CONFIGURATIONS)
            if (ADS_HWY_CONFIGS)
                list(GET ADS_HWY_CONFIGS 0 CMAKE_TRY_COMPILE_CONFIGURATION)
            endif ()
        endif ()
        set(CMAKE_REQUIRED_INCLUDES "${HWY_INCLUDE_DIR}")
        set(CMAKE_REQUIRED_LIBRARIES "${ADS_HWY_LIBRARIES}")
        set(CMAKE_REQUIRED_QUIET ON)
        check_cxx_source_compiles("
            #include <hwy/highway.h>
            #include <hwy/cache_control.h>
            #include <hwy/contrib/sort/vqsort.h>
            #include <cstdint>
            namespace hn = hwy::HWY_NAMESPACE;
            int main( void ) {
             const hn::CappedTag< std::uint8_t , 16 > d;
             std::uint8_t c[ 16 ] = { 3 };
             std::uint8_t b[ 8 ] = {};
             hwy::Prefetch( c );
             hn::StoreMaskBits( d , hn::Eq( hn::LoadU( d , c ) ,
                                            hn::Set( d , 3 ) ) , b );
             std::int64_t k[ 2 ] = { 2 , 1 };
             hwy::VQSort( k , 2 , hwy::SortAscending() );
             return( int( k[ 0 ] ) - 1 + ( b[ 0 ] & 0 ) +
                     int( hwy::SupportedTargets() == 0 ) );
             }" ADS_HWY_LINKS)
        cmake_pop_check_state()
        set(CMAKE_TRY_COMPILE_CONFIGURATION "${ADS_HWY_TRY_CONFIG}")
        set(ADS_HWY_FOUND ${ADS_HWY_LINKS})
    endif ()
endif ()
if (ADS_HWY_FOUND AND NOT TARGET ADS::Highway)
    add_library(ADS::Highway INTERFACE IMPORTED)
    set_target_properties(ADS::Highway PROPERTIES
            INTERFACE_INCLUDE_DIRECTORIES "${HWY_INCLUDE_DIR}"
            INTERFACE_SYSTEM_INCLUDE_DIRECTORIES "${HWY_INCLUDE_DIR}"
            INTERFACE_LINK_LIBRARIES "${ADS_HWY_LIBRARIES}")
endif ()

# --------------------------------------------------------------------------- #
