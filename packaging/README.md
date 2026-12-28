# Packaging

This directory holds the recipes of ADS for the package managers, one
subdirectory per channel, together with the scripts that fill them at each
release and a small project that uses the installed library (`test/`), which
the recipes build against the package they have just made.
All the recipes take the same source, the tarball `ADS-X.Y.Z.tar.gz` that the
workflow `release.yml` attaches to the GitHub release of the tag `vX.Y.Z`
together with its sha256 (cf. the section on the release below). Since the
library is header-only, the packages do not depend on the architecture, but
each depends on Google Highway (the package of its channel), which a build of
ADS by CMake requires; each of them installs the headers under `include/ADS`,
the CMake package `ADS` (target `ADS::ADS`) under `share/cmake/ADS` and the
pkg-config file `ads.pc` under `share/pkgconfig`.

| Channel        | Files                         | Name                | In the index |
|----------------|-------------------------------|---------------------|--------------|
| vcpkg          | `vcpkg/ports/ads/`            | `ads`               | not yet      |
| conda-forge    | `conda/recipe/recipe.yaml`    | `cpp-ads`           | not yet      |
| Homebrew       | `homebrew/Formula/ads.rb`     | `ads`               | not yet      |
| Debian, PPA    | `debian/`, `deb.sh`           | `libads-dev`        | not yet      |
| Conan Center   | `conan/`                      | `ads`               | not yet      |
| Spack          | `spack/packages/ads/`         | `ads`               | not yet      |
| Nix            | `nix/package.nix`, `flake.nix`| `ads`               | not yet      |
| AUR            | `aur/PKGBUILD`, `aur/.SRCINFO`| `ads`               | not yet      |
| MSYS2          | `msys2/PKGBUILD`              | `mingw-w64-*-ads`   | not yet      |
| xmake-repo     | `xmake/packages/a/ads/`       | `ads`               | not yet      |
| Bazel (BCR)    | `bcr/modules/ads/`            | `ads`               | not yet      |
| Meson WrapDB   | `wrapdb/`                     | `ads`               | not yet      |

The last column says whether the index of the channel serves ADS, i.e.,
whether its recipe has been accepted there (cf. the submission of each
recipe below); until it is, the recipe builds the package locally, by the
command of its section.

The name on conda-forge is `cpp-ads`, following the convention of the C++
libraries there, since `ads` is already taken by a Python client of the NASA
Astrophysics Data System, while on the other channels `ads` was still free
(as far as their indexes showed) when the recipes were written. The workflow
`packaging.yml` builds and tests the Homebrew formula on macOS, the vcpkg
port and the MSYS2 package on Windows and the AUR package on Arch Linux, each
from the tarball of the commit, whenever a push touches the packaging.

## The release

The recipes refer to the tarball of the release with a placeholder checksum,
which is filled once the tarball exists, as follows.

1. The section `[Unreleased]` of `CHANGELOG.md` becomes `## [X.Y.Z] -
   <date>`, the `version` of `MODULE.bazel` becomes `X.Y.Z` (the Bazel
   Central Registry keeps the `MODULE.bazel` of the tarball, and `bump.sh`
   refuses one of another version; CMake takes the version from the tag,
   and from `MODULE.bazel` where there is none [see
   `cmake/DeriveVersion.cmake`]), the `version` and the `date-released` of
   `CITATION.cff` and the `version` of the BibTeX entry of the README become
   `X.Y.Z` and the date, and the commit is tagged `vX.Y.Z` and
   pushed; the workflow
   `release.yml` publishes the release, with the notes taken from that
   section, and attaches `ADS-X.Y.Z.tar.gz` and `ADS-X.Y.Z.tar.gz.sha256`.
2. `packaging/bump.sh vX.Y.Z` downloads the tarball and writes its version
   and its checksums into the recipes (the sha256, the sha512 of vcpkg and
   the SRI hash of Nix); the recipes that keep all the versions (Conan,
   Spack, xmake) get a new entry, the others move to the new version with
   their release number back to 1, `debian/changelog` gets a new entry, and
   the commands of the guide to the installation (FetchContent, CPM.cmake,
   Conan and Bazel) take the new version; the Bazel Central Registry gets the
   directory `bcr/modules/ads/X.Y.Z` with the `MODULE.bazel` of the
   tarball, and the wrap of WrapDB a new release `X.Y.Z-1`. The result is committed on `main`.
