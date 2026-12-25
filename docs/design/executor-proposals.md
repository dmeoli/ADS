<!-- Proposal note, not part of the manual: mechanisms of ADS for a client
     framework, what exists and what is proposed. Read on main f134e38b;
     the limits of run() listed in section 1 are closed on
     feature/wp88-pool-lock-order (section 25.3 of the manual). -->

# Executor and container mechanisms for a client framework: what exists and
what is proposed

Read on ADS `main` at `f134e38b`. Paths are relative to
`include/ADS` of the repository.
Anything not in the code is marked "proposed". Proposed ADS code names no
client.

## 1. Thread pool, nesting, quotas, gangs

### What exists

`parallel/Executor.h` defines two concepts and the free patterns:

```cpp
template< class E > concept Executor =                     // l. 170
  requires( E & e , std::size_t n , void ( &f )( std::size_t ) )
  { { e.concurrency() } -> std::convertible_to< std::size_t >; e.bulk( n , f ); };
template< class E > concept WorkerExecutor = Executor< E > && requires( ... )
  { e.run( p , f ); l.lock(); l.unlock(); { l.try_lock() } -> ... ; };   // l. 185
template< Executor E , class F , class G >
void parallelInvoke( E & ex , F && f , G && g );                         // l. 322
template< Executor E , class F >
void parallelFor( E & ex , std::size_t first , std::size_t last , F && f ,
                  std::size_t grain = kGrain , std::size_t blocks = kBlocks ); // l. 390
template< Executor E , class F >
void parallelForBlocks( E & ex , std::size_t first , std::size_t last , F && f ,
                        std::size_t grain = kGrain , std::size_t blocks = kBlocks ); // l. 369
template< Executor E , class T , class F , class Op >
T parallelReduce( E & ex , std::size_t first , std::size_t last , T id , F && f ,
                  Op op , std::size_t grain = kGrain , std::size_t blocks = kBlocks ); // l. 417
[[nodiscard]] inline bool isRunCaller( void );                           // l. 256
```

plus `parallelForMin` (l. 447), the scans (l. 498, 518) and `class Sequential`
(l. 267). The implementations are `ThreadPool`, `TBBExecutor` (`ADS_WITH_TBB`),
`OpenMPExecutor` and `FastFlowExecutor` (`ADS_WITH_FASTFLOW`), all with
`concurrency()`, `bulk()`, `invoke()`, `run()` and `lock_type`.

`parallel/ThreadPool.h` (impl. `parallel/impl/ThreadPool.tpp`):

```cpp
explicit ThreadPool( std::size_t p = 0 , std::int64_t spin = 2000000 ,
                     std::int64_t maxSpin = 200000000 );                 // l. 163
[[nodiscard]] std::size_t concurrency( void ) const;                     // l. 174
template< class F > void bulk( std::size_t n , F && f );                 // l. 212
template< class F , class G > void invoke( F && f , G && g );            // l. 238
using lock_type = std::mutex;                                            // l. 241
template< class F > void run( std::size_t p , F && f );                  // l. 272
```

`parallel/Affinity.h`: `affinityCpus()` (l. 127), `availableCpus()` (l. 150),
`bool pinThread( unsigned i )` (l. 172), `currentCpu()` (l. 192); the executors
never pin. `parallel/Scratch.h`: `ScratchBuffer< T >( n )`, `data()` (l.
136-152), a one-entry cache of one huge-page block for the whole process (a
call that finds it taken allocates its own), not per thread.

Guarantees, as the code gives them:

- Nesting. `bulk()` and `invoke()` nest to any depth on any thread of the pool
  (header l. 53-56). A `bulk( n , f )` keeps its job on the caller's stack and
  pushes `h = min( p - 1 , n - 1 )` tokens on the caller's Chase-Lev deque; no
  task is heap-allocated. A thread outside the pool takes the p-th slot under
  the mutex `f_master` (`Enter`, tpp l. 22-42), held for the whole call, so two
  external threads calling the same pool serialize.
