# --------------------------------------------------------------------------- #
#    test/CMakeLists.txt                                                      #
#                                                                             #
#    One program per chapter of the book, chNN.cpp, and one ctest per test in #
#    it, read from tests.txt as <program>.<name>; <program>.registry checks   #
#    that tests.txt and the tests in the program are the same.                #
# --------------------------------------------------------------------------- #

find_package(Threads REQUIRED)

# the options of the warnings and of the objects, each set where the compiler
# takes it (the spelling of GCC and Clang, or the one of MSVC), and the stack
# of Linux, 8 MB, for the recursive solutions of the exercises on chains of
# 10^4 nodes (1 MB by default with MSVC, 2 MB with MinGW), where the linker
# sets it; the objects of more than 2^16 sections, which the format COFF
# takes only in its big variant, where the assembler has an option for it
# (Clang switches to it by itself, the assembler of GCC by -mbig-obj)
include(CheckCXXCompilerFlag)
include(CheckLinkerFlag)
set(ADS_TEST_WARNINGS "")
set(ADS_TEST_LINK "")
check_cxx_compiler_flag("-Wall -Wextra" ADS_HAS_WALL)
if (ADS_HAS_WALL)
    list(APPEND ADS_TEST_WARNINGS -Wall -Wextra)
endif ()
check_cxx_compiler_flag("/W3 /permissive- /utf-8" ADS_HAS_W3)
if (ADS_HAS_W3)
    list(APPEND ADS_TEST_WARNINGS /W3 /permissive- /utf-8)
endif ()
set(ADS_TEST_OPTIONS ${ADS_TEST_WARNINGS})
check_cxx_compiler_flag(/bigobj ADS_HAS_BIGOBJ)
if (ADS_HAS_BIGOBJ)
    list(APPEND ADS_TEST_OPTIONS /bigobj)
endif ()
check_cxx_compiler_flag(-Wa,-mbig-obj ADS_HAS_MBIGOBJ)
if (ADS_HAS_MBIGOBJ)
    list(APPEND ADS_TEST_OPTIONS -Wa,-mbig-obj)
endif ()
check_linker_flag(CXX "LINKER:/STACK:8388608" ADS_HAS_STACK)
check_linker_flag(CXX "LINKER:--stack,8388608" ADS_HAS_GNU_STACK)
if (ADS_HAS_STACK)
    list(APPEND ADS_TEST_LINK "LINKER:/STACK:8388608")
elseif (ADS_HAS_GNU_STACK)
    list(APPEND ADS_TEST_LINK "LINKER:--stack,8388608")
endif ()

# under a sanitizer [see ADS_SANITIZE_ADDRESS and ADS_SANITIZE_THREAD in
# CMakeLists.txt], which runs the tests several times slower, the cases
# there for their scale alone made smaller [see test::scaled() in
# ADSTest.h], the same steps, fewer of them
if (ADS_SANITIZE_ADDRESS OR ADS_SANITIZE_THREAD)
    add_compile_definitions(ADS_TEST_SMALL)
endif ()

# the level of the contracts of the tests [see Contract.h], 3 by default,
# all of them; below 3 the tests are built and run, but the checks of the
# contracts themselves are not [see CHECK_THROWS in ADSTest.h]
set(ADS_TEST_CONTRACTS 3 CACHE STRING
    "the level of the contracts of the tests: 0, 1, 2 or 3")
set_property(CACHE ADS_TEST_CONTRACTS PROPERTY STRINGS 0 1 2 3)
if (NOT ADS_TEST_CONTRACTS MATCHES "^[0-3]$")
    message(FATAL_ERROR "ADS_TEST_CONTRACTS is 0, 1, 2 or 3, not "
            "${ADS_TEST_CONTRACTS}")
endif ()