3. Each channel below is then updated from the committed recipes; only the
   first release needs a submission to each channel, since several of them
   (conda-forge, Homebrew, Spack, Nix, vcpkg) have bots or reviewers that
   follow the later releases, possibly with a pull request to approve.

The workflow `docs.yml` publishes at the same tag the site of the manual
of the version, at `manual/X.Y.Z/`, and moves the alias `manual/latest/` to
it, while each push to `main` publishes `manual/dev/` [see the workflow].

Note that the tarball must not change after the release, since all the
checksums depend on it; hence, a release that has to be redone takes a new
tag.

## vcpkg

The port is tested as an overlay with

    vcpkg install ads --overlay-ports=packaging/vcpkg/ports

and the submission to the curated registry goes through a fork of
`microsoft/vcpkg`:

    git clone https://github.com/<user>/vcpkg && cd vcpkg
    ./bootstrap-vcpkg.sh
    cp -R <ADS>/packaging/vcpkg/ports/ads ports/
    ./vcpkg format-manifest ports/ads/vcpkg.json
    ./vcpkg install ads
    git add ports/ads && git commit -m "[ads] new port"
    ./vcpkg x-add-version ads
    git add versions && git commit --amend --no-edit

and a pull request to `microsoft/vcpkg` with the checklist of new ports
filled in. The CI of vcpkg builds the port on all its triplets, and the
review usually takes one to three weeks; the reviewers may ask for
`vcpkg_from_github` (the archive of the tag, with `REF v${VERSION}` and the
SHA512 of that archive) in place of the asset of the release, which is a
two-line change of `portfile.cmake`. A later release is a pull request with
the new `portfile.cmake`, `vcpkg.json` and `x-add-version`.

## conda-forge

A new package enters through `conda-forge/staged-recipes`:

    git clone https://github.com/<user>/staged-recipes
    mkdir staged-recipes/recipes/cpp-ads
    cp packaging/conda/recipe/recipe.yaml staged-recipes/recipes/cpp-ads/

and a pull request, whose CI builds the recipe with rattler-build and runs
its tests (the content of the package, then `packaging/test` with CMake and
pkg-config); the linter is `conda-smithy recipe-lint --conda-forge`. One then
asks for a review with a comment `@conda-forge/help-c-cpp, ready for
review!`, which typically takes one to four weeks. After the merge, the
feedstock `conda-forge/cpp-ads-feedstock` is created with `dmeoli` as its
maintainer, and the autotick bot opens the pull request of each later release
by itself, since it watches the releases on GitHub.

## Homebrew

`homebrew-core` accepts only projects with some notability (at least 30
forks, 30 watchers or 75 stars on GitHub) and usually refuses the new ones
submitted by their author, and therefore the formula goes first to a separate
tap: a GitHub repository
`dmeoli/homebrew-ads` with the formula in `Formula/ads.rb`, after which

    brew install dmeoli/ads/ads

installs the library on macOS and on Linux. Before pushing the formula one
runs `brew style Formula/ads.rb`, `brew install --build-from-source
dmeoli/ads/ads`, `brew test dmeoli/ads/ads` and `brew audit --strict --online
dmeoli/ads/ads`; a workflow running `brew test-bot` in the tap
can also build the bottles. Once ADS is notable, the same formula
goes to `homebrew-core` as `Formula/a/ads.rb` with a pull request, whose CI
builds it on the supported versions of macOS, and later versions are then
bumped by `brew bump-formula-pr`.

## Debian and Ubuntu

