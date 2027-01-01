<!--
  The troubleshooting of the build and of the use of ADS, written once and
  included as appendix F of the manual (chapters/F-troubleshooting.md), and
  hence published with the PDF and with the site of each version. Each
  message is quoted as the tool prints it (the CMake ones from
  CMakeLists.txt, cmake/ and test/CMakeLists.txt), so that one finds it by
  searching the page for the text of the error.
-->

This appendix lists, phase by phase, the messages that the configuration,
the compilation, the link and the run of a program with ADS may print, each
with its cause and its cure. A message is quoted as the tool prints it, up to
the parts that depend on the machine (paths, line numbers, versions), so that
one finds it by searching the page for the first words of the error; the
options it names are those of [appendix E](E-building.md#app-E). An error
that is not here, or a cure that does not work, is worth an issue on the
repository, with the output of the configuration and the version of the
compiler.

## F.1 Configuration {#sec-F-1}

The errors of the configuration are printed by CMake as `CMake Error at
CMakeLists.txt:<line> (message):` followed by the text below, and stop it;
the warnings let it go on.

- `ADS_WITH_GMP is ON, but GMP was not found: install it (libgmp-dev,
  gmp-devel, gmp) or set GMP_INCLUDE_DIR and GMP_LIBRARY`, and the messages
  of the same form for `ADS_WITH_BLAS`, `ADS_WITH_BOOST`, `ADS_WITH_HWLOC`,
  `ADS_WITH_LIBSAIS`, `ADS_WITH_HURCHALLA`, `ADS_WITH_MPI` and
  `ADS_WITH_PYTHON` (not for `ADS_WITH_HIGHWAY`, since a Highway that is
  not found is fetched and built with ADS). A backend required by `ON` is
  not where CMake looks. The cure is to install it by the package named in
  the message (the commands of each system are in
  [§D.17](D-installing.md#sec-D-17)), or to point CMake to it by the
  variables named in the message ([§E.6](E-building.md#sec-E-6)), or else to
  give `AUTO` (on only where it is found) or `OFF`.
- `ADS_WITH_<R> is ON, but <r> was not found [see cmake/ADSInterop.cmake for
  the hints]`. The same for a runtime or a library of appendix C (e.g.,
  `ADS_WITH_KOKKOS is ON, but Kokkos was not found`); its hints are listed at
  the head of `cmake/ADSInterop.cmake`. A library whose headers are found
  but with which a small program does not compile and link in C++20 counts
  as not found, and hence the message may also mean a version that is too
  old.
- `ADS_WITH_LEMON is ON, but no LEMON whose headers compile in C++20, as
  they are or rewritten, was found: install abLEMON or set
  LEMON_INCLUDE_DIR (and LEMON_LIBRARY)`. The headers of LEMON 1.3 do not
  compile in C++20 as they are, and ADS uses them only rewritten
  ([§C.4](C-libraries.md#sec-C-4)); the cure is that of the message.
- `ADS_TEST_CONTRACTS is 0, 1, 2 or 3, not <value>`: the level of the
  contracts of the tests ([§E.2](E-building.md#sec-E-2)) is out of range.
- `CMake Warning ... ADS_BUILD_MODULE is turned OFF:` followed by the reason,
  which is one of `CMake <version> is older than 3.28`, `Ninja <version> is
  older than 1.11`, `the generator <name> does not build modules (Ninja or
  Visual Studio is needed)`, `the compiler <id> <version> does not build the
  module (Clang 16 or GCC 15 or later is needed)` and `clang-scan-deps, which
  scans the module dependencies for Clang, is not there (e.g., it is in
  clang-tools on Debian and Ubuntu)`. The library and its tests are still
  built, without the module; the cure is the tool that the reason names
  ([§E.3](E-building.md#sec-E-3)), e.g., `-G Ninja` for the generator.
- In a project that takes an installed ADS, `By not providing
  "FindADS.cmake" in CMAKE_MODULE_PATH this project has asked CMake to find a
  package configuration file provided by "ADS", but CMake did not find one.`
  ADS is not installed in a prefix where CMake looks: the cure is
  `-DCMAKE_PREFIX_PATH=<prefix>`, with the prefix of the installation
  ([§D.1](D-installing.md#sec-D-1)), or the activation of the environment
  of the channel that installed it (conda, Spack, MSYS2).
- `Could not find a configuration file for package "ADS" that is compatible
  with requested version "<version>".`, followed by the versions found: the
  installed ADS is older than the one that `find_package` asks for, or of
  another major version; the cure is to install a newer one, or to ask for
  the version installed.
- `ADS was built with GMP, not found`, and the same for a CBLAS, hwloc,
  libsais, Boost, Hurchalla and Highway, printed by `find_package(ADS)` in
  the project of a program: the ADS installed was built with that backend
  on, and the program must find it too. The cure is to install the backend
  on the machine of the program, or to point to it as in
  [§E.6](E-building.md#sec-E-6), or, for a backend other than Highway, to
  install an ADS built with the backend off, as the packages of all the
  channels are (they are built with Highway on, and depend on it).

## F.2 Compilation and link {#sec-F-2}

- `error: 'equality_comparable' is not a member of 'std'` (GCC) or `error:
  no member named 'equality_comparable' in namespace 'std'` (Clang), in
  `ADS/Contract.h`, followed by many others: the program is compiled in
  C++17 or earlier, while ADS needs C++20. With CMake, the target
  `ADS::ADS` asks for C++20 by itself, and hence the cause is a program that
  does not link it, or that forces an older standard (e.g.,
  `CMAKE_CXX_STANDARD 17`); otherwise the cure is `-std=c++20` (`/std:c++20`
  with MSVC), as `pkg-config --cflags ads` gives.
- `fatal error: gmp.h: No such file or directory`, and the like for
  `cblas.h`, `hwloc.h` and `hwy/highway.h`: a macro of a backend
  (`ADS_WITH_GMP`, and so on) is defined on the line of the compiler, but the
  headers of the backend are not where the compiler looks. The cure is to
  install them, or to give their folder by `-I`, or to leave the macro out,
  in which case ADS uses its own code
  ([§1.10.4](01-introduction.md#sec-1-10-4)).
- `undefined reference to '__gmpz_init'` (and to other functions `__gmp`),
  or to `cblas_dgemm`: the macro of the backend is defined, but its library
  is not linked; the cure is `-lgmp` (or the CBLAS, e.g., `-lopenblas`), or
  the target `ADS::ADS` of an ADS built with the backend, which links it.
- `undefined reference to '__atomic_load'` or `'__atomic_store'` (or
  `__atomic_compare_exchange`): a program built by hand uses a concurrent
  structure whose atomics are wider than two words, which GCC and Clang
  compile on x86-64 into calls to libatomic; the cure is `-latomic`, which
  the target `ADS::ADS` and `lib/makefile-c` add by themselves where the
  compiler needs it.
- An internal error of GCC 14 on `src/ADS.cppm`, or an importer of the
  module that does not compile with MSVC: these compilers do not build or
  use the module ([§1.10.5](01-introduction.md#sec-1-10-5)), and the cure is
  to include the headers, or to build the module with Clang 16 or GCC 15 or
  later.

## F.3 Windows {#sec-F-3}

- `fatal error C1128: number of sections exceeded object file format limit:
  compile with /bigobj` (MSVC), or `too many sections` and `file too big`
  from the assembler of MinGW-w64: a translation unit that instantiates
  many templates of ADS (as the tests do) has more sections than the
  object format COFF holds in its common variant. The cure is `/bigobj` with
  MSVC and `-Wa,-mbig-obj` with the GCC of MinGW-w64, which the tests of ADS
  set by themselves; the Clang of MinGW-w64 switches to the big variant
  alone.
- A program that stops with no message (the exit code `0xC00000FD`, i.e., a
  stack overflow) in a recursive algorithm on a deep input, e.g., a visit in
  depth on a long chain: the stack of a program is 1 MB by default with MSVC
  and 2 MB with MinGW-w64, against 8 MB on Linux. The cure is a larger stack
  at link time, `/STACK:8388608` with MSVC and `-Wl,--stack,8388608` with
  MinGW-w64, as the tests of ADS do, or an iterative variant of the
  algorithm where the header offers one.
- Warnings on the characters of the sources (e.g., C4819 of MSVC) on a
  machine whose code page is not UTF-8: the headers of ADS are in UTF-8, and
  the cure is `/utf-8`, which the tests also set, together with
  `/permissive-` for the conformance of MSVC to the standard.
- With MSVC, the optional backends come from vcpkg through its toolchain
  (`-DCMAKE_TOOLCHAIN_FILE=<vcpkg>/scripts/buildsystems/vcpkg.cmake`); a
  backend installed elsewhere is found as in [§E.6](E-building.md#sec-E-6).
  In MSYS2 the compiler, CMake and the backends must all come from the same
  environment (UCRT64, CLANG64, ...), whose shell is the one to build in
  ([§D.16](D-installing.md#sec-D-16)).

## F.4 The optional backends {#sec-F-4}

- A backend left `AUTO` and not turned on, although installed: the
  configuration prints `OFF` for it in its lines `ADS:`
  ([§E.1](E-building.md#sec-E-1)). Either it is not where CMake looks (the
  cure is in [§E.6](E-building.md#sec-E-6)), or a small program with it does
  not compile and link in C++20 (e.g., a Boost older than 1.83, or hwloc 1);
  giving `ON` turns the silence into the message of
  [§F.1](#sec-F-1), which names the variables to set.
- The executors of OpenMP, oneTBB and FastFlow and the sort on MPI are off by
  default, also where their libraries are installed, and are turned on by
  `ADS_WITH_OPENMP=ON`, `ADS_WITH_TBB=ON`, `ADS_WITH_FASTFLOW=ON` (with
  `FASTFLOW_DIR` the sources of FastFlow, fetched from its repository when
  it is not given) and `ADS_WITH_MPI=AUTO` or `ON`
  ([§25.2](25-parallel.md#sec-25-2)); with the Clang of Xcode, OpenMP needs
  `libomp` of Homebrew and `-DOpenMP_ROOT=$(brew --prefix libomp)`
  ([§D.17](D-installing.md#sec-D-17)).
- A program that uses a runtime of appendix C (e.g., Kokkos, Eigen, METIS)
  does not compile although `ADS_WITH_<R>` found it: the target `ADS::<r>` is
  linked by the program that wants it, never carried by `ADS::ADS`, e.g.,
  `target_link_libraries(prog PRIVATE ADS::ADS ADS::Eigen)`, and with the
  makefile the variables of [§E.5](E-building.md#sec-E-5) are added.
- A program with a multithreaded CBLAS (OpenBLAS) that runs slower in
  parallel than alone, or takes more cores than expected: the CBLAS runs its
  own threads inside `gemm()`, and `OPENBLAS_NUM_THREADS=1` leaves the
  threads to ADS ([§1.10.4](01-introduction.md#sec-1-10-4)).

## F.5 At run time {#sec-F-5}

- `terminate called after throwing an instance of 'ADS::contract_violation'`
  and `what(): ADS: precondition ( f_size > 0 ) violated in pop,
  <path>/ArrayStack.tpp:72`: a contract was violated, here the precondition
  of `pop()` on an empty stack. The message names the kind of the contract
  (`precondition`, `postcondition`, `invariant` or `audit`), the condition,
  the function and the place in the source. A precondition violated is a bug
  of the caller, the others are bugs of ADS, to report with the message;
  `ADS::contract_violation` is a `std::logic_error`, which the program may
  catch. The level of the checks is that of [§E.2](E-building.md#sec-E-2):
  a program built with `NDEBUG` checks none of them, and hence the same bug
  may show there as a wrong result or a crash, which the level 1 or 3
  turns into this message.
- A test of `ctest` that fails under a sanitizer, or takes much longer: the
  sanitizers run the tests several times slower, and the tests built under
  them make their largest cases smaller by themselves; a failure there is
  worth an issue, with the output of `ctest --output-on-failure -R <name>`.