file(STRINGS tests.txt lines REGEX "^[a-z]")
set(programs "")
foreach (line IN LISTS lines)
    string(REGEX MATCH "^([^ ]+) +([^ ]+)" _ "${line}")
    set(program ${CMAKE_MATCH_1})
    set(name ${CMAKE_MATCH_2})
    if (NOT program IN_LIST programs)
        list(APPEND programs ${program})
        add_executable(${program} ${program}.cpp)
        target_link_libraries(${program} PRIVATE ADS::ADS Threads::Threads)
        # with abLEMON, the tests run on the solves that ADS delegates to it
        # when asked (the matchings and the assignment), and
        # engineered_lemon on the interoperation
        if (ADS_USE_LEMON)
            target_link_libraries(${program} PRIVATE ADS::LEMON)
            target_compile_definitions(${program} PRIVATE
                                       ADS_MATCHING_LEMON=1
                                       ADS_ASSIGNMENT_LEMON=1)
        endif ()
        # the tests check all the contracts, invariants included, unless
        # ADS_TEST_CONTRACTS is lower
        target_compile_definitions(${program} PRIVATE
                                   ADS_CONTRACTS=${ADS_TEST_CONTRACTS})
        # the options above
        target_compile_options(${program} PRIVATE ${ADS_TEST_OPTIONS})
        target_link_options(${program} PRIVATE ${ADS_TEST_LINK})
        add_test(NAME ${program}.registry
                 COMMAND ${CMAKE_COMMAND}
                         -DPROGRAM=$<TARGET_FILE:${program}>
                         -DNAME=${program}
                         -DLIST=${CMAKE_CURRENT_SOURCE_DIR}/tests.txt
                         -P ${CMAKE_CURRENT_SOURCE_DIR}/registry.cmake)
    endif ()
    add_test(NAME ${program}.${name} COMMAND ${program} ${name})
    # the tests of the exception contract of the concurrent structures,
    # run alone by ctest -L exceptions
    if (name MATCHES "^exceptions-")
        set_tests_properties(${program}.${name} PROPERTIES LABELS exceptions)
    endif ()
    # the model-based tests of the subject [see engineered_model.cpp], with
    # a label of their own, run longer in CI by ctest -L model
    if (program STREQUAL "engineered_model")
        set_tests_properties(${program}.${name} PROPERTIES LABELS model)
    endif ()
    # the label lemon on the interoperation with abLEMON, and differential
    # on the tests that check a warm solve against one from scratch on random
    # changes, so that a job of CI with abLEMON runs them by ctest -L
    if (program STREQUAL "engineered_lemon")
        set(labels lemon)
        if (name MATCHES "-differential$")
            list(APPEND labels differential)
        endif ()
        set_tests_properties(${program}.${name} PROPERTIES LABELS "${labels}")
    endif ()
endforeach ()

# engineered_parallel from one unit for each family of executors, whose
# tests on every executor it shares [see engineered_parallel.h], so that no
# unit compiles them on all the executors at once
foreach (family openmp fastflow tbb stdpar stdexec stdexec2 stdexec3
                taskflow kokkos)
    target_sources(engineered_parallel PRIVATE
                   engineered_parallel_${family}.cpp)
endforeach ()

# fastmath under the options that let the compiler ignore the sign of a
# zero, on which the keys of the floating point numbers must not depend
set(ADS_NO_SIGNED_ZEROS
    $<IF:$<CXX_COMPILER_ID:MSVC>,/fp:fast,-fno-signed-zeros>)
target_compile_options(fastmath PRIVATE ${ADS_NO_SIGNED_ZEROS})

# the tests of the runs that would hang, each under a watchdog that ends
# the program instead: the label hangs, for ctest -L hangs
set_tests_properties(engineered_runtime.worker-run-nested
                     engineered_runtime.pool-lock-order
                     engineered_runtime.stolen-task-frame
                     engineered_runtime.stolen-task-frame-executors
                     engineered_runtime.tbb-run-together
                     engineered_runtime.run-witness
                     engineered_runtime.stealing-frontier-rerun
                     engineered_runtime.task-group-cancel
                     engineered_runtime.task-group-nested-wait
                     engineered_runtime.task-group-isolation
                     engineered_runtime.context-scope-held
                     engineered_runtime.try-run
                     engineered_runtime.team-runs-together
                     engineered_runtime.team-run-nested
                     engineered_runtime.team-stress
                     engineered_runtime.isolated-waits
                     engineered_runtime.team-nested
                     engineered_runtime.team-widen
                     engineered_runtime.team-task-group
                     engineered_runtime.hold
                     engineered_runtime.context-executor
                     PROPERTIES LABELS hangs)

# the bounds of the manual checked by counts [see complexity.cpp]: the
# label complexity, for ctest -L complexity
get_property(_ads_tests DIRECTORY PROPERTY TESTS)
foreach (t IN LISTS _ads_tests)
    if (t MATCHES "^complexity\\.")
        set_tests_properties(${t} PROPERTIES LABELS complexity)
    endif ()
endforeach ()

# the exhaustive tests [see exhaustive.cpp], not in tests.txt: minutes on a
# runner and hours under the sanitizers, so built only with
# ADS_TEST_EXHAUSTIVE, under the label exhaustive, which the scheduled job
# of .github/workflows/exhaustive.yml runs
option(ADS_TEST_EXHAUSTIVE "the exhaustive tests, label exhaustive" OFF)
if (ADS_TEST_EXHAUSTIVE)
    add_executable(exhaustive exhaustive.cpp)
    target_link_libraries(exhaustive PRIVATE ADS::ADS Threads::Threads)
    target_compile_definitions(exhaustive PRIVATE
                               ADS_CONTRACTS=${ADS_TEST_CONTRACTS})
    target_compile_options(exhaustive PRIVATE ${ADS_TEST_OPTIONS})
    foreach (t miller-rabin-32 miller-rabin-64)
        add_test(NAME exhaustive.${t} COMMAND exhaustive ${t})
        set_tests_properties(exhaustive.${t} PROPERTIES LABELS exhaustive
                             TIMEOUT 7200)
    endforeach ()
