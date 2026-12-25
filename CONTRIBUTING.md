# Contributing to ADS

A contribution (a new structure, a fix, a benchmark, a page of the manual)
comes as a pull request against `main`. This file gives the rules that every
pull request follows; how a new structure is written, from its header to its
section of the manual, is the subject of [appendix
A](https://dmeoli.github.io/ADS/manual/latest/chapters/A-writing-structure.html)
of the manual, whose checklist (section A.12) is the list to go through
before asking for a review.

## The pull request

A pull request holds one change, i.e., one structure, one fix or one group of
edits with one purpose, in commits whose subject names the area and what the
library does after them (e.g., `PointerTable: clear( hashes ) empties only
the places of the objects`), not the steps that led there. It is merged
once the workflows `ci.yml` and `docs.yml` are green on it and a maintainer
has approved it; the workflow `packaging.yml` runs too when the change
touches the build or the recipes. Before pushing, the checks that need no
build of the tests run locally as section A.10 of the manual describes
(the style of the code by the `.clang-format` of the repository, the boxes
of the comments by `cmake/boxscan.py`, the lines within 79 columns by
`cmake/columns.py`, and `make -C manual/build check`). A defect is reported,
and a change is proposed before a large piece of work, in the [issues of the
repository](https://github.com/dmeoli/ADS/issues).

## The changelog

`CHANGELOG.md` follows [Keep a Changelog](https://keepachangelog.com/en/1.0.0/):
each change that a user of the library can see adds an entry under `##
[Unreleased]`, in `### Added`, `### Changed`, `### Removed` or `### Fixed`,
which names the header, the classes or functions and the tests, and describes
the library as it is after the change. A commit that changes nothing of the
library (the manual alone, the workflows, a benchmark) has no entry, and its
subject ends with `[skip changelog]`.

## The versions

The versions follow [semantic versioning](https://semver.org/spec/v2.0.0.html)
on the interface of the headers, i.e., on the names, the signatures, the
contracts and the costs that the headers declare: a release that changes
one of these in a way that breaks a program raises the major version (the
minor one while the major version is 0), a release that adds to them
raises the minor one, and a release of fixes alone raises the patch. What
the headers put in the namespaces `detail` and the layout of the classes
whose layout follows the flags of the compilation (cf. `Abi.h`) are not part
of the interface. The steps of a release, from the tag to the recipes of the
package managers, are in [`packaging/README.md`](packaging/README.md).

## The manual and the documentation

The manual is updated in the same pull request as the code it describes, so
that the documentation of a version is always that of its code: a new
structure gets its section, a changed interface or cost the sections that
state it, and a new option of the build, a new backend or a new channel of
distribution the sections of chapter 1 and the guide to the installation
(`manual/guide/installing.md`, appendix D) that list them. Everything added
after the last release carries the note "since x.y.z" with the next version,
in the manual where it is described and in the comment of its header;
`CHANGELOG.md` gives the version by its section. The comments of the
headers follow [`docs/STYLE.md`](docs/STYLE.md), and the conventions of the
sources of the manual, its build and its checks are in
[`manual/MAINTENANCE.md`](manual/MAINTENANCE.md).

## License

By contributing, one agrees that the contribution is released under the
[Boost Software License, version 1.0](LICENSE), as the rest of ADS.
