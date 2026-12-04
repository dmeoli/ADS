# Changelog

All notable changes to this project will be documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.0.0/),
and this project adheres to [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

## [Unreleased]

### Added

- the quotient filters of Pandey et al.: `CountingQuotientFilter`, a
  dynamic filter that counts the copies of its keys in the slots of their
  runs, on the table of the rank-and-select quotient filter (`QuotientTable`,
  blocks of 64 slots with their bits occupied and end and an offset), with
  insertions and removals of any number of copies, a removal of more copies
  than counted refused, `merge()` and `resize()` with the same fingerprints;
  `VectorQuotientFilter`, of fingerprints of 8 or 16 bits in blocks of one
  line whose quotients are written in unary in a word or two, two blocks per
  key by the power of two choices, the slots of a block compared at once by
  the vectors of Highway (the kernel `firstEqualIn()` of `SimdInline.h`)
  before the select of the bucket; the dynamic range filter `MementoFilter`
  of Eslami and Dayan, the prefixes of the keys hashed into the same table
  and their mementos in keepsake boxes, with a bound on the false positives
  of the ranges of up to $2^r$ keys that holds whatever the keys and the
  queries, insertions, removals and `resize()`; the tests
  `hashing.counting-quotient-filter`, `hashing.vector-quotient-filter` and
  `hashing.memento-filter` and their persistence, the cells of the three in
  `bench/hashing.cpp` against the filters of their authors (cqf, vqf and
  Memento_Filter, each built in a unit of its own from the sources given by
  HASHING), the job `bench-hashing` of the CI, which builds those cells by
  the makefile with the three filters of their authors at fixed commits and
  checks that their rows are there, and the parts of sections 10.9 and 10.11
  of the manual on them (Lemmas 10.20, 10.21 and 10.26), which say that
  none of the three has been faster than the filter of its authors in the
  measurements made so far
- `LZBicriteria.h`, the bicriteria parse of LZ77 of Farruggia, Ferragina,
  Frangioni and Venturini, which finds among the parses into copies and runs
  of literals the one of least decompression time within a bound on the size
  of a byte-oriented code (or the one of least size within a bound on the
  time), in a model of the costs of a phrase that charges its bytes and the
  class of its distance, by the cutting planes on the Lagrangian relaxation
  of the bound and the path swap of the two paths that they end with, the
  parse reported with a lower bound and the additive gap that the swap
  proves; the copies come from the longest previous factors of the suffix
  array and from the sources nearest in its order, `lzBicriteriaEncode()`
  writes the code with the variable-byte code of `IntegerCodes.h`, and
  `lzBicriteriaDecode()` decodes it by blocks of 16 bytes into a buffer of
  the caller, so that the benchmark `compression` times it against
  `LZ4_decompress_safe` and `ZSTD_decompressDCtx` at the size of their
  code; the test `engineered_succinct.lz-bicriteria`, the job
  `bench-compression` of the CI, which runs those cells once on a small
  size with LZ4 and Zstandard of the runner, and section 21.9 of the manual
  (Algorithm 21.23, Lemmas 21.13 and 21.14 and Theorem 21.4)
- `WorkingSetHeap`, the heap of the ids [ 0 , n ) with the working-set
  bound of Haeupler, Hladik, Rozhon, Tarjan and Tetek (FOCS 2024), whose
  `push()` and `decrease()` take O(1) amortized time and whose `pop()` of an
  item takes the logarithm of the number of the insertions made since its
  own, on at most 5 inner type-1 rank-pairing heaps sharing one vector of
  nodes, found by the numbers of the insertions in place of a union-find,
  with the interface and the events of `IndexedDaryHeap`, and
  `universalDijkstra()`, the algorithm of Dijkstra on it, universally optimal
  in time; the tests `heaps.working-set-heap`, `heaps.working-set-bound`
  (the comparisons per round against the 4-ary heap and the pairing heap),
  `engineered_graph.working-set-dijkstra` and
  `engineered_emitters.emit-working-set-heap`, the row of the heap and the
  graphs `fan` and `comb` of small working sets in the benchmark `dijkstra`
  of `bench/graphs.cpp`, the benchmark `wsbound` of the comparisons of the
  heaps against the bound, both run once on a small size by the job `bench`
  of the CI, which fails when the heaps disagree, and section 9.13 of the
  manual (Algorithm 9.6, Lemmas 9.22 and 9.23, Theorem 9.5), which moves the
  later sections of chapter 9, with its part of section 14.8.1
- the row `h=2` of the benchmark of the directly addressable codes, at most
  2 levels, which on its integers takes 10.3 to 10.4 bits each, against 9.4
  of the default of 3 levels and 10.1 of the levels of 8 bits
- the events of `Modification.h` from the mutators of `RadixHeap`,
  `DialQueue` and `BucketQueue` (an item inserted or erased with its keys,
  the queue emptied), of `DisjointSets` (the link of a root under another,
  as a change of the new attribute `mod::Parent`), of `LinkCutTree` (the
  nodes, their values and the edges of the forest without its roots), of
  `BTree`, `DenseHashMap` and `PointerTable` (by key, as `JoinTree`), and,
  in overloads that take an observer, the improvements of the incumbent of
  `bbTsp()`, `maxWeightClique()` and `knapsackBB()`, each structure taking
  its subject policy as the last parameter of its type, `NoObservers` by
  default, with which its code is that of the structure before the events;
  `BTree::clear()`, which the tree lacked; the tests
  `engineered_emitters.emit-queues*`, `engineered_emitters_forest` and
  `engineered_emitters_dict`, the functions of these structures in the check
  of zero cost of `bench/zerocost_asm.cpp`, and section 1.15.5 of the manual
  (Table 1.9, Lemmas 1.24 to 1.26)
- the capabilities of the incremental searches on structures of the
  library: `extract( theta , out )` of `IndexedDaryHeap`, `RadixHeap`,
  `DialQueue` and `BucketQueue` (`batch_extract`), `rebase( k )` of
  `RadixHeap` and `DialQueue` (`monotone_extract`), with `peekKey()` of
  `DialQueue`, `rekey( f )` of `IndexedDaryHeap` (`rekeyable`), which sends
  `Rebuilt`, `TableHeap`, the queue of the LaB-PQ that reads its keys from a
  table and observes an `ObservableArray` (`observes_values`), and the
  opt-in `nonmonotone_values` of `ConcurrentCuckooTable`, whose lookups read
  each value whole under the version of its region; the tests
  `engineered_capabilities.cap-extract`, `cap-rebase`, `cap-rekey`,
  `cap-tableheap` and `cap-nonmonotone`
- `PointerTable` takes its places through its policy, `WithPlaces< L , P
  >` for the places `L` and the subject policy `P`: `WidePlaces`, the
  default, the places of 16 bytes of before, or `IndexPlaces< S >`, places
  of 8 bytes that keep the high 32 bits of the hash and the index of the
  object in a store `S` given to the constructor (`S::at()` and
  `S::index()`), half the memory for at most 2^32 - 1 objects; and on an
  allocator that declares `is_zeroed`, as the new `ZeroPageAllocator` of
  `HugePageAllocator.h` (blocks of `std::calloc()`, the large ones aligned
  to a huge page), the table and its growths write no 0 over the places;
  either option takes the places of ADS also with `ADS_WITH_BOOST`, whose
  places stay those of the default
- `bwt()` and `detail::SentinelSuffixArray` take the length `wideFrom`
  from which their suffix array is of entries of 64 bits, by default
  `bwtWideFrom` = 2^31 - 1, so that the path of 64 bits runs, and is
  tested against that of 32 bits, on short texts
- `ADS_SIMD_SCALAR`, 0 by default, which set to 1 with `ADS_WITH_HIGHWAY`
  turns off every vector branch of the headers (the kernels of `Simd.h`
  and of `SimdInline.h`, the matching of the hash tables, the filter of
  the searches of strings, the sort of Highway, the packing of the
  integers), so that one build on Highway tests the scalar code too; the
  branches are taken on `ADS_SIMD`, which `Simd.h` defines, and
  `ADS_FLAT_SIMD`, `ADS_SEARCH_SIMD` and `ADS_VECTOR_SORT` take it as their
  default, while `ADS_BP_SCALAR` and the three, when given, keep their
  meaning
- `ADS_TEST_CONTRACTS`, the level of the contracts at which CMake and the
  makefile build the tests, 3 by default; below 3 the tests pass with the
  checks of the contracts themselves (`CHECK_THROWS` of a
  `contract_violation`, the audits and the counts kept for them) left out
- the pseudocode of the operations of `SequenceStack`, of the updates of
  `HashedTreap`, `ParentTree` and `MaterializedAggregate` and of the
  dispatch of `queue_deleteMin`, and, in chapters 1 to 13 and appendix A
  of the manual, the lemmas of the headers that had none (among them
  `CursorTree`, the dictionaries of chapter 7, `LinkedHashSet`,
  `BlockedBloomFilter`, `CuckooFilter`, `IndexedHeapPair`,
  `SequenceRange`, the prefetch, `ArenaResource` and `PmrResource`) and
  the pseudocodes of the headers that no chapter included
- `Biconnectivity.h`, the blocks, the cut nodes, the bridges, the
  2-edge-connected components and the block-cut tree of an unoriented graph
  (`biconnectedComponents()`, `twoEdgeConnectedComponents()`,
  `blockCutTree()` and the result `BiconnectedComponents`), by one visit in
  depth of Hopcroft and Tarjan on an explicit stack and with no stack of
  edges, the block of each edge read from the block of its deeper end; and
  `ParallelBiconnectivity.h`, the same results on an executor by FAST-BCC of
  Dong, Wang, Gu and Sun, on the spanning forest of the links of Afforest,
  rooted by the tour of Euler ranked by a sparse ruling set; the tests
  `engineered_biconnectivity`, against the definitions by brute force, the
  sequential visit and Boost.Graph, the benchmark `bcc` of `graphs` against
  `biconnected_components()` of Boost.Graph and of `parallel` (with the
  graphs written for the Tarjan-Vishkin of GBBS under `ADS_BCC_DUMP`), and
  section 14.5.6 of the manual (Algorithm 14.12, Lemmas 14.16 to 14.18) and
  part of section 25.9 (Algorithm 25.24, Lemmas 25.18 and 25.19)
- FAST-BCC of its authors (ucrparlay/FAST-BCC) in the case `bcc` of
  `bench-parallel`, on the same graphs and threads as
  `biconnectedComponents()`, with `FASTBCC=<dir>` of the makefile and
  `bench/run.sh` (`ADS_FASTBCC` of CMake): the unit
  `bench/fastbcc_authors.cpp`, compiled with the flags of its makefile and
  its own ParlayLib renamed (`bench/FastBccCompetitor.h`), times the call
  that its authors time, on the workers of that ParlayLib, and its result
  is checked out of the time by its counts of the blocks and of the cut
  nodes against those of ADS; the cell is left out when the variable is
  not given, and appendix B of the manual describes it
- `ADS_WITH_LIBSAIS`, an option of CMake (off by default, with
  `cmake/ADSLibsais.cmake` and the target `ADS::Libsais` found again by
  `find_package(ADS)`) and of the makefile (`ADS_WITH_LIBSAIS=1` with
  `LIBSAIS=<prefix>`), under which `bwt()` of `BurrowsWheeler.h` is
  `libsais_bwt()` of libsais, or `libsais64_bwt()` from `wideFrom` bytes on,
  which writes the column during the last induction instead of reading the
  text after it, with the same result and the same interface, and
  `ADS_BWT_LIBSAIS` defined to 0 keeps the code of ADS, as the benchmarks
  do; the job vectors of the CI builds libsais and runs the tests of the
  transform and of the FM-index on it, and section 21.10 and appendix C.21
  of the manual describe it (the sections on Python and on where the
  examples run renumbered C.22 and C.23)
- `suffixDoublingThreads` of `ParallelText.h`, the threads (16) from which
  `suffixArray( ex , T )` sorts by the prefix doubling, below which it is
  the sequential SA-IS; the row `ADS::suffixArray doubling OpenMP` of the
  battery `sa` of `bench/parallel.cpp`, the doubling alone at every number
  of threads, so that the threshold can be checked; the case of a pool of
  16 threads in `engineered_parallel.parallel-suffix-array`
- `PASTA=<dir>` of the makefile (listed by `bench/run.sh`), which takes the bit
  vectors of pasta for `bench-succinct` from their sources (its
  `bit_vector`, its `utils` and tlx cloned in `<dir>`) before any copy
  installed in `OPT`, the variable of the bit vectors of pasta inside the
  sources of ConsensusRecSplit, for `bench-hashing`, renamed `CONSPASTA`;
  the cell `ADS::DirectAccessCodes b=4` of `bench-succinct`, the fixed width
  of `sdsl::dac_vector<4>`; and the job `bench-succinct` of the CI, which
  builds the benchmark by the makefile on sdsl-lite, sux and pasta at fixed
  commits, runs it once on a small size and checks that the rows that
  `bench/summary.py` pairs are there; appendix B of the manual describes
  them
- `ConcurrentFlatTable::Inserter`, a session of insertions of one thread
  that enters the critical section of the table once, when it is made,
  and leaves it once, when it is destroyed, adding its pairs to the
  counter of the thread in the same read-modify-write and once per period
  of the table in between, so that each of its insertions costs its probe
  and one compare-and-swap, as in the phase-concurrent table of Shun and
  Blelloch, while lookups, insertions and other sessions run at once; it
  leaves, grows the table and enters again when its pairs pass half the
  places or a probe is crowded, and a thread that holds one holds no other
  session of the table, waits for no other thread and calls no other
  insertion of the table; the test
  `engineered.concurrent-flat-table-inserter`, and section 24.8 and the
  theory page of the concurrent structures
- the case `hash` of `bench/parallel.cpp` runs
  `boost::concurrent_flat_map` (when the headers of Boost have it) and the
  map and the set of `ConcurrentFlatTable` inserting through an
  `Inserter` per block of the pool (`ADS::ConcurrentFlatTable (Inserter)`
  and `(keys only, Inserter)`), each paired in `bench/summary.py` with the
  tables of ParlayLib, Boost and growt, and the job `bench-parallel` of
  the CI runs the case on 2 threads at its sizes, checking the counts
  of every table and that the new rows are there whole
- `PositionIndex` is also an observer, opt-in, of the structures whose
  handles are the positions of their items: `BulkErased` of the positions
  is its `renumber()` (on a copy sorted when they are not strictly
  increasing), `Inserted` and `Assigned` of a pointer insert it at its
  position, `Erased` and the pointer before an `Assigned` remove it only if
  it is still there, so that the net events of a batch give the same
  index, and `Cleared` empties it; `erase_bulk( I )` of `ObservableArray`
  removes the values of the strictly increasing indices I in one pass and
  sends `BulkErased` of I after the removal, so that an index attached to
  an array of pointers follows it with no code in between; the test
  `engineered_sparse.position-index-observer`, the cases `renumber-array`
  and `renumber-array-one` of `bench-positions` (the observer against the
  same compaction and `renumber()` by hand), and sections 1.15.1 and 7.6 of
  the manual
- the cell `modifications mirror` of `bench-modifications`, with abLEMON,
  the changes of the weights of a graph that `LemonMirror` follows, static,
  attached and in batches of 256, and the case `coalesce` of
  `bench-runtime`, the messages of 256 keys merged in the outboxes of a
  `Mailbox` on the default map of `CoalesceBy` and on a
  `std::unordered_map`; the job `bench` of the CI builds and runs
  `bench-positions` and `bench-runtime` on small sizes and checks that the
  new cells are there, and appendix B of the manual describes them

### Changed

- the products of `BasicCsrMatrix` and `SellMatrix` by a vector, by whole
  rows and on the merge path, and the loops of `gemm()` add each term by
  `detail::mulAdd()` of `DenseMatrix.h`, i.e., by `std::fma()` where
  `<cmath>` declares the fused multiply-add as fast as a product and a sum
  (`FP_FAST_FMA`, `FP_FAST_FMAF`) and by a product and a sum where it does
  not, so that the parallel products of `ParallelNumeric.h` keep the
  results of the sequential ones bit for bit whatever the contraction of
  the compiler, which g++ at `-march=x86-64-v4` made in some loops and not
  in others; the job of Highway of the CI at x86-64-v4 no longer turns the
  contraction off, the test `engineered_parallel.parallel-numeric-fma`
  compares the parallel and the sequential products of doubles and of
  floats byte for byte, and section 25.8 of the manual says so
- the test `engineered.concurrent-btree-map-threads` also runs the
  `ConcurrentBTreeMap` of nodes of 4 places under `FraserEpochs< 1 >`, whose
  attempt to raise the epoch at every retirement frees the nodes the soonest,
  so that a node read without the protection of a guard shows up there first
- The prefix doubling of `suffixArray( ex , T )` leaves its arrays of $n$
  items uninitialized (the words of the first round, the ranks, the keys,
  the first places of the runs), so that the threads that write them first
  touch their pages, and finds the segments still tied by a pack of the
  starts of the runs of at least two places, with no array of all the
  runs; `integerSort()` of `ParallelPrimitives.h` leaves its buffer
  uninitialized and sorts its buckets on one thread by the passes of the
  LSD sort of `RadixSort.h` between the vector and that buffer, with no
  buffer per bucket and no pass that moves the bucket back; both had a
  sequential part (the zeroing and the faults of the pages on the calling
  thread) that did not shrink with the threads; sections 25.6 and 25.9 of
  the manual give the account of the work of the doubling and the choice
  by the threads, with the parallel constructions by induced sorting
  (libsais on OpenMP, Lao et al., Labeit et al.) and the bibliography
- `bwt()` of `BurrowsWheeler.h` fetches the text at the place of the
  suffix 32 rows ahead while it fills the column, so that the misses of
  the cache overlap
- Section 21.11 of the manual states with which indexes of other libraries
  each index of ADS is to be compared, `HuffmanFMIndex` with the `csa_wt`
  of sdsl-lite and `RIndex` with the r-index of Gagie, Navarro and Prezza,
  `FMIndex` being the index of the book and `MoveRIndex` the index that
  gives up space for steps of $O( 1 )$
- The job bench-parallel of the CI builds ParlayLib with its examples and
  libsais on OpenMP and runs the batteries `sa` (on 1, 2 and 16 threads) and
  `primitives` too, every cell of `sa` required; `ADS_PARLAY` of CMake adds
  the directory of the examples of ParlayLib to bench-parallel, as the
  makefile does
- the parallel visit in breadth (`bfsDistances()`) keeps its frontiers in
  one queue of the nodes, which each node enters once at most, and each
  block of a frontier stages the nodes it claims in a buffer of its own,
  moved to the queue by one fetch-and-add when it fills (the queue buffers
  of the GAP benchmark suite), where the blocks kept their nodes in vectors
  of their own that each level gathered and copied; a node not reached
  holds -1 minus its degree, so that the thread that claims it reads its
  degree from the word it replaces; each block from the bottom up builds
  its words of the next bitmap in a register and writes them once; the
  queue and the bitmaps come from the room kept between the calls
  (`Scratch.h`), so that a level allocates nothing; and the loops cut the
  frontiers into blocks of 64 nodes and the bitmaps into blocks of 1024
  nodes, up to 4096 blocks, where they had 64 blocks at most, a few for
  each thread on many threads
- the parallel connected components and blocks (`connectedComponents()`,
  `biconnectedComponents()`, `twoEdgeConnectedComponents()`) build their
  union-finds and the arrays that do not leave them (the forest, the tour
  of Euler, the tags and the ranges) with no initialization by the caller,
  filled by parallel loops, so that the threads fault their pages in
  instead of the caller alone, and Afforest gathers its spanning forest
  from the lists of its blocks with one copy in parallel and cuts its loops
  into up to 4096 blocks
- the cells `bfs` and `cc` of `bench-parallel` keep the results of GAPBS
  and count them in the check, out of the time, where the time of the
  visit included a count of the nodes reached and that of Afforest and of
  Shiloach-Vishkin a copy and a sort of the labels on one thread
- the constructor of `RankSelect` fills the inventories of select in the
  pass that writes the directory, once a count of the 1s has fixed their
  shapes, each sample placed from the relative ranks of its block and a
  select in its word while the words are in the registers, instead of a
  pass over the directory for each value; `LazyRankSelect` builds an
  inventory at its first select by the same steps on the blocks of the
  directory, the parallel constructors as before; the entries, the
  inventories and the files are the same, and section 22.3 and Algorithm
  22.4 of the manual describe the pass
- the kernel of `popcount()` and `popcountAnd()` of `FastBitwise.h`, shared
  with `BoolSet`, adds the counts of the vectors in four sums on the
  targets of Highway whose count of the lanes of 64 bits is one instruction
  (AVX-512 VPOPCNTDQ, from AVX3_DL on), where a count costs about as much
  as one operation of a carry-save adder, and keeps the adders of Harley
  and Seal on the other targets; Algorithm 18.4 and Lemma 18.7 of the
  manual gain the line of that case
- `bench/summary.py` pairs `TinyRankSelect` with the directories of its
  space alone (the flat directory of pasta and `rank_support_v5` of
  sdsl-lite), no longer with the inventories of sux and of sdsl-lite, and
  each fixed width of `DirectAccessCodes` with the `dac_vector` of
  sdsl-lite of the same width (sdsl-lite 3 has no `dac_vector_dp`, so the
  default meets the widths of 4 and 8 bits, the nearest in space)
- `bench/summary.py` no longer pairs the engines of ADS that are the
  fallback of a backend or the code of the book with the library they fall
  back from (`ADS::BigInteger own` and `ADS::Rational own` with GMP,
  `ADS::gemm own` with OpenBLAS, `lzssParseHashed()` and `lzssDecode()`
  with LZ4), whose rows stay in the files of the campaigns, so that GMP
  and OpenBLAS are paired with `BigInteger`, `Rational` and `gemm()` built
  on them; a pair may name a case, and it is then a row of its own, which
  the build, the estimate and the merge of `UltraLogLog` against the
  HyperLogLog of DataSketches are; appendix B of the manual states both
- a lookup of `ConcurrentFlatTable` reads the places of a line of 64 bytes
  at once, 8 words or 4 places of two words, marks those free and those
  that may hold its key, and compares only the marked ones before the
  first free place, so that a key there or a free place costs one miss
  and one branch; when the pairs lie in the words and the bytes of a key
  say all of it, with `Eq` the equality of `std::equal_to`, the words are
  their own metadata and the places have no tags, which spares a lookup
  the line of the tags and an insertion the write of a tag, and the tags
  remain only for the keys that a word cannot tell by its bits (an `Eq`
  of the objects pointed to, keys of floating point); section 24.8, the
  discussion of section 24.16 (with DRAMHiT and IcebergHT added to the
  bibliography) and the theory page of the concurrent structures
- `MPSCInbox< T , B = 64 >` gives each thread that pushes into it a lane of
  its own, found in a directory of the inbox by a small index that the
  thread takes at its first push into any inbox and gives back when it
  ends, instead of a stack of Treiber of linked cells: a lane is a list of
  blocks of B places recycled as in `MPSCQueue`, a push writes its message
  and publishes the count of the lane by one sequentially consistent store,
  with no read-modify-write on a line shared by the producers, and a take
  moves the messages out once, in the order of sending and of the memory,
  giving each block back as soon as it has passed it, while a sleeping
  consumer is woken by the first push into a lane that it found empty, by
  a flag of the lane; when the producers outran the consumer, the stack
  taken whole was walked twice, newest first, through cells that could not
  be reused before the walk ended, so that the cost of a message grew once
  the backlog left the caches. `empty()` is now called by the consumer
  only. `InboxChannels`, the comments, section 24.4 (Figure 24.4, Algorithm
  24.3 and Lemma 24.3), section 25.13 and the bibliography follow
  (Desrochers, Morrison and Afek, Yang and Mellor-Crummey, Romanov and
  Koval); the job bench-parallel of the CI runs the case mpsc of
  bench-concurrent against moodycamel::ConcurrentQueue on small sizes
- the containers of `RoaringBitmap` are the class
  `detail::RoaringContainers`, the engine of ADS of `BasicRoaringBitmap`,
  with the same code; the operations of two sets are templates on the
  engine and the policy, and the pseudocode of the members is extracted as
  `RoaringBitmap-RoaringContainers-<name>`
- `huffmanCompress()` and `huffmanDecompress()` of
  `compression/HuffmanCoder.h`, and the codes of
  `compression/BinaryPacking.h`, are frozen: their comments and sections
  21.3 and 21.8 of the manual state that huff0 of FiniteStateEntropy and
  FastPFor are the reference implementations for production use, and why
  ADS keeps its own (the book, the internal users such as
  `limitedHuffmanLengths()` of `RearCoding.h`, the layout that
  `FastLanes.h` widens); no code changes
- the comment of `concurrent/HazardPointer.h` and section 24.14 of the
  manual state that the interface of the domain of the program mirrors
  `std::hazard_pointer` of C++26 (P2530), and that ADS will move onto the
  standard one once the compilers that it supports ship it; no code
  changes
- the coalescing of a batch finds the list of the net events of a handle
  in a `FlatHashTable` from the hash of 64 bits of the handle (by
  `DefaultHash`, `FastHash` for the integers and the pointers) to the last
  list of that hash, the lists of one hash chained through an index, and
  each list keeps up to two events inside itself (a `SmallVector`), so that
  a run allocates its table and its lists once and no node per handle; the
  order of the lists and the rules of the coalescing are unchanged, and the
  test `engineered_modification.mod-coalesce` checks handles of two types
  with equal hashes and forty handles of one hash; the coalescing of the
  events of `ObservedGraph` keys the edges and the nodes born and gone on
  `FlatHashTable` too; section 1.13 of the manual describes it
- `LemonMirror` keeps its arcs, `SpanningForestObserver` its copy of the
  edges and `MaxFlowObserver` the numbers of its arcs in a `FlatHashTable`
  from the key of an edge, the one of the coalescing of the graphs, which
  they share; `ShortestPathsObserver` repairs on a 4-ary `DaryHeap` that it
  keeps from one repair to the next, in the same order of the extractions as
  the binary heap it replaces, and `SpanningForestObserver` keeps the queues
  of the two sides of `replacement()` from one call to the next; the group
  hooks of a `Channel` sit in a `SmallVector` of 8, so that a channel over a
  few observers allocates nothing at its close; the default map of
  `CoalesceBy` of `Mailbox` is a `FlatHashTable`; sections 14.14.2 and 25.15
  of the manual say so
- `bench/ordered.cpp` and `bench/joins.cpp` draw their keys uniformly among
  the integers of 40 bits, the keys of the experiments of the CPMA of
  Wheatman, Burns, Buluç and Xu, so that the packed memory arrays of ADS
  and of its authors, which get the same keys, are compared on the gaps
  of the paper; `ADS::bench::keys()` takes the width of the keys (63 bits
  by default, as before) and never draws 0; appendix B of the manual
  states the width
- the README, the manual, the theory pages, the comments of the headers,
  of the tests and of the benchmarks and those of CMake and of the
  makefiles name abLEMON, the maintained C++20 fork of LEMON, as the
  library that `ADS::LEMON` builds against and that the benchmarks
  measure, the bibliography holds it next to the paper of LEMON, which is
  still cited where the original library is meant, and no option, target,
  macro or name of a benchmark changes
- the makefile builds the benchmarks of the flows, of the assignment and
  of the graphs on the abLEMON of the tests wherever it finds it (by its
  headers alone, `LEMON=<prefix>` to point to it), as CMake does, where
  `LEMON=1` linked a `liblemon` that abLEMON does not install
- the makefiles link the shared libraries of Highway and of libomp with
  the run-time path of their directory, as those of GMP, BLAS, hwloc and
  oneTBB already were, so that no library path is needed to run the
  programs
- the connected components of `ParallelGraph.h` run on a function of the
  links of Afforest that also takes a filter of the arcs and gives the
  links that join two sets, a spanning forest, on which FAST-BCC rests; the
  results and the order of the links are those of before
- `FlatHashTable` keeps the code of ADS also where `ADS_WITH_BOOST` is
  defined, since on the benchmarks it is on a par with
  `boost::unordered_flat_map` (a median ratio of the times of 0.93 on the
  dictionaries and of 1.03 on the hash maps); `ADS_FLATHASH_BOOST` defined
  to 1 puts it on Boost as before, and the name of the inline namespace of
  the layouts [see `Abi.h`] follows it

- a batch cancels an erasure against the last insertion of the same handle
  with the same key and value among the insertions at the end of its net
  events, so that the events of an item that is several times in a queue
  with no handles coalesce into those of a multiset of pairs, and
  `priority_t< Q >` is `Q::Key` when the queue has no `Priority`
- `DenseHashMap` counts exactly the places that a removal empties in a
  group with some overflow, the only ones that still count as full, adding
  one at a removal only in such a group (whose control bytes the removal
  has read), so that `deleted()` takes O(1) time and an insertion that
  reaches 7 m / 8 of the places rebuilds the index with no scan of the
  groups to count them again
- the tables of the benchmarks in the README and in `results/` are those
  of a new run on the AMD EPYC 9654, built with Highway and, the parallel
  benchmarks, with hwloc, and each comparison of the README carries its
  verdict against the noise of the rows A/A
- the spelling of the comments, the documentation and the manual is the
  American one, and `kOptNeighbours` is now `kOptNeighbors`, the former
  name staying as a deprecated alias (the titles of the cited works keep
  the spelling with which they were published)
- the fingerprint of `BinaryFuseFilter` and of `RibbonFilter` is the high
  bits of the product of the hash by an odd constant, which depend on
  every bit of the hash and not only on the bits that give the places (the
  coefficients of the Ribbon filter fix the hash but for one bit, and the
  places of the binary fuse filter shared bits with the fingerprint from
  segments of 2^15 places), so that the false positive rate of 2^-b holds
  in the model of Lemma 10.17; the files of both filters are of version 2,
  whose bit 63 of the count of the trials marks the new fingerprints, and
  the files of the version 1 (and the archives of cereal written before)
  are still read, their filters keeping the fingerprints of
  h ^ ( h >> 32 ), and hence their answers, also when written again
- a structure of `Persistence.h` may give `persistOldestVersion`, the
  oldest version of its files that `restore()` accepts, and `persist()`
  reads the version of the file being read by `a.version()`
- Lemma 25.5 states what `run()` of `ThreadPool` gives: no thread holds two
  calls of a run at once and every call begins while the others wait, so
  that calls that wait for each other run at the same time on distinct
  threads, while a call that returns before the others have begun may
  leave its worker to claim another one; `Executor.h` and the theory of
  the workers say the same
- Lemma 12.30 states the sample of the learned sort as an assumption of
  the model (its places come from a xorshift seeded by the size), bounds
  the buckets with probability at least 1 - delta for
  eps = sqrt( ln( 2 / delta ) / ( 2 s ) ), a constant probability for
  eps = c / sqrt( s ) and not a high one, and treats the ties: a bucket
  between two splitters holds at most ( 1 / k + 2 eps ) n keys, and one
  that also takes the keys equal to its splitter, when the sample repeats
  no splitter, at most ( 2 / k + 2 eps ) n
- `PartitionedEliasFano` keeps a record of one word per block (two if its
  fields do not fit in one), with the start of the block and the place of
  its code relative to its superblock of 16 blocks and the place of its 1
  of rank 64, so that `access()` reads the record in one load and selects
  in at most 4 words with no branch on the word, and `nextGEQ()` finds the
  block by a table of buckets of the superblocks and a count of 16 records
  in place of the layout of Eytzinger and a scan of the records of fixed
  width; its files are of version 2
- with `ADS_WITH_HIGHWAY`, on the targets whose compress of 64 bytes is
  one instruction (AVX-512 VBMI2), `selectInWord()` reads the place of the
  k-th 1 of a word from the indices of the lanes compressed by the
  mask of the word, by a permutation of the bytes, which shortens the
  select of `RankSelect` and the access of `EliasFano`; elsewhere, where
  the compress of bytes is emulated and slower, it keeps the broadword
  select; `select()` of `FastBitwise.h` is `selectInWord()`
- the tables of the benchmarks in the README and in `results/` are those
  of a run on an AMD EPYC 9654, with the rows "A/A" of every benchmark for
  the noise, and `results/` lists the libraries compared with the commit
  or the checksum of each
- `bench/summary.py` takes one run, with the noise from its rows "A/A", or
  two, and with `--short` gives a row per benchmark against the standard
  library and against the strongest library, each comparison closed by its
  verdict against the 90th percentile of the A/A: + (ADS faster in every
  cell), − (slower in every cell), ≈ (the median within the noise) or ±
  (faster in some cells and slower in others)
- `FastFlowLock::lock()` retries its test-and-set after the exponential
  backoff of `Backoff`, from pauses of the processor to yields of the
  thread, instead of the busy loop of `ff::spin_lock()`, so that the threads
  waiting for a holder preempted by the system do not spin through their
  quanta
- `foldedProduct()`, `hashWord()` and the cases of `hashBytes()` up to 64
  bytes are always inlined, the strings of more than 64 bytes hashed out
  of line as before, since GCC kept them as calls in the loops of the
  tables and of the filters
- `detail::wideProductHalves()` is always inlined and returns the two
  words of the product in a `detail::WordPair` instead of writing the high
  one through a reference, which GCC kept on the stack of a call
- `BinaryFuseFilter` computes the first place of a key once for its 3
  places, in `maybe()` and in the build
- `PrefixFilter` tells a remainder that matches a single byte of its bin by
  the bit of the header at its place and the ones below it, with no
  select, and finds the end of a run by the zeros that follow its start
  instead of a second select; the bins and the answers are the same
- `DenseHashMap` counts its empty places before a growth only after a
  removal, since with none the count cannot avoid the growth
- the scalar kernel `detail::lineRank()` counts the words before the one
  of the place under masks of all 1s or all 0s, and that one under the mask
  of its low bits, with no branch, where the clamp of the length of each
  word compiled into a chain of branches, one of them mispredicted at
  almost every rank
- `DirectAccessCodes` bounds its dynamic program to the widths of at most
  3 levels by default (`Levels`), a few bits more than the optimum, which
  takes up to 8 levels of chunks of 1 or 2 bits, a rank and a branch each;
  `Levels::UNCAPPED` gives the unbounded program
- `InterleavedRankSelect` builds its lines a superblock at a time, first
  the bits of each line, shifted a vector at a time with
  `ADS_WITH_HIGHWAY`, then the counts and the samples, the line read from
  the bit 16 before it so that no word is shifted twice
- `factorize()` splits a composite cofactor of 34 bits or more by the
  elliptic curves of Lenstra, on curves of Montgomery with the parameter of
  Suyama, a stage 1 by the ladder of Montgomery and a stage 2 on the primes
  paired by the giant steps of 60, with bounds that grow with the size of
  the cofactor, and a square by its root, the rho of Pollard and Brent
  remaining below 34 bits and after 64 curves with no factor; the
  divisions go up to the primes below 4096, each a product by the inverse
  of the prime and a comparison
- the pages of `PoolResource` and `ConcurrentPoolResource` count their
  slots given and not freed, and a page whose last slot is freed is cut
  again from its first slot by the bump of its pointer, so that a
  container emptied and filled again takes its nodes in the order of
  their addresses instead of the order of the frees
- `radixSort()` and `radixSortBy()` take the buffer of trivial items from
  the block that `ScratchRoom` keeps between the calls, so that a sort
  does not pay the faults of fresh pages
- `bwt()`, `HuffmanFMIndex`, `RIndex` and `MoveRIndex` build the suffix
  array of the text by the `suffixArray()` of `SuffixSorting.h`, on
  entries of 32 bits below 2^31 - 1 bytes, with the row of the
  sentinel by the arithmetic of the indices instead of an insertion at the
  front; `FMIndex` keeps the suffix array of `SuffixArray.h`
- `intersect()` searches the items of the shorter list in the longer one
  when the longer has more than 4 times the items of the shorter, instead
  of 32, where the search beats the merge with Highway and without
- `binaryPack()` packs the full blocks of unsorted integers from the input,
  with no copy of it, into an output of its exact size, and the
  differences of sorted integers once a block, in a single pass into room
  that is not cleared; `streamVByteEncode()` writes into room that is not
  cleared, and its kernel of Highway makes the control bytes of 8 integers
  at once by a saturated narrowing and the mask of the top bits instead of
  a sum of the lanes per 4
- `BoolSet` combines the words that both sets have in a loop with no test,
  which the compiler vectorizes without Highway, and masks the bits past
  the dimension once at the end
- the idle workers of `ThreadPool` look for work for a budget that follows
  the gaps between the tasks that each of them sees, twice the longest gap
  of the last two windows of 5 `maxSpin`, between `spin` (2 ms) and the new
  parameter `maxSpin` (200 ms), and back to `spin` after a gap longer than
  `maxSpin`, pausing ever longer between the looks and yielding the core
  beyond `spin`; before, they slept after 2 ms, so that a parallel phase
  after a sequential step of more than 2 ms waited for their wake-up and
  ran on cores that the governor of the frequency had slowed down
- the loops and the reductions of `Executor.h` cut their indices into at
  most 64 blocks (`kBlocks`, 256 before), or into at most the blocks of the
  new last parameter of `blocksOf()`, `parallelForBlocks()`,
  `parallelFor()` and `parallelReduce()`, and the partial results of
  `parallelReduce()` take a line of the cache each: a sum of 10^6 integers
  of 64 bits claims 64 blocks of 125 KB instead of 256 of 31 KB, and its
  threads no longer write to the same lines
- `MPSCInbox` takes its cells from blocks of 64 of each producing thread,
  which the consumers give back once they took all their messages, instead
  of allocating a cell per message for the consumer to free, and a push
  wakes the consumer only when it finds the inbox empty; `takeInto()`
  appends the messages taken to a vector that keeps its room
- `ConcurrentCuckooTable` keeps 4 bits of overflow per bucket, one of which
  is set when a key goes into its other bucket, and a lookup reads the
  other bucket only when the bit of its key is set; a lookup of an absent
  key, whose tag is not among those of its first bucket and whose bit is
  clear, returns without reading the version of the region (the remap
  entries of the Horton tables of Breslow et al., as bits)
- `ConcurrentCuckooTable::find()` and `contains()` inline the lookup
  without locks at the call and call the lookup under the lock, so that a
  lookup of keys and values read atomically costs no call, where the
  compiler had left both out of line in a program with many tables
- `ConcurrentCuckooTable` doubles with the threads that wait for a lock:
  the old table is cut in parts of whole regions, which go to buckets of
  the new table that receive no other pair, and the waiting threads claim
  parts by a compare-and-swap of a counter carrying the number of the
  doubling and migrate them with the thread that doubles, instead of
  spinning while it places every pair alone (the cooperative migration of
  Maier, Sanders and Dementiev)
- `cmake/ads_sets.py --test` takes a compiler given with its options
  (e.g., `--cxx "g++ -m32"`), as the makefile passes `$(CXX)`
- `VectorQuickSort.h` includes `Simd.h` before the sort of Highway, so that
  the dispatch of the kernels comes before `hwy/highway.h` in every unit
- the site of the manual sets its text at 16 px in a column as wide as the
  line of the PDF, with two buttons that scale the whole page, and the
  code within the prose breaks, there and in the PDF, only between the
  parts of a name; the tables and the displays that no longer fit are
  split or given wider columns, the pseudocode of
  `ConcurrentCuckooTable` included

### Deprecated

- `PrefixFilter`, which will be removed in the next minor release:
  `CuckooFilter` is faster to build and to query on the benchmark of the
  filters, its fingerprints of 16 bits reach a lower rate of false
  positives, and it also takes removals; the class is
  `detail::PrefixFilter` until then, `ADS::PrefixFilter` an alias of it
  marked `[[deprecated]]`, and the tests, the benchmarks and the binding of
  Python (whose docstring says so) use the class itself, so that they
  compile with no warning; section 10.9 and Table 10.3 of the manual, the
  theory page and the README say so
- `TinyRankSelect` and `BasicTinyRankSelect`, which will be removed in the
  next minor release: `CompactRankSelect` answers every query faster than
  the flat directory of pasta on the benchmark of the vectors of bits,
  which they do not, at about 4 times their bits for the rank; the class is
  `detail::BasicTinyRankSelect` until then, the two names of `ADS` aliases
  of it marked `[[deprecated]]`, and the tests (the parallel constructors
  of `engineered_parallel` included) use the class itself; section 22.4
  and Table 22.2 of the manual, the theory page and the README say so

### Fixed

- a `RoaringBitmap` moved from is empty, as its comment states, where the
  defaulted move left it with the count of the items of the set moved
- the docstring of `rank()` of the `RoaringBitmap` of Python gives the
  items smaller than $x$, which is what it returns, instead of those not
  larger
- `bench-sets` of CMake links `ADS::CRoaring` where it is found, and
  `bench/sets.cpp` takes CRoaring as a competitor only with
  `ADS_WITH_CROARING` (which the makefile now defines with
  `ROARING=<prefix>`), where it took it whenever the header was found and
  then failed to link under CMake
- the loop of the labels of `bench/portable.cpp` takes them by reference,
  which `-Wrange-loop-construct` asked for
- the constructor of `ThreadPool` that cannot start all its threads (e.g.,
  under a limit of the address space that their stacks exceed) stops and
  joins those it started before throwing, where the vector of the threads
  destroyed them joinable and the process ended in std::terminate; the test
  `engineered_limits.pool-thread-failure`, on Linux, lowers RLIMIT_AS under
  a pool of 64 threads
- `bench/run.sh` filters the lines of the benchmarks with a `grep
  --line-buffered` and an `awk` that flushes each line, so that a campaign
  stopped halfway leaves in its file every line printed before the stop,
  and no line cut at the boundary of a buffer of the filter, as the row of
  the visit of Hopcroft and Tarjan of the case `bcc` of `bench-parallel`
  was
- the `initWarm()` that the shim writes into the `Preflow` of LEMON marks
  its flag used by a cast to `void` instead of
  `ignore_unused_variable_warning()`, which `lemon/preflow.h` does not
  declare, so that a program that includes the rewritten `preflow.h` before
  `lemon/concept_check.h` (as the benchmarks `flows` and `reopt` do)
  compiles with GCC
- the query of the similarity of `MinHashSketch` and of the theta sketch,
  and the query without argument of the sketches of `bench/hashing.cpp`,
  are asked 1000 times per run through a volatile pointer, where one call
  per run left the cell at a tick of the clock; `bench/summary.py` pairs
  `RecSplit` of ADS with that of sux alone, and `MinimalPerfectHash` with
  PTHash and PHOBIC alone, pairs `CountMinSketch`, `MinHashSketch`,
  `HazardPointers`, `FraserEpochs< 64 >` and `biconnectedComponents()`
  with their competitors, as well as the parallel suffix array and
  `ConcurrentBTreeMap`, and escapes the names in its HTML; the comment of
  `bench/succinct.cpp` says that each cell of a building includes, for
  every library alike, the copy of the words into the structure, where it
  said that the copy was left out
- `lowestCommonAncestor()` of `BinaryTreeAlgorithms.h` returns the node
  where the two climbs meet by the second of them, which GCC 15 compiles
  right at `-O1` and above, where with the first it gave, on GCC 15.3, a
  pointer that the caller took for different from every node it passed
  (e.g., `lowestCommonAncestor( u , u ) != u`)
- the link of the programs that include `ConcurrentCuckooTable.h` with a
  value wider than two words, whose atomics the compiler calls in libatomic
  (e.g., GCC and Clang on x86-64): the target `ADS::ADS`, `ads.pc` and
  `$(ADSLIB)` of the makefile carry `-latomic` where a probe program needs
  it, and `engineered_capabilities` links with Clang
- `ArrayGraph` has `weighted`, `arcs()`, `arcHeads()` and `arcWeights()`,
  with the meaning of those of `StaticGraph`, so that `CsrInput` of
  `Csr.h` and `view()` of `GraphBLAS.h` take it, as their documentation
  says, where they did not compile on it; `view()` of a graph whose rows
  are not known to be sorted copies it by `copy()`, which now takes any
  graph of compressed rows, if the heads of a row do not increase, since
  GraphBLAS reads them in increasing order
- `DynamicCsr::clear()` sets the first start of its rows to 0 by an
  assignment, where a resize to 1 left it unset on a vector emptied by a
  move (the allocator of the vector does not initialize the numbers) and
  made g++ 13 warn of a write out of the block, through the construction
  of `DefaultInitAllocator`, on the path that grows an empty vector
- on a target of 32 bits the hash tables, the filters and the perfect hash
  functions take the 64 bits of the hash of `FastHash`, which its new
  member `hash64()` gives whatever the width of a `std::size_t`
  (`detail::hash64()`, with `detail::kAvalanching64` for a hash that
  declares `is_avalanching` and gives 64 bits), where they took its
  `std::size_t` of 32 bits as a hash of 64 with the high half 0, which put
  the keys of `BlockedBloomFilter`, `CuckooFilter`, `BucketCuckooTable`,
  `ConcurrentCuckooTable`, `PrefixFilter` and the others into a few
  buckets and left `RecSplit` and `FingerprintPerfectHash` with no seed
  that separates the keys; `BucketQueue` takes its keys in 64 bits, where
  a `std::size_t` of 32 bits cut a key past 2^32; the tests that assumed a
  `long` or a `std::size_t` of 64 bits take their widths, and the m32 job
  of the CI, all of whose tests pass, is now required
- `BucketCuckooTable` puts in a stash, searched after the two buckets, a
  key that finds no place after 2 doublings of its insertion or in a table
  at most half full, and a doubling puts there the pairs that it cannot
  place: more than 8 keys of equal hashes made the table double until the
  memory ran out, and now it has at most max( P0 , 4 n ) places (Lemma
  7.17), a search costing one more test while the stash is empty
- `CuckooHashTable` draws at most 8 pairs of functions per rebuild, and
  puts the keys still homeless in new places at the end of the stash:
  more than s + 2 keys of equal hashes made it rebuild forever
- `ConcurrentCuckooTable` puts in a stash, under a mutex of its own and
  with the bit of overflow of the first bucket set, a key that the table
  less than 1/16 full cannot place, instead of throwing
  `std::length_error`, and a doubling puts there the pairs that it cannot
  place instead of doubling again; `stashed()` counts them
- `BucketingFilter` sizes its buckets on the universe of the words of its
  keys, 2^w for keys of w bits, where it took 2^64 for every type, so that
  on keys of 32 bits (or fewer) a single bucket held them all and every
  query answered true
- `PackedBitWriter::put()` of a string checks that all of it is of '0' and
  '1' before it writes a bit, where it wrote the bits before the first
  other symbol and then failed its precondition
- `gammaLength()`, `deltaLength()`, `riceLength()`, `golombLength()` and
  `denseLength()` check the preconditions of their codes (x >= 1,
  0 <= k < 64, 1 <= b <= 2^63, s >= 1 and c >= 1), where they returned a
  wrong length, divided by zero or shifted a word by 64 bits
- `FlowNetwork::maxFlow()` with `PUSH_RELABEL` leaves the call to `DINIC`
  when the residual capacities out of the source and the excesses left by
  `setCapacity()` sum to more than `LLONG_MAX`, since the preflow pushes
  them all at once and its excesses overflowed a `long long` on networks
  whose maximum flow fits one (e.g., two edges of `LLONG_MAX` out of the
  source into a node)
- `maxDensitySegment()` multiplies the sums of the segments by their
  lengths, in the turns of its hull and in the comparison of the averages,
  on the integers of 64 bits for an integer `T` of at most 32 and on those
  of 128 bits for a wider one, since in `T` the products overflowed on
  sums of segments well within `T` (e.g., items of 10^9 in an `int`),
  which left the result undefined
- `detail::ScratchBuffer` of a type aligned beyond what `operator new`
  gives takes a block of a huge page at least, which is aligned to a huge
  page; before, a buffer of such a type smaller than a huge page was on a
  block aligned to 16 bytes only
- the parallel `multiwayMerge()` checks that its ranges are sorted (an
  audit) before it splits them by binary searches, as the sequential one
  does; before, only the merges of the pieces checked their pieces, after
  the splits had searched the unsorted ranges
- `ConcurrentUnionFind` checks n < 2^31 before it allocates the
  parents, and `parent()` and `compress()` check their element as the
  other operations do
- `ArenaResource::allocate()` throws `std::bad_alloc` when a block of the
  bytes asked plus the alignment, with its header, would not fit in a
  `std::size_t`; before, the size of the block wrapped around, and a
  request of nearly 2^64 bytes was given a pointer into a block of a few
  bytes
- the `swap()` of `FlatHashTable`, `DenseHashMap`, `RootishArrayStack` and
  `BTreeMap` is `noexcept` only when its allocators propagate on a swap or
  are all equal, as the `swap()` of the containers of the standard, so
  that a swap of two containers on unequal allocators that do not
  propagate throws `contract_violation` instead of calling
  `std::terminate()`; `FlatHashTable` checks its allocators before it
  exchanges anything, so that the refused swap leaves both tables as they
  were
- `RecordFile::append()` drops the bytes of a record left partial at the
  end of the file (by a write interrupted, say) before it appends, so that
  the records appended start where the whole ones end; before, they were
  written after the partial bytes, and the scans read every record after
  them shifted by those bytes

- `RankSelect` and `CompactRankSelect` compile where `std::size_t` has 32
  bits, their top levels taken by shifts of 64 bits, and the preconditions
  that bound a size by 2^32 (the perfect hashes, `RecSplit`, the PGM
  indexes, `SellMatrix`, `LAVector`, `RemUnionFind`, `WordRangeMinimum`) hold
  there for every size, which a shift of a `std::size_t` by 32 broke
- the makefile builds the benchmarks on Boost, Highway and hwloc where they
  are found, as the targets of CMake do, keeping the code of ADS where a
  structure would delegate to Boost or to LEMON; before, it built them on
  none, and the structures with a vector kernel or a wide product ran
  their portable code
- `feedbackFarm()` on FastFlow orders the memory between the master and the
  workers with fences, since the queues of FastFlow order the stores of the
  producer only: on arm64 a master that read a task back through a pointer
  of its own, not through the one taken from the queue, could read its old
  contents
- the makefile takes the competitors of AVX2 of the benchmarks again
  (fastfilter_cpp, x86-simd-sort): the probe that compiles their headers
  wrote `\#include`, which make 4.3 and later pass on with the backslash,
  and did not include the standard headers that `simd-block.h` uses
- `bench/parallel.cpp` builds again with ParlayLib, whose `parlay::map()`
  does not take the arcs of `g.out()` as a random access range
- `bench/run.sh` writes only the cells of the benchmarks in the results,
  and `bench/tables.py` leaves out the lines that are not cells, which
  BBHash prints by itself when asked for its size
- `MeldableHeap::erase()` checks that a handle with no parent is the root
  of its own heap before it merges the children, so that the root of
  another heap is refused with `contract_violation` and both heaps stay
  whole; before, the check came after the merge, which had already
  relinked the nodes of the other heap, and the destructors freed one of
  them twice

## [0.1.0] - 2026-11-18

### Added

#### Organization of the library

- a header-only C++20 library of 445 public headers in `include/ADS`, one
  directory per area, each in one of the sets of `cmake/ads_sets.txt`:
  `base` (245 headers, the structures and the algorithms that follow a
  textbook or an academic source), `advanced` (153, those written for speed
  beyond these sources, the concurrent and parallel structures, the
  executors, the distributed layer, the typed modifications and the
  observers), `core` (19, the infrastructure of both) and `interop` (28,
  the adapters to other libraries); the entry points `ADS/core.h`,
  `ADS/base.h`, `ADS/advanced.h` and `ADS/ADS.h`

#### Structures and algorithms of the textbooks

- the abstract data types of A. Montresor, Algoritmi e Strutture Dati
  (2025), each a concept of `ADT.h`, realized after the pseudocode and the
  names of the book (`sequence/`, `stack/`, `queue/`, `tree/`,
  `dictionary/`, `set/`, `priority/`, `mfset/`, `graph/`), with the
  algorithms of its chapters (`algorithm/`, `search/`, `sort/`,
  `optimization/`, `backtrack/`, `complexity/`, `intractable/`) and its
  exercises as tests
- the structures of P. Morin, Open Data Structures, e.g.,
  `RootishArrayStack`, `DualArrayDeque`, `SEList`, `ScapegoatTree`,
  `MeldableHeap`, `XFastTrie` and `YFastTrie`
- from The Art of Computer Programming: the multiple-precision arithmetic
  (`BigInteger`, `Rational`), the sorts and the searches of volume 3
  (`sort/KnuthSorts.h`, `search/KnuthSearches.h`, `LoserTree`), the
  broadword operations and the combinatorial generation (`combinatorial/`),
  the dancing links (`ExactCover`) and the satisfiability solvers
  (`backtrack/SatSolvers.h`)
- from the notes of P. Ferragina on algorithm engineering: the two-level
  memory and its algorithms (`external/`), the integer codes, `PGMIndex`,
  rank and select, Elias-Fano and the suffix arrays

#### Engineered structures

- sequences and dictionaries: `SmallVector`, `TieredVector`, `RingDeque`,
  `Fenwick`; `FlatHashTable` and `PointerTable` (open addressing on groups
  of tags compared by vector instructions), `DenseHashMap`,
  `BucketCuckooTable`, `FastHash`, the minimal perfect hash functions
  `RecSplit` and `MinimalPerfectHash`, `AdaptiveRadixTree`,
  `SuccinctPatriciaTrie` and `BTreeMap`
- trees: the balanced trees whose only balancing is join
  (`tree/JoinTree.h`), with split, union, intersection and difference in
  the optimal work, batches and augmented maps; `SplayTree`, `LinkCutTree`,
  `IntervalTree` and `RangeTree`
- sets and priority queues: `BlockedBloomFilter`, `CuckooFilter`,
  `RibbonFilter`, `BinaryFuseFilter`, `PrefixFilter`, the range filter
  `GrafiteFilter`, `RoaringBitmap`; `DaryHeap`, `IndexedDaryHeap`,
  `PairingHeap`, `RadixHeap`, `BucketQueue`, `MinMaxHeap`, `SequenceHeap`;
  `UnionFind`, `RemUnionFind` and `RollbackUnionFind`
- sorting and searching: `sort()` and `stableSort()` (`sort/Sort.h`), which
  choose among a pdqsort partitioned by blocks, the radix sorts of integers
  and floating-point numbers and the sorts of strings; the sample sort, the
  learned sort and the vector quicksort; `DynamicPGMIndex`,
  `CompressedPGMIndex`, `search/StaticSearch.h` and
  `search/RangeMinimum.h`
- strings, compression and succinct structures: `AhoCorasick`,
  `SuffixAutomaton`, `string/SuffixSorting.h`; rANS and tANS
  (`ransCompress()`, `tansCompress()`), `streamVByteEncode()`, the r-index
  (`RIndex`, `MoveRIndex`); `RRRBitVector`, `PartitionedEliasFano`,
  `WaveletMatrix`, `LAVector`, `K2Tree`, `BVGraph` and `PackedArray`
- graphs and numerics: `StaticGraph` (compressed rows), `GridGraph`,
  `GraphBuilder`, the maximum flow of `FlowNetwork` by push-relabel,
  `Assignment`, the matchings of Edmonds; `DenseMatrix`, `CsrMatrix`,
  `SellMatrix`, `DynamicCsr` and `gemm()`
- memory: `Arena`, `ObjectPool`, `ConcurrentPoolResource`, `PageHeap`,
  `PoolAllocator`, `SizeClassAllocator`, `HugePageAllocator`, and the files
  of records of `RecordFile` for the external memory

#### Parallelism, concurrency and distribution

- the executors of one concept (`parallel/Executor.h`): `Sequential`,
  `ThreadPool` (work stealing on `std::thread`) and, as options,
  `OpenMPExecutor`, `TBBExecutor` and `FastFlowExecutor`, so that a program
  that already has one of these runtimes does not start a second one; the
  loops, the reductions (whose blocks do not depend on the number of
  threads) and the prefix sums on them
- on any executor: the parallel sorts and merges, the products of sparse
  and dense matrices, the visit in breadth that optimizes its direction,
  the components by Afforest, the shortest paths by Delta-stepping and
  rho-stepping, the LCP array, the greedy algorithms,
  `speculativeFor()`, the builds of the succinct structures, the
  long-lived workers of `run()`, the channels of `parallel/Channels.h`,
  `feedbackFarm()` and the `Mailbox` that detects the termination
- the concurrent structures of `concurrent/`, among them `SPSCQueue`,
  `MPMCQueue`, `WorkStealingDeque`, `EventCount`, `MultiQueue`,
  `StealablePriorityQueue`, `LockFreePriorityQueue`, `ConcurrentFlatTable`,
  `ConcurrentCuckooTable` and `ConcurrentUnionFind`
- with `ADS_WITH_MPI`, the processes of MPI as workers (`MPIExecutor`,
  `MPIMailbox`, with the termination by the four counters of Mattern,
  `DistributedMin`) and the sort by regular sampling of
  `distributed/DistributedSort.h`, also on a communicator of Boost.MPI

#### Typed modifications and reoptimization

- the typed modifications of `Modification.h`: the events of `ADS::mod`
  (`Inserted`, `Erased`, `Changed`, `BulkInserted`, `Rebuilt`, and so on),
  declared by each structure as a type list, the subject policies
  `NoObservers`, `Static`, `Dynamic` and `Both`, the groups of `batch()`
  coalesced into their net effect, `quiet()` and `UndoLog`; with
  `NoObservers` a structure compiles to the code of the plain one
- `Observable` and `ObservedGraph`, and the observers of
  `graph/Reoptimization.h` (`ShortestPathsObserver`,
  `SpanningForestObserver`, `MaxFlowObserver`, `AssignmentObserver`), which
  keep a solution with a certificate of its optimality across the changes
  of a graph and tell by `outcome()` whether the last solve was certified,
  warm or from scratch, as `RatioPolicy` decides
- the warm starts of LEMON (`interop/lemon/Warm.h`, `ADS_LEMON_SHIM`):
  `runWarm()` on `NetworkSimplex`, `CostScaling`, `CycleCanceling`,
  `CapacityScaling` and `Preflow`, the changes of one arc or node in
  constant time (`warmCost()`, `warmUpper()`, `warmSupply()`), and
  `PreflowEngine`, `NetworkSimplexAssignment` and `MinCostFlowObserver`
  on them

#### Contracts, capabilities and persistence

- design by contract on the whole library (`Contract.h`): `ADS_PRE`,
  `ADS_POST`, `ADS_INVARIANT` and `ADS_AUDIT`, evaluated up to the level
  `ADS_CONTRACTS` chosen at compile time (1 by default, 0 with `NDEBUG`),
  a violation throwing `ADS::contract_violation`
- the capabilities of `Capabilities.h`, which the algorithms query at
  compile time: the concepts `splittable`, `addressable` and `undoable`,
  the opt-in `enable_stable_references`, `query()`, `decrease_key_of()`
  and the customization points `reserve`, `prefetch` and `insert_bulk`
- the interface of the standard containers, with iterators of the
  strongest category that each structure allows (`Iterators.h`), so that
  the algorithms of `std::ranges` and of Boost run on them
- `store()`, `restore()` and `restoreMapped()` of the static structures
  that model `Persistent` (`external/Persistence.h`), in a versioned
  format with a checksum; `restoreMapped()` maps the file (`MappedFile`)
  and opens a structure of any size in constant time, with no copy
- the primitives that the compilers spell each in their own way in one
  form (`Portable.h`, `Wide.h`), with no test on the platform, the
  compiler or the architecture in any header; the vector kernels (the
  hash tables, the filters, the edit distance, the search of many
  patterns, the suffix sorting, the integer codes) on Google Highway with
  scalar fallbacks (`Simd.h`, `SimdInline.h`), and the layouts of the hash
  tables under an inline namespace (`Abi.h`), so that units built with
  different options link into one program

#### Interoperation

- GMP for `BigInteger` and `Rational`, a CBLAS for `gemm()`, the headers
  of Boost, Highway and hwloc, each `AUTO` by default (`ADS_WITH_GMP`,
  `ADS_WITH_BLAS`, `ADS_WITH_BOOST`, `ADS_WITH_HIGHWAY`,
  `ADS_WITH_HWLOC`), the code of ADS running without them
- Boost.Graph, Boost.Heap and Boost.Unordered (`interop/boost/`): the
  algorithms of Boost.Graph on the graphs of ADS and vice versa, the heaps
  of ADS in its Dijkstra, those of Boost.Heap as frontiers of ADS, and
  `FastHash` as a hasher; LEMON (`interop/lemon/`, `ADS_WITH_LEMON`, the
  target `ADS::LEMON`): the heaps and the maps of ADS in its algorithms,
  the graphs both ways, its notifiers told to the observers of ADS
- the executors on the runtimes of a program (`interop/parallel/`): the
  parallel algorithms of the standard library, stdexec, Taskflow and Kokkos
  (`ADS_WITH_STDPAR`, `ADS_WITH_STDEXEC`, `ADS_WITH_TASKFLOW`,
  `ADS_WITH_KOKKOS`)
- Eigen, METIS, KaHIP, SuiteSparse:GraphBLAS, NetworKit, CRoaring,
  sdsl-lite 3 and cereal (`ADS_WITH_EIGEN`, `ADS_WITH_METIS`,
  `ADS_WITH_KAHIP`, `ADS_WITH_GRAPHBLAS`, `ADS_WITH_NETWORKIT`,
  `ADS_WITH_CROARING`, `ADS_WITH_SDSL`, `ADS_WITH_CEREAL`), the C Data
  Interface of Apache Arrow, `std::flat_map` and `std::pmr`
  (`interop/std/`); each target `ADS::<name>` is linked only by a program
  that asks for it
- the C++20 modules `ads`, `ads.core`, `ads.base` and `ads.advanced`
  (`ADS_BUILD_MODULE`, with CMake 3.28, Ninja and Clang 16 or GCC 15, or
  `make ADSMOD=1`), as the targets `ADS::ADS_module` and those of the sets
- the Python package `ads-python` (`python/`) on nanobind, with the
  arrays of the structures as read-only views of NumPy, `restore_mapped()`
  and `nx-ads`, a backend of NetworkX; one wheel on the stable ABI of
  Python 3.12 and later

#### Build, packaging and requirements

- a compiler of C++20; the CI tests g++ and clang++ on Linux and macOS,
  the g++ and the clang++ of MinGW-w64 and MSVC (by CMake) on Windows, and
  g++ on Linux on ARM64
- CMake 3.21 or later (`find_package(ADS)` with `ADS::ADS`, or
  `add_subdirectory()`), pkg-config (`ads.pc`), the makefiles of `lib/`,
  Bazel (`MODULE.bazel`), Meson by WrapDB, and a Nix flake
- the recipes of `packaging/` for Debian, Homebrew, vcpkg, conda-forge,
  Conan, Spack, the AUR, MSYS2, xmake, Nix, WrapDB and the Bazel Central
  Registry
- the makefiles take the adapters of Eigen, METIS, KaHIP,
  SuiteSparse:GraphBLAS and NetworKit as CMake does, each by its variable
  `ADS_WITH_<NAME>` (`auto`, `0` or `1`) and its prefix `<Name>_ROOT` in
  `extlib/`, and nanoarrow (`ADS_WITH_NANOARROW`) for the test of the
  columns of Arrow, which CMake also finds as a shared library
- the wheels of `ads-python` built by cibuildwheel (configured in
  `python/pyproject.toml`) on Linux (manylinux, x86_64 and aarch64), macOS
  (arm64 and x86_64) and Windows (AMD64 and ARM64), one per platform on
  the stable ABI of Python 3.12, each tested by the tests of the package,
  and its sdist, which carries the sources of ADS in `libads/` and is
  tested by installing it, in `.github/workflows/wheels.yml`; at each tag
  they are attached to the release, and published on PyPI by trusted
  publishing once the repository variable `PYPI_PUBLISH` is true

#### Tests, benchmarks and documentation

- the tests of CTest from the exercises of the book, the exams of its
  course, the examples of Knuth and Ferragina, the axioms of each abstract
  data type and the edge cases of each engineered structure, run also
  under AddressSanitizer, UndefinedBehaviorSanitizer and ThreadSanitizer
  (`ADS_SANITIZE_ADDRESS` and `ADS_SANITIZE_THREAD` defined by the build
  from the options of the compiler, the suppressions of the runtimes that
  ThreadSanitizer does not instrument in `test/tsan.supp`), with no fence
  in the concurrent structures that ThreadSanitizer does not model
- the benchmarks of `bench/` against the standard library, Boost and the
  libraries of each area, with the tables of `results/`
- the documentation at https://dmeoli.github.io/ADS/ (the theory of each
  area and the reference of the API) and the manual, whose PDF is attached
  to the release
- the CI installs the libraries of the adapters of `include/ADS/interop`
  and requires them: those that the package managers have in the jobs
  `test` on Linux, macOS and MSYS2, and all of them in the job `interop`,
  by CMake and by the makefile, the libraries that the runners lack or
  have too old (sdsl-lite 3, CRoaring, nanoarrow, GraphBLAS 10, KaHIP and
  NetworKit) built from their sources by `.github/interop-libs.sh` and
  kept in the cache; and the job `python` builds the wheel of `ads-python`
  and runs its tests, the backend `nx-ads` of NetworkX among them, on
  Linux, macOS and Windows, and on Linux the package built by CMake

[Unreleased]: https://github.com/dmeoli/ADS/compare/v0.1.0...main
[0.1.0]: https://github.com/dmeoli/ADS/releases/tag/v0.1.0