endif ()

# the sort and the runtime over the processes of MPI, not in tests.txt:
# on 1 to 4 processes
if (ADS_USE_MPI)
    add_executable(engineered_mpi engineered_mpi.cpp)
    target_link_libraries(engineered_mpi PRIVATE ADS::ADS Threads::Threads)
    target_compile_definitions(engineered_mpi PRIVATE
                               ADS_CONTRACTS=${ADS_TEST_CONTRACTS})
    foreach (t distributed-sort distributed-sort-counts mpi-executor
               mpi-mailbox mpi-termination mpi-min mpi-bytes mpi-codec
               mpi-stop mpi-edges mpi-batch-limit)
        foreach (np 1 2 3 4)
            add_test(NAME engineered_mpi.${t}.np${np}
                     COMMAND ${MPIEXEC_EXECUTABLE} ${MPIEXEC_NUMPROC_FLAG}
                             ${np} ${MPIEXEC_PREFLAGS}
                             $<TARGET_FILE:engineered_mpi>
                             ${MPIEXEC_POSTFLAGS} ${t})
        endforeach ()
    endforeach ()
endif ()

# the executors under a limit of the address space and the files under a
# limit of their size, not in tests.txt: RLIMIT_AS bounds the stacks of the
# threads on Linux only, and the shadow memory of the sanitizers does not
# fit under it
if (CMAKE_SYSTEM_NAME STREQUAL "Linux" AND
        NOT (ADS_SANITIZE_ADDRESS OR ADS_SANITIZE_THREAD))
    add_executable(engineered_limits engineered_limits.cpp)
    target_link_libraries(engineered_limits PRIVATE ADS::ADS Threads::Threads)
    target_compile_definitions(engineered_limits PRIVATE
                               ADS_CONTRACTS=${ADS_TEST_CONTRACTS})
    add_test(NAME engineered_limits.pool-thread-failure
             COMMAND engineered_limits pool-thread-failure)
    add_test(NAME engineered_limits.record-file-failed-append
             COMMAND engineered_limits record-file-failed-append)
endif ()

# the executors on the runtimes of a program found [see ADSInterop.cmake]
# under the parallel algorithms, their own tests [see InteropExecutors.h and
# interop_parallel.cpp] and the examples of appendix C of the manual [see
# interop_examples.cpp], the last in C++23 where the compiler takes it (but
# MSVC, whose library has no std::flat_map), for std::flat_map
set(ADS_INTEROP_EXECUTORS StdPar stdexec Taskflow Kokkos)
set(ADS_INTEROP_GRAPHS Eigen METIS KaHIP GraphBLAS NetworKit)
foreach (program engineered_parallel engineered_speculative interop_parallel
                 interop_examples)
    foreach (r IN LISTS ADS_INTEROP_BUILT)
        if (r IN_LIST ADS_INTEROP_EXECUTORS)
            target_link_libraries(${program} PRIVATE ADS::${r})
        endif ()
    endforeach ()
endforeach ()

# the libraries of graphs and of matrices found [see ADSInterop.cmake] under
# their adapters [see interop_graphs.cpp] and the examples of appendix C
foreach (program interop_graphs interop_examples)
    foreach (r IN LISTS ADS_INTEROP_BUILT)
        if (r IN_LIST ADS_INTEROP_GRAPHS)
            target_link_libraries(${program} PRIVATE ADS::${r})
        endif ()
    endforeach ()
endforeach ()

# under the sanitizer of threads, the warnings of GCC on the fences that it
# does not model (-Wtsan) off in the programs that link Taskflow or Kokkos,
# whose headers have such fences, inlined into the code of ADS; ADS has
# none, and the other programs keep the warning
check_cxx_compiler_flag(-Wno-tsan ADS_HAS_WNO_TSAN)
if (ADS_SANITIZE_THREAD AND ADS_HAS_WNO_TSAN)
    foreach (program engineered_parallel engineered_speculative
                     interop_parallel interop_examples)
        foreach (r Taskflow Kokkos)
            if (r IN_LIST ADS_INTEROP_BUILT)
                target_compile_options(${program} PRIVATE -Wno-tsan)
            endif ()
        endforeach ()
    endforeach ()
endif ()

if (cxx_std_23 IN_LIST CMAKE_CXX_COMPILE_FEATURES)
    target_compile_features(interop_examples PRIVATE cxx_std_23)
endif ()