- Lending of the caller. Yes: the caller claims calls of its own job, takes
  back unstolen tokens, and while waiting runs stolen tasks (`help()`, tpp l.
  183; wait loops at l. 345, 386, 434). `run()` runs `f( 0 )` on the caller
  (`isRunCaller()` true there).
- Deadlock freedom. The code relies on help-while-wait: every wait (`bulk`,
  `invoke`, `run`) steals while it spins on its counter, and a token is either
  taken back by its owner or run by a thief that is not blocked; waits follow
  the nesting depth of the jobs, so they form no cycle, provided that user code
  does not block (mutex, barrier) inside a `bulk()` call. Stealing an unrelated
  long task delays a wait and grows the stack, but cannot deadlock it.
- Gangs. `run( p , f )` gives the co-scheduling: calls are claimed under
  `f_runLock` only by workers idle in their loop (`claim()`, tpp l. 203, called
  from `loop()` l. 293), never by a thread that waits inside a call, and no
  thread holds two calls. Hence calls that do not return before all have begun
  run at once on p distinct threads (header l. 58-70). Its limits are in the
  code: (i) `f_runOne` (l. 340) admits one run per pool at a time, so a run
  nested in a run call blocks on that mutex while the outer run waits for the
  call, i.e., it deadlocks; (ii) the precondition is `p - 1` idle workers (l.
  270): if the workers are inside nested waits, the run waits for them; (iii)
  there is no "try" form. `TBBExecutor::run` (l. 204) is a `parallel_for` with
  each call in `this_task_arena::isolate()`, co-scheduled only once the arena
  has p free threads. `OpenMPExecutor::run` (l. 253) is an `omp parallel`
  region and throws if the runtime gives fewer threads (e.g., when nested).
  `FastFlowExecutor::run` gives each of p workers its own index, and the caller
  only waits.
- Quotas. None. `concurrency()` is fixed at construction. `TBBExecutor(
  tbb::task_arena & )` (l. 121) runs on an arena of the program, so a TBB arena
  of k threads is a quota as oneTBB defines it. `OpenMPExecutor( p )` limits
  the threads of a top-level region only.
- Cancellation. None, apart from exceptions: the first exception thrown in
  `bulk()` stops the claims of new calls and is rethrown after the started
  calls return (l. 81-87). For long-lived workers, `Mailbox::stop()` (section
  2) is the stop.

### Mapping onto the requested executor

| Operation | ADS | How |
|---|---|---|
| `concurrency()` | as is | all executors |
| `parallel_for` | as is | `parallelFor( ex , first , last , f , grain , blocks )` |
| `split( quota )` | missing for `ThreadPool`, `OpenMPExecutor`, `FastFlowExecutor`; thin adapter for TBB | `TBBExecutor( arena )` on a `tbb::task_arena( quota )` |
| `submit` / `wait` / `wait_any` | missing | ADS has only structured fork-join: `bulk`, `invoke` |
| `run_gang( k , f )` | adapter | `ex.run( k , f )`, with limits (i)-(iii) above |

A thin adapter for the parts that exist:

```cpp
template< ADS::WorkerExecutor E > struct AdsExec {        // client side
  E & ex;
  std::size_t concurrency() const { return ex.concurrency(); }
  template< class F > void parallel_for( std::size_t a , std::size_t b , F && f )
  { ADS::parallelFor( ex , a , b , std::forward< F >( f ) ); }
  template< class F > void run_gang( std::size_t k , F && f )
  { ex.run( k , std::forward< F >( f ) ); }   // k <= concurrency(), not nested
};
```

A quota limited to the width of one level is also a thin adapter: `bulk(
std::min( n , q ) , ... )` over a shared counter of the n calls. It does not
bound the threads of the sub-computation, because the calls nested in it steal
from the whole pool (q outer calls with q-wide inner loops can use `min( p ,
q^2 )` threads). A real quota needs pool support.

