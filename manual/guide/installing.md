<!--
  The guide to the installation of ADS, written once and included as
  appendix D of the manual (chapters/D-installing.md), and hence published
  with the PDF and with the site of each version. A comment "ci: <channel>"
  before a block marks it for the workflow packaging.yml, which runs the
  block in the job of its channel [see docs/guideblocks.py]; a block so
  marked must stay a command that a reader can type, and the version in it
  is written by packaging/bump.sh at each release.
-->

Since ADS is header-only, installing it means putting the headers, the
package of CMake `ADS` and the file `ads.pc` of pkg-config where a compiler
and a build system find them; nothing is compiled, and the packages do not
depend on the architecture. In this appendix we give, for each channel that
distributes ADS, the command that installs it and the line of the build of a
program that takes it, then the compilers that build ADS on each system and
the commands that install its optional backends. The packages of all the
channels are built from the recipes of `packaging/` in the repository, with
all the optional backends off, so that they depend only on Highway with its
contrib ([§1.10.4](01-introduction.md#sec-1-10-4)), the package of Highway
of each channel (with Bazel, the module `highway` of the registry; WrapDB has
no Highway, hence with Meson `libhwy` and `libhwy-contrib` are those of the
system, found by pkg-config); a program that wants a backend installs it as
in [§D.17](#sec-D-17) and turns it on in its own build
([§1.10.4](01-introduction.md#sec-1-10-4)).

Note that a channel serves ADS only once its recipe has been accepted
there, which may take some weeks after a release (the submission of each
recipe is described in `packaging/README.md`). In the meanwhile, one can
build the package of a channel from its recipe, by the command of its
section of `packaging/README.md`, or take ADS from its sources
([§D.14](#sec-D-14) and [§D.15](#sec-D-15)).

The commands of the channels, in [§D.1](#sec-D-1) to [§D.15](#sec-D-15), are
also run by the continuous integration of ADS, each in the job of the
workflow `packaging.yml` that builds the recipe of its channel and points the
channel to the package of the commit under test (or, for FetchContent,
CPM.cmake and Conan, to the tarball of the release); hence a command that
stops working fails the build of the library. Where the channel does not
serve ADS yet, the job puts the package of the commit where the command
looks for it, as said in the sections of conda-forge, Debian, Spack, Nix and
Meson.

## D.1 Using the installed package {#sec-D-1}

Whatever the channel, a CMake project then takes ADS by `find_package`, and
its target `ADS::ADS` carries the path of the headers and the requirement of
C++20:

<!-- ci: use CMakeLists.txt -->

```cmake
cmake_minimum_required(VERSION 3.21)
project(prog LANGUAGES CXX)

find_package(ADS 0.1 REQUIRED)
add_executable(prog main.cpp)
target_link_libraries(prog PRIVATE ADS::ADS)
target_compile_features(prog PRIVATE cxx_std_20)
```

which is built as any CMake project,

<!-- ci: build -->

```sh
cmake -S . -B build
cmake --build build
```

with `-DCMAKE_PREFIX_PATH=<prefix>` when the package is in a prefix where
CMake does not look (e.g., that of `cmake --install` in [§D.15](#sec-D-15)).
Without CMake, `pkg-config --cflags ads` gives the flags of the compiler (the
path of the headers and `-std=c++20`), and any other build needs only the
path of the headers and C++20. The C++20 module `ads` is not in the packages,
since its interface is compiled by the compiler of the program; it is built
from the sources ([§1.10.5](01-introduction.md#sec-1-10-5)).

A program that needs only the executors and the containers links `ADS::core`
(since 0.2.0), found by `find_package(ADS REQUIRED COMPONENTS core)`, which
looks for none of the optional backends but Highway; it has the same headers
with the threads and Highway alone, and `pkg-config --cflags --libs ads-core`
gives the same flags ([§1.10.3](01-introduction.md#sec-1-10-3)).

A package built with `-DADS_SHARED_RUNTIME=ON` (since 0.2.0) also installs
`ADS::runtime`, the shared library `ads_runtime` of the state of the threads
of the runtime ([§25.3](25-parallel.md#sec-25-3)), with its header
`ADS/RuntimeExport.h`, and `ads-runtime.pc`; `ADS::ADS` and `ADS::core` link
it and define `ADS_SHARED_RUNTIME=1`, `ads.pc` and `ads-core.pc` require
`ads-runtime`, and `find_package(ADS REQUIRED COMPONENTS runtime)` fails on a
package built without it. A program whose shared libraries (or DLLs) use the
same pool of threads needs such a package, and every unit of the program has
then the same mode ([§1.10.3](01-introduction.md#sec-1-10-3)); the packages of
the package managers are built without it, as header-only.

## D.2 vcpkg {#sec-D-2}

In vcpkg the port is `ads`. In the classic mode of vcpkg, with `VCPKG_ROOT`
its folder, the library is installed and the project of [§D.1](#sec-D-1)
built by

<!-- ci: vcpkg -->

```sh
vcpkg install ads
cmake -S . -B build \
      -DCMAKE_TOOLCHAIN_FILE="$VCPKG_ROOT/scripts/buildsystems/vcpkg.cmake"
cmake --build build
```

whereas in the manifest mode `"ads"` goes into the `dependencies` of the file
`vcpkg.json` of the project, and the same toolchain installs it when the
project is configured.

## D.3 conda-forge {#sec-D-3}

On conda-forge the package is `cpp-ads`, since the name `ads` was already
taken there by a client of the NASA Astrophysics Data System. In an
environment of conda (or of mamba, or of pixi by `pixi add cpp-ads`),

<!-- ci: conda -->

```sh
conda install -c conda-forge cpp-ads
```

puts the package in the prefix of the environment, where CMake finds it when
the environment is active (`CMAKE_PREFIX_PATH` is then `$CONDA_PREFIX`). The
continuous integration runs this command with a local channel that holds the
package built by the recipe from the commit.

## D.4 Homebrew {#sec-D-4}

Until ADS is accepted by `homebrew-core`, its formula is in the tap
`dmeoli/ads`, and on macOS and on Linux

<!-- ci: homebrew -->

```sh
brew install dmeoli/ads/ads
```

installs it in the prefix of Homebrew, where CMake looks by default.

## D.5 Debian and Ubuntu {#sec-D-5}

On Ubuntu, the package `libads-dev` comes from the PPA of ADS,

<!-- ci: debian -->

```sh
sudo add-apt-repository ppa:dmeoli/ads
sudo apt install libads-dev
```

whereas on Debian the package is not yet in the archive, and
`packaging/deb.sh` builds it from the tarball of a release. The continuous
integration runs these commands on the package that `packaging/deb.sh`
builds from the commit, in a local repository of apt that takes the place
of the PPA.

## D.6 Conan {#sec-D-6}

A project takes the recipe `ads` of Conan Center by listing it in its
`conanfile.txt`,

<!-- ci: conan conanfile.txt -->

```ini
[requires]
ads/0.1.0

[generators]
CMakeDeps
CMakeToolchain
```

and, since the profile that `conan profile detect` writes is usually in
C++17, which the recipe refuses, the installation requires C++20:

<!-- ci: conan -->

```sh
conan profile detect --exist-ok
conan install . --output-folder=build --build=missing \
      -s compiler.cppstd=20
cmake -S . -B build -DCMAKE_TOOLCHAIN_FILE=build/conan_toolchain.cmake \
      -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

## D.7 Spack {#sec-D-7}

In Spack the package is `ads`, and

<!-- ci: spack -->

```sh
spack install ads
spack load ads
```

installs it and puts its prefix in `CMAKE_PREFIX_PATH`; `spack install
--test=root ads` also runs the tests of the library. The continuous
integration runs these commands with the recipe of the repository, on the
tarball of the commit, in a repository of Spack that comes before the
builtin one.

## D.8 Nix {#sec-D-8}

The repository is a flake, whose package is built from the sources of the
repository with no channel at all, e.g., by

<!-- ci: nix -->

```sh
nix profile install github:dmeoli/ADS
```

or by `github:dmeoli/ADS` among the inputs of the flake of a project; once
the package is in nixpkgs, it is `pkgs.ads`. The continuous integration runs
this command on the flake of the commit in place of that of GitHub, which
also builds and runs the tests of the library.

## D.9 Arch Linux (AUR) {#sec-D-9}

On Arch Linux, an AUR helper installs the package `ads` of the AUR (e.g.,
`yay -S ads`), or else

<!-- ci: aur -->

```sh
git clone https://aur.archlinux.org/ads.git
cd ads
makepkg -si
```

builds it, runs the tests of the library (which `makepkg --nocheck` skips)
and installs it.

## D.10 MSYS2 {#sec-D-10}

In MSYS2 the package is `ads` with the prefix of the environment (e.g.,
`mingw-w64-ucrt-x86_64-ads` for UCRT64), and in the shell of that environment

<!-- ci: msys2 -->

```sh
pacman -S ${MINGW_PACKAGE_PREFIX}-ads
```

installs it where the CMake of the same environment finds it.

## D.11 xmake {#sec-D-11}

In xmake, the `xmake.lua` of a project requires the package `ads` of
xmake-repo:

<!-- ci: xmake xmake.lua -->

```lua
add_rules("mode.release")
set_languages("c++20")
add_requires("ads")

target("prog")
    set_kind("binary")
    add_files("main.cpp")
    add_packages("ads")
```

and then

<!-- ci: xmake -->

```sh
xmake -y
xmake run prog
```

builds the project, installing the package first (`-y` answers yes to the
question of the installation), and runs the program.

## D.12 Bazel {#sec-D-12}

With Bazel, the `MODULE.bazel` of a project depends on the module `ads` of
the Bazel Central Registry,

<!-- ci: bazel MODULE.bazel -->

```python
module(name = "prog")

bazel_dep(name = "ads", version = "0.1.0")
bazel_dep(name = "rules_cc", version = "0.2.16")
```

and a target takes `@ads` among its `deps`; since Bazel does not pass the
options of a library to the targets that use it, these compile in C++20 by
their own `copts` (or by `--cxxopt=-std=c++20`), as in

<!-- ci: bazel BUILD.bazel -->

```python
load("@rules_cc//cc:cc_binary.bzl", "cc_binary")

cc_binary(
    name = "prog",
    srcs = ["main.cpp"],
    copts = select({
        "@rules_cc//cc/compiler:msvc-cl": ["/std:c++20"],
        "//conditions:default": ["-std=c++20"],
    }),
    deps = ["@ads"],
)
```

which `bazel build //:prog` builds.

## D.13 Meson {#sec-D-13}

With Meson, the wrap `ads` of WrapDB goes in the folder `subprojects` of a
project by

<!-- ci: meson -->

```sh
meson wrap install ads
```

after which its `meson.build` takes it as a dependency,

<!-- ci: meson meson.build -->

```meson
project('prog', 'cpp', default_options: ['cpp_std=c++20'])
ads = dependency('ads')
executable('prog', 'main.cpp', dependencies: ads)
```

and

<!-- ci: meson -->

```sh
meson setup build
meson compile -C build
```

builds it. Until WrapDB has the wrap, the continuous integration runs these
commands with the wrap of the repository, on the tarball of the commit, put
by `meson wrap install` where WrapDB would put it.

## D.14 FetchContent and CPM.cmake {#sec-D-14}

With no installation at all, a CMake project can take ADS at configure time
from the tarball of a release, by FetchContent (CMake 3.24 or later), which
uses an installed ADS instead when there is one:

<!-- ci: fetchcontent CMakeLists.txt -->

```cmake
cmake_minimum_required(VERSION 3.24)
project(prog LANGUAGES CXX)

include(FetchContent)
FetchContent_Declare(ADS
    URL https://github.com/dmeoli/ADS/releases/download/v0.1.0/ADS-0.1.0.tar.gz
    FIND_PACKAGE_ARGS 0.1)
FetchContent_MakeAvailable(ADS)

add_executable(prog main.cpp)
target_link_libraries(prog PRIVATE ADS::ADS)
```

or by CPM.cmake, whose script the project downloads first:

<!-- ci: cpm CMakeLists.txt -->

```cmake
cmake_minimum_required(VERSION 3.21)
project(prog LANGUAGES CXX)

set(CPM https://github.com/cpm-cmake/CPM.cmake/releases/latest/download)
file(DOWNLOAD ${CPM}/get_cpm.cmake
     ${CMAKE_CURRENT_BINARY_DIR}/cmake/CPM.cmake)
include(${CMAKE_CURRENT_BINARY_DIR}/cmake/CPM.cmake)
CPMAddPackage("gh:dmeoli/ADS@0.1.0")

add_executable(prog main.cpp)
target_link_libraries(prog PRIVATE ADS::ADS)
```

and both are built as in [§D.1](#sec-D-1). As a subproject, ADS builds
neither its tests nor its benchmarks.

A program has one ADS (since 0.2.0): two of its libraries built on two
commits of ADS would bring two definitions of the same inline functions and
classes, which the linker merges without a word, as with any header-only
library. When the program and a library that it fetches both declare ADS,
the first `FetchContent_Declare(ADS ...)` of the configuration wins, so the
program declares it before the libraries; a build that takes ADS from a
local tree gives it to every declaration at once by
`-DFETCHCONTENT_SOURCE_DIR_ADS=<the tree>`, and with CPM.cmake by
`-DCPM_ADS_SOURCE=<the tree>`. This rule is kept by the build alone, since
two commits of ADS in one program do not fail to link: a link error would
need the version of ADS in the name of every class, whereas a class of ADS
(but for those whose layout a backend changes) has on purpose the same name
in the units built at different levels of the contracts
([§1.7.1](01-introduction.md#sec-1-7-1)) and on different backends
([§1.10.3](01-introduction.md#sec-1-10-3)), and we leave it so in 0.2.0.

## D.15 From the sources {#sec-D-15}

A clone of the repository (or the tarball of a release, unpacked) is
installed in a prefix of one's choice by

<!-- ci: source -->

```sh
git clone https://github.com/dmeoli/ADS.git
cmake -S ADS -B ADS/build -DADS_BUILD_TESTS=OFF
cmake --build ADS/build
cmake --install ADS/build --prefix "$HOME/.local"
```

which also writes `ADS/ADSConfig.h` with the version of the clone
([§1.10.3](01-introduction.md#sec-1-10-3)); the build compiles the Highway
that the configuration fetches when none is installed, which is installed
beside ADS ([§1.10.4](01-introduction.md#sec-1-10-4)), and, without
`-DADS_BUILD_TESTS=OFF`, the tests, which `ctest --test-dir ADS/build` runs
([§1.10.2](01-introduction.md#sec-1-10-2)); the licence, which has to
accompany the headers wherever they are shipped, goes to
`share/doc/ADS/LICENSE` under the prefix (since 0.2.0). Here the options of
the
optional backends keep their defaults of [§E.1](E-building.md#sec-E-1),
mostly `AUTO`, and hence the package turns on those that it finds on the
machine; a package that depends on none takes `-DADS_WITH_<X>=OFF`
for each of them, as the recipes of `packaging/` do (but Highway, which
they build on). Without CMake, `make install PREFIX=<dir>` installs only the
headers, with `ADS/ADSConfig.h` written in the same way, and the licence in
the same place, but no package of CMake, no `ads.pc` or `ads-core.pc`, and
no Highway.

## D.16 The compilers {#sec-D-16}

ADS needs a compiler of C++20 with its standard library, and CMake 3.21 or
later. The continuous integration builds and tests it with the following
compilers, which are therefore those that we know to work; older versions
may work as well, but they are not tested.

- Linux: GCC 13 and 14 and Clang 18 (those of Ubuntu 24.04, `sudo apt install
  g++ cmake`, or `clang` for Clang), on x86-64 and on ARM64.
- macOS: the Clang of Xcode (`xcode-select --install`) and GCC 15 of Homebrew
  (`brew install gcc@15 cmake`); the C++20 module needs the Clang of LLVM
  (`brew install llvm`), since AppleClang does not build it.
- Windows: MSVC of Visual Studio 2022 and 2026 (with the workload "Desktop
  development with C++", which has CMake), and GCC and Clang of MinGW-w64 in
  MSYS2 (`pacman -S ${MINGW_PACKAGE_PREFIX}-cc
  ${MINGW_PACKAGE_PREFIX}-cmake ${MINGW_PACKAGE_PREFIX}-ninja` in the shell
  of UCRT64 or of CLANG64).

## D.17 The optional backends {#sec-D-17}

The backends of [§1.10.4](01-introduction.md#sec-1-10-4) and the libraries
of appendix C ([§C.1](C-libraries.md#sec-C-1) onwards) are installed by the
package manager of the system, and the build of ADS (or of the program, for
an installed ADS) finds them where that manager puts them. On Ubuntu, GMP,
OpenBLAS, Boost and hwloc are

```sh
sudo apt install libgmp-dev libopenblas-dev libboost-dev libhwloc-dev
```

and `libtbb-dev`, `libopenmpi-dev`, `libeigen3-dev`, `libmetis-dev` and
`libcereal-dev` add oneTBB, MPI, Eigen, METIS and cereal. On macOS, `brew
install gmp boost hwloc` gives the first ones (the CBLAS is that of
Accelerate, which macOS has), and `brew install tbb libomp open-mpi eigen
metis cereal` the others, where `libomp` is the OpenMP of the Clang of Xcode
(found with `-DOpenMP_ROOT=$(brew --prefix libomp)`). In MSYS2, the packages
have the same names with the prefix of the environment, e.g., `pacman -S
${MINGW_PACKAGE_PREFIX}-gmp ${MINGW_PACKAGE_PREFIX}-openblas
${MINGW_PACKAGE_PREFIX}-boost`, while with MSVC the backends come from vcpkg
(e.g., `vcpkg install gmp boost-unordered`) through its toolchain. Each
backend is then turned on, or required, by its option `ADS_WITH_<X>`
([§1.10.2](01-introduction.md#sec-1-10-2)).
