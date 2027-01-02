#!/usr/bin/env python3
###############################################################################
#                               summary.py                                    #
#                                                                             #
# Turns one file of results/ written by bench/run.sh, or two written by two   #
# runs on the same machine, into the summary table of results/README.md:      #
# for each structure of ADS and each library it is compared with, the ratio   #
# of the time of the library to that of ADS (above 1 when ADS is faster), as  #
# the median and the range over the cases and the sizes of its benchmark,     #
# each cell the mean of the runs. The noise is the relative difference of the #
# same code measured twice (A/A): of every cell between the two runs, or, of  #
# one run, of its rows "A/A", the first structure of a benchmark run again.   #
#                                                                             #
#   python3 bench/summary.py results/<run>.tsv [results/<run 2>.tsv]          #
#                                                                             #
# With --short, a row per sequential benchmark: its structure of ADS against  #
# the standard library and against the strongest library, the one of the      #
# smallest median. With --crossover, the tables of the benchmarks "resolve"   #
# of bench/reopt.cpp instead: for each problem, kind of change and size, the  #
# time of a round by the size k of the batches, the reoptimization against    #
# the solves from scratch, the outcomes of its queries, and the least k at    #
# which it stops paying.                                                      #
#                                                                             #
# The last column of each comparison is its verdict against the noise band,   #
# the 90th percentile b of the A/A: + when the whole range is above 1 + b     #
# (ADS faster in every cell), - when it is below 1 / (1 + b), = when the      #
# median is within the band, and +- when the range crosses the band, i.e.,    #
# ADS is faster in some cells and slower in others.                           #
###############################################################################

import html
import statistics
import sys