### Generalization in ADS (proposed)

The generic layer belongs in `Executor.h`, as concepts that the four backends
model; the client keeps only its choice of executor and its configuration.

```cpp
// proposed, Executor.h
template< class E > concept QuotaExecutor = Executor< E > &&
  requires( E & e , std::size_t q ) { { e.split( q ) } -> Executor; };
template< class E > concept TaskExecutor = Executor< E > &&
  requires( E & e , typename E::task_group & g , void ( &f )() )
  { g.spawn( f ); g.wait(); { g.wait_any() } -> std::convertible_to< std::size_t >; };
template< class E > concept GangExecutor = WorkerExecutor< E > &&
  requires( E & e , std::size_t k , void ( &f )( std::size_t ) )
  { { e.try_run( k , f ) } -> std::convertible_to< bool >; };
```

Changes for `ThreadPool`, each with the backend counterpart:

1. `ThreadPool::Team split( std::size_t q )` (proposed): a view with a counter
`reserved <= q`. Its `bulk()` reserves its tokens by a CAS loop on that counter
before pushing (`h = min( n - 1 , q - reserved )`) and releases them as they
return. A thread entering a team call records the team in a `thread_local`, so
nested calls through the view reserve from the same counter. The threads
running team work are then at most q, since a helping thread is already
counted. TBB: a `task_arena( q )`; OpenMP: `num_threads( q )` at the top level
and the team size in task mode; FastFlow: a `ParallelFor` of q workers.
2. `task_group` (proposed) with `spawn( F )`, `wait()` and `std::size_t
wait_any()`: spawned tasks from an `ObjectPool` [`memory/ObjectPool.h`], pushed
on the caller's deque, a pending counter, completions written to an `MPSCInbox<
std::size_t >` that `wait_any()` drains while helping. TBB: `tbb::task_group`;
OpenMP: `omp task` plus `taskwait`; FastFlow: a farm.
3. Cancellation (proposed): `bulk( n , f , std::stop_token )`,
`task_group::cancel()` and `try_run( p , f , std::stop_token )`, checked at
each claim, as the exception path already does; in a run the token is also
passed to the calls, since a call that waits for the others (a barrier) must
see it to return.
4. Gangs (proposed): `bool try_run( p , f )`, which opens the run only if p - 1
workers are idle; runs per team (one run per `Team`, so disjoint gangs
coexist); a documented refusal, at every contract level (not an `ADS_PRE`, which
vanishes at level 0), of a run nested in a run of
the same team (pool) instead of the silent deadlock; a run on another team
from inside a call is admitted when that team has no run open, refused
otherwise (as on feature/wp88-pool-lock-order, section 25.3).

### Status

Partially. Exists: nestable fork-join with caller lending and help-while-wait,
co-scheduled `run()` on 4 backends, pinning. To do in ADS: `split()`/`Team`
with token reservation; `task_group` with `wait_any()`; stop tokens;
`try_run()`, runs per team, a nested-run check; the three concepts above and
their models in the TBB, OpenMP and FastFlow executors.

## 2. MPSC inbox with coalescing

### What exists

`concurrent/MPSCInbox.h` (impl. `concurrent/impl/MPSCInbox.tpp`), `template<
class T , std::size_t B = 64 > class MPSCInbox` (l. 137):

```cpp
void push( T v );                                        // l. 183, any thread, no handle
[[nodiscard]] std::vector< T > take( void );             // l. 209, consumer only
std::size_t takeInto( std::vector< T > & out );          // l. 213
[[nodiscard]] std::vector< T > waitTake( void );         // l. 217, sleeps on EventCount
[[nodiscard]] bool empty( void ) const;                  // l. 228
[[nodiscard]] std::size_t lanes( void ) const;           // l. 233
```

`concurrent/MPSCQueue.h`, `template< class T , std::size_t B = 1024 > class
MPSCQueue` (l. 98): explicit handles `Producer producer()` (l. 238) with
`emplace( Args&&... )` (l. 192), `push()` and `notify()`; consumer `bool
tryPop( T & )` (l. 250), `std::size_t popInto( T * out , std::size_t n )` (l.
286), `waitPop`, `waitPopInto`, `empty()`.

`parallel/Channels.h`: concept `ChannelFamily` (l. 102) with `tryPush( from ,
to , span )` and `drain( me , f )`; families `LockedChannels` (l. 150),
`InboxChannels` on `MPSCInbox` (l. 257), `LaneChannels` on `MPSCQueue` (l. 360)
and `MeshChannels` of p^2 bounded `SPSCQueue`s (l. 466, capacity `c = 1024`),
the default.

`parallel/Mailbox.h`, `template< class Msg , ChannelFamily Ch = MeshChannels<
Msg > , class Co = NoCoalescing > class Mailbox` (l. 297): `send( me , to , x
)` (l. 368), `send( me , to , x , merge )` (l. 420, only with `CoalesceBy< K ,
M >`, l. 203), `flush( me )` (l. 472), `poll( me , f )` (l. 509), `quiescent(
me )` (l. 547), `stop()` (l. 575), `rearm()`, `leftovers()`, counters `sent`,
`batches`, `merged`, `received`, `flushAt( me , to , n )` (l. 786).

`Modification.h`: `coalesce_traits< L >::coalesce( span )` (l. 1568),
`commute_traits< L >` (l. 1647), `coalesceByKey( B , key , compose , hash ,
commute )` (l. 1829), `class Pending` (l. 2076) with `explicit Pending( KeyOf
key = KeyOf() , Compose compose = Compose() , ... )`, `void push( const Var &
)` (l. 2139) and `std::span< const Var > take( Order o = Order::First )`, and
`Batch< S > batch( S & s )` (l. 5128).

Guarantees:

- Ordering. `MPSCInbox`: FIFO per lane, i.e., per thread index (an index freed
  by an ended thread is reused by a later one, which appends after it), and no
  global order: a take visits the lanes in list order. `MPSCQueue`: FIFO per
  `Producer`. Channels and `Mailbox`: FIFO per (sender, receiver) pair, and
  senders interleave arbitrarily.
- Progress. `MPSCInbox::push` is lock-free in steady state: a sequentially
  consistent store of the count, a read of the idle flag, and an exchange per
  block. A thread's first push into any inbox takes a global mutex (index
  registry, tpp l. 44), and the first push of an index into an inbox allocates
  the lane (CAS link) and maybe a directory chunk; a full block with no
  recycled block calls `new`. The consumer is non-blocking (`take`), or
  blocking on `waitTake` (EventCount, one `notify()` per burst). `Mailbox`
  never waits for another worker; a bounded mesh may refuse part of a batch,
  which stays in the outbox.
- Memory reclamation. Single consumer, so no hazard pointers: blocks passed by
  the consumer go back to their lane on a CAS stack and the producer takes them
  by one exchange. Lanes and blocks are freed only by the destructor, so the
  memory is the peak backlog, `ceil( m / B ) + 1` blocks per lane, plus lanes
  for at most 2^16 live thread indices.
- Bounds. `MPSCInbox`, `MPSCQueue`, `LockedChannels`, `InboxChannels`,
  `LaneChannels` are unbounded; `MeshChannels` is bounded.
- Cost. `MPSCInbox`: O(1) per push, O(k + l) per take for k messages over l
  lanes; `Mailbox`: one atomic add per batch at the sender and one at the
  receiver for the termination counter.
- Coalescing. `Mailbox` with `CoalesceBy< K , M >` merges at the sender, in its
  outbox for one destination, before the batch is pushed: `merge( pending , x
  )` returns true to absorb x into the last message of key `K()( x )`; a plain
  send or a refused merge closes the key's run, so no message moves past
  another of its key; the map is cleared at each accepted push. The consumer
  sees only the merged form, and termination, `stop()` and `leftovers()` stay
  exact. Merging is per sender, never across senders, and `Mailbox` needs p
  workers with fixed indices (only worker `me` calls with `me`). `Pending` and
  `coalesceByKey` merge per key with commutation barriers and give net events
  only; `batch( s )` gives observers the coalesced span. Nothing in
  `Modification.h` is thread-safe.

### Generalization in ADS (proposed)

A coalescing hook can sit at two points. At push, merging is safe only on items
not yet published (producer-local), which needs a flush. At drain, the consumer
alone merges across producers. The drain-side form needs no new
synchronization, and its semantics already exist in `Pending`:

```cpp
// proposed, concurrent/MPSCInbox.h
template< class P >                          // P has push( const T & )
std::size_t takeInto( P & sink );            // consumer: every message, per-lane FIFO
// proposed, concurrent/CoalescingInbox.h
template< class T , class KeyOf , class Merge , std::size_t B = 64 >
class CoalescingInbox {
 public:
  void push( T v );      // stage in this thread's lane; Merge( staged , v ) -> bool
  void flush( void );    // publish this thread's staged items, one count store
  template< class F > std::size_t drain( F && f );   // consumer, merged form only
  [[nodiscard]] std::uint64_t merged( void ) const;
};
```

`push` would reuse the outbox logic of `Mailbox::send( me , to , x , merge )`,
factored into a shared detail class (`detail::CoalescingOutbox< Msg , Co >`) so
that both use one copy. The drain-side case is `takeInto( pending )` with an
ADS `Pending`: the client gives only `KeyOf`, `Compose` and `commute_traits`,
i.e., its own modification semantics.

### Status

Partially. Exists: lock-free unbounded MPSC with per-producer FIFO and batched
wake-ups; sender-side keyed coalescing in `Mailbox` with exact termination;
single-threaded per-key consolidation in `Pending`. To do in ADS: (i)
`MPSCInbox::takeInto( sink )` templated on a sink; (ii) the outbox coalescing
of `Mailbox` factored into `detail::CoalescingOutbox`; (iii) `CoalescingInbox`
on (i)-(ii) for producers without a fixed worker index; (iv) a bounded variant
or a backlog limit for `MPSCInbox`, if back-pressure is needed.

## 3. Stable sequence for dynamic objects

### What exists

- `sequence/List.h`, `template< class T , bool Pooled = true > class List` (l.
  116): a circular doubly-linked list with a sentinel, `using Pos = Cell *` (l.
  132). `Pos insert( Pos p , const T & v )` (l. 208, before p), `Pos remove(
  Pos p )` (l. 225), `read`/`write`, `push_back`, `push_front` (l. 364, 367),
  bidirectional `iterator` with `explicit Iterator( Cell * )` and `Cell *
  cell()`, `Pos position( std::size_t i )` (l. 391), `void absorb( List & l2 )`
  (l. 481), `void takeFirst( List & l2 )` (l. 511), `List truncate( std::size_t
  i )` (l. 475). Element addresses are stable: a cell never moves and an
  iterator stays valid until its cell is removed. Insert and remove by position
  are O(1); `position( i )` and the rank of a cell are O(n). `absorb` is O(1),
  or O(log n) with `Pooled` (the pool of `l2` is adopted). `takeFirst` with
  `Pooled` builds a new cell, so the address changes. There is no `splice` of
  one cell and no `erase( iterator )` named as in std (`remove( it.cell() )`
  does it).
- `sequence/TieredVector.h`, `template< class T , class A > class TieredVector`
  (l. 106): `operator[]` O(1), `insert( i , x )`/`erase( i )` (l. 210, 238) O(1
  + min{ i , sqrt n , n - i }) amortized, and std-style `insert`, `emplace`,
  `erase` by iterator (l. 378-412) and `rankOf( const_iterator )` (l. 422).
  Items move on every insert or erase: there is no address stability, and an
  iterator is (container, index), so it points to a different element after a
  shift.
- `dictionary/PositionIndex.h`, `template< class T , class H = FastHash< const
  T * > > class PositionIndex` (l. 107), `using Position = std::uint32_t`:
  `Position find( const T * )` (l. 124), `insert( const T * , Position )` (l.
  132), `erase( const T * )` (l. 135), `assign( range )` (l. 142), `void
  renumber( std::span< const Position > E )` (l. 171), O(N + m + e/64) for a
  bulk erasure; it is also an observer of `ObservableArray`
  (`sequence/ObservableArray.h`, `erase_bulk` l. 234) that follows a vector of
  pointers. Position-of is O(1) expected; an erasure from the vector costs the
  vector shift plus one renumber pass, so it pays off in batches.
- `sequence/OrderMaintenanceList.h` (l. 100), `using Element = const Node *`:
  `Element addAfter( Element , const T & )` (l. 160, O(1) amortized), `remove(
  Element )` (l. 165), `testBefore( a , b )` (l. 170, O(1)), `first()`,
  `next()`. Handles are stable; it gives order comparisons, not ranks.
- `sequence/TreapList.h`, `sequence/SkipListSequence.h`: O(log n) expected by
  rank, but no node handle and no parent links, hence no position-of.
- `memory/PageHeap.h` (`template< std::size_t C > class PageHeap`, l. 92; `void
  * local( std::size_t c )` l. 163, `void * more( std::size_t c )` l. 199,
  `void give( Page * , void * )` l. 217, `static Page * pageOf( void * )` l.
  141) and `memory/ObjectPool.h` (`T * make( Args&&... )` l. 179, `void free( T
  * )` l. 193): slot addresses are stable until freed, O(1) per operation, and
  successive allocations land close in memory. There is no order.

No single structure has all four of: stable addresses, O(1) insert and erase by
handle, O(log n) position-of, and a std::list face.

### Generalization in ADS (proposed)

An order-statistic list in `sequence/`, with nodes from `ObjectPool` (or
`PoolResource` on `PageHeap`) and a std::list face:

```cpp
// proposed, sequence/RankedList.h
template< class T , class A = HugePageAllocator< T > >
class RankedList {
 public:
  using iterator = /* bidirectional, valid until its element is erased */;
  iterator push_back( T v );  iterator insert( const_iterator pos , T v );
  iterator erase( const_iterator pos );            // O(1) amortized
  void splice( const_iterator pos , RankedList & o , const_iterator it ); // relink, address kept
  [[nodiscard]] std::size_t rankOf( const_iterator it ) const;  // O(log n)
  [[nodiscard]] iterator at( std::size_t i );                    // O(log n)
  static iterator iteratorOf( T * p );            // from an element address
};
```

A realization in the existing style is a `List` cut into blocks of O(log n) to
O(sqrt n) cells, each cell with a pointer to its block, plus a `Fenwick`
[`sequence/Fenwick.h`] or a treap over the block sizes. Insert and erase update
one block count; `rankOf` adds the prefix of the blocks to the offset inside
the block. Iteration follows the list order. Cross-list `splice` keeps the
address only if both lists share the allocator, so `Pooled` lists would need a
shared pool; `List::takeFirst` could gain the same relinking when the pools are
the same. Smaller changes to existing code: `List::erase( const_iterator )`,
`List::splice` within one list, and `ObjectPool` shared by several lists.

### Status

Partially. Exists: stable-address `List` (O(1) by handle, O(n) rank),
`PositionIndex` (O(1) position-of in a vector, batch renumbering),
`OrderMaintenanceList` (O(1) order tests), stable slots in
`PageHeap`/`ObjectPool`. To do in ADS: (i) `RankedList` as above (handles,
O(log n) `rankOf`, `splice`); (ii) std names on `List` (`erase( iterator )`,
`splice`); (iii) a pool shared among lists, so that
`absorb`/`takeFirst`/`splice` keep addresses with `Pooled`.
