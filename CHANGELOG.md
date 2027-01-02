# Changelog

All notable changes to this project will be documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.0.0/),
and this project adheres to [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

## [Unreleased]

### Added

- The quantized fingerprints of the rows (since 0.2.0,
  `include/ADS/dictionary/RowFingerprint.h`, section 7.3.6 of the
  manual): `quantize( x , keep = 27 , minExp = -27 )` rounds a double to
  the nearest point of a grid that is relative, of `keep` explicit bits of
  the significand, down to 2^( minExp + keep ) and absolute, of step
  2^minExp, below it, the ties away from 0, by integer operations whose
  carry takes 1 - 2^-53, 1 and 1 + 10^-9 to 1, every value below
  2^( minExp - 1 ) in absolute value to +0, the finite values that would
  round to 2^1024 to the largest finite value of the grid, and the
  infinities and the NaNs to themselves; `rowFingerprint( x , q , seed = 0
  )` and `rowFingerprint( n , ind , val , q , seed = 0 )`, with a
  `Quantization q` (`keep` and `minExp`, by default 27 and -27), hash the
  canonical words of the quantized values, little-endian on every machine,
  so that the rows whose values differ by less than the rounding of the
  grid get the same fingerprint, the same on every run and, for a dense
  row, on every platform, and `sameRow( a , b , q )` and its sparse
  version compare the quantized values. The loop of the quantization has
  no branch, and GCC and Clang turn it into vector operations where the
  shifts of 64 bits by a count per lane exist (AVX2 and AVX-512), scalar
  ones on SSE2. The overloads without a quantization are unchanged. Test
  `engineered_sparse.row-fingerprint-quantized`, rows `ADS::rowFingerprint
  quantized` in `bench/fingerprints.cpp`.
- the installation of CMake (`cmake --install`) and that of the makefile
  (`make install`) put the licence in `share/doc/ADS/LICENSE` under the
  prefix, since it has to accompany the headers wherever they are shipped
  (section D.15 of the manual)
- the case `heavy` of the sorts of `bench/parallel.cpp`, half the items
  one key at random places, whose bucket of equality holds more than n / t
  items, so that a campaign measures the sort of the larger buckets on all
  the threads after it
- `dijkstra( g , r , order )` and `dijkstra( g , r , h , order )` with the
  heap selector `DijkstraHeap` (since 0.2.0,
  `include/ADS/graph/ShortestPaths.h`, section 14.8.1 of the manual):
  `R.order` left empty unless `order`, one store less per node when the
  order of the extractions is not wanted; `DijkstraHeap::RADIX`, on
  request and for unsigned integer weights only, runs on `RadixHeap`, in
  O(m + n log C), each node pushed again when its distance falls, so that
  among the ties it may give another tree and another order than the 4-ary
  heap `DijkstraHeap::DARY`, the default. As counted by cachegrind on a
  grid of 2^18 nodes, 31% fewer instructions and 71% fewer mispredicted
  branches than the 4-ary heap. Test `ch11.dijkstra-hot-path`.

- The members of `std::unordered_map` on `FlatHashTable` and of `std::map`
  on `BTreeMap`, and the searches by a key of another type (since 0.2.0,
  `include/ADS/dictionary/FlatHashTable.h`, `DenseHashMap.h`,
  `include/ADS/tree/BTreeMap.h`, sections 7.3.6, 7.6 and 8.11.3 of the
  manual): on `FlatHashTable` `operator[]`, `insert_or_assign()`,
  `emplace()`, `erase( k )`, `count()`, `merge()`, `rehash()` (also of the
  same size, `rehash( 0 )` giving back the memory of an empty table),
  `bucket_count()`, `load_factor()`, `max_load_factor()` and the free
  `erase_if()`, on the places of ADS and on those of Boost, and on the table
  with observers those that tell their changes as `insert()`,
  `try_emplace()` and `remove()` do; with a hash and an equality that both
  declare `is_transparent` (`TRANSPARENT`, e.g., `DefaultHash< std::string
  >` and `std::equal_to<>`), `find()`, `lookup()`, `contains()` and
  `count()` of `FlatHashTable` and `DenseHashMap` take a key of any type
  that both take, with no key built; `lower_bound()`, `upper_bound()`,
  `equal_range()` and `count()` on `BTreeMap`. Tests
  `engineered.flat-hash-table-std`, `engineered_boost.boost-flat-hash-table`,
  `engineered_emitters_dict.emit-flathash`, `hashing.dense-hash-map` and
  `ordered.btree-map`.

- `ShortestPathsObserver::setPartialRepair( on )` and `partialRepair()`
  (since 0.2.0, `include/ADS/graph/Reoptimization.h`, section 14.13.2 of
  the manual): `distance( v )` stops a repair on weights none negative once
  the least key of its queue is not below the distance of v, the first
  observer with the cause `Reopt::PARTIAL`; the rest is done by the next
  query, or its queue seeds the next repair with the events that come
  first. Off by default. Test
  `engineered_dynamic.reopt-shortest-paths-partial`.

- `IndexedHeapPair::grow( n )`, the mode of one heap
  `IndexedHeapPair< K , KeyIsBound >` and `SlotHeapPair< T , K , Bd , D ,
  Sh , S , A >` (since 0.2.0, `include/ADS/priority/IndexedHeapPair.h`,
  section 9.5 of the manual): the range of the ids raised with the ids in
  the queue kept in their places, a queue whose bound is its key on one
  heap, and the frontier with its items in the slots of a
  `SegmentedVector`, whose handles are the ids of the queue and whose
  tombstones are taken first, so that the queue grows with the slots and
  never pushes its ids again. Tests
  `engineered_search.indexed-heap-pair-grow` and `slot-heap-pair`.
- `PersistentChain< P , A >` (since 0.2.0,
  `include/ADS/sequence/PersistentChain.h`, section 2.18.3 of the manual
  with Algorithm 2.37 and Lemma 2.44): persistent immutable lists that
  share their tails, in an arena, with the jump pointers of Myers for
  `ancestorAt( x , d )` and `meet( a , b )` in O(log d) steps, for the
  trails of the nodes of a search in place of chains of `std::shared_ptr`.
  Test `sequences.persistent-chain`.
- `PmrResource< ObjectPool< T , A > >` and `PmrSlot< b , a >` (since 0.2.0,
  `include/ADS/interop/std/Pmr.h`, section 5.12 of the manual): an
  `ObjectPool` as a `std::pmr::memory_resource` for the requests that fit
  in a slot, the others to an upstream resource, so that
  `std::allocate_shared` takes the control block and the object from one
  slot of the pool. Test `engineered_interop.std-pmr-object-pool`.

- The places of `PointerTable` and its tables split by the hash (since
  0.2.0, `include/ADS/dictionary/PointerTable.h`, section 7.6 of the
  manual): `find_or_insert_at()`, which returns the place of the object
  with it, `at( i )`, the object of a place, and `find_candidates( hash ,
  out )`, the places whose bits of the hash are those of a hash, read
  without their objects, on the places of ADS; `SplitPointerTable`, $2^j$
  tables chosen by the top bits of the hash, each of which grows alone, so
  that a growth copies $1 / 2^j$ of the places; the step of the
  inspections is a mask on a power of 2 of places also with `ExactSize`.
  Tests `engineered_search.pointer-table-places` and
  `split-pointer-table`.
- The allocator of `PackedArray< B , Saturate , Alloc >` and of
  `BasicTritArray< Alloc >`, whose alias `TritArray` is `BasicTritArray<>`
  (since 0.2.0, `include/ADS/succinct/PackedArray.h`, sections 5.12 and
  22.7 of the manual): `std::allocator` by default, as before, and
  `HugePageAllocator` on request, which aligns the blocks of 2 MB or more
  to huge pages. Test `engineered_search.packed-array-allocator`.
- `CompactKeyTable< B , S , A >` (since 0.2.0,
  `include/ADS/dictionary/CompactKeyTable.h`, section 7.6 of the manual):
  the keys of $B$ bits with satellites of $S$ bits quotiented in blocks of
  32 places with two choices, each place its remainder, the bit of the
  choice and the satellite, a tag of 8 bits compared by words, and handles
  stable until a growth. Test `engineered_search.compact-key-table`.
- `EpochTable< V , E , A >` (since 0.2.0,
  `include/ADS/dictionary/EpochTable.h`, section 7.6 of the manual): the
  table with direct access whose places are emptied by a new epoch in
  $O( 1 )$ time, on `ZeroPageAllocator` by default, with the interface of
  `PointerTable` for a closed list on a perfect hash. Test
  `engineered_search.epoch-table`.
- `ZobristTable::hashWords()` and `updateWord()` (since 0.2.0,
  `include/ADS/dictionary/RandomHashing.h`, section 7.3.4 of the manual):
  the tabulation over the bytes of a state packed in words and its update
  after a word changes, two XOR for each byte that differs. Test
  `engineered_search.zobrist-words`.

- `SelectDirectory` (since 0.2.0, `include/ADS/succinct/SelectDirectory.h`,
  section 22.6 of the manual): select of the 1s and of the 0s with no rank,
  the inventories of the simple select of Vigna (a block of 2^10 bits b in
  5 words with 16 offsets of 16 bits, the sparse blocks and groups in full),
  0.3125 bits per bit selected, built in one pass; and the third parameter
  of `BasicEliasFano< Lazy , U , H >`, the directory of H, with
  `SelectEliasFano` on `SelectDirectory`: 9.63 bits per item instead of
  10.06 on 10^6 uniform items with u = 128 n, at about the same
  instructions per query; the default stays `BasicRankSelect< Lazy >`,
  whose files are those of 0.1.0. Tests `engineered_succinct.select-directory`
  and `elias-fano-select`, and the round trips of
  `engineered_persistence`
- `BasicEliasFano::cursorGEQ( x )`, `Cursor::advance_to( x )` and
  `BasicEliasFano::Builder` (since 0.2.0, section 22.6 of the manual): the
  cursor on the first item >= x by the search of `nextGEQ()`, with no
  select for the item (190 instead of 281 instructions for the place and
  the item of the successor); a cursor moved forward to the first item >= x
  from its place, by the 0s of the buckets in the word of its 1 and the next
  one before any select (a stream of 10^6 sorted probes in 106 instead of
  277 instructions each on uniform items, 46 instead of 275 on clusters);
  and the code of a sorted stream of n items one at a time. Test
  `engineered_succinct.elias-fano-seek`
- `intersectCursors( c , emit )` and the concept `SeekCursor` (since 0.2.0,
  `include/ADS/set/SortedIntersection.h`, section 10.6 of the manual): the
  adaptive intersection of Demaine, López-Ortiz and Munro of k sequences
  read by cursors that seek forward, such as those of `EliasFano`. Test
  `engineered_succinct.elias-fano-intersect`
- `BitVector::getUnaligned( i , len )` (since 0.2.0, section 22.2 of the
  manual): a field of at most 57 bits by one load of 8 bytes, which the low
  parts of `EliasFano` use

- The events for searches and optimization (since 0.2.0,
  `include/ADS/Modification.h`, `Capabilities.h`, sections 1.13.3, 1.13.5
  and 14.13.2 of the manual): `mod::Sense`, `mod::loosening()`,
  `mod::tightening()` and `mod::validity()`, which tell from the effects of a
  batch whether a solution stays feasible, a bound of a relaxation stays
  valid and the value of the incumbent stays a bound, and
  `mod::shiftedBound()`, which moves a bound by the changes of the costs;
  `mod::LabelChanged< Lb , A , V >`, `mod::Labelled< Lb >`,
  `mod::LabelRebuilt< Lb >` and `mod::labelChanged()`, the change of an
  attribute of all the items of a label, told once and delivered by
  `attachAt< mod::Labelled< Lb > >()` to the observers of that label alone;
  `RelaxationRelay< O , L , S , P >`, which sends the changes that loosen a
  relaxation at once, ahead of the queue unless it holds an event of their
  item or of a kind they do not commute with (by a filter of the items
  queued, exact on the integral handles of the instance and under a fixed
  seed for the others, so that every run sends the queue at the same
  events), and queues the others for its recompute policy;
  `Shadow::every( k )`, the observer from scratch rebuilt one batch in
  $k$; `mod::EventLog< L >`, the net events of each batch as a persistent
  trace with `replay()`; `mod::Deferred< L , Inbox >`, an observer that any
  thread tells and its consumer reads as the net effect, through an inbox of
  many producers and one consumer; `DynamicTranslator::remember()`, the rule
  of each dynamic class found once; `mod::self_contained_v`,
  `mod::loggable_v`, and the capabilities `certifiable`, `bound_certified`
  and `resumable`. Tests `engineered_modification.mod-validity`,
  `mod-relaxation-relay`, `mod-shadow-every`, `mod-event-log`,
  `mod-deferred`, `engineered_blocks.mod-label-events` and
  `mod-translator-remember`.

- The raises of `MinBoard` and its locked kind (since 0.2.0,
  `include/ADS/concurrent/MinBoard.h`, section 24.16 of the manual with
  Algorithm 24.22 and Lemma 24.51): `raise( i , k )` lowers a slot by a
  release store and raises it between two read-modify-writes of a word of
  the board that counts the raises running and ended, `consistentMin()`
  returns the least key only if no raise overlapped its reads, so that a
  value kept covered by the slots is never above it, and `raises()` counts
  the raises ended; a key that no atomic word holds without a lock is kept
  in plain slots under one lock (`lockFree`), where the header refused it
  before. Tests `engineered_queues.min-board-raise`,
  `engineered_queues.min-board-raise-threads` and `test/genmc/board.c`
- `StealableRanges` (since 0.2.0, `include/ADS/concurrent/StealableRanges.h`,
  Algorithm 24.24 and Lemma 24.53): the ranges of positions of $p$ workers,
  one word each, taken from the front by their owner and halved from the
  back by a thief, one compare-and-swap per position or per steal. Tests
  `engineered_queues.stealable-ranges`,
  `engineered_queues.stealable-ranges-threads` and `test/genmc/ranges.c`
- `StealRequests< A >` (since 0.2.0, `include/ADS/concurrent/StealRequests.h`,
  Algorithm 24.23 and Lemma 24.52): the requests of the steals initiated by
  the thief, one word per victim polled by a relaxed load, and an answer
  of type `A` per thief with its flag; a request is claimed by its victim or
  withdrawn by its thief, never both. Tests `engineered_queues.steal-requests`,
  `engineered_queues.steal-requests-threads` and `test/genmc/requests.c`
- `DepthPool< T >` (since 0.2.0, `include/ADS/concurrent/DepthPool.h`): the
  tasks of a worker by depth under one lock of a byte, the deepest for the
  owner and the shallowest for a thief, with the count and the least level
  read without the lock, one read-modify-write per operation and none for a
  pop of an empty pool. Tests `engineered_queues.depth-pool` and
  `engineered_queues.depth-pool-threads`
- `ConcurrentParetoMap< K , L , Dom , H , Eq >` (since 0.2.0,
  `include/ADS/concurrent/ConcurrentParetoMap.h`, Algorithm 24.25): the
  antichain of the labels of each key under a preorder of dominance, in
  shards of `DenseHashMap` under locks of a byte, whose `insert()` hands the
  labels it removes to a callback. Tests `engineered_queues.pareto-map` and
  `engineered_queues.pareto-map-threads`
- The band policy of `StealingFrontier` (since 0.2.0,
  `include/ADS/concurrent/StealablePriorityQueue.h`, section 24.11 of the
  manual): `band( w , period )` makes a worker steal also when its least
  bound exceeds by more than $w$ the least bound published by another
  worker, tested every `period` pops and spaced up to 64 times when the
  steals take nothing; `noBand()`, `bandWidth()`, `bandSteals()`. Off by
  default. Test `engineered_runtime.stealing-frontier-band`
- `StealablePriorityQueue::steal()` into a queue that is not empty (since
  0.2.0), when the thief offers nothing itself: the pairs stolen are merged
  into its smaller heap, and become its offer if a copy throws. Test
  `engineered_queues.stealable-pq-band`
- `detail::SpinLock` (since 0.2.0, `concurrent/impl/Spin.tpp`), the lock of
  test and test-and-set of `DepthPool` and `ConcurrentParetoMap`
- The harnesses `board.c`, `ranges.c` and `requests.c` of `test/genmc`
  (since 0.2.0, section A.10 of the manual), with the variants that weaken
  an order and must fail

- The harnesses of `test/genmc` and the job `genmc` of the workflow (since
  0.2.0, section A.10 of the manual): small programs in C that copy the
  accesses of the scan of the hazard pointers, of the seal of the epochs,
  of the event count, of the last item of `WorkStealingDeque` and of the
  idle flag of `MPSCInbox`, which the model checker GenMC verifies under
  RC11 and IMM; `test/genmc/run.sh` also runs the variants that drop the
  fence, or bring back the old wait of `commitWait()`, and requires that
  they fail

- `SegmentedSPSCQueue< T >` and the policies `FixedRing` and `SegmentedRing`
  of `MeshChannels< Msg , Bell , Ring >` (since 0.2.0,
  `include/ADS/concurrent/SPSCQueue.h`, `parallel/Channels.h`, section 25.13
  of the manual with Algorithm 25.35 and Lemma 25.28): a queue from one
  producer to one consumer on a chain of segments of 64 places that grows up
  to its cap and keeps a spare segment, so that a pair of the mesh that
  holds few messages takes one segment; the default stays `FixedRing`. Tests
  `engineered_queues.spsc-segmented` and
  `engineered_runtime.channels-segmented`.
- The policy of the order of the outboxes of `Mailbox`, its fifth parameter
  `Unordered` or `OrderBy< K , L >`, and `Mailbox::route( me , k , x , local
  )` (since 0.2.0, `include/ADS/parallel/Mailbox.h`, section 25.15 of the
  manual with Lemma 25.34 and Lemma 25.35): a push sorts its batch stably by
  key, and `route()` forwards a message to the owner of its key or hands it
  to the worker itself. Tests `engineered_runtime.mailbox-ordered-outbox`
  and `mailbox-route`.
- The termination of `Mailbox` as a policy (since 0.2.0,
  `include/ADS/parallel/Termination.h`, `concurrent/PendingCounter.h`,
  section 25.15 of the manual with Algorithm 25.39 and Lemma 25.32): the
  fourth parameter of `Mailbox`, a `MailboxTermination`, is `SharedDeficit`
  by default, the counter of the activities and of the messages on their way
  of before, with the same code on its path, or `Waves`, the four counters of
  Mattern on words that only their owners write (the messages pushed, raised
  by a store before each push and lowered by the part refused, and the
  messages handled at the last passive edge, published with release, plus a
  virtual message per worker active at the start), which a worker that
  becomes passive reads in two passes, all the handled first and all the
  pushed after, with no read-modify-write anywhere; `PendingCounter`, the
  counter of `SharedDeficit` for the workers of a search on a relaxed queue
  (`add()`, `replace( k )`, which reads nothing when $k = 1$, `drop()`,
  `none()`, `set()`), with `share( b )`, whose `change( a , r )` applies a
  net increase at once and keeps back the net decreases up to $b$
  (`flush()`, `settled()`); `flush( me , to )` and `sendNow( me , to , x )`
  of `Mailbox`, the push of one outbox and the send pushed at once. Tests
  `engineered_runtime.mailbox-waves`, `mailbox-flush-one` and
  `engineered_queues.pending-counter`.
- `close()`, `closed()`, `tryPush( v )`, `waitTakeFor( t )` and
  `takeInto( sink )` of `MPSCInbox`, `EventCount::commitWaitFor( k ,
  deadline )` and `OrderedMPSCInbox< T , B >` (since 0.2.0,
  `include/ADS/concurrent/MPSCInbox.h`, `EventCount.h`, sections 24.4 and
  24.10 of the manual, section 25.13 with Algorithm 25.36 and Lemma 25.29):
  a closed inbox wakes its consumer and its waits return what is left
  without sleeping, `tryPush()` drops what comes after the close, a wait
  with a timeout sleeps by steps of at most 1 ms (`std::atomic::wait` has no
  timeout) and withdraws its waiter at the deadline, `takeInto()` fills any
  sink with `push_back()` or `push()`; the ordered inbox stamps each push by
  one fetch-and-add sequentially consistent and delivers, in two passes,
  only the stamps up to the largest of the first, so that two pushes ordered
  by happens-before come out in that order. The contract of `MPSCInbox` now
  says that the calls of the consumer may pass from one thread to another
  when ordered by happens-before (e.g., under a mutex of the client), and
  that the inbox is not lock-free in the strict sense (the first push of a
  thread takes a mutex, a full block is allocated). Tests
  `engineered_queues.mpsc-inbox-close`, `mpsc-inbox-wait-for`,
  `mpsc-inbox-sink` and `ordered-mpsc-inbox`.

- The handler of the violated contracts (since 0.2.0, `Contract.h`,
  section 1.7 of the manual): `set_contract_violation_handler( h )` and
  `get_contract_violation_handler()`, a function that every violated
  contract calls with a `contract_violation_info` (the kind, the condition,
  the function, the file, the line) before ADS throws `contract_violation`,
  and that may log it and return, throw an exception of its own or end the
  program (the semantics enforce of the contracts of C++26), one for all the
  modules with `ADS_SHARED_RUNTIME`; `checkSum( A , what )`, the sum of the
  positive numbers of a range checked against their type at every level;
  `releaseHugeBlocks()`, which gives back at once the large blocks that the
  calling thread keeps for `HugePageAllocator`, and `hugeBlocksKept()`, the
  bytes that all the threads keep. The tests
  `contract_flatten.violation-handler`, `contract_flatten.comma-condition`
  and `memory.huge-page-cache-cap`

- Teams, widths and contexts of the executors (since 0.2.0,
  `include/ADS/parallel/Executor.h`, `ThreadPool.h`, `TBBExecutor.h`,
  `ContextExecutor.h`, section 25.17 of the manual with Algorithm 25.43 and
  Lemma 25.41): `ContextScope`, a label that the client pushes on a stack of
  the running thread for the time of an object and that the nested calls read
  (`current()`, `contains()`), which may hold the thread, so that it enters a
  pool as a thread inside a call of another pool does and never waits for its
  slots, the stack kept in `ADS::runtime` with `ADS_SHARED_RUNTIME`; the
  concept `GangExecutor`, with `try_run( p , f , token )`, which makes the
  calls of `run()` only if $p - 1$ workers are idle at once, and `run_upto( p ,
  f , how , token )`, which grants a run the width $p$ or, by `RunFallback`, 1
  (the call `f( 0 , 1 )` on the caller) or 0, both never waiting for a worker,
  a mutex or a slot, a call whose worker finds the `std::stop_token` set never
  made, and a run nested where `run()` throws refused by both; on `ThreadPool`
  an admission reserves idle workers by a compare-and-swap of a state of each
  worker under the lock of the claims, and a worker takes a task only from
  the state idle; the concept `QuotaExecutor`, whose `split( q )` gives a team
  of at most $q$ threads (`ThreadPool::Team`, whose `bulk()` and `invoke()`
  give out at most $q - 1$ tokens at once and whose runs are admissions under
  a mutex of the team, so that the runs of two teams go on at once, a run of a
  team inside a run of the same team being refused at every level of the
  contracts; on `TBBExecutor` an executor on an arena of $q$ threads), modeled
  by `ThreadPool`, its teams, `TBBExecutor` and `Sequential`, not by
  `OpenMPExecutor` and `FastFlowExecutor`; and `ContextExecutor<E>`, a
  decorator of any executor that carries the stack of the scopes (its top for
  a task of a group) and an opaque handle, which two hooks of the client
  (`ContextHooks`) capture when a task is handed and restore around its body,
  to the calls of `bulk()`, `invoke()`, `run()`, `try_run()`, `run_upto()` and
  to the tasks of its groups. Tests `engineered_runtime.context-scope`,
  `context-scope-held`, `try-run`, `team-quota`, `team-runs-together`,
  `team-run-nested`, `team-stress` and `context-executor`, and the scopes and
  the runs of a team across the modules in `runtime-modules`.

- The gaps of the pool of threads for a client that splits it among nested
  computations (since 0.2.0, `include/ADS/parallel/Executor.h`,
  `ThreadPool.h`, `TBBExecutor.h`, section 25.17 of the manual with Algorithm
  25.44 and Lemmas 25.42 to 25.44): `IsolationScope` and `isolate( f )`, a
  region of the running thread in which the waits of `bulk()`, `invoke()`,
  `run()`, `try_run()` and `run_upto()` of `ThreadPool` and of its teams steal
  no task (the caller makes only the calls of its own job and waits by
  pauses), so that a thread that holds a lock never runs below its wait a call
  of another loop that asks for it, the mark kept in `ADS::runtime` with
  `ADS_SHARED_RUNTIME`, the waits of `TBBExecutor` in the region those of
  `this_task_arena::isolate()`, the default waits unchanged; the nested teams,
  `Team::split( q )` and `Team( parent , q )`, whose tokens are taken also from
  every team above them, with `Team::parent()`; `Team::task_group`, a group of
  tasks made by workers that hold tokens of the team (carriers, tasks of a
  hidden group of the pool), at most $q - 1$ at once together with the jobs of
  the team, and by the thread that waits; and `hold( k , f )` of `ThreadPool`
  and of `Team`, which parks up to $k - 1$ idle workers (a fourth state of a
  worker, in which it sleeps) and, on a team, as many of its tokens, while
  `f( w )` runs a runtime with threads of its own, never waiting for a worker
  or a mutex. Tests `engineered_runtime.isolated-waits`, `team-nested`,
  `team-widen`, `team-task-group` and `hold`.

- `ADS::runtime` (since 0.2.0), with the option `ADS_SHARED_RUNTIME` of CMake
  (the variable of the makefile, `lib/makefile-runtime`), always a shared
  library, which keeps the state of the threads of the runtime (the stack of
  the pools of `ThreadPool`, the mark of the caller of a run, the marks of the
  executors, the stack of the groups of tasks, the arena of `TBBExecutor`, the
  hooks of a channel of modifications, the bin of the hazard pointers and the
  index in the inboxes) and the objects of the process (the domain of the
  hazard pointers, the indices of the inboxes, the pools of `global()`, the
  counters of the identities of the pools and of `ConcurrentFlatTable`, the
  sentinel leaf of `SearchTree`), which the headers would otherwise copy into
  each shared library that hides its symbols and each DLL, so that a pool used
  by several modules keeps the protocol of its nested calls and a tree made in
  one module ends at the same leaf in another (`include/ADS/Runtime.h`,
  `detail::runtime::threadState()`, whose address each module keeps in a
  variable of the thread of its own, so that an operation reaches the state
  once, and the functions of the process, the macro of the exports written by
  GenerateExportHeader); the end of an empty `FlatHashTable` and the page of no
  slot of `PageHeap` are told by their content instead of the address of a
  static object, in both modes. `ADS::ADS` and `ADS::core` link it and define
  `ADS_SHARED_RUNTIME=1`; it is installed and exported as the component
  `runtime` and as `ads-runtime.pc`, which `ads.pc` and `ads-core.pc` then
  require. The headers alone stay the default, unchanged in their cost; the
  classes that reach the state are in the inline namespace
  `cfg_shared_runtime0` or `cfg_shared_runtime1`, so that the two modes fail to
  link together. The tests `runtime-modules` (a pool of the program used by two
  shared libraries with hidden symbols, with a tree filled by the three, which
  fails with the state in the headers and passes with `ADS::runtime`) and
  `runtime-link` (`make test-runtime`), the job `runtime` of the CI on Linux
  and on Windows with DLLs, sections 1.10.3, 8.5 and 25.3 and appendices D and
  E of the manual, and the glossary say so

- `RankedList` (`sequence/RankedList.h`), the sequence with the interface of
  `std::list` on the implicit treap of `TreapList` with links to the parents:
  an iterator is a pointer to its node, valid until its element is erased,
  across the insertions, the three splices (also between two lists) and the
  operations that relink the nodes, and `rankOf()`, `nth()`, `at()`, the
  insertions, the erasures and the splices take O(log n) expected time; the
  erasure of a set of iterators in one pass, `remove_if()`, `unique()`,
  `reverse()`, `sort()` and `merge()` link the nodes again into the treap of
  their priorities in O(n) time; `iteratorOf()` finds the node of an item
  from its address; the nodes come by default from the shared
  `ConcurrentPoolResource::global()`, which takes allocations from several
  threads and frees a node on any thread. `SegmentedVector`
  (`sequence/SegmentedVector.h`), the items in segments of 2^K that never
  move, handles of 32 bits, tombstones in bitmaps and a compaction that
  reports its moves; `KeptTree` (`tree/KeptTree.h`), a forest on it with
  links of 32 bits, a visit that skips the subtree of each node that a
  monotone test rejects, and its leaves by bound in a `BTreeMap`. Section
  2.18 of the manual describes them, the tests `sequences.ranked-list`,
  `sequences.ranked-list-relink`, `sequences.ranked-list-threads`,
  `sequences.ranked-list-exceptions`, `sequences.segmented-vector`,
  `sequences.kept-tree`, `contract_sequence.stable-sequences` and
  `contract_tree.kept-tree` check them, and `bench/sequences.cpp` measures
  `RankedList` against `std::list`, `TreapList` and `TieredVector`

- `CompetitivePolicy` (`Modification.h`), the recompute policy of the rule
  of ski rental on the work of a repair so far: the threshold \alpha \ell,
  \alpha = 1, 2 times the work of an oracle that knows the repair at most
  (3 with \alpha = 1/2 of `RatioPolicy`); with a `seed`, a threshold drawn
  at each query with the density e^x / (e - 1), e / (e - 1) times in
  expectation; with a trust `lambda`, the rule of Purohit, Svitkina and
  Kumar on a prediction of the repair learned by `record()` from the
  repairs that ended (`perEvent()`, `learnedRatio()`); it is `metered`,
  i.e., the observers poll it at each unit of the work of a repair, the
  damage included, with the work so far, and it saturates the queues of
  the observers whose computation from scratch reads the graph alone.
  `ReoptStats::running`, `RatioPolicy::saturate` and `saturation()`, and
  `work()` and `totalWork()` of the observers of `Reoptimization.h`, the
  work of a query and of all of them, that of a repair abandoned included.
  With `saturate` the queue of the shortest paths or of the assignment
  stops at the threshold of the policy, drops the later events and
  computes from scratch at the next query, with the cause
  `SCRATCH_BY_SIZE`; the forest and the maximum flow, which keep a copy of
  the graph, take every event, since building the copy again costs more.
  Theorem 14.6 and section 14.13.4 of the manual, the theory page of the
  graphs, appendix B.7 and the glossary say so, and the tests
  `reopt-competitive`, `reopt-metered` and `reopt-saturate` check it
  (since 0.2.0)

- `ADS::core`, the headers with the threads, libatomic and Highway alone, none
  of the optional backends (GMP, the CBLAS, Boost, Hurchalla, hwloc, libsais)
  that `ADS::ADS` links when they are found: Highway is linked as by `ADS::ADS`
  whenever it is on. It is installed and exported with the package, as its
  component `core`, which asked alone looks for no other backend, and as
  `ads-core.pc`, `@ads//:core` of Bazel and `dependency('ads-core')` of Meson;
  through it the headers of `ADS/interop/boost/` stop with an error that names
  `ADS::ADS`, by the macro `ADS_CORE_ONLY`. `ADS::ADS` is unchanged. Section
  1.10.3 of the manual describes it, the tests `core-target`,
  `core-target.libraries` and `core-boost`, and `use-core` of `packaging/test`,
  check it; the modules stay on `ADS::ADS` only
- `ADS_LEVEL_TAG` (`Contract.h`), the level of the contracts in the name of
  an inline function whose body checks one (the `abi_tag` of GCC and
  Clang, as the modes of hardening of libc++, nothing with MSVC), on every
  such function of the headers, so that each unit of a program keeps the
  checks of its own level; `cmake/ads_level_tag.py` writes it and checks,
  in the job `checks` of the CI, that every such function carries it.
  Section 1.7.1 of the manual describes it
- the tests `config-symbols`, which reads by nm the external symbols that both
  units of `config-units` define, those that the linker merges whatever the
  format of the objects (ELF, Mach-O, COFF), and finds no class of a backend
  outside its inline namespace, and `simd-dispatch-units` (`make
  test-dispatch`), which links a unit with the kernels chosen when the program
  runs and one with those of the flags of the compiler, sharing a `FastHash`
  and a `FlatHashTable< std::string , int >`
- the label `complexity` of `ctest`: the program `complexity`, one test
  per chapter of the manual, checks by counts the bounds that a count can
  show (the comparisons of the search trees, the skip list, the heaps, the
  sorts, the joins and the loser tree, the probes of the hash tables and of
  Brent's method, the steps of the union-find, the relabelings of the
  order-maintenance list, the blocks of `RootishArrayStack` and
  `BlockBTree`, the bits of the perfect hashes and of the succinct
  structures, the bytes of the bicriteria parse) at two or three sizes,
  against the bound and a stated tolerance; section 1.10.2 of the manual
  describes it
- the label `exhaustive` of `ctest`, with the CMake option
  `ADS_TEST_EXHAUSTIVE` and `make test-exhaustive`: `isPrime()` on every odd
  number below 2^32 against a sieve, which checks its table of 1024 hashed
  bases, and on windows of 2^22 odd numbers around the bounds of its sets of
  64 bits, run by the weekly workflow `exhaustive.yml`; sections 1.10.2 and
  17.8 of the manual describe it
- the limits of the widths, checked at every level of the contracts and not
  only below `NDEBUG`: `ADS_REQUIRE_LIMIT( c , what )`,
  `checkLimit( n , m , what )` and `narrow< U >( n , what )` of `Contract.h`
  throw `std::length_error` when a size exceeds the bits in which a structure
  stores it, and `detail::limitCap` lowers every such limit for the tests;
  `orderedBits( x )` of `RadixSort.h`, a key whose order is that of `<`
  (the key of `radixKey()`, one more for a negative number, so that -0 has
  the key of +0), made on the bits, so that `-ffast-math` keeps it. Section
  1.7.1 of the manual describes them, the programs `widths` and `fastmath`
  of the tests check them
- `Probing::prepare( m )`, which draws the permutation of the pseudo-random
  inspection for the size $m$ ahead of the searches, called by
  `OpenHashTable` when it takes a size; the rule of ADS for the arguments
  that alias the structure (a mutator reads an argument only before the
  first step that can move or free an item, or reads a copy), with the
  helper `detail::Kept` of `Contract.h` for the postconditions that read the
  argument after the change, and the program `aliasing`, which calls the
  mutators of the dictionaries, the sets, the containers with iterators and
  the heaps with an item of the structure under the sanitizer of addresses.
  Sections 1.7.1 and 7.5 of the manual describe them
- `SharedWorkPool` owning its queue: the constructor `SharedWorkPool(
  std::in_place , p , o , args... )` builds the queue from `args` and
  destroys it with the pool, `owns()` tells which form a pool is, and
  `HandleOrder` (`WORKERS_FIRST`, the order of the constructor on a queue,
  or `SEED_FIRST`) is the order in which the pool takes the handles, which
  fixes the random draws of each handle of a `MultiQueue`, so that a run
  with one worker repeats the one of a program that took the first handle
  for itself. Section 24.16 of the manual says so, the test
  `engineered_runtime.work-pool-owning` checks it
- `atomicMin()` and `atomicMax()` of `concurrent/AtomicMinMax.h`, the store
  of a value into a `std::atomic` or a `std::atomic_ref` if it is below
  (above) its value, under `std::less<>` or an order given, which returns
  whether it stored, with no write when the value does not improve;
  `Incumbent` of kind `atomic` with no payload and the shortest paths by
  steps use them. `SpinBarrier` of `concurrent/SpinBarrier.h`, the barrier
  of n threads by the sense reversal, whose waiters back off by `Backoff`,
  with a completion run once per phase by the last arrival. `Stopwatch` of
  `Stopwatch.h`, the time since a start on the steady clock. `kCacheLine`
  of `memory/Prefetch.h`, the 64 bytes of a line of the cache, the one
  constant by which `MinBoard`, `Incumbent`, `StealablePriorityQueue`,
  `StealingFrontier`, `SharedWorkPool` and `WorkStealingDeque` keep the
  data of different threads apart. Sections 5.9, 24.10 and 24.16 of the
  manual say so, the tests `engineered_runtime.atomic-min-max`,
  `spin-barrier` and `stopwatch` check them
- `BoolSet::intersects()` and `BoolSet::intersectionSize()`, whether two
  sets meet and how many items they share, with no set made, and
  `FixedBoolSet< W >`, the boolean vector of W words held in the object, a
  trivially copyable value with no size kept, combined in place by `&=`,
  `|=`, `-=` and `^=`. Section 10.2 of the manual says so, the tests
  `ordered.bool-set-words` and `bool-set-fixed` check them
- the witness of the calls of `run()` on every executor, at the level 3 of
  the contracts: each call waits before its body until all have begun, and
  after `ADS_RUN_WITNESS_MS` milliseconds (10000 by default) the run makes
  no more bodies and throws `contract_violation` instead of waiting forever
  for calls that cannot begin (e.g., on a pool whose workers are not idle);
  below the level 3 it costs nothing. Section 25.5 of the manual says so,
  the test `engineered_runtime.run-witness` checks it
- the groups of tasks, `task_group` of `ThreadPool`, `TBBExecutor`,
  `OpenMPExecutor` and `Sequential`, and the concept `TaskExecutor`
  (`Executor.h`) that they model, which `FastFlowExecutor` does not:
  `run( f )` hands a group one task, `f()` or `f( token )` with the
  `std::stop_token` of the group, from any thread or task, and returns its
  index; `wait()` makes on the calling thread the tasks of the group that
  no thread has begun, and no other task, and throws again the first
  exception of a task, which stops the group as in `bulk()`; `wait_any()`
  returns the index of the first task returned, each once, and `npos` when
  none is left, without stopping the others; `cancel()` stops the tasks not
  begun and sets the token of those running. On the pool a group takes no
  slot, its lock is held only to link a task or a group, and the memory of
  its tasks comes from `ConcurrentPoolResource`; a wait inside a task of
  its own group is refused at every level of the contracts. Section 25.16
  of the manual (Algorithm 25.42, Lemma 25.40) describes them, the tests
  `engineered_runtime.task-group*` check them
- `FlatHashTable::max_size()`, the most pairs of a table, past which
  `reserve()`, the constructor and an insertion throw `std::length_error`;
  the guarantees under exceptions of the hash tables and of the trees,
  stated in their headers and in Tables 7.3 and 8.12 of the manual; and the
  harness of the faults of the tests, `test/Faults.h` (items whose copies or
  moves throw at the k-th call, a hash, an equality and an order that do,
  an item with no default constructor, an allocator that fails at the k-th
  allocation and counts them, and `sweep()`, which runs an operation for
  every k), with the program `engineered_exceptions` that runs it on the
  containers below

- the seeds of the randomized structures, in `RandomHashing.h`:
  `processSeed()`, the seed of the process, read from the variable `ADS_SEED`
  of the environment or drawn at random at its first use,
  `setProcessSeed( s )`, which fixes it, `instanceSeed()`, a distinct seed
  for each call drawn from it, which is the default seed of the treaps and
  the skip lists, and `processHashSeed()`, the default seed of `FastHash`
  (see Changed); the benchmarks set the
  seed of the process to their option `-s` and write it to the standard
  error. Section 1.5.4 of the manual describes them, the test
  `hashing.fast-hash-keyed` checks them
- `HashKey`, the 39 words of the products of `hashBytes()`, drawn from a seed
  by SplitMix64 or `HashKey::published()`, the constants of before; the
  overload `hashBytes( p , n , seed , key )`; `FastHash( s )`,
  `FastHash::published( s )`, `FastHash::fixed()`, `seed()`, `isPublished()`
  and `operator==`; `PersistReader::format()`, the version of the format of
  the file that is read. Sections 7.3.6 and 23.7 of the manual describe them
- one exception contract for the concurrent structures, the channels, the
  mailbox and the pool: when a function of the user, a constructor, a copy, a
  move or an allocation throws, no thread waits for ever, no object is
  destroyed twice or used after its destruction, and an item handed to a
  function that throws counts as handed, as those before it, while the others
  stay in their order; a batch is pushed whole or not at all. Section 24.2 of
  the manual states it with the table of what each structure does, each
  header and the section `theory_concurrent_exceptions` of the theory too;
  the tests `exceptions-*` (the label `exceptions` of ctest) make each case
  throw on an item that aborts at a second destructor. With it come
  `MPSCQueue::consume( f , n )` and `MPSCInbox::consume( f )`, which call f
  on the items in place, `MPSCQueue::Producer::pushMany( first , n )`, all
  the items or none by one store, `WorkStealingDeque::reserve( m )`, the room
  of m pushes at once, and `MultiQueue::Handle::pushAll( first , last ,
  placed )`, which tells how many pairs it put also when a copy throws
  (sections 24.3, 24.4, 24.5 and 24.9)
- `ADS::malformed_input` and `ADS_REQUIRE_INPUT( c , what )` in
  `Contract.h`: a third class of checks, on the bytes or the text that a
  decoder or a reader takes from outside the program, evaluated at every
  level of the contracts, `NDEBUG` included; `malformed_input` derives from
  `contract_violation`, so that the code that caught the preconditions these
  checks were still catches them. Section 1.7.1 of the manual (Table 1.2)
  gives the rule that sorts a check into a class and its cost, Table 21.9
  lists the checks of each decoder; the program `engineered_hostile`, at the
  level 0 of the contracts, gives every decoder its codes cut at every
  length, with bits flipped and replaced by random bytes, which must decode
  or throw `malformed_input` (run under the sanitizers of addresses and of
  undefined behaviour)
- the test `engineered_lemon.lemon-warm-differential`, which checks every
  warm path of the shim of abLEMON against a run from scratch on random
  streams of changes, after each change the problem type, the total cost
  and the certificate of the warm run (a feasible flow and optimal
  potentials, a cut that proves infeasibility, a cycle of negative cost on
  arcs of infinite bound): the four minimum cost flows on integers and on
  doubles, with parallel arcs, arcs of infinite upper bound, bounds set to
  and from infinity, supplies whose sum is not zero, runs that fail in
  `init()` and `runWarm()` repeated with no change, `Preflow` on changes of
  the capacities, and `MinCostFlowObserver` on `CostScaling` and on
  `NetworkSimplex`; the tests of `engineered_lemon` have the ctest label
  `lemon`, that one also `differential`, and the job `interop` of the CI
  runs `ctest -L lemon` on abLEMON with its warm starts
- The certificate of the maximum flow of `FlowNetwork`
  (`include/ADS/graph/MaxFlow.h`, section 14.10.3 of the manual): after
  `maxFlow( s , t )` the network keeps the nodes S that s reaches in the
  residual network and those T that reach t, each computed by a visit at its
  first need (S from the last levels of `DINIC`), and tests each arc that
  enters the residual network against both (Picard and Queyranne): an arc
  from S into T drops the certificate, any other grows S or T by the nodes
  that it joins, in the arcs of those nodes; `certified( s , t )` tells it in
  O(1), and `maxFlow( s , t )` then returns 0 at once instead of a visit of
  the side of s, while the push-relabel skips that visit when an arc into T
  dropped it; `certify( s , t )` takes the flow of another solver given by
  `assignFlow()`, `sourceSide()` and `sinkSide()` give the two sides,
  `certificateScans()` counts the arcs scanned by their visits, `minCut( s )`
  copies S while it is the set of the nodes reached, and
  `MaxFlowObserver::network()` gives the network of the observer. On 256
  random changes of a capacity of the networks of `bench/flows` at 10^4
  nodes, callgrind counts 0.37 (rmf), 0.77 (grid) and 0.62 (a unit
  matching) of the instructions of the warm `DINIC`, 0.71, 0.95 and 0.87 of
  those of the warm push-relabel; `engineered_dynamic.max-flow-certificate`
  checks the certificate against networks built again over 400 seeds
- `FlowNetwork::rebalanceVisits()`, the visits in breadth made by the
  routings of what `setCapacity()` leaves; `DisjointSets::add()` and
  `grow( k )`, which append singletons to the union-find (an online Kruskal
  over a growing graph, the closed set of a search), and `Union::REM`, the
  splicing of Rem as a policy of `DisjointSets` on its `int` elements, with
  `add()` and `grow()`, and the same `add()` and `grow( k )` in
  `RollbackUnionFind`, whose constructor and `reset()` take a size of any
  integer type checked against 2^31 - 1, and in `RemUnionFind`, whose
  constructor checks the size before it allocates; the hashed
  `UniqueQueue< T , D , Hash >`, which
  keeps the position of each item in a `FlatHashTable`, so that
  `enqueue()`, `contains()` and `dequeue()` take O(1) expected time instead
  of a scan; the move assignment of `SkipList`. Sections 4.6, 7.9.1, 11.4
  and 14.10.3 of the manual describe them, the tests
  `engineered_graph.union-find-grows`, `ordered.rem-union-find`,
  `engineered_dynamic.rollback-union-find`, `beyond.unique-queue-hashed`,
  `ods_trees.ods4.2.skiplist-sset` and `contract_graph.max-flow-rebalance`
  check them
- the correctness arguments of the second pass of the insertion of
  `AdaptiveRadixTree` and of the window update of `multisequenceSplit()`,
  in sections 7.10.3 and 25.7 of the manual (Lemma 25.13 (i))

- the completeness and the order of the events of the event layer: (i) an
  observer that declares `static constexpr bool view = true` (the concept
  `mod::view`) hears each kind of event of its structure that it has no
  `on()` for as `Rebuilt` (but the kinds of no effect and those it lists in
  `ignores_modifications`), and one that has no `on( Rebuilt )` does not
  compile, so that it can no longer miss a change; `FenwickObserver`,
  `LemonMirror` and `NetworKitMirror` are views; (ii) `mod::Linearization`,
  by which a structure (`static constexpr mod::Linearization
  linearization`) has the net events of each of its batches sent to every
  observer the erasures first or the insertions first, a valid history when
  the states that it allows are closed under subsets or supersets;
  `LinkCutTree` declares `ErasuresFirst`; (iii) `mod::Timing`, by which an
  emitter that tells an erasure before the item leaves declares
  `erasure_timing = mod::Timing::Before` (`LemonTap`), and an observer that
  reads the structure at an erasure declares the time it assumes by
  `reads_erasures`, checked when it is attached. Section 1.13 of the manual
  describes them, with a table of what each observer of the library does on
  each event, and the tests `engineered_modification.mod-view`,
  `mod-erasure-timing` and `engineered_emitters_forest.emit-linkcut-order`
  check them
- `parallel_arcs` of `StaticGraph` and of `FromBGL` (on a multigraph of
  Boost.Graph), by which the observers of `Reoptimization.h` know that two
  arcs may join the same nodes. Section 14.13 of the manual says so
- the model-based tests of the subject of the event layer,
  `engineered_model.model-array` and `model-blocks` (label `model` of
  ctest, run longer under the sanitizers in CI): random sequences of
  changes, batches, mutes, attachments, `Keep::Detach`, guards of `as()`,
  observers that throw and rollbacks of `UndoLog`, checked after each step
  against the structure itself; `Batch::reverts()`, whether
  `rollback()` may be called; and `mod::commute_items`, the commutation
  of a `Pending` of events of items alone, which the runs of the batches
  follow, so that a kind that commutes with every event of items costs no
  test there
- `persistCount( n , per , unit , plus )` in `Persistence.h`, the count
  $\lceil n \cdot per / unit \rceil + plus$ in exact arithmetic, none if it
  does not fit in 64 bits, and `requireSize( s , c , what )` on every
  archive of `persist()` (the reader, the writer, those of cereal and that of
  the arrays of the Python bindings), which
  rejects a file unless the size $s$ of a member equals the count $c$; the
  depth `Verify` of the checks of a mapped file, `restoreMapped( p , v )`
  with `Verify::sizes`, `Verify::checksum` or `Verify::deep`, the last of
  which also checks the items by `persistAudit( x )`, the audit of the
  structure in $O( n )$ time; the members `persistAudit()` of `RankSelect`,
  `CompactRankSelect`, `InterleavedRankSelect`, `TinyRankSelect`,
  `RRRBitVector`, `EliasFano`, `PartitionedEliasFano`, `LAVector`,
  `TritArray`, `WaveletMatrix`, `HuffmanWaveletTree`, `LoudsTree`, `BPTree`,
  `BalancedParentheses`, `JacobsonTree`, `K2Tree`, `BVGraph`,
  `EliasFanoGraph`, `MoveStructure`, `FMIndex`, `HuffmanFMIndex`, `RIndex`,
  `MoveRIndex`, `PGMIndex`, `CompressedPGMIndex`, `StaticGraph`,
  `CsrMatrix`, the quotient filters, `GrafiteFilter`, `BucketingFilter`,
  `MementoFilter`, `MinHashSketch` and the perfect hash functions; and
  `RankSelect::selects( b )`, whether the select of $b$ is built. Sections
  21, 22 and 23.7 of the manual describe them, the tests
  `engineered_hostile.hostile-files-*` check every persisted structure on
  its files cut, with words set to the counts that wrap and with bits
  flipped, under the sanitizers of addresses and of undefined behaviour
- `CITATION.cff`, the metadata by which a work cites ADS (its title, its
  author, its version and its license), from which GitHub gives the entry in
  APA and BibTeX, and the section Citing of the README with the BibTeX
  entry; the steps of a release in `packaging/README.md` move its version
  with the tag, and section 1.10 of the manual says so
- `RecordWriter::emplace()`: a record of the buffer whose bytes are all 0,
  padding included, that the caller fills in place, so that the padding of a
  record goes to the file as 0 instead of the bytes that `push()` copies from
  the memory of the caller (which Valgrind reports at the write); a full
  buffer is written at the next call, not at this one. Section 23.6 of the
  manual describes it, the test `engineered_external.record-writer-emplace`
  checks it
- `PointerTable::clear( hashes )`: given the hashes of all the objects, it
  empties only their places, each found from the first place of its hash
  (past the empty places that the objects before may leave), so that a table
  emptied after a few insertions costs them instead of all its places, as a
  search repeated many times on few states does; with hashes that are not
  those of the objects, and on the places of Boost, it is `clear()`. Section
  7.6 of the manual describes it, the test
  `engineered.pointer-table-clear-hashes` checks it
- `PointerTable` with places as many as its objects need: the policy
  `WithPlaces< L , P , ExactSize >` (the third parameter, `PowerOfTwoSize` by
  default, keeps the power of 2) gives `slotsFor( n )` =
  max(16, ceil(10 n / 7)) places, so that a table built or reserved with it
  holds n objects at the load 7 / 10, and takes the first place of a hash
  by the reduction of Lemire (2019) of the top 32 bits of its Fibonacci
  product; past the load the table grows to the least power of 2 at least
  3 / 2 of its places, after which, as when it is built with a power of 2,
  it is the table of `PowerOfTwoSize`; on the places of 16 and of 8 bytes,
  never on those of Boost. Section 7.6 of the manual describes it, the test
  `engineered.pointer-table-exact` checks it
- the cells of `bench/modifications.cpp` time an emission through a relay at
  the depths three and four as well (`Relay depth 3 Static 1`, `Relay depth 4
  Static 1`, on a chain of blocks of any depth that replaces the one of depth
  two), and count, on the case `payload 8`, the copies of an event of a client
  that holds its values on the heap on its way to the root of a chain of
  depth 0 to 4; section 1.13 of the manual says that a relay wraps an event
  by value, and section B.1 lists the new cells
- The graph classes of ADS tell their changes themselves: `ArrayGraph< W ,
  Policy >`, `StaticGraph< W , L , Policy >` and `ListGraph< W , T , Policy >`
  take a subject policy as their last template parameter, `NoObservers` by
  default, with which each change compiles to the code of the graph with no
  observer (the new functions of `bench/zerocost.py`, which compares their
  code with that of the default graphs by the names with the policies left
  out), derive from `mod::Observed` and hold their subject as a
  `SubjectMember`, with a constructor that takes the static observers and an
  `attach()` of either form of observer; `setWeight()` tells `WeightChanged`,
  `insertNode()`, `insertEdge()`, `deleteEdge()` and `deleteNode()` of the
  list the events of `ObservedGraph`, each after its change, and the events
  are the list `RebuildableGraphModifications< W >`, those of the graph and
  `Rebuilt`, which an assignment (and a load of `StaticGraph`) tells.
  `mod::Arc< S >`, the handle of the events of an arc, with
  `mod::key_attribute< H >` (`Key` by default, `Cost` for an arc), by which
  the rule (1.15) composes the key of an insertion or of an erasure with the
  changes of that attribute; `ArcRaised< W >`, `ArcLowered< W >`, `NodeKey`
  and `GraphEvents::REBUILT`; `EventQueue::effects()`, the union of the
  effects of the events queued and their counts by effect, which the
  statistics given to the policy at a query carry. The tests
  `engineered_dynamic.graph-coalesce-previous`, the coalescing against the
  rule of the graphs before on random histories, and
  `engineered_dynamic.graph-emitters`, and the graphs in the tests of the
  rules of the emitters; sections 14.3, 14.4.1, 14.13.1, 14.13.2 and 14.13.4,
  Tables 1.5 and 1.9 and section 1.13 of the manual, Lemmas 14.60, 14.61 and
  14.68, and Lemmas 12, 13 and 17 of the theory pages restated on the new
  events

- `mod::ClassSummary< Classify , B >`, a summary of `Pending` that keeps,
  besides the effects of ADS and their counts of `EffectSummary`, the
  classes of a client, given as bits by the functor `Classify` for each
  event of the list, with their union and the number of the events in each
  of the first `B` classes, by one more OR and one increment per class of
  the event; the functor may hold a state, which a new constructor of
  `Pending` (with the summary as its fifth argument) takes and `take()`
  keeps, and `summary()` gives the summary also to be changed. With
  `NoSummary`, the default, nothing changes. Section 1.13.4 and Table 1.5
  of the manual, the export of the module, and the test
  `engineered_modification.mod-directions`

- One name per operation on every subject: `tell( e )` and
  `tell( e , undo )`, which send an event as `emit()` does, and
  `wants< E >()`, whether an event told now goes anywhere (someone wants it
  and no mute is open), on the subjects of `NoObservers`, of `Static`,
  `Dynamic` and `Both`, of an inner block (`Relay`), as `SubjectMember` had
  them, which now also has `tell( e , undo )`; `emit()` and `live()` (the
  test that disregards the mutes) are kept as their synonyms, so that a
  structure is written alike whether it holds its subject or a
  `SubjectMember`. Section 1.13 of the manual, and the tests
  `engineered_modification.mod-policies` and `mod-subject-member`

- The capabilities of the open lists of the incremental searches: a shift
  policy, the last template parameter of `DaryHeap`, `IndexedDaryHeap` and
  `BucketQueue` (its first key), `NoShift` by default, with which each is
  the queue it was (the offset an empty member, the same layout), and
  `ShiftKeys< Proj >` of the new header `priority/KeyShift.h`, with which the
  queue stores each key less an offset, adds it to every key that it gives
  (`top()`, `pop()`, `key()`, `topF()`, the events, a copy instead of a
  reference where it gave one, and an optional instead of a pointer from
  `secondTop()`) and moves it by `shift_all( delta )` in O(1), modeling
  `shiftable_keys`, with `offset()`, and `Shifted< Key , K >` in the events
  of the indexed heap and of the bucket queue when the keys shift;
  `drop_if( pred )` on `DaryHeap` and `IndexedDaryHeap`, the items that a
  predicate selects removed in O(n) by one pass and one construction of
  Floyd, with their number, the indexed heap telling `Erased` for each id
  removed after the whole change and then `Rebuilt` to an observer of
  `Relocated`, and the concept `filterable`; `IndexedHeapPair` forwards the
  shift policy to its two heaps, with `shiftKeys()`, `shiftBounds()`,
  `shift_all()` and `drop_if( pred )` on the id, its key and its bound. The
  test `heaps.open-list-shift-drop`, the shift and the pops against a heap
  built on the keys shifted and `drop_if()` against a filter of the content,
  with the events and the concepts, sections 9.4, 9.5 and 9.9, section 1.14,
  section 1.15.1 and Tables 1.5, 1.8 and 1.9 of the manual

- No allocation per batch in the steady state: a subject keeps from one
  batch to the next the engine of the runs of the rule (1.15), the vectors of
  its flush (the net events, the events of the kinds that an observer wants
  and those put in order for an observer with `erasures_first`, which
  `deliverGroup()` of the static and dynamic parts now takes from the
  subject) and an arena of chunks of bytes into which a batch copies the
  handles of its bulk events and permutations when they are trivially
  copyable (a vector held by a shared pointer as before otherwise), made one
  chunk of their total size at the end of each batch; `shrink()` of the
  subject (and of `NoSubject` and of the relay, which forwards it to the
  root) and of `Pending` gives the memory back. A batch closed by an observer
  on the same subject while it sends uses vectors of its own. The coalescing
  of a tree of blocks and the rules that a list writes itself still return a
  new vector per batch. The test `engineered_modification.mod-no-allocation`,
  a counting global `operator new` around 1000 batches of the same shape with
  one static and one dynamic observer, no allocation after the first, and
  section 1.13.4 of the manual

- One engine of consolidation for the typed modifications: `Pending` takes a
  composition of one of two forms, the two events composed into one or into
  nothing, as before, or, when it declares `static constexpr bool chains =
  true` (the concept `mod::chain_composition`), each event pushed on a chain
  of the net events of its key (`mod::Chain< L >`, a `SmallVector` of up to
  two events inside itself), the first event of a key and an event with no
  key pushed on an empty chain; `coalesceByKey()` takes either form, and the
  rule (1.15) of the batches, which reduces each run of events of items by a
  holder keyed by the handle with the composition of the rules and
  `commute_all`, and the coalescing of a tree of blocks, which groups the
  events by a holder keyed by the block whose composition appends each
  event, are written on it, with the same results as before and the same
  signatures; Lemma 1.21 of the manual is proved once for the holder, with
  `coalesceByKey()`, the rule of the batches and the grouping of the blocks
  as its instances, and Lemma 1.22 and the proof of Lemma 1.19 cite it. The
  tests `engineered_modification.mod-engine`, the rule of the batches against
  a reference written apart from the engine, `coalesceByKey()` with the
  composition of the chains and an online `Pending` against it, and, on a
  domain with barriers, a composition of two events against the same written
  as a chain, with `commute_listed` and `commute_all`, on random histories,
  and `engineered_blocks.mod-tree-engine`, the coalescing of a tree of
  blocks against a grouping by a linear scan

- `BTreeMap` and `FlatHashTable` tell their changes through a subject
  policy, a last template parameter that is `NoObservers` by default, with
  which each is the map it was, a partial specialization with no subject,
  so that a spelling of the type written before keeps its meaning and its
  code: with another policy the map derives from it, as a protected base,
  and sends `Inserted` and `Assigned` from `insert()` (and `Inserted` from
  `try_emplace()` of the table), `Erased` from `remove()` and `erase()`,
  `Cleared` from `clear()` and `Rebuilt` from `build()` of the B+-tree and
  from `swap()`, each after its change, with `prepare()` before it, the
  strong guarantee of `emit( e , undo )` and the rule of the copies of
  `mod::SubjectMember`; its `find()` gives a constant value. The table with
  a policy is defined by `Modification.h` (in
  `dictionary/impl/ObservedFlatHashTable.tpp`), since the subjects keep
  tables of their own. The tests `emit-btreemap` and `emit-flathash`, the
  two maps in `rule-after` and `rule-copy`, the functions of the insertion
  and of the removal with a static observer that wants only `Cleared`
  compared byte for byte with those of the maps with no observers by
  `bench/zerocost.py`, and sections 7.6 and 8.11.3 and Table 1.9 of the
  manual

- `as( s , o )` and `as( s , id )`, guards of RAII (`Unheard< S , O >`)
  under which the changes of the structure s are not told to one observer, the
  static observer o or the dynamic one of number id, and are told to all
  the others as before, out of a batch and in one: an event collected in a
  batch is tagged with the observers kept when it was collected, and at the
  close each observer kept from some event receives the net effect of the
  events it may hear, the others that of all; the concept
  `mod::inhibitable` (`static constexpr bool inhibitable = true`), by which
  a static observer takes a bit of its subject, while the other static
  observers are tested for nothing and a dynamic observer kept has its mask
  set aside; an observer kept is not audited. Section 1.13 and Remark 1.1
  of the manual, and the test `rule-as` of `engineered_emitters_rules`

- `mod::Observed< Self >`, the base with no data of every structure that
  tells its changes, which writes once the members by which a client reaches
  its subject: `subject()`, and `attach()` and `detach()` when the subject
  takes observers at run time; the subject stays the member `f_sub`, a
  `mod::SubjectMember`, so that the rule of the copies is unchanged, and the
  base, empty, changes neither the layout nor the code of the changes. The
  emitters `IndexedDaryHeap`, `WorkingSetHeap`, `DialQueue`, `RadixHeap`,
  `BucketQueue`, `ObservableArray`, `BTree`, `DenseHashMap`, `PointerTable`,
  `BasicRoaringBitmap`, `DisjointSets`, `LinkCutTree`, `GridGraph`,
  `ObservedGraph`, `ObservedMap` and the handles of `ConcurrentBTreeMap`
  derive from it, with every member they had (`ObservedMap` gains the
  constant `subject()`), and section 1.13 of the manual says why the subject
  is a member and not a base

- `mod::Changed< A , H , V , Dir >`, the change with its directions as a
  fourth parameter (both by default, so that `Changed< A , H , V >`,
  `Assigned` and `KeyChanged` are the same types as before), and its
  aliases `mod::Raised< A , H , V >` and `mod::Lowered< A , H , V >`, whose
  static `effects` is their one direction; the inverse of a rise is a fall,
  and the coalescing of a batch composes the changes of one attribute of an
  item whatever their directions into the change of the net direction (into
  `Raised` or `Lowered` when the list has them), and an erasure followed by
  an insertion of one item into the change of its key or of its value by
  its direction
- `mod::effects( e )`, the effects of an event at run time (its direction
  when it has one, its static mask otherwise, the direction checked to be a
  subset of the mask at the level of the audits), and the concept
  `mod::directed< E >`, of the events with `direction()`, which the summary
  of a batch reads
- the summary of a `Pending`, its sixth parameter: `mod::NoSummary` by
  default, and `mod::EffectSummary`, the union of the effects of the events
  pushed since the last `take()` and their counts per effect, as the `Group`
  of a batch has them, which `summary()` gives and `take()` empties; a
  client derives from it to add a classification of its own

- `mod::commute_traits< L >`, by which a list of events declares once which
  of its kinds commute (`commutes< X , Y >`, read in either order, so that a
  table may give one half), `mod::commutes_v< L , X , Y >`, which reads it
  (with no declaration, two events of items commute and no other pair does),
  and the commutations `mod::commute_listed` and `mod::commute_all` of
  `Pending` (its fifth parameter), of `coalesceByKey()` (its last argument)
  and of `mod::pending()`; `Pending::take( out )`, which moves the net events
  to the end of a vector, and `Pending::reserve()`, the room for the net
  events of a number of events

- `mod::commute_by< P , B >`, a commutation of `Pending`, `coalesceByKey()`
  and `mod::pending()` decided at run time: the table `B` (`commute_listed`
  by default, or `commute_items`) first, and the predicate `pred( x , y )` on
  the two events only for the pairs of kinds that the table stops, asked on
  the net events held after the slot of the key, so that a barrier between
  two kinds is lifted case by case with no kind per case; the predicate is
  symmetric, which the holder checks at the level of the audits. The concept
  `commute_policy` accepts it and `mod::commute_predicate< P , L >` says that
  `P` is a predicate on two events of `L`; a holder with a table keeps its
  code and its cost. Section 1.13 of the manual gives its formal statement,
  and the test `engineered_modification.mod-commute-by` checks it against the
  tables on random histories

- `Incumbent< V , Payload , Better >` of `concurrent/Incumbent.h`, the best
  value of a parallel search under the order `Better` (`std::less` by
  default), offered by many threads and read by all: a loop of
  compare-and-swap and relaxed loads when `std::atomic< V >` is free of
  locks, the seqlock of `detail::PublishedValue` written under the lock
  when V is trivially copyable but its atomic would take one, and a value
  under the lock otherwise (`incumbent_kind`), with a payload of any type
  changed by the function of each offer that stores its value, under the
  lock and right after the store (the stores of the atomic kind with a
  payload are made under the lock too), so that the function sees every
  value stored, once and in the order of the values, and read once the
  workers have been joined; the value on a line of cache of its own and the
  lock and the payload from the next one; the test `incumbent` of
  `engineered_runtime`, the exports in the module `ads.advanced`, and
  section 24.16, Algorithm 24.21 and Lemma 24.50 of the manual, whose (ii)
  states the order of the calls (the
  discussion and the exercises of chapter 24 renumbered 24.17 and 24.18)
- the concepts `WorkPool`, `ChoosingWorkPool` and `BatchWorkPool` of
  `concurrent/WorkPool.h`, the pools of the open pairs of a parallel
  best-first search indexed by the worker (`push( w , k , x )`, or `push(
  w , k , b , x )` with bounds, `seed( k , x )` for a thread that is not a
  worker, `pop( w )`, `minBound( w )`, the least key when the pairs have no
  bound, `size( w )`, `empty( w )`, `drain( w , f )`, `leftovers( f )`, and
  `pop( w , choose )` and `pushAll( w , first , last )` as capabilities),
  with the termination left to the scheme, and `SharedWorkPool< Q >`, the
  adapter by which a `MultiQueue` (whose `pushAll()` takes one lock for a
  batch) or a `LockFreePriorityQueue` models them through a handle per
  worker and one more for `seed()`, which one thread that is not a worker
  may call at any time; `StealingFrontier` models them by the members it
  gains (`Key`, `Item`, `bounded`, `minBound( w )` without bounds, `size(
  w )`, `empty( w )`, `pushAll()`, which publishes the least bound once,
  and `seed()`, into the queue of the worker 0 while no worker runs),
  `StealablePriorityQueue::minKey()` and
  `MultiQueue::minKey()` are added, and `detail::PublishedValue` moves to
  `concurrent/impl/PublishedValue.tpp`, with no interface changed; the
  test `work-pool` of `engineered_runtime`, which runs one search on the
  four pools through the concept on every executor, the exports in the
  module `ads.advanced`, and section 24.16 of the manual
- the tree of blocks of `Modification.h`: `mod::Inner< Tag , E >`, the
  event `E` of the inner block of tag `Tag` (with its index `at` when
  `Tag::indexed` names an array of blocks), whose role, effects, direction
  and inverse are those of `E`, with `concern_of`, the list of the tags from
  the outer structure to the block where the change happened, `origin()`
  and `origin_t`, `inner_v`, `indexed_v`, `inner_t< Tag , L >` and
  `concat_t` for the lists of an outer structure; the policy
  `Relay< Out , Tag , P >` of an inner structure, which sends each event
  that the outer structure declares and may want to its subject `Out` as
  `Inner< Tag , E >`, tells the observers of `P` at once (the translation
  of the events of a block into those of the outer structure), and is the
  empty subject of `NoObservers` when the outer structure wants none of
  them, so that the block compiles to its plain code; `mod::Link` and
  `mod::link()`, the outer subject with the index of a block; the batches,
  the channels and the mutes of a tree held by its root, which coalesces
  the events of each block apart, by the traits of the list of the block,
  in the order of the first events of the blocks; `Subject::discard( m ,
  drop )`, the events of one block dropped from a batch; `mod::Unwrap` and
  `NotifyFrom`, the adapters by which an observer of an inner structure
  (e.g., `ShortestPathsObserver` or `TableHeap`) is attached to the outer
  one; the tests of `engineered_blocks`, the cells `modifications relay` of
  `bench-modifications`, the workload `relay` of `bench/zerocost.py`, whose
  code the job bench of the CI compares with that of a plain vector by its
  new options `--only`, `--asm` and `--strict`, the exports in the module
  `ads.advanced`, section 1.13.1, Figure 1.11, Algorithm 1.8 and Lemmas 1.17
  to 1.19 of the manual (the later lemmas, algorithms and formulae of
  chapter 1 renumbered), and the tree of blocks in the theory of the
  modifications
- `mod::Pending< L , KeyOf , Compose >` and `mod::pending()`, the queue of
  an observer consolidated online into the net event of each key, as
  `coalesceByKey()` does at once, with the early cutoff of a key whose
  events compose into nothing and `take()` in the order of the first
  events (`mod::Order::First`) or of the keys (`mod::Order::Keys`);
  `effects` and `byEffect` of `mod::Group` and of `ReoptStats`, the union
  of the effects of the net events of a batch and their counts per
  effect, which a policy sees at the close (`early( o , k , g )` of the
  adapters takes the group), and `EffectsPolicy< P >`, from scratch at
  the close of a batch with an effect outside `repairs`; the concept
  `mod::erasing_first`, an observer with `erasures_first` that receives
  the erasures of each run of a batch first and its insertions last;
  `mod::Derived< E , S >`, `mod::derive()` and `mod::provenance_t`, an
  event of a translator with its source; `now( e )` of `Subject`,
  `SubjectMember` and the empty subject, the immediate path of the events
  of the progress of an algorithm, outside batches and mutes, a call of a
  static monitor with no mask counted as a delivery, whose code
  `bench/zerocost.py` shows next to that of the call by hand; the tests
  `engineered_blocks.mod-tree-provenance`, `mod-tree-pending`,
  `mod-tree-effects` and `mod-tree-roles`, section 1.13.4, Algorithm 1.10
  and Lemmas 1.21 and 1.22 of the manual (the later lemmas and algorithms
  renumbered)
- the observers of one inner block, attached through the root by its tag
  and its index (`attachAt< Tag >( i , o )`, `attachAtVia()`,
  `detachAt()`, `attachedAt()`), kept by the root in a table of slots by
  index (`BlockSlots`), so that an event of a block reaches the observers
  of that block alone by one probe, at once and as the net effect of the
  block at the close of a batch; `mod::UnwrapAt< Tag >`, the adapter that
  gives each event of a block with its index, `o.on( e , at )`; the
  liveness of a block at any depth by one load of the word of the root
  (`rootWord()`, the masks of the dynamic observers and of those of the
  blocks) with the static observers on the path decided at compile time;
  the order by height at the close of a batch, the inner blocks before the
  structure itself, when a block has translators (the glitch-free order of
  FrTime of Cooper and Krishnamurthi); the tests
  `engineered_blocks.mod-tree-per-block` and `engineered_blocks.mod-tree-live`,
  the cells `rows` of `modifications relay`, and DBSP of Budiu et al. and
  FrTime in the bibliography
- `DynamicTranslator< Base , S , Fallback , R... >` and `translator()` of
  `Modification.h`, the translator of the objects of a hierarchy of classes
  with a virtual base (e.g., the changes of another library) into the
  events of the subject `S` by a table of rules, `mod::Rule` and
  `mod::rule< D >( f )` (the class found by `dynamic_cast`) or
  `mod::rule< D >( is , f )` (by a test of the client on the base, e.g., a
  type id), the first rule that classifies an object giving its event and
  `Fallback`, `Rebuilt` by default, the others, with `unclassified()`, and
  the groups of the client told as batches of `S` (`ADS::batch()` on the
  translator, `translate( first , last )`); the events at each step of an
  algorithm (e.g., the expansions of a search told to a monitor) through
  `SubjectMember`, at no cost with `NoObservers` and `Static<>`; the tests
  `engineered_blocks.mod-tree-steps` and `engineered_blocks.mod-tree-dynamic`,
  the cells `modifications steps` of `bench-modifications`, the workload
  `hook` of `bench/zerocost.py` checked by the CI, the exports in the
  module `ads.advanced`, sections 1.13.2 and 1.13.3, Algorithm 1.9 and
  Lemma 1.20 of the manual (the later lemmas and algorithms renumbered)
- `SubjectMember< Policy , L >` of `Modification.h`, the subject of a
  structure that is copied as a value (e.g., the model of a problem that a
  search copies): a copy, made or assigned, has no observer, `wants< E >()`
  tells whether an event built now goes anywhere and `tell( e )` emits it,
  both compiled to no code with `NoObservers`, which `bench/zerocost.py`
  checks on `zc_none_member_ref` and `zc_static_excl_member_ref`; and
  `coalesceByKey< L >( B , key , compose )`, the net effect per key of the
  events of a batch in the order of the first event of each key, the
  composition of two events of a key giving an event of any kind of `L` or
  none when they cancel, on which a structure writes its `coalesce_traits`;
  the tests `engineered_modification.mod-subject-member` and
  `mod-coalesce-by-key`, the exports in `ads.advanced`, and Propositions
  1.1 and 1.2 of the manual
- `prefetch( d )`, `prefetch( d , f )`, `bytes()` and `cellBytes()` of
  `BucketQueue`, the prefetch of the first items of the list of `top()`
  (the objects they point to, or what `f` asks for an item that is an
  index) and the memory of the queue, with cells of 8 bytes for an item of
  4; `bytes()` of `DaryHeap`; `forEachUpTo( k , f )` of `IndexedDaryHeap`
  and of `IndexedHeapPair`, the visit in place of the entries of the $k$
  least keys in nondecreasing order, stopped by a call that returns false,
  in $O( k D \log( k D ) )$ time; the tests `heaps.bucket-queue-prefetch`
  and `engineered_search.indexed-heap-pair-visit`, section 9.5 and
  Proposition 9.1 of the manual
- `usedBytes()` and `reservedBytes()` of `Arena`, the memory of the
  objects made in the epoch and that of the blocks (the same as `bytes()`,
  which keeps its meaning), so that a search of few nodes on blocks of
  $2^{16}$ counts the memory of its nodes; the tests `engineered.arena` and
  `engineered_memory.arena-epochs` check the three counts, and section 5.4
  of the manual says so
- `at( i )` and `index( p )` of `Arena`, the object made $i$-th in the
  epoch by a shift and a mask on blocks of a power of 2 objects, and the
  index of an object, at once for one of the block in use; the test
  `engineered_memory.arena-at-index` and Proposition 5.1 of the manual
- `pending( me )`, `retained( me )` and `flushAt( me , to , n )` of `Mailbox`:
  the messages in the outboxes of a worker, whether a channel has refused part
  of the last push of one of them (by a count that only the pushes change), and
  the batch of one outbox, kept across `rearm()`, whose messages held below the
  batch count in `pending()` and are pushed by `flush()` and `quiescent()`; the
  tests `engineered_runtime.mailbox-retained` and `mailbox-flush-at-held` and
  Proposition 25.1 of the manual
- the forward cursor of `BasicEliasFano`, `cursor( i )`, whose `next()`
  finds the next 1 of $H$ in the words after the current one with no
  select, on which `decode()` is now written; its constructors from a
  braced list (so that a list such as `{ 0 , 0 }` names one constructor),
  from a `std::span`, from a pair of forward iterators read twice, and on an
  executor, which writes the low bits and the words of $H$ by chunks of
  $2^{14}$ items with the two words at the ends of a chunk merged after the
  loop; its second parameter, the type of the items, `std::uint64_t` by
  default, and `WideEliasFano` on `Word128`, the public unsigned integer of
  two words of `Wide.h`, for the universes up to $2^{128}$, with $\ell$ up
  to 128 bits in two fields of $L$; the constructor of `TritArray` from the
  bytes of another one, checked; the tests
  `engineered_succinct.elias-fano-cursor`, `elias-fano-wide`,
  `engineered_parallel.parallel-elias-fano` and
  `engineered_search.trit-array-bytes`, the cells `scan` of
  `bench-succinct` and `eliasFano build` of `bench-parallel`, the exports
  of `Word128` and `WideEliasFano`, sections 22.6, 22.7 and 22.11 and
  Propositions 22.1 to 22.3 of the manual
- `radixSortSoA( k , v... )` of `RadixSort.h`, the stable LSD sort of the
  unsigned keys $k$ with the same permutation applied to each array of $v$
  (a structure of arrays), each pass scattering the keys and the arrays
  into buffers of their own; `radixSortBy( ex , A , key )` and
  `radixSortSoA( ex , k , v... )` of `ParallelPrimitives.h`, on
  `integerSort()` over the bits that the keys use; `parallelForMin( ex ,
  first , last , id , f , less )` of `Executor.h`, the loop of the calls
  `f( i )` with the least of their values and its least index, the same on
  every executor; the tests `sorting.radix-sort-soa` and
  `engineered_parallel.parallel-radix-soa-min`, the cells `radixSortBy` and
  `radixSortSoA` of `bench-parallel`, Propositions 12.1 and 25.2 of the
  manual
- `bench/rankerror.cpp` (`bench-rankerror` of CMake and of the makefile), the
  rank error of the pops of a `MultiQueue` with no stickiness in the sequential
  simulation of Rihani, Sanders and Dementiev, and of a sequential model of the
  same queues with two distinct or two independent draws, over a number of
  operations or of pops, counted against an order-statistic `BTreeMap`, with
  its quartiles and mean next to those of Table 1 of the full version of their
  paper; the job `rank-error` of the CI runs it at the sizes of the paper and
  keeps the table as an artifact, and Table 24.5 of the manual gives it with
  the definition (24.11) of the rank error
- `popBest( k , score )` of `StealablePriorityQueue`, the pair of least score
  among the first $k$ of the order of the keys, the others put back into the
  heaps they came from, with the strong guarantee when `score` or the memory
  throws (Remark 24.1 of the manual, test
  `engineered_queues.stealable-pq-pop-best-throws`); `pop( i
  , choose )` of `StealingFrontier`, the victims of the steals chosen by a
  function of the caller; `peekBound( v )`, the least bound of the pairs that a
  worker holds, which the worker publishes by `minBound()` at the end of its
  pushes, pops and drains and which any thread reads with no lock, never above
  the least bound held when the worker is in no operation (with trivially
  copyable bounds); and `lastBound( v )`, the bound (the key, with no bounds)
  of the last pair that a worker took by `pop( v , choose )`; the tests
  `engineered_queues.stealable-pq-pop-best`,
  `engineered_runtime.stealing-frontier-choose` and `stealing-frontier-peek`
  (under ThreadSanitizer in the job threads) and Propositions 24.1 and 24.2 of
  the manual

- the benchmark `ods`, the lists, the hash tables, the heaps, the sorts and
  the graphs of Open Data Structures against the code of Morin's book
  (`ODS=<dir>` of the makefile, `ODS_DIR` of CMake, the directory `cpp/`
  of its sources): ArrayStack and FastArrayStack against `ArraySequence`,
  ArrayQueue and ArrayDeque against `RingDeque`, DualArrayDeque,
  RootishArrayStack, SEList and SkiplistList against `DualArrayDeque`,
  `RootishArrayStack`, `SEList` and `SkipListSequence`, SLList against
  `SinglyList`, DLList against `List`, ChainedHashTable and
  LinearHashTable against `ChainedHashTable` and `OpenHashTable` (and
  `FlatHashTable`), BinaryHeap and MeldableHeap against `DaryHeap` and
  `MeldableHeap`, the sorts of `Algorithms.h` against those of ADS, and
  AdjacencyMatrix and AdjacencyLists with `bfs()` and `dfs()` against
  `MatrixGraph` and `ListGraph` with the visits of ADS, each cell checked
  against the standard library out of the clock; `ssets` runs also the
  binary search tree, the binary, x-fast and y-fast tries, `BTree` and
  `BlockBTree` of ADS against BinarySearchTree1, BinaryTrie1, XFastTrie1,
  YFastTrie and BTree of Morin, checks its searches against `std::set`,
  and measures the successor searches of `RedBlackTree` and `AVLTree`,
  which it left out; `bench/ods.patch` mends the defects of the code of
  the book that the runs meet, the sources are fetched at a fixed commit
  and patched by the job `bench-ods` of the CI, which runs every cell
  once on small sizes, `bench/run.sh` runs `ssets` and the five parts of
  `ods`, `ADS::bench::checked()` gives -1 for a cell whose check fails,
  and appendix B of the manual, with the sections on the benchmarks of
  the chapters of the book, gives the cells, the expected outcome of each
  comparison and the tables and figures that the campaign fills, which
  `bench/ods_report.py` draws from its file
- the statements, the formulae and the figures of the concurrent and
  parallel structures in the manual: Lemma 24.47 on what a scan of
  `ConcurrentBTreeMap` reports, Lemma 24.49 on its height while it only
  grows, (24.13) to (24.15) for the capacities of its nodes, its height and
  the misses of a lookup, and Figure 24.13 of its versions and of the links
  of its leaves; (24.5) for the comparisons of the keys that the tags of
  `ConcurrentFlatTable` leave and (24.7) for the read-modify-writes of an
  `Inserter`; Figures 25.5 and 25.6 of the merge path of the sparse product
  and of a step of the visit in breadth, (25.7) for the bounds of the parts
  of the product, (25.9) for the rule of the direction of the visit, (25.11)
  for the memory of the prefix doubling and (25.12) for its speedup over
  SA-IS; (10.15) and Figure 10.13 of the martingale estimate of
  `UltraLogLog`; (22.5) for the space of the inventories of `RankSelect`;
  Lemma 7.20, by which a `PositionIndex` attached to an `ObservableArray`
  of distinct pointers indexes it exactly under the events one by one and
  under the net events of a batch; Tables 10.4, 24.2, 24.3, 24.5, 25.4 and
  25.5, which receive the ratios of the next campaign and are empty until
  then, and `bench/plots.py`, which writes them, and the figures of the time
  per operation against the threads, from the files of the campaign
  (appendix B.7); the job pdf of the workflow Docs, which builds the figures
  and the PDF of the manual as an artifact of the run, and the step of the
  same workflow that compiles the declarations and the examples of the
  manual by `make check` of `manual/build`
- `bfsInsertArcs( ex , g , added , d )` of `ParallelGraph.h`, the
  distances of a visit in breadth brought up to date after the insertion of
  arcs, as a warm start that a program opts into and that costs nothing to
  the visit from scratch: the heads lowered by the arcs added, sorted by
  their new levels, seed a visit from the top down that lowers, level after
  level and by compare-and-swaps, the neighbors whose distances fall (the
  decreases of Ramalingam and Reps with unit weights, in the batch form of
  Bauer and Wagner), with the work of the arcs out of the nodes lowered,
  the deletions left to a visit from scratch; the constructor of
  `ConcurrentUnionFind` whose parents are written by the blocks of a loop
  that the caller gives, e.g., a parallel one; the test
  `engineered_parallel.parallel-bfs-insert`, the case `bfs-insert` of
  `bench-parallel` against the visits from scratch of GAPBS and of ADS, the
  export in the module `ads.advanced`, section 25.9 and Lemma 25.16 of the
  manual, and Ligra of Shun and Blelloch and the reachability of Wang,
  Dong, Gu and Sun in the bibliography
- the backend of the libraries of Hurchalla (util, modular_arithmetic and
  factoring, header-only, under the MPL 2.0) for `powMod()` of an odd
  modulus, `isPrime()` and `factorize()` of `NumberTheory.h`, which go to
  its `MontgomeryForm`, `is_prime()` and `factorize()` (the factors
  sorted) with `ADS_WITH_HURCHALLA`, off by default (the option of CMake
  of the same name, `OFF`, `AUTO` or `ON`, with `HURCHALLA_ROOT` the
  prefix of the three or the directory of their source trees, the target
  `ADS::Hurchalla`, the component `Hurchalla` of `find_package(ADS)` and
  the flags of `ads.pc`; `ADS_WITH_HURCHALLA=1` and `HURCHALLA_ROOT=<dir>`
  of the makefile, `extlib/makefile-libHurchalla`), the code of ADS
  remaining the route of the even moduli, of $n = 1$ and of every build
  without it (and with `ADS_NT_HURCHALLA` defined to 0); the tests of
  `ch17`, `engineered_numeric` and `contract_numeric` on it in the job
  `backends` of the CI, by the makefile and by CMake, at the commits of
  the three that the benchmark `numeric` measures, the README, the theory
  page of the numeric area and section 17.8 of the manual, which says why
  the backend is kept (on the odd moduli its arithmetic of Montgomery is
  faster than that of ADS, and these functions need neither modification
  nor observer) and why it is off by default (the libraries are seldom
  installed)
- `SpmvSplit` of `ParallelNumeric.h`, a last argument of the parallel
  products by a vector of `BasicCsrMatrix` and `SellMatrix`:
  `SpmvSplit::rows`, the default, keeps the parts of whole rows (or chunks)
  and the result of the sequential product bit for bit, and
  `SpmvSplit::merge` is the merge-based product of Merrill and Garland, the
  merge path of the ends of the rows and of the nonzeros cut into exact
  shares, a long row split among the threads with a carry added to it after
  them, so that each part costs at most its share whatever the lengths of
  the rows, and the rows split are summed in another order; `addLanes()`
  and `slotRow()` of `SellMatrix`, which split a chunk by its columns; the
  test `engineered_parallel.parallel-spmv-merge`, the cells
  `ADS::CsrMatrix merge` and `ADS::SellMatrix merge` of the case spmv of
  bench-parallel on rows of equal lengths and from a power law, run by the
  job bench-parallel of the CI, section 25.8 (Algorithm 25.20, Lemma 25.15)
  and section 17.7 of the manual
- `BasicRoaringBitmap< E , Policy >` of `set/RoaringBitmap.h`, the Roaring
  bitmap on the engine `E` with its changes told through the subject policy
  `Policy` (`RoaringBitmap` is the one with no observer on the default
  engine, so that its spelling keeps its meaning): `Inserted` by `insert()`
  and `Erased` by `remove()` only when the set changes, `BulkErased` and
  `BulkInserted` with the items that leave and come by the new operations
  in place `unionWith()`, `intersectWith()`, `differenceWith()` and
  `symmetricDifferenceWith()`, computed only when someone listens,
  `Cleared` by `clear()` and by a move from the set, and `Rebuilt` by
  `swap()`; the engines are the containers of ADS, the default, and, with
  `ADS_ROARING_CROARING` defined to 1 where CRoaring is linked
  (`ADS_WITH_CROARING`), a bitmap of CRoaring kept by value
  (`set/impl/CRoaringContainers.h`), behind the same interface; the checks
  of `test/RoaringChecks.h`, run on the engine of ADS by
  `ordered.roaring-bitmap` and the new `ordered.roaring-bitmap-events`,
  and on that of CRoaring by the new
  `interop_columnar.roaring-engine-croaring`; the cells "ADS::RoaringBitmap
  on CRoaring" of the part `bitmap` of `bench/sets.cpp`, which the job
  `bench` of the CI runs on small sizes by CMake and by the makefile; the
  export in the module `ads.advanced`, section 10.5, appendix C.19 and
  Table 1.9 of the manual
- Table 1.7 of the manual, the names whose status differs from the rest of
  the library: deprecated (`PrefixFilter`, `TinyRankSelect`), on an engine
  (`RoaringBitmap` on CRoaring, `BigInteger` and `Rational` on GMP,
  `gemm()` on a CBLAS), frozen with the reference implementation elsewhere
  (`huffmanCompress()`, `binaryPack()`), and the hazard pointers that will
  move onto `std::hazard_pointer` (the later tables of chapter 1
  renumbered); `manual/build/structmap.py` lists in Table 1.5 the aliases
  of a class of `ADS::detail` of the same header, marked "(deprecated)"
  when the alias is
- `Channel` and `channel( s1 , ... , sk )` of `Modification.h`, a batch of
  RAII over several structures: at its close the outermost batch of each
  structure sends its net effect, in the order of the structures, and each
  observer gets one `group_begin()` and one `group_end()` around all its
  events of the channel, however many of the structures it observes (the
  observers told apart by their addresses, static and dynamic alike); a
  channel or a batch inside a channel only counts, an exception in its
  scope abandons every batch as `Batch` does, one thrown by an observer at
  the close abandons the batches not yet closed and ends the groups begun,
  and over structures with `NoObservers` only it holds nothing and does nothing
  (`silent`); the test `engineered_modification.mod-channel`, a channel over
  the three `ObservedMap`s of `MinCostFlowObserver` in
  `engineered_lemon.lemon-warm-observers` and in the benchmark `reopt`,
  the cell `modifications channel`, the export in the module
  `ads.advanced`, the theory page of the modifications and Lemma 1.16 of
  section 1.13 of the manual (the later lemmas of chapter 1 renumbered)
- the benchmark `modifications`, the time of one change of a graph wrapped
  by `ObservedGraph`, of an `ObservableArray`, of an `IndexedDaryHeap` and
  of a `DenseHashMap` under `NoObservers`, one static observer, zero, one
  and four dynamic observers, batches of 16 and 256 changes and a mute,
  against the plain structure, on random handles and on 64 hot ones, and
  a channel over three arrays against a batch on each; and
  the benchmark `reopt`, the solve after each batch of k changes (k = 1, 4,
  16, ... up to the arcs) of `ShortestPathsObserver`,
  `SpanningForestObserver`, `MaxFlowObserver` (also on the warm `Preflow`
  of abLEMON), `Assignment` and `MinCostFlowObserver` on the warm
  `NetworkSimplex`, on raises, decreases, random values, insertions and
  erasures of arcs, upper bounds and supplies, with the default recompute
  policy and with one that never computes from scratch, against the
  algorithms of ADS from scratch (for the maximum flow, a `FlowNetwork`
  kept from round to round with its flow set back to zero, as the
  networks of the other libraries are kept, and one built again at each
  round) and those of Boost and abLEMON on the same stream of changes,
  the problems chosen by `ADS_REOPT` (the minimum cost flow on 10^3 and
  10^4 nodes in `bench/run.sh`), each round checked against the solve
  from scratch and
  the outcomes of the queries by cause printed as rows `<name>:count`;
  both in the makefile, in CMake, in `bench/run.sh` and in a job of the CI
  that builds them with Boost and abLEMON and runs them on small sizes;
  `bench/summary.py --crossover`, the table of the least k at which the
  reoptimization stops paying next to the outcomes of its policy, and the
  pairs of `reopt` in its summary; the programs in appendix B of the
  manual, and their use in sections 1.13 and 14.13.4
- the counts of `distance()`, `shortestPaths()` and `prim()` as a policy:
  an overload of each takes the counts by reference, of a type with the
  fields of `VisitCounts` or of `FrontierCounts` (the concepts
  `VisitCounters` and `FrontierCounters`), and adds the work of the run to
  them, kept in a local during the run; `NoCounts` of `Graph.h`, whose
  fields are the empty `NoCount`, counts nothing at no cost, and is what
  the three use when given no counts, so that a run without counts
  carries none by construction; `forEachAdj()` and `forEachEdge()` of the
  eight graphs are always inlined, so that the visitor of a visit is not
  a call per arc. Sections 14.5.2 and 14.8.1 of the manual describe it,
  the test `engineered_graph.counts-policy` checks it
- `FlowNetwork::clearFlow()`, the zero flow on every edge with no vector
  to give, and the counters of the network: the net flow into the sink
  and the residual capacity out of the source of the last `maxFlow()`,
  updated in O(1) by each path pushed, each change of a capacity, each
  edge added and each run of the push-relabel, so that `maxFlow()` and the
  check of the excesses of the push-relabel read neither the star of the
  sink nor that of the source; the push-relabel keeps its work arrays in
  the network from a call to the next, and its warm visit of the side of
  the source marks the nodes by the number of the visit, so that a warm
  call that finds the flow maximum costs that side instead of the nodes;
  the levels and the cursors of `DINIC` are reset only on the nodes of the
  last visit of the levels, so that a warm call costs the side of the
  source too.
  Section 14.10.3 of the manual describes it, the test
  `engineered_dynamic.max-flow-counters` checks it
- `ADS::LEMON` and `$(ADSLEMONINC)` also build against LEMON 1.3, whose
  maps call members of `std::allocator` that C++20 removed: where the
  check of the configuration does not compile, CMake, the makefile and an
  installed `ADSConfig.cmake` write private copies of the headers named by
  the rules of `include/ADS/interop/lemon/shim/compat.txt`, whose calls go
  through `std::allocator_traits`, before LEMON on the include path (and
  install them for `ads-lemon.pc`), and the job `lemon13` of the CI tests
  the interoperation on LEMON 1.3.1; abLEMON stays the one recommended,
  since with LEMON 1.3 the assignment from scratch stays with ADS (there is
  no `MinCostAssignment`), there is no warm start, whose rules are written
  on the lines of abLEMON, and an arc whose insertion an observer refused
  is left in the graph
- `PackedMemoryArray< K >` and `CompressedPackedMemoryArray< K >`
  (`search/PackedMemoryArray.h`), the sorted set of the packed memory array
  of Itai, Konheim and Rodeh with the thresholds of the density of Bender,
  Demaine and Farach-Colton, the keys of a leaf packed to its left and its
  head in an array of the heads in the order of Eytzinger, searched with no
  branch (the SPMA of Wheatman, Burns, Buluç and Xu), and its compressed
  form, the CPMA of the same authors, whose leaves keep the differences of
  the keys in the variable-byte code, with `insertBatch()` and
  `eraseBatch()` on any executor by the merge of the batch into the leaves,
  the counting of the regions by levels and their redistribution in
  parallel; the overloads of `encodeVByte()` and `decodeVByte()` on a
  pointer, for the codes in an array of a fixed size; the tests
  `ordered.packed-memory-array` and
  `engineered_parallel.parallel-packed-memory-array`, the cells of the sets
  in `bench/ordered.cpp` (`std::set`, `absl::btree_set`), with the bytes per
  key of the packed memory arrays and of `BTreeMap` in the group space, and
  of the batches in `bench/joins.cpp`, against the CPMA of its authors with
  `CPMA=<dir>` (the unit `bench/pma_authors.cpp`, compiled with the flags of
  their makefile, sequential for the point operations of `bench/ordered.cpp`
  and on ParlayLib for the batches of `bench/joins.cpp`), and section 6.11
  of the manual (Algorithms 6.21 to 6.23, Lemmas 6.26 to 6.30)
- `BTreeMap::bytes()`, the bytes of the map and of the blocks of the pools
  of its nodes
- `PackedGraph` (`graph/PackedGraph.h`), the F-Graph of Wheatman, Burns,
  Buluç and Xu, a `DynamicGraph` whose arcs are the keys of one
  `CompressedPackedMemoryArray` of 64 bits, the adjacent nodes of a node
  found by one search and read in order, with `insertEdges()` and
  `deleteEdges()` by batches on any executor; the test
  `engineered_graph.packed-graph`, its visit in breadth in `bench/graphs.cpp`
  and section 14.4.4 of the manual
- `TinyRankSelect` (`BasicTinyRankSelect< L0 >`, with blocks of `L0` =
  512, 1024 or 2048 bits), the rank and select of 3* of Kurpicz,
  Rigi-Luperti and Sanders: an entry of 512 bits per superblock of 32
  blocks, i.e., 0.78125% of the bits for the rank with the default blocks of
  2048 bits, and a select in constant time in the worst case through a tree
  of samples of three levels packed at the widths that its values need, a
  few hundredths of a percent of the bits for each value where the bits are
  spread evenly; its parallel construction on an executor, its persistence,
  and its use as the directory of `HuffmanWaveletTree` (whose parallel
  construction now takes any directory built on an executor); the kernel
  `detail::lineRank()` on several lines and `detail::lineCount()`; the
  tests `engineered_succinct.tiny-rank-select` and `tiny-rank-select-large`
  (on 2^32 + 70 bits), the tiny directories in the tests of the parallel
  construction, of the persistence and of `succinct_top`, the cells
  `ADS::TinyRankSelect` and `ADS::TinyRankSelect<1024>` of the benchmark
  `bitvector` against pasta, sdsl-lite (with the new cell
  `sdsl::rank_support_v5+mcl`) and sux, and the part of section 22.4 of the
  manual on it (Algorithm 22.8, Lemmas 22.7 and 22.8)
- `PtrHash`, the minimal perfect hash function of Groot Koerkamp by pilots of 8
  bits stored as bytes, placed in parts of the same slots and buckets by
  decreasing size and, when no pilot below 256 sends a bucket to free slots, by
  the pilot of the least weighted collisions with the eviction of the buckets
  it meets, with the linear or the cubic bucket function, the slots beyond n
  remapped by an array or by an Elias-Fano sequence, `stream()` of a range of
  keys with the pilot 32 keys ahead prefetched, `prefetch()`, and a constructor
  that builds the parts on an executor with the same pilots;
  `ConsensusRecSplit`, the Consensus-RecSplit of Lehmann, Sanders, Walzer and
  Ziegler, buckets of `K` keys by a minimal `K`-perfect function by thresholds
  with a `FingerprintPerfectHash` for the keys bumped twice, split by balanced
  binary trees whose seeds are searched and encoded together by Consensus,
  about 1.47 bits per key on a million keys at `K` = 4096 and the overhead
  0.01, with a constructor that searches the chunks of 4194304 keys on an
  executor with the same seeds; both persistent, in the advanced set and in the
  module `ads.advanced`; the tests `hashing.ptrhash` and
  `hashing.consensus-recsplit`, their round trips in
  `engineered_persistence.persistence-perfect-hash`, the cells of
  `bench/hashing.cpp` against PTHash, PHOBIC and the code of Consensus-RecSplit
  of its authors (with the batch queries), the latter fed with the keys
  finished by `splitmix64()` in the build and in the queries, since it reads
  its keys of 64 bits as hashes, and section 7.8.4 of the manual (Algorithms
  7.20 and 7.21, Lemmas 7.31 to 7.33)
- the sketches of streams, mergeable, persistent (by `store()` and the
  bridge of cereal) and hashed by `FastHash::hash64()` finished by
  `splitmix64()`, which consecutive integers need: `UltraLogLog` of Ertl in
  registers of a byte, whose `estimate()` is the martingale estimator of
  Ting and Cohen (the historic inverse probability), kept by the insertions
  that change a register from the exact sum, on a word, of the
  probabilities that a new item changes each register, unbiased on a sketch
  built by insertions alone and restarted from the FGRA estimate by a merge
  that changes the registers (taken from the other sketch by a merge into
  an empty one, unchanged by a merge that changes no register), and
  written to the files after the registers (the version 2 of its layout,
  whose files of the version 1 restart it from the FGRA estimate), with the
  FGRA estimator of `estimateFGRA()`, kept in $O( 1 )$ time by a tally of
  the registers, the estimator of maximum likelihood of `estimateML()` by
  the steps of Newton from a lower bound of its root,
  `relativeStandardError()` of each of the three (`UltraLogLogEstimator`),
  the merge and the downsizing to a lower precision;
  `CountMinSketch`, with the plain and the conservative update, and
  `CountSketch`, with its estimate of the second moment; `MinHashSketch`,
  the minwise hashing of one permutation with the optimal densification of
  Shrivastava; and
  `parallelSketch()` of `ParallelSketch.h`, which builds any of them on an
  executor by the merges of the sketches of the blocks of `parallelReduce()`,
  equal to the sequential one for the sketches whose merge is exact; the
  tests `sketches`, `engineered_persistence.persistence-sketches` and the
  sketches in `persistence-cereal`, the part `sketches` of `bench-hashing`
  against DataSketches 5.3.1 (its HyperLogLog, theta and Count-Min sketches,
  from the directory `datasketches-cpp` of `HASHING`) and a plain
  HyperLogLog, with UltraLogLog against the HyperLogLogs both at the same
  number of registers and at about the same error (half their registers),
  its three estimators timed in rows of their own, the errors of the
  distinct items as the mean and the root mean square over 32 streams and
  the estimates that take no item timed over 1000 calls, and section 10.12
  of the manual (Lemmas 10.27 to 10.33)
- the reclamation of the memory of the lock-free structures as policies of
  their templates [see `concurrent/Reclaim.h`]: the epochs of Fraser
  (`FraserEpochs< R >`, an attempt to raise the epoch per `R`
  retirements) in `concurrent/EpochReclaim.h`, and the hazard pointers of
  Michael in `concurrent/HazardPointer.h`, with the interface of
  `std::hazard_pointer` of C++26 (`hazard_pointer_obj_base`,
  `make_hazard_pointer()`, `protect()`, `try_protect()`,
  `reset_protection()`, `retire()`) on a domain of the program and, as the
  policy `HazardPointers`, on a domain owned by a structure, under which
  fewer than `2 H + 64` nodes wait in the bin of each thread, `H` the
  slots, whatever the threads do; `LockFreeStack`, the stack of Treiber,
  and `LockFreeQueue`, the queue of Michael and Scott, which take either,
  `FraserEpochs< 64 >` by default; `LockFreePriorityQueue` takes the epochs
  as its last parameter, `FraserEpochs< 64 >` by default (with
  `FraserEpochs<>` its reclamation is the one it had); the tests
  `engineered_queues.hazard-pointers`, `hazard-pointers-stalled`,
  `epoch-reclaim`, `lockfree-stack`, `lockfree-stack-threads`,
  `lockfree-queue`, `lockfree-queue-threads`, `reclaim-races` and
  `lockfree-pq-policies`, the case `reclaim` of `bench-concurrent` against
  the queue of Michael and Scott of xenium under its reclamations
  (`XENIUM=<include dir>` of the makefile) and `boost::lockfree::queue`,
  and section 24.14 of the manual (Lemmas 24.38 to 24.42)
- the light-weight codes of the columns of a database in
  `compression/`: `FastLanes.h`, the bit-packing of vectors of 1024
  unsigned integers of 8, 16, 32 or 64 bits in the lanes of a virtual
  register of 1024 bits, in plain C++ that the compiler vectorizes, with
  the frame of reference, the differences on the unified transposed layout
  and the runs (Afroozeh and Boncz); `ALP.h`, the lossless compression of
  `double` and `float` by a decimal exponent and factor per vector, searched
  on two levels of samples, with its fall back ALP-RD for the values of
  many digits, bit for bit on NaNs, infinities, -0 and denormals (Afroozeh,
  Kuffó and Boncz); and `FSST.h`, the static table of up to 255 symbols of
  1 to 8 bytes built in 5 generations on a sample, and `FSSTColumn`, the
  strings coded one by one and decoded one by one (Boncz, Neumann and
  Leis), whose encoder reads the last bytes of a string as one word ended
  by the terminator of the authors and whose column writes its codes into
  one buffer, in time linear in the bytes of the strings; the overloads of
  `fastLanesEncode()`, `alpCompress()`, `binaryPack()` and of their
  decoders that write into a vector or a span of the caller, and
  `FSSTColumn::assign()`, which rebuild a code in the room that it already
  has; the tests `engineered_succinct.fastlanes`, `.alp` and `.fsst`, the
  cells of `bench/compression.cpp` against the fsst, the ALP and the
  kernels of FastLanes of their authors, Chimp128, LZ4, Zstandard and the
  binary packing, all writing into storage made before the timed runs,
  and section 21.12 of the manual (Lemmas 21.23 to 21.25, Algorithms 21.31
  to 21.33)
- `minCostPerfectMatching()` of `PerfectMatching.h`, the perfect matching of
  least cost of a general graph with integer costs of any sign, on a list of
  edges or on an unoriented `StaticGraph`, by the primal-dual algorithm of
  Edmonds in the form of Blossom V of Kolmogorov (the alternating trees kept
  across the augmentations, each with its own change of the duals, the
  slacks in pairing heaps per tree and per pair of trees, kept in a list per
  tree, the changes of the duals by the components of the trees, each found
  by one visit of its pairs of trees after a visit of the trees with no
  augmentation, a shrink that gives to the blossom the list of the edges of
  its outer child with the most of them, and a greedy start), which gives
  the laminar family of the blossoms and the doubled duals that certify the
  optimum, or says that the graph has no perfect matching, and the overload
  `maxWeightMatching( n , E , BlossomVOptions )`, the matching of largest
  weight by the same algorithm on the graph doubled; `IntrusivePairingHeap`
  of `PairingHeap.h`, the two-pass pairing heap on the nodes of the caller,
  with the trees of `PairingHeap` shared by the two classes; the tests
  `engineered_graph.perfect-matching`,
  `engineered_lemon.lemon-perfect-matching` and
  `engineered_search.intrusive-pairing-heap`, the cells `pmatching` of
  `bench/graphs.cpp` against abLEMON, Boost (ended after the seconds of
  `ADS_BENCH_TIMEOUT`, as in the cells `wmatching`) and, with
  `BLOSSOM5=<dir>` (or `BLOSSOM5_DIR`), the code of Kolmogorov built for the
  comparison, and section 14.11.4 of the manual (Algorithm 14.21, Lemmas
  14.53 to 14.56)
- `suffixArray( ex , T )` of `ParallelText.h`, the suffix array of the
  bytes of a text on the threads of an executor, on integers of 32 or 64
  bits, by the prefix doubling of Manber and Myers with the discarding of
  the suffixes already sorted, as in the suffix array of ParlayLib and PBBS:
  a first round that sorts words of as many codes of the alphabet of the
  text as fit in 64 bits, then rounds that sort again only the segments of
  suffixes still tied, by the rank of the suffix h places on, the small
  segments each on one thread and the large ones on all the threads by the
  parallel radix sort, with the result of the sequential `suffixArray()`
  on every executor and 32 bits up to 2^32 - 2 symbols; the battery `sa` of
  `bench/parallel.cpp` against the suffix array of the examples of
  ParlayLib and `libsais_omp()` (`LIBSAIS_OMP=<prefix>` of the makefile,
  `ADS_LIBSAIS_OMP` of CMake), the test
  `engineered_parallel.parallel-suffix-array`, and the suffix array in
  section 25.9 of the manual (Algorithm 25.26, Lemma 25.21) and in section
  15.5.2
- `withSuffixArray( T , f )` and `suffixArrayWideFrom` in
  `SuffixSorting.h`, the one provider of the suffix arrays of bytes: `f`
  receives the suffix array of `T` on entries of 32 bits below the bound
  and of 64 bits from it, and the test
  `engineered_strings.suffix-sorting`
- `BasicFMIndex< Count >`, the FM-index on counts of 32 or 64 bits, with
  the aliases `FMIndex` (32 bits, as before) and `WideFMIndex` (64 bits,
  for texts of any length), and the test `pearls_compression.wide-fm-index`
- `ParallelPrimitives.h`, the primitives on sequences of ParlayLib that the
  patterns of `Executor.h` and the parallel sorts did not give, each with
  the same result on every executor: `tabulate()`, the packs `pack()`,
  `packIndex()` and `filter()`, `flatten()`, `histogram()` (by the counts
  of the blocks, or by atomic increments when the keys are many),
  `countingSort()`, the stable parallel radix sort from the most
  significant digit `integerSort()`, the semisort `semisort()` by the radix
  sort of the hashes of the keys, with `groupByKey()`, `histogramByKey()`
  and `removeDuplicates()` on it, `randomShuffle()` and
  `randomPermutation()` by random buckets shuffled by Fisher and Yates, the
  tokens and the fields of a string `tokens()` and `split()`, and the
  reduction and the scan by a monoid of `Algebra.h`, `reduceOf()` and
  `scanOf()`; the packs of the deterministic reservations, of the parallel
  greedy algorithms, of the visits of graphs and of the stepping are now
  these; the battery `primitives` of `bench/parallel.cpp` against
  `parlay::filter`, `histogram_by_index`, `stable_integer_sort`,
  `group_by_key`, `random_permutation` and `tokens`, the tests
  `engineered_parallel.parallel-pack-flatten`, `parallel-integer-sort` and
  `parallel-semisort-shuffle`, and section 25.6 of the manual (Algorithms
  25.11 to 25.15, Lemmas 25.9 to 25.11)
- `ConcurrentBTreeMap`, an ordered map shared by threads on the B+-tree
  with optimistic lock coupling of Leis et al., whose lookups write no
  shared word and whose modifications lock only the nodes they change, with
  `insert()`, `assign()`, `erase()`, `find()`, the linearizable
  `lowerBound()` and `upperBound()` and the ordered `scan()` of a handle per
  thread, on nodes of a page (4096 bytes by default, 253 pairs of 8 and 8
  bytes in a leaf) searched by the binary search without branches of
  Khuong and Morin with the prefetch of the two places of its next probe,
  the leaves linked in the order of their keys, along which the bounds and
  the scans pass from a leaf to the next one by the coupling of the
  versions instead of descending again, the scans copying their pairs in
  runs of 16 checked before the function of the caller gets them, the
  erasures merging or evening the nodes left short on their way down, the
  nodes unlinked reclaimed by a policy of `Reclaim.h` whose guards protect
  all that an operation reaches (`FraserEpochs< 64 >`, the default, the
  domain of `EpochReclaim.h`), `Handle::Pin`, which keeps one announce of
  the epoch over the operations of a handle, and the observers of each
  handle through the subject policy `P` of `Modification.h` (`Inserted`,
  `Assigned`, `Erased`, sent once the change is made, and their net effect
  per key at the end of `ADS::batch()` of the handle, nothing and no code
  with `NoObservers`, the default); the tests
  `engineered.concurrent-btree-map`, `-threads`, `-linearizable`, `-scan`
  and `-observers`, the case omap of `bench-parallel` (the load and the
  mixes of YCSB, the scans of 1 to 100 pairs, against
  `tbb::concurrent_map` and the BTreeOLC of Leis et al., `BTREEOLC=<dir>`
  of the makefile and `ADS_BTREEOLC` of CMake, run by the job
  bench-parallel of the CI), and section 24.15 of the manual
  (Lemmas 24.43 to 24.49, Algorithm 24.20)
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
- the insertions of `ConcurrentFlatTable` told by phases, through its
  sixth parameter, a subject policy `P` of `Modification.h` (`NoObservers`
  by default, with which the table and its sessions hold no member and run
  no code for the observers, as a `static_assert` checks): with another
  policy, and while someone listens, an `Inserter` keeps the keys it
  inserts and its destructor appends them to the keys of the phase under a
  lock of the table, `insert()`, `findOrInsert()` and `findOrInsertKey()`
  append theirs, and `endPhase()`, called by one thread with no session
  alive, tells them as one `mod::BulkInserted`, each key once, while
  `clear()` tells `mod::Cleared`; no event is told per compare-and-swap,
  since an insertion that other threads may have seen can be neither
  refused nor undone, and `prepare()` is not asked; the constructor
  `ConcurrentFlatTable( n , h , eq , o... )` with the arguments of the
  subject, `subject()`, `attach()` and `detach()`, the test
  `engineered.concurrent-flat-table-observers` (4 threads, the keys of a
  phase exactly, a second phase, `Dynamic<>` with and without an observer,
  an observer of `Cleared` alone, the table as an inner block by `Relay`,
  the size of a session with `NoObservers`), section 24.8 of the manual
  and the comment of the header
- `lanes()` of `MPSCInbox` and `lanes( me )` of `InboxChannels`, the lanes
  of an inbox, each made with its first block at the first push of a
  thread into it, with the test `engineered_runtime.channels-inbox-lazy`
  (no lane before a push, one per thread and inbox, at most the threads of
  the pool on a ring), run under ThreadSanitizer by the CI with the other
  tests of the program; the bound of the memory of the channels,
  $2^{11} p + \ell ( 384 + 16 + 64 s )$ bytes for the $\ell$ pairs of a
  thread and an inbox that communicated, $p^2$ of them when all the
  workers send to all, in section 25.13 of the manual, in section 24.4 for
  one inbox, in the theory page and in the comment of `Channels.h`
- `exact_associative< Op , T >` and `exact_associative_v` of `Executor.h`,
  whether an operation is exactly associative on its values: the flag
  `Op::exact_associative` when declared, otherwise true for the integral,
  enumeration and pointer types; `scanOf()` declares exact the monoids whose
  values are exact or that are selective. `MeshChannels::queues()`, the
  queues made so far, and `kReduceFan`, the groups of the tree of the
  reductions. Sections 25.6 and 25.13 of the manual describe them
- the benchmark `mpsc producers` of `bench-concurrent`, with
  `ADS_BENCH_PRODUCERS=k`: k threads send into one `MPSCInbox`,
  `MPSCQueue`, `boost::lockfree::queue` and `moodycamel::ConcurrentQueue`
  (with and without its tokens), so that the lanes, where no two producers
  write the same line, meet the queues whose producers share a
  compare-and-swap, and, built with `ADS_BENCH_OLD` on the release 0.1.0,
  the inbox on the stack of Treiber; `bench/run.sh` runs it with
  `PRODUCERS` threads (4 by default) on the cores of `MPSC_CORES`,
  `bench/summary.py` pairs its cells, the job `bench-parallel` of the CI
  runs it with 2 producers and checks its rows, and sections 24.4, B.1 and B.4
  of the manual describe it
- `push( x )` of an rvalue for `DaryHeap`, which moves $x$ into the heap and
  does not throw when the vector has room for it and the moves and the order
  of the items do not throw

- `missed( id )` and `missedStatic( i )` of the subjects, whether an
  observer threw while the others were told and was not told `Rebuilt`
  since (the structure has no `Rebuilt`, or the observer does not hear it),
  with `clearMissed()`, and `slotCapacity()`, the slots of the dynamic
  observers; section 1.13 of the manual describes them, the tests
  `engineered_modification.mod-faults` and `mod-slot-reuse` check them

- the guarantees under exceptions of the stacks, the queues and the lists
  of chapters 3 and 4, of the tries and of the sequential dictionaries,
  stated in their headers and in the manual; the move of
  `OrderMaintenanceList`; the limits of `CompactRankSelect` (2^32
  superblocks), `InterleavedRankSelect` (2^32 lines), `RearCodedDictionary`
  (strings below 2^30 bytes), `AdaptiveRadixTree` (keys below 2^32 bytes),
  `SuffixAutomaton` (2^32 - 2 states) and `Eertree` (2^32 nodes), and of
  the streams of `huffmanCompress()` (2^32 bytes), checked at every level
  by `std::length_error`; and the tests of these guarantees and limits,
  with the strings a^i b, i up to 4096, sorted by the string sorts on a
  stack of 256 KiB
- `persist_layout`, the fields of a block of numbers of several widths
  written as its bytes, an array of `PersistField` (offset, width, count)
  covering the block, from which a reader of the other byte order swaps
  each number in its width, and `persist_unit` stays for the blocks of one
  type; `PersistReader::foreign()`, whether the payload is swapped;
  `RecordFile::lost()`, the records that its writers could not write at
  their destruction; `MappedFile::adopting()` and `withdraw()`, the
  adoption of the bytes taken by a vector, ended at its last item; and
  `ADS_TOLD_PATH` (`Portable.h`), the path of a change when someone
  listens, never inlined and not cold. The tests `persistence-layout`,
  `persistence-store-replace`, `persistence-float-range`,
  `persistence-empty-items`, `record-writer-mixed`, `record-writer-lost`,
  `mapped-file-adoption`, `external-sort-extremes` and
  `engineered_limits.record-file-failed-append` check them and the fixes
  below; sections 1.13, 8.11.3 and 23.6-23.7 and the glossary of the
  manual describe them

- the rule of the contracts on floating values: an algorithm templated on
  its values is exact on the integers and on the exact types and, on
  `float` and `double`, its postconditions and audits that compare a
  recomputed sum hold within the rounding of the sum, by
  `detail::sameValue( a , b , n , s )` of `Contract.h` ($| a - b | \le 4
  n \varepsilon s$, exact on the exact types, two NaN agreeing), used by
  `rodCutting()`, `unboundedKnapsack()`, `optimalSearchTree()`,
  `maxinterval()`, the segments of `MaximumSegments.h`, `multiplyFour()`,
  `multiplyKaratsuba()` and `strassen()` (the bound of Higham on its
  rounding); the compound assignments `+=`, `-=`, `*=` and `/=` of
  `Rational`, so that these algorithms run on fractions. Section 1.7.1 of
  the manual states the rule; the tests `floating-values` of
  `contract_optimization`, `contract_algorithm`, `contract_numeric` and
  `contract_intractable` run the inputs that violated a contract on
  correct results, and `contract_optimization.exact-against-double` the
  dynamic programs on the same random instances with `Rational` and with
  `double`, whose optima agree

- `CsrInput::parallel()` and `CsrInput::merge()` (`interop/Csr.h`): whether
  a row of the input repeats a head, and the arcs of a row with the same head
  made one, of the sum of their weights (their number without weights), for
  the libraries that forbid parallel arcs; the operator `dup` of GraphBLAS,
  an optional last argument of `graphblas::view( g , dup )` and of
  `graphblas::copy( g , dup )`, by which the parallel arcs of a graph become
  one entry of its matrix; the constructor of `lemon_interop::GraphView` from
  a length map given as an rvalue, which the view holds. The tests
  `csr-input-merge`, `graphblas-multigraph` and `lemon-graph-view-temporary`,
  and sections C.4, C.15 and C.16 of the manual

### Changed

- A mute of a subject with observers attached at run time (since 0.2.0,
  `include/ADS/Modification.h`, section 1.13 of the manual): `mute()`
  clears the word of the kinds of those observers that `live< E >()`
  reads, and the end of the outermost mute gives it back, so that a change
  under `quiet()` with no static observer that wants it takes the plain
  store of the structure and builds no event; `live< E >()` is false under
  such a mute, `wants< E >()` is unchanged, and the new `heard< E >()` is
  the test with the mutes disregarded, which `now()` uses. As counted by
  callgrind, a `set()` of an `ObservableArray` with one dynamic observer
  under a mute costs 10 instructions instead of 73, as with none attached.
  Tests `engineered_modification.mod-mute-mask` and `mod-policies`.

- The runs of a batch made only of changes of one kind with integer
  handles, which commute on distinct handles (since 0.2.0,
  `include/ADS/impl/Modification.tpp`, section 1.13 of the manual): the net
  change of each handle found by one probe of a table of open addressing
  that the subject keeps across the batches (`RunTable`, each place
  stamped by its run, made smaller after 16 runs in a row on less than
  1/64 of it), with no chain and no visit of a variant, the composed
  changes told at the end as the list tells them, and a run whose handles
  meet more than 64 places sent to the engine of every run; the effects of
  a batch counted by one visit per run of one kind and one word of four
  fields per event. As counted by callgrind, a `set()` of an
  `ObservableArray` with one dynamic observer costs 253 instructions in
  batches of 256 and 299 in batches of 16, on random handles, instead of
  501 and 545 (205 instead of 397 on 64 hot handles). Test
  `engineered_modification.mod-kind-runs`.

- The hot paths of the static graph algorithms (since 0.2.0,
  `include/ADS/graph/ShortestPaths.h`, `Visit.h`, `MinimumSpanningTree.h`
  and `AllPairsShortestPaths.h`, sections 14.5.2, 14.8 and 14.9 of the
  manual). `dijkstra()` runs as a loop of its own, the same operations on
  the 4-ary heap as the prototype on it and hence the same tree, with the
  position of a node in the heap as its flag of S and no count of the
  edges of the walks, starting again as the prototype at the first negative
  cost, so that it gives the same tree and the same order as before.
  `distance()` and `bfs()` take by default a vector of n
  places with no wrap in place of `ArrayQueue`. `kruskal()` sorts the
  weights that are numbers of at most 8 bytes by the stable LSD radix sort
  of `radixSortBy()` on `orderedBits()`, the same order as the stable sort
  by comparisons. `floydWarshall()` writes each row with no jump, so that
  the loop vectorizes, and `addEdge()` updates the matrices in place,
  without copying them; every result is the same as before. As counted by
  cachegrind: `dijkstra()` 11% fewer instructions (a grid of 2^18 nodes);
  `distance()` 19% fewer
  (2^20 nodes); `kruskal()` half the instructions on `int` weights and 20
  times fewer mispredicted branches on `int` and `double` ones (2^20
  edges), 5% more instructions on `double`; `floydWarshall()` 3.6 times
  fewer, `addEdge()` 34% fewer (400 nodes). Tests
  `ch11.dijkstra-hot-path`, `ch14.sec14.3.mst-radix`, `ch09.sec9.5.1.bfs`.

- `MinMaxHeap::popMin()` and `popMax()` (since 0.2.0,
  `include/ADS/priority/MinMaxHeap.h`, section 9.10 of the manual): the
  hole left by the removal goes down from the bottom up, by the best of
  the four grandchildren while there are four, 3 comparisons per two
  levels, to a leaf, where the last item goes and moves up as a push
  (Floyd; Wegener), in place of the walk from the top that compares it with
  the children, the grandchildren and their parent. As counted by
  cachegrind, the hold model on 2^16 items at both ends takes 48% fewer
  instructions and 66% fewer mispredicted branches. Test
  `heaps.double-ended-heaps`.

- The insertions and the rebuilds of `FlatHashTable`, and the searches of
  `OpenHashTable` (since 0.2.0, `include/ADS/dictionary/FlatHashTable.h`,
  `OpenHashTable.h`): a new pair is placed by its group and its lane, the
  bound of the places counted lowered with no branch from the overflow byte
  already read, and a rebuild, a copy and `forEach()` walk the slots of each
  group with no index of a place to turn into a slot; a search of
  `OpenHashTable` no longer tracks the first deleted place, which only an
  insertion reuses. As counted by callgrind on 10^6 keys of 64 bits with the
  default hash, an insertion from 181 to 164 instructions (75 to 71 after
  `reserve()`), a removal and an insertion on a table of 53000 keys from 154
  to 144, a visit by `forEach()` from 11.3 to 7.6 per pair, and a search of
  `OpenHashTable` at load 1/2 from 90 to 80 (96 to 84 for an absent key);
  the searches of `FlatHashTable` are unchanged.

- The repair of `ShortestPathsObserver` after the raises and the deletions
  of the arcs of its tree (since 0.2.0, `include/ADS/graph/Reoptimization.h`,
  Lemma 14.62 and Algorithm 14.24 of the manual): the nodes of the subtrees
  under the arcs raised that a visit of the tight arcs reaches from out of
  them keep their distances and are hung again, as in the algorithm of
  Ramalingam and Reps, and only the others are set again and counted as the
  damage, which the policy reads for its threshold of n / 2. On a grid of
  unit costs a raised arc of the tree counts 1.5 units of work instead of
  745, with 2.4 times fewer instructions as counted by callgrind, and no
  other change measured (on the grid, on random costs and on the roads of
  New York) counts more than 0.5% more. The distances are exact and the
  tree one of the shortest paths, which of the tied parents unspecified.
  Test
  `engineered_dynamic.reopt-shortest-paths-ties`, against Bellman-Ford-Moore
  from scratch on many seeds, with ties, zero and negative weights.

- `RadixHeap::clear()` empties only the buckets in use, found by the mask
  (since 0.2.0, `include/ADS/priority/RadixHeap.h`).

- the tables of the benchmarks in the README and in `results/` are those
  of the run of commit f58eda3d on the AMD EPYC 9654 of dantzig, on NUMA
  node 0 with the other users on node 1 (A/A noise 1.9% at the 90th
  percentile), and `results/README.md` says which cells are not comparable
  (the parallel products of dense matrices, run on one thread of OpenBLAS,
  and the geometric graphs in place of the road networks); the run of
  November stays in `results/` among the earlier runs

- The jobs of `bulk()` of `ThreadPool::Team` (since 0.2.0,
  `include/ADS/parallel/ThreadPool.h`, section 25.17 of the manual): a thread
  gives back the token of its place as soon as it has made its share of the
  calls, before the job returns, and the caller publishes more places of the
  job between its claims while tokens of the team are free and calls are
  left, so that a running `bulk()` of a team widens; a caller on a slot of the
  pool that finds no token free makes a job of no place, which may widen,
  instead of the calls alone; the claims follow the guided schedule on the
  $\min\{ q , n \}$ threads that the job may reach. As counted by callgrind
  on 64 empty calls on a team of 2 threads, 196 instructions more per
  `bulk()` (3 per call); the jobs of the pool are unchanged.

- `Arena::index( p )` and `Arena::fresh( p )` (since 0.2.0,
  `include/ADS/memory/Arena.h`, Proposition 5.1 of the manual): the block
  of an object found by a binary search in a directory of the blocks in the
  order of their addresses, in O(log b) time for b blocks; the arena keeps
  16 bytes more per block. Test `engineered_memory.arena-index-directory`.

- `BasicEliasFano` (since 0.2.0): `nextGEQ()` counts the items of the
  bucket by the trailing 1s of the word of H (by `select0()` only when they
  reach its end) instead of reading the bits of H one at a time, and
  `contains()` reads the item found with no select; `GrafiteFilter` and
  `BucketingFilter` answer a range by one `cursorGEQ()` instead of
  `nextGEQ()` and `access()`

- `SPSCQueue` (since 0.2.0, `SPSCQueue.h`, section 24.3 of the manual):
  each index sits with the copy that its own thread keeps of the other
  index on one line of its own, two lines of 64 bytes in place of four, so
  that a push and a pop touch one line each of their own

- `FraserEpochs` (since 0.2.0, `EpochReclaim.h`, section 24.14 of the
  manual): the label of a node retired is the epoch read after a
  sequentially consistent fence, once per `kSeal` = min( R , 64 ) nodes
  and when the record is given back, where before it was read at each
  retirement; the nodes wait for their label in the record, so that up to
  `kSeal` - 1 more nodes wait to be freed, and the bounds of the tests grow
  by `kSeal`

- `HazardPointers` (since 0.2.0, `HazardPointer.h`): a scan begins with a
  sequentially consistent fence, one per $H + 64$ nodes freed or more

- `ConcurrentCuckooTable` (since 0.2.0): the claim of linearizability
  states the order of happens-before for a lookup that finds no key in the
  first bucket and its bit of overflow clear, i.e., a lookup that follows
  an insertion only in real time may miss it; the code is unchanged

- `MeshChannels< Msg , Bell = Doorbell >` (since 0.2.0, section 25.13 of
  the manual with Lemma 25.27): the mesh rings by default a doorbell of
  $\lceil p / 64 \rceil$ words per receiver, a bit per sender that a push
  sets after a fence sequentially consistent unless it reads it set, so that
  a drain exchanges the words that are not 0 and visits only the queues of
  the bits it took, instead of the $p$ queues; a call of `f` that throws sets
  again the bits not visited. `NoDoorbell` keeps the scan. Test
  `engineered_runtime.channels-doorbell`.
- the outboxes of `Mailbox` (since 0.2.0): a push that leaves part of an
  outbox moves nothing, since a head passes the messages pushed and the
  outbox is emptied at its end or compacted past its half, where before the
  pushed prefix was erased at each push; `send()`, `flush()`, `pending()`,
  `leftovers()`, `flushAt()` and the slots of the coalescing follow the head.

- The families of chapters 13 and 20 that add numbers of their input in a
  `long` (`knapsack()`, `knapsackMemo()`, `knapsackBB()`,
  `knapsackBacktrack()`, `knapsackGreedy()`, `knapsackApprox()`,
  `maxWeightClique()`, `apSubsetSum()`, `schedulingDP()`, `bottino()`,
  `partitionLocalSearch()`, the verifiers and `halfSum()` of `Problems.h`
  and `Reductions.h`) throw `std::length_error` at every level when the sum
  of the profits, weights, volumes or lengths does not fit in a `long`, 32
  bits on LLP64, where it wrapped in silence; `SizeClassAllocator` takes for
  a class of $s$ bytes a page of $16 + s \lfloor 2^{16} / s \rfloor$ bytes,
  so that the classes of 8192, 16384, 24576 and 32768 bytes have 8, 4, 2
  and 2 blocks per page (7, 3, 2 and 1 before, 12.5% to 50% of the page
  lost); `HugePageAllocator` keeps at most 256 MB of large blocks over all
  the threads (64 MB per thread, as before, i.e., up to 4 GB on a pool of
  64 threads); `ObjectPool::adopt()` checks its precondition, equal
  allocators, and is `noexcept` only for the allocators that are all equal;
  the constructor of `EpochDomain::Local::Guard` is no longer `noexcept`,
  so that its precondition throws; `ADS_PRE`, `ADS_POST`, `ADS_INVARIANT`
  and `ADS_AUDIT` take the condition as their arguments, so that one with a
  comma outside parentheses compiles; the functions forced inline use
  `ADS_ALWAYS_INLINE`, also on MSVC (since 0.2.0)

- `ThreadPool` (since 0.2.0): a thread held by a `ContextScope`, or the
  caller of a run of a team, enters a pool as a thread inside a call of
  another pool does, i.e., `bulk()` and `invoke()` take the slot of the $p$-th
  only if it is free and otherwise make their calls on the caller, and `run()`
  is refused when the mutex of the runs or the slot is taken, where before
  such a thread waited for them; the refusal of a `run()` nested in a call of
  the pool was already unconditional, at every level of the contracts, and
  stays so. The workers of the pool take a task only from a state idle, which
  an admission of `try_run()` or `run_upto()` may hold; `bulk()` and `run()`
  on a pool with no team, scope or decorator keep their cost (measured by
  callgrind).

- `AssignmentObserver` takes back
  the policy of its `Assignment` after each solve, so that what a policy
  learns and draws is kept; `record()` is told, for a repair abandoned, its
  work and that of the scratch, and for a repair of the shortest paths the
  nodes lost and extracted (since 0.2.0)

- the reductions of chapter 20 accept only the inputs on which they are
  equivalences: `hamiltonToTsp()` (`Reductions.h`) and `tspGap()`
  (`Approximation.h`) ask a graph of 3 nodes at least, since a tour of 0, 1
  or 2 cities costs at most n with no Hamiltonian circuit, `sortToHull()`
  asks |a| <= 31622, so that a^2 <= 10^9 is a coordinate that the hulls of
  `ConvexHull.h` take (any a whose square fit in a `long` before, which the
  hulls then refused), and `exactCover3()` and `threeDimensionalMatching()`
  (`Problems.h`) ask m >= 0 and 0 <= q with 3 q an `int` (a negative size
  threw `std::length_error`); the tests `ch18.sec18.7.reductions`,
  `ch18.sec18.5.hull-sort`, `ch19.sec19.2.gap`,
  `contract_complexity.reductions`, `contract_complexity.problems` and
  `contract_intractable.approximation` check them, and chapter 20 of the
  manual says so

- The level of the contracts changes no layout: the counts of the static
  observers of a subject and the text that `RIndex` and `MoveRIndex` keep
  for the audits are there at every level, and filled only at the level 3,
  and `detail::Kept` takes its copy as an argument of its template, so
  that units at different levels (e.g., a library built with `NDEBUG` and
  a module built without) share the same classes, each keeping its own
  checks by `ADS_LEVEL_TAG`; the witness of the runs of the executors,
  `detail::RunWitness< Level >`, takes the level of the run, so that a run
  is checked at the level of the unit that made it on every compiler. The
  test `contract-units` links a unit at the level 0 with one at the level 3
- the classes keep one layout and one name whatever the flags of the
  compiler: the inline namespace of `Abi.h`, which spelled the matching of
  the control bytes, the compare-and-swap of 16 bytes, the table of Boost
  and the set of vector instructions, is gone. `FlatHashTable`,
  `DenseHashMap` and `FastHash` have the same layout and the same results
  on the vectors of Highway and without them, and are the same classes in
  two units built with different flags (e.g., `-march=x86-64-v3` and the
  default); `ConcurrentFlatTable`, whose layout the compare-and-swap of 16
  bytes changes, is declared in the inline namespace `cfg_flat_cas16`, and
  `FlatHashTable` on Boost is the table of the policy `BoostPlaces`, the
  default with `ADS_FLATHASH_BOOST`. The test `abi-units` checks that the
  tables filled by one unit are read by the other, section 1.9 of the
  manual (Lemma 1.14) says why
- `SmallVector` runs on `boost::container::small_vector` only with
  `ADS_SMALLVECTOR_BOOST` defined to 1, no longer by default with
  `ADS_WITH_BOOST`; the vector of Boost is declared in the inline namespace
  `cfg_smallvector_boost1` and that of ADS in `cfg_smallvector_boost0`, so
  that units built with and without the macro get distinct classes, and
  the structures of ADS hold `detail::InlineVector` and
  `detail::NativeFlatHashTable`, the vector and the table of ADS whatever
  the macros, so that they (e.g., the subject of every observed structure,
  with its chains of events) keep one layout in every unit
- `PointerTable`, `Xoshiro256` and `Xoshiro256StarStar`, whose layout
  changes with Boost, the functions of `parallel/Affinity.h`, which change
  with hwloc, and the mapping of `MappedFile` (whose class stays one), which
  changes with Boost (`ADS_MAPPEDFILE_BOOST`), are declared in an inline
  namespace named after the macro that chooses their code (`Namespace.h`,
  e.g., `cfg_pointertable_boost1`), so that a unit on `ADS::core` and one on
  `ADS::ADS` get distinct classes instead of an ODR violation that the
  linker hides; the names in the source are unchanged, those given to the
  linker change. The tests `config-units`, `config-symbols` and
  `config-link` check that the other classes (e.g., `ThreadPool`) cross
  between the two units, that these do not, and that the hashes of
  `FastHash` and the files of `store()` are the same in both
- `List< T >`, `MultiStack< T >` and `ArrayQueue< T >` no longer build a `T`
  that holds no item (the sentinel of the list, the free cells of the stacks,
  the empty places of the queue), so that they take a `T` with no default
  constructor and the move constructor of `List< T >` is `noexcept` for every
  `T`; `ADS::sort()` sorts a `T` with no default constructor by `pdqSort()`
  at any size and `mergeSort()` builds its buffer of such a `T` by moves, so
  that both ask of the items only what `std::sort()` asks; `spectralTest2()`
  is exact for every modulus of 64 bits (its reduction in 64 bits up to m =
  2^31 and in 128 bits above, m = 0 read as 2^64), where it rounded past
  2^53; a `RealTimeRotation` and a `RealTimeMinDeque` allocate at their first
  push, not when built; a shared prefix of 2^30 characters or more makes a
  string of `FrontCodedDictionary` an anchor
- the limits of the representations (the texts of at most 2^32 - 2 bytes of
  the FM-indexes, of the LZ parsers and of the suffix sorts, the keys of at
  most 2^32 of the perfect hash functions and of the filters, the vertices
  and the arcs of the graphs in an `int`, the bits of a quotient and of a
  fingerprint in 64, among others) throw `std::length_error` at every level
  instead of being preconditions; `MementoFilter` on storage of 32 or 64
  bits takes by default a fingerprint of at most 64 - l bits, l those of
  the quotient; `orderKey()` gives the first item of a pair the key of
  `orderedBits()`, so that -0 and +0 are equal there as by `<`
- the move constructor of `List< T >` is `noexcept` only if the default
  constructor of `T` is, since it builds a sentinel; a `T` whose default
  constructor throws no longer ends the program in a move

- `ChainedHashTable`, `CoalescedHashTable` and `BrentHashTable` take the
  count of `probes()` as a policy, a last parameter: `std::size_t` by
  default, as before, whose searches write the count and are thus writes for
  the threads, as `lookup()` with `Chain::MOVE_TO_FRONT`; and `NoCount`,
  with no count and no `probes()`, which concurrent const lookups need.
  `NoCount` moves from `graph/Graph.h` to the new header `Count.h` of the
  set core, and gains a no-op assignment; `HashMultiset`, `ChainedHashSet`
  and the dynamic programming of `Knapsack.h` use their tables with
  `NoCount`. Sections 7.4 and 7.5 of the manual say so, the test
  `engineered.textbook-hash-readers` checks the lookups with `NoCount` under
  ThreadSanitizer
- `TieredVector` keeps a block that empties at either end and frees it only
  when a second one empties beside it (the gap may now reach $2 b - 1$, and
  the last two blocks may be partly full), and `CubishArrayStack` keeps its
  last middle block when it empties, with its directory of $2 b$ leaves, so
  that {`push_front()`; `pop_front()`} (and the same at the back, also
  through `TieredFlatMap`) cost $O( 1 )$ amortized instead of
  $\Theta( \sqrt{n} )$, and {`push_back()`; `pop_back()`} of
  `CubishArrayStack` $O( 1 )$ instead of $\Theta( n^{1/3} )$ at the
  boundary of two middle blocks; `capacity()` counts the blocks kept. The
  tests `sequences.tiered-vector-ends` and
  `ods_lists.ods-ex2.12.cubish-boundary` count the allocations at three
  sizes
- `selection()` moves the items equal to its pivot to the front in one
  sweep when the pivot equals the item before the part (the pivot of an
  earlier round), as `nthElement()` does: $n$ equal items take at most
  $2 n - 2$ comparisons whatever $k$, instead of $n ( n - 1 ) / 2$ for
  $k = n$, at one comparison more per round on distinct items; the order
  of the equal items that it leaves in the vector changes. The test
  `ch17.sec17.1.selection-equal` counts the comparisons
- the order of the keys given to `join()` and `join2()` of `Joinable`, and
  the precondition of `LinkCutTree::link()` that its nodes lie in distinct
  trees, are checked at the level 3 with the audits: they walk the spines
  or the paths to the roots, more than the operation (Table 8.8 and Lemma
  8.97 now hold at the default level 1, where $n$ calls `link( i , i - 1 )`
  took $\Theta( n^2 )$)

- `FastHash` is keyed: constructed from a seed $s$ it hashes by the words of
  `HashKey( s )` instead of the public constants, an integer as $m( x \oplus
  k_0 , k_1 , k_5 , k_6 )$, $m$ the mixed product of wyhash (the product of
  128 bits of the first two words, its halves XORed with the other two and
  folded by a second product), so that the families of keys that collide
  whatever the seed under the public constants (e.g., the strings of 9 to
  16 bytes that end with $c_1 \oplus n$, the analogous ones of every
  length) collide no more;
  constructed by default it takes the seed `processHashSeed()`, the same
  for all the hashes of a process (so that two hashes made by default are
  the same function) and different in every process unless `ADS_SEED`
  fixes it. Hence its hash values change,
  and differ from a run to the next; `FastHash::published( s )` gives those
  of before, as the free `hashWord()` and `hashBytes()` still do. The
  sketches that merge or unite (`BlockedBloomFilter`, `CountMinSketch`,
  `CountSketch`, `UltraLogLog`, `CountingQuotientFilter`, `MinHashSketch`)
  take `FastHash::fixed()` by default, the same in every process. A hash
  costs one product more than before for the integers and for the strings
  up to 32 bytes and from 65 to 256, whose last product is mixed in the same
  way (4 instructions per word, 6 to 9 per string up to 32 bytes, about 15 %
  per operation of a `FlatHashTable` of integers, 4 % to 8 % per operation
  of the filters); under `HashKey::published()` the overload
  `hashBytes( p , n , seed , key )` is therefore not the published hash.
  Section 7.3.6 of the manual says so, the tests
  `hashing.fast-hash-multicollisions` and `hashing.fast-hash-quality` check
  it
- the default seed of `Treap` (and `fromSorted()`), `FingerTreap`,
  `HashedTreap`, `JoinTree`, `RandomizedSearchTree`, `SkipList` and
  `IndexedSkipList` is `instanceSeed()` instead of 1, so that no order of
  insertion known in advance makes them a path; a seed given explicitly
  gives the shapes of before. Sections 1.5.4, 7 and 8 of the manual say so
- the format of the files of `Persistence.h` is at version 2: a `FastHash`
  writes whether it is keyed besides its seed. The files of version 1 are
  still read, a `FastHash` of them being the published hash of its seed, so
  that the filters and the perfect hash functions stored before answer as
  they did; section 23.7 of the manual says so, the test
  `engineered_persistence.persistence-hashes-version1` checks it
- the decoders check their inputs in a release build too: `ransDecompress()`,
  `tansDecompress()`, `huffmanDecompress()`, `binaryUnpack()`,
  `patchedUnpack()`, `alpDecompress()`, `fastLanesDecode()`,
  `streamVByteDecode()`, the reads of `BitReader` and the codes of
  `IntegerCodes.h` over it, `decodeVByte()` on a vector, `decodeDense()`,
  `decodePForDelta()`, `lzBicriteriaDecode()`, the four decoders of
  `LempelZiv.h`, `FSSTTable::deserialize()` and `decode()`, `ppmDecode()`,
  `arithmeticDecodeExact()`, `CanonicalHuffman::decode()`,
  `bzipDecompress()` and the inverse transforms of `BurrowsWheeler.h`,
  `readGridMap()`, and the constructors of `EliasFano` on items not below
  their universe, throw `malformed_input` on a malformed input instead of
  reading or writing past their buffers, shifting by a negative count,
  dividing by 0 or looping for ever, where the checks were preconditions
  compiled out by `NDEBUG`. The checks cost the header, plus at most a
  comparison per symbol where a symbol indexes a table or a buffer, or per
  round of the states of rANS or run of rounds of tANS, and per 4 codes of
  FSST, which on valid codes add at most about 2% of the instructions per
  symbol decoded, but for the two comparisons per phrase of the bicriteria
  LZ; `binaryUnpack()`, `patchedUnpack()` and `fastLanesDecode()` that
  return a vector no longer zero it before they write it. The formats are
  unchanged. Section 1.7.1 and Table 21.9 of the manual say so

- `FrontCodedDictionary::bytes()` gives the bytes that the dictionary
  holds, the characters and the shared prefixes, the places of the rests and
  those of the anchors in a `std::size_t` each, instead of the bytes of the
  coding as a stream, which understated the memory of a dictionary of short
  strings by 16 bytes a string; the new `codeBytes()` gives the old value,
  and `bench/stringdicts.cpp` reports `bytes()`. Section 15.6 of the manual
  says so, the test `pearls_hashing.front-coding-iterator` checks it
- `sampleBySkips()` and the other samplings that draw reals in (0, 1) take
  them as the midpoint of one of at most 2^52 equal cells, from the top 52
  bits of a generator of 64 bits (unchanged on the generators of at most 52
  bits), so that the samples of a seeded generator of 64 bits differ from
  before; `twoOpt()` on floating-point weights takes a move only if it lowers
  the cost by more than 4 epsilon times the sum of its four weights, and its
  trace holds the cost of each circuit visited, computed again. The
  introduction of chapter 17 and section 20.9 of the manual say so
- the function of `drain()` of the channels and of `poll()` and
  `leftovers()` of `Mailbox` may throw, and `LaneChannels` no longer
  requires messages with a default constructor, since it pushes a batch by
  `pushMany()` and drains by `consume()`; a doubling of
  `ConcurrentCuckooTable` copies the pairs that are not trivially copyable
  (e.g., strings) instead of moving them, so that a hash or a copy that throws
  in it leaves the old table whole. Sections 24.2, 24.7, 25.13 and 25.15 of
  the manual say so
- `MaxFlowObserver` tests the changes against the two sides of the
  certificate of its network, S reached from s and T reaching t, and
  repairs only after an arc from S into T, a capacity cut below its flow or
  too many events, instead of after any edge from S out of it raised, so
  that a raise into the nodes that reach neither end is `CERTIFIED` where it
  was a `WARM` solve that found nothing (on a unit matching of 10^4 nodes, 11
  of 49 repairs of 256 random changes, and 41 of 237 of 256 raises of the
  edges of the first cut, all gone); `minCut()` is that side S, the nodes
  reached after a solve, grown by the changes certified since, computed at
  its first query instead of after each solve, and the observer certifies
  the flow that its engine gives back. Sections 14.13 and 14.10.3 of the
  manual say so; `engineered_dynamic.reopt-max-flow` and
  `reopt-max-flow-seeds` check it
- `FlowNetwork` routes the excesses and the deficits that `setCapacity()`
  leaves by shortest paths, one visit each, up to 4 k for the k ends of the
  arcs changed, and then by phases of Dinic, one visit in breadth from all
  of them per phase, stopped at the level of the first end, and a blocking
  flow, at most 4 k + n visits and O(k m + n^2 m) time per routing, instead
  of a visit per path with no bound. Section 14.10.3 of the manual says so
- `MaxFlowObserver` refuses by `std::invalid_argument`, at every level of
  the contracts, a capacity below 0 or beyond `LLONG_MAX` (an unsigned
  weight), or parallel arcs whose total is beyond it, which were cast or
  summed in silence, and the next query computes from scratch;
  `contract_graph.max-flow-observer-capacities` checks it
- `unilaterallyConnected()` counts the arcs of the condensation with
  their multiplicity, in O(n + m) instead of a `std::set`, and
  `transpose()` takes O(bound + m) where a star took quadratic time;
  `isShortestPathTree()` checks a tree in one pass, also O(n + m) on a
  star. `contract_graph.graph-stars` checks them
- `maxWeightMatching()` goes to Blossom V only when 16 n times the largest
  weight fits a `long long` and max(4, 2 n) times it fits the type of the
  weights, the ranges of the duals of Blossom V on the graph doubled,
  where it checked 8 n times against `long long` alone
- `DisjointSets` takes its size from any integer type and throws
  `std::length_error` beyond 2^31 - 1 elements, where a `std::size_t`
  narrowed in silence; `SkipList` has one level per bit of a size (64 on a
  64-bit target, it was 32); the move assignment of `PointerTable` is
  `noexcept` only for an allocator that propagates on it or is always
  equal, as for the containers of the standard; the push of `DialQueue`
  needs a key not smaller than the last read, by `top()` and `topKey()`
  too, as its code required; `CursorTree::invisit()` and
  `ChildListTree::invisit()` need an index not below 0, as `Tree` does

- `Assignment< W >` requires a signed type of the costs, integral or
  floating (`std::is_signed_v< W >`): on an unsigned W the potentials of the
  columns wrapped below zero and the warm repair, which frees a row only for
  a reduced cost below zero, missed a cost lowered off the matching
  (`Assignment< unsigned >( 2 , { 3 , 5 , 5 , 3 } )` with the costs 5 set to
  0 gave 6 instead of 0), which the audit, in the same arithmetic, could not
  see. Section 14.11.3 of the manual says so
- the prototype of the shortest paths finds a negative cycle reachable from
  r on every frontier, not only on a queue: it counts the edges of the walk
  that gave each distance and stops with `negativeCycle` set at n of them,
  so that a negative cycle is no longer a precondition of the other
  frontiers (checked at the level of the audits by Bellman-Ford), and a
  solve from scratch of `ShortestPathsObserver` on a negative cycle, by its
  default heap after too many events or an abandon, ends instead of running
  on while the distances overflowed (a path 0 -> 1 -> 2 of unit costs and
  the arc 2 -> 1 of cost -5). Section 14.8.1 of the manual and its table of
  the frontiers say so
- the run engine of the batches follows the commutation that a list
  declares by `commute_traits` (`commute_listed`), as `Pending` and
  `coalesceByKey()` do, instead of joining every event of a handle across
  the events it does not commute with; the lists with no declaration are
  coalesced as before. `engineered_blocks.mod-tree-run-commute` checks it
- `LinkCutTree` sends the net events of a batch the erasures first, then
  the changes, then the insertions, so that each step leaves a forest (in
  the order of their first events a link could close a cycle)
- `IndexedDaryHeap` tells every event of an operation after the whole of
  it: `KeyChanged` and `Erased` after the sift, so that `top()` and `key()`
  read in `on()` are those after the change, and the `Relocated` of a sift
  after its item, in their order, so that an observer that throws leaves the
  heap ordered. `engineered_emitters.emit-heap-after` checks it
- `AssignmentObserver` has one recompute policy, which `policy()` gives and
  its `Assignment` follows at each `solve()`: the ratio of
  `setRecomputeRatio()` now weighs the events against the k^2 costs, from
  scratch when they are too many (`Reopt::SCRATCH_BY_SIZE`), where before
  the observer read the policy of the `Assignment` and ignored its own.
  `engineered_dynamic.reopt-assignment-policy` checks it
- `tell( e , undo )` calls the undo of the structure before it sends the
  inverse of e to the observers already told, so that the inverse comes
  after its change, as every event; `Unheard::end()` may throw
  `std::bad_alloc`, the observer then still kept, instead of being
  `noexcept` and ending the program
- `MaxFlowObserver` keeps one arc of the network for each pair, of the
  total capacity of its parallel arcs, and moves it by the change of the arc
  that an event names; `FromBGL::deleteEdge()` removes the edge that
  `edge()` finds, one of the parallel ones, whose weight `ObservedGraph`
  tells, instead of all of them

- the halves of `StealablePriorityQueue` with bounds move from the scans of
  their pairs to the least bounds of their subtrees once the scans exceed
  twice the pops and the pairs held, where they waited for 16 times plus
  2^16 pairs, and the heaps built again from the pairs of others (the deal
  of the two halves, the merge of an offer taken back, a steal) keep the
  least bounds of the subtrees if one of them kept them, where they started
  again from the scans; `subtrees()` tells whether the two halves keep them.
  A pop recomputes them once on the two paths it changes, walked up
  together. The pairs returned and the steals are the same. Section 24.11
  of the manual says so, the test `engineered_queues.stealable-pq-subtrees`
  checks it
- `dijkstra()` runs the prototype of the shortest paths on the 4-ary heap
  `IndexedDaryHeap< D , 4 >`, in O(m log n) time, instead of the unsorted
  list of the book, in O(n^2); the new `dijkstraList()` keeps the list.
  Section 14.8 and Table 14.3 of the manual say so
- the solves from scratch of the matchings and of the assignment run the
  code of ADS also with `ADS_WITH_LEMON`, which the benchmarks measure faster
  than abLEMON on the assignment and on the matching of largest size: they
  are delegated to abLEMON only with `ADS_MATCHING_LEMON` and
  `ADS_ASSIGNMENT_LEMON` defined to 1, which the tests built with abLEMON
  define. `maxWeightMatching( n , E )` on integer weights runs the Blossom V
  of `PerfectMatching.h` on the graph doubled, when 8 n times the largest
  weight fits in a `long long`, instead of the blossoms of Galil in O(n^3),
  which it keeps with `maxCardinality` and on floating weights, and which the
  new `maxWeightMatchingGalil()` runs always; `bench/graphs.cpp` times it
  as "ADS Galil". Sections 14.11.2, 14.11.4 and 14.14.3 of the manual say so
- Google Highway is required by CMake: `ADS_WITH_HIGHWAY` is `ON` by default
  (`AUTO` means the same), and where no Highway is found CMake fetches the
  release 1.4.0, builds it with ADS and installs it beside ADS, so that the
  prefetch of the structures, the vector kernels and the product of two
  words run on it (`ads.pc` and `ads-core.pc` then carry its defines and
  its two libraries instead of requiring `libhwy.pc`, which it installs
  where pkg-config does not look for `ads.pc`); `OFF` still leaves it out.
  The target of Bazel depends on
  the module `highway`, the recipes of the package managers on the package
  of Highway of their channel, with its contrib (the feature `contrib` of
  vcpkg and of xmake, the output `contrib` of Nix), and the port of WrapDB,
  which has no Highway, on that of the system. The installed ADS links the
  targets of the package of CMake of Highway where it has one, with their
  macros (`HWY_STATIC_DEFINE` of a static Highway, which MSVC needs), looks
  for its contrib also in the directory where it was found (the output
  `contrib` of Nix), and GCC, which rejects the static functions of Highway
  in a module, compiles the interfaces of the modules on copies of the
  headers of Highway with no such static (`cmake/ADSHighwayModule.cmake`,
  written again by `find_package(ADS)` and by `lib/makefile-mod`), while
  the units that include the headers compile on Highway as it is; on Boost,
  whose entities local to a unit GCC rejects as well, GCC compiles the
  interfaces of the modules without it, as where Boost is missing, while
  the headers keep it, the classes that follow Boost being in namespaces
  named after their backend. Sections 1.10.3, 1.10.4, 1.10.5 and 5.9 of
  the manual say so
- the kernels of `Simd.h` are compiled by default for the set of vector
  instructions that the flags of the compiler give (`HWY_COMPILE_ONLY_STATIC`),
  as those of `SimdInline.h`, each translation unit at about half the time and
  the memory of the compiler of the dispatch; the option `ADS_SIMD_DISPATCH`
  (`ON` in CMake, which the targets of ADS and the file of pkg-config carry to
  every unit of a client, `ADS_SIMD_DISPATCH=1` in the makefile) compiles them
  for every set that Highway knows and chooses one when the program runs, as
  before. The hashes and the files written are the same either way, and the
  units of a program may mix the two. Sections 1.9 and 1.10.4 of the manual say
  so, and the jobs `highway` and `sanitizers` of the CI test the dispatch
- the product of two words of 64 bits of `Wide.h` is `hwy::Mul128()` of
  Highway with `ADS_WITH_HIGHWAY`, one instruction of the processor, instead
  of `multiply()` of Boost.Multiprecision with `ADS_WITH_BOOST`, about 5
  instructions more; sections 1.6 and 17.3 of the manual and the theory page
  say so

- the workflow CI also builds and tests the library with the MSVC of Visual
  Studio 2022 (the runner `windows-2022`), besides that of 2026
- the README is short: what ADS is, a selection of the benchmarks against
  the standard library and the other libraries, how to install and use it,
  the libraries it works with, the documentation, the references and the
  license. What it described at length is in the manual: the layout of the
  headers, the build and the tests, the installation, the optional backends
  and the C++20 module in section 1.10, the style of the code and the build
  of the documentation in section A.10; the summary of the benchmarks, with
  the conditions of the machine, the noise and the parallel algorithms, is in
  `results/README.md`, and the map from the sections of the book and of the
  other sources to the headers and the tests in `test/README.md`. Hence
  `cmake/ads_sets.py` no longer writes a table of the sets into the README
  (Table 1.5 of the manual gives the set of each header), and
  `docs/apiref.py` takes the areas of the API reference from section 1.10.1
  of the manual
- the cells of `BucketQueue` lie in blocks of 2^16 instead of one vector:
  the first block grows as a vector up to that size and the others are
  allocated whole, so that a growth past the first block copies no cell and
  never holds the old cells next to the new ones (up to three times the
  cells at once with a vector that doubles), at the price of a load of the
  address of the block at each access to a cell; the order of the items,
  the interface and `cellBytes()` stay as they were. Section 9.9 of the
  manual says it, the test `heaps.bucket-queue-blocks` checks it
- section 25.5 of the manual says how several independent jobs share one
  pool: under `bulk()` the threads of a job that ends move by themselves to
  the jobs still open, while a pool holds one run at a time, so that jobs
  that each start long-lived workers need an executor each (a `TBBExecutor`
  on an arena of its own, or a `ThreadPool` each)
- section 24.11 of the manual gives the times of the two idle policies of
  `StealingFrontier` on the branch-and-bound of `bench-parallel`: the same
  up to 48 threads, while on 96 cores `IdlePolicy::SPIN` is faster by about
  11 to 14% only when a node costs nothing to evaluate, so that
  `IdlePolicy::PARK` stays the default
- `bench/zerocost.py` compares a jump or a call by its target (an
  instruction of the function, another function, or the cold part of the
  function by its section, whose distance depends on where the two lie in
  the object), the names of the targets with the policies left out also when
  the demangler leaves them mangled, and leaves out every padding of nops, so
  that two functions with the same code no longer differ by their places;
  it reads the relocations that `objdump -w` writes on the line of their
  instruction, which it used to skip, and with `--show` prints the code of
  each function that differs from its reference. The functions of the graphs
  with a static observer that wants none of their changes are compared with
  references of their own, both with every call inlined, since g++ inlines
  the change of a graph with a policy, which has one caller in the unit, and
  calls that of the plain graph, which has several.

- The events of the graphs are those of every structure of `Modification.h`,
  with the node or the arc as the handle: `NodeInserted` and `NodeDeleted`
  are `mod::Inserted< int , NodeKey >` and `mod::Erased< int , NodeKey >`,
  `EdgeInserted< W >` and `EdgeDeleted< W >` are `mod::Inserted< mod::Arc<> ,
  W >` and `mod::Erased< mod::Arc<> , W >` (the weight their key), and
  `WeightChanged< W >` is `mod::Changed< mod::Cost , mod::Arc<> , W >`, so
  that the names, the variant `GraphEvent< W >`, its order of the kinds and
  the masks of `GraphEvents` stay, and an aggregate written as before (e.g.,
  `WeightChanged< W >{ u , v , a , b }`) still builds the event, while a
  reader of the fields writes `e.h.u`, `e.h.v` and `e.key` for `e.u`, `e.v`
  and `e.w`, and `e.h` for the node; the inverses are `mod::inverse()` (the
  three of `ADS` kept), the events of the nodes have none, and a `notify()`
  of the first form must not throw on a deletion, as the `on()` of every
  erasure. The coalescing of a batch of a graph is the rule (1.15) of every
  structure keyed by the node and by the arc, with no specialization of
  `coalesce_traits`: the same net events as before, in the order of their
  first events instead of the nodes inserted first and those deleted last.
  The queue of `EventQueue` is a `mod::Pending` keyed by the node and by the
  arc, which consolidates each event as it arrives and keeps its effects, in
  place of a vector coalesced at the query (the protected member `f_q` is
  gone: `pending()` counts the events as they came), and the observers of
  `Reoptimization.h` have an `on()` of each event, so that they attach as
  they are to a graph of ADS and to an `ObservedGraph`; `notify()` and
  `mask()` (which now holds `REBUILT`) stay for the `Observable` through
  `GraphNotify`. `SpanningForestObserver` sets the ratio of its joins to 1
  with `EffectsPolicy< RatioPolicy >` too. The readers of the events in
  `LemonMirror`, `NetworKitMirror` and the module of Python follow the new
  fields

- `version()` of a subject is a counter of its own, which each revision
  increases with it (one addition per event delivered, or per kind at the
  close of a batch), instead of the sum of the revisions computed at each
  call; it is still that sum, which the test
  `engineered_modification.mod-revisions` checks after single events, a
  batch and a mute. The slot of `Pending` holds its key and its net event
  with two flags (whether the event has a key, whether the events of its key
  cancelled) instead of two `std::optional`, the key in an optional only
  when its type has no default constructor; the net events and their order
  are those of before, which `mod-coalesce-by-key` checks on a key of each
  kind. Sections 1.13 and 1.13.4 of the manual

- one spelling of the aliases of the events in the emitters, that of the
  dictionaries and of the trees: `ObservableArray` names its events
  `Assigned`, `Inserted`, `Erased` and `BulkErased`, `FenwickObserver`
  `Assigned`, `Inserted` and `Erased`, and `LemonTap` `Inserted` and
  `Erased` (the same types as before); section 1.15.1 of the manual, and the
  tests `engineered_emitters.emit-array` and `fenwick-observer`, and those
  of `LemonTap`, with the new names

- the idle workers of `StealingFrontier` sleep, once the spinning of their
  `Backoff` is over and no queue of another worker can give them pairs
  before the next operation of its owner, on an `EventCount` of the
  frontier, which an offer published, a queue that comes to hold two
  pairs, `stop()` and the end of the search notify, where they yielded the
  processor at each round for as long as a worker held the only pairs
  (e.g., the root of a branch-and-bound under evaluation), competing for
  the processors with it; the default of the new last parameter of the
  constructor, `IdlePolicy::PARK`, changes no pair returned and no steal,
  only the use of the processors, and `IdlePolicy::SPIN` keeps the workers
  yielding, with no notification; the pushes and the pops that make no
  queue ready test nothing more, those that do run the fence and the read
  of the waiters of `notify()`, and `parks()` counts the sleeps, with
  `idlePolicy()` (Lemma 24.26 of the manual, on the wake-ups that cannot
  be lost, the later lemmas of chapter 24 renumbered; the test
  `engineered_runtime.stealing-frontier-park`, the other tests of the
  frontier with both policies, and the cell "ADS::StealingFrontier spin"
  of `bench/parallel.cpp`)

- the events of a handle of `ConcurrentBTreeMap` end with `mod::Rebuilt`,
  and a handle holds its subject as a `mod::SubjectMember`: a handle moved
  has no observers and those of the source, which tells nothing more, are
  told `Rebuilt`, so that a handle of `Dynamic<>` can be moved as one of
  `NoObservers` (section 24.15 of the manual, and the test
  `concurrent-btree-map-observers`)

- every structure that tells its changes delivers `Erased` (and
  `BulkErased`, and the erasure of an edge of `LinkCutTree`) after the
  removal, as every other event, in a batch and out of one alike, so that
  an observer that reads the structure in its `on()` finds the item gone:
  `IndexedDaryHeap`, `WorkingSetHeap`, `DialQueue`, `RadixHeap` (whose
  `extractBelow()` tells the erasures after the whole extraction),
  `BucketQueue`, `ObservableArray::pop_back()`, `BTree`, `DenseHashMap`,
  `BasicRoaringBitmap`, `JoinTree` and `LinkCutTree`; the heaps tell it
  after the removal and before the `Relocated` that fill the place left
  empty. An observer that must read the structure before the change does so
  in `prepare( e )`, which every emitter calls before it; the bridge to the
  observers of LEMON, whose graphs call their observers before an erasure,
  is the one exception. This changes what an observer reads in `on()` of an
  erasure outside a batch (the events themselves, which carry the key and
  the value erased, are the same), and is stated in section 1.13 of the
  manual, in section 10.5 for the Roaring bitmap, and in the checks of
  `test/RoaringChecks.h`, which find an item erased gone from the set
- every structure that tells its changes holds its subject as a
  `mod::SubjectMember`, which is now the subject itself (a class derived
  from it) and has one rule for the copies, the moves and the assignments:
  a copy or a move has no observers, an assignment (by copy or by move)
  keeps the observers of the target and tells them `Rebuilt`, and the source
  of a move keeps its observers and tells them `Rebuilt`, unless the
  structure tells it `Cleared` itself; hence, `PointerTable`, the heaps and
  queues, `ObservableArray`, `DisjointSets`, `LinkCutTree` and `GridGraph`
  are copied with `Dynamic<>` too (with `Dynamic<>` their copy was
  deleted), `BTree` is moved, and an assignment or a move no longer leaves
  the observers of the target or of the source with a content they were
  not told about; `SubjectMember` with `NoObservers` is copied and moved
  trivially, and the subject of an inner block (`Relay`) is copied and
  moved as it is. Proposition 1.1 of the manual states the rule, with the
  precondition that the member be the last of its structure
- `GridGraph` and `lemon_interop::ObservedMap` list `mod::Rebuilt`, which
  the end of a mute (and, for the grid, an assignment) sends, so that their
  observers learn that a change went untold

- `Pending` and `coalesceByKey()` join a later event of a key to the net
  event of the key only when it commutes with every event placed after that
  net event, by the commutation of the list, and start a new net event of
  the key after such a barrier otherwise, so that no event moves across one
  with which it does not commute (e.g., a later change of the cost of an
  edge across an intervening change of a goal, which a search that applies
  the events against the model it reads would get in the wrong order); with
  no declaration in the list, the barriers are the events with no key.
  This changes the net events of a history in which an event with no key,
  or one that the list declares not to commute, falls between two events of
  one key: the previous behavior, correct only when every such pair
  commutes, is kept by `mod::commute_all`, which the coalescing of the
  graphs uses. A key whose events cancelled and that comes back after a
  barrier also takes a new place after it. Lemma 1.21 and Proposition 1.2 of
  the manual are stated with the commutation, and `key` is called exactly
  once per event, in their order, as a documented guarantee
- an observer with `erasures_first` receives the erasures first only within
  a run of events of items that commute by the trait of the list, the run
  ending before an event that does not commute with one already in it;
  with no declaration in the list all the events of items commute, and the
  runs are bounded by the other events alone (Lemma 1.22 of the manual)

- a batch collects only the events that someone wants when they are
  emitted (`Subject::emit()` tests `live()` inside a batch too), so that
  an event that nobody wants is never built, wrapped or stored, and
  `SubjectMember::wants()` is true inside a batch only for the kinds that
  someone wants; a `Cleared` or a `Rebuilt` of a structure with inner
  blocks drops only its own events before it in a batch, and keeps those
  of its blocks, which an observer of a block alone would otherwise lose;
  the coalescing per block puts the events in the order of their blocks by
  one counting sort, reuses one vector per tag and copies a block of one
  event as it is
- `Static<>`, the static policy with no observer, binds the subject of
  `NoObservers`, which holds no member (no buffer, no counter of the
  revisions), since nobody may listen to it
- `checkpoint()`, `revertible()` and `rollback()` of `ObservedGraph` exist
  when its subject collects the events of its batches itself
  (`Subject::collects`, true for the subjects of the policies and false for
  `NoObservers` and for an inner block, whose root holds the buffer), in
  place of the test `! Subject::none`, which is the same on every policy
  but `Relay`
- the walk down of `DaryHeap` (by `pop()`, `erase()`, `assign()` and the
  walk from the bottom up) takes the best of the $D$ children of a node
  that has them all by a fixed sequence of $D - 1$ selects, with no loop
  and no test of the end, the loop being left to the last parent; the
  scan of the neighbors of `GridGraph` reads each side once for its two
  corners, chooses the rule on the corners once per call, and takes the
  sides from the bounds alone on a map with no vector of costs; the cells
  `open` of `bench-bestfirst` (the OPEN list of an A* against
  `boost::heap::d_ary_heap` and `std::priority_queue`) and `grid-scan` of
  `bench-graphs` (against a plain scan and the `grid_graph` of Boost), and
  sections 9.4 and 14.6 of the manual

- the coalescing of the batches of the graphs, `coalesce()` of
  `Observable.h`, is written on `coalesceByKey()`: the events of an edge
  composed by the weight before the first and after the last, those of the
  nodes kept in place and then put first (the insertions) and last (the
  deletions), with the same net effect as before

- `TabulationHash` reads the words of the 4 high bytes of a key below
  2^32, all zero, as their XOR kept by the constructor, so that such a
  key costs the 4 lookups of the tabulation of 4 bytes of the
  `LinearHashTable` of Morin's book instead of 8, with the same hash; the
  test `engineered.random-hashing` checks the two paths against each other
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
- `MaxFlowObserver` solves from scratch by `PUSH_RELABEL` by default, the
  way given by the new last argument of its constructor (`cold`), the
  repairs staying by `how`; with more events than its policy repairs it
  keeps its network, sets the capacities of the events by the numbers of
  their arcs, sets the flow to zero and solves on it, instead of building
  a network and the table of its arcs again from the graph, which it does
  only at the first query and after `Rebuilt`. Section 14.13.2 of the
  manual says so, the test `engineered_dynamic.reopt-max-flow-cold`
  checks it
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
  to 1 puts it on Boost as before, as the table of the policy
  `BoostPlaces`, whose name differs from that of the table of ADS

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
- `bwt()`, `HuffmanFMIndex`, `RIndex`, `MoveRIndex` and `FMIndex` build
  the suffix array of the text by the `suffixArray()` of
  `SuffixSorting.h`, on entries of 32 bits below 2^31 - 1 bytes, with the
  row of the sentinel by the arithmetic of the indices instead of an
  insertion at the front; the construction of `FMIndex` runs 2.4 times
  fewer instructions, with 11 bytes of heap per symbol at the peak instead
  of 55
- `lz77ParseLinear()`, `lzBicriteriaParse()`, `SuffixArray` and the
  `SuffixTree` of `Build::suffixArray` take the suffix array of
  `withSuffixArray()` or of the engineered `suffixArray()`, and the LCP
  array of the bytes from `lcpArrayPhi()`, instead of `suffixArraySais()`,
  which stays as the algorithm of the book: 2.4 times fewer instructions
  for the parse of LZ77, 1.5 times for `SuffixArray`, 1.2 times for the
  suffix tree and 1.1 times for the bicriteria parse, and 3.4 and 1.4
  times fewer bytes at the peak of the two parses; the arrays are the same
- `RIndex` and `MoveRIndex` take texts of any length, whose places they
  already kept in widths fitted to the text: the precondition of fewer
  than 2^32 bytes is gone
- `RRRBitVector::operator[]` decodes the offset of the block once, down to
  the place of the bit, instead of computing two ranks: 1.7 times fewer
  instructions and 1.3 times fewer mispredicted branches per access
- `RIndex::locate()` takes the rank of the step of the toehold from the run
  that the search of the step already found, instead of a second
  predecessor search: 1.15 times fewer instructions per occurrence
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
  most 4096 blocks (`kBlocks`, 256 before), or into at most the blocks of
  the new last parameter of `blocksOf()`, `parallelForBlocks()`,
  `parallelFor()` and `parallelReduce()`, and the partial results of
  `parallelReduce()` take a line of the cache each, so that its threads no
  longer write to the same lines; a loop of at least 4096 grains gives work
  to up to 4096 threads, instead of 256, and the claims stay few, since the
  pool claims runs of blocks
- the jobs of `ThreadPool::bulk()` claim runs of max(1, floor(r / (2 p)))
  consecutive calls when r are left, by one compare-and-swap each (the
  guided self-scheduling of Polychronopoulos and Kuck), instead of one call
  per fetch-and-add: a job of n calls makes O(p log(n / p)) claims, and the
  bound of Lemma 25.4 still holds. The test
  `engineered_parallel.parallel-blocks-runs` checks the bound on the claims
- the jobs of `ThreadPool::bulk()` give out their places as seats on a
  board of the pool, one word that the idle workers read before the deques
  and that a seat lowers by one compare-and-swap, and push tokens on the
  deque of the caller only when the job of another call holds the board
  (a job nested in a call of a job); a worker starts a job by one read and
  one compare-and-swap on one line instead of looking through the deques
  for the deque of the caller, and the caller pushes and takes back no
  token. The calling thread of an empty `bulk()` of p calls runs 287
  instructions instead of 337 at p = 2, 461 instead of 907 at p = 8, 1157
  instead of 3187 at p = 32 and 3930 instead of 12273 at p = 128 (by
  callgrind); `invoke()` and `run()` keep their cost. The test
  `engineered_parallel.thread-pool-board` mixes the two kinds of jobs, and
  section 25.3 of the manual (Lemma 25.3) says why a seat belongs to the
  job read with the word
- `parallelReduce()` combines its partial results by a tree of two levels
  that depends only on their number B: the groups of 64 consecutive blocks
  (`kReduceFan`) folded from their first, in parallel, and then the groups
  folded from `id`, so that its depth is O(n / B + 64 + B / 64) instead of
  O(n / B + B); for B <= 64 it is the fold of before. The result is the same
  on every executor, as before, but on floating point numbers it may differ
  in the last bits from that of 0.1.0, whose blocks and grouping were
  others. Section 25.6 of the manual describes the tree, and the test
  `engineered_parallel.parallel-blocks-runs` checks the grouping on every
  executor
- `MeshChannels`, the default channels of every executor, makes the queue of
  a pair of workers at the first push of its sender, instead of the p^2
  queues at construction: the channels of p workers take a pointer per pair
  and a queue per pair that communicated, 1.2 MB at p = 384 where the p^2
  queues of 1024 messages of 16 bytes took about 2.4 GB, and a drain skips
  the pairs with no queue. Section 25.13 of the manual says so, the test
  `engineered_runtime.channels-mesh-lazy` checks it
- `MPSCInbox` takes its cells from blocks of 64 of each producing thread,
  which the consumers give back once they took all their messages, instead
  of allocating a cell per message for the consumer to free, and a push
  wakes the consumer only when it finds the inbox empty; `takeInto()`
  appends the messages taken to a vector that keeps its room
- `MPSCInbox` raises the flag of a lane, by which a producer knows that the
  consumer may sleep, only in the last take of `waitTake()` before the
  sleep, after the consumer announced itself, instead of at each take that
  found the lane empty, and the flag lies on a line of its own, apart from
  the blocks given back: a consumer that keeps up with `take()` no longer
  makes the next push of each producer pay a second sequentially consistent
  store and the fence of `notify()`. Section 24.4 of the manual says so,
  with the proof of the wake-ups, and the test
  `engineered_queues.mpsc-inbox-arm` checks that no wake-up is lost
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
- the README no longer gives a ratio for the connected components against
  Afforest of the GAP benchmark suite, which the next campaign measures
  again; sections 17.8 and C.21 of the manual state why the backend of
  Hurchalla and libsais are kept as options, off by default (ADS keeps its
  own code where it is at least as fast, or where the modifications need
  it, and delegates the rest), and section 25.8 when the parallel product
  on the merge path pays (rows from a power law, many threads) and that
  it gives up the bitwise equality of `SpmvSplit::rows`, the default
- the manual marks with "since 0.2.0" the classes, functions, options,
  parameters, defaults and behaviours added or changed after the release
  0.1.0, where it introduces them

- the destructors of `Batch`, `Quiet` and `Channel` throw nothing: an
  exception of an observer at the close goes on from `close()` (`end()` of
  a mute), and the destructor drops it after the observers have been told,
  so that a batch and a mute that unwind together no longer call
  `std::terminate`; the number of a detached dynamic observer is given to
  the next one attached. Section 1.13 of the manual says so
- a change that an observer makes from its `on()`, inside a delivery, is
  collected as in a batch and sent, coalesced, right after the delivery,
  instead of at once: every observer hears it after the event that caused
  it, the order of a queued design, while an event told outside any
  delivery takes the synchronous path as before; the events of `now()` are
  still told at once. `bench/zerocost.py --strict` leaves out the count of
  the delivery of `now()` and the test of the open batch of `ObservedGraph`
  (its list `PAYING`), which the order of the changes and the rollback of
  the graph need. Section 1.13 of the manual states the rule, the test
  `engineered_modification.mod-reentrant` checks it
- `semisort()`, and `groupByKey()`, `histogramByKey()` and
  `removeDuplicates()` that run on it, mix by `hashWord()` a hash that does
  not declare `is_avalanching`, as the hash tables do, and regroup a run of
  equal top bits by a sort on the whole hashes and on the places, then by
  the keys only among equal hashes: $O( n )$ expected with `std::hash` of
  an integer (the identity), which put all the keys in one run regrouped by
  a scan per key, $\Theta( n^2 )$ before; the order of the groups changes
  for such a hash. Section 25.6 of the manual says so, the test
  `complexity.ch25` counts the comparisons of the keys at two sizes
- `BTreeMap` counts the header of a node (its two links and its count)
  in its $B$ bytes: $L$ and $I$ are the most pairs and keys that fit with
  it, 30 and 30 for keys and values of 64 bits instead of 32 and 32, so
  that a node of the default 512 bytes takes 8 lines of the cache instead
  of 9 (11% less memory per node), a lookup and a removal among
  $2 \cdot 10^5$ keys taking about 5% fewer instructions and an insertion
  about 3% more, for its more frequent splits; the counts of `R` stay on
  top, with $I$ unchanged by them; `ConcurrentBTreeMap` checks that its
  header is no larger than the one its capacities assume
- `store()` to a path writes a file of a new name in the directory of the
  target and renames it to the target once complete, so that a failure
  leaves the old file and a mapping of it keeps reading it, instead of
  truncating the target in place; its message keeps the cause
- the files of `VectorQuotientFilter` are of version 2, its blocks listing
  their fields; a file of version 1 is still read, in either byte order
- the changes of the structures with observers attached go through
  functions never inlined but no longer cold (`ADS_TOLD_PATH`), which GCC
  compiled for size: an insertion and an erasure of a `DenseHashMap` with
  one observer take 449 instructions instead of 767 on the scalar code, and
  262 instead of 284 with Highway, and the probe without Highway reads its
  word of control by one load
- the volumes, the weights, the coins and the items that index a table in
  `unboundedKnapsack()`, `minValueExactWeight()`, `coinChangeWays()` and
  `subsetSumCount()` are `std::integral`, so that a fractional volume,
  which the table truncated to 0 and on which `unboundedKnapsack()` never
  ended, is refused at compile time; `freivalds()` refuses the floating
  point and the unsigned types, on which its bound of 1/2 and its certain
  false do not hold, and `longestSegmentAverageAtLeast()` the unsigned
  ones, whose items $q D[ k ] - p$ wrapped; `lineAssignment()` sums an
  integer type of at most 32 bits in the integers of 64 bits of its sign
  by default (`detail::AssignmentCost`), since the sum of two differences
  of `int` overflowed an `int`; `akraBazzi()` takes an exponent within
  $10^{-12}$ of an integer as that integer, as `master()` does, so that
  the two give the same `Growth`; `selectionSampling()` takes a position
  by an integer uniform in $[ 0 , N - t )$, exact and certain at the end
  of the range, instead of a real of `std::generate_canonical`, which may
  return 1 (the sample of a seed changes); `towers()` opens a tower when
  the distance $x - t$ exceeds $d$, as its audit computes it, and lowers a
  tower that rounds to more than $d$ from its house; `mcNaughton()` gives
  what rounding leaves to the last processor and returns the latest end
  as the length; `SellMatrix` keeps the length of each row (4 m bytes) and
  masks the places of padding in `multiply()` and `addLanes()`, so that an
  infinite entry of x gives the result of CSR, not a NaN. Chapters 13, 17
  and 20 of the manual say so, and chapters 13, 14 and 19 state the depths
  of the recursions of `knapsackMemo()`, `dpll()` and `sudoku()` and the
  rule of the floating weights of the shortest paths
- the double hashing of `OpenHashTable` with a `PlaceHash` takes its step
  from the bits of the hash that follow those of the place (the high bits
  of `h( k )` when the hash is also a function of the key, as
  `MultiplicativeHash` and `TabulationHash`, else the place of the key in
  a table of $m^2$ places), where the step came from the place alone and
  was 1 for every key, so that the double hashing was the linear
  inspection with its primary clustering; the places of the inspections of
  such a table change. The step costs about 6 instructions per operation
  of the table, the test of the inspection included, i.e., about 4 % more
  instructions for the double hashing and for the linear inspection alike
  on a table that stays in the cache. The test `ch07.sec7.3.place-hash`
  counts the places of $10^5$ unsuccessful searches at the load 0.45, and
  section 7.5 of the manual says so

### Deprecated

- the aliases `Assign`, `Insert`, `Erase` and `BulkErase` of the events of
  `ObservableArray` (and the first three of `FenwickObserver`, the middle
  two of `LemonTap`), kept as aliases of the new names marked
  `[[deprecated]]`, so that a program written with them compiles with a
  warning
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
- `kOptNeighbours()` of `Heuristics.h`, renamed `kOptNeighbors()` with the
  American spelling (see Changed) and kept as an alias marked
  `[[deprecated]]`, so that a program written with it compiles with a
  warning; section 20.9 and Table 1.7 of the manual say so

### Fixed

- a client built with `ADS_WITH_OPENMP` on MSVC compiled no unit that
  includes `OpenMPExecutor.h`, since the task groups made an `omp task`,
  which the OpenMP 2.0 of `/openmp` lacks (error C7660): with
  `ADS_WITH_OPENMP` the CMake of ADS and `find_package(ADS)` ask on MSVC
  for the runtime of LLVM (`OpenMP_RUNTIME_MSVC` set to `llvm` unless the
  client has set it, from CMake 3.30, and the option `/openmp:llvm` on
  `ADS::ADS` before), which has the tasks while its `_OPENMP` stays
  200203, so that a test at configure time defines `ADS_OPENMP_TASKS`
  where a task compiles on such an `_OPENMP`; on an OpenMP older than 3.0
  (`_OPENMP` below 200805) without `ADS_OPENMP_TASKS` the task group makes
  no task of OpenMP and the thread that waits makes them all (since 0.2.0,
  `include/ADS/parallel/OpenMPExecutor.h`, section 25.16 and appendix C.8
  of the manual); job `runtime` builds and runs the tests of the executor
  of OpenMP with MSVC
- the lookups of `ConcurrentFlatTable` whose pairs lie in the words read
  the tags of their places again, also when the bytes of a key say all of
  it: without tags a lookup read a line of words at once, three times the
  instructions, and on 10^6 keys of 64 bits, whose words do not fit in
  the cache while their tags do, it was 1.5 to 2 times slower on the keys
  there and 3.5 to 5 times on the absent ones; the pairs in nodes are
  looked for one word at a time again, up to the key or a word 0, with
  3 times fewer instructions and 2.7 times fewer mispredicted branches
  than the line; section 24.8 and the theory page of the concurrent
  structures
- the intersections by blocks of `intersect()` and of the arrays of
  `RoaringBitmap` (and the compaction of the suffix sorting) compress the
  common items in a register and store the whole vector, since the
  compression into the memory, which Highway emits on the targets of
  AVX-512 that it takes from the flags of the compiler, is microcode on
  Zen 4: on an EPYC 9654 the intersection of two lists of equal length
  was 5.5 times slower, and that of the arrays of the Roaring bitmaps up
  to 5 times, than with the compression in a register, which the dispatch
  of the kernels at run time had chosen there; elsewhere the same store
  takes 2% to 40% fewer instructions than the compressed store (a store
  per lane on the targets without compression)
- `DaryHeap` takes the best of the children by a loop again, whose code
  keeps the comparisons out of the branches: the fixed sequence of
  selects of the index, with a third fewer instructions, left branches on
  the order of the items that the data do not predict, 3.7 times the
  mispredictions of the loop in the drain of `bench/priority.cpp`, and
  the drain and the hold of a heap of 4 children were 1.5 to 1.85 times
  slower with it; section 9.4 of the manual
- the parallel stable sort of floating point numbers of at most 32
  distinct values counts them, as the other sort does, unless both -0
  and +0 are there: it sent them all to the tree of splitters, and on 16
  values it did not scale (1.08 ns per item on 8 threads against 1.21 on
  one); section 25 of the manual
- the reference of the API documents the public names that had no comment
  of Doxygen: the macros of the backends and of the options
  (`ADS_FLAT_CAS16`, `ADS_FLATHASH_BOOST`, `ADS_BWT_LIBSAIS`,
  `ADS_BIGINT_GMP`, `ADS_RATIONAL_GMP`, `ADS_GEMM_BLAS`, `ADS_NT_HURCHALLA`,
  `ADS_RANDOM_BOOST`, `ADS_BYTESWAP_BOOST`, `ADS_AFFINITY_HWLOC`,
  `ADS_SMALLVECTOR_BOOST`, `ADS_ROARING_CROARING`, `ADS_RUNTIME_API`,
  `ADS_SORT_FORWARD`, `ADS_UNPOISON`) and those that spell the levels and
  the configurations, three tags of the queries of `Capabilities.h`, the
  operators of `NoCount`, `rebind`, `allocate()`, `deallocate()` and the
  converting constructor of `MappableAllocator`, `bound()`, `hasNode()`
  and `V()` of `StaticGraph`, the counts of `VisitCounts`, the constructor
  of `DfsSchema`, the arithmetic of the iterators of `Iterators.h` and of
  `TieredVector`, `AssemblyWorkspace::Vector` and
  `SparseMatrix::const_iterator`; the macros of MPI, FastFlow and Highway
  that the headers set are left out of it. The comment `///<` of an alias
  in a file that defines a concept went, under Doxygen 1.17, to the
  declaration after the alias (e.g., `ConcurrentFlatTable::Key`, the
  `result_type` of the generators, `Xoshiro256`, `Philox4x32`,
  `PackedMemoryArray::key_type`): `docs/doxygen/autobrief.py` writes it
  before the alias, and `docs/build.sh` fails if the XML still has one
  misplaced; the base of `exact_associative`, a condition that Breathe
  could not read, is a function of `detail`, and the notes of design of
  `docs/design` are no pages of the Sphinx site, which warned on both;
  and `docs/linkcheck.py` finds no broken link: two `\manual` of
  `sequence.dox` on one line each, `ObservedMap` in the table of the
  observers of chapter 1, and `BoostPlaces`, `ConstMap` and `JumpTrie`
  among the names of `manual/build/hooks.py` that are not of the reference
- the reclamations of `Reclaim.h` free a node only after a sequentially
  consistent fence that follows its unlink, so that an unlink of any order
  (e.g., a compare-and-swap with `acq_rel`) no longer lets a reader that
  reached the node before it be missed by the scan of the hazard pointers
  or by the label of the epochs (store buffering, which GenMC shows on the
  harnesses without the fence) (since 0.2.0)
- `EventCount::commitWait( k )` sleeps until the epoch has passed $k$:
  with the copy of the epoch behind the word, the wait returned at once
  and left the announcement of the waiter in the count, which a later
  `prepareWait()` of the same thread raised again, i.e., the waiters
  announced could be more than the threads that wait (since 0.2.0)
- `MPIMailbox` refuses with `std::length_error`, at every level of the
  contracts, a batch whose bytes do not fit the `int` of `MPI_Isend`, at
  `post()` before the count of the messages sent, where before the size
  was narrowed in silence (since 0.2.0)

- `knapsackBB()` prunes on the floor of the fractional bound, computed
  exactly in integers, where it summed the bound in `double`: a node with
  bound 10.5 against an incumbent of 10 was expanded, and above $2^{53}$ the
  rounding pruned the optimum (`knapsackBB( { 1L << 60 , 1 } , { 1 , 1 } ,
  2 )` gave $2^{60}$ in place of $2^{60} + 1$); `detail::Int128` takes the
  integers of at most 64 bits, so that an `__int128` is no longer cut to
  its low word under the dialects of GNU; `ScratchBuffer` starts the
  lifetime of its bytes, so that the queue of `int` of the parallel BFS
  after its bitmaps of words is defined behaviour; the README of
  `packaging/` says which recipes are in the index of their channel (none
  yet), section D.14 of the manual that a program takes one ADS, given to
  every library by `FETCHCONTENT_SOURCE_DIR_ADS`, and chapter 1 cites the
  early cutoff of the build systems (Mokhov, Mitchell and Peyton Jones
  2018); the contracts of `noexcept` functions,
  which end the program, are documented (since 0.2.0). The tests
  `beyond.knapsack-heuristics`, `memory.size-class-allocator` and
  `engineered_memory.object-pool-epochs`

- the shortest paths poll a `metered` policy at each node lost and at each
  extraction of a repair with its work so far, with which a repair that
  grows is abandoned (with the polls of the fixed thresholds, at the
  reinsertions only and with the work at the start, it never was with
  \beta = 0); a policy that is not metered, `RatioPolicy` among them, is
  polled as before, with the same answers and counts (since 0.2.0)
- `BasicCsrMatrix::sorted()`, hence the loader of a file, rejects a row
  pointer past the items before reading the columns of its row: a file
  whose row pointers rise past the items and fall back to their number at
  the last row was read past the end of the columns (found by ASan on
  `engineered_hostile.hostile-files-indexes`) (since 0.2.0)
- `independentSet()` (`Problems.h`) returns the empty set for k < 0, as
  `clique()`, with the postcondition on max{ k , 0 } nodes (a k < 0, which
  the reduction from VERTEX COVER gives for a cover larger than the graph,
  failed it); `bbTsp()` and `littleTsp()` (`BranchAndBound.h`) give one city
  the cost D[0][0] of its loop, as `tsp()` and `tourCost()` (0 before);
  `subsetSumDP()` (`Pseudopolynomial.h`) appends its n + 1 rows to a
  `*rows` that is not empty (its postcondition failed there), and answers a
  k above the sum of A in O(n) with no row of k + 1 bits when no rows are
  asked; `twoSat()` (`EasyCases.h`) builds an `ArrayGraph` of the
  implications, O(n + m) as its header says (the insertions in a
  `ListGraph` cost Theta(n^2) on the clauses x1 or xj), and the literal
  `INT_MIN` is refused by the precondition instead of reaching an undefined
  `std::abs()`; `LinearCongruential::period()` (`RandomNumbers.h`) skips
  the tail of at most 64 numbers before the cycle detection of Brent, so
  that `LinearCongruential( 2 , 0 , 1024 , 1 ).period( 4 )` is 1 (0
  before). The tests `ch18.ex18.11`, `ch19.sec19.1.subset-sum`,
  `contract_intractable.branch-and-bound`, `contract_complexity.easy-cases`
  and `taocp.random-numbers` check them, and chapters 17 and 20 of the
  manual say so
- the claims of chapters 13, 17 and 20 stated as the code meets them: the
  precision of `akraBazziExponent()` is that of the residual |f(p) - 1|,
  not of p, which an f flat near the root puts farther (`AkraBazzi.h`);
  `linear()` takes an a <= 1 + 10^-12 as 1 (`MasterTheorem.h`); the bound
  2n of `BinaryCounter.h` holds for n >= 1 increments from all zeros, and
  the audit of `add()` costs Theta(k) at level 3; `schedulingDP()` takes
  O(n (d + 1)^m m^3 log(d + 1)) time with its ordered map; the products of
  `BigInteger` are O(n log n) up to the 2^25 words of the NTT, with levels
  of Karatsuba beyond (table 17.1); `Chooser::choices()` is empty after a
  NO; the pseudocode of `cycleToPath()` starts the path at n and ends it at
  0; `longestPathDag()` refuses a loop, the one problem of `Problems.h`
  that does not ignore the diagonal; `independentSet()` negates the test of
  line 6 of `clique()`
- The headers of Highway reach a client as system headers also when CMake
  fetches Highway and builds it with ADS (the property
  `INTERFACE_SYSTEM_INCLUDE_DIRECTORIES` of `ADS::Highway`, as the found
  Highway, an imported target, already had them), in `ads.pc` (`-isystem`)
  and in the makefile, so that a client built with `-Wpedantic` gets no
  warning on the `__int128` of `hwy/base.h`; the test `highway-pedantic`
  compiles the headers of ADS that include Highway with `-Wpedantic
  -Werror`, and section 1.10.4 of the manual says so
- `feedbackFarm()` on `FastFlowExecutor` with fewer processors than its
  $w + 1$ threads (`availableCpus()`) runs the farm of FastFlow in its
  blocking mode (since 0.2.0, `include/ADS/parallel/impl/Farm.tpp`,
  section 25.14 of the manual): the nodes of FastFlow poll their queues
  without leaving the processor, so that a node waiting for a task or a
  result held the processor of the node it waited for until the end of
  its slice of time; a farm of 8 workers on 4 processors, or of 2 workers
  that wait for each other on 2, took a minute or more where it now takes
  less than a second, and once more than the 900 s of a test of a client
  under ThreadSanitizer
- `feedbackFarm()` on `FastFlowExecutor` under ThreadSanitizer
  (`ADS_SANITIZE_THREAD`) tells the sanitizer the hand-off of each task and
  of each result by `__tsan_release()` and `__tsan_acquire()` on the object
  passed (`include/ADS/parallel/impl/Farm.tpp`): the sanitizer does not
  model the fences that order it, and the queues of FastFlow pass the
  pointers without atomic operations, so that every task and every result
  read as a race, whose report, even when suppressed, costs the replay of a
  trace; a test of a client that took more than 1000 s now takes about 45
- the bounds of the manual and of the Doxygen that the code does not meet
  are stated as the code meets them, with the condition or the qualifier
  that was missing (amortized, expected, in the largest size held, for
  the default arguments, from a size on), in every chapter but 14 and in
  appendices B, C and Y: among them the removal of `CuckooHashTable`,
  $O( 1 )$ amortized and not in the worst case, the space of the
  structures whose vectors never shrink, the directory of `RankSelect`,
  25 % of the bits for the rank alone and about 53 % with both
  inventories of the select, the select-based $O( 1 )$ bounds, which are
  $O( \log( m / 256 ) )$ on a sparse group, the peak of
  `lzBicriteriaParse()`, about 8 words per character, the parallel sort
  on $k$ distinct keys, $O( n \log k )$ comparisons from $n = 2^{20}$ on,
  the vectors that the parallel kernels return, initialized on the
  caller, the opening of `restoreMapped()`, $O( 1 )$ only when every
  large array is a view of the file, and the comparisons of the natural
  merge sort of a list and of `lowerBound()`; the test `complexity`
  counts those of `listSort()`, `lowerBound()`, `insertionSort()` and the
  places of a cuckoo table after removals. The counter of the moves of
  `listInsertionSort()` gives $2 n$ on a store other than a vector, where
  it gave $n$
- The filters and the perfect hash functions of strings read the files
  written under another standard library: their `persistTag()` counted
  the size of `std::string`, 32 bytes in libstdc++ and in the library of
  MSVC and 24 in libc++ and on 32 bits, and now counts 32 for every
  `std::basic_string` (`detail::persistKeySize()`), so that a file of
  libstdc++ is read under libc++, and a file of 0.1.0 written under libc++
  is no longer read
- `semisort()` finds the runs of equal top bits before regrouping them in
  parallel, so that the thread of a run reads no place of the next run,
  which another thread may be rewriting (a data race under TSan, seen once
  the keys are hashed with a random key)
- the hash of the integers by `FastHash`, one folded product of the key and
  of a word, spread the keys that differ in some of their bits only (the
  words $k 2^c$, the multiples $3 k$, the codes of Gray, even consecutive
  words, and the strings up to 32 bytes, or from 65 to 256 in their last 16
  bytes, that differ in 4 bytes) on a lattice of the bits of the hash, so
  that for about one seed in three the bins and the fingerprints of the
  tables and filters were far from uniform (the false positives of a
  `PrefixFilter` of the keys $k 2^{32}$ above 1.15 times the analysis under
  49 seeds of 400, up to 169 times it), and a bit of the key flipped some
  bits of the hash always or never; the keyed hashes end with the mixed
  product of wyhash [see Changed], under which the sets measured fill the
  cells as random keys under every seed and the avalanche is full. The test
  `hashing.prefix-filter` runs again under the seed of the process, and
  states the probability with which a random hash misses its bands of the
  false positives, which `PrefixFilter::falsePositiveRate()` now documents
  (a Chernoff bound, below 0.4 % each, about $2 \cdot 10^{-5}$ by the
  normal approximation)
- the stripes of the strings of more than 256 bytes are hashed by the kernel
  of Highway only on a little-endian machine, and by the scalar code on a
  big-endian one, whose kernel loaded the words in the byte order of the
  machine, so that the hash of a long string is the same on every machine
  and in every build
- keys and orders that disagreed with `<`: the PGM indexes on floating keys
  and the parallel sort put -0 after +0; `Trie` and `RadixTree` ordered the
  bytes above 127 first, as signed `char`s; `TwoLevelDictionary` lost the
  strings after a repeated anchor; `insertionSortSentinel()` was not stable;
  `ConcurrentFlatTable` and `SingleWriterFlatTable` stored -0 apart from
  the zero key; `learnedSort()` claimed the result of `sort()` bit for bit,
  which holds up to the order of -0 and +0
- shifts and widths: `MementoFilter` on storage of 64 bits shifted by a
  negative count; the counts of `CountingQuotientFilter` wrapped at 2^64;
  `freivalds()` and `halfSatisfiable()` took the lowest bit of the
  generator, constant for some of them, and the majority of the latter
  could overflow; the stamps of the observer of the spanning forest
  wrapped; `ConsensusRecSplit` with an overhead too large for its K stored
  fragments of more than 63 bits, whose bits are now capped at 63, so that
  every overhead $0 < \varepsilon \le 1$ builds for every K;
  `scaleFrequencies()` took any number of bits, and the files of
  `MinimalPerfectHash` and `GrafiteFilter` widths that their shifts cannot
  take
- the exceptions of the sequential structures: `MinStack::push()`,
  `MinQueue`, `MinDeque::deal()`, `ArrayStack::push()` (counted after the
  assignment) and `CubishArrayStack` (a leaf kept for each middle block of
  its cascade before an item moves) leave the structure as it was when a
  copy, a comparison or an allocation throws; the tries (`Trie`, `RadixTree`,
  `AdaptiveRadixTree`, `BitmapTrie`, `JumpTrie`, `YFastTrie`),
  `RoaringBitmap`, `LinkedHashSet` (but for the growth of its index), the
  linked heaps, `IndexedHeapPair` (for a copy that throws, `IndexedDaryHeap`
  moving the items it sifts) and `DynamicPGMIndex::put()` (which keeps the
  levels it merges until the new one is in place, 17% more memory at the peak
  of a merge) make what they allocate before they link it, or take it away
  again, so that a throw no longer loses keys or leaves a node half linked;
  `ExactCover::solve()` restores its links when `visit` throws;
  `PositionIndex::renumber()` reserves the keys to drop before any position
  changes; `join()`, `minimumHeightSearchTree()`, `cartesianBinaryTree()` and
  `expressionTree()` free their nodes when an allocation throws;
  `RootishArrayStack::insert()` grows before the last item moves;
  `DualArrayDeque` pushes no reference to its own item into a storage that
  may reallocate; `OrderMaintenanceList` takes its bucket before the node, so
  that a throwing first insertion leaves no node with a null bucket; a
  self-move of `DiskFile` keeps the file; the check of the invariant of
  `Treap`, at the level 3 of the contracts, allocates nothing up to a depth
  of 64, so that it does not throw where the operation would not
- the moved-from objects: `SPlusTree`, `PackedMemoryArray`, `Trie` and
  `RadixTree` are empty after a move (stale counters read past their
  arrays)
- the recursion on the input: `Trie` and `RadixTree` (insertion, removal,
  visits and destruction), the destruction and the visit of
  `AdaptiveRadixTree`, `msdRadixSort()` (an explicit stack of buckets) and
  `multikeyQuickSort()` (the largest part iterated, at most log2 n calls
  nested) no longer overflow the stack on long keys
- the silent wraps past 2^31 and 2^32: `bwt()` with `wideFrom` above
  2^31 - 1 (the suffix array of 32 bits up to `bwtWideFrom`), the inspection
  of `OpenHashTable` and `BrentHashTable` (exact products modulo m, and the
  step of the linear inspection reduced modulo m in `std::size_t`, which a
  `long` of 32 bits truncated), the stream sizes of `huffmanCompress()`,
  the arrays read by `Persistence.h` from a stream, whose size past 2^32
  wrapped the count of the items read where `std::size_t` has 32 bits and
  looped (refused now, as not in memory), and the limits above
- the claims of `sort/` and `search/`: the pivot of `multikeyQuickSort()`
  (the middle string), the grid of the learned sort (the coarsest that
  fits), the worst-case bounds of the Knuth sorts (O, not Theta), the
  comparisons of `minMaxDivide()` (3n/2 - 2 only for n a power of 2), the
  requirements of `nthElement()` (copyable items)
- the exceptions of the containers: the rebuild of `FlatHashTable` takes
  the hashes of all the keys first when its hash is not `noexcept` and the
  pairs move, and copies the pairs whose move may throw, so that a hash that
  throws no longer loses the keys already moved; its counts of more than
  256 groups come from its allocator instead of `operator new`;
  `reserve( SIZE_MAX )` throws `std::length_error` instead of looping
  forever; `BTreeMap::insert()` copies the key and the value, and takes the
  nodes of a split, before any change, so that a copy, a comparison or an
  allocation that throws leaves the tree as it was (the counts of the ranks
  included), reads a key or a value that lives in its leaf before the shift
  (an insertion of a key taken from a value broke the order), and
  `build()` frees its nodes when it throws; `CellHeap::cons( a , d )` keeps
  `a` and `d` through the collection it triggers, which freed them under the
  caller; the growths of `RingDeque` and of `ContiguousDeque` copy all the
  items before they destroy the old ones when the moves may throw (a copy
  that threw left destroyed items counted, destroyed again later); the copy
  constructors of `RingDeque`, `ContiguousDeque`, `RootishArrayStack`,
  `SinglyList`, `XorList`, `AdaptiveRadixTree` and `JoinTree` free what they
  built when a copy throws; `AdaptiveRadixTree` no longer leaks the block of
  leaves that it allocates when the list of its blocks fails to grow; the
  rebuilds of `ChainedHashTable` and `CuckooHashTable` and the doubling of
  `BucketCuckooTable` keep the old pairs until the end, so that a throw no
  longer loses them all and leaves a wrong size; `LinkedHashSet::remove()`
  of a reference to the item itself no longer reads it after freeing it,
  nor do the postconditions of `FlatHashTable::remove()`; `Limbs::assign()`
  keeps the digits when the allocation throws. The tests of
  `engineered_exceptions` check each of them

- the const lookups of `OpenHashTable` with the pseudo-random inspection
  from several threads at once no longer race: the permutation is drawn when
  the table takes a size, not inside a const search. Section 7.5 of the
  manual says so, the test `engineered.open-hash-random-readers` checks it
  under ThreadSanitizer
- arguments that alias the structure: `IndexedDaryHeap::push( id , k )` (and
  `pushOrDecrease()` and the path of the events) with k a key of the heap
  read it after the vector grew; `MinMaxHeap::push( h.min() )` on a sorted
  run inserted the next item, and `IntervalHeap::push()` read the item
  after the vector grew or was swapped; `BTree::insert()` and `remove()`
  with a key of the tree read it after a split, a borrow or a merge moved
  it, which could remove another key; `mergeFew()` of `multiwayMerge()`
  advanced aliased inputs together and dropped items; and the
  postconditions and invariants of `remove( x )` of the sets, hash tables,
  skip lists and search trees read x after the removal destroyed or
  overwrote it, which failed them (`s.remove( *s.find( 1 ) )` on an
  `ArrayUSet`), and those of `FlatHashTable::remove( k )` read k freed with
  the value of the pair removed when k lived there (the last copy of an
  item of a `Bag`, removed by `find()`). Sections 1.7.1, 9.5,
  9.10, 9.11 and 10.4 of the manual say so, the tests of the program
  `aliasing` check it
- `Pending::take()` empties its table of hashes key by key when the run
  touched fewer keys than its places over 8, instead of zeroing all its
  control bytes at every run: a batch of one event after one of $K$ events
  cost $\Theta( K )$ against Lemmas 1.15 and 1.21. The test
  `engineered_modification.mod-pending-reuse` runs it
- the invariants of `DirectTable`, `SortedArrayDictionary`, `SkipList`,
  `IndexedSkipList` and `RadixTree`, which scan the whole structure, are
  checked at the level 3 on 1024 places or keys at most
  (`detail::auditFull` of `Contract.h`), and `placed()` of
  `DLeftHashTable` on 1024 keys and 1024 lists at most, so that a long
  sequence of operations at the level 3 stays linear as chapter 7 says
  (`DirectTable( 0 , 2^24 - 1 )` with $2^{20}$ insertions made about
  $1.8 \cdot 10^{13}$ steps); the test `contract_dictionary.audit-caps`
  counts the comparisons at three sizes
- `rotateArray()` builds the copy of its audit only at the level 3
  (`detail::snapshotBy()` of `Contract.h`), and `DancingLinks::solve()`
  copies its four arrays of links only then, so that Lemma 2.33 ($O( 1 )$
  space) holds below it
- the parallel primitives keep no sequential pass of $n$ on the caller
  besides the result: the flags of `packIndex()` and `filter()`, the
  offsets of `flatten()` and of the frontier of $\rho$-stepping are in
  scratch room written by the parallel loops, `flatten()` and the suffix
  array find their long vectors and segments by a pack, `fewRuns()` of the
  parallel sort reverses the decreasing runs in parallel, and
  `randomShuffle()` of items trivially copyable distributes them into
  scratch room copied back by the loop that shuffles each chunk, instead
  of a vector of $n$ items zeroed on the caller. The test
  `engineered_parallel.parallel-shuffle-scratch` counts the items
  constructed
- `huffman()` walks the tree with the path in one buffer and copies each
  code once, at its leaf, `huffmanLengths()` reads the depths of the
  leaves with no codeword built ($O( \sigma \log \sigma )$, where it was
  $\Theta( \sigma^2 )$ on the frequencies 1, 1, 2, 4, ...),
  `CanonicalHuffman::encode()` finds the code of a byte in a table of 256
  places in $O( 1 )$, and `parenthesization()` of `MatrixChain.h` appends
  each part to one string instead of concatenating the parts up the tree
  of the splits ($\Theta( n^2 \log n )$ characters on a right-deep tree);
  the test `pearls_compression.huffman-lengths-path` counts the bytes
  allocated
- the union-find of `spanningForest()`, `parallelKruskal()` and
  `filterKruskal()` links two roots by a random order of the nodes (Goel,
  Khanna, Larkin and Tarjan 2014), which keeps $O( m \alpha( m , n ) )$
  expected with the halving of the paths, where linking with no rank cost
  $\Theta( m \log_{1 + m / n} n )$ in the worst case
- the merge from the front of `powerSort()`, `stableSort()` and the sort of
  strings gallops on the right run from its place, not from its far end, so
  that a gallop that skips $k$ items makes $O( 1 + \log k )$ comparisons
  as Table 12.1 says (on a run of the multiples of 10 and one of the other
  numbers below $10^6$, about $3.7 \cdot 10^6$ comparisons against
  $n H + 2 n \approx 2.47 \cdot 10^6$); the test
  `sorting.run-sorts-gallop` counts them at three sizes
- `Treap` and `TreapList` insert, remove, split, join, check and free their
  nodes with no recursion on the depth, by a path on a small vector and by
  rotations, so that a path of $10^6$ nodes (which a seed known to an
  adversary can force) no longer overflows the stack; the tests
  `ods_trees.treap-path-attack` and `ods_trees.treap-list-path` check it
- the randomized grid of `closestPairSweep()` takes its points in an order
  drawn from a seed, by default one of its own for each call from the seed
  of the process (`instanceSeed()`, reproduced under a fixed `ADS_SEED`),
  or the new last argument `seed`: the order was drawn from n alone, so
  that an input built against it forced its O(n) expected time to O(n^2);
  the test `engineered_numeric.closest-grid-seed` checks it
- `ChildListTree` keeps a value whose move may throw in a vector of its
  own, beside the nodes, which hold the cells of the lists of their
  children and are thus moved with no copy when the vector grows: for a
  value with a copy constructor and no move one, the vector copied the
  nodes, the copy of a list made new cells, and the positions of the nodes
  in the lists of their parents pointed into freed ones, which
  `rightSibling()`, `insertSibling()` and `remove()` read; the other values
  stay in the nodes, and the test `lib_trees.child-list-tree-growth` checks
  it
- `HandleHash` of `Modification.h` builds its hash once instead of at each
  call
- the decoders on malformed inputs, in a release build (before 0.2.0 the
  checks were preconditions, compiled out by `NDEBUG`): `ransDecompress()`
  wrote past its two stack arrays of 4096 slots on frequencies summing above
  2^12; `tansDecompress()` took a length of a stream of 2^64 - 1 as 0 bytes,
  its bytes rounded up wrapping, and read before its stream on a length too
  short; `huffmanDecompress()` shifted by a negative count on a length above
  11, and read past the input on bits that no stream holds;
  `patchedUnpack()` wrote up to 127 words past a block on an exception at a
  place above 127; the loop of 32 integers at a time of the Highway kernel of
  `streamVByteDecode()` read up to 3 n bytes past the code on control bytes
  that the bytes do not follow, and now runs while 144 bytes are left;
  `BitReader::readUnary()`, hence `decodeUnary()`, `decodeGamma()`,
  `decodeDelta()`, `decodeRice()` and `decodeGolomb()`, looped for ever at
  the end of the bits, and `decodeGamma()` shifted by 64 on 64 zeros;
  `lzBicriteriaDecode()` wrote past its output and read before it on a
  phrase longer than the text or a distance beyond the bytes written, and a
  distance of 2^64 - 1 wrapped to 0; `FSSTTable::deserialize()` shifted by
  64 on a length of 9 and dropped a symbol twice, and `decode()` read past
  the code after a final escape; `ppmDecode()` divided by 0 after an escape
  past every symbol; `EliasFano` of a sequence ending at the largest value
  of its type took the universe 0 and wrote its bits out of the array;
  `readGridMap()` read a short row past its end and allocated 2^64 bytes on
  a missing width. The tests of `engineered_hostile` check each case
- the loaders of `LAVector` and `TritArray` check what their reads need: the
  integers of a `LAVector` a width of at most 56 bits, its mask and the word
  after the last integer, which one load of 8 bytes reaches, where a file
  with fewer words was read past its end; `TritArray` the last byte as the
  constructor from bytes does, and its table of digits holds 256 rows, so
  that a byte of 243 or more in a file is read within it, as its value
  modulo 243. Section 23.7 of the manual says so, the test
  `engineered_hostile.hostile-archives` patches both archives with the
  checksum made right

- the readings of `Persistence.h` and of its bridge to cereal on files that
  are not trusted: a size of a string, of an array or of a vector of bits
  allocates no more than the file holds (a stream that can seek bounds it
  by its bytes left, one that cannot is read by blocks of 4 KB, and the
  bridge to cereal grows its arrays as it reads them), where a corrupted
  size gave `std::bad_alloc` or `std::length_error` instead of
  `PersistError`; and every relation between the sizes of the members and
  their counts is checked in exact arithmetic, where the loaders wrapped
  (e.g., $( n + 63 ) / 64$ of a `BloomFilter`, of a vector of bits and of
  the `BitVector` of cereal, $n + 1$ of `FMIndex`, `HuffmanFMIndex`,
  `CsrMatrix`, `BVGraph` and `EliasFanoGraph`, the products of `PtrHash`,
  `PartitionedBloomFilter`, `CountingQuotientFilter`, `ConsensusRecSplit`,
  `MinimalPerfectHash` and `CompressedPGMIndex`), so that a huge count and
  a small array passed and the first query, or the check itself (in
  `PackedArray` and `CsrMatrix`), read out of the array. The loaders also
  check the sizes that they did not tie to their counts: `PGMIndex` and
  `RecSplit` checked none, `RibbonFilter` took a number of slots from 1 to
  62, `GrafiteFilter` a reduction of 1 bit, `K2Tree` a side below its
  arity, `MinimalPerfectHash` a width of 64, `CompactRankSelect`,
  `BalancedParentheses`, `RRRBitVector`, `LAVector`, `MoveStructure`,
  `RIndex`, `MoveRIndex` and `StaticGraph` (its offsets, its arcs) sizes
  below or above those of their construction. Each check costs
  $O( 1 )$ per member; a file with a right checksum may still hold wrong
  items, which `Verify::deep` refuses. A `ConsensusRecSplit` of more than
  one chunk read from a file answers as the one written, where it took 0
  bits for its chunks. Section 23.7 of the manual says so
- `ransCompress()` computes the quotient of a state by a frequency exactly:
  the reciprocal of 32 bits gave one more for 383 frequencies in [2964,
  4095] near the top of the states divided, and the encoder then wrote a
  state in the slot of the previous symbol, which the decoder returned in
  silence (1946 wrong bytes of 10^6 on a source of two bytes, the first at
  0.999); those frequencies take the reciprocal rounded down with the
  numerator plus 1 (Robison 2005), exact on every state, at one addition a
  symbol. Encodings written by 0.1.0 with those frequencies (a
  byte of probability above 0.72) may be wrong and decode to other bytes;
  the others are the same bytes, the format being unchanged, and decode as
  before. Section 21.5 of the manual gives the bound and its proof, the tests
  `engineered_succinct.coder-reciprocals` (every frequency of rANS and of
  tANS against the division) and `engineered_succinct.entropy-coders-sweep`
  (rANS, tANS, Huffman and the arithmetic code on sources of 2 to 5 symbols
  at p from 0.5 to 0.9999) check it
- `RadixHeap::top()`, `topKey()` and `pop()` after `extractBelow()` return
  the least key: the bucket of the last top was kept across the extraction,
  which may move the base of the buckets and refill that bucket, so that
  `top()` could return a key that is not the least and `topKey()` one
  already extracted (and `DialQueue`, whose overflow is a `RadixHeap`, an
  item out of order near the largest key); the bound of the bucket is tested
  before it is read. Section 9.9 of the manual says so, the test
  `heaps.radix-heap-extract-top` checks it
- a `FrontCodedDictionary::const_iterator` built at a rank decodes its
  string from the anchor at or before it, as `access()` does, instead of its
  rest alone (`"\0\0c"` for `"abc"` in a bucket of 16), and two iterators
  are equal only on the same dictionary. Section 15.6 of the manual says so,
  the test `pearls_hashing.front-coding-iterator` checks it
- wrong results and hangs on valid input: the suffix array of SA-IS on
  places of 64 bits beyond 2^32 symbols, whose radix sort of the tied groups
  kept the places in 32 bits (it now keeps there the index in the group when
  they do not fit; `detail::saisPackedPlacesUpTo` lowers the bound for the
  test `engineered_strings.suffix-sorting-wide-places`);
  `PartitionedEliasFano` of a sequence ending at 2^64 - 1, which wrote past
  its codes (the range of a block computed as its last value, the universe
  2^64 given and returned as 0); `InterleavedRankSelect( w , n )`, which
  counted the 1s of w past n in the line of n; `twoOpt()` on floating-point
  weights, which could move forever among circuits of equal cost;
  `uniformOpen()`, which gave 1.0 on a generator of 64 bits, and
  `sampleBySkips()` the place N with it; `levenshtein( a , b , k )` and
  `approximateMatches()` with k near `SIZE_MAX`, where k + 1 and k + 64
  wrapped. Chapters 15, 17, 20 and 22 of the manual say so, and the tests
  `engineered_succinct.partitioned-elias-fano`,
  `engineered_succinct.interleaved-rank-select`,
  `ch19.sec19.4.local-search-doubles`, `pearls_io.ch3.samplers-uniform` and
  `engineered_strings.edit-distance` check them
- a handler of `Mailbox::poll()` that throws no longer leaves in the counter
  of the termination the messages taken, at which the other workers waited
  for ever; the drains of the four families of channels, of `MPSCInbox` and
  of `MPSCQueue` commit per item, so that a throw neither loses nor repeats
  the messages after it; a constructor of `MPMCQueue` that throws after the
  claim publishes a hole that the consumers skip, instead of an index held
  for ever; `bulk()` makes the room of its tokens before it pushes them, so
  that a failed doubling leaves no token of a frame unwound; the critical
  sections of `ConcurrentFlatTable` are left by a guard, also when a node,
  a copy or the function of `update()` throws; a doubling of
  `ConcurrentCuckooTable` that meets a throwing hash keeps the old table and
  releases its locks; the locks of `MultiQueue` are released by a guard, and
  `SharedWorkPool` uncounts a push that throws. The tests
  `engineered_queues.exceptions-*`, `engineered_runtime.exceptions-*` and
  `engineered_parallel.exceptions-*` check them
- the warm starts that the shim writes into abLEMON and the bridge to it:
  `warmUpper()` of `CostScaling` and `CycleCanceling` cleared the record of
  the arcs whose infinite upper bound `init()` had made finite, so that the
  other arcs kept the finite bound of the old data and a feasible problem
  whose supplies had grown beyond it was declared infeasible (by `runWarm()`
  and by every later `run()`, also through `MinCostFlowObserver`); it now
  puts those bounds back, as `init()` does, and so does `runWarm()`, which
  went back to `run()` whenever the record was not empty, i.e., after every
  change but one of an upper bound, since the arcs out of the root of the
  residual network are always in it, and now takes the warm path after
  changes of the costs and of the supplies as well
  (`engineered_lemon.lemon-warm-infinite-upper`); `NetworkSimplex` kept a
  basis for `runWarm()` after a run that failed in `init()` (supplies whose
  sum has the wrong sign for the supply type), whose root it then read
  unset, and now keeps one only from a run whose `init()` built it, a run
  dropping as well the mark of a repair left by an older basis
  (`lemon-warm-failed-init`); `Preflow::initWarm()` on floating point values
  left a deficit made of flows each within the tolerance, which
  `init( flow )` refused, so that the two phases ran on an elevator not
  built: the deficit is now pushed along any positive flow, and the zero
  flow is the start if the round-off still leaves one
  (`lemon-warm-preflow-round-off`); `PreflowEngine::warm()` compared only
  the nodes, the source and the sink of the network it was given with the
  copy, and read another network of as many nodes as if it were the copied
  one, past its end if it had fewer edges: it now goes from scratch when
  the network has fewer edges, and its precondition that the edges copied
  have the same ends is checked (`lemon-warm-preflow-network`); the vector
  form of `add()` of `LemonTap`,
  by which abLEMON notifies the two arcs of a new edge of an undirected
  graph, opened a batch, whose close swallowed the exception of an
  observer, so that abLEMON kept the edge and the guarantee was not the
  strong one that the header states; it now emits the arcs one by one, an
  exception at the second sending the erasure of the first to all the
  observers and going on to abLEMON, which removes the edge
  (`lemon-tap-edge`)

- the overflows and the NaN that gave a wrong answer instead of a violated
  contract: `feasibleCirculation()` on bounds whose difference or whose
  sum at a node leaves `long long`; `minCostPerfectMatching()` and
  `maxWeightMatchingGalil()` on weights beyond the range of their duals;
  `FlowNetwork::addEdge()` past 2^30 - 1 edges; `kruskal()`, `prim()` and
  the prototype of the shortest paths on a NaN weight, by an audit;
  `ShortestPathsObserver::count()` and `distance()` out of range;
  `ArrayGraph` throws `std::length_error` on more arcs than an `int`
  numbers. `contract_graph.graph-overflows` checks them
- the recursions as deep as a path made iterative: the simple cycles of
  Johnson (`simpleCycles()`), the depth-first visit of `PointerGraph` and
  `treeDiameter()` of a binary tree, which overflowed the stack on a chain
  of 10^6 nodes (`contract_graph.graph-deep-chains`)
- `MatrixGraph::insertNode()` leaves the graph as it was if it throws;
  `ArrayGraph` copies a graph with no weights, as `PackedGraph` and
  `IncidenceGraph`, which did not compile (`contract_graph.array-graph`); the
  observer of the shortest paths repairs each seed once and tells
  `SCRATCH_BY_ABORT`, not `SCRATCH_BY_EVENT`, when a repair stops at a
  cycle that the solve from scratch finds not negative
- `UniqueQueue::enqueue()` with `FORGET_OLD` leaves the queue as it was if
  the copy of the item throws, and its move leaves the source empty, size
  included; `ExpressionTree::evaluate()` reads a number whole by
  `std::from_chars`, so that "2x" and "." violate the contract instead of
  being 2 and throwing `std::invalid_argument`; `AhoCorasick` throws
  `std::logic_error` on a search after `add()` without `build()` also with
  the contracts off, where it read out of its table; the prefetch of the
  intersection of sorted sets by vectors is no longer formed past the end
  of the array; `WorkingSetHeap` no longer shifts by the width of
  `std::size_t` on a 32-bit target
- the claims of the headers and of the manual: the transparent lookups of
  `FastHash` (those of Boost and of the standard containers only), the
  bounds of `BTreeMap` in Table 8.6, the merge of `MeldableHeap` (the only
  one of ADS, not the only one of logarithmic cost), the bounds of the
  smooth, slim and multipass pairing heaps (Hartmann, Kozma, Sinnamon and
  Tarjan 2021; Sinnamon and Tarjan 2023) in `PairingHeap.h` and section
  9.15, the removals of `SpectralBloomFilter` (an inserted key only), the
  places of the double hashing of `BloomFilter` on an m not a power of 2,
  the blocks of `BlockedBloomFilter` (at most 2^32), the space of
  `BinaryFuseFilter` below 10^6 keys, the blocks examined and indexed again
  by `SpaceEfficientSortedSet`, the iterators of `RoaringBitmap` after a
  swap, the unsigned keys of `ShiftKeys`, the rotation of a `List`, the
  space of `SmallVector`, the default-constructible items of
  `CubishArrayStack`, `TieredVector` and `ThreadedTree`, the cost of
  `RangeTree::count()`, the recursion of `ArrayBinaryTree`, the equal
  hashes of `PtrHash`, the probes of `StringSearch`, the empty row of
  `RowFingerprint`, the bound of Dinic with unit capacities, the moves of
  the matchings (`PerfectMatching.h`, `BlossomMatching.h`), the costs of
  the graph observers and of `ListGraph`, and the lemma of the labels of
  push-relabel (plain Goldberg-Tarjan)

- `floydWarshall()` starts from the lightest of parallel edges, which a
  `StaticGraph` allows, instead of the last one read ({(0,1,1), (0,1,5)}
  gave a distance 5), and stops at the end of the first round that closes a
  negative cycle, before the entries, which can fall exponentially in n,
  overflow an integer type (about -2^33 on the complete digraph of 34 nodes
  and costs -1, in `int`); its audit checks each row on the edges of the
  graph, every copy included, by the conditions of Bellman and the
  predecessors back to the source, instead of a matrix built as the
  algorithm builds its own, which agreed with the wrong answer.
  `kruskal( n , A , k )` with k > 0 on weights that are not integers sorts
  each bucket of the counting sort within it, which kept the order of the
  input (0.9 and 0.5 gave the heavier edge). `FlowNetwork` keeps the ends
  of its flow: a `maxFlow( s , t )` for other ends, or after `assignFlow()`,
  takes first the net flow into every other node as an excess or a deficit
  and routes it as those of `setCapacity()`, in O(n + m), instead of
  augmenting a flow conserved at the old ends (`maxFlow( 0 , 1 )` then
  `maxFlow( 0 , 2 )` on 0 -> 1 -> 2 of capacity 1 gave 0). Sections 14.8.2,
  14.9 and 14.10.3 of the manual say so, with Hougardy (2010) in the
  bibliography
- the bound `TspBound::BOOK` of `bbTsp()` takes the ceiling of a negative
  half sum, which `( sum + 1 ) / 2` raised by 1 on an even sum, so that the
  subtree of the optimum was pruned (cost -1 instead of -2 on
  `{{0,0,0},{-1,0,0},{-1,-1,0}}`); `cliqueCertificate()` refuses a node of
  S out of the graph, which it read out of bounds. Chapter 20 of the manual
  says so
- the event layer: a batch rolled back after a mute inside it spoiled the
  events collected (`quiet()`) kept the events that followed the spoil,
  and now keeps only its `Rebuilt` (`mod-spoil-rollback`); the observers of
  a block (`attachAt()`) hear the `Rebuilt` of the structure, outside a
  batch, in one and at the end of a mute, and are asked by `prepare()` and
  `audit()` as those of the root (`mod-tree-block-rebuilt`), and attaching
  one whose list has no `Rebuilt` to a structure that has it does not
  compile; a static observer that leaves at an event is not told its
  inverse when a later one throws (`mod-leave-rollback`); `inverse()` of
  the shift by the least signed integer is itself modulo 2^w, with no
  overflow (`mod-shift-inverse`); `Shadow` forwards to a view the kinds it
  hears as `Rebuilt`
- the event layer, round 10: an observer already told at `tell( e ,
  undo )` that cannot hear the inverse (none, not in the list, or no
  `on()` for it) gets `Rebuilt` instead of keeping the undone change
  (`mod-undo-no-inverse`); the `Rebuilt` of a mute that ends inside a batch
  opened after it began is collected by the batch, where it was lost
  (`mod-mute-in-batch`); `UndoLog::rollback()` whose `apply()` throws keeps
  the log exact, the batch back to its open on an undoable structure
  (`mod-undolog-throw`); an observer whose `on()` throws in a group gets
  its `group_end()` outside a channel too, the number of a dynamic
  observer detached under a guard of `as()` is not given to another until
  the guard ends, which no longer fails its precondition
  (`mod-subject-gaps`); `now()` reaches the observers of the blocks, and
  the `Group` of a block has the effects of its own events
  (`engineered_blocks.mod-tree-block-gaps`); the observers of
  `Reoptimization.h` compute from scratch at the query after one that
  threw, which gave a half repaired solution as current
  (`engineered_reopt.reopt-stale-on-throw`); found by the model-based
  tests, an observer that asks to leave and throws later in the same batch
  is gone, where it stayed attached and missed, and `ObservableArray`
  declares the commutation of its events, so that the net events of a
  batch no longer erase an index before a later one
  (`mod-model-finds`)
- the observers that missed events: `FenwickObserver` ignored `BulkErased`
  and kept the values erased (`engineered_emitters.fenwick-bulk`), and
  `PositionIndex`, `LemonMirror` and `NetworKitMirror` had no
  `on( Rebuilt )`; they forget their state at `Rebuilt` and build it again
  from the structure at the next read
- the emitters that inserted an item of their own read it after the
  insertion, which may free it: `ObservableArray::push_back( a[ 0 ] )`,
  and `push( q.top() , ... )` of `DialQueue`, `RadixHeap` and
  `BucketQueue`, make the event before the change
  (`engineered_emitters.emit-self-insert`)
- the observers of `Reoptimization.h` on parallel arcs (`StaticGraph`, a
  multigraph through `FromBGL`): `SpanningForestObserver` takes the least
  weight of each pair, from scratch (it took the last) and through the
  changes of any copy, `AssignmentObserver` the least cost (the last), and
  `MaxFlowObserver` the total capacity, moved by the copy that changes (it
  set the capacity of the last copy to that of the first);
  `engineered_dynamic.reopt-forest-parallel` and
  `engineered_interop.bgl-parallel` check them. The documentation of
  `LemonMirror` no longer says that the graphs of ADS have no parallel
  arcs, and the mirror maps a pair to its first arc, the one that
  `StaticGraph::setWeight()` changes; that of `Reoptimization.h` says that
  the test of an event of the forest is O(log n) amortized

- the visits of `bench/graphs.cpp` start at the least node of the largest
  component, instead of the tail of the first edge, which on the geometric
  graph of 10^6 nodes lay in a component of 4 nodes; `bench/run.sh` fetches
  the road networks of the 9th DIMACS Challenge into `ADS_DIMACS` (by default
  `~/.cache/ads-dimacs`) when they are missing and records in the header of
  the results whether they were there, and without them the cells of the
  case are named `geometric` instead of `road`, so that a geometric graph is
  never reported as a road network. Appendix B of the manual says so, and
  `results/README.md` marks the cells of that run to be measured again
- `parallelInclusiveScan()` and `parallelExclusiveScan()` with an operation
  that is not exactly associative (`exact_associative`, e.g., the sum of
  doubles) are chained: a tile waits for the prefix of the tile before it
  alone, and on one thread the scan goes by the same tiles, so that the
  prefixes are the same on every executor and in every run; before, the
  grouping of the look-back depended on the timing of the threads, and two
  scans of the same doubles could differ in the last bits. The scans of the
  integers keep the look-back. Section 25.6 of the manual says so, the test
  `engineered_parallel.parallel-scan-doubles` checks 100 scans against
  `Sequential` bit for bit
- the locks of `ThreadPool`, which could wait for each other forever: a
  thread in a call of a pool A that opened a run of A while another thread
  waited in a run of A for the slot of the caller, and calls of A nested
  below a call of another pool B (A, then B, then A), which waited for the
  slot of A held by the same thread and let a nested run of A pass its
  precondition. Each thread keeps a stack of the pools whose calls it is in,
  so that a call of A finds its slot anywhere below and a run nested there
  is refused; `bulk()` and `invoke()` wait for the slot of the caller only
  on a thread in no call of any pool, and on a thread in a call of another
  pool take it if free and otherwise make their calls on the caller, so
  that two threads crossing two pools no longer wait for each other, and
  `run()` on such a thread takes the mutex of the runs and the slot if free
  and otherwise throws `contract_violation`, at every level of the
  contracts, so that two runs of two pools, each in a call of the other,
  no longer wait for each other (a run on another pool, allowed before
  while it waited, is thus refused when that pool has a run open). Section
  25.3 of the manual states the two
  rules of the locks, the test `engineered_runtime.pool-lock-order` checks
  the four cases under a watchdog. The mark of the caller of a run belongs
  to the frame of the call: a task that a thread of `ThreadPool` steals
  while it waits inside a call, the caller of a run included, runs with
  `isRunCaller()` false, and the mark is back when it returns, while the
  stack of the pools and the mark of a runtime that does not nest
  (`detail::InsideCall`) are kept, since the thread still holds what they
  describe; before, such a task saw `isRunCaller()` true. The same on
  `OpenMPExecutor`, whose tasks of `bulk()` inside a region (a call of a
  run) ran at a point of scheduling of the caller, e.g., the barrier that
  ends the run, with `isRunCaller()` true, and on `TBBExecutor`, whose
  threads take any task of the arena while they wait for a job (a caller
  of a run in a `bulk()` took the calls of a job of another thread with
  `isRunCaller()` true): each task of
  `bulk()` and `invoke()` takes the mark of the frame that made it on its
  thread, and false on any other (`detail::TaskMark`). Sections 25.3 and
  25.5 of the manual say so, the test
  `engineered_runtime.stolen-task-frame` checks it, with a `bulk()` of the
  pool, a `bulk()` of a pool whose slot is taken and a refused `run()`
  nested in a stolen task, and `stolen-task-frame-executors` on every
  executor
- the witness of the calls of `run()`, whose arrival was made only at the
  level 3 of the contracts: in a program whose units have different levels,
  a caller compiled at the level 3 whose workers ran the code that the
  linker kept from a unit at the level 0 saw no arrival, failed the run
  after `ADS_RUN_WITNESS_MS` and dropped its own call while the others had
  run. Each call now adds one to the counter at every level and makes its
  body unless the run has failed, while the wait and the failure, a bit of
  the same counter set only from a count below p, stay at the level 3, and
  `check()` throws at every level; the level is an argument of the
  template of the witness, so that all the calls of a run arrive at the
  level of the run. The wait spins, then sleeps 100 microseconds at a
  time: spinning for the whole wait, it took a processor from the calls
  that it waited for where the threads outnumbered the processors (the
  test `engineered_runtime.run-witness` used 41 s of processor in 20 s, and
  hung on Windows with MSVC under the other tests). Section 25.5 of the
  manual says so, the test `contract-units` (two units at the levels 3 and
  0, `make test-contracts`) checks it
- `ThreadPool::run( p , f )` with p > 1 called inside a call of the same
  pool (on a worker, or in a call of `bulk()`, `invoke()` or `run()` not
  returned), which could wait forever for the workers held by the enclosing
  call, violates the precondition `! runNestedInACallOfThisPool()` and
  throws `contract_violation` before it takes the mutex of the runs, at
  every level of the contracts, `NDEBUG` included, and so does a run of
  `FastFlowExecutor` nested in a call of one of its runs; a run of one call
  and a run on another pool stay allowed. Section 25.5 of the manual says
  so, the test `engineered_runtime.worker-run-nested` checks it under a
  watchdog at every level
- `TBBExecutor::run( p , f )` makes `f( 0 )` on the caller and each other
  call on a thread of the executor, made the first time that too few are
  idle and kept, instead of a `parallel_for` of oneTBB, which does not run
  its tasks at the same time: `p` calls that met at a barrier, or
  `feedbackFarm()`, whose master spins until its workers return results,
  waited forever when oneTBB had fewer threads free than calls (more calls
  than the hardware threads less one, another arena or a `global_control`
  holding them, two runs at once). Two runs at once, or one nested in a call
  of another, take distinct threads; the jobs of the calls still run in the
  arena of the executor. Section 25.5 of the manual says so, the test
  `engineered_runtime.tbb-run-together` checks 2 h calls at a barrier (h the
  hardware threads), two runs of h at once, and a run and a farm with oneTBB
  limited to one thread, each under a watchdog
- `StealingFrontier::run()` calls the new `reset()` first, which sets the
  counter of the termination back to the workers, clears the stop and
  publishes again the bounds of the pairs held: a second run of a frontier,
  e.g., an incremental search seeded again from `leftovers()`, began with
  the counter at 0 and waited forever, and after a `stop()` it returned at
  once. The precondition that a worker returns only after a `pop()` that
  returned nothing is stated. Section 24.11 of the manual says so, the test
  `engineered_runtime.stealing-frontier-rerun` checks two searches to the
  end and a stopped one resumed from its leftovers, on every executor
- CMake builds the benchmarks `succinct` and `compression`, with their
  competitors under the prefix `ADS_BENCH_OPT` and the bit vectors of pasta
  from `ADS_PASTA`, as the makefile does with `OPT` and `PASTA`
- the benchmarks compare at equal parameters: the summary pairs each fixed
  width of `DirectAccessCodes` with the `dac_vector` of sdsl of the same
  width, no longer the default widths against both; `bench/ordered.cpp`
  times `BTreeMap` also on `std::allocator`, the allocator of the other
  maps; `bench/flows.cpp` has the case `rmf`, the networks of GENRMF, whose
  cuts lie inside the network, beside `random`, whose flow the terminals
  bound; `bench/memory.cpp` and `bench/allocators.cpp` print the version of
  mimalloc, run with its default options as in mimalloc-bench, into the
  header of the results; appendix B no longer lists the r-index of Prezza,
  which no run had. `results/README.md` says which cells of its run these
  corrections change
- the documentation says what the code does: the counts of AVX-512 of the
  nodes of `BTreeMap` hold when the program is compiled for AVX-512 (the
  inline kernels follow the flags of the compilation); the join of
  `ThreadPool::invoke()` steals from any deque, not by the leapfrogging of
  Wagner and Calder; the README and section 1.13 name the families whose
  structures tell their changes, which the succinct, compressed, string,
  external and distributed ones do not; `ZeroPageAllocator` writes no 0 only
  over a fresh mapping, since a C library may serve a large block from its
  heap and clear it. Sections 5.9, 8.11 and 25.3 of the manual and the
  theory pages say so

- `detail::violated()`, the throw of a violated contract, is `ADS_COLD_PATH`
  (cold and never inlined) instead of a plain inline function, so that a
  caller marked `[[gnu::flatten]]` no longer inlines the building of the
  message and the throw at each contract it reaches: with GCC, under the
  sanitizers of addresses and of undefined behavior, such a caller took
  gigabytes of memory and hours to compile. The hot path is the same, the
  test of the condition staying inline. Section 1.7.1 of the manual says
  so, the test `contract_flatten.flattened-caller` compiles a flattened
  caller of a hash table, a heap, a deque and the searches of a graph
- the figures of the site of the manual read on its dark theme, where their
  ink in dark grey on a transparent ground vanished: the build writes a
  variant of each of them for that theme, with its text and its lines
  recolored, and the site shows the variant of the current theme; a click
  opens a figure enlarged; `MAINTENANCE.md` says so
- the library and its tests build with MSVC 14.44 (Visual Studio 2022):
  `DaryHeap::secondTop()` returns the new member type `Second`, so that its
  definition out of the class matches its declaration; the deleted
  functions that leave the free functions of the customization points of
  the priority queues and of the capabilities to argument-dependent lookup
  are templates, since that compiler did not look for the free ones past a
  plain function of the same name (and `PriorityQueue` refused a queue of
  another library); the test `parallel-packed-memory-array` runs its two
  arrays by a function template instead of a template lambda, on which the
  compiler crashed
- `bench/summary.py` summarizes a file of results cut before its end (e.g.,
  by the timeout of the campaign), saying that it has no load at the end,
  instead of stopping on the missing line of its header
- the delivery of a batch to the observers one at a time (those that may be
  inhibited, and the dynamic ones) no longer captures a structured binding in
  a lambda, which older releases of clang reject with `-fopenmp`
- `mod::chain_composition` tests whether a composition declares `chains` by
  a trait instead of a nested requirement on a member that may be missing,
  which MSVC rejects as not a constant expression, and `mod::commutes_v` is
  initialized by a function instead of a lambda, which the parser of the
  reference of the API rejects; the class of `BTreeMap` with observers is
  left out of the reference of the API, as that of `FlatHashTable`, so that
  Doxygen no longer takes it for a class derived from itself

- the constructor of `BasicRoaringBitmap` from its static observers no
  longer takes a non-constant set to copy, which went to it instead of the
  copy constructor

- the cells of `TinyRankSelect` of `bench/succinct.cpp` take the class
  `detail::BasicTinyRankSelect`, as the tests do, instead of its names of
  `ADS`, which are deprecated, so that a build with `-Werror` keeps them
- a push of `DaryHeap` whose item goes before its parent leaves the heap
  unchanged if the growth of the vector throws, where the parent, already
  moved out of its place, was lost; the test
  `engineered_allocators.alloc-heap-push-throws` makes the $j$-th
  allocation throw, for each $j$
- the constructor of `StealingFrontier` stores the number of the workers
  with their pointer, after the allocation of the workers, so that GCC (15
  and 16, at `-O2`) knows the bound of the accesses to them, and no longer
  warns (`-Wstringop-overflow` with LTO, `-Warray-bounds` without) of a
  read past their end, on a call of `lastBound()` out of range that the
  precondition stops
- `peekBound()` and `lastBound()` of `StealingFrontier` with a trivially
  copyable bound that `std::atomic` holds only under a lock (e.g., 16 bytes,
  a fraction of two integers of 64 bits) read a seqlock on two copies of
  the bound in atomic words, which the owner alone writes, where the
  `std::atomic` of the bound made every program that used them fail to link
  without libatomic under GCC (undefined `__atomic_store_16`) and their
  reads were not free of locks; the loads never return a bound torn between
  two stores and never wait for an owner stopped in a store (Remark 24.2 of
  the manual), and a bound that `std::atomic` holds with no lock keeps that
  atomic and its code; the test
  `engineered_runtime.stealing-frontier-wide-bound` builds both with two
  bounds of 16 bytes (two integers, two doubles) and reads them from 3
  threads while the owner stores bounds of tied halves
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
- the push-relabel of `FlowNetwork::maxFlow()` discharges each node from
  its current arc, which stays at the arc that empties the excess and goes
  back to the first at a relabeling (the arcs before it then give the new
  label) and at each global labeling, so that the bound
  O(n^2 sqrt(m)) of Cheriyan and Maheshwari stated in `PushRelabel.h`
  holds: before, a node activated again at the same label scanned its
  saturated arcs again from the first. Section 14.10.2 of the manual and
  its glossary (current arc) say so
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

- an observer that throws at an event with no undo, or at the close of a
  batch, no longer keeps the observers after it from hearing: they are told
  all the same, the one that threw gets `Rebuilt` (or is marked as missed),
  and the first exception goes on; an observer whose inverse throws, after
  a failed `tell( e , undo )`, gets `Rebuilt` once the structure is undone,
  instead of staying half updated with nobody told. The test of the case
  attaches the thrower first
- an event of a structure with dynamic observers costs the observers
  attached, instead of every observer ever attached: the detached ones left
  empty slots that each event visited, and the array of the slots grew
  without bound; after 1000 observers attached and detached, an event of
  `ObservableArray` with one observer costs 106 instructions instead of
  15102 (102 with none detached before)
- a delivery inside a delivery (a change made by an observer, or `now()`)
  no longer clears the mark of the subject that a delivery is running, so
  that `attach()` stays refused until the outermost delivery ends: with
  the mark cleared, an `attach()` from an observer moved the slots under the
  outer delivery, which wrote into the freed memory (with the contracts off
  it did so with no nested change); the slots are now read again after each
  call of an observer, and an observer that leaves inside a nested delivery
  keeps its slot until the outermost one ends, instead of compacting the
  list of the observers under it, which skipped the observer after it or
  told it twice. Before, the observer after one that changed the structure
  heard the change before the event that caused it
- the bounds of the text and succinct structures that the code did not
  meet: `levenshtein()` skips the diagonal transitions when $n - m$, a
  lower bound of the distance, exceeds their limit $n / 48 + 128$, so that
  a string of 129 bytes against one of $10^7$ takes the
  $O( n \lceil m / 64 \rceil )$ blocks of Table 15.4 instead of some
  $2 \cdot 10^{10}$ diagonal steps and $n / 12$ words;
  `BVGraph::successors()` merges the three increasing parts of a list
  instead of sorting them, $O( R d )$ as stated; the coding of `PPMModel`
  keeps the symbols excluded in a sorted list instead of clearing a table
  of the $\sigma$ symbols at every symbol; section 15.5.2 of the manual
  counts the work arrays of a level of SA-IS; and `LAVector.h` and section
  22.6 state the evaluation of the floating point under which a file is
  read back. The tests `complexity.ch15` and `complexity.ch21` count the
  peak bytes of the first and the bytes allocated per symbol of the coding
  of PPM, `engineered_succinct.la-vector` checks the widths 62 and 63 on
  random items of the whole range of 64 bits
- the claims of the parallel kernels: `sort()` and `stableSort()` of
  `ParallelSort.h` move a bucket of equality larger than $n / p$ back on
  all the threads and go on sorting the larger buckets after it on all of
  them, where the first such bucket sent the rest to the schedule LPT, one
  thread per bucket; the header and section 25.7 no longer promise the
  sequential result for the unstable sort, whose order of equivalent items
  depends on the threads; `randomShuffle()` no longer reads before its
  buffer when its first bucket is empty; and `biconnectedComponents( ex , g
  )` adds up the walks of its ruling set by pointer jumping on the rulers,
  in $O( \log n )$ rounds, where a tree was added up on one thread in some
  $2 n / 64$ steps. The test `engineered_parallel.parallel-sort` has the
  heavy key
- a file of a `VectorQuotientFilter` read on a machine of the other byte
  order swapped its words of metadata as slots (D54); `MappedFile` took the
  size of a file before mapping it, and leaked its region on `bad_alloc`
  (D204); an item constructed over a mapped array after its adoption kept
  the bytes of the file instead of being value-initialized (D68); an
  append of `RecordFile` that failed after some of its records left them in
  the file, so that a later `flush()` wrote them twice (D69); the
  destructor of `RecordWriter` dropped the records it could not write
  with no trace (D73), and a `push()` after an `emplace()` that filled the
  buffer held $b + 1$ records (D205); a `float` member read a stored
  number past its range, an array of items that take no byte was refused,
  and the counts of the external sorts wrapped (`mergeSortIOs()` could loop
  for ever) or converted a `double` past $2^{64}$ (D206)
- the claims of `PageHeap.h`, whose segments are aligned for huge pages but
  not advised, and of section 14.15 of the manual, whose `StaticGraph`
  opens graphs of up to $2^{31} - 1$ arcs and not of billions (D48, D57)
- the postconditions and the audits that threw on correct results of
  floating type: `rodCutting( { 0.1 , 0.8 } , 7 )`, `unboundedKnapsack()`
  on `{ 0.2 , 0.9 , 0.4 }`, about half of the random search trees of
  `optimalSearchTree()` and 15 % of the instances of `maxinterval()` on
  doubles, `towers( { 0.9 , 1.12 } , 0.11 )`, `maxSumSegmentPrefix( { -1 ,
  1e-20 } )` and 97 % of the random products of `multiplyKaratsuba()` and
  of `strassen()` on doubles, at the level 3; the audit of
  `MaterializedAggregate` on two NaN; the NaN of `SellMatrix::multiply()`
  where CSR gives an infinity; `akraBazzi( { { 2 , 0.5 } } , 0 )` unequal
  to `master( 2 , 2 , 0 )`; `freivalds()` on `unsigned`, which answered
  true on $A B \ne C$
- `OpenHashTable` with a `PlaceHash` refuses by its precondition an
  inspection that does not work with the double of its size, i.e., the
  quadratic one and a linear one of even step, which the constructor took
  on 1 or 2 places and whose first restructuring went to a prime size,
  where `place( k , m )` violates its precondition and, without contracts,
  puts every key in the place 0; the test
  `contract_dictionary.open-hash-table` checks it, and section 7.5 of the
  manual says so
- the adapters of the other libraries: `graphblas::view()` of a
  `StaticGraph` with parallel arcs, whose rows repeat a head, gave GraphBLAS
  a matrix with duplicates, which it may not hold, and now copies the graph
  with the duplicates merged by `dup`, or throws without it;
  `metis::partition()` and `kahip::partition()` gave METIS and KaHIP the
  parallel edges they forbid, and now merge them [see `CsrInput::merge()`],
  refused the empty graph by a precondition checked before its case, and
  truncated a weight copied into their index type, which is now refused
  unless it is one of its values; `GraphView( g , l )` of
  `interop/lemon/Digraphs.h` kept a reference to a temporary map, such as
  the one that `StaticDigraphView::weights()` gives by value, and now holds
  it; `NetworKitMirror` called `std::terminate()` when NetworKit or an
  algorithm threw within the erasure of a node or of an edge, and now turns
  it into a `Rebuilt`; `KeyIterator` (`Iterators.h`) gave a reference into
  the temporary read by an iterator that reads by value, and now gives the
  key by value there; `LemonMirror`, after a deletion through `FromBGL`
  of one of the parallel arcs of a pair, left the pair with no arc, so
  that a change of weight of the arcs left threw `std::out_of_range`
  until the next `Rebuilt`, and now maps the pair to the first of the
  arcs left, as `FromBGL` finds it; the documentation of the iterator of
  the indices of `StdParExecutor` says how it departs from a forward
  iterator of C++17. The tests `partition-multigraph`,
  `networkit-mirror-throws`, `key-iterator`,
  `engineered_lemon.lemon-mirror-parallel` and
  `engineered_interop.bgl-lemon-mirror-parallel`, and sections 14.14.2,
  C.4, C.15, C.16 and C.17 of the manual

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