# the examples of MPI and of Boost.MPI of appendix C of the manual, not in
# tests.txt: on 1 to 4 processes [see interop_examples_mpi.cpp]
if (ADS_USE_MPI)
    add_executable(interop_examples_mpi interop_examples_mpi.cpp)
    target_link_libraries(interop_examples_mpi PRIVATE ADS::ADS
                          Threads::Threads)
    if ("BoostMPI" IN_LIST ADS_INTEROP_BUILT)
        target_link_libraries(interop_examples_mpi PRIVATE ADS::BoostMPI)
    endif ()
    target_compile_definitions(interop_examples_mpi PRIVATE
                               ADS_CONTRACTS=${ADS_TEST_CONTRACTS})
    foreach (t mpi-sort boost-mpi-sort)
        foreach (np 1 2 3 4)
            add_test(NAME interop_examples_mpi.${t}.np${np}
                     COMMAND ${MPIEXEC_EXECUTABLE} ${MPIEXEC_NUMPROC_FLAG}
                             ${np} ${MPIEXEC_PREFLAGS}
                             $<TARGET_FILE:interop_examples_mpi>
                             ${MPIEXEC_POSTFLAGS} ${t})
        endforeach ()
    endforeach ()
endif ()

# the archives of cereal under the persistence, where they are found [see
# engineered_persistence.cpp]
if ("cereal" IN_LIST ADS_INTEROP_BUILT)
    target_link_libraries(engineered_persistence PRIVATE ADS::cereal)
    if ("sdsl" IN_LIST ADS_INTEROP_BUILT)
        target_link_libraries(engineered_persistence PRIVATE ADS::sdsl)
    endif ()
endif ()

# the columns of Arrow, the bitmaps of CRoaring, the vectors of sdsl-lite and
# the archives of cereal that the latter share with ADS, where they are found,
# in their tests [see interop_columnar.cpp] and in the examples of appendix C
# of the manual; nanoarrow, where found (its static library, or else its
# shared one), reads the columns that ADS exports and writes those that it
# imports
foreach (program interop_columnar interop_examples)
    foreach (r cereal CRoaring sdsl)
        if (r IN_LIST ADS_INTEROP_BUILT)
            target_link_libraries(${program} PRIVATE ADS::${r})
        endif ()
    endforeach ()
endforeach ()
find_package(nanoarrow CONFIG QUIET)
set(ADS_USE_NANOARROW OFF)
foreach (t nanoarrow_static nanoarrow_shared nanoarrow)
    if (TARGET nanoarrow::${t})
        target_link_libraries(interop_columnar PRIVATE nanoarrow::${t})
        target_compile_definitions(interop_columnar PRIVATE
                                   ADS_WITH_NANOARROW)
        set(ADS_USE_NANOARROW ON)
        break ()
    endif ()
endforeach ()
message(STATUS "ADS: nanoarrow ${ADS_USE_NANOARROW}")

# the processes of MPI in a program of Boost.MPI, not in tests.txt: on 1 to
# 4 processes [see engineered_boost_mpi.cpp]
if ("BoostMPI" IN_LIST ADS_INTEROP_BUILT)
    add_executable(engineered_boost_mpi engineered_boost_mpi.cpp)
    target_link_libraries(engineered_boost_mpi PRIVATE ADS::BoostMPI
                          Threads::Threads)
    target_compile_definitions(engineered_boost_mpi PRIVATE
                               ADS_CONTRACTS=${ADS_TEST_CONTRACTS})
    foreach (t boost-mpi-sort boost-mpi-codec)
        foreach (np 1 2 3 4)
            add_test(NAME engineered_boost_mpi.${t}.np${np}
                     COMMAND ${MPIEXEC_EXECUTABLE} ${MPIEXEC_NUMPROC_FLAG}
                             ${np} ${MPIEXEC_PREFLAGS}
                             $<TARGET_FILE:engineered_boost_mpi>
                             ${MPIEXEC_POSTFLAGS} ${t})
        endforeach ()
    endforeach ()
endif ()

# the configurations of the layouts [see Abi.h and abi_units.cpp]: one
# program from two units of abi_unit.cpp, the first without the vector
# matching and the compare-and-swap of 16 bytes, the second with the
# defaults of the target and -mcx16 where the compiler takes it
include(CheckCXXCompilerFlag)
check_cxx_compiler_flag(-mcx16 ADS_HAS_MCX16)
add_library(abi_unit_a OBJECT abi_unit.cpp)
target_compile_definitions(abi_unit_a PRIVATE ADS_ABI_UNIT=A ADS_FLAT_SIMD=0
                           ADS_FLAT_CAS16=0)
add_library(abi_unit_b OBJECT abi_unit.cpp)
target_compile_definitions(abi_unit_b PRIVATE ADS_ABI_UNIT=B)
if (ADS_HAS_MCX16)
    target_compile_options(abi_unit_b PRIVATE -mcx16)
endif ()
add_executable(abi_units abi_units.cpp $<TARGET_OBJECTS:abi_unit_a>
                         $<TARGET_OBJECTS:abi_unit_b>)
