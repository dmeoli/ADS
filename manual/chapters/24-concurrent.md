# 24. Concurrency {#ch-24}

[Source: `include/ADS/concurrent/SPSCQueue.h`, `MPSCQueue.h`,
`MPSCInbox.h`, `MPMCQueue.h`, `WorkStealingDeque.h`,
`ConcurrentUnionFind.h`, `ConcurrentCuckooTable.h`,
`ConcurrentFlatTable.h`, `MultiQueue.h`, `EventCount.h`, `Backoff.h`,
`StealablePriorityQueue.h`, `LockFreePriorityQueue.h`, `Reclaim.h`,
`EpochReclaim.h`, `HazardPointer.h`, `LockFreeStack.h`,
`LockFreeQueue.h`, `ConcurrentBTreeMap.h`, `Incumbent.h`, `WorkPool.h`,
and their `impl/*.tpp`]

We are concerned in this chapter with the structures that several threads of
one process read and change at the same time, without a lock or with as few
locks as possible. They are the queues between producers and consumers, the
deque of the scheduling by work stealing, the union-find and the hash tables
that the threads share, the relaxed priority queue, the event count on which a
thread sleeps until a condition holds, the priority queues of the workers of a
parallel search, from which the idle workers steal, an exact priority queue
without locks, and the reclamation of the memory of the nodes of the structures
that any thread may unlink, with the stack and the queue that take it, and an
ordered map whose lookups take no lock. These structures are the bricks of the
parallel algorithms and of the runtime of the workers of [chapter
25](25-parallel.md#ch-25), and of the parallel searches of the library. Each of
them gives, in a precise sense, the result of a sequential structure of the
earlier chapters; its cost, however, depends on how the threads meet in memory
more than on the number of its operations. In the sets of
[§1.9](01-introduction.md#sec-1-9), the headers of this chapter are all
advanced.

We organize the chapter as follows. In
[§24.1](24-concurrent.md#sec-24-1) we fix the model of the threads and of
the memory, and the meaning of correct and of nonblocking, on which every
later claim rests; [§24.2](24-concurrent.md#sec-24-2) summarizes the
structures and their costs. Then [§24.3](24-concurrent.md#sec-24-3) and
[§24.4](24-concurrent.md#sec-24-4) treat the queues,
[§24.5](24-concurrent.md#sec-24-5) the deque of work stealing,
[§24.6](24-concurrent.md#sec-24-6) the union-find, and
[§24.7](24-concurrent.md#sec-24-7) and [§24.8](24-concurrent.md#sec-24-8)
the two hash tables. We treat the MultiQueue in
[§24.9](24-concurrent.md#sec-24-9), the ways in which a thread waits in
[§24.10](24-concurrent.md#sec-24-10), the priority queues that are
stolen in [§24.11](24-concurrent.md#sec-24-11), the exact priority queue
without locks in [§24.12](24-concurrent.md#sec-24-12), the structures of one
writer in [§24.13](24-concurrent.md#sec-24-13), and the reclamation of the
memory of the nodes, with the stack and the queue without locks, in
[§24.14](24-concurrent.md#sec-24-14), the ordered map in
[§24.15](24-concurrent.md#sec-24-15), and the incumbent and the pools of
work of a parallel search in [§24.16](24-concurrent.md#sec-24-16). The files
`impl/Spin.tpp` and `impl/PublishedValue.tpp` hold only helpers that the
other headers share (the pause of the processor in a loop that spins, the
prefetch of a line of cache, and the value of one writer read without a
lock whatever its size), and we describe them where they are used.

## 24.1 The model of the threads and of the memory {#sec-24-1}

We call *shared object* a structure whose operations are called by several
threads, each thread being a sequence of calls. An operation takes time, from
its *invocation* to its *response*, and two operations of two threads may
overlap. A sequential specification (e.g., the axioms of the QUEUE of [chapter
4](04-queue.md#ch-4)) does not specify overlapping operations, and one needs a
condition that relates the runs of the shared object to those of the sequential
one. Throughout the chapter we use the condition of [Herlihy and Wing
1990](Z-bibliography.md#ref-herlihy1990). We say that a run is *linearizable*
if each operation seems to take effect at one instant between its invocation
and its response, its *linearization point*, and the responses are those of the
sequential object on the operations taken in the order of their points; an
object is linearizable if all its runs are. A thread may then reason on a
linearizable object as on the sequential structure, and the headers name the
point of each operation (e.g., the compare-and-swap that claims a place, or the
store that publishes an item). [Figure 24.1](24-concurrent.md#fig-24-1) shows a
run of three operations on a queue. The push of `b` ends before the pop starts,
while the push of `a` overlaps both; the answer `b` of the pop is explained by
the order of the points push(`b`), push(`a`), pop.

![Figure 24.1. Three operations of three threads on a FIFO queue, each an interval from its invocation to its response, with its linearization point (the dot); the order of the points, push(b), push(a), pop, explains the answer b of the pop.](../figures/concurrent-linearizability.svg){#fig-24-1}

We call an implementation *blocking* if a thread stopped in the middle of an
operation (descheduled by the system, or simply "slow") may keep the other
threads from completing theirs, as a thread that holds a lock does. We call
it *lock-free* if, whatever the threads that stop, some thread that keeps
running completes an operation in a finite number of its steps. Thus the
system as a whole makes progress, though a single thread may starve. It is
*wait-free* if each thread that keeps running completes each of its
operations in a finite number of its steps ([Herlihy
1991](Z-bibliography.md#ref-herlihy1991)). A loop that retries a
compare-and-swap is lock-free, since the compare-and-swap of a thread fails
only because that of another thread succeeded; it is not wait-free,
however, since the same thread may lose every round. We write
$\mathrm{CAS}( x , e , d )$ for the compare-and-swap, one atomic
read-modify-write that sets $x \gets d$ and answers true if $x = e$, and
answers false otherwise (in the code it also writes the value found into
$e$).

The memory is that of C++, which the headers use through `std::atomic` ([Boehm
and Adve 2008](Z-bibliography.md#ref-boehm2008)). We call *data race* a pair of
accesses of two threads to one location, one of them a write, neither of them
atomic and neither ordered before the other. A program with a data race has no
defined meaning, and a word that two threads may access at once is therefore
always an atomic. Each atomic access carries an *order*. A *relaxed* access is
atomic, and it orders no other access. A store with *release* and a load with
*acquire* that reads its value *synchronize*: the writes that the storing
thread made before the store *happen before* the reads that the loading thread
makes after the load. This is how an item written by plain stores is handed to
another thread, by publishing afterwards an index or a pointer with release. A
*sequentially consistent* access is acquire and release and, furthermore, takes
a place in a single total order $S$ of all such accesses (and of the
sequentially consistent fences), consistent with the order of each thread.

Between threads, the orders come only from these. A relaxed access orders
no other access, and two threads that each write one word and then read
the word of the other, with release and acquire, may both miss the write
of the other; only $S$ excludes it. Several lemmas below (the last item of
a deque, the growth of a hash table, the sleep of a waiter) rest on this
pattern, and we prove them by placing four accesses in $S$. We also use
one rule of the fences of the standard: if a sequentially consistent
access $r$ reads a value of a word older, in the order of the
modifications of that word, than a write $u$ that happens before a
sequentially consistent fence $f$, then $r$ precedes $f$ in $S$. A fence
thus lets the write $u$ have any order (e.g., `acq_rel`), at the price of
the fence, which a structure may share among many writes.

We now recall two facts of the hardware that decide the costs. Indeed, a write
to a line of cache takes the line away from the caches of the other cores,
which then miss on it. Two words written by two threads on one line (*false
sharing*) make the line travel at each write; the headers therefore put each
such word on a separate line, often on a pair of lines, since many processors
of the x86 family fetch the lines two at a time. Also, a read-modify-write
(e.g., a compare-and-swap or an exchange) costs several times a plain access,
and it orders the memory around it. A structure is "fast" when its common case
has none, and [Table 24.1](24-concurrent.md#tab-24-1) states, for each
operation, how many it pays. Finally, we recall the *ABA problem* of a
compare-and-swap on a pointer. A thread reads the top $A$ of a stack and its
successor $B$; another thread pops $A$ and $B$ and pushes $A$ again; then the
compare-and-swap of the first thread from $A$ to $B$ succeeds, and puts back on
the stack a cell that is no longer there. In ADS the headers avoid it by
construction rather than by counters of versions (cf. [Lemma
24.3](24-concurrent.md#lem-24-3)).

Throughout the chapter $p$ is the number of the threads that use an object
and $c$ the capacity of a bounded queue, a power of 2, so that the index
$i$ lies at the place $i \bmod c$, computed by a mask. The head $h$ and the
tail $t$ of a queue are integers that only grow, and the items are those of
the indices in $[ h , t )$.

## 24.2 The structures and their costs {#sec-24-2}

In [Table 24.1](24-concurrent.md#tab-24-1) we list the structures of the area,
the threads that each admits, the progress it guarantees and the cost of
its operations, which the following sections prove one by one.

<span id="tab-24-1"></span>**Table 24.1.** The structures of
`ADS/concurrent`, the threads they admit, their progress and the cost of
their operations; $m$ is the number of the pairs of a queue or of a heap,
$n$ that of the elements of the union-find or of the queues of the
MultiQueue, $k$ that of the messages taken at once, $\ell$ that of the
lanes of an inbox and $L$ that of the lanes ever made in an `MPSCQueue`.

| Structure | Threads | Progress | Cost of an operation |
|---|---|---|---|
| `SPSCQueue` | one producer, one consumer | wait-free | $O( 1 )$, no read-modify-write |
| `MPSCQueue` | many producers, one consumer | wait-free push but for the allocation of a block | $O( 1 )$ amortized per item, no read-modify-write but per block; a pop also $O( L )$ for the empty lanes it passes |
| `MPSCInbox` | many producers, one consumer | wait-free push but for the allocation of a block, the first push of a thread (a lock) and that of a lane, lock-free take | a sequentially consistent store per push, no read-modify-write but per block; per take, $O( k + \ell )$ and a CAS per block given back |
| `MPMCQueue` | many producers, many consumers | lock-free but for a thread stopped between claim and publication | one CAS per operation without contention |
| `WorkStealingDeque` | one owner, many thieves | wait-free calls but for the allocation of a ring when a push doubles it, a steal may fail (abort); retried steals lock-free | $O( 1 )$ amortized for the owner, a CAS only on the last item; one per steal |
| `ConcurrentUnionFind` | any | lock-free | $O( \log_{2 + r / n} n )$ amortized over $r \ge n$ operations on one thread |
| `ConcurrentCuckooTable` | any | blocking (a lock per region), lookups without locks for atomic keys and values | $O( 1 )$ expected, $O( 1 )$ amortized for the doublings |
| `ConcurrentFlatTable` | any | wait-free lookups but across a growth, insertions blocking only during a growth (and the renewal of a group, with epochs) | $O( 1 )$ expected, $O( 1 )$ amortized for the growths; no removals; `clear()` $O( 1 + c / 2^{\lvert S \rvert} )$ amortized with epochs of $S$, for a capacity of $c$ places |
| `MultiQueue` | any, by a handle each | blocking (a lock per queue, taken at the first try but by the scan, which waits for each lock) | $O( \log m )$ amortized, $q / ( q - 1 )$ draws expected, plus $O( n )$ locks and reads for a pop that scans all the queues; relaxed |
| `StealablePriorityQueue` | one owner, many thieves | wait-free for the owner, lock-free steal | $O( \log m )$ for the owner, no read-modify-write; one exchange per steal |
| `LockFreePriorityQueue` | any, by a handle each | lock-free but for the allocation of a node; reclamation blocking | $O( \log m )$ expected insertion plus the prefix it passes, two CAS on average; one FAO per DeleteMin, plus the prefix walked; the prefix bounded on one thread (Lemma 24.35), unbounded while a thread is stopped in an insertion or a cut; exact |
| `LockFreeStack` | any, by a handle each | lock-free but for the allocation of a node and for the reclamation | one CAS per push and per pop without contention, plus the reclamation |
| `LockFreeQueue` | any, by a handle each | lock-free but for the allocation of a node and for the reclamation | two CAS per enqueue, one per dequeue without contention, plus the reclamation |
| `EpochDomain` (`FraserEpochs`) | any, by a record each | blocking: a thread stopped in a guard stops the frees | one exchange per guard; $O( N )$ per $R$ retirements, for $N$ records |
| `HazardDomain` (`HazardPointers`, `hazard_pointer`) | any, by a record or a hazard pointer each | lock-free; fewer than $B ( 2 H + 64 )$ nodes waiting | one exchange per node protected; $O( \log H )$ amortized per node retired, for $H$ slots and $B$ bins |
| `ConcurrentBTreeMap` | any, by a handle each | lookups that write nothing and wait only for a lock held; modifications blocking (a lock per node changed), deadlock-free; reclamation blocking | $O( h \log C )$ reads per lookup on a tree of height $h$ and nodes of $C$ keys, plus $O( C )$ amortized per insertion without erasures and $O( h C )$ per modification in the worst case (a split or a merge per level, each followed by a restart), restarts by contention excluded; ordered scans |
| `EventCount` | any | a waiter sleeps, a notifier never waits | a fence and a read when nobody waits |
| `SingleWriterFlatTable` | one writer, many readers | wait-free for the writer but for the allocation of a growth, wait-free lookups but across a growth | $O( 1 )$ expected, no read-modify-write; $O( 1 )$ amortized for the growths |
| `MinBoard` | one writer per slot, many readers | wait-free | a load and at most a store per publish, $p$ loads per `min()`; coherence only; a raise two read-modify-writes, `consistentMin()` two more loads (since 0.2.0) |
| `StealableRanges` | one owner per range, many thieves | lock-free | one CAS per position taken, one per steal of half a range and a store (since 0.2.0) |
| `StealRequests` | one victim per word, many thieves | a thief waits for its answer once its request is claimed | one CAS per request, per claim and per withdrawal, a relaxed load per poll (since 0.2.0) |
| `DepthPool` | any | blocking (one lock) | $O( 1 )$ amortized and one read-modify-write per push or pop, none for a pop of an empty pool (since 0.2.0) |
| `ConcurrentParetoMap` | any | blocking (a lock per shard) | $O( 1 + m_k )$ expected for the $m_k$ labels of the key, one read-modify-write (since 0.2.0) |

We remark that the queues of one producer or of one consumer are cheaper than
the general one because each of their indices has a single writer. Such an
index is written by plain stores with release and read by loads with acquire,
and no read-modify-write is needed; many writers of one index, instead, must
agree by a compare-and-swap, and contend on its line. This remark runs through
the whole chapter. Indeed, the structures are designed so that the "common"
case of an operation writes only words that no other thread writes, and they
pay a read-modify-write only where two threads may really want the same thing
(e.g., the last item of a deque, a free place of a table, or an offer of a
queue that is stolen, cf. [§24.11](24-concurrent.md#sec-24-11)).

Each structure exposes its template parameters as member types, `Item` for
the items of the queues and of the deque, `Key` and `Item` for the pairs of
the priority queues (and, in `StealablePriorityQueue`, `Entry` for the
pair kept and `Bound` for its bound, see
[§24.11](24-concurrent.md#sec-24-11)), and `Key` and `Value` for the
tables; we name them in the following sections only where they matter.

<span id="sec-24-2-exceptions"></span>**The exception contract** (since
0.2.0). Every structure of the area, and the channels, the mailbox and the
pool of [Chapter 25](25-parallel.md#ch-25) built on them, gives the basic
guarantee of the containers of the standard library when a function of the
user (a handler, a hash, an equality, the function of an update), a
constructor, a copy, a move or an allocation throws: the exception goes
through, no thread waits for ever for the one that threw (a lock, a critical
section, a claimed place or a counter left behind), no object is destroyed
twice or used after its destruction, and each item is either in the
structure, once, or has been handed out, once. The last point rests on one
rule for the two ends of a queue, the rule of `SPSCQueue::consume()`: an item
whose construction throws is not inserted, and a batch pushed at once is
pushed whole or not at all; an item handed to a function that throws counts
as handed, as do the items before it, while those after it stay for the next
call, in their order. We list in [Table 24.2](24-concurrent.md#tab-24-2) what
each structure does when it meets an exception; the tests
`exceptions-*` (the label `exceptions` of ctest) make each case throw, with
an item that aborts on a second destructor, and run the structure on under a
watchdog of 60 seconds.

<span id="tab-24-2"></span>**Table 24.2.** What the structures do when an
operation throws.

| Structure | Throws in | Guarantee |
|---|---|---|
| `SPSCQueue` | a construction, a move out, the function of `consume()` | the item not pushed, and `pushMany()` all or none; a pop keeps its item; `consume()` dequeues the items called |
| `MPSCQueue` | the same, an allocation of a block | the item not pushed, and `pushMany()` (since 0.2.0) all or none; a pop and `consume()` (since 0.2.0) dequeue the item whose move or call threw, and those before it |
| `MPSCInbox` | the same | as `MPSCQueue`; `takeInto()` loses the message whose append throws, `consume()` (since 0.2.0) appends nothing |
| `MPMCQueue` | a construction after the claim, a move out | the place published as a hole, which the consumer that claims it skips; a pop frees its place, the item lost |
| `WorkStealingDeque` | the allocation of a doubling | the deque as it was; `reserve( m )` (since 0.2.0) makes the room of $m$ pushes first |
| `ConcurrentFlatTable` | a node, a copy, the equality, the function of `update()` | the critical section left by a guard, nothing inserted |
| `ConcurrentCuckooTable` | the hash, the equality, a copy, an allocation | the locks released, the table with its pairs; a doubling copies the pairs and keeps the old table until the new one replaces it, so that a throw in any part of the migration leaves the old one in use |
| `MultiQueue` | the copy of an item, an allocation of the heap | every lock released by a guard; with moves that do not throw, the queue with its pairs (in `pushAll()`, those before the one that threw) |
| `SharedWorkPool` | a push | the count taken back, so that `size()` counts the pairs in the queue |
| `DepthPool` | a copy, a move out, an allocation | the lock released by a guard; a push leaves the pool as it was, a pop keeps its task (since 0.2.0) |
| `ConcurrentParetoMap` | a copy of the label, an allocation | the lock released by a guard, the labels of the key as they were (since 0.2.0) |

The implementations commit the state of the consumer per item by a guard
(`detail::CommitGuard`), give a block back to its producer only once the
consumer has left it, leave every lock and every critical section through a
guard, and, where an index is claimed before its item exists (the queue of
Vyukov), publish the place as a hole that the consumers skip, as the queue
of folly does with a failed slot. On the path that does not throw a guard
costs the stores it makes, which the code made already; a doubling of the
cuckoo table, instead, copies the pairs that are not trivially copyable
(e.g., strings) where it moved them, which is the price of a table that a
throwing hash cannot leave without pairs.

## 24.3 Queues of one producer {#sec-24-3}

`SPSCQueue` is the circular vector of the queue of [chapter
4](04-queue.md#ch-4) shared by two threads. Only the producer writes the tail
$t$, and only the consumer writes the head $h$; each index is thus an atomic
written with release and read with acquire, and no lock is needed (the queue of
[Lamport 1983](Z-bibliography.md#ref-lamport1983)). The queue is full when $t -
h = c$ and empty when $h = t$. Since the indices only grow and are reduced by
the mask at each access, the two tests hold also when the integers wrap around.
Each thread keeps besides a copy of the index of the other one,
$\mathit{seen}_P \le h$ for the producer and $\mathit{seen}_C \le t$ for the
consumer, and reads the index again only when the queue looks full or empty by
the copy ([Lee, Bu and Chandranmenon 2010](Z-bibliography.md#ref-lee2010)). A
stale copy is never ahead of the index it copies; hence it can only make the
queue look fuller or emptier than it is. [Figure
24.2](24-concurrent.md#fig-24-2) shows the vector before and after a push, with
both copies stale and neither of them read.

![Figure 24.2. An `SPSCQueue` of capacity 8 with the items `b`, `c`, `d`, before and after `push(e)`; the producer writes the place $t \bmod 8$ and then the tail, and the copies $\mathit{seen}_P$ of the head and $\mathit{seen}_C$ of the tail, both stale, are not read, since the queue looks neither full to the producer nor empty to the consumer.](../figures/concurrent-spsc.svg){#fig-24-2}

The class gives the producer `push()` and `emplace()`, the consumer `pop()`
and `tryPop()`, and both of them the batch operations and the wait of
[§24.10](24-concurrent.md#sec-24-10); its public members are

```cpp
// declarations of <ADS/concurrent/SPSCQueue.h>
template< class T >
class SPSCQueue
{
 public:
 explicit SPSCQueue( std::size_t capacity );
 bool push( const T & v );
 bool push( T && v );
 template< class... Args >
 bool emplace( Args &&... args );
 std::optional< T > pop( void );
 bool tryPop( T & x );
 template< class It >
 std::size_t pushMany( It first , std::size_t n );
 template< class F >
 std::size_t consume( F && f , std::size_t n = std::size_t( -1 ) );
 void notify( void ) noexcept;
 void waitPop( T & x );
 std::size_t size( void ) const;
 std::size_t capacity( void ) const;
 };
```

and two threads use it as follows, the producer with `push()`, which
answers false on a full queue, and the consumer with `waitPop()`:

```cpp
ADS::SPSCQueue< int > Q( 1024 );  // c = 1024
std::thread producer( [ & ]() {
 for( int i = 0 ; i < 100 ; ++i ) {
  while( ! Q.push( i ) ) {
   }  // full: try again
  Q.notify();
  }
 } );
long sum = 0;
for( int i = 0 ; i < 100 ; ++i ) {
 int x;
 Q.waitPop( x );  // the items 0, 1, ..., 99
 sum += x;
 }
producer.join();  // sum is 4950
```

<span id="alg-24-1"></span>**Algorithm 24.1.** The push and the pop of
`SPSCQueue` ([Lamport 1983](Z-bibliography.md#ref-lamport1983), with the
copies of [Lee et al. 2010](Z-bibliography.md#ref-lee2010) and the wait for
a batch of [Wang et al. 2013](Z-bibliography.md#ref-wang2013));
$A[ 0 .. c - 1 ]$ is the vector.

--8<-- "generated/SPSCQueue-emplace.pseudo.md"

--8<-- "generated/SPSCQueue-tryPop.pseudo.md"

We view the correctness of the queue as the transfer of each item, and of each
place, between the two threads in the order of happening before. Two pairs
of a release and an acquire give it.

<span id="lem-24-1"></span>**Lemma 24.1.** *Let the producer write the item
of the index $t$ and then store $t + 1$ in the tail with release, and let
the consumer load the tail with acquire, read the items of the indices
below it, and then store the new head with release, which the producer
loads with acquire before it reuses a place. Then the consumer reads each
item whole, after it was written, and the producer never overwrites an item
not yet read:*

$$
\mathrm{write}( A[ i ] ) \to \mathrm{read}( A[ i ] ) \to
\mathrm{write}( A[ i + c ] ) \quad \forall i , \tag{24.1}
$$

*where $\to$ is the order of happening before. The queue is wait-free, and
it is linearizable with the point of a push at its store of the tail and
that of a pop at its store of the head (at its load of the tail if it
finds the queue empty).*

*Proof.* We follow the item of the index $i$. Its write precedes in the
producer the release store of a tail larger than $i$, which the consumer reads
by an acquire load before it reads $A[ i ]$. These two accesses synchronize,
whence the first arrow of (24.1). Similarly, the second arrow follows from the
argument on the head, since the producer writes $A[ i + c ]$ only after it has
read a head larger than $i$, i.e., after it has found $t - h < c$. A stale copy
can only make the test of full (of empty) succeed where the index would make it
fail, and the copy is read again before the queue is declared full (empty);
thus no push and no pop fails wrongly. Each operation runs a constant number of
steps, whatever the other thread does. At its store of the tail a push makes
its item visible at the end of the queue, and at its store of the head a pop
removes the first item, which it has read; the order of these points is the
order of the operations of the sequential queue. $\square$

The implementation follows [Algorithm 24.1](24-concurrent.md#alg-24-1)
line by line; it builds the item in place, and it compares the index with
the copy before it reads the index of the other thread (lines 3 to 5 of
`emplace()`), so that the common case reads no line that the other thread
writes.

Two "details" of engineering change the time of a queue between two cores
several times over, without changing its argument. First, each index lies
with the copy of its own thread on a line of cache (since 0.2.0; the two
indices and the two copies took four lines before), the two lines in
different pairs of lines, so that a push or a pop writes one line, which
the other thread reads only for the index. A thread that spins on a full or
empty queue rewrites its copy, and this layout keeps it from invalidating a
line that the other thread writes or reads often, also through the prefetch
of the adjacent line. Also, the places
are raw memory with a line of padding at each end, and the first and the last
items share no line with other data. Second, a consumer that is right
behind a "streaming" producer, and looks again at once, would take from it
at each item the lines of the tail and of the item it is writing. When the
last pop took an item and the consumer finds some new ones, but fewer than
$\min( 64 , c / 2 )$, it therefore waits 64 pauses of the
processor for a batch before it takes them (the backtracking of B-Queue,
[Wang et al. 2013](Z-bibliography.md#ref-wang2013)). Then the lines travel
once per batch. After a pop that found no item, instead, the consumer takes
at once what comes, and a single item after a "silence" costs no wait.
Furthermore, a consumer that finds the queue empty prefetches the line of
its next place before it reads the tail again. When the item has come, the two
lines travel together, and a round trip between two threads usually costs
one miss a side instead of two in a row.

Two batch operations publish several items by one store of the tail and free
several places by one store of the head, which is the "cheapest" way in which
one can move many items between two threads. Note that `consume( f , n )` calls
$f$ on each item in place, and dequeues the items called also when a call
throws.

--8<-- "generated/SPSCQueue-pushMany.pseudo.md"

--8<-- "generated/SPSCQueue-consume.pseudo.md"

`MPSCQueue` serves many producers and one consumer, and is unbounded. Each
producer has a *lane*, i.e., a queue of one producer and one consumer, and the
producers never compete with one another. Its consumer takes the lanes in turn,
and drains the one it is on before it moves to the next. We build a lane as a
list of blocks of $B$ places (1024 by default, a power of 2), after the list of
bounded buffers of [Aldinucci et al.
2012](Z-bibliography.md#ref-aldinucci2012). Each producer writes the places of
its last block in order and publishes, after each item, their count $f$ in the
block, by a store with release and no read-modify-write. When the block is full
it links a new one after it, by a store with release of the link. In turn, the
consumer reads the count of its block once for all the items that it shows, and
takes them. When it has taken the $B$ items of a block and finds the next one
linked, it gives the block back to its lane, on a stack that the producer
empties at once, by an exchange, when it needs a block and before it allocates
one ([Figure 24.3](24-concurrent.md#fig-24-3)). A producer is a handle of class
`Producer` that `producer()` returns, used by one thread at a time. All the
lanes form a list built by the push of Treiber of
[§24.4](24-concurrent.md#sec-24-4), and they live as long as the queue, also
when their producer is gone and its items are still to be taken; hence a pop
also reads the count of each empty lane that it passes, and costs $O( L )$
time for the $L$ lanes ever made besides the $O( 1 )$ amortized of its items
(e.g., $\Theta( L )$ for a `tryPop()` on an empty queue, or for each pop when
only the oldest and the newest lane receive items, in turn).

![Figure 24.3. An `MPSCQueue` with two lanes of blocks of 4 places; $f$ is the count of the items written in a block, the consumer reads from the place below its arrow and the producer writes at the place under its own; the first lane has a block that the consumer gave back, on the stack from which the producer takes its next block.](../figures/concurrent-mpsc.svg){#fig-24-3}

Its public members are those below; a producer pushes through its handle,

```cpp
// declarations of <ADS/concurrent/MPSCQueue.h>
template< class T , std::size_t B = 1024 >
class MPSCQueue
{
 public:
 class Producer
 {
  public:
  template< class... Args >
  void emplace( Args &&... args );
  void push( const T & v );
  void push( T && v );
  template< class It >
  void pushMany( It first , std::size_t n );
  void notify( void );
  };
 Producer producer( void );
 bool tryPop( T & x );
 std::size_t popInto( T * out , std::size_t n );
 template< class F >
 std::size_t
 consume( F && f , std::size_t n = std::numeric_limits< std::size_t >::max() );
 void waitPop( T & x );
 std::size_t waitPopInto( T * out , std::size_t n );
 bool empty( void );
 };
```

e.g., four threads that each send 1000 items to one consumer:

```cpp
ADS::MPSCQueue< int > Q;
std::vector< std::thread > T;
for( int k = 0 ; k < 4 ; ++k )
 T.emplace_back( [ & , k ]() {
  auto P = Q.producer();  // one lane per handle
  for( int i = 0 ; i < 1000 ; ++i )
   P.push( 1000 * k + i );
  P.notify();
  } );
int x , got = 0;
while( got < 4000 ) {
 Q.waitPop( x );  // in order within each lane
 ++got;
 }
for( auto & t : T )
 t.join();
```

where `pushMany( first , n )` (since 0.2.0) writes $n$ items into the lane
and publishes them by one store, all of them or none if a copy throws, and
`consume( f , n )` (since 0.2.0) calls $f$ on at most $n$ items of one lane
in place, which `popInto()` does with the moves into its array.

<span id="alg-24-2"></span>**Algorithm 24.2.** The operations of
`MPSCQueue` (the list of bounded buffers of [Aldinucci et al.
2012](Z-bibliography.md#ref-aldinucci2012), the wait for a batch of [Wang
et al. 2013](Z-bibliography.md#ref-wang2013), and the stack of [Treiber
1986](Z-bibliography.md#ref-treiber1986) for the lanes).

--8<-- "generated/MPSCQueue-emplace.pseudo.md"

--8<-- "generated/MPSCQueue-popInto.pseudo.md"

--8<-- "generated/MPSCQueue-producer.pseudo.md"

We may thus see each lane as a queue of Lamport whose block holds the count of
its items in place of the tail, and [Lemma 24.1](24-concurrent.md#lem-24-1)
applies (cf. (24.1)) to it place by place: the item is written before its count
is published, and the consumer reads the count with acquire before the items. A
block is reused by its producer only after the consumer has read all its $B$
items and has pushed it, with release, on the stack of the blocks given back.
Its producer takes that stack by an exchange with acquire, and therefore (24.1)
holds for each place of a block across its reuses. We observe that this stack
has one pusher, the consumer, and one taker, which takes it all at once; it has
thus no ABA problem (cf. [Lemma 24.3](24-concurrent.md#lem-24-3)).

<span id="lem-24-2"></span>**Lemma 24.2.** *A lane of `MPSCQueue` that has
held at most $m$ items at once keeps at most $\lceil m / B \rceil + 1$
blocks. A push costs $O( 1 )$ time and no read-modify-write, but for the
push that finds its block full, which costs at most an exchange (none when
its spare stack has a block), or an allocation when the lane has fewer
blocks than it needs.*

*Proof.* At any moment the blocks of a lane in use are those from the block
of the consumer to that of the producer, which hold the items present; they
are at most $\lceil m / B \rceil + 1$, since the first and the last may be
partly empty. A block out of them lies in one of the two stacks of blocks
to reuse, and a producer allocates a block only when both stacks are empty,
i.e., when all the blocks of the lane are in use. Hence the lane never
holds more blocks than the largest number in use at once. A push writes its
item and a count, two stores with no read-modify-write, unless it finds
its block full; then it
takes a block from its spare stack, or all the stack given back by an
exchange, or a new block. $\square$

We conclude that in a steady state a lane cycles over the same blocks, which
stay in the caches. Here the count and the link of a block share a line that
only the producer writes, and the consumer touches the lines of the producer
once per batch, with the same wait for a batch as `SPSCQueue` (when a call took
some items and the next one finds fewer than $\min( B , 64 )$ in the block).
Furthermore, the consumer of either queue may sleep until an item comes, by
`waitPop()`, on the event count of [§24.10](24-concurrent.md#sec-24-10) (and
the consumer of `MPSCQueue` by `waitPopInto( out , n )`, the `popInto()` that
sleeps until at least one item comes); the producers then call `notify()` after
their pushes.

## 24.4 Queues of many producers or of many consumers {#sec-24-4}

`MPSCInbox` is the queue of many producers that requires least of them, e.g.,
the inbox of a worker of a parallel search, into which the other workers send
their messages: any thread may push, with no handle, and its consumer takes all
the messages waiting at once. It is built on the lanes of `MPSCQueue` (since
0.2.0; before, it was a stack of Treiber of linked cells), which it gives to
the threads by itself (as the "implicit producers" of the queue of
[Desrochers 2014](Z-bibliography.md#ref-desrochers2014)). A thread, at its
first push into any inbox, takes a small *index* from a list shared by all the
inboxes, under a lock, and gives it back when it ends. An inbox keeps a
directory of its lanes by index, two levels of 256 pointers each; a thread that
finds no lane at its index makes one, links it to the list of the lanes by a
compare-and-swap (the push of [Treiber
1986](Z-bibliography.md#ref-treiber1986)), and keeps it for all its pushes. A
thread that later takes the same index takes over the lanes of that index in
every inbox, which the lock of the indices makes safe, since it orders the
pushes of the thread that gave the index back before those of the thread that
takes it. A lane is a list of blocks of $B$ places ($B = 64$ by default)
written in order by its producer, which publishes the number $s$ of the
messages it has sent so far. The consumer keeps the number $g$ of those it has
taken; it moves out the messages $g , \ldots , s - 1$ in the order of sending,
block after block, and gives each block back to the lane as soon as it has
passed it, as in `MPSCQueue` ([Figure 24.4](24-concurrent.md#fig-24-4)). Hence
a producer writes no line that another producer writes, a message takes
$\mathrm{sizeof}( T )$ bytes with no link, and the consumer reads the messages
once, in the order of the memory.

We remark that a stack of Treiber of the messages, pushed by a compare-and-swap
on its top and taken at once by an exchange, would be simpler, and it gives the
same order per producer once the stack taken is reversed. Its costs, however,
grow with the backlog. Each push is then a read-modify-write on the one line of
the top, shared by all the producers, and each message carries its link.
Furthermore, when the producers outrun the consumer, a take gets all the
backlog, newest first, and walks it twice (to reverse it and to move the
messages out) through memory that grows with it, while no block can be reused
before the walk ends. Thus, once the backlog no longer fits the caches, each
message typically costs a few misses. The lanes instead read each message once,
sequentially, and a block given back as soon as it is passed is the next that
its producer fills, while it is still in the caches. Fetch-and-add on a shared
index is the other known road, the one of the queues of [Morrison and Afek
2013](Z-bibliography.md#ref-morrison2013), of [Yang and Mellor-Crummey
2016](Z-bibliography.md#ref-yang2016) and of [Romanov and Koval
2023](Z-bibliography.md#ref-romanov2023), which serve many consumers too; with
one consumer, however, the lanes need no read-modify-write on a shared line at
all.

![Figure 24.4. The lanes of an `MPSCInbox` of blocks of 4 places, found in its directory by the indices 0 and 3 of their threads: the first has sent 7 messages and the consumer has taken 5 of them, having passed and given back the first block; the second is empty, and the consumer, about to sleep, has raised its flag.](../figures/concurrent-inbox.svg){#fig-24-4}

A push wakes the consumer only when the consumer is about to sleep. The
consumer in `waitTake()`, once its takes have found nothing for a while,
announces itself to the event count of
[§24.10](24-concurrent.md#sec-24-10) and takes once more before it sleeps;
in that last take, when it finds a lane empty and its flag $\mathit{idle}$
down, it raises the flag and then reads $s$ once more. A lane is born with
its flag raised. A producer,
after publishing $s$, reads the flag of its lane and, only when it is raised,
lowers it and calls `notify()`. Both $s$ and the flag are sequentially
consistent, and therefore a burst of messages costs one notification (a
fence) instead of one per message. A consumer that only takes, without
sleeping, raises no flag (since 0.2.0; before, each take raised the flag of
every lane it found empty), so that its producers pay a sequentially
consistent store and the read of a flag that stays down, on a line apart
from the blocks given back, which the producer reads only when it needs a
block; before, a consumer that kept up raised the flags at each take, and
the next push of each producer paid a second sequentially consistent store
and the fence of `notify()`. Finally,
a take that follows one that found messages in a lane, and finds fewer than
$\min( B , 64 )$ there, waits once for a batch, as `MPSCQueue` does. A consumer
that looked again at once, right behind its producer, would take from it the
lines it is writing. This inbox suits the messages that come in bursts as well
as a stream. The case `mpsc` of the benchmark `concurrent` sends through it
$10^6$ and $10^7$ messages from one producer, sizes at which a backlog no
longer fits the caches. It compares the inbox with `MPSCQueue`,
`boost::lockfree::queue` and the queue of [Desrochers
2014](Z-bibliography.md#ref-desrochers2014) (`moodycamel::ConcurrentQueue`);
the ratios of the last two go in [Table 24.3](24-concurrent.md#tab-24-3), empty
until the campaign. The benchmark `mpsc producers` (`ADS_BENCH_PRODUCERS=k`,
4 producers in `bench/run.sh`) sends the same numbers of messages from $k$
threads into one inbox. There the producers of the lanes write no common
line, whereas those of `boost::lockfree::queue` meet on the compare-and-swap of
its tail; built with `ADS_BENCH_OLD` on the headers of the release 0.1.0, whose
inbox is a stack of Treiber with one top shared by all the producers, the same
cells measure what the lanes save.

<span id="tab-24-3"></span>**Table 24.3.** The time of each competitor divided
by that of `MPSCInbox` in the case `mpsc` of `concurrent` (above 1 when the
inbox is faster). The ratios are those of each size of the campaign, as
`bench/plots.py` writes them.

| Messages | `boost::lockfree::queue` | `moodycamel::ConcurrentQueue` |
|---|---|---|
| $10^6$ | | |
| $10^7$ | | |

Its public members are

```cpp
// declarations of <ADS/concurrent/MPSCInbox.h>
template< class T , std::size_t B = 64 >
class MPSCInbox
{
 public:
 void push( T v );
 std::vector< T > take( void );
 std::size_t takeInto( std::vector< T > & out );
 template< class F >
 std::size_t consume( F && f );
 template< class S >
  requires( requires( S & s , T && x ) { s.push_back( std::move( x ) ); } ||
            requires( S & s , T && x ) { s.push( std::move( x ) ); } )
 std::size_t takeInto( S & sink );
 bool tryPush( T v );
 void close( void );
 bool closed( void ) const;
 std::vector< T > waitTake( void );
 template< class Rep , class Period >
 std::vector< T > waitTakeFor( std::chrono::duration< Rep , Period > t );
 bool empty( void ) const;
 std::size_t lanes( void ) const;
 };
```

where `takeInto()` (since 0.2.0) appends the messages of `take()` to a
vector that keeps its room from call to call, `consume( f )` (since 0.2.0)
calls $f$ on each of them in place, with no vector, and `waitTake()` is the
`take()` that sleeps until a message comes, on the event count of
[§24.10](24-concurrent.md#sec-24-10); only the consumer calls `empty()`
(since 0.2.0; before, any thread could), which reads the counts of the lanes.
Finally, `lanes()` (since 0.2.0) is the number of the
lanes, which any thread may read. Since 0.2.0 an inbox may also be closed:
`close()`, which any thread may call, stores a flag sequentially consistent
and notifies the event count, after which `waitTake()` and `waitTakeFor()`
return the messages left, or none, without sleeping, and `tryPush( v )`
drops $v$ and returns false, while `push()` still sends. `waitTakeFor( t )`
sleeps at most $t$, on `EventCount::commitWaitFor()`
([§24.10](24-concurrent.md#sec-24-10)), and `takeInto( sink )` fills any
container or queue of the consumer that has `push_back()` or `push()`. The
calls of the consumer may also pass from one thread to another, provided
that each is ordered by happens-before with the next (e.g., under a mutex of
the client), since the state of the consumer is plain data that the mutex
hands over. Of course, the inbox is not lock-free in the strict sense: the
first push of a thread takes the mutex of the indices and a block that fills
with none given back is allocated. The inbox whose takes respect
happens-before among all the producers, `OrderedMPSCInbox`, is in
[§25.13](25-parallel.md#sec-25-13). A lane and its first block are made at the
first push of an index of threads into the inbox, and never before, so that
an inbox that $\ell$ threads have reached holds $\ell$ lanes of 512 bytes
(four pairs of lines) with $\ell$ blocks of $16 + B \cdot
\mathrm{sizeof}( T )$ bytes, besides its directory of $2^{11}$ bytes, a
chunk of $2^{11}$ bytes for each range of 256 indices of threads that pushed
into it (one at least, after the first push) and the blocks of a backlog;
[§25.13](25-parallel.md#sec-25-13) uses this bound for
the channels among $p$ workers.

<span id="alg-24-3"></span>**Algorithm 24.3.** The push and the take of
`MPSCInbox` (the lanes of [Desrochers
2014](Z-bibliography.md#ref-desrochers2014) on the list of bounded buffers
of [Aldinucci et al. 2012](Z-bibliography.md#ref-aldinucci2012), linked by
the push of [Treiber 1986](Z-bibliography.md#ref-treiber1986)).

--8<-- "generated/MPSCInbox-push.pseudo.md"

--8<-- "generated/MPSCInbox-take.pseudo.md"

<span id="lem-24-3"></span>**Lemma 24.3.** *Let a stack be pushed only by a
compare-and-swap whose new value is a cell of the pushing thread, and be
emptied only all at once, by an exchange (the list of the lanes of
`MPSCInbox` and of `MPSCQueue`, never emptied, and their stacks of the
blocks given back). Then (i) the ABA problem does not occur: each successful
push links its cell above the true top, and each exchange returns all the
cells pushed before it and not yet taken. Furthermore, in `MPSCInbox`, (ii)
the takes return each message sent once, those of each sender in the order
of sending, and a block is written again only after the consumer has moved
out its messages and read its link; (iii) no wake-up is lost: if the
consumer sleeps in `waitTake()` while a message is waiting, the push of that
message calls `notify()` after the consumer announced itself; (iv) a push
costs $O( 1 )$ time, a sequentially consistent store and the read of the
flag, and no read-modify-write but an exchange when its block is full (none
when its lane has a spare block), the lock of the indices at the first push
of a thread (under which it finds the smallest of the $f$ indices given back,
in $O( f )$ time), and, at the first push of a lane, the allocation and the
loop
of compare-and-swap that links it; a take costs
$O( k + \ell )$ time for the $k$ messages taken and the $\ell$ lanes, and
one loop of compare-and-swap per block given back.*

*Proof.* (i) We recall that the ABA problem needs a compare-and-swap whose
expected value was read before the cell it names was removed and put back. Here
the only compare-and-swap on the top is that of a push, whose expected value is
the top read by the pusher. If it succeeds, the top is that value at that
instant, whatever happened in between (e.g., an exchange, then pushes that
brought the top back to the same address after a reuse of the cell). The cell
becomes the new top above the cell that is really there, since a push never
reads the successor of the top. No cell is ever popped singly. An exchange is
one atomic step, and the cells it returns are those of the pushes that precede
it in the order of the modifications of the top. Finally, a push publishes its
cell with release and the exchange reads the top with acquire, and therefore
the contents of the cells are seen.

(ii) The lane of an index is written by one thread at a time: by the thread
that holds the index, and by the next one only after the first has given the
index back, under the lock that the next one takes. Hence the writes of the
first happen before those of the next. Each lane is thus a queue of one
producer and one consumer, as a lane of `MPSCQueue`, whose count is $s$. A push
writes its message (and, at a full block, the link to the next block, with
release) before it publishes $s$, and a take reads $s$ before the messages,
with an order at least as strong as acquire; by [Lemma
24.1](24-concurrent.md#lem-24-1), the consumer then sees the messages $g ,
\ldots , s - 1$ whole and the links of the blocks they lie in. It moves them
out in the order of the places, which is the order of sending, sets $g \gets
s$, and gives a block back by a compare-and-swap with release only after it has
moved out all its messages and read its link. The producer takes the blocks
given back by an exchange with acquire before it writes them, and by (i) a
block is in one stack at most. Hence no message is taken twice or lost, and no
place is written while the consumer reads it.

(iii) Let the consumer sleep in `waitTake()` while the message $x$ of the lane
$\ell$ waits. Before sleeping it announced itself to the event count and then
ran the last take, which missed $x$. All the reads and writes of $s$ and of
$\mathit{idle}$ are sequentially consistent, and they therefore lie in a single
total order $S$ consistent with the order of each thread; the read of $s$ that
missed $x$ precedes in $S$ the publication of $x$, and hence the read of the
flag by the producer of $x$. In that take the consumer either raised the flag
and then read $s$, or read the flag after $s$ and found it raised. In the first
case the raising follows the announcement and precedes the read of the
producer. In the second, the last write of the flag before the read of the
consumer is a raising (by the consumer, in an earlier last take, or at the
birth of the lane), and a lowering that follows it in $S$ follows that read,
and hence the announcement. In both cases the producer of $x$ reads the flag
either raised, and then calls `notify()`, or lowered by a push of $\ell$ that
follows the announcement and called `notify()` after lowering it. Hence a
`notify()` follows the announcement of the consumer, and by the argument of
[§24.10](24-concurrent.md#sec-24-10) it wakes the consumer, whose next take
sees $x$ or repeats the argument.

(iv) A push finds its lane by two loads, writes its message and publishes $s$.
Its only read-modify-writes are the exchange that takes the blocks given back,
when its block is full and its spare stack empty, and the loop that links a new
lane, which fails only when another lane was linked in between, and is
therefore lock-free. A take reads $s$ of each of the $\ell$ lanes (and the
flag, in the last take of `waitTake()`), and moves out its $k$ messages. It
gives each block passed back by a loop of compare-and-swap that fails only when
the producer took the stack in between. $\square$

The same argument holds for the list of the lanes of `MPSCQueue` and for its
stacks of blocks given back. A push of `MPSCInbox` is wait-free but for the
allocation of a block, the first push of its thread, which takes the lock of
the indices, and its first push into the inbox, whose link may lose each round
to the other new lanes. A take is lock-free, since giving a block back may lose
to the producer that takes the stack.

`MPMCQueue` is the bounded queue of many producers and many consumers of
[Vyukov 2010](Z-bibliography.md#ref-vyukov2010), on a circular vector of $c$
places. Each place carries a *sequence* number besides the room of an item: the
place of the index $i$ holds the sequence $i$ when it waits for the push of
$i$, $i + 1$ when it holds the item of $i$, and $i + c$ when that item has been
taken and the place waits for the push of $i + c$. We let a producer read the
tail $p$ and the sequence $s$ of its place. If $s = p$ it claims the index by
$\mathrm{CAS}( t , p , p + 1 )$, builds the item and publishes it by storing
the sequence $p + 1$ with release; if $s < p$ the queue is full; and if $s > p$
another producer took $p$, and it reads the tail again. A consumer does the
same on the head $q$ with the sequence $q + 1$, and frees the place by storing
$q + c$ ([Figure 24.5](24-concurrent.md#fig-24-5)). Its tail and its head lie
on separate lines, and producers and consumers meet only at the places they
share, with one read-modify-write per operation.

![Figure 24.5. An `MPMCQueue` of capacity 4 with the items of the indices 5 and 6, before and after a push that claims the index 7: the place 3 held the sequence 7 (free for the index 7), and the push writes the item and then the sequence 8; the place 0 holds the sequence 8, i.e., it waits for the push of the index 8.](../figures/concurrent-mpmc.svg){#fig-24-5}

Its public members are

```cpp
// declarations of <ADS/concurrent/MPMCQueue.h>
template< class T >
class MPMCQueue
{
 public:
 explicit MPMCQueue( std::size_t capacity );
 template< class... Args >
 bool emplace( Args &&... args );
 bool push( const T & v );
 bool push( T && v );
 bool tryPop( T & x );
 std::size_t size( void ) const;
 bool empty( void ) const;
 std::size_t capacity( void ) const;
 };
```

where `push()` answers false on a full queue and `tryPop()` on an empty
one, and `size()` is exact only when no operation runs.

<span id="alg-24-4"></span>**Algorithm 24.4.** The push and the pop of
`MPMCQueue` ([Vyukov 2010](Z-bibliography.md#ref-vyukov2010)); $C[ i ]$ is
the place $i \bmod c$ and $C[ i ].s$ its sequence.

--8<-- "generated/MPMCQueue-emplace.pseudo.md"

--8<-- "generated/MPMCQueue-tryPop.pseudo.md"

We remark that the implementation compares the sequence with the index on their
difference, taken as a signed integer; the test thus holds across the
wrap-around of the integers, as the tests of `SPSCQueue` do.

<span id="lem-24-4"></span>**Lemma 24.4.** *In `MPMCQueue`, each index is
claimed by one producer and by one consumer. The consumer of the index $i$
reads the item that the producer of $i$ wrote, and the producer of $i + c$
writes the place only after the consumer of $i$ has read it; a failed
compare-and-swap means that another thread claimed the index.*

*Proof.* We note first that a compare-and-swap of the tail from $p$ to $p + 1$
succeeds for one thread only, since the tail never goes back, and the same
holds for the head. In fact, the producer of $i$ publishes by storing $i + 1$
with release after it has written the item, and the consumer claims $i$ only
after an acquire load that read $i + 1$, whence the first arrow of (24.1). In
turn, the consumer stores $i + c$ with release after it has read the item, and
the producer of $i + c$ claims its index only after it has read the sequence
$i + c$ with acquire, whence the second one. A producer that reads a sequence
below $p$ finds the item of $p - c$ not yet taken, i.e., the queue full, and
one that reads a sequence above $p$ was overtaken, and reads the tail again.
Also, the failure of its compare-and-swap means that another producer claimed
$p$, which is progress of the queue. Consumers are symmetric. $\square$

The queue is lock-free in the common case, but not in the strict sense of
[§24.1](24-concurrent.md#sec-24-1). In fact, a thread stopped between its
compare-and-swap and its publication holds up the threads that come round to
its place, which find a sequence that means neither "free" nor "full". For the
same reason a pop may answer that the queue is empty while a push that has
claimed its index has not yet published it, which is consistent with a
linearization point of the push at its publication. We remark that the rings of
[Nikolaev 2019](Z-bibliography.md#ref-nikolaev2019), with a cycle per place,
are lock-free in the strict sense, at the price of a somewhat more complex
protocol. In [chapter 25](25-parallel.md#ch-25) the farm takes its tasks from
an `MPMCQueue`; there such a stop happens only when the system deschedules a
thread, and it then delays the other threads only until that thread runs again.

## 24.5 The deque of work stealing {#sec-24-5}

In the scheduling by work stealing each worker pushes and takes its tasks at
the bottom of its deque, as on a stack, which keeps the tasks it made last, and
their data, in its cache. An idle worker steals the oldest task, at the top of
the deque of another worker; in a computation by fork and join this task is
often the root of a "large" subtree of work ([Blumofe and Leiserson
1999](Z-bibliography.md#ref-blumofe1999); the bound on the time of this
schedule is in [chapter 25](25-parallel.md#ch-25)). `WorkStealingDeque` is the
deque of [Chase and Lev 2005](Z-bibliography.md#ref-chase2005). Its owner
thread pushes and takes at the bottom, and any other thread steals from the
top, without locks, on a circular vector of $2^k$ places that the owner doubles
when it is full. In it, the bottom $b$ is written by the owner only, and the
top $t$, which only grows, only by a compare-and-swap; the items are those of
$[ t , b )$, at the places of their indices modulo the size of the vector
([Figure 24.6](24-concurrent.md#fig-24-6)). Its items are kept in atomics of
relaxed order, and their type must therefore be trivially copyable (e.g., an
index or a pointer to a task).

![Figure 24.6. A `WorkStealingDeque` of 8 places with the items `a`, `b`, `c` in $\lbrack t , b ) = \lbrack 2 , 5 )$, after `take()` of the owner, which takes `c` at the bottom, and after `steal()` of a thief, which takes `a` at the top; the violet cell is the place that the operation empties.](../figures/concurrent-deque.svg){#fig-24-6}

Its public members are

```cpp
// declarations of <ADS/concurrent/WorkStealingDeque.h>
template< class T >
class WorkStealingDeque
{
 public:
 explicit WorkStealingDeque( std::size_t capacity = 1024 );
 void push( T x );                 // the owner
 void reserve( std::size_t m );    // the owner
 std::optional< T > take( void );  // the owner
 bool steal( T & x );              // any thief
 std::size_t size( void ) const;
 bool empty( void ) const;
 std::size_t capacity( void ) const;
 };
```

in which `push()` doubles the vector when it is full, so that only `take()`
and `steal()` may fail, the latter also when it loses a race, and
`reserve( m )` (since 0.2.0) makes the room of $m$ more pushes at once, so
that the pushes after it allocate nothing and cannot throw (the pool of
[§25.3](25-parallel.md#sec-25-3) reserves the room of the tokens of a call
of `bulk()` before it pushes the first).

<span id="alg-24-5"></span>**Algorithm 24.5.** The operations of
`WorkStealingDeque` ([Chase and Lev 2005](Z-bibliography.md#ref-chase2005),
with the orders of memory of [Lê et al. 2013](Z-bibliography.md#ref-le2013));
$A$ is the vector of $|A|$ places, the index $i$ at its place
$i \bmod |A|$.

--8<-- "generated/WorkStealingDeque-push.pseudo.md"

--8<-- "generated/WorkStealingDeque-take.pseudo.md"

--8<-- "generated/WorkStealingDeque-steal.pseudo.md"

We first remark that, when more than one item is left, the owner and the
thieves take different items (the owner $b - 1$ and a thief $t$), and only the
thieves race among themselves, on the compare-and-swap of $t$. The somewhat
"delicate" case is the last item, which the owner and a thief must not both
take, nor both leave. Here the orders of memory matter, and [Lê et al.
2013](Z-bibliography.md#ref-le2013) placed two fences that make the deque
correct in the model of C11. In ADS, the header writes those fences as
sequentially consistent accesses to the bottom and to the top, since the
sanitizer of threads models these accesses but not the fences themselves.

<span id="lem-24-5"></span>**Lemma 24.5.** *Let `take()` store $b - 1$ in
the bottom and then load the top, and `steal()` load the top and then the
bottom, all four accesses sequentially consistent. Then, when one item is
left, the owner and a thief do not both take it, and they do not both leave
it while it is there.*

*Proof.* We place the four accesses in the total order $S$ of
[§24.1](24-concurrent.md#sec-24-1). If the load of the bottom of the thief
follows in $S$ the store of the owner, the thief either sees $t \ge b$ and
gives up, or it sees the item; in the second case both threads race for the
item by a compare-and-swap of $t$ from the same value, which only one of
them wins. Otherwise the load of the bottom of the thief precedes the store
of the owner, and hence the load of the top of the thief precedes the load
of the top of the owner. If the thief has already taken the item, the owner
sees the top raised and finds the deque empty; if not, the owner sees
$t = b - 1$ and races for the item by the compare-and-swap, as the thief
does. In each case at most one compare-and-swap of $t$ from the same value
succeeds, and when both threads race one of them wins. $\square$

We remark that with release and acquire only both threads could read the old
value of the word written by the other, and both take the item. The two
sequentially consistent pairs are the store of the bottom and the load of the
top of `take()` (lines 2 and 3 of its pseudocode in [Algorithm
24.5](24-concurrent.md#alg-24-5)) and the loads of the top and of the bottom of
`steal()` (its line 2); the other accesses are relaxed, or acquire for the
vector.

We note that a thief reads the item before the compare-and-swap that claims it,
from the vector that it reads after the bottom; the owner publishes a new
vector with release before it publishes a bottom that needs it. A doubling
copies the items of $[ t , b )$ to the same indices of the new vector, and a
thief that read the old vector thus reads from it an item that the copy did not
change; its compare-and-swap then decides whether the item is its. All the old
vectors are kept until the deque is destroyed, and no read is ever of freed
memory.

<span id="lem-24-6"></span>**Lemma 24.6.** *The doublings of a
`WorkStealingDeque` of initial capacity $c_0$ cost $O( 1 )$ amortized time
per push, and the vectors kept occupy less than twice the vector in use.*

*Proof.* We charge each doubling to the pushes before it. A doubling from
$2^k$ places copies $b - t = 2^k$ items. It happens
only after at least $2^{k - 1}$ pushes since the previous doubling (or $c_0$
pushes for the first), since a push adds one item and the vector was at
most half full after the previous doubling. Hence the copies are at most
twice the pushes, as for the vector of [Lemma 3.3](03-stack.md#lem-3-3).
The sizes of the vectors form the geometric series
$c_0 , 2 c_0 , \ldots , 2^j c_0$, whose sum is less than
$2^{j + 1} c_0$. $\square$

Thus `push()` and `take()` cost $O( 1 )$ time and no read-modify-write but
when `take()` reaches the last item, and `steal()` costs one
compare-and-swap. The sequential specification against which the deque is
correct lets a steal fail (an *abort*, as in [Chase and Lev
2005](Z-bibliography.md#ref-chase2005)): a thief fails when another thread
took the item it wanted, also while other items remain, and `steal()` then
returns false, so that the caller may try another victim.

<span id="lem-24-7"></span>**Lemma 24.7.** *`WorkStealingDeque` is
linearizable with respect to a deque whose steal may abort, with the point
of a push at its store of the bottom, that of a take at its store of
$b - 1$ (at its compare-and-swap on the last item, at its load of the top
when it finds the deque empty), and that of a steal at its
compare-and-swap (at its load of the bottom when it finds the deque empty).
Each call runs a constant number of steps, but for the copy of a doubling;
a thief that retries until it gets an item is lock-free.*

*Proof.* We observe first that the items present at any instant are those of $[
t , b )$ by the values of $t$ and $b$ in the order of their modifications, and
the points above are the instants at which these values change, or are read. A
push writes its item before its store of $b + 1$ and becomes the new bottom
item there. A take with more than one item left takes $b - 1$, which no thief
can reach, since a thief claims only $t < b - 1$ by its compare-and-swap of $t$
after it read the new bottom (it read $b$ after $t$, cf. [Lemma
24.5](24-concurrent.md#lem-24-5)); on the last item, take and steal race by a
compare-and-swap of $t$, and [Lemma 24.5](24-concurrent.md#lem-24-5) gives that
exactly the winner takes it, if anyone reads it there. A successful steal takes
the item $t$ at the instant at which $t$ grows, which is the top item of the
sequential deque then; a failed one changes nothing, and is an abort. Each
operation is a fixed sequence of loads, stores and at most one
compare-and-swap, with no loop but the copy of a doubling. A compare-and-swap
of $t$ fails only because another one on $t$ succeeded, i.e., another operation
completed; hence a thief that retries completes, or some other thread does, at
each of its failures. $\square$

This deque is that of the
pool of threads of [chapter 25](25-parallel.md#ch-25). Its argument returns in
[§24.11](24-concurrent.md#sec-24-11), where the queues of a search are
stolen without making their owner race for each item.

## 24.6 A union-find shared by threads {#sec-24-6}

`ConcurrentUnionFind` realizes the MFSET of [chapter 11](11-mfset.md#ch-11) on
the elements $0 , \ldots , n - 1$, for threads that unite and find at once
([Jayanti and Tarjan 2021](Z-bibliography.md#ref-jayanti2021)). It keeps a
forest of parents $p[ 0 .. n - 1 ]$, a root being its own parent, each parent
an atomic word changed only by a compare-and-swap (with no lock). Thus `find( x
)` climbs to the root by *splitting*: each element on the way is given the
parent of its parent, by a compare-and-swap whose failure is "harmless", and
the paths halve their lengths as they are walked. This is the concurrent form
of the path splitting of [Tarjan and van Leeuwen
1984](Z-bibliography.md#ref-tarjan1984). Then `unite( x , y )` finds the two
roots and hooks the larger one under the smaller, by a compare-and-swap of the
parent of the larger ([Figure 24.7](24-concurrent.md#fig-24-7)). The
compare-and-swap fails only if another thread hooked that root first, and it is
then tried again from the roots found anew.

![Figure 24.7. A `ConcurrentUnionFind` before and after `unite(6, 5)`: the splitting of `find(6)` gives 6 its grandparent 3, `find(5)` finds the root 0, and the larger root 3 is hooked under the smaller root 0; the violet elements are those whose parent changed.](../figures/concurrent-unionfind.svg){#fig-24-7}

Its public members are

```cpp
// declarations of <ADS/concurrent/ConcurrentUnionFind.h>
class ConcurrentUnionFind
{
 public:
 explicit ConcurrentUnionFind( std::size_t n );
 template< class Over >
 ConcurrentUnionFind( std::size_t n , Over && over );
 std::size_t size( void ) const;
 std::int32_t find( std::int32_t x );
 std::int32_t parent( std::int32_t x ) const;
 void compress( std::int32_t x );
 bool unite( std::int32_t x , std::int32_t y );
 bool sameSet( std::int32_t x , std::int32_t y );
 };
```

where `unite()` answers whether it joined two sets, and `parent()` reads
$p[ x ]$ without changing it. The constructor from $n$ and `over` (since 0.2.0)
writes the parents of the $n$ singletons by the calls `body( lo , hi )` on the
blocks of $[ 0 , n )$ that `over( n , body )` makes, e.g., the blocks of a
parallel loop, so that the threads that write the parents first also place
their pages.

<span id="alg-24-6"></span>**Algorithm 24.6.** The operations of
`ConcurrentUnionFind`: the splitting and the linking by index of [Jayanti
and Tarjan 2021](Z-bibliography.md#ref-jayanti2021).

--8<-- "generated/ConcurrentUnionFind-find.pseudo.md"

--8<-- "generated/ConcurrentUnionFind-unite.pseudo.md"

--8<-- "generated/ConcurrentUnionFind-sameSet.pseudo.md"

--8<-- "generated/ConcurrentUnionFind-compress.pseudo.md"

We now show that the correctness rests on an invariant of the order of the
elements, which no interleaving of the operations can break.

<span id="lem-24-8"></span>**Lemma 24.8.** *If a root $x$ is hooked only
under a root $y < x$, by $\mathrm{CAS}( p[ x ] , x , y )$, and a parent
$p[ x ]$ is otherwise only replaced by an ancestor of $x$, then at every
moment*

$$
p[ x ] \le x \quad \forall x , \tag{24.2}
$$

*the forest has no cycle, and the root of each tree is its least element;
hence the label $\mathrm{find}( x )$ of a set does not depend on the order
of the operations, once they have ended.*

*Proof.* We argue by induction on the successful compare-and-swaps. A hook
succeeds only if $x$ is still a root, and sets $p[ x ] = y < x$. The splitting
of `find()` replaces $p[ x ] = u$ by $g = p[ u ] \le u$, by a compare-and-swap
that fails if $p[ x ]$ changed in the meantime; the parent of $u$ only moves up
the tree of $u$, so $g$ is an ancestor of $x$, and $g \le u \le x$ keeps
(24.2). Along a path the elements decrease strictly (but at the root), which
excludes a cycle and makes the root the least element of its tree. `compress()`
sets $p[ x ]$ from $u$ to the root found from $u$, an ancestor of $x$, and the
same argument applies. $\square$

<span id="lem-24-9"></span>**Lemma 24.9.** *`ConcurrentUnionFind` is
lock-free and linearizable: a `find()` takes effect at the read that finds a
root, a `unite()` at its successful hook (or, when it answers false, at the
read of its second `find()` that found the same root), and a `sameSet()`
at the read by which its second `find()` found the root of $y$, whether it
answers true or false.*

*Proof.* A failed compare-and-swap of a splitting only leaves a longer
path, and it fails because another thread changed $p[ x ]$, by a hook or by
a splitting, both successful steps; a failed hook means that another
thread hooked $x$ first. Each loop of the operations thus repeats only
after a successful step of another thread, and since by [Lemma
24.8](24-concurrent.md#lem-24-8) every path decreases strictly, a thread
that runs alone ends after a finite number of steps; this is lock-freedom.
A root, once hooked, is never a root again, and the parents only move up
the trees, so that the sets only merge. At the read that finds a root $r$
from $x$, $r$ is the root of the tree of $x$, hence the answer of the
sequential `find()` then. A successful hook of $x$ under $y$ merges the two
sets at that instant, which is the effect of the sequential `unite()`; a
`unite()` that answers false read at that instant the same root from both
elements. A `sameSet()` that answers true read the root of $y$ equal to a
root of $x$ found before; since sets only merge, $x$ and $y$ are in one set
at the second read. One that answers false found the root $r_y \ne r_x$ of
$y$ and then saw the root $r_x$ of $x$ still a root (line 5 of its
pseudocode); since a root that is hooked never becomes a root again, $r_x$
was a root at the read that found $r_y$, and two distinct roots then
headed the trees of $x$ and of $y$, i.e., two distinct sets. If $r_x$ is no
longer a root, the loop starts again, after a successful hook of another
thread. Each hook uses the orders acquire
and release, and a thread that follows a parent thus sees the writes that
preceded the hook. $\square$

After the compression of all the elements, with no union running, `parent( x )`
is the label of the set of $x$, the least element; the parallel connected
components of [chapter 25](25-parallel.md#ch-25) use it in this way.

<span id="lem-24-10"></span>**Lemma 24.10.** *On one thread,
`ConcurrentUnionFind` performs $m \ge n$ operations on $n$ elements in
$O( m \log_{2 + m / n} n )$ steps.*

*Proof.* On one thread every compare-and-swap succeeds, since no other
thread changes a parent between the read and the swap. Then `find()` is the
find with path splitting, and `unite()` is two finds followed by a link of
one root under the other, chosen by the indices only, i.e., the linking
that [Tarjan and van Leeuwen 1984](Z-bibliography.md#ref-tarjan1984) call
naive (it ignores the sizes and the ranks); `sameSet()` is two finds, and
each operation thus makes at most two finds and one link. For path
splitting with naive linking, Tarjan and van Leeuwen prove that $m'$ finds
and at most $n - 1$ links on $n$ elements, $m' \ge n$, take
$O( m' \log_{1 + m' / n} n )$ steps. Here $m' \le 2 m$, and for $m \ge n$
we have $1 + m / n \ge 2$, whence $\log( 2 + m / n ) \le \log_2 3 \cdot
\log( 1 + m / n )$ and $\log_{1 + 2m / n} n \le \log_{1 + m / n} n \le
\log_2 3 \cdot \log_{2 + m / n} n$; the bound follows. $\square$

The linking by index has the advantage of canonical labels, at the price of a
somewhat weaker bound, logarithmic rather than nearly constant. We remark that
the randomized linking of [Jayanti and Tarjan
2021](Z-bibliography.md#ref-jayanti2021) hooks by a random order of the
elements instead of their indices. It bounds the expected work on $p$ threads
by $O( m ( \alpha( n , m / ( n p ) ) + \log( n p / m + 1 ) ) )$, but its labels
are not the least elements. Note also that the constructor is not concurrent
with the other operations (`size()` gives the constant $n$), and $n < 2^{31}$,
since the parents are words of 32 bits.

## 24.7 A cuckoo table under locks per region {#sec-24-7}

`ConcurrentCuckooTable` is the cuckoo hashing with buckets of 4 places and tags
of 8 bits of `BucketCuckooTable` ([chapter 7](07-dictionary.md#ch-7)), made
concurrent with one lock per *region* of buckets and, for keys and values that
the processor reads atomically, lookups that take no lock at all. A key of hash
$h$ has two buckets: $b_1$, given by the top bits of $h$, and

$$
b_2 = b_1 \oplus \left( \left\lfloor g( \tau ) / 2^{64 - r} \right\rfloor
\vee 1 \right) , \tag{24.3}
$$

where $\tau$ is the tag of $h$, $g$ a mixing of the tag (the partial-key cuckoo
hashing of [Fan, Andersen and Kaminsky 2013](Z-bibliography.md#ref-fan2013)),
and $R = 2^r$ the buckets of a region. Thus one can compute the other bucket of
a key from its bucket and its tag, and both lie in the same region. The $B$
buckets form $P = \min( 2048 , \max( 1 , B / 256 ) )$ regions of $R = B / P$
buckets each. We give a region one lock, i.e., a counter of versions (on a
separate line), odd while the lock is held (the lock striping of [Herlihy and
Shavit 2008, chapter 13](Z-bibliography.md#ref-herlihy2008), with a stripe per
region instead of a stripe of scattered buckets). A lock is taken by a
compare-and-swap from an even value after a spin on plain loads, with the pause
of the processor and, after 64 rounds, a yield to the system ([Figure
24.8](24-concurrent.md#fig-24-8)).

![Figure 24.8. A `ConcurrentCuckooTable` of 16 buckets in 4 regions of 4 buckets, each with the version $v$ of its lock (odd, as that of the region 1, while a writer holds it); the two buckets $b_1$ and $b_2$ of a key lie in its region, so that an operation on the key takes one lock.](../figures/concurrent-cuckoo.svg){#fig-24-8}

An operation on a key takes one lock, that of its region. The cuckoo path
of an insertion never leaves the region; it is searched in breadth, and its
keys are moved, under that lock only, with no state to check again. By
contrast, [Li et al. 2014](Z-bibliography.md#ref-li2014) search without
locks and lock two buckets per move. Only the doubling, `reserve()`, `clear()`,
`forEach()` and `consistent()` take more locks.

Its public members are

```cpp
// declarations of <ADS/concurrent/ConcurrentCuckooTable.h>
template< class K , class V , class H = DefaultHash< K > ,
          class Eq = std::equal_to< K > >
class ConcurrentCuckooTable
{
 public:
 explicit ConcurrentCuckooTable( std::size_t n = 0 , H h = H() ,
                                 Eq eq = Eq() );
 std::optional< V > find( const K & k ) const;
 bool contains( const K & k ) const;
 bool insert( const K & k , const V & v );
 bool insertOrAssign( const K & k , const V & v );
 template< class F >
 bool update( const K & k , F && f );
 bool erase( const K & k );
 std::size_t size( void ) const;
 bool empty( void ) const;
 std::size_t capacity( void ) const;
 std::size_t rehashes( void ) const;
 std::size_t stashed( void ) const;
 void reserve( std::size_t n );
 void clear( void );
 template< class F >
 void forEach( F && f );
 bool consistent( void ) const;
 static constexpr bool optimistic = refLockFree< K >() && refLockFree< V >();
 };
```

and several threads count words in it as follows, `update()` applying its
function to the value under the lock of the region:

```cpp
ADS::ConcurrentCuckooTable< std::uint64_t , int > C( 1 << 16 );
auto count = [ & ]( std::uint64_t w ) {
 if( ! C.update( w , []( int & c ) { ++c; } ) )
  if( ! C.insert( w , 1 ) )  // inserted meanwhile
   C.update( w , []( int & c ) { ++c; } );
 };
auto work = [ & ]() {
 for( int i = 0 ; i < 1000 ; ++i )
  count( i % 7 );
 };
std::thread a( work ) , b( work );
a.join();
b.join();  // C.find( 0 ) holds 286
```

<span id="alg-24-7"></span>**Algorithm 24.7.** The lookup and the insertion
of `ConcurrentCuckooTable`: the seqlock of [Boehm
2012](Z-bibliography.md#ref-boehm2012) on the partial-key cuckoo hashing of
[Fan et al. 2013](Z-bibliography.md#ref-fan2013), with the search in
breadth of [Li et al. 2014](Z-bibliography.md#ref-li2014); $v_R$ is the
version of the region $R$ and $n_R$ the number of its pairs.

--8<-- "generated/ConcurrentCuckooTable-find.pseudo.md"

--8<-- "generated/ConcurrentCuckooTable-insert.pseudo.md"

--8<-- "generated/ConcurrentCuckooTable-update.pseudo.md"

--8<-- "generated/ConcurrentCuckooTable-erase.pseudo.md"

We prove the table correct by an argument on the locks, one on the lookups
without locks and one on the doubling.

<span id="lem-24-11"></span>**Lemma 24.11.** *The locks of
`ConcurrentCuckooTable` cannot deadlock.*

*Proof.* An operation on a key holds one lock and waits for no other while
it holds it but the mutex of the stash, which is innermost: a thread takes
it holding no lock, the lock of one region or all the locks, and while it
holds it waits for no other lock, so that no cycle of waits goes through
it. The operations that take more than one lock take all those in
use in increasing order, from the stripe 0, and the doubling takes the
locks of the new regions in the same order, before the new table is seen.
Hence a thread that holds the lock $i$ and waits for the lock $j$ has
$i < j$, and a cycle of waits would give
$i_1 < i_2 < \cdots < i_k < i_1$, which is impossible. A thread migrates
parts of a doubling only while it waits for a lock and holds none. A part
takes no lock of a region, but only, for a pair that finds no place in the
new table (rarely), the spin lock of the list of such pairs, which is the
innermost one: a thread takes it holding no other lock, appends one pair
and releases it, and does not wait while it holds it, so that no cycle
of waits goes through it. Hence the thread that doubles, which waits for
the parts claimed, waits for no thread that waits for a lock of a region.
$\square$

Let the keys and the values be trivially copyable, and let
`std::atomic_ref` read and write them without locks (e.g., integers and
pointers; the constant `optimistic` of the class is then true). A lookup is
then a read under the version of the region, i.e., a *seqlock*. It reads
the table $T$ in use, then the even version $v$ of the region of its key in
$T$, then the table in use again, which must still be $T$ (a doubling
changes the table and then the versions), then the tags and the places of
the key, all with atomic loads that acquire, and then the version again. If the
version is still $v$ it returns what it read; otherwise it tries again,
and it takes the lock after 4 tries. A writer makes the version odd by its
compare-and-swap, stores with release, and makes the version even again by
a store with release.

<span id="lem-24-12"></span>**Lemma 24.12.** *A lookup without locks that
reads the same even version $v$ before and after its reads returns a state
of the region of its key, i.e., what a lookup under the lock would have
returned at the moment of its first read of the version.*

*Proof.* We suppose that the lookup read a value stored by a writer $w$ that
held the lock after the version $v$ was written. This writer stored it with
release, after its compare-and-swap of the version from an even value
$v' \ge v$ to $v' + 1$, and the lookup read it with acquire, before its
second load of the version. The store synchronizes with the load, so that
the compare-and-swap happens before the second load of the version, which
therefore reads $v' + 1$ or a later value, i.e., not $v$. [Boehm
2012](Z-bibliography.md#ref-boehm2012) writes the same order by a release
fence after the compare-and-swap and an acquire fence before the second
load, with relaxed accesses between them; we order the accesses themselves
(the sanitizer of threads does not model the fences, and on x86-64 the
accesses remain plain loads and stores). Hence, when
the second load reads $v$, every value read was stored before the release
that made the version $v$, by writers that had all released the lock, and
no writer held it in between; the reads see one state of the region. No
access is a data race, since all of them are atomic. $\square$

A lookup without locks thus costs no read-modify-write and no store to a shared
line. Furthermore, the tables replaced by a doubling are kept until the table
is destroyed, since a reader may still be on one; with $B_0 < \cdots < B_k$
buckets they total $\sum_{j < k} B_j < B_k$, less than the table in use. Other
keys and values (e.g., `std::string`) are read under the lock, and the tables
replaced are freed at once.

We now turn to the insertion, which puts the new key in a free place of its two
buckets if there is one. Otherwise it searches in breadth, from the two
buckets, a path of at most $L = 5$ moves that ends in a bucket with a free
place, and moves the keys of the path from its end, each into its other bucket,
which (24.3) computes from its tag only.

<span id="lem-24-13"></span>**Lemma 24.13.** *A search in breadth over
buckets of $b$ places that looks at $M$ places finds a path of at most*

$$
L = \left\lceil \log_b \left( \frac{M}{2} - \frac{M}{2 b} + 1 \right)
\right\rceil \tag{24.4}
$$

*moves when one exists among them, against the $M / 2$ moves of a search
in depth; for $M = 2000$ and $b = 4$, $L = 5$.*

*Proof.* We count the places of the two trees of the search, rooted at the
two buckets of the key, which have the depth 0. Each place of a bucket
names one other bucket, and the trees therefore have $2 b^l$ buckets, i.e.,
$2 b^{l+1}$ places, at the depth $l$. A path of at most $L$ moves moves the
keys of places at the depths 0 to $L - 1$, each to a bucket of the next
depth, and the places that a search for such a path looks at are therefore
$\sum_{l = 0}^{L - 1} 2 b^{l+1} = \sum_{l = 1}^{L} 2 b^l = 2 b ( b^L - 1 )
/ ( b - 1 )$, which is at least $M$ exactly when $b^L \ge M / 2 - M / ( 2
b ) + 1$, whence (24.4). For
$M = 2000$ and $b = 4$ the argument of the logarithm is 751, and
$\log_4 751 \approx 4.78$. A search in depth follows one path, which may be
as long as half the places it looks at ([Li et al.
2014](Z-bibliography.md#ref-li2014)). $\square$

The search stops at $L = 5$, or at 1024 buckets, all in the region, whose tags
form a block of $8 R$ bytes. We double the table when a region would pass the
load 0.98, or when no path is found. The thread that doubles it takes all the
locks in use, and those of the new regions too before the new table is seen;
then it checks that no other thread has doubled the table in the meantime, and
places each pair again in the new table, while no other thread changes the old
one. The first bucket of a key being the top bits of its hash, the pairs of the
old buckets $[ l , h )$ go to the new buckets $[ 2 l , 2 h )$, which hold whole
regions and receive no other pair. The old table is thus cut in parts of whole
regions, of at least 4096 buckets, and the threads that wait for a lock claim
parts (since 0.2.0; before, the thread that doubles placed every pair alone),
by a compare-and-swap of a counter that carries the number of the
doubling (so that a thread late on a doubling claims no part of the next), and
migrate them with the thread that doubles: each makes its part of the new table
empty, places its pairs there and counts the pairs of its new regions (the
cooperative migration of [Maier, Sanders and Dementiev
2019](Z-bibliography.md#ref-maier2019), here under the locks). The thread that
doubles waits for all the parts, and only then is the new table seen. With 2
buckets per key and 4 places per bucket, the cuckoo hashing of $n$ random keys
succeeds with high probability while $n / ( 4 B ) < 0.9803$, the threshold of
the 4-orientability of the random graphs ([Cain, Sanders and Wormald
2007](Z-bibliography.md#ref-cain2007)), here in each region. Now, a region of
$4 R$ places holds a binomial number of the $n$ keys, of mean $\mu = n / P$ and
standard deviation $\sqrt{ \mu ( 1 - 1 / P ) }$. This is a relative deviation
of about $1 / \sqrt{ 4 R \alpha }$ at the load $\alpha$ (3.3% for $R = 256$ and
$\alpha = 0.9$), and therefore the fullest region of a large table reaches 0.98
at a mean load of about 0.88 to 0.92. A restriction of the choices to a part of
the table (there, a page) is also studied by [Dietzfelbinger, Mitzenmacher and
Rink 2011](Z-bibliography.md#ref-dietzfelbinger2011). The cost of the doublings
is in [Lemma 24.14](24-concurrent.md#lem-24-14) below. A doubling that would
leave a table of at least 256 places less than 1/16 full is not made, since the
key that finds no place then shares both buckets with 8 others at every size
(e.g., by equal hashes). The key goes instead to a *stash* (since 0.2.0;
before, the insertion threw `std::length_error`) of [Kirsch et al.
2009](Z-bibliography.md#ref-kirsch2009), a vector of pairs under a separate
mutex, after the bit of overflow of its first bucket for its tag is set (see
below), as for the stash of `BucketCuckooTable` in
[§7.7](07-dictionary.md#sec-7-7). A pair enters the stash only under all the
locks, and leaves it or changes there under the lock of its region and the
mutex; a lookup reads the stash, under the mutex, only after its two buckets
and only while the stash is not empty, which it is with any but a degenerate
hash (a lookup without locks also only when that bit is set, and within its two
reads of the version). A doubling places the pairs of the stash again with the
others, and those that find no place, as those that the parts of a doubling
cannot place, go to the new stash. The table thus has at most $\max( P_0 , 512
, 32 n )$ places, $P_0$ those of the empty table and $n$ the most pairs that
its buckets have held, since it doubles only when it is fuller than $1 / 16$ or
smaller than 256 places.

Each bucket has 4 bits of *overflow*, in a separate vector of $B / 2$
bytes, i.e., $1 / 8$ of the tags. The bit $j$ of the bucket $b$ is set
when a key with $b$ as its first bucket, and with $j$ in the top 2 bits of
its tag, goes into its other bucket, by an insertion or by a move along a
cuckoo path, and it is cleared only by a doubling or by `clear()` (the
remap entries of the Horton tables of [Breslow et al.
2016](Z-bibliography.md#ref-breslow2016), here reduced to bits). Hence a
key in its other bucket has its bit set in its first one, and a lookup
reads the second bucket only when that bit is set: an absent key costs the
tags of one bucket and a bit from a vector that the cache keeps. The bits
set by keys removed since stay, and make the lookups read the second
bucket in vain until the next doubling.

A lookup without locks that reads, with acquire, the tags of the first
bucket $b_1$ of its key $k$ in the table $T$ (the read $R_1$), finds no
tag of $k$ there, then finds the bit of $b_1$ for $k$ clear (the read
$R_2$, with acquire), and then finds $T$ still in use (the read $R_3$),
returns that $k$ is absent without reading the version of the region. We
argue that no write that places $k$ in a table and happens before $R_1$
escapes it. The writers change $T$ only while it is in use, under the lock
of the region, and $k$ enters its second bucket either by an insertion,
which sets the bit before it stores the tag, or by a move from $b_1$, which
copies it, sets the bit, and then clears its tag in $b_1$ by a store with
release. If the store of a tag of $k$ in $b_1$ happens before $R_1$, then
$R_1$ reads it or a later store of that word, by the coherence of the
accesses to one object, and a later store drops the tag only by a removal
or by a move of $k$. If the bit is set by a write $W$ that happens before
$R_1$, either directly or through a move whose clearing of the tag $R_1$
reads (and therefore acquires), then $W$ happens before $R_2$, which is
sequenced after $R_1$, and $R_2$ reads $W$ or a later store; bits are
cleared only in a table not yet in use, or by `clear()`, which first
clears the tags and thus removes $k$. Finally, a write into a table that
replaces $T$ follows the publication of that table, which it acquires;
were it to happen before $R_1$, the publication would happen before $R_3$,
which would read it or a later table, instead of $T$. Hence the lookup can
be ordered at $R_1$, after every write of $k$ that happens before it. Only
the lookups that read places need the version.

A lookup fetches ahead, at once, the tags and the line of the places of the
first bucket, and the misses overlap (the 4 places of a bucket share a line of
cache when their size is a power of 2 up to 64 bytes); an insertion fetches the
tags of the second bucket too, where the key goes if the first is full. The
places of the second bucket are read only when its bit is set and a tag matches
there. Also, the tags and the places of a table of 2 MB or more lie on
transparent huge pages, and the random accesses then miss the TLB once per 2 MB
instead of once per 4 KB ([Navarro et al.
2002](Z-bibliography.md#ref-navarro2002)). With uniform keys two operations
contend for a lock with probability $1 / P$. Each region counts its pairs under
its lock, and `size()` is the sum of $P$ counters read without locks, exact
when no operation runs and otherwise an estimate.

<span id="lem-24-14"></span>**Lemma 24.14.** *The operations of
`ConcurrentCuckooTable` on a single key are linearizable, at an instant at
which they hold the lock of the region of the key in the table in use, or at
the second read of the version for a lookup without locks (at its read of the
tags of the first bucket for one that returns from there an absent key);
`forEach()` visits the pairs of one instant; and if each doubling to $2 B$
buckets follows at least $\epsilon B$ insertions since the previous doubling,
for a constant $\epsilon > 0$, the doublings cost $O( 1 / \epsilon )$ amortized
time per insertion.*

*Proof.* An operation that holds the lock of the region of its key in the
table in use is alone on the two buckets of the key, which lie in that
region by (24.3), and a doubling, which takes all the locks, cannot run
meanwhile; its effect is therefore that of the sequential operation at any
instant within its critical section. An operation that finds, after taking
the lock, that the table was replaced releases it and starts again on the
new table, and it has had no effect. A lookup without locks returns, by
[Lemma 24.12](24-concurrent.md#lem-24-12), the state of the region at its
first read of the version, which no writer changed before the second read;
any instant between the two reads is thus a point, and a lookup that
returns an absent key from the tags of the first bucket is right at their
read, as shown above. `forEach()` holds all
the locks while it visits, so that no operation takes effect meanwhile. A
doubling to $2 B$ buckets places again the at most $4 B$ pairs present, in
$O( B )$ time, which we charge to the at least $\epsilon B$ insertions
since the previous doubling, $O( 1 / \epsilon )$ each; every insertion is
charged by one doubling only. $\square$

We remark that the order of the instants is that of happens-before, and
not that of real time (since 0.2.0 the header says so). The tags, the bits
of overflow and the versions are read with acquire, and not with
sequential consistency: a lookup that follows an insertion by a
synchronization (a lock, a release read by an acquire, the join of a
thread) finds its pair, while one that follows it only in real time may,
in the model of C++, read the tags before the insertion and return the key
absent. The caches of x86-64 and of AArch64 are coherent, and a read there
returns the last store that reached them; the model of C++, however, does
not promise it, and the claim therefore states the weaker order.

The hypothesis of the last claim is not a property of the code but of the
keys: a doubling halves the load, to at most $0.49$, and with random hashes
the fullest region of a large table reaches $0.98$ only at a mean load of
about $0.88$ (see above), i.e., after about $0.39 \cdot 4 B$ insertions,
while keys that share both buckets make the doublings come with no
insertion, until the table is less than $1 / 16$ full and the keys go to
the stash.

Also, besides these operations, `contains( k )` is the
lookup that returns only whether $k$ is there, `insertOrAssign( k , v )`
is the insertion that, for a key found, assigns $v$ to its value before
the unlock, and `rehashes()` counts the doublings of the table.

## 24.8 Linear probing that grows {#sec-24-8}

`ConcurrentFlatTable` gives up what `ConcurrentCuckooTable` needs its versions
for: a word of its vector, once written, never changes nor moves within its
vector, since there are no removals and the keys are never displaced. It is
open addressing with linear probing on a vector of $2^l$ atomic words of 64
bits, i.e., the *folklore* table that [Maier, Sanders and Dementiev
2019](Z-bibliography.md#ref-maier2019) found the "fastest" to read among the
hash tables shared by threads. We make it grow while the threads work, and keep
its pairs where they are. It is meant as the CLOSED set of a parallel search.
Indeed, `findOrInsert( k , h , v )` takes a key with its hash of 64 bits,
computed once by the caller, and either finds the key or inserts it with the
value $v$; in both cases it returns the pair that the table holds. The threads
that reach the same state at once thus agree on one pair, and only one of them
is told that it inserted it.

We let a word be 0 when its place is free; it is written once, by a
compare-and-swap from 0, and it is never changed afterwards but by `update()`.
We distinguish the forms in which the pairs are kept, chosen by their types and
by the processor when compiling. (i) When the key and the value are trivially
copyable and fit in 8 bytes together (e.g., a key of 32 bits with a value of 32
bits, or a key of 64 bits with no value, i.e., a set), the word is the pair
itself (the constant `packed` of the class). Pairs whose key is made of zero
bytes, whose word could be 0, are kept apart in one atomic word. (ii) When they
do not fit together but each fits in 8 bytes, and the compare-and-swap of 16
bytes of Boost.Atomic is free of locks (`cmpxchg16b` on x86-64, the pairs of
registers of AArch64, as Boost finds them under the flags of the compiler), a
place is two words. The key and the value are then written together by that
instruction (`inlined`); without Boost, the pairs are in the form (iii). (iii)
Otherwise the word holds the index of a node, where the pair lies with its
hash, and 24 bits of the hash; a lookup follows the index only when those bits
match, which happens once in $2^{24}$ times for another key. Nodes never move,
and the pair returned is a reference to the node, valid as long as the table.
The member type `Ref` is what an operation returns of a pair, i.e., a copy of
the value in the forms (i) and (ii) and a reference to the node (of the type
`Entry`) in the form (iii). The nodes are cut from segments of $2^{12} , 2^{13}
, \ldots$ nodes, of which each thread reserves 64 at a time; an insertion thus
takes no lock, and calls the allocator once per 64 nodes at most.

Here the place of a key of hash $h$ is $\lfloor h / 2^{64 - l} \rfloor$, and
the key is looked for from there on, cyclically, up to its word or to a word 0.
A lookup reads the places of a line of 64 bytes at once (8 words, or 4 places
of two words in the form (ii)), from that of the key on. It loads their words,
marks those that are 0 and those that may hold the key, and compares only the
marked ones before the first 0. In the forms (i) and (ii), when the bytes of a
key say all of it and `Eq` is the equality of `std::equal_to`, a word holds the
key exactly when its bits of the key are those of the key. In the form (iii),
instead, a word is marked when its 24 bits of the hash match. The words are
thus their own metadata, compared a line at a time as the groups of tags of the
tables of Swiss and F14 kind, and a key there or a free place, which ends most
lookups within the first line, costs one miss and one branch. This is the line
that the phase-concurrent table of [Shun and Blelloch
2014](Z-bibliography.md#ref-shun2014) reads, with no second line of metadata
and no division by the size of the vector.

The pairs may lie in the words while a word cannot tell its key by its bits (an
`Eq` that compares the objects pointed to by the keys, or keys of floating
point, whose bytes differ for $0$ and $-0$). Each place then has besides a
*tag* of a byte, 0 or 7 bits of the hash of its key with the high bit set, as
the metadata of the tables of Swiss and F14 kind; hence `Eq` reads only the
keys of the tag of the key. Since two distinct keys whose hashes are
independent and uniform have the same 7 bits with probability $2^{-7}$, a
lookup of $k$ that reads the tags of $j$ places calls `Eq`, in expectation,

$$
\mathrm{E}[ \text{calls of } \mathtt{Eq} ] \le [ k \text{ is there} ] +
\frac{ j }{ 128 } \tag{24.5}
$$

times, where $j$ is the length of the probe of (24.6) below. Tags are kept
apart from the words, 8 to an atomic word. A lookup then reads the tags from
the place on, 8 at a time, and compares them all with the tag of the key in one
step. It reads only the words of the places whose tag matches, and stops at the
first tag 0, while the line of the words of the place is fetched ahead. A tag
is written, with release, after the word it tags, and always with the same
value, by the insertion that wrote the word or by any insertion that passes the
place while it looks for a place. The insertion takes effect when the tag of
its word is written ([Figure 24.9](24-concurrent.md#fig-24-9)), and at its
compare-and-swap when the places have no tags.

![Figure 24.9. The tags (upper row, 0 for a place free or not yet tagged) and the words (lower row) of a `ConcurrentFlatTable` of 12 places whose places have tags, before and after the insertion of a key $k$ whose place is 5: the insertion passes the places 5 to 7, which hold other keys, writes $k$ into the free place 8 by a compare-and-swap, and then its tag.](../figures/concurrent-flat.svg){#fig-24-9}

Its public members, but for the variants that take the hash already
computed (each operation on a key $k$ has one, with the hash $h$ as a
second argument), are

```cpp
// declarations of <ADS/concurrent/ConcurrentFlatTable.h>
template< class K , class V , class H = DefaultHash< K > ,
          class Eq = std::equal_to< K > , class C = ZeroingClear ,
          class P = NoObservers >
class ConcurrentFlatTable
{
 public:
 static constexpr bool packed =
   std::is_trivially_copyable_v< K > && std::is_trivially_copyable_v< V > &&
   plainKey() && ( sizeof( K ) + valueBytes() <= 8 );
 static constexpr bool inlined =
   ( ADS_FLAT_CAS16 != 0 ) && ! packed && std::is_trivially_copyable_v< K > &&
   std::is_trivially_copyable_v< V > && plainKey() && ( sizeof( K ) <= 8 ) &&
   ( sizeof( V ) <= 8 );
 struct Entry
 {
  const K key;
  V value;
  };
 using Ref = std::conditional_t< packed || inlined , V , Entry & >;
 using BulkInserted = mod::BulkInserted< K >;
 using modifications = mod::list< BulkInserted , mod::Cleared >;
 static constexpr bool told = Subject::template listened< BulkInserted >;
 explicit ConcurrentFlatTable( std::size_t n = 0 , H h = H() , Eq eq = Eq() );
 template< class... O >
  requires( sizeof...( O ) > 0 )
 ConcurrentFlatTable( std::size_t n , H h , Eq eq , O &... o );
 std::uint64_t hash( const K & k ) const;
 std::pair< Ref , bool > findOrInsert( const K & k , const V & v );
 bool insert( const K & k , const V & v );
 class Inserter;
 std::optional< V > find( const K & k ) const;
 std::optional< K > findKey( const K & k ) const;
 bool contains( const K & k ) const;
 void prefetch( std::uint64_t h ) const;
 template< class F >
 bool update( const K & k , F && f )
  requires( packed || inlined );
 std::size_t size( void ) const;
 bool empty( void ) const;
 std::size_t capacity( void ) const;
 std::size_t rehashes( void ) const;
 void reserve( std::size_t n );
 void clear( void );
 std::uint64_t epoch( void ) const;
 template< class F >
 void forEach( F && f ) const;
 bool consistent( void ) const;
 void endPhase( void );
 };
```

besides `findOrInsertKey( k , h )` of a `packed` set and `entry( k , h )`, the
node of a key of a table that is neither `packed` nor `inlined`. The lookup
`findKey( k )` returns a copy of the key that the table holds equal to $k$ by
`Eq`, or no key, and it inserts none. In a set of pointers to nodes compared by
the states they hold, a thread thus reads the pointer stored for a state equal
to that of its node, while the owner inserts, with no second copy of the
pointer in the value. It is the lookup of `find()`, with its progress and its
point of linearization, and it reads the key of a node as `find()` reads its
value.

<span id="alg-24-8"></span>**Algorithm 24.8.** The insertion and the
lookup of `ConcurrentFlatTable` (the folklore table of [Maier et al.
2019](Z-bibliography.md#ref-maier2019), with the growth below); $W$ is the
vector in use, $c_t$ the counter of the thread and $g$ the flag of the
growth.

--8<-- "generated/ConcurrentFlatTable-findOrInsert.pseudo.md"

--8<-- "generated/ConcurrentFlatTable-find.pseudo.md"

The lookups take no lock, write no word, and check no version, since a word
or a tag, once written, stays. We now show why they are
correct while insertions run.

<span id="lem-24-15"></span>**Lemma 24.15.** *Let the words and the tags of
a vector be written only from 0, once each, and only while the vector is in
use, and let an insertion write the tags of the places it passes before it
writes its own. Let a lookup of $k$ in the vector $T$ read the tag 0 at the
place $j$, after tags at the places from that of $k$ to $j - 1$ whose words
hold other keys, and then find $T$ still in use. Then no insertion of $k$
had taken effect when the lookup read the tag of $j$.*

*Proof.* We follow an insertion of $k$, which writes the first word 0 of the
sequence of places of $k$, and before its own tag the tags of all the places it
passed. We suppose that it had taken effect, i.e., written its tag, before the
lookup read the tag of $j$. The place $j$ comes before its word, or is its
word, and it would have had its tag then, since a tag is written once and
stays; but the lookup read 0 there. $\square$

A lookup that finds $k$ returns a pair that stays, and it is linearized at the
read of its word (of its tag, when the places have tags). One that finds the
vector replaced starts over on the new one, which happens once per growth.
Also, the lookups read with acquire. Hence the word of a tag read is read
whole, and so is the pair of a node, built before the compare-and-swap with
release that published its index; $p$ threads that only read therefore scale as
$p$ independent sequential tables (cf. [Table
24.1](24-concurrent.md#tab-24-1)). Note that an insertion that finds $k$ in a
word whose tag is still 0 writes the tag before it answers, and its answer thus
comes after the insertion of $k$ has taken effect. For the places without tags,
those of the pairs in nodes among them, the lemma holds with the words in place
of the tags, and an insertion takes effect at its compare-and-swap. Indeed, a
key inserted before the read of the free place $j$ lies at a place from that of
$k$ to $j$, all read as other keys or as free, in whatever order the loads of a
line are performed.

We let the table grow when its pairs pass half of its places. Insertions (and
`update()`) exclude a growth, and the growth excludes them, by a protocol of
Dekker over 64 counters on separate lines, as in the growth of [Maier et al.
2019](Z-bibliography.md#ref-maier2019) that synchronizes the threads. A thread
adds 1 to its counter and then reads the flag $g$ of the growth. The thread
that grows the table, instead, raises $g$ and then reads the counters (lines 3
and 4, and 19 and 20, of `findOrInsert()` in [Algorithm
24.8](24-concurrent.md#alg-24-8)).

<span id="lem-24-16"></span>**Lemma 24.16.** *Let a writer raise its
counter and then read the flag $g$, and the thread that grows the table
raise $g$ and then read the counters, all these accesses sequentially
consistent; and let a writer that reads $g$ raised lower its counter and
retry after the growth. Then no word of a vector is written once its copy
has begun.*

*Proof.* We place the four accesses in the single order $S$. If the read of $g$
by the writer follows the raise of $g$, the writer backs off. Otherwise the
read of $g$ precedes the raise, and hence the raise of the counter of the
writer precedes the read of the counters by the grower. Then the grower
sees the counter and waits for it to drop, i.e., for the writer to leave the
vector (the mutual exclusion of Dekker, which [Dijkstra
1965](Z-bibliography.md#ref-dijkstra1965) published). Thus the copy starts
only when no writer is inside the old vector, and no writer enters it until
the growth ends. $\square$

The grower allocates a vector twice as large. Meanwhile, the threads that come
to insert copy blocks of 4096 words of the old vector, claimed by a counter,
instead of waiting. Each word is placed at the first free place of its sequence
in the new vector, which no other thread reads yet, and the new vector is
published, with release, once all the blocks are copied. Meanwhile the lookups
never wait: they read the old vector, which no longer changes, until the new
one is in use. We let the counters of the threads also count the pairs, in
their upper 48 bits, and an insertion counts its pair in the same
read-modify-write by which it leaves. Their sum, which reads 64 lines, is taken
once per 1024 insertions of a counter (more often in a vector of less than
$2^{20}$ places). An insertion that reads more than 128 words also grows the
table, if it is at least one eighth full. A table less full than that, which
typically only keys of equal hash make so "crowded", is read on to its first
free place instead.

<span id="lem-24-17"></span>**Lemma 24.17.** *With the load $\alpha$ of the
table at most $1/2$ and random hashes, a lookup reads on average*

$$
\frac{1}{2} \left( 1 + \frac{1}{1 - \alpha} \right) \le 1.5
\quad \text{and} \quad
\frac{1}{2} \left( 1 + \frac{1}{( 1 - \alpha )^2} \right) \le 2.5
\tag{24.6}
$$

*places when it succeeds and when it fails, respectively. The growths that
the load triggers cost $O( 1 )$ amortized time per insertion, at most
$18 / 7$ copies of a word each, provided that the load stays below $9/16$.*

*Proof.* We recall that the two averages are those of linear probing with
random hashes ([Knuth 1998, §6.4](Z-bibliography.md#ref-knuth1998v3)),
increasing in $\alpha$, taken at $\alpha = 1/2$. A growth from $2^l$ places
copies the at most $( 9/16 ) 2^l$ words in use, each once. The previous growth
left a load of at most $( 9/16 ) / 2 = 9/32$ in the vector of $2^l$ places, and
a growth triggered by the load happens only when the pairs pass $2^l / 2$;
hence at least $( 1/2 - 9/32 ) 2^l = ( 7/32 ) 2^l$ insertions lie between the
two, and the copies are at most $( 9/16 ) / ( 7/32 ) = 18/7$ per insertion.
$\square$

We remark that the load may pass $1/2$ before a growth, since each of the 64
counters triggers the sum only once per period of $2^{\min( \max( l - 10 , 0 )
, 10 )}$ of its insertions. Between two sums the pairs grow by less than $64
\cdot 2^{l - 10} = 2^l / 16$, and hence $\alpha < 9/16$, as long as no
`Inserter` is open (see below); each open session may also hold up to $P - 1$
pairs not yet added, and with $s$ sessions open the bound becomes $\alpha <
1/2 + ( 64 + s ) / 1024$ (e.g., about $0.69$ for $s = 128$), beyond which only
a crowded probe grows the table before the sessions count. The load $9/16$ is
the proviso of [Lemma 24.17](24-concurrent.md#lem-24-17), at which the two
averages of (24.6) are below 1.65 and 3.12. A growth for a crowded insertion
(more than 128 words
read at a load of at least $1/8$) is outside the lemma: with random hashes it
is rare, and with keys of equal hash it may follow the previous growth with few
insertions. Most of the places of (24.6) lie on the line of 8 words of the
place, which a lookup reads at once, and a key that is there, or a free place,
typically costs one miss. The progress of the operations is that of [Lemma
24.18](24-concurrent.md#lem-24-18) below. Where the pairs are `inlined`, the
copy of a growth moves the two words of a place at once, and a lookup reads the
key with acquire and then the value from the same line. [Lemma
24.15](24-concurrent.md#lem-24-15) then holds unchanged for the key, since
`update()` changes the value by the same instruction and never the key; the
lookup reads a value written with that key, or a later one of `update()`. We
remark that `clear()`, `forEach()` and `consistent()` may not run with the
other operations. Also, `contains( k )` (or `contains( k , h )` with the hash
given) is the lookup that returns only whether $k$ is there, and `rehashes()`
counts the growths of the table. Vectors replaced are kept until the table is
destroyed, and with sizes that double they occupy less than the vector in use.
For a `packed` set (with no value), `findOrInsertKey()` returns the key that
the table holds, which is equal to $k$ by `Eq`, though not necessarily by its
bytes. In a set of pointers to objects compared as the objects, the threads
that insert at once pointers to equal objects therefore all get the pointer of
the one that inserted it; this is the intrusive set of the nodes of a parallel
search.

<span id="lem-24-18"></span>**Lemma 24.18.** *A lookup of
`ConcurrentFlatTable` never waits, and it ends after a number of its steps
bounded by the places of the vector times one plus the growths that
complete while it runs; an insertion waits only for a growth that runs, or
for the renewal of a group by another insertion.*

*Proof.* A lookup reads the vector in use and its words, never a lock or a
counter, and in one vector it reads at most all its places before it finds the
key or a free place (the vector is never full, since it grows at half of its
places). It starts over only when it finds the vector replaced, i.e., after a
growth completed; each start reads at most the places of the vector then in
use. An insertion that finds the flag $g$ raised helps the copy, whose blocks
it claims by a counter, and waits only for the blocks claimed by the other
threads and for the publication of the new vector. Outside a growth it runs the
probe of a lookup and one compare-and-swap per free place it tries, which fails
only when another insertion wrote that place, and it then reads on. With the
policy `EpochClear` described next, it may also wait for the store of the epoch
of a group that another insertion renews. $\square$

Each insertion above enters the critical section of [Lemma
24.16](24-concurrent.md#lem-24-16) and leaves it, i.e., it pays two
read-modify-writes of its counter besides its compare-and-swap. These
instructions wait for the stores of the thread to drain, and the misses of
consecutive insertions therefore overlap less. An `Inserter` (since 0.2.0) is
instead a session of insertions of one thread, which enters the critical
section once, when it is made, and leaves it once, when it is destroyed,
counting its pairs in the same read-modify-write:

```cpp
// declarations of <ADS/concurrent/ConcurrentFlatTable.h>
template< class K , class V , class H , class Eq , class C , class P >
class ConcurrentFlatTable< K , V , H , Eq , C , P >::Inserter
{
 public:
 explicit Inserter( ConcurrentFlatTable & t );
 ~Inserter();
 std::pair< Ref , bool > findOrInsert( const K & k , const V & v );
 bool insert( const K & k , const V & v );
 std::uint64_t pending( void ) const;
 };
```

Its insertions thus cost the probe and one compare-and-swap (and the write of
a tag, in a table with tags), as those of the
phase-concurrent table of [Shun and Blelloch
2014](Z-bibliography.md#ref-shun2014), while lookups, insertions and other
sessions run at once: if no growth is needed, $s$ insertions that place their
pairs pay

$$
3 s \quad \text{read-modify-writes one by one,} \qquad s + 2 + \Bigl\lfloor
\frac{ s }{ P } \Bigr\rfloor \quad \text{in a session,} \tag{24.7}
$$

where $P \le 1024$ is the period of the counters of the table, after which a
session adds its pairs to its counter. These counts are those of a table
without tags; in a table with tags (above, the pairs in the words while a word
cannot tell its key) the tag of a place is written by a `fetch_or` on the word
of 8 tags, and an insertion pays one read-modify-write more, plus one for each
place without its tag that its probe passes, i.e., at least $4 s$ and $2 s +
2 + \lfloor s / P \rfloor$. [Lemma
24.16](24-concurrent.md#lem-24-16) holds for a session, with the raise and the
lowering of its counter in place of those of an insertion. The pairs not yet
added are given by `pending()`, and when they pass half the places, or when a
probe is crowded, the session leaves, grows the table and enters again. Its
destructor grows the table if the pairs it adds pass half of it, and a growth
refused there for want of memory leaves the table as it is, to the next
insertion that counts. Since a growth waits for the sessions in course to
leave, a thread that holds a session holds no other session of the table, waits
for no other thread, and calls no other insertion of the table (nor `update()`
and `reserve()`) until it destroys it. A session is meant for a bounded batch
of insertions, e.g., a block of a parallel loop, which a growth started
elsewhere then waits for at most. With these provisos, the progress of [Lemma
24.18](24-concurrent.md#lem-24-18) holds, an insertion of a session waiting
only for a growth that it starts or helps (test
`engineered.concurrent-flat-table-inserter`).

The insertions are told to observers by phases (since 0.2.0), through the
policy `P` of [§1.13](01-introduction.md#sec-1-13), the sixth parameter,
`NoObservers` by default, with which the table and its sessions hold no
member for the
observers and run no code for them (a `static_assert` of the header checks
that the subject is empty, and the test checks that a session has the size of
its four fields alone). With another policy, and while someone listens, a
session keeps the keys that it inserts, and its destructor appends them to the
keys of the phase under a lock of the table, once per session; `insert()`,
`findOrInsert()` and `findOrInsertKey()` of the table append theirs one at a
time. Then `endPhase()`, called by one thread when no session is alive and no
insertion runs (e.g., after the parallel loop that inserts), sends the keys of
the phase as one `mod::BulkInserted`, each key once, since only one thread is
told that it inserted a key; `clear()` sends `mod::Cleared` and drops the keys
not yet sent. We tell no event per compare-and-swap, for two reasons. First,
the threads would then call the observers at once. Second, a key written by
a compare-and-swap may already have been read by another thread, which may
have acted on it, so that the insertion can be neither refused by `prepare()`
nor undone; hence `prepare()` is not called, and
an observer that throws leaves the keys inserted. The price of a phase with
observers is a lock per session and a copy of each key inserted, and the table
may be an inner block of another structure by the policy `Relay`, as any other
structure (test `engineered.concurrent-flat-table-observers`).

The case `hash` of the benchmark `parallel` measures the table, with and
without an `Inserter`, against `boost::concurrent_flat_map`, the tables of
oneTBB and the phase-concurrent table of ParlayLib (whose insertions and
lookups run in separate phases), on the operations of [Table
24.4](24-concurrent.md#tab-24-4) ([§B.7](B-benchmarks.md#sec-B-7)). By (24.7)
we expect the sessions to gain on the insertions as the threads grow, since the
read-modify-writes of the counters wait for the stores of their thread. The
lookups, which the sessions do not touch, should be within the noise.

<span id="tab-24-4"></span>**Table 24.4.** The time of each competitor divided
by that of `ConcurrentFlatTable` in the case `hash` of `parallel` (with an
`Inserter` on the insertions; above 1 when the table of ADS is faster). The
ratios are those at the largest number of threads and the largest size of the
campaign, as `bench/plots.py` writes them; the table is empty until the
campaign.

| Operation | `boost::concurrent_flat_map` | `tbb::concurrent_hash_map` | `tbb::concurrent_unordered_map` | `parlay::hashtable` |
|---|---|---|---|---|
| insert | | | | |
| insert grow | | | | |
| find | | | | |
| find absent | | | | |
| find-or-insert | | | | |
| mixed 90/10 | | | | |

`clear()` writes 0 to each place, in time linear in the capacity, which a table
cleared often and filled little in between (the restarts of an incremental
search) pays at each clear. With the policy `EpochClear< S >`, the fifth
template parameter (`ZeroingClear`, the default, leaves the table as above; the
concept `FlatClear` admits these two policies only), `clear()` takes $O( 1 +
c / 2^{|S|} )$ amortized time instead, for a capacity of $c$ places, i.e.,
$O( 1 )$ when $2^{|S|}$ is at least about $c$ (as with the default $S$ of 32
bits, but not, e.g., with `EpochClear< std::uint8_t >` on $2^{20}$ places).
Each group of 8 places has a stamp of the unsigned type
$S$ (32 bits by default, i.e., half a byte per place), and the group is in use
only if its stamp is the epoch of the table. `clear()` raises the epoch, and
all the groups thus fall out of use at once. A lookup reads the tags of a
group, or a word of a table without tags, only if the stamp of its group is the
epoch, and a group out of use is free, where the lookup stops. An insertion
that reaches a group out of use renews it first: it takes the group by a
compare-and-swap of its stamp to a mark, writes 0 to its words and tags, and
stores the epoch with release:

--8<-- "generated/ConcurrentFlatTable-renew.pseudo.md"

The other insertions that reach the group meanwhile wait for that store, a few
words long, while the lookups see the group free until then. This is correct,
since no insertion of the new epoch has taken effect in it. Once the stamp is
the epoch, the group is a group of a new vector, and [Lemma
24.15](24-concurrent.md#lem-24-15) holds for it unchanged. A renewal runs
within the critical section of its insertion, and hence by [Lemma
24.16](24-concurrent.md#lem-24-16) no growth runs with it; the copy of a growth
takes only the groups in use, into a vector whose groups all have the epoch.
The stamps of the old epochs are less than the epoch, and when the epoch would
reach the mark, the largest value of $S$, `clear()` writes 0 to all the vector
and starts again from the epoch 1. This happens once per $2^{|S|} - 2$ clears,
which gives the amortized bound above, and no stamp left from an old epoch can
then equal a new one. Of course, the
pairs of a table in nodes are then dropped with no destructor, their nodes
reused by the next epoch, and the policy therefore requires keys and values
trivially destructible; `epoch()` gives the epoch (test
`engineered.concurrent-flat-table-epochs`).

## 24.9 Relaxed priority queues {#sec-24-9}

We observe that a priority queue shared by $p$ threads under one lock
serializes them. A *relaxed* priority queue returns instead a pair that need
not be the least: the *rank* of a popped pair is 1 plus the number of the pairs
present with a smaller key, and its *rank error* the rank less 1, which is 0
for an exact queue. A search that takes its states from a relaxed OPEN expands
a few states that an exact one would not, and in exchange its threads do not
wait for one another. `MultiQueue` is the MultiQueue of [Rihani, Sanders and
Dementiev 2015](Z-bibliography.md#ref-rihani2015), with the stickiness and the
buffers of [Williams, Sanders and Dementiev
2021](Z-bibliography.md#ref-williams2021), on pairs $( k , x )$ of a key (an
integer or a real, the least first by `less`) and an item.

In it, the $n$ queues are sequential priority queues, each with a separate lock
and with the key of its minimum, $\mathit{top}_j$, kept apart in an atomic
word that the other threads read without the lock. A push puts the pair in
a random queue whose lock it takes at the first try, and draws another one
when the lock is held. A pop reads the minima of two distinct random
queues, locks the queue with the smaller one if it is free (draws two other
queues otherwise), and takes its minimum
([Figure 24.10](24-concurrent.md#fig-24-10)). With $n = 1$ the queue is
exact, a priority queue under one lock, which is typically used for testing
and for comparison.

<span id="lem-24-19"></span>**Lemma 24.19.** *Let there be $n = q p$ queues,
$q > 1$, used by $p$ threads, and let each draw of a queue be uniform and
independent of the locks held. Then a push takes a lock after fewer than
$q / ( q - 1 )$ draws in expectation (2 for $q = 2$, i.e., the $n = 2 p$
queues that the header suggests), and no thread waits for a lock.*

*Proof.* A thread that draws holds no lock, and each of the other $p - 1$
threads holds at most one; hence at most $p - 1$ of the $n$ queues are
held at each draw, and a draw finds a held lock with probability at most
$( p - 1 ) / ( q p ) < 1 / q$. The number of draws up to the first free
lock is thus dominated by a geometric variable of success probability
$1 - 1 / q$, whose mean is $q / ( q - 1 )$. A held lock is never waited
for: the thread draws again instead. $\square$

The independence of the draws from the locks is that of the generator of
each handle, which no other thread reads; a pop draws two queues per
round and takes a lock with at least the same probability, since it fails
only if the better queue is held.

![Figure 24.10. A `MultiQueue` of four queues, each with its minimum $\mathit{top}$, read without locks, and its deletion buffer $D$ (the least pair on the right); a pop that draws the queues 1 and 3 takes the key 4 from the better one, while the keys 2 and 3 are in the other queues: its rank error is 2.](../figures/concurrent-multiqueue.svg){#fig-24-10}

Its public members, and those of the handle of a thread, are

```cpp
// declarations of <ADS/concurrent/MultiQueue.h>
template< class K , class T , class Less = std::less< K > ,
          template< class , class > class H = MultiQueueHeap >
class MultiQueue
{
 public:
 struct Entry
 {
  K key;
  T item;
  };
 class Handle
 {
  public:
  void push( K k , T x );
  template< class It >
  void pushAll( It first , It last );
  template< class It >
  void pushAll( It first , It last , std::size_t & placed );
  std::optional< Entry > tryPop( void );
  };
 explicit MultiQueue( std::size_t n , unsigned s = 16 ,
                      std::uint64_t seed = 1 ,
                      Less less = Less() );
 Handle handle( void );
 std::size_t queues( void ) const;
 unsigned stickiness( void ) const;
 std::size_t size( void ) const;
 bool empty( void ) const;
 bool consistent( void ) const;
 };
```

where $s$ is the stickiness and `tryPop()` answers nothing only when the
queues it looked at were empty; the constant `decrease_key` of the class
declares, in the vocabulary of [§1.14](01-introduction.md#sec-1-14), that
a key is lowered lazily, by a new pair. Each thread takes a handle:

```cpp
ADS::MultiQueue< int , int > M( 8 );  // n = 8 queues
std::vector< std::thread > T;
for( int k = 0 ; k < 4 ; ++k )
 T.emplace_back( [ & , k ]() {
  auto h = M.handle();
  for( int i = 0 ; i < 100 ; ++i )
   h.push( 4 * i + k , i );
  while( auto e = h.tryPop() ) {
   }  // small keys first, roughly
  } );
for( auto & t : T )
 t.join();
```

<span id="alg-24-9"></span>**Algorithm 24.9.** The push and the pop of
`MultiQueue::Handle` ([Rihani et al. 2015](Z-bibliography.md#ref-rihani2015),
with the stickiness and the buffers of [Williams et al.
2021](Z-bibliography.md#ref-williams2021)); $D_j$ and $I_j$ are the buffers
of the queue $j$, $H_j$ its heap, and $b = 16$.

--8<-- "generated/MultiQueue-push.pseudo.md"

--8<-- "generated/MultiQueue-tryPop.pseudo.md"

We measure the quality of the pops by the expected rank error, for which
the sequential model of the MultiQueue has an exact analysis. In this model
the pairs are spread over the $n$ queues uniformly at random, and then
popped one at a time, each from the queue whose least key is the $j$-th of
the $n$ with a probability $\sigma_j$; we write $\sigma_{\le i} =
\sigma_1 + \cdots + \sigma_i$.

<span id="thm-24-1"></span>**Theorem 24.1.** *([Walzer and Williams
2025](Z-bibliography.md#ref-walzer2025).) If $\sigma_{\le i} > i / n$ for
$i < n$, the rank error of a pop converges in distribution as the pops go
on, and the mean of its limit is*

$$
E[ R ] = \sum_{i = 1}^{n - 1} \frac{\sigma_{\le i} ( 1 - \sigma_{\le i} )}
{\sigma_{\le i} - i / n} ; \tag{24.8}
$$

*for the better of two queues drawn with replacement,
$\sigma_{\le i} = 1 - ( 1 - i / n )^2$ and*

$$
E[ R ] = \sum_{i = 1}^{n - 1} \left( 2 - \frac{i}{n} \right)
\left( 1 - \frac{i}{n} \right) = \frac{5}{6} n - 1 + \frac{1}{6 n} ,
\tag{24.9}
$$

*and the maximum over $\mathrm{poly}( n )$ pops is $O( n \log n )$ with high
probability.*

We do not reproduce the proof, whose idea is about the queues ordered by
their least keys. Here the $i$ best queues hold a share $i / n$ of the pairs
that come next in the order of the keys, since the pairs were spread at
random, and a pop takes from them with the probability $\sigma_{\le i}$.
When $\sigma_{\le i} > i / n$ they are emptied faster than their share, and
the number of pairs that separate the $i$-th least key from the $( i + 1
)$-th is a geometric variable whose mean depends only on $\sigma_{\le i}$
and $i / n$. Walzer and Williams prove that the ranks of
the least keys of the queues converge to sums of such independent
variables, whence (24.8). With one draw, $\sigma_{\le i} = i / n$, the best
queues are emptied only as fast as they are filled, and the rank error
grows without bound. Two draws that fall on the same queue are such a draw.
Hence `MultiQueue` draws two distinct queues, for which
$\sigma_{\le i} = 1 - ( n - i ) ( n - i - 1 ) / ( n ( n - 1 ) )$ and
$\sigma_{\le i} - i / n = i ( n - i ) / ( n ( n - 1 ) )$, so that (24.8)
becomes

$$
E[ R ] = \sum_{i = 1}^{n - 1} \sigma_{\le i} \, \frac{n - i - 1}{i} ,
\tag{24.10}
$$

somewhat less than (24.9) ([Table 24.5](24-concurrent.md#tab-24-5)).

<span id="tab-24-5"></span>**Table 24.5.** The expected rank error of the
limit of the sequential model, for two queues drawn with replacement, by
(24.9), and for two distinct queues, by (24.10).

| $n$ | with replacement (24.9) | distinct (24.10) |
|---|---|---|
| 8 | 5.69 | 4.63 |
| 32 | 25.67 | 24.53 |

The earlier bounds of [Alistarh et al.
2017](Z-bibliography.md#ref-alistarh2017), $O( n )$ for the mean and $O( n \log
n )$ for the maximum, hold for pushes and pops mixed as well, but for a
comparison and a pop done atomically. As [Williams et al.
2021](Z-bibliography.md#ref-williams2021) do, `MultiQueue` reads the least keys
of the two queues without their locks, possibly stale. In a run of many threads
its rank errors are therefore measured rather than bounded, and the test
`engineered_queues.multi-queue-rank` compares the measured mean with (24.10) on
one thread.

We reproduce the measure of the rank errors of [Rihani, Sanders and Dementiev
2015](Z-bibliography.md#ref-rihani2015), whose quartiles are in Table 1 of the
full version of their paper (arXiv:1411.1209). Let the pop $x_t$ return the key
$k_t$, and let $S_t$ be the set of the keys present just before it. Its rank
error is

$$
R_t = \lvert \{ y \in S_t : y < k_t \} \rvert , \tag{24.11}
$$

i.e., 0 for an exact pop. `bench/rankerror.cpp` fills $n = c p$ queues with
$10^6$ pairs whose keys are uniform in $\{ 0 , \ldots , 10^8 \}$, each pushed
to a queue drawn uniformly at random, and then alternates a push of such a key
and a pop. The paper says that the queues are filled with $10^6$ elements, but
not how the elements are spread over them; a fill by its own inserts, each to a
random queue, is the spread above. We run three kinds of queues on one thread:
the `MultiQueue` of ADS with no stickiness ($s = 1$), which pops from the
better of two distinct queues, and a sequential model of $n$ exact queues that
pops from the better of two distinct queues or of two independent draws (the
draws of the paper). We count either $10^7$ operations, i.e., $5 \cdot 10^6$
pops ("ops"), or as many operations as give $10^7$ pops ("pops"), since the
paper speaks of 10 million operations in its text and of 10 million pops in its
appendix. An order-statistic `BTreeMap` ([§8.11.3](08-tree.md#sec-8-11-3))
keeps the pairs present and gives $R_t$ by its `rank()`. A quantile $q$ of the
$d$ errors is the error of place $\lfloor q ( d - 1 ) \rfloor$ of their sorted
sequence. The job `rank-error` of the CI runs all the combinations at these
sizes, since the counts do not depend on the machine, and keeps their table as
an artifact ([Table 24.6](24-concurrent.md#tab-24-6)).

<span id="tab-24-6"></span>**Table 24.6.** The quartiles of the rank errors
(24.11) of the sequential simulation above (seed 1), for $c = 2$ and $c = 4$
queues per thread and $p = 56$ and $p = 256$, over $10^7$ operations ("ops")
or $10^7$ pops ("pops"), for the `MultiQueue` of ADS and for the sequential
model with distinct or independent draws, with their mean, after those of
Table 1 of [Rihani, Sanders and Dementiev
2015](Z-bibliography.md#ref-rihani2015), which gives no mean.

| $c$ | $p$ | count | draws | 0% | 25% | 50% | 75% | 100% | mean |
|--:|--:|---|---|--:|--:|--:|--:|--:|--:|
| 2 | 56 |  | paper | 0 | 17 | 46 | 111 | 1522 |  |
| 2 | 56 | ops | ADS, distinct | 0 | 17 | 47 | 120 | 1135 | 88.1 |
| 2 | 56 | ops | model, distinct | 0 | 17 | 47 | 120 | 1082 | 88.2 |
| 2 | 56 | ops | model, independent | 0 | 17 | 47 | 121 | 1335 | 89.4 |
| 2 | 56 | pops | ADS, distinct | 0 | 17 | 45 | 110 | 1216 | 86.7 |
| 2 | 56 | pops | model, distinct | 0 | 17 | 45 | 110 | 1174 | 86.8 |
| 2 | 56 | pops | model, independent | 0 | 17 | 46 | 111 | 1857 | 88.1 |
| 4 | 56 |  | paper | 0 | 34 | 92 | 223 | 3035 |  |
| 4 | 56 | ops | ADS, distinct | 0 | 34 | 95 | 242 | 2311 | 178.2 |
| 4 | 56 | ops | model, distinct | 0 | 34 | 95 | 243 | 2341 | 178.5 |
| 4 | 56 | ops | model, independent | 0 | 34 | 95 | 244 | 2669 | 179.9 |
| 4 | 56 | pops | ADS, distinct | 0 | 34 | 92 | 222 | 2416 | 175.0 |
| 4 | 56 | pops | model, distinct | 0 | 34 | 92 | 222 | 2341 | 175.6 |
| 4 | 56 | pops | model, independent | 0 | 34 | 93 | 224 | 2669 | 177.0 |
| 2 | 256 |  | paper | 0 | 79 | 213 | 513 | 7043 |  |
| 2 | 256 | ops | ADS, distinct | 0 | 79 | 218 | 555 | 4792 | 408.9 |
| 2 | 256 | ops | model, distinct | 0 | 80 | 219 | 557 | 5175 | 409.9 |
| 2 | 256 | ops | model, independent | 0 | 80 | 219 | 559 | 6054 | 411.4 |
| 2 | 256 | pops | ADS, distinct | 0 | 79 | 213 | 511 | 5540 | 403.4 |
| 2 | 256 | pops | model, distinct | 0 | 79 | 213 | 512 | 5803 | 404.0 |
| 2 | 256 | pops | model, independent | 0 | 79 | 213 | 513 | 7320 | 404.5 |
| 4 | 256 |  | paper | 0 | 158 | 427 | 1028 | 15224 |  |
| 4 | 256 | ops | ADS, distinct | 0 | 160 | 439 | 1119 | 10833 | 821.5 |
| 4 | 256 | ops | model, distinct | 0 | 160 | 438 | 1119 | 10890 | 823.2 |
| 4 | 256 | ops | model, independent | 0 | 160 | 439 | 1123 | 11315 | 827.0 |
| 4 | 256 | pops | ADS, distinct | 0 | 159 | 427 | 1027 | 11456 | 809.8 |
| 4 | 256 | pops | model, distinct | 0 | 158 | 426 | 1027 | 11403 | 810.1 |
| 4 | 256 | pops | model, independent | 0 | 158 | 427 | 1028 | 12670 | 811.0 |

The three kinds of queues give the same quartiles to within a unit or two for
each count, and the `MultiQueue` of ADS those of the model with distinct draws;
hence the choice of the draws changes the bulk of the distribution very little.
The count does change it. Over $10^7$ pops the median and the third quartile
are those of the paper to within one unit (or 1%), whereas over $5 \cdot 10^6$
pops the third quartile is 8% to 9% above them; this suggests that Table 1
counts $10^7$ pops, and that the errors of a run are somewhat smaller in its
second half than in its first. The largest error depends on the draws:
independent draws, two of which fall on one queue with probability $1 / n$ and
then pop from a random queue (cf. [Theorem 24.1](24-concurrent.md#thm-24-1)),
give larger ones than distinct draws, and with $10^7$ pops the model with
independent draws comes within 4% to 22% of the maxima of the paper (a maximum
over one run, and hence a noisy figure). Finally, the means of the distinct
draws agree with the limit (24.10) of the sequential model (e.g., 88.1 against
91.2 for $n = 112$, and 408.9 against 424.5 for $n = 512$), as the test of the
mean on one thread checks.

We adopt two devices of [Williams et al.
2021](Z-bibliography.md#ref-williams2021), which save most of the misses of the
cache. A thread keeps the two queues it drew for $s$ operations (the
*stickiness*), and their lines stay in its cache; it draws two others after $s$
operations or when a lock is held. A push goes to one of the two at random, a
pop to the better one. Also, each queue is an 8-ary heap behind two buffers of
16 pairs. We keep the deletion buffer $D$ sorted by decreasing keys; it holds
the least pairs of the queue, and a pop takes its pair from its end without
moving the others. The insertion buffer $I$ is unsorted; a push fills it, and
it goes into the heap only when it is full or when $D$ runs out.

<span id="lem-24-20"></span>**Lemma 24.20.** *In each queue, let $D$ be empty
only if the queue is, and let no pair of $I$ or of the heap $H$ be less than a
pair of $D$. Then the least pair of $D$ is the least of the queue, and the push
and the pop of [Algorithm 24.9](24-concurrent.md#alg-24-9) keep both
properties, at a cost of $O( \log m )$ amortized time per operation on a queue
of $m$ pairs.*

*Proof.* We note that the first statement is the second property. A push of a
pair not greater than the greatest of $D$ puts it into $D$. Then the greatest
of a full $D$ moves into $I$ (with $I$ into $H$ when $I$ is full), and it is
not less than the rest of $D$. A greater pair goes into $I$, or into $D$ when
$I$ and $H$ are empty, and the pairs of a full $I$ go into $H$; neither move
changes the two properties. A pop takes the least of $D$ and, if $D$ becomes
empty, moves $I$ into $H$ and the least $\min( 16 , |H| )$ pairs of $H$ into
$D$, which are not greater than the rest of $H$; $D$ is then empty only if $H$
is. As to the cost, a push or a pop changes $D$ or $I$ in $O( b )$ time, $b =
16$; a full $I$ goes into $H$ by $b$ pushes, in $O( b \log m )$ time, at most
once per $b$ pairs put into $I$, and $D$ is refilled by at most $b$ pops of
$H$, in $O( b \log m )$ time, at most once per $b$ pairs taken from $D$, but
for the refills of fewer than $b$ pairs, which happen only when $H$ empties and
cost $O( |H| \log m )$, charged to the pairs that entered $H$. $\square$

Each queue is therefore exact, the relaxation is only in the choice of the
queue, and [Theorem 24.1](24-concurrent.md#thm-24-1) applies unchanged. Its
heap is touched by batches of 16 pairs, and the lines of $D$ and $I$ usually
stay in the cache of the thread. The lemma asks of $H$ only an exact queue, and
`MultiQueue` takes it as its template parameter `H`, given the type of the
pairs and their order, by default `MultiQueueHeap`, the 8-ary heap: with the
keys of `packFG()`, the pairs $( f , g )$ of a best-first search with integer
costs, $H$ can be the bucket queue of `BucketHeap` (cf.
[§9.9](09-priority.md#sec-9-9)), whose pushes and pops take $O( 1 )$ amortized
time with bounded keys, so that the cost of an operation no longer grows with
$m$ (test `engineered_queues.multi-queue-buckets`). The Multi Bucket Queue of
[Zhang, Posluns and Jeffrey 2024](Z-bibliography.md#ref-zhang2024) shares the
buckets among the threads, each bucket a separate MultiQueue; here each queue
keeps its buckets under its lock, and the choice of the queue is the one of
[Theorem 24.1](24-concurrent.md#thm-24-1). We know of no theory of the
stickiness yet: the measures of [Williams et al.
2021](Z-bibliography.md#ref-williams2021) show rank errors that grow about
linearly in $s$, which is why $s$ is a parameter of the constructor (16 by
default, given by `stickiness()`); the bounds above are those of $s = 1$.
Furthermore, `pushAll()` puts a range of pairs into one queue under one lock. A
thread that makes several pairs at once (e.g., the successors of a node) thus
takes one lock instead of one per pair, at the price of a relaxation like that
of a stickiness of the number of the pairs; its overload with `placed`
(since 0.2.0) tells how many pairs it put also when the copy of a pair
throws, so that a pool that counts its pairs counts those in the queue. A pop
that finds both queues empty scans all the queues, each under its lock, which
it waits for when held (spinning, then yielding), at a cost of $O( n )$ locks
and reads besides the pop of the queue where it finds a pair. When no push
runs at the same time,
a scan that finds no pair proves the structure empty, which a parallel search
needs in order to stop. Its locks are test-and-test-and-set on a byte, taken by
an exchange after a plain read; a pop holds one lock, a push one, and the scan
one at a time, so that no deadlock is possible. Each operation of a single
queue is linearizable at its lock, while the structure as a whole is relaxed,
i.e., it is not a linearizable priority queue but for $n = 1$. The greatest key
under `less` (the infinity of a real) stands for an empty queue in the atomic
minima, and a pair with that key is popped only by the scan.

## 24.10 Waiting until a condition holds {#sec-24-10}

A thread that waits for an item could look at the structure again and again,
which wastes a core, or sleep for fixed lengths, which delays the item. The
*event count* of [Reed and Kanodia 1979](Z-bibliography.md#ref-reed1979) lets
it sleep until another thread signals that the condition may have become true,
with no lock and with nearly no cost for the signal when nobody sleeps.
`EventCount` holds an epoch $e$ and the number $w$ of the waiters, the two
halves of one word of 64 bits (on a separate line). It also holds a copy $E$ of
the epoch of 32 bits, the size of a futex, on which the waiters sleep. A waiter
announces itself and reads the epoch in one read-modify-write (`prepareWait()`,
which adds 1 to $w$ and returns $e$, of the member type `Key`), and looks at
the condition once more. If the condition is still false, it sleeps while $E =
e$ (`commitWait( e )`, by `std::atomic::wait`); otherwise it withdraws
(`cancelWait( e )`). A notifier makes the condition true, and then `notify()`
reads the word after a fence. Only if there are waiters does it advance the
epoch and set $w$ to 0, in one compare-and-swap, and wake them ([Figure
24.11](24-concurrent.md#fig-24-11)). Later notifications, while the woken
threads are still on their way, find no thread to wake and cost no system call.

![Figure 24.11. The word of the epoch $e$ and of the waiters $w$ of an `EventCount`, and the copy $E$ of the epoch, after `prepareWait()` of a waiter, which then sleeps while $E = 5$, and after `notify()`, which advances the epoch, withdraws the waiter and wakes it.](../figures/concurrent-eventcount.svg){#fig-24-11}

Its public members are

```cpp
// declarations of <ADS/concurrent/EventCount.h>
class EventCount
{
 public:
 using Key = std::uint32_t;
 Key prepareWait( void ) noexcept;
 void cancelWait( Key k ) noexcept;
 void commitWait( Key k ) noexcept;
 bool commitWaitFor( Key k ,
                     std::chrono::steady_clock::time_point deadline ) noexcept;
 void notify( void ) noexcept;
 template< class P >
 void await( P && p , std::int64_t spin = 20000 );
 std::uint32_t waiters( void ) const noexcept;
 };
```

where `commitWaitFor( k , d )` (since 0.2.0) sleeps as `commitWait( k )`
but returns false when the clock reaches the deadline $d$, leaving the
waiter announced, which the caller withdraws by `cancelWait( k )`; since
`std::atomic::wait()` has no timeout, it sleeps by steps of the thread of
at most 1 ms, so that a notification is seen within 1 ms of it. A thread
waits for a flag that another one raises as follows:

```cpp
ADS::EventCount E;
std::atomic< bool > ready{ false };
std::thread w( [ & ]() {
 E.await( [ & ]() { return( ready.load() ); } );  // spins, then sleeps
 } );
ready.store( true );  // the condition first,
E.notify();           // then the notification
w.join();
```

<span id="alg-24-10"></span>**Algorithm 24.10.** The operations of
`EventCount` (after [Reed and Kanodia 1979](Z-bibliography.md#ref-reed1979));
$( e , w )$ is the word of the epoch and of the waiters, and $E$ the copy
of the epoch.

--8<-- "generated/EventCount-prepareWait.pseudo.md"

--8<-- "generated/EventCount-cancelWait.pseudo.md"

--8<-- "generated/EventCount-commitWait.pseudo.md"

--8<-- "generated/EventCount-commitWaitFor.pseudo.md"

--8<-- "generated/EventCount-notify.pseudo.md"

--8<-- "generated/EventCount-await.pseudo.md"

The notifier and the waiter each run a full fence of the standard. When no
thread waits, a notification thus costs the fence and the read of a line
that stays shared. With `ADS_EVENTCOUNT_RMW` defined, the notifier reads
the waiters by a read-modify-write that adds 0 instead, and neither side
runs a fence: the read-modify-write reads the last value in the order of the
modifications of the word, so that it either sees the waiter or is seen by
it through the release sequence; this is also the form that the sanitizer
of threads checks, since it does not model the fences, and the one that
the header takes when the build defines `ADS_SANITIZE_THREAD`, as CMake
and the makefile do when the options of the compiler turn the sanitizer
on. Which of the two
costs less depends on the processor (a full fence against a line taken
exclusive at each notification), and we leave the choice of the default to
the campaign of [Appendix B](B-benchmarks.md#app-B). It is worth noting that
the asymmetric fences of the system (`membarrier( 2 )` on Linux, [Ladan-Mozes,
Lee and Vyukov 2011](Z-bibliography.md#ref-ladanmozes2011)), which would let
the notifier run only a fence of the compiler, have no portable form.

<span id="lem-24-21"></span>**Lemma 24.21.** *Let the read-modify-write of
the waiter be followed by a full fence, and the write that makes the
condition true be followed by a full fence before the notifier reads the
waiters. Then a waiter does not sleep through a notification of a
condition that is true.*

*Proof.* We place the two fences in $S$. If that of the notifier comes first,
the waiter, which looks at the condition after its fence, sees it true and does
not sleep. If that of the waiter comes first, the notifier reads its
announcement, $w \ge 1$, and advances the epoch by a release on the same word;
then either the waiter has not yet compared $E$ with $e$, and finds it changed,
or it sleeps on $E = e$ and is woken by the notification that follows the
change. A "spurious" wake-up only makes the waiter look again. $\square$

We need one more detail to keep the lemma true with several notifiers. Two
notifiers that advanced the epoch of the word to $e - 1$ and to $e$ may reach
$E$ in the other order. A store of $e - 1$ after $e$ would then put back the
epoch of a waiter that the second notifier withdrew, and that waiter would
sleep with the condition true and no thread to wake it. Hence the copy is only
raised, by a compare-and-swap with release that compares the epochs modulo
$2^{32}$: the epoch $e$ is ahead of the copy $E$ when $0 < ( e - E ) \bmod
2^{32} < 2^{31}$. For the same reason, `commitWait( e )` sleeps until $E$
has passed $e$, not until $E$ differs from $e$ (since 0.2.0): a waiter
whose announcement reached the word after an advance not yet copied into
$E$ reads $E < e$, and the wait that returned when $E \ne e$ returned at
once, so that the waiter looked again with its announcement still in $w$,
and a later `prepareWait()` of the same thread added a second one, i.e.,
$w$ counted more waiters than the threads that wait. The harness
`test/genmc/eventcount.c` checks the loop with the model checker GenMC
of [Kokologiannakis and Vafeiadis
2021](Z-bibliography.md#ref-kokologiannakis2021) under the models RC11 and
IMM, for 2 waiters and 2 notifiers over 3 rounds: no waiter sleeps for
ever, and $w$ never exceeds the waiting threads; without the fence after
the announcement, or with the old wait, GenMC finds the violation. Under
the sanitizer of threads, which does not model the fences, the notifier
reads the word by a read-modify-write instead, which reads the last value
in the order of its modifications.

Finally, `await( p )` packs the loop of [Algorithm
24.10](24-concurrent.md#alg-24-10). It returns when `p()` is true, $p$ being
called by the waiting thread only (which may thus take the item in $p$). It
first looks again and again for 20 $\mu$s (the parameter `spin`, in
nanoseconds), with a pause of the processor between the looks and a read of the
clock every 64 looks; then it waits by `prepareWait()`, `cancelWait()` and
`commitWait()` as above. Also, `waiters()` gives the number $w$ of the waiters
announced, a relaxed read. An item that comes within that time costs no sleep
and no wake-up, each of which takes about the time of a system call and of a
switch of threads. We use it in the queues of
[§24.3](24-concurrent.md#sec-24-3) and [§24.4](24-concurrent.md#sec-24-4) for
their operations that sleep (`waitPop()`, `waitTake()`).

Spinning is not "free" either, since the loads and the failed compare-and-swaps
of the threads that spin on one line keep moving it between their caches.
`Backoff` is the exponential backoff of [Anderson
1990](Z-bibliography.md#ref-anderson1990) (see also [Mellor-Crummey and Scott
1991](Z-bibliography.md#ref-mellorcrummey1991)). Its call $k$ from the last
`reset()` runs $2^k$ pauses of the processor (`pause` on x86, `yield` on
AArch64) while $k \le S$, and from then on it yields the processor to the
system. Note that `spinning()` is true when the next call still spins; a waiter
can then move on to sleep, e.g., on an `EventCount`, once it yields. With $S =
6$ (the default; the constructor requires $0 \le S \le 16$) the spinning lasts
$2^7 - 1 = 127$ pauses, a few microseconds, and `step()` gives the number $k$
of the calls since the last `reset()` (up to $S + 1$).

Its public members are

```cpp
// declarations of <ADS/concurrent/Backoff.h>
class Backoff
{
 public:
 explicit Backoff( int S = 6 );
 void pause( void ) noexcept;
 void reset( void ) noexcept;
 bool spinning( void ) const noexcept;
 int step( void ) const noexcept;
 };
```

--8<-- "generated/Backoff-pause.pseudo.md"

<span id="lem-24-22"></span>**Lemma 24.22.** *A thread that looks at a
condition before each call of `pause()` and once after the last one, from
a `reset()`, makes its look $j \ge 1$ after $2^{j - 1} - 1$ pauses, for
$j \le S + 2$; hence a condition that becomes true after
$0 < t \le 2^{S + 1} - 1$ pauses is seen after fewer than $2 t + 1$ pauses,
with $O( \log t )$ looks.*

*Proof.* The look $j$ follows the calls $0 , \ldots , j - 2$, which run
$1 + 2 + \cdots + 2^{j - 2} = 2^{j - 1} - 1$ pauses while $j - 2 \le S$.
If the condition becomes true after $t > 0$ pauses, the look 1, after no
pause, sees it false; let the last look that sees it false be the look
$j$, after $T = 2^{j - 1} - 1 < t$ pauses. Since
$t \le 2^{S + 1} - 1$, we have $j \le S + 1$, and the next look comes
after $2^j - 1 = 2 T + 1 < 2 t + 1$ pauses; the looks are $j + 1 \le
\log_2 ( t + 1 ) + 2$, i.e., $O( \log t )$. $\square$

The looks of $p$ threads at one line thus thin out geometrically, while the
delay added to a wait is less than the wait (plus one pause), and a
wait longer than $2^{S + 1}$ pauses gives the processor back to the system.
The test `engineered_search.backoff-threads` checks the steps and four
threads that wait with it for a flag.

The same backoff makes the waits of `SpinBarrier< F >` (since 0.2.0), the
barrier of $n$ threads by the sense reversal of [Mellor-Crummey and Scott
1991](Z-bibliography.md#ref-mellorcrummey1991): `arriveAndWait()` reads the
generation $g$ of the barrier and adds one to a counter of the arrivals; the
arrival that brings it to $n$ runs the completion $f$, sets the counter to 0
and stores $g + 1$ with release, while the others back off until they read a
new generation with acquire. Hence what a thread wrote before its arrival, and
what $f$ wrote, is seen by every thread once it returns, and $f$ runs once per
phase, before any thread of the phase returns (e.g., the next threshold of an
iterative deepening, computed once from what the threads found), as with
`std::barrier`, whose waiters may instead sleep in the system. The counter and
the generation lie on lines of their own, and the barrier serves the next phase
at once, since a thread reads the generation before it arrives (test
`engineered_runtime.spin-barrier`). It suits phases that are short and threads
that are no more than the processors, since each waiter keeps one busy for the
$2^{S + 1} - 1$ pauses of its backoff before it yields.

```cpp
// declarations of <ADS/concurrent/SpinBarrier.h>
template< class F = NoCompletion >
class SpinBarrier
{
 public:
 explicit SpinBarrier( std::size_t n , F f = F() );
 void arriveAndWait( void );
 std::size_t threads( void ) const;
 std::uint64_t phases( void ) const;
 };
```

## 24.11 Priority queues that are stolen {#sec-24-11}

A best-first search on $p$ workers (e.g., a branch-and-bound by bounds, or an
A* search) may keep its OPEN in one queue shared by all, exact under a lock or
relaxed as the MultiQueue of [§24.9](24-concurrent.md#sec-24-9). Alternatively,
it may keep a queue per worker, from which the idle workers steal. We adopt the
second choice, which keeps the order of each worker exact. A search needs this
when it counts the nodes of each worker against a limit, or when it wants the
same run from the same steals. It loses the global order, however, and a worker
may expand a node worse than the best of another worker; the steals (hopefully)
keep this loss "small" when they move "good" nodes. `StealablePriorityQueue` is
such a queue, and `StealingFrontier` holds $p$ of them with the detection of
the end of the search. Its design has to settle how many pairs a thief takes,
which ones, and at what price for the owner.

As to how many, a thief takes half of the pairs, as in the queues of [Hendler
and Shavit 2002](Z-bibliography.md#ref-hendler2002) and in the priority queues
stolen by [Wimmer et al. 2014](Z-bibliography.md#ref-wimmer2014). A steal of
one pair usually sends the thief back at once, while a steal of half spreads
the pairs made by one worker over $p$ workers in about $\log_2 p$ rounds of
steals. The Stealing Multi-Queue of [Postnikova et al.
2022](Z-bibliography.md#ref-postnikova2022) steals instead a batch of a few of
the best tasks. Its owner sets them apart in a buffer and skips them in the
meantime, and its order is thus relaxed by that buffer.

As to which ones, the "better" half sends the victim, which made those pairs,
to "worse" ones, and the next steal brings the good pairs back the other way.
In turn, the worse half gives the thief the pairs that a best-first search
expands last, and that a bound improved in the meantime is likely to prune. An
"interleaved" half, instead, gives each worker a share of the best pairs as of
the others. This is the reason behind several balancing rules of the parallel
branch-and-bound. That of [Tschöke, Lüling and Monien
1995](Z-bibliography.md#ref-tschoke1995) is best when each of the $p$
processors holds one of the $p$ subproblems of least bound, and it balances the
least bounds of the heaps besides their sizes. Also, [Karp and Zhang
1993](Z-bibliography.md#ref-karp1993) send each child to a random processor,
and the randomized priority queue of [Sanders
1998](Z-bibliography.md#ref-sanders1998) spreads its items at random over the
processors.

We therefore let the queue deal its pairs to two 4-ary heaps $H_0$ and $H_1$ of
its owner, which no other thread reads. A push goes into the smaller heap,
and into each in turn when they are as large. Hence the pairs pushed one
after the other (e.g., the children of a node) go to both heaps, and either
heap holds, for each range of keys, about half of the pairs in it. A pop
takes the better of the two least pairs. A thief takes the heap whose least
pair is not the least of the queue, and the owner thus keeps its best pair
and its next pop ([Figure 24.12](24-concurrent.md#fig-24-12)).

![Figure 24.12. A `StealablePriorityQueue` whose owner pushed the keys 1 to 8, dealt to its two heaps (in the order of a 4-ary heap); `serve()` moves into the offer the heap whose least key 2 is not the least of the queue, and a thief claims it by an exchange and deals its pairs to two heaps of the thief.](../figures/concurrent-spq.svg){#fig-24-12}

As to the price, a queue whose pairs a thief may take at any time makes its
owner race the thieves at each pop. By the laws of order of [Attiya et al.
2011](Z-bibliography.md#ref-attiya2011), a linearizable pop of such an object
needs a read-modify-write or a fence, as `take()` of the deque of
[§24.5](24-concurrent.md#sec-24-5) does. Here, instead, a thief raises the flag
`hungry` of the queue, which the owner reads with no order at its next push or
pop (or at `serve()`). Its owner answers by moving a heap into the *offer*, an
atomic pointer published with release, which a thief claims by an exchange with
null; these are the receiver-initiated steals of the private deques of [Acar,
Charguéraud and Rainey 2013](Z-bibliography.md#ref-acar2013). Thus the common
case of the owner costs no read-modify-write and no fence. A thief, in
exchange, waits (hopefully briefly) for the next operation of the owner, as
long as a `Backoff` spins, before it tries another victim.

Its public members are

```cpp
// declarations of <ADS/concurrent/StealablePriorityQueue.h>
template< class K , class T , class Less = std::less< K > , class Bd = void ,
          class BdLess = std::less<> >
class StealablePriorityQueue
{
 public:
 static constexpr bool bounded = ! std::is_void_v< Bd >;
 using Bound = std::conditional_t< bounded , Bd , detail::SpqNoBound >;
 using Entry = detail::SpqEntry< K , T , Bd >;  // key, (bound,) item
 explicit StealablePriorityQueue( Less less = Less() , BdLess bl = BdLess() );
 void push( K k , T x )
  requires( ! bounded );
 void push( K k , Bound b , T x )
  requires bounded;
 std::optional< Bound > minBound( void ) const
  requires bounded;
 std::optional< Entry > pop( void );               // the owner
 const Entry & top( void );                        // the owner
 template< class S >
 std::optional< Entry > popBest( std::size_t k , S && score );  // the owner
 void serve( void );                               // the owner
 std::size_t steal( StealablePriorityQueue & v );  // a thief, into v
 template< class F >
 std::size_t drain( F && f );
 std::size_t size( void ) const;
 bool empty( void ) const;
 bool stealable( void ) const;
 bool offering( void ) const;
 std::pair< std::size_t , std::size_t > halves( void ) const;
 bool consistent( void ) const;
 };
```

<span id="alg-24-11"></span>**Algorithm 24.11.** The operations of
`StealablePriorityQueue`; $O$ is the offer, $k_O$ its least key and
$\mathit{offered}$ the knowledge of the owner that it made it.

--8<-- "generated/StealablePriorityQueue-push.pseudo.md"

--8<-- "generated/StealablePriorityQueue-pop.pseudo.md"

--8<-- "generated/StealablePriorityQueue-serve.pseudo.md"

--8<-- "generated/StealablePriorityQueue-steal.pseudo.md"

--8<-- "generated/StealablePriorityQueue-popBest.pseudo.md"

Until a thief claims the offer, its pairs still belong to the owner. A pop
whose least local key is greater than $k_O$ (or whose heaps are empty)
takes the offer back by the same exchange, and whoever of the two threads
exchanges first gets all of it.

<span id="lem-24-23"></span>**Lemma 24.23.** *Let the owner take the offer
back, by an exchange with null, before a pop whose two heaps are empty or
whose least key is greater than $k_O$. Then each pop of the owner returns a
pair of least key among those that the owner holds at the moment of the
pop, the pairs of an offer not yet claimed included.*

*Proof.* We first note that the heaps of the owner change only by its
operations. Now, the offer, once published, does not change until one exchange
takes it, by a thief or by the owner and never by both, since the exchanges on
one word are totally ordered and only the first one finds the pointer. If the
least local key is not greater than $k_O$, the local pair is a least pair of
all, whether a thief claims the offer before the pop or not. Otherwise the
owner exchanges; either it gets the offer back and pops from the pairs joined,
or a thief had claimed it before, and the pairs were no longer of the owner
when it popped. $\square$

Each pop is thus exact at the moment of its exchange, or of its last change
of the heaps. Otherwise, the only pairs that leave the owner are those of an
offer, a choice of the owner that keeps its least pair.

A worker of a branch-and-bound that selects by locality takes, among the first
pairs of its queue, the one whose node is nearest to the node that it has just
expanded. The data that the two share are then (hopefully) still in its cache.
`popBest( k , score )` (since 0.2.0) takes the first $k$ pairs (all of them, if
fewer) from the two heaps in the order of the pops above, keeps the first of
least `score( e )`, and puts each of the others back into the heap that it came
from ([Algorithm 24.11](24-concurrent.md#alg-24-11)), in $O( k \log m )$ time.
An offer that the owner takes back, as a pop would, stays apart during the call
as a third heap $H_2$, and is offered again at its end with its old least key
$k_O$, which is then not greater than the least key of the pairs offered. The
rule of [Lemma 24.23](24-concurrent.md#lem-24-23) thus still takes the offer
back before each pop whose least local key is greater than the least key of
the offer. By the same lemma, each of the $k$ pairs taken is, at its moment, a
least pair of what the owner holds. Hence the pair returned is, among the $k$
pairs that the next $k$ pops would have returned with no thief, the first one
of least score, and after the call the queue holds the same pairs but that one
(test `engineered_queues.stealable-pq-pop-best`).

<span id="rem-24-1"></span>**Remark 24.1.** `popBest()` gives the strong
guarantee when a call of `score` throws, or when the memory of the pairs taken
is not available: the queue holds again the pairs that it held, none lost and
none added. We assume that the moves and the orders of the pairs do not throw,
as the queue requires when the pairs have bounds. Indeed, the vector $S$ of the
pairs taken gets the room of $n = \min\{ k , \text{the pairs held} \}$ pairs
before any change, and since no pair enters the queue during the call, $S$
never grows. A pair taken from $H_j$ leaves a place at the end of the vector of
$H_j$ (and of that of $\mu$, if kept), whose capacity does not shrink
([§9.4](09-priority.md#sec-9-4)). The call answers no thief and merges no
offer; hence, from the first pair taken to the last one put back, the three
heaps only lose pairs, and each pair put back finds the room that it left. A
push by a move into a vector with room moves pairs and compares keys and
bounds, and nothing else, so that it does not throw. If a call of `score`
throws, the pairs of $S$ go back in this way, and $H_2$, which then holds the
pairs that it held when it was taken back, is offered again with its least
key, its least bound and its size unchanged, before the exception is thrown
again. The test `engineered_queues.stealable-pq-pop-best-throws` makes the
$j$-th copy of an item throw, and then the $j$-th call of `score`, for each
$j$, with and without an offer taken back.

<span id="lem-24-24"></span>**Lemma 24.24.** *For an owner that holds $m$
pairs, a push and a pop cost $O( \log m )$ time and a load of the flag
`hungry`, besides the answer to a thief that they may give; the answer
costs $O( 1 )$ time, or $O( m )$ when the heap $j$ to offer is unbalanced
($5 | H_j | < m$ or $5 | H_j | > 4 m$) and the owner first deals the $m$
pairs again; and a steal of $s$
pairs costs the thief one exchange, a store of the flag `hungry`, and
$O( s )$ time.*

*Proof.* Each heap holds at most $m$ pairs, and a push or a pop sifts one
pair along a path of a 4-ary heap, of length $O( \log_4 m )$; the choice of
the heap and the reading of the flag are $O( 1 )$. A deal puts the $m$
pairs in turn into two vectors and makes each a heap by the construction
of Floyd, which costs time linear in its size. Answering a thief is the
store of a pointer to a heap with release, and the heap moves with its
pointer, with no copy of a pair. A thief raises the flag by a relaxed
store, claims the offer by one exchange and, if it got it, moves the heap
into a heap of the thief, with no copy, and deals its $s$ pairs to its two
heaps, again
by Floyd's construction. $\square$

`StealingFrontier` holds the queues of $p$ workers, one per call $f( i )$ of
the `run( p , f )` of an executor (see [chapter 25](25-parallel.md#ch-25)). Its
`pop( i )` returns the least pair of the queue of the worker $i$. When that
queue is empty, it returns the least pair of what it steals from victims drawn
at random; it returns no pair only when no worker holds one, or after `stop()`
(`terminated()` tells whether no worker holds a pair, i.e., $C = 0$, and
`stopped()` whether `stop()` was called). The owner of a
`StealablePriorityQueue` learns from `offering()` whether one of its offers
waits for a thief.

Its public members are

```cpp
// declarations of <ADS/concurrent/StealablePriorityQueue.h>
enum class IdlePolicy {
 PARK ,
 SPIN
 };
template< class K , class T , class Less = std::less< K > , class Bd = void ,
          class BdLess = std::less<> >
class StealingFrontier
{
 public:
 using Queue = StealablePriorityQueue< K , T , Less , Bd , BdLess >;
 using Entry = typename Queue::Entry;
 using Bound = typename Queue::Bound;
 explicit StealingFrontier( std::size_t p , std::uint64_t seed = 1 ,
                            Less less = Less() , BdLess bl = BdLess() ,
                            IdlePolicy idle = IdlePolicy::PARK );
 std::size_t workers( void ) const;
 Queue & queue( std::size_t i );
 void push( std::size_t i , K k , T x )
  requires( ! Queue::bounded );
 void push( std::size_t i , K k , Bound b , T x )
  requires Queue::bounded;
 std::optional< Bound > minBound( std::size_t i ) const
  requires Queue::bounded;
 template< class F >
 std::size_t drain( std::size_t i , F && f );
 void serve( std::size_t i );
 std::optional< Entry > pop( std::size_t i );
 using Peek = std::conditional_t< Queue::bounded , Bound , K >;
 template< class C >
 std::optional< Entry > pop( std::size_t i , C && choose );
 std::optional< Peek > lastBound( std::size_t v ) const
  requires std::is_trivially_copyable_v< Peek >;
 static constexpr bool peekable =
   Queue::bounded && std::is_trivially_copyable_v< Bound >;
 std::optional< Bound > peekBound( std::size_t v ) const
  requires peekable;
 void stop( void );
 bool stopped( void ) const;
 bool terminated( void ) const;
 std::size_t steals( void ) const;
 IdlePolicy idlePolicy( void ) const;
 std::size_t parks( void ) const;
 void reset( void );
 template< class E , class F >
 void run( E & ex , F && f );
 template< class F >
 std::size_t leftovers( F && f );
 };
```

and $p$ workers of the pool of [§25.3](25-parallel.md#sec-25-3) run a
search on it as follows, each worker $i$ popping from its queue (or
stealing, inside `pop( i )`) until the frontier is empty everywhere:

```cpp
#include "ADS/parallel/ThreadPool.h"

ADS::ThreadPool pool( 4 );
ADS::StealingFrontier< int , int > F( 4 );
F.push( 0 , 0 , 1 );  // the root, key 0, at worker 0
std::atomic< long > nodes{ 0 };
F.run( pool , [ & ]( std::size_t i ) {
 while( auto e = F.pop( i ) ) {  // nothing once terminated
  ++nodes;
  if( e->item < 1000 )  // two children
   for( int c : { 2 * e->item , 2 * e->item + 1 } )
    F.push( i , e->key + 1 , c );
  }
 } );  // nodes is 1999
```

<span id="alg-24-12"></span>**Algorithm 24.12.** The pop of a worker of
`StealingFrontier`; $C$ is the counter of the workers at work and of the
thieves trying, $p$ at the start, and $\mathcal{E}$ the event count on which
the idle workers sleep under `IdlePolicy::PARK`.

--8<-- "generated/StealablePriorityQueue-StealingFrontier-pop.pseudo.md"

<span id="lem-24-25"></span>**Lemma 24.25.** *In `StealingFrontier`, let
the counter $C$ start at $p$, and let a worker subtract 1 when its pop finds
its heaps and its offer empty. Let a thief add 1 before the exchange that
claims an offer and subtract 1 if the exchange fails, and let only a worker
that holds a pair (or the program before the run) push. Then no pair exists
when $C = 0$, and none exists afterwards.*

*Proof.* We observe that a pair lies in the heaps or in the offer of a worker
that has not left $C$, since a worker leaves only when it holds no pair; or it
lies in the offer claimed by a thief, which entered $C$ before its exchange.
The victim that finds its offer claimed has read the null of the exchange of
the thief, and the two exchanges synchronize (a release read by an acquire).
Hence the entry of the thief happens before the exit of the victim, and $C$,
whose modifications are totally ordered, cannot reach 0 in between; hence, a
pair in transit is always counted. When $C = 0$ no pair exists, and no pair can
be created, since only a worker that holds one pushes. Thieves that still try
enter and leave $C$ with no pair to find, and see $C = 0$ again. $\square$

A worker that finds no pair to steal backs off by `Backoff`, whose spinning
ends after a few microseconds ([§24.10](24-concurrent.md#sec-24-10)), and from
then on yields the processor at each round of its loop. This is rather
wasteful when one worker holds the only pairs for a long time (e.g., while it
evaluates the root of a branch-and-bound), since the other $p - 1$ workers
then compete for the processors with it, and with any parallel work that it
starts. Under `IdlePolicy::PARK`, the default (since 0.2.0; before, the idle
workers always yielded), a worker whose backoff yields therefore announces
itself to an `EventCount` $\mathcal{E}$ of the frontier
(lines 11 to 15 of [Algorithm 24.12](24-concurrent.md#alg-24-12)). It then
looks once more at the stop, at $C$ and at the queues of the other workers,
and sleeps unless one of them is *ready*, i.e., it offers pairs, or it holds
at least two of them with no hungry thief. A queue whose thief is hungry is
left out, since it gets its offer only at the next operation of its owner, and
a worker that stayed awake until then would only spin. Each store that makes a
queue ready (the publication of an offer, and the raise of the hint canGive at
the second pair) is followed by `notify()` of $\mathcal{E}$, and so are the
store of `stop()` and the step that brings $C$ to 0. A worker that wakes
resets its backoff, and spins again before it sleeps once more.

Note that the pushes and the pops that make no queue ready test no more
conditions, since the notification sits in the branches that change the hint
or publish an offer. Those that do run, when no worker sleeps, the full fence
and the read of the waiters of `notify()`. The fence cannot be traded for a
relaxed read of the waiters: a relaxed store of the hint followed by a relaxed
read of the waiters, against the announcement of a waiter followed by its look
at the hint, is the pattern of store buffering, in which both threads may read
the old values. `IdlePolicy::SPIN` makes the idle workers yield the processor
at each round instead; the queues then hold no pointer to the event count, and
notify no one. The policy changes neither the pairs returned nor the steals
(only, hopefully, the use of the processors), and `parks()` counts the sleeps.
On the branch-and-bound of `bench-parallel` (`-b bnb`, see
[§B.1](B-benchmarks.md#sec-B-1)), on one socket of the AMD EPYC 9654 of
[§B.4](B-benchmarks.md#sec-B-4), the two policies take the same time,
within the noise of the A/A, up to 48 threads; on all its 96 cores,
`IdlePolicy::SPIN` is faster by about 11 to 14% only when a node costs
nothing to evaluate (and therefore the workers sleep and wake at almost
every pop), and the difference vanishes as soon as a node costs about a
microsecond.
The thief that waits for an offer inside `steal()`, instead, does not sleep,
since its wait is bounded by the spinning of its `Backoff`, after which
`steal()` returns 0.

<span id="lem-24-26"></span>**Lemma 24.26.** *In `StealingFrontier` under
`IdlePolicy::PARK`, let an idle worker sleep only if, after its
`prepareWait()`, it sees no stop, $C > 0$ and no queue of another worker ready,
and let `notify()` follow, in the same thread, each store that publishes an
offer or raises the hint of a queue, the store of `stop()` and the step that
brings $C$ to 0. Then a worker sleeps after such a store $W$, with no wake-up,
only if a later write of the same location (a claim of the offer, a hint
lowered, or $C$ raised again from 0) has undone $W$. Furthermore, the owner of
a queue of two pairs or more with a hungry thief makes it ready by an offer at
its next operation.*

*Proof.* The store $W$ is followed by the full fence of `notify()` before the
read of the waiters, and the read-modify-write of `prepareWait()` by a full
fence before the looks of the waiter; we are thus in the setting of
[Lemma 24.21](24-concurrent.md#lem-24-21). If the fence of the notifier comes
first in $S$, each look of the waiter at the location of $W$ reads $W$ or a
later write of it, by the rule of the sequentially consistent fences; if it
reads $W$, it sees a ready queue, a stop or $C = 0$, and does not sleep. If the
fence of the waiter comes first, the notifier reads $w \ge 1$ and advances the
epoch, and the waiter does not sleep through it (cf. the proof of
[Lemma 24.21](24-concurrent.md#lem-24-21)). With `ADS_EVENTCOUNT_RMW`, the two
read-modify-writes on the word of $\mathcal{E}$ are ordered in its order of
modifications; hence, either the notifier reads the announcement, or the waiter
reads by an acquire a value of the release sequence of the notifier, and $W$
happens before its looks. The later writes of the three locations are those of
the statement, i.e., an exchange of the offer by its owner or by a thief, a
hint lowered by an owner whose pairs fall below two, and the entry into $C$ of
a thief, which leaves it again by a step that brings $C$ to 0 and notifies once
more; the stop is never undone. Finally, the flag of a hungry thief is cleared
only by the answer of the owner, at its next push, pop or `serve()`, which
publishes an offer unless the queue holds fewer than two pairs. $\square$

A worker thus sleeps only while every other queue holds fewer than two pairs,
or waits for its owner, and the end of the search, its stop and each queue that
becomes ready wake it. We remark that a store undone leaves no pair to steal:
a claimed offer belongs to a worker counted in $C$ (cf.
[Lemma 24.25](24-concurrent.md#lem-24-25)), and a queue whose hint is lowered
holds at most one pair, which its owner pops. In the test
`engineered_runtime.stealing-frontier-park`, the worker that pops the root
waits until the others sleep, on 2 and 4 threads, before it pushes the rest of
the tree, which is then popped node by node once; the test also ends a search
whose root has no child, and stops one from a thread that is not a worker,
while the others sleep. The other tests of the frontier run with both
policies, also under the sanitizer of threads.

The victims drawn at random suit a search whose queues hold pairs of similar
keys. A branch-and-bound whose workers drift apart would rather steal from the
worker whose pairs have the least bounds. `pop( i , choose )` (since 0.2.0) is
`pop( i )` with the victim of each attempt chosen by `choose( i )`, which
returns a worker other than $i$, or $p$ (or $i$) for one at random. Two reads
with no lock help the choice. `peekBound( v )` (since 0.2.0) gives the least
bound of the pairs that the worker $v$ holds, which $v$ publishes by
`minBound()` at the end of each of its pushes, pops and drains (no value when
it holds no pair). The owner stores it with release, on a separate line of the
cache, and a thief reads it with acquire. With it, a thief picks the victim of
the least bound, and a worker reads the bound of another, where it would
otherwise take its lock. It is available for every trivially copyable type of
bounds: a `std::atomic` when that atomic holds the bound with no lock (e.g., 8
bytes on a target of 64 bits), and otherwise (e.g., a fraction of two integers
of 64 bits) a seqlock whose loads never wait for the owner
([Remark 24.2](24-concurrent.md#rem-24-2)), so that in neither case does a
program need libatomic.
Instead, `lastBound( v )` (since 0.2.0) gives the bound of the last pair that
$v$ took by `pop( v , choose )` (its key, if the pairs have no bound),
published by a relaxed store in that call alone, so that `pop( i )` keeps its
code.

<span id="prop-24-2"></span>**Proposition 24.2.** *Let $\hat\beta_v$ be the
value of `peekBound( v )`, and $\beta_v$ the least bound of the pairs that the
worker $v$ holds (its offer not yet claimed included), both read while $v$ is
in no operation of the frontier. Then $\hat\beta_v$ is empty only if $v$ held
no pair at the end of its last operation. When $v$ holds a pair, $\hat\beta_v
\le \beta_v$, and $\hat\beta_v = \beta_v$ unless a thief has claimed the offer
of $v$ since that operation.*

*Proof.* At the end of each push, pop and drain, $v$ stores with release the
value of its `minBound()`, which by [Lemma 24.28](24-concurrent.md#lem-24-28)
is the least bound of its pairs at that moment (or it stores that it holds
none). A reader that loads it with acquire sees that store or a later one.
Between two operations of $v$ its pairs change only by a thief that claims its
offer, which removes pairs and therefore does not lower the least bound of
those left; the pairs that $v$ steals enter by a pop of $v$, which publishes at
its end. Hence the value stored is the least bound after the last operation,
which is not above the least bound now, and equal to it when no offer has been
claimed since. $\square$

<span id="rem-24-2"></span>**Remark 24.2.** For a type of bounds that
`std::atomic` would hold under a lock (16 bytes on most targets, where GCC
would also call libatomic), `peekBound()` and `lastBound()` read a seqlock of
[Boehm 2012](Z-bibliography.md#ref-boehm2012) that the owner alone writes. It
keeps two copies of the bound, each in atomic words of 64 bits (of 32 bits on a
target where those of 64 bits take a lock) with a counter. A store writes the
first copy and then the second, each between an odd and an even value of its
counter, all by stores with release; a load reads the words of a copy by loads
with acquire between two loads of its counter, and moves to the other copy
when the counter is odd or changes. Every access is atomic, and no access is
therefore a data race. A load returns no bound torn between two stores. Indeed,
let the first load of the counter give the even value $c$; the words of the
store that wrote $c$ happen before it, and each word read is therefore that of
this store or of a later one. If it is of a later one, that word was stored
with release after the odd value $c + 1$, and the load with acquire that reads
it makes $c + 1$ happen before the second load of the counter, which therefore
does not give $c$. Furthermore, the owner writes one copy at a time, so that a
load fails on both copies only if the owner has finished a copy meanwhile.
Hence the loads are lock-free and never wait for an owner stopped in a store,
which costs $2 ( w + 2 )$ atomic stores for $w$ words. We remark that a load
gives the last store that happens before it, or a later one, as the atomic
does, and [Proposition 24.2](24-concurrent.md#prop-24-2) holds unchanged; the
bounds that `std::atomic` holds with no lock keep that atomic, with the same
code (test `engineered_runtime.stealing-frontier-wide-bound`, run under the
sanitizer of threads).

<span id="prop-24-1"></span>**Proposition 24.1.** *Let the workers of a
`StealingFrontier` take their pairs by `pop( i , choose )`, for any functions
`choose` that do not throw. Then the claims of [Lemma
24.25](24-concurrent.md#lem-24-25) hold, and each pair pushed is returned by
one pop (or handed to `leftovers()` after a stop) exactly once. Furthermore,
each pop of a worker whose queue holds pairs is that of [Lemma
24.23](24-concurrent.md#lem-24-23).*

*Proof.* The choice of the victim changes only the queue that a thief tries
in a round of its loop. The counter $C$, the exchange that claims an offer
and the entry of the thief into $C$ before it are those of `pop( i )`,
whatever queue they apply to, and the proof of
[Lemma 24.25](24-concurrent.md#lem-24-25) uses no property of the choice. A
choice outside the other workers is replaced by one at random; hence each
attempt names a queue other than that of the thief, as the precondition of
`steal()` requires. Finally, the store of the hint and its loads are atomic
and touch no pair. $\square$

A choice by `peekBound()` or by `lastBound()` may thus be wrong (e.g., a victim
whose least bound has risen since it published it). It costs one more attempt,
but never a pair lost or popped twice (tests
`engineered_runtime.stealing-frontier-choose` and `stealing-frontier-peek`).

When we give a type of bounds, each pair carries a bound besides its key, e.g.,
the key of selection of a branch-and-bound by depth first or by best estimate,
and the bound by which it prunes. Then `minBound()` gives the least bound
$\beta$ of the pairs of the owner, and when $\beta$ cannot improve the
incumbent beyond the tolerance, `drain()` drops the entire queue. Each heap
keeps its least bound as long as no pop takes a pair of that bound (a push
lowers it, if its bound is less), and finds it again by a scan of its pairs
when one does. With bounds independent of the keys, a pop takes the least of
$m$ bounds with probability about $1 / m$, and the scans cost $O( 1 )$ expected
per pop. With bounds that go with the keys, as in a search by best first, each
pop takes it, and each scan costs $\Theta( m )$. Hence, when the pairs scanned
exceed twice the pops and the pairs held, on a heap of 64 pairs at least, the
heap keeps instead, in a vector apart, the least bound $\mu( i )$ of the pairs
of the subtree of each node $i$ (since 0.2.0 the factor is 2, where it was 16
plus $2^{16}$ pairs for the start, so that the scans before the change cost at
most twice the pops and the pairs, and a heap built again from the pairs of
others, by the deal of the two halves, the merge of an offer taken back or a
steal, keeps $\mu$ if one of them kept it, so that the scans do not start
again at each steal; test `engineered_queues.stealable-pq-subtrees`):

$$
\mu( i ) = \min\{ b( i ) , \mu( 4 i + 1 ) , \ldots , \mu( 4 i + 4 ) \} ,
\tag{24.12}
$$

where $b( i )$ is the bound of the pair of $i$, and the children that do
not exist are left out; the least bound of the heap is then $\mu( 0 )$. A
push moves the hole of a new leaf up to the place $i$ of the new pair. The
nodes passed by the hole took the pair of their parent, and get (24.12)
again from their children, from the leaf up. The subtree of $i$, and of
each node above it, gained the new bound $b$ only, and $\mu$ is lowered to
$b$ from $i$ up as long as $b$ is less, since $\mu$ does not increase
toward the root. A pop moves the last pair $z$ down from the root along a
path $P$. A node off $P$ on the path of the old last leaf lost $z$ only; it
keeps its $\mu$ if $\mu$ is less than the bound of $z$, and so do all those
above it off $P$. The rest of that path and $P$ get (24.12) again, the
two walked up together by decreasing index, so that the children of a node are
right before it and a node of both is recomputed once.

<span id="lem-24-27"></span>**Lemma 24.27.** *A heap of $m$ pairs that keeps
its least bound by scans spends $O( c )$ expected time on the scans per pop
when the pair popped carries the least bound with probability at most
$c / m$. A heap that keeps $\mu$ satisfies (24.12) at every node after each
push and each pop, which cost $O( \log m )$ time, and $\mu( 0 )$ is its least
bound.*

*Proof.* A scan reads the $m$ pairs, and it runs only when the pop takes a
pair of the least bound, whence $O( m \cdot c / m )$ expected per pop. By
induction on the depth, (24.12) at every node makes $\mu( i )$ the least
bound of the subtree of $i$, and $\mu( 0 )$ that of the heap. A push
changes the pairs only on the path from the new leaf to the place $i$ of
the new pair: the nodes below $i$ on that path hold the pairs of their
parents, and recomputing (24.12) from the leaf up restores it there, since
their children are already right; above $i$, each subtree gained the bound
$b$ only, and $\mu$ becomes $\min\{ \mu , b \}$, which stops changing at
the first node where $\mu \le b$, since $\mu$ does not increase toward the
root. A pop removes the last leaf, whose pair $z$ moves down from the root
along a path $P$; off $P$, only the nodes on the path of the old last leaf
lost a pair, $z$, and their $\mu$ changes only if it was the bound of $z$,
in which case recomputing (24.12) from below restores it; the nodes of $P$
are recomputed from the end of $P$ up. Each recomputation reads at most 5
values, along $O( 1 )$ paths of length $O( \log_4 m )$. $\square$

A read of $\mu( 0 )$ thus costs $O( 1 )$.

We remark that two alternatives cost more on both kinds of bounds. We discard
both. The first keeps the bounds of the pushes and those of the pops in two
multisets, the least bound being the least of the first once their equal tops
are taken out; it adds a push into one of them per operation, on heaps that
grow with the pops until they are made again. The second keeps a heap by the
bounds, indexed by the places of the pairs, and it adds a second sift per
operation and an update of the index at each move of a pair.

--8<-- "generated/StealablePriorityQueue-minBound.pseudo.md"

<span id="lem-24-28"></span>**Lemma 24.28.** *Let the owner keep, when it
makes an offer, the least bound $b_O$ of the heap that it moves into the
offer. Let `minBound()` return the least of the least bounds of its heaps
that are not empty and, if the offer that it made is still there at an
acquire load of the pointer, of $b_O$. Then the value returned is the least
bound of the pairs that the owner holds at the moment of that load.*

*Proof.* The heaps of the owner change only by its operations, and the least
bound of each is exact. In fact, the one known stays the least while no pop
takes a pair of that bound, a push lowers it when its bound is less, a scan
computes it, and $\mu( 0 )$ is it by (24.12). The pairs of an offer are fixed
from its publication until an exchange takes it, and $b_O$ is their least
bound. At the load, the offer is either still there, and then its pairs are of
the owner (cf. [Lemma 24.23](24-concurrent.md#lem-24-23): a thief that claims
it later takes pairs that the owner held at the load), or claimed, and then its
pairs belong to the thief from its exchange on. $\square$

The pairs stolen keep their keys and their bounds: the thief adopts the
heap as it is, deals its pairs to two heaps, and rebuilds (24.12) on them.
Note that `drain()` takes the offer back first, if no thief has claimed it,
and empties both heaps; a queue pruned by its $\beta$ holds no pair
afterwards. `StealingFrontier::run()` calls the $p$ workers by
`ex.run( p , f )`, after `reset()`, which sets $C$ back to $p$, clears the
stop and publishes again the bounds of the pairs held (since 0.2.0; a
second run began with $C = 0$ before, and waited forever). An
exception of a worker stops the others, through `stop()`, and the first one
is thrown again once all the workers have returned; afterwards,
`leftovers()` hands to a function the pairs left in the queues, which bound
the optimum of what was not explored, and an incremental search seeds them
back by `seed()` and runs the frontier again. A program that calls the
workers by its own `run()` calls `reset()` first. A worker must return,
unless it throws, only after a `pop( i )` that returned nothing: one that
leaves its loop with pairs in its queue (e.g., at a limit of nodes of its
own) keeps $C > 0$, and the others wait for it forever; a search that ends
early calls `stop()`.

**The band policy** (since 0.2.0). A worker that holds pairs never steals
under the rule above, even when the pairs of another worker are far better
than its own, e.g., when a branch-and-bound that selects by depth has gone
down a subtree of poor bounds while another worker holds the nodes near the
least bound. `band( w , period )` of a frontier with bounds that add (the
constant `bandable`) makes such a worker steal also at the start of a pop:
every $\mathit{period}$ pops it compares its own least bound $b$, that of
`minBound()`, with the least bound $g$ that the others published for
`peekBound()`, and if `bl( g + w , b )` it steals from the worker of $g$,
as a thief would, into its queue, which then joins the pairs stolen to its
smaller heap (the steal into a queue that is not empty, which `steal()`
allows since 0.2.0 when the thief offers nothing itself, and whose pairs,
if a copy throws, become the offer of the thief, so that none is lost).
The test costs $O( p )$ loads of the lines of the published bounds, and
after each steal that takes nothing it is spaced twice as much, up to
$64 \cdot \mathit{period}$ pops, so that a worker whose band never closes
pays it rarely; a steal that takes pairs, or a test that finds the worker
within the band, brings the spacing back to $\mathit{period}$. The policy
is off by default, and `noBand()` turns it off again; since a worker that
steals so holds pairs, it does not change the counter $C$, and the
termination is that of [Lemma 24.25](24-concurrent.md#lem-24-25). The
steals of the policy are counted by `bandSteals()`, and also by `steals()`
(test `engineered_runtime.stealing-frontier-band`). Its members are

```cpp
// declarations of <ADS/concurrent/StealablePriorityQueue.h>
template< class K , class T , class Less = std::less< K > , class Bd = void ,
          class BdLess = std::less<> >
class StealingFrontier
{
 public:
 void band( Bound w , std::size_t period = 64 )
  requires bandable;
 void noBand( void );
 std::optional< Bound > bandWidth( void ) const
  requires bandable;
 std::size_t bandSteals( void ) const;
 };
```

## 24.12 An exact priority queue without locks {#sec-24-12}

The MultiQueue of [§24.9](24-concurrent.md#sec-24-9) relaxes the order of
the pops, and the queues of [§24.11](24-concurrent.md#sec-24-11) keep it
exact only within each worker. Some parallel searches, however, want one
OPEN shared by all the threads in the exact order of the keys (e.g., the
SPA* of [Burns et al. 2010](Z-bibliography.md#ref-burns2010), whose
threads take the best open node of the search). A heap under one lock
serializes them, and its root is a line that they all write.
`LockFreePriorityQueue` is the skiplist of [Lindén and Jonsson
2013](Z-bibliography.md#ref-linden2013), which is linearizable and
lock-free, and whose DeleteMin pays one read-modify-write in the common
case. The earlier queues on skiplists ([Lotan and Shavit
2000](Z-bibliography.md#ref-lotan2000); [Sundell and Tsigas
2005](Z-bibliography.md#ref-sundell2005)) unlink each node that they
delete. A DeleteMin then writes the pointers of the first nodes of the
list (one CAS to mark the node and one per level to unlink it), and the
other DeleteMin, which read those pointers, usually miss on them; Sundell and
Tsigas, moreover, keep at most one deleted node in the list, and make the
threads that meet it help to unlink it. Lindén and Jonsson leave instead the
deleted nodes in the list, and cut them off in batches.

The pairs are the nodes of a skiplist ([Pugh
1990](Z-bibliography.md#ref-pugh1990)) of $L = 32$ levels between a head and a
tail, a node of height $h$ (drawn with probability $2^{-h}$) being in the lists
of the levels $0 , \ldots , h - 1$. The keys are made distinct by a stamp of
the insertion, $\kappa = ( k , s )$, where $s$ is the count of the insertions
of the handle and its number, so that two pairs of equal keys come out in the
order of their stamps (the device of [Sundell and Tsigas
2005](Z-bibliography.md#ref-sundell2005)); we compare the nodes by $\kappa$,
the tail having the greatest. The pointer of level 0 of a node $p$ carries in
its lowest bit, as in the lists of [Harris
2001](Z-bibliography.md#ref-harris2001), a mark, which we write $d( p )$; note
that the mark tells that the node *after* $p$ is deleted, and a node is
*deleted* when the word that reaches it at level 0 is marked. An insertion
swings that word by a CAS from its value unmarked, and therefore never links a
node in front of a deleted one. A DeleteMin walks the list of level 0 from the
head over the marked words and marks the first word not marked by a
fetch-and-or (FAO), which deletes the node that the word reaches. A DeleteMin
that walked more than $b$ nodes (the parameter `offset` of the constructor, $b
\ge 1$) moves the word of level 0 of the head past the deleted nodes by one CAS
(a *cut*), which also sets in that word the *bit of the cut*, then the upper
words of the head after them (the *restructure*), then clears the bit of the
cut by a fetch-and-and, and hands the nodes cut off to the reclamation by
epochs described below. We write $x \prec y$ when the node $x$ comes before $y$
in the list of level 0.

<span id="lem-24-29"></span>**Lemma 24.29.** *The words of level 0 change
only by the CAS of an insertion, which links a new node between two
adjacent ones, by the FAO of a DeleteMin, which sets a mark, by the cut,
which moves the word of the head forward with its mark and the bit of the
cut set, and by the fetch-and-and with which the thread of the cut then
clears that bit, which changes neither the pointer nor the mark. Hence $\prec$
is a fixed order of the nodes ever linked, and at each moment (i) the
marked words form a prefix of the list, i.e., the deleted nodes are a prefix
of it, (ii) after the first deletion the word of the head is marked, and
(iii) the nodes not deleted have increasing $\kappa$ along the list.*

*Proof.* No other statement writes a word of level 0 once its node is linked,
and none of the four moves a node or unlinks one but the cut, which unlinks
only from the head (the fetch-and-and leaves the node that the word reaches,
and its mark, as they are). As to (i), a FAO marks $x.\mathit{next}[ 0 ]$ where
$x$ is the head or a node reached by a marked word, and hence extends the
prefix, while the CAS of an insertion succeeds only on an unmarked word, and
writes an unmarked word to the new node, whose word, $\langle S_0 , 0 \rangle$,
is unmarked as well. Property (ii) holds since the first FAO marks the word of
the head, the cut writes it with its mark set, and the fetch-and-and clears
only the bit of the cut. As to (iii), the walk of $\mathrm{locate}( \kappa )$
stops at level 0 at a node $S_0$ that is the tail or has a greater key. Its
predecessor $P_0$ is the head, a node of key less than $\kappa$, or a deleted
node, since the walk passes a node only for its key, for a mark on the word
that reaches it, or for a mark on its own word, i.e., when its successor is
deleted (the start $P_1$ of the walk of level 0 falls in the same cases, by
induction on the levels). The CAS succeeds only if $P_0.\mathit{next}[ 0 ]$ is
still $\langle S_0 , 0 \rangle$; hence $S_0$ is not deleted at that moment, and
the new node lies after the deleted nodes and between two nodes not deleted of
smaller and greater keys. $\square$

We now turn to the upper lists. They are only shortcuts, and need not
hold all the nodes (an insertion links its node there from the bottom up,
after the CAS of level 0, and stops at the first level where its test
fails); we need, however, that the pointers of all the levels lead forward
in $\prec$, since the walks and the safety of the reclamation rest on it.
Lindén and Jonsson try to ensure it by stopping the insertion when the
successor $S_i$ found at the level $i$ is deleted, which they detect by
$d( S_i )$, or, for the last deleted node, whose $d$ is not set, by
comparing $S_i$ with the last deleted node met by the walk of level 0. This
walk, however, starts from $P_1$, and it misses $S_i$ when $P_1$ lies past
it. This may happen when the list of level 1 has a branch: a node linked at
level 1 after a node that the head has already passed is reachable at
level 1 only from that node, and yet it may be linked at level 2 after the
head. The insertion would then link its node $n$ before $S_i \prec n$, i.e.,
backwards, and a later walk may reach through it the nodes freed. Hence we
use instead the test $\mathrm{behind}( S_i , n )$ of [Algorithm
24.13](24-concurrent.md#alg-24-13), which reads the successor of $S_i$.

<span id="lem-24-30"></span>**Lemma 24.30.** *Let $n$ be linked at level
0, and let $c$ be the successor found at an upper level by a walk for
$\kappa( n )$ made after the CAS that linked $n$ (or by the walk before it,
when $c$ is compared after that CAS). If $\mathrm{behind}( c , n )$ is
false, then $n \prec c$.*

*Proof.* Let $c \prec n$, and let us see that the test is true. The tail
comes after all the nodes, and therefore $c$ is not the tail, and
$\kappa( c ) > \kappa( n )$, since the walk did not pass $c$ at its
level. Let $P_0$ be
the predecessor of $n$ found by the walk of level 0; then $c \preceq P_0$.
If $c$ were not deleted when $n$ was linked, then neither would $P_0$ be,
by [Lemma 24.29](24-concurrent.md#lem-24-29) (i), and $P_0$ would have a key
less than $\kappa( n )$, as in its proof; by (iii) $\kappa( c ) \le \kappa(
P_0 ) < \kappa( n )$, which is false. Hence $c$ is deleted, and so is it at
the read of $c.\mathit{next}[ 0 ]$ in $\mathrm{behind}$. If the word read is
marked, the test is true. Otherwise $c$ is the last deleted node and its
successor $f$ is the first node not deleted; $n$ is not deleted, since
$c \prec n$ and the deleted nodes are a prefix, whose last is $c$, and
therefore $f \preceq n$. Either $f = n$, or $f \prec n$, and then
$\kappa( f ) < \kappa( n )$ by (iii), and $f$ is not the tail; in both cases
the test is true. $\square$

The test may be true when $n \prec c$ as well, but only if $n$ is deleted
by then (cf. the last case of the proof), and the insertion then just stops
its tower, as it does anyway when $d( n )$ is set.

<span id="lem-24-31"></span>**Lemma 24.31.** *A pointer of any level of a
node, when not null, reaches a node after it in $\prec$, and each
walk of [Algorithm 24.13](24-concurrent.md#alg-24-13) moves forward.*

*Proof.* The words of the head and of level 0 do so by [Lemma
24.29](24-concurrent.md#lem-24-29). An upper pointer of a node is written
only by an insertion, either $n.\mathit{next}[ i ] \gets S_i$ after the
test of line 7, which gives $n \prec S_i$ by [Lemma
24.30](24-concurrent.md#lem-24-30), or by the CAS that sets
$P_i.\mathit{next}[ i ]$ to $n$. In the latter case, by induction on the
steps, the walk of $\mathrm{locate}$ moves forward, and $P_i \preceq P_{i -
1} \preceq \cdots \preceq P_0$, while $P_0$ is the predecessor of $n$: in the
first round by the CAS of level 0, and after a new $\mathrm{locate}$ by the
test $S_0 = n$ of line 10. Hence $P_i \prec n$. $\square$

<span id="lem-24-32"></span>**Lemma 24.32.** *Let the abstract queue be the
sequence of the pairs of the nodes not deleted, in the order of the list of
level 0. Then `insert()` and `tryDeleteMin()` are linearizable as the
operations of a priority queue at the points of the header: `insert()` at
the CAS that links its node at level 0, `tryDeleteMin()` at the FAO that
marks the word that reaches the node it returns, or, when it returns
nothing, at the read of a pointer to the tail; `tryMinKey()` at the read of
the first unmarked word.*

*Proof.* By [Lemma 24.29](24-concurrent.md#lem-24-29) (iii) the abstract
queue is ordered by $\kappa$, and each point lies between the invocation
and the response of its operation. At the CAS of `insert()` the new node
joins the nodes not deleted at the place of its $\kappa$, and nothing else
changes. A DeleteMin applies its FAO to the word of a node $x$ that is the
head or a deleted node, since it reached $x$ by marked words. If the word
was not marked, the node $y$ that it reaches is the first not deleted, by
(i), i.e., the pair of least key; the FAO removes it from the abstract
queue, and no other DeleteMin returns it, since only one FAO finds the word
unmarked. If it was marked, another DeleteMin deleted $y$ in the meantime,
nothing changes, and the walk goes on. A DeleteMin that reads a pointer to
the tail from the head or from a deleted node $x$ finds no node after $x$,
and hence an empty abstract queue. Note that no FAO marks a pointer to the
tail: the FAO follows a read of the same word that did not reach the tail,
and such a word never comes to reach it (an insertion links a node before
its old successor). The same argument gives the point of
`tryMinKey()`. The responses are therefore those of the sequential queue
on the operations in the order of their points. $\square$

<span id="lem-24-33"></span>**Lemma 24.33.** *Let a cut move the word of
level 0 of the head from the node $o$ to the node $\nu$. Then (i) the cuts
and their restructures run one at a time; (ii) no node being inserted lies
before $\nu$; (iii) once the restructure of the cut is over, each word of
the head reaches $\nu$ or a node after it, and does so ever after; (iv) a
thread whose reads of the list follow the end of that restructure reaches no
node before $\nu$.*

*Proof.* (i) The CAS of a cut expects a word without the bit of a cut and
writes it with the bit, which only the thread of the cut clears, after its
restructure, and no other statement writes the word of the head once it is
marked. (ii) The values of the word of the head never repeat, since they
move forward; hence the walk of the DeleteMin that cut read the word as
$o$, and visited as its node $x$ each node from $o$ to $\nu$, the last
excluded. Then $\nu$ is the first of them whose flag $\mathit{inserting}$
it read set, or the node that it deleted; a node before $\nu$ was read
with its flag clear, which an insertion clears once and at its end. (iii)
Each node before $\nu$ has $d$ set at the cut: those visited were passed by
marked words, and those before $o$ were cut before by induction. The
restructure, alone by (i), reads each upper word $h$ of the head after the
cut, leaves it if $d( h )$ is clear, and then $\nu \preceq h$, or writes it
by a CAS from $h$ to the first node $c$ with $d( c )$ clear that it finds,
and then $\nu \preceq c$. The only other writes of an upper word of the
head are those of the restructures of the later cuts, which by the same
argument write nodes after their own $\nu' \succeq \nu$, and the CAS of
the insertions with $P_i$ the head, which write a node being inserted,
after $\nu$ by (ii). (iv) Follows from (iii) and from [Lemma
24.31](24-concurrent.md#lem-24-31), since the pointers lead forward.
$\square$

The memory of the nodes cut off is reclaimed by a policy of
[§24.14](24-concurrent.md#sec-24-14), owned by the queue: by default the epochs
of [Fraser 2004](Z-bibliography.md#ref-fraser2004) (see also [Hart et al.
2007](Z-bibliography.md#ref-hart2007)), `FraserEpochs< 64 >` (since 0.2.0;
before, epochs of its own, the same as those of `FraserEpochs<>`), or
those of any other $R$, while the hazard pointers do not fit, since the walk of
a DeleteMin goes on from nodes that may have been cut off, and the queue
refuses them when compiling (the epochs of `ConcurrentFlatTable`, on the other
hand, clear a table, and free no memory). Each handle holds a record of the
domain, whose guard announces the epoch $E$ by a sequentially consistent
exchange before the operation reads the list, whose words it then reads with
sequential consistency too. The thread of a cut retires the nodes cut off after
the cut and the restructure, stamps them with $E$ read then, and tries to raise
$E$ at the end of its DeleteMin once $R$ nodes have been retired since its last
attempt; a node stamped $r$ is freed once its thread reads $E \ge r + 2$. By
[Lemma 24.33](24-concurrent.md#lem-24-33) (iv) the last CAS of the cut and of
its restructure *unlinks* the nodes cut off, in the sense of
[§24.14](24-concurrent.md#sec-24-14): a thread whose reads follow it in the
total order $S$ of [§24.1](24-concurrent.md#sec-24-1) reaches no node cut off.
Hence, by [Lemma 24.38](24-concurrent.md#lem-24-38), no node cut off is freed
while an operation that reached it runs. Of course, a relaxed store of the
announce followed by a sequentially consistent fence, with reads that acquire,
gives the same order through the rules of the fences. We prefer the exchange,
since the sanitizer of threads does not model the fences, and on x86-64 it is
one instruction where the store and the fence are two (a sequentially
consistent load is there the same plain load as one that acquires). No node is
leaked: the destructor frees those still in the list, and the domain those that
wait for their epoch. The reclamation is blocking, as in the paper: a thread
stopped inside an operation keeps $E$ from growing, and the nodes cut off
afterwards from being freed, while the operations of the other threads go on.

<span id="lem-24-34"></span>**Lemma 24.34.** *The operations are
lock-free but for the allocation of the nodes: in an infinite run of
$p$ threads, some operation completes infinitely often.*

*Proof.* Each operation completes after a bounded number of its own
successful read-modify-writes: an insertion after at most $L$, a DeleteMin
after one FAO and, if it cuts, one CAS, at most $L - 1$ in its restructure
and the clear of the bit. Let no operation complete after some moment of an
infinite run; then each of the $p$ operations running performs finitely
many successful read-modify-writes, and after a later moment none at all.
From then on no word of the list changes, and therefore no CAS fails, no
FAO finds a mark set by another, and no walk passes more than the finitely
many nodes of the list. Some operation, however, takes infinitely many
steps, since the run is infinite and the threads are $p$, and it then
performs a successful read-modify-write or completes, a contradiction. We
remark that no step waits for another thread (the flag
$\mathit{inserting}$ and the bit of a cut only keep a cut from moving past
a node, or from starting), and that a restructure retries a level only
after a CAS of an insertion on the same word, since no other restructure
runs at the same time, by [Lemma 24.33](24-concurrent.md#lem-24-33) (i).
$\square$

A thread stopped inside an insertion (with its flag set), or inside a cut
(with the bit set), keeps the head where it is, and the prefix then grows
with the deletions, which all the later DeleteMin walk; Lindén and Jonsson
remark the first case. Without such a thread, the prefix is bounded as
follows.

<span id="lem-24-35"></span>**Lemma 24.35.** *In a run of one thread, a
DeleteMin walks at most $b + 1$ nodes (the head included), the list holds at
most $b$ deleted nodes between two operations, and the deleted nodes are cut
off once per $b$ DeleteMin that delete a node, from the $( b + 1 )$-th on.*

*Proof.* Let $j$ be the number of the deleted nodes in the list before a
DeleteMin that deletes a node. Its walk visits the head and the $j$ deleted
nodes, $o = j + 1$ nodes, and deletes one more; if $o > b$, its cut leaves
only the node just deleted, the new first node of the head, and $j = 1$
afterwards, and otherwise $j + 1$. From $j = 0$ the values after each
DeleteMin are $1 , 2 , \ldots , b$, then the cut gives 1, and the cycle
repeats with $b$ DeleteMin per cut. An insertion does not change $j$, and a
DeleteMin that finds the queue empty walks the same $j + 1 \le b + 1$ nodes
and changes nothing. $\square$

With $p$ threads the walk is (possibly) longer by the deletions of the
others that take place during it. Also, a cut may fail because another one
started since its DeleteMin read the head, and then the next DeleteMin that
walks more than $b$ nodes cuts. The test `engineered_queues.lockfree-pq`
checks the bound of the lemma. Furthermore, each handle counts in
`counts()` its read-modify-writes, those that failed, the nodes walked and
the cuts, by which two queues can be compared on a busy machine without
timing them. The public members of the queue are

```cpp
// declarations of <ADS/concurrent/LockFreePriorityQueue.h>
template< class K , class T , class Less = std::less< K > ,
          reclamation_policy R = FraserEpochs< 64 > >
class LockFreePriorityQueue
{
 public:
 struct Entry
 {
  K key;
  T item;
  };
 struct Counts
 {
  std::uint64_t rmw = 0;
  std::uint64_t failed = 0;
  std::uint64_t walked = 0;
  std::uint64_t cuts = 0;
  };
 class Handle
 {
  public:
  void insert( K k , T x );
  std::optional< Entry > tryDeleteMin( void );
  std::optional< K > tryMinKey( void );
  bool empty( void );
  const Counts & counts( void ) const;
  };
 explicit LockFreePriorityQueue( unsigned offset = 32 ,
                                 std::uint64_t seed = 1 ,
                                 Less less = Less() );
 Handle handle( void );
 unsigned offset( void ) const;
 std::size_t size( void ) const;
 bool empty( void ) const;
 std::size_t prefix( void ) const;
 bool consistent( void ) const;
 const typename R::Domain & domain( void ) const;
 };
```

where `size()`, `empty()`, `prefix()` and `consistent()` of the queue are
called with no operation running, `domain()` gives the counters of the
reclamation, while `empty()` of a handle is
linearizable, as `tryMinKey()`; as in the MultiQueue, the constant
`decrease_key` declares that a key is lowered by a new pair. Each thread
takes a handle, which holds its record of the reclamation:

```cpp
ADS::LockFreePriorityQueue< int , int > Q;  // b = 32
std::vector< std::thread > T;
for( int k = 0 ; k < 4 ; ++k )
 T.emplace_back( [ & , k ]() {
  auto h = Q.handle();
  for( int i = 0 ; i < 100 ; ++i )
   h.insert( 4 * i + k , i );
  } );
for( auto & t : T )
 t.join();
auto h = Q.handle();
while( auto e = h.tryDeleteMin() ) {
 }  // the keys 0, 1, 2, ...
```

<span id="alg-24-13"></span>**Algorithm 24.13.** The insertion and the
DeleteMin of `LockFreePriorityQueue::Handle` ([Lindén and Jonsson
2013](Z-bibliography.md#ref-linden2013), with the test $\mathrm{behind}$
and the bit of a cut of ours); $P$ and $S$ are the predecessors and the
successors at each level, $d( p )$ the mark of $p.\mathit{next}[ 0 ]$, and
$b$ = `offset()`.

--8<-- "generated/LockFreePriorityQueue-insert.pseudo.md"

--8<-- "generated/LockFreePriorityQueue-tryDeleteMin.pseudo.md"

As to the cost, an insertion is the search of a skiplist, $O( \log m )$
expected on $m$ nodes, plus the deleted prefix that its walk of level 0 may
pass, and one CAS per level of its tower, two on average. A DeleteMin walks
the prefix, $O( b )$ nodes on one thread by [Lemma
24.35](24-concurrent.md#lem-24-35), and pays one FAO, plus one cut per $b$
deletions, whose restructure walks, at each level, the nodes of that level
among the $O( b )$ cut off. We remark that the nodes of the prefix are read
by all the DeleteMin and written by none but for the word that each
DeleteMin marks. Indeed, this is the reason of the design: the reads of
lines that nobody writes are "cheap", while a write to the first nodes (as
in the queues that unlink each node) makes the other DeleteMin miss on
them. The FAO on the first unmarked word, however, is still one word
that all the DeleteMin contend for, and at most one of them succeeds per
deletion. With many threads the queue therefore (typically)
serves the DeleteMin one at a time at that word, which the relaxed queue of
[§24.9](24-concurrent.md#sec-24-9) avoids at the price of the order.

## 24.13 Structures of one writer {#sec-24-13}

A worker of a parallel search keeps state that only it changes and that
the others read: its CLOSED set, which the others look up to prune the
states they reach, and the least $f$ of its OPEN list, which bounds the
work of all. A structure of one writer needs no read-modify-write, since
no two threads may want to write the same word (cf.
[§24.2](24-concurrent.md#sec-24-2)), and the two of this section are
built on that remark.

**One writer and many readers.** `SingleWriterFlatTable` is the linear probing
of [§24.8](24-concurrent.md#sec-24-8) with the pairs in the words (one word for
a set, two for a key and a value, each trivially copyable and of at most 8
bytes), filled by one thread. An insertion reads the words from the place of
its key and, at the first free one, stores the value and then the key, the key
by a store with release. A growth fills a vector twice as large while no reader
can see it, and then stores it as the vector in use with release; the old one
is kept for the readers still on it. A lookup is that of `ConcurrentFlatTable`:
it reads the vector in use and the words with acquire, and, when it ends at a
free place, reads the vector in use again and starts over if the table grew
meanwhile. The counters of the threads and the protocol of Dekker of [Lemma
24.16](24-concurrent.md#lem-24-16), i.e., two sequentially consistent
read-modify-writes per insertion, are thus gone, and an insertion is made of
plain loads and stores on x86-64. With `EpochClear` the writer renews a group
out of use when an insertion first reaches it, writing 0 to its words and then
its stamp with release, so that `clear()` takes $O( 1 + c / 2^{|S|} )$
amortized time for $c$ places, as in [§24.8](24-concurrent.md#sec-24-8). Its
public members, but for the variants
that take the hash already computed, are

```cpp
// declarations of <ADS/concurrent/SingleWriterFlatTable.h>
template< class K , class V , class H = DefaultHash< K > ,
          class Eq = std::equal_to< K > , class C = ZeroingClear >
class SingleWriterFlatTable
{
 public:
 explicit SingleWriterFlatTable( std::size_t n = 0 , H h = H() ,
                                 Eq eq = Eq() );
 std::uint64_t hash( const K & k ) const;
 std::pair< V , bool > findOrInsert( const K & k , const V & v );
 bool insert( const K & k , const V & v );
 template< class F >
 bool update( const K & k , F && f )
  requires( valueBytes() > 0 );
 std::optional< V > find( const K & k ) const;
 std::optional< K > findKey( const K & k ) const;
 bool contains( const K & k ) const;
 std::size_t size( void ) const;
 bool empty( void ) const;
 std::size_t capacity( void ) const;
 std::size_t rehashes( void ) const;
 void reserve( std::size_t n );
 void clear( void );
 std::uint64_t epoch( void ) const;
 template< class F >
 void forEach( F && f ) const;
 bool consistent( void ) const;
 };
```

besides `findOrInsertKey( k , h )` of a set, which returns the key held
equal to $k$. One thread at a time, the writer, calls `findOrInsert()`,
`findOrInsertKey()`, `insert()`, `update()`, `reserve()` and `clear()`,
and the role may pass to another thread by any synchronization. Any thread
calls the lookups; `size()` gives the writer its exact count, and the
others a count that the table had since the last `clear()`.

<span id="alg-24-14"></span>**Algorithm 24.14.** The insertion, with the
growth, and the lookup of `SingleWriterFlatTable`; $W$ is the vector in
use, of $2^l$ places, and $n$ the number of the pairs.

--8<-- "generated/SingleWriterFlatTable-findOrInsert.pseudo.md"

--8<-- "generated/SingleWriterFlatTable-find.pseudo.md"

<span id="lem-24-36"></span>**Lemma 24.36.** *Let one thread make all the
insertions, the updates and the growths of a `SingleWriterFlatTable`, and
let any thread make lookups. Then (i) a lookup that reads a key word
$w \ne 0$ reads with it the value stored at its insertion or by a later
update, and everything that the writer wrote before the insertion; (ii) a
lookup of $k$ that reads a free place of the vector $T$ (or a group out of
use) and then $T$ again as the vector in use is linearized at that read,
which no insertion of $k$ happens before; (iii) a vector replaced by a
growth is no longer written, and holds every pair inserted before the
growth. Hence the lookups are wait-free between two growths and start over
at most once per growth.*

*Proof.* For (i), the store of the value and every earlier write of the
writer are sequenced before the store of the key with release, which the
load of the key with acquire synchronizes with; an update stores one
atomic word with release, so that the value read is whole. For (ii), let
the insertion of $k$ into $T$ write the place $j$. The writer found full
the places from that of $k$ to $j - 1$, renewing with `EpochClear` each
group out of use among them (its words, then its stamp with release), and
these writes are sequenced before the store of $k$. If that store happened
before the read of a place $i < j$ of the sequence, the write of $i$ (or of
the stamp of its group) would happen before the read as well, and the
coherence of the reads would forbid reading the free place. If $k$ was
inserted into a later vector, its store follows the store of that vector
as the one in use, and if it happened before the read of $i$, it would
happen before the second read of the vector in use, which then could not
read $T$. For (iii), the writer writes only the vector in use, and the new
one before it is published, after the copy has read every pair of the old
one; the vectors replaced are freed only by `clear()` or by the
destruction, which run with no reader. A lookup restarts only when it
reads a vector other than the one it searched, i.e., once per growth.
$\square$

The insertions of one writer thus cost the loads of their probe and one or
two stores, against the two sequentially consistent read-modify-writes on
the counter of a thread of `ConcurrentFlatTable`, which several writers
need (cf. [Lemma 24.16](24-concurrent.md#lem-24-16)). The price is that the
table has one writer:
the threads of a search keep one table each, and a thread that looks for
a state reads the table of the worker that may hold it.

**A board of least keys.** `MinBoard< K >` keeps $p$ keys, one per thread,
each in an atomic word on a line of cache that no other slot shares. `publish(
i , k )`,
called by the owner of the slot $i$ only, reads the slot and stores $k$
only if it differs, both relaxed; a worker whose key stays thus leaves
its line shared in the caches of the readers. `min()` reads the $p$
slots, relaxed, and returns the least key read ([Algorithm
24.15](24-concurrent.md#alg-24-15)).

<span id="alg-24-15"></span>**Algorithm 24.15.** The publish of the
owner of the slot $i$ and the least key of a `MinBoard` of $p$ slots
$S$.

--8<-- "generated/MinBoard-publish.pseudo.md"

--8<-- "generated/MinBoard-min.pseudo.md"

Its public members are

```cpp
// declarations of <ADS/concurrent/MinBoard.h>
template< class K >
 requires( std::totally_ordered< K > && std::is_trivially_copyable_v< K > )
class MinBoard
{
 public:
 explicit MinBoard( std::size_t p , K k = std::numeric_limits< K >::max() );
 std::size_t size( void ) const;
 void publish( std::size_t i , K k );
 bool raise( std::size_t i , K k );
 K at( std::size_t i ) const;
 K min( void ) const;
 std::optional< K > consistentMin( void ) const;
 std::uint64_t raises( void ) const;
 void reset( K k = std::numeric_limits< K >::max() );
 };
```

where `raise()`, `consistentMin()` and `raises()` (since 0.2.0) are those of
the slots that also grow, treated with the pools in
[§24.16](24-concurrent.md#sec-24-16), and a key that no atomic word holds
without a lock is kept, since 0.2.0, in plain slots under one lock of the
board (`lockFree` false), where every operation takes the lock and `min()`
is the exact least key at that moment.

<span id="lem-24-37"></span>**Lemma 24.37.** *Let each slot of a
`MinBoard` be written by its owner only. Then (i) a read of the slot $i$
reads a key published there (or the initial one), not older in the order
of the publishes of $i$ than any publish of $i$ that happens before the
read, and two reads of $i$ by one thread never read the second older than
the first; (ii) `min()` returns $\min_i x_i$ of keys $x_i$ so read, one
per slot, which need not be the least key of the board at any instant;
(iii) if the keys published in each slot never increase, the value
returned lies between the least key of the board at the end of the call
and the least of the keys published before the call (those whose publish
happens before it), and the values returned to one thread never increase.*

*Proof.* (i) is the coherence of the atomic objects of C++, which holds
for relaxed accesses, with the publishes of a slot made in the program
order of its owner; a publish that skips its store finds the key already
there, and leaves the slot as if it had stored it. (ii) holds since
`min()` reads each slot once, at different times. For (iii), with the keys
of each slot never increasing, a key read is at most the last one
published before the call, by (i), and at least the key that the slot
holds at the end of the call; the minimum over the slots keeps both
bounds, and two calls by one thread read each slot in the order of its
publishes. $\square$

The board orders no other access: a thread that reads $k$ in a slot is not
thereby ordered after the writes that the owner made before publishing $k$,
which need a separate synchronization, and it uses the board as a bound
only,
e.g., the least $f$ of the workers below which a search may prune. A
publish costs a load of a line that the owner holds, and a store only
when the key changes; `min()` costs $p$ loads of lines that only their
owners write.

## 24.14 The reclamation of the memory of the nodes {#sec-24-14}

We now turn to the structures of nodes that any thread may unlink: the
stack of [Treiber 1986](Z-bibliography.md#ref-treiber1986), the queue of
[Michael and Scott 1996](Z-bibliography.md#ref-michael1996) and the
skiplist of [§24.12](24-concurrent.md#sec-24-12). In them a thread that
has unlinked a node cannot free it at once, since another thread may have
reached it just before and may still read it. The queues of the earlier
sections avoid the problem by construction (the blocks of `MPSCQueue` and
`MPSCInbox` go back to their lane, and the places of `MPMCQueue` are
never freed), while `WorkStealingDeque` and `ConcurrentFlatTable` keep the
vectors they replace until they are destroyed, which costs less than the
vector in use. A list of nodes, however, may hold any number of them over
time (typically, far more than it holds at once), and it needs a
*reclamation*. We say that a node is *retired* when
the thread that unlinked it hands it over, and the reclamation frees it
once no thread may still hold it. Note that the reclamation also removes
the ABA problem of [§24.1](24-concurrent.md#sec-24-1) from these
structures: a node that is protected is not freed, and therefore it is not
allocated again and linked anew while a compare-and-swap may still expect
it (cf. [Lemma 24.41](24-concurrent.md#lem-24-41)).

The reclamations of `Reclaim.h` (since 0.2.0) are *policies*, i.e., parameters
of the template of a structure. They are `FraserEpochs< R >`, the epochs of
[Fraser 2004](Z-bibliography.md#ref-fraser2004), and `HazardPointers`, the
hazard pointers of [Michael 2004](Z-bibliography.md#ref-michael2004). A policy
gives a domain, records and guards. The *domain* is the state that the threads
of one structure share; the structure owns it, and its destructor frees the
nodes still retired. The *record* of a thread on the domain (`Local< K >`, with
$K$ slots under the hazard pointers) is held by the handle of the thread. The
*guard* is the span of one operation on a record, and its `protect( i , s )`
reads the pointer of the atomic $s$ and keeps the node it reaches from being
freed. A node derives from `Retirable`, the link by which it waits in a list of
the retired, together with the function that frees it. Under the epochs a guard
protects all the nodes that its operation reaches (`kRegions` is true), whereas
under the hazard pointers it protects only the node in each of its $K$ slots,
the last one that `protect()` read into the slot. The hazard pointers therefore
do not fit a structure whose walk goes on from a node that may have been
retired, as the walk of the deleted prefix of the skiplist does, and
`LockFreePriorityQueue` refuses them when compiling. The default of the
skiplist (cf. [§24.12](24-concurrent.md#sec-24-12)), of the stack and of the
queue is `FraserEpochs< 64 >`. In all three, the
structure frees the nodes still in it and the domain those retired, and no
node is leaked.

Throughout the section we say that a sequentially consistent write $u$
*unlinks* a node $x$ when no thread reaches $x$ by a read that follows $u$
in the total order $S$ of [§24.1](24-concurrent.md#sec-24-1). In the stack,
$u$ is the compare-and-swap of the pop that swings the top past $x$, which
is never linked again. In the queue, it is the compare-and-swap of the
dequeue that swings the head past $x$. In the skiplist, it is the last
compare-and-swap of the cut of $x$ and of its restructure, by [Lemma
24.33](24-concurrent.md#lem-24-33) (iv). A node is retired after $u$ by the
thread of $u$, and the reads by which a thread reaches a node are all
sequentially consistent (the `protect()` of the policies, and the reads
`kWalk` of the skiplist); we recall that on x86-64 these are the plain
loads of an acquire, and on AArch64 the same `ldar`. Since 0.2.0 the
reclamations also accept an unlink $u$ of any order (e.g., a
compare-and-swap with `acq_rel`, in a structure of the client): a read
then follows $u$ when it reads the value of $u$, or a later one, of its
word, and the proofs below cover the case through the fences that the
reclamations run before they read the guards.

**The epochs.** The domain keeps an epoch $E$, from 2, and a list of
records. A record announces $2 e + 1$ while its thread runs a guard of the
epoch $e$, and 0 otherwise; it is pushed on the list by a sequentially
consistent compare-and-swap, and it may be given back by its thread and
taken by another, but it is freed only with the domain. A guard reads $E$
and makes its announce by a sequentially consistent exchange, before its
thread reads the structure. A node retired waits in one of three lists of
its record, the *limbo* of its *label* modulo 3. The thread of the record
frees it at the start of a later guard, or when the limbo of the same
residue receives a node of a newer label.

Under `FraserEpochs< R >` the label of a node is $E$, read after its
unlink, and the node is freed once its thread reads $E \ge \ell + 2$ for
the label $\ell$. Since 0.2.0 the label is not read at each retirement: the
nodes retired wait in a list of the record without a label, and once
$\min( R , 64 )$ of them are there (`kSeal`), or when the record is given
back, the thread
runs a sequentially consistent fence, reads $E$ and gives that label to
all of them (the *seal*), as the bags of the epochs of
[Fraser 2004](Z-bibliography.md#ref-fraser2004) do. The fence costs once
per `kSeal` nodes, and it lets the unlink have any order, e.g., a
compare-and-swap with `acq_rel`, as [Lemma 24.38](24-concurrent.md#lem-24-38)
shows; up to `kSeal` - 1 nodes wait for their label, which adds them to
the bound of the nodes waiting. The seal is never larger than $R$, since
a node not yet labelled cannot be freed by the attempt that follows it:
with $R = 1$ each retirement is sealed at once, without the list of the
nodes waiting, and costs a fence more than before 0.2.0 (one instruction:
a push and a pop of `LockFreeStack` on one thread execute 300
instructions in both versions, under callgrind), while under the default
$R = 64$ they execute 304 instead of 313, since the label is read once per
64 nodes. A guard that ends after $R$ retirements of its record
since the last attempt reads all the records, and raises $E$ by a CAS from
$e$ to $e + 1$ if no record announces an odd value other than $2 e + 1$.
With $R = 1$ the attempt follows each retirement (in
`LockFreePriorityQueue`, in which only a cut retires, each cut), and the
read of all the $N$ records is paid at each one; a larger $R$ shares it
among $R$ retirements, at the price of more nodes waiting.

<span id="alg-24-16"></span>**Algorithm 24.16.** The retirement of a node
and the guard of an operation under the epochs of `EpochDomain`
(`Local::retire()`, and the constructor and the destructor of
`Local::Guard`).

--8<-- "generated/EpochReclaim-EpochDomain-retire.pseudo.md"

--8<-- "generated/EpochReclaim-EpochDomain-enter.pseudo.md"

<span id="lem-24-38"></span>**Lemma 24.38.** *Under `FraserEpochs< R >`,
let a node $x$ be unlinked by $u$ and retired with the label $\ell$, and
let a guard $g$ reach $x$. Then $x$ is not freed before $g$ ends.*

*Proof.* The reads of $g$ follow its announce in the order of its thread,
and hence in $S$. If the announce followed $u$ in $S$, so would the read by
which $g$ reaches $x$, against the definition of $u$; thus the announce
precedes $u$, which precedes the fence $f$ of the seal of $x$ (sequenced
after $u$) and the read of $E = \ell$ after $f$. When $u$ is not
sequentially consistent, the read $r$ by which $g$ reaches $x$ reads a
value of its word older than $u$ in the order of its modifications; since
$u$ is sequenced before $f$, the rules of the fences of
[§24.1](24-concurrent.md#sec-24-1) put $r$ before $f$ in $S$, and the
announce, which precedes $r$, precedes $f$ and the read of $E$ all the
same. The read of $E$ by which $g$ made its announce $2 a + 1$ precedes the
announce, and therefore $a \le \ell$. The CAS that raises $E$ to $\ell + 2$
follows a scan of the records that read $E = \ell + 1$, after the CAS from
$\ell$ to $\ell + 1$, which follows in $S$ the read of $E = \ell$. The scan
reads the first record after it, hence after the push of the record of $g$
(which precedes the announce of $g$); it therefore reaches that record and
reads the announce of $g$ or a later value of it. Since
$2 a + 1 \ne 2 ( \ell + 1 ) + 1$, the scan finds an older announce, and it
does not raise $E$ while $g$ is open. Finally, a node of the label $\ell$
is freed only by a guard or by a retirement that reads $E \ge \ell + 2$,
and none does so before $g$ ends. $\square$

The epochs are thus blocking. Indeed, a thread stopped inside a guard keeps
$E$ from growing past its epoch plus 1, and all the nodes retired
afterwards from being freed, while the operations of the other threads go
on. The nodes waiting then grow without bound (the test
`engineered_queues.hazard-pointers-stalled` shows it), and they are freed
once the thread leaves its guard.

**The hazard pointers.** The domain of `HazardPointers` keeps a list of
*slots* and a list of *bins*. A slot is a word that holds a node protected
by its thread, or nil, and a bin is the list of the nodes retired by one
thread; both are pushed by a sequentially consistent compare-and-swap,
given back and taken again, and freed only with the domain, and we write
$H$ for the number of the slots made so far. A guard protects the node
reached by the atomic $s$ in its slot $h$ by reading $p$ from $s$, writing
$p$ in $h$ and reading $s$ again, until the two reads agree; the write and
the second read are sequentially consistent. A node retired goes into the
bin of its thread. When the bin holds $2 H + 64$ nodes, the thread reads
all the slots into a vector, sorts it, and frees each node of its bin that
the vector does not hold (the *scan*). The same domain, as a static object
of the program (`HazardDomain::global()`), serves the interface of
`std::hazard_pointer` of C++26: there `retire()` puts the object into the
bin of its thread, which the thread keeps in its thread-local storage and
gives back, after a scan, when it ends.

That interface mirrors the one that C++26 adopted from the proposal P2530 of
WG21 ([Michael et al. 2023](Z-bibliography.md#ref-michael2023))
(`hazard_pointer_obj_base`, `make_hazard_pointer()`, `protect()`,
`try_protect()`, `reset_protection()` and `retire()`, with the same semantics),
so that a program written on it changes the namespace and nothing else. We
remark that ADS will move onto `std::hazard_pointer` once the compilers that it
supports ship it in their libraries, which none of them does yet. It will then
keep its own domain only for what the standard does not have, i.e., the domain
owned by a structure through the policy `HazardPointers`, with the records of
its handles.

<span id="alg-24-17"></span>**Algorithm 24.17.** The protection of a
node and the retirement with the scan under the hazard pointers
(`hazard_pointer::protect()`, which is also the `protect()` of a guard,
and `Local::retire()` of `HazardDomain`).

--8<-- "generated/HazardPointer-hazard_pointer-protect.pseudo.md"

--8<-- "generated/HazardPointer-HazardDomain-retire.pseudo.md"

<span id="lem-24-39"></span>**Lemma 24.39.** *Let a thread write $x$ in
its slot $h$ by the store $s$, and then make a read $r$ that precedes the
write $u$ that unlinks $x$ (in $S$, or, when $u$ is not sequentially
consistent, by reading a value of the word of $u$ older than $u$), after
which $x$ is retired. Then no scan frees $x$ before $h$ is written again.*

*Proof.* The store $s$ precedes $r$ in $S$, being sequenced before it. A
scan begins with a sequentially consistent fence $f$ (since 0.2.0), and
$u$ happens before each $f$ that may free $x$: the scans of the thread
that retired $x$ are sequenced after $u$, and those of a thread that took
its bin later follow the release of the bin, which their acquire read.
Hence $r$ precedes $f$ in $S$: directly if $u$ is sequentially consistent,
and otherwise by the rule of the fences of
[§24.1](24-concurrent.md#sec-24-1), since $r$ reads a value older than $u$
and $u$ happens before $f$. Thus $s$ precedes $f$, and so do the reads of
the scan after $f$. Such a scan reads the first slot after $s$ in $S$, and
hence after the push of $h$, which precedes $s$; it therefore reaches $h$,
and reads it after $s$. A sequentially consistent read that preceded a
write in the order of the modifications of its word would precede it in
$S$ too; thus the scan reads the value of $s$ or a later one. As long as
$h$ is not written again, the vector of the scan holds $x$, and the scan
keeps it. $\square$

In `protect()` the read $r$ is the second read of $s$, which returns $x$.
In the stack and in the queue, $s$ never holds $x$ again once $u$ has
swung it, and $r$ therefore precedes $u$. In the dequeue of the queue, the
successor $n$ of the head $h$ is protected by reading $h.\mathit{next}$,
which may still hold $n$ after $n$ has been retired. There $r$ is the read
of the head that returns $h$ again: it precedes the compare-and-swap from
$h$ to $n$, and hence the one that unlinks $n$.

<span id="lem-24-40"></span>**Lemma 24.40.** *Let no deleter retire, and
let the vector of each scan fit in memory. Then, between two operations of
its thread, each bin holds fewer than $2 H + 64$ nodes, where $H$ is the
number of the slots made so far. Hence fewer than $B ( 2 H + 64 )$ nodes of
$B$ bins wait to be freed, whatever the other threads do (a stopped one
included). Each scan frees at least $H + 64$ nodes in
$O( H \log H )$ time, i.e., in $O( \log H )$ per node freed.*

*Proof.* The count $H$ grows by 1 before each slot is pushed, and a scan
thus reads at most $H$ slots. A retirement adds one node to its bin, and
scans it if the bin then holds at least $2 H' + 64$ nodes, for the count
$H' \le H$ that it read. The scan keeps only the nodes whose address the
vector holds, at most one per slot read (the addresses of distinct nodes
alive are distinct), and hence at most $H$ nodes, fewer than $2 H + 64$. A
bin changes only by the retirements and the scans of the thread that holds
it, and $H$ only grows; hence the bound holds after each retirement, and
the sum follows (a bin given back keeps at most $H$ nodes after the scan of
its release, for the next thread that takes it). Finally, a scan that
starts from $2 H' + 64$ nodes and keeps at most $H'$ frees at least
$H' + 64$ of them, after reading $H'$ slots, sorting them and making one
binary search per node, i.e., in $O( H' \log H' )$ time. $\square$

The hazard pointers are therefore lock-free. A thread stopped anywhere (even
between the write of its slot and the second read) keeps at most the $K$ nodes
of its slots and the nodes of its bin from being freed. The price is a
sequentially consistent write per node protected (an exchange on x86-64), where
a guard of the epochs pays one per operation, plus the scans of all the slots.

**The stack and the queue.** `LockFreeStack` (since 0.2.0) is the stack of
Treiber. A push links a new node above the top it read, by a CAS of the top; a
pop protects the top $t$, swings the top from $t$ to the successor of $t$,
moves the item out of $t$ and retires it. `LockFreeQueue` (since 0.2.0) is the
queue of Michael and Scott, with a dummy node first. An enqueue protects the
tail $t$, links its node after $t$ by a CAS of $t.\mathit{next}$ from nil, and
swings the tail to it; a thread that finds the tail behind the last node
swings it first. A dequeue protects the head $h$ in its slot 0 and the
successor $n$ in its slot 1, and reads the head again. It then swings the
tail first if the tail is $h$; otherwise it swings the head from $h$ to $n$,
moves the item out of $n$ (now the dummy) and retires $h$.

<span id="alg-24-18"></span>**Algorithm 24.18.** The push and the pop of
`LockFreeStack::Handle`, where $\mathrm{protect}$ and $\mathrm{retire}$
are those of the policy.

--8<-- "generated/LockFreeStack-push.pseudo.md"

--8<-- "generated/LockFreeStack-tryPop.pseudo.md"

<span id="alg-24-19"></span>**Algorithm 24.19.** The enqueue and the
dequeue of `LockFreeQueue::Handle`, with the slots 0 and 1 of the policy.

--8<-- "generated/LockFreeQueue-enqueue.pseudo.md"

--8<-- "generated/LockFreeQueue-tryDequeue.pseudo.md"

<span id="lem-24-41"></span>**Lemma 24.41.** *Under either policy, a
pop of `LockFreeStack` whose compare-and-swap succeeds from
$t$ writes the successor that $t$ had when it was pushed, and $t$ is the
top at that moment. Hence the stack is linearizable: a push at its
compare-and-swap, and a pop at its compare-and-swap or, when it finds the
stack empty, at its read of the top.*

*Proof.* The pop protected $t$ by a read of the top that returned $t$ after the
write of its slot, or inside its guard. By [Lemma
24.39](24-concurrent.md#lem-24-39) (the top never holds $t$ again once a pop
has swung it), or by [Lemma 24.38](24-concurrent.md#lem-24-38), $t$ is not
freed before the pop ends. A node not freed is not allocated again, and a push
always links a new node; hence the top equals $t$ at the CAS only if no pop has
swung it from $t$ since $t$ was pushed. Also, $t.\mathit{next}$ is written
once, before the push, and it is still the node below $t$. The operations then
act on the sequence of the nodes from the top as the push and the pop of a
stack. $\square$

<span id="lem-24-42"></span>**Lemma 24.42.** *In `LockFreeQueue`, under
either policy, (i) the head never passes the tail, and the
node of the tail is therefore never retired while it is the tail; (ii) the
node whose item a dequeue moves out is touched by no other dequeue until
it is retired. The queue is linearizable: an enqueue at the
compare-and-swap that links its node, and a dequeue at the one that swings
the head or, when it finds the queue empty, at its read of a nil
successor.*

*Proof.* (i) A dequeue swings the head from $h$ only after reading the tail
different from $h$, which it reads after the head $h$, while the head was at
$h$ and the tail at or after it. The tail only moves forward, and the head thus
moves to $n$, at or before the tail; the node of the tail is retired only after
the head has passed it, hence after the tail has. (ii) After the CAS from $h$
to $n$, $n$ is the dummy, whose item no dequeue reads. It is retired only by
the dequeue that swings the head past it, and then the guard of the first
dequeue still protects it, by [Lemma 24.39](24-concurrent.md#lem-24-39) (with
the reads of the head discussed above) or by [Lemma
24.38](24-concurrent.md#lem-24-38). As in the stack, a protected node is not
allocated again, and the CAS of the head, of the tail and of the successors
find the nodes that they read; the linearizability is then that of [Michael and
Scott 1996](Z-bibliography.md#ref-michael1996). $\square$

Both structures are lock-free but for the allocation of a node per push
and for the reclamation, which is blocking under the epochs. Each thread
uses them through a handle, which holds its record of the policy:

```cpp
// declarations of <ADS/concurrent/LockFreeQueue.h>
//                 <ADS/concurrent/LockFreeStack.h>
template< class T , reclamation_policy R = FraserEpochs< 64 > >
class LockFreeQueue
{
 public:
 class Handle
 {
  public:
  void enqueue( T x );
  std::optional< T > tryDequeue( void );
  };
 LockFreeQueue( void );
 Handle handle( void );
 std::size_t size( void ) const;
 bool empty( void ) const;
 const Domain & domain( void ) const;
 };
template< class T , reclamation_policy R = FraserEpochs< 64 > >
class LockFreeStack
{
 public:
 class Handle
 {
  public:
  void push( T x );
  std::optional< T > tryPop( void );
  };
 LockFreeStack( void ) = default;
 Handle handle( void );
 std::size_t size( void ) const;
 bool empty( void ) const;
 const Domain & domain( void ) const;
 };
```

where `size()` and `empty()` of the structure are called with no operation
running, and `domain()` gives the counters of the reclamation (among them
`pending()`, the number of the nodes retired that wait to be freed). The
policies are interchangeable:

```cpp
ADS::LockFreeQueue< int , ADS::HazardPointers > Q;
std::vector< std::thread > T;
for( int k = 0 ; k < 4 ; ++k )
 T.emplace_back( [ & , k ]() {
  auto h = Q.handle();
  for( int i = 0 ; i < 100 ; ++i ) {
   h.enqueue( 4 * i + k );
   ( void )h.tryDequeue();
   }
  } );
for( auto & t : T )
 t.join();
// fewer than B ( 2 H + 64 ) nodes wait, by Lemma 24.40
std::size_t waiting = Q.domain().pending();
```

The interface of C++26, on the domain of the program, is that of
`std::hazard_pointer`:

```cpp
// declarations of <ADS/concurrent/HazardPointer.h>
class hazard_pointer
{
 public:
 hazard_pointer( void ) noexcept = default;
 bool empty( void ) const noexcept;
 template< class T >
 T * protect( const std::atomic< T * > & src ) noexcept;
 template< class T >
 bool try_protect( T *& ptr , const std::atomic< T * > & src ) noexcept;
 template< class T >
 void reset_protection( const T * ptr ) noexcept;
 void reset_protection( std::nullptr_t = nullptr ) noexcept;
 void swap( hazard_pointer & o ) noexcept;
 };
hazard_pointer make_hazard_pointer( void );
template< class T , class D = std::default_delete< T > >
class hazard_pointer_obj_base
{
 public:
 void retire( D d = D() ) noexcept;
 };
```

As to the costs, the benchmark `concurrent` measures them (case `reclaim`)
against the queue of Michael and Scott of xenium, under its hazard pointers,
its epochs and its DEBRA, and against `boost::lockfree::queue`, which keeps its
nodes on a free list and frees none. We expect the epochs to be (somewhat)
faster when no thread stops, since a guard pays one exchange per operation. The
hazard pointers pay one exchange per node protected (two per dequeue) and the
scans; however, they are the only choice when a thread may stop inside an
operation and the memory must stay bounded. Under `FraserEpochs< 1 >` the stack
and the queue read all the records at each pop, and their default $R = 64$
amortizes that read at the price of more nodes waiting.

## 24.15 An ordered map under optimistic locks {#sec-24-15}

The hash tables of [§24.7](24-concurrent.md#sec-24-7) and
[§24.8](24-concurrent.md#sec-24-8) answer the lookups of one key. An index
shared by threads, however, must also give the least key not smaller than a
given one, and for the pairs of a range in the order of their keys (e.g., the
scans of the mix E of YCSB), which a table cannot give without reading all its
places. Three designs of a concurrent ordered map stand out in the literature.
The skiplists without locks ([Fraser 2004](Z-bibliography.md#ref-fraser2004)),
or with the locks of the lazy skiplist of [Herlihy et al.
2007](Z-bibliography.md#ref-herlihy2007), on which `folly::ConcurrentSkipList`
and `tbb::concurrent_map` are built, make a lookup visit about $\log_2 m$ nodes
of $m$ pairs, each node on a line of its own and reached through a pointer read
just before. The misses of a search thus follow one another, and a scan,
moreover, reads one line per pair. The B+-trees with *optimistic lock coupling*
(OLC) of [Leis et al. 2016](Z-bibliography.md#ref-leis2016) and [Leis et al.
2019](Z-bibliography.md#ref-leis2019), whose readers write no shared word,
visit instead $\log_{C} m$ nodes of a few lines each (with $C$ the pairs of a
node), and their scans read consecutive pairs. In the comparison of the indexes
in main memory of [Wang et al. 2018](Z-bibliography.md#ref-wang2018) the
B+-tree with OLC and the radix tree with OLC were the fastest, ahead of the
Bw-tree, of the skiplists and of Masstree, on the mixes of YCSB. The
elimination (a,b)-tree of [Srivastava and Brown
2022](Z-bibliography.md#ref-srivastava2022) is a tree of the same kind, with
unsorted leaves, in which an insertion and an erasure of the same key that meet
at a leaf cancel each other. It gains over the tree with OLC when the updates
concentrate on a few keys, and is about as fast otherwise. We therefore realize
the B+-tree with OLC, which serves any key with a strict weak order. We do not
make concurrent the radix tree of [§7.10](07-dictionary.md#sec-7-10)
(`AdaptiveRadixTree`), whose keys are strings of bytes compared in their binary
order, and whose four kinds of node would each need a version and a protocol of
their own. The elimination of Srivastava and Brown could be added on top of the
leaves of the tree, if the benchmarks on skewed keys called for it, and so
could the splits driven by contention of [Alhomssi and Leis
2021](Z-bibliography.md#ref-alhomssi2021), which split a node where the
upgrades fail often, and whose merges keep the nodes full; both pay off when
the updates concentrate on a few keys, unlike those on the uniform keys of the
mixes of YCSB ([Cooper et al. 2010](Z-bibliography.md#ref-cooper2010)).

`ConcurrentBTreeMap` (since 0.2.0) has the layout of `BTreeMap` (cf.
[§8.11](08-tree.md#sec-8-11)): the pairs are in the leaves, sorted, up to $L$
in a leaf, the keys in one array and the values in another; an internal node
holds up to $I$ keys and one child more, the child $c[ i ]$ having the keys in
$( k[ i - 1 ] , k[ i ] ]$, and all the leaves are at one depth. Each leaf
moreover points to the leaf of the next range, the link of the B-link trees of
[Lehman and Yao 1981](Z-bibliography.md#ref-lehman1981) kept here among the
leaves only, as among the border nodes of Masstree ([Mao et al.
2012](Z-bibliography.md#ref-mao2012)); a scan thus passes from a leaf to the
next one without descending from the root again, whereas the scan of the code
of Leis et al. stops at the end of the leaf of its first key. $L$ and $I$ come
from the bytes $B$ of a node, 4096 by default (a page, as in the code of Leis
et al. and in LeanStore, [Leis et al. 2018](Z-bibliography.md#ref-leis2018)),
of which 40 are a header with the link of a leaf (or the last child of an
internal node); with $|K|$, $|V|$ and $|P|$ the bytes of a key, of a value
and of a pointer, one has

$$
L = \min\Bigl\{ 255 , \max\Bigl\{ 4 , \Bigl\lfloor \frac{ B - 40 }{ |K| + |V| }
\Bigr\rfloor \Bigr\} \Bigr\} , \qquad I = \min\Bigl\{ 255 , \max\Bigl\{ 4 ,
\Bigl\lfloor \frac{ B - 40 }{ |K| + |P| } \Bigr\rfloor \Bigr\} \Bigr\} ,
\tag{24.13}
$$

which gives $L = I = 253$ for keys and values of 64 bits, and, by (24.14)
below, a tree of $4 \cdot 10^6$ pairs of 3 levels, one or two fewer than with
nodes of 1024 bytes, each of them a node that a lookup may find out of the
cache. A node of a page, however, holds its keys on 32 lines, and a plain
binary search would wait for the memory at each of its first 5 steps. The
search of `place()` is therefore the one without branches of [Khuong and Morin
2017](Z-bibliography.md#ref-khuong2017), which prefetches the two places that
its next step may probe before it reads the place of the current one. Two
consecutive steps thus share the wait of a line (cf. the prefetch of whole
nodes of [Chen et al. 2001](Z-bibliography.md#ref-chen2001), restricted here to
the lines that the search may read). In a leaf it also prefetches, once the
places left fit in a line of keys, the values of the two ends of those places,
and the read of the value found then overlaps the last steps of the search.
Both prefetches are those of `Prefetch.h`, and do nothing when ADS is built
without Highway. Each node has a *version*, a word of 64 bits whose bit 1 is
the lock of the node, whose bit 0 marks the node *obsolete*, i.e., unlinked
from the tree, and whose upper bits count the times the node was unlocked. Each
field of a node is an atomic word, and the keys and the values are therefore
trivially copyable, with atomic words free of locks (8 bytes at most on the
usual processors), since a reader copies them out of a node that a writer may
be changing. A thread reads a node *optimistically*: it reads the version,
waiting while the lock is held and starting the operation over if the node is
obsolete, then the fields it needs, by loads with acquire, and then the version
again (a *check*), by a sequentially consistent load. A writer takes the lock
by a compare-and-swap of the version from the value it read (an *upgrade*),
writes the fields by stores with release, and lets the lock go by adding 2 to
the version (by 3, when the node is now obsolete). This addition clears the
lock and raises the count at once. This is the seqlock of [Boehm
2012](Z-bibliography.md#ref-boehm2012), in which the stores with release and
the loads with acquire take the place of the fences, which the sanitizer of
threads does not model. [Figure 24.13](24-concurrent.md#fig-24-13) shows the
versions of the nodes and the links of the leaves of a small tree.

![Figure 24.13. A `ConcurrentBTreeMap` with $L = I = 4$: the version of a node (above, left), whose bit 1 is the lock and whose bit 0 marks the node obsolete; an internal node of two keys and its three leaves, each node with its version, the leaves linked in the order of their ranges. A scan from 25 copies the run of the second leaf, checks the version 8 of the leaf, follows its link to the third leaf (in violet) and copies its first run there.](../figures/concurrent-btree.svg){#fig-24-13}

<span id="lem-24-43"></span>**Lemma 24.43.** *Let a thread read the
version $v$ of a node $n$ with the lock clear, then some fields of $n$, and
then the version of $n$ again, and let the second read give $v$. Then each
field read has the value that it had when the version of $n$ became $v$,
i.e., the values read are those of one state of $n$, which held from the
write of $v$ to the next upgrade of $n$.*

*Proof.* The version of a node only grows (an upgrade adds 2, an unlock 2 or
3), and therefore a read that gives $v$ again follows no upgrade of $n$ made
after $v$ in the order of the modifications of the version. Each write of a
field of $n$ in the tree is a store with release made by a thread that holds
the lock, between its upgrade and its unlock (a node not yet linked is written
by its maker alone, before the store with release that links it, and read only
after a load with acquire of that link). Let a field read give the value of a
store made under a lock taken after $v$. Then the load with acquire of the
reader would synchronize with that store, and the upgrade would happen before
the second read of the version; by the coherence of the version, that read
would give the upgrade or a later value, instead of $v$. Conversely, the first
read of the version, with acquire, gives the value $v$ written by an unlock (or
the initial 0), which is a write with release sequenced after the stores of its
thread. Hence each field read gives the last value written to it before $v$, or
a later one, and a later one is excluded above. $\square$

The operations rest on this lemma through two rules. A descent reads the child
of a node, checks the node before it reads the version of the child, and checks
it again afterwards (the *coupling*); thus the child it reaches was the child
of its key in the state checked. A modification upgrades from the version it
read, and hence it changes the node in the state it saw, or else starts over.
An insertion splits on its way down each full node it meets, with the lock of
the node and of its parent, which has room since it was not full when the
descent passed it, as in [Leis et al. 2016](Z-bibliography.md#ref-leis2016). A
full root splits with its own lock, and a new root above it. The paper leaves
the erasures to the leaves, so that its tree never shrinks. Our erasure,
instead, merges on its way down, as the insertion splits. When it meets a child
with fewer than $\lfloor C / 4 \rfloor$ keys (with $C$ the capacity of the
child), and the node has a sibling for it, it locks the node, the child and the
sibling, from the left. It then either moves the right one into the left one,
if their keys (with the separator of the parent, for internal nodes) fit in $3
C / 4$, or shares them evenly between the two, and starts over; a root with no
key, and therefore one child, gives way to its child. The node merged away and
the root replaced are unlocked as obsolete and *retired*, i.e., handed to the
reclamation below. No thread waits for a lock while it holds one: a thread
waits only in the first read of a version, before it takes any lock, and every
lock is taken by an upgrade, which fails at once if the node changed.
[Algorithm 24.20](24-concurrent.md#alg-24-20) gives the insertion, the erasure,
the least key not smaller than a given one and the scan.

We write the *range* of a node for the keys that the path from the root
gives it: the root has all the keys, and the child $c[ i ]$ of a node of
range $R$ has $R \cap ( k[ i - 1 ] , k[ i ] ]$, with $k[ - 1 ] = - \infty$
and $k[ |n| ] = + \infty$, where $|n|$ is the number of the keys of $n$.

<span id="lem-24-44"></span>**Lemma 24.44.** *In every state in which no
node is locked, (i) the keys of each node of the tree increase, an
internal node of $j$ keys has $j + 1$ children, and all the leaves are at
one depth; (ii) each key of a node lies in its range, the ranges of the
leaves partition the keys, and the link of each leaf is the leaf of the next
range, nil for the last; (iii) the range of a node changes only by a split, a
merge, a share or a replacement of the root, each of which locks the node, or
its parent and the node, while it changes the fields that define the range,
and the link of a leaf changes only by a split or a merge of that leaf, under
its lock.*

*Proof.* The fields of the nodes in the tree change only under their locks, and
an operation that changes several nodes locks them all first. (i) and (ii) hold
for the leaf alone of the empty map, and each change keeps them. An insertion
or an erasure in a leaf puts or takes a key at its place, found in the state
locked (cf. [Lemma 24.43](24-concurrent.md#lem-24-43) and its descent below),
and within the range of the leaf. A split of a node of $j$ keys keeps the first
$\lceil j / 2 \rceil$ in a leaf (the first $\lfloor j / 2 \rfloor$ in an
internal node, whose next key goes up), and moves the rest to the new node. It
puts in the parent, right after the node, the greatest key left in a leaf (the
key that goes up, for an internal node) and the new node. The two ranges are
then the two parts of the old one, and a leaf that splits gives its link to the
new leaf and links to it. A merge moves the pairs of the right node to the end
of the left one (with the separator in between, for internal nodes) and drops
the separator and the right child from the parent; the left node thus takes the
union of the two ranges. The two nodes are consecutive children of one parent,
and hence the right leaf is the next of the left one, which takes its link. A
share redistributes the keys of the two and sets the separator between them,
and leaves the links as they were. A root of one child gives way to it, which
has the range of all the keys already. None of these changes the depth of a
leaf but the new root and its replacement, which change all of them by one. As
to (iii), the range of a node is defined by the keys of its ancestors around
its path. The only writes of these keys are the four changes listed, made by a
thread that holds the lock of the node (a split, a merge or a share of it and
of a sibling) or of the node and of its parent; a split of the parent of a node
moves the node to a new parent with the keys around it, and leaves its range as
it was. $\square$

<span id="lem-24-45"></span>**Lemma 24.45.** *Let a descent for the key $x$
reach the leaf $l$, whose version it read as $w$, and let a later check of
$l$ give $w$. Then at that check $l$ is in the tree, and its range holds $x$
(the least key above $x$, in a strict descent). Let a thread read the link
$l'$ of a leaf $l$ of version $w$, then the version $w'$ of $l'$, and then
$w$ again, and let a later check of $l'$ give $w'$; then at the check of $l$
the leaf $l'$ is the leaf of the range next to that of $l$, and it keeps that
range up to the check of $l'$.*

*Proof.* At the root, the descent reads the root, its version $v$, and the root
again, which gives the same node; hence the node was the root while its version
was $v$. The root changes only by a split or a replacement of the root, both
under its lock. Let the descent be at the node $n$ of version $v$, with $n$ in
the tree and of a range holding $x$ while its version is $v$. It reads the
place $i$ of $x$ and the child $c = n.c[ i ]$, checks $n$, reads the version
$u$ of $c$, and checks $n$ again. By [Lemma 24.43](24-concurrent.md#lem-24-43)
the place and the child are those of the state $v$ of $n$, in which $c$ is a
child of $n$ of range $R \cap ( n.k[ i - 1 ] , n.k[ i ] ]$, which holds $x$,
and that state still held at the second check, after the read of $u$. Hence $c$
was in the tree with that range when its version was $u$, and by [Lemma
24.44](24-concurrent.md#lem-24-44) (iii) it keeps the range while its version
is $u$, since a change of the range, or the unlink of $c$ by a merge, locks
$c$. At the leaf, the check that gives $w$ extends this to the moment of the
check. The second part is the same argument on the link: by [Lemma
24.43](24-concurrent.md#lem-24-43) the link read is that of the state $w$ of
$l$, which still held after the read of $w'$, and by [Lemma
24.44](24-concurrent.md#lem-24-44) (ii) it is the leaf of the next range; that
range, and the presence of $l'$ in the tree, change only under the lock of $l'$
(a merge of $l'$ into its predecessor locks it, and marks it obsolete), hence
not while its version is $w'$. $\square$

<span id="lem-24-46"></span>**Lemma 24.46.** *The operations of a handle
are linearizable as those of a map: `insert()`, `assign()` and `erase()` at
the upgrade of their leaf after which they return (or, when `insert()`
finds the key and `erase()` does not, at the check of their leaf),
`find()` and `contains()` at the check of their leaf, and `lowerBound()`
and `upperBound()` at the first of the checks of the leaves they read,
which they repeat at their end when they read more than one (line 9 of the
third procedure of [Algorithm 24.20](24-concurrent.md#alg-24-20)). A scan
reads each run of pairs in one state of its leaf.*

*Proof.* Each point lies between the invocation and the response of its
operation. Let the abstract map be the union of the pairs of the leaves of the
tree, in a state with no lock held, as in [Lemma
24.44](24-concurrent.md#lem-24-44). By [Lemma
24.45](24-concurrent.md#lem-24-45) an operation of the key $k$ reaches the leaf
whose range holds $k$, the only one where $k$ may lie, by (ii). An upgrade from
the version $w$ of the descent succeeds only if the leaf is still in the state
read, and the operation then reads and writes it under the lock. Its answer and
its change are therefore those of the sequential map at the upgrade; no other
thread sees the state in between, by [Lemma 24.43](24-concurrent.md#lem-24-43),
and a split, a merge or a share moves pairs between leaves without changing the
abstract map. A lookup returns what the leaf held in the state that its check
confirms. A bound reads the leaves $l_1 , \ldots , l_s$ of consecutive ranges,
$l_1$ by its descent and each next one by the link of the one before, by [Lemma
24.45](24-concurrent.md#lem-24-45), until it finds a pair above $x$ or a leaf
has no link. Each leaf $l_j$ was in the state read, of version $w_j$, from its
first read on, and the checks at the end give $w_j$ again (with $s = 1$, the
check of $l_1$ is the last read). At the first of them every leaf read is
therefore still in its state, its range included, and the answer is that of the
abstract map at that moment: no leaf before $l_s$ holds a key of the range from
$k$ on, and the pair returned is the least of $l_s$ in it. $\square$

A scan (the fourth procedure of [Algorithm
24.20](24-concurrent.md#alg-24-20)) copies the pairs of a leaf in runs of at
most 16, checks the leaf after each run, and only then calls the function of
the caller on the run, so that the function may use the handle; at the end of
a leaf it reads the link by the coupling of [Lemma
24.45](24-concurrent.md#lem-24-45), and the next leaf is prefetched while the
last run is copied. A check that fails, or a next leaf already obsolete,
restarts the scan by a descent from the last key handed to the function,
which it then excludes. The scan does not check again the runs it has read,
and its guarantee is therefore the weak consistency of the iterators of
`tbb::concurrent_map` and of `folly::ConcurrentSkipList` (which are not
linearizable either), as follows. The whole scan runs under one pin of the
handle (see below), since the leaf that it holds while the function runs must
not be freed; a slow function thus delays the reclamation of the nodes
retired meanwhile, as an operation that takes long does.

<span id="lem-24-47"></span>**Lemma 24.47.** *Let a scan from $x$ report the
pairs $( k_1 , v_1 ) , \ldots , ( k_r , v_r )$, in this order. Then (i) $x
\le k_1 < k_2 < \cdots < k_r$; (ii) each pair $( k_j , v_j )$ was in the map
at some moment between the invocation of the scan and the call of the
function on it; (iii) each pair that is in the map from the invocation of the
scan to its response, and whose key lies in $[ x , k_r ]$ (in $[ x , + \infty
)$, if the scan returns because the pairs end), is among those reported.*

*Proof.* All the runs of a leaf are read in one state, of the version $w$ read
by the descent or by the coupling (line 8 of the fourth procedure of [Algorithm
24.20](24-concurrent.md#alg-24-20)), since each run is checked against $w$
(line 9) and a check that fails restarts the scan. By [Lemma
24.43](24-concurrent.md#lem-24-43) the pairs copied are those of that state,
and by [Lemma 24.45](24-concurrent.md#lem-24-45) the leaf is in the tree at
each check, with a range that holds the key sought. (i) Within a leaf the runs
follow the places, whose keys increase by [Lemma
24.44](24-concurrent.md#lem-24-44) (i), from the first key not smaller than $x$
(line 5). The next leaf, by the second part of [Lemma
24.45](24-concurrent.md#lem-24-45), has the range next to that of the leaf
before, hence greater keys; after a restart the descent and line 5 take the
keys greater than the last one reported (line 10). (ii) By [Lemma
24.44](24-concurrent.md#lem-24-44) (ii) the pairs of a leaf in the tree are
pairs of the abstract map of the proof of [Lemma
24.46](24-concurrent.md#lem-24-46), and the run of $( k_j , v_j )$ is checked
before the function is called on it (line 10). (iii) Between two restarts the
scan reads leaves $l_1 , l_2 , \ldots$ whose ranges are consecutive, $l_{i +
1}$ having at the check of $l_i$ the range next to that of $l_i$, which it
keeps up to its check (Lemma 24.45). These ranges cover, therefore, the keys
from the key sought by the descent up to the last key reported, or up to $+
\infty$ when the last leaf has no link. A pair in the map during the whole scan
whose key lies in the range of $l_i$ at its check is in the state of $l_i$
read, by Lemma 24.44 (ii), and it is copied if its key is not smaller than the
key sought; a restart seeks the keys above the last one reported, so that no
key between the two descents is left out. $\square$

The lemma says nothing of a pair inserted or erased during the scan, which
may be reported or not, and two pairs reported may come from different
states of the map: a scan that reports $k_1$ and then $k_2$ may miss the
erasure of $k_1$ and see the insertion of $k_2$ that followed it, a history in
which no instant had both keys.

The memory of the nodes retired is reclaimed by a policy $R$ of
[§24.14](24-concurrent.md#sec-24-14) whose guards protect all that an operation
reaches (`R::kRegions`): the epochs of [Fraser
2004](Z-bibliography.md#ref-fraser2004) with an attempt to raise the epoch per
64 retirements of a record (`FraserEpochs< 64 >`, the default, the domain of
`EpochReclaim.h` that the lock-free stack, queue and priority queue also use).
The hazard pointers do not fit, since a descent reads nodes that it has not
protected one by one. Each handle holds a record of the domain of the map,
whose guard announces the epoch in which its thread runs an operation, by a
sequentially consistent exchange made before any read of the tree. A node
retired waits in the limbo of that record, with its label, and it is freed once
the epoch is 2 past the label. A tree retires a node only at a merge or at the
replacement of its root, and the attempts to raise the epoch, one per 64
retirements, therefore seldom fall on a lookup. The exchange of the announce, a
full fence of the processor, is instead paid by each operation, and the code of
Leis et al., which frees no node, does without it. A `Handle::Pin` keeps one
announce over all the operations of the handle made while it lives: the first
pin of a handle opens the guard, the operations under it open none, and the
last pin to end closes it. A thread that runs its operations in groups of $g$
under a pin thus pays one fence per $g$ operations, and delays the reclamation
by the time of a group (the case `omap` of `bench-parallel` renews the pin
every 64 operations).

<span id="lem-24-48"></span>**Lemma 24.48.** *(i) No node is freed while a
thread inside an operation may still read it. (ii) The operations do not
deadlock, and a lookup writes no shared word; if no modification runs, a
lookup completes after one read of each node of its path and two checks of
each internal one.*

*Proof.* (i) A thread reaches a node only from the root, or as a child read in
its parent and confirmed by a check of the parent, a sequentially consistent
load that gives the version $v$ of the descent. The node is retired, by the
thread that unlinks it and inside its guard, only after the upgrade $u$, a
sequentially consistent compare-and-swap, of the node that linked it (its
parent, or the root, for the root replaced), which in the order of the
modifications of that version follows $v$. The check is therefore
coherence-ordered before $u$, and precedes it in the total order $S$ of the
sequentially consistent operations. Hence $u$ unlinks the node in the sense of
[§24.14](24-concurrent.md#sec-24-14), the reads that reach it being the checks,
and [Lemma 24.38](24-concurrent.md#lem-24-38) (under `FraserEpochs< 64 >`, with
the guard of the pin, which spans every operation made under it) shows that the
node is not freed before the guard of the thread ends. A leaf reached by a link
is reached through a check of the leaf before it, which precedes in the same
way the upgrade of that leaf in the merge that unlinks the leaf reached. A
thread that reads the root or a child it does not then confirm only reads its
version, which the epoch protects in the same way, since the read precedes the
check that would fail. (ii) A thread waits only in $\mathrm{stable}$, holding
no lock (an insertion and an erasure read the versions of all the nodes they
will lock before they take the first lock, and an upgrade does not wait). A
thread that holds locks lets them go after a bounded number of its own steps,
with no wait in between; hence no cycle of waits can form. The lookups only
read, and with no modification running each check succeeds and no version is
locked. $\square$

We remark that the operations are not lock-free: a thread stopped while it
holds the lock of a node holds up the modifications of that node and the
lookups that read it. Also, the restarts may in principle repeat without end,
as in the paper (each restart follows the change of a node by another
operation, which completed or holds a lock). The reclamation is blocking, as in
[§24.14](24-concurrent.md#sec-24-14): a thread stopped inside an operation
keeps the nodes retired afterwards from being freed.

As to the cost, a descent reads one node per level, and the number of the
levels is bounded as in a B-tree, at least while the map only grows. We
therefore need the following result, whose bound is the one that gives the 3
levels above.

<span id="lem-24-49"></span>**Lemma 24.49.** *If no erasure has run on the
map, then in every state in which no node is locked each leaf other than the
root holds at least $\lfloor L / 2 \rfloor$ pairs, each internal node other
than the root has at least $\lceil I / 2 \rceil$ children, and an internal
root has at least 2. Hence a map of $m > L$ pairs has $h$ levels, with*

$$
h \le 2 + \log_{\lceil I / 2 \rceil} \frac{ m }{ 2 \lfloor L / 2 \rfloor } .
\tag{24.14}
$$

*Proof.* Without erasures a node changes only by the insertion of a pair in a
leaf, which adds a key, and by a split, the only way a node is made. A leaf
splits only when it is full (line 9 of the first procedure of [Algorithm
24.20](24-concurrent.md#alg-24-20)), into $\lceil L / 2 \rceil$ and $\lfloor L
/ 2 \rfloor$ pairs. An internal node splits only when it holds $I$ keys (line
5), keeping $\lfloor I / 2 \rfloor$ of them, giving one to its parent and the
other $\lceil I / 2 \rceil - 1$ to the new node, so that both have at least
$\lceil I / 2 \rceil$ children. A new root has two children (line 16), and the
keys of a node, hence its children, never decrease afterwards. By [Lemma
24.44](24-concurrent.md#lem-24-44) (i) all the leaves are at depth $h - 1$, and
with $m > L$ the root is internal, hence the tree has at least $2 \lceil I / 2
\rceil^{h - 2}$ leaves, and $m \ge 2 \lceil I / 2 \rceil^{h - 2} \lfloor L / 2
\rfloor$, which is (24.14). $\square$

With $L = I = 253$ the base of (24.14) is 127, and $m = 4 \cdot 10^6$ gives $h
\le 3.997$, i.e., $h \le 3$. The erasures, instead, merge a short node only
when an erasure passes by its parent towards it, and only if that parent has a
key (line 7 of the second procedure of [Algorithm
24.20](24-concurrent.md#alg-24-20)). Hence, after many erasures, the nodes that
no erasure visits again may stay below a quarter of their capacity, and a leaf
whose parent is left with no key may even empty. No bound of the form (24.14)
then holds in $m$ (the map then holds more nodes than it needs, never fewer
pairs than it should).

Within a node, the search without branches makes $\lceil \log_2 ( C + 1 )
\rceil$ steps on the $\lceil C |K| / 64 \rceil$ lines of 64 bytes of its keys,
and only its first $\lceil \log_2 \lceil C |K| / 64 \rceil \rceil$ steps may
fall on lines that are not yet in the cache. Since the prefetch makes two
consecutive steps share the wait of a line, a lookup that finds no node in the
cache waits for the memory about

$$
M ( m ) \approx h \Bigl( 1 + \frac{1}{2} \Bigl\lceil \log_2 \Bigl\lceil
\frac{ C |K| }{ 64 } \Bigr\rceil \Bigr\rceil \Bigr)
\tag{24.15}
$$

times (the 1 for the line of the version), i.e., about $3 \cdot 3.5$ times
for the pages above with $m = 4 \cdot 10^6$, against the $\log_2 m \approx 22$
misses, one after the other, of a search in a skiplist. Of course, (24.15) is
a model, which neglects the upper levels that the cache usually keeps (and
which make a lookup cheaper) and the misses of the translation of the
addresses (which make it dearer). A modification also shifts up to $C$ pairs
of its leaf, and a split or a merge up to $2 C$ more, plus the separators of
the parent. Each split (or merge, or share) is followed by a descent from the
root again, also on one thread; an insertion that meets $h$ full nodes on its
path (or an erasure that meets $h$ short children) therefore costs $O( h C )$
shifts and $O( h^2 \log C )$ reads in the worst case. Without erasures a
node splits at most once per $\lfloor C / 2 \rfloor$ insertions into it (as
in the proof of [Lemma 24.49](24-concurrent.md#lem-24-49)), and the shifts
are then $O( C )$ amortized per insertion.

Each handle is also a subject of the policy `P` of `Modification.h` (the sixth
parameter of the map, `NoObservers` by default, with which the operations
compile to the code of a map without observers). An insertion sends `Inserted`,
an assignment of a key that is there sends `Assigned` with the old and the new
value, read under the lock of the leaf, and an erasure sends `Erased` with the
value erased. The thread of the handle sends each event once the lock is let
go, in the order of the operations of the handle. The observers of a handle are
those of one thread, which need no synchronization. `ADS::batch()` of a handle
collects its events and sends at its end their net effect per key (an insertion
and an erasure of one key cancel out); hence a thread can hand one span of
changes per batch to a consumer, e.g., through the mailboxes of
[§25.15](25-parallel.md#sec-25-15). We remark that an observer hears of a
change once it is made, and therefore `prepare()` is not called and an observer
that throws leaves the change made. Also, the events of two handles are not
ordered among them: a global order of the changes would need a counter shared
by all the writers, i.e., the contention that the optimistic locks avoid, while
the events of one key from one handle are in the order of their linearization
points. A handle is moved as the rule of [Proposition
1.1](01-introduction.md#prop-1-1) moves a structure: the new handle has no
observer, and those of the source, which tells nothing more, receive `Rebuilt`,
the fourth event of the list; with `Dynamic<>`, therefore, a handle can be
returned and kept in a container as with `NoObservers`.

The tests `engineered.concurrent-btree-map` check the operations on one thread
against `std::map`, on nodes of 4 places (the least) and of the default size,
with the extreme keys of 32 and 64 bits and sizes around the powers of 2;
`engineered.concurrent-btree-map-threads` checks on 2, 4 and 8 threads, on
nodes of 4 places, of 1024 bytes and of the default size, that the successful
insertions and erasures of each key alternate, and that the final map is that
of their replay; `engineered.concurrent-btree-map-linearizable` finds a
linearization of short histories by the search of Wing and Gong, as for the
queue of [§24.12](24-concurrent.md#sec-24-12);
`engineered.concurrent-btree-map-scan` checks the scans on the links from each
key and up to several limits against `std::map`, a scan whose function erases
each key it gets, and nested pins; and
`engineered.concurrent-btree-map-observers` checks the events of a handle, and
their net effect at the end of a batch. `consistent()` also checks that the
links of the leaves follow the order of their ranges. Each handle counts in
`counts()` its restarts, splits, merges and shares, by which two runs can be
compared on a busy machine without timing them. The case `omap` of the
benchmark `parallel` sets the map against `tbb::concurrent_map` and the B+-tree
of [Leis et al. 2016](Z-bibliography.md#ref-leis2016) on the mixes of [Table
24.7](24-concurrent.md#tab-24-7), from 1 to all the threads of the machine
([§B.7](B-benchmarks.md#sec-B-7)). By (24.15), and since a lookup of the map
pays the fence of its announce, we expect the map to be within the noise of the
code of Leis et al. on the lookups of uniform keys. We also expect it to be
ahead of the skiplist of oneTBB by a factor that grows with the size, and its
scans to report more pairs than those of the code of Leis et al., which stop at
the end of a leaf.

<span id="tab-24-7"></span>**Table 24.7.** The time of each competitor divided
by that of `ConcurrentBTreeMap` in the case `omap` of `parallel` (above 1 when
the map of ADS is faster). The ratios are those at the largest number of
threads and the largest size of the campaign, as `bench/plots.py` writes them;
the table is empty until the campaign.

| Mix | `tbb::concurrent_map` | B+-tree of Leis et al. |
|---|---|---|
| load | | |
| read-heavy 95/5 | | |
| update-heavy 50/50 | | |
| churn 50/50 | | — |
| scan 95/5 | | |

The public members of the map are

```cpp
// declarations of <ADS/concurrent/ConcurrentBTreeMap.h>
template< class K , class V , class Less = std::less< K > ,
          std::size_t B = 4096 , reclamation_policy R = FraserEpochs< 64 > ,
          class P = NoObservers >
class ConcurrentBTreeMap
{
 public:
 using Key = K;
 using Value = V;
 using Inserted = mod::Inserted< K , K , V >;
 using Erased = mod::Erased< K , K , V >;
 using Assigned = mod::Assigned< K , V >;
 using modifications =
   mod::list< Inserted , Erased , Assigned , mod::Rebuilt >;
 struct Counts
 {
  std::uint64_t restarts = 0;
  std::uint64_t splits = 0;
  std::uint64_t merges = 0;
  std::uint64_t shares = 0;
  };
 class Handle
 {
  public:
  using Subject = typename P::template bind< modifications , Handle >;
  class Pin
  {
   public:
   explicit Pin( Handle & h );
   ~Pin();
   };
  bool insert( K k , V x );
  bool assign( K k , V x );
  bool erase( K k );
  std::optional< V > find( K k );
  bool contains( K k );
  std::optional< std::pair< K , V > > lowerBound( K k );
  std::optional< std::pair< K , V > > upperBound( K k );
  template< class F >
  std::size_t scan( K from , F && f );
  const Counts & counts( void ) const;
  // subject(), attach() and detach(): those of mod::Observed
  };
 explicit ConcurrentBTreeMap( Less less = Less() );
 template< class... O >
 Handle handle( O &... o );
 std::size_t size( void ) const;
 bool empty( void ) const;
 int height( void ) const;
 std::size_t retired( void ) const;
 template< class F >
 void forEach( F && f ) const;
 bool consistent( void ) const;
 };
```

where `size()`, `empty()`, `height()`, `retired()`, `forEach()` and
`consistent()` are called with no operation running, and `scan( from , f )`
calls `f( k , v )` on the pairs from the least key not smaller than `from`,
until `f` returns false (when it returns a `bool`). Each thread takes a
handle:

```cpp
ADS::ConcurrentBTreeMap< std::uint64_t , std::uint64_t > M;
std::vector< std::thread > T;
for( std::uint64_t t = 0 ; t < 4 ; ++t )
 T.emplace_back( [ & , t ]() {
  auto h = M.handle();
  for( std::uint64_t i = 0 ; i < 1000 ; ++i )
   h.insert( 4 * i + t , i );
  } );
for( auto & t : T )
 t.join();
auto h = M.handle();
std::uint64_t n = 0;
h.scan( 100 , [ &n ]( std::uint64_t , std::uint64_t ) {
 return( ++n < 10 );
 } );  // the keys 100, ..., 109
```

<span id="alg-24-20"></span>**Algorithm 24.20.** The insertion, the erasure,
the least key not smaller than a given one and the scan of
`ConcurrentBTreeMap::Handle` ([Leis et al.
2016](Z-bibliography.md#ref-leis2016), with our merges on the way down, and our
bound and scan over the links of the leaves); $\mathrm{stable}( n )$ reads the
version of $n$
once its lock is clear, $\mathrm{check}( n , v )$ starts over if the version
of $n$ is no longer $v$, and $\mathrm{lock}( n , v )$ upgrades $n$ from $v$,
or starts over after letting the locks held go.

--8<-- "generated/ConcurrentBTreeMap-insert.pseudo.md"

--8<-- "generated/ConcurrentBTreeMap-erase.pseudo.md"

--8<-- "generated/ConcurrentBTreeMap-lowerBound.pseudo.md"

--8<-- "generated/ConcurrentBTreeMap-scan.pseudo.md"

## 24.16 The incumbent and the pools of a parallel search {#sec-24-16}

We now treat two more structures that the workers of a parallel search
share besides the lists of their states (cf.
[§24.13](24-concurrent.md#sec-24-13)). The first is the incumbent, i.e., the
best value found so far, which the workers read at each pruning test and
which only a few of them improve. The second is the pool of the open pairs,
which the earlier sections hold in three ways (the MultiQueue of
[§24.9](24-concurrent.md#sec-24-9), the frontier of the queues that are
stolen of [§24.11](24-concurrent.md#sec-24-11), and the exact queue without
locks of [§24.12](24-concurrent.md#sec-24-12)); here it becomes a concept
that the three pools model, and a scheme may then take its pool as a
parameter, as it takes its executor (cf. `WorkerExecutor` in [chapter
25](25-parallel.md#ch-25)).

**The incumbent.** `Incumbent< V , Payload , Better >` (since 0.2.0) holds a
value of the
type V, the best under the strict weak order `Better` (`std::less< V >`, a
minimization, by default), and a payload of any type that goes with it
(e.g., the vector of the decisions of a branch-and-bound, or the path of a
search), absent if `Payload` is void. How the value is held depends on V
alone, and the constant `kind` gives which of three ways is taken. When
`std::atomic< V >` is always free of locks (`incumbent_kind::atomic`), a
read is a relaxed load, and an offer of $v$ with no payload is a loop of
compare-and-swap from a relaxed load, which returns as soon as $v$ is not
better than the value read. When V is trivially copyable but its atomic
would take a lock
(`incumbent_kind::seqlock`, e.g., a bound of 16 bytes), the value is the
seqlock of the bounds of [§24.11](24-concurrent.md#sec-24-11) (cf. [Remark
24.2](24-concurrent.md#rem-24-2)), which assumes one writer. The offers that
pass a first test without the lock store under the lock of the payload, and
the writer is thus whoever holds it; the reads are those of the seqlock,
lock-free and never torn. For any other V (`incumbent_kind::locked`, e.g.,
the rationals of an exact arithmetic) the value is read and written under
that lock. With a payload, the offers of every kind store under the lock,
after a test without it (but for the kind `locked`), and the function $f$
of the offer that stores $v$ is called under the same lock right after the
store ([Algorithm 24.21](24-concurrent.md#alg-24-21)). A search that keeps
in the payload the list of its improvements (e.g., an anytime search, or
one that reports each solution as it is found) thus sees each of them,
once and in order; the price is that the offers that improve wait for one
another, which matters little since the improvements are usually few. An
offer takes the lock at most once, and only when it passes the test without
the lock (i.e., when it improves on the value it read, which a concurrent
improvement may still beat under the lock), but for the kind `locked`, whose
offers all take it; an offer that does not improve usually costs one load,
and an incumbent with no payload never takes the lock when its kind is
`atomic`.

<span id="alg-24-21"></span>**Algorithm 24.21.** The offer of a value $v$
with the function $f$ of the payload, for the kind `atomic`; $X$ is the
shared value, $P$ the payload and $L$ the lock.

--8<-- "generated/Incumbent-offer.pseudo.md"

Its public members are

```cpp
// declarations of <ADS/concurrent/Incumbent.h>
template< class V , class Payload = void , class Better = std::less< V > >
 requires( std::is_copy_constructible_v< V > &&
           std::is_copy_assignable_v< V > )
class Incumbent
{
 public:
 explicit Incumbent( V v , Better better = Better() );
 bool better( const V & a , const V & b ) const;
 V value( void ) const;
 bool offer( const V & v )
  requires( ! carries );
 template< class F >
 bool offer( const V & v , F && f );
 template< class F >
 decltype( auto ) locked( F && f )
  requires carries;
 Held & payload( void ) noexcept
  requires carries;
 const Held & payload( void ) const noexcept
  requires carries;
 void reset( const V & v );
 };
```

where `Held` is the payload (an empty type if `Payload` is void) and
`carries` is true if there is one. Any thread may call `value()` and
`offer()` at any time. Instead, `payload()` is called once no offer runs
(e.g., after the join of the workers), or within `locked( f )`, which calls
`f( payload )` under the lock (e.g., for the incumbents of the iterations of
an anytime search, recorded with no improvement); `reset( v )`, which sets
the value and keeps the payload, runs with no other operation.

<span id="lem-24-50"></span>**Lemma 24.50.** *Let the threads offer values
to an `Incumbent` and read it, and let no function $f$ of an offer throw.
Then (i) the values that the offers store form a chain, each better than
the one before it, and the values read by one thread never get worse along
its program order, nor worse than a value that it offered before; (ii) an
offer returns true if and only if it stored its value, and, if there is a
payload, it has then called its $f$ once, under the lock, and the calls of
the functions $f$ follow the order of the chain, i.e., each with a value
better than that of the call before it, the offers that return false
calling none; (iii) once every offer has returned and happens before a
read (e.g., the read follows the join of the workers), the read returns
the best of the initial value and of the values offered (one of them,
among those that are equivalent under `Better`), and the payload is the
one left by the last $f$ called, that of the offer which stored that
value; (iv) for the kind `atomic`, `value()` is wait-free and `offer()`
without a payload is lock-free, and for the kind `seqlock`, `value()` is
lock-free and never returns a value torn between two stores.*

*Proof.* With no payload and the kind `atomic`, the stores of $X$ are the
successful compare-and-swaps, which are read-modify-writes: each reads the
value that precedes it in the order of the modifications of $X$, and stores
$v$ only if $v$ is better than it, which gives the chain of (i). In every
other case the stores are made under $L$, after a test against $X$ read
under $L$; they are therefore ordered by happens-before and form the same
chain. The reads of one thread follow that order, by the coherence of the
atomic objects of C++ (which holds for relaxed accesses), by the seqlock,
which returns, whole, a value not older than the last store that happens
before the load nor than the value of an earlier load of the same thread
([Remark 24.2](24-concurrent.md#rem-24-2)), or by $L$; so do the values
that an offer of the thread stored or read before returning false, not
worse than $v$ in either case. For (ii), an offer returns true only after
its store, and with a payload the store and the call of $f$ are made in
one critical section of $L$, the store first; the critical sections are
totally ordered, and so are therefore the calls, in the order of the
stores, which is that of the chain. For (iii), an offer of $v$ either
stored $v$, after which the chain only improves, or returned after reading
a value of $X$ not worse than $v$; the last value of the chain is therefore
not worse than any value offered, and, being itself offered (or the initial
one), it is the best. Its $f$ is the last call by (ii), and the join orders
all of it before the read. For (iv), a read of the kind `atomic` is one
load, and an offer without a payload retries its compare-and-swap only when
another store of $X$ succeeded between its load and its compare-and-swap;
the seqlock is that of [§24.11](24-concurrent.md#sec-24-11), whose single
writer is here the holder of $L$. $\square$

We remark that the order of the memory in (i) and (iii) is the coherence of
$X$ and no more. A thread that reads $v$ is not thereby ordered after the
writes that the $f$ of $v$ made to the payload, which it may read only as
the lemma says. In a search this usually suffices, since a value read late
is worse than the current one and prunes less, never wrongly (any value
stored has been achieved), while the termination is decided by the
synchronization of the scheme (a counter, a barrier, the join). If an $f$
throws, the value stays $v$ and the payload stays where $f$ left it; the
calls that follow keep the order of (ii). The guarantee of (ii) is also
the reason why, with a payload, the kind `atomic` stores under $L$ instead
of by a compare-and-swap followed by the lock: two offers whose
compare-and-swaps succeed one after the other could otherwise take $L$ in
the opposite order, and the call of the second would either come before
that of the first, out of order, or be skipped. As for the cost, the value
has a line of cache to itself (with the order, if it has a state), and the
lock and the payload start the next line. The readers thus share the line
of $X$, which only an improvement writes, and an offer that takes the lock
writes no line that they read; a payload on the line of the value would
instead cause false sharing, each improvement evicting that line from the
caches of the readers.

**The pools of work.** The concept `WorkPool< P >` (since 0.2.0) asks a pool
of $p$
workers for the members that a parallel best-first search calls, each
indexed by the worker $w < p$ that calls it: `push( w , k , x )`, or `push(
w , k , b , x )` when `P::bounded` holds and the pairs carry a bound $b$
apart from their key $k$ (as in a branch-and-bound that selects by depth
and prunes by bound); `seed( k , x )` (or `seed( k , b , x )`), the push
of a thread that is not a worker, e.g., the one that seeds the root of the
search; `pop( w )`, which returns a pair or nothing; `minBound( w )`, the
least bound of the pairs that $w$ may pop next, or nothing (if the pairs
have no bound, it is their least key, a key and not a bound, which a
scheme that prunes by bound must not take for one); `size( w )` and
`empty( w )`; `drain( w , f )`, which hands those pairs to $f$ and removes
them (e.g., all of them, once the least bound cannot improve the
incumbent); and `leftovers( f )`, which hands to $f$ the pairs left once no
worker runs (e.g., the open pairs of a search stopped by a limit, from which
an incremental search resumes). Two capabilities are not required. The
concept `ChoosingWorkPool< P >` adds `pop( w , choose )`, the pop that
chooses the victim of its steals, which only a frontier has, and
`BatchWorkPool< P >` adds `pushAll( w , first , last )`, the push of the
pairs of a range by one operation where the pool allows it (e.g., the
children of a node, pushed together). The three concepts are checked at
compile time; a scheme that takes
its pool by a template parameter then calls its members directly, with no
virtual call.

The termination is left to the scheme, since the models differ there.
`StealingFrontier` models the three concepts by its own members, with
`minBound( w )`, `size( w )` and `drain( w , f )` on the queue of $w$, for
$w$ alone; its `pushAll( w , first , last )` publishes the least bound once
for the batch, its `seed()` pushes into the queue of the worker 0 while no
worker runs, as the program before the run may do, and its `pop( w )`
returns nothing only when no worker holds a pair ([Lemma
24.25](24-concurrent.md#lem-24-25)). The `MultiQueue` and the
`LockFreePriorityQueue` are used through handles, one per thread, and model
the concepts through the adapter `SharedWorkPool< Q >` (since 0.2.0), which
refers to a queue made by the program or owns one that it builds from the
arguments of its constructor, and keeps the
handle of each worker, with its counts of the pushes and of the pops, on a
line of its own, and one more handle, of index $p$, through which `seed()`
(or `push( p , k , x )`) lets one thread that is not a worker push at any
time, before, during or after the run. Its `pushAll()` takes one lock for
the batch on a `MultiQueue`, whose handles push a batch into one of their
queues, and inserts the pairs one by one into a `LockFreePriorityQueue`,
which has no push of a batch. Their pairs are shared: `minBound( w )` and
`drain( w , f
)` concern the queue as a whole and any worker may call them, and a pop
returns nothing when the queue looks empty at that moment. The scheme then
decides by a counter of its own whether the search is over, as the test
`work-pool` does with the count of the pairs pending, in the search that it
runs on the four pools. The handles of a `MultiQueue` draw their queues from
generators seeded one after the other from the seed of the queue, and hence
the order in which the pool takes them, `HandleOrder::WORKERS_FIRST` (the
default) or `SEED_FIRST`, fixes the draws of each worker; with the handle of
`seed()` taken first, a run with one worker repeats pop by pop the one of a
program that took the first handle for itself and the second for its worker
(test `work-pool-owning`). Its public members are

```cpp
// declarations of <ADS/concurrent/WorkPool.h>
template< class Q >
class SharedWorkPool
{
 public:
 SharedWorkPool( Q & q , std::size_t p );
 SharedWorkPool( Q & q , std::size_t p , HandleOrder o );
 template< class... Args >
 SharedWorkPool( std::in_place_t , std::size_t p , HandleOrder o ,
                 Args &&... args );
 bool owns( void ) const;
 Q & queue( void );
 std::size_t workers( void ) const;
 void push( std::size_t w , Key k , Item x );
 template< std::forward_iterator It >
 void pushAll( std::size_t w , It first , It last );
 void seed( Key k , Item x );
 std::optional< Entry > pop( std::size_t w );
 std::optional< Key > minBound( std::size_t w );
 std::size_t size( std::size_t w ) const;
 bool empty( std::size_t w );
 template< class F >
 std::size_t drain( std::size_t w , F && f );
 template< class F >
 std::size_t leftovers( F && f );
 };
```

where `minBound( w )` is the `minKey()` (since 0.2.0) of a `MultiQueue` (the
least of its
atomic minima, each read by a relaxed load, and therefore exact only when
no operation runs) or the `tryMinKey()` of a `LockFreePriorityQueue`
(linearizable), and `size( w )` is the sum of the pushes less the pops of
the handles, each count read by a relaxed load, exact when no operation
runs. The members that the frontier gained (since 0.2.0) for the concepts, the
key and
item types, `bounded`, `minBound( w )` of a frontier without bounds (its
least key, by `StealablePriorityQueue::minKey()`), `size( w )`, `empty( w
)`, `pushAll()` and `seed()`, add to its interface and change none of its
members.

**Smaller pieces.** The workers of a search also share words that only go one
way, e.g., the least bound of a phase or the largest depth reached, and
`atomicMin( a , v )` and `atomicMax( a , v )` of `concurrent/AtomicMinMax.h`
(since 0.2.0) store $v$ into the atomic $a$, a `std::atomic< T >` or a
`std::atomic_ref< T >` on a word of a vector, if it is below (above) the value
of $a$, under `std::less<>` or an order given, and return whether they stored.
Their loop of compare-and-swap ends as soon as the value read is not above
(below) $v$, so that a value that does not improve costs one load and no write
to the line; the loads have the part of the order given that a load may have,
the store the order itself, and the value of $a$ never moves the other way, so
that it is at most (at least) $v$ once the call returns. They are the
`fetch_min()` and `fetch_max()` of C++26 with the answer that a search wants,
whether the value changed, and on any type with an order; the incumbent of
`atomic` kind with no payload offers its values by `atomicMin()` under its
order, and the shortest paths by steps of
[§25.12](25-parallel.md#sec-25-12) lower their distances by it (test
`engineered_runtime.atomic-min-max`). `Stopwatch` of `Stopwatch.h` (since
0.2.0) measures the time of the wall since it was made or since `restart()`,
by `elapsed()` as a duration and by `seconds()`, on
`std::chrono::steady_clock`, which never goes back (e.g., the limit of time of
a search, or the time of a phase that a program reports). Finally,
`PendingCounter` of `concurrent/PendingCounter.h` (since 0.2.0) counts the
items still open in a search on a relaxed queue, the deficit counting of
Dijkstra and Scholten on one word, with shares that keep back the decrements
of a worker up to a batch; the search has ended when a worker finds the queue
empty and the count, read after a flush, at 0
([§25.15](25-parallel.md#sec-25-15), where the same counter is the default
termination of `Mailbox`).

```cpp
// declarations of <ADS/concurrent/AtomicMinMax.h> <ADS/Stopwatch.h>
template< class A , class T , class Less = std::less<> >
 requires detail::AtomicOf< std::remove_reference_t< A > ,
                            typename std::remove_reference_t< A >::value_type >
bool atomicMin( A && a , const T & v ,
                std::memory_order order = std::memory_order_seq_cst ,
                Less less = Less() );
class Stopwatch
{
 public:
 Stopwatch( void );
 void restart( void );
 Duration elapsed( void ) const;
 double seconds( void ) const;
 };
```

**Bounds that also grow.** The board of the least keys of
[§24.13](24-concurrent.md#sec-24-13) gives the least of values read at
different times, which is a bound only when the keys of each slot never
grow. The bound by which the workers of a parallel branch-and-bound prune
has slots that grow: the slot of a worker is at most the bound of every node
that it covers (its open nodes, the one it evaluates, those it hands to
another worker until that one covers them), it is lowered at once when the
worker takes a node, and it is raised only once the nodes it no longer
counts are covered by another slot. A reader that reads the slot of the
receiver before its lower and the slot of the giver after its raise misses
the node handed over. `raise( i , k )` (since 0.2.0) of `MinBoard` lowers
the slot $i$, or keeps its key, by a release store, and raises it between
two read-modify-writes of a word $R$ of the board, on a line of its own,
which counts the raises running in its low half and those ended in its high
one; `consistentMin()` reads $R$ by an acquire load, returns nothing if a
raise runs, reads the slots by acquire loads, reads $R$ again, and returns
the least key read only if $R$ has not changed, nothing otherwise
([Algorithm 24.22](24-concurrent.md#alg-24-22)). `raises()` gives the
raises ended. A lower thus costs a store, as a publish, a raise two
read-modify-writes on the line of $R$, and `consistentMin()` two loads of
that line more than `min()`.

<span id="alg-24-22"></span>**Algorithm 24.22.** The raise of the owner of
the slot $i$ and the least key that holds at one moment, $E = 2^{32}$ the
unit of the raises ended in $R$.

--8<-- "generated/MinBoard-raise.pseudo.md"

--8<-- "generated/MinBoard-consistentMin.pseudo.md"

<span id="lem-24-51"></span>**Lemma 24.51.** *Let each slot of a `MinBoard`
be written by its owner only, by `raise()`, and let a call of
`consistentMin()` return $m$, $F$ its first load of $R$. Then (i) every raise
whose key the call reads happens before $F$; (ii) if a value $x$ is covered
by a slot of key at most $x$ at the start, and a slot that covers $x$ is
raised above $x$ only after the lower of the slot that takes $x$ over, the
lower happening before the raise, then $m \le x$.*

*Proof.* (i) Let the call read the key of a raise $w$ of a slot, a release
store, by an acquire load, which therefore synchronizes with $w$; the begin
of the raise, sequenced before $w$, then happens before the second load of
$R$, which reads the begin or a later value by the coherence of $R$. The
values of $R$ strictly increase, since the begin adds 1 and the end
$E - 1$. If $F$ read a value before the begin, the second load reads
another one and the call returns nothing; if $F$ read the begin or a value
before the end, the low half of its value is not 0, and the call returns
nothing again; hence $F$ reads the end of the raise or a later value, which
lies in the release sequence of the end (the later values are written by
read-modify-writes), and the acquire $F$ synchronizes with the end, so that
$w$ happens before $F$. (ii) Let $s_0$ be the slot that covers $x$ at the
start and $s_j$ the one that takes it over from $s_{j - 1}$ at the $j$-th
hand-over, and let $J$ be the last $j$ whose raise of $s_{j - 1}$ happens
before $F$ ($J = 0$ if none). The lower of $s_J$ happens before that raise,
and hence before $F$ and before the load of $s_J$ by the call, which
therefore reads that lower or a later write of $s_J$ by the coherence of
the slot: a later lower keeps the key at most $x$, and the raise of $s_J$
above $x$, that of the hand-over $J + 1$, would happen before $F$ by (i),
against the choice of $J$. So the key read in $s_J$ is at most $x$, and so
is $m$. $\square$

The two loads of $R$ are needed together with the orders: test
`test/genmc/board.c` checks with GenMC the hand-over of a node from one
slot to another against a reader, and finds the node missed when the
stores and the loads of the slots are relaxed, when the first load of $R$
is, or when the reader ignores $R$ (`min()`); the test
`engineered_queues.min-board-raise-threads` hands a node among 2 and 4
threads under the sanitizer of threads.

**Work by depth, by requests and by ranges.** Three smaller pieces serve
the schemes of [chapter 25](25-parallel.md#ch-25) whose work is not a queue
of pairs. `DepthPool< T >` (since 0.2.0) holds the tasks of a worker by
their depth, a ring per level [see `RingDeque`], under a lock of test and
test-and-set on a byte that each operation takes once: `popDeepest()`
gives the first task of the deepest level, as a depth-first search would,
and `popShallowest()` the first of the shallowest, the root of the largest
subtree that the worker holds, which is what a thief should take (the
stealing of [Rao and Kumar 1987](Z-bibliography.md#ref-rao1987)); the
least and the greatest level that may hold a task are kept, so that a pop
finds its level in $O( 1 )$ time amortized over the pushes, and the number
of the tasks and the least level are mirrored in words that the thieves
read without the lock (`size()`, `shallowest()`), a store under the lock
each, so that a pop of an empty pool takes no lock. Against a
`std::mutex` and a counter of read-modify-writes, this halves the
read-modify-writes of an operation, from the lock, the unlock and the count
to the lock alone (the unlock is a release store).

`StealRequests< A >` (since 0.2.0) holds the requests of the steals of
$p$ workers whose work no other thread can take by itself, e.g., the stack
of the frames of a recursive branch-and-bound, which its owner alone walks
(the receiver-initiated steals of [Acar et al.
2013](Z-bibliography.md#ref-acar2013)): the request of a victim $v$ is one
atomic word $Q_v$, 0 when none, $t + 1$ when the thief $t$ asked, and a
value $\bot$ of its own once the victim claims it; the answer is a place of
type `A` of the thief, beside its flag, on lines of their own
([Algorithm 24.23](24-concurrent.md#alg-24-23)). A victim polls its word by
`asked( v )`, a relaxed load, and pays a read-modify-write only when a thief
asked.

<span id="alg-24-23"></span>**Algorithm 24.23.** The request of the thief
$t$ to the victim $v$, its claim, the reply of the victim, and the
withdrawal of the thief, $F_t$ its flag.

--8<-- "generated/StealRequests-ask.pseudo.md"

<span id="lem-24-52"></span>**Lemma 24.52.** *Let a thief have one request
at a time. Of the claim of a request by its victim and its withdrawal by
its thief, exactly one succeeds if both are tried; a thief whose request is
claimed sees its flag raised, and once `answered( t )` returns true it reads
in its place what the victim wrote there before the reply.*

*Proof.* While the request of $t$ is pending, $Q_v = t + 1$, and no other
thread changes $Q_v$ but the claim, from $t + 1$ to $\bot$, and the
withdrawal, from $t + 1$ to 0: a request of another thief fails on a word
that is not 0, and $t$ asks no one else. The two are compare-and-swaps on
$Q_v$, and the one that comes first in the modification order of $Q_v$
changes it, after which the other finds a value other than $t + 1$ and
fails. A claim is followed in the program order of the victim by its
writes of the place and by the release store of $F_t$, which the acquire
load of `answered( t )` that reads it synchronizes with, so that the writes
happen before the reads of the thief. The store of 0 into $Q_v$ that ends
the reply comes after that of $F_t$, so that a next request to $v$ is
claimed only after the flag of $t$ is raised; and the thief lowers its flag
before its next request, whose compare-and-swap, a release, the acquire
claim of its next victim reads, so that the next raise of the flag follows
the lowering in its order. $\square$

Test `test/genmc/requests.c` checks the protocol with GenMC, and finds the
answer read before it is written when the flag is raised by a relaxed
store.

`StealableRanges` (since 0.2.0) holds the ranges of positions of $p$
workers, e.g., the roots of the subtrees below a frontier made once, which
an iteration of a parallel IDA* searches: the range $[ b , e )$ of a worker
is one atomic word of 64 bits on a line of its own, $b$ in its high half
and $e$ in its low one, `take( w )` takes $b$ by a compare-and-swap, and
`steal( w , v )` takes the upper half $[ m , e )$,
$m = e - \lceil ( e - b ) / 2 \rceil$, of the range of $v$ by a
compare-and-swap, keeps $m$ for $w$ and makes $[ m + 1 , e )$ the range of
$w$ by a release store; `claim( w )` takes, or steals from the others in
turn ([Algorithm 24.24](24-concurrent.md#alg-24-24)). The positions are
below $2^{32}$.

<span id="alg-24-24"></span>**Algorithm 24.24.** The take of the owner and
the steal of the upper half of a range, $R_w$ the word of the range of
$w$.

--8<-- "generated/StealableRanges-take.pseudo.md"

--8<-- "generated/StealableRanges-steal.pseudo.md"

<span id="lem-24-53"></span>**Lemma 24.53.** *Let `steal( w , v )` be
called only by $w$ with its range empty, and `assign()` only on a range that
no other thread changes. Then every position of the ranges is returned by
exactly one call of `take()` or `steal()`, and a call of `claim( w )` that
returns nothing read every range empty.*

*Proof.* A position leaves a range only by a compare-and-swap that succeeds
on the word of that range and removes it: a take returns it, a steal
returns it or moves it, with the rest of the upper half, into the range of
the thief by a store. That range was empty, and no other thread changes an
empty range (a take and a steal leave it as it is), so that the store loses
no position and puts none into two ranges. A compare-and-swap succeeds only
on the latest value of its word, and the words suffer no ABA: while a range
is not empty, its front stays until a call returns it (a steal of a range
of two positions or more takes $m \ge b + 1$, and one of a single position
returns it), its end only decreases meanwhile, and a position returned
never enters a range again, so that a word never takes again a value that
it held before. Hence each position not yet returned lies in exactly one
range, or with the one thief about to store it, and is returned once. The
last claim holds since `claim( w )` returns nothing only after `take( w )`
and every `steal( w , v )` read an empty range. $\square$

Test `test/genmc/ranges.c` checks three workers on three positions with
GenMC, and finds a position claimed twice when a thief stores its range
before its compare-and-swap.

**Pareto sets per key.** The dominance of a branch-and-bound compares
the nodes that share a key (e.g., the depth of a knapsack, for nodes whose
labels are their weight and value), and a search with many criteria, as
NAMOA* ([Mandow and Pérez de la Cruz
2010](Z-bibliography.md#ref-mandow2010)), keeps per state the labels that
no other label of the state dominates. `ConcurrentParetoMap< K , L , Dom ,
H , Eq >` (since 0.2.0) maps each key to the antichain of its labels under a
preorder `dom( a , b )`, true when $a$ is at least as good as $b$ in every
criterion (`std::less_equal<>` by default, a single criterion), with the
keys spread over $s$ shards, each a `DenseHashMap` (cf. [chapter
7](07-dictionary.md#ch-7)) from the keys to vectors of labels under a
lock of a byte: `insert( k , l )` drops $l$ if a label of $k$ dominates it
or equals it, and otherwise adds it and removes the labels that it
dominates, handing each to a callback of the caller (e.g., to mark its node
pruned), in $O( 1 + m_k )$ expected time for the $m_k$ labels of $k$
([Algorithm 24.25](24-concurrent.md#alg-24-25)). Each operation is
linearizable at the lock of its shard, and so the sets are the antichains
of the labels inserted in the order of those locks (test
`engineered_queues.pareto-map-threads`).

<span id="alg-24-25"></span>**Algorithm 24.25.** The insertion of the label
$l$ of the key $k$, $A_k$ the labels of $k$.

--8<-- "generated/ConcurrentParetoMap-insert.pseudo.md"

Their public members are

```cpp
// declarations of <ADS/concurrent/DepthPool.h>
// <ADS/concurrent/StealRequests.h> <ADS/concurrent/StealableRanges.h>
// <ADS/concurrent/ConcurrentParetoMap.h>
template< class T >
class DepthPool
{
 public:
 DepthPool( void ) = default;
 void push( std::size_t d , T x );
 std::optional< T > popDeepest( void );
 std::optional< T > popShallowest( void );
 template< class F >
 std::size_t drain( F && f );
 std::size_t size( void ) const;
 bool empty( void ) const;
 std::size_t shallowest( void ) const;
 };
template< class A >
class StealRequests
{
 public:
 explicit StealRequests( std::size_t p );
 std::size_t workers( void ) const;
 bool ask( std::size_t t , std::size_t v );
 bool asked( std::size_t v ) const;
 std::optional< std::size_t > claim( std::size_t v );
 A & answer( std::size_t t );
 void reply( std::size_t v , std::size_t t );
 bool decline( std::size_t v );
 bool answered( std::size_t t ) const;
 void collect( std::size_t t );
 bool withdraw( std::size_t t , std::size_t v );
 };
class StealableRanges
{
 public:
 explicit StealableRanges( std::size_t p );
 std::size_t workers( void ) const;
 void assign( std::size_t w , std::size_t b , std::size_t e );
 void deal( std::size_t n );
 std::optional< std::size_t > take( std::size_t w );
 std::optional< std::size_t > steal( std::size_t w , std::size_t v );
 std::optional< std::size_t > claim( std::size_t w );
 std::size_t remaining( std::size_t w ) const;
 std::size_t steals( std::size_t w ) const;
 std::size_t stolen( std::size_t w ) const;
 };
template< class K , class L , class Dom = std::less_equal<> ,
          class H = DefaultHash< K > , class Eq = std::equal_to< K > >
class ConcurrentParetoMap
{
 public:
 explicit ConcurrentParetoMap( std::size_t s = 64 , Dom dom = Dom() ,
                               H h = H() , Eq eq = Eq() );
 std::size_t shards( void ) const;
 template< class F >
 bool insert( const K & k , const L & l , F && dropped );
 bool insert( const K & k , const L & l );
 bool dominated( const K & k , const L & l ) const;
 template< class F >
 std::size_t forEach( const K & k , F && f ) const;
 std::size_t erase( const K & k );
 std::size_t size( void ) const;
 bool empty( void ) const;
 void clear( void );
 };
```

## 24.17 Discussion and references {#sec-24-17}

We follow the model of [Herlihy and Shavit
2008](Z-bibliography.md#ref-herlihy2008), whose book covers
linearizability ([Herlihy and Wing 1990](Z-bibliography.md#ref-herlihy1990)),
the hierarchy of the progress conditions ([Herlihy
1991](Z-bibliography.md#ref-herlihy1991)), the locks that spin ([Anderson
1990](Z-bibliography.md#ref-anderson1990); [Mellor-Crummey and Scott
1991](Z-bibliography.md#ref-mellorcrummey1991)) and the striping of locks.
For the memory of C++ we follow [Boehm and Adve
2008](Z-bibliography.md#ref-boehm2008), and [Williams
2019](Z-bibliography.md#ref-williams2019) explains it for the programmer,
with the total order of the sequentially consistent operations and the
fences.

We take the queue of one producer and one consumer from [Lamport
1983](Z-bibliography.md#ref-lamport1983), and its engineering for the
caches from [Lee et al. 2010](Z-bibliography.md#ref-lee2010) and from B-Queue
([Wang et al. 2013](Z-bibliography.md#ref-wang2013)). Our lanes of blocks
recycled are those of the unbounded queues of FastFlow ([Aldinucci et al.
2012](Z-bibliography.md#ref-aldinucci2012)), the lanes that the inbox gives
to each thread by itself are the implicit producers of [Desrochers
2014](Z-bibliography.md#ref-desrochers2014), and the lists of the lanes and of
the blocks given back are stacks of [Treiber
1986](Z-bibliography.md#ref-treiber1986). The bounded
queue of many producers and consumers is that of [Vyukov
2010](Z-bibliography.md#ref-vyukov2010), which [Nikolaev
2019](Z-bibliography.md#ref-nikolaev2019) made lock-free in the strict
sense. Work stealing uses the deque of [Chase and Lev
2005](Z-bibliography.md#ref-chase2005), with the orders of memory proved
correct by [Lê et al. 2013](Z-bibliography.md#ref-le2013); the schedule of
[Blumofe and Leiserson 1999](Z-bibliography.md#ref-blumofe1999) rests on
it. We take the union-find from [Jayanti and Tarjan
2021](Z-bibliography.md#ref-jayanti2021), with the analysis of the
sequential splitting of [Tarjan and van Leeuwen
1984](Z-bibliography.md#ref-tarjan1984).

Among the hash tables, we built the cuckoo table after MemC3 ([Fan et al.
2013](Z-bibliography.md#ref-fan2013)) and the search in breadth of [Li et
al. 2014](Z-bibliography.md#ref-li2014), with the seqlock analyzed by
[Boehm 2012](Z-bibliography.md#ref-boehm2012). Our table of linear probing
that grows follows the folklore table and the growth of [Maier et al.
2019](Z-bibliography.md#ref-maier2019), who also compare the concurrent
hash tables, among them those that grow without locks. The tables of open
addressing without locks of [Purcell and Harris
2005](Z-bibliography.md#ref-purcell2005) also remove keys, at the price of
a protocol of states per place. The phase-concurrent tables of [Shun and
Blelloch 2014](Z-bibliography.md#ref-shun2014) give deterministic contents
by separating the phases of insertion and of lookup, and in exchange their
lookups read one line of keys with no metadata, and their insertions take
one compare-and-swap with no counter; the table of
[§24.8](24-concurrent.md#sec-24-8) does not need the phases, since its
insertions of one key agree on the pair kept, and it reaches the same
costs by reading the words as their own metadata and by the sessions of
its `Inserter`, which keep the lookups and the growth of the table running
with them. DRAMHiT ([Narayanan et al.
2023](Z-bibliography.md#ref-narayanan2023)) also probes a line of keys at
a time, and it issues the lookups and the insertions of a thread in
batches, whose lines it fetches ahead before it reads them, while IcebergHT
([Pandey et al. 2023](Z-bibliography.md#ref-pandey2023)) keeps the keys of
most buckets in their first block of few places, so that a lookup reads
few lines and the keys never move.

The MultiQueue is that of [Rihani et al.
2015](Z-bibliography.md#ref-rihani2015), with the engineering of [Williams et
al. 2021](Z-bibliography.md#ref-williams2021) (and the later account of
[Williams and Sanders 2025](Z-bibliography.md#ref-williams2025)). Its rank
errors are bounded by [Alistarh et al.
2017](Z-bibliography.md#ref-alistarh2017) and, exactly in the sequential model,
by [Walzer and Williams 2025](Z-bibliography.md#ref-walzer2025). For the event
count we follow [Reed and Kanodia 1979](Z-bibliography.md#ref-reed1979); the
asymmetric fences are those of [Ladan-Mozes et al.
2011](Z-bibliography.md#ref-ladanmozes2011). The priority queues that are
stolen combine the steal of half of [Hendler and Shavit
2002](Z-bibliography.md#ref-hendler2002) with the receiver-initiated steals of
[Acar et al. 2013](Z-bibliography.md#ref-acar2013), which the laws of order of
[Attiya et al. 2011](Z-bibliography.md#ref-attiya2011) motivate, and with the
balancing of the best subproblems of the parallel branch-and-bound ([Tschöke et
al. 1995](Z-bibliography.md#ref-tschoke1995); [Karp and Zhang
1993](Z-bibliography.md#ref-karp1993); [Sanders
1998](Z-bibliography.md#ref-sanders1998)). [Wimmer et al.
2014](Z-bibliography.md#ref-wimmer2014) and [Postnikova et al.
2022](Z-bibliography.md#ref-postnikova2022) study other ways of stealing
priority work. The exact queue without locks is that of [Lindén and Jonsson
2013](Z-bibliography.md#ref-linden2013), on the skiplists of [Pugh
1990](Z-bibliography.md#ref-pugh1990) and the marked pointers of [Harris
2001](Z-bibliography.md#ref-harris2001), after the queues of [Lotan and Shavit
2000](Z-bibliography.md#ref-lotan2000) and of [Sundell and Tsigas
2005](Z-bibliography.md#ref-sundell2005); its reclamation by epochs is that of
[Fraser 2004](Z-bibliography.md#ref-fraser2004), compared with the hazard
pointers and the other schemes by [Hart et al.
2007](Z-bibliography.md#ref-hart2007). The hazard pointers are those of
[Michael 2004](Z-bibliography.md#ref-michael2004), with the interface that
C++26 adopted as `std::hazard_pointer`; the queue of nodes is that of [Michael
and Scott 1996](Z-bibliography.md#ref-michael1996), and the stack that of
[Treiber 1986](Z-bibliography.md#ref-treiber1986). The ordered map is the
B+-tree with optimistic lock coupling of [Leis et al.
2016](Z-bibliography.md#ref-leis2016) and [Leis et al.
2019](Z-bibliography.md#ref-leis2019), whose readers descend as in the B-link
trees of [Lehman and Yao 1981](Z-bibliography.md#ref-lehman1981) and in the
optimistic latch-free index traversal of [Cha et al.
2001](Z-bibliography.md#ref-cha2001), without writing a shared word; [Wang et
al. 2018](Z-bibliography.md#ref-wang2018) compare it with the other indexes in
main memory, and [Srivastava and Brown
2022](Z-bibliography.md#ref-srivastava2022) add to a tree of its kind the
elimination of the updates of one key. The skiplists that it replaces for
ordered maps are those of [Fraser 2004](Z-bibliography.md#ref-fraser2004) and
[Herlihy et al. 2007](Z-bibliography.md#ref-herlihy2007). A comparison of these
structures with those of other libraries (e.g., oneTBB, Folly, the queues of
FastFlow, the B+-tree of Leis et al.) belongs
to the benchmarks of appendix B, made on an idle machine, and it is not
reported here.

## 24.18 Exercises {#sec-24-18}

Each exercise names the test of the library that solves it (run it with
`ctest -R <name>`).

1. Realize a bounded queue between one producer thread and one consumer
   thread with no lock and no read-modify-write, and show that the copies
   of the indices kept by each thread never make an operation fail
   wrongly. Tests: `engineered.spsc-queue`,
   `engineered_queues.spsc-queue-items`.
2. Realize an unbounded queue of many producers and one consumer in which
   the producers never write a common word, and bound the blocks that a
   lane keeps. Test: `engineered_queues.mpsc-queue`.
3. Realize an inbox of many producers, with no handle, whose consumer takes
   all the messages waiting at once, in the order of sending of each
   producer, and that wakes a sleeping consumer with one notification per
   burst; explain why no wake-up is lost. Test:
   `engineered.mpsc-inbox`.
4. Realize a bounded queue of many producers and many consumers with one
   compare-and-swap per operation, and find the step at which a stopped
   thread holds up the others. Test: `engineered_queues.mpmc-queue`.
5. Realize the deque of Chase and Lev, and show that with release and
   acquire only the owner and a thief may both take the last item. Test:
   `engineered_queues.work-stealing-deque`.
6. Realize a union-find without locks whose labels are the least elements
   of the sets, whatever the order of the operations. Test:
   `engineered_parallel.concurrent-union-find`.
7. Make a cuckoo table concurrent with one lock per region and lookups
   without locks under the versions of the regions, and prove that it
   cannot deadlock. Tests: `engineered.concurrent-cuckoo`,
   `engineered.concurrent-cuckoo-threads`,
   `engineered.concurrent-cuckoo-growth`.
8. Realize a table of linear probing shared by threads that grows while
   they insert, with lookups that never wait, and with the pairs in the
   words, in places of two words, or in nodes. Tests:
   `engineered.concurrent-flat-table`,
   `engineered.concurrent-flat-table-threads`,
   `engineered.concurrent-flat-table-words`.
9. Realize the MultiQueue with buffers, check that it is exact with one
   queue, and compare its mean rank error with (24.10). Tests:
   `engineered_queues.multi-queue`, `engineered_queues.multi-queue-rank`,
   `engineered_queues.multi-queue-threads`.
10. Realize an event count with which no wake-up is lost, also with
    several notifiers at once. Tests: `engineered_queues.event-count`,
    `engineered_queues.event-count-notifiers`.
11. Realize the exponential backoff of a waiting thread, and let four
    threads wait with it for a flag. Test:
    `engineered_search.backoff-threads`.
12. Realize a priority queue whose owner pops in the exact order of its
    keys with no read-modify-write while thieves take half of its pairs,
    and keep the least bound of its pairs exact. Tests:
    `engineered_queues.stealable-pq`,
    `engineered_queues.stealable-pq-threads`,
    `engineered_queues.stealable-pq-bound`,
    `engineered_queues.stealable-pq-bound-threads`.
13. Detect the end of a best-first search of $p$ workers that steal from
    one another, also when it is stopped or a worker throws. Tests:
    `engineered_runtime.stealing-frontier`,
    `engineered_runtime.stealing-frontier-stop`,
    `engineered_runtime.stealing-frontier-bound`.
14. Realize the skiplist of Lindén and Jonsson with its memory reclaimed by
    epochs, check that every pair comes out once with $p$ threads, and find
    a linearization of short histories of the operations by the search of
    Wing and Gong. Tests: `engineered_queues.lockfree-pq`,
    `engineered_queues.lockfree-pq-threads`,
    `engineered_queues.lockfree-pq-linearizable`.
15. Realize the hazard pointers and the epochs of Fraser as
    policies of the stack of Treiber and of the queue of Michael and Scott,
    and show that a thread stopped inside an operation keeps the nodes
    waiting bounded under the former and unbounded under the latter.
    Tests: `engineered_queues.hazard-pointers`,
    `engineered_queues.hazard-pointers-stalled`,
    `engineered_queues.epoch-reclaim`,
    `engineered_queues.lockfree-stack-threads`,
    `engineered_queues.lockfree-queue-threads`,
    `engineered_queues.reclaim-races`.
16. Realize a B+-tree shared by threads whose lookups write no shared word,
    whose insertions split and whose erasures merge on the way down, with
    its memory reclaimed by epochs, and find a linearization of short
    histories of its operations, lower bounds included. Tests:
    `engineered.concurrent-btree-map`,
    `engineered.concurrent-btree-map-threads`,
    `engineered.concurrent-btree-map-linearizable`.
