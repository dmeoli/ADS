# Benchmark results

The files of this folder are written by [`bench/run.sh`](../bench/run.sh),
one per run, with a header that records the machine, the compiler, the
load and the date. The tables below are those of the run on the AMD EPYC
9654 summarized below and in the [README](../README.md#performance), turned into
Markdown by [`bench/tables.py`](../bench/tables.py), while
[`bench/summary.py`](../bench/summary.py) gives the summary (with
`--short`, the table of the section Summary). The libraries compared, with the
commit or the checksum of each, are listed in
[`fenchel-20261122-0228.competitors.txt`](fenchel-20261122-0228.competitors.txt),
and the code of ADS measured is that of commit 4e814a1d. In each table a
row is a structure and a column a case and a size $n$; a cell is the time
in nanoseconds per item for the sorts and the sequences, and per
operation for the other structures, the median of 11 runs, and in
parentheses its ratio to the first row of the table, which is the
structure of the standard library, or that of ADS where the standard
library has none. A row "A/A" is the first structure run a second time,
and its difference from the first row is the noise of the machine (the
heading of each table gives the largest one in that table, and the summary
below the distribution over all of them).

Each structure ran in a process of its own, pinned to core 178 (the
parallel ones to cores 184 to 191) with the memory on the NUMA node of
these cores, and only while no other process ran on them (see the summary
below for the details of the checks); the load of 9 at the start, and of 228 at
the end, is that of the other programs on the machine.
The benchmarks were built with Highway and, the parallel ones, with hwloc,
and they keep the code of ADS where a structure would otherwise run on
Boost or on abLEMON (e.g., `PointerTable` and `FlatHashTable`, which a build
with Boost puts on `boost::unordered_flat_set` and
`boost::unordered_flat_map`), so that the rows of Boost give the time of
such a build. The file `fenchel-20261120-1020.tsv` is an earlier run on
the same machine, built without Highway and hwloc, and the files
`frangioni-*.tsv` are two earlier runs on an Intel Xeon Gold 5120, with
fewer benchmarks.

Some cells of this run are to be measured again, since the benchmarks that
gave them have been corrected since. The cells of `road` in `graphs` are those
of the geometric graph that stands for the road networks when the files of
DIMACS are missing (no road network entered the run), and at $10^6$ nodes the
visits of `bfs`, `bfm`, `dijkstra` and `prim` started in a component of 4
nodes; the benchmark now names these cells `geometric` and starts the visits
in the largest component. In `ordered`, `BTreeMap` ran on its pool of huge
pages and the other maps on `std::allocator`, and the row of `BTreeMap` on
`std::allocator` is missing. In `flows`, the case `random` is nearly trivial
(its flow is bounded by the few arcs of the two terminals), and the case
`rmf` of GENRMF is missing. The version of mimalloc, run with its default
options, is not recorded. The r-index of Prezza was not installed, and has
no row.

## Summary

The table below summarizes the run, and the README shows a selection of its
rows. All the benchmarks were run once, from 02:28 UTC of 22 November 2026 to
03:47 of the next day, on a shared AMD EPYC 9654 (Zen 4) with g++ 13.3 at
`-O3 -march=native`, with Highway (`ADS_WITH_HIGHWAY`) and, for the
parallel ones, hwloc. Each structure ran in a separate process pinned by
`taskset` to core 178 (the parallel ones to cores 184 to 191), its SMT
sibling left idle. The memory was bound by `numactl` to the NUMA node of
these cores, while other programs ran on the other node. A structure was
measured only after no other process had run on its cores for 5 minutes,
and measured again when one appeared during its run (32 times in this
run). The checks cover only the cores measured, and hence the third level
of the cache, which core 178 shares with 7 others, may have been shared
with other programs for part of the run. In each benchmark, a cell is the
median of 11 runs, and the clock does not include the building of the
input.

A row takes the structure of ADS that is compared with the most libraries
in its benchmark. It gives the time of the standard library divided by
that of ADS, and the same ratio for the strongest library, i.e., the one
of the smallest median (above 1 when ADS is faster). Both are the median
and the range over the cells of the benchmark, i.e., its cases (e.g.,
random, sorted or few distinct keys for the sorts) and its sizes ($10^5$
and $10^6$ items for the containers); when a library has more than one
candidate, a cell takes the fastest of them (e.g., the faster of IPS4o and
IPS2Ra). The first structure of each benchmark was run a second time (the
rows "A/A" of the tables below): over 2116 cells, the two runs differ by 0.3% in the median and by 2.1% at the 90th percentile, and
the latter is the band $b$ of the noise used below. Larger differences, up
to 38%, are in cells below one nanosecond per item (the parallel sorts of
TBB on sorted keys) or of a few nanoseconds (the visits of Roaring), where
they are the resolution of the clock, and in the rank errors of
`MultiQueue`, which vary from run to run by their nature.

The column after each range is the verdict against this band. It is +
when the range lies above $1 + b$, i.e., ADS is faster than the noise in
every cell, and − when the range lies below $1 / ( 1 + b )$, i.e., ADS is
slower in every cell. It is ≈ when the median is between $1 / ( 1 + b )$
and $1 + b$, even if some cells fall outside, and ± otherwise, i.e., when
the median is outside the band but some cell is not (usually, ADS is then
faster in some cells and slower in others). Over the 879 comparisons of
the tables below (each structure of ADS against each library of its
benchmark), there are 402 +, 50 −, 170 ≈ and 257 ±; these counts include
the pair, since dropped, of the default `DirectAccessCodes` (optimal widths)
against the `dac_vector` of sdsl of fixed widths, a − between two points of
the curve of space and time, and are to be counted again at the next run.

<table>
<tr><th>benchmark</th><th>ADS</th><th>std: median</th><th>range</th><th></th><th>strongest</th><th>median</th><th>range</th><th></th></tr>
<tr><td>sort double</td><td><code>ADS::sort</code></td><td align="right">28</td><td align="right">14&nbsp;to&nbsp;73</td><td align="center">+</td><td>scandum</td><td align="right">3.20</td><td align="right">0.95&nbsp;to&nbsp;4.87</td><td align="center">±</td></tr>
<tr><td>sort int64</td><td><code>ADS::sort</code></td><td align="right">27</td><td align="right">9.37&nbsp;to&nbsp;66</td><td align="center">+</td><td>scandum</td><td align="right">2.55</td><td align="right">0.95&nbsp;to&nbsp;3.52</td><td align="center">±</td></tr>
<tr><td>sort record</td><td><code>ADS::sort</code></td><td align="right">5.89</td><td align="right">1.87&nbsp;to&nbsp;28</td><td align="center">+</td><td>IPS4o</td><td align="right">1.12</td><td align="right">0.71&nbsp;to&nbsp;12</td><td align="center">±</td></tr>
<tr><td>sort string</td><td><code>ADS::sort</code></td><td align="right">7.51</td><td align="right">5.00&nbsp;to&nbsp;9.76</td><td align="center">+</td><td>ska_sort</td><td align="right">2.34</td><td align="right">1.17&nbsp;to&nbsp;2.84</td><td align="center">+</td></tr>
<tr><td>sort uint32</td><td><code>ADS::sort</code></td><td align="right">40</td><td align="right">8.78&nbsp;to&nbsp;114</td><td align="center">+</td><td>vqsort</td><td align="right">2.41</td><td align="right">0.97&nbsp;to&nbsp;42</td><td align="center">±</td></tr>
<tr><td>dictionaries</td><td><code>ADS::FlatHashTable</code></td><td align="right">5.18</td><td align="right">2.71&nbsp;to&nbsp;7.98</td><td align="center">+</td><td>Boost</td><td align="right">0.93</td><td align="right">0.73&nbsp;to&nbsp;2.11</td><td align="center">±</td></tr>
<tr><td>priority</td><td><code>ADS::DaryHeap d=4</code></td><td align="right">1.10</td><td align="right">0.90&nbsp;to&nbsp;2.02</td><td align="center">±</td><td>Boost</td><td align="right">1.02</td><td align="right">0.98&nbsp;to&nbsp;2.07</td><td align="center">≈</td></tr>
<tr><td>sequences</td><td><code>ADS::ArraySequence</code></td><td align="right">1.03</td><td align="right">0.99&nbsp;to&nbsp;1.12</td><td align="center">±</td><td>Boost</td><td align="right">1.00</td><td align="right">0.95&nbsp;to&nbsp;1.52</td><td align="center">≈</td></tr>
<tr><td>memory</td><td><code>ADS::ObjectPool</code></td><td align="right">8.92</td><td align="right">3.62&nbsp;to&nbsp;14</td><td align="center">+</td><td>Boost</td><td align="right">1.68</td><td align="right">1.16&nbsp;to&nbsp;11</td><td align="center">+</td></tr>
<tr><td>allocators</td><td><code>ADS::PoolAllocator concurrent</code></td><td align="right">1.61</td><td align="right">1.24&nbsp;to&nbsp;1.90</td><td align="center">+</td><td>mimalloc</td><td align="right">0.97</td><td align="right">0.81&nbsp;to&nbsp;1.54</td><td align="center">±</td></tr>
<tr><td>positions</td><td><code>ADS::PositionIndex</code></td><td align="right">1.52</td><td align="right">0.73&nbsp;to&nbsp;2.43</td><td align="center">±</td><td>Boost</td><td align="right">1.07</td><td align="right">1.02&nbsp;to&nbsp;1.72</td><td align="center">±</td></tr>
<tr><td>assembly</td><td><code>ADS::assembleCsc</code></td><td align="right">27</td><td align="right">20&nbsp;to&nbsp;48</td><td align="center">+</td><td>Eigen</td><td align="right">1.31</td><td align="right">1.00&nbsp;to&nbsp;1.68</td><td align="center">±</td></tr>
<tr><td>fingerprints</td><td><code>ADS::rowFingerprint</code></td><td align="right">5.55</td><td align="right">3.18&nbsp;to&nbsp;8.41</td><td align="center">+</td><td>Boost</td><td align="right">7.01</td><td align="right">1.89&nbsp;to&nbsp;9.87</td><td align="center">+</td></tr>
<tr><td>bignum</td><td><code>ADS::BigInteger</code></td><td></td><td></td><td></td><td>GMP</td><td align="right">1.00</td><td align="right">0.79&nbsp;to&nbsp;1.12</td><td align="center">≈</td></tr>
<tr><td>hash functions</td><td><code>ADS::FastHash</code></td><td align="right">2.44</td><td align="right">1.94&nbsp;to&nbsp;6.11</td><td align="center">+</td><td>Abseil</td><td align="right">0.97</td><td align="right">0.82&nbsp;to&nbsp;1.73</td><td align="center">±</td></tr>
<tr><td>hash maps</td><td><code>ADS::FlatHashTable</code></td><td align="right">4.37</td><td align="right">1.69&nbsp;to&nbsp;22</td><td align="center">+</td><td>unordered_dense</td><td align="right">1.00</td><td align="right">0.07&nbsp;to&nbsp;2.03</td><td align="center">≈</td></tr>
<tr><td>filters</td><td><code>ADS::CuckooFilter 8</code></td><td></td><td></td><td></td><td>fastfilter</td><td align="right">1.89</td><td align="right">1.28&nbsp;to&nbsp;3.35</td><td align="center">+</td></tr>
<tr><td>perfect hashing</td><td><code>ADS::MinimalPerfectHash</code></td><td></td><td></td><td></td><td>PTHash</td><td align="right">1.38</td><td align="right">1.31&nbsp;to&nbsp;1.45</td><td align="center">+</td></tr>
<tr><td>search</td><td><code>ADS::StringSearcher</code></td><td align="right">4.76</td><td align="right">0.28&nbsp;to&nbsp;78</td><td align="center">±</td><td>libc</td><td align="right">3.41</td><td align="right">0.31&nbsp;to&nbsp;31</td><td align="center">±</td></tr>
<tr><td>suffix array</td><td><code>ADS::suffixArray</code></td><td></td><td></td><td></td><td>libsais</td><td align="right">1.21</td><td align="right">0.86&nbsp;to&nbsp;12</td><td align="center">±</td></tr>
<tr><td>lcp</td><td><code>ADS::lcpArrayPhi</code></td><td></td><td></td><td></td><td>libsais</td><td align="right">1.08</td><td align="right">0.77&nbsp;to&nbsp;1.18</td><td align="center">±</td></tr>
<tr><td>edit distance</td><td><code>ADS::levenshtein</code></td><td></td><td></td><td></td><td>rapidfuzz</td><td align="right">1.63</td><td align="right">0.97&nbsp;to&nbsp;141</td><td align="center">±</td></tr>
<tr><td>lcs</td><td><code>ADS::lcsLength</code></td><td></td><td></td><td></td><td>rapidfuzz</td><td align="right">1.30</td><td align="right">1.12&nbsp;to&nbsp;1.39</td><td align="center">+</td></tr>
<tr><td>approximate search</td><td><code>ADS::approximateMatches</code></td><td></td><td></td><td></td><td>edlib</td><td align="right">1.39</td><td align="right">1.01&nbsp;to&nbsp;1.81</td><td align="center">±</td></tr>
<tr><td>gcd</td><td><code>ADS::binaryGcd</code></td><td align="right">1.41</td><td align="right">0.71&nbsp;to&nbsp;2.12</td><td align="center">±</td><td>Boost</td><td align="right">1.12</td><td align="right">1.08&nbsp;to&nbsp;1.17</td><td align="center">+</td></tr>
<tr><td>powmod</td><td><code>ADS::powMod</code></td><td></td><td></td><td></td><td>hurchalla</td><td align="right">0.87</td><td align="right">0.86&nbsp;to&nbsp;0.95</td><td align="center">−</td></tr>
<tr><td>isprime</td><td><code>ADS::isPrime</code></td><td></td><td></td><td></td><td>hurchalla</td><td align="right">0.92</td><td align="right">0.91&nbsp;to&nbsp;0.94</td><td align="center">−</td></tr>
<tr><td>factorize</td><td><code>ADS::factorize</code></td><td></td><td></td><td></td><td>hurchalla</td><td align="right">0.91</td><td align="right">0.88&nbsp;to&nbsp;1.00</td><td align="center">±</td></tr>
<tr><td>generators</td><td><code>ADS::Xoshiro256</code></td><td align="right">2.23</td><td align="right">2.16&nbsp;to&nbsp;2.30</td><td align="center">+</td><td>PCG</td><td align="right">1.18</td><td align="right">1.14&nbsp;to&nbsp;1.22</td><td align="center">+</td></tr>
<tr><td>discrete</td><td><code>ADS::AliasTable</code></td><td align="right">12</td><td align="right">6.78&nbsp;to&nbsp;17</td><td align="center">+</td><td>Boost</td><td align="right">1.97</td><td align="right">1.87&nbsp;to&nbsp;2.05</td><td align="center">+</td></tr>
<tr><td>bounded</td><td><code>ADS::uniformBelow</code></td><td align="right">1.12</td><td align="right">1.12&nbsp;to&nbsp;1.12</td><td align="center">+</td><td>Boost</td><td align="right">1.76</td><td align="right">1.75&nbsp;to&nbsp;1.77</td><td align="center">+</td></tr>
<tr><td>shuffle</td><td><code>ADS::shuffleFast</code></td><td align="right">1.18</td><td align="right">1.10&nbsp;to&nbsp;1.26</td><td align="center">+</td><td></td><td></td><td></td><td></td></tr>
<tr><td>sampling</td><td><code>ADS::sampleBySkips</code></td><td align="right">66</td><td align="right">7.50&nbsp;to&nbsp;9860</td><td align="center">+</td><td></td><td></td><td></td><td></td></tr>
<tr><td>queue</td><td><code>ADS::RingDeque</code></td><td align="right">1.57</td><td align="right">1.41&nbsp;to&nbsp;1.58</td><td align="center">+</td><td>Boost</td><td align="right">1.52</td><td align="right">1.00&nbsp;to&nbsp;2.11</td><td align="center">±</td></tr>
<tr><td>deque</td><td><code>ADS::RingDeque</code></td><td align="right">1.09</td><td align="right">1.09&nbsp;to&nbsp;1.10</td><td align="center">+</td><td>Boost</td><td align="right">0.96</td><td align="right">0.96&nbsp;to&nbsp;0.96</td><td align="center">−</td></tr>
<tr><td>stack</td><td><code>ADS::RingDeque</code></td><td align="right">0.95</td><td align="right">0.95&nbsp;to&nbsp;0.95</td><td align="center">−</td><td>Boost</td><td align="right">2.17</td><td align="right">1.97&nbsp;to&nbsp;2.37</td><td align="center">+</td></tr>
<tr><td>spsc</td><td><code>ADS::SPSCQueue</code></td><td></td><td></td><td></td><td>rigtorp</td><td align="right">0.94</td><td align="right">0.69&nbsp;to&nbsp;1.05</td><td align="center">±</td></tr>
<tr><td>mpsc</td><td><code>ADS::MPSCInbox</code></td><td></td><td></td><td></td><td>moodycamel</td><td align="right">0.34</td><td align="right">0.30&nbsp;to&nbsp;0.38</td><td align="center">−</td></tr>
<tr><td>hull</td><td><code>ADS::convexHull</code></td><td></td><td></td><td></td><td>CGAL</td><td align="right">4.56</td><td align="right">2.93&nbsp;to&nbsp;8.44</td><td align="center">+</td></tr>
<tr><td>gemm</td><td><code>ADS::gemm</code></td><td></td><td></td><td></td><td>OpenBLAS</td><td align="right">1.00</td><td align="right">1.00&nbsp;to&nbsp;1.01</td><td align="center">≈</td></tr>
<tr><td>transpose</td><td><code>ADS::transpose</code></td><td></td><td></td><td></td><td>Eigen</td><td align="right">1.78</td><td align="right">0.96&nbsp;to&nbsp;2.88</td><td align="center">±</td></tr>
<tr><td>spmv</td><td><code>ADS::CsrMatrix</code></td><td></td><td></td><td></td><td>Eigen</td><td align="right">1.10</td><td align="right">0.92&nbsp;to&nbsp;1.20</td><td align="center">±</td></tr>
<tr><td>sptranspose</td><td><code>ADS::CsrMatrix</code></td><td></td><td></td><td></td><td>Eigen</td><td align="right">1.03</td><td align="right">0.72&nbsp;to&nbsp;1.72</td><td align="center">±</td></tr>
<tr><td>bitvector</td><td><code>ADS::RankSelect</code></td><td></td><td></td><td></td><td>sdsl</td><td align="right">1.13</td><td align="right">0.19&nbsp;to&nbsp;27</td><td align="center">±</td></tr>
<tr><td>rrr</td><td><code>ADS::RRRBitVector</code></td><td></td><td></td><td></td><td>sdsl</td><td align="right">1.24</td><td align="right">0.83&nbsp;to&nbsp;7.63</td><td align="center">±</td></tr>
<tr><td>eliasfano</td><td><code>ADS::EliasFano</code></td><td></td><td></td><td></td><td>sux</td><td align="right">0.91</td><td align="right">0.72&nbsp;to&nbsp;8.23</td><td align="center">±</td></tr>
<tr><td>parentheses</td><td><code>ADS::BalancedParentheses</code></td><td></td><td></td><td></td><td>succinct</td><td align="right">1.33</td><td align="right">1.01&nbsp;to&nbsp;16</td><td align="center">±</td></tr>
<tr><td>wavelet</td><td><code>ADS::WaveletMatrix</code></td><td></td><td></td><td></td><td>sdsl</td><td align="right">1.27</td><td align="right">0.89&nbsp;to&nbsp;11</td><td align="center">±</td></tr>
<tr><td>dac</td><td><code>ADS::DirectAccessCodes b=8</code></td><td></td><td></td><td></td><td>sdsl</td><td align="right">1.04</td><td align="right">1.01&nbsp;to&nbsp;1.34</td><td align="center">±</td></tr>
<tr><td>entropy</td><td><code>ADS::huffmanCompress</code></td><td></td><td></td><td></td><td>huff0</td><td align="right">0.96</td><td align="right">0.87&nbsp;to&nbsp;1.36</td><td align="center">±</td></tr>
<tr><td>integers</td><td><code>ADS::binaryPack</code></td><td></td><td></td><td></td><td>FastPFor</td><td align="right">0.97</td><td align="right">0.82&nbsp;to&nbsp;13</td><td align="center">±</td></tr>
<tr><td>bwt</td><td><code>ADS::bwt</code></td><td></td><td></td><td></td><td>libsais</td><td align="right">0.85</td><td align="right">0.72&nbsp;to&nbsp;0.87</td><td align="center">−</td></tr>
<tr><td>rindex</td><td><code>ADS::RIndex</code></td><td></td><td></td><td></td><td>sdsl</td><td align="right">2.36</td><td align="right">0.21&nbsp;to&nbsp;16</td><td align="center">±</td></tr>
<tr><td>fmindex</td><td><code>ADS::FMIndex</code></td><td></td><td></td><td></td><td>sdsl</td><td align="right">1.49</td><td align="right">0.50&nbsp;to&nbsp;3.29</td><td align="center">±</td></tr>
<tr><td>lz</td><td><code>ADS::lzssParseHashed</code></td><td></td><td></td><td></td><td>LZ4</td><td align="right">0.07</td><td align="right">0.06&nbsp;to&nbsp;0.10</td><td align="center">−</td></tr>
<tr><td>space</td><td><code>ADS::RankSelect</code></td><td></td><td></td><td></td><td>pasta</td><td align="right">0.68</td><td align="right">0.66&nbsp;to&nbsp;0.70</td><td align="center">−</td></tr>
<tr><td>multiway merge</td><td><code>ADS::multiwayMerge</code></td><td align="right">2.39</td><td align="right">1.87&nbsp;to&nbsp;3.30</td><td align="center">+</td><td>tlx</td><td align="right">1.72</td><td align="right">0.96&nbsp;to&nbsp;2.03</td><td align="center">±</td></tr>
<tr><td>book mergesort</td><td><code>ADS::FlatLoserTree</code></td><td align="right">1.25</td><td align="right">1.17&nbsp;to&nbsp;1.30</td><td align="center">+</td><td>Boost</td><td align="right">1.11</td><td align="right">1.07&nbsp;to&nbsp;1.16</td><td align="center">+</td></tr>
<tr><td>bfs</td><td><code>ADS StaticGraph ArrayQueue</code></td><td align="right">1.05</td><td align="right">0.81&nbsp;to&nbsp;1.65</td><td align="center">±</td><td>Boost</td><td align="right">0.98</td><td align="right">0.80&nbsp;to&nbsp;1.02</td><td align="center">±</td></tr>
<tr><td>bfm</td><td><code>ADS StaticGraph ArrayQueue</code></td><td align="right">1.05</td><td align="right">0.93&nbsp;to&nbsp;1.05</td><td align="center">±</td><td>Boost</td><td align="right">0.93</td><td align="right">0.92&nbsp;to&nbsp;1.05</td><td align="center">±</td></tr>
<tr><td>scc</td><td><code>ADS StaticGraph</code></td><td align="right">1.04</td><td align="right">1.02&nbsp;to&nbsp;1.10</td><td align="center">±</td><td>Boost</td><td align="right">1.06</td><td align="right">1.01&nbsp;to&nbsp;1.10</td><td align="center">±</td></tr>
<tr><td>kruskal</td><td><code>ADS UnionFind</code></td><td></td><td></td><td></td><td>Boost</td><td align="right">1.02</td><td align="right">1.00&nbsp;to&nbsp;1.07</td><td align="center">≈</td></tr>
<tr><td>union-find</td><td><code>ADS UnionFind</code></td><td></td><td></td><td></td><td>Boost</td><td align="right">1.10</td><td align="right">1.09&nbsp;to&nbsp;1.10</td><td align="center">+</td></tr>
<tr><td>dijkstra</td><td><code>ADS StaticGraph IndexedDaryHeap<4></code></td><td align="right">2.79</td><td align="right">1.25&nbsp;to&nbsp;4.73</td><td align="center">+</td><td>Boost</td><td align="right">1.51</td><td align="right">0.99&nbsp;to&nbsp;1.93</td><td align="center">±</td></tr>
<tr><td>prim</td><td><code>ADS StaticGraph IndexedDaryHeap<4></code></td><td align="right">4.41</td><td align="right">2.22&nbsp;to&nbsp;6.14</td><td align="center">+</td><td>Boost</td><td align="right">1.55</td><td align="right">0.92&nbsp;to&nbsp;2.17</td><td align="center">±</td></tr>
<tr><td>concurrent maps</td><td><code>ADS::ConcurrentCuckooTable</code></td><td align="right">2.68</td><td align="right">1.51&nbsp;to&nbsp;9.46</td><td align="center">+</td><td>Boost</td><td align="right">0.91</td><td align="right">0.58&nbsp;to&nbsp;1.37</td><td align="center">±</td></tr>
<tr><td>popcount</td><td><code>ADS::popcount</code></td><td align="right">0.84</td><td align="right">0.84&nbsp;to&nbsp;0.84</td><td align="center">−</td><td>libpopcnt</td><td align="right">0.83</td><td align="right">0.82&nbsp;to&nbsp;0.85</td><td align="center">−</td></tr>
<tr><td>morton</td><td><code>ADS::mortonEncode</code></td><td></td><td></td><td></td><td>libmorton</td><td align="right">1.31</td><td align="right">1.07&nbsp;to&nbsp;1.55</td><td align="center">+</td></tr>
<tr><td>permutations</td><td><code>ADS::forEachPermutation</code></td><td align="right">2.12</td><td align="right">2.10&nbsp;to&nbsp;2.14</td><td align="center">+</td><td>Hinnant</td><td align="right">2.14</td><td align="right">2.11&nbsp;to&nbsp;2.16</td><td align="center">+</td></tr>
<tr><td>combinations</td><td><code>ADS::forEachCombination</code></td><td align="right">6.42</td><td align="right">6.21&nbsp;to&nbsp;33</td><td align="center">+</td><td>Hinnant</td><td align="right">2.23</td><td align="right">1.92&nbsp;to&nbsp;2.26</td><td align="center">+</td></tr>
<tr><td>exact cover</td><td><code>ADS::FastExactCover</code></td><td></td><td></td><td></td><td>Knuth</td><td align="right">0.99</td><td align="right">0.90&nbsp;to&nbsp;1.07</td><td align="center">≈</td></tr>
<tr><td>book cdcl</td><td><code>ADS::DaryHeap d=4</code></td><td align="right">1.01</td><td align="right">1.01&nbsp;to&nbsp;1.02</td><td align="center">≈</td><td>Boost</td><td align="right">0.99</td><td align="right">0.99&nbsp;to&nbsp;0.99</td><td align="center">≈</td></tr>
<tr><td>book a-star</td><td><code>ADS::FlatHashTable</code></td><td align="right">1.15</td><td align="right">1.15&nbsp;to&nbsp;1.15</td><td align="center">+</td><td>Boost</td><td align="right">0.98</td><td align="right">0.97&nbsp;to&nbsp;0.98</td><td align="center">±</td></tr>
<tr><td>book subset sum</td><td><code>ADS::BitVector</code></td><td align="right">1.60</td><td align="right">1.60&nbsp;to&nbsp;1.61</td><td align="center">+</td><td>Boost</td><td align="right">0.95</td><td align="right">0.95&nbsp;to&nbsp;0.95</td><td align="center">−</td></tr>
<tr><td>ordered</td><td><code>ADS::BTreeMap</code></td><td align="right">10</td><td align="right">3.09&nbsp;to&nbsp;77</td><td align="center">+</td><td>Abseil</td><td align="right">2.45</td><td align="right">0.97&nbsp;to&nbsp;7.17</td><td align="center">±</td></tr>
<tr><td>array search</td><td><code>ADS::SPlusTree</code></td><td align="right">6.30</td><td align="right">3.61&nbsp;to&nbsp;9.47</td><td align="center">+</td><td>Khuong-Morin</td><td align="right">2.41</td><td align="right">1.76&nbsp;to&nbsp;3.23</td><td align="center">+</td></tr>
<tr><td>select</td><td><code>ADS::nthElement</code></td><td align="right">6.34</td><td align="right">1.17&nbsp;to&nbsp;14</td><td align="center">+</td><td>miniselect</td><td align="right">1.51</td><td align="right">0.69&nbsp;to&nbsp;6.92</td><td align="center">±</td></tr>
<tr><td>rmq</td><td><code>ADS::WordRangeMinimum</code></td><td></td><td></td><td></td><td>sdsl</td><td align="right">1.15</td><td align="right">0.74&nbsp;to&nbsp;28</td><td align="center">±</td></tr>
<tr><td>intersection</td><td><code>ADS::intersect</code></td><td align="right">9.24</td><td align="right">2.26&nbsp;to&nbsp;68</td><td align="center">+</td><td>Lemire</td><td align="right">1.21</td><td align="right">0.80&nbsp;to&nbsp;2.28</td><td align="center">±</td></tr>
<tr><td>mfset</td><td><code>ADS::RemUnionFind</code></td><td></td><td></td><td></td><td>Boost</td><td align="right">1.02</td><td align="right">0.82&nbsp;to&nbsp;7.17</td><td align="center">≈</td></tr>
<tr><td>boolset</td><td><code>ADS::BoolSet</code></td><td></td><td></td><td></td><td>Roaring</td><td align="right">1.99</td><td align="right">1.59&nbsp;to&nbsp;14</td><td align="center">+</td></tr>
<tr><td>bitmap</td><td><code>ADS::RoaringBitmap</code></td><td></td><td></td><td></td><td>Roaring</td><td align="right">1.23</td><td align="right">0.32&nbsp;to&nbsp;11</td><td align="center">±</td></tr>
<tr><td>tries</td><td><code>ADS::AdaptiveRadixTree</code></td><td align="right">1.26</td><td align="right">0.80&nbsp;to&nbsp;4.67</td><td align="center">±</td><td>libart</td><td align="right">1.11</td><td align="right">0.77&nbsp;to&nbsp;1.59</td><td align="center">±</td></tr>
</table>

`ADS::sort()` is faster than `std::sort` in all the cells, by 5.9 to 40
times in the median of each type of key, the radix sorts accounting for
most of it. It is also faster than the strongest of the other libraries
in the median of each type, by 1.1 to 3.2 times (scandum on the 64-bit
numbers, vqsort on the 32-bit integers, ska_sort on the strings and IPS4o
on the records), although these tie or win on some cells (e.g., IPS4o is
up to 1.4 times faster on the records). In several other benchmarks the
engineered structures are ahead by 1.3 to 2.5 times in the median, e.g.,
the B-tree against that of Abseil, the S+-tree against that of Khuong and
Morin, the selection against miniselect and the multiway merge against
tlx. So are the cuckoo filters against fastfilter, `BoolSet` against
Roaring, the transposes and the assembly of sparse matrices against Eigen,
the edit distances against rapidfuzz and edlib, and the alias table, the
stack and the shortest paths and spanning trees against Boost. Also,
`intersect()` and `suffixArray()` are 1.21 times faster than the SIMD
intersections of Lemire and than libsais in the median (with cells down to
0.80 and 0.86, respectively), `MinimalPerfectHash` answers 1.38 times
faster than PTHash, and the convex hull is 4.6 times faster than that of
CGAL.

On the graphs, the union-find, the sequences, the priority queues, the LCP
arrays, the products of sparse matrices and the hash maps, ADS is usually
within 10% of the other libraries. For instance, `FlatHashTable` ties
`boost::unordered_flat_map` in the median of the hash maps (1.03), with cells
from 1.7 times slower to 2 times faster, and `FastHash` ties the hash of Abseil
(0.97). It is fair to remark, however, that ADS loses where the other libraries
have kernels engineered for one task. LZ4 parses and decodes 12 to 14 times
faster than the LZSS of ADS, and the queue of moodycamel is 2.9 times faster
than `MPSCInbox`; also, sdsl accesses its direct access codes 1.9 times faster
than `DirectAccessCodes` (which ties it when given $b = 8$). The prefix filter
of fastfilter answers 1.5 times faster than `PrefixFilter` (which is
deprecated, the `CuckooFilter` of ADS being faster than it on the same cells),
libsais builds the BWT 1.2 times faster than `bwt()`, and the modular
arithmetic of hurchalla is 1.09 to 1.15 times faster on `powMod()` and
`isPrime()`. Finally, `ConcurrentCuckooTable` is 1.1 times slower than the
concurrent map of Boost in the median, and, somewhat unexpectedly,
`ADS::popcount()` is 1.2 times slower than `std::popcount` on arrays. The
tables of all the structures, those of the book included, follow, and the
raw file of the run is in this folder.

### The parallel algorithms

The benchmark of the parallel algorithms,
[`bench/parallel.cpp`](../bench/parallel.cpp), runs each of them on 1, 2, 4 and
8 threads. Its competitors are the parallel versions of oneTBB, of
`std::execution` (libstdc++ on oneTBB), of the parallel mode of libstdc++,
of OpenMP, of ParlayLib, of IPS4o and IPS2Ra, of FastFlow (its
`ParallelFor`, `ParallelForReduce` and `ff_DC`), of tlx, of Eigen and
OpenBLAS and of the GAP benchmark suite. For the hash tables, they are the
concurrent tables of oneTBB, libcuckoo, ParlayLib and growt, and for the
priority queues the concurrent one of oneTBB, the reference MultiQueue of
Williams, Sanders and Dementiev and the k-LSM. For the branch-and-bound by
best first, they are a `std::priority_queue` under a lock per worker, of
which a thief takes half, and the shared queues of oneTBB and of ADS. Each
structure runs in a separate process, since the threads that a runtime keeps
spinning between its calls may slow down the next structure. This benchmark
was run once on cores 184 to 191 of the same EPYC 9654,
which share the third level of the cache, with their SMT siblings left idle,
11 runs per cell and the same checks on the other processes.

All the ratios below are those of 8 threads, i.e., the time of the library
divided by that of the pool of ADS (the median, and the range over the cells
in parentheses). In the median, the sorts of ADS are faster than oneTBB,
`std::execution` and the parallel mode of libstdc++ by 1.8 to 4.6 times, and
than ParlayLib by 1.6 to 3.9 times. Against IPS4o they are on a par on
64-bit integers (1.01, 0.23 to 3.98), 1.4 times faster on doubles and 1.1
times slower on strings (0.89, 0.38 to 0.94). The stable sorts are 1.7 to
5.9 times faster than those of ParlayLib, `std::execution` and the parallel
mode. Furthermore, the parallel `multiwayMerge()` is 1.5 to 1.6 times faster
than those of tlx and libstdc++, and the LCP array 1.9 times faster than
that of ParlayLib. In addition, the prefix sums are 1.2 to 1.4 times
faster than those of OpenMP, ParlayLib and oneTBB, since they read the input
once. The parallel builds of the wavelet matrix and of the Huffman wavelet
tree are 40 and 9 times faster than the sequential ones of sdsl. Also,
`gemm()` is on a par with OpenBLAS, which it calls, and the delta-stepping
with that of the GAP benchmark suite (1.02, 0.58 to 1.91). It is fair to
remark, however, that the visit in breadth of the GAP benchmark suite, which
follows the same algorithm, is 1.7 times faster than `bfsDistances()` (0.59,
0.50 to 0.65). Similarly, the reduction and the map of OpenMP are 1.2 to 1.3
times faster than those of the pool (0.78 and 0.84, on 2 cells each). In the
hash tables, the open addressing of ParlayLib (on keys only) inserts and
finds keys about 3 times faster than `ConcurrentCuckooTable` (0.36 and
0.34). The cuckoo table of ADS is also 1.3 times slower than libcuckoo and
oneTBB when the table grows, but faster than both on the other operations
(1.05 to 4.2). On the executor of oneTBB the same algorithms run within a
few percent of the pool, and on those of OpenMP and FastFlow too in most
cells. However, the sorts of strings are about 1.8 times faster on these two
executors than on the pool (0.52 to 0.56), and so are the visit in breadth
and the connected components, by 1.4 to 1.8 times (0.57 to 0.74).

## The run

- machine: AMD EPYC 9654 96-Core Processor
- cores: 384
- compiler: g++ (Ubuntu 13.3.0-6ubuntu2~24.04.1) 13.3.0
- load: 9.33 8.90 9.53
- date: 2026-11-22T02:28:03+00:00
- core: 178
- runs: 11
- processes: one per structure
- text: words of a Zipf law
- load at the end: 227.53 226.85 223.51

**sort uint32** (noise A/A at most 1%)

| | random, n = 100000 | sorted, n = 100000 | reversed, n = 100000 | few, n = 100000 | organ, n = 100000 | runs16, n = 100000 | random, n = 1000000 | sorted, n = 1000000 | reversed, n = 1000000 | few, n = 1000000 | organ, n = 1000000 | runs16, n = 1000000 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| std::sort | 46.1 | 6.97 | 4.73 | 18 | 31.5 | 26.8 | 55.5 | 8.03 | 5.44 | 18.8 | 39.2 | 28.5 |
| std::stable_sort | 54.1 (1.2) | 5.53 (0.79) | 8.6 (1.8) | 25.5 (1.4) | 7.38 (0.23) | 6.44 (0.24) | 65.7 (1.2) | 6.96 (0.87) | 10.2 (1.9) | 27 (1.4) | 8.57 (0.22) | 7.99 (0.28) |
| ADS::sort | 2.45 (0.053) | 0.0689 (0.0099) | 0.107 (0.023) | 0.55 (0.031) | 0.685 (0.022) | 2.78 (0.1) | 2.9 (0.052) | 0.0702 (0.0087) | 0.0941 (0.017) | 0.538 (0.029) | 0.691 (0.018) | 3.25 (0.11) |
| ADS::stableSort | 2.45 (0.053) | 0.0673 (0.0097) | 0.102 (0.022) | 0.529 (0.029) | 0.681 (0.022) | 2.79 (0.1) | 2.9 (0.052) | 0.0706 (0.0088) | 0.0937 (0.017) | 0.544 (0.029) | 0.692 (0.018) | 3.25 (0.11) |
| pdqSort | 20.5 (0.44) | 0.683 (0.098) | 1.4 (0.3) | 3.7 (0.21) | 21.3 (0.67) | 21.2 (0.79) | 22.6 (0.41) | 0.686 (0.085) | 1.41 (0.26) | 4.97 (0.26) | 24 (0.61) | 23.3 (0.82) |
| sampleSort | 22.5 (0.49) | 16.2 (2.3) | 19.5 (4.1) | 4.34 (0.24) | 15.2 (0.48) | 21.1 (0.79) | 21.1 (0.38) | 15 (1.9) | 18.3 (3.4) | 4.32 (0.23) | 17.4 (0.44) | 20.9 (0.73) |
| dualPivotQuickSort | 50.8 (1.1) | 6.07 (0.87) | 6.26 (1.3) | 16.1 (0.89) | 16.7 (0.53) | 26.1 (0.97) | 61.7 (1.1) | 7.03 (0.88) | 6.98 (1.3) | 16.5 (0.87) | 17.9 (0.46) | 28 (0.98) |
| threeWayQuickSort | 59.4 (1.3) | 23.6 (3.4) | 24 (5.1) | 14.3 (0.8) | 24.9 (0.79) | 36.1 (1.3) | 73.8 (1.3) | 27.9 (3.5) | 27.7 (5.1) | 14.4 (0.77) | 30.5 (0.78) | 40.4 (1.4) |
| quickSortTuned | 50.7 (1.1) | 7.38 (1.1) | 10.4 (2.2) | 22.3 (1.2) | 33.3 (1.1) | 29 (1.1) | 61.4 (1.1) | 8.69 (1.1) | 12.4 (2.3) | 23.1 (1.2) | 42.6 (1.1) | 31.3 (1.1) |
| powerSort | 48.1 (1) | 0.283 (0.041) | 0.425 (0.09) | 46.3 (2.6) | 1.03 (0.033) | 2.85 (0.11) | 55.7 (1) | 0.284 (0.035) | 0.431 (0.079) | 53.4 (2.8) | 1.04 (0.026) | 2.88 (0.1) |
| mergeSort | 67.6 (1.5) | 3.17 (0.45) | 18.9 (4) | 33.8 (1.9) | 11.6 (0.37) | 9.36 (0.35) | 81.9 (1.5) | 3 (0.37) | 23.9 (4.4) | 36.3 (1.9) | 14 (0.36) | 9.27 (0.33) |
| heapsort | 84.2 (1.8) | 47.5 (6.8) | 50.8 (11) | 55 (3.1) | 50.9 (1.6) | 66.1 (2.5) | 111 (2) | 49.2 (6.1) | 53.7 (9.9) | 57.5 (3.1) | 55.2 (1.4) | 77.6 (2.7) |
| shellSort | 95.1 (2.1) | 13.5 (1.9) | 15.9 (3.4) | 35.2 (2) | 18 (0.57) | 39.5 (1.5) |  |  |  |  |  |  |
| boost::pdqsort | 19.3 (0.42) | 0.682 (0.098) | 1.33 (0.28) | 3.57 (0.2) | 20.2 (0.64) | 20.1 (0.75) | 21.5 (0.39) | 0.684 (0.085) | 1.35 (0.25) | 5.03 (0.27) | 22.9 (0.58) | 22.5 (0.79) |
| boost::spinsort | 49.8 (1.1) | 0.283 (0.041) | 0.348 (0.074) | 22.8 (1.3) | 1.21 (0.038) | 3.87 (0.14) | 62 (1.1) | 0.271 (0.034) | 0.335 (0.062) | 24.4 (1.3) | 1.19 (0.03) | 4.16 (0.15) |
| boost::flat_stable_sort | 54.2 (1.2) | 0.283 (0.041) | 0.321 (0.068) | 27.2 (1.5) | 1.94 (0.062) | 8.98 (0.34) | 67.8 (1.2) | 0.273 (0.034) | 0.337 (0.062) | 29.3 (1.6) | 1.84 (0.047) | 7.57 (0.27) |
| ips4o | 19.5 (0.42) | 0.271 (0.039) | 0.345 (0.073) | 3.22 (0.18) | 16.7 (0.53) | 18.3 (0.68) | 21.9 (0.4) | 0.271 (0.034) | 0.347 (0.064) | 3.19 (0.17) | 18.6 (0.47) | 21.5 (0.75) |
| ips2ra | 14.4 (0.31) | 5.62 (0.81) | 5.84 (1.2) | 1.69 (0.094) | 5.53 (0.18) | 8.43 (0.31) | 12.4 (0.22) | 5.66 (0.71) | 5.62 (1) | 1.63 (0.086) | 6.3 (0.16) | 7.83 (0.27) |
| ska_sort | 14.2 (0.31) | 6.26 (0.9) | 7.23 (1.5) | 2.94 (0.16) | 6.6 (0.21) | 9.04 (0.34) | 15.2 (0.27) | 5.96 (0.74) | 8.24 (1.5) | 2.95 (0.16) | 7.2 (0.18) | 9.79 (0.34) |
| crumsort | 14.2 (0.31) | 0.0893 (0.013) | 0.154 (0.033) | 2.59 (0.14) | 1.7 (0.054) | 7.15 (0.27) | 16.3 (0.29) | 0.0765 (0.0095) | 0.14 (0.026) | 2.56 (0.14) | 1.81 (0.046) | 7.48 (0.26) |
| fluxsort | 15.5 (0.34) | 0.111 (0.016) | 0.175 (0.037) | 3.72 (0.21) | 3.05 (0.097) | 7.64 (0.29) | 17.8 (0.32) | 0.0852 (0.011) | 0.148 (0.027) | 3.66 (0.19) | 2.88 (0.073) | 7.48 (0.26) |
| quadsort | 23.3 (0.51) | 0.295 (0.042) | 0.305 (0.065) | 14.5 (0.81) | 3.25 (0.1) | 7 (0.26) | 27.6 (0.5) | 0.286 (0.036) | 0.311 (0.057) | 14.9 (0.79) | 3.24 (0.083) | 6.69 (0.23) |
| x86-simd-sort | 21.3 (0.46) | 20.7 (3) | 20.4 (4.3) | 10.4 (0.58) | 22.6 (0.72) | 26.7 (1) | 29.8 (0.54) | 28.5 (3.6) | 28.5 (5.2) | 10.2 (0.54) | 33.5 (0.85) | 39.5 (1.4) |
| vqsort | 2.44 (0.053) | 2.48 (0.36) | 2.5 (0.53) | 0.544 (0.03) | 2.61 (0.083) | 2.69 (0.1) | 2.9 (0.052) | 2.91 (0.36) | 2.98 (0.55) | 0.538 (0.029) | 3.08 (0.078) | 3.16 (0.11) |
| vectorQuickSort | 2.43 (0.053) | 2.47 (0.35) | 2.49 (0.53) | 0.519 (0.029) | 2.58 (0.082) | 2.72 (0.1) | 2.91 (0.052) | 2.9 (0.36) | 2.94 (0.54) | 0.537 (0.029) | 3.06 (0.078) | 3.19 (0.11) |
| learnedSort | 7.45 (0.16) | 7.17 (1) | 7.19 (1.5) | 4.53 (0.25) | 7.22 (0.23) | 7.46 (0.28) | 7.56 (0.14) | 7.43 (0.93) | 7.46 (1.4) | 4.48 (0.24) | 7.52 (0.19) | 7.68 (0.27) |
| radixSort | 4.05 (0.088) | 4.65 (0.67) | 4.67 (0.99) | 0.669 (0.037) | 3.66 (0.12) | 5.44 (0.2) | 4.69 (0.085) | 5.45 (0.68) | 5.47 (1) | 0.689 (0.037) | 6.01 (0.15) | 6.34 (0.22) |
| americanFlagSort | 2.73 (0.059) | 0.286 (0.041) | 0.35 (0.074) | 0.697 (0.039) | 2.92 (0.093) | 4.81 (0.18) | 3.35 (0.06) | 0.271 (0.034) | 0.337 (0.062) | 0.687 (0.036) | 4.12 (0.1) | 4.83 (0.17) |
| boost::spreadsort | 19.9 (0.43) | 0.284 (0.041) | 5.7 (1.2) | 5.02 (0.28) | 11.9 (0.38) | 19.6 (0.73) | 24.9 (0.45) | 0.272 (0.034) | 7.71 (1.4) | 5.45 (0.29) | 17.3 (0.44) | 23.6 (0.83) |

**sort int64** (noise A/A at most 2%)

| | random, n = 100000 | sorted, n = 100000 | reversed, n = 100000 | few, n = 100000 | organ, n = 100000 | runs16, n = 100000 | random, n = 1000000 | sorted, n = 1000000 | reversed, n = 1000000 | few, n = 1000000 | organ, n = 1000000 | runs16, n = 1000000 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| std::sort | 46.3 | 7.06 | 4.75 | 18 | 34.3 | 27.1 | 55 | 8.08 | 5.48 | 18.8 | 43.7 | 28.8 |
| std::stable_sort | 53.7 (1.2) | 6.39 (0.9) | 9.85 (2.1) | 25.8 (1.4) | 8.34 (0.24) | 7.14 (0.26) | 65 (1.2) | 7.77 (0.96) | 10.9 (2) | 27.7 (1.5) | 9.82 (0.22) | 9.11 (0.32) |
| ADS::sort | 4.89 (0.11) | 0.116 (0.016) | 0.157 (0.033) | 0.8 (0.045) | 0.8 (0.023) | 2.61 (0.096) | 5.87 (0.11) | 0.122 (0.015) | 0.163 (0.03) | 0.801 (0.043) | 0.809 (0.019) | 2.65 (0.092) |
| ADS::stableSort | 4.99 (0.11) | 0.114 (0.016) | 0.158 (0.033) | 0.802 (0.045) | 0.801 (0.023) | 2.61 (0.096) | 5.93 (0.11) | 0.122 (0.015) | 0.158 (0.029) | 0.802 (0.043) | 0.812 (0.019) | 2.66 (0.092) |
| pdqSort | 21.3 (0.46) | 0.695 (0.098) | 1.46 (0.31) | 3.95 (0.22) | 23 (0.67) | 22.2 (0.82) | 23.4 (0.43) | 0.684 (0.085) | 1.48 (0.27) | 5.32 (0.28) | 25.8 (0.59) | 24.7 (0.86) |
| sampleSort | 20.1 (0.43) | 13.1 (1.8) | 16.2 (3.4) | 4.95 (0.28) | 15.5 (0.45) | 19.4 (0.72) | 22 (0.4) | 15.4 (1.9) | 18.4 (3.4) | 5.05 (0.27) | 17.7 (0.4) | 21.9 (0.76) |
| dualPivotQuickSort | 52.2 (1.1) | 6.14 (0.87) | 6.08 (1.3) | 16.2 (0.9) | 16.8 (0.49) | 26.2 (0.96) | 61.6 (1.1) | 7.11 (0.88) | 7.02 (1.3) | 16.6 (0.88) | 18 (0.41) | 28 (0.97) |
| threeWayQuickSort | 60.2 (1.3) | 23.3 (3.3) | 23.4 (4.9) | 13.8 (0.77) | 24.9 (0.73) | 36.3 (1.3) | 73 (1.3) | 27.6 (3.4) | 27.3 (5) | 13.9 (0.74) | 30.5 (0.7) | 40.2 (1.4) |
| quickSortTuned | 51.9 (1.1) | 8.96 (1.3) | 14.8 (3.1) | 24.5 (1.4) | 40.5 (1.2) | 30.9 (1.1) | 62.2 (1.1) | 10.6 (1.3) | 18.1 (3.3) | 25.8 (1.4) | 53 (1.2) | 33.8 (1.2) |
| powerSort | 56.9 (1.2) | 0.542 (0.077) | 0.444 (0.093) | 54.5 (3) | 1.22 (0.036) | 3.03 (0.11) | 67 (1.2) | 0.55 (0.068) | 0.459 (0.084) | 64 (3.4) | 1.23 (0.028) | 3.08 (0.11) |
| mergeSort | 65.5 (1.4) | 1.89 (0.27) | 18.7 (3.9) | 32.5 (1.8) | 10.6 (0.31) | 8.06 (0.3) | 82.2 (1.5) | 4.86 (0.6) | 25.8 (4.7) | 38.1 (2) | 15.8 (0.36) | 11 (0.38) |
| heapsort | 86.2 (1.9) | 45.6 (6.5) | 49.4 (10) | 53.7 (3) | 49.3 (1.4) | 65 (2.4) | 116 (2.1) | 47.2 (5.8) | 51.8 (9.5) | 55.6 (3) | 53.6 (1.2) | 78.3 (2.7) |
| shellSort | 93.7 (2) | 10.1 (1.4) | 13.4 (2.8) | 32.7 (1.8) | 14.5 (0.42) | 37.1 (1.4) |  |  |  |  |  |  |
| boost::pdqsort | 20.7 (0.45) | 0.686 (0.097) | 1.4 (0.3) | 3.85 (0.21) | 22.1 (0.65) | 21.7 (0.8) | 23.1 (0.42) | 0.684 (0.085) | 1.42 (0.26) | 5.26 (0.28) | 25.3 (0.58) | 24.4 (0.85) |
| boost::spinsort | 50.1 (1.1) | 0.272 (0.038) | 0.35 (0.074) | 22.1 (1.2) | 1.26 (0.037) | 3.98 (0.15) | 62.4 (1.1) | 0.271 (0.034) | 0.364 (0.066) | 24.6 (1.3) | 1.36 (0.031) | 4.35 (0.15) |
| boost::flat_stable_sort | 54 (1.2) | 0.282 (0.04) | 0.406 (0.085) | 27.2 (1.5) | 2.16 (0.063) | 9.78 (0.36) | 68.7 (1.2) | 0.274 (0.034) | 0.406 (0.074) | 31.5 (1.7) | 2.17 (0.05) | 8.51 (0.3) |
| ips4o | 22.1 (0.48) | 0.542 (0.077) | 0.382 (0.08) | 4.78 (0.27) | 19.8 (0.58) | 21.8 (0.8) | 23.3 (0.42) | 0.547 (0.068) | 0.379 (0.069) | 4.76 (0.25) | 20.5 (0.47) | 23.4 (0.81) |
| ips2ra | 13.9 (0.3) | 6.21 (0.88) | 6.07 (1.3) | 2.02 (0.11) | 5.69 (0.17) | 8.67 (0.32) | 13.1 (0.24) | 6.3 (0.78) | 6.05 (1.1) | 2.02 (0.11) | 6.62 (0.15) | 8.3 (0.29) |
| ska_sort | 13.9 (0.3) | 7.71 (1.1) | 7.97 (1.7) | 4.62 (0.26) | 8.17 (0.24) | 10.8 (0.4) | 15.3 (0.28) | 7.66 (0.95) | 9.52 (1.7) | 4.61 (0.25) | 8.7 (0.2) | 11.4 (0.4) |
| crumsort | 14.7 (0.32) | 0.116 (0.016) | 0.195 (0.041) | 2.55 (0.14) | 2.02 (0.059) | 8.25 (0.3) | 16.8 (0.31) | 0.116 (0.014) | 0.206 (0.038) | 2.82 (0.15) | 2.24 (0.051) | 8.89 (0.31) |
| fluxsort | 15.4 (0.33) | 0.116 (0.016) | 0.194 (0.041) | 3.17 (0.18) | 1.64 (0.048) | 6.77 (0.25) | 18.9 (0.34) | 0.125 (0.015) | 0.212 (0.039) | 4.63 (0.25) | 4.76 (0.11) | 9.58 (0.33) |
| quadsort | 22.6 (0.49) | 0.299 (0.042) | 0.359 (0.076) | 13.9 (0.77) | 2.25 (0.066) | 6.1 (0.22) | 30 (0.55) | 0.328 (0.041) | 0.365 (0.067) | 17.7 (0.94) | 5.07 (0.12) | 8.66 (0.3) |
| x86-simd-sort | 37 (0.8) | 36.4 (5.1) | 36.2 (7.6) | 15.7 (0.87) | 38.9 (1.1) | 45.9 (1.7) | 50 (0.91) | 48 (5.9) | 48.3 (8.8) | 15.5 (0.82) | 56.8 (1.3) | 63.1 (2.2) |
| vqsort | 4.91 (0.11) | 4.65 (0.66) | 4.58 (0.97) | 1.11 (0.062) | 4.68 (0.14) | 5.32 (0.2) | 5.92 (0.11) | 5.43 (0.67) | 5.42 (0.99) | 1.1 (0.058) | 5.53 (0.13) | 6.29 (0.22) |
| vectorQuickSort | 5.03 (0.11) | 4.67 (0.66) | 4.59 (0.97) | 1.08 (0.06) | 4.69 (0.14) | 5.27 (0.19) | 5.89 (0.11) | 5.41 (0.67) | 5.37 (0.98) | 1.08 (0.057) | 5.5 (0.13) | 6.25 (0.22) |
| learnedSort | 7.53 (0.16) | 7.47 (1.1) | 7.57 (1.6) | 5.78 (0.32) | 7.6 (0.22) | 7.93 (0.29) | 12 (0.22) | 11.3 (1.4) | 11.4 (2.1) | 5.81 (0.31) | 11.4 (0.26) | 11.8 (0.41) |
| radixSort | 9.54 (0.21) | 6.66 (0.94) | 6.91 (1.5) | 0.794 (0.044) | 5.29 (0.15) | 7.11 (0.26) | 10.9 (0.2) | 6.32 (0.78) | 6.6 (1.2) | 0.796 (0.042) | 8.31 (0.19) | 7.2 (0.25) |
| americanFlagSort | 4.5 (0.097) | 0.3 (0.042) | 0.624 (0.13) | 0.792 (0.044) | 4.51 (0.13) | 6.84 (0.25) | 5.48 (0.1) | 0.272 (0.034) | 0.635 (0.12) | 0.805 (0.043) | 5.78 (0.13) | 6.94 (0.24) |
| boost::spreadsort | 21.5 (0.46) | 0.272 (0.039) | 5.77 (1.2) | 5.08 (0.28) | 13.4 (0.39) | 20.8 (0.77) | 26 (0.47) | 0.271 (0.034) | 8.03 (1.5) | 5.52 (0.29) | 18.1 (0.41) | 24 (0.83) |

**sort double** (noise A/A at most 1%)

| | random, n = 100000 | sorted, n = 100000 | reversed, n = 100000 | few, n = 100000 | organ, n = 100000 | runs16, n = 100000 | random, n = 1000000 | sorted, n = 1000000 | reversed, n = 1000000 | few, n = 1000000 | organ, n = 1000000 | runs16, n = 1000000 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| std::sort | 68.8 | 6.83 | 5.42 | 25.6 | 44.1 | 38.3 | 81.8 | 8 | 6.18 | 26.9 | 54.8 | 40.3 |
| std::stable_sort | 74 (1.1) | 6.2 (0.91) | 9.75 (1.8) | 33 (1.3) | 8.26 (0.19) | 7.17 (0.19) | 88.9 (1.1) | 7.78 (0.97) | 11.3 (1.8) | 34.8 (1.3) | 9.86 (0.18) | 8.79 (0.22) |
| ADS::sort | 5.09 (0.074) | 0.114 (0.017) | 0.159 (0.029) | 1.19 (0.046) | 0.737 (0.017) | 2.58 (0.067) | 6.03 (0.074) | 0.124 (0.016) | 0.164 (0.026) | 1.18 (0.044) | 0.749 (0.014) | 2.62 (0.065) |
| ADS::stableSort | 5.16 (0.075) | 0.115 (0.017) | 0.157 (0.029) | 1.29 (0.051) | 0.734 (0.017) | 2.57 (0.067) | 6.15 (0.075) | 0.125 (0.016) | 0.16 (0.026) | 1.28 (0.048) | 0.75 (0.014) | 2.61 (0.065) |
| pdqSort | 27.7 (0.4) | 0.74 (0.11) | 1.56 (0.29) | 4.59 (0.18) | 27.7 (0.63) | 28.8 (0.75) | 30.2 (0.37) | 0.736 (0.092) | 1.56 (0.25) | 6.8 (0.25) | 31.2 (0.57) | 31.8 (0.79) |
| sampleSort | 25.9 (0.38) | 15.8 (2.3) | 21.1 (3.9) | 6.25 (0.24) | 19.5 (0.44) | 24.6 (0.64) | 28.7 (0.35) | 19.2 (2.4) | 24.5 (4) | 6.33 (0.24) | 22.8 (0.42) | 28.3 (0.7) |
| dualPivotQuickSort | 78.9 (1.1) | 6.04 (0.89) | 6.33 (1.2) | 24.3 (0.95) | 21.1 (0.48) | 36.6 (0.95) | 93.5 (1.1) | 7.26 (0.91) | 7.31 (1.2) | 25.2 (0.94) | 22.6 (0.41) | 38.5 (0.96) |
| threeWayQuickSort | 99 (1.4) | 53.7 (7.9) | 56.6 (10) | 23 (0.9) | 44.5 (1) | 67.6 (1.8) | 122 (1.5) | 67.9 (8.5) | 66.8 (11) | 23.2 (0.86) | 61 (1.1) | 84.2 (2.1) |
| quickSortTuned | 71.4 (1) | 8.11 (1.2) | 14.6 (2.7) | 30.8 (1.2) | 44 (1) | 38.6 (1) | 85.9 (1) | 9.74 (1.2) | 17.9 (2.9) | 31.8 (1.2) | 56.7 (1) | 41.5 (1) |
| powerSort | 74.8 (1.1) | 0.284 (0.042) | 0.621 (0.11) | 70.8 (2.8) | 1.02 (0.023) | 3 (0.078) | 89.2 (1.1) | 0.289 (0.036) | 0.634 (0.1) | 83.9 (3.1) | 1.04 (0.019) | 3.03 (0.075) |
| mergeSort | 96 (1.4) | 1.34 (0.2) | 18.6 (3.4) | 44.5 (1.7) | 10.6 (0.24) | 8.42 (0.22) | 120 (1.5) | 4.42 (0.55) | 26.1 (4.2) | 50.2 (1.9) | 15.8 (0.29) | 11.5 (0.28) |
| heapsort | 115 (1.7) | 57.4 (8.4) | 64.5 (12) | 71.1 (2.8) | 64.5 (1.5) | 86.8 (2.3) | 152 (1.9) | 57.5 (7.2) | 66.9 (11) | 72.7 (2.7) | 69.4 (1.3) | 102 (2.5) |
| shellSort | 139 (2) | 10.8 (1.6) | 14.9 (2.7) | 45.7 (1.8) | 18.7 (0.42) | 53.7 (1.4) |  |  |  |  |  |  |
| boost::pdqsort | 26.4 (0.38) | 0.726 (0.11) | 1.46 (0.27) | 4.41 (0.17) | 26.3 (0.6) | 27.4 (0.71) | 28.9 (0.35) | 0.728 (0.091) | 1.49 (0.24) | 6.73 (0.25) | 29.6 (0.54) | 30.5 (0.76) |
| boost::spinsort | 69.7 (1) | 0.326 (0.048) | 0.62 (0.11) | 29.3 (1.1) | 1.85 (0.042) | 4.44 (0.12) | 85.1 (1) | 0.325 (0.041) | 0.635 (0.1) | 32.8 (1.2) | 1.31 (0.024) | 5 (0.12) |
| boost::flat_stable_sort | 75.8 (1.1) | 0.355 (0.052) | 0.479 (0.088) | 33.6 (1.3) | 2.23 (0.051) | 10.3 (0.27) | 97 (1.2) | 0.337 (0.042) | 0.463 (0.075) | 38.6 (1.4) | 2.25 (0.041) | 8.92 (0.22) |
| ips4o | 25.5 (0.37) | 0.542 (0.079) | 0.36 (0.066) | 4.38 (0.17) | 19.6 (0.45) | 24.6 (0.64) | 28.3 (0.35) | 0.546 (0.068) | 0.371 (0.06) | 4.3 (0.16) | 21.8 (0.4) | 28.4 (0.7) |
| ips2ra | 20.6 (0.3) | 9.86 (1.4) | 11.7 (2.2) | 12.8 (0.5) | 13.2 (0.3) | 15.3 (0.4) | 21.4 (0.26) | 8.8 (1.1) | 10.2 (1.6) | 10.7 (0.4) | 33.8 (0.62) | 22.5 (0.56) |
| ska_sort | 21.6 (0.31) | 6.62 (0.97) | 11.6 (2.1) | 9.23 (0.36) | 12.9 (0.29) | 17.2 (0.45) | 29.3 (0.36) | 7.08 (0.89) | 9.37 (1.5) | 9.01 (0.34) | 14.4 (0.26) | 29.4 (0.73) |
| crumsort | 24.8 (0.36) | 0.167 (0.024) | 0.196 (0.036) | 3.19 (0.12) | 3.07 (0.07) | 11.7 (0.3) | 26.9 (0.33) | 0.117 (0.015) | 0.205 (0.033) | 3.35 (0.12) | 3.31 (0.06) | 12.7 (0.32) |
| fluxsort | 25 (0.36) | 0.118 (0.017) | 0.196 (0.036) | 3.61 (0.14) | 2.63 (0.06) | 10.6 (0.28) | 28.9 (0.35) | 0.125 (0.016) | 0.213 (0.034) | 4.94 (0.18) | 4.82 (0.088) | 12.4 (0.31) |
| quadsort | 39.4 (0.57) | 0.374 (0.055) | 0.392 (0.072) | 23.6 (0.93) | 2.98 (0.068) | 9.69 (0.25) | 53.1 (0.65) | 0.421 (0.053) | 0.406 (0.066) | 27.4 (1) | 4.4 (0.08) | 11.1 (0.27) |
| x86-simd-sort | 38.2 (0.56) | 37.6 (5.5) | 37.5 (6.9) | 16.2 (0.63) | 40.3 (0.91) | 47.5 (1.2) | 51.5 (0.63) | 49.7 (6.2) | 50 (8.1) | 16 (0.59) | 58.7 (1.1) | 65.2 (1.6) |
| vqsort | 5.23 (0.076) | 4.89 (0.72) | 4.84 (0.89) | 1.22 (0.048) | 4.96 (0.11) | 5.48 (0.14) | 5.95 (0.073) | 5.66 (0.71) | 5.64 (0.91) | 1.22 (0.045) | 5.69 (0.1) | 6.32 (0.16) |
| vectorQuickSort | 5.2 (0.076) | 4.69 (0.69) | 4.58 (0.85) | 1.23 (0.048) | 4.73 (0.11) | 5.28 (0.14) | 6.07 (0.074) | 5.47 (0.68) | 5.43 (0.88) | 1.16 (0.043) | 5.49 (0.1) | 6.22 (0.15) |
| learnedSort | 31.1 (0.45) | 7.61 (1.1) | 7.71 (1.4) | 6.44 (0.25) | 7.73 (0.18) | 8.09 (0.21) | 34 (0.42) | 11.5 (1.4) | 11.6 (1.9) | 6.43 (0.24) | 11.5 (0.21) | 11.9 (0.29) |
| radixSort | 11.7 (0.17) | 10.1 (1.5) | 10.1 (1.9) | 9.85 (0.39) | 10.1 (0.23) | 10.2 (0.27) | 13.9 (0.17) | 13.5 (1.7) | 13.5 (2.2) | 8.32 (0.31) | 13.5 (0.25) | 13.6 (0.34) |
| americanFlagSort | 7.68 (0.11) | 0.542 (0.079) | 0.623 (0.11) | 5.72 (0.22) | 7.35 (0.17) | 7.62 (0.2) | 8.7 (0.11) | 0.548 (0.068) | 0.632 (0.1) | 9.98 (0.37) | 7.69 (0.14) | 7.85 (0.19) |
| boost::spreadsort | 25 (0.36) | 0.542 (0.079) | 6.98 (1.3) | 8.01 (0.31) | 22.8 (0.52) | 25.7 (0.67) | 30.9 (0.38) | 0.547 (0.068) | 7.22 (1.2) | 9.48 (0.35) | 18.7 (0.34) | 28.1 (0.7) |

**sort string** (noise A/A at most 3%)

| | random, n = 100000 | sorted, n = 100000 | reversed, n = 100000 | few, n = 100000 | organ, n = 100000 | runs16, n = 100000 | random, n = 1000000 | sorted, n = 1000000 | reversed, n = 1000000 | few, n = 1000000 | organ, n = 1000000 | runs16, n = 1000000 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| std::sort | 152 | 147 | 148 | 90.1 | 151 | 153 | 237 | 203 | 232 | 139 | 227 | 230 |
| std::stable_sort | 169 (1.1) | 68.6 (0.47) | 69.3 (0.47) | 98.5 (1.1) | 69.3 (0.46) | 80.7 (0.53) | 300 (1.3) | 157 (0.77) | 153 (0.66) | 187 (1.3) | 157 (0.69) | 187 (0.81) |
| ADS::sort | 15.8 (0.1) | 15.6 (0.11) | 15.6 (0.11) | 12.1 (0.13) | 20 (0.13) | 15.6 (0.1) | 33.1 (0.14) | 39.7 (0.2) | 40.4 (0.17) | 23.3 (0.17) | 45.4 (0.2) | 28.8 (0.12) |
| ADS::stableSort | 15.7 (0.1) | 15.6 (0.11) | 15.6 (0.11) | 11.9 (0.13) | 20 (0.13) | 15.6 (0.1) | 33.1 (0.14) | 39.5 (0.19) | 40.4 (0.17) | 23.4 (0.17) | 45.7 (0.2) | 28.9 (0.13) |
| pdqSort | 147 (0.97) | 140 (0.95) | 136 (0.92) | 42 (0.47) | 142 (0.94) | 141 (0.92) | 204 (0.86) | 190 (0.94) | 189 (0.81) | 52.2 (0.38) | 191 (0.84) | 194 (0.84) |
| sampleSort | 100 (0.66) | 102 (0.7) | 105 (0.71) | 32.8 (0.36) | 105 (0.69) | 105 (0.69) | 149 (0.63) | 136 (0.67) | 139 (0.6) | 35.9 (0.26) | 134 (0.59) | 145 (0.63) |
| dualPivotQuickSort | 158 (1) | 149 (1) | 145 (0.98) | 70.5 (0.78) | 150 (0.99) | 157 (1) | 230 (0.97) | 216 (1.1) | 209 (0.9) | 90 (0.65) | 205 (0.91) | 226 (0.98) |
| threeWayQuickSort | 207 (1.4) | 198 (1.3) | 194 (1.3) | 41.9 (0.46) | 191 (1.3) | 198 (1.3) | 308 (1.3) | 269 (1.3) | 279 (1.2) | 55.1 (0.4) | 283 (1.2) | 277 (1.2) |
| quickSortTuned | 155 (1) | 145 (0.98) | 150 (1) | 97.9 (1.1) | 156 (1) | 150 (0.99) | 223 (0.94) | 212 (1) | 210 (0.9) | 131 (0.94) | 211 (0.93) | 209 (0.91) |
| powerSort | 198 (1.3) | 71.4 (0.48) | 75.4 (0.51) | 101 (1.1) | 78.2 (0.52) | 109 (0.71) | 283 (1.2) | 131 (0.65) | 134 (0.58) | 109 (0.79) | 132 (0.58) | 148 (0.64) |
| mergeSort | 199 (1.3) | 92.7 (0.63) | 107 (0.72) | 127 (1.4) | 103 (0.68) | 117 (0.76) | 294 (1.2) | 163 (0.81) | 175 (0.75) | 190 (1.4) | 174 (0.77) | 192 (0.83) |
| heapsort | 326 (2.1) | 327 (2.2) | 306 (2.1) | 220 (2.4) | 305 (2) | 348 (2.3) | 917 (3.9) | 896 (4.4) | 774 (3.3) | 408 (2.9) | 791 (3.5) | 1e+03 (4.4) |
| shellSort | 367 (2.4) | 256 (1.7) | 272 (1.8) | 182 (2) | 282 (1.9) | 302 (2) |  |  |  |  |  |  |
| boost::pdqsort | 143 (0.94) | 143 (0.97) | 140 (0.94) | 42.7 (0.47) | 142 (0.94) | 140 (0.92) | 204 (0.86) | 191 (0.94) | 187 (0.81) | 53.7 (0.39) | 191 (0.84) | 190 (0.83) |
| boost::spinsort | 164 (1.1) | 69 (0.47) | 80.7 (0.55) | 97.3 (1.1) | 81.3 (0.54) | 91.9 (0.6) | 239 (1) | 125 (0.62) | 129 (0.56) | 139 (1) | 131 (0.58) | 145 (0.63) |
| boost::flat_stable_sort | 183 (1.2) | 88.3 (0.6) | 104 (0.7) | 96.2 (1.1) | 96.2 (0.64) | 108 (0.7) | 266 (1.1) | 138 (0.68) | 159 (0.69) | 120 (0.87) | 153 (0.67) | 167 (0.72) |
| ips4o | 106 (0.7) | 110 (0.75) | 112 (0.75) | 35.3 (0.39) | 105 (0.7) | 113 (0.74) | 151 (0.64) | 136 (0.67) | 146 (0.63) | 37.7 (0.27) | 141 (0.62) | 152 (0.66) |
| ska_sort | 42.4 (0.28) | 40.5 (0.28) | 38.7 (0.26) | 14.1 (0.16) | 38.3 (0.25) | 40.5 (0.27) | 93.3 (0.39) | 82.1 (0.4) | 88.8 (0.38) | 41 (0.3) | 81.2 (0.36) | 81.7 (0.35) |
| boost::spreadsort | 69.1 (0.46) | 64.7 (0.44) | 68.4 (0.46) | 14.1 (0.16) | 70.3 (0.46) | 69.5 (0.45) | 95.2 (0.4) | 87.9 (0.43) | 118 (0.51) | 30.8 (0.22) | 92.9 (0.41) | 95.3 (0.41) |
| multikeyQuickSort | 99.2 (0.65) | 97 (0.66) | 91 (0.61) | 34.9 (0.39) | 99.8 (0.66) | 93.7 (0.61) | 141 (0.6) | 128 (0.63) | 133 (0.57) | 53.3 (0.38) | 129 (0.57) | 136 (0.59) |
| msdRadixSort | 39.5 (0.26) | 25.5 (0.17) | 26 (0.18) | 12.3 (0.14) | 26 (0.17) | 26.8 (0.18) | 64.6 (0.27) | 46.7 (0.23) | 47.1 (0.2) | 23.4 (0.17) | 47.1 (0.21) | 60.2 (0.26) |
| prefixKeySort | 15.6 (0.1) | 15.5 (0.11) | 15.7 (0.11) | 20.2 (0.22) | 20.1 (0.13) | 15.6 (0.1) | 33.5 (0.14) | 40.5 (0.2) | 24.4 (0.11) | 52.3 (0.38) | 44.5 (0.2) | 28.7 (0.12) |

**sort record** (noise A/A at most 5%)

| | random, n = 100000 | sorted, n = 100000 | reversed, n = 100000 | few, n = 100000 | organ, n = 100000 | runs16, n = 100000 | random, n = 1000000 | sorted, n = 1000000 | reversed, n = 1000000 | few, n = 1000000 | organ, n = 1000000 | runs16, n = 1000000 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| std::sort | 51.1 | 7.16 | 5.52 | 19.9 | 53.7 | 30.3 | 62.6 | 9.83 | 7.48 | 23 | 67 | 35.3 |
| std::stable_sort | 65.4 (1.3) | 11.8 (1.6) | 18.2 (3.3) | 33.4 (1.7) | 15.2 (0.28) | 12.8 (0.42) | 79.6 (1.3) | 22.8 (2.3) | 29.9 (4) | 41.4 (1.8) | 26.8 (0.4) | 23.9 (0.68) |
| ADS::sort | 27.3 (0.53) | 0.457 (0.064) | 0.522 (0.095) | 7.18 (0.36) | 1.89 (0.035) | 5.37 (0.18) | 33.4 (0.53) | 1.04 (0.11) | 1.22 (0.16) | 10 (0.44) | 3.14 (0.047) | 7.16 (0.2) |
| ADS::stableSort | 31.5 (0.62) | 0.456 (0.064) | 0.535 (0.097) | 6.2 (0.31) | 1.89 (0.035) | 5.24 (0.17) | 37.9 (0.61) | 1.04 (0.11) | 1.23 (0.16) | 7.69 (0.33) | 3.14 (0.047) | 7.05 (0.2) |
| pdqSort | 51.1 (1) | 0.763 (0.11) | 1.44 (0.26) | 12.5 (0.63) | 21.8 (0.41) | 27.8 (0.92) | 60.4 (0.97) | 1.54 (0.16) | 1.81 (0.24) | 12.9 (0.56) | 23.9 (0.36) | 30.3 (0.86) |
| sampleSort | 27.7 (0.54) | 19.7 (2.8) | 25.6 (4.6) | 7.25 (0.36) | 23.3 (0.43) | 27.6 (0.91) | 33 (0.53) | 25 (2.5) | 30.4 (4.1) | 10.2 (0.44) | 28.6 (0.43) | 32.4 (0.92) |
| dualPivotQuickSort | 62.2 (1.2) | 7.98 (1.1) | 8.41 (1.5) | 19.5 (0.98) | 21.7 (0.4) | 33.1 (1.1) | 74.2 (1.2) | 9.85 (1) | 10.1 (1.4) | 20.2 (0.88) | 24.1 (0.36) | 36.1 (1) |
| threeWayQuickSort | 83.2 (1.6) | 59.3 (8.3) | 62.4 (11) | 18 (0.9) | 47.8 (0.89) | 66.3 (2.2) | 101 (1.6) | 80.6 (8.2) | 80.1 (11) | 18.3 (0.8) | 72.7 (1.1) | 89.3 (2.5) |
| quickSortTuned | 57.3 (1.1) | 8.22 (1.1) | 15.5 (2.8) | 27.6 (1.4) | 43.4 (0.81) | 34.3 (1.1) | 68.3 (1.1) | 10.2 (1) | 18.4 (2.5) | 28.9 (1.3) | 57.6 (0.86) | 37.5 (1.1) |
| powerSort | 80.2 (1.6) | 0.353 (0.049) | 0.68 (0.12) | 44.1 (2.2) | 1.82 (0.034) | 5.31 (0.17) | 98.5 (1.6) | 0.814 (0.083) | 1.58 (0.21) | 50.1 (2.2) | 2.98 (0.044) | 6.84 (0.19) |
| mergeSort | 82.3 (1.6) | 1.58 (0.22) | 24.8 (4.5) | 43.5 (2.2) | 14.2 (0.26) | 12 (0.4) | 101 (1.6) | 1.85 (0.19) | 33.6 (4.5) | 50.5 (2.2) | 19.2 (0.29) | 14.8 (0.42) |
| heapsort | 97.4 (1.9) | 52.7 (7.4) | 57.7 (10) | 68.2 (3.4) | 59 (1.1) | 75.6 (2.5) | 193 (3.1) | 68 (6.9) | 77.9 (10) | 92.1 (4) | 75.6 (1.1) | 123 (3.5) |
| shellSort | 127 (2.5) | 13.8 (1.9) | 18.1 (3.3) | 45.6 (2.3) | 21.3 (0.4) | 51.7 (1.7) |  |  |  |  |  |  |
| boost::pdqsort | 50.8 (1) | 0.878 (0.12) | 1.56 (0.28) | 12.6 (0.63) | 22.8 (0.43) | 28.6 (0.94) | 60.6 (0.97) | 1.56 (0.16) | 1.86 (0.25) | 13.1 (0.57) | 25.3 (0.38) | 31.3 (0.89) |
| boost::spinsort | 61 (1.2) | 0.323 (0.045) | 1.17 (0.21) | 29 (1.5) | 2.79 (0.052) | 6.41 (0.21) | 73.3 (1.2) | 0.803 (0.082) | 1.54 (0.21) | 30.8 (1.3) | 3.1 (0.046) | 7.55 (0.21) |
| boost::flat_stable_sort | 67.9 (1.3) | 0.339 (0.047) | 0.89 (0.16) | 34.6 (1.7) | 3.09 (0.058) | 10.2 (0.34) | 91.1 (1.5) | 0.812 (0.083) | 1.58 (0.21) | 51.8 (2.2) | 5.42 (0.081) | 16.1 (0.46) |
| ips4o | 26.3 (0.51) | 0.322 (0.045) | 0.998 (0.18) | 5.67 (0.29) | 23.2 (0.43) | 26.1 (0.86) | 30.4 (0.49) | 0.804 (0.082) | 1.55 (0.21) | 8.42 (0.37) | 25.3 (0.38) | 29.6 (0.84) |
| fluxsort | 38.5 (0.75) | 4.51 (0.63) | 4.63 (0.84) | 11.3 (0.57) | 7.58 (0.14) | 17.2 (0.57) | 87.9 (1.4) | 22.1 (2.3) | 22.4 (3) | 47.4 (2.1) | 24.4 (0.36) | 38.1 (1.1) |
| quadsort | 69.8 (1.4) | 4.69 (0.65) | 4.72 (0.85) | 29.7 (1.5) | 7.45 (0.14) | 15.3 (0.51) | 200 (3.2) | 23.2 (2.4) | 23.3 (3.1) | 76.1 (3.3) | 26.7 (0.4) | 35.9 (1) |
| ips2ra (key) | 19.5 (0.38) | 8.12 (1.1) | 10.9 (2) | 3.55 (0.18) | 10.6 (0.2) | 13.5 (0.45) | 19.7 (0.31) | 9.73 (0.99) | 11.5 (1.5) | 6.2 (0.27) | 14.2 (0.21) | 15.2 (0.43) |
| ADS::radixSortBy (key) | 14 (0.27) | 8.59 (1.2) | 9.01 (1.6) | 3.03 (0.15) | 5.81 (0.11) | 8.92 (0.29) | 16.8 (0.27) | 11.7 (1.2) | 11.9 (1.6) | 5.64 (0.24) | 11.7 (0.17) | 12 (0.34) |
| ska_sort (key) | 18.2 (0.36) | 8.83 (1.2) | 10.8 (1.9) | 5.43 (0.27) | 12.2 (0.23) | 14.5 (0.48) | 21.8 (0.35) | 11.1 (1.1) | 13 (1.7) | 7.33 (0.32) | 14.9 (0.22) | 17.7 (0.5) |

**dictionaries** (noise A/A at most 3%)

| | insert, n = 100000 | lookup hit, n = 100000 | lookup miss, n = 100000 | visit, n = 100000 | insert, n = 1000000 | lookup hit, n = 1000000 | lookup miss, n = 1000000 | visit, n = 1000000 |
|---|---|---|---|---|---|---|---|---|
| std::unordered_map | 55.3 | 10.1 | 13.9 | 8.73 | 94.2 | 30.2 | 26.4 | 20 |
| boost::unordered_flat_map | 14.9 (0.27) | 3.69 (0.36) | 2.8 (0.2) | 1.13 (0.13) | 36.8 (0.39) | 7.44 (0.25) | 2.95 (0.11) | 2.36 (0.12) |
| ADS::ChainedHashTable | 32.9 (0.6) | 12.2 (1.2) | 15.4 (1.1) | 12.2 (1.4) | 87.7 (0.93) | 26.4 (0.88) | 28.1 (1.1) | 26 (1.3) |
| ADS::OpenHashTable linear | 14.8 (0.27) | 13.1 (1.3) | 22.7 (1.6) | 6.16 (0.71) | 34.7 (0.37) | 28.1 (0.93) | 43 (1.6) | 6.22 (0.31) |
| ADS::FlatHashTable | 11.1 (0.2) | 3.74 (0.37) | 3.12 (0.22) | 1.55 (0.18) | 17.5 (0.19) | 8.05 (0.27) | 3.31 (0.13) | 2.52 (0.13) |
| ADS::PointerTable | 40.5 (0.73) | 7.28 (0.72) | 11.7 (0.84) | 8.71 (1) | 56.6 (0.6) | 23.2 (0.77) | 21.9 (0.83) | 8.67 (0.43) |
| std::map | 192 (3.5) | 165 (16) | 164 (12) | 20.5 (2.4) | 535 (5.7) | 554 (18) | 542 (21) | 88.3 (4.4) |
| boost::container::flat_map |  | 93.3 (9.2) | 93.1 (6.7) | 0.174 (0.02) |  | 148 (4.9) | 148 (5.6) | 0.19 (0.0095) |
| ADS::RedBlackTree | 184 (3.3) | 65.8 (6.5) | 75.3 (5.4) | 19.5 (2.2) | 539 (5.7) | 264 (8.8) | 312 (12) | 86.6 (4.3) |
| ADS::AVLTree | 280 (5.1) | 138 (14) | 168 (12) | 8.85 (1) | 706 (7.5) | 375 (12) | 559 (21) | 26.6 (1.3) |
| ADS::Treap | 324 (5.9) | 185 (18) | 220 (16) | 14.2 (1.6) | 817 (8.7) | 483 (16) | 599 (23) | 31.6 (1.6) |
| ADS::SkipList | 237 (4.3) | 235 (23) | 233 (17) | 15.8 (1.8) | 641 (6.8) | 709 (24) | 697 (26) | 73.1 (3.7) |
| ADS::SplayTree | 270 (4.9) | 257 (25) | 236 (17) | 14.9 (1.7) | 749 (8) | 745 (25) | 647 (24) | 29.7 (1.5) |
| ADS::BTree t=16 | 130 (2.4) | 119 (12) | 116 (8.3) | 2.51 (0.29) | 200 (2.1) | 210 (7) | 205 (7.7) | 5.33 (0.27) |
| ADS::BPlusTree m=64 | 113 (2) | 107 (11) | 103 (7.4) | 0.997 (0.11) | 176 (1.9) | 172 (5.7) | 167 (6.3) | 1.81 (0.09) |
| ADS::SortedArrayDictionary |  | 96.8 (9.6) | 97.3 (7) | 0.171 (0.02) |  | 153 (5.1) | 155 (5.9) | 0.189 (0.0095) |

**priority** (noise A/A at most 2%)

| | fill, n = 100000 | hold, n = 100000 | drain, n = 100000 | dijkstra, n = 100000 | grid 1 queue, n = 100000 | 15-puzzle 1 queue, n = 100000 | grid 64 queues, n = 100000 | 15-puzzle 64 queues, n = 100000 | fill both ends, n = 100000 | hold both ends, n = 100000 | drain both ends, n = 100000 | fill, n = 1000000 | hold, n = 1000000 | drain, n = 1000000 | dijkstra, n = 1000000 | grid 1 queue, n = 1000000 | 15-puzzle 1 queue, n = 1000000 | grid 64 queues, n = 1000000 | 15-puzzle 64 queues, n = 1000000 | fill both ends, n = 1000000 | hold both ends, n = 1000000 | drain both ends, n = 1000000 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| std::priority_queue | 18.5 | 101 | 86.5 | 167 | 42 | 42.1 | 32.3 | 38.9 |  |  |  | 11.5 | 136 | 117 | 299 | 47.6 | 50.1 | 39.3 | 51.7 |  |  |  |
| boost::heap::d_ary_heap d=4 | 15.1 (0.81) | 60.6 (0.6) | 43.7 (0.51) | 208 (1.2) |  |  |  |  |  |  |  | 8.11 (0.7) | 76.1 (0.56) | 78.4 (0.67) | 538 (1.8) |  |  |  |  |  |  |  |
| boost::heap::binomial_heap | 27.1 (1.5) | 915 (9.1) | 805 (9.3) | 819 (4.9) |  |  |  |  |  |  |  | 62.4 (5.4) | 1.3e+03 (9.6) | 1.27e+03 (11) | 1.32e+03 (4.4) |  |  |  |  |  |  |  |
| boost::heap::fibonacci_heap | 37.3 (2) | 314 (3.1) | 316 (3.6) | 372 (2.2) |  |  |  |  |  |  |  | 115 (10) | 627 (4.6) | 652 (5.6) | 755 (2.5) |  |  |  |  |  |  |  |
| boost::heap::pairing_heap | 428 (23) | 434 (4.3) | 368 (4.3) | 537 (3.2) |  |  |  |  |  |  |  | 1.05e+03 (91) | 694 (5.1) | 829 (7.1) | 1.15e+03 (3.9) |  |  |  |  |  |  |  |
| boost::heap::skew_heap | 95.9 (5.2) | 174 (1.7) | 135 (1.6) | 416 (2.5) |  |  |  |  |  |  |  | 225 (20) | 263 (1.9) | 288 (2.5) | 827 (2.8) |  |  |  |  |  |  |  |
| tlx::DAryHeap d=4 | 17.2 (0.93) | 63.5 (0.63) | 43.8 (0.51) | 129 (0.77) |  |  |  |  |  |  |  | 10.2 (0.89) | 79.3 (0.58) | 77.9 (0.67) | 279 (0.93) |  |  |  |  |  |  |  |
| tlx::RadixHeap | 8.02 (0.43) | 17.8 (0.18) | 25.1 (0.29) | 69.5 (0.42) |  |  |  |  |  |  |  | 8.32 (0.72) | 14.8 (0.11) | 28.6 (0.24) | 149 (0.5) |  |  |  |  |  |  |  |
| radix_heap::pair_radix_heap | 9.58 (0.52) | 22.2 (0.22) | 27.9 (0.32) | 67.5 (0.4) |  |  |  |  |  |  |  | 11 (0.96) | 19.6 (0.14) | 31.3 (0.27) | 113 (0.38) |  |  |  |  |  |  |  |
| ADS::DaryHeap d=4 | 15.2 (0.82) | 59.5 (0.59) | 42.9 (0.5) | 123 (0.74) | 45.1 (1.1) | 40 (0.95) | 32.7 (1) | 39.7 (1) |  |  |  | 8.17 (0.71) | 74.6 (0.55) | 79.8 (0.68) | 260 (0.87) | 52.9 (1.1) | 48.4 (0.97) | 40.1 (1) | 52.3 (1) |  |  |  |
| ADS::SequenceHeap | 9.7 (0.52) | 53.4 (0.53) | 32 (0.37) | 140 (0.84) |  |  |  |  |  |  |  | 4.41 (0.38) | 56.6 (0.42) | 47.4 (0.4) | 237 (0.79) |  |  |  |  |  |  |  |
| ADS::HeapPriorityQueue | 21.4 (1.2) | 107 (1.1) | 127 (1.5) | 183 (1.1) |  |  |  |  |  |  |  | 16 (1.4) | 160 (1.2) | 219 (1.9) | 384 (1.3) |  |  |  |  |  |  |  |
| ADS::LinkedHeapPriorityQueue | 36 (1.9) | 102 (1) | 134 (1.5) |  |  |  |  |  |  |  |  | 37.7 (3.3) | 134 (0.98) | 257 (2.2) |  |  |  |  |  |  |  |  |
| ADS::FibonacciHeapPriorityQueue | 12.2 (0.66) | 171 (1.7) | 180 (2.1) | 229 (1.4) |  |  |  |  |  |  |  | 7.22 (0.63) | 322 (2.4) | 419 (3.6) | 620 (2.1) |  |  |  |  |  |  |  |
| ADS::PairingHeap | 8.83 (0.48) | 105 (1) | 112 (1.3) | 171 (1) |  |  |  |  |  |  |  | 6.79 (0.59) | 158 (1.2) | 294 (2.5) | 412 (1.4) |  |  |  |  |  |  |  |
| ADS::PairingHeap aux | 12.8 (0.69) | 106 (1) | 113 (1.3) | 170 (1) |  |  |  |  |  |  |  | 13.2 (1.1) | 157 (1.2) | 292 (2.5) | 407 (1.4) |  |  |  |  |  |  |  |
| ADS::TreePriorityQueue | 268 (14) | 239 (2.4) | 59.5 (0.69) |  |  |  |  |  |  |  |  | 660 (57) | 337 (2.5) | 102 (0.87) |  |  |  |  |  |  |  |  |
| ADS::BucketQueue | 14.8 (0.8) | 7.12 (0.071) | 8.12 (0.094) |  | 6.41 (0.15) | 6.97 (0.17) | 24.2 (0.75) | 14.8 (0.38) |  |  |  | 86 (7.5) | 14.8 (0.11) | 12.1 (0.1) |  | 7.31 (0.15) | 7.55 (0.15) | 28.9 (0.73) | 13.5 (0.26) |  |  |  |
| ADS::RadixHeap | 7.54 (0.41) | 17 (0.17) | 20.6 (0.24) | 56.4 (0.34) |  |  |  |  |  |  |  | 7.92 (0.69) | 13.4 (0.098) | 22.4 (0.19) | 124 (0.41) |  |  |  |  |  |  |  |
| ADS::DialQueue | 7.87 (0.43) | 13.4 (0.13) | 20.3 (0.24) | 57 (0.34) |  |  |  |  |  |  |  | 8.17 (0.71) | 10.2 (0.075) | 22.4 (0.19) | 107 (0.36) |  |  |  |  |  |  |  |
| std::multiset |  |  |  |  |  |  |  |  | 143 | 162 | 24.9 |  |  |  |  |  |  |  |  | 394 | 433 | 49.7 |
| ADS::MinMaxHeap |  |  |  |  |  |  |  |  | 14.9 | 91.9 | 15.5 |  |  |  |  |  |  |  |  | 11.2 | 122 | 20.1 |
| ADS::IntervalHeap |  |  |  |  |  |  |  |  | 19.1 | 84.5 | 15.3 |  |  |  |  |  |  |  |  | 15.5 | 112 | 19.3 |
| tlx::DAryAddressableIntHeap d=4 |  |  |  | 161 (0.96) |  |  |  |  |  |  |  |  |  |  | 313 (1) |  |  |  |  |  |  |  |

**sequences** (noise A/A at most 2%)

| | fill, n = 100000 | visit, n = 100000 | std::sort, n = 100000 | insert anywhere, n = 100000 | read anywhere, n = 100000 | erase anywhere, n = 100000 | 8-item vectors, n = 100000 | reverse, n = 100000 | visit by positions, n = 100000 | visit again, n = 100000 | stack, n = 100000 | dutch flag, n = 100000 | k-sorted k=16, n = 100000 | list sort, n = 100000 | list sort by greater, n = 100000 | fill, n = 10000000 | visit, n = 10000000 | std::sort, n = 10000000 | 8-item vectors, n = 10000000 | reverse, n = 10000000 | visit by positions, n = 10000000 | visit again, n = 10000000 | stack, n = 10000000 | dutch flag, n = 10000000 | k-sorted k=16, n = 10000000 | list sort, n = 10000000 | list sort by greater, n = 10000000 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| std::vector | 4.12 | 0.0712 | 47.5 | 1.14e+03 | 2.13 | 1.18e+03 | 10.2 |  |  |  |  |  |  |  |  | 4.14 | 0.0816 | 60.8 | 15.1 |  |  |  |  |  |  |  |  |
| boost::container::vector | 4.65 (1.1) | 0.0686 (0.96) | 46.4 (0.98) |  |  |  |  |  |  |  |  |  |  |  |  | 5.81 (1.4) | 0.0819 (1) | 59.2 (0.97) |  |  |  |  |  |  |  |  |  |
| boost::container::devector | 6.91 (1.7) | 0.0722 (1) | 46.2 (0.97) |  |  |  |  |  |  |  |  |  |  |  |  | 6.32 (1.5) | 0.081 (0.99) | 59 (0.97) |  |  |  |  |  |  |  |  |  |
| boost::container::small_vector | 5.25 (1.3) | 0.0684 (0.96) | 46.5 (0.98) |  |  |  | 2.65 (0.26) |  |  |  |  |  |  |  |  | 6.42 (1.6) | 0.0817 (1) | 59.3 (0.97) | 5.74 (0.38) |  |  |  |  |  |  |  |  |
| ADS::ArraySequence | 3.69 (0.9) | 0.0722 (1) | 46.3 (0.98) |  |  |  |  |  | 0.0719 |  |  |  |  |  |  | 3.83 (0.93) | 0.0818 (1) | 59.2 (0.97) |  |  | 0.0814 |  |  |  |  |  |  |
| std::list | 16.1 (3.9) | 1.2 (17) |  |  |  |  |  | 0.803 |  |  |  |  |  |  |  | 16.4 (4) | 1.3 (16) |  |  | 1.11 |  |  |  |  |  |  |  |
| ADS::List | 9.88 (2.4) | 1.22 (17) |  |  |  |  |  | 0.758 | 1.23 |  |  |  |  |  |  | 8.3 (2) | 1.24 (15) |  |  | 0.844 | 1.23 |  |  |  |  |  |  |
| std::forward_list | 14.2 (3.4) | 1.22 (17) |  |  |  |  |  |  |  | 1.22 |  |  |  |  |  | 14.8 (3.6) | 1.36 (17) |  |  |  |  | 1.26 |  |  |  |  |  |
| ADS::SinglyList | 6.61 (1.6) | 1.19 (17) |  |  |  |  |  |  |  | 1.15 |  |  |  |  |  | 5.11 (1.2) | 1.21 (15) |  |  |  |  | 1.17 |  |  |  |  |  |
| ADS::CursorList | 23.6 (5.7) | 1.78 (25) |  |  |  |  |  |  |  | 1.79 |  |  |  |  |  | 30.5 (7.4) | 1.79 (22) |  |  |  |  | 1.81 |  |  |  |  |  |
| std::deque |  |  |  | 2.36e+03 (2.1) | 2.24 (1.1) | 1.89e+03 (1.6) |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |
| ADS::TieredVector |  |  |  | 122 (0.11) | 2.27 (1.1) | 122 (0.1) |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |
| ADS::SmallVector |  |  |  |  |  |  | 2.66 (0.26) |  |  |  |  |  |  |  |  |  |  |  | 5.53 (0.37) |  |  |  |  |  |  |  |  |
| std::stack<vector> |  |  |  |  |  |  |  |  |  |  | 1.02 |  |  |  |  |  |  |  |  |  |  |  | 4.51 |  |  |  |  |
| std::stack<deque> |  |  |  |  |  |  |  |  |  |  | 1.56 |  |  |  |  |  |  |  |  |  |  |  | 1.57 |  |  |  |  |
| ADS::ArrayStack |  |  |  |  |  |  |  |  |  |  | 0.154 |  |  |  |  |  |  |  |  |  |  |  | 2.12 |  |  |  |  |
| ADS::SequenceStack |  |  |  |  |  |  |  |  |  |  | 8.23 |  |  |  |  |  |  |  |  |  |  |  | 6.67 |  |  |  |  |
| std::partition x2 |  |  |  |  |  |  |  |  |  |  |  | 4.66 |  |  |  |  |  |  |  |  |  |  |  | 4.81 |  |  |  |
| ADS::dutchNationalFlag |  |  |  |  |  |  |  |  |  |  |  | 4.63 |  |  |  |  |  |  |  |  |  |  |  | 4.66 |  |  |  |
| std::sort |  |  |  |  |  |  |  |  |  |  |  |  | 16.9 |  |  |  |  |  |  |  |  |  |  |  | 17 |  |  |
| ADS::sortKSorted |  |  |  |  |  |  |  |  |  |  |  |  | 15.2 |  |  |  |  |  |  |  |  |  |  |  | 9.44 |  |  |
| std::list::sort |  |  |  |  |  |  |  |  |  |  |  |  |  | 142 | 142 |  |  |  |  |  |  |  |  |  |  | 776 | 774 |
| ADS::naturalMergeSort |  |  |  |  |  |  |  |  |  |  |  |  |  | 176 |  |  |  |  |  |  |  |  |  |  |  | 549 |  |
| ADS::listSort |  |  |  |  |  |  |  |  |  |  |  |  |  | 23.8 | 90 |  |  |  |  |  |  |  |  |  |  | 44.6 | 406 |

**memory** (noise A/A at most 4%)

| | arena, n = 100000 | churn, n = 100000 | mixed, n = 100000 | arena, n = 1000000 | churn, n = 1000000 | mixed, n = 1000000 |
|---|---|---|---|---|---|---|
| new/delete | 12.8 | 23.7 | 62.5 | 15.3 | 47.9 | 108 |
| mimalloc | 4.51 (0.35) | 17.5 (0.74) | 32.8 (0.52) | 5.03 (0.33) | 92.2 (1.9) | 78.7 (0.73) |
| jemalloc | 11.7 (0.91) | 23.4 (0.99) | 63.1 (1) | 14.2 (0.93) | 49.5 (1) | 107 (1) |
| ADS::SizeClassAllocator | 2.47 (0.19) | 8.42 (0.36) | 24.3 (0.39) | 3.12 (0.2) | 28.4 (0.59) | 71.9 (0.67) |
| std::pmr::monotonic_buffer_resource | 3.19 (0.25) |  |  | 9.73 (0.64) |  |  |
| boost::object_pool | 1.76 (0.14) |  |  | 12.5 (0.81) |  |  |
| ADS::Arena | 1.22 (0.095) |  |  | 1.29 (0.084) |  |  |
| ADS::ObjectPool | 1.15 (0.089) | 3.56 (0.15) |  | 1.13 (0.074) | 13.2 (0.28) |  |
| std::pmr::unsynchronized_pool_resource |  | 118 (5) | 143 (2.3) |  | 233 (4.9) | 283 (2.6) |
| boost::pool |  | 4.12 (0.17) |  |  | 24.3 (0.51) |  |

**bignum** (noise A/A at most 4%)

| | product, n = 16 | square, n = 16 | quotient 2n/n, n = 16 | to decimal, n = 16 | gcd, n = 16 | square root 2n, n = 16 | fraction sum, n = 16 | fraction product, n = 16 | product, n = 256 | square, n = 256 | quotient 2n/n, n = 256 | to decimal, n = 256 | gcd, n = 256 | square root 2n, n = 256 | harmonic H_n, n = 1024 | product, n = 1024 | square, n = 1024 | quotient 2n/n, n = 1024 | to decimal, n = 1024 | gcd, n = 1024 | square root 2n, n = 1024 | fraction sum, n = 256 | fraction product, n = 256 | product, n = 4096 | square, n = 4096 | quotient 2n/n, n = 4096 | to decimal, n = 4096 | gcd, n = 4096 | square root 2n, n = 4096 | harmonic H_n, n = 16384 | fraction sum, n = 1024 | fraction product, n = 1024 | product, n = 32768 | square, n = 32768 | quotient 2n/n, n = 32768 | to decimal, n = 32768 | gcd, n = 32768 | square root 2n, n = 32768 | harmonic H_n, n = 65536 | fraction sum, n = 4096 | fraction product, n = 4096 | harmonic H_n, n = 262144 | fraction sum, n = 32768 | fraction product, n = 32768 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| ADS::BigInteger | 49.4 | 38.8 | 129 | 341 | 1.45e+03 | 196 |  |  | 3.81e+03 | 2.5e+03 | 5.8e+03 | 1.02e+04 | 4.25e+04 | 3.61e+03 |  | 2.99e+04 | 2.08e+04 | 5.22e+04 | 7.34e+04 | 3.56e+05 | 3.31e+04 |  |  | 2.13e+05 | 1.44e+05 | 4.11e+05 | 5.96e+05 | 3.32e+06 | 2.94e+05 |  |  |  | 2.81e+06 | 1.89e+06 | 5.96e+06 | 1.18e+07 | 5.94e+07 | 4.96e+06 |  |  |  |  |  |  |
| ADS::BigInteger school | 108 (2.2) |  | 127 (0.98) | 338 (0.99) |  |  |  |  | 1.79e+04 (4.7) |  | 5.81e+03 (1) | 1.02e+04 (1) |  |  |  | 2.88e+05 (9.6) |  | 5.22e+04 (1) | 7.36e+04 (1) |  |  |  |  | 4.57e+06 (21) |  | 4.07e+05 (0.99) | 5.99e+05 (1) |  |  |  |  |  | 2.92e+08 (1e+02) |  | 5.93e+06 (0.99) | 1.22e+07 (1) |  |  |  |  |  |  |  |  |
| ADS::BigInteger Karatsuba | 298 (6) |  | 126 (0.97) | 341 (1) |  |  |  |  | 3.07e+04 (8.1) |  | 5.82e+03 (1) | 1.02e+04 (1) |  |  |  | 2.88e+05 (9.6) |  | 5.24e+04 (1) | 7.34e+04 (1) |  |  |  |  | 2.76e+06 (13) |  | 4.04e+05 (0.98) | 5.95e+05 (1) |  |  |  |  |  | 7.53e+07 (27) |  | 5.92e+06 (0.99) | 1.22e+07 (1) |  |  |  |  |  |  |  |  |
| ADS::BigInteger FFT | 1.07e+04 (2.2e+02) |  | 133 (1) | 338 (0.99) |  |  |  |  | 1.1e+05 (29) |  | 5.83e+03 (1) | 1.02e+04 (1) |  |  |  | 9.23e+05 (31) |  | 5.23e+04 (1) | 7.33e+04 (1) |  |  |  |  | 4.73e+06 (22) |  | 4.03e+05 (0.98) | 6.02e+05 (1) |  |  |  |  |  | 4.69e+07 (17) |  | 5.93e+06 (0.99) | 1.22e+07 (1) |  |  |  |  |  |  |  |  |
| boost::multiprecision::cpp_int | 73.4 (1.5) | 73.3 (1.9) | 474 (3.7) | 664 (1.9) | 2.16e+03 (1.5) | 1.37e+03 (7) |  |  | 8.58e+03 (2.2) | 8.58e+03 (3.4) | 3.94e+04 (6.8) | 5.91e+04 (5.8) | 6.93e+04 (1.6) | 2.11e+04 (5.8) |  | 8.02e+04 (2.7) | 8e+04 (3.8) | 7.43e+05 (14) | 8.45e+05 (12) | 7.27e+05 (2) | 2.34e+05 (7.1) |  |  | 7.38e+05 (3.5) | 7.35e+05 (5.1) | 1.25e+07 (30) | 1.35e+07 (23) | 9.91e+06 (3) | 3.24e+06 (11) |  |  |  | 2.01e+07 (7.2) | 2e+07 (11) | 4.48e+08 (75) | 8.61e+08 (73) | 5.81e+08 (9.8) | 1.87e+08 (38) |  |  |  |  |  |  |
| GMP mpz_class | 47.7 (0.97) | 35.7 (0.92) | 102 (0.79) | 358 (1) | 1.45e+03 (1) | 193 (0.99) |  |  | 3.77e+03 (0.99) | 2.49e+03 (1) | 5.81e+03 (1) | 1.03e+04 (1) | 4.26e+04 (1) | 3.6e+03 (1) |  | 2.99e+04 (1) | 2.08e+04 (1) | 5.2e+04 (1) | 7.34e+04 (1) | 3.68e+05 (1) | 3.31e+04 (1) |  |  | 2.13e+05 (1) | 1.44e+05 (1) | 4.63e+05 (1.1) | 5.95e+05 (1) | 3.3e+06 (0.99) | 2.96e+05 (1) |  |  |  | 2.79e+06 (1) | 1.88e+06 (0.99) | 5.94e+06 (1) | 1.17e+07 (1) | 5.92e+07 (1) | 4.95e+06 (1) |  |  |  |  |  |  |
| FLINT fmpz_t | 42.7 (0.86) | 43.9 (1.1) | 109 (0.84) | 218 (0.64) | 1.46e+03 (1) | 215 (1.1) |  |  | 3.49e+03 (0.92) | 2.52e+03 (1) | 5.83e+03 (1) | 1.02e+04 (1) | 4.26e+04 (1) | 3.64e+03 (1) |  | 3.78e+04 (1.3) | 2.08e+04 (1) | 5.24e+04 (1) | 7.36e+04 (1) | 3.57e+05 (1) | 3.32e+04 (1) |  |  | 1.64e+05 (0.77) | 1.36e+05 (0.94) | 4.6e+05 (1.1) | 6.07e+05 (1) | 3.29e+06 (0.99) | 2.95e+05 (1) |  |  |  | 1.44e+06 (0.51) | 1.19e+06 (0.63) | 3.93e+06 (0.66) | 7.41e+06 (0.63) | 5.93e+07 (1) | 4.96e+06 (1) |  |  |  |  |  |  |
| ADS::Rational |  |  |  |  |  |  | 1.74e+03 | 3.06e+03 |  |  |  |  |  |  | 2.86e+05 |  |  |  |  |  |  | 5.39e+04 | 9.32e+04 |  |  |  |  |  |  | 2.04e+07 | 4.47e+05 | 9.24e+05 |  |  |  |  |  |  | 2.72e+08 | 4.01e+06 | 7.04e+06 | 6.47e+09 | 6.8e+07 | 1.25e+08 |
| boost::rational<cpp_int> |  |  |  |  |  |  | 2.96e+03 | 4.93e+03 |  |  |  |  |  |  | 6.39e+05 |  |  |  |  |  |  | 1.01e+05 | 1.6e+05 |  |  |  |  |  |  | 8.55e+07 | 1e+06 | 1.75e+06 |  |  |  |  |  |  | 1.29e+09 | 1.23e+07 | 2.15e+07 | 2.04e+10 | 6.44e+08 | 1.2e+09 |
| GMP mpq_class |  |  |  |  |  |  | 1.69e+03 | 3.04e+03 |  |  |  |  |  |  | 2.1e+05 |  |  |  |  |  |  | 5.37e+04 | 9.3e+04 |  |  |  |  |  |  | 1.78e+07 | 4.45e+05 | 9.2e+05 |  |  |  |  |  |  | 2.52e+08 | 4.03e+06 | 7.04e+06 | 3.95e+09 | 6.81e+07 | 1.25e+08 |
| FLINT fmpq_t |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 2.58e+05 |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 2.11e+07 |  |  |  |  |  |  |  |  | 2.68e+08 |  |  | 4.07e+09 |  |  |
| ADS::BigInteger own | 107 (2.2) | 109 (2.8) | 251 (1.9) | 670 (2) | 2.24e+03 (1.5) | 2.67e+03 (14) |  |  | 1.11e+04 (2.9) | 1.11e+04 (4.4) | 1.99e+04 (3.4) | 6.54e+04 (6.4) | 1.19e+05 (2.8) | 2.9e+05 (80) |  | 1.06e+05 (3.5) | 1.06e+05 (5.1) | 3e+05 (5.7) | 1.53e+06 (21) | 1.69e+06 (4.7) | 4.77e+06 (1.4e+02) |  |  | 1.18e+06 (5.5) | 9.81e+05 (6.8) | 4.62e+06 (11) | 2.44e+07 (41) | 2.44e+07 (7.3) | 7.87e+07 (2.7e+02) |  |  |  | 4.7e+07 (17) | 4.7e+07 (25) | 2.93e+08 (49) | 1.56e+09 (1.3e+02) | 1.51e+09 (25) | 5.88e+09 (1.2e+03) |  |  |  |  |  |  |
| ADS::Rational own |  |  |  |  |  |  | 3.33e+03 | 4.67e+03 |  |  |  |  |  |  | 7.08e+05 |  |  |  |  |  |  | 1.53e+05 | 2.68e+05 |  |  |  |  |  |  | 1.07e+08 | 2e+06 | 3.59e+06 |  |  |  |  |  |  | 1.63e+09 | 2.75e+07 | 5.09e+07 | 2.6e+10 | 1.66e+09 | 3.12e+09 |

**hash functions** (noise A/A at most 6%)

| | word, n = 100000 | bytes 3, n = 100000 | bytes 8, n = 100000 | bytes 16, n = 100000 | bytes 24, n = 100000 | bytes 64, n = 100000 | bytes 256, n = 100000 | bytes 4096, n = 6250 | bytes 1-32, n = 100000 | word, n = 1000000 | bytes 3, n = 1000000 | bytes 8, n = 1000000 | bytes 16, n = 1000000 | bytes 24, n = 1000000 | bytes 64, n = 1000000 | bytes 256, n = 1000000 | bytes 4096, n = 62500 | bytes 1-32, n = 1000000 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| ADS::FastHash | 1.62 | 1.81 | 1.36 | 1.35 | 2.1 | 4.41 | 12.8 | 91.7 | 4.9 | 1.63 | 1.76 | 1.3 | 1.33 | 2.05 | 4.35 | 12.7 | 91.2 | 5.06 |
| std::hash identity | 0.0786 (0.049) |  |  |  |  |  |  |  |  | 0.0814 (0.05) |  |  |  |  |  |  |  |  |
| ADS::splitmix64 | 3.78 (2.3) |  |  |  |  |  |  |  |  | 3.81 (2.3) |  |  |  |  |  |  |  |  |
| boost::hash identity | 0.0725 (0.045) |  |  |  |  |  |  |  |  | 0.081 (0.05) |  |  |  |  |  |  |  |  |
| absl::Hash | 1.62 (1) | 1.62 (0.9) | 1.34 (0.99) | 1.21 (0.9) | 2.11 (1) | 3.6 (0.82) | 11.6 (0.9) | 158 (1.7) | 4.92 (1) | 1.64 (1) | 1.65 (0.94) | 1.36 (1) | 1.23 (0.92) | 2.1 (1) | 3.61 (0.83) | 11.6 (0.91) | 158 (1.7) | 4.83 (0.95) |
| ankerl::hash | 1.62 (1) | 2.16 (1.2) | 1.76 (1.3) | 1.77 (1.3) | 2.39 (1.1) | 3.66 (0.83) | 14.2 (1.1) | 149 (1.6) | 6.06 (1.2) | 1.64 (1) | 2.17 (1.2) | 1.8 (1.4) | 1.8 (1.4) | 2.42 (1.2) | 3.7 (0.85) | 14.2 (1.1) | 149 (1.6) | 6.2 (1.2) |
| wyhash | 3.24 (2) | 2.3 (1.3) | 2.78 (2) | 2.78 (2.1) | 3.26 (1.6) | 4.42 (1) | 11.8 (0.92) | 168 (1.8) | 5.42 (1.1) | 3.26 (2) | 2.35 (1.3) | 2.81 (2.2) | 2.83 (2.1) | 3.29 (1.6) | 4.42 (1) | 11.7 (0.92) | 168 (1.8) | 5.6 (1.1) |
| XXH3 | 4.87 (3) | 2.22 (1.2) | 2.49 (1.8) | 2.05 (1.5) | 2.67 (1.3) | 4.2 (0.95) | 11 (0.86) | 96.6 (1.1) | 6.34 (1.3) | 4.89 (3) | 2.26 (1.3) | 2.48 (1.9) | 2.06 (1.5) | 2.68 (1.3) | 4.19 (0.96) | 11 (0.87) | 97.1 (1.1) | 6.52 (1.3) |
| rapidhash | 3.24 (2) | 2.48 (1.4) | 1.95 (1.4) | 1.95 (1.4) | 2.97 (1.4) | 4.25 (0.96) | 13.2 (1) | 156 (1.7) | 6.07 (1.2) | 3.26 (2) | 2.49 (1.4) | 1.98 (1.5) | 1.97 (1.5) | 2.98 (1.5) | 4.25 (0.98) | 13.3 (1) | 156 (1.7) | 6.25 (1.2) |
| std::hash |  | 3.52 (1.9) | 3 (2.2) | 3.61 (2.7) | 4.84 (2.3) | 10.1 (2.3) | 32.3 (2.5) | 557 (6.1) | 13.4 (2.7) |  | 3.56 (2) | 3.01 (2.3) | 3.64 (2.7) | 4.81 (2.3) | 10.1 (2.3) | 32.4 (2.5) | 557 (6.1) | 13.4 (2.7) |
| boost::hash |  | 2.9 (1.6) | 3.16 (2.3) | 3.88 (2.9) | 4.57 (2.2) | 8.07 (1.8) | 24.1 (1.9) | 349 (3.8) | 11.1 (2.3) |  | 2.92 (1.7) | 3.18 (2.4) | 3.9 (2.9) | 4.55 (2.2) | 8.05 (1.9) | 24.1 (1.9) | 350 (3.8) | 11.2 (2.2) |

**hash maps** (noise A/A at most 6%)

| | insert u64, n = 100000 | lookup hit u64, n = 100000 | lookup miss u64, n = 100000 | visit u64, n = 100000 | erase u64, n = 100000 | insert str, n = 100000 | lookup hit str, n = 100000 | lookup miss str, n = 100000 | visit str, n = 100000 | erase str, n = 100000 | insert u64, n = 1000000 | lookup hit u64, n = 1000000 | lookup miss u64, n = 1000000 | visit u64, n = 1000000 | erase u64, n = 1000000 | insert str, n = 1000000 | lookup hit str, n = 1000000 | lookup miss str, n = 1000000 | visit str, n = 1000000 | erase str, n = 1000000 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| ADS::FlatHashTable | 13.1 | 3.83 | 3.07 | 1.62 | 4.85 | 49.6 | 21.4 | 9.35 | 1.6 | 39.5 | 19.5 | 8.52 | 2.94 | 2.66 | 15.7 | 156 | 89.2 | 21.2 | 4.55 | 130 |
| ADS::DenseHashMap | 26 (2) | 4.06 (1.1) | 2.36 (0.77) | 0.165 (0.1) | 13.2 (2.7) | 61 (1.2) | 21.1 (0.98) | 8.36 (0.89) | 0.394 (0.25) | 58.9 (1.5) | 31.3 (1.6) | 9.46 (1.1) | 3.62 (1.2) | 0.192 (0.072) | 21.1 (1.3) | 140 (0.9) | 88.9 (1) | 24.2 (1.1) | 0.734 (0.16) | 181 (1.4) |
| ADS::FlatHashTable std::hash | 12.2 (0.93) | 4.04 (1.1) | 3.08 (1) | 1.59 (0.98) | 4.42 (0.91) | 64 (1.3) | 28.1 (1.3) | 16.9 (1.8) | 1.58 (0.99) | 44 (1.1) | 18.6 (0.95) | 8.7 (1) | 2.93 (1) | 2.5 (0.94) | 12.5 (0.8) | 167 (1.1) | 100 (1.1) | 33.8 (1.6) | 4.55 (1) | 143 (1.1) |
| std::unordered_map | 57 (4.4) | 9.86 (2.6) | 13.4 (4.4) | 8.64 (5.3) | 39.3 (8.1) | 144 (2.9) | 40.3 (1.9) | 35.8 (3.8) | 18.4 (12) | 94.6 (2.4) | 96.1 (4.9) | 30 (3.5) | 24.5 (8.3) | 20.4 (7.7) | 119 (7.6) | 433 (2.8) | 151 (1.7) | 119 (5.6) | 101 (22) | 310 (2.4) |
| boost::unordered_map | 60.9 (4.7) | 6.63 (1.7) | 8.83 (2.9) | 5.26 (3.2) | 24.9 (5.1) | 155 (3.1) | 32.5 (1.5) | 26 (2.8) | 5.8 (3.6) | 70.1 (1.8) | 83.7 (4.3) | 19.5 (2.3) | 17.6 (6) | 11.2 (4.2) | 69.8 (4.5) | 363 (2.3) | 121 (1.4) | 72 (3.4) | 16.3 (3.6) | 225 (1.7) |
| boost::unordered_node_map | 28.1 (2.2) | 5.07 (1.3) | 3.37 (1.1) | 1.85 (1.1) | 22.4 (4.6) | 98.5 (2) | 28.1 (1.3) | 14.7 (1.6) | 2.31 (1.4) | 65 (1.6) | 56 (2.9) | 18.5 (2.2) | 3.77 (1.3) | 8.58 (3.2) | 70.1 (4.5) | 283 (1.8) | 113 (1.3) | 33.1 (1.6) | 10.5 (2.3) | 221 (1.7) |
| boost::unordered_flat_map | 15.7 (1.2) | 3.6 (0.94) | 2.68 (0.87) | 1.21 (0.75) | 4.97 (1) | 71.7 (1.4) | 24.2 (1.1) | 14.3 (1.5) | 1.21 (0.76) | 41.3 (1) | 38.4 (2) | 7.59 (0.89) | 2.89 (0.98) | 2.4 (0.9) | 12.7 (0.81) | 256 (1.6) | 95.6 (1.1) | 31.1 (1.5) | 2.62 (0.58) | 139 (1.1) |
| absl::flat_hash_map | 15.2 (1.2) | 3.61 (0.94) | 6.28 (2) | 2.01 (1.2) | 12.4 (2.6) | 49.7 (1) | 21.5 (1) | 12.9 (1.4) | 2.22 (1.4) | 44 (1.1) | 38.8 (2) | 12.7 (1.5) | 5.06 (1.7) | 6.24 (2.3) | 24 (1.5) | 214 (1.4) | 90.4 (1) | 23.9 (1.1) | 6.5 (1.4) | 156 (1.2) |
| ankerl::unordered_dense::map | 12.6 (0.96) | 4.8 (1.3) | 3.34 (1.1) | 0.17 (0.1) | 9.86 (2) | 49.5 (1) | 21.3 (0.99) | 9.08 (0.97) | 0.394 (0.25) | 59.4 (1.5) | 19.6 (1) | 14.1 (1.7) | 4.35 (1.5) | 0.194 (0.073) | 19.8 (1.3) | 143 (0.92) | 88.2 (0.99) | 24.1 (1.1) | 0.715 (0.16) | 185 (1.4) |
| tsl::robin_map | 26.3 (2) | 4.21 (1.1) | 5.91 (1.9) | 9.17 (5.7) | 6.64 (1.4) | 107 (2.2) | 30.9 (1.4) | 26.5 (2.8) | 7.28 (4.5) | 69.4 (1.8) | 50.6 (2.6) | 10.7 (1.3) | 12.9 (4.4) | 6.88 (2.6) | 17.4 (1.1) | 271 (1.7) | 94.6 (1.1) | 63.1 (3) | 6.44 (1.4) | 148 (1.1) |
| libcuckoo::cuckoohash_map | 35.9 (2.8) | 35.3 (9.2) | 38.2 (12) | 8.3 (5.1) | 33.7 (7) | 96.8 (2) | 61.1 (2.8) | 57.3 (6.1) | 8.69 (5.4) | 78 (2) | 127 (6.5) | 43.7 (5.1) | 37.8 (13) | 1.67 (0.63) | 51.1 (3.3) | 374 (2.4) | 151 (1.7) | 82.5 (3.9) | 1.8 (0.4) | 192 (1.5) |
| ADS::BucketCuckooTable | 48.7 (3.7) | 6.38 (1.7) | 4.26 (1.4) | 2.59 (1.6) | 8.05 (1.7) | 105 (2.1) | 26.1 (1.2) | 11.1 (1.2) | 2.55 (1.6) | 36.3 (0.92) | 56.5 (2.9) | 12.8 (1.5) | 6.09 (2.1) | 1.64 (0.62) | 16.2 (1) | 203 (1.3) | 99.3 (1.1) | 29.6 (1.4) | 1.64 (0.36) | 115 (0.88) |
| ADS::ChainedHashTable | 33.9 (2.6) | 13.7 (3.6) | 16.6 (5.4) | 13 (8) | 32.6 (6.7) | 97.3 (2) | 48.7 (2.3) | 35.5 (3.8) | 14.2 (8.8) | 83.3 (2.1) | 88.3 (4.5) | 35.6 (4.2) | 32.2 (11) | 27.8 (10) | 127 (8.1) | 309 (2) | 168 (1.9) | 98.5 (4.6) | 36.1 (7.9) | 267 (2.1) |
| ADS::OpenHashTable linear | 15.6 (1.2) | 14.4 (3.8) | 23.7 (7.7) | 6.15 (3.8) | 14 (2.9) | 55 (1.1) | 37.2 (1.7) | 36 (3.9) | 6.05 (3.8) | 40 (1) | 36.6 (1.9) | 32.3 (3.8) | 45.2 (15) | 6.36 (2.4) | 31.9 (2) | 165 (1.1) | 127 (1.4) | 93.5 (4.4) | 6.38 (1.4) | 123 (0.94) |
| ADS::CuckooHashTable | 69.9 (5.4) | 17.5 (4.6) | 29.9 (9.7) | 7.7 (4.8) | 34.2 (7.1) | 248 (5) | 40 (1.9) | 47.3 (5.1) | 8.03 (5) | 142 (3.6) | 221 (11) | 49.6 (5.8) | 62.1 (21) | 7.89 (3) | 78.4 (5) | 853 (5.5) | 124 (1.4) | 111 (5.2) | 8.79 (1.9) | 513 (3.9) |

**concurrent maps** (noise A/A at most 2%)

| | insert p=1, n = 100000 | lookup hit p=1, n = 100000 | lookup miss p=1, n = 100000 | 90% find 10% insert p=1, n = 100000 | erase p=1, n = 100000 | insert p=2, n = 100000 | lookup hit p=2, n = 100000 | lookup miss p=2, n = 100000 | 90% find 10% insert p=2, n = 100000 | erase p=2, n = 100000 | insert p=1, n = 1000000 | lookup hit p=1, n = 1000000 | lookup miss p=1, n = 1000000 | 90% find 10% insert p=1, n = 1000000 | erase p=1, n = 1000000 | insert p=2, n = 1000000 | lookup hit p=2, n = 1000000 | lookup miss p=2, n = 1000000 | 90% find 10% insert p=2, n = 1000000 | erase p=2, n = 1000000 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| ADS::ConcurrentCuckooTable | 46.1 | 12.7 | 6.65 | 17.9 | 14.2 | 46.4 | 13 | 6.82 | 18.3 | 14.5 | 82.6 | 28.8 | 7.88 | 35.7 | 34.2 | 76.9 | 29.4 | 7.93 | 35.8 | 34.5 |
| libcuckoo::cuckoohash_map | 36.2 (0.78) | 33 (2.6) | 36.4 (5.5) | 38.4 (2.1) | 31.6 (2.2) | 36.2 (0.78) | 33.1 (2.6) | 36.7 (5.4) | 38.6 (2.1) | 31.8 (2.2) | 127 (1.5) | 40.3 (1.4) | 34.2 (4.3) | 130 (3.6) | 48 (1.4) | 185 (2.4) | 65.1 (2.2) | 63.3 (8) | 192 (5.4) | 79.3 (2.3) |
| boost::concurrent_flat_map | 26.9 (0.58) | 14.1 (1.1) | 6.94 (1) | 24.4 (1.4) | 16.6 (1.2) | 27.1 (0.58) | 14.2 (1.1) | 7.1 (1) | 24.7 (1.3) | 16.7 (1.2) | 57.1 (0.69) | 21.9 (0.76) | 7.59 (0.96) | 27.3 (0.76) | 29 (0.85) | 56.7 (0.74) | 21.9 (0.75) | 7.64 (0.96) | 27.3 (0.76) | 29.2 (0.85) |
| std::unordered_map std::shared_mutex | 71.2 (1.5) | 24.8 (2) | 29.5 (4.4) | 34.4 (1.9) | 58 (4.1) | 72.6 (1.6) | 26.1 (2) | 29.4 (4.3) | 34.5 (1.9) | 58.1 (4) | 125 (1.5) | 70.2 (2.4) | 74.6 (9.5) | 104 (2.9) | 149 (4.4) | 148 (1.9) | 70.3 (2.4) | 73.7 (9.3) | 106 (3) | 166 (4.8) |

**filters** (noise A/A at most 0%)

| | build, n = 100000 | query hit, n = 100000 | query miss, n = 100000 | remove, n = 100000 | build, n = 1000000 | query hit, n = 1000000 | query miss, n = 1000000 | remove, n = 1000000 |
|---|---|---|---|---|---|---|---|---|
| ADS::BloomFilter | 10.9 | 11.6 | 16.6 |  | 12.1 | 13.5 | 20.5 |  |
| ADS::PartitionedBloomFilter | 22.2 (2) | 21.9 (1.9) | 18.2 (1.1) |  | 23.6 (1.9) | 23.1 (1.7) | 22 (1.1) |  |
| ADS::BlockedBloomFilter | 2.23 (0.2) | 1.38 (0.12) | 1.38 (0.083) |  | 2.1 (0.17) | 1.85 (0.14) | 1.85 (0.09) |  |
| fastfilter::SimdBlockFilter | 2.05 (0.19) | 1.7 (0.15) | 1.69 (0.1) |  | 2.51 (0.21) | 2.37 (0.18) | 2.37 (0.12) |  |
| ADS::BinaryFuseFilter 8 | 24.9 (2.3) | 2.23 (0.19) | 2.26 (0.14) |  | 28.9 (2.4) | 3.66 (0.27) | 3.66 (0.18) |  |
| ADS::BinaryFuseFilter 16 | 24.5 (2.2) | 2.58 (0.22) | 2.54 (0.15) |  | 29.3 (2.4) | 4.73 (0.35) | 4.7 (0.23) |  |
| xorfilter::binary_fuse8 | 27.4 (2.5) | 2.94 (0.25) | 3 (0.18) |  | 32.3 (2.7) | 4.28 (0.32) | 4.4 (0.21) |  |
| xorfilter::binary_fuse16 | 27.2 (2.5) | 3.07 (0.26) | 3.06 (0.18) |  | 32.8 (2.7) | 5 (0.37) | 4.94 (0.24) |  |
| xorfilter::xor8 | 28.9 (2.6) | 3.3 (0.28) | 3.35 (0.2) |  | 43.5 (3.6) | 4.7 (0.35) | 4.68 (0.23) |  |
| ADS::RibbonFilter 8 | 18.4 (1.7) | 2.66 (0.23) | 2.66 (0.16) |  | 18.5 (1.5) | 3.5 (0.26) | 3.49 (0.17) |  |
| ADS::RibbonFilter 16 | 20.5 (1.9) | 3.23 (0.28) | 2.72 (0.16) |  | 20.7 (1.7) | 4.77 (0.35) | 3.74 (0.18) |  |
| fastfilter::StandardRibbon 8 | 20.8 (1.9) | 12.6 (1.1) | 15.7 (0.95) |  | 23 (1.9) | 15.6 (1.2) | 18 (0.88) |  |
| fastfilter::StandardRibbon 16 | 26.5 (2.4) | 17.9 (1.5) | 15.7 (0.95) |  | 28.7 (2.4) | 27.4 (2) | 19.2 (0.94) |  |
| ADS::CuckooFilter 8 | 4.28 (0.39) | 3.05 (0.26) | 3.04 (0.18) | 5.18 | 4.96 (0.41) | 4.83 (0.36) | 4.85 (0.24) | 5.68 |
| ADS::CuckooFilter 16 | 5.64 (0.52) | 3.09 (0.27) | 3.07 (0.18) | 5.52 | 6.56 (0.54) | 5.49 (0.41) | 5.48 (0.27) | 6.55 |
| ADS::PrefixFilter | 31 (2.8) | 6.75 (0.58) | 5.34 (0.32) |  | 37.5 (3.1) | 8.78 (0.65) | 7.38 (0.36) |  |
| fastfilter::CuckooFilter 8 | 14.3 (1.3) | 3.92 (0.34) | 3.88 (0.23) | 13.6 | 13.9 (1.1) | 6.5 (0.48) | 6.51 (0.32) | 13.9 |
| fastfilter::CuckooFilter 16 | 14.3 (1.3) | 4.18 (0.36) | 4.15 (0.25) | 13.6 | 14.2 (1.2) | 7.47 (0.55) | 7.47 (0.36) | 14.2 |

**ranges** (noise A/A at most 1%)

| | build, n = 100000 | query uncorrelated l=1, n = 100000 | query correlated l=1, n = 100000 | query uncorrelated l=32, n = 100000 | query correlated l=32, n = 100000 | query uncorrelated l=1024, n = 100000 | query correlated l=1024, n = 100000 | build, n = 1000000 | query uncorrelated l=1, n = 1000000 | query correlated l=1, n = 1000000 | query uncorrelated l=32, n = 1000000 | query correlated l=32, n = 1000000 | query uncorrelated l=1024, n = 1000000 | query correlated l=1024, n = 1000000 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| ADS::GrafiteFilter 16 | 22.2 | 50 | 51.1 | 50 | 51.2 | 50 | 51.2 | 25.8 | 61.3 | 62.7 | 61.3 | 62.7 | 61.2 | 62.7 |
| ADS::GrafiteFilter 12 | 22.5 (1) | 50.1 (1) | 51.2 (1) | 50.1 (1) | 51.2 (1) | 50.2 (1) | 51.5 (1) | 24.2 (0.94) | 60.1 (0.98) | 61.5 (0.98) | 60.1 (0.98) | 61.6 (0.98) | 60.1 (0.98) | 61.5 (0.98) |
| ADS::GrafiteFilter 20 | 24.4 (1.1) | 47.7 (0.95) | 49.2 (0.96) | 47.6 (0.95) | 49.1 (0.96) | 47.6 (0.95) | 49.2 (0.96) | 25.6 (0.99) | 58 (0.95) | 59.9 (0.96) | 58.1 (0.95) | 60 (0.96) | 58 (0.95) | 60 (0.96) |
| ADS::BucketingFilter 16 | 17.2 (0.78) | 45.6 (0.91) | 46.4 (0.91) | 45.6 (0.91) | 46.4 (0.91) | 45.6 (0.91) | 46.5 (0.91) | 18.3 (0.71) | 57.5 (0.94) | 59.1 (0.94) | 57.2 (0.93) | 58.7 (0.94) | 57.2 (0.93) | 58.8 (0.94) |
| ADS::BinaryFuseFilter 16 (points) | 24.6 (1.1) | 2.26 (0.045) | 2.24 (0.044) | 56.2 (1.1) | 56.2 (1.1) |  |  | 28.8 (1.1) | 3.58 (0.058) | 3.59 (0.057) | 98.2 (1.6) | 98 (1.6) |  |  |

**perfect hashing** (noise A/A at most 1%)

| | build, n = 100000 | query, n = 100000 | build, n = 1000000 | query, n = 1000000 |
|---|---|---|---|---|
| ADS::OrderedMinimalPerfectHash r=3 | 74.8 | 27.7 | 155 | 35.4 |
| ADS::MinimalPerfectHash | 262 (3.5) | 6.19 (0.22) | 299 (1.9) | 6.65 (0.19) |
| ADS::RecSplit l=8 b=100 | 496 (6.6) | 64.3 (2.3) | 496 (3.2) | 66.1 (1.9) |
| ADS::FingerprintPerfectHash g=2 | 13.9 (0.19) | 22.8 (0.82) | 14.8 (0.095) | 24.7 (0.7) |
| PTHash C | 357 (4.8) | 8.66 (0.31) | 392 (2.5) | 9.63 (0.27) |
| PHOBIC R-int | 593 (7.9) | 15.7 (0.57) | 675 (4.4) | 26.6 (0.75) |
| BBHash g=2 | 86.8 (1.2) | 25.8 (0.93) | 92.5 (0.6) | 28.1 (0.79) |
| RecSplit l=8 b=100 | 686 (9.2) | 59.8 (2.2) | 692 (4.5) | 60.9 (1.7) |

**search** (noise A/A at most 12%)

| | sigma4 m=4, n = 100000 | sigma4 m=16, n = 100000 | sigma4 m=64, n = 100000 | sigma4 m=256, n = 100000 | sigma4 m=4, n = 1000000 | sigma4 m=16, n = 1000000 | sigma4 m=64, n = 1000000 | sigma4 m=256, n = 1000000 | sigma4 m=4, n = 10000000 | sigma4 m=16, n = 10000000 | sigma4 m=64, n = 10000000 | sigma4 m=256, n = 10000000 | sigma26 m=4, n = 100000 | sigma26 m=16, n = 100000 | sigma26 m=64, n = 100000 | sigma26 m=256, n = 100000 | sigma26 m=4, n = 1000000 | sigma26 m=16, n = 1000000 | sigma26 m=64, n = 1000000 | sigma26 m=256, n = 1000000 | sigma26 m=4, n = 10000000 | sigma26 m=16, n = 10000000 | sigma26 m=64, n = 10000000 | sigma26 m=256, n = 10000000 | sigma256 m=4, n = 100000 | sigma256 m=16, n = 100000 | sigma256 m=64, n = 100000 | sigma256 m=256, n = 100000 | sigma256 m=4, n = 1000000 | sigma256 m=16, n = 1000000 | sigma256 m=64, n = 1000000 | sigma256 m=256, n = 1000000 | sigma256 m=4, n = 10000000 | sigma256 m=16, n = 10000000 | sigma256 m=64, n = 10000000 | sigma256 m=256, n = 10000000 | english m=4, n = 100000 | english m=16, n = 100000 | english m=64, n = 100000 | english m=256, n = 100000 | english m=4, n = 1000000 | english m=16, n = 1000000 | english m=64, n = 1000000 | english m=256, n = 1000000 | english m=4, n = 10000000 | english m=16, n = 10000000 | english m=64, n = 10000000 | english m=256, n = 10000000 | fibonacci m=4, n = 100000 | fibonacci m=16, n = 100000 | fibonacci m=64, n = 100000 | fibonacci m=256, n = 100000 | fibonacci m=4, n = 1000000 | fibonacci m=16, n = 1000000 | fibonacci m=64, n = 1000000 | fibonacci m=256, n = 1000000 | fibonacci m=4, n = 10000000 | fibonacci m=16, n = 10000000 | fibonacci m=64, n = 10000000 | fibonacci m=256, n = 10000000 | repeats m=4, n = 100000 | repeats m=16, n = 100000 | repeats m=64, n = 100000 | repeats m=256, n = 100000 | repeats m=4, n = 1000000 | repeats m=16, n = 1000000 | repeats m=64, n = 1000000 | repeats m=256, n = 1000000 | repeats m=4, n = 10000000 | repeats m=16, n = 10000000 | repeats m=64, n = 10000000 | repeats m=256, n = 10000000 | one-byte m=4, n = 100000 | one-byte m=16, n = 100000 | one-byte m=64, n = 100000 | one-byte m=256, n = 100000 | one-byte m=4, n = 1000000 | one-byte m=16, n = 1000000 | one-byte m=64, n = 1000000 | one-byte m=256, n = 1000000 | one-byte m=4, n = 10000000 | one-byte m=16, n = 10000000 | one-byte m=64, n = 10000000 | one-byte m=256, n = 10000000 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| ADS::StringSearcher | 0.172 | 0.173 | 0.0271 | 0.0135 | 0.338 | 0.219 | 0.0245 | 0.0092 | 0.286 | 0.231 | 0.0242 | 0.0117 | 0.102 | 0.166 | 0.0259 | 0.0131 | 0.081 | 0.159 | 0.0228 | 0.0079 | 0.133 | 0.161 | 0.0224 | 0.0103 | 0.0999 | 0.125 | 0.0262 | 0.0145 | 0.0747 | 0.0958 | 0.0226 | 0.0084 | 0.075 | 0.0959 | 0.0221 | 0.0103 | 0.104 | 0.168 | 0.0265 | 0.0152 | 0.0774 | 0.16 | 0.0243 | 0.0108 | 0.104 | 0.159 | 0.0244 | 0.0128 | 0.805 | 0.465 | 0.538 | 0.146 | 0.746 | 0.426 | 0.627 | 0.129 | 0.666 | 0.492 | 0.564 | 0.111 | 0.104 | 0.167 | 0.0336 | 0.0239 | 0.103 | 0.167 | 0.0318 | 0.018 | 0.0815 | 0.167 | 0.0311 | 0.0194 | 0.167 | 0.168 | 0.178 | 0.192 | 0.166 | 0.166 | 0.168 | 0.17 | 0.166 | 0.166 | 0.167 | 0.167 |
| ADS::kmp | 3.62 (21) | 3.97 (23) | 3.98 (1.5e+02) | 4.07 (3e+02) | 4.08 (12) | 4.06 (19) | 3.89 (1.6e+02) | 3.96 (4.3e+02) | 3.96 (14) | 4.06 (18) | 3.98 (1.6e+02) | 3.87 (3.3e+02) | 2.18 (21) | 2.18 (13) | 2.18 (84) | 2.19 (1.7e+02) | 2.2 (27) | 2.2 (14) | 2.18 (96) | 2.19 (2.8e+02) | 2.19 (16) | 2.2 (14) | 2.19 (98) | 2.19 (2.1e+02) | 1.73 (17) | 1.73 (14) | 1.73 (66) | 1.73 (1.2e+02) | 1.73 (23) | 1.73 (18) | 1.73 (77) | 1.73 (2.1e+02) | 1.73 (23) | 1.87 (19) | 1.73 (78) | 1.73 (1.7e+02) | 2.47 (24) | 2.48 (15) | 2.36 (89) | 2.53 (1.7e+02) | 2.36 (30) | 2.09 (13) | 2.36 (97) | 2.34 (2.2e+02) | 2.47 (24) | 2.62 (17) | 2.58 (1.1e+02) | 2.6 (2e+02) | 1.43 (1.8) | 1.21 (2.6) | 1.13 (2.1) | 1.12 (7.7) | 1.41 (1.9) | 1.2 (2.8) | 1.13 (1.8) | 1.12 (8.7) | 3.36 (5) | 1.21 (2.5) | 1.13 (2) | 1.11 (10) | 1.74 (17) | 1.74 (10) | 1.73 (51) | 1.59 (67) | 1.76 (17) | 1.74 (10) | 1.67 (53) | 1.5 (83) | 1.78 (22) | 1.84 (11) | 1.72 (55) | 1.5 (77) | 1.63 (9.7) | 1.63 (9.7) | 1.96 (11) | 1.64 (8.5) | 1.63 (9.8) | 1.63 (9.8) | 1.63 (9.7) | 1.64 (9.7) | 1.63 (9.8) | 1.63 (9.8) | 1.73 (10) | 1.65 (9.9) |
| std::string_view::find | 1.4 (8.1) | 1.36 (7.8) | 1.43 (53) | 1.43 (1.1e+02) | 1.4 (4.1) | 1.36 (6.2) | 1.43 (58) | 1.43 (1.6e+02) | 1.41 (4.9) | 1.36 (5.9) | 1.43 (59) | 1.43 (1.2e+02) | 0.248 (2.4) | 0.248 (1.5) | 0.268 (10) | 0.263 (20) | 0.385 (4.8) | 0.382 (2.4) | 0.389 (17) | 0.39 (49) | 0.388 (2.9) | 0.385 (2.4) | 0.392 (17) | 0.391 (38) | 0.0341 (0.34) | 0.0345 (0.28) | 0.0369 (1.4) | 0.0326 (2.2) | 0.0687 (0.92) | 0.0676 (0.71) | 0.0701 (3.1) | 0.0713 (8.5) | 0.0777 (1) | 0.0776 (0.81) | 0.0789 (3.6) | 0.0788 (7.7) | 0.496 (4.8) | 0.488 (2.9) | 0.411 (16) | 0.532 (35) | 0.435 (5.6) | 0.311 (2) | 0.465 (19) | 0.436 (40) | 0.532 (5.1) | 0.609 (3.8) | 0.608 (25) | 0.604 (47) | 2.94 (3.7) | 3.17 (6.8) | 3.63 (6.7) | 3.62 (25) | 3.28 (4.4) | 3.17 (7.4) | 3.61 (5.8) | 3.28 (25) | 2.6 (3.9) | 2.85 (5.8) | 3.29 (5.8) | 2.25 (20) | 0.233 (2.2) | 0.237 (1.4) | 0.251 (7.5) | 0.261 (11) | 0.258 (2.5) | 0.229 (1.4) | 0.215 (6.8) | 0.278 (15) | 0.214 (2.6) | 0.255 (1.5) | 0.282 (9.1) | 0.25 (13) | 5.44 (33) | 5.44 (32) | 5.99 (34) | 7.32 (38) | 5.45 (33) | 5.45 (33) | 5.99 (36) |  | 5.45 (33) |  |  |  |
| std::search | 2.16 (13) | 2.48 (14) | 2.48 (92) | 2.56 (1.9e+02) | 2.56 (7.6) | 2.55 (12) | 2.38 (97) | 2.44 (2.7e+02) | 2.44 (8.5) | 2.53 (11) | 2.46 (1e+02) | 2.36 (2e+02) | 0.468 (4.6) | 0.48 (2.9) | 0.477 (18) | 0.479 (37) | 0.554 (6.8) | 0.552 (3.5) | 0.552 (24) | 0.554 (70) | 0.551 (4.2) | 0.554 (3.4) | 0.552 (25) | 0.553 (54) | 0.229 (2.3) | 0.229 (1.8) | 0.231 (8.8) | 0.231 (16) | 0.237 (3.2) | 0.237 (2.5) | 0.238 (11) | 0.238 (28) | 0.238 (3.2) | 0.238 (2.5) | 0.238 (11) | 0.238 (23) | 0.92 (8.8) | 0.903 (5.4) | 0.751 (28) | 0.943 (62) | 0.736 (9.5) | 0.5 (3.1) | 0.766 (32) | 0.734 (68) | 0.923 (8.8) | 1.03 (6.5) | 1 (41) | 1.01 (79) | 1.52 (1.9) | 2.24 (4.8) | 3.53 (6.6) | 4.13 (28) | 1.58 (2.1) | 2.24 (5.3) | 2.94 (4.7) | 3.75 (29) | 1.4 (2.1) | 2.11 (4.3) | 3.08 (5.5) | 3.65 (33) | 0.277 (2.7) | 0.287 (1.7) | 0.305 (9.1) | 0.42 (18) | 0.282 (2.7) | 0.281 (1.7) | 0.299 (9.4) | 0.427 (24) | 0.27 (3.3) | 0.289 (1.7) | 0.32 (10) | 0.421 (22) | 2.72 (16) | 9.78 (58) | 35.8 (2e+02) | 144 (7.5e+02) | 2.72 (16) | 9.78 (59) | 35.8 (2.1e+02) |  | 2.72 (16) |  |  |  |
| std::boyer_moore_searcher | 1.81 (11) | 0.935 (5.4) | 0.811 (30) | 0.355 (26) | 2.1 (6.2) | 1.2 (5.5) | 0.749 (31) | 0.713 (78) | 1.88 (6.6) | 1.05 (4.6) | 1.05 (43) | 0.534 (46) | 0.897 (8.8) | 0.269 (1.6) | 0.141 (5.4) | 0.124 (9.5) | 0.923 (11) | 0.281 (1.8) | 0.14 (6.1) | 0.13 (16) | 0.917 (6.9) | 0.281 (1.8) | 0.149 (6.7) | 0.128 (12) | 0.822 (8.2) | 0.212 (1.7) | 0.0605 (2.3) | 0.0406 (2.8) | 0.827 (11) | 0.212 (2.2) | 0.0589 (2.6) | 0.0367 (4.4) | 0.827 (11) | 0.212 (2.2) | 0.0588 (2.7) | 0.0339 (3.3) | 1.03 (9.9) | 0.323 (1.9) | 0.152 (5.8) | 0.105 (6.9) | 0.991 (13) | 0.371 (2.3) | 0.17 (7) | 0.111 (10) | 0.994 (9.5) | 0.348 (2.2) | 0.159 (6.5) | 0.106 (8.3) | 1.86 (2.3) | 1.47 (3.2) | 0.974 (1.8) | 0.795 (5.5) | 1.97 (2.6) | 1.28 (3) | 0.92 (1.5) | 0.767 (5.9) | 1.79 (2.7) | 1.32 (2.7) | 0.952 (1.7) | 0.754 (6.8) | 0.864 (8.3) | 0.277 (1.7) | 0.172 (5.1) | 0.191 (8) | 0.88 (8.5) | 0.269 (1.6) | 0.157 (4.9) | 0.19 (11) | 0.884 (11) | 0.274 (1.6) | 0.171 (5.5) | 0.197 (10) | 3.26 (19) | 3.26 (19) | 3.27 (18) | 3.38 (18) | 3.27 (20) | 3.27 (20) | 3.27 (19) | 3.28 (19) | 3.27 (20) | 3.27 (20) | 3.27 (20) | 3.27 (20) |
| std::boyer_moore_horspool_searcher | 1.66 (9.6) | 1.13 (6.5) | 1.4 (52) | 1.2 (89) | 1.89 (5.6) | 1.34 (6.1) | 1.4 (57) | 1.39 (1.5e+02) | 1.79 (6.3) | 1.26 (5.5) | 1.52 (63) | 1.14 (97) | 0.751 (7.4) | 0.224 (1.3) | 0.117 (4.5) | 0.102 (7.8) | 0.776 (9.6) | 0.239 (1.5) | 0.12 (5.3) | 0.111 (14) | 0.776 (5.8) | 0.24 (1.5) | 0.128 (5.7) | 0.111 (11) | 0.685 (6.9) | 0.176 (1.4) | 0.0499 (1.9) | 0.0323 (2.2) | 0.69 (9.2) | 0.178 (1.9) | 0.0492 (2.2) | 0.0335 (4) | 0.69 (9.2) | 0.177 (1.8) | 0.0491 (2.2) | 0.0312 (3) | 0.856 (8.2) | 0.281 (1.7) | 0.144 (5.4) | 0.0883 (5.8) | 0.848 (11) | 0.331 (2.1) | 0.149 (6.1) | 0.117 (11) | 0.839 (8) | 0.312 (2) | 0.165 (6.8) | 0.0958 (7.5) | 1.27 (1.6) | 1.75 (3.8) | 2.15 (4) | 2.33 (16) | 1.46 (2) | 1.77 (4.2) | 2.17 (3.5) | 2.42 (19) | 1.32 (2) | 1.76 (3.6) | 2.16 (3.8) | 2.75 (25) | 0.712 (6.8) | 0.224 (1.3) | 0.144 (4.3) | 0.174 (7.3) | 0.724 (7) | 0.22 (1.3) | 0.128 (4) | 0.181 (10) | 0.726 (8.9) | 0.225 (1.4) | 0.146 (4.7) | 0.172 (8.9) | 2.72 (16) | 2.72 (16) | 2.72 (15) | 2.71 (14) | 2.72 (16) | 2.72 (16) | 2.72 (16) |  | 2.72 (16) |  |  |  |
| memmem | 0.958 (5.6) | 0.331 (1.9) | 0.227 (8.4) | 0.272 (20) | 1.11 (3.3) | 0.603 (2.8) | 0.261 (11) | 0.284 (31) | 1.07 (3.7) | 0.593 (2.6) | 0.261 (11) | 0.28 (24) | 0.222 (2.2) | 0.0517 (0.31) | 0.0265 (1) | 0.0291 (2.2) | 0.252 (3.1) | 0.078 (0.49) | 0.0401 (1.8) | 0.0304 (3.8) | 0.243 (1.8) | 0.0815 (0.51) | 0.0565 (2.5) | 0.0404 (3.9) | 0.223 (2.2) | 0.0498 (0.4) | 0.0248 (0.95) | 0.026 (1.8) | 0.239 (3.2) | 0.0706 (0.74) | 0.0323 (1.4) | 0.0288 (3.4) | 0.237 (3.2) | 0.074 (0.77) | 0.0458 (2.1) | 0.0386 (3.7) | 0.296 (2.8) | 0.0701 (0.42) | 0.0365 (1.4) | 0.0349 (2.3) | 0.263 (3.4) | 0.11 (0.69) | 0.0856 (3.5) | 0.0363 (3.4) | 0.296 (2.8) | 0.115 (0.73) | 0.0925 (3.8) | 0.0461 (3.6) | 4.67 (5.8) | 2.41 (5.2) | 2.08 (3.9) | 2.08 (14) | 4.32 (5.8) | 2.35 (5.5) | 2.53 (4) | 1.98 (15) | 4.23 (6.4) | 2.3 (4.7) | 2.62 (4.6) | 2.38 (21) | 0.22 (2.1) | 0.0733 (0.44) | 0.0564 (1.7) | 0.146 (6.1) | 0.218 (2.1) | 0.0669 (0.4) | 0.0642 (2) | 0.148 (8.2) | 0.217 (2.7) | 0.0711 (0.43) | 0.0699 (2.2) | 0.151 (7.8) | 3.81 (23) | 3.81 (23) | 3.8 (21) | 3.79 (20) | 3.8 (23) | 3.8 (23) | 3.8 (23) | 3.8 (22) | 3.8 (23) | 3.81 (23) | 3.8 (23) | 3.81 (23) |
| boost::boyer_moore | 2.28 (13) | 1.14 (6.6) | 1.23 (45) | 0.7 (52) | 2.57 (7.6) | 1.5 (6.8) | 0.915 (37) | 1.02 (1.1e+02) | 2.2 (7.7) | 1.28 (5.5) | 1.38 (57) | 0.846 (72) | 0.969 (9.5) | 0.274 (1.6) | 0.142 (5.5) | 0.126 (9.6) | 1.03 (13) | 0.31 (1.9) | 0.157 (6.9) | 0.144 (18) | 1.02 (7.7) | 0.319 (2) | 0.17 (7.6) | 0.144 (14) | 0.893 (8.9) | 0.228 (1.8) | 0.065 (2.5) | 0.0414 (2.9) | 0.898 (12) | 0.23 (2.4) | 0.0638 (2.8) | 0.0381 (4.5) | 0.9 (12) | 0.231 (2.4) | 0.0639 (2.9) | 0.0355 (3.4) | 1.21 (12) | 0.319 (1.9) | 0.156 (5.9) | 0.105 (6.9) | 1.1 (14) | 0.45 (2.8) | 0.194 (8) | 0.13 (12) | 1.13 (11) | 0.389 (2.5) | 0.187 (7.6) | 0.135 (11) | 1.25 (1.6) | 0.971 (2.1) | 0.931 (1.7) | 0.833 (5.7) | 1.2 (1.6) | 0.944 (2.2) | 0.868 (1.4) | 0.804 (6.2) | 1.17 (1.8) | 0.953 (1.9) | 0.913 (1.6) | 0.874 (7.9) | 0.878 (8.4) | 0.28 (1.7) | 0.17 (5.1) | 0.193 (8.1) | 0.876 (8.5) | 0.263 (1.6) | 0.152 (4.8) | 0.189 (10) | 0.874 (11) | 0.274 (1.6) | 0.17 (5.5) | 0.195 (10) | 0.66 (3.9) | 0.649 (3.9) | 0.65 (3.6) | 0.657 (3.4) | 0.651 (3.9) | 0.651 (3.9) | 0.815 (4.9) | 0.652 (3.8) | 0.651 (3.9) | 0.651 (3.9) | 0.651 (3.9) | 0.651 (3.9) |
| boost::boyer_moore_horspool | 1.66 (9.6) | 1.13 (6.5) | 1.4 (52) | 1.2 (89) | 1.89 (5.6) | 1.34 (6.1) | 1.39 (57) | 1.38 (1.5e+02) | 1.78 (6.2) | 1.26 (5.5) | 1.52 (63) | 1.13 (97) | 0.753 (7.4) | 0.223 (1.3) | 0.116 (4.5) | 0.102 (7.8) | 0.778 (9.6) | 0.239 (1.5) | 0.12 (5.3) | 0.11 (14) | 0.777 (5.9) | 0.24 (1.5) | 0.129 (5.7) | 0.112 (11) | 0.685 (6.9) | 0.176 (1.4) | 0.0496 (1.9) | 0.0325 (2.2) | 0.69 (9.2) | 0.178 (1.9) | 0.0492 (2.2) | 0.0338 (4) | 0.69 (9.2) | 0.177 (1.8) | 0.0493 (2.2) | 0.0314 (3) | 0.852 (8.2) | 0.282 (1.7) | 0.143 (5.4) | 0.0889 (5.8) | 0.84 (11) | 0.329 (2.1) | 0.149 (6.1) | 0.116 (11) | 0.839 (8) | 0.309 (1.9) | 0.162 (6.6) | 0.0962 (7.5) | 1.27 (1.6) | 1.86 (4) | 2.47 (4.6) | 3.07 (21) | 1.47 (2) | 1.85 (4.3) | 2.56 (4.1) | 3.2 (25) | 1.33 (2) | 1.8 (3.7) | 2.54 (4.5) | 3.83 (34) | 0.711 (6.8) | 0.224 (1.3) | 0.146 (4.3) | 0.229 (9.6) | 0.724 (7) | 0.219 (1.3) | 0.132 (4.2) | 0.236 (13) | 0.725 (8.9) | 0.225 (1.4) | 0.148 (4.8) | 0.227 (12) | 2.72 (16) | 2.71 (16) | 2.71 (15) | 2.71 (14) | 2.72 (16) | 2.72 (16) | 2.72 (16) |  | 2.72 (16) |  |  |  |
| boost::knuth_morris_pratt | 3.81 (22) | 4.04 (23) | 4.04 (1.5e+02) | 4.11 (3e+02) | 4.11 (12) | 4.12 (19) | 4.01 (1.6e+02) | 4.05 (4.4e+02) | 4.03 (14) | 4.18 (18) | 4.09 (1.7e+02) | 4 (3.4e+02) | 2.47 (24) | 2.76 (17) | 2.47 (95) | 2.47 (1.9e+02) | 2.48 (31) | 2.48 (16) | 2.51 (1.1e+02) | 2.49 (3.2e+02) | 2.48 (19) | 2.78 (17) | 2.5 (1.1e+02) | 2.48 (2.4e+02) | 2.23 (22) | 2.23 (18) | 2.22 (85) | 2.23 (1.5e+02) | 2.21 (30) | 2.23 (23) | 2.29 (1e+02) | 2.22 (2.6e+02) | 2.21 (29) | 2.21 (23) | 2.23 (1e+02) | 2.21 (2.1e+02) | 2.74 (26) | 2.77 (16) | 2.62 (99) | 2.79 (1.8e+02) | 2.64 (34) | 2.43 (15) | 2.65 (1.1e+02) | 2.62 (2.4e+02) | 2.79 (27) | 2.87 (18) | 2.84 (1.2e+02) | 2.86 (2.2e+02) | 1.61 (2) | 1.53 (3.3) | 1.4 (2.6) | 1.27 (8.7) | 1.59 (2.1) | 1.49 (3.5) | 1.25 (2) | 1.15 (8.9) | 1.51 (2.3) | 1.59 (3.2) | 1.41 (2.5) | 1.27 (11) | 2.23 (21) | 2.3 (14) | 2.25 (67) | 2.37 (99) | 2.24 (22) | 2.24 (13) | 2.26 (71) | 2.36 (1.3e+02) | 2.23 (27) | 2.25 (13) | 2.27 (73) | 2.35 (1.2e+02) | 2.7 (16) | 2.7 (16) | 2.7 (15) | 2.71 (14) | 2.7 (16) | 2.7 (16) | 2.71 (16) | 2.7 (16) | 2.69 (16) | 2.69 (16) | 2.72 (16) | 2.69 (16) |

**multi** (noise A/A at most 7%)

| | sigma4 k=1, n = 1000000 | sigma4 k=8, n = 1000000 | sigma4 k=32, n = 1000000 | sigma4 k=64, n = 1000000 | sigma4 k=256, n = 1000000 | sigma4 k=1024, n = 1000000 | sigma4 k=1, n = 10000000 | sigma4 k=8, n = 10000000 | sigma4 k=32, n = 10000000 | sigma4 k=64, n = 10000000 | sigma4 k=256, n = 10000000 | sigma4 k=1024, n = 10000000 | sigma26 k=1, n = 1000000 | sigma26 k=8, n = 1000000 | sigma26 k=32, n = 1000000 | sigma26 k=64, n = 1000000 | sigma26 k=256, n = 1000000 | sigma26 k=1024, n = 1000000 | sigma26 k=1, n = 10000000 | sigma26 k=8, n = 10000000 | sigma26 k=32, n = 10000000 | sigma26 k=64, n = 10000000 | sigma26 k=256, n = 10000000 | sigma26 k=1024, n = 10000000 | sigma256 k=1, n = 1000000 | sigma256 k=8, n = 1000000 | sigma256 k=32, n = 1000000 | sigma256 k=64, n = 1000000 | sigma256 k=256, n = 1000000 | sigma256 k=1024, n = 1000000 | sigma256 k=1, n = 10000000 | sigma256 k=8, n = 10000000 | sigma256 k=32, n = 10000000 | sigma256 k=64, n = 10000000 | sigma256 k=256, n = 10000000 | sigma256 k=1024, n = 10000000 | english k=1, n = 1000000 | english k=8, n = 1000000 | english k=32, n = 1000000 | english k=64, n = 1000000 | english k=256, n = 1000000 | english k=1024, n = 1000000 | english k=1, n = 10000000 | english k=8, n = 10000000 | english k=32, n = 10000000 | english k=64, n = 10000000 | english k=256, n = 10000000 | english k=1024, n = 10000000 | fibonacci k=1, n = 1000000 | fibonacci k=8, n = 1000000 | fibonacci k=32, n = 1000000 | fibonacci k=64, n = 1000000 | fibonacci k=256, n = 1000000 | fibonacci k=1024, n = 1000000 | fibonacci k=1, n = 10000000 | fibonacci k=8, n = 10000000 | fibonacci k=32, n = 10000000 | fibonacci k=64, n = 10000000 | fibonacci k=256, n = 10000000 | fibonacci k=1024, n = 10000000 | repeats k=1, n = 1000000 | repeats k=8, n = 1000000 | repeats k=32, n = 1000000 | repeats k=64, n = 1000000 | repeats k=256, n = 1000000 | repeats k=1024, n = 1000000 | repeats k=1, n = 10000000 | repeats k=8, n = 10000000 | repeats k=32, n = 10000000 | repeats k=64, n = 10000000 | repeats k=256, n = 10000000 | repeats k=1024, n = 10000000 | one-byte k=1, n = 1000000 | one-byte k=8, n = 1000000 | one-byte k=32, n = 1000000 | one-byte k=64, n = 1000000 | one-byte k=256, n = 1000000 | one-byte k=1024, n = 1000000 | one-byte k=1, n = 10000000 | one-byte k=8, n = 10000000 | one-byte k=32, n = 10000000 | one-byte k=64, n = 10000000 | one-byte k=256, n = 10000000 | one-byte k=1024, n = 10000000 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| ADS::MultiSearcher | 0.17 | 0.176 | 1.37 | 4.08 | 4.75 | 8.75 | 0.23 | 0.178 | 2.09 | 4.2 | 5.25 | 8.68 | 0.159 | 0.0936 | 0.156 | 0.252 | 0.516 | 0.676 | 0.159 | 0.104 | 0.154 | 0.266 | 0.512 | 0.68 | 0.0748 | 0.0852 | 0.104 | 0.135 | 0.26 | 0.286 | 0.166 | 0.0855 | 0.104 | 0.135 | 0.258 | 0.28 | 0.158 | 0.105 | 0.372 | 0.625 | 0.614 | 2.16 | 0.166 | 0.225 | 0.338 | 0.416 | 0.799 | 2.31 | 0.515 | 2.92 | 2.44 | 3.08 | 7.48 | 10.7 | 0.351 | 2.61 | 2.49 | 3.57 | 7.81 | 10.9 | 0.166 | 0.121 | 0.358 | 0.741 | 1.46 | 4.47 | 0.167 | 0.122 | 0.365 | 0.772 | 1.46 | 4.58 | 2.68 | 7.5 | 10.8 | 10.7 | 10.7 | 10.8 | 2.68 | 7.51 | 10.8 | 11.6 | 10.8 | 10.8 |
| ADS::AhoCorasick | 1.93 (11) | 2.01 (11) | 3.08 (2.2) | 4.16 (1) | 5.76 (1.2) | 8.34 (0.95) | 1.94 (8.4) | 1.97 (11) | 3.32 (1.6) | 4.18 (1) | 5.87 (1.1) | 8.53 (0.98) | 1.93 (12) | 1.94 (21) | 2.18 (14) | 2.75 (11) | 4.31 (8.3) | 6.78 (10) | 1.94 (12) | 1.94 (19) | 2.11 (14) | 2.68 (10) | 4.29 (8.4) | 6.8 (10) | 1.94 (26) | 1.94 (23) | 2.04 (20) | 2.38 (18) | 4.66 (18) | 6.78 (24) | 1.93 (12) | 1.94 (23) | 2.07 (20) | 2.42 (18) | 4.66 (18) | 6.75 (24) | 1.94 (12) | 1.93 (18) | 2.18 (5.9) | 2.46 (3.9) | 4.27 (7) | 6.25 (2.9) | 1.93 (12) | 1.94 (8.6) | 2.09 (6.2) | 2.45 (5.9) | 4.42 (5.5) | 6.14 (2.7) | 2.02 (3.9) | 2.1 (0.72) | 2.45 (1) | 3.09 (1) | 7.44 (0.99) | 10.7 (1) | 2 (5.7) | 2.12 (0.81) | 2.5 (1) | 3.57 (1) | 7.7 (0.99) | 10.8 (0.99) | 1.96 (12) | 2.05 (17) | 2.75 (7.7) | 3.92 (5.3) | 5.52 (3.8) | 5.89 (1.3) | 1.96 (12) | 2.05 (17) | 2.81 (7.7) | 3.99 (5.2) | 5.53 (3.8) | 5.94 (1.3) | 2.5 (0.93) | 8.7 (1.2) | 13.1 (1.2) | 10.8 (1) | 10.8 (1) | 13.1 (1.2) | 2.5 (0.93) | 8.72 (1.2) | 13.3 (1.2) | 10.8 (0.93) | 10.8 (1) | 13.1 (1.2) |
| std::string_view::find | 1.29 (7.6) | 10.9 (62) | 43.6 (32) | 87.2 (21) |  |  | 1.36 (5.9) | 10.9 (61) | 43.6 (21) | 87.4 (21) |  |  | 0.355 (2.2) | 3.07 (33) | 12.3 (79) | 24.6 (98) |  |  | 0.376 (2.4) | 3.02 (29) | 12.1 (78) | 24.5 (92) |  |  | 0.0337 (0.45) | 0.606 (7.1) | 2.45 (24) | 4.95 (37) |  |  | 0.0761 (0.46) | 0.619 (7.2) | 2.47 (24) | 4.95 (37) |  |  | 1.08 (6.8) | 2.17 (21) | 13.1 (35) | 20.9 (33) |  |  | 0.386 (2.3) | 2.7 (12) | 12.8 (38) | 26.4 (63) |  |  | 2.19 (4.3) | 23.5 (8.1) | 91.6 (38) | 184 (60) |  |  | 3.47 (9.9) | 20.9 (8) | 91.6 (37) | 184 (52) |  |  | 0.254 (1.5) | 1.75 (14) | 7.73 (22) | 14.9 (20) |  |  | 0.269 (1.6) | 1.74 (14) | 7.83 (21) | 14.9 (19) |  |  | 5.46 (2) | 43.7 (5.8) | 166 (15) | 333 (31) |  |  | 5.2 (1.9) | 41.6 (5.5) | 165 (15) | 330 (28) |  |  |

**suffix array** (noise A/A at most 13%)

| | sigma4, n = 100000 | sigma4, n = 1000000 | sigma4, n = 10000000 | sigma26, n = 100000 | sigma26, n = 1000000 | sigma26, n = 10000000 | sigma256, n = 100000 | sigma256, n = 1000000 | sigma256, n = 10000000 | english, n = 100000 | english, n = 1000000 | english, n = 10000000 | fibonacci, n = 100000 | fibonacci, n = 1000000 | fibonacci, n = 10000000 | repeats, n = 100000 | repeats, n = 1000000 | repeats, n = 10000000 | one-byte, n = 100000 | one-byte, n = 1000000 | one-byte, n = 10000000 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| ADS::suffixArray | 8.5 | 9.06 | 11.9 | 8.15 | 8.9 | 12.1 | 7.69 | 7.92 | 10.8 | 16.2 | 15.1 | 19.1 | 15.4 | 16 | 18.6 | 12.9 | 13 | 16.2 | 0.626 | 0.652 | 2.56 |
| ADS::suffixArraySais | 58.5 (6.9) | 68.9 (7.6) |  | 47.8 (5.9) | 68 (7.6) |  | 47 (6.1) | 69.1 (8.7) |  | 46.6 (2.9) | 67.5 (4.5) |  | 32.7 (2.1) | 48.3 (3) |  | 30.2 (2.3) | 35.7 (2.7) |  | 11.7 (19) | 12 (18) |  |
| libsais | 13.6 (1.6) | 14.3 (1.6) | 18 (1.5) | 10.6 (1.3) | 17.2 (1.9) | 22.2 (1.8) | 8.57 (1.1) | 9.56 (1.2) | 14.6 (1.3) | 16.8 (1) | 14 (0.93) | 17.9 (0.94) | 13.2 (0.86) | 14.1 (0.88) | 16.8 (0.9) | 12.5 (0.97) | 12.7 (0.98) | 15.9 (0.98) | 7.44 (12) | 6.72 (10) | 8.48 (3.3) |
| divsufsort | 38.6 (4.5) | 44.8 (4.9) | 55.3 (4.6) | 26.4 (3.2) | 36.3 (4.1) | 54.2 (4.5) | 18.1 (2.3) | 21.1 (2.7) | 31.9 (2.9) | 30.1 (1.9) | 36.9 (2.4) | 49.7 (2.6) | 32.6 (2.1) | 40 (2.5) | 53.9 (2.9) | 11.8 (0.91) | 20.7 (1.6) | 33 (2) | 1.97 (3.1) | 1.72 (2.6) | 3.63 (1.4) |

**lcp** (noise A/A at most 3%)

| | sigma4, n = 100000 | sigma4, n = 1000000 | sigma4, n = 10000000 | sigma26, n = 100000 | sigma26, n = 1000000 | sigma26, n = 10000000 | sigma256, n = 100000 | sigma256, n = 1000000 | sigma256, n = 10000000 | english, n = 100000 | english, n = 1000000 | english, n = 10000000 | fibonacci, n = 100000 | fibonacci, n = 1000000 | fibonacci, n = 10000000 | repeats, n = 100000 | repeats, n = 1000000 | repeats, n = 10000000 | one-byte, n = 100000 | one-byte, n = 1000000 | one-byte, n = 10000000 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| ADS::lcpArrayPhi | 10.5 | 12.3 | 15.1 | 4.81 | 7.39 | 13.3 | 6.24 | 4.42 | 12.3 | 7.41 | 8 | 14.4 | 3.1 | 3.31 | 12.4 | 2.98 | 3.22 | 11.8 | 2.73 | 2.49 | 6.29 |
| ADS::lcpArray (Kasai) | 19.1 (1.8) | 25.9 (2.1) |  | 9.81 (2) | 18 (2.4) |  | 12.1 (1.9) | 14.2 (3.2) |  | 13.9 (1.9) | 18.8 (2.4) |  | 4.38 (1.4) | 7.61 (2.3) |  | 4.53 (1.5) | 7.41 (2.3) |  | 3.14 (1.2) | 3.17 (1.3) |  |
| libsais plcp+lcp | 8.33 (0.8) | 9.45 (0.77) | 17.8 (1.2) | 5.28 (1.1) | 7.91 (1.1) | 15.7 (1.2) | 6.83 (1.1) | 4.6 (1) | 14.5 (1.2) | 8.22 (1.1) | 8.68 (1.1) | 17.1 (1.2) | 3.21 (1) | 3.75 (1.1) | 12.7 (1) | 3.13 (1.1) | 3.71 (1.2) | 12.1 (1) | 2.86 (1) | 2.89 (1.2) | 6.36 (1) |

**lce** (noise A/A at most 6%)

| | sigma4 random, n = 100000 | sigma4 near, n = 100000 | sigma4 random, n = 1000000 | sigma4 near, n = 1000000 | sigma4 random, n = 10000000 | sigma4 near, n = 10000000 | sigma26 random, n = 100000 | sigma26 near, n = 100000 | sigma26 random, n = 1000000 | sigma26 near, n = 1000000 | sigma26 random, n = 10000000 | sigma26 near, n = 10000000 | sigma256 random, n = 100000 | sigma256 near, n = 100000 | sigma256 random, n = 1000000 | sigma256 near, n = 1000000 | sigma256 random, n = 10000000 | sigma256 near, n = 10000000 | english random, n = 100000 | english near, n = 100000 | english random, n = 1000000 | english near, n = 1000000 | english random, n = 10000000 | english near, n = 10000000 | fibonacci random, n = 100000 | fibonacci near, n = 100000 | fibonacci random, n = 1000000 | fibonacci near, n = 1000000 | fibonacci random, n = 10000000 | fibonacci near, n = 10000000 | repeats random, n = 100000 | repeats near, n = 100000 | repeats random, n = 1000000 | repeats near, n = 1000000 | repeats random, n = 10000000 | repeats near, n = 10000000 | one-byte random, n = 100000 | one-byte near, n = 100000 | one-byte random, n = 1000000 | one-byte near, n = 1000000 | one-byte random, n = 10000000 | one-byte near, n = 10000000 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| ADS::LceIndex | 1.62 | 1.61 | 2.21 | 2.21 | 3.28 | 3.27 | 1.61 | 1.61 | 2.21 | 2.21 | 3.29 | 3.29 | 1.61 | 1.61 | 2.37 | 2.22 | 3.28 | 3.28 | 1.61 | 1.62 | 2.2 | 2.2 | 3.29 | 3.28 | 2.79 | 10.3 | 4.08 | 14.7 | 8.3 | 63.2 | 1.68 | 10.4 | 2.32 | 14.8 | 3.6 | 63.1 | 20.5 | 9.98 | 34 | 14.2 | 144 | 60.4 |
| ADS::SuffixArray::lce | 32.5 (20) | 29.2 (18) | 93.7 (42) | 103 (47) |  |  | 32.9 (20) | 27.5 (17) | 91 (41) | 90 (41) |  |  | 33.5 (21) | 24 (15) | 91.5 (39) | 93.5 (42) |  |  | 32.9 (20) | 28.3 (17) | 91.9 (42) | 98.7 (45) |  |  | 31.8 (11) | 30 (2.9) | 90.2 (22) | 101 (6.9) |  |  | 31.6 (19) | 24.6 (2.4) | 73.4 (32) | 77 (5.2) |  |  | 35.9 (1.7) | 20.6 (2.1) | 131 (3.8) | 56.9 (4) |  |  |
| direct comparison | 1.99 (1.2) | 2.93 (1.8) | 2.33 (1.1) | 6.1 (2.8) | 3.22 (0.98) | 4.41 (1.3) | 2 (1.2) | 1.93 (1.2) | 2.34 (1.1) | 2.24 (1) | 3.16 (0.96) | 3.19 (0.97) | 1.99 (1.2) | 1.94 (1.2) | 2.34 (0.99) | 2.24 (1) | 3.23 (0.98) | 3.21 (0.98) | 1.99 (1.2) | 2.94 (1.8) | 2.33 (1.1) | 4.91 (2.2) | 3.24 (0.98) | 7.86 (2.4) | 2.32 (0.83) | 841 (81) | 2.97 (0.73) | 8.23e+03 (5.6e+02) | 6.19 (0.75) | 8.44e+04 (1.3e+03) | 2.21 (1.3) | 506 (49) | 2.69 (1.2) | 651 (44) | 6.07 (1.7) | 711 (11) | 2.28e+03 (1.1e+02) | 3.38e+03 (3.4e+02) | 2.25e+04 (6.6e+02) | 3.44e+04 (2.4e+03) | 2.25e+05 (1.6e+03) | 3.43e+05 (5.7e+03) |
| sdsl rmq_succinct_sct | 801 (4.9e+02) | 92 (57) | 1.05e+03 (4.8e+02) | 119 (54) | 1.21e+03 (3.7e+02) | 233 (71) | 765 (4.8e+02) | 88.6 (55) | 1e+03 (4.5e+02) | 111 (50) | 1.23e+03 (3.7e+02) | 220 (67) | 614 (3.8e+02) | 95.7 (59) | 918 (3.9e+02) | 104 (47) | 1.28e+03 (3.9e+02) | 228 (70) | 875 (5.4e+02) | 94.1 (58) | 1.05e+03 (4.8e+02) | 121 (55) | 1.31e+03 (4e+02) | 235 (72) | 747 (2.7e+02) | 85 (8.2) | 938 (2.3e+02) | 110 (7.5) | 1.18e+03 (1.4e+02) | 225 (3.6) | 768 (4.6e+02) | 85 (8.2) | 1.06e+03 (4.6e+02) | 176 (12) | 1.48e+03 (4.1e+02) | 436 (6.9) | 325 (16) | 281 (28) | 389 (11) | 343 (24) | 570 (4) | 500 (8.3) |

**edit distance** (noise A/A at most 3%)

| | sigma4 1%, n = 100 | sigma4 1%, n = 1000 | sigma4 1%, n = 10000 | sigma4 1%, n = 100000 | sigma4 10%, n = 100 | sigma4 10%, n = 1000 | sigma4 10%, n = 10000 | sigma4 10%, n = 100000 | sigma4 unrelated, n = 100 | sigma4 unrelated, n = 1000 | sigma4 unrelated, n = 10000 | sigma4 unrelated, n = 100000 | sigma26 1%, n = 100 | sigma26 1%, n = 1000 | sigma26 1%, n = 10000 | sigma26 1%, n = 100000 | sigma26 10%, n = 100 | sigma26 10%, n = 1000 | sigma26 10%, n = 10000 | sigma26 10%, n = 100000 | sigma26 unrelated, n = 100 | sigma26 unrelated, n = 1000 | sigma26 unrelated, n = 10000 | sigma26 unrelated, n = 100000 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| ADS::levenshtein | 0.574 | 0.481 | 2.33 | 21 | 6.44 | 18.9 | 117 | 561 | 7.88 | 40.9 | 304 | 2.95e+03 | 0.606 | 0.543 | 2.62 | 24.3 | 6.62 | 23.1 | 103 | 631 | 7.84 | 41 | 304 | 2.95e+03 |
| ADS::editDistance | 99.4 (1.7e+02) | 991 (2.1e+03) |  |  | 99.7 (15) | 991 (52) |  |  | 99.5 (13) | 991 (24) |  |  | 99.5 (1.6e+02) | 991 (1.8e+03) |  |  | 99.7 (15) | 991 (43) |  |  | 99.5 (13) | 991 (24) |  |  |
| edlib | 19.6 (34) | 18.4 (38) | 28 (12) | 62.9 (3) | 19.7 (3.1) | 29.4 (1.6) | 66 (0.57) | 855 (1.5) | 19.3 (2.5) | 83.7 (2) | 428 (1.4) | 3.04e+03 (1) | 39.5 (65) | 33.7 (62) | 42.1 (16) | 73 (3) | 39.7 (6) | 43.3 (1.9) | 75.7 (0.74) | 813 (1.3) | 52.4 (6.7) | 81.4 (2) | 608 (2) | 4.67e+03 (1.6) |
| rapidfuzz | 0.738 (1.3) | 28.1 (58) | 287 (1.2e+02) | 2.97e+03 (1.4e+02) | 9.64 (1.5) | 38.6 (2) | 306 (2.6) | 3e+03 (5.3) | 12.4 (1.6) | 40.6 (0.99) | 316 (1) | 3.09e+03 (1.1) | 0.756 (1.2) | 28.8 (53) | 289 (1.1e+02) | 2.98e+03 (1.2e+02) | 9.95 (1.5) | 38.5 (1.7) | 304 (3) | 3.01e+03 (4.8) | 12.5 (1.6) | 39.9 (0.97) | 300 (0.99) | 2.92e+03 (0.99) |

**approximate search** (noise A/A at most 2%)

| | sigma4 m=16, n = 100000 | sigma4 m=64, n = 100000 | sigma4 m=256, n = 100000 | sigma4 m=16, n = 1000000 | sigma4 m=64, n = 1000000 | sigma4 m=256, n = 1000000 |
|---|---|---|---|---|---|---|
| ADS::approximateMatches | 4.51 | 3.56 | 6.75 | 4.5 | 3.57 | 7.82 |
| edlib | 6.23 (1.4) | 6.35 (1.8) | 9.3 (1.4) | 6.3 (1.4) | 6.47 (1.8) | 7.89 (1) |
| ADS::stringMatchingSingleRow | 17.2 (3.8) | 64.2 (18) |  |  |  |  |

**lcs** (noise A/A at most 1%)

| | sigma4 1%, n = 100 | sigma4 1%, n = 1000 | sigma4 1%, n = 10000 | sigma4 1%, n = 100000 | sigma4 10%, n = 100 | sigma4 10%, n = 1000 | sigma4 10%, n = 10000 | sigma4 10%, n = 100000 | sigma4 unrelated, n = 100 | sigma4 unrelated, n = 1000 | sigma4 unrelated, n = 10000 | sigma4 unrelated, n = 100000 | sigma26 1%, n = 100 | sigma26 1%, n = 1000 | sigma26 1%, n = 10000 | sigma26 1%, n = 100000 | sigma26 10%, n = 100 | sigma26 10%, n = 1000 | sigma26 10%, n = 10000 | sigma26 10%, n = 100000 | sigma26 unrelated, n = 100 | sigma26 unrelated, n = 1000 | sigma26 unrelated, n = 10000 | sigma26 unrelated, n = 100000 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| ADS::lcsLength | 0.583 | 13.2 | 161 | 1.7e+03 | 2.18 | 18.5 | 171 | 1.71e+03 | 2.37 | 18.8 | 171 | 1.71e+03 | 0.606 | 13.7 | 162 | 1.7e+03 | 2.19 | 18.6 | 171 | 1.73e+03 | 2.29 | 19 | 172 | 1.71e+03 |
| rapidfuzz | 0.813 (1.4) | 15.1 (1.1) | 210 (1.3) | 2.22e+03 (1.3) | 2.49 (1.1) | 21.5 (1.2) | 221 (1.3) | 2.23e+03 (1.3) | 2.79 (1.2) | 22.1 (1.2) | 222 (1.3) | 2.23e+03 (1.3) | 0.832 (1.4) | 15.6 (1.1) | 211 (1.3) | 2.23e+03 (1.3) | 2.46 (1.1) | 21.6 (1.2) | 222 (1.3) | 2.23e+03 (1.3) | 2.7 (1.2) | 22.1 (1.2) | 223 (1.3) | 2.24e+03 (1.3) |
| ADS::lcsTable | 134 (2.3e+02) | 2.76e+03 (2.1e+02) |  |  | 135 (62) | 2.72e+03 (1.5e+02) |  |  | 137 (58) | 2.65e+03 (1.4e+02) |  |  | 228 (3.8e+02) | 3.98e+03 (2.9e+02) |  |  | 229 (1e+02) | 3.99e+03 (2.1e+02) |  |  | 241 (1.1e+02) | 3.92e+03 (2.1e+02) |  |  |

**gcd** (noise A/A at most 0%)

| | random, n = 100000 | fibonacci, n = 100000 | random, n = 1000000 | fibonacci, n = 1000000 |
|---|---|---|---|---|
| std::gcd | 141 | 34.1 | 141 | 34.2 |
| boost::integer::gcd | 71.4 (0.51) | 56.3 (1.7) | 71.5 (0.51) | 56.5 (1.7) |
| ADS::gcd | 115 (0.82) | 181 (5.3) | 115 (0.82) | 182 (5.3) |
| ADS::binaryGcd | 66.4 (0.47) | 48.3 (1.4) | 66.4 (0.47) | 48.4 (1.4) |

**powmod** (noise A/A at most 0%)

| | odd63, n = 10000 | odd32, n = 10000 | mersenne61, n = 10000 | odd63, n = 100000 | odd32, n = 100000 | mersenne61, n = 100000 |
|---|---|---|---|---|---|---|
| boost::multiprecision::powm | 467 | 390 | 467 | 467 | 390 | 467 |
| GMP mpz_powm | 389 (0.83) | 393 (1) | 394 (0.84) | 389 (0.83) | 390 (1) | 389 (0.83) |
| hurchalla MontgomeryForm | 241 (0.52) | 240 (0.62) | 239 (0.51) | 241 (0.52) | 240 (0.62) | 239 (0.51) |
| ADS::powMod | 280 (0.6) | 275 (0.7) | 251 (0.54) | 280 (0.6) | 274 (0.7) | 251 (0.54) |

**isprime** (noise A/A at most 0%)

| | random64, n = 10000 | primes64, n = 10000 | random32, n = 10000 | random64, n = 100000 | primes64, n = 100000 | random32, n = 100000 |
|---|---|---|---|---|---|---|
| boost::multiprecision::miller_rabin_test | 687 | 1.29e+04 | 480 | 674 | 1.28e+04 | 481 |
| GMP mpz_probab_prime_p | 325 (0.47) | 4.1e+03 (0.32) | 260 (0.54) | 307 (0.46) | 3.61e+03 (0.28) | 243 (0.51) |
| hurchalla::is_prime | 114 (0.17) | 776 (0.06) | 57.7 (0.12) | 115 (0.17) | 768 (0.06) | 58.2 (0.12) |
| ADS::isPrime | 126 (0.18) | 833 (0.065) | 63.1 (0.13) | 126 (0.19) | 820 (0.064) | 61.9 (0.13) |

**factorize** (noise A/A at most 0%)

| | random64, n = 1000 | semiprime64, n = 1000 | random64, n = 10000 | semiprime64, n = 10000 |
|---|---|---|---|---|
| hurchalla::factorize | 5.66e+03 | 4.68e+04 | 6.3e+03 | 4.58e+04 |
| ADS::factorize | 6.14e+03 (1.1) | 5.22e+04 (1.1) | 6.29e+03 (1) | 5.19e+04 (1.1) |

**generators** (noise A/A at most 0%)

| | words, n = 100000 | words, n = 1000000 |
|---|---|---|
| std::mt19937_64 | 2.04 | 2.05 |
| std::minstd_rand | 3.78 (1.9) | 3.8 (1.9) |
| boost::random::mt19937_64 | 1.31 (0.64) | 1.32 (0.64) |
| boost::random::taus88 | 1.62 (0.79) | 1.63 (0.8) |
| pcg64 | 1.82 (0.89) | 1.83 (0.89) |
| pcg32 | 1.08 (0.53) | 1.09 (0.53) |
| ADS::LinearCongruential mmix | 1.08 (0.53) | 1.09 (0.53) |
| ADS::Xoshiro256 | 0.946 (0.46) | 0.891 (0.43) |
| ADS::Xoshiro256StarStar | 0.879 (0.43) | 0.878 (0.43) |
| ADS::WyRand | 0.703 (0.34) | 0.66 (0.32) |
| ADS::Philox4x32 | 6.49 (3.2) | 6.49 (3.2) |
| ADS::Philox4x64 | 2.93 (1.4) | 2.94 (1.4) |

**bounded** (noise A/A at most 1%)

| | below2^32, n = 100000 | below2^32, n = 1000000 |
|---|---|---|
| std::uniform_int_distribution | 2.43 | 2.44 |
| boost::random::uniform_int_distribution | 3.78 (1.6) | 3.85 (1.6) |
| ADS::uniformBelow | 2.16 (0.89) | 2.17 (0.89) |

**shuffle** (noise A/A at most 6%)

| | uint32, n = 100000 | uint32, n = 1000000 |
|---|---|---|
| std::shuffle | 1.75 | 2.22 |
| std::shuffle mt19937_64 | 2.88 (1.6) | 2.55 (1.1) |
| ADS::shuffle | 2.45 (1.4) | 2.94 (1.3) |
| ADS::shuffleFast | 1.39 (0.79) | 2.02 (0.91) |

**normal** (noise A/A at most 1%)

| | sum, n = 100000 | sum, n = 1000000 |
|---|---|---|
| std::normal_distribution | 8.03 | 8.5 |
| boost::random::normal_distribution | 3.35 (0.42) | 3.59 (0.42) |
| ADS::normalZiggurat | 1.71 (0.21) | 1.9 (0.22) |

**exponential** (noise A/A at most 0%)

| | sum, n = 100000 | sum, n = 1000000 |
|---|---|---|
| std::exponential_distribution | 5.24 | 5.36 |
| boost::random::exponential_distribution | 3.26 (0.62) | 3.31 (0.62) |
| ADS::exponentialZiggurat | 1.84 (0.35) | 2.12 (0.4) |

**discrete** (noise A/A at most 0%)

| | k=100, n = 100000 | k=100000, n = 100000 | k=100, n = 1000000 | k=100000, n = 1000000 |
|---|---|---|---|---|
| std::discrete_distribution | 33.4 | 103 | 33.4 | 103 |
| boost::random::discrete_distribution | 9.4 (0.28) | 11.3 (0.11) | 10.1 (0.3) | 12.3 (0.12) |
| ADS::AliasTable | 4.74 (0.14) | 6.06 (0.059) | 4.93 (0.15) | 6.29 (0.061) |

**sampling** (noise A/A at most 0%)

| | 1000, n = 1000000 | 1000, n = 10000000 | positions of 1e8, n = 1000 | positions of 1e8, n = 100000 | positions of 1e8, n = 1000000 |
|---|---|---|---|---|---|
| std::sample forward | 1.37 | 1.36 |  |  |  |
| std::sample input | 2.75 (2) | 2.74 (2) |  |  |  |
| ADS::reservoirSampling | 2.21 (1.6) | 2.19 (1.6) |  |  |  |
| ADS::sampleBySkips | 0.021 (0.015) | 0.0021 (0.0015) | 21.3 | 32.9 | 33.9 |
| ADS::reservoirSampleL | 0.218 (0.16) | 0.0305 (0.022) |  |  |  |
| ADS::reservoirSampleL input | 1.33 (0.97) | 1.13 (0.83) |  |  |  |
| std::sample |  |  | 2.1e+05 | 2.17e+03 | 254 |
| ADS::sampleBySorting |  |  | 11 | 35 | 43.9 |
| ADS::sampleByDictionary |  |  | 70.4 | 99.1 | 149 |

**queue** (noise A/A at most 2%)

| | fill-drain, n = 100000 | steady, n = 100000 | fill-drain, n = 1000000 | steady, n = 1000000 |
|---|---|---|---|---|
| std::deque | 1.56 | 1.28 | 1.58 | 1.29 |
| boost::circular_buffer | 2.36 (1.5) | 0.813 (0.63) | 2.06 (1.3) | 0.821 (0.64) |
| boost::container::devector | 2.34 (1.5) | 1.44 (1.1) | 2.05 (1.3) | 1.45 (1.1) |
| ADS::ArrayQueue | 0.488 (0.31) | 0.703 (0.55) | 0.421 (0.27) | 0.708 (0.55) |
| ADS::LinkedQueue | 2.33 (1.5) | 2.03 (1.6) | 2.34 (1.5) | 2.14 (1.7) |
| ADS::Dequeue | 4.83 (3.1) | 3.57 (2.8) | 4.98 (3.2) | 3.55 (2.8) |
| ADS::RingDeque | 1.11 (0.71) | 0.811 (0.63) | 1.01 (0.64) | 0.816 (0.63) |

**deque** (noise A/A at most 0%)

| | mixed, n = 100000 | mixed, n = 1000000 |
|---|---|---|
| std::deque | 7.02 | 7.04 |
| boost::circular_buffer | 6.32 (0.9) | 6.37 (0.9) |
| boost::container::devector | 6.16 (0.88) | 6.18 (0.88) |
| ADS::Dequeue | 6.68 (0.95) | 6.72 (0.95) |
| ADS::RingDeque | 6.44 (0.92) | 6.42 (0.91) |

**stack** (noise A/A at most 1%)

| | push-pop, n = 100000 | push-pop, n = 1000000 |
|---|---|---|
| std::vector | 0.97 | 0.828 |
| std::deque | 1.68 (1.7) | 1.69 (2) |
| boost::container::devector | 2.01 (2.1) | 2.07 (2.5) |
| ADS::RingDeque | 1.02 (1.1) | 0.874 (1.1) |
| ADS::ArrayStack | 0.2 (0.21) | 0.204 (0.25) |
| ADS::MultiStack | 3.44 (3.5) | 3.42 (4.1) |

**hull** (noise A/A at most 1%)

| | square, n = 100000 | disk, n = 100000 | circle, n = 100000 | square, n = 1000000 | disk, n = 1000000 | circle, n = 1000000 |
|---|---|---|---|---|---|---|
| boost::geometry::convex_hull | 104 | 90.5 | 95.2 | 98.5 | 102 | 98.2 |
| CGAL::convex_hull_2 | 51.6 (0.5) | 49.7 (0.55) | 115 (1.2) | 72.3 (0.73) | 54.2 (0.53) | 118 (1.2) |
| CGAL::ch_graham_andrew | 89.1 (0.86) | 90.2 (1) | 98.6 (1) | 97.3 (0.99) | 104 (1) | 117 (1.2) |
| ADS::graham | 153 (1.5) | 155 (1.7) | 141 (1.5) | 184 (1.9) | 182 (1.8) | 158 (1.6) |
| ADS::convexHull | 8.63 (0.083) | 11.2 (0.12) | 33.6 (0.35) | 8.56 (0.087) | 11.5 (0.11) | 34.8 (0.35) |

**closest** (noise A/A at most 0%)

| | square, n = 100000 | lines, n = 100000 | strip, n = 100000 | square, n = 1000000 | lines, n = 1000000 | strip, n = 1000000 |
|---|---|---|---|---|---|---|
| ADS::closestPair | 180 | 153 | 178 | 250 | 179 | 238 |
| ADS::closestPairSweep | 13.6 (0.076) | 7.59 (0.049) | 57.7 (0.32) | 14.9 (0.06) | 6.53 (0.037) | 59.2 (0.25) |

**gemm** (noise A/A at most 2%)

| | double, n = 64 | double, n = 256 | double, n = 1024 | double, n = 2048 | double, n = 4096 |
|---|---|---|---|---|---|
| Eigen | 25.7 | 22.9 | 22.4 | 22.4 | 22.5 |
| OpenBLAS | 17.8 (0.69) | 18.5 (0.81) | 18.1 (0.81) | 18 (0.8) | 18 (0.8) |
| ADS::gemm | 17.5 (0.68) | 18.6 (0.81) | 18.1 (0.81) | 18.1 (0.81) | 18 (0.8) |
| ADS::multiplyNaive | 79.8 (3.1) | 63.8 (2.8) |  |  |  |
| ADS::strassen | 92 (3.6) | 105 (4.6) |  |  |  |
| ADS::multiplyStrassen |  |  |  |  | 16.8 (0.75) |
| ADS::gemm own | 58.3 (2.3) | 63.9 (2.8) | 74.9 (3.3) | 75.5 (3.4) | 77.2 (3.4) |
| ADS::multiplyStrassen own |  |  |  |  | 67.8 (3) |

**transpose** (noise A/A at most 1%)

| | double, n = 64 | double, n = 256 | double, n = 1024 | double, n = 2048 | double, n = 4096 |
|---|---|---|---|---|---|
| Eigen | 0.247 | 2.16 | 3.02 | 9.2 | 11 |
| ADS::transpose | 0.256 (1) | 0.751 (0.35) | 1.7 (0.56) | 5.27 (0.57) | 5.29 (0.48) |
| ADS::transpose (book) | 0.952 (3.9) | 3.62 (1.7) | 4.73 (1.6) | 5.62 (0.61) | 6.26 (0.57) |

**spmv** (noise A/A at most 8%)

| | random, n = 100000 | laplacian, n = 100000 | random, n = 1000000 | laplacian, n = 1000000 |
|---|---|---|---|---|
| Eigen | 0.761 | 0.524 | 1.54 | 0.765 |
| ADS::CsrMatrix | 0.709 (0.93) | 0.435 (0.83) | 1.36 (0.88) | 0.83 (1.1) |
| ADS::SellMatrix<8> | 0.721 (0.95) | 0.419 (0.8) | 1.43 (0.93) | 0.738 (0.96) |
| ADS::SellMatrix<4> | 0.732 (0.96) | 0.418 (0.8) | 1.71 (1.1) | 0.682 (0.89) |
| ADS::SparseMatrix | 1.53 (2) | 1.1 (2.1) |  |  |

**sptranspose** (noise A/A at most 1%)

| | random, n = 100000 | laplacian, n = 100000 | random, n = 1000000 | laplacian, n = 1000000 |
|---|---|---|---|---|
| Eigen | 3.95 | 2.67 | 18.3 | 5.9 |
| ADS::CsrMatrix | 5.47 (1.4) | 1.55 (0.58) | 18.1 (0.99) | 5.65 (0.96) |

**bfs** (noise A/A at most 3%)

| | gnm4, n = 100000 | grid, n = 99856 | road, n = 100000 | rmat, n = 100000 | gnm4, n = 1000000 | grid, n = 1000000 | road, n = 1000000 | rmat, n = 1000000 |
|---|---|---|---|---|---|---|---|---|
| std vector queue | 5.2 | 2.48 | 8.57 | 2.18 | 16.5 | 5.38 | 0.0448 | 5.52 |
| Boost csr queue | 4.82 (0.93) | 2.43 (0.98) | 8.04 (0.94) | 2.1 (0.96) | 9.8 (0.59) | 3.73 (0.69) | 0.0438 (0.98) | 3.81 (0.69) |
| ADS StaticGraph ArrayQueue | 4.94 (0.95) | 3.05 (1.2) | 8.74 (1) | 2.09 (0.96) | 10 (0.6) | 4.61 (0.86) | 0.0441 (0.98) | 3.74 (0.68) |

**bfm** (noise A/A at most 1%)

| | grid, n = 99856 | road, n = 100000 | grid, n = 1000000 | road, n = 1000000 |
|---|---|---|---|---|
| std vector queue | 121 | 79.8 | 500 | 0.0603 |
| Boost csr queue | 105 (0.87) | 79.3 (0.99) | 445 (0.89) | 0.0609 (1) |
| ADS StaticGraph ArrayQueue | 115 (0.95) | 85.9 (1.1) | 475 (0.95) | 0.0578 (0.96) |

**dijkstra** (noise A/A at most 2%)

| | gnm4, n = 100000 | gnm16, n = 100000 | grid, n = 99856 | road, n = 100000 | rmat, n = 100000 | gnm4, n = 1000000 | gnm16, n = 1000000 | grid, n = 1000000 | road, n = 1000000 | rmat, n = 1000000 |
|---|---|---|---|---|---|---|---|---|---|---|
| std vector set | 102 | 64.7 | 46.8 | 42.8 | 44.2 | 220 | 157 | 62.7 | 0.0872 | 74 |
| Boost csr d_ary_heap<4> | 53 (0.52) | 23.1 (0.36) | 21.8 (0.47) | 27 (0.63) | 18.1 (0.41) | 148 (0.67) | 64 (0.41) | 30.1 (0.48) | 0.0695 (0.8) | 37.4 (0.51) |
| Boost csr d_ary_heap<2> | 72.2 (0.71) | 29.8 (0.46) | 26.1 (0.56) | 30.6 (0.72) | 23.4 (0.53) | 208 (0.95) | 89 (0.57) | 36.9 (0.59) | 0.0696 (0.8) | 47.7 (0.65) |
| Boost csr pairing_heap | 133 (1.3) | 47.8 (0.74) | 65.1 (1.4) | 65.9 (1.5) | 37.4 (0.85) | 294 (1.3) | 109 (0.7) | 84.7 (1.4) | 0.0707 (0.81) | 65.2 (0.88) |
| Boost csr fibonacci_heap | 94.2 (0.92) | 35.6 (0.55) | 44.6 (0.95) | 47.8 (1.1) | 29.6 (0.67) | 200 (0.91) | 85 (0.54) | 57.8 (0.92) | 0.0703 (0.81) | 50.5 (0.68) |
| ADS StaticGraph HeapPriorityQueue<4> | 57.6 (0.56) | 23.4 (0.36) | 26.7 (0.57) | 30.1 (0.7) | 18.2 (0.41) | 134 (0.61) | 57.5 (0.37) | 35.3 (0.56) | 0.0727 (0.83) | 32.3 (0.44) |
| ADS StaticGraph HeapPriorityQueue<2> | 60.9 (0.6) | 25.8 (0.4) | 23.1 (0.49) | 26.5 (0.62) | 19.8 (0.45) | 142 (0.65) | 62 (0.39) | 31.9 (0.51) | 0.0724 (0.83) | 35 (0.47) |
| ADS StaticGraph IndexedDaryHeap<4> | 34.7 (0.34) | 15.2 (0.24) | 19.4 (0.41) | 24.5 (0.57) | 12.1 (0.27) | 83.4 (0.38) | 33.2 (0.21) | 27.8 (0.44) | 0.0699 (0.8) | 21.3 (0.29) |
| ADS StaticGraph interleaved IndexedDaryHeap<4> | 34.7 (0.34) | 14.1 (0.22) | 19.2 (0.41) | 24.6 (0.57) | 11.8 (0.27) | 81.4 (0.37) | 33 (0.21) | 27.9 (0.45) | 0.0691 (0.79) | 20.6 (0.28) |
| ADS StaticGraph IndexedDaryHeap<2> | 39.4 (0.39) | 18.4 (0.28) | 19.7 (0.42) | 24.1 (0.56) | 13.9 (0.31) | 93.8 (0.43) | 38.4 (0.24) | 28.4 (0.45) | 0.0728 (0.83) | 25 (0.34) |
| ADS StaticGraph PairingHeap | 55.3 (0.54) | 25.1 (0.39) | 22.4 (0.48) | 28.1 (0.66) | 18.5 (0.42) | 140 (0.64) | 68.4 (0.44) | 32.4 (0.52) | 0.0701 (0.8) | 35.5 (0.48) |
| ADS StaticGraph FibonacciHeapPriorityQueue | 67 (0.66) | 27 (0.42) | 29.9 (0.64) | 36.5 (0.85) | 21.3 (0.48) | 180 (0.82) | 75.8 (0.48) | 40.7 (0.65) | 0.0702 (0.81) | 41.9 (0.57) |

**prim** (noise A/A at most 3%)

| | gnm4, n = 100000 | grid, n = 99856 | road, n = 100000 | rmat, n = 100000 | gnm4, n = 1000000 | grid, n = 1000000 | road, n = 1000000 | rmat, n = 1000000 |
|---|---|---|---|---|---|---|---|---|
| std vector set | 160 | 138 | 157 | 61.6 | 394 | 221 | 39.9 | 128 |
| Boost csr d_ary_heap<4> | 46.9 (0.29) | 52.5 (0.38) | 75.7 (0.48) | 21.3 (0.35) | 139 (0.35) | 104 (0.47) | 34.6 (0.87) | 52.6 (0.41) |
| Boost csr d_ary_heap<2> | 59 (0.37) | 66.4 (0.48) | 93.7 (0.6) | 27.8 (0.45) | 189 (0.48) | 141 (0.64) | 52 (1.3) | 73.6 (0.58) |
| Boost csr pairing_heap | 59 (0.37) | 48.2 (0.35) | 63.4 (0.4) | 31.9 (0.52) | 146 (0.37) | 78.9 (0.36) | 16.6 (0.41) | 74.5 (0.58) |
| Boost csr fibonacci_heap | 58.8 (0.37) | 55.9 (0.41) | 80.7 (0.51) | 32.7 (0.53) | 143 (0.36) | 86.2 (0.39) | 25.5 (0.64) | 67.6 (0.53) |
| ADS StaticGraph HeapPriorityQueue<4> | 46.6 (0.29) | 56.2 (0.41) | 75.2 (0.48) | 21.5 (0.35) | 119 (0.3) | 95.3 (0.43) | 41 (1) | 45.9 (0.36) |
| ADS StaticGraph HeapPriorityQueue<2> | 49.7 (0.31) | 54.2 (0.39) | 75.1 (0.48) | 23.8 (0.39) | 128 (0.32) | 98.8 (0.45) | 32 (0.8) | 51.7 (0.41) |
| ADS StaticGraph IndexedDaryHeap<4> | 30.1 (0.19) | 31.8 (0.23) | 46.6 (0.3) | 13.8 (0.22) | 64.2 (0.16) | 51 (0.23) | 18 (0.45) | 24.3 (0.19) |
| ADS StaticGraph interleaved IndexedDaryHeap<4> | 30.7 (0.19) | 32 (0.23) | 46.7 (0.3) | 14.6 (0.24) | 63.5 (0.16) | 53.7 (0.24) | 18.1 (0.45) | 24.9 (0.2) |
| ADS StaticGraph IndexedDaryHeap<2> | 35.9 (0.22) | 37.2 (0.27) | 53.2 (0.34) | 16.9 (0.27) | 74.2 (0.19) | 60.8 (0.28) | 19.2 (0.48) | 29.5 (0.23) |
| ADS StaticGraph PairingHeap | 35.5 (0.22) | 26.8 (0.19) | 37.4 (0.24) | 17.9 (0.29) | 94.1 (0.24) | 47.1 (0.21) | 6.17 (0.15) | 43.5 (0.34) |
| ADS StaticGraph FibonacciHeapPriorityQueue | 47.9 (0.3) | 51.8 (0.38) | 73.1 (0.47) | 25.3 (0.41) | 123 (0.31) | 75.2 (0.34) | 30.8 (0.77) | 56.7 (0.44) |

**kruskal** (noise A/A at most 1%)

| | gnm4, n = 100000 | grid, n = 99856 | road, n = 100000 | rmat, n = 100000 | gnm4, n = 1000000 | grid, n = 1000000 | road, n = 1000000 | rmat, n = 1000000 |
|---|---|---|---|---|---|---|---|---|
| Boost disjoint_sets | 72.9 | 76.2 | 61.7 | 70.7 | 83.1 | 89.8 | 65 | 85.7 |
| ADS UnionFind | 72.3 (0.99) | 75 (0.98) | 58.8 (0.95) | 69.5 (0.98) | 82.8 (1) | 87 (0.97) | 60.6 (0.93) | 86.1 (1) |
| ADS DisjointSets rank full | 72.4 (0.99) | 74.8 (0.98) | 60 (0.97) | 71.1 (1) | 84.2 (1) | 88.4 (0.98) | 62.7 (0.96) | 86.3 (1) |
| ADS MFSet | 73.7 (1) | 77.1 (1) | 62.5 (1) | 71.4 (1) | 85.2 (1) | 91.9 (1) | 66.3 (1) | 89.1 (1) |

**union-find** (noise A/A at most 0%)

| | random, n = 100000 | random, n = 1000000 |
|---|---|---|
| Boost disjoint_sets | 11.6 | 14.9 |
| ADS UnionFind | 10.6 (0.91) | 13.6 (0.92) |
| ADS DisjointSets rank full | 11.4 (0.98) | 14.8 (1) |
| ADS MFSet | 12.6 (1.1) | 16.1 (1.1) |

**scc** (noise A/A at most 1%)

| | gnm4, n = 10000 | road, n = 10000 | rmat, n = 10000 | gnm4, n = 100000 | road, n = 100000 | rmat, n = 100000 |
|---|---|---|---|---|---|---|
| std vector | 88.5 | 84.2 | 175 | 145 | 136 | 415 |
| Boost csr | 92.6 (1) | 89.2 (1.1) | 175 (1) | 140 (0.97) | 133 (0.97) | 411 (0.99) |
| Boost csr strong_components | 10.4 (0.12) | 7.72 (0.092) | 7.01 (0.04) | 19.4 (0.13) | 16.4 (0.12) | 9.9 (0.024) |
| ADS StaticGraph | 85.3 (0.96) | 81.1 (0.96) | 171 (0.98) | 133 (0.92) | 124 (0.91) | 408 (0.98) |
| ADS StaticGraph sccTarjan | 6.5 (0.073) | 5.64 (0.067) | 4.75 (0.027) | 16.2 (0.11) | 15.4 (0.11) | 7.17 (0.017) |
| ADS StaticGraph sccPearce | 8.89 (0.1) | 7.85 (0.093) | 4.78 (0.027) | 16 (0.11) | 15 (0.11) | 6.53 (0.016) |

**euler** (noise A/A at most 2%)

| | walk, n = 100000 | uwalk, n = 100000 | walk, n = 1000000 | uwalk, n = 1000000 |
|---|---|---|---|---|
| std vector | 44.2 | 61.6 | 121 | 186 |
| Boost csr | 42.7 (0.97) | 61.5 (1) | 122 (1) | 183 (0.98) |
| ADS StaticGraph | 42.5 (0.96) | 58.1 (0.94) | 118 (0.98) | 176 (0.95) |

**matching** (noise A/A at most 3%)

| | gnm4, n = 100000 | grid, n = 99856 | rmat, n = 100000 | gnm4, n = 1000000 | grid, n = 1000000 | rmat, n = 1000000 |
|---|---|---|---|---|---|---|
| std vector | 78.8 | 3.44 | 11.5 | 252 | 3.75 | 19.4 |
| ADS StaticGraph | 74.7 (0.95) | 1.45 (0.42) | 8.64 (0.75) | 230 (0.91) | 1.56 (0.42) | 10.5 (0.54) |
| LEMON MaxMatching | 214 (2.7) | 1.53 (0.44) | 16.7 (1.5) | 801 (3.2) | 1.84 (0.49) | 38.7 (2) |
| Boost adjacency_list edmonds | 7.7e+03 (98) | 4.36e+03 (1.3e+03) | 884 (77) | 1.54e+05 (6.1e+02) | 1.51e+05 (4e+04) | 9.77e+03 (5e+02) |

**grid-bfs** (noise A/A at most 1%)

| | 4 moves, n = 99856 | 8 moves, n = 99856 | 4 moves, n = 1000000 | 8 moves, n = 1000000 |
|---|---|---|---|---|
| ADS GridGraph | 6.27 | 5.95 | 6.56 | 6.26 |
| ADS StaticGraph | 6.66 (1.1) | 4.66 (0.78) | 8.32 (1.3) | 6.15 (0.98) |
| Boost grid_graph | 11.8 (1.9) |  | 12 (1.8) |  |

**grid-dijkstra** (noise A/A at most 1%)

| | 4 moves, n = 99856 | 8 moves, n = 99856 | 4 moves, n = 1000000 | 8 moves, n = 1000000 |
|---|---|---|---|---|
| ADS GridGraph | 28.5 | 20.2 | 33 | 23.5 |
| ADS StaticGraph | 29.2 (1) | 19.1 (0.94) | 43.4 (1.3) | 29.9 (1.3) |
| Boost grid_graph | 35.7 (1.3) |  | 40.2 (1.2) |  |

**wmatching** (noise A/A at most 2%)

| | gnm4, n = 2000 | gnm4, n = 20000 |
|---|---|---|
| ADS | 1.12e+04 | 2.61e+05 |
| LEMON MaxWeightedMatching | 369 (0.033) | 533 (0.002) |
| Boost adjacency_list | 6.65e+05 (59) | 6.24e+07 (2.4e+02) |

**spsc** (noise A/A at most 6%)

| | throughput, n = 1000000 | pingpong, n = 100000 | throughput, n = 10000000 | pingpong, n = 1000000 |
|---|---|---|---|---|
| boost::lockfree::spsc_queue | 10.9 | 245 | 8.02 | 215 |
| rigtorp::SPSCQueue | 7.6 (0.7) | 227 (0.93) | 4.18 (0.52) | 195 (0.91) |
| moodycamel::ReaderWriterQueue | 9.95 (0.91) | 210 (0.86) | 8.7 (1.1) | 181 (0.84) |
| folly::ProducerConsumerQueue | 11.1 (1) | 218 (0.89) | 8.28 (1) | 194 (0.9) |
| ADS::SPSCQueue | 8.99 (0.82) | 220 (0.9) | 6.1 (0.76) | 186 (0.86) |

**mpsc** (noise A/A at most 1%)

| | throughput, n = 1000000 | throughput, n = 10000000 |
|---|---|---|
| boost::lockfree::queue | 152 | 146 |
| moodycamel::ConcurrentQueue | 18.9 (0.12) | 15.8 (0.11) |
| moodycamel::ConcurrentQueue tokens | 9.03 (0.06) | 6.16 (0.042) |
| ADS::MPSCQueue | 5.9 (0.039) | 2.89 (0.02) |
| ADS::MPSCInbox | 49.2 (0.32) | 52.4 (0.36) |

**mpmc** (noise A/A at most 4%)

| | throughput, n = 1000000 | throughput, n = 10000000 |
|---|---|---|
| boost::lockfree::queue | 155 | 151 |
| moodycamel::ConcurrentQueue | 141 (0.91) | 138 (0.91) |
| ADS::MPMCQueue | 8 (0.052) | 5.48 (0.036) |

**steal** (noise A/A at most 8%)

| | owner, n = 1000000 | thief, n = 1000000 |
|---|---|---|
| std::deque + std::mutex | 6.78 | 94.8 |
| ADS::WorkStealingDeque | 6.6 (0.97) | 18.2 (0.19) |

**wake** (no A/A run: the noise is that of the other tables)

| | latency, n = 2000 | idle, n = 1 | throughput, n = 1000000 |
|---|---|---|---|
| ADS::SPSCQueue waitPop | 7.26e+03 | 229 | 20 |
| ADS::MPSCQueue waitPop | 7.43e+03 (1) | 226 (0.99) | 7.78 (0.39) |
| ADS::MPSCInbox waitTake | 7.5e+03 (1) | 252 (1.1) | 5.46 (0.27) |
| poll + sleep 100 us | 7.91e+04 (11) | 2.13e+04 (93) | 7.28 (0.36) |
| std::condition_variable | 7.88e+03 (1.1) | 110 (0.48) | 68.7 (3.4) |
| moodycamel::BlockingReaderWriterQueue | 7.19e+03 (0.99) | 112 (0.49) | 17.5 (0.88) |
| moodycamel::BlockingConcurrentQueue | 3.69e+03 (0.51) | 143 (0.63) | 37.2 (1.9) |

**eliasfano** (noise A/A at most 2%)

| | build, n = 100000 | access, n = 100000 | nextGEQ, n = 100000 | build clustered, n = 100000 | access clustered, n = 100000 | nextGEQ clustered, n = 100000 | build, n = 1000000 | access, n = 1000000 | nextGEQ, n = 1000000 | build clustered, n = 1000000 | access clustered, n = 1000000 | nextGEQ clustered, n = 1000000 | build, n = 10000000 | access, n = 10000000 | nextGEQ, n = 10000000 | build clustered, n = 10000000 | access clustered, n = 10000000 | nextGEQ clustered, n = 10000000 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| ADS::EliasFano | 3.59 | 11.7 | 27.3 | 3.22 | 11.8 | 18.3 | 3.59 | 13.9 | 31.2 | 3.27 | 14 | 20.8 | 3.61 | 18.9 | 39.9 | 3.33 | 19.4 | 26 |
| ADS::EliasFano lazy | 4.16 (1.2) | 10.4 (0.89) | 28.9 (1.1) | 3.91 (1.2) | 10.7 (0.9) | 19.8 (1.1) | 4.2 (1.2) | 12.6 (0.9) | 33.2 (1.1) | 3.92 (1.2) | 12.6 (0.9) | 22 (1.1) | 4.2 (1.2) | 17.4 (0.92) | 42.7 (1.1) | 3.92 (1.2) | 17.2 (0.89) | 27.9 (1.1) |
| sdsl::sd_vector | 4.41 (1.2) | 18.2 (1.6) | 33.1 (1.2) | 4.34 (1.3) | 20.8 (1.8) | 22.7 (1.2) | 4.31 (1.2) | 21.9 (1.6) | 39.2 (1.3) | 4.25 (1.3) | 24.6 (1.8) | 25.8 (1.2) | 4.76 (1.3) | 31.1 (1.7) | 53.7 (1.3) | 4.71 (1.4) | 34.1 (1.8) | 35.6 (1.4) |
| sux::EliasFano | 29.5 (8.2) | 10.1 (0.86) | 21.8 (0.8) | 10.8 (3.4) | 12.5 (1.1) | 13.2 (0.72) | 29.5 (8.2) | 12 (0.86) | 25.7 (0.82) | 12.2 (3.7) | 14.5 (1) | 14.9 (0.72) | 29.4 (8.1) | 16.2 (0.86) | 34.1 (0.85) | 11.2 (3.4) | 18.6 (0.96) | 20 (0.77) |
| succinct::elias_fano | 5 (1.4) | 12 (1) | 28.3 (1) | 5 (1.6) | 12.3 (1) | 14.6 (0.8) | 5 (1.4) | 15.2 (1.1) | 32.6 (1) | 5.03 (1.5) | 15.6 (1.1) | 17.3 (0.83) | 4.98 (1.4) | 23.4 (1.2) | 43.8 (1.1) | 4.93 (1.5) | 23.3 (1.2) | 26.4 (1) |
| ADS::PartitionedEliasFano | 3.36 (0.94) | 11.2 (0.96) | 40.1 (1.5) | 2.97 (0.92) | 11.8 (1) | 25.7 (1.4) | 3.43 (0.96) | 14.7 (1.1) | 45.8 (1.5) | 3.05 (0.93) | 14.9 (1.1) | 30.8 (1.5) | 3.54 (0.98) | 23.8 (1.3) | 61.4 (1.5) | 3.16 (0.95) | 24.1 (1.2) | 46.7 (1.8) |

**space** (noise A/A at most 0%)

| | eliasfano, n = 100000 | eliasfano clustered, n = 100000 | parentheses, n = 100000 | wavelet 8 bits, n = 100000 | wavelet 16 bits, n = 100000 | wavelet 8 bits skewed, n = 100000 | dac, n = 100000 | bitvector 50%, n = 100000 | bitvector 10%, n = 100000 | bitvector 1%, n = 100000 | rrr 50%, n = 100000 | rrr 10%, n = 100000 | rrr 1%, n = 100000 | entropy text, n = 100000 | entropy skewed, n = 100000 | integers vbyte, n = 100000 | integers packed, n = 100000 | integers sorted, n = 100000 | integers gamma, n = 100000 | integers delta, n = 100000 | fmindex, n = 100000 | pgm uniform, n = 100000 | pgm lognormal, n = 100000 | pgm clustered, n = 100000 | urls stringdicts, n = 100000 | words stringdicts, n = 100000 | eliasfano, n = 1000000 | eliasfano clustered, n = 1000000 | parentheses, n = 1000000 | wavelet 8 bits, n = 1000000 | wavelet 16 bits, n = 1000000 | wavelet 8 bits skewed, n = 1000000 | dac, n = 1000000 | bitvector 50%, n = 1000000 | bitvector 10%, n = 1000000 | bitvector 1%, n = 1000000 | rrr 50%, n = 1000000 | rrr 10%, n = 1000000 | rrr 1%, n = 1000000 | entropy text, n = 1000000 | entropy skewed, n = 1000000 | integers vbyte, n = 1000000 | integers packed, n = 1000000 | integers sorted, n = 1000000 | integers gamma, n = 1000000 | integers delta, n = 1000000 | fmindex, n = 1000000 | pgm uniform, n = 1000000 | pgm lognormal, n = 1000000 | pgm clustered, n = 1000000 | urls stringdicts, n = 1000000 | words stringdicts, n = 1000000 | eliasfano, n = 10000000 | eliasfano clustered, n = 10000000 | lavector uniform, n = 100000 | lavector clustered, n = 100000 | lavector line, n = 100000 | lavector postings, n = 100000 | lavector uniform, n = 1000000 | lavector clustered, n = 1000000 | lavector line, n = 1000000 | lavector postings, n = 1000000 | parentheses, n = 10000000 | wavelet 8 bits, n = 10000000 | wavelet 16 bits, n = 10000000 | wavelet 8 bits skewed, n = 10000000 | dac, n = 10000000 | bitvector 50%, n = 10000000 | bitvector 10%, n = 10000000 | bitvector 1%, n = 10000000 | rrr 50%, n = 10000000 | rrr 10%, n = 10000000 | rrr 1%, n = 10000000 | entropy text, n = 10000000 | entropy skewed, n = 10000000 | integers vbyte, n = 10000000 | integers packed, n = 10000000 | integers sorted, n = 10000000 | integers gamma, n = 10000000 | integers delta, n = 10000000 | fmindex, n = 10000000 | rindex, n = 100000 | rindex, n = 1000000 | rindex, n = 10000000 | lavector uniform, n = 10000000 | lavector clustered, n = 10000000 | lavector line, n = 10000000 | lavector postings, n = 10000000 | pgm uniform, n = 10000000 | pgm lognormal, n = 10000000 | pgm clustered, n = 10000000 | bitvector 50%, n = 100000000 | bitvector 10%, n = 100000000 | bitvector 1%, n = 100000000 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| ADS::EliasFano | 10.1 | 10.3 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 10.1 | 10.3 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 10.1 | 10.3 | 10.1 | 10.3 | 9.07 | 9.73 | 10.1 | 10.3 | 9.06 | 9.73 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 10.1 | 10.3 | 9.06 | 9.73 |  |  |  |  |  |  |
| ADS::EliasFano lazy | 10.1 (1) | 10.3 (1) |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 10.1 (1) | 10.3 (1) |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 10.1 (1) | 10.3 (1) |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |
| sdsl::sd_vector | 10.6 (1.1) | 10.6 (1) |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 9.61 (0.96) | 9.61 (0.93) |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 10.3 (1) | 10.3 (1) | 10.6 (1.1) | 10.6 (1) | 9.6 (1.1) | 10.6 (1.1) | 9.61 (0.96) | 9.61 (0.93) | 8.63 (0.95) | 9.61 (0.99) |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 10.3 (1) | 10.3 (1) | 9.32 (1) | 9.31 (0.96) |  |  |  |  |  |  |
| sux::EliasFano | 9.65 (0.96) | 9.69 (0.94) |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 9.63 (0.96) | 9.67 (0.94) |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 9.63 (0.96) | 9.65 (0.94) |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |
| succinct::elias_fano | 10.1 (1) | 10.2 (0.99) |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 10.1 (1) | 10.2 (0.99) |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 10.1 (1) | 10.2 (0.99) |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |
| ADS::PartitionedEliasFano | 9.55 (0.95) | 8.54 (0.83) |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 9.55 (0.95) | 8.54 (0.83) |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 9.55 (0.95) | 8.52 (0.83) | 9.55 (0.95) | 8.54 (0.83) | 8.58 (0.95) | 9.14 (0.94) | 9.55 (0.95) | 8.54 (0.83) | 8.58 (0.95) | 9.14 (0.94) |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 9.55 (0.95) | 8.52 (0.83) | 8.58 (0.95) | 9.14 (0.94) |  |  |  |  |  |  |
| ADS::BalancedParentheses |  |  | 1.14 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 1.13 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 1.15 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |
| sdsl::bp_support_sada |  |  | 1.63 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 1.3 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 1.27 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |
| succinct::bp_vector |  |  | 1.33 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 1.32 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 1.32 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |
| ADS::WaveletMatrix |  |  |  | 12.3 | 24.6 | 11.9 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 12.3 | 24.5 | 11.8 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 12.2 | 24.5 | 11.8 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |
| ADS::HuffmanWaveletTree |  |  |  | 12.9 | 169 | 5.69 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 12.3 | 41.8 | 5.59 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 12.3 | 26.2 | 5.57 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |
| ADS::HuffmanWaveletTree compact |  |  |  | 8.99 | 162 | 3.9 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 8.38 | 33.9 | 3.8 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 8.32 | 18.4 | 3.78 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |
| sdsl::wm_int |  |  |  | 13.5 | 25.5 | 11.2 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 12.1 | 23.9 | 10.6 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 11.9 | 23.8 | 10.4 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |
| sdsl::wt_int |  |  |  | 13.5 | 25.4 | 11.2 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 12.1 | 23.9 | 10.6 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 11.9 | 23.8 | 10.4 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |
| sdsl::wt_huff_int |  |  |  | 15.4 | 437 | 7.29 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 12.2 | 74.2 | 5.62 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 11.9 | 28.8 | 5.42 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |
| ADS::DirectAccessCodes |  |  |  |  |  |  | 9.42 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 9.42 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 9.44 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |
| ADS::DirectAccessCodes uncapped |  |  |  |  |  |  | 9.3 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 9.29 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 9.29 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |
| ADS::DirectAccessCodes b=8 |  |  |  |  |  |  | 10.1 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 10.1 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 10.1 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |
| sdsl::dac_vector<4> |  |  |  |  |  |  | 9.96 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 9.96 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 9.96 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |
| sdsl::dac_vector<8> |  |  |  |  |  |  | 9.96 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 9.95 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 9.95 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |
| ADS::RankSelect |  |  |  |  |  |  |  | 1.54 | 1.5 | 1.59 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 1.53 | 1.49 | 1.57 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 1.53 | 1.49 | 1.57 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 1.53 | 1.49 | 1.57 |
| ADS::RankSelect lazy |  |  |  |  |  |  |  | 1.54 | 1.5 | 1.59 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 1.53 | 1.49 | 1.57 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 1.53 | 1.49 | 1.57 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 1.53 | 1.49 | 1.57 |
| ADS::RRRBitVector |  |  |  |  |  |  |  |  |  |  | 1.06 | 0.532 | 0.167 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 1.06 | 0.539 | 0.168 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 1.06 | 0.543 | 0.171 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |
| sdsl::rrr_vector<63> |  |  |  |  |  |  |  |  |  |  | 1.06 | 0.538 | 0.173 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 1.06 | 0.54 | 0.169 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 1.06 | 0.544 | 0.172 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |
| ADS::CompactRankSelect |  |  |  |  |  |  |  | 1.04 | 1.04 | 1.04 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 1.04 | 1.04 | 1.04 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 1.04 | 1.04 | 1.04 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 1.04 | 1.04 | 1.04 |
| ADS::InterleavedRankSelect |  |  |  |  |  |  |  | 1.05 | 1.05 | 1.05 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 1.05 | 1.05 | 1.05 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 1.05 | 1.05 | 1.05 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 1.04 | 1.04 | 1.04 |
| sdsl::rank_support_v+mcl |  |  |  |  |  |  |  | 2.88 | 2.88 | 2.87 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 1.65 | 1.64 | 1.8 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 1.5 | 1.5 | 1.71 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 1.49 | 1.48 | 1.48 |
| sdsl::rank_support_v5 |  |  |  |  |  |  |  | 1.06 | 1.06 | 1.06 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 1.06 | 1.06 | 1.06 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 1.06 | 1.06 | 1.06 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 1.06 | 1.06 | 1.06 |
| sux::Rank9Sel+SimpleSelect |  |  |  |  |  |  |  | 1.82 | 1.8 | 1.78 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 1.78 | 1.76 | 1.74 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 1.7 | 1.75 | 1.73 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 1.7 | 1.75 | 1.73 |
| sux::Rank9Sel |  |  |  |  |  |  |  | 1.58 | 1.53 | 1.52 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 1.56 | 1.51 | 1.5 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 1.56 | 1.51 | 1.5 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 1.56 | 1.51 | 1.5 |
| pasta::FlatRankSelect |  |  |  |  |  |  |  | 1.05 | 1.05 | 1.05 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 1.04 | 1.04 | 1.04 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 1.04 | 1.04 | 1.04 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 1.04 | 1.04 | 1.04 |
| pasta::FlatRankSelect intrinsics |  |  |  |  |  |  |  | 1.05 | 1.05 | 1.05 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 1.04 | 1.04 | 1.04 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 1.04 | 1.04 | 1.04 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 1.04 | 1.04 | 1.04 |
| pasta::WideRankSelect |  |  |  |  |  |  |  | 1.11 | 1.11 | 1.11 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 1.1 | 1.1 | 1.1 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 1.1 | 1.1 | 1.09 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 1.1 | 1.1 | 1.09 |
| succinct::rs_bit_vector |  |  |  |  |  |  |  | 1.32 | 1.32 | 1.32 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 1.31 | 1.31 | 1.31 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 1.31 | 1.31 | 1.31 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 1.31 | 1.31 | 1.31 |
| ADS::huffmanCompress |  |  |  |  |  |  |  |  |  |  |  |  |  | 4.65 | 2.01 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 4.64 | 2.01 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 4.64 | 2.01 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |
| ADS::ransCompress |  |  |  |  |  |  |  |  |  |  |  |  |  | 4.66 | 2.04 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 4.62 | 2.01 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 4.62 | 2 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |
| ADS::tansCompress |  |  |  |  |  |  |  |  |  |  |  |  |  | 4.66 | 2.04 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 4.62 | 2.01 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 4.62 | 2.01 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |
| ADS::CanonicalHuffman |  |  |  |  |  |  |  |  |  |  |  |  |  | 4.64 | 2 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 4.64 | 2 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |
| ADS::arithmeticEncode |  |  |  |  |  |  |  |  |  |  |  |  |  | 4.62 | 2 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 4.62 | 2 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |
| ryg_rans |  |  |  |  |  |  |  |  |  |  |  |  |  | 4.66 | 2.04 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 4.62 | 2.01 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 4.62 | 2 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |
| huff0 |  |  |  |  |  |  |  |  |  |  |  |  |  | 4.64 | 2 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 4.64 | 2.01 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 4.64 | 2.01 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |
| FSE |  |  |  |  |  |  |  |  |  |  |  |  |  | 4.62 | 2 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 4.62 | 2 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 4.62 | 2 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |
| ADS::encodeVByte |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 9.08 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 9.08 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 9.08 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |
| ADS::streamVByteEncode |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 10.1 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 10.1 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 10.1 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |
| streamvbyte |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 10.1 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 10.1 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 10.1 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |
| ADS::binaryPack |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 8.99 | 10 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 9 | 9.99 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 9.01 | 9.99 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |
| ADS::patchedPack |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 8.34 | 9.58 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 8.34 | 9.58 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 8.34 | 9.58 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |
| FastPFor::simdbinarypacking |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 8.98 | 9.99 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 9 | 9.99 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 9.01 | 9.99 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |
| FastPFor::simdfastpfor128 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 8.29 | 9.51 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 8.29 | 9.52 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 8.29 | 9.52 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |
| ADS::encodeGamma |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 10.5 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 10.5 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 10.5 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |
| sdsl::elias_gamma |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 10.5 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 10.5 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 10.5 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |
| ADS::encodeDelta |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 10.8 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 10.8 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 10.8 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |
| sdsl::elias_delta |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 9.8 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 9.79 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 9.79 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |
| ADS::FMIndex |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 27.5 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 27.3 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 27.2 |  |  |  |  |  |  |  |  |  |  |  |  |  |
| ADS::HuffmanFMIndex |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 8.23 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 8.14 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 8.36 | 8.17 | 8.13 | 8.36 |  |  |  |  |  |  |  |  |  |  |
| ADS::HuffmanFMIndex compact |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 7.25 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 7.16 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 7.38 |  |  |  |  |  |  |  |  |  |  |  |  |  |
| sdsl::csa_wt<wt_huff> |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 9.85 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 8.36 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 8.42 | 9.79 | 8.36 | 8.42 |  |  |  |  |  |  |  |  |  |  |
| ADS::RIndex |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 1.24 | 0.808 | 0.781 |  |  |  |  |  |  |  |  |  |  |
| ADS::MoveRIndex |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 2.22 | 2.13 | 2.33 |  |  |  |  |  |  |  |  |  |  |
| ADS::LAVector |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 52.2 (5.2) | 7.66 (0.74) | 6 (0.66) | 44 (4.5) | 53.9 (5.4) | 8.06 (0.78) | 6 (0.66) | 45.9 (4.7) |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 55.8 (5.5) | 7.96 (0.77) | 6 (0.66) | 47.5 (4.9) |  |  |  |  |  |  |
| ADS::LAVector tuned |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 11.9 (1.2) | 7.61 (0.74) | 6 (0.66) | 11.5 (1.2) | 11.9 (1.2) | 7.88 (0.76) | 6 (0.66) | 11.6 (1.2) |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 11.9 (1.2) | 7.94 (0.77) | 6 (0.66) | 11.6 (1.2) |  |  |  |  |  |  |
| la_vector |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 49.2 (4.9) | 10 (0.97) | 7 (0.77) | 37.7 (3.9) | 41.7 (4.1) | 10.1 (0.98) | 7 (0.77) | 35.5 (3.6) |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 39.6 (3.9) | 9.85 (0.96) | 7 (0.77) | 33.4 (3.4) |  |  |  |  |  |  |
| la_vector_opt |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 11.9 (1.2) | 7.97 (0.77) | 7.01 (0.77) | 11.6 (1.2) | 11.9 (1.2) | 8.02 (0.78) | 7 (0.77) | 11.6 (1.2) |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 12 (1.2) | 7.75 (0.75) | 7 (0.77) | 11.6 (1.2) |  |  |  |  |  |  |
| ADS::PGMIndex |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 0.0208 | 0.0816 | 0.81 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 0.0162 | 0.029 | 0.811 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 0.0155 | 0.0166 | 0.807 |  |  |  |
| ADS::CompressedPGMIndex |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 0.0262 | 0.0625 | 0.374 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 0.01 | 0.0183 | 0.351 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 0.0079 | 0.0099 | 0.348 |  |  |  |
| pgm::PGMIndex |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 0.016 | 0.0525 | 0.47 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 0.0098 | 0.0172 | 0.464 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 0.0089 | 0.0096 | 0.461 |  |  |  |
| pgm::CompressedPGMIndex |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 0.0253 | 0.0729 | 0.359 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 0.01 | 0.0185 | 0.317 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 0.0076 | 0.0095 | 0.323 |  |  |  |
| raw |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 42.8 | 10 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 42.8 | 10 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |
| ADS::SuccinctPatriciaTrie |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 21.1 | 9.37 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 20.1 | 8.62 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |
| ADS::RearCodedDictionary |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 14.5 | 6.65 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 13.2 | 5.68 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |
| ADS::FrontCodedDictionary |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 36.5 | 23.8 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 35.4 | 23.1 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |
| ADS::PatriciaTrie |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 170 | 139 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 175 | 144 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |
| std::lower_bound |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 74.8 | 47.1 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 74.8 | 47.1 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |
| tsl::htrie_map |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 50.8 | 18 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 50.8 | 18 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |
| marisa::Trie |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 16.3 | 8.64 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 14.2 | 7.18 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |
| tx_tool::tx |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 28 | 10.7 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 26.2 | 9.74 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |
| path_decomposed_trie |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 20.3 | 8.63 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 19.2 | 8.09 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |

**parentheses** (noise A/A at most 4%)

| | build, n = 100000 | findClose, n = 100000 | findOpen, n = 100000 | enclose, n = 100000 | build, n = 1000000 | findClose, n = 1000000 | findOpen, n = 1000000 | enclose, n = 1000000 | build, n = 10000000 | findClose, n = 10000000 | findOpen, n = 10000000 | enclose, n = 10000000 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| ADS::BalancedParentheses | 0.397 | 15.2 | 14.9 | 16.2 | 0.386 | 16.3 | 16 | 16.9 | 0.383 | 19.3 | 18.8 | 20.2 |
| sdsl::bp_support_sada | 2.59 (6.5) | 25.7 (1.7) | 27.5 (1.8) | 29.8 (1.8) | 2.55 (6.6) | 26.6 (1.6) | 29 (1.8) | 30.7 (1.8) | 2.57 (6.7) | 31.3 (1.6) | 33.8 (1.8) | 36.5 (1.8) |
| succinct::bp_vector | 5.9 (15) | 15.5 (1) | 17.1 (1.2) |  | 5.99 (16) | 17.4 (1.1) | 18.1 (1.1) |  | 5.98 (16) | 25.6 (1.3) | 26.1 (1.4) |  |

**wavelet** (noise A/A at most 2%)

| | build 8 bits, n = 100000 | access 8 bits, n = 100000 | rank 8 bits, n = 100000 | select 8 bits, n = 100000 | build 16 bits, n = 100000 | access 16 bits, n = 100000 | rank 16 bits, n = 100000 | select 16 bits, n = 100000 | build 8 bits skewed, n = 100000 | access 8 bits skewed, n = 100000 | rank 8 bits skewed, n = 100000 | select 8 bits skewed, n = 100000 | build 8 bits, n = 1000000 | access 8 bits, n = 1000000 | rank 8 bits, n = 1000000 | select 8 bits, n = 1000000 | build 16 bits, n = 1000000 | access 16 bits, n = 1000000 | rank 16 bits, n = 1000000 | select 16 bits, n = 1000000 | build 8 bits skewed, n = 1000000 | access 8 bits skewed, n = 1000000 | rank 8 bits skewed, n = 1000000 | select 8 bits skewed, n = 1000000 | build 8 bits, n = 10000000 | access 8 bits, n = 10000000 | rank 8 bits, n = 10000000 | select 8 bits, n = 10000000 | build 16 bits, n = 10000000 | access 16 bits, n = 10000000 | rank 16 bits, n = 10000000 | select 16 bits, n = 10000000 | build 8 bits skewed, n = 10000000 | access 8 bits skewed, n = 10000000 | rank 8 bits skewed, n = 10000000 | select 8 bits skewed, n = 10000000 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| ADS::WaveletMatrix | 9.37 | 65.8 | 49.3 | 194 | 19 | 146 | 105 | 402 | 9.1 | 47.8 | 38 | 157 | 9.29 | 95.5 | 66.4 | 266 | 19.2 | 268 | 185 | 709 | 9.14 | 73.7 | 62.5 | 229 | 9.63 | 143 | 112 | 453 | 21 | 471 | 383 | 1.42e+03 | 9.38 | 118 | 109 | 403 |
| ADS::HuffmanWaveletTree | 41 (4.4) | 66.1 (1) | 42.8 (0.87) | 194 (1) | 181 (9.5) | 181 (1.2) | 118 (1.1) | 456 (1.1) | 18.9 (2.1) | 25.6 (0.54) | 18.9 (0.5) | 75.1 (0.48) | 41.1 (4.4) | 95.6 (1) | 62.7 (0.94) | 261 (0.98) | 112 (5.8) | 316 (1.2) | 219 (1.2) | 746 (1.1) | 18.9 (2.1) | 30.5 (0.41) | 20.3 (0.32) | 90.4 (0.4) | 41.4 (4.3) | 139 (0.97) | 103 (0.92) | 414 (0.91) | 109 (5.2) | 551 (1.2) | 435 (1.1) | 1.33e+03 (0.94) | 19 (2) | 46.9 (0.4) | 34.4 (0.32) | 137 (0.34) |
| ADS::HuffmanWaveletTree compact | 40 (4.3) | 121 (1.8) | 116 (2.3) | 280 (1.4) | 182 (9.6) | 259 (1.8) | 250 (2.4) | 610 (1.5) | 18.6 (2) | 49.4 (1) | 48.9 (1.3) | 124 (0.79) | 39.7 (4.3) | 145 (1.5) | 143 (2.1) | 351 (1.3) | 111 (5.8) | 386 (1.4) | 375 (2) | 867 (1.2) | 18.5 (2) | 54.3 (0.74) | 52.9 (0.85) | 144 (0.63) | 40 (4.2) | 202 (1.4) | 199 (1.8) | 519 (1.1) | 106 (5.1) | 602 (1.3) | 569 (1.5) | 1.45e+03 (1) | 18.8 (2) | 72.2 (0.61) | 68 (0.62) | 196 (0.49) |
| sdsl::wm_int | 110 (12) | 83.1 (1.3) | 55.1 (1.1) | 282 (1.5) | 191 (10) | 178 (1.2) | 114 (1.1) | 569 (1.4) | 70.4 (7.7) | 48.1 (1) | 33.9 (0.89) | 202 (1.3) | 98 (11) | 117 (1.2) | 75 (1.1) | 403 (1.5) | 180 (9.4) | 314 (1.2) | 208 (1.1) | 957 (1.3) | 60.9 (6.7) | 78.1 (1.1) | 58 (0.93) | 313 (1.4) | 97.4 (10) | 171 (1.2) | 124 (1.1) | 690 (1.5) | 178 (8.5) | 551 (1.2) | 430 (1.1) | 1.99e+03 (1.4) | 61.6 (6.6) | 119 (1) | 97.6 (0.9) | 539 (1.3) |
| sdsl::wt_int | 102 (11) | 94.4 (1.4) | 60.9 (1.2) | 283 (1.5) | 184 (9.7) | 190 (1.3) | 124 (1.2) | 539 (1.3) | 64.8 (7.1) | 54.3 (1.1) | 36.5 (0.96) | 204 (1.3) | 89.6 (9.6) | 129 (1.4) | 81.6 (1.2) | 394 (1.5) | 168 (8.8) | 309 (1.2) | 216 (1.2) | 906 (1.3) | 54.9 (6) | 87.6 (1.2) | 63.4 (1) | 311 (1.4) | 89.5 (9.3) | 202 (1.4) | 146 (1.3) | 674 (1.5) | 164 (7.8) | 678 (1.4) | 520 (1.4) | 2.2e+03 (1.6) | 54.8 (5.8) | 140 (1.2) | 114 (1) | 523 (1.3) |
| sdsl::wt_huff_int | 55.8 (6) | 83.3 (1.3) | 45.5 (0.92) | 202 (1) | 253 (13) | 222 (1.5) | 129 (1.2) | 483 (1.2) | 34.2 (3.8) | 31.9 (0.67) | 20 (0.53) | 82.7 (0.53) | 45.2 (4.9) | 115 (1.2) | 68.8 (1) | 295 (1.1) | 153 (8) | 359 (1.3) | 238 (1.3) | 837 (1.2) | 24.3 (2.7) | 38.5 (0.52) | 22.8 (0.36) | 105 (0.46) | 45.7 (4.7) | 174 (1.2) | 115 (1) | 519 (1.1) | 144 (6.9) | 686 (1.5) | 492 (1.3) | 1.74e+03 (1.2) | 24.3 (2.6) | 60.4 (0.51) | 40.6 (0.37) | 184 (0.46) |

**dac** (noise A/A at most 3%)

| | build, n = 100000 | access, n = 100000 | build, n = 1000000 | access, n = 1000000 | build, n = 10000000 | access, n = 10000000 |
|---|---|---|---|---|---|---|
| ADS::DirectAccessCodes | 5.28 | 5.73 | 5.45 | 7.4 | 5.48 | 11.5 |
| ADS::DirectAccessCodes uncapped | 6.26 (1.2) | 7.52 (1.3) | 6.34 (1.2) | 9.56 (1.3) | 6.35 (1.2) | 14.8 (1.3) |
| ADS::DirectAccessCodes b=8 | 2.63 (0.5) | 2.39 (0.42) | 2.75 (0.5) | 3.22 (0.44) | 2.87 (0.52) | 5.33 (0.46) |
| sdsl::dac_vector<4> | 10.2 (1.9) | 15.8 (2.8) | 10.4 (1.9) | 17.4 (2.3) | 10.4 (1.9) | 23.7 (2.1) |
| sdsl::dac_vector<8> | 2.67 (0.51) | 3.2 (0.56) | 2.89 (0.53) | 3.8 (0.51) | 2.89 (0.53) | 5.44 (0.47) |

**bitvector** (noise A/A at most 6%)

| | build 50%, n = 100000 | build+select 50%, n = 100000 | rank1 50%, n = 100000 | select1 50%, n = 100000 | select0 50%, n = 100000 | build 10%, n = 100000 | build+select 10%, n = 100000 | rank1 10%, n = 100000 | select1 10%, n = 100000 | select0 10%, n = 100000 | build 1%, n = 100000 | build+select 1%, n = 100000 | rank1 1%, n = 100000 | select1 1%, n = 100000 | select0 1%, n = 100000 | build 50%, n = 1000000 | build+select 50%, n = 1000000 | rank1 50%, n = 1000000 | select1 50%, n = 1000000 | select0 50%, n = 1000000 | build 10%, n = 1000000 | build+select 10%, n = 1000000 | rank1 10%, n = 1000000 | select1 10%, n = 1000000 | select0 10%, n = 1000000 | build 1%, n = 1000000 | build+select 1%, n = 1000000 | rank1 1%, n = 1000000 | select1 1%, n = 1000000 | select0 1%, n = 1000000 | build 50%, n = 10000000 | build+select 50%, n = 10000000 | rank1 50%, n = 10000000 | select1 50%, n = 10000000 | select0 50%, n = 10000000 | build 10%, n = 10000000 | build+select 10%, n = 10000000 | rank1 10%, n = 10000000 | select1 10%, n = 10000000 | select0 10%, n = 10000000 | build 1%, n = 10000000 | build+select 1%, n = 10000000 | rank1 1%, n = 10000000 | select1 1%, n = 10000000 | select0 1%, n = 10000000 | build 50%, n = 100000000 | build+select 50%, n = 100000000 | rank1 50%, n = 100000000 | select1 50%, n = 100000000 | select0 50%, n = 100000000 | build 10%, n = 100000000 | build+select 10%, n = 100000000 | rank1 10%, n = 100000000 | select1 10%, n = 100000000 | select0 10%, n = 100000000 | build 1%, n = 100000000 | build+select 1%, n = 100000000 | rank1 1%, n = 100000000 | select1 1%, n = 100000000 | select0 1%, n = 100000000 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| ADS::RankSelect | 3.62 | 3.56 | 1.37 | 8.42 | 9.06 | 3.19 | 3.17 | 1.37 | 10.2 | 9.71 | 3.48 | 3.43 | 1.37 | 1.06 | 9.05 | 3.47 | 3.46 | 1.42 | 9.51 | 10.1 | 3.09 | 3.09 | 1.42 | 11.3 | 10.8 | 3.76 | 3.46 | 1.42 | 1.08 | 10.2 | 4.4 | 4.39 | 2.35 | 11.8 | 12.4 | 4.86 | 4.83 | 2.35 | 13.6 | 13.1 | 8.41 | 8.39 | 2.36 | 1.19 | 12.4 | 4.55 | 4.54 | 4.14 | 16.3 | 17.2 | 5.04 | 5.04 | 4.16 | 18.4 | 17.4 | 8.45 | 8.44 | 4.05 | 2.22 | 16.5 |
| ADS::RankSelect lazy | 0.627 (0.17) | 4.05 (1.1) | 1.37 (1) | 9.86 (1.2) | 9.88 (1.1) | 0.698 (0.22) | 3.68 (1.2) | 1.37 (1) | 11.8 (1.2) | 10.5 (1.1) | 0.711 (0.2) | 4.03 (1.2) | 1.37 (1) | 2.39 (2.3) | 9.87 (1.1) | 0.603 (0.17) | 3.48 (1) | 1.42 (1) | 11.2 (1.2) | 11.1 (1.1) | 0.604 (0.2) | 3.1 (1) | 1.42 (1) | 12.9 (1.1) | 11.8 (1.1) | 0.604 (0.16) | 3.67 (1.1) | 1.42 (1) | 2.4 (2.2) | 11.1 (1.1) | 0.61 (0.14) | 4.43 (1) | 2.34 (1) | 13.9 (1.2) | 13.9 (1.1) | 0.61 (0.13) | 4.9 (1) | 2.33 (0.99) | 15.8 (1.2) | 14.8 (1.1) | 0.612 (0.073) | 8.45 (1) | 2.32 (0.98) | 2.52 (2.1) | 14 (1.1) | 0.621 (0.14) | 4.59 (1) | 4.18 (1) | 19.5 (1.2) | 19.5 (1.1) | 0.622 (0.12) | 5.09 (1) | 4.26 (1) | 21.6 (1.2) | 19.4 (1.1) | 0.621 (0.074) | 8.47 (1) | 4.2 (1) | 3.71 (1.7) | 19.5 (1.2) |
| ADS::CompactRankSelect | 0.48 (0.13) | 0.48 (0.13) | 5.66 (4.1) | 18.7 (2.2) | 22.1 (2.4) | 0.474 (0.15) | 0.493 (0.16) | 5.72 (4.2) | 28.5 (2.8) | 20.8 (2.1) | 0.487 (0.14) | 0.499 (0.15) | 5.65 (4.1) | 35.9 (34) | 16.1 (1.8) | 0.481 (0.14) | 0.481 (0.14) | 5.61 (4) | 18.3 (1.9) | 23 (2.3) | 0.481 (0.16) | 0.483 (0.16) | 5.6 (3.9) | 29 (2.6) | 21.9 (2) | 0.483 (0.13) | 0.486 (0.14) | 5.61 (4) | 45.2 (42) | 21.1 (2.1) | 0.358 (0.081) | 0.358 (0.081) | 5.79 (2.5) | 24.9 (2.1) | 28.9 (2.3) | 0.364 (0.075) | 0.363 (0.075) | 5.81 (2.5) | 35.3 (2.6) | 28.1 (2.1) | 0.365 (0.043) | 0.364 (0.043) | 5.8 (2.5) | 52.3 (44) | 27.6 (2.2) | 0.367 (0.081) | 0.366 (0.081) | 6.79 (1.6) | 35.6 (2.2) | 39.1 (2.3) | 0.369 (0.073) | 0.366 (0.073) | 6.81 (1.6) | 43.7 (2.4) | 38.6 (2.2) | 0.371 (0.044) | 0.37 (0.044) | 6.81 (1.7) | 62.7 (28) | 38.3 (2.3) |
| ADS::InterleavedRankSelect | 0.845 (0.23) | 0.832 (0.23) | 3.27 (2.4) | 17.6 (2.1) | 18.5 (2) | 0.832 (0.26) | 0.82 (0.26) | 3.26 (2.4) | 19.1 (1.9) | 18.5 (1.9) | 0.826 (0.24) | 0.813 (0.24) | 3.26 (2.4) | 25.1 (24) | 18.5 (2) | 0.694 (0.2) | 0.671 (0.19) | 3.27 (2.3) | 19 (2) | 19.9 (2) | 0.676 (0.22) | 0.666 (0.22) | 3.28 (2.3) | 22.3 (2) | 19.6 (1.8) | 0.673 (0.18) | 0.662 (0.19) | 3.27 (2.3) | 31.4 (29) | 19.6 (1.9) | 0.653 (0.15) | 0.649 (0.15) | 3.45 (1.5) | 22.6 (1.9) | 23.9 (1.9) | 0.652 (0.13) | 0.65 (0.13) | 3.44 (1.5) | 27.6 (2) | 23.9 (1.8) | 0.65 (0.077) | 0.649 (0.077) | 3.44 (1.5) | 40.6 (34) | 23.9 (1.9) | 0.692 (0.15) | 0.69 (0.15) | 4.36 (1.1) | 28.1 (1.7) | 30.4 (1.8) | 0.682 (0.14) | 0.677 (0.13) | 4.35 (1) | 33 (1.8) | 30.9 (1.8) | 0.658 (0.078) | 0.658 (0.078) | 4.37 (1.1) | 52.1 (23) | 31.1 (1.9) |
| sdsl::rank_support_v+mcl | 13.8 (3.8) | 13.8 (3.9) | 1.54 (1.1) | 14.6 (1.7) | 14.8 (1.6) | 18.3 (5.7) | 17.8 (5.6) | 1.54 (1.1) | 16.6 (1.6) | 14.3 (1.5) | 50.4 (14) | 49.9 (15) | 1.54 (1.1) | 4.94 (4.7) | 14.5 (1.6) | 10.9 (3.2) | 9.66 (2.8) | 1.67 (1.2) | 16.2 (1.7) | 16.4 (1.6) | 11.7 (3.8) | 10.8 (3.5) | 1.66 (1.2) | 20.6 (1.8) | 16.2 (1.5) | 51.8 (14) | 51.7 (15) | 1.66 (1.2) | 5.08 (4.7) | 16.3 (1.6) | 16.8 (3.8) | 16.8 (3.8) | 2.66 (1.1) | 20.8 (1.8) | 21.3 (1.7) | 11.8 (2.4) | 11.9 (2.5) | 2.64 (1.1) | 26.6 (2) | 21.6 (1.6) | 51.5 (6.1) | 51.5 (6.1) | 2.66 (1.1) | 5.67 (4.8) | 21.5 (1.7) | 16.6 (3.6) | 16.6 (3.7) | 4.84 (1.2) | 33.1 (2) | 31.9 (1.9) | 11.8 (2.4) | 11.8 (2.3) | 4.67 (1.1) | 39.1 (2.1) | 32.3 (1.9) | 9.32 (1.1) | 9.34 (1.1) | 4.9 (1.2) | 59.7 (27) | 32.3 (2) |
| sdsl::rank_support_v5 | 1.65 (0.46) | 1.57 (0.44) | 9.91 (7.2) |  |  | 1.59 (0.5) | 1.57 (0.5) | 9.91 (7.2) |  |  | 1.58 (0.45) | 1.58 (0.46) | 9.91 (7.2) |  |  | 1.6 (0.46) | 1.6 (0.46) | 9.83 (6.9) |  |  | 1.6 (0.52) | 1.6 (0.52) | 9.83 (6.9) |  |  | 1.6 (0.43) | 1.6 (0.46) | 9.83 (6.9) |  |  | 1.56 (0.35) | 1.56 (0.36) | 10.2 (4.4) |  |  | 1.56 (0.32) | 1.56 (0.32) | 10.2 (4.4) |  |  | 1.56 (0.19) | 1.56 (0.19) | 10.2 (4.3) |  |  | 1.61 (0.35) | 1.6 (0.35) | 12.3 (3) |  |  | 1.6 (0.32) | 1.6 (0.32) | 12.3 (3) |  |  | 1.61 (0.19) | 1.6 (0.19) | 11.9 (2.9) |  |  |
| sux::Rank9Sel+SimpleSelect | 1.84e+03 (5.1e+02) | 1.85e+03 (5.2e+02) | 1.52 (1.1) | 7.7 (0.91) | 10.3 (1.1) | 725 (2.3e+02) | 727 (2.3e+02) | 1.52 (1.1) | 9.1 (0.89) | 8.28 (0.85) | 388 (1.1e+02) | 388 (1.1e+02) | 1.52 (1.1) | 8.8 (8.3) | 7.74 (0.86) | 1.84e+03 (5.3e+02) | 1.84e+03 (5.3e+02) | 1.65 (1.2) | 8.59 (0.9) | 11.4 (1.1) | 697 (2.3e+02) | 695 (2.3e+02) | 1.65 (1.2) | 9.97 (0.88) | 9.21 (0.85) | 387 (1e+02) | 387 (1.1e+02) | 1.65 (1.2) | 9.84 (9.1) | 8.64 (0.85) | 1.84e+03 (4.2e+02) | 1.84e+03 (4.2e+02) | 2.71 (1.2) | 14.4 (1.2) | 14.3 (1.2) | 670 (1.4e+02) | 672 (1.4e+02) | 2.7 (1.1) | 12.2 (0.9) | 11.6 (0.88) | 389 (46) | 401 (48) | 2.69 (1.1) | 11.8 (10) | 10.9 (0.88) | 1.83e+03 (4e+02) | 1.85e+03 (4.1e+02) | 4.48 (1.1) | 19 (1.2) | 19.2 (1.1) | 668 (1.3e+02) | 683 (1.4e+02) | 4.46 (1.1) | 16.5 (0.9) | 16.1 (0.92) | 386 (46) | 386 (46) | 4.49 (1.1) | 15.2 (6.9) | 14.9 (0.9) |
| sux::Rank9Sel | 411 (1.1e+02) | 410 (1.2e+02) | 1.52 (1.1) | 8.49 (1) |  | 134 (42) | 132 (42) | 1.52 (1.1) | 12.4 (1.2) |  | 65.7 (19) | 65.7 (19) | 1.52 (1.1) | 2.36 (2.2) |  | 427 (1.2e+02) | 418 (1.2e+02) | 1.65 (1.2) | 9.88 (1) |  | 145 (47) | 145 (47) | 1.65 (1.2) | 13.9 (1.2) |  | 69.4 (18) | 69.3 (20) | 1.65 (1.2) | 2.23 (2.1) |  | 420 (95) | 418 (95) | 2.72 (1.2) | 16.1 (1.4) |  | 143 (29) | 144 (30) | 2.72 (1.2) | 20.3 (1.5) |  | 69.4 (8.2) | 69.4 (8.3) | 2.72 (1.2) | 2.35 (2) |  | 418 (92) | 419 (92) | 4.67 (1.1) | 28.4 (1.7) |  | 143 (28) | 143 (28) | 4.63 (1.1) | 36.3 (2) |  | 69.6 (8.2) | 69.3 (8.2) | 4.61 (1.1) | 3.33 (1.5) |  |
| pasta::FlatRankSelect | 0.512 (0.14) | 0.512 (0.14) | 9.97 (7.3) | 29.3 (3.5) | 38.8 (4.3) | 0.512 (0.16) | 0.525 (0.17) | 9.98 (7.3) | 34.4 (3.4) | 33.9 (3.5) | 0.487 (0.14) | 0.493 (0.14) | 9.99 (7.3) | 35.4 (33) | 30.2 (3.3) | 0.465 (0.13) | 0.465 (0.13) | 9.98 (7) | 30.3 (3.2) | 39.6 (3.9) | 0.466 (0.15) | 0.466 (0.15) | 9.99 (7) | 36.7 (3.2) | 34.5 (3.2) | 0.465 (0.12) | 0.465 (0.13) | 9.99 (7) | 76.1 (70) | 34.2 (3.4) | 0.483 (0.11) | 0.482 (0.11) | 10.2 (4.3) | 35.7 (3) | 45.5 (3.7) | 0.513 (0.11) | 0.494 (0.1) | 10.1 (4.3) | 42.1 (3.1) | 40.7 (3.1) | 0.512 (0.061) | 0.493 (0.059) | 10.1 (4.3) | 90 (76) | 40.5 (3.3) | 0.518 (0.11) | 0.515 (0.11) | 11.4 (2.8) | 45.9 (2.8) | 64.2 (3.7) | 0.518 (0.1) | 0.515 (0.1) | 11.5 (2.8) | 52.5 (2.9) | 58.3 (3.4) | 0.517 (0.061) | 0.517 (0.061) | 11.4 (2.8) | 108 (49) | 57.3 (3.5) |
| pasta::FlatRankSelect intrinsics | 0.499 (0.14) | 0.506 (0.14) | 9.66 (7.1) | 27.1 (3.2) | 33.4 (3.7) | 0.531 (0.17) | 0.499 (0.16) | 9.66 (7.1) | 31.7 (3.1) | 28.7 (3) | 0.487 (0.14) | 0.487 (0.14) | 9.66 (7.1) | 33 (31) | 25 (2.8) | 0.465 (0.13) | 0.466 (0.13) | 9.68 (6.8) | 27.9 (2.9) | 35.1 (3.5) | 0.469 (0.15) | 0.467 (0.15) | 9.71 (6.8) | 33.7 (3) | 30.1 (2.8) | 0.469 (0.12) | 0.467 (0.13) | 9.69 (6.8) | 72.5 (67) | 29.7 (2.9) | 0.497 (0.11) | 0.486 (0.11) | 9.89 (4.2) | 33.9 (2.9) | 42.8 (3.5) | 0.503 (0.1) | 0.493 (0.1) | 9.88 (4.2) | 40.2 (3) | 38.3 (2.9) | 0.506 (0.06) | 0.494 (0.059) | 9.88 (4.2) | 88.1 (74) | 38.1 (3.1) | 0.519 (0.11) | 0.519 (0.11) | 12.1 (2.9) | 43.3 (2.7) | 61.8 (3.6) | 0.518 (0.1) | 0.518 (0.1) | 11.2 (2.7) | 49.9 (2.7) | 58.5 (3.4) | 0.519 (0.061) | 0.518 (0.061) | 12.1 (3) | 106 (48) | 58.6 (3.5) |
| pasta::WideRankSelect | 0.659 (0.18) | 0.666 (0.19) | 8.84 (6.5) | 36.9 (4.4) | 150 (17) | 0.634 (0.2) | 0.627 (0.2) | 8.84 (6.5) | 34.7 (3.4) | 55.3 (5.7) | 0.627 (0.18) | 0.621 (0.18) | 8.84 (6.5) | 35.4 (33) | 54.7 (6) | 0.594 (0.17) | 0.591 (0.17) | 8.88 (6.3) | 50.4 (5.3) | 80.5 (7.9) | 0.592 (0.19) | 0.589 (0.19) | 8.88 (6.3) | 47.2 (4.2) | 71.2 (6.6) | 0.588 (0.16) | 0.586 (0.17) | 8.88 (6.3) | 46.8 (43) | 71 (7) | 0.66 (0.15) | 0.635 (0.14) | 9.02 (3.8) | 82.7 (7) | 117 (9.4) | 0.64 (0.13) | 0.626 (0.13) | 9.02 (3.8) | 79.4 (5.8) | 115 (8.7) | 0.609 (0.072) | 0.611 (0.073) | 9.03 (3.8) | 78.5 (66) | 114 (9.2) | 0.656 (0.14) | 0.657 (0.14) | 9.83 (2.4) | 345 (21) | 543 (32) | 0.657 (0.13) | 0.657 (0.13) | 9.82 (2.4) | 340 (18) | 532 (31) | 0.651 (0.077) | 0.648 (0.077) | 9.81 (2.4) | 340 (1.5e+02) | 529 (32) |
| succinct::rs_bit_vector | 2.1 (0.58) | 2.11 (0.59) | 1.62 (1.2) | 15.7 (1.9) | 16.5 (1.8) | 2.27 (0.71) | 2.09 (0.66) | 1.62 (1.2) | 21.9 (2.1) | 13.8 (1.4) | 2.08 (0.6) | 2.09 (0.61) | 1.62 (1.2) | 29.1 (27) | 13.9 (1.5) | 1.81 (0.52) | 1.99 (0.58) | 1.74 (1.2) | 17.8 (1.9) | 18.3 (1.8) | 1.81 (0.59) | 1.81 (0.59) | 1.74 (1.2) | 23.7 (2.1) | 15.9 (1.5) | 2 (0.53) | 1.82 (0.53) | 1.74 (1.2) | 30.7 (28) | 16 (1.6) | 1.85 (0.42) | 1.84 (0.42) | 2.78 (1.2) | 26 (2.2) | 27.4 (2.2) | 1.9 (0.39) | 1.88 (0.39) | 2.79 (1.2) | 33 (2.4) | 25 (1.9) | 1.85 (0.22) | 1.84 (0.22) | 2.78 (1.2) | 44.7 (38) | 25.1 (2) | 1.91 (0.42) | 1.91 (0.42) | 4.67 (1.1) | 40.2 (2.5) | 42.6 (2.5) | 1.93 (0.38) | 1.93 (0.38) | 4.7 (1.1) | 48.5 (2.6) | 40.3 (2.3) | 1.89 (0.22) | 1.88 (0.22) | 4.72 (1.2) | 77.5 (35) | 40.7 (2.5) |

**rrr** (no A/A run: the noise is that of the other tables)

| | build 50%, n = 100000 | rank1 50%, n = 100000 | select1 50%, n = 100000 | select0 50%, n = 100000 | build 10%, n = 100000 | rank1 10%, n = 100000 | select1 10%, n = 100000 | select0 10%, n = 100000 | build 1%, n = 100000 | rank1 1%, n = 100000 | select1 1%, n = 100000 | select0 1%, n = 100000 | build 50%, n = 1000000 | rank1 50%, n = 1000000 | select1 50%, n = 1000000 | select0 50%, n = 1000000 | build 10%, n = 1000000 | rank1 10%, n = 1000000 | select1 10%, n = 1000000 | select0 10%, n = 1000000 | build 1%, n = 1000000 | rank1 1%, n = 1000000 | select1 1%, n = 1000000 | select0 1%, n = 1000000 | build 50%, n = 10000000 | rank1 50%, n = 10000000 | select1 50%, n = 10000000 | select0 50%, n = 10000000 | build 10%, n = 10000000 | rank1 10%, n = 10000000 | select1 10%, n = 10000000 | select0 10%, n = 10000000 | build 1%, n = 10000000 | rank1 1%, n = 10000000 | select1 1%, n = 10000000 | select0 1%, n = 10000000 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| ADS::RRRBitVector | 25.3 | 127 | 161 | 205 | 11.1 | 124 | 100 | 128 | 6.31 | 61.2 | 82.8 | 92.5 | 33.5 | 130 | 214 | 292 | 16.6 | 126 | 136 | 182 | 6.21 | 60.7 | 110 | 121 | 33.9 | 141 | 250 | 332 | 18.7 | 133 | 165 | 215 | 10.9 | 62 | 136 | 147 |
| sdsl::rrr_vector<63> | 193 (7.6) | 159 (1.2) | 218 (1.4) | 209 (1) | 59.1 (5.4) | 109 (0.88) | 168 (1.7) | 134 (1) | 18.9 (3) | 51 (0.83) | 87 (1.1) | 114 (1.2) | 204 (6.1) | 194 (1.5) | 270 (1.3) | 277 (0.95) | 78.8 (4.8) | 137 (1.1) | 227 (1.7) | 169 (0.93) | 26 (4.2) | 51.6 (0.85) | 127 (1.2) | 137 (1.1) | 204 (6) | 205 (1.5) | 312 (1.2) | 320 (0.96) | 79.3 (4.2) | 141 (1.1) | 257 (1.6) | 197 (0.91) | 27.4 (2.5) | 56.4 (0.91) | 159 (1.2) | 162 (1.1) |

**entropy** (noise A/A at most 1%)

| | encode text, n = 100000 | decode text, n = 100000 | encode skewed, n = 100000 | decode skewed, n = 100000 | encode text, n = 1000000 | decode text, n = 1000000 | encode skewed, n = 1000000 | decode skewed, n = 1000000 | encode text, n = 10000000 | decode text, n = 10000000 | encode skewed, n = 10000000 | decode skewed, n = 10000000 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| ADS::huffmanCompress | 0.988 | 0.538 | 0.994 | 0.404 | 0.955 | 0.476 | 0.971 | 0.349 | 0.95 | 0.466 | 0.969 | 0.337 |
| ADS::ransCompress | 1.96 (2) | 1.36 (2.5) | 1.92 (1.9) | 1.58 (3.9) | 1.96 (2.1) | 2.08 (4.4) | 1.91 (2) | 2.07 (5.9) | 1.96 (2.1) | 2.08 (4.5) | 1.91 (2) | 2.07 (6.1) |
| ADS::tansCompress | 1.51 (1.5) | 1.12 (2.1) | 1.54 (1.5) | 1.13 (2.8) | 1.49 (1.6) | 1.1 (2.3) | 1.51 (1.6) | 1.1 (3.1) | 1.49 (1.6) | 1.1 (2.4) | 1.51 (1.6) | 1.1 (3.3) |
| ADS::CanonicalHuffman | 24.1 (24) | 5.81 (11) | 12.8 (13) | 8.7 (22) | 24.7 (26) | 6.46 (14) | 14.2 (15) | 8.89 (25) |  |  |  |  |
| ADS::arithmeticEncode | 48.4 (49) | 40.6 (75) | 24.4 (25) | 21.6 (54) | 49.3 (52) | 40.9 (86) | 25.1 (26) | 21.7 (62) |  |  |  |  |
| ryg_rans | 2.45 (2.5) | 3.06 (5.7) | 3.47 (3.5) | 3.29 (8.1) | 2.93 (3.1) | 3.42 (7.2) | 3.93 (4) | 3.63 (10) | 2.93 (3.1) | 3.42 (7.3) | 3.95 (4.1) | 3.63 (11) |
| huff0 | 0.858 (0.87) | 0.475 (0.88) | 0.941 (0.95) | 0.45 (1.1) | 0.863 (0.9) | 0.47 (0.99) | 0.935 (0.96) | 0.458 (1.3) | 0.866 (0.91) | 0.469 (1) | 0.935 (0.96) | 0.46 (1.4) |
| FSE | 1.74 (1.8) | 1.34 (2.5) | 1.83 (1.8) | 1.73 (4.3) | 1.75 (1.8) | 1.35 (2.8) | 1.84 (1.9) | 1.55 (4.4) | 1.75 (1.8) | 1.35 (2.9) | 1.84 (1.9) | 1.48 (4.4) |

**integers** (noise A/A at most 1%)

| | encode vbyte, n = 100000 | decode vbyte, n = 100000 | encode packed, n = 100000 | decode packed, n = 100000 | encode sorted, n = 100000 | decode sorted, n = 100000 | encode gamma, n = 100000 | decode gamma, n = 100000 | encode delta, n = 100000 | decode delta, n = 100000 | encode vbyte, n = 1000000 | decode vbyte, n = 1000000 | encode packed, n = 1000000 | decode packed, n = 1000000 | encode sorted, n = 1000000 | decode sorted, n = 1000000 | encode gamma, n = 1000000 | decode gamma, n = 1000000 | encode delta, n = 1000000 | decode delta, n = 1000000 | encode vbyte, n = 10000000 | decode vbyte, n = 10000000 | encode packed, n = 10000000 | decode packed, n = 10000000 | encode sorted, n = 10000000 | decode sorted, n = 10000000 | encode gamma, n = 10000000 | decode gamma, n = 10000000 | encode delta, n = 10000000 | decode delta, n = 10000000 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| ADS::encodeVByte | 3.1 | 1.34 |  |  |  |  |  |  |  |  | 3.21 | 1.51 |  |  |  |  |  |  |  |  | 3.21 | 3.43 |  |  |  |  |  |  |  |  |
| ADS::streamVByteEncode | 0.273 (0.088) | 0.189 (0.14) |  |  |  |  |  |  |  |  | 0.277 (0.086) | 0.196 (0.13) |  |  |  |  |  |  |  |  | 0.952 (0.3) | 2.06 (0.6) |  |  |  |  |  |  |  |  |
| streamvbyte | 0.276 (0.089) | 0.17 (0.13) |  |  |  |  |  |  |  |  | 0.282 (0.088) | 0.176 (0.12) |  |  |  |  |  |  |  |  | 2.62 (0.82) | 2.03 (0.59) |  |  |  |  |  |  |  |  |
| ADS::binaryPack |  |  | 0.263 | 0.115 | 0.37 | 0.133 |  |  |  |  |  |  | 0.275 | 0.121 | 0.377 | 0.137 |  |  |  |  |  |  | 0.31 | 2.02 | 1.1 | 2.02 |  |  |  |  |
| ADS::patchedPack |  |  | 1.37 | 0.129 | 1.86 | 0.199 |  |  |  |  |  |  | 1.56 | 0.156 | 1.98 | 0.209 |  |  |  |  |  |  | 5.86 | 2.07 | 6.29 | 2.13 |  |  |  |  |
| FastPFor::simdbinarypacking |  |  | 0.24 | 0.11 | 0.341 | 0.243 |  |  |  |  |  |  | 0.226 | 0.116 | 0.344 | 0.249 |  |  |  |  |  |  | 4.12 | 2 | 4.25 | 2.14 |  |  |  |  |
| FastPFor::simdfastpfor128 |  |  | 1.39 | 0.116 | 1.69 | 0.243 |  |  |  |  |  |  | 1.57 | 0.138 | 1.81 | 0.255 |  |  |  |  |  |  | 5.47 | 2.04 | 5.73 | 2.18 |  |  |  |  |
| ADS::encodeGamma |  |  |  |  |  |  | 5.2 | 6.62 |  |  |  |  |  |  |  |  | 5.26 | 6.61 |  |  |  |  |  |  |  |  | 5.3 | 8.55 |  |  |
| sdsl::elias_gamma |  |  |  |  |  |  | 7.71 | 8.51 |  |  |  |  |  |  |  |  | 7.78 | 8.59 |  |  |  |  |  |  |  |  | 9.75 | 12.3 |  |  |
| ADS::encodeDelta |  |  |  |  |  |  |  |  | 8.18 | 12.9 |  |  |  |  |  |  |  |  | 8.21 | 12.9 |  |  |  |  |  |  |  |  | 8.24 | 14.8 |
| sdsl::elias_delta |  |  |  |  |  |  |  |  | 9.4 | 11.6 |  |  |  |  |  |  |  |  | 9.47 | 11.7 |  |  |  |  |  |  |  |  | 11.5 | 15.6 |

**bwt** (noise A/A at most 0%)

| | text, n = 100000 | text, n = 1000000 | text, n = 10000000 |
|---|---|---|---|
| ADS::bwt | 18.2 | 16 | 21 |
| libsais | 13.1 (0.72) | 13.9 (0.87) | 17.9 (0.85) |

**fmindex** (noise A/A at most 16%)

| | build, n = 100000 | count, n = 100000 | locate, n = 100000 | build, n = 1000000 | count, n = 1000000 | locate, n = 1000000 | build, n = 10000000 | count, n = 10000000 | locate, n = 10000000 |
|---|---|---|---|---|---|---|---|---|---|
| ADS::FMIndex | 47.2 | 211 | 262 | 77.9 | 230 | 425 | 141 | 308 | 1.03e+03 |
| ADS::HuffmanFMIndex | 38.8 (0.82) | 246 (1.2) | 422 (1.6) | 34.6 (0.44) | 315 (1.4) | 696 (1.6) | 40.8 (0.29) | 557 (1.8) | 1.56e+03 (1.5) |
| ADS::HuffmanFMIndex compact | 38.4 (0.81) | 499 (2.4) | 740 (2.8) | 34.4 (0.44) | 600 (2.6) | 1.06e+03 (2.5) | 40.7 (0.29) | 843 (2.7) | 1.94e+03 (1.9) |
| sdsl::csa_wt<wt_huff> | 70.6 (1.5) | 258 (1.2) | 861 (3.3) | 58.9 (0.76) | 320 (1.4) | 1.36e+03 (3.2) | 70.9 (0.5) | 578 (1.9) | 3.33e+03 (3.2) |

**rindex** (noise A/A at most 1%)

| | build, n = 100000 | count, n = 100000 | locate, n = 100000 | build, n = 1000000 | count, n = 1000000 | locate, n = 1000000 | build, n = 10000000 | count, n = 10000000 | locate, n = 10000000 |
|---|---|---|---|---|---|---|---|---|---|
| ADS::RIndex | 16.9 | 1.14e+03 | 60.3 | 18.8 | 1.46e+03 | 73.5 | 24 | 1.77e+03 | 88.4 |
| ADS::HuffmanFMIndex | 27.6 (1.6) | 216 (0.19) | 311 (5.2) | 28.5 (1.5) | 314 (0.21) | 436 (5.9) | 34.1 (1.4) | 553 (0.31) | 515 (5.8) |
| sdsl::csa_wt<wt_huff> | 50.2 (3) | 239 (0.21) | 745 (12) | 41.5 (2.2) | 318 (0.22) | 1.13e+03 (15) | 56.6 (2.4) | 577 (0.33) | 1.42e+03 (16) |
| ADS::MoveRIndex | 30.8 (1.8) | 565 (0.5) | 25.6 (0.42) | 34.9 (1.9) | 807 (0.55) | 45.6 (0.62) | 47.1 (2) | 1.11e+03 (0.62) | 61.8 (0.7) |

**lz** (noise A/A at most 1%)

| | parse, n = 100000 | parse unbounded, n = 100000 | decode, n = 100000 | parse, n = 1000000 | parse unbounded, n = 1000000 | decode, n = 1000000 | parse, n = 10000000 | parse unbounded, n = 10000000 | decode, n = 10000000 |
|---|---|---|---|---|---|---|---|---|---|
| ADS::lzssParseHashed | 16.5 |  |  | 18.4 |  |  | 27.9 |  |  |
| ADS::lz77ParseLinear |  | 50.4 |  |  | 87.5 |  |  | 156 |  |
| ADS::lzssDecode |  |  | 2.45 |  |  | 2.65 |  |  | 2.7 |
| LZ4_compress_default | 0.984 (0.06) |  |  | 1.84 (0.1) |  |  | 1.84 (0.066) |  |  |
| LZ4_decompress_safe |  |  | 0.188 |  |  | 0.214 |  |  | 0.222 |

**multiway merge** (noise A/A at most 2%)

| | u64 k=4, n = 1000000 | record k=4, n = 1000000 | u64 k=16, n = 1000000 | record k=16, n = 1000000 | u64 k=64, n = 1000000 | record k=64, n = 1000000 | u64 k=256, n = 1000000 | record k=256, n = 1000000 | u64 k=1024, n = 1000000 | record k=1024, n = 1000000 | u64 k=4, n = 10000000 | record k=4, n = 10000000 | u64 k=16, n = 10000000 | record k=16, n = 10000000 | u64 k=64, n = 10000000 | record k=64, n = 10000000 | u64 k=256, n = 10000000 | record k=256, n = 10000000 | u64 k=1024, n = 10000000 | record k=1024, n = 10000000 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| std::priority_queue | 14.3 | 21 | 25.9 | 32.8 | 31.6 | 52.7 | 37.2 | 57.5 | 45.8 | 67.8 | 14.3 | 21.6 | 26.1 | 33.4 | 33.7 | 55.1 | 43.3 | 66.9 | 50 | 75.2 |
| ADS::kWayMerge | 22.7 (1.6) | 16.8 (0.8) | 35.6 (1.4) | 32.3 (0.98) | 53.4 (1.7) | 57.7 (1.1) | 68.9 (1.9) | 70.8 (1.2) | 85.8 (1.9) | 84.3 (1.2) | 26.2 (1.8) | 30.6 (1.4) | 39.4 (1.5) | 46.4 (1.4) | 60.9 (1.8) | 76 (1.4) | 81 (1.9) | 98.7 (1.5) | 94 (1.9) | 111 (1.5) |
| ADS::multiwayMerge | 4.66 (0.33) | 6.36 (0.3) | 9.48 (0.37) | 13.6 (0.42) | 14.3 (0.45) | 20.6 (0.39) | 19.2 (0.52) | 28 (0.49) | 24.3 (0.53) | 36.2 (0.53) | 4.75 (0.33) | 6.55 (0.3) | 9.58 (0.37) | 14 (0.42) | 14.4 (0.43) | 20.8 (0.38) | 19.3 (0.45) | 27.5 (0.41) | 24.4 (0.49) | 35.6 (0.47) |
| libstdc++ multiway_merge | 5.58 (0.39) | 6.4 (0.3) | 16.7 (0.64) | 25.1 (0.77) | 25.3 (0.8) | 41.3 (0.78) | 34.9 (0.94) | 51.4 (0.89) | 47.7 (1) | 65 (0.96) | 5.63 (0.39) | 6.53 (0.3) | 16.8 (0.64) | 25.6 (0.77) | 27.2 (0.81) | 43.3 (0.79) | 39.9 (0.92) | 61 (0.91) | 51.4 (1) | 79.7 (1.1) |
| ADS::FlatLoserTree | 8.45 (0.59) | 10.3 (0.49) | 13.3 (0.51) | 17 (0.52) | 18.9 (0.6) | 36.5 (0.69) | 25.7 (0.69) | 35.4 (0.62) | 35.6 (0.78) | 52.3 (0.77) | 8.54 (0.6) | 10.4 (0.48) | 13.4 (0.51) | 17.5 (0.52) | 22 (0.65) | 41.6 (0.76) | 36 (0.83) | 61.2 (0.91) | 43.6 (0.87) | 76.7 (1) |
| tlx::multiway_merge | 5.69 (0.4) | 6.18 (0.29) | 16.4 (0.63) | 19.6 (0.6) | 24.7 (0.78) | 34.5 (0.66) | 33.6 (0.9) | 40.9 (0.71) | 47.6 (1) | 57.9 (0.85) | 5.69 (0.4) | 6.28 (0.29) | 16.4 (0.63) | 19.9 (0.6) | 25.9 (0.77) | 36.8 (0.67) | 38.5 (0.89) | 53.2 (0.79) | 52.3 (1) | 70.6 (0.94) |
| tlx::stable_multiway_merge | 5.68 (0.4) | 6.19 (0.29) | 16.8 (0.65) | 20.3 (0.62) | 25.1 (0.79) | 35.5 (0.67) | 34.9 (0.94) | 42.3 (0.74) | 46 (1) | 58.5 (0.86) | 5.68 (0.4) | 6.28 (0.29) | 16.8 (0.64) | 20.6 (0.62) | 25.9 (0.77) | 38.1 (0.69) | 39.9 (0.92) | 55.1 (0.82) | 49.5 (0.99) | 73.3 (0.97) |

**multiway merge counts** (no A/A run: the noise is that of the other tables)

| | u64 k=4, n = 1000000 | record k=4, n = 1000000 | u64 k=16, n = 1000000 | record k=16, n = 1000000 | u64 k=64, n = 1000000 | record k=64, n = 1000000 | u64 k=256, n = 1000000 | record k=256, n = 1000000 | u64 k=1024, n = 1000000 | record k=1024, n = 1000000 | u64 k=4, n = 10000000 | record k=4, n = 10000000 | u64 k=16, n = 10000000 | record k=16, n = 10000000 | u64 k=64, n = 10000000 | record k=64, n = 10000000 | u64 k=256, n = 10000000 | record k=256, n = 10000000 | u64 k=1024, n = 10000000 | record k=1024, n = 10000000 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| ADS::FlatLoserTree comparisons | 4 | 4 | 8 | 8 | 12 | 12 | 16 | 16 | 20 | 20 | 4 | 4 | 8 | 8 | 12 | 12 | 16 | 16 | 20 | 20 |
| ADS::multiwayMerge comparisons | 2 (0.5) | 3 (0.75) | 4 (0.5) | 4 (0.5) | 6 (0.5) | 6 (0.5) | 8 (0.5) | 8 (0.5) | 10 (0.5) | 10 (0.5) | 2 (0.5) | 3 (0.75) | 4 (0.5) | 4 (0.5) | 6 (0.5) | 6 (0.5) | 8 (0.5) | 8 (0.5) | 10 (0.5) | 10 (0.5) |
| tlx::multiway_merge comparisons | 2.25 (0.56) | 2.25 (0.56) | 4 (0.5) | 4 (0.5) | 6 (0.5) | 6 (0.5) | 8 (0.5) | 8 (0.5) | 10 (0.5) | 10 (0.5) | 2.25 (0.56) | 2.25 (0.56) | 4 (0.5) | 4 (0.5) | 6 (0.5) | 6 (0.5) | 8 (0.5) | 8 (0.5) | 10 (0.5) | 10 (0.5) |
| tlx::stable_multiway_merge comparisons | 2.25 (0.56) | 2.25 (0.56) | 6 (0.75) | 6 (0.75) | 9 (0.75) | 9 (0.75) | 12 (0.75) | 12 (0.75) | 15 (0.75) | 15 (0.75) | 2.25 (0.56) | 2.25 (0.56) | 6 (0.75) | 6 (0.75) | 9 (0.75) | 9 (0.75) | 12 (0.75) | 12 (0.75) | 15 (0.75) | 15 (0.75) |

**book mergesort** (noise A/A at most 0%)

| | u64 k=16, n = 1000000 | u64 k=64, n = 1000000 | u64 k=256, n = 1000000 | u64 k=16, n = 10000000 | u64 k=64, n = 10000000 | u64 k=256, n = 10000000 |
|---|---|---|---|---|---|---|
| std::priority_queue | 72.7 | 52.6 | 41.3 | 106 | 85.2 | 62.5 |
| ADS::LoserTree | 91 (1.3) | 65.1 (1.2) | 49 (1.2) | 132 (1.2) | 107 (1.3) | 79.3 (1.3) |
| ADS::FlatLoserTree | 58.2 (0.8) | 40.5 (0.77) | 35.2 (0.85) | 85.8 (0.81) | 68 (0.8) | 50.7 (0.81) |
| boost::heap::d_ary_heap d=2 | 71.3 (0.98) | 49 (0.93) | 41.2 (1) | 104 (0.98) | 81.8 (0.96) | 59.5 (0.95) |
| boost::heap::d_ary_heap d=4 | 65.2 (0.9) | 47 (0.89) | 37.6 (0.91) | 92.5 (0.87) | 75.2 (0.88) | 58.7 (0.94) |

**book mergesort counts** (no A/A run: the noise is that of the other tables)

| | u64 k=16, n = 1000000 | u64 k=64, n = 1000000 | u64 k=256, n = 1000000 | u64 k=16, n = 10000000 | u64 k=64, n = 10000000 | u64 k=256, n = 10000000 |
|---|---|---|---|---|---|---|
| std::priority_queue I/Os | 1.17e+04 | 7.82e+03 | 7.82e+03 | 1.56e+05 | 1.17e+05 | 7.81e+04 |
| std::priority_queue comparisons | 34.5 (0.0029) | 31.3 (0.004) | 29.4 (0.0038) | 42.2 (0.00027) | 38.3 (0.00033) | 34.9 (0.00045) |
| ADS::LoserTree I/Os | 1.17e+04 (1) | 7.82e+03 (1) | 7.82e+03 (1) | 1.56e+05 (1) | 1.17e+05 (1) | 7.81e+04 (1) |
| ADS::LoserTree comparisons | 25.4 (0.0022) | 25.2 (0.0032) | 25.2 (0.0032) | 28.7 (0.00018) | 28.5 (0.00024) | 28.5 (0.00036) |
| ADS::FlatLoserTree I/Os | 1.17e+04 (1) | 7.82e+03 (1) | 7.82e+03 (1) | 1.56e+05 (1) | 1.17e+05 (1) | 7.81e+04 (1) |
| ADS::FlatLoserTree comparisons | 32.3 (0.0028) | 30.2 (0.0039) | 28.2 (0.0036) | 39.8 (0.00025) | 37.5 (0.00032) | 35.5 (0.00045) |
| boost::heap::d_ary_heap d=2 I/Os | 1.17e+04 (1) | 7.82e+03 (1) | 7.82e+03 (1) | 1.56e+05 (1) | 1.17e+05 (1) | 7.81e+04 (1) |
| boost::heap::d_ary_heap d=2 comparisons | 42.3 (0.0036) | 35.3 (0.0045) | 32.4 (0.0041) | 52.9 (0.00034) | 47.5 (0.00041) | 43 (0.00055) |
| boost::heap::d_ary_heap d=4 I/Os | 1.17e+04 (1) | 7.82e+03 (1) | 7.82e+03 (1) | 1.56e+05 (1) | 1.17e+05 (1) | 7.81e+04 (1) |
| boost::heap::d_ary_heap d=4 comparisons | 44.1 (0.0038) | 39.2 (0.005) | 33.9 (0.0043) | 53.2 (0.00034) | 48.4 (0.00041) | 44.3 (0.00057) |

**popcount** (noise A/A at most 4%)

| | array, n = 100000 | and, n = 100000 | array, n = 1000000 | and, n = 1000000 |
|---|---|---|---|---|
| std::popcount | 0.0826 | 0.171 | 0.0828 | 0.17 |
| ADS::sidewaysSum | 0.0816 (0.99) |  | 0.0854 (1) |  |
| boost::dynamic_bitset | 0.0816 (0.99) |  | 0.0842 (1) |  |
| libpopcnt | 0.0802 (0.97) |  | 0.0842 (1) |  |
| ADS::popcount | 0.0984 (1.2) |  | 0.0988 (1.2) |  |
| ADS::popcountAnd |  | 0.184 (1.1) |  | 0.176 (1) |

**morton** (noise A/A at most 1%)

| | encode, n = 100000 | decode, n = 100000 | encode, n = 1000000 | decode, n = 1000000 |
|---|---|---|---|---|
| ADS::interleave | 0.522 |  | 0.526 |  |
| ADS::mortonEncode | 0.523 (1) |  | 0.526 (1) |  |
| ADS::deinterleave |  | 0.468 |  | 0.489 |
| ADS::mortonDecode |  | 0.469 |  | 0.486 |
| libmorton | 0.811 (1.6) | 0.811 | 0.561 (1.1) | 0.817 |

**permutations** (noise A/A at most 1%)

| | distinct 10, n = 3628800 | distinct 11, n = 39916800 | multiset 12, n = 3326400 |
|---|---|---|---|
| std::next_permutation | 2.67 | 2.68 | 2.99 |
| ADS::permutationsLex | 2.84 (1.1) | 2.74 (1) | 2.98 (1) |
| ADS::forEachPermutationLex | 1.9 (0.71) | 1.9 (0.71) | 2.47 (0.83) |
| ADS::heapPermutations | 2.23 (0.84) | 2.23 (0.83) |  |
| ADS::plainChanges | 3.3 (1.2) | 3.14 (1.2) |  |
| hinnant::for_each_permutation | 2.68 (1) | 2.7 (1) |  |
| ADS::forEachPermutation | 1.27 (0.48) | 1.25 (0.47) |  |

**combinations** (noise A/A at most 0%)

| | C(40,5), n = 658008 | C(25,10), n = 3268760 | C(28,14), n = 40116600 |
|---|---|---|---|
| std::prev_permutation | 26.1 | 11.1 | 10.7 |
| ADS::combinationsLex | 1.67 (0.064) | 1.93 (0.17) | 2.16 (0.2) |
| ADS::revolvingDoor | 5.33 (0.2) | 4.32 (0.39) | 4.5 (0.42) |
| hinnant::for_each_combination | 1.78 (0.068) | 3.33 (0.3) | 3.91 (0.36) |
| ADS::forEachCombination | 0.799 (0.031) | 1.73 (0.16) | 1.73 (0.16) |
| ADS::forEachCombinationMask | 0.816 (0.031) | 1.31 (0.12) | 1.47 (0.14) |

**exact cover** (noise A/A at most 3%)

| | pentominoes 3x20, n = 8 | pentominoes 6x10, n = 2339 | langford 11, n = 35584 | queens 12, n = 14200 |
|---|---|---|---|---|
| ADS::ExactCover | 4.52e+07 | 1.43e+09 | 5.68e+07 | 4.2e+07 |
| knuth::dlx1 | 5.39e+07 (1.2) | 1.57e+09 (1.1) | 6.92e+07 (1.2) | 5.06e+07 (1.2) |
| knuth::dlx2 | 5.39e+07 (1.2) | 1.58e+09 (1.1) | 7.07e+07 (1.2) | 5.36e+07 (1.3) |
| knuth::ssxcc | 3.43e+07 (0.76) | 9.88e+08 (0.69) | 5.39e+07 (0.95) | 5.56e+07 (1.3) |
| ADS::FastExactCover | 3.22e+07 (0.71) | 9.45e+08 (0.66) | 5.73e+07 (1) | 5.59e+07 (1.3) |

**book cdcl** (noise A/A at most 0%)

| | random 3-sat, n = 150 | random 3-sat, n = 200 |
|---|---|---|
| std::priority_queue | 1.06e+07 | 1.68e+08 |
| boost::heap::d_ary_heap d=4 | 1.02e+07 (0.96) | 1.65e+08 (0.98) |
| boost::heap::pairing_heap | 2.82e+07 (2.7) | 2.84e+08 (1.7) |
| ADS::DaryHeap d=4 | 1.03e+07 (0.98) | 1.67e+08 (0.99) |
| ADS::DaryHeap d=2 | 1.06e+07 (1) | 1.72e+08 (1) |

**book a-star** (noise A/A at most 1%)

| | 3x3 walk 30, n = 200 | 4x4 walk 40, n = 30 |
|---|---|---|
| std::map | 2.13e+04 | 1.49e+05 |
| std::unordered_map | 1.29e+04 (0.61) | 7.66e+04 (0.51) |
| boost::unordered_flat_map | 1.09e+04 (0.51) | 6.55e+04 (0.44) |
| ADS::FlatHashTable | 1.12e+04 (0.53) | 6.65e+04 (0.45) |

**book subset sum** (noise A/A at most 1%)

| | even, n = 100000 | even, n = 1000000 |
|---|---|---|
| std::vector<bool> | 1.75 | 1.74 |
| boost::dynamic_bitset | 1.04 (0.59) | 1.04 (0.6) |
| ADS::BitVector | 1.09 (0.62) | 1.09 (0.63) |

**ordered** (noise A/A at most 4%)

| | insert random, n = 100000 | insert sorted, n = 100000 | lookup hit, n = 100000 | lookup miss, n = 100000 | lower bound, n = 100000 | visit, n = 100000 | scan 100, n = 100000 | erase, n = 100000 | insert random, n = 1000000 | insert sorted, n = 1000000 | lookup hit, n = 1000000 | lookup miss, n = 1000000 | lower bound, n = 1000000 | visit, n = 1000000 | scan 100, n = 1000000 | erase, n = 1000000 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| std::map | 191 | 72.7 | 162 | 165 | 164 | 20.3 | 20.1 | 188 | 528 | 126 | 555 | 560 | 554 | 88.4 | 80.2 | 474 |
| absl::btree_map | 90.2 (0.47) | 31.4 (0.43) | 72.8 (0.45) | 69.6 (0.42) | 72.2 (0.44) | 1.84 (0.091) | 2.3 (0.11) | 88.7 (0.47) | 130 (0.25) | 34.8 (0.28) | 116 (0.21) | 112 (0.2) | 116 (0.21) | 3 (0.034) | 4.03 (0.05) | 134 (0.28) |
| tlx::btree_map | 130 (0.68) | 46.1 (0.63) | 114 (0.71) | 111 (0.67) | 113 (0.69) | 0.958 (0.047) | 1.89 (0.094) | 140 (0.74) | 187 (0.35) | 55.2 (0.44) | 180 (0.33) | 178 (0.32) | 180 (0.32) | 1.11 (0.013) | 3.32 (0.041) | 217 (0.46) |
| boost::container::flat_map |  |  | 93.8 (0.58) | 93.4 (0.56) | 93.1 (0.57) | 0.173 (0.0085) | 0.905 (0.045) |  |  |  | 148 (0.27) | 148 (0.27) | 148 (0.27) | 0.191 (0.0022) | 2.12 (0.026) |  |
| boost::intrusive::set | 132 (0.69) | 77.8 (1.1) | 155 (0.96) | 153 (0.93) | 153 (0.93) | 18.7 (0.92) | 18 (0.9) | 163 (0.87) | 285 (0.54) | 103 (0.82) | 410 (0.74) | 398 (0.71) | 411 (0.74) | 67.4 (0.76) | 60.9 (0.76) | 364 (0.77) |
| boost::intrusive::avl_set | 136 (0.71) | 29.6 (0.41) | 155 (0.96) | 153 (0.92) | 151 (0.92) | 18.1 (0.89) | 17.8 (0.89) | 163 (0.87) | 289 (0.55) | 52.6 (0.42) | 410 (0.74) | 399 (0.71) | 404 (0.73) | 67.4 (0.76) | 60.6 (0.76) | 364 (0.77) |
| boost::intrusive::sg_set | 125 (0.65) | 111 (1.5) | 167 (1) | 163 (0.99) | 162 (0.98) | 20.5 (1) | 20.6 (1) | 234 (1.2) | 292 (0.55) | 151 (1.2) | 423 (0.76) | 413 (0.74) | 426 (0.77) | 58.1 (0.66) | 56.1 (0.7) | 556 (1.2) |
| boost::intrusive::splay_set | 193 (1) | 12 (0.16) | 270 (1.7) | 247 (1.5) | 248 (1.5) | 20.9 (1) | 21.5 (1.1) | 290 (1.5) | 414 (0.79) | 12 (0.095) | 691 (1.2) | 609 (1.1) | 610 (1.1) | 58.5 (0.66) | 57.9 (0.72) | 663 (1.4) |
| boost::intrusive::treap_set | 150 (0.78) | 23.7 (0.33) | 200 (1.2) | 195 (1.2) | 195 (1.2) | 20.7 (1) | 21.3 (1.1) | 187 (1) | 376 (0.71) | 27.2 (0.22) | 545 (0.98) | 535 (0.95) | 539 (0.97) | 58.1 (0.66) | 57.7 (0.72) | 455 (0.96) |
| ADS::BTreeMap | 56.6 (0.3) | 4.84 (0.067) | 22.9 (0.14) | 22.3 (0.13) | 19.2 (0.12) | 0.809 (0.04) | 2.38 (0.12) | 60.8 (0.32) | 85.1 (0.16) | 4.85 (0.039) | 46.5 (0.084) | 46.9 (0.084) | 38.2 (0.069) | 1.15 (0.013) | 3.33 (0.042) | 93.3 (0.2) |
| ADS::RedBlackTree | 186 (0.97) | 102 (1.4) | 69 (0.43) | 77.8 (0.47) |  | 19.7 (0.97) |  | 168 (0.9) | 554 (1) | 219 (1.7) | 265 (0.48) | 317 (0.57) |  | 87 (0.98) |  | 517 (1.1) |
| ADS::AVLTree | 287 (1.5) | 95 (1.3) | 138 (0.85) | 166 (1) |  | 8.36 (0.41) |  | 252 (1.3) | 786 (1.5) | 195 (1.6) | 403 (0.73) | 559 (1) |  | 25.8 (0.29) |  | 703 (1.5) |
| ADS::Treap | 338 (1.8) | 59.8 (0.82) | 182 (1.1) | 214 (1.3) |  | 13.8 (0.68) |  | 264 (1.4) | 824 (1.6) | 146 (1.2) | 513 (0.92) | 634 (1.1) |  | 31.6 (0.36) |  | 689 (1.5) |
| ADS::SplayTree | 281 (1.5) | 12.1 (0.17) | 259 (1.6) | 233 (1.4) |  | 14.9 (0.74) |  | 236 (1.3) | 763 (1.4) | 75.9 (0.6) | 743 (1.3) | 649 (1.2) |  | 30 (0.34) |  | 613 (1.3) |
| ADS::SkipList | 236 (1.2) | 62 (0.85) | 236 (1.5) | 235 (1.4) |  | 15.5 (0.76) |  | 217 (1.2) | 631 (1.2) | 133 (1.1) | 692 (1.2) | 681 (1.2) |  | 73.4 (0.83) |  | 590 (1.2) |
| ADS::BTree t=16 | 134 (0.7) | 34.9 (0.48) | 119 (0.74) | 116 (0.7) |  | 2.63 (0.13) |  | 136 (0.73) | 210 (0.4) | 41.2 (0.33) | 224 (0.4) | 219 (0.39) |  | 5.01 (0.057) |  | 250 (0.53) |
| ADS::SortedArrayDictionary |  |  | 97.3 (0.6) | 97 (0.59) |  | 0.176 (0.0087) |  |  |  |  | 154 (0.28) | 154 (0.27) |  | 0.188 (0.0021) |  |  |

**array search** (noise A/A at most 4%)

| | uint32, n = 100000 | uint64, n = 100000 | uint32, n = 1000000 | uint64, n = 1000000 | uint32, n = 10000000 | uint64, n = 10000000 |
|---|---|---|---|---|---|---|
| std::lower_bound | 78.2 | 83.3 | 121 | 132 | 201 | 252 |
| Eytzinger | 28.8 (0.37) | 33.2 (0.4) | 31.3 (0.26) | 39.2 (0.3) | 88.1 (0.44) | 133 (0.53) |
| ADS::lowerBound | 82.5 (1.1) | 86.8 (1) | 126 (1) | 137 (1) | 209 (1) | 265 (1.1) |
| ADS::branchlessLowerBound | 23 (0.29) | 24.6 (0.3) | 41.9 (0.35) | 46.6 (0.35) | 111 (0.55) | 162 (0.65) |
| ADS::SPlusTree | 8.93 (0.11) | 12.5 (0.15) | 12.8 (0.11) | 22.3 (0.17) | 37.1 (0.18) | 69.7 (0.28) |
| pgm::PGMIndex | 50.6 (0.65) | 54.1 (0.65) | 61.7 (0.51) | 68 (0.52) | 105 (0.52) | 140 (0.56) |
| ADS::PGMIndex | 31.2 (0.4) | 32.3 (0.39) | 35.2 (0.29) | 38.2 (0.29) | 80.5 (0.4) | 108 (0.43) |

**select** (noise A/A at most 2%)

| | uint32 random median, n = 100000 | uint32 random n/10, n = 100000 | uint32 sorted median, n = 100000 | uint32 sorted n/10, n = 100000 | uint32 reversed median, n = 100000 | uint32 reversed n/10, n = 100000 | uint32 few median, n = 100000 | uint32 few n/10, n = 100000 | uint32 organ median, n = 100000 | uint32 organ n/10, n = 100000 | int64 random median, n = 100000 | int64 random n/10, n = 100000 | int64 sorted median, n = 100000 | int64 sorted n/10, n = 100000 | int64 reversed median, n = 100000 | int64 reversed n/10, n = 100000 | int64 few median, n = 100000 | int64 few n/10, n = 100000 | int64 organ median, n = 100000 | int64 organ n/10, n = 100000 | double random median, n = 100000 | double random n/10, n = 100000 | double sorted median, n = 100000 | double sorted n/10, n = 100000 | double reversed median, n = 100000 | double reversed n/10, n = 100000 | double few median, n = 100000 | double few n/10, n = 100000 | double organ median, n = 100000 | double organ n/10, n = 100000 | uint32 random median, n = 1000000 | uint32 random n/10, n = 1000000 | uint32 sorted median, n = 1000000 | uint32 sorted n/10, n = 1000000 | uint32 reversed median, n = 1000000 | uint32 reversed n/10, n = 1000000 | uint32 few median, n = 1000000 | uint32 few n/10, n = 1000000 | uint32 organ median, n = 1000000 | uint32 organ n/10, n = 1000000 | int64 random median, n = 1000000 | int64 random n/10, n = 1000000 | int64 sorted median, n = 1000000 | int64 sorted n/10, n = 1000000 | int64 reversed median, n = 1000000 | int64 reversed n/10, n = 1000000 | int64 few median, n = 1000000 | int64 few n/10, n = 1000000 | int64 organ median, n = 1000000 | int64 organ n/10, n = 1000000 | double random median, n = 1000000 | double random n/10, n = 1000000 | double sorted median, n = 1000000 | double sorted n/10, n = 1000000 | double reversed median, n = 1000000 | double reversed n/10, n = 1000000 | double few median, n = 1000000 | double few n/10, n = 1000000 | double organ median, n = 1000000 | double organ n/10, n = 1000000 | uint32 random median, n = 10000000 | uint32 random n/10, n = 10000000 | uint32 sorted median, n = 10000000 | uint32 sorted n/10, n = 10000000 | uint32 reversed median, n = 10000000 | uint32 reversed n/10, n = 10000000 | uint32 few median, n = 10000000 | uint32 few n/10, n = 10000000 | uint32 organ median, n = 10000000 | uint32 organ n/10, n = 10000000 | int64 random median, n = 10000000 | int64 random n/10, n = 10000000 | int64 sorted median, n = 10000000 | int64 sorted n/10, n = 10000000 | int64 reversed median, n = 10000000 | int64 reversed n/10, n = 10000000 | int64 few median, n = 10000000 | int64 few n/10, n = 10000000 | int64 organ median, n = 10000000 | int64 organ n/10, n = 10000000 | double random median, n = 10000000 | double random n/10, n = 10000000 | double sorted median, n = 10000000 | double sorted n/10, n = 10000000 | double reversed median, n = 10000000 | double reversed n/10, n = 10000000 | double few median, n = 10000000 | double few n/10, n = 10000000 | double organ median, n = 10000000 | double organ n/10, n = 10000000 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| std::nth_element | 5.12 | 1.6 | 0.68 | 0.789 | 0.679 | 0.678 | 6.71 | 4.77 | 7.74 | 4.04 | 6.89 | 2.99 | 0.693 | 0.803 | 0.572 | 0.572 | 6.69 | 4.68 | 7.91 | 4.12 | 10.2 | 4.36 | 0.949 | 1.06 | 0.816 | 0.814 | 9.93 | 6.9 | 10.1 | 4.68 | 6.25 | 4.02 | 0.684 | 0.793 | 0.684 | 0.684 | 4.73 | 6.46 | 7.05 | 4.99 | 6.87 | 4.68 | 0.701 | 0.813 | 0.589 | 0.588 | 4.55 | 6.32 | 7.16 | 5.13 | 10.3 | 7 | 0.954 | 1.06 | 0.823 | 0.816 | 6.71 | 9.36 | 8.76 | 5.56 | 6.91 | 1.95 | 0.686 | 0.795 | 0.687 | 0.687 | 6.42 | 5.82 | 6.58 | 5.33 | 5.95 | 5.19 | 0.711 | 0.824 | 0.727 | 0.731 | 6.35 | 5.76 | 6.83 | 5.54 | 8.92 | 7.78 | 0.964 | 1.07 | 0.825 | 0.826 | 9.56 | 8.65 | 7.45 | 5.82 |
| miniselect::floyd_rivest_select | 4.89 (0.96) | 1.81 (1.1) | 0.29 (0.43) | 0.301 (0.38) | 1.31 (1.9) | 0.694 (1) | 5.19 (0.77) | 2.02 (0.42) | 4.02 (0.52) | 1.13 (0.28) | 4.91 (0.71) | 2.12 (0.71) | 0.293 (0.42) | 0.306 (0.38) | 1.18 (2.1) | 0.667 (1.2) | 5.17 (0.77) | 1.94 (0.41) | 4 (0.51) | 1.14 (0.28) | 7.07 (0.69) | 3.03 (0.69) | 0.361 (0.38) | 0.429 (0.4) | 1.54 (1.9) | 0.809 (0.99) | 7.42 (0.75) | 2.77 (0.4) | 4.86 (0.48) | 1.4 (0.3) | 4.22 (0.68) | 1.81 (0.45) | 0.286 (0.42) | 0.297 (0.37) | 1.3 (1.9) | 0.667 (0.98) | 4.68 (0.99) | 1.5 (0.23) | 3.92 (0.56) | 1.18 (0.24) | 4.07 (0.59) | 1.64 (0.35) | 0.29 (0.41) | 0.304 (0.37) | 1.17 (2) | 0.648 (1.1) | 4.65 (1) | 1.52 (0.24) | 3.8 (0.53) | 1.15 (0.22) | 5.83 (0.57) | 2.35 (0.34) | 0.357 (0.37) | 0.43 (0.41) | 1.52 (1.8) | 0.787 (0.96) | 6.65 (0.99) | 2.16 (0.23) | 4.84 (0.55) | 1.48 (0.27) | 3.81 (0.55) | 1.26 (0.65) | 0.291 (0.42) | 0.303 (0.38) | 1.3 (1.9) | 0.667 (0.97) | 4.64 (0.72) | 1.49 (0.26) | 5 (0.76) | 1.25 (0.23) | 3.85 (0.65) | 1.39 (0.27) | 0.295 (0.42) | 0.308 (0.37) | 1.17 (1.6) | 0.646 (0.88) | 4.61 (0.73) | 1.52 (0.26) | 4.86 (0.71) | 1.2 (0.22) | 5.49 (0.62) | 2 (0.26) | 0.364 (0.38) | 0.431 (0.4) | 1.52 (1.8) | 0.785 (0.95) | 6.62 (0.69) | 2.15 (0.25) | 6.07 (0.81) | 1.58 (0.27) |
| miniselect::pdqselect | 1.62 (0.32) | 0.891 (0.56) | 0.272 (0.4) | 0.678 (0.86) | 1.03 (1.5) | 1.03 (1.5) | 1.37 (0.2) | 1.06 (0.22) | 1.62 (0.21) | 1.93 (0.48) | 1.77 (0.26) | 0.909 (0.3) | 0.275 (0.4) | 0.816 (1) | 1.16 (2) | 1.16 (2) | 1.54 (0.23) | 1.16 (0.25) | 1.78 (0.23) | 2.12 (0.51) | 1.79 (0.18) | 0.919 (0.21) | 0.407 (0.43) | 0.77 (0.73) | 1.17 (1.4) | 1.17 (1.4) | 1.57 (0.16) | 1.2 (0.17) | 1.83 (0.18) | 2.25 (0.48) | 1.53 (0.24) | 1.64 (0.41) | 0.273 (0.4) | 0.683 (0.86) | 1.03 (1.5) | 1.03 (1.5) | 1.55 (0.33) | 1.24 (0.19) | 1.61 (0.23) | 1.94 (0.39) | 1.45 (0.21) | 2.14 (0.46) | 0.276 (0.39) | 0.816 (1) | 1.18 (2) | 1.18 (2) | 1.68 (0.37) | 1.38 (0.22) | 1.8 (0.25) | 2.14 (0.42) | 1.5 (0.15) | 2.21 (0.32) | 0.406 (0.43) | 0.773 (0.73) | 1.18 (1.4) | 1.18 (1.4) | 1.96 (0.29) | 1.42 (0.15) | 1.84 (0.21) | 2.26 (0.41) | 1.19 (0.17) | 1.3 (0.67) | 0.276 (0.4) | 0.685 (0.86) | 1.04 (1.5) | 1.04 (1.5) | 1.39 (0.22) | 1.77 (0.3) | 1.62 (0.25) | 1.94 (0.36) | 1.49 (0.25) | 1.32 (0.25) | 0.281 (0.4) | 0.829 (1) | 1.19 (1.6) | 1.19 (1.6) | 1.54 (0.24) | 1.93 (0.34) | 1.81 (0.27) | 2.15 (0.39) | 1.55 (0.17) | 1.37 (0.18) | 0.413 (0.43) | 0.781 (0.73) | 1.2 (1.5) | 1.2 (1.5) | 1.6 (0.17) | 2.17 (0.25) | 1.86 (0.25) | 2.27 (0.39) |
| miniselect::median_of_ninthers | 4.91 (0.96) | 4.54 (2.8) | 0.519 (0.76) | 0.971 (1.2) | 0.609 (0.9) | 1.51 (2.2) | 4.16 (0.62) | 3.9 (0.82) | 1.36 (0.18) | 1.38 (0.34) | 5.05 (0.73) | 4.96 (1.7) | 0.598 (0.86) | 1.31 (1.6) | 0.613 (1.1) | 1.34 (2.3) | 4.48 (0.67) | 4.26 (0.91) | 1.21 (0.15) | 1.7 (0.41) | 6.83 (0.67) | 6.06 (1.4) | 0.75 (0.79) | 1.02 (0.96) | 0.615 (0.75) | 1.51 (1.9) | 5.71 (0.58) | 5.18 (0.75) | 1.31 (0.13) | 1.42 (0.3) | 4.41 (0.71) | 4.52 (1.1) | 0.534 (0.78) | 0.963 (1.2) | 0.573 (0.84) | 1.43 (2.1) | 5.58 (1.2) | 4.03 (0.62) | 1.15 (0.16) | 1.29 (0.26) | 4.43 (0.64) | 4.86 (1) | 0.465 (0.66) | 1.36 (1.7) | 0.574 (0.97) | 1.3 (2.2) | 5.49 (1.2) | 4.42 (0.7) | 1.01 (0.14) | 1.54 (0.3) | 5.69 (0.55) | 6.15 (0.88) | 0.619 (0.65) | 1.06 (1) | 0.552 (0.67) | 1.48 (1.8) | 7.8 (1.2) | 5.44 (0.58) | 1.15 (0.13) | 1.37 (0.25) | 3.96 (0.57) | 4.4 (2.3) | 0.474 (0.69) | 0.969 (1.2) | 0.764 (1.1) | 1.37 (2) | 3.86 (0.6) | 5.1 (0.88) | 1.15 (0.17) | 1.28 (0.24) | 4.17 (0.7) | 4.77 (0.92) | 0.471 (0.66) | 1.45 (1.8) | 0.763 (1) | 1.31 (1.8) | 3.86 (0.61) | 5.5 (0.95) | 1.03 (0.15) | 1.53 (0.28) | 5.39 (0.6) | 5.98 (0.77) | 0.621 (0.64) | 1.04 (0.97) | 0.798 (0.97) | 1.5 (1.8) | 5.15 (0.54) | 6.61 (0.76) | 1.14 (0.15) | 1.34 (0.23) |
| ADS::nthElement | 1.08 (0.21) | 0.767 (0.48) | 0.0623 (0.092) | 0.0622 (0.079) | 0.119 (0.17) | 0.12 (0.18) | 1.32 (0.2) | 0.751 (0.16) | 0.859 (0.11) | 0.593 (0.15) | 1.1 (0.16) | 0.798 (0.27) | 0.126 (0.18) | 0.126 (0.16) | 0.489 (0.86) | 0.489 (0.86) | 1.35 (0.2) | 0.764 (0.16) | 1.17 (0.15) | 0.865 (0.21) | 1.26 (0.12) | 0.915 (0.21) | 0.119 (0.13) | 0.12 (0.11) | 0.607 (0.74) | 0.608 (0.75) | 1.52 (0.15) | 0.824 (0.12) | 1.19 (0.12) | 0.93 (0.2) | 1.03 (0.16) | 0.736 (0.18) | 0.0546 (0.08) | 0.0548 (0.069) | 0.0959 (0.14) | 0.0964 (0.14) | 1 (0.21) | 1.79 (0.28) | 0.724 (0.1) | 0.448 (0.09) | 1.08 (0.16) | 0.74 (0.16) | 0.119 (0.17) | 0.119 (0.15) | 0.494 (0.84) | 0.489 (0.83) | 1.02 (0.22) | 1.8 (0.28) | 1 (0.14) | 0.716 (0.14) | 1.11 (0.11) | 0.811 (0.12) | 0.112 (0.12) | 0.112 (0.11) | 0.61 (0.74) | 0.611 (0.75) | 1.13 (0.17) | 1.38 (0.15) | 1.04 (0.12) | 0.735 (0.13) | 1.08 (0.16) | 0.728 (0.37) | 0.106 (0.15) | 0.106 (0.13) | 0.136 (0.2) | 0.136 (0.2) | 0.998 (0.16) | 1.75 (0.3) | 0.674 (0.1) | 0.422 (0.079) | 1.14 (0.19) | 0.745 (0.14) | 0.218 (0.31) | 0.218 (0.26) | 0.537 (0.74) | 0.537 (0.73) | 1.02 (0.16) | 1.76 (0.31) | 0.957 (0.14) | 0.675 (0.12) | 1.1 (0.12) | 0.798 (0.1) | 0.218 (0.23) | 0.217 (0.2) | 0.64 (0.78) | 0.639 (0.77) | 1.12 (0.12) | 1.34 (0.15) | 0.959 (0.13) | 0.695 (0.12) |
| ADS::selection | 8.44 (1.6) | 7.18 (4.5) | 2.28 (3.4) | 1.34 (1.7) | 2.4 (3.5) | 1.64 (2.4) |  |  | 2.06 (0.27) | 0.761 (0.19) | 7.1 (1) | 7.17 (2.4) | 2.98 (4.3) | 1.84 (2.3) | 2.91 (5.1) | 1.92 (3.4) |  |  | 2.67 (0.34) | 1.04 (0.25) | 9.45 (0.92) | 9.54 (2.2) | 2.33 (2.5) | 1.35 (1.3) | 2.51 (3.1) | 1.75 (2.2) |  |  | 2.11 (0.21) | 0.768 (0.16) | 7.28 (1.2) | 6.98 (1.7) | 2.28 (3.3) | 1.34 (1.7) | 2.4 (3.5) | 1.64 (2.4) |  |  | 2.07 (0.29) | 0.765 (0.15) | 7.54 (1.1) | 2.79 (0.6) | 2.98 (4.3) | 1.84 (2.3) | 2.92 (5) | 1.93 (3.3) |  |  | 2.68 (0.37) | 1.06 (0.21) | 9.53 (0.93) | 3.06 (0.44) | 2.31 (2.4) | 1.34 (1.3) | 2.51 (3) | 1.73 (2.1) |  |  | 2.13 (0.24) | 0.774 (0.14) | 5.43 (0.79) | 4.93 (2.5) | 2.28 (3.3) | 1.34 (1.7) | 2.4 (3.5) | 1.64 (2.4) |  |  | 2.08 (0.32) | 0.765 (0.14) | 7 (1.2) | 9.41 (1.8) | 2.99 (4.2) | 1.85 (2.2) | 2.93 (4) | 1.93 (2.6) |  |  | 2.71 (0.4) | 1.06 (0.19) | 9.19 (1) | 12.5 (1.6) | 2.32 (2.4) | 1.36 (1.3) | 2.54 (3.1) | 1.75 (2.1) |  |  | 2.16 (0.29) | 0.782 (0.13) |
| ADS::medianOfMedians | 21.5 (4.2) | 20.8 (13) | 8.69 (13) | 8.9 (11) | 9.01 (13) | 8.23 (12) |  |  | 8.65 (1.1) | 10.1 (2.5) | 21.6 (3.1) | 20.8 (6.9) | 9.05 (13) | 9.7 (12) | 9.13 (16) | 8.41 (15) |  |  | 8.94 (1.1) | 10.6 (2.6) | 33.3 (3.3) | 31.9 (7.3) | 12.6 (13) | 13.3 (13) | 12.4 (15) | 11 (14) |  |  | 11.5 (1.1) | 13.9 (3) | 21.2 (3.4) | 20.6 (5.1) | 7.98 (12) | 8.15 (10) | 8.46 (12) | 7.63 (11) |  |  | 8.41 (1.2) | 9.32 (1.9) | 21 (3.1) | 20.4 (4.4) | 8.52 (12) | 8.54 (11) | 8.43 (14) | 7.64 (13) |  |  | 8.58 (1.2) | 9.56 (1.9) | 32.1 (3.1) | 31.3 (4.5) | 11.8 (12) | 12.2 (11) | 11.6 (14) | 10.4 (13) |  |  | 10.9 (1.2) | 12.5 (2.3) | 20.3 (2.9) | 20.3 (10) | 7.44 (11) | 7.51 (9.4) | 7.8 (11) | 7.52 (11) |  |  | 7.3 (1.1) | 8.49 (1.6) | 20.5 (3.4) | 20.2 (3.9) | 8.08 (11) | 8.18 (9.9) | 7.94 (11) | 7.67 (10) |  |  | 7.61 (1.1) | 8.83 (1.6) | 31.1 (3.5) | 30.7 (3.9) | 11.1 (11) | 11.3 (11) | 10.7 (13) | 10.4 (13) |  |  | 9.54 (1.3) | 11.3 (1.9) |

**rmq** (noise A/A at most 0%)

| | build, n = 100000 | random ranges, n = 100000 | short ranges, n = 100000 | build, n = 1000000 | random ranges, n = 1000000 | short ranges, n = 1000000 | build, n = 10000000 | random ranges, n = 10000000 | short ranges, n = 10000000 |
|---|---|---|---|---|---|---|---|---|---|
| sdsl::rmq_succinct_sct | 11.8 | 841 | 203 | 11.7 | 988 | 219 | 11.7 | 1.05e+03 | 283 |
| sdsl::rmq_succinct_sada | 110 (9.4) | 663 (0.79) | 157 (0.78) | 110 (9.4) | 776 (0.79) | 174 (0.79) | 111 (9.5) | 925 (0.88) | 243 (0.86) |
| sdsl::rmq_support_sparse_table | 83.3 (7.1) | 9.06 (0.011) | 7.23 (0.036) | 109 (9.3) | 13.4 (0.014) | 11.5 (0.053) |  |  |  |
| ADS::WordRangeMinimum | 14.7 (1.2) | 8.24 (0.0098) | 5.82 (0.029) | 5.33 (0.46) | 11.7 (0.012) | 12.3 (0.056) | 15.9 (1.4) | 33.5 (0.032) | 34.2 (0.12) |
| ADS::SparseTable | 20.1 (1.7) | 7.4 (0.0088) | 7.46 (0.037) | 96.3 (8.2) | 15.1 (0.015) | 17.4 (0.08) |  |  |  |
| ADS::RangeMinimum | 55.3 (4.7) | 21.4 (0.025) | 30.1 (0.15) | 82.2 (7) | 53.4 (0.054) | 91.7 (0.42) | 86.9 (7.4) | 119 (0.11) | 205 (0.73) |

**intersection** (noise A/A at most 4%)

| | 1:1, n = 100000 | 1:10, n = 100000 | 1:100, n = 100000 | 1:1000, n = 100000 | 1:1, n = 1000000 | 1:10, n = 1000000 | 1:100, n = 1000000 | 1:1000, n = 1000000 |
|---|---|---|---|---|---|---|---|---|
| std::set_intersection | 6.71 | 5.17 | 42.9 | 405 | 6.88 | 11.6 | 54.7 | 416 |
| Lemire SIMDintersection | 1.77 (0.26) | 1.83 (0.35) | 3.21 (0.075) | 8.3 (0.02) | 2.08 (0.3) | 8.5 (0.73) | 4.5 (0.082) | 8.01 (0.019) |
| Roaring and | 0.0815 (0.012) | 0.813 (0.16) | 1.26 (0.029) | 2.8 (0.0069) | 0.0831 (0.012) | 0.822 (0.071) | 1.06 (0.019) | 2.96 (0.0071) |
| ADS::intersect | 0.93 (0.14) | 2.29 (0.44) | 3.11 (0.073) | 6 (0.015) | 1.08 (0.16) | 3.72 (0.32) | 4.85 (0.089) | 9.06 (0.022) |
| ADS::intersectMerge | 8.92 (1.3) | 7.77 (1.5) | 66.5 (1.6) | 638 (1.6) | 8.41 (1.2) | 15.9 (1.4) | 78.1 (1.4) | 654 (1.6) |
| ADS::intersectDoubling | 10.4 (1.6) | 10.2 (2) | 9.32 (0.22) | 14.1 (0.035) | 10 (1.5) | 19.5 (1.7) | 36.9 (0.67) | 15.8 (0.038) |
| ADS::intersectMutualPartition | 16.4 (2.5) | 28.9 (5.6) | 11.8 (0.27) | 14.9 (0.037) | 16.1 (2.3) | 32.2 (2.8) | 53.8 (0.98) | 15.6 (0.038) |

**mfset** (noise A/A at most 1%)

| | random merges, n = 100000 | random queries, n = 100000 | chain merges, n = 100000 | random merges, n = 1000000 | random queries, n = 1000000 | chain merges, n = 1000000 |
|---|---|---|---|---|---|---|
| boost::disjoint_sets | 11 | 1.91 | 11.4 | 14.2 | 3.58 | 13.7 |
| ADS::RemUnionFind | 11.5 (1) | 2.33 (1.2) | 1.65 (0.14) | 13.2 (0.93) | 4.11 (1.1) | 1.91 (0.14) |
| ADS::UnionFind | 10.4 (0.94) | 2.05 (1.1) | 9.07 (0.79) | 13.6 (0.95) | 3.69 (1) | 10.6 (0.77) |
| ADS::MFSet | 13.7 (1.2) | 3.03 (1.6) | 13.9 (1.2) | 18.2 (1.3) | 5 (1.4) | 16.6 (1.2) |

**boolset** (noise A/A at most 9%)

| | union, n = 100000 | intersection, n = 100000 | difference, n = 100000 | symmetric difference, n = 100000 | contains, n = 100000 | visit, n = 100000 | union, n = 1000000 | intersection, n = 1000000 | difference, n = 1000000 | symmetric difference, n = 1000000 | contains, n = 1000000 | visit, n = 1000000 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| boost::dynamic_bitset | 0.461 | 0.422 | 0.422 | 0.422 | 0.653 | 1.89 | 0.554 | 0.547 | 0.542 | 0.55 | 0.676 | 1.91 |
| Roaring | 0.448 (0.97) | 0.531 (1.3) | 0.461 (1.1) | 0.442 (1) | 4.77 (7.3) | 0.738 (0.39) | 0.336 (0.61) | 0.442 (0.81) | 0.338 (0.62) | 0.344 (0.63) | 8.78 (13) | 0.762 (0.4) |
| ADS::BoolSet | 0.275 (0.6) | 0.243 (0.58) | 0.243 (0.58) | 0.243 (0.58) | 0.573 (0.88) | 0.224 (0.12) | 0.211 (0.38) | 0.211 (0.39) | 0.212 (0.39) | 0.212 (0.38) | 0.638 (0.94) | 0.261 (0.14) |

**bitmap** (noise A/A at most 33%)

| | dense build, n = 100000 | dense union, n = 100000 | dense intersection, n = 100000 | dense difference, n = 100000 | dense symmetric difference, n = 100000 | dense contains, n = 100000 | dense visit, n = 100000 | medium build, n = 100000 | medium union, n = 100000 | medium intersection, n = 100000 | medium difference, n = 100000 | medium symmetric difference, n = 100000 | medium contains, n = 100000 | medium visit, n = 100000 | sparse build, n = 100000 | sparse union, n = 100000 | sparse intersection, n = 100000 | sparse difference, n = 100000 | sparse symmetric difference, n = 100000 | sparse contains, n = 100000 | sparse visit, n = 100000 | dense build, n = 1000000 | dense union, n = 1000000 | dense intersection, n = 1000000 | dense difference, n = 1000000 | dense symmetric difference, n = 1000000 | dense contains, n = 1000000 | dense visit, n = 1000000 | medium build, n = 1000000 | medium union, n = 1000000 | medium intersection, n = 1000000 | medium difference, n = 1000000 | medium symmetric difference, n = 1000000 | medium contains, n = 1000000 | medium visit, n = 1000000 | sparse build, n = 1000000 | sparse union, n = 1000000 | sparse intersection, n = 1000000 | sparse difference, n = 1000000 | sparse symmetric difference, n = 1000000 | sparse contains, n = 1000000 | sparse visit, n = 1000000 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Roaring | 4.14 | 0.0674 | 0.0671 | 0.0271 | 0.037 | 8.82 | 2.44 | 3.53 | 2.61 | 0.323 | 0.387 | 1.97 | 34.8 | 1.36 | 6.5 | 4.97 | 1.55 | 1.79 | 3.28 | 42.6 | 1.46 | 4.22 | 0.0265 | 0.0817 | 0.0249 | 0.0253 | 15.8 | 2.51 | 3.75 | 2.66 | 0.79 | 0.778 | 2.22 | 55.5 | 1.36 | 6.31 | 5.5 | 1.96 | 2.47 | 3.48 | 63.6 | 1.48 |
| ADS::RoaringBitmap | 1.51 (0.36) | 0.046 (0.68) | 0.0927 (1.4) | 0.0308 (1.1) | 0.0686 (1.9) | 4.04 (0.46) | 0.939 (0.38) | 0.34 (0.096) | 2.14 (0.82) | 0.907 (2.8) | 0.907 (2.3) | 3.94 (2) | 26.3 (0.76) | 1.09 (0.8) | 0.925 (0.14) | 3.48 (0.7) | 1.79 (1.2) | 2.09 (1.2) | 5.32 (1.6) | 29.1 (0.68) | 1.06 (0.73) | 1.57 (0.37) | 0.0214 (0.81) | 0.254 (3.1) | 0.0209 (0.84) | 0.0224 (0.89) | 6.75 (0.43) | 1.17 (0.47) | 0.354 (0.095) | 2.36 (0.89) | 1.13 (1.4) | 1.06 (1.4) | 4.18 (1.9) | 44.7 (0.81) | 1.09 (0.8) | 1.05 (0.17) | 3.71 (0.67) | 2.11 (1.1) | 2.42 (0.98) | 5.38 (1.5) | 46 (0.72) | 1.22 (0.82) |

**tries** (noise A/A at most 2%)

| | urls insert, n = 100000 | urls lookup hit, n = 100000 | urls lookup miss, n = 100000 | urls visit, n = 100000 | urls prefix, n = 100000 | words insert, n = 100000 | words lookup hit, n = 100000 | words lookup miss, n = 100000 | words visit, n = 100000 | words prefix, n = 100000 | urls insert, n = 1000000 | urls lookup hit, n = 1000000 | urls lookup miss, n = 1000000 | urls visit, n = 1000000 | urls prefix, n = 1000000 | words insert, n = 1000000 | words lookup hit, n = 1000000 | words lookup miss, n = 1000000 | words visit, n = 1000000 | words prefix, n = 1000000 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| std::map | 552 | 442 | 431 | 26.2 | 30.1 | 326 | 289 | 290 | 21.5 | 31.6 | 1.44e+03 | 1.36e+03 | 1.37e+03 | 120 | 114 | 830 | 810 | 805 | 106 | 98.6 |
| std::unordered_map | 218 (0.4) | 76.8 (0.17) | 57.2 (0.13) | 18.6 (0.71) |  | 101 (0.31) | 32.4 (0.11) | 31.6 (0.11) | 13.8 (0.64) |  | 560 (0.39) | 217 (0.16) | 180 (0.13) | 96.4 (0.81) |  | 275 (0.33) | 119 (0.15) | 100 (0.12) | 71 (0.67) |  |
| absl::btree_map | 421 (0.76) | 335 (0.76) | 338 (0.78) | 5.62 (0.21) | 9.74 (0.32) | 297 (0.91) | 220 (0.76) | 234 (0.81) | 4.72 (0.22) | 12.4 (0.39) | 917 (0.64) | 853 (0.63) | 895 (0.65) | 23.1 (0.19) | 30.8 (0.27) | 565 (0.68) | 506 (0.63) | 539 (0.67) | 20.8 (0.2) | 24.9 (0.25) |
| tsl::htrie_map | 535 (0.97) | 86.6 (0.2) | 82.3 (0.19) | 6.27 (0.24) | 300 (10) | 131 (0.4) | 52.7 (0.18) | 53.7 (0.19) | 3.96 (0.18) | 887 (28) | 659 (0.46) | 208 (0.15) | 180 (0.13) | 19.2 (0.16) | 44.6 (0.39) | 248 (0.3) | 76.6 (0.095) | 63.1 (0.078) | 12.2 (0.11) | 73 (0.74) |
| libart | 279 (0.51) | 110 (0.25) | 80.7 (0.19) | 11.3 (0.43) | 12.4 (0.41) | 90.5 (0.28) | 34.1 (0.12) | 26.4 (0.091) | 8.82 (0.41) | 8.31 (0.26) | 545 (0.38) | 281 (0.21) | 182 (0.13) | 44.8 (0.37) | 43 (0.38) | 213 (0.26) | 124 (0.15) | 71.4 (0.089) | 38.5 (0.36) | 37.3 (0.38) |
| ADS::AdaptiveRadixTree | 224 (0.41) | 91.8 (0.21) | 68.5 (0.16) | 13.2 (0.51) | 9.62 (0.32) | 77 (0.24) | 38.6 (0.13) | 30.5 (0.11) | 11.4 (0.53) | 6.75 (0.21) | 419 (0.29) | 267 (0.2) | 173 (0.13) | 49.4 (0.41) | 27.7 (0.24) | 150 (0.18) | 149 (0.18) | 85.1 (0.11) | 41.4 (0.39) | 23.5 (0.24) |
| ADS::Trie | 4.6e+03 (8.3) | 1.37e+03 (3.1) | 680 (1.6) | 610 (23) | 707 (24) | 1.61e+03 (4.9) | 1.45e+03 (5) | 322 (1.1) | 1.38e+03 (64) | 788 (25) | 5.73e+03 (4) | 7.02e+03 (5.1) | 2.23e+03 (1.6) | 4.73e+03 (40) | 4.98e+03 (44) | 2.32e+03 (2.8) | 2.04e+03 (2.5) | 900 (1.1) | 1.59e+03 (15) | 1.66e+03 (17) |
| ADS::RadixTree | 630 (1.1) | 373 (0.84) | 316 (0.73) | 93 (3.6) | 124 (4.1) | 397 (1.2) | 301 (1) | 276 (0.95) | 60.3 (2.8) | 87.6 (2.8) | 1.43e+03 (1) | 1.17e+03 (0.86) | 996 (0.73) | 271 (2.3) | 454 (4) | 1.1e+03 (1.3) | 989 (1.2) | 886 (1.1) | 176 (1.7) | 228 (2.3) |

**lavector** (noise A/A at most 3%)

| | build uniform, n = 100000 | access uniform, n = 100000 | nextGEQ uniform, n = 100000 | build clustered, n = 100000 | access clustered, n = 100000 | nextGEQ clustered, n = 100000 | build line, n = 100000 | access line, n = 100000 | nextGEQ line, n = 100000 | build postings, n = 100000 | access postings, n = 100000 | nextGEQ postings, n = 100000 | build uniform, n = 1000000 | access uniform, n = 1000000 | nextGEQ uniform, n = 1000000 | build clustered, n = 1000000 | access clustered, n = 1000000 | nextGEQ clustered, n = 1000000 | build line, n = 1000000 | access line, n = 1000000 | nextGEQ line, n = 1000000 | build postings, n = 1000000 | access postings, n = 1000000 | nextGEQ postings, n = 1000000 | build uniform, n = 10000000 | access uniform, n = 10000000 | nextGEQ uniform, n = 10000000 | build clustered, n = 10000000 | access clustered, n = 10000000 | nextGEQ clustered, n = 10000000 | build line, n = 10000000 | access line, n = 10000000 | nextGEQ line, n = 10000000 | build postings, n = 10000000 | access postings, n = 10000000 | nextGEQ postings, n = 10000000 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| ADS::LAVector | 46.5 | 13.7 | 49.9 | 48.5 | 12.1 | 29.3 | 18.2 | 5.53 | 27.8 | 45.4 | 12.3 | 50.6 | 46.4 | 21 | 71.1 | 48.9 | 12.2 | 36.5 | 18 | 6.72 | 30.4 | 45.7 | 20 | 71.2 | 46.7 | 53.5 | 159 | 48.9 | 22.1 | 54.5 | 18.1 | 8.62 | 37.7 | 45.9 | 50.3 | 155 |
| ADS::LAVector tuned | 287 (6.2) | 8.61 (0.63) | 59.6 (1.2) | 387 (8) | 11.9 (0.99) | 31.2 (1.1) | 215 (12) | 5.26 (0.95) | 29.6 (1.1) | 280 (6.2) | 9.4 (0.76) | 62.5 (1.2) | 318 (6.8) | 13.6 (0.65) | 71.7 (1) | 404 (8.3) | 14.6 (1.2) | 38.4 (1.1) | 244 (14) | 6.13 (0.91) | 31.7 (1) | 316 (6.9) | 11 (0.55) | 71.5 (1) | 349 (7.5) | 19.1 (0.36) | 102 (0.64) | 435 (8.9) | 21.7 (0.98) | 57.9 (1.1) | 269 (15) | 8.1 (0.94) | 40 (1.1) | 342 (7.5) | 16.1 (0.32) | 102 (0.66) |
| ADS::EliasFano | 3.51 (0.076) | 10.2 (0.75) | 27.9 (0.56) | 3.25 (0.067) | 10.5 (0.87) | 18.4 (0.63) | 3.38 (0.19) | 9.76 (1.8) | 22 (0.79) | 3.46 (0.076) | 9.59 (0.78) | 29.2 (0.58) | 3.5 (0.075) | 12.4 (0.59) | 31.7 (0.45) | 3.32 (0.068) | 12.7 (1) | 20.7 (0.57) | 3.38 (0.19) | 11.8 (1.8) | 25.9 (0.85) | 3.43 (0.075) | 11.8 (0.59) | 33.9 (0.48) | 3.53 (0.076) | 17 (0.32) | 40.1 (0.25) | 3.38 (0.069) | 17.1 (0.78) | 26.2 (0.48) | 3.38 (0.19) | 16.1 (1.9) | 33.6 (0.89) | 3.47 (0.076) | 16.3 (0.32) | 43.5 (0.28) |
| ADS::PartitionedEliasFano | 3.38 (0.073) | 11.2 (0.82) | 40.1 (0.8) | 2.98 (0.061) | 11.8 (0.98) | 25.5 (0.87) | 3.31 (0.18) | 11.2 (2) | 39.1 (1.4) | 3.35 (0.074) | 11.2 (0.91) | 39.4 (0.78) | 3.47 (0.075) | 14.7 (0.7) | 45.6 (0.64) | 3.09 (0.063) | 15 (1.2) | 30.8 (0.84) | 3.35 (0.19) | 14.4 (2.1) | 44.4 (1.5) | 3.44 (0.075) | 14.5 (0.73) | 45.1 (0.63) | 3.57 (0.076) | 24 (0.45) | 60.9 (0.38) | 3.2 (0.065) | 24 (1.1) | 46.2 (0.85) | 3.45 (0.19) | 23.4 (2.7) | 58.3 (1.5) | 3.55 (0.077) | 23.9 (0.48) | 60.4 (0.39) |
| la_vector | 52.1 (1.1) | 15.6 (1.1) | 42.1 (0.84) | 52.1 (1.1) | 14.9 (1.2) | 41.3 (1.4) | 20.5 (1.1) | 7.8 (1.4) | 26.4 (0.95) | 49.2 (1.1) | 16.6 (1.3) | 42.5 (0.84) | 66.3 (1.4) | 26.8 (1.3) | 66.4 (0.93) | 52.6 (1.1) | 17.9 (1.5) | 48.7 (1.3) | 20.5 (1.1) | 8.69 (1.3) | 28.2 (0.93) | 63.6 (1.4) | 26.4 (1.3) | 65.7 (0.92) | 55 (1.2) | 98 (1.8) | 173 (1.1) | 52.3 (1.1) | 29.1 (1.3) | 72 (1.3) | 20.5 (1.1) | 11.2 (1.3) | 34.1 (0.91) | 57.5 (1.3) | 82.8 (1.6) | 151 (0.97) |
| la_vector_opt | 471 (10) | 15.1 (1.1) | 66 (1.3) | 538 (11) | 15.9 (1.3) | 36.9 (1.3) | 366 (20) | 8.35 (1.5) | 32.3 (1.2) | 474 (10) | 14.9 (1.2) | 68.2 (1.3) | 514 (11) | 18.4 (0.88) | 75.7 (1.1) | 596 (12) | 19.8 (1.6) | 45.6 (1.2) | 363 (20) | 15.4 (2.3) | 42.1 (1.4) | 517 (11) | 18 (0.9) | 77.1 (1.1) | 577 (12) | 28.4 (0.53) | 108 (0.68) | 689 (14) | 36 (1.6) | 70.3 (1.3) | 396 (22) | 17.6 (2) | 49.6 (1.3) | 580 (13) | 28 (0.56) | 108 (0.69) |
| sdsl::sd_vector | 4.39 (0.094) | 18.2 (1.3) | 33 (0.66) | 4.29 (0.088) | 20.8 (1.7) | 23.1 (0.79) | 4.29 (0.24) | 17.7 (3.2) | 27.8 (1) | 4.45 (0.098) | 17.6 (1.4) | 34.6 (0.68) | 4.26 (0.092) | 22.1 (1.1) | 39.4 (0.55) | 4.23 (0.087) | 24.9 (2) | 26 (0.71) | 4.11 (0.23) | 21.1 (3.1) | 33.9 (1.1) | 4.35 (0.095) | 21.1 (1.1) | 41.3 (0.58) | 4.74 (0.1) | 31.5 (0.59) | 54.4 (0.34) | 4.73 (0.097) | 34.6 (1.6) | 35.4 (0.65) | 4.56 (0.25) | 29.8 (3.5) | 47.2 (1.3) | 4.64 (0.1) | 34.8 (0.69) | 48.8 (0.31) |

**pgm** (noise A/A at most 2%)

| | build uniform, n = 100000 | lowerBound uniform, n = 100000 | build lognormal, n = 100000 | lowerBound lognormal, n = 100000 | build clustered, n = 100000 | lowerBound clustered, n = 100000 | build uniform, n = 1000000 | lowerBound uniform, n = 1000000 | build lognormal, n = 1000000 | lowerBound lognormal, n = 1000000 | build clustered, n = 1000000 | lowerBound clustered, n = 1000000 | build uniform, n = 10000000 | lowerBound uniform, n = 10000000 | build lognormal, n = 10000000 | lowerBound lognormal, n = 10000000 | build clustered, n = 10000000 | lowerBound clustered, n = 10000000 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| ADS::PGMIndex | 18.1 | 32.7 | 22.4 | 45.6 | 28.3 | 49.8 | 17.7 | 38.1 | 18.5 | 53.4 | 28.7 | 66.9 | 17.4 | 108 | 17.4 | 145 | 28.9 | 132 |
| ADS::CompressedPGMIndex | 26.8 (1.5) | 48.7 (1.5) | 31.1 (1.4) | 64.6 (1.4) | 37.1 (1.3) | 71.5 (1.4) | 26.6 (1.5) | 60.2 (1.6) | 27.3 (1.5) | 77.3 (1.4) | 37.9 (1.3) | 86.5 (1.3) | 42.7 (2.5) | 165 (1.5) | 46.2 (2.7) | 172 (1.2) | 58.5 (2) | 180 (1.4) |
| pgm::PGMIndex | 20.6 (1.1) | 54.5 (1.7) | 25.4 (1.1) | 67.3 (1.5) | 32.2 (1.1) | 72 (1.4) | 20.6 (1.2) | 69.4 (1.8) | 21.6 (1.2) | 85.9 (1.6) | 32.7 (1.1) | 91.4 (1.4) | 20.5 (1.2) | 140 (1.3) | 20.6 (1.2) | 159 (1.1) | 32.8 (1.1) | 160 (1.2) |
| pgm::CompressedPGMIndex | 20.7 (1.1) | 76.1 (2.3) | 26.1 (1.2) | 99.8 (2.2) | 34.5 (1.2) | 114 (2.3) | 20.9 (1.2) | 99.2 (2.6) | 21.9 (1.2) | 129 (2.4) | 35.2 (1.2) | 145 (2.2) | 20.8 (1.2) | 247 (2.3) | 20.9 (1.2) | 272 (1.9) | 35.9 (1.2) | 280 (2.1) |

**dynamic** (noise A/A at most 11%)

| | insert, n = 100000 | lookup hit, n = 100000 | lookup miss, n = 100000 | lowerBound, n = 100000 | mixed, n = 100000 | insert, n = 1000000 | lookup hit, n = 1000000 | lookup miss, n = 1000000 | lowerBound, n = 1000000 | mixed, n = 1000000 | insert, n = 10000000 | lookup hit, n = 10000000 | lookup miss, n = 10000000 | lowerBound, n = 10000000 | mixed, n = 10000000 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| ADS::DynamicPGMIndex | 71.2 | 76.6 | 23.4 | 97.7 | 133 | 87.2 | 164 | 30.6 | 207 | 215 | 141 | 363 | 57 | 534 | 298 |
| std::map | 192 (2.7) | 163 (2.1) | 160 (6.8) | 162 (1.7) | 201 (1.5) | 555 (6.4) | 585 (3.6) | 560 (18) | 558 (2.7) | 660 (3.1) | 1.27e+03 (9) | 1.32e+03 (3.6) | 1.31e+03 (23) | 1.31e+03 (2.5) | 1.37e+03 (4.6) |
| ADS::BTreeMap | 63.1 (0.89) | 22.3 (0.29) | 22 (0.94) | 19.3 (0.2) | 51.7 (0.39) | 96.8 (1.1) | 46.1 (0.28) | 44.7 (1.5) | 44.1 (0.21) | 106 (0.49) | 234 (1.7) | 133 (0.37) | 130 (2.3) | 127 (0.24) | 233 (0.78) |
| pgm::DynamicPGMIndex | 74.5 (1) | 69.1 (0.9) | 68.5 (2.9) | 78.4 (0.8) | 86.4 (0.65) | 81.3 (0.93) | 174 (1.1) | 184 (6) | 210 (1) | 158 (0.74) | 147 (1) | 348 (0.96) | 356 (6.3) | 383 (0.72) | 343 (1.2) |

**stringdicts** (noise A/A at most 2%)

| | urls build, n = 100000 | urls lookup hit, n = 100000 | urls lookup miss, n = 100000 | urls access, n = 100000 | urls prefix, n = 100000 | words build, n = 100000 | words lookup hit, n = 100000 | words lookup miss, n = 100000 | words access, n = 100000 | words prefix, n = 100000 | urls build, n = 1000000 | urls lookup hit, n = 1000000 | urls lookup miss, n = 1000000 | urls access, n = 1000000 | urls prefix, n = 1000000 | words build, n = 1000000 | words lookup hit, n = 1000000 | words lookup miss, n = 1000000 | words access, n = 1000000 | words prefix, n = 1000000 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| ADS::SuccinctPatriciaTrie | 53.4 | 683 | 622 | 755 | 542 | 44 | 525 | 477 | 514 | 463 | 104 | 999 | 918 | 1.09e+03 | 765 | 49.5 | 757 | 687 | 730 | 699 |
| ADS::RearCodedDictionary | 164 (3.1) | 858 (1.3) | 834 (1.3) | 639 (0.85) | 1.47e+03 (2.7) | 53.8 (1.2) | 486 (0.93) | 487 (1) | 335 (0.65) | 862 (1.9) | 344 (3.3) | 993 (0.99) | 943 (1) | 660 (0.61) | 1.62e+03 (2.1) | 58.7 (1.2) | 564 (0.74) | 556 (0.81) | 356 (0.49) | 963 (1.4) |
| ADS::FrontCodedDictionary | 50.7 (0.95) | 642 (0.94) | 616 (0.99) | 173 (0.23) | 657 (1.2) | 17 (0.39) | 511 (0.97) | 508 (1.1) | 161 (0.31) | 633 (1.4) | 165 (1.6) | 1.01e+03 (1) | 950 (1) | 267 (0.25) | 1e+03 (1.3) | 22.8 (0.46) | 741 (0.98) | 728 (1.1) | 222 (0.3) | 943 (1.3) |
| ADS::PatriciaTrie | 223 (4.2) | 488 (0.71) | 383 (0.62) | 24.8 (0.033) | 318 (0.59) | 61.7 (1.4) | 284 (0.54) | 236 (0.5) | 11 (0.021) | 311 (0.67) | 470 (4.5) | 1.06e+03 (1.1) | 891 (0.97) | 90.9 (0.084) | 430 (0.56) | 189 (3.8) | 709 (0.94) | 559 (0.81) | 20.1 (0.028) | 486 (0.7) |
| std::lower_bound | 89 (1.7) | 315 (0.46) | 296 (0.48) | 24.8 (0.033) | 1.03e+03 (1.9) | 9.67 (0.22) | 196 (0.37) | 199 (0.42) | 11.3 (0.022) | 146 (0.32) | 239 (2.3) | 745 (0.75) | 716 (0.78) | 92.5 (0.085) | 2e+04 (26) | 14.2 (0.29) | 339 (0.45) | 334 (0.49) | 20.9 (0.029) | 1.07e+03 (1.5) |
| tsl::htrie_map | 482 (9) | 88.3 (0.13) | 86.3 (0.14) |  | 3.27e+04 (60) | 113 (2.6) | 54.3 (0.1) | 55.3 (0.12) |  | 2.21e+04 (48) | 466 (4.5) | 223 (0.22) | 201 (0.22) |  | 5.75e+04 (75) | 164 (3.3) | 81.8 (0.11) | 71.2 (0.1) |  | 1.49e+04 (21) |
| marisa::Trie | 743 (14) | 939 (1.4) | 592 (0.95) | 742 (0.98) | 7.3e+04 (1.3e+02) | 417 (9.5) | 442 (0.84) | 342 (0.72) | 321 (0.63) | 4.36e+03 (9.4) | 1.11e+03 (11) | 1.3e+03 (1.3) | 897 (0.98) | 1.01e+03 (0.93) | 6.56e+05 (8.6e+02) | 494 (10) | 545 (0.72) | 447 (0.65) | 406 (0.56) | 3.8e+04 (54) |
| tx_tool::tx | 700 (13) | 3.62e+03 (5.3) | 1.35e+03 (2.2) | 3.8e+03 (5) | 5.15e+05 (9.5e+02) | 254 (5.8) | 1.01e+03 (1.9) | 247 (0.52) | 1.12e+03 (2.2) | 1.73e+04 (37) | 1.5e+03 (15) | 4.78e+03 (4.8) | 1.81e+03 (2) | 5.03e+03 (4.6) | 3.78e+06 (4.9e+03) | 337 (6.8) | 1.36e+03 (1.8) | 405 (0.59) | 1.46e+03 (2) | 1.52e+05 (2.2e+02) |
| path_decomposed_trie | 528 (9.9) | 415 (0.61) | 348 (0.56) | 442 (0.59) |  | 278 (6.3) | 303 (0.58) | 271 (0.57) | 327 (0.64) |  | 643 (6.2) | 727 (0.73) | 578 (0.63) | 620 (0.57) |  | 292 (5.9) | 472 (0.62) | 433 (0.63) | 449 (0.61) |  |

**allocators** (noise A/A at most 1%)

| | list, n = 100000 | map, n = 100000 | unordered_map, n = 100000 | shared_ptr, n = 100000 | cross-thread, n = 100000 | list, n = 1000000 | map, n = 1000000 | unordered_map, n = 1000000 | shared_ptr, n = 1000000 | cross-thread, n = 1000000 |
|---|---|---|---|---|---|---|---|---|---|---|
| std::allocator | 9.27 | 99.5 | 26.3 | 10.6 | 52.4 | 17.6 | 214 | 63.5 | 24.1 | 52.9 |
| std::pmr::unsynchronized_pool_resource | 15.9 (1.7) | 96.3 (0.97) | 35.3 (1.3) | 23.8 (2.2) |  | 34.9 (2) | 243 (1.1) | 93 (1.5) | 74.5 (3.1) |  |
| boost::fast_pool_allocator | 11.5 (1.2) | 81.3 (0.82) | 30.2 (1.1) | 11 (1) |  | 27.9 (1.6) | 208 (0.97) | 72.4 (1.1) | 63.2 (2.6) |  |
| mimalloc | 5.17 (0.56) | 66.7 (0.67) | 19.4 (0.74) | 5.3 (0.5) | 42.6 (0.81) | 10.7 (0.61) | 140 (0.65) | 45.4 (0.72) | 14.6 (0.6) | 44.3 (0.84) |
| ADS::PoolAllocator | 4.38 (0.47) | 72.4 (0.73) | 19.1 (0.73) | 5.47 (0.52) |  | 9 (0.51) | 171 (0.8) | 40.1 (0.63) | 16.6 (0.69) |  |
| ADS::PoolAllocator concurrent | 4.88 (0.53) | 74 (0.74) | 20.6 (0.78) | 5.83 (0.55) | 27.6 (0.53) | 9.65 (0.55) | 173 (0.81) | 45 (0.71) | 17 (0.7) | 29.5 (0.56) |
| std::pmr::synchronized_pool_resource |  |  |  |  | 9.91e+03 (1.9e+02) |  |  |  |  | 1.01e+04 (1.9e+02) |
| boost::fast_pool_allocator mutex |  |  |  |  | 163 (3.1) |  |  |  |  | 203 (3.8) |

**positions** (noise A/A at most 7%)

| | build, n = 100000 | lookup, n = 100000 | renumber, n = 100000 | renumber-one, n = 100000 | build, n = 1000000 | lookup, n = 1000000 | renumber, n = 1000000 | renumber-one, n = 1000000 |
|---|---|---|---|---|---|---|---|---|
| std::unordered_map | 47.8 | 5.79 | 5.98 | 1.78 | 41.6 | 22.4 | 13.4 | 1.93 |
| boost::unordered_flat_map | 31.6 (0.66) | 5.89 (1) | 3.92 (0.66) | 1.68 (0.94) | 39.4 (0.95) | 15.8 (0.71) | 6.97 (0.52) | 2.82 (1.5) |
| ADS::FlatHashTable | 24.8 (0.52) | 6.06 (1) |  |  | 18.3 (0.44) | 16 (0.71) |  |  |
| ADS::PositionIndex | 30 (0.63) | 5.79 (1) | 3.11 (0.52) | 1.57 (0.88) | 23 (0.55) | 15.4 (0.69) | 5.51 (0.41) | 2.63 (1.4) |

**assembly** (noise A/A at most 1%)

| | random, n = 100000 | repeated, n = 100000 | bundle, n = 100000 | random, n = 1000000 | repeated, n = 1000000 | bundle, n = 1000000 |
|---|---|---|---|---|---|---|
| ADS::assembleCsc | 11.8 | 9.25 |  | 13.7 | 11.6 |  |
| Eigen::setFromTriplets | 17.2 (1.5) | 9.22 (1) |  | 23.1 (1.7) | 13.6 (1.2) |  |
| std::map | 251 (21) | 185 (20) |  | 662 (48) | 383 (33) |  |
| ADS::DynamicCsr |  |  | 1.05 |  |  | 1.13 |
| std::vector rows |  |  | 2.83 |  |  | 4.47 |

**fingerprints** (noise A/A at most 3%)

| | dense8, n = 100000 | dense64, n = 100000 | dense512, n = 100000 | sparse8, n = 100000 | sparse64, n = 100000 | equal64, n = 100000 | dense8, n = 1000000 | dense64, n = 1000000 | dense512, n = 1000000 | sparse8, n = 1000000 | sparse64, n = 1000000 | equal64, n = 1000000 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| ADS::rowFingerprint | 1 | 0.473 | 0.424 | 1.2 | 0.671 |  | 1 | 0.483 | 0.422 | 1.2 | 0.673 |  |
| std::hash | 3.52 (3.5) | 3.53 (7.5) | 3.53 (8.3) | 3.82 (3.2) | 3.72 (5.5) |  | 3.54 (3.5) | 3.56 (7.4) | 3.55 (8.4) | 3.84 (3.2) | 3.74 (5.6) |  |
| boost::hash_range | 1.89 (1.9) | 3.34 (7.1) | 3.61 (8.5) | 3.82 (3.2) | 6.62 (9.9) |  | 1.9 (1.9) | 3.36 (7) | 3.63 (8.6) | 3.83 (3.2) | 6.61 (9.8) |  |
| ADS::sameRow |  |  |  |  |  | 0.189 |  |  |  |  |  | 0.188 |
| std::equal |  |  |  |  |  | 0.418 |  |  |  |  |  | 0.423 |

**reopt sssp** (noise A/A at most 1%)

| | single, n = 10000 | batch, n = 10000 | single, n = 100000 | batch, n = 100000 |
|---|---|---|---|---|
| observer | 2.92e+03 | 872 | 3.87e+04 | 2.6e+03 |
| scratch | 1.6e+06 (5.5e+02) | 4.22e+03 (4.8) | 3.94e+07 (1e+03) | 1.07e+04 (4.1) |

**reopt mst** (noise A/A at most 0%)

| | single, n = 10000 | batch, n = 10000 | single, n = 100000 | batch, n = 100000 |
|---|---|---|---|---|
| observer | 4.08e+03 | 3.72e+03 | 1.38e+04 | 8.77e+03 |
| scratch | 2.99e+06 (7.3e+02) | 7.74e+03 (2.1) | 4.68e+07 (3.4e+03) | 1.23e+04 (1.4) |

**reopt flow** (noise A/A at most 1%)

| | single, n = 10000 | batch, n = 10000 | single, n = 100000 | batch, n = 100000 |
|---|---|---|---|---|
| observer | 2.22e+03 | 4.45e+03 | 1.4e+03 | 2.16e+03 |
| scratch | 9.6e+06 (4.3e+03) | 2.39e+04 (5.4) | 1.07e+08 (7.6e+04) | 3.01e+04 (14) |

**link-cut** (noise A/A at most 0%)

| | random, n = 10000 | random, n = 100000 |
|---|---|---|
| LinkCutTree | 258 | 838 |
| parents | 279 (1.1) | 1.63e+03 (1.9) |

**rollback** (noise A/A at most 1%)

| | random, n = 10000 | random, n = 100000 |
|---|---|---|
| RollbackUnionFind | 6.73 | 18.2 |
| UnionFind | 2.76 (0.41) | 12.9 (0.71) |

**offline** (noise A/A at most 0%)

| | random, n = 10000 | random, n = 100000 |
|---|---|---|
| offlineConnectivity | 264 | 414 |
| rebuild | 3.15e+03 (12) |  |

**flow** (noise A/A at most 0%)

| | random, n = 10000 | grid, n = 10000 | random, n = 100000 | grid, n = 100000 |
|---|---|---|---|---|
| ADS push-relabel | 7.86 | 402 | 20.7 | 849 |
| ADS Dinic | 103 (13) | 1.8e+03 (4.5) | 339 (16) | 5.12e+03 (6) |
| LEMON Preflow | 16.3 (2.1) | 744 (1.9) | 65.4 (3.2) | 2.97e+03 (3.5) |
| Boost push-relabel | 101 (13) | 700 (1.7) | 404 (19) | 2.33e+03 (2.7) |

**warm** (noise A/A at most 1%)

| | random, n = 10000 | grid, n = 10000 | random, n = 100000 | grid, n = 100000 |
|---|---|---|---|---|
| ADS warm push-relabel | 959 | 5.35e+05 | 7.27e+06 | 4.46e+07 |
| LEMON Preflow | 3.96e+05 (4.1e+02) | 4.32e+07 (81) | 2.31e+07 (3.2) | 1.77e+09 (40) |
| Boost push-relabel | 4.08e+06 (4.3e+03) | 4.03e+07 (75) | 1.63e+08 (22) | 1.35e+09 (30) |
| ADS warm Dinic | 449 (0.47) | 5.43e+05 (1) | 6.62e+06 (0.91) | 1.12e+07 (0.25) |

**assign** (noise A/A at most 1%)

| | random, n = 300 | random, n = 1000 |
|---|---|---|
| ADS | 7.15e+03 | 4.11e+04 |
| LEMON MinCostAssignment | 3.13e+04 (4.4) | 2.05e+05 (5) |
| LEMON NetworkSimplex | 2.23e+04 (3.1) | 1.05e+05 (2.5) |
| ADS maxWeightMatching | 6.6e+05 (92) | 7.58e+06 (1.8e+02) |
| Boost matching | 2.47e+06 (3.5e+02) | 3.37e+07 (8.2e+02) |

**reassign** (noise A/A at most 1%)

| | random, n = 300 | random, n = 1000 |
|---|---|---|
| ADS warm | 8.08e+04 | 6.4e+05 |
| LEMON MinCostAssignment | 1.13e+07 (1.4e+02) | 2.1e+08 (3.3e+02) |
| LEMON NetworkSimplex | 6.52e+06 (81) | 9.77e+07 (1.5e+02) |
| ADS scratch | 2.72e+06 (34) | 3.94e+07 (62) |

**bestfirst** (noise A/A at most 1%)

| | closed 8B, n = 100000 | closed 32B, n = 100000 | closed 8B owner, n = 100000 | closed 32B owner, n = 100000 | frontier, n = 100000 | ordered, n = 100000 | frontier pair, n = 100000 | packed 1b build, n = 1600000 | packed 1b get, n = 1600000 | packed 1b set, n = 1600000 | packed 2b build, n = 1600000 | packed 2b get, n = 1600000 | packed 2b set, n = 1600000 | packed 4b build, n = 1600000 | packed 4b get, n = 1600000 | packed 4b set, n = 1600000 | trits build, n = 1600000 | trits get, n = 1600000 | trits set, n = 1600000 | closed 8B, n = 1000000 | closed 32B, n = 1000000 | closed 8B owner, n = 1000000 | closed 32B owner, n = 1000000 | frontier, n = 1000000 | ordered, n = 1000000 | frontier pair, n = 1000000 | packed 1b build, n = 16000000 | packed 1b get, n = 16000000 | packed 1b set, n = 16000000 | packed 2b build, n = 16000000 | packed 2b get, n = 16000000 | packed 2b set, n = 16000000 | packed 4b build, n = 16000000 | packed 4b get, n = 16000000 | packed 4b set, n = 16000000 | trits build, n = 16000000 | trits get, n = 16000000 | trits set, n = 16000000 | closed 8B, n = 10000000 | closed 32B, n = 10000000 | closed 8B owner, n = 10000000 | closed 32B owner, n = 10000000 | frontier, n = 10000000 | ordered, n = 10000000 | frontier pair, n = 10000000 | packed 1b build, n = 160000000 | packed 1b get, n = 160000000 | packed 1b set, n = 160000000 | packed 2b build, n = 160000000 | packed 2b get, n = 160000000 | packed 2b set, n = 160000000 | packed 4b build, n = 160000000 | packed 4b get, n = 160000000 | packed 4b set, n = 160000000 | trits build, n = 160000000 | trits get, n = 160000000 | trits set, n = 160000000 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| ADS::PointerTable | 24 | 17.5 | 16.9 | 17.6 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 40.7 | 48.2 | 40.7 | 48.1 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 60.6 | 65 | 60.5 | 65 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |
| ADS::PointerTable presized huge | 10.5 (0.44) | 11.8 (0.68) | 10.6 (0.62) | 11.4 (0.65) |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 34.6 (0.85) | 42.9 (0.89) | 35.1 (0.86) | 42.9 (0.89) |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 52.8 (0.87) | 58.7 (0.9) | 52.8 (0.87) | 58.7 (0.9) |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |
| boost::unordered_flat_set | 11.5 (0.48) | 12.9 (0.74) | 16.3 (0.96) | 19.1 (1.1) |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 28.7 (0.71) | 42.3 (0.88) | 34.1 (0.84) | 49.9 (1) |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 59.2 (0.98) | 70.9 (1.1) | 70.1 (1.2) | 84 (1.3) |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |
| std::unordered_set | 28.6 (1.2) | 29.4 (1.7) | 27.7 (1.6) | 29.6 (1.7) |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 72 (1.8) | 82.3 (1.7) | 72.2 (1.8) | 81.8 (1.7) |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 128 (2.1) | 136 (2.1) | 128 (2.1) | 137 (2.1) |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |
| ADS::IndexedDaryHeap |  |  |  |  | 30.8 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 43.7 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 109 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |
| ADS::PairingHeap |  |  |  |  | 41.9 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 98.2 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 227 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |
| boost::heap::d_ary_heap d=4 |  |  |  |  | 61.9 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 166 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 347 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |
| boost::heap::pairing_heap |  |  |  |  | 89 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 191 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 359 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |
| std::set |  |  |  |  | 156 | 516 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 377 | 857 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 846 | 1.39e+03 |  |  |  |  |  |  |  |  |  |  |  |  |  |
| ADS::IndexedHeapPair |  |  |  |  |  |  | 44.4 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 73.1 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 164 |  |  |  |  |  |  |  |  |  |  |  |  |
| boost::heap::d_ary_heap d=4 x2 |  |  |  |  |  |  | 133 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 395 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 734 |  |  |  |  |  |  |  |  |  |  |  |  |
| std::set x2 |  |  |  |  |  |  | 403 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 1.15e+03 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 2.18e+03 |  |  |  |  |  |  |  |  |  |  |  |  |
| ADS::BTreeMap |  |  |  |  |  | 307 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 405 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 589 |  |  |  |  |  |  |  |  |  |  |  |  |  |
| ADS::PackedArray |  |  |  |  |  |  |  | 0.294 | 0.515 | 0.84 | 0.316 | 0.563 | 1.04 | 0.253 | 0.642 | 1.25 |  |  |  |  |  |  |  |  |  |  | 0.294 | 0.706 | 1.34 | 0.316 | 0.818 | 1.86 | 0.254 | 0.935 | 1.87 |  |  |  |  |  |  |  |  |  |  | 0.294 | 1.84 | 3.31 | 0.317 | 3.46 | 7.45 | 0.255 | 4.54 | 8.87 |  |  |  |
| ADS::PackedArray saturated |  |  |  |  |  |  |  | 0.295 | 0.514 | 0.84 | 0.317 | 0.563 | 1.05 | 0.254 | 0.64 | 1.25 |  |  |  |  |  |  |  |  |  |  | 0.294 | 0.715 | 1.34 | 0.317 | 0.815 | 1.87 | 0.254 | 0.934 | 1.86 |  |  |  |  |  |  |  |  |  |  | 0.294 | 1.87 | 3.18 | 0.317 | 3.42 | 7.43 | 0.255 | 4.5 | 8.81 |  |  |  |
| std::vector<uint8_t> |  |  |  |  |  |  |  | 0.221 | 0.728 | 0.717 | 0.221 | 0.724 | 0.716 | 0.221 | 0.85 | 0.719 | 1.56 | 0.724 | 0.716 |  |  |  |  |  |  |  | 0.22 | 1.45 | 1.19 | 0.22 | 1.46 | 1.2 | 0.22 | 1.57 | 1.2 | 1.56 | 1.46 | 1.19 |  |  |  |  |  |  |  | 0.222 | 5.29 | 5.14 | 0.222 | 5.29 | 5.15 | 0.223 | 5.12 | 5.16 | 1.56 | 5.29 | 5.15 |
| std::vector<bool> |  |  |  |  |  |  |  | 5.54 | 0.68 | 3.88 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 5.55 | 1.36 | 4.02 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 5.56 | 2.63 | 4.78 |  |  |  |  |  |  |  |  |  |
| boost::dynamic_bitset |  |  |  |  |  |  |  | 5.19 | 0.68 | 3.89 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 5.19 | 1.37 | 4 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 5.17 | 2.64 | 4.67 |  |  |  |  |  |  |  |  |  |
| ADS::TritArray |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 1.6 | 0.979 | 1.71 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 1.6 | 1.57 | 2.6 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 1.61 | 6.29 | 8.45 |
| ADS::PackedArray 2b |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 1.53 | 0.577 | 1.11 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 1.53 | 0.848 | 1.85 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 1.54 | 3.57 | 7.47 |

**parallel sort uint64 t1** (noise A/A at most 36%)

| | random, n = 1000000 | sorted, n = 1000000 | reversed, n = 1000000 | few, n = 1000000 | organ, n = 1000000 | runs16, n = 1000000 | random, n = 10000000 | sorted, n = 10000000 | reversed, n = 10000000 | few, n = 10000000 | organ, n = 10000000 | runs16, n = 10000000 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| tbb::parallel_sort | 60.4 | 0.441 | 8.05 | 23.6 | 25.2 | 30.2 | 69.3 | 0.434 | 9.03 | 24.1 | 32.8 | 31.8 |
| ADS::sort pool | 5.87 (0.097) | 0.126 (0.28) | 0.155 (0.019) | 0.792 (0.034) | 0.77 (0.03) | 2.62 (0.087) | 7.05 (0.1) | 0.224 (0.52) | 0.264 (0.029) | 1.03 (0.043) | 3.03 (0.093) | 4.81 (0.15) |
| ADS::sort FastFlow | 5.87 (0.097) | 0.124 (0.28) | 0.159 (0.02) | 0.788 (0.033) | 0.773 (0.031) | 2.62 (0.087) | 7.03 (0.1) | 0.223 (0.51) | 0.25 (0.028) | 1.03 (0.043) | 3.01 (0.092) | 4.83 (0.15) |
| ADS::sort OpenMP | 6.04 (0.1) | 0.141 (0.32) | 0.208 (0.026) | 0.816 (0.035) | 0.778 (0.031) | 2.62 (0.087) | 6.99 (0.1) | 0.223 (0.51) | 0.251 (0.028) | 1.01 (0.042) | 3.02 (0.092) | 4.82 (0.15) |
| ADS::sort TBB | 5.88 (0.097) | 0.126 (0.29) | 0.154 (0.019) | 0.785 (0.033) | 0.774 (0.031) | 2.62 (0.087) | 6.95 (0.1) | 0.224 (0.52) | 0.264 (0.029) | 1.03 (0.043) | 3.03 (0.093) | 4.84 (0.15) |
| ADS::learnedSort pool | 5.86 (0.097) | 0.126 (0.29) | 0.158 (0.02) | 0.791 (0.034) | 0.772 (0.031) | 2.62 (0.087) | 7.06 (0.1) | 0.223 (0.51) | 0.263 (0.029) | 1.03 (0.043) | 3.03 (0.093) | 4.83 (0.15) |
| ADS::sort (sequential) | 5.86 (0.097) | 0.137 (0.31) | 0.206 (0.026) | 0.815 (0.035) | 0.776 (0.031) | 2.62 (0.087) | 7 (0.1) | 0.223 (0.51) | 0.264 (0.029) | 1.03 (0.043) | 3.03 (0.093) | 4.85 (0.15) |
| std::sort(par) | 67.2 (1.1) | 3.89 (8.8) | 6.6 (0.82) | 25.7 (1.1) | 6.06 (0.24) | 8.24 (0.27) | 86.2 (1.2) | 4.72 (11) | 14.8 (1.6) | 34.1 (1.4) | 12.3 (0.38) | 13.3 (0.42) |
| __gnu_parallel::sort | 56.2 (0.93) | 8.07 (18) | 5.5 (0.68) | 19 (0.81) | 43.1 (1.7) | 29 (0.96) | 65.2 (0.94) | 10.2 (23) | 6.75 (0.75) | 20.1 (0.84) | 54.2 (1.7) | 30.3 (0.95) |
| ips4o::parallel::sort | 21.1 (0.35) | 0.548 (1.2) | 0.412 (0.051) | 3.52 (0.15) | 17.7 (0.7) | 21.2 (0.7) | 23.5 (0.34) | 0.548 (1.3) | 0.542 (0.06) | 4.11 (0.17) | 20.2 (0.62) | 23.4 (0.74) |
| ips2ra::parallel::sort | 12.6 (0.21) | 5.2 (12) | 5.68 (0.71) | 1.91 (0.081) | 6.49 (0.26) | 8.05 (0.27) | 19.6 (0.28) | 5.57 (13) | 6.2 (0.69) | 2.73 (0.11) | 7.35 (0.22) | 9.15 (0.29) |
| ff_DC mergesort (ADS leaves) | 16.6 (0.27) | 5.1 (12) | 4.98 (0.62) | 6.02 (0.26) | 5.12 (0.2) | 6.75 (0.22) | 18.8 (0.27) | 6.77 (16) | 6.79 (0.75) | 7.56 (0.31) | 6.79 (0.21) | 8.26 (0.26) |
| parlay::sort_inplace | 61.9 (1) | 33.5 (76) | 36.4 (4.5) | 11.2 (0.47) | 41.5 (1.6) | 47.4 (1.6) | 63.4 (0.92) | 31.9 (73) | 35.4 (3.9) | 11.9 (0.49) | 39.9 (1.2) | 45.7 (1.4) |
| parlay::integer_sort_inplace | 15.2 (0.25) | 6.36 (14) | 6.28 (0.78) | 3.31 (0.14) | 6.49 (0.26) | 6.86 (0.23) | 15.1 (0.22) | 8.81 (20) | 8.53 (0.94) | 3.57 (0.15) | 9.58 (0.29) | 8.9 (0.28) |

**parallel sort double t1** (noise A/A at most 38%)

| | random, n = 1000000 | sorted, n = 1000000 | reversed, n = 1000000 | few, n = 1000000 | organ, n = 1000000 | runs16, n = 1000000 | random, n = 10000000 | sorted, n = 10000000 | reversed, n = 10000000 | few, n = 10000000 | organ, n = 10000000 | runs16, n = 10000000 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| tbb::parallel_sort | 83.9 | 0.574 | 8.68 | 30 | 31.4 | 41.7 | 97.8 | 0.589 | 9.73 | 30.8 | 41.5 | 43.6 |
| ADS::sort pool | 6.03 (0.072) | 0.142 (0.25) | 0.201 (0.023) | 1.2 (0.04) | 0.758 (0.024) | 2.89 (0.069) | 7.2 (0.074) | 0.223 (0.38) | 0.263 (0.027) | 1.4 (0.046) | 3.01 (0.072) | 5.1 (0.12) |
| ADS::sort FastFlow | 6.05 (0.072) | 0.13 (0.23) | 0.16 (0.018) | 1.19 (0.04) | 0.751 (0.024) | 2.91 (0.07) | 7.16 (0.073) | 0.222 (0.38) | 0.251 (0.026) | 1.39 (0.045) | 3 (0.072) | 5.1 (0.12) |
| ADS::sort OpenMP | 6.01 (0.072) | 0.143 (0.25) | 0.212 (0.024) | 1.19 (0.04) | 0.758 (0.024) | 2.95 (0.071) | 7.21 (0.074) | 0.222 (0.38) | 0.251 (0.026) | 1.39 (0.045) | 3 (0.072) | 5.11 (0.12) |
| ADS::sort TBB | 6.02 (0.072) | 0.13 (0.23) | 0.158 (0.018) | 1.19 (0.04) | 0.752 (0.024) | 3.12 (0.075) | 7.23 (0.074) | 0.223 (0.38) | 0.264 (0.027) | 1.39 (0.045) | 3.01 (0.072) | 5.09 (0.12) |
| ADS::learnedSort pool | 6.06 (0.072) | 0.142 (0.25) | 0.203 (0.023) | 1.19 (0.04) | 0.758 (0.024) | 2.91 (0.07) | 7.22 (0.074) | 0.221 (0.38) | 0.263 (0.027) | 1.38 (0.045) | 3.01 (0.072) | 5.11 (0.12) |
| ADS::sort (sequential) | 6.03 (0.072) | 0.141 (0.25) | 0.209 (0.024) | 1.2 (0.04) | 0.756 (0.024) | 2.92 (0.07) | 7.26 (0.074) | 0.222 (0.38) | 0.264 (0.027) | 1.4 (0.046) | 3.01 (0.072) | 5.1 (0.12) |
| std::sort(par) | 95.1 (1.1) | 3.81 (6.6) | 7.33 (0.84) | 33 (1.1) | 6.35 (0.2) | 8.04 (0.19) | 118 (1.2) | 4.28 (7.3) | 15.2 (1.6) | 41.6 (1.4) | 12.2 (0.29) | 12.6 (0.29) |
| __gnu_parallel::sort | 82.9 (0.99) | 8.02 (14) | 6.18 (0.71) | 27.3 (0.91) | 55 (1.7) | 40.3 (0.97) | 96.6 (0.99) | 9.68 (16) | 7.29 (0.75) | 28.5 (0.93) | 68.3 (1.6) | 41.8 (0.96) |
| ips4o::parallel::sort | 27.6 (0.33) | 0.325 (0.57) | 0.41 (0.047) | 4.58 (0.15) | 22 (0.7) | 27.6 (0.66) | 30.4 (0.31) | 0.331 (0.56) | 0.522 (0.054) | 5.12 (0.17) | 24.8 (0.6) | 30.3 (0.7) |
| ff_DC mergesort (ADS leaves) | 16.2 (0.19) | 2.15 (3.7) | 2.1 (0.24) | 3.55 (0.12) | 2.24 (0.071) | 3.93 (0.094) | 21.5 (0.22) | 6.76 (11) | 6.78 (0.7) | 8.01 (0.26) | 6.8 (0.16) | 8.44 (0.19) |
| parlay::sort_inplace | 84.9 (1) | 37.5 (65) | 40.7 (4.7) | 11.9 (0.4) | 49.7 (1.6) | 59.5 (1.4) | 85.1 (0.87) | 34.7 (59) | 38.8 (4) | 12.4 (0.4) | 45.9 (1.1) | 56.4 (1.3) |

**parallel sort string t1** (noise A/A at most 4%)

| | random, n = 100000 | sorted, n = 100000 | reversed, n = 100000 | few, n = 100000 | organ, n = 100000 | runs16, n = 100000 | random, n = 1000000 | sorted, n = 1000000 | reversed, n = 1000000 | few, n = 1000000 | organ, n = 1000000 | runs16, n = 1000000 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| tbb::parallel_sort | 164 | 148 | 152 | 101 | 148 | 152 | 222 | 209 | 209 | 138 | 207 | 216 |
| ADS::sort pool | 16.9 (0.1) | 16.9 (0.11) | 16.7 (0.11) | 11.8 (0.12) | 21.3 (0.14) | 16.7 (0.11) | 33.9 (0.15) | 40.3 (0.19) | 24.8 (0.12) | 23.2 (0.17) | 42.9 (0.21) | 29.8 (0.14) |
| ADS::sort FastFlow | 16.9 (0.1) | 16.6 (0.11) | 16.8 (0.11) | 11.8 (0.12) | 21.1 (0.14) | 16.8 (0.11) | 33.9 (0.15) | 40.2 (0.19) | 24.8 (0.12) | 23.2 (0.17) | 45.3 (0.22) | 29.4 (0.14) |
| ADS::sort OpenMP | 16.9 (0.1) | 16.8 (0.11) | 16.8 (0.11) | 11.8 (0.12) | 20.9 (0.14) | 16.8 (0.11) | 33.9 (0.15) | 40 (0.19) | 25 (0.12) | 23.2 (0.17) | 43.4 (0.21) | 29.7 (0.14) |
| ADS::sort TBB | 17 (0.1) | 16.6 (0.11) | 16.9 (0.11) | 11.9 (0.12) | 21 (0.14) | 16.7 (0.11) | 33.8 (0.15) | 40.2 (0.19) | 24.7 (0.12) | 23.3 (0.17) | 44.6 (0.22) | 29.6 (0.14) |
| ADS::sort (sequential) | 17.1 (0.1) | 16.9 (0.11) | 16.7 (0.11) | 11.9 (0.12) | 21.1 (0.14) | 17 (0.11) | 33.5 (0.15) | 41.2 (0.2) | 25.6 (0.12) | 23.3 (0.17) | 43.4 (0.21) | 29.5 (0.14) |
| std::sort(par) | 188 (1.1) | 128 (0.87) | 129 (0.85) | 111 (1.1) | 129 (0.87) | 135 (0.89) | 289 (1.3) | 195 (0.93) | 181 (0.86) | 126 (0.91) | 195 (0.94) | 206 (0.95) |
| __gnu_parallel::sort | 164 (1) | 150 (1) | 155 (1) | 97.8 (0.97) | 159 (1.1) | 156 (1) | 247 (1.1) | 223 (1.1) | 241 (1.2) | 154 (1.1) | 234 (1.1) | 244 (1.1) |
| ips4o::parallel::sort | 113 (0.69) | 110 (0.74) | 112 (0.74) | 36.8 (0.36) | 112 (0.76) | 111 (0.73) | 149 (0.67) | 144 (0.69) | 143 (0.68) | 38.9 (0.28) | 140 (0.68) | 144 (0.67) |
| ff_DC mergesort (ADS leaves) | 128 (0.78) | 120 (0.81) | 119 (0.78) | 117 (1.2) | 120 (0.81) | 125 (0.82) | 148 (0.67) | 132 (0.63) | 134 (0.64) | 112 (0.81) | 134 (0.65) | 134 (0.62) |
| parlay::sort_inplace | 184 (1.1) | 174 (1.2) | 176 (1.2) | 78.5 (0.78) | 174 (1.2) | 178 (1.2) | 239 (1.1) | 211 (1) | 220 (1.1) | 92.3 (0.67) | 218 (1.1) | 223 (1) |

**parallel stableSort uint64 t1** (noise A/A at most 4%)

| | random, n = 1000000 | sorted, n = 1000000 | reversed, n = 1000000 | few, n = 1000000 | organ, n = 1000000 | runs16, n = 1000000 | random, n = 10000000 | sorted, n = 10000000 | reversed, n = 10000000 | few, n = 10000000 | organ, n = 10000000 | runs16, n = 10000000 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| std::stable_sort(par) | 68.8 | 4.01 | 11.1 | 30.4 | 8.47 | 8.22 | 87.2 | 4.17 | 18.6 | 37.7 | 13.8 | 12.5 |
| ff_DC mergesort (ADS leaves) | 13.5 (0.2) | 2.22 (0.55) | 2.01 (0.18) | 3.19 (0.11) | 2.24 (0.26) | 3.86 (0.47) | 18.7 (0.21) | 6.71 (1.6) | 6.7 (0.36) | 7.45 (0.2) | 6.76 (0.49) | 8.29 (0.66) |
| parlay::integer_sort_inplace | 15 (0.22) | 6.35 (1.6) | 6.29 (0.57) | 3.31 (0.11) | 6.5 (0.77) | 6.84 (0.83) | 15.1 (0.17) | 8.81 (2.1) | 8.53 (0.46) | 3.57 (0.095) | 9.58 (0.69) | 8.9 (0.71) |
| ADS::stableSort pool | 5.91 (0.086) | 0.122 (0.03) | 0.158 (0.014) | 0.783 (0.026) | 0.765 (0.09) | 2.62 (0.32) | 7.05 (0.081) | 0.223 (0.054) | 0.264 (0.014) | 1.03 (0.027) | 2.96 (0.21) | 4.77 (0.38) |
| ADS::stableSort FastFlow | 5.93 (0.086) | 0.141 (0.035) | 0.194 (0.017) | 0.813 (0.027) | 0.778 (0.092) | 2.6 (0.32) | 6.95 (0.08) | 0.223 (0.054) | 0.264 (0.014) | 1.03 (0.027) | 3.02 (0.22) | 4.84 (0.39) |
| ADS::stableSort OpenMP | 5.84 (0.085) | 0.137 (0.034) | 0.213 (0.019) | 0.817 (0.027) | 0.776 (0.092) | 2.62 (0.32) | 7 (0.08) | 0.224 (0.054) | 0.253 (0.014) | 1.02 (0.027) | 3.02 (0.22) | 4.82 (0.38) |
| ADS::stableSort TBB | 5.92 (0.086) | 0.14 (0.035) | 0.195 (0.018) | 0.813 (0.027) | 0.779 (0.092) | 2.62 (0.32) | 6.97 (0.08) | 0.223 (0.054) | 0.263 (0.014) | 1.03 (0.027) | 3.03 (0.22) | 4.83 (0.39) |
| ADS::learnedStableSort pool | 5.95 (0.086) | 0.124 (0.031) | 0.159 (0.014) | 0.786 (0.026) | 0.766 (0.09) | 2.61 (0.32) | 6.99 (0.08) | 0.223 (0.053) | 0.263 (0.014) | 1.03 (0.027) | 3.03 (0.22) | 4.83 (0.39) |
| ADS::stableSort (sequential) | 5.84 (0.085) | 0.138 (0.034) | 0.215 (0.019) | 0.815 (0.027) | 0.776 (0.092) | 2.62 (0.32) | 7.02 (0.081) | 0.223 (0.053) | 0.252 (0.014) | 1.02 (0.027) | 3.03 (0.22) | 4.82 (0.38) |
| __gnu_parallel::stable_sort | 65.7 (0.95) | 8.42 (2.1) | 10.9 (0.98) | 28 (0.92) | 9.75 (1.2) | 9.3 (1.1) | 80.2 (0.92) | 13.2 (3.2) | 17.4 (0.94) | 33.3 (0.88) | 15.5 (1.1) | 13.8 (1.1) |
| parlay::stable_sort_inplace | 83.9 (1.2) | 20.9 (5.2) | 33.4 (3) | 40.8 (1.3) | 28 (3.3) | 23.9 (2.9) | 101 (1.2) | 23.8 (5.7) | 39 (2.1) | 43.6 (1.2) | 32.3 (2.3) | 27 (2.2) |

**parallel stableSort double t1** (noise A/A at most 2%)

| | random, n = 1000000 | sorted, n = 1000000 | reversed, n = 1000000 | few, n = 1000000 | organ, n = 1000000 | runs16, n = 1000000 | random, n = 10000000 | sorted, n = 10000000 | reversed, n = 10000000 | few, n = 10000000 | organ, n = 10000000 | runs16, n = 10000000 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| std::stable_sort(par) | 93 | 4.95 | 11.6 | 37 | 9.06 | 9.13 | 116 | 4.77 | 18.9 | 44.4 | 14.4 | 13.2 |
| ff_DC mergesort (ADS leaves) | 16.1 (0.17) | 2.11 (0.43) | 2.07 (0.18) | 3.48 (0.094) | 2.2 (0.24) | 3.81 (0.42) | 21.5 (0.19) | 6.75 (1.4) | 6.76 (0.36) | 8.01 (0.18) | 6.81 (0.47) | 8.43 (0.64) |
| ADS::stableSort pool | 6.08 (0.065) | 0.127 (0.026) | 0.161 (0.014) | 1.3 (0.035) | 0.748 (0.083) | 3 (0.33) | 7.4 (0.064) | 0.222 (0.047) | 0.253 (0.013) | 1.59 (0.036) | 2.99 (0.21) | 5.11 (0.39) |
| ADS::stableSort FastFlow | 6.14 (0.066) | 0.145 (0.029) | 0.197 (0.017) | 1.28 (0.035) | 0.757 (0.084) | 2.88 (0.32) | 7.42 (0.064) | 0.223 (0.047) | 0.264 (0.014) | 1.59 (0.036) | 3 (0.21) | 5.12 (0.39) |
| ADS::stableSort OpenMP | 6.12 (0.066) | 0.141 (0.029) | 0.217 (0.019) | 1.28 (0.035) | 0.755 (0.083) | 2.91 (0.32) | 7.44 (0.064) | 0.223 (0.047) | 0.254 (0.013) | 1.58 (0.036) | 3 (0.21) | 5.1 (0.39) |
| ADS::stableSort TBB | 6.15 (0.066) | 0.144 (0.029) | 0.197 (0.017) | 1.27 (0.034) | 0.758 (0.084) | 2.91 (0.32) | 7.38 (0.064) | 0.223 (0.047) | 0.265 (0.014) | 1.59 (0.036) | 3.01 (0.21) | 5.11 (0.39) |
| ADS::learnedStableSort pool | 6.13 (0.066) | 0.127 (0.026) | 0.161 (0.014) | 1.25 (0.034) | 0.744 (0.082) | 2.9 (0.32) | 7.48 (0.065) | 0.222 (0.047) | 0.264 (0.014) | 1.61 (0.036) | 3.01 (0.21) | 5.11 (0.39) |
| ADS::stableSort (sequential) | 6.12 (0.066) | 0.142 (0.029) | 0.219 (0.019) | 1.29 (0.035) | 0.757 (0.084) | 2.92 (0.32) | 7.43 (0.064) | 0.222 (0.047) | 0.252 (0.013) | 1.6 (0.036) | 3.01 (0.21) | 5.1 (0.39) |
| __gnu_parallel::stable_sort | 88.2 (0.95) | 10.3 (2.1) | 11.5 (0.99) | 37 (1) | 11.5 (1.3) | 11.6 (1.3) | 105 (0.91) | 15.1 (3.2) | 18.6 (0.98) | 41.9 (0.94) | 17.1 (1.2) | 15.9 (1.2) |
| parlay::stable_sort_inplace | 114 (1.2) | 20.7 (4.2) | 37.4 (3.2) | 59.6 (1.6) | 30.2 (3.3) | 24.5 (2.7) | 137 (1.2) | 24.3 (5.1) | 45.8 (2.4) | 66.2 (1.5) | 35.7 (2.5) | 27.4 (2.1) |

**parallel stableSort string t1** (noise A/A at most 13%)

| | random, n = 100000 | sorted, n = 100000 | reversed, n = 100000 | few, n = 100000 | organ, n = 100000 | runs16, n = 100000 | random, n = 1000000 | sorted, n = 1000000 | reversed, n = 1000000 | few, n = 1000000 | organ, n = 1000000 | runs16, n = 1000000 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| std::stable_sort(par) | 187 | 95.4 | 96.5 | 115 | 95.9 | 107 | 291 | 149 | 165 | 131 | 159 | 177 |
| ff_DC mergesort (ADS leaves) | 129 (0.69) | 118 (1.2) | 118 (1.2) | 116 (1) | 119 (1.2) | 125 (1.2) | 147 (0.51) | 132 (0.89) | 133 (0.81) | 114 (0.87) | 133 (0.84) | 134 (0.76) |
| ADS::stableSort pool | 16.9 (0.09) | 16.8 (0.18) | 16.8 (0.17) | 11.9 (0.1) | 21.1 (0.22) | 16.8 (0.16) | 33.7 (0.12) | 25.8 (0.17) | 25 (0.15) | 23.4 (0.18) | 45.1 (0.28) | 29.5 (0.17) |
| ADS::stableSort FastFlow | 16.9 (0.091) | 16.6 (0.17) | 16.8 (0.17) | 11.9 (0.1) | 21.3 (0.22) | 16.8 (0.16) | 33.7 (0.12) | 25.4 (0.17) | 24.8 (0.15) | 23.4 (0.18) | 44.9 (0.28) | 29.5 (0.17) |
| ADS::stableSort OpenMP | 16.9 (0.091) | 16.9 (0.18) | 16.9 (0.17) | 11.9 (0.1) | 20.9 (0.22) | 16.8 (0.16) | 33.8 (0.12) | 25 (0.17) | 25.6 (0.16) | 23.3 (0.18) | 43.1 (0.27) | 29.2 (0.17) |
| ADS::stableSort TBB | 17 (0.091) | 16.8 (0.18) | 16.8 (0.17) | 11.8 (0.1) | 21.2 (0.22) | 16.8 (0.16) | 33.6 (0.12) | 25.3 (0.17) | 24.8 (0.15) | 23.2 (0.18) | 44.8 (0.28) | 29.4 (0.17) |
| ADS::stableSort (sequential) | 16.9 (0.091) | 16.7 (0.18) | 16.7 (0.17) | 11.9 (0.1) | 20.9 (0.22) | 16.7 (0.16) | 33.7 (0.12) | 24.8 (0.17) | 25.4 (0.15) | 23.4 (0.18) | 46.2 (0.29) | 29.4 (0.17) |
| __gnu_parallel::stable_sort | 177 (0.95) | 73.6 (0.77) | 77.6 (0.8) | 103 (0.9) | 75.4 (0.79) | 87.1 (0.82) | 315 (1.1) | 176 (1.2) | 165 (1) | 222 (1.7) | 154 (0.97) | 187 (1.1) |
| parlay::stable_sort_inplace | 202 (1.1) | 115 (1.2) | 127 (1.3) | 125 (1.1) | 121 (1.3) | 129 (1.2) | 309 (1.1) | 177 (1.2) | 196 (1.2) | 136 (1) | 179 (1.1) | 197 (1.1) |

**parallel reduce t1** (noise A/A at most 1%)

| | uint64, n = 1000000 | uint64, n = 10000000 |
|---|---|---|
| tbb::parallel_reduce | 0.101 | 0.209 |
| ADS::parallelReduce pool | 0.0871 (0.86) | 0.209 (1) |
| ADS::parallelReduce FastFlow | 0.0873 (0.86) | 0.209 (1) |
| ADS::parallelReduce OpenMP | 0.0872 (0.86) | 0.209 (1) |
| ADS::parallelReduce TBB | 0.0874 (0.86) | 0.209 (1) |
| std::reduce(par) | 0.155 (1.5) | 0.219 (1.1) |
| omp reduction | 0.0874 (0.86) | 0.207 (0.99) |
| parlay::reduce | 0.0985 (0.97) | 0.208 (1) |
| ff::ParallelForReduce | 0.0866 (0.85) | 0.205 (0.98) |

**parallel scan t1** (noise A/A at most 2%)

| | uint64, n = 1000000 | uint64, n = 10000000 |
|---|---|---|
| tbb::parallel_scan | 0.42 | 0.418 |
| ADS::parallelInclusiveScan pool | 0.547 (1.3) | 0.548 (1.3) |
| ADS::parallelInclusiveScan FastFlow | 0.548 (1.3) | 0.548 (1.3) |
| ADS::parallelInclusiveScan OpenMP | 0.411 (0.98) | 0.416 (1) |
| ADS::parallelInclusiveScan TBB | 0.42 (1) | 0.422 (1) |
| std::inclusive_scan(par) | 0.317 (0.76) | 0.323 (0.77) |
| omp scan | 0.628 (1.5) | 0.753 (1.8) |
| parlay::scan_inclusive_inplace | 0.45 (1.1) | 0.569 (1.4) |

**parallel map t1** (noise A/A at most 0%)

| | uint64, n = 1000000 | uint64, n = 10000000 |
|---|---|---|
| tbb::parallel_for | 0.195 | 0.316 |
| ADS::parallelForBlocks pool | 0.134 (0.69) | 0.272 (0.86) |
| ADS::parallelForBlocks FastFlow | 0.134 (0.69) | 0.258 (0.82) |
| ADS::parallelForBlocks OpenMP | 0.134 (0.69) | 0.258 (0.82) |
| ADS::parallelForBlocks TBB | 0.134 (0.69) | 0.257 (0.82) |
| std::for_each(par) | 0.147 (0.76) | 0.265 (0.84) |
| omp for | 0.144 (0.74) | 0.266 (0.84) |
| parlay::parallel_for | 0.88 (4.5) | 0.89 (2.8) |
| ff::ParallelFor | 0.75 (3.9) | 0.753 (2.4) |

**parallel merge t1** (noise A/A at most 0%)

| | k4, n = 1000000 | k64, n = 1000000 | k4, n = 10000000 | k64, n = 10000000 |
|---|---|---|---|---|
| __gnu_parallel::stable_multiway_merge | 5.22 | 33.3 | 5.22 | 32.9 |
| ADS::multiwayMerge pool | 4.66 (0.89) | 14.3 (0.43) | 4.69 (0.9) | 14.4 (0.44) |
| ADS::multiwayMerge FastFlow | 4.66 (0.89) | 14.3 (0.43) | 4.69 (0.9) | 14.4 (0.44) |
| ADS::multiwayMerge OpenMP | 4.66 (0.89) | 14.3 (0.43) | 4.69 (0.9) | 14.3 (0.44) |
| ADS::multiwayMerge TBB | 4.66 (0.89) | 14.3 (0.43) | 4.69 (0.9) | 14.4 (0.44) |
| ADS::multiwayMerge (sequential) | 4.66 (0.89) | 14.3 (0.43) | 4.69 (0.9) | 14.3 (0.44) |
| tlx::stable_parallel_multiway_merge | 5.28 (1) | 30.3 (0.91) | 5.28 (1) | 30.2 (0.92) |

**parallel spmv t1** (noise A/A at most 4%)

| | uniform, n = 799972 | powerlaw, n = 1131591 | uniform, n = 7999971 | powerlaw, n = 11315130 |
|---|---|---|---|---|
| tbb::parallel_for rows | 0.873 | 1.27 | 1.6 | 1.9 |
| Eigen::SparseMatrix | 1.11 (1.3) | 1.52 (1.2) | 1.99 (1.2) | 2.23 (1.2) |
| ADS::CsrMatrix pool | 0.743 (0.85) | 1.11 (0.87) | 1.39 (0.87) | 1.62 (0.85) |
| ADS::CsrMatrix FastFlow | 0.784 (0.9) | 1.11 (0.87) | 1.39 (0.87) | 1.62 (0.85) |
| ADS::CsrMatrix OpenMP | 0.756 (0.87) | 1.11 (0.87) | 1.39 (0.87) | 1.62 (0.85) |
| ADS::CsrMatrix TBB | 0.74 (0.85) | 1.11 (0.87) | 1.38 (0.86) | 1.61 (0.85) |
| ADS::SellMatrix pool | 0.731 (0.84) | 0.89 (0.7) | 1.45 (0.91) | 1.71 (0.9) |
| ADS::SellMatrix FastFlow | 0.73 (0.84) | 0.89 (0.7) | 1.43 (0.89) | 1.69 (0.89) |
| ADS::SellMatrix OpenMP | 0.731 (0.84) | 0.891 (0.7) | 1.45 (0.91) | 1.69 (0.89) |
| ADS::SellMatrix TBB | 0.731 (0.84) | 0.893 (0.7) | 1.46 (0.91) | 1.69 (0.89) |
| ADS::CsrMatrix (sequential) | 0.718 (0.82) | 1.1 (0.87) | 1.37 (0.86) | 1.72 (0.91) |
| ADS::SellMatrix (sequential) | 0.722 (0.83) | 0.88 (0.69) | 1.45 (0.91) | 1.6 (0.84) |
| omp for rows | 0.874 (1) | 1.15 (0.91) | 1.56 (0.97) | 1.78 (0.94) |
| parlay::parallel_for rows | 0.863 (0.99) | 1.14 (0.9) | 1.56 (0.97) | 1.73 (0.91) |

**parallel gemm t1** (noise A/A at most 1%)

| | double, n = 1073741824 | double, n = 8589934592 |
|---|---|---|
| OpenBLAS dgemm | 0.036 | 0.0361 |
| ADS::gemm pool | 0.0046 (0.13) | 0.0046 (0.13) |
| ADS::gemm FastFlow | 0.0046 (0.13) | 0.0046 (0.13) |
| ADS::gemm OpenMP | 0.0046 (0.13) | 0.0046 (0.13) |
| ADS::gemm TBB | 0.0046 (0.13) | 0.0047 (0.13) |
| ADS::gemm (sequential) | 0.0046 (0.13) | 0.0046 (0.13) |
| Eigen::Matrix | 0.0451 (1.3) | 0.045 (1.2) |

**parallel bfs t1** (noise A/A at most 4%)

| | uniform, n = 2097108 | kronecker, n = 2096224 | uniform, n = 16777176 | kronecker, n = 16775310 |
|---|---|---|---|---|
| gapbs DOBFS | 0.486 | 0.373 | 0.803 | 0.42 |
| parlay BFS_ligra | 0.982 (2) | 1.03 (2.8) | 2.59 (3.2) | 1.2 (2.9) |
| ADS::bfsDistances pool | 0.542 (1.1) | 0.373 (1) | 0.814 (1) | 0.421 (1) |
| ADS::bfsDistances FastFlow | 0.564 (1.2) | 0.415 (1.1) | 0.838 (1) | 0.459 (1.1) |
| ADS::bfsDistances OpenMP | 0.553 (1.1) | 0.389 (1) | 0.849 (1.1) | 0.441 (1.1) |
| ADS::bfsDistances TBB | 0.545 (1.1) | 0.406 (1.1) | 0.824 (1) | 0.451 (1.1) |
| ADS::bfsDistances (sequential) | 0.544 (1.1) | 0.401 (1.1) | 0.858 (1.1) | 0.459 (1.1) |

**parallel cc t1** (noise A/A at most 1%)

| | uniform, n = 2097108 | kronecker, n = 2096224 | uniform, n = 16777176 | kronecker, n = 16775310 |
|---|---|---|---|---|
| gapbs Afforest | 1.2 | 1.53 | 1.4 | 2.05 |
| gapbs ShiloachVishkin | 2.39 (2) | 4.19 (2.7) | 3.36 (2.4) | 4.7 (2.3) |
| ADS::connectedComponents pool | 0.477 (0.4) | 1.07 (0.7) | 0.666 (0.48) | 1.27 (0.62) |
| ADS::connectedComponents FastFlow | 0.477 (0.4) | 1.07 (0.7) | 0.674 (0.48) | 1.27 (0.62) |
| ADS::connectedComponents OpenMP | 0.472 (0.39) | 1.07 (0.7) | 0.662 (0.47) | 1.29 (0.63) |
| ADS::connectedComponents TBB | 0.479 (0.4) | 1.07 (0.7) | 0.673 (0.48) | 1.28 (0.62) |
| ADS::connectedComponents (sequential) | 0.463 (0.39) | 0.915 (0.6) | 0.591 (0.42) | 1.07 (0.52) |

**parallel sssp t1** (noise A/A at most 3%)

| | uniform, n = 2097108 | kronecker, n = 2096224 | grid, n = 261120 | uniform, n = 33554382 | kronecker, n = 33552010 | grid, n = 4190208 |
|---|---|---|---|---|---|---|
| ADS::deltaStepping pool | 4.57 | 3.81 | 12.2 | 11.9 | 6.19 | 28.6 |
| gapbs DeltaStep | 4.9 (1.1) | 5.18 (1.4) | 11.7 (0.96) | 15.3 (1.3) | 12.4 (2) | 25.3 (0.88) |
| parlay bucketed_dijkstra | 7.79 (1.7) | 4.92 (1.3) | 3.35e+03 (2.7e+02) | 11.8 (0.99) | 6.44 (1) | 5.9e+03 (2.1e+02) |
| ADS::deltaStepping FastFlow | 4.48 (0.98) | 3.78 (0.99) | 12.2 (1) | 11.9 (1) | 6.24 (1) | 28.6 (1) |
| ADS::deltaStepping OpenMP | 4.57 (1) | 3.79 (0.99) | 12.3 (1) | 12.1 (1) | 6.33 (1) | 28.9 (1) |
| ADS::deltaStepping TBB | 4.47 (0.98) | 3.85 (1) | 12.2 (1) | 11.9 (1) | 6.19 (1) | 28.6 (1) |
| ADS::rhoStepping pool | 17.7 (3.9) | 4.69 (1.2) | 163 (13) | 52 (4.4) | 8.78 (1.4) | 95.3 (3.3) |
| ADS::rhoStepping FastFlow | 17.5 (3.8) | 4.64 (1.2) | 162 (13) | 52 (4.4) | 9.11 (1.5) | 95.3 (3.3) |
| ADS::rhoStepping OpenMP | 17.8 (3.9) | 4.69 (1.2) | 164 (13) | 52.2 (4.4) | 8.82 (1.4) | 96 (3.4) |
| ADS::rhoStepping TBB | 17.6 (3.8) | 4.64 (1.2) | 162 (13) | 52 (4.4) | 9.19 (1.5) | 95 (3.3) |
| ADS::deltaStepping interleaved pool | 4.34 (0.95) | 3.67 (0.96) | 11.6 (0.95) | 11.7 (0.98) | 6.2 (1) | 26.7 (0.93) |
| ADS::deltaStepping interleaved FastFlow | 4.31 (0.94) | 3.63 (0.95) | 11.5 (0.94) | 11.5 (0.96) | 6.12 (0.99) | 26.2 (0.91) |
| ADS::deltaStepping interleaved OpenMP | 4.25 (0.93) | 3.69 (0.97) | 11.5 (0.94) | 11.5 (0.96) | 6.17 (1) | 26.3 (0.92) |
| ADS::deltaStepping interleaved TBB | 4.23 (0.93) | 3.64 (0.96) | 11.4 (0.94) | 11.4 (0.95) | 6.01 (0.97) | 26.1 (0.91) |
| ADS::rhoStepping interleaved pool | 17 (3.7) | 4.58 (1.2) | 151 (12) | 49.8 (4.2) | 8.39 (1.4) | 88.2 (3.1) |
| ADS::rhoStepping interleaved FastFlow | 17.1 (3.7) | 4.58 (1.2) | 151 (12) | 50 (4.2) | 8.6 (1.4) | 88.8 (3.1) |
| ADS::rhoStepping interleaved OpenMP | 17.8 (3.9) | 4.76 (1.2) | 154 (13) | 54.6 (4.6) | 9.72 (1.6) | 97.8 (3.4) |
| ADS::rhoStepping interleaved TBB | 17 (3.7) | 4.52 (1.2) | 155 (13) | 49.8 (4.2) | 8.59 (1.4) | 89.9 (3.1) |
| ADS::johnson (sequential) | 10.6 (2.3) | 6.68 (1.8) | 30.9 (2.5) | 29.2 (2.4) | 14.2 (2.3) | 73.6 (2.6) |

**parallel build rank/select t1** (noise A/A at most 0%)

| | 50%, n = 64000000 | 50%, n = 640000000 |
|---|---|---|
| ADS::RankSelect pool | 0.0706 | 0.128 |
| ADS::RankSelect FastFlow | 0.0705 (1) | 0.128 (1) |
| ADS::RankSelect OpenMP | 0.0707 (1) | 0.128 (1) |
| ADS::RankSelect TBB | 0.0706 (1) | 0.129 (1) |
| ADS::CompactRankSelect pool | 0.0058 (0.082) | 0.0639 (0.5) |
| ADS::CompactRankSelect FastFlow | 0.0058 (0.082) | 0.0634 (0.49) |
| ADS::CompactRankSelect OpenMP | 0.0058 (0.082) | 0.0636 (0.5) |
| ADS::CompactRankSelect TBB | 0.0058 (0.082) | 0.0631 (0.49) |
| ADS::RankSelect (sequential) | 0.0706 (1) | 0.128 (1) |
| ADS::CompactRankSelect (sequential) | 0.0058 (0.082) | 0.0624 (0.49) |
| sdsl rank_support_v5+select_support_mcl | 0.275 (3.9) | 0.339 (2.6) |

**parallel build wavelet matrix t1** (noise A/A at most 1%)

| | 8 bits, n = 1000000 | 16 bits, n = 1000000 | 32 bits, n = 1000000 | 8 bits, n = 10000000 | 16 bits, n = 10000000 | 32 bits, n = 10000000 |
|---|---|---|---|---|---|---|
| ADS::WaveletMatrix pool | 9.3 | 19.1 | 38.2 | 9.71 | 20.9 | 49.4 |
| ADS::WaveletMatrix FastFlow | 9.32 (1) | 19.1 (1) | 38.2 (1) | 9.65 (0.99) | 21 (1) | 49.2 (1) |
| ADS::WaveletMatrix OpenMP | 9.33 (1) | 19.2 (1) | 38.1 (1) | 9.63 (0.99) | 20.9 (1) | 49.3 (1) |
| ADS::WaveletMatrix TBB | 9.29 (1) | 19 (0.99) | 38.1 (1) | 9.71 (1) | 20.9 (1) | 49 (0.99) |
| ADS::WaveletMatrix narrow pool | 9.27 (1) | 19.2 (1) | 38.7 (1) | 9.5 (0.98) | 20.8 (1) | 49.6 (1) |
| ADS::WaveletMatrix narrow FastFlow | 9.24 (0.99) | 19.1 (1) | 38.6 (1) | 9.47 (0.98) | 20.8 (1) | 49.4 (1) |
| ADS::WaveletMatrix narrow OpenMP | 9.27 (1) | 19.2 (1) | 38.7 (1) | 9.56 (0.98) | 20.7 (0.99) | 49.5 (1) |
| ADS::WaveletMatrix narrow TBB | 9.22 (0.99) | 19.1 (1) | 38.8 (1) | 9.49 (0.98) | 20.7 (0.99) | 49.4 (1) |
| ADS::WaveletMatrix (sequential) | 9.34 (1) | 19.1 (1) | 38.4 (1) | 9.67 (1) | 20.9 (1) | 49.1 (1) |
| sdsl::wm_int | 93.9 (10) | 177 (9.3) | 341 (8.9) | 94.1 (9.7) | 180 (8.6) | 357 (7.2) |

**parallel build huffman wavelet tree t1** (noise A/A at most 1%)

| | 8 bits skewed, n = 1000000 | 16 bits, n = 1000000 | 8 bits skewed, n = 10000000 | 16 bits, n = 10000000 |
|---|---|---|---|---|
| ADS::HuffmanWaveletTree pool | 18.7 | 113 | 18.8 | 108 |
| ADS::HuffmanWaveletTree FastFlow | 18.8 (1) | 113 (1) | 18.7 (1) | 109 (1) |
| ADS::HuffmanWaveletTree OpenMP | 18.7 (1) | 111 (0.99) | 18.7 (1) | 106 (0.98) |
| ADS::HuffmanWaveletTree TBB | 18.8 (1) | 111 (0.99) | 18.8 (1) | 109 (1) |
| ADS::HuffmanWaveletTree (sequential) | 18.8 (1) | 113 (1) | 18.8 (1) | 107 (0.99) |
| sdsl::wt_huff_int | 22.7 (1.2) | 150 (1.3) | 23.4 (1.2) | 141 (1.3) |

**parallel lcp t1** (noise A/A at most 0%)

| | dna, n = 1000000 | words, n = 1000000 | dna, n = 4000000 | words, n = 4000000 |
|---|---|---|---|---|
| ADS::lcpArrayPhi pool | 9.16 | 7.81 | 10.5 | 9.05 |
| ADS::lcpArrayPhi FastFlow | 9.17 (1) | 7.78 (1) | 10.4 (1) | 9.33 (1) |
| ADS::lcpArrayPhi OpenMP | 9.17 (1) | 7.76 (0.99) | 10.5 (1) | 9.07 (1) |
| ADS::lcpArrayPhi TBB | 9.15 (1) | 7.76 (0.99) | 10.5 (1) | 9.24 (1) |
| ADS::lcpArrayPhi (sequential) | 9.18 (1) | 7.76 (0.99) | 10.5 (1) | 9.02 (1) |
| parlay lcp | 15.2 (1.7) | 14.9 (1.9) | 18.2 (1.7) | 17.6 (2) |

**parallel hash insert t1** (noise A/A at most 2%)

| | uint64, n = 1000000 | uint64, n = 4000000 |
|---|---|---|
| ADS::ConcurrentFlatTable | 39.3 | 56.9 |
| ADS::ConcurrentFlatTable (keys only) | 20.2 (0.52) | 44.3 (0.78) |
| ADS::ConcurrentCuckooTable | 38.9 (0.99) | 56 (0.98) |
| tbb::concurrent_hash_map | 58.4 (1.5) | 111 (1.9) |
| tbb::concurrent_unordered_map | 159 (4.1) | 312 (5.5) |
| libcuckoo::cuckoohash_map | 91.2 (2.3) | 166 (2.9) |
| parlay::hashtable (keys only) | 21.8 (0.55) | 32.9 (0.58) |
| growt uaGrow | 40.3 (1) | 58.5 (1) |
| growt usGrow | 44.7 (1.1) | 74 (1.3) |

**parallel hash find t1** (noise A/A at most 2%)

| | uint64, n = 1000000 | uint64, n = 4000000 |
|---|---|---|
| ADS::ConcurrentFlatTable | 24.8 | 37.9 |
| ADS::ConcurrentFlatTable (keys only) | 16.7 (0.67) | 34.7 (0.92) |
| ADS::ConcurrentCuckooTable | 25.1 (1) | 39.8 (1.1) |
| tbb::concurrent_hash_map | 51.4 (2.1) | 84.3 (2.2) |
| tbb::concurrent_unordered_map | 49.6 (2) | 81.9 (2.2) |
| libcuckoo::cuckoohash_map | 36.6 (1.5) | 64.7 (1.7) |
| parlay::hashtable (keys only) | 12.2 (0.49) | 20.6 (0.54) |
| growt uaGrow | 22.4 (0.9) | 35.7 (0.94) |
| growt usGrow | 23.7 (0.96) | 39.7 (1) |

**parallel hash find absent t1** (noise A/A at most 3%)

| | uint64, n = 1000000 | uint64, n = 4000000 |
|---|---|---|
| ADS::ConcurrentFlatTable | 10.5 | 14.7 |
| ADS::ConcurrentFlatTable (keys only) | 10.2 (0.97) | 15.6 (1.1) |
| ADS::ConcurrentCuckooTable | 7.25 (0.69) | 12.7 (0.86) |
| tbb::concurrent_hash_map | 58 (5.5) | 88.5 (6) |
| tbb::concurrent_unordered_map | 70.6 (6.7) | 113 (7.7) |
| libcuckoo::cuckoohash_map | 32.4 (3.1) | 58.5 (4) |
| parlay::hashtable (keys only) | 18.6 (1.8) | 30.4 (2.1) |
| growt uaGrow | 30.8 (2.9) | 51.2 (3.5) |
| growt usGrow | 31.3 (3) | 53.6 (3.6) |

**parallel hash insert grow t1** (noise A/A at most 1%)

| | uint64, n = 1000000 | uint64, n = 4000000 |
|---|---|---|
| ADS::ConcurrentFlatTable | 69.2 | 96.2 |
| ADS::ConcurrentFlatTable (keys only) | 36.2 (0.52) | 61 (0.63) |
| ADS::ConcurrentCuckooTable | 75.2 (1.1) | 106 (1.1) |
| tbb::concurrent_hash_map | 111 (1.6) | 203 (2.1) |
| tbb::concurrent_unordered_map | 122 (1.8) | 274 (2.9) |
| libcuckoo::cuckoohash_map | 147 (2.1) | 237 (2.5) |
| growt uaGrow | 79.3 (1.1) | 106 (1.1) |
| growt usGrow | 77.5 (1.1) | 109 (1.1) |

**parallel hash find-or-insert t1** (noise A/A at most 0%)

| | uint64, n = 1000000 | uint64, n = 4000000 |
|---|---|---|
| ADS::ConcurrentFlatTable | 36.3 | 55 |
| ADS::ConcurrentFlatTable (keys only) | 21.5 (0.59) | 44 (0.8) |
| ADS::ConcurrentCuckooTable | 45.8 (1.3) | 69.2 (1.3) |
| tbb::concurrent_hash_map | 66.9 (1.8) | 116 (2.1) |
| tbb::concurrent_unordered_map | 123 (3.4) | 231 (4.2) |
| libcuckoo::cuckoohash_map | 74.3 (2) | 136 (2.5) |
| parlay::hashtable (keys only) | 18.6 (0.51) | 27.8 (0.5) |
| growt uaGrow | 40.8 (1.1) | 61.4 (1.1) |
| growt usGrow | 42.9 (1.2) | 67.5 (1.2) |

**parallel hash mixed 90/10 t1** (noise A/A at most 0%)

| | uint64, n = 1000000 | uint64, n = 4000000 |
|---|---|---|
| ADS::ConcurrentFlatTable | 22.9 | 34.8 |
| ADS::ConcurrentFlatTable (keys only) | 17.5 (0.76) | 31.7 (0.91) |
| ADS::ConcurrentCuckooTable | 22.9 (1) | 35 (1) |
| tbb::concurrent_hash_map | 56 (2.4) | 104 (3) |
| tbb::concurrent_unordered_map | 88.2 (3.9) | 168 (4.8) |
| libcuckoo::cuckoohash_map | 47.7 (2.1) | 78.1 (2.2) |
| parlay::hashtable (keys only) | 14.5 (0.63) | 21.7 (0.62) |
| growt uaGrow | 29 (1.3) | 40.9 (1.2) |
| growt usGrow | 31 (1.4) | 46 (1.3) |

**parallel closed find-or-insert t1** (noise A/A at most 3%)

| | state32, n = 1000000 | state32, n = 4000000 |
|---|---|---|
| ADS::ConcurrentFlatTable | 96.2 | 125 |
| ADS::ConcurrentCuckooTable | 136 (1.4) | 164 (1.3) |
| tbb::concurrent_hash_map | 159 (1.7) | 202 (1.6) |
| libcuckoo::cuckoohash_map | 194 (2) | 238 (1.9) |
| growt uaGrow | 162 (1.7) | 202 (1.6) |

**parallel closed find t1** (noise A/A at most 1%)

| | state32, n = 1000000 | state32, n = 4000000 |
|---|---|---|
| ADS::ConcurrentFlatTable | 57.4 | 72.5 |
| ADS::ConcurrentCuckooTable | 76.5 (1.3) | 92.8 (1.3) |
| tbb::concurrent_hash_map | 83.8 (1.5) | 105 (1.4) |
| libcuckoo::cuckoohash_map | 67 (1.2) | 86.2 (1.2) |
| growt uaGrow | 52.9 (0.92) | 69 (0.95) |

**parallel pq fill-drain t1** (noise A/A at most 1%)

| | uint64, n = 1000000 | uint64, n = 4000000 |
|---|---|---|
| ADS::MultiQueue | 159 | 212 |
| ADS::MultiQueue s=1 | 182 (1.1) | 233 (1.1) |
| ADS::MultiQueue c=4 s=64 | 149 (0.94) | 200 (0.95) |
| ADS::MultiQueue exact | 166 (1) | 216 (1) |
| tbb::concurrent_priority_queue | 170 (1.1) | 245 (1.2) |
| multiqueue (Williams et al.) | 157 (0.99) | 227 (1.1) |
| multiqueue (Williams et al.) s=1 | 159 (1) | 232 (1.1) |
| k-LSM k=256 | 206 (1.3) | 233 (1.1) |
| k-LSM k=4096 | 258 (1.6) | 286 (1.3) |

**parallel pq hold t1** (noise A/A at most 0%)

| | uint64, n = 1000000 | uint64, n = 4000000 |
|---|---|---|
| ADS::MultiQueue | 39.2 | 73.7 |
| ADS::MultiQueue s=1 | 64.3 (1.6) | 99.2 (1.3) |
| ADS::MultiQueue c=4 s=64 | 28.5 (0.73) | 60.9 (0.83) |
| ADS::MultiQueue exact | 60.5 (1.5) | 79.4 (1.1) |
| tbb::concurrent_priority_queue | 50.2 (1.3) | 54 (0.73) |
| multiqueue (Williams et al.) | 31.9 (0.81) | 64.7 (0.88) |
| multiqueue (Williams et al.) s=1 | 39.8 (1) | 73.2 (0.99) |
| k-LSM k=256 | 72.2 (1.8) | 86.9 (1.2) |
| k-LSM k=4096 | 71.7 (1.8) | 77.7 (1.1) |

**parallel pq rank error mean t1** (no A/A run: the noise is that of the other tables)

| | uint64, n = 1000000 |
|---|---|
| ADS::MultiQueue | 0 |
| ADS::MultiQueue s=1 | 0 |
| ADS::MultiQueue c=4 s=64 | 5.4 |
| ADS::MultiQueue exact | 0 |
| multiqueue (Williams et al.) | 0 |
| multiqueue (Williams et al.) s=1 | 0 |
| k-LSM k=256 | 141 |
| k-LSM k=4096 | 233 |

**parallel pq rank error max t1** (no A/A run: the noise is that of the other tables)

| | uint64, n = 1000000 |
|---|---|
| ADS::MultiQueue | 0 |
| ADS::MultiQueue s=1 | 0 |
| ADS::MultiQueue c=4 s=64 | 27 |
| ADS::MultiQueue exact | 0 |
| multiqueue (Williams et al.) | 0 |
| multiqueue (Williams et al.) s=1 | 0 |
| k-LSM k=256 | 205 |
| k-LSM k=4096 | 459 |

**parallel bnb w0 t1** (noise A/A at most 0%)

| | uint64, n = 262143 | uint64, n = 2097151 |
|---|---|---|
| ADS::StealingFrontier | 99.8 | 124 |
| ADS::MultiQueue | 112 (1.1) | 135 (1.1) |
| tbb::concurrent_priority_queue | 105 (1.1) | 128 (1) |
| ADS::StealingFrontier bounds | 142 (1.4) | 173 (1.4) |
| std::priority_queue locked, half stolen | 87.2 (0.87) | 134 (1.1) |

**parallel bnb w256 t1** (noise A/A at most 0%)

| | uint64, n = 262143 | uint64, n = 2097151 |
|---|---|---|
| ADS::StealingFrontier | 999 | 1.03e+03 |
| ADS::MultiQueue | 1.01e+03 (1) | 1.04e+03 (1) |
| tbb::concurrent_priority_queue | 990 (0.99) | 1.02e+03 (0.99) |
| ADS::StealingFrontier bounds | 1.03e+03 (1) | 1.08e+03 (1.1) |
| std::priority_queue locked, half stolen | 980 (0.98) | 1.05e+03 (1) |

**parallel bnb-dive w0 t1** (noise A/A at most 0%)

| | uint64, n = 262143 | uint64, n = 2097151 |
|---|---|---|
| ADS::StealingFrontier | 20.8 | 21.6 |
| ADS::MultiQueue | 24.4 (1.2) | 24.2 (1.1) |
| tbb::concurrent_priority_queue | 27.6 (1.3) | 27.8 (1.3) |
| ADS::StealingFrontier bounds | 40.6 (2) | 40.3 (1.9) |
| std::priority_queue locked, half stolen | 25.9 (1.2) | 26.5 (1.2) |

**parallel bnb-dive w256 t1** (noise A/A at most 0%)

| | uint64, n = 262143 | uint64, n = 2097151 |
|---|---|---|
| ADS::StealingFrontier | 914 | 914 |
| ADS::MultiQueue | 918 (1) | 918 (1) |
| tbb::concurrent_priority_queue | 917 (1) | 918 (1) |
| ADS::StealingFrontier bounds | 929 (1) | 930 (1) |
| std::priority_queue locked, half stolen | 918 (1) | 919 (1) |

**joins union t1** (no A/A run: the noise is that of the other tables)

| | m=1000000, n = 1000000 | m=10000, n = 1000000 |
|---|---|---|
| std::map | 78.9 | 4.09 |
| A/A | 79.5 (1) | 4.05 (0.99) |
| AVLTree | 39.5 (0.5) | 6.19 (1.5) |
| AVLTree pool | 39.8 (0.5) | 6.21 (1.5) |
| RedBlackTree | 48 (0.61) | 7.54 (1.8) |
| RedBlackTree pool | 47.8 (0.61) | 7.47 (1.8) |
| Treap | 47.8 (0.61) | 7.3 (1.8) |
| Treap pool | 48.1 (0.61) | 7.39 (1.8) |
| JoinAVLTree | 36.8 (0.47) | 5.9 (1.4) |
| JoinAVLTree pool | 37.4 (0.47) | 6 (1.5) |
| JoinRedBlackTree | 45.8 (0.58) | 7.75 (1.9) |
| JoinRedBlackTree pool | 46.2 (0.59) | 7.77 (1.9) |
| WeightBalancedTree | 36.6 (0.46) | 6.3 (1.5) |
| WeightBalancedTree pool | 36.7 (0.47) | 6.31 (1.5) |
| JoinTreap | 46.1 (0.58) | 7.22 (1.8) |
| JoinTreap pool | 46.4 (0.59) | 7.2 (1.8) |
| PAM AVL | 70.2 (0.89) | 9.8 (2.4) |
| PAM RB | 74.2 (0.94) | 12.5 (3.1) |
| PAM WB | 64 (0.81) | 9.71 (2.4) |
| PAM treap | 82.2 (1) | 11.7 (2.9) |

**joins intersection t1** (no A/A run: the noise is that of the other tables)

| | m=1000000, n = 1000000 | m=10000, n = 1000000 |
|---|---|---|
| std::map | 109 | 23.6 |
| A/A | 110 (1) | 23 (0.97) |
| AVLTree | 45.9 (0.42) | 30.1 (1.3) |
| AVLTree pool | 45.9 (0.42) | 30.2 (1.3) |
| RedBlackTree | 58.8 (0.54) | 33.8 (1.4) |
| RedBlackTree pool | 58.2 (0.53) | 33.6 (1.4) |
| Treap | 51.8 (0.48) | 32.3 (1.4) |
| Treap pool | 52 (0.48) | 32.4 (1.4) |
| JoinAVLTree | 42.3 (0.39) | 22.6 (0.95) |
| JoinAVLTree pool | 42.6 (0.39) | 23.1 (0.98) |
| JoinRedBlackTree | 49.5 (0.45) | 23.9 (1) |
| JoinRedBlackTree pool | 49.9 (0.46) | 24.1 (1) |
| WeightBalancedTree | 42.7 (0.39) | 22.6 (0.96) |
| WeightBalancedTree pool | 42.8 (0.39) | 22.8 (0.97) |
| JoinTreap | 49.9 (0.46) | 25 (1.1) |
| JoinTreap pool | 49.7 (0.46) | 25.8 (1.1) |
| PAM AVL | 102 (0.94) | 81.3 (3.4) |
| PAM RB | 108 (0.99) | 81.5 (3.5) |
| PAM WB | 97.8 (0.9) | 79 (3.3) |
| PAM treap | 111 (1) | 84.3 (3.6) |

**joins difference t1** (no A/A run: the noise is that of the other tables)

| | m=1000000, n = 1000000 | m=10000, n = 1000000 |
|---|---|---|
| std::map | 85.7 | 5.59 |
| A/A | 86 (1) | 5.47 (0.98) |
| AVLTree | 46.7 (0.54) | 7.03 (1.3) |
| AVLTree pool | 47 (0.55) | 7.12 (1.3) |
| RedBlackTree | 60.6 (0.71) | 8.73 (1.6) |
| RedBlackTree pool | 60.1 (0.7) | 8.68 (1.6) |
| Treap | 53.1 (0.62) | 7.9 (1.4) |
| Treap pool | 53.3 (0.62) | 7.93 (1.4) |
| JoinAVLTree | 44.8 (0.52) | 6.7 (1.2) |
| JoinAVLTree pool | 45.4 (0.53) | 6.79 (1.2) |
| JoinRedBlackTree | 53.2 (0.62) | 8.88 (1.6) |
| JoinRedBlackTree pool | 53.3 (0.62) | 8.92 (1.6) |
| WeightBalancedTree | 44 (0.51) | 7.08 (1.3) |
| WeightBalancedTree pool | 44.1 (0.51) | 7.12 (1.3) |
| JoinTreap | 51.4 (0.6) | 7.71 (1.4) |
| JoinTreap pool | 51.4 (0.6) | 7.69 (1.4) |
| PAM AVL | 95.8 (1.1) | 8.97 (1.6) |
| PAM RB | 103 (1.2) | 9.14 (1.6) |
| PAM WB | 91.8 (1.1) | 8.15 (1.5) |
| PAM treap | 105 (1.2) | 11.7 (2.1) |

**joins multi-insert t1** (no A/A run: the noise is that of the other tables)

| | m=1000000, n = 1000000 | m=10000, n = 1000000 |
|---|---|---|
| std::map | 182 | 540 |
| A/A | 184 (1) | 533 (0.99) |
| AVLTree | 98.2 (0.54) | 480 (0.89) |
| AVLTree pool | 98.9 (0.54) | 482 (0.89) |
| RedBlackTree | 144 (0.79) | 609 (1.1) |
| RedBlackTree pool | 144 (0.79) | 605 (1.1) |
| Treap | 123 (0.68) | 679 (1.3) |
| Treap pool | 124 (0.69) | 687 (1.3) |
| JoinAVLTree | 97.2 (0.54) | 466 (0.86) |
| JoinAVLTree pool | 98.2 (0.54) | 472 (0.87) |
| JoinRedBlackTree | 106 (0.58) | 517 (0.96) |
| JoinRedBlackTree pool | 106 (0.58) | 518 (0.96) |
| WeightBalancedTree | 123 (0.68) | 527 (0.98) |
| WeightBalancedTree pool | 124 (0.68) | 531 (0.98) |
| JoinTreap | 121 (0.66) | 674 (1.2) |
| JoinTreap pool | 121 (0.67) | 670 (1.2) |
| PAM AVL | 148 (0.81) | 811 (1.5) |
| PAM RB | 156 (0.86) | 796 (1.5) |
| PAM WB | 137 (0.75) | 738 (1.4) |
| PAM treap | 169 (0.93) | 1.06e+03 (2) |

**joins build t1** (no A/A run: the noise is that of the other tables)

| | m=1000000, n = 1000000 | m=10000, n = 1000000 |
|---|---|---|
| std::map | 159 | 91.5 |
| A/A | 160 (1) | 90.6 (0.99) |
| AVLTree | 31.4 (0.2) | 31.8 (0.35) |
| AVLTree pool | 32 (0.2) | 32 (0.35) |
| RedBlackTree | 31 (0.2) | 31.5 (0.34) |
| RedBlackTree pool | 31.3 (0.2) | 31.3 (0.34) |
| Treap | 42.8 (0.27) | 43 (0.47) |
| Treap pool | 43.5 (0.27) | 44.1 (0.48) |
| JoinAVLTree | 42.2 (0.27) | 43.3 (0.47) |
| JoinAVLTree pool | 44.1 (0.28) | 44.4 (0.49) |
| JoinRedBlackTree | 44.9 (0.28) | 45.7 (0.5) |
| JoinRedBlackTree pool | 45.4 (0.29) | 46.2 (0.51) |
| WeightBalancedTree | 42 (0.26) | 42.3 (0.46) |
| WeightBalancedTree pool | 42.8 (0.27) | 43.9 (0.48) |
| JoinTreap | 44.6 (0.28) | 45.6 (0.5) |
| JoinTreap pool | 44.9 (0.28) | 45.2 (0.49) |
| PAM AVL | 105 (0.66) | 105 (1.1) |
| PAM RB | 109 (0.69) | 109 (1.2) |
| PAM WB | 102 (0.65) | 103 (1.1) |
| PAM treap | 118 (0.74) | 118 (1.3) |

**joins aug-union t1** (no A/A run: the noise is that of the other tables)

| | m=1000000, n = 1000000 | m=10000, n = 1000000 |
|---|---|---|
| JoinAVLTree aug | 38.9 | 5.98 |
| JoinAVLTree aug pool | 38 (0.98) | 5.94 (0.99) |
| JoinRedBlackTree aug | 47.3 (1.2) | 7.56 (1.3) |
| JoinRedBlackTree aug pool | 48.1 (1.2) | 7.64 (1.3) |
| WeightBalancedTree aug | 39.2 (1) | 6.48 (1.1) |
| WeightBalancedTree aug pool | 39.1 (1) | 6.45 (1.1) |
| JoinTreap aug | 47.1 (1.2) | 7.03 (1.2) |
| JoinTreap aug pool | 47.2 (1.2) | 7.04 (1.2) |
| PAM AVL aug | 73.1 (1.9) | 10 (1.7) |
| PAM RB aug | 83.7 (2.2) | 14.4 (2.4) |
| PAM WB aug | 72.2 (1.9) | 10.4 (1.7) |
| PAM treap aug | 89.5 (2.3) | 12.2 (2) |

**joins aug-range t1** (no A/A run: the noise is that of the other tables)

| | m=1000000, n = 1000000 | m=10000, n = 1000000 |
|---|---|---|
| JoinAVLTree aug | 498 | 1.01e+03 |
| JoinAVLTree aug pool | 490 (0.99) | 991 (0.98) |
| JoinRedBlackTree aug | 501 (1) | 996 (0.99) |
| JoinRedBlackTree aug pool | 501 (1) | 1.01e+03 (1) |
| WeightBalancedTree aug | 495 (1) | 996 (0.99) |
| WeightBalancedTree aug pool | 497 (1) | 985 (0.98) |
| JoinTreap aug | 645 (1.3) | 1.23e+03 (1.2) |
| JoinTreap aug pool | 647 (1.3) | 1.22e+03 (1.2) |
| PAM AVL aug | 554 (1.1) | 1.05e+03 (1) |
| PAM RB aug | 557 (1.1) | 899 (0.89) |
| PAM WB aug | 539 (1.1) | 869 (0.86) |
| PAM treap aug | 765 (1.5) | 1.18e+03 (1.2) |

**greedy kruskal t1** (noise A/A at most 1%)

| | gnm8, n = 1000000 | gnm8, n = 10000000 |
|---|---|---|
| ADS pool | 211 | 300 |
| ADS pool filter | 127 (0.6) | 176 (0.59) |
| sequential | 211 (1) | 300 (1) |
| parlay | 142 (0.67) | 208 (0.69) |
| parlay filter | 90.3 (0.43) | 152 (0.51) |

**greedy forest t1** (noise A/A at most 1%)

| | gnm8, n = 1000000 | gnm8, n = 10000000 |
|---|---|---|
| ADS pool | 22.9 | 51.1 |
| sequential | 22.4 (0.98) | 49.9 (0.98) |
| parlay | 10.5 (0.46) | 31.9 (0.62) |

**greedy mis t1** (noise A/A at most 0%)

| | gnm8, n = 1000000 | gnm8, n = 10000000 |
|---|---|---|
| ADS pool | 1.01 | 1.4 |
| sequential | 1.03 (1) | 1.43 (1) |
| parlay | 3.04 (3) | 4.11 (2.9) |

**greedy matching t1** (noise A/A at most 0%)

| | gnm8, n = 1000000 | gnm8, n = 10000000 |
|---|---|---|
| ADS pool | 4.92 | 7.34 |
| sequential | 4.84 (0.98) | 7.33 (1) |
| parlay | 17 (3.5) | 31.5 (4.3) |

**runtime t1** (no A/A run: the noise is that of the other tables)

| | all-to-all b1, n = 1000000 | all-to-all b64, n = 1000000 | tree, n = 1000000 | run, n = 1 | end, n = 1 | full, n = 1000000 | stop, n = 1000000 |
|---|---|---|---|---|---|---|---|
| pool locked | 16.1 | 0.513 | 6.23 | 30 | 30 | 5.59 | 390 |
| A/A | 16.5 (1) | 0.521 (1) | 6.31 (1) | 30 (1) | 30 (1) | 12.6 (2.2) | 420 (1.1) |
| pool locked-std | 16.3 (1) | 0.555 (1.1) | 6.23 (1) | 30 (1) | 30 (1) | 5.61 (1) | 410 (1.1) |
| pool inbox | 41 (2.5) | 0.881 (1.7) | 6.28 (1) | 20 (0.67) | 30 (1) | 6.31 (1.1) | 440 (1.1) |
| pool lanes | 1.16e+03 (72) | 16.6 (32) | 6.49 (1) | 20 (0.67) | 30 (1) | 8.46 (1.5) | 410 (1.1) |
| pool mesh | 9.33 (0.58) | 1.18 (2.3) | 6.36 (1) | 30 (1) | 30 (1) | 57.6 (10) | 380 (0.97) |
| pool mesh-c64 |  |  |  |  |  | 896 (1.6e+02) |  |
| pool ff-mesh | 7.35 (0.46) | 2.63 (5.1) |  |  |  |  |  |
| omp locked | 15.6 (0.97) | 0.566 (1.1) | 6.25 (1) | 20 (0.67) | 30 (1) | 5.64 (1) | 380 (0.97) |
| omp locked-std | 16.4 (1) | 0.517 (1) | 6.22 (1) | 20 (0.67) | 30 (1) | 5.64 (1) | 380 (0.97) |
| omp inbox | 41.3 (2.6) | 0.864 (1.7) | 6.26 (1) | 30 (1) | 30 (1) | 6.29 (1.1) | 430 (1.1) |
| omp lanes | 1.16e+03 (72) | 16.2 (32) | 6.41 (1) | 30 (1) | 30 (1) | 8.47 (1.5) | 430 (1.1) |
| omp mesh | 8.61 (0.53) | 0.934 (1.8) | 6.19 (0.99) | 20 (0.67) | 30 (1) | 56.8 (10) | 420 (1.1) |
| omp mesh-c64 |  |  |  |  |  | 899 (1.6e+02) |  |
| omp ff-mesh | 8.21 (0.51) | 2.63 (5.1) |  |  |  |  |  |
| tbb locked | 18.7 (1.2) | 0.547 (1.1) | 6.22 (1) | 20 (0.67) | 30 (1) | 5.61 (1) | 450 (1.2) |
| tbb locked-std | 16.4 (1) | 0.513 (1) | 6.22 (1) | 20 (0.67) | 30 (1) | 5.66 (1) | 420 (1.1) |
| tbb inbox | 41.4 (2.6) | 0.909 (1.8) | 6.1 (0.98) | 20 (0.67) | 30 (1) | 6.31 (1.1) | 430 (1.1) |
| tbb lanes | 1.16e+03 (72) | 16.4 (32) | 6.26 (1) | 30 (1) | 40 (1.3) | 8.48 (1.5) | 440 (1.1) |
| tbb mesh | 8.88 (0.55) | 0.927 (1.8) | 6.35 (1) | 30 (1) | 30 (1) | 56.8 (10) | 430 (1.1) |
| tbb mesh-c64 |  |  |  |  |  | 909 (1.6e+02) |  |
| tbb ff-mesh | 7.33 (0.45) | 2.63 (5.1) |  |  |  |  |  |
| ff locked | 18.4 (1.1) | 0.545 (1.1) | 6.16 (0.99) | 20 (0.67) | 30 (1) | 5.58 (1) | 420 (1.1) |
| ff locked-std | 16.2 (1) | 0.518 (1) | 6.24 (1) | 30 (1) | 30 (1) | 5.72 (1) | 430 (1.1) |
| ff inbox | 41.3 (2.6) | 0.86 (1.7) | 6.27 (1) | 30 (1) | 30 (1) | 6.33 (1.1) | 400 (1) |
| ff lanes | 1.16e+03 (72) | 16.2 (32) | 6.42 (1) | 30 (1) | 30 (1) | 7.64 (1.4) | 470 (1.2) |
| ff mesh | 8.66 (0.54) | 1.07 (2.1) | 6.35 (1) | 20 (0.67) | 30 (1) | 57.1 (10) | 510 (1.3) |
| ff mesh-c64 |  |  |  |  |  | 900 (1.6e+02) |  |
| ff ff-mesh | 6.58 (0.41) | 2.69 (5.2) |  |  |  |  |  |

**parallel sort uint64 t2** (noise A/A at most 10%)

| | random, n = 1000000 | sorted, n = 1000000 | reversed, n = 1000000 | few, n = 1000000 | organ, n = 1000000 | runs16, n = 1000000 | random, n = 10000000 | sorted, n = 10000000 | reversed, n = 10000000 | few, n = 10000000 | organ, n = 10000000 | runs16, n = 10000000 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| tbb::parallel_sort | 32 | 0.226 | 4.32 | 13.6 | 13 | 15.8 | 36.5 | 0.351 | 4.99 | 13.9 | 16.6 | 16.7 |
| ADS::sort pool | 6.01 (0.19) | 0.124 (0.55) | 0.155 (0.036) | 0.796 (0.059) | 0.771 (0.059) | 2.62 (0.17) | 7.08 (0.19) | 0.223 (0.63) | 0.252 (0.051) | 1.02 (0.074) | 3.02 (0.18) | 4.84 (0.29) |
| ADS::sort FastFlow | 5.9 (0.18) | 0.123 (0.55) | 0.16 (0.037) | 0.782 (0.058) | 0.767 (0.059) | 2.62 (0.17) | 7.01 (0.19) | 0.223 (0.63) | 0.263 (0.053) | 1.03 (0.074) | 3.02 (0.18) | 4.84 (0.29) |
| ADS::sort OpenMP | 5.89 (0.18) | 0.14 (0.62) | 0.209 (0.048) | 0.815 (0.06) | 0.777 (0.06) | 2.63 (0.17) | 6.99 (0.19) | 0.223 (0.64) | 0.265 (0.053) | 1.03 (0.074) | 3.04 (0.18) | 4.85 (0.29) |
| ADS::sort TBB | 5.88 (0.18) | 0.122 (0.54) | 0.159 (0.037) | 0.785 (0.058) | 0.77 (0.059) | 2.63 (0.17) | 7.05 (0.19) | 0.224 (0.64) | 0.263 (0.053) | 1.03 (0.074) | 3.02 (0.18) | 4.83 (0.29) |
| ADS::learnedSort pool | 5.81 (0.18) | 0.125 (0.55) | 0.155 (0.036) | 0.798 (0.059) | 0.771 (0.059) | 2.62 (0.17) | 7 (0.19) | 0.224 (0.64) | 0.262 (0.053) | 1.01 (0.073) | 3.03 (0.18) | 4.85 (0.29) |
| std::sort(par) | 33.6 (1) | 1.95 (8.6) | 3.33 (0.77) | 12.8 (0.95) | 3.06 (0.24) | 4.1 (0.26) | 43.6 (1.2) | 2.35 (6.7) | 8.13 (1.6) | 17.6 (1.3) | 6.61 (0.4) | 7.08 (0.42) |
| __gnu_parallel::sort | 28.1 (0.88) | 4.03 (18) | 2.8 (0.65) | 9.87 (0.73) | 4.25 (0.33) | 14.2 (0.9) | 34.6 (0.95) | 7.81 (22) | 6.14 (1.2) | 12.9 (0.93) | 7.83 (0.47) | 17.5 (1) |
| ips4o::parallel::sort | 10.7 (0.33) | 0.272 (1.2) | 9.73 (2.3) | 1.89 (0.14) | 9.09 (0.7) | 10.7 (0.68) | 11.8 (0.32) | 0.553 (1.6) | 10.6 (2.1) | 2.16 (0.16) | 10.3 (0.62) | 11.7 (0.7) |
| ips2ra::parallel::sort | 6.5 (0.2) | 2.77 (12) | 3.29 (0.76) | 0.925 (0.068) | 3.73 (0.29) | 4.53 (0.29) | 9.99 (0.27) | 2.79 (7.9) | 3.36 (0.67) | 1.48 (0.11) | 3.86 (0.23) | 4.71 (0.28) |
| ff_DC mergesort (ADS leaves) | 20.1 (0.63) | 5.83 (26) | 5.59 (1.3) | 7.04 (0.52) | 5.81 (0.45) | 7.2 (0.46) | 22.3 (0.61) | 7.83 (22) | 7.51 (1.5) | 8.52 (0.61) | 7.56 (0.46) | 8.7 (0.52) |
| parlay::sort_inplace | 31.5 (0.98) | 17.1 (76) | 18.7 (4.3) | 5.87 (0.43) | 21.2 (1.6) | 24.2 (1.5) | 32.1 (0.88) | 16.2 (46) | 17.9 (3.6) | 6.02 (0.43) | 20.2 (1.2) | 23.1 (1.4) |
| parlay::integer_sort_inplace | 8.66 (0.27) | 3.44 (15) | 3.34 (0.77) | 1.82 (0.13) | 3.51 (0.27) | 3.65 (0.23) | 7.62 (0.21) | 4.55 (13) | 4.37 (0.88) | 2.63 (0.19) | 4.91 (0.3) | 4.53 (0.27) |

**parallel sort double t2** (noise A/A at most 3%)

| | random, n = 1000000 | sorted, n = 1000000 | reversed, n = 1000000 | few, n = 1000000 | organ, n = 1000000 | runs16, n = 1000000 | random, n = 10000000 | sorted, n = 10000000 | reversed, n = 10000000 | few, n = 10000000 | organ, n = 10000000 | runs16, n = 10000000 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| tbb::parallel_sort | 43.5 | 0.291 | 4.71 | 17.3 | 15.9 | 21.6 | 51 | 0.405 | 5.22 | 17.7 | 20.8 | 22.9 |
| ADS::sort pool | 6.05 (0.14) | 0.129 (0.44) | 0.158 (0.034) | 1.18 (0.068) | 0.751 (0.047) | 2.94 (0.14) | 7.18 (0.14) | 0.222 (0.55) | 0.252 (0.048) | 1.4 (0.079) | 3 (0.14) | 5.1 (0.22) |
| ADS::sort FastFlow | 5.99 (0.14) | 0.126 (0.43) | 0.163 (0.035) | 1.18 (0.068) | 0.749 (0.047) | 2.92 (0.13) | 7.19 (0.14) | 0.222 (0.55) | 0.254 (0.049) | 1.4 (0.079) | 3.01 (0.14) | 5.11 (0.22) |
| ADS::sort OpenMP | 6.04 (0.14) | 0.143 (0.49) | 0.214 (0.046) | 1.22 (0.07) | 0.757 (0.048) | 3.12 (0.14) | 7.17 (0.14) | 0.223 (0.55) | 0.265 (0.051) | 1.38 (0.078) | 3.02 (0.15) | 5.13 (0.22) |
| ADS::sort TBB | 6 (0.14) | 0.126 (0.43) | 0.162 (0.034) | 1.16 (0.067) | 0.747 (0.047) | 2.94 (0.14) | 7.19 (0.14) | 0.222 (0.55) | 0.252 (0.048) | 1.39 (0.079) | 3 (0.14) | 5.09 (0.22) |
| ADS::learnedSort pool | 5.98 (0.14) | 0.13 (0.45) | 0.158 (0.034) | 1.19 (0.069) | 0.752 (0.047) | 2.96 (0.14) | 7.19 (0.14) | 0.224 (0.55) | 0.263 (0.05) | 1.41 (0.08) | 3.01 (0.14) | 5.12 (0.22) |
| std::sort(par) | 47.5 (1.1) | 1.91 (6.6) | 3.67 (0.78) | 16.4 (0.95) | 3.2 (0.2) | 4.01 (0.19) | 59.5 (1.2) | 2.14 (5.3) | 8.36 (1.6) | 21.6 (1.2) | 6.59 (0.32) | 6.84 (0.3) |
| __gnu_parallel::sort | 41.6 (0.96) | 3.98 (14) | 3.07 (0.65) | 13.4 (0.77) | 4.25 (0.27) | 19.1 (0.88) | 50 (0.98) | 7.55 (19) | 6.37 (1.2) | 16.1 (0.91) | 7.55 (0.36) | 22.5 (0.98) |
| ips4o::parallel::sort | 13.9 (0.32) | 0.169 (0.58) | 11.4 (2.4) | 2.47 (0.14) | 11.2 (0.7) | 13.9 (0.64) | 15.3 (0.3) | 0.304 (0.75) | 12.5 (2.4) | 2.67 (0.15) | 12.6 (0.6) | 15.2 (0.66) |
| ff_DC mergesort (ADS leaves) | 20.7 (0.48) | 2.56 (8.8) | 2.6 (0.55) | 4.17 (0.24) | 2.75 (0.17) | 4 (0.18) | 26 (0.51) | 7.51 (19) | 7.55 (1.4) | 8.76 (0.5) | 7.53 (0.36) | 8.63 (0.38) |
| parlay::sort_inplace | 42.9 (0.99) | 19.2 (66) | 20.9 (4.4) | 6.26 (0.36) | 25.4 (1.6) | 30.2 (1.4) | 42.9 (0.84) | 17.6 (43) | 19.6 (3.8) | 6.34 (0.36) | 23.1 (1.1) | 28.4 (1.2) |

**parallel sort string t2** (noise A/A at most 3%)

| | random, n = 100000 | sorted, n = 100000 | reversed, n = 100000 | few, n = 100000 | organ, n = 100000 | runs16, n = 100000 | random, n = 1000000 | sorted, n = 1000000 | reversed, n = 1000000 | few, n = 1000000 | organ, n = 1000000 | runs16, n = 1000000 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| tbb::parallel_sort | 86.1 | 77.7 | 77.9 | 53.9 | 76.9 | 78.2 | 118 | 109 | 109 | 77 | 111 | 108 |
| ADS::sort pool | 17 (0.2) | 16.9 (0.22) | 16.9 (0.22) | 11.8 (0.22) | 21.4 (0.28) | 16.8 (0.21) | 33.8 (0.29) | 41.2 (0.38) | 25.5 (0.23) | 23.2 (0.3) | 44.6 (0.4) | 29.5 (0.27) |
| ADS::sort FastFlow | 17.1 (0.2) | 16.8 (0.22) | 17 (0.22) | 11.9 (0.22) | 21 (0.27) | 16.9 (0.22) | 34 (0.29) | 40.4 (0.37) | 25.6 (0.23) | 23.3 (0.3) | 45.4 (0.41) | 29.7 (0.27) |
| ADS::sort OpenMP | 16.9 (0.2) | 17 (0.22) | 16.9 (0.22) | 11.9 (0.22) | 21.2 (0.28) | 16.8 (0.21) | 33.5 (0.28) | 41.5 (0.38) | 25.2 (0.23) | 23.2 (0.3) | 44.5 (0.4) | 29.3 (0.27) |
| ADS::sort TBB | 17.1 (0.2) | 16.9 (0.22) | 16.9 (0.22) | 11.8 (0.22) | 20.9 (0.27) | 16.8 (0.21) | 34 (0.29) | 40.6 (0.37) | 25.8 (0.24) | 23.4 (0.3) | 45.1 (0.41) | 29.7 (0.27) |
| std::sort(par) | 94.5 (1.1) | 64.4 (0.83) | 64.5 (0.83) | 55.4 (1) | 63.2 (0.82) | 66 (0.84) | 149 (1.3) | 103 (0.95) | 107 (0.98) | 64.5 (0.84) | 104 (0.94) | 110 (1) |
| __gnu_parallel::sort | 126 (1.5) | 111 (1.4) | 112 (1.4) | 90.2 (1.7) | 114 (1.5) | 118 (1.5) | 209 (1.8) | 162 (1.5) | 186 (1.7) | 157 (2) | 174 (1.6) | 204 (1.9) |
| ips4o::parallel::sort | 57.7 (0.67) | 55.9 (0.72) | 56.8 (0.73) | 19.4 (0.36) | 57.1 (0.74) | 56.8 (0.73) | 76.1 (0.65) | 72.1 (0.66) | 73.9 (0.68) | 19.9 (0.26) | 72.8 (0.66) | 74.4 (0.69) |
| ff_DC mergesort (ADS leaves) | 149 (1.7) | 134 (1.7) | 131 (1.7) | 128 (2.4) | 134 (1.7) | 133 (1.7) | 158 (1.3) | 132 (1.2) | 135 (1.2) | 127 (1.6) | 135 (1.2) | 138 (1.3) |
| parlay::sort_inplace | 94.2 (1.1) | 92 (1.2) | 89.7 (1.2) | 41.1 (0.76) | 91 (1.2) | 90.7 (1.2) | 118 (1) | 110 (1) | 110 (1) | 46.7 (0.61) | 109 (0.98) | 112 (1) |

**parallel stableSort uint64 t2** (noise A/A at most 2%)

| | random, n = 1000000 | sorted, n = 1000000 | reversed, n = 1000000 | few, n = 1000000 | organ, n = 1000000 | runs16, n = 1000000 | random, n = 10000000 | sorted, n = 10000000 | reversed, n = 10000000 | few, n = 10000000 | organ, n = 10000000 | runs16, n = 10000000 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| std::stable_sort(par) | 34.4 | 2.09 | 5.55 | 15.2 | 4.28 | 4.18 | 44.2 | 2.02 | 10.1 | 19.6 | 7.45 | 6.79 |
| ff_DC mergesort (ADS leaves) | 17 (0.49) | 2.95 (1.4) | 2.6 (0.47) | 4.08 (0.27) | 2.87 (0.67) | 4.24 (1) | 22.2 (0.5) | 7.84 (3.9) | 7.56 (0.75) | 8.48 (0.43) | 7.58 (1) | 8.68 (1.3) |
| parlay::integer_sort_inplace | 7.74 (0.23) | 3.38 (1.6) | 3.31 (0.6) | 1.85 (0.12) | 3.48 (0.81) | 3.64 (0.87) | 7.62 (0.17) | 4.55 (2.3) | 4.38 (0.44) | 2.62 (0.13) | 4.9 (0.66) | 4.53 (0.67) |
| ADS::stableSort pool | 5.94 (0.17) | 0.123 (0.059) | 0.16 (0.029) | 0.785 (0.052) | 0.769 (0.18) | 2.62 (0.63) | 7.06 (0.16) | 0.224 (0.11) | 0.268 (0.027) | 1.03 (0.053) | 3.05 (0.41) | 4.87 (0.72) |
| ADS::stableSort FastFlow | 5.91 (0.17) | 0.139 (0.067) | 0.192 (0.035) | 0.811 (0.053) | 0.778 (0.18) | 2.62 (0.63) | 6.97 (0.16) | 0.223 (0.11) | 0.251 (0.025) | 1.04 (0.053) | 3.02 (0.41) | 4.84 (0.71) |
| ADS::stableSort OpenMP | 6 (0.17) | 0.122 (0.059) | 0.16 (0.029) | 0.789 (0.052) | 0.769 (0.18) | 2.63 (0.63) | 7.05 (0.16) | 0.223 (0.11) | 0.265 (0.026) | 1.03 (0.053) | 3.03 (0.41) | 4.85 (0.71) |
| ADS::stableSort TBB | 5.93 (0.17) | 0.14 (0.067) | 0.194 (0.035) | 0.811 (0.053) | 0.777 (0.18) | 2.63 (0.63) | 6.96 (0.16) | 0.222 (0.11) | 0.263 (0.026) | 1.02 (0.052) | 3 (0.4) | 4.81 (0.71) |
| ADS::learnedStableSort pool | 5.87 (0.17) | 0.124 (0.059) | 0.159 (0.029) | 0.788 (0.052) | 0.768 (0.18) | 2.62 (0.63) | 7 (0.16) | 0.224 (0.11) | 0.263 (0.026) | 1.03 (0.053) | 3.04 (0.41) | 4.87 (0.72) |
| __gnu_parallel::stable_sort | 33.2 (0.96) | 4.88 (2.3) | 5.79 (1) | 15 (0.98) | 6 (1.4) | 5.53 (1.3) | 41.8 (0.95) | 9.81 (4.9) | 11.8 (1.2) | 19.6 (1) | 11.3 (1.5) | 10.3 (1.5) |
| parlay::stable_sort_inplace | 42.1 (1.2) | 10.3 (4.9) | 16.8 (3) | 20.8 (1.4) | 17.1 (4) | 12 (2.9) | 50.6 (1.1) | 12 (5.9) | 19.6 (2) | 21.9 (1.1) | 20 (2.7) | 13.5 (2) |

**parallel stableSort double t2** (noise A/A at most 1%)

| | random, n = 1000000 | sorted, n = 1000000 | reversed, n = 1000000 | few, n = 1000000 | organ, n = 1000000 | runs16, n = 1000000 | random, n = 10000000 | sorted, n = 10000000 | reversed, n = 10000000 | few, n = 10000000 | organ, n = 10000000 | runs16, n = 10000000 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| std::stable_sort(par) | 46.5 | 2.52 | 5.77 | 18.5 | 4.58 | 4.58 | 58.3 | 2.39 | 10.2 | 23 | 7.69 | 7.11 |
| ff_DC mergesort (ADS leaves) | 20.7 (0.44) | 2.62 (1) | 2.6 (0.45) | 4.16 (0.23) | 2.76 (0.6) | 4.01 (0.88) | 26 (0.45) | 7.52 (3.1) | 7.54 (0.74) | 8.72 (0.38) | 7.53 (0.98) | 8.63 (1.2) |
| ADS::stableSort pool | 6.09 (0.13) | 0.127 (0.05) | 0.163 (0.028) | 1.28 (0.069) | 0.747 (0.16) | 2.92 (0.64) | 7.42 (0.13) | 0.223 (0.093) | 0.265 (0.026) | 1.59 (0.069) | 3.03 (0.39) | 5.15 (0.72) |
| ADS::stableSort FastFlow | 6.15 (0.13) | 0.142 (0.056) | 0.197 (0.034) | 1.3 (0.07) | 0.755 (0.16) | 2.96 (0.65) | 7.45 (0.13) | 0.223 (0.093) | 0.265 (0.026) | 1.59 (0.069) | 3.02 (0.39) | 5.14 (0.72) |
| ADS::stableSort OpenMP | 6.08 (0.13) | 0.127 (0.05) | 0.164 (0.028) | 1.25 (0.068) | 0.752 (0.16) | 2.91 (0.64) | 7.42 (0.13) | 0.222 (0.093) | 0.266 (0.026) | 1.6 (0.07) | 3.01 (0.39) | 5.1 (0.72) |
| ADS::stableSort TBB | 6.16 (0.13) | 0.143 (0.057) | 0.2 (0.035) | 1.29 (0.07) | 0.758 (0.17) | 2.94 (0.64) | 7.43 (0.13) | 0.221 (0.093) | 0.252 (0.025) | 1.59 (0.069) | 2.98 (0.39) | 5.09 (0.72) |
| ADS::learnedStableSort pool | 6.12 (0.13) | 0.128 (0.051) | 0.162 (0.028) | 1.27 (0.069) | 0.747 (0.16) | 2.98 (0.65) | 7.37 (0.13) | 0.223 (0.093) | 0.264 (0.026) | 1.58 (0.069) | 3.03 (0.39) | 5.14 (0.72) |
| __gnu_parallel::stable_sort | 44.6 (0.96) | 4.95 (2) | 5.8 (1) | 18.1 (0.98) | 6.09 (1.3) | 5.64 (1.2) | 55.1 (0.95) | 9.86 (4.1) | 12.1 (1.2) | 22.6 (0.98) | 11.2 (1.5) | 10.1 (1.4) |
| parlay::stable_sort_inplace | 57.1 (1.2) | 10.6 (4.2) | 18.7 (3.2) | 30 (1.6) | 19.1 (4.2) | 12.3 (2.7) | 68.7 (1.2) | 12.1 (5.1) | 22.9 (2.2) | 33.2 (1.4) | 23.3 (3) | 13.7 (1.9) |

**parallel stableSort string t2** (noise A/A at most 4%)

| | random, n = 100000 | sorted, n = 100000 | reversed, n = 100000 | few, n = 100000 | organ, n = 100000 | runs16, n = 100000 | random, n = 1000000 | sorted, n = 1000000 | reversed, n = 1000000 | few, n = 1000000 | organ, n = 1000000 | runs16, n = 1000000 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| std::stable_sort(par) | 92.5 | 45.1 | 45.1 | 56.4 | 45.5 | 51.7 | 154 | 84.3 | 76.2 | 66.2 | 77.1 | 93.5 |
| ff_DC mergesort (ADS leaves) | 143 (1.5) | 135 (3) | 137 (3) | 131 (2.3) | 137 (3) | 133 (2.6) | 159 (1) | 130 (1.5) | 132 (1.7) | 127 (1.9) | 135 (1.7) | 138 (1.5) |
| ADS::stableSort pool | 16.9 (0.18) | 16.6 (0.37) | 17 (0.38) | 11.9 (0.21) | 21.1 (0.46) | 16.8 (0.33) | 33.8 (0.22) | 25.1 (0.3) | 25.2 (0.33) | 23.4 (0.35) | 44.1 (0.57) | 29.7 (0.32) |
| ADS::stableSort FastFlow | 17 (0.18) | 16.8 (0.37) | 16.8 (0.37) | 11.9 (0.21) | 21.1 (0.46) | 16.7 (0.32) | 33.7 (0.22) | 25.2 (0.3) | 25.7 (0.34) | 23.4 (0.35) | 44.6 (0.58) | 29.5 (0.32) |
| ADS::stableSort OpenMP | 17 (0.18) | 16.7 (0.37) | 16.8 (0.37) | 11.9 (0.21) | 21 (0.46) | 16.8 (0.33) | 34.3 (0.22) | 24.7 (0.29) | 25.1 (0.33) | 23.3 (0.35) | 43.2 (0.56) | 29.5 (0.32) |
| ADS::stableSort TBB | 16.9 (0.18) | 17 (0.38) | 16.8 (0.37) | 11.8 (0.21) | 21.1 (0.46) | 16.8 (0.32) | 33.7 (0.22) | 24.9 (0.3) | 25.3 (0.33) | 23.2 (0.35) | 44.7 (0.58) | 29.5 (0.32) |
| __gnu_parallel::stable_sort | 130 (1.4) | 74.9 (1.7) | 74.9 (1.7) | 92.6 (1.6) | 77.2 (1.7) | 85.8 (1.7) | 250 (1.6) | 137 (1.6) | 164 (2.2) | 192 (2.9) | 149 (1.9) | 194 (2.1) |
| parlay::stable_sort_inplace | 102 (1.1) | 57.8 (1.3) | 63.6 (1.4) | 63.1 (1.1) | 63.3 (1.4) | 64.6 (1.2) | 156 (1) | 89.2 (1.1) | 99.2 (1.3) | 69 (1) | 91.3 (1.2) | 102 (1.1) |

**parallel reduce t2** (noise A/A at most 1%)

| | uint64, n = 1000000 | uint64, n = 10000000 |
|---|---|---|
| tbb::parallel_reduce | 0.064 | 0.201 |
| ADS::parallelReduce pool | 0.0544 (0.85) | 0.2 (0.99) |
| ADS::parallelReduce FastFlow | 0.087 (1.4) | 0.209 (1) |
| ADS::parallelReduce OpenMP | 0.0552 (0.86) | 0.2 (1) |
| ADS::parallelReduce TBB | 0.0535 (0.84) | 0.201 (1) |
| std::reduce(par) | 0.0841 (1.3) | 0.202 (1) |
| omp reduction | 0.0455 (0.71) | 0.201 (1) |
| parlay::reduce | 0.0541 (0.85) | 0.201 (1) |
| ff::ParallelForReduce | 0.087 (1.4) | 0.206 (1) |

**parallel scan t2** (noise A/A at most 2%)

| | uint64, n = 1000000 | uint64, n = 10000000 |
|---|---|---|
| tbb::parallel_scan | 0.338 | 0.834 |
| ADS::parallelInclusiveScan pool | 0.291 (0.86) | 0.405 (0.49) |
| ADS::parallelInclusiveScan FastFlow | 0.549 (1.6) | 0.549 (0.66) |
| ADS::parallelInclusiveScan OpenMP | 0.266 (0.79) | 0.432 (0.52) |
| ADS::parallelInclusiveScan TBB | 0.271 (0.8) | 0.441 (0.53) |
| std::inclusive_scan(par) | 0.24 (0.71) | 0.341 (0.41) |
| omp scan | 0.316 (0.94) | 0.751 (0.9) |
| parlay::scan_inclusive_inplace | 0.239 (0.71) | 0.464 (0.56) |

**parallel map t2** (noise A/A at most 5%)

| | uint64, n = 1000000 | uint64, n = 10000000 |
|---|---|---|
| tbb::parallel_for | 0.104 | 0.247 |
| ADS::parallelForBlocks pool | 0.0741 (0.71) | 0.205 (0.83) |
| ADS::parallelForBlocks FastFlow | 0.134 (1.3) | 0.259 (1) |
| ADS::parallelForBlocks OpenMP | 0.102 (0.98) | 0.231 (0.93) |
| ADS::parallelForBlocks TBB | 0.077 (0.74) | 0.231 (0.93) |
| std::for_each(par) | 0.0807 (0.77) | 0.233 (0.94) |
| omp for | 0.074 (0.71) | 0.249 (1) |
| parlay::parallel_for | 0.5 (4.8) | 0.652 (2.6) |
| ff::ParallelFor | 0.755 (7.2) | 0.756 (3.1) |

**parallel merge t2** (noise A/A at most 1%)

| | k4, n = 1000000 | k64, n = 1000000 | k4, n = 10000000 | k64, n = 10000000 |
|---|---|---|---|---|
| __gnu_parallel::stable_multiway_merge | 2.64 | 17 | 2.63 | 16.9 |
| ADS::multiwayMerge pool | 2.36 (0.89) | 7.52 (0.44) | 2.36 (0.9) | 7.27 (0.43) |
| ADS::multiwayMerge FastFlow | 4.68 (1.8) | 14.3 (0.85) | 4.71 (1.8) | 14.4 (0.85) |
| ADS::multiwayMerge OpenMP | 2.37 (0.9) | 7.52 (0.44) | 2.36 (0.9) | 7.27 (0.43) |
| ADS::multiwayMerge TBB | 2.36 (0.89) | 7.5 (0.44) | 2.36 (0.9) | 7.27 (0.43) |
| tlx::stable_parallel_multiway_merge | 2.66 (1) | 15.2 (0.9) | 2.66 (1) | 15.2 (0.9) |

**parallel spmv t2** (noise A/A at most 1%)

| | uniform, n = 799972 | powerlaw, n = 1131591 | uniform, n = 7999971 | powerlaw, n = 11315130 |
|---|---|---|---|---|
| tbb::parallel_for rows | 0.442 | 0.628 | 0.879 | 0.885 |
| Eigen::SparseMatrix | 0.573 (1.3) | 0.854 (1.4) | 0.986 (1.1) | 1.14 (1.3) |
| ADS::CsrMatrix pool | 0.496 (1.1) | 0.568 (0.9) | 0.749 (0.85) | 0.812 (0.92) |
| ADS::CsrMatrix FastFlow | 0.769 (1.7) | 1.11 (1.8) | 1.42 (1.6) | 1.64 (1.9) |
| ADS::CsrMatrix OpenMP | 0.444 (1) | 0.548 (0.87) | 0.755 (0.86) | 0.828 (0.94) |
| ADS::CsrMatrix TBB | 0.485 (1.1) | 0.61 (0.97) | 1.06 (1.2) | 0.888 (1) |
| ADS::SellMatrix pool | 0.37 (0.84) | 0.446 (0.71) | 0.667 (0.76) | 0.8 (0.9) |
| ADS::SellMatrix FastFlow | 0.733 (1.7) | 0.897 (1.4) | 1.39 (1.6) | 1.69 (1.9) |
| ADS::SellMatrix OpenMP | 0.375 (0.85) | 0.447 (0.71) | 0.675 (0.77) | 0.807 (0.91) |
| ADS::SellMatrix TBB | 0.386 (0.87) | 0.447 (0.71) | 0.83 (0.94) | 0.796 (0.9) |
| omp for rows | 0.468 (1.1) | 0.577 (0.92) | 0.89 (1) | 0.906 (1) |
| parlay::parallel_for rows | 0.47 (1.1) | 0.593 (0.94) | 0.918 (1) | 0.818 (0.92) |

**parallel gemm t2** (noise A/A at most 0%)

| | double, n = 1073741824 | double, n = 8589934592 |
|---|---|---|
| OpenBLAS dgemm | 0.0182 | 0.0182 |
| ADS::gemm pool | 0.0047 (0.26) | 0.0046 (0.25) |
| ADS::gemm FastFlow | 0.0047 (0.26) | 0.0047 (0.26) |
| ADS::gemm OpenMP | 0.0047 (0.26) | 0.0046 (0.25) |
| ADS::gemm TBB | 0.0047 (0.26) | 0.0047 (0.26) |
| Eigen::Matrix | 0.0227 (1.2) | 0.0226 (1.2) |

**parallel bfs t2** (noise A/A at most 2%)

| | uniform, n = 2097108 | kronecker, n = 2096224 | uniform, n = 16777176 | kronecker, n = 16775310 |
|---|---|---|---|---|
| gapbs DOBFS | 0.333 | 0.219 | 0.396 | 0.229 |
| parlay BFS_ligra | 1.04 (3.1) | 0.976 (4.5) | 1.32 (3.3) | 0.631 (2.8) |
| ADS::bfsDistances pool | 0.557 (1.7) | 0.309 (1.4) | 0.436 (1.1) | 0.251 (1.1) |
| ADS::bfsDistances FastFlow | 0.57 (1.7) | 0.414 (1.9) | 0.837 (2.1) | 0.459 (2) |
| ADS::bfsDistances OpenMP | 0.372 (1.1) | 0.238 (1.1) | 0.447 (1.1) | 0.248 (1.1) |
| ADS::bfsDistances TBB | 0.569 (1.7) | 0.326 (1.5) | 0.559 (1.4) | 0.323 (1.4) |

**parallel cc t2** (noise A/A at most 2%)

| | uniform, n = 2097108 | kronecker, n = 2096224 | uniform, n = 16777176 | kronecker, n = 16775310 |
|---|---|---|---|---|
| gapbs Afforest | 0.755 | 1.12 | 0.861 | 1.38 |
| gapbs ShiloachVishkin | 1.49 (2) | 2.89 (2.6) | 1.89 (2.2) | 3.2 (2.3) |
| ADS::connectedComponents pool | 0.555 (0.74) | 0.932 (0.83) | 0.392 (0.46) | 0.699 (0.51) |
| ADS::connectedComponents FastFlow | 0.505 (0.67) | 1.08 (0.96) | 0.672 (0.78) | 1.28 (0.93) |
| ADS::connectedComponents OpenMP | 0.377 (0.5) | 0.653 (0.58) | 0.389 (0.45) | 0.68 (0.49) |
| ADS::connectedComponents TBB | 0.502 (0.67) | 0.923 (0.82) | 0.506 (0.59) | 0.686 (0.5) |

**parallel sssp t2** (noise A/A at most 2%)

| | uniform, n = 2097108 | kronecker, n = 2096224 | grid, n = 261120 | uniform, n = 33554382 | kronecker, n = 33552010 | grid, n = 4190208 |
|---|---|---|---|---|---|---|
| ADS::deltaStepping pool | 2.88 | 3.5 | 8.12 | 6.04 | 3.3 | 14.6 |
| gapbs DeltaStep | 3.2 (1.1) | 3.57 (1) | 8.56 (1.1) | 7.86 (1.3) | 6.74 (2) | 13.7 (0.94) |
| parlay bucketed_dijkstra | 9.68 (3.4) | 5.69 (1.6) | 5.6e+03 (6.9e+02) | 6.97 (1.2) | 4.05 (1.2) | 7.64e+03 (5.2e+02) |
| ADS::deltaStepping FastFlow | 4.5 (1.6) | 3.8 (1.1) | 12.2 (1.5) | 12 (2) | 6.51 (2) | 28.5 (1.9) |
| ADS::deltaStepping OpenMP | 2.87 (1) | 2.7 (0.77) | 8.19 (1) | 6 (0.99) | 3.24 (0.98) | 14.6 (0.99) |
| ADS::deltaStepping TBB | 2.93 (1) | 3.52 (1) | 8.13 (1) | 5.99 (0.99) | 3.34 (1) | 14.6 (1) |
| ADS::rhoStepping pool | 12.6 (4.4) | 3.38 (0.97) | 128 (16) | 26.2 (4.3) | 4.73 (1.4) | 63.1 (4.3) |
| ADS::rhoStepping FastFlow | 17.5 (6.1) | 4.64 (1.3) | 163 (20) | 51.9 (8.6) | 8.88 (2.7) | 95.2 (6.5) |
| ADS::rhoStepping OpenMP | 12.5 (4.3) | 3.34 (0.95) | 124 (15) | 26.3 (4.4) | 4.73 (1.4) | 62.4 (4.3) |
| ADS::rhoStepping TBB | 12.8 (4.5) | 3.3 (0.94) | 124 (15) | 26.1 (4.3) | 4.6 (1.4) | 63.2 (4.3) |
| ADS::deltaStepping interleaved pool | 2.75 (0.95) | 3.4 (0.97) | 7.73 (0.95) | 5.8 (0.96) | 3.1 (0.94) | 13.6 (0.93) |
| ADS::deltaStepping interleaved FastFlow | 4.31 (1.5) | 3.64 (1) | 11.4 (1.4) | 11.6 (1.9) | 6.18 (1.9) | 26.5 (1.8) |
| ADS::deltaStepping interleaved OpenMP | 2.74 (0.95) | 2.62 (0.75) | 7.72 (0.95) | 5.82 (0.96) | 3.11 (0.94) | 13.5 (0.92) |
| ADS::deltaStepping interleaved TBB | 2.74 (0.95) | 3.32 (0.95) | 7.61 (0.94) | 5.81 (0.96) | 3.1 (0.94) | 13.7 (0.93) |
| ADS::rhoStepping interleaved pool | 12.2 (4.2) | 3.28 (0.94) | 125 (15) | 25.2 (4.2) | 4.49 (1.4) | 58.9 (4) |
| ADS::rhoStepping interleaved FastFlow | 17.2 (6) | 4.59 (1.3) | 151 (19) | 50.2 (8.3) | 8.67 (2.6) | 89.4 (6.1) |
| ADS::rhoStepping interleaved OpenMP | 12.6 (4.4) | 3.35 (0.96) | 125 (15) | 25.3 (4.2) | 4.47 (1.4) | 59.9 (4.1) |
| ADS::rhoStepping interleaved TBB | 12.7 (4.4) | 3.28 (0.94) | 121 (15) | 25.1 (4.2) | 4.44 (1.3) | 59.9 (4.1) |

**parallel build rank/select t2** (noise A/A at most 0%)

| | 50%, n = 64000000 | 50%, n = 640000000 |
|---|---|---|
| ADS::RankSelect pool | 0.0465 | 0.0922 |
| ADS::RankSelect FastFlow | 0.0708 (1.5) | 0.129 (1.4) |
| ADS::RankSelect OpenMP | 0.0462 (0.99) | 0.0936 (1) |
| ADS::RankSelect TBB | 0.0491 (1.1) | 0.0985 (1.1) |
| ADS::CompactRankSelect pool | 0.0073 (0.16) | 0.0414 (0.45) |
| ADS::CompactRankSelect FastFlow | 0.0058 (0.12) | 0.0636 (0.69) |
| ADS::CompactRankSelect OpenMP | 0.0072 (0.15) | 0.0406 (0.44) |
| ADS::CompactRankSelect TBB | 0.0062 (0.13) | 0.0407 (0.44) |
| sdsl rank_support_v5+select_support_mcl | 0.276 (5.9) | 0.335 (3.6) |

**parallel build wavelet matrix t2** (noise A/A at most 1%)

| | 8 bits, n = 1000000 | 16 bits, n = 1000000 | 32 bits, n = 1000000 | 8 bits, n = 10000000 | 16 bits, n = 10000000 | 32 bits, n = 10000000 |
|---|---|---|---|---|---|---|
| ADS::WaveletMatrix pool | 5.01 | 10.3 | 20.6 | 4.99 | 10.8 | 27.3 |
| ADS::WaveletMatrix FastFlow | 9.32 (1.9) | 19.1 (1.8) | 38.3 (1.9) | 9.66 (1.9) | 20.9 (1.9) | 49.3 (1.8) |
| ADS::WaveletMatrix OpenMP | 5.24 (1) | 10.7 (1) | 22.2 (1.1) | 5.18 (1) | 11.3 (1) | 28.1 (1) |
| ADS::WaveletMatrix TBB | 5.03 (1) | 10.3 (1) | 20.4 (0.99) | 5.01 (1) | 10.8 (1) | 27.4 (1) |
| ADS::WaveletMatrix narrow pool | 4.98 (0.99) | 10.3 (1) | 20.7 (1) | 4.88 (0.98) | 10.7 (0.99) | 27.1 (0.99) |
| ADS::WaveletMatrix narrow FastFlow | 9.29 (1.9) | 19.2 (1.9) | 38.7 (1.9) | 9.47 (1.9) | 20.7 (1.9) | 49.2 (1.8) |
| ADS::WaveletMatrix narrow OpenMP | 4.99 (1) | 10.4 (1) | 20.7 (1) | 4.89 (0.98) | 10.4 (0.97) | 27.1 (0.99) |
| ADS::WaveletMatrix narrow TBB | 4.97 (0.99) | 10.3 (1) | 20.7 (1) | 4.88 (0.98) | 10.6 (0.99) | 27.4 (1) |
| sdsl::wm_int | 93.5 (19) | 176 (17) | 339 (16) | 93.9 (19) | 176 (16) | 356 (13) |

**parallel build huffman wavelet tree t2** (noise A/A at most 22%)

| | 8 bits skewed, n = 1000000 | 16 bits, n = 1000000 | 8 bits skewed, n = 10000000 | 16 bits, n = 10000000 |
|---|---|---|---|---|
| ADS::HuffmanWaveletTree pool | 8.18 | 73.2 | 8.13 | 57.1 |
| ADS::HuffmanWaveletTree FastFlow | 19 (2.3) | 111 (1.5) | 18.7 (2.3) | 107 (1.9) |
| ADS::HuffmanWaveletTree OpenMP | 8.16 (1) | 71.7 (0.98) | 8.12 (1) | 57 (1) |
| ADS::HuffmanWaveletTree TBB | 10.9 (1.3) | 78.6 (1.1) | 9.39 (1.2) | 64.5 (1.1) |
| sdsl::wt_huff_int | 22.7 (2.8) | 149 (2) | 22.8 (2.8) | 142 (2.5) |

**parallel lcp t2** (noise A/A at most 1%)

| | dna, n = 1000000 | words, n = 1000000 | dna, n = 4000000 | words, n = 4000000 |
|---|---|---|---|---|
| ADS::lcpArrayPhi pool | 6.61 | 5.15 | 7.23 | 5.82 |
| ADS::lcpArrayPhi FastFlow | 9.14 (1.4) | 7.74 (1.5) | 10.7 (1.5) | 8.99 (1.5) |
| ADS::lcpArrayPhi OpenMP | 5.58 (0.84) | 4.55 (0.88) | 6.19 (0.86) | 5.21 (0.9) |
| ADS::lcpArrayPhi TBB | 5.6 (0.85) | 4.57 (0.89) | 6.31 (0.87) | 5.2 (0.89) |
| parlay lcp | 10 (1.5) | 7.6 (1.5) | 9.13 (1.3) | 8.84 (1.5) |

**parallel hash insert t2** (noise A/A at most 1%)

| | uint64, n = 1000000 | uint64, n = 4000000 |
|---|---|---|
| ADS::ConcurrentFlatTable | 19.1 | 28.6 |
| ADS::ConcurrentFlatTable (keys only) | 11.2 (0.59) | 22.3 (0.78) |
| ADS::ConcurrentCuckooTable | 21.2 (1.1) | 28.4 (0.99) |
| tbb::concurrent_hash_map | 48.4 (2.5) | 72.6 (2.5) |
| tbb::concurrent_unordered_map | 100 (5.3) | 178 (6.2) |
| libcuckoo::cuckoohash_map | 42.1 (2.2) | 83.2 (2.9) |
| parlay::hashtable (keys only) | 10.7 (0.56) | 16.2 (0.57) |
| growt uaGrow | 18.9 (0.99) | 29.8 (1) |
| growt usGrow | 24 (1.3) | 37.5 (1.3) |

**parallel hash find t2** (noise A/A at most 1%)

| | uint64, n = 1000000 | uint64, n = 4000000 |
|---|---|---|
| ADS::ConcurrentFlatTable | 11.7 | 18.8 |
| ADS::ConcurrentFlatTable (keys only) | 7.85 (0.67) | 17.4 (0.93) |
| ADS::ConcurrentCuckooTable | 12.3 (1.1) | 19.9 (1.1) |
| tbb::concurrent_hash_map | 22.2 (1.9) | 36.2 (1.9) |
| tbb::concurrent_unordered_map | 30.1 (2.6) | 52.1 (2.8) |
| libcuckoo::cuckoohash_map | 17.7 (1.5) | 33 (1.8) |
| parlay::hashtable (keys only) | 6.46 (0.55) | 10.7 (0.57) |
| growt uaGrow | 11.2 (0.96) | 19.5 (1) |
| growt usGrow | 11.1 (0.95) | 20.3 (1.1) |

**parallel hash find absent t2** (noise A/A at most 1%)

| | uint64, n = 1000000 | uint64, n = 4000000 |
|---|---|---|
| ADS::ConcurrentFlatTable | 5.2 | 7.04 |
| ADS::ConcurrentFlatTable (keys only) | 5.03 (0.97) | 7.14 (1) |
| ADS::ConcurrentCuckooTable | 3.57 (0.69) | 5.55 (0.79) |
| tbb::concurrent_hash_map | 23.9 (4.6) | 36.9 (5.2) |
| tbb::concurrent_unordered_map | 37.1 (7.1) | 64 (9.1) |
| libcuckoo::cuckoohash_map | 14.9 (2.9) | 29.3 (4.2) |
| parlay::hashtable (keys only) | 9.31 (1.8) | 15.4 (2.2) |
| growt uaGrow | 15.4 (3) | 26.4 (3.7) |
| growt usGrow | 15.5 (3) | 27.1 (3.9) |

**parallel hash insert grow t2** (noise A/A at most 4%)

| | uint64, n = 1000000 | uint64, n = 4000000 |
|---|---|---|
| ADS::ConcurrentFlatTable | 44 | 60 |
| ADS::ConcurrentFlatTable (keys only) | 20.6 (0.47) | 38.4 (0.64) |
| ADS::ConcurrentCuckooTable | 44.2 (1) | 55.9 (0.93) |
| tbb::concurrent_hash_map | 72.2 (1.6) | 119 (2) |
| tbb::concurrent_unordered_map | 87.2 (2) | 155 (2.6) |
| libcuckoo::cuckoohash_map | 80.7 (1.8) | 128 (2.1) |
| growt uaGrow | 40.8 (0.93) | 56.7 (0.94) |
| growt usGrow | 41.1 (0.93) | 56.2 (0.94) |

**parallel hash find-or-insert t2** (noise A/A at most 2%)

| | uint64, n = 1000000 | uint64, n = 4000000 |
|---|---|---|
| ADS::ConcurrentFlatTable | 17.5 | 26.9 |
| ADS::ConcurrentFlatTable (keys only) | 11.1 (0.63) | 22 (0.82) |
| ADS::ConcurrentCuckooTable | 23.9 (1.4) | 35.4 (1.3) |
| tbb::concurrent_hash_map | 46.3 (2.6) | 71.1 (2.6) |
| tbb::concurrent_unordered_map | 74 (4.2) | 129 (4.8) |
| libcuckoo::cuckoohash_map | 34.3 (2) | 67.3 (2.5) |
| parlay::hashtable (keys only) | 8.9 (0.51) | 13.1 (0.49) |
| growt uaGrow | 19.4 (1.1) | 30.8 (1.1) |
| growt usGrow | 21.7 (1.2) | 33.8 (1.3) |

**parallel hash mixed 90/10 t2** (noise A/A at most 1%)

| | uint64, n = 1000000 | uint64, n = 4000000 |
|---|---|---|
| ADS::ConcurrentFlatTable | 11.4 | 17.6 |
| ADS::ConcurrentFlatTable (keys only) | 9.14 (0.8) | 15.8 (0.9) |
| ADS::ConcurrentCuckooTable | 11.9 (1) | 17.9 (1) |
| tbb::concurrent_hash_map | 30.2 (2.6) | 54.8 (3.1) |
| tbb::concurrent_unordered_map | 45.4 (4) | 91.5 (5.2) |
| libcuckoo::cuckoohash_map | 22.2 (1.9) | 38.1 (2.2) |
| parlay::hashtable (keys only) | 7.27 (0.64) | 10.9 (0.62) |
| growt uaGrow | 14 (1.2) | 20.5 (1.2) |
| growt usGrow | 15 (1.3) | 23.3 (1.3) |

**parallel closed find-or-insert t2** (noise A/A at most 0%)

| | state32, n = 1000000 | state32, n = 4000000 |
|---|---|---|
| ADS::ConcurrentFlatTable | 47.1 | 64.2 |
| ADS::ConcurrentCuckooTable | 70.1 (1.5) | 84.1 (1.3) |
| tbb::concurrent_hash_map | 90.7 (1.9) | 110 (1.7) |
| libcuckoo::cuckoohash_map | 99.4 (2.1) | 120 (1.9) |
| growt uaGrow | 84.9 (1.8) | 111 (1.7) |

**parallel closed find t2** (noise A/A at most 1%)

| | state32, n = 1000000 | state32, n = 4000000 |
|---|---|---|
| ADS::ConcurrentFlatTable | 29.4 | 38.8 |
| ADS::ConcurrentCuckooTable | 37.9 (1.3) | 45.8 (1.2) |
| tbb::concurrent_hash_map | 43.5 (1.5) | 54.6 (1.4) |
| libcuckoo::cuckoohash_map | 32.5 (1.1) | 42.6 (1.1) |
| growt uaGrow | 25.6 (0.87) | 35.6 (0.92) |

**parallel pq fill-drain t2** (noise A/A at most 1%)

| | uint64, n = 1000000 | uint64, n = 4000000 |
|---|---|---|
| ADS::MultiQueue | 92.8 | 116 |
| ADS::MultiQueue s=1 | 119 (1.3) | 142 (1.2) |
| ADS::MultiQueue c=4 s=64 | 77 (0.83) | 101 (0.87) |
| ADS::MultiQueue exact | 274 (2.9) | 330 (2.8) |
| tbb::concurrent_priority_queue | 338 (3.6) | 415 (3.6) |
| multiqueue (Williams et al.) | 95.3 (1) | 126 (1.1) |
| multiqueue (Williams et al.) s=1 | 126 (1.4) | 151 (1.3) |
| k-LSM k=256 | 153 (1.6) | 172 (1.5) |
| k-LSM k=4096 | 169 (1.8) | 194 (1.7) |

**parallel pq hold t2** (noise A/A at most 2%)

| | uint64, n = 1000000 | uint64, n = 4000000 |
|---|---|---|
| ADS::MultiQueue | 34.4 | 47.8 |
| ADS::MultiQueue s=1 | 70.6 (2.1) | 79.5 (1.7) |
| ADS::MultiQueue c=4 s=64 | 14.9 (0.43) | 23.2 (0.49) |
| ADS::MultiQueue exact | 160 (4.6) | 178 (3.7) |
| tbb::concurrent_priority_queue | 133 (3.9) | 171 (3.6) |
| multiqueue (Williams et al.) | 32 (0.93) | 44.6 (0.93) |
| multiqueue (Williams et al.) s=1 | 72.4 (2.1) | 75.3 (1.6) |
| k-LSM k=256 | 37.2 (1.1) | 47.5 (0.99) |
| k-LSM k=4096 | 37.3 (1.1) | 44.5 (0.93) |

**parallel pq rank error mean t2** (noise A/A at most 2%)

| | uint64, n = 1000000 |
|---|---|
| ADS::MultiQueue | 2.13 |
| ADS::MultiQueue s=1 | 1.42 (0.67) |
| ADS::MultiQueue c=4 s=64 | 7.28 (3.4) |
| ADS::MultiQueue exact | 0.0002 (9.4e-05) |
| multiqueue (Williams et al.) | 2.08 (0.98) |
| multiqueue (Williams et al.) s=1 | 1.45 (0.68) |
| k-LSM k=256 | 80 (38) |
| k-LSM k=4096 | 114 (54) |

**parallel pq rank error max t2** (noise A/A at most 34%)

| | uint64, n = 1000000 |
|---|---|
| ADS::MultiQueue | 61 |
| ADS::MultiQueue s=1 | 90 (1.5) |
| ADS::MultiQueue c=4 s=64 | 43 (0.7) |
| ADS::MultiQueue exact | 1 (0.016) |
| multiqueue (Williams et al.) | 38 (0.62) |
| multiqueue (Williams et al.) s=1 | 117 (1.9) |
| k-LSM k=256 | 178 (2.9) |
| k-LSM k=4096 | 232 (3.8) |

**parallel bnb w0 t2** (noise A/A at most 1%)

| | uint64, n = 262143 | uint64, n = 2097151 |
|---|---|---|
| ADS::StealingFrontier | 46.3 | 56.8 |
| ADS::MultiQueue | 69.6 (1.5) | 78 (1.4) |
| tbb::concurrent_priority_queue | 264 (5.7) | 300 (5.3) |
| ADS::StealingFrontier bounds | 65.7 (1.4) | 79.2 (1.4) |
| std::priority_queue locked, half stolen | 39.6 (0.85) | 57.3 (1) |

**parallel bnb w256 t2** (noise A/A at most 0%)

| | uint64, n = 262143 | uint64, n = 2097151 |
|---|---|---|
| ADS::StealingFrontier | 494 | 507 |
| ADS::MultiQueue | 517 (1) | 528 (1) |
| tbb::concurrent_priority_queue | 559 (1.1) | 575 (1.1) |
| ADS::StealingFrontier bounds | 510 (1) | 529 (1) |
| std::priority_queue locked, half stolen | 482 (0.98) | 504 (0.99) |

**parallel bnb-dive w0 t2** (noise A/A at most 1%)

| | uint64, n = 262143 | uint64, n = 2097151 |
|---|---|---|
| ADS::StealingFrontier | 10.5 | 10.7 |
| ADS::MultiQueue | 32.6 (3.1) | 32.9 (3.1) |
| tbb::concurrent_priority_queue | 97.5 (9.3) | 99 (9.2) |
| ADS::StealingFrontier bounds | 21.1 (2) | 20.8 (1.9) |
| std::priority_queue locked, half stolen | 13.5 (1.3) | 13.2 (1.2) |

**parallel bnb-dive w256 t2** (noise A/A at most 0%)

| | uint64, n = 262143 | uint64, n = 2097151 |
|---|---|---|
| ADS::StealingFrontier | 456 | 456 |
| ADS::MultiQueue | 472 (1) | 472 (1) |
| tbb::concurrent_priority_queue | 500 (1.1) | 500 (1.1) |
| ADS::StealingFrontier bounds | 464 (1) | 463 (1) |
| std::priority_queue locked, half stolen | 458 (1) | 458 (1) |

**joins union t2** (no A/A run: the noise is that of the other tables)

| | m=1000000, n = 1000000 | m=10000, n = 1000000 |
|---|---|---|
| std::map | 80.4 | 4.18 |
| A/A | 80.7 (1) | 4.16 (1) |
| AVLTree | 40.1 (0.5) | 6.15 (1.5) |
| AVLTree pool | 20.4 (0.25) | 3.08 (0.74) |
| RedBlackTree | 45.5 (0.57) | 7.48 (1.8) |
| RedBlackTree pool | 22.9 (0.29) | 3.78 (0.9) |
| Treap | 45.8 (0.57) | 7.31 (1.7) |
| Treap pool | 23.1 (0.29) | 3.67 (0.88) |
| JoinAVLTree | 40.1 (0.5) | 6.08 (1.5) |
| JoinAVLTree pool | 20.1 (0.25) | 3.02 (0.72) |
| JoinRedBlackTree | 48.3 (0.6) | 7.73 (1.8) |
| JoinRedBlackTree pool | 24.1 (0.3) | 3.84 (0.92) |
| WeightBalancedTree | 35.8 (0.45) | 6.37 (1.5) |
| WeightBalancedTree pool | 18.4 (0.23) | 3.21 (0.77) |
| JoinTreap | 45 (0.56) | 7.2 (1.7) |
| JoinTreap pool | 22.3 (0.28) | 3.58 (0.86) |
| PAM AVL | 34.3 (0.43) | 4.78 (1.1) |
| PAM RB | 36.4 (0.45) | 6.14 (1.5) |
| PAM WB | 31.5 (0.39) | 4.78 (1.1) |
| PAM treap | 40.4 (0.5) | 5.87 (1.4) |

**joins intersection t2** (no A/A run: the noise is that of the other tables)

| | m=1000000, n = 1000000 | m=10000, n = 1000000 |
|---|---|---|
| std::map | 111 | 25.4 |
| A/A | 110 (0.99) | 25.7 (1) |
| AVLTree | 47.8 (0.43) | 30.9 (1.2) |
| AVLTree pool | 25.3 (0.23) | 20.6 (0.81) |
| RedBlackTree | 57.6 (0.52) | 36.7 (1.4) |
| RedBlackTree pool | 30 (0.27) | 24.7 (0.97) |
| Treap | 50.2 (0.45) | 33.7 (1.3) |
| Treap pool | 26.5 (0.24) | 21.8 (0.86) |
| JoinAVLTree | 46.9 (0.42) | 24.7 (0.97) |
| JoinAVLTree pool | 24.1 (0.22) | 16.9 (0.67) |
| JoinRedBlackTree | 52.8 (0.47) | 25.1 (0.99) |
| JoinRedBlackTree pool | 27.2 (0.24) | 18.2 (0.72) |
| WeightBalancedTree | 42 (0.38) | 24.5 (0.97) |
| WeightBalancedTree pool | 23.3 (0.21) | 21.4 (0.84) |
| JoinTreap | 49.1 (0.44) | 27.1 (1.1) |
| JoinTreap pool | 25.3 (0.23) | 17.3 (0.68) |
| PAM AVL | 50.6 (0.46) | 38.6 (1.5) |
| PAM RB | 53 (0.48) | 38.4 (1.5) |
| PAM WB | 48.4 (0.44) | 36.9 (1.5) |
| PAM treap | 55.4 (0.5) | 40.4 (1.6) |

**joins difference t2** (no A/A run: the noise is that of the other tables)

| | m=1000000, n = 1000000 | m=10000, n = 1000000 |
|---|---|---|
| std::map | 84.8 | 5.68 |
| A/A | 85.2 (1) | 5.69 (1) |
| AVLTree | 46.8 (0.55) | 7.02 (1.2) |
| AVLTree pool | 24.8 (0.29) | 3.51 (0.62) |
| RedBlackTree | 59 (0.7) | 8.68 (1.5) |
| RedBlackTree pool | 30.7 (0.36) | 4.37 (0.77) |
| Treap | 51 (0.6) | 7.92 (1.4) |
| Treap pool | 26.7 (0.31) | 3.97 (0.7) |
| JoinAVLTree | 46.4 (0.55) | 6.88 (1.2) |
| JoinAVLTree pool | 24 (0.28) | 3.46 (0.61) |
| JoinRedBlackTree | 53.7 (0.63) | 8.91 (1.6) |
| JoinRedBlackTree pool | 27.6 (0.33) | 4.41 (0.78) |
| WeightBalancedTree | 43.6 (0.51) | 7.17 (1.3) |
| WeightBalancedTree pool | 23.7 (0.28) | 3.6 (0.63) |
| JoinTreap | 50.4 (0.59) | 7.72 (1.4) |
| JoinTreap pool | 25.8 (0.3) | 3.84 (0.68) |
| PAM AVL | 47.6 (0.56) | 4.48 (0.79) |
| PAM RB | 50.5 (0.6) | 4.67 (0.82) |
| PAM WB | 45.5 (0.54) | 4.15 (0.73) |
| PAM treap | 52.4 (0.62) | 5.8 (1) |

**joins multi-insert t2** (no A/A run: the noise is that of the other tables)

| | m=1000000, n = 1000000 | m=10000, n = 1000000 |
|---|---|---|
| std::map | 181 | 547 |
| A/A | 183 (1) | 546 (1) |
| AVLTree | 109 (0.6) | 479 (0.88) |
| AVLTree pool | 60.4 (0.33) | 253 (0.46) |
| RedBlackTree | 141 (0.78) | 614 (1.1) |
| RedBlackTree pool | 72.3 (0.4) | 318 (0.58) |
| Treap | 124 (0.69) | 682 (1.2) |
| Treap pool | 65.8 (0.36) | 349 (0.64) |
| JoinAVLTree | 114 (0.63) | 477 (0.87) |
| JoinAVLTree pool | 59.5 (0.33) | 248 (0.45) |
| JoinRedBlackTree | 122 (0.67) | 515 (0.94) |
| JoinRedBlackTree pool | 63.3 (0.35) | 270 (0.49) |
| WeightBalancedTree | 111 (0.61) | 531 (0.97) |
| WeightBalancedTree pool | 59.1 (0.33) | 281 (0.51) |
| JoinTreap | 117 (0.65) | 667 (1.2) |
| JoinTreap pool | 63.3 (0.35) | 339 (0.62) |
| PAM AVL | 71.1 (0.39) | 400 (0.73) |
| PAM RB | 74.9 (0.41) | 400 (0.73) |
| PAM WB | 65.8 (0.36) | 362 (0.66) |
| PAM treap | 82.2 (0.45) | 520 (0.95) |

**joins build t2** (no A/A run: the noise is that of the other tables)

| | m=1000000, n = 1000000 | m=10000, n = 1000000 |
|---|---|---|
| std::map | 166 | 92.2 |
| A/A | 166 (1) | 92.3 (1) |
| AVLTree | 32.1 (0.19) | 31.9 (0.35) |
| AVLTree pool | 29.1 (0.18) | 28.9 (0.31) |
| RedBlackTree | 32.4 (0.2) | 32.9 (0.36) |
| RedBlackTree pool | 28.2 (0.17) | 28.8 (0.31) |
| Treap | 43.3 (0.26) | 43.6 (0.47) |
| Treap pool | 35.7 (0.22) | 35.8 (0.39) |
| JoinAVLTree | 43.9 (0.27) | 43.9 (0.48) |
| JoinAVLTree pool | 38.6 (0.23) | 40.8 (0.44) |
| JoinRedBlackTree | 44.9 (0.27) | 46.1 (0.5) |
| JoinRedBlackTree pool | 40.8 (0.25) | 42 (0.45) |
| WeightBalancedTree | 43 (0.26) | 42.9 (0.46) |
| WeightBalancedTree pool | 39 (0.24) | 40.6 (0.44) |
| JoinTreap | 45.4 (0.27) | 45.3 (0.49) |
| JoinTreap pool | 37.4 (0.23) | 37.5 (0.41) |
| PAM AVL | 50.1 (0.3) | 50.2 (0.54) |
| PAM RB | 50.7 (0.31) | 50.7 (0.55) |
| PAM WB | 47.1 (0.28) | 46.9 (0.51) |
| PAM treap | 57.2 (0.35) | 57.4 (0.62) |

**joins aug-union t2** (no A/A run: the noise is that of the other tables)

| | m=1000000, n = 1000000 | m=10000, n = 1000000 |
|---|---|---|
| JoinAVLTree aug | 40.9 | 6.08 |
| JoinAVLTree aug pool | 20.6 (0.5) | 3.07 (0.5) |
| JoinRedBlackTree aug | 50.1 (1.2) | 7.8 (1.3) |
| JoinRedBlackTree aug pool | 24.8 (0.61) | 3.92 (0.64) |
| WeightBalancedTree aug | 36.5 (0.89) | 6.63 (1.1) |
| WeightBalancedTree aug pool | 18.6 (0.46) | 3.35 (0.55) |
| JoinTreap aug | 44.3 (1.1) | 7.12 (1.2) |
| JoinTreap aug pool | 22.2 (0.54) | 3.58 (0.59) |
| PAM AVL aug | 36.5 (0.89) | 5 (0.82) |
| PAM RB aug | 40.8 (1) | 7.02 (1.2) |
| PAM WB aug | 35.8 (0.88) | 5.17 (0.85) |
| PAM treap aug | 43.9 (1.1) | 6.11 (1) |

**joins aug-range t2** (no A/A run: the noise is that of the other tables)

| | m=1000000, n = 1000000 | m=10000, n = 1000000 |
|---|---|---|
| JoinAVLTree aug | 549 | 991 |
| JoinAVLTree aug pool | 265 (0.48) | 454 (0.46) |
| JoinRedBlackTree aug | 552 (1) | 1.01e+03 (1) |
| JoinRedBlackTree aug pool | 272 (0.5) | 458 (0.46) |
| WeightBalancedTree aug | 603 (1.1) | 992 (1) |
| WeightBalancedTree aug pool | 261 (0.48) | 458 (0.46) |
| JoinTreap aug | 675 (1.2) | 1.24e+03 (1.2) |
| JoinTreap aug pool | 347 (0.63) | 578 (0.58) |
| PAM AVL aug | 297 (0.54) | 489 (0.49) |
| PAM RB aug | 306 (0.56) | 526 (0.53) |
| PAM WB aug | 309 (0.56) | 520 (0.52) |
| PAM treap aug | 403 (0.73) | 687 (0.69) |

**greedy kruskal t2** (noise A/A at most 0%)

| | gnm8, n = 1000000 | gnm8, n = 10000000 |
|---|---|---|
| ADS pool | 207 | 277 |
| ADS pool filter | 97.9 (0.47) | 133 (0.48) |
| parlay | 72.3 (0.35) | 103 (0.37) |
| parlay filter | 46.9 (0.23) | 75.4 (0.27) |

**greedy forest t2** (noise A/A at most 1%)

| | gnm8, n = 1000000 | gnm8, n = 10000000 |
|---|---|---|
| ADS pool | 23.5 | 45.3 |
| parlay | 5.57 (0.24) | 15.1 (0.33) |

**greedy mis t2** (noise A/A at most 0%)

| | gnm8, n = 1000000 | gnm8, n = 10000000 |
|---|---|---|
| ADS pool | 1.29 | 2.57 |
| parlay | 1.62 (1.3) | 2.04 (0.79) |

**greedy matching t2** (noise A/A at most 1%)

| | gnm8, n = 1000000 | gnm8, n = 10000000 |
|---|---|---|
| ADS pool | 7.59 | 14.9 |
| parlay | 8.67 (1.1) | 15.4 (1) |

**runtime t2** (no A/A run: the noise is that of the other tables)

| | all-to-all b1, n = 1000000 | all-to-all b64, n = 1000000 | round-trip, n = 100000 | tree, n = 1000000 | run, n = 2 | end, n = 2 | full, n = 1000000 | stop, n = 1000000 |
|---|---|---|---|---|---|---|---|---|
| pool locked | 41.3 | 2.71 | 251 | 8.85 | 370 | 490 | 4.96 | 1.62e+03 |
| A/A | 41 (0.99) | 3.01 (1.1) | 253 (1) | 8.88 (1) | 430 (1.2) | 520 (1.1) | 4.78 (0.96) | 1.64e+03 (1) |
| pool locked-std | 43.5 (1.1) | 2.84 (1) | 240 (0.96) | 8.87 (1) | 400 (1.1) | 500 (1) | 4.95 (1) | 2.01e+03 (1.2) |
| pool inbox | 64.6 (1.6) | 3.37 (1.2) | 422 (1.7) | 8.84 (1) | 410 (1.1) | 500 (1) | 4.68 (0.94) | 2.62e+03 (1.6) |
| pool lanes | 13.9 (0.34) | 5.17 (1.9) | 2.3e+03 (9.2) | 16.3 (1.8) | 390 (1.1) | 500 (1) | 13.3 (2.7) | 1.67e+03 (1) |
| pool mesh | 22.1 (0.53) | 1.23 (0.45) | 391 (1.6) | 9.03 (1) | 410 (1.1) | 480 (0.98) | 8.33 (1.7) | 1.84e+03 (1.1) |
| pool mesh-c64 |  |  |  |  |  |  | 507 (1e+02) |  |
| pool ff-mesh | 19.6 (0.47) | 2.36 (0.87) |  |  |  |  |  |  |
| omp locked | 81.4 (2) | 1.52 (0.56) | 252 (1) | 8.78 (0.99) | 680 (1.8) | 850 (1.7) | 4.95 (1) | 2.46e+03 (1.5) |
| omp locked-std | 42.5 (1) | 2.91 (1.1) | 249 (0.99) | 8.88 (1) | 690 (1.9) | 820 (1.7) | 4.86 (0.98) | 2.35e+03 (1.5) |
| omp inbox | 73.9 (1.8) | 5.63 (2.1) | 285 (1.1) | 8.85 (1) | 670 (1.8) | 880 (1.8) | 4.63 (0.93) | 2.54e+03 (1.6) |
| omp lanes | 15.2 (0.37) | 5.55 (2) | 2.33e+03 (9.3) | 17 (1.9) | 670 (1.8) | 910 (1.9) | 13.4 (2.7) | 2.5e+03 (1.5) |
| omp mesh | 21 (0.51) | 1.22 (0.45) | 202 (0.8) | 9.15 (1) | 680 (1.8) | 850 (1.7) | 8.35 (1.7) | 2.62e+03 (1.6) |
| omp mesh-c64 |  |  |  |  |  |  | 505 (1e+02) |  |
| omp ff-mesh | 18.9 (0.46) | 2.28 (0.84) |  |  |  |  |  |  |
| tbb locked | 29.8 (0.72) | 1.35 (0.5) | 236 (0.94) | 8.76 (0.99) | 180 (0.49) | 1.05e+03 (2.1) | 4.95 (1) | 2.99e+03 (1.8) |
| tbb locked-std | 42.2 (1) | 2.86 (1.1) | 236 (0.94) | 8.84 (1) | 180 (0.49) | 900 (1.8) | 4.9 (0.99) | 2.13e+03 (1.3) |
| tbb inbox | 75.2 (1.8) | 5.49 (2) | 299 (1.2) | 8.75 (0.99) | 190 (0.51) | 590 (1.2) | 4.58 (0.92) | 1.74e+03 (1.1) |
| tbb lanes | 13.4 (0.32) | 5.42 (2) | 2.3e+03 (9.2) | 16.4 (1.8) | 170 (0.46) | 750 (1.5) | 12.4 (2.5) | 2.83e+03 (1.7) |
| tbb mesh | 20.2 (0.49) | 1.24 (0.46) | 184 (0.73) | 8.99 (1) | 180 (0.49) | 1.02e+03 (2.1) | 8.35 (1.7) | 2.62e+03 (1.6) |
| tbb mesh-c64 |  |  |  |  |  |  | 512 (1e+02) |  |
| tbb ff-mesh | 19.6 (0.48) | 2.25 (0.83) |  |  |  |  |  |  |
| ff locked | 16.3 (0.39) | 1.73 (0.64) | 232 (0.92) | 8.8 (0.99) | 1.55e+04 (42) | 1.58e+04 (32) | 4.81 (0.97) | 4.67e+04 (29) |
| ff locked-std | 43.1 (1) | 2.82 (1) | 266 (1.1) | 8.93 (1) | 1.57e+04 (42) | 1.58e+04 (32) | 4.92 (0.99) | 4.66e+04 (29) |
| ff inbox | 64 (1.5) | 4.06 (1.5) | 293 (1.2) | 8.91 (1) | 1.56e+04 (42) | 1.59e+04 (32) | 5.71 (1.2) | 4.75e+04 (29) |
| ff lanes | 14.4 (0.35) | 5.63 (2.1) | 2.31e+03 (9.2) | 16 (1.8) | 1.6e+04 (43) | 1.6e+04 (33) | 11.9 (2.4) | 2.05e+04 (13) |
| ff mesh | 22.2 (0.54) | 1.34 (0.49) | 204 (0.81) | 9.15 (1) | 1.62e+04 (44) | 1.6e+04 (33) | 8.24 (1.7) | 4.8e+04 (30) |
| ff mesh-c64 |  |  |  |  |  |  | 482 (97) |  |
| ff ff-mesh | 19.9 (0.48) | 2.52 (0.93) |  |  |  |  |  |  |

**parallel sort uint64 t4** (noise A/A at most 2%)

| | random, n = 1000000 | sorted, n = 1000000 | reversed, n = 1000000 | few, n = 1000000 | organ, n = 1000000 | runs16, n = 1000000 | random, n = 10000000 | sorted, n = 10000000 | reversed, n = 10000000 | few, n = 10000000 | organ, n = 10000000 | runs16, n = 10000000 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| tbb::parallel_sort | 18.6 | 0.122 | 2.72 | 9.4 | 6.96 | 8.97 | 20.9 | 0.208 | 4.41 | 9.91 | 8.66 | 10.3 |
| ADS::sort pool | 5.51 (0.3) | 0.125 (1) | 0.423 (0.16) | 0.454 (0.048) | 1.43 (0.21) | 2.83 (0.32) | 3.24 (0.16) | 0.199 (0.95) | 0.388 (0.088) | 0.573 (0.058) | 1.49 (0.17) | 3.17 (0.31) |
| ADS::sort FastFlow | 3.14 (0.17) | 0.138 (1.1) | 0.409 (0.15) | 0.776 (0.083) | 1.44 (0.21) | 3.67 (0.41) | 4.36 (0.21) | 0.201 (0.96) | 0.429 (0.097) | 0.926 (0.093) | 1.64 (0.19) | 4.01 (0.39) |
| ADS::sort OpenMP | 2.08 (0.11) | 0.106 (0.87) | 0.394 (0.14) | 0.45 (0.048) | 1.43 (0.21) | 2.86 (0.32) | 3.14 (0.15) | 0.206 (0.99) | 0.469 (0.11) | 1.18 (0.12) | 1.76 (0.2) | 3.21 (0.31) |
| ADS::sort TBB | 7.32 (0.39) | 0.129 (1.1) | 0.65 (0.24) | 0.466 (0.05) | 1.42 (0.2) | 2.89 (0.32) | 3.07 (0.15) | 0.216 (1) | 1 (0.23) | 0.942 (0.095) | 2.41 (0.28) | 3.21 (0.31) |
| ADS::learnedSort pool | 6.51 (0.35) | 1.36 (11) | 2.2 (0.81) | 0.483 (0.051) | 2.29 (0.33) | 2.64 (0.29) | 3.25 (0.16) | 1.42 (6.8) | 2.43 (0.55) | 0.612 (0.062) | 2.5 (0.29) | 2.21 (0.21) |
| std::sort(par) | 16.8 (0.91) | 0.986 (8.1) | 1.76 (0.65) | 6.46 (0.69) | 1.61 (0.23) | 2.1 (0.23) | 22.3 (1.1) | 1.33 (6.4) | 4.97 (1.1) | 9.7 (0.98) | 3.93 (0.45) | 4.15 (0.4) |
| __gnu_parallel::sort | 14 (0.75) | 2.01 (16) | 1.43 (0.53) | 4.96 (0.53) | 2.08 (0.3) | 7.91 (0.88) | 16.3 (0.78) | 3.3 (16) | 2.55 (0.58) | 5.7 (0.58) | 3.24 (0.37) | 11.9 (1.2) |
| ips4o::parallel::sort | 5.5 (0.3) | 0.137 (1.1) | 4.94 (1.8) | 1.01 (0.11) | 4.64 (0.67) | 5.44 (0.61) | 5.99 (0.29) | 0.28 (1.3) | 5.43 (1.2) | 1.15 (0.12) | 5.23 (0.6) | 5.97 (0.58) |
| ips2ra::parallel::sort | 3.32 (0.18) | 1.45 (12) | 1.72 (0.63) | 0.661 (0.07) | 1.97 (0.28) | 2.36 (0.26) | 5.08 (0.24) | 1.49 (7.2) | 1.78 (0.4) | 1.3 (0.13) | 2.06 (0.24) | 2.47 (0.24) |
| ff_DC mergesort (ADS leaves) | 10.8 (0.58) | 1.9 (16) | 1.76 (0.65) | 2.46 (0.26) | 2.08 (0.3) | 2.76 (0.31) | 15.5 (0.74) | 7.54 (36) | 7.39 (1.7) | 7.75 (0.78) | 7.44 (0.86) | 7.71 (0.75) |
| parlay::sort_inplace | 16 (0.86) | 8.8 (72) | 9.67 (3.6) | 3.21 (0.34) | 11.1 (1.6) | 12.4 (1.4) | 16.1 (0.77) | 8.35 (40) | 9.19 (2.1) | 3.24 (0.33) | 10.4 (1.2) | 11.8 (1.1) |
| parlay::integer_sort_inplace | 10.4 (0.56) | 1.91 (16) | 1.82 (0.67) | 0.998 (0.11) | 1.98 (0.28) | 2.1 (0.23) | 4.03 (0.19) | 3.35 (16) | 3.24 (0.73) | 1.78 (0.18) | 3.61 (0.42) | 3.35 (0.32) |

**parallel sort double t4** (noise A/A at most 4%)

| | random, n = 1000000 | sorted, n = 1000000 | reversed, n = 1000000 | few, n = 1000000 | organ, n = 1000000 | runs16, n = 1000000 | random, n = 10000000 | sorted, n = 10000000 | reversed, n = 10000000 | few, n = 10000000 | organ, n = 10000000 | runs16, n = 10000000 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| tbb::parallel_sort | 23.9 | 0.157 | 2.82 | 12 | 8.33 | 11.9 | 28.5 | 0.264 | 4.09 | 12.6 | 10.6 | 13.7 |
| ADS::sort pool | 2.87 (0.12) | 0.111 (0.71) | 0.369 (0.13) | 0.963 (0.08) | 1.92 (0.23) | 4.7 (0.4) | 3.65 (0.13) | 0.198 (0.75) | 0.432 (0.11) | 1.07 (0.085) | 1.95 (0.18) | 5.03 (0.37) |
| ADS::sort FastFlow | 3.83 (0.16) | 0.137 (0.87) | 0.214 (0.076) | 1.27 (0.11) | 2.04 (0.24) | 6.17 (0.52) | 5.07 (0.18) | 0.201 (0.76) | 0.423 (0.1) | 1.39 (0.11) | 2.22 (0.21) | 6.49 (0.47) |
| ADS::sort OpenMP | 2.82 (0.12) | 0.106 (0.67) | 0.248 (0.088) | 0.971 (0.081) | 1.85 (0.22) | 4.72 (0.4) | 3.68 (0.13) | 0.205 (0.78) | 0.408 (0.1) | 1.75 (0.14) | 1.96 (0.18) | 5.06 (0.37) |
| ADS::sort TBB | 5.09 (0.21) | 0.196 (1.2) | 0.358 (0.13) | 1.67 (0.14) | 1.72 (0.21) | 4.71 (0.4) | 3.69 (0.13) | 0.214 (0.81) | 0.452 (0.11) | 1.88 (0.15) | 2.99 (0.28) | 5.05 (0.37) |
| ADS::learnedSort pool | 3.04 (0.13) | 1.69 (11) | 2.52 (0.89) | 1.03 (0.086) | 2.65 (0.32) | 3.07 (0.26) | 3.68 (0.13) | 1.77 (6.7) | 2.75 (0.67) | 1.12 (0.089) | 2.83 (0.27) | 2.66 (0.19) |
| std::sort(par) | 23.8 (0.99) | 0.963 (6.1) | 1.96 (0.7) | 8.33 (0.69) | 1.68 (0.2) | 2.07 (0.17) | 30.3 (1.1) | 1.69 (6.4) | 5.19 (1.3) | 11.8 (0.94) | 3.91 (0.37) | 4.07 (0.3) |
| __gnu_parallel::sort | 20.6 (0.86) | 1.99 (13) | 1.57 (0.56) | 6.7 (0.56) | 2.02 (0.24) | 10.1 (0.85) | 24 (0.84) | 3.19 (12) | 2.63 (0.64) | 7.39 (0.59) | 3.12 (0.29) | 14.4 (1.1) |
| ips4o::parallel::sort | 7.06 (0.3) | 0.0832 (0.53) | 5.77 (2) | 1.28 (0.11) | 5.68 (0.68) | 7.06 (0.59) | 7.73 (0.27) | 0.203 (0.77) | 6.39 (1.6) | 1.4 (0.11) | 6.38 (0.6) | 7.7 (0.56) |
| ff_DC mergesort (ADS leaves) | 13.6 (0.57) | 2.11 (13) | 1.95 (0.69) | 2.73 (0.23) | 2.12 (0.25) | 2.59 (0.22) | 18.3 (0.64) | 7.36 (28) | 7.4 (1.8) | 7.7 (0.61) | 7.39 (0.7) | 7.69 (0.56) |
| parlay::sort_inplace | 21.8 (0.91) | 9.99 (64) | 10.9 (3.9) | 3.42 (0.28) | 13.2 (1.6) | 15.5 (1.3) | 21.5 (0.75) | 9.03 (34) | 10.1 (2.5) | 3.41 (0.27) | 11.9 (1.1) | 14.4 (1.1) |

**parallel sort string t4** (noise A/A at most 10%)

| | random, n = 100000 | sorted, n = 100000 | reversed, n = 100000 | few, n = 100000 | organ, n = 100000 | runs16, n = 100000 | random, n = 1000000 | sorted, n = 1000000 | reversed, n = 1000000 | few, n = 1000000 | organ, n = 1000000 | runs16, n = 1000000 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| tbb::parallel_sort | 80.2 | 71.4 | 72.7 | 54 | 71.2 | 72 | 65.9 | 64.1 | 59.1 | 51.4 | 63.6 | 58.1 |
| ADS::sort pool | 11.7 (0.15) | 11.3 (0.16) | 11.4 (0.16) | 12.2 (0.23) | 12.5 (0.18) | 11.5 (0.16) | 19.5 (0.3) | 18.4 (0.29) | 18.8 (0.32) | 14.1 (0.27) | 20.8 (0.33) | 18.9 (0.32) |
| ADS::sort FastFlow | 13.7 (0.17) | 13.5 (0.19) | 13.5 (0.19) | 11.9 (0.22) | 14.8 (0.21) | 13.4 (0.19) | 24.2 (0.37) | 23.2 (0.36) | 23.3 (0.39) | 16.6 (0.32) | 26.4 (0.41) | 23.4 (0.4) |
| ADS::sort OpenMP | 11.2 (0.14) | 10.9 (0.15) | 10.9 (0.15) | 12.1 (0.22) | 11.9 (0.17) | 11 (0.15) | 18.7 (0.28) | 17.5 (0.27) | 17.6 (0.3) | 20.9 (0.41) | 19.9 (0.31) | 18.1 (0.31) |
| ADS::sort TBB | 18.8 (0.23) | 18.6 (0.26) | 19.2 (0.26) | 18.5 (0.34) | 20.2 (0.28) | 18.9 (0.26) | 28.8 (0.44) | 27.9 (0.44) | 27.9 (0.47) | 22.6 (0.44) | 31.2 (0.49) | 28 (0.48) |
| std::sort(par) | 75.3 (0.94) | 51.5 (0.72) | 51.5 (0.71) | 51.2 (0.95) | 58.5 (0.82) | 61.3 (0.85) | 78.8 (1.2) | 54.6 (0.85) | 54.7 (0.93) | 35.1 (0.68) | 54.4 (0.85) | 57.3 (0.99) |
| __gnu_parallel::sort | 53.1 (0.66) | 46.6 (0.65) | 47.1 (0.65) | 35.7 (0.66) | 48.3 (0.68) | 49.6 (0.69) | 90.4 (1.4) | 80.8 (1.3) | 83.1 (1.4) | 61.5 (1.2) | 81.5 (1.3) | 85.2 (1.5) |
| ips4o::parallel::sort | 28.9 (0.36) | 29 (0.41) | 29.8 (0.41) | 10.5 (0.19) | 29.4 (0.41) | 29.7 (0.41) | 38.1 (0.58) | 37 (0.58) | 37.4 (0.63) | 19.8 (0.39) | 37.1 (0.58) | 37.8 (0.65) |
| ff_DC mergesort (ADS leaves) | 77.2 (0.96) | 64.1 (0.9) | 64.9 (0.89) | 63.6 (1.2) | 65.7 (0.92) | 64.5 (0.89) | 82 (1.2) | 66.1 (1) | 66.1 (1.1) | 66.1 (1.3) | 67.3 (1.1) | 67.8 (1.2) |
| parlay::sort_inplace | 49.6 (0.62) | 48.3 (0.68) | 47.4 (0.65) | 22.9 (0.42) | 47.7 (0.67) | 47.4 (0.66) | 59.7 (0.91) | 56.1 (0.88) | 56.6 (0.96) | 39.4 (0.77) | 56 (0.88) | 58.2 (1) |

**parallel stableSort uint64 t4** (noise A/A at most 15%)

| | random, n = 1000000 | sorted, n = 1000000 | reversed, n = 1000000 | few, n = 1000000 | organ, n = 1000000 | runs16, n = 1000000 | random, n = 10000000 | sorted, n = 10000000 | reversed, n = 10000000 | few, n = 10000000 | organ, n = 10000000 | runs16, n = 10000000 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| std::stable_sort(par) | 17.2 | 1.05 | 2.88 | 7.6 | 2.22 | 2.16 | 22.6 | 1.16 | 5.87 | 10.7 | 4.29 | 3.95 |
| ff_DC mergesort (ADS leaves) | 10.7 (0.62) | 1.97 (1.9) | 1.97 (0.68) | 2.35 (0.31) | 2.03 (0.91) | 2.56 (1.2) | 15.6 (0.69) | 7.54 (6.5) | 7.39 (1.3) | 7.76 (0.72) | 7.44 (1.7) | 7.74 (2) |
| parlay::integer_sort_inplace | 5.53 (0.32) | 1.92 (1.8) | 1.84 (0.64) | 1.02 (0.13) | 1.95 (0.88) | 2.08 (0.96) | 4.05 (0.18) | 2.51 (2.2) | 3.41 (0.58) | 1.78 (0.17) | 4 (0.93) | 3.35 (0.85) |
| ADS::stableSort pool | 2.38 (0.14) | 0.111 (0.11) | 0.385 (0.13) | 0.547 (0.072) | 1.22 (0.55) | 2.87 (1.3) | 3.22 (0.14) | 0.198 (0.17) | 0.4 (0.068) | 0.695 (0.065) | 1.5 (0.35) | 3.18 (0.81) |
| ADS::stableSort FastFlow | 3 (0.17) | 0.138 (0.13) | 0.395 (0.14) | 0.613 (0.081) | 1.43 (0.64) | 3.67 (1.7) | 4.28 (0.19) | 0.202 (0.17) | 0.426 (0.073) | 0.758 (0.071) | 1.66 (0.39) | 4.01 (1) |
| ADS::stableSort OpenMP | 2.07 (0.12) | 0.105 (0.1) | 0.382 (0.13) | 0.454 (0.06) | 1.43 (0.64) | 2.86 (1.3) | 3.18 (0.14) | 0.206 (0.18) | 0.448 (0.076) | 0.912 (0.085) | 1.52 (0.35) | 3.2 (0.81) |
| ADS::stableSort TBB | 2.34 (0.14) | 0.128 (0.12) | 0.368 (0.13) | 0.461 (0.061) | 1.4 (0.63) | 2.85 (1.3) | 3.2 (0.14) | 0.216 (0.19) | 0.476 (0.081) | 0.925 (0.086) | 2.18 (0.51) | 3.2 (0.81) |
| ADS::learnedStableSort pool | 2.45 (0.14) | 1.41 (1.3) | 2.26 (0.78) | 0.5 (0.066) | 2.35 (1.1) | 2.69 (1.2) | 3.32 (0.15) | 1.49 (1.3) | 2.5 (0.43) | 0.617 (0.057) | 2.55 (0.59) | 2.27 (0.57) |
| __gnu_parallel::stable_sort | 16.3 (0.95) | 2.44 (2.3) | 2.94 (1) | 7.37 (0.97) | 3 (1.4) | 2.67 (1.2) | 19.5 (0.87) | 5.57 (4.8) | 6.45 (1.1) | 9.43 (0.88) | 5.91 (1.4) | 5.74 (1.5) |
| parlay::stable_sort_inplace | 24 (1.4) | 6.45 (6.1) | 10.3 (3.6) | 12.6 (1.7) | 7.92 (3.6) | 6.76 (3.1) | 33 (1.5) | 7.73 (6.7) | 12.5 (2.1) | 13.7 (1.3) | 10.7 (2.5) | 8.2 (2.1) |

**parallel stableSort double t4** (noise A/A at most 12%)

| | random, n = 1000000 | sorted, n = 1000000 | reversed, n = 1000000 | few, n = 1000000 | organ, n = 1000000 | runs16, n = 1000000 | random, n = 10000000 | sorted, n = 10000000 | reversed, n = 10000000 | few, n = 10000000 | organ, n = 10000000 | runs16, n = 10000000 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| std::stable_sort(par) | 23.3 | 1.26 | 2.98 | 9.32 | 2.34 | 2.33 | 29.6 | 1.78 | 6.03 | 12.3 | 4.39 | 4.15 |
| ff_DC mergesort (ADS leaves) | 13.6 (0.58) | 2.01 (1.6) | 1.97 (0.66) | 2.71 (0.29) | 2.14 (0.91) | 2.62 (1.1) | 18.2 (0.62) | 7.4 (4.2) | 7.37 (1.2) | 7.7 (0.62) | 7.4 (1.7) | 7.68 (1.9) |
| ADS::stableSort pool | 3.19 (0.14) | 0.124 (0.099) | 0.269 (0.09) | 2.02 (0.22) | 1.84 (0.79) | 4.69 (2) | 3.73 (0.13) | 0.199 (0.11) | 0.39 (0.065) | 2.36 (0.19) | 1.95 (0.44) | 5.03 (1.2) |
| ADS::stableSort FastFlow | 3.83 (0.16) | 0.156 (0.12) | 0.274 (0.092) | 2.56 (0.27) | 2.07 (0.88) | 6.2 (2.7) | 5.08 (0.17) | 0.202 (0.11) | 0.429 (0.071) | 2.97 (0.24) | 2.25 (0.51) | 6.48 (1.6) |
| ADS::stableSort OpenMP | 2.89 (0.12) | 0.119 (0.094) | 0.281 (0.094) | 1.94 (0.21) | 1.88 (0.8) | 4.74 (2) | 3.7 (0.12) | 0.209 (0.12) | 0.465 (0.077) | 2.3 (0.19) | 1.95 (0.44) | 5.06 (1.2) |
| ADS::stableSort TBB | 5.17 (0.22) | 0.227 (0.18) | 0.396 (0.13) | 2.85 (0.31) | 1.84 (0.79) | 4.72 (2) | 3.83 (0.13) | 0.248 (0.14) | 0.445 (0.074) | 3.97 (0.32) | 3.01 (0.69) | 5.06 (1.2) |
| ADS::learnedStableSort pool | 3.16 (0.14) | 1.62 (1.3) | 1.65 (0.55) | 2.11 (0.23) | 1.79 (0.76) | 2.91 (1.2) | 3.75 (0.13) | 1.71 (0.96) | 1.7 (0.28) | 2.36 (0.19) | 1.79 (0.41) | 2.43 (0.59) |
| __gnu_parallel::stable_sort | 21.9 (0.94) | 2.49 (2) | 2.94 (0.99) | 8.97 (0.96) | 2.97 (1.3) | 2.7 (1.2) | 26.1 (0.88) | 5.61 (3.2) | 6.36 (1.1) | 11 (0.89) | 6.01 (1.4) | 5.71 (1.4) |
| parlay::stable_sort_inplace | 32.5 (1.4) | 6.4 (5.1) | 9.5 (3.2) | 18.1 (1.9) | 9.13 (3.9) | 7.33 (3.1) | 42.1 (1.4) | 7.57 (4.3) | 14.4 (2.4) | 20.7 (1.7) | 11.3 (2.6) | 8.35 (2) |

**parallel stableSort string t4** (noise A/A at most 5%)

| | random, n = 100000 | sorted, n = 100000 | reversed, n = 100000 | few, n = 100000 | organ, n = 100000 | runs16, n = 100000 | random, n = 1000000 | sorted, n = 1000000 | reversed, n = 1000000 | few, n = 1000000 | organ, n = 1000000 | runs16, n = 1000000 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| std::stable_sort(par) | 75.1 | 40 | 43.3 | 52.4 | 43.6 | 48.3 | 80.8 | 44.8 | 40.3 | 34.8 | 41.5 | 50 |
| ff_DC mergesort (ADS leaves) | 77.1 (1) | 64.6 (1.6) | 64.3 (1.5) | 63.2 (1.2) | 65 (1.5) | 64.2 (1.3) | 81.7 (1) | 66.6 (1.5) | 66.7 (1.7) | 66.5 (1.9) | 66.5 (1.6) | 69.4 (1.4) |
| ADS::stableSort pool | 11 (0.15) | 10.7 (0.27) | 10.8 (0.25) | 11.7 (0.22) | 11.8 (0.27) | 10.7 (0.22) | 18.6 (0.23) | 17.6 (0.39) | 17.6 (0.44) | 13.4 (0.39) | 20.3 (0.49) | 18.2 (0.36) |
| ADS::stableSort FastFlow | 13.1 (0.17) | 12.9 (0.32) | 12.8 (0.3) | 11.9 (0.23) | 14.4 (0.33) | 12.9 (0.27) | 24 (0.3) | 23.1 (0.51) | 23.1 (0.57) | 16.7 (0.48) | 26.6 (0.64) | 23.1 (0.46) |
| ADS::stableSort OpenMP | 11.4 (0.15) | 11 (0.27) | 11 (0.25) | 12.1 (0.23) | 12.1 (0.28) | 11.1 (0.23) | 18.8 (0.23) | 17.5 (0.39) | 22.7 (0.56) | 18.7 (0.54) | 19.8 (0.48) | 18.1 (0.36) |
| ADS::stableSort TBB | 18.5 (0.25) | 18.6 (0.46) | 19.2 (0.44) | 18.4 (0.35) | 20.3 (0.47) | 18.9 (0.39) | 28.8 (0.36) | 27.9 (0.62) | 27.9 (0.69) | 22.6 (0.65) | 31.1 (0.75) | 28 (0.56) |
| __gnu_parallel::stable_sort | 55.7 (0.74) | 30.1 (0.75) | 30.6 (0.71) | 37.2 (0.71) | 31.4 (0.72) | 35 (0.72) | 112 (1.4) | 71.4 (1.6) | 73.8 (1.8) | 76.9 (2.2) | 71.4 (1.7) | 78.6 (1.6) |
| parlay::stable_sort_inplace | 55.4 (0.74) | 34.6 (0.86) | 34.9 (0.81) | 35.3 (0.67) | 36 (0.83) | 39.3 (0.81) | 94.4 (1.2) | 53.3 (1.2) | 58.4 (1.4) | 43.4 (1.2) | 52.2 (1.3) | 58.6 (1.2) |

**parallel reduce t4** (noise A/A at most 3%)

| | uint64, n = 1000000 | uint64, n = 10000000 |
|---|---|---|
| tbb::parallel_reduce | 0.04 | 0.198 |
| ADS::parallelReduce pool | 0.0283 (0.71) | 0.197 (1) |
| ADS::parallelReduce FastFlow | 0.0336 (0.84) | 0.198 (1) |
| ADS::parallelReduce OpenMP | 0.0304 (0.76) | 0.198 (1) |
| ADS::parallelReduce TBB | 0.0369 (0.92) | 0.198 (1) |
| std::reduce(par) | 0.0523 (1.3) | 0.199 (1) |
| omp reduction | 0.0237 (0.59) | 0.197 (1) |
| parlay::reduce | 0.0501 (1.3) | 0.198 (1) |
| ff::ParallelForReduce | 0.148 (3.7) | 0.2 (1) |

**parallel scan t4** (noise A/A at most 4%)

| | uint64, n = 1000000 | uint64, n = 10000000 |
|---|---|---|
| tbb::parallel_scan | 0.197 | 0.525 |
| ADS::parallelInclusiveScan pool | 0.164 (0.83) | 0.241 (0.46) |
| ADS::parallelInclusiveScan FastFlow | 0.182 (0.92) | 0.249 (0.47) |
| ADS::parallelInclusiveScan OpenMP | 0.143 (0.72) | 0.297 (0.57) |
| ADS::parallelInclusiveScan TBB | 0.145 (0.74) | 0.303 (0.58) |
| std::inclusive_scan(par) | 0.141 (0.72) | 0.378 (0.72) |
| omp scan | 0.16 (0.81) | 0.54 (1) |
| parlay::scan_inclusive_inplace | 0.153 (0.78) | 0.405 (0.77) |

**parallel map t4** (noise A/A at most 4%)

| | uint64, n = 1000000 | uint64, n = 10000000 |
|---|---|---|
| tbb::parallel_for | 0.0598 | 0.216 |
| ADS::parallelForBlocks pool | 0.0388 (0.65) | 0.208 (0.96) |
| ADS::parallelForBlocks FastFlow | 0.0487 (0.81) | 0.247 (1.1) |
| ADS::parallelForBlocks OpenMP | 0.0392 (0.66) | 0.218 (1) |
| ADS::parallelForBlocks TBB | 0.0477 (0.8) | 0.225 (1) |
| std::for_each(par) | 0.0512 (0.86) | 0.225 (1) |
| omp for | 0.0379 (0.63) | 0.208 (0.96) |
| parlay::parallel_for | 0.294 (4.9) | 0.428 (2) |
| ff::ParallelFor | 0.266 (4.4) | 0.267 (1.2) |

**parallel merge t4** (noise A/A at most 1%)

| | k4, n = 1000000 | k64, n = 1000000 | k4, n = 10000000 | k64, n = 10000000 |
|---|---|---|---|---|
| __gnu_parallel::stable_multiway_merge | 1.33 | 8.55 | 1.32 | 8.49 |
| ADS::multiwayMerge pool | 1.19 (0.89) | 3.93 (0.46) | 1.19 (0.9) | 3.67 (0.43) |
| ADS::multiwayMerge FastFlow | 1.57 (1.2) | 5.07 (0.59) | 1.57 (1.2) | 4.85 (0.57) |
| ADS::multiwayMerge OpenMP | 1.19 (0.89) | 3.93 (0.46) | 1.18 (0.89) | 3.66 (0.43) |
| ADS::multiwayMerge TBB | 1.2 (0.9) | 3.91 (0.46) | 1.18 (0.89) | 3.66 (0.43) |
| tlx::stable_parallel_multiway_merge | 1.33 (1) | 7.72 (0.9) | 1.33 (1) | 7.87 (0.93) |

**parallel spmv t4** (noise A/A at most 20%)

| | uniform, n = 799972 | powerlaw, n = 1131591 | uniform, n = 7999971 | powerlaw, n = 11315130 |
|---|---|---|---|---|
| tbb::parallel_for rows | 0.225 | 0.314 | 0.515 | 0.608 |
| Eigen::SparseMatrix | 0.313 (1.4) | 0.433 (1.4) | 0.514 (1) | 0.588 (0.97) |
| ADS::CsrMatrix pool | 0.293 (1.3) | 0.287 (0.91) | 0.389 (0.75) | 0.408 (0.67) |
| ADS::CsrMatrix FastFlow | 0.294 (1.3) | 0.358 (1.1) | 0.502 (0.97) | 0.536 (0.88) |
| ADS::CsrMatrix OpenMP | 0.297 (1.3) | 0.276 (0.88) | 0.383 (0.74) | 0.409 (0.67) |
| ADS::CsrMatrix TBB | 0.244 (1.1) | 0.307 (0.98) | 0.651 (1.3) | 0.685 (1.1) |
| ADS::SellMatrix pool | 0.195 (0.87) | 0.232 (0.74) | 0.351 (0.68) | 0.448 (0.74) |
| ADS::SellMatrix FastFlow | 0.243 (1.1) | 0.299 (0.95) | 0.442 (0.86) | 0.534 (0.88) |
| ADS::SellMatrix OpenMP | 0.185 (0.82) | 0.233 (0.74) | 0.364 (0.71) | 0.444 (0.73) |
| ADS::SellMatrix TBB | 0.196 (0.87) | 0.225 (0.72) | 0.547 (1.1) | 0.646 (1.1) |
| omp for rows | 0.237 (1.1) | 0.288 (0.92) | 0.442 (0.86) | 0.454 (0.75) |
| parlay::parallel_for rows | 0.265 (1.2) | 0.311 (0.99) | 0.534 (1) | 0.632 (1) |

**parallel gemm t4** (noise A/A at most 0%)

| | double, n = 1073741824 | double, n = 8589934592 |
|---|---|---|
| OpenBLAS dgemm | 0.0091 | 0.0092 |
| ADS::gemm pool | 0.0047 (0.52) | 0.0046 (0.5) |
| ADS::gemm FastFlow | 0.0047 (0.52) | 0.0046 (0.5) |
| ADS::gemm OpenMP | 0.0047 (0.52) | 0.0046 (0.5) |
| ADS::gemm TBB | 0.0047 (0.52) | 0.0046 (0.5) |
| Eigen::Matrix | 0.0114 (1.3) | 0.0114 (1.2) |

**parallel bfs t4** (noise A/A at most 6%)

| | uniform, n = 2097108 | kronecker, n = 2096224 | uniform, n = 16777176 | kronecker, n = 16775310 |
|---|---|---|---|---|
| gapbs DOBFS | 0.248 | 0.137 | 0.204 | 0.128 |
| parlay BFS_ligra | 0.773 (3.1) | 0.665 (4.9) | 0.694 (3.4) | 0.341 (2.7) |
| ADS::bfsDistances pool | 0.551 (2.2) | 0.232 (1.7) | 0.331 (1.6) | 0.143 (1.1) |
| ADS::bfsDistances FastFlow | 0.261 (1.1) | 0.107 (0.78) | 0.293 (1.4) | 0.178 (1.4) |
| ADS::bfsDistances OpenMP | 0.241 (0.97) | 0.157 (1.1) | 0.23 (1.1) | 0.144 (1.1) |
| ADS::bfsDistances TBB | 0.56 (2.3) | 0.254 (1.9) | 0.383 (1.9) | 0.149 (1.2) |

**parallel cc t4** (noise A/A at most 1%)

| | uniform, n = 2097108 | kronecker, n = 2096224 | uniform, n = 16777176 | kronecker, n = 16775310 |
|---|---|---|---|---|
| gapbs Afforest | 0.555 | 0.868 | 0.594 | 1.07 |
| gapbs ShiloachVishkin | 0.878 (1.6) | 1.61 (1.9) | 1.13 (1.9) | 2.02 (1.9) |
| ADS::connectedComponents pool | 0.301 (0.54) | 0.619 (0.71) | 0.339 (0.57) | 0.367 (0.34) |
| ADS::connectedComponents FastFlow | 0.312 (0.56) | 0.492 (0.57) | 0.322 (0.54) | 0.486 (0.45) |
| ADS::connectedComponents OpenMP | 0.261 (0.47) | 0.512 (0.59) | 0.255 (0.43) | 0.373 (0.35) |
| ADS::connectedComponents TBB | 0.51 (0.92) | 0.688 (0.79) | 0.394 (0.66) | 0.433 (0.41) |

**parallel sssp t4** (noise A/A at most 1%)

| | uniform, n = 2097108 | kronecker, n = 2096224 | grid, n = 261120 | uniform, n = 33554382 | kronecker, n = 33552010 | grid, n = 4190208 |
|---|---|---|---|---|---|---|
| ADS::deltaStepping pool | 1.68 | 2.58 | 7.88 | 3.08 | 1.75 | 7.94 |
| gapbs DeltaStep | 1.85 (1.1) | 2 (0.78) | 5.74 (0.73) | 4 (1.3) | 3.32 (1.9) | 7.42 (0.93) |
| parlay bucketed_dijkstra | 10 (6) | 5.11 (2) | 5.56e+03 (7.1e+02) | 4.45 (1.4) | 2.64 (1.5) | 6.63e+03 (8.3e+02) |
| ADS::deltaStepping FastFlow | 2.12 (1.3) | 1.93 (0.75) | 6.29 (0.8) | 4.02 (1.3) | 2.24 (1.3) | 9.98 (1.3) |
| ADS::deltaStepping OpenMP | 1.68 (1) | 2.63 (1) | 5.34 (0.68) | 3.06 (0.99) | 1.73 (0.99) | 7.94 (1) |
| ADS::deltaStepping TBB | 1.67 (0.99) | 2.55 (0.99) | 7.91 (1) | 3.01 (0.98) | 1.74 (0.99) | 7.99 (1) |
| ADS::rhoStepping pool | 7.05 (4.2) | 2.56 (0.99) | 90.9 (12) | 13.2 (4.3) | 2.48 (1.4) | 43.7 (5.5) |
| ADS::rhoStepping FastFlow | 9.29 (5.5) | 2.81 (1.1) | 108 (14) | 18 (5.9) | 3.23 (1.8) | 52.5 (6.6) |
| ADS::rhoStepping OpenMP | 7.14 (4.2) | 2.51 (0.97) | 94.2 (12) | 13.3 (4.3) | 2.52 (1.4) | 44.7 (5.6) |
| ADS::rhoStepping TBB | 7.23 (4.3) | 2.24 (0.87) | 95.6 (12) | 13.4 (4.4) | 2.51 (1.4) | 44.7 (5.6) |
| ADS::deltaStepping interleaved pool | 1.63 (0.97) | 1.5 (0.58) | 5.09 (0.65) | 2.91 (0.94) | 1.63 (0.93) | 7.37 (0.93) |
| ADS::deltaStepping interleaved FastFlow | 2.04 (1.2) | 1.87 (0.72) | 6.07 (0.77) | 3.86 (1.3) | 2.12 (1.2) | 9.56 (1.2) |
| ADS::deltaStepping interleaved OpenMP | 1.62 (0.96) | 2.46 (0.95) | 5.11 (0.65) | 2.92 (0.95) | 1.67 (0.95) | 7.34 (0.92) |
| ADS::deltaStepping interleaved TBB | 1.63 (0.97) | 1.8 (0.7) | 6.19 (0.79) | 2.96 (0.96) | 1.64 (0.94) | 7.33 (0.92) |
| ADS::rhoStepping interleaved pool | 6.97 (4.1) | 2.52 (0.98) | 91.5 (12) | 12.5 (4.1) | 2.42 (1.4) | 42.4 (5.3) |
| ADS::rhoStepping interleaved FastFlow | 9.19 (5.5) | 2.78 (1.1) | 107 (14) | 17.2 (5.6) | 3.07 (1.8) | 51.1 (6.4) |
| ADS::rhoStepping interleaved OpenMP | 7.1 (4.2) | 2.53 (0.98) | 92.9 (12) | 12.8 (4.1) | 2.39 (1.4) | 42.4 (5.3) |
| ADS::rhoStepping interleaved TBB | 7.18 (4.3) | 2.51 (0.97) | 94 (12) | 13.1 (4.2) | 2.36 (1.3) | 42.3 (5.3) |

**parallel build rank/select t4** (noise A/A at most 1%)

| | 50%, n = 64000000 | 50%, n = 640000000 |
|---|---|---|
| ADS::RankSelect pool | 0.0243 | 0.0542 |
| ADS::RankSelect FastFlow | 0.0307 (1.3) | 0.0677 (1.2) |
| ADS::RankSelect OpenMP | 0.0242 (1) | 0.0544 (1) |
| ADS::RankSelect TBB | 0.0264 (1.1) | 0.0579 (1.1) |
| ADS::CompactRankSelect pool | 0.0037 (0.15) | 0.028 (0.52) |
| ADS::CompactRankSelect FastFlow | 0.0041 (0.17) | 0.0329 (0.61) |
| ADS::CompactRankSelect OpenMP | 0.0044 (0.18) | 0.0271 (0.5) |
| ADS::CompactRankSelect TBB | 0.0035 (0.14) | 0.0267 (0.49) |
| sdsl rank_support_v5+select_support_mcl | 0.275 (11) | 0.338 (6.2) |

**parallel build wavelet matrix t4** (noise A/A at most 1%)

| | 8 bits, n = 1000000 | 16 bits, n = 1000000 | 32 bits, n = 1000000 | 8 bits, n = 10000000 | 16 bits, n = 10000000 | 32 bits, n = 10000000 |
|---|---|---|---|---|---|---|
| ADS::WaveletMatrix pool | 2.98 | 6.18 | 12.2 | 2.73 | 5.88 | 16.5 |
| ADS::WaveletMatrix FastFlow | 3.6 (1.2) | 7.35 (1.2) | 14.6 (1.2) | 3.42 (1.3) | 7.39 (1.3) | 19.6 (1.2) |
| ADS::WaveletMatrix OpenMP | 2.97 (1) | 6.21 (1) | 12.2 (1) | 2.74 (1) | 5.9 (1) | 16.4 (1) |
| ADS::WaveletMatrix TBB | 3.04 (1) | 6.26 (1) | 12.5 (1) | 2.76 (1) | 5.97 (1) | 16.7 (1) |
| ADS::WaveletMatrix narrow pool | 2.98 (1) | 6.21 (1) | 12.4 (1) | 2.6 (0.95) | 5.61 (0.95) | 16.3 (0.99) |
| ADS::WaveletMatrix narrow FastFlow | 3.54 (1.2) | 7.37 (1.2) | 14.7 (1.2) | 3.31 (1.2) | 7.26 (1.2) | 19.6 (1.2) |
| ADS::WaveletMatrix narrow OpenMP | 2.97 (1) | 6.24 (1) | 12.4 (1) | 2.62 (0.96) | 5.74 (0.98) | 16.5 (1) |
| ADS::WaveletMatrix narrow TBB | 3.06 (1) | 6.31 (1) | 13 (1.1) | 2.64 (0.97) | 5.77 (0.98) | 16.5 (1) |
| sdsl::wm_int | 93.5 (31) | 176 (29) | 341 (28) | 94.2 (35) | 179 (30) | 358 (22) |

**parallel build huffman wavelet tree t4** (noise A/A at most 8%)

| | 8 bits skewed, n = 1000000 | 16 bits, n = 1000000 | 8 bits skewed, n = 10000000 | 16 bits, n = 10000000 |
|---|---|---|---|---|
| ADS::HuffmanWaveletTree pool | 4.31 | 48.5 | 4.11 | 32.2 |
| ADS::HuffmanWaveletTree FastFlow | 5.39 (1.3) | 56 (1.2) | 5.37 (1.3) | 38.1 (1.2) |
| ADS::HuffmanWaveletTree OpenMP | 4.32 (1) | 48 (0.99) | 4.13 (1) | 29.9 (0.93) |
| ADS::HuffmanWaveletTree TBB | 5 (1.2) | 53.1 (1.1) | 4.75 (1.2) | 31.5 (0.98) |
| sdsl::wt_huff_int | 22.8 (5.3) | 150 (3.1) | 22.9 (5.6) | 142 (4.4) |

**parallel lcp t4** (noise A/A at most 1%)

| | dna, n = 1000000 | words, n = 1000000 | dna, n = 4000000 | words, n = 4000000 |
|---|---|---|---|---|
| ADS::lcpArrayPhi pool | 3.39 | 2.66 | 3.64 | 2.93 |
| ADS::lcpArrayPhi FastFlow | 4.04 (1.2) | 3.2 (1.2) | 4.55 (1.2) | 3.74 (1.3) |
| ADS::lcpArrayPhi OpenMP | 2.88 (0.85) | 2.35 (0.88) | 3.2 (0.88) | 2.69 (0.92) |
| ADS::lcpArrayPhi TBB | 2.91 (0.86) | 2.37 (0.89) | 3.22 (0.88) | 2.65 (0.9) |
| parlay lcp | 7.01 (2.1) | 4.05 (1.5) | 4.62 (1.3) | 4.52 (1.5) |

**parallel hash insert t4** (noise A/A at most 0%)

| | uint64, n = 1000000 | uint64, n = 4000000 |
|---|---|---|
| ADS::ConcurrentFlatTable | 9.59 | 15.1 |
| ADS::ConcurrentFlatTable (keys only) | 6.56 (0.68) | 12.5 (0.83) |
| ADS::ConcurrentCuckooTable | 11.1 (1.2) | 14.4 (0.96) |
| tbb::concurrent_hash_map | 32.7 (3.4) | 44.8 (3) |
| tbb::concurrent_unordered_map | 71.4 (7.4) | 108 (7.2) |
| libcuckoo::cuckoohash_map | 21.9 (2.3) | 42.1 (2.8) |
| parlay::hashtable (keys only) | 5.46 (0.57) | 8 (0.53) |
| growt uaGrow | 9.16 (0.96) | 15.2 (1) |
| growt usGrow | 14.1 (1.5) | 19.7 (1.3) |

**parallel hash find t4** (noise A/A at most 1%)

| | uint64, n = 1000000 | uint64, n = 4000000 |
|---|---|---|
| ADS::ConcurrentFlatTable | 5.8 | 9.41 |
| ADS::ConcurrentFlatTable (keys only) | 4.01 (0.69) | 8.59 (0.91) |
| ADS::ConcurrentCuckooTable | 5.64 (0.97) | 9.86 (1) |
| tbb::concurrent_hash_map | 11.9 (2.1) | 20 (2.1) |
| tbb::concurrent_unordered_map | 15.6 (2.7) | 27.9 (3) |
| libcuckoo::cuckoohash_map | 8.95 (1.5) | 16.4 (1.7) |
| parlay::hashtable (keys only) | 3.28 (0.57) | 5.4 (0.57) |
| growt uaGrow | 5.45 (0.94) | 9.23 (0.98) |
| growt usGrow | 5.72 (0.99) | 10.3 (1.1) |

**parallel hash find absent t4** (noise A/A at most 4%)

| | uint64, n = 1000000 | uint64, n = 4000000 |
|---|---|---|
| ADS::ConcurrentFlatTable | 2.7 | 3.25 |
| ADS::ConcurrentFlatTable (keys only) | 2.63 (0.97) | 3.2 (0.98) |
| ADS::ConcurrentCuckooTable | 1.78 (0.66) | 2.43 (0.75) |
| tbb::concurrent_hash_map | 11.5 (4.3) | 18.7 (5.8) |
| tbb::concurrent_unordered_map | 18 (6.7) | 32.6 (10) |
| libcuckoo::cuckoohash_map | 7.65 (2.8) | 14.6 (4.5) |
| parlay::hashtable (keys only) | 4.6 (1.7) | 7.68 (2.4) |
| growt uaGrow | 7.6 (2.8) | 13.1 (4) |
| growt usGrow | 7.8 (2.9) | 13.8 (4.3) |

**parallel hash insert grow t4** (noise A/A at most 2%)

| | uint64, n = 1000000 | uint64, n = 4000000 |
|---|---|---|
| ADS::ConcurrentFlatTable | 32.2 | 44.8 |
| ADS::ConcurrentFlatTable (keys only) | 13.5 (0.42) | 26.7 (0.6) |
| ADS::ConcurrentCuckooTable | 25.2 (0.78) | 30.2 (0.67) |
| tbb::concurrent_hash_map | 45.9 (1.4) | 70.9 (1.6) |
| tbb::concurrent_unordered_map | 63.5 (2) | 98.3 (2.2) |
| libcuckoo::cuckoohash_map | 46.2 (1.4) | 70.9 (1.6) |
| growt uaGrow | 21.4 (0.67) | 29.4 (0.66) |
| growt usGrow | 23.5 (0.73) | 29.6 (0.66) |

**parallel hash find-or-insert t4** (noise A/A at most 2%)

| | uint64, n = 1000000 | uint64, n = 4000000 |
|---|---|---|
| ADS::ConcurrentFlatTable | 8.9 | 13.9 |
| ADS::ConcurrentFlatTable (keys only) | 6.04 (0.68) | 11.5 (0.83) |
| ADS::ConcurrentCuckooTable | 12.4 (1.4) | 17.9 (1.3) |
| tbb::concurrent_hash_map | 32 (3.6) | 44 (3.2) |
| tbb::concurrent_unordered_map | 48.7 (5.5) | 75.6 (5.4) |
| libcuckoo::cuckoohash_map | 17.5 (2) | 33.7 (2.4) |
| parlay::hashtable (keys only) | 4.48 (0.5) | 6.49 (0.47) |
| growt uaGrow | 9.47 (1.1) | 15.6 (1.1) |
| growt usGrow | 11.6 (1.3) | 17.4 (1.3) |

**parallel hash mixed 90/10 t4** (noise A/A at most 1%)

| | uint64, n = 1000000 | uint64, n = 4000000 |
|---|---|---|
| ADS::ConcurrentFlatTable | 5.65 | 8.82 |
| ADS::ConcurrentFlatTable (keys only) | 4.63 (0.82) | 7.98 (0.9) |
| ADS::ConcurrentCuckooTable | 5.85 (1) | 8.87 (1) |
| tbb::concurrent_hash_map | 17.3 (3.1) | 29.6 (3.4) |
| tbb::concurrent_unordered_map | 24.7 (4.4) | 50 (5.7) |
| libcuckoo::cuckoohash_map | 11.1 (2) | 19 (2.2) |
| parlay::hashtable (keys only) | 3.71 (0.66) | 5.54 (0.63) |
| growt uaGrow | 6.78 (1.2) | 10.4 (1.2) |
| growt usGrow | 7.51 (1.3) | 11.9 (1.4) |

**parallel closed find-or-insert t4** (noise A/A at most 1%)

| | state32, n = 1000000 | state32, n = 4000000 |
|---|---|---|
| ADS::ConcurrentFlatTable | 23.6 | 32.7 |
| ADS::ConcurrentCuckooTable | 35.5 (1.5) | 43.1 (1.3) |
| tbb::concurrent_hash_map | 53 (2.2) | 63.8 (2) |
| libcuckoo::cuckoohash_map | 47.6 (2) | 61.1 (1.9) |
| growt uaGrow | 44.9 (1.9) | 61.2 (1.9) |

**parallel closed find t4** (noise A/A at most 1%)

| | state32, n = 1000000 | state32, n = 4000000 |
|---|---|---|
| ADS::ConcurrentFlatTable | 14.8 | 19.6 |
| ADS::ConcurrentCuckooTable | 18.5 (1.3) | 22.9 (1.2) |
| tbb::concurrent_hash_map | 21.7 (1.5) | 28.9 (1.5) |
| libcuckoo::cuckoohash_map | 16.1 (1.1) | 21.5 (1.1) |
| growt uaGrow | 12.5 (0.85) | 17.8 (0.91) |

**parallel pq fill-drain t4** (noise A/A at most 1%)

| | uint64, n = 1000000 | uint64, n = 4000000 |
|---|---|---|
| ADS::MultiQueue | 49.7 | 60.9 |
| ADS::MultiQueue s=1 | 72 (1.4) | 82.4 (1.4) |
| ADS::MultiQueue c=4 s=64 | 38.4 (0.77) | 49.8 (0.82) |
| ADS::MultiQueue exact | 383 (7.7) | 435 (7.1) |
| tbb::concurrent_priority_queue | 358 (7.2) | 421 (6.9) |
| multiqueue (Williams et al.) | 50.6 (1) | 65.3 (1.1) |
| multiqueue (Williams et al.) s=1 | 78.3 (1.6) | 91.3 (1.5) |
| k-LSM k=256 | 107 (2.1) | 123 (2) |
| k-LSM k=4096 | 107 (2.1) | 124 (2) |

**parallel pq hold t4** (noise A/A at most 1%)

| | uint64, n = 1000000 | uint64, n = 4000000 |
|---|---|---|
| ADS::MultiQueue | 21.6 | 25 |
| ADS::MultiQueue s=1 | 51.6 (2.4) | 53.8 (2.2) |
| ADS::MultiQueue c=4 s=64 | 7.57 (0.35) | 9.54 (0.38) |
| ADS::MultiQueue exact | 249 (12) | 276 (11) |
| tbb::concurrent_priority_queue | 170 (7.9) | 185 (7.4) |
| multiqueue (Williams et al.) | 20.4 (0.94) | 22.9 (0.92) |
| multiqueue (Williams et al.) s=1 | 57.7 (2.7) | 55.2 (2.2) |
| k-LSM k=256 | 19 (0.88) | 24 (0.96) |
| k-LSM k=4096 | 18.8 (0.87) | 23 (0.92) |

**parallel pq rank error mean t4** (noise A/A at most 0%)

| | uint64, n = 1000000 |
|---|---|
| ADS::MultiQueue | 5.03 |
| ADS::MultiQueue s=1 | 4.6 (0.91) |
| ADS::MultiQueue c=4 s=64 | 8.46 (1.7) |
| ADS::MultiQueue exact | 0.0002 (4e-05) |
| multiqueue (Williams et al.) | 5 (0.99) |
| multiqueue (Williams et al.) s=1 | 4.61 (0.92) |
| k-LSM k=256 | 59 (12) |
| k-LSM k=4096 | 52.3 (10) |

**parallel pq rank error max t4** (noise A/A at most 35%)

| | uint64, n = 1000000 |
|---|---|
| ADS::MultiQueue | 142 |
| ADS::MultiQueue s=1 | 332 (2.3) |
| ADS::MultiQueue c=4 s=64 | 152 (1.1) |
| ADS::MultiQueue exact | 3 (0.021) |
| multiqueue (Williams et al.) | 167 (1.2) |
| multiqueue (Williams et al.) s=1 | 337 (2.4) |
| k-LSM k=256 | 141 (0.99) |
| k-LSM k=4096 | 132 (0.93) |

**parallel bnb w0 t4** (noise A/A at most 1%)

| | uint64, n = 262143 | uint64, n = 2097151 |
|---|---|---|
| ADS::StealingFrontier | 21.4 | 25.6 |
| ADS::MultiQueue | 39.9 (1.9) | 43.8 (1.7) |
| tbb::concurrent_priority_queue | 271 (13) | 302 (12) |
| ADS::StealingFrontier bounds | 31.4 (1.5) | 37.3 (1.5) |
| std::priority_queue locked, half stolen | 20.7 (0.97) | 23.4 (0.91) |

**parallel bnb w256 t4** (noise A/A at most 0%)

| | uint64, n = 262143 | uint64, n = 2097151 |
|---|---|---|
| ADS::StealingFrontier | 245 | 251 |
| ADS::MultiQueue | 260 (1.1) | 266 (1.1) |
| tbb::concurrent_priority_queue | 342 (1.4) | 377 (1.5) |
| ADS::StealingFrontier bounds | 252 (1) | 260 (1) |
| std::priority_queue locked, half stolen | 239 (0.97) | 246 (0.98) |

**parallel bnb-dive w0 t4** (noise A/A at most 0%)

| | uint64, n = 262143 | uint64, n = 2097151 |
|---|---|---|
| ADS::StealingFrontier | 5.16 | 5.2 |
| ADS::MultiQueue | 21.1 (4.1) | 21.3 (4.1) |
| tbb::concurrent_priority_queue | 143 (28) | 143 (28) |
| ADS::StealingFrontier bounds | 10.6 (2.1) | 10.4 (2) |
| std::priority_queue locked, half stolen | 7.92 (1.5) | 7.02 (1.3) |

**parallel bnb-dive w256 t4** (noise A/A at most 0%)

| | uint64, n = 262143 | uint64, n = 2097151 |
|---|---|---|
| ADS::StealingFrontier | 228 | 228 |
| ADS::MultiQueue | 238 (1) | 238 (1) |
| tbb::concurrent_priority_queue | 264 (1.2) | 264 (1.2) |
| ADS::StealingFrontier bounds | 232 (1) | 232 (1) |
| std::priority_queue locked, half stolen | 229 (1) | 229 (1) |

**joins union t4** (no A/A run: the noise is that of the other tables)

| | m=1000000, n = 1000000 | m=10000, n = 1000000 |
|---|---|---|
| std::map | 79.6 | 4.13 |
| A/A | 80.6 (1) | 4.16 (1) |
| AVLTree | 40.7 (0.51) | 6.23 (1.5) |
| AVLTree pool | 10.7 (0.13) | 1.58 (0.38) |
| RedBlackTree | 48.6 (0.61) | 7.49 (1.8) |
| RedBlackTree pool | 12.7 (0.16) | 1.95 (0.47) |
| Treap | 48 (0.6) | 7.3 (1.8) |
| Treap pool | 12.5 (0.16) | 1.86 (0.45) |
| JoinAVLTree | 37.8 (0.47) | 6.07 (1.5) |
| JoinAVLTree pool | 10 (0.13) | 1.51 (0.37) |
| JoinRedBlackTree | 46.2 (0.58) | 7.78 (1.9) |
| JoinRedBlackTree pool | 12 (0.15) | 1.95 (0.47) |
| WeightBalancedTree | 37.3 (0.47) | 6.44 (1.6) |
| WeightBalancedTree pool | 10 (0.13) | 1.63 (0.39) |
| JoinTreap | 46.5 (0.58) | 7.17 (1.7) |
| JoinTreap pool | 12 (0.15) | 1.82 (0.44) |
| PAM AVL | 17.5 (0.22) | 2.47 (0.6) |
| PAM RB | 18.4 (0.23) | 3.17 (0.77) |
| PAM WB | 15.7 (0.2) | 2.4 (0.58) |
| PAM treap | 20 (0.25) | 2.93 (0.71) |

**joins intersection t4** (no A/A run: the noise is that of the other tables)

| | m=1000000, n = 1000000 | m=10000, n = 1000000 |
|---|---|---|
| std::map | 111 | 27 |
| A/A | 114 (1) | 27.9 (1) |
| AVLTree | 47.4 (0.43) | 31.5 (1.2) |
| AVLTree pool | 17.1 (0.15) | 22.8 (0.84) |
| RedBlackTree | 60.1 (0.54) | 36 (1.3) |
| RedBlackTree pool | 19.8 (0.18) | 22.3 (0.83) |
| Treap | 53 (0.48) | 33.6 (1.2) |
| Treap pool | 18.5 (0.17) | 22.4 (0.83) |
| JoinAVLTree | 43.9 (0.4) | 24.9 (0.92) |
| JoinAVLTree pool | 15.6 (0.14) | 21.1 (0.78) |
| JoinRedBlackTree | 50.2 (0.45) | 25.3 (0.94) |
| JoinRedBlackTree pool | 16.7 (0.15) | 21.9 (0.81) |
| WeightBalancedTree | 43.7 (0.39) | 24.8 (0.92) |
| WeightBalancedTree pool | 16.3 (0.15) | 22.1 (0.82) |
| JoinTreap | 50.4 (0.45) | 27.3 (1) |
| JoinTreap pool | 17.2 (0.16) | 21.1 (0.78) |
| PAM AVL | 25.3 (0.23) | 19.5 (0.72) |
| PAM RB | 26.6 (0.24) | 19.3 (0.71) |
| PAM WB | 24.2 (0.22) | 18.4 (0.68) |
| PAM treap | 27.5 (0.25) | 19.6 (0.73) |

**joins difference t4** (no A/A run: the noise is that of the other tables)

| | m=1000000, n = 1000000 | m=10000, n = 1000000 |
|---|---|---|
| std::map | 87.2 | 5.6 |
| A/A | 87.1 (1) | 5.66 (1) |
| AVLTree | 47.9 (0.55) | 7.11 (1.3) |
| AVLTree pool | 16.4 (0.19) | 1.82 (0.33) |
| RedBlackTree | 61.8 (0.71) | 8.74 (1.6) |
| RedBlackTree pool | 20 (0.23) | 2.31 (0.41) |
| Treap | 54 (0.62) | 7.88 (1.4) |
| Treap pool | 17.6 (0.2) | 2.02 (0.36) |
| JoinAVLTree | 46.2 (0.53) | 6.88 (1.2) |
| JoinAVLTree pool | 15.6 (0.18) | 1.77 (0.32) |
| JoinRedBlackTree | 53.9 (0.62) | 8.91 (1.6) |
| JoinRedBlackTree pool | 16.7 (0.19) | 2.3 (0.41) |
| WeightBalancedTree | 45 (0.52) | 7.21 (1.3) |
| WeightBalancedTree pool | 16.3 (0.19) | 1.89 (0.34) |
| JoinTreap | 52.1 (0.6) | 7.66 (1.4) |
| JoinTreap pool | 16.9 (0.19) | 1.96 (0.35) |
| PAM AVL | 23.9 (0.27) | 2.29 (0.41) |
| PAM RB | 25.4 (0.29) | 2.4 (0.43) |
| PAM WB | 22.9 (0.26) | 2.1 (0.38) |
| PAM treap | 26 (0.3) | 2.84 (0.51) |

**joins multi-insert t4** (no A/A run: the noise is that of the other tables)

| | m=1000000, n = 1000000 | m=10000, n = 1000000 |
|---|---|---|
| std::map | 188 | 548 |
| A/A | 186 (0.99) | 551 (1) |
| AVLTree | 101 (0.54) | 487 (0.89) |
| AVLTree pool | 36.8 (0.2) | 140 (0.26) |
| RedBlackTree | 147 (0.78) | 610 (1.1) |
| RedBlackTree pool | 48.7 (0.26) | 174 (0.32) |
| Treap | 125 (0.67) | 680 (1.2) |
| Treap pool | 43.6 (0.23) | 188 (0.34) |
| JoinAVLTree | 98.5 (0.53) | 476 (0.87) |
| JoinAVLTree pool | 36.7 (0.2) | 138 (0.25) |
| JoinRedBlackTree | 108 (0.57) | 518 (0.94) |
| JoinRedBlackTree pool | 37.9 (0.2) | 149 (0.27) |
| WeightBalancedTree | 127 (0.68) | 540 (0.98) |
| WeightBalancedTree pool | 41.5 (0.22) | 154 (0.28) |
| JoinTreap | 121 (0.64) | 666 (1.2) |
| JoinTreap pool | 41.9 (0.22) | 187 (0.34) |
| PAM AVL | 35.9 (0.19) | 201 (0.37) |
| PAM RB | 37.1 (0.2) | 204 (0.37) |
| PAM WB | 32.8 (0.17) | 184 (0.34) |
| PAM treap | 40.3 (0.22) | 256 (0.47) |

**joins build t4** (no A/A run: the noise is that of the other tables)

| | m=1000000, n = 1000000 | m=10000, n = 1000000 |
|---|---|---|
| std::map | 167 | 95 |
| A/A | 168 (1) | 95.4 (1) |
| AVLTree | 32.8 (0.2) | 32.8 (0.35) |
| AVLTree pool | 24.1 (0.14) | 24.2 (0.25) |
| RedBlackTree | 31.4 (0.19) | 31.7 (0.33) |
| RedBlackTree pool | 25.4 (0.15) | 25.6 (0.27) |
| Treap | 44 (0.26) | 44.5 (0.47) |
| Treap pool | 26.4 (0.16) | 27.1 (0.29) |
| JoinAVLTree | 42.5 (0.25) | 43.6 (0.46) |
| JoinAVLTree pool | 31.5 (0.19) | 33 (0.35) |
| JoinRedBlackTree | 44.8 (0.27) | 45.5 (0.48) |
| JoinRedBlackTree pool | 33 (0.2) | 33.6 (0.35) |
| WeightBalancedTree | 43.6 (0.26) | 43.9 (0.46) |
| WeightBalancedTree pool | 31.4 (0.19) | 32.1 (0.34) |
| JoinTreap | 44.3 (0.27) | 44.8 (0.47) |
| JoinTreap pool | 27.7 (0.17) | 28.3 (0.3) |
| PAM AVL | 25.2 (0.15) | 25.2 (0.27) |
| PAM RB | 25.4 (0.15) | 25.3 (0.27) |
| PAM WB | 23.1 (0.14) | 23.1 (0.24) |
| PAM treap | 28.2 (0.17) | 28.2 (0.3) |

**joins aug-union t4** (no A/A run: the noise is that of the other tables)

| | m=1000000, n = 1000000 | m=10000, n = 1000000 |
|---|---|---|
| JoinAVLTree aug | 39.1 | 6.03 |
| JoinAVLTree aug pool | 10.2 (0.26) | 1.55 (0.26) |
| JoinRedBlackTree aug | 48 (1.2) | 7.73 (1.3) |
| JoinRedBlackTree aug pool | 12.2 (0.31) | 2.01 (0.33) |
| WeightBalancedTree aug | 39.4 (1) | 6.56 (1.1) |
| WeightBalancedTree aug pool | 10.3 (0.26) | 1.66 (0.28) |
| JoinTreap aug | 46.8 (1.2) | 6.92 (1.1) |
| JoinTreap aug pool | 12.4 (0.32) | 1.83 (0.3) |
| PAM AVL aug | 18.7 (0.48) | 2.58 (0.43) |
| PAM RB aug | 21 (0.54) | 3.73 (0.62) |
| PAM WB aug | 18.1 (0.46) | 2.7 (0.45) |
| PAM treap aug | 21.6 (0.55) | 3.08 (0.51) |

**joins aug-range t4** (no A/A run: the noise is that of the other tables)

| | m=1000000, n = 1000000 | m=10000, n = 1000000 |
|---|---|---|
| JoinAVLTree aug | 494 | 989 |
| JoinAVLTree aug pool | 114 (0.23) | 251 (0.25) |
| JoinRedBlackTree aug | 503 (1) | 990 (1) |
| JoinRedBlackTree aug pool | 115 (0.23) | 248 (0.25) |
| WeightBalancedTree aug | 494 (1) | 990 (1) |
| WeightBalancedTree aug pool | 118 (0.24) | 245 (0.25) |
| JoinTreap aug | 644 (1.3) | 1.24e+03 (1.3) |
| JoinTreap aug pool | 151 (0.31) | 320 (0.32) |
| PAM AVL aug | 164 (0.33) | 277 (0.28) |
| PAM RB aug | 160 (0.32) | 270 (0.27) |
| PAM WB aug | 159 (0.32) | 262 (0.27) |
| PAM treap aug | 202 (0.41) | 344 (0.35) |

**greedy kruskal t4** (noise A/A at most 0%)

| | gnm8, n = 1000000 | gnm8, n = 10000000 |
|---|---|---|
| ADS pool | 77.1 | 103 |
| ADS pool filter | 54.5 (0.71) | 81.2 (0.79) |
| parlay | 37.5 (0.49) | 52 (0.51) |
| parlay filter | 24.9 (0.32) | 38 (0.37) |

**greedy forest t4** (noise A/A at most 0%)

| | gnm8, n = 1000000 | gnm8, n = 10000000 |
|---|---|---|
| ADS pool | 17 | 26.7 |
| parlay | 2.95 (0.17) | 7.56 (0.28) |

**greedy mis t4** (noise A/A at most 1%)

| | gnm8, n = 1000000 | gnm8, n = 10000000 |
|---|---|---|
| ADS pool | 0.754 | 1.39 |
| parlay | 0.862 (1.1) | 1.03 (0.74) |

**greedy matching t4** (noise A/A at most 1%)

| | gnm8, n = 1000000 | gnm8, n = 10000000 |
|---|---|---|
| ADS pool | 4.53 | 8.57 |
| parlay | 4.54 (1) | 7.69 (0.9) |

**runtime t4** (no A/A run: the noise is that of the other tables)

| | all-to-all b1, n = 1000000 | all-to-all b64, n = 1000000 | round-trip, n = 100000 | tree, n = 1000000 | run, n = 4 | end, n = 4 | full, n = 1000000 | stop, n = 1000000 |
|---|---|---|---|---|---|---|---|---|
| pool locked | 53.6 | 1.79 | 252 | 8.94 | 1.13e+03 | 1.84e+03 | 3.5 | 3.45e+03 |
| A/A | 53.7 (1) | 1.87 (1) | 239 (0.95) | 9.03 (1) | 800 (0.71) | 1.67e+03 (0.91) | 2.67 (0.76) | 3.41e+03 (0.99) |
| pool locked-std | 53.4 (1) | 1.84 (1) | 243 (0.96) | 9.27 (1) | 1.31e+03 (1.2) | 1.48e+03 (0.8) | 2.69 (0.77) | 3.1e+03 (0.9) |
| pool inbox | 51.4 (0.96) | 3.09 (1.7) | 404 (1.6) | 10.4 (1.2) | 1.55e+03 (1.4) | 1.41e+03 (0.77) | 2.47 (0.71) | 4.11e+03 (1.2) |
| pool lanes | 17.2 (0.32) | 5.6 (3.1) | 2.3e+03 (9.1) | 9.46 (1.1) | 1.3e+03 (1.2) | 1.57e+03 (0.85) | 8.67 (2.5) | 4.05e+03 (1.2) |
| pool mesh | 21 (0.39) | 0.723 (0.4) | 400 (1.6) | 6.12 (0.68) | 1.84e+03 (1.6) | 1.49e+03 (0.81) | 3.04 (0.87) | 4.47e+03 (1.3) |
| pool mesh-c64 |  |  |  |  |  |  | 33.8 (9.7) |  |
| pool ff-mesh | 13.4 (0.25) | 1.6 (0.89) |  |  |  |  |  |  |
| omp locked | 87.7 (1.6) | 1.2 (0.67) | 270 (1.1) | 4.37 (0.49) | 740 (0.65) | 930 (0.51) | 2.79 (0.8) | 3.93e+03 (1.1) |
| omp locked-std | 53.9 (1) | 1.85 (1) | 241 (0.95) | 4.58 (0.51) | 720 (0.64) | 1.08e+03 (0.59) | 2.61 (0.75) | 4.31e+03 (1.2) |
| omp inbox | 51 (0.95) | 2.09 (1.2) | 282 (1.1) | 4.32 (0.48) | 720 (0.64) | 970 (0.53) | 2.87 (0.82) | 3.87e+03 (1.1) |
| omp lanes | 17.5 (0.33) | 5.36 (3) | 2.3e+03 (9.1) | 9.68 (1.1) | 720 (0.64) | 1.03e+03 (0.56) | 9.1 (2.6) | 4.23e+03 (1.2) |
| omp mesh | 15.4 (0.29) | 0.67 (0.37) | 193 (0.77) | 4.5 (0.5) | 730 (0.65) | 980 (0.53) | 2.99 (0.85) | 5.74e+03 (1.7) |
| omp mesh-c64 |  |  |  |  |  |  | 33.4 (9.6) |  |
| omp ff-mesh | 13.6 (0.25) | 1.63 (0.91) |  |  |  |  |  |  |
| tbb locked | 94.7 (1.8) | 1.22 (0.68) | 249 (0.99) | 5.09 (0.57) | 350 (0.31) | 2.96e+03 (1.6) | 2.56 (0.73) | 3.1e+04 (9) |
| tbb locked-std | 53.9 (1) | 1.84 (1) | 246 (0.97) | 9.23 (1) | 320 (0.28) | 2.43e+03 (1.3) | 2.67 (0.76) | 4.94e+03 (1.4) |
| tbb inbox | 51 (0.95) | 2.6 (1.5) | 353 (1.4) | 9.56 (1.1) | 320 (0.28) | 2.27e+03 (1.2) | 2.54 (0.73) | 4.59e+03 (1.3) |
| tbb lanes | 17.6 (0.33) | 5.55 (3.1) | 2.31e+03 (9.2) | 9.57 (1.1) | 270 (0.24) | 6.05e+03 (3.3) | 9.58 (2.7) | 4.48e+03 (1.3) |
| tbb mesh | 15.6 (0.29) | 0.677 (0.38) | 198 (0.79) | 5.2 (0.58) | 420 (0.37) | 3.16e+03 (1.7) | 4.54 (1.3) | 4.17e+03 (1.2) |
| tbb mesh-c64 |  |  |  |  |  |  | 33 (9.4) |  |
| tbb ff-mesh | 13.6 (0.25) | 1.64 (0.92) |  |  |  |  |  |  |
| ff locked | 70 (1.3) | 1.18 (0.66) | 231 (0.92) | 4.23 (0.47) | 2.04e+04 (18) | 1.94e+04 (11) | 2.5 (0.71) | 4.72e+04 (14) |
| ff locked-std | 54.1 (1) | 1.83 (1) | 245 (0.97) | 8.8 (0.98) | 1.89e+04 (17) | 1.89e+04 (10) | 4.47 (1.3) | 4.79e+04 (14) |
| ff inbox | 53.8 (1) | 2.71 (1.5) | 300 (1.2) | 4.49 (0.5) | 2.02e+04 (18) | 1.96e+04 (11) | 3.22 (0.92) | 4.65e+04 (13) |
| ff lanes | 17.8 (0.33) | 5.44 (3) | 2.3e+03 (9.1) | 9.56 (1.1) | 2.08e+04 (18) | 1.97e+04 (11) | 8.63 (2.5) | 4.77e+04 (14) |
| ff mesh | 15.5 (0.29) | 0.687 (0.38) | 195 (0.77) | 4.58 (0.51) | 2.04e+04 (18) | 1.96e+04 (11) | 2.95 (0.84) | 4.71e+04 (14) |
| ff mesh-c64 |  |  |  |  |  |  | 33 (9.4) |  |
| ff ff-mesh | 13.8 (0.26) | 1.78 (0.99) |  |  |  |  |  |  |

**parallel sort uint64 t8** (noise A/A at most 5%)

| | random, n = 1000000 | sorted, n = 1000000 | reversed, n = 1000000 | few, n = 1000000 | organ, n = 1000000 | runs16, n = 1000000 | random, n = 10000000 | sorted, n = 10000000 | reversed, n = 10000000 | few, n = 10000000 | organ, n = 10000000 | runs16, n = 10000000 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| tbb::parallel_sort | 12.1 | 0.0775 | 2.01 | 11 | 6.02 | 5.82 | 14.2 | 0.198 | 3.35 | 11 | 5.8 | 7.84 |
| ADS::sort pool | 5.2 (0.43) | 0.0761 (0.98) | 0.339 (0.17) | 0.346 (0.031) | 1.14 (0.19) | 1.48 (0.25) | 1.78 (0.13) | 0.193 (0.97) | 0.367 (0.11) | 0.375 (0.034) | 1.21 (0.21) | 1.92 (0.24) |
| ADS::sort FastFlow | 1.49 (0.12) | 0.0611 (0.79) | 0.368 (0.18) | 0.288 (0.026) | 0.997 (0.17) | 1.68 (0.29) | 2.03 (0.14) | 0.194 (0.98) | 0.37 (0.11) | 0.404 (0.037) | 1.21 (0.21) | 2.1 (0.27) |
| ADS::sort OpenMP | 1.34 (0.11) | 0.0549 (0.71) | 0.32 (0.16) | 0.299 (0.027) | 1.1 (0.18) | 1.5 (0.26) | 1.78 (0.13) | 0.197 (0.99) | 0.391 (0.12) | 0.702 (0.064) | 1.55 (0.27) | 1.95 (0.25) |
| ADS::sort TBB | 7.03 (0.58) | 0.0796 (1) | 0.483 (0.24) | 0.305 (0.028) | 1.08 (0.18) | 1.54 (0.26) | 2.85 (0.2) | 0.203 (1) | 0.674 (0.2) | 0.677 (0.062) | 1.87 (0.32) | 3.15 (0.4) |
| ADS::learnedSort pool | 4.8 (0.4) | 0.95 (12) | 1.27 (0.63) | 0.352 (0.032) | 1.3 (0.22) | 1.5 (0.26) | 1.77 (0.12) | 1.02 (5.1) | 1.43 (0.43) | 0.394 (0.036) | 1.47 (0.25) | 1.32 (0.17) |
| std::sort(par) | 8.5 (0.7) | 0.519 (6.7) | 1.04 (0.52) | 3.41 (0.31) | 0.923 (0.15) | 1.13 (0.19) | 11.7 (0.82) | 1.16 (5.8) | 4.11 (1.2) | 5.79 (0.53) | 3.39 (0.58) | 3.59 (0.46) |
| __gnu_parallel::sort | 7.88 (0.65) | 1.21 (16) | 0.943 (0.47) | 2.79 (0.25) | 1.25 (0.21) | 6.84 (1.2) | 9.08 (0.64) | 2.18 (11) | 1.87 (0.56) | 3.22 (0.29) | 2.14 (0.37) | 9.99 (1.3) |
| ips4o::parallel::sort | 2.8 (0.23) | 0.0694 (0.9) | 2.53 (1.3) | 0.543 (0.049) | 2.41 (0.4) | 2.8 (0.48) | 3.12 (0.22) | 0.198 (1) | 2.85 (0.85) | 1.11 (0.1) | 2.74 (0.47) | 3.12 (0.4) |
| ips2ra::parallel::sort | 1.72 (0.14) | 0.833 (11) | 0.967 (0.48) | 0.424 (0.039) | 1.1 (0.18) | 1.31 (0.23) | 2.73 (0.19) | 1.07 (5.4) | 1.36 (0.41) | 0.862 (0.078) | 1.72 (0.3) | 1.71 (0.22) |
| ff_DC mergesort (ADS leaves) | 12.2 (1) | 5.13 (66) | 4.98 (2.5) | 5.59 (0.51) | 5.16 (0.86) | 5.39 (0.93) | 13.6 (0.96) | 8.07 (41) | 7.94 (2.4) | 8.09 (0.74) | 7.99 (1.4) | 7.96 (1) |
| parlay::sort_inplace | 8.33 (0.69) | 4.65 (60) | 5.19 (2.6) | 1.84 (0.17) | 5.9 (0.98) | 6.45 (1.1) | 8.3 (0.58) | 4.47 (23) | 4.91 (1.5) | 3.33 (0.3) | 5.5 (0.95) | 6.19 (0.79) |
| parlay::integer_sort_inplace | 9.06 (0.75) | 1.07 (14) | 1.13 (0.56) | 0.664 (0.06) | 1.17 (0.19) | 1.33 (0.23) | 2.37 (0.17) | 2.63 (13) | 2.56 (0.76) | 1.29 (0.12) | 2.82 (0.49) | 2.6 (0.33) |

**parallel sort double t8** (noise A/A at most 15%)

| | random, n = 1000000 | sorted, n = 1000000 | reversed, n = 1000000 | few, n = 1000000 | organ, n = 1000000 | runs16, n = 1000000 | random, n = 10000000 | sorted, n = 10000000 | reversed, n = 10000000 | few, n = 10000000 | organ, n = 10000000 | runs16, n = 10000000 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| tbb::parallel_sort | 16.2 | 0.0954 | 1.95 | 15 | 5.08 | 7.39 | 18.1 | 0.203 | 3.43 | 13.7 | 5.98 | 9.95 |
| ADS::sort pool | 1.67 (0.1) | 0.0568 (0.6) | 0.293 (0.15) | 0.559 (0.037) | 1.38 (0.27) | 2.42 (0.33) | 1.89 (0.1) | 0.193 (0.95) | 0.39 (0.11) | 0.631 (0.046) | 1.42 (0.24) | 2.85 (0.29) |
| ADS::sort FastFlow | 1.74 (0.11) | 0.0608 (0.64) | 0.175 (0.09) | 0.577 (0.038) | 1.24 (0.24) | 2.74 (0.37) | 2.24 (0.12) | 0.194 (0.96) | 0.367 (0.11) | 0.681 (0.05) | 1.47 (0.25) | 3.16 (0.32) |
| ADS::sort OpenMP | 1.46 (0.09) | 0.0547 (0.57) | 0.195 (0.1) | 0.568 (0.038) | 1.31 (0.26) | 2.43 (0.33) | 1.91 (0.11) | 0.198 (0.97) | 0.379 (0.11) | 1.11 (0.081) | 1.69 (0.28) | 2.88 (0.29) |
| ADS::sort TBB | 3.42 (0.21) | 0.155 (1.6) | 0.347 (0.18) | 1.3 (0.087) | 2.37 (0.47) | 3.53 (0.48) | 3.41 (0.19) | 0.201 (0.99) | 0.393 (0.11) | 1.32 (0.096) | 2.28 (0.38) | 2.89 (0.29) |
| ADS::learnedSort pool | 1.74 (0.11) | 0.986 (10) | 1.4 (0.72) | 0.633 (0.042) | 1.45 (0.29) | 1.71 (0.23) | 1.92 (0.11) | 1.14 (5.6) | 1.57 (0.46) | 0.645 (0.047) | 1.59 (0.27) | 1.5 (0.15) |
| std::sort(par) | 12 (0.74) | 0.504 (5.3) | 1.12 (0.57) | 4.31 (0.29) | 0.963 (0.19) | 1.13 (0.15) | 15.6 (0.86) | 1.11 (5.5) | 3.88 (1.1) | 6.7 (0.49) | 3.04 (0.51) | 3.4 (0.34) |
| __gnu_parallel::sort | 11.4 (0.7) | 1.23 (13) | 1.05 (0.54) | 3.71 (0.25) | 1.27 (0.25) | 8.43 (1.1) | 13.2 (0.73) | 2.16 (11) | 1.9 (0.55) | 4.12 (0.3) | 2.13 (0.36) | 11.7 (1.2) |
| ips4o::parallel::sort | 3.61 (0.22) | 0.069 (0.72) | 2.95 (1.5) | 0.674 (0.045) | 2.94 (0.58) | 3.6 (0.49) | 4 (0.22) | 0.196 (0.96) | 3.32 (0.97) | 1.33 (0.097) | 3.35 (0.56) | 3.98 (0.4) |
| ff_DC mergesort (ADS leaves) | 14.9 (0.92) | 4.99 (52) | 1.85 (0.95) | 5.42 (0.36) | 5.14 (1) | 5.34 (0.72) | 16.1 (0.89) | 7.93 (39) | 7.94 (2.3) | 7.96 (0.58) | 7.97 (1.3) | 7.98 (0.8) |
| parlay::sort_inplace | 11.1 (0.69) | 5.16 (54) | 5.85 (3) | 1.97 (0.13) | 7.06 (1.4) | 8.08 (1.1) | 11 (0.61) | 4.85 (24) | 5.38 (1.6) | 3.5 (0.25) | 6.29 (1.1) | 7.55 (0.76) |

**parallel sort string t8** (noise A/A at most 3%)

| | random, n = 100000 | sorted, n = 100000 | reversed, n = 100000 | few, n = 100000 | organ, n = 100000 | runs16, n = 100000 | random, n = 1000000 | sorted, n = 1000000 | reversed, n = 1000000 | few, n = 1000000 | organ, n = 1000000 | runs16, n = 1000000 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| tbb::parallel_sort | 57.5 | 46.8 | 46.8 | 47.4 | 46.9 | 47.2 | 64.6 | 56.4 | 55.1 | 48.4 | 56.8 | 57 |
| ADS::sort pool | 6.48 (0.11) | 6.47 (0.14) | 6.56 (0.14) | 5.93 (0.13) | 6.93 (0.15) | 6.51 (0.14) | 11.5 (0.18) | 10.7 (0.19) | 10.9 (0.2) | 9.33 (0.19) | 11.9 (0.21) | 11.2 (0.2) |
| ADS::sort FastFlow | 6.67 (0.12) | 6.56 (0.14) | 6.57 (0.14) | 5.58 (0.12) | 7.19 (0.15) | 6.51 (0.14) | 12 (0.19) | 11.2 (0.2) | 11.2 (0.2) | 9.35 (0.19) | 12.3 (0.22) | 11.6 (0.2) |
| ADS::sort OpenMP | 6.66 (0.12) | 6.55 (0.14) | 6.8 (0.15) | 6.29 (0.13) | 7.04 (0.15) | 6.59 (0.14) | 12 (0.19) | 17.2 (0.31) | 17.3 (0.31) | 16.2 (0.34) | 18.8 (0.33) | 17.6 (0.31) |
| ADS::sort TBB | 14.9 (0.26) | 15.1 (0.32) | 14.7 (0.31) | 14.6 (0.31) | 16.1 (0.34) | 14.9 (0.31) | 18.1 (0.28) | 17.5 (0.31) | 17.5 (0.32) | 16.2 (0.33) | 19 (0.34) | 17.8 (0.31) |
| std::sort(par) | 50.6 (0.88) | 34.5 (0.74) | 34.8 (0.74) | 31.1 (0.66) | 34.7 (0.74) | 36.2 (0.77) | 41.4 (0.64) | 28.8 (0.51) | 28.7 (0.52) | 26.7 (0.55) | 36.6 (0.64) | 36.5 (0.64) |
| __gnu_parallel::sort | 30.9 (0.54) | 26.3 (0.56) | 26.3 (0.56) | 21.6 (0.46) | 26.3 (0.56) | 26.6 (0.56) | 52.7 (0.82) | 52.9 (0.94) | 49.1 (0.89) | 38.2 (0.79) | 52 (0.91) | 52.4 (0.92) |
| ips4o::parallel::sort | 15.4 (0.27) | 15.2 (0.33) | 15.9 (0.34) | 5.3 (0.11) | 15.7 (0.33) | 15.7 (0.33) | 19.7 (0.3) | 19.5 (0.35) | 19.1 (0.35) | 12.4 (0.26) | 20.1 (0.35) | 18.7 (0.33) |
| ff_DC mergesort (ADS leaves) | 60.1 (1) | 50.2 (1.1) | 50 (1.1) | 49.8 (1.1) | 50.2 (1.1) | 50.6 (1.1) | 65.9 (1) | 54.4 (0.96) | 54.2 (0.98) | 53.1 (1.1) | 54.5 (0.96) | 56.5 (0.99) |
| parlay::sort_inplace | 27.6 (0.48) | 27.3 (0.58) | 27.2 (0.58) | 13.8 (0.29) | 26.9 (0.57) | 26.2 (0.55) | 57 (0.88) | 54.3 (0.96) | 54.3 (0.99) | 22.9 (0.47) | 53.9 (0.95) | 54.9 (0.96) |

**parallel stableSort uint64 t8** (noise A/A at most 16%)

| | random, n = 1000000 | sorted, n = 1000000 | reversed, n = 1000000 | few, n = 1000000 | organ, n = 1000000 | runs16, n = 1000000 | random, n = 10000000 | sorted, n = 10000000 | reversed, n = 10000000 | few, n = 10000000 | organ, n = 10000000 | runs16, n = 10000000 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| std::stable_sort(par) | 8.71 | 0.536 | 1.61 | 3.96 | 1.23 | 1.17 | 11.8 | 1.06 | 4.16 | 6.3 | 3 | 3.17 |
| ff_DC mergesort (ADS leaves) | 12.4 (1.4) | 5.01 (9.3) | 5.01 (3.1) | 5.55 (1.4) | 5.22 (4.2) | 5.41 (4.6) | 13.5 (1.1) | 7.94 (7.5) | 7.79 (1.9) | 7.95 (1.3) | 7.89 (2.6) | 8.02 (2.5) |
| parlay::integer_sort_inplace | 4.31 (0.49) | 1.61 (3) | 1.44 (0.89) | 0.721 (0.18) | 1.3 (1.1) | 1.51 (1.3) | 3.53 (0.3) | 2.63 (2.5) | 2.55 (0.61) | 1.29 (0.2) | 2.83 (0.94) | 2.6 (0.82) |
| ADS::stableSort pool | 1.18 (0.14) | 0.06 (0.11) | 0.324 (0.2) | 0.287 (0.072) | 0.908 (0.74) | 1.5 (1.3) | 1.79 (0.15) | 0.193 (0.18) | 0.394 (0.095) | 0.387 (0.061) | 1.21 (0.4) | 1.91 (0.6) |
| ADS::stableSort FastFlow | 1.56 (0.18) | 0.0611 (0.11) | 0.364 (0.23) | 0.285 (0.072) | 0.946 (0.77) | 1.68 (1.4) | 2.01 (0.17) | 0.194 (0.18) | 0.37 (0.089) | 0.416 (0.066) | 1.22 (0.41) | 2.09 (0.66) |
| ADS::stableSort OpenMP | 1.18 (0.14) | 0.0543 (0.1) | 0.319 (0.2) | 0.35 (0.088) | 1.13 (0.92) | 1.5 (1.3) | 1.79 (0.15) | 0.197 (0.19) | 0.394 (0.095) | 0.727 (0.12) | 1.55 (0.52) | 1.95 (0.62) |
| ADS::stableSort TBB | 1.21 (0.14) | 0.0794 (0.15) | 0.334 (0.21) | 0.304 (0.077) | 1.18 (0.96) | 1.52 (1.3) | 2.9 (0.25) | 0.202 (0.19) | 0.397 (0.095) | 0.67 (0.11) | 1.73 (0.58) | 3.16 (1) |
| ADS::learnedStableSort pool | 1.36 (0.16) | 0.85 (1.6) | 1.28 (0.8) | 0.511 (0.13) | 1.34 (1.1) | 1.53 (1.3) | 1.82 (0.15) | 1.05 (0.99) | 1.48 (0.36) | 0.558 (0.089) | 1.52 (0.51) | 1.34 (0.42) |
| __gnu_parallel::stable_sort | 9.14 (1) | 1.5 (2.8) | 1.82 (1.1) | 4.23 (1.1) | 1.79 (1.5) | 1.72 (1.5) | 11.2 (0.94) | 5.77 (5.4) | 5.97 (1.4) | 6.82 (1.1) | 5.52 (1.8) | 6.06 (1.9) |
| parlay::stable_sort_inplace | 12.3 (1.4) | 3.11 (5.8) | 4.96 (3.1) | 6.26 (1.6) | 4.24 (3.4) | 3.81 (3.3) | 15.4 (1.3) | 4.15 (3.9) | 6.76 (1.6) | 7.2 (1.1) | 5.27 (1.8) | 4.62 (1.5) |

**parallel stableSort double t8** (noise A/A at most 2%)

| | random, n = 1000000 | sorted, n = 1000000 | reversed, n = 1000000 | few, n = 1000000 | organ, n = 1000000 | runs16, n = 1000000 | random, n = 10000000 | sorted, n = 10000000 | reversed, n = 10000000 | few, n = 10000000 | organ, n = 10000000 | runs16, n = 10000000 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| std::stable_sort(par) | 11.8 | 0.655 | 1.64 | 4.83 | 1.3 | 1.26 | 15.3 | 1.23 | 4.19 | 7.04 | 3.08 | 3.42 |
| ff_DC mergesort (ADS leaves) | 14.9 (1.3) | 4.98 (7.6) | 4.99 (3) | 5.48 (1.1) | 5.11 (3.9) | 5.39 (4.3) | 16 (1) | 7.95 (6.5) | 7.94 (1.9) | 7.94 (1.1) | 7.94 (2.6) | 7.95 (2.3) |
| ADS::stableSort pool | 1.61 (0.14) | 0.0671 (0.1) | 0.167 (0.1) | 1.07 (0.22) | 1.17 (0.9) | 2.41 (1.9) | 1.92 (0.13) | 0.193 (0.16) | 0.363 (0.087) | 1.37 (0.19) | 1.41 (0.46) | 2.85 (0.83) |
| ADS::stableSort FastFlow | 1.79 (0.15) | 0.0688 (0.1) | 0.191 (0.12) | 1.14 (0.24) | 1.23 (0.95) | 2.76 (2.2) | 2.24 (0.15) | 0.194 (0.16) | 0.369 (0.088) | 1.49 (0.21) | 1.47 (0.48) | 3.16 (0.92) |
| ADS::stableSort OpenMP | 1.63 (0.14) | 0.0609 (0.093) | 0.211 (0.13) | 1.04 (0.22) | 1.36 (1) | 2.43 (1.9) | 1.92 (0.13) | 0.197 (0.16) | 0.385 (0.092) | 1.39 (0.2) | 1.43 (0.46) | 2.88 (0.84) |
| ADS::stableSort TBB | 3.51 (0.3) | 0.172 (0.26) | 0.401 (0.24) | 2.44 (0.51) | 2.18 (1.7) | 2.92 (2.3) | 3.47 (0.23) | 0.204 (0.17) | 0.393 (0.094) | 2.77 (0.39) | 2.24 (0.73) | 3.31 (0.97) |
| ADS::learnedStableSort pool | 1.96 (0.17) | 0.942 (1.4) | 0.961 (0.59) | 1.16 (0.24) | 1.04 (0.8) | 1.61 (1.3) | 1.95 (0.13) | 1.13 (0.92) | 1.14 (0.27) | 1.38 (0.2) | 1.18 (0.38) | 1.38 (0.4) |
| __gnu_parallel::stable_sort | 11.9 (1) | 1.5 (2.3) | 1.76 (1.1) | 4.96 (1) | 1.9 (1.5) | 1.78 (1.4) | 14.5 (0.95) | 5.76 (4.7) | 5.97 (1.4) | 7.68 (1.1) | 5.55 (1.8) | 6.02 (1.8) |
| parlay::stable_sort_inplace | 17.4 (1.5) | 3.42 (5.2) | 5.31 (3.2) | 8.67 (1.8) | 4.55 (3.5) | 3.79 (3) | 20.4 (1.3) | 4.46 (3.6) | 7.79 (1.9) | 11 (1.6) | 6 (1.9) | 4.49 (1.3) |

**parallel stableSort string t8** (noise A/A at most 17%)

| | random, n = 100000 | sorted, n = 100000 | reversed, n = 100000 | few, n = 100000 | organ, n = 100000 | runs16, n = 100000 | random, n = 1000000 | sorted, n = 1000000 | reversed, n = 1000000 | few, n = 1000000 | organ, n = 1000000 | runs16, n = 1000000 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| std::stable_sort(par) | 50.1 | 24.7 | 25.4 | 32.1 | 25.4 | 28.8 | 41.3 | 24.3 | 22.4 | 24.8 | 26.8 | 30.1 |
| ff_DC mergesort (ADS leaves) | 59.7 (1.2) | 50.5 (2) | 50.1 (2) | 49.3 (1.5) | 50.8 (2) | 51.4 (1.8) | 65.2 (1.6) | 54.8 (2.3) | 54.3 (2.4) | 53.4 (2.2) | 54.5 (2) | 55.3 (1.8) |
| ADS::stableSort pool | 9.7 (0.19) | 6.05 (0.25) | 6.31 (0.25) | 5.74 (0.18) | 6.73 (0.26) | 6.24 (0.22) | 10.9 (0.26) | 10.2 (0.42) | 10.2 (0.45) | 8.76 (0.35) | 11.4 (0.43) | 10.5 (0.35) |
| ADS::stableSort FastFlow | 6.69 (0.13) | 6.56 (0.27) | 6.6 (0.26) | 5.67 (0.18) | 7.17 (0.28) | 6.56 (0.23) | 12.3 (0.3) | 11.2 (0.46) | 11.2 (0.5) | 9.25 (0.37) | 12.5 (0.47) | 11.7 (0.39) |
| ADS::stableSort OpenMP | 6.69 (0.13) | 6.54 (0.27) | 6.59 (0.26) | 6.22 (0.19) | 7.03 (0.28) | 6.56 (0.23) | 12.5 (0.3) | 17.3 (0.71) | 17.3 (0.77) | 16.3 (0.66) | 18.8 (0.7) | 17.7 (0.59) |
| ADS::stableSort TBB | 15 (0.3) | 15.1 (0.61) | 15 (0.59) | 14.6 (0.46) | 16 (0.63) | 15 (0.52) | 18.1 (0.44) | 17.4 (0.72) | 17.4 (0.78) | 16.2 (0.65) | 18.9 (0.71) | 17.8 (0.59) |
| __gnu_parallel::stable_sort | 31.7 (0.63) | 19.1 (0.78) | 19.7 (0.77) | 22.8 (0.71) | 19.5 (0.77) | 21.4 (0.74) | 63.5 (1.5) | 51.2 (2.1) | 47 (2.1) | 47.5 (1.9) | 49.6 (1.9) | 52.3 (1.7) |
| parlay::stable_sort_inplace | 35.4 (0.71) | 22.3 (0.9) | 24.5 (0.96) | 24.1 (0.75) | 23.5 (0.93) | 24 (0.83) | 50.7 (1.2) | 46.6 (1.9) | 47.3 (2.1) | 37.3 (1.5) | 46.3 (1.7) | 48.5 (1.6) |

**parallel reduce t8** (noise A/A at most 6%)

| | uint64, n = 1000000 | uint64, n = 10000000 |
|---|---|---|
| tbb::parallel_reduce | 0.0328 | 0.193 |
| ADS::parallelReduce pool | 0.0174 (0.53) | 0.193 (1) |
| ADS::parallelReduce FastFlow | 0.0189 (0.58) | 0.193 (1) |
| ADS::parallelReduce OpenMP | 0.0176 (0.54) | 0.194 (1) |
| ADS::parallelReduce TBB | 0.0328 (1) | 0.194 (1) |
| std::reduce(par) | 0.0398 (1.2) | 0.194 (1) |
| omp reduction | 0.0158 (0.48) | 0.193 (1) |
| parlay::reduce | 0.042 (1.3) | 0.194 (1) |
| ff::ParallelForReduce | 0.0677 (2.1) | 0.195 (1) |

**parallel scan t8** (noise A/A at most 10%)

| | uint64, n = 1000000 | uint64, n = 10000000 |
|---|---|---|
| tbb::parallel_scan | 0.167 | 0.377 |
| ADS::parallelInclusiveScan pool | 0.0907 (0.54) | 0.233 (0.62) |
| ADS::parallelInclusiveScan FastFlow | 0.0849 (0.51) | 0.233 (0.62) |
| ADS::parallelInclusiveScan OpenMP | 0.074 (0.44) | 0.245 (0.65) |
| ADS::parallelInclusiveScan TBB | 0.0852 (0.51) | 0.252 (0.67) |
| std::inclusive_scan(par) | 0.143 (0.86) | 0.358 (0.95) |
| omp scan | 0.0847 (0.51) | 0.408 (1.1) |
| parlay::scan_inclusive_inplace | 0.128 (0.76) | 0.39 (1) |

**parallel map t8** (noise A/A at most 0%)

| | uint64, n = 1000000 | uint64, n = 10000000 |
|---|---|---|
| tbb::parallel_for | 0.0442 | 0.216 |
| ADS::parallelForBlocks pool | 0.0214 (0.48) | 0.208 (0.96) |
| ADS::parallelForBlocks FastFlow | 0.0245 (0.55) | 0.208 (0.96) |
| ADS::parallelForBlocks OpenMP | 0.0218 (0.49) | 0.215 (0.99) |
| ADS::parallelForBlocks TBB | 0.0352 (0.8) | 0.216 (1) |
| std::for_each(par) | 0.0398 (0.9) | 0.209 (0.97) |
| omp for | 0.0456 (1) | 0.216 (1) |
| parlay::parallel_for | 0.206 (4.7) | 0.263 (1.2) |
| ff::ParallelFor | 0.117 (2.7) | 0.219 (1) |

**parallel merge t8** (noise A/A at most 7%)

| | k4, n = 1000000 | k64, n = 1000000 | k4, n = 10000000 | k64, n = 10000000 |
|---|---|---|---|---|
| __gnu_parallel::stable_multiway_merge | 0.679 | 4.53 | 0.668 | 4.61 |
| ADS::multiwayMerge pool | 0.61 (0.9) | 2.13 (0.47) | 0.596 (0.89) | 1.87 (0.41) |
| ADS::multiwayMerge FastFlow | 0.683 (1) | 2.31 (0.51) | 0.675 (1) | 2.12 (0.46) |
| ADS::multiwayMerge OpenMP | 0.612 (0.9) | 2.14 (0.47) | 0.595 (0.89) | 1.87 (0.41) |
| ADS::multiwayMerge TBB | 0.625 (0.92) | 3.16 (0.7) | 1.12 (1.7) | 1.87 (0.41) |
| tlx::stable_parallel_multiway_merge | 0.684 (1) | 4.1 (0.91) | 0.672 (1) | 3.97 (0.86) |

**parallel spmv t8** (noise A/A at most 14%)

| | uniform, n = 799972 | powerlaw, n = 1131591 | uniform, n = 7999971 | powerlaw, n = 11315130 |
|---|---|---|---|---|
| tbb::parallel_for rows | 0.143 | 0.167 | 0.342 | 0.385 |
| Eigen::SparseMatrix | 0.156 (1.1) | 0.219 (1.3) | 0.442 (1.3) | 0.437 (1.1) |
| ADS::CsrMatrix pool | 0.133 (0.93) | 0.147 (0.88) | 0.325 (0.95) | 0.304 (0.79) |
| ADS::CsrMatrix FastFlow | 0.13 (0.91) | 0.143 (0.86) | 0.315 (0.92) | 0.311 (0.81) |
| ADS::CsrMatrix OpenMP | 0.18 (1.3) | 0.142 (0.85) | 0.322 (0.94) | 0.322 (0.84) |
| ADS::CsrMatrix TBB | 0.136 (0.95) | 0.159 (0.95) | 0.35 (1) | 0.41 (1.1) |
| ADS::SellMatrix pool | 0.0943 (0.66) | 0.132 (0.79) | 0.327 (0.96) | 0.414 (1.1) |
| ADS::SellMatrix FastFlow | 0.109 (0.76) | 0.134 (0.8) | 0.317 (0.93) | 0.409 (1.1) |
| ADS::SellMatrix OpenMP | 0.121 (0.84) | 0.123 (0.74) | 0.294 (0.86) | 0.416 (1.1) |
| ADS::SellMatrix TBB | 0.148 (1) | 0.127 (0.76) | 0.337 (0.99) | 0.422 (1.1) |
| omp for rows | 0.151 (1.1) | 0.145 (0.87) | 0.321 (0.94) | 0.323 (0.84) |
| parlay::parallel_for rows | 0.172 (1.2) | 0.182 (1.1) | 0.331 (0.97) | 0.366 (0.95) |

**parallel gemm t8** (noise A/A at most 2%)

| | double, n = 1073741824 | double, n = 8589934592 |
|---|---|---|
| OpenBLAS dgemm | 0.0047 | 0.0046 |
| ADS::gemm pool | 0.0047 (1) | 0.0046 (1) |
| ADS::gemm FastFlow | 0.0047 (1) | 0.0046 (1) |
| ADS::gemm OpenMP | 0.0047 (1) | 0.0046 (1) |
| ADS::gemm TBB | 0.0047 (1) | 0.0046 (1) |
| Eigen::Matrix | 0.0058 (1.2) | 0.0058 (1.3) |

**parallel bfs t8** (noise A/A at most 15%)

| | uniform, n = 2097108 | kronecker, n = 2096224 | uniform, n = 16777176 | kronecker, n = 16775310 |
|---|---|---|---|---|
| gapbs DOBFS | 0.18 | 0.0744 | 0.114 | 0.0789 |
| parlay BFS_ligra | 0.779 (4.3) | 0.413 (5.6) | 0.503 (4.4) | 0.178 (2.3) |
| ADS::bfsDistances pool | 0.573 (3.2) | 0.172 (2.3) | 0.211 (1.9) | 0.124 (1.6) |
| ADS::bfsDistances FastFlow | 0.15 (0.83) | 0.0795 (1.1) | 0.14 (1.2) | 0.099 (1.3) |
| ADS::bfsDistances OpenMP | 0.167 (0.93) | 0.106 (1.4) | 0.124 (1.1) | 0.0925 (1.2) |
| ADS::bfsDistances TBB | 0.56 (3.1) | 0.207 (2.8) | 0.231 (2) | 0.155 (2) |

**parallel cc t8** (noise A/A at most 1%)

| | uniform, n = 2097108 | kronecker, n = 2096224 | uniform, n = 16777176 | kronecker, n = 16775310 |
|---|---|---|---|---|
| gapbs Afforest | 0.555 | 0.869 | 0.454 | 0.923 |
| gapbs ShiloachVishkin | 0.863 (1.6) | 1.58 (1.8) | 0.701 (1.5) | 1.41 (1.5) |
| ADS::connectedComponents pool | 0.372 (0.67) | 0.424 (0.49) | 0.243 (0.54) | 0.205 (0.22) |
| ADS::connectedComponents FastFlow | 0.213 (0.38) | 0.269 (0.31) | 0.223 (0.49) | 0.238 (0.26) |
| ADS::connectedComponents OpenMP | 0.189 (0.34) | 0.245 (0.28) | 0.201 (0.44) | 0.209 (0.23) |
| ADS::connectedComponents TBB | 0.503 (0.91) | 0.473 (0.54) | 0.282 (0.62) | 0.399 (0.43) |

**parallel sssp t8** (noise A/A at most 5%)

| | uniform, n = 2097108 | kronecker, n = 2096224 | grid, n = 261120 | uniform, n = 33554382 | kronecker, n = 33552010 | grid, n = 4190208 |
|---|---|---|---|---|---|---|
| ADS::deltaStepping pool | 1.06 | 1.61 | 6.79 | 1.57 | 0.932 | 4.52 |
| gapbs DeltaStep | 1.1 (1) | 1.16 (0.72) | 3.88 (0.57) | 2.07 (1.3) | 1.78 (1.9) | 4.28 (0.95) |
| parlay bucketed_dijkstra | 8.2 (7.7) | 4.25 (2.6) | 3.77e+03 (5.6e+02) | 3.09 (2) | 1.82 (2) | 3.91e+03 (8.6e+02) |
| ADS::deltaStepping FastFlow | 1.2 (1.1) | 1.01 (0.63) | 3.8 (0.56) | 1.77 (1.1) | 1.04 (1.1) | 5 (1.1) |
| ADS::deltaStepping OpenMP | 0.997 (0.94) | 1.74 (1.1) | 5.88 (0.87) | 1.56 (0.99) | 0.932 (1) | 4.52 (1) |
| ADS::deltaStepping TBB | 1.01 (0.95) | 1.62 (1) | 6.69 (0.99) | 1.57 (1) | 0.936 (1) | 4.51 (1) |
| ADS::rhoStepping pool | 4.05 (3.8) | 1.56 (0.97) | 66.1 (9.7) | 6.88 (4.4) | 1.34 (1.4) | 30 (6.6) |
| ADS::rhoStepping FastFlow | 4.55 (4.3) | 1.77 (1.1) | 72.7 (11) | 8.58 (5.5) | 1.59 (1.7) | 34.2 (7.6) |
| ADS::rhoStepping OpenMP | 4.25 (4) | 1.66 (1) | 70.9 (10) | 6.91 (4.4) | 1.39 (1.5) | 34.5 (7.6) |
| ADS::rhoStepping TBB | 4.04 (3.8) | 2.45 (1.5) | 72.7 (11) | 6.98 (4.4) | 1.35 (1.4) | 30.5 (6.7) |
| ADS::deltaStepping interleaved pool | 0.979 (0.92) | 1.55 (0.96) | 6.58 (0.97) | 1.51 (0.96) | 0.882 (0.95) | 4.22 (0.93) |
| ADS::deltaStepping interleaved FastFlow | 1.13 (1.1) | 0.978 (0.61) | 3.66 (0.54) | 1.7 (1.1) | 0.982 (1.1) | 4.7 (1) |
| ADS::deltaStepping interleaved OpenMP | 0.98 (0.92) | 1.68 (1) | 5.54 (0.82) | 1.49 (0.95) | 0.881 (0.95) | 4.21 (0.93) |
| ADS::deltaStepping interleaved TBB | 0.977 (0.92) | 1.56 (0.97) | 6.45 (0.95) | 1.5 (0.96) | 0.886 (0.95) | 4.18 (0.92) |
| ADS::rhoStepping interleaved pool | 4.04 (3.8) | 1.52 (0.94) | 64.7 (9.5) | 6.61 (4.2) | 1.27 (1.4) | 27.8 (6.2) |
| ADS::rhoStepping interleaved FastFlow | 4.53 (4.3) | 1.76 (1.1) | 74.6 (11) | 8.17 (5.2) | 1.5 (1.6) | 33.1 (7.3) |
| ADS::rhoStepping interleaved OpenMP | 4.24 (4) | 1.62 (1) | 71.8 (11) | 6.62 (4.2) | 1.31 (1.4) | 32.9 (7.3) |
| ADS::rhoStepping interleaved TBB | 4.11 (3.9) | 2.39 (1.5) | 72 (11) | 6.75 (4.3) | 1.29 (1.4) | 29 (6.4) |

**parallel build rank/select t8** (noise A/A at most 1%)

| | 50%, n = 64000000 | 50%, n = 640000000 |
|---|---|---|
| ADS::RankSelect pool | 0.0136 | 0.0362 |
| ADS::RankSelect FastFlow | 0.0135 (0.99) | 0.0399 (1.1) |
| ADS::RankSelect OpenMP | 0.0154 (1.1) | 0.0362 (1) |
| ADS::RankSelect TBB | 0.0154 (1.1) | 0.0382 (1.1) |
| ADS::CompactRankSelect pool | 0.0023 (0.17) | 0.0216 (0.6) |
| ADS::CompactRankSelect FastFlow | 0.002 (0.15) | 0.0229 (0.63) |
| ADS::CompactRankSelect OpenMP | 0.0028 (0.21) | 0.0223 (0.62) |
| ADS::CompactRankSelect TBB | 0.0035 (0.26) | 0.0284 (0.78) |
| sdsl rank_support_v5+select_support_mcl | 0.275 (20) | 0.338 (9.3) |

**parallel build wavelet matrix t8** (noise A/A at most 1%)

| | 8 bits, n = 1000000 | 16 bits, n = 1000000 | 32 bits, n = 1000000 | 8 bits, n = 10000000 | 16 bits, n = 10000000 | 32 bits, n = 10000000 |
|---|---|---|---|---|---|---|
| ADS::WaveletMatrix pool | 1.84 | 3.95 | 8 | 1.52 | 3.26 | 10.7 |
| ADS::WaveletMatrix FastFlow | 2.38 (1.3) | 4.93 (1.2) | 9.92 (1.2) | 1.73 (1.1) | 3.67 (1.1) | 11.7 (1.1) |
| ADS::WaveletMatrix OpenMP | 1.84 (1) | 3.92 (0.99) | 7.91 (0.99) | 1.54 (1) | 3.21 (0.98) | 10.7 (1) |
| ADS::WaveletMatrix TBB | 1.91 (1) | 4.05 (1) | 12.7 (1.6) | 1.56 (1) | 3.33 (1) | 10.9 (1) |
| ADS::WaveletMatrix narrow pool | 1.81 (0.98) | 3.96 (1) | 8.07 (1) | 1.37 (0.9) | 3.05 (0.94) | 10.5 (0.99) |
| ADS::WaveletMatrix narrow FastFlow | 2.4 (1.3) | 5.06 (1.3) | 10.2 (1.3) | 1.59 (1) | 3.47 (1.1) | 11.5 (1.1) |
| ADS::WaveletMatrix narrow OpenMP | 1.82 (0.99) | 4 (1) | 8.01 (1) | 1.38 (0.91) | 3.07 (0.94) | 10.6 (0.99) |
| ADS::WaveletMatrix narrow TBB | 1.88 (1) | 4.07 (1) | 12.4 (1.6) | 1.4 (0.92) | 3.1 (0.95) | 10.8 (1) |
| sdsl::wm_int | 93.8 (51) | 176 (45) | 340 (42) | 94.3 (62) | 176 (54) | 356 (33) |

**parallel build huffman wavelet tree t8** (noise A/A at most 7%)

| | 8 bits skewed, n = 1000000 | 16 bits, n = 1000000 | 8 bits skewed, n = 10000000 | 16 bits, n = 10000000 |
|---|---|---|---|---|
| ADS::HuffmanWaveletTree pool | 2.25 | 32 | 2.25 | 16.4 |
| ADS::HuffmanWaveletTree FastFlow | 3.24 (1.4) | 41.5 (1.3) | 2.34 (1) | 17.9 (1.1) |
| ADS::HuffmanWaveletTree OpenMP | 2.33 (1) | 32.3 (1) | 2.13 (0.95) | 16.3 (0.99) |
| ADS::HuffmanWaveletTree TBB | 2.62 (1.2) | 36.5 (1.1) | 2.43 (1.1) | 18.4 (1.1) |
| sdsl::wt_huff_int | 22.8 (10) | 150 (4.7) | 22.8 (10) | 140 (8.5) |

**parallel lcp t8** (noise A/A at most 1%)

| | dna, n = 1000000 | words, n = 1000000 | dna, n = 4000000 | words, n = 4000000 |
|---|---|---|---|---|
| ADS::lcpArrayPhi pool | 1.8 | 1.41 | 1.9 | 1.55 |
| ADS::lcpArrayPhi FastFlow | 1.84 (1) | 1.48 (1) | 2 (1.1) | 1.64 (1.1) |
| ADS::lcpArrayPhi OpenMP | 1.55 (0.86) | 1.28 (0.91) | 1.67 (0.88) | 1.41 (0.91) |
| ADS::lcpArrayPhi TBB | 1.57 (0.87) | 1.31 (0.93) | 1.7 (0.89) | 2.03 (1.3) |
| parlay lcp | 4.25 (2.4) | 4.17 (3) | 2.59 (1.4) | 2.48 (1.6) |

**parallel hash insert t8** (noise A/A at most 3%)

| | uint64, n = 1000000 | uint64, n = 4000000 |
|---|---|---|
| ADS::ConcurrentFlatTable | 4.87 | 7.61 |
| ADS::ConcurrentFlatTable (keys only) | 4.11 (0.84) | 6.88 (0.9) |
| ADS::ConcurrentCuckooTable | 5.86 (1.2) | 7.41 (0.97) |
| tbb::concurrent_hash_map | 26.4 (5.4) | 33 (4.3) |
| tbb::concurrent_unordered_map | 62.9 (13) | 79.6 (10) |
| libcuckoo::cuckoohash_map | 10.9 (2.2) | 21.2 (2.8) |
| parlay::hashtable (keys only) | 3.66 (0.75) | 4.44 (0.58) |
| growt uaGrow | 4.47 (0.92) | 7.62 (1) |
| growt usGrow | 7.41 (1.5) | 10.1 (1.3) |

**parallel hash find t8** (noise A/A at most 1%)

| | uint64, n = 1000000 | uint64, n = 4000000 |
|---|---|---|
| ADS::ConcurrentFlatTable | 2.85 | 4.7 |
| ADS::ConcurrentFlatTable (keys only) | 1.85 (0.65) | 4.24 (0.9) |
| ADS::ConcurrentCuckooTable | 2.81 (0.99) | 4.88 (1) |
| tbb::concurrent_hash_map | 6.08 (2.1) | 10.2 (2.2) |
| tbb::concurrent_unordered_map | 7.85 (2.8) | 14.3 (3) |
| libcuckoo::cuckoohash_map | 4.3 (1.5) | 8.18 (1.7) |
| parlay::hashtable (keys only) | 1.64 (0.58) | 2.67 (0.57) |
| growt uaGrow | 2.61 (0.92) | 4.63 (0.99) |
| growt usGrow | 2.8 (0.98) | 5.18 (1.1) |

**parallel hash find absent t8** (noise A/A at most 1%)

| | uint64, n = 1000000 | uint64, n = 4000000 |
|---|---|---|
| ADS::ConcurrentFlatTable | 1.3 | 1.58 |
| ADS::ConcurrentFlatTable (keys only) | 1.26 (0.97) | 1.54 (0.97) |
| ADS::ConcurrentCuckooTable | 0.892 (0.69) | 1.3 (0.82) |
| tbb::concurrent_hash_map | 5.69 (4.4) | 9.43 (6) |
| tbb::concurrent_unordered_map | 8.72 (6.7) | 17.9 (11) |
| libcuckoo::cuckoohash_map | 3.63 (2.8) | 7.29 (4.6) |
| parlay::hashtable (keys only) | 2.26 (1.7) | 3.77 (2.4) |
| growt uaGrow | 3.71 (2.9) | 7.15 (4.5) |
| growt usGrow | 3.83 (2.9) | 7.65 (4.8) |

**parallel hash insert grow t8** (noise A/A at most 5%)

| | uint64, n = 1000000 | uint64, n = 4000000 |
|---|---|---|
| ADS::ConcurrentFlatTable | 29.6 | 35.6 |
| ADS::ConcurrentFlatTable (keys only) | 8.07 (0.27) | 19.1 (0.54) |
| ADS::ConcurrentCuckooTable | 15.2 (0.51) | 15.7 (0.44) |
| tbb::concurrent_hash_map | 31 (1) | 50.4 (1.4) |
| tbb::concurrent_unordered_map | 54.3 (1.8) | 77.1 (2.2) |
| libcuckoo::cuckoohash_map | 34.6 (1.2) | 47.9 (1.3) |
| growt uaGrow | 11.7 (0.39) | 15.9 (0.45) |
| growt usGrow | 13.1 (0.44) | 16.3 (0.46) |

**parallel hash find-or-insert t8** (noise A/A at most 0%)

| | uint64, n = 1000000 | uint64, n = 4000000 |
|---|---|---|
| ADS::ConcurrentFlatTable | 4.39 | 7.08 |
| ADS::ConcurrentFlatTable (keys only) | 3.44 (0.78) | 5.99 (0.85) |
| ADS::ConcurrentCuckooTable | 6.59 (1.5) | 9.13 (1.3) |
| tbb::concurrent_hash_map | 26.9 (6.1) | 31.3 (4.4) |
| tbb::concurrent_unordered_map | 39.6 (9) | 52.5 (7.4) |
| libcuckoo::cuckoohash_map | 8.58 (2) | 16.6 (2.3) |
| parlay::hashtable (keys only) | 2.73 (0.62) | 3.41 (0.48) |
| growt uaGrow | 4.53 (1) | 7.75 (1.1) |
| growt usGrow | 5.79 (1.3) | 8.78 (1.2) |

**parallel hash mixed 90/10 t8** (noise A/A at most 0%)

| | uint64, n = 1000000 | uint64, n = 4000000 |
|---|---|---|
| ADS::ConcurrentFlatTable | 2.85 | 4.42 |
| ADS::ConcurrentFlatTable (keys only) | 2.41 (0.85) | 3.96 (0.9) |
| ADS::ConcurrentCuckooTable | 2.94 (1) | 4.45 (1) |
| tbb::concurrent_hash_map | 13 (4.6) | 18.4 (4.2) |
| tbb::concurrent_unordered_map | 17.1 (6) | 28.7 (6.5) |
| libcuckoo::cuckoohash_map | 5.38 (1.9) | 9.41 (2.1) |
| parlay::hashtable (keys only) | 2.13 (0.75) | 2.9 (0.66) |
| growt uaGrow | 3.23 (1.1) | 5.2 (1.2) |
| growt usGrow | 3.56 (1.2) | 5.94 (1.3) |

**parallel closed find-or-insert t8** (noise A/A at most 0%)

| | state32, n = 1000000 | state32, n = 4000000 |
|---|---|---|
| ADS::ConcurrentFlatTable | 11.7 | 16.5 |
| ADS::ConcurrentCuckooTable | 18.1 (1.5) | 21.9 (1.3) |
| tbb::concurrent_hash_map | 34.5 (2.9) | 42.9 (2.6) |
| libcuckoo::cuckoohash_map | 23.2 (2) | 30.2 (1.8) |
| growt uaGrow | 22.9 (2) | 34.8 (2.1) |

**parallel closed find t8** (noise A/A at most 3%)

| | state32, n = 1000000 | state32, n = 4000000 |
|---|---|---|
| ADS::ConcurrentFlatTable | 7.45 | 10.1 |
| ADS::ConcurrentCuckooTable | 9.29 (1.2) | 11.4 (1.1) |
| tbb::concurrent_hash_map | 10.4 (1.4) | 14.5 (1.4) |
| libcuckoo::cuckoohash_map | 7.82 (1) | 11.3 (1.1) |
| growt uaGrow | 6.11 (0.82) | 9 (0.89) |

**parallel pq fill-drain t8** (noise A/A at most 1%)

| | uint64, n = 1000000 | uint64, n = 4000000 |
|---|---|---|
| ADS::MultiQueue | 25.8 | 31.1 |
| ADS::MultiQueue s=1 | 41.5 (1.6) | 46.1 (1.5) |
| ADS::MultiQueue c=4 s=64 | 19 (0.74) | 24.3 (0.78) |
| ADS::MultiQueue exact | 511 (20) | 566 (18) |
| tbb::concurrent_priority_queue | 328 (13) | 377 (12) |
| multiqueue (Williams et al.) | 25.9 (1) | 33.4 (1.1) |
| multiqueue (Williams et al.) s=1 | 48.2 (1.9) | 53.3 (1.7) |
| k-LSM k=256 | 89.8 (3.5) | 110 (3.5) |
| k-LSM k=4096 | 79.9 (3.1) | 100 (3.2) |

**parallel pq hold t8** (noise A/A at most 2%)

| | uint64, n = 1000000 | uint64, n = 4000000 |
|---|---|---|
| ADS::MultiQueue | 11.4 | 12.8 |
| ADS::MultiQueue s=1 | 30.5 (2.7) | 30.9 (2.4) |
| ADS::MultiQueue c=4 s=64 | 3.91 (0.34) | 4.51 (0.35) |
| ADS::MultiQueue exact | 363 (32) | 410 (32) |
| tbb::concurrent_priority_queue | 156 (14) | 170 (13) |
| multiqueue (Williams et al.) | 10.7 (0.94) | 11.6 (0.91) |
| multiqueue (Williams et al.) s=1 | 37 (3.3) | 34.1 (2.7) |
| k-LSM k=256 | 12.2 (1.1) | 12 (0.94) |
| k-LSM k=4096 | 11.1 (0.98) | 12 (0.94) |

**parallel pq rank error mean t8** (noise A/A at most 2%)

| | uint64, n = 1000000 |
|---|---|
| ADS::MultiQueue | 7.33 |
| ADS::MultiQueue s=1 | 11.2 (1.5) |
| ADS::MultiQueue c=4 s=64 | 12 (1.6) |
| ADS::MultiQueue exact | 0.0001 (1.4e-05) |
| multiqueue (Williams et al.) | 7.24 (0.99) |
| multiqueue (Williams et al.) s=1 | 11.1 (1.5) |
| k-LSM k=256 | 26.8 (3.6) |
| k-LSM k=4096 | 31.4 (4.3) |

**parallel pq rank error max t8** (noise A/A at most 28%)

| | uint64, n = 1000000 |
|---|---|
| ADS::MultiQueue | 312 |
| ADS::MultiQueue s=1 | 554 (1.8) |
| ADS::MultiQueue c=4 s=64 | 211 (0.68) |
| ADS::MultiQueue exact | 1 (0.0032) |
| multiqueue (Williams et al.) | 231 (0.74) |
| multiqueue (Williams et al.) s=1 | 546 (1.8) |
| k-LSM k=256 | 70 (0.22) |
| k-LSM k=4096 | 90 (0.29) |

**parallel bnb w0 t8** (noise A/A at most 14%)

| | uint64, n = 262143 | uint64, n = 2097151 |
|---|---|---|
| ADS::StealingFrontier | 12.6 | 11.8 |
| ADS::MultiQueue | 21.1 (1.7) | 23.1 (1.9) |
| tbb::concurrent_priority_queue | 267 (21) | 292 (25) |
| ADS::StealingFrontier bounds | 17.2 (1.4) | 17.2 (1.5) |
| std::priority_queue locked, half stolen | 14.3 (1.1) | 9.95 (0.84) |

**parallel bnb w256 t8** (noise A/A at most 0%)

| | uint64, n = 262143 | uint64, n = 2097151 |
|---|---|---|
| ADS::StealingFrontier | 122 | 124 |
| ADS::MultiQueue | 130 (1.1) | 133 (1.1) |
| tbb::concurrent_priority_queue | 291 (2.4) | 318 (2.6) |
| ADS::StealingFrontier bounds | 126 (1) | 128 (1) |
| std::priority_queue locked, half stolen | 119 (0.98) | 121 (0.98) |

**parallel bnb-dive w0 t8** (noise A/A at most 0%)

| | uint64, n = 262143 | uint64, n = 2097151 |
|---|---|---|
| ADS::StealingFrontier | 2.66 | 2.58 |
| ADS::MultiQueue | 11.4 (4.3) | 11.6 (4.5) |
| tbb::concurrent_priority_queue | 129 (49) | 130 (50) |
| ADS::StealingFrontier bounds | 5.4 (2) | 5.23 (2) |
| std::priority_queue locked, half stolen | 5.01 (1.9) | 3.71 (1.4) |

**parallel bnb-dive w256 t8** (noise A/A at most 0%)

| | uint64, n = 262143 | uint64, n = 2097151 |
|---|---|---|
| ADS::StealingFrontier | 114 | 114 |
| ADS::MultiQueue | 119 (1) | 119 (1) |
| tbb::concurrent_priority_queue | 195 (1.7) | 196 (1.7) |
| ADS::StealingFrontier bounds | 116 (1) | 116 (1) |
| std::priority_queue locked, half stolen | 115 (1) | 114 (1) |

**joins union t8** (no A/A run: the noise is that of the other tables)

| | m=1000000, n = 1000000 | m=10000, n = 1000000 |
|---|---|---|
| std::map | 79.8 | 4.25 |
| A/A | 80.5 (1) | 4.2 (0.99) |
| AVLTree | 40.1 (0.5) | 6.24 (1.5) |
| AVLTree pool | 6.66 (0.084) | 0.774 (0.18) |
| RedBlackTree | 47.7 (0.6) | 7.52 (1.8) |
| RedBlackTree pool | 7.56 (0.095) | 0.965 (0.23) |
| Treap | 47.9 (0.6) | 7.32 (1.7) |
| Treap pool | 7.33 (0.092) | 0.925 (0.22) |
| JoinAVLTree | 37.9 (0.47) | 5.93 (1.4) |
| JoinAVLTree pool | 6.44 (0.081) | 0.764 (0.18) |
| JoinRedBlackTree | 46.4 (0.58) | 7.64 (1.8) |
| JoinRedBlackTree pool | 7.13 (0.089) | 0.98 (0.23) |
| WeightBalancedTree | 37.4 (0.47) | 6.46 (1.5) |
| WeightBalancedTree pool | 6.4 (0.08) | 0.793 (0.19) |
| JoinTreap | 46.3 (0.58) | 7.15 (1.7) |
| JoinTreap pool | 7.13 (0.089) | 0.905 (0.21) |
| PAM AVL | 8.96 (0.11) | 1.22 (0.29) |
| PAM RB | 9.3 (0.12) | 1.6 (0.38) |
| PAM WB | 7.91 (0.099) | 1.23 (0.29) |
| PAM treap | 10.2 (0.13) | 1.53 (0.36) |

**joins intersection t8** (no A/A run: the noise is that of the other tables)

| | m=1000000, n = 1000000 | m=10000, n = 1000000 |
|---|---|---|
| std::map | 112 | 27.6 |
| A/A | 113 (1) | 27.3 (0.99) |
| AVLTree | 47.1 (0.42) | 34.4 (1.2) |
| AVLTree pool | 15.7 (0.14) | 22.6 (0.82) |
| RedBlackTree | 57.8 (0.52) | 40.5 (1.5) |
| RedBlackTree pool | 18 (0.16) | 22.7 (0.82) |
| Treap | 51.9 (0.46) | 35.5 (1.3) |
| Treap pool | 16.6 (0.15) | 22.2 (0.8) |
| JoinAVLTree | 43.5 (0.39) | 23.2 (0.84) |
| JoinAVLTree pool | 14.7 (0.13) | 22.1 (0.8) |
| JoinRedBlackTree | 50.1 (0.45) | 24.4 (0.88) |
| JoinRedBlackTree pool | 15.1 (0.13) | 22.2 (0.8) |
| WeightBalancedTree | 43.4 (0.39) | 24.2 (0.88) |
| WeightBalancedTree pool | 14.9 (0.13) | 22 (0.8) |
| JoinTreap | 49.7 (0.44) | 26.4 (0.96) |
| JoinTreap pool | 15.6 (0.14) | 21.6 (0.78) |
| PAM AVL | 13 (0.12) | 9.67 (0.35) |
| PAM RB | 13.7 (0.12) | 9.41 (0.34) |
| PAM WB | 12.3 (0.11) | 9.12 (0.33) |
| PAM treap | 14 (0.12) | 9.96 (0.36) |

**joins difference t8** (no A/A run: the noise is that of the other tables)

| | m=1000000, n = 1000000 | m=10000, n = 1000000 |
|---|---|---|
| std::map | 87.1 | 5.63 |
| A/A | 88.9 (1) | 5.63 (1) |
| AVLTree | 47.1 (0.54) | 7.04 (1.3) |
| AVLTree pool | 14.3 (0.16) | 0.936 (0.17) |
| RedBlackTree | 59.9 (0.69) | 8.83 (1.6) |
| RedBlackTree pool | 18.6 (0.21) | 1.15 (0.2) |
| Treap | 52.5 (0.6) | 7.85 (1.4) |
| Treap pool | 15.6 (0.18) | 1.03 (0.18) |
| JoinAVLTree | 45 (0.52) | 6.73 (1.2) |
| JoinAVLTree pool | 14.1 (0.16) | 0.918 (0.16) |
| JoinRedBlackTree | 52.7 (0.6) | 8.78 (1.6) |
| JoinRedBlackTree pool | 13.7 (0.16) | 1.2 (0.21) |
| WeightBalancedTree | 44.6 (0.51) | 7.22 (1.3) |
| WeightBalancedTree pool | 14.5 (0.17) | 0.939 (0.17) |
| JoinTreap | 50.5 (0.58) | 7.6 (1.3) |
| JoinTreap pool | 15 (0.17) | 0.989 (0.18) |
| PAM AVL | 12.3 (0.14) | 1.18 (0.21) |
| PAM RB | 13.2 (0.15) | 1.16 (0.21) |
| PAM WB | 11.7 (0.13) | 1.01 (0.18) |
| PAM treap | 13.3 (0.15) | 1.51 (0.27) |

**joins multi-insert t8** (no A/A run: the noise is that of the other tables)

| | m=1000000, n = 1000000 | m=10000, n = 1000000 |
|---|---|---|
| std::map | 186 | 555 |
| A/A | 187 (1) | 550 (0.99) |
| AVLTree | 105 (0.57) | 483 (0.87) |
| AVLTree pool | 26.4 (0.14) | 77.1 (0.14) |
| RedBlackTree | 148 (0.8) | 610 (1.1) |
| RedBlackTree pool | 32.5 (0.17) | 93.6 (0.17) |
| Treap | 127 (0.68) | 680 (1.2) |
| Treap pool | 28.5 (0.15) | 99.8 (0.18) |
| JoinAVLTree | 105 (0.57) | 466 (0.84) |
| JoinAVLTree pool | 26.8 (0.14) | 76.3 (0.14) |
| JoinRedBlackTree | 113 (0.61) | 510 (0.92) |
| JoinRedBlackTree pool | 27.3 (0.15) | 82.5 (0.15) |
| WeightBalancedTree | 132 (0.71) | 538 (0.97) |
| WeightBalancedTree pool | 28.1 (0.15) | 82.2 (0.15) |
| JoinTreap | 124 (0.67) | 665 (1.2) |
| JoinTreap pool | 28.2 (0.15) | 98.9 (0.18) |
| PAM AVL | 18.1 (0.097) | 99.7 (0.18) |
| PAM RB | 19 (0.1) | 97.1 (0.18) |
| PAM WB | 16.5 (0.089) | 83.1 (0.15) |
| PAM treap | 20.6 (0.11) | 132 (0.24) |

**joins build t8** (no A/A run: the noise is that of the other tables)

| | m=1000000, n = 1000000 | m=10000, n = 1000000 |
|---|---|---|
| std::map | 167 | 96.5 |
| A/A | 163 (0.97) | 95.8 (0.99) |
| AVLTree | 32 (0.19) | 32.3 (0.33) |
| AVLTree pool | 15.5 (0.092) | 15.5 (0.16) |
| RedBlackTree | 31.7 (0.19) | 31.4 (0.33) |
| RedBlackTree pool | 16.9 (0.1) | 15.5 (0.16) |
| Treap | 42.9 (0.26) | 43.9 (0.45) |
| Treap pool | 17.4 (0.1) | 17.7 (0.18) |
| JoinAVLTree | 43.4 (0.26) | 43.6 (0.45) |
| JoinAVLTree pool | 21.7 (0.13) | 21.9 (0.23) |
| JoinRedBlackTree | 45.6 (0.27) | 45.7 (0.47) |
| JoinRedBlackTree pool | 22.5 (0.13) | 22.5 (0.23) |
| WeightBalancedTree | 42.5 (0.25) | 43.4 (0.45) |
| WeightBalancedTree pool | 20.9 (0.13) | 22.3 (0.23) |
| JoinTreap | 45.3 (0.27) | 45.1 (0.47) |
| JoinTreap pool | 19.1 (0.11) | 19.2 (0.2) |
| PAM AVL | 13 (0.078) | 13 (0.13) |
| PAM RB | 13 (0.078) | 13 (0.13) |
| PAM WB | 11.9 (0.071) | 11.9 (0.12) |
| PAM treap | 14.5 (0.087) | 14.6 (0.15) |

**joins aug-union t8** (no A/A run: the noise is that of the other tables)

| | m=1000000, n = 1000000 | m=10000, n = 1000000 |
|---|---|---|
| JoinAVLTree aug | 36.1 | 5.99 |
| JoinAVLTree aug pool | 6.31 (0.17) | 0.765 (0.13) |
| JoinRedBlackTree aug | 44.8 (1.2) | 7.64 (1.3) |
| JoinRedBlackTree aug pool | 6.9 (0.19) | 0.986 (0.16) |
| WeightBalancedTree aug | 32.8 (0.91) | 6.42 (1.1) |
| WeightBalancedTree aug pool | 6.17 (0.17) | 0.822 (0.14) |
| JoinTreap aug | 42.7 (1.2) | 6.99 (1.2) |
| JoinTreap aug pool | 6.89 (0.19) | 0.897 (0.15) |
| PAM AVL aug | 9.49 (0.26) | 1.33 (0.22) |
| PAM RB aug | 10.7 (0.3) | 1.86 (0.31) |
| PAM WB aug | 9.14 (0.25) | 1.34 (0.22) |
| PAM treap aug | 11.1 (0.31) | 1.66 (0.28) |

**joins aug-range t8** (no A/A run: the noise is that of the other tables)

| | m=1000000, n = 1000000 | m=10000, n = 1000000 |
|---|---|---|
| JoinAVLTree aug | 478 | 961 |
| JoinAVLTree aug pool | 61.8 (0.13) | 152 (0.16) |
| JoinRedBlackTree aug | 485 (1) | 964 (1) |
| JoinRedBlackTree aug pool | 61.9 (0.13) | 152 (0.16) |
| WeightBalancedTree aug | 487 (1) | 961 (1) |
| WeightBalancedTree aug pool | 62.9 (0.13) | 153 (0.16) |
| JoinTreap aug | 687 (1.4) | 1.27e+03 (1.3) |
| JoinTreap aug pool | 81.3 (0.17) | 191 (0.2) |
| PAM AVL aug | 82.2 (0.17) | 122 (0.13) |
| PAM RB aug | 82.1 (0.17) | 121 (0.13) |
| PAM WB aug | 77.1 (0.16) | 115 (0.12) |
| PAM treap aug | 105 (0.22) | 163 (0.17) |

**greedy kruskal t8** (noise A/A at most 0%)

| | gnm8, n = 1000000 | gnm8, n = 10000000 |
|---|---|---|
| ADS pool | 48.4 | 61.6 |
| ADS pool filter | 41.1 (0.85) | 63.8 (1) |
| parlay | 19.9 (0.41) | 26.6 (0.43) |
| parlay filter | 13.7 (0.28) | 19.6 (0.32) |

**greedy forest t8** (noise A/A at most 0%)

| | gnm8, n = 1000000 | gnm8, n = 10000000 |
|---|---|---|
| ADS pool | 13 | 17.6 |
| parlay | 1.65 (0.13) | 3.72 (0.21) |

**greedy mis t8** (noise A/A at most 0%)

| | gnm8, n = 1000000 | gnm8, n = 10000000 |
|---|---|---|
| ADS pool | 0.485 | 0.843 |
| parlay | 0.47 (0.97) | 0.531 (0.63) |

**greedy matching t8** (noise A/A at most 0%)

| | gnm8, n = 1000000 | gnm8, n = 10000000 |
|---|---|---|
| ADS pool | 2.93 | 5.59 |
| parlay | 2.44 (0.83) | 3.91 (0.7) |

**runtime t8** (no A/A run: the noise is that of the other tables)

| | all-to-all b1, n = 1000000 | all-to-all b64, n = 1000000 | round-trip, n = 100000 | tree, n = 1000000 | run, n = 8 | end, n = 8 | full, n = 1000000 | stop, n = 1000000 |
|---|---|---|---|---|---|---|---|---|
| pool locked | 47 | 0.982 | 240 | 6.15 | 6.7e+03 | 1.25e+04 | 1.74 | 6.22e+03 |
| A/A | 46.5 (0.99) | 0.984 (1) | 238 (0.99) | 5.77 (0.94) | 6.65e+03 (0.99) | 1.32e+04 (1.1) | 1.42 (0.82) | 7.28e+03 (1.2) |
| pool locked-std | 46.6 (0.99) | 0.96 (0.98) | 236 (0.98) | 5.89 (0.96) | 7.02e+03 (1) | 1.29e+04 (1) | 1.69 (0.97) | 6.75e+03 (1.1) |
| pool inbox | 29.2 (0.62) | 1.94 (2) | 428 (1.8) | 7.08 (1.2) | 5.06e+03 (0.76) | 8.05e+03 (0.65) | 1.7 (0.98) | 6.41e+03 (1) |
| pool lanes | 28.9 (0.62) | 3.63 (3.7) | 2.31e+03 (9.6) | 5.75 (0.93) | 4.05e+03 (0.6) | 7.67e+03 (0.62) | 5.02 (2.9) | 6.43e+03 (1) |
| pool mesh | 10.5 (0.22) | 0.379 (0.39) | 401 (1.7) | 5.76 (0.94) | 5.15e+03 (0.77) | 8.16e+03 (0.65) | 2.08 (1.2) | 8.85e+03 (1.4) |
| pool mesh-c64 |  |  |  |  |  |  | 3.14 (1.8) |  |
| pool ff-mesh | 7.37 (0.16) | 0.812 (0.83) |  |  |  |  |  |  |
| omp locked | 51.2 (1.1) | 0.747 (0.76) | 260 (1.1) | 2.47 (0.4) | 780 (0.12) | 1.33e+03 (0.11) | 1.6 (0.92) | 7.71e+03 (1.2) |
| omp locked-std | 46.3 (0.98) | 0.982 (1) | 239 (0.99) | 2.82 (0.46) | 870 (0.13) | 1.57e+03 (0.13) | 1.5 (0.86) | 8.38e+03 (1.3) |
| omp inbox | 28.9 (0.61) | 1.82 (1.9) | 284 (1.2) | 2.33 (0.38) | 780 (0.12) | 1.52e+03 (0.12) | 1.58 (0.91) | 8.73e+03 (1.4) |
| omp lanes | 29 (0.62) | 3.61 (3.7) | 2.3e+03 (9.6) | 5.62 (0.91) | 780 (0.12) | 1.54e+03 (0.12) | 4.35 (2.5) | 8.22e+03 (1.3) |
| omp mesh | 9.61 (0.2) | 0.351 (0.36) | 194 (0.81) | 2.81 (0.46) | 790 (0.12) | 1.72e+03 (0.14) | 1.8 (1) | 6.89e+03 (1.1) |
| omp mesh-c64 |  |  |  |  |  |  | 3.12 (1.8) |  |
| omp ff-mesh | 7.46 (0.16) | 0.815 (0.83) |  |  |  |  |  |  |
| tbb locked | 45.7 (0.97) | 0.654 (0.67) | 255 (1.1) | 4.98 (0.81) | 370 (0.055) | 7.88e+03 (0.63) | 1.4 (0.8) | 7.69e+03 (1.2) |
| tbb locked-std | 47 (1) | 0.975 (0.99) | 238 (0.99) | 5.95 (0.97) | 410 (0.061) | 7.95e+03 (0.64) | 1.8 (1) | 7.95e+03 (1.3) |
| tbb inbox | 28.7 (0.61) | 1.82 (1.9) | 311 (1.3) | 7.05 (1.1) | 440 (0.066) | 7.64e+03 (0.61) | 1.92 (1.1) | 9.3e+03 (1.5) |
| tbb lanes | 28.9 (0.61) | 3.63 (3.7) | 2.3e+03 (9.6) | 5.57 (0.91) | 510 (0.076) | 1.59e+04 (1.3) | 5.03 (2.9) | 8.31e+03 (1.3) |
| tbb mesh | 9.24 (0.2) | 0.347 (0.35) | 194 (0.81) | 5.58 (0.91) | 360 (0.054) | 1.77e+04 (1.4) | 1.82 (1) | 9.09e+03 (1.5) |
| tbb mesh-c64 |  |  |  |  |  |  | 3.18 (1.8) |  |
| tbb ff-mesh | 7.4 (0.16) | 0.815 (0.83) |  |  |  |  |  |  |
| ff locked | 36.8 (0.78) | 0.632 (0.64) | 222 (0.92) | 2.53 (0.41) | 1.68e+04 (2.5) | 1.62e+04 (1.3) | 1.62 (0.93) | 1.38e+04 (2.2) |
| ff locked-std | 46.7 (0.99) | 0.981 (1) | 255 (1.1) | 6.59 (1.1) | 1.33e+04 (2) | 1.78e+04 (1.4) | 2.03 (1.2) | 1.36e+04 (2.2) |
| ff inbox | 29.2 (0.62) | 1.96 (2) | 309 (1.3) | 6.88 (1.1) | 1.44e+04 (2.1) | 1.58e+04 (1.3) | 2.35 (1.4) | 1.33e+04 (2.1) |
| ff lanes | 30.1 (0.64) | 3.61 (3.7) | 2.3e+03 (9.6) | 5.59 (0.91) | 1.68e+04 (2.5) | 1.6e+04 (1.3) | 4.43 (2.5) | 1.28e+04 (2.1) |
| ff mesh | 9.81 (0.21) | 0.364 (0.37) | 198 (0.82) | 3.07 (0.5) | 1.69e+04 (2.5) | 1.63e+04 (1.3) | 1.57 (0.9) | 1.6e+04 (2.6) |
| ff mesh-c64 |  |  |  |  |  |  | 3.01 (1.7) |  |
| ff ff-mesh | 7.65 (0.16) | 0.894 (0.91) |  |  |  |  |  |  |

