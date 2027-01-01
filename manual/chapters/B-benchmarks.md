# Appendix B. The benchmarks {#app-B}

[Source: `bench/*.cpp`, `bench/Bench.h`, `bench/Texts.h`, `bench/run.sh`,
`bench/tables.py`, `bench/summary.py`, the section Performance of the
README, `results/README.md`]

We are concerned in this appendix with the programs of `bench/`, which
time the structures and the algorithms of ADS against those of the
standard library and of the libraries of reference in each field, and
with the method by which they are run. No chapter of this manual gives a
measured time: wherever a comparison belongs, the chapter leaves it to a
campaign on an idle machine. This appendix fixes what that campaign runs,
how a cell is measured and how its noise is estimated, how a campaign is
reproduced, and where each chapter reports its numbers. The tables below
give the structure of the results, and their values are to be filled in
from the files that `bench/run.sh` writes in `results/`
([§B.7](B-benchmarks.md#sec-B-7)), where `results/README.md` already
tabulates a single run of the campaign. We gave in
[§A.7](A-writing-structure.md#sec-A-7) the rules by which a new structure
enters a benchmark.

## B.1 The programs {#sec-B-1}

There are 48 programs of timing in `bench/`, one per family of structures or of
algorithms, each a file `bench/<name>.cpp` built as `bench-<name>` (by `make
bench`, or with the CMake option `-DADS_BENCHMARKS=ON`, which builds all of
them but `compression`, `succinct` and `mpi`). Each program states in its
`@file` comment the cases, the sizes, the unit of a cell and what the clock
excludes. It also lists the competitors, each with the macro or the variable of
the makefile that compiles it in when its library is found. [Table
B.1](B-benchmarks.md#tab-B-1) summarizes them, with the chapter whose
comparison each program measures. The two further sources `bench/zerocost.cpp`
and `bench/zerocost_asm.cpp` measure no time; the script `bench/zerocost.py`
compiles them at `-O2` with each compiler found, counts by callgrind the
instructions of one change of a structure that publishes its changes, and
compares the machine code of each change with that of the plain structure byte
by byte, so that the claim of [§1.13](01-introduction.md#sec-1-13) that a
change nobody listens to costs no instruction is checked by counts and by code,
which do not depend on the load of the machine. With `--before REV` the script
also compiles them on the headers of an earlier revision, and compares there
and here the count of each workload with no observer and the code of every
function, e.g., of `IndexedDaryHeap` ([§1.15.1](01-introduction.md#sec-1-15-1))
and of `JoinTree` ([§8.12.7](08-tree.md#sec-8-12-7)).

Two auxiliary headers serve the programs. One is `bench/Bench.h`, with the
timing, the options and the output that all of them share
([§B.2](B-benchmarks.md#sec-B-2)), the selection of the structures of
[§B.4](B-benchmarks.md#sec-B-4), and `keys( n , seed )`, which gives $n$
distinct random keys of 63 bits (from `std::mt19937_64`, so that they fit a
signed key too); while `bench/Texts.h` holds the texts of the benchmarks on
strings, each of $n$ bytes from a seed: random bytes over alphabets of 4, 26
and 256 symbols, words of a Zipf vocabulary with the frequencies of the
English letters, the Fibonacci word, a highly repetitive text, and the
repeated byte on which the naive search takes its worst case.

<span id="tab-B-1"></span>**Table B.1.** The programs of `bench/`: what each
one measures, the structures of other libraries it is compared with (those of
Boost whenever its headers are found, those in parentheses only when their
library is given to `make bench`, as stated in the `@file` comment of the
program), and the chapter where its comparison belongs.

| Program | What it measures | Compared with | Chapter |
|--------|--------------|----------------|------|
| `allocators` | `PoolAllocator` in the node containers and in `std::allocate_shared`, also freed by another thread | `std::allocator`, `std::pmr` pools, `boost::fast_pool_allocator`, (mimalloc) | [§5.11](05-memory.md#sec-5-11) |
| `arrays` | lower bound in sorted arrays, selection by rank, range minima | `std::lower_bound`, Eytzinger layout, `std::nth_element`, (PGM-index, miniselect, sdsl-lite) | [§6.10](06-search.md#sec-6-10) |
| `assembly` | sparse matrices by columns from triplets, rows of cuts appended and removed | `std::map`, a vector of rows, (Eigen) | [§17.11](17-numeric.md#sec-17-11) |
| `assignment` | the assignment from scratch and after the change of a row, `maxWeightMatching()` | Boost `maximum_weighted_matching`, (abLEMON `NetworkSimplex`) | [§14.14](14-graph.md#sec-14-14) |
| `backtrack` | dancing links on exact covers; clause learning, A* and subset sum on the structures of each library | `ExactCover` of the book, `std`, Boost, (DLX1, DLX2, SSXCC of Knuth) | [§19.8](19-backtrack.md#sec-19-8) |
| `bestfirst` | the closed set, the addressable frontier, the ordered frontier and the packed arrays of a best-first search | `std::unordered_set`, `std::set`, `std::vector< bool >`, Boost.Heap, `boost::unordered_flat_set`, `boost::dynamic_bitset` | [7](07-dictionary.md#ch-7), [8](08-tree.md#ch-8), [§9.14](09-priority.md#sec-9-14), [22](22-succinct.md#ch-22) |
| `bignum` | products, quotients, conversion, gcd and square roots of long integers, sums of rationals | `boost::multiprecision::cpp_int`, `boost::rational`, (GMP, FLINT) | [§17.11](17-numeric.md#sec-17-11) |
| `combinatorial` | population counts, Morton codes, permutations and combinations | `std::popcount`, `std::next_permutation`, `boost::dynamic_bitset`, (libpopcnt, libmorton, Hinnant's combinations) | [§18.10](18-combinatorial.md#sec-18-10) |
| `compression` | entropy coders, codes of integers, BWT, FM-index and r-index, LZ parses, light-weight codes of columns, space | (huff0, FSE, Stream VByte, FastPFor, sdsl-lite, libsais, LZ4, ryg_rans, fsst, ALP, Chimp128, FastLanes, Zstandard) | [§21.14](21-compression.md#sec-21-14) |
| `concurrent` | queues between two threads (the inbox at $10^6$ and $10^7$ messages, where a backlog no longer fits the caches), the inbox of $k$ producers, work-stealing deques, the wait of a consumer, the reclamation of the nodes of a lock-free queue | Boost.Lockfree, `std::deque` under a mutex, (rigtorp, moodycamel, folly, xenium) | [§24.14](24-concurrent.md#sec-24-14), [§24.17](24-concurrent.md#sec-24-17) |
| `dictionaries` | insertions, lookups and visits of hash tables and search trees | `std::unordered_map`, `std::map`, `boost::unordered_flat_map`, `boost::container::flat_map` | [§7.6](07-dictionary.md#sec-7-6), [8](08-tree.md#ch-8) |
| `dynamic` | the observers that keep shortest paths, spanning forests and flows after a change; link-cut trees; union-find with rollback; offline connectivity | the algorithms of the book from scratch, a vector of parents, `UnionFind` | [§14.14](14-graph.md#sec-14-14), [8](08-tree.md#ch-8), [§11.6](11-mfset.md#sec-11-6) |
| `edit` | edit distance, longest common subsequence, approximate search | the dynamic programming of the textbook, (edlib, rapidfuzz-cpp) | [§15.9](15-string.md#sec-15-9) |
| `external` | multiway merges, the mergesort of the notes in two-level memory, random sampling | `std::priority_queue`, `__gnu_parallel::multiway_merge`, `std::ranges::sample`, Boost.Heap, (tlx) | [§23.9](23-external.md#sec-23-9) |
| `fingerprints` | hashes of rows of doubles, the comparison of two rows | `std::hash` combined, `std::equal`, `boost::hash_range` | [7](07-dictionary.md#ch-7) |
| `flows` | maximum flows from scratch and after a change of a capacity | Boost `push_relabel_max_flow`, (abLEMON `Preflow`) | [§14.14](14-graph.md#sec-14-14) |
| `geometry` | convex hull, closest pair | Boost.Geometry, (CGAL) | [§16.5](16-geometry.md#sec-16-5) |
| `graphs` | visits, shortest paths, spanning trees, components, blocks and cut nodes, Eulerian trails, matchings, union-find, grid maps, each on the structures of `std`, Boost and ADS (the visit in breadth also on `PackedGraph`) | the same code on `std` and Boost structures, Boost Graph Library | [§14.14](14-graph.md#sec-14-14), [§9.13](09-priority.md#sec-9-13), [§9.14](09-priority.md#sec-9-14), [§11.6](11-mfset.md#sec-11-6), [§14.4.4](14-graph.md#sec-14-4-4) |
| `greedy` | parallel Kruskal, spanning forest, independent set and matching by deterministic reservations | the sequential algorithms, (ParlayLib) | [§25.18](25-parallel.md#sec-25-18) |
| `hashattack` | the keys of exercise 5.11 of Morin's book against random keys | `std::unordered_map` | [7](07-dictionary.md#ch-7), [§B.6](B-benchmarks.md#sec-B-6) |
| `hashing` | hash functions, hash maps, filters, range filters, sketches of streams, perfect hashing, concurrent maps | `std::hash`, `std::unordered_map`, Boost, a plain HyperLogLog, (Abseil, unordered_dense, XXH3, wyhash, rapidhash, robin-map, libcuckoo, fastfilter_cpp, xor filters, cqf, vqf, Memento_Filter, DataSketches, PTHash, BBHash, RecSplit, Consensus-RecSplit) | [§7.6](07-dictionary.md#sec-7-6), [§7.8](07-dictionary.md#sec-7-8), [§10.9](10-set.md#sec-10-9), [§10.11](10-set.md#sec-10-11), [§10.12](10-set.md#sec-10-12), [§10.13](10-set.md#sec-10-13), [§24.17](24-concurrent.md#sec-24-17) |
| `joins` | union, intersection, difference, batch insertion and building of trees based on join, and the batches of the packed memory arrays, on $t$ threads | `std::map`, (PAM), (CPMA of its authors) | [8](08-tree.md#ch-8), [§25.18](25-parallel.md#sec-25-18), [§6.11](06-search.md#sec-6-11) |
| `lce` | longest common extensions | the suffix array of the textbook, direct comparison, (sdsl-lite) | [§15.9](15-string.md#sec-15-9) |
| `learned` | LA-vector, PGM-index, dynamic PGM-index | Elias-Fano, `std::map`, `BTreeMap`, (sdsl-lite, la_vector, PGM-index) | [§6.10](06-search.md#sec-6-10), [§22.13](22-succinct.md#sec-22-13) |
| `matrix` | dense products and transposition | the products of the book, (Eigen, OpenBLAS) | [§17.11](17-numeric.md#sec-17-11) |
| `memory` | arenas, object pools, allocators of blocks of any size | `new`/`delete`, `std::pmr`, Boost.Pool, (mimalloc, jemalloc) | [§5.11](05-memory.md#sec-5-11) |
| `modifications` | the time of one change of a graph, an array, a heap and a dictionary that tell their changes, by subject policy, by observers attached, in batches and under a mute; a channel over three arrays against a batch on each; a graph followed by its mirror in abLEMON | the plain structure, its own code with `NoObservers` | [§1.13](01-introduction.md#sec-1-13) |
| `mpi` | the sort and the mailbox over the processes of MPI | none (the scaling over $P$) | [§26.6](26-distributed.md#sec-26-6) |
| `multi` | search of many patterns at once | `std::string_view::find()`, (Vectorscan) | [§15.9](15-string.md#sec-15-9) |
| `numeric` | gcd, modular powers, primality, factorization, generators, deviates, shuffles, alias tables, sampling | `std`, Boost, (GMP, hurchalla, PCG, Random123) | [§17.11](17-numeric.md#sec-17-11) |
| `ods` | the lists, hash tables, heaps, sorts and graphs of Open Data Structures, each class of Morin's book next to the class of ADS of its interface | `std::deque`, `std::vector`, `std::unordered_set`, `std::priority_queue`, `std::sort`, (the code of Morin) | [2](02-sequence.md#ch-2), [4](04-queue.md#ch-4), [7](07-dictionary.md#ch-7), [9](09-priority.md#ch-9), [12](12-sort.md#ch-12), [14](14-graph.md#ch-14), [§B.6](B-benchmarks.md#sec-B-6) |
| `ordered` | ordered dictionaries and sorted sets (the packed memory arrays): insertions, lookups, lower bounds, removals, scans | `std::map`, `std::set`, `boost::container::flat_map`, Boost.Intrusive trees, (Abseil and tlx B-trees, CPMA of its authors) | [8](08-tree.md#ch-8), [§6.11](06-search.md#sec-6-11) |
| `parallel` | parallel sorts, patterns, primitives on sequences, merges, sparse products (rows of equal lengths and from a power law, by whole rows and on the merge path) and dense products, graphs, blocks and cut nodes, shortest paths, succinct builds, suffix and LCP arrays, concurrent tables, ordered maps and queues, branch and bound, on $t$ threads | GNU parallel mode, OpenMP, Boost, (oneTBB, `std::execution` on oneTBB, IPS4o, ParlayLib, libsais on OpenMP, FastFlow, tlx, GAP benchmark suite, FAST-BCC, Eigen, OpenBLAS, sdsl-lite, libcuckoo, growt, BTreeOLC, MultiQueue, k-LSM, SprayList) | [§25.18](25-parallel.md#sec-25-18) |
| `positions` | indices from the addresses of objects to their positions, and the index that follows an `ObservableArray` of the objects as its observer | `std::unordered_map`, `FlatHashTable`, `boost::unordered_flat_map`, the renumbering by hand | [7](07-dictionary.md#ch-7) |
| `priority` | heaps, sequence heap, bucket queues and radix heap in the hold model, double-ended queues, Dijkstra, best-first searches | `std::priority_queue`, `std::multiset`, Boost.Heap, (tlx, radix-heap) | [§9.14](09-priority.md#sec-9-14) |
| `queues` | queues, deques and stacks | `std::deque`, `std::vector`, `boost::circular_buffer`, `boost::container::devector` | [3](03-stack.md#sec-3-9), [4](04-queue.md#ch-4) |
| `reopt` | the solve after each batch of $k$ changes of the observers of the shortest paths, of the spanning forest, of the maximum flow, of `Assignment` and of the warm minimum cost flow, by kind of change and by $k$ | the algorithms of ADS from scratch, Boost `dijkstra_shortest_paths`, `kruskal_minimum_spanning_tree`, `push_relabel_max_flow`, (abLEMON `Preflow`, `MinCostAssignment`, `NetworkSimplex`) | [§14.13.4](14-graph.md#sec-14-13-4) |
| `runtime` | the channels, the mailbox, its coalescing of the messages of one key and the termination of the long-lived workers | the workers of OpenMP, (oneTBB, FastFlow), the coalescing on `std::unordered_map` | [§25.13](25-parallel.md#sec-25-13) |
| `search` | exact search of a pattern | `std::string_view::find()`, the searchers of `std`, `memmem()`, Boost.Algorithm | [§15.9](15-string.md#sec-15-9) |
| `sequences` | sequences, tiered and small vectors, stacks, rearrangements and sorts of lists | `std::vector`, `std::list`, `std::forward_list`, `std::deque`, `std::stack`, Boost.Container | [2](02-sequence.md#ch-2), [3](03-stack.md#sec-3-9), [§12.15](12-sort.md#sec-12-15) |
| `sets` | intersections of sorted lists, union-find, boolean vectors, compressed bitmaps (`RoaringBitmap` also on the engine of CRoaring) | `std::set_intersection`, `boost::disjoint_sets`, `boost::dynamic_bitset`, (SIMD intersections of Lemire et al., CRoaring) | [§10.6](10-set.md#sec-10-6), [§10.13](10-set.md#sec-10-13), [§11.6](11-mfset.md#sec-11-6) |
| `sort` | sorts of integers, doubles, strings and records in six patterns | `std::sort`, `std::stable_sort`, Boost.Sort, (IPS4o, IPS2Ra, x86-simd-sort, ska_sort, fluxsort, crumsort, quadsort, vqsort) | [§12.15](12-sort.md#sec-12-15) |
| `sparse` | sparse products by a vector and transposition | the orthogonal lists of the book, (Eigen) | [§17.11](17-numeric.md#sec-17-11) |
| `ssets` | the sorted sets of Open Data Structures (exercise 9.14 of Morin's book), with the tries and the B-trees | `std::set`, (the code of Morin) | [7](07-dictionary.md#ch-7), [8](08-tree.md#ch-8), [23](23-external.md#ch-23), [§B.6](B-benchmarks.md#sec-B-6) |
| `stringdicts` | static dictionaries of strings by rank and by prefix | sorted `std::string`, (HAT-trie, marisa-trie, tx-trie, path-decomposed tries) | [7](07-dictionary.md#ch-7), [§15.9](15-string.md#sec-15-9) |
| `succinct` | rank and select, compressed bit vectors, Elias-Fano, balanced parentheses, wavelet structures, directly addressable codes, space | (sdsl-lite, sux, pasta, succinct) | [§22.13](22-succinct.md#sec-22-13) |
| `suffix` | suffix arrays and LCP arrays | the constructions of the textbook, (libsais, libdivsufsort) | [§15.9](15-string.md#sec-15-9) |
| `tries` | dictionaries of strings with enumeration by prefix | `std::map`, `std::unordered_map`, (Abseil, HAT-trie, libart) | [7](07-dictionary.md#ch-7) |

Three programs have more than one build or mode. On one side, `bignum`
and `matrix` measure `BigInteger`, `Rational`, `gemm()` and
`multiplyStrassen()` as they are built, i.e., on GMP and on a CBLAS where
those are found. On the other, `bench-bignum-own` and `bench-matrix-own`,
built with `ADS_BENCH_OWN` when the backends are on, measure the code of
ADS without them, under the labels `... own`. These rows, like those of the
parses `lzssParseHashed()` and `lzssDecode()` of the textbook, are not paired
with GMP, OpenBLAS or LZ4 in the summary ([§B.7](B-benchmarks.md#sec-B-7)),
since they are the fallback of a backend or the code of the book, and the
structures of ADS that the summary pairs with GMP and with OpenBLAS are the
ones built on them. Also, `external` takes as
its first argument the part to run (`merge`, `book` or `sampling`), and
`ods` takes its part (`lists`, `hash`, `heaps`, `sort` or `graphs`)
anywhere among its arguments, all of them when none is given.
Finally, `mpi` is not among the programs of `make bench`: one builds it
with `mpicxx` (the variable `MPICXX`) by `make build-make/bench-mpi` and
runs it by `mpirun` on $P$ processes, and with `-m` it measures the
mailbox in place of the sort.

Besides the options of `bench/Bench.h` ([§B.2](B-benchmarks.md#sec-B-2)), some
programs take options of their own, all of which default to running
everything. The programs of several threads take `-t`, the number of the
threads (1 by default in `parallel`, `joins`, `greedy` and `mpi`, 4 in
`runtime`); `parallel` also takes `-b`, one of its parts (`sort`, `patterns`,
`merge`, `spmv`, `gemm`, `graphs`, `sssp`, `succinct`, `lcp`, `sa`,
`primitives`, `hash`, `closed`, `omap`, `pq`, `rank`, `bnb` and `bcc`), and
`-w`, one family of executors (`pool`, `fastflow`, `ff`, `openmp`, `tbb`,
`parlay`, `ips` or `seq`). Variables of the
environment select the rest: `ONLY=a|b|...` the structures whose label
contains one of the words (in `arrays`, `ordered`, `sets` and `tries`); `PART`
one part of `arrays` (`array search`, `select` or `rmq`) or of `sets`
(`intersection`, `mfset`, `boolset` or `bitmap`); `PARTS` the parts of
`hashing` named by their first words (e.g., `PARTS=filters , perfect`), and
`THREADS` the threads of its concurrent maps (`1 , 2` by default);
`ADS_GRAPHS` the benchmarks of `graphs`, separated by commas;
`ADS_BESTFIRST_CASE` one family of `bestfirst` (`closed`, `frontier`,
`ordered` or `packed`). In `parallel`, `ADS_SSSP_DELTA` and `ADS_SSSP_RHO` set
the parameters of the shortest paths (32 and $2^{20}$ by default, 256 and
$2^{12}$ on the grid), `ADS_SSSP_CASE` keeps one graph (e.g., `kronecker20`),
and `ADS_SSSP_DUMP`, `ADS_BCC_DUMP` and `ADS_WAVELET_DUMP` name folders where
the graphs and the sequences are written for the programs of GBBS and of pwm.
Finally, `joins` sets `PARLAY_NUM_THREADS` to the number of its threads unless
it is given, and `numeric` built with the macro `ADS_BENCH_OLD` leaves out what
the previous release lacks.

The codes of other authors that bring their own copy of ParlayLib are compiled
in units of their own, with the flags of their makefiles, so that their
templates do not meet those of the ParlayLib of the other cells: the CPMA of
[Wheatman et al. 2024](Z-bibliography.md#ref-wheatman2024) (`CPMA=<dir>`, in
`bench/pma_authors.cpp`) in `ordered` and `joins`, and FAST-BCC of [Dong et al.
2023](Z-bibliography.md#ref-dong2023) (`FASTBCC=<dir>`, or `ADS_FASTBCC` of
CMake, in `bench/fastbcc_authors.cpp`, where its ParlayLib is also renamed) in
the case `bcc` of `parallel`, where it runs on the $t$ workers of its ParlayLib
and is checked by its counts of the blocks and of the cut nodes, since its
labels of the nodes are not those of `BiconnectedComponents`. The B+-tree of
[Leis et al. 2016](Z-bibliography.md#ref-leis2016) (`BTREEOLC=<dir>`, the
folder of `BTreeOLC.h` of index-microbench, or `ADS_BTREEOLC` of CMake) runs in
the case `omap` of `parallel` as its authors wrote it, with pages of 4 KB, no
erasure and a scan that stops at the end of the leaf of its first key, so that
its scans may report fewer pairs than those of the other maps; the scans of the
mix E take their length uniformly from 1 to 100, as in [Cooper et al.
2010](Z-bibliography.md#ref-cooper2010), and the handles of
`ConcurrentBTreeMap` renew a pin every 64 operations (cf.
[§24.15](24-concurrent.md#sec-24-15)). We remark that `ordered` and `joins`
draw their keys uniformly among the integers of 40 bits, as the experiments of
[Wheatman et al. 2024](Z-bibliography.md#ref-wheatman2024) do, and give the
same keys to the packed memory arrays of ADS and to those of the authors. The
width sets the gaps between consecutive keys, and hence the length of the codes
of a compressed set; with keys of 63 bits, both compressed sets would be
measured on gaps about $2^{23}$ times larger than those of the paper (its
skewed keys, of 34 bits from a Zipf law, are not drawn here).

The bit vectors of pasta ([Kurpicz 2022](Z-bibliography.md#ref-kurpicz2022))
enter `succinct` from their sources with `PASTA=<dir>` (`ADS_PASTA` of
CMake), where its `bit_vector`, its `utils` and tlx are cloned, before any
copy that `OPT=<prefix>` (`ADS_BENCH_OPT` of CMake), the prefix where the
competitors of `succinct` and `compression` are installed, holds. In the
same way, the Blossom V of Kolmogorov enters the perfect matchings of
`graphs` with `BLOSSOM5=<dir>` (`BLOSSOM5_DIR` of CMake), the folder of its
sources, which are compiled for the comparison only, under their licence
for research, and libsais built with OpenMP enters the case `sa` of
`parallel` with `LIBSAIS_OMP=<prefix>` (`ADS_LIBSAIS_OMP` of CMake). The job
`bench-succinct` of the continuous integration builds `succinct` so, on
sdsl-lite, sux and pasta at fixed commits, runs it once on a small size, and
checks that the rows that `bench/summary.py` pairs are there.

## B.2 The measure of a cell {#sec-B-2}

A *cell* is one structure on one case at one size. It is measured by the
function `median( prepare , work , r , ops )` of `bench/Bench.h`, which
$r$ times calls `prepare()`, untimed, and then times `work()` on what
`prepare()` returned with `std::chrono::steady_clock`. Each time
is divided by the number `ops` of its operations, and the cell is the
median of the $r$ times, i.e., the element of rank $\lfloor r / 2
\rfloor$ found by `std::nth_element` (the true median for $r$ odd). We
prefer the median to the mean and to the minimum, since it discards both
the runs slowed by an interruption and those that a lucky state of the
caches made faster, and it needs no assumption on the distribution of
the times.

A result that the compiler could drop is added to the `volatile` variable
`sink`. Where a wrong result is possible, each program checks the results
of its structures against each other or against the standard library.
For instance, `sort` and `parallel` give $-1$ to a sort that leaves a
copy out of order (and `parallel` also to any result that differs from
the sequential one), while `joins` does the same with a result that
differs from that of `std::map`, and `ssets` and `ods` with a run that
leaves a structure different from what the standard library leaves, by
`checked( prepare , work , check , r , ops )`, which calls `check()` on
what each run left, out of the clock ([§B.6.2](B-benchmarks.md#sec-B-6-2)).
Similarly, `graphs` runs the same
algorithm on three families of structures, and it stops when they differ
in the counts of the nodes extracted, of the arcs examined or of the
decreases of a priority.

In general, the clock excludes what is not the operation measured: the building
of the input and its copy (a sort runs on a fresh copy of the same input at
each run, made in `prepare()`), the conversion to the types of the other
libraries (in `geometry`), the building of the graphs (in `graphs`, `flows` and
`dynamic`), the first solution of the dynamic algorithms, and the counts by
which the check reads the results of the other libraries (the nodes reached by
the visit and the labels of the components of the GAP benchmark suite, in
`parallel`). In the case `bfs-insert` of `parallel`, the clock of
`bfsInsertArcs()` likewise excludes the copy of the distances before the
insertions, made in `prepare()`. Each exception is deliberate, and stated in
the comment of its program. Thus, `search` includes the preparation of the
pattern, which a searcher pays at each pattern, and `backtrack` includes the
building of the exact cover from its options (and, for the programs of Knuth,
run as processes, the reading of the file and the start of the process). Also,
`graphs` includes the building of the structures of the run, e.g., of the
priority queue.

The programs `modifications` and `reopt` measure the machinery of
[§1.13](01-introduction.md#sec-1-13) rather than a structure. In
`modifications` a cell is the time of one change of a graph (`setWeight()`), of
an `ObservableArray` (`set()`), of an `IndexedDaryHeap` (`decrease()`) or of a
`DenseHashMap` (a removal alternated with an insertion), on random handles and
on handles among the first 64 (whose changes a batch coalesces), under each
subject policy: `NoObservers`, which should take the time of the plain
structure (the A/A of the claim that a change nobody listens to costs nothing),
one static observer, zero, one and four dynamic ones, one dynamic observer with
the changes in batches of 16 and of 256, and one under a mute; its case
`modifications channel` makes the changes of three `ObservableArray`s with one
observer attached to all of them, in groups of 256 under a batch on each array
(`3 batches 256`) and under one `Channel` over the three (`channel 256`); its
case `modifications relay` writes an `ObservableArray` that is the inner block
of an outer structure ([§1.13.1](01-introduction.md#sec-1-13-1)), against the
array alone with no observer (`NoObservers`) and with one static (`Static 1`)
or dynamic (`Dynamic 1`) observer, the outer structure with a static observer
that wants none of the events of the array (`Relay off`), one that adds them
up at the depths one to four (`Relay Static 1`, then `Relay depth 2 Static 1`
to `Relay depth 4 Static 1`, through bare middle blocks), and one dynamic
observer of the outer structure (`Relay Dynamic 1`), the last two of the array
alone and of the outer structure also in batches of 256; on the case `payload
8`, a leaf tells $n$ times an event of a client that holds 8 values on the heap
to the static observer of the root of a chain of depth 0 (the leaf alone) to 4
(`Payload depth 0` to `Payload depth 4`), the event built once out of the loop,
so that the copies on its way up are all the allocations of the loop; with
abLEMON, its case `modifications mirror` changes the weights of the graph that
a `LemonMirror` ([§14.14.2](14-graph.md#sec-14-14-2)) keeps in step with a
`lemon::ListDigraph`, the mirror static (`Static mirror`) and attached at run
time, with the changes one at a time (`Dynamic mirror`) and in batches of 256
(`Dynamic mirror batch 256`). In `positions`, the cases `renumber-array` and
`renumber-array-one` erase the positions from the vector itself, by
`erase_bulk()` of an `ObservableArray` whose static observer is the
`PositionIndex` (`ADS::PositionIndex observer`), against the same compaction of
a `std::vector` followed by `renumber()` (`ADS::PositionIndex by hand`), the
difference being the cost of the event. In `runtime`, the case `coalesce` sends
messages of 256 keys through a `Mailbox` that merges those of one key, on the
map of its default policy (`mesh coalesce`) and on a `std::unordered_map`
(`mesh coalesce-std`). In `reopt` a cell is one *round*, i.e., $k$ changes
followed by a solve, and its case is `<kind> k=<k>`: the kinds are a cost (or a
capacity) raised, lowered or set at random, an arc inserted or erased, and, for
the minimum cost flow, an upper bound changed or a supply moved, while $k$ runs
over $1 , 4 , 16 , \ldots$ up to the arcs $m$ (up to $m / 16$ for the erasures,
which must leave half of the arcs). The algorithm that keeps its solution runs
as `ADS reopt`, with the default recompute policy, and as `ADS repair`, with a
policy that never computes from scratch, so that the cost of a repair is also
seen past the threshold of the policy; both are compared with `ADS scratch` and
with the other libraries, which run from scratch on the first 8 rounds of the
same stream of changes (the warm rounds are $\max( 8 , 1024 / k )$). For the
maximum flow `ADS scratch` keeps its `FlowNetwork` from round to round, sets
the capacities changed and the flow back to zero (by `assignFlow()`) and solves
by Dinic, as the networks of abLEMON and of Boost are kept, while `ADS scratch
rebuilt` builds the network again from the graph at each round, as the observer
does when it computes from scratch; the minimum cost flow takes its changes of
a round through one channel over its three maps. The variable `ADS_REOPT` keeps
some of the problems (`sssp`, `mst`, `flow`, `assign`, `mcf`), by which
`bench/run.sh` runs the minimum cost flow on $10^3$ and $10^4$ nodes and the
others on $10^4$ and $10^5$. The answer of each round is compared with that of
the solve from scratch of ADS, a cell whose answers differ printing $-1$, and
the outcomes of the queries of `ADS reopt` by cause
([§14.13.4](14-graph.md#sec-14-13-4)) are printed as rows of the benchmark
`<name>:count`, which `bench/tables.py` leaves out.

Note that the programs of several threads (`parallel`, `runtime` and `mpi`)
make a first run that is not timed, which starts the threads of the runtime. In
`matrix`, an untimed product of the same library precedes each product of up to
512 rows, and 20 ms of scalar work precede each cell; thus each product starts
with its operands in the cache and the processor at the same clock. A cell is
printed as one line of five fields separated by tabs, `( benchmark , case , n ,
structure , ns/op )`, with four decimals below one nanosecond and two above.
Each program takes the options `-r` (the runs, 5 by default), `-s` (the seed of
the random input) and the sizes after them.

## B.3 The noise {#sec-B-3}

Two runs of the same code on the same machine do not give the same time,
and a ratio of two structures means something only when it is compared
with that difference. We measure it in two ways. Within a run,
each program but `hashattack` and `ssets` runs its first structure twice,
the second time under its label followed by `A/A` (e.g., `std::vector
A/A` in the stack cells of `queues`). These two rows measure the same
code in the same process, and `bench/tables.py` takes as the noise of a
table the largest relative difference between them over its cells.

Across runs, `bench/summary.py` takes the files of two whole campaigns on
the same machine and computes the relative difference of each cell
between them, of which it reports the median, the 90th percentile and
the largest value; each cell of its summary is then the mean of the two
runs. Hence we report as a tie a ratio of two structures that lies
within the A/A noise of its table. Also, the text gives the comparisons
as ranges (e.g., "1.2 to 1.9 times faster"), and never as a single ratio
with more digits than the noise allows.

## B.4 The machine {#sec-B-4}

A campaign runs on a machine that nobody else uses meanwhile, and we check its
load before starting, by the load average and by the busy time of the
processors in `/proc/stat` (the count of the processes is not a reliable
measure). In the header of its file, `bench/run.sh` records the model of the
processor, the number of cores, the compiler, the load average at the start and
at the end, the date, the core, the runs per cell, the mode of the processes
and the text of the compressors; thus each file carries the conditions of its
measurements. A campaign whose load rose during the run is repeated, and its
file is discarded (its A/A noise would usually show it, cf.
[§B.3](B-benchmarks.md#sec-B-3)).

Each program runs pinned by `taskset` on one core (`CORE`, 0 by default). Those
of two threads (`concurrent` and `allocators`) run on `CORE` and on `CORE2`, by
default the core after `CORE`, and `concurrent` pins its two threads to the
first two processors that the process may use. The inbox of many producers
(`mpsc producers`) runs `concurrent` once more with `ADS_BENCH_PRODUCERS` set
to `PRODUCERS` (4 by default) on the cores of `MPSC_CORES`, by default `CORE`
and the `PRODUCERS` cores after it, the consumer on the first. As for the
parallel programs (`parallel`, `joins`, `greedy` and `runtime`), they run on
the cores of `PCORES` (by default only `CORE`), at 1, 2, 4, and so on threads
up to their number (and at most 128); the lines that the GAP benchmark suite
prints directly inside `parallel` are left out. With `ISOLATE=1`, the
default, each structure of each benchmark runs in a separate process
(`ISOLATE=0` runs each benchmark in one process). To
this aim, `run.sh` first obtains from the binary the labels of its structures
(`ADS_BENCH_LIST=1`), and then runs it once per label
(`ADS_BENCH_WHO=<label>`); hence no cell depends on the structures measured
before it in the same process, through the state of the heap, the caches or the
layout of the code.

We compile the benchmarks by the makefile with `-std=c++20 -O3 -march=native
-DNDEBUG -DADS_CONTRACTS=0`. On x86 it adds
`-Wa,-mbranches-within-32B-boundaries` when the assembler accepts it,
which keeps the branches off the boundaries of 32 bytes, where the
erratum JCC of Skylake slows a loop by its alignment only. These flags
are the same for ADS and for the libraries it is compared with, and
therefore a ratio should depend little on where the code falls. Finally,
`queues` keeps the memory freed in the heap of `malloc` (by `mallopt`);
otherwise a structure might pay the faults of pages that another one did
not, depending on the order of the cells.

## B.5 Reproducing a campaign {#sec-B-5}

A campaign is made of two runs of `bench/run.sh` on the same idle
machine, after the programs have been built with the competitors that
are installed:

    make bench GMP=<prefix> HASHING=<dir> ABSL=<prefix> ...
    CORE=2 RUNS=11 bench/run.sh
    CORE=2 RUNS=11 bench/run.sh
    python3 bench/tables.py results/<host>-<date>.tsv
    python3 bench/summary.py results/<run 1>.tsv results/<run 2>.tsv

The variables of `make bench` name the prefix or the sources of each
competitor. They are listed at the head of `bench/run.sh`, and the comment
before `BENCHES` in the makefile gives the benchmark to which each one adds a
competitor; a competitor whose variable is not given is left out, and its
benchmark still builds. Then `run.sh` runs the programs at the sizes of its
lines (e.g., $10^5$ and $10^6$ for the dictionaries, and from 16 to 32768 words
for the long integers), with `RUNS` runs per cell (11 by default), and writes
`results/<host>-<date>.tsv`, whose name it prints at the end. It takes
the programs from the folder `BUILD` (`build-make` by default), runs
`bignum-own` and `matrix-own` only if they were built, and renames the
benchmark of each type of the sorts as `sort <type>` (e.g., `sort
uint32`), its pattern being the case.

Two inputs come from outside the repository when they are given: the
text of the compressors is the file of `ADS_BENCH_TEXT`, repeated up to
each size (otherwise, words drawn from a Zipf law), and the road networks of
`graphs` are those of the 9th DIMACS Implementation Challenge when the folder
`ADS_DIMACS` holds them, and `bench/run.sh` fetches them into it (by default
`~/.cache/ads-dimacs`) when they are missing; otherwise the case is points of
the unit square joined to their nearest neighbors, a graph of many small
components, whose cells are named `geometric` instead of `road` (since 0.2.0;
before, they were named `road`, so that no cell of `road` of the run of
appendix B is a road network). The header of the file records which. The
visits of `graphs` start at the least node of the largest component, found
before the clock starts (since 0.2.0; before, at the tail of the first edge,
which on the geometric graph of $10^6$ nodes lay in a component of 4 nodes, so
that the cells of `road` at that size measured 4 nodes). Then
`bench/tables.py` turns a file into one Markdown table per benchmark, with a
row per structure and a column per case and size, each cell the time followed,
in parentheses, by its ratio to the first structure (the one run again as A/A),
both to 3 and 2 significant digits. It leaves out the lines of the benchmarks
named `<name>:count`, with which `graphs` records the counts that identify a
run, and it notes the tables that have no A/A row. Finally, `bench/summary.py`
turns the two files into the summary of [Table B.3](B-benchmarks.md#tab-B-3).

Two programs are not in `run.sh`, and we run them by hand in the same
conditions: `hashattack` ([§B.6.5](B-benchmarks.md#sec-B-6-5)), and `mpi`,
as `mpirun -np <P> build-make/bench-mpi [-t <threads>] [-m]` on 1, 2, 4,
and so on processes. Their lines have the same form, and they are appended
to the file of the campaign, with `taskset` on the same core for the
first one. The comparison with the code of Morin's book, by `ssets` and
`ods`, is in `run.sh`, and it needs the sources of the book patched as
[§B.6.1](B-benchmarks.md#sec-B-6-1) states and given to `make bench` as
`ODS=<dir>`.

## B.6 The comparison with Morin's code {#sec-B-6}

For the structures of [Morin 2013](Z-bibliography.md#ref-morin-cpp), ADS
has the code of the book to compare with. Several of its headers claim to
be faster than that code (in a paragraph "Where it is meant to be faster
than the ... of Morin" or "Against Morin's code"), and such reasons become
results only through a measurement. Two programs make it: `ssets`, the
experiment of exercise 9.14 of Morin's book extended to every sorted set
of the book (its tries and its B-tree included), and `ods`, which compares
the lists, the hash tables, the heaps, the sorts and the graphs. Built with
`ODS=<dir>` (`ODS_DIR` with CMake), where `<dir>` is the folder `cpp/` of
the sources of the book, each program runs every class of Morin next to
the class of ADS that realizes the same interface. Without it, they run
only ADS and the standard library. We now describe the code compared, the
cells, the outcome that we expect from the code, and where the campaign
writes its results.

### B.6.1 The code of the book {#sec-B-6-1}

We compare with the C++ sources of the repository `patmorin/ods` at its
commit `9d22c44906dda2017b2ef0c762025bee644b58aa` (8 December 2019), the
last of its history. The job `bench-ods` of the CI fetches, patches and
builds it as follows, and the campaign does the same (with the variables of
the other competitors given to `make bench` as well):

    c=9d22c44906dda2017b2ef0c762025bee644b58aa
    git -C <ods> fetch --depth 1 origin $c && git -C <ods> checkout $c
    patch -d <ods>/cpp -p1 < bench/ods.patch
    make bench ODS=<ods>/cpp

The file `bench/ods.patch` mends the defects that the runs meet, i.e.,
those that make a cell crash, answer wrongly or fail to compile, and
nothing else; hence the times should remain those of the code of the book.
Two of them concern the sorted sets that `ssets` already ran. First, (i)
the constructor of `ScapegoatTree` leaves the bound $q$ uninitialized, and
a tree may then rebuild at random or climb past its root; moreover, its
`remove()` of the last key rebuilds the empty tree, reading the parent of
a null root. Second, (ii) `SkiplistSSet` frees with `delete` the nodes that
it allocates with `malloc`, and once a removal has emptied the list, its
`clear()` (as that of `SkiplistList`) zeroes $h = -1$ links of the sentinel,
i.e., it calls `memset()` with a negative size. Three defects concern the
tries. In fact, (iii) `BinaryTrie::remove()` reads the links of the leaf
after it frees it, and it resets each jump pointer above the cut that
pointed to the leaf to the neighbor on the wrong side; a later successor
search may then return a wrong key. Also, (iv) `XFastTrie::remove()` does
the same, and it removes from the tables of the prefixes the key $w - i$ in
place of the prefix of the node it deletes, so that a later search may
follow a pointer to a freed node. Besides, (v) both tries return an
uninitialized value for a key with no successor.

Two more concern the external memory: (vi) `BlockStore::placeBlock()` takes a
free index one past the top of its stack, and does not store the block there.
In turn, (vii) the B-tree leaves its count of keys and the keys of a new node
uninitialized. A root with no key may then not give way to its child, and
`size()` may not find the end of a node, which it takes at the first null key.
The B-tree also merges a node with a sibling of $B$ keys, where the text of the
book borrows from it. The merge is not a fault of the answers, but we patch it
to borrow, as `BlockBTree` does, so that both trees run the algorithm of the
text. The last three concern `Algorithms.h` and the headers: (viii) `bfs()` and
`dfs()` leave their marks uninitialized, and (ix) `array::copyOfRange()` copies
the first $j - i$ items in place of those from $i$, whence `mergeSort()` sorts
two copies of the first half of its array. Finally, (x) `Algorithms.h` uses
`ArrayStack` and `BinaryHeap` without including them, `LinearHashTable.h` puts
`using namespace std` at the global scope of the unit that includes it, and the
`BDeque` of `SEList.h` calls `size()` of its base without `this->`, which a
compiler of C++20 does not accept. The `@file` comment of `bench/ods.cpp`
describes each patch. We remark that the leaks of the code (e.g., the blocks of
`RootishArrayStack` and the treaps of the y-fast trie) are left as they are,
since they change neither an answer nor the work timed in a cell.

### B.6.2 The cells {#sec-B-6-2}

Keys are distinct random integers of 31 bits, since the classes of Morin hold
`int`, and some of them mark an empty place by `INT_MIN` or by 0. The classes
of ADS hold the same keys (its maps with a value of 4 bytes). A class of Morin
is held by a `std::unique_ptr`, since his classes cannot be copied safely, and
it is called through the pointer, as a program that uses it would usually do.
Its virtual `add()` and `remove()` (in `ArrayStack`, `ArrayDeque`,
`DualArrayDeque`, `RootishArrayStack`, `DLList` and `ArrayQueue`) then cost an
indirect call, which we count as part of the code compared.

After each run, and out of the clock, a program compares what the run left
with what the same operations leave in the standard library. Thus it
checks the items and their order for the lists, the size for the tables,
the order of the minima removed for the heaps and the sorted keys for the
sorts. For the sorted sets it checks the answers of the searches, and for
the graphs the nodes reached by the visits of ADS (those of Morin return
no result). A cell whose check fails in any run prints $-1$, by `checked(
prepare , work , check , r , ops )` of `bench/Bench.h`, and fails the job
of the CI.

In `ssets` the cases are those of the exercise. These are $n$ insertions in
random and in increasing order, $n$ searches of present keys, $n$ searches
of the least key not smaller than an absent one, and the removal of all
the keys in random, increasing and decreasing order. Both binary search
trees, with no balance, would take $\Theta( n^2 )$ time in the cases in
order, and run the other four only. The B-trees have nodes of about the
same size, at most 31 keys in `BTree` (minimum degree $t = 16$) and in
`BlockBTree` ($B = 16$), and at most 32 in the `BTree` of Morin (his
$b = 32$, which his constructor makes 33).

In `ods`, the part `lists` makes $n$ additions at the back and at the
front of an empty list, $n$ removals from the back and from the front of a
list of $n$, gets and sets at random ranks, and additions and removals at
random ranks. Each list runs those cases that its interface has in time
$o( n )$ amortized (the stacks have none at the front, and `ArrayQueue`
and `SLList` only those at the ends). A get or a set is one of $n$
operations, or of $\min( n , 1024 )$ where it takes linear time, i.e., in
`DLList`, `List` and the two `SEList`s (whose blocks have $b + 1 = 64$
places). An addition or a removal at a random rank is one of $\min( n ,
1024 )$. Part `hash` makes $n$ insertions into an empty table, $n$
searches of present keys and $n$ of absent ones, and $n$ removals in
random order. Part `heaps` makes $n$ insertions into an empty heap, $n$
removals of the minimum, and $n$ operations of the hold model (the minimum
removed and inserted again with a random increment below $2^{20}$). Part
`sort` sorts $n$ keys of 31 bits and $n$ keys below $n$, the counting sorts
the latter only. Last, part `graphs` inserts $8 n$ distinct random edges
into a directed graph of $n$ nodes, queries $8 n$ edges (half of them
present), and visits the graph in breadth and in depth from the node 0,
each visit timed per node and edge.

Then `bench/run.sh` runs `ssets` and `ods` at $10^5$ and $10^6$ keys. Yet,
the lists run at $10^4$ and $10^5$ items, since their cases at random ranks
take linear time, and the graphs at $10^3$ and $10^4$ nodes, since their
adjacency matrices take $n^2$ places. Like the other programs but
`hashattack` and `ssets`, `ods` runs its first structure twice, the second
time as A/A ([§B.3](B-benchmarks.md#sec-B-3)).

### B.6.3 The outcome expected {#sec-B-6-3}

We read the code of each class of Morin and of its counterpart in ADS. [Table
B.2](B-benchmarks.md#tab-B-2) gives, for each pair, the outcome that we expect
from the campaign and its reason, i.e., the difference of work that should
decide the comparison when the asymptotic costs are the same. Most reasons are
of three kinds. One is the allocations, e.g., a call of the allocator per item
or per level against a pool, a buffer or memory moved. Another is the layout,
i.e., the lines of the cache that a step touches. The third is the work of an
access (a division, a square root or an indirect call, against a mask, a
comparison or a direct call). Two of them can be counted exactly, as follows.

<span id="lem-B-1"></span>**Lemma B.1.** *On an array of $n \ge 1$ items,
the `mergeSort()` of `Algorithms.h` makes $4 ( n - 1 )$ allocations, of
which $2 ( n - 1 )$ are arrays holding at most $n \lceil \log_2 n \rceil$
items in total, while the `mergeSort()` of ADS makes one allocation, a
buffer of $n$ items.*

*Proof.* A call on an array of one item returns at once. A call on an
array of $\ell \ge 2$ items constructs two empty arrays (two allocations of
`new T[ 0 ]`), and fills them by `copyOfRange()`, which allocates the two
halves, of $\lfloor \ell / 2 \rfloor$ and $\lceil \ell / 2 \rceil$ items;
hence it makes four allocations. The calls form a binary tree whose $n$
leaves are the calls on one item, and whose internal nodes have two
children each. Hence there are $n - 1$ calls of the second kind, and $4 ( n -
1 )$ allocations. The halves made at one depth of the tree are
disjoint parts of the array, and hold at most $n$ items. Since the length
at depth $k$ is at most $\lceil n / 2^k \rceil$, the internal calls lie at
the depths below $\lceil \log_2 n \rceil$, which bounds the total by $n
\lceil \log_2 n \rceil$. In ADS, `mergeSort()` allocates its buffer $B$ of
$n$ items once, before its recursion, which merges between the array and
$B$ (cf. `sort/impl/MergeSort.tpp`). $\square$

<span id="lem-B-2"></span>**Lemma B.2.** *Over $n \ge 2$ insertions of
distinct keys into an empty table, the resizes of the `ChainedHashTable`
of Morin allocate fewer than $4 n + \log_2 n$ arrays, besides the growth of
each list, and the `ChainedHashTable` of ADS with the loads 1 and $1 / 3$
allocates fewer than $3 n + \log_2 n$ cells, besides one vector per
rebuild.*

*Proof.* The table of Morin starts with 2 lists. An insertion that finds as
many keys as lists, $n' = m$, resizes it to the least power of 2 larger than
$n'$, i.e., to $2 m$ lists, and a resize to $m$ lists allocates the table and
one array of one place for each of its lists, $m + 1$ arrays in all. The sizes
after the resizes are therefore $4 , 8 , \ldots , M$, where the last resize
happened with $M / 2 \le n$ keys, and therefore the arrays allocated number
$\sum ( m + 1 ) = 2 M - 4 + \log_2 M - 1 \le 4 n - 4 + \log_2 n$. The table of
ADS starts with 2 lists too. Each insertion allocates the cell of its pair, and
one that leaves $m + 1$ keys on $m$ lists rebuilds the table on $2 m$ lists,
re-inserting each of the $m + 1$ pairs into a new cell (cf.
`ChainedHashTable.tpp`). These rebuilds happen at $m = 2 , 4 , \ldots , M'$
with $M' + 1 \le n$, and they allocate $\sum ( m + 1 ) = 2 M' - 2 + \log_2 M' <
2 n + \log_2 n - 2$ cells, to which the $n$ cells of the insertions add.
$\square$

Thus both tables allocate $\Theta( n )$ times over $n$ insertions, and we
expect them to tie on the insertions, possibly with an edge to the table of
ADS, which allocates somewhat less. A rebuild that relinked the cells,
instead of copying them, would save the $2 n$ cells of the rebuilds of
ADS. However, it would leave in each list an order of the keys other than
the one that the tests of chapter 7 fix; we leave it to the campaign to
show whether the difference matters at all. By [Lemma
B.1](B-benchmarks.md#lem-B-1), instead, the `mergeSort()` of the book makes
about four calls of the allocator per item, where that of ADS makes one in
all, and the difference should be rather clear there.

We expect ADS to be slower where its structure does more than the book
requires, by design. For instance, `OpenHashTable` chooses its probing at run
time and keeps in each place a key, a value and a state, where
`LinearHashTable` keeps the key alone in an array of `int`. Similarly,
`BlockBTree` copies a block at each read and at each write, which is how it
counts the I/Os of the model of [§23.1](23-external.md#sec-23-1), while the
B-tree of Morin keeps pointers to its nodes in its store. ADS uses
`FlatHashTable` ([§7.6](07-dictionary.md#sec-7-6)) where the speed of a
table "counts", and we also compare it with `LinearHashTable`; its B-tree of
the main memory is `BTree`. As for the hashing, the tabulation of Morin
reads 4 tables for his keys of 32 bits, and `TabulationHash` reads 4 of its
8 tables for a key below $2^{32}$ (cf. [§7.3.4](07-dictionary.md#sec-7-3-4));
the two should therefore cost about the same.

<span id="tab-B-2"></span>**Table B.2.** The pairs of `ssets` and `ods`:
the class of ADS, the class of Morin of the same interface, the outcome
that we expect for ADS (faster, slower, or a tie within the A/A noise),
which only the campaign can confirm, and its reason, from the code of both;
the measured ratios go in the tables of the chapters named in
[§B.6.4](B-benchmarks.md#sec-B-6-4).

| ADS | Morin | Expected for ADS | Reason |
|------|-------|------|--------|
| `ArraySequence` | `ArrayStack` | likely faster at the back and at random ranks, probably a tie on gets | shifts by `memmove()` and growth by moving, where his copies item by item through a virtual `add()`; a shrink at a quarter, his at a third |
| `ArraySequence` | `FastArrayStack` | likely faster at the back, probably a tie elsewhere | both shift by `memmove()` (his `std::copy()`), but his `add()` and `remove()` are virtual |
| `RingDeque` | `ArrayQueue`, `ArrayDeque` | likely faster | a rank reduced by a mask, his by `%`, a division, at every access; a growth by `memcpy()`; no shrink |
| `DualArrayDeque` | `DualArrayDeque` | likely faster | stacks on `std::vector`, shifted by `memmove()` and balanced in place, his `ArrayStack`s copied item by item |
| `RootishArrayStack` | `RootishArrayStack` | likely faster on shifts and growth, probably a tie on gets | his shift costs two square roots per item moved (a `get()` and a `set()`); blocks of raw memory, his built by `new T[]` |
| `SEList` | `SEList` | likely faster at the ends, probably a tie at random ranks | blocks of raw places, a rank reduced by a comparison, his by `%`; no spread or gather at the ends; the walk dominates in the middle |
| `SkipListSequence` | `SkiplistList` | likely faster | a link and its width in one line, his node three blocks; levels from `SplitMix64`, his from `rand()` |
| `SinglyList` | `SLList` | likely faster | cells from a pool, his a `new` and a `delete` each |
| `List` | `DLList` | likely faster at the ends, probably a tie at random ranks | cells from a pool, next to each other; the walk dominates in the middle |
| `ChainedHashTable` | `ChainedHashTable` | probably a tie | [Lemma B.2](B-benchmarks.md#lem-B-2); his lists are arrays of `int`, those of ADS linked cells of pairs |
| `OpenHashTable` | `LinearHashTable` | likely slower on searches | the probing chosen at run time, places of a key, a value and a state, his of an `int` |
| `FlatHashTable` | `LinearHashTable` | likely faster | fingerprints of 15 places compared at once, about one line per search |
| `SkipList` | `SkiplistSSet` | likely faster | levels from `SplitMix64`, his from `rand()`; $\ell$ links per node, his $\ell + 1$; no comparison repeated across the levels |
| `ScapegoatTree` | `ScapegoatTree1` | likely faster | two links per node, the depth tested against a table of powers, each size counted once |
| `Treap` | `Treap1` | likely faster | priorities from `SplitMix64`; rotations on the way back up, with no link to the parent |
| `LeftLeaningRedBlackTree` | `RedBlackTree1` | likely faster | the color in a byte; nil a null pointer, his a sentinel node read at each test |
| `BinarySearchTree` | `BinarySearchTree1` | probably a tie | the same tree with no balance |
| `BinaryTrie` | `BinaryTrie1` | likely faster | nodes from a pool, made one after another next to each other |
| `XFastTrie` | `XFastTrie1` | likely faster | tables of fingerprints, his `LinearHashTable` of pairs compared whole |
| `YFastTrie` | `YFastTrie` | likely faster | the x-fast trie above; the coin from `SplitMix64`, his from `rand()` |
| `BTree` | `BTree` | likely faster | his nodes reached through the store (a pointer read from an `ArrayStack` per step), their keys and children in two arrays of their own, a null key tested at each step of the binary search |
| `BlockBTree` | `BTree` | likely slower | a block copied at each read and write, to count the I/Os |
| `DaryHeap` ($D = 2$, $4$) | `BinaryHeap` | likely faster | a hole moved, one write per level, his a swap; no shrink; for $D = 4$ half the levels |
| `MeldableHeap` | `MeldableHeap1` | likely faster | the merge a loop, his a recursion; 64 coins per word of `SplitMix64`, his a `rand()` per coin |
| `mergeSort()` | `mergeSort()` | likely faster | [Lemma B.1](B-benchmarks.md#lem-B-1) |
| `quickSort()` | `quickSort()` | probably a tie | one partition per level in both (his three-way around a random pivot) |
| `heapsort()` | `heapSort()` | probably a tie | the binary heap in place in both (his then reversed) |
| `countingSort()` | `countingSort()` | probably a tie | the same two passes over the keys and the counts |
| `radixSort()` | `radixSort()` | likely faster | the bytes where all keys agree skipped, one buffer; his four passes, two arrays allocated by each |
| `ListGraph`, `MatrixGraph` | `AdjacencyLists`, `AdjacencyMatrix` | likely faster on visits, probably a tie on queries | his visits copy the neighbors of each node into a new `ArrayStack`; a query scans a list, or reads a place, in both |

### B.6.4 The tables and the figures {#sec-B-6-4}

The measured ratios go in the chapters of the structures, one table per part.
These are [Table 2.4](02-sequence.md#tab-2-4) for the lists (with the deques of
chapter 4), [Table 7.5](07-dictionary.md#tab-7-5) for the hash tables, [Table
8.11](08-tree.md#tab-8-11) for the sorted sets (with the tries of chapter 7 and
the B-tree of chapter 23), [Table 9.2](09-priority.md#tab-9-2) for the heaps,
[Table 12.6](12-sort.md#tab-12-6) for the sorts and [Table
14.5](14-graph.md#tab-14-5) for the graphs. In each of them a row is a pair of
Table B.2 and a column a case. A cell is the ratio of the time of Morin to that
of ADS (above 1 when ADS is faster), given as the range over the sizes of the
campaign. A dash marks a case that the pair does not run, and the other cells
are empty until the campaign, whose files `bench/ods_report.py` turns into
these tables as they are written:

    python3 bench/ods_report.py results/<run 1>.tsv results/<run 2>.tsv \
            --figures manual/figures

Each cell is the mean of the runs, and a cell marked $-1$ in any run is
left empty. With `--figures` the script also draws, for each pair, the
figure `manual/figures/ods-<ADS>-<Morin>.svg` (and `.pdf`), with a panel
per case and the time per operation against $n$ on logarithmic axes. ADS
is drawn in the primary violet of the figures of the manual and Morin in
the complementary ochre, and the campaign adds these figures to the
chapters next to their tables. Finally, `bench/summary.py` takes the pairs
of the script as rows of its summary, against the library "Morin" (the
faster of his classes where two of them face one class of ADS), and the
comparison thus enters the summary of the campaign as well
([§B.7](B-benchmarks.md#sec-B-7)).

### B.6.5 The attack on the hash tables {#sec-B-6-5}

The program `hashattack` is the experiment of exercise 5.11 of Morin's book:
$n$ integer keys chosen so that a hash table puts most of them in one place,
against $n$ random keys. It searches them in `std::unordered_map`, whose hash
of an integer is the integer itself (in libstdc++ and libc++, not in the
library of MSVC, which hashes it by FNV-1a) taken modulo a prime number $P$ of
buckets; hence the multiples of $P$ collide after `reserve( n )`. Then it
searches them in `ChainedHashTable` and `OpenHashTable` with `std::hash` on
$2^d$ places, where the multiples of $2^{20}$ collide while $2^d \le 2^{20}$
(as at the default sizes). Finally, it searches them in the same two tables
with the multiplicative and the tabulation hashing of [Morin 2013, §5.1.1 and
§5.2.3](Z-bibliography.md#ref-morin-cpp). With these two libraries, this attack
makes each search in the first two kinds of tables cost $\Theta( n )$, and
therefore the cells of the case `find-attack` should grow linearly with $n$ (at
the sizes 1000, 4000 and 16000 by default). In the randomized tables, instead,
a search should stay at $O( 1 )$ expected, as in the case `find-random`. We
expect the campaign to confirm the shape of this growth, which the chapter of
the dictionaries reports.

## B.7 Where the numbers go {#sec-B-7}

The numbers of the campaign enter the manual in two forms. One is the summary
that `bench/summary.py` writes from the two files of a campaign, with the
structure of [Table B.3](B-benchmarks.md#tab-B-3) and one row per pair of a
structure of ADS and a library in the list `PAIRS` of the script, as an HTML
table. To `PAIRS` the script adds, for each algorithm of `parallel` and each
number of threads, the pool of ADS against the parallel libraries, against the
same algorithm of ADS on the executors of FastFlow, OpenMP and oneTBB, and
against the sequential algorithm. A pair may also name a case, and it is
then a row of its own, `<benchmark>: <case>`, over the cells of the cases that
begin with it: UltraLogLog against the HyperLogLog of DataSketches has three,
the build, the estimate (its martingale estimate against the HIP estimate of
DataSketches, both kept by the insertions) and the merge, since the ratios of
the three may move in opposite directions. A cell enters the summary only if
both runs
measured it with a positive time; hence a result marked $-1$ as wrong
([§B.2](B-benchmarks.md#sec-B-2)) is left out of the summary. Within `PAIRS` a
structure meets the structures of a library that take about its space: the
compact directories of rank and select (about 3% of the bits) and
`TinyRankSelect` (about 1%) meet the flat directory of pasta and
`rank_support_v5` of sdsl-lite, not the inventories of sux and of sdsl-lite,
which take 50% to 75% more bits; each fixed width of `DirectAccessCodes` meets
the `dac_vector` of sdsl-lite of the same width, and its default, whose widths
come from a dynamic program, meets the widths of 4 and 8 bits, the nearest in
space, since sdsl-lite 3 has no `dac_vector_dp`. Its rows go in
this appendix, and those of the structures of a chapter also go in the section
of that chapter that Table B.1 names. The other is the table of a single
benchmark, which `bench/tables.py` writes from one file, with one row per
structure and one column per case and size. In it each cell is the time in
nanoseconds per operation (or per item, per byte or per arc, as the program
states), followed by its ratio to the first structure, and the caption gives
the A/A noise of the table and the file of results it comes from.

In both, the measured values are filled in from the files of the campaign,
`results/<host>-<date>.tsv`, as `results/README.md` does for its summary,
whose values come from `results/dantzig-20261226-1819.tsv`, a run of
`bench/run.sh` on an AMD EPYC 9654 whose A/A noise is 1.9% at the 90th
percentile of the cells, which `results/README.md` tabulates together with
the libraries compared and the conditions of the machine (the file
`fenchel-20261122-0228.tsv` holds the run of November on another EPYC
9654, and the files `frangioni-20261019-*.tsv` an earlier campaign on the
sorts, the dictionaries, the priority queues, the sequences and the long
integers). No number of this manual is taken from elsewhere.

<span id="tab-B-3"></span>**Table B.3.** The structure of the summary of
a campaign, as `bench/summary.py` writes it: for each benchmark and each
structure of ADS, the library it is compared with, the number of cells
(cases times sizes) where both were measured, and the median and the
range over those cells of the time of the library divided by that of ADS
(above 1 when ADS is faster), each cell the mean of the two runs; when a
library has more than one candidate, a cell takes the fastest of them.
The rows shown are examples of the list `PAIRS`, and the values are those
of the campaign files.

| Benchmark | ADS | Against | Cells | Median | Range |
|---|---|---|---|---|---|
| `sort uint32` | `ADS::sort` | std | | | |
| | | Boost | | | |
| `dictionaries` | `ADS::FlatHashTable` | std | | | |
| | | Boost | | | |
| `priority` | `ADS::DaryHeap d=4` | std | | | |

In its header, the summary gives the machine, the core, the compiler, the
runs per cell, and the load at the start of the first run and at the end
of the second (since 0.2.0, a file cut before its end, e.g., by the
timeout of the campaign, has no load at the end, which the summary says,
and its cells are summarized all the same; before, the summary stopped on
it). It also gives the A/A noise across the two runs (its
median, its 90th percentile and its largest value over all the cells);
thus one reads each ratio against the noise of the campaign that
produced it.

With `--crossover`, `bench/summary.py` writes instead one table per problem
of `reopt`, kind of change and size: a row per $k$ with the time of a round
of each structure of ADS and of the fastest other library, the ratios of the
solves from scratch to `ADS reopt`, and the share of its queries by outcome,
followed by the least $k$ at which `ADS reopt` is no faster than the
scratch of ADS and than the library. The size at which the policy stops
repairing (the rows `scratch by size`) can thus be read next to the size at
which a repair stops paying, which is what a campaign on an idle machine
should settle for each algorithm. The recompute policy itself is measured
without a clock (since 0.2.0): each observer gives the work of its last
query and of all of them in the unit of its policy (`work()` and
`totalWork()`, [§14.13.4](14-graph.md#sec-14-13-4)), and an observer with a
policy that never abandons, attached to the same graph, gives the work $r$
of the repair of each round, hence the oracle $\min( r , \ell )$ of
[Theorem 14.6](14-graph.md#thm-14-6). The ratio of the work of a policy to
that of the oracle, summed over the rounds of a size $k$ and at its worst
round, depends on no machine, and may thus be measured on a busy one.

The structures of the concurrent and parallel chapters are also drawn, since
their ranking may change with the threads. `bench/plots.py` reads the files of
a campaign and, for each entry of its list `PLOTS` (the ordered map, the hash
tables, the inbox, the sparse products, the visit in breadth, the suffix array
and UltraLogLog), draws one figure with a panel per case, the time per
operation against the threads (or against the size, for the programs that do
not vary the threads) on logarithmic axes, ADS in the primary violet of the
figures and the competitors in its complementary ochre and in grays, as
`manual/figures/bench-<name>.svg` and `.pdf`. It also writes, per entry, the
ratio of the time of the fastest competitor to that of ADS at the largest
number of threads of each panel, which fills the tables of the sections that
the entries name ([Table 10.4](10-set.md#tab-10-4), [Table
24.3](24-concurrent.md#tab-24-3), [Table 24.4](24-concurrent.md#tab-24-4),
[Table 24.7](24-concurrent.md#tab-24-7), [Table
25.4](25-parallel.md#tab-25-4) and [Table 25.5](25-parallel.md#tab-25-5));
these tables are empty until the campaign, and the figures enter the sections
with its numbers.