The Debian sources stay in `packaging/debian`, outside the root of the
tarball, as Debian asks of upstream projects, and `deb.sh` puts them into the
unpacked tarball. A local build of `libads-dev`, with the tests of the book
run by `dh_auto_test` (skipped with `DEB_BUILD_OPTIONS=nocheck`), is

    packaging/deb.sh ADS-X.Y.Z.tar.gz binary
    lintian -I --pedantic build-deb/*.changes

For a Launchpad PPA, once a PPA (say `ppa:dmeoli/ads`) exists under the
account with the GPG key registered, the signed source package of a series
and its upload are

    packaging/deb.sh ADS-X.Y.Z.tar.gz resolute
    dput ppa:dmeoli/ads build-deb/ads_X.Y.Z-1~resolute1_source.changes

and the same with `noble` for Ubuntu 24.04, whose GCC 13 compiles the tests;
a second upload of the same version to the same series takes `n = 2` (`deb.sh
<tarball> <series> 2`), which leaves the original tarball out. Launchpad
builds the package within an hour and mails the result. Entering Debian
itself takes an Intent To Package (a bug against `wnpp`, filed with
`reportbug wnpp`), whose number goes into the first entry of
`debian/changelog` as `Closes: #<number>` (this is the only remark of lintian
on the current sources), an upload to `mentors.debian.net` and a Debian
Developer who sponsors it; the review there is thorough and may take months.

## Conan Center

The recipe follows the layout of `conan-io/conan-center-index`, where it goes
as `recipes/ads/` (the files `config.yml` and `all/` of `packaging/conan`):

    conan create recipes/ads/all --version X.Y.Z --build=missing

builds the package and runs `test_package` with a profile in C++20 (with
C++17 the recipe declares the configuration invalid). The pull request is
built by the CI of Conan Center on Linux, macOS and Windows; the review of a
new recipe is slow (several weeks is common). A later version adds an entry
to `config.yml` and `all/conandata.yml`, which `bump.sh` writes.

## Spack

The package goes to `spack/spack-packages` as
`repos/spack_repo/builtin/packages/ads/package.py`; in a clone of Spack with
that repository,

    spack style --fix && spack audit packages ads
    spack install --test=root ads

checks the recipe, then builds and runs the 1504 tests of the book. The pull
request is reviewed by the maintainers of Spack, usually within a few weeks;
`maintainers("dmeoli")` makes the user the reviewer of the later changes to
the package. Each new release adds a line `version(...)`, which `bump.sh`
writes.

## Nix

The flake at the root of the repository builds the checkout, so that `nix
build github:dmeoli/ADS` and `nix flake check github:dmeoli/ADS` work with no
submission at all. For nixpkgs, in a fork of `NixOS/nixpkgs`,

    mkdir -p pkgs/by-name/ad/ads
    cp <ADS>/packaging/nix/package.nix pkgs/by-name/ad/ads/
    nixfmt pkgs/by-name/ad/ads/package.nix
    nix-build -A ads

with the user added to `maintainers/maintainer-list.nix` in a first commit
("maintainers: add dmeoli") and listed in `meta.maintainers`, and the package
in a second commit titled "ads: init at X.Y.Z". The review of a new package
in nixpkgs may take weeks; later releases are then bumped by `r-ryantm`.

## AUR

The AUR has no review: with an account on `aur.archlinux.org` and an SSH key
registered there,

    git clone ssh://aur@aur.archlinux.org/ads.git aur-ads
    cp packaging/aur/PKGBUILD aur-ads/ && cd aur-ads
    makepkg --printsrcinfo > .SRCINFO
    makepkg -si && namcap PKGBUILD ads-*.pkg.tar.zst
    git add PKGBUILD .SRCINFO && git commit -m "ads X.Y.Z" && git push

publishes the package at once (the `.SRCINFO` of `bump.sh` is the same file,
but on Arch `makepkg --printsrcinfo` is the reference). The `check()` builds
and runs the tests of the book, which `makepkg --nocheck` skips.

## MSYS2

The package goes to `msys2/MINGW-packages` as `mingw-w64-ads/PKGBUILD`; in an
MSYS2 shell,

    cd mingw-w64-ads && makepkg-mingw --cleanbuild --syncdeps --force

builds it for the current environment (UCRT64, CLANG64, and so on). The CI of
MINGW-packages builds the environments listed in `mingw_arch`, and a new
package is usually merged within days.

## xmake-repo

The package goes to `xmake-io/xmake-repo`, on the branch `dev`, as
`packages/a/ads/xmake.lua`; in a clone of that repository,

    xmake l scripts/test.lua -vD --shallow ads

builds it and runs its `on_test`, which compiles a snippet against
`ADS/sequence/List.h` in C++20. The pull request goes against `dev`, and the
maintainers merge it usually within days; a later version is a new line
`add_versions(...)`, which `bump.sh` writes.

## Bazel Central Registry

The repository is a module of Bazel by itself: `MODULE.bazel` and
`BUILD.bazel` at the root define `@ads//:ads`, the headers with `include` on
the path of the includes, and `packaging/test` is a module that uses it
through `local_path_override`, with `main.cpp` as a `cc_test`. Since Bazel
does not pass the copts of a library to the targets that use it, these
compile in C++20 by their own copts, as the test does, or with
`--cxxopt=-std=c++20`. With bazelisk, in `packaging/test`,

    USE_BAZEL_VERSION=8.x bazelisk test //...

and the same with `7.x` and `9.x`, build and run the test against the
checkout. The entry of the registry is in `bcr/modules/ads`, with the layout
of `bazelbuild/bazel-central-registry`: `metadata.json` (the maintainer, the
repository and the versions) and, per version, `MODULE.bazel` (the one of
the tarball), `source.json` (the URL of the tarball, its SRI hash and the
prefix to strip, written by `bump.sh`) and `presubmit.yml` (`@ads//:ads` and
the test module on Ubuntu 24.04, macOS and Windows with Bazel 7, 8 and the
latest). The submission goes through a fork of the registry:

    git clone https://github.com/<user>/bazel-central-registry
    cd bazel-central-registry
    cp -R <ADS>/packaging/bcr/modules/ads modules/
    bazel run -- //tools:bcr_validation --check=ads@X.Y.Z
    bazel run //tools:setup_presubmit_repos -- --module ads@X.Y.Z

the last one preparing the builds of `presubmit.yml`, which then run on the
local machine as it prints; then a pull request titled `ads@X.Y.Z`. The
presubmit of the registry runs on its CI, and the merge needs the approval of
a maintainer of the registry or of the module (the one listed in
`metadata.json`); a later version is a pull request with the new directory
that `bump.sh` writes, since the versions already in the registry never
change.

## Meson WrapDB

WrapDB takes a project that does not build with Meson through a port kept
in its own repository, `mesonbuild/wrapdb`, as an overlay on the tarball,
and refuses a port for a tarball that has its own `meson.build` at the
root; hence ADS has no `meson.build` of its own, and `packaging/wrapdb`
holds the files of the port with the layout of that repository: the wrap
`subprojects/ads.wrap` (the tarball, its sha256, the overlay and the
dependency `ads` it provides), the overlay
`subprojects/packagefiles/ads/meson.build` (the dependency `ads` with the
headers, the threads and Highway, the installation of the headers and of
`ads.pc`, and `packaging/test/main.cpp` as its test), the entry of
`releases.json`, whose versions are `X.Y.Z-N`, N the revision of the port,
and that of `ci_config.json`. WrapDB has no Highway, hence the port takes
`libhwy` and `libhwy-contrib` of the system by pkg-config, and the entry of
`ci_config.json` names the packages of Highway that its CI installs (none
on Windows with MSVC, where it does not build). In a clone of a fork of
WrapDB,

    cp <ADS>/packaging/wrapdb/subprojects/ads.wrap subprojects/
    cp -R <ADS>/packaging/wrapdb/subprojects/packagefiles/ads \
          subprojects/packagefiles/
    # the entry "ads" of <ADS>/packaging/wrapdb/releases.json goes into
    # releases.json, in the order of the names, and the entry "ads" of
    # <ADS>/packaging/wrapdb/ci_config.json into ci_config.json
    ./tools/format.py
    git add -A && git commit -m "ads: add X.Y.Z"
    ./tools/sanity_checks.py
    meson setup builddir -Dwraps=ads && meson test -C builddir

with a pull request to `mesonbuild/wrapdb` after them, whose CI repeats the
checks and the build on Linux, macOS and Windows before a maintainer merges
it. After the merge, a project takes ADS with `meson
wrap install ads` and `dependency('ads')`, in C++20. A later version is a
pull request with the new wrap and the new entry of `releases.json`, which
`bump.sh` writes, and a fix of the port alone takes a new revision, `X.Y.Z-2`.

## The guide to the installation

The commands that a user types for each channel are not here but in the
guide to the installation, `manual/guide/installing.md`, which is appendix D
of the manual and is published with the site of each version
(<https://dmeoli.github.io/ADS/manual/latest/chapters/D-installing.html>).
Its blocks marked `<!-- ci: <channel> -->` are run by the job of their
channel in `packaging.yml` [see `docs/guideblocks.py`], and hence a recipe
whose name or command changes is changed there too.