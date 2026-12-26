# ADS: Algorithms and Data Structures, and Advanced ones

[![CI](https://github.com/dmeoli/ADS/actions/workflows/ci.yml/badge.svg?branch=main)](https://github.com/dmeoli/ADS/actions/workflows/ci.yml)
[![Coverage Status](https://coveralls.io/repos/github/dmeoli/ADS/badge.svg?branch=main)](https://coveralls.io/github/dmeoli/ADS?branch=main)
[![Documentation](https://img.shields.io/badge/docs-online-blue)](https://dmeoli.github.io/ADS/)
[![Manual](https://img.shields.io/badge/docs-Manual-blue)](https://dmeoli.github.io/ADS/manual/)
[![C++ Standard](https://img.shields.io/badge/C%2B%2B-20-blue)](https://en.cppreference.com/w/cpp/20)
[![Header-only](https://img.shields.io/badge/header--only-yes-brightgreen)](https://github.com/dmeoli/ADS#getting-started)
[![Platforms](https://img.shields.io/badge/platforms-Linux%20%7C%20macOS%20%7C%20Windows-lightgrey)](https://github.com/dmeoli/ADS/actions/workflows/ci.yml)
[![License: BSL-1.0](https://img.shields.io/badge/License-BSL_1.0-blue.svg)](https://www.boost.org/LICENSE_1_0.txt)
[![Release](https://img.shields.io/github/v/release/dmeoli/ADS)](https://github.com/dmeoli/ADS/releases)

ADS is a header-only C++20 library of algorithms and data structures. It
realizes those of the (Italian) textbook of A. Montresor, *Algoritmi e
Strutture Dati* (2025, <https://algoritmicamente.it>), each exercise of which
is a test, those of Knuth's *The Art of Computer Programming* and of
Ferragina's *Pearls of Algorithm Engineering*, and a number of engineered,
concurrent and parallel structures meant for speed, which run on the pool of
threads of ADS or on oneTBB, OpenMP, FastFlow and MPI. Each abstract data type
is a C++20 concept whose realizations follow the pseudocode and the names of
the book (`head()`, `next()`, `read()`, `push()`, `enqueue()`, and so on), and
hence the code can be read side by side with the text; the containers also have
the interface of the standard library (e.g., `begin()`, `end()` and the member
types), so that its algorithms run on them.

Also, the sequences, the dictionaries, the trees, the priority queues, the
sets, the MFSETs, the graphs and some concurrent structures of ADS report their
changes as typed modifications, which observers follow incrementally (at no
cost when nobody listens), while the succinct, compressed, string, external and
distributed structures do not; all the structures check their
contracts at a level chosen at compile time, and expose capabilities that the
algorithms query through concepts. ADS is meant to complement the standard
library, Boost, abLEMON and GMP, leaving to them what they already do as well,
and it runs on them where they are found.

## Performance

The table below compares a selection of the engineered structures of ADS with
the standard library (libstdc++) and with the strongest of the other libraries
of each benchmark, i.e., the one of the smallest median time (each name of ADS
links to the section of the manual that explains it, and each other library to
its paper or manual, or else to its sources). A ratio is the time of the other
library divided by that of ADS (above 1 when ADS is faster), and the median and
the range are taken over the cases and the sizes of the benchmark. All the
numbers come from one campaign on an AMD EPYC 9654 with g++ 13.3 at `-O3
-march=native`, each structure in a separate process pinned to a core that no
other program used meanwhile, and each cell the median of 11 runs; two runs of
the same code differ by 2.1% at the 90th percentile of the cells.
[`results/README.md`](results/README.md) gives the summary of all the 83
benchmarks, the tables of all the structures and the conditions of the machine,
and appendix B of the manual describes the programs.

The column after each range is the verdict against the noise $b$ = 2.1%: + when
ADS is faster in every cell (the range lies above $1 + b$), − when it is slower
in every cell (below $1 / ( 1 + b )$), ≈ when the median lies between the two,
and ± otherwise, usually when ADS is faster in some cells and slower in others.
Over all the 879 comparisons of the campaign (each structure of ADS against
each library of its benchmark), there are 402 +, 50 −, 170 ≈ and 257 ±.

| benchmark | ADS | std: median | range | | strongest other | median | range | |
|---|---|--:|--:|:-:|---|--:|--:|:-:|
| sort uint32 | [`ADS::sort`](https://dmeoli.github.io/ADS/manual/latest/chapters/12-sort.html#sec-12-14) | 40 | 8.78 to 114 | + | [vqsort](https://doi.org/10.1002/spe.3142) | 2.41 | 0.97 to 42 | ± |
| sort double | [`ADS::sort`](https://dmeoli.github.io/ADS/manual/latest/chapters/12-sort.html#sec-12-14) | 28 | 14 to 73 | + | [scandum](https://github.com/scandum/fluxsort) | 3.20 | 0.95 to 4.87 | ± |
| sort string | [`ADS::sort`](https://dmeoli.github.io/ADS/manual/latest/chapters/12-sort.html#sec-12-11) | 7.51 | 5.00 to 9.76 | + | [ska_sort](https://probablydance.com/2016/12/27/i-wrote-a-faster-sorting-algorithm/) | 2.34 | 1.17 to 2.84 | + |
| hash maps | [`ADS::FlatHashTable`](https://dmeoli.github.io/ADS/manual/latest/chapters/07-dictionary.html#sec-7-6) | 4.37 | 1.69 to 22 | + | [unordered_dense](https://github.com/martinus/unordered_dense) | 1.00 | 0.07 to 2.03 | ≈ |
| ordered | [`ADS::BTreeMap`](https://dmeoli.github.io/ADS/manual/latest/chapters/08-tree.html#sec-8-11) | 10 | 3.09 to 77 | + | [Abseil](https://abseil.io/about/design/btree) | 2.45 | 0.97 to 7.17 | ± |
| array search | [`ADS::SPlusTree`](https://dmeoli.github.io/ADS/manual/latest/chapters/06-search.html#sec-6-3) | 6.30 | 3.61 to 9.47 | + | [Khuong-Morin](https://doi.org/10.1145/3053370) | 2.41 | 1.76 to 3.23 | + |
| select | [`ADS::nthElement`](https://dmeoli.github.io/ADS/manual/latest/chapters/06-search.html#sec-6-8) | 6.34 | 1.17 to 14 | + | [miniselect](https://github.com/danlark1/miniselect) | 1.51 | 0.69 to 6.92 | ± |
| multiway merge | [`ADS::multiwayMerge`](https://dmeoli.github.io/ADS/manual/latest/chapters/09-priority.html#sec-9-11) | 2.39 | 1.87 to 3.30 | + | [tlx](https://tlx.github.io/) | 1.72 | 0.96 to 2.03 | ± |
| intersection | [`ADS::intersect`](https://dmeoli.github.io/ADS/manual/latest/chapters/10-set.html#sec-10-6) | 9.24 | 2.26 to 68 | + | [Lemire](https://doi.org/10.1002/spe.2326) | 1.21 | 0.80 to 2.28 | ± |
| fingerprints | [`ADS::rowFingerprint`](https://dmeoli.github.io/ADS/manual/latest/chapters/07-dictionary.html#sec-7-3-6) | 5.55 | 3.18 to 8.41 | + | [Boost](https://www.boost.org/doc/libs/1_83_0/libs/container_hash/doc/html/hash.html) | 7.01 | 1.89 to 9.87 | + |
| discrete | [`ADS::AliasTable`](https://dmeoli.github.io/ADS/manual/latest/chapters/17-numeric.html#sec-17-9) | 12 | 6.78 to 17 | + | [Boost](https://www.boost.org/doc/libs/1_83_0/doc/html/boost/random/discrete_distribution.html) | 1.97 | 1.87 to 2.05 | + |
| generators | [`ADS::Xoshiro256`](https://dmeoli.github.io/ADS/manual/latest/chapters/17-numeric.html#sec-17-9) | 2.23 | 2.16 to 2.30 | + | [PCG](https://www.pcg-random.org/paper.html) | 1.18 | 1.14 to 1.22 | + |
| filters | [`ADS::CuckooFilter 8`](https://dmeoli.github.io/ADS/manual/latest/chapters/10-set.html#sec-10-9) |  |  |  | [fastfilter](https://github.com/FastFilter/fastfilter_cpp) | 1.89 | 1.28 to 3.35 | + |
| perfect hashing | [`ADS::MinimalPerfectHash`](https://dmeoli.github.io/ADS/manual/latest/chapters/07-dictionary.html#sec-7-8-3) |  |  |  | [PTHash](https://doi.org/10.1145/3404835.3462849) | 1.38 | 1.31 to 1.45 | + |
| boolset | [`ADS::BoolSet`](https://dmeoli.github.io/ADS/manual/latest/chapters/10-set.html#sec-10-2) |  |  |  | [Roaring](https://doi.org/10.1002/spe.2560) | 1.99 | 1.59 to 14 | + |
| suffix array | [`ADS::suffixArray`](https://dmeoli.github.io/ADS/manual/latest/chapters/15-string.html#sec-15-5-2) |  |  |  | [libsais](https://github.com/IlyaGrebnov/libsais) | 1.21 | 0.86 to 12 | ± |
| edit distance | [`ADS::levenshtein`](https://dmeoli.github.io/ADS/manual/latest/chapters/15-string.html#sec-15-4-5) |  |  |  | [rapidfuzz](https://github.com/rapidfuzz/rapidfuzz-cpp) | 1.63 | 0.97 to 141 | ± |
| lcs | [`ADS::lcsLength`](https://dmeoli.github.io/ADS/manual/latest/chapters/15-string.html#sec-15-4-2) |  |  |  | [rapidfuzz](https://github.com/rapidfuzz/rapidfuzz-cpp) | 1.30 | 1.12 to 1.39 | + |
| hull | [`ADS::convexHull`](https://dmeoli.github.io/ADS/manual/latest/chapters/16-geometry.html#sec-16-2-2) |  |  |  | [CGAL](https://doc.cgal.org/5.6.1/Convex_hull_2/index.html) | 4.56 | 2.93 to 8.44 | + |
| dijkstra | [`StaticGraph, IndexedDaryHeap<4>`](https://dmeoli.github.io/ADS/manual/latest/chapters/14-graph.html#sec-14-8) | 2.79 | 1.25 to 4.73 | + | [Boost](https://www.boost.org/doc/libs/1_83_0/libs/graph/doc/dijkstra_shortest_paths.html) | 1.51 | 0.99 to 1.93 | ± |
| memory | [`ADS::ObjectPool`](https://dmeoli.github.io/ADS/manual/latest/chapters/05-memory.html#sec-5-5) | 8.92 | 3.62 to 14 | + | [Boost](https://www.boost.org/doc/libs/1_83_0/libs/pool/doc/html/index.html) | 1.68 | 1.16 to 11 | + |
| bignum | [`ADS::BigInteger`](https://dmeoli.github.io/ADS/manual/latest/chapters/17-numeric.html#sec-17-3) |  |  |  | [GMP](https://gmplib.org/manual/) | 1.00 | 0.79 to 1.12 | ≈ |
| gemm | [`ADS::gemm`](https://dmeoli.github.io/ADS/manual/latest/chapters/17-numeric.html#sec-17-6) |  |  |  | [OpenBLAS](https://github.com/OpenMathLib/OpenBLAS) | 1.00 | 1.00 to 1.01 | ≈ |
| bwt | [`ADS::bwt`](https://dmeoli.github.io/ADS/manual/latest/chapters/21-compression.html#sec-21-10) |  |  |  | [libsais](https://github.com/IlyaGrebnov/libsais) | 0.85 | 0.72 to 0.87 | − |
| dac | [`ADS::DirectAccessCodes b=8`](https://dmeoli.github.io/ADS/manual/latest/chapters/21-compression.html#sec-21-8) |  |  |  | [sdsl](https://doi.org/10.1007/978-3-319-07959-2_28) | 1.04 | 1.01 to 1.34 | ± |
| mpsc | [`ADS::MPSCInbox`](https://dmeoli.github.io/ADS/manual/latest/chapters/24-concurrent.html#sec-24-4) |  |  |  | [moodycamel](https://moodycamel.com/blog/2014/a-fast-general-purpose-lock-free-queue-for-c++) | 0.34 | 0.30 to 0.38 | − |
| lz | [`ADS::lzssParseHashed`](https://dmeoli.github.io/ADS/manual/latest/chapters/21-compression.html#sec-21-9) |  |  |  | [LZ4](https://github.com/lz4/lz4) | 0.07 | 0.06 to 0.10 | − |

`ADS::sort()` is faster than `std::sort` in all the cells, by 5.9 to 40 times
in the median of each type of key, and faster than the strongest of the other
libraries in the median of each type, by 1.1 to 3.2 times (although these tie
or win on some cells). The B-tree, the S+-tree, the selection, the multiway
merge, the filters, `BoolSet` and the edit distances are ahead of the best
library of their field by 1.5 to 2.5 times in the median, the fingerprints of
rows and the alias table are faster than Boost in every cell, by 7 and 2 times
in the median, and the convex hull is 4.6 times faster than that of CGAL, while
`BigInteger` and `gemm()` tie GMP and OpenBLAS, on which they run. It is fair
to remark, however, that ADS loses where the other libraries have kernels
engineered for one task: LZ4 parses and decodes 12 to 14 times faster than the
LZSS of ADS, the queue of moodycamel is 2.9 times faster than `MPSCInbox`, sdsl
accesses its direct access codes 1.9 times faster, and libsais builds the BWT
1.2 times faster. On 8 threads, the parallel sorts are 1.8 to 4.6 times faster
than those of oneTBB, `std::execution` and the parallel mode of libstdc++ in
the median, on a par with IPS4o on 64-bit integers and 1.1 times slower than it
on strings.

## Getting started

The recipes of [`packaging/`](packaging/README.md) package ADS for vcpkg,
conda-forge, Homebrew, Debian and Ubuntu, Conan, Spack, Nix, the AUR, MSYS2,
xmake, the Bazel Central Registry and Meson WrapDB, and a CMake project can
also take it at configure time by FetchContent or CPM.cmake. The [installation
guide](https://dmeoli.github.io/ADS/manual/latest/chapters/D-installing.html)
(appendix D of the manual, also in the PDF of each release) gives the command
of each channel, the line of the build that takes the package, the compilers of
each system and the optional backends; appendix E gives the [options of the
build](https://dmeoli.github.io/ADS/manual/latest/chapters/E-building.html),
and appendix F the [errors and their
cures](https://dmeoli.github.io/ADS/manual/latest/chapters/F-troubleshooting.html).
Since the library is header-only, any other build needs only `-I include` and
C++20:

```cpp
#include "ADS/parallel/ParallelSort.h"
#include "ADS/parallel/ThreadPool.h"
#include "ADS/sequence/List.h"

ADS::List< int > L{ 3 , 1 , 2 };
for( auto p = L.head() ; ! L.finished( p ) ; p = L.next( p ) )
 std::cout << L.read( p );               // the positions of the book
std::ranges::reverse( L );               // the algorithms of std

ADS::ThreadPool pool( 8 );               // 8 threads, the caller included
ADS::sort( pool , A );                   // the result of ADS::sort( A )
```

The tests are built and run by `cmake -S . -B build && cmake --build build &&
ctest --test-dir build`, or by `make -j4 test`. Section 1.10 of the manual
gives the layout of the headers, the options of the build, the makefile of a
program, Highway, which CMake requires (and fetches when it is missing), the
optional backends (GMP, a CBLAS, Boost, hwloc) and the C++20 module `ads`.

## Using ADS with other libraries

A program written on another library can call the algorithms of that library on
the structures of ADS, and those of ADS on its structures, usually by changing
one type. [Appendix
C](https://dmeoli.github.io/ADS/manual/latest/chapters/C-libraries.html) of the manual
gives an example of each case, and each example is also a test.

| Library | What works | Option |
|---|---|---|
| standard library | `std::flat_map` on `TieredVector`, `std::ranges` on the dictionaries, the sorts on any range, the pools as `std::pmr` resources | none |
| Boost.Graph, Boost.Heap | its algorithms on the graphs of ADS and those of ADS on its graphs, its heaps as frontiers of ADS | `ADS_WITH_BOOST` |
| abLEMON | the heaps and maps of ADS in its algorithms, the graphs both ways, its notifier told to the observers of ADS | `ADS_WITH_LEMON` |
| GMP, BLAS | `BigInteger` and `Rational` to and from GMP, `gemm()` on any CBLAS | `ADS_WITH_GMP`, `ADS_WITH_BLAS` |
| oneTBB, OpenMP, std::execution, stdexec, Taskflow, Kokkos | the parallel algorithms on their threads | `ADS_WITH_TBB`, `ADS_WITH_OPENMP`, `ADS_WITH_STDPAR`, `ADS_WITH_STDEXEC`, `ADS_WITH_TASKFLOW`, `ADS_WITH_KOKKOS` |
| MPI, Boost.MPI | the distributed sort and mailbox on a communicator of the program | `ADS_WITH_MPI` |
| Eigen, METIS, KaHIP, GraphBLAS, NetworKit, CRoaring, sdsl-lite, Arrow, cereal | their algorithms and formats on the matrices, graphs, bitmaps and vectors of ADS | `ADS_WITH_<X>` (none for Arrow) |

From Python, the package `ads-python` of [`python/`](python/) binds the
structures that NumPy, SciPy and NetworkX lack, and registers `nx-ads`, a
backend of NetworkX:

```python
import ads, networkx as nx

g = ads.WeightedStaticGraph.restore_mapped("roads.ads")  # O(1), no copy
d, parent = ads.shortest_paths(g, 0)
nx.single_source_dijkstra_path_length(G, 0, backend="ads")
```

## Documentation

- The manual, [ADS - A User Manual (PDF)](manual/ADS-manual.pdf) (also attached
  to each release) and <https://dmeoli.github.io/ADS/manual/>, has one chapter
  for each area of `include/ADS`, with the definitions and the invariants of
  each structure, figures of its state in memory, the pseudocode and the code
  of its operations, the analysis of their costs and exercises tied to the
  tests.
- The API reference, generated from the comments of the headers, is at
  <https://dmeoli.github.io/ADS/>, with the Doxygen site in its folder
  [`doxygen`](https://dmeoli.github.io/ADS/doxygen/).
- [`test/README.md`](test/README.md) gives, for each section of the book and of
  the other sources, the header that realizes it and the tests that check it,
  and [`results/README.md`](results/README.md) holds the benchmarks.

## Getting help

A question on the use of ADS, a defect or a request goes to the [issues of the
repository](https://github.com/dmeoli/ADS/issues), with the version of ADS
(`ADS_VERSION` of `ADS/ADSConfig.h`, or the tag), the compiler and the system,
and, for a defect, the shortest program that shows it. Before that, the
manual, the [installation
guide](https://dmeoli.github.io/ADS/manual/latest/chapters/D-installing.html)
and the
[troubleshooting](https://dmeoli.github.io/ADS/manual/latest/chapters/F-troubleshooting.html)
may already have the answer. A contribution is welcome as a pull request,
as [`CONTRIBUTING.md`](CONTRIBUTING.md) describes.

## Further reading

Besides the book, the headers cite the textbooks and the papers from which the
structures and the algorithms beyond it come. Textbooks that cover much of the
same ground are

- T. H. Cormen, C. E. Leiserson, R. L. Rivest, C. Stein, *Introduction to
  Algorithms*, 3rd ed., MIT Press, 2009;
- C. Demetrescu, I. Finocchi, G. F. Italiano, *Algoritmi e strutture dati*, 2nd
  ed., McGraw-Hill, 2008;
- R. Sedgewick, *Algorithms in C++, Parts 1-4*, 3rd ed., Addison-Wesley, 1998;
- A. V. Aho, J. E. Hopcroft, J. D. Ullman, *Data Structures and Algorithms*,
  Addison-Wesley, 1983;
- D. E. Knuth, *The Art of Computer Programming*, vol. 1 (3rd ed., 1997), vol.
  2 (3rd ed., 1998), vol. 3 (2nd ed., 1998), vol. 4A (2011) and vol. 4B (2022),
  Addison-Wesley;
- P. Ferragina, *Pearls of Algorithm Engineering*, Cambridge University Press,
  2023;
- B. Meyer, *Object-Oriented Software Construction*, 2nd ed., Prentice Hall,
  1997, for the design by contract;
- M. Cadoli, M. Lenzerini, P. Naggar, A. Schaerf, *Fondamenti della
  progettazione dei programmi: principi, tecniche e loro applicazioni in C++*,
  CittàStudi, 1997, for the specification of the abstract data types and their
  realization in C++.

## Citing

A work that uses ADS may cite it by the metadata of
[`CITATION.cff`](CITATION.cff) (on GitHub, "Cite this repository" gives them as
APA and BibTeX), i.e.,

```bibtex
@software{ADS,
  author  = {Meoli, Donato},
  title   = {{ADS}: Algorithms and Data Structures, and Advanced ones},
  url     = {https://github.com/dmeoli/ADS},
  license = {BSL-1.0},
  version = {0.1.0},
  year    = {2026}
}
```

## License

This software is released under the [Boost Software License, version
1.0](https://www.boost.org/LICENSE_1_0.txt) (see the file [LICENSE](LICENSE)),
the license of Boost and of LEMON. As for the book of Alberto Montresor, under
CC BY-NC 4.0, it is cited without being reproduced, since the pseudocode and
the prose of ADS are written anew (cf. [`test/README.md`](test/README.md)).