foreach (t abi_unit_a abi_unit_b abi_units)
    target_link_libraries(${t} PRIVATE ADS::ADS Threads::Threads)
    target_compile_options(${t} PRIVATE ${ADS_TEST_WARNINGS})
endforeach ()
add_test(NAME abi-units COMMAND abi_units)

# the units of one program on ADS::core and on ADS::ADS [see Namespace.h
# and config_units.cpp], the first without the vectors of Highway at the
# level 0 of the contracts, the second at the level 3 and, with Boost, with
# the SmallVector and the FlatHashTable of Boost: the classes shared, those
# of a backend distinct, the same hashes and the same files, and no symbol
# that the linker merges of a class of a backend outside its namespace [see
# config_symbols.py]; where the PointerTable of ADS::ADS is on Boost, a unit
# on ADS::core that calls a function of it must fail to link [see
# config_link.cpp]
add_library(config_unit_core OBJECT config_unit.cpp)
target_compile_definitions(config_unit_core PRIVATE ADS_CONFIG_UNIT=Core
                           ADS_SIMD_SCALAR=1 ADS_CONTRACTS=0)
target_link_libraries(config_unit_core PRIVATE ADS::core)
add_library(config_unit_full OBJECT config_unit.cpp)
target_compile_definitions(config_unit_full PRIVATE ADS_CONFIG_UNIT=Full
                           ADS_CONTRACTS=3)
if (ADS_USE_BOOST)
    target_compile_definitions(config_unit_full PRIVATE
                               ADS_SMALLVECTOR_BOOST=1 ADS_FLATHASH_BOOST=1)
endif ()
target_link_libraries(config_unit_full PRIVATE ADS::ADS)
# the code of the inline functions kept out of line, so that the two
# objects hold the symbols that the linker merges
foreach (t config_unit_core config_unit_full)
    target_compile_options(${t} PRIVATE
                           $<$<NOT:$<CXX_COMPILER_ID:MSVC>>:-O0>)
endforeach ()
add_executable(config_units config_units.cpp
               $<TARGET_OBJECTS:config_unit_core>
               $<TARGET_OBJECTS:config_unit_full>)
target_link_libraries(config_units PRIVATE ADS::ADS)
foreach (t config_unit_core config_unit_full config_units)
    target_compile_options(${t} PRIVATE ${ADS_TEST_WARNINGS})
endforeach ()
add_test(NAME config-units COMMAND config_units)
if (Python3_FOUND AND CMAKE_NM AND NOT MSVC)
    add_test(NAME config-symbols
             COMMAND ${Python3_EXECUTABLE}
                     ${CMAKE_CURRENT_SOURCE_DIR}/config_symbols.py ${CMAKE_NM}
                     $<TARGET_OBJECTS:config_unit_core>
                     $<TARGET_OBJECTS:config_unit_full>)
endif ()

if (ADS_USE_BOOST)
    add_library(config_link_core OBJECT EXCLUDE_FROM_ALL config_link.cpp)
    target_link_libraries(config_link_core PRIVATE ADS::core)
    add_executable(config_link EXCLUDE_FROM_ALL
                   $<TARGET_OBJECTS:config_link_core>
                   $<TARGET_OBJECTS:config_unit_full>)
    target_link_libraries(config_link PRIVATE ADS::ADS)
    add_test(NAME config-link
             COMMAND ${CMAKE_COMMAND} --build ${CMAKE_BINARY_DIR}
                     --target config_link --config $<CONFIG>)
    set_tests_properties(config-link PROPERTIES
            PASS_REGULAR_EXPRESSION "configPointerNullFull"
            RESOURCE_LOCK ads_build_tree)
endif ()

# the state of the runtime across the modules of a program [see Runtime.h
# and runtime_modules.cpp]: a pool of the program used by the code of two
# shared libraries whose symbols are hidden (-fvisibility=hidden, DLLs on
# Windows). With ADS_SHARED_RUNTIME OFF each library reads its own copy of
# the state of the threads, and the test must fail, which is the reason of
# the option; with ON it must pass, and a unit with the state in the
# headers that calls a function of a library on ADS::runtime must fail to
# link [see runtime_link.cpp]. The macro of the functions of the libraries
# is written by GenerateExportHeader in a directory of its own, where no
# program shadows a header of the standard library, and on Windows the DLLs
# are copied beside the program.
include(GenerateExportHeader)
set(ADS_RUNTIME_LIB_INC ${CMAKE_CURRENT_BINARY_DIR}/runtime_lib)
foreach (x IN ITEMS A B)
    string(TOLOWER ${x} l)
    add_library(runtime_lib_${l} SHARED runtime_lib.cpp)
    target_compile_definitions(runtime_lib_${l} PRIVATE RUNTIME_LIB_NAME=${x})
    set_target_properties(runtime_lib_${l} PROPERTIES
            DEFINE_SYMBOL RUNTIME_LIB_EXPORTS
            CXX_VISIBILITY_PRESET hidden
            VISIBILITY_INLINES_HIDDEN ON)
    target_include_directories(runtime_lib_${l} PUBLIC
            ${CMAKE_CURRENT_SOURCE_DIR} ${ADS_RUNTIME_LIB_INC})
    target_link_libraries(runtime_lib_${l} PUBLIC ADS::ADS)
    target_compile_options(runtime_lib_${l} PRIVATE ${ADS_TEST_WARNINGS})