# ( benchmark , structure of ADS , library , its structures [ , case ] ):
# the time of the library in a cell is that of its fastest structure there;
# with a case, only the cells of the cases that begin with it, in a row of
# their own ("<benchmark>: <case>"), for the operations whose ratios move in
# opposite directions; the compact directories (about 3% of the bits, and
# TinyRankSelect, about 1%) are compared with those of the same space, each
# fixed width of the directly addressable codes with the same width, and
# each minimal perfect hash function with those of its method (pilots,
# recursive splitting, levels of fingerprints). The engines of ADS that are
# the book or the fallback of a backend ("ADS::BigInteger own", "ADS::Rational
# own", "ADS::gemm own", lzssParseHashed and lzssDecode) are not paired with
# the libraries they fall back from: the structures of ADS paired with GMP
# and OpenBLAS are the ones built on them
PAIRS = [
    ('sort', 'ADS::sort', 'std', ['std::sort']),
    ('sort', 'ADS::sort', 'Boost', ['boost::pdqsort', 'boost::spreadsort']),
    ('sort', 'ADS::stableSort', 'std', ['std::stable_sort']),
    ('sort', 'ADS::stableSort', 'Boost',
     ['boost::flat_stable_sort', 'boost::spinsort']),
    ('sort', 'ADS::sort', 'IPS4o', ['ips4o', 'ips2ra']),
    ('sort', 'ADS::sort', 'x86-simd-sort', ['x86-simd-sort']),
    ('sort', 'ADS::sort', 'vqsort', ['vqsort']),
    ('sort', 'ADS::sort', 'ska_sort', ['ska_sort']),
    ('sort', 'ADS::sort', 'scandum', ['crumsort', 'fluxsort', 'quadsort']),
    ('sort', 'ADS::stableSort', 'scandum', ['fluxsort', 'quadsort']),
    ('sort record', 'ADS::radixSortBy (key)', 'IPS2Ra', ['ips2ra (key)']),
    ('sort record', 'ADS::radixSortBy (key)', 'ska_sort', ['ska_sort (key)']),
    ('dictionaries', 'ADS::FlatHashTable', 'std', ['std::unordered_map']),
    ('dictionaries', 'ADS::FlatHashTable', 'Boost',
     ['boost::unordered_flat_map']),
    ('dictionaries', 'ADS::RedBlackTree', 'std', ['std::map']),
    ('priority', 'ADS::DaryHeap d=4', 'std', ['std::priority_queue']),
    ('priority', 'ADS::DaryHeap d=4', 'Boost',
     ['boost::heap::d_ary_heap d=4']),
    ('priority', 'ADS::FibonacciHeapPriorityQueue', 'Boost',
     ['boost::heap::fibonacci_heap']),
    ('priority', 'ADS::DaryHeap d=4', 'tlx', ['tlx::DAryHeap d=4']),
    ('priority', 'ADS::SequenceHeap', 'std', ['std::priority_queue']),
    ('priority', 'ADS::SequenceHeap', 'Boost',
     ['boost::heap::d_ary_heap d=4']),
    ('priority', 'ADS::SequenceHeap', 'tlx', ['tlx::DAryHeap d=4']),
    ('priority', 'ADS::MinMaxHeap', 'std', ['std::multiset']),
    ('priority', 'ADS::IntervalHeap', 'std', ['std::multiset']),
    ('priority', 'ADS::PairingHeap', 'Boost',
     ['boost::heap::pairing_heap']),
    ('priority', 'ADS::RadixHeap', 'tlx', ['tlx::RadixHeap']),
    ('priority', 'ADS::RadixHeap', 'radix-heap',
     ['radix_heap::pair_radix_heap']),
    ('priority', 'ADS::DialQueue', 'tlx', ['tlx::RadixHeap']),
    ('priority', 'ADS::DialQueue', 'radix-heap',
     ['radix_heap::pair_radix_heap']),
    ('sequences', 'ADS::ArraySequence', 'std', ['std::vector']),
    ('sequences', 'ADS::ArraySequence', 'Boost',
     ['boost::container::vector', 'boost::container::devector']),
    ('sequences', 'ADS::TieredVector', 'std',
     ['std::vector', 'std::deque']),
    ('sequences', 'ADS::SmallVector', 'Boost',
     ['boost::container::small_vector']),
    ('sequences', 'ADS::ArrayStack', 'std',
     ['std::stack<vector>', 'std::stack<deque>']),
    ('sequences', 'ADS::CursorList', 'std', ['std::forward_list']),
    ('sequences', 'ADS::dutchNationalFlag', 'std', ['std::partition x2']),
    ('sequences', 'ADS::sortKSorted', 'std', ['std::sort']),
    ('sequences', 'ADS::naturalMergeSort', 'std', ['std::list::sort']),
    ('sequences', 'ADS::listSort', 'std', ['std::list::sort']),
    ('sequences', 'ADS::List', 'std', ['std::list']),
    ('sequences', 'ADS::SinglyList', 'std', ['std::forward_list']),
    ('memory', 'ADS::Arena', 'std',
     ['std::pmr::monotonic_buffer_resource', 'new/delete']),
    ('memory', 'ADS::Arena', 'Boost', ['boost::object_pool']),
    ('memory', 'ADS::Arena', 'mimalloc', ['mimalloc']),
    ('memory', 'ADS::Arena', 'jemalloc', ['jemalloc']),
    ('memory', 'ADS::ObjectPool', 'std',
     ['std::pmr::unsynchronized_pool_resource', 'new/delete']),
    ('memory', 'ADS::ObjectPool', 'Boost',
     ['boost::object_pool', 'boost::pool']),
    ('memory', 'ADS::ObjectPool', 'mimalloc', ['mimalloc']),
    ('memory', 'ADS::ObjectPool', 'jemalloc', ['jemalloc']),
    ('memory', 'ADS::SizeClassAllocator', 'std',
     ['new/delete', 'std::pmr::unsynchronized_pool_resource']),
    ('memory', 'ADS::SizeClassAllocator', 'mimalloc', ['mimalloc']),
    ('memory', 'ADS::SizeClassAllocator', 'jemalloc', ['jemalloc']),
    ('allocators', 'ADS::PoolAllocator', 'std',
     ['std::allocator', 'std::pmr::unsynchronized_pool_resource']),
    ('allocators', 'ADS::PoolAllocator', 'Boost',
     ['boost::fast_pool_allocator']),
    ('allocators', 'ADS::PoolAllocator', 'mimalloc', ['mimalloc']),
    ('allocators', 'ADS::PoolAllocator concurrent', 'std',
     ['std::allocator', 'std::pmr::synchronized_pool_resource',
      'std::pmr::unsynchronized_pool_resource']),
    ('allocators', 'ADS::PoolAllocator concurrent', 'Boost',
     ['boost::fast_pool_allocator', 'boost::fast_pool_allocator mutex']),
    ('allocators', 'ADS::PoolAllocator concurrent', 'mimalloc',
     ['mimalloc']),
    ('positions', 'ADS::PositionIndex', 'std', ['std::unordered_map']),
    ('positions', 'ADS::PositionIndex', 'Boost',
     ['boost::unordered_flat_map']),
    ('assembly', 'ADS::assembleCsc', 'std', ['std::map']),
    ('assembly', 'ADS::assembleCsc', 'Eigen', ['Eigen::setFromTriplets']),
    ('assembly', 'ADS::DynamicCsr', 'std', ['std::vector rows']),
    ('fingerprints', 'ADS::rowFingerprint', 'std', ['std::hash']),
    ('fingerprints', 'ADS::rowFingerprint', 'Boost', ['boost::hash_range']),
    ('fingerprints', 'ADS::rowFingerprint quantized', 'std', ['std::hash']),
    ('fingerprints', 'ADS::rowFingerprint quantized', 'Boost',
     ['boost::hash_range']),
    ('fingerprints', 'ADS::sameRow', 'std', ['std::equal']),
    ('bignum', 'ADS::BigInteger', 'Boost',
     ['boost::multiprecision::cpp_int']),
    ('bignum', 'ADS::BigInteger', 'GMP', ['GMP mpz_class']),
    ('bignum', 'ADS::Rational', 'Boost', ['boost::rational<cpp_int>']),
    ('bignum', 'ADS::Rational', 'GMP', ['GMP mpq_class']),
    ('hash functions', 'ADS::FastHash', 'std', ['std::hash']),
    ('hash functions', 'ADS::FastHash', 'Boost', ['boost::hash']),
    ('hash functions', 'ADS::FastHash', 'Abseil', ['absl::Hash']),
    ('hash functions', 'ADS::FastHash', 'unordered_dense', ['ankerl::hash']),
    ('hash functions', 'ADS::FastHash', 'xxHash', ['XXH3']),
    ('hash functions', 'ADS::FastHash', 'wyhash', ['wyhash']),
    ('hash functions', 'ADS::FastHash', 'rapidhash', ['rapidhash']),
    ('hash maps', 'ADS::FlatHashTable', 'std', ['std::unordered_map']),
    ('hash maps', 'ADS::FlatHashTable', 'Boost',
     ['boost::unordered_flat_map', 'boost::unordered_node_map',
      'boost::unordered_map']),
    ('hash maps', 'ADS::FlatHashTable', 'Abseil', ['absl::flat_hash_map']),
    ('hash maps', 'ADS::FlatHashTable', 'unordered_dense',
     ['ankerl::unordered_dense::map']),
    ('hash maps', 'ADS::FlatHashTable', 'robin-map', ['tsl::robin_map']),
    ('hash maps', 'ADS::DenseHashMap', 'std', ['std::unordered_map']),
    ('hash maps', 'ADS::DenseHashMap', 'unordered_dense',
     ['ankerl::unordered_dense::map']),
    ('hash maps', 'ADS::BucketCuckooTable', 'libcuckoo',
     ['libcuckoo::cuckoohash_map']),
    ('filters', 'ADS::BlockedBloomFilter', 'fastfilter',
     ['fastfilter::SimdBlockFilter']),
    ('filters', 'ADS::BinaryFuseFilter 8', 'xor_singleheader',
     ['xorfilter::binary_fuse8']),
    ('filters', 'ADS::BinaryFuseFilter 16', 'xor_singleheader',
     ['xorfilter::binary_fuse16']),
    ('filters', 'ADS::CuckooFilter 8', 'fastfilter',
     ['fastfilter::CuckooFilter 8']),
    ('filters', 'ADS::CuckooFilter 16', 'fastfilter',
     ['fastfilter::CuckooFilter 16']),
    # the prefix filter against the cuckoo filter of the same false
    # positives only: the blocked filter of Bloom answers by one line too,
    # with more false positives at the same bits per key
    ('filters', 'ADS::PrefixFilter', 'fastfilter',
     ['fastfilter::CuckooFilter 8']),
    ('filters', 'ADS::RibbonFilter 8', 'fastfilter',
     ['fastfilter::StandardRibbon 8']),
    ('filters', 'ADS::RibbonFilter 16', 'fastfilter',
     ['fastfilter::StandardRibbon 16']),
    ('perfect hashing', 'ADS::MinimalPerfectHash', 'PTHash', ['PTHash C']),
    ('perfect hashing', 'ADS::MinimalPerfectHash', 'PHOBIC',
     ['PHOBIC R-int']),
    ('perfect hashing', 'ADS::FingerprintPerfectHash g=2', 'BBHash',
     ['BBHash g=2']),
    ('perfect hashing', 'ADS::PtrHash l=3', 'PTHash', ['PTHash C']),
    ('perfect hashing', 'ADS::PtrHash cubic l=3.5', 'PHOBIC',
     ['PHOBIC R-int']),
    ('perfect hashing', 'ADS::ConsensusRecSplit k=512 e=0.03',
     'ConsensusRecSplit', ['ConsensusRecSplit k=512 e=0.03']),
    ('perfect hashing', 'ADS::ConsensusRecSplit k=4096 e=0.01',
     'ConsensusRecSplit', ['ConsensusRecSplit k=4096 e=0.01']),
    # UltraLogLog against the HyperLogLog of DataSketches at the same number
    # of registers and at about the same error, i.e., at twice the registers
    # of the HyperLogLog [see ULL below]
    ('search', 'ADS::StringSearcher', 'std',
     ['std::string_view::find', 'std::search', 'std::boyer_moore_searcher',
      'std::boyer_moore_horspool_searcher']),
    ('search', 'ADS::StringSearcher', 'Boost',
     ['boost::boyer_moore', 'boost::boyer_moore_horspool',
      'boost::knuth_morris_pratt']),
    ('search', 'ADS::StringSearcher', 'libc', ['memmem']),
    ('suffix array', 'ADS::suffixArray', 'libsais', ['libsais']),
    ('suffix array', 'ADS::suffixArray', 'libdivsufsort', ['divsufsort']),
    ('lcp', 'ADS::lcpArrayPhi', 'libsais', ['libsais plcp+lcp']),
    ('edit distance', 'ADS::levenshtein', 'edlib', ['edlib']),
    ('edit distance', 'ADS::levenshtein', 'rapidfuzz', ['rapidfuzz']),
    ('lcs', 'ADS::lcsLength', 'rapidfuzz', ['rapidfuzz']),
    ('approximate search', 'ADS::approximateMatches', 'edlib', ['edlib']),
    ('gcd', 'ADS::binaryGcd', 'std', ['std::gcd']),
    ('gcd', 'ADS::binaryGcd', 'Boost', ['boost::integer::gcd']),
    ('powmod', 'ADS::powMod', 'Boost', ['boost::multiprecision::powm']),
    ('powmod', 'ADS::powMod', 'GMP', ['GMP mpz_powm']),
    ('powmod', 'ADS::powMod', 'hurchalla', ['hurchalla MontgomeryForm']),
    ('isprime', 'ADS::isPrime', 'Boost',
     ['boost::multiprecision::miller_rabin_test']),
    ('isprime', 'ADS::isPrime', 'GMP', ['GMP mpz_probab_prime_p']),
    ('isprime', 'ADS::isPrime', 'hurchalla', ['hurchalla::is_prime']),
    ('factorize', 'ADS::factorize', 'hurchalla', ['hurchalla::factorize']),
    ('generators', 'ADS::Xoshiro256', 'std',
     ['std::mt19937_64', 'std::minstd_rand']),
    ('generators', 'ADS::Xoshiro256', 'Boost',
     ['boost::random::mt19937_64', 'boost::random::taus88']),
    ('generators', 'ADS::Xoshiro256', 'PCG', ['pcg64', 'pcg32']),
    ('generators', 'ADS::WyRand', 'PCG', ['pcg64', 'pcg32']),
    ('generators', 'ADS::Xoshiro256StarStar', 'PCG', ['pcg64', 'pcg32']),
    ('discrete', 'ADS::AliasTable', 'std', ['std::discrete_distribution']),
    ('discrete', 'ADS::AliasTable', 'Boost',
     ['boost::random::discrete_distribution']),
    ('bounded', 'ADS::uniformBelow', 'std',
     ['std::uniform_int_distribution']),
    ('bounded', 'ADS::uniformBelow', 'Boost',
     ['boost::random::uniform_int_distribution']),
    ('shuffle', 'ADS::shuffleFast', 'std',
     ['std::shuffle', 'std::shuffle mt19937_64']),
    ('sampling', 'ADS::reservoirSampleL', 'std',
     ['std::sample forward', 'std::sample input']),
    ('sampling', 'ADS::reservoirSampleL input', 'std',
     ['std::sample input']),
    ('queue', 'ADS::RingDeque', 'std', ['std::deque']),
    ('queue', 'ADS::RingDeque', 'Boost',
     ['boost::circular_buffer', 'boost::container::devector']),
    ('deque', 'ADS::RingDeque', 'std', ['std::deque']),
    ('deque', 'ADS::RingDeque', 'Boost',
     ['boost::circular_buffer', 'boost::container::devector']),
    ('stack', 'ADS::RingDeque', 'std', ['std::vector', 'std::deque']),
    ('stack', 'ADS::RingDeque', 'Boost', ['boost::container::devector']),
    ('stack', 'ADS::ArrayStack', 'std', ['std::vector', 'std::deque']),
    ('spsc', 'ADS::SPSCQueue', 'Boost', ['boost::lockfree::spsc_queue']),
    ('spsc', 'ADS::SPSCQueue', 'rigtorp', ['rigtorp::SPSCQueue']),
    ('spsc', 'ADS::SPSCQueue', 'moodycamel',
     ['moodycamel::ReaderWriterQueue']),
    ('spsc', 'ADS::SPSCQueue', 'folly', ['folly::ProducerConsumerQueue']),
    ('mpsc', 'ADS::MPSCInbox', 'Boost', ['boost::lockfree::queue']),
    ('mpsc', 'ADS::MPSCInbox', 'moodycamel',
     ['moodycamel::ConcurrentQueue']),
    ('mpsc', 'ADS::MPSCQueue', 'Boost', ['boost::lockfree::queue']),
    ('mpsc', 'ADS::MPSCQueue', 'moodycamel',
     ['moodycamel::ConcurrentQueue',
      'moodycamel::ConcurrentQueue tokens']),
    ('mpsc producers', 'ADS::MPSCInbox', 'Boost', ['boost::lockfree::queue']),
    ('mpsc producers', 'ADS::MPSCInbox', 'moodycamel',
     ['moodycamel::ConcurrentQueue', 'moodycamel::ConcurrentQueue tokens']),
    ('hull', 'ADS::convexHull', 'Boost', ['boost::geometry::convex_hull']),
    ('hull', 'ADS::convexHull', 'CGAL',
     ['CGAL::convex_hull_2', 'CGAL::ch_graham_andrew']),
    ('gemm', 'ADS::gemm', 'Eigen', ['Eigen']),
    ('gemm', 'ADS::gemm', 'OpenBLAS', ['OpenBLAS']),
    ('transpose', 'ADS::transpose', 'Eigen', ['Eigen']),
    ('spmv', 'ADS::CsrMatrix', 'Eigen', ['Eigen']),
    ('sptranspose', 'ADS::CsrMatrix', 'Eigen', ['Eigen']),
    ('bitvector', 'ADS::RankSelect', 'sdsl',
     ['sdsl::rank_support_v+mcl', 'sdsl::rank_support_v5']),
    ('bitvector', 'ADS::RankSelect', 'sux',
     ['sux::Rank9Sel+SimpleSelect', 'sux::Rank9Sel']),
    ('bitvector', 'ADS::RankSelect', 'pasta',
     ['pasta::FlatRankSelect', 'pasta::FlatRankSelect intrinsics',
      'pasta::WideRankSelect']),
    ('bitvector', 'ADS::RankSelect', 'succinct',
     ['succinct::rs_bit_vector']),
    ('bitvector', 'ADS::RankSelect lazy', 'sux',
     ['sux::Rank9Sel+SimpleSelect', 'sux::Rank9Sel']),
    ('bitvector', 'ADS::RankSelect lazy', 'pasta',
     ['pasta::FlatRankSelect', 'pasta::FlatRankSelect intrinsics',
      'pasta::WideRankSelect']),
    ('bitvector', 'ADS::CompactRankSelect', 'sdsl',
     ['sdsl::rank_support_v5']),
    ('bitvector', 'ADS::CompactRankSelect', 'pasta',
     ['pasta::FlatRankSelect', 'pasta::FlatRankSelect intrinsics']),
    ('bitvector', 'ADS::InterleavedRankSelect', 'sdsl',
     ['sdsl::rank_support_v5']),
    ('bitvector', 'ADS::InterleavedRankSelect', 'pasta',
     ['pasta::FlatRankSelect', 'pasta::FlatRankSelect intrinsics']),
    ('bitvector', 'ADS::TinyRankSelect', 'sdsl',
     ['sdsl::rank_support_v5']),
    ('bitvector', 'ADS::TinyRankSelect', 'pasta',
     ['pasta::FlatRankSelect', 'pasta::FlatRankSelect intrinsics']),
    ('rrr', 'ADS::RRRBitVector', 'sdsl', ['sdsl::rrr_vector<63>']),
    ('eliasfano', 'ADS::EliasFano', 'sdsl', ['sdsl::sd_vector']),
    ('eliasfano', 'ADS::EliasFano', 'sux', ['sux::EliasFano']),
    ('eliasfano', 'ADS::EliasFano', 'succinct', ['succinct::elias_fano']),
    ('eliasfano', 'ADS::EliasFano lazy', 'sux', ['sux::EliasFano']),
    ('eliasfano', 'ADS::PartitionedEliasFano', 'sdsl', ['sdsl::sd_vector']),
    ('eliasfano', 'ADS::PartitionedEliasFano', 'sux', ['sux::EliasFano']),
    ('eliasfano', 'ADS::PartitionedEliasFano', 'succinct',
     ['succinct::elias_fano']),
    ('parentheses', 'ADS::BalancedParentheses', 'sdsl',
     ['sdsl::bp_support_sada']),
    ('parentheses', 'ADS::BalancedParentheses', 'succinct',
     ['succinct::bp_vector']),
    ('wavelet', 'ADS::WaveletMatrix', 'sdsl',
     ['sdsl::wm_int', 'sdsl::wt_int']),
    ('wavelet', 'ADS::HuffmanWaveletTree', 'sdsl', ['sdsl::wt_huff_int']),
    ('wavelet', 'ADS::HuffmanWaveletTree compact', 'sdsl',
     ['sdsl::wt_huff_int']),
    ('dac', 'ADS::DirectAccessCodes b=4', 'sdsl', ['sdsl::dac_vector<4>']),
    ('dac', 'ADS::DirectAccessCodes b=8', 'sdsl', ['sdsl::dac_vector<8>']),
    ('entropy', 'ADS::huffmanCompress', 'huff0', ['huff0']),
    ('entropy', 'ADS::ransCompress', 'ryg_rans', ['ryg_rans']),
    ('entropy', 'ADS::tansCompress', 'FSE', ['FSE']),
    ('integers', 'ADS::streamVByteEncode', 'Stream VByte', ['streamvbyte']),
    ('integers', 'ADS::binaryPack', 'FastPFor',
     ['FastPFor::simdbinarypacking']),
    ('integers', 'ADS::patchedPack', 'FastPFor',
     ['FastPFor::simdfastpfor128']),
    ('integers', 'ADS::encodeGamma', 'sdsl', ['sdsl::elias_gamma']),
    ('integers', 'ADS::encodeDelta', 'sdsl', ['sdsl::elias_delta']),
    ('bwt', 'ADS::bwt', 'libsais', ['libsais']),
    ('rindex', 'ADS::RIndex', 'Prezza', ['ri::r_index']),
    ('rindex', 'ADS::MoveRIndex', 'Prezza', ['ri::r_index']),
    ('rindex', 'ADS::RIndex', 'sdsl', ['sdsl::csa_wt<wt_huff>']),
    ('fmindex', 'ADS::FMIndex', 'sdsl', ['sdsl::csa_wt<wt_huff>']),
    ('fmindex', 'ADS::HuffmanFMIndex', 'sdsl', ['sdsl::csa_wt<wt_huff>']),
    ('fmindex', 'ADS::HuffmanFMIndex compact', 'sdsl',
     ['sdsl::csa_wt<wt_huff>']),
    ('lz', 'ADS::lzBicriteriaDecode', 'LZ4', ['LZ4_decompress_safe']),
    ('lz', 'ADS::lzBicriteriaDecode', 'zstd', ['ZSTD_decompressDCtx']),
    # the bits, against the structures of the same queries
    ('space', 'ADS::lzBicriteriaDecode', 'LZ4', ['LZ4_decompress_safe']),
    ('space', 'ADS::lzBicriteriaDecode', 'zstd', ['ZSTD_decompressDCtx']),
    ('space', 'ADS::binaryPack', 'FastPFor',
     ['FastPFor::simdbinarypacking']),
    ('space', 'ADS::patchedPack', 'FastPFor',
     ['FastPFor::simdfastpfor128']),
    ('space', 'ADS::RankSelect', 'sdsl', ['sdsl::rank_support_v+mcl']),
    ('space', 'ADS::RankSelect', 'sux', ['sux::Rank9Sel+SimpleSelect']),
    ('space', 'ADS::RankSelect', 'pasta',
     ['pasta::FlatRankSelect', 'pasta::FlatRankSelect intrinsics',
      'pasta::WideRankSelect']),
    ('space', 'ADS::RankSelect', 'succinct', ['succinct::rs_bit_vector']),
    ('space', 'ADS::CompactRankSelect', 'sdsl', ['sdsl::rank_support_v5']),
    ('space', 'ADS::CompactRankSelect', 'pasta',
     ['pasta::FlatRankSelect', 'pasta::FlatRankSelect intrinsics']),
    ('space', 'ADS::InterleavedRankSelect', 'sdsl',
     ['sdsl::rank_support_v5']),
    ('space', 'ADS::InterleavedRankSelect', 'pasta',
     ['pasta::FlatRankSelect', 'pasta::FlatRankSelect intrinsics']),
    ('space', 'ADS::TinyRankSelect', 'sdsl', ['sdsl::rank_support_v5']),
    ('space', 'ADS::TinyRankSelect', 'pasta',
     ['pasta::FlatRankSelect', 'pasta::FlatRankSelect intrinsics']),
    ('space', 'ADS::RRRBitVector', 'sdsl', ['sdsl::rrr_vector<63>']),
    ('space', 'ADS::EliasFano', 'sdsl', ['sdsl::sd_vector']),
    ('space', 'ADS::EliasFano', 'sux', ['sux::EliasFano']),
    ('space', 'ADS::EliasFano', 'succinct', ['succinct::elias_fano']),
    ('space', 'ADS::PartitionedEliasFano', 'sdsl', ['sdsl::sd_vector']),
    ('space', 'ADS::PartitionedEliasFano', 'sux', ['sux::EliasFano']),
    ('space', 'ADS::PartitionedEliasFano', 'succinct',
     ['succinct::elias_fano']),
    ('space', 'ADS::BalancedParentheses', 'sdsl', ['sdsl::bp_support_sada']),
    ('space', 'ADS::BalancedParentheses', 'succinct', ['succinct::bp_vector']),
    ('space', 'ADS::WaveletMatrix', 'sdsl', ['sdsl::wm_int', 'sdsl::wt_int']),
    ('space', 'ADS::HuffmanWaveletTree', 'sdsl', ['sdsl::wt_huff_int']),
    ('space', 'ADS::HuffmanWaveletTree compact', 'sdsl',
     ['sdsl::wt_huff_int']),
    ('space', 'ADS::DirectAccessCodes', 'sdsl',
     ['sdsl::dac_vector<4>', 'sdsl::dac_vector<8>']),
    ('space', 'ADS::DirectAccessCodes b=4', 'sdsl',
     ['sdsl::dac_vector<4>']),
    ('space', 'ADS::DirectAccessCodes b=8', 'sdsl',
     ['sdsl::dac_vector<8>']),
    ('space', 'ADS::huffmanCompress', 'huff0', ['huff0']),
    ('space', 'ADS::ransCompress', 'ryg_rans', ['ryg_rans']),
    ('space', 'ADS::tansCompress', 'FSE', ['FSE']),
    ('space', 'ADS::streamVByteEncode', 'Stream VByte', ['streamvbyte']),
    ('space', 'ADS::RIndex', 'Prezza', ['ri::r_index']),
    ('space', 'ADS::MoveRIndex', 'Prezza', ['ri::r_index']),
    ('space', 'ADS::RIndex', 'sdsl', ['sdsl::csa_wt<wt_huff>']),
    ('space', 'ADS::FMIndex', 'sdsl', ['sdsl::csa_wt<wt_huff>']),
    ('multiway merge', 'ADS::multiwayMerge', 'std',
     ['std::priority_queue']),
    ('multiway merge', 'ADS::multiwayMerge', 'libstdc++',
     ['libstdc++ multiway_merge']),
    ('multiway merge', 'ADS::multiwayMerge', 'tlx',
     ['tlx::multiway_merge', 'tlx::stable_multiway_merge']),
    ('multiway merge', 'ADS::FlatLoserTree', 'libstdc++',
     ['libstdc++ multiway_merge']),
    ('multiway merge', 'ADS::FlatLoserTree', 'tlx',
     ['tlx::multiway_merge', 'tlx::stable_multiway_merge']),
    ('book mergesort', 'ADS::FlatLoserTree', 'std', ['std::priority_queue']),
    ('book mergesort', 'ADS::FlatLoserTree', 'Boost',
     ['boost::heap::d_ary_heap d=2', 'boost::heap::d_ary_heap d=4']),
    ('book mergesort', 'ADS::LoserTree', 'std', ['std::priority_queue']),
    ('book mergesort', 'ADS::LoserTree', 'Boost',
     ['boost::heap::d_ary_heap d=2', 'boost::heap::d_ary_heap d=4']),
    ('sampling', 'ADS::sampleBySkips', 'std', ['std::sample']),

    # the algorithms of the book on the structures of each library
    ('bfs', 'ADS StaticGraph ArrayQueue', 'std', ['std vector queue']),
    ('bfs', 'ADS StaticGraph ArrayQueue', 'Boost', ['Boost csr queue']),
    ('bfm', 'ADS StaticGraph ArrayQueue', 'std', ['std vector queue']),
    ('bfm', 'ADS StaticGraph ArrayQueue', 'Boost', ['Boost csr queue']),
    ('scc', 'ADS StaticGraph', 'std', ['std vector']),
    ('scc', 'ADS StaticGraph', 'Boost', ['Boost csr']),
    ('kruskal', 'ADS UnionFind', 'Boost', ['Boost disjoint_sets']),
    ('kruskal', 'ADS DisjointSets rank full', 'Boost',
     ['Boost disjoint_sets']),
    ('union-find', 'ADS UnionFind', 'Boost', ['Boost disjoint_sets']),
    ('union-find', 'ADS DisjointSets rank full', 'Boost',
     ['Boost disjoint_sets']),
    ('dijkstra', 'ADS StaticGraph IndexedDaryHeap<4>', 'std',
     ['std vector set']),
    ('dijkstra', 'ADS StaticGraph IndexedDaryHeap<4>', 'Boost',
     ['Boost csr d_ary_heap<4>', 'Boost csr d_ary_heap<2>',
      'Boost csr pairing_heap', 'Boost csr fibonacci_heap']),
    ('dijkstra', 'ADS StaticGraph HeapPriorityQueue<4>', 'Boost',
     ['Boost csr d_ary_heap<4>']),
    ('dijkstra', 'ADS StaticGraph HeapPriorityQueue<2>', 'Boost',
     ['Boost csr d_ary_heap<2>']),
    ('dijkstra', 'ADS StaticGraph PairingHeap', 'Boost',
     ['Boost csr pairing_heap']),
    ('dijkstra', 'ADS StaticGraph FibonacciHeapPriorityQueue', 'Boost',
     ['Boost csr fibonacci_heap']),
    ('prim', 'ADS StaticGraph IndexedDaryHeap<4>', 'std',
     ['std vector set']),
    ('prim', 'ADS StaticGraph IndexedDaryHeap<4>', 'Boost',
     ['Boost csr d_ary_heap<4>', 'Boost csr d_ary_heap<2>',
      'Boost csr pairing_heap', 'Boost csr fibonacci_heap']),
    ('prim', 'ADS StaticGraph HeapPriorityQueue<4>', 'Boost',
     ['Boost csr d_ary_heap<4>']),
    ('prim', 'ADS StaticGraph HeapPriorityQueue<2>', 'Boost',
     ['Boost csr d_ary_heap<2>']),
    ('prim', 'ADS StaticGraph PairingHeap', 'Boost',
     ['Boost csr pairing_heap']),
    ('prim', 'ADS StaticGraph FibonacciHeapPriorityQueue', 'Boost',
     ['Boost csr fibonacci_heap']),
    ('perfect hashing', 'ADS::RecSplit l=8 b=100', 'sux',
     ['RecSplit l=8 b=100']),
    ('sketches', 'ADS::CountMinSketch', 'DataSketches',
     ['datasketches::count_min_sketch']),
    ('sketches', 'ADS::MinHashSketch', 'DataSketches',
     ['datasketches::theta_sketch']),
    ('reclaim', 'ADS::LockFreeQueue HazardPointers', 'xenium',
     ['xenium::michael_scott_queue hazard_pointer']),
    ('reclaim', 'ADS::LockFreeQueue HazardPointers', 'Boost',
     ['boost::lockfree::queue']),
    ('reclaim', 'ADS::LockFreeQueue FraserEpochs<64>', 'xenium',
     ['xenium::michael_scott_queue epoch_based']),
    ('reclaim', 'ADS::LockFreeQueue FraserEpochs<64>', 'Boost',
     ['boost::lockfree::queue']),
    ('bcc', 'ADS StaticGraph', 'Boost', ['Boost adjacency_list']),
    ('bcc', 'ADS StaticGraph arcBlocks', 'Boost', ['Boost adjacency_list']),
    ('concurrent maps', 'ADS::ConcurrentCuckooTable', 'libcuckoo',
     ['libcuckoo::cuckoohash_map']),
    ('concurrent maps', 'ADS::ConcurrentCuckooTable', 'Boost',
     ['boost::concurrent_flat_map']),
    ('concurrent maps', 'ADS::ConcurrentCuckooTable', 'std',
     ['std::unordered_map std::shared_mutex']),
    ('popcount', 'ADS::popcount', 'std', ['std::popcount']),
    ('popcount', 'ADS::popcount', 'Boost', ['boost::dynamic_bitset']),
    ('popcount', 'ADS::popcount', 'libpopcnt', ['libpopcnt']),
    ('popcount', 'ADS::popcountAnd', 'std', ['std::popcount']),
    ('morton', 'ADS::mortonEncode', 'libmorton', ['libmorton']),
    ('morton', 'ADS::mortonDecode', 'libmorton', ['libmorton']),
    ('permutations', 'ADS::forEachPermutation', 'std',
     ['std::next_permutation']),
    ('permutations', 'ADS::forEachPermutation', 'Hinnant',
     ['hinnant::for_each_permutation']),
    ('permutations', 'ADS::forEachPermutationLex', 'std',
     ['std::next_permutation']),
    ('combinations', 'ADS::forEachCombination', 'std',
     ['std::prev_permutation']),
    ('combinations', 'ADS::forEachCombination', 'Hinnant',
     ['hinnant::for_each_combination']),
    ('combinations', 'ADS::forEachCombinationMask', 'Hinnant',
     ['hinnant::for_each_combination']),
    ('exact cover', 'ADS::FastExactCover', 'Knuth',
     ['knuth::dlx1', 'knuth::dlx2', 'knuth::ssxcc']),
    ('book cdcl', 'ADS::DaryHeap d=4', 'std', ['std::priority_queue']),
    ('book cdcl', 'ADS::DaryHeap d=4', 'Boost',
     ['boost::heap::d_ary_heap d=4', 'boost::heap::pairing_heap']),
    ('book a-star', 'ADS::FlatHashTable', 'std',
     ['std::map', 'std::unordered_map']),
    ('book a-star', 'ADS::FlatHashTable', 'Boost',
     ['boost::unordered_flat_map']),
    ('book subset sum', 'ADS::BitVector', 'std', ['std::vector<bool>']),
    ('book subset sum', 'ADS::BitVector', 'Boost', ['boost::dynamic_bitset']),
    ('ordered', 'ADS::BTreeMap', 'std', ['std::map']),
    ('ordered', 'ADS::BTreeMap', 'Boost',
     ['boost::intrusive::set', 'boost::intrusive::avl_set',
      'boost::intrusive::sg_set', 'boost::intrusive::splay_set',
      'boost::intrusive::treap_set']),
    ('ordered', 'ADS::BTreeMap', 'Abseil', ['absl::btree_map']),
    ('ordered', 'ADS::BTreeMap', 'tlx', ['tlx::btree_map']),
    ('ordered', 'ADS::BTreeMap std::allocator', 'Abseil', ['absl::btree_map']),
    ('ordered', 'ADS::BTreeMap std::allocator', 'tlx', ['tlx::btree_map']),
    ('ordered', 'ADS::SortedArrayDictionary', 'Boost',
     ['boost::container::flat_map']),
    ('array search', 'ADS::SPlusTree', 'std', ['std::lower_bound']),
    ('array search', 'ADS::SPlusTree', 'Khuong-Morin', ['Eytzinger']),
    ('array search', 'ADS::PGMIndex', 'PGM', ['pgm::PGMIndex']),
    ('select', 'ADS::nthElement', 'std', ['std::nth_element']),
    ('select', 'ADS::nthElement', 'miniselect',
     ['miniselect::floyd_rivest_select', 'miniselect::pdqselect',
      'miniselect::median_of_ninthers']),
    ('rmq', 'ADS::WordRangeMinimum', 'sdsl',
     ['sdsl::rmq_succinct_sct', 'sdsl::rmq_succinct_sada',
      'sdsl::rmq_support_sparse_table']),
    ('intersection', 'ADS::intersect', 'std', ['std::set_intersection']),
    ('intersection', 'ADS::intersect', 'Lemire',
     ['Lemire SIMDintersection']),
    ('mfset', 'ADS::RemUnionFind', 'Boost', ['boost::disjoint_sets']),
    ('mfset', 'ADS::UnionFind', 'Boost', ['boost::disjoint_sets']),
    ('boolset', 'ADS::BoolSet', 'Boost', ['boost::dynamic_bitset']),
    ('boolset', 'ADS::BoolSet', 'Roaring', ['Roaring']),
    ('bitmap', 'ADS::RoaringBitmap', 'Roaring', ['Roaring']),
    # the interface of ADS on the containers of CRoaring, against CRoaring
    ('bitmap', 'ADS::RoaringBitmap on CRoaring', 'Roaring', ['Roaring']),
    ('tries', 'ADS::AdaptiveRadixTree', 'std',
     ['std::map', 'std::unordered_map']),
    ('tries', 'ADS::AdaptiveRadixTree', 'Abseil', ['absl::btree_map']),
    ('tries', 'ADS::AdaptiveRadixTree', 'tsl', ['tsl::htrie_map']),
    ('tries', 'ADS::AdaptiveRadixTree', 'libart', ['libart']),
    ('space', 'ADS::HuffmanFMIndex', 'sdsl', ['sdsl::csa_wt<wt_huff>']),
    ('space', 'ADS::HuffmanFMIndex compact', 'sdsl',
     ['sdsl::csa_wt<wt_huff>']),
    # the reoptimization against the solves from scratch, over the kinds of
    # change and the sizes of the batches [see crossover()]
    ('resolve sssp', 'ADS reopt', 'ADS scratch', ['ADS scratch']),
    ('resolve sssp', 'ADS reopt', 'Boost', ['Boost dijkstra']),
    ('resolve mst', 'ADS reopt', 'ADS scratch', ['ADS scratch']),
    ('resolve mst', 'ADS reopt', 'Boost', ['Boost kruskal']),
    ('resolve flow', 'ADS reopt', 'ADS scratch', ['ADS scratch']),
    ('resolve flow', 'ADS reopt', 'LEMON', ['LEMON Preflow']),
    ('resolve flow', 'ADS reopt', 'Boost', ['Boost push-relabel']),
    ('resolve assign', 'ADS reopt', 'ADS scratch', ['ADS scratch']),
    ('resolve assign', 'ADS reopt', 'LEMON', ['LEMON MinCostAssignment']),
    ('resolve mcf', 'ADS reopt', 'LEMON', ['LEMON NetworkSimplex']),
]
# the classes of Morin's book against those of ADS of the same interface
# [see bench/ods_report.py], the fastest of his classes in a cell where two
# face the same class of ADS
from ods_report import ODS_PAIRS
for b, ads in dict.fromkeys((b, ads) for b, ads, _ in ODS_PAIRS):
    PAIRS.append((b, ads, 'Morin',
                  [m for bb, aa, m in ODS_PAIRS if (bb, aa) == (b, ads)]))

