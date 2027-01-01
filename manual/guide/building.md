<!--
  The guide to the options of the build of ADS, written once and included
  as appendix E of the manual (chapters/E-building.md), and hence published
  with the PDF and with the site of each version, beside the guide to the
  installation (guide/installing.md, appendix D) and the troubleshooting
  (guide/troubleshooting.md, appendix F).
-->

This appendix collects the switches of the build of ADS in the order in which
one needs them: the options of CMake, the level of the contracts, the C++20
module, the tests and the benchmarks, the makefile of a program that does not
use CMake, and the ways to point the build to libraries that are not where
the compiler looks. The reasons behind each option are in
[§1.10.2](01-introduction.md#sec-1-10-2) to
[§1.10.5](01-introduction.md#sec-1-10-5); here we give the switch, its
default and the command that sets it. Since ADS is header-only, these options
matter for the build of the tests, of the benchmarks and of the module, and,
through the package of CMake and `ads.pc`, for the programs that take an ADS
installed with a backend on.

## E.1 The options of CMake {#sec-E-1}

An option is given at configure time, e.g., `cmake -S . -B build
-DADS_WITH_GMP=OFF`, and kept in the cache of the build folder until it is
given again; `cmake -LH build` lists the options with their current values
and their descriptions. Most options of the optional libraries take three
values: `AUTO` turns the library on where it is found, `ON` requires it (and
stops the configuration when it is missing, with the message of
[§F.1](F-troubleshooting.md#sec-F-1)), and `OFF` leaves it out. Two kinds
are exceptions: `ADS_WITH_HIGHWAY` takes `AUTO` as a synonym of `ON`, and
where Highway is missing fetches it and builds it with ADS
([§1.10.4](01-introduction.md#sec-1-10-4)) instead of stopping, while
`ADS_WITH_LIBSAIS`, `ADS_WITH_OPENMP`, `ADS_WITH_TBB` and `ADS_WITH_FASTFLOW`
are plain switches, `ON` or `OFF`, of which `ON` requires the library (but
FastFlow, made of headers, is fetched from its repository when
`FASTFLOW_DIR` is not given).

| Option | Default | What it turns on |
|--------|---------|------------------|
| `ADS_WITH_GMP` | `AUTO` | `BigInteger` and `Rational` on GMP |
| `ADS_WITH_BLAS` | `AUTO` | `gemm()` on a CBLAS |
| `ADS_WITH_BOOST` | `AUTO` | the delegations to the headers of Boost (1.83 or later) |
| `ADS_WITH_HWLOC` | `AUTO` | the placement of the threads of the pool on hwloc 2 |
| `ADS_WITH_HIGHWAY` | `ON` | the vector kernels on Google Highway (fetched when missing) |
| `ADS_SIMD_DISPATCH` | `OFF` | the kernels of Highway for every set of instructions, chosen at run time (since 0.2.0) |
| `ADS_WITH_LEMON` | `AUTO` | the target `ADS::LEMON` of LEMON (or abLEMON) |
| `ADS_WITH_HURCHALLA` | `OFF` | `powMod()`, `isPrime()` and `factorize()` on Hurchalla |
| `ADS_WITH_LIBSAIS` | `OFF` | the transform of Burrows and Wheeler of libsais, by the target `ADS::Libsais` ([§C.21](C-libraries.md#sec-C-21)) |
| `ADS_WITH_OPENMP` | `OFF` | the executor of OpenMP |
| `ADS_WITH_TBB` | `OFF` | the executor of oneTBB |
| `ADS_WITH_FASTFLOW` | `OFF` | the executor of FastFlow (`FASTFLOW_DIR` its sources) |
| `ADS_WITH_MPI` | `OFF` | the distributed sort and runtime on MPI |
| `ADS_WITH_<R>` | `AUTO` | the target `ADS::<r>` of a runtime or a library of appendix C |
| `ADS_WITH_PYTHON` | `AUTO` | the package `ads-python`, on nanobind |
| `ADS_SHARED_RUNTIME` | `OFF` | the state of the threads in the shared library `ADS::runtime` ([§1.10.3](01-introduction.md#sec-1-10-3)) |
| `ADS_BUILD_MODULE` | `OFF` | the C++20 module `ads` ([§E.3](#sec-E-3)) |
| `ADS_BUILD_TESTS` | `ON` as the main project | the tests ([§E.4](#sec-E-4)) |
| `ADS_TEST_CONTRACTS` | `3` | the level of the contracts of the tests |
| `ADS_TEST_EXHAUSTIVE` | `OFF` | the exhaustive tests, label `exhaustive` ([§1.10.2](01-introduction.md#sec-1-10-2), since 0.2.0) |
| `ADS_BENCHMARKS` | `OFF` | the benchmarks of `bench/` ([§E.4](#sec-E-4)) |
| `ADS_INSTALL_CMAKEDIR` | `share/cmake/ADS` | where the package of CMake is installed |
| `ADS_INSTALL_PKGCONFIGDIR` | `share/pkgconfig` | where `ads.pc` is installed |

In the row `ADS_WITH_<R>`, `<R>` is one of `STDPAR`, `STDEXEC`, `TASKFLOW`,
`KOKKOS`, `BOOST_MPI`, `CEREAL`, `EIGEN`, `METIS`, `KAHIP`, `GRAPHBLAS`,
`NETWORKIT`, `CROARING` and `SDSL`, and the target that each one makes is
linked by a program that wants it, never carried by `ADS::ADS`
([§C.1](C-libraries.md#sec-C-1) onwards). The configuration prints the
backends that it has turned on, in its lines that start with `ADS:` (e.g.,
`ADS: GMP ON, CBLAS OFF`, `ADS: hwloc ON`, and `ADS: runtimes of the program
found:` followed by the targets made), so that the result of each `AUTO` can
be read in its output. The build type is `Release` when
none is given (`-DCMAKE_BUILD_TYPE=Debug` for a debugger), and a
sanitizer is turned on by the flags of the compiler, e.g.,
`-DCMAKE_CXX_FLAGS=-fsanitize=address`, which the build reads to tell the
headers and the tests ([§1.10.2](01-introduction.md#sec-1-10-2)).

The makefile has the same options with the same names, given on its command
line with `auto`, `1` and `0` for `AUTO`, `ON` and `OFF` (e.g., `make test
ADS_WITH_GMP=0 ADS_WITH_BLAS=0`), and `make backends` prints what it has
found; Kokkos and the package of Python are built only by CMake. The
differences are few: `ADS_WITH_HIGHWAY` is `auto` (Highway is used where
it is found, never fetched), `ADS_WITH_OPENMP`, `ADS_WITH_TBB` and
`ADS_WITH_FASTFLOW` are turned on only by `1` (`auto` leaves them off), the
module is built with `ADSMOD=1` in place of `ADS_BUILD_MODULE`, the
exhaustive tests with `make test-exhaustive`, and two variables have no
option of CMake, `ADS_WITH_NANOARROW` (`auto`), for the library nanoarrow
that the test of the columns of [§C.18](C-libraries.md#sec-C-18) validates
with, and `ADS_LEMON_WARM` (`1`, or `0` with LEMON 1.3), for the
warm start of LEMON of [§14.14.4](14-graph.md#sec-14-14-4).

## E.2 The level of the contracts {#sec-E-2}

The preconditions, the postconditions, the invariants and the audits of the
operations ([§1.7.1](01-introduction.md#sec-1-7-1)) are checked at the level of
the macro `ADS_CONTRACTS`: `0` none, `1` the preconditions, `2` also the
postconditions, `3` also the invariants and the audits, whose checks may
cost more than the operations they guard. When a program does not define
it, the level is `1`, or `0` where `NDEBUG` is defined (as in the build type
`Release` of CMake); a program sets it for its own translation units, e.g.,

```cmake
target_compile_definitions(prog PRIVATE ADS_CONTRACTS=3)
```

or `-DADS_CONTRACTS=3` on the line of the compiler, and the same level must
be given to every translation unit of the program, since the headers are
compiled in each of them. A violated contract throws
`ADS::contract_violation` with the message of
[§F.5](F-troubleshooting.md#sec-F-5). The tests are built at the level
`ADS_TEST_CONTRACTS`, 3 by default (`-DADS_TEST_CONTRACTS=1` for tests
closer to a program built in `Debug`), and the benchmarks at the level 0.

## E.3 The C++20 module {#sec-E-3}

The module `ads` is built from the sources, since its interface is compiled
by the compiler of the program, by

```sh
cmake -S ADS -B ADS/build -G Ninja -DADS_BUILD_MODULE=ON \
      -DCMAKE_CXX_COMPILER=clang++
cmake --build ADS/build
cmake --install ADS/build --prefix <prefix>
```

with CMake 3.28 or later, Ninja 1.11 or later (or the generator of Visual
Studio) and Clang 16 (with `clang-scan-deps`) or GCC 15 or later; where one
of them is missing, the configuration turns the option off with the warning
of [§F.1](F-troubleshooting.md#sec-F-1). A project then links
`ADS::ADS_module` (or `ADS::ADS_module_core`, `ADS::ADS_module_base`,
`ADS::ADS_module_advanced` for a single set) in place of `ADS::ADS`, and
writes `import ads;`. Without CMake, `make test ADSMOD=1 CXX=clang++` builds
the module and the test that imports it. What the module exports, and what
it cannot carry (the macros, the backends not compiled into it), is in
[§1.10.5](01-introduction.md#sec-1-10-5).

## E.4 The tests and the benchmarks {#sec-E-4}

The tests are built when ADS is the main project, and run by `ctest`:

```sh
cmake -S . -B build
cmake --build build -j 8
ctest --test-dir build -j 8 --output-on-failure
```

where `ctest -R <regex>` runs the tests whose name matches, e.g., `ctest
--test-dir build -R ch04.ex4.4`, and each program of `test/` also runs one
of its tests by name (`build/test/ch04 ex4.4`) and lists them (`-l`); the
list of the tests is `test/tests.txt`
([§1.10.2](01-introduction.md#sec-1-10-2)). `-DADS_BUILD_TESTS=OFF` leaves
them out, as the packages do. With the makefile, `make -j4 test` builds and
runs the same tests in `build-make`, and `make test-<program>` those of one
program.

The benchmarks are built by `-DADS_BENCHMARKS=ON` (or by `make bench`), in
`Release`, at the level 0 of the contracts, against the other libraries that
the configuration finds; the libraries of the comparisons that are not
packaged are given by the folders of their sources (e.g.,
`-DADS_PARLAY=<dir>`, `-DADS_TLX=<dir>`; `cmake -LH build | grep '^// the
sources'` lists them). How they are run and measured is in [appendix
B](B-benchmarks.md#app-B).

## E.5 The makefile of a program {#sec-E-5}

A program built by make takes ADS from its sources through
`lib/makefile-c`, which defines the headers (`ADSH`), the flags of the
compiler with the backends turned on (`ADSINC`), the libraries
(`ADSLIB`) and the object of the module when it is built (`ADSOBJ`):

```make
ADSSDR = <the directory of ADS>
ADSODR = <the directory of the objects>
include $(ADSSDR)/lib/makefile-c

prog: prog.cpp $(ADSH) $(ADSOBJ)
	$(CXX) $(CXXFLAGS) $(ADSINC) -o $@ prog.cpp $(ADSOBJ) $(ADSLIB)
```

The backends are chosen on its command line as in [§E.1](#sec-E-1); the
runtimes of a program, cereal, CRoaring, sdsl-lite and the libraries of
graphs have variables of their own (`ADSINTEROPINC` and `ADSINTEROPLIB`,
`ADSCEREALINC`, `ADSCOLUMNARINC` and `ADSCOLUMNARLIB`, `ADSGRAPHSINC` and
`ADSGRAPHSLIB`), which a program adds when it uses them; the head of
`lib/makefile-c` lists them all. With `ADS_SHARED_RUNTIME=1` (since 0.2.0)
`lib/makefile-runtime` builds the shared library of the state of the threads
in `$(ADSODR)/runtime`, adds its define to `ADSINC` and the library, with its
directory searched when the program runs, to `ADSLIB`, and gives it in
`ADSRTDEP`, on which a program depends; a shared library of the program that
includes ADS links it as well ([§1.10.3](01-introduction.md#sec-1-10-3)).
A program with neither CMake nor make needs only the path of the headers and
C++20, e.g., `g++ -std=c++20 -I<prefix>/include prog.cpp -pthread`, or
`$(pkg-config --cflags ads)` for an installed ADS.

## E.6 Libraries in places of one's own {#sec-E-6}

CMake looks for a library in the prefixes of `CMAKE_PREFIX_PATH` and in the
folder of the variable `<Package>_ROOT`, e.g.,

```sh
cmake -S . -B build -DCMAKE_PREFIX_PATH="$HOME/opt/gmp;$HOME/opt/hwloc"
cmake -S . -B build -DBoost_ROOT=/opt/boost_1_87_0
```

and where a library has no package of CMake, by the variables that name its
headers and its library, which are those that the message of a missing
library gives ([§F.1](F-troubleshooting.md#sec-F-1)): `GMP_INCLUDE_DIR` and
`GMP_LIBRARY`, `CBLAS_INCLUDE_DIR` and `CBLAS_LIBRARY`, `HWLOC_INCLUDE_DIR`
and `HWLOC_LIBRARY`, `Boost_INCLUDE_DIR`, `HWY_INCLUDE_DIR`, `HWY_LIBRARY`
and `HWY_CONTRIB_LIBRARY`, `LIBSAIS_INCLUDE_DIR` and `LIBSAIS_LIBRARY`,
`LEMON_INCLUDE_DIR`, `HURCHALLA_ROOT`, `MPI_HOME`, and for the libraries of
appendix C those listed at the head of `cmake/ADSInterop.cmake` (e.g.,
`Kokkos_DIR`, `EIGEN3_INCLUDE_DIR`, `METIS_INCLUDE_DIR` and `METIS_LIBRARY`). A
program that finds an installed ADS with a backend on finds that backend in the
same way, since the package of ADS looks for it again.

The makefile looks for each library where
`extlib/makefile-default-paths-<os>` says (an empty `<Library>_ROOT`
meaning where the compiler looks, e.g., `FastFlow_ROOT = /opt/fastflow`). A
copy of that file as `extlib/makefile-paths`, which git ignores, sets the
folders of a machine once, and a single build takes them on its command line,
e.g., `make test GMP=$HOME/opt/gmp`, where `GMP=`, `BLAS=` and `BOOST=` stand
for `GMP_ROOT=`, `BLAS_ROOT=` and `Boost_ROOT=`, and `BLAS_LIB` names the
CBLAS to link.