endforeach ()
generate_export_header(runtime_lib_a
        BASE_NAME RUNTIME_LIB
        EXPORT_MACRO_NAME RUNTIME_LIB_API
        EXPORT_FILE_NAME ${ADS_RUNTIME_LIB_INC}/RuntimeLibExport.h)
add_executable(runtime_modules runtime_modules.cpp)
target_link_libraries(runtime_modules PRIVATE runtime_lib_a runtime_lib_b)
target_compile_options(runtime_modules PRIVATE ${ADS_TEST_WARNINGS})
if (WIN32)
    add_custom_command(TARGET runtime_modules POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                    $<TARGET_RUNTIME_DLLS:runtime_modules>
                    $<TARGET_FILE_DIR:runtime_modules>
            COMMAND_EXPAND_LISTS)
endif ()
add_test(NAME runtime-modules COMMAND runtime_modules)
set_tests_properties(runtime-modules PROPERTIES TIMEOUT 120)
if (NOT ADS_SHARED_RUNTIME)
    set_tests_properties(runtime-modules PROPERTIES WILL_FAIL TRUE)
else ()
    # the headers alone, without the macro and the library of the targets
    add_executable(runtime_link EXCLUDE_FROM_ALL runtime_link.cpp)
    target_include_directories(runtime_link PRIVATE
            ${ADS_SOURCE_DIR}/include ${ADS_BINARY_DIR}/include
            ${CMAKE_CURRENT_SOURCE_DIR} ${ADS_RUNTIME_LIB_INC})
    target_compile_features(runtime_link PRIVATE cxx_std_20)
    add_dependencies(runtime_link runtime_lib_a)
    target_link_libraries(runtime_link PRIVATE
                          $<TARGET_LINKER_FILE:runtime_lib_a> Threads::Threads)
    add_test(NAME runtime-link
             COMMAND ${CMAKE_COMMAND} --build ${CMAKE_BINARY_DIR}
                     --target runtime_link --config $<CONFIG>)
    set_tests_properties(runtime-link PROPERTIES
            PASS_REGULAR_EXPRESSION "runtimeLibANest"
            RESOURCE_LOCK ads_build_tree)
endif ()

# the dispatch of the vector kernels mixed in a program [see Simd.h and
# dispatch_units.cpp]: one program from two units of dispatch_unit.cpp, A
# with the kernels chosen when the program runs and B with those of the
# flags of the compiler, which share a FastHash and a FlatHashTable
if (ADS_USE_HIGHWAY)
    add_library(dispatch_unit_a OBJECT dispatch_unit.cpp)
    target_compile_definitions(dispatch_unit_a PRIVATE ADS_DISPATCH_UNIT=A
                               ADS_DISPATCH_VALUE=1)
    add_library(dispatch_unit_b OBJECT dispatch_unit.cpp)
    target_compile_definitions(dispatch_unit_b PRIVATE ADS_DISPATCH_UNIT=B
                               ADS_DISPATCH_VALUE=0)
    add_executable(dispatch_units dispatch_units.cpp
                   $<TARGET_OBJECTS:dispatch_unit_a>
                   $<TARGET_OBJECTS:dispatch_unit_b>)
    foreach (t dispatch_unit_a dispatch_unit_b dispatch_units)
        target_link_libraries(${t} PRIVATE ADS::ADS)
        target_compile_options(${t} PRIVATE ${ADS_TEST_WARNINGS})
    endforeach ()
    add_test(NAME simd-dispatch-units COMMAND dispatch_units)
endif ()

# the levels of the contracts mixed in a program [see contract_units.cpp]:
# one program from two units of contract_unit.cpp, B at the level 0 linked
# before A at the level 3, whose witness of the runs waits 2 s
add_library(contract_unit_a OBJECT contract_unit.cpp)
target_compile_definitions(contract_unit_a PRIVATE ADS_CONTRACT_UNIT=A
                           ADS_CONTRACTS=3 ADS_RUN_WITNESS_MS=2000)
add_library(contract_unit_b OBJECT contract_unit.cpp)
target_compile_definitions(contract_unit_b PRIVATE ADS_CONTRACT_UNIT=B
                           ADS_CONTRACTS=0)
add_executable(contract_units contract_units.cpp
               $<TARGET_OBJECTS:contract_unit_b>
               $<TARGET_OBJECTS:contract_unit_a>)
