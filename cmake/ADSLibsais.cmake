# --------------------------------------------------------------------------- #
#    ADSLibsais.cmake                                                         #
#                                                                             #
#    libsais for the transform of Burrows and Wheeler [see BurrowsWheeler.h]: #
#    the target ADS::Libsais, with the headers and the library of libsais     #
#    found by find_path() and find_library() (LIBSAIS_INCLUDE_DIR and         #
#    LIBSAIS_LIBRARY in the cache point to another libsais, ADS_LIBSAIS_HINTS #
#    are directories to look in first), and ADS_LIBSAIS_FOUND, true when      #
#    they are found and, where C++ is enabled, a program that calls           #
#    libsais_bwt() and libsais64_bwt() compiles and links with them.          #
#    CMakeLists.txt and ADSConfig.cmake include it.                           #
# --------------------------------------------------------------------------- #

find_path(LIBSAIS_INCLUDE_DIR libsais64.h HINTS ${ADS_LIBSAIS_HINTS})
find_library(LIBSAIS_LIBRARY NAMES libsais sais HINTS ${ADS_LIBSAIS_HINTS})
set(ADS_LIBSAIS_FOUND FALSE)
if (LIBSAIS_INCLUDE_DIR AND LIBSAIS_LIBRARY)
    set(ADS_LIBSAIS_FOUND TRUE)
    if (CMAKE_CXX_COMPILER_LOADED)
        include(CheckCXXSourceCompiles)
        include(CMakePushCheckState)
        cmake_push_check_state(RESET)
        set(CMAKE_REQUIRED_INCLUDES "${LIBSAIS_INCLUDE_DIR}")
        set(CMAKE_REQUIRED_LIBRARIES "${LIBSAIS_LIBRARY}")
        set(CMAKE_REQUIRED_QUIET ON)
        check_cxx_source_compiles("
            #include <cstdint>
            #include <libsais.h>
            #include <libsais64.h>
            int main( void ) {
             const std::uint8_t t[ 3 ] = { 'a' , 'b' , 'a' };
             std::uint8_t u[ 3 ];
             std::int32_t a[ 3 ];
             std::int64_t b[ 3 ];
             return( libsais_bwt( t , u , a , 3 , 0 , nullptr ) !=
                     libsais64_bwt( t , u , b , 3 , 0 , nullptr ) );
             }" ADS_LIBSAIS_LINKS)
        cmake_pop_check_state()
        set(ADS_LIBSAIS_FOUND ${ADS_LIBSAIS_LINKS})
    endif ()
endif ()
if (ADS_LIBSAIS_FOUND AND NOT TARGET ADS::Libsais)
    add_library(ADS::Libsais UNKNOWN IMPORTED)
    set_target_properties(ADS::Libsais PROPERTIES
            IMPORTED_LOCATION "${LIBSAIS_LIBRARY}"
            INTERFACE_INCLUDE_DIRECTORIES "${LIBSAIS_INCLUDE_DIR}")
endif ()

# --------------------------------------------------------------------------- #
