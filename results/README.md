# Benchmark results

The files of this folder are written by [`bench/run.sh`](../bench/run.sh),
one per run, with a header that records the machine, the compiler, the
load and the date. The tables below are those of the run on the AMD EPYC
9654 of dantzig summarized below and in the [README](../README.md#performance),
turned into Markdown by [`bench/tables.py`](../bench/tables.py), while
[`bench/summary.py`](../bench/summary.py) gives the summary (with
`--short`, the table of the section Summary). The libraries compared, with the
commit or the checksum of each, are listed in
[`dantzig-20261226-1819.competitors.txt`](dantzig-20261226-1819.competitors.txt),
and the code of ADS measured is that of commit f58eda3d. In each table a
row is a structure and a column a case and a size $n$; a cell is the time
in nanoseconds per item for the sorts and the sequences, and per
operation for the other structures, the median of 11 runs, and in
parentheses its ratio to the first row of the table, which is the
structure of the standard library, or that of ADS where the standard
library has none. A row "A/A" is the first structure run a second time,
and its difference from the first row is the noise of the machine (the
heading of each table gives the largest one in that table, and the summary
below the distribution over all of them).

Each structure ran in a process of its own, pinned to core 82 (the
parallel ones to cores 88 to 95) with the memory on NUMA node 0, which holds
these cores, and only while no process of another user ran on that node (see
the summary below for the details of the checks); the load of 0.03 at the
start, and of 1.61 at the end, is that of the other programs on the machine,
which ran on node 1. The benchmarks were built with Highway and, the parallel
ones, with hwloc, and they keep the code of ADS where a structure would
otherwise run on Boost or on abLEMON (e.g., `PointerTable` and
`FlatHashTable`, which a build with Boost puts on `boost::unordered_flat_set`
and `boost::unordered_flat_map`), so that the rows of Boost give the time of
such a build. The earlier runs are kept in this folder:
`fenchel-20261122-0228.tsv` is the run of 22 November on an EPYC 9654 of the
same model (fenchel), of commit 4e814a1d, which these tables replace, with
its list of libraries in `fenchel-20261122-0228.competitors.txt`;
`fenchel-20261120-1020.tsv` is a run on the same machine built without
Highway and hwloc, and the files `frangioni-*.tsv` are two runs on an Intel
Xeon Gold 5120, with fewer benchmarks.

Some cells of this run are not comparable with the others, or with those of
the run of November. The road networks of DIMACS could not be fetched on the
machine, and hence the cells `geometric` of `graphs` are those of the points
of the unit square joined to their nearest neighbors, the visits starting in
the largest component. In `parallel gemm`, the environment of the campaign set
`OPENBLAS_NUM_THREADS=1` (which keeps the builds from hanging under a limit
of memory), so that `ADS::gemm` on an executor ran the one thread of OpenBLAS
at every number of threads, and the rows of OpenBLAS on 4 and 8 threads are
missing; its cells above one thread measure that setting, not the parallel
product (in the run of November, conversely, OpenBLAS ran on the 8 cores of
the process even at one thread, so that its `ADS::gemm` at one thread is not
comparable with this one). Finally, the A/A of the intersections is that of
`std::set_intersection`, whose two runs differ by up to 2 times on the
ratio 1:10 at $10^5$ items (see the summary), and the rank errors of
`MultiQueue` vary from run to run by their nature.

## Summary

The table below summarizes the run, and the README shows a selection of its
rows. All the benchmarks were run once, from 22:33 UTC of 26 December 2026 to
07:03 of 30 December, on an AMD EPYC 9654 (Zen 4, 2 sockets of 96 cores, a
NUMA node per socket) with g++ 13.3 at `-O3 -march=native`, with Highway
(`ADS_WITH_HIGHWAY`) and, for the parallel ones, hwloc. Each structure ran in
a separate process pinned by `taskset` to core 82 of node 0, its SMT sibling
left idle; the second thread of the benchmarks of two threads ran on core 83,
the producers of `mpsc producers` on cores 83 to 86, and the parallel
benchmarks on cores 88 to 95, the 8 cores of one CCD (which share the third
level of the cache), with their SMT siblings left idle. The memory was bound
by `numactl` to node 0. Before each structure, a monitor on core 74 checked
by `pidstat` that no process of another user had used more than 5% of a
processor of node 0 for three checks in a row, and it kept checking during the
run; a run in which one appeared was discarded and done again (41 times),
while the processes on node 1 were allowed. No page was swapped in or out
during any run. In each benchmark, a cell is the median of 11 runs, and the
clock does not include the building of the input (nor, in the programs of
several threads, a first run that starts the threads of the runtime).

A row takes the structure of ADS that is compared with the most libraries
in its benchmark. It gives the time of the standard library divided by
that of ADS, and the same ratio for the strongest library, i.e., the one
of the smallest median (above 1 when ADS is faster). Both are the median
and the range over the cells of the benchmark, i.e., its cases (e.g.,
random, sorted or few distinct keys for the sorts) and its sizes ($10^5$
and $10^6$ items for the containers); when a library has more than one
candidate, a cell takes the fastest of them (e.g., the faster of IPS4o and
IPS2Ra). The first structure of each benchmark was run a second time (the
rows "A/A" of the tables below): over 2765 cells, the two runs differ by
0.3% in the median and by 1.9% at the 90th percentile, and the latter is the
band $b$ of the noise used below. Larger differences are in a few cells: 108%
and 32% in `std::set_intersection` on the ratios 1:10 and 1:1000, up to 39% in
the rank errors of `MultiQueue`, 28% in the `std::priority_queue` of the
multiway merge of records and 24% in the parallel sort of oneTBB on doubles.

The column after each range is the verdict against this band. It is +
when the range lies above $1 + b$, i.e., ADS is faster than the noise in
every cell, and − when the range lies below $1 / ( 1 + b )$, i.e., ADS is
slower in every cell. It is ≈ when the median is between $1 / ( 1 + b )$
and $1 + b$, even if some cells fall outside, and ± otherwise, i.e., when
the median is outside the band but some cell is not (usually, ADS is then
faster in some cells and slower in others). Over the 1100 comparisons of
the tables below (each structure of ADS against each library of its
benchmark, the executors of ADS included), there are 516 +, 104 −, 194 ≈
and 286 ±.

<table>
<tr><th>benchmark</th><th>ADS</th><th>std: median</th><th>range</th><th></th><th>strongest</th><th>median</th><th>range</th><th></th></tr>
<tr><td>sort double</td><td><code>ADS::sort</code></td><td align="right">29</td><td align="right">14&nbsp;to&nbsp;68</td><td align="center">+</td><td>scandum</td><td align="right">3.08</td><td align="right">0.93&nbsp;to&nbsp;4.95</td><td align="center">±</td></tr>
<tr><td>sort int64</td><td><code>ADS::sort</code></td><td align="right">27</td><td align="right">9.38&nbsp;to&nbsp;66</td><td align="center">+</td><td>scandum</td><td align="right">2.54</td><td align="right">0.96&nbsp;to&nbsp;3.45</td><td align="center">±</td></tr>
<tr><td>sort record</td><td><code>ADS::sort</code></td><td align="right">6.09</td><td align="right">1.90&nbsp;to&nbsp;28</td><td align="center">+</td><td>IPS4o</td><td align="right">1.14</td><td align="right">0.71&nbsp;to&nbsp;12</td><td align="center">±</td></tr>
<tr><td>sort string</td><td><code>ADS::sort</code></td><td align="right">7.55</td><td align="right">5.01&nbsp;to&nbsp;9.31</td><td align="center">+</td><td>ska_sort</td><td align="right">2.27</td><td align="right">1.26&nbsp;to&nbsp;2.83</td><td align="center">+</td></tr>
<tr><td>sort uint32</td><td><code>ADS::sort</code></td><td align="right">40</td><td align="right">8.70&nbsp;to&nbsp;115</td><td align="center">+</td><td>scandum</td><td align="right">2.47</td><td align="right">1.10&nbsp;to&nbsp;5.80</td><td align="center">+</td></tr>
<tr><td>dictionaries</td><td><code>ADS::FlatHashTable</code></td><td align="right">3.88</td><td align="right">1.91&nbsp;to&nbsp;7.48</td><td align="center">+</td><td>Boost</td><td align="right">0.80</td><td align="right">0.69&nbsp;to&nbsp;1.62</td><td align="center">±</td></tr>
<tr><td>priority</td><td><code>ADS::DaryHeap d=4</code></td><td align="right">1.04</td><td align="right">0.97&nbsp;to&nbsp;1.36</td><td align="center">±</td><td>tlx</td><td align="right">0.77</td><td align="right">0.58&nbsp;to&nbsp;1.25</td><td align="center">±</td></tr>
<tr><td>sequences</td><td><code>ADS::ArraySequence</code></td><td align="right">1.02</td><td align="right">0.98&nbsp;to&nbsp;1.06</td><td align="center">±</td><td>Boost</td><td align="right">1.00</td><td align="right">0.95&nbsp;to&nbsp;1.47</td><td align="center">≈</td></tr>
<tr><td>memory</td><td><code>ADS::ObjectPool</code></td><td align="right">8.87</td><td align="right">3.84&nbsp;to&nbsp;14</td><td align="center">+</td><td>Boost</td><td align="right">1.79</td><td align="right">1.13&nbsp;to&nbsp;11</td><td align="center">+</td></tr>
<tr><td>allocators</td><td><code>ADS::PoolAllocator concurrent</code></td><td align="right">1.62</td><td align="right">1.21&nbsp;to&nbsp;2.20</td><td align="center">+</td><td>mimalloc</td><td align="right">1.03</td><td align="right">0.82&nbsp;to&nbsp;2.15</td><td align="center">±</td></tr>
<tr><td>positions</td><td><code>ADS::PositionIndex</code></td><td align="right">1.37</td><td align="right">0.57&nbsp;to&nbsp;2.50</td><td align="center">±</td><td>Boost</td><td align="right">0.92</td><td align="right">0.71&nbsp;to&nbsp;1.52</td><td align="center">±</td></tr>
<tr><td>assembly</td><td><code>ADS::assembleCsc</code></td><td align="right">27</td><td align="right">20&nbsp;to&nbsp;48</td><td align="center">+</td><td>Eigen</td><td align="right">1.32</td><td align="right">0.97&nbsp;to&nbsp;1.71</td><td align="center">±</td></tr>
<tr><td>fingerprints</td><td><code>ADS::rowFingerprint</code></td><td align="right">6.67</td><td align="right">3.23&nbsp;to&nbsp;11</td><td align="center">+</td><td>Boost</td><td align="right">8.67</td><td align="right">1.83&nbsp;to&nbsp;12</td><td align="center">+</td></tr>
<tr><td>bignum</td><td><code>ADS::BigInteger</code></td><td></td><td></td><td></td><td>GMP</td><td align="right">1.00</td><td align="right">0.82&nbsp;to&nbsp;1.13</td><td align="center">≈</td></tr>
<tr><td>hash functions</td><td><code>ADS::FastHash</code></td><td align="right">2.56</td><td align="right">1.87&nbsp;to&nbsp;6.19</td><td align="center">+</td><td>Abseil</td><td align="right">1.07</td><td align="right">0.90&nbsp;to&nbsp;1.78</td><td align="center">±</td></tr>
<tr><td>hash maps</td><td><code>ADS::FlatHashTable</code></td><td align="right">3.73</td><td align="right">1.49&nbsp;to&nbsp;22</td><td align="center">+</td><td>unordered_dense</td><td align="right">0.89</td><td align="right">0.07&nbsp;to&nbsp;1.52</td><td align="center">±</td></tr>
<tr><td>filters</td><td><code>ADS::CuckooFilter 8</code></td><td></td><td></td><td></td><td>fastfilter</td><td align="right">1.50</td><td align="right">0.96&nbsp;to&nbsp;2.81</td><td align="center">±</td></tr>
<tr><td>perfect hashing</td><td><code>ADS::MinimalPerfectHash</code></td><td></td><td></td><td></td><td>PTHash</td><td align="right">1.40</td><td align="right">1.30&nbsp;to&nbsp;1.46</td><td align="center">+</td></tr>
<tr><td>search</td><td><code>ADS::StringSearcher</code></td><td align="right">4.70</td><td align="right">0.27&nbsp;to&nbsp;74</td><td align="center">±</td><td>libc</td><td align="right">3.35</td><td align="right">0.31&nbsp;to&nbsp;29</td><td align="center">±</td></tr>
<tr><td>suffix array</td><td><code>ADS::suffixArray</code></td><td></td><td></td><td></td><td>libsais</td><td align="right">1.20</td><td align="right">0.86&nbsp;to&nbsp;11</td><td align="center">±</td></tr>
<tr><td>lcp</td><td><code>ADS::lcpArrayPhi</code></td><td></td><td></td><td></td><td>libsais</td><td align="right">1.06</td><td align="right">0.75&nbsp;to&nbsp;1.20</td><td align="center">±</td></tr>
<tr><td>edit distance</td><td><code>ADS::levenshtein</code></td><td></td><td></td><td></td><td>rapidfuzz</td><td align="right">1.63</td><td align="right">0.98&nbsp;to&nbsp;143</td><td align="center">±</td></tr>
<tr><td>lcs</td><td><code>ADS::lcsLength</code></td><td></td><td></td><td></td><td>rapidfuzz</td><td align="right">1.30</td><td align="right">1.14&nbsp;to&nbsp;1.46</td><td align="center">+</td></tr>
<tr><td>approximate search</td><td><code>ADS::approximateMatches</code></td><td></td><td></td><td></td><td>edlib</td><td align="right">1.78</td><td align="right">1.07&nbsp;to&nbsp;4.97</td><td align="center">+</td></tr>
<tr><td>gcd</td><td><code>ADS::binaryGcd</code></td><td align="right">1.39</td><td align="right">0.70&nbsp;to&nbsp;2.09</td><td align="center">±</td><td>Boost</td><td align="right">1.10</td><td align="right">1.05&nbsp;to&nbsp;1.15</td><td align="center">+</td></tr>
<tr><td>powmod</td><td><code>ADS::powMod</code></td><td></td><td></td><td></td><td>hurchalla</td><td align="right">0.88</td><td align="right">0.87&nbsp;to&nbsp;0.94</td><td align="center">−</td></tr>
<tr><td>isprime</td><td><code>ADS::isPrime</code></td><td></td><td></td><td></td><td>hurchalla</td><td align="right">0.93</td><td align="right">0.90&nbsp;to&nbsp;0.94</td><td align="center">−</td></tr>
<tr><td>factorize</td><td><code>ADS::factorize</code></td><td></td><td></td><td></td><td>hurchalla</td><td align="right">1.05</td><td align="right">1.00&nbsp;to&nbsp;1.09</td><td align="center">±</td></tr>
<tr><td>generators</td><td><code>ADS::Xoshiro256</code></td><td align="right">2.20</td><td align="right">2.15&nbsp;to&nbsp;2.25</td><td align="center">+</td><td>PCG</td><td align="right">1.17</td><td align="right">1.14&nbsp;to&nbsp;1.20</td><td align="center">+</td></tr>
<tr><td>discrete</td><td><code>ADS::AliasTable</code></td><td align="right">12</td><td align="right">7.14&nbsp;to&nbsp;17</td><td align="center">+</td><td>Boost</td><td align="right">2.20</td><td align="right">2.11&nbsp;to&nbsp;2.32</td><td align="center">+</td></tr>
<tr><td>bounded</td><td><code>ADS::uniformBelow</code></td><td align="right">1.00</td><td align="right">1.00&nbsp;to&nbsp;1.00</td><td align="center">≈</td><td>Boost</td><td align="right">1.79</td><td align="right">1.78&nbsp;to&nbsp;1.79</td><td align="center">+</td></tr>
<tr><td>shuffle</td><td><code>ADS::shuffleFast</code></td><td align="right">1.13</td><td align="right">1.09&nbsp;to&nbsp;1.18</td><td align="center">+</td><td></td><td></td><td></td><td></td></tr>
<tr><td>sampling</td><td><code>ADS::sampleBySkips</code></td><td align="right">67</td><td align="right">7.57&nbsp;to&nbsp;9879</td><td align="center">+</td><td></td><td></td><td></td><td></td></tr>
<tr><td>queue</td><td><code>ADS::RingDeque</code></td><td align="right">1.61</td><td align="right">1.57&nbsp;to&nbsp;1.92</td><td align="center">+</td><td>Boost</td><td align="right">1.50</td><td align="right">1.01&nbsp;to&nbsp;2.35</td><td align="center">±</td></tr>
<tr><td>deque</td><td><code>ADS::RingDeque</code></td><td align="right">1.10</td><td align="right">1.09&nbsp;to&nbsp;1.10</td><td align="center">+</td><td>Boost</td><td align="right">0.97</td><td align="right">0.96&nbsp;to&nbsp;0.97</td><td align="center">−</td></tr>
<tr><td>stack</td><td><code>ADS::RingDeque</code></td><td align="right">0.87</td><td align="right">0.83&nbsp;to&nbsp;0.92</td><td align="center">−</td><td>Boost</td><td align="right">2.00</td><td align="right">1.93&nbsp;to&nbsp;2.06</td><td align="center">+</td></tr>
<tr><td>spsc</td><td><code>ADS::SPSCQueue</code></td><td></td><td></td><td></td><td>rigtorp</td><td align="right">0.88</td><td align="right">0.69&nbsp;to&nbsp;0.97</td><td align="center">−</td></tr>
<tr><td>mpsc</td><td><code>ADS::MPSCInbox</code></td><td></td><td></td><td></td><td>moodycamel</td><td align="right">1.58</td><td align="right">1.51&nbsp;to&nbsp;1.65</td><td align="center">+</td></tr>
<tr><td>mpsc producers</td><td><code>ADS::MPSCInbox</code></td><td></td><td></td><td></td><td>moodycamel</td><td align="right">1.35</td><td align="right">0.99&nbsp;to&nbsp;1.72</td><td align="center">±</td></tr>
<tr><td>hull</td><td><code>ADS::convexHull</code></td><td></td><td></td><td></td><td>CGAL</td><td align="right">4.53</td><td align="right">2.87&nbsp;to&nbsp;8.43</td><td align="center">+</td></tr>
<tr><td>gemm</td><td><code>ADS::gemm</code></td><td></td><td></td><td></td><td>OpenBLAS</td><td align="right">1.00</td><td align="right">0.99&nbsp;to&nbsp;1.00</td><td align="center">≈</td></tr>
<tr><td>transpose</td><td><code>ADS::transpose</code></td><td></td><td></td><td></td><td>Eigen</td><td align="right">1.77</td><td align="right">1.30&nbsp;to&nbsp;2.91</td><td align="center">+</td></tr>
<tr><td>spmv</td><td><code>ADS::CsrMatrix</code></td><td></td><td></td><td></td><td>Eigen</td><td align="right">1.05</td><td align="right">0.95&nbsp;to&nbsp;1.24</td><td align="center">±</td></tr>
<tr><td>sptranspose</td><td><code>ADS::CsrMatrix</code></td><td></td><td></td><td></td><td>Eigen</td><td align="right">1.02</td><td align="right">0.71&nbsp;to&nbsp;1.62</td><td align="center">±</td></tr>
<tr><td>bitvector</td><td><code>ADS::RankSelect</code></td><td></td><td></td><td></td><td>sdsl</td><td align="right">1.15</td><td align="right">0.19&nbsp;to&nbsp;27</td><td align="center">±</td></tr>
<tr><td>rrr</td><td><code>ADS::RRRBitVector</code></td><td></td><td></td><td></td><td>sdsl</td><td align="right">1.24</td><td align="right">0.82&nbsp;to&nbsp;7.21</td><td align="center">±</td></tr>
<tr><td>eliasfano</td><td><code>ADS::EliasFano</code></td><td></td><td></td><td></td><td>sux</td><td align="right">0.93</td><td align="right">0.70&nbsp;to&nbsp;6.72</td><td align="center">±</td></tr>
<tr><td>parentheses</td><td><code>ADS::BalancedParentheses</code></td><td></td><td></td><td></td><td>succinct</td><td align="right">1.32</td><td align="right">1.01&nbsp;to&nbsp;15</td><td align="center">±</td></tr>
<tr><td>wavelet</td><td><code>ADS::WaveletMatrix</code></td><td></td><td></td><td></td><td>sdsl</td><td align="right">1.26</td><td align="right">0.89&nbsp;to&nbsp;11</td><td align="center">±</td></tr>
<tr><td>dac</td><td><code>ADS::DirectAccessCodes b=4</code></td><td></td><td></td><td></td><td>sdsl</td><td align="right">1.73</td><td align="right">1.21&nbsp;to&nbsp;1.76</td><td align="center">+</td></tr>
<tr><td>entropy</td><td><code>ADS::huffmanCompress</code></td><td></td><td></td><td></td><td>huff0</td><td align="right">0.94</td><td align="right">0.81&nbsp;to&nbsp;1.27</td><td align="center">±</td></tr>
<tr><td>integers</td><td><code>ADS::binaryPack</code></td><td></td><td></td><td></td><td>FastPFor</td><td align="right">1.05</td><td align="right">0.62&nbsp;to&nbsp;13</td><td align="center">±</td></tr>
<tr><td>bwt</td><td><code>ADS::bwt</code></td><td></td><td></td><td></td><td>libsais</td><td align="right">0.86</td><td align="right">0.72&nbsp;to&nbsp;0.87</td><td align="center">−</td></tr>
<tr><td>rindex</td><td><code>ADS::RIndex</code></td><td></td><td></td><td></td><td>Prezza</td><td align="right">1.57</td><td align="right">0.86&nbsp;to&nbsp;16</td><td align="center">±</td></tr>
<tr><td>fmindex</td><td><code>ADS::FMIndex</code></td><td></td><td></td><td></td><td>sdsl</td><td align="right">2.76</td><td align="right">1.30&nbsp;to&nbsp;3.31</td><td align="center">+</td></tr>
<tr><td>lz</td><td><code>ADS::lzBicriteriaDecode</code></td><td></td><td></td><td></td><td>LZ4</td><td align="right">0.39</td><td align="right">0.37&nbsp;to&nbsp;0.76</td><td align="center">−</td></tr>
<tr><td>space</td><td><code>ADS::RankSelect</code></td><td></td><td></td><td></td><td>pasta</td><td align="right">0.68</td><td align="right">0.66&nbsp;to&nbsp;0.70</td><td align="center">−</td></tr>
<tr><td>multiway merge</td><td><code>ADS::multiwayMerge</code></td><td align="right">2.40</td><td align="right">1.87&nbsp;to&nbsp;3.47</td><td align="center">+</td><td>tlx</td><td align="right">1.76</td><td align="right">0.95&nbsp;to&nbsp;2.08</td><td align="center">±</td></tr>
<tr><td>book mergesort</td><td><code>ADS::FlatLoserTree</code></td><td align="right">1.24</td><td align="right">1.17&nbsp;to&nbsp;1.29</td><td align="center">+</td><td>Boost</td><td align="right">1.12</td><td align="right">1.07&nbsp;to&nbsp;1.16</td><td align="center">+</td></tr>
<tr><td>bfs</td><td><code>ADS StaticGraph ArrayQueue</code></td><td align="right">1.36</td><td align="right">1.04&nbsp;to&nbsp;1.90</td><td align="center">+</td><td>Boost</td><td align="right">1.07</td><td align="right">1.05&nbsp;to&nbsp;1.16</td><td align="center">+</td></tr>
<tr><td>bfm</td><td><code>ADS StaticGraph ArrayQueue</code></td><td align="right">1.09</td><td align="right">1.01&nbsp;to&nbsp;1.17</td><td align="center">±</td><td>Boost</td><td align="right">1.03</td><td align="right">1.02&nbsp;to&nbsp;1.04</td><td align="center">+</td></tr>
<tr><td>scc</td><td><code>ADS StaticGraph</code></td><td align="right">1.06</td><td align="right">1.02&nbsp;to&nbsp;1.10</td><td align="center">+</td><td>Boost</td><td align="right">1.07</td><td align="right">1.04&nbsp;to&nbsp;1.09</td><td align="center">+</td></tr>
<tr><td>kruskal</td><td><code>ADS UnionFind</code></td><td></td><td></td><td></td><td>Boost</td><td align="right">1.02</td><td align="right">1.00&nbsp;to&nbsp;1.07</td><td align="center">≈</td></tr>
<tr><td>union-find</td><td><code>ADS UnionFind</code></td><td></td><td></td><td></td><td>Boost</td><td align="right">1.06</td><td align="right">1.05&nbsp;to&nbsp;1.07</td><td align="center">+</td></tr>
<tr><td>dijkstra</td><td><code>ADS StaticGraph IndexedDaryHeap&lt;4&gt;</code></td><td align="right">2.30</td><td align="right">0.90&nbsp;to&nbsp;4.51</td><td align="center">±</td><td>Boost</td><td align="right">1.43</td><td align="right">0.68&nbsp;to&nbsp;1.92</td><td align="center">±</td></tr>
<tr><td>prim</td><td><code>ADS StaticGraph IndexedDaryHeap&lt;4&gt;</code></td><td align="right">4.29</td><td align="right">3.29&nbsp;to&nbsp;6.02</td><td align="center">+</td><td>Boost</td><td align="right">1.50</td><td align="right">1.32&nbsp;to&nbsp;2.13</td><td align="center">+</td></tr>
<tr><td>sketches</td><td><code>ADS::CountMinSketch</code></td><td></td><td></td><td></td><td>DataSketches</td><td align="right">1.98</td><td align="right">1.51&nbsp;to&nbsp;2.44</td><td align="center">+</td></tr>
<tr><td>reclaim</td><td><code>ADS::LockFreeQueue HazardPointers</code></td><td></td><td></td><td></td><td>xenium</td><td align="right">1.08</td><td align="right">0.76&nbsp;to&nbsp;1.65</td><td align="center">±</td></tr>
<tr><td>bcc</td><td><code>ADS StaticGraph</code></td><td></td><td></td><td></td><td>Boost</td><td align="right">3.12</td><td align="right">2.14&nbsp;to&nbsp;4.22</td><td align="center">+</td></tr>
<tr><td>concurrent maps</td><td><code>ADS::ConcurrentCuckooTable</code></td><td align="right">2.57</td><td align="right">1.46&nbsp;to&nbsp;8.26</td><td align="center">+</td><td>Boost</td><td align="right">0.81</td><td align="right">0.58&nbsp;to&nbsp;1.32</td><td align="center">±</td></tr>
<tr><td>popcount</td><td><code>ADS::popcount</code></td><td align="right">1.03</td><td align="right">1.02&nbsp;to&nbsp;1.05</td><td align="center">±</td><td>libpopcnt</td><td align="right">1.01</td><td align="right">1.00&nbsp;to&nbsp;1.01</td><td align="center">≈</td></tr>
<tr><td>morton</td><td><code>ADS::mortonEncode</code></td><td></td><td></td><td></td><td>libmorton</td><td align="right">1.34</td><td align="right">1.11&nbsp;to&nbsp;1.56</td><td align="center">+</td></tr>
<tr><td>permutations</td><td><code>ADS::forEachPermutation</code></td><td align="right">2.15</td><td align="right">2.11&nbsp;to&nbsp;2.19</td><td align="center">+</td><td>Hinnant</td><td align="right">2.14</td><td align="right">2.09&nbsp;to&nbsp;2.19</td><td align="center">+</td></tr>
<tr><td>combinations</td><td><code>ADS::forEachCombination</code></td><td align="right">7.67</td><td align="right">6.16&nbsp;to&nbsp;32</td><td align="center">+</td><td>Hinnant</td><td align="right">2.29</td><td align="right">2.27&nbsp;to&nbsp;2.33</td><td align="center">+</td></tr>
<tr><td>exact cover</td><td><code>ADS::FastExactCover</code></td><td></td><td></td><td></td><td>Knuth</td><td align="right">0.98</td><td align="right">0.90&nbsp;to&nbsp;1.08</td><td align="center">±</td></tr>
<tr><td>book cdcl</td><td><code>ADS::DaryHeap d=4</code></td><td align="right">0.99</td><td align="right">0.98&nbsp;to&nbsp;0.99</td><td align="center">≈</td><td>Boost</td><td align="right">0.97</td><td align="right">0.96&nbsp;to&nbsp;0.97</td><td align="center">−</td></tr>
<tr><td>book a-star</td><td><code>ADS::FlatHashTable</code></td><td align="right">1.08</td><td align="right">1.03&nbsp;to&nbsp;1.12</td><td align="center">+</td><td>Boost</td><td align="right">0.94</td><td align="right">0.90&nbsp;to&nbsp;0.97</td><td align="center">−</td></tr>
<tr><td>book subset sum</td><td><code>ADS::BitVector</code></td><td align="right">1.61</td><td align="right">1.61&nbsp;to&nbsp;1.61</td><td align="center">+</td><td>Boost</td><td align="right">0.96</td><td align="right">0.95&nbsp;to&nbsp;0.96</td><td align="center">−</td></tr>
<tr><td>ordered</td><td><code>ADS::BTreeMap</code></td><td align="right">11</td><td align="right">3.05&nbsp;to&nbsp;79</td><td align="center">+</td><td>Abseil</td><td align="right">2.50</td><td align="right">1.39&nbsp;to&nbsp;5.91</td><td align="center">+</td></tr>
<tr><td>array search</td><td><code>ADS::SPlusTree</code></td><td align="right">6.11</td><td align="right">3.58&nbsp;to&nbsp;9.49</td><td align="center">+</td><td>Khuong-Morin</td><td align="right">2.45</td><td align="right">1.73&nbsp;to&nbsp;3.24</td><td align="center">+</td></tr>
<tr><td>select</td><td><code>ADS::nthElement</code></td><td align="right">6.35</td><td align="right">1.36&nbsp;to&nbsp;20</td><td align="center">+</td><td>miniselect</td><td align="right">1.60</td><td align="right">0.70&nbsp;to&nbsp;6.37</td><td align="center">±</td></tr>
<tr><td>rmq</td><td><code>ADS::WordRangeMinimum</code></td><td></td><td></td><td></td><td>sdsl</td><td align="right">1.18</td><td align="right">0.70&nbsp;to&nbsp;27</td><td align="center">±</td></tr>
<tr><td>intersection</td><td><code>ADS::intersect</code></td><td align="right">7.39</td><td align="right">1.29&nbsp;to&nbsp;64</td><td align="center">+</td><td>Lemire</td><td align="right">0.89</td><td align="right">0.34&nbsp;to&nbsp;2.28</td><td align="center">±</td></tr>
<tr><td>mfset</td><td><code>ADS::RemUnionFind</code></td><td></td><td></td><td></td><td>Boost</td><td align="right">1.00</td><td align="right">0.84&nbsp;to&nbsp;8.54</td><td align="center">≈</td></tr>
<tr><td>boolset</td><td><code>ADS::BoolSet</code></td><td></td><td></td><td></td><td>Roaring</td><td align="right">1.96</td><td align="right">1.53&nbsp;to&nbsp;14</td><td align="center">+</td></tr>
<tr><td>bitmap</td><td><code>ADS::RoaringBitmap</code></td><td></td><td></td><td></td><td>Roaring</td><td align="right">1.21</td><td align="right">0.07&nbsp;to&nbsp;11</td><td align="center">±</td></tr>
<tr><td>tries</td><td><code>ADS::AdaptiveRadixTree</code></td><td align="right">1.26</td><td align="right">0.80&nbsp;to&nbsp;4.24</td><td align="center">±</td><td>libart</td><td align="right">1.01</td><td align="right">0.77&nbsp;to&nbsp;1.55</td><td align="center">≈</td></tr>
<tr><td>resolve sssp</td><td><code>ADS reopt</code></td><td></td><td></td><td></td><td>Boost</td><td align="right">8.54</td><td align="right">0.22&nbsp;to&nbsp;32413</td><td align="center">±</td></tr>
<tr><td>resolve mst</td><td><code>ADS reopt</code></td><td></td><td></td><td></td><td>Boost</td><td align="right">34</td><td align="right">0.26&nbsp;to&nbsp;16436</td><td align="center">±</td></tr>
<tr><td>resolve flow</td><td><code>ADS reopt</code></td><td></td><td></td><td></td><td>LEMON</td><td align="right">12</td><td align="right">0.12&nbsp;to&nbsp;27641</td><td align="center">±</td></tr>
<tr><td>resolve assign</td><td><code>ADS reopt</code></td><td></td><td></td><td></td><td>LEMON</td><td align="right">70</td><td align="right">3.87&nbsp;to&nbsp;22062</td><td align="center">+</td></tr>
<tr><td>resolve mcf</td><td><code>ADS reopt</code></td><td></td><td></td><td></td><td>LEMON</td><td align="right">53</td><td align="right">1.10&nbsp;to&nbsp;268</td><td align="center">+</td></tr>
<tr><td>ods lists</td><td><code>ADS::RingDeque</code></td><td></td><td></td><td></td><td>Morin</td><td align="right">5.23</td><td align="right">1.69&nbsp;to&nbsp;78</td><td align="center">+</td></tr>
<tr><td>ods hash</td><td><code>ADS::ChainedHashTable</code></td><td></td><td></td><td></td><td>Morin</td><td align="right">0.84</td><td align="right">0.30&nbsp;to&nbsp;1.05</td><td align="center">±</td></tr>
<tr><td>ssets</td><td><code>ADS::SkipList</code></td><td></td><td></td><td></td><td>Morin</td><td align="right">0.83</td><td align="right">0.65&nbsp;to&nbsp;1.08</td><td align="center">±</td></tr>
<tr><td>ods heaps</td><td><code>ADS::DaryHeap d=2</code></td><td></td><td></td><td></td><td>Morin</td><td align="right">1.11</td><td align="right">1.07&nbsp;to&nbsp;1.20</td><td align="center">+</td></tr>
<tr><td>ods sort</td><td><code>ADS::mergeSort</code></td><td></td><td></td><td></td><td>Morin</td><td align="right">1.80</td><td align="right">1.66&nbsp;to&nbsp;1.95</td><td align="center">+</td></tr>
<tr><td>ods graphs</td><td><code>ADS::ListGraph</code></td><td></td><td></td><td></td><td>Morin</td><td align="right">0.56</td><td align="right">0.36&nbsp;to&nbsp;3.01</td><td align="center">±</td></tr>
<tr><td>sketches: distinct build</td><td><code>ADS::UltraLogLog p=12</code></td><td></td><td></td><td></td><td>DataSketches same m</td><td align="right">1.25</td><td align="right">1.24&nbsp;to&nbsp;1.27</td><td align="center">+</td></tr>
<tr><td>sketches: distinct query</td><td><code>ADS::UltraLogLog p=12</code></td><td></td><td></td><td></td><td>DataSketches same m</td><td align="right">3.93</td><td align="right">3.93&nbsp;to&nbsp;3.93</td><td align="center">+</td></tr>
<tr><td>sketches: distinct merge</td><td><code>ADS::UltraLogLog p=12</code></td><td></td><td></td><td></td><td>DataSketches same m</td><td align="right">1.23</td><td align="right">1.21&nbsp;to&nbsp;1.25</td><td align="center">+</td></tr>
</table>

`ADS::sort()` is faster than `std::sort` in all the cells, by 6.1 to 40 times
in the median of each type of key, the radix sorts accounting for most of it.
It is also faster than the strongest of the other libraries in the median of
each type, by 1.1 to 3.1 times (scandum on the numbers, ska_sort on the strings
and IPS4o on the records), although these tie or win on some cells (e.g., IPS4o
is up to 1.4 times faster on the records, and scandum up to 1.08 times on the
64-bit numbers). In several other benchmarks the engineered structures are
ahead by 1.3 to 2.5 times in the median, e.g., the B-tree against those of
Abseil and tlx, the S+-tree against that of Khuong and Morin, the selection
against miniselect and the multiway merge against tlx. So are the cuckoo
filters against fastfilter, `BoolSet` against Roaring, the transposes and the
assembly of sparse matrices against Eigen, the edit distances against rapidfuzz
and edlib, and the alias table, the stack and the shortest paths and spanning
trees against Boost, while the blocks and cut nodes are 3.1 times faster than
those of Boost and the FM-index 2.8 times faster than that of sdsl. Also,
`suffixArray()` is 1.20 times faster than libsais in the median (with cells
down to 0.86), `MinimalPerfectHash` answers 1.40 times faster than PTHash,
`MPSCInbox` and `MPSCQueue` are 1.6 and 3.5 times faster than the queue of
moodycamel, `CountMinSketch` and UltraLogLog are 1.2 to 3.9 times faster than
DataSketches, and the convex hull is 4.5 times faster than that of CGAL.

On the graphs, the union-find, the sequences, the LCP arrays, the products of
sparse matrices and the hash maps, ADS is usually within 10% of the other
libraries. For instance, `FlatHashTable` is 1.05 times slower than
`boost::unordered_flat_map` in the median of the hash maps (0.95), with cells
from 1.8 times slower to 1.6 times faster, and `FastHash` is close to the hash
of Abseil (1.07). It is fair to remark, however, that ADS loses where the other
libraries have kernels engineered for one task. LZ4 parses 10 to 17 times and
decodes 11 to 12 times faster than the LZSS of ADS, and 1.3 to 2.7 times faster
than the decoder of the bicriteria parse (which, in turn, decodes 1.1 to 3.2
times faster than Zstandard). libsais builds the BWT 1.2 times faster than
`bwt()`, the prefix filter of fastfilter answers 1.8 times faster than
`PrefixFilter` (which is deprecated, the `CuckooFilter` of ADS being faster
than it on the same cells), the modular arithmetic of hurchalla is 1.08 to 1.14
times faster on `powMod()` and `isPrime()`, and the queue of rigtorp is 1.14
times faster than `SPSCQueue`. The SIMD intersections of Lemire are also 1.1
times faster than `intersect()` in the median, and 2.6 to 2.9 times on lists of
equal length, where `intersect()` is 5 times slower than in the run of
November. Furthermore, `DaryHeap` with $d = 4$ is 1.2 to 1.3 times slower than
the heaps of tlx and Boost in the median (0.77 and 0.82), since its removals of
the minimum, in the cases drain and hold, are 1.5 to 1.9 times slower than in
the run of November, and `FlatHashTable` is 1.25 times slower than
`boost::unordered_flat_map` in the median of the dictionaries (0.80). Finally,
`ConcurrentCuckooTable` is 1.2 times slower than the concurrent map of Boost in
the median (0.81). The tables of all the structures, those of the book
included, follow, and the raw file of the run is in this folder.

### The parallel algorithms

The benchmark of the parallel algorithms,
[`bench/parallel.cpp`](../bench/parallel.cpp), runs each of them on 1, 2, 4 and
8 threads. Its competitors are the parallel versions of oneTBB, of
`std::execution` (libstdc++ on oneTBB), of the parallel mode of libstdc++,
of OpenMP, of ParlayLib, of IPS4o and IPS2Ra, of FastFlow (its
`ParallelFor`, `ParallelForReduce` and `ff_DC`), of tlx, of Eigen and
OpenBLAS, of the GAP benchmark suite, of libsais on OpenMP and of FAST-BCC,
the code of its authors. For the hash tables, they are the concurrent tables
of oneTBB, libcuckoo, ParlayLib, growt and Boost, for the ordered maps those
of oneTBB and BTreeOLC, and for the priority queues the concurrent one of
oneTBB, the reference MultiQueue of Williams, Sanders and Dementiev and the
k-LSM. For the branch-and-bound by best first, they are a
`std::priority_queue` under a lock per worker, of which a thief takes half,
and the shared queues of oneTBB and of ADS. Each structure runs in a separate
process, since the threads that a runtime keeps spinning between its calls
may slow down the next structure. This benchmark was run once on cores 88 to
95 of the same EPYC 9654, 11 runs per cell and the same checks on the other
processes. Note that the sorts of ADS sort sequentially below 3 threads (see
`kParallelSortThreads` in `ParallelSort.h`), so that their cells at 1 and 2
threads are the same.

All the ratios below are those of 8 threads, i.e., the time of the library
divided by that of the pool of ADS (the median, and the range over the cells in
parentheses). In the median, the sorts of ADS are faster than oneTBB,
`std::execution` and the parallel mode of libstdc++ by 4.3 to 8.4 times, than
ParlayLib by 2.4 to 6.4 times, and than IPS4o by 1.6 to 2.0 times, although
IPS4o is faster on some cells of the 64-bit integers and of the strings (down
to 0.64 and 0.91). The stable sorts are 3.3 to 8.8 times faster than those of
ParlayLib, `std::execution` and the parallel mode. Furthermore, the parallel
`multiwayMerge()` is 1.5 to 1.6 times faster than those of tlx and libstdc++,
the LCP array 1.4 times faster than that of ParlayLib, and the biconnectivity
2.0 times faster than FAST-BCC (1.32 to 3.44), with a speedup of 4 to 7 on 8
threads. In addition, the prefix sums are 1.3 to 1.8 times faster than those of
OpenMP, ParlayLib and oneTBB, since they read the input once. The parallel
builds of the wavelet matrix and of the Huffman wavelet tree are 47 and 9 times
faster than the sequential ones of sdsl, and the delta-stepping is on a par
with that of the GAP benchmark suite (1.02, 0.58 to 1.88). Also,
`ConcurrentCuckooTable` is 1.6 to 6.3 times faster than oneTBB and libcuckoo on
the inserts and the lookups, and `ConcurrentBTreeMap` 2.2 to 12 times faster
than the ordered map of oneTBB.

It is fair to remark, however, that libsais on OpenMP builds the suffix array
1.6 times faster than `suffixArray()` (0.64, 0.44 to 0.86), and that the visit
in breadth of the GAP benchmark suite, which follows the same algorithm, is
1.3 times faster than `bfsDistances()` (0.78, 0.54 to 0.99). Similarly, the
reduction of OpenMP is 1.3 times faster than that of the pool (0.79, on 2
cells). In the hash tables, the open addressing of ParlayLib (on keys only)
inserts and finds keys about 2 times faster than `ConcurrentCuckooTable`
(0.57 and 0.51) and 2.9 times faster than `ConcurrentFlatTable` on the
lookups (0.35), growt finds keys 1.6 times faster than `ConcurrentFlatTable`
(0.64) and inserts them into a growing table 2.6 times faster (0.38), and
BTreeOLC is 1.2 to 1.4 times faster than `ConcurrentBTreeMap` (0.72 to 0.85).
The lookups of `ConcurrentFlatTable` are 1.5 to 5 times slower than in the
run of November, and its lookups of absent keys 5 times slower than those
of `boost::concurrent_flat_map` (0.20). On the executor of oneTBB the same
algorithms run 1.0 to 2.1 times slower than on the pool, and on those of
OpenMP and FastFlow usually within 10% (and at most 1.4 times slower in
the median); however, the visit in breadth
is 1.1 to 1.4 times faster on these two executors than on the pool (0.89 and
0.72), and the LCP array 1.2 times faster on OpenMP (0.82).

## The run

- machine: AMD EPYC 9654 96-Core Processor
- cores: 384
- compiler: g++ (Ubuntu 13.3.0-6ubuntu2~24.04.2) 13.3.0
- load: 0.03 0.03 0.00
- date: 2026-12-26T22:33:18+00:00
- core: 82
- runs: 11
- processes: one per structure
- text: words of a Zipf law
- road: geometric (no DIMACS files in /home/meoli/.cache/ads-dimacs)
- mimalloc: 2.1.9, default options
- mimalloc: 2.1.9, default options
- mimalloc: 2.1.9, default options
- mimalloc: 2.1.9, default options
- mimalloc: 2.1.9, default options
- mimalloc: 2.1.9, default options
- mimalloc: 2.1.9, default options
- mimalloc: 2.1.9, default options
- mimalloc: 2.1.9, default options
- mimalloc: 2.1.9, default options
- mimalloc: 2.1.9, default options
- mimalloc: 2.1.9, default options
- mimalloc: 2.1.9, default options
- mimalloc: 2.1.9, default options
- mimalloc: 2.1.9, default options
- mimalloc: 2.1.9, default options
- mimalloc: 2.1.9, default options
- mimalloc: 2.1.9, default options
- mimalloc: 2.1.9, default options
- mimalloc: 2.1.9, default options
- load at the end: 1.61 2.32 2.63

**sort uint32** (noise A/A at most 4%)

| | random, n = 100000 | sorted, n = 100000 | reversed, n = 100000 | few, n = 100000 | organ, n = 100000 | runs16, n = 100000 | random, n = 1000000 | sorted, n = 1000000 | reversed, n = 1000000 | few, n = 1000000 | organ, n = 1000000 | runs16, n = 1000000 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| std::sort | 45.7 | 7.03 | 4.91 | 17.7 | 31.5 | 26.7 | 54.9 | 8.07 | 5.46 | 18.6 | 39.2 | 28.5 |
| std::stable_sort | 53.5 (1.2) | 5.57 (0.79) | 8.23 (1.7) | 25.6 (1.4) | 7.38 (0.23) | 6.6 (0.25) | 65.1 (1.2) | 6.94 (0.86) | 9.62 (1.8) | 27.4 (1.5) | 8.37 (0.21) | 8.03 (0.28) |
| ADS::sort | 2.45 (0.054) | 0.0648 (0.0092) | 0.0978 (0.02) | 0.516 (0.029) | 0.685 (0.022) | 2.84 (0.11) | 2.94 (0.054) | 0.0699 (0.0087) | 0.0941 (0.017) | 0.555 (0.03) | 0.69 (0.018) | 3.28 (0.11) |
| ADS::stableSort | 2.5 (0.055) | 0.0651 (0.0093) | 0.0978 (0.02) | 0.54 (0.03) | 0.68 (0.022) | 2.82 (0.11) | 2.92 (0.053) | 0.0699 (0.0087) | 0.0934 (0.017) | 0.562 (0.03) | 0.69 (0.018) | 3.3 (0.12) |
| pdqSort | 20.5 (0.45) | 0.686 (0.098) | 1.41 (0.29) | 3.67 (0.21) | 21.4 (0.68) | 21.2 (0.79) | 22.7 (0.41) | 0.686 (0.085) | 1.42 (0.26) | 4.97 (0.27) | 24.1 (0.61) | 23.7 (0.83) |
| sampleSort | 22.4 (0.49) | 16 (2.3) | 19.4 (4) | 4.35 (0.25) | 15.3 (0.49) | 21.1 (0.79) | 21.1 (0.38) | 15 (1.9) | 18.2 (3.3) | 4.32 (0.23) | 17.3 (0.44) | 20.9 (0.73) |
| dualPivotQuickSort | 51.3 (1.1) | 6.08 (0.86) | 6.56 (1.3) | 16.1 (0.91) | 17.2 (0.55) | 26.4 (0.99) | 61.9 (1.1) | 7.03 (0.87) | 6.92 (1.3) | 16.5 (0.89) | 18 (0.46) | 27.9 (0.98) |
| threeWayQuickSort | 58.9 (1.3) | 23.7 (3.4) | 24 (4.9) | 14.3 (0.81) | 24.9 (0.79) | 36 (1.3) | 73.2 (1.3) | 28 (3.5) | 27.7 (5.1) | 14.3 (0.77) | 30.5 (0.78) | 40.3 (1.4) |
| quickSortTuned | 50.8 (1.1) | 7.13 (1) | 10.3 (2.1) | 22.4 (1.3) | 33.2 (1.1) | 29 (1.1) | 61.3 (1.1) | 8.68 (1.1) | 12.4 (2.3) | 23.2 (1.2) | 42.6 (1.1) | 31.3 (1.1) |
| powerSort | 47.9 (1) | 0.303 (0.043) | 0.45 (0.092) | 46.3 (2.6) | 1.04 (0.033) | 2.86 (0.11) | 55.5 (1) | 0.283 (0.035) | 0.434 (0.079) | 53.3 (2.9) | 1.04 (0.026) | 2.88 (0.1) |
| mergeSort | 67.5 (1.5) | 3.39 (0.48) | 17.9 (3.6) | 33.8 (1.9) | 11.5 (0.37) | 9.53 (0.36) | 81.2 (1.5) | 3.26 (0.4) | 22.9 (4.2) | 36.2 (1.9) | 13.5 (0.35) | 9.44 (0.33) |
| heapsort | 83.5 (1.8) | 45.9 (6.5) | 50.5 (10) | 53.6 (3) | 49.3 (1.6) | 65.6 (2.5) | 110 (2) | 48.8 (6) | 53.5 (9.8) | 57 (3.1) | 54.9 (1.4) | 76.8 (2.7) |
| shellSort | 95 (2.1) | 13.5 (1.9) | 16.3 (3.3) | 35.1 (2) | 17.6 (0.56) | 39.5 (1.5) |  |  |  |  |  |  |
| boost::pdqsort | 19.7 (0.43) | 0.695 (0.099) | 1.2 (0.24) | 3.59 (0.2) | 20.5 (0.65) | 20.3 (0.76) | 21.9 (0.4) | 0.547 (0.068) | 1.2 (0.22) | 5.06 (0.27) | 23.1 (0.59) | 22.8 (0.8) |
| boost::spinsort | 50.1 (1.1) | 0.271 (0.038) | 0.333 (0.068) | 22.4 (1.3) | 1.22 (0.039) | 3.97 (0.15) | 62.3 (1.1) | 0.271 (0.034) | 0.334 (0.061) | 24.4 (1.3) | 1.3 (0.033) | 4.04 (0.14) |
| boost::flat_stable_sort | 54.8 (1.2) | 0.284 (0.04) | 0.324 (0.066) | 27.5 (1.6) | 1.87 (0.059) | 9.14 (0.34) | 68.7 (1.3) | 0.276 (0.034) | 0.338 (0.062) | 29.6 (1.6) | 1.85 (0.047) | 7.56 (0.27) |
| ips4o | 19.4 (0.42) | 0.281 (0.04) | 0.621 (0.13) | 3.23 (0.18) | 16.7 (0.53) | 18.2 (0.68) | 21.9 (0.4) | 0.271 (0.034) | 0.347 (0.064) | 3.2 (0.17) | 18.6 (0.48) | 21.4 (0.75) |
| ips2ra | 14.3 (0.31) | 5.69 (0.81) | 5.83 (1.2) | 1.7 (0.096) | 5.78 (0.18) | 8.47 (0.32) | 12.4 (0.23) | 5.44 (0.67) | 5.66 (1) | 1.63 (0.087) | 6.33 (0.16) | 7.84 (0.28) |
| ska_sort | 14.4 (0.31) | 6.25 (0.89) | 6.78 (1.4) | 2.95 (0.17) | 6.62 (0.21) | 9.11 (0.34) | 15 (0.27) | 6.26 (0.78) | 7.83 (1.4) | 2.93 (0.16) | 7.19 (0.18) | 9.77 (0.34) |
| crumsort | 14.2 (0.31) | 0.0859 (0.012) | 0.147 (0.03) | 2.58 (0.15) | 1.69 (0.054) | 7.13 (0.27) | 16.4 (0.3) | 0.0767 (0.0095) | 0.139 (0.026) | 2.67 (0.14) | 1.81 (0.046) | 7.47 (0.26) |
| fluxsort | 15.7 (0.34) | 0.106 (0.015) | 0.17 (0.035) | 3.58 (0.2) | 3 (0.095) | 7.64 (0.29) | 17.9 (0.33) | 0.0811 (0.01) | 0.144 (0.026) | 3.71 (0.2) | 2.81 (0.072) | 7.52 (0.26) |
| quadsort | 23.3 (0.51) | 0.304 (0.043) | 0.334 (0.068) | 14.4 (0.82) | 3.28 (0.1) | 7.03 (0.26) | 27.6 (0.5) | 0.286 (0.035) | 0.311 (0.057) | 14.9 (0.8) | 3.25 (0.083) | 6.71 (0.24) |
| x86-simd-sort | 21.2 (0.46) | 20.6 (2.9) | 20.4 (4.2) | 10.4 (0.59) | 22.6 (0.72) | 26.6 (1) | 29.7 (0.54) | 28.5 (3.5) | 28.5 (5.2) | 10.2 (0.55) | 33.5 (0.86) | 39.5 (1.4) |
| vqsort | 2.44 (0.053) | 2.51 (0.36) | 2.5 (0.51) | 0.559 (0.032) | 2.65 (0.084) | 2.76 (0.1) | 2.94 (0.054) | 2.93 (0.36) | 2.98 (0.55) | 0.558 (0.03) | 3.04 (0.078) | 3.2 (0.11) |
| vectorQuickSort | 2.48 (0.054) | 2.48 (0.35) | 2.51 (0.51) | 0.545 (0.031) | 2.65 (0.084) | 2.74 (0.1) | 2.94 (0.054) | 2.93 (0.36) | 2.96 (0.54) | 0.554 (0.03) | 3.07 (0.078) | 3.23 (0.11) |
| learnedSort | 7.5 (0.16) | 7.21 (1) | 7.21 (1.5) | 4.35 (0.25) | 7.23 (0.23) | 7.46 (0.28) | 7.56 (0.14) | 7.44 (0.92) | 7.49 (1.4) | 4.34 (0.23) | 7.54 (0.19) | 7.7 (0.27) |
| radixSort | 4.03 (0.088) | 4.62 (0.66) | 4.65 (0.95) | 0.68 (0.038) | 3.67 (0.12) | 5.44 (0.2) | 4.68 (0.085) | 5.46 (0.68) | 5.46 (1) | 0.692 (0.037) | 6.01 (0.15) | 6.4 (0.22) |
| americanFlagSort | 2.73 (0.06) | 0.279 (0.04) | 0.334 (0.068) | 0.676 (0.038) | 2.91 (0.093) | 4.82 (0.18) | 3.38 (0.062) | 0.271 (0.034) | 0.334 (0.061) | 0.691 (0.037) | 4.09 (0.1) | 4.85 (0.17) |
| boost::spreadsort | 20.2 (0.44) | 0.271 (0.039) | 5.65 (1.2) | 5.02 (0.28) | 12.3 (0.39) | 19.9 (0.75) | 25.4 (0.46) | 0.271 (0.034) | 7.92 (1.5) | 5.44 (0.29) | 17.8 (0.45) | 24 (0.84) |

**sort int64** (noise A/A at most 1%)

| | random, n = 100000 | sorted, n = 100000 | reversed, n = 100000 | few, n = 100000 | organ, n = 100000 | runs16, n = 100000 | random, n = 1000000 | sorted, n = 1000000 | reversed, n = 1000000 | few, n = 1000000 | organ, n = 1000000 | runs16, n = 1000000 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| std::sort | 45.5 | 7.07 | 4.73 | 17.9 | 34.2 | 26.3 | 54.4 | 8.05 | 5.46 | 18.8 | 43.7 | 28.4 |
| std::stable_sort | 53.9 (1.2) | 6.72 (0.95) | 10 (2.1) | 25.8 (1.4) | 8.58 (0.25) | 7.24 (0.28) | 65 (1.2) | 8.39 (1) | 11.1 (2) | 27.6 (1.5) | 9.63 (0.22) | 8.68 (0.31) |
| ADS::sort | 4.85 (0.11) | 0.114 (0.016) | 0.16 (0.034) | 0.797 (0.044) | 0.802 (0.023) | 2.62 (0.1) | 5.73 (0.11) | 0.122 (0.015) | 0.158 (0.029) | 0.799 (0.043) | 0.808 (0.019) | 2.66 (0.094) |
| ADS::stableSort | 4.82 (0.11) | 0.114 (0.016) | 0.156 (0.033) | 0.793 (0.044) | 0.799 (0.023) | 2.61 (0.099) | 5.73 (0.11) | 0.122 (0.015) | 0.157 (0.029) | 0.8 (0.043) | 0.811 (0.019) | 2.65 (0.093) |
| pdqSort | 20.9 (0.46) | 0.694 (0.098) | 1.45 (0.31) | 3.84 (0.21) | 21.8 (0.64) | 21.7 (0.82) | 23.2 (0.43) | 0.687 (0.085) | 1.46 (0.27) | 5.19 (0.28) | 24.8 (0.57) | 24.4 (0.86) |
| sampleSort | 19.5 (0.43) | 13.2 (1.9) | 16.4 (3.5) | 4.59 (0.26) | 15.5 (0.45) | 19.1 (0.73) | 21.8 (0.4) | 15.5 (1.9) | 18.6 (3.4) | 4.61 (0.24) | 17.7 (0.4) | 21.7 (0.76) |
| dualPivotQuickSort | 51.2 (1.1) | 6.07 (0.86) | 5.97 (1.3) | 15.9 (0.89) | 16.5 (0.48) | 26.1 (0.99) | 60.7 (1.1) | 7.02 (0.87) | 6.95 (1.3) | 16.3 (0.87) | 17.7 (0.41) | 27.7 (0.98) |
| threeWayQuickSort | 61.7 (1.4) | 26 (3.7) | 26 (5.5) | 14.6 (0.82) | 27.2 (0.79) | 38.1 (1.4) | 75.2 (1.4) | 30.8 (3.8) | 30.3 (5.5) | 14.5 (0.77) | 33.3 (0.76) | 42.8 (1.5) |
| quickSortTuned | 51.1 (1.1) | 7.07 (1) | 10.5 (2.2) | 23.8 (1.3) | 34.4 (1) | 30 (1.1) | 61.2 (1.1) | 8.59 (1.1) | 12.6 (2.3) | 25.2 (1.3) | 43.9 (1) | 32.6 (1.1) |
| powerSort | 56.9 (1.3) | 0.542 (0.077) | 0.458 (0.097) | 54.6 (3) | 1.22 (0.036) | 3.03 (0.12) | 67.1 (1.2) | 0.548 (0.068) | 0.458 (0.084) | 63.9 (3.4) | 1.23 (0.028) | 3.07 (0.11) |
| mergeSort | 69.8 (1.5) | 1.64 (0.23) | 19.4 (4.1) | 36 (2) | 11 (0.32) | 8.94 (0.34) | 86.9 (1.6) | 4.56 (0.57) | 27.4 (5) | 42.2 (2.2) | 16.2 (0.37) | 11.7 (0.41) |
| heapsort | 86.3 (1.9) | 45.7 (6.5) | 49.6 (10) | 53.7 (3) | 49.5 (1.4) | 64.9 (2.5) | 116 (2.1) | 47.1 (5.9) | 51.9 (9.5) | 55.7 (3) | 53.4 (1.2) | 78.1 (2.8) |
| shellSort | 94.3 (2.1) | 10.2 (1.4) | 13.4 (2.8) | 33.2 (1.9) | 16.5 (0.48) | 38.3 (1.5) |  |  |  |  |  |  |
| boost::pdqsort | 20.3 (0.45) | 0.556 (0.079) | 1.28 (0.27) | 3.9 (0.22) | 21.3 (0.62) | 21.1 (0.8) | 22.6 (0.41) | 0.552 (0.069) | 1.29 (0.24) | 5.21 (0.28) | 24.2 (0.55) | 23.8 (0.84) |
| boost::spinsort | 49.9 (1.1) | 0.272 (0.038) | 0.355 (0.075) | 22.3 (1.2) | 1.26 (0.037) | 3.94 (0.15) | 62.4 (1.1) | 0.272 (0.034) | 0.357 (0.065) | 24.6 (1.3) | 1.36 (0.031) | 4.22 (0.15) |
| boost::flat_stable_sort | 54.9 (1.2) | 0.281 (0.04) | 0.405 (0.086) | 26.8 (1.5) | 1.99 (0.058) | 9.22 (0.35) | 69.9 (1.3) | 0.274 (0.034) | 0.398 (0.073) | 30.2 (1.6) | 2.02 (0.046) | 7.87 (0.28) |
| ips4o | 22.1 (0.49) | 0.542 (0.077) | 0.382 (0.081) | 4.81 (0.27) | 19.6 (0.57) | 21.8 (0.83) | 23.3 (0.43) | 0.547 (0.068) | 0.38 (0.07) | 4.73 (0.25) | 20.5 (0.47) | 23.4 (0.83) |
| ips2ra | 14.2 (0.31) | 5.89 (0.83) | 6.15 (1.3) | 2.03 (0.11) | 6.05 (0.18) | 8.77 (0.33) | 12.9 (0.24) | 5.68 (0.71) | 6.03 (1.1) | 2.04 (0.11) | 6.79 (0.16) | 8.38 (0.3) |
| ska_sort | 13.8 (0.3) | 7.66 (1.1) | 8.56 (1.8) | 4.65 (0.26) | 8.12 (0.24) | 10.7 (0.41) | 15.3 (0.28) | 7.71 (0.96) | 9.89 (1.8) | 4.59 (0.24) | 8.71 (0.2) | 11.4 (0.4) |
| crumsort | 14.6 (0.32) | 0.118 (0.017) | 0.195 (0.041) | 2.66 (0.15) | 2 (0.059) | 8.21 (0.31) | 16.7 (0.31) | 0.117 (0.015) | 0.205 (0.037) | 2.75 (0.15) | 2.23 (0.051) | 8.86 (0.31) |
| fluxsort | 15.1 (0.33) | 0.118 (0.017) | 0.196 (0.041) | 3.15 (0.18) | 1.63 (0.048) | 6.78 (0.26) | 19.2 (0.35) | 0.124 (0.015) | 0.214 (0.039) | 4.36 (0.23) | 4.61 (0.11) | 9.63 (0.34) |
| quadsort | 22.5 (0.49) | 0.299 (0.042) | 0.354 (0.075) | 13.9 (0.77) | 2.25 (0.066) | 6.11 (0.23) | 30 (0.55) | 0.328 (0.041) | 0.364 (0.067) | 17.7 (0.94) | 5.11 (0.12) | 8.72 (0.31) |
| x86-simd-sort | 37 (0.81) | 36.3 (5.1) | 36.2 (7.7) | 15.7 (0.88) | 38.9 (1.1) | 45.9 (1.7) | 50 (0.92) | 48 (6) | 48.3 (8.8) | 15.5 (0.82) | 56.7 (1.3) | 63 (2.2) |
| vqsort | 4.85 (0.11) | 4.62 (0.65) | 4.6 (0.97) | 1.03 (0.057) | 4.68 (0.14) | 5.2 (0.2) | 5.72 (0.11) | 5.45 (0.68) | 5.43 (0.99) | 1.04 (0.055) | 5.44 (0.12) | 6.09 (0.21) |
| vectorQuickSort | 4.84 (0.11) | 4.64 (0.66) | 4.59 (0.97) | 0.989 (0.055) | 4.7 (0.14) | 5.19 (0.2) | 5.72 (0.11) | 5.46 (0.68) | 5.43 (0.99) | 1.07 (0.057) | 5.46 (0.13) | 6.12 (0.22) |
| learnedSort | 7.55 (0.17) | 7.49 (1.1) | 7.58 (1.6) | 5.65 (0.32) | 7.56 (0.22) | 7.9 (0.3) | 11.9 (0.22) | 11.3 (1.4) | 11.4 (2.1) | 5.66 (0.3) | 11.4 (0.26) | 11.7 (0.41) |
| radixSort | 9.48 (0.21) | 5.93 (0.84) | 6.18 (1.3) | 0.796 (0.044) | 4.92 (0.14) | 6.36 (0.24) | 10.8 (0.2) | 6.34 (0.79) | 6.6 (1.2) | 0.798 (0.042) | 8.32 (0.19) | 7.1 (0.25) |
| americanFlagSort | 4.46 (0.098) | 0.271 (0.038) | 0.354 (0.075) | 0.798 (0.045) | 4.46 (0.13) | 6.84 (0.26) | 5.44 (0.1) | 0.271 (0.034) | 0.36 (0.066) | 0.799 (0.042) | 5.75 (0.13) | 6.9 (0.24) |
| boost::spreadsort | 21.8 (0.48) | 0.271 (0.038) | 5.71 (1.2) | 5.06 (0.28) | 13.4 (0.39) | 21.4 (0.81) | 26.5 (0.49) | 0.271 (0.034) | 8.02 (1.5) | 5.52 (0.29) | 18.3 (0.42) | 24.6 (0.87) |

**sort double** (noise A/A at most 1%)

| | random, n = 100000 | sorted, n = 100000 | reversed, n = 100000 | few, n = 100000 | organ, n = 100000 | runs16, n = 100000 | random, n = 1000000 | sorted, n = 1000000 | reversed, n = 1000000 | few, n = 1000000 | organ, n = 1000000 | runs16, n = 1000000 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| std::sort | 68.4 | 6.78 | 5.44 | 25.4 | 43.9 | 38.3 | 81.4 | 7.96 | 6.18 | 26.8 | 54.8 | 40.3 |
| std::stable_sort | 72.9 (1.1) | 7.78 (1.1) | 10 (1.8) | 34.3 (1.3) | 9.34 (0.21) | 8.88 (0.23) | 88.4 (1.1) | 10.1 (1.3) | 11.9 (1.9) | 37 (1.4) | 11.4 (0.21) | 11.4 (0.28) |
| ADS::sort | 4.95 (0.072) | 0.114 (0.017) | 0.159 (0.029) | 1.13 (0.044) | 0.803 (0.018) | 2.61 (0.068) | 5.85 (0.072) | 0.124 (0.016) | 0.159 (0.026) | 1.13 (0.042) | 0.811 (0.015) | 2.65 (0.066) |
| ADS::stableSort | 5.07 (0.074) | 0.115 (0.017) | 0.161 (0.03) | 1.2 (0.047) | 0.802 (0.018) | 2.62 (0.068) | 5.91 (0.073) | 0.124 (0.016) | 0.159 (0.026) | 1.21 (0.045) | 0.812 (0.015) | 2.66 (0.066) |
| pdqSort | 27.7 (0.4) | 0.813 (0.12) | 1.61 (0.3) | 4.48 (0.18) | 27.3 (0.62) | 28.7 (0.75) | 30.2 (0.37) | 0.818 (0.1) | 1.62 (0.26) | 6.6 (0.25) | 30.7 (0.56) | 31.7 (0.79) |
| sampleSort | 27.2 (0.4) | 15.9 (2.3) | 19.8 (3.6) | 5.57 (0.22) | 19.2 (0.44) | 26.1 (0.68) | 30.5 (0.37) | 19.4 (2.4) | 23.1 (3.7) | 5.6 (0.21) | 22.4 (0.41) | 30 (0.75) |
| dualPivotQuickSort | 79.1 (1.2) | 6.1 (0.9) | 6.2 (1.1) | 24.4 (0.96) | 21.2 (0.48) | 36.6 (0.96) | 93.5 (1.1) | 7.21 (0.91) | 7.3 (1.2) | 25.3 (0.94) | 22.6 (0.41) | 38.5 (0.96) |
| threeWayQuickSort | 98.2 (1.4) | 54 (8) | 56.6 (10) | 22 (0.86) | 44.8 (1) | 68.5 (1.8) | 122 (1.5) | 68.3 (8.6) | 66.8 (11) | 22.1 (0.82) | 61.1 (1.1) | 83.3 (2.1) |
| quickSortTuned | 74.6 (1.1) | 7.16 (1.1) | 12 (2.2) | 31.7 (1.2) | 40.2 (0.92) | 38.7 (1) | 89.7 (1.1) | 8.58 (1.1) | 14.6 (2.4) | 32.2 (1.2) | 50.6 (0.92) | 41.2 (1) |
| powerSort | 74.6 (1.1) | 0.541 (0.08) | 0.442 (0.081) | 70.7 (2.8) | 1.13 (0.026) | 2.8 (0.073) | 88.8 (1.1) | 0.547 (0.069) | 0.453 (0.073) | 83.6 (3.1) | 1.14 (0.021) | 2.83 (0.07) |
| mergeSort | 95.7 (1.4) | 1.35 (0.2) | 18.8 (3.4) | 44.3 (1.7) | 10.5 (0.24) | 8.43 (0.22) | 119 (1.5) | 4.4 (0.55) | 25.9 (4.2) | 50 (1.9) | 15.8 (0.29) | 11.4 (0.28) |
| heapsort | 115 (1.7) | 57.3 (8.5) | 64.4 (12) | 71 (2.8) | 64.4 (1.5) | 86.5 (2.3) | 151 (1.9) | 57.8 (7.3) | 66.5 (11) | 72.7 (2.7) | 69 (1.3) | 101 (2.5) |
| shellSort | 139 (2) | 10.8 (1.6) | 14.9 (2.7) | 45.7 (1.8) | 18.7 (0.43) | 53.5 (1.4) |  |  |  |  |  |  |
| boost::pdqsort | 26.3 (0.38) | 0.724 (0.11) | 1.5 (0.28) | 4.48 (0.18) | 26.3 (0.6) | 27.3 (0.71) | 28.8 (0.35) | 0.728 (0.091) | 1.5 (0.24) | 6.73 (0.25) | 29.5 (0.54) | 30.2 (0.75) |
| boost::spinsort | 69.9 (1) | 0.329 (0.048) | 0.621 (0.11) | 29.2 (1.1) | 1.34 (0.031) | 4.32 (0.11) | 85 (1) | 0.325 (0.041) | 0.633 (0.1) | 32.5 (1.2) | 1.17 (0.021) | 4.86 (0.12) |
| boost::flat_stable_sort | 75.3 (1.1) | 0.354 (0.052) | 0.477 (0.088) | 33 (1.3) | 1.98 (0.045) | 8.93 (0.23) | 95.5 (1.2) | 0.33 (0.041) | 0.453 (0.073) | 37.2 (1.4) | 1.98 (0.036) | 7.63 (0.19) |
| ips4o | 24.5 (0.36) | 0.56 (0.083) | 0.364 (0.067) | 4.37 (0.17) | 20.1 (0.46) | 23.7 (0.62) | 27.3 (0.34) | 0.547 (0.069) | 0.372 (0.06) | 4.31 (0.16) | 22.5 (0.41) | 27.2 (0.67) |
| ips2ra | 20.7 (0.3) | 9.85 (1.5) | 11.7 (2.2) | 12.9 (0.51) | 13.3 (0.3) | 15.3 (0.4) | 21.8 (0.27) | 8.73 (1.1) | 10.1 (1.6) | 10.6 (0.39) | 33.5 (0.61) | 22.5 (0.56) |
| ska_sort | 21.8 (0.32) | 6.69 (0.99) | 11.6 (2.1) | 9.25 (0.36) | 12.9 (0.29) | 17.3 (0.45) | 29.1 (0.36) | 7.11 (0.89) | 9.36 (1.5) | 9.01 (0.34) | 14.5 (0.26) | 29.3 (0.73) |
| crumsort | 24.5 (0.36) | 0.117 (0.017) | 0.195 (0.036) | 3.13 (0.12) | 3.06 (0.07) | 11.6 (0.3) | 27 (0.33) | 0.116 (0.015) | 0.206 (0.033) | 3.26 (0.12) | 3.29 (0.06) | 12.7 (0.31) |
| fluxsort | 25 (0.37) | 0.12 (0.018) | 0.199 (0.037) | 3.61 (0.14) | 2.64 (0.06) | 10.7 (0.28) | 29 (0.36) | 0.126 (0.016) | 0.214 (0.035) | 4.83 (0.18) | 4.92 (0.09) | 12.5 (0.31) |
| quadsort | 39.4 (0.58) | 0.37 (0.055) | 0.39 (0.072) | 23.5 (0.92) | 2.97 (0.068) | 9.72 (0.25) | 53.2 (0.65) | 0.419 (0.053) | 0.401 (0.065) | 27.5 (1) | 4.38 (0.08) | 11.1 (0.28) |
| x86-simd-sort | 38.2 (0.56) | 37.6 (5.5) | 37.5 (6.9) | 16.2 (0.64) | 40.3 (0.92) | 47.5 (1.2) | 51.5 (0.63) | 49.6 (6.2) | 50 (8.1) | 16 (0.6) | 58.7 (1.1) | 65.2 (1.6) |
| vqsort | 5.14 (0.075) | 4.88 (0.72) | 4.83 (0.89) | 1.23 (0.048) | 4.93 (0.11) | 5.45 (0.14) | 5.95 (0.073) | 5.64 (0.71) | 5.61 (0.91) | 1.23 (0.046) | 5.64 (0.1) | 6.32 (0.16) |
| vectorQuickSort | 5 (0.073) | 4.67 (0.69) | 4.66 (0.86) | 1.12 (0.044) | 4.66 (0.11) | 5.17 (0.14) | 5.84 (0.072) | 5.41 (0.68) | 5.38 (0.87) | 1.13 (0.042) | 5.46 (0.1) | 6.13 (0.15) |
| learnedSort | 30.5 (0.45) | 7.6 (1.1) | 7.67 (1.4) | 6.27 (0.25) | 7.72 (0.18) | 8.03 (0.21) | 33.5 (0.41) | 11.5 (1.4) | 11.6 (1.9) | 6.25 (0.23) | 11.6 (0.21) | 11.9 (0.3) |
| radixSort | 11.9 (0.17) | 10.2 (1.5) | 10.2 (1.9) | 9.97 (0.39) | 10.2 (0.23) | 10.3 (0.27) | 13.9 (0.17) | 13.4 (1.7) | 13.5 (2.2) | 8.33 (0.31) | 13.5 (0.25) | 13.6 (0.34) |
| americanFlagSort | 7.67 (0.11) | 0.543 (0.08) | 0.623 (0.11) | 5.71 (0.22) | 7.29 (0.17) | 7.55 (0.2) | 8.65 (0.11) | 0.542 (0.068) | 0.633 (0.1) | 9.98 (0.37) | 7.68 (0.14) | 7.84 (0.19) |
| boost::spreadsort | 24.8 (0.36) | 0.543 (0.08) | 7.28 (1.3) | 7.78 (0.31) | 23 (0.52) | 26.5 (0.69) | 31.7 (0.39) | 0.543 (0.068) | 7.71 (1.2) | 9.39 (0.35) | 18.2 (0.33) | 28.9 (0.72) |

**sort string** (noise A/A at most 3%)

| | random, n = 100000 | sorted, n = 100000 | reversed, n = 100000 | few, n = 100000 | organ, n = 100000 | runs16, n = 100000 | random, n = 1000000 | sorted, n = 1000000 | reversed, n = 1000000 | few, n = 1000000 | organ, n = 1000000 | runs16, n = 1000000 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| std::sort | 155 | 145 | 145 | 91.6 | 151 | 154 | 245 | 211 | 233 | 141 | 228 | 234 |
| std::stable_sort | 166 (1.1) | 64.7 (0.45) | 65.1 (0.45) | 98.1 (1.1) | 68.1 (0.45) | 80.8 (0.52) | 297 (1.2) | 158 (0.75) | 156 (0.67) | 186 (1.3) | 157 (0.69) | 188 (0.8) |
| ADS::sort | 16.6 (0.11) | 16.4 (0.11) | 16.5 (0.11) | 11.8 (0.13) | 20.6 (0.14) | 16.6 (0.11) | 33.8 (0.14) | 40.9 (0.19) | 41.7 (0.18) | 23.1 (0.16) | 45.6 (0.2) | 29.5 (0.13) |
| ADS::stableSort | 16.6 (0.11) | 16.4 (0.11) | 16.5 (0.11) | 12.1 (0.13) | 20.6 (0.14) | 16.6 (0.11) | 33.8 (0.14) | 40.9 (0.19) | 41.6 (0.18) | 23.4 (0.17) | 45.7 (0.2) | 29.6 (0.13) |
| pdqSort | 144 (0.93) | 141 (0.97) | 138 (0.95) | 42.5 (0.46) | 140 (0.92) | 140 (0.91) | 205 (0.84) | 192 (0.91) | 189 (0.81) | 53 (0.38) | 193 (0.84) | 194 (0.83) |
| sampleSort | 103 (0.66) | 105 (0.73) | 109 (0.75) | 31.4 (0.34) | 103 (0.68) | 108 (0.7) | 151 (0.62) | 139 (0.66) | 143 (0.61) | 36 (0.26) | 138 (0.6) | 148 (0.63) |
| dualPivotQuickSort | 161 (1) | 154 (1.1) | 151 (1) | 70.7 (0.77) | 152 (1) | 159 (1) | 233 (0.95) | 219 (1) | 216 (0.93) | 92.3 (0.66) | 211 (0.92) | 229 (0.98) |
| threeWayQuickSort | 206 (1.3) | 200 (1.4) | 191 (1.3) | 41.7 (0.46) | 190 (1.3) | 201 (1.3) | 314 (1.3) | 275 (1.3) | 283 (1.2) | 54.9 (0.39) | 281 (1.2) | 282 (1.2) |
| quickSortTuned | 153 (0.99) | 146 (1) | 146 (1) | 93.4 (1) | 151 (1) | 146 (0.95) | 220 (0.9) | 209 (0.99) | 205 (0.88) | 130 (0.92) | 210 (0.92) | 211 (0.9) |
| powerSort | 193 (1.2) | 69.3 (0.48) | 72 (0.5) | 99.3 (1.1) | 74 (0.49) | 105 (0.68) | 281 (1.1) | 127 (0.6) | 130 (0.56) | 107 (0.76) | 129 (0.57) | 149 (0.64) |
| mergeSort | 199 (1.3) | 95.5 (0.66) | 110 (0.76) | 134 (1.5) | 104 (0.69) | 118 (0.77) | 294 (1.2) | 167 (0.79) | 178 (0.76) | 193 (1.4) | 176 (0.77) | 197 (0.84) |
| heapsort | 342 (2.2) | 342 (2.4) | 321 (2.2) | 227 (2.5) | 323 (2.1) | 363 (2.4) | 945 (3.9) | 920 (4.4) | 800 (3.4) | 409 (2.9) | 817 (3.6) | 1.03e+03 (4.4) |
| shellSort | 365 (2.4) | 255 (1.8) | 273 (1.9) | 182 (2) | 281 (1.9) | 305 (2) |  |  |  |  |  |  |
| boost::pdqsort | 145 (0.94) | 142 (0.98) | 138 (0.95) | 42.5 (0.46) | 140 (0.93) | 141 (0.91) | 206 (0.84) | 192 (0.91) | 192 (0.82) | 53.1 (0.38) | 194 (0.85) | 195 (0.83) |
| boost::spinsort | 165 (1.1) | 73.8 (0.51) | 83.9 (0.58) | 97.4 (1.1) | 80.5 (0.53) | 95 (0.62) | 249 (1) | 127 (0.6) | 133 (0.57) | 143 (1) | 137 (0.6) | 149 (0.64) |
| boost::flat_stable_sort | 186 (1.2) | 90.5 (0.62) | 107 (0.74) | 99.4 (1.1) | 99.3 (0.66) | 112 (0.72) | 276 (1.1) | 143 (0.68) | 162 (0.69) | 124 (0.88) | 157 (0.69) | 168 (0.72) |
| ips4o | 111 (0.72) | 102 (0.71) | 106 (0.73) | 36.5 (0.4) | 110 (0.73) | 111 (0.72) | 150 (0.61) | 136 (0.65) | 144 (0.62) | 39.4 (0.28) | 139 (0.61) | 149 (0.64) |
| ska_sort | 43.1 (0.28) | 41.4 (0.29) | 39.4 (0.27) | 14.9 (0.16) | 39 (0.26) | 41.2 (0.27) | 94.2 (0.38) | 84 (0.4) | 89.4 (0.38) | 40.6 (0.29) | 82.8 (0.36) | 83.6 (0.36) |
| boost::spreadsort | 69.5 (0.45) | 64.5 (0.44) | 68.6 (0.47) | 14.2 (0.16) | 71 (0.47) | 69 (0.45) | 97.3 (0.4) | 88.2 (0.42) | 118 (0.51) | 31 (0.22) | 93.8 (0.41) | 95 (0.41) |
| multikeyQuickSort | 99.1 (0.64) | 97.1 (0.67) | 91.8 (0.64) | 34.3 (0.37) | 97.7 (0.65) | 93.1 (0.6) | 142 (0.58) | 131 (0.62) | 131 (0.56) | 52.4 (0.37) | 130 (0.57) | 134 (0.57) |
| msdRadixSort | 38.1 (0.25) | 24.9 (0.17) | 25.4 (0.18) | 11.9 (0.13) | 25.2 (0.17) | 26 (0.17) | 65.7 (0.27) | 51.3 (0.24) | 47.5 (0.2) | 23.2 (0.16) | 49.8 (0.22) | 60.5 (0.26) |
| prefixKeySort | 16.8 (0.11) | 16.7 (0.12) | 16.7 (0.12) | 20.8 (0.23) | 20.7 (0.14) | 16.6 (0.11) | 34.1 (0.14) | 41.6 (0.2) | 25.3 (0.11) | 49.3 (0.35) | 44.6 (0.2) | 29.7 (0.13) |

**sort record** (noise A/A at most 6%)

| | random, n = 100000 | sorted, n = 100000 | reversed, n = 100000 | few, n = 100000 | organ, n = 100000 | runs16, n = 100000 | random, n = 1000000 | sorted, n = 1000000 | reversed, n = 1000000 | few, n = 1000000 | organ, n = 1000000 | runs16, n = 1000000 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| std::sort | 51.5 | 7.14 | 5.51 | 20.5 | 53.8 | 30.5 | 63.3 | 9.85 | 7.92 | 23.4 | 67 | 35.5 |
| std::stable_sort | 64.8 (1.3) | 11.7 (1.6) | 18.4 (3.3) | 33.3 (1.6) | 15.1 (0.28) | 12.7 (0.42) | 79.6 (1.3) | 23.3 (2.4) | 30.2 (3.8) | 41.6 (1.8) | 27.2 (0.41) | 24.1 (0.68) |
| ADS::sort | 27.1 (0.53) | 0.455 (0.064) | 0.527 (0.096) | 7.13 (0.35) | 1.89 (0.035) | 5.34 (0.18) | 33.1 (0.52) | 1.03 (0.1) | 1.22 (0.15) | 10 (0.43) | 3.1 (0.046) | 7.12 (0.2) |
| ADS::stableSort | 31.5 (0.61) | 0.455 (0.064) | 0.526 (0.095) | 6.17 (0.3) | 1.89 (0.035) | 5.37 (0.18) | 37.9 (0.6) | 1.04 (0.11) | 1.22 (0.15) | 7.34 (0.31) | 3.14 (0.047) | 7.2 (0.2) |
| pdqSort | 51.5 (1) | 0.762 (0.11) | 1.47 (0.27) | 12.8 (0.62) | 21.8 (0.41) | 27.8 (0.91) | 60.9 (0.96) | 1.52 (0.15) | 1.8 (0.23) | 12.9 (0.55) | 23.9 (0.36) | 30.4 (0.86) |
| sampleSort | 27.8 (0.54) | 19.8 (2.8) | 25.5 (4.6) | 7.52 (0.37) | 23.3 (0.43) | 27.5 (0.9) | 33 (0.52) | 24.9 (2.5) | 30.3 (3.8) | 10.4 (0.44) | 28.5 (0.42) | 32.3 (0.91) |
| dualPivotQuickSort | 62.6 (1.2) | 7.92 (1.1) | 8.51 (1.5) | 19.1 (0.93) | 22 (0.41) | 34.2 (1.1) | 74.8 (1.2) | 9.86 (1) | 10.2 (1.3) | 20.1 (0.86) | 24.4 (0.36) | 37.2 (1) |
| threeWayQuickSort | 82.6 (1.6) | 56.8 (8) | 60.2 (11) | 17.9 (0.87) | 45.9 (0.85) | 65.1 (2.1) | 100 (1.6) | 77.8 (7.9) | 77.4 (9.8) | 18.4 (0.79) | 70.3 (1) | 88.1 (2.5) |
| quickSortTuned | 58.3 (1.1) | 6.63 (0.93) | 11.9 (2.2) | 27.7 (1.3) | 37.6 (0.7) | 34.2 (1.1) | 69.5 (1.1) | 8.52 (0.86) | 14 (1.8) | 29 (1.2) | 52.1 (0.78) | 37.4 (1.1) |
| powerSort | 80.2 (1.6) | 0.352 (0.049) | 0.699 (0.13) | 43.6 (2.1) | 1.82 (0.034) | 5.26 (0.17) | 98.4 (1.6) | 0.813 (0.083) | 1.57 (0.2) | 49.5 (2.1) | 2.99 (0.045) | 6.83 (0.19) |
| mergeSort | 83.6 (1.6) | 1.4 (0.2) | 24 (4.4) | 44.7 (2.2) | 13.9 (0.26) | 11.8 (0.39) | 103 (1.6) | 1.86 (0.19) | 32 (4) | 52 (2.2) | 18.5 (0.28) | 14.7 (0.42) |
| heapsort | 96.8 (1.9) | 52.7 (7.4) | 57.4 (10) | 68 (3.3) | 58.4 (1.1) | 75 (2.5) | 193 (3) | 67.5 (6.9) | 77.6 (9.8) | 91.6 (3.9) | 75.3 (1.1) | 122 (3.4) |
| shellSort | 127 (2.5) | 13.7 (1.9) | 18.1 (3.3) | 45.5 (2.2) | 21.2 (0.39) | 51.5 (1.7) |  |  |  |  |  |  |
| boost::pdqsort | 51 (0.99) | 0.874 (0.12) | 1.55 (0.28) | 12.9 (0.63) | 22.7 (0.42) | 28.4 (0.93) | 60.7 (0.96) | 1.55 (0.16) | 1.86 (0.23) | 13 (0.56) | 25.2 (0.38) | 31 (0.87) |
| boost::spinsort | 60.6 (1.2) | 0.543 (0.076) | 0.947 (0.17) | 28.5 (1.4) | 2.84 (0.053) | 6.49 (0.21) | 73.6 (1.2) | 0.799 (0.081) | 1.53 (0.19) | 31.7 (1.4) | 3.24 (0.048) | 7.69 (0.22) |
| boost::flat_stable_sort | 67.7 (1.3) | 0.341 (0.048) | 0.683 (0.12) | 34.8 (1.7) | 3.14 (0.058) | 10.3 (0.34) | 89.8 (1.4) | 0.802 (0.081) | 1.59 (0.2) | 47.9 (2.1) | 5.07 (0.076) | 14.4 (0.41) |
| ips4o | 26.1 (0.51) | 0.322 (0.045) | 0.986 (0.18) | 5.67 (0.28) | 23 (0.43) | 26 (0.85) | 32.1 (0.51) | 0.792 (0.08) | 1.61 (0.2) | 8.35 (0.36) | 28 (0.42) | 31.2 (0.88) |
| fluxsort | 38.3 (0.74) | 4.5 (0.63) | 4.67 (0.85) | 11.4 (0.55) | 7.57 (0.14) | 17.2 (0.57) | 87 (1.4) | 22.1 (2.2) | 22.5 (2.8) | 48 (2.1) | 24.2 (0.36) | 38.1 (1.1) |
| quadsort | 70.1 (1.4) | 4.64 (0.65) | 4.73 (0.86) | 30.1 (1.5) | 7.44 (0.14) | 15.3 (0.5) | 200 (3.2) | 22.8 (2.3) | 22.6 (2.9) | 75.1 (3.2) | 26.5 (0.4) | 36 (1) |
| ips2ra (key) | 20.6 (0.4) | 7.89 (1.1) | 10.7 (1.9) | 3.49 (0.17) | 10.4 (0.19) | 13.4 (0.44) | 20.1 (0.32) | 9.35 (0.95) | 11.2 (1.4) | 5.49 (0.23) | 14.1 (0.21) | 15.1 (0.43) |
| ADS::radixSortBy (key) | 14.8 (0.29) | 8.61 (1.2) | 9.04 (1.6) | 3.02 (0.15) | 5.79 (0.11) | 8.83 (0.29) | 18.2 (0.29) | 11.7 (1.2) | 11.9 (1.5) | 5.63 (0.24) | 11.6 (0.17) | 12 (0.34) |
| ska_sort (key) | 17.9 (0.35) | 8.02 (1.1) | 10.6 (1.9) | 5.1 (0.25) | 11.8 (0.22) | 14.3 (0.47) | 21.7 (0.34) | 10.5 (1.1) | 13.1 (1.7) | 7.08 (0.3) | 14.8 (0.22) | 17.5 (0.49) |

**dictionaries** (noise A/A at most 1%)

| | insert, n = 100000 | lookup hit, n = 100000 | lookup miss, n = 100000 | visit, n = 100000 | insert, n = 1000000 | lookup hit, n = 1000000 | lookup miss, n = 1000000 | visit, n = 1000000 |
|---|---|---|---|---|---|---|---|---|
| std::unordered_map | 55.7 | 9.71 | 13.3 | 8.69 | 94 | 28.1 | 24.3 | 19.9 |
| boost::unordered_flat_map | 14.8 (0.27) | 3.52 (0.36) | 2.76 (0.21) | 1.27 (0.15) | 37.3 (0.4) | 7.36 (0.26) | 2.9 (0.12) | 2.36 (0.12) |
| ADS::ChainedHashTable | 31.5 (0.57) | 12.4 (1.3) | 15.2 (1.1) | 12.3 (1.4) | 86.2 (0.92) | 26.5 (0.95) | 28 (1.2) | 25.9 (1.3) |
| ADS::OpenHashTable linear | 14.8 (0.27) | 13.3 (1.4) | 22.7 (1.7) | 6.1 (0.7) | 34.9 (0.37) | 28.3 (1) | 43.1 (1.8) | 6.21 (0.31) |
| ADS::FlatHashTable | 15.1 (0.27) | 5.09 (0.52) | 3.61 (0.27) | 1.53 (0.18) | 23 (0.24) | 10.3 (0.37) | 3.96 (0.16) | 2.66 (0.13) |
| ADS::PointerTable | 41.1 (0.74) | 7.23 (0.74) | 11.8 (0.88) | 9.14 (1.1) | 58.3 (0.62) | 23.1 (0.82) | 22 (0.91) | 9.07 (0.46) |
| std::map | 193 (3.5) | 168 (17) | 162 (12) | 20.4 (2.3) | 533 (5.7) | 555 (20) | 540 (22) | 87.9 (4.4) |
| boost::container::flat_map |  | 95.5 (9.8) | 93.6 (7) | 0.174 (0.02) |  | 150 (5.4) | 149 (6.1) | 0.191 (0.0096) |
| ADS::RedBlackTree | 184 (3.3) | 65.9 (6.8) | 75.2 (5.6) | 19.4 (2.2) | 535 (5.7) | 255 (9.1) | 300 (12) | 86.2 (4.3) |
| ADS::AVLTree | 276 (5) | 144 (15) | 170 (13) | 8.49 (0.98) | 718 (7.6) | 397 (14) | 556 (23) | 25.7 (1.3) |
| ADS::Treap | 264 (4.7) | 186 (19) | 212 (16) | 14.2 (1.6) | 700 (7.4) | 489 (17) | 669 (28) | 31.3 (1.6) |
| ADS::SkipList | 236 (4.2) | 238 (25) | 232 (17) | 15.3 (1.8) | 639 (6.8) | 695 (25) | 687 (28) | 72.7 (3.7) |
| ADS::SplayTree | 269 (4.8) | 262 (27) | 231 (17) | 15.1 (1.7) | 753 (8) | 748 (27) | 653 (27) | 29.9 (1.5) |
| ADS::BTree t=16 | 134 (2.4) | 119 (12) | 116 (8.7) | 2.62 (0.3) | 205 (2.2) | 211 (7.5) | 205 (8.4) | 5.07 (0.25) |
| ADS::BPlusTree m=64 | 113 (2) | 107 (11) | 103 (7.7) | 0.994 (0.11) | 175 (1.9) | 172 (6.1) | 168 (6.9) | 1.81 (0.091) |
| ADS::SortedArrayDictionary |  | 96.6 (10) | 96.5 (7.3) | 0.174 (0.02) |  | 152 (5.4) | 153 (6.3) | 0.189 (0.0095) |

**priority** (noise A/A at most 4%)

| | fill, n = 100000 | hold, n = 100000 | drain, n = 100000 | dijkstra, n = 100000 | grid 1 queue, n = 100000 | 15-puzzle 1 queue, n = 100000 | grid 64 queues, n = 100000 | 15-puzzle 64 queues, n = 100000 | fill both ends, n = 100000 | hold both ends, n = 100000 | drain both ends, n = 100000 | fill, n = 1000000 | hold, n = 1000000 | drain, n = 1000000 | dijkstra, n = 1000000 | grid 1 queue, n = 1000000 | 15-puzzle 1 queue, n = 1000000 | grid 64 queues, n = 1000000 | 15-puzzle 64 queues, n = 1000000 | fill both ends, n = 1000000 | hold both ends, n = 1000000 | drain both ends, n = 1000000 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| std::priority_queue | 18.6 | 101 | 86.2 | 165 | 41.8 | 42 | 31.9 | 38.6 |  |  |  | 11.3 | 135 | 116 | 293 | 47.8 | 49.7 | 39 | 51.8 |  |  |  |
| boost::heap::d_ary_heap d=4 | 15.5 (0.83) | 60.1 (0.59) | 43.7 (0.51) | 213 (1.3) |  |  |  |  |  |  |  | 8.1 (0.72) | 75.8 (0.56) | 78.6 (0.68) | 538 (1.8) |  |  |  |  |  |  |  |
| boost::heap::binomial_heap | 26.4 (1.4) | 838 (8.3) | 762 (8.8) | 870 (5.3) |  |  |  |  |  |  |  | 62 (5.5) | 1.23e+03 (9.1) | 1.23e+03 (11) | 1.37e+03 (4.7) |  |  |  |  |  |  |  |
| boost::heap::fibonacci_heap | 37.5 (2) | 312 (3.1) | 310 (3.6) | 373 (2.3) |  |  |  |  |  |  |  | 115 (10) | 624 (4.6) | 656 (5.7) | 757 (2.6) |  |  |  |  |  |  |  |
| boost::heap::pairing_heap | 427 (23) | 428 (4.2) | 368 (4.3) | 534 (3.2) |  |  |  |  |  |  |  | 1.05e+03 (93) | 689 (5.1) | 833 (7.2) | 1.15e+03 (3.9) |  |  |  |  |  |  |  |
| boost::heap::skew_heap | 94.2 (5.1) | 169 (1.7) | 132 (1.5) | 412 (2.5) |  |  |  |  |  |  |  | 225 (20) | 260 (1.9) | 291 (2.5) | 825 (2.8) |  |  |  |  |  |  |  |
| tlx::DAryHeap d=4 | 17.7 (0.95) | 62.2 (0.61) | 45.5 (0.53) | 128 (0.78) |  |  |  |  |  |  |  | 10.4 (0.92) | 78.2 (0.58) | 79.9 (0.69) | 279 (0.95) |  |  |  |  |  |  |  |
| tlx::RadixHeap | 8.01 (0.43) | 18 (0.18) | 25.2 (0.29) | 69.8 (0.42) |  |  |  |  |  |  |  | 8.3 (0.73) | 14.9 (0.11) | 28.8 (0.25) | 147 (0.5) |  |  |  |  |  |  |  |
| radix_heap::pair_radix_heap | 9.88 (0.53) | 20.8 (0.21) | 27.3 (0.32) | 71.4 (0.43) |  |  |  |  |  |  |  | 11.3 (1) | 18.5 (0.14) | 31.5 (0.27) | 115 (0.39) |  |  |  |  |  |  |  |
| ADS::DaryHeap d=4 | 15.4 (0.83) | 99.6 (0.98) | 79.2 (0.92) | 147 (0.89) | 40.9 (0.98) | 37.8 (0.9) | 32.7 (1) | 39.6 (1) |  |  |  | 8.34 (0.74) | 117 (0.87) | 119 (1) | 287 (0.98) | 48 (1) | 43.8 (0.88) | 39.1 (1) | 49.4 (0.95) |  |  |  |
| ADS::SequenceHeap | 9.97 (0.54) | 54.5 (0.54) | 33.6 (0.39) | 141 (0.86) |  |  |  |  |  |  |  | 4.48 (0.4) | 58.2 (0.43) | 48.8 (0.42) | 237 (0.81) |  |  |  |  |  |  |  |
| ADS::HeapPriorityQueue | 21.3 (1.1) | 106 (1) | 125 (1.5) | 180 (1.1) |  |  |  |  |  |  |  | 16.1 (1.4) | 155 (1.1) | 216 (1.9) | 380 (1.3) |  |  |  |  |  |  |  |
| ADS::LinkedHeapPriorityQueue | 36.2 (1.9) | 105 (1) | 137 (1.6) |  |  |  |  |  |  |  |  | 38.1 (3.4) | 146 (1.1) | 258 (2.2) |  |  |  |  |  |  |  |  |
| ADS::FibonacciHeapPriorityQueue | 12.2 (0.66) | 170 (1.7) | 182 (2.1) | 237 (1.4) |  |  |  |  |  |  |  | 7.27 (0.64) | 322 (2.4) | 423 (3.7) | 620 (2.1) |  |  |  |  |  |  |  |
| ADS::PairingHeap | 8.97 (0.48) | 106 (1) | 113 (1.3) | 176 (1.1) |  |  |  |  |  |  |  | 7.11 (0.63) | 160 (1.2) | 294 (2.5) | 411 (1.4) |  |  |  |  |  |  |  |
| ADS::PairingHeap aux | 13 (0.7) | 105 (1) | 113 (1.3) | 171 (1) |  |  |  |  |  |  |  | 13.3 (1.2) | 159 (1.2) | 297 (2.6) | 407 (1.4) |  |  |  |  |  |  |  |
| ADS::TreePriorityQueue | 264 (14) | 239 (2.4) | 60 (0.7) |  |  |  |  |  |  |  |  | 655 (58) | 336 (2.5) | 99.8 (0.86) |  |  |  |  |  |  |  |  |
| ADS::BucketQueue | 17.2 (0.93) | 11.1 (0.11) | 8.72 (0.1) |  | 7.29 (0.17) | 8.66 (0.21) | 25.4 (0.8) | 16.3 (0.42) |  |  |  | 101 (8.9) | 20.4 (0.15) | 13.1 (0.11) |  | 8.2 (0.17) | 9.09 (0.18) | 30.4 (0.78) | 15.3 (0.3) |  |  |  |
| ADS::RadixHeap | 7.31 (0.39) | 17.1 (0.17) | 20.2 (0.23) | 56.6 (0.34) |  |  |  |  |  |  |  | 7.96 (0.7) | 13.5 (0.1) | 21.9 (0.19) | 123 (0.42) |  |  |  |  |  |  |  |
| ADS::DialQueue | 7.92 (0.43) | 12.2 (0.12) | 18 (0.21) | 56.7 (0.34) |  |  |  |  |  |  |  | 8.22 (0.73) | 9.56 (0.071) | 20 (0.17) | 107 (0.37) |  |  |  |  |  |  |  |
| std::multiset |  |  |  |  |  |  |  |  | 140 | 162 | 24.8 |  |  |  |  |  |  |  |  | 390 | 432 | 49.7 |
| ADS::MinMaxHeap |  |  |  |  |  |  |  |  | 15.2 | 91.8 | 15.9 |  |  |  |  |  |  |  |  | 11.5 | 126 | 20 |
| ADS::IntervalHeap |  |  |  |  |  |  |  |  | 22.2 | 85.6 | 14.9 |  |  |  |  |  |  |  |  | 18.4 | 113 | 19.1 |
| tlx::DAryAddressableIntHeap d=4 |  |  |  | 163 (0.99) |  |  |  |  |  |  |  |  |  |  | 316 (1.1) |  |  |  |  |  |  |  |

**sequences** (noise A/A at most 2%)

| | fill, n = 100000 | visit, n = 100000 | std::sort, n = 100000 | insert anywhere, n = 100000 | read anywhere, n = 100000 | erase anywhere, n = 100000 | 8-item vectors, n = 100000 | reverse, n = 100000 | visit by positions, n = 100000 | visit again, n = 100000 | stack, n = 100000 | dutch flag, n = 100000 | k-sorted k=16, n = 100000 | list sort, n = 100000 | list sort by greater, n = 100000 | fill, n = 10000000 | visit, n = 10000000 | std::sort, n = 10000000 | 8-item vectors, n = 10000000 | reverse, n = 10000000 | visit by positions, n = 10000000 | visit again, n = 10000000 | stack, n = 10000000 | dutch flag, n = 10000000 | k-sorted k=16, n = 10000000 | list sort, n = 10000000 | list sort by greater, n = 10000000 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| std::vector | 4.21 | 0.0702 | 46.4 | 1.14e+03 | 2.14 | 1.18e+03 | 10 |  |  |  |  |  |  |  |  | 4.36 | 0.0837 | 59.4 | 14.8 |  |  |  |  |  |  |  |  |
| boost::container::vector | 4.76 (1.1) | 0.0686 (0.98) | 46.5 (1) |  |  |  |  |  |  |  |  |  |  |  |  | 6.16 (1.4) | 0.0822 (0.98) | 60.1 (1) |  |  |  |  |  |  |  |  |  |
| boost::container::devector | 7.1 (1.7) | 0.072 (1) | 45.6 (0.98) |  |  |  |  |  |  |  |  |  |  |  |  | 6.71 (1.5) | 0.082 (0.98) | 58.6 (0.99) |  |  |  |  |  |  |  |  |  |
| boost::container::small_vector | 5.45 (1.3) | 0.0688 (0.98) | 46.5 (1) |  |  |  | 2.63 (0.26) |  |  |  |  |  |  |  |  | 6.81 (1.6) | 0.0821 (0.98) | 60.2 (1) | 5.8 (0.39) |  |  |  |  |  |  |  |  |
| ADS::ArraySequence | 3.97 (0.94) | 0.072 (1) | 45.7 (0.99) |  |  |  |  |  | 0.0722 |  |  |  |  |  |  | 4.18 (0.96) | 0.0817 (0.98) | 58.6 (0.99) |  |  | 0.0814 |  |  |  |  |  |  |
| std::list | 16.4 (3.9) | 1.23 (18) |  |  |  |  |  | 0.805 |  |  |  |  |  |  |  | 16.3 (3.7) | 1.31 (16) |  |  | 1.11 |  |  |  |  |  |  |  |
| ADS::List | 9.97 (2.4) | 1.2 (17) |  |  |  |  |  | 0.758 | 1.21 |  |  |  |  |  |  | 8.81 (2) | 1.24 (15) |  |  | 0.866 | 1.22 |  |  |  |  |  |  |
| std::forward_list | 13.8 (3.3) | 1.19 (17) |  |  |  |  |  |  |  | 1.23 |  |  |  |  |  | 13.9 (3.2) | 1.35 (16) |  |  |  |  | 1.25 |  |  |  |  |  |
| ADS::SinglyList | 6.64 (1.6) | 1.24 (18) |  |  |  |  |  |  |  | 1.21 |  |  |  |  |  | 5.46 (1.3) | 1.25 (15) |  |  |  |  | 1.22 |  |  |  |  |  |
| ADS::CursorList | 24.1 (5.7) | 1.8 (26) |  |  |  |  |  |  |  | 1.78 |  |  |  |  |  | 32.3 (7.4) | 1.8 (22) |  |  |  |  | 1.81 |  |  |  |  |  |
| std::deque |  |  |  | 2.18e+03 (1.9) | 2.23 (1) | 1.78e+03 (1.5) |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |
| ADS::TieredVector |  |  |  | 115 (0.1) | 2.27 (1.1) | 113 (0.096) |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |
| ADS::SmallVector |  |  |  |  |  |  | 2.65 (0.26) |  |  |  |  |  |  |  |  |  |  |  | 5.85 (0.4) |  |  |  |  |  |  |  |  |
| std::stack<vector> |  |  |  |  |  |  |  |  |  |  | 1.02 |  |  |  |  |  |  |  |  |  |  |  | 4.69 |  |  |  |  |
| std::stack<deque> |  |  |  |  |  |  |  |  |  |  | 1.53 |  |  |  |  |  |  |  |  |  |  |  | 1.49 |  |  |  |  |
| ADS::ArrayStack |  |  |  |  |  |  |  |  |  |  | 0.177 |  |  |  |  |  |  |  |  |  |  |  | 2.21 |  |  |  |  |
| ADS::SequenceStack |  |  |  |  |  |  |  |  |  |  | 8.26 |  |  |  |  |  |  |  |  |  |  |  | 6.95 |  |  |  |  |
| std::partition x2 |  |  |  |  |  |  |  |  |  |  |  | 4.74 |  |  |  |  |  |  |  |  |  |  |  | 4.8 |  |  |  |
| ADS::dutchNationalFlag |  |  |  |  |  |  |  |  |  |  |  | 4.63 |  |  |  |  |  |  |  |  |  |  |  | 4.66 |  |  |  |
| std::sort |  |  |  |  |  |  |  |  |  |  |  |  | 16.9 |  |  |  |  |  |  |  |  |  |  |  | 16.7 |  |  |
| ADS::sortKSorted |  |  |  |  |  |  |  |  |  |  |  |  | 14.7 |  |  |  |  |  |  |  |  |  |  |  | 9.2 |  |  |
| std::list::sort |  |  |  |  |  |  |  |  |  |  |  |  |  | 138 | 140 |  |  |  |  |  |  |  |  |  |  | 767 | 769 |
| ADS::naturalMergeSort |  |  |  |  |  |  |  |  |  |  |  |  |  | 176 |  |  |  |  |  |  |  |  |  |  |  | 562 |  |
| ADS::listSort |  |  |  |  |  |  |  |  |  |  |  |  |  | 23.8 | 88.9 |  |  |  |  |  |  |  |  |  |  | 46.2 | 404 |

**memory** (noise A/A at most 3%)

| | arena, n = 100000 | churn, n = 100000 | mixed, n = 100000 | arena, n = 1000000 | churn, n = 1000000 | mixed, n = 1000000 |
|---|---|---|---|---|---|---|
| new/delete | 12.9 | 23.6 | 62.5 | 15.3 | 51 | 107 |
| mimalloc | 4.51 (0.35) | 16.8 (0.71) | 32.9 (0.53) | 5.03 (0.33) | 94.3 (1.8) | 78.6 (0.74) |
| jemalloc | 11.7 (0.91) | 23.2 (0.99) | 70 (1.1) | 14.1 (0.92) | 49.3 (0.97) | 120 (1.1) |
| ADS::SizeClassAllocator | 2.45 (0.19) | 8.25 (0.35) | 24.1 (0.39) | 3.13 (0.21) | 28.4 (0.56) | 71.8 (0.67) |
| std::pmr::monotonic_buffer_resource | 2.91 (0.23) |  |  | 9.58 (0.63) |  |  |
| boost::object_pool | 1.98 (0.15) |  |  | 12.1 (0.8) |  |  |
| ADS::Arena | 1.22 (0.095) |  |  | 1.28 (0.084) |  |  |
| ADS::ObjectPool | 1.15 (0.089) | 3.6 (0.15) |  | 1.12 (0.073) | 13.3 (0.26) |  |
| std::pmr::unsynchronized_pool_resource |  | 132 (5.6) | 143 (2.3) |  | 267 (5.2) | 297 (2.8) |
| boost::pool |  | 4.08 (0.17) |  |  | 24.6 (0.48) |  |

**bignum** (noise A/A at most 2%)

| | product, n = 16 | square, n = 16 | quotient 2n/n, n = 16 | to decimal, n = 16 | gcd, n = 16 | square root 2n, n = 16 | fraction sum, n = 16 | fraction product, n = 16 | product, n = 256 | square, n = 256 | quotient 2n/n, n = 256 | to decimal, n = 256 | gcd, n = 256 | square root 2n, n = 256 | harmonic H_n, n = 1024 | product, n = 1024 | square, n = 1024 | quotient 2n/n, n = 1024 | to decimal, n = 1024 | gcd, n = 1024 | square root 2n, n = 1024 | fraction sum, n = 256 | fraction product, n = 256 | product, n = 4096 | square, n = 4096 | quotient 2n/n, n = 4096 | to decimal, n = 4096 | gcd, n = 4096 | square root 2n, n = 4096 | harmonic H_n, n = 16384 | fraction sum, n = 1024 | fraction product, n = 1024 | product, n = 32768 | square, n = 32768 | quotient 2n/n, n = 32768 | to decimal, n = 32768 | gcd, n = 32768 | square root 2n, n = 32768 | harmonic H_n, n = 65536 | fraction sum, n = 4096 | fraction product, n = 4096 | harmonic H_n, n = 262144 | fraction sum, n = 32768 | fraction product, n = 32768 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| ADS::BigInteger | 49.4 | 38.7 | 126 | 339 | 1.45e+03 | 198 |  |  | 3.8e+03 | 2.48e+03 | 5.81e+03 | 1.01e+04 | 4.25e+04 | 3.59e+03 |  | 3e+04 | 2.08e+04 | 5.22e+04 | 7.29e+04 | 3.55e+05 | 3.31e+04 |  |  | 2.13e+05 | 1.44e+05 | 4.04e+05 | 5.95e+05 | 3.29e+06 | 2.93e+05 |  |  |  | 2.8e+06 | 1.89e+06 | 5.95e+06 | 1.17e+07 | 5.92e+07 | 4.96e+06 |  |  |  |  |  |  |
| ADS::BigInteger school | 107 (2.2) |  | 125 (0.99) | 339 (1) |  |  |  |  | 1.79e+04 (4.7) |  | 5.82e+03 (1) | 1.01e+04 (1) |  |  |  | 2.89e+05 (9.6) |  | 5.23e+04 (1) | 7.31e+04 (1) |  |  |  |  | 4.57e+06 (21) |  | 4.04e+05 (1) | 5.96e+05 (1) |  |  |  |  |  | 2.92e+08 (1e+02) |  | 5.94e+06 (1) | 1.23e+07 (1) |  |  |  |  |  |  |  |  |
| ADS::BigInteger Karatsuba | 297 (6) |  | 127 (1) | 339 (1) |  |  |  |  | 3.06e+04 (8.1) |  | 5.81e+03 (1) | 1.01e+04 (1) |  |  |  | 2.86e+05 (9.6) |  | 5.21e+04 (1) | 7.32e+04 (1) |  |  |  |  | 2.76e+06 (13) |  | 4.05e+05 (1) | 5.92e+05 (1) |  |  |  |  |  | 7.55e+07 (27) |  | 5.94e+06 (1) | 1.22e+07 (1) |  |  |  |  |  |  |  |  |
| ADS::BigInteger FFT | 1.07e+04 (2.2e+02) |  | 133 (1.1) | 340 (1) |  |  |  |  | 1.1e+05 (29) |  | 5.81e+03 (1) | 1.01e+04 (1) |  |  |  | 9.29e+05 (31) |  | 5.23e+04 (1) | 7.32e+04 (1) |  |  |  |  | 4.72e+06 (22) |  | 4.05e+05 (1) | 5.94e+05 (1) |  |  |  |  |  | 4.7e+07 (17) |  | 5.94e+06 (1) | 1.23e+07 (1) |  |  |  |  |  |  |  |  |
| boost::multiprecision::cpp_int | 75.2 (1.5) | 74.8 (1.9) | 478 (3.8) | 699 (2.1) | 2.17e+03 (1.5) | 1.36e+03 (6.9) |  |  | 8.59e+03 (2.3) | 8.57e+03 (3.5) | 3.94e+04 (6.8) | 5.92e+04 (5.9) | 6.92e+04 (1.6) | 2.09e+04 (5.8) |  | 8e+04 (2.7) | 7.98e+04 (3.8) | 7.42e+05 (14) | 8.82e+05 (12) | 7.29e+05 (2.1) | 2.33e+05 (7) |  |  | 7.35e+05 (3.5) | 7.33e+05 (5.1) | 1.26e+07 (31) | 1.35e+07 (23) | 9.91e+06 (3) | 3.24e+06 (11) |  |  |  | 2.01e+07 (7.2) | 2e+07 (11) | 4.43e+08 (74) | 8.47e+08 (72) | 5.81e+08 (9.8) | 1.87e+08 (38) |  |  |  |  |  |  |
| GMP mpz_class | 47.7 (0.97) | 35.9 (0.93) | 103 (0.82) | 357 (1.1) | 1.45e+03 (1) | 193 (0.97) |  |  | 3.8e+03 (1) | 2.48e+03 (1) | 5.77e+03 (0.99) | 1.02e+04 (1) | 4.25e+04 (1) | 3.6e+03 (1) |  | 2.99e+04 (1) | 2.07e+04 (1) | 5.24e+04 (1) | 7.32e+04 (1) | 3.53e+05 (0.99) | 3.31e+04 (1) |  |  | 2.13e+05 (1) | 1.44e+05 (1) | 4.57e+05 (1.1) | 6.01e+05 (1) | 3.28e+06 (1) | 2.95e+05 (1) |  |  |  | 2.79e+06 (1) | 1.87e+06 (0.99) | 5.95e+06 (1) | 1.17e+07 (1) | 5.92e+07 (1) | 4.94e+06 (1) |  |  |  |  |  |  |
| FLINT fmpz_t | 42.6 (0.86) | 44.1 (1.1) | 109 (0.87) | 220 (0.65) | 1.46e+03 (1) | 201 (1) |  |  | 3.46e+03 (0.91) | 2.5e+03 (1) | 5.8e+03 (1) | 1.02e+04 (1) | 4.25e+04 (1) | 3.64e+03 (1) |  | 3.76e+04 (1.3) | 2.08e+04 (1) | 5.22e+04 (1) | 7.32e+04 (1) | 3.55e+05 (1) | 3.33e+04 (1) |  |  | 1.63e+05 (0.77) | 1.36e+05 (0.94) | 4.34e+05 (1.1) | 6.1e+05 (1) | 3.29e+06 (1) | 2.96e+05 (1) |  |  |  | 1.43e+06 (0.51) | 1.18e+06 (0.63) | 3.76e+06 (0.63) | 7.44e+06 (0.63) | 5.91e+07 (1) | 4.94e+06 (1) |  |  |  |  |  |  |
| ADS::Rational |  |  |  |  |  |  | 1.73e+03 | 3.06e+03 |  |  |  |  |  |  | 2.87e+05 |  |  |  |  |  |  | 5.38e+04 | 9.33e+04 |  |  |  |  |  |  | 2.05e+07 | 4.42e+05 | 9.19e+05 |  |  |  |  |  |  | 2.72e+08 | 3.98e+06 | 7e+06 | 6.48e+09 | 6.78e+07 | 1.25e+08 |
| boost::rational<cpp_int> |  |  |  |  |  |  | 2.93e+03 | 4.9e+03 |  |  |  |  |  |  | 6.36e+05 |  |  |  |  |  |  | 1.01e+05 | 1.6e+05 |  |  |  |  |  |  | 8.5e+07 | 9.98e+05 | 1.75e+06 |  |  |  |  |  |  | 1.28e+09 | 1.23e+07 | 2.15e+07 | 2.04e+10 | 6.43e+08 | 1.2e+09 |
| GMP mpq_class |  |  |  |  |  |  | 1.69e+03 | 3.03e+03 |  |  |  |  |  |  | 2.04e+05 |  |  |  |  |  |  | 5.37e+04 | 9.29e+04 |  |  |  |  |  |  | 1.77e+07 | 4.45e+05 | 9.16e+05 |  |  |  |  |  |  | 2.52e+08 | 3.98e+06 | 6.99e+06 | 3.94e+09 | 6.8e+07 | 1.25e+08 |
| FLINT fmpq_t |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 2.13e+05 |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 2.06e+07 |  |  |  |  |  |  |  |  | 2.68e+08 |  |  | 4.06e+09 |  |  |
| ADS::BigInteger own | 104 (2.1) | 106 (2.7) | 254 (2) | 668 (2) | 2.18e+03 (1.5) | 2.68e+03 (14) |  |  | 1.11e+04 (2.9) | 1.11e+04 (4.5) | 2.06e+04 (3.6) | 6.53e+04 (6.5) | 1.2e+05 (2.8) | 3e+05 (84) |  | 1.06e+05 (3.5) | 1.06e+05 (5.1) | 3.06e+05 (5.9) | 1.53e+06 (21) | 1.71e+06 (4.8) | 4.86e+06 (1.5e+02) |  |  | 9.83e+05 (4.6) | 9.78e+05 (6.8) | 4.74e+06 (12) | 2.44e+07 (41) | 2.48e+07 (7.6) | 8.09e+07 (2.8e+02) |  |  |  | 4.69e+07 (17) | 4.68e+07 (25) | 3.04e+08 (51) | 1.55e+09 (1.3e+02) | 1.54e+09 (26) | 6.08e+09 (1.2e+03) |  |  |  |  |  |  |
| ADS::Rational own |  |  |  |  |  |  | 3.25e+03 | 4.5e+03 |  |  |  |  |  |  | 7.09e+05 |  |  |  |  |  |  | 1.55e+05 | 2.71e+05 |  |  |  |  |  |  | 1.07e+08 | 2.03e+06 | 3.65e+06 |  |  |  |  |  |  | 1.63e+09 | 2.79e+07 | 5.18e+07 | 2.6e+10 | 1.68e+09 | 3.18e+09 |

**hash functions** (noise A/A at most 1%)

| | word, n = 100000 | bytes 3, n = 100000 | bytes 8, n = 100000 | bytes 16, n = 100000 | bytes 24, n = 100000 | bytes 64, n = 100000 | bytes 256, n = 100000 | bytes 4096, n = 6250 | bytes 1-32, n = 100000 | word, n = 1000000 | bytes 3, n = 1000000 | bytes 8, n = 1000000 | bytes 16, n = 1000000 | bytes 24, n = 1000000 | bytes 64, n = 1000000 | bytes 256, n = 1000000 | bytes 4096, n = 62500 | bytes 1-32, n = 1000000 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| ADS::FastHash | 1.62 | 1.87 | 1.26 | 1.18 | 2.22 | 4.04 | 12.4 | 89.8 | 4.78 | 1.63 | 1.9 | 1.28 | 1.21 | 2.22 | 4.04 | 12.4 | 90.7 | 4.91 |
| std::hash identity | 0.074 (0.046) |  |  |  |  |  |  |  |  | 0.0807 (0.05) |  |  |  |  |  |  |  |  |
| ADS::splitmix64 | 3.79 (2.3) |  |  |  |  |  |  |  |  | 3.8 (2.3) |  |  |  |  |  |  |  |  |
| boost::hash identity | 0.0722 (0.045) |  |  |  |  |  |  |  |  | 0.0811 (0.05) |  |  |  |  |  |  |  |  |
| absl::Hash | 1.62 (1) | 1.83 (0.98) | 1.63 (1.3) | 1.63 (1.4) | 2.37 (1.1) | 3.64 (0.9) | 12 (0.97) | 160 (1.8) | 5.27 (1.1) | 1.63 (1) | 1.92 (1) | 1.65 (1.3) | 1.65 (1.4) | 2.39 (1.1) | 3.65 (0.9) | 12 (0.96) | 159 (1.8) | 5.34 (1.1) |
| ankerl::hash | 1.62 (1) | 2.14 (1.1) | 1.7 (1.3) | 1.69 (1.4) | 2.38 (1.1) | 3.69 (0.91) | 13.2 (1.1) | 149 (1.7) | 6.05 (1.3) | 1.63 (1) | 2.16 (1.1) | 1.72 (1.3) | 1.71 (1.4) | 2.42 (1.1) | 3.69 (0.91) | 13.1 (1.1) | 148 (1.6) | 6.18 (1.3) |
| wyhash | 3.24 (2) | 2.34 (1.3) | 2.62 (2.1) | 2.68 (2.3) | 3.47 (1.6) | 4.39 (1.1) | 11.9 (0.96) | 167 (1.9) | 5.48 (1.1) | 3.26 (2) | 2.37 (1.2) | 2.67 (2.1) | 2.68 (2.2) | 3.49 (1.6) | 4.4 (1.1) | 11.9 (0.96) | 168 (1.8) | 5.58 (1.1) |
| XXH3 | 4.9 (3) | 2.24 (1.2) | 2.45 (1.9) | 2.06 (1.7) | 2.68 (1.2) | 4.17 (1) | 11.1 (0.89) | 97 (1.1) | 6.36 (1.3) | 4.89 (3) | 2.25 (1.2) | 2.47 (1.9) | 2.06 (1.7) | 2.67 (1.2) | 4.18 (1) | 11.1 (0.89) | 96.3 (1.1) | 6.49 (1.3) |
| rapidhash | 3.24 (2) | 2.45 (1.3) | 1.94 (1.5) | 1.93 (1.6) | 2.97 (1.3) | 4.24 (1) | 13.2 (1.1) | 156 (1.7) | 6.08 (1.3) | 3.26 (2) | 2.48 (1.3) | 1.98 (1.5) | 1.97 (1.6) | 2.98 (1.3) | 4.24 (1) | 13.2 (1.1) | 156 (1.7) | 6.24 (1.3) |
| std::hash |  | 3.53 (1.9) | 3 (2.4) | 3.63 (3.1) | 4.82 (2.2) | 10.2 (2.5) | 32.3 (2.6) | 556 (6.2) | 13.3 (2.8) |  | 3.56 (1.9) | 3.01 (2.4) | 3.65 (3) | 4.82 (2.2) | 10.2 (2.5) | 32.4 (2.6) | 557 (6.1) | 13.4 (2.7) |
| boost::hash |  | 2.9 (1.6) | 3.14 (2.5) | 3.88 (3.3) | 4.55 (2) | 8.05 (2) | 24.1 (1.9) | 349 (3.9) | 11.1 (2.3) |  | 2.9 (1.5) | 3.17 (2.5) | 3.89 (3.2) | 4.54 (2) | 8.04 (2) | 24.1 (1.9) | 350 (3.9) | 11.2 (2.3) |

**hash maps** (noise A/A at most 4%)

| | insert u64, n = 100000 | lookup hit u64, n = 100000 | lookup miss u64, n = 100000 | visit u64, n = 100000 | erase u64, n = 100000 | insert str, n = 100000 | lookup hit str, n = 100000 | lookup miss str, n = 100000 | visit str, n = 100000 | erase str, n = 100000 | insert u64, n = 1000000 | lookup hit u64, n = 1000000 | lookup miss u64, n = 1000000 | visit u64, n = 1000000 | erase u64, n = 1000000 | insert str, n = 1000000 | lookup hit str, n = 1000000 | lookup miss str, n = 1000000 | visit str, n = 1000000 | erase str, n = 1000000 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| ADS::FlatHashTable | 15.1 | 5.03 | 3.63 | 1.63 | 6.61 | 55.4 | 23.6 | 10.6 | 1.56 | 42.1 | 23.6 | 10.2 | 3.79 | 2.65 | 22 | 165 | 99.3 | 23 | 4.54 | 138 |
| ADS::DenseHashMap | 19.1 (1.3) | 5.33 (1.1) | 3.12 (0.86) | 0.174 (0.11) | 14.5 (2.2) | 63.8 (1.2) | 25.1 (1.1) | 8.98 (0.85) | 0.394 (0.25) | 62.6 (1.5) | 23.7 (1) | 12.1 (1.2) | 4.54 (1.2) | 0.191 (0.072) | 24.6 (1.1) | 146 (0.88) | 105 (1.1) | 26.3 (1.1) | 0.719 (0.16) | 193 (1.4) |
| ADS::FlatHashTable std::hash | 12.7 (0.84) | 4.03 (0.8) | 2.94 (0.81) | 1.59 (0.98) | 5.01 (0.76) | 65.1 (1.2) | 28 (1.2) | 17.4 (1.6) | 1.6 (1) | 44.1 (1) | 19.5 (0.83) | 8.46 (0.83) | 2.85 (0.75) | 2.5 (0.94) | 14.6 (0.67) | 173 (1) | 99.1 (1) | 33.8 (1.5) | 4.51 (0.99) | 143 (1) |
| std::unordered_map | 57 (3.8) | 9.92 (2) | 13.3 (3.7) | 8.61 (5.3) | 39.4 (6) | 144 (2.6) | 40.9 (1.7) | 36.1 (3.4) | 18.5 (12) | 94.5 (2.2) | 96.2 (4.1) | 29.4 (2.9) | 25 (6.6) | 20.6 (7.8) | 118 (5.4) | 431 (2.6) | 148 (1.5) | 119 (5.2) | 101 (22) | 308 (2.2) |
| boost::unordered_map | 59.9 (4) | 6.71 (1.3) | 9.08 (2.5) | 5.13 (3.1) | 24.9 (3.8) | 156 (2.8) | 32.6 (1.4) | 26 (2.5) | 5.83 (3.7) | 70.2 (1.7) | 83.7 (3.5) | 19.5 (1.9) | 17.5 (4.6) | 11.1 (4.2) | 69.3 (3.2) | 362 (2.2) | 120 (1.2) | 71.9 (3.1) | 16.2 (3.6) | 226 (1.6) |
| boost::unordered_node_map | 28.1 (1.9) | 5.65 (1.1) | 3.3 (0.91) | 1.98 (1.2) | 22.4 (3.4) | 93.8 (1.7) | 27.9 (1.2) | 14.8 (1.4) | 2.32 (1.5) | 64.5 (1.5) | 56.1 (2.4) | 18.4 (1.8) | 3.75 (0.99) | 8.64 (3.3) | 70.1 (3.2) | 280 (1.7) | 112 (1.1) | 33.7 (1.5) | 10.6 (2.3) | 220 (1.6) |
| boost::unordered_flat_map | 15.5 (1) | 3.8 (0.76) | 3.09 (0.85) | 1.21 (0.74) | 4.97 (0.75) | 71.7 (1.3) | 25.6 (1.1) | 14.7 (1.4) | 1.17 (0.75) | 41.9 (0.99) | 38.4 (1.6) | 8.09 (0.79) | 3.04 (0.8) | 2.38 (0.9) | 12.6 (0.57) | 257 (1.6) | 101 (1) | 31.1 (1.4) | 2.62 (0.58) | 139 (1) |
| absl::flat_hash_map | 15.3 (1) | 3.64 (0.72) | 6.25 (1.7) | 1.98 (1.2) | 12.3 (1.9) | 49.2 (0.89) | 21 (0.89) | 12.7 (1.2) | 2 (1.3) | 43 (1) | 38.9 (1.7) | 12.4 (1.2) | 5.22 (1.4) | 6.22 (2.3) | 25.8 (1.2) | 215 (1.3) | 89.8 (0.9) | 24.2 (1.1) | 6.32 (1.4) | 154 (1.1) |
| ankerl::unordered_dense::map | 12.5 (0.83) | 4.78 (0.95) | 3.22 (0.89) | 0.175 (0.11) | 10.1 (1.5) | 49.6 (0.9) | 21.3 (0.91) | 9.1 (0.86) | 0.455 (0.29) | 59 (1.4) | 19.3 (0.82) | 12.8 (1.2) | 4.32 (1.1) | 0.184 (0.069) | 19 (0.86) | 143 (0.86) | 87.9 (0.88) | 24 (1) | 0.728 (0.16) | 185 (1.3) |
| tsl::robin_map | 26.3 (1.7) | 4.18 (0.83) | 5.86 (1.6) | 9.14 (5.6) | 6.61 (1) | 107 (1.9) | 30.1 (1.3) | 25.9 (2.4) | 7.55 (4.8) | 65.7 (1.6) | 51.4 (2.2) | 10.8 (1.1) | 12.8 (3.4) | 6.87 (2.6) | 17.4 (0.79) | 276 (1.7) | 95.5 (0.96) | 62.6 (2.7) | 6.53 (1.4) | 147 (1.1) |
| libcuckoo::cuckoohash_map | 35.6 (2.4) | 35.2 (7) | 38.7 (11) | 8.41 (5.2) | 34.1 (5.2) | 96.1 (1.7) | 60.8 (2.6) | 57.4 (5.4) | 8.57 (5.5) | 78.6 (1.9) | 126 (5.4) | 42.7 (4.2) | 38 (10) | 1.66 (0.63) | 51.5 (2.3) | 375 (2.3) | 151 (1.5) | 82.2 (3.6) | 1.77 (0.39) | 192 (1.4) |
| ADS::BucketCuckooTable | 51 (3.4) | 8.52 (1.7) | 5.82 (1.6) | 2.69 (1.7) | 9.67 (1.5) | 108 (1.9) | 29.1 (1.2) | 11.7 (1.1) | 2.85 (1.8) | 38.5 (0.91) | 59.5 (2.5) | 15.8 (1.5) | 7.38 (1.9) | 1.42 (0.54) | 18.6 (0.85) | 210 (1.3) | 110 (1.1) | 31 (1.3) | 1.69 (0.37) | 123 (0.9) |
| ADS::ChainedHashTable | 33.6 (2.2) | 14.8 (2.9) | 18.5 (5.1) | 12.6 (7.7) | 32.7 (4.9) | 98 (1.8) | 49.8 (2.1) | 37.2 (3.5) | 13.1 (8.4) | 85.7 (2) | 89.1 (3.8) | 44.3 (4.3) | 41.3 (11) | 27.4 (10) | 128 (5.8) | 307 (1.9) | 170 (1.7) | 103 (4.5) | 32.1 (7.1) | 273 (2) |
| ADS::OpenHashTable linear | 17.1 (1.1) | 15.3 (3) | 25.2 (6.9) | 6.09 (3.7) | 15.4 (2.3) | 57.5 (1) | 38.1 (1.6) | 37.8 (3.6) | 6.2 (4) | 41 (0.97) | 41.7 (1.8) | 33.3 (3.3) | 46.8 (12) | 6.29 (2.4) | 33 (1.5) | 166 (1) | 128 (1.3) | 96.2 (4.2) | 6.35 (1.4) | 123 (0.9) |
| ADS::CuckooHashTable | 69.6 (4.6) | 16.8 (3.3) | 31.5 (8.7) | 7.68 (4.7) | 31.2 (4.7) | 239 (4.3) | 41.3 (1.8) | 49.9 (4.7) | 8.01 (5.1) | 157 (3.7) | 224 (9.5) | 43.3 (4.2) | 72.4 (19) | 7.91 (3) | 118 (5.4) | 843 (5.1) | 129 (1.3) | 115 (5) | 9.05 (2) | 647 (4.7) |

**concurrent maps** (noise A/A at most 3%)

| | insert p=1, n = 100000 | lookup hit p=1, n = 100000 | lookup miss p=1, n = 100000 | 90% find 10% insert p=1, n = 100000 | erase p=1, n = 100000 | insert p=2, n = 100000 | lookup hit p=2, n = 100000 | lookup miss p=2, n = 100000 | 90% find 10% insert p=2, n = 100000 | erase p=2, n = 100000 | insert p=1, n = 1000000 | lookup hit p=1, n = 1000000 | lookup miss p=1, n = 1000000 | 90% find 10% insert p=1, n = 1000000 | erase p=1, n = 1000000 | insert p=2, n = 1000000 | lookup hit p=2, n = 1000000 | lookup miss p=2, n = 1000000 | 90% find 10% insert p=2, n = 1000000 | erase p=2, n = 1000000 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| ADS::ConcurrentCuckooTable | 46 | 13.4 | 7.75 | 18.5 | 15.9 | 46.2 | 13.9 | 8.23 | 18.9 | 16.4 | 85.5 | 30.6 | 9.1 | 36.6 | 36.4 | 79.2 | 30.3 | 9.2 | 36.8 | 36.5 |
| libcuckoo::cuckoohash_map | 36 (0.78) | 32.8 (2.4) | 36.5 (4.7) | 38.2 (2.1) | 31.5 (2) | 36.2 (0.78) | 33 (2.4) | 36.7 (4.5) | 38.4 (2) | 31.7 (1.9) | 127 (1.5) | 39.9 (1.3) | 33.8 (3.7) | 130 (3.5) | 47.8 (1.3) | 190 (2.4) | 65.5 (2.2) | 57.8 (6.3) | 187 (5.1) | 75.4 (2.1) |
| boost::concurrent_flat_map | 26.8 (0.58) | 14.1 (1.1) | 6.93 (0.89) | 24.4 (1.3) | 16.8 (1.1) | 26.9 (0.58) | 14.4 (1) | 7.12 (0.87) | 24.8 (1.3) | 17 (1) | 57 (0.67) | 21.6 (0.71) | 7.48 (0.82) | 26.9 (0.74) | 28.8 (0.79) | 57 (0.72) | 21.8 (0.72) | 7.61 (0.83) | 27.1 (0.74) | 29 (0.8) |
| std::unordered_map std::shared_mutex | 71.6 (1.6) | 26.2 (2) | 30.6 (3.9) | 33.9 (1.8) | 58.1 (3.7) | 71.7 (1.6) | 26.1 (1.9) | 30.2 (3.7) | 34.1 (1.8) | 58.3 (3.6) | 125 (1.5) | 71.2 (2.3) | 75.1 (8.3) | 103 (2.8) | 150 (4.1) | 152 (1.9) | 70.7 (2.3) | 73.8 (8) | 104 (2.8) | 169 (4.6) |

**filters** (noise A/A at most 0%)

| | build, n = 100000 | query hit, n = 100000 | query miss, n = 100000 | remove, n = 100000 | build, n = 1000000 | query hit, n = 1000000 | query miss, n = 1000000 | remove, n = 1000000 |
|---|---|---|---|---|---|---|---|---|
| ADS::BloomFilter | 10.9 | 11.7 | 16.6 |  | 12 | 13.5 | 20.4 |  |
| ADS::PartitionedBloomFilter | 22.3 (2) | 21.9 (1.9) | 18.3 (1.1) |  | 23.7 (2) | 23.1 (1.7) | 21.9 (1.1) |  |
| ADS::BlockedBloomFilter | 1.85 (0.17) | 1.89 (0.16) | 1.85 (0.11) |  | 2.58 (0.22) | 2.53 (0.19) | 2.53 (0.12) |  |
| fastfilter::SimdBlockFilter | 2.01 (0.18) | 1.7 (0.15) | 1.69 (0.1) |  | 2.54 (0.21) | 2.37 (0.18) | 2.38 (0.12) |  |
| ADS::BinaryFuseFilter 8 | 24.5 (2.2) | 2.59 (0.22) | 2.55 (0.15) |  | 28.4 (2.4) | 4.2 (0.31) | 3.91 (0.19) |  |
| ADS::BinaryFuseFilter 16 | 24.5 (2.2) | 2.49 (0.21) | 2.69 (0.16) |  | 28.5 (2.4) | 4.16 (0.31) | 4.79 (0.23) |  |
| xorfilter::binary_fuse8 | 27.3 (2.5) | 2.99 (0.26) | 2.98 (0.18) |  | 32.5 (2.7) | 4.41 (0.33) | 4.29 (0.21) |  |
| xorfilter::binary_fuse16 | 27.4 (2.5) | 3.08 (0.26) | 3.09 (0.19) |  | 33.1 (2.8) | 4.92 (0.36) | 5.01 (0.25) |  |
| xorfilter::xor8 | 29 (2.7) | 3.33 (0.29) | 3.32 (0.2) |  | 44.5 (3.7) | 4.73 (0.35) | 4.73 (0.23) |  |
| ADS::RibbonFilter 8 | 18.3 (1.7) | 2.84 (0.24) | 2.82 (0.17) |  | 18.6 (1.6) | 3.61 (0.27) | 3.61 (0.18) |  |
| ADS::RibbonFilter 16 | 20.9 (1.9) | 3.38 (0.29) | 2.6 (0.16) |  | 21 (1.8) | 4.5 (0.33) | 3.69 (0.18) |  |
| fastfilter::StandardRibbon 8 | 21 (1.9) | 13.6 (1.2) | 15.7 (0.95) |  | 23.2 (1.9) | 16 (1.2) | 17.9 (0.87) |  |
| fastfilter::StandardRibbon 16 | 26.7 (2.4) | 19 (1.6) | 16.4 (0.99) |  | 28.9 (2.4) | 28 (2.1) | 19.9 (0.97) |  |
| ADS::CuckooFilter 8 | 5.08 (0.47) | 4.06 (0.35) | 4.02 (0.24) | 6.26 | 6.07 (0.51) | 6.21 (0.46) | 6.2 (0.3) | 7.14 |
| ADS::CuckooFilter 16 | 6.4 (0.59) | 4.26 (0.37) | 4.3 (0.26) | 6.43 | 7.15 (0.6) | 6.92 (0.51) | 7.22 (0.35) | 7.39 |
| ADS::PrefixFilter | 33.1 (3) | 7.55 (0.65) | 6.29 (0.38) |  | 39.8 (3.3) | 9.7 (0.72) | 8.54 (0.42) |  |
| fastfilter::CuckooFilter 8 | 14.3 (1.3) | 3.91 (0.34) | 3.9 (0.24) | 13.7 | 13.9 (1.2) | 6.48 (0.48) | 6.48 (0.32) | 13.9 |
| fastfilter::CuckooFilter 16 | 14.3 (1.3) | 4.16 (0.36) | 4.18 (0.25) | 13.8 | 13.9 (1.2) | 7.36 (0.54) | 7.44 (0.36) | 14.2 |
| ADS::CountingQuotientFilter 8 | 46.2 (4.2) | 29.6 (2.5) | 21.5 (1.3) | 58.9 | 47.3 (4) | 30.3 (2.2) | 18 (0.88) | 55.6 |
| ADS::CountingQuotientFilter 16 | 46.8 (4.3) | 27.7 (2.4) | 20.9 (1.3) | 59 | 48.9 (4.1) | 28.6 (2.1) | 18.6 (0.91) | 57.1 |
| ADS::VectorQuotientFilter 8 | 24.5 (2.2) | 19.6 (1.7) | 13.9 (0.84) | 32.6 | 28.6 (2.4) | 23.5 (1.7) | 16.1 (0.79) | 37.7 |
| ADS::VectorQuotientFilter 16 | 23.8 (2.2) | 13.1 (1.1) | 5.25 (0.32) | 32 | 27.7 (2.3) | 16 (1.2) | 7.67 (0.38) | 35.9 |
| cqf::QF 8 | 62.6 (5.7) | 31.3 (2.7) | 22.4 (1.4) | 66.2 | 59.7 (5) | 30.3 (2.2) | 20.5 (1) | 59.4 |
| vqf::vqf 8 | 16.8 (1.5) | 8.71 (0.75) | 13 (0.78) | 14 | 18.4 (1.5) | 12 (0.89) | 15.4 (0.75) | 17.1 |

**ranges** (noise A/A at most 2%)

| | build, n = 100000 | query uncorrelated l=1, n = 100000 | query correlated l=1, n = 100000 | query uncorrelated l=32, n = 100000 | query correlated l=32, n = 100000 | query uncorrelated l=1024, n = 100000 | query correlated l=1024, n = 100000 | build, n = 1000000 | query uncorrelated l=1, n = 1000000 | query correlated l=1, n = 1000000 | query uncorrelated l=32, n = 1000000 | query correlated l=32, n = 1000000 | query uncorrelated l=1024, n = 1000000 | query correlated l=1024, n = 1000000 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| ADS::GrafiteFilter 16 | 20.4 | 52.2 | 53.1 | 52.1 | 53.1 | 52.1 | 53.2 | 23.9 | 63.1 | 64.2 | 63.2 | 64.3 | 63.1 | 64.3 |
| ADS::GrafiteFilter 12 | 20.9 (1) | 51.5 (0.99) | 52.4 (0.99) | 51.4 (0.99) | 52.4 (0.99) | 51.4 (0.99) | 52.4 (0.98) | 22.4 (0.94) | 61.6 (0.98) | 62.9 (0.98) | 61.6 (0.98) | 62.9 (0.98) | 62 (0.98) | 63.2 (0.98) |
| ADS::GrafiteFilter 20 | 23 (1.1) | 55.2 (1.1) | 55.5 (1) | 55.2 (1.1) | 55.6 (1) | 55.2 (1.1) | 55.6 (1) | 23.5 (0.98) | 65.8 (1) | 66.6 (1) | 65.8 (1) | 66.6 (1) | 65.6 (1) | 66.5 (1) |
| ADS::BucketingFilter 16 | 16.8 (0.82) | 45.1 (0.86) | 46 (0.87) | 45 (0.86) | 46 (0.87) | 45 (0.86) | 46 (0.86) | 17.9 (0.75) | 56.7 (0.9) | 58.5 (0.91) | 56.9 (0.9) | 58.7 (0.91) | 56.9 (0.9) | 58.4 (0.91) |
| ADS::MementoFilter 16 r=5 | 45.4 (2.2) | 24.1 (0.46) | 30 (0.56) | 45.4 (0.87) | 50.2 (0.94) | 688 (13) | 692 (13) | 47.6 (2) | 26.4 (0.42) | 33.9 (0.53) | 48.6 (0.77) | 55.4 (0.86) | 713 (11) | 721 (11) |
| ADS::MementoFilter 32 r=10 | 47.1 (2.3) | 25.4 (0.49) | 31.4 (0.59) | 26.2 (0.5) | 32.2 (0.61) | 48.1 (0.92) | 53 (1) | 50.7 (2.1) | 28.4 (0.45) | 37.3 (0.58) | 29.3 (0.46) | 38.1 (0.59) | 52.5 (0.83) | 60.6 (0.94) |
| Memento::QF 16 r=5 | 54.8 (2.7) | 30 (0.57) | 39.9 (0.75) | 49.5 (0.95) | 51.7 (0.97) | 914 (18) | 919 (17) | 56.8 (2.4) | 29.5 (0.47) | 49 (0.76) | 50.6 (0.8) | 60.2 (0.94) | 842 (13) | 853 (13) |
| Memento::QF 24 r=10 | 56.2 (2.7) | 30.7 (0.59) | 41.3 (0.78) | 33.9 (0.65) | 42.9 (0.81) | 51.2 (0.98) | 54.1 (1) | 59.3 (2.5) | 30.3 (0.48) | 51.1 (0.79) | 35.7 (0.57) | 53.3 (0.83) | 54 (0.86) | 64.4 (1) |
| ADS::BinaryFuseFilter 16 (points) | 24.5 (1.2) | 2.33 (0.045) | 2.34 (0.044) | 65.7 (1.3) | 65.6 (1.2) |  |  | 28.6 (1.2) | 3.67 (0.058) | 3.66 (0.057) | 107 (1.7) | 107 (1.7) |  |  |

**sketches** (no A/A run: the noise is that of the other tables)

| | distinct build, n = 100000 | distinct query, n = 100000 | distinct merge, n = 100000 | frequency build, n = 100000 | frequency query, n = 100000 | similarity build, n = 100000 | similarity query, n = 100000 | distinct build, n = 1000000 | distinct query, n = 1000000 | distinct merge, n = 1000000 | frequency build, n = 1000000 | frequency query, n = 1000000 | similarity build, n = 1000000 | similarity query, n = 1000000 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| ADS::UltraLogLog p=12 | 6.32 | 0.83 | 1.32e+04 |  |  |  |  | 5.37 | 0.83 | 1.28e+04 |  |  |  |  |
| ADS::UltraLogLog FGRA p=12 | 6.38 (1) | 41.7 (50) |  |  |  |  |  | 5.37 (1) | 41.7 (50) |  |  |  |  |  |
| ADS::UltraLogLog ML p=12 | 6.6 (1) | 1.1e+04 (1.3e+04) |  |  |  |  |  | 5.36 (1) | 1.13e+04 (1.4e+04) |  |  |  |  |  |
| ADS::UltraLogLog p=11 | 5.7 (0.9) | 0.83 (1) |  |  |  |  |  | 5.22 (0.97) | 0.83 (1) |  |  |  |  |  |
| ADS::UltraLogLog FGRA p=11 | 5.78 (0.91) | 41.9 (51) |  |  |  |  |  | 5.23 (0.97) | 41.7 (50) |  |  |  |  |  |
| ADS::UltraLogLog ML p=11 | 5.84 (0.92) | 6.93e+03 (8.4e+03) |  |  |  |  |  | 5.17 (0.96) | 6.98e+03 (8.4e+03) |  |  |  |  |  |
| PlainHyperLogLog p=12 | 9.96 (1.6) | 2e+04 (2.4e+04) | 2e+04 (1.5) |  |  |  |  | 9.8 (1.8) | 2e+04 (2.4e+04) | 2e+04 (1.6) |  |  |  |  |
| PlainHyperLogLog p=13 | 10.2 (1.6) | 4e+04 (4.8e+04) |  |  |  |  |  | 9.81 (1.8) | 4e+04 (4.8e+04) |  |  |  |  |  |
| datasketches::hll_sketch HLL_8 p=12 | 8.02 (1.3) | 3.27 (3.9) | 1.6e+04 (1.2) |  |  |  |  | 6.65 (1.2) | 3.26 (3.9) | 1.6e+04 (1.3) |  |  |  |  |
| datasketches::hll_sketch HLL_8 p=13 | 9.18 (1.5) | 3.26 (3.9) |  |  |  |  |  | 6.84 (1.3) | 3.27 (3.9) |  |  |  |  |  |
| datasketches::hll_sketch HLL_6 p=12 | 8.61 (1.4) | 3.27 (3.9) |  |  |  |  |  | 7.51 (1.4) | 3.26 (3.9) |  |  |  |  |  |
| datasketches::hll_sketch HLL_6 p=13 | 10.2 (1.6) | 3.26 (3.9) |  |  |  |  |  | 7.78 (1.4) | 3.26 (3.9) |  |  |  |  |  |
| datasketches::hll_sketch HLL_4 p=12 | 11.9 (1.9) | 3.26 (3.9) |  |  |  |  |  | 8.1 (1.5) | 3.27 (3.9) |  |  |  |  |  |
| datasketches::hll_sketch HLL_4 p=13 | 12.3 (2) | 3.26 (3.9) |  |  |  |  |  | 8.89 (1.7) | 3.27 (3.9) |  |  |  |  |  |
| ADS::CountMinSketch |  |  |  | 12 | 7.72 |  |  |  |  |  | 12.3 | 7.59 |  |  |
| ADS::CountMinSketch conservative |  |  |  | 16.9 | 7.82 |  |  |  |  |  | 14.5 | 7.67 |  |  |
| ADS::CountSketch |  |  |  | 23.4 | 68 |  |  |  |  |  | 23.7 | 67.8 |  |  |
| datasketches::count_min_sketch |  |  |  | 18.8 | 18.5 |  |  |  |  |  | 18.5 | 18.6 |  |  |
| ADS::MinHashSketch |  |  |  |  |  | 2.84 | 277 |  |  |  |  |  | 2.86 | 283 |
| datasketches::theta_sketch |  |  |  |  |  | 3.54 | 1.75e+04 |  |  |  |  |  | 3.24 | 1.21e+04 |

**perfect hashing** (noise A/A at most 1%)

| | build, n = 100000 | query, n = 100000 | batch query, n = 100000 | build, n = 1000000 | query, n = 1000000 | batch query, n = 1000000 |
|---|---|---|---|---|---|---|
| ADS::OrderedMinimalPerfectHash r=3 | 76 | 27.1 |  | 161 | 34.8 |  |
| ADS::MinimalPerfectHash | 268 (3.5) | 6.22 (0.23) |  | 305 (1.9) | 6.95 (0.2) |  |
| ADS::RecSplit l=8 b=100 | 495 (6.5) | 63.7 (2.4) | 64.1 | 496 (3.1) | 65.8 (1.9) | 65.8 |
| ADS::FingerprintPerfectHash g=2 | 13.8 (0.18) | 22.1 (0.81) |  | 14.6 (0.091) | 24.1 (0.69) |  |
| ADS::PtrHash l=3 | 88 (1.2) | 3.61 (0.13) | 3.45 | 103 (0.64) | 3.84 (0.11) | 3.49 |
| ADS::PtrHash cubic l=3.5 | 101 (1.3) | 6.84 (0.25) | 6.18 | 114 (0.71) | 7.16 (0.21) | 6.23 |
| ADS::ConsensusRecSplit k=512 e=0.03 | 736 (9.7) | 77.1 (2.8) |  | 711 (4.4) | 86.8 (2.5) |  |
| ADS::ConsensusRecSplit k=4096 e=0.01 | 2.28e+03 (30) | 103 (3.8) |  | 2.12e+03 (13) | 114 (3.3) |  |
| PTHash C | 362 (4.8) | 9.08 (0.33) | 9.03 | 396 (2.5) | 10 (0.29) | 9.71 |
| PHOBIC R-int | 601 (7.9) | 15.6 (0.58) | 17 | 683 (4.2) | 26.8 (0.77) | 27.8 |
| ConsensusRecSplit k=512 e=0.03 | 705 (9.3) | 63 (2.3) |  | 694 (4.3) | 71.7 (2.1) |  |
| ConsensusRecSplit k=4096 e=0.01 | 2.08e+03 (27) | 86.5 (3.2) |  | 1.9e+03 (12) | 96.4 (2.8) |  |
| BBHash g=2 | 87.5 (1.2) | 25.8 (0.95) |  | 92.6 (0.57) | 27.9 (0.8) |  |
| RecSplit l=8 b=100 | 688 (9) | 58.8 (2.2) |  | 694 (4.3) | 60.4 (1.7) |  |

**search** (noise A/A at most 5%)

| | sigma4 m=4, n = 100000 | sigma4 m=16, n = 100000 | sigma4 m=64, n = 100000 | sigma4 m=256, n = 100000 | sigma4 m=4, n = 1000000 | sigma4 m=16, n = 1000000 | sigma4 m=64, n = 1000000 | sigma4 m=256, n = 1000000 | sigma4 m=4, n = 10000000 | sigma4 m=16, n = 10000000 | sigma4 m=64, n = 10000000 | sigma4 m=256, n = 10000000 | sigma26 m=4, n = 100000 | sigma26 m=16, n = 100000 | sigma26 m=64, n = 100000 | sigma26 m=256, n = 100000 | sigma26 m=4, n = 1000000 | sigma26 m=16, n = 1000000 | sigma26 m=64, n = 1000000 | sigma26 m=256, n = 1000000 | sigma26 m=4, n = 10000000 | sigma26 m=16, n = 10000000 | sigma26 m=64, n = 10000000 | sigma26 m=256, n = 10000000 | sigma256 m=4, n = 100000 | sigma256 m=16, n = 100000 | sigma256 m=64, n = 100000 | sigma256 m=256, n = 100000 | sigma256 m=4, n = 1000000 | sigma256 m=16, n = 1000000 | sigma256 m=64, n = 1000000 | sigma256 m=256, n = 1000000 | sigma256 m=4, n = 10000000 | sigma256 m=16, n = 10000000 | sigma256 m=64, n = 10000000 | sigma256 m=256, n = 10000000 | english m=4, n = 100000 | english m=16, n = 100000 | english m=64, n = 100000 | english m=256, n = 100000 | english m=4, n = 1000000 | english m=16, n = 1000000 | english m=64, n = 1000000 | english m=256, n = 1000000 | english m=4, n = 10000000 | english m=16, n = 10000000 | english m=64, n = 10000000 | english m=256, n = 10000000 | fibonacci m=4, n = 100000 | fibonacci m=16, n = 100000 | fibonacci m=64, n = 100000 | fibonacci m=256, n = 100000 | fibonacci m=4, n = 1000000 | fibonacci m=16, n = 1000000 | fibonacci m=64, n = 1000000 | fibonacci m=256, n = 1000000 | fibonacci m=4, n = 10000000 | fibonacci m=16, n = 10000000 | fibonacci m=64, n = 10000000 | fibonacci m=256, n = 10000000 | repeats m=4, n = 100000 | repeats m=16, n = 100000 | repeats m=64, n = 100000 | repeats m=256, n = 100000 | repeats m=4, n = 1000000 | repeats m=16, n = 1000000 | repeats m=64, n = 1000000 | repeats m=256, n = 1000000 | repeats m=4, n = 10000000 | repeats m=16, n = 10000000 | repeats m=64, n = 10000000 | repeats m=256, n = 10000000 | one-byte m=4, n = 100000 | one-byte m=16, n = 100000 | one-byte m=64, n = 100000 | one-byte m=256, n = 100000 | one-byte m=4, n = 1000000 | one-byte m=16, n = 1000000 | one-byte m=64, n = 1000000 | one-byte m=256, n = 1000000 | one-byte m=4, n = 10000000 | one-byte m=16, n = 10000000 | one-byte m=64, n = 10000000 | one-byte m=256, n = 10000000 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| ADS::StringSearcher | 0.172 | 0.177 | 0.027 | 0.0134 | 0.338 | 0.214 | 0.0242 | 0.0096 | 0.284 | 0.228 | 0.0243 | 0.0117 | 0.102 | 0.166 | 0.0257 | 0.013 | 0.0815 | 0.16 | 0.0229 | 0.0081 | 0.133 | 0.161 | 0.0225 | 0.0105 | 0.0995 | 0.125 | 0.0262 | 0.0145 | 0.0749 | 0.0959 | 0.0227 | 0.0085 | 0.075 | 0.0959 | 0.0221 | 0.0103 | 0.104 | 0.167 | 0.0264 | 0.0151 | 0.0776 | 0.16 | 0.0245 | 0.0111 | 0.104 | 0.159 | 0.0244 | 0.0129 | 0.793 | 0.451 | 0.514 | 0.123 | 0.725 | 0.413 | 0.599 | 0.11 | 0.722 | 0.499 | 0.551 | 0.0891 | 0.104 | 0.168 | 0.0338 | 0.024 | 0.103 | 0.168 | 0.0322 | 0.0184 | 0.0812 | 0.167 | 0.0313 | 0.0193 | 0.167 | 0.168 | 0.179 | 0.192 | 0.167 | 0.167 | 0.169 | 0.17 | 0.166 | 0.166 | 0.167 | 0.167 |
| ADS::kmp | 3.57 (21) | 3.83 (22) | 3.84 (1.4e+02) | 3.91 (2.9e+02) | 4.05 (12) | 4.06 (19) | 3.86 (1.6e+02) | 3.93 (4.1e+02) | 3.92 (14) | 3.98 (17) | 3.91 (1.6e+02) | 3.82 (3.3e+02) | 2.09 (21) | 2.09 (13) | 2.09 (81) | 2.09 (1.6e+02) | 2.1 (26) | 2.1 (13) | 2.1 (92) | 2.1 (2.6e+02) | 2.1 (16) | 2.1 (13) | 2.1 (93) | 2.1 (2e+02) | 1.69 (17) | 1.7 (14) | 1.7 (65) | 1.69 (1.2e+02) | 2 (27) | 2 (21) | 1.69 (74) | 1.99 (2.3e+02) | 1.7 (23) | 1.7 (18) | 1.69 (76) | 1.7 (1.7e+02) | 2.43 (23) | 2.41 (14) | 2.29 (87) | 2.46 (1.6e+02) | 2.3 (30) | 2.02 (13) | 2.3 (94) | 2.26 (2e+02) | 2.43 (23) | 2.56 (16) | 2.51 (1e+02) | 2.54 (2e+02) | 1.13 (1.4) | 1.03 (2.3) | 0.991 (1.9) | 0.983 (8) | 1.16 (1.6) | 1.04 (2.5) | 0.982 (1.6) | 0.972 (8.8) | 3.2 (4.4) | 1.02 (2) | 0.98 (1.8) | 0.976 (11) | 1.63 (16) | 1.91 (11) | 1.61 (48) | 1.47 (61) | 1.63 (16) | 1.92 (11) | 1.59 (49) | 1.47 (80) | 1.69 (21) | 1.75 (10) | 1.64 (52) | 1.48 (77) | 1.63 (9.8) | 1.63 (9.7) | 1.64 (9.2) | 1.64 (8.6) | 1.63 (9.8) | 1.63 (9.8) | 1.63 (9.6) | 1.74 (10) | 1.63 (9.8) | 1.63 (9.8) | 1.69 (10) | 1.66 (9.9) |
| std::string_view::find | 1.4 (8.1) | 1.3 (7.4) | 1.36 (50) | 1.41 (1.1e+02) | 1.4 (4.1) | 1.33 (6.2) | 1.39 (57) | 1.39 (1.4e+02) | 1.4 (4.9) | 1.32 (5.8) | 1.4 (58) | 1.43 (1.2e+02) | 0.246 (2.4) | 0.254 (1.5) | 0.265 (10) | 0.26 (20) | 0.381 (4.7) | 0.377 (2.4) | 0.389 (17) | 0.39 (48) | 0.384 (2.9) | 0.386 (2.4) | 0.395 (18) | 0.392 (37) | 0.0338 (0.34) | 0.034 (0.27) | 0.037 (1.4) | 0.0328 (2.3) | 0.0689 (0.92) | 0.0683 (0.71) | 0.0715 (3.1) | 0.0698 (8.2) | 0.077 (1) | 0.0774 (0.81) | 0.0785 (3.6) | 0.0783 (7.6) | 0.49 (4.7) | 0.471 (2.8) | 0.406 (15) | 0.546 (36) | 0.432 (5.6) | 0.31 (1.9) | 0.465 (19) | 0.435 (39) | 0.531 (5.1) | 0.588 (3.7) | 0.595 (24) | 0.598 (46) | 2.75 (3.5) | 3.13 (6.9) | 3.63 (7.1) | 3.61 (29) | 3.16 (4.4) | 3.13 (7.6) | 3.6 (6) | 3.28 (30) | 2.49 (3.4) | 2.82 (5.6) | 3.28 (6) | 2.26 (25) | 0.235 (2.2) | 0.236 (1.4) | 0.25 (7.4) | 0.26 (11) | 0.256 (2.5) | 0.227 (1.4) | 0.211 (6.6) | 0.276 (15) | 0.215 (2.6) | 0.253 (1.5) | 0.28 (8.9) | 0.247 (13) | 5.44 (33) | 5.44 (32) | 5.98 (33) | 7.32 (38) | 5.44 (33) | 5.44 (33) | 5.99 (35) |  | 5.45 (33) |  |  |  |
| std::search | 2.06 (12) | 2.39 (14) | 2.37 (88) | 2.45 (1.8e+02) | 2.45 (7.3) | 2.45 (11) | 2.27 (94) | 2.34 (2.4e+02) | 2.34 (8.3) | 2.43 (11) | 2.36 (97) | 2.26 (1.9e+02) | 0.432 (4.2) | 0.438 (2.6) | 0.437 (17) | 0.447 (34) | 0.516 (6.3) | 0.504 (3.2) | 0.504 (22) | 0.504 (62) | 0.504 (3.8) | 0.506 (3.2) | 0.505 (22) | 0.504 (48) | 0.224 (2.2) | 0.225 (1.8) | 0.226 (8.6) | 0.224 (15) | 0.231 (3.1) | 0.23 (2.4) | 0.231 (10) | 0.231 (27) | 0.231 (3.1) | 0.231 (2.4) | 0.231 (10) | 0.231 (22) | 0.854 (8.2) | 0.834 (5) | 0.681 (26) | 0.871 (58) | 0.687 (8.9) | 0.467 (2.9) | 0.7 (29) | 0.674 (61) | 0.867 (8.3) | 0.952 (6) | 0.93 (38) | 0.937 (73) | 1.4 (1.8) | 2.06 (4.6) | 3.29 (6.4) | 3.88 (31) | 1.48 (2) | 2.05 (5) | 2.72 (4.5) | 3.54 (32) | 1.33 (1.8) | 1.94 (3.9) | 2.88 (5.2) | 3.48 (39) | 0.274 (2.6) | 0.271 (1.6) | 0.3 (8.9) | 0.414 (17) | 0.274 (2.7) | 0.273 (1.6) | 0.295 (9.2) | 0.414 (23) | 0.261 (3.2) | 0.278 (1.7) | 0.308 (9.8) | 0.413 (21) | 2.17 (13) | 9.23 (55) | 35.2 (2e+02) | 144 (7.5e+02) | 2.17 (13) | 9.23 (55) | 35.3 (2.1e+02) |  | 2.18 (13) |  |  |  |
| std::boyer_moore_searcher | 1.79 (10) | 0.906 (5.1) | 0.766 (28) | 0.384 (29) | 2.08 (6.2) | 1.19 (5.6) | 0.743 (31) | 0.71 (74) | 1.87 (6.6) | 1.05 (4.6) | 1.04 (43) | 0.53 (45) | 0.919 (9) | 0.272 (1.6) | 0.142 (5.5) | 0.125 (9.6) | 0.934 (11) | 0.283 (1.8) | 0.142 (6.2) | 0.131 (16) | 0.928 (7) | 0.285 (1.8) | 0.151 (6.7) | 0.129 (12) | 0.828 (8.3) | 0.213 (1.7) | 0.061 (2.3) | 0.0408 (2.8) | 0.832 (11) | 0.213 (2.2) | 0.0588 (2.6) | 0.0362 (4.3) | 0.834 (11) | 0.214 (2.2) | 0.0591 (2.7) | 0.0338 (3.3) | 1.04 (10) | 0.335 (2) | 0.153 (5.8) | 0.106 (7) | 1 (13) | 0.375 (2.3) | 0.172 (7) | 0.111 (10) | 1 (9.6) | 0.352 (2.2) | 0.161 (6.6) | 0.107 (8.3) | 1.85 (2.3) | 1.47 (3.3) | 1.31 (2.5) | 0.832 (6.8) | 1.96 (2.7) | 1.28 (3.1) | 0.921 (1.5) | 0.776 (7.1) | 1.78 (2.5) | 1.32 (2.6) | 0.95 (1.7) | 0.776 (8.7) | 0.866 (8.3) | 0.276 (1.6) | 0.173 (5.1) | 0.191 (8) | 0.88 (8.5) | 0.269 (1.6) | 0.156 (4.9) | 0.188 (10) | 0.882 (11) | 0.274 (1.6) | 0.171 (5.5) | 0.193 (10) | 3.27 (20) | 3.28 (20) | 3.28 (18) | 3.47 (18) | 3.27 (20) | 3.28 (20) | 3.27 (19) | 3.29 (19) | 3.28 (20) | 3.28 (20) | 3.28 (20) | 3.28 (20) |
| std::boyer_moore_horspool_searcher | 1.63 (9.5) | 1.1 (6.2) | 1.37 (51) | 1.18 (88) | 1.86 (5.5) | 1.31 (6.1) | 1.37 (57) | 1.36 (1.4e+02) | 1.74 (6.1) | 1.24 (5.4) | 1.49 (61) | 1.11 (95) | 0.754 (7.4) | 0.224 (1.4) | 0.117 (4.5) | 0.102 (7.9) | 0.773 (9.5) | 0.238 (1.5) | 0.119 (5.2) | 0.11 (14) | 0.773 (5.8) | 0.238 (1.5) | 0.128 (5.7) | 0.111 (11) | 0.685 (6.9) | 0.177 (1.4) | 0.05 (1.9) | 0.0328 (2.3) | 0.689 (9.2) | 0.177 (1.8) | 0.0492 (2.2) | 0.0335 (3.9) | 0.689 (9.2) | 0.177 (1.8) | 0.049 (2.2) | 0.0312 (3) | 0.853 (8.2) | 0.282 (1.7) | 0.144 (5.5) | 0.0883 (5.8) | 0.835 (11) | 0.327 (2) | 0.148 (6.1) | 0.115 (10) | 0.834 (8) | 0.306 (1.9) | 0.161 (6.6) | 0.0955 (7.4) | 1.27 (1.6) | 1.75 (3.9) | 2.15 (4.2) | 2.34 (19) | 1.46 (2) | 1.78 (4.3) | 2.17 (3.6) | 2.41 (22) | 1.32 (1.8) | 1.77 (3.5) | 2.16 (3.9) | 2.75 (31) | 0.713 (6.8) | 0.225 (1.3) | 0.144 (4.3) | 0.174 (7.3) | 0.724 (7) | 0.219 (1.3) | 0.128 (4) | 0.18 (9.8) | 0.726 (8.9) | 0.226 (1.4) | 0.146 (4.7) | 0.172 (8.9) | 2.72 (16) | 2.72 (16) | 2.71 (15) | 2.71 (14) | 2.72 (16) | 2.72 (16) | 2.72 (16) |  | 2.72 (16) |  |  |  |
| memmem | 0.962 (5.6) | 0.341 (1.9) | 0.226 (8.4) | 0.273 (20) | 1.11 (3.3) | 0.602 (2.8) | 0.261 (11) | 0.281 (29) | 1.07 (3.8) | 0.593 (2.6) | 0.261 (11) | 0.28 (24) | 0.228 (2.2) | 0.0517 (0.31) | 0.0267 (1) | 0.0292 (2.2) | 0.253 (3.1) | 0.078 (0.49) | 0.0403 (1.8) | 0.031 (3.8) | 0.243 (1.8) | 0.0813 (0.51) | 0.0565 (2.5) | 0.0403 (3.8) | 0.222 (2.2) | 0.0501 (0.4) | 0.0249 (0.95) | 0.026 (1.8) | 0.238 (3.2) | 0.0708 (0.74) | 0.0335 (1.5) | 0.0271 (3.2) | 0.237 (3.2) | 0.074 (0.77) | 0.0457 (2.1) | 0.0386 (3.7) | 0.306 (2.9) | 0.0704 (0.42) | 0.037 (1.4) | 0.035 (2.3) | 0.264 (3.4) | 0.109 (0.68) | 0.0867 (3.5) | 0.036 (3.2) | 0.297 (2.8) | 0.115 (0.72) | 0.0928 (3.8) | 0.0461 (3.6) | 4.65 (5.9) | 2.4 (5.3) | 2.08 (4) | 2.07 (17) | 4.32 (6) | 2.34 (5.7) | 2.53 (4.2) | 1.99 (18) | 4.22 (5.8) | 2.3 (4.6) | 2.62 (4.8) | 2.38 (27) | 0.22 (2.1) | 0.0736 (0.44) | 0.0565 (1.7) | 0.146 (6.1) | 0.218 (2.1) | 0.0671 (0.4) | 0.0646 (2) | 0.148 (8) | 0.217 (2.7) | 0.0711 (0.43) | 0.0699 (2.2) | 0.151 (7.8) | 3.81 (23) | 3.8 (23) | 3.8 (21) | 3.8 (20) | 3.8 (23) | 3.8 (23) | 3.8 (22) | 3.8 (22) | 3.81 (23) | 3.8 (23) | 3.8 (23) | 3.8 (23) |
| boost::boyer_moore | 2.3 (13) | 1.14 (6.5) | 1.24 (46) | 0.694 (52) | 2.57 (7.6) | 1.5 (7) | 0.926 (38) | 1.02 (1.1e+02) | 2.2 (7.8) | 1.28 (5.6) | 1.38 (57) | 0.858 (73) | 0.977 (9.6) | 0.277 (1.7) | 0.143 (5.6) | 0.126 (9.7) | 1.03 (13) | 0.31 (1.9) | 0.157 (6.9) | 0.144 (18) | 1.02 (7.7) | 0.319 (2) | 0.17 (7.5) | 0.144 (14) | 0.893 (9) | 0.229 (1.8) | 0.0655 (2.5) | 0.0417 (2.9) | 0.899 (12) | 0.23 (2.4) | 0.0636 (2.8) | 0.0377 (4.4) | 0.9 (12) | 0.231 (2.4) | 0.0639 (2.9) | 0.0356 (3.5) | 1.22 (12) | 0.323 (1.9) | 0.156 (5.9) | 0.104 (6.9) | 1.1 (14) | 0.451 (2.8) | 0.193 (7.9) | 0.131 (12) | 1.14 (11) | 0.389 (2.4) | 0.187 (7.7) | 0.134 (10) | 1.26 (1.6) | 1.37 (3) | 0.934 (1.8) | 0.832 (6.8) | 1.14 (1.6) | 0.978 (2.4) | 0.895 (1.5) | 0.81 (7.4) | 1.19 (1.6) | 0.973 (1.9) | 0.92 (1.7) | 0.879 (9.9) | 0.876 (8.4) | 0.28 (1.7) | 0.17 (5) | 0.192 (8) | 0.875 (8.5) | 0.263 (1.6) | 0.152 (4.7) | 0.188 (10) | 0.873 (11) | 0.274 (1.6) | 0.17 (5.4) | 0.195 (10) | 0.812 (4.9) | 0.813 (4.8) | 0.814 (4.6) | 0.82 (4.3) | 0.814 (4.9) | 0.815 (4.9) | 0.815 (4.8) | 0.816 (4.8) | 0.816 (4.9) | 0.816 (4.9) | 0.816 (4.9) | 0.816 (4.9) |
| boost::boyer_moore_horspool | 1.65 (9.6) | 1.13 (6.4) | 1.39 (51) | 1.19 (89) | 1.88 (5.6) | 1.33 (6.2) | 1.39 (57) | 1.38 (1.4e+02) | 1.79 (6.3) | 1.26 (5.5) | 1.52 (63) | 1.13 (97) | 0.749 (7.3) | 0.223 (1.3) | 0.116 (4.5) | 0.102 (7.9) | 0.777 (9.5) | 0.238 (1.5) | 0.119 (5.2) | 0.111 (14) | 0.776 (5.8) | 0.24 (1.5) | 0.128 (5.7) | 0.111 (11) | 0.684 (6.9) | 0.176 (1.4) | 0.0496 (1.9) | 0.0327 (2.3) | 0.689 (9.2) | 0.177 (1.8) | 0.0488 (2.1) | 0.0336 (4) | 0.69 (9.2) | 0.177 (1.8) | 0.049 (2.2) | 0.0312 (3) | 0.853 (8.2) | 0.282 (1.7) | 0.143 (5.4) | 0.0886 (5.9) | 0.848 (11) | 0.331 (2.1) | 0.149 (6.1) | 0.117 (10) | 0.839 (8) | 0.312 (2) | 0.165 (6.8) | 0.0958 (7.4) | 1.28 (1.6) | 1.76 (3.9) | 2.17 (4.2) | 2.35 (19) | 1.46 (2) | 1.8 (4.4) | 2.18 (3.6) | 2.44 (22) | 1.33 (1.8) | 1.78 (3.6) | 2.18 (4) | 2.77 (31) | 0.711 (6.8) | 0.224 (1.3) | 0.143 (4.2) | 0.175 (7.3) | 0.723 (7) | 0.219 (1.3) | 0.128 (4) | 0.182 (9.9) | 0.725 (8.9) | 0.225 (1.4) | 0.144 (4.6) | 0.172 (8.9) | 2.72 (16) | 2.71 (16) | 2.72 (15) | 2.71 (14) | 2.72 (16) | 2.72 (16) | 2.72 (16) |  | 2.72 (16) |  |  |  |
| boost::knuth_morris_pratt | 3.63 (21) | 3.88 (22) | 3.87 (1.4e+02) | 3.95 (2.9e+02) | 3.97 (12) | 3.95 (18) | 3.8 (1.6e+02) | 3.86 (4e+02) | 3.87 (14) | 3.94 (17) | 3.88 (1.6e+02) | 3.79 (3.2e+02) | 2.3 (23) | 2.32 (14) | 2.3 (89) | 2.31 (1.8e+02) | 2.31 (28) | 2.48 (16) | 2.31 (1e+02) | 2.31 (2.9e+02) | 2.31 (17) | 2.31 (14) | 2.34 (1e+02) | 2.36 (2.2e+02) | 2.12 (21) | 2.12 (17) | 2.13 (81) | 2.12 (1.5e+02) | 2.12 (28) | 2.43 (25) | 2.12 (93) | 2.44 (2.9e+02) | 2.13 (28) | 2.13 (22) | 2.14 (97) | 2.13 (2.1e+02) | 2.58 (25) | 2.6 (16) | 2.44 (92) | 2.61 (1.7e+02) | 2.44 (31) | 2.3 (14) | 2.46 (1e+02) | 2.44 (2.2e+02) | 2.62 (25) | 2.7 (17) | 2.66 (1.1e+02) | 2.67 (2.1e+02) | 1.56 (2) | 1.51 (3.3) | 1.03 (2) | 0.774 (6.3) | 1.46 (2) | 1.47 (3.6) | 0.955 (1.6) | 0.691 (6.3) | 1.41 (2) | 1.51 (3) | 1.07 (1.9) | 0.763 (8.6) | 2.12 (20) | 2.12 (13) | 2.13 (63) | 2.19 (91) | 2.12 (21) | 2.44 (15) | 2.13 (66) | 2.19 (1.2e+02) | 2.15 (26) | 2.13 (13) | 2.18 (70) | 2.18 (1.1e+02) | 2.58 (15) | 2.58 (15) | 2.66 (15) | 2.58 (13) | 2.58 (15) | 2.58 (15) | 2.59 (15) | 2.58 (15) | 2.59 (16) | 2.58 (16) | 2.6 (16) | 2.59 (15) |

**multi** (noise A/A at most 4%)

| | sigma4 k=1, n = 1000000 | sigma4 k=8, n = 1000000 | sigma4 k=32, n = 1000000 | sigma4 k=64, n = 1000000 | sigma4 k=256, n = 1000000 | sigma4 k=1024, n = 1000000 | sigma4 k=1, n = 10000000 | sigma4 k=8, n = 10000000 | sigma4 k=32, n = 10000000 | sigma4 k=64, n = 10000000 | sigma4 k=256, n = 10000000 | sigma4 k=1024, n = 10000000 | sigma26 k=1, n = 1000000 | sigma26 k=8, n = 1000000 | sigma26 k=32, n = 1000000 | sigma26 k=64, n = 1000000 | sigma26 k=256, n = 1000000 | sigma26 k=1024, n = 1000000 | sigma26 k=1, n = 10000000 | sigma26 k=8, n = 10000000 | sigma26 k=32, n = 10000000 | sigma26 k=64, n = 10000000 | sigma26 k=256, n = 10000000 | sigma26 k=1024, n = 10000000 | sigma256 k=1, n = 1000000 | sigma256 k=8, n = 1000000 | sigma256 k=32, n = 1000000 | sigma256 k=64, n = 1000000 | sigma256 k=256, n = 1000000 | sigma256 k=1024, n = 1000000 | sigma256 k=1, n = 10000000 | sigma256 k=8, n = 10000000 | sigma256 k=32, n = 10000000 | sigma256 k=64, n = 10000000 | sigma256 k=256, n = 10000000 | sigma256 k=1024, n = 10000000 | english k=1, n = 1000000 | english k=8, n = 1000000 | english k=32, n = 1000000 | english k=64, n = 1000000 | english k=256, n = 1000000 | english k=1024, n = 1000000 | english k=1, n = 10000000 | english k=8, n = 10000000 | english k=32, n = 10000000 | english k=64, n = 10000000 | english k=256, n = 10000000 | english k=1024, n = 10000000 | fibonacci k=1, n = 1000000 | fibonacci k=8, n = 1000000 | fibonacci k=32, n = 1000000 | fibonacci k=64, n = 1000000 | fibonacci k=256, n = 1000000 | fibonacci k=1024, n = 1000000 | fibonacci k=1, n = 10000000 | fibonacci k=8, n = 10000000 | fibonacci k=32, n = 10000000 | fibonacci k=64, n = 10000000 | fibonacci k=256, n = 10000000 | fibonacci k=1024, n = 10000000 | repeats k=1, n = 1000000 | repeats k=8, n = 1000000 | repeats k=32, n = 1000000 | repeats k=64, n = 1000000 | repeats k=256, n = 1000000 | repeats k=1024, n = 1000000 | repeats k=1, n = 10000000 | repeats k=8, n = 10000000 | repeats k=32, n = 10000000 | repeats k=64, n = 10000000 | repeats k=256, n = 10000000 | repeats k=1024, n = 10000000 | one-byte k=1, n = 1000000 | one-byte k=8, n = 1000000 | one-byte k=32, n = 1000000 | one-byte k=64, n = 1000000 | one-byte k=256, n = 1000000 | one-byte k=1024, n = 1000000 | one-byte k=1, n = 10000000 | one-byte k=8, n = 10000000 | one-byte k=32, n = 10000000 | one-byte k=64, n = 10000000 | one-byte k=256, n = 10000000 | one-byte k=1024, n = 10000000 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| ADS::MultiSearcher | 0.17 | 0.177 | 1.42 | 4.08 | 4.73 | 8.68 | 0.226 | 0.179 | 2.24 | 4.2 | 5.25 | 8.62 | 0.159 | 0.0939 | 0.155 | 0.251 | 0.515 | 0.668 | 0.159 | 0.104 | 0.155 | 0.265 | 0.512 | 0.679 | 0.0751 | 0.0853 | 0.104 | 0.135 | 0.259 | 0.284 | 0.167 | 0.0856 | 0.104 | 0.136 | 0.257 | 0.279 | 0.159 | 0.106 | 0.369 | 0.638 | 0.62 | 2.13 | 0.167 | 0.224 | 0.339 | 0.418 | 0.798 | 2.23 | 0.514 | 3.02 | 2.45 | 3.09 | 7.44 | 10.7 | 0.35 | 2.72 | 2.48 | 3.57 | 7.7 | 10.8 | 0.166 | 0.123 | 0.358 | 0.74 | 1.45 | 4.18 | 0.167 | 0.123 | 0.366 | 0.768 | 1.47 | 4.25 | 2.69 | 7.22 | 10.8 | 10.8 | 10.8 | 10.8 | 2.69 | 7.22 | 10.7 | 10.8 | 10.8 | 10.8 |
| ADS::AhoCorasick | 1.94 (11) | 2.01 (11) | 3.07 (2.2) | 4.14 (1) | 5.75 (1.2) | 8.52 (0.98) | 1.94 (8.6) | 1.99 (11) | 3.31 (1.5) | 4.19 (1) | 5.9 (1.1) | 8.53 (0.99) | 1.93 (12) | 1.93 (21) | 2.16 (14) | 2.75 (11) | 4.3 (8.3) | 6.79 (10) | 1.95 (12) | 1.95 (19) | 2.11 (14) | 2.67 (10) | 4.29 (8.4) | 6.79 (10) | 1.94 (26) | 1.94 (23) | 2.06 (20) | 2.4 (18) | 4.66 (18) | 6.8 (24) | 1.95 (12) | 1.95 (23) | 2.08 (20) | 2.42 (18) | 4.66 (18) | 6.76 (24) | 1.92 (12) | 1.95 (18) | 2.18 (5.9) | 2.45 (3.8) | 4.26 (6.9) | 6.25 (2.9) | 1.95 (12) | 1.95 (8.7) | 2.1 (6.2) | 2.45 (5.9) | 4.41 (5.5) | 6.15 (2.8) | 2.02 (3.9) | 2.1 (0.7) | 2.45 (1) | 3.09 (1) | 7.47 (1) | 10.7 (1) | 2 (5.7) | 2.11 (0.78) | 2.49 (1) | 3.7 (1) | 7.98 (1) | 10.7 (0.99) | 1.96 (12) | 2.04 (17) | 2.75 (7.7) | 3.92 (5.3) | 5.61 (3.9) | 6.01 (1.4) | 1.96 (12) | 2.04 (17) | 2.86 (7.8) | 3.98 (5.2) | 5.54 (3.8) | 5.93 (1.4) | 2.5 (0.93) | 7.23 (1) | 10.8 (1) | 10.7 (1) | 10.7 (0.99) | 10.7 (0.99) | 2.5 (0.93) | 7.22 (1) | 10.8 (1) | 10.7 (1) | 10.8 (1) | 10.8 (1) |
| std::string_view::find | 1.39 (8.2) | 11.4 (65) | 45.8 (32) | 91.5 (22) |  |  | 1.4 (6.2) | 11.4 (64) | 45.8 (20) | 87.2 (21) |  |  | 0.353 (2.2) | 3.08 (33) | 12.3 (79) | 24.6 (98) |  |  | 0.383 (2.4) | 3.1 (30) | 12.4 (80) | 24.6 (93) |  |  | 0.0339 (0.45) | 0.612 (7.2) | 2.48 (24) | 5.01 (37) |  |  | 0.0768 (0.46) | 0.626 (7.3) | 2.51 (24) | 5.02 (37) |  |  | 1.07 (6.8) | 2.18 (21) | 13.1 (35) | 20.9 (33) |  |  | 0.389 (2.3) | 2.71 (12) | 13 (38) | 26.4 (63) |  |  | 2.23 (4.3) | 23.6 (7.8) | 92.1 (38) | 185 (60) |  |  | 3.47 (9.9) | 21 (7.7) | 92.1 (37) | 187 (52) |  |  | 0.255 (1.5) | 1.74 (14) | 7.71 (22) | 14.9 (20) |  |  | 0.268 (1.6) | 1.73 (14) | 7.8 (21) | 14.9 (19) |  |  | 5.73 (2.1) | 45.8 (6.3) | 183 (17) | 366 (34) |  |  | 5.72 (2.1) | 43.7 (6) | 175 (16) | 349 (32) |  |  |

**suffix array** (noise A/A at most 9%)

| | sigma4, n = 100000 | sigma4, n = 1000000 | sigma4, n = 10000000 | sigma26, n = 100000 | sigma26, n = 1000000 | sigma26, n = 10000000 | sigma256, n = 100000 | sigma256, n = 1000000 | sigma256, n = 10000000 | english, n = 100000 | english, n = 1000000 | english, n = 10000000 | fibonacci, n = 100000 | fibonacci, n = 1000000 | fibonacci, n = 10000000 | repeats, n = 100000 | repeats, n = 1000000 | repeats, n = 10000000 | one-byte, n = 100000 | one-byte, n = 1000000 | one-byte, n = 10000000 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| ADS::suffixArray | 8.55 | 9.04 | 12 | 8.19 | 9.75 | 12.9 | 7.86 | 8.01 | 10.9 | 16.1 | 15.8 | 19.8 | 15.4 | 15.9 | 18.7 | 13 | 13 | 16.4 | 0.623 | 0.648 | 2.59 |
| ADS::suffixArraySais | 58.6 (6.9) | 68.6 (7.6) |  | 46.3 (5.7) | 67.3 (6.9) |  | 45.7 (5.8) | 69.2 (8.6) |  | 46.3 (2.9) | 66.8 (4.2) |  | 32.8 (2.1) | 48.6 (3) |  | 30.1 (2.3) | 35.3 (2.7) |  | 11.8 (19) | 12 (19) |  |
| libsais | 14 (1.6) | 14.4 (1.6) | 18.2 (1.5) | 10.6 (1.3) | 17.2 (1.8) | 22.4 (1.7) | 8.61 (1.1) | 9.6 (1.2) | 14.6 (1.3) | 16.7 (1) | 14.1 (0.89) | 18 (0.91) | 13.2 (0.86) | 14.1 (0.88) | 16.8 (0.9) | 12.5 (0.96) | 12.6 (0.97) | 15.9 (0.97) | 7.13 (11) | 6.35 (9.8) | 8.32 (3.2) |
| divsufsort | 38.7 (4.5) | 44.5 (4.9) | 55.4 (4.6) | 26.5 (3.2) | 36.1 (3.7) | 54.4 (4.2) | 18.1 (2.3) | 21 (2.6) | 31.9 (2.9) | 30.1 (1.9) | 37 (2.3) | 50 (2.5) | 32.7 (2.1) | 40.1 (2.5) | 54.2 (2.9) | 11.5 (0.89) | 20.7 (1.6) | 33.2 (2) | 1.97 (3.2) | 1.85 (2.9) | 3.78 (1.5) |

**lcp** (noise A/A at most 3%)

| | sigma4, n = 100000 | sigma4, n = 1000000 | sigma4, n = 10000000 | sigma26, n = 100000 | sigma26, n = 1000000 | sigma26, n = 10000000 | sigma256, n = 100000 | sigma256, n = 1000000 | sigma256, n = 10000000 | english, n = 100000 | english, n = 1000000 | english, n = 10000000 | fibonacci, n = 100000 | fibonacci, n = 1000000 | fibonacci, n = 10000000 | repeats, n = 100000 | repeats, n = 1000000 | repeats, n = 10000000 | one-byte, n = 100000 | one-byte, n = 1000000 | one-byte, n = 10000000 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| ADS::lcpArrayPhi | 10.5 | 12.4 | 15.1 | 4.82 | 7.37 | 13.3 | 6.24 | 4.39 | 12.2 | 7.43 | 8.02 | 14.5 | 3.03 | 3.29 | 12.4 | 2.98 | 3.25 | 11.8 | 2.74 | 2.49 | 6.32 |
| ADS::lcpArray (Kasai) | 19.2 (1.8) | 25.9 (2.1) |  | 9.79 (2) | 18 (2.4) |  | 12.1 (1.9) | 14.5 (3.3) |  | 14.1 (1.9) | 19.3 (2.4) |  | 4.4 (1.5) | 7.6 (2.3) |  | 4.53 (1.5) | 7.26 (2.2) |  | 3.1 (1.1) | 3.15 (1.3) |  |
| libsais plcp+lcp | 8.09 (0.77) | 9.28 (0.75) | 17.8 (1.2) | 5.3 (1.1) | 7.8 (1.1) | 15.8 (1.2) | 6.77 (1.1) | 4.6 (1) | 14.6 (1.2) | 7.96 (1.1) | 8.51 (1.1) | 17.1 (1.2) | 3.17 (1) | 3.7 (1.1) | 12.8 (1) | 3.13 (1.1) | 3.69 (1.1) | 12.2 (1) | 2.85 (1) | 2.8 (1.1) | 6.44 (1) |

**lce** (noise A/A at most 5%)

| | sigma4 random, n = 100000 | sigma4 near, n = 100000 | sigma4 random, n = 1000000 | sigma4 near, n = 1000000 | sigma4 random, n = 10000000 | sigma4 near, n = 10000000 | sigma26 random, n = 100000 | sigma26 near, n = 100000 | sigma26 random, n = 1000000 | sigma26 near, n = 1000000 | sigma26 random, n = 10000000 | sigma26 near, n = 10000000 | sigma256 random, n = 100000 | sigma256 near, n = 100000 | sigma256 random, n = 1000000 | sigma256 near, n = 1000000 | sigma256 random, n = 10000000 | sigma256 near, n = 10000000 | english random, n = 100000 | english near, n = 100000 | english random, n = 1000000 | english near, n = 1000000 | english random, n = 10000000 | english near, n = 10000000 | fibonacci random, n = 100000 | fibonacci near, n = 100000 | fibonacci random, n = 1000000 | fibonacci near, n = 1000000 | fibonacci random, n = 10000000 | fibonacci near, n = 10000000 | repeats random, n = 100000 | repeats near, n = 100000 | repeats random, n = 1000000 | repeats near, n = 1000000 | repeats random, n = 10000000 | repeats near, n = 10000000 | one-byte random, n = 100000 | one-byte near, n = 100000 | one-byte random, n = 1000000 | one-byte near, n = 1000000 | one-byte random, n = 10000000 | one-byte near, n = 10000000 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| ADS::LceIndex | 1.61 | 1.62 | 2.19 | 2.2 | 3.26 | 3.26 | 1.62 | 1.62 | 2.19 | 2.19 | 3.25 | 3.25 | 1.62 | 1.62 | 2.24 | 2.24 | 3.26 | 3.27 | 1.61 | 1.62 | 2.22 | 2.22 | 3.25 | 3.26 | 2.79 | 10.3 | 4.03 | 14.5 | 8.01 | 63.6 | 1.65 | 10.4 | 2.31 | 14.8 | 3.54 | 63.5 | 21.1 | 10.1 | 33.8 | 14.1 | 140 | 60.3 |
| ADS::SuffixArray::lce | 31.9 (20) | 29.7 (18) | 91.4 (42) | 102 (46) |  |  | 32.9 (20) | 27.4 (17) | 92.7 (42) | 91.1 (42) |  |  | 32.8 (20) | 23.2 (14) | 89.5 (40) | 92.8 (41) |  |  | 32.5 (20) | 28 (17) | 91.1 (41) | 97.7 (44) |  |  | 31.5 (11) | 29.4 (2.8) | 92.8 (23) | 103 (7.1) |  |  | 32.1 (19) | 24.2 (2.3) | 75.1 (33) | 77.9 (5.2) |  |  | 35.8 (1.7) | 19 (1.9) | 128 (3.8) | 55 (3.9) |  |  |
| direct comparison | 1.73 (1.1) | 2.66 (1.6) | 2.53 (1.2) | 5.82 (2.6) | 3.57 (1.1) | 4.59 (1.4) | 1.73 (1.1) | 1.66 (1) | 2.52 (1.2) | 2.44 (1.1) | 3.6 (1.1) | 3.56 (1.1) | 1.72 (1.1) | 1.67 (1) | 2.53 (1.1) | 2.45 (1.1) | 3.54 (1.1) | 3.55 (1.1) | 1.72 (1.1) | 2.67 (1.6) | 2.52 (1.1) | 4.69 (2.1) | 3.57 (1.1) | 7.73 (2.4) | 1.97 (0.71) | 514 (50) | 3.01 (0.75) | 5.21e+03 (3.6e+02) | 4.02 (0.5) | 5.3e+04 (8.3e+02) | 1.82 (1.1) | 304 (29) | 2.88 (1.2) | 420 (28) | 6.92 (2) | 521 (8.2) | 1.37e+03 (65) | 2.02e+03 (2e+02) | 1.41e+04 (4.2e+02) | 2.09e+04 (1.5e+03) | 1.44e+05 (1e+03) | 2.08e+05 (3.5e+03) |
| sdsl rmq_succinct_sct | 796 (4.9e+02) | 90.5 (56) | 1.04e+03 (4.8e+02) | 119 (54) | 1.22e+03 (3.7e+02) | 233 (71) | 755 (4.7e+02) | 87.2 (54) | 984 (4.5e+02) | 112 (51) | 1.22e+03 (3.8e+02) | 223 (69) | 593 (3.7e+02) | 95.9 (59) | 901 (4e+02) | 107 (48) | 1.26e+03 (3.9e+02) | 235 (72) | 860 (5.3e+02) | 93.7 (58) | 1.04e+03 (4.7e+02) | 123 (55) | 1.3e+03 (4e+02) | 237 (73) | 742 (2.7e+02) | 83.4 (8.1) | 934 (2.3e+02) | 109 (7.5) | 1.16e+03 (1.5e+02) | 226 (3.6) | 748 (4.5e+02) | 84 (8.1) | 1.05e+03 (4.5e+02) | 180 (12) | 1.47e+03 (4.1e+02) | 453 (7.1) | 346 (16) | 298 (30) | 414 (12) | 364 (26) | 588 (4.2) | 516 (8.6) |

**edit distance** (noise A/A at most 3%)

| | sigma4 1%, n = 100 | sigma4 1%, n = 1000 | sigma4 1%, n = 10000 | sigma4 1%, n = 100000 | sigma4 10%, n = 100 | sigma4 10%, n = 1000 | sigma4 10%, n = 10000 | sigma4 10%, n = 100000 | sigma4 unrelated, n = 100 | sigma4 unrelated, n = 1000 | sigma4 unrelated, n = 10000 | sigma4 unrelated, n = 100000 | sigma26 1%, n = 100 | sigma26 1%, n = 1000 | sigma26 1%, n = 10000 | sigma26 1%, n = 100000 | sigma26 10%, n = 100 | sigma26 10%, n = 1000 | sigma26 10%, n = 10000 | sigma26 10%, n = 100000 | sigma26 unrelated, n = 100 | sigma26 unrelated, n = 1000 | sigma26 unrelated, n = 10000 | sigma26 unrelated, n = 100000 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| ADS::levenshtein | 0.471 | 0.458 | 2.31 | 20.7 | 6.41 | 18.9 | 118 | 571 | 7.86 | 41.5 | 304 | 2.94e+03 | 0.497 | 0.523 | 2.62 | 24.2 | 6.6 | 23 | 104 | 644 | 7.82 | 41.6 | 304 | 2.94e+03 |
| ADS::editDistance | 99.3 (2.1e+02) | 989 (2.2e+03) |  |  | 99.5 (16) | 989 (52) |  |  | 99.4 (13) | 989 (24) |  |  | 99.3 (2e+02) | 989 (1.9e+03) |  |  | 99.4 (15) | 989 (43) |  |  | 99.3 (13) | 989 (24) |  |  |
| edlib | 32.6 (69) | 18.2 (40) | 27.9 (12) | 63 (3) | 19.9 (3.1) | 29.3 (1.6) | 65.9 (0.56) | 854 (1.5) | 19.5 (2.5) | 83.5 (2) | 427 (1.4) | 3.03e+03 (1) | 39.4 (79) | 33.4 (64) | 41.2 (16) | 72.9 (3) | 39.7 (6) | 43.1 (1.9) | 75.5 (0.73) | 812 (1.3) | 52.3 (6.7) | 81.2 (2) | 607 (2) | 4.66e+03 (1.6) |
| rapidfuzz | 0.687 (1.5) | 28 (61) | 288 (1.2e+02) | 2.97e+03 (1.4e+02) | 9.68 (1.5) | 38.6 (2) | 306 (2.6) | 2.99e+03 (5.2) | 12.4 (1.6) | 40.6 (0.98) | 316 (1) | 3.09e+03 (1.1) | 0.714 (1.4) | 28.7 (55) | 288 (1.1e+02) | 2.97e+03 (1.2e+02) | 9.96 (1.5) | 38.4 (1.7) | 305 (2.9) | 2.98e+03 (4.6) | 12.5 (1.6) | 41.8 (1) | 299 (0.98) | 2.91e+03 (0.99) |

**approximate search** (noise A/A at most 1%)

| | sigma4 m=16, n = 100000 | sigma4 m=64, n = 100000 | sigma4 m=256, n = 100000 | sigma4 m=16, n = 1000000 | sigma4 m=64, n = 1000000 | sigma4 m=256, n = 1000000 |
|---|---|---|---|---|---|---|
| ADS::approximateMatches | 4.29 | 3.54 | 6.79 | 4.3 | 3.55 | 7.34 |
| edlib | 21.3 (5) | 6.32 (1.8) | 9.36 (1.4) | 9.72 (2.3) | 6.32 (1.8) | 7.85 (1.1) |
| ADS::stringMatchingSingleRow | 17.2 (4) | 64.1 (18) |  |  |  |  |

**lcs** (noise A/A at most 4%)

| | sigma4 1%, n = 100 | sigma4 1%, n = 1000 | sigma4 1%, n = 10000 | sigma4 1%, n = 100000 | sigma4 10%, n = 100 | sigma4 10%, n = 1000 | sigma4 10%, n = 10000 | sigma4 10%, n = 100000 | sigma4 unrelated, n = 100 | sigma4 unrelated, n = 1000 | sigma4 unrelated, n = 10000 | sigma4 unrelated, n = 100000 | sigma26 1%, n = 100 | sigma26 1%, n = 1000 | sigma26 1%, n = 10000 | sigma26 1%, n = 100000 | sigma26 10%, n = 100 | sigma26 10%, n = 1000 | sigma26 10%, n = 10000 | sigma26 10%, n = 100000 | sigma26 unrelated, n = 100 | sigma26 unrelated, n = 1000 | sigma26 unrelated, n = 10000 | sigma26 unrelated, n = 100000 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| ADS::lcsLength | 0.51 | 13 | 161 | 1.7e+03 | 2.13 | 18.1 | 170 | 1.7e+03 | 2.35 | 18.8 | 170 | 1.7e+03 | 0.531 | 13.4 | 161 | 1.7e+03 | 2.15 | 18.4 | 170 | 1.73e+03 | 2.28 | 18.8 | 171 | 1.71e+03 |
| rapidfuzz | 0.745 (1.5) | 15.1 (1.2) | 209 (1.3) | 2.22e+03 (1.3) | 2.46 (1.2) | 21.5 (1.2) | 221 (1.3) | 2.23e+03 (1.3) | 2.78 (1.2) | 22.1 (1.2) | 222 (1.3) | 2.23e+03 (1.3) | 0.775 (1.5) | 15.6 (1.2) | 211 (1.3) | 2.22e+03 (1.3) | 2.45 (1.1) | 21.6 (1.2) | 221 (1.3) | 2.23e+03 (1.3) | 2.68 (1.2) | 22 (1.2) | 223 (1.3) | 2.23e+03 (1.3) |
| ADS::lcsTable | 134 (2.6e+02) | 2.79e+03 (2.1e+02) |  |  | 136 (64) | 2.74e+03 (1.5e+02) |  |  | 138 (59) | 2.67e+03 (1.4e+02) |  |  | 228 (4.3e+02) | 3.99e+03 (3e+02) |  |  | 229 (1.1e+02) | 4.01e+03 (2.2e+02) |  |  | 241 (1.1e+02) | 3.94e+03 (2.1e+02) |  |  |

**gcd** (noise A/A at most 0%)

| | random, n = 100000 | fibonacci, n = 100000 | random, n = 1000000 | fibonacci, n = 1000000 |
|---|---|---|---|---|
| std::gcd | 140 | 34.1 | 140 | 34.2 |
| boost::integer::gcd | 70.7 (0.5) | 56.6 (1.7) | 70.8 (0.5) | 56.7 (1.7) |
| ADS::gcd | 114 (0.81) | 184 (5.4) | 115 (0.82) | 184 (5.4) |
| ADS::binaryGcd | 67.2 (0.48) | 49.1 (1.4) | 67.2 (0.48) | 49.1 (1.4) |

**powmod** (noise A/A at most 0%)

| | odd63, n = 10000 | odd32, n = 10000 | mersenne61, n = 10000 | odd63, n = 100000 | odd32, n = 100000 | mersenne61, n = 100000 |
|---|---|---|---|---|---|---|
| boost::multiprecision::powm | 467 | 390 | 467 | 468 | 390 | 467 |
| GMP mpz_powm | 411 (0.88) | 410 (1.1) | 407 (0.87) | 407 (0.87) | 407 (1) | 406 (0.87) |
| hurchalla MontgomeryForm | 241 (0.52) | 240 (0.62) | 239 (0.51) | 241 (0.52) | 240 (0.62) | 239 (0.51) |
| ADS::powMod | 278 (0.6) | 274 (0.7) | 256 (0.55) | 278 (0.59) | 274 (0.7) | 256 (0.55) |

**isprime** (noise A/A at most 0%)

| | random64, n = 10000 | primes64, n = 10000 | random32, n = 10000 | random64, n = 100000 | primes64, n = 100000 | random32, n = 100000 |
|---|---|---|---|---|---|---|
| boost::multiprecision::miller_rabin_test | 687 | 1.29e+04 | 479 | 673 | 1.28e+04 | 479 |
| GMP mpz_probab_prime_p | 324 (0.47) | 3.98e+03 (0.31) | 256 (0.53) | 311 (0.46) | 3.74e+03 (0.29) | 246 (0.51) |
| hurchalla::is_prime | 113 (0.16) | 776 (0.06) | 57.2 (0.12) | 114 (0.17) | 767 (0.06) | 58 (0.12) |
| ADS::isPrime | 123 (0.18) | 830 (0.064) | 63.5 (0.13) | 126 (0.19) | 817 (0.064) | 61.6 (0.13) |

**factorize** (noise A/A at most 0%)

| | random64, n = 1000 | semiprime64, n = 1000 | random64, n = 10000 | semiprime64, n = 10000 |
|---|---|---|---|---|
| hurchalla::factorize | 5.75e+03 | 4.69e+04 | 6.4e+03 | 4.6e+04 |
| ADS::factorize | 5.73e+03 (1) | 4.46e+04 (0.95) | 5.88e+03 (0.92) | 4.42e+04 (0.96) |

**generators** (noise A/A at most 0%)

| | words, n = 100000 | words, n = 1000000 |
|---|---|---|
| std::mt19937_64 | 2.03 | 2.04 |
| std::minstd_rand | 3.78 (1.9) | 3.8 (1.9) |
| boost::random::mt19937_64 | 1.3 (0.64) | 1.31 (0.64) |
| boost::random::taus88 | 1.62 (0.8) | 1.63 (0.8) |
| pcg64 | 1.82 (0.9) | 1.83 (0.9) |
| pcg32 | 1.08 (0.53) | 1.09 (0.53) |
| ADS::LinearCongruential mmix | 1.08 (0.53) | 1.09 (0.53) |
| ADS::Xoshiro256 | 0.946 (0.47) | 0.905 (0.44) |
| ADS::Xoshiro256StarStar | 0.879 (0.43) | 0.878 (0.43) |
| ADS::WyRand | 0.703 (0.35) | 0.703 (0.34) |
| ADS::Philox4x32 | 6.41 (3.2) | 6.39 (3.1) |
| ADS::Philox4x64 | 4.97 (2.4) | 4.98 (2.4) |

**bounded** (noise A/A at most 0%)

| | below2^32, n = 100000 | below2^32, n = 1000000 |
|---|---|---|
| std::uniform_int_distribution | 2.16 | 2.17 |
| boost::random::uniform_int_distribution | 3.85 (1.8) | 3.88 (1.8) |
| ADS::uniformBelow | 2.16 (1) | 2.17 (1) |

**shuffle** (noise A/A at most 2%)

| | uint32, n = 100000 | uint32, n = 1000000 |
|---|---|---|
| std::shuffle | 1.65 | 2.2 |
| std::shuffle mt19937_64 | 2.76 (1.7) | 2.3 (1) |
| ADS::shuffle | 1.64 (0.99) | 2.39 (1.1) |
| ADS::shuffleFast | 1.4 (0.85) | 2.02 (0.92) |

**normal** (noise A/A at most 0%)

| | sum, n = 100000 | sum, n = 1000000 |
|---|---|---|
| std::normal_distribution | 7.85 | 8.42 |
| boost::random::normal_distribution | 3.37 (0.43) | 3.6 (0.43) |
| ADS::normalZiggurat | 1.58 (0.2) | 1.75 (0.21) |

**exponential** (noise A/A at most 5%)

| | sum, n = 100000 | sum, n = 1000000 |
|---|---|---|
| std::exponential_distribution | 5.38 | 5.46 |
| boost::random::exponential_distribution | 3.25 (0.6) | 3.29 (0.6) |
| ADS::exponentialZiggurat | 1.81 (0.34) | 2.07 (0.38) |

**discrete** (noise A/A at most 1%)

| | k=100, n = 100000 | k=100000, n = 100000 | k=100, n = 1000000 | k=100000, n = 1000000 |
|---|---|---|---|---|
| std::discrete_distribution | 33.9 | 102 | 33.7 | 103 |
| boost::random::discrete_distribution | 10.2 (0.3) | 12.3 (0.12) | 10.6 (0.32) | 13 (0.13) |
| ADS::AliasTable | 4.38 (0.13) | 5.85 (0.057) | 4.72 (0.14) | 6.09 (0.059) |

**sampling** (noise A/A at most 0%)

| | 1000, n = 1000000 | 1000, n = 10000000 | positions of 1e8, n = 1000 | positions of 1e8, n = 100000 | positions of 1e8, n = 1000000 |
|---|---|---|---|---|---|
| std::sample forward | 1.3 | 1.29 |  |  |  |
| std::sample input | 2.21 (1.7) | 2.19 (1.7) |  |  |  |
| ADS::reservoirSampling | 2.21 (1.7) | 2.19 (1.7) |  |  |  |
| ADS::sampleBySkips | 0.0218 (0.017) | 0.0022 (0.0017) | 21.6 | 33 | 34.1 |
| ADS::reservoirSampleL | 0.233 (0.18) | 0.0307 (0.024) |  |  |  |
| ADS::reservoirSampleL input | 1.33 (1) | 1.13 (0.88) |  |  |  |
| std::sample |  |  | 2.14e+05 | 2.2e+03 | 258 |
| ADS::sampleBySorting |  |  | 10.5 | 36 | 44 |
| ADS::sampleByDictionary |  |  | 69.9 | 98.5 | 149 |

**queue** (noise A/A at most 1%)

| | fill-drain, n = 100000 | steady, n = 100000 | fill-drain, n = 1000000 | steady, n = 1000000 |
|---|---|---|---|---|
| std::deque | 1.68 | 1.27 | 1.68 | 1.28 |
| boost::circular_buffer | 2.37 (1.4) | 0.816 (0.64) | 2.06 (1.2) | 0.823 (0.64) |
| boost::container::devector | 2.04 (1.2) | 1.44 (1.1) | 2.05 (1.2) | 1.43 (1.1) |
| ADS::ArrayQueue | 0.471 (0.28) | 0.706 (0.56) | 0.424 (0.25) | 0.815 (0.64) |
| ADS::LinkedQueue | 2.33 (1.4) | 2.03 (1.6) | 2.34 (1.4) | 2.08 (1.6) |
| ADS::Dequeue | 5 (3) | 3.56 (2.8) | 4.95 (2.9) | 3.55 (2.8) |
| ADS::RingDeque | 1.02 (0.61) | 0.811 (0.64) | 0.873 (0.52) | 0.815 (0.64) |

**deque** (noise A/A at most 0%)

| | mixed, n = 100000 | mixed, n = 1000000 |
|---|---|---|
| std::deque | 7 | 7 |
| boost::circular_buffer | 6.32 (0.9) | 6.36 (0.91) |
| boost::container::devector | 6.15 (0.88) | 6.19 (0.88) |
| ADS::Dequeue | 6.59 (0.94) | 6.59 (0.94) |
| ADS::RingDeque | 6.38 (0.91) | 6.4 (0.91) |

**stack** (noise A/A at most 2%)

| | push-pop, n = 100000 | push-pop, n = 1000000 |
|---|---|---|
| std::vector | 0.956 | 0.829 |
| std::deque | 1.69 (1.8) | 1.7 (2.1) |
| boost::container::devector | 2.01 (2.1) | 2.06 (2.5) |
| ADS::RingDeque | 1.04 (1.1) | 1 (1.2) |
| ADS::ArrayStack | 0.2 (0.21) | 0.203 (0.25) |
| ADS::MultiStack | 3.41 (3.6) | 3.47 (4.2) |

**hull** (noise A/A at most 1%)

| | square, n = 100000 | disk, n = 100000 | circle, n = 100000 | square, n = 1000000 | disk, n = 1000000 | circle, n = 1000000 |
|---|---|---|---|---|---|---|
| boost::geometry::convex_hull | 103 | 89.6 | 95 | 99.7 | 103 | 99.2 |
| CGAL::convex_hull_2 | 51.6 (0.5) | 49.7 (0.55) | 115 (1.2) | 72.2 (0.72) | 53.9 (0.53) | 118 (1.2) |
| CGAL::ch_graham_andrew | 88.4 (0.86) | 90 (1) | 97.6 (1) | 96.8 (0.97) | 104 (1) | 116 (1.2) |
| ADS::graham | 154 (1.5) | 155 (1.7) | 141 (1.5) | 182 (1.8) | 182 (1.8) | 158 (1.6) |
| ADS::convexHull | 8.62 (0.084) | 11.3 (0.13) | 34 (0.36) | 8.56 (0.086) | 11.6 (0.11) | 34.9 (0.35) |

**closest** (noise A/A at most 0%)

| | square, n = 100000 | lines, n = 100000 | strip, n = 100000 | square, n = 1000000 | lines, n = 1000000 | strip, n = 1000000 |
|---|---|---|---|---|---|---|
| ADS::closestPair | 179 | 154 | 179 | 250 | 178 | 237 |
| ADS::closestPairSweep | 13 (0.073) | 7.23 (0.047) | 57.6 (0.32) | 14.3 (0.057) | 6.25 (0.035) | 59.8 (0.25) |

**gemm** (noise A/A at most 0%)

| | double, n = 64 | double, n = 256 | double, n = 1024 | double, n = 2048 | double, n = 4096 |
|---|---|---|---|---|---|
| Eigen | 25.5 | 22.9 | 22.4 | 22.2 | 22.3 |
| OpenBLAS | 17.5 (0.68) | 18.4 (0.8) | 18.1 (0.81) | 18 (0.81) | 17.8 (0.8) |
| ADS::gemm | 17.4 (0.68) | 18.5 (0.81) | 18.1 (0.81) | 18 (0.81) | 17.8 (0.8) |
| ADS::multiplyNaive | 80.1 (3.1) | 64.8 (2.8) |  |  |  |
| ADS::strassen | 92 (3.6) | 106 (4.6) |  |  |  |
| ADS::multiplyStrassen |  |  |  |  | 16.8 (0.76) |
| ADS::gemm own | 57.4 (2.2) | 64.3 (2.8) | 75.4 (3.4) | 75.4 (3.4) | 77.2 (3.5) |
| ADS::multiplyStrassen own |  |  |  |  | 67.8 (3) |

**transpose** (noise A/A at most 1%)

| | double, n = 64 | double, n = 256 | double, n = 1024 | double, n = 2048 | double, n = 4096 |
|---|---|---|---|---|---|
| Eigen | 0.327 | 2.17 | 3.03 | 9.43 | 11.3 |
| ADS::transpose | 0.252 (0.77) | 0.747 (0.34) | 1.71 (0.56) | 5.4 (0.57) | 5.49 (0.49) |
| ADS::transpose (book) | 0.823 (2.5) | 3.62 (1.7) | 4.78 (1.6) | 5.69 (0.6) | 6.4 (0.57) |

**spmv** (noise A/A at most 6%)

| | random, n = 100000 | laplacian, n = 100000 | random, n = 1000000 | laplacian, n = 1000000 |
|---|---|---|---|---|
| Eigen | 0.768 | 0.553 | 1.41 | 0.788 |
| ADS::CsrMatrix | 0.713 (0.93) | 0.446 (0.81) | 1.37 (0.97) | 0.829 (1.1) |
| ADS::SellMatrix<8> | 0.725 (0.95) | 0.431 (0.78) | 1.45 (1) | 0.686 (0.87) |
| ADS::SellMatrix<4> | 0.725 (0.94) | 0.427 (0.77) | 1.49 (1.1) | 0.7 (0.89) |
| ADS::SparseMatrix | 1.51 (2) | 1.12 (2) |  |  |

**sptranspose** (noise A/A at most 2%)

| | random, n = 100000 | laplacian, n = 100000 | random, n = 1000000 | laplacian, n = 1000000 |
|---|---|---|---|---|
| Eigen | 3.94 | 2.56 | 18.4 | 6.05 |
| ADS::CsrMatrix | 5.54 (1.4) | 1.58 (0.62) | 18.4 (1) | 5.77 (0.95) |

**bfs** (noise A/A at most 4%)

| | gnm4, n = 100000 | grid, n = 99856 | geometric, n = 100000 | rmat, n = 100000 | gnm4, n = 1000000 | grid, n = 1000000 | geometric, n = 1000000 | rmat, n = 1000000 |
|---|---|---|---|---|---|---|---|---|
| std vector queue | 5.19 | 2.46 | 8.46 | 2.15 | 16.4 | 5.33 | 18.2 | 5.31 |
| Boost csr queue | 4.77 (0.92) | 2.48 (1) | 8.07 (0.95) | 2.08 (0.97) | 9.75 (0.59) | 3.71 (0.7) | 11 (0.6) | 3.76 (0.71) |
| ADS PackedGraph ArrayQueue | 39.7 (7.6) | 30.8 (13) | 56.9 (6.7) | 12.3 (5.7) | 44.1 (2.7) | 28.8 (5.4) | 71.6 (3.9) | 17.1 (3.2) |
| ADS StaticGraph ArrayQueue | 4.42 (0.85) | 2.36 (0.96) | 7.69 (0.91) | 1.79 (0.83) | 8.67 (0.53) | 3.51 (0.66) | 10.5 (0.58) | 3.39 (0.64) |

**bfm** (noise A/A at most 0%)

| | grid, n = 99856 | geometric, n = 100000 | grid, n = 1000000 | geometric, n = 1000000 |
|---|---|---|---|---|
| std vector queue | 112 | 74.3 | 475 | 250 |
| Boost csr queue | 97.8 (0.88) | 75 (1) | 425 (0.9) | 255 (1) |
| ADS StaticGraph ArrayQueue | 95.6 (0.86) | 72.1 (0.97) | 416 (0.88) | 248 (0.99) |

**dijkstra** (noise A/A at most 2%)

| | gnm4, n = 100000 | gnm16, n = 100000 | grid, n = 99856 | geometric, n = 100000 | rmat, n = 100000 | fan, n = 100000 | comb, n = 99999 | gnm4, n = 1000000 | gnm16, n = 1000000 | grid, n = 1000000 | geometric, n = 1000000 | rmat, n = 1000000 | fan, n = 1000000 | comb, n = 999999 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| std vector set | 102 | 65.3 | 46.8 | 43 | 44.7 | 30.7 | 111 | 224 | 159 | 64.3 | 82.1 | 75.8 | 34 | 153 |
| Boost csr d_ary_heap<4> | 54.4 (0.53) | 23.1 (0.35) | 22.2 (0.47) | 27.6 (0.64) | 18.4 (0.41) | 43.9 (1.4) | 109 (0.98) | 156 (0.7) | 67.4 (0.42) | 30.7 (0.48) | 72.9 (0.89) | 37.4 (0.49) | 51.4 (1.5) | 162 (1.1) |
| Boost csr d_ary_heap<2> | 74.2 (0.73) | 30.3 (0.46) | 26.9 (0.57) | 31.1 (0.72) | 23.9 (0.54) | 60 (2) | 153 (1.4) | 218 (0.97) | 90.2 (0.57) | 37.5 (0.58) | 78.5 (0.96) | 49.3 (0.65) | 65.3 (1.9) | 252 (1.6) |
| Boost csr pairing_heap | 133 (1.3) | 47.7 (0.73) | 65.4 (1.4) | 65.2 (1.5) | 37.9 (0.85) | 25.9 (0.84) | 188 (1.7) | 300 (1.3) | 112 (0.71) | 85.4 (1.3) | 130 (1.6) | 66.3 (0.87) | 25.8 (0.76) | 220 (1.4) |
| Boost csr fibonacci_heap | 96.3 (0.95) | 36.2 (0.56) | 45.8 (0.98) | 49.1 (1.1) | 30.4 (0.68) | 29 (0.94) | 172 (1.5) | 208 (0.93) | 86.8 (0.55) | 58.6 (0.91) | 103 (1.2) | 52.1 (0.69) | 29.9 (0.88) | 212 (1.4) |
| ADS StaticGraph HeapPriorityQueue<4> | 57.2 (0.56) | 22.4 (0.34) | 26 (0.56) | 29.9 (0.7) | 17.6 (0.39) | 58.3 (1.9) | 134 (1.2) | 139 (0.62) | 54.5 (0.34) | 35.5 (0.55) | 73.9 (0.9) | 32.3 (0.43) | 72.7 (2.1) | 185 (1.2) |
| ADS StaticGraph HeapPriorityQueue<2> | 62 (0.61) | 25.2 (0.39) | 23.1 (0.49) | 26.8 (0.62) | 19.5 (0.44) | 50.3 (1.6) | 117 (1.1) | 145 (0.65) | 60.8 (0.38) | 32.9 (0.51) | 71.8 (0.87) | 35.9 (0.47) | 55.5 (1.6) | 180 (1.2) |
| ADS StaticGraph IndexedDaryHeap<4> | 37.8 (0.37) | 16.2 (0.25) | 19.8 (0.42) | 24.9 (0.58) | 12.6 (0.28) | 32.3 (1.1) | 68.3 (0.61) | 92.6 (0.41) | 35.2 (0.22) | 28.7 (0.45) | 66.1 (0.8) | 22.4 (0.3) | 37.9 (1.1) | 86.7 (0.56) |
| ADS StaticGraph interleaved IndexedDaryHeap<4> | 36.9 (0.36) | 14.4 (0.22) | 19.5 (0.42) | 24.5 (0.57) | 12.1 (0.27) | 32.9 (1.1) | 66.6 (0.6) | 87.3 (0.39) | 34.5 (0.22) | 28.6 (0.44) | 62.7 (0.76) | 20.9 (0.28) | 37.9 (1.1) | 85.6 (0.56) |
| ADS StaticGraph IndexedDaryHeap<2> | 38.9 (0.38) | 17.5 (0.27) | 19.8 (0.42) | 24.1 (0.56) | 13.4 (0.3) | 43.4 (1.4) | 77.6 (0.7) | 107 (0.48) | 39.7 (0.25) | 29.1 (0.45) | 66.6 (0.81) | 25.6 (0.34) | 47.6 (1.4) | 108 (0.71) |
| ADS StaticGraph PairingHeap | 57.3 (0.56) | 23.8 (0.36) | 22.5 (0.48) | 27.9 (0.65) | 18.6 (0.42) | 13.9 (0.45) | 63.6 (0.57) | 147 (0.66) | 67.2 (0.42) | 32.9 (0.51) | 69.9 (0.85) | 34.8 (0.46) | 14 (0.41) | 76.1 (0.5) |
| ADS StaticGraph FibonacciHeapPriorityQueue | 67.2 (0.66) | 26.3 (0.4) | 29.6 (0.63) | 36.8 (0.86) | 21.2 (0.47) | 35.7 (1.2) | 120 (1.1) | 191 (0.85) | 74.8 (0.47) | 40.5 (0.63) | 88.1 (1.1) | 41.8 (0.55) | 36.1 (1.1) | 149 (0.97) |
| ADS StaticGraph WorkingSetHeap | 130 (1.3) | 47.2 (0.72) | 61 (1.3) | 63.2 (1.5) | 38.9 (0.87) | 22.7 (0.74) | 178 (1.6) | 283 (1.3) | 106 (0.67) | 83.7 (1.3) | 131 (1.6) | 66.1 (0.87) | 22.9 (0.67) | 212 (1.4) |

**prim** (noise A/A at most 1%)

| | gnm4, n = 100000 | grid, n = 99856 | geometric, n = 100000 | rmat, n = 100000 | gnm4, n = 1000000 | grid, n = 1000000 | geometric, n = 1000000 | rmat, n = 1000000 |
|---|---|---|---|---|---|---|---|---|
| std vector set | 160 | 136 | 157 | 62.4 | 397 | 220 | 364 | 127 |
| Boost csr d_ary_heap<4> | 47 (0.29) | 51.9 (0.38) | 76 (0.48) | 21.6 (0.35) | 136 (0.34) | 103 (0.47) | 223 (0.61) | 52 (0.41) |
| Boost csr d_ary_heap<2> | 60.2 (0.38) | 68.6 (0.5) | 94.8 (0.6) | 29.2 (0.47) | 195 (0.49) | 141 (0.64) | 280 (0.77) | 72.9 (0.57) |
| Boost csr pairing_heap | 59.1 (0.37) | 48.2 (0.35) | 62.8 (0.4) | 36.9 (0.59) | 147 (0.37) | 79 (0.36) | 158 (0.43) | 74.6 (0.59) |
| Boost csr fibonacci_heap | 58.6 (0.37) | 56 (0.41) | 81.1 (0.52) | 32.9 (0.53) | 142 (0.36) | 86.1 (0.39) | 196 (0.54) | 67.8 (0.53) |
| ADS StaticGraph HeapPriorityQueue<4> | 45.8 (0.29) | 54.5 (0.4) | 74.7 (0.48) | 21 (0.34) | 118 (0.3) | 92.5 (0.42) | 187 (0.51) | 44.5 (0.35) |
| ADS StaticGraph HeapPriorityQueue<2> | 48.6 (0.3) | 52.4 (0.38) | 73.7 (0.47) | 23.1 (0.37) | 127 (0.32) | 98.9 (0.45) | 198 (0.54) | 50.8 (0.4) |
| ADS StaticGraph IndexedDaryHeap<4> | 30.6 (0.19) | 33 (0.24) | 47.8 (0.3) | 14 (0.22) | 65.9 (0.17) | 53.6 (0.24) | 108 (0.3) | 24.5 (0.19) |
| ADS StaticGraph interleaved IndexedDaryHeap<4> | 28.5 (0.18) | 30 (0.22) | 44.7 (0.28) | 12.7 (0.2) | 60.7 (0.15) | 50.4 (0.23) | 103 (0.28) | 22.5 (0.18) |
| ADS StaticGraph IndexedDaryHeap<2> | 33.7 (0.21) | 34.8 (0.26) | 50.2 (0.32) | 16.2 (0.26) | 72.8 (0.18) | 59.6 (0.27) | 117 (0.32) | 27.8 (0.22) |
| ADS StaticGraph PairingHeap | 33 (0.21) | 24 (0.18) | 34.7 (0.22) | 18.4 (0.3) | 91.3 (0.23) | 43 (0.2) | 91.9 (0.25) | 42.6 (0.33) |
| ADS StaticGraph FibonacciHeapPriorityQueue | 44.8 (0.28) | 45.4 (0.33) | 65 (0.41) | 23.6 (0.38) | 117 (0.3) | 69.2 (0.31) | 152 (0.42) | 55.1 (0.43) |
| ADS StaticGraph WorkingSetHeap | 72.1 (0.45) | 65.2 (0.48) | 85 (0.54) | 39 (0.62) | 155 (0.39) | 88.8 (0.4) | 171 (0.47) | 71.4 (0.56) |

**kruskal** (noise A/A at most 3%)

| | gnm4, n = 100000 | grid, n = 99856 | geometric, n = 100000 | rmat, n = 100000 | gnm4, n = 1000000 | grid, n = 1000000 | geometric, n = 1000000 | rmat, n = 1000000 |
|---|---|---|---|---|---|---|---|---|
| Boost disjoint_sets | 72.4 | 76.2 | 61.4 | 70.4 | 82.5 | 88.6 | 64.3 | 87.2 |
| ADS UnionFind | 71.4 (0.99) | 73.9 (0.97) | 58.5 (0.95) | 69.8 (0.99) | 82.5 (1) | 87.2 (0.98) | 59.9 (0.93) | 86 (0.99) |
| ADS DisjointSets rank full | 72.4 (1) | 74.7 (0.98) | 60.2 (0.98) | 71.1 (1) | 84 (1) | 88.3 (1) | 62.9 (0.98) | 86.8 (1) |
| ADS MFSet | 72.9 (1) | 76.1 (1) | 62.1 (1) | 70.5 (1) | 83.7 (1) | 90 (1) | 65.6 (1) | 88.2 (1) |

**union-find** (noise A/A at most 1%)

| | random, n = 100000 | random, n = 1000000 |
|---|---|---|
| Boost disjoint_sets | 11.4 | 14.5 |
| ADS UnionFind | 10.6 (0.93) | 13.8 (0.95) |
| ADS DisjointSets rank full | 11.3 (0.99) | 14.6 (1) |
| ADS MFSet | 12.3 (1.1) | 15.9 (1.1) |

**scc** (noise A/A at most 1%)

| | gnm4, n = 10000 | geometric, n = 10000 | rmat, n = 10000 | gnm4, n = 100000 | geometric, n = 100000 | rmat, n = 100000 |
|---|---|---|---|---|---|---|
| std vector | 77.8 | 77.3 | 37.8 | 133 | 129 | 57.9 |
| Boost csr | 82.1 (1.1) | 82.8 (1.1) | 40.4 (1.1) | 127 (0.95) | 124 (0.97) | 56.2 (0.97) |
| Boost csr strong_components | 10.4 (0.13) | 7.34 (0.095) | 6.83 (0.18) | 19.2 (0.14) | 16.3 (0.13) | 9.88 (0.17) |
| ADS StaticGraph | 75.7 (0.97) | 75.7 (0.98) | 37 (0.98) | 122 (0.92) | 118 (0.91) | 52.8 (0.91) |
| ADS StaticGraph sccTarjan | 7.58 (0.097) | 7.08 (0.092) | 4.68 (0.12) | 16.1 (0.12) | 15.2 (0.12) | 7.03 (0.12) |
| ADS StaticGraph sccPearce | 8.73 (0.11) | 7.85 (0.1) | 4.51 (0.12) | 15.8 (0.12) | 15 (0.12) | 6.45 (0.11) |

**euler** (noise A/A at most 1%)

| | walk, n = 100000 | uwalk, n = 100000 | walk, n = 1000000 | uwalk, n = 1000000 |
|---|---|---|---|---|
| std vector | 43.8 | 63 | 121 | 187 |
| Boost csr | 43.2 (0.98) | 61.5 (0.98) | 120 (0.99) | 183 (0.98) |
| ADS StaticGraph | 41.7 (0.95) | 58.6 (0.93) | 118 (0.98) | 177 (0.94) |

**matching** (noise A/A at most 2%)

| | gnm4, n = 100000 | grid, n = 99856 | rmat, n = 100000 | gnm4, n = 1000000 | grid, n = 1000000 | rmat, n = 1000000 |
|---|---|---|---|---|---|---|
| std vector | 79.7 | 3.79 | 11.3 | 251 | 4.07 | 19.6 |
| ADS StaticGraph | 75.6 (0.95) | 1.46 (0.39) | 8.4 (0.74) | 228 (0.91) | 1.56 (0.38) | 10.1 (0.51) |
| LEMON MaxMatching | 245 (3.1) | 1.38 (0.36) | 17.6 (1.6) | 852 (3.4) | 1.82 (0.45) | 40.8 (2.1) |
| Boost adjacency_list edmonds | 7.72e+03 (97) | 4.36e+03 (1.2e+03) | 874 (77) | 1.53e+05 (6.1e+02) | 1.5e+05 (3.7e+04) | 9.74e+03 (5e+02) |

**bcc** (noise A/A at most 4%)

| | gnm4, n = 100000 | grid, n = 99856 | geometric, n = 100000 | rmat, n = 100000 | gnm4, n = 1000000 | grid, n = 1000000 | geometric, n = 1000000 | rmat, n = 1000000 |
|---|---|---|---|---|---|---|---|---|
| Boost adjacency_list | 39.8 | 17.6 | 39.9 | 25.4 | 66.3 | 21.2 | 88.2 | 31.3 |
| ADS StaticGraph | 11.8 (0.3) | 4.58 (0.26) | 18.6 (0.47) | 6.31 (0.25) | 26 (0.39) | 5.02 (0.24) | 35.3 (0.4) | 10.9 (0.35) |
| ADS StaticGraph arcBlocks | 13.9 (0.35) | 5.77 (0.33) | 21.1 (0.53) | 8.27 (0.33) | 30 (0.45) | 6.24 (0.29) | 39.1 (0.44) | 16.7 (0.54) |

**grid-bfs** (noise A/A at most 0%)

| | 4 moves, n = 99856 | 8 moves, n = 99856 | 4 moves, n = 1000000 | 8 moves, n = 1000000 |
|---|---|---|---|---|
| ADS GridGraph | 6.19 | 5.48 | 6.47 | 5.78 |
| ADS StaticGraph | 5.56 (0.9) | 4.08 (0.74) | 6.79 (1) | 5.38 (0.93) |
| Boost grid_graph | 12.1 (2) |  | 12.5 (1.9) |  |

**grid-dijkstra** (noise A/A at most 1%)

| | 4 moves, n = 99856 | 8 moves, n = 99856 | 4 moves, n = 1000000 | 8 moves, n = 1000000 |
|---|---|---|---|---|
| ADS GridGraph | 31 | 21.6 | 36.3 | 25.2 |
| ADS StaticGraph | 29.8 (0.96) | 19.5 (0.9) | 42.7 (1.2) | 30.2 (1.2) |
| Boost grid_graph | 34.8 (1.1) |  | 39.6 (1.1) |  |

**wmatching** (noise A/A at most 0%)

| | gnm4, n = 2000 | gnm4, n = 20000 |
|---|---|---|
| ADS | 547 | 866 |
| Boost adjacency_list | 6.61e+05 (1.2e+03) |  |
| ADS Galil | 1.11e+04 (20) | 2.55e+05 (2.9e+02) |
| LEMON MaxWeightedMatching | 371 (0.68) | 535 (0.62) |

**pmatching** (noise A/A at most 1%)

| | gnm4, n = 10000 | geom6, n = 10000 | grid, n = 10000 | gnm4, n = 100000 | geom6, n = 100000 | grid, n = 99856 |
|---|---|---|---|---|---|---|
| ADS | 434 | 273 | 175 | 1e+03 | 451 | 247 |
| LEMON MaxWeightedPerfectMatching | 743 (1.7) | 647 (2.4) | 356 (2) | 1.81e+03 (1.8) | 1.28e+03 (2.8) | 506 (2.1) |
| Blossom V | 529 (1.2) | 317 (1.2) | 326 (1.9) | 2.59e+03 (2.6) | 523 (1.2) | 753 (3.1) |
| Blossom V greedy | 395 (0.91) | 331 (1.2) | 174 (1) | 1.01e+03 (1) | 548 (1.2) | 224 (0.91) |

**grid-scan** (noise A/A at most 1%)

| | 4 moves, n = 99856 | 8 moves, n = 99856 | 4 moves, n = 1000000 | 8 moves, n = 1000000 |
|---|---|---|---|---|
| ADS GridGraph | 3.02 | 2.54 | 3.05 | 2.55 |
| Boost grid_graph | 7.61 (2.5) |  | 7.65 (2.5) |  |
| plain | 2.25 (0.75) | 1.63 (0.64) | 2.26 (0.74) | 1.64 (0.64) |

**spsc** (noise A/A at most 1%)

| | throughput, n = 1000000 | pingpong, n = 100000 | throughput, n = 10000000 | pingpong, n = 1000000 |
|---|---|---|---|---|
| boost::lockfree::spsc_queue | 11 | 236 | 7.85 | 205 |
| rigtorp::SPSCQueue | 7.21 (0.65) | 211 (0.9) | 4.15 (0.53) | 181 (0.88) |
| moodycamel::ReaderWriterQueue | 11 (1) | 210 (0.89) | 8.98 (1.1) | 180 (0.88) |
| folly::ProducerConsumerQueue | 9.07 (0.82) | 220 (0.93) | 6.45 (0.82) | 191 (0.93) |
| ADS::SPSCQueue | 8.99 (0.82) | 218 (0.92) | 5.98 (0.76) | 189 (0.92) |

**mpsc** (noise A/A at most 1%)

| | throughput, n = 1000000 | throughput, n = 10000000 |
|---|---|---|
| boost::lockfree::queue | 158 | 157 |
| moodycamel::ConcurrentQueue | 18.1 (0.11) | 14.7 (0.093) |
| moodycamel::ConcurrentQueue tokens | 16 (0.1) | 12.8 (0.081) |
| ADS::MPSCQueue | 5.99 (0.038) | 2.93 (0.019) |
| ADS::MPSCInbox | 11.9 (0.075) | 8.92 (0.057) |

**mpmc** (noise A/A at most 6%)

| | throughput, n = 1000000 | throughput, n = 10000000 |
|---|---|---|
| boost::lockfree::queue | 159 | 156 |
| moodycamel::ConcurrentQueue | 91.2 (0.57) | 87.8 (0.56) |
| ADS::MPMCQueue | 7.97 (0.05) | 5.49 (0.035) |

**reclaim** (noise A/A at most 1%)

| | pairs, n = 1000000 | transfer, n = 1000000 | pairs, n = 10000000 | transfer, n = 10000000 |
|---|---|---|---|---|
| ADS::LockFreeQueue FraserEpochs<64> | 257 | 96.3 | 270 | 97.4 |
| boost::lockfree::queue | 291 (1.1) | 161 (1.7) | 353 (1.3) | 157 (1.6) |
| xenium::michael_scott_queue hazard_pointer | 249 (0.97) | 97.1 (1) | 261 (0.97) | 95 (0.97) |
| xenium::michael_scott_queue epoch_based | 267 (1) | 107 (1.1) | 273 (1) | 104 (1.1) |
| xenium::michael_scott_queue debra | 263 (1) | 104 (1.1) | 270 (1) | 101 (1) |
| ADS::LockFreeQueue FraserEpochs<1> | 316 (1.2) | 155 (1.6) | 344 (1.3) | 150 (1.5) |
| ADS::LockFreeQueue HazardPointers | 151 (0.59) | 114 (1.2) | 202 (0.75) | 124 (1.3) |

**steal** (noise A/A at most 16%)

| | owner, n = 1000000 | thief, n = 1000000 |
|---|---|---|
| std::deque + std::mutex | 6.75 | 91.3 |
| ADS::WorkStealingDeque | 8.16 (1.2) | 12.8 (0.14) |

**wake** (no A/A run: the noise is that of the other tables)

| | latency, n = 2000 | idle, n = 1 | throughput, n = 1000000 |
|---|---|---|---|
| ADS::SPSCQueue waitPop | 7.2e+03 | 276 | 6.63 |
| ADS::MPSCQueue waitPop | 7.5e+03 (1) | 242 (0.88) | 9.3 (1.4) |
| ADS::MPSCInbox waitTake | 7.63e+03 (1.1) | 280 (1) | 8.69 (1.3) |
| poll + sleep 100 us | 7.88e+04 (11) | 2.06e+04 (75) | 6.86 (1) |
| std::condition_variable | 7.79e+03 (1.1) | 119 (0.43) | 64.7 (9.8) |
| moodycamel::BlockingReaderWriterQueue | 7.03e+03 (0.98) | 121 (0.44) | 17.6 (2.7) |
| moodycamel::BlockingConcurrentQueue | 7.09e+03 (0.98) | 202 (0.73) | 41.5 (6.3) |

**mpsc producers** (no A/A run: the noise is that of the other tables)

| | throughput k=4, n = 1000000 | throughput k=4, n = 10000000 |
|---|---|---|
| ADS::MPSCInbox | 5.06 | 2.42 |
| ADS::MPSCQueue | 2.85 (0.56) | 1.7 (0.7) |
| boost::lockfree::queue | 237 (47) | 221 (91) |
| moodycamel::ConcurrentQueue | 5.69 (1.1) | 5.71 (2.4) |
| moodycamel::ConcurrentQueue tokens | 5 (0.99) | 4.16 (1.7) |

**eliasfano** (noise A/A at most 2%)

| | build, n = 100000 | access, n = 100000 | nextGEQ, n = 100000 | build clustered, n = 100000 | access clustered, n = 100000 | nextGEQ clustered, n = 100000 | scan, n = 100000 | scan clustered, n = 100000 | build, n = 1000000 | access, n = 1000000 | nextGEQ, n = 1000000 | build clustered, n = 1000000 | access clustered, n = 1000000 | nextGEQ clustered, n = 1000000 | scan, n = 1000000 | scan clustered, n = 1000000 | build, n = 10000000 | access, n = 10000000 | nextGEQ, n = 10000000 | build clustered, n = 10000000 | access clustered, n = 10000000 | nextGEQ clustered, n = 10000000 | scan, n = 10000000 | scan clustered, n = 10000000 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| ADS::EliasFano | 4.42 | 11.5 | 27.4 | 4.07 | 11.7 | 18.7 |  |  | 4.37 | 13.8 | 31.4 | 4.02 | 13.9 | 20.9 |  |  | 4.4 | 18.6 | 40.3 | 4.08 | 18.8 | 26.6 |  |  |
| ADS::EliasFano cursor |  |  |  |  |  |  | 1.75 | 1.7 |  |  |  |  |  |  | 1.78 | 1.73 |  |  |  |  |  |  | 1.78 | 1.74 |
| ADS::EliasFano access |  |  |  |  |  |  | 5.26 | 5.2 |  |  |  |  |  |  | 5.33 | 5.27 |  |  |  |  |  |  | 5.32 | 5.2 |
| ADS::EliasFano lazy | 4.47 (1) | 10.4 (0.9) | 28.9 (1.1) | 3.95 (0.97) | 10.6 (0.9) | 19.6 (1) |  |  | 4.3 (0.98) | 12.5 (0.9) | 33.2 (1.1) | 3.92 (0.98) | 12.5 (0.9) | 22.1 (1.1) |  |  | 4.27 (0.97) | 16.9 (0.9) | 42.5 (1.1) | 3.91 (0.96) | 17.1 (0.91) | 28.1 (1.1) |  |  |
| sdsl::sd_vector | 4.41 (1) | 18.3 (1.6) | 32.8 (1.2) | 4.33 (1.1) | 20.9 (1.8) | 22.4 (1.2) |  |  | 4.31 (0.99) | 22.1 (1.6) | 39.5 (1.3) | 4.25 (1.1) | 24.9 (1.8) | 25.4 (1.2) |  |  | 4.78 (1.1) | 31.3 (1.7) | 53.7 (1.3) | 4.73 (1.2) | 34.4 (1.8) | 34.7 (1.3) |  |  |
| sux::EliasFano | 29.6 (6.7) | 10 (0.87) | 21.9 (0.8) | 11 (2.7) | 12.4 (1.1) | 13.1 (0.7) |  |  | 29.4 (6.7) | 11.9 (0.87) | 25.8 (0.82) | 11 (2.7) | 14.3 (1) | 14.8 (0.71) |  |  | 29 (6.6) | 16.2 (0.87) | 34.2 (0.85) | 11.2 (2.7) | 18.5 (0.98) | 20 (0.75) |  |  |
| succinct::elias_fano | 4.72 (1.1) | 11.4 (0.99) | 27.6 (1) | 4.64 (1.1) | 11.7 (0.99) | 14.1 (0.75) |  |  | 4.71 (1.1) | 14.6 (1.1) | 31.7 (1) | 4.67 (1.2) | 14.9 (1.1) | 16.8 (0.81) |  |  | 4.71 (1.1) | 23.4 (1.3) | 42.4 (1.1) | 4.67 (1.1) | 23.3 (1.2) | 26 (0.98) |  |  |
| ADS::PartitionedEliasFano | 3.36 (0.76) | 11.5 (1) | 40.5 (1.5) | 2.99 (0.73) | 12.2 (1) | 24.9 (1.3) |  |  | 3.45 (0.79) | 15 (1.1) | 45.9 (1.5) | 3.09 (0.77) | 15.3 (1.1) | 29.6 (1.4) |  |  | 3.55 (0.81) | 24.4 (1.3) | 61.5 (1.5) | 3.2 (0.78) | 24.4 (1.3) | 44.2 (1.7) |  |  |

**space** (noise A/A at most 0%)

| | eliasfano, n = 100000 | eliasfano clustered, n = 100000 | parentheses, n = 100000 | wavelet 8 bits, n = 100000 | wavelet 16 bits, n = 100000 | wavelet 8 bits skewed, n = 100000 | dac, n = 100000 | bitvector 50%, n = 100000 | bitvector 10%, n = 100000 | bitvector 1%, n = 100000 | rrr 50%, n = 100000 | rrr 10%, n = 100000 | rrr 1%, n = 100000 | entropy text, n = 100000 | entropy skewed, n = 100000 | integers vbyte, n = 100000 | integers packed, n = 100000 | integers sorted, n = 100000 | integers gamma, n = 100000 | integers delta, n = 100000 | columnar strings, n = 100000 | columnar floats decimals, n = 100000 | columnar floats reals, n = 100000 | fmindex, n = 100000 | lz zstd -1, n = 100000 | lz zstd -3, n = 100000 | lz zstd -9, n = 100000 | lz zstd -19, n = 100000 | lz, n = 100000 | ordered, n = 100000 | pgm uniform, n = 100000 | pgm lognormal, n = 100000 | pgm clustered, n = 100000 | urls stringdicts, n = 100000 | words stringdicts, n = 100000 | eliasfano, n = 1000000 | eliasfano clustered, n = 1000000 | parentheses, n = 1000000 | wavelet 8 bits, n = 1000000 | wavelet 16 bits, n = 1000000 | wavelet 8 bits skewed, n = 1000000 | dac, n = 1000000 | bitvector 50%, n = 1000000 | bitvector 10%, n = 1000000 | bitvector 1%, n = 1000000 | rrr 50%, n = 1000000 | rrr 10%, n = 1000000 | rrr 1%, n = 1000000 | entropy text, n = 1000000 | entropy skewed, n = 1000000 | integers vbyte, n = 1000000 | integers packed, n = 1000000 | integers sorted, n = 1000000 | integers gamma, n = 1000000 | integers delta, n = 1000000 | columnar strings, n = 1000000 | columnar floats decimals, n = 1000000 | columnar floats reals, n = 1000000 | fmindex, n = 1000000 | lz zstd -1, n = 1000000 | lz zstd -3, n = 1000000 | lz zstd -9, n = 1000000 | lz zstd -19, n = 1000000 | lz, n = 1000000 | ordered, n = 1000000 | pgm uniform, n = 1000000 | pgm lognormal, n = 1000000 | pgm clustered, n = 1000000 | urls stringdicts, n = 1000000 | words stringdicts, n = 1000000 | eliasfano, n = 10000000 | eliasfano clustered, n = 10000000 | lavector uniform, n = 100000 | lavector clustered, n = 100000 | lavector line, n = 100000 | lavector postings, n = 100000 | lavector uniform, n = 1000000 | lavector clustered, n = 1000000 | lavector line, n = 1000000 | lavector postings, n = 1000000 | parentheses, n = 10000000 | wavelet 8 bits, n = 10000000 | wavelet 16 bits, n = 10000000 | wavelet 8 bits skewed, n = 10000000 | dac, n = 10000000 | bitvector 50%, n = 10000000 | bitvector 10%, n = 10000000 | bitvector 1%, n = 10000000 | rrr 50%, n = 10000000 | rrr 10%, n = 10000000 | rrr 1%, n = 10000000 | entropy text, n = 10000000 | entropy skewed, n = 10000000 | integers vbyte, n = 10000000 | integers packed, n = 10000000 | integers sorted, n = 10000000 | integers fastlanes for, n = 100000 | integers fastlanes delta, n = 100000 | integers fastlanes rle, n = 100000 | integers fastlanes for, n = 1000000 | integers fastlanes delta, n = 1000000 | integers fastlanes rle, n = 1000000 | integers fastlanes for, n = 10000000 | integers fastlanes delta, n = 10000000 | integers fastlanes rle, n = 10000000 | integers gamma, n = 10000000 | integers delta, n = 10000000 | columnar strings, n = 10000000 | columnar floats decimals, n = 10000000 | columnar floats reals, n = 10000000 | fmindex, n = 10000000 | rindex, n = 100000 | rindex, n = 1000000 | rindex, n = 10000000 | lz zstd -1, n = 10000000 | lz zstd -3, n = 10000000 | lz zstd -9, n = 10000000 | lz zstd -19, n = 10000000 | lz, n = 10000000 | lavector uniform, n = 10000000 | lavector clustered, n = 10000000 | lavector line, n = 10000000 | lavector postings, n = 10000000 | pgm uniform, n = 10000000 | pgm lognormal, n = 10000000 | pgm clustered, n = 10000000 | bitvector 50%, n = 100000000 | bitvector 10%, n = 100000000 | bitvector 1%, n = 100000000 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| ADS::EliasFano | 10.1 | 10.3 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 10.1 | 10.3 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 10.1 | 10.3 | 10.1 | 10.3 | 9.07 | 9.73 | 10.1 | 10.3 | 9.06 | 9.73 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 10.1 | 10.3 | 9.06 | 9.73 |  |  |  |  |  |  |
| ADS::EliasFano lazy | 10.1 (1) | 10.3 (1) |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 10.1 (1) | 10.3 (1) |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 10.1 (1) | 10.3 (1) |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |
| sdsl::sd_vector | 10.6 (1.1) | 10.6 (1) |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 9.61 (0.96) | 9.61 (0.93) |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 10.3 (1) | 10.3 (1) | 10.6 (1.1) | 10.6 (1) | 9.6 (1.1) | 10.6 (1.1) | 9.61 (0.96) | 9.61 (0.93) | 8.63 (0.95) | 9.61 (0.99) |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 10.3 (1) | 10.3 (1) | 9.32 (1) | 9.31 (0.96) |  |  |  |  |  |  |
| sux::EliasFano | 9.65 (0.96) | 9.69 (0.94) |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 9.63 (0.96) | 9.67 (0.94) |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 9.63 (0.96) | 9.65 (0.94) |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |
| succinct::elias_fano | 10.1 (1) | 10.2 (0.99) |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 10.1 (1) | 10.2 (0.99) |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 10.1 (1) | 10.2 (0.99) |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |
| ADS::PartitionedEliasFano | 9.55 (0.95) | 8.54 (0.83) |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 9.55 (0.95) | 8.54 (0.83) |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 9.55 (0.95) | 8.52 (0.83) | 9.55 (0.95) | 8.54 (0.83) | 8.58 (0.95) | 9.14 (0.94) | 9.55 (0.95) | 8.54 (0.83) | 8.58 (0.95) | 9.14 (0.94) |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 9.55 (0.95) | 8.52 (0.83) | 8.58 (0.95) | 9.14 (0.94) |  |  |  |  |  |  |
| ADS::BalancedParentheses |  |  | 1.14 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 1.13 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 1.15 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |
| sdsl::bp_support_sada |  |  | 1.63 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 1.3 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 1.27 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |
| succinct::bp_vector |  |  | 1.33 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 1.32 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 1.32 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |
| ADS::WaveletMatrix |  |  |  | 12.3 | 24.6 | 11.9 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 12.3 | 24.5 | 11.8 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 12.2 | 24.5 | 11.8 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |
| ADS::HuffmanWaveletTree |  |  |  | 12.9 | 169 | 5.69 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 12.3 | 41.8 | 5.59 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 12.3 | 26.2 | 5.57 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |
| ADS::HuffmanWaveletTree compact |  |  |  | 8.99 | 162 | 3.9 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 8.38 | 33.9 | 3.8 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 8.32 | 18.4 | 3.78 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |
| sdsl::wm_int |  |  |  | 13.5 | 25.5 | 11.2 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 12.1 | 23.9 | 10.6 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 11.9 | 23.8 | 10.4 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |
| sdsl::wt_int |  |  |  | 13.5 | 25.4 | 11.2 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 12.1 | 23.9 | 10.6 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 11.9 | 23.8 | 10.4 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |
| sdsl::wt_huff_int |  |  |  | 15.4 | 437 | 7.29 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 12.2 | 74.2 | 5.62 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 11.9 | 28.8 | 5.42 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |
| ADS::DirectAccessCodes |  |  |  |  |  |  | 9.42 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 9.42 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 9.44 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |
| ADS::DirectAccessCodes uncapped |  |  |  |  |  |  | 9.3 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 9.29 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 9.29 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |
| ADS::DirectAccessCodes h=2 |  |  |  |  |  |  | 10.3 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 10.3 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 10.4 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |
| ADS::DirectAccessCodes b=4 |  |  |  |  |  |  | 10.3 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 10.3 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 10.3 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |
| ADS::DirectAccessCodes b=8 |  |  |  |  |  |  | 10.1 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 10.1 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 10.1 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |
| sdsl::dac_vector<4> |  |  |  |  |  |  | 9.96 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 9.96 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 9.96 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |
| sdsl::dac_vector<8> |  |  |  |  |  |  | 9.96 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 9.95 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 9.95 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |
| ADS::RankSelect |  |  |  |  |  |  |  | 1.54 | 1.5 | 1.59 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 1.53 | 1.49 | 1.57 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 1.53 | 1.49 | 1.57 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 1.53 | 1.49 | 1.57 |
| ADS::RankSelect lazy |  |  |  |  |  |  |  | 1.54 | 1.5 | 1.59 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 1.53 | 1.49 | 1.57 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 1.53 | 1.49 | 1.57 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 1.53 | 1.49 | 1.57 |
| ADS::RRRBitVector |  |  |  |  |  |  |  |  |  |  | 1.06 | 0.532 | 0.167 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 1.06 | 0.539 | 0.168 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 1.06 | 0.543 | 0.171 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |
| sdsl::rrr_vector<63> |  |  |  |  |  |  |  |  |  |  | 1.06 | 0.538 | 0.173 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 1.06 | 0.54 | 0.169 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 1.06 | 0.544 | 0.172 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |
| ADS::CompactRankSelect |  |  |  |  |  |  |  | 1.04 | 1.04 | 1.04 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 1.04 | 1.04 | 1.04 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 1.04 | 1.04 | 1.04 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 1.04 | 1.04 | 1.04 |
| ADS::TinyRankSelect |  |  |  |  |  |  |  | 1.02 | 1.02 | 1.02 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 1.01 | 1.01 | 1.01 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 1.01 | 1.01 | 1.01 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 1.01 | 1.01 | 1.01 |
| ADS::TinyRankSelect<1024> |  |  |  |  |  |  |  | 1.03 | 1.03 | 1.03 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 1.02 | 1.02 | 1.02 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 1.02 | 1.02 | 1.02 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 1.02 | 1.02 | 1.02 |
| ADS::InterleavedRankSelect |  |  |  |  |  |  |  | 1.05 | 1.05 | 1.05 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 1.05 | 1.05 | 1.05 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 1.05 | 1.05 | 1.05 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 1.04 | 1.04 | 1.04 |
| sdsl::rank_support_v+mcl |  |  |  |  |  |  |  | 2.88 | 2.88 | 2.87 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 1.65 | 1.64 | 1.8 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 1.5 | 1.5 | 1.71 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 1.49 | 1.48 | 1.48 |
| sdsl::rank_support_v5+mcl |  |  |  |  |  |  |  | 2.69 | 2.69 | 2.68 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 1.46 | 1.45 | 1.61 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 1.31 | 1.31 | 1.53 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 1.3 | 1.29 | 1.29 |
| sdsl::rank_support_v5 |  |  |  |  |  |  |  | 1.06 | 1.06 | 1.06 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 1.06 | 1.06 | 1.06 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 1.06 | 1.06 | 1.06 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 1.06 | 1.06 | 1.06 |
| sux::Rank9Sel+SimpleSelect |  |  |  |  |  |  |  | 1.82 | 1.8 | 1.78 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 1.78 | 1.76 | 1.74 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 1.7 | 1.75 | 1.73 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 1.7 | 1.75 | 1.73 |
| sux::Rank9Sel |  |  |  |  |  |  |  | 1.58 | 1.53 | 1.52 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 1.56 | 1.51 | 1.5 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 1.56 | 1.51 | 1.5 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 1.56 | 1.51 | 1.5 |
| pasta::FlatRankSelect |  |  |  |  |  |  |  | 1.05 | 1.05 | 1.05 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 1.04 | 1.04 | 1.04 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 1.04 | 1.04 | 1.04 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 1.04 | 1.04 | 1.04 |
| pasta::FlatRankSelect intrinsics |  |  |  |  |  |  |  | 1.05 | 1.05 | 1.05 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 1.04 | 1.04 | 1.04 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 1.04 | 1.04 | 1.04 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 1.04 | 1.04 | 1.04 |
| pasta::WideRankSelect |  |  |  |  |  |  |  | 1.11 | 1.11 | 1.11 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 1.1 | 1.1 | 1.1 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 1.1 | 1.1 | 1.09 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 1.1 | 1.1 | 1.09 |
| succinct::rs_bit_vector |  |  |  |  |  |  |  | 1.32 | 1.32 | 1.32 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 1.31 | 1.31 | 1.31 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 1.31 | 1.31 | 1.31 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 1.31 | 1.31 | 1.31 |
| ADS::huffmanCompress |  |  |  |  |  |  |  |  |  |  |  |  |  | 4.65 | 2.01 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 4.64 | 2.01 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 4.64 | 2.01 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |
| ADS::ransCompress |  |  |  |  |  |  |  |  |  |  |  |  |  | 4.66 | 2.04 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 4.62 | 2.01 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 4.62 | 2 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |
| ADS::tansCompress |  |  |  |  |  |  |  |  |  |  |  |  |  | 4.66 | 2.04 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 4.62 | 2.01 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 4.62 | 2.01 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |
| ADS::CanonicalHuffman |  |  |  |  |  |  |  |  |  |  |  |  |  | 4.64 | 2 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 4.64 | 2 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |
| ADS::arithmeticEncode |  |  |  |  |  |  |  |  |  |  |  |  |  | 4.62 | 2 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 4.62 | 2 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |
| ryg_rans |  |  |  |  |  |  |  |  |  |  |  |  |  | 4.66 | 2.04 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 4.62 | 2.01 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 4.62 | 2 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |
| huff0 |  |  |  |  |  |  |  |  |  |  |  |  |  | 4.64 | 2 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 4.64 | 2.01 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 4.64 | 2.01 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |
| FSE |  |  |  |  |  |  |  |  |  |  |  |  |  | 4.62 | 2 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 4.62 | 2 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 4.62 | 2 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |
| ADS::encodeVByte |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 9.08 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 9.08 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 9.08 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |
| ADS::streamVByteEncode |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 10.1 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 10.1 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 10.1 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |
| streamvbyte |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 10.1 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 10.1 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 10.1 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |
| ADS::binaryPack |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 8.99 | 10 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 9 | 9.99 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 9.01 | 9.99 | 17.1 | 9.98 | 32 | 17.1 | 9.99 | 32 | 17.1 | 9.99 | 32 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |
| ADS::patchedPack |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 8.34 | 9.58 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 8.34 | 9.58 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 8.34 | 9.58 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |
| FastPFor::simdbinarypacking |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 8.98 | 9.99 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 9 | 9.99 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 9.01 | 9.99 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |
| FastPFor::simdfastpfor128 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 8.29 | 9.51 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 8.29 | 9.52 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 8.29 | 9.52 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |
| ADS::encodeGamma |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 10.5 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 10.5 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 10.5 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |
| sdsl::elias_gamma |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 10.5 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 10.5 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 10.5 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |
| ADS::encodeDelta |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 10.8 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 10.8 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 10.8 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |
| sdsl::elias_delta |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 9.8 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 9.79 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 9.79 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |
| ADS::FSSTColumn |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 4.11 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 4.02 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 4.04 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |
| fsst |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 4.21 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 4.15 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 4.13 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |
| LZ4_compress_default |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 4.5 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 4.39 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 4.38 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |
| ZSTD_compress 1 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 3 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 2.86 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 2.85 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |
| ZSTD_compress 3 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 2.87 | 20.6 | 60.2 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 2.59 | 20.2 | 60.2 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 2.54 | 20 | 60.3 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |
| ADS::alpCompress |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 12.1 | 55.3 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 12.1 | 55.3 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 12.1 | 55.3 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |
| alp |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 12.1 | 55.3 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 12.1 | 55.3 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 12.1 | 55.2 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |
| Chimp128 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 23.2 | 57.9 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 22.8 | 57.8 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 22.6 | 57.8 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |
| ADS::fastLanesEncode |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 12.1 | 10.2 | 3.08 | 12 | 10.3 | 3.06 | 12 | 10.3 | 3.05 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |
| FastLanes |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 12.1 | 10.3 |  | 12.1 | 10.3 |  | 12.1 | 10.3 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |
| ADS::FMIndex |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 27.5 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 27.3 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 27.2 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |
| ADS::HuffmanFMIndex |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 8.23 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 8.14 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 8.36 | 8.17 | 8.13 | 8.36 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |
| ADS::HuffmanFMIndex compact |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 7.25 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 7.16 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 7.38 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |
| sdsl::csa_wt<wt_huff> |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 9.85 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 8.36 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 8.42 | 9.79 | 8.36 | 8.42 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |
| ADS::RIndex |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 1.24 | 0.808 | 0.781 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |
| ADS::MoveRIndex |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 2.22 | 2.13 | 2.33 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |
| ri::r_index |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 1.89 | 0.846 | 0.792 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |
| ZSTD_decompressDCtx |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 3 | 2.87 | 2.81 | 2.69 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 2.86 | 2.59 | 2.49 | 2.28 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 2.85 | 2.54 | 2.42 | 2.11 |  |  |  |  |  |  |  |  |  |  |  |
| ADS::lzBicriteriaDecode |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 4.5 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 4.39 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 4.38 |  |  |  |  |  |  |  |  |  |  |
| LZ4_decompress_safe |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 4.5 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 4.39 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 4.38 |  |  |  |  |  |  |  |  |  |  |
| ADS::PackedMemoryArray |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 10.7 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 16.9 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |
| ADS::CompressedPackedMemoryArray |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 5.33 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 4.23 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |
| CPMA authors spmae |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 11.1 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 11.8 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |
| CPMA authors scpmae |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 5.29 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 3.94 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |
| ADS::BTreeMap |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 48.8 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 38.9 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |
| ADS::LAVector |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 52.2 (5.2) | 7.66 (0.74) | 6 (0.66) | 44 (4.5) | 53.9 (5.4) | 8.06 (0.78) | 6 (0.66) | 45.9 (4.7) |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 55.8 (5.5) | 7.96 (0.77) | 6 (0.66) | 47.5 (4.9) |  |  |  |  |  |  |
| ADS::LAVector tuned |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 11.9 (1.2) | 7.61 (0.74) | 6 (0.66) | 11.5 (1.2) | 11.9 (1.2) | 7.88 (0.76) | 6 (0.66) | 11.6 (1.2) |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 11.9 (1.2) | 7.94 (0.77) | 6 (0.66) | 11.6 (1.2) |  |  |  |  |  |  |
| la_vector |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 49.2 (4.9) | 10 (0.97) | 7 (0.77) | 37.7 (3.9) | 41.7 (4.1) | 10.1 (0.98) | 7 (0.77) | 35.5 (3.6) |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 39.6 (3.9) | 9.85 (0.96) | 7 (0.77) | 33.4 (3.4) |  |  |  |  |  |  |
| la_vector_opt |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 11.9 (1.2) | 7.97 (0.77) | 7.01 (0.77) | 11.6 (1.2) | 11.9 (1.2) | 8.02 (0.78) | 7 (0.77) | 11.6 (1.2) |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 12 (1.2) | 7.75 (0.75) | 7 (0.77) | 11.6 (1.2) |  |  |  |  |  |  |
| ADS::PGMIndex |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 0.0208 | 0.0816 | 0.81 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 0.0162 | 0.029 | 0.811 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 0.0155 | 0.0166 | 0.807 |  |  |  |
| ADS::CompressedPGMIndex |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 0.0262 | 0.0625 | 0.374 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 0.01 | 0.0183 | 0.351 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 0.0079 | 0.0099 | 0.348 |  |  |  |
| pgm::PGMIndex |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 0.016 | 0.0525 | 0.47 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 0.0098 | 0.0172 | 0.464 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 0.0089 | 0.0096 | 0.461 |  |  |  |
| pgm::CompressedPGMIndex |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 0.0253 | 0.0729 | 0.359 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 0.01 | 0.0185 | 0.317 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 0.0076 | 0.0095 | 0.323 |  |  |  |
| raw |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 42.8 | 10 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 42.8 | 10 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |
| ADS::SuccinctPatriciaTrie |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 21.1 | 9.37 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 20.1 | 8.62 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |
| ADS::RearCodedDictionary |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 14.5 | 6.65 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 13.2 | 5.68 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |
| ADS::FrontCodedDictionary |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 36.5 | 23.8 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 35.4 | 23.1 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |
| ADS::PatriciaTrie |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 170 | 139 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 175 | 144 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |
| std::lower_bound |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 74.8 | 47.1 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 74.8 | 47.1 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |
| tsl::htrie_map |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 50.8 | 18 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 50.8 | 18 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |
| marisa::Trie |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 16.3 | 8.64 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 14.2 | 7.18 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |
| tx_tool::tx |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 28 | 10.7 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 26.2 | 9.74 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |
| path_decomposed_trie |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 20.3 | 8.63 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 19.2 | 8.09 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |

**parentheses** (noise A/A at most 4%)

| | build, n = 100000 | findClose, n = 100000 | findOpen, n = 100000 | enclose, n = 100000 | build, n = 1000000 | findClose, n = 1000000 | findOpen, n = 1000000 | enclose, n = 1000000 | build, n = 10000000 | findClose, n = 10000000 | findOpen, n = 10000000 | enclose, n = 10000000 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| ADS::BalancedParentheses | 0.397 | 15.4 | 15.2 | 16 | 0.397 | 16.4 | 16.3 | 16.6 | 0.399 | 19.4 | 19.1 | 19.9 |
| sdsl::bp_support_sada | 2.57 (6.5) | 25.5 (1.7) | 26.8 (1.8) | 27.2 (1.7) | 2.55 (6.4) | 26.4 (1.6) | 28.2 (1.7) | 28 (1.7) | 2.57 (6.4) | 31.1 (1.6) | 33.5 (1.7) | 33.3 (1.7) |
| succinct::bp_vector | 6.07 (15) | 15.5 (1) | 17.1 (1.1) |  | 6.14 (15) | 17.4 (1.1) | 18.1 (1.1) |  | 6.14 (15) | 25.6 (1.3) | 26.1 (1.4) |  |

**wavelet** (noise A/A at most 10%)

| | build 8 bits, n = 100000 | access 8 bits, n = 100000 | rank 8 bits, n = 100000 | select 8 bits, n = 100000 | build 16 bits, n = 100000 | access 16 bits, n = 100000 | rank 16 bits, n = 100000 | select 16 bits, n = 100000 | build 8 bits skewed, n = 100000 | access 8 bits skewed, n = 100000 | rank 8 bits skewed, n = 100000 | select 8 bits skewed, n = 100000 | build 8 bits, n = 1000000 | access 8 bits, n = 1000000 | rank 8 bits, n = 1000000 | select 8 bits, n = 1000000 | build 16 bits, n = 1000000 | access 16 bits, n = 1000000 | rank 16 bits, n = 1000000 | select 16 bits, n = 1000000 | build 8 bits skewed, n = 1000000 | access 8 bits skewed, n = 1000000 | rank 8 bits skewed, n = 1000000 | select 8 bits skewed, n = 1000000 | build 8 bits, n = 10000000 | access 8 bits, n = 10000000 | rank 8 bits, n = 10000000 | select 8 bits, n = 10000000 | build 16 bits, n = 10000000 | access 16 bits, n = 10000000 | rank 16 bits, n = 10000000 | select 16 bits, n = 10000000 | build 8 bits skewed, n = 10000000 | access 8 bits skewed, n = 10000000 | rank 8 bits skewed, n = 10000000 | select 8 bits skewed, n = 10000000 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| ADS::WaveletMatrix | 9.34 | 65.9 | 48.1 | 196 | 19.1 | 146 | 104 | 410 | 9.13 | 47.4 | 38.1 | 158 | 9.36 | 95.5 | 65.7 | 271 | 19.2 | 268 | 186 | 714 | 9.16 | 74.3 | 63.7 | 230 | 9.7 | 143 | 112 | 456 | 20.8 | 470 | 383 | 1.41e+03 | 9.24 | 119 | 109 | 405 |
| ADS::HuffmanWaveletTree | 41 (4.4) | 65.6 (1) | 45.9 (0.95) | 193 (0.99) | 181 (9.5) | 178 (1.2) | 117 (1.1) | 454 (1.1) | 18.8 (2.1) | 25.4 (0.54) | 19.5 (0.51) | 75 (0.47) | 41 (4.4) | 93.3 (0.98) | 63.9 (0.97) | 259 (0.95) | 113 (5.9) | 316 (1.2) | 223 (1.2) | 762 (1.1) | 18.8 (2.1) | 30.6 (0.41) | 21.2 (0.33) | 89.5 (0.39) | 41.4 (4.3) | 139 (0.97) | 106 (0.95) | 416 (0.91) | 108 (5.2) | 546 (1.2) | 436 (1.1) | 1.31e+03 (0.93) | 19 (2.1) | 46.6 (0.39) | 34.4 (0.31) | 140 (0.35) |
| ADS::HuffmanWaveletTree compact | 39.3 (4.2) | 118 (1.8) | 112 (2.3) | 283 (1.4) | 180 (9.5) | 257 (1.8) | 247 (2.4) | 623 (1.5) | 18.4 (2) | 49.1 (1) | 49.5 (1.3) | 123 (0.78) | 39.2 (4.2) | 142 (1.5) | 141 (2.1) | 353 (1.3) | 111 (5.8) | 384 (1.4) | 379 (2) | 881 (1.2) | 18.4 (2) | 53.9 (0.73) | 53 (0.83) | 143 (0.62) | 39.5 (4.1) | 199 (1.4) | 200 (1.8) | 520 (1.1) | 108 (5.2) | 578 (1.2) | 552 (1.4) | 1.47e+03 (1) | 18.6 (2) | 71.7 (0.6) | 69 (0.63) | 194 (0.48) |
| sdsl::wm_int | 104 (11) | 83 (1.3) | 55.4 (1.2) | 285 (1.5) | 179 (9.4) | 178 (1.2) | 114 (1.1) | 566 (1.4) | 66.2 (7.3) | 48.3 (1) | 33.8 (0.89) | 203 (1.3) | 91.8 (9.8) | 118 (1.2) | 76.4 (1.2) | 402 (1.5) | 167 (8.7) | 313 (1.2) | 209 (1.1) | 962 (1.3) | 56.8 (6.2) | 77.7 (1) | 57.9 (0.91) | 312 (1.4) | 92.4 (9.5) | 172 (1.2) | 125 (1.1) | 695 (1.5) | 168 (8.1) | 542 (1.2) | 425 (1.1) | 2.01e+03 (1.4) | 57.4 (6.2) | 120 (1) | 99.2 (0.91) | 537 (1.3) |
| sdsl::wt_int | 102 (11) | 93.5 (1.4) | 61 (1.3) | 284 (1.4) | 184 (9.7) | 188 (1.3) | 125 (1.2) | 539 (1.3) | 65.4 (7.2) | 54.2 (1.1) | 36.1 (0.95) | 201 (1.3) | 90 (9.6) | 128 (1.3) | 82 (1.2) | 395 (1.5) | 166 (8.6) | 306 (1.1) | 214 (1.1) | 900 (1.3) | 55.5 (6.1) | 88.4 (1.2) | 64.3 (1) | 311 (1.3) | 89.6 (9.2) | 200 (1.4) | 147 (1.3) | 685 (1.5) | 166 (8) | 603 (1.3) | 494 (1.3) | 1.86e+03 (1.3) | 55.3 (6) | 140 (1.2) | 115 (1) | 521 (1.3) |
| sdsl::wt_huff_int | 56.9 (6.1) | 83 (1.3) | 46.3 (0.96) | 206 (1.1) | 260 (14) | 222 (1.5) | 130 (1.2) | 497 (1.2) | 34.7 (3.8) | 31.6 (0.67) | 20.2 (0.53) | 84.9 (0.54) | 46.2 (4.9) | 116 (1.2) | 70.1 (1.1) | 302 (1.1) | 152 (7.9) | 359 (1.3) | 244 (1.3) | 897 (1.3) | 25.5 (2.8) | 37.7 (0.51) | 22.6 (0.36) | 107 (0.47) | 46.6 (4.8) | 170 (1.2) | 114 (1) | 537 (1.2) | 143 (6.9) | 688 (1.5) | 500 (1.3) | 1.76e+03 (1.3) | 25.6 (2.8) | 57.8 (0.48) | 39.5 (0.36) | 183 (0.45) |

**dac** (noise A/A at most 2%)

| | build, n = 100000 | access, n = 100000 | build, n = 1000000 | access, n = 1000000 | build, n = 10000000 | access, n = 10000000 |
|---|---|---|---|---|---|---|
| ADS::DirectAccessCodes | 5.32 | 5.93 | 5.43 | 7.45 | 5.46 | 11.8 |
| ADS::DirectAccessCodes uncapped | 6.23 (1.2) | 7.74 (1.3) | 6.34 (1.2) | 9.88 (1.3) | 6.35 (1.2) | 15.4 (1.3) |
| ADS::DirectAccessCodes h=2 | 2.98 (0.56) | 2.77 (0.47) | 3.1 (0.57) | 3.32 (0.45) | 3.15 (0.58) | 5.29 (0.45) |
| ADS::DirectAccessCodes b=4 | 5.8 (1.1) | 8.92 (1.5) | 5.95 (1.1) | 12.8 (1.7) | 6.08 (1.1) | 20.3 (1.7) |
| ADS::DirectAccessCodes b=8 | 2.63 (0.49) | 2.65 (0.45) | 2.75 (0.51) | 3.27 (0.44) | 2.87 (0.53) | 5.54 (0.47) |
| sdsl::dac_vector<4> | 10.2 (1.9) | 15.7 (2.6) | 10.5 (1.9) | 17.4 (2.3) | 10.4 (1.9) | 24.6 (2.1) |
| sdsl::dac_vector<8> | 2.64 (0.5) | 3.22 (0.54) | 2.96 (0.55) | 3.85 (0.52) | 2.94 (0.54) | 5.48 (0.47) |

**bitvector** (noise A/A at most 5%)

| | build 50%, n = 100000 | build+select 50%, n = 100000 | rank1 50%, n = 100000 | select1 50%, n = 100000 | select0 50%, n = 100000 | build 10%, n = 100000 | build+select 10%, n = 100000 | rank1 10%, n = 100000 | select1 10%, n = 100000 | select0 10%, n = 100000 | build 1%, n = 100000 | build+select 1%, n = 100000 | rank1 1%, n = 100000 | select1 1%, n = 100000 | select0 1%, n = 100000 | build 50%, n = 1000000 | build+select 50%, n = 1000000 | rank1 50%, n = 1000000 | select1 50%, n = 1000000 | select0 50%, n = 1000000 | build 10%, n = 1000000 | build+select 10%, n = 1000000 | rank1 10%, n = 1000000 | select1 10%, n = 1000000 | select0 10%, n = 1000000 | build 1%, n = 1000000 | build+select 1%, n = 1000000 | rank1 1%, n = 1000000 | select1 1%, n = 1000000 | select0 1%, n = 1000000 | build 50%, n = 10000000 | build+select 50%, n = 10000000 | rank1 50%, n = 10000000 | select1 50%, n = 10000000 | select0 50%, n = 10000000 | build 10%, n = 10000000 | build+select 10%, n = 10000000 | rank1 10%, n = 10000000 | select1 10%, n = 10000000 | select0 10%, n = 10000000 | build 1%, n = 10000000 | build+select 1%, n = 10000000 | rank1 1%, n = 10000000 | select1 1%, n = 10000000 | select0 1%, n = 10000000 | build 50%, n = 100000000 | build+select 50%, n = 100000000 | rank1 50%, n = 100000000 | select1 50%, n = 100000000 | select0 50%, n = 100000000 | build 10%, n = 100000000 | build+select 10%, n = 100000000 | rank1 10%, n = 100000000 | select1 10%, n = 100000000 | select0 10%, n = 100000000 | build 1%, n = 100000000 | build+select 1%, n = 100000000 | rank1 1%, n = 100000000 | select1 1%, n = 100000000 | select0 1%, n = 100000000 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| ADS::RankSelect | 4.31 | 4.27 | 1.37 | 8.39 | 9.03 | 3.95 | 3.94 | 1.37 | 10.2 | 9.81 | 3.88 | 3.86 | 1.37 | 1.06 | 9.04 | 4.09 | 4.09 | 1.42 | 9.52 | 10.1 | 3.78 | 3.78 | 1.42 | 11.2 | 10.8 | 3.66 | 3.65 | 1.42 | 1.08 | 10.2 | 4.83 | 4.83 | 2.32 | 11.7 | 12.4 | 5.38 | 5.37 | 2.32 | 13.5 | 13.2 | 8.06 | 8.03 | 2.31 | 1.19 | 12.3 | 5.01 | 5.01 | 3.95 | 15.7 | 16.4 | 5.54 | 5.54 | 3.95 | 17.7 | 17.4 | 8.15 | 8.16 | 3.96 | 2.25 | 16.5 |
| ADS::RankSelect lazy | 0.634 (0.15) | 4.59 (1.1) | 1.37 (1) | 9.4 (1.1) | 9.85 (1.1) | 0.634 (0.16) | 4.23 (1.1) | 1.36 (0.99) | 11.3 (1.1) | 10.5 (1.1) | 0.634 (0.16) | 4.88 (1.3) | 1.36 (0.99) | 1.32 (1.2) | 9.88 (1.1) | 0.645 (0.16) | 4.13 (1) | 1.42 (1) | 10.6 (1.1) | 11.1 (1.1) | 0.645 (0.17) | 3.84 (1) | 1.43 (1) | 12.4 (1.1) | 11.8 (1.1) | 0.646 (0.18) | 4.5 (1.2) | 1.42 (1) | 1.35 (1.2) | 11.1 (1.1) | 0.608 (0.13) | 5.24 (1.1) | 2.33 (1) | 12.9 (1.1) | 13.9 (1.1) | 0.606 (0.11) | 5.62 (1) | 2.32 (1) | 14.9 (1.1) | 14.5 (1.1) | 0.607 (0.075) | 8.14 (1) | 2.32 (1) | 1.52 (1.3) | 13.9 (1.1) | 0.617 (0.12) | 5.36 (1.1) | 4.19 (1.1) | 17.1 (1.1) | 18.7 (1.1) | 0.622 (0.11) | 5.74 (1) | 4.21 (1.1) | 19.3 (1.1) | 19.5 (1.1) | 0.622 (0.076) | 8.13 (1) | 4.28 (1.1) | 2.65 (1.2) | 18.7 (1.1) |
| ADS::CompactRankSelect | 0.487 (0.11) | 0.499 (0.12) | 5.73 (4.2) | 20.4 (2.4) | 22.4 (2.5) | 0.487 (0.12) | 0.506 (0.13) | 5.77 (4.2) | 30.3 (3) | 21.2 (2.2) | 0.506 (0.13) | 0.512 (0.13) | 5.73 (4.2) | 37 (35) | 16.3 (1.8) | 0.444 (0.11) | 0.446 (0.11) | 5.69 (4) | 19.8 (2.1) | 23.3 (2.3) | 0.445 (0.12) | 0.447 (0.12) | 5.68 (4) | 30.6 (2.7) | 22 (2) | 0.446 (0.12) | 0.449 (0.12) | 5.68 (4) | 46.4 (43) | 21.3 (2.1) | 0.357 (0.074) | 0.356 (0.074) | 5.88 (2.5) | 26.2 (2.2) | 29.5 (2.4) | 0.353 (0.066) | 0.353 (0.066) | 5.89 (2.5) | 36.5 (2.7) | 28.6 (2.2) | 0.354 (0.044) | 0.354 (0.044) | 5.9 (2.6) | 53.1 (45) | 28.1 (2.3) | 0.362 (0.072) | 0.36 (0.072) | 6.95 (1.8) | 36.1 (2.3) | 40 (2.4) | 0.368 (0.066) | 0.367 (0.066) | 6.96 (1.8) | 44.6 (2.5) | 39.9 (2.3) | 0.368 (0.045) | 0.367 (0.045) | 6.97 (1.8) | 63.6 (28) | 39.7 (2.4) |
| ADS::TinyRankSelect | 0.64 (0.15) | 0.576 (0.13) | 7.89 (5.8) | 36.2 (4.3) | 44.1 (4.9) | 0.595 (0.15) | 0.576 (0.15) | 7.9 (5.8) | 36 (3.5) | 44 (4.5) | 0.595 (0.15) | 0.595 (0.15) | 7.9 (5.8) | 37.4 (35) | 44.3 (4.9) | 0.36 (0.088) | 0.352 (0.086) | 8.05 (5.7) | 35.9 (3.8) | 45.8 (4.5) | 0.355 (0.094) | 0.355 (0.094) | 8.04 (5.7) | 41.8 (3.7) | 49.8 (4.6) | 0.353 (0.097) | 0.351 (0.096) | 8.05 (5.7) | 42.3 (39) | 44.8 (4.4) | 0.294 (0.061) | 0.294 (0.061) | 9.35 (4) | 44.1 (3.8) | 54.7 (4.4) | 0.334 (0.062) | 0.303 (0.056) | 9.33 (4) | 45.8 (3.4) | 56.8 (4.3) | 0.317 (0.039) | 0.3 (0.037) | 9.32 (4) | 45.8 (39) | 55.6 (4.5) | 0.33 (0.066) | 0.328 (0.065) | 11.2 (2.8) | 54.6 (3.5) | 66 (4) | 0.337 (0.061) | 0.33 (0.06) | 11.3 (2.9) | 53.8 (3) | 69.5 (4) | 0.334 (0.041) | 0.334 (0.041) | 11.2 (2.8) | 53.9 (24) | 68.9 (4.2) |
| ADS::TinyRankSelect<1024> | 0.666 (0.15) | 0.64 (0.15) | 5.75 (4.2) | 37.3 (4.4) | 39.7 (4.4) | 0.666 (0.17) | 0.621 (0.16) | 5.75 (4.2) | 34 (3.3) | 35.1 (3.6) | 0.647 (0.17) | 0.64 (0.17) | 5.75 (4.2) | 37.1 (35) | 34.5 (3.8) | 0.417 (0.1) | 0.412 (0.1) | 5.79 (4.1) | 32.5 (3.4) | 37.2 (3.7) | 0.411 (0.11) | 0.412 (0.11) | 5.78 (4.1) | 36.3 (3.2) | 40.7 (3.8) | 0.409 (0.11) | 0.409 (0.11) | 5.78 (4.1) | 36.8 (34) | 36.8 (3.6) | 0.359 (0.074) | 0.359 (0.074) | 6.92 (3) | 37.5 (3.2) | 43.6 (3.5) | 0.357 (0.066) | 0.356 (0.066) | 6.92 (3) | 39 (2.9) | 45.2 (3.4) | 0.355 (0.044) | 0.356 (0.044) | 6.91 (3) | 39.1 (33) | 44.7 (3.6) | 0.387 (0.077) | 0.386 (0.077) | 8.59 (2.2) | 47.9 (3) | 53.8 (3.3) | 0.392 (0.071) | 0.388 (0.07) | 8.62 (2.2) | 47.8 (2.7) | 55.4 (3.2) | 0.394 (0.048) | 0.388 (0.048) | 8.61 (2.2) | 47.8 (21) | 55.1 (3.3) |
| ADS::InterleavedRankSelect | 0.852 (0.2) | 0.845 (0.2) | 3.27 (2.4) | 17.6 (2.1) | 18.5 (2) | 0.858 (0.22) | 0.852 (0.22) | 3.27 (2.4) | 19.1 (1.9) | 18.5 (1.9) | 0.948 (0.24) | 0.832 (0.22) | 3.27 (2.4) | 25.1 (24) | 18.5 (2) | 0.683 (0.17) | 0.68 (0.17) | 3.27 (2.3) | 19 (2) | 20 (2) | 0.678 (0.18) | 0.676 (0.18) | 3.27 (2.3) | 22.3 (2) | 19.7 (1.8) | 0.683 (0.19) | 0.678 (0.19) | 3.28 (2.3) | 31.3 (29) | 19.6 (1.9) | 0.678 (0.14) | 0.68 (0.14) | 3.46 (1.5) | 22.6 (1.9) | 24 (1.9) | 0.682 (0.13) | 0.681 (0.13) | 3.45 (1.5) | 27.5 (2) | 23.9 (1.8) | 0.674 (0.084) | 0.674 (0.084) | 3.45 (1.5) | 40.5 (34) | 23.9 (1.9) | 0.716 (0.14) | 0.715 (0.14) | 4.58 (1.2) | 28.6 (1.8) | 30.9 (1.9) | 0.7 (0.13) | 0.697 (0.13) | 4.66 (1.2) | 33 (1.9) | 31 (1.8) | 0.674 (0.083) | 0.675 (0.083) | 4.65 (1.2) | 52.2 (23) | 31.2 (1.9) |
| sdsl::rank_support_v+mcl | 13.3 (3.1) | 13.2 (3.1) | 1.55 (1.1) | 14.5 (1.7) | 14.4 (1.6) | 16.2 (4.1) | 16.1 (4.1) | 1.54 (1.1) | 16.1 (1.6) | 13.8 (1.4) | 53.4 (14) | 53 (14) | 1.55 (1.1) | 4.91 (4.6) | 13.9 (1.5) | 10.7 (2.6) | 9.46 (2.3) | 1.66 (1.2) | 16 (1.7) | 16 (1.6) | 11.6 (3.1) | 10.1 (2.7) | 1.66 (1.2) | 20.3 (1.8) | 15.6 (1.4) | 52.6 (14) | 52.4 (14) | 1.66 (1.2) | 5.07 (4.7) | 15.7 (1.5) | 16.8 (3.5) | 16.8 (3.5) | 2.69 (1.2) | 20.7 (1.8) | 20.7 (1.7) | 11.7 (2.2) | 11.8 (2.2) | 2.66 (1.1) | 26.5 (2) | 20.9 (1.6) | 51.5 (6.4) | 51.5 (6.4) | 2.68 (1.2) | 5.78 (4.9) | 20.7 (1.7) | 16.5 (3.3) | 16.5 (3.3) | 4.52 (1.1) | 31 (2) | 31.1 (1.9) | 11.7 (2.1) | 11.7 (2.1) | 4.46 (1.1) | 38.3 (2.2) | 31.4 (1.8) | 9.25 (1.1) | 9.24 (1.1) | 4.55 (1.1) | 60.4 (27) | 31.5 (1.9) |
| sdsl::rank_support_v5+mcl | 13.8 (3.2) | 13.6 (3.2) | 9.88 (7.2) | 14.9 (1.8) | 14.3 (1.6) | 16.7 (4.2) | 16.4 (4.1) | 9.88 (7.2) | 16.2 (1.6) | 14.3 (1.5) | 53.5 (14) | 52.9 (14) | 9.87 (7.2) | 4.97 (4.7) | 13.8 (1.5) | 11 (2.7) | 9.82 (2.4) | 9.72 (6.8) | 16.2 (1.7) | 16.1 (1.6) | 11.7 (3.1) | 10.7 (2.8) | 9.72 (6.8) | 20.4 (1.8) | 15.7 (1.4) | 52.6 (14) | 52.6 (14) | 9.72 (6.8) | 5.13 (4.8) | 15.7 (1.5) | 17.1 (3.5) | 17.1 (3.6) | 9.93 (4.3) | 20.9 (1.8) | 20.7 (1.7) | 12 (2.2) | 12 (2.2) | 9.91 (4.3) | 26.7 (2) | 20.7 (1.6) | 51.9 (6.4) | 51.8 (6.5) | 9.91 (4.3) | 5.81 (4.9) | 20.8 (1.7) | 16.8 (3.3) | 16.8 (3.3) | 11.7 (2.9) | 31.2 (2) | 31.1 (1.9) | 12 (2.2) | 11.9 (2.2) | 11.6 (2.9) | 38.4 (2.2) | 31.6 (1.8) | 9.47 (1.2) | 9.47 (1.2) | 11.7 (2.9) | 60.6 (27) | 31.5 (1.9) |
| sdsl::rank_support_v5 | 1.6 (0.37) | 1.58 (0.37) | 9.85 (7.2) |  |  | 1.58 (0.4) | 1.58 (0.4) | 9.85 (7.2) |  |  | 1.59 (0.41) | 1.59 (0.41) | 9.84 (7.2) |  |  | 1.56 (0.38) | 1.56 (0.38) | 9.71 (6.8) |  |  | 1.56 (0.41) | 1.56 (0.41) | 9.71 (6.8) |  |  | 1.56 (0.43) | 1.56 (0.43) | 9.72 (6.8) |  |  | 1.56 (0.32) | 1.56 (0.32) | 9.92 (4.3) |  |  | 1.56 (0.29) | 1.56 (0.29) | 9.91 (4.3) |  |  | 1.56 (0.19) | 1.56 (0.19) | 9.91 (4.3) |  |  | 1.6 (0.32) | 1.6 (0.32) | 11.7 (3) |  |  | 1.6 (0.29) | 1.6 (0.29) | 11.7 (3) |  |  | 1.6 (0.2) | 1.6 (0.2) | 11.7 (3) |  |  |
| sux::Rank9Sel+SimpleSelect | 1.89e+03 (4.4e+02) | 1.89e+03 (4.4e+02) | 1.52 (1.1) | 7.7 (0.92) | 10.4 (1.1) | 777 (2e+02) | 770 (2e+02) | 1.52 (1.1) | 9.09 (0.89) | 8.31 (0.85) | 428 (1.1e+02) | 426 (1.1e+02) | 1.52 (1.1) | 8.83 (8.3) | 7.8 (0.86) | 1.88e+03 (4.6e+02) | 1.87e+03 (4.6e+02) | 1.64 (1.2) | 8.58 (0.9) | 11.4 (1.1) | 736 (1.9e+02) | 737 (2e+02) | 1.64 (1.2) | 9.96 (0.89) | 9.25 (0.85) | 427 (1.2e+02) | 427 (1.2e+02) | 1.65 (1.2) | 9.87 (9.1) | 8.71 (0.85) | 1.87e+03 (3.9e+02) | 1.86e+03 (3.9e+02) | 2.72 (1.2) | 14.4 (1.2) | 14.3 (1.2) | 724 (1.3e+02) | 720 (1.3e+02) | 2.73 (1.2) | 12.2 (0.9) | 11.7 (0.89) | 425 (53) | 426 (53) | 2.72 (1.2) | 11.9 (10) | 11 (0.89) | 1.87e+03 (3.7e+02) | 1.87e+03 (3.7e+02) | 4.71 (1.2) | 19.1 (1.2) | 19.6 (1.2) | 717 (1.3e+02) | 716 (1.3e+02) | 4.69 (1.2) | 16 (0.9) | 15.7 (0.9) | 425 (52) | 425 (52) | 4.71 (1.2) | 15.5 (6.9) | 15.5 (0.94) |
| sux::Rank9Sel | 424 (98) | 423 (99) | 1.52 (1.1) | 8.76 (1) |  | 136 (34) | 134 (34) | 1.52 (1.1) | 12.5 (1.2) |  | 65.7 (17) | 65.4 (17) | 1.52 (1.1) | 2.41 (2.3) |  | 450 (1.1e+02) | 450 (1.1e+02) | 1.65 (1.2) | 10.1 (1.1) |  | 148 (39) | 147 (39) | 1.65 (1.2) | 13.9 (1.2) |  | 69.3 (19) | 69.3 (19) | 1.65 (1.2) | 2.26 (2.1) |  | 448 (93) | 449 (93) | 2.73 (1.2) | 15.9 (1.4) |  | 144 (27) | 145 (27) | 2.72 (1.2) | 20.2 (1.5) |  | 69.4 (8.6) | 69.4 (8.6) | 2.72 (1.2) | 2.46 (2.1) |  | 448 (90) | 448 (89) | 4.52 (1.1) | 28.2 (1.8) |  | 145 (26) | 146 (26) | 4.52 (1.1) | 36.2 (2) |  | 70 (8.6) | 70.2 (8.6) | 4.52 (1.1) | 3.5 (1.6) |  |
| pasta::FlatRankSelect | 0.506 (0.12) | 0.512 (0.12) | 10.1 (7.4) | 29 (3.5) | 38.8 (4.3) | 0.493 (0.12) | 0.506 (0.13) | 10.1 (7.3) | 33.5 (3.3) | 34 (3.5) | 0.487 (0.13) | 0.493 (0.13) | 10.1 (7.3) | 34.6 (33) | 30.2 (3.3) | 0.528 (0.13) | 0.527 (0.13) | 10 (7.1) | 30 (3.1) | 39.5 (3.9) | 0.527 (0.14) | 0.529 (0.14) | 10 (7.1) | 35.8 (3.2) | 34.8 (3.2) | 0.529 (0.14) | 0.526 (0.14) | 10 (7.1) | 74.9 (69) | 34.4 (3.4) | 0.48 (0.099) | 0.481 (0.1) | 10.1 (4.4) | 35.6 (3.1) | 45.6 (3.7) | 0.509 (0.095) | 0.492 (0.092) | 10.1 (4.4) | 41.6 (3.1) | 41 (3.1) | 0.508 (0.063) | 0.491 (0.061) | 10.1 (4.4) | 89.3 (75) | 40.6 (3.3) | 0.514 (0.1) | 0.514 (0.1) | 11.4 (2.9) | 45.8 (2.9) | 64 (3.9) | 0.515 (0.093) | 0.516 (0.093) | 11.5 (2.9) | 52.1 (2.9) | 57.8 (3.3) | 0.519 (0.064) | 0.516 (0.063) | 11.5 (2.9) | 107 (48) | 56.9 (3.5) |
| pasta::FlatRankSelect intrinsics | 0.506 (0.12) | 0.499 (0.12) | 10 (7.3) | 27 (3.2) | 34.7 (3.8) | 0.519 (0.13) | 0.493 (0.13) | 10 (7.3) | 31.9 (3.1) | 29.6 (3) | 0.499 (0.13) | 0.499 (0.13) | 10 (7.3) | 33.3 (31) | 26.2 (2.9) | 0.466 (0.11) | 0.462 (0.11) | 9.99 (7) | 28.1 (3) | 35.9 (3.5) | 0.464 (0.12) | 0.463 (0.12) | 9.99 (7) | 34.2 (3) | 30.7 (2.8) | 0.462 (0.13) | 0.463 (0.13) | 9.99 (7) | 72.8 (67) | 30.2 (3) | 0.483 (0.1) | 0.482 (0.1) | 10.1 (4.4) | 33.6 (2.9) | 42.3 (3.4) | 0.507 (0.094) | 0.491 (0.091) | 10.1 (4.4) | 40.1 (3) | 37.5 (2.8) | 0.482 (0.06) | 0.482 (0.06) | 10.1 (4.4) | 88.3 (74) | 37.2 (3) | 0.515 (0.1) | 0.513 (0.1) | 11.4 (2.9) | 43.1 (2.7) | 61.9 (3.8) | 0.517 (0.093) | 0.517 (0.093) | 11.3 (2.9) | 50.2 (2.8) | 53 (3.1) | 0.516 (0.063) | 0.514 (0.063) | 11.4 (2.9) | 108 (48) | 53.6 (3.3) |
| pasta::WideRankSelect | 0.653 (0.15) | 0.659 (0.15) | 8.94 (6.5) | 52.6 (6.3) | 176 (20) | 0.685 (0.17) | 0.647 (0.16) | 8.95 (6.5) | 48.4 (4.8) | 55.6 (5.7) | 0.647 (0.17) | 0.634 (0.16) | 8.95 (6.5) | 47.5 (45) | 54.9 (6.1) | 0.641 (0.16) | 0.64 (0.16) | 8.99 (6.3) | 67.8 (7.1) | 83 (8.2) | 0.635 (0.17) | 0.636 (0.17) | 8.99 (6.3) | 62.2 (5.5) | 71 (6.6) | 0.634 (0.17) | 0.632 (0.17) | 8.99 (6.3) | 61.7 (57) | 70.9 (7) | 0.617 (0.13) | 0.617 (0.13) | 9.15 (3.9) | 100 (8.6) | 116 (9.3) | 0.613 (0.11) | 0.613 (0.11) | 9.14 (3.9) | 94 (7) | 113 (8.6) | 0.608 (0.075) | 0.608 (0.076) | 9.16 (4) | 93.9 (79) | 113 (9.2) | 0.664 (0.13) | 0.663 (0.13) | 9.9 (2.5) | 374 (24) | 535 (33) | 0.662 (0.12) | 0.661 (0.12) | 9.95 (2.5) | 351 (20) | 524 (30) | 0.651 (0.08) | 0.655 (0.08) | 9.95 (2.5) | 359 (1.6e+02) | 522 (32) |
| succinct::rs_bit_vector | 2.29 (0.53) | 2.11 (0.49) | 1.63 (1.2) | 15.6 (1.9) | 16.6 (1.8) | 2.09 (0.53) | 2.11 (0.54) | 1.63 (1.2) | 21.6 (2.1) | 13.9 (1.4) | 2.07 (0.53) | 2.08 (0.54) | 1.63 (1.2) | 28.8 (27) | 14 (1.6) | 1.81 (0.44) | 1.8 (0.44) | 1.75 (1.2) | 17.7 (1.9) | 18.4 (1.8) | 1.83 (0.48) | 1.81 (0.48) | 1.75 (1.2) | 23.6 (2.1) | 16 (1.5) | 1.81 (0.49) | 1.81 (0.5) | 1.75 (1.2) | 30.9 (29) | 16.2 (1.6) | 1.87 (0.39) | 1.84 (0.38) | 2.79 (1.2) | 25.9 (2.2) | 27.2 (2.2) | 1.89 (0.35) | 1.88 (0.35) | 2.78 (1.2) | 32.7 (2.4) | 25 (1.9) | 1.87 (0.23) | 1.86 (0.23) | 2.78 (1.2) | 45.4 (38) | 25.2 (2) | 1.88 (0.38) | 1.88 (0.38) | 4.57 (1.2) | 40.3 (2.6) | 42.7 (2.6) | 1.89 (0.34) | 1.89 (0.34) | 4.57 (1.2) | 48.4 (2.7) | 40.4 (2.3) | 1.87 (0.23) | 1.85 (0.23) | 4.56 (1.2) | 80.9 (36) | 40.8 (2.5) |

**rrr** (no A/A run: the noise is that of the other tables)

| | build 50%, n = 100000 | rank1 50%, n = 100000 | select1 50%, n = 100000 | select0 50%, n = 100000 | build 10%, n = 100000 | rank1 10%, n = 100000 | select1 10%, n = 100000 | select0 10%, n = 100000 | build 1%, n = 100000 | rank1 1%, n = 100000 | select1 1%, n = 100000 | select0 1%, n = 100000 | build 50%, n = 1000000 | rank1 50%, n = 1000000 | select1 50%, n = 1000000 | select0 50%, n = 1000000 | build 10%, n = 1000000 | rank1 10%, n = 1000000 | select1 10%, n = 1000000 | select0 10%, n = 1000000 | build 1%, n = 1000000 | rank1 1%, n = 1000000 | select1 1%, n = 1000000 | select0 1%, n = 1000000 | build 50%, n = 10000000 | rank1 50%, n = 10000000 | select1 50%, n = 10000000 | select0 50%, n = 10000000 | build 10%, n = 10000000 | rank1 10%, n = 10000000 | select1 10%, n = 10000000 | select0 10%, n = 10000000 | build 1%, n = 10000000 | rank1 1%, n = 10000000 | select1 1%, n = 10000000 | select0 1%, n = 10000000 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| ADS::RRRBitVector | 26.8 | 127 | 162 | 197 | 12.4 | 124 | 105 | 123 | 7.34 | 61.4 | 88.5 | 91.8 | 34.8 | 130 | 218 | 290 | 18.2 | 126 | 140 | 179 | 7.91 | 60.9 | 115 | 120 | 34.5 | 141 | 252 | 332 | 20.1 | 133 | 168 | 213 | 12.5 | 61.9 | 138 | 148 |
| sdsl::rrr_vector<63> | 193 (7.2) | 158 (1.2) | 218 (1.3) | 209 (1.1) | 59 (4.8) | 108 (0.87) | 167 (1.6) | 133 (1.1) | 19.5 (2.7) | 50.6 (0.82) | 86.8 (0.98) | 113 (1.2) | 203 (5.8) | 192 (1.5) | 269 (1.2) | 275 (0.95) | 78.7 (4.3) | 135 (1.1) | 226 (1.6) | 168 (0.94) | 26.2 (3.3) | 51.2 (0.84) | 126 (1.1) | 137 (1.1) | 203 (5.9) | 204 (1.5) | 312 (1.2) | 320 (0.96) | 79.2 (3.9) | 140 (1.1) | 257 (1.5) | 197 (0.93) | 27.3 (2.2) | 56.1 (0.91) | 159 (1.1) | 161 (1.1) |

**entropy** (noise A/A at most 2%)

| | encode text, n = 100000 | decode text, n = 100000 | encode skewed, n = 100000 | decode skewed, n = 100000 | encode text, n = 1000000 | decode text, n = 1000000 | encode skewed, n = 1000000 | decode skewed, n = 1000000 | encode text, n = 10000000 | decode text, n = 10000000 | encode skewed, n = 10000000 | decode skewed, n = 10000000 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| ADS::huffmanCompress | 0.985 | 0.585 | 0.995 | 0.442 | 0.954 | 0.508 | 0.971 | 0.377 | 0.95 | 0.496 | 0.97 | 0.36 |
| ADS::ransCompress | 2.27 (2.3) | 1.38 (2.4) | 2.21 (2.2) | 1.5 (3.4) | 2.26 (2.4) | 2.09 (4.1) | 2.21 (2.3) | 2.07 (5.5) | 2.27 (2.4) | 2.1 (4.2) | 2.21 (2.3) | 2.07 (5.7) |
| ADS::tansCompress | 1.48 (1.5) | 1.03 (1.8) | 1.49 (1.5) | 1.03 (2.3) | 1.45 (1.5) | 1 (2) | 1.46 (1.5) | 1 (2.7) | 1.44 (1.5) | 1 (2) | 1.46 (1.5) | 1 (2.8) |
| ADS::CanonicalHuffman | 15.7 (16) | 6.09 (10) | 9.32 (9.4) | 8.96 (20) | 16.3 (17) | 6.75 (13) | 9.39 (9.7) | 9.08 (24) |  |  |  |  |
| ADS::arithmeticEncode | 47.8 (49) | 41.3 (71) | 24.1 (24) | 22.1 (50) | 49 (51) | 41.2 (81) | 24.8 (25) | 22.1 (59) |  |  |  |  |
| ryg_rans | 2.64 (2.7) | 3.1 (5.3) | 3.31 (3.3) | 3.16 (7.2) | 2.94 (3.1) | 3.49 (6.9) | 3.83 (3.9) | 3.63 (9.6) | 2.94 (3.1) | 3.49 (7) | 3.84 (4) | 3.63 (10) |
| huff0 | 0.86 (0.87) | 0.474 (0.81) | 0.94 (0.94) | 0.45 (1) | 0.868 (0.91) | 0.468 (0.92) | 0.935 (0.96) | 0.459 (1.2) | 0.867 (0.91) | 0.468 (0.94) | 0.932 (0.96) | 0.458 (1.3) |
| FSE | 1.74 (1.8) | 1.34 (2.3) | 1.84 (1.8) | 1.71 (3.9) | 1.74 (1.8) | 1.35 (2.7) | 1.83 (1.9) | 1.54 (4.1) | 1.75 (1.8) | 1.35 (2.7) | 1.83 (1.9) | 1.48 (4.1) |

**integers** (noise A/A at most 1%)

| | encode vbyte, n = 100000 | decode vbyte, n = 100000 | encode packed, n = 100000 | decode packed, n = 100000 | encode sorted, n = 100000 | decode sorted, n = 100000 | encode gamma, n = 100000 | decode gamma, n = 100000 | encode delta, n = 100000 | decode delta, n = 100000 | encode vbyte, n = 1000000 | decode vbyte, n = 1000000 | encode packed, n = 1000000 | decode packed, n = 1000000 | encode sorted, n = 1000000 | decode sorted, n = 1000000 | encode gamma, n = 1000000 | decode gamma, n = 1000000 | encode delta, n = 1000000 | decode delta, n = 1000000 | encode vbyte, n = 10000000 | decode vbyte, n = 10000000 | encode packed, n = 10000000 | decode packed, n = 10000000 | encode sorted, n = 10000000 | decode sorted, n = 10000000 | encode fastlanes for, n = 100000 | decode fastlanes for, n = 100000 | encode fastlanes delta, n = 100000 | decode fastlanes delta, n = 100000 | encode fastlanes rle, n = 100000 | decode fastlanes rle, n = 100000 | encode fastlanes for, n = 1000000 | decode fastlanes for, n = 1000000 | encode fastlanes delta, n = 1000000 | decode fastlanes delta, n = 1000000 | encode fastlanes rle, n = 1000000 | decode fastlanes rle, n = 1000000 | encode fastlanes for, n = 10000000 | decode fastlanes for, n = 10000000 | encode fastlanes delta, n = 10000000 | decode fastlanes delta, n = 10000000 | encode fastlanes rle, n = 10000000 | decode fastlanes rle, n = 10000000 | encode gamma, n = 10000000 | decode gamma, n = 10000000 | encode delta, n = 10000000 | decode delta, n = 10000000 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| ADS::encodeVByte | 3.22 | 1.38 |  |  |  |  |  |  |  |  | 3.46 | 1.69 |  |  |  |  |  |  |  |  | 3.48 | 3.62 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |
| ADS::streamVByteEncode | 0.265 (0.082) | 0.193 (0.14) |  |  |  |  |  |  |  |  | 0.27 (0.078) | 0.205 (0.12) |  |  |  |  |  |  |  |  | 0.958 (0.28) | 2.1 (0.58) |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |
| streamvbyte | 0.288 (0.089) | 0.169 (0.12) |  |  |  |  |  |  |  |  | 0.288 (0.083) | 0.176 (0.1) |  |  |  |  |  |  |  |  | 2.69 (0.77) | 2.09 (0.58) |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |
| ADS::binaryPack |  |  | 0.259 | 0.174 | 0.378 | 0.144 |  |  |  |  |  |  | 0.278 | 0.178 | 0.386 | 0.141 |  |  |  |  |  |  | 0.316 | 1.99 | 1.12 | 2 | 0.382 | 0.0745 | 0.385 | 0.0935 | 0.596 | 0.103 | 0.392 | 0.0791 | 0.384 | 0.0965 | 0.612 | 0.112 | 0.436 | 0.135 | 1.13 | 0.135 | 0.665 | 0.181 |  |  |  |  |
| ADS::patchedPack |  |  | 1.39 | 0.156 | 1.9 | 0.229 |  |  |  |  |  |  | 1.7 | 0.173 | 1.96 | 0.233 |  |  |  |  |  |  | 6.09 | 2.04 | 6.44 | 2.11 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |
| FastPFor::simdbinarypacking |  |  | 0.298 | 0.109 | 0.337 | 0.174 |  |  |  |  |  |  | 0.227 | 0.116 | 0.343 | 0.182 |  |  |  |  |  |  | 4.24 | 2.05 | 4.35 | 2.13 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |
| FastPFor::simdfastpfor128 |  |  | 1.46 | 0.117 | 1.77 | 0.176 |  |  |  |  |  |  | 1.57 | 0.138 | 1.81 | 0.186 |  |  |  |  |  |  | 5.59 | 2.09 | 5.84 | 2.17 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |
| ADS::encodeGamma |  |  |  |  |  |  | 5.24 | 6.92 |  |  |  |  |  |  |  |  | 5.34 | 6.93 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 5.36 | 8.93 |  |  |
| sdsl::elias_gamma |  |  |  |  |  |  | 7.72 | 8.23 |  |  |  |  |  |  |  |  | 7.78 | 8.28 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 9.83 | 12.2 |  |  |
| ADS::encodeDelta |  |  |  |  |  |  |  |  | 8.44 | 13.6 |  |  |  |  |  |  |  |  | 8.48 | 13.6 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 8.51 | 15.6 |
| sdsl::elias_delta |  |  |  |  |  |  |  |  | 9.4 | 11.8 |  |  |  |  |  |  |  |  | 9.46 | 11.9 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 11.5 | 15.8 |
| ADS::fastLanesEncode |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 1.24 | 0.0897 | 0.453 | 0.352 | 1.1 | 0.921 | 1.8 | 0.0932 | 0.462 | 0.356 | 1.19 | 0.933 | 1.81 | 0.167 | 0.473 | 0.415 | 1.18 | 0.93 |  |  |  |  |
| FastLanes |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 1.25 | 0.0686 | 0.613 | 0.275 |  |  | 2.48 | 0.0879 | 0.624 | 0.293 |  |  | 2.54 | 0.157 | 0.751 | 0.425 |  |  |  |  |  |  |

**columnar** (no A/A run: the noise is that of the other tables)

| | encode strings, n = 100000 | decode strings, n = 100000 | access strings, n = 100000 | encode floats decimals, n = 100000 | decode floats decimals, n = 100000 | encode floats reals, n = 100000 | decode floats reals, n = 100000 | encode strings, n = 1000000 | decode strings, n = 1000000 | access strings, n = 1000000 | encode floats decimals, n = 1000000 | decode floats decimals, n = 1000000 | encode floats reals, n = 1000000 | decode floats reals, n = 1000000 | encode strings, n = 10000000 | decode strings, n = 10000000 | access strings, n = 10000000 | encode floats decimals, n = 10000000 | decode floats decimals, n = 10000000 | encode floats reals, n = 10000000 | decode floats reals, n = 10000000 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| ADS::FSSTColumn | 13.8 | 0.543 | 17.4 |  |  |  |  | 4.54 | 0.94 | 21.8 |  |  |  |  | 3.73 | 0.945 | 36.7 |  |  |  |  |
| fsst | 15.4 (1.1) | 0.535 (0.99) | 25.9 (1.5) |  |  |  |  | 4.63 (1) | 1 (1.1) | 26 (1.2) |  |  |  |  | 3.6 (0.97) | 1.01 (1.1) | 38.5 (1) |  |  |  |  |
| LZ4_compress_default | 0.959 (0.069) | 0.188 (0.35) |  |  |  |  |  | 1.84 (0.41) | 0.214 (0.23) |  |  |  |  |  | 1.84 (0.49) | 0.222 (0.24) |  |  |  |  |  |
| ZSTD_compress 1 | 2.19 (0.16) | 0.664 (1.2) |  |  |  |  |  | 2.97 (0.65) | 0.66 (0.7) |  |  |  |  |  | 2.92 (0.78) | 0.671 (0.71) |  |  |  |  |  |
| ZSTD_compress 3 | 3.69 (0.27) | 0.741 (1.4) |  | 31.9 | 7 | 9.84 | 5.83 | 4.54 (1) | 0.792 (0.84) |  | 32.9 | 7.01 | 12.1 | 6 | 4.84 (1.3) | 0.816 (0.86) |  | 33.3 | 7.06 | 12.7 | 6.32 |
| ADS::alpCompress |  |  |  | 2.4 | 0.214 | 2.29 | 0.801 |  |  |  | 2.72 | 0.212 | 2.6 | 0.642 |  |  |  | 2.8 | 0.385 | 3 | 0.877 |
| alp |  |  |  | 2.75 | 0.146 | 4.33 | 0.735 |  |  |  | 2.9 | 0.174 | 4.58 | 0.759 |  |  |  | 3.72 | 0.437 | 5.68 | 1.3 |
| Chimp128 |  |  |  | 15 | 8.45 | 13.1 | 13.1 |  |  |  | 15 | 8.13 | 13.3 | 13.2 |  |  |  | 14.9 | 7.86 | 13.6 | 13.4 |

**lz** (noise A/A at most 0%)

| | parse, n = 100000 | parse unbounded, n = 100000 | decode, n = 100000 | decode zstd -1, n = 100000 | decode zstd -3, n = 100000 | decode zstd -9, n = 100000 | decode zstd -19, n = 100000 | parse, n = 1000000 | parse unbounded, n = 1000000 | decode, n = 1000000 | decode zstd -1, n = 1000000 | decode zstd -3, n = 1000000 | decode zstd -9, n = 1000000 | decode zstd -19, n = 1000000 | parse, n = 10000000 | parse unbounded, n = 10000000 | decode, n = 10000000 | decode zstd -1, n = 10000000 | decode zstd -3, n = 10000000 | decode zstd -9, n = 10000000 | decode zstd -19, n = 10000000 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| ADS::lzssParseHashed | 15.8 |  |  |  |  |  |  | 17.6 |  |  |  |  |  |  | 27.7 |  |  |  |  |  |  |
| LZ4_compress_default | 0.959 (0.061) |  |  |  |  |  |  | 1.84 (0.1) |  |  |  |  |  |  | 1.84 (0.067) |  |  |  |  |  |  |
| ADS::lz77ParseLinear |  | 27.8 |  |  |  |  |  |  | 25.5 |  |  |  |  |  |  | 41 |  |  |  |  |  |
| ADS::lzssDecode |  |  | 2.16 |  |  |  |  |  |  | 2.51 |  |  |  |  |  |  | 2.5 |  |  |  |  |
| ZSTD_decompressDCtx |  |  |  | 0.664 | 0.735 | 0.742 | 0.784 |  |  |  | 0.667 | 0.797 | 0.755 | 0.738 |  |  |  | 0.673 | 0.816 | 0.779 | 0.724 |
| ADS::lzBicriteriaParse | 442 (28) |  |  |  |  |  |  | 517 (29) |  |  |  |  |  |  |  |  |  |  |  |  |  |
| ADS::lzBicriteriaDecode |  |  | 0.247 |  |  |  |  |  |  | 0.582 |  |  |  |  |  |  | 0.569 |  |  |  |  |
| LZ4_decompress_safe |  |  | 0.188 |  |  |  |  |  |  | 0.215 |  |  |  |  |  |  | 0.223 |  |  |  |  |

**bwt** (noise A/A at most 0%)

| | text, n = 100000 | text, n = 1000000 | text, n = 10000000 |
|---|---|---|---|
| ADS::bwt | 18.2 | 16.1 | 21 |
| libsais | 13.1 (0.72) | 13.9 (0.87) | 18 (0.86) |

**fmindex** (noise A/A at most 10%)

| | build, n = 100000 | count, n = 100000 | locate, n = 100000 | build, n = 1000000 | count, n = 1000000 | locate, n = 1000000 | build, n = 10000000 | count, n = 10000000 | locate, n = 10000000 |
|---|---|---|---|---|---|---|---|---|---|
| ADS::FMIndex | 23.3 | 210 | 261 | 21.1 | 230 | 423 | 25.9 | 286 | 1.04e+03 |
| ADS::HuffmanFMIndex | 38.6 (1.7) | 241 (1.1) | 420 (1.6) | 34.4 (1.6) | 318 (1.4) | 712 (1.7) | 40.8 (1.6) | 565 (2) | 1.57e+03 (1.5) |
| ADS::HuffmanFMIndex compact | 38.1 (1.6) | 501 (2.4) | 766 (2.9) | 34.1 (1.6) | 594 (2.6) | 1.09e+03 (2.6) | 40.6 (1.6) | 834 (2.9) | 1.98e+03 (1.9) |
| sdsl::csa_wt<wt_huff> | 74.7 (3.2) | 272 (1.3) | 823 (3.1) | 58.2 (2.8) | 335 (1.5) | 1.4e+03 (3.3) | 70.3 (2.7) | 585 (2) | 3.3e+03 (3.2) |

**rindex** (noise A/A at most 1%)

| | build, n = 100000 | count, n = 100000 | locate, n = 100000 | build, n = 1000000 | count, n = 1000000 | locate, n = 1000000 | build, n = 10000000 | count, n = 10000000 | locate, n = 10000000 |
|---|---|---|---|---|---|---|---|---|---|
| ADS::RIndex | 17.3 | 1.14e+03 | 55.9 | 18.8 | 1.46e+03 | 73.1 | 24 | 1.77e+03 | 89.5 |
| ADS::HuffmanFMIndex | 27.4 (1.6) | 213 (0.19) | 307 (5.5) | 28.5 (1.5) | 313 (0.21) | 434 (5.9) | 34.1 (1.4) | 562 (0.32) | 512 (5.7) |
| sdsl::csa_wt<wt_huff> | 55 (3.2) | 239 (0.21) | 737 (13) | 41.6 (2.2) | 334 (0.23) | 1.13e+03 (15) | 56.6 (2.4) | 581 (0.33) | 1.42e+03 (16) |
| ADS::MoveRIndex | 30.9 (1.8) | 570 (0.5) | 25.1 (0.45) | 34.6 (1.8) | 816 (0.56) | 45.3 (0.62) | 46.5 (1.9) | 1.11e+03 (0.63) | 61.5 (0.69) |
| ri::r_index | 277 (16) | 1.64e+03 (1.4) | 68 (1.2) | 242 (13) | 2.3e+03 (1.6) | 63.9 (0.87) | 272 (11) | 2.77e+03 (1.6) | 77.3 (0.86) |

**multiway merge** (noise A/A at most 28%)

| | u64 k=4, n = 1000000 | record k=4, n = 1000000 | u64 k=16, n = 1000000 | record k=16, n = 1000000 | u64 k=64, n = 1000000 | record k=64, n = 1000000 | u64 k=256, n = 1000000 | record k=256, n = 1000000 | u64 k=1024, n = 1000000 | record k=1024, n = 1000000 | u64 k=4, n = 10000000 | record k=4, n = 10000000 | u64 k=16, n = 10000000 | record k=16, n = 10000000 | u64 k=64, n = 10000000 | record k=64, n = 10000000 | u64 k=256, n = 10000000 | record k=256, n = 10000000 | u64 k=1024, n = 10000000 | record k=1024, n = 10000000 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| std::priority_queue | 16.1 | 20.8 | 26.7 | 32.4 | 32.9 | 53.1 | 38.4 | 57.4 | 46.7 | 67.7 | 16.1 | 21.1 | 26.7 | 33 | 34.4 | 54.6 | 46.2 | 67.4 | 52.6 | 74.8 |
| ADS::kWayMerge | 22.5 (1.4) | 16.6 (0.8) | 35.3 (1.3) | 32.7 (1) | 53.4 (1.6) | 57.9 (1.1) | 69 (1.8) | 70.5 (1.2) | 85.5 (1.8) | 85 (1.3) | 26.4 (1.6) | 31.6 (1.5) | 39.2 (1.5) | 48.7 (1.5) | 60.7 (1.8) | 77.2 (1.4) | 80 (1.7) | 100 (1.5) | 94.8 (1.8) | 114 (1.5) |
| ADS::multiwayMerge | 4.65 (0.29) | 6.36 (0.31) | 9.47 (0.35) | 13.6 (0.42) | 14.3 (0.43) | 20.5 (0.39) | 19.2 (0.5) | 28.2 (0.49) | 24.3 (0.52) | 36.2 (0.53) | 4.74 (0.3) | 6.53 (0.31) | 9.56 (0.36) | 14 (0.42) | 14.4 (0.42) | 20.7 (0.38) | 19.3 (0.42) | 27.6 (0.41) | 24.4 (0.46) | 35.6 (0.48) |
| libstdc++ multiway_merge | 5.58 (0.35) | 6.39 (0.31) | 16.7 (0.63) | 25.4 (0.78) | 25.3 (0.77) | 41 (0.77) | 34.8 (0.91) | 51.2 (0.89) | 47.7 (1) | 65.5 (0.97) | 5.62 (0.35) | 6.53 (0.31) | 16.8 (0.63) | 25.8 (0.78) | 27.5 (0.8) | 43.3 (0.79) | 40.9 (0.89) | 61.2 (0.91) | 51.6 (0.98) | 79.9 (1.1) |
| ADS::FlatLoserTree | 8.35 (0.52) | 10 (0.48) | 13.3 (0.5) | 17 (0.52) | 18.9 (0.57) | 35.9 (0.68) | 25.8 (0.67) | 34.9 (0.61) | 35.4 (0.76) | 50.7 (0.75) | 8.41 (0.52) | 10.2 (0.48) | 13.4 (0.5) | 17.5 (0.53) | 21.5 (0.62) | 41.4 (0.76) | 35.9 (0.78) | 60.7 (0.9) | 43.7 (0.83) | 77.5 (1) |
| tlx::multiway_merge | 5.65 (0.35) | 6.11 (0.29) | 16.8 (0.63) | 20.3 (0.63) | 25 (0.76) | 37 (0.7) | 34.8 (0.91) | 44.2 (0.77) | 46.6 (1) | 59.6 (0.88) | 5.64 (0.35) | 6.23 (0.29) | 16.9 (0.63) | 20.9 (0.63) | 27.6 (0.8) | 39.2 (0.72) | 40 (0.87) | 57.3 (0.85) | 52 (0.99) | 72.7 (0.97) |
| tlx::stable_multiway_merge | 5.66 (0.35) | 6.12 (0.29) | 16.8 (0.63) | 20.2 (0.62) | 25 (0.76) | 35.4 (0.67) | 35.2 (0.92) | 42.4 (0.74) | 46.1 (0.99) | 57.5 (0.85) | 5.67 (0.35) | 6.24 (0.3) | 16.9 (0.63) | 20.6 (0.62) | 25.5 (0.74) | 37.8 (0.69) | 40.2 (0.87) | 53 (0.79) | 50.3 (0.96) | 73.2 (0.98) |

**multiway merge counts** (no A/A run: the noise is that of the other tables)

| | u64 k=4, n = 1000000 | record k=4, n = 1000000 | u64 k=16, n = 1000000 | record k=16, n = 1000000 | u64 k=64, n = 1000000 | record k=64, n = 1000000 | u64 k=256, n = 1000000 | record k=256, n = 1000000 | u64 k=1024, n = 1000000 | record k=1024, n = 1000000 | u64 k=4, n = 10000000 | record k=4, n = 10000000 | u64 k=16, n = 10000000 | record k=16, n = 10000000 | u64 k=64, n = 10000000 | record k=64, n = 10000000 | u64 k=256, n = 10000000 | record k=256, n = 10000000 | u64 k=1024, n = 10000000 | record k=1024, n = 10000000 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| ADS::FlatLoserTree comparisons | 4 | 4 | 8 | 8 | 12 | 12 | 16 | 16 | 20 | 20 | 4 | 4 | 8 | 8 | 12 | 12 | 16 | 16 | 20 | 20 |
| ADS::multiwayMerge comparisons | 2 (0.5) | 3 (0.75) | 4 (0.5) | 4 (0.5) | 6 (0.5) | 6 (0.5) | 8 (0.5) | 8 (0.5) | 10 (0.5) | 10 (0.5) | 2 (0.5) | 3 (0.75) | 4 (0.5) | 4 (0.5) | 6 (0.5) | 6 (0.5) | 8 (0.5) | 8 (0.5) | 10 (0.5) | 10 (0.5) |
| tlx::multiway_merge comparisons | 2.25 (0.56) | 2.25 (0.56) | 4 (0.5) | 4 (0.5) | 6 (0.5) | 6 (0.5) | 8 (0.5) | 8 (0.5) | 10 (0.5) | 10 (0.5) | 2.25 (0.56) | 2.25 (0.56) | 4 (0.5) | 4 (0.5) | 6 (0.5) | 6 (0.5) | 8 (0.5) | 8 (0.5) | 10 (0.5) | 10 (0.5) |
| tlx::stable_multiway_merge comparisons | 2.25 (0.56) | 2.25 (0.56) | 6 (0.75) | 6 (0.75) | 9 (0.75) | 9 (0.75) | 12 (0.75) | 12 (0.75) | 15 (0.75) | 15 (0.75) | 2.25 (0.56) | 2.25 (0.56) | 6 (0.75) | 6 (0.75) | 9 (0.75) | 9 (0.75) | 12 (0.75) | 12 (0.75) | 15 (0.75) | 15 (0.75) |

**book mergesort** (noise A/A at most 2%)

| | u64 k=16, n = 1000000 | u64 k=64, n = 1000000 | u64 k=256, n = 1000000 | u64 k=16, n = 10000000 | u64 k=64, n = 10000000 | u64 k=256, n = 10000000 |
|---|---|---|---|---|---|---|
| std::priority_queue | 72.5 | 52.6 | 41.3 | 107 | 86 | 62.9 |
| ADS::LoserTree | 90.7 (1.3) | 65.5 (1.2) | 49.6 (1.2) | 134 (1.3) | 108 (1.3) | 80.2 (1.3) |
| ADS::FlatLoserTree | 58.1 (0.8) | 40.7 (0.77) | 35.4 (0.86) | 86.3 (0.81) | 68.3 (0.79) | 51 (0.81) |
| boost::heap::d_ary_heap d=2 | 71.8 (0.99) | 49.4 (0.94) | 41.4 (1) | 104 (0.98) | 82.2 (0.96) | 59.9 (0.95) |
| boost::heap::d_ary_heap d=4 | 65.6 (0.9) | 47.2 (0.9) | 37.8 (0.91) | 93 (0.87) | 75.9 (0.88) | 58.9 (0.94) |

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
| std::popcount | 0.0827 | 0.17 | 0.0853 | 0.172 |
| ADS::sidewaysSum | 0.0788 (0.95) |  | 0.0854 (1) |  |
| boost::dynamic_bitset | 0.0818 (0.99) |  | 0.0842 (0.99) |  |
| libpopcnt | 0.0796 (0.96) |  | 0.0843 (0.99) |  |
| ADS::popcount | 0.0789 (0.95) |  | 0.0839 (0.98) |  |
| ADS::popcountAnd |  | 0.172 (1) |  | 0.172 (1) |

**morton** (noise A/A at most 0%)

| | encode, n = 100000 | decode, n = 100000 | encode, n = 1000000 | decode, n = 1000000 |
|---|---|---|---|---|
| ADS::interleave | 0.522 |  | 0.526 |  |
| ADS::mortonEncode | 0.521 (1) |  | 0.526 (1) |  |
| ADS::deinterleave |  | 0.468 |  | 0.489 |
| ADS::mortonDecode |  | 0.506 |  | 0.487 |
| libmorton | 0.811 (1.6) | 0.812 | 0.586 (1.1) | 0.816 |

**permutations** (noise A/A at most 0%)

| | distinct 10, n = 3628800 | distinct 11, n = 39916800 | multiset 12, n = 3326400 |
|---|---|---|---|
| std::next_permutation | 2.7 | 2.69 | 2.84 |
| ADS::permutationsLex | 2.74 (1) | 2.74 (1) | 3.06 (1.1) |
| ADS::forEachPermutationLex | 1.9 (0.7) | 1.9 (0.71) | 2.47 (0.87) |
| ADS::heapPermutations | 2.27 (0.84) | 2.28 (0.85) |  |
| ADS::plainChanges | 3.22 (1.2) | 3.64 (1.4) |  |
| hinnant::for_each_permutation | 2.67 (0.99) | 2.69 (1) |  |
| ADS::forEachPermutation | 1.28 (0.47) | 1.23 (0.46) |  |

**combinations** (noise A/A at most 0%)

| | C(40,5), n = 658008 | C(25,10), n = 3268760 | C(28,14), n = 40116600 |
|---|---|---|---|
| std::prev_permutation | 25.4 | 11 | 10.7 |
| ADS::combinationsLex | 1.77 (0.07) | 1.99 (0.18) | 2.19 (0.21) |
| ADS::revolvingDoor | 5.54 (0.22) | 5.19 (0.47) | 5.25 (0.49) |
| hinnant::for_each_combination | 1.8 (0.071) | 3.36 (0.3) | 3.92 (0.37) |
| ADS::forEachCombination | 0.787 (0.031) | 1.44 (0.13) | 1.73 (0.16) |
| ADS::forEachCombinationMask | 0.816 (0.032) | 1.31 (0.12) | 1.47 (0.14) |

**exact cover** (noise A/A at most 1%)

| | pentominoes 3x20, n = 8 | pentominoes 6x10, n = 2339 | langford 11, n = 35584 | queens 12, n = 14200 |
|---|---|---|---|---|
| ADS::ExactCover | 4.49e+07 | 1.44e+09 | 5.78e+07 | 4.36e+07 |
| knuth::dlx1 | 5.4e+07 (1.2) | 1.57e+09 (1.1) | 6.91e+07 (1.2) | 5.04e+07 (1.2) |
| knuth::dlx2 | 5.41e+07 (1.2) | 1.58e+09 (1.1) | 7.09e+07 (1.2) | 5.34e+07 (1.2) |
| knuth::ssxcc | 3.45e+07 (0.77) | 9.86e+08 (0.69) | 5.36e+07 (0.93) | 5.55e+07 (1.3) |
| ADS::FastExactCover | 3.2e+07 (0.71) | 9.39e+08 (0.65) | 5.89e+07 (1) | 5.6e+07 (1.3) |

**book cdcl** (noise A/A at most 0%)

| | random 3-sat, n = 150 | random 3-sat, n = 200 |
|---|---|---|
| std::priority_queue | 1.06e+07 | 1.67e+08 |
| boost::heap::d_ary_heap d=4 | 1.02e+07 (0.97) | 1.65e+08 (0.99) |
| boost::heap::pairing_heap | 2.83e+07 (2.7) | 2.88e+08 (1.7) |
| ADS::DaryHeap d=4 | 1.07e+07 (1) | 1.69e+08 (1) |
| ADS::DaryHeap d=2 | 1.07e+07 (1) | 1.73e+08 (1) |

**book a-star** (noise A/A at most 4%)

| | 3x3 walk 30, n = 200 | 4x4 walk 40, n = 30 |
|---|---|---|
| std::map | 2.13e+04 | 1.5e+05 |
| std::unordered_map | 1.28e+04 (0.6) | 7.59e+04 (0.51) |
| boost::unordered_flat_map | 1.11e+04 (0.52) | 6.59e+04 (0.44) |
| ADS::FlatHashTable | 1.14e+04 (0.53) | 7.35e+04 (0.49) |

**book subset sum** (noise A/A at most 1%)

| | even, n = 100000 | even, n = 1000000 |
|---|---|---|
| std::vector<bool> | 1.76 | 1.74 |
| boost::dynamic_bitset | 1.04 (0.59) | 1.04 (0.6) |
| ADS::BitVector | 1.09 (0.62) | 1.08 (0.62) |

**ordered** (noise A/A at most 3%)

| | insert random, n = 100000 | insert sorted, n = 100000 | lookup hit, n = 100000 | lookup miss, n = 100000 | lower bound, n = 100000 | visit, n = 100000 | scan 100, n = 100000 | erase, n = 100000 | insert random, n = 1000000 | insert sorted, n = 1000000 | lookup hit, n = 1000000 | lookup miss, n = 1000000 | lower bound, n = 1000000 | visit, n = 1000000 | scan 100, n = 1000000 | erase, n = 1000000 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| std::map | 188 | 73 | 159 | 158 | 156 | 20 | 19.9 | 184 | 529 | 125 | 542 | 518 | 522 | 88.3 | 80.1 | 477 |
| absl::btree_map | 90.2 (0.48) | 31.6 (0.43) | 70.8 (0.44) | 72.8 (0.46) | 70 (0.45) | 1.86 (0.093) | 2.4 (0.12) | 88.1 (0.48) | 130 (0.24) | 35.2 (0.28) | 114 (0.21) | 117 (0.23) | 113 (0.22) | 3.04 (0.034) | 4.06 (0.051) | 132 (0.28) |
| tlx::btree_map | 130 (0.69) | 46.4 (0.64) | 114 (0.72) | 113 (0.71) | 113 (0.72) | 1.03 (0.051) | 1.98 (0.099) | 139 (0.75) | 187 (0.35) | 55.4 (0.44) | 180 (0.33) | 179 (0.35) | 180 (0.34) | 1.16 (0.013) | 3.42 (0.043) | 217 (0.45) |
| boost::container::flat_map |  |  | 93.4 (0.59) | 92.9 (0.59) | 98.6 (0.63) | 0.179 (0.0089) | 1.01 (0.051) |  |  |  | 148 (0.27) | 148 (0.29) | 158 (0.3) | 0.19 (0.0022) | 2 (0.025) |  |
| boost::intrusive::set | 131 (0.7) | 75 (1) | 157 (0.99) | 157 (1) | 152 (0.97) | 18.4 (0.92) | 18 (0.9) | 162 (0.88) | 282 (0.53) | 103 (0.83) | 428 (0.79) | 417 (0.8) | 396 (0.76) | 67.2 (0.76) | 60.6 (0.76) | 361 (0.76) |
| boost::intrusive::avl_set | 134 (0.71) | 25.6 (0.35) | 157 (0.99) | 158 (1) | 153 (0.98) | 18.1 (0.9) | 17.9 (0.9) | 166 (0.9) | 286 (0.54) | 51.7 (0.41) | 446 (0.82) | 432 (0.83) | 418 (0.8) | 67.4 (0.76) | 61.8 (0.77) | 368 (0.77) |
| boost::intrusive::sg_set | 125 (0.67) | 113 (1.5) | 167 (1) | 164 (1) | 163 (1) | 20.5 (1) | 21 (1.1) | 235 (1.3) | 292 (0.55) | 152 (1.2) | 424 (0.78) | 417 (0.8) | 424 (0.81) | 57.8 (0.65) | 56.4 (0.7) | 552 (1.2) |
| boost::intrusive::splay_set | 196 (1) | 10.9 (0.15) | 268 (1.7) | 244 (1.5) | 245 (1.6) | 20.8 (1) | 21.3 (1.1) | 286 (1.5) | 413 (0.78) | 10.9 (0.088) | 689 (1.3) | 606 (1.2) | 604 (1.2) | 58.4 (0.66) | 57.3 (0.72) | 655 (1.4) |
| boost::intrusive::treap_set | 151 (0.8) | 24.1 (0.33) | 204 (1.3) | 204 (1.3) | 198 (1.3) | 20.6 (1) | 21.1 (1.1) | 189 (1) | 373 (0.7) | 27.2 (0.22) | 562 (1) | 552 (1.1) | 555 (1.1) | 60.5 (0.69) | 57.3 (0.72) | 444 (0.93) |
| std::set | 143 (0.76) | 79.8 (1.1) | 154 (0.97) | 155 (0.98) | 154 (0.98) | 19.2 (0.96) | 19.1 (0.96) | 184 (0.99) | 379 (0.72) | 127 (1) | 490 (0.9) | 484 (0.93) | 475 (0.91) | 67.2 (0.76) | 61.5 (0.77) | 435 (0.91) |
| absl::btree_set | 76.8 (0.41) | 36.4 (0.5) | 56 (0.35) | 55.9 (0.35) | 57.5 (0.37) | 0.928 (0.046) | 1.47 (0.074) | 71.5 (0.39) | 108 (0.2) | 42 (0.34) | 85.8 (0.16) | 86.3 (0.17) | 89 (0.17) | 1.33 (0.015) | 2.29 (0.029) | 101 (0.21) |
| ADS::PackedMemoryArray | 68 (0.36) | 157 (2.1) | 63.5 (0.4) | 64.7 (0.41) | 64.8 (0.41) | 0.147 (0.0073) | 1.07 (0.054) | 65 (0.35) | 94.7 (0.18) | 183 (1.5) | 93.6 (0.17) | 95.2 (0.18) | 95.1 (0.18) | 0.291 (0.0033) | 1.73 (0.022) | 91.3 (0.19) |
| ADS::CompressedPackedMemoryArray | 134 (0.71) | 1.34e+03 (18) | 114 (0.71) | 116 (0.74) | 117 (0.75) | 3.04 (0.15) | 4.71 (0.24) | 102 (0.55) | 259 (0.49) | 1.78e+03 (14) | 213 (0.39) | 217 (0.42) | 217 (0.42) | 2.68 (0.03) | 5.61 (0.07) | 191 (0.4) |
| CPMA authors spmae | 103 (0.55) | 246 (3.4) | 76.2 (0.48) | 75.7 (0.48) | 87.2 (0.56) | 0.159 (0.0079) | 1.43 (0.072) | 107 (0.58) | 126 (0.24) | 344 (2.8) | 99.8 (0.18) | 101 (0.19) | 115 (0.22) | 0.154 (0.0017) | 2 (0.025) | 130 (0.27) |
| CPMA authors scpmae | 211 (1.1) | 858 (12) | 120 (0.75) | 121 (0.77) | 377 (2.4) | 2.06 (0.1) | 8.73 (0.44) | 142 (0.77) | 236 (0.44) | 1.45e+03 (12) | 156 (0.29) | 157 (0.3) | 512 (0.98) | 2.11 (0.024) | 10.2 (0.13) | 168 (0.35) |
| ADS::BTreeMap | 57.3 (0.3) | 5.93 (0.081) | 22.6 (0.14) | 22.2 (0.14) | 19.4 (0.12) | 0.836 (0.042) | 1.7 (0.085) | 60.4 (0.33) | 86.2 (0.16) | 5.96 (0.048) | 46.8 (0.086) | 45.7 (0.088) | 39.2 (0.075) | 1.12 (0.013) | 2.93 (0.037) | 92.8 (0.19) |
| ADS::BTreeMap std::allocator | 56 (0.3) | 5.93 (0.081) | 22.6 (0.14) | 22.2 (0.14) | 19.1 (0.12) | 0.833 (0.042) | 1.71 (0.086) | 60.5 (0.33) | 86.4 (0.16) | 5.94 (0.048) | 46.4 (0.086) | 45.6 (0.088) | 39.3 (0.075) | 1.1 (0.012) | 2.92 (0.036) | 93.7 (0.2) |
| ADS::RedBlackTree | 173 (0.92) | 100 (1.4) | 64.1 (0.4) | 73.5 (0.47) |  | 19.4 (0.97) |  | 162 (0.88) | 520 (0.98) | 216 (1.7) | 252 (0.46) | 292 (0.56) |  | 86.1 (0.98) |  | 485 (1) |
| ADS::AVLTree | 275 (1.5) | 85.5 (1.2) | 136 (0.85) | 168 (1.1) |  | 8.5 (0.42) |  | 231 (1.3) | 710 (1.3) | 185 (1.5) | 422 (0.78) | 513 (0.99) |  | 25.3 (0.29) |  | 624 (1.3) |
| ADS::Treap | 261 (1.4) | 42 (0.58) | 180 (1.1) | 216 (1.4) |  | 14.5 (0.72) |  | 252 (1.4) | 739 (1.4) | 128 (1) | 521 (0.96) | 670 (1.3) |  | 32 (0.36) |  | 712 (1.5) |
| ADS::SplayTree | 275 (1.5) | 11.9 (0.16) | 259 (1.6) | 234 (1.5) |  | 15.1 (0.75) |  | 239 (1.3) | 756 (1.4) | 77.2 (0.62) | 751 (1.4) | 655 (1.3) |  | 29.9 (0.34) |  | 619 (1.3) |
| ADS::SkipList | 234 (1.2) | 62.6 (0.86) | 241 (1.5) | 237 (1.5) |  | 15.4 (0.77) |  | 218 (1.2) | 632 (1.2) | 136 (1.1) | 715 (1.3) | 710 (1.4) |  | 72.6 (0.82) |  | 591 (1.2) |
| ADS::BTree t=16 | 133 (0.71) | 34.3 (0.47) | 123 (0.77) | 120 (0.76) |  | 2.71 (0.14) |  | 138 (0.75) | 203 (0.38) | 41.3 (0.33) | 213 (0.39) | 205 (0.4) |  | 5.09 (0.058) |  | 233 (0.49) |
| ADS::SortedArrayDictionary |  |  | 96.9 (0.61) | 96.7 (0.61) |  | 0.177 (0.0088) |  |  |  |  | 152 (0.28) | 152 (0.29) |  | 0.182 (0.0021) |  |  |

**array search** (noise A/A at most 1%)

| | uint32, n = 100000 | uint64, n = 100000 | uint32, n = 1000000 | uint64, n = 1000000 | uint32, n = 10000000 | uint64, n = 10000000 |
|---|---|---|---|---|---|---|
| std::lower_bound | 76.6 | 80.3 | 118 | 129 | 198 | 248 |
| Eytzinger | 28.9 (0.38) | 33.4 (0.42) | 31.1 (0.26) | 38.9 (0.3) | 87.7 (0.44) | 132 (0.53) |
| ADS::lowerBound | 82.5 (1.1) | 87.5 (1.1) | 126 (1.1) | 137 (1.1) | 209 (1.1) | 264 (1.1) |
| ADS::branchlessLowerBound | 23 (0.3) | 25.1 (0.31) | 41.9 (0.35) | 47.2 (0.37) | 108 (0.54) | 177 (0.72) |
| ADS::SPlusTree | 8.94 (0.12) | 12.4 (0.15) | 12.5 (0.11) | 22.4 (0.17) | 36.3 (0.18) | 69.1 (0.28) |
| pgm::PGMIndex | 51.4 (0.67) | 53.4 (0.67) | 62.4 (0.53) | 67.8 (0.53) | 105 (0.53) | 138 (0.56) |
| ADS::PGMIndex | 31.1 (0.41) | 32.2 (0.4) | 35.3 (0.3) | 38.2 (0.3) | 80 (0.4) | 109 (0.44) |

**select** (noise A/A at most 19%)

| | uint32 random median, n = 100000 | uint32 random n/10, n = 100000 | uint32 sorted median, n = 100000 | uint32 sorted n/10, n = 100000 | uint32 reversed median, n = 100000 | uint32 reversed n/10, n = 100000 | uint32 few median, n = 100000 | uint32 few n/10, n = 100000 | uint32 organ median, n = 100000 | uint32 organ n/10, n = 100000 | int64 random median, n = 100000 | int64 random n/10, n = 100000 | int64 sorted median, n = 100000 | int64 sorted n/10, n = 100000 | int64 reversed median, n = 100000 | int64 reversed n/10, n = 100000 | int64 few median, n = 100000 | int64 few n/10, n = 100000 | int64 organ median, n = 100000 | int64 organ n/10, n = 100000 | double random median, n = 100000 | double random n/10, n = 100000 | double sorted median, n = 100000 | double sorted n/10, n = 100000 | double reversed median, n = 100000 | double reversed n/10, n = 100000 | double few median, n = 100000 | double few n/10, n = 100000 | double organ median, n = 100000 | double organ n/10, n = 100000 | uint32 random median, n = 1000000 | uint32 random n/10, n = 1000000 | uint32 sorted median, n = 1000000 | uint32 sorted n/10, n = 1000000 | uint32 reversed median, n = 1000000 | uint32 reversed n/10, n = 1000000 | uint32 few median, n = 1000000 | uint32 few n/10, n = 1000000 | uint32 organ median, n = 1000000 | uint32 organ n/10, n = 1000000 | int64 random median, n = 1000000 | int64 random n/10, n = 1000000 | int64 sorted median, n = 1000000 | int64 sorted n/10, n = 1000000 | int64 reversed median, n = 1000000 | int64 reversed n/10, n = 1000000 | int64 few median, n = 1000000 | int64 few n/10, n = 1000000 | int64 organ median, n = 1000000 | int64 organ n/10, n = 1000000 | double random median, n = 1000000 | double random n/10, n = 1000000 | double sorted median, n = 1000000 | double sorted n/10, n = 1000000 | double reversed median, n = 1000000 | double reversed n/10, n = 1000000 | double few median, n = 1000000 | double few n/10, n = 1000000 | double organ median, n = 1000000 | double organ n/10, n = 1000000 | uint32 random median, n = 10000000 | uint32 random n/10, n = 10000000 | uint32 sorted median, n = 10000000 | uint32 sorted n/10, n = 10000000 | uint32 reversed median, n = 10000000 | uint32 reversed n/10, n = 10000000 | uint32 few median, n = 10000000 | uint32 few n/10, n = 10000000 | uint32 organ median, n = 10000000 | uint32 organ n/10, n = 10000000 | int64 random median, n = 10000000 | int64 random n/10, n = 10000000 | int64 sorted median, n = 10000000 | int64 sorted n/10, n = 10000000 | int64 reversed median, n = 10000000 | int64 reversed n/10, n = 10000000 | int64 few median, n = 10000000 | int64 few n/10, n = 10000000 | int64 organ median, n = 10000000 | int64 organ n/10, n = 10000000 | double random median, n = 10000000 | double random n/10, n = 10000000 | double sorted median, n = 10000000 | double sorted n/10, n = 10000000 | double reversed median, n = 10000000 | double reversed n/10, n = 10000000 | double few median, n = 10000000 | double few n/10, n = 10000000 | double organ median, n = 10000000 | double organ n/10, n = 10000000 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| std::nth_element | 5.22 | 1.65 | 0.683 | 0.792 | 0.55 | 0.548 | 6.84 | 4.78 | 7.6 | 4.05 | 6.83 | 2.94 | 0.695 | 0.806 | 0.57 | 0.571 | 6.67 | 4.69 | 8.07 | 4.17 | 10.1 | 4.2 | 1.09 | 1.3 | 0.814 | 0.815 | 10.1 | 7.22 | 11.7 | 7.38 | 6.38 | 4.15 | 0.689 | 0.799 | 0.557 | 0.558 | 4.66 | 6.44 | 6.96 | 4.99 | 7 | 4.75 | 0.699 | 0.807 | 0.58 | 0.617 | 4.59 | 6.37 | 7.29 | 5.13 | 10.4 | 7.11 | 1.09 | 1.3 | 0.813 | 0.82 | 7.21 | 9.79 | 11.4 | 9.12 | 6.99 | 2.01 | 0.69 | 0.8 | 0.59 | 0.59 | 6.51 | 5.88 | 6.48 | 5.36 | 5.96 | 5.2 | 0.71 | 0.823 | 0.69 | 0.691 | 6.4 | 5.79 | 6.84 | 5.54 | 9.1 | 7.83 | 1.1 | 1.32 | 0.824 | 0.825 | 9.74 | 8.91 | 11.8 | 10.2 |
| miniselect::floyd_rivest_select | 4.92 (0.94) | 1.77 (1.1) | 0.289 (0.42) | 0.288 (0.36) | 1.17 (2.1) | 0.667 (1.2) | 5.21 (0.76) | 2.02 (0.42) | 3.88 (0.51) | 1.13 (0.28) | 4.86 (0.71) | 2.15 (0.73) | 0.412 (0.59) | 0.52 (0.65) | 1.55 (2.7) | 0.856 (1.5) | 5.06 (0.76) | 2.01 (0.43) | 5.16 (0.64) | 1.48 (0.35) | 6.78 (0.67) | 2.8 (0.67) | 0.413 (0.38) | 0.522 (0.4) | 1.57 (1.9) | 0.863 (1.1) | 7.16 (0.71) | 2.66 (0.37) | 5.39 (0.46) | 1.57 (0.21) | 4.2 (0.66) | 1.85 (0.45) | 0.286 (0.42) | 0.297 (0.37) | 1.17 (2.1) | 0.642 (1.2) | 4.67 (1) | 1.53 (0.24) | 3.75 (0.54) | 1.16 (0.23) | 4.16 (0.59) | 1.71 (0.36) | 0.408 (0.58) | 0.521 (0.65) | 1.54 (2.7) | 0.838 (1.4) | 4.7 (1) | 1.6 (0.25) | 5.27 (0.72) | 1.61 (0.31) | 5.72 (0.55) | 2.26 (0.32) | 0.409 (0.38) | 0.518 (0.4) | 1.55 (1.9) | 0.843 (1) | 6.5 (0.9) | 2.06 (0.21) | 5.31 (0.46) | 1.64 (0.18) | 3.77 (0.54) | 1.29 (0.64) | 0.29 (0.42) | 0.303 (0.38) | 1.16 (2) | 0.638 (1.1) | 4.6 (0.71) | 1.52 (0.26) | 4.8 (0.74) | 1.18 (0.22) | 3.91 (0.66) | 1.45 (0.28) | 0.414 (0.58) | 0.521 (0.63) | 1.53 (2.2) | 0.836 (1.2) | 4.62 (0.72) | 1.56 (0.27) | 6.74 (0.99) | 1.79 (0.32) | 5.43 (0.6) | 1.9 (0.24) | 0.413 (0.38) | 0.522 (0.4) | 1.53 (1.9) | 0.838 (1) | 6.46 (0.66) | 2.04 (0.23) | 6.63 (0.56) | 1.75 (0.17) |
| miniselect::pdqselect | 1.63 (0.31) | 0.89 (0.54) | 0.273 (0.4) | 0.543 (0.69) | 0.98 (1.8) | 0.954 (1.7) | 1.37 (0.2) | 1.06 (0.22) | 1.61 (0.21) | 1.91 (0.47) | 1.78 (0.26) | 0.893 (0.3) | 0.275 (0.4) | 0.681 (0.85) | 1.11 (1.9) | 1.11 (1.9) | 1.55 (0.23) | 1.18 (0.25) | 1.79 (0.22) | 2.13 (0.51) | 1.82 (0.18) | 0.92 (0.22) | 0.272 (0.25) | 0.725 (0.56) | 1.16 (1.4) | 1.16 (1.4) | 1.57 (0.16) | 1.18 (0.16) | 1.85 (0.16) | 2.19 (0.3) | 1.53 (0.24) | 1.64 (0.4) | 0.273 (0.4) | 0.546 (0.68) | 0.964 (1.7) | 0.965 (1.7) | 1.54 (0.33) | 1.25 (0.19) | 1.61 (0.23) | 1.93 (0.39) | 1.47 (0.21) | 2.16 (0.45) | 0.275 (0.39) | 0.687 (0.85) | 1.11 (1.9) | 1.1 (1.8) | 1.69 (0.37) | 1.39 (0.22) | 1.8 (0.25) | 2.14 (0.42) | 1.51 (0.15) | 2.23 (0.31) | 0.271 (0.25) | 0.728 (0.56) | 1.15 (1.4) | 1.16 (1.4) | 1.99 (0.28) | 1.43 (0.15) | 1.84 (0.16) | 2.18 (0.24) | 1.19 (0.17) | 1.3 (0.65) | 0.276 (0.4) | 0.549 (0.69) | 0.957 (1.6) | 0.959 (1.6) | 1.4 (0.22) | 1.78 (0.3) | 1.61 (0.25) | 1.93 (0.36) | 1.5 (0.25) | 1.33 (0.26) | 0.281 (0.4) | 0.694 (0.84) | 1.12 (1.6) | 1.12 (1.6) | 1.55 (0.24) | 1.93 (0.33) | 1.81 (0.26) | 2.16 (0.39) | 1.54 (0.17) | 1.37 (0.17) | 0.277 (0.25) | 0.734 (0.56) | 1.17 (1.4) | 1.17 (1.4) | 1.6 (0.16) | 2.17 (0.24) | 1.86 (0.16) | 2.21 (0.22) |
| miniselect::median_of_ninthers | 4.94 (0.95) | 4.56 (2.8) | 0.522 (0.76) | 1.08 (1.4) | 0.721 (1.3) | 1.48 (2.7) | 4.15 (0.61) | 3.98 (0.83) | 1.35 (0.18) | 1.6 (0.4) | 5.08 (0.74) | 4.93 (1.7) | 0.599 (0.86) | 1.42 (1.8) | 0.719 (1.3) | 1.39 (2.4) | 4.42 (0.66) | 4.28 (0.91) | 1.29 (0.16) | 1.7 (0.41) | 6.81 (0.68) | 6.1 (1.5) | 0.751 (0.69) | 1.07 (0.82) | 0.616 (0.76) | 1.51 (1.9) | 5.61 (0.55) | 5.18 (0.72) | 1.31 (0.11) | 1.46 (0.2) | 4.41 (0.69) | 4.54 (1.1) | 0.464 (0.67) | 0.961 (1.2) | 0.572 (1) | 1.43 (2.6) | 5.6 (1.2) | 4.08 (0.63) | 1.15 (0.17) | 1.29 (0.26) | 4.41 (0.63) | 4.99 (1.1) | 0.463 (0.66) | 1.46 (1.8) | 0.572 (0.99) | 1.29 (2.1) | 5.61 (1.2) | 4.42 (0.69) | 1.08 (0.15) | 1.52 (0.3) | 5.69 (0.55) | 6.16 (0.87) | 0.618 (0.57) | 1.08 (0.83) | 0.551 (0.68) | 1.49 (1.8) | 7.81 (1.1) | 5.42 (0.55) | 1.12 (0.098) | 1.38 (0.15) | 3.96 (0.57) | 4.39 (2.2) | 0.474 (0.69) | 0.974 (1.2) | 0.761 (1.3) | 1.41 (2.4) | 3.84 (0.59) | 5.13 (0.87) | 1.15 (0.18) | 1.27 (0.24) | 4.17 (0.7) | 4.77 (0.92) | 0.47 (0.66) | 1.27 (1.5) | 0.764 (1.1) | 1.31 (1.9) | 3.85 (0.6) | 5.58 (0.96) | 1.09 (0.16) | 1.52 (0.27) | 5.37 (0.59) | 6.02 (0.77) | 0.621 (0.56) | 1.05 (0.8) | 0.798 (0.97) | 1.49 (1.8) | 5.07 (0.52) | 6.58 (0.74) | 1.13 (0.095) | 1.35 (0.13) |
| ADS::nthElement | 1.07 (0.2) | 0.766 (0.46) | 0.0622 (0.091) | 0.0622 (0.079) | 0.123 (0.22) | 0.122 (0.22) | 1.32 (0.19) | 0.751 (0.16) | 1.15 (0.15) | 0.858 (0.21) | 1.09 (0.16) | 0.793 (0.27) | 0.119 (0.17) | 0.119 (0.15) | 0.42 (0.74) | 0.419 (0.74) | 1.34 (0.2) | 0.765 (0.16) | 0.931 (0.12) | 0.632 (0.15) | 1.26 (0.12) | 0.903 (0.21) | 0.119 (0.11) | 0.119 (0.092) | 0.533 (0.66) | 0.533 (0.65) | 1.51 (0.15) | 0.848 (0.12) | 1.14 (0.097) | 0.738 (0.1) | 1.03 (0.16) | 0.733 (0.18) | 0.0554 (0.08) | 0.0552 (0.069) | 0.0999 (0.18) | 0.101 (0.18) | 1 (0.21) | 1.79 (0.28) | 0.995 (0.14) | 0.705 (0.14) | 1.08 (0.15) | 0.739 (0.16) | 0.112 (0.16) | 0.112 (0.14) | 0.425 (0.73) | 0.421 (0.68) | 1.02 (0.22) | 1.79 (0.28) | 0.747 (0.1) | 0.47 (0.092) | 1.11 (0.11) | 0.813 (0.11) | 0.112 (0.1) | 0.112 (0.086) | 0.539 (0.66) | 0.538 (0.66) | 1.14 (0.16) | 1.4 (0.14) | 0.946 (0.083) | 0.547 (0.06) | 1.08 (0.15) | 0.727 (0.36) | 0.105 (0.15) | 0.105 (0.13) | 0.132 (0.22) | 0.132 (0.22) | 0.997 (0.15) | 1.75 (0.3) | 0.949 (0.15) | 0.669 (0.12) | 1.14 (0.19) | 0.742 (0.14) | 0.217 (0.31) | 0.216 (0.26) | 0.476 (0.69) | 0.475 (0.69) | 1.02 (0.16) | 1.76 (0.3) | 0.683 (0.1) | 0.427 (0.077) | 1.09 (0.12) | 0.795 (0.1) | 0.216 (0.2) | 0.216 (0.16) | 0.567 (0.69) | 0.566 (0.69) | 1.14 (0.12) | 1.33 (0.15) | 0.898 (0.076) | 0.503 (0.049) |
| ADS::selection | 8.44 (1.6) | 7.15 (4.3) | 2.28 (3.3) | 1.34 (1.7) | 2.4 (4.4) | 1.64 (3) |  |  | 2.07 (0.27) | 0.762 (0.19) | 6.66 (0.98) | 6.69 (2.3) | 2.28 (3.3) | 1.34 (1.7) | 2.41 (4.2) | 1.65 (2.9) |  |  | 2.07 (0.26) | 0.764 (0.18) | 9.67 (0.96) | 9.71 (2.3) | 2.34 (2.1) | 1.36 (1) | 2.51 (3.1) | 1.75 (2.1) |  |  | 2.11 (0.18) | 0.766 (0.1) | 7.3 (1.1) | 6.98 (1.7) | 2.28 (3.3) | 1.34 (1.7) | 2.4 (4.3) | 1.64 (2.9) |  |  | 2.07 (0.3) | 0.764 (0.15) | 6.88 (0.98) | 2.39 (0.5) | 2.28 (3.3) | 1.34 (1.7) | 2.41 (4.2) | 1.65 (2.7) |  |  | 2.08 (0.29) | 0.765 (0.15) | 9.45 (0.91) | 3.03 (0.43) | 2.29 (2.1) | 1.35 (1) | 2.52 (3.1) | 1.74 (2.1) |  |  | 2.12 (0.19) | 0.77 (0.084) | 5.45 (0.78) | 4.93 (2.5) | 2.28 (3.3) | 1.34 (1.7) | 2.4 (4.1) | 1.64 (2.8) |  |  | 2.09 (0.32) | 0.765 (0.14) | 6.62 (1.1) | 8.96 (1.7) | 2.29 (3.2) | 1.34 (1.6) | 2.43 (3.5) | 1.66 (2.4) |  |  | 2.1 (0.31) | 0.767 (0.14) | 9.02 (0.99) | 12.3 (1.6) | 2.31 (2.1) | 1.35 (1) | 2.53 (3.1) | 1.75 (2.1) |  |  | 2.16 (0.18) | 0.78 (0.077) |
| ADS::medianOfMedians | 22.2 (4.3) | 21.4 (13) | 8.57 (13) | 8.97 (11) | 9.21 (17) | 8.32 (15) |  |  | 9.03 (1.2) | 10.4 (2.6) | 21.8 (3.2) | 20.8 (7.1) | 8.37 (12) | 8.74 (11) | 8.76 (15) | 7.71 (14) |  |  | 8.38 (1) | 9.94 (2.4) | 33.8 (3.4) | 32.4 (7.7) | 12.7 (12) | 13.3 (10) | 12.4 (15) | 11.1 (14) |  |  | 11.5 (0.98) | 14 (1.9) | 21.9 (3.4) | 21.2 (5.1) | 7.99 (12) | 8.1 (10) | 8.54 (15) | 7.66 (14) |  |  | 8.5 (1.2) | 9.41 (1.9) | 20.9 (3) | 20.4 (4.3) | 7.73 (11) | 7.82 (9.7) | 7.96 (14) | 7.13 (12) |  |  | 8.12 (1.1) | 9.01 (1.8) | 32.3 (3.1) | 31.6 (4.4) | 11.9 (11) | 12.2 (9.4) | 11.4 (14) | 10.2 (12) |  |  | 10.8 (0.94) | 12.5 (1.4) | 20.8 (3) | 20.8 (10) | 7.51 (11) | 7.58 (9.5) | 7.91 (13) | 7.63 (13) |  |  | 7.42 (1.1) | 8.63 (1.6) | 20.3 (3.4) | 20.1 (3.9) | 7.31 (10) | 7.37 (9) | 7.49 (11) | 7.22 (10) |  |  | 7.04 (1) | 8.3 (1.5) | 31.6 (3.5) | 31 (4) | 11.2 (10) | 11.4 (8.6) | 10.5 (13) | 10.2 (12) |  |  | 9.37 (0.79) | 11.2 (1.1) |

**rmq** (noise A/A at most 1%)

| | build, n = 100000 | random ranges, n = 100000 | short ranges, n = 100000 | build, n = 1000000 | random ranges, n = 1000000 | short ranges, n = 1000000 | build, n = 10000000 | random ranges, n = 10000000 | short ranges, n = 10000000 |
|---|---|---|---|---|---|---|---|---|---|
| sdsl::rmq_succinct_sct | 11.8 | 833 | 203 | 11.7 | 975 | 219 | 11.7 | 1.04e+03 | 281 |
| sdsl::rmq_succinct_sada | 110 (9.3) | 653 (0.78) | 158 (0.78) | 109 (9.4) | 766 (0.79) | 175 (0.8) | 111 (9.5) | 908 (0.88) | 244 (0.87) |
| sdsl::rmq_support_sparse_table | 83.4 (7) | 9.07 (0.011) | 7.25 (0.036) | 109 (9.3) | 13.8 (0.014) | 11.5 (0.053) |  |  |  |
| ADS::WordRangeMinimum | 15 (1.3) | 8.23 (0.0099) | 6.03 (0.03) | 5.37 (0.46) | 11.7 (0.012) | 12.5 (0.057) | 16.8 (1.4) | 33.4 (0.032) | 33.9 (0.12) |
| ADS::SparseTable | 19.4 (1.6) | 7.47 (0.009) | 7.48 (0.037) | 96.9 (8.3) | 14.7 (0.015) | 16.8 (0.077) |  |  |  |
| ADS::RangeMinimum | 55.3 (4.7) | 21.4 (0.026) | 29.9 (0.15) | 82.4 (7.1) | 54.7 (0.056) | 92.7 (0.42) | 89.7 (7.7) | 119 (0.11) | 203 (0.72) |

**intersection** (noise A/A at most 108%)

| | 1:1, n = 100000 | 1:10, n = 100000 | 1:100, n = 100000 | 1:1000, n = 100000 | 1:1, n = 1000000 | 1:10, n = 1000000 | 1:100, n = 1000000 | 1:1000, n = 1000000 |
|---|---|---|---|---|---|---|---|---|
| std::set_intersection | 6.85 | 5.02 | 42.9 | 406 | 6.95 | 11.7 | 55.4 | 417 |
| Lemire SIMDintersection | 1.76 (0.26) | 1.77 (0.35) | 3.05 (0.071) | 7.4 (0.018) | 2.07 (0.3) | 8.47 (0.73) | 4.34 (0.078) | 8.01 (0.019) |
| Roaring and | 0.0841 (0.012) | 0.824 (0.16) | 1.44 (0.034) | 4.8 (0.012) | 0.084 (0.012) | 0.831 (0.071) | 1.16 (0.021) | 4.02 (0.0096) |
| ADS::intersect | 5.16 (0.75) | 2.53 (0.5) | 3.35 (0.078) | 6.3 (0.016) | 5.39 (0.78) | 3.71 (0.32) | 4.76 (0.086) | 9.22 (0.022) |
| ADS::intersectMerge | 8.83 (1.3) | 11.3 (2.2) | 67 (1.6) | 635 (1.6) | 8.46 (1.2) | 15.8 (1.4) | 73.5 (1.3) | 652 (1.6) |
| ADS::intersectDoubling | 10 (1.5) | 12.6 (2.5) | 11.6 (0.27) | 17.2 (0.042) | 9.63 (1.4) | 19.2 (1.6) | 36.6 (0.66) | 16.6 (0.04) |
| ADS::intersectMutualPartition | 16.6 (2.4) | 29 (5.8) | 11.7 (0.27) | 14.1 (0.035) | 16.2 (2.3) | 32.2 (2.8) | 53.6 (0.97) | 15.3 (0.037) |

**mfset** (noise A/A at most 1%)

| | random merges, n = 100000 | random queries, n = 100000 | chain merges, n = 100000 | random merges, n = 1000000 | random queries, n = 1000000 | chain merges, n = 1000000 |
|---|---|---|---|---|---|---|
| boost::disjoint_sets | 11.1 | 2 | 11.6 | 14.3 | 3.76 | 13.7 |
| ADS::RemUnionFind | 11.7 (1.1) | 2.38 (1.2) | 1.36 (0.12) | 13.6 (0.95) | 4.15 (1.1) | 1.75 (0.13) |
| ADS::UnionFind | 10.2 (0.92) | 2.05 (1) | 9.22 (0.79) | 13.6 (0.95) | 3.71 (0.99) | 10.7 (0.78) |
| ADS::MFSet | 13.9 (1.3) | 3.03 (1.5) | 14 (1.2) | 18.4 (1.3) | 5.2 (1.4) | 16.8 (1.2) |

**boolset** (noise A/A at most 14%)

| | union, n = 100000 | intersection, n = 100000 | difference, n = 100000 | symmetric difference, n = 100000 | contains, n = 100000 | visit, n = 100000 | union, n = 1000000 | intersection, n = 1000000 | difference, n = 1000000 | symmetric difference, n = 1000000 | contains, n = 1000000 | visit, n = 1000000 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| boost::dynamic_bitset | 0.442 | 0.422 | 0.422 | 0.429 | 0.653 | 1.88 | 0.499 | 0.497 | 0.499 | 0.5 | 0.675 | 1.89 |
| Roaring | 0.467 (1.1) | 0.55 (1.3) | 0.461 (1.1) | 0.461 (1.1) | 4.64 (7.1) | 0.738 (0.39) | 0.352 (0.71) | 0.444 (0.89) | 0.344 (0.69) | 0.345 (0.69) | 8.79 (13) | 0.757 (0.4) |
| ADS::BoolSet | 0.256 (0.58) | 0.237 (0.56) | 0.237 (0.56) | 0.243 (0.57) | 0.573 (0.88) | 0.223 (0.12) | 0.225 (0.45) | 0.225 (0.45) | 0.225 (0.45) | 0.225 (0.45) | 0.638 (0.95) | 0.263 (0.14) |

**bitmap** (noise A/A at most 9%)

| | dense build, n = 100000 | dense union, n = 100000 | dense intersection, n = 100000 | dense difference, n = 100000 | dense symmetric difference, n = 100000 | dense contains, n = 100000 | dense visit, n = 100000 | medium build, n = 100000 | medium union, n = 100000 | medium intersection, n = 100000 | medium difference, n = 100000 | medium symmetric difference, n = 100000 | medium contains, n = 100000 | medium visit, n = 100000 | sparse build, n = 100000 | sparse union, n = 100000 | sparse intersection, n = 100000 | sparse difference, n = 100000 | sparse symmetric difference, n = 100000 | sparse contains, n = 100000 | sparse visit, n = 100000 | dense build, n = 1000000 | dense union, n = 1000000 | dense intersection, n = 1000000 | dense difference, n = 1000000 | dense symmetric difference, n = 1000000 | dense contains, n = 1000000 | dense visit, n = 1000000 | medium build, n = 1000000 | medium union, n = 1000000 | medium intersection, n = 1000000 | medium difference, n = 1000000 | medium symmetric difference, n = 1000000 | medium contains, n = 1000000 | medium visit, n = 1000000 | sparse build, n = 1000000 | sparse union, n = 1000000 | sparse intersection, n = 1000000 | sparse difference, n = 1000000 | sparse symmetric difference, n = 1000000 | sparse contains, n = 1000000 | sparse visit, n = 1000000 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Roaring | 4.17 | 0.0656 | 0.0661 | 0.0268 | 0.0374 | 8.77 | 1.69 | 3.49 | 2.63 | 0.32 | 0.388 | 2.01 | 34.5 | 1.36 | 6.53 | 4.95 | 1.37 | 2 | 3.13 | 42.7 | 1.46 | 4.23 | 0.0267 | 0.0812 | 0.0251 | 0.0254 | 15.7 | 1.72 | 3.75 | 2.66 | 0.786 | 0.78 | 2.22 | 55.3 | 1.36 | 6.42 | 5.47 | 1.98 | 2.47 | 3.46 | 63.1 | 1.48 |
| ADS::RoaringBitmap | 1.53 (0.37) | 0.0474 (0.72) | 0.149 (2.3) | 0.0665 (2.5) | 0.139 (3.7) | 3.97 (0.45) | 0.8 (0.47) | 0.34 (0.098) | 2.1 (0.8) | 4.72 (15) | 2.97 (7.6) | 8.02 (4) | 26.4 (0.76) | 1.1 (0.81) | 0.969 (0.15) | 3.43 (0.69) | 5.01 (3.7) | 3.72 (1.9) | 5.36 (1.7) | 29.1 (0.68) | 1.24 (0.85) | 1.56 (0.37) | 0.0213 (0.8) | 0.245 (3) | 0.0221 (0.88) | 0.0248 (0.98) | 6.89 (0.44) | 1.07 (0.62) | 0.354 (0.094) | 2.38 (0.89) | 5.08 (6.5) | 3.1 (4) | 8.3 (3.7) | 44.8 (0.81) | 1.1 (0.81) | 1.06 (0.17) | 3.73 (0.68) | 5.52 (2.8) | 4.23 (1.7) | 5.44 (1.6) | 46.2 (0.73) | 1.24 (0.84) |
| ADS::RoaringBitmap on CRoaring | 4.46 (1.1) | 0.0653 (1) | 0.0643 (0.97) | 0.0256 (0.96) | 0.0348 (0.93) | 12.2 (1.4) | 4.15 (2.5) | 3.83 (1.1) | 2.62 (1) | 0.326 (1) | 0.386 (0.99) | 1.99 (0.99) | 39.1 (1.1) | 2.45 (1.8) | 6.98 (1.1) | 4.87 (0.98) | 1.3 (0.95) | 1.78 (0.89) | 3.15 (1) | 46.2 (1.1) | 2.66 (1.8) | 4.47 (1.1) | 0.0261 (0.98) | 0.0813 (1) | 0.0247 (0.98) | 0.025 (0.98) | 19.8 (1.3) | 4.2 (2.4) | 3.94 (1.1) | 2.66 (1) | 0.774 (0.98) | 0.787 (1) | 2.21 (1) | 61.7 (1.1) | 2.46 (1.8) | 6.75 (1.1) | 5.48 (1) | 1.98 (1) | 2.48 (1) | 3.49 (1) | 68.2 (1.1) | 2.67 (1.8) |

**tries** (noise A/A at most 3%)

| | urls insert, n = 100000 | urls lookup hit, n = 100000 | urls lookup miss, n = 100000 | urls visit, n = 100000 | urls prefix, n = 100000 | words insert, n = 100000 | words lookup hit, n = 100000 | words lookup miss, n = 100000 | words visit, n = 100000 | words prefix, n = 100000 | urls insert, n = 1000000 | urls lookup hit, n = 1000000 | urls lookup miss, n = 1000000 | urls visit, n = 1000000 | urls prefix, n = 1000000 | words insert, n = 1000000 | words lookup hit, n = 1000000 | words lookup miss, n = 1000000 | words visit, n = 1000000 | words prefix, n = 1000000 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| std::map | 546 | 437 | 431 | 26.4 | 29.9 | 325 | 281 | 288 | 21.6 | 31.1 | 1.43e+03 | 1.31e+03 | 1.33e+03 | 119 | 114 | 829 | 807 | 809 | 109 | 98 |
| std::unordered_map | 219 (0.4) | 77.4 (0.18) | 57.4 (0.13) | 18.6 (0.7) |  | 104 (0.32) | 33.3 (0.12) | 31.6 (0.11) | 13.8 (0.64) |  | 566 (0.4) | 216 (0.17) | 179 (0.13) | 95.9 (0.81) |  | 280 (0.34) | 118 (0.15) | 99.9 (0.12) | 70.6 (0.65) |  |
| absl::btree_map | 415 (0.76) | 339 (0.77) | 340 (0.79) | 5.63 (0.21) | 9.79 (0.33) | 297 (0.91) | 215 (0.77) | 229 (0.79) | 4.79 (0.22) | 11.4 (0.37) | 901 (0.63) | 836 (0.64) | 877 (0.66) | 23 (0.19) | 30.3 (0.27) | 567 (0.68) | 504 (0.62) | 541 (0.67) | 21.1 (0.19) | 24.8 (0.25) |
| tsl::htrie_map | 499 (0.91) | 86 (0.2) | 83.3 (0.19) | 6.02 (0.23) | 302 (10) | 120 (0.37) | 52.1 (0.19) | 53.8 (0.19) | 3.91 (0.18) | 903 (29) | 626 (0.44) | 206 (0.16) | 184 (0.14) | 19.6 (0.17) | 45.1 (0.4) | 232 (0.28) | 76.5 (0.095) | 62 (0.077) | 11.7 (0.11) | 74 (0.75) |
| libart | 279 (0.51) | 109 (0.25) | 78.8 (0.18) | 11.1 (0.42) | 12.3 (0.41) | 90.3 (0.28) | 34.2 (0.12) | 26.3 (0.091) | 8.82 (0.41) | 8.36 (0.27) | 542 (0.38) | 279 (0.21) | 177 (0.13) | 44.6 (0.38) | 42.2 (0.37) | 211 (0.25) | 120 (0.15) | 68.5 (0.085) | 38.5 (0.35) | 35.4 (0.36) |
| ADS::AdaptiveRadixTree | 229 (0.42) | 93.8 (0.21) | 68.6 (0.16) | 13.3 (0.51) | 10.3 (0.34) | 78.9 (0.24) | 39.1 (0.14) | 31.5 (0.11) | 11.5 (0.53) | 8.49 (0.27) | 429 (0.3) | 271 (0.21) | 178 (0.13) | 49.2 (0.41) | 27.2 (0.24) | 156 (0.19) | 148 (0.18) | 85.5 (0.11) | 41.4 (0.38) | 23.1 (0.24) |
| ADS::Trie | 4.38e+03 (8) | 1.49e+03 (3.4) | 719 (1.7) | 695 (26) | 745 (25) | 1.49e+03 (4.6) | 1.43e+03 (5.1) | 322 (1.1) | 1.39e+03 (64) | 764 (25) | 5.41e+03 (3.8) | 7.14e+03 (5.5) | 2.27e+03 (1.7) | 4.69e+03 (39) | 4.78e+03 (42) | 2.22e+03 (2.7) | 2.05e+03 (2.5) | 895 (1.1) | 1.59e+03 (15) | 1.55e+03 (16) |
| ADS::RadixTree | 591 (1.1) | 374 (0.85) | 307 (0.71) | 85.8 (3.3) | 97.4 (3.3) | 386 (1.2) | 297 (1.1) | 277 (0.96) | 61.3 (2.8) | 77.9 (2.5) | 1.38e+03 (0.97) | 1.16e+03 (0.89) | 980 (0.74) | 271 (2.3) | 333 (2.9) | 1.07e+03 (1.3) | 923 (1.1) | 834 (1) | 179 (1.6) | 196 (2) |

**lavector** (noise A/A at most 3%)

| | build uniform, n = 100000 | access uniform, n = 100000 | nextGEQ uniform, n = 100000 | build clustered, n = 100000 | access clustered, n = 100000 | nextGEQ clustered, n = 100000 | build line, n = 100000 | access line, n = 100000 | nextGEQ line, n = 100000 | build postings, n = 100000 | access postings, n = 100000 | nextGEQ postings, n = 100000 | build uniform, n = 1000000 | access uniform, n = 1000000 | nextGEQ uniform, n = 1000000 | build clustered, n = 1000000 | access clustered, n = 1000000 | nextGEQ clustered, n = 1000000 | build line, n = 1000000 | access line, n = 1000000 | nextGEQ line, n = 1000000 | build postings, n = 1000000 | access postings, n = 1000000 | nextGEQ postings, n = 1000000 | build uniform, n = 10000000 | access uniform, n = 10000000 | nextGEQ uniform, n = 10000000 | build clustered, n = 10000000 | access clustered, n = 10000000 | nextGEQ clustered, n = 10000000 | build line, n = 10000000 | access line, n = 10000000 | nextGEQ line, n = 10000000 | build postings, n = 10000000 | access postings, n = 10000000 | nextGEQ postings, n = 10000000 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| ADS::LAVector | 45.9 | 13.7 | 50.1 | 47.4 | 12.1 | 29.1 | 17.9 | 5.5 | 27.9 | 45 | 12.3 | 50.2 | 45.9 | 21.1 | 71 | 48 | 12.3 | 36.4 | 17.9 | 6.62 | 30.3 | 45.3 | 20 | 72.2 | 46.1 | 54.1 | 159 | 47.8 | 22.7 | 54.1 | 18 | 8.57 | 37.7 | 45.3 | 51.2 | 155 |
| ADS::LAVector tuned | 287 (6.2) | 8.48 (0.62) | 59.8 (1.2) | 380 (8) | 11.7 (0.97) | 31.1 (1.1) | 216 (12) | 5.3 (0.96) | 30.1 (1.1) | 280 (6.2) | 9.18 (0.75) | 62.7 (1.2) | 318 (6.9) | 13.6 (0.65) | 72.1 (1) | 396 (8.3) | 14.6 (1.2) | 39.1 (1.1) | 245 (14) | 6.15 (0.93) | 32.3 (1.1) | 316 (7) | 11.1 (0.56) | 72.4 (1) | 350 (7.6) | 19.1 (0.35) | 102 (0.64) | 427 (8.9) | 22.2 (0.98) | 57 (1.1) | 270 (15) | 8.35 (0.97) | 40 (1.1) | 342 (7.6) | 16.1 (0.32) | 102 (0.66) |
| ADS::EliasFano | 3.42 (0.074) | 10.2 (0.74) | 27.5 (0.55) | 2.92 (0.062) | 10.5 (0.87) | 18.3 (0.63) | 3.25 (0.18) | 9.75 (1.8) | 22 (0.79) | 3.21 (0.071) | 9.56 (0.78) | 29.2 (0.58) | 3.45 (0.075) | 12.3 (0.58) | 31.4 (0.44) | 3.19 (0.067) | 12.4 (1) | 20.6 (0.57) | 3.26 (0.18) | 11.7 (1.8) | 25.7 (0.85) | 3.41 (0.075) | 11.6 (0.58) | 33.5 (0.46) | 3.46 (0.075) | 17.1 (0.32) | 40 (0.25) | 3.2 (0.067) | 17.2 (0.76) | 26.2 (0.48) | 3.25 (0.18) | 16.2 (1.9) | 33.5 (0.89) | 3.41 (0.075) | 16.4 (0.32) | 43.3 (0.28) |
| ADS::PartitionedEliasFano | 3.36 (0.073) | 11.2 (0.82) | 40.6 (0.81) | 2.97 (0.063) | 11.8 (0.98) | 25.3 (0.87) | 3.29 (0.18) | 11.2 (2) | 39.6 (1.4) | 3.35 (0.074) | 11.2 (0.91) | 40 (0.8) | 3.44 (0.075) | 14.5 (0.69) | 45.9 (0.65) | 3.06 (0.064) | 14.7 (1.2) | 30.5 (0.84) | 3.31 (0.19) | 14.1 (2.1) | 44.6 (1.5) | 3.42 (0.075) | 14.4 (0.72) | 45.4 (0.63) | 3.54 (0.077) | 23.7 (0.44) | 60.7 (0.38) | 3.17 (0.066) | 24.1 (1.1) | 46.6 (0.86) | 3.42 (0.19) | 23.4 (2.7) | 59.1 (1.6) | 3.52 (0.078) | 23.6 (0.46) | 60.5 (0.39) |
| la_vector | 52.2 (1.1) | 15.7 (1.1) | 42.2 (0.84) | 52.5 (1.1) | 14.9 (1.2) | 41.5 (1.4) | 20.4 (1.1) | 7.85 (1.4) | 26.4 (0.95) | 50.1 (1.1) | 16.6 (1.4) | 42.6 (0.85) | 66.8 (1.5) | 26.4 (1.2) | 67.2 (0.95) | 52.1 (1.1) | 17.9 (1.5) | 49 (1.3) | 20.4 (1.1) | 8.83 (1.3) | 28.4 (0.94) | 64 (1.4) | 26.2 (1.3) | 65.8 (0.91) | 55.8 (1.2) | 99.4 (1.8) | 173 (1.1) | 52.2 (1.1) | 29.1 (1.3) | 72.3 (1.3) | 20.4 (1.1) | 11.2 (1.3) | 34.1 (0.91) | 58.4 (1.3) | 83.3 (1.6) | 149 (0.96) |
| la_vector_opt | 464 (10) | 15.1 (1.1) | 65.9 (1.3) | 535 (11) | 15.9 (1.3) | 37 (1.3) | 363 (20) | 8.33 (1.5) | 32.2 (1.2) | 468 (10) | 14.9 (1.2) | 68.1 (1.4) | 506 (11) | 18.4 (0.87) | 75.5 (1.1) | 592 (12) | 19.7 (1.6) | 44 (1.2) | 357 (20) | 15.3 (2.3) | 41.9 (1.4) | 510 (11) | 18.1 (0.9) | 77 (1.1) | 571 (12) | 28.6 (0.53) | 109 (0.69) | 687 (14) | 34.5 (1.5) | 71 (1.3) | 392 (22) | 17.6 (2.1) | 49.8 (1.3) | 575 (13) | 28.2 (0.55) | 107 (0.69) |
| sdsl::sd_vector | 4.36 (0.095) | 18.4 (1.3) | 33.1 (0.66) | 4.29 (0.09) | 21.1 (1.7) | 22.8 (0.78) | 4.35 (0.24) | 17.7 (3.2) | 27.8 (1) | 4.43 (0.099) | 17.8 (1.4) | 34.7 (0.69) | 4.26 (0.093) | 22.1 (1) | 39.6 (0.56) | 4.23 (0.088) | 25 (2) | 26.1 (0.72) | 4.1 (0.23) | 21.2 (3.2) | 33.9 (1.1) | 4.35 (0.096) | 21.1 (1.1) | 41.3 (0.57) | 4.73 (0.1) | 31.3 (0.58) | 54.4 (0.34) | 4.68 (0.098) | 34.8 (1.5) | 35.2 (0.65) | 4.5 (0.25) | 30 (3.5) | 47.1 (1.3) | 4.59 (0.1) | 33.9 (0.66) | 48.6 (0.31) |

**pgm** (noise A/A at most 1%)

| | build uniform, n = 100000 | lowerBound uniform, n = 100000 | build lognormal, n = 100000 | lowerBound lognormal, n = 100000 | build clustered, n = 100000 | lowerBound clustered, n = 100000 | build uniform, n = 1000000 | lowerBound uniform, n = 1000000 | build lognormal, n = 1000000 | lowerBound lognormal, n = 1000000 | build clustered, n = 1000000 | lowerBound clustered, n = 1000000 | build uniform, n = 10000000 | lowerBound uniform, n = 10000000 | build lognormal, n = 10000000 | lowerBound lognormal, n = 10000000 | build clustered, n = 10000000 | lowerBound clustered, n = 10000000 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| ADS::PGMIndex | 17.5 | 32.4 | 21.8 | 45.7 | 27.1 | 49.7 | 17.1 | 37.9 | 18 | 53.1 | 27.4 | 67.1 | 17.1 | 108 | 17.1 | 145 | 27.7 | 132 |
| ADS::CompressedPGMIndex | 26.1 (1.5) | 49.5 (1.5) | 30.6 (1.4) | 65.4 (1.4) | 36.3 (1.3) | 71.9 (1.4) | 26.1 (1.5) | 60.1 (1.6) | 27 (1.5) | 76.2 (1.4) | 37.1 (1.4) | 86 (1.3) | 42.8 (2.5) | 162 (1.5) | 46.4 (2.7) | 172 (1.2) | 58.1 (2.1) | 179 (1.4) |
| pgm::PGMIndex | 20.7 (1.2) | 53.4 (1.6) | 25.7 (1.2) | 66.7 (1.5) | 32.4 (1.2) | 71.4 (1.4) | 20.6 (1.2) | 68.1 (1.8) | 21.8 (1.2) | 84.1 (1.6) | 32.7 (1.2) | 89.7 (1.3) | 20.5 (1.2) | 135 (1.2) | 20.6 (1.2) | 157 (1.1) | 32.8 (1.2) | 157 (1.2) |
| pgm::CompressedPGMIndex | 20.4 (1.2) | 75.2 (2.3) | 26 (1.2) | 99.1 (2.2) | 34.4 (1.3) | 112 (2.3) | 20.7 (1.2) | 99.2 (2.6) | 22.1 (1.2) | 128 (2.4) | 35.2 (1.3) | 145 (2.2) | 20.7 (1.2) | 245 (2.3) | 20.8 (1.2) | 270 (1.9) | 35.8 (1.3) | 280 (2.1) |

**dynamic** (noise A/A at most 3%)

| | insert, n = 100000 | lookup hit, n = 100000 | lookup miss, n = 100000 | lowerBound, n = 100000 | mixed, n = 100000 | insert, n = 1000000 | lookup hit, n = 1000000 | lookup miss, n = 1000000 | lowerBound, n = 1000000 | mixed, n = 1000000 | insert, n = 10000000 | lookup hit, n = 10000000 | lookup miss, n = 10000000 | lowerBound, n = 10000000 | mixed, n = 10000000 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| ADS::DynamicPGMIndex | 73.5 | 77 | 23.4 | 97.3 | 136 | 89.3 | 150 | 30.1 | 193 | 227 | 146 | 367 | 50.2 | 544 | 304 |
| std::map | 191 (2.6) | 163 (2.1) | 161 (6.9) | 161 (1.7) | 204 (1.5) | 556 (6.2) | 592 (3.9) | 572 (19) | 569 (2.9) | 650 (2.9) | 1.26e+03 (8.6) | 1.32e+03 (3.6) | 1.31e+03 (26) | 1.3e+03 (2.4) | 1.36e+03 (4.5) |
| ADS::BTreeMap | 62.5 (0.85) | 22.3 (0.29) | 21.7 (0.93) | 19.3 (0.2) | 52 (0.38) | 97.1 (1.1) | 45.8 (0.3) | 44.3 (1.5) | 43.5 (0.23) | 107 (0.47) | 230 (1.6) | 132 (0.36) | 129 (2.6) | 127 (0.23) | 233 (0.77) |
| pgm::DynamicPGMIndex | 74.1 (1) | 69.4 (0.9) | 68.7 (2.9) | 77.9 (0.8) | 87.3 (0.64) | 81.3 (0.91) | 177 (1.2) | 185 (6.1) | 210 (1.1) | 156 (0.69) | 148 (1) | 345 (0.94) | 350 (7) | 376 (0.69) | 342 (1.1) |

**stringdicts** (noise A/A at most 2%)

| | urls build, n = 100000 | urls lookup hit, n = 100000 | urls lookup miss, n = 100000 | urls access, n = 100000 | urls prefix, n = 100000 | words build, n = 100000 | words lookup hit, n = 100000 | words lookup miss, n = 100000 | words access, n = 100000 | words prefix, n = 100000 | urls build, n = 1000000 | urls lookup hit, n = 1000000 | urls lookup miss, n = 1000000 | urls access, n = 1000000 | urls prefix, n = 1000000 | words build, n = 1000000 | words lookup hit, n = 1000000 | words lookup miss, n = 1000000 | words access, n = 1000000 | words prefix, n = 1000000 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| ADS::SuccinctPatriciaTrie | 53.4 | 680 | 622 | 750 | 549 | 44.3 | 526 | 479 | 512 | 472 | 105 | 995 | 922 | 1.08e+03 | 766 | 49.2 | 769 | 687 | 733 | 702 |
| ADS::RearCodedDictionary | 157 (2.9) | 861 (1.3) | 835 (1.3) | 638 (0.85) | 1.47e+03 (2.7) | 53.5 (1.2) | 491 (0.93) | 491 (1) | 336 (0.66) | 868 (1.8) | 324 (3.1) | 1e+03 (1) | 950 (1) | 654 (0.61) | 1.62e+03 (2.1) | 59.1 (1.2) | 564 (0.73) | 557 (0.81) | 355 (0.49) | 969 (1.4) |
| ADS::FrontCodedDictionary | 51.7 (0.97) | 643 (0.95) | 621 (1) | 177 (0.24) | 665 (1.2) | 17 (0.38) | 507 (0.96) | 512 (1.1) | 166 (0.32) | 643 (1.4) | 172 (1.6) | 1.01e+03 (1) | 956 (1) | 275 (0.25) | 1e+03 (1.3) | 22.4 (0.45) | 741 (0.96) | 731 (1.1) | 228 (0.31) | 953 (1.4) |
| ADS::PatriciaTrie | 214 (4) | 484 (0.71) | 381 (0.61) | 24.4 (0.033) | 315 (0.57) | 61.7 (1.4) | 288 (0.55) | 237 (0.49) | 11.2 (0.022) | 316 (0.67) | 471 (4.5) | 1.03e+03 (1) | 857 (0.93) | 91.8 (0.085) | 428 (0.56) | 189 (3.8) | 712 (0.93) | 561 (0.82) | 20.7 (0.028) | 495 (0.7) |
| std::lower_bound | 88.4 (1.7) | 321 (0.47) | 293 (0.47) | 26.5 (0.035) | 1.18e+03 (2.1) | 9.62 (0.22) | 198 (0.38) | 196 (0.41) | 13.4 (0.026) | 163 (0.34) | 242 (2.3) | 739 (0.74) | 726 (0.79) | 94.8 (0.088) | 2.07e+04 (27) | 14.2 (0.29) | 342 (0.44) | 331 (0.48) | 24.6 (0.034) | 1.23e+03 (1.8) |
| tsl::htrie_map | 492 (9.2) | 86.1 (0.13) | 85.3 (0.14) |  | 3.09e+04 (56) | 113 (2.6) | 53.8 (0.1) | 54.8 (0.11) |  | 1.99e+04 (42) | 463 (4.4) | 222 (0.22) | 198 (0.21) |  | 5.62e+04 (73) | 165 (3.4) | 83.2 (0.11) | 73 (0.11) |  | 1.4e+04 (20) |
| marisa::Trie | 737 (14) | 941 (1.4) | 591 (0.95) | 748 (1) | 7.34e+04 (1.3e+02) | 414 (9.3) | 445 (0.85) | 342 (0.71) | 322 (0.63) | 4.33e+03 (9.2) | 1.11e+03 (11) | 1.29e+03 (1.3) | 896 (0.97) | 1.01e+03 (0.93) | 6.78e+05 (8.9e+02) | 493 (10) | 548 (0.71) | 450 (0.66) | 407 (0.56) | 3.75e+04 (53) |
| tx_tool::tx | 709 (13) | 3.64e+03 (5.4) | 1.36e+03 (2.2) | 3.73e+03 (5) | 5.28e+05 (9.6e+02) | 254 (5.7) | 1.02e+03 (1.9) | 249 (0.52) | 1.1e+03 (2.2) | 1.76e+04 (37) | 1.5e+03 (14) | 4.79e+03 (4.8) | 1.81e+03 (2) | 5.01e+03 (4.6) | 3.89e+06 (5.1e+03) | 345 (7) | 1.36e+03 (1.8) | 406 (0.59) | 1.45e+03 (2) | 1.56e+05 (2.2e+02) |
| path_decomposed_trie | 534 (10) | 419 (0.62) | 351 (0.56) | 442 (0.59) |  | 278 (6.3) | 303 (0.58) | 269 (0.56) | 325 (0.64) |  | 648 (6.2) | 721 (0.72) | 575 (0.62) | 619 (0.57) |  | 294 (6) | 467 (0.61) | 429 (0.62) | 447 (0.61) |  |

**allocators** (noise A/A at most 2%)

| | list, n = 100000 | map, n = 100000 | unordered_map, n = 100000 | shared_ptr, n = 100000 | cross-thread, n = 100000 | list, n = 1000000 | map, n = 1000000 | unordered_map, n = 1000000 | shared_ptr, n = 1000000 | cross-thread, n = 1000000 |
|---|---|---|---|---|---|---|---|---|---|---|
| std::allocator | 9.39 | 99.2 | 26.4 | 10.6 | 51.6 | 17.4 | 207 | 61.4 | 23.6 | 52.5 |
| std::pmr::unsynchronized_pool_resource | 16 (1.7) | 97.8 (0.99) | 35.6 (1.3) | 23.9 (2.3) |  | 34.8 (2) | 244 (1.2) | 92.2 (1.5) | 72.9 (3.1) |  |
| boost::fast_pool_allocator | 11.2 (1.2) | 80.2 (0.81) | 30.5 (1.2) | 11 (1) |  | 27.4 (1.6) | 205 (0.99) | 72.2 (1.2) | 62.6 (2.7) |  |
| mimalloc | 5.19 (0.55) | 66.5 (0.67) | 19.5 (0.74) | 5.94 (0.56) | 38.3 (0.74) | 10.9 (0.63) | 140 (0.68) | 45.3 (0.74) | 14.7 (0.62) | 54.6 (1) |
| ADS::PoolAllocator | 4.46 (0.47) | 72.6 (0.73) | 19 (0.72) | 5.4 (0.51) |  | 9.07 (0.52) | 173 (0.83) | 39.8 (0.65) | 16.9 (0.72) |  |
| ADS::PoolAllocator concurrent | 4.7 (0.5) | 72.8 (0.73) | 20.4 (0.77) | 5.71 (0.54) | 23.4 (0.45) | 9.32 (0.54) | 172 (0.83) | 44.6 (0.73) | 16.8 (0.71) | 25.4 (0.48) |
| std::pmr::synchronized_pool_resource |  |  |  |  | 9.7e+03 (1.9e+02) |  |  |  |  | 8.51e+03 (1.6e+02) |
| boost::fast_pool_allocator mutex |  |  |  |  | 171 (3.3) |  |  |  |  | 187 (3.6) |

**positions** (noise A/A at most 4%)

| | build, n = 100000 | lookup, n = 100000 | renumber, n = 100000 | renumber-one, n = 100000 | renumber-array, n = 100000 | renumber-array-one, n = 100000 | build, n = 1000000 | lookup, n = 1000000 | renumber, n = 1000000 | renumber-one, n = 1000000 | renumber-array, n = 1000000 | renumber-array-one, n = 1000000 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| std::unordered_map | 47.8 | 5.79 | 6.23 | 1.9 |  |  | 40.2 | 23 | 14.5 | 2.07 |  |  |
| boost::unordered_flat_map | 31.6 (0.66) | 6.51 (1.1) | 4.01 (0.64) | 1.65 (0.87) |  |  | 39.5 (0.98) | 15.7 (0.68) | 6.95 (0.48) | 2.79 (1.3) |  |  |
| ADS::FlatHashTable | 29.8 (0.62) | 7.9 (1.4) |  |  |  |  | 21.8 (0.54) | 19.2 (0.84) |  |  |  |  |
| ADS::PositionIndex | 32.7 (0.68) | 7.5 (1.3) | 3.81 (0.61) | 2.31 (1.2) |  |  | 26 (0.65) | 18 (0.78) | 5.79 (0.4) | 3.61 (1.7) |  |  |
| ADS::PositionIndex observer |  |  |  |  | 1.29 | 0.0523 |  |  |  |  | 1.44 | 0.0742 |
| ADS::PositionIndex by hand |  |  |  |  | 5.26 | 2.46 |  |  |  |  | 6.93 | 3.62 |

**assembly** (noise A/A at most 0%)

| | random, n = 100000 | repeated, n = 100000 | bundle, n = 100000 | random, n = 1000000 | repeated, n = 1000000 | bundle, n = 1000000 |
|---|---|---|---|---|---|---|
| ADS::assembleCsc | 11.8 | 9.3 |  | 13.7 | 11.5 |  |
| Eigen::setFromTriplets | 17.3 (1.5) | 9.05 (0.97) |  | 23.4 (1.7) | 13.6 (1.2) |  |
| std::map | 246 (21) | 184 (20) |  | 659 (48) | 380 (33) |  |
| ADS::DynamicCsr |  |  | 1.06 |  |  | 1.16 |
| std::vector rows |  |  | 2.83 |  |  | 4.49 |

**fingerprints** (noise A/A at most 3%)

| | dense8, n = 100000 | dense64, n = 100000 | dense512, n = 100000 | sparse8, n = 100000 | sparse64, n = 100000 | equal64, n = 100000 | dense8, n = 1000000 | dense64, n = 1000000 | dense512, n = 1000000 | sparse8, n = 1000000 | sparse64, n = 1000000 | equal64, n = 1000000 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| ADS::rowFingerprint | 1.03 | 0.386 | 0.346 | 1.19 | 0.568 |  | 1.04 | 0.388 | 0.352 | 1.2 | 0.58 |  |
| std::hash | 3.86 (3.7) | 3.81 (9.9) | 3.79 (11) | 3.86 (3.2) | 3.81 (6.7) |  | 3.88 (3.7) | 3.83 (9.9) | 3.82 (11) | 3.88 (3.2) | 3.84 (6.6) |  |
| boost::hash_range | 1.89 (1.8) | 3.34 (8.7) | 3.61 (10) | 3.82 (3.2) | 6.61 (12) |  | 1.9 (1.8) | 3.36 (8.7) | 3.63 (10) | 3.82 (3.2) | 6.6 (11) |  |
| ADS::sameRow |  |  |  |  |  | 0.17 |  |  |  |  |  | 0.188 |
| std::equal |  |  |  |  |  | 0.423 |  |  |  |  |  | 0.418 |

**reopt sssp** (noise A/A at most 0%)

| | single, n = 10000 | batch, n = 10000 | single, n = 100000 | batch, n = 100000 |
|---|---|---|---|---|
| observer | 2.65e+03 | 707 | 3.81e+04 | 2.35e+03 |
| scratch | 1.63e+06 (6.1e+02) | 4.39e+03 (6.2) | 4.11e+07 (1.1e+03) | 1.11e+04 (4.7) |

**reopt mst** (noise A/A at most 0%)

| | single, n = 10000 | batch, n = 10000 | single, n = 100000 | batch, n = 100000 |
|---|---|---|---|---|
| observer | 3.8e+03 | 3.5e+03 | 1.3e+04 | 8.05e+03 |
| scratch | 2.98e+06 (7.9e+02) | 7.72e+03 (2.2) | 4.61e+07 (3.5e+03) | 1.24e+04 (1.5) |

**reopt flow** (noise A/A at most 0%)

| | single, n = 10000 | batch, n = 10000 | single, n = 100000 | batch, n = 100000 |
|---|---|---|---|---|
| observer | 2.03e+03 | 4.46e+03 | 870 | 3.05e+03 |
| scratch | 9.61e+06 (4.7e+03) | 2.42e+04 (5.4) | 1.07e+08 (1.2e+05) | 3.05e+04 (10) |

**link-cut** (noise A/A at most 0%)

| | random, n = 10000 | random, n = 100000 |
|---|---|---|
| LinkCutTree | 257 | 847 |
| parents | 280 (1.1) | 1.62e+03 (1.9) |

**rollback** (noise A/A at most 2%)

| | random, n = 10000 | random, n = 100000 |
|---|---|---|
| RollbackUnionFind | 6.71 | 18.3 |
| UnionFind | 3.04 (0.45) | 12.7 (0.69) |

**offline** (noise A/A at most 0%)

| | random, n = 10000 | random, n = 100000 |
|---|---|---|
| offlineConnectivity | 262 | 413 |
| rebuild | 3.51e+03 (13) |  |

**flow** (noise A/A at most 1%)

| | random, n = 10000 | rmf, n = 10000 | grid, n = 10000 | random, n = 100000 | rmf, n = 100000 | grid, n = 100000 |
|---|---|---|---|---|---|---|
| ADS push-relabel | 7.98 | 314 | 426 | 20.6 | 807 | 903 |
| ADS Dinic | 103 (13) | 2.6e+03 (8.3) | 1.81e+03 (4.3) | 340 (17) | 1.76e+04 (22) | 5.26e+03 (5.8) |
| LEMON Preflow | 16.5 (2.1) | 1.64e+03 (5.2) | 741 (1.7) | 67.3 (3.3) | 1.51e+04 (19) | 2.96e+03 (3.3) |
| Boost push-relabel | 101 (13) | 528 (1.7) | 695 (1.6) | 394 (19) | 1.99e+03 (2.5) | 2.32e+03 (2.6) |

**warm** (noise A/A at most 3%)

| | random, n = 10000 | rmf, n = 10000 | grid, n = 10000 | random, n = 100000 | rmf, n = 100000 | grid, n = 100000 |
|---|---|---|---|---|---|---|
| ADS warm push-relabel | 56.7 | 3.62e+05 | 4.93e+05 | 7.72e+06 | 3.72e+06 | 4.34e+07 |
| LEMON Preflow | 3.82e+05 (6.7e+03) | 7.69e+07 (2.1e+02) | 4.32e+07 (88) | 2.31e+07 (3) | 7.35e+09 (2e+03) | 1.76e+09 (41) |
| Boost push-relabel | 4.04e+06 (7.1e+04) | 2.31e+07 (64) | 4.03e+07 (82) | 1.62e+08 (21) | 9.69e+08 (2.6e+02) | 1.35e+09 (31) |
| ADS warm Dinic | 40.8 (0.72) | 1.93e+05 (0.53) | 5.08e+05 (1) | 6.6e+06 (0.86) | 1.95e+06 (0.52) | 8.74e+06 (0.2) |

**assign** (noise A/A at most 0%)

| | random, n = 300 | random, n = 1000 |
|---|---|---|
| ADS | 7.14e+03 | 4.12e+04 |
| LEMON MinCostAssignment | 3.13e+04 (4.4) | 2.05e+05 (5) |
| LEMON NetworkSimplex | 2.23e+04 (3.1) | 1.05e+05 (2.5) |
| ADS maxWeightMatching | 6.62e+05 (93) | 7.58e+06 (1.8e+02) |
| Boost matching | 2.46e+06 (3.4e+02) | 3.35e+07 (8.1e+02) |

**reassign** (noise A/A at most 0%)

| | random, n = 300 | random, n = 1000 |
|---|---|---|
| ADS warm | 8.07e+04 | 6.41e+05 |
| LEMON MinCostAssignment | 1.12e+07 (1.4e+02) | 2.09e+08 (3.3e+02) |
| LEMON NetworkSimplex | 6.5e+06 (81) | 9.76e+07 (1.5e+02) |
| ADS scratch | 2.73e+06 (34) | 3.91e+07 (61) |

**modifications graph** (noise A/A at most 2%)

| | random, n = 100000 | hot, n = 100000 | random, n = 1000000 | hot, n = 1000000 |
|---|---|---|---|---|
| plain | 123 | 5.35 | 175 | 5.28 |
| NoObservers | 131 (1.1) | 6.01 (1.1) | 179 (1) | 6.06 (1.1) |
| Static 1 | 147 (1.2) | 8.51 (1.6) | 215 (1.2) | 8.31 (1.6) |
| Dynamic 0 | 149 (1.2) | 10.8 (2) | 209 (1.2) | 10.8 (2) |
| Dynamic 1 | 185 (1.5) | 17 (3.2) | 288 (1.6) | 17.7 (3.3) |
| Dynamic 4 | 269 (2.2) | 21 (3.9) | 419 (2.4) | 21.3 (4) |
| Dynamic 1 batch 16 | 248 (2) | 56.8 (11) | 384 (2.2) | 56.3 (11) |
| Dynamic 1 batch 256 | 247 (2) | 45.9 (8.6) | 372 (2.1) | 45.9 (8.7) |
| Dynamic 1 quiet | 171 (1.4) | 14.5 (2.7) | 239 (1.4) | 14.8 (2.8) |

**modifications array** (noise A/A at most 2%)

| | random, n = 100000 | hot, n = 100000 | random, n = 1000000 | hot, n = 1000000 |
|---|---|---|---|---|
| plain | 0.742 | 0.385 | 1.19 | 0.384 |
| NoObservers | 0.773 (1) | 0.384 (1) | 1.2 (1) | 0.397 (1) |
| Static 1 | 2.58 (3.5) | 2.19 (5.7) | 3.24 (2.7) | 2.2 (5.7) |
| Dynamic 0 | 0.736 (0.99) | 0.551 (1.4) | 1.22 (1) | 0.564 (1.5) |
| Dynamic 1 | 7.68 (10) | 6.97 (18) | 9.1 (7.6) | 7.04 (18) |
| Dynamic 4 | 11.7 (16) | 11 (28) | 13.5 (11) | 11 (29) |
| Dynamic 1 batch 16 | 49.2 (66) | 48.4 (1.3e+02) | 54.9 (46) | 48.9 (1.3e+02) |
| Dynamic 1 batch 256 | 47.1 (63) | 32.3 (84) | 51 (43) | 34.7 (90) |
| Dynamic 1 quiet | 5.57 (7.5) | 4.58 (12) | 7.09 (6) | 4.59 (12) |

**modifications steps** (noise A/A at most 1%)

| | calls, n = 100000 | calls, n = 1000000 |
|---|---|---|
| plain | 0.0762 | 0.0859 |
| NoObservers | 0.0737 (0.97) | 0.082 (0.95) |
| Static 1 | 1.63 (21) | 1.64 (19) |
| Static<> | 0.0736 (0.97) | 0.0852 (0.99) |

**modifications heap** (noise A/A at most 2%)

| | random, n = 100000 | hot, n = 100000 | random, n = 1000000 | hot, n = 1000000 |
|---|---|---|---|---|
| NoObservers | 3.26 | 2.08 | 6.4 | 2 |
| Static 1 | 7.62 (2.3) | 4.25 (2) | 18 (2.8) | 4.12 (2.1) |
| Dynamic 0 | 3.2 (0.98) | 1.81 (0.87) | 7.5 (1.2) | 1.69 (0.84) |
| Dynamic 1 | 16.1 (4.9) | 9.9 (4.8) | 29.3 (4.6) | 9.7 (4.8) |
| Dynamic 4 | 23.5 (7.2) | 15.7 (7.5) | 40.2 (6.3) | 15.8 (7.9) |
| Dynamic 1 batch 16 | 54.6 (17) | 45.6 (22) | 75.6 (12) | 45 (22) |
| Dynamic 1 batch 256 | 52.1 (16) | 36.4 (18) | 70.4 (11) | 36 (18) |
| Dynamic 1 quiet | 13.5 (4.1) | 8.63 (4.1) | 25.9 (4) | 8.44 (4.2) |

**modifications dictionary** (noise A/A at most 5%)

| | insert-erase, n = 100000 | insert-erase, n = 1000000 |
|---|---|---|
| NoObservers | 19 | 35.6 |
| Static 1 | 20.1 (1.1) | 38.4 (1.1) |
| Dynamic 0 | 20.2 (1.1) | 37.6 (1.1) |
| Dynamic 1 | 32.9 (1.7) | 53.9 (1.5) |
| Dynamic 4 | 43.2 (2.3) | 72.8 (2) |
| Dynamic 1 batch 16 | 59.7 (3.1) | 85.5 (2.4) |
| Dynamic 1 batch 256 | 59.3 (3.1) | 84.2 (2.4) |
| Dynamic 1 quiet | 30.3 (1.6) | 51.3 (1.4) |

**modifications relay** (noise A/A at most 1%)

| | random, n = 100000 | hot, n = 100000 | rows, n = 100000 | payload 8, n = 100000 | random, n = 1000000 | hot, n = 1000000 | rows, n = 1000000 | payload 8, n = 1000000 |
|---|---|---|---|---|---|---|---|---|
| NoObservers | 0.864 | 0.825 |  |  | 1.22 | 0.832 |  |  |
| Static 1 | 2.83 (3.3) | 2.2 (2.7) |  |  | 3.7 (3) | 2.2 (2.6) |  |  |
| Dynamic 1 | 8.23 (9.5) | 7.31 (8.9) |  |  | 10 (8.2) | 7.3 (8.8) |  |  |
| Dynamic 1 batch 256 | 47.1 (55) | 32.1 (39) |  |  | 50.7 (42) | 34.4 (41) |  |  |
| Relay off | 1.12 (1.3) | 1.09 (1.3) |  |  | 1.22 (1) | 1.09 (1.3) |  |  |
| Relay Static 1 | 3.23 (3.7) | 2.36 (2.9) |  |  | 4.25 (3.5) | 2.38 (2.9) |  |  |
| Relay depth 2 Static 1 | 4.68 (5.4) | 3.43 (4.2) |  |  | 6.71 (5.5) | 3.41 (4.1) |  |  |
| Relay depth 3 Static 1 | 6.18 (7.2) | 5.16 (6.3) |  |  | 7.94 (6.5) | 5.02 (6) |  |  |
| Relay depth 4 Static 1 | 5.63 (6.5) | 4.38 (5.3) |  |  | 7.38 (6) | 4.41 (5.3) |  |  |
| Relay Dynamic 1 | 9.46 (11) | 8.28 (10) |  |  | 11.7 (9.6) | 8.27 (9.9) |  |  |
| Relay Dynamic 1 batch 256 | 66.3 (77) | 49.2 (60) |  |  | 70.4 (58) | 49.5 (60) |  |  |
| Relay per block 64 |  |  | 14.7 |  |  |  | 16.2 |  |
| Relay UnwrapAt 64 |  |  | 125 |  |  |  | 133 |  |
| Payload depth 0 |  |  |  | 3.06 |  |  |  | 3.06 |
| Payload depth 1 |  |  |  | 14.6 |  |  |  | 30.9 |
| Payload depth 2 |  |  |  | 29 |  |  |  | 29.3 |
| Payload depth 3 |  |  |  | 44.8 |  |  |  | 44.8 |
| Payload depth 4 |  |  |  | 57.5 |  |  |  | 58.7 |

**modifications channel** (noise A/A at most 3%)

| | random, n = 100000 | random, n = 1000000 |
|---|---|---|
| 3 batches 256 | 47.8 | 59.6 |
| channel 256 | 48.4 (1) | 60.5 (1) |

**modifications mirror** (noise A/A at most 0%)

| | random, n = 100000 | hot, n = 100000 | random, n = 1000000 | hot, n = 1000000 |
|---|---|---|---|---|
| Static mirror | 213 | 36.1 | 276 | 35.7 |
| Dynamic mirror | 317 (1.5) | 47.7 (1.3) | 452 (1.6) | 48.8 (1.4) |
| Dynamic mirror batch 256 | 326 (1.5) | 66.5 (1.8) | 454 (1.6) | 65.5 (1.8) |

**resolve sssp** (noise A/A at most 2%)

| | up k=1, n = 10000 | up k=4, n = 10000 | up k=16, n = 10000 | up k=64, n = 10000 | up k=256, n = 10000 | up k=1024, n = 10000 | up k=4096, n = 10000 | up k=16384, n = 10000 | down k=1, n = 10000 | down k=4, n = 10000 | down k=16, n = 10000 | down k=64, n = 10000 | down k=256, n = 10000 | down k=1024, n = 10000 | down k=4096, n = 10000 | down k=16384, n = 10000 | mixed k=1, n = 10000 | mixed k=4, n = 10000 | mixed k=16, n = 10000 | mixed k=64, n = 10000 | mixed k=256, n = 10000 | mixed k=1024, n = 10000 | mixed k=4096, n = 10000 | mixed k=16384, n = 10000 | insert k=1, n = 10000 | insert k=4, n = 10000 | insert k=16, n = 10000 | insert k=64, n = 10000 | insert k=256, n = 10000 | insert k=1024, n = 10000 | insert k=4096, n = 10000 | insert k=16384, n = 10000 | erase k=1, n = 10000 | erase k=4, n = 10000 | erase k=16, n = 10000 | erase k=64, n = 10000 | erase k=256, n = 10000 | erase k=1024, n = 10000 | up k=1, n = 100000 | up k=4, n = 100000 | up k=16, n = 100000 | up k=64, n = 100000 | up k=256, n = 100000 | up k=1024, n = 100000 | up k=4096, n = 100000 | up k=16384, n = 100000 | up k=65536, n = 100000 | up k=262144, n = 100000 | down k=1, n = 100000 | down k=4, n = 100000 | down k=16, n = 100000 | down k=64, n = 100000 | down k=256, n = 100000 | down k=1024, n = 100000 | down k=4096, n = 100000 | down k=16384, n = 100000 | down k=65536, n = 100000 | down k=262144, n = 100000 | mixed k=1, n = 100000 | mixed k=4, n = 100000 | mixed k=16, n = 100000 | mixed k=64, n = 100000 | mixed k=256, n = 100000 | mixed k=1024, n = 100000 | mixed k=4096, n = 100000 | mixed k=16384, n = 100000 | mixed k=65536, n = 100000 | mixed k=262144, n = 100000 | insert k=1, n = 100000 | insert k=4, n = 100000 | insert k=16, n = 100000 | insert k=64, n = 100000 | insert k=256, n = 100000 | insert k=1024, n = 100000 | insert k=4096, n = 100000 | insert k=16384, n = 100000 | insert k=65536, n = 100000 | insert k=262144, n = 100000 | erase k=1, n = 100000 | erase k=4, n = 100000 | erase k=16, n = 100000 | erase k=64, n = 100000 | erase k=256, n = 100000 | erase k=1024, n = 100000 | erase k=4096, n = 100000 | erase k=16384, n = 100000 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| ADS reopt | 2.09e+03 | 7.96e+03 | 3.12e+04 | 1.24e+05 | 3.61e+05 | 8.95e+05 | 2.43e+06 | 3.88e+06 | 631 | 2.11e+03 | 8.09e+03 | 3.23e+04 | 1.84e+05 | 6.48e+05 | 2.01e+06 | 3.71e+06 | 2.17e+03 | 8.26e+03 | 3.26e+04 | 1.29e+05 | 3.83e+05 | 1.08e+06 | 2.55e+06 | 3.72e+06 | 411 | 1.27e+03 | 4.66e+03 | 1.85e+04 | 8.17e+04 | 3.62e+05 | 1.47e+06 | 4.75e+06 | 2.71e+03 | 1.04e+04 | 4.11e+04 | 1.62e+05 | 3.66e+05 | 1.03e+06 | 3.83e+04 | 1.53e+05 | 6.09e+05 | 2.44e+06 | 5.03e+06 | 5.86e+06 | 1.03e+07 | 2.86e+07 | 7.2e+07 | 1.26e+08 | 1.25e+03 | 4.38e+03 | 1.68e+04 | 6.83e+04 | 3.03e+05 | 2.06e+06 | 6.73e+06 | 3.3e+07 | 7.11e+07 | 1.25e+08 | 3.85e+04 | 1.53e+05 | 6.11e+05 | 2.45e+06 | 5.1e+06 | 6.29e+06 | 1.2e+07 | 3.48e+07 | 7.2e+07 | 1.27e+08 | 673 | 2.16e+03 | 8.26e+03 | 3.2e+04 | 1.33e+05 | 7.52e+05 | 8.81e+06 | 2.56e+07 | 7.72e+07 | 2.67e+08 | 3.79e+04 | 1.51e+05 | 6.02e+05 | 2.41e+06 | 5.01e+06 | 6.11e+06 | 9.33e+06 | 3.64e+07 |
| ADS repair | 2.09e+03 (1) | 7.9e+03 (0.99) | 3.11e+04 (1) | 1.23e+05 (0.99) | 3.58e+05 (0.99) | 8.1e+05 (0.91) | 2.25e+06 (0.92) | 5.42e+06 (1.4) | 632 (1) | 2.12e+03 (1) | 8.08e+03 (1) | 3.25e+04 (1) | 1.84e+05 (1) | 6.46e+05 (1) | 2.01e+06 (1) | 4.26e+06 (1.1) | 2.18e+03 (1) | 8.25e+03 (1) | 3.25e+04 (0.99) | 1.3e+05 (1) | 3.83e+05 (1) | 9.55e+05 (0.89) | 2.52e+06 (0.99) | 5.71e+06 (1.5) | 409 (0.99) | 1.28e+03 (1) | 4.62e+03 (0.99) | 1.83e+04 (0.99) | 8.15e+04 (1) | 3.63e+05 (1) | 1.47e+06 (1) | 4.83e+06 (1) | 2.7e+03 (1) | 1.04e+04 (1) | 4.09e+04 (1) | 1.62e+05 (1) | 3.65e+05 (1) | 9.3e+05 (0.9) | 3.77e+04 (0.98) | 1.5e+05 (0.98) | 5.98e+05 (0.98) | 2.39e+06 (0.98) | 4.96e+06 (0.99) | 5.78e+06 (0.99) | 1.02e+07 (0.99) | 2.86e+07 (1) | 7.79e+07 (1.1) | 1.49e+08 (1.2) | 1.25e+03 (1) | 4.42e+03 (1) | 1.7e+04 (1) | 6.91e+04 (1) | 3.05e+05 (1) | 2.06e+06 (1) | 6.83e+06 (1) | 3.35e+07 (1) | 7.21e+07 (1) | 1.34e+08 (1.1) | 3.78e+04 (0.98) | 1.51e+05 (0.99) | 6.02e+05 (0.98) | 2.41e+06 (0.98) | 5.01e+06 (0.98) | 6.21e+06 (0.99) | 1.19e+07 (1) | 3.5e+07 (1) | 8.69e+07 (1.2) | 1.57e+08 (1.2) | 676 (1) | 2.17e+03 (1) | 8.24e+03 (1) | 3.24e+04 (1) | 1.33e+05 (1) | 7.57e+05 (1) | 8.75e+06 (0.99) | 2.58e+07 (1) | 7.79e+07 (1) | 2.71e+08 (1) | 3.74e+04 (0.99) | 1.49e+05 (0.99) | 5.94e+05 (0.99) | 2.37e+06 (0.98) | 4.91e+06 (0.98) | 6.01e+06 (0.98) | 9.24e+06 (0.99) | 3.25e+07 (0.89) |
| ADS scratch | 1.63e+06 (7.8e+02) | 1.63e+06 (2e+02) | 1.63e+06 (52) | 1.64e+06 (13) | 1.64e+06 (4.5) | 1.66e+06 (1.9) | 1.73e+06 (0.71) | 2.01e+06 (0.52) | 1.62e+06 (2.6e+03) | 1.62e+06 (7.7e+02) | 1.63e+06 (2e+02) | 1.63e+06 (51) | 1.64e+06 (8.9) | 1.67e+06 (2.6) | 1.78e+06 (0.89) | 2.12e+06 (0.57) | 1.63e+06 (7.5e+02) | 1.62e+06 (2e+02) | 1.63e+06 (50) | 1.64e+06 (13) | 1.64e+06 (4.3) | 1.66e+06 (1.5) | 1.73e+06 (0.68) | 2.04e+06 (0.55) | 1.62e+06 (4e+03) | 1.62e+06 (1.3e+03) | 1.63e+06 (3.5e+02) | 1.64e+06 (89) | 1.67e+06 (20) | 1.76e+06 (4.9) | 2.1e+06 (1.4) | 3.52e+06 (0.74) | 1.62e+06 (6e+02) | 1.63e+06 (1.6e+02) | 1.63e+06 (40) | 1.63e+06 (10) | 1.61e+06 (4.4) | 1.55e+06 (1.5) | 4.14e+07 (1.1e+03) | 4.35e+07 (2.9e+02) | 4.19e+07 (69) | 4.25e+07 (17) | 4.23e+07 (8.4) | 4.18e+07 (7.1) | 4.12e+07 (4) | 4.34e+07 (1.5) | 4.43e+07 (0.62) | 5.31e+07 (0.42) | 4.16e+07 (3.3e+04) | 4.11e+07 (9.4e+03) | 4.19e+07 (2.5e+03) | 4.14e+07 (6.1e+02) | 4.14e+07 (1.4e+02) | 4.15e+07 (20) | 4.15e+07 (6.2) | 4.29e+07 (1.3) | 4.46e+07 (0.63) | 5.24e+07 (0.42) | 4.25e+07 (1.1e+03) | 4.12e+07 (2.7e+02) | 4.2e+07 (69) | 4.19e+07 (17) | 4.15e+07 (8.1) | 4.27e+07 (6.8) | 4.25e+07 (3.5) | 4.26e+07 (1.2) | 4.42e+07 (0.61) | 5.4e+07 (0.43) | 4.13e+07 (6.1e+04) | 4.2e+07 (1.9e+04) | 4.13e+07 (5e+03) | 4.17e+07 (1.3e+03) | 4.14e+07 (3.1e+02) | 4.18e+07 (56) | 4.32e+07 (4.9) | 4.91e+07 (1.9) | 6.93e+07 (0.9) | 1.91e+08 (0.71) | 4.34e+07 (1.1e+03) | 4.1e+07 (2.7e+02) | 4.11e+07 (68) | 4.1e+07 (17) | 4.15e+07 (8.3) | 4.11e+07 (6.7) | 4.05e+07 (4.3) | 3.77e+07 (1) |
| Boost dijkstra | 1.07e+06 (5.1e+02) | 1.08e+06 (1.4e+02) | 1.08e+06 (35) | 1.08e+06 (8.7) | 1.09e+06 (3) | 1.1e+06 (1.2) | 1.16e+06 (0.48) | 1.39e+06 (0.36) | 1.07e+06 (1.7e+03) | 1.07e+06 (5.1e+02) | 1.08e+06 (1.3e+02) | 1.08e+06 (34) | 1.09e+06 (5.9) | 1.11e+06 (1.7) | 1.2e+06 (0.6) | 1.46e+06 (0.39) | 1.07e+06 (4.9e+02) | 1.07e+06 (1.3e+02) | 1.08e+06 (33) | 1.08e+06 (8.4) | 1.08e+06 (2.8) | 1.1e+06 (1) | 1.16e+06 (0.45) | 1.4e+06 (0.38) | 1.08e+06 (2.6e+03) | 1.07e+06 (8.4e+02) | 1.08e+06 (2.3e+02) | 1.09e+06 (59) | 1.11e+06 (14) | 1.18e+06 (3.3) | 1.45e+06 (0.98) | 2.25e+06 (0.47) | 1.07e+06 (3.9e+02) | 1.08e+06 (1e+02) | 1.09e+06 (26) | 1.08e+06 (6.7) | 1.08e+06 (2.9) | 1.08e+06 (1) | 2.22e+07 (5.8e+02) | 2.23e+07 (1.5e+02) | 2.22e+07 (37) | 2.21e+07 (9.1) | 2.21e+07 (4.4) | 2.23e+07 (3.8) | 2.22e+07 (2.2) | 2.25e+07 (0.79) | 2.39e+07 (0.33) | 2.9e+07 (0.23) | 2.2e+07 (1.8e+04) | 2.23e+07 (5.1e+03) | 2.23e+07 (1.3e+03) | 2.21e+07 (3.2e+02) | 2.19e+07 (72) | 2.2e+07 (11) | 2.25e+07 (3.3) | 2.27e+07 (0.69) | 2.44e+07 (0.34) | 2.77e+07 (0.22) | 2.21e+07 (5.7e+02) | 2.22e+07 (1.4e+02) | 2.21e+07 (36) | 2.22e+07 (9.1) | 2.2e+07 (4.3) | 2.22e+07 (3.5) | 2.22e+07 (1.9) | 2.26e+07 (0.65) | 2.37e+07 (0.33) | 2.9e+07 (0.23) | 2.18e+07 (3.2e+04) | 2.24e+07 (1e+04) | 2.21e+07 (2.7e+03) | 2.21e+07 (6.9e+02) | 2.23e+07 (1.7e+02) | 2.24e+07 (30) | 2.34e+07 (2.7) | 2.67e+07 (1) | 4e+07 (0.52) | 7.41e+07 (0.28) | 2.18e+07 (5.8e+02) | 2.16e+07 (1.4e+02) | 2.19e+07 (36) | 2.21e+07 (9.2) | 2.21e+07 (4.4) | 2.2e+07 (3.6) | 2.19e+07 (2.3) | 2.16e+07 (0.59) |

**resolve mst** (noise A/A at most 2%)

| | up k=1, n = 10000 | up k=4, n = 10000 | up k=16, n = 10000 | up k=64, n = 10000 | up k=256, n = 10000 | up k=1024, n = 10000 | up k=4096, n = 10000 | up k=16384, n = 10000 | down k=1, n = 10000 | down k=4, n = 10000 | down k=16, n = 10000 | down k=64, n = 10000 | down k=256, n = 10000 | down k=1024, n = 10000 | down k=4096, n = 10000 | down k=16384, n = 10000 | mixed k=1, n = 10000 | mixed k=4, n = 10000 | mixed k=16, n = 10000 | mixed k=64, n = 10000 | mixed k=256, n = 10000 | mixed k=1024, n = 10000 | mixed k=4096, n = 10000 | mixed k=16384, n = 10000 | insert k=1, n = 10000 | insert k=4, n = 10000 | insert k=16, n = 10000 | insert k=64, n = 10000 | insert k=256, n = 10000 | insert k=1024, n = 10000 | insert k=4096, n = 10000 | insert k=16384, n = 10000 | erase k=1, n = 10000 | erase k=4, n = 10000 | erase k=16, n = 10000 | erase k=64, n = 10000 | erase k=256, n = 10000 | erase k=1024, n = 10000 | up k=1, n = 100000 | up k=4, n = 100000 | up k=16, n = 100000 | up k=64, n = 100000 | up k=256, n = 100000 | up k=1024, n = 100000 | up k=4096, n = 100000 | up k=16384, n = 100000 | up k=65536, n = 100000 | up k=262144, n = 100000 | down k=1, n = 100000 | down k=4, n = 100000 | down k=16, n = 100000 | down k=64, n = 100000 | down k=256, n = 100000 | down k=1024, n = 100000 | down k=4096, n = 100000 | down k=16384, n = 100000 | down k=65536, n = 100000 | down k=262144, n = 100000 | mixed k=1, n = 100000 | mixed k=4, n = 100000 | mixed k=16, n = 100000 | mixed k=64, n = 100000 | mixed k=256, n = 100000 | mixed k=1024, n = 100000 | mixed k=4096, n = 100000 | mixed k=16384, n = 100000 | mixed k=65536, n = 100000 | mixed k=262144, n = 100000 | insert k=1, n = 100000 | insert k=4, n = 100000 | insert k=16, n = 100000 | insert k=64, n = 100000 | insert k=256, n = 100000 | insert k=1024, n = 100000 | insert k=4096, n = 100000 | insert k=16384, n = 100000 | insert k=65536, n = 100000 | insert k=262144, n = 100000 | erase k=1, n = 100000 | erase k=4, n = 100000 | erase k=16, n = 100000 | erase k=64, n = 100000 | erase k=256, n = 100000 | erase k=1024, n = 100000 | erase k=4096, n = 100000 | erase k=16384, n = 100000 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| ADS reopt | 3.05e+03 | 1.15e+04 | 4.56e+04 | 1.82e+05 | 7.05e+05 | 2.02e+06 | 5.49e+06 | 1.69e+07 | 2.41e+03 | 8.98e+03 | 3.52e+04 | 1.4e+05 | 5.52e+05 | 2.08e+06 | 8e+06 | 1.68e+07 | 3.71e+03 | 1.42e+04 | 5.59e+04 | 2.23e+05 | 9e+05 | 3.06e+06 | 9.06e+06 | 1.67e+07 | 2.66e+03 | 1.01e+04 | 3.93e+04 | 1.57e+05 | 6.17e+05 | 2.59e+06 | 1.01e+07 | 3.86e+07 | 2.94e+03 | 1.13e+04 | 4.39e+04 | 1.76e+05 | 6.87e+05 | 1.91e+06 | 1.27e+04 | 4.94e+04 | 1.96e+05 | 7.82e+05 | 3.14e+06 | 1.16e+07 | 2.9e+07 | 7.7e+07 | 2.44e+08 | 4.03e+08 | 6.91e+03 | 2.62e+04 | 1.03e+05 | 4.13e+05 | 1.53e+06 | 6.07e+06 | 2.2e+07 | 8.27e+07 | 2.92e+08 | 4.08e+08 | 1.41e+04 | 5.5e+04 | 2.18e+05 | 8.72e+05 | 3.43e+06 | 1.27e+07 | 3.98e+07 | 1.16e+08 | 3.57e+08 | 4.01e+08 | 8.63e+03 | 3.39e+04 | 1.34e+05 | 5.38e+05 | 1.83e+06 | 5.89e+06 | 2.27e+07 | 8.25e+07 | 3.18e+08 | 1.23e+09 | 1.15e+04 | 4.46e+04 | 1.77e+05 | 7.07e+05 | 3.34e+06 | 1.26e+07 | 3.26e+07 | 7.46e+07 |
| ADS repair | 3.03e+03 (0.99) | 1.16e+04 (1) | 4.55e+04 (1) | 1.82e+05 (1) | 7.02e+05 (1) | 2.62e+06 (1.3) | 1.01e+07 (1.8) | 3.65e+07 (2.2) | 2.4e+03 (1) | 9e+03 (1) | 3.53e+04 (1) | 1.4e+05 (1) | 5.51e+05 (1) | 2.09e+06 (1) | 7.99e+06 (1) | 2.96e+07 (1.8) | 3.7e+03 (1) | 1.42e+04 (1) | 5.6e+04 (1) | 2.23e+05 (1) | 9.03e+05 (1) | 3.28e+06 (1.1) | 1.24e+07 (1.4) | 4.44e+07 (2.7) | 2.65e+03 (1) | 1e+04 (1) | 3.93e+04 (1) | 1.57e+05 (1) | 6.18e+05 (1) | 2.6e+06 (1) | 1.01e+07 (1) | 4.14e+07 (1.1) | 2.94e+03 (1) | 1.12e+04 (0.99) | 4.42e+04 (1) | 1.76e+05 (1) | 6.9e+05 (1) | 2.65e+06 (1.4) | 1.27e+04 (1) | 4.93e+04 (1) | 1.96e+05 (1) | 7.82e+05 (1) | 3.14e+06 (1) | 1.16e+07 (1) | 4.91e+07 (1.7) | 2.03e+08 (2.6) | 6.35e+08 (2.6) | 2e+09 (5) | 6.89e+03 (1) | 2.63e+04 (1) | 1.03e+05 (1) | 4.12e+05 (1) | 1.53e+06 (1) | 6.1e+06 (1) | 2.19e+07 (1) | 8.25e+07 (1) | 2.92e+08 (1) | 8.69e+08 (2.1) | 1.41e+04 (1) | 5.49e+04 (1) | 2.19e+05 (1) | 8.72e+05 (1) | 3.43e+06 (1) | 1.31e+07 (1) | 5.59e+07 (1.4) | 1.89e+08 (1.6) | 6.83e+08 (1.9) | 2.17e+09 (5.4) | 8.62e+03 (1) | 3.37e+04 (1) | 1.34e+05 (1) | 5.37e+05 (1) | 1.83e+06 (1) | 5.86e+06 (0.99) | 2.19e+07 (0.97) | 8.3e+07 (1) | 3.15e+08 (0.99) | 1.34e+09 (1.1) | 1.15e+04 (1) | 4.46e+04 (1) | 1.77e+05 (1) | 7.08e+05 (1) | 3.34e+06 (1) | 1.26e+07 (1) | 5.54e+07 (1.7) | 2.36e+08 (3.2) |
| ADS scratch | 3.01e+06 (9.9e+02) | 3.01e+06 (2.6e+02) | 3.01e+06 (66) | 3.02e+06 (17) | 3.04e+06 (4.3) | 3.11e+06 (1.5) | 3.35e+06 (0.61) | 4.18e+06 (0.25) | 3.01e+06 (1.2e+03) | 3e+06 (3.3e+02) | 3e+06 (85) | 3.01e+06 (22) | 3.02e+06 (5.5) | 3.05e+06 (1.5) | 3.24e+06 (0.41) | 3.86e+06 (0.23) | 3.02e+06 (8.1e+02) | 3.01e+06 (2.1e+02) | 3.02e+06 (54) | 3.02e+06 (14) | 3.03e+06 (3.4) | 3.08e+06 (1) | 3.27e+06 (0.36) | 4.04e+06 (0.24) | 3.01e+06 (1.1e+03) | 3.01e+06 (3e+02) | 3.01e+06 (77) | 3.03e+06 (19) | 3.1e+06 (5) | 3.4e+06 (1.3) | 4.61e+06 (0.46) | 1.16e+07 (0.3) | 2.99e+06 (1e+03) | 2.99e+06 (2.7e+02) | 2.99e+06 (68) | 2.97e+06 (17) | 2.93e+06 (4.3) | 2.76e+06 (1.4) | 4.71e+07 (3.7e+03) | 4.7e+07 (9.5e+02) | 4.7e+07 (2.4e+02) | 4.69e+07 (60) | 4.7e+07 (15) | 4.69e+07 (4) | 4.76e+07 (1.6) | 5.03e+07 (0.65) | 6.09e+07 (0.25) | 9.52e+07 (0.24) | 4.7e+07 (6.8e+03) | 4.7e+07 (1.8e+03) | 4.7e+07 (4.5e+02) | 4.7e+07 (1.1e+02) | 4.71e+07 (31) | 4.71e+07 (7.8) | 4.76e+07 (2.2) | 4.95e+07 (0.6) | 5.9e+07 (0.2) | 8.89e+07 (0.22) | 4.67e+07 (3.3e+03) | 4.68e+07 (8.5e+02) | 4.7e+07 (2.1e+02) | 4.69e+07 (54) | 4.71e+07 (14) | 4.69e+07 (3.7) | 4.75e+07 (1.2) | 4.97e+07 (0.43) | 5.95e+07 (0.17) | 9.29e+07 (0.23) | 4.69e+07 (5.4e+03) | 4.7e+07 (1.4e+03) | 4.69e+07 (3.5e+02) | 4.72e+07 (88) | 4.73e+07 (26) | 4.79e+07 (8.1) | 5.07e+07 (2.2) | 6.25e+07 (0.76) | 1.12e+08 (0.35) | 4.19e+08 (0.34) | 4.69e+07 (4.1e+03) | 4.67e+07 (1e+03) | 4.67e+07 (2.6e+02) | 4.71e+07 (67) | 4.7e+07 (14) | 4.68e+07 (3.7) | 4.54e+07 (1.4) | 4.09e+07 (0.55) |
| Boost kruskal | 6.27e+06 (2.1e+03) | 6.31e+06 (5.5e+02) | 6.3e+06 (1.4e+02) | 6.28e+06 (35) | 6.29e+06 (8.9) | 6.32e+06 (3.1) | 6.51e+06 (1.2) | 6.86e+06 (0.41) | 6.25e+06 (2.6e+03) | 6.32e+06 (7e+02) | 6.3e+06 (1.8e+02) | 6.3e+06 (45) | 6.26e+06 (11) | 6.28e+06 (3) | 6.39e+06 (0.8) | 6.19e+06 (0.37) | 6.31e+06 (1.7e+03) | 6.27e+06 (4.4e+02) | 6.3e+06 (1.1e+02) | 6.32e+06 (28) | 6.31e+06 (7) | 6.35e+06 (2.1) | 6.44e+06 (0.71) | 6.69e+06 (0.4) | 6.31e+06 (2.4e+03) | 6.34e+06 (6.3e+02) | 6.32e+06 (1.6e+02) | 6.34e+06 (40) | 6.52e+06 (11) | 7.26e+06 (2.8) | 1.01e+07 (1) | 2.36e+07 (0.61) | 6.26e+06 (2.1e+03) | 6.25e+06 (5.5e+02) | 6.28e+06 (1.4e+02) | 6.27e+06 (36) | 6.15e+06 (9) | 5.68e+06 (3) | 1.26e+08 (9.9e+03) | 1.14e+08 (2.3e+03) | 1.14e+08 (5.8e+02) | 1.14e+08 (1.5e+02) | 1.26e+08 (40) | 1.14e+08 (9.8) | 1.15e+08 (4) | 1.16e+08 (1.5) | 1.22e+08 (0.5) | 1.32e+08 (0.33) | 1.14e+08 (1.6e+04) | 1.14e+08 (4.3e+03) | 1.14e+08 (1.1e+03) | 1.14e+08 (2.7e+02) | 1.13e+08 (74) | 1.13e+08 (19) | 1.15e+08 (5.2) | 1.16e+08 (1.4) | 1.14e+08 (0.39) | 1.05e+08 (0.26) | 1.15e+08 (8.1e+03) | 1.14e+08 (2.1e+03) | 1.13e+08 (5.2e+02) | 1.14e+08 (1.3e+02) | 1.13e+08 (33) | 1.26e+08 (9.9) | 1.14e+08 (2.9) | 1.15e+08 (0.99) | 1.18e+08 (0.33) | 1.25e+08 (0.31) | 1.13e+08 (1.3e+04) | 1.14e+08 (3.4e+03) | 1.14e+08 (8.5e+02) | 1.26e+08 (2.3e+02) | 1.14e+08 (62) | 1.16e+08 (20) | 1.22e+08 (5.4) | 1.48e+08 (1.8) | 2.6e+08 (0.82) | 8.47e+08 (0.69) | 1.15e+08 (1e+04) | 1.14e+08 (2.6e+03) | 1.14e+08 (6.5e+02) | 1.14e+08 (1.6e+02) | 1.14e+08 (34) | 1.13e+08 (9) | 1.08e+08 (3.3) | 9.66e+07 (1.3) |

**resolve flow** (noise A/A at most 3%)

| | up k=1, n = 10000 | up k=4, n = 10000 | up k=16, n = 10000 | up k=64, n = 10000 | up k=256, n = 10000 | up k=1024, n = 10000 | up k=4096, n = 10000 | up k=16384, n = 10000 | down k=1, n = 10000 | down k=4, n = 10000 | down k=16, n = 10000 | down k=64, n = 10000 | down k=256, n = 10000 | down k=1024, n = 10000 | down k=4096, n = 10000 | down k=16384, n = 10000 | mixed k=1, n = 10000 | mixed k=4, n = 10000 | mixed k=16, n = 10000 | mixed k=64, n = 10000 | mixed k=256, n = 10000 | mixed k=1024, n = 10000 | mixed k=4096, n = 10000 | mixed k=16384, n = 10000 | insert k=1, n = 10000 | insert k=4, n = 10000 | insert k=16, n = 10000 | insert k=64, n = 10000 | insert k=256, n = 10000 | insert k=1024, n = 10000 | insert k=4096, n = 10000 | insert k=16384, n = 10000 | erase k=1, n = 10000 | erase k=4, n = 10000 | erase k=16, n = 10000 | erase k=64, n = 10000 | erase k=256, n = 10000 | erase k=1024, n = 10000 | up k=1, n = 100000 | up k=4, n = 100000 | up k=16, n = 100000 | up k=64, n = 100000 | up k=256, n = 100000 | up k=1024, n = 100000 | up k=4096, n = 100000 | up k=16384, n = 100000 | up k=65536, n = 100000 | up k=262144, n = 100000 | down k=1, n = 100000 | down k=4, n = 100000 | down k=16, n = 100000 | down k=64, n = 100000 | down k=256, n = 100000 | down k=1024, n = 100000 | down k=4096, n = 100000 | down k=16384, n = 100000 | down k=65536, n = 100000 | down k=262144, n = 100000 | mixed k=1, n = 100000 | mixed k=4, n = 100000 | mixed k=16, n = 100000 | mixed k=64, n = 100000 | mixed k=256, n = 100000 | mixed k=1024, n = 100000 | mixed k=4096, n = 100000 | mixed k=16384, n = 100000 | mixed k=65536, n = 100000 | mixed k=262144, n = 100000 | insert k=1, n = 100000 | insert k=4, n = 100000 | insert k=16, n = 100000 | insert k=64, n = 100000 | insert k=256, n = 100000 | insert k=1024, n = 100000 | insert k=4096, n = 100000 | insert k=16384, n = 100000 | insert k=65536, n = 100000 | insert k=262144, n = 100000 | erase k=1, n = 100000 | erase k=4, n = 100000 | erase k=16, n = 100000 | erase k=64, n = 100000 | erase k=256, n = 100000 | erase k=1024, n = 100000 | erase k=4096, n = 100000 | erase k=16384, n = 100000 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| ADS reopt | 267 | 741 | 2.67e+03 | 1.03e+04 | 4.02e+04 | 1.57e+05 | 1.13e+06 | 3.8e+06 | 267 | 723 | 2.65e+03 | 1.05e+04 | 6.7e+05 | 2.43e+06 | 6.6e+06 | 2.69e+06 | 274 | 766 | 2.75e+03 | 1.09e+04 | 4.21e+04 | 1.41e+06 | 5.28e+06 | 3.19e+06 | 1.88e+04 | 7.09e+04 | 2.51e+05 | 8.04e+05 | 1.12e+06 | 1.33e+06 | 2.71e+06 | 1.1e+07 | 2.35e+04 | 9.34e+04 | 3.73e+05 | 1.43e+06 | 4.13e+06 | 7.13e+06 | 837 | 2.28e+03 | 8.54e+03 | 3.34e+04 | 1.27e+05 | 4.64e+05 | 1.75e+06 | 6.54e+06 | 3.74e+07 | 1.03e+08 | 837 | 2.29e+03 | 8.54e+03 | 3.35e+04 | 1.26e+05 | 4.66e+05 | 4.71e+06 | 5.02e+07 | 1.13e+08 | 9.85e+07 | 837 | 2.29e+03 | 8.65e+03 | 3.37e+04 | 1.28e+05 | 5.23e+06 | 1.3e+07 | 2.17e+07 | 1.09e+08 | 1.16e+08 | 2.65e+05 | 1e+06 | 3.55e+06 | 9.81e+06 | 1.44e+07 | 1.5e+07 | 1.76e+07 | 4.69e+07 | 7.21e+07 | 4.48e+08 | 862 | 2.16e+03 | 7.95e+03 | 3.14e+04 | 1.17e+05 | 1.19e+07 | 4.4e+07 | 9.83e+07 |
| ADS repair | 268 (1) | 740 (1) | 2.68e+03 (1) | 1.05e+04 (1) | 4.07e+04 (1) | 1.58e+05 (1) | 1.13e+06 (1) | 5.84e+06 (1.5) | 269 (1) | 752 (1) | 2.69e+03 (1) | 1.05e+04 (1) | 6.7e+05 (1) | 2.43e+06 (1) | 6.6e+06 (1) | 1.43e+07 (5.3) | 269 (0.98) | 753 (0.98) | 2.78e+03 (1) | 1.1e+04 (1) | 4.19e+04 (1) | 1.41e+06 (1) | 5.29e+06 (1) | 9.1e+06 (2.9) | 1.88e+04 (1) | 7.07e+04 (1) | 2.51e+05 (1) | 8.03e+05 (1) | 1.12e+06 (1) | 1.32e+06 (1) | 2.71e+06 (1) | 1.07e+07 (0.97) | 2.35e+04 (1) | 9.34e+04 (1) | 3.73e+05 (1) | 1.42e+06 (1) | 4.14e+06 (1) | 7.13e+06 (1) | 838 (1) | 2.28e+03 (1) | 8.52e+03 (1) | 3.36e+04 (1) | 1.26e+05 (0.99) | 4.67e+05 (1) | 1.77e+06 (1) | 6.55e+06 (1) | 3.73e+07 (1) | 1.06e+08 (1) | 843 (1) | 2.28e+03 (1) | 8.58e+03 (1) | 3.39e+04 (1) | 1.27e+05 (1) | 4.66e+05 (1) | 4.7e+06 (1) | 5.01e+07 (1) | 1.13e+08 (1) | 2.5e+08 (2.5) | 846 (1) | 2.3e+03 (1) | 8.72e+03 (1) | 3.41e+04 (1) | 1.29e+05 (1) | 5.21e+06 (1) | 1.29e+07 (1) | 2.16e+07 (1) | 1.09e+08 (1) | 1.63e+08 (1.4) | 2.64e+05 (1) | 9.98e+05 (1) | 3.55e+06 (1) | 9.78e+06 (1) | 1.44e+07 (1) | 1.49e+07 (1) | 1.77e+07 (1) | 4.71e+07 (1) | 7.26e+07 (1) | 4.5e+08 (1) | 864 (1) | 2.16e+03 (1) | 8.01e+03 (1) | 3.1e+04 (0.99) | 1.17e+05 (1) | 1.19e+07 (1) | 4.4e+07 (1) | 9.83e+07 (1) |
| ADS scratch | 8.44e+06 (3.2e+04) | 8.45e+06 (1.1e+04) | 8.45e+06 (3.2e+03) | 8.47e+06 (8.2e+02) | 8.51e+06 (2.1e+02) | 7.71e+06 (49) | 6.84e+06 (6.1) | 7.34e+06 (1.9) | 8.44e+06 (3.2e+04) | 8.45e+06 (1.2e+04) | 8.44e+06 (3.2e+03) | 8.45e+06 (8e+02) | 8.5e+06 (13) | 8.1e+06 (3.3) | 7.9e+06 (1.2) | 7.27e+06 (2.7) | 8.45e+06 (3.1e+04) | 8.45e+06 (1.1e+04) | 8.44e+06 (3.1e+03) | 8.45e+06 (7.7e+02) | 8.51e+06 (2e+02) | 7.99e+06 (5.7) | 7.93e+06 (1.5) | 8.82e+06 (2.8) | 8.44e+06 (4.5e+02) | 8.44e+06 (1.2e+02) | 8.47e+06 (34) | 8.52e+06 (11) | 8.8e+06 (7.8) | 9.46e+06 (7.1) | 1.11e+07 (4.1) | 1.42e+07 (1.3) | 8.45e+06 (3.6e+02) | 8.46e+06 (91) | 8.46e+06 (23) | 8.51e+06 (6) | 9.34e+06 (2.3) | 7.42e+06 (1) | 6.63e+07 (7.9e+04) | 6.66e+07 (2.9e+04) | 6.64e+07 (7.8e+03) | 6.68e+07 (2e+03) | 6.67e+07 (5.2e+02) | 6.65e+07 (1.4e+02) | 6.7e+07 (38) | 6.85e+07 (10) | 7.29e+07 (2) | 7.46e+07 (0.73) | 6.67e+07 (8e+04) | 6.64e+07 (2.9e+04) | 6.63e+07 (7.8e+03) | 6.65e+07 (2e+03) | 6.67e+07 (5.3e+02) | 6.69e+07 (1.4e+02) | 6.69e+07 (14) | 7.89e+07 (1.6) | 6.96e+07 (0.62) | 5.96e+07 (0.6) | 6.64e+07 (7.9e+04) | 6.65e+07 (2.9e+04) | 6.66e+07 (7.7e+03) | 6.62e+07 (2e+03) | 6.65e+07 (5.2e+02) | 6.65e+07 (13) | 6.68e+07 (5.2) | 7.61e+07 (3.5) | 9.2e+07 (0.85) | 8.29e+07 (0.71) | 6.66e+07 (2.5e+02) | 6.66e+07 (66) | 6.65e+07 (19) | 6.65e+07 (6.8) | 6.68e+07 (4.6) | 6.72e+07 (4.5) | 8.59e+07 (4.9) | 1.33e+08 (2.8) | 1.79e+08 (2.5) | 4.55e+08 (1) | 6.6e+07 (7.7e+04) | 6.62e+07 (3.1e+04) | 6.64e+07 (8.4e+03) | 6.69e+07 (2.1e+03) | 6.61e+07 (5.6e+02) | 8.33e+07 (7) | 8.72e+07 (2) | 4.97e+07 (0.51) |
| ADS scratch rebuilt | 1.05e+07 (3.9e+04) | 1.04e+07 (1.4e+04) | 1.06e+07 (4e+03) | 1.06e+07 (1e+03) | 1.06e+07 (2.6e+02) | 9.89e+06 (63) | 8.87e+06 (7.9) | 9.57e+06 (2.5) | 9.38e+06 (3.5e+04) | 9.39e+06 (1.3e+04) | 9.4e+06 (3.6e+03) | 9.4e+06 (9e+02) | 9.45e+06 (14) | 9.08e+06 (3.7) | 8.89e+06 (1.3) | 8.41e+06 (3.1) | 9.46e+06 (3.5e+04) | 9.4e+06 (1.2e+04) | 9.39e+06 (3.4e+03) | 9.41e+06 (8.6e+02) | 9.44e+06 (2.2e+02) | 8.99e+06 (6.4) | 8.94e+06 (1.7) | 9.65e+06 (3) | 9.45e+06 (5e+02) | 9.4e+06 (1.3e+02) | 9.43e+06 (38) | 9.45e+06 (12) | 9.59e+06 (8.5) | 1.01e+07 (7.6) | 1.17e+07 (4.3) | 1.52e+07 (1.4) | 9.42e+06 (4e+02) | 9.44e+06 (1e+02) | 9.42e+06 (25) | 9.43e+06 (6.6) | 9.99e+06 (2.4) | 8.18e+06 (1.1) | 1.12e+08 (1.3e+05) | 1.13e+08 (4.9e+04) | 1.13e+08 (1.3e+04) | 1.12e+08 (3.3e+03) | 1.12e+08 (8.8e+02) | 1.12e+08 (2.4e+02) | 1.12e+08 (64) | 1.13e+08 (17) | 1.14e+08 (3) | 1.17e+08 (1.1) | 1.15e+08 (1.4e+05) | 1.15e+08 (5.1e+04) | 1.14e+08 (1.3e+04) | 1.14e+08 (3.4e+03) | 1.15e+08 (9.1e+02) | 1.14e+08 (2.5e+02) | 1.15e+08 (24) | 1.23e+08 (2.4) | 1.14e+08 (1) | 1.05e+08 (1.1) | 1.13e+08 (1.4e+05) | 1.14e+08 (5e+04) | 1.15e+08 (1.3e+04) | 1.14e+08 (3.4e+03) | 1.14e+08 (8.9e+02) | 1.15e+08 (22) | 1.14e+08 (8.8) | 1.19e+08 (5.5) | 1.3e+08 (1.2) | 1.14e+08 (0.99) | 1.09e+08 (4.1e+02) | 1.07e+08 (1.1e+02) | 1.09e+08 (31) | 1.11e+08 (11) | 1.09e+08 (7.6) | 1.09e+08 (7.3) | 1.25e+08 (7.1) | 1.54e+08 (3.3) | 2.07e+08 (2.9) | 5.15e+08 (1.1) | 1.02e+08 (1.2e+05) | 1.02e+08 (4.7e+04) | 1.02e+08 (1.3e+04) | 1.02e+08 (3.3e+03) | 1.02e+08 (8.7e+02) | 1.15e+08 (9.7) | 1.15e+08 (2.6) | 7.92e+07 (0.81) |
| ADS reopt Preflow | 287 (1.1) | 795 (1.1) | 2.9e+03 (1.1) | 1.13e+04 (1.1) | 4.31e+04 (1.1) | 1.65e+05 (1) | 1.09e+06 (0.97) | 5.42e+06 (1.4) | 3.2e+03 (12) | 1.24e+04 (17) | 4.92e+04 (19) | 1.97e+05 (19) | 1.54e+06 (2.3) | 2.43e+06 (1) | 2.44e+06 (0.37) | 3.73e+06 (1.4) | 3.18e+03 (12) | 1.24e+04 (16) | 4.94e+04 (18) | 1.97e+05 (18) | 4.18e+05 (9.9) | 1.49e+06 (1.1) | 3.1e+06 (0.59) | 4.55e+06 (1.4) | 3.71e+04 (2) | 1.4e+05 (2) | 4.96e+05 (2) | 1.59e+06 (2) | 2.19e+06 (2) | 2.51e+06 (1.9) | 4.44e+06 (1.6) | 1.35e+07 (1.2) | 4.82e+04 (2.1) | 1.94e+05 (2.1) | 7.66e+05 (2.1) | 2.06e+06 (1.4) | 3.04e+06 (0.73) | 2.46e+06 (0.35) | 908 (1.1) | 2.55e+03 (1.1) | 9.63e+03 (1.1) | 3.83e+04 (1.1) | 1.42e+05 (1.1) | 5.04e+05 (1.1) | 1.83e+06 (1) | 6.81e+06 (1) | 3.23e+07 (0.86) | 1.17e+08 (1.1) | 903 (1.1) | 2.53e+03 (1.1) | 9.61e+03 (1.1) | 3.82e+04 (1.1) | 1.41e+05 (1.1) | 5.04e+05 (1.1) | 1.83e+06 (0.39) | 2.7e+07 (0.54) | 4.89e+07 (0.43) | 1.11e+08 (1.1) | 912 (1.1) | 2.55e+03 (1.1) | 9.73e+03 (1.1) | 3.85e+04 (1.1) | 1.43e+05 (1.1) | 5.09e+05 (0.097) | 1.84e+06 (0.14) | 2.09e+07 (0.96) | 5.84e+07 (0.54) | 1.38e+08 (1.2) | 6.42e+05 (2.4) | 2.43e+06 (2.4) | 8.64e+06 (2.4) | 2.38e+07 (2.4) | 3.48e+07 (2.4) | 3.56e+07 (2.4) | 3.95e+07 (2.2) | 5.83e+07 (1.2) | 6.62e+07 (0.92) | 5.69e+08 (1.3) | 939 (1.1) | 2.39e+03 (1.1) | 8.93e+03 (1.1) | 3.5e+04 (1.1) | 1.3e+05 (1.1) | 1.98e+07 (1.7) | 4.08e+07 (0.93) | 5.98e+07 (0.61) |
| LEMON Preflow | 1.6e+06 (6e+03) | 1.6e+06 (2.2e+03) | 1.6e+06 (6e+02) | 1.61e+06 (1.6e+02) | 1.61e+06 (40) | 1.79e+06 (11) | 1.73e+06 (1.5) | 1.87e+06 (0.49) | 1.6e+06 (6e+03) | 1.6e+06 (2.2e+03) | 1.62e+06 (6.1e+02) | 1.61e+06 (1.5e+02) | 1.61e+06 (2.4) | 1.13e+06 (0.47) | 7.62e+05 (0.12) | 8.4e+05 (0.31) | 1.6e+06 (5.8e+03) | 1.6e+06 (2.1e+03) | 1.6e+06 (5.8e+02) | 1.62e+06 (1.5e+02) | 1.61e+06 (38) | 9.74e+05 (0.69) | 1.24e+06 (0.24) | 1.29e+06 (0.4) | 1.6e+06 (85) | 1.6e+06 (23) | 1.6e+06 (6.4) | 1.6e+06 (2) | 1.69e+06 (1.5) | 1.88e+06 (1.4) | 3.14e+06 (1.2) | 6.76e+06 (0.61) | 1.61e+06 (68) | 1.59e+06 (17) | 1.58e+06 (4.2) | 1.58e+06 (1.1) | 1.58e+06 (0.38) | 1.14e+06 (0.16) | 2.31e+07 (2.8e+04) | 2.29e+07 (1e+04) | 2.33e+07 (2.7e+03) | 2.31e+07 (6.9e+02) | 2.32e+07 (1.8e+02) | 2.32e+07 (50) | 2.38e+07 (14) | 2.41e+07 (3.7) | 2.54e+07 (0.68) | 2.23e+07 (0.22) | 2.29e+07 (2.7e+04) | 2.31e+07 (1e+04) | 2.29e+07 (2.7e+03) | 2.31e+07 (6.9e+02) | 2.32e+07 (1.8e+02) | 2.3e+07 (49) | 2.35e+07 (5) | 2.4e+07 (0.48) | 1.61e+07 (0.14) | 2.05e+07 (0.21) | 2.29e+07 (2.7e+04) | 2.29e+07 (1e+04) | 2.31e+07 (2.7e+03) | 2.3e+07 (6.8e+02) | 2.3e+07 (1.8e+02) | 2.31e+07 (4.4) | 2.33e+07 (1.8) | 2.42e+07 (1.1) | 2.51e+07 (0.23) | 3.35e+07 (0.29) | 2.3e+07 (87) | 2.32e+07 (23) | 2.3e+07 (6.5) | 2.32e+07 (2.4) | 2.33e+07 (1.6) | 2.35e+07 (1.6) | 2.71e+07 (1.5) | 3.65e+07 (0.78) | 4.75e+07 (0.66) | 2.14e+08 (0.48) | 2.29e+07 (2.7e+04) | 2.3e+07 (1.1e+04) | 2.3e+07 (2.9e+03) | 2.31e+07 (7.4e+02) | 2.3e+07 (2e+02) | 2.34e+07 (2) | 2.61e+07 (0.59) | 2.92e+07 (0.3) |
| Boost push-relabel | 8.43e+06 (3.2e+04) | 8.4e+06 (1.1e+04) | 8.61e+06 (3.2e+03) | 8.7e+06 (8.4e+02) | 8.63e+06 (2.1e+02) | 9.28e+06 (59) | 1.01e+07 (9) | 1.17e+07 (3.1) | 8.46e+06 (3.2e+04) | 8.44e+06 (1.2e+04) | 8.43e+06 (3.2e+03) | 8.46e+06 (8.1e+02) | 8.53e+06 (13) | 7.46e+06 (3.1) | 6.65e+06 (1) | 6.66e+06 (2.5) | 8.51e+06 (3.1e+04) | 8.48e+06 (1.1e+04) | 8.58e+06 (3.1e+03) | 8.65e+06 (7.9e+02) | 8.6e+06 (2e+02) | 7.29e+06 (5.2) | 7.81e+06 (1.5) | 7.82e+06 (2.4) | 8.42e+06 (4.5e+02) | 8.39e+06 (1.2e+02) | 8.65e+06 (35) | 8.59e+06 (11) | 8.84e+06 (7.9) | 9.43e+06 (7.1) | 1.7e+07 (6.3) | 5.94e+07 (5.4) | 8.39e+06 (3.6e+02) | 8.53e+06 (91) | 8.31e+06 (22) | 8.23e+06 (5.8) | 8.36e+06 (2) | 7.29e+06 (1) | 3.29e+08 (3.9e+05) | 3.31e+08 (1.4e+05) | 3.29e+08 (3.9e+04) | 3.28e+08 (9.8e+03) | 3.29e+08 (2.6e+03) | 3.3e+08 (7.1e+02) | 3.27e+08 (1.9e+02) | 3.21e+08 (49) | 3.15e+08 (8.4) | 2.88e+08 (2.8) | 3.28e+08 (3.9e+05) | 3.3e+08 (1.4e+05) | 3.29e+08 (3.9e+04) | 3.29e+08 (9.8e+03) | 3.28e+08 (2.6e+03) | 3.25e+08 (7e+02) | 3.27e+08 (69) | 3.27e+08 (6.5) | 2.8e+08 (2.5) | 2.32e+08 (2.4) | 3.29e+08 (3.9e+05) | 3.29e+08 (1.4e+05) | 3.28e+08 (3.8e+04) | 3.28e+08 (9.7e+03) | 3.29e+08 (2.6e+03) | 3.3e+08 (63) | 3.25e+08 (25) | 3.22e+08 (15) | 3.18e+08 (2.9) | 3.24e+08 (2.8) | 3.29e+08 (1.2e+03) | 3.32e+08 (3.3e+02) | 3.32e+08 (94) | 3.32e+08 (34) | 3.38e+08 (23) | 3.27e+08 (22) | 4.41e+08 (25) | 4.58e+08 (9.8) | 6.23e+08 (8.6) | 1.85e+09 (4.1) | 3.3e+08 (3.8e+05) | 3.33e+08 (1.5e+05) | 3.37e+08 (4.2e+04) | 3.37e+08 (1.1e+04) | 3.31e+08 (2.8e+03) | 3.49e+08 (29) | 3.94e+08 (8.9) | 3.6e+08 (3.7) |

**resolve assign** (noise A/A at most 5%)

| | up k=1, n = 10000 | up k=4, n = 10000 | up k=16, n = 10000 | up k=64, n = 10000 | up k=256, n = 10000 | up k=1024, n = 10000 | up k=4096, n = 10000 | down k=1, n = 10000 | down k=4, n = 10000 | down k=16, n = 10000 | down k=64, n = 10000 | down k=256, n = 10000 | down k=1024, n = 10000 | down k=4096, n = 10000 | mixed k=1, n = 10000 | mixed k=4, n = 10000 | mixed k=16, n = 10000 | mixed k=64, n = 10000 | mixed k=256, n = 10000 | mixed k=1024, n = 10000 | mixed k=4096, n = 10000 | up k=1, n = 100000 | up k=4, n = 100000 | up k=16, n = 100000 | up k=64, n = 100000 | up k=256, n = 100000 | up k=1024, n = 100000 | up k=4096, n = 100000 | up k=16384, n = 100000 | up k=65536, n = 100000 | down k=1, n = 100000 | down k=4, n = 100000 | down k=16, n = 100000 | down k=64, n = 100000 | down k=256, n = 100000 | down k=1024, n = 100000 | down k=4096, n = 100000 | down k=16384, n = 100000 | down k=65536, n = 100000 | mixed k=1, n = 100000 | mixed k=4, n = 100000 | mixed k=16, n = 100000 | mixed k=64, n = 100000 | mixed k=256, n = 100000 | mixed k=1024, n = 100000 | mixed k=4096, n = 100000 | mixed k=16384, n = 100000 | mixed k=65536, n = 100000 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| ADS reopt | 315 | 997 | 3.63e+03 | 1.22e+04 | 3.52e+04 | 8.22e+04 | 1.88e+05 | 528 | 1.72e+03 | 6.77e+03 | 2e+04 | 6.56e+04 | 1.67e+05 | 2.79e+05 | 354 | 1.15e+03 | 4.25e+03 | 1.41e+04 | 4.57e+04 | 1.34e+05 | 2.64e+05 | 582 | 1.28e+03 | 4.11e+03 | 1.06e+04 | 5.34e+04 | 2.49e+05 | 6.57e+05 | 1.58e+06 | 2.79e+06 | 2.17e+03 | 7.63e+03 | 2.8e+04 | 1.17e+05 | 2.77e+05 | 7.84e+05 | 1.49e+06 | 3.13e+06 | 2.56e+06 | 633 | 1.5e+03 | 4.93e+03 | 1.46e+04 | 1.11e+05 | 3.97e+05 | 1.18e+06 | 1.96e+06 | 3.36e+06 |
| ADS repair | 318 (1) | 991 (0.99) | 3.65e+03 (1) | 1.23e+04 (1) | 3.52e+04 (1) | 8.31e+04 (1) | 1.91e+05 (1) | 503 (0.95) | 1.74e+03 (1) | 6.88e+03 (1) | 2.02e+04 (1) | 6.8e+04 (1) | 1.64e+05 (0.98) | 3.14e+05 (1.1) | 387 (1.1) | 1.15e+03 (1) | 4.28e+03 (1) | 1.44e+04 (1) | 4.47e+04 (0.98) | 1.36e+05 (1) | 2.64e+05 (1) | 584 (1) | 1.28e+03 (1) | 4.09e+03 (1) | 1.06e+04 (1) | 5.35e+04 (1) | 2.49e+05 (1) | 6.61e+05 (1) | 1.58e+06 (1) | 2.83e+06 (1) | 2.17e+03 (1) | 7.67e+03 (1) | 2.79e+04 (1) | 1.17e+05 (1) | 2.77e+05 (1) | 7.85e+05 (1) | 1.49e+06 (1) | 2.64e+06 (0.85) | 4.71e+06 (1.8) | 634 (1) | 1.49e+03 (0.99) | 4.94e+03 (1) | 1.46e+04 (1) | 1.12e+05 (1) | 3.97e+05 (1) | 1.18e+06 (1) | 1.96e+06 (1) | 3.21e+06 (0.96) |
| ADS scratch | 1.26e+05 (4e+02) | 1.18e+05 (1.2e+02) | 9.57e+04 (26) | 2.03e+05 (17) | 2.23e+05 (6.3) | 2.49e+05 (3) | 2.35e+05 (1.3) | 7.72e+04 (1.5e+02) | 8.29e+04 (48) | 1.51e+05 (22) | 1.92e+05 (9.6) | 1.96e+05 (3) | 2.33e+05 (1.4) | 2.58e+05 (0.92) | 1.28e+05 (3.6e+02) | 1.19e+05 (1e+02) | 1.09e+05 (26) | 2.06e+05 (15) | 1.91e+05 (4.2) | 2.17e+05 (1.6) | 2.41e+05 (0.91) | 2.84e+06 (4.9e+03) | 2.83e+06 (2.2e+03) | 2.83e+06 (6.9e+02) | 2.87e+06 (2.7e+02) | 2.79e+06 (52) | 2.98e+06 (12) | 3.13e+06 (4.8) | 2.93e+06 (1.9) | 2.94e+06 (1.1) | 2.83e+06 (1.3e+03) | 2.83e+06 (3.7e+02) | 2.84e+06 (1e+02) | 2.92e+06 (25) | 3.04e+06 (11) | 2.82e+06 (3.6) | 2.85e+06 (1.9) | 3.07e+06 (0.98) | 2.33e+06 (0.91) | 2.84e+06 (4.5e+03) | 2.83e+06 (1.9e+03) | 2.84e+06 (5.8e+02) | 2.89e+06 (2e+02) | 2.99e+06 (27) | 2.88e+06 (7.2) | 3.13e+06 (2.7) | 2.98e+06 (1.5) | 3e+06 (0.89) |
| LEMON MinCostAssignment | 8.51e+05 (2.7e+03) | 8.07e+05 (8.1e+02) | 7.91e+05 (2.2e+02) | 9.03e+05 (74) | 9.13e+05 (26) | 1.06e+06 (13) | 1.04e+06 (5.6) | 8.98e+05 (1.7e+03) | 9.1e+05 (5.3e+02) | 9.5e+05 (1.4e+02) | 9.79e+05 (49) | 8.91e+05 (14) | 1.04e+06 (6.2) | 1.17e+06 (4.2) | 8.49e+05 (2.4e+03) | 8e+05 (7e+02) | 8.41e+05 (2e+02) | 9.21e+05 (65) | 9.58e+05 (21) | 9.8e+05 (7.3) | 1.02e+06 (3.9) | 1.28e+07 (2.2e+04) | 1.28e+07 (1e+04) | 1.28e+07 (3.1e+03) | 1.28e+07 (1.2e+03) | 1.31e+07 (2.5e+02) | 1.3e+07 (52) | 1.35e+07 (21) | 1.38e+07 (8.7) | 1.46e+07 (5.2) | 1.28e+07 (5.9e+03) | 1.28e+07 (1.7e+03) | 1.31e+07 (4.7e+02) | 1.36e+07 (1.2e+02) | 1.4e+07 (51) | 1.33e+07 (17) | 1.42e+07 (9.5) | 1.43e+07 (4.6) | 2.49e+07 (9.7) | 1.28e+07 (2e+04) | 1.28e+07 (8.5e+03) | 1.28e+07 (2.6e+03) | 1.28e+07 (8.8e+02) | 1.3e+07 (1.2e+02) | 1.19e+07 (30) | 1.31e+07 (11) | 1.51e+07 (7.7) | 1.47e+07 (4.4) |

**resolve mcf** (noise A/A at most 2%)

| | up k=1, n = 1000 | up k=4, n = 1000 | up k=16, n = 1000 | up k=64, n = 1000 | up k=256, n = 1000 | up k=1024, n = 1000 | down k=1, n = 1000 | down k=4, n = 1000 | down k=16, n = 1000 | down k=64, n = 1000 | down k=256, n = 1000 | down k=1024, n = 1000 | mixed k=1, n = 1000 | mixed k=4, n = 1000 | mixed k=16, n = 1000 | mixed k=64, n = 1000 | mixed k=256, n = 1000 | mixed k=1024, n = 1000 | capacity k=1, n = 1000 | capacity k=4, n = 1000 | capacity k=16, n = 1000 | capacity k=64, n = 1000 | capacity k=256, n = 1000 | capacity k=1024, n = 1000 | supply k=1, n = 1000 | supply k=4, n = 1000 | supply k=16, n = 1000 | supply k=64, n = 1000 | supply k=256, n = 1000 | supply k=1024, n = 1000 | up k=1, n = 10000 | up k=4, n = 10000 | up k=16, n = 10000 | up k=64, n = 10000 | up k=256, n = 10000 | up k=1024, n = 10000 | up k=4096, n = 10000 | up k=16384, n = 10000 | down k=1, n = 10000 | down k=4, n = 10000 | down k=16, n = 10000 | down k=64, n = 10000 | down k=256, n = 10000 | down k=1024, n = 10000 | down k=4096, n = 10000 | down k=16384, n = 10000 | mixed k=1, n = 10000 | mixed k=4, n = 10000 | mixed k=16, n = 10000 | mixed k=64, n = 10000 | mixed k=256, n = 10000 | mixed k=1024, n = 10000 | mixed k=4096, n = 10000 | mixed k=16384, n = 10000 | capacity k=1, n = 10000 | capacity k=4, n = 10000 | capacity k=16, n = 10000 | capacity k=64, n = 10000 | capacity k=256, n = 10000 | capacity k=1024, n = 10000 | capacity k=4096, n = 10000 | capacity k=16384, n = 10000 | supply k=1, n = 10000 | supply k=4, n = 10000 | supply k=16, n = 10000 | supply k=64, n = 10000 | supply k=256, n = 10000 | supply k=1024, n = 10000 | supply k=4096, n = 10000 | supply k=16384, n = 10000 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| ADS reopt | 3.1e+04 | 3.42e+04 | 4.31e+04 | 7.08e+04 | 1.28e+05 | 1.94e+05 | 3.09e+04 | 3.43e+04 | 4.42e+04 | 6.75e+04 | 1.12e+05 | 2.38e+05 | 3.11e+04 | 3.46e+04 | 4.38e+04 | 6.59e+04 | 1.21e+05 | 2.46e+05 | 3.34e+04 | 3.9e+04 | 6.13e+04 | 1.48e+05 | 4.14e+05 | 7.83e+05 | 1.42e+05 | 2.86e+05 | 5.1e+05 | 8.72e+05 | 1.34e+06 | 1.71e+06 | 6.11e+05 | 7.15e+05 | 8.1e+05 | 9.68e+05 | 1.31e+06 | 2.12e+06 | 3.57e+06 | 5.09e+06 | 6.24e+05 | 7.2e+05 | 8.18e+05 | 1.01e+06 | 1.19e+06 | 1.99e+06 | 3.76e+06 | 6.92e+06 | 6.14e+05 | 7.19e+05 | 8.13e+05 | 9.68e+05 | 1.38e+06 | 2.38e+06 | 4.17e+06 | 6.62e+06 | 5.87e+05 | 6.18e+05 | 7.01e+05 | 7.65e+05 | 1.4e+06 | 2.21e+06 | 1.46e+07 | 2.91e+07 | 2.38e+06 | 4.83e+06 | 9.36e+06 | 1.65e+07 | 3.04e+07 | 6.1e+07 | 9.46e+07 | 1.3e+08 |
| LEMON NetworkSimplex | 2.86e+06 (92) | 2.82e+06 (83) | 2.76e+06 (64) | 2.69e+06 (38) | 2.77e+06 (22) | 2.81e+06 (14) | 2.8e+06 (91) | 2.8e+06 (82) | 2.73e+06 (62) | 2.58e+06 (38) | 2.85e+06 (25) | 2.7e+06 (11) | 2.84e+06 (91) | 2.76e+06 (80) | 2.77e+06 (63) | 2.78e+06 (42) | 2.78e+06 (23) | 2.65e+06 (11) | 2.75e+06 (82) | 2.76e+06 (71) | 2.76e+06 (45) | 2.81e+06 (19) | 3.29e+06 (8) | 3.07e+06 (3.9) | 4.75e+05 (3.3) | 6.02e+05 (2.1) | 8.01e+05 (1.6) | 1.34e+06 (1.5) | 1.89e+06 (1.4) | 2.21e+06 (1.3) | 1.59e+08 (2.6e+02) | 1.6e+08 (2.2e+02) | 1.54e+08 (1.9e+02) | 1.55e+08 (1.6e+02) | 1.63e+08 (1.2e+02) | 1.62e+08 (76) | 1.59e+08 (45) | 1.58e+08 (31) | 1.58e+08 (2.5e+02) | 1.58e+08 (2.2e+02) | 1.58e+08 (1.9e+02) | 1.6e+08 (1.6e+02) | 1.65e+08 (1.4e+02) | 1.63e+08 (82) | 1.61e+08 (43) | 1.72e+08 (25) | 1.57e+08 (2.6e+02) | 1.58e+08 (2.2e+02) | 1.59e+08 (2e+02) | 1.61e+08 (1.7e+02) | 1.61e+08 (1.2e+02) | 1.6e+08 (67) | 1.6e+08 (38) | 1.61e+08 (24) | 1.57e+08 (2.7e+02) | 1.57e+08 (2.5e+02) | 1.59e+08 (2.3e+02) | 1.54e+08 (2e+02) | 1.62e+08 (1.2e+02) | 1.64e+08 (74) | 1.42e+08 (9.7) | 1.4e+08 (4.8) | 8e+06 (3.4) | 9.3e+06 (1.9) | 1.23e+07 (1.3) | 1.81e+07 (1.1) | 3.8e+07 (1.2) | 7e+07 (1.1) | 1.12e+08 (1.2) | 1.55e+08 (1.2) |

**bestfirst** (noise A/A at most 2%)

| | closed 8B, n = 100000 | closed 32B, n = 100000 | closed 8B owner, n = 100000 | closed 32B owner, n = 100000 | frontier, n = 100000 | open, n = 100000 | ordered, n = 100000 | frontier pair, n = 100000 | packed 1b build, n = 1600000 | packed 1b get, n = 1600000 | packed 1b set, n = 1600000 | packed 2b build, n = 1600000 | packed 2b get, n = 1600000 | packed 2b set, n = 1600000 | packed 4b build, n = 1600000 | packed 4b get, n = 1600000 | packed 4b set, n = 1600000 | trits build, n = 1600000 | trits get, n = 1600000 | trits set, n = 1600000 | closed 8B, n = 1000000 | closed 32B, n = 1000000 | closed 8B owner, n = 1000000 | closed 32B owner, n = 1000000 | frontier, n = 1000000 | open, n = 1000000 | ordered, n = 1000000 | frontier pair, n = 1000000 | packed 1b build, n = 16000000 | packed 1b get, n = 16000000 | packed 1b set, n = 16000000 | packed 2b build, n = 16000000 | packed 2b get, n = 16000000 | packed 2b set, n = 16000000 | packed 4b build, n = 16000000 | packed 4b get, n = 16000000 | packed 4b set, n = 16000000 | trits build, n = 16000000 | trits get, n = 16000000 | trits set, n = 16000000 | closed 8B, n = 10000000 | closed 32B, n = 10000000 | closed 8B owner, n = 10000000 | closed 32B owner, n = 10000000 | frontier, n = 10000000 | open, n = 10000000 | ordered, n = 10000000 | frontier pair, n = 10000000 | packed 1b build, n = 160000000 | packed 1b get, n = 160000000 | packed 1b set, n = 160000000 | packed 2b build, n = 160000000 | packed 2b get, n = 160000000 | packed 2b set, n = 160000000 | packed 4b build, n = 160000000 | packed 4b get, n = 160000000 | packed 4b set, n = 160000000 | trits build, n = 160000000 | trits get, n = 160000000 | trits set, n = 160000000 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| ADS::PointerTable | 23.4 | 17.3 | 15.9 | 17.2 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 37.5 | 48.5 | 37.7 | 48.6 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 54.3 | 63.4 | 54.4 | 63.5 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |
| ADS::PointerTable presized huge | 10.9 (0.47) | 12.5 (0.72) | 10.9 (0.69) | 12.1 (0.7) |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 36.5 (0.97) | 46.9 (0.97) | 36.7 (0.97) | 47 (0.97) |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 56 (1) | 64.5 (1) | 56 (1) | 64.5 (1) |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |
| boost::unordered_flat_set | 13.7 (0.58) | 14.2 (0.82) | 17.9 (1.1) | 20.9 (1.2) |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 33.7 (0.9) | 43.2 (0.89) | 37.8 (1) | 51.7 (1.1) |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 68 (1.3) | 72.9 (1.1) | 78.7 (1.4) | 86.6 (1.4) |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |
| std::unordered_set | 28.4 (1.2) | 29.4 (1.7) | 27.4 (1.7) | 29.6 (1.7) |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 70.2 (1.9) | 82.3 (1.7) | 70.1 (1.9) | 81.2 (1.7) |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 125 (2.3) | 136 (2.1) | 125 (2.3) | 137 (2.2) |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |
| ADS::IndexedDaryHeap |  |  |  |  | 30.4 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 42.9 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 106 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |
| ADS::PairingHeap |  |  |  |  | 41.6 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 97.4 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 226 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |
| boost::heap::d_ary_heap d=4 |  |  |  |  | 63 | 145 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 164 | 184 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 345 | 228 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |
| boost::heap::pairing_heap |  |  |  |  | 89.6 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 191 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 357 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |
| std::set |  |  |  |  | 155 |  | 510 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 376 |  | 848 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 849 |  | 1.39e+03 |  |  |  |  |  |  |  |  |  |  |  |  |  |
| ADS::IndexedHeapPair |  |  |  |  |  |  |  | 44.4 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 72.2 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 163 |  |  |  |  |  |  |  |  |  |  |  |  |
| boost::heap::d_ary_heap d=4 x2 |  |  |  |  |  |  |  | 132 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 391 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 734 |  |  |  |  |  |  |  |  |  |  |  |  |
| std::set x2 |  |  |  |  |  |  |  | 404 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 1.15e+03 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 2.16e+03 |  |  |  |  |  |  |  |  |  |  |  |  |
| ADS::DaryHeap d=4 |  |  |  |  |  | 124 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 152 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 189 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |
| std::priority_queue |  |  |  |  |  | 146 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 188 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 231 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |
| ADS::BTreeMap |  |  |  |  |  |  | 300 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 401 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 579 |  |  |  |  |  |  |  |  |  |  |  |  |  |
| ADS::PackedArray |  |  |  |  |  |  |  |  | 0.293 | 0.514 | 0.839 | 0.316 | 0.561 | 1.05 | 0.252 | 0.619 | 1.24 |  |  |  |  |  |  |  |  |  |  |  | 0.294 | 0.705 | 1.35 | 0.316 | 0.811 | 1.85 | 0.255 | 0.942 | 1.87 |  |  |  |  |  |  |  |  |  |  |  | 0.294 | 1.76 | 3.01 | 0.317 | 3.37 | 7.43 | 0.256 | 4.49 | 8.78 |  |  |  |
| ADS::PackedArray saturated |  |  |  |  |  |  |  |  | 0.293 | 0.513 | 0.839 | 0.317 | 0.558 | 1.03 | 0.252 | 0.617 | 1.23 |  |  |  |  |  |  |  |  |  |  |  | 0.294 | 0.716 | 1.34 | 0.316 | 0.818 | 1.85 | 0.254 | 0.93 | 1.87 |  |  |  |  |  |  |  |  |  |  |  | 0.294 | 1.83 | 3.21 | 0.317 | 3.38 | 7.45 | 0.256 | 4.48 | 8.77 |  |  |  |
| std::vector<uint8_t> |  |  |  |  |  |  |  |  | 0.221 | 0.724 | 0.717 | 0.221 | 0.725 | 0.714 | 0.221 | 0.853 | 0.715 | 1.56 | 0.852 | 0.717 |  |  |  |  |  |  |  |  | 0.219 | 1.46 | 1.18 | 0.219 | 1.46 | 1.18 | 0.219 | 1.57 | 1.18 | 1.56 | 1.57 | 1.17 |  |  |  |  |  |  |  |  | 0.222 | 5.3 | 5.15 | 0.222 | 5.31 | 5.15 | 0.221 | 5.12 | 5.14 | 1.56 | 5.12 | 5.16 |
| std::vector<bool> |  |  |  |  |  |  |  |  | 5.64 | 0.68 | 3.91 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 5.64 | 1.36 | 4.03 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 5.64 | 2.52 | 4.61 |  |  |  |  |  |  |  |  |  |
| boost::dynamic_bitset |  |  |  |  |  |  |  |  | 5.2 | 0.679 | 3.86 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 5.21 | 1.36 | 4.01 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 5.21 | 2.62 | 4.62 |  |  |  |  |  |  |  |  |  |
| ADS::TritArray |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 1.6 | 1.05 | 1.75 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 1.6 | 1.59 | 2.58 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 1.61 | 6.24 | 8.38 |
| ADS::PackedArray 2b |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 1.53 | 0.58 | 1.04 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 1.53 | 0.844 | 1.85 |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  | 1.53 | 3.53 | 7.42 |

**ssets** (no A/A run: the noise is that of the other tables)

| | insert random, n = 100000 | insert sorted, n = 100000 | find hit, n = 100000 | find(x) miss, n = 100000 | remove random, n = 100000 | remove sorted, n = 100000 | remove sorted down, n = 100000 | insert random, n = 1000000 | insert sorted, n = 1000000 | find hit, n = 1000000 | find(x) miss, n = 1000000 | remove random, n = 1000000 | remove sorted, n = 1000000 | remove sorted down, n = 1000000 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| std::set | 144 | 83.9 | 66.9 | 66.5 | 183 | 36.3 | 36.6 | 383 | 127 | 256 | 248 | 440 | 69.9 | 71 |
| ADS::SkipList | 228 (1.6) | 63.8 (0.76) | 236 (3.5) | 230 (3.5) | 216 (1.2) | 43.2 (1.2) | 76.5 (2.1) | 581 (1.5) | 126 (0.99) | 641 (2.5) | 634 (2.6) | 554 (1.3) | 87.4 (1.2) | 132 (1.9) |
| ADS::ScapegoatTree | 200 (1.4) | 143 (1.7) | 140 (2.1) | 161 (2.4) | 179 (0.98) | 59.6 (1.6) | 61.5 (1.7) | 421 (1.1) | 185 (1.5) | 306 (1.2) | 383 (1.5) | 395 (0.9) | 120 (1.7) | 122 (1.7) |
| ADS::ScapegoatTree sizes | 176 (1.2) | 144 (1.7) | 148 (2.2) | 174 (2.6) | 202 (1.1) | 67.9 (1.9) | 70.9 (1.9) | 517 (1.3) | 187 (1.5) | 345 (1.3) | 477 (1.9) | 517 (1.2) | 175 (2.5) | 174 (2.5) |
| ADS::ScapegoatTree recompute | 201 (1.4) | 197 (2.4) | 138 (2.1) | 158 (2.4) | 178 (0.97) | 60 (1.7) | 62.1 (1.7) | 422 (1.1) | 257 (2) | 310 (1.2) | 368 (1.5) | 398 (0.9) | 120 (1.7) | 121 (1.7) |
| ADS::Treap | 266 (1.9) | 43.4 (0.52) | 181 (2.7) | 211 (3.2) | 253 (1.4) | 49.6 (1.4) | 51.8 (1.4) | 674 (1.8) | 114 (0.89) | 526 (2.1) | 650 (2.6) | 635 (1.4) | 97.9 (1.4) | 101 (1.4) |
| ADS::HashedTreap | 254 (1.8) | 52.7 (0.63) | 169 (2.5) | 197 (3) | 196 (1.1) | 39.1 (1.1) | 45.4 (1.2) | 579 (1.5) | 100 (0.79) | 430 (1.7) | 515 (2.1) | 472 (1.1) | 76.4 (1.1) | 82.9 (1.2) |
| ADS::FingerTreap | 296 (2.1) | 46.4 (0.55) | 189 (2.8) | 226 (3.4) | 268 (1.5) | 49.6 (1.4) | 51.6 (1.4) | 854 (2.2) | 144 (1.1) | 581 (2.3) | 743 (3) | 752 (1.7) | 123 (1.8) | 125 (1.8) |
| ADS::RandomizedSearchTree | 372 (2.6) | 77.9 (0.93) | 178 (2.7) | 207 (3.1) | 266 (1.5) | 51.9 (1.4) | 54.4 (1.5) | 817 (2.1) | 162 (1.3) | 500 (2) | 607 (2.4) | 656 (1.5) | 120 (1.7) | 122 (1.7) |
| ADS::LeftLeaningRedBlackTree | 183 (1.3) | 42.5 (0.51) | 134 (2) | 157 (2.4) | 188 (1) | 38.8 (1.1) | 43.2 (1.2) | 466 (1.2) | 98.5 (0.77) | 352 (1.4) | 498 (2) | 459 (1) | 78.7 (1.1) | 84.6 (1.2) |
| ADS::WeightRebuildTree | 230 (1.6) | 207 (2.5) | 133 (2) | 161 (2.4) | 201 (1.1) | 270 (7.4) | 273 (7.5) | 407 (1.1) | 285 (2.2) | 312 (1.2) | 446 (1.8) | 486 (1.1) | 654 (9.3) | 638 (9) |
| ADS::CountdownTree | 447 (3.1) | 244 (2.9) | 135 (2) | 169 (2.5) | 405 (2.2) | 211 (5.8) | 215 (5.9) | 1.06e+03 (2.8) | 324 (2.5) | 317 (1.2) | 468 (1.9) | 1.19e+03 (2.7) | 499 (7.1) | 502 (7.1) |
| ADS::DynamiteTree | 371 (2.6) | 234 (2.8) | 138 (2.1) | 169 (2.5) | 378 (2.1) | 117 (3.2) | 128 (3.5) | 907 (2.4) | 296 (2.3) | 353 (1.4) | 469 (1.9) | 1.08e+03 (2.5) | 276 (3.9) | 338 (4.8) |
| ADS::BinarySearchTree | 196 (1.4) |  | 120 (1.8) | 193 (2.9) | 193 (1.1) |  |  | 658 (1.7) |  | 536 (2.1) | 683 (2.8) | 624 (1.4) |  |  |
| ADS::RedBlackTree | 187 (1.3) | 104 (1.2) | 68.4 (1) | 176 (2.6) | 171 (0.94) | 47.8 (1.3) | 48.4 (1.3) | 532 (1.4) | 219 (1.7) | 259 (1) | 574 (2.3) | 493 (1.1) | 91.3 (1.3) | 92.1 (1.3) |
| ADS::AVLTree | 293 (2) | 100 (1.2) | 133 (2) | 159 (2.4) | 249 (1.4) | 83.9 (2.3) | 82.5 (2.3) | 713 (1.9) | 194 (1.5) | 366 (1.4) | 456 (1.8) | 640 (1.5) | 143 (2) | 143 (2) |
| ADS::BinaryTrie | 570 (4) | 422 (5) | 230 (3.4) | 98.2 (1.5) | 500 (2.7) | 416 (11) | 406 (11) | 768 (2) | 358 (2.8) | 383 (1.5) | 315 (1.3) | 768 (1.7) | 327 (4.7) | 334 (4.7) |
| ADS::XFastTrie | 1.19e+03 (8.3) | 951 (11) | 5.06 (0.076) | 110 (1.7) | 710 (3.9) | 656 (18) | 660 (18) | 1.71e+03 (4.5) | 1.17e+03 (9.2) | 9.7 (0.038) | 375 (1.5) | 935 (2.1) | 769 (11) | 764 (11) |
| ADS::YFastTrie | 305 (2.1) | 100 (1.2) | 200 (3) | 222 (3.3) | 286 (1.6) | 87 (2.4) | 90.4 (2.5) | 606 (1.6) | 104 (0.81) | 654 (2.6) | 724 (2.9) | 727 (1.6) | 166 (2.4) | 166 (2.3) |
| ADS::BTree | 125 (0.87) | 37.5 (0.45) | 114 (1.7) | 116 (1.7) | 135 (0.74) | 40.4 (1.1) | 34.1 (0.93) | 197 (0.51) | 46.3 (0.36) | 189 (0.74) | 194 (0.78) | 213 (0.48) | 50.4 (0.72) | 47.5 (0.67) |
| ADS::BlockBTree | 297 (2.1) | 232 (2.8) | 207 (3.1) | 209 (3.1) | 311 (1.7) | 234 (6.4) | 229 (6.3) | 382 (1) | 274 (2.2) | 304 (1.2) | 306 (1.2) | 405 (0.92) | 281 (4) | 281 (4) |
| ods::SkiplistSSet | 215 (1.5) | 68.8 (0.82) | 205 (3.1) | 213 (3.2) | 201 (1.1) | 30.6 (0.84) | 73.9 (2) | 464 (1.2) | 81.6 (0.64) | 437 (1.7) | 446 (1.8) | 417 (0.95) | 59.3 (0.85) | 116 (1.6) |
| ods::ScapegoatTree1 | 192 (1.3) | 493 (5.9) | 157 (2.3) | 179 (2.7) | 218 (1.2) | 78.7 (2.2) | 75.1 (2) | 531 (1.4) | 643 (5.1) | 419 (1.6) | 485 (2) | 512 (1.2) | 193 (2.8) | 190 (2.7) |
| ods::Treap1 | 219 (1.5) | 41.5 (0.5) | 186 (2.8) | 210 (3.2) | 201 (1.1) | 42.4 (1.2) | 41.8 (1.1) | 576 (1.5) | 106 (0.83) | 552 (2.2) | 621 (2.5) | 524 (1.2) | 97.6 (1.4) | 98.7 (1.4) |
| ods::RedBlackTree1 | 185 (1.3) | 33.8 (0.4) | 139 (2.1) | 162 (2.4) | 191 (1) | 42.5 (1.2) | 42.3 (1.2) | 466 (1.2) | 102 (0.8) | 420 (1.6) | 483 (1.9) | 462 (1) | 82.2 (1.2) | 82.6 (1.2) |
| ods::BinarySearchTree1 | 186 (1.3) |  | 157 (2.4) | 180 (2.7) | 182 (1) |  |  | 518 (1.4) |  | 555 (2.2) | 623 (2.5) | 494 (1.1) |  |  |
| ods::BinaryTrie1 | 1.49e+03 (10) | 530 (6.3) | 779 (12) | 156 (2.3) | 1.99e+03 (11) | 1.62e+03 (45) | 1.61e+03 (44) | 2.12e+03 (5.5) | 1.74e+03 (14) | 1.19e+03 (4.7) | 576 (2.3) | 2.74e+03 (6.2) | 1.74e+03 (25) | 1.73e+03 (24) |
| ods::XFastTrie1 | 2.12e+03 (15) | 1.84e+03 (22) | 107 (1.6) | 172 (2.6) | 2.03e+03 (11) | 1.75e+03 (48) | 1.75e+03 (48) | 2.29e+03 (6) | 1.76e+03 (14) | 269 (1.1) | 444 (1.8) | 2.53e+03 (5.7) | 1.93e+03 (28) | 1.91e+03 (27) |
| ods::YFastTrie | 332 (2.3) | 149 (1.8) | 237 (3.6) | 261 (3.9) | 395 (2.2) | 189 (5.2) | 200 (5.5) | 744 (1.9) | 160 (1.3) | 721 (2.8) | 822 (3.3) | 1.08e+03 (2.4) | 449 (6.4) | 480 (6.8) |
| ods::BTree | 149 (1) | 86.6 (1) | 144 (2.2) | 151 (2.3) | 193 (1.1) | 93.7 (2.6) | 97.2 (2.7) | 215 (0.56) | 99.6 (0.78) | 226 (0.88) | 237 (0.96) | 287 (0.65) | 116 (1.7) | 116 (1.6) |

**ods lists** (noise A/A at most 13%)

| | add back, n = 10000 | remove back, n = 10000 | add front, n = 10000 | remove front, n = 10000 | get random, n = 10000 | set random, n = 10000 | add random, n = 10000 | remove random, n = 10000 | add back, n = 100000 | remove back, n = 100000 | add front, n = 100000 | remove front, n = 100000 | get random, n = 100000 | set random, n = 100000 | add random, n = 100000 | remove random, n = 100000 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| std::deque | 4.89 | 14.3 | 12.8 | 11.6 | 1.35 | 1.38 | 492 | 432 | 5.01 | 14.4 | 12.6 | 11.7 | 1.38 | 1.39 | 4.32e+03 | 4.33e+03 |
| std::vector | 0.963 (0.2) | 0.542 (0.038) |  |  | 0.543 (0.4) | 0.441 (0.32) | 218 (0.44) | 203 (0.47) | 0.933 (0.19) | 0.541 (0.038) |  |  | 0.607 (0.44) | 0.681 (0.49) | 2.22e+03 (0.51) | 2.38e+03 (0.55) |
| ADS::ArraySequence | 0.693 (0.14) | 1.44 (0.1) |  |  | 0.437 (0.32) | 0.559 (0.41) | 219 (0.45) | 195 (0.45) | 0.677 (0.14) | 1.41 (0.098) |  |  | 0.619 (0.45) | 0.67 (0.48) | 2.22e+03 (0.51) | 2.38e+03 (0.55) |
| ADS::RingDeque | 2.62 (0.54) | 1.08 (0.075) | 0.973 (0.076) | 1.62 (0.14) | 0.556 (0.41) | 0.596 (0.43) | 114 (0.23) | 96.9 (0.22) | 2.58 (0.51) | 1.08 (0.075) | 0.952 (0.076) | 1.62 (0.14) | 0.751 (0.54) | 0.716 (0.52) | 1.17e+03 (0.27) | 1.16e+03 (0.27) |
| ADS::DualArrayDeque | 4.54 (0.93) | 3.06 (0.21) | 3.79 (0.3) | 3.49 (0.3) | 0.877 (0.65) | 0.939 (0.68) | 112 (0.23) | 99.7 (0.23) | 4.54 (0.91) | 2.75 (0.19) | 3.74 (0.3) | 3.56 (0.31) | 2.47 (1.8) | 2.58 (1.9) | 1.28e+03 (0.3) | 1.28e+03 (0.29) |
| ADS::RootishArrayStack | 7.35 (1.5) | 4.81 (0.34) |  |  | 3.56 (2.6) | 3.88 (2.8) | 3.44e+04 (70) | 3.02e+04 (70) | 6.76 (1.3) | 4.73 (0.33) |  |  | 3.74 (2.7) | 3.99 (2.9) | 3.11e+05 (72) | 3.14e+05 (73) |
| ADS::SEList | 3.41 (0.7) | 3.96 (0.28) | 4.07 (0.32) | 3.68 (0.32) | 30.6 (23) | 33.6 (24) | 206 (0.42) | 150 (0.35) | 3.35 (0.67) | 4.49 (0.31) | 4.04 (0.32) | 3.69 (0.32) | 676 (4.9e+02) | 745 (5.4e+02) | 1.08e+03 (0.25) | 807 (0.19) |
| ADS::SkipListSequence | 80.9 (17) | 73 (5.1) | 31.7 (2.5) | 28.4 (2.4) | 90.5 (67) | 96.7 (70) | 150 (0.31) | 133 (0.31) | 84.8 (17) | 82.6 (5.7) | 36.7 (2.9) | 33.7 (2.9) | 182 (1.3e+02) | 181 (1.3e+02) | 266 (0.062) | 258 (0.06) |
| ADS::SinglyList | 2.53 (0.52) |  | 1.65 (0.13) | 1.51 (0.13) |  |  |  |  | 2.18 (0.44) |  | 1.35 (0.11) | 1.49 (0.13) |  |  |  |  |
| ADS::List | 3.82 (0.78) | 1.41 (0.098) | 4.64 (0.36) | 1.99 (0.17) | 2.72e+03 (2e+03) | 2.8e+03 (2e+03) | 3.2e+03 (6.5) | 2.55e+03 (5.9) | 9.66 (1.9) | 1.45 (0.1) | 10.1 (0.8) | 2.29 (0.2) | 2.7e+04 (2e+04) | 2.7e+04 (1.9e+04) | 2.79e+04 (6.5) | 2.67e+04 (6.2) |
| ods::ArrayStack | 2.32 (0.47) | 2.58 (0.18) |  |  | 0.519 (0.38) | 0.574 (0.42) | 223 (0.45) | 1.64e+03 (3.8) | 2.38 (0.48) | 1.75 (0.12) |  |  | 0.587 (0.43) | 0.664 (0.48) | 2.22e+03 (0.51) | 1.7e+04 (3.9) |
| ods::FastArrayStack | 3.13 (0.64) | 3.21 (0.22) |  |  | 0.52 (0.39) | 0.47 (0.34) | 217 (0.44) | 196 (0.45) | 3.14 (0.63) | 2.38 (0.17) |  |  | 0.585 (0.42) | 0.666 (0.48) | 2.22e+03 (0.51) | 2.38e+03 (0.55) |
| ods::ArrayQueue | 4.44 (0.91) |  |  | 9.46 (0.81) |  |  |  |  | 5.75 (1.1) |  |  | 8.13 (0.7) |  |  |  |  |
| ods::ArrayDeque | 5.2 (1.1) | 5.68 (0.4) | 5.56 (0.44) | 7.82 (0.67) | 1.62 (1.2) | 6.46 (4.7) | 8.75e+03 (18) | 7.57e+03 (18) | 4.86 (0.97) | 4.35 (0.3) | 4.95 (0.39) | 6.5 (0.56) | 1.69 (1.2) | 6.3 (4.5) | 8.11e+04 (19) | 7.91e+04 (18) |
| ods::DualArrayDeque | 3.73 (0.76) | 3.67 (0.26) | 3.76 (0.29) | 4.28 (0.37) | 0.925 (0.69) | 0.876 (0.63) | 114 (0.23) | 988 (2.3) | 3.63 (0.72) | 3.53 (0.25) | 3.64 (0.29) | 4.2 (0.36) | 2.11 (1.5) | 2.47 (1.8) | 1.28e+03 (0.3) | 1.01e+04 (2.3) |
| ods::RootishArrayStack | 5.78 (1.2) | 4.47 (0.31) |  |  | 2.58 (1.9) | 2.66 (1.9) | 2.63e+04 (54) | 2.35e+04 (54) | 7.34 (1.5) | 4.41 (0.31) |  |  | 2.67 (1.9) | 2.75 (2) | 2.39e+05 (55) | 2.45e+05 (57) |
| ods::SEList | 5.43 (1.1) | 6.22 (0.43) | 289 (23) | 351 (30) | 31.4 (23) | 48.6 (35) | 382 (0.78) | 295 (0.68) | 5.31 (1.1) | 5.75 (0.4) | 361 (29) | 438 (38) | 1.3e+03 (9.4e+02) | 668 (4.8e+02) | 1.39e+03 (0.32) | 928 (0.21) |
| ods::SkiplistList | 95.3 (19) | 86.4 (6) | 58 (4.5) | 45 (3.9) | 129 (95) | 147 (1.1e+02) | 212 (0.43) | 205 (0.47) | 104 (21) | 99.3 (6.9) | 68 (5.4) | 51.6 (4.4) | 295 (2.1e+02) | 313 (2.3e+02) | 472 (0.11) | 457 (0.11) |
| ods::SLList | 11.9 (2.4) |  | 12 (0.94) | 6.77 (0.58) |  |  |  |  | 13.1 (2.6) |  | 13.1 (1) | 7.1 (0.61) |  |  |  |  |
| ods::DLList | 12.8 (2.6) | 7.58 (0.53) | 13.4 (1) | 7.07 (0.61) | 2.77e+03 (2.1e+03) | 2.69e+03 (2e+03) | 3.32e+03 (6.8) | 2.63e+03 (6.1) | 12.4 (2.5) | 7.65 (0.53) | 12.9 (1) | 7.38 (0.63) | 2.74e+04 (2e+04) | 2.75e+04 (2e+04) | 2.85e+04 (6.6) | 2.7e+04 (6.2) |

**ods hash** (noise A/A at most 3%)

| | insert, n = 100000 | find hit, n = 100000 | find miss, n = 100000 | remove, n = 100000 | insert, n = 1000000 | find hit, n = 1000000 | find miss, n = 1000000 | remove, n = 1000000 |
|---|---|---|---|---|---|---|---|---|
| std::unordered_set | 53.6 | 9 | 12.5 | 39.1 | 91.6 | 20 | 23.7 | 116 |
| ADS::ChainedHashTable | 101 (1.9) | 7.79 (0.87) | 11.3 (0.9) | 105 (2.7) | 185 (2) | 24.1 (1.2) | 24.3 (1) | 235 (2) |
| ADS::OpenHashTable | 37 (0.69) | 12 (1.3) | 18.4 (1.5) | 22.9 (0.58) | 42.6 (0.46) | 19.6 (0.98) | 29.1 (1.2) | 30 (0.26) |
| ADS::FlatHashTable | 14.2 (0.26) | 3.99 (0.44) | 4.14 (0.33) | 6.01 (0.15) | 21.1 (0.23) | 5.67 (0.28) | 3.64 (0.15) | 11.8 (0.1) |
| ods::ChainedHashTable | 106 (2) | 7.42 (0.82) | 9.76 (0.78) | 31 (0.79) | 186 (2) | 19.7 (0.99) | 19.2 (0.81) | 91.4 (0.78) |
| ods::LinearHashTable | 22.3 (0.42) | 5.64 (0.63) | 10.8 (0.86) | 24.4 (0.62) | 22.2 (0.24) | 8.44 (0.42) | 16.1 (0.68) | 23.6 (0.2) |

**ods heaps** (noise A/A at most 3%)

| | add, n = 100000 | remove, n = 100000 | hold, n = 100000 | add, n = 1000000 | remove, n = 1000000 | hold, n = 1000000 |
|---|---|---|---|---|---|---|
| std::priority_queue | 9.59 | 41.3 | 71.3 | 9.63 | 70.4 | 123 |
| ADS::DaryHeap d=2 | 10.9 (1.1) | 64.1 (1.6) | 50.3 (0.7) | 11.1 (1.1) | 86 (1.2) | 72.7 (0.59) |
| ADS::DaryHeap d=4 | 7.08 (0.74) | 34.2 (0.83) | 35.8 (0.5) | 7.19 (0.75) | 56.4 (0.8) | 48.2 (0.39) |
| ADS::MeldableHeap | 89.8 (9.4) | 203 (4.9) | 180 (2.5) | 200 (21) | 424 (6) | 327 (2.7) |
| ods::BinaryHeap | 11.8 (1.2) | 76.8 (1.9) | 57.6 (0.81) | 11.9 (1.2) | 102 (1.5) | 78.1 (0.63) |
| ods::MeldableHeap | 169 (18) | 361 (8.7) | 350 (4.9) | 316 (33) | 683 (9.7) | 566 (4.6) |

**ods sort** (noise A/A at most 0%)

| | random, n = 100000 | below n, n = 100000 | random, n = 1000000 | below n, n = 1000000 |
|---|---|---|---|---|
| std::sort | 44.7 | 45.2 | 53.4 | 53.9 |
| ADS::mergeSort | 64.2 (1.4) | 65.5 (1.5) | 81.9 (1.5) | 82.2 (1.5) |
| ADS::quickSort | 51.6 (1.2) | 51.6 (1.1) | 61.2 (1.1) | 60.7 (1.1) |
| ADS::quickSortTuned | 47.3 (1.1) | 48.4 (1.1) | 57.3 (1.1) | 56.6 (1.1) |
| ADS::heapsort | 75.2 (1.7) | 75.3 (1.7) | 100 (1.9) | 100 (1.9) |
| ADS::radixSort | 4.39 (0.098) | 4.04 (0.089) | 5.33 (0.1) | 4.2 (0.078) |
| ods::mergeSort | 125 (2.8) | 126 (2.8) | 138 (2.6) | 137 (2.5) |
| ods::quickSort | 71.7 (1.6) | 65.5 (1.4) | 83.1 (1.6) | 76.5 (1.4) |
| ods::heapSort | 83 (1.9) | 83.6 (1.9) | 109 (2) | 109 (2) |
| ods::radixSort | 6.6 (0.15) | 7.17 (0.16) | 7.09 (0.13) | 6.84 (0.13) |
| ADS::countingSort |  | 6.24 (0.14) |  | 6.55 (0.12) |
| ods::countingSort |  | 5.11 (0.11) |  | 6.24 (0.12) |

**ods graphs** (noise A/A at most 8%)

| | add edge, n = 1000 | has edge, n = 1000 | bfs, n = 1000 | dfs, n = 1000 | add edge, n = 10000 | has edge, n = 10000 | bfs, n = 10000 | dfs, n = 10000 |
|---|---|---|---|---|---|---|---|---|
| ADS::ListGraph | 26.9 | 9.92 | 2.73 | 12.2 | 38.8 | 40.2 | 8.2 | 17.5 |
| ADS::MatrixGraph | 1.66 (0.062) | 2.97 (0.3) | 40.3 (15) | 86.5 (7.1) | 8.51 (0.22) | 7.2 (0.18) | 369 (45) | 670 (38) |
| ods::AdjacencyLists | 12.7 (0.47) | 3.59 (0.36) | 8.22 (3) | 7.95 (0.65) | 16.2 (0.42) | 16.2 (0.4) | 12.5 (1.5) | 12.8 (0.73) |
| ods::AdjacencyMatrix | 0.894 (0.033) | 0.799 (0.081) | 141 (52) | 109 (8.9) | 5.36 (0.14) | 2.63 (0.065) | 1.25e+03 (1.5e+02) | 950 (54) |

**parallel sort uint64 t1** (noise A/A at most 0%)

| | random, n = 1000000 | sorted, n = 1000000 | reversed, n = 1000000 | few, n = 1000000 | organ, n = 1000000 | runs16, n = 1000000 | random, n = 10000000 | sorted, n = 10000000 | reversed, n = 10000000 | few, n = 10000000 | organ, n = 10000000 | runs16, n = 10000000 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| tbb::parallel_sort | 59.8 | 0.604 | 8.13 | 24.1 | 25.3 | 29.8 | 68.7 | 0.594 | 9.35 | 24.6 | 32.9 | 31.7 |
| ADS::sort pool | 5.71 (0.096) | 0.126 (0.21) | 0.163 (0.02) | 0.789 (0.033) | 0.77 (0.031) | 2.62 (0.088) | 6.77 (0.099) | 0.224 (0.38) | 0.266 (0.028) | 1.03 (0.042) | 3.07 (0.093) | 4.88 (0.15) |
| ADS::sort FastFlow | 5.75 (0.096) | 0.125 (0.21) | 0.154 (0.019) | 0.786 (0.033) | 0.768 (0.03) | 2.61 (0.088) | 6.8 (0.099) | 0.225 (0.38) | 0.263 (0.028) | 1.03 (0.042) | 3.07 (0.093) | 4.88 (0.15) |
| ADS::sort OpenMP | 5.73 (0.096) | 0.14 (0.23) | 0.194 (0.024) | 0.812 (0.034) | 0.779 (0.031) | 2.61 (0.088) | 6.76 (0.098) | 0.224 (0.38) | 0.265 (0.028) | 1.03 (0.042) | 3.08 (0.094) | 4.89 (0.15) |
| ADS::sort TBB | 5.72 (0.096) | 0.141 (0.23) | 0.196 (0.024) | 0.812 (0.034) | 0.774 (0.031) | 2.61 (0.088) | 6.76 (0.098) | 0.224 (0.38) | 0.263 (0.028) | 1.03 (0.042) | 3.07 (0.093) | 4.9 (0.15) |
| ADS::learnedSort pool | 5.71 (0.096) | 0.126 (0.21) | 0.154 (0.019) | 0.786 (0.033) | 0.77 (0.03) | 2.62 (0.088) | 6.79 (0.099) | 0.224 (0.38) | 0.263 (0.028) | 1.03 (0.042) | 3.07 (0.093) | 4.89 (0.15) |
| ADS::sort (sequential) | 5.73 (0.096) | 0.14 (0.23) | 0.194 (0.024) | 0.814 (0.034) | 0.774 (0.031) | 2.61 (0.088) | 6.77 (0.099) | 0.223 (0.38) | 0.262 (0.028) | 1.03 (0.042) | 3.07 (0.093) | 4.89 (0.15) |
| std::sort(par) | 66.6 (1.1) | 3.91 (6.5) | 6.65 (0.82) | 25.6 (1.1) | 6.11 (0.24) | 8.27 (0.28) | 85.9 (1.2) | 4.71 (7.9) | 15.2 (1.6) | 34.3 (1.4) | 12.7 (0.39) | 13.7 (0.43) |
| __gnu_parallel::sort | 55.7 (0.93) | 8.25 (14) | 5.46 (0.67) | 19.2 (0.8) | 43.2 (1.7) | 28.4 (0.95) | 64.7 (0.94) | 10.3 (17) | 6.76 (0.72) | 20.4 (0.83) | 54.3 (1.6) | 29.8 (0.94) |
| ips4o::parallel::sort | 21 (0.35) | 0.271 (0.45) | 0.412 (0.051) | 3.51 (0.15) | 17.5 (0.69) | 21.1 (0.71) | 23.3 (0.34) | 0.278 (0.47) | 0.54 (0.058) | 4.1 (0.17) | 19.9 (0.61) | 23.3 (0.73) |
| ips2ra::parallel::sort | 12.6 (0.21) | 5.17 (8.6) | 5.8 (0.71) | 1.93 (0.08) | 6.67 (0.26) | 8.2 (0.27) | 19.7 (0.29) | 5.62 (9.5) | 6.37 (0.68) | 2.72 (0.11) | 7.34 (0.22) | 9.26 (0.29) |
| ff_DC mergesort (ADS leaves) | 16.3 (0.27) | 5.15 (8.5) | 4.98 (0.61) | 6.02 (0.25) | 5.18 (0.21) | 6.77 (0.23) | 18.7 (0.27) | 6.93 (12) | 6.75 (0.72) | 7.62 (0.31) | 6.8 (0.21) | 8.36 (0.26) |
| parlay::sort_inplace | 61.8 (1) | 33.6 (56) | 36.5 (4.5) | 11.2 (0.46) | 41.7 (1.6) | 47.6 (1.6) | 63.6 (0.93) | 32.2 (54) | 35.6 (3.8) | 12 (0.49) | 40.2 (1.2) | 46 (1.5) |
| parlay::integer_sort_inplace | 15 (0.25) | 6.49 (11) | 6.41 (0.79) | 3.31 (0.14) | 6.61 (0.26) | 6.95 (0.23) | 14.8 (0.22) | 8.91 (15) | 8.64 (0.92) | 3.57 (0.14) | 9.68 (0.29) | 8.98 (0.28) |

**parallel sort double t1** (noise A/A at most 3%)

| | random, n = 1000000 | sorted, n = 1000000 | reversed, n = 1000000 | few, n = 1000000 | organ, n = 1000000 | runs16, n = 1000000 | random, n = 10000000 | sorted, n = 10000000 | reversed, n = 10000000 | few, n = 10000000 | organ, n = 10000000 | runs16, n = 10000000 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| tbb::parallel_sort | 83.6 | 0.572 | 8.68 | 29.9 | 31.4 | 41.6 | 97.4 | 0.582 | 9.74 | 30.7 | 41.5 | 43.5 |
| ADS::sort pool | 5.89 (0.07) | 0.142 (0.25) | 0.218 (0.025) | 1.14 (0.038) | 0.757 (0.024) | 2.93 (0.07) | 6.92 (0.071) | 0.222 (0.38) | 0.266 (0.027) | 1.33 (0.043) | 3.05 (0.074) | 5.16 (0.12) |
| ADS::sort FastFlow | 5.84 (0.07) | 0.13 (0.23) | 0.159 (0.018) | 1.13 (0.038) | 0.75 (0.024) | 2.89 (0.07) | 6.92 (0.071) | 0.223 (0.38) | 0.263 (0.027) | 1.32 (0.043) | 3.05 (0.074) | 5.16 (0.12) |
| ADS::sort OpenMP | 5.86 (0.07) | 0.143 (0.25) | 0.197 (0.023) | 1.15 (0.038) | 0.76 (0.024) | 2.96 (0.071) | 6.91 (0.071) | 0.222 (0.38) | 0.265 (0.027) | 1.32 (0.043) | 3.05 (0.074) | 5.16 (0.12) |
| ADS::sort TBB | 5.85 (0.07) | 0.145 (0.25) | 0.199 (0.023) | 1.14 (0.038) | 0.756 (0.024) | 2.9 (0.07) | 6.93 (0.071) | 0.223 (0.38) | 0.263 (0.027) | 1.33 (0.043) | 3.05 (0.074) | 5.16 (0.12) |
| ADS::learnedSort pool | 5.85 (0.07) | 0.142 (0.25) | 0.21 (0.024) | 1.13 (0.038) | 0.759 (0.024) | 3.11 (0.075) | 6.91 (0.071) | 0.223 (0.38) | 0.263 (0.027) | 1.33 (0.043) | 3.05 (0.074) | 5.16 (0.12) |
| ADS::sort (sequential) | 5.85 (0.07) | 0.143 (0.25) | 0.195 (0.022) | 1.14 (0.038) | 0.753 (0.024) | 2.93 (0.07) | 6.92 (0.071) | 0.222 (0.38) | 0.263 (0.027) | 1.33 (0.043) | 3.04 (0.073) | 5.14 (0.12) |
| std::sort(par) | 95 (1.1) | 3.84 (6.7) | 7.37 (0.85) | 33 (1.1) | 6.38 (0.2) | 8.09 (0.19) | 118 (1.2) | 4.37 (7.5) | 15.6 (1.6) | 41.7 (1.4) | 12.6 (0.3) | 13 (0.3) |
| __gnu_parallel::sort | 82.7 (0.99) | 8.02 (14) | 6.21 (0.72) | 27.2 (0.91) | 54.8 (1.7) | 40.2 (0.97) | 96.3 (0.99) | 9.72 (17) | 7.36 (0.76) | 28.5 (0.93) | 68.1 (1.6) | 41.8 (0.96) |
| ips4o::parallel::sort | 27.5 (0.33) | 0.325 (0.57) | 0.41 (0.047) | 4.58 (0.15) | 22.7 (0.72) | 27.4 (0.66) | 30.2 (0.31) | 0.331 (0.57) | 0.524 (0.054) | 5.09 (0.17) | 25.4 (0.61) | 30 (0.69) |
| ff_DC mergesort (ADS leaves) | 16.1 (0.19) | 2.08 (3.6) | 2.03 (0.23) | 3.44 (0.11) | 2.22 (0.071) | 3.82 (0.092) | 21.3 (0.22) | 6.75 (12) | 6.76 (0.69) | 7.96 (0.26) | 6.79 (0.16) | 8.44 (0.19) |
| parlay::sort_inplace | 83.9 (1) | 37.5 (66) | 40.6 (4.7) | 11.7 (0.39) | 49.9 (1.6) | 59.4 (1.4) | 84.7 (0.87) | 34.7 (60) | 38.9 (4) | 12.4 (0.4) | 46 (1.1) | 56.4 (1.3) |

**parallel sort string t1** (noise A/A at most 5%)

| | random, n = 100000 | sorted, n = 100000 | reversed, n = 100000 | few, n = 100000 | organ, n = 100000 | runs16, n = 100000 | random, n = 1000000 | sorted, n = 1000000 | reversed, n = 1000000 | few, n = 1000000 | organ, n = 1000000 | runs16, n = 1000000 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| tbb::parallel_sort | 163 | 147 | 152 | 100 | 147 | 152 | 222 | 209 | 208 | 138 | 204 | 216 |
| ADS::sort pool | 18.6 (0.11) | 18.5 (0.13) | 18.5 (0.12) | 11.9 (0.12) | 22.6 (0.15) | 18.5 (0.12) | 35.3 (0.16) | 42.2 (0.2) | 26.4 (0.13) | 23.2 (0.17) | 44.2 (0.22) | 31.3 (0.15) |
| ADS::sort FastFlow | 18.8 (0.11) | 18.5 (0.13) | 18.7 (0.12) | 11.9 (0.12) | 22.6 (0.15) | 18.8 (0.12) | 35.4 (0.16) | 42.3 (0.2) | 26.5 (0.13) | 23.2 (0.17) | 45.5 (0.22) | 31.3 (0.15) |
| ADS::sort OpenMP | 18.6 (0.11) | 18.4 (0.12) | 18.5 (0.12) | 12 (0.12) | 22.3 (0.15) | 18.4 (0.12) | 35.2 (0.16) | 41.9 (0.2) | 26.7 (0.13) | 23.1 (0.17) | 44.3 (0.22) | 31 (0.14) |
| ADS::sort TBB | 18.6 (0.11) | 18.4 (0.12) | 18.5 (0.12) | 11.9 (0.12) | 22.6 (0.15) | 18.5 (0.12) | 35.1 (0.16) | 43 (0.21) | 26.6 (0.13) | 23.3 (0.17) | 44.9 (0.22) | 31 (0.14) |
| ADS::sort (sequential) | 18.6 (0.11) | 18.4 (0.12) | 18.5 (0.12) | 12.1 (0.12) | 22.5 (0.15) | 18.5 (0.12) | 34.9 (0.16) | 42.7 (0.2) | 26.7 (0.13) | 23.5 (0.17) | 44.1 (0.22) | 30.9 (0.14) |
| std::sort(par) | 189 (1.2) | 126 (0.85) | 128 (0.85) | 113 (1.1) | 132 (0.9) | 137 (0.9) | 289 (1.3) | 195 (0.93) | 180 (0.87) | 129 (0.94) | 194 (0.95) | 205 (0.95) |
| __gnu_parallel::sort | 164 (1) | 150 (1) | 156 (1) | 97.9 (0.98) | 159 (1.1) | 156 (1) | 246 (1.1) | 220 (1.1) | 240 (1.2) | 153 (1.1) | 234 (1.1) | 241 (1.1) |
| ips4o::parallel::sort | 114 (0.7) | 111 (0.76) | 112 (0.74) | 37 (0.37) | 114 (0.78) | 114 (0.75) | 150 (0.68) | 144 (0.69) | 139 (0.67) | 38 (0.28) | 144 (0.71) | 146 (0.68) |
| ff_DC mergesort (ADS leaves) | 130 (0.8) | 120 (0.82) | 121 (0.8) | 115 (1.2) | 121 (0.83) | 129 (0.85) | 149 (0.67) | 133 (0.63) | 135 (0.65) | 114 (0.83) | 135 (0.66) | 136 (0.63) |
| parlay::sort_inplace | 184 (1.1) | 173 (1.2) | 174 (1.1) | 76.8 (0.77) | 173 (1.2) | 178 (1.2) | 237 (1.1) | 209 (1) | 219 (1.1) | 92.2 (0.67) | 217 (1.1) | 221 (1) |

**parallel stableSort uint64 t1** (noise A/A at most 2%)

| | random, n = 1000000 | sorted, n = 1000000 | reversed, n = 1000000 | few, n = 1000000 | organ, n = 1000000 | runs16, n = 1000000 | random, n = 10000000 | sorted, n = 10000000 | reversed, n = 10000000 | few, n = 10000000 | organ, n = 10000000 | runs16, n = 10000000 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| std::stable_sort(par) | 68.7 | 4.35 | 11.2 | 30.3 | 8.57 | 8.6 | 87.4 | 4.23 | 19.1 | 38.3 | 14.4 | 13.2 |
| ff_DC mergesort (ADS leaves) | 13.2 (0.19) | 2.33 (0.54) | 2.07 (0.18) | 3.02 (0.1) | 2.22 (0.26) | 3.86 (0.45) | 18.7 (0.21) | 6.9 (1.6) | 6.8 (0.36) | 7.64 (0.2) | 6.82 (0.47) | 8.36 (0.64) |
| parlay::integer_sort_inplace | 14.9 (0.22) | 6.5 (1.5) | 6.4 (0.57) | 3.32 (0.11) | 6.61 (0.77) | 6.97 (0.81) | 14.8 (0.17) | 8.91 (2.1) | 8.65 (0.45) | 3.57 (0.093) | 9.68 (0.67) | 8.96 (0.68) |
| ADS::stableSort pool | 5.71 (0.083) | 0.124 (0.029) | 0.157 (0.014) | 0.786 (0.026) | 0.766 (0.089) | 2.62 (0.3) | 6.78 (0.078) | 0.224 (0.053) | 0.264 (0.014) | 1.03 (0.027) | 3.07 (0.21) | 4.9 (0.37) |
| ADS::stableSort FastFlow | 5.72 (0.083) | 0.14 (0.032) | 0.21 (0.019) | 0.806 (0.027) | 0.779 (0.091) | 2.61 (0.3) | 6.78 (0.078) | 0.223 (0.053) | 0.262 (0.014) | 1.02 (0.027) | 3.07 (0.21) | 4.88 (0.37) |
| ADS::stableSort OpenMP | 5.72 (0.083) | 0.139 (0.032) | 0.193 (0.017) | 0.811 (0.027) | 0.775 (0.09) | 2.62 (0.3) | 6.8 (0.078) | 0.224 (0.053) | 0.262 (0.014) | 1.03 (0.027) | 3.07 (0.21) | 4.88 (0.37) |
| ADS::stableSort TBB | 5.71 (0.083) | 0.123 (0.028) | 0.159 (0.014) | 0.781 (0.026) | 0.765 (0.089) | 2.62 (0.3) | 6.78 (0.078) | 0.224 (0.053) | 0.263 (0.014) | 1.03 (0.027) | 3.06 (0.21) | 4.88 (0.37) |
| ADS::learnedStableSort pool | 5.72 (0.083) | 0.124 (0.029) | 0.156 (0.014) | 0.783 (0.026) | 0.766 (0.089) | 2.61 (0.3) | 6.78 (0.078) | 0.223 (0.053) | 0.263 (0.014) | 1.03 (0.027) | 3.07 (0.21) | 4.91 (0.37) |
| ADS::stableSort (sequential) | 5.7 (0.083) | 0.137 (0.032) | 0.196 (0.018) | 0.811 (0.027) | 0.776 (0.091) | 2.61 (0.3) | 6.78 (0.078) | 0.223 (0.053) | 0.262 (0.014) | 1.02 (0.027) | 3.06 (0.21) | 4.87 (0.37) |
| __gnu_parallel::stable_sort | 65.2 (0.95) | 7.76 (1.8) | 11.5 (1) | 28.7 (0.95) | 10.5 (1.2) | 8.81 (1) | 79.8 (0.91) | 12.8 (3) | 17.8 (0.93) | 33.6 (0.88) | 15.7 (1.1) | 13.5 (1) |
| parlay::stable_sort_inplace | 81.8 (1.2) | 20.4 (4.7) | 32.5 (2.9) | 39.6 (1.3) | 27.2 (3.2) | 23.1 (2.7) | 99.2 (1.1) | 23.5 (5.6) | 38.2 (2) | 42.8 (1.1) | 31.5 (2.2) | 26.1 (2) |

**parallel stableSort double t1** (noise A/A at most 2%)

| | random, n = 1000000 | sorted, n = 1000000 | reversed, n = 1000000 | few, n = 1000000 | organ, n = 1000000 | runs16, n = 1000000 | random, n = 10000000 | sorted, n = 10000000 | reversed, n = 10000000 | few, n = 10000000 | organ, n = 10000000 | runs16, n = 10000000 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| std::stable_sort(par) | 93.4 | 4.5 | 11.3 | 37 | 8.64 | 8.54 | 116 | 4.35 | 19.2 | 44.8 | 14.4 | 13 |
| ff_DC mergesort (ADS leaves) | 16.1 (0.17) | 2.03 (0.45) | 2.07 (0.18) | 3.45 (0.093) | 2.22 (0.26) | 3.79 (0.44) | 21.4 (0.18) | 6.78 (1.6) | 6.8 (0.35) | 7.98 (0.18) | 6.8 (0.47) | 8.44 (0.65) |
| ADS::stableSort pool | 5.92 (0.063) | 0.126 (0.028) | 0.16 (0.014) | 1.21 (0.033) | 0.747 (0.087) | 2.91 (0.34) | 7.13 (0.061) | 0.223 (0.051) | 0.264 (0.014) | 1.52 (0.034) | 3.05 (0.21) | 5.15 (0.4) |
| ADS::stableSort FastFlow | 5.95 (0.064) | 0.145 (0.032) | 0.213 (0.019) | 1.23 (0.033) | 0.76 (0.088) | 3.11 (0.36) | 7.12 (0.061) | 0.223 (0.051) | 0.263 (0.014) | 1.53 (0.034) | 3.05 (0.21) | 5.14 (0.39) |
| ADS::stableSort OpenMP | 5.95 (0.064) | 0.143 (0.032) | 0.196 (0.017) | 1.24 (0.034) | 0.756 (0.088) | 3.12 (0.37) | 7.14 (0.061) | 0.222 (0.051) | 0.262 (0.014) | 1.53 (0.034) | 3.05 (0.21) | 5.16 (0.4) |
| ADS::stableSort TBB | 5.93 (0.064) | 0.126 (0.028) | 0.163 (0.014) | 1.22 (0.033) | 0.743 (0.086) | 2.89 (0.34) | 7.13 (0.061) | 0.222 (0.051) | 0.263 (0.014) | 1.53 (0.034) | 3.04 (0.21) | 5.15 (0.4) |
| ADS::learnedStableSort pool | 5.93 (0.064) | 0.128 (0.028) | 0.16 (0.014) | 1.22 (0.033) | 0.746 (0.086) | 2.92 (0.34) | 7.12 (0.061) | 0.221 (0.051) | 0.265 (0.014) | 1.53 (0.034) | 3.05 (0.21) | 5.16 (0.4) |
| ADS::stableSort (sequential) | 5.93 (0.064) | 0.142 (0.032) | 0.202 (0.018) | 1.23 (0.033) | 0.753 (0.087) | 2.89 (0.34) | 7.12 (0.061) | 0.222 (0.051) | 0.263 (0.014) | 1.52 (0.034) | 3.04 (0.21) | 5.15 (0.4) |
| __gnu_parallel::stable_sort | 88.9 (0.95) | 8.09 (1.8) | 11.2 (1) | 34.7 (0.94) | 9.65 (1.1) | 8.8 (1) | 107 (0.92) | 12.8 (2.9) | 17.6 (0.92) | 39.5 (0.88) | 15.4 (1.1) | 13.4 (1) |
| parlay::stable_sort_inplace | 110 (1.2) | 20.8 (4.6) | 36.4 (3.2) | 57.4 (1.6) | 29.2 (3.4) | 23.1 (2.7) | 133 (1.1) | 23.6 (5.4) | 45 (2.3) | 64.3 (1.4) | 34.9 (2.4) | 26.1 (2) |

**parallel stableSort string t1** (noise A/A at most 12%)

| | random, n = 100000 | sorted, n = 100000 | reversed, n = 100000 | few, n = 100000 | organ, n = 100000 | runs16, n = 100000 | random, n = 1000000 | sorted, n = 1000000 | reversed, n = 1000000 | few, n = 1000000 | organ, n = 1000000 | runs16, n = 1000000 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| std::stable_sort(par) | 186 | 91.2 | 96.7 | 116 | 96.2 | 106 | 292 | 145 | 161 | 132 | 160 | 174 |
| ff_DC mergesort (ADS leaves) | 131 (0.7) | 121 (1.3) | 120 (1.2) | 115 (0.99) | 122 (1.3) | 126 (1.2) | 149 (0.51) | 133 (0.91) | 137 (0.85) | 115 (0.87) | 134 (0.84) | 135 (0.78) |
| ADS::stableSort pool | 18.6 (0.1) | 18.4 (0.2) | 18.5 (0.19) | 11.9 (0.1) | 22.5 (0.23) | 18.5 (0.17) | 35 (0.12) | 26.8 (0.18) | 26.2 (0.16) | 23.1 (0.17) | 45.5 (0.29) | 30.9 (0.18) |
| ADS::stableSort FastFlow | 18.6 (0.1) | 18.5 (0.2) | 18.5 (0.19) | 11.9 (0.1) | 22.6 (0.23) | 18.5 (0.17) | 35 (0.12) | 26.7 (0.18) | 26.3 (0.16) | 23.2 (0.18) | 46.1 (0.29) | 31 (0.18) |
| ADS::stableSort OpenMP | 18.7 (0.1) | 18.5 (0.2) | 18.5 (0.19) | 11.8 (0.1) | 22.3 (0.23) | 18.5 (0.17) | 34.9 (0.12) | 26.3 (0.18) | 26.3 (0.16) | 23 (0.17) | 43.3 (0.27) | 30.9 (0.18) |
| ADS::stableSort TBB | 18.5 (0.099) | 18.3 (0.2) | 18.4 (0.19) | 11.8 (0.1) | 22.6 (0.23) | 18.5 (0.17) | 35.2 (0.12) | 26.8 (0.18) | 26.4 (0.16) | 23.1 (0.17) | 46.7 (0.29) | 31 (0.18) |
| ADS::stableSort (sequential) | 18.5 (0.1) | 18.4 (0.2) | 18.5 (0.19) | 11.9 (0.1) | 22.3 (0.23) | 18.5 (0.17) | 35.1 (0.12) | 26.1 (0.18) | 26.6 (0.17) | 23.1 (0.18) | 47.1 (0.3) | 31 (0.18) |
| __gnu_parallel::stable_sort | 177 (0.95) | 75.1 (0.82) | 77.3 (0.8) | 104 (0.9) | 78 (0.81) | 90 (0.85) | 318 (1.1) | 176 (1.2) | 165 (1) | 225 (1.7) | 157 (0.98) | 186 (1.1) |
| parlay::stable_sort_inplace | 200 (1.1) | 111 (1.2) | 123 (1.3) | 123 (1.1) | 120 (1.2) | 129 (1.2) | 308 (1.1) | 177 (1.2) | 198 (1.2) | 135 (1) | 179 (1.1) | 195 (1.1) |

**parallel reduce t1** (noise A/A at most 1%)

| | uint64, n = 1000000 | uint64, n = 10000000 |
|---|---|---|
| tbb::parallel_reduce | 0.102 | 0.209 |
| ADS::parallelReduce pool | 0.0927 (0.91) | 0.212 (1) |
| ADS::parallelReduce FastFlow | 0.0934 (0.92) | 0.211 (1) |
| ADS::parallelReduce OpenMP | 0.0993 (0.98) | 0.212 (1) |
| ADS::parallelReduce TBB | 0.1 (0.98) | 0.211 (1) |
| std::reduce(par) | 0.154 (1.5) | 0.217 (1) |
| omp reduction | 0.0874 (0.86) | 0.206 (0.99) |
| parlay::reduce | 0.0979 (0.96) | 0.208 (0.99) |
| ff::ParallelForReduce | 0.0864 (0.85) | 0.205 (0.98) |

**parallel scan t1** (noise A/A at most 1%)

| | uint64, n = 1000000 | uint64, n = 10000000 |
|---|---|---|
| tbb::parallel_scan | 0.419 | 0.417 |
| ADS::parallelInclusiveScan pool | 0.416 (0.99) | 0.422 (1) |
| ADS::parallelInclusiveScan FastFlow | 0.415 (0.99) | 0.422 (1) |
| ADS::parallelInclusiveScan OpenMP | 0.413 (0.99) | 0.417 (1) |
| ADS::parallelInclusiveScan TBB | 0.417 (1) | 0.422 (1) |
| std::inclusive_scan(par) | 0.316 (0.76) | 0.323 (0.77) |
| omp scan | 0.466 (1.1) | 0.584 (1.4) |
| parlay::scan_inclusive_inplace | 0.45 (1.1) | 0.568 (1.4) |

**parallel map t1** (noise A/A at most 1%)

| | uint64, n = 1000000 | uint64, n = 10000000 |
|---|---|---|
| tbb::parallel_for | 0.194 | 0.305 |
| ADS::parallelForBlocks pool | 0.148 (0.77) | 0.257 (0.84) |
| ADS::parallelForBlocks FastFlow | 0.148 (0.77) | 0.257 (0.84) |
| ADS::parallelForBlocks OpenMP | 0.148 (0.76) | 0.256 (0.84) |
| ADS::parallelForBlocks TBB | 0.148 (0.76) | 0.256 (0.84) |
| std::for_each(par) | 0.147 (0.76) | 0.266 (0.87) |
| omp for | 0.144 (0.75) | 0.265 (0.87) |
| parlay::parallel_for | 0.878 (4.5) | 0.889 (2.9) |
| ff::ParallelFor | 0.751 (3.9) | 0.753 (2.5) |

**parallel merge t1** (noise A/A at most 1%)

| | k4, n = 1000000 | k64, n = 1000000 | k4, n = 10000000 | k64, n = 10000000 |
|---|---|---|---|---|
| __gnu_parallel::stable_multiway_merge | 5.21 | 33.6 | 5.21 | 33.2 |
| ADS::multiwayMerge pool | 4.66 (0.89) | 14.3 (0.43) | 4.68 (0.9) | 14.3 (0.43) |
| ADS::multiwayMerge FastFlow | 4.66 (0.89) | 14.3 (0.43) | 4.69 (0.9) | 14.3 (0.43) |
| ADS::multiwayMerge OpenMP | 4.65 (0.89) | 14.3 (0.43) | 4.69 (0.9) | 14.3 (0.43) |
| ADS::multiwayMerge TBB | 4.66 (0.89) | 14.3 (0.43) | 4.69 (0.9) | 14.3 (0.43) |
| ADS::multiwayMerge (sequential) | 4.66 (0.89) | 14.3 (0.43) | 4.69 (0.9) | 14.3 (0.43) |
| tlx::stable_parallel_multiway_merge | 5.21 (1) | 29.4 (0.87) | 5.22 (1) | 29.2 (0.88) |

**parallel spmv t1** (noise A/A at most 2%)

| | uniform, n = 799972 | powerlaw, n = 1131591 | uniform, n = 7999971 | powerlaw, n = 11315130 |
|---|---|---|---|---|
| tbb::parallel_for rows | 0.91 | 1.28 | 1.61 | 1.88 |
| Eigen::SparseMatrix | 1.1 (1.2) | 1.52 (1.2) | 2.04 (1.3) | 2.25 (1.2) |
| ADS::CsrMatrix pool | 0.722 (0.79) | 1.06 (0.83) | 1.38 (0.86) | 1.66 (0.88) |
| ADS::CsrMatrix FastFlow | 0.719 (0.79) | 1.05 (0.82) | 1.37 (0.85) | 1.63 (0.87) |
| ADS::CsrMatrix OpenMP | 0.721 (0.79) | 1.05 (0.82) | 1.32 (0.82) | 1.63 (0.87) |
| ADS::CsrMatrix TBB | 0.727 (0.8) | 1.07 (0.84) | 1.32 (0.82) | 1.66 (0.88) |
| ADS::SellMatrix pool | 0.726 (0.8) | 0.891 (0.7) | 1.46 (0.91) | 1.78 (0.95) |
| ADS::SellMatrix FastFlow | 0.733 (0.81) | 0.889 (0.69) | 1.52 (0.94) | 1.77 (0.94) |
| ADS::SellMatrix OpenMP | 0.732 (0.8) | 0.889 (0.69) | 1.5 (0.93) | 1.78 (0.95) |
| ADS::SellMatrix TBB | 0.737 (0.81) | 0.891 (0.7) | 1.54 (0.96) | 1.76 (0.94) |
| ADS::CsrMatrix merge pool | 0.721 (0.79) | 1.06 (0.83) | 1.38 (0.86) | 1.65 (0.88) |
| ADS::CsrMatrix merge FastFlow | 0.714 (0.78) | 1.06 (0.83) | 1.38 (0.86) | 1.66 (0.88) |
| ADS::CsrMatrix merge OpenMP | 0.717 (0.79) | 1.06 (0.83) | 1.38 (0.86) | 1.68 (0.89) |
| ADS::CsrMatrix merge TBB | 0.719 (0.79) | 1.06 (0.83) | 1.38 (0.86) | 1.65 (0.88) |
| ADS::SellMatrix merge pool | 0.73 (0.8) | 0.884 (0.69) | 1.5 (0.93) | 1.8 (0.96) |
| ADS::SellMatrix merge FastFlow | 0.729 (0.8) | 0.89 (0.7) | 1.52 (0.94) | 1.8 (0.96) |
| ADS::SellMatrix merge OpenMP | 0.729 (0.8) | 0.891 (0.7) | 1.52 (0.94) | 1.79 (0.95) |
| ADS::SellMatrix merge TBB | 0.723 (0.79) | 0.881 (0.69) | 1.4 (0.87) | 1.69 (0.9) |
| ADS::CsrMatrix (sequential) | 0.714 (0.78) | 1.06 (0.83) | 1.4 (0.87) | 1.7 (0.9) |
| ADS::SellMatrix (sequential) | 0.733 (0.81) | 0.889 (0.69) | 1.48 (0.92) | 1.78 (0.95) |
| omp for rows | 0.863 (0.95) | 1.16 (0.91) | 1.56 (0.97) | 1.76 (0.94) |
| parlay::parallel_for rows | 0.88 (0.97) | 1.13 (0.88) | 1.56 (0.97) | 1.75 (0.93) |

**parallel gemm t1** (noise A/A at most 0%)

| | double, n = 1073741824 | double, n = 8589934592 |
|---|---|---|
| OpenBLAS dgemm | 0.0358 | 0.0359 |
| ADS::gemm pool | 0.0358 (1) | 0.0358 (1) |
| ADS::gemm FastFlow | 0.0359 (1) | 0.0359 (1) |
| ADS::gemm OpenMP | 0.0358 (1) | 0.0359 (1) |
| ADS::gemm TBB | 0.0359 (1) | 0.0359 (1) |
| ADS::gemm (sequential) | 0.0359 (1) | 0.0359 (1) |
| Eigen::Matrix | 0.045 (1.3) | 0.0446 (1.2) |

**parallel bfs t1** (noise A/A at most 0%)

| | uniform, n = 2097108 | kronecker, n = 2096224 | uniform, n = 16777176 | kronecker, n = 16775310 |
|---|---|---|---|---|
| gapbs DOBFS | 0.478 | 0.37 | 0.778 | 0.409 |
| parlay BFS_ligra | 0.976 (2) | 1.03 (2.8) | 2.55 (3.3) | 1.2 (2.9) |
| ADS::bfsDistances pool | 0.571 (1.2) | 0.429 (1.2) | 0.811 (1) | 0.483 (1.2) |
| ADS::bfsDistances FastFlow | 0.544 (1.1) | 0.409 (1.1) | 0.817 (1) | 0.453 (1.1) |
| ADS::bfsDistances OpenMP | 0.522 (1.1) | 0.387 (1) | 0.8 (1) | 0.432 (1.1) |
| ADS::bfsDistances TBB | 0.513 (1.1) | 0.407 (1.1) | 0.803 (1) | 0.464 (1.1) |
| ADS::bfsDistances (sequential) | 0.466 (0.97) | 0.36 (0.97) | 0.789 (1) | 0.404 (0.99) |

**parallel bfs-insert t1** (no A/A run: the noise is that of the other tables)

| | uniform, n = 2097236 | kronecker, n = 2096352 | uniform, n = 16778200 | kronecker, n = 16776334 |
|---|---|---|---|---|
| gapbs DOBFS | 0.478 | 0.372 | 0.791 | 0.427 |
| ADS::bfsDistances pool | 0.57 (1.2) | 0.431 (1.2) | 0.808 (1) | 0.495 (1.2) |
| ADS::bfsDistances FastFlow | 0.55 (1.2) | 0.409 (1.1) | 0.819 (1) | 0.471 (1.1) |
| ADS::bfsDistances OpenMP | 0.52 (1.1) | 0.386 (1) | 0.793 (1) | 0.443 (1) |
| ADS::bfsDistances TBB | 0.513 (1.1) | 0.408 (1.1) | 0.81 (1) | 0.468 (1.1) |
| ADS::bfsInsertArcs pool | 0.0009 (0.0019) | 0.0004 (0.0011) | 0.0003 (0.00038) | 0.0005 (0.0012) |
| ADS::bfsInsertArcs FastFlow | 0.0009 (0.0019) | 0.0004 (0.0011) | 0.0003 (0.00038) | 0.0005 (0.0012) |
| ADS::bfsInsertArcs OpenMP | 0.001 (0.0021) | 0.0004 (0.0011) | 0.0003 (0.00038) | 0.0005 (0.0012) |
| ADS::bfsInsertArcs TBB | 0.0009 (0.0019) | 0.0004 (0.0011) | 0.0003 (0.00038) | 0.0005 (0.0012) |

**parallel cc t1** (noise A/A at most 1%)

| | uniform, n = 2097108 | kronecker, n = 2096224 | uniform, n = 16777176 | kronecker, n = 16775310 |
|---|---|---|---|---|
| gapbs Afforest | 1.01 | 1.04 | 1.17 | 1.32 |
| gapbs ShiloachVishkin | 2.2 (2.2) | 3.65 (3.5) | 3.2 (2.7) | 4.05 (3.1) |
| ADS::connectedComponents pool | 0.522 (0.52) | 1.11 (1.1) | 0.714 (0.61) | 1.32 (1) |
| ADS::connectedComponents FastFlow | 0.546 (0.54) | 1.11 (1.1) | 0.723 (0.62) | 1.32 (1) |
| ADS::connectedComponents OpenMP | 0.529 (0.52) | 1.1 (1.1) | 0.718 (0.61) | 1.31 (0.99) |
| ADS::connectedComponents TBB | 0.536 (0.53) | 1.09 (1) | 0.718 (0.61) | 1.3 (0.98) |
| ADS::connectedComponents (sequential) | 0.503 (0.5) | 1.04 (1) | 0.691 (0.59) | 1.25 (0.95) |

**parallel bcc t1** (noise A/A at most 1%)

| | uniform, n = 2097108 | kronecker, n = 2096224 | sparse, n = 262138 | grid, n = 182414 | uniform, n = 33554382 | kronecker, n = 33552010 | sparse, n = 4194288 | grid, n = 2932324 |
|---|---|---|---|---|---|---|---|---|
| ADS::biconnectedComponents pool | 4.53 | 5.89 | 47 | 74 | 8.39 | 8.62 | 75.8 | 117 |
| FAST-BCC | 16.4 (3.6) | 11.5 (1.9) | 87.9 (1.9) | 127 (1.7) | 23.6 (2.8) | 15.3 (1.8) | 124 (1.6) | 198 (1.7) |
| ADS::biconnectedComponents FastFlow | 4.51 (1) | 5.87 (1) | 47.3 (1) | 74.4 (1) | 7.7 (0.92) | 8.56 (0.99) | 76.3 (1) | 120 (1) |
| ADS::biconnectedComponents OpenMP | 4.58 (1) | 5.95 (1) | 47.9 (1) | 75.6 (1) | 8.76 (1) | 8.81 (1) | 80.8 (1.1) | 126 (1.1) |
| ADS::biconnectedComponents TBB | 4.71 (1) | 5.94 (1) | 48.2 (1) | 75.9 (1) | 8.87 (1.1) | 8.7 (1) | 80.9 (1.1) | 126 (1.1) |
| ADS::biconnectedComponents (Hopcroft-Tarjan) | 4.39 (0.97) | 3.97 (0.67) | 18.1 (0.39) | 21.7 (0.29) | 11.6 (1.4) | 8.19 (0.95) | 39.5 (0.52) | 44 (0.37) |

**parallel sssp t1** (noise A/A at most 2%)

| | uniform, n = 2097108 | kronecker, n = 2096224 | grid, n = 261120 | uniform, n = 33554382 | kronecker, n = 33552010 | grid, n = 4190208 |
|---|---|---|---|---|---|---|
| ADS::deltaStepping pool | 4.56 | 3.84 | 12.4 | 12 | 6.15 | 28.4 |
| gapbs DeltaStep | 4.8 (1.1) | 5.08 (1.3) | 11.6 (0.94) | 15.3 (1.3) | 12.5 (2) | 25.6 (0.9) |
| parlay bucketed_dijkstra | 7.71 (1.7) | 4.97 (1.3) | 3.57e+03 (2.9e+02) | 11.8 (0.99) | 6.36 (1) | 6.33e+03 (2.2e+02) |
| ADS::deltaStepping FastFlow | 4.42 (0.97) | 3.73 (0.97) | 12.3 (1) | 11.8 (0.98) | 6.25 (1) | 28.6 (1) |
| ADS::deltaStepping OpenMP | 4.47 (0.98) | 3.8 (0.99) | 12.3 (0.99) | 11.8 (0.99) | 6.18 (1) | 28.6 (1) |
| ADS::deltaStepping TBB | 4.46 (0.98) | 3.77 (0.98) | 12.4 (1) | 11.9 (0.99) | 6.32 (1) | 28.5 (1) |
| ADS::rhoStepping pool | 22 (4.8) | 5.57 (1.5) | 163 (13) | 72.7 (6.1) | 10.3 (1.7) | 94.8 (3.3) |
| ADS::rhoStepping FastFlow | 22.1 (4.8) | 5.56 (1.4) | 162 (13) | 73.4 (6.1) | 10.4 (1.7) | 94.9 (3.3) |
| ADS::rhoStepping OpenMP | 22.7 (5) | 5.55 (1.4) | 162 (13) | 72.2 (6) | 10.3 (1.7) | 94 (3.3) |
| ADS::rhoStepping TBB | 22.2 (4.9) | 5.6 (1.5) | 163 (13) | 72.2 (6) | 10.3 (1.7) | 94.9 (3.3) |
| ADS::deltaStepping interleaved pool | 4.43 (0.97) | 3.77 (0.98) | 11.5 (0.93) | 11.5 (0.96) | 6.09 (0.99) | 27.4 (0.96) |
| ADS::deltaStepping interleaved FastFlow | 4.47 (0.98) | 3.77 (0.98) | 11.6 (0.94) | 11.5 (0.96) | 5.87 (0.95) | 27.3 (0.96) |
| ADS::deltaStepping interleaved OpenMP | 4.42 (0.97) | 3.76 (0.98) | 11.5 (0.93) | 11.4 (0.95) | 6.14 (1) | 27 (0.95) |
| ADS::deltaStepping interleaved TBB | 4.44 (0.97) | 3.76 (0.98) | 11.5 (0.93) | 11.6 (0.96) | 5.94 (0.97) | 26.9 (0.95) |
| ADS::rhoStepping interleaved pool | 21.4 (4.7) | 5.44 (1.4) | 154 (12) | 69.6 (5.8) | 9.82 (1.6) | 89.1 (3.1) |
| ADS::rhoStepping interleaved FastFlow | 21.3 (4.7) | 5.42 (1.4) | 153 (12) | 70.5 (5.9) | 9.93 (1.6) | 88.8 (3.1) |
| ADS::rhoStepping interleaved OpenMP | 21.6 (4.7) | 5.42 (1.4) | 154 (12) | 69.7 (5.8) | 9.85 (1.6) | 89.6 (3.2) |
| ADS::rhoStepping interleaved TBB | 21.5 (4.7) | 5.43 (1.4) | 154 (12) | 70 (5.8) | 9.83 (1.6) | 89.1 (3.1) |
| ADS::johnson (sequential) | 9.56 (2.1) | 5.96 (1.6) | 29.7 (2.4) | 26.2 (2.2) | 13 (2.1) | 71.1 (2.5) |

**parallel build rank/select t1** (noise A/A at most 0%)

| | 50%, n = 64000000 | 50%, n = 640000000 |
|---|---|---|
| ADS::RankSelect pool | 0.0781 | 0.139 |
| ADS::RankSelect FastFlow | 0.078 (1) | 0.139 (1) |
| ADS::RankSelect OpenMP | 0.0798 (1) | 0.139 (1) |
| ADS::RankSelect TBB | 0.0781 (1) | 0.139 (1) |
| ADS::CompactRankSelect pool | 0.0057 (0.073) | 0.0675 (0.49) |
| ADS::CompactRankSelect FastFlow | 0.0057 (0.073) | 0.0671 (0.48) |
| ADS::CompactRankSelect OpenMP | 0.0058 (0.074) | 0.0667 (0.48) |
| ADS::CompactRankSelect TBB | 0.0057 (0.073) | 0.0671 (0.48) |
| ADS::RankSelect (sequential) | 0.0783 (1) | 0.139 (1) |
| ADS::CompactRankSelect (sequential) | 0.0057 (0.073) | 0.0695 (0.5) |
| sdsl rank_support_v5+select_support_mcl | 0.272 (3.5) | 0.341 (2.5) |

**parallel build wavelet matrix t1** (noise A/A at most 1%)

| | 8 bits, n = 1000000 | 16 bits, n = 1000000 | 32 bits, n = 1000000 | 8 bits, n = 10000000 | 16 bits, n = 10000000 | 32 bits, n = 10000000 |
|---|---|---|---|---|---|---|
| ADS::WaveletMatrix pool | 9.36 | 19.2 | 38.5 | 9.7 | 20.9 | 49.4 |
| ADS::WaveletMatrix FastFlow | 9.34 (1) | 19.3 (1) | 38.3 (1) | 9.71 (1) | 20.7 (0.99) | 49.4 (1) |
| ADS::WaveletMatrix OpenMP | 9.39 (1) | 19.2 (1) | 38.4 (1) | 9.79 (1) | 21.1 (1) | 49.7 (1) |
| ADS::WaveletMatrix TBB | 9.33 (1) | 19.2 (1) | 38.3 (1) | 9.7 (1) | 21 (1) | 49.2 (1) |
| ADS::WaveletMatrix narrow pool | 9.28 (0.99) | 19.2 (1) | 38.7 (1) | 9.5 (0.98) | 20.7 (0.99) | 49.5 (1) |
| ADS::WaveletMatrix narrow FastFlow | 9.3 (0.99) | 19.2 (1) | 38.6 (1) | 9.5 (0.98) | 20.8 (0.99) | 49.4 (1) |
| ADS::WaveletMatrix narrow OpenMP | 9.29 (0.99) | 19.2 (1) | 38.8 (1) | 9.51 (0.98) | 20.8 (0.99) | 49.7 (1) |
| ADS::WaveletMatrix narrow TBB | 9.23 (0.99) | 19.2 (1) | 38.6 (1) | 9.49 (0.98) | 20.9 (1) | 49.6 (1) |
| ADS::WaveletMatrix (sequential) | 9.29 (0.99) | 19.1 (1) | 38.4 (1) | 9.67 (1) | 20.8 (0.99) | 49.4 (1) |
| sdsl::wm_int | 93.3 (10) | 174 (9) | 340 (8.8) | 93.4 (9.6) | 175 (8.4) | 355 (7.2) |

**parallel build huffman wavelet tree t1** (noise A/A at most 0%)

| | 8 bits skewed, n = 1000000 | 16 bits, n = 1000000 | 8 bits skewed, n = 10000000 | 16 bits, n = 10000000 |
|---|---|---|---|---|
| ADS::HuffmanWaveletTree pool | 18.6 | 113 | 18.6 | 108 |
| ADS::HuffmanWaveletTree FastFlow | 18.6 (1) | 111 (0.98) | 18.6 (1) | 107 (0.99) |
| ADS::HuffmanWaveletTree OpenMP | 18.6 (1) | 111 (0.99) | 18.6 (1) | 106 (0.98) |
| ADS::HuffmanWaveletTree TBB | 18.6 (1) | 112 (0.99) | 18.6 (1) | 107 (0.99) |
| ADS::HuffmanWaveletTree (sequential) | 18.6 (1) | 112 (1) | 18.6 (1) | 108 (1) |
| sdsl::wt_huff_int | 22.7 (1.2) | 149 (1.3) | 22.9 (1.2) | 141 (1.3) |

**parallel lcp t1** (noise A/A at most 1%)

| | dna, n = 1000000 | words, n = 1000000 | dna, n = 4000000 | words, n = 4000000 |
|---|---|---|---|---|
| ADS::lcpArrayPhi pool | 9.11 | 7.7 | 10.4 | 9.16 |
| ADS::lcpArrayPhi FastFlow | 9.11 (1) | 7.71 (1) | 10.5 (1) | 9.01 (0.98) |
| ADS::lcpArrayPhi OpenMP | 9.11 (1) | 7.78 (1) | 10.7 (1) | 9.01 (0.98) |
| ADS::lcpArrayPhi TBB | 9.1 (1) | 7.7 (1) | 10.4 (1) | 8.99 (0.98) |
| ADS::lcpArrayPhi (sequential) | 9.1 (1) | 7.71 (1) | 10.5 (1) | 8.95 (0.98) |
| parlay lcp | 15.1 (1.7) | 14.9 (1.9) | 18 (1.7) | 17.5 (1.9) |

**parallel suffix array t1** (noise A/A at most 1%)

| | dna, n = 1000000 | words, n = 1000000 | dna, n = 4000000 | words, n = 4000000 |
|---|---|---|---|---|
| ADS::suffixArray pool | 9.12 | 14.6 | 9.35 | 15.8 |
| ADS::suffixArray FastFlow | 9.13 (1) | 14.7 (1) | 9.3 (0.99) | 15.9 (1) |
| ADS::suffixArray OpenMP | 9.14 (1) | 14.6 (1) | 9.27 (0.99) | 15.9 (1) |
| ADS::suffixArray TBB | 9.1 (1) | 14.6 (1) | 9.35 (1) | 15.9 (1) |
| ADS::suffixArray doubling OpenMP | 24.7 (2.7) | 29.3 (2) | 35.5 (3.8) | 44.4 (2.8) |
| ADS::suffixArray (sequential) | 9.09 (1) | 14.6 (1) | 9.32 (1) | 15.9 (1) |
| parlay suffix_array | 112 (12) | 111 (7.6) | 152 (16) | 133 (8.4) |
| libsais_omp | 14.3 (1.6) | 13.7 (0.94) | 14.7 (1.6) | 14.1 (0.89) |

**parallel filter t1** (noise A/A at most 0%)

| | uint64, n = 1000000 | uint64, n = 10000000 |
|---|---|---|
| ADS::filter pool | 4.42 | 4.52 |
| ADS::filter FastFlow | 4.3 (0.97) | 4.39 (0.97) |
| ADS::filter OpenMP | 5.14 (1.2) | 5.2 (1.2) |
| ADS::filter TBB | 5.32 (1.2) | 5.41 (1.2) |
| parlay::filter | 3.58 (0.81) | 3.59 (0.79) |

**parallel histogram t1** (noise A/A at most 5%)

| | 256, n = 1000000 | n, n = 1000000 | 256, n = 10000000 | n, n = 10000000 |
|---|---|---|---|---|
| ADS::histogram pool | 1.65 | 4.93 | 1.64 | 18.2 |
| ADS::histogram FastFlow | 1.64 (0.99) | 4.99 (1) | 1.62 (0.99) | 18.2 (1) |
| ADS::histogram OpenMP | 1.73 (1) | 4.93 (1) | 1.62 (0.99) | 18.2 (1) |
| ADS::histogram TBB | 1.68 (1) | 5.05 (1) | 1.62 (0.99) | 18.1 (0.99) |
| parlay::histogram_by_index | 3.67 (2.2) | 4.56 (0.92) | 0.541 (0.33) | 6.89 (0.38) |

**parallel integerSort t1** (noise A/A at most 0%)

| | pair, n = 1000000 | pair, n = 10000000 |
|---|---|---|
| ADS::integerSort pool | 7.84 | 15.7 |
| ADS::integerSort FastFlow | 8.45 (1.1) | 16.3 (1) |
| ADS::integerSort OpenMP | 7.83 (1) | 15.8 (1) |
| ADS::integerSort TBB | 7.88 (1) | 15.8 (1) |
| parlay::stable_integer_sort | 10.6 (1.4) | 14.9 (0.95) |

**parallel radixSortBy t1** (noise A/A at most 0%)

| | pair, n = 1000000 | pair, n = 10000000 |
|---|---|---|
| ADS::radixSortBy pool | 8.01 | 16.2 |
| parlay::stable_integer_sort | 10.6 (1.3) | 14.9 (0.92) |
| ADS::radixSortBy FastFlow | 7.97 (1) | 16.1 (0.99) |
| ADS::radixSortBy OpenMP | 8 (1) | 16.1 (1) |
| ADS::radixSortBy TBB | 8.09 (1) | 15.8 (0.98) |
| ADS::radixSortBy (sequential) | 7.1 (0.89) | 15.2 (0.94) |

**parallel radixSortSoA t1** (noise A/A at most 3%)

| | pair, n = 1000000 | pair, n = 10000000 |
|---|---|---|
| ADS::radixSortSoA pool | 12.8 | 34.6 |
| ADS::radixSortSoA FastFlow | 12.8 (1) | 35.3 (1) |
| ADS::radixSortSoA OpenMP | 12.6 (0.99) | 35.2 (1) |
| ADS::radixSortSoA TBB | 13.4 (1.1) | 36 (1) |
| ADS::radixSortSoA (sequential) | 8.02 (0.63) | 17.8 (0.51) |

**parallel eliasFano t1** (noise A/A at most 0%)

| | build, n = 1000000 | build, n = 10000000 |
|---|---|---|
| ADS::EliasFano pool | 2.68 | 6.35 |
| ADS::EliasFano FastFlow | 2.68 (1) | 6.35 (1) |
| ADS::EliasFano OpenMP | 2.67 (1) | 6.35 (1) |
| ADS::EliasFano TBB | 2.69 (1) | 6.33 (1) |
| ADS::EliasFano (sequential) | 3.32 (1.2) | 5 (0.79) |

**parallel groupByKey t1** (noise A/A at most 0%)

| | zipf, n = 1000000 | zipf, n = 10000000 |
|---|---|---|
| ADS::groupByKey pool | 37.2 | 69.8 |
| ADS::groupByKey FastFlow | 38.5 (1) | 72.2 (1) |
| ADS::groupByKey OpenMP | 38.7 (1) | 72.7 (1) |
| ADS::groupByKey TBB | 38.7 (1) | 72.3 (1) |
| parlay::group_by_key | 34.5 (0.93) | 33.2 (0.48) |

**parallel randomPermutation t1** (noise A/A at most 0%)

| | size_t, n = 1000000 | size_t, n = 10000000 |
|---|---|---|
| ADS::randomPermutation pool | 7.53 | 17.3 |
| ADS::randomPermutation FastFlow | 7.61 (1) | 17.2 (1) |
| ADS::randomPermutation OpenMP | 7.59 (1) | 17.2 (1) |
| ADS::randomPermutation TBB | 7.54 (1) | 17.6 (1) |
| parlay::random_permutation | 7.88 (1) | 9.22 (0.53) |

**parallel tokens t1** (noise A/A at most 1%)

| | words, n = 1000000 | words, n = 10000000 |
|---|---|---|
| ADS::tokens pool | 12.5 | 12.5 |
| ADS::tokens FastFlow | 12.1 (0.96) | 12.1 (0.97) |
| ADS::tokens OpenMP | 13.6 (1.1) | 13.5 (1.1) |
| ADS::tokens TBB | 13.5 (1.1) | 13.4 (1.1) |
| parlay::tokens | 8.71 (0.7) | 8.73 (0.7) |

**parallel hash insert t1** (noise A/A at most 1%)

| | uint64, n = 1000000 | uint64, n = 4000000 |
|---|---|---|
| ADS::ConcurrentFlatTable | 41 | 68.5 |
| ADS::ConcurrentFlatTable (keys only) | 18.4 (0.45) | 44.2 (0.64) |
| ADS::ConcurrentFlatTable (Inserter) | 35.9 (0.88) | 52.8 (0.77) |
| ADS::ConcurrentFlatTable (keys only, Inserter) | 13.3 (0.33) | 28 (0.41) |
| ADS::ConcurrentCuckooTable | 40 (0.98) | 56.8 (0.83) |
| tbb::concurrent_hash_map | 59.9 (1.5) | 112 (1.6) |
| tbb::concurrent_unordered_map | 158 (3.9) | 306 (4.5) |
| libcuckoo::cuckoohash_map | 88.3 (2.2) | 164 (2.4) |
| boost::concurrent_flat_map | 44 (1.1) | 74.7 (1.1) |
| parlay::hashtable (keys only) | 21.2 (0.52) | 32.2 (0.47) |
| growt uaGrow | 41.3 (1) | 58.9 (0.86) |
| growt usGrow | 47 (1.1) | 73.4 (1.1) |

**parallel hash find t1** (noise A/A at most 1%)

| | uint64, n = 1000000 | uint64, n = 4000000 |
|---|---|---|
| ADS::ConcurrentFlatTable | 36.4 | 62.5 |
| ADS::ConcurrentFlatTable (keys only) | 33.1 (0.91) | 65.9 (1.1) |
| ADS::ConcurrentFlatTable (Inserter) | 36.5 (1) | 62 (0.99) |
| ADS::ConcurrentFlatTable (keys only, Inserter) | 33.2 (0.91) | 65.2 (1) |
| ADS::ConcurrentCuckooTable | 28.3 (0.78) | 47.5 (0.76) |
| tbb::concurrent_hash_map | 52.8 (1.5) | 85.1 (1.4) |
| tbb::concurrent_unordered_map | 51.5 (1.4) | 83 (1.3) |
| libcuckoo::cuckoohash_map | 35.5 (0.98) | 63.1 (1) |
| boost::concurrent_flat_map | 20.6 (0.57) | 37.1 (0.59) |
| parlay::hashtable (keys only) | 12.1 (0.33) | 20.3 (0.32) |
| growt uaGrow | 22 (0.6) | 35.5 (0.57) |
| growt usGrow | 23.1 (0.63) | 39 (0.62) |

**parallel hash find absent t1** (noise A/A at most 1%)

| | uint64, n = 1000000 | uint64, n = 4000000 |
|---|---|---|
| ADS::ConcurrentFlatTable | 35.1 | 57.4 |
| ADS::ConcurrentFlatTable (keys only) | 31.9 (0.91) | 69 (1.2) |
| ADS::ConcurrentFlatTable (Inserter) | 35.1 (1) | 56.8 (0.99) |
| ADS::ConcurrentFlatTable (keys only, Inserter) | 31.9 (0.91) | 68.7 (1.2) |
| ADS::ConcurrentCuckooTable | 8.98 (0.26) | 13.5 (0.23) |
| tbb::concurrent_hash_map | 59.7 (1.7) | 88.5 (1.5) |
| tbb::concurrent_unordered_map | 68.1 (1.9) | 111 (1.9) |
| libcuckoo::cuckoohash_map | 31.3 (0.89) | 57.7 (1) |
| boost::concurrent_flat_map | 7.36 (0.21) | 10.2 (0.18) |
| parlay::hashtable (keys only) | 18.6 (0.53) | 30.5 (0.53) |
| growt uaGrow | 30.1 (0.86) | 50.4 (0.88) |
| growt usGrow | 31.1 (0.89) | 52.6 (0.92) |

**parallel hash insert grow t1** (noise A/A at most 1%)

| | uint64, n = 1000000 | uint64, n = 4000000 |
|---|---|---|
| ADS::ConcurrentFlatTable | 69.2 | 102 |
| ADS::ConcurrentFlatTable (keys only) | 35.8 (0.52) | 62.8 (0.62) |
| ADS::ConcurrentFlatTable (Inserter) | 65.1 (0.94) | 93.6 (0.92) |
| ADS::ConcurrentFlatTable (keys only, Inserter) | 30.7 (0.44) | 48.4 (0.48) |
| ADS::ConcurrentCuckooTable | 77.3 (1.1) | 106 (1) |
| tbb::concurrent_hash_map | 112 (1.6) | 204 (2) |
| tbb::concurrent_unordered_map | 120 (1.7) | 268 (2.6) |
| libcuckoo::cuckoohash_map | 145 (2.1) | 233 (2.3) |
| boost::concurrent_flat_map | 56.1 (0.81) | 80.5 (0.79) |
| growt uaGrow | 78.5 (1.1) | 107 (1.1) |
| growt usGrow | 78.1 (1.1) | 110 (1.1) |

**parallel hash find-or-insert t1** (noise A/A at most 2%)

| | uint64, n = 1000000 | uint64, n = 4000000 |
|---|---|---|
| ADS::ConcurrentFlatTable | 38 | 59.6 |
| ADS::ConcurrentFlatTable (keys only) | 19.8 (0.52) | 39.6 (0.66) |
| ADS::ConcurrentFlatTable (Inserter) | 35.6 (0.94) | 54.2 (0.91) |
| ADS::ConcurrentFlatTable (keys only, Inserter) | 16 (0.42) | 29.5 (0.5) |
| ADS::ConcurrentCuckooTable | 45.9 (1.2) | 69.5 (1.2) |
| tbb::concurrent_hash_map | 68.7 (1.8) | 119 (2) |
| tbb::concurrent_unordered_map | 121 (3.2) | 227 (3.8) |
| libcuckoo::cuckoohash_map | 72.1 (1.9) | 134 (2.2) |
| boost::concurrent_flat_map | 42.4 (1.1) | 72 (1.2) |
| parlay::hashtable (keys only) | 17.9 (0.47) | 26.6 (0.45) |
| growt uaGrow | 40.9 (1.1) | 60.7 (1) |
| growt usGrow | 44.5 (1.2) | 66.8 (1.1) |

**parallel hash mixed 90/10 t1** (noise A/A at most 1%)

| | uint64, n = 1000000 | uint64, n = 4000000 |
|---|---|---|
| ADS::ConcurrentFlatTable | 37.6 | 57.7 |
| ADS::ConcurrentFlatTable (keys only) | 32.2 (0.86) | 64.6 (1.1) |
| ADS::ConcurrentFlatTable (Inserter) | 38.3 (1) | 58.3 (1) |
| ADS::ConcurrentFlatTable (keys only, Inserter) | 32.8 (0.87) | 63.3 (1.1) |
| ADS::ConcurrentCuckooTable | 24.7 (0.66) | 37.6 (0.65) |
| tbb::concurrent_hash_map | 55.4 (1.5) | 104 (1.8) |
| tbb::concurrent_unordered_map | 87.1 (2.3) | 165 (2.9) |
| libcuckoo::cuckoohash_map | 46.8 (1.2) | 76.8 (1.3) |
| boost::concurrent_flat_map | 22.2 (0.59) | 38.5 (0.67) |
| parlay::hashtable (keys only) | 14.7 (0.39) | 21.8 (0.38) |
| growt uaGrow | 27.8 (0.74) | 39.2 (0.68) |
| growt usGrow | 31.6 (0.84) | 45.3 (0.78) |

**parallel closed find-or-insert t1** (noise A/A at most 1%)

| | state32, n = 1000000 | state32, n = 4000000 |
|---|---|---|
| ADS::ConcurrentFlatTable | 99.7 | 130 |
| ADS::ConcurrentCuckooTable | 143 (1.4) | 169 (1.3) |
| tbb::concurrent_hash_map | 163 (1.6) | 203 (1.6) |
| libcuckoo::cuckoohash_map | 199 (2) | 237 (1.8) |
| growt uaGrow | 160 (1.6) | 202 (1.5) |

**parallel closed find t1** (noise A/A at most 1%)

| | state32, n = 1000000 | state32, n = 4000000 |
|---|---|---|
| ADS::ConcurrentFlatTable | 130 | 157 |
| ADS::ConcurrentCuckooTable | 77.7 (0.6) | 94.5 (0.6) |
| tbb::concurrent_hash_map | 85.7 (0.66) | 104 (0.67) |
| libcuckoo::cuckoohash_map | 65.5 (0.5) | 84.5 (0.54) |
| growt uaGrow | 51.8 (0.4) | 68.6 (0.44) |

**parallel omap load t1** (noise A/A at most 2%)

| | uint64, n = 1000000 | uint64, n = 4000000 |
|---|---|---|
| ADS::ConcurrentBTreeMap | 240 | 382 |
| tbb::concurrent_map | 444 (1.8) | 872 (2.3) |
| BTreeOLC (Leis et al.) | 165 (0.69) | 256 (0.67) |

**parallel omap read-heavy 95/5 t1** (noise A/A at most 3%)

| | uint64, n = 1000000 | uint64, n = 4000000 |
|---|---|---|
| ADS::ConcurrentBTreeMap | 175 | 309 |
| tbb::concurrent_map | 480 (2.7) | 884 (2.9) |
| BTreeOLC (Leis et al.) | 148 (0.85) | 225 (0.73) |

**parallel omap update-heavy 50/50 t1** (noise A/A at most 3%)

| | uint64, n = 1000000 | uint64, n = 4000000 |
|---|---|---|
| ADS::ConcurrentBTreeMap | 178 | 306 |
| tbb::concurrent_map | 574 (3.2) | 1.07e+03 (3.5) |
| BTreeOLC (Leis et al.) | 156 (0.87) | 239 (0.78) |

**parallel omap churn 50/50 t1** (noise A/A at most 2%)

| | uint64, n = 1000000 | uint64, n = 4000000 |
|---|---|---|
| ADS::ConcurrentBTreeMap | 267 | 526 |

**parallel omap scan 95/5 t1** (noise A/A at most 5%)

| | uint64, n = 1000000 | uint64, n = 4000000 |
|---|---|---|
| ADS::ConcurrentBTreeMap | 298 | 537 |
| tbb::concurrent_map | 3.69e+03 (12) | 6.37e+03 (12) |
| BTreeOLC (Leis et al.) | 197 (0.66) | 390 (0.73) |

**parallel pq fill-drain t1** (noise A/A at most 1%)

| | uint64, n = 1000000 | uint64, n = 4000000 |
|---|---|---|
| ADS::MultiQueue | 133 | 189 |
| ADS::MultiQueue s=1 | 156 (1.2) | 212 (1.1) |
| ADS::MultiQueue c=4 s=64 | 128 (0.96) | 191 (1) |
| ADS::MultiQueue exact | 140 (1.1) | 198 (1) |
| tbb::concurrent_priority_queue | 169 (1.3) | 239 (1.3) |
| multiqueue (Williams et al.) | 150 (1.1) | 227 (1.2) |
| multiqueue (Williams et al.) s=1 | 161 (1.2) | 231 (1.2) |
| k-LSM k=256 | 204 (1.5) | 227 (1.2) |
| k-LSM k=4096 | 255 (1.9) | 279 (1.5) |

**parallel pq hold t1** (noise A/A at most 0%)

| | uint64, n = 1000000 | uint64, n = 4000000 |
|---|---|---|
| ADS::MultiQueue | 38.1 | 60.8 |
| ADS::MultiQueue s=1 | 61 (1.6) | 84.8 (1.4) |
| ADS::MultiQueue c=4 s=64 | 29.1 (0.76) | 53 (0.87) |
| ADS::MultiQueue exact | 52.4 (1.4) | 66.3 (1.1) |
| tbb::concurrent_priority_queue | 50.2 (1.3) | 54 (0.89) |
| multiqueue (Williams et al.) | 32.1 (0.84) | 63.5 (1) |
| multiqueue (Williams et al.) s=1 | 39.8 (1) | 73.7 (1.2) |
| k-LSM k=256 | 70.6 (1.9) | 86.2 (1.4) |
| k-LSM k=4096 | 70.7 (1.9) | 78.4 (1.3) |

**parallel pq rank error mean t1** (no A/A run: the noise is that of the other tables)

| | uint64, n = 1000000 |
|---|---|
| ADS::MultiQueue | 0 |
| ADS::MultiQueue s=1 | 0 |
| ADS::MultiQueue c=4 s=64 | 5.39 |
| ADS::MultiQueue exact | 0 |
| multiqueue (Williams et al.) | 0 |
| multiqueue (Williams et al.) s=1 | 0 |
| k-LSM k=256 | 80.8 |
| k-LSM k=4096 | 233 |

**parallel pq rank error max t1** (no A/A run: the noise is that of the other tables)

| | uint64, n = 1000000 |
|---|---|
| ADS::MultiQueue | 0 |
| ADS::MultiQueue s=1 | 0 |
| ADS::MultiQueue c=4 s=64 | 24 |
| ADS::MultiQueue exact | 0 |
| multiqueue (Williams et al.) | 0 |
| multiqueue (Williams et al.) s=1 | 0 |
| k-LSM k=256 | 148 |
| k-LSM k=4096 | 459 |

**parallel bnb w0 t1** (noise A/A at most 0%)

| | uint64, n = 262143 | uint64, n = 2097151 |
|---|---|---|
| ADS::StealingFrontier | 93.3 | 123 |
| ADS::MultiQueue | 90.7 (0.97) | 111 (0.9) |
| tbb::concurrent_priority_queue | 107 (1.1) | 131 (1.1) |
| ADS::StealingFrontier spin | 92.5 (0.99) | 123 (1) |
| ADS::StealingFrontier bounds | 164 (1.8) | 203 (1.6) |
| std::priority_queue locked, half stolen | 85.6 (0.92) | 131 (1.1) |

**parallel bnb w256 t1** (noise A/A at most 0%)

| | uint64, n = 262143 | uint64, n = 2097151 |
|---|---|---|
| ADS::StealingFrontier | 993 | 1.04e+03 |
| ADS::MultiQueue | 980 (0.99) | 1.01e+03 (0.97) |
| tbb::concurrent_priority_queue | 990 (1) | 1.02e+03 (0.98) |
| ADS::StealingFrontier spin | 992 (1) | 1.04e+03 (1) |
| ADS::StealingFrontier bounds | 1.08e+03 (1.1) | 1.14e+03 (1.1) |
| std::priority_queue locked, half stolen | 973 (0.98) | 1.05e+03 (1) |

**parallel bnb-dive w0 t1** (noise A/A at most 0%)

| | uint64, n = 262143 | uint64, n = 2097151 |
|---|---|---|
| ADS::StealingFrontier | 30.5 | 31.2 |
| ADS::MultiQueue | 25.3 (0.83) | 25.2 (0.81) |
| tbb::concurrent_priority_queue | 28.7 (0.94) | 28.9 (0.93) |
| ADS::StealingFrontier spin | 30.6 (1) | 31.2 (1) |
| ADS::StealingFrontier bounds | 65.5 (2.1) | 64.4 (2.1) |
| std::priority_queue locked, half stolen | 24.9 (0.81) | 25.3 (0.81) |

**parallel bnb-dive w256 t1** (noise A/A at most 0%)

| | uint64, n = 262143 | uint64, n = 2097151 |
|---|---|---|
| ADS::StealingFrontier | 937 | 938 |
| ADS::MultiQueue | 913 (0.97) | 913 (0.97) |
| tbb::concurrent_priority_queue | 913 (0.97) | 913 (0.97) |
| ADS::StealingFrontier spin | 937 (1) | 938 (1) |
| ADS::StealingFrontier bounds | 973 (1) | 972 (1) |
| std::priority_queue locked, half stolen | 912 (0.97) | 912 (0.97) |

**joins union t1** (no A/A run: the noise is that of the other tables)

| | m=1000000, n = 1000000 | m=10000, n = 1000000 |
|---|---|---|
| std::map | 78.6 | 4.47 |
| A/A | 79.1 (1) | 4.5 (1) |
| AVLTree | 37.9 (0.48) | 6.23 (1.4) |
| AVLTree pool | 37.6 (0.48) | 6.12 (1.4) |
| RedBlackTree | 42.1 (0.54) | 7.33 (1.6) |
| RedBlackTree pool | 49.1 (0.62) | 7.4 (1.7) |
| Treap | 42.6 (0.54) | 7.25 (1.6) |
| Treap pool | 42.8 (0.54) | 7.3 (1.6) |
| JoinAVLTree | 33.5 (0.43) | 5.85 (1.3) |
| JoinAVLTree pool | 33.6 (0.43) | 5.92 (1.3) |
| JoinRedBlackTree | 42.4 (0.54) | 7.48 (1.7) |
| JoinRedBlackTree pool | 42.4 (0.54) | 7.51 (1.7) |
| WeightBalancedTree | 32.5 (0.41) | 6.17 (1.4) |
| WeightBalancedTree pool | 32.7 (0.42) | 6.35 (1.4) |
| JoinTreap | 41.3 (0.52) | 6.99 (1.6) |
| JoinTreap pool | 41.6 (0.53) | 7.1 (1.6) |
| PackedMemoryArray | 6.59 (0.084) | 1.07 (0.24) |
| PackedMemoryArray pool | 6.42 (0.082) | 1.07 (0.24) |
| CompressedPackedMemoryArray | 13.5 (0.17) | 4.24 (0.95) |
| CompressedPackedMemoryArray pool | 13.3 (0.17) | 4.24 (0.95) |
| CPMA authors spmae | 8.17 (0.1) | 1.14 (0.26) |
| CPMA authors scpmae | 12.9 (0.16) | 1.83 (0.41) |
| PAM AVL | 70.3 (0.89) | 9.67 (2.2) |
| PAM RB | 74.6 (0.95) | 12.5 (2.8) |
| PAM WB | 64.6 (0.82) | 9.72 (2.2) |
| PAM treap | 85 (1.1) | 11.9 (2.7) |

**joins intersection t1** (no A/A run: the noise is that of the other tables)

| | m=1000000, n = 1000000 | m=10000, n = 1000000 |
|---|---|---|
| std::map | 98 | 25.2 |
| A/A | 97.9 (1) | 25.4 (1) |
| AVLTree | 43.9 (0.45) | 30.4 (1.2) |
| AVLTree pool | 43.6 (0.44) | 29.8 (1.2) |
| RedBlackTree | 52.5 (0.54) | 35.1 (1.4) |
| RedBlackTree pool | 52.7 (0.54) | 34.6 (1.4) |
| Treap | 47.4 (0.48) | 31.8 (1.3) |
| Treap pool | 47 (0.48) | 32.1 (1.3) |
| JoinAVLTree | 38.9 (0.4) | 22.7 (0.9) |
| JoinAVLTree pool | 39.1 (0.4) | 22.7 (0.9) |
| JoinRedBlackTree | 46.3 (0.47) | 23.6 (0.94) |
| JoinRedBlackTree pool | 46.2 (0.47) | 23.3 (0.93) |
| WeightBalancedTree | 37.9 (0.39) | 22.7 (0.9) |
| WeightBalancedTree pool | 38.3 (0.39) | 23.3 (0.93) |
| JoinTreap | 44.6 (0.45) | 24.5 (0.97) |
| JoinTreap pool | 44.7 (0.46) | 24.9 (0.99) |
| PAM AVL | 104 (1.1) | 85.2 (3.4) |
| PAM RB | 111 (1.1) | 85.4 (3.4) |
| PAM WB | 101 (1) | 84.3 (3.3) |
| PAM treap | 116 (1.2) | 91.2 (3.6) |

**joins difference t1** (no A/A run: the noise is that of the other tables)

| | m=1000000, n = 1000000 | m=10000, n = 1000000 |
|---|---|---|
| std::map | 79.3 | 5.55 |
| A/A | 79.2 (1) | 5.57 (1) |
| AVLTree | 43.8 (0.55) | 7.12 (1.3) |
| AVLTree pool | 43.3 (0.55) | 7 (1.3) |
| RedBlackTree | 54.4 (0.69) | 8.6 (1.5) |
| RedBlackTree pool | 54.3 (0.69) | 8.51 (1.5) |
| Treap | 48.1 (0.61) | 7.79 (1.4) |
| Treap pool | 47.4 (0.6) | 7.85 (1.4) |
| JoinAVLTree | 39.1 (0.49) | 6.64 (1.2) |
| JoinAVLTree pool | 39 (0.49) | 6.66 (1.2) |
| JoinRedBlackTree | 47.4 (0.6) | 8.61 (1.6) |
| JoinRedBlackTree pool | 47.5 (0.6) | 8.59 (1.5) |
| WeightBalancedTree | 39.4 (0.5) | 6.98 (1.3) |
| WeightBalancedTree pool | 39.9 (0.5) | 7.12 (1.3) |
| JoinTreap | 45.5 (0.57) | 7.49 (1.3) |
| JoinTreap pool | 46.1 (0.58) | 7.59 (1.4) |
| PackedMemoryArray | 3.84 (0.048) | 1.17 (0.21) |
| PackedMemoryArray pool | 3.93 (0.05) | 1.17 (0.21) |
| CompressedPackedMemoryArray | 8.16 (0.1) | 4.24 (0.76) |
| CompressedPackedMemoryArray pool | 7.67 (0.097) | 4.23 (0.76) |
| CPMA authors spmae | 4.83 (0.061) | 1.09 (0.2) |
| CPMA authors scpmae | 7.73 (0.098) | 2.14 (0.39) |
| PAM AVL | 96.6 (1.2) | 8.85 (1.6) |
| PAM RB | 104 (1.3) | 9.15 (1.6) |
| PAM WB | 94.2 (1.2) | 8.25 (1.5) |
| PAM treap | 109 (1.4) | 11.8 (2.1) |

**joins multi-insert t1** (no A/A run: the noise is that of the other tables)

| | m=1000000, n = 1000000 | m=10000, n = 1000000 |
|---|---|---|
| std::map | 183 | 528 |
| A/A | 183 (1) | 534 (1) |
| AVLTree | 101 (0.55) | 478 (0.91) |
| AVLTree pool | 100 (0.55) | 474 (0.9) |
| RedBlackTree | 114 (0.62) | 597 (1.1) |
| RedBlackTree pool | 114 (0.62) | 592 (1.1) |
| Treap | 122 (0.67) | 669 (1.3) |
| Treap pool | 122 (0.67) | 673 (1.3) |
| JoinAVLTree | 97.3 (0.53) | 465 (0.88) |
| JoinAVLTree pool | 98 (0.54) | 468 (0.89) |
| JoinRedBlackTree | 105 (0.57) | 502 (0.95) |
| JoinRedBlackTree pool | 104 (0.57) | 503 (0.95) |
| WeightBalancedTree | 98.7 (0.54) | 525 (0.99) |
| WeightBalancedTree pool | 100 (0.55) | 535 (1) |
| JoinTreap | 112 (0.61) | 652 (1.2) |
| JoinTreap pool | 113 (0.62) | 662 (1.3) |
| PackedMemoryArray | 13.2 (0.072) | 109 (0.21) |
| PackedMemoryArray pool | 12.8 (0.07) | 110 (0.21) |
| CompressedPackedMemoryArray | 26.9 (0.15) | 428 (0.81) |
| CompressedPackedMemoryArray pool | 26.6 (0.15) | 428 (0.81) |
| CPMA authors spmae | 16.4 (0.089) | 115 (0.22) |
| CPMA authors scpmae | 25.9 (0.14) | 186 (0.35) |
| PAM AVL | 145 (0.79) | 791 (1.5) |
| PAM RB | 153 (0.84) | 793 (1.5) |
| PAM WB | 137 (0.75) | 732 (1.4) |
| PAM treap | 169 (0.92) | 1.06e+03 (2) |

**joins build t1** (no A/A run: the noise is that of the other tables)

| | m=1000000, n = 1000000 | m=10000, n = 1000000 |
|---|---|---|
| std::map | 157 | 87 |
| A/A | 162 (1) | 87.5 (1) |
| AVLTree | 31.7 (0.2) | 32.1 (0.37) |
| AVLTree pool | 31.9 (0.2) | 32.2 (0.37) |
| RedBlackTree | 30.9 (0.2) | 30.8 (0.35) |
| RedBlackTree pool | 31.1 (0.2) | 30.8 (0.35) |
| Treap | 38.2 (0.24) | 38.4 (0.44) |
| Treap pool | 38.2 (0.24) | 38.3 (0.44) |
| JoinAVLTree | 42.7 (0.27) | 42.7 (0.49) |
| JoinAVLTree pool | 44.1 (0.28) | 44.4 (0.51) |
| JoinRedBlackTree | 45.1 (0.29) | 44.4 (0.51) |
| JoinRedBlackTree pool | 45.9 (0.29) | 45.4 (0.52) |
| WeightBalancedTree | 42.6 (0.27) | 42.3 (0.49) |
| WeightBalancedTree pool | 43 (0.27) | 43.8 (0.5) |
| JoinTreap | 44.2 (0.28) | 44.1 (0.51) |
| JoinTreap pool | 45.2 (0.29) | 45.2 (0.52) |
| PackedMemoryArray | 1.67 (0.011) | 1.67 (0.019) |
| PackedMemoryArray pool | 1.47 (0.0094) | 1.47 (0.017) |
| CompressedPackedMemoryArray | 9.7 (0.062) | 9.72 (0.11) |
| CompressedPackedMemoryArray pool | 9.58 (0.061) | 9.57 (0.11) |
| CPMA authors spmae | 12.6 (0.08) | 12.7 (0.15) |
| CPMA authors scpmae | 17.4 (0.11) | 17.4 (0.2) |
| PAM AVL | 102 (0.65) | 102 (1.2) |
| PAM RB | 104 (0.66) | 105 (1.2) |
| PAM WB | 96.8 (0.62) | 96.9 (1.1) |
| PAM treap | 117 (0.74) | 117 (1.3) |

**joins aug-union t1** (no A/A run: the noise is that of the other tables)

| | m=1000000, n = 1000000 | m=10000, n = 1000000 |
|---|---|---|
| JoinAVLTree aug | 33.9 | 5.99 |
| JoinAVLTree aug pool | 33.9 (1) | 5.93 (0.99) |
| JoinRedBlackTree aug | 42.2 (1.2) | 7.46 (1.2) |
| JoinRedBlackTree aug pool | 42.2 (1.2) | 7.67 (1.3) |
| WeightBalancedTree aug | 31.7 (0.93) | 6.2 (1) |
| WeightBalancedTree aug pool | 31.4 (0.93) | 6.14 (1) |
| JoinTreap aug | 40 (1.2) | 6.94 (1.2) |
| JoinTreap aug pool | 40.7 (1.2) | 7.04 (1.2) |
| PAM AVL aug | 73.3 (2.2) | 9.9 (1.7) |
| PAM RB aug | 83 (2.4) | 13.6 (2.3) |
| PAM WB aug | 75.5 (2.2) | 11.2 (1.9) |
| PAM treap aug | 90.6 (2.7) | 12.2 (2) |

**joins aug-range t1** (no A/A run: the noise is that of the other tables)

| | m=1000000, n = 1000000 | m=10000, n = 1000000 |
|---|---|---|
| JoinAVLTree aug | 515 | 922 |
| JoinAVLTree aug pool | 514 (1) | 923 (1) |
| JoinRedBlackTree aug | 518 (1) | 951 (1) |
| JoinRedBlackTree aug pool | 519 (1) | 961 (1) |
| WeightBalancedTree aug | 516 (1) | 925 (1) |
| WeightBalancedTree aug pool | 521 (1) | 940 (1) |
| JoinTreap aug | 657 (1.3) | 1.18e+03 (1.3) |
| JoinTreap aug pool | 662 (1.3) | 1.19e+03 (1.3) |
| PAM AVL aug | 549 (1.1) | 913 (0.99) |
| PAM RB aug | 552 (1.1) | 1.04e+03 (1.1) |
| PAM WB aug | 538 (1) | 973 (1.1) |
| PAM treap aug | 763 (1.5) | 1.36e+03 (1.5) |

**greedy kruskal t1** (noise A/A at most 0%)

| | gnm8, n = 1000000 | gnm8, n = 10000000 |
|---|---|---|
| ADS pool | 189 | 254 |
| ADS pool filter | 90.8 (0.48) | 120 (0.47) |
| sequential | 189 (1) | 253 (1) |
| parlay | 141 (0.75) | 206 (0.81) |
| parlay filter | 89.7 (0.47) | 150 (0.59) |

**greedy forest t1** (noise A/A at most 1%)

| | gnm8, n = 1000000 | gnm8, n = 10000000 |
|---|---|---|
| ADS pool | 9.75 | 25.1 |
| sequential | 9.31 (0.95) | 23.7 (0.95) |
| parlay | 10.3 (1.1) | 31.2 (1.2) |

**greedy mis t1** (noise A/A at most 1%)

| | gnm8, n = 1000000 | gnm8, n = 10000000 |
|---|---|---|
| ADS pool | 1.01 | 1.4 |
| sequential | 1.02 (1) | 1.41 (1) |
| parlay | 3 (3) | 3.98 (2.8) |

**greedy matching t1** (noise A/A at most 0%)

| | gnm8, n = 1000000 | gnm8, n = 10000000 |
|---|---|---|
| ADS pool | 5.07 | 7.51 |
| sequential | 4.86 (0.96) | 7.29 (0.97) |
| parlay | 17.2 (3.4) | 31.1 (4.1) |

**runtime t1** (no A/A run: the noise is that of the other tables)

| | all-to-all b1, n = 1000000 | all-to-all b64, n = 1000000 | tree, n = 1000000 | coalesce, n = 1000000 | run, n = 1 | end, n = 1 | full, n = 1000000 | stop, n = 1000000 |
|---|---|---|---|---|---|---|---|---|
| pool locked | 16.2 | 0.739 | 6.18 |  | 20 | 30 | 6.21 | 400 |
| A/A | 16.1 (0.99) | 0.733 (0.99) | 6.19 (1) |  | 30 (1.5) | 30 (1) | 6.56 (1.1) | 390 (0.97) |
| pool locked-std | 16.3 (1) | 0.741 (1) | 6.2 (1) |  | 30 (1.5) | 30 (1) | 6.21 (1) | 410 (1) |
| pool inbox | 1.17e+03 (72) | 19.1 (26) | 6.21 (1) |  | 30 (1.5) | 30 (1) | 6.79 (1.1) | 411 (1) |
| pool lanes | 1.16e+03 (71) | 14.6 (20) | 6.27 (1) |  | 30 (1.5) | 30 (1) | 7.45 (1.2) | 490 (1.2) |
| pool mesh | 9.29 (0.57) | 0.963 (1.3) | 6.28 (1) |  | 20 (1) | 30 (1) | 57.4 (9.2) | 510 (1.3) |
| pool mesh-c64 |  |  |  |  |  |  | 910 (1.5e+02) |  |
| pool mesh coalesce |  |  |  | 15.6 |  |  |  |  |
| pool mesh coalesce-std |  |  |  | 24.2 |  |  |  |  |
| pool ff-mesh | 7.34 (0.45) | 2.62 (3.5) |  |  |  |  |  |  |
| omp locked | 15 (0.93) | 0.76 (1) | 6.2 (1) |  | 20 (1) | 30 (1) | 5.82 (0.94) | 420 (1.1) |
| omp locked-std | 16.6 (1) | 0.803 (1.1) | 6.31 (1) |  | 30 (1.5) | 30 (1) | 6.23 (1) | 390 (0.97) |
| omp inbox | 1.17e+03 (72) | 19 (26) | 6.2 (1) |  | 20 (1) | 30 (1) | 6.8 (1.1) | 420 (1.1) |
| omp lanes | 1.16e+03 (71) | 14.6 (20) | 6.33 (1) |  | 20 (1) | 30 (1) | 7.16 (1.2) | 480 (1.2) |
| omp mesh | 8.97 (0.56) | 0.979 (1.3) | 6.2 (1) |  | 20 (1) | 30 (1) | 57.3 (9.2) | 440 (1.1) |
| omp mesh-c64 |  |  |  |  |  |  | 900 (1.4e+02) |  |
| omp mesh coalesce |  |  |  | 15.2 |  |  |  |  |
| omp mesh coalesce-std |  |  |  | 24.8 |  |  |  |  |
| omp ff-mesh | 7.38 (0.46) | 2.62 (3.5) |  |  |  |  |  |  |
| tbb locked | 17.9 (1.1) | 0.734 (0.99) | 6.28 (1) |  | 20 (1) | 30 (1) | 5.8 (0.93) | 450 (1.1) |
| tbb locked-std | 16.6 (1) | 0.818 (1.1) | 6.19 (1) |  | 30 (1.5) | 30 (1) | 6.22 (1) | 390 (0.97) |
| tbb inbox | 1.17e+03 (72) | 19 (26) | 6.17 (1) |  | 20 (1) | 30 (1) | 7.03 (1.1) | 400 (1) |
| tbb lanes | 1.16e+03 (72) | 14.6 (20) | 6.34 (1) |  | 20 (1) | 30 (1) | 7.13 (1.1) | 490 (1.2) |
| tbb mesh | 9.06 (0.56) | 1.07 (1.4) | 6.25 (1) |  | 30 (1.5) | 30 (1) | 57.4 (9.2) | 410 (1) |
| tbb mesh-c64 |  |  |  |  |  |  | 908 (1.5e+02) |  |
| tbb mesh coalesce |  |  |  | 15.2 |  |  |  |  |
| tbb mesh coalesce-std |  |  |  | 24.6 |  |  |  |  |
| tbb ff-mesh | 7.36 (0.46) | 2.61 (3.5) |  |  |  |  |  |  |
| ff locked | 18 (1.1) | 0.726 (0.98) | 6.25 (1) |  | 20 (1) | 30 (1) | 5.59 (0.9) | 440 (1.1) |
| ff locked-std | 16.9 (1) | 0.8 (1.1) | 6.19 (1) |  | 20 (1) | 30 (1) | 6.24 (1) | 480 (1.2) |
| ff inbox | 1.17e+03 (72) | 19.1 (26) | 6.22 (1) |  | 30 (1.5) | 30 (1) | 6.81 (1.1) | 440 (1.1) |
| ff lanes | 1.16e+03 (71) | 14.6 (20) | 6.33 (1) |  | 30 (1.5) | 30 (1) | 6.26 (1) | 410 (1) |
| ff mesh | 9.03 (0.56) | 0.962 (1.3) | 6.3 (1) |  | 30 (1.5) | 30 (1) | 56.4 (9.1) | 420 (1.1) |
| ff mesh-c64 |  |  |  |  |  |  | 902 (1.5e+02) |  |
| ff mesh coalesce |  |  |  | 15.4 |  |  |  |  |
| ff mesh coalesce-std |  |  |  | 24.5 |  |  |  |  |
| ff ff-mesh | 6.46 (0.4) | 2.74 (3.7) |  |  |  |  |  |  |

**parallel sort uint64 t2** (noise A/A at most 0%)

| | random, n = 1000000 | sorted, n = 1000000 | reversed, n = 1000000 | few, n = 1000000 | organ, n = 1000000 | runs16, n = 1000000 | random, n = 10000000 | sorted, n = 10000000 | reversed, n = 10000000 | few, n = 10000000 | organ, n = 10000000 | runs16, n = 10000000 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| tbb::parallel_sort | 31.5 | 0.306 | 4.41 | 13.8 | 12.9 | 15.6 | 36 | 0.427 | 5.06 | 14 | 16.6 | 16.7 |
| ADS::sort pool | 5.7 (0.18) | 0.125 (0.41) | 0.155 (0.035) | 0.785 (0.057) | 0.769 (0.059) | 2.62 (0.17) | 6.81 (0.19) | 0.225 (0.53) | 0.262 (0.052) | 1.02 (0.073) | 3.07 (0.18) | 4.87 (0.29) |
| ADS::sort FastFlow | 5.72 (0.18) | 0.123 (0.4) | 0.161 (0.036) | 0.783 (0.057) | 0.767 (0.059) | 2.61 (0.17) | 6.79 (0.19) | 0.223 (0.52) | 0.264 (0.052) | 1.03 (0.073) | 3.07 (0.18) | 4.9 (0.29) |
| ADS::sort OpenMP | 5.72 (0.18) | 0.139 (0.46) | 0.193 (0.044) | 0.814 (0.059) | 0.777 (0.06) | 2.62 (0.17) | 6.79 (0.19) | 0.224 (0.53) | 0.265 (0.052) | 1.03 (0.073) | 3.07 (0.18) | 4.87 (0.29) |
| ADS::sort TBB | 5.72 (0.18) | 0.138 (0.45) | 0.199 (0.045) | 0.813 (0.059) | 0.777 (0.06) | 2.62 (0.17) | 6.78 (0.19) | 0.223 (0.52) | 0.263 (0.052) | 1.03 (0.073) | 3.06 (0.18) | 4.88 (0.29) |
| ADS::learnedSort pool | 5.71 (0.18) | 0.125 (0.41) | 0.155 (0.035) | 0.792 (0.057) | 0.769 (0.059) | 2.62 (0.17) | 6.78 (0.19) | 0.224 (0.52) | 0.263 (0.052) | 1.03 (0.073) | 3.07 (0.18) | 4.88 (0.29) |
| std::sort(par) | 33.2 (1.1) | 1.97 (6.4) | 3.33 (0.76) | 12.8 (0.93) | 3.06 (0.24) | 4.11 (0.26) | 43.5 (1.2) | 2.35 (5.5) | 8.43 (1.7) | 17.9 (1.3) | 6.92 (0.42) | 7.35 (0.44) |
| __gnu_parallel::sort | 27.2 (0.86) | 4.01 (13) | 2.78 (0.63) | 9.6 (0.7) | 4.26 (0.33) | 14 (0.9) | 33.5 (0.93) | 7.86 (18) | 6.18 (1.2) | 12.7 (0.91) | 7.84 (0.47) | 17.4 (1) |
| ips4o::parallel::sort | 10.7 (0.34) | 0.137 (0.45) | 9.72 (2.2) | 1.89 (0.14) | 8.95 (0.69) | 10.7 (0.68) | 11.8 (0.33) | 0.282 (0.66) | 10.6 (2.1) | 2.16 (0.15) | 10.1 (0.61) | 11.7 (0.7) |
| ips2ra::parallel::sort | 6.51 (0.21) | 2.76 (9) | 3.06 (0.69) | 0.893 (0.065) | 3.78 (0.29) | 4.53 (0.29) | 9.95 (0.28) | 2.81 (6.6) | 3.45 (0.68) | 1.47 (0.1) | 3.95 (0.24) | 4.75 (0.28) |
| ff_DC mergesort (ADS leaves) | 19.8 (0.63) | 5.84 (19) | 5.55 (1.3) | 6.95 (0.5) | 5.8 (0.45) | 7.18 (0.46) | 22.1 (0.61) | 7.84 (18) | 7.55 (1.5) | 8.57 (0.61) | 7.61 (0.46) | 8.73 (0.52) |
| parlay::sort_inplace | 31.3 (0.99) | 17.2 (56) | 18.7 (4.2) | 5.87 (0.43) | 21.4 (1.7) | 24.1 (1.5) | 32.1 (0.89) | 16.2 (38) | 18 (3.6) | 6.16 (0.44) | 20.2 (1.2) | 23.2 (1.4) |
| parlay::integer_sort_inplace | 7.67 (0.24) | 3.53 (12) | 3.46 (0.78) | 1.83 (0.13) | 3.6 (0.28) | 3.77 (0.24) | 7.52 (0.21) | 4.64 (11) | 4.48 (0.89) | 2.61 (0.19) | 4.99 (0.3) | 4.63 (0.28) |

**parallel sort double t2** (noise A/A at most 2%)

| | random, n = 1000000 | sorted, n = 1000000 | reversed, n = 1000000 | few, n = 1000000 | organ, n = 1000000 | runs16, n = 1000000 | random, n = 10000000 | sorted, n = 10000000 | reversed, n = 10000000 | few, n = 10000000 | organ, n = 10000000 | runs16, n = 10000000 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| tbb::parallel_sort | 43.3 | 0.29 | 4.69 | 17.3 | 15.8 | 21.5 | 50.7 | 0.408 | 5.22 | 17.6 | 20.7 | 22.8 |
| ADS::sort pool | 5.82 (0.13) | 0.13 (0.45) | 0.158 (0.034) | 1.12 (0.065) | 0.749 (0.047) | 2.89 (0.13) | 6.93 (0.14) | 0.224 (0.55) | 0.263 (0.05) | 1.31 (0.074) | 3.05 (0.15) | 5.15 (0.23) |
| ADS::sort FastFlow | 5.87 (0.14) | 0.13 (0.45) | 0.165 (0.035) | 1.13 (0.065) | 0.749 (0.047) | 2.94 (0.14) | 6.92 (0.14) | 0.223 (0.55) | 0.264 (0.051) | 1.33 (0.075) | 3.05 (0.15) | 5.16 (0.23) |
| ADS::sort OpenMP | 5.86 (0.14) | 0.142 (0.49) | 0.199 (0.042) | 1.14 (0.066) | 0.755 (0.048) | 2.96 (0.14) | 6.93 (0.14) | 0.222 (0.54) | 0.265 (0.051) | 1.32 (0.075) | 3.05 (0.15) | 5.15 (0.23) |
| ADS::sort TBB | 5.86 (0.14) | 0.142 (0.49) | 0.204 (0.043) | 1.14 (0.066) | 0.76 (0.048) | 3.1 (0.14) | 6.92 (0.14) | 0.221 (0.54) | 0.263 (0.05) | 1.32 (0.075) | 3.05 (0.15) | 5.14 (0.23) |
| ADS::learnedSort pool | 5.85 (0.13) | 0.13 (0.45) | 0.16 (0.034) | 1.13 (0.065) | 0.752 (0.048) | 2.9 (0.14) | 6.92 (0.14) | 0.223 (0.55) | 0.262 (0.05) | 1.33 (0.075) | 3.05 (0.15) | 5.16 (0.23) |
| std::sort(par) | 47.3 (1.1) | 1.93 (6.7) | 3.7 (0.79) | 16.4 (0.95) | 3.23 (0.2) | 4.05 (0.19) | 59.6 (1.2) | 2.17 (5.3) | 8.63 (1.7) | 21.7 (1.2) | 6.83 (0.33) | 7.07 (0.31) |
| __gnu_parallel::sort | 42 (0.97) | 3.98 (14) | 3.07 (0.65) | 13.5 (0.78) | 4.24 (0.27) | 19.3 (0.9) | 50.2 (0.99) | 7.59 (19) | 6.42 (1.2) | 16.2 (0.92) | 7.59 (0.37) | 22.6 (0.99) |
| ips4o::parallel::sort | 13.8 (0.32) | 0.164 (0.57) | 11.6 (2.5) | 2.42 (0.14) | 11.6 (0.73) | 13.8 (0.64) | 15.2 (0.3) | 0.263 (0.64) | 12.6 (2.4) | 2.68 (0.15) | 12.9 (0.62) | 15.1 (0.66) |
| ff_DC mergesort (ADS leaves) | 20.5 (0.47) | 2.57 (8.9) | 2.58 (0.55) | 4.12 (0.24) | 2.75 (0.17) | 3.93 (0.18) | 25.8 (0.51) | 7.56 (19) | 7.56 (1.4) | 8.7 (0.49) | 7.57 (0.37) | 8.61 (0.38) |
| parlay::sort_inplace | 42.5 (0.98) | 19.1 (66) | 20.9 (4.4) | 6.15 (0.36) | 25.4 (1.6) | 30.1 (1.4) | 42.7 (0.84) | 17.5 (43) | 19.6 (3.8) | 6.37 (0.36) | 23.1 (1.1) | 28.3 (1.2) |

**parallel sort string t2** (noise A/A at most 5%)

| | random, n = 100000 | sorted, n = 100000 | reversed, n = 100000 | few, n = 100000 | organ, n = 100000 | runs16, n = 100000 | random, n = 1000000 | sorted, n = 1000000 | reversed, n = 1000000 | few, n = 1000000 | organ, n = 1000000 | runs16, n = 1000000 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| tbb::parallel_sort | 85.7 | 77.4 | 77.7 | 53.5 | 76.8 | 77.9 | 116 | 107 | 108 | 77.2 | 110 | 107 |
| ADS::sort pool | 18.6 (0.22) | 18.5 (0.24) | 18.6 (0.24) | 11.8 (0.22) | 22.6 (0.29) | 18.6 (0.24) | 35.1 (0.3) | 42.7 (0.4) | 26.8 (0.25) | 23.2 (0.3) | 45.7 (0.41) | 31 (0.29) |
| ADS::sort FastFlow | 18.6 (0.22) | 18.4 (0.24) | 18.6 (0.24) | 11.9 (0.22) | 22.5 (0.29) | 18.6 (0.24) | 35.2 (0.3) | 42.2 (0.39) | 26.9 (0.25) | 23.2 (0.3) | 46.2 (0.42) | 30.8 (0.29) |
| ADS::sort OpenMP | 18.6 (0.22) | 18.5 (0.24) | 18.5 (0.24) | 11.8 (0.22) | 22.6 (0.29) | 18.5 (0.24) | 35 (0.3) | 43 (0.4) | 26.6 (0.25) | 23.2 (0.3) | 45.8 (0.42) | 31 (0.29) |
| ADS::sort TBB | 18.5 (0.22) | 18.3 (0.24) | 18.5 (0.24) | 11.8 (0.22) | 22.9 (0.3) | 18.7 (0.24) | 35.2 (0.3) | 42.9 (0.4) | 26.5 (0.25) | 23 (0.3) | 44.7 (0.4) | 30.9 (0.29) |
| std::sort(par) | 94.2 (1.1) | 63.3 (0.82) | 63.2 (0.81) | 55.5 (1) | 62.4 (0.81) | 65.9 (0.85) | 150 (1.3) | 103 (0.96) | 106 (0.98) | 64.1 (0.83) | 103 (0.93) | 109 (1) |
| __gnu_parallel::sort | 125 (1.5) | 111 (1.4) | 111 (1.4) | 89.8 (1.7) | 114 (1.5) | 118 (1.5) | 208 (1.8) | 167 (1.6) | 187 (1.7) | 153 (2) | 174 (1.6) | 200 (1.9) |
| ips4o::parallel::sort | 57.5 (0.67) | 57.5 (0.74) | 58.2 (0.75) | 19.6 (0.37) | 58.8 (0.77) | 58.7 (0.75) | 76.9 (0.66) | 72.5 (0.68) | 74.6 (0.69) | 20.4 (0.26) | 75.7 (0.69) | 78.1 (0.73) |
| ff_DC mergesort (ADS leaves) | 153 (1.8) | 135 (1.7) | 137 (1.8) | 127 (2.4) | 137 (1.8) | 135 (1.7) | 156 (1.3) | 132 (1.2) | 134 (1.2) | 126 (1.6) | 134 (1.2) | 138 (1.3) |
| parlay::sort_inplace | 93.7 (1.1) | 89 (1.1) | 89.9 (1.2) | 40.2 (0.75) | 89 (1.2) | 89.2 (1.1) | 119 (1) | 106 (0.99) | 109 (1) | 46.6 (0.6) | 107 (0.97) | 110 (1) |

**parallel stableSort uint64 t2** (noise A/A at most 4%)

| | random, n = 1000000 | sorted, n = 1000000 | reversed, n = 1000000 | few, n = 1000000 | organ, n = 1000000 | runs16, n = 1000000 | random, n = 10000000 | sorted, n = 10000000 | reversed, n = 10000000 | few, n = 10000000 | organ, n = 10000000 | runs16, n = 10000000 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| std::stable_sort(par) | 34.4 | 2.21 | 5.7 | 15.3 | 4.47 | 4.45 | 44.2 | 2.21 | 10.4 | 19.7 | 7.84 | 7.18 |
| ff_DC mergesort (ADS leaves) | 16.8 (0.49) | 2.96 (1.3) | 2.6 (0.46) | 4.07 (0.27) | 2.86 (0.64) | 4.14 (0.93) | 22.1 (0.5) | 7.85 (3.6) | 7.55 (0.72) | 8.59 (0.44) | 7.58 (0.97) | 8.71 (1.2) |
| parlay::integer_sort_inplace | 7.68 (0.22) | 3.6 (1.6) | 3.46 (0.61) | 1.82 (0.12) | 3.6 (0.81) | 3.77 (0.85) | 7.52 (0.17) | 4.65 (2.1) | 4.48 (0.43) | 2.6 (0.13) | 5 (0.64) | 4.63 (0.64) |
| ADS::stableSort pool | 5.74 (0.17) | 0.123 (0.056) | 0.158 (0.028) | 0.78 (0.051) | 0.766 (0.17) | 2.62 (0.59) | 6.81 (0.15) | 0.224 (0.1) | 0.263 (0.025) | 1.02 (0.052) | 3.07 (0.39) | 4.9 (0.68) |
| ADS::stableSort FastFlow | 5.72 (0.17) | 0.139 (0.063) | 0.21 (0.037) | 0.817 (0.054) | 0.777 (0.17) | 2.62 (0.59) | 6.79 (0.15) | 0.224 (0.1) | 0.262 (0.025) | 1.02 (0.052) | 3.07 (0.39) | 4.9 (0.68) |
| ADS::stableSort OpenMP | 5.72 (0.17) | 0.124 (0.056) | 0.158 (0.028) | 0.786 (0.052) | 0.768 (0.17) | 2.62 (0.59) | 6.77 (0.15) | 0.224 (0.1) | 0.265 (0.025) | 1.03 (0.052) | 3.07 (0.39) | 4.9 (0.68) |
| ADS::stableSort TBB | 5.72 (0.17) | 0.126 (0.057) | 0.156 (0.027) | 0.788 (0.052) | 0.766 (0.17) | 2.62 (0.59) | 6.79 (0.15) | 0.225 (0.1) | 0.265 (0.025) | 1.03 (0.052) | 3.07 (0.39) | 4.89 (0.68) |
| ADS::learnedStableSort pool | 5.87 (0.17) | 0.124 (0.056) | 0.157 (0.028) | 0.783 (0.051) | 0.768 (0.17) | 2.61 (0.59) | 6.9 (0.16) | 0.224 (0.1) | 0.262 (0.025) | 1.02 (0.052) | 3.07 (0.39) | 4.89 (0.68) |
| __gnu_parallel::stable_sort | 33.2 (0.97) | 4.97 (2.2) | 5.8 (1) | 15.2 (1) | 6 (1.3) | 5.59 (1.3) | 41.8 (0.94) | 9.89 (4.5) | 11.9 (1.1) | 19.5 (0.99) | 11.2 (1.4) | 10.2 (1.4) |
| parlay::stable_sort_inplace | 41 (1.2) | 10.4 (4.7) | 16.2 (2.8) | 20.1 (1.3) | 16.5 (3.7) | 11.6 (2.6) | 49.3 (1.1) | 11.8 (5.4) | 19.1 (1.8) | 21.4 (1.1) | 19.5 (2.5) | 13.1 (1.8) |

**parallel stableSort double t2** (noise A/A at most 2%)

| | random, n = 1000000 | sorted, n = 1000000 | reversed, n = 1000000 | few, n = 1000000 | organ, n = 1000000 | runs16, n = 1000000 | random, n = 10000000 | sorted, n = 10000000 | reversed, n = 10000000 | few, n = 10000000 | organ, n = 10000000 | runs16, n = 10000000 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| std::stable_sort(par) | 46.7 | 2.28 | 5.68 | 18.5 | 4.39 | 4.27 | 58.5 | 2.2 | 10.4 | 23.1 | 7.72 | 7.07 |
| ff_DC mergesort (ADS leaves) | 20.5 (0.44) | 2.55 (1.1) | 2.59 (0.46) | 4.11 (0.22) | 2.75 (0.63) | 3.91 (0.92) | 25.8 (0.44) | 7.54 (3.4) | 7.53 (0.73) | 8.68 (0.38) | 7.55 (0.98) | 8.68 (1.2) |
| ADS::stableSort pool | 5.94 (0.13) | 0.127 (0.055) | 0.161 (0.028) | 1.22 (0.066) | 0.745 (0.17) | 2.88 (0.67) | 7.15 (0.12) | 0.223 (0.1) | 0.263 (0.025) | 1.52 (0.066) | 3.05 (0.4) | 5.14 (0.73) |
| ADS::stableSort FastFlow | 5.94 (0.13) | 0.141 (0.062) | 0.215 (0.038) | 1.22 (0.066) | 0.752 (0.17) | 2.89 (0.68) | 7.12 (0.12) | 0.223 (0.1) | 0.263 (0.025) | 1.53 (0.066) | 3.05 (0.4) | 5.18 (0.73) |
| ADS::stableSort OpenMP | 5.91 (0.13) | 0.128 (0.056) | 0.161 (0.028) | 1.2 (0.065) | 0.749 (0.17) | 2.91 (0.68) | 7.15 (0.12) | 0.222 (0.1) | 0.266 (0.026) | 1.52 (0.066) | 3.06 (0.4) | 5.17 (0.73) |
| ADS::stableSort TBB | 5.92 (0.13) | 0.13 (0.057) | 0.159 (0.028) | 1.21 (0.065) | 0.75 (0.17) | 2.9 (0.68) | 7.12 (0.12) | 0.222 (0.1) | 0.266 (0.026) | 1.53 (0.066) | 3.05 (0.4) | 5.16 (0.73) |
| ADS::learnedStableSort pool | 5.94 (0.13) | 0.128 (0.056) | 0.161 (0.028) | 1.2 (0.065) | 0.749 (0.17) | 2.89 (0.68) | 7.13 (0.12) | 0.223 (0.1) | 0.262 (0.025) | 1.52 (0.066) | 3.04 (0.39) | 5.13 (0.73) |
| __gnu_parallel::stable_sort | 44.5 (0.95) | 4.91 (2.2) | 5.76 (1) | 18.1 (0.98) | 6.02 (1.4) | 5.57 (1.3) | 54.9 (0.94) | 9.9 (4.5) | 12 (1.2) | 22.5 (0.97) | 11.2 (1.4) | 10.1 (1.4) |
| parlay::stable_sort_inplace | 55.2 (1.2) | 10.2 (4.5) | 18.2 (3.2) | 29 (1.6) | 18.6 (4.2) | 11.6 (2.7) | 66.4 (1.1) | 11.8 (5.4) | 22.5 (2.2) | 32.2 (1.4) | 22.8 (3) | 13.1 (1.9) |

**parallel stableSort string t2** (noise A/A at most 5%)

| | random, n = 100000 | sorted, n = 100000 | reversed, n = 100000 | few, n = 100000 | organ, n = 100000 | runs16, n = 100000 | random, n = 1000000 | sorted, n = 1000000 | reversed, n = 1000000 | few, n = 1000000 | organ, n = 1000000 | runs16, n = 1000000 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| std::stable_sort(par) | 93.2 | 46.4 | 46.2 | 57 | 46 | 51.8 | 154 | 84.8 | 74.4 | 66.6 | 76.9 | 92 |
| ff_DC mergesort (ADS leaves) | 144 (1.5) | 134 (2.9) | 139 (3) | 128 (2.2) | 138 (3) | 134 (2.6) | 156 (1) | 133 (1.6) | 134 (1.8) | 124 (1.9) | 132 (1.7) | 135 (1.5) |
| ADS::stableSort pool | 18.5 (0.2) | 18.4 (0.4) | 18.6 (0.4) | 11.8 (0.21) | 22.4 (0.49) | 18.5 (0.36) | 35.1 (0.23) | 26.6 (0.31) | 26.8 (0.36) | 23.3 (0.35) | 45.1 (0.59) | 31.3 (0.34) |
| ADS::stableSort FastFlow | 18.6 (0.2) | 18.5 (0.4) | 18.4 (0.4) | 11.9 (0.21) | 22.4 (0.49) | 18.8 (0.36) | 35.4 (0.23) | 26.9 (0.32) | 27.1 (0.36) | 23.4 (0.35) | 46.2 (0.6) | 31.1 (0.34) |
| ADS::stableSort OpenMP | 18.7 (0.2) | 18.4 (0.4) | 18.5 (0.4) | 11.9 (0.21) | 22.5 (0.49) | 18.5 (0.36) | 35.4 (0.23) | 26.3 (0.31) | 26.4 (0.35) | 23.2 (0.35) | 44.2 (0.58) | 30.9 (0.34) |
| ADS::stableSort TBB | 18.6 (0.2) | 18.5 (0.4) | 18.4 (0.4) | 11.9 (0.21) | 22.5 (0.49) | 18.6 (0.36) | 35.4 (0.23) | 26.2 (0.31) | 26.1 (0.35) | 23.2 (0.35) | 44.8 (0.58) | 31.5 (0.34) |
| __gnu_parallel::stable_sort | 133 (1.4) | 76.3 (1.6) | 78.7 (1.7) | 94.4 (1.7) | 77.9 (1.7) | 86.4 (1.7) | 246 (1.6) | 144 (1.7) | 163 (2.2) | 190 (2.8) | 153 (2) | 196 (2.1) |
| parlay::stable_sort_inplace | 101 (1.1) | 55.6 (1.2) | 62 (1.3) | 61 (1.1) | 61.5 (1.3) | 62.5 (1.2) | 154 (1) | 85.6 (1) | 97.3 (1.3) | 66.8 (1) | 86.7 (1.1) | 99.3 (1.1) |

**parallel reduce t2** (noise A/A at most 0%)

| | uint64, n = 1000000 | uint64, n = 10000000 |
|---|---|---|
| tbb::parallel_reduce | 0.0639 | 0.202 |
| ADS::parallelReduce pool | 0.0578 (0.9) | 0.202 (1) |
| ADS::parallelReduce FastFlow | 0.0935 (1.5) | 0.211 (1) |
| ADS::parallelReduce OpenMP | 0.108 (1.7) | 0.253 (1.3) |
| ADS::parallelReduce TBB | 0.082 (1.3) | 0.206 (1) |
| std::reduce(par) | 0.0827 (1.3) | 0.202 (1) |
| omp reduction | 0.0453 (0.71) | 0.202 (1) |
| parlay::reduce | 0.0704 (1.1) | 0.201 (1) |
| ff::ParallelForReduce | 0.0864 (1.4) | 0.206 (1) |

**parallel scan t2** (noise A/A at most 1%)

| | uint64, n = 1000000 | uint64, n = 10000000 |
|---|---|---|
| tbb::parallel_scan | 0.269 | 0.668 |
| ADS::parallelInclusiveScan pool | 0.266 (0.99) | 0.334 (0.5) |
| ADS::parallelInclusiveScan FastFlow | 0.416 (1.5) | 0.421 (0.63) |
| ADS::parallelInclusiveScan OpenMP | 0.264 (0.98) | 0.433 (0.65) |
| ADS::parallelInclusiveScan TBB | 0.273 (1) | 0.437 (0.65) |
| std::inclusive_scan(par) | 0.355 (1.3) | 0.452 (0.68) |
| omp scan | 0.235 (0.87) | 0.615 (0.92) |
| parlay::scan_inclusive_inplace | 0.239 (0.89) | 0.464 (0.69) |

**parallel map t2** (noise A/A at most 0%)

| | uint64, n = 1000000 | uint64, n = 10000000 |
|---|---|---|
| tbb::parallel_for | 0.102 | 0.245 |
| ADS::parallelForBlocks pool | 0.077 (0.75) | 0.227 (0.93) |
| ADS::parallelForBlocks FastFlow | 0.147 (1.4) | 0.256 (1) |
| ADS::parallelForBlocks OpenMP | 0.16 (1.6) | 0.281 (1.1) |
| ADS::parallelForBlocks TBB | 0.105 (1) | 0.213 (0.87) |
| std::for_each(par) | 0.0815 (0.8) | 0.232 (0.95) |
| omp for | 0.0737 (0.72) | 0.253 (1) |
| parlay::parallel_for | 0.503 (4.9) | 0.65 (2.7) |
| ff::ParallelFor | 0.752 (7.3) | 0.753 (3.1) |

**parallel merge t2** (noise A/A at most 1%)

| | k4, n = 1000000 | k64, n = 1000000 | k4, n = 10000000 | k64, n = 10000000 |
|---|---|---|---|---|
| __gnu_parallel::stable_multiway_merge | 2.65 | 16.9 | 2.66 | 16.7 |
| ADS::multiwayMerge pool | 2.34 (0.88) | 7.48 (0.44) | 2.35 (0.88) | 7.24 (0.43) |
| ADS::multiwayMerge FastFlow | 4.66 (1.8) | 14.3 (0.84) | 4.69 (1.8) | 14.3 (0.86) |
| ADS::multiwayMerge OpenMP | 2.35 (0.89) | 7.48 (0.44) | 2.35 (0.88) | 7.24 (0.43) |
| ADS::multiwayMerge TBB | 2.35 (0.89) | 7.47 (0.44) | 2.35 (0.88) | 7.24 (0.43) |
| tlx::stable_parallel_multiway_merge | 2.61 (0.98) | 14.8 (0.87) | 2.6 (0.98) | 14.6 (0.88) |

**parallel spmv t2** (noise A/A at most 2%)

| | uniform, n = 799972 | powerlaw, n = 1131591 | uniform, n = 7999971 | powerlaw, n = 11315130 |
|---|---|---|---|---|
| tbb::parallel_for rows | 0.437 | 0.628 | 0.853 | 0.872 |
| Eigen::SparseMatrix | 0.565 (1.3) | 0.856 (1.4) | 0.993 (1.2) | 1.15 (1.3) |
| ADS::CsrMatrix pool | 0.444 (1) | 0.576 (0.92) | 0.824 (0.97) | 0.805 (0.92) |
| ADS::CsrMatrix FastFlow | 0.722 (1.7) | 1.05 (1.7) | 1.39 (1.6) | 1.64 (1.9) |
| ADS::CsrMatrix OpenMP | 0.438 (1) | 0.544 (0.87) | 0.816 (0.96) | 0.819 (0.94) |
| ADS::CsrMatrix TBB | 0.471 (1.1) | 0.641 (1) | 0.994 (1.2) | 0.933 (1.1) |
| ADS::SellMatrix pool | 0.365 (0.83) | 0.447 (0.71) | 0.741 (0.87) | 0.836 (0.96) |
| ADS::SellMatrix FastFlow | 0.737 (1.7) | 0.897 (1.4) | 1.55 (1.8) | 1.67 (1.9) |
| ADS::SellMatrix OpenMP | 0.365 (0.84) | 0.447 (0.71) | 0.744 (0.87) | 0.839 (0.96) |
| ADS::SellMatrix TBB | 0.365 (0.84) | 0.444 (0.71) | 0.838 (0.98) | 0.874 (1) |
| ADS::CsrMatrix merge pool | 0.451 (1) | 0.587 (0.93) | 0.809 (0.95) | 0.856 (0.98) |
| ADS::CsrMatrix merge FastFlow | 0.72 (1.6) | 1.06 (1.7) | 1.38 (1.6) | 1.64 (1.9) |
| ADS::CsrMatrix merge OpenMP | 0.443 (1) | 0.55 (0.88) | 0.816 (0.96) | 0.82 (0.94) |
| ADS::CsrMatrix merge TBB | 0.472 (1.1) | 0.64 (1) | 1.05 (1.2) | 0.932 (1.1) |
| ADS::SellMatrix merge pool | 0.388 (0.89) | 0.458 (0.73) | 0.686 (0.8) | 0.811 (0.93) |
| ADS::SellMatrix merge FastFlow | 0.728 (1.7) | 0.892 (1.4) | 1.51 (1.8) | 1.78 (2) |
| ADS::SellMatrix merge OpenMP | 0.381 (0.87) | 0.453 (0.72) | 0.731 (0.86) | 0.832 (0.95) |
| ADS::SellMatrix merge TBB | 0.404 (0.92) | 0.483 (0.77) | 0.816 (0.96) | 0.823 (0.94) |
| omp for rows | 0.463 (1.1) | 0.584 (0.93) | 0.888 (1) | 0.901 (1) |
| parlay::parallel_for rows | 0.471 (1.1) | 0.584 (0.93) | 0.924 (1.1) | 0.824 (0.95) |

**parallel gemm t2** (noise A/A at most 1%)

| | double, n = 1073741824 | double, n = 8589934592 |
|---|---|---|
| OpenBLAS dgemm | 0.0181 | 0.018 |
| ADS::gemm pool | 0.0361 (2) | 0.0359 (2) |
| ADS::gemm FastFlow | 0.0362 (2) | 0.0359 (2) |
| ADS::gemm OpenMP | 0.0362 (2) | 0.036 (2) |
| ADS::gemm TBB | 0.0362 (2) | 0.0359 (2) |
| Eigen::Matrix | 0.0226 (1.2) | 0.0226 (1.3) |

**parallel bfs t2** (noise A/A at most 1%)

| | uniform, n = 2097108 | kronecker, n = 2096224 | uniform, n = 16777176 | kronecker, n = 16775310 |
|---|---|---|---|---|
| gapbs DOBFS | 0.324 | 0.212 | 0.399 | 0.223 |
| parlay BFS_ligra | 0.699 (2.2) | 0.83 (3.9) | 1.3 (3.3) | 0.632 (2.8) |
| ADS::bfsDistances pool | 0.355 (1.1) | 0.237 (1.1) | 0.455 (1.1) | 0.252 (1.1) |
| ADS::bfsDistances FastFlow | 0.543 (1.7) | 0.409 (1.9) | 0.814 (2) | 0.451 (2) |
| ADS::bfsDistances OpenMP | 0.368 (1.1) | 0.235 (1.1) | 0.416 (1) | 0.246 (1.1) |
| ADS::bfsDistances TBB | 0.363 (1.1) | 0.238 (1.1) | 0.439 (1.1) | 0.328 (1.5) |

**parallel bfs-insert t2** (no A/A run: the noise is that of the other tables)

| | uniform, n = 2097236 | kronecker, n = 2096352 | uniform, n = 16778200 | kronecker, n = 16776334 |
|---|---|---|---|---|
| gapbs DOBFS | 0.324 | 0.213 | 0.4 | 0.232 |
| ADS::bfsDistances pool | 0.353 (1.1) | 0.287 (1.3) | 0.455 (1.1) | 0.255 (1.1) |
| ADS::bfsDistances FastFlow | 0.546 (1.7) | 0.408 (1.9) | 0.817 (2) | 0.46 (2) |
| ADS::bfsDistances OpenMP | 0.367 (1.1) | 0.235 (1.1) | 0.417 (1) | 0.249 (1.1) |
| ADS::bfsDistances TBB | 0.358 (1.1) | 0.241 (1.1) | 0.439 (1.1) | 0.354 (1.5) |
| ADS::bfsInsertArcs pool | 0.0009 (0.0028) | 0.0004 (0.0019) | 0.0003 (0.00075) | 0.0005 (0.0022) |
| ADS::bfsInsertArcs FastFlow | 0.0009 (0.0028) | 0.0004 (0.0019) | 0.0003 (0.00075) | 0.0004 (0.0017) |
| ADS::bfsInsertArcs OpenMP | 0.0009 (0.0028) | 0.0004 (0.0019) | 0.0003 (0.00075) | 0.0005 (0.0022) |
| ADS::bfsInsertArcs TBB | 0.001 (0.0031) | 0.0004 (0.0019) | 0.0003 (0.00075) | 0.0005 (0.0022) |

**parallel cc t2** (noise A/A at most 1%)

| | uniform, n = 2097108 | kronecker, n = 2096224 | uniform, n = 16777176 | kronecker, n = 16775310 |
|---|---|---|---|---|
| gapbs Afforest | 0.557 | 0.59 | 0.61 | 0.649 |
| gapbs ShiloachVishkin | 1.28 (2.3) | 2.35 (4) | 1.63 (2.7) | 2.44 (3.8) |
| ADS::connectedComponents pool | 0.387 (0.69) | 0.664 (1.1) | 0.415 (0.68) | 0.698 (1.1) |
| ADS::connectedComponents FastFlow | 0.528 (0.95) | 1.11 (1.9) | 0.719 (1.2) | 1.38 (2.1) |
| ADS::connectedComponents OpenMP | 0.371 (0.67) | 0.644 (1.1) | 0.396 (0.65) | 0.685 (1.1) |
| ADS::connectedComponents TBB | 0.369 (0.66) | 0.665 (1.1) | 0.414 (0.68) | 0.69 (1.1) |

**parallel bcc t2** (noise A/A at most 3%)

| | uniform, n = 2097108 | kronecker, n = 2096224 | sparse, n = 262138 | grid, n = 182414 | uniform, n = 33554382 | kronecker, n = 33552010 | sparse, n = 4194288 | grid, n = 2932324 |
|---|---|---|---|---|---|---|---|---|
| ADS::biconnectedComponents pool | 2.98 | 3.52 | 30.6 | 48.4 | 5.2 | 4.57 | 46.9 | 69.9 |
| FAST-BCC | 10.3 (3.5) | 7.23 (2.1) | 56.5 (1.8) | 82.7 (1.7) | 12 (2.3) | 7.88 (1.7) | 63.2 (1.3) | 101 (1.4) |
| ADS::biconnectedComponents FastFlow | 4.45 (1.5) | 5.88 (1.7) | 47.1 (1.5) | 74.3 (1.5) | 8.74 (1.7) | 8.7 (1.9) | 84.1 (1.8) | 128 (1.8) |
| ADS::biconnectedComponents OpenMP | 3.05 (1) | 3.57 (1) | 31.3 (1) | 49.1 (1) | 5.14 (0.99) | 4.59 (1) | 48 (1) | 72.7 (1) |
| ADS::biconnectedComponents TBB | 2.88 (0.97) | 3.54 (1) | 31.1 (1) | 49.1 (1) | 5.01 (0.96) | 4.52 (0.99) | 47.5 (1) | 71 (1) |

**parallel sssp t2** (noise A/A at most 1%)

| | uniform, n = 2097108 | kronecker, n = 2096224 | grid, n = 261120 | uniform, n = 33554382 | kronecker, n = 33552010 | grid, n = 4190208 |
|---|---|---|---|---|---|---|
| ADS::deltaStepping pool | 2.85 | 3.46 | 8.03 | 6 | 3.31 | 14.6 |
| gapbs DeltaStep | 3.15 (1.1) | 3.54 (1) | 8.47 (1.1) | 7.72 (1.3) | 6.44 (1.9) | 13.7 (0.94) |
| parlay bucketed_dijkstra | 9.4 (3.3) | 5.7 (1.6) | 5.9e+03 (7.4e+02) | 7.08 (1.2) | 4.04 (1.2) | 7.56e+03 (5.2e+02) |
| ADS::deltaStepping FastFlow | 4.39 (1.5) | 3.72 (1.1) | 12.5 (1.6) | 11.9 (2) | 6.07 (1.8) | 28.5 (2) |
| ADS::deltaStepping OpenMP | 2.87 (1) | 2.73 (0.79) | 8.11 (1) | 5.94 (0.99) | 3.26 (0.98) | 14.7 (1) |
| ADS::deltaStepping TBB | 2.84 (1) | 3.49 (1) | 8.06 (1) | 5.93 (0.99) | 3.31 (1) | 14.6 (1) |
| ADS::rhoStepping pool | 15.3 (5.4) | 4.09 (1.2) | 122 (15) | 35.4 (5.9) | 5.59 (1.7) | 62.6 (4.3) |
| ADS::rhoStepping FastFlow | 22.1 (7.8) | 5.61 (1.6) | 163 (20) | 72.8 (12) | 10.6 (3.2) | 94.1 (6.5) |
| ADS::rhoStepping OpenMP | 15.2 (5.3) | 3.7 (1.1) | 122 (15) | 36.2 (6) | 5.42 (1.6) | 61.6 (4.2) |
| ADS::rhoStepping TBB | 16 (5.6) | 3.92 (1.1) | 124 (15) | 35.7 (5.9) | 5.57 (1.7) | 62.1 (4.3) |
| ADS::deltaStepping interleaved pool | 2.82 (0.99) | 3.46 (1) | 7.92 (0.99) | 5.75 (0.96) | 3.14 (0.95) | 13.7 (0.94) |
| ADS::deltaStepping interleaved FastFlow | 4.43 (1.6) | 3.79 (1.1) | 11.6 (1.4) | 11.5 (1.9) | 5.91 (1.8) | 27 (1.8) |
| ADS::deltaStepping interleaved OpenMP | 2.79 (0.98) | 2.63 (0.76) | 7.8 (0.97) | 5.76 (0.96) | 3.12 (0.94) | 13.7 (0.94) |
| ADS::deltaStepping interleaved TBB | 2.87 (1) | 3.49 (1) | 7.96 (0.99) | 5.8 (0.97) | 3.13 (0.95) | 13.6 (0.93) |
| ADS::rhoStepping interleaved pool | 15.5 (5.4) | 4.14 (1.2) | 124 (15) | 34.4 (5.7) | 5.36 (1.6) | 58.7 (4) |
| ADS::rhoStepping interleaved FastFlow | 21.2 (7.4) | 5.43 (1.6) | 152 (19) | 70 (12) | 9.87 (3) | 88 (6) |
| ADS::rhoStepping interleaved OpenMP | 15.3 (5.4) | 3.69 (1.1) | 122 (15) | 35 (5.8) | 5.12 (1.5) | 58.9 (4) |
| ADS::rhoStepping interleaved TBB | 15.7 (5.5) | 3.82 (1.1) | 118 (15) | 34.5 (5.7) | 5.28 (1.6) | 59.8 (4.1) |

**parallel build rank/select t2** (noise A/A at most 1%)

| | 50%, n = 64000000 | 50%, n = 640000000 |
|---|---|---|
| ADS::RankSelect pool | 0.0462 | 0.0946 |
| ADS::RankSelect FastFlow | 0.0781 (1.7) | 0.139 (1.5) |
| ADS::RankSelect OpenMP | 0.046 (1) | 0.0957 (1) |
| ADS::RankSelect TBB | 0.0499 (1.1) | 0.0996 (1.1) |
| ADS::CompactRankSelect pool | 0.0068 (0.15) | 0.0421 (0.45) |
| ADS::CompactRankSelect FastFlow | 0.0058 (0.13) | 0.0676 (0.71) |
| ADS::CompactRankSelect OpenMP | 0.0071 (0.15) | 0.0445 (0.47) |
| ADS::CompactRankSelect TBB | 0.0062 (0.13) | 0.0438 (0.46) |
| sdsl rank_support_v5+select_support_mcl | 0.274 (5.9) | 0.342 (3.6) |

**parallel build wavelet matrix t2** (noise A/A at most 1%)

| | 8 bits, n = 1000000 | 16 bits, n = 1000000 | 32 bits, n = 1000000 | 8 bits, n = 10000000 | 16 bits, n = 10000000 | 32 bits, n = 10000000 |
|---|---|---|---|---|---|---|
| ADS::WaveletMatrix pool | 5.07 | 10.5 | 20.7 | 5 | 10.8 | 27.2 |
| ADS::WaveletMatrix FastFlow | 9.39 (1.9) | 19.2 (1.8) | 38.5 (1.9) | 9.73 (1.9) | 20.7 (1.9) | 49.6 (1.8) |
| ADS::WaveletMatrix OpenMP | 5.07 (1) | 10.4 (1) | 20.6 (1) | 5.01 (1) | 10.8 (1) | 27.2 (1) |
| ADS::WaveletMatrix TBB | 5.11 (1) | 10.5 (1) | 20.7 (1) | 5.05 (1) | 10.9 (1) | 27.4 (1) |
| ADS::WaveletMatrix narrow pool | 5.04 (0.99) | 10.4 (0.99) | 20.8 (1) | 4.88 (0.98) | 10.6 (0.98) | 27.4 (1) |
| ADS::WaveletMatrix narrow FastFlow | 9.27 (1.8) | 19.3 (1.8) | 38.9 (1.9) | 9.5 (1.9) | 20.9 (1.9) | 49.7 (1.8) |
| ADS::WaveletMatrix narrow OpenMP | 5.06 (1) | 10.5 (1) | 21.1 (1) | 4.95 (0.99) | 10.7 (0.99) | 27.5 (1) |
| ADS::WaveletMatrix narrow TBB | 5.04 (0.99) | 10.3 (0.98) | 20.7 (1) | 4.88 (0.98) | 10.6 (0.98) | 27.5 (1) |
| sdsl::wm_int | 93.9 (19) | 176 (17) | 340 (16) | 94 (19) | 178 (16) | 355 (13) |

**parallel build huffman wavelet tree t2** (noise A/A at most 15%)

| | 8 bits skewed, n = 1000000 | 16 bits, n = 1000000 | 8 bits skewed, n = 10000000 | 16 bits, n = 10000000 |
|---|---|---|---|---|
| ADS::HuffmanWaveletTree pool | 8.15 | 73.8 | 8.11 | 56.9 |
| ADS::HuffmanWaveletTree FastFlow | 18.6 (2.3) | 112 (1.5) | 18.6 (2.3) | 106 (1.9) |
| ADS::HuffmanWaveletTree OpenMP | 8.17 (1) | 71.4 (0.97) | 8.12 (1) | 61.2 (1.1) |
| ADS::HuffmanWaveletTree TBB | 9.38 (1.2) | 79.1 (1.1) | 9.37 (1.2) | 61.3 (1.1) |
| sdsl::wt_huff_int | 22.7 (2.8) | 149 (2) | 22.8 (2.8) | 141 (2.5) |

**parallel lcp t2** (noise A/A at most 2%)

| | dna, n = 1000000 | words, n = 1000000 | dna, n = 4000000 | words, n = 4000000 |
|---|---|---|---|---|
| ADS::lcpArrayPhi pool | 6.46 | 5.26 | 7.1 | 5.92 |
| ADS::lcpArrayPhi FastFlow | 9.1 (1.4) | 7.71 (1.5) | 10.4 (1.5) | 9.26 (1.6) |
| ADS::lcpArrayPhi OpenMP | 5.56 (0.86) | 4.56 (0.87) | 6.2 (0.87) | 5.19 (0.88) |
| ADS::lcpArrayPhi TBB | 5.58 (0.86) | 4.58 (0.87) | 6.23 (0.88) | 5.25 (0.89) |
| parlay lcp | 7.7 (1.2) | 7.61 (1.4) | 9.02 (1.3) | 8.76 (1.5) |

**parallel suffix array t2** (noise A/A at most 1%)

| | dna, n = 1000000 | words, n = 1000000 | dna, n = 4000000 | words, n = 4000000 |
|---|---|---|---|---|
| ADS::suffixArray pool | 9.07 | 14.6 | 9.32 | 15.9 |
| ADS::suffixArray FastFlow | 9.08 (1) | 14.6 (1) | 9.31 (1) | 15.9 (1) |
| ADS::suffixArray OpenMP | 9.12 (1) | 14.6 (1) | 9.35 (1) | 15.9 (1) |
| ADS::suffixArray TBB | 9.18 (1) | 14.6 (1) | 9.31 (1) | 15.8 (1) |
| ADS::suffixArray doubling OpenMP | 16.1 (1.8) | 18.5 (1.3) | 28.1 (3) | 32 (2) |
| parlay suffix_array | 57 (6.3) | 56.9 (3.9) | 75.9 (8.1) | 66.8 (4.2) |
| libsais_omp | 12.8 (1.4) | 12.8 (0.88) | 12.3 (1.3) | 12 (0.76) |

**parallel filter t2** (noise A/A at most 0%)

| | uint64, n = 1000000 | uint64, n = 10000000 |
|---|---|---|
| ADS::filter pool | 2.7 | 2.74 |
| ADS::filter FastFlow | 4.31 (1.6) | 4.4 (1.6) |
| ADS::filter OpenMP | 2.7 (1) | 2.8 (1) |
| ADS::filter TBB | 2.77 (1) | 2.8 (1) |
| parlay::filter | 1.88 (0.7) | 1.8 (0.66) |

**parallel histogram t2** (noise A/A at most 4%)

| | 256, n = 1000000 | n, n = 1000000 | 256, n = 10000000 | n, n = 10000000 |
|---|---|---|---|---|
| ADS::histogram pool | 1.07 | 2.68 | 0.979 | 11.2 |
| ADS::histogram FastFlow | 1.68 (1.6) | 5.25 (2) | 1.63 (1.7) | 18.1 (1.6) |
| ADS::histogram OpenMP | 1.15 (1.1) | 2.7 (1) | 1.13 (1.2) | 11.2 (1) |
| ADS::histogram TBB | 1.06 (0.99) | 2.7 (1) | 0.998 (1) | 11 (0.99) |
| parlay::histogram_by_index | 2.22 (2.1) | 2.6 (0.97) | 0.216 (0.22) | 3.62 (0.32) |

**parallel integerSort t2** (noise A/A at most 10%)

| | pair, n = 1000000 | pair, n = 10000000 |
|---|---|---|
| ADS::integerSort pool | 6.5 | 13.9 |
| ADS::integerSort FastFlow | 7.84 (1.2) | 15.4 (1.1) |
| ADS::integerSort OpenMP | 7.61 (1.2) | 14.5 (1) |
| ADS::integerSort TBB | 6.52 (1) | 13.8 (1) |
| parlay::stable_integer_sort | 6.12 (0.94) | 8.64 (0.62) |

**parallel radixSortBy t2** (noise A/A at most 2%)

| | pair, n = 1000000 | pair, n = 10000000 |
|---|---|---|
| ADS::radixSortBy pool | 6.64 | 14.3 |
| parlay::stable_integer_sort | 6.13 (0.92) | 8.65 (0.61) |
| ADS::radixSortBy FastFlow | 8.03 (1.2) | 16.2 (1.1) |
| ADS::radixSortBy OpenMP | 7.85 (1.2) | 15.2 (1.1) |
| ADS::radixSortBy TBB | 6.71 (1) | 14.6 (1) |
| ADS::radixSortBy (sequential) | 7.09 (1.1) | 15.3 (1.1) |

**parallel radixSortSoA t2** (noise A/A at most 1%)

| | pair, n = 1000000 | pair, n = 10000000 |
|---|---|---|
| ADS::radixSortSoA pool | 9.44 | 30.4 |
| ADS::radixSortSoA FastFlow | 13.6 (1.4) | 35.5 (1.2) |
| ADS::radixSortSoA OpenMP | 11.5 (1.2) | 31.5 (1) |
| ADS::radixSortSoA TBB | 9.85 (1) | 30.7 (1) |
| ADS::radixSortSoA (sequential) | 8.05 (0.85) | 17.9 (0.59) |

**parallel eliasFano t2** (noise A/A at most 0%)

| | build, n = 1000000 | build, n = 10000000 |
|---|---|---|
| ADS::EliasFano pool | 1.45 | 5.07 |
| ADS::EliasFano FastFlow | 2.68 (1.8) | 6.35 (1.3) |
| ADS::EliasFano OpenMP | 1.47 (1) | 5.5 (1.1) |
| ADS::EliasFano TBB | 1.49 (1) | 5.66 (1.1) |
| ADS::EliasFano (sequential) | 3.19 (2.2) | 4.99 (0.98) |

**parallel groupByKey t2** (noise A/A at most 0%)

| | zipf, n = 1000000 | zipf, n = 10000000 |
|---|---|---|
| ADS::groupByKey pool | 23.3 | 58.2 |
| ADS::groupByKey FastFlow | 38.7 (1.7) | 72.3 (1.2) |
| ADS::groupByKey OpenMP | 25 (1.1) | 58.6 (1) |
| ADS::groupByKey TBB | 28.6 (1.2) | 58.3 (1) |
| parlay::group_by_key | 23.2 (1) | 17.4 (0.3) |

**parallel randomPermutation t2** (noise A/A at most 5%)

| | size_t, n = 1000000 | size_t, n = 10000000 |
|---|---|---|
| ADS::randomPermutation pool | 4.25 | 10.9 |
| ADS::randomPermutation FastFlow | 7.51 (1.8) | 16.9 (1.6) |
| ADS::randomPermutation OpenMP | 5.25 (1.2) | 11.6 (1.1) |
| ADS::randomPermutation TBB | 4.42 (1) | 10.9 (1) |
| parlay::random_permutation | 3.81 (0.9) | 4.72 (0.43) |

**parallel tokens t2** (noise A/A at most 0%)

| | words, n = 1000000 | words, n = 10000000 |
|---|---|---|
| ADS::tokens pool | 6.77 | 6.78 |
| ADS::tokens FastFlow | 12 (1.8) | 12.1 (1.8) |
| ADS::tokens OpenMP | 7.2 (1.1) | 7.18 (1.1) |
| ADS::tokens TBB | 6.82 (1) | 6.85 (1) |
| parlay::tokens | 4.59 (0.68) | 4.44 (0.65) |

**parallel hash insert t2** (noise A/A at most 1%)

| | uint64, n = 1000000 | uint64, n = 4000000 |
|---|---|---|
| ADS::ConcurrentFlatTable | 19.9 | 34.1 |
| ADS::ConcurrentFlatTable (keys only) | 9.34 (0.47) | 21.6 (0.63) |
| ADS::ConcurrentFlatTable (Inserter) | 17.2 (0.87) | 26.5 (0.78) |
| ADS::ConcurrentFlatTable (keys only, Inserter) | 6.86 (0.35) | 14.3 (0.42) |
| ADS::ConcurrentCuckooTable | 22.2 (1.1) | 28.7 (0.84) |
| tbb::concurrent_hash_map | 48.9 (2.5) | 71.8 (2.1) |
| tbb::concurrent_unordered_map | 100 (5.1) | 177 (5.2) |
| libcuckoo::cuckoohash_map | 42.2 (2.1) | 81.9 (2.4) |
| boost::concurrent_flat_map | 38.2 (1.9) | 53.7 (1.6) |
| parlay::hashtable (keys only) | 11 (0.55) | 16.4 (0.48) |
| growt uaGrow | 16 (0.81) | 23.1 (0.68) |
| growt usGrow | 18.6 (0.94) | 27.4 (0.8) |

**parallel hash find t2** (noise A/A at most 3%)

| | uint64, n = 1000000 | uint64, n = 4000000 |
|---|---|---|
| ADS::ConcurrentFlatTable | 16.6 | 30.5 |
| ADS::ConcurrentFlatTable (keys only) | 15.4 (0.92) | 32.4 (1.1) |
| ADS::ConcurrentFlatTable (Inserter) | 16.7 (1) | 30.2 (0.99) |
| ADS::ConcurrentFlatTable (keys only, Inserter) | 15.7 (0.94) | 32.5 (1.1) |
| ADS::ConcurrentCuckooTable | 11.5 (0.69) | 19.4 (0.64) |
| tbb::concurrent_hash_map | 22.5 (1.4) | 35.8 (1.2) |
| tbb::concurrent_unordered_map | 29.7 (1.8) | 51.3 (1.7) |
| libcuckoo::cuckoohash_map | 17.6 (1.1) | 32.5 (1.1) |
| boost::concurrent_flat_map | 10.3 (0.62) | 19.2 (0.63) |
| parlay::hashtable (keys only) | 5.9 (0.35) | 9.99 (0.33) |
| growt uaGrow | 10.2 (0.62) | 18.4 (0.6) |
| growt usGrow | 11.3 (0.68) | 20.1 (0.66) |

**parallel hash find absent t2** (noise A/A at most 1%)

| | uint64, n = 1000000 | uint64, n = 4000000 |
|---|---|---|
| ADS::ConcurrentFlatTable | 16.2 | 28.5 |
| ADS::ConcurrentFlatTable (keys only) | 14.7 (0.9) | 33.2 (1.2) |
| ADS::ConcurrentFlatTable (Inserter) | 16.3 (1) | 28.4 (0.99) |
| ADS::ConcurrentFlatTable (keys only, Inserter) | 14.9 (0.92) | 33.4 (1.2) |
| ADS::ConcurrentCuckooTable | 3.76 (0.23) | 5.64 (0.2) |
| tbb::concurrent_hash_map | 22.9 (1.4) | 35.8 (1.3) |
| tbb::concurrent_unordered_map | 36.2 (2.2) | 62.1 (2.2) |
| libcuckoo::cuckoohash_map | 15.2 (0.94) | 29.1 (1) |
| boost::concurrent_flat_map | 3.62 (0.22) | 5 (0.18) |
| parlay::hashtable (keys only) | 9.2 (0.57) | 15.3 (0.54) |
| growt uaGrow | 14.5 (0.89) | 25.2 (0.88) |
| growt usGrow | 15.6 (0.96) | 26.9 (0.94) |

**parallel hash insert grow t2** (noise A/A at most 5%)

| | uint64, n = 1000000 | uint64, n = 4000000 |
|---|---|---|
| ADS::ConcurrentFlatTable | 43.8 | 66.4 |
| ADS::ConcurrentFlatTable (keys only) | 19.3 (0.44) | 34.4 (0.52) |
| ADS::ConcurrentFlatTable (Inserter) | 42.1 (0.96) | 57.7 (0.87) |
| ADS::ConcurrentFlatTable (keys only, Inserter) | 16.6 (0.38) | 31.8 (0.48) |
| ADS::ConcurrentCuckooTable | 46.5 (1.1) | 57.4 (0.86) |
| tbb::concurrent_hash_map | 71.9 (1.6) | 116 (1.7) |
| tbb::concurrent_unordered_map | 85 (1.9) | 154 (2.3) |
| libcuckoo::cuckoohash_map | 79.3 (1.8) | 125 (1.9) |
| boost::concurrent_flat_map | 62 (1.4) | 78.5 (1.2) |
| growt uaGrow | 37.3 (0.85) | 50.7 (0.76) |
| growt usGrow | 36.2 (0.83) | 50.7 (0.76) |

**parallel hash find-or-insert t2** (noise A/A at most 1%)

| | uint64, n = 1000000 | uint64, n = 4000000 |
|---|---|---|
| ADS::ConcurrentFlatTable | 17.6 | 30 |
| ADS::ConcurrentFlatTable (keys only) | 9.84 (0.56) | 19.6 (0.65) |
| ADS::ConcurrentFlatTable (Inserter) | 16.6 (0.94) | 27.4 (0.91) |
| ADS::ConcurrentFlatTable (keys only, Inserter) | 7.99 (0.45) | 15 (0.5) |
| ADS::ConcurrentCuckooTable | 24.2 (1.4) | 36 (1.2) |
| tbb::concurrent_hash_map | 46.2 (2.6) | 69.9 (2.3) |
| tbb::concurrent_unordered_map | 72 (4.1) | 125 (4.2) |
| libcuckoo::cuckoohash_map | 34.6 (2) | 67 (2.2) |
| boost::concurrent_flat_map | 26.9 (1.5) | 41.6 (1.4) |
| parlay::hashtable (keys only) | 8.97 (0.51) | 13.3 (0.44) |
| growt uaGrow | 16.8 (0.95) | 25.9 (0.87) |
| growt usGrow | 17.2 (0.98) | 26.7 (0.89) |

**parallel hash mixed 90/10 t2** (noise A/A at most 1%)

| | uint64, n = 1000000 | uint64, n = 4000000 |
|---|---|---|
| ADS::ConcurrentFlatTable | 17.1 | 27.8 |
| ADS::ConcurrentFlatTable (keys only) | 15.7 (0.92) | 32.1 (1.2) |
| ADS::ConcurrentFlatTable (Inserter) | 17.2 (1) | 28.6 (1) |
| ADS::ConcurrentFlatTable (keys only, Inserter) | 15.7 (0.92) | 30.8 (1.1) |
| ADS::ConcurrentCuckooTable | 11.5 (0.67) | 17.3 (0.62) |
| tbb::concurrent_hash_map | 25.3 (1.5) | 42.8 (1.5) |
| tbb::concurrent_unordered_map | 43.8 (2.6) | 87.5 (3.2) |
| libcuckoo::cuckoohash_map | 22.3 (1.3) | 37.9 (1.4) |
| boost::concurrent_flat_map | 10.8 (0.63) | 17.2 (0.62) |
| parlay::hashtable (keys only) | 7.51 (0.44) | 11.1 (0.4) |
| growt uaGrow | 14.1 (0.82) | 20.7 (0.74) |
| growt usGrow | 14.8 (0.87) | 23.3 (0.84) |

**parallel closed find-or-insert t2** (noise A/A at most 0%)

| | state32, n = 1000000 | state32, n = 4000000 |
|---|---|---|
| ADS::ConcurrentFlatTable | 51.1 | 66.6 |
| ADS::ConcurrentCuckooTable | 72.8 (1.4) | 84.9 (1.3) |
| tbb::concurrent_hash_map | 90.7 (1.8) | 109 (1.6) |
| libcuckoo::cuckoohash_map | 97.3 (1.9) | 119 (1.8) |
| growt uaGrow | 85.1 (1.7) | 107 (1.6) |

**parallel closed find t2** (noise A/A at most 0%)

| | state32, n = 1000000 | state32, n = 4000000 |
|---|---|---|
| ADS::ConcurrentFlatTable | 63.5 | 77.8 |
| ADS::ConcurrentCuckooTable | 38.5 (0.61) | 45.9 (0.59) |
| tbb::concurrent_hash_map | 42.3 (0.67) | 52.9 (0.68) |
| libcuckoo::cuckoohash_map | 32.4 (0.51) | 42.3 (0.54) |
| growt uaGrow | 25.1 (0.4) | 35 (0.45) |

**parallel omap load t2** (noise A/A at most 0%)

| | uint64, n = 1000000 | uint64, n = 4000000 |
|---|---|---|
| ADS::ConcurrentBTreeMap | 125 | 185 |
| tbb::concurrent_map | 237 (1.9) | 446 (2.4) |
| BTreeOLC (Leis et al.) | 89.1 (0.71) | 129 (0.7) |

**parallel omap read-heavy 95/5 t2** (noise A/A at most 0%)

| | uint64, n = 1000000 | uint64, n = 4000000 |
|---|---|---|
| ADS::ConcurrentBTreeMap | 85.6 | 148 |
| tbb::concurrent_map | 229 (2.7) | 444 (3) |
| BTreeOLC (Leis et al.) | 74.6 (0.87) | 110 (0.75) |

**parallel omap update-heavy 50/50 t2** (noise A/A at most 0%)

| | uint64, n = 1000000 | uint64, n = 4000000 |
|---|---|---|
| ADS::ConcurrentBTreeMap | 87.9 | 147 |
| tbb::concurrent_map | 276 (3.1) | 519 (3.5) |
| BTreeOLC (Leis et al.) | 78.2 (0.89) | 117 (0.79) |

**parallel omap churn 50/50 t2** (noise A/A at most 1%)

| | uint64, n = 1000000 | uint64, n = 4000000 |
|---|---|---|
| ADS::ConcurrentBTreeMap | 133 | 252 |

**parallel omap scan 95/5 t2** (noise A/A at most 1%)

| | uint64, n = 1000000 | uint64, n = 4000000 |
|---|---|---|
| ADS::ConcurrentBTreeMap | 145 | 256 |
| tbb::concurrent_map | 1.78e+03 (12) | 3.14e+03 (12) |
| BTreeOLC (Leis et al.) | 98 (0.68) | 189 (0.74) |

**parallel pq fill-drain t2** (noise A/A at most 2%)

| | uint64, n = 1000000 | uint64, n = 4000000 |
|---|---|---|
| ADS::MultiQueue | 81.4 | 110 |
| ADS::MultiQueue s=1 | 107 (1.3) | 136 (1.2) |
| ADS::MultiQueue c=4 s=64 | 65.5 (0.8) | 93.6 (0.85) |
| ADS::MultiQueue exact | 235 (2.9) | 300 (2.7) |
| tbb::concurrent_priority_queue | 318 (3.9) | 399 (3.6) |
| multiqueue (Williams et al.) | 95.6 (1.2) | 123 (1.1) |
| multiqueue (Williams et al.) s=1 | 122 (1.5) | 152 (1.4) |
| k-LSM k=256 | 153 (1.9) | 172 (1.6) |
| k-LSM k=4096 | 169 (2.1) | 192 (1.7) |

**parallel pq hold t2** (noise A/A at most 2%)

| | uint64, n = 1000000 | uint64, n = 4000000 |
|---|---|---|
| ADS::MultiQueue | 34.6 | 44.7 |
| ADS::MultiQueue s=1 | 68.1 (2) | 75 (1.7) |
| ADS::MultiQueue c=4 s=64 | 15.8 (0.46) | 22.3 (0.5) |
| ADS::MultiQueue exact | 137 (4) | 152 (3.4) |
| tbb::concurrent_priority_queue | 136 (3.9) | 172 (3.8) |
| multiqueue (Williams et al.) | 32 (0.93) | 45.1 (1) |
| multiqueue (Williams et al.) s=1 | 72.7 (2.1) | 74.8 (1.7) |
| k-LSM k=256 | 33.5 (0.97) | 39.8 (0.89) |
| k-LSM k=4096 | 35.2 (1) | 35 (0.78) |

**parallel pq rank error mean t2** (noise A/A at most 1%)

| | uint64, n = 1000000 |
|---|---|
| ADS::MultiQueue | 2.13 |
| ADS::MultiQueue s=1 | 1.45 (0.68) |
| ADS::MultiQueue c=4 s=64 | 7.29 (3.4) |
| ADS::MultiQueue exact | 0.0002 (9.4e-05) |
| multiqueue (Williams et al.) | 2.09 (0.98) |
| multiqueue (Williams et al.) s=1 | 1.45 (0.68) |
| k-LSM k=256 | 87.8 (41) |
| k-LSM k=4096 | 120 (56) |

**parallel pq rank error max t2** (noise A/A at most 26%)

| | uint64, n = 1000000 |
|---|---|
| ADS::MultiQueue | 58 |
| ADS::MultiQueue s=1 | 158 (2.7) |
| ADS::MultiQueue c=4 s=64 | 49 (0.84) |
| ADS::MultiQueue exact | 1 (0.017) |
| multiqueue (Williams et al.) | 74 (1.3) |
| multiqueue (Williams et al.) s=1 | 74 (1.3) |
| k-LSM k=256 | 210 (3.6) |
| k-LSM k=4096 | 256 (4.4) |

**parallel bnb w0 t2** (noise A/A at most 1%)

| | uint64, n = 262143 | uint64, n = 2097151 |
|---|---|---|
| ADS::StealingFrontier | 42.8 | 55.6 |
| ADS::MultiQueue | 61.3 (1.4) | 68.5 (1.2) |
| tbb::concurrent_priority_queue | 268 (6.3) | 304 (5.5) |
| ADS::StealingFrontier spin | 42.7 (1) | 55.6 (1) |
| ADS::StealingFrontier bounds | 74.8 (1.7) | 94.1 (1.7) |
| std::priority_queue locked, half stolen | 39.4 (0.92) | 57.9 (1) |

**parallel bnb w256 t2** (noise A/A at most 0%)

| | uint64, n = 262143 | uint64, n = 2097151 |
|---|---|---|
| ADS::StealingFrontier | 491 | 508 |
| ADS::MultiQueue | 507 (1) | 517 (1) |
| tbb::concurrent_priority_queue | 559 (1.1) | 575 (1.1) |
| ADS::StealingFrontier spin | 491 (1) | 508 (1) |
| ADS::StealingFrontier bounds | 533 (1.1) | 556 (1.1) |
| std::priority_queue locked, half stolen | 481 (0.98) | 504 (0.99) |

**parallel bnb-dive w0 t2** (noise A/A at most 0%)

| | uint64, n = 262143 | uint64, n = 2097151 |
|---|---|---|
| ADS::StealingFrontier | 15.5 | 15.7 |
| ADS::MultiQueue | 33.2 (2.1) | 33.4 (2.1) |
| tbb::concurrent_priority_queue | 104 (6.7) | 105 (6.7) |
| ADS::StealingFrontier spin | 15.5 (1) | 15.5 (0.99) |
| ADS::StealingFrontier bounds | 33.4 (2.2) | 33.3 (2.1) |
| std::priority_queue locked, half stolen | 13.2 (0.86) | 13 (0.83) |

**parallel bnb-dive w256 t2** (noise A/A at most 0%)

| | uint64, n = 262143 | uint64, n = 2097151 |
|---|---|---|
| ADS::StealingFrontier | 469 | 469 |
| ADS::MultiQueue | 471 (1) | 472 (1) |
| tbb::concurrent_priority_queue | 499 (1.1) | 500 (1.1) |
| ADS::StealingFrontier spin | 469 (1) | 469 (1) |
| ADS::StealingFrontier bounds | 487 (1) | 486 (1) |
| std::priority_queue locked, half stolen | 457 (0.97) | 457 (0.97) |

**joins union t2** (no A/A run: the noise is that of the other tables)

| | m=1000000, n = 1000000 | m=10000, n = 1000000 |
|---|---|---|
| std::map | 83.1 | 4.33 |
| A/A | 83.2 (1) | 4.32 (1) |
| AVLTree | 40.8 (0.49) | 6.21 (1.4) |
| AVLTree pool | 20.5 (0.25) | 3.12 (0.72) |
| RedBlackTree | 47.5 (0.57) | 7.31 (1.7) |
| RedBlackTree pool | 24.1 (0.29) | 3.78 (0.87) |
| Treap | 48.1 (0.58) | 7.35 (1.7) |
| Treap pool | 23.8 (0.29) | 3.63 (0.84) |
| JoinAVLTree | 37 (0.45) | 5.87 (1.4) |
| JoinAVLTree pool | 18.9 (0.23) | 2.98 (0.69) |
| JoinRedBlackTree | 46 (0.55) | 7.49 (1.7) |
| JoinRedBlackTree pool | 23.1 (0.28) | 3.79 (0.88) |
| WeightBalancedTree | 36.9 (0.44) | 6.27 (1.4) |
| WeightBalancedTree pool | 18.8 (0.23) | 3.21 (0.74) |
| JoinTreap | 46.7 (0.56) | 7.05 (1.6) |
| JoinTreap pool | 23.2 (0.28) | 3.54 (0.82) |
| PackedMemoryArray | 6.61 (0.08) | 1.09 (0.25) |
| PackedMemoryArray pool | 3.93 (0.047) | 0.567 (0.13) |
| CompressedPackedMemoryArray | 13.5 (0.16) | 4.25 (0.98) |
| CompressedPackedMemoryArray pool | 7.38 (0.089) | 2.14 (0.49) |
| CPMA authors spmae | 4.87 (0.059) | 0.721 (0.17) |
| CPMA authors scpmae | 6.99 (0.084) | 1.31 (0.3) |
| PAM AVL | 34.8 (0.42) | 4.73 (1.1) |
| PAM RB | 36.8 (0.44) | 6.16 (1.4) |
| PAM WB | 31.5 (0.38) | 4.78 (1.1) |
| PAM treap | 41.3 (0.5) | 5.78 (1.3) |

**joins intersection t2** (no A/A run: the noise is that of the other tables)

| | m=1000000, n = 1000000 | m=10000, n = 1000000 |
|---|---|---|
| std::map | 115 | 27.5 |
| A/A | 115 (0.99) | 27.3 (0.99) |
| AVLTree | 47.1 (0.41) | 31.9 (1.2) |
| AVLTree pool | 25.3 (0.22) | 22.3 (0.81) |
| RedBlackTree | 57.7 (0.5) | 38.5 (1.4) |
| RedBlackTree pool | 30.9 (0.27) | 28.8 (1) |
| Treap | 51.4 (0.45) | 34.7 (1.3) |
| Treap pool | 27.1 (0.23) | 21.4 (0.78) |
| JoinAVLTree | 43.1 (0.37) | 23.5 (0.86) |
| JoinAVLTree pool | 23.5 (0.2) | 21.1 (0.77) |
| JoinRedBlackTree | 49.9 (0.43) | 24.6 (0.9) |
| JoinRedBlackTree pool | 26.6 (0.23) | 21.7 (0.79) |
| WeightBalancedTree | 43.4 (0.38) | 24.1 (0.88) |
| WeightBalancedTree pool | 23.3 (0.2) | 18.7 (0.68) |
| JoinTreap | 49.4 (0.43) | 26.7 (0.97) |
| JoinTreap pool | 26.4 (0.23) | 21 (0.77) |
| PAM AVL | 51.3 (0.44) | 40.8 (1.5) |
| PAM RB | 54.4 (0.47) | 41 (1.5) |
| PAM WB | 49.5 (0.43) | 39.5 (1.4) |
| PAM treap | 56.8 (0.49) | 43.9 (1.6) |

**joins difference t2** (no A/A run: the noise is that of the other tables)

| | m=1000000, n = 1000000 | m=10000, n = 1000000 |
|---|---|---|
| std::map | 89.3 | 5.64 |
| A/A | 87.8 (0.98) | 5.61 (0.99) |
| AVLTree | 47.1 (0.53) | 7 (1.2) |
| AVLTree pool | 25.1 (0.28) | 3.54 (0.63) |
| RedBlackTree | 59.5 (0.67) | 8.57 (1.5) |
| RedBlackTree pool | 31.9 (0.36) | 4.46 (0.79) |
| Treap | 52.1 (0.58) | 7.92 (1.4) |
| Treap pool | 27 (0.3) | 3.91 (0.69) |
| JoinAVLTree | 44 (0.49) | 6.67 (1.2) |
| JoinAVLTree pool | 23.7 (0.27) | 3.41 (0.6) |
| JoinRedBlackTree | 52.1 (0.58) | 8.67 (1.5) |
| JoinRedBlackTree pool | 27.3 (0.31) | 4.37 (0.77) |
| WeightBalancedTree | 44.1 (0.49) | 7.1 (1.3) |
| WeightBalancedTree pool | 23.4 (0.26) | 3.65 (0.65) |
| JoinTreap | 50.7 (0.57) | 7.64 (1.4) |
| JoinTreap pool | 26.6 (0.3) | 3.84 (0.68) |
| PackedMemoryArray | 3.84 (0.043) | 1.2 (0.21) |
| PackedMemoryArray pool | 2.24 (0.025) | 0.642 (0.11) |
| CompressedPackedMemoryArray | 8.2 (0.092) | 4.24 (0.75) |
| CompressedPackedMemoryArray pool | 4.17 (0.047) | 2.17 (0.38) |
| CPMA authors spmae | 2.59 (0.029) | 0.499 (0.088) |
| CPMA authors scpmae | 3.89 (0.044) | 1.09 (0.19) |
| PAM AVL | 48 (0.54) | 4.4 (0.78) |
| PAM RB | 51 (0.57) | 4.64 (0.82) |
| PAM WB | 46.4 (0.52) | 4.21 (0.75) |
| PAM treap | 53.6 (0.6) | 5.8 (1) |

**joins multi-insert t2** (no A/A run: the noise is that of the other tables)

| | m=1000000, n = 1000000 | m=10000, n = 1000000 |
|---|---|---|
| std::map | 183 | 542 |
| A/A | 185 (1) | 539 (0.99) |
| AVLTree | 103 (0.56) | 473 (0.87) |
| AVLTree pool | 69.2 (0.38) | 264 (0.49) |
| RedBlackTree | 154 (0.84) | 606 (1.1) |
| RedBlackTree pool | 72.8 (0.4) | 334 (0.62) |
| Treap | 131 (0.71) | 684 (1.3) |
| Treap pool | 71.2 (0.39) | 363 (0.67) |
| JoinAVLTree | 101 (0.55) | 464 (0.86) |
| JoinAVLTree pool | 60 (0.33) | 263 (0.48) |
| JoinRedBlackTree | 109 (0.6) | 505 (0.93) |
| JoinRedBlackTree pool | 73.6 (0.4) | 281 (0.52) |
| WeightBalancedTree | 140 (0.76) | 528 (0.97) |
| WeightBalancedTree pool | 77.7 (0.42) | 290 (0.54) |
| JoinTreap | 128 (0.7) | 661 (1.2) |
| JoinTreap pool | 73.3 (0.4) | 357 (0.66) |
| PackedMemoryArray | 13.2 (0.072) | 112 (0.21) |
| PackedMemoryArray pool | 7.83 (0.043) | 58.1 (0.11) |
| CompressedPackedMemoryArray | 26.9 (0.15) | 429 (0.79) |
| CompressedPackedMemoryArray pool | 14.7 (0.08) | 216 (0.4) |
| CPMA authors spmae | 9.7 (0.053) | 63.8 (0.12) |
| CPMA authors scpmae | 13.9 (0.076) | 98.6 (0.18) |
| PAM AVL | 70.7 (0.39) | 386 (0.71) |
| PAM RB | 74.9 (0.41) | 389 (0.72) |
| PAM WB | 65.6 (0.36) | 361 (0.67) |
| PAM treap | 82.6 (0.45) | 514 (0.95) |

**joins build t2** (no A/A run: the noise is that of the other tables)

| | m=1000000, n = 1000000 | m=10000, n = 1000000 |
|---|---|---|
| std::map | 167 | 98.5 |
| A/A | 164 (0.98) | 98.9 (1) |
| AVLTree | 32.6 (0.2) | 32.5 (0.33) |
| AVLTree pool | 32.8 (0.2) | 32.6 (0.33) |
| RedBlackTree | 31.4 (0.19) | 31.3 (0.32) |
| RedBlackTree pool | 36.5 (0.22) | 36.8 (0.37) |
| Treap | 39.2 (0.23) | 39 (0.4) |
| Treap pool | 34.1 (0.2) | 34.1 (0.35) |
| JoinAVLTree | 42.9 (0.26) | 43.3 (0.44) |
| JoinAVLTree pool | 45.7 (0.27) | 46.7 (0.47) |
| JoinRedBlackTree | 46.4 (0.28) | 45.6 (0.46) |
| JoinRedBlackTree pool | 47.3 (0.28) | 47.6 (0.48) |
| WeightBalancedTree | 43.9 (0.26) | 44 (0.45) |
| WeightBalancedTree pool | 46.1 (0.28) | 46.2 (0.47) |
| JoinTreap | 45.2 (0.27) | 45 (0.46) |
| JoinTreap pool | 40.5 (0.24) | 40.8 (0.41) |
| PackedMemoryArray | 1.68 (0.01) | 1.69 (0.017) |
| PackedMemoryArray pool | 1.33 (0.008) | 1.32 (0.013) |
| CompressedPackedMemoryArray | 9.7 (0.058) | 9.76 (0.099) |
| CompressedPackedMemoryArray pool | 5.57 (0.033) | 5.6 (0.057) |
| CPMA authors spmae | 7.72 (0.046) | 7.67 (0.078) |
| CPMA authors scpmae | 10.9 (0.065) | 11 (0.11) |
| PAM AVL | 50.1 (0.3) | 49.8 (0.51) |
| PAM RB | 50.5 (0.3) | 50.5 (0.51) |
| PAM WB | 46.3 (0.28) | 46.2 (0.47) |
| PAM treap | 57.1 (0.34) | 57.4 (0.58) |

**joins aug-union t2** (no A/A run: the noise is that of the other tables)

| | m=1000000, n = 1000000 | m=10000, n = 1000000 |
|---|---|---|
| JoinAVLTree aug | 35.9 | 5.96 |
| JoinAVLTree aug pool | 18.1 (0.51) | 3.07 (0.52) |
| JoinRedBlackTree aug | 44.3 (1.2) | 7.62 (1.3) |
| JoinRedBlackTree aug pool | 22.3 (0.62) | 3.89 (0.65) |
| WeightBalancedTree aug | 33.1 (0.92) | 6.28 (1.1) |
| WeightBalancedTree aug pool | 16.6 (0.46) | 3.27 (0.55) |
| JoinTreap aug | 42.6 (1.2) | 7.08 (1.2) |
| JoinTreap aug pool | 21 (0.59) | 3.52 (0.59) |
| PAM AVL aug | 37 (1) | 4.91 (0.82) |
| PAM RB aug | 41.4 (1.2) | 6.73 (1.1) |
| PAM WB aug | 36.6 (1) | 5.44 (0.91) |
| PAM treap aug | 44.7 (1.2) | 6.03 (1) |

**joins aug-range t2** (no A/A run: the noise is that of the other tables)

| | m=1000000, n = 1000000 | m=10000, n = 1000000 |
|---|---|---|
| JoinAVLTree aug | 511 | 936 |
| JoinAVLTree aug pool | 262 (0.51) | 446 (0.48) |
| JoinRedBlackTree aug | 490 (0.96) | 939 (1) |
| JoinRedBlackTree aug pool | 253 (0.49) | 442 (0.47) |
| WeightBalancedTree aug | 497 (0.97) | 962 (1) |
| WeightBalancedTree aug pool | 271 (0.53) | 437 (0.47) |
| JoinTreap aug | 635 (1.2) | 1.2e+03 (1.3) |
| JoinTreap aug pool | 325 (0.64) | 556 (0.59) |
| PAM AVL aug | 291 (0.57) | 485 (0.52) |
| PAM RB aug | 291 (0.57) | 505 (0.54) |
| PAM WB aug | 281 (0.55) | 497 (0.53) |
| PAM treap aug | 395 (0.77) | 683 (0.73) |

**greedy kruskal t2** (noise A/A at most 0%)

| | gnm8, n = 1000000 | gnm8, n = 10000000 |
|---|---|---|
| ADS pool | 200 | 268 |
| ADS pool filter | 72.4 (0.36) | 93.8 (0.35) |
| parlay | 71.9 (0.36) | 103 (0.38) |
| parlay filter | 46.6 (0.23) | 75 (0.28) |

**greedy forest t2** (noise A/A at most 1%)

| | gnm8, n = 1000000 | gnm8, n = 10000000 |
|---|---|---|
| ADS pool | 20.1 | 42.3 |
| parlay | 5.62 (0.28) | 15 (0.36) |

**greedy mis t2** (noise A/A at most 0%)

| | gnm8, n = 1000000 | gnm8, n = 10000000 |
|---|---|---|
| ADS pool | 1.27 | 2.54 |
| parlay | 1.61 (1.3) | 2.01 (0.79) |

**greedy matching t2** (noise A/A at most 1%)

| | gnm8, n = 1000000 | gnm8, n = 10000000 |
|---|---|---|
| ADS pool | 7.71 | 14.7 |
| parlay | 8.66 (1.1) | 15.4 (1) |

**runtime t2** (no A/A run: the noise is that of the other tables)

| | all-to-all b1, n = 1000000 | all-to-all b64, n = 1000000 | coalesce, n = 1000000 | round-trip, n = 100000 | tree, n = 1000000 | run, n = 2 | end, n = 2 | full, n = 1000000 | stop, n = 1000000 |
|---|---|---|---|---|---|---|---|---|---|
| pool locked | 39.9 | 2.59 |  | 296 | 9.52 | 410 | 470 | 7.32 | 1.4e+03 |
| A/A | 50.7 (1.3) | 2.78 (1.1) |  | 261 (0.88) | 8.91 (0.94) | 450 (1.1) | 520 (1.1) | 7.32 (1) | 2.58e+03 (1.8) |
| pool locked-std | 42.3 (1.1) | 2.76 (1.1) |  | 251 (0.85) | 8.84 (0.93) | 410 (1) | 520 (1.1) | 7.29 (1) | 1.86e+03 (1.3) |
| pool inbox | 413 (10) | 6.62 (2.6) |  | 2.61e+03 (8.8) | 13.3 (1.4) | 410 (1) | 440 (0.94) | 9.25 (1.3) | 2.87e+03 (2) |
| pool lanes | 16.1 (0.4) | 1.28 (0.49) |  | 1.31e+03 (4.4) | 15 (1.6) | 400 (0.98) | 510 (1.1) | 8.34 (1.1) | 2.29e+03 (1.6) |
| pool mesh | 21.5 (0.54) | 1.27 (0.49) |  | 307 (1) | 9.05 (0.95) | 360 (0.88) | 480 (1) | 14.8 (2) | 1.94e+03 (1.4) |
| pool mesh-c64 |  |  |  |  |  |  |  | 500 (68) |  |
| pool mesh coalesce |  |  | 9.2 |  |  |  |  |  |  |
| pool mesh coalesce-std |  |  | 17.8 |  |  |  |  |  |  |
| pool ff-mesh | 26.8 (0.67) | 2.7 (1) |  |  |  |  |  |  |  |
| omp locked | 91.6 (2.3) | 1.08 (0.42) |  | 327 (1.1) | 8.97 (0.94) | 720 (1.8) | 860 (1.8) | 5.45 (0.74) | 2.26e+03 (1.6) |
| omp locked-std | 41.6 (1) | 2.9 (1.1) |  | 261 (0.88) | 8.9 (0.93) | 710 (1.7) | 870 (1.9) | 6.42 (0.88) | 2.31e+03 (1.6) |
| omp inbox | 418 (10) | 6.83 (2.6) |  | 2.58e+03 (8.7) | 13.5 (1.4) | 720 (1.8) | 880 (1.9) | 9.45 (1.3) | 2.41e+03 (1.7) |
| omp lanes | 16 (0.4) | 1.13 (0.44) |  | 1.21e+03 (4.1) | 14.8 (1.6) | 710 (1.7) | 780 (1.7) | 8.86 (1.2) | 2.49e+03 (1.8) |
| omp mesh | 19.6 (0.49) | 1.22 (0.47) |  | 194 (0.66) | 9.09 (0.95) | 710 (1.7) | 890 (1.9) | 6.63 (0.91) | 3.17e+03 (2.3) |
| omp mesh-c64 |  |  |  |  |  |  |  | 501 (68) |  |
| omp mesh coalesce |  |  | 9.11 |  |  |  |  |  |  |
| omp mesh coalesce-std |  |  | 16.9 |  |  |  |  |  |  |
| omp ff-mesh | 19 (0.48) | 2.3 (0.89) |  |  |  |  |  |  |  |
| tbb locked | 27.4 (0.69) | 1.55 (0.6) |  | 252 (0.85) | 8.98 (0.94) | 7.22e+03 (18) | 5.02e+03 (11) | 5.33 (0.73) | 2.25e+03 (1.6) |
| tbb locked-std | 43.5 (1.1) | 2.99 (1.2) |  | 269 (0.91) | 8.95 (0.94) | 8.83e+03 (22) | 4.94e+03 (11) | 6.3 (0.86) | 2.32e+03 (1.7) |
| tbb inbox | 427 (11) | 6.69 (2.6) |  | 2.58e+03 (8.7) | 13.5 (1.4) | 7.57e+03 (18) | 4.7e+03 (10) | 9.43 (1.3) | 2.68e+03 (1.9) |
| tbb lanes | 16.2 (0.41) | 1.17 (0.45) |  | 1.8e+03 (6.1) | 17.6 (1.8) | 7.56e+03 (18) | 4.69e+03 (10) | 8.21 (1.1) | 8.24e+03 (5.9) |
| tbb mesh | 21.1 (0.53) | 1.25 (0.48) |  | 206 (0.7) | 9.14 (0.96) | 7.23e+03 (18) | 4.69e+03 (10) | 6.47 (0.88) | 3.86e+03 (2.8) |
| tbb mesh-c64 |  |  |  |  |  |  |  | 496 (68) |  |
| tbb mesh coalesce |  |  | 9.15 |  |  |  |  |  |  |
| tbb mesh coalesce-std |  |  | 17 |  |  |  |  |  |  |
| tbb ff-mesh | 19 (0.48) | 2.3 (0.89) |  |  |  |  |  |  |  |
| ff locked | 16 (0.4) | 1.79 (0.69) |  | 263 (0.89) | 8.95 (0.94) | 1.56e+04 (38) | 1.59e+04 (34) | 5.23 (0.71) | 4.57e+04 (33) |
| ff locked-std | 45 (1.1) | 2.94 (1.1) |  | 292 (0.99) | 9.06 (0.95) | 1.59e+04 (39) | 1.6e+04 (34) | 5.94 (0.81) | 4.74e+04 (34) |
| ff inbox | 409 (10) | 7.41 (2.9) |  | 2.6e+03 (8.8) | 13.5 (1.4) | 1.62e+04 (40) | 1.6e+04 (34) | 9.62 (1.3) | 4.71e+04 (34) |
| ff lanes | 15.9 (0.4) | 1.15 (0.44) |  | 1.23e+03 (4.1) | 15.5 (1.6) | 1.46e+04 (36) | 1.5e+04 (32) | 8.7 (1.2) | 4.68e+04 (33) |
| ff mesh | 19.9 (0.5) | 1.25 (0.48) |  | 189 (0.64) | 9.21 (0.97) | 1.44e+04 (35) | 1.5e+04 (32) | 8.07 (1.1) | 4.66e+04 (33) |
| ff mesh-c64 |  |  |  |  |  |  |  | 480 (66) |  |
| ff mesh coalesce |  |  | 9.56 |  |  |  |  |  |  |
| ff mesh coalesce-std |  |  | 17.3 |  |  |  |  |  |  |
| ff ff-mesh | 19.5 (0.49) | 2.38 (0.92) |  |  |  |  |  |  |  |

**parallel sort uint64 t4** (noise A/A at most 6%)

| | random, n = 1000000 | sorted, n = 1000000 | reversed, n = 1000000 | few, n = 1000000 | organ, n = 1000000 | runs16, n = 1000000 | random, n = 10000000 | sorted, n = 10000000 | reversed, n = 10000000 | few, n = 10000000 | organ, n = 10000000 | runs16, n = 10000000 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| tbb::parallel_sort | 18.3 | 0.163 | 2.7 | 9.46 | 6.92 | 8.9 | 20.6 | 0.277 | 4.08 | 10 | 8.69 | 10.9 |
| ADS::sort pool | 2.1 (0.11) | 0.104 (0.64) | 0.379 (0.14) | 0.571 (0.06) | 0.966 (0.14) | 2.78 (0.31) | 2.99 (0.15) | 0.198 (0.71) | 0.382 (0.094) | 0.563 (0.056) | 1.4 (0.16) | 3.2 (0.29) |
| ADS::sort FastFlow | 3.02 (0.16) | 0.137 (0.84) | 0.414 (0.15) | 0.677 (0.072) | 1.21 (0.17) | 3.66 (0.41) | 4.33 (0.21) | 0.199 (0.72) | 0.424 (0.1) | 0.833 (0.083) | 1.61 (0.19) | 4.03 (0.37) |
| ADS::sort OpenMP | 2.08 (0.11) | 0.106 (0.65) | 0.4 (0.15) | 0.452 (0.048) | 1.04 (0.15) | 2.79 (0.31) | 3.15 (0.15) | 0.208 (0.75) | 0.497 (0.12) | 0.955 (0.096) | 1.4 (0.16) | 3.24 (0.3) |
| ADS::sort TBB | 2.17 (0.12) | 0.127 (0.78) | 0.35 (0.13) | 0.759 (0.08) | 1.8 (0.26) | 2.83 (0.32) | 3.15 (0.15) | 0.215 (0.78) | 0.447 (0.11) | 0.937 (0.094) | 2.06 (0.24) | 3.22 (0.3) |
| ADS::learnedSort pool | 2.38 (0.13) | 1.36 (8.3) | 2.2 (0.81) | 0.494 (0.052) | 2.28 (0.33) | 2.6 (0.29) | 3.28 (0.16) | 1.43 (5.2) | 2.44 (0.6) | 0.569 (0.057) | 2.48 (0.29) | 2.19 (0.2) |
| std::sort(par) | 16.7 (0.91) | 0.992 (6.1) | 1.78 (0.66) | 6.48 (0.68) | 1.61 (0.23) | 2.11 (0.24) | 22.3 (1.1) | 1.9 (6.9) | 5.22 (1.3) | 9.94 (0.99) | 4.15 (0.48) | 4.4 (0.41) |
| __gnu_parallel::sort | 13.6 (0.74) | 2 (12) | 1.43 (0.53) | 4.84 (0.51) | 2.06 (0.3) | 7.8 (0.88) | 15.7 (0.76) | 3.27 (12) | 2.5 (0.61) | 5.59 (0.56) | 3.2 (0.37) | 11.9 (1.1) |
| ips4o::parallel::sort | 5.45 (0.3) | 0.0694 (0.43) | 4.91 (1.8) | 1.02 (0.11) | 4.55 (0.66) | 5.42 (0.61) | 5.96 (0.29) | 0.2 (0.72) | 5.4 (1.3) | 1.14 (0.11) | 5.15 (0.59) | 5.93 (0.55) |
| ips2ra::parallel::sort | 3.3 (0.18) | 1.44 (8.8) | 1.79 (0.66) | 0.685 (0.072) | 2.04 (0.29) | 2.4 (0.27) | 5.05 (0.25) | 1.49 (5.4) | 1.83 (0.45) | 1.29 (0.13) | 2.11 (0.24) | 2.5 (0.23) |
| ff_DC mergesort (ADS leaves) | 10.9 (0.6) | 1.95 (12) | 1.76 (0.65) | 2.33 (0.25) | 1.94 (0.28) | 2.57 (0.29) | 15.5 (0.75) | 7.55 (27) | 7.41 (1.8) | 7.77 (0.78) | 7.45 (0.86) | 7.73 (0.71) |
| parlay::sort_inplace | 16 (0.87) | 8.99 (55) | 9.76 (3.6) | 3.26 (0.34) | 11.2 (1.6) | 12.4 (1.4) | 16.2 (0.78) | 8.36 (30) | 9.28 (2.3) | 3.29 (0.33) | 10.4 (1.2) | 11.8 (1.1) |
| parlay::integer_sort_inplace | 4.02 (0.22) | 1.9 (12) | 1.94 (0.72) | 1.01 (0.11) | 1.99 (0.29) | 2.1 (0.24) | 3.95 (0.19) | 3.4 (12) | 3.32 (0.81) | 1.76 (0.18) | 4.23 (0.49) | 4.07 (0.37) |

**parallel sort double t4** (noise A/A at most 11%)

| | random, n = 1000000 | sorted, n = 1000000 | reversed, n = 1000000 | few, n = 1000000 | organ, n = 1000000 | runs16, n = 1000000 | random, n = 10000000 | sorted, n = 10000000 | reversed, n = 10000000 | few, n = 10000000 | organ, n = 10000000 | runs16, n = 10000000 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| tbb::parallel_sort | 24 | 0.156 | 2.82 | 12 | 8.27 | 11.9 | 28.4 | 0.262 | 4.52 | 12.5 | 10.6 | 13.7 |
| ADS::sort pool | 3.12 (0.13) | 0.125 (0.8) | 0.236 (0.084) | 0.954 (0.079) | 1.48 (0.18) | 4.72 (0.4) | 3.81 (0.13) | 0.198 (0.75) | 0.38 (0.084) | 1.06 (0.085) | 1.83 (0.17) | 5.05 (0.37) |
| ADS::sort FastFlow | 3.75 (0.16) | 0.137 (0.88) | 0.276 (0.098) | 1.26 (0.1) | 1.81 (0.22) | 6.16 (0.52) | 5.06 (0.18) | 0.199 (0.76) | 0.423 (0.094) | 1.39 (0.11) | 2.19 (0.21) | 6.5 (0.48) |
| ADS::sort OpenMP | 2.76 (0.12) | 0.106 (0.68) | 0.249 (0.088) | 0.962 (0.08) | 1.51 (0.18) | 4.71 (0.4) | 3.8 (0.13) | 0.207 (0.79) | 0.415 (0.092) | 1.18 (0.094) | 1.84 (0.17) | 5.08 (0.37) |
| ADS::sort TBB | 5.11 (0.21) | 0.221 (1.4) | 0.335 (0.12) | 1.85 (0.15) | 1.49 (0.18) | 4.75 (0.4) | 3.82 (0.13) | 0.24 (0.92) | 0.438 (0.097) | 1.87 (0.15) | 2.97 (0.28) | 5.08 (0.37) |
| ADS::learnedSort pool | 3.08 (0.13) | 1.54 (9.9) | 2.38 (0.84) | 1.04 (0.087) | 2.45 (0.3) | 2.89 (0.24) | 3.85 (0.14) | 1.64 (6.3) | 2.6 (0.58) | 1.11 (0.089) | 2.65 (0.25) | 2.5 (0.18) |
| std::sort(par) | 23.7 (0.99) | 0.973 (6.2) | 1.97 (0.7) | 8.29 (0.69) | 1.7 (0.21) | 2.07 (0.17) | 30.4 (1.1) | 1.84 (7) | 5.27 (1.2) | 11.8 (0.95) | 4.03 (0.38) | 4.22 (0.31) |
| __gnu_parallel::sort | 20.5 (0.86) | 1.98 (13) | 1.56 (0.55) | 6.79 (0.56) | 2.04 (0.25) | 10.1 (0.85) | 24 (0.84) | 3.17 (12) | 2.6 (0.58) | 7.38 (0.59) | 3.11 (0.29) | 14.4 (1.1) |
| ips4o::parallel::sort | 7.04 (0.29) | 0.0829 (0.53) | 5.81 (2.1) | 1.29 (0.11) | 5.89 (0.71) | 7.01 (0.59) | 7.68 (0.27) | 0.203 (0.77) | 6.41 (1.4) | 1.4 (0.11) | 6.52 (0.62) | 7.61 (0.56) |
| ff_DC mergesort (ADS leaves) | 13.7 (0.57) | 2 (13) | 1.92 (0.68) | 2.66 (0.22) | 2.13 (0.26) | 2.58 (0.22) | 18.2 (0.64) | 7.43 (28) | 7.41 (1.6) | 7.71 (0.62) | 7.44 (0.71) | 7.67 (0.56) |
| parlay::sort_inplace | 21.7 (0.9) | 9.91 (64) | 10.9 (3.9) | 3.44 (0.29) | 13.2 (1.6) | 15.5 (1.3) | 21.5 (0.76) | 8.99 (34) | 10.1 (2.2) | 3.38 (0.27) | 11.9 (1.1) | 14.4 (1.1) |

**parallel sort string t4** (noise A/A at most 6%)

| | random, n = 100000 | sorted, n = 100000 | reversed, n = 100000 | few, n = 100000 | organ, n = 100000 | runs16, n = 100000 | random, n = 1000000 | sorted, n = 1000000 | reversed, n = 1000000 | few, n = 1000000 | organ, n = 1000000 | runs16, n = 1000000 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| tbb::parallel_sort | 79.5 | 71.6 | 71.6 | 52.8 | 71.7 | 72.5 | 65.4 | 62.3 | 58.5 | 56.7 | 59.3 | 56.6 |
| ADS::sort pool | 11.7 (0.15) | 11.4 (0.16) | 11.5 (0.16) | 12 (0.23) | 12.4 (0.17) | 11.4 (0.16) | 19.3 (0.3) | 18.3 (0.29) | 18.3 (0.31) | 13.8 (0.24) | 20.3 (0.34) | 18.8 (0.33) |
| ADS::sort FastFlow | 13.7 (0.17) | 13.5 (0.19) | 13.4 (0.19) | 12.1 (0.23) | 14.8 (0.21) | 13.4 (0.18) | 24.6 (0.38) | 23.4 (0.38) | 23.5 (0.4) | 16.9 (0.3) | 26.4 (0.45) | 23.6 (0.42) |
| ADS::sort OpenMP | 11.7 (0.15) | 11.5 (0.16) | 11.5 (0.16) | 12 (0.23) | 12.4 (0.17) | 11.5 (0.16) | 19.3 (0.29) | 18 (0.29) | 18.1 (0.31) | 21 (0.37) | 20.5 (0.35) | 18.5 (0.33) |
| ADS::sort TBB | 19.1 (0.24) | 19.8 (0.28) | 19.6 (0.27) | 18.7 (0.35) | 21 (0.29) | 19.3 (0.27) | 29.5 (0.45) | 28.4 (0.45) | 28.4 (0.49) | 22.4 (0.4) | 31.4 (0.53) | 28.6 (0.5) |
| std::sort(par) | 75.2 (0.95) | 50.5 (0.7) | 51.1 (0.71) | 50.7 (0.96) | 57.4 (0.8) | 60.6 (0.84) | 78.7 (1.2) | 53.6 (0.86) | 53.9 (0.92) | 34.6 (0.61) | 53.8 (0.91) | 58.4 (1) |
| __gnu_parallel::sort | 53.7 (0.68) | 45.8 (0.64) | 46.5 (0.65) | 35.5 (0.67) | 47.8 (0.67) | 49 (0.68) | 89.9 (1.4) | 77.8 (1.2) | 83.2 (1.4) | 62.8 (1.1) | 82.1 (1.4) | 88.1 (1.6) |
| ips4o::parallel::sort | 28.5 (0.36) | 28.1 (0.39) | 29.7 (0.42) | 10.3 (0.19) | 30.3 (0.42) | 30.4 (0.42) | 39.6 (0.61) | 37.5 (0.6) | 38.3 (0.65) | 19.2 (0.34) | 37.4 (0.63) | 38.1 (0.67) |
| ff_DC mergesort (ADS leaves) | 76.9 (0.97) | 64.2 (0.9) | 64.6 (0.9) | 62.6 (1.2) | 65.4 (0.91) | 65.4 (0.9) | 82.8 (1.3) | 67 (1.1) | 66.1 (1.1) | 64.8 (1.1) | 66.5 (1.1) | 68.3 (1.2) |
| parlay::sort_inplace | 49.6 (0.62) | 48.3 (0.67) | 48.1 (0.67) | 23.4 (0.44) | 47.7 (0.67) | 47.6 (0.66) | 59.4 (0.91) | 55.5 (0.89) | 56.4 (0.96) | 38.6 (0.68) | 55.8 (0.94) | 56.7 (1) |

**parallel stableSort uint64 t4** (noise A/A at most 15%)

| | random, n = 1000000 | sorted, n = 1000000 | reversed, n = 1000000 | few, n = 1000000 | organ, n = 1000000 | runs16, n = 1000000 | random, n = 10000000 | sorted, n = 10000000 | reversed, n = 10000000 | few, n = 10000000 | organ, n = 10000000 | runs16, n = 10000000 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| std::stable_sort(par) | 17.2 | 1.11 | 2.96 | 7.72 | 2.27 | 2.21 | 22.7 | 1.48 | 6.31 | 10.7 | 4.57 | 4.29 |
| ff_DC mergesort (ADS leaves) | 10.7 (0.62) | 2.27 (2) | 1.86 (0.63) | 2.95 (0.38) | 2.08 (0.92) | 2.59 (1.2) | 15.8 (0.7) | 7.57 (5.1) | 7.42 (1.2) | 7.72 (0.72) | 7.47 (1.6) | 7.78 (1.8) |
| parlay::integer_sort_inplace | 6.26 (0.36) | 1.97 (1.8) | 1.88 (0.64) | 0.993 (0.13) | 2.06 (0.91) | 2.13 (0.96) | 3.96 (0.17) | 3.59 (2.4) | 3.98 (0.63) | 1.76 (0.16) | 4.21 (0.92) | 4.07 (0.95) |
| ADS::stableSort pool | 2.16 (0.13) | 0.105 (0.095) | 0.356 (0.12) | 0.444 (0.058) | 1 (0.44) | 2.78 (1.3) | 3.16 (0.14) | 0.198 (0.13) | 0.387 (0.061) | 0.607 (0.057) | 1.4 (0.31) | 3.2 (0.75) |
| ADS::stableSort FastFlow | 3.29 (0.19) | 0.138 (0.12) | 0.373 (0.13) | 0.678 (0.088) | 1.2 (0.53) | 3.66 (1.7) | 4.75 (0.21) | 0.199 (0.13) | 0.422 (0.067) | 0.819 (0.077) | 1.61 (0.35) | 4.03 (0.94) |
| ADS::stableSort OpenMP | 2.09 (0.12) | 0.105 (0.095) | 0.379 (0.13) | 0.446 (0.058) | 1.02 (0.45) | 2.78 (1.3) | 3.11 (0.14) | 0.207 (0.14) | 0.475 (0.075) | 0.921 (0.086) | 1.4 (0.31) | 3.2 (0.75) |
| ADS::stableSort TBB | 2.22 (0.13) | 0.126 (0.11) | 0.375 (0.13) | 0.458 (0.059) | 1.06 (0.47) | 2.83 (1.3) | 3.17 (0.14) | 0.216 (0.15) | 0.482 (0.076) | 0.932 (0.087) | 2.09 (0.46) | 3.23 (0.75) |
| ADS::learnedStableSort pool | 2.38 (0.14) | 1.38 (1.2) | 2.19 (0.74) | 0.501 (0.065) | 2.28 (1) | 2.62 (1.2) | 3.27 (0.14) | 1.45 (0.98) | 2.43 (0.39) | 0.571 (0.053) | 2.47 (0.54) | 2.2 (0.51) |
| __gnu_parallel::stable_sort | 16.3 (0.95) | 2.48 (2.2) | 2.91 (0.98) | 7.41 (0.96) | 3.03 (1.3) | 2.71 (1.2) | 19.9 (0.88) | 5.64 (3.8) | 6.58 (1) | 9.42 (0.88) | 5.95 (1.3) | 5.77 (1.3) |
| parlay::stable_sort_inplace | 21.3 (1.2) | 5.82 (5.2) | 9.99 (3.4) | 11.9 (1.5) | 7.86 (3.5) | 6.92 (3.1) | 29.9 (1.3) | 7.6 (5.1) | 12.2 (1.9) | 13.3 (1.2) | 10.4 (2.3) | 7.97 (1.9) |

**parallel stableSort double t4** (noise A/A at most 4%)

| | random, n = 1000000 | sorted, n = 1000000 | reversed, n = 1000000 | few, n = 1000000 | organ, n = 1000000 | runs16, n = 1000000 | random, n = 10000000 | sorted, n = 10000000 | reversed, n = 10000000 | few, n = 10000000 | organ, n = 10000000 | runs16, n = 10000000 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| std::stable_sort(par) | 23.3 | 1.14 | 2.9 | 9.28 | 2.26 | 2.19 | 29.8 | 1.74 | 6.11 | 12.4 | 4.51 | 4.19 |
| ff_DC mergesort (ADS leaves) | 13.5 (0.58) | 1.99 (1.7) | 1.94 (0.67) | 2.67 (0.29) | 2.14 (0.95) | 2.58 (1.2) | 18.2 (0.61) | 7.39 (4.2) | 7.41 (1.2) | 7.71 (0.62) | 7.43 (1.6) | 7.65 (1.8) |
| ADS::stableSort pool | 3.01 (0.13) | 0.118 (0.1) | 0.201 (0.069) | 2.05 (0.22) | 1.41 (0.62) | 4.66 (2.1) | 3.84 (0.13) | 0.197 (0.11) | 0.388 (0.063) | 2.34 (0.19) | 1.83 (0.41) | 5.05 (1.2) |
| ADS::stableSort FastFlow | 3.78 (0.16) | 0.155 (0.14) | 0.268 (0.093) | 2.53 (0.27) | 1.83 (0.81) | 6.17 (2.8) | 5.02 (0.17) | 0.199 (0.11) | 0.423 (0.069) | 3.03 (0.25) | 2.19 (0.49) | 6.51 (1.6) |
| ADS::stableSort OpenMP | 2.93 (0.13) | 0.119 (0.1) | 0.282 (0.097) | 1.86 (0.2) | 1.47 (0.65) | 4.67 (2.1) | 3.81 (0.13) | 0.218 (0.13) | 0.467 (0.076) | 2.3 (0.19) | 1.84 (0.41) | 5.06 (1.2) |
| ADS::stableSort TBB | 5.2 (0.22) | 0.226 (0.2) | 0.344 (0.12) | 2.67 (0.29) | 1.5 (0.66) | 4.76 (2.2) | 3.67 (0.12) | 0.245 (0.14) | 0.433 (0.071) | 4.07 (0.33) | 2.98 (0.66) | 5.08 (1.2) |
| ADS::learnedStableSort pool | 3.18 (0.14) | 1.5 (1.3) | 1.49 (0.51) | 2.13 (0.23) | 1.63 (0.72) | 2.74 (1.3) | 3.89 (0.13) | 1.57 (0.9) | 1.56 (0.26) | 2.36 (0.19) | 1.64 (0.36) | 2.27 (0.54) |
| __gnu_parallel::stable_sort | 21.8 (0.93) | 2.47 (2.2) | 2.94 (1) | 8.93 (0.96) | 2.97 (1.3) | 2.7 (1.2) | 25.9 (0.87) | 5.62 (3.2) | 6.69 (1.1) | 10.9 (0.88) | 5.8 (1.3) | 5.77 (1.4) |
| parlay::stable_sort_inplace | 31.8 (1.4) | 6.25 (5.5) | 11.3 (3.9) | 15 (1.6) | 8.52 (3.8) | 6.08 (2.8) | 41 (1.4) | 7.33 (4.2) | 14.1 (2.3) | 20.1 (1.6) | 11.3 (2.5) | 7.97 (1.9) |

**parallel stableSort string t4** (noise A/A at most 4%)

| | random, n = 100000 | sorted, n = 100000 | reversed, n = 100000 | few, n = 100000 | organ, n = 100000 | runs16, n = 100000 | random, n = 1000000 | sorted, n = 1000000 | reversed, n = 1000000 | few, n = 1000000 | organ, n = 1000000 | runs16, n = 1000000 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| std::stable_sort(par) | 74.6 | 40.1 | 43.3 | 53 | 43 | 47.8 | 79.1 | 45.1 | 39.5 | 35.8 | 41.5 | 48.7 |
| ff_DC mergesort (ADS leaves) | 77.5 (1) | 64.8 (1.6) | 65.6 (1.5) | 62.8 (1.2) | 66.3 (1.5) | 64.9 (1.4) | 82.5 (1) | 66.3 (1.5) | 66.9 (1.7) | 65 (1.8) | 66.6 (1.6) | 69.2 (1.4) |
| ADS::stableSort pool | 11.7 (0.16) | 11.3 (0.28) | 11.4 (0.26) | 12.1 (0.23) | 12.2 (0.28) | 11.3 (0.24) | 18.9 (0.24) | 17.9 (0.4) | 17.9 (0.45) | 13.7 (0.38) | 20.1 (0.49) | 18.3 (0.38) |
| ADS::stableSort FastFlow | 13.7 (0.18) | 13.5 (0.34) | 13.5 (0.31) | 12.3 (0.23) | 14.8 (0.34) | 13.4 (0.28) | 24.9 (0.31) | 23.6 (0.52) | 23.8 (0.6) | 16.9 (0.47) | 26.7 (0.64) | 23.6 (0.49) |
| ADS::stableSort OpenMP | 11.7 (0.16) | 11.4 (0.28) | 11.5 (0.26) | 11.9 (0.22) | 12.4 (0.29) | 11.4 (0.24) | 19 (0.24) | 17.9 (0.4) | 18 (0.46) | 21 (0.59) | 20.1 (0.48) | 18.4 (0.38) |
| ADS::stableSort TBB | 20 (0.27) | 20.1 (0.5) | 20.3 (0.47) | 19.1 (0.36) | 21.6 (0.5) | 19.5 (0.41) | 29.9 (0.38) | 28.9 (0.64) | 28.9 (0.73) | 22.9 (0.64) | 32.1 (0.77) | 29.1 (0.6) |
| __gnu_parallel::stable_sort | 56.4 (0.76) | 30.4 (0.76) | 31 (0.72) | 37.8 (0.71) | 32.3 (0.75) | 35.2 (0.74) | 112 (1.4) | 76.2 (1.7) | 74.2 (1.9) | 71.9 (2) | 73.8 (1.8) | 80.3 (1.6) |
| parlay::stable_sort_inplace | 61.2 (0.82) | 35.7 (0.89) | 34.5 (0.8) | 42 (0.79) | 33.6 (0.78) | 36.7 (0.77) | 93.3 (1.2) | 56.4 (1.2) | 57.1 (1.4) | 45.1 (1.3) | 49.3 (1.2) | 61.6 (1.3) |

**parallel reduce t4** (noise A/A at most 3%)

| | uint64, n = 1000000 | uint64, n = 10000000 |
|---|---|---|
| tbb::parallel_reduce | 0.042 | 0.198 |
| ADS::parallelReduce pool | 0.0361 (0.86) | 0.199 (1) |
| ADS::parallelReduce FastFlow | 0.0707 (1.7) | 0.201 (1) |
| ADS::parallelReduce OpenMP | 0.0571 (1.4) | 0.205 (1) |
| ADS::parallelReduce TBB | 0.0545 (1.3) | 0.201 (1) |
| std::reduce(par) | 0.0498 (1.2) | 0.198 (1) |
| omp reduction | 0.0239 (0.57) | 0.197 (1) |
| parlay::reduce | 0.053 (1.3) | 0.198 (1) |
| ff::ParallelForReduce | 0.184 (4.4) | 0.205 (1) |

**parallel scan t4** (noise A/A at most 5%)

| | uint64, n = 1000000 | uint64, n = 10000000 |
|---|---|---|
| tbb::parallel_scan | 0.177 | 0.439 |
| ADS::parallelInclusiveScan pool | 0.137 (0.78) | 0.223 (0.51) |
| ADS::parallelInclusiveScan FastFlow | 0.181 (1) | 0.249 (0.57) |
| ADS::parallelInclusiveScan OpenMP | 0.138 (0.78) | 0.295 (0.67) |
| ADS::parallelInclusiveScan TBB | 0.144 (0.81) | 0.304 (0.69) |
| std::inclusive_scan(par) | 0.206 (1.2) | 0.514 (1.2) |
| omp scan | 0.119 (0.67) | 0.434 (0.99) |
| parlay::scan_inclusive_inplace | 0.149 (0.84) | 0.392 (0.89) |

**parallel map t4** (noise A/A at most 3%)

| | uint64, n = 1000000 | uint64, n = 10000000 |
|---|---|---|
| tbb::parallel_for | 0.0605 | 0.226 |
| ADS::parallelForBlocks pool | 0.041 (0.68) | 0.209 (0.93) |
| ADS::parallelForBlocks FastFlow | 0.088 (1.5) | 0.224 (0.99) |
| ADS::parallelForBlocks OpenMP | 0.0688 (1.1) | 0.226 (1) |
| ADS::parallelForBlocks TBB | 0.0595 (0.98) | 0.226 (1) |
| std::for_each(par) | 0.0525 (0.87) | 0.223 (0.99) |
| omp for | 0.0382 (0.63) | 0.224 (0.99) |
| parlay::parallel_for | 0.316 (5.2) | 0.428 (1.9) |
| ff::ParallelFor | 0.264 (4.4) | 0.266 (1.2) |

**parallel merge t4** (noise A/A at most 1%)

| | k4, n = 1000000 | k64, n = 1000000 | k4, n = 10000000 | k64, n = 10000000 |
|---|---|---|---|---|
| __gnu_parallel::stable_multiway_merge | 1.33 | 8.6 | 1.32 | 8.35 |
| ADS::multiwayMerge pool | 1.19 (0.89) | 3.9 (0.45) | 1.18 (0.89) | 3.66 (0.44) |
| ADS::multiwayMerge FastFlow | 1.57 (1.2) | 5.07 (0.59) | 1.56 (1.2) | 4.84 (0.58) |
| ADS::multiwayMerge OpenMP | 1.19 (0.89) | 3.92 (0.46) | 1.18 (0.89) | 3.66 (0.44) |
| ADS::multiwayMerge TBB | 1.2 (0.9) | 3.9 (0.45) | 1.18 (0.89) | 3.65 (0.44) |
| tlx::stable_parallel_multiway_merge | 1.32 (0.99) | 7.52 (0.87) | 1.31 (0.99) | 7.54 (0.9) |

**parallel spmv t4** (noise A/A at most 2%)

| | uniform, n = 799972 | powerlaw, n = 1131591 | uniform, n = 7999971 | powerlaw, n = 11315130 |
|---|---|---|---|---|
| tbb::parallel_for rows | 0.226 | 0.321 | 0.523 | 0.63 |
| Eigen::SparseMatrix | 0.293 (1.3) | 0.433 (1.3) | 0.508 (0.97) | 0.588 (0.93) |
| ADS::CsrMatrix pool | 0.229 (1) | 0.296 (0.92) | 0.417 (0.8) | 0.431 (0.68) |
| ADS::CsrMatrix FastFlow | 0.296 (1.3) | 0.395 (1.2) | 0.518 (0.99) | 0.537 (0.85) |
| ADS::CsrMatrix OpenMP | 0.224 (0.99) | 0.273 (0.85) | 0.409 (0.78) | 0.428 (0.68) |
| ADS::CsrMatrix TBB | 0.24 (1.1) | 0.328 (1) | 0.625 (1.2) | 0.734 (1.2) |
| ADS::SellMatrix pool | 0.189 (0.83) | 0.234 (0.73) | 0.388 (0.74) | 0.476 (0.75) |
| ADS::SellMatrix FastFlow | 0.243 (1.1) | 0.297 (0.93) | 0.502 (0.96) | 0.567 (0.9) |
| ADS::SellMatrix OpenMP | 0.184 (0.82) | 0.233 (0.73) | 0.395 (0.75) | 0.472 (0.75) |
| ADS::SellMatrix TBB | 0.196 (0.87) | 0.231 (0.72) | 0.548 (1) | 0.651 (1) |
| ADS::CsrMatrix merge pool | 0.229 (1) | 0.296 (0.92) | 0.428 (0.82) | 0.435 (0.69) |
| ADS::CsrMatrix merge FastFlow | 0.293 (1.3) | 0.35 (1.1) | 0.548 (1) | 0.538 (0.85) |
| ADS::CsrMatrix merge OpenMP | 0.225 (1) | 0.274 (0.85) | 0.415 (0.79) | 0.43 (0.68) |
| ADS::CsrMatrix merge TBB | 0.241 (1.1) | 0.322 (1) | 0.668 (1.3) | 0.728 (1.2) |
| ADS::SellMatrix merge pool | 0.203 (0.9) | 0.241 (0.75) | 0.363 (0.69) | 0.46 (0.73) |
| ADS::SellMatrix merge FastFlow | 0.255 (1.1) | 0.305 (0.95) | 0.491 (0.94) | 0.555 (0.88) |
| ADS::SellMatrix merge OpenMP | 0.193 (0.85) | 0.232 (0.72) | 0.369 (0.71) | 0.473 (0.75) |
| ADS::SellMatrix merge TBB | 0.212 (0.94) | 0.249 (0.78) | 0.548 (1) | 0.665 (1.1) |
| omp for rows | 0.237 (1) | 0.291 (0.91) | 0.455 (0.87) | 0.455 (0.72) |
| parlay::parallel_for rows | 0.273 (1.2) | 0.368 (1.1) | 0.525 (1) | 0.633 (1) |

**parallel gemm t4** (no A/A run: the noise is that of the other tables)

| | double, n = 1073741824 | double, n = 8589934592 |
|---|---|---|
| ADS::gemm pool | 0.0361 | 0.0359 |
| ADS::gemm FastFlow | 0.0362 (1) | 0.036 (1) |
| ADS::gemm OpenMP | 0.0362 (1) | 0.0359 (1) |
| ADS::gemm TBB | 0.0361 (1) | 0.0359 (1) |
| Eigen::Matrix | 0.0113 (0.31) | 0.0114 (0.32) |

**parallel bfs t4** (noise A/A at most 1%)

| | uniform, n = 2097108 | kronecker, n = 2096224 | uniform, n = 16777176 | kronecker, n = 16775310 |
|---|---|---|---|---|
| gapbs DOBFS | 0.245 | 0.131 | 0.208 | 0.125 |
| parlay BFS_ligra | 0.448 (1.8) | 0.585 (4.5) | 0.69 (3.3) | 0.491 (3.9) |
| ADS::bfsDistances pool | 0.236 (0.96) | 0.155 (1.2) | 0.274 (1.3) | 0.146 (1.2) |
| ADS::bfsDistances FastFlow | 0.248 (1) | 0.118 (0.9) | 0.282 (1.4) | 0.176 (1.4) |
| ADS::bfsDistances OpenMP | 0.241 (0.98) | 0.148 (1.1) | 0.214 (1) | 0.145 (1.2) |
| ADS::bfsDistances TBB | 0.242 (0.99) | 0.149 (1.1) | 0.332 (1.6) | 0.238 (1.9) |

**parallel bfs-insert t4** (no A/A run: the noise is that of the other tables)

| | uniform, n = 2097236 | kronecker, n = 2096352 | uniform, n = 16778200 | kronecker, n = 16776334 |
|---|---|---|---|---|
| gapbs DOBFS | 0.244 | 0.13 | 0.208 | 0.131 |
| ADS::bfsDistances pool | 0.237 (0.97) | 0.205 (1.6) | 0.238 (1.1) | 0.148 (1.1) |
| ADS::bfsDistances FastFlow | 0.222 (0.91) | 0.0776 (0.6) | 0.284 (1.4) | 0.175 (1.3) |
| ADS::bfsDistances OpenMP | 0.239 (0.98) | 0.151 (1.2) | 0.213 (1) | 0.151 (1.2) |
| ADS::bfsDistances TBB | 0.242 (0.99) | 0.15 (1.2) | 0.27 (1.3) | 0.239 (1.8) |
| ADS::bfsInsertArcs pool | 0.001 (0.0041) | 0.0004 (0.0031) | 0.0003 (0.0014) | 0.0005 (0.0038) |
| ADS::bfsInsertArcs FastFlow | 0.0009 (0.0037) | 0.0005 (0.0038) | 0.0003 (0.0014) | 0.0004 (0.0031) |
| ADS::bfsInsertArcs OpenMP | 0.001 (0.0041) | 0.0004 (0.0031) | 0.0003 (0.0014) | 0.0006 (0.0046) |
| ADS::bfsInsertArcs TBB | 0.0009 (0.0037) | 0.0005 (0.0038) | 0.0003 (0.0014) | 0.0006 (0.0046) |

**parallel cc t4** (noise A/A at most 1%)

| | uniform, n = 2097108 | kronecker, n = 2096224 | uniform, n = 16777176 | kronecker, n = 16775310 |
|---|---|---|---|---|
| gapbs Afforest | 0.351 | 0.338 | 0.351 | 0.327 |
| gapbs ShiloachVishkin | 0.662 (1.9) | 1.08 (3.2) | 0.872 (2.5) | 1.26 (3.9) |
| ADS::connectedComponents pool | 0.253 (0.72) | 0.375 (1.1) | 0.25 (0.71) | 0.362 (1.1) |
| ADS::connectedComponents FastFlow | 0.309 (0.88) | 0.493 (1.5) | 0.319 (0.91) | 0.478 (1.5) |
| ADS::connectedComponents OpenMP | 0.241 (0.69) | 0.372 (1.1) | 0.223 (0.63) | 0.358 (1.1) |
| ADS::connectedComponents TBB | 0.277 (0.79) | 0.397 (1.2) | 0.257 (0.73) | 0.366 (1.1) |

**parallel bcc t4** (noise A/A at most 1%)

| | uniform, n = 2097108 | kronecker, n = 2096224 | sparse, n = 262138 | grid, n = 182414 | uniform, n = 33554382 | kronecker, n = 33552010 | sparse, n = 4194288 | grid, n = 2932324 |
|---|---|---|---|---|---|---|---|---|
| ADS::biconnectedComponents pool | 1.79 | 2.03 | 18.3 | 28.4 | 2.87 | 2.36 | 24.7 | 36.8 |
| FAST-BCC | 6.23 (3.5) | 4.57 (2.3) | 35.5 (1.9) | 55.2 (1.9) | 6.17 (2.1) | 4.07 (1.7) | 33.1 (1.3) | 52.9 (1.4) |
| ADS::biconnectedComponents FastFlow | 2.24 (1.3) | 2.53 (1.2) | 22.6 (1.2) | 35.5 (1.3) | 3.81 (1.3) | 3.05 (1.3) | 32.8 (1.3) | 49.2 (1.3) |
| ADS::biconnectedComponents OpenMP | 1.86 (1) | 2.05 (1) | 18.4 (1) | 28.7 (1) | 2.79 (0.97) | 2.37 (1) | 25.5 (1) | 38.1 (1) |
| ADS::biconnectedComponents TBB | 1.81 (1) | 2.07 (1) | 18.1 (0.99) | 29 (1) | 2.75 (0.96) | 2.32 (0.98) | 24.9 (1) | 36.9 (1) |

**parallel sssp t4** (noise A/A at most 1%)

| | uniform, n = 2097108 | kronecker, n = 2096224 | grid, n = 261120 | uniform, n = 33554382 | kronecker, n = 33552010 | grid, n = 4190208 |
|---|---|---|---|---|---|---|
| ADS::deltaStepping pool | 1.67 | 2.55 | 7.83 | 3 | 1.71 | 7.87 |
| gapbs DeltaStep | 1.83 (1.1) | 2 (0.78) | 5.73 (0.73) | 3.91 (1.3) | 3.3 (1.9) | 7.5 (0.95) |
| parlay bucketed_dijkstra | 9.9 (5.9) | 5.06 (2) | 7.72e+03 (9.9e+02) | 4.46 (1.5) | 2.63 (1.5) | 6.98e+03 (8.9e+02) |
| ADS::deltaStepping FastFlow | 2.12 (1.3) | 1.94 (0.76) | 6.38 (0.81) | 3.94 (1.3) | 2.2 (1.3) | 10 (1.3) |
| ADS::deltaStepping OpenMP | 1.67 (1) | 2.54 (1) | 5.29 (0.68) | 3.03 (1) | 1.73 (1) | 7.9 (1) |
| ADS::deltaStepping TBB | 1.66 (0.99) | 2.57 (1) | 7.83 (1) | 3.01 (1) | 1.74 (1) | 7.87 (1) |
| ADS::rhoStepping pool | 8.62 (5.2) | 2.54 (1) | 89.8 (11) | 18 (6) | 2.91 (1.7) | 42.2 (5.4) |
| ADS::rhoStepping FastFlow | 11.5 (6.9) | 3.24 (1.3) | 105 (13) | 23.6 (7.9) | 3.62 (2.1) | 50.7 (6.4) |
| ADS::rhoStepping OpenMP | 8.64 (5.2) | 2.73 (1.1) | 91.7 (12) | 18.4 (6.1) | 2.79 (1.6) | 43.9 (5.6) |
| ADS::rhoStepping TBB | 8.9 (5.3) | 2.4 (0.94) | 92.7 (12) | 18.2 (6.1) | 2.97 (1.7) | 44 (5.6) |
| ADS::deltaStepping interleaved pool | 1.62 (0.97) | 2.49 (0.98) | 7.52 (0.96) | 2.92 (0.97) | 1.65 (0.96) | 7.37 (0.94) |
| ADS::deltaStepping interleaved FastFlow | 2.05 (1.2) | 1.88 (0.74) | 6.1 (0.78) | 3.85 (1.3) | 2.12 (1.2) | 9.36 (1.2) |
| ADS::deltaStepping interleaved OpenMP | 1.62 (0.97) | 2.49 (0.98) | 5.11 (0.65) | 2.93 (0.98) | 1.68 (0.98) | 7.42 (0.94) |
| ADS::deltaStepping interleaved TBB | 1.67 (1) | 2.54 (1) | 7.63 (0.97) | 2.96 (0.99) | 1.65 (0.96) | 7.44 (0.95) |
| ADS::rhoStepping interleaved pool | 8.66 (5.2) | 2.55 (1) | 89 (11) | 17.7 (5.9) | 2.76 (1.6) | 40.8 (5.2) |
| ADS::rhoStepping interleaved FastFlow | 11.3 (6.8) | 3.19 (1.3) | 106 (14) | 22.8 (7.6) | 3.37 (2) | 48.9 (6.2) |
| ADS::rhoStepping interleaved OpenMP | 8.58 (5.1) | 2.7 (1.1) | 95.2 (12) | 17.9 (6) | 2.7 (1.6) | 41.8 (5.3) |
| ADS::rhoStepping interleaved TBB | 8.8 (5.3) | 2.37 (0.93) | 91.1 (12) | 17.5 (5.8) | 2.91 (1.7) | 42.5 (5.4) |

**parallel build rank/select t4** (noise A/A at most 0%)

| | 50%, n = 64000000 | 50%, n = 640000000 |
|---|---|---|
| ADS::RankSelect pool | 0.024 | 0.0567 |
| ADS::RankSelect FastFlow | 0.0305 (1.3) | 0.0709 (1.3) |
| ADS::RankSelect OpenMP | 0.0242 (1) | 0.0576 (1) |
| ADS::RankSelect TBB | 0.0269 (1.1) | 0.06 (1.1) |
| ADS::CompactRankSelect pool | 0.0034 (0.14) | 0.0293 (0.52) |
| ADS::CompactRankSelect FastFlow | 0.0041 (0.17) | 0.0365 (0.64) |
| ADS::CompactRankSelect OpenMP | 0.0037 (0.15) | 0.0319 (0.56) |
| ADS::CompactRankSelect TBB | 0.0035 (0.15) | 0.0306 (0.54) |
| sdsl rank_support_v5+select_support_mcl | 0.274 (11) | 0.342 (6) |

**parallel build wavelet matrix t4** (noise A/A at most 1%)

| | 8 bits, n = 1000000 | 16 bits, n = 1000000 | 32 bits, n = 1000000 | 8 bits, n = 10000000 | 16 bits, n = 10000000 | 32 bits, n = 10000000 |
|---|---|---|---|---|---|---|
| ADS::WaveletMatrix pool | 3.03 | 6.27 | 12.4 | 2.73 | 5.84 | 16.4 |
| ADS::WaveletMatrix FastFlow | 3.62 (1.2) | 7.38 (1.2) | 14.7 (1.2) | 3.41 (1.2) | 7.34 (1.3) | 19.7 (1.2) |
| ADS::WaveletMatrix OpenMP | 3.05 (1) | 6.34 (1) | 12.5 (1) | 2.76 (1) | 5.93 (1) | 16.7 (1) |
| ADS::WaveletMatrix TBB | 3.08 (1) | 6.34 (1) | 12.5 (1) | 2.79 (1) | 5.97 (1) | 16.7 (1) |
| ADS::WaveletMatrix narrow pool | 3.01 (0.99) | 6.29 (1) | 12.6 (1) | 2.59 (0.95) | 5.69 (0.97) | 16.5 (1) |
| ADS::WaveletMatrix narrow FastFlow | 3.6 (1.2) | 7.5 (1.2) | 14.9 (1.2) | 3.31 (1.2) | 7.23 (1.2) | 19.7 (1.2) |
| ADS::WaveletMatrix narrow OpenMP | 3.03 (1) | 6.35 (1) | 12.7 (1) | 2.61 (0.96) | 5.62 (0.96) | 16.6 (1) |
| ADS::WaveletMatrix narrow TBB | 3.06 (1) | 6.41 (1) | 12.7 (1) | 2.66 (0.97) | 5.79 (0.99) | 16.7 (1) |
| sdsl::wm_int | 93.2 (31) | 176 (28) | 338 (27) | 93.5 (34) | 177 (30) | 356 (22) |

**parallel build huffman wavelet tree t4** (noise A/A at most 3%)

| | 8 bits skewed, n = 1000000 | 16 bits, n = 1000000 | 8 bits skewed, n = 10000000 | 16 bits, n = 10000000 |
|---|---|---|---|---|
| ADS::HuffmanWaveletTree pool | 4.3 | 49.7 | 4.1 | 30.1 |
| ADS::HuffmanWaveletTree FastFlow | 5.38 (1.3) | 55.8 (1.1) | 5.35 (1.3) | 38 (1.3) |
| ADS::HuffmanWaveletTree OpenMP | 4.32 (1) | 48.9 (0.98) | 4.16 (1) | 29.9 (1) |
| ADS::HuffmanWaveletTree TBB | 4.98 (1.2) | 52.9 (1.1) | 4.73 (1.2) | 32 (1.1) |
| sdsl::wt_huff_int | 23 (5.3) | 149 (3) | 22.8 (5.6) | 140 (4.7) |

**parallel lcp t4** (noise A/A at most 2%)

| | dna, n = 1000000 | words, n = 1000000 | dna, n = 4000000 | words, n = 4000000 |
|---|---|---|---|---|
| ADS::lcpArrayPhi pool | 3.67 | 2.91 | 3.88 | 3.13 |
| ADS::lcpArrayPhi FastFlow | 4.02 (1.1) | 3.2 (1.1) | 4.44 (1.1) | 3.77 (1.2) |
| ADS::lcpArrayPhi OpenMP | 2.87 (0.78) | 2.36 (0.81) | 3.18 (0.82) | 2.61 (0.83) |
| ADS::lcpArrayPhi TBB | 2.89 (0.79) | 2.38 (0.82) | 3.19 (0.82) | 2.72 (0.87) |
| parlay lcp | 4.04 (1.1) | 4.01 (1.4) | 4.66 (1.2) | 4.53 (1.4) |

**parallel suffix array t4** (noise A/A at most 1%)

| | dna, n = 1000000 | words, n = 1000000 | dna, n = 4000000 | words, n = 4000000 |
|---|---|---|---|---|
| ADS::suffixArray pool | 9.09 | 14.6 | 9.3 | 15.8 |
| ADS::suffixArray FastFlow | 9.1 (1) | 14.6 (1) | 9.32 (1) | 15.8 (1) |
| ADS::suffixArray OpenMP | 9.12 (1) | 14.7 (1) | 9.32 (1) | 15.9 (1) |
| ADS::suffixArray TBB | 9.13 (1) | 14.6 (1) | 9.33 (1) | 15.8 (1) |
| ADS::suffixArray doubling OpenMP | 8.79 (0.97) | 10.1 (0.69) | 17.5 (1.9) | 19.3 (1.2) |
| parlay suffix_array | 29.1 (3.2) | 29 (2) | 39.2 (4.2) | 33.8 (2.1) |
| libsais_omp | 9.48 (1) | 9.75 (0.67) | 8.57 (0.92) | 8.66 (0.55) |

**parallel filter t4** (noise A/A at most 0%)

| | uint64, n = 1000000 | uint64, n = 10000000 |
|---|---|---|
| ADS::filter pool | 1.37 | 1.41 |
| ADS::filter FastFlow | 1.87 (1.4) | 1.89 (1.3) |
| ADS::filter OpenMP | 1.37 (1) | 1.44 (1) |
| ADS::filter TBB | 1.41 (1) | 1.44 (1) |
| parlay::filter | 0.918 (0.67) | 0.915 (0.65) |

**parallel histogram t4** (noise A/A at most 3%)

| | 256, n = 1000000 | n, n = 1000000 | 256, n = 10000000 | n, n = 10000000 |
|---|---|---|---|---|
| ADS::histogram pool | 0.755 | 1.57 | 0.669 | 7.5 |
| ADS::histogram FastFlow | 0.826 (1.1) | 1.98 (1.3) | 0.78 (1.2) | 8.77 (1.2) |
| ADS::histogram OpenMP | 0.815 (1.1) | 1.56 (0.99) | 0.751 (1.1) | 7.41 (0.99) |
| ADS::histogram TBB | 0.741 (0.98) | 1.59 (1) | 0.938 (1.4) | 7.55 (1) |
| parlay::histogram_by_index | 1.19 (1.6) | 1.6 (1) | 0.171 (0.26) | 2.18 (0.29) |

**parallel integerSort t4** (noise A/A at most 1%)

| | pair, n = 1000000 | pair, n = 10000000 |
|---|---|---|
| ADS::integerSort pool | 3.46 | 10.7 |
| ADS::integerSort FastFlow | 4.43 (1.3) | 11.8 (1.1) |
| ADS::integerSort OpenMP | 4.39 (1.3) | 11.6 (1.1) |
| ADS::integerSort TBB | 3.63 (1) | 10.9 (1) |
| parlay::stable_integer_sort | 3.59 (1) | 5.43 (0.51) |

**parallel radixSortBy t4** (noise A/A at most 1%)

| | pair, n = 1000000 | pair, n = 10000000 |
|---|---|---|
| ADS::radixSortBy pool | 3.55 | 11.4 |
| parlay::stable_integer_sort | 4.74 (1.3) | 5.45 (0.48) |
| ADS::radixSortBy FastFlow | 4.55 (1.3) | 12.5 (1.1) |
| ADS::radixSortBy OpenMP | 4.51 (1.3) | 12.2 (1.1) |
| ADS::radixSortBy TBB | 3.57 (1) | 11.5 (1) |
| ADS::radixSortBy (sequential) | 7.07 (2) | 14.9 (1.3) |

**parallel radixSortSoA t4** (noise A/A at most 1%)

| | pair, n = 1000000 | pair, n = 10000000 |
|---|---|---|
| ADS::radixSortSoA pool | 5.64 | 26.2 |
| ADS::radixSortSoA FastFlow | 6.89 (1.2) | 27.3 (1) |
| ADS::radixSortSoA OpenMP | 6.93 (1.2) | 26.9 (1) |
| ADS::radixSortSoA TBB | 5.74 (1) | 26 (1) |
| ADS::radixSortSoA (sequential) | 8.1 (1.4) | 17.9 (0.68) |

**parallel eliasFano t4** (noise A/A at most 0%)

| | build, n = 1000000 | build, n = 10000000 |
|---|---|---|
| ADS::EliasFano pool | 0.886 | 4.41 |
| ADS::EliasFano FastFlow | 1.09 (1.2) | 4.63 (1) |
| ADS::EliasFano OpenMP | 0.957 (1.1) | 4.56 (1) |
| ADS::EliasFano TBB | 0.92 (1) | 4.99 (1.1) |
| ADS::EliasFano (sequential) | 3.18 (3.6) | 4.99 (1.1) |

**parallel groupByKey t4** (noise A/A at most 2%)

| | zipf, n = 1000000 | zipf, n = 10000000 |
|---|---|---|
| ADS::groupByKey pool | 13.3 | 44.8 |
| ADS::groupByKey FastFlow | 22.6 (1.7) | 72.6 (1.6) |
| ADS::groupByKey OpenMP | 16.1 (1.2) | 45.3 (1) |
| ADS::groupByKey TBB | 19.7 (1.5) | 45 (1) |
| parlay::group_by_key | 22.3 (1.7) | 11 (0.24) |

**parallel randomPermutation t4** (noise A/A at most 1%)

| | size_t, n = 1000000 | size_t, n = 10000000 |
|---|---|---|
| ADS::randomPermutation pool | 2.15 | 7.77 |
| ADS::randomPermutation FastFlow | 2.65 (1.2) | 8.66 (1.1) |
| ADS::randomPermutation OpenMP | 3.63 (1.7) | 8.23 (1.1) |
| ADS::randomPermutation TBB | 2.16 (1) | 9.56 (1.2) |
| parlay::random_permutation | 2.21 (1) | 3.07 (0.4) |

**parallel tokens t4** (noise A/A at most 1%)

| | words, n = 1000000 | words, n = 10000000 |
|---|---|---|
| ADS::tokens pool | 3.55 | 3.57 |
| ADS::tokens FastFlow | 4.64 (1.3) | 4.62 (1.3) |
| ADS::tokens OpenMP | 3.73 (1.1) | 3.72 (1) |
| ADS::tokens TBB | 3.58 (1) | 3.57 (1) |
| parlay::tokens | 2.46 (0.69) | 2.23 (0.62) |

**parallel hash insert t4** (noise A/A at most 0%)

| | uint64, n = 1000000 | uint64, n = 4000000 |
|---|---|---|
| ADS::ConcurrentFlatTable | 9.73 | 17.6 |
| ADS::ConcurrentFlatTable (keys only) | 5.03 (0.52) | 11.1 (0.63) |
| ADS::ConcurrentFlatTable (Inserter) | 8.42 (0.87) | 13.6 (0.78) |
| ADS::ConcurrentFlatTable (keys only, Inserter) | 3.58 (0.37) | 7.13 (0.41) |
| ADS::ConcurrentCuckooTable | 11.8 (1.2) | 14.7 (0.84) |
| tbb::concurrent_hash_map | 25.1 (2.6) | 34.6 (2) |
| tbb::concurrent_unordered_map | 54.5 (5.6) | 94.9 (5.4) |
| libcuckoo::cuckoohash_map | 21.2 (2.2) | 40.9 (2.3) |
| boost::concurrent_flat_map | 27.2 (2.8) | 29.5 (1.7) |
| parlay::hashtable (keys only) | 5.65 (0.58) | 8.22 (0.47) |
| growt uaGrow | 7.84 (0.81) | 11.9 (0.68) |
| growt usGrow | 9.97 (1) | 13.9 (0.79) |

**parallel hash find t4** (noise A/A at most 0%)

| | uint64, n = 1000000 | uint64, n = 4000000 |
|---|---|---|
| ADS::ConcurrentFlatTable | 8.08 | 15.6 |
| ADS::ConcurrentFlatTable (keys only) | 7.41 (0.92) | 16.2 (1) |
| ADS::ConcurrentFlatTable (Inserter) | 8.14 (1) | 15.6 (1) |
| ADS::ConcurrentFlatTable (keys only, Inserter) | 7.45 (0.92) | 16.1 (1) |
| ADS::ConcurrentCuckooTable | 5.63 (0.7) | 9.69 (0.62) |
| tbb::concurrent_hash_map | 11.5 (1.4) | 19.2 (1.2) |
| tbb::concurrent_unordered_map | 15 (1.9) | 27.3 (1.8) |
| libcuckoo::cuckoohash_map | 8.61 (1.1) | 16.2 (1) |
| boost::concurrent_flat_map | 5.53 (0.68) | 9.58 (0.62) |
| parlay::hashtable (keys only) | 2.92 (0.36) | 4.93 (0.32) |
| growt uaGrow | 5.08 (0.63) | 9.2 (0.59) |
| growt usGrow | 5.56 (0.69) | 10.1 (0.65) |

**parallel hash find absent t4** (noise A/A at most 0%)

| | uint64, n = 1000000 | uint64, n = 4000000 |
|---|---|---|
| ADS::ConcurrentFlatTable | 7.76 | 14.6 |
| ADS::ConcurrentFlatTable (keys only) | 7.04 (0.91) | 16.5 (1.1) |
| ADS::ConcurrentFlatTable (Inserter) | 7.89 (1) | 14.7 (1) |
| ADS::ConcurrentFlatTable (keys only, Inserter) | 7.09 (0.91) | 16.4 (1.1) |
| ADS::ConcurrentCuckooTable | 1.88 (0.24) | 2.54 (0.17) |
| tbb::concurrent_hash_map | 11.3 (1.5) | 18.1 (1.2) |
| tbb::concurrent_unordered_map | 17.5 (2.3) | 32 (2.2) |
| libcuckoo::cuckoohash_map | 7.4 (0.95) | 14.5 (0.99) |
| boost::concurrent_flat_map | 1.78 (0.23) | 2.37 (0.16) |
| parlay::hashtable (keys only) | 4.6 (0.59) | 7.65 (0.52) |
| growt uaGrow | 7.21 (0.93) | 12.8 (0.88) |
| growt usGrow | 7.74 (1) | 13.7 (0.94) |

**parallel hash insert grow t4** (noise A/A at most 1%)

| | uint64, n = 1000000 | uint64, n = 4000000 |
|---|---|---|
| ADS::ConcurrentFlatTable | 31.1 | 47.3 |
| ADS::ConcurrentFlatTable (keys only) | 10.7 (0.34) | 25 (0.53) |
| ADS::ConcurrentFlatTable (Inserter) | 31.5 (1) | 41.7 (0.88) |
| ADS::ConcurrentFlatTable (keys only, Inserter) | 9.34 (0.3) | 22.2 (0.47) |
| ADS::ConcurrentCuckooTable | 26.1 (0.84) | 30.1 (0.64) |
| tbb::concurrent_hash_map | 34.4 (1.1) | 56.2 (1.2) |
| tbb::concurrent_unordered_map | 51.6 (1.7) | 88.7 (1.9) |
| libcuckoo::cuckoohash_map | 50.4 (1.6) | 71.5 (1.5) |
| boost::concurrent_flat_map | 54.4 (1.7) | 65.7 (1.4) |
| growt uaGrow | 19.8 (0.64) | 26.2 (0.55) |
| growt usGrow | 19.5 (0.63) | 26.3 (0.56) |

**parallel hash find-or-insert t4** (noise A/A at most 6%)

| | uint64, n = 1000000 | uint64, n = 4000000 |
|---|---|---|
| ADS::ConcurrentFlatTable | 9.12 | 15.3 |
| ADS::ConcurrentFlatTable (keys only) | 5.11 (0.56) | 9.88 (0.65) |
| ADS::ConcurrentFlatTable (Inserter) | 8.23 (0.9) | 14 (0.91) |
| ADS::ConcurrentFlatTable (keys only, Inserter) | 4.03 (0.44) | 7.4 (0.48) |
| ADS::ConcurrentCuckooTable | 12.7 (1.4) | 18.8 (1.2) |
| tbb::concurrent_hash_map | 21.8 (2.4) | 34 (2.2) |
| tbb::concurrent_unordered_map | 40.2 (4.4) | 68.1 (4.5) |
| libcuckoo::cuckoohash_map | 17.1 (1.9) | 33.3 (2.2) |
| boost::concurrent_flat_map | 16.8 (1.8) | 21.7 (1.4) |
| parlay::hashtable (keys only) | 4.56 (0.5) | 6.6 (0.43) |
| growt uaGrow | 8.28 (0.91) | 13.1 (0.86) |
| growt usGrow | 8.72 (0.96) | 13.5 (0.88) |

**parallel hash mixed 90/10 t4** (noise A/A at most 0%)

| | uint64, n = 1000000 | uint64, n = 4000000 |
|---|---|---|
| ADS::ConcurrentFlatTable | 8.3 | 14.1 |
| ADS::ConcurrentFlatTable (keys only) | 7.69 (0.93) | 15.6 (1.1) |
| ADS::ConcurrentFlatTable (Inserter) | 8.43 (1) | 14.7 (1) |
| ADS::ConcurrentFlatTable (keys only, Inserter) | 7.65 (0.92) | 15 (1.1) |
| ADS::ConcurrentCuckooTable | 5.83 (0.7) | 8.72 (0.62) |
| tbb::concurrent_hash_map | 11.3 (1.4) | 21.1 (1.5) |
| tbb::concurrent_unordered_map | 23.5 (2.8) | 47.3 (3.3) |
| libcuckoo::cuckoohash_map | 10.9 (1.3) | 18.8 (1.3) |
| boost::concurrent_flat_map | 6.13 (0.74) | 8.89 (0.63) |
| parlay::hashtable (keys only) | 3.86 (0.47) | 5.62 (0.4) |
| growt uaGrow | 6.97 (0.84) | 10.5 (0.75) |
| growt usGrow | 7.36 (0.89) | 11.7 (0.83) |

**parallel closed find-or-insert t4** (noise A/A at most 3%)

| | state32, n = 1000000 | state32, n = 4000000 |
|---|---|---|
| ADS::ConcurrentFlatTable | 24.7 | 34.1 |
| ADS::ConcurrentCuckooTable | 36.7 (1.5) | 43.5 (1.3) |
| tbb::concurrent_hash_map | 44.2 (1.8) | 55.3 (1.6) |
| libcuckoo::cuckoohash_map | 48.2 (1.9) | 60 (1.8) |
| growt uaGrow | 43.9 (1.8) | 59.7 (1.8) |

**parallel closed find t4** (noise A/A at most 0%)

| | state32, n = 1000000 | state32, n = 4000000 |
|---|---|---|
| ADS::ConcurrentFlatTable | 31.9 | 39.7 |
| ADS::ConcurrentCuckooTable | 18.9 (0.59) | 23 (0.58) |
| tbb::concurrent_hash_map | 21 (0.66) | 27.9 (0.7) |
| libcuckoo::cuckoohash_map | 16 (0.5) | 21.3 (0.54) |
| growt uaGrow | 12.3 (0.38) | 17.5 (0.44) |

**parallel omap load t4** (noise A/A at most 1%)

| | uint64, n = 1000000 | uint64, n = 4000000 |
|---|---|---|
| ADS::ConcurrentBTreeMap | 66.3 | 93.9 |
| tbb::concurrent_map | 123 (1.9) | 224 (2.4) |
| BTreeOLC (Leis et al.) | 48.4 (0.73) | 66.5 (0.71) |

**parallel omap read-heavy 95/5 t4** (noise A/A at most 0%)

| | uint64, n = 1000000 | uint64, n = 4000000 |
|---|---|---|
| ADS::ConcurrentBTreeMap | 42.6 | 73.5 |
| tbb::concurrent_map | 112 (2.6) | 213 (2.9) |
| BTreeOLC (Leis et al.) | 37.2 (0.87) | 54.5 (0.74) |

**parallel omap update-heavy 50/50 t4** (noise A/A at most 0%)

| | uint64, n = 1000000 | uint64, n = 4000000 |
|---|---|---|
| ADS::ConcurrentBTreeMap | 44.1 | 72.9 |
| tbb::concurrent_map | 134 (3) | 256 (3.5) |
| BTreeOLC (Leis et al.) | 39.5 (0.9) | 57.9 (0.79) |

**parallel omap churn 50/50 t4** (noise A/A at most 1%)

| | uint64, n = 1000000 | uint64, n = 4000000 |
|---|---|---|
| ADS::ConcurrentBTreeMap | 67.5 | 128 |

**parallel omap scan 95/5 t4** (noise A/A at most 1%)

| | uint64, n = 1000000 | uint64, n = 4000000 |
|---|---|---|
| ADS::ConcurrentBTreeMap | 72 | 128 |
| tbb::concurrent_map | 864 (12) | 1.6e+03 (12) |
| BTreeOLC (Leis et al.) | 49.3 (0.68) | 94.8 (0.74) |

**parallel pq fill-drain t4** (noise A/A at most 0%)

| | uint64, n = 1000000 | uint64, n = 4000000 |
|---|---|---|
| ADS::MultiQueue | 44.2 | 57.3 |
| ADS::MultiQueue s=1 | 66.7 (1.5) | 78.1 (1.4) |
| ADS::MultiQueue c=4 s=64 | 33.1 (0.75) | 46.2 (0.81) |
| ADS::MultiQueue exact | 344 (7.8) | 405 (7.1) |
| tbb::concurrent_priority_queue | 344 (7.8) | 405 (7.1) |
| multiqueue (Williams et al.) | 50.6 (1.1) | 64.3 (1.1) |
| multiqueue (Williams et al.) s=1 | 79.4 (1.8) | 92.8 (1.6) |
| k-LSM k=256 | 107 (2.4) | 124 (2.2) |
| k-LSM k=4096 | 106 (2.4) | 125 (2.2) |

**parallel pq hold t4** (noise A/A at most 1%)

| | uint64, n = 1000000 | uint64, n = 4000000 |
|---|---|---|
| ADS::MultiQueue | 21.4 | 24.5 |
| ADS::MultiQueue s=1 | 50.8 (2.4) | 52.7 (2.2) |
| ADS::MultiQueue c=4 s=64 | 8.32 (0.39) | 9.71 (0.4) |
| ADS::MultiQueue exact | 229 (11) | 245 (10) |
| tbb::concurrent_priority_queue | 159 (7.4) | 175 (7.1) |
| multiqueue (Williams et al.) | 20.5 (0.95) | 22.9 (0.93) |
| multiqueue (Williams et al.) s=1 | 58.5 (2.7) | 55.5 (2.3) |
| k-LSM k=256 | 15.6 (0.72) | 18.8 (0.77) |
| k-LSM k=4096 | 16.6 (0.77) | 18.1 (0.74) |

**parallel pq rank error mean t4** (noise A/A at most 0%)

| | uint64, n = 1000000 |
|---|---|
| ADS::MultiQueue | 5.05 |
| ADS::MultiQueue s=1 | 4.62 (0.91) |
| ADS::MultiQueue c=4 s=64 | 8.48 (1.7) |
| ADS::MultiQueue exact | 0.0001 (2e-05) |
| multiqueue (Williams et al.) | 4.99 (0.99) |
| multiqueue (Williams et al.) s=1 | 4.6 (0.91) |
| k-LSM k=256 | 52.5 (10) |
| k-LSM k=4096 | 57.3 (11) |

**parallel pq rank error max t4** (noise A/A at most 28%)

| | uint64, n = 1000000 |
|---|---|
| ADS::MultiQueue | 209 |
| ADS::MultiQueue s=1 | 306 (1.5) |
| ADS::MultiQueue c=4 s=64 | 156 (0.75) |
| ADS::MultiQueue exact | 1 (0.0048) |
| multiqueue (Williams et al.) | 176 (0.84) |
| multiqueue (Williams et al.) s=1 | 354 (1.7) |
| k-LSM k=256 | 128 (0.61) |
| k-LSM k=4096 | 129 (0.62) |

**parallel bnb w0 t4** (noise A/A at most 1%)

| | uint64, n = 262143 | uint64, n = 2097151 |
|---|---|---|
| ADS::StealingFrontier | 19.8 | 24.7 |
| ADS::MultiQueue | 35.5 (1.8) | 38.9 (1.6) |
| tbb::concurrent_priority_queue | 269 (14) | 301 (12) |
| ADS::StealingFrontier spin | 19.7 (1) | 24.2 (0.98) |
| ADS::StealingFrontier bounds | 35.1 (1.8) | 42.6 (1.7) |
| std::priority_queue locked, half stolen | 24.3 (1.2) | 23.5 (0.95) |

**parallel bnb w256 t4** (noise A/A at most 0%)

| | uint64, n = 262143 | uint64, n = 2097151 |
|---|---|---|
| ADS::StealingFrontier | 244 | 250 |
| ADS::MultiQueue | 255 (1) | 260 (1) |
| tbb::concurrent_priority_queue | 326 (1.3) | 366 (1.5) |
| ADS::StealingFrontier spin | 244 (1) | 249 (1) |
| ADS::StealingFrontier bounds | 263 (1.1) | 272 (1.1) |
| std::priority_queue locked, half stolen | 238 (0.98) | 246 (0.98) |

**parallel bnb-dive w0 t4** (noise A/A at most 1%)

| | uint64, n = 262143 | uint64, n = 2097151 |
|---|---|---|
| ADS::StealingFrontier | 7.68 | 7.67 |
| ADS::MultiQueue | 20.9 (2.7) | 21.1 (2.7) |
| tbb::concurrent_priority_queue | 143 (19) | 144 (19) |
| ADS::StealingFrontier spin | 7.71 (1) | 7.69 (1) |
| ADS::StealingFrontier bounds | 16.7 (2.2) | 16.3 (2.1) |
| std::priority_queue locked, half stolen | 7.71 (1) | 6.7 (0.87) |

**parallel bnb-dive w256 t4** (noise A/A at most 0%)

| | uint64, n = 262143 | uint64, n = 2097151 |
|---|---|---|
| ADS::StealingFrontier | 234 | 234 |
| ADS::MultiQueue | 237 (1) | 237 (1) |
| tbb::concurrent_priority_queue | 255 (1.1) | 255 (1.1) |
| ADS::StealingFrontier spin | 234 (1) | 234 (1) |
| ADS::StealingFrontier bounds | 243 (1) | 243 (1) |
| std::priority_queue locked, half stolen | 228 (0.97) | 228 (0.97) |

**joins union t4** (no A/A run: the noise is that of the other tables)

| | m=1000000, n = 1000000 | m=10000, n = 1000000 |
|---|---|---|
| std::map | 83.4 | 4.3 |
| A/A | 83.1 (1) | 4.4 (1) |
| AVLTree | 40.5 (0.49) | 6.13 (1.4) |
| AVLTree pool | 10.9 (0.13) | 1.58 (0.37) |
| RedBlackTree | 47.4 (0.57) | 7.42 (1.7) |
| RedBlackTree pool | 12.6 (0.15) | 1.92 (0.45) |
| Treap | 48.2 (0.58) | 7.38 (1.7) |
| Treap pool | 12.3 (0.15) | 1.87 (0.43) |
| JoinAVLTree | 37.4 (0.45) | 6.01 (1.4) |
| JoinAVLTree pool | 10 (0.12) | 1.5 (0.35) |
| JoinRedBlackTree | 46.3 (0.56) | 7.58 (1.8) |
| JoinRedBlackTree pool | 12.1 (0.14) | 1.95 (0.45) |
| WeightBalancedTree | 37 (0.44) | 6.38 (1.5) |
| WeightBalancedTree pool | 10.1 (0.12) | 1.63 (0.38) |
| JoinTreap | 46.6 (0.56) | 7.05 (1.6) |
| JoinTreap pool | 11.9 (0.14) | 1.82 (0.42) |
| PackedMemoryArray | 6.61 (0.079) | 1.07 (0.25) |
| PackedMemoryArray pool | 2.81 (0.034) | 0.309 (0.072) |
| CompressedPackedMemoryArray | 13.5 (0.16) | 4.24 (0.99) |
| CompressedPackedMemoryArray pool | 4.37 (0.052) | 1.1 (0.26) |
| CPMA authors spmae | 3.14 (0.038) | 0.592 (0.14) |
| CPMA authors scpmae | 4 (0.048) | 1.01 (0.23) |
| PAM AVL | 17.9 (0.21) | 2.43 (0.57) |
| PAM RB | 18.5 (0.22) | 3.1 (0.72) |
| PAM WB | 15.9 (0.19) | 2.36 (0.55) |
| PAM treap | 20.5 (0.25) | 2.93 (0.68) |

**joins intersection t4** (no A/A run: the noise is that of the other tables)

| | m=1000000, n = 1000000 | m=10000, n = 1000000 |
|---|---|---|
| std::map | 119 | 26.4 |
| A/A | 120 (1) | 26.5 (1) |
| AVLTree | 47 (0.4) | 30.9 (1.2) |
| AVLTree pool | 16.9 (0.14) | 21.4 (0.81) |
| RedBlackTree | 57 (0.48) | 39 (1.5) |
| RedBlackTree pool | 19.9 (0.17) | 23.3 (0.88) |
| Treap | 51.5 (0.43) | 34.4 (1.3) |
| Treap pool | 18 (0.15) | 21.3 (0.8) |
| JoinAVLTree | 43.5 (0.37) | 24 (0.91) |
| JoinAVLTree pool | 15.8 (0.13) | 21.4 (0.81) |
| JoinRedBlackTree | 50.5 (0.42) | 25 (0.94) |
| JoinRedBlackTree pool | 17.1 (0.14) | 21.7 (0.82) |
| WeightBalancedTree | 43.7 (0.37) | 24.4 (0.92) |
| WeightBalancedTree pool | 16.9 (0.14) | 23.9 (0.91) |
| JoinTreap | 50 (0.42) | 26.6 (1) |
| JoinTreap pool | 16.9 (0.14) | 20.4 (0.77) |
| PAM AVL | 26.1 (0.22) | 20.1 (0.76) |
| PAM RB | 27.4 (0.23) | 20 (0.76) |
| PAM WB | 24.8 (0.21) | 19.1 (0.72) |
| PAM treap | 28.5 (0.24) | 21 (0.8) |

**joins difference t4** (no A/A run: the noise is that of the other tables)

| | m=1000000, n = 1000000 | m=10000, n = 1000000 |
|---|---|---|
| std::map | 87.7 | 5.62 |
| A/A | 88.4 (1) | 5.65 (1) |
| AVLTree | 47.4 (0.54) | 6.92 (1.2) |
| AVLTree pool | 15.8 (0.18) | 1.82 (0.32) |
| RedBlackTree | 60 (0.68) | 8.72 (1.6) |
| RedBlackTree pool | 20.5 (0.23) | 2.22 (0.4) |
| Treap | 51.6 (0.59) | 7.99 (1.4) |
| Treap pool | 17.1 (0.19) | 2.06 (0.37) |
| JoinAVLTree | 44.6 (0.51) | 6.81 (1.2) |
| JoinAVLTree pool | 15.6 (0.18) | 1.73 (0.31) |
| JoinRedBlackTree | 52.5 (0.6) | 8.67 (1.5) |
| JoinRedBlackTree pool | 16.6 (0.19) | 2.26 (0.4) |
| WeightBalancedTree | 44.3 (0.5) | 7.17 (1.3) |
| WeightBalancedTree pool | 16.5 (0.19) | 1.87 (0.33) |
| JoinTreap | 51.1 (0.58) | 7.6 (1.4) |
| JoinTreap pool | 16.3 (0.19) | 1.96 (0.35) |
| PackedMemoryArray | 3.85 (0.044) | 1.17 (0.21) |
| PackedMemoryArray pool | 1.45 (0.017) | 0.378 (0.067) |
| CompressedPackedMemoryArray | 8.2 (0.094) | 4.24 (0.75) |
| CompressedPackedMemoryArray pool | 2.42 (0.028) | 1.14 (0.2) |
| CPMA authors spmae | 1.47 (0.017) | 0.523 (0.093) |
| CPMA authors scpmae | 2.06 (0.023) | 0.972 (0.17) |
| PAM AVL | 24.4 (0.28) | 2.2 (0.39) |
| PAM RB | 25.7 (0.29) | 2.33 (0.41) |
| PAM WB | 23.4 (0.27) | 2.06 (0.37) |
| PAM treap | 26.8 (0.31) | 2.86 (0.51) |

**joins multi-insert t4** (no A/A run: the noise is that of the other tables)

| | m=1000000, n = 1000000 | m=10000, n = 1000000 |
|---|---|---|
| std::map | 183 | 536 |
| A/A | 183 (1) | 542 (1) |
| AVLTree | 103 (0.56) | 470 (0.88) |
| AVLTree pool | 38.7 (0.21) | 138 (0.26) |
| RedBlackTree | 156 (0.85) | 605 (1.1) |
| RedBlackTree pool | 48 (0.26) | 170 (0.32) |
| Treap | 131 (0.72) | 689 (1.3) |
| Treap pool | 45.3 (0.25) | 190 (0.36) |
| JoinAVLTree | 101 (0.55) | 469 (0.88) |
| JoinAVLTree pool | 37.5 (0.2) | 133 (0.25) |
| JoinRedBlackTree | 109 (0.6) | 506 (0.94) |
| JoinRedBlackTree pool | 39.8 (0.22) | 145 (0.27) |
| WeightBalancedTree | 139 (0.76) | 528 (0.99) |
| WeightBalancedTree pool | 46.1 (0.25) | 150 (0.28) |
| JoinTreap | 128 (0.7) | 660 (1.2) |
| JoinTreap pool | 44.6 (0.24) | 185 (0.34) |
| PackedMemoryArray | 13.2 (0.072) | 110 (0.21) |
| PackedMemoryArray pool | 5.54 (0.03) | 31.3 (0.058) |
| CompressedPackedMemoryArray | 27 (0.15) | 429 (0.8) |
| CompressedPackedMemoryArray pool | 8.71 (0.048) | 111 (0.21) |
| CPMA authors spmae | 6.29 (0.034) | 34 (0.063) |
| CPMA authors scpmae | 8.03 (0.044) | 66.8 (0.12) |
| PAM AVL | 35.4 (0.19) | 200 (0.37) |
| PAM RB | 36.9 (0.2) | 198 (0.37) |
| PAM WB | 32.5 (0.18) | 182 (0.34) |
| PAM treap | 40.7 (0.22) | 252 (0.47) |

**joins build t4** (no A/A run: the noise is that of the other tables)

| | m=1000000, n = 1000000 | m=10000, n = 1000000 |
|---|---|---|
| std::map | 161 | 95.6 |
| A/A | 167 (1) | 95.7 (1) |
| AVLTree | 32.6 (0.2) | 33.2 (0.35) |
| AVLTree pool | 21.9 (0.14) | 22 (0.23) |
| RedBlackTree | 31.3 (0.19) | 31.4 (0.33) |
| RedBlackTree pool | 22.4 (0.14) | 22.1 (0.23) |
| Treap | 39.6 (0.25) | 39.8 (0.42) |
| Treap pool | 21.6 (0.13) | 21.6 (0.23) |
| JoinAVLTree | 44.4 (0.28) | 44.5 (0.47) |
| JoinAVLTree pool | 33.9 (0.21) | 32.4 (0.34) |
| JoinRedBlackTree | 45.2 (0.28) | 44.9 (0.47) |
| JoinRedBlackTree pool | 34.4 (0.21) | 33.3 (0.35) |
| WeightBalancedTree | 43.7 (0.27) | 43.9 (0.46) |
| WeightBalancedTree pool | 33 (0.21) | 32.8 (0.34) |
| JoinTreap | 44.5 (0.28) | 45.2 (0.47) |
| JoinTreap pool | 27.8 (0.17) | 28.6 (0.3) |
| PackedMemoryArray | 1.7 (0.011) | 1.71 (0.018) |
| PackedMemoryArray pool | 1.37 (0.0085) | 1.36 (0.014) |
| CompressedPackedMemoryArray | 9.73 (0.061) | 9.75 (0.1) |
| CompressedPackedMemoryArray pool | 3.64 (0.023) | 3.63 (0.038) |
| CPMA authors spmae | 5.11 (0.032) | 5.1 (0.053) |
| CPMA authors scpmae | 7.57 (0.047) | 8.13 (0.085) |
| PAM AVL | 24.8 (0.15) | 24.8 (0.26) |
| PAM RB | 24.9 (0.16) | 24.9 (0.26) |
| PAM WB | 22.9 (0.14) | 22.9 (0.24) |
| PAM treap | 28.2 (0.18) | 28.3 (0.3) |

**joins aug-union t4** (no A/A run: the noise is that of the other tables)

| | m=1000000, n = 1000000 | m=10000, n = 1000000 |
|---|---|---|
| JoinAVLTree aug | 35.4 | 5.88 |
| JoinAVLTree aug pool | 9.72 (0.27) | 1.52 (0.26) |
| JoinRedBlackTree aug | 44.1 (1.2) | 7.63 (1.3) |
| JoinRedBlackTree aug pool | 11.6 (0.33) | 1.95 (0.33) |
| WeightBalancedTree aug | 32.8 (0.93) | 6.27 (1.1) |
| WeightBalancedTree aug pool | 9.01 (0.25) | 1.61 (0.27) |
| JoinTreap aug | 42.1 (1.2) | 7.04 (1.2) |
| JoinTreap aug pool | 11.1 (0.31) | 1.81 (0.31) |
| PAM AVL aug | 18.9 (0.53) | 2.6 (0.44) |
| PAM RB aug | 20.8 (0.59) | 3.44 (0.59) |
| PAM WB aug | 18.4 (0.52) | 2.78 (0.47) |
| PAM treap aug | 22.3 (0.63) | 3.05 (0.52) |

**joins aug-range t4** (no A/A run: the noise is that of the other tables)

| | m=1000000, n = 1000000 | m=10000, n = 1000000 |
|---|---|---|
| JoinAVLTree aug | 504 | 925 |
| JoinAVLTree aug pool | 132 (0.26) | 244 (0.26) |
| JoinRedBlackTree aug | 489 (0.97) | 942 (1) |
| JoinRedBlackTree aug pool | 133 (0.26) | 242 (0.26) |
| WeightBalancedTree aug | 492 (0.98) | 956 (1) |
| WeightBalancedTree aug pool | 133 (0.26) | 251 (0.27) |
| JoinTreap aug | 624 (1.2) | 1.2e+03 (1.3) |
| JoinTreap aug pool | 166 (0.33) | 310 (0.34) |
| PAM AVL aug | 160 (0.32) | 264 (0.29) |
| PAM RB aug | 162 (0.32) | 260 (0.28) |
| PAM WB aug | 153 (0.3) | 237 (0.26) |
| PAM treap aug | 202 (0.4) | 344 (0.37) |

**greedy kruskal t4** (noise A/A at most 0%)

| | gnm8, n = 1000000 | gnm8, n = 10000000 |
|---|---|---|
| ADS pool | 74.1 | 98.9 |
| ADS pool filter | 31.9 (0.43) | 44.6 (0.45) |
| parlay | 37.1 (0.5) | 51.6 (0.52) |
| parlay filter | 24.6 (0.33) | 37.7 (0.38) |

**greedy forest t4** (noise A/A at most 0%)

| | gnm8, n = 1000000 | gnm8, n = 10000000 |
|---|---|---|
| ADS pool | 15.4 | 25.5 |
| parlay | 2.93 (0.19) | 7.49 (0.29) |

**greedy mis t4** (noise A/A at most 1%)

| | gnm8, n = 1000000 | gnm8, n = 10000000 |
|---|---|---|
| ADS pool | 0.743 | 1.39 |
| parlay | 0.856 (1.2) | 1.01 (0.73) |

**greedy matching t4** (noise A/A at most 0%)

| | gnm8, n = 1000000 | gnm8, n = 10000000 |
|---|---|---|
| ADS pool | 4.64 | 8.74 |
| parlay | 4.52 (0.97) | 7.7 (0.88) |

**runtime t4** (no A/A run: the noise is that of the other tables)

| | all-to-all b1, n = 1000000 | all-to-all b64, n = 1000000 | coalesce, n = 1000000 | round-trip, n = 100000 | tree, n = 1000000 | run, n = 4 | end, n = 4 | full, n = 1000000 | stop, n = 1000000 |
|---|---|---|---|---|---|---|---|---|---|
| pool locked | 54.3 | 1.88 |  | 265 | 9.05 | 1.35e+03 | 1.8e+03 | 4.36 | 3.33e+03 |
| A/A | 54.8 (1) | 1.84 (0.98) |  | 254 (0.96) | 9.35 (1) | 1.39e+03 (1) | 1.46e+03 (0.81) | 4.18 (0.96) | 6.34e+03 (1.9) |
| pool locked-std | 54.5 (1) | 1.83 (0.97) |  | 272 (1) | 9.19 (1) | 1.21e+03 (0.9) | 1.34e+03 (0.74) | 4.22 (0.97) | 4.18e+03 (1.3) |
| pool inbox | 94.9 (1.7) | 3 (1.6) |  | 2.58e+03 (9.7) | 7.04 (0.78) | 1.24e+03 (0.92) | 1.4e+03 (0.78) | 4.92 (1.1) | 3.26e+03 (0.98) |
| pool lanes | 24.2 (0.45) | 2.24 (1.2) |  | 1.31e+03 (4.9) | 9.49 (1) | 1.16e+03 (0.86) | 1.42e+03 (0.79) | 7.75 (1.8) | 3.32e+03 (1) |
| pool mesh | 16.8 (0.31) | 0.691 (0.37) |  | 304 (1.1) | 4.81 (0.53) | 1.17e+03 (0.87) | 1.36e+03 (0.76) | 3.8 (0.87) | 4.72e+03 (1.4) |
| pool mesh-c64 |  |  |  |  |  |  |  | 33.6 (7.7) |  |
| pool mesh coalesce |  |  | 6.26 |  |  |  |  |  |  |
| pool mesh coalesce-std |  |  | 10.1 |  |  |  |  |  |  |
| pool ff-mesh | 20.1 (0.37) | 1.71 (0.91) |  |  |  |  |  |  |  |
| omp locked | 86 (1.6) | 1.05 (0.56) |  | 269 (1) | 4.47 (0.49) | 780 (0.58) | 1e+03 (0.56) | 3.28 (0.75) | 3.91e+03 (1.2) |
| omp locked-std | 54.7 (1) | 1.84 (0.98) |  | 266 (1) | 4.77 (0.53) | 810 (0.6) | 1.03e+03 (0.57) | 3.15 (0.72) | 4.44e+03 (1.3) |
| omp inbox | 96.2 (1.8) | 2.96 (1.6) |  | 2.59e+03 (9.8) | 6.76 (0.75) | 770 (0.57) | 1.04e+03 (0.58) | 4.95 (1.1) | 6.38e+03 (1.9) |
| omp lanes | 23.8 (0.44) | 2.26 (1.2) |  | 1.18e+03 (4.5) | 8.26 (0.91) | 780 (0.58) | 1.01e+03 (0.56) | 6.36 (1.5) | 3.79e+03 (1.1) |
| omp mesh | 18 (0.33) | 0.777 (0.41) |  | 209 (0.79) | 6.19 (0.68) | 780 (0.58) | 960 (0.53) | 4.18 (0.96) | 3.62e+03 (1.1) |
| omp mesh-c64 |  |  |  |  |  |  |  | 33.1 (7.6) |  |
| omp mesh coalesce |  |  | 6.86 |  |  |  |  |  |  |
| omp mesh coalesce-std |  |  | 10.1 |  |  |  |  |  |  |
| omp ff-mesh | 13.7 (0.25) | 1.63 (0.87) |  |  |  |  |  |  |  |
| tbb locked | 83.3 (1.5) | 1.08 (0.57) |  | 256 (0.97) | 4.52 (0.5) | 8.21e+03 (6.1) | 1.08e+04 (6) | 2.73 (0.63) | 9.97e+03 (3) |
| tbb locked-std | 54 (0.99) | 1.85 (0.98) |  | 257 (0.97) | 4.78 (0.53) | 8.03e+03 (5.9) | 1.48e+04 (8.2) | 3.18 (0.73) | 9.47e+03 (2.8) |
| tbb inbox | 94.4 (1.7) | 3.03 (1.6) |  | 2.59e+03 (9.8) | 6.76 (0.75) | 6.98e+03 (5.2) | 7.72e+03 (4.3) | 4.92 (1.1) | 1.17e+04 (3.5) |
| tbb lanes | 23.7 (0.44) | 2.27 (1.2) |  | 1.69e+03 (6.4) | 8.31 (0.92) | 7.95e+03 (5.9) | 1.31e+04 (7.3) | 6.35 (1.5) | 1.13e+04 (3.4) |
| tbb mesh | 16.2 (0.3) | 0.699 (0.37) |  | 206 (0.78) | 4.52 (0.5) | 7.75e+03 (5.7) | 1.1e+04 (6.1) | 2.55 (0.58) | 6.68e+03 (2) |
| tbb mesh-c64 |  |  |  |  |  |  |  | 33.8 (7.8) |  |
| tbb mesh coalesce |  |  | 5.76 |  |  |  |  |  |  |
| tbb mesh coalesce-std |  |  | 9.98 |  |  |  |  |  |  |
| tbb ff-mesh | 13.9 (0.26) | 1.63 (0.87) |  |  |  |  |  |  |  |
| ff locked | 71.5 (1.3) | 1.09 (0.58) |  | 249 (0.94) | 4.4 (0.49) | 1.99e+04 (15) | 1.94e+04 (11) | 2.71 (0.62) | 4.93e+04 (15) |
| ff locked-std | 54.8 (1) | 1.87 (0.99) |  | 256 (0.97) | 8.5 (0.94) | 2e+04 (15) | 1.91e+04 (11) | 3.02 (0.69) | 4.84e+04 (15) |
| ff inbox | 97.8 (1.8) | 3.06 (1.6) |  | 2.61e+03 (9.9) | 6.75 (0.75) | 2.15e+04 (16) | 1.96e+04 (11) | 4.99 (1.1) | 4.84e+04 (15) |
| ff lanes | 24.7 (0.45) | 2.25 (1.2) |  | 1.21e+03 (4.6) | 8.5 (0.94) | 1.99e+04 (15) | 1.96e+04 (11) | 6.31 (1.4) | 4.93e+04 (15) |
| ff mesh | 16.3 (0.3) | 0.709 (0.38) |  | 207 (0.78) | 4.55 (0.5) | 2.08e+04 (15) | 1.95e+04 (11) | 3.01 (0.69) | 4.74e+04 (14) |
| ff mesh-c64 |  |  |  |  |  |  |  | 32.1 (7.4) |  |
| ff mesh coalesce |  |  | 5.86 |  |  |  |  |  |  |
| ff mesh coalesce-std |  |  | 9.87 |  |  |  |  |  |  |
| ff ff-mesh | 13.8 (0.26) | 1.75 (0.93) |  |  |  |  |  |  |  |

**parallel sort uint64 t8** (noise A/A at most 10%)

| | random, n = 1000000 | sorted, n = 1000000 | reversed, n = 1000000 | few, n = 1000000 | organ, n = 1000000 | runs16, n = 1000000 | random, n = 10000000 | sorted, n = 10000000 | reversed, n = 10000000 | few, n = 10000000 | organ, n = 10000000 | runs16, n = 10000000 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| tbb::parallel_sort | 11.9 | 0.0981 | 2.82 | 12.3 | 6.25 | 5.72 | 14 | 0.203 | 3.36 | 11.1 | 5.66 | 8.32 |
| ADS::sort pool | 1.13 (0.095) | 0.0568 (0.58) | 0.324 (0.11) | 0.287 (0.023) | 0.636 (0.1) | 1.46 (0.26) | 1.73 (0.12) | 0.194 (0.96) | 0.371 (0.11) | 0.399 (0.036) | 1.1 (0.19) | 1.95 (0.23) |
| ADS::sort FastFlow | 1.32 (0.11) | 0.0608 (0.62) | 0.373 (0.13) | 0.318 (0.026) | 0.674 (0.11) | 1.66 (0.29) | 2.06 (0.15) | 0.195 (0.96) | 0.372 (0.11) | 0.445 (0.04) | 1.1 (0.19) | 2.12 (0.25) |
| ADS::sort OpenMP | 1.15 (0.097) | 0.0548 (0.56) | 0.323 (0.11) | 0.357 (0.029) | 0.661 (0.11) | 1.48 (0.26) | 1.78 (0.13) | 0.198 (0.98) | 0.405 (0.12) | 0.829 (0.075) | 1.42 (0.25) | 1.98 (0.24) |
| ADS::sort TBB | 1.16 (0.097) | 0.0781 (0.8) | 0.508 (0.18) | 0.641 (0.052) | 1.49 (0.24) | 3.48 (0.61) | 2.9 (0.21) | 0.201 (0.99) | 0.39 (0.12) | 0.675 (0.061) | 1.61 (0.28) | 3.23 (0.39) |
| ADS::learnedSort pool | 1.37 (0.12) | 0.809 (8.2) | 1.24 (0.44) | 0.331 (0.027) | 1.29 (0.21) | 1.49 (0.26) | 1.79 (0.13) | 1.02 (5) | 1.44 (0.43) | 0.387 (0.035) | 1.46 (0.26) | 1.32 (0.16) |
| std::sort(par) | 8.39 (0.7) | 0.513 (5.2) | 1.02 (0.36) | 3.38 (0.28) | 0.93 (0.15) | 1.14 (0.2) | 11.7 (0.84) | 1.22 (6) | 4.62 (1.4) | 6.08 (0.55) | 3.61 (0.64) | 3.82 (0.46) |
| __gnu_parallel::sort | 7.68 (0.64) | 1.2 (12) | 0.949 (0.34) | 2.7 (0.22) | 1.3 (0.21) | 6.89 (1.2) | 8.81 (0.63) | 2.17 (11) | 1.85 (0.55) | 3.15 (0.28) | 2.17 (0.38) | 9.97 (1.2) |
| ips4o::parallel::sort | 2.79 (0.23) | 0.0362 (0.37) | 2.53 (0.9) | 0.548 (0.045) | 2.36 (0.38) | 2.77 (0.48) | 3.12 (0.22) | 0.196 (0.97) | 2.84 (0.85) | 1.09 (0.098) | 2.73 (0.48) | 3.09 (0.37) |
| ips2ra::parallel::sort | 1.72 (0.14) | 0.84 (8.6) | 0.992 (0.35) | 0.43 (0.035) | 1.12 (0.18) | 1.33 (0.23) | 2.72 (0.19) | 1.09 (5.4) | 1.65 (0.49) | 0.873 (0.079) | 1.89 (0.33) | 1.87 (0.22) |
| ff_DC mergesort (ADS leaves) | 12.1 (1) | 4.94 (50) | 5.02 (1.8) | 5.52 (0.45) | 5.12 (0.82) | 5.5 (0.96) | 13.7 (0.98) | 8.17 (40) | 7.97 (2.4) | 8.17 (0.74) | 8.06 (1.4) | 8.08 (0.97) |
| parlay::sort_inplace | 8.27 (0.69) | 4.73 (48) | 5.18 (1.8) | 1.85 (0.15) | 5.86 (0.94) | 6.57 (1.1) | 8.3 (0.59) | 4.44 (22) | 4.91 (1.5) | 3.37 (0.3) | 5.48 (0.97) | 6.17 (0.74) |
| parlay::integer_sort_inplace | 2.24 (0.19) | 1.15 (12) | 1.12 (0.4) | 0.63 (0.051) | 1.25 (0.2) | 1.33 (0.23) | 2.32 (0.17) | 2.65 (13) | 2.58 (0.77) | 1.28 (0.12) | 2.86 (0.51) | 2.61 (0.31) |

**parallel sort double t8** (noise A/A at most 24%)

| | random, n = 1000000 | sorted, n = 1000000 | reversed, n = 1000000 | few, n = 1000000 | organ, n = 1000000 | runs16, n = 1000000 | random, n = 10000000 | sorted, n = 10000000 | reversed, n = 10000000 | few, n = 10000000 | organ, n = 10000000 | runs16, n = 10000000 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| tbb::parallel_sort | 15.1 | 0.0914 | 1.95 | 14.5 | 5.32 | 7.36 | 18 | 0.202 | 3.41 | 13.6 | 5.84 | 9.91 |
| ADS::sort pool | 1.49 (0.099) | 0.062 (0.68) | 0.211 (0.11) | 0.555 (0.038) | 0.89 (0.17) | 2.43 (0.33) | 2.04 (0.11) | 0.194 (0.96) | 0.371 (0.11) | 0.647 (0.048) | 1.29 (0.22) | 2.87 (0.29) |
| ADS::sort FastFlow | 1.74 (0.12) | 0.0609 (0.67) | 0.185 (0.095) | 0.581 (0.04) | 0.938 (0.18) | 2.74 (0.37) | 2.23 (0.12) | 0.194 (0.96) | 0.37 (0.11) | 0.69 (0.051) | 1.36 (0.23) | 3.19 (0.32) |
| ADS::sort OpenMP | 1.94 (0.13) | 0.0673 (0.74) | 0.196 (0.1) | 0.567 (0.039) | 0.881 (0.17) | 2.42 (0.33) | 1.95 (0.11) | 0.197 (0.98) | 0.382 (0.11) | 1.1 (0.081) | 1.6 (0.27) | 2.9 (0.29) |
| ADS::sort TBB | 3.34 (0.22) | 0.172 (1.9) | 0.35 (0.18) | 1.29 (0.089) | 1.82 (0.34) | 2.86 (0.39) | 3.44 (0.19) | 0.203 (1) | 0.389 (0.11) | 1.32 (0.097) | 2.15 (0.37) | 2.92 (0.29) |
| ADS::learnedSort pool | 1.76 (0.12) | 0.908 (9.9) | 1.35 (0.69) | 0.616 (0.043) | 1.38 (0.26) | 1.64 (0.22) | 2 (0.11) | 1.07 (5.3) | 1.5 (0.44) | 0.635 (0.047) | 1.52 (0.26) | 1.42 (0.14) |
| std::sort(par) | 11.9 (0.79) | 0.504 (5.5) | 1.12 (0.57) | 4.29 (0.3) | 0.972 (0.18) | 1.13 (0.15) | 15.8 (0.88) | 1.13 (5.6) | 4.64 (1.4) | 6.78 (0.5) | 3.32 (0.57) | 3.52 (0.36) |
| __gnu_parallel::sort | 11.4 (0.76) | 1.24 (14) | 1.05 (0.54) | 3.69 (0.26) | 1.27 (0.24) | 8.48 (1.2) | 13.2 (0.73) | 2.15 (11) | 1.9 (0.56) | 4.11 (0.3) | 2.11 (0.36) | 11.8 (1.2) |
| ips4o::parallel::sort | 3.59 (0.24) | 0.069 (0.75) | 2.99 (1.5) | 0.681 (0.047) | 3.04 (0.57) | 3.57 (0.49) | 3.99 (0.22) | 0.197 (0.98) | 3.35 (0.98) | 1.31 (0.097) | 3.42 (0.59) | 3.94 (0.4) |
| ff_DC mergesort (ADS leaves) | 14.9 (0.98) | 4.98 (54) | 4.95 (2.5) | 5.42 (0.37) | 5.15 (0.97) | 5.38 (0.73) | 16.2 (0.9) | 7.98 (40) | 7.99 (2.3) | 8.02 (0.59) | 8 (1.4) | 8.05 (0.81) |
| parlay::sort_inplace | 11.2 (0.74) | 5.25 (57) | 5.76 (3) | 1.95 (0.13) | 6.99 (1.3) | 8.08 (1.1) | 10.9 (0.61) | 4.79 (24) | 5.32 (1.6) | 3.47 (0.26) | 6.23 (1.1) | 7.48 (0.75) |

**parallel sort string t8** (noise A/A at most 5%)

| | random, n = 100000 | sorted, n = 100000 | reversed, n = 100000 | few, n = 100000 | organ, n = 100000 | runs16, n = 100000 | random, n = 1000000 | sorted, n = 1000000 | reversed, n = 1000000 | few, n = 1000000 | organ, n = 1000000 | runs16, n = 1000000 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| tbb::parallel_sort | 56 | 46.6 | 46.3 | 46.9 | 47.8 | 46.8 | 63 | 55.7 | 54.7 | 48.3 | 55.8 | 54.8 |
| ADS::sort pool | 6.56 (0.12) | 6.36 (0.14) | 6.53 (0.14) | 5.85 (0.12) | 6.93 (0.15) | 6.43 (0.14) | 11.2 (0.18) | 10.5 (0.19) | 10.7 (0.2) | 8.9 (0.18) | 11.6 (0.21) | 10.8 (0.2) |
| ADS::sort FastFlow | 6.9 (0.12) | 6.81 (0.15) | 6.8 (0.15) | 5.92 (0.13) | 7.38 (0.15) | 6.78 (0.14) | 12.3 (0.19) | 11.3 (0.2) | 11.5 (0.21) | 9.41 (0.19) | 12.6 (0.23) | 11.8 (0.22) |
| ADS::sort OpenMP | 6.93 (0.12) | 6.74 (0.14) | 7.09 (0.15) | 6.19 (0.13) | 7.26 (0.15) | 6.84 (0.15) | 12.4 (0.2) | 18 (0.32) | 18 (0.33) | 16.3 (0.34) | 19.4 (0.35) | 18.2 (0.33) |
| ADS::sort TBB | 15.4 (0.27) | 15.5 (0.33) | 15.4 (0.33) | 14.8 (0.32) | 16.4 (0.34) | 15.3 (0.33) | 18.3 (0.29) | 17.7 (0.32) | 17.8 (0.32) | 16.1 (0.33) | 19.3 (0.35) | 18.1 (0.33) |
| std::sort(par) | 50.2 (0.9) | 34.5 (0.74) | 34.1 (0.74) | 30.7 (0.65) | 34.2 (0.72) | 35.6 (0.76) | 40.7 (0.65) | 28.5 (0.51) | 28.6 (0.52) | 30 (0.62) | 31 (0.55) | 33.1 (0.6) |
| __gnu_parallel::sort | 30.6 (0.55) | 25.9 (0.56) | 26.1 (0.56) | 21.4 (0.46) | 26 (0.54) | 26.7 (0.57) | 51.3 (0.81) | 51.2 (0.92) | 48.7 (0.89) | 38 (0.79) | 49.9 (0.89) | 51.1 (0.93) |
| ips4o::parallel::sort | 15.5 (0.28) | 14.8 (0.32) | 15.5 (0.33) | 5.32 (0.11) | 15.9 (0.33) | 15.9 (0.34) | 20.1 (0.32) | 19 (0.34) | 20.3 (0.37) | 12.2 (0.25) | 19.4 (0.35) | 19 (0.35) |
| ff_DC mergesort (ADS leaves) | 61 (1.1) | 51.1 (1.1) | 50.8 (1.1) | 49.8 (1.1) | 51.2 (1.1) | 51.3 (1.1) | 65.7 (1) | 65.9 (1.2) | 66.2 (1.2) | 53.6 (1.1) | 54.5 (0.98) | 55.6 (1) |
| parlay::sort_inplace | 27.5 (0.49) | 26.9 (0.58) | 26.3 (0.57) | 14.2 (0.3) | 27.3 (0.57) | 26.6 (0.57) | 49.4 (0.78) | 53.3 (0.96) | 54.2 (0.99) | 22.9 (0.48) | 53.5 (0.96) | 55 (1) |

**parallel stableSort uint64 t8** (noise A/A at most 8%)

| | random, n = 1000000 | sorted, n = 1000000 | reversed, n = 1000000 | few, n = 1000000 | organ, n = 1000000 | runs16, n = 1000000 | random, n = 10000000 | sorted, n = 10000000 | reversed, n = 10000000 | few, n = 10000000 | organ, n = 10000000 | runs16, n = 10000000 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| std::stable_sort(par) | 8.68 | 0.565 | 1.61 | 3.98 | 1.26 | 1.17 | 11.9 | 1.13 | 4.37 | 6.49 | 3.66 | 3.74 |
| ff_DC mergesort (ADS leaves) | 12.3 (1.4) | 5.05 (8.9) | 4.95 (3.1) | 5.42 (1.4) | 5.13 (4.1) | 5.37 (4.6) | 13.7 (1.2) | 8.07 (7.1) | 8.04 (1.8) | 8.16 (1.3) | 8.05 (2.2) | 8.04 (2.1) |
| parlay::integer_sort_inplace | 4.26 (0.49) | 1.69 (3) | 1.7 (1.1) | 0.977 (0.25) | 1.86 (1.5) | 2.06 (1.8) | 4.02 (0.34) | 2.64 (2.3) | 2.57 (0.59) | 1.28 (0.2) | 2.86 (0.78) | 2.61 (0.7) |
| ADS::stableSort pool | 1.1 (0.13) | 0.0544 (0.096) | 0.313 (0.19) | 0.29 (0.073) | 0.612 (0.49) | 1.45 (1.2) | 1.79 (0.15) | 0.194 (0.17) | 0.372 (0.085) | 0.388 (0.06) | 1.08 (0.3) | 1.94 (0.52) |
| ADS::stableSort FastFlow | 1.35 (0.16) | 0.0613 (0.11) | 0.324 (0.2) | 0.317 (0.08) | 0.648 (0.51) | 1.68 (1.4) | 2.04 (0.17) | 0.195 (0.17) | 0.359 (0.082) | 0.443 (0.068) | 1.15 (0.31) | 2.14 (0.57) |
| ADS::stableSort OpenMP | 1.22 (0.14) | 0.0547 (0.097) | 0.312 (0.19) | 0.348 (0.087) | 0.663 (0.53) | 1.49 (1.3) | 1.79 (0.15) | 0.198 (0.17) | 0.403 (0.092) | 0.694 (0.11) | 1.42 (0.39) | 1.98 (0.53) |
| ADS::stableSort TBB | 1.12 (0.13) | 0.0761 (0.13) | 0.34 (0.21) | 0.304 (0.076) | 0.676 (0.54) | 1.52 (1.3) | 2.9 (0.24) | 0.202 (0.18) | 0.393 (0.09) | 0.674 (0.1) | 1.61 (0.44) | 3.23 (0.86) |
| ADS::learnedStableSort pool | 1.32 (0.15) | 0.819 (1.4) | 1.25 (0.78) | 0.342 (0.086) | 1.29 (1) | 1.5 (1.3) | 1.81 (0.15) | 1.02 (0.9) | 1.45 (0.33) | 0.387 (0.06) | 1.47 (0.4) | 1.34 (0.36) |
| __gnu_parallel::stable_sort | 9.24 (1.1) | 1.55 (2.7) | 1.78 (1.1) | 4.11 (1) | 1.85 (1.5) | 1.76 (1.5) | 11.2 (0.94) | 5.76 (5.1) | 5.97 (1.4) | 6.84 (1.1) | 5.55 (1.5) | 5.99 (1.6) |
| parlay::stable_sort_inplace | 12.6 (1.5) | 3.19 (5.6) | 4.84 (3) | 5.93 (1.5) | 3.97 (3.2) | 3.49 (3) | 15.8 (1.3) | 4.23 (3.7) | 6.63 (1.5) | 7.4 (1.1) | 5.31 (1.5) | 4.36 (1.2) |

**parallel stableSort double t8** (noise A/A at most 5%)

| | random, n = 1000000 | sorted, n = 1000000 | reversed, n = 1000000 | few, n = 1000000 | organ, n = 1000000 | runs16, n = 1000000 | random, n = 10000000 | sorted, n = 10000000 | reversed, n = 10000000 | few, n = 10000000 | organ, n = 10000000 | runs16, n = 10000000 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| std::stable_sort(par) | 11.8 | 0.576 | 1.63 | 4.8 | 1.25 | 1.18 | 15.5 | 1.15 | 4.25 | 7.22 | 3.18 | 3.67 |
| ff_DC mergesort (ADS leaves) | 14.9 (1.3) | 1.96 (3.4) | 4.97 (3) | 5.41 (1.1) | 5.08 (4.1) | 5.32 (4.5) | 16.1 (1) | 8.01 (7) | 7.97 (1.9) | 8 (1.1) | 8 (2.5) | 8.04 (2.2) |
| ADS::stableSort pool | 1.76 (0.15) | 0.0617 (0.11) | 0.197 (0.12) | 1.08 (0.23) | 0.877 (0.7) | 2.4 (2) | 1.98 (0.13) | 0.194 (0.17) | 0.373 (0.088) | 1.35 (0.19) | 1.28 (0.4) | 2.86 (0.78) |
| ADS::stableSort FastFlow | 1.72 (0.15) | 0.0687 (0.12) | 0.177 (0.11) | 1.15 (0.24) | 0.932 (0.75) | 2.76 (2.3) | 2.22 (0.14) | 0.195 (0.17) | 0.365 (0.086) | 1.53 (0.21) | 1.37 (0.43) | 3.2 (0.87) |
| ADS::stableSort OpenMP | 1.52 (0.13) | 0.0609 (0.11) | 0.211 (0.13) | 0.989 (0.21) | 0.884 (0.71) | 2.4 (2) | 1.96 (0.13) | 0.198 (0.17) | 0.382 (0.09) | 1.38 (0.19) | 1.31 (0.41) | 2.9 (0.79) |
| ADS::stableSort TBB | 3.4 (0.29) | 0.177 (0.31) | 0.343 (0.21) | 2.49 (0.52) | 1.66 (1.3) | 2.47 (2.1) | 3.45 (0.22) | 0.203 (0.18) | 0.388 (0.091) | 2.78 (0.39) | 2.15 (0.68) | 2.92 (0.8) |
| ADS::learnedStableSort pool | 2 (0.17) | 0.865 (1.5) | 0.885 (0.54) | 1.17 (0.24) | 0.949 (0.76) | 1.54 (1.3) | 2 (0.13) | 1.07 (0.93) | 1.07 (0.25) | 1.38 (0.19) | 1.11 (0.35) | 1.31 (0.36) |
| __gnu_parallel::stable_sort | 11.8 (1) | 1.5 (2.6) | 1.75 (1.1) | 4.87 (1) | 1.85 (1.5) | 1.73 (1.5) | 14.5 (0.94) | 5.7 (5) | 5.95 (1.4) | 7.61 (1.1) | 5.56 (1.7) | 5.99 (1.6) |
| parlay::stable_sort_inplace | 16.5 (1.4) | 3.05 (5.3) | 5.44 (3.3) | 8.47 (1.8) | 4.63 (3.7) | 3.53 (3) | 20.8 (1.3) | 4.15 (3.6) | 8.22 (1.9) | 11 (1.5) | 5.96 (1.9) | 4.32 (1.2) |

**parallel stableSort string t8** (noise A/A at most 3%)

| | random, n = 100000 | sorted, n = 100000 | reversed, n = 100000 | few, n = 100000 | organ, n = 100000 | runs16, n = 100000 | random, n = 1000000 | sorted, n = 1000000 | reversed, n = 1000000 | few, n = 1000000 | organ, n = 1000000 | runs16, n = 1000000 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| std::stable_sort(par) | 50.4 | 25.2 | 25.8 | 32.1 | 25.9 | 28.9 | 41 | 24.4 | 22.4 | 31.7 | 32.8 | 36.2 |
| ff_DC mergesort (ADS leaves) | 60.7 (1.2) | 50.9 (2) | 50.3 (1.9) | 49.5 (1.5) | 50.6 (2) | 51.2 (1.8) | 65 (1.6) | 54.3 (2.2) | 54.1 (2.4) | 52.9 (1.7) | 54.6 (1.7) | 55.4 (1.5) |
| ADS::stableSort pool | 6.45 (0.13) | 6.3 (0.25) | 6.44 (0.25) | 5.82 (0.18) | 6.78 (0.26) | 6.35 (0.22) | 11.1 (0.27) | 10.3 (0.42) | 10.4 (0.47) | 8.76 (0.28) | 11.3 (0.34) | 10.7 (0.3) |
| ADS::stableSort FastFlow | 6.92 (0.14) | 6.79 (0.27) | 6.78 (0.26) | 5.62 (0.17) | 7.36 (0.28) | 6.78 (0.23) | 12.6 (0.31) | 11.4 (0.47) | 11.5 (0.51) | 9.41 (0.3) | 12.5 (0.38) | 11.8 (0.33) |
| ADS::stableSort OpenMP | 6.99 (0.14) | 6.79 (0.27) | 6.85 (0.27) | 6.23 (0.19) | 7.24 (0.28) | 6.78 (0.23) | 12.3 (0.3) | 17.8 (0.73) | 17.9 (0.8) | 16.3 (0.51) | 19.3 (0.59) | 18.2 (0.5) |
| ADS::stableSort TBB | 15.6 (0.31) | 15.6 (0.62) | 15.5 (0.6) | 14.9 (0.46) | 16.4 (0.64) | 15.6 (0.54) | 18.8 (0.46) | 18.1 (0.74) | 18.1 (0.81) | 16.4 (0.52) | 19.6 (0.6) | 18.5 (0.51) |
| __gnu_parallel::stable_sort | 33.9 (0.67) | 22.6 (0.9) | 23 (0.89) | 25.8 (0.8) | 22.2 (0.86) | 24.4 (0.84) | 65.3 (1.6) | 52 (2.1) | 49.3 (2.2) | 47.4 (1.5) | 50.3 (1.5) | 52.8 (1.5) |
| parlay::stable_sort_inplace | 34.1 (0.68) | 19.1 (0.76) | 20.8 (0.81) | 24 (0.75) | 23.9 (0.92) | 26.1 (0.9) | 49.8 (1.2) | 45.9 (1.9) | 49.3 (2.2) | 39.8 (1.3) | 49.3 (1.5) | 51.9 (1.4) |

**parallel reduce t8** (noise A/A at most 3%)

| | uint64, n = 1000000 | uint64, n = 10000000 |
|---|---|---|
| tbb::parallel_reduce | 0.0357 | 0.194 |
| ADS::parallelReduce pool | 0.026 (0.73) | 0.196 (1) |
| ADS::parallelReduce FastFlow | 0.0384 (1.1) | 0.196 (1) |
| ADS::parallelReduce OpenMP | 0.0364 (1) | 0.199 (1) |
| ADS::parallelReduce TBB | 0.043 (1.2) | 0.197 (1) |
| std::reduce(par) | 0.0405 (1.1) | 0.194 (1) |
| omp reduction | 0.0151 (0.42) | 0.194 (1) |
| parlay::reduce | 0.0269 (0.75) | 0.194 (1) |
| ff::ParallelForReduce | 0.0681 (1.9) | 0.195 (1) |

**parallel scan t8** (noise A/A at most 9%)

| | uint64, n = 1000000 | uint64, n = 10000000 |
|---|---|---|
| tbb::parallel_scan | 0.153 | 0.355 |
| ADS::parallelInclusiveScan pool | 0.0739 (0.48) | 0.229 (0.64) |
| ADS::parallelInclusiveScan FastFlow | 0.086 (0.56) | 0.233 (0.66) |
| ADS::parallelInclusiveScan OpenMP | 0.0743 (0.49) | 0.255 (0.72) |
| ADS::parallelInclusiveScan TBB | 0.0856 (0.56) | 0.257 (0.72) |
| std::inclusive_scan(par) | 0.14 (0.92) | 0.375 (1.1) |
| omp scan | 0.0638 (0.42) | 0.41 (1.2) |
| parlay::scan_inclusive_inplace | 0.121 (0.79) | 0.395 (1.1) |

**parallel map t8** (noise A/A at most 3%)

| | uint64, n = 1000000 | uint64, n = 10000000 |
|---|---|---|
| tbb::parallel_for | 0.0438 | 0.215 |
| ADS::parallelForBlocks pool | 0.0229 (0.52) | 0.213 (0.99) |
| ADS::parallelForBlocks FastFlow | 0.0421 (0.96) | 0.216 (1) |
| ADS::parallelForBlocks OpenMP | 0.035 (0.8) | 0.212 (0.99) |
| ADS::parallelForBlocks TBB | 0.0415 (0.95) | 0.216 (1) |
| std::for_each(par) | 0.0385 (0.88) | 0.215 (1) |
| omp for | 0.0207 (0.47) | 0.207 (0.96) |
| parlay::parallel_for | 0.192 (4.4) | 0.27 (1.3) |
| ff::ParallelFor | 0.118 (2.7) | 0.218 (1) |

**parallel merge t8** (noise A/A at most 0%)

| | k4, n = 1000000 | k64, n = 1000000 | k4, n = 10000000 | k64, n = 10000000 |
|---|---|---|---|---|
| __gnu_parallel::stable_multiway_merge | 0.68 | 4.5 | 0.67 | 4.3 |
| ADS::multiwayMerge pool | 0.606 (0.89) | 2.1 (0.47) | 0.593 (0.89) | 1.87 (0.43) |
| ADS::multiwayMerge FastFlow | 0.688 (1) | 2.32 (0.52) | 0.672 (1) | 2.11 (0.49) |
| ADS::multiwayMerge OpenMP | 0.607 (0.89) | 2.13 (0.47) | 0.594 (0.89) | 1.87 (0.43) |
| ADS::multiwayMerge TBB | 0.623 (0.92) | 2.77 (0.62) | 1.16 (1.7) | 1.86 (0.43) |
| tlx::stable_parallel_multiway_merge | 0.669 (0.98) | 4.03 (0.9) | 0.658 (0.98) | 3.91 (0.91) |

**parallel spmv t8** (noise A/A at most 3%)

| | uniform, n = 799972 | powerlaw, n = 1131591 | uniform, n = 7999971 | powerlaw, n = 11315130 |
|---|---|---|---|---|
| tbb::parallel_for rows | 0.128 | 0.166 | 0.329 | 0.383 |
| Eigen::SparseMatrix | 0.156 (1.2) | 0.223 (1.3) | 0.422 (1.3) | 0.435 (1.1) |
| ADS::CsrMatrix pool | 0.142 (1.1) | 0.147 (0.89) | 0.323 (0.98) | 0.327 (0.85) |
| ADS::CsrMatrix FastFlow | 0.131 (1) | 0.162 (0.97) | 0.318 (0.96) | 0.316 (0.83) |
| ADS::CsrMatrix OpenMP | 0.115 (0.9) | 0.14 (0.84) | 0.312 (0.95) | 0.323 (0.84) |
| ADS::CsrMatrix TBB | 0.139 (1.1) | 0.172 (1) | 0.353 (1.1) | 0.442 (1.2) |
| ADS::SellMatrix pool | 0.096 (0.75) | 0.123 (0.74) | 0.325 (0.99) | 0.422 (1.1) |
| ADS::SellMatrix FastFlow | 0.108 (0.85) | 0.134 (0.81) | 0.326 (0.99) | 0.416 (1.1) |
| ADS::SellMatrix OpenMP | 0.105 (0.82) | 0.123 (0.74) | 0.328 (1) | 0.42 (1.1) |
| ADS::SellMatrix TBB | 0.122 (0.95) | 0.131 (0.78) | 0.337 (1) | 0.431 (1.1) |
| ADS::CsrMatrix merge pool | 0.121 (0.94) | 0.151 (0.91) | 0.324 (0.98) | 0.306 (0.8) |
| ADS::CsrMatrix merge FastFlow | 0.13 (1) | 0.151 (0.91) | 0.329 (1) | 0.313 (0.82) |
| ADS::CsrMatrix merge OpenMP | 0.117 (0.91) | 0.138 (0.83) | 0.323 (0.98) | 0.304 (0.8) |
| ADS::CsrMatrix merge TBB | 0.159 (1.2) | 0.17 (1) | 0.361 (1.1) | 0.442 (1.2) |
| ADS::SellMatrix merge pool | 0.105 (0.82) | 0.125 (0.75) | 0.316 (0.96) | 0.419 (1.1) |
| ADS::SellMatrix merge FastFlow | 0.115 (0.9) | 0.137 (0.82) | 0.33 (1) | 0.42 (1.1) |
| ADS::SellMatrix merge OpenMP | 0.123 (0.96) | 0.12 (0.72) | 0.338 (1) | 0.42 (1.1) |
| ADS::SellMatrix merge TBB | 0.124 (0.97) | 0.135 (0.81) | 0.339 (1) | 0.428 (1.1) |
| omp for rows | 0.119 (0.93) | 0.146 (0.88) | 0.328 (1) | 0.328 (0.86) |
| parlay::parallel_for rows | 0.171 (1.3) | 0.182 (1.1) | 0.337 (1) | 0.368 (0.96) |

**parallel gemm t8** (no A/A run: the noise is that of the other tables)

| | double, n = 1073741824 | double, n = 8589934592 |
|---|---|---|
| ADS::gemm pool | 0.0361 | 0.0359 |
| ADS::gemm FastFlow | 0.0362 (1) | 0.036 (1) |
| ADS::gemm OpenMP | 0.0362 (1) | 0.0359 (1) |
| ADS::gemm TBB | 0.0362 (1) | 0.0359 (1) |
| Eigen::Matrix | 0.0058 (0.16) | 0.0058 (0.16) |

**parallel bfs t8** (noise A/A at most 1%)

| | uniform, n = 2097108 | kronecker, n = 2096224 | uniform, n = 16777176 | kronecker, n = 16775310 |
|---|---|---|---|---|
| gapbs DOBFS | 0.173 | 0.0816 | 0.111 | 0.0759 |
| parlay BFS_ligra | 0.311 (1.8) | 0.359 (4.4) | 0.479 (4.3) | 0.338 (4.4) |
| ADS::bfsDistances pool | 0.175 (1) | 0.0967 (1.2) | 0.204 (1.8) | 0.107 (1.4) |
| ADS::bfsDistances FastFlow | 0.144 (0.83) | 0.0592 (0.73) | 0.126 (1.1) | 0.0928 (1.2) |
| ADS::bfsDistances OpenMP | 0.157 (0.91) | 0.0951 (1.2) | 0.176 (1.6) | 0.094 (1.2) |
| ADS::bfsDistances TBB | 0.16 (0.93) | 0.172 (2.1) | 0.223 (2) | 0.153 (2) |

**parallel bfs-insert t8** (no A/A run: the noise is that of the other tables)

| | uniform, n = 2097236 | kronecker, n = 2096352 | uniform, n = 16778200 | kronecker, n = 16776334 |
|---|---|---|---|---|
| gapbs DOBFS | 0.174 | 0.0814 | 0.111 | 0.0785 |
| ADS::bfsDistances pool | 0.155 (0.89) | 0.148 (1.8) | 0.137 (1.2) | 0.107 (1.4) |
| ADS::bfsDistances FastFlow | 0.142 (0.82) | 0.0555 (0.68) | 0.127 (1.1) | 0.0938 (1.2) |
| ADS::bfsDistances OpenMP | 0.155 (0.89) | 0.14 (1.7) | 0.115 (1) | 0.108 (1.4) |
| ADS::bfsDistances TBB | 0.16 (0.92) | 0.18 (2.2) | 0.19 (1.7) | 0.155 (2) |
| ADS::bfsInsertArcs pool | 0.0009 (0.0052) | 0.0004 (0.0049) | 0.0003 (0.0027) | 0.0007 (0.0089) |
| ADS::bfsInsertArcs FastFlow | 0.0009 (0.0052) | 0.0005 (0.0061) | 0.0003 (0.0027) | 0.0005 (0.0064) |
| ADS::bfsInsertArcs OpenMP | 0.0009 (0.0052) | 0.0004 (0.0049) | 0.0003 (0.0027) | 0.0006 (0.0076) |
| ADS::bfsInsertArcs TBB | 0.0009 (0.0052) | 0.0004 (0.0049) | 0.0003 (0.0027) | 0.0006 (0.0076) |

**parallel cc t8** (noise A/A at most 2%)

| | uniform, n = 2097108 | kronecker, n = 2096224 | uniform, n = 16777176 | kronecker, n = 16775310 |
|---|---|---|---|---|
| gapbs Afforest | 0.35 | 0.338 | 0.209 | 0.175 |
| gapbs ShiloachVishkin | 0.654 (1.9) | 1.03 (3) | 0.452 (2.2) | 0.653 (3.7) |
| ADS::connectedComponents pool | 0.162 (0.46) | 0.392 (1.2) | 0.231 (1.1) | 0.224 (1.3) |
| ADS::connectedComponents FastFlow | 0.195 (0.56) | 0.253 (0.75) | 0.2 (0.96) | 0.23 (1.3) |
| ADS::connectedComponents OpenMP | 0.163 (0.47) | 0.22 (0.65) | 0.179 (0.85) | 0.189 (1.1) |
| ADS::connectedComponents TBB | 0.184 (0.53) | 0.392 (1.2) | 0.266 (1.3) | 0.201 (1.1) |

**parallel bcc t8** (noise A/A at most 2%)

| | uniform, n = 2097108 | kronecker, n = 2096224 | sparse, n = 262138 | grid, n = 182414 | uniform, n = 33554382 | kronecker, n = 33552010 | sparse, n = 4194288 | grid, n = 2932324 |
|---|---|---|---|---|---|---|---|---|
| ADS::biconnectedComponents pool | 1.15 | 1.21 | 11 | 17.2 | 1.76 | 1.22 | 13.7 | 19.7 |
| FAST-BCC | 3.96 (3.4) | 2.98 (2.5) | 23.4 (2.1) | 38.2 (2.2) | 3.27 (1.9) | 2.17 (1.8) | 18 (1.3) | 28.9 (1.5) |
| ADS::biconnectedComponents FastFlow | 1.35 (1.2) | 1.44 (1.2) | 12.8 (1.2) | 19.9 (1.2) | 2.06 (1.2) | 1.42 (1.2) | 16.3 (1.2) | 23.7 (1.2) |
| ADS::biconnectedComponents OpenMP | 1.27 (1.1) | 1.33 (1.1) | 11.9 (1.1) | 18.6 (1.1) | 1.69 (0.96) | 1.32 (1.1) | 14.2 (1) | 20.7 (1.1) |
| ADS::biconnectedComponents TBB | 1.23 (1.1) | 1.31 (1.1) | 11.8 (1.1) | 18.5 (1.1) | 1.71 (0.97) | 1.23 (1) | 13.8 (1) | 20 (1) |

**parallel sssp t8** (noise A/A at most 3%)

| | uniform, n = 2097108 | kronecker, n = 2096224 | grid, n = 261120 | uniform, n = 33554382 | kronecker, n = 33552010 | grid, n = 4190208 |
|---|---|---|---|---|---|---|
| ADS::deltaStepping pool | 1.01 | 1.61 | 6.76 | 1.54 | 0.925 | 4.49 |
| gapbs DeltaStep | 1.09 (1.1) | 1.15 (0.71) | 3.89 (0.58) | 2.05 (1.3) | 1.74 (1.9) | 4.27 (0.95) |
| parlay bucketed_dijkstra | 7.94 (7.9) | 4.21 (2.6) | 3.74e+03 (5.5e+02) | 3.11 (2) | 1.87 (2) | 3.94e+03 (8.8e+02) |
| ADS::deltaStepping FastFlow | 1.16 (1.1) | 1 (0.62) | 3.77 (0.56) | 1.74 (1.1) | 1.02 (1.1) | 5.01 (1.1) |
| ADS::deltaStepping OpenMP | 0.994 (0.98) | 1.74 (1.1) | 5.7 (0.84) | 1.56 (1) | 0.931 (1) | 4.49 (1) |
| ADS::deltaStepping TBB | 1.01 (1) | 1.61 (1) | 6.74 (1) | 1.56 (1) | 0.93 (1) | 4.48 (1) |
| ADS::rhoStepping pool | 4.78 (4.7) | 1.6 (0.99) | 64.1 (9.5) | 9.38 (6.1) | 1.53 (1.7) | 29.2 (6.5) |
| ADS::rhoStepping FastFlow | 5.57 (5.5) | 1.84 (1.1) | 72 (11) | 10.5 (6.8) | 1.77 (1.9) | 33.5 (7.5) |
| ADS::rhoStepping OpenMP | 5.01 (5) | 1.65 (1) | 70.9 (10) | 9.47 (6.1) | 1.46 (1.6) | 33 (7.4) |
| ADS::rhoStepping TBB | 4.88 (4.8) | 2.27 (1.4) | 72 (11) | 9.41 (6.1) | 1.66 (1.8) | 30.6 (6.8) |
| ADS::deltaStepping interleaved pool | 0.965 (0.96) | 1.55 (0.96) | 6.5 (0.96) | 1.48 (0.96) | 0.883 (0.95) | 4.21 (0.94) |
| ADS::deltaStepping interleaved FastFlow | 1.11 (1.1) | 0.983 (0.61) | 3.67 (0.54) | 1.7 (1.1) | 0.985 (1.1) | 4.73 (1.1) |
| ADS::deltaStepping interleaved OpenMP | 0.962 (0.95) | 1.69 (1) | 5.52 (0.82) | 1.51 (0.98) | 0.88 (0.95) | 4.22 (0.94) |
| ADS::deltaStepping interleaved TBB | 1 (0.99) | 1.58 (0.98) | 6.55 (0.97) | 1.52 (0.99) | 0.896 (0.97) | 4.23 (0.94) |
| ADS::rhoStepping interleaved pool | 4.82 (4.8) | 1.59 (0.99) | 64.1 (9.5) | 9.16 (5.9) | 1.52 (1.6) | 27.9 (6.2) |
| ADS::rhoStepping interleaved FastFlow | 5.58 (5.5) | 1.91 (1.2) | 72.3 (11) | 10.2 (6.6) | 1.68 (1.8) | 31.5 (7) |
| ADS::rhoStepping interleaved OpenMP | 5.02 (5) | 1.59 (0.99) | 70.3 (10) | 9.11 (5.9) | 1.42 (1.5) | 32.1 (7.1) |
| ADS::rhoStepping interleaved TBB | 4.92 (4.9) | 2.25 (1.4) | 69.9 (10) | 8.88 (5.8) | 1.52 (1.6) | 29.6 (6.6) |

**parallel build rank/select t8** (noise A/A at most 1%)

| | 50%, n = 64000000 | 50%, n = 640000000 |
|---|---|---|
| ADS::RankSelect pool | 0.0133 | 0.0384 |
| ADS::RankSelect FastFlow | 0.0134 (1) | 0.0415 (1.1) |
| ADS::RankSelect OpenMP | 0.0182 (1.4) | 0.0403 (1) |
| ADS::RankSelect TBB | 0.0155 (1.2) | 0.0406 (1.1) |
| ADS::CompactRankSelect pool | 0.0021 (0.16) | 0.0248 (0.65) |
| ADS::CompactRankSelect FastFlow | 0.002 (0.15) | 0.0262 (0.68) |
| ADS::CompactRankSelect OpenMP | 0.0023 (0.17) | 0.0263 (0.68) |
| ADS::CompactRankSelect TBB | 0.0027 (0.2) | 0.0301 (0.78) |
| sdsl rank_support_v5+select_support_mcl | 0.274 (21) | 0.343 (8.9) |

**parallel build wavelet matrix t8** (noise A/A at most 2%)

| | 8 bits, n = 1000000 | 16 bits, n = 1000000 | 32 bits, n = 1000000 | 8 bits, n = 10000000 | 16 bits, n = 10000000 | 32 bits, n = 10000000 |
|---|---|---|---|---|---|---|
| ADS::WaveletMatrix pool | 1.89 | 4.01 | 8.13 | 1.52 | 3.17 | 10.8 |
| ADS::WaveletMatrix FastFlow | 2.45 (1.3) | 5.14 (1.3) | 10.1 (1.2) | 1.72 (1.1) | 3.68 (1.2) | 11.8 (1.1) |
| ADS::WaveletMatrix OpenMP | 1.91 (1) | 4.07 (1) | 8.14 (1) | 1.54 (1) | 3.27 (1) | 11 (1) |
| ADS::WaveletMatrix TBB | 1.95 (1) | 4.15 (1) | 13 (1.6) | 1.57 (1) | 3.24 (1) | 11.1 (1) |
| ADS::WaveletMatrix narrow pool | 1.88 (0.99) | 4.09 (1) | 8.27 (1) | 1.36 (0.89) | 3.04 (0.96) | 10.8 (1) |
| ADS::WaveletMatrix narrow FastFlow | 2.44 (1.3) | 5.15 (1.3) | 10.4 (1.3) | 1.57 (1) | 3.45 (1.1) | 11.7 (1.1) |
| ADS::WaveletMatrix narrow OpenMP | 1.9 (1) | 4.11 (1) | 8.24 (1) | 1.37 (0.9) | 3.06 (0.97) | 10.8 (1) |
| ADS::WaveletMatrix narrow TBB | 1.95 (1) | 4.5 (1.1) | 11.9 (1.5) | 1.4 (0.92) | 3.1 (0.98) | 11 (1) |
| sdsl::wm_int | 93.2 (49) | 176 (44) | 340 (42) | 93.5 (61) | 175 (55) | 355 (33) |

**parallel build huffman wavelet tree t8** (noise A/A at most 8%)

| | 8 bits skewed, n = 1000000 | 16 bits, n = 1000000 | 8 bits skewed, n = 10000000 | 16 bits, n = 10000000 |
|---|---|---|---|---|
| ADS::HuffmanWaveletTree pool | 2.24 | 33 | 2.09 | 16.5 |
| ADS::HuffmanWaveletTree FastFlow | 3.22 (1.4) | 41.8 (1.3) | 2.32 (1.1) | 17.9 (1.1) |
| ADS::HuffmanWaveletTree OpenMP | 2.34 (1) | 32.5 (0.98) | 2.46 (1.2) | 16.6 (1) |
| ADS::HuffmanWaveletTree TBB | 2.63 (1.2) | 36.5 (1.1) | 2.64 (1.3) | 17.6 (1.1) |
| sdsl::wt_huff_int | 22.7 (10) | 149 (4.5) | 22.8 (11) | 142 (8.6) |

**parallel lcp t8** (noise A/A at most 1%)

| | dna, n = 1000000 | words, n = 1000000 | dna, n = 4000000 | words, n = 4000000 |
|---|---|---|---|---|
| ADS::lcpArrayPhi pool | 1.94 | 1.56 | 2.04 | 1.66 |
| ADS::lcpArrayPhi FastFlow | 1.84 (0.95) | 1.47 (0.94) | 1.96 (0.96) | 1.63 (0.98) |
| ADS::lcpArrayPhi OpenMP | 1.54 (0.79) | 1.29 (0.83) | 1.66 (0.81) | 1.41 (0.85) |
| ADS::lcpArrayPhi TBB | 1.56 (0.8) | 1.31 (0.84) | 2.24 (1.1) | 1.93 (1.2) |
| parlay lcp | 2.7 (1.4) | 3.73 (2.4) | 2.6 (1.3) | 2.42 (1.5) |

**parallel suffix array t8** (noise A/A at most 0%)

| | dna, n = 1000000 | words, n = 1000000 | dna, n = 4000000 | words, n = 4000000 |
|---|---|---|---|---|
| ADS::suffixArray pool | 9.1 | 14.7 | 9.32 | 15.9 |
| ADS::suffixArray FastFlow | 9.08 (1) | 14.6 (1) | 9.31 (1) | 15.8 (1) |
| ADS::suffixArray OpenMP | 9.15 (1) | 14.7 (1) | 9.31 (1) | 15.8 (1) |
| ADS::suffixArray TBB | 9.2 (1) | 14.6 (1) | 9.32 (1) | 15.9 (1) |
| ADS::suffixArray doubling OpenMP | 5.31 (0.58) | 5.9 (0.4) | 12.8 (1.4) | 13.4 (0.84) |
| parlay suffix_array | 15.4 (1.7) | 15.4 (1.1) | 20 (2.1) | 17.7 (1.1) |
| libsais_omp | 7.82 (0.86) | 8.14 (0.56) | 6.78 (0.73) | 6.96 (0.44) |

**parallel filter t8** (noise A/A at most 1%)

| | uint64, n = 1000000 | uint64, n = 10000000 |
|---|---|---|
| ADS::filter pool | 0.706 | 0.781 |
| ADS::filter FastFlow | 0.815 (1.2) | 0.877 (1.1) |
| ADS::filter OpenMP | 0.71 (1) | 0.789 (1) |
| ADS::filter TBB | 0.742 (1.1) | 0.798 (1) |
| parlay::filter | 0.55 (0.78) | 0.534 (0.68) |

**parallel histogram t8** (noise A/A at most 2%)

| | 256, n = 1000000 | n, n = 1000000 | 256, n = 10000000 | n, n = 10000000 |
|---|---|---|---|---|
| ADS::histogram pool | 0.563 | 0.982 | 0.507 | 5.74 |
| ADS::histogram FastFlow | 0.595 (1.1) | 1.09 (1.1) | 0.525 (1) | 5.85 (1) |
| ADS::histogram OpenMP | 0.598 (1.1) | 0.989 (1) | 0.553 (1.1) | 5.78 (1) |
| ADS::histogram TBB | 0.588 (1) | 0.998 (1) | 0.698 (1.4) | 6.1 (1.1) |
| parlay::histogram_by_index | 0.901 (1.6) | 1.01 (1) | 0.118 (0.23) | 1.88 (0.33) |

**parallel integerSort t8** (noise A/A at most 2%)

| | pair, n = 1000000 | pair, n = 10000000 |
|---|---|---|
| ADS::integerSort pool | 1.96 | 9.66 |
| ADS::integerSort FastFlow | 2.1 (1.1) | 9.72 (1) |
| ADS::integerSort OpenMP | 2.86 (1.5) | 10.1 (1) |
| ADS::integerSort TBB | 2.01 (1) | 9.67 (1) |
| parlay::stable_integer_sort | 2.31 (1.2) | 4.27 (0.44) |

**parallel radixSortBy t8** (noise A/A at most 1%)

| | pair, n = 1000000 | pair, n = 10000000 |
|---|---|---|
| ADS::radixSortBy pool | 1.99 | 10.4 |
| parlay::stable_integer_sort | 3.42 (1.7) | 4.28 (0.41) |
| ADS::radixSortBy FastFlow | 2.14 (1.1) | 10.1 (0.97) |
| ADS::radixSortBy OpenMP | 3 (1.5) | 10.6 (1) |
| ADS::radixSortBy TBB | 2.06 (1) | 11.5 (1.1) |
| ADS::radixSortBy (sequential) | 7.08 (3.6) | 15.2 (1.5) |

**parallel radixSortSoA t8** (noise A/A at most 0%)

| | pair, n = 1000000 | pair, n = 10000000 |
|---|---|---|
| ADS::radixSortSoA pool | 4.03 | 25 |
| ADS::radixSortSoA FastFlow | 4.18 (1) | 24.9 (0.99) |
| ADS::radixSortSoA OpenMP | 5.05 (1.3) | 25.4 (1) |
| ADS::radixSortSoA TBB | 4.03 (1) | 25.7 (1) |
| ADS::radixSortSoA (sequential) | 8.11 (2) | 17.9 (0.72) |

**parallel eliasFano t8** (noise A/A at most 1%)

| | build, n = 1000000 | build, n = 10000000 |
|---|---|---|
| ADS::EliasFano pool | 0.601 | 4.08 |
| ADS::EliasFano FastFlow | 0.659 (1.1) | 4.14 (1) |
| ADS::EliasFano OpenMP | 0.802 (1.3) | 4.18 (1) |
| ADS::EliasFano TBB | 0.634 (1.1) | 4.51 (1.1) |
| ADS::EliasFano (sequential) | 3.32 (5.5) | 5 (1.2) |

**parallel groupByKey t8** (noise A/A at most 1%)

| | zipf, n = 1000000 | zipf, n = 10000000 |
|---|---|---|
| ADS::groupByKey pool | 8.47 | 39.3 |
| ADS::groupByKey FastFlow | 14.9 (1.8) | 62.3 (1.6) |
| ADS::groupByKey OpenMP | 11.2 (1.3) | 39.6 (1) |
| ADS::groupByKey TBB | 12.7 (1.5) | 39.9 (1) |
| parlay::group_by_key | 16.4 (1.9) | 5.55 (0.14) |

**parallel randomPermutation t8** (noise A/A at most 5%)

| | size_t, n = 1000000 | size_t, n = 10000000 |
|---|---|---|
| ADS::randomPermutation pool | 1.32 | 6.18 |
| ADS::randomPermutation FastFlow | 1.35 (1) | 6.38 (1) |
| ADS::randomPermutation OpenMP | 2.1 (1.6) | 6.58 (1.1) |
| ADS::randomPermutation TBB | 1.26 (0.95) | 7.15 (1.2) |
| parlay::random_permutation | 1.34 (1) | 2.62 (0.42) |

**parallel tokens t8** (noise A/A at most 1%)

| | words, n = 1000000 | words, n = 10000000 |
|---|---|---|
| ADS::tokens pool | 2.02 | 1.93 |
| ADS::tokens FastFlow | 2.17 (1.1) | 2.17 (1.1) |
| ADS::tokens OpenMP | 2.08 (1) | 2.04 (1.1) |
| ADS::tokens TBB | 2.05 (1) | 1.95 (1) |
| parlay::tokens | 1.63 (0.81) | 1.16 (0.6) |

**parallel hash insert t8** (noise A/A at most 2%)

| | uint64, n = 1000000 | uint64, n = 4000000 |
|---|---|---|
| ADS::ConcurrentFlatTable | 4.78 | 8.82 |
| ADS::ConcurrentFlatTable (keys only) | 2.85 (0.6) | 5.48 (0.62) |
| ADS::ConcurrentFlatTable (Inserter) | 4.15 (0.87) | 6.85 (0.78) |
| ADS::ConcurrentFlatTable (keys only, Inserter) | 1.97 (0.41) | 3.57 (0.4) |
| ADS::ConcurrentCuckooTable | 6.1 (1.3) | 7.5 (0.85) |
| tbb::concurrent_hash_map | 26.7 (5.6) | 33.8 (3.8) |
| tbb::concurrent_unordered_map | 62.4 (13) | 88.6 (10) |
| libcuckoo::cuckoohash_map | 11.1 (2.3) | 20.4 (2.3) |
| boost::concurrent_flat_map | 25.3 (5.3) | 24.8 (2.8) |
| parlay::hashtable (keys only) | 3.35 (0.7) | 4.36 (0.49) |
| growt uaGrow | 3.94 (0.82) | 5.99 (0.68) |
| growt usGrow | 5.06 (1.1) | 7.07 (0.8) |

**parallel hash find t8** (noise A/A at most 1%)

| | uint64, n = 1000000 | uint64, n = 4000000 |
|---|---|---|
| ADS::ConcurrentFlatTable | 3.95 | 7.74 |
| ADS::ConcurrentFlatTable (keys only) | 3.65 (0.92) | 8.1 (1) |
| ADS::ConcurrentFlatTable (Inserter) | 3.94 (1) | 7.75 (1) |
| ADS::ConcurrentFlatTable (keys only, Inserter) | 3.66 (0.93) | 8.11 (1) |
| ADS::ConcurrentCuckooTable | 2.78 (0.7) | 4.85 (0.63) |
| tbb::concurrent_hash_map | 6 (1.5) | 9.84 (1.3) |
| tbb::concurrent_unordered_map | 7.77 (2) | 13.8 (1.8) |
| libcuckoo::cuckoohash_map | 4.23 (1.1) | 8.05 (1) |
| boost::concurrent_flat_map | 2.95 (0.75) | 4.79 (0.62) |
| parlay::hashtable (keys only) | 1.46 (0.37) | 2.41 (0.31) |
| growt uaGrow | 2.47 (0.63) | -1 (-0.13) |
| growt usGrow | 2.69 (0.68) | 5.08 (0.66) |

**parallel hash find absent t8** (noise A/A at most 1%)

| | uint64, n = 1000000 | uint64, n = 4000000 |
|---|---|---|
| ADS::ConcurrentFlatTable | 3.82 | 7.31 |
| ADS::ConcurrentFlatTable (keys only) | 3.46 (0.91) | 8.2 (1.1) |
| ADS::ConcurrentFlatTable (Inserter) | 3.78 (0.99) | 7.31 (1) |
| ADS::ConcurrentFlatTable (keys only, Inserter) | 3.48 (0.91) | 8.18 (1.1) |
| ADS::ConcurrentCuckooTable | 0.955 (0.25) | 1.32 (0.18) |
| tbb::concurrent_hash_map | 5.48 (1.4) | 9.14 (1.3) |
| tbb::concurrent_unordered_map | 8.95 (2.3) | 16 (2.2) |
| libcuckoo::cuckoohash_map | 3.63 (0.95) | 7.23 (0.99) |
| boost::concurrent_flat_map | 0.909 (0.24) | 1.16 (0.16) |
| parlay::hashtable (keys only) | 2.3 (0.6) | 3.78 (0.52) |
| growt uaGrow | 3.56 (0.93) | 7.06 (0.97) |
| growt usGrow | 3.82 (1) | 7.64 (1) |

**parallel hash insert grow t8** (noise A/A at most 1%)

| | uint64, n = 1000000 | uint64, n = 4000000 |
|---|---|---|
| ADS::ConcurrentFlatTable | 27.1 | 37.6 |
| ADS::ConcurrentFlatTable (keys only) | 9.89 (0.36) | 18.8 (0.5) |
| ADS::ConcurrentFlatTable (Inserter) | 28 (1) | 36.5 (0.97) |
| ADS::ConcurrentFlatTable (keys only, Inserter) | 8.38 (0.31) | 17.2 (0.46) |
| ADS::ConcurrentCuckooTable | 15.7 (0.58) | 16.4 (0.44) |
| tbb::concurrent_hash_map | 31.6 (1.2) | 54.9 (1.5) |
| tbb::concurrent_unordered_map | 51.4 (1.9) | 77.7 (2.1) |
| libcuckoo::cuckoohash_map | 37.8 (1.4) | 46.5 (1.2) |
| boost::concurrent_flat_map | 53.6 (2) | 63.9 (1.7) |
| growt uaGrow | 10.8 (0.4) | 13.9 (0.37) |
| growt usGrow | 11.3 (0.42) | 14.1 (0.37) |

**parallel hash find-or-insert t8** (noise A/A at most 5%)

| | uint64, n = 1000000 | uint64, n = 4000000 |
|---|---|---|
| ADS::ConcurrentFlatTable | 4.18 | 7.65 |
| ADS::ConcurrentFlatTable (keys only) | 2.71 (0.65) | 4.91 (0.64) |
| ADS::ConcurrentFlatTable (Inserter) | 3.98 (0.95) | 6.98 (0.91) |
| ADS::ConcurrentFlatTable (keys only, Inserter) | 2.11 (0.5) | 3.7 (0.48) |
| ADS::ConcurrentCuckooTable | 6.59 (1.6) | 9.58 (1.3) |
| tbb::concurrent_hash_map | 26.3 (6.3) | 30.6 (4) |
| tbb::concurrent_unordered_map | 38.9 (9.3) | 53.9 (7) |
| libcuckoo::cuckoohash_map | 8.6 (2.1) | 16.5 (2.2) |
| boost::concurrent_flat_map | 13.5 (3.2) | 14.5 (1.9) |
| parlay::hashtable (keys only) | 2.66 (0.64) | 3.42 (0.45) |
| growt uaGrow | 4.04 (0.97) | 6.58 (0.86) |
| growt usGrow | 4.43 (1.1) | 6.85 (0.9) |

**parallel hash mixed 90/10 t8** (noise A/A at most 1%)

| | uint64, n = 1000000 | uint64, n = 4000000 |
|---|---|---|
| ADS::ConcurrentFlatTable | 3.98 | 7.05 |
| ADS::ConcurrentFlatTable (keys only) | 3.86 (0.97) | 7.76 (1.1) |
| ADS::ConcurrentFlatTable (Inserter) | 4.09 (1) | 7.33 (1) |
| ADS::ConcurrentFlatTable (keys only, Inserter) | 3.84 (0.96) | 7.56 (1.1) |
| ADS::ConcurrentCuckooTable | 2.94 (0.74) | 4.35 (0.62) |
| tbb::concurrent_hash_map | 12.1 (3) | 15.8 (2.2) |
| tbb::concurrent_unordered_map | 16.4 (4.1) | 27.1 (3.8) |
| libcuckoo::cuckoohash_map | 5.4 (1.4) | 9.34 (1.3) |
| boost::concurrent_flat_map | 3.69 (0.93) | 4.55 (0.65) |
| parlay::hashtable (keys only) | 2.25 (0.57) | 2.97 (0.42) |
| growt uaGrow | 3.37 (0.85) | 5.24 (0.74) |
| growt usGrow | 3.66 (0.92) | 5.8 (0.82) |

**parallel closed find-or-insert t8** (noise A/A at most 0%)

| | state32, n = 1000000 | state32, n = 4000000 |
|---|---|---|
| ADS::ConcurrentFlatTable | 12.8 | 17.3 |
| ADS::ConcurrentCuckooTable | 18.3 (1.4) | 22.1 (1.3) |
| tbb::concurrent_hash_map | 34.2 (2.7) | 47.2 (2.7) |
| libcuckoo::cuckoohash_map | 24.2 (1.9) | 30.1 (1.7) |
| growt uaGrow | 22.8 (1.8) | 34.1 (2) |

**parallel closed find t8** (noise A/A at most 0%)

| | state32, n = 1000000 | state32, n = 4000000 |
|---|---|---|
| ADS::ConcurrentFlatTable | 16 | 19.9 |
| ADS::ConcurrentCuckooTable | 9.34 (0.58) | 11.6 (0.58) |
| tbb::concurrent_hash_map | 10.4 (0.65) | 14.2 (0.71) |
| libcuckoo::cuckoohash_map | 7.89 (0.49) | 11.1 (0.56) |
| growt uaGrow | 6.1 (0.38) | 8.88 (0.45) |

**parallel omap load t8** (noise A/A at most 0%)

| | uint64, n = 1000000 | uint64, n = 4000000 |
|---|---|---|
| ADS::ConcurrentBTreeMap | 35.8 | 48.1 |
| tbb::concurrent_map | 67.1 (1.9) | 118 (2.4) |
| BTreeOLC (Leis et al.) | 27.1 (0.76) | 35.1 (0.73) |

**parallel omap read-heavy 95/5 t8** (noise A/A at most 0%)

| | uint64, n = 1000000 | uint64, n = 4000000 |
|---|---|---|
| ADS::ConcurrentBTreeMap | 21.4 | 36.5 |
| tbb::concurrent_map | 59.5 (2.8) | 106 (2.9) |
| BTreeOLC (Leis et al.) | 18.7 (0.88) | 27.2 (0.74) |

**parallel omap update-heavy 50/50 t8** (noise A/A at most 0%)

| | uint64, n = 1000000 | uint64, n = 4000000 |
|---|---|---|
| ADS::ConcurrentBTreeMap | 22.4 | 36.4 |
| tbb::concurrent_map | 67.8 (3) | 127 (3.5) |
| BTreeOLC (Leis et al.) | 20.1 (0.9) | 28.9 (0.79) |

**parallel omap churn 50/50 t8** (noise A/A at most 0%)

| | uint64, n = 1000000 | uint64, n = 4000000 |
|---|---|---|
| ADS::ConcurrentBTreeMap | 34.9 | 66.1 |

**parallel omap scan 95/5 t8** (noise A/A at most 0%)

| | uint64, n = 1000000 | uint64, n = 4000000 |
|---|---|---|
| ADS::ConcurrentBTreeMap | 36.2 | 65.5 |
| tbb::concurrent_map | 424 (12) | 811 (12) |
| BTreeOLC (Leis et al.) | 25.2 (0.69) | 48.2 (0.74) |

**parallel pq fill-drain t8** (noise A/A at most 0%)

| | uint64, n = 1000000 | uint64, n = 4000000 |
|---|---|---|
| ADS::MultiQueue | 23 | 28.8 |
| ADS::MultiQueue s=1 | 39 (1.7) | 44.1 (1.5) |
| ADS::MultiQueue c=4 s=64 | 16.2 (0.71) | 22.1 (0.76) |
| ADS::MultiQueue exact | 477 (21) | 528 (18) |
| tbb::concurrent_priority_queue | 328 (14) | 377 (13) |
| multiqueue (Williams et al.) | 25.7 (1.1) | 32.7 (1.1) |
| multiqueue (Williams et al.) s=1 | 48.2 (2.1) | 53.4 (1.9) |
| k-LSM k=256 | 90.3 (3.9) | 111 (3.8) |
| k-LSM k=4096 | 79.9 (3.5) | 101 (3.5) |

**parallel pq hold t8** (noise A/A at most 0%)

| | uint64, n = 1000000 | uint64, n = 4000000 |
|---|---|---|
| ADS::MultiQueue | 11.2 | 12.5 |
| ADS::MultiQueue s=1 | 30.6 (2.7) | 30.6 (2.5) |
| ADS::MultiQueue c=4 s=64 | 4.35 (0.39) | 4.76 (0.38) |
| ADS::MultiQueue exact | 317 (28) | 352 (28) |
| tbb::concurrent_priority_queue | 152 (14) | 168 (14) |
| multiqueue (Williams et al.) | 10.9 (0.97) | 11.7 (0.93) |
| multiqueue (Williams et al.) s=1 | 37.6 (3.4) | 34.2 (2.7) |
| k-LSM k=256 | 8.58 (0.76) | 9.69 (0.78) |
| k-LSM k=4096 | 8.98 (0.8) | 9.7 (0.78) |

**parallel pq rank error mean t8** (noise A/A at most 1%)

| | uint64, n = 1000000 |
|---|---|
| ADS::MultiQueue | 7.45 |
| ADS::MultiQueue s=1 | 11.4 (1.5) |
| ADS::MultiQueue c=4 s=64 | 12.2 (1.6) |
| ADS::MultiQueue exact | 0 (0) |
| multiqueue (Williams et al.) | 7.27 (0.98) |
| multiqueue (Williams et al.) s=1 | 11 (1.5) |
| k-LSM k=256 | 26.9 (3.6) |
| k-LSM k=4096 | 31.6 (4.2) |

**parallel pq rank error max t8** (noise A/A at most 28%)

| | uint64, n = 1000000 |
|---|---|
| ADS::MultiQueue | 349 |
| ADS::MultiQueue s=1 | 880 (2.5) |
| ADS::MultiQueue c=4 s=64 | 302 (0.87) |
| ADS::MultiQueue exact | 1 (0.0029) |
| multiqueue (Williams et al.) | 306 (0.88) |
| multiqueue (Williams et al.) s=1 | 788 (2.3) |
| k-LSM k=256 | 68 (0.19) |
| k-LSM k=4096 | 93 (0.27) |

**parallel bnb w0 t8** (noise A/A at most 10%)

| | uint64, n = 262143 | uint64, n = 2097151 |
|---|---|---|
| ADS::StealingFrontier | 9.97 | 11.2 |
| ADS::MultiQueue | 19.1 (1.9) | 20.9 (1.9) |
| tbb::concurrent_priority_queue | 267 (27) | 293 (26) |
| ADS::StealingFrontier spin | 16.3 (1.6) | 11 (0.98) |
| ADS::StealingFrontier bounds | 19.9 (2) | 19.3 (1.7) |
| std::priority_queue locked, half stolen | 14.4 (1.4) | 10 (0.9) |

**parallel bnb w256 t8** (noise A/A at most 0%)

| | uint64, n = 262143 | uint64, n = 2097151 |
|---|---|---|
| ADS::StealingFrontier | 121 | 123 |
| ADS::MultiQueue | 127 (1) | 130 (1.1) |
| tbb::concurrent_priority_queue | 294 (2.4) | 321 (2.6) |
| ADS::StealingFrontier spin | 121 (1) | 123 (1) |
| ADS::StealingFrontier bounds | 130 (1.1) | 134 (1.1) |
| std::priority_queue locked, half stolen | 118 (0.98) | 121 (0.98) |

**parallel bnb-dive w0 t8** (noise A/A at most 0%)

| | uint64, n = 262143 | uint64, n = 2097151 |
|---|---|---|
| ADS::StealingFrontier | 3.99 | 3.85 |
| ADS::MultiQueue | 11.7 (2.9) | 11.8 (3.1) |
| tbb::concurrent_priority_queue | 130 (33) | 131 (34) |
| ADS::StealingFrontier spin | 4.01 (1) | 3.84 (1) |
| ADS::StealingFrontier bounds | 8.56 (2.1) | 8.23 (2.1) |
| std::priority_queue locked, half stolen | 4.87 (1.2) | 3.59 (0.93) |

**parallel bnb-dive w256 t8** (noise A/A at most 0%)

| | uint64, n = 262143 | uint64, n = 2097151 |
|---|---|---|
| ADS::StealingFrontier | 117 | 117 |
| ADS::MultiQueue | 119 (1) | 119 (1) |
| tbb::concurrent_priority_queue | 195 (1.7) | 196 (1.7) |
| ADS::StealingFrontier spin | 117 (1) | 117 (1) |
| ADS::StealingFrontier bounds | 122 (1) | 122 (1) |
| std::priority_queue locked, half stolen | 114 (0.97) | 114 (0.97) |

**joins union t8** (no A/A run: the noise is that of the other tables)

| | m=1000000, n = 1000000 | m=10000, n = 1000000 |
|---|---|---|
| std::map | 79.2 | 4.4 |
| A/A | 79.3 (1) | 4.42 (1) |
| AVLTree | 38.3 (0.48) | 6.27 (1.4) |
| AVLTree pool | 6.55 (0.083) | 0.79 (0.18) |
| RedBlackTree | 42.8 (0.54) | 7.47 (1.7) |
| RedBlackTree pool | 7.2 (0.091) | 0.965 (0.22) |
| Treap | 42.9 (0.54) | 7.22 (1.6) |
| Treap pool | 6.97 (0.088) | 0.95 (0.22) |
| JoinAVLTree | 36 (0.45) | 6 (1.4) |
| JoinAVLTree pool | 6.21 (0.078) | 0.736 (0.17) |
| JoinRedBlackTree | 43 (0.54) | 7.62 (1.7) |
| JoinRedBlackTree pool | 6.82 (0.086) | 0.951 (0.22) |
| WeightBalancedTree | 33 (0.42) | 6.33 (1.4) |
| WeightBalancedTree pool | 6.11 (0.077) | 0.802 (0.18) |
| JoinTreap | 42 (0.53) | 7.07 (1.6) |
| JoinTreap pool | 6.8 (0.086) | 0.912 (0.21) |
| PackedMemoryArray | 6.59 (0.083) | 1.08 (0.25) |
| PackedMemoryArray pool | 2.17 (0.027) | 0.192 (0.044) |
| CompressedPackedMemoryArray | 13.5 (0.17) | 4.27 (0.97) |
| CompressedPackedMemoryArray pool | 2.89 (0.037) | 0.59 (0.13) |
| CPMA authors spmae | 2.1 (0.027) | 0.37 (0.084) |
| CPMA authors scpmae | 2.4 (0.03) | 0.621 (0.14) |
| PAM AVL | 9.04 (0.11) | 1.23 (0.28) |
| PAM RB | 9.41 (0.12) | 1.55 (0.35) |
| PAM WB | 7.97 (0.1) | 1.19 (0.27) |
| PAM treap | 10.5 (0.13) | 1.52 (0.35) |

**joins intersection t8** (no A/A run: the noise is that of the other tables)

| | m=1000000, n = 1000000 | m=10000, n = 1000000 |
|---|---|---|
| std::map | 100 | 26.4 |
| A/A | 100 (1) | 26.2 (0.99) |
| AVLTree | 45.1 (0.45) | 31.5 (1.2) |
| AVLTree pool | 15.6 (0.16) | 22.2 (0.84) |
| RedBlackTree | 54.5 (0.54) | 38.6 (1.5) |
| RedBlackTree pool | 18 (0.18) | 22.7 (0.86) |
| Treap | 48.2 (0.48) | 34 (1.3) |
| Treap pool | 16.4 (0.16) | 21.9 (0.83) |
| JoinAVLTree | 41.8 (0.42) | 24.1 (0.91) |
| JoinAVLTree pool | 14.6 (0.15) | 22.1 (0.84) |
| JoinRedBlackTree | 47.5 (0.47) | 25.3 (0.96) |
| JoinRedBlackTree pool | 15.1 (0.15) | 22.1 (0.84) |
| WeightBalancedTree | 39.3 (0.39) | 24.4 (0.93) |
| WeightBalancedTree pool | 14.6 (0.15) | 22.3 (0.85) |
| JoinTreap | 46.1 (0.46) | 26.9 (1) |
| JoinTreap pool | 15.6 (0.16) | 21.7 (0.82) |
| PAM AVL | 13.3 (0.13) | 10.1 (0.38) |
| PAM RB | 13.9 (0.14) | 10 (0.38) |
| PAM WB | 12.6 (0.13) | 9.61 (0.36) |
| PAM treap | 14.5 (0.14) | 10.6 (0.4) |

**joins difference t8** (no A/A run: the noise is that of the other tables)

| | m=1000000, n = 1000000 | m=10000, n = 1000000 |
|---|---|---|
| std::map | 81.6 | 5.67 |
| A/A | 81.5 (1) | 5.67 (1) |
| AVLTree | 44.8 (0.55) | 7.12 (1.3) |
| AVLTree pool | 14.1 (0.17) | 0.919 (0.16) |
| RedBlackTree | 56.1 (0.69) | 8.91 (1.6) |
| RedBlackTree pool | 18.6 (0.23) | 1.15 (0.2) |
| Treap | 48.4 (0.59) | 7.8 (1.4) |
| Treap pool | 15.2 (0.19) | 1.03 (0.18) |
| JoinAVLTree | 42.2 (0.52) | 6.72 (1.2) |
| JoinAVLTree pool | 14.1 (0.17) | 0.87 (0.15) |
| JoinRedBlackTree | 48.9 (0.6) | 8.78 (1.5) |
| JoinRedBlackTree pool | 13.6 (0.17) | 1.11 (0.2) |
| WeightBalancedTree | 40.5 (0.5) | 7.06 (1.2) |
| WeightBalancedTree pool | 14.3 (0.18) | 0.945 (0.17) |
| JoinTreap | 47.1 (0.58) | 7.57 (1.3) |
| JoinTreap pool | 15 (0.18) | 1 (0.18) |
| PackedMemoryArray | 3.85 (0.047) | 1.19 (0.21) |
| PackedMemoryArray pool | 1.05 (0.013) | 0.256 (0.045) |
| CompressedPackedMemoryArray | 8.22 (0.1) | 4.25 (0.75) |
| CompressedPackedMemoryArray pool | 1.57 (0.019) | 0.628 (0.11) |
| CPMA authors spmae | 0.898 (0.011) | 0.25 (0.044) |
| CPMA authors scpmae | 1.16 (0.014) | 0.695 (0.12) |
| PAM AVL | 12.5 (0.15) | 1.11 (0.2) |
| PAM RB | 13.3 (0.16) | 1.15 (0.2) |
| PAM WB | 11.9 (0.15) | 1.01 (0.18) |
| PAM treap | 13.6 (0.17) | 1.48 (0.26) |

**joins multi-insert t8** (no A/A run: the noise is that of the other tables)

| | m=1000000, n = 1000000 | m=10000, n = 1000000 |
|---|---|---|
| std::map | 187 | 540 |
| A/A | 186 (1) | 539 (1) |
| AVLTree | 103 (0.55) | 483 (0.89) |
| AVLTree pool | 25.7 (0.14) | 76 (0.14) |
| RedBlackTree | 116 (0.62) | 624 (1.2) |
| RedBlackTree pool | 28.1 (0.15) | 94.4 (0.17) |
| Treap | 124 (0.66) | 669 (1.2) |
| Treap pool | 27.1 (0.14) | 101 (0.19) |
| JoinAVLTree | 99.8 (0.53) | 468 (0.87) |
| JoinAVLTree pool | 25.2 (0.13) | 73.2 (0.14) |
| JoinRedBlackTree | 107 (0.57) | 508 (0.94) |
| JoinRedBlackTree pool | 25.6 (0.14) | 77.5 (0.14) |
| WeightBalancedTree | 99.8 (0.53) | 528 (0.98) |
| WeightBalancedTree pool | 25 (0.13) | 81.6 (0.15) |
| JoinTreap | 114 (0.61) | 658 (1.2) |
| JoinTreap pool | 26.2 (0.14) | 99.2 (0.18) |
| PackedMemoryArray | 13.2 (0.07) | 111 (0.21) |
| PackedMemoryArray pool | 4.32 (0.023) | 19.3 (0.036) |
| CompressedPackedMemoryArray | 26.9 (0.14) | 429 (0.79) |
| CompressedPackedMemoryArray pool | 5.74 (0.031) | 59.5 (0.11) |
| CPMA authors spmae | 4 (0.021) | 37.8 (0.07) |
| CPMA authors scpmae | 4.63 (0.025) | 58.5 (0.11) |
| PAM AVL | 17.9 (0.095) | 91.8 (0.17) |
| PAM RB | 18.5 (0.099) | 91 (0.17) |
| PAM WB | 16.5 (0.088) | 82.4 (0.15) |
| PAM treap | 20.5 (0.11) | 134 (0.25) |

**joins build t8** (no A/A run: the noise is that of the other tables)

| | m=1000000, n = 1000000 | m=10000, n = 1000000 |
|---|---|---|
| std::map | 166 | 92.3 |
| A/A | 161 (0.97) | 91.7 (0.99) |
| AVLTree | 33.1 (0.2) | 33.1 (0.36) |
| AVLTree pool | 14.4 (0.087) | 14.5 (0.16) |
| RedBlackTree | 31.4 (0.19) | 31.2 (0.34) |
| RedBlackTree pool | 14.6 (0.087) | 11.7 (0.13) |
| Treap | 38.2 (0.23) | 39.1 (0.42) |
| Treap pool | 14.3 (0.086) | 14.3 (0.15) |
| JoinAVLTree | 44.2 (0.27) | 44 (0.48) |
| JoinAVLTree pool | 21.5 (0.13) | 21.5 (0.23) |
| JoinRedBlackTree | 46 (0.28) | 45.3 (0.49) |
| JoinRedBlackTree pool | 21.8 (0.13) | 22 (0.24) |
| WeightBalancedTree | 43.1 (0.26) | 42.9 (0.46) |
| WeightBalancedTree pool | 20.8 (0.13) | 20.9 (0.23) |
| JoinTreap | 44.7 (0.27) | 44.9 (0.49) |
| JoinTreap pool | 18.6 (0.11) | 18.4 (0.2) |
| PackedMemoryArray | 1.67 (0.01) | 1.68 (0.018) |
| PackedMemoryArray pool | 1.56 (0.0094) | 1.52 (0.016) |
| CompressedPackedMemoryArray | 9.74 (0.059) | 9.73 (0.11) |
| CompressedPackedMemoryArray pool | 2.9 (0.017) | 2.86 (0.031) |
| CPMA authors spmae | 3.93 (0.024) | 5.24 (0.057) |
| CPMA authors scpmae | 5.88 (0.035) | 7.58 (0.082) |
| PAM AVL | 12.8 (0.077) | 12.8 (0.14) |
| PAM RB | 12.8 (0.077) | 12.8 (0.14) |
| PAM WB | 11.7 (0.071) | 11.7 (0.13) |
| PAM treap | 14.5 (0.087) | 14.4 (0.16) |

**joins aug-union t8** (no A/A run: the noise is that of the other tables)

| | m=1000000, n = 1000000 | m=10000, n = 1000000 |
|---|---|---|
| JoinAVLTree aug | 33.9 | 5.97 |
| JoinAVLTree aug pool | 6.2 (0.18) | 0.764 (0.13) |
| JoinRedBlackTree aug | 42.8 (1.3) | 7.56 (1.3) |
| JoinRedBlackTree aug pool | 6.78 (0.2) | 0.993 (0.17) |
| WeightBalancedTree aug | 31.7 (0.94) | 6.31 (1.1) |
| WeightBalancedTree aug pool | 6.06 (0.18) | 0.832 (0.14) |
| JoinTreap aug | 40.8 (1.2) | 6.88 (1.2) |
| JoinTreap aug pool | 6.75 (0.2) | 0.921 (0.15) |
| PAM AVL aug | 9.57 (0.28) | 1.31 (0.22) |
| PAM RB aug | 10.6 (0.31) | 1.81 (0.3) |
| PAM WB aug | 9.33 (0.28) | 1.43 (0.24) |
| PAM treap aug | 11.5 (0.34) | 1.62 (0.27) |

**joins aug-range t8** (no A/A run: the noise is that of the other tables)

| | m=1000000, n = 1000000 | m=10000, n = 1000000 |
|---|---|---|
| JoinAVLTree aug | 535 | 948 |
| JoinAVLTree aug pool | 72 (0.13) | 159 (0.17) |
| JoinRedBlackTree aug | 518 (0.97) | 963 (1) |
| JoinRedBlackTree aug pool | 69.8 (0.13) | 160 (0.17) |
| WeightBalancedTree aug | 593 (1.1) | 956 (1) |
| WeightBalancedTree aug pool | 71.4 (0.13) | 159 (0.17) |
| JoinTreap aug | 665 (1.2) | 1.18e+03 (1.2) |
| JoinTreap aug pool | 88.9 (0.17) | 203 (0.21) |
| PAM AVL aug | 82.4 (0.15) | 121 (0.13) |
| PAM RB aug | 81.4 (0.15) | 119 (0.13) |
| PAM WB aug | 77.4 (0.14) | 110 (0.12) |
| PAM treap aug | 104 (0.19) | 164 (0.17) |

**greedy kruskal t8** (noise A/A at most 6%)

| | gnm8, n = 1000000 | gnm8, n = 10000000 |
|---|---|---|
| ADS pool | 46.9 | 62.9 |
| ADS pool filter | 20.3 (0.43) | 28.8 (0.46) |
| parlay | 19.8 (0.42) | 26.4 (0.42) |
| parlay filter | 13.6 (0.29) | 19.5 (0.31) |

**greedy forest t8** (noise A/A at most 0%)

| | gnm8, n = 1000000 | gnm8, n = 10000000 |
|---|---|---|
| ADS pool | 12.4 | 17.3 |
| parlay | 1.63 (0.13) | 3.69 (0.21) |

**greedy mis t8** (noise A/A at most 0%)

| | gnm8, n = 1000000 | gnm8, n = 10000000 |
|---|---|---|
| ADS pool | 0.487 | 0.835 |
| parlay | 0.468 (0.96) | 0.528 (0.63) |

**greedy matching t8** (noise A/A at most 0%)

| | gnm8, n = 1000000 | gnm8, n = 10000000 |
|---|---|---|
| ADS pool | 3.08 | 5.81 |
| parlay | 2.41 (0.78) | 3.89 (0.67) |

**runtime t8** (no A/A run: the noise is that of the other tables)

| | all-to-all b1, n = 1000000 | all-to-all b64, n = 1000000 | coalesce, n = 1000000 | round-trip, n = 100000 | tree, n = 1000000 | run, n = 8 | end, n = 8 | full, n = 1000000 | stop, n = 1000000 |
|---|---|---|---|---|---|---|---|---|---|
| pool locked | 46 | 0.973 |  | 259 | 6.08 | 5.9e+03 | 1.26e+04 | 3.32 | 8.06e+03 |
| A/A | 45.8 (0.99) | 0.987 (1) |  | 253 (0.98) | 6.04 (0.99) | 6.54e+03 (1.1) | 1.2e+04 (0.95) | 3.03 (0.91) | 7.36e+03 (0.91) |
| pool locked-std | 45.6 (0.99) | 0.972 (1) |  | 251 (0.97) | 6.28 (1) | 6.16e+03 (1) | 1.29e+04 (1) | 2.54 (0.77) | 8.26e+03 (1) |
| pool inbox | 59.9 (1.3) | 1.44 (1.5) |  | 2.58e+03 (10) | 9.54 (1.6) | 3.97e+03 (0.67) | 6.98e+03 (0.55) | 2.49 (0.75) | 1.03e+04 (1.3) |
| pool lanes | 42 (0.91) | 1.76 (1.8) |  | 1.29e+03 (5) | 5.5 (0.9) | 4.02e+03 (0.68) | 7.4e+03 (0.59) | 4.09 (1.2) | 9.77e+03 (1.2) |
| pool mesh | 10.2 (0.22) | 0.38 (0.39) |  | 295 (1.1) | 6.03 (0.99) | 4.45e+03 (0.75) | 6.74e+03 (0.53) | 2.33 (0.7) | 7.75e+03 (0.96) |
| pool mesh-c64 |  |  |  |  |  |  |  | 4.05 (1.2) |  |
| pool mesh coalesce |  |  | 2.97 |  |  |  |  |  |  |
| pool mesh coalesce-std |  |  | 4.96 |  |  |  |  |  |  |
| pool ff-mesh | 13.2 (0.29) | 0.892 (0.92) |  |  |  |  |  |  |  |
| omp locked | 47.4 (1) | 0.632 (0.65) |  | 260 (1) | 2.24 (0.37) | 910 (0.15) | 1.45e+03 (0.11) | 1.48 (0.45) | 8.98e+03 (1.1) |
| omp locked-std | 45.6 (0.99) | 0.974 (1) |  | 265 (1) | 2.88 (0.47) | 1.07e+03 (0.18) | 1.54e+03 (0.12) | 1.69 (0.51) | 7.39e+03 (0.92) |
| omp inbox | 58.5 (1.3) | 1.41 (1.4) |  | 2.59e+03 (10) | 3.71 (0.61) | 910 (0.15) | 1.58e+03 (0.13) | 2.69 (0.81) | 8.66e+03 (1.1) |
| omp lanes | 41.5 (0.9) | 1.74 (1.8) |  | 1.21e+03 (4.7) | 5.54 (0.91) | 890 (0.15) | 1.62e+03 (0.13) | 3.55 (1.1) | 8.26e+03 (1) |
| omp mesh | 10.2 (0.22) | 0.379 (0.39) |  | 208 (0.81) | 2.67 (0.44) | 1e+03 (0.17) | 1.39e+03 (0.11) | 1.61 (0.48) | 5.94e+03 (0.74) |
| omp mesh-c64 |  |  |  |  |  |  |  | 3.21 (0.97) |  |
| omp mesh coalesce |  |  | 2.93 |  |  |  |  |  |  |
| omp mesh coalesce-std |  |  | 5.25 |  |  |  |  |  |  |
| omp ff-mesh | 7.43 (0.16) | 0.808 (0.83) |  |  |  |  |  |  |  |
| tbb locked | 43.3 (0.94) | 0.593 (0.61) |  | 256 (0.99) | 4.57 (0.75) | 1.3e+04 (2.2) | 1.87e+04 (1.5) | 1.37 (0.41) | 1.43e+04 (1.8) |
| tbb locked-std | 45.3 (0.99) | 0.998 (1) |  | 262 (1) | 6.15 (1) | 1.3e+04 (2.2) | 2.04e+04 (1.6) | 2.04 (0.61) | 1.21e+04 (1.5) |
| tbb inbox | 58.2 (1.3) | 1.44 (1.5) |  | 2.61e+03 (10) | 4.19 (0.69) | 1.18e+04 (2) | 1.75e+04 (1.4) | 2.61 (0.79) | 1.65e+04 (2.1) |
| tbb lanes | 40.3 (0.88) | 1.72 (1.8) |  | 1.47e+03 (5.7) | 5.56 (0.91) | 1.25e+04 (2.1) | 1.72e+04 (1.4) | 3.49 (1.1) | 1.52e+04 (1.9) |
| tbb mesh | 9.86 (0.21) | 0.377 (0.39) |  | 208 (0.8) | 4.48 (0.74) | 1.29e+04 (2.2) | 1.94e+04 (1.5) | 1.85 (0.56) | 1.1e+04 (1.4) |
| tbb mesh-c64 |  |  |  |  |  |  |  | 4.29 (1.3) |  |
| tbb mesh coalesce |  |  | 2.86 |  |  |  |  |  |  |
| tbb mesh coalesce-std |  |  | 5.21 |  |  |  |  |  |  |
| tbb ff-mesh | 7.48 (0.16) | 0.817 (0.84) |  |  |  |  |  |  |  |
| ff locked | 36.7 (0.8) | 0.585 (0.6) |  | 253 (0.98) | 4.16 (0.68) | 1.58e+04 (2.7) | 1.59e+04 (1.3) | 1.85 (0.56) | 1.44e+04 (1.8) |
| ff locked-std | 45.9 (1) | 1.01 (1) |  | 258 (1) | 6.88 (1.1) | 1.4e+04 (2.4) | 1.74e+04 (1.4) | 1.84 (0.55) | 1.4e+04 (1.7) |
| ff inbox | 59.5 (1.3) | 1.6 (1.6) |  | 2.6e+03 (10) | 7.4 (1.2) | 1.62e+04 (2.7) | 1.67e+04 (1.3) | 2.86 (0.86) | 1.76e+04 (2.2) |
| ff lanes | 41.8 (0.91) | 1.71 (1.8) |  | 1.31e+03 (5.1) | 4.97 (0.82) | 1.44e+04 (2.4) | 4e+04 (3.2) | 3.24 (0.98) | 1.43e+04 (1.8) |
| ff mesh | 9.61 (0.21) | 0.36 (0.37) |  | 189 (0.73) | 2.58 (0.42) | 1.6e+04 (2.7) | 1.61e+04 (1.3) | 1.57 (0.47) | 1.45e+04 (1.8) |
| ff mesh-c64 |  |  |  |  |  |  |  | 3.03 (0.91) |  |
| ff mesh coalesce |  |  | 2.92 |  |  |  |  |  |  |
| ff mesh coalesce-std |  |  | 5.1 |  |  |  |  |  |  |
| ff ff-mesh | 7.52 (0.16) | 0.87 (0.89) |  |  |  |  |  |  |  |