foreach (t contract_unit_a contract_unit_b contract_units)
    target_link_libraries(${t} PRIVATE ADS::ADS Threads::Threads)
    target_compile_options(${t} PRIVATE ${ADS_TEST_WARNINGS})
endforeach ()
add_test(NAME contract-units COMMAND contract_units)
set_tests_properties(contract-units PROPERTIES LABELS hangs TIMEOUT 600)

# the order of the includes of FastFlowExecutor.h, a test of the compiler
# [see fastflow_order.cpp]: the build of a program that includes a header of
# FastFlow first must fail with the error of the header; this and the tests
# below build in the build tree, one at a time, since two builds at once
# collide on the files of the build system (MSBuild)
add_executable(fastflow_order EXCLUDE_FROM_ALL fastflow_order.cpp)
target_link_libraries(fastflow_order PRIVATE ADS::ADS)
add_test(NAME fastflow-order
         COMMAND ${CMAKE_COMMAND} --build ${CMAKE_BINARY_DIR}
                 --target fastflow_order --config $<CONFIG>)
set_tests_properties(fastflow-order PROPERTIES
        PASS_REGULAR_EXPRESSION "included after a header of FastFlow"
        RESOURCE_LOCK ads_build_tree)

# the headers of Highway as system headers, a test of the compiler [see
# highway_pedantic.cpp]: a program that includes the headers of ADS that
# include them, built with -Wpedantic -Werror, must compile
check_cxx_compiler_flag("-Wpedantic -Werror" ADS_HAS_WPEDANTIC)
if (ADS_USE_HIGHWAY AND ADS_HAS_WPEDANTIC)
    add_executable(highway_pedantic EXCLUDE_FROM_ALL highway_pedantic.cpp)
    target_link_libraries(highway_pedantic PRIVATE ADS::ADS)
    target_compile_options(highway_pedantic PRIVATE -Wpedantic -Werror)
    add_test(NAME highway-pedantic
             COMMAND ${CMAKE_COMMAND} --build ${CMAKE_BINARY_DIR}
                     --target highway_pedantic --config $<CONFIG>)
    set_tests_properties(highway-pedantic PROPERTIES
            RESOURCE_LOCK ads_build_tree)
endif ()

# ADS::core, the headers with the threads alone [see
# packaging/test/core.cpp]: a program on its executors and containers that
# links no library of a backend, and a header that needs Boost, whose build
# must stop with the error that names ADS::ADS
set(ADS_CORE_TEST ${PROJECT_SOURCE_DIR}/packaging/test)
add_executable(core_target ${ADS_CORE_TEST}/core.cpp)
target_link_libraries(core_target PRIVATE ADS::core)
target_compile_options(core_target PRIVATE ${ADS_TEST_WARNINGS})
add_test(NAME core-target COMMAND core_target)
find_program(ADS_LDD NAMES ldd otool)
if (ADS_LDD)
    add_test(NAME core-target.libraries
             COMMAND ${CMAKE_COMMAND} -DLDD=${ADS_LDD}
                     -DPROGRAM=$<TARGET_FILE:core_target>
                     -P ${ADS_CORE_TEST}/core_libraries.cmake)
endif ()
add_executable(core_boost EXCLUDE_FROM_ALL ${ADS_CORE_TEST}/core_boost.cpp)
target_link_libraries(core_boost PRIVATE ADS::core)
add_test(NAME core-boost
         COMMAND ${CMAKE_COMMAND} --build ${CMAKE_BINARY_DIR}
                 --target core_boost --config $<CONFIG>)
set_tests_properties(core-boost PROPERTIES
        PASS_REGULAR_EXPRESSION "link ADS::ADS, not ADS::core"
        RESOURCE_LOCK ads_build_tree)

# the wrong attachments of an observer, a test of the compiler [see
# modification_attach.cpp]: each case must fail with the error of the
# subject
set(attach_errors
    "has an on\\(\\) for none of the events"
    "must be noexcept"
    "requires an event that the structure"
    "precedes one it depends on")
foreach (c 1 2 3 4)
    math(EXPR i "${c} - 1")
    list(GET attach_errors ${i} err)
    add_executable(modification_attach_${c} EXCLUDE_FROM_ALL
                   modification_attach.cpp)
    target_link_libraries(modification_attach_${c} PRIVATE ADS::ADS)
    target_compile_definitions(modification_attach_${c} PRIVATE
                               ADS_ATTACH_CASE=${c})
    add_test(NAME modification-attach.${c}
             COMMAND ${CMAKE_COMMAND} --build ${CMAKE_BINARY_DIR}
                     --target modification_attach_${c} --config $<CONFIG>)
    set_tests_properties(modification-attach.${c} PROPERTIES
            PASS_REGULAR_EXPRESSION "${err}" RESOURCE_LOCK ads_build_tree)
endforeach ()

