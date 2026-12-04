# --------------------------------------------------------------------------- #
#    ADSHurchalla.cmake                                                       #
#                                                                             #
#    The headers of the libraries of Hurchalla (util, modular_arithmetic and  #
#    factoring) for powMod(), isPrime() and factorize() [see                  #
#    NumberTheory.h]: the target ADS::Hurchalla, with the directories of the  #
#    headers found by find_path() (HURCHALLA_UTIL_INCLUDE_DIR,                #
#    HURCHALLA_MODULAR_INCLUDE_DIR, HURCHALLA_MONTGOMERY_INCLUDE_DIR and      #
#    HURCHALLA_FACTORING_INCLUDE_DIR in the cache point to others, the        #
#    prefix of an install of the three or their source trees, under           #
#    HURCHALLA_ROOT or ADS_HURCHALLA_HINTS, are looked in first), and         #
#    ADS_HURCHALLA_FOUND, true when they are found and, where C++ is          #
#    enabled, a program that calls the three functions of Hurchalla compiles  #
#    with them; ADS_HURCHALLA_PC_CFLAGS, the flags of ads.pc. CMakeLists.txt  #
#    and ADSConfig.cmake include it.                                          #
# --------------------------------------------------------------------------- #

# the prefix of an install, or the root of the source trees side by side
set(_ads_hurchalla_hints ${ADS_HURCHALLA_HINTS} ${HURCHALLA_ROOT}
    $ENV{HURCHALLA_ROOT})
set(_ads_hurchalla_suffixes include util/include factoring/include
    modular_arithmetic/modular_arithmetic/include
    modular_arithmetic/montgomery_arithmetic/include)
find_path(HURCHALLA_UTIL_INCLUDE_DIR hurchalla/util/compiler_macros.h
          HINTS ${_ads_hurchalla_hints}
          PATH_SUFFIXES ${_ads_hurchalla_suffixes})
find_path(HURCHALLA_MODULAR_INCLUDE_DIR
          hurchalla/modular_arithmetic/modular_pow.h
          HINTS ${_ads_hurchalla_hints}
          PATH_SUFFIXES ${_ads_hurchalla_suffixes})
find_path(HURCHALLA_MONTGOMERY_INCLUDE_DIR
          hurchalla/montgomery_arithmetic/MontgomeryForm.h
          HINTS ${_ads_hurchalla_hints}
          PATH_SUFFIXES ${_ads_hurchalla_suffixes})
find_path(HURCHALLA_FACTORING_INCLUDE_DIR hurchalla/factoring/factorize.h
          HINTS ${_ads_hurchalla_hints}
          PATH_SUFFIXES ${_ads_hurchalla_suffixes})
set(ADS_HURCHALLA_FOUND FALSE)
if (HURCHALLA_UTIL_INCLUDE_DIR AND HURCHALLA_MODULAR_INCLUDE_DIR AND
        HURCHALLA_MONTGOMERY_INCLUDE_DIR AND HURCHALLA_FACTORING_INCLUDE_DIR)
    set(ADS_HURCHALLA_INCLUDE_DIRS ${HURCHALLA_UTIL_INCLUDE_DIR}
        ${HURCHALLA_MODULAR_INCLUDE_DIR} ${HURCHALLA_MONTGOMERY_INCLUDE_DIR}
        ${HURCHALLA_FACTORING_INCLUDE_DIR})
    list(REMOVE_DUPLICATES ADS_HURCHALLA_INCLUDE_DIRS)
    set(ADS_HURCHALLA_FOUND TRUE)
    if (CMAKE_CXX_COMPILER_LOADED)
        include(CheckCXXSourceCompiles)
        include(CMakePushCheckState)
        cmake_push_check_state(RESET)
        set(CMAKE_REQUIRED_INCLUDES "${ADS_HURCHALLA_INCLUDE_DIRS}")
        set(CMAKE_REQUIRED_QUIET ON)
        check_cxx_source_compiles("
            #include <cstdint>
            #include <vector>
            #include <hurchalla/factoring/factorize.h>
            #include <hurchalla/factoring/is_prime.h>
            #include <hurchalla/montgomery_arithmetic/MontgomeryForm.h>
            int main( void ) {
             const hurchalla::MontgomeryForm< std::uint64_t > M( 101 );
             std::vector< std::uint64_t > F;
             hurchalla::factorize( std::uint64_t( 6 ) , F );
             return( int( M.convertOut( M.pow( M.convertIn( 3 ) , 100 ) ) +
                          F.size() ) - 3 +
                     ( hurchalla::is_prime( std::uint64_t( 7 ) ) ? 0 : 1 ) );
             }" ADS_HURCHALLA_COMPILES)
        cmake_pop_check_state()
        set(ADS_HURCHALLA_FOUND ${ADS_HURCHALLA_COMPILES})
    endif ()
endif ()
if (ADS_HURCHALLA_FOUND)
    if (NOT TARGET ADS::Hurchalla)
        add_library(ADS::Hurchalla INTERFACE IMPORTED)
        set_target_properties(ADS::Hurchalla PROPERTIES
                INTERFACE_INCLUDE_DIRECTORIES "${ADS_HURCHALLA_INCLUDE_DIRS}")
    endif ()
    # the flags of ads.pc: the directories of the headers, but those where
    # the compiler looks by itself
    set(ADS_HURCHALLA_PC_CFLAGS "")
    foreach (_ads_dir IN LISTS ADS_HURCHALLA_INCLUDE_DIRS)
        if (NOT _ads_dir IN_LIST CMAKE_CXX_IMPLICIT_INCLUDE_DIRECTORIES)
            string(APPEND ADS_HURCHALLA_PC_CFLAGS " -I${_ads_dir}")
        endif ()
    endforeach ()
endif ()

# --------------------------------------------------------------------------- #