# UltraLogLog against the HyperLogLog of DataSketches, the build, the
# estimate (of its martingale, against the HIP estimate of DataSketches)
# and the merge in rows of their own, since they move in opposite
# directions: at the same m (p = 12) and at about the same error (p = 11
# and 12 against 12 and 13); the merge is timed at p = 12 alone
HLL = 'datasketches::hll_sketch HLL_%d p=%d'
for case in ['distinct build', 'distinct query', 'distinct merge']:
    for p, q, lib in [(12, 12, 'DataSketches same m'),
                      (11, 12, 'DataSketches same error'),
                      (12, 13, 'DataSketches same error')]:
        if case.endswith('merge') and (p, q) != (12, 12):
            continue
        PAIRS.append(('sketches', 'ADS::UltraLogLog p=%d' % p, lib,
                      [HLL % (b, q) for b in (8, 6, 4)], case))

# the parallel algorithms [see bench/parallel.cpp], on the pool of ADS
# against the parallel libraries and against the same algorithm on the
# other executors; a benchmark "parallel <algorithm> t<threads>" is a
# group of its own for each number of threads
PARALLEL = [
    ('sort uint64', 'ADS::sort', [
        ('oneTBB', ['tbb::parallel_sort']),
        ('std::execution', ['std::sort(par)']),
        ('GNU parallel', ['__gnu_parallel::sort']),
        ('IPS4o', ['ips4o::parallel::sort', 'ips2ra::parallel::sort']),
        ('ParlayLib', ['parlay::sort_inplace',
                       'parlay::integer_sort_inplace']),
        ('FastFlow', ['ff_DC mergesort (ADS leaves)'])]),
    ('sort double', 'ADS::sort', [
        ('oneTBB', ['tbb::parallel_sort']),
        ('std::execution', ['std::sort(par)']),
        ('GNU parallel', ['__gnu_parallel::sort']),
        ('IPS4o', ['ips4o::parallel::sort']),
        ('ParlayLib', ['parlay::sort_inplace']),
        ('FastFlow', ['ff_DC mergesort (ADS leaves)'])]),
    ('sort string', 'ADS::sort', [
        ('oneTBB', ['tbb::parallel_sort']),
        ('std::execution', ['std::sort(par)']),
        ('GNU parallel', ['__gnu_parallel::sort']),
        ('IPS4o', ['ips4o::parallel::sort']),
        ('ParlayLib', ['parlay::sort_inplace']),
        ('FastFlow', ['ff_DC mergesort (ADS leaves)'])]),
    ('stableSort uint64', 'ADS::stableSort', [
        ('std::execution', ['std::stable_sort(par)']),
        ('GNU parallel', ['__gnu_parallel::stable_sort']),
        ('ParlayLib', ['parlay::stable_sort_inplace',
                       'parlay::integer_sort_inplace']),
        ('FastFlow', ['ff_DC mergesort (ADS leaves)'])]),
    ('stableSort double', 'ADS::stableSort', [
        ('std::execution', ['std::stable_sort(par)']),
        ('GNU parallel', ['__gnu_parallel::stable_sort']),
        ('ParlayLib', ['parlay::stable_sort_inplace']),
        ('FastFlow', ['ff_DC mergesort (ADS leaves)'])]),
    ('stableSort string', 'ADS::stableSort', [
        ('std::execution', ['std::stable_sort(par)']),
        ('GNU parallel', ['__gnu_parallel::stable_sort']),
        ('ParlayLib', ['parlay::stable_sort_inplace']),
        ('FastFlow', ['ff_DC mergesort (ADS leaves)'])]),
    ('reduce', 'ADS::parallelReduce', [
        ('oneTBB', ['tbb::parallel_reduce']),
        ('std::execution', ['std::reduce(par)']),
        ('OpenMP', ['omp reduction']),
        ('ParlayLib', ['parlay::reduce']),
        ('FastFlow', ['ff::ParallelForReduce'])]),
    ('scan', 'ADS::parallelInclusiveScan', [
        ('oneTBB', ['tbb::parallel_scan']),
        ('std::execution', ['std::inclusive_scan(par)']),
        ('OpenMP', ['omp scan']),
        ('ParlayLib', ['parlay::scan_inclusive_inplace'])]),
    ('map', 'ADS::parallelForBlocks', [
        ('oneTBB', ['tbb::parallel_for']),
        ('std::execution', ['std::for_each(par)']),
        ('OpenMP', ['omp for']),
        ('ParlayLib', ['parlay::parallel_for']),
        ('FastFlow', ['ff::ParallelFor'])]),
    ('merge', 'ADS::multiwayMerge', [
        ('GNU parallel', ['__gnu_parallel::stable_multiway_merge']),
        ('tlx', ['tlx::stable_parallel_multiway_merge'])]),
    ('spmv', 'ADS::CsrMatrix', [
        ('oneTBB', ['tbb::parallel_for rows']),
        ('OpenMP', ['omp for rows']),
        ('Eigen', ['Eigen::SparseMatrix']),
        ('ParlayLib', ['parlay::parallel_for rows'])]),
    ('spmv', 'ADS::SellMatrix', [
        ('oneTBB', ['tbb::parallel_for rows']),
        ('OpenMP', ['omp for rows']),
        ('Eigen', ['Eigen::SparseMatrix']),
        ('ParlayLib', ['parlay::parallel_for rows'])]),
    ('gemm', 'ADS::gemm', [
        ('OpenBLAS', ['OpenBLAS dgemm']),
        ('Eigen', ['Eigen::Matrix'])]),
    ('bfs', 'ADS::bfsDistances', [
        ('GAPBS', ['gapbs DOBFS']),
        ('ParlayLib', ['parlay BFS_ligra'])]),
    ('bfs-insert', 'ADS::bfsInsertArcs', [
        ('GAPBS', ['gapbs DOBFS']),
        ('ADS from scratch', ['ADS::bfsDistances pool'])]),
    ('cc', 'ADS::connectedComponents', [
        ('GAPBS', ['gapbs Afforest', 'gapbs ShiloachVishkin'])]),
    ('lcp', 'ADS::lcpArrayPhi', [('ParlayLib', ['parlay lcp'])]),
    ('suffix array', 'ADS::suffixArray', [
        ('ParlayLib', ['parlay suffix_array']),
        ('libsais', ['libsais_omp'])]),
    ('bcc', 'ADS::biconnectedComponents', [
        ('FAST-BCC', ['FAST-BCC']),
        ('ADS Hopcroft-Tarjan',
         ['ADS::biconnectedComponents (Hopcroft-Tarjan)'])]),
    ('sssp', 'ADS::deltaStepping', [
        ('GAPBS', ['gapbs DeltaStep']),
        ('GBBS', ['gbbs DeltaStepping', 'gbbs wBFS']),
        ('ParlayLib', ['parlay bucketed_dijkstra'])]),
    ('build wavelet matrix', 'ADS::WaveletMatrix', [
        ('sdsl', ['sdsl::wm_int']),
        ('pwm', ['pwm wm_pc', 'pwm wm_ppc', 'pwm wm_dd_pc'])]),
    ('build huffman wavelet tree', 'ADS::HuffmanWaveletTree', [
        ('sdsl', ['sdsl::wt_huff_int']),
        ('pwm', ['pwm wt_huff_pc', 'pwm wt_huff_dd_pc'])]),
    ('hash insert', 'ADS::ConcurrentCuckooTable', [
        ('oneTBB', ['tbb::concurrent_hash_map',
                    'tbb::concurrent_unordered_map']),
        ('libcuckoo', ['libcuckoo::cuckoohash_map']),
        ('Boost', ['boost::concurrent_flat_map']),
        ('ParlayLib', ['parlay::hashtable (keys only)'])]),
    ('hash find', 'ADS::ConcurrentCuckooTable', [
        ('oneTBB', ['tbb::concurrent_hash_map',
                    'tbb::concurrent_unordered_map']),
        ('libcuckoo', ['libcuckoo::cuckoohash_map']),
        ('Boost', ['boost::concurrent_flat_map']),
        ('ParlayLib', ['parlay::hashtable (keys only)'])]),
    ('hash insert', 'ADS::ConcurrentFlatTable (Inserter)', [
        ('Boost', ['boost::concurrent_flat_map']),
        ('growt', ['growt uaGrow', 'growt usGrow'])]),
    ('hash find', 'ADS::ConcurrentFlatTable', [
        ('Boost', ['boost::concurrent_flat_map']),
        ('growt', ['growt uaGrow', 'growt usGrow'])]),
    ('hash insert', 'ADS::ConcurrentFlatTable (keys only, Inserter)', [
        ('ParlayLib', ['parlay::hashtable (keys only)'])]),
    ('hash find', 'ADS::ConcurrentFlatTable (keys only)', [
        ('ParlayLib', ['parlay::hashtable (keys only)'])]),
    ('omap', 'ADS::ConcurrentBTreeMap', [
        ('oneTBB', ['tbb::concurrent_map']),
        ('BTreeOLC', ['BTreeOLC (Leis et al.)'])]),
]
# the executors of ADS run the same algorithm: FastFlow, OpenMP and oneTBB
# against the pool, and the sequential algorithm (in the groups of 1
# thread); the tables are driven by the pool only, and the concurrent maps,
# which run on the pool alone, carry the name of the structure
for b, ads, libs in PARALLEL:
    alone = b.startswith('hash') or b == 'omap'
    pool = ads if alone else ads + ' pool'
    for lib, whos in libs:
        PAIRS.append(('parallel ' + b, pool, lib, whos))
    if alone:
        continue
    for e in ['FastFlow', 'OpenMP', 'TBB']:
        PAIRS.append(('parallel ' + b, pool, 'ADS on ' + e,
                      [ads + ' ' + e]))
    PAIRS.append(('parallel ' + b, pool, 'ADS sequential',
                  [ads + ' (sequential)']))

