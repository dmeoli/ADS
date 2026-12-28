# --------------------------------------------------------------------------- #
#    packaging/test/CMakeLists.txt                                            #
#                                                                             #
#    A project that uses an installed ADS through find_package(ADS), and,     #
#    when pkg-config is there, also through ads.pc, and through the C++20     #
#    module ads when the package has it: the recipes of packaging/ build it   #
#    against the package they made and run it. It also builds a program on    #
#    ADS::core alone (and on ads-core.pc), and checks that it carries no      #
#    backend but Highway [see core.cpp].                                      #
#                                                                             #
#      cmake -S packaging/test -B build-use -DCMAKE_PREFIX_PATH=<prefix>      #
#      cmake --build build-use && ctest --test-dir build-use                  #
# --------------------------------------------------------------------------- #

cmake_minimum_required(VERSION 3.21)
project(ADSUse LANGUAGES CXX)

# the component core alone first, which looks for no backend, then the
# whole package
find_package(ADS 0.1 REQUIRED COMPONENTS core)
find_package(ADS 0.1 REQUIRED)
add_executable(use-cmake main.cpp)
target_link_libraries(use-cmake PRIVATE ADS::ADS)

enable_testing()
add_test(NAME use-cmake COMMAND use-cmake)

# ADS::core: the threads, libatomic, Highway (where ADS::ADS has it) and
# ADS::runtime (where the build shares the state of the threads), and none
# of the macros and of the libraries of the other backends, also
# in the program that links it (by ldd, or by otool on macOS, where there
# is one)
add_executable(use-core core.cpp)
target_link_libraries(use-core PRIVATE ADS::core)
add_test(NAME use-core COMMAND use-core)
get_target_property(_ads_libs ADS::core INTERFACE_LINK_LIBRARIES)
foreach (l IN LISTS _ads_libs)
    if (NOT l MATCHES "^(Threads::Threads|atomic|ADS::Highway|ADS::runtime)$")
        message(FATAL_ERROR "ADS::core links ${l}")
    endif ()
endforeach ()
get_target_property(_ads_defs ADS::core INTERFACE_COMPILE_DEFINITIONS)
list(REMOVE_ITEM _ads_defs ADS_WITH_HIGHWAY)
if (_ads_defs MATCHES "ADS_WITH_")
    message(FATAL_ERROR "ADS::core defines ${_ads_defs}")
endif ()
find_program(ADS_LDD NAMES ldd otool)
if (ADS_LDD)
    add_test(NAME use-core.libraries
             COMMAND ${CMAKE_COMMAND} -DLDD=${ADS_LDD}
                     -DPROGRAM=$<TARGET_FILE:use-core>
                     -P ${CMAKE_CURRENT_SOURCE_DIR}/core_libraries.cmake)
endif ()

# a header that needs Boost, through ADS::core: its build must stop with
# the error that names ADS::ADS [see core_boost.cpp]
add_executable(use-core-boost EXCLUDE_FROM_ALL core_boost.cpp)
target_link_libraries(use-core-boost PRIVATE ADS::core)
add_test(NAME use-core-boost
         COMMAND ${CMAKE_COMMAND} --build ${CMAKE_BINARY_DIR}
                 --target use-core-boost --config $<CONFIG>)
set_tests_properties(use-core-boost PROPERTIES
        PASS_REGULAR_EXPRESSION "link ADS::ADS, not ADS::core")

# the module ads, when the package has it [see module.cpp]
if (TARGET ADS::ADS_module)
    cmake_minimum_required(VERSION 3.28)
    add_executable(use-module module.cpp)
    target_link_libraries(use-module PRIVATE ADS::ADS_module)
    add_test(NAME use-module COMMAND use-module)
endif ()

find_package(PkgConfig QUIET)
if (PKG_CONFIG_FOUND)
    pkg_check_modules(ADSPC REQUIRED IMPORTED_TARGET ads)
    add_executable(use-pkgconfig main.cpp)
    target_link_libraries(use-pkgconfig PRIVATE PkgConfig::ADSPC)
    target_compile_features(use-pkgconfig PRIVATE cxx_std_20)
    add_test(NAME use-pkgconfig COMMAND use-pkgconfig)
    pkg_check_modules(ADSCOREPC REQUIRED IMPORTED_TARGET ads-core)
    add_executable(use-core-pkgconfig core.cpp)
    target_link_libraries(use-core-pkgconfig PRIVATE PkgConfig::ADSCOREPC)
    target_compile_features(use-core-pkgconfig PRIVATE cxx_std_20)
    add_test(NAME use-core-pkgconfig COMMAND use-core-pkgconfig)
endif ()

# --------------------------------------------------------------------------- #