# the module ads, imported in place of the headers [see module.cpp], and
# those of the sets, each linked alone [see module_sets.cpp]
if (ADS_BUILD_MODULE)
    add_executable(module module.cpp)
    target_link_libraries(module PRIVATE ADS::ADS_module)
    add_test(NAME module COMMAND module)
    set(_n 0)
    foreach (s IN ITEMS core base advanced)
        math(EXPR _n "${_n} + 1")
        add_executable(module_${s} module_sets.cpp)
        target_link_libraries(module_${s} PRIVATE ADS::ADS_module_${s})
        target_compile_definitions(module_${s} PRIVATE ADS_MODULE_SET=${_n})
        add_test(NAME module.${s} COMMAND module_${s})
    endforeach ()
endif ()

# each entry point of the sets compiled alone, with the headers of ADS that
# it pulls checked against cmake/ads_sets.txt, and the files that the sets
# write up to date [see cmake/ads_sets.py]
# where the compiler takes the options of the script, -fsyntax-only and -H
file(WRITE ${CMAKE_CURRENT_BINARY_DIR}/sets_probe.cpp "int main() {}\n")
execute_process(COMMAND ${CMAKE_CXX_COMPILER} -std=c++20 -fsyntax-only -H
                        ${CMAKE_CURRENT_BINARY_DIR}/sets_probe.cpp
                RESULT_VARIABLE _ads_sets_probe OUTPUT_QUIET ERROR_QUIET)
if (Python3_FOUND AND _ads_sets_probe EQUAL 0)
    foreach (s IN ITEMS core base advanced)
        add_test(NAME sets.${s}
                 COMMAND ${Python3_EXECUTABLE}
                         ${PROJECT_SOURCE_DIR}/cmake/ads_sets.py --test ${s}
                         --cxx ${CMAKE_CXX_COMPILER} --
                         -I${PROJECT_BINARY_DIR}/include)
    endforeach ()
    add_test(NAME sets.check
             COMMAND ${Python3_EXECUTABLE}
                     ${PROJECT_SOURCE_DIR}/cmake/ads_sets.py --check)
endif ()

# under the sanitizer of addresses, the suppressions of lsan.supp, appended to
# the LSAN_OPTIONS of the environment: the leaks of hwloc and of FastFlow,
# which keep memory until the process ends [see lsan.supp]; the programs of
# MPI run without the search of leaks, since Open MPI unloads its components
# before it, which leaves their leaks with no frame that a suppression could
# name
if (ADS_SANITIZE_ADDRESS)
    get_property(_ads_tests DIRECTORY PROPERTY TESTS)
    set(_ads_supp "suppressions=${CMAKE_CURRENT_SOURCE_DIR}/lsan.supp")
    foreach (t IN LISTS _ads_tests)
        set(_ads_env "LSAN_OPTIONS=string_append: ${_ads_supp}")
        if (t MATCHES "mpi\\.")
            list(APPEND _ads_env "ASAN_OPTIONS=string_append: detect_leaks=0")
        endif ()
        if (CMAKE_VERSION VERSION_GREATER_EQUAL 3.22)
            set_tests_properties(${t} PROPERTIES ENVIRONMENT_MODIFICATION
                                 "${_ads_env}")
        else ()
            string(REPLACE "string_append: " "" _ads_env "${_ads_env}")
            set_tests_properties(${t} PROPERTIES ENVIRONMENT "${_ads_env}")
        endif ()
    endforeach ()
endif ()

# under the sanitizer of threads, the suppressions of tsan.supp, appended to
# the TSAN_OPTIONS of the environment: the reports whose stacks pass through
# the runtimes that it does not instrument (OpenMP, oneTBB, FastFlow, Kokkos,
# the parallel algorithms of the library, Taskflow), which synchronize their
# threads by code it does not see [see tsan.supp]
if (ADS_SANITIZE_THREAD)
    get_property(_ads_tests DIRECTORY PROPERTY TESTS)
    set(_ads_supp "suppressions=${CMAKE_CURRENT_SOURCE_DIR}/tsan.supp")
    if (CMAKE_VERSION VERSION_GREATER_EQUAL 3.22)
        set_tests_properties(${_ads_tests} PROPERTIES ENVIRONMENT_MODIFICATION
                             "TSAN_OPTIONS=string_append: ${_ads_supp}")
    else ()
        set_tests_properties(${_ads_tests} PROPERTIES ENVIRONMENT
                             "TSAN_OPTIONS=${_ads_supp}")
    endif ()
    # the sorts checked against the sequential ones on every executor, at
    # the sizes around the threshold of the parallel sort, which the
    # sanitizer runs for most of an hour even with ADS_TEST_SMALL
    set_tests_properties(engineered_parallel.parallel-sort
                         engineered_parallel.learned-parallel-sort
                         PROPERTIES TIMEOUT 7200)
endif ()

# --------------------------------------------------------------------------- #