def read(path):
    head, cell = {}, {}
    for line in open(path):
        line = line.rstrip('\n')
        if line.startswith('#'):
            k, v = line[2:].split('\t')
            head[k] = v
        elif line:
            # a line that is not a cell is one a library printed by itself
            try:
                b, case, n, who, ns = line.split('\t')
                cell[(b, case, int(n), who)] = float(ns)
            except ValueError:
                pass
    return head, cell

def ratio(x):
    return '%.2f' % x if x < 9.95 else '%.0f' % x

BAND = 0.0     # the noise band, set by main() from the A/A

def verdict(r):
    # the symbol of the ratios r = ( median , least , largest ) against the
    # noise band
    med, lo, hi = r
    if lo > 1 + BAND:
        return '+'
    if hi < 1 / (1 + BAND):
        return '\u2212'
    if 1 / (1 + BAND) <= med <= 1 + BAND:
        return '\u2248'
    return '\u00b1'

def cells(r):
    # the median and the range of the ratios r, the range on one line, and
    # the verdict
    return ('<td align="right">%s</td><td align="right">%s&nbsp;to&nbsp;%s'
            '</td>' % tuple(map(ratio, r)) +
            '<td align="center">%s</td>' % verdict(r))

def brief(rows):
    # a row per sequential benchmark: its structure of ADS compared with the
    # most libraries, against the standard library and against the library
    # of the smallest median, i.e., the strongest one
    print('<table>')
    print('<tr><th>benchmark</th><th>ADS</th><th>std: median</th>'
          '<th>range</th><th></th><th>strongest</th><th>median</th>'
          '<th>range</th><th></th></tr>')
    for b, S in rows.items():
        if b.split()[0] in ('parallel', 'joins', 'greedy', 'runtime'):
            continue
        ads = max(S, key=lambda a: (len(S[a]), sum(r[1] for r in S[a])))
        std = [r for r in S[ads] if r[0] == 'std']
        rest = [r for r in S[ads] if r[0] != 'std'
                and not r[0].startswith('ADS')]
        line = '<tr><td>%s</td><td><code>%s</code></td>' % (html.escape(b),
                                                            html.escape(ads))
        line += cells(std[0][2:]) if std else '<td></td>' * 3
        if rest:
            r = min(rest, key=lambda r: r[2])
            line += '<td>%s</td>' % html.escape(r[0]) + cells(r[2:])
        else:
            line += '<td></td>' * 4
        print(line + '</tr>')
    print('</table>')

# the structures of ADS in the table of the crossovers, in their order,
# and the outcomes of the queries of "ADS reopt"
REOPT = ['ADS reopt', 'ADS reopt Preflow', 'ADS repair', 'ADS scratch',
         'ADS scratch rebuilt']
OUTCOMES = [('certified', 'cert.'), ('warm', 'warm'),
            ('scratch by size', 'size'), ('scratch by abort', 'abort'),
            ('scratch by event', 'event'), ('scratch', 'scratch')]

def crossover(c1, c2):
    # the benchmarks "resolve ..." of bench/reopt.cpp: for each problem,
    # kind of change and size, a row per size k of the batches with the time
    # of a round of each structure of ADS and of the fastest other library,
    # the ratios of the solve from scratch to the reoptimization, and the
    # share of the queries of "ADS reopt" by outcome; then the least k at
    # which the reoptimization is no faster than the scratch of ADS and
    # than the library (a cell measured in both runs is their mean, a wrong
    # one, -1, stays wrong)
    def merged(c, k):
        a, b = c1.get(k), c2.get(k)
        if a is None or b is None:
            return a if b is None else b
        return -1.0 if a < 0 or b < 0 else (a + b) / 2
    keys = set(c1) | set(c2)
    groups = {}
    for b, case, n, who in keys:
        if not b.startswith('resolve ') or ' k=' not in case:
            continue
        kind, k = case.rsplit(' k=', 1)
        groups.setdefault((b.split(':')[0], kind, n), set()).add(int(k))
    def show(v):
        if v is None:
            return ''
        if v < 0:
            return 'wrong'
        return '%.0f' % v if v >= 100 else '%.3g' % v
    for b, kind, n in sorted(groups):
        ks = sorted(groups[(b, kind, n)])
        whos = {w for bb, case, nn, w in keys
                if bb == b and nn == n and case.startswith(kind + ' k=')}
        ads = [w for w in REOPT if w in whos]
        libs = sorted(w for w in whos
                      if not w.startswith('ADS') and not w.endswith('A/A'))
        print('<p><b>%s</b>, %s, n = %d: ns per round (the k changes and '
              'the solve)</p>' % (b, kind, n))
        print('<table>')
        print('<tr><th>k</th>' + ''.join('<th>%s</th>' % w for w in ads) +
              '<th>library</th><th>scratch / reopt</th>'
              '<th>library / reopt</th>' +
              ''.join('<th>%s</th>' % h for _, h in OUTCOMES) + '</tr>')
        cross = {'ADS scratch': None, 'library': None}
        for k in ks:
            case = '%s k=%d' % (kind, k)
            t = {w: merged(c1 if (b, case, n, w) in c1 else c2,
                           (b, case, n, w)) for w in ads}
            lib = [(merged(c1, (b, case, n, w)), w) for w in libs]
            lib = [(v, w) for v, w in lib if v is not None and v > 0]
            best = min(lib) if lib else None
            r = t.get('ADS reopt')
            line = '<tr><td>%d</td>' % k
            line += ''.join('<td align="right">%s</td>' % show(t[w])
                            for w in ads)
            line += ('<td>%s %s</td>' % (show(best[0]), best[1])
                     if best else '<td></td>')
            for name, other in (('ADS scratch', t.get('ADS scratch')),
                                ('library', best[0] if best else None)):
                if r and r > 0 and other and other > 0:
                    line += '<td align="right">%s</td>' % ratio(other / r)
                    if other <= r and cross[name] is None:
                        cross[name] = k
                else:
                    line += '<td></td>'
            q = merged(c1, (b + ':count', case, n, 'ADS reopt queries'))
            for o, _ in OUTCOMES:
                x = merged(c1, (b + ':count', case, n, 'ADS reopt ' + o))
                line += ('<td align="right">%.0f%%</td>' % (100 * x / q)
                         if q and x is not None else '<td></td>')
            print(line + '</tr>')
        print('</table>')
        print('<p>crossover: %s</p>' % ', '.join(
            'against %s %s' % (name, 'at k = %d' % k if k is not None else
                               'none up to k = %d' % ks[-1])
            for name, k in cross.items()))
        print()

def main(p1, p2=None, short=False, cross=False):
    h1, c1 = read(p1)
    if p2 is None:
        # the one run: the noise from its rows "A/A", left out of the cells
        h2 = h1
        aa = {k[:3] + (k[3][:-4],): v for k, v in c1.items()
              if k[3].endswith(' A/A')}
        c1 = {k: v for k, v in c1.items() if not k[3].endswith(' A/A')}
        c2 = c1
        d = sorted(abs(v - c1[k]) / c1[k] for k, v in aa.items()
                   if k in c1 and c1[k] > 0 and v > 0)
    else:
        h2, c2 = read(p2)
    if cross:
        crossover(c1, c2)
        return
    both = [k for k in c1 if k in c2 and c1[k] > 0 and c2[k] > 0]
    if p2 is not None:
        d = sorted(abs(c2[k] - c1[k]) / c1[k] for k in both)
    print('- machine: %s, one core of %s (core %s), %s' %
          (h1['machine'], h1['cores'], h1['core'], h1['compiler']))
    end = h2.get('load at the end')
    print('- each cell the median of %s runs; load %s at the start, %s' %
          (h1['runs'], h1['load'].split()[0],
           '%s at the end' % end.split()[0] if end else
           'none at the end (the run was cut, e.g., by its timeout)'))
    print('- A/A over %d cells: median %.1f%%, 90th percentile %.1f%%, '
          'largest %.0f%%' % (len(d), 100 * statistics.median(d),
                              100 * d[int(0.9 * (len(d) - 1))],
                              100 * d[-1]))
    global BAND
    BAND = d[int(0.9 * (len(d) - 1))]
    print('- last column: + when ADS is faster than the band of the noise '
          '(the 90th percentile of the A/A) in every cell, \u2212 when it is '
          'slower in every cell, \u2248 when the median is within the band, '
          '\u00b1 when ADS is faster in some cells and slower in others')
    print()
    cell = {k: (c1[k] + c2[k]) / 2 for k in both}
    rows = {}                   # benchmark -> structure -> its rows
    for bench, ads, lib, whos, *only in PAIRS:
        groups = sorted({k[0] for k in cell
                         if k[0] == bench or k[0].startswith(bench + ' ')})
        for b in groups:
            R = []
            for (bb, case, n, who), v in cell.items():
                if bb != b or who != ads or (only and
                                             not case.startswith(only[0])):
                    continue
                t = [cell[(b, case, n, w)] for w in whos
                     if (b, case, n, w) in cell]
                if t:
                    R.append(min(t) / v)
            if R:
                row = b + ': ' + only[0] if only else b
                rows.setdefault(row, {}).setdefault(ads, []).append(
                    (lib, len(R), statistics.median(R), min(R), max(R)))
    if short:
        brief(rows)
        return
    # an HTML table, which GitHub renders, so that a benchmark and a
    # structure span their rows
    print('<table>')
    print('<tr><th>benchmark</th><th>ADS</th><th>against</th>'
          '<th>cells</th><th>median</th><th>range</th><th></th></tr>')
    for b, S in rows.items():
        first = '<td rowspan="%d">%s</td>' % (sum(map(len, S.values())),
                                              html.escape(b))
        for ads, R in S.items():
            for k, r in enumerate(R):
                print('<tr>' + first +
                      ('<td rowspan="%d"><code>%s</code></td>' %
                       (len(R), html.escape(ads)) if k == 0 else '') +
                      '<td>%s</td><td align="right">%d</td>' %
                      (html.escape(r[0]), r[1]) +
                      cells(r[2:]) + '</tr>')
                first = ''
    print('</table>')

if __name__ == '__main__':
    main(*[a for a in sys.argv[1:] if not a.startswith('--')],
         short='--short' in sys.argv, cross='--crossover' in sys.argv)

###############################################################################
#                            End of summary.py                                #
###############################################################################
