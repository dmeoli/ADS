# 25. Parallelism {#ch-25}

[Source: `include/ADS/parallel/Executor.h`, `ThreadPool.h`,
`FastFlowExecutor.h`, `OpenMPExecutor.h`, `TBBExecutor.h`, `Affinity.h`,
`Scratch.h`, `ParallelPrimitives.h`, `ParallelMerge.h`, `ParallelSort.h`,
`ParallelNumeric.h`,
`ParallelGraph.h`, `ParallelText.h`, `SpeculativeFor.h`,
`ParallelGreedy.h`, `ParallelShortestPaths.h`, `Channels.h`, `Farm.h`,
`Mailbox.h`, and their `impl/*.tpp`; `include/ADS/interop/parallel/`
`StdParExecutor.h`, `SenderExecutor.h`, `TaskflowExecutor.h`,
`KokkosExecutor.h`]

We are concerned in this chapter with the algorithms of the library that run on
the threads of one machine with shared memory, and with the layer that gives
them those threads. Each parallel algorithm of `ADS/parallel` takes an
*executor* as its first argument, i.e., an object that runs a batch of calls on
its threads and returns when all have returned. It gives the result of its
sequential version, in most cases bit for bit (cf. [Lemma
25.7](25-parallel.md#lem-25-7)), since the order of the operations that may
round does not depend on the threads. Only the executor knows the threads;
hence, one algorithm runs on the pool of the library, on FastFlow, on OpenMP,
on oneTBB and on the calling thread alone. We first fix the model of the costs
([§25.1](25-parallel.md#sec-25-1)), then describe the executors
([§25.2](25-parallel.md#sec-25-2) to [§25.5](25-parallel.md#sec-25-5)) and the
patterns and the primitives on sequences that the algorithms share
([§25.6](25-parallel.md#sec-25-6)). Next come the algorithms: the merge and the
sorts ([§25.7](25-parallel.md#sec-25-7)), the products of matrices
([§25.8](25-parallel.md#sec-25-8)), the visits of graphs, the suffix array and
the LCP array ([§25.9](25-parallel.md#sec-25-9)), the deterministic
reservations and the greedy algorithms built on them
([§25.10](25-parallel.md#sec-25-10) and [§25.11](25-parallel.md#sec-25-11)),
and the shortest paths by steps ([§25.12](25-parallel.md#sec-25-12)). Last, we
describe the runtime of the long-lived workers that talk by messages: their
channels ([§25.13](25-parallel.md#sec-25-13)), the farm with feedback
([§25.14](25-parallel.md#sec-25-14)) and the mailbox with the detection of the
termination ([§25.15](25-parallel.md#sec-25-15)), and the groups of tasks,
which take their tasks one at a time and return each as it ends
([§25.16](25-parallel.md#sec-25-16)). We use the concurrent
structures on which the executors rest (the deque of work stealing, the queues,
the event count) through their operations only; they are described in [Chapter
24](24-concurrent.md#ch-24). In the sets of [§1.9](01-introduction.md#sec-1-9),
the headers of this chapter are all advanced, while `Executor.h` is in the core
that the two sets include and the executors on the runtimes of a program
(`interop/parallel/`, [§25.4](25-parallel.md#sec-25-4)) are of the set interop.

## 25.1 Work, depth and schedules {#sec-25-1}

A parallel computation is an oriented acyclic graph of *tasks*, with an arc
from a task to each task that cannot start before it ends; the fork and join of
two calls (`parallelInvoke()`) and the loop whose iterations are independent
(`parallelFor()`) are the two ways in which the algorithms of the chapter build
it. We call *work* $W$ the time of all the tasks, i.e., the time of the
computation on one thread. Similarly, the *depth* (or span) $D$ is the time of
a longest path of the graph, i.e., the time on infinitely many threads, and the
ratio $W / D$ is the *parallelism*, the largest number of threads that can be
kept busy. An algorithm is *work-efficient* when its work is, up to a constant
factor, the time of the best sequential algorithm. All the algorithms of the
chapter are so (save the overheads stated with each of them), and therefore on
one thread they lose only a constant factor. [Table
25.1](25-parallel.md#tab-25-1) collects the symbols used throughout.

<span id="tab-25-1"></span>**Table 25.1.** The symbols of the chapter.

| Symbol | Meaning |
|---|---|
| $p$ | the threads of an executor, its `concurrency()`, the calling thread included where it works |
| $W$, $D$ | the work and the depth of a computation |
| $T_p$ | the time on $p$ threads, so that $T_1 = W$ and $T_\infty = D$ |
| $g$, $B$, $\bar{B}$ | the grain, i.e., the least number of indices of a block of a loop (`kGrain` $= 1024$ by default), the number of blocks, and the most blocks of a loop (`kBlocks` $= 4096$ by default) |
| $\oplus$ | an associative operation of a reduction or of a prefix sum |
| $n$, $m$ | the items of the input; the nodes and the arcs of a graph |

Two lower bounds hold for any schedule, since $p$ threads do at most $p$
units of work in a unit of time and the tasks of a path run one after the
other:

$$
T_p \ge W / p , \qquad T_p \ge D . \tag{25.1}
$$

The *speedup* is $T_1 / T_p$, at most $p$ by (25.1), and it is *linear* when
it is $\Theta( p )$, which requires a parallelism $W / D$ larger than $p$.
We remark that the model counts the operations and leaves out the moves of
the memory. Yet, several algorithms of the chapter (the product of a sparse
matrix by a vector, the distribution of the sort) are bound by the bandwidth
of the memory, which the threads of a socket share; for them the number of
passes over the memory, which we state with each algorithm, usually predicts
the speedup better than (25.1).

A schedule is *greedy* if it never leaves a thread idle while a task is
ready to run. This bound, due to [Graham
1969](Z-bibliography.md#ref-graham1969) and stated for the computations of
known depth by [Brent 1974](Z-bibliography.md#ref-brent1974), shows that any
greedy schedule is within a factor of 2 of the best one (cf. (25.1)).

<span id="lem-25-1"></span>**Lemma 25.1.** *A greedy schedule on $p$ threads
runs in time*

$$
T_p \le W / p + D . \tag{25.2}
$$

*Proof.* We split each task of time $t$ into a chain of $t$ tasks of unit time,
which changes neither $W$ nor $D$, nor the greedy schedules. At each unit of
time either all the $p$ threads work, which can happen at most $W / p$ times,
or some thread is idle. In the second case all the ready tasks run. In that
case the first task of each longest path among the tasks left is ready, and
therefore the depth of what is left decreases by 1, which can happen at most
$D$ times. $\square$

The patterns of [§25.6](25-parallel.md#sec-25-6) approach the greedy
schedule from the side of the data: a loop is cut into $B$ blocks, which the
threads claim one at a time from a shared counter, so that a thread is idle
only when no block is left (the *dynamic schedule*).

<span id="lem-25-2"></span>**Lemma 25.2.** *Let $p$ threads that start
together claim $B$ blocks of work $w_0 , \ldots , w_{B-1}$ one at a time,
each claiming the next block as soon as it ends the previous one. Then the
last block ends by $\sum_b w_b / p + \max_b w_b$; for blocks of equal work
$W / B$, this is $( W / p ) ( 1 + p / B )$.*

*Proof.* Let $t^*$ be the instant at which the last block is claimed. Until
$t^*$ no thread is idle, since a thread that ends a block before $t^*$ finds
one more to claim; hence, $p t^* \le \sum_b w_b$. Each block ends at most
$\max_b w_b$ after its claim, which comes at $t^*$ at the latest. $\square$

The cut into at most $\bar{B}$ blocks of at least `kGrain` indices trades
the loss $p / B$ of [Lemma 25.2](25-parallel.md#lem-25-2) against the cost
of the claims, compare-and-swaps on a shared line of the cache; with $B <
p$ blocks at most $B$ threads work, an efficiency of $( B / p ) / \lceil B /
p \rceil$. The default of 4096 blocks (since 0.2.0, as is the last
parameter `blocks` that sets $\bar{B}$; before, 256 blocks and no such
parameter) gives a block to each of the threads of a machine of hundreds of
them as soon as a loop has $4096 g$ indices, and its claims stay few, since
the pool claims runs of consecutive blocks
([§25.3](25-parallel.md#sec-25-3)), whose bound is that of [Lemma
25.4](25-parallel.md#lem-25-4); a sum of $10^6$ integers of 64 bits has
blocks of $g = 1024$ indices, 8 KB. A loop whose calls cost very different
times (e.g., one on the nodes of a frontier of a graph) passes a smaller
grain.

## 25.2 Executors {#sec-25-2}

An executor runs the calls $f( 0 ) , \ldots , f( n - 1 )$ on its threads and
returns when all have returned (`bulk( n , f )`), and gives the number of its
threads (`concurrency()`); these two operations make the concept `Executor` of
`Executor.h`, which all the parallel algorithms of the library require of
their first argument. An executor may also have `invoke( f , g )`, which runs
two calls in parallel; `parallelInvoke()` uses it when it is there, and
otherwise makes it from a `bulk()` on two indices ([Algorithm
25.1](25-parallel.md#alg-25-1)). Of the executors, `Sequential` is the
simplest: it makes the calls in their order on the calling thread and is the
reference against which the others are tested. [Table
25.2](25-parallel.md#tab-25-2) compares the five executors of the library
and the four on the runtimes that a program may already have
([§25.4](25-parallel.md#sec-25-4)).

<span id="tab-25-2"></span>**Table 25.2.** The executors and the way they
schedule the calls; FastFlow, OpenMP and oneTBB are compiled only with the
options `ADS_WITH_FASTFLOW`, `ADS_WITH_OPENMP` (or the flag `-fopenmp`) and
`ADS_WITH_TBB`, all off by default, and the last four only where the headers
of their runtime are found.

| Executor | Threads | `bulk( n , f )` | `invoke( f , g )` | A call nested in a call |
|---|---|---|---|---|
| `Sequential` | the caller | the calls in order | $f$, then $g$ | in order |
| `ThreadPool` | $p - 1$ workers and the caller | $\min\{ p - 1 , n - 1 \}$ seats on the board of the pool (tokens on the deque of the caller for a nested job), taken by the others, each claiming calls by a compare-and-swap | $g$ pushed on the deque, $f$ run, $g$ taken back unless stolen | on all the threads, at any depth |
| `FastFlowExecutor` | $p$ workers, the caller waiting | a `ParallelFor` of FastFlow on $\max\{ n , p \}$ indices, chunks of 1 | by `bulk()` | in order on its thread |
| `OpenMPExecutor` | $p$, the caller included, or the team of the caller in a region | `omp parallel for`, dynamic chunks of 1, or `omp taskloop` in a region | by `bulk()` on 2 indices | as tasks of the team |
| `TBBExecutor` | an arena of $p$, one of the program or the current one, the caller included | `parallel_for` of oneTBB, a task per index | `parallel_invoke` | as tasks of the arena |
| `StdParExecutor` | those of the backend of the standard library | `std::for_each` of the policy on the indices | by `bulk()` | as the backend nests |
| `SenderExecutor` | those of the scheduler | `sync_wait()` of `schedule( s )` and `bulk( par , n , f )` | by `bulk()` | in order on its thread |
| `TaskflowExecutor` | the workers of Taskflow | a graph of one `for_each_index`, run or co-run | by `bulk()` | co-run by the worker |
| `KokkosExecutor` | those of a space of the host | `parallel_for` of a `RangePolicy`, then `fence()` | by `bulk()` | in order on its thread |

The two concepts, the executor that runs everything on the calling thread,
and the fork and join that the patterns build on are declared as

```cpp
// declarations of <ADS/parallel/Executor.h>
template< class E >
concept Executor =
  requires( E & e , std::size_t n , void ( &f )( std::size_t ) )
{
   { e.concurrency() } -> std::convertible_to< std::size_t >;
   e.bulk( n , f );
   };

template< class E >
concept WorkerExecutor =
  Executor< E > && requires( E & e , std::size_t p ,
                             void ( &f )( std::size_t ) ,
                             typename E::lock_type & l )
{
   e.run( p , f );
   l.lock();
   l.unlock();
   { l.try_lock() } -> std::convertible_to< bool >;
   };

class Sequential
{
 public:
 static constexpr std::size_t concurrency( void );
 template< class F >
 static void bulk( std::size_t n , F && f );
 template< class F , class G >
 static void invoke( F && f , G && g );
 using lock_type = std::mutex;
 template< class F >
 static void run( std::size_t p , F && f );
 };

template< Executor E , class F , class G >
void parallelInvoke( E & ex , F && f , G && g );
```

and a recursive sum by fork and join reads, on any executor,

```cpp
ADS::ThreadPool pool;  // p = the processors
std::vector< long > v( 1 << 20 , 1 );
std::function< long( std::size_t , std::size_t ) > sum =
  [ & ]( std::size_t lo , std::size_t hi ) -> long {
 if( hi - lo <= 4096 )
  return( std::accumulate( v.begin() + lo , v.begin() + hi , 0L ) );
 long a = 0 , b = 0;
 const std::size_t m = lo + ( hi - lo ) / 2;
 ADS::parallelInvoke(
   pool , [ & ]() { a = sum( lo , m ); } , [ & ]() { b = sum( m , hi ); } );
 return( a + b );
 };
long s = sum( 0 , v.size() );  // s is 1048576
```

<span id="alg-25-1"></span>**Algorithm 25.1.** The fork and join of two
calls on any executor.

--8<-- "generated/Executor-parallelInvoke.pseudo.md"

We remark that the contracts do not depend on the executor. A call may run on
any thread, and the calls on distinct indices must not race. An exception
thrown by a call stops the claim of new blocks and is thrown again by the
algorithm, once the calls already started have returned; the first exception is
kept under a mutex, while a relaxed flag makes the other calls stop claiming,
and therefore a failure costs one lock and the common case none.

## 25.3 The pool of threads {#sec-25-3}

`ThreadPool` is the executor of the library on `std::thread`. A pool of $p$
threads starts $p - 1$ of them, the *workers*. In addition, the thread that
calls one of its operations is the $p$-th, which works as the others do until
its call returns. Threads outside the pool take the place of the $p$-th one at
a time (the others wait on a mutex), while a thread of the pool keeps its
place, which it finds in a variable of the thread: a stack of the pools whose
calls the thread is in, each with its place there, on which a worker has its
pool at the bottom and a call of a pool not on the stack pushes it until it
returns (since 0.2.0). A thread inside a call of a pool $A$ that calls a pool
$B$, whose call calls $A$ again, thus finds $A$ below $B$ and keeps its place
in $A$, instead of waiting for the place of the $p$-th that it holds itself.
The locks of the pool obey two rules (since 0.2.0), by which a thread that
holds a place of a pool never waits for a mutex of a pool, and hence no two
threads wait for each other on them: (i) `bulk()` and `invoke()` wait for the
place of the $p$-th only on a thread whose stack is empty, i.e., that holds no
place of any pool, while on a thread inside a call of another pool they take it
if it is free and otherwise make their calls on the caller, one after the other
(two threads, each in a call of one of two pools that calls the other, would
otherwise wait for each other forever); (ii) `run()` takes the mutex of the
runs before the place of the $p$-th, never while it holds the place of its own
pool, since a run nested in a call of the pool is refused
([§25.5](25-parallel.md#sec-25-5)), and waits for the two only on a thread
whose stack is empty; on a thread inside a call of another pool it takes them
if they are free, and otherwise violates its precondition and throws
`contract_violation`, at every level of the contracts, rather than make its
calls one after the other on the caller, since the calls of a run may wait for
each other (two runs of two pools, each in a call of the other, would otherwise
wait for each other forever). The entry of a call is thus one ordered protocol:
`run()` takes the mutex of the runs and then the place of the $p$-th, `bulk()`
and `invoke()` the place alone, and each releases them on return. The mutex of
the runs is held only by the caller of a run, from its entry to its return, and
the place of the $p$-th by a caller from outside the pool for the time of its
call. A thread that waits for the place holds at most the mutex of the runs of
the same pool, since its stack is empty, and a thread that holds the place
waits for no mutex at all, since its stack is not; a chain of waits has
therefore at most two links (a caller of `run()` waiting for the mutex of the
runs, held by another caller that waits for the place, held by a call that
waits for nothing) and no cycle, and each holder releases what it holds as soon
as its calls return. The mutex promises no fairness: a caller of `run()` that
holds the mutex of the runs may wait while later calls of `bulk()` take the
place before it. Each of the $p$ places, a
*slot*, is a deque of work stealing of [Chase and Lev
2005](Z-bibliography.md#ref-chase2005) (`WorkStealingDeque`, cf.
[§24.5](24-concurrent.md#sec-24-5)) together with the state of a generator of
random numbers, on separate lines of the cache. A thread pushes on its deque
the tasks that the others may take, takes them back from the bottom, and lets
the others steal them from the top. This is the scheduling by work stealing of
Cilk ([Frigo, Leiserson and Randall 1998](Z-bibliography.md#ref-frigo1998)),
which leaves to the thieves the oldest tasks, usually the largest ones; unlike
the work-first principle of Cilk, however, the deques hold the tasks of the
calls not yet started (`g` of `invoke()`, the tokens of `bulk()`) rather than
the continuations of the caller. A worker that finds its deque empty tries the
deques of the others, from a random one and then in turn. If all are empty, it
looks again for a while, its *budget*, and then sleeps on an event count
([§24.10](24-concurrent.md#sec-24-10)); the event count wakes it when a task is
pushed, and costs the pusher a light fence and the read of a line when nobody
sleeps. A worker woken from its sleep arrives 10 to 50 microseconds late, and
on a core that the governor of the frequency may have slowed down meanwhile, so
that the next parallel phase may run up to twice as slow; a worker that looks
for long, instead, burns its core while the program runs sequentially. The
budget therefore follows the *gaps* that the worker sees (since 0.2.0, with
the parameter `maxSpin`; before, a worker slept after looking for `spin`),
a gap being the time from the moment it found no task to the one it found
a task. It is twice the longest gap of the current window of $5 S$ and of
the one before, kept between
the parameters $s \le S$ of the constructor (`spin` and `maxSpin`, in
nanoseconds, 2 ms and 200 ms by default, the second that of the runtimes of
OpenMP that look for longest), and it goes back to $s$ after a gap longer than
$S$. Thus the workers of a program that calls the pool at a steady pace stay
awake across its sequential steps, while those of a program that went
sequential sleep after at most $S$, and after $s$ from then on. While it looks,
a worker pauses ever longer between the looks, up to 64 pauses of the
processor, and beyond $s$ it yields its core to the other threads of the
machine between them.

**The jobs of `bulk()`.** A call of `bulk( n , f )` puts a *job* on the stack
of the caller: a counter $\mathit{next}$ of the calls not yet claimed, and a
count $\mathit{out}$ of the places of the job given out. It gives out $h =
\min\{ p - 1 , n - 1 \}$ places. If no other job holds it, they are the *seats*
of the job on the *board* of the pool, one word on a line of its own, with a
bit set while a caller holds it, the number $g$ of its publication and the
seats left; the caller sets the bit and $g + 1$ by a compare-and-swap, writes
the address of the job beside the word, and then the $h$ seats, with release.
An idle thread reads the board before the deques, and takes a seat by a
compare-and-swap that lowers the seats of the word it read, after reading the
address of the job; since the board is published again only after its holder
withdraws it, which changes the word, a seat belongs to the job read with the
word. Otherwise (the board held by a job of an enclosing call, or by another
caller) the places are $h$ *tokens*, each a pointer to the job, pushed on the
deque of the caller ([Figure 25.1](25-parallel.md#fig-25-1)). The board is new
in 0.2.0: before, the jobs of `bulk()` gave out tokens only, and a thread found
one by looking through the deques, from a random one and then in turn, i.e., by
about $p / 2$ reads of the lines of other deques per start, while a seat is one
read and one compare-and-swap on one line. A thread that holds a place (a
thread with a seat, a thief, or the caller) claims calls from the counter until
none is left, a run of $k = \max\{ 1 , \lfloor r / ( 2 p ) \rfloor \}$
consecutive calls at a time when $r$ are left, by a compare-and-swap from
$\mathit{next}$ to $\mathit{next} + k$ (the guided self-scheduling of
[Polychronopoulos and Kuck 1987](Z-bibliography.md#ref-polychronopoulos1987),
since 0.2.0; before, one call per fetch-and-add). Each claim leaves at most $(
1 - 1 / ( 4 p ) ) r$ calls while $r \ge 4 p$, and hence a job of $n$ calls
makes at most $4 p ( \ln( n / ( 4 p ) ) + 1 )$ claims, while the last ones, of
one call each, keep the balance of a claim per call. Then the thread gives its
place back by decrementing $\mathit{out}$, its last access to the job.
Meanwhile, the caller claims calls as well, withdraws the board by an exchange
that returns the seats nobody took, or takes back from the bottom of its deque
the tokens that nobody stole, and waits for $\mathit{out}$ to reach 0
([Algorithm 25.2](25-parallel.md#alg-25-2)). While it waits, it runs the tasks
it steals, and therefore helps a call nested in a call $f( i )$ of another
thread. Note that no task is allocated: the tasks of the pool are the places of
the jobs and the pending calls of `invoke()`, all on the stacks of the threads
that wait for them. A thread that waits steals from the deques first and then
takes a seat of the board, so that it helps a job of either kind.

![Figure 25.1. The deques of a `ThreadPool` of
$p = 4$ threads after the caller (slot 0) has pushed the $h = 3$ tokens of a
job $J$ of `bulk()` (violet), and after two thieves have stolen one token
each from the top; a stolen token leaves the deques, and the two thieves
run it with their own deques empty. The caller and the two thieves then
claim the calls of $J$ from its counter $\mathit{next}$, and the token
left is taken back by the caller. The tokens are those of a job that finds
the board held; a job on the board leaves the deques
untouched.](../figures/parallel-pool.svg){#fig-25-1}

The public members of the pool are

```cpp
// declarations of <ADS/parallel/ThreadPool.h>
class ThreadPool
{
 public:
 explicit ThreadPool( std::size_t p = 0 , std::int64_t spin = 2000000 ,
                      std::int64_t maxSpin = 200000000 );
 std::size_t concurrency( void ) const;
 template< class F >
 void bulk( std::size_t n , F && f );
 template< class F , class G >
 void invoke( F && f , G && g );
 using lock_type = std::mutex;
 template< class F >
 void run( std::size_t p , F && f );
 };
```

where $p = 0$ stands for the hardware threads of the machine, and `spin`
and `maxSpin` are the least and the most time, in nanoseconds, during
which an idle thread looks for work before it sleeps (`ThreadPool( p , 0 ,
0 )` has workers that sleep at once). A constructor that cannot start one of
its threads (e.g., when their stacks exceed a limit of the address space)
stops and joins those it has started, and then throws the exception of
`std::thread`, so that the caller sees the failure and no thread outlives
the pool.

<span id="alg-25-2"></span>**Algorithm 25.2.** The `bulk()` of `ThreadPool`:
a job of seats on the board, or of tokens on the deques of Chase and Lev.

--8<-- "generated/ThreadPool-bulk.pseudo.md"

In Algorithm 25.2, the procedure $\mathrm{work}$ is the body of a place. When a
call throws, its exception is kept and the counter is set to $n$, at which the
other threads stop claiming and stop their runs (line 14); a thread with a seat
or a token gives it back by a decrement of $\mathit{out}$ with release, its
last access to the job. The take-back of line 7 stops at the first task that
is not a token of the job, and pushes it again.

<span id="lem-25-3"></span>**Lemma 25.3.** *Each deque holds only the tokens
of jobs whose `bulk()` has not returned and the pending calls of `invoke()`
that has not returned, in the order in which their calls were entered; hence
the take-back of [Algorithm 25.2](25-parallel.md#alg-25-2) takes only tokens
of the job it serves. A seat taken on the board belongs to the job whose
address was read with the word that the seat lowers, and a job never
outlives the frame that holds it.*

The lemma holds also when an allocation throws: `bulk()` makes the room of
all its tokens in the deque (`WorkStealingDeque::reserve()`,
[§24.5](24-concurrent.md#sec-24-5)) before it pushes the first, and the
pushes after it cannot throw, so that a doubling that fails throws before
any token of the job is on the deque (since 0.2.0; before, it could throw
after some of them, which a thief could then run on a frame already
unwound).

*Proof.* By induction on the calls of one thread, which nest. A call of
`bulk()` pushes its tokens above what the enclosing calls left on the deque.
A call nested in it (in $\mathrm{work}( J )$, or in a task that it runs
while waiting) returns before it, having taken back or seen stolen what it
pushed. Hence, when the caller of $J$ starts the take-back, the bottom of
its deque holds the tokens of $J$ not stolen, and below them only tasks of
the enclosing calls, at which the loop stops. A token that a thief holds
keeps $\mathit{out}$ above 0 until it is given back. For the board, the
address of the job is written by its holder before the release of the seats,
and changed only by a later holder, after the exchange that withdraws $J$; a
compare-and-swap that lowers a word with the seats of $J$ precedes that
exchange in the order of the modifications of the word, and therefore its
thread read the address of $J$, and $J$ counts the seat in $\mathit{out}$
until the thread gives it back; the seats left are taken out of
$\mathit{out}$ by the exchange, after which no seat of $J$ is taken, since
the numbers $g$ of the publications differ. Finally, `bulk()` returns only
when $\mathit{out} = 0$, i.e., after the last access of each thread to $J$.
$\square$

<span id="lem-25-4"></span>**Lemma 25.4.** *Let the $n \ge p$ calls of a job
cost $c$ each, and let the thread $k$ of the pool start claiming them at the
instant $s_k$ after the push of the tokens ($s_0 = 0$ for the caller). Then the
job ends by $n c / p + c + \frac{1}{p} \sum_k s_k$; if the steals of the tokens
follow one another at intervals of $\sigma$, this is at most $n c / p + c + (
p - 1 ) \sigma / 2$.*

*Proof.* Let the run that ends last be claimed at the instant $t$, with $r$
calls left, and have $m$ calls. As in the proof of [Lemma
25.2](25-parallel.md#lem-25-2), calls were left at every instant before $t$,
and hence a thread that started before $t$ is busy from $s_k$ to $t$, on calls
claimed before $t$, which are $n - r$. Hence, $\sum_k ( t - s_k ) \le ( n - r
) c$, i.e., $t \le ( n - r ) c / p + \frac{1}{p} \sum_k s_k$, and the job ends
at $t + m c$. If $m = 1$, this is at most $n c / p + c + \frac{1}{p} \sum_k
s_k$, since $r \ge 1$. Otherwise $m \le r / ( 2 p )$, and $t + m c \le n c /
p - r c / ( 2 p ) + \frac{1}{p} \sum_k s_k$, which is less. Now, the seats lie
on one word and the tokens on one deque, and they are taken one at a time, by a
compare-and-swap each; thus, $s_k \le k \sigma$, whose mean over $k = 0 ,
\ldots , p - 1$ is $( p - 1 ) \sigma / 2$. $\square$

The serialized seats and steals of [Lemma 25.4](25-parallel.md#lem-25-4) are
the price of a job that allocates nothing; a seat is the cheaper of the two,
since a thread finds it on one line instead of looking for the deque of the
caller. One can instead let the thieves spread the
tokens over the deques, at the price of a task per thread. With $p$ in the
tens and $\sigma$ the time of a compare-and-swap on a line that moves
between cores, the term is usually small against $n c / p$ for the jobs of
the patterns of [§25.6](25-parallel.md#sec-25-6), which have at least a
grain of indices per block.

**The fork and join.** `invoke( f , g )` pushes $g$ as a task on the deque
of the caller and runs $f$; then it takes $g$ back and runs it, unless a
thief stole it, in which case it waits for $g$ while stealing other tasks
([Algorithm 25.3](25-parallel.md#alg-25-3)). This is a join by stealing any
task: a thread that waits still works, on tasks that some thread would
otherwise run later, taken from a random victim first and then from every
deque in turn. It is not the leapfrogging of [Wagner and Calder
1993](Z-bibliography.md#ref-wagner1993), in which the thread that waits steals
only from the thief of $g$. If
the take finds a task other than $g$, the task belongs to an enclosing call
(cf. [Lemma 25.3](25-parallel.md#lem-25-3)), and it is pushed back for that
call. A stolen task runs in a frame of its own (since 0.2.0): the mark of
the caller of a run, which `isRunCaller()` reads
([§25.5](25-parallel.md#sec-25-5)), is cleared for it and put back when it
returns, since the task is not a call of that run; the stack of the pools of
the thread is kept, since the thread still holds their slots, so that a
`bulk()` nested in the task follows the rules of the locks above, and so is the
mark of a runtime that does not nest ([§25.4](25-parallel.md#sec-25-4)), since
the thread is still held by it.

<span id="alg-25-3"></span>**Algorithm 25.3.** The `invoke()` of
`ThreadPool` ([Wagner and Calder 1993](Z-bibliography.md#ref-wagner1993)).

--8<-- "generated/ThreadPool-invoke.pseudo.md"

Since the pool schedules by work stealing, we recall the classic bound on the
scheduler of [Blumofe and Leiserson 1999](Z-bibliography.md#ref-blumofe1999)
from which it derives; the bound is stated for an abstract scheduler, and
we say after it which of its hypotheses the pool meets.

<span id="thm-25-1"></span>**Theorem 25.1 (Blumofe and Leiserson).** *Let a
fully strict computation (one in which each join waits only for the tasks
forked by its own task) have work $W$, the number of its unit steps, and
depth $D$, the number of the steps of its longest chain of dependences. Let
it be run by $p$ processors, each of which pushes the tasks it forks at the
bottom of its deque and takes them from there, and, when its deque is
empty, makes steal attempts at the top of the deque of a victim chosen
uniformly at random, independently of the other attempts, each attempt
taking one step. Then the expected time is $W / p + O( D )$, and the
expected number of the steal attempts is $O( p D )$.*

*Proof.* This is the bound on the time and on the steal attempts of the
algorithm Work-Stealer of [Blumofe and Leiserson
1999](Z-bibliography.md#ref-blumofe1999), proved there by a delay-sequence
argument for fully strict computations under exactly the hypotheses above;
a shorter proof by a potential, which weighs each ready task exponentially
in the depth left below it and shows that $p$ consecutive attempts lower the
potential by a constant fraction with constant probability, is that of
[Arora et al. 2001](Z-bibliography.md#ref-arora2001) (their dedicated
case). Each step of a processor is a step of work, at most $W$ in all, or a
steal attempt, $O( p D )$ in expectation, and the $p$ processors run at
once, whence the time $( W + O( p D ) ) / p$. $\square$

The computations of `invoke()` are fully strict, since `invoke( f , g )` joins
only the $g$ that it forked, and the owner and the thieves use the two ends of
the deque as the theorem wants. However, the pool departs from the hypotheses
in two points: (i) a thread chooses its first victim by a generator xorshift,
and on a failure tries the other threads in turn rather than at random; (ii) a
thread that waits at a join steals and runs any task (the join by stealing
any task),
whereas in the computation of the theorem it would stall or steal under the
same rule. We therefore expect, and have not proved, that Theorem 25.1 holds
for the pool. A steal moves the oldest task, which in a fork and join is the
largest; hence, the steals are few when the parallelism is large, and most
tasks run on the thread that made them, with their data in its cache. The jobs
of `bulk()`, instead, are flat loops on top of it, balanced as in [Lemma
25.4](25-parallel.md#lem-25-4).

**The state of the threads across the modules of a program** (since 0.2.0).
The stack of the pools above, the mark of the caller of a run, the marks of
the executors that do not nest ([§25.4](25-parallel.md#sec-25-4)), the stack
of the groups whose tasks a thread makes
([§25.16](25-parallel.md#sec-25-16)), the arena of oneTBB of a call, the
hooks of the channel of modifications that a thread closes, and the state of a
thread in the concurrent structures (its bin of hazard pointers and its index
in the inboxes, cf. [chapter 24](24-concurrent.md#ch-24)) are, by default,
variables
`inline thread_local` of the headers, and the objects of the process that go
with them (the domain of the hazard pointers, the indices of the inboxes, the
pools of `ConcurrentPoolResource::global()` and the counters of the
identities of the pools and of the concurrent tables) are static objects of
inline functions. The linker merges the copies of an inline variable only
where it sees them: a shared library built with `-fvisibility=hidden` (or with
a script of versions that hides them), and every DLL of Windows, whose
variables of the thread cannot be imported, keep a copy of their own. A pool
made in one module and used by the code of another then loses the protocol of
its calls, since that code, on a worker or on the caller of a run, finds an
empty stack and a cleared mark: `isRunCaller()` is false in the call that the
caller of a run makes, a nested run is not refused but waits for the mutex of
the runs that its own run holds, a nested `bulk()` waits for the place of the
$p$-th that its own call holds, and the wait of a group inside one of its
tasks waits for itself. With the option `ADS_SHARED_RUNTIME`
([§1.10.3](01-introduction.md#sec-1-10-3)) this state is instead in the
shared library `ADS::runtime`, which exports `detail::runtime::threadState()`,
a reference to one structure that holds all the state of the calling thread
(the marks of the executors of a tag as the bits of a word, for at most 64
tags), and the functions that give the objects of the process by their name
and that run the returns of a thread when it ends. Each module keeps the
address of that structure, read at the first access of a thread, in a
variable of the thread of its own, whose copies in the modules all point to
the same state; an operation (a `bulk()`, a run, the run of a task of a group)
reaches it once and keeps the reference, so that it pays one load more than
with the variables of the headers (cf. the measures below). The default
headers are unchanged, and pay nothing. In that mode the domain of the hazard
pointers lives until the process ends and is never destroyed, so that the
nodes still retired then are not freed. The test `runtime-modules` uses a pool
of a program from two shared libraries whose symbols are hidden, in a run
whose calls ask `isRunCaller()` in the program and in both libraries, make a
nested run, which must be refused, and a nested `bulk()` whose calls are made
by the other library, and wait for a group inside one of its tasks: it fails
with the state in the headers, which is the reason of the option, and passes
with `ADS::runtime`. The other variables of the thread of the headers are
caches whose copies in each module change no result (the heap of a thread in
a `ConcurrentPoolResource`, found again by the identity of the pool, which is
of the process, the keys of `FastHash` for a seed, the reservations of the
nodes of `ConcurrentFlatTable`, which are kept per table identity, the blocks
kept by `HugePageAllocator`, the stripe of the counters of a thread, the mark
of the checks of `Sorted`), and stay in the headers in both modes.

The same copies split the static objects whose address marks something: the
sentinel leaf of `SearchTree`, one for all the trees of a type
([§8.5](08-tree.md#sec-8-5)), at which each walk of a tree stops. A tree
made in one module and changed or searched by the code of another, whose
symbols are hidden, would not stop at the leaves that the first module put,
and with the state in the headers such a program must keep each tree in the
module that made it. With `ADS_SHARED_RUNTIME` the leaf is an object of the
process, named by the type of the tree, and the test `runtime-modules` fills
one tree from the program and from both libraries. The others are told by
their content, not by their address: the end of an empty `FlatHashTable` is
taken from the groups of the table itself, which are those of the module that
emptied it, the page of no slot of a `PageHeap` is the only one whose end is
null, and the groups of an empty `DenseHashMap` are only read; they need
nothing in either mode.

## 25.4 The executors of other runtimes {#sec-25-4}

We now turn to the executors that give the same calls to the threads of an
external runtime, so that the parallel algorithms of the library run on it
unchanged ([Algorithm 25.4](25-parallel.md#alg-25-4)). We first describe
those of FastFlow, OpenMP and oneTBB, then those on the runtimes that a
program may already have, which take its threads instead of starting the
pool beside them.

`FastFlowExecutor` keeps a `ParallelFor` of FastFlow ([Aldinucci et al.
2017](Z-bibliography.md#ref-aldinucci2017); [Danelutto and Torquati
2014](Z-bibliography.md#ref-danelutto2014)), built at the first call of
`bulk()` that needs it. Its $p$ workers schedule the indices in chunks of 1,
since the scheduler thread of FastFlow is disabled (the pool already has as
many workers as threads), and the caller waits without working. Between the
calls the workers spin (a default of the executor) or, if the executor was
built so, sleep. Each call is given all the $p$ workers and at least $p$
indices, those from $n$ on doing nothing. We do so because of a property of
FastFlow, whose spinning workers meet at a barrier of all the workers of the
call, while only those given an index are woken. Furthermore, FastFlow resets
the barrier whenever the number of workers changes from one call to the next,
also while a worker of the previous call may still spin in it. In both cases
the barrier would never be passed; the test
`engineered_runtime.fastflow-bulk-sizes` checks both.

A `ParallelFor` does not nest, and therefore a call of `bulk()` made from
inside a call runs its calls in order on that thread. Two habits of FastFlow
are dealt with by the header. Unless `ADS_FASTFLOW_MAPPING` is defined, it
defines `NO_DEFAULT_MAPPING`, since FastFlow would otherwise pin its $i$-th
thread to the $i$-th core of the machine, whatever the cores given to the
process. It also defines `NUM_CORES` and `NUM_REAL_CORES` as functions of
the library that count the processors once, where FastFlow would count the
physical cores by a shell per processor at the construction of each
`ParallelFor`. These macros reach FastFlow only if the header comes before
all the headers of FastFlow; otherwise the preprocessor stops with an error
that explains the order (the test `fastflow-order`). For its lock the
executor uses the spin lock of FastFlow, `FastFlowLock`, whose `try_lock()`
is one test-and-set of its flag, and whose `lock()` retries it after an
exponential backoff, from pauses of the processor to yields of the thread
(since 0.2.0; before, it spun in the busy loop of `ff::spin_lock()`).

`OpenMPExecutor` runs `bulk( n , f )`, outside a parallel region, as a loop
`#pragma omp parallel for` with the dynamic schedule of chunks of 1 on
$\min\{ p , n \}$ threads, the caller being one of them, as in all the
regions of OpenMP ([OpenMP ARB 2021](Z-bibliography.md#ref-openmp2021)).
Inside a region that is already open (a `#pragma omp parallel` of the
program around the call, or a call nested in another) a nested region would
get one thread, the default of OpenMP, and the algorithm would run in order
on the caller. The executor makes there a `#pragma omp taskloop` of chunks of
1 instead, whose calls are tasks of the team in place and whose implicit
taskgroup waits for them, the waiting thread running tasks meanwhile. Hence
the threads are those of the team, which `concurrency()` gives when the
executor is built with $p = 0$, and the calls nest as the tasks of OpenMP
do; we remark that the mode needs OpenMP 4.5, which MSVC has only with
`/openmp:llvm`. Its `invoke()` is `bulk()` on 2 indices. Its lock is
`omp_lock_t` (the class `OpenMPLock`), built on the runtime of LLVM with the
hint `omp_sync_hint_uncontended`, which that runtime realizes as a
test-and-set lock. In fact, the default lock of the runtime of LLVM queues
the threads and hands over in their order; with more threads than cores the
next owner is often descheduled, and the others wait behind it (libgomp
ignores the hint).

`TBBExecutor` runs in a `task_arena` ([Reinders
2007](Z-bibliography.md#ref-reinders2007); [Voss, Asenjo and Reinders
2019](Z-bibliography.md#ref-voss2019)), of one of three kinds. It may own an
arena of $p$ threads; it may refer to an arena of the program without owning
it, and then the constraints of that arena (its NUMA node, its type of core,
its priority and its number of threads) hold for the calls of the library
too; or it may take, at each call, the arena of the calling thread, which is
the arena of the loop of oneTBB from which the program calls an algorithm of
the library. The arenas of a process share the workers of oneTBB, and
therefore none of the three starts threads, while the caller joins the arena
as one more thread. Its `bulk()` is a `parallel_for` of oneTBB with the
simple partitioner, i.e., a task per index (the patterns of the library
already cut the loop into blocks), and its `invoke()` is `parallel_invoke`,
both in the arena; its calls nest as the tasks of oneTBB do.

As to their interface, the three classes have the members of `ThreadPool` but
for their constructors, `explicit FastFlowExecutor( std::size_t p = 0 , bool
spin = true )`, `explicit OpenMPExecutor( std::size_t p = 0 )` and `explicit
TBBExecutor( std::size_t p = 0 )`, with `explicit TBBExecutor(
tbb::task_arena & arena )` for an arena of the program and `explicit
TBBExecutor( Current )` for the current one (by the tag
`TBBExecutor::current`), and for their `lock_type` (`FastFlowLock`,
`OpenMPLock` and `tbb::spin_mutex`). `FastFlowExecutor` has no `invoke()`,
and `parallelInvoke()` runs its two calls by `bulk()` on two indices, as for
any executor without it.

A program that already runs on another runtime usually wants the algorithms
of the library on its threads, since the pool would compete with them and
look for work for up to 200 ms after each call (as libgomp and oneTBB do
after theirs). The
headers of `ADS/interop/parallel/` give four more executors for this purpose.
Each is compiled where the headers of its runtime are found.
`StdParExecutor< Policy >` runs `bulk( n , f )` as `std::for_each( Policy()
, first , last , g )` on the indices, with `std::execution::par` by default.
Its threads are then those of the backend of the standard library, e.g.,
oneTBB under libstdc++, the pool of MSVC or the threads of `nvc++
-stdpar=multicore`. We take the indices from an iterator of the library, since
those of `std::views::iota` are only input iterators of C++17. The standard
has no query of the threads of a policy either, and `concurrency()` is the
number given to the constructor. `SenderExecutor< Sch >` runs `bulk()` as
the sender `schedule( s ) | bulk( par , n , f )` of a scheduler, waited by
`sync_wait()`, on stdexec, the implementation of reference of the senders
and the receivers of C++26 ([Dominiak et al.
2024](Z-bibliography.md#ref-dominiak2024)). `TaskflowExecutor` runs it as a
graph of Taskflow ([Huang et al. 2022](Z-bibliography.md#ref-huang2022))
made of one `for_each_index`, run and waited from a thread outside the
executor of Taskflow and co-run from one of its workers, which keeps running
tasks while it waits. `KokkosExecutor< Space >` runs it as a
`Kokkos::parallel_for` on a space of the host ([Trott et al.
2022](Z-bibliography.md#ref-trott2022)), followed by the `fence()` of the
space; the spaces of the devices do not fit, since the calls of the library
run code of the host on memory of the host.

These four executors do not come at the same price. On oneTBB, on OpenMP and
on the parallel algorithms of the standard library the executor adds no cost
to the call of the runtime but the `execute()` of an arena, and the calls
nest as the tasks of the runtime do. A `sync_wait()` of the senders and a
dispatch of Kokkos hold instead the thread that waits, and Kokkos forbids a
dispatch from inside a kernel. Thus a call of `bulk()` made inside a call of
these two executors, or inside a kernel of the program, runs its calls in
order on its thread, which the contract of
[§25.2](25-parallel.md#sec-25-2) allows. In this case the fork and join of
the library (the recursion of `parallelInvoke()`, the trees by join, the
lower levels of the sorts) loses its nested parallelism, while the loops, the
reductions, the prefix sums and the top level of the sorts keep theirs.
Taskflow nests. Its cost is a graph with its nodes on the heap at each call
of `bulk()`, which the patterns of the library make once per loop, a loop
giving at most `kBlocks` calls (up to four times `kBlocks` in the loops of the
biconnected components). None of the four has `run()`, since their runtimes
do not promise that the calls of a loop run at the same time; the
long-lived workers of [§25.5](25-parallel.md#sec-25-5) need one of the
other executors.

Their constructors are `explicit StdParExecutor( std::size_t p = 0 )`,
`SenderExecutor( Sch s , std::size_t p )`, `explicit TaskflowExecutor(
tf::Executor & e )` and `explicit KokkosExecutor( Space s = Space() )`, and
their other members are `concurrency()` and `bulk()`. With CMake each
runtime found gives a target (`ADS::StdPar`, `ADS::stdexec`,
`ADS::Taskflow` or `ADS::Kokkos`) with the macro of the header, the runtime
and `ADS::ADS`, a component of the installed package as well (cf.
`find_package( ADS COMPONENTS Taskflow )`). Since `ADS::ADS` carries none
of them, a program takes a runtime only by linking its target. The
options `ADS_WITH_STDPAR`, `ADS_WITH_STDEXEC`, `ADS_WITH_TASKFLOW` and
`ADS_WITH_KOKKOS` are AUTO, and off in the packages. We run the tests of the
parallel algorithms on all the executors found, those of the runtimes
included, against the results of `Sequential` (`engineered_parallel`,
`engineered_speculative` and `interop_parallel`).

<span id="alg-25-4"></span>**Algorithm 25.4.** The `bulk()` of
`FastFlowExecutor`, `OpenMPExecutor` and `TBBExecutor`, and of the executors
on the runtimes of a program.

--8<-- "generated/FastFlowExecutor-bulk.pseudo.md"

--8<-- "generated/OpenMPExecutor-bulk.pseudo.md"

--8<-- "generated/TBBExecutor-bulk.pseudo.md"

--8<-- "generated/StdParExecutor-bulk.pseudo.md"

--8<-- "generated/SenderExecutor-bulk.pseudo.md"

--8<-- "generated/TaskflowExecutor-bulk.pseudo.md"

--8<-- "generated/KokkosExecutor-bulk.pseudo.md"

## 25.5 Long-lived workers {#sec-25-5}

We recall that the calls of `bulk( n , f )` are tasks: an executor may run
several of them on one thread, one after the other, and a call starts only when
a thread is free to take it. A call that waits for another one (at a barrier,
or for a message) may therefore wait forever for a call that no thread will
start before it returns. Consider instead a computation of *workers*, each a
loop that lives as long as the computation and talks to the others, as the
workers of a parallel search or the master and the workers of a farm. Such a
computation needs its $p$ calls to run at the same time on $p$ distinct
threads. For this purpose, the concept `WorkerExecutor` of `Executor.h` adds
this to `Executor`: `run( p , f )` runs $f( 0 ) , \ldots , f( p - 1 )$ at the
same time on $p$ distinct threads, and `lock_type` is the mutex that the
executor prefers for the short sections that the workers share. Each
`lock_type` is Lockable in the sense of the standard, i.e., it has `try_lock()`
besides `lock()` and `unlock()`, which takes the lock only if it is free and
never waits. A worker that finds a shared section busy (the update of a common
bound, the publication of a part of its work) may then skip it and come back
later, instead of queueing behind the holder. [Table
25.3](25-parallel.md#tab-25-3) summarizes how each executor meets the
requirement.

<span id="tab-25-3"></span>**Table 25.3.** How each executor runs the $p$
calls of `run( p , f )`, why they run together, and its lock.

| Executor | The calls | Why they run together | `lock_type` |
|---|---|---|---|
| `Sequential` | $f( 0 )$ on the caller, $p \le 1$ | one worker | `std::mutex` |
| `ThreadPool` | $f( 0 )$ on the caller, the others claimed one each under a mutex by the workers idle in their loop | a thread that waits inside a call never claims one ([Lemma 25.5](25-parallel.md#lem-25-5)) | `std::mutex` |
| `OpenMPExecutor` | a region `omp parallel` of $p$ threads, $f( i )$ on its thread $i$ | the team has $p$ threads, or nothing runs and `run()` throws | `OpenMPLock` (`omp_lock_t`) |
| `TBBExecutor` | $f( 0 )$ on the caller, each of the others on a thread of the executor, made when too few are idle and kept | each call holds a thread of its own, whatever the threads of oneTBB (since 0.2.0) | `tbb::spin_mutex` |
| `FastFlowExecutor` | a `parallel_for` of a second `ParallelFor` on $p$ workers, chunks of 1 | each worker is given its own index first | `FastFlowLock` (`ff::lock_t`) |

<span id="alg-25-5"></span>**Algorithm 25.5.** The `run()` of `ThreadPool`;
$c$ is the next call to claim and $d$ the number of the calls of the workers
that have returned.

--8<-- "generated/ThreadPool-run.pseudo.md"

<span id="lem-25-5"></span>**Lemma 25.5.** *Let a `ThreadPool` have $p - 1$
workers idle in their loop besides the thread that calls `run( p , f )`,
and let the tasks of the jobs nested in the calls not wait for a call that
has not begun. Then (i) no thread holds two calls of the run at once, (ii)
every call begins, even while the others wait, and (iii) if no call returns
before all the $p$ calls have begun (e.g., if the calls meet at a barrier
of $p$ threads, or wait for each other until the end of the computation),
the $p$ calls run at the same time on $p$ distinct threads, whatever the
calls do, nested jobs included.*

*Proof.* The caller makes $f( 0 )$, and all the other calls are claimed
one at a time from a counter under a mutex, only by a worker that is in
its loop, i.e., that holds no call of any job. A worker that has claimed a
call goes back to its loop only after the call has returned. A thread that
waits inside a call, for a job nested in it or for the end of the run,
steals and runs only tasks, never a call of the run (were it to run one, it
would hold it below the call it is in, which might wait for it forever);
hence (i). For (ii), while a call has not begun, the calls held by the
$p - 1$ workers are fewer than $p - 1$, by (i), and some worker holds none;
that worker is in its loop, or in a task that ends by the hypothesis on
the tasks, and the loop claims a call before it looks for a task as long
as the run is open, so that it claims one as soon as the event count of
the pool wakes it. For (iii), a thread that holds a call holds it until
the call returns, after all the calls have begun; at that moment the $p$
calls are held at once, by (i) on $p$ distinct threads. $\square$

The calls of a run therefore wait for each other safely: a call that waits
for another one never waits for a call that no thread begins. The lemma
does not say that the $p$ calls always run on $p$ distinct threads. A call
that returns while another one has not begun (a worker that finds no work
before the others start) leaves its worker free to claim that other call
after it, so that the two run one after the other on one thread; the
workers of `Farm.h`, of `Mailbox.h` and of `StealingFrontier`, which wait
for each other only through messages, a barrier or the detection of the
termination, are correct in both cases, and lose only the parallelism of
a worker that ended early.

Several independent jobs on one pool behave differently under `bulk()` and
under `run()`. A thread that holds a place of a `bulk()` claims calls of that
job only until none is left, and then steals at random again; hence the threads
of a job that ends move by themselves to the jobs still open (those nested in
the calls of another job included), the schedule stays greedy, and no job needs
a share of the threads. A pool, however, holds one run at a time: a second
`run()` called while a run is open waits for it on a mutex, without stealing.
When the two callers are themselves calls of a job of the pool (e.g., two
calls of a `bulk()` that each start a parallel search with `StealingFrontier`,
or a farm), the hypothesis of [Lemma 25.5](25-parallel.md#lem-25-5) may fail,
since the waiting caller holds a worker that the open run needs, and the two
may wait for each other forever. Since 0.2.0 the pool checks this case
instead of letting it hang: `run( p , f )` with $p > 1$ called inside a call
of the same pool, i.e., on one of its workers, or on a thread in a call of
its `bulk()`, `invoke()` or `run()` that has not returned, violates the
precondition `! runNestedInACallOfThisPool()` (the pool on the stack of the
thread, also below a call of another pool) and throws
`contract_violation` [see `Contract.h`] before it takes the mutex of the
runs, at every level of the contracts, `NDEBUG` included (a test of a
variable of the thread, against a wait that never ends), while a run of one
call, which is made inline, and a run on another pool stay allowed (the
latter refused, by the rule (ii) of [§25.3](25-parallel.md#sec-25-3), when
that pool has a run open or its place of the $p$-th taken);
`FastFlowExecutor` refuses in the same way a run nested in a call of one of
its runs. Such jobs need an executor each: a `ThreadPool` each, with a fixed
share of the threads, or one `TBBExecutor`, whose runs take threads of their
own and may be nested or run at once.

The other precondition of [Lemma 25.5](25-parallel.md#lem-25-5), $p - 1$
workers idle, cannot be tested at the call without a count of the idle workers
on the path of every task. At the level 3 of the contracts, that of the tests,
every executor checks it after the fact instead, by a witness of the arrivals
(since 0.2.0): each call adds one to a counter before its body and waits until
all the $p$ calls have arrived; the first call that has waited for
`ADS_RUN_WITNESS_MS` milliseconds (10000 by default) fails the run, no call
makes its body from then on, the calls not yet claimed are dropped, and `run()`
throws `contract_violation` once the calls begun have returned. A run whose
calls would meet at a barrier on fewer threads than calls thus ends with a
diagnosis instead of a wait without end. Below the level 3 a call still adds
one to the counter, and makes its body unless the run has failed, but does not
wait. The level is an argument of the template of the witness, and the calls of
a run arrive through the function that the run builds on it, so that all the
calls of one run arrive at the level of the unit that made the run, also where
the units of a program have different levels and the code of the workers comes
from another unit ([§1.7.1](01-introduction.md#sec-1-7-1)); the failure is a
bit of the counter, set only from a count below $p$. The wait spins, then
sleeps 100 microseconds at a time, so that the calls that it waits for get a
processor also where the threads outnumber the processors. The cost is one
atomic increment per call. The witness of a `ThreadPool` never fails while its
workers are idle: when a run opens the pool holds no task, since every job of
the pool is nested in a call of `bulk()`, `invoke()` or `run()` from outside
it, which holds the place of the $p$-th or the mutex of the runs, both held by
the run; and no call makes its body, hence no nested job, before all the $p$
calls have arrived, so that an idle worker finds no task but the calls of the
run until all are claimed.

On the other executors the same property rests on the runtime. Thus, the team
of a region of OpenMP has its $p$ threads from the start; a runtime that gives
the region fewer threads (a run nested in a region, or a limit on the threads)
makes `run()` throw before any call, since the workers could not all run
together. oneTBB, instead, promises no concurrency to the tasks of a job: a
`parallel_for` on the $p$ calls runs them on the threads that the arena has
free, at most the hardware threads less one (fewer if other arenas, or a
`global_control`, hold them), so that $p$ calls at a barrier, or the master
of a farm that spins until its workers return results, wait forever for
calls that never begin. Hence `TBBExecutor` does not give the calls of a run
to oneTBB (since 0.2.0): it makes $f( 0 )$ on the caller and each other call
on a thread of its own, taken from those of the executor that are idle and
made when too few are, which stay for the next runs. Two runs at once, or a
run nested in a call of another, take distinct threads, so that neither
waits for the other, and the jobs that a call makes on the executor run in
its arena, which the thread of the call joins as any thread does. The
`ParallelFor` of
FastFlow cuts $[ 0 , p )$ into $p$ chunks of 1, one per worker. A worker looks
at the chunks of the others only after the chunk of its index, and thus takes
the call of another only when the call of its index has returned. Moreover, the
workers of this second `ParallelFor` sleep between the runs, and those of
`bulk()` are put to sleep before a run. In fact, threads that spin unpinned may
share a core with the thread that the run waits for, which would then lose a
quantum of the scheduler of the system.

<span id="alg-25-6"></span>**Algorithm 25.6.** The `run()` of
`FastFlowExecutor`, `OpenMPExecutor` and `TBBExecutor`.

--8<-- "generated/FastFlowExecutor-run.pseudo.md"

--8<-- "generated/OpenMPExecutor-run.pseudo.md"

--8<-- "generated/TBBExecutor-run.pseudo.md"

**Placement of the threads.** A worker that is moved by the system to
another processor finds there cold caches, and on a machine of several
sockets the pages it touched first stay on the node of the old one (the
policy of the first touch; [Drepper 2007,
§6.4](Z-bibliography.md#ref-drepper2007)). `Affinity.h` gives the processors
on which the process may run, `affinityCpus()`, as the first call found them
(those left by `taskset` or `numactl`, in increasing order). Then
`pinThread( i )` binds the calling thread to the processor $i \bmod c$ of
them, $c$ their number ([Algorithm 25.7](25-parallel.md#alg-25-7)); the
workers $0 , 1 , \ldots$ of a pool that call it at their start thus fill
those processors in order. The placement is that of hwloc ([Broquedis et
al. 2010](Z-bibliography.md#ref-broquedis2010)), with `ADS_WITH_HWLOC`,
which reads and sets the binding of a thread on each system in its own way;
without hwloc `affinityCpus()` is empty, `availableCpus()` falls back on
`std::thread::hardware_concurrency()`, which counts the processors of the
machine and not those of the mask of the process, and `pinThread()` returns
false (the macro `ADS_AFFINITY_HWLOC` is 1 with hwloc and 0 without, and
names the inline namespace of these functions, cf.
[§1.10.3](01-introduction.md#sec-1-10-3)).
Also, `currentCpu()` gives the processor on which the calling thread runs
now (the last one that hwloc saw, and $-1$ without hwloc). No
executor pins its threads, since two programs pinned to the same processors
would slow each other down, and the choice is left to the caller.

The four functions of `Affinity.h` are

```cpp
// declarations of <ADS/parallel/Affinity.h>
const std::vector< int > & affinityCpus( void );
unsigned availableCpus( void );
bool pinThread( unsigned i );
int currentCpu( void );
```

<span id="alg-25-7"></span>**Algorithm 25.7.** The binding of the calling
thread to a processor.

--8<-- "generated/Affinity-pinThread.pseudo.md"

<span id="lem-25-6"></span>**Lemma 25.6.** *Let $C$, the vector of
`affinityCpus()`, have $c \ge 1$ processors, and let the workers
$0 , \ldots , p - 1$ each call `pinThread( i )` with its own index. Then all
the workers see the same $C$, and a worker whose call returns true runs only
on $C[ i \bmod c ]$ from then on, until the thread is bound again; hence, if
all the calls return true, the workers run on distinct processors when
$p \le c$, and each processor holds $\lfloor p / c \rfloor$ or
$\lceil p / c \rceil$ of them when $p > c$.*

*Proof.* $C$ is a local variable `static const` of `affinityCpus()`,
initialized once by the first call, which C++ makes safe when several
threads make that call at once ([stmt.dcl] of the standard). `pinThread()`
builds the set of the one processor $C[ i \bmod c ]$ and gives it to
`hwloc_set_cpubind()` for the calling thread, whose return value it returns.
The indices with the same residue modulo $c$ number $\lfloor p / c \rfloor$
or $\lceil p / c \rceil$. $\square$

The lemma does not concern an unpinned thread, which runs where the system
puts it, nor a call that returns false, which leaves the binding of the
thread as it was.

A worker that pins its thread must not pin the thread of the caller, which
goes on after the run with the placement that the program gave it, and
`isRunCaller()`, called in a call, returns whether it runs on that thread.
On `Sequential`, `ThreadPool`, `OpenMPExecutor` and `TBBExecutor` (on the
last since 0.2.0) the caller makes $f( 0 )$ (the thread 0 of a region of
OpenMP is the thread that opens it). It makes none of the calls on
`FastFlowExecutor` with $p > 1$, where it only waits. Since the calls run on
distinct threads, the caller holds
at most one of them; the mark is a variable of the thread, set for the time
of the run, which a call reads by one load. It describes the frame, not the
thread (since 0.2.0): a task that the caller runs while it waits, in the
run or in a call nested in $f( 0 )$, is not a call of the run, so that a
worker that pins its thread in a task of a job of another call must not see
itself as the caller. `ThreadPool` clears the mark for a task that it steals
and puts it back after it ([§25.3](25-parallel.md#sec-25-3)); on
`OpenMPExecutor`, whose threads run the tasks of the team at a point of
scheduling (e.g., the barrier that ends the region of a run), and on
`TBBExecutor`, whose threads take any task of the arena while they wait for
a job, each task of `bulk()` and `invoke()` takes the mark of the frame that
made it if it runs on its thread, and false on any other (`detail::TaskMark`
and `detail::TaskFrame`). `FastFlowExecutor`
makes no call on the caller, and the executors of
[§25.4](25-parallel.md#sec-25-4) have no `run()`.

## 25.6 Loops, reductions and prefix sums {#sec-25-6}

The blocks of a loop on $[ \mathit{first} , \mathit{last} )$ depend only on the
number $n$ of its indices, on the grain $g$ and on the most blocks $\bar{B}$,
never on the threads: $s = \max\{ g , \lceil n / \bar{B} \rceil \}$ indices per
block and $\lceil n / s \rceil$ blocks ([Algorithm
25.8](25-parallel.md#alg-25-8)). `parallelForBlocks()` gives each block to one
call `f( lo , hi )`, so that the compiler sees a loop that it can vectorize,
and `parallelFor()` makes of it the call `f( i )` per index; the blocks are the
calls of one `bulk()`, which the executor schedules as in [Lemma
25.2](25-parallel.md#lem-25-2) or as its runtime does. By default $\bar{B} =
4096$ (`kBlocks`), so that a loop of $n \ge 4096 g$ indices gives work to up to
4096 threads, where a cap of 64 blocks would keep at most 64 of them busy, an
efficiency of 0.67 at $p = 48$ and of $64 / p$ beyond 64. The partition stays a
function of $n$, $g$ and $\bar{B}$ alone; what changes with the threads is the
unit of claim, since the pool claims runs of consecutive blocks
([§25.3](25-parallel.md#sec-25-3)), so that a fine partition does not cost a
claim per block.

These patterns, and the scans below, are declared as

```cpp
// declarations of <ADS/parallel/Executor.h>
inline constexpr std::size_t kBlocks = 4096;
inline constexpr std::size_t kReduceFan = 64;
inline constexpr std::size_t kGrain = 1024;
template< class Op , class T >
struct exact_associative
{
 };
template< class Op , class T >
inline constexpr bool exact_associative_v =
  exact_associative< std::remove_cvref_t< Op > ,
                     std::remove_cvref_t< T > >::value;

std::pair< std::size_t , std::size_t >
blocksOf( std::size_t first , std::size_t last , std::size_t grain = kGrain ,
          std::size_t blocks = kBlocks );
template< Executor E , class F >
void parallelForBlocks( E & ex , std::size_t first , std::size_t last ,
                        F && f ,
                        std::size_t grain = kGrain ,
                        std::size_t blocks = kBlocks );
template< Executor E , class F >
void parallelFor( E & ex , std::size_t first , std::size_t last , F && f ,
                  std::size_t grain = kGrain , std::size_t blocks = kBlocks );
template< Executor E , class T , class F , class Op >
T parallelReduce( E & ex , std::size_t first , std::size_t last , T id ,
                  F && f ,
                  Op op , std::size_t grain = kGrain ,
                  std::size_t blocks = kBlocks );
template< Executor E , class T , class F , class Less = std::less<> >
std::pair< T , std::size_t >
parallelForMin( E & ex , std::size_t first , std::size_t last , T id , F && f ,
                Less less = Less() , std::size_t grain = kGrain ,
                std::size_t blocks = kBlocks );
template< Executor E , std::random_access_iterator I ,
          std::random_access_iterator O , class T , class Op = std::plus<> >
T parallelInclusiveScan( E & ex , I in , std::size_t n , O out , T init ,
                         Op op = Op() );
template< Executor E , std::random_access_iterator I ,
          std::random_access_iterator O , class T , class Op = std::plus<> >
T parallelExclusiveScan( E & ex , I in , std::size_t n , O out , T init ,
                         Op op = Op() );
```

and they combine, e.g., into a loop, a sum and a sort on the same pool:

```cpp
ADS::ThreadPool pool( 4 );
std::vector< double > x( 1000000 );
ADS::parallelFor( pool , 0 , x.size() ,
                  [ & ]( std::size_t i ) { x[ i ] = double( i % 1000 ); } );
double s = ADS::parallelReduce(
  pool , 0 , x.size() , 0.0 ,
  [ & ]( std::size_t lo , std::size_t hi ) {
   double r = 0;
   for( std::size_t i = lo ; i < hi ; ++i )
    r += x[ i ];
   return( r );
   } ,
  std::plus<>() );     // s is 499500000
ADS::sort( pool , x );  // of ParallelSort.h
```

<span id="alg-25-8"></span>**Algorithm 25.8.** The blocks of a loop, the
loop on the blocks and the loop on the indices.

--8<-- "generated/Executor-blocksOf.pseudo.md"

--8<-- "generated/Executor-parallelForBlocks.pseudo.md"

--8<-- "generated/Executor-parallelFor.pseudo.md"

`parallelReduce()` reduces each block by `f( lo , hi )` into a partial
result, in parallel, and combines the partial results by $\oplus$ in the
order of the blocks along a tree of two levels that depends only on $B$
([Algorithm 25.9](25-parallel.md#alg-25-9)): the partial results of each
group of $F = 64$ consecutive blocks (`kReduceFan`) are folded from the first
of the group, the groups in parallel, and the $\lceil B / F \rceil$ results
of the groups are folded from `id` on the calling thread. Its result is
therefore

$$
\mathit{id} \oplus G_0 \oplus G_1 \oplus \cdots \oplus G_{\lceil B / F
\rceil - 1} , \qquad G_k = r_{k F} \oplus \cdots \oplus
r_{\min\{ B , k F + F \} - 1} , \qquad r_b = f( \mathit{lo}_b ,
\mathit{hi}_b ) , \tag{25.3}
$$

all the folds from the left, which for $B \le F$ is the fold $\mathit{id}
\oplus r_0 \oplus \cdots \oplus r_{B - 1}$ of the release 0.1.0. With
$\bar{B} = 4096$ the fold of the release 0.1.0 would cost the calling
thread 4096 operations after the parallel part; the tree costs it at most
64, and the groups 64 each in parallel. The grouping of the partial
results, and with it the rounding of a sum of floating point numbers,
changed once in 0.2.0 with the finer blocks.

<span id="alg-25-9"></span>**Algorithm 25.9.** The reduction by blocks.

--8<-- "generated/Executor-parallelReduce.pseudo.md"

<span id="lem-25-7"></span>**Lemma 25.7.** *The result of `parallelReduce()`
is (25.3) on all the executors and for any number of threads, `Sequential`
included, also when $\oplus$ is associative only up to rounding (e.g., the
sum of floating point numbers); when $\oplus$ is associative, it is the
reduction from left to right. Its work is $O( n )$ and its depth $O( n / B +
F + B / F )$.*

*Proof.* By construction, the blocks are those of [Algorithm
25.8](25-parallel.md#alg-25-8), which depend on $n$, $g$ and $\bar{B}$ only.
Each $r_b$ is computed by one call, in the order of $f$, and the partial
results are combined along a tree that depends on $B$ only, each fold in one
fixed order; the second statement is the associativity. A block has $O( n /
B )$ indices, a group costs $F$ operations and the fold of the groups $B /
F$. $\square$

It is fair to remark that the result of [Lemma
25.7](25-parallel.md#lem-25-7) is the sum by blocks, which on floating point
numbers may differ in the last bits from the sum of `std::accumulate()`;
what the lemma ensures is that it does not depend on the executor.

Some loops do some work in each call and keep only the least of the values
of the calls, with its index (e.g., the repair of the leaves of the tree of
a branch-and-bound, in which each call repairs one leaf and gives its
feasible value, the least of which is the new incumbent).
`parallelForMin( ex , first , last , id , f , less )` (since 0.2.0) makes the
calls `f( i )` on the blocks of `parallelReduce()`; each block keeps the first
of its least values, and the partial results are combined in the order of the
blocks, keeping the left one unless the right one is less. It returns the
least value $v_j$ with its least index $j$, or $( \mathit{id} , \mathit{last}
)$ when no value is less than `id`.

--8<-- "generated/Executor-parallelForMin.pseudo.md"

<span id="prop-25-2"></span>**Proposition 25.2.** *Let `less` be a strict weak
order, and $v_i$ the value of `f( i )`. Then `parallelForMin()` calls `f` once
on each index. On every executor, for any number of threads, it returns the
pair $( v_j , j )$ of the least $j$ such that no $v_i$ is less than $v_j$, if
$v_j$ is less than `id`, and $( \mathit{id} , \mathit{last} )$ otherwise; its
work and its depth are those of [Lemma 25.7](25-parallel.md#lem-25-7).*

*Proof.* A block keeps the pair of its first least value, since it replaces
its pair only by one of a smaller value. The combination $( a , b ) \mapsto
b$ if $b$ is less than $a$, and $a$ otherwise, is associative on pairs taken
in the order of their indices, and it keeps the leftmost of the least
values. Hence, by [Lemma 25.7](25-parallel.md#lem-25-7), the result is that
of the combination from left to right of $( \mathit{id} , \mathit{last} )$
and of the pairs of the blocks, whatever the executor, which is the claim.
$\square$

**Prefix sums.** The prefix sums $y_i = x_0 \oplus \cdots \oplus x_i$ (or up to
$x_{i - 1}$, the exclusive ones) are the pattern of the counting sorts, of the
compaction of a vector and of the distribution of the parallel sort. In this
respect, the scan of [Blelloch 1990](Z-bibliography.md#ref-blelloch1990)
reduces the blocks, scans the $B$ partial results and then scans each block
from its prefix. It reads the input twice and writes the output once, i.e., $3
n$ moves of the memory. `parallelInclusiveScan()` and `parallelExclusiveScan()`
do it in one pass by the decoupled look-back of [Merrill and Garland
2016a](Z-bibliography.md#ref-merrill2016a), written for the processors instead
of the graphics cards. Here we cut the input into *tiles* of about 64 KB (at
least 256 items), which the threads claim in increasing order from a counter. A
thread reduces its tile $c$ into its aggregate $a_c$, which leaves the tile in
its cache, and publishes it with the flag 1. Then it looks back at the tiles
before it: from $c - 1$ down, it adds on the left the aggregate of each tile
that has published only that, and stops at the first one that has published its
inclusive prefix $P_{c'}$ (the flag 2). Thus,

$$
P_c = P_{c'} \oplus a_{c' + 1} \oplus \cdots \oplus a_{c - 1} \oplus a_c ;
\tag{25.4}
$$

then it publishes $P_c$ and writes the prefixes of its tile, reading it
again from the cache ([Algorithm 25.10](25-parallel.md#alg-25-10), [Figure
25.2](25-parallel.md#fig-25-2)). In all, the input is read from the memory
once and the output written once, $2 n$ moves. On one thread, or when the
input fits one tile, the scan is a single sequential pass.

The grouping of (25.4) depends on which tiles had published their prefix when
the look-back passed, i.e., on the timing of the threads. This changes nothing
when $\oplus$ is exactly associative, as the sums of integers and the least and
the largest value are; for a sum of doubles, instead, two runs on the same
executor may differ in the last bits, and differ from `Sequential`, whereas the
reductions are the same on all of them by [Lemma
25.7](25-parallel.md#lem-25-7). The trait `exact_associative< Op , T >` (since
0.2.0) tells the two cases apart: it takes the flag `Op::exact_associative`
when the operation declares one, and is otherwise true for the integral,
enumeration and pointer types and false for the others (the floating point
types, and the classes, which a specialization may declare exact; `scanOf()` of
`ParallelPrimitives.h` declares exact the monoids whose values are exact or
that are selective). When it is false the scan is chained, as the StreamScan of
[Yan, Long and Zhang 2013](Z-bibliography.md#ref-yan2013): the tile $c$ still
reduces its aggregate $a_c$ in parallel, but then waits for the prefix of the
tile $c - 1$ alone, so that always $P_c = P_{c - 1} \oplus a_c$, and on one
thread the scan goes by the same tiles. The prefixes are then the same on every
executor and in every run, those of the sequential scan by tiles: $y_i = P_{c -
1} \oplus x_{\mathit{lo}_c} \oplus \cdots \oplus x_i$ for $i$ in the tile $c$,
the folds from the left. The chain costs the transfer of one line per tile,
about $1.2 \cdot 10^5$ of them for $10^9$ doubles (tiles of 8192 items), while
the reductions of the tiles, which read the input, still overlap.

![Figure 25.2. The scan by decoupled look-back
on six tiles, each with its flag (0 nothing, 1 the aggregate $a_c$, 2 the
inclusive prefix $P_c$): the thread of the tile 4 (violet) adds on the left
the aggregates of the tiles 3, 2 and 1 and stops at the prefix of the tile
0; then it publishes $P_4$. Meanwhile the tile 3 has published its prefix
too, and the look-back of the tile 5 will stop at once, at the prefix
$P_4$.](../figures/parallel-scan.svg){#fig-25-2}

<span id="alg-25-10"></span>**Algorithm 25.10.** The inclusive and the
exclusive scans by decoupled look-back ([Merrill and Garland
2016a](Z-bibliography.md#ref-merrill2016a)); the second differs in its line
16 only.

--8<-- "generated/Executor-parallelInclusiveScan.pseudo.md"

--8<-- "generated/Executor-parallelExclusiveScan.pseudo.md"

The look-back is the core of the scan; a tile whose call has failed
publishes the flag 3, at which the tiles after it stop instead of waiting
in the line 11 of [Algorithm 25.10](25-parallel.md#alg-25-10).

<span id="lem-25-8"></span>**Lemma 25.8.** *The scan by decoupled look-back
ends on any executor, also on one that runs its calls one after the other,
and its prefixes are those of the scan from left to right; when $\oplus$ is
not exactly associative, the chained scan ends on any executor as well, and
its prefixes are those of the sequential scan by tiles on every executor and
in every run.*

*Proof.* A thread waits only for a tile before the one it holds, and the tiles
are claimed in increasing order. Hence, a tile before $c$ is held by a thread
that runs, which claimed it before $c$ was claimed. Then the least tile not
done waits for no tile, since all the tiles before it have published their
prefix; by induction on the tiles, each tile is done, also when the threads are
fewer than the tiles or when one thread runs all of them in order. Also, the
flags are stored with release after the values they announce and loaded with
acquire before these are read, and therefore a value is read whole. Finally,
the prefixes are right by (25.4) and the associativity of $\oplus$, since the
tiles added on the left are those after the last prefix met. The chained scan
waits only for the tile $c - 1$, a case of the same argument, and its
grouping, $P_c = P_{c - 1} \oplus a_c$, depends on $n$ and on the size of
the items alone. $\square$

The look-back reads $O( 1 )$ tiles on average when the threads go at the
same pace, since the tile before is then about to publish its prefix, and at
most $c$ tiles. Unlike the reduction, the scan groups the operations by the
tile at which each look-back stops, which depends on the timing of the
threads. Hence, the prefixes are those of the scan from left to right
only for an associative $\oplus$; on floating point numbers they may differ
from run to run in the last bits.

**Primitives on sequences.** Among the operations of the toolkit ParlayLib of
[Blelloch, Anderson and Dhulipala 2020](Z-bibliography.md#ref-blelloch2020),
the patterns above give those that the other algorithms of the chapter need
most, i.e., the loops, the reductions and the scans by any associative
operation (by a monoid of [§1.15.2](01-introduction.md#sec-1-15-2) in
`reduceOf()` and `scanOf()`). In `ParallelPrimitives.h` (since 0.2.0) we add
the others on which the algorithms of the benchmark suite PBBS ([Shun et al.
2012](Z-bibliography.md#ref-shun2012)) are built: the vector of $f( 0 ) ,
\ldots , f( n - 1 )$ (`tabulate()`), the pack of the items or of the indices
that a flag or a predicate keeps, in their order (`pack()`, `packIndex()`,
`filter()`), the concatenation of a vector of vectors (`flatten()`), and the
counts of keys in $[ 0 , m )$ (`histogram()`). Then come the stable
distribution of the items into the buckets of their keys (`countingSort()`),
the stable sort by keys of $b$ bits (`integerSort()`), and the *semisort*,
which makes the items of equal keys adjacent in some order of the keys ([Gu,
Shun, Sun and Blelloch 2015](Z-bibliography.md#ref-gu2015)), with the grouping,
the counts and the distinct keys built on it (`groupByKey()`,
`histogramByKey()`, `removeDuplicates()`). Last, there are a random
permutation (`randomShuffle()`, `randomPermutation()`) and the tokens and the
fields of a string (`tokens()`, `split()`). They are declared as

```cpp
// declarations of <ADS/parallel/ParallelPrimitives.h>
template< Executor E , class T , class F >
std::vector< T > pack( E & ex , const std::vector< T > & A ,
                       const std::vector< F > & flags );
template< Executor E , class P >
std::vector< std::size_t > packIndex( E & ex , std::size_t n ,
                                      P && pred );
template< Executor E , class T , class P >
std::vector< T > filter( E & ex , const std::vector< T > & A ,
                         P && pred );
template< Executor E , class T >
std::vector< T > flatten( E & ex ,
                          const std::vector< std::vector< T > > & L ,
                          std::vector< T > head = {} );
template< Executor E , class K >
std::vector< std::size_t > histogram( E & ex , std::size_t n ,
                                      K && key ,
                                      std::size_t m );
template< Executor E , class T , class K >
std::vector< std::size_t > countingSort( E & ex , std::vector< T > & A ,
                                         K && key , std::size_t m );
template< Executor E , class T , class K >
void integerSort( E & ex , std::vector< T > & A , K && key , int b );
template< Executor E , class T , class K >
void radixSortBy( E & ex , std::vector< T > & A , K key );
template< Executor E , std::unsigned_integral K , class... V >
void radixSortSoA( E & ex , std::span< K > k , std::span< V >... v );
template< Executor E , class T , class K ,
          class H = DefaultHash< std::decay_t<
            std::invoke_result_t< K & , const T & > > > >
void semisort( E & ex , std::vector< T > & A , K && key , H hash = H() );
template< Executor E , class K , class V , class H = DefaultHash< K > >
std::vector< std::pair< K , std::vector< V > > >
groupByKey( E & ex , const std::vector< std::pair< K , V > > & A ,
            H hash = H() );
template< Executor E , class T >
void randomShuffle( E & ex , std::vector< T > & A , std::uint64_t seed );
template< Executor E , class P >
std::vector< std::string_view >
tokens( E & ex , std::string_view s , P && isSpace );
template< Monoid G , Executor E >
std::pair< std::vector< typename G::Value > ,
           typename G::Value >
scanOf( E & ex , const std::vector< typename G::Value > & A );
```

and, e.g., the words of a text may be counted and permuted at random by

```cpp
ADS::ThreadPool pool( 4 );
std::string text = "to be or not to be";
auto words = ADS::tokens( pool , text , []( char c ) { return( c == ' ' ); } );
auto counts = ADS::histogramByKey( pool , words );  // ( "to" , 2 ) among them
ADS::randomShuffle( pool , words , 42 );            // the same on any pool
```

Most of them rest on the pack ([Algorithm 25.11](25-parallel.md#alg-25-11)).
Each block of `blocksOf()` counts the items it keeps, the counts are summed in
the order of the blocks, and each block then copies its kept items from its
offset; thus a predicate of the index is evaluated twice and never stored in a
sequence (the evaluation by blocks that ParlayLib calls *block-delayed*).
Instead, `filter()` and `packIndex()` store their predicate once in $n$ bytes,
since it may be costly. Similarly, `flatten()` offsets the vectors by a scan of
their sizes, and copies them in parallel only when they hold $2^{16}$ items or
more (a long vector split into blocks). Furthermore, the histogram counts the
keys of each block apart and sums the counts bucket by bucket when $4 m \le n$,
and uses atomic increments otherwise. In the counting sort, each block gets the
place of its first item of each bucket from the scan of the counts in the order
(bucket, block) ([Algorithm 25.12](25-parallel.md#alg-25-12)).

<span id="alg-25-11"></span>**Algorithm 25.11.** The pack by blocks and the
flattening.

--8<-- "generated/ParallelPrimitives-pack.pseudo.md"

--8<-- "generated/ParallelPrimitives-flatten.pseudo.md"

<span id="alg-25-12"></span>**Algorithm 25.12.** The histogram and the
counting sort by blocks.

--8<-- "generated/ParallelPrimitives-histogram.pseudo.md"

--8<-- "generated/ParallelPrimitives-countingSort.pseudo.md"

**The sort of integers.** `integerSort()` is a radix sort from the most
significant digit ([Algorithm 25.13](25-parallel.md#alg-25-13)). Each level
distributes the items into a buffer by the counting sort on the top 8 of the
$b$ bits left, and then sorts each bucket on the bits below: the buckets of
fewer than $\max\{ 2^{14} , n / p \}$ items each on one thread (by the passes
of the LSD radix sort of [chapter 12](12-sort.md#ch-12), or by insertion below
33 items), the others on all the threads. Since the levels swap the roles of
the vector and of the buffer, an item moves once per level and at most once
more at the end, against the two moves per level of a distribution followed by
a copy back; the passes of a bucket on one thread go back and forth between
its part of the vector and its part of the buffer, only on the bytes in which
its keys differ, so that a bucket takes no buffer of its own. The buffer is
left uninitialized, and its pages are first touched by the threads of the
first distribution: zeroed on the calling thread, a buffer of $n$ items would
make a sequential sweep of the order of a whole pass, which no number of
threads shortens. ParlayLib sorts the integers by a radix sort of the
same kind, top-down, whose "small" buckets are sorted on one thread each.

<span id="alg-25-13"></span>**Algorithm 25.13.** The parallel radix sort
from the most significant digit.

--8<-- "generated/ParallelPrimitives-integerSort.pseudo.md"

`radixSortBy( ex , A , key )` is the parallel form of the `radixSortBy()`
of [chapter 12](12-sort.md#ch-12), i.e., `integerSort()` on the bits up to the
highest one that some key sets, which a reduction by OR finds; small keys in
a wide type thus cost the levels of the bits they use. A key of two words is
sorted by two calls, the low word first, since the sort is stable.
`radixSortSoA( ex , k , v... )` sorts the keys $k$ and permutes the arrays
$v$ alike (a structure of arrays, e.g., the hashes of the states of a search
and their operators). It sorts the pairs $( k_i , i )$ by `radixSortBy()`,
moves each array through a buffer by the places of the pairs, in parallel,
and then writes the keys back.

We now state what the primitives give, independently of the executor.

<span id="lem-25-9"></span>**Lemma 25.9.** *`tabulate()`, the packs,
`flatten()`, `histogram()`, `countingSort()`, `integerSort()`, `tokens()` and
`split()` give the results of their sequential definitions on every
executor and for any number of threads. In particular, `integerSort()`
sorts by the keys of $b$ bits stably, in at most $\lceil b / 8 \rceil$
levels of distribution, each moving every item once; `radixSortBy()` and
`radixSortSoA()` give the stable orders of their sequential forms of
[chapter 12](12-sort.md#ch-12).*

*Proof.* The blocks depend only on $n$ and on the grain ([Algorithm
25.8](25-parallel.md#alg-25-8)), and the offsets are sums of the counts of the
blocks in their order. Hence a block of the pack writes its kept items, in
their order, right after those of the blocks before it; in the same way, a
block of the counting sort writes its items of the bucket $k$ right after
those of the same bucket in the blocks before it, which is the stable
distribution. For `integerSort()` we argue by induction on $b$. The case $b =
0$ moves nothing (or moves the items in their order), while a level leaves the
items with the top $r$ bits $d$ in one bucket, in their former order, before
those with larger top bits; then sorting each bucket stably by the $b - r$
bits below gives the order by the $b$ bits, with ties in the former order.
Since a stable sort is unique, it does not matter which buckets are sorted on
one thread. Each level lowers $b$ by $\min\{ b , 8 \}$, whence at most $\lceil
b / 8 \rceil$ levels, and the line 3 moves the items once more only when the
result must end in the other array. `radixSortBy()` calls `integerSort()`
with the $b$ bits of the OR of the keys, which every key fits in, and
`radixSortSoA()` the same sort on the pairs $( k_i , i )$, whose stable
order gives each array the permutation of the stable order of the keys.
Finally, the tokens and the fields are the packs of the places where a token
(or a field) begins and ends. $\square$

**The semisort.** A semisort needs no order of the keys, and therefore one can
semisort by a sort of their hashes. `semisort()` sorts the pairs $( h( k ) , i
)$ of the hash of the key of each item and of its place by `integerSort()`, on
the top $t = \min\{ 64 , \lceil \log_2 ( n + 1 ) \rceil + 8 \}$ bits of the
hashes. The hash is mixed by `hashWord()` unless it declares `is_avalanching`,
as in the hash tables of chapter 8 (since 0.2.0): `std::hash` of an integer is
the identity in libstdc++ and libc++, and its top bits would put all the keys
below $2^{64 - t}$ into one run. A pack then finds the places where a key
differs from the one before it in the same run of equal top bits, each run that
holds such a place is regrouped on one thread, by a sort on the whole hashes
and on the places and then by the keys among the items of equal hashes, and
the items are moved once, into the order of the pairs ([Algorithm
25.14](25-parallel.md#alg-25-14)). In [Gu, Shun, Sun and
Blelloch 2015](Z-bibliography.md#ref-gu2015) the *heavy* keys, i.e., those of
many items, are found by sampling and each gets a bucket of its own, whose
items are never compared. Here a heavy key makes one run of equal hashes, which
the radix sort moves once per level and never compares; hence the samples are
not needed, at the price of a sort on $t \approx \log_2 n + 8$ bits (typically
one level more than the $\log_2 n$ bits that a bucket per item would need).

<span id="alg-25-14"></span>**Algorithm 25.14.** The semisort by the sort of
the hashes.

--8<-- "generated/ParallelPrimitives-semisort.pseudo.md"

<span id="lem-25-10"></span>**Lemma 25.10.** *If equal keys have equal hashes,
`semisort()` leaves the items of equal keys adjacent, and its result does not
depend on the executor. If the hash maps distinct keys to independent
uniform values, the expected number of pairs of distinct keys that share
their top $t$ bits is less than $n / 512$, and so is the expected number of
the distinct keys of the runs that the line 7 regroups, minus the number of
these runs.*

*Proof.* Equal keys have equal top bits, and after the sort the pairs of equal
top bits form one run of consecutive places. Within a run that holds no place
of $D$ each key equals the one before it, and therefore all of its keys are
equal; a run that holds one is regrouped by keys. The runs are disjoint, and
the sort and the regrouping are deterministic (cf. [Lemma
25.9](25-parallel.md#lem-25-9)). For the expectation, two distinct keys
share their top $t$ bits with probability $2^{-t}$, and $2^t \ge 2^8 ( n + 1 )$
when $t < 64$ (the case $t = 64$ is that of $n \ge 2^{56}$); hence the
expected number of such pairs is at most $\binom{n}{2} 2^{-t} < n / 512$. A run
that holds $g \ge 2$ distinct keys holds at least $g - 1$ such pairs.
$\square$

It is fair to remark that the bound of [Lemma 25.10](25-parallel.md#lem-25-10)
is on the pairs of distinct keys. A run of $r$ items is regrouped in $O( r \log
r )$ time by the sort on the whole hashes, plus a scan per key among the items
of equal hashes, which distinct keys share with probability about $2^{-64}$
per pair; hence a run that holds a heavy key and one more key costs $O( r \log
r )$, with the small probability above, and the semisort takes $O( n )$
expected work with `std::hash` too. A hash of few distinct values (chosen
against the keys, or constant) still makes the scans quadratic: equal hashes
leave only the equality of the keys to separate them. Before 0.2.0 the hash was
not mixed and a run was regrouped by a scan per key in it, $\Theta( n^2 )$ on
$n$ distinct integers with `std::hash`.

**The random permutation.** `randomShuffle()` sends each item $i$ to the
bucket $\lfloor m \rho( i , s ) / 2^{64} \rfloor$ of $m = \max\{ 1 , \lfloor n
/ 4096 \rfloor \}$ buckets by the counting sort, $\rho( i , s )$ being the hash
of $i$ under the seed $s$. Then it shuffles each bucket by the algorithm of
[Fisher and Yates 1938](Z-bibliography.md#ref-fisher1938), in the version of
[Durstenfeld 1964](Z-bibliography.md#ref-durstenfeld1964), on a generator
seeded by the bucket ([Algorithm 25.15](25-parallel.md#alg-25-15)); thus the
permutation depends on $n$ and on the seed only. In [Shun et al.
2015](Z-bibliography.md#ref-shun2015) the parallel algorithm gives instead the
very permutation of the sequential algorithm of Durstenfeld for the same random
numbers, by deterministic reservations ([§25.10](25-parallel.md#sec-25-10)),
which costs some rounds of reservations. Our shuffle, as that of ParlayLib,
keeps only the law.

<span id="alg-25-15"></span>**Algorithm 25.15.** The random permutation by
buckets, and the tokens by two packs.

--8<-- "generated/ParallelPrimitives-randomShuffle.pseudo.md"

--8<-- "generated/ParallelPrimitives-tokens.pseudo.md"

<span id="lem-25-11"></span>**Lemma 25.11.** *If the buckets and the steps of
the shuffles are drawn uniformly and independently, `randomShuffle()` gives
each of the $n!$ permutations with probability $1 / n!$.*

*Proof.* Fix a permutation $\pi$, i.e., the item at each place of the result.
For each vector of sizes $( s_0 , \ldots , s_{m - 1} )$ with $s_0 + \cdots +
s_{m - 1} = n$, the result is $\pi$ when each item lands in the bucket whose
range of places holds its place in $\pi$, which has probability $m^{-n}$, and
each bucket is shuffled into the order of $\pi$ on its range, which has
probability $\prod_c 1 / s_c !$, since the distribution is stable and the
shuffle of Fisher and Yates gives each order of a bucket with the same
probability. Summing over the vectors of sizes, by the multinomial theorem,

$$
\Pr[ \pi ] = m^{-n} \sum_{s_0 + \cdots + s_{m - 1} = n} \prod_c
\frac{1}{s_c !} = \frac{m^{-n} m^n}{n !} = \frac{1}{n !} . \qquad \square
$$

Of course, the buckets and the steps come from the hash of `hashWord()`
([§7.3.6](07-dictionary.md#sec-7-3-6)) and from a SplitMix64 ([Steele, Lea and
Flood 2014](Z-bibliography.md#ref-steele2014)), which are not independent and
uniform. Hence [Lemma 25.11](25-parallel.md#lem-25-11) shows only that the
scheme adds no bias to that of its random numbers.

As for the costs, the work and the depth of the primitives are those of the
patterns they are made of. In fact, $W = O( n )$ and $D = O( n / B + B )$ for
the packs, the flattening (with $n + |L|$ in place of $n$ for $n$ items in
$|L|$ vectors), the tokens and the fields, $W = O( n + m )$ for the
histogram and $W = O( n + m B )$ for the counting sort. `integerSort()` has $W
= O( n \lceil b / 8 \rceil )$, and its depth is that of $\lceil b / 8 \rceil$
levels of counting sorts, where the buckets of a level larger than $\max\{
2^{14} , n / p \}$ (at most $p$) are sorted one after the other, each adding a
loop of $O( 2^8 )$ over its own buckets, plus $O( \max\{ 2^{14} , n / p \}
\lceil b / 8 \rceil )$ for a bucket sorted on one thread, by up to $\lceil b /
8 \rceil - 1$ passes; the semisort and the shuffle have $W = O( n )$ expected.
To these
depths one adds the $O( n )$ initialization, on the calling thread, of the
`std::vector` that `tabulate()`, the packs, `flatten()`, the tokens and the
fields return (of $n$ items, or of the items kept), and of the buffer of $n$
items of `countingSort()`, of the semisort and of the shuffle of items not
trivially copyable, which the `std::vector` value-initializes; only the
buffers of `integerSort()` and of the shuffle of items trivially copyable,
and the flags of the packs, are left uninitialized. These
depths are larger than the $O( \log n )$ of the bounds of ParlayLib, which
assume $B = n / \log n$ blocks. Note that, with at most $B = 4096$ blocks
(`kBlocks`), the depth $n / B$ is below the $n / p$ that each thread does in
any case when the threads are fewer than the blocks, as they usually are on
one machine.

## 25.7 Merging and sorting {#sec-25-7}

**The parallel merge.** `multiwayMerge( ex , R , out , less )` of
`ParallelMerge.h` writes into `out` what the sequential `multiwayMerge()`
writes, i.e., the items of $k$ sorted ranges $R_1 , \ldots , R_k$, $N$ in
all, in the order of the stable merge (on equal items the range of lower
index first). We cut the output into $B = 4 p$ parts of about $N / B$ items
(at least $2^{14}$ each), and the sequential merge writes each part into its
place, in parallel. Their correctness rests on the following property of the
stable merge ([Varman et al. 1991](Z-bibliography.md#ref-varman1991)).

<span id="lem-25-12"></span>**Lemma 25.12.** *Order the items by the triples
$( \mathit{item} , \mathit{range} , \mathit{position} )$. For each rank $r
\le N$ there is a unique split $s( r ) = ( s_1( r ) , \ldots , s_k( r ) )$,
with*

$$
\sum_{i = 1}^{k} s_i( r ) = r , \tag{25.5}
$$

*such that the first $s_i( r )$ items of each range $i$ are the $r$ least
items, and the stable merge writes them, in its order, before the others.*

*Proof.* We observe that the order of the triples is total and, within a range,
it is the order of the positions, since the range is sorted. Hence, the $r$
least triples form a prefix of each range, unique, and the lengths of the
prefixes sum to $r$. Also, the order of the triples is that of the stable
merge, which on equal items takes the range of lower index first. $\square$

The part $q$ of the output is then the merge of the pieces $[ s_i( r_q ) , s_i(
r_{q + 1} ) )$ of the ranges, written from the rank $r_q$, and the parts are
independent ([Figure 25.3](25-parallel.md#fig-25-3)). `multisequenceSplit()`
finds $s( r )$ by narrowing a window $[ \mathit{lo}_i , \mathit{hi}_i )$ on
each range ([Algorithm 25.16](25-parallel.md#alg-25-16)). Its invariant is that
the items before $\mathit{lo}_i$ are among the $r$ least and those from
$\mathit{hi}_i$ on are not. At each step, the pivot $x$ is the middle item, at
the position $m$, of the window of a range $j$, chosen as the weighted median
of the middles of the windows by their widths. A binary search in each window
counts the items before $( x , j , m )$, those $\le x$ in the ranges $i < j$
and those $< x$ in the ranges $i > j$. If they are fewer than $r$, $x$ and all
of them go to the left, otherwise to the right.

![Figure 25.3. Three sorted ranges and the
splits at the ranks 4 (dashed) and 9 (solid) of their stable merge, which
bound three parts of the output (colored alike); the two items 4 come from
$R_1$ first.](../figures/parallel-merge.svg){#fig-25-3}

The two functions are declared as

```cpp
// declarations of <ADS/parallel/ParallelMerge.h>
template< std::random_access_iterator I , class C = std::less<> >
std::vector< std::size_t >
multisequenceSplit( const std::vector< std::pair< I , I > > & R ,
                    std::size_t r ,
                    C less = C() );
template< Executor E , std::random_access_iterator I ,
          std::random_access_iterator O , class C = std::less<> >
O multiwayMerge( E & ex , const std::vector< std::pair< I , I > > & R , O out ,
                 C less = C() );
```

<span id="alg-25-16"></span>**Algorithm 25.16.** The multisequence selection
and the parallel merge ([Varman et al.
1991](Z-bibliography.md#ref-varman1991)).

--8<-- "generated/ParallelMerge-multisequenceSplit.pseudo.md"

--8<-- "generated/ParallelMerge-multiwayMerge.pseudo.md"

<span id="lem-25-13"></span>**Lemma 25.13.** *(i) Each step of
`multisequenceSplit()` keeps its invariant, and the windows end empty at
$s( r )$. (ii) Each step removes at least a quarter of the total width of
the windows; hence a split takes $O( \log N )$ steps, i.e., $O( k ( \log N
+ \log k ) \log N )$ comparisons.*

*Proof.* (i) Let $S$ be the set of the $r$ least triples ( item , range ,
position ), a prefix of their order, $t = ( x , j , m )$ the pivot, and
$c_i^*$ the number of the triples of the range $i$ before $t$, a prefix
of the range. The binary search on the window returns $c_i = \max\{
\mathit{lo}_i , \min\{ c_i^* , \mathit{hi}_i \} \}$ (and $c_j = m$), and we
show that $\sum_i c_i < r$ if and only if $t \in S$. If $t \in S$, every
triple before $t$ is in $S$, so that the $c_i$ positions below $c_i$ of
each range are in $S$, either below $\mathit{lo}_i$ or before $t$; they
exclude $t$, and $\sum_i c_i \le r - 1$. If $t \notin S$, no triple from
$t$ on is in $S$, and no position from $\mathit{hi}_i$ on is; hence $S$
lies in the positions below $\min\{ c_i^* , \mathit{hi}_i \} \le c_i$, and
$r \le \sum_i c_i$. Thus the step sends $t$ to the left exactly when
$t \in S$, and then the positions below $c_i$, and $m$ itself, are in
$S$, which is the new $\mathit{lo}$; otherwise each position from $c_i$ on
lies from $c_i^*$ or from $\mathit{hi}_i$ on, out of $S$, which is the new
$\mathit{hi}$. Since $c_i \in [ \mathit{lo}_i , \mathit{hi}_i ]$, the
windows only shrink; when they are empty, $\mathit{lo}_i$ counts the
positions of the range $i$ in $S$, i.e., $\mathit{lo} = s( r )$. The
range index breaks the ties of equal items, as the stable merge does.

(ii) Let $w$ be the total width, and order the windows by their middles $(
R_i[ m_i ] , i )$. By definition, the median $j$ is the first window at which
the widths summed in this order reach $w / 2$; hence, the windows up to $j$
weigh at least $w / 2$, and so do those from $j$ on. Let $x$ go to the left. A
window $i$ whose middle is not after $( x , j )$ has $R_i[ m_i ] \le x$ if $i <
j$ and $R_i[ m_i ] < x$ if $i > j$, and therefore its count is past $m_i$. Its
$\mathit{lo}_i$ thus rises past the middle, and it loses at least half of its
width. The other case is symmetric, with $\mathit{hi}_i$ falling to the middle
for the windows from $j$ on. Now, the total width starts at $N$, is an integer
and shrinks by a factor of at least $3/4$ at each step, and it is 0 after at
most $\log_{4/3} N + 1$ steps. Each step costs $k$ binary searches, $O( k \log
N )$ comparisons, and a sort of $k$ middles, $O( k \log k )$. $\square$

The splits are found in parallel, one per part, and cost far less than the
merge, which makes $O( N \log k )$ comparisons; with $B = 4 p$ parts the
merge takes $O( ( N / p ) \log k )$ time plus the splits. The bound of
[Lemma 25.13](25-parallel.md#lem-25-13) is that of the selection of [Varman et
al. 1991](Z-bibliography.md#ref-varman1991) up to a factor $\log k$, which
the simpler choice of the pivot costs.

**The parallel sorts.** `sort( ex , A , less )` and
`stableSort( ex , A , less )` of `ParallelSort.h` sort as the sequential sorts
of the library, which they call on the parts they cut $A$ into; the stable one
gives the same result, while the other may arrange the equivalent items
otherwise, in an order that depends on the number of threads (and is the same
for a given number, the samples having fixed seeds). With fewer than
`kParallelSortThreads` $= 3$ threads, or fewer than `kParallelSort` $= 2^{15}$
items, they are those sequential sorts; on 2 threads, in fact, the passes of
the distribution cost more than the second thread saves. Their procedure is the
samplesort of [Sanders and Winkel 2004](Z-bibliography.md#ref-sanders2004) as
engineered in IPS4o ([Axtmann et al. 2022](Z-bibliography.md#ref-axtmann2022)),
preceded by two surveys of the input ([Algorithm
25.17](25-parallel.md#alg-25-17)).

The four sorts of `ParallelSort.h` are declared as

```cpp
// declarations of <ADS/parallel/ParallelSort.h>
template< Executor E , class T , class C = std::less<> >
void sort( E & ex , std::vector< T > & A , C less = C() );
template< Executor E , class T , class C = std::less<> >
void stableSort( E & ex , std::vector< T > & A , C less = C() );
template< Executor E , VectorKey T >
void learnedSort( E & ex , std::vector< T > & A );
template< Executor E , VectorKey T >
void learnedStableSort( E & ex , std::vector< T > & A );
```

where `VectorKey` admits the integers and the floating point numbers
([chapter 12](12-sort.md#ch-12)).

<span id="alg-25-17"></span>**Algorithm 25.17.** The parallel sorts; the
recursion of line 18 is at most 3 deep.

--8<-- "generated/ParallelSort-sort.pseudo.md"

--8<-- "generated/ParallelSort-stableSort.pseudo.md"

We first run a parallel reduction by blocks. It finds whether $A$ is sorted
(then no item moves) or in decreasing order (strictly, for the stable sort;
then it is reversed in parallel), by stretches of 32 pairs with no branch
inside, which vectorize. A block stops at the first stretch out of both orders,
and on most inputs the pass therefore reads little. Then a second survey cuts
each of 8 blocks (or $p$, if more) into its maximal runs, non-decreasing or
strictly decreasing, and gives up at the ninth run of a block. If no block gave
up, $A$ is made of at most 8 runs per block. Its decreasing runs are reversed,
and all the runs are merged stably by the parallel merge above through a
buffer, in $O( ( n / p ) \log r )$ time for $r$ runs, where a distribution
would forget that order.

Otherwise the items are distributed into $k$ buckets whose concatenation is
sorted, by one of two classifiers. Let the items be numbers in their natural
order, and let $\ell$ and $u$ be the least and the greatest key of a sample
of 1024 items (the keys of `radixKey()`, with $-0$ taken as $+0$). Then the
bucket of $x$ is

$$
\min\bigl( \max( \mathrm{key}( x ) - \ell , 0 ) \gg s ,
( u - \ell ) \gg s \bigr) , \tag{25.6}
$$

with $s$ the least shift that leaves at most 256 buckets, i.e., the 8 highest
bits in which the keys of the sample differ; the keys out of the range of the
sample go to the two buckets at the ends. We remark that the bits spread the
keys only when the keys are spread, which is not the case of the floating point
numbers of a few exponents, or of the integers of a law with a heavy tail. If a
bucket gets more than 4 times its share of the sample (and 32 more), the
numbers go to the other classifier. When the sample shows at most 32 distinct
values that the bits do not separate, the numbers are counted instead (by the
stable sort of floating point numbers only if not both $-0$ and $+0$ are there,
which are equal and yet differ, while the items of one value are equal in all
their bits and any order of them is stable; since 0.2.0, before which the
stable sort of floating point numbers never counted). Each is found among
those values by counting the keys less than its key (32 comparisons in
vectors), and $A$ is filled with them in order, in 2 passes over $A$; an item
of another value sends $A$ to the other classifier.
Any other item is classified by $k - 1$ splitters taken from a sorted random
sample of $16 k$ items, an oversampling that keeps the buckets within a small
factor of $n / k$ with high probability. These splitters lie in an implicit
binary tree, which a search descends with no branch. If the sample repeats a
splitter, the items equal to each splitter go to a bucket that needs no sort
(the buckets of equality of IPS4o). In both cases $k$ is 256 for $n \ge
2^{20}$, and otherwise the larger of $4 p$ rounded up to a power of 2 and $n /
4096$ rounded down to one (at most 256 for the comparisons). A search of the
tree costs $\log_2 k + 1$ comparisons whatever the distinct keys, and
therefore $k'$ distinct keys cost $O( n \log k' )$ comparisons only from $n
\ge 2^{20}$, where the tree has its constant depth 8; below, the comparisons
per item grow with $n$ (on 4 threads, e.g., 5 at $n = 2^{16}$ and 9 at $n =
2^{20}$ for 4 distinct keys).

In all cases, the distribution is a parallel loop on $B$ blocks of $A$, each
counting its items per bucket; when the classifier compares, the bucket of each
item is kept, and an item is classified once. Then the prefix sums of the
counts in the order (bucket, block) give each block the place of its items of
each bucket in a buffer of $n$ items, and a second parallel loop moves them
there ([Figure 25.4](25-parallel.md#fig-25-4)); the prefix sums are those of
the line 16 of [Algorithm 25.17](25-parallel.md#alg-25-17), computed on one
thread over the $k B$ counts.

![Figure 25.4. The distribution of 12 items in
$B = 3$ blocks into $k = 3$ buckets (the letter of an item is its bucket,
its number its order in $A$): the counts of each block per bucket, their
prefix sums in the order (bucket, block), which are the places of the first
item of each block in each bucket, and the buffer after the
moves.](../figures/parallel-distribute.svg){#fig-25-4}

<span id="lem-25-14"></span>**Lemma 25.14.** *The distribution is stable:
two items of one bucket keep in the buffer the order they had in $A$.*

*Proof.* By construction, the prefix sums in the order (bucket, block) give the
places of a bucket to the blocks in their order, and a block moves its items in
their order to consecutive places. Two items of one block thus keep their
order, and an item of an earlier block goes before the items of a later block
in the same bucket. $\square$

Items copied as bytes, several to a line of the cache, go first to a line of 64
bytes per bucket on the stack of the thread, which is copied to the buffer when
full (the software write-combining of the radix sorts). In this way, the $k$
streams of stores leave whole lines, instead of reading each line of the buffer
before writing an item into it. This buffer comes from `Scratch.h`, which keeps
on huge pages the block of the last call that gave its room back, and gives it
to the next call if it is large enough ([Algorithm
25.18](25-parallel.md#alg-25-18)). A fresh block costs, in the faults that
clear its pages, about as much as the moves of the items into it, while the
pages of a block already used are faulted in. A call that finds the block taken
by another call allocates a new one.

<span id="alg-25-18"></span>**Algorithm 25.18.** The room of the parallel
algorithms, a cache of one entry.

--8<-- "generated/Scratch-ScratchRoom-take.pseudo.md"

Last, the threads claim the buckets from the largest down, the schedule LPT of
[Graham 1969](Z-bibliography.md#ref-graham1969), within $4 / 3$ of the best on
identical threads. A thread moves its bucket into a vector, sorts it by the
sequential sort and moves it into its place in $A$. A bucket of numbers of 32
or 64 bits in their natural order goes instead straight to its place, where the
quicksort in the vector registers sorts it, unless a scan finds it already in
order or made of few runs; a bucket of equal items is moved back as it is. A
bucket larger than $n / p$, which one thread would take too long on, is sorted
first by the same parallel sort on all the threads, down to a depth of 3
recursions; a bucket of equal items larger than $n / p$ is moved back on all
the threads, and the larger buckets after it are still sorted on all of them
(since 0.2.0; before, the first such bucket sent all the smaller ones to the
schedule LPT, which sorted on one thread those larger than $n / p$), which the
pattern `heavy` of `bench/parallel.cpp`, half the items one key, measures. With
$n$
items and $p$ threads the sort moves each item about 4 times and makes
$O( n \log k )$ comparisons to classify. We bound the time by
$O( n / p + k p )$ for the classification (the counts are $k B$ words) and
$O( ( n / p ) \log( n / k ) )$ for the buckets, when they are balanced and no
bucket exceeds $n / p$. This needs $p$ somewhat below $k$: with $k \le 256$,
buckets within a small factor of $n / k$ exceed $n / p$ from some 64 to 128
threads on, and all of them beyond 256. The buckets larger than $n / p$ are
sorted one after the other, each moved into a vector that the calling thread
initializes ($O( n )$ sequential time over all of them) and sorted by the
parallel sort on all the threads, down to the depth 3, below which a bucket is
sorted by the sequential sort on the calling thread alone.

The learned sorts `learnedSort( ex , A )` and `learnedStableSort( ex , A )`
change the classifier only ([Algorithm 25.19](25-parallel.md#alg-25-19)). On
numbers of 32 or 64 bits, the bucket of a key is read from a model of the
distribution function of a sample of 4096 keys ([Kristo et al.
2020](Z-bibliography.md#ref-kristo2020)), a grid whose cell leaves 4
comparisons with no branch instead of the 8 dependent steps of the tree. If the
sample shows a distribution that the model does not fit, the sort falls back on
the classifiers above. Note that `sort( ex , A )` does not use the model unless
one requests it, since on the measures made so far it did not beat the bits and
the tree beyond the noise of the machine.

<span id="alg-25-19"></span>**Algorithm 25.19.** The learned parallel sorts
([Kristo et al. 2020](Z-bibliography.md#ref-kristo2020)).

--8<-- "generated/ParallelSort-learnedSort.pseudo.md"

--8<-- "generated/ParallelSort-learnedStableSort.pseudo.md"

## 25.8 Products of matrices {#sec-25-8}

`ParallelNumeric.h` computes the products by a vector of the sparse matrices
`CsrMatrix` and `SellMatrix`, and the product of dense matrices of `gemm()`, by
default with the results of the sequential products bit for bit: each entry of
the output is computed by the same sequential code, with the same order of the
sums, by one thread. Each term, moreover, is added by `detail::mulAdd()` of
`DenseMatrix.h` (since 0.2.0; before, by a product and a sum, which the
compiler was free to contract), i.e., by `std::fma()`, with one rounding, where
`<cmath>` declares the fused multiply-add as fast as a product and a sum
(`FP_FAST_FMA` for the doubles, `FP_FAST_FMAF` for the floats), and by a
product and a sum where it does not. Without it, a compiler that contracts a
product and a sum into one instruction in some loops and not in others (as g++
does at `-march=x86-64-v4`) would round an entry of the parallel loop
differently from the same entry of the sequential one, and the equality would
hold only with the contraction turned off. Consider a `CsrMatrix` (or a
`BasicCsrMatrix` of any types of values and indices) of $m$ rows and
$\mathit{nnz}$ nonzeros, with $\mathit{start}( i )$ the first nonzero of the
row $i$. A row costs its nonzeros plus the store of its sum, and therefore the
rows before $i$ cost

$$
\phi( i ) = i + \mathit{start}( i ) , \qquad \text{and the part } q \text{
aims at } [ t_q , t_{q + 1} ) , \quad t_q = \Bigl\lfloor \frac{ q ( m +
\mathit{nnz} ) }{ B } \Bigr\rfloor , \tag{25.7}
$$

where $\phi$ grows with $i$. Hence, the rows are cut into $B = \min\{ 4 p , m
\}$ parts of equal $m + \mathit{nnz}$, each bound found by a binary search on
$\phi$, and each part is multiplied on one thread ([Algorithm
25.20](25-parallel.md#alg-25-20)). These bounds are the diagonals of the merge
path of [Merrill and Garland 2016b](Z-bibliography.md#ref-merrill2016b),
applied to whole rows. The path goes from $( 0 , 0 )$ to $( m , \mathit{nnz}
)$, with a step to the right for each nonzero and a step down for the end of
each row, and the diagonal $t$ is the set of the points $( i , j )$ with $i +
j = t$ ([Figure 25.5](25-parallel.md#fig-25-5)).

![Figure 25.5. The merge path of a `CsrMatrix` of 4 rows of 1, 5, 0 and 2 nonzeros: the path (in violet) merges the 8 nonzeros, each labeled by its row, with the ends of the 4 rows, and the diagonals $t_1 = 4$ and $t_2 = 8$ of (25.7) cut it into $B = 3$ parts of 4 steps. On the merge path the first part stops inside the row 1, whose partial sum it leaves as a carry, and the second part stores the sum of the row 1 at its first step down; by whole rows the first part would take all the row 1, of $\ell = 5$ nonzeros.](../figures/parallel-mergepath.svg){#fig-25-5}

The products are declared as

```cpp
// declarations of <ADS/parallel/ParallelNumeric.h>
enum class SpmvSplit { rows , merge };
template< Executor E , class T , std::integral I , std::integral P >
void multiply( E & ex , const BasicCsrMatrix< T , I , P > & A , const T * x ,
               T * y , SpmvSplit how = SpmvSplit::rows );
template< Executor E , class T , std::integral I , std::integral P >
std::vector< T > multiply( E & ex , const BasicCsrMatrix< T , I , P > & A ,
                           const std::vector< T > & x ,
                           SpmvSplit how = SpmvSplit::rows );
template< Executor E , std::size_t C >
void multiply( E & ex , const SellMatrix< C > & A , const double * x ,
               double * y , SpmvSplit how = SpmvSplit::rows );
template< Executor E , std::size_t C >
std::vector< double > multiply( E & ex , const SellMatrix< C > & A ,
                                const std::vector< double > & x ,
                                SpmvSplit how = SpmvSplit::rows );
template< Executor E , class T >
void gemm( E & ex , std::size_t m , std::size_t n , std::size_t k , T alpha ,
           const T * A , std::size_t lda , const T * B , std::size_t ldb ,
           T beta ,
           T * C , std::size_t ldc );
template< Executor E , class T >
DenseMatrix< T > multiply( E & ex , const DenseMatrix< T > & A ,
                           const DenseMatrix< T > & B );
```

<span id="alg-25-20"></span>**Algorithm 25.20.** The product of a sparse
matrix by rows by a vector, by whole rows and on the merge path of [Merrill
and Garland 2016b](Z-bibliography.md#ref-merrill2016b), in place and as a new
vector, and the same for a matrix by chunks of $C$ rows.

--8<-- "generated/ParallelNumeric-multiply.pseudo.md"

--8<-- "generated/ParallelNumeric-multiplyMerge.pseudo.md"

--8<-- "generated/ParallelNumeric-multiply-2.pseudo.md"

--8<-- "generated/ParallelNumeric-multiply-3.pseudo.md"

--8<-- "generated/ParallelNumeric-multiply-4.pseudo.md"

<span id="lem-25-15"></span>**Lemma 25.15.** *(i) Each part of the product of
a `CsrMatrix` by whole rows costs less than $( m + \mathit{nnz} ) / B + 1 +
\ell$, where $\ell$ is the largest number of nonzeros of a row. (ii) On the
merge path, each part costs at most $\lceil ( m + \mathit{nnz} ) / B \rceil$
steps, and after the fix-up of the carries each $y[ i ]$ is the sum of the
products of the row $i$, each taken once.*

*Proof.* (i) Let $\phi$ and $t_q$ be as in (25.7), $T = m + \mathit{nnz}$, and
let the part $q$ be the rows $[ r_0 , r_1 )$, nonempty (an empty part costs
nothing). Here the binary searches give the first rows with $\phi \ge t_q$ and
$\phi \ge t_{q + 1}$, whence $\phi( r_0 ) \ge t_q$ and $\phi( r_1 - 1 ) \le
t_{q + 1} - 1$, the values being integers. Hence the cost of the part is
$\phi( r_1 ) - \phi( r_0 )$, where $\phi( r_1 ) = \phi( r_1 - 1 ) + 1 +
\ell_{r_1 - 1}$, $\ell_i$ the nonzeros of the row $i$. Hence it is at most
$t_{q + 1} - t_q + \ell \le \lceil T / B \rceil + \ell < T / B + 1 + \ell$.

(ii) The point of the diagonal $t$ is $( i , t - i )$ for the number $i$ of
the ends of rows among the first $t$ steps of the path; since
$\mathit{start}( i' + 1 ) + i' + 1$ grows with $i'$, the end of the row
$i'$ is among them if and only if $\mathit{start}( i' + 1 ) \le t - i' -
1$, which the binary search tests. The part $q$ takes the steps from $t_q$
to $t_{q + 1}$, i.e., $t_{q + 1} - t_q \le \lceil T / B \rceil$ of them,
and the parts take each step once. A nonzero of the row $i$ is added
either to the sum that the part ending the row $i$ stores in $y[ i ]$, or
to the carry of a part that stops inside the row $i$ and is added to
$y[ i ]$ by the fix-up, which runs after all the parts; hence each nonzero
is counted once. $\square$

By default a row is never split among threads, which would change the order of
its sums; a row longer than a part thus forms a part with no other row. Hence a
matrix with a few rows holding most of the nonzeros (e.g., one whose lengths of
the rows follow a power law, as the degrees of many graphs do) is unbalanced by
the term $\ell$ of the lemma. With `SpmvSplit::merge` (since 0.2.0) the product
is instead the merge-based one of [Merrill and Garland
2016b](Z-bibliography.md#ref-merrill2016b). The path merges the $m$ ends of the
rows with the $\mathit{nnz}$ nonzeros, a step being a nonzero or the store of
the sum of a row. The part $q$ is the stretch between its diagonals $t_q$ and
$t_{q + 1}$, whose points $( i , t - i )$ are found by a binary search on $i$
(the largest $i$ with $\mathit{start}( i ) \le t - i$, which puts the end of a
row before the nonzeros of the next one). A thread stores the sums of the rows
that end in its stretch, the first possibly begun by the threads before it,
and keeps the partial sum of the row where its stretch stops, its *carry*;
after all the threads, the carries are added to their rows in the order of the
parts. Each part then costs at most $\lceil T / B \rceil$ steps whatever the
lengths of the rows, at the price of $2 B$ binary searches of $O( \log m )$
steps and $B$ additions. The sums of the rows split are formed in another
order, and they equal those of the sequential product up to the rounding
(exactly, e.g., on integers). A `SellMatrix` is cut in the same ways, its
chunks of $C$ rows taking the place of the rows and their columns of $C$
places, padding included, that of the nonzeros; on the merge path a carry is
the $C$ sums of the chunk where a part stops, added to the rows of its lanes.

Of course, the merge path pays off only on skewed matrices, since on rows of
nearly equal lengths the two partitions differ by at most a row per part, and
on many threads, since the parts shrink as $B$ grows while the term $\ell$ of
the lemma does not; e.g., rows whose lengths follow a power law, multiplied on
all the cores of a socket. It gives up, however, the bitwise equality with the
sequential product. We therefore keep `SpmvSplit::rows` as the default, so that
a program obtains the same vector on any number of threads, and a program that
passes `SpmvSplit::merge` opts out of that guarantee; the choice is measured by
the case `spmv` of the benchmark `parallel`. It multiplies matrices whose rows
have uniform lengths and lengths from a power law, by whole rows and on the
merge path, against Eigen and the loops by rows of ParlayLib and oneTBB; its
ratios go in [Table 25.4](25-parallel.md#tab-25-4), empty until the campaign
([§B.7](B-benchmarks.md#sec-B-7)). By Lemma 25.15, we expect the two partitions
to be within the noise of each other on the uniform rows, and the merge path to
gain (possibly by a factor that grows with the threads) on the rows of the
power law. Note that the product moves $12 \mathit{nnz} + 8 ( m + n )$ bytes (a
value of 8 bytes and a column of 4 per nonzero, and the vectors $x$ and $y$)
for $2 \mathit{nnz}$ operations. It is thus bound by the bandwidth of the
memory, and $p$ threads gain at most the ratio of the bandwidth of the socket
to that of one core.

Unlike the sparse one, the product of dense matrices is bound by the
operations, $2 m n k$ for $C \gets \alpha A B + \beta C$ ([Algorithm
25.21](25-parallel.md#alg-25-21)). With the backend of a CBLAS it is one call
of the CBLAS from the calling thread, as in the sequential `gemm()`. In fact,
the CBLAS runs on threads of its library (e.g., those of
`OPENBLAS_NUM_THREADS`), and the threads of both would multiply each other. The
result is that of the sequential call, as it is the same call. Without a CBLAS,
each of $t = \min\{ p , m \}$ threads takes a range of the rows of $C$, as
evenly as they go. It computes them by the loops of the sequential product,
blocked in such a way that a block of $B$ stays in the cache while the rows of
$C$ run over it; the sum of an entry thus runs in the order of the common index
on any split of the rows. We remark that the threads do not share a packed
panel of $B$, as the many-threaded products of [Smith et al.
2014](Z-bibliography.md#ref-smith2014) do: each thread reads all of $B$, which
costs bandwidth that a CBLAS saves.

<span id="tab-25-4"></span>**Table 25.4.** The time of each competitor
divided by that of the product of a `CsrMatrix` on the pool of ADS, by whole
rows (above 1 when ADS is faster), in the case `spmv` of `parallel`, at the
largest number of threads and the largest size of the campaign, as
`bench/plots.py` writes it.

| Rows | Eigen | ParlayLib | oneTBB |
|---|---|---|---|
| uniform | | | |
| power law | | | |

<span id="alg-25-21"></span>**Algorithm 25.21.** The product of dense
matrices.

--8<-- "generated/ParallelNumeric-gemm.pseudo.md"

--8<-- "generated/ParallelNumeric-multiply-5.pseudo.md"

## 25.9 Visits of graphs, the suffix array and the LCP array {#sec-25-9}

**The visit in breadth.** The levels of a visit in breadth from $s$ are

$$
L_0 = \{ s \} , \qquad L_{\ell + 1} = \{ v \notin L_0 \cup \cdots \cup
L_\ell : ( u , v ) \in E \text{ for some } u \in L_\ell \} , \tag{25.8}
$$

and a node of $L_\ell$ is at distance $\ell$ from $s$. `bfsDistances( ex , g ,
s , gt )` of `ParallelGraph.h` builds each level of a `StaticGraph` by (25.8)
in either of two directions ([Beamer, Asanović and Patterson
2012](Z-bibliography.md#ref-beamer2012)). From the top down, the nodes of the
frontier $L_\ell$ claim their neighbors not yet reached, by a compare-and-swap
of the distance to $\ell + 1$. A node not yet reached holds $-1$ minus its
degree, as the parents of the visit of Beamer, Asanović and Patterson. Hence
the thread whose compare-and-swap succeeds reads the degree of the node from
the word it replaced, and adds it to $m_f$, the arcs out of the next frontier,
with no read of the offsets of the node (which would be a second miss of the
cache for each node claimed); a last loop sets these words back to $-1$. The
frontiers are windows of one queue of $n$ nodes, since each node enters it once
at most. A block of the loop on a frontier stages the nodes it claims in a
buffer of 512 nodes, and moves the buffer to the end of the queue by one
fetch-and-add on its length when the buffer fills and when the block ends (the
queue buffers of the GAP benchmark suite). The order of the next frontier thus
depends on the threads, but its set does not, nor do the distances ([Figure
25.6](25-parallel.md#fig-25-6)).

![Figure 25.6. A step from the top down of `bfsDistances()` at the level 1, on 10 nodes. The word $d[ v ]$ of a node not yet reached holds $-1$ minus its degree; the frontier $L_1 = \{ 1 , 2 \}$ (in violet) is a window of the queue. The two blocks of the loop on $L_1$ claim the nodes 3, 8 and 4 by compare-and-swaps of their words from $-1 - \deg$ to 2, add the degrees read in the words replaced (2, 3 and 1) to $m_f$, stage the nodes in their buffers, and move each buffer to the end of the queue by one fetch-and-add on its length (in orange).](../figures/parallel-bfs.svg){#fig-25-6}

From the bottom up, each node not yet reached looks among the arcs into it
for one whose tail is in the frontier, kept as a bitmap, and stops at the
first it finds. With $m_f$ the arcs out of the frontier and $m_u$ the arcs
still to check, the visit changes its direction by the rule

$$
\text{down} \to \text{up if } m_f > \frac{ m_u }{ \alpha } , \qquad
\text{up} \to \text{down if } | L_{\ell + 1} | < | L_\ell | \text{ and }
| L_{\ell + 1} | \le \frac{ n }{ \beta } , \tag{25.9}
$$

with $\alpha = 15$ and $\beta = 18$ (lines 5 and 11 of the first procedure of
[Algorithm 25.22](25-parallel.md#alg-25-22)). The first condition typically
holds on the few large levels of the graphs of small diameter (e.g., the social
networks), where most of the arcs out of the frontier would lead to nodes
already reached. From the bottom up, a step reads the arcs into each node,
i.e., those of $g$ if it is unoriented and those of its transpose `gt` if it is
oriented; with no transpose an oriented graph is visited from the top down
only. Each block of the loop from the bottom up owns 16 words of the bitmap of
the next frontier (1024 nodes), which it builds in a register and writes once.
Thus the bitmap is never cleared, and no two blocks share a word. The queue and
the two bitmaps are taken from the room that the parallel algorithms keep
between their calls (`Scratch.h`); a level therefore allocates nothing, and a
visit that follows another one (usually) finds their pages already in memory.
Finally, the loops cut a frontier into blocks of 64 nodes and the bitmap into
blocks of 1024 nodes, up to 4096 blocks (rather than the 64 of the loops on
uniform work, cf. [§25.6](25-parallel.md#sec-25-6)). On many threads, the
dynamic schedule may then balance the degrees, and the first hits of the steps
from the bottom up.

The two algorithms on graphs are declared as

```cpp
// declarations of <ADS/parallel/ParallelGraph.h>
template< Executor E , class W , ArcLayout AL >
std::vector< int >
bfsDistances( E & ex , const StaticGraph< W , AL > & g , int s ,
              const StaticGraph< W , AL > * gt = nullptr );
template< Executor E , class W , ArcLayout AL >
std::size_t bfsInsertArcs( E & ex , const StaticGraph< W , AL > & g ,
                           std::span< const std::pair< int , int > > added ,
                           std::vector< int > & d );
template< Executor E , class W , ArcLayout AL >
std::vector< int >
connectedComponents( E & ex , const StaticGraph< W , AL > & g );
```

<span id="alg-25-22"></span>**Algorithm 25.22.** The visit in breadth that
optimizes its direction ([Beamer, Asanović and Patterson
2012](Z-bibliography.md#ref-beamer2012)), and the distances brought up to date
after the insertion of arcs.

--8<-- "generated/ParallelGraph-bfsDistances.pseudo.md"

--8<-- "generated/ParallelGraph-bfsInsertArcs.pseudo.md"

<span id="lem-25-16"></span>**Lemma 25.16.** *Both directions build the
level $L_{\ell + 1}$ of (25.8), whatever the order of the threads; hence
`bfsDistances()` gives the distances of the sequential visit. With $k$
steps from the bottom up its work is $O( ( n + m ) ( 1 + k ) )$, and it runs
$O( D )$ parallel loops on a graph of eccentricity $D$ from $s$, each as deep
as its largest block, after the $O( n )$ initialization of the returned vector
of the distances on the calling thread. Moreover, if $d$ holds the distances
from $s$ in $g$
without the arcs of $A$, `bfsInsertArcs( ex , g , A , d )` leaves in $d$ the
distances from $s$ in $g$, with work $O( |A| \log n + \sum_v
\deg( v ) )$ over the nodes $v$ whose distance falls, each counted once per
fall.*

*Proof.* From the top down, a node $v$ not yet reached with a neighbor in
$L_\ell$ is claimed by some arc, since the claims fail only on the nodes
already reached. Moreover, the compare-and-swap succeeds for one claimant only,
which writes $\ell + 1$ whoever it is; a node of an earlier level keeps its
distance. From the bottom up, a node not yet reached enters the level if and
only if one of its arcs comes from the bitmap of $L_\ell$, which is fixed
during the step. As to the costs, from the top down each node enters one
frontier, and the arcs out of it are read once, at that step; the steps from
the top down thus read $O( n + m )$ in all. A step from the bottom up scans all
the $n$ nodes and reads at most all the $m$ arcs into them, hence $O( n + m )$
each and $O( ( n + m ) k )$ for $k$ of them. There are at most $D + 1$ levels,
and each step is one parallel loop over the frontier or over the words of the
bitmap, whose blocks append to the queue in any order. As to the insertions,
the distances only fall. The falls the algorithm makes are bounds that some
path of $g$ attains, since a seed takes $d[ u ] + 1$ over an arc $( u , v )$ of
$g$ and a claim $\ell + 1$ over an arc out of a node at distance $\ell$.
Conversely, let $P$ be a shortest path from $s$ to $v$ in $g$ shorter than $d[
v ]$, and let $( u , w )$ be its first arc of $A$. The part of $P$ up to $u$
lies in $g$ without $A$, hence $d[ u ]$ is its length, and the seed of $( u , w
)$ lowers $w$ to its distance in $g$ unless $w$ already has it. Each later node
$x$ of $P$, with predecessor $y$, then gets its distance in $g$. If the
distance of $y$ fell, $y$ enters the frontier of its level and claims its arcs,
those of $A$ included; otherwise either $( y , x )$ is in $A$ and its seed
lowers $x$, or it is an arc of $g$ without $A$ and $d[ x ] \le d[ y ] + 1$
already. A node lowered to a level larger than its final one is skipped at that
level, since its distance is no longer that level. Also, a compare-and-swap
that lowers a node to $\ell + 1$ succeeds once at most, and hence a node enters
a frontier once per fall; the radix sort of the seeds by their levels costs $O(
|A| \log n )$ at most. The loop over the arcs of one node runs on one thread,
whence the depth of a block. $\square$

The two directions thus differ in the arcs they read: from the top down the
arcs out of the frontier, and from the bottom up those into the nodes not
yet reached, up to their first hit; the thresholds $\alpha$ and $\beta$
keep $k$ to the few large levels where these steps read fewer arcs than the
top down would.

The insertions are the decreases of [Ramalingam and Reps
1996](Z-bibliography.md#ref-ramalingam1996) with unit weights, in the batch
form of [Bauer and Wagner 2009](Z-bibliography.md#ref-bauer2009): the priority
queue of the sequential repair becomes the levels, since a unit weight lowers a
node to the next level only. The function `bfsInsertArcs()` (since 0.2.0) is a
warm start that a program opts into, which keeps $d$ between two calls: the
visit from scratch keeps no state for it, and costs the same whether or not it
is ever called. A deletion instead raises the distances of the subtree of the
visit that it cuts, which the visits from the top down cannot repair with
compare-and-swaps that only lower. We leave it to a visit from scratch, and the
sequential `ShortestPathsObserver` of `Reoptimization.h`
([§14.13.2](14-graph.md#sec-14-13-2)) repairs both kinds on the graphs that
change in place.

**The connected components.** `connectedComponents( ex , g )` labels each node
with the least node of its component, on the concurrent union-find of the
library ([§24.6](24-concurrent.md#sec-24-6)). A link hooks the larger of two
roots under the smaller by a compare-and-swap, and tries again from the new
roots if another thread moved first (the hooks of [Shiloach and Vishkin
1982](Z-bibliography.md#ref-shiloach1982)). In addition, the sampling of
Afforest ([Sutton, Ben-Nun and Barak 2018](Z-bibliography.md#ref-sutton2018))
skips most of the links. Each node first links its first 2 neighbors, one round
at a time, after each of which the trees are compressed. A sample of 1024 nodes
then finds the root $c$ most frequent among them, i.e., (with high probability)
the largest component, and only the nodes outside it link the rest of their
neighbors ([Algorithm 25.23](25-parallel.md#alg-25-23)).

<span id="alg-25-23"></span>**Algorithm 25.23.** The connected components by
the sampling of Afforest.

--8<-- "generated/ParallelGraph-connectedComponents.pseudo.md"

<span id="lem-25-17"></span>**Lemma 25.17.** *On an unoriented graph the
sets of the union-find at the end of [Algorithm
25.23](25-parallel.md#alg-25-23) are the connected components, and the label
of each node is the least node of its component, whatever the order of the
links.*

*Proof.* By [Lemma 24.7](24-concurrent.md#lem-24-7), the parent of a node is
never larger than the node, since a hook puts a root under a smaller one and a
compression replaces a parent by an ancestor. Hence, the parents form no cycle,
and the root of a set is its least node. A set is contained in a component,
since a link joins the ends of an arc. Conversely, an arc $( v , u )$ with an
end $u$ outside the set of $c$ is read from $u$, since the graph is unoriented
and $u$ does not skip its arcs; an arc whose ends both skipped it joins two
nodes already in one set. $\square$

The arcs inside the giant component, often most of them, are never read. An
oriented graph is taken as unoriented, its arcs read from their tails only,
and then no node is skipped, since the argument of [Lemma
25.17](25-parallel.md#lem-25-17) needs each arc to be seen from both ends.

**The biconnected components.** The visit of Hopcroft and Tarjan
([§14.5.6](14-graph.md#sec-14-5-6)) is inherently sequential. Also, the
parallel algorithms that follow a tree of a visit in breadth have a depth that
grows with the diameter, which is large on the road networks and on the grids.
In `ParallelBiconnectivity.h` (since 0.2.0), `biconnectedComponents( ex , g )`
is FAST-BCC ([Dong, Wang, Gu and Sun 2023](Z-bibliography.md#ref-dong2023)): it
takes any spanning forest $F$ and keeps $O( n )$ words besides the graph, with
no auxiliary graph of $O( m )$ edges as in the algorithm of [Tarjan and Vishkin
1985](Z-bibliography.md#ref-tarjan1985vishkin). Its forest is that of the links
of Afforest above that join two sets, rooted at the least node of each tree. We
number the nodes of $F$ in a preorder, with $\mathit{pre}( v )$ the number of
$v$, $\mathit{last}( v )$ the largest number in its subtree $T_v$ and $p( v )$
its parent. This preorder comes from the tour of Euler of the arcs of $F$, in
which the arc after $( u , v )$ is the arc after $( v , u )$ in the row of $v$
(taken cyclically). Cut at the arc into its root that precedes the first arc
out of it, the tour of each tree is a list, which a sparse ruling set ranks
([Helman and JaJa 2001](Z-bibliography.md#ref-helman2001)). As rulers we take
the first arc of each list and about one arc in 64, picked by a hash. Each
ruler walks the list up to the next one and ranks the arcs that it meets. The
walks of each list are then added up in their order, by pointer jumping on the
rulers ([Wyllie 1979](Z-bibliography.md#ref-wyllie1979)): each round adds to a
ruler the count of the one its pointer reaches and doubles the jump, on the
rulers not yet at the head of their list, in $O( \log n )$ rounds ([Algorithm
25.24](25-parallel.md#alg-25-24); since 0.2.0, before which the rulers of a
tree were added up on one thread, some $2 n / 64$ steps in a tree of $n$
nodes).

<span id="lem-25-18"></span>**Lemma 25.18.** *In the list of a tree of $s$
nodes rooted at $r$, the $2 ( s - 1 )$ arcs of the tree come once each,
starting from the first arc out of $r$, and for each edge $[ u , v ]$ with $u =
p( v )$ the arc $( u , v )$ precedes $( v , u )$, and the arcs between them are
those of the edges of $T_v$. Hence numbering $r$ and then each node $v$ by the
place of $( p( v ) , v )$ among the arcs going down (those that precede their
reverse) gives a preorder, and $\mathit{last}( v ) = \mathit{pre}( v ) + (
\mathit{rank}( v , p( v ) ) - \mathit{rank}( p( v ) , v ) - 1 ) / 2$.*

*Proof.* The successor of an arc is a bijection on the arcs of the tree. Its
cycle from the first arc out of $r$ is the tour of Euler of the tree, which
goes down each edge and comes back up it after all the subtree below ([Tarjan
and Vishkin 1985](Z-bibliography.md#ref-tarjan1985vishkin)). In the list, this
cycle is cut where it comes back to $r$ for the last time. Thus, the arcs of
$T_v$ and the two arcs of $[ p( v ) , v ]$ fill an interval of the list, of $2
\lvert T_v \rvert$ arcs, and the nodes of $T_v$ are numbered after $v$ and
before the other nodes. Finally, the number of the nodes of $T_v$ other than
$v$ is half the arcs between $( p( v ) , v )$ and $( v , p( v ) )$. $\square$

FAST-BCC tags each node $v$ with $\mathit{low}( v )$ and $\mathit{high}( v )$,
the least and the largest $\mathit{pre}$ of a node of $T_v$ or of a neighbor of
one; these are the minimum and the maximum of the tags of the single nodes over
the interval $[ \mathit{pre}( v ) , \mathit{last}( v ) ]$ of the preorder. They
are answered by the sparse tables of `RangeMinimum.h` on the minima and the
maxima of blocks of 64 places, with the prefixes and the suffixes of the blocks
for the two ends ([§6.9](06-search.md#sec-6-9)). An edge $[ p( v ) , v ]$ of
$F$ is a *fence* if $\mathit{low}( v ) \ge \mathit{pre}( p( v ) )$ and
$\mathit{high}( v ) \le \mathit{last}( p( v ) )$, i.e., if no edge leaves $T_v$
but into $T_{p( v )}$. In turn, the *skeleton* $S$ holds the edges of $F$ that
are not fences and the edges of $G$ whose ends are not one an ancestor of the
other; the other edges between an ancestor and a descendant, and the loops, are
left out.

<span id="lem-25-19"></span>**Lemma 25.19.** *Every connected component of $S$
but the roots of $F$, which are alone, is a block of $G$ less its head; the
head is the parent of each node $v$ of the component with $p( v )$ outside it,
and the block of an edge $[ u , w ]$ that is not a loop is the component of its
end of larger $\mathit{pre}$. Hence the result of `biconnectedComponents( ex ,
g )` is that of `biconnectedComponents( g )`, whatever the forest.*

*Proof.* Let an edge of $F$ above $v$ not be a fence. Then there is an edge $[
x , y ]$ with $x \in T_v$ and $y \notin T_{p( v )}$, and the path of $F$ from
$x$ to $y$ and $[ x , y ]$ form a simple cycle through $[ p( v ) , v ]$ and $[
p( p( v ) ) , p( v ) ]$. Hence $v$ and $p( v )$ are in one block, of which
neither is the head (the block holds $p( p( v ) )$, nearer to the root).
Similarly, an edge $[ u , w ]$ between two subtrees closes a simple cycle with
the path of $F$ through the least common ancestor of $u$ and $w$, which holds
$[ p( u ) , u ]$ and $[ p( w ) , w ]$; again neither $u$ nor $w$ is the head. A
node $v$ that is not a root is the head of every block that holds it but one
(the block of the first edges of the paths from $v$ to the root), and therefore
each component of $S$ lies in one block less its head. The converse, i.e., that
the nodes of a block other than its head are joined in $S$, is the main theorem
of [Dong, Wang, Gu and Sun 2023](Z-bibliography.md#ref-dong2023), proved by
induction from the leaves of $F$. Its proof rests on two facts: the edges of
$F$ restricted to a block span it, and a path in the block that avoids $p( v )$
and leaves $T_v$ into the subtree of a sibling crosses an edge of $S$ between
two subtrees. A root has only fences below it and edges to its descendants, and
hence no edge in $S$. Finally, a node $v$ of a component with $p( v )$ outside
it has $p( v )$ in the block, since the restriction of $F$ to the block spans
it; then $p( v )$ is the head. As for the edges, the block of an edge is that
of the edge of $F$ above its lower end, by the cycles above; for an edge
between an ancestor and a descendant, it follows from the cycle that the edge
closes with the path of $F$ between them. $\square$

We compute the components of $S$ by Afforest, on the arcs kept by a test of the
tags of their two ends; this test gives the same answer from both ends, as
required by [Lemma 25.17](25-parallel.md#lem-25-17). Then a node $v$ of a
component with $p( v )$ outside it gives the head of its block. This block is a
bridge if $v$ has no arc in $S$ and one arc to $p( v )$. Also, $p( v )$ is a
cut node unless it is a root that heads only one block (a root compares the
block of each child with the first one written, by a compare-and-swap).
Finally, `twoEdgeConnectedComponents( ex , g )` runs Afforest once more on the
arcs that are neither loops nor bridges, and its least nodes are those of the
sequential function.

<span id="alg-25-24"></span>**Algorithm 25.24.** The blocks by FAST-BCC ([Dong,
Wang, Gu and Sun 2023](Z-bibliography.md#ref-dong2023)) on the forest of
Afforest, rooted by the tour of Euler, and the 2-edge-connected components.

--8<-- "generated/ParallelBiconnectivity-biconnectedComponents.pseudo.md"

--8<-- "generated/ParallelBiconnectivity-rootForest.pseudo.md"

--8<-- "generated/ParallelBiconnectivity-twoEdgeConnectedComponents.pseudo.md"

The work is $O( n + m )$ expected, with the sparse table of the $n / 64$ blocks
built on one thread in $O( ( n / 64 ) \log n )$ and the pointer jumping on the
rulers in $O( ( n / 32 ) \log n )$, at most $n$ for $n < 2^{31}$. The arrays
that do not leave the function (those of the forest, of the tour and of the
tags, about twenty of $n$ or $2 n$ words) are allocated with no initialization
and filled by parallel loops, and so are the parents of the union-finds. Hence
the threads, not the caller only, write their pages first (and the kernel
clears them as they fault in). An array cleared by the caller, at about one
page fault for each 4 KB, would add $\Theta( n )$ time on one thread to each
run, whatever the threads. The depth is that of the hooks of Afforest, of the
walks of the ruling set (whose longest walk has $O( \log n )$ arcs with high
probability) and of the $O( \log n )$ rounds on the rulers, each a parallel
loop, but for the loops over the arcs of a node of large degree, which run on
one thread. Each arc of $G$ is read up to four times (by the two runs of
Afforest, by the tags and by the test of the heads), and each arc of $F$ about
six times, against the two reads of the visit in depth. On one thread we
therefore expect FAST-BCC to be slower than the sequential visit by a small
factor. On a few threads it should be faster, the more so on the graphs of
large diameter, where the visits in breadth of the other parallel algorithms
take many rounds. Neither ParlayLib nor the GAP benchmark suite has a
biconnectivity; the competitors of the benchmark are therefore the code of
FAST-BCC of its authors, on the same graphs and threads when its sources are
given ([§B.1](B-benchmarks.md#sec-B-1)), and the algorithm of Tarjan and
Vishkin of GBBS ([Dhulipala, Blelloch and Shun
2021](Z-bibliography.md#ref-dhulipala2021)), run as a separate program on the
graphs that the benchmark writes. The two functions are declared as

```cpp
// declarations of <ADS/parallel/ParallelBiconnectivity.h>
template< Executor E , Graph G >
BiconnectedComponents biconnectedComponents( E & ex , const G & g );
template< Executor E , Graph G >
std::vector< int > twoEdgeConnectedComponents( E & ex , const G & g );
```

**The LCP array.** The LCP array of a text $T$ of $n$ symbols and of its suffix
array $\mathit{SA}$ holds the longest common prefixes of the suffixes adjacent
in $\mathit{SA}$. We compute it by `lcpArray( ex , T , SA )` of
`ParallelText.h`, which reads it from the permuted array $\mathit{PLCP}[ i ] =
\mathrm{lcp}( i , \Phi[ i ] )$, where $\Phi[ i ]$ is the suffix before $i$ in
the order of $\mathit{SA}$ ([Kärkkäinen, Manzini and Puglisi
2009](Z-bibliography.md#ref-karkkainen2009)). We base the algorithm on the
following property.

<span id="lem-25-20"></span>**Lemma 25.20.** *For $i \ge 1$ such that the
suffix $i - 1$ is not the least,*

$$
\mathit{PLCP}[ i ] \ge \mathit{PLCP}[ i - 1 ] - 1 . \tag{25.10}
$$

*Hence a scan of a range of $L$ consecutive suffixes of the text, which
starts from $h = 0$ and resumes each comparison at $h - 1$, makes at most
$2 L + \max_i \mathit{PLCP}[ i ]$ comparisons of symbols.*

*Proof.* Let the suffixes $i - 1$ and $\Phi[ i - 1 ]$ share a prefix of $h >
0$ symbols (for $h = 0$ the claim is trivial). Removing the first symbol,
equal in both, keeps their order; hence the suffix $\Phi[ i - 1 ] + 1$ comes
before $i$ in the order of the suffixes and shares $h - 1$ symbols with it.
Now, the suffixes that lie between two suffixes in the order share with both at
least the prefix that these two share, and $\Phi[ i ]$, the suffix right
before $i$, lies between $\Phi[ i - 1 ] + 1$ (included) and $i$; thus it
shares at least $h - 1$ symbols with $i$. For the scan, each comparison
either matches, and raises $h$ by 1, or fails, at most once per suffix;
$h$ starts at 0, ends at most at $\max_i \mathit{PLCP}[ i ]$, and falls by
at most 1 per suffix, so that the matches are at most
$L + \max_i \mathit{PLCP}[ i ]$. $\square$

By (25.10) a scan of $i$ in the order of the text can resume each comparison
at $h - 1$. Since $h$ grows by at most $n$ in all and decreases by at most 1
per suffix, the scan makes $O( n )$ comparisons ([Kasai et al.
2001](Z-bibliography.md#ref-kasai2001)). Our parallel version computes
$\Phi$, and at the end $\mathit{LCP}[ r - 1 ] = \mathit{PLCP}[ \mathit{SA}[
r ] ]$, by parallel loops of scattered moves. In between, it cuts the scan
into $4 p$ parts of the text, each scanned from $h = 0$ ([Algorithm
25.25](25-parallel.md#alg-25-25)).

Inequality (25.10) is then not used across the borders of the parts, which
leaves the result the same. By [Lemma 25.20](25-parallel.md#lem-25-20), summed
over the $4 p$ parts, the work is $O( n + p \max_i \mathit{PLCP}[ i ] )$; on a
text of one repeated symbol, whose lcp are as long as the text, the parts
therefore save no work. Furthermore, the scan in the order of the text reads
$\Phi[ i ]$ and $T[ \Phi[ i ] + h ]$ at random once per suffix, where the
algorithm of Kasai reads the rank and the suffix array at random.
`lcpArrayPhi()` does the same on a text of bytes and a suffix array of a
narrower type of index. Its comparisons take the first 4 symbols one by one,
since most lcp are short, and then 8 at a time by a load of 8 bytes, the first
different byte being found by the trailing zeros of the exclusive or; it also
fetches the text at $\Phi[ i + 16 ]$ ahead of its use.

The two functions are declared as

```cpp
// declarations of <ADS/parallel/ParallelText.h>
template< Executor E , class S >
std::vector< std::size_t > lcpArray( E & ex , const S & T ,
                                     const std::vector< std::size_t > & SA );
template< Executor E , class I >
std::vector< I > lcpArrayPhi( E & ex , std::string_view T ,
                              const std::vector< I > & SA );
```

the second for a text of bytes and a suffix array of indices of the type
`I` ([chapter 15](15-string.md#ch-15)).

<span id="alg-25-25"></span>**Algorithm 25.25.** The parallel LCP array by
the permuted LCP ([Kärkkäinen, Manzini and Puglisi
2009](Z-bibliography.md#ref-karkkainen2009)) on the scan of [Kasai et al.
2001](Z-bibliography.md#ref-kasai2001), and the comparison by words of
`lcpArrayPhi()`.

--8<-- "generated/ParallelText-lcpArray.pseudo.md"

--8<-- "generated/ParallelText-lcp.pseudo.md"

**The suffix array.** The sequential constructions of the suffix array that run
in linear time ([§15.5](15-string.md#sec-15-5)), SA-IS and the Skew algorithm,
are hard to run in parallel for different reasons. In SA-IS, the induction
scans the buckets in one order, each step placing a suffix that a later step
reads (libsais has a version on OpenMP, whose threads share the work of each
scan by blocks while the order of the scan is kept). Instead, the Skew
algorithm (DC3) is parallel by its sorts and merges ([Kärkkäinen, Sanders and
Burkhardt 2006](Z-bibliography.md#ref-karkkainen2006)), but it sorts all the
suffixes of the sample at each level of a recursion. In `ParallelText.h` we
build the array (since 0.2.0) by the *prefix doubling* of [Manber and Myers
1993](Z-bibliography.md#ref-manber1993) with the discarding of the suffixes
already sorted ([Dementiev et al.
2008](Z-bibliography.md#ref-dementiev2008sa)), as engineered in the suffix
array of ParlayLib and PBBS ([Shun et al.
2012](Z-bibliography.md#ref-shun2012)). After the round $h$ the suffixes are
sorted by their first $2 h$ symbols. The *segments* of suffixes still tied are
the only ones sorted again, by the rank of the suffix $h$ places on, while a
segment of one suffix is dropped. On most texts few suffixes survive more than
a few rounds; on a text of one repeated symbol, however, the rounds are $\lceil
\log_2 ( n / w ) \rceil$ and the work is $O( n \log n )$.

Our version differs from that of ParlayLib in three points. First, the first
round packs as many symbols as fit in a word of 64 bits, i.e., $w = \lfloor 64
/ b \rfloor$ codes of $b = \lceil \log_2 ( \sigma + 1 ) \rceil$ bits for the
$\sigma$ bytes of $T$ and the code 0 past its end (21 symbols of a text of 4
letters, 7 of a text of all the 256 bytes), where ParlayLib takes 12 bytes in
two words. This packing of the alphabet is also that of the distributed prefix
doubling and DCX of [Kurpicz, Mehnert, Sanders and Schimek
2024](Z-bibliography.md#ref-kurpicz2024) and [Haag, Kurpicz, Sanders and
Schimek 2025](Z-bibliography.md#ref-haag2025). Second, the sorts on all the
threads are the stable `integerSort()` of [§25.6](25-parallel.md#sec-25-6), on
the $w b$ bits of the first round and on the $\lceil \log_2 ( n + 1 ) \rceil$
bits of a rank afterwards, where ParlayLib sorts the pairs by comparisons.
Third, the segments of fewer than $\max\{ 2^{14} , n / ( 4 p ) \}$ suffixes
are sorted each on one thread (by insertion up to 16 suffixes, by
`std::sort` above), all of them in one parallel loop; only the larger ones are
sorted on all the threads. A scan on one thread finds the
ranks and the new segments of a small segment, and a scan by $\max$ and two
packs those of a large one ([Algorithm 25.26](25-parallel.md#alg-25-26)). We
take as ranks the first places of the segments in $\mathit{SA}$, which order
the suffixes as their prefixes do, and none of them is written before the sorts
of the round have read them.

```cpp
// declarations of <ADS/parallel/ParallelText.h>
template< class I = std::uint32_t , Executor E >
 requires( std::same_as< I , std::uint32_t > ||
           std::same_as< I , std::uint64_t > )
std::vector< I > suffixArray( E & ex , std::string_view T );
```

Below `suffixDoublingThreads` threads (a constant, 16, since 0.2.0), or
below $2^{15}$ symbols, the
function is the sequential `suffixArray< I >( T )` of
[§15.5.2](15-string.md#sec-15-5-2), for the reasons given at the end of this
section. Also, it takes indices of 32 bits up to $2^{32} - 2$ symbols, where
SA-IS on signed integers stops at $2^{31} - 2$.

<span id="alg-25-26"></span>**Algorithm 25.26.** The parallel suffix array by
the prefix doubling with discarding.

--8<-- "generated/ParallelText-suffixArray.pseudo.md"

<span id="lem-25-21"></span>**Lemma 25.21.** *Let the prefix $T_h( k )$ of
the suffix $k$ be its first $h$ symbols followed by the code 0 up to $h$
symbols. At the start of the round $h$ of [Algorithm
25.26](25-parallel.md#alg-25-26) (with $h = w$ at the first), (i)
$\mathit{SA}$ is sorted by $T_h$, (ii) $R[ k ]$ is the first place in
$\mathit{SA}$ of the suffixes $k'$ with $T_h( k' ) = T_h( k )$, and (iii) $S$
holds exactly the runs of at least two places of equal $T_h$. Hence the
algorithm returns the suffix array of $T$ after at most $\lceil \log_2 ( n / w
) \rceil + 1$ rounds, on every executor.*

*Proof.* After the line 3, (i) holds for $h = w$, since the key of $k$ is $T_w(
k )$ with the first symbol in the top bits and the codes keep the order of the
bytes; the line 4 gives (ii) and (iii). Let the claim hold at the round $h$.
Two suffixes $k , k'$ of a segment have $T_h( k ) = T_h( k' )$, and $T_{2 h}( k
) = T_h( k ) \, T_h( k + h )$ when $k + h < n$. If both $k + h$ and $k' + h$
are less than $n$, by (i) and (ii) $R[ k + h ] < R[ k' + h ]$ if and only if
$T_h( k + h ) < T_h( k' + h )$, and the ranks are equal if and only if these
prefixes are. If $k + h \ge n$, the suffix $k$ has at most $h$ symbols, and
since $T_h( k ) = T_h( k' )$ with no code 0 in $T_h( k' )$ (otherwise the two
would end at the same place and be equal), it is $k + h = n$ and $k$ is a
proper prefix of $k'$, hence smaller, as its key 0 makes it. Thus the sort of
the line 8 orders each segment by $T_{2 h}$, and the places outside the
segments, whose $T_h$ are distinct, are already in that order; the line 13 sets
the ranks of (ii) for $2 h$, after all the sorts of the round, and the line 14
the segments of (iii). Finally, the prefixes $T_h$ of all the suffixes differ
once $h \ge n$, which $h = 2^j w$ reaches for $j = \lceil \log_2 ( n / w )
\rceil$. Then $S$ is empty and $\mathit{SA}$ is the suffix array, which is
unique and therefore the same on all the executors. $\square$

Each round costs $O( n )$ work on the live segments plus their sorts, i.e., $O(
n \log n )$ in the worst case, and usually much less, since on most texts the
suffixes drop out early. The depth is that of $O( \log n )$ rounds of sorts and
scans. The memory peaks during the sort of the first round, with the pairs of
the keys and of the suffixes and the buffer of their sort; in the later rounds
it is that of $\mathit{SA}$, $R$, $K$ and the buffer. With indices of 32 and of
64 bits, besides the text, the bytes are

$$
M_1 = \begin{cases} 36 n \\ 40 n \end{cases} , \qquad M_{h > 1} =
\begin{cases} 24 n \\ 48 n \end{cases} , \qquad \text{against}
\qquad M_{\text{SA-IS}} = \begin{cases} 4 n \\ 8 n \end{cases} , \tag{25.11}
$$

Hence the doubling holds about 9 and 5 times the memory of SA-IS at its peak,
a price that limits the texts it can take on a machine.

**Where the time goes.** The bound on the work hides two costs that decide
whether the doubling gains from its threads. The first is a matter of memory
traffic. The first round sorts items of 16 bytes by keys of $w b$ bits, and
the radix sort moves each item once per byte in which the keys differ (up to
8 times on a text of 4 letters, whose codes of 3 bits fill 63 bits); after it,
each round reads at random the rank of each suffix still tied. SA-IS, instead,
reads and writes each entry of $\mathit{SA}$ in the two scans of its induction
and in a reduced problem of at most half the size. The doubling therefore does
several times the work of SA-IS, and needs about as many threads as it makes
passes to catch up with SA-IS on one thread. With
$W_{\text{SA-IS}}$ the work of SA-IS, $c \, W_{\text{SA-IS}}$ that of the
doubling and $Z$ the part of its time that does not shrink with $p$, the
speedup of the doubling on $p$ threads over SA-IS on one is about

$$
S( p ) \approx \frac{ W_{\text{SA-IS}} }{ Z + c \, W_{\text{SA-IS}} / p }
\le \min\Bigl\{ \frac{ p }{ c } , \frac{ W_{\text{SA-IS}} }{ Z } \Bigr\} ,
\tag{25.12}
$$

which exceeds 1 only from $p > c$, and only if $Z$ is well below
$W_{\text{SA-IS}}$. The second cost is this part $Z$. The arrays of $n$ items
that a round allocates (the words of the first round, the ranks, the keys, the
buffer of the radix sort, the starts of the runs), if zeroed on the calling
thread as a `std::vector` is, make a sweep over some 70 bytes per symbol and
take the faults of all their pages on one thread. This is of the order of the
first round on many threads, and it bounds the speedup by the law of Amdahl. In
`ParallelText.h` these arrays are therefore left uninitialized, and the threads
that first write them also fault their pages in (on a machine of two sockets,
the pages are then spread over the memory of both); only the suffix array
returned, a `std::vector` of $n$ indices, is still zeroed on the calling
thread, a sequential pass of $O( n )$ (4 or 8 bytes per symbol). Also, the
buckets of the
radix sort are sorted between the vector and the buffer it already has
([§25.6](25-parallel.md#sec-25-6)), with no separate buffer, and the segments
are found by a pack of the starts of the runs of at least two places, with no
array of all the runs. The rounds are few on most texts, since a round doubles
the prefixes compared and the suffixes still tied after $h$ symbols are those
that repeat for $h$ symbols. On a text with no long repeats one or two rounds
typically suffice, and the rounds past these sort only the segments of the
repeats.

**The choice by the threads.** On few threads the first cost decides, and the
sequential SA-IS is the faster of the two. The doubling is the choice only from
`suffixDoublingThreads` threads, a threshold that the benchmark `parallel` with
`-b sa` checks, since it runs the doubling in a separate row at each number of
threads. The constructions in parallel by induced sorting keep the order of the
scans and share each of their steps. libsais of Grebnov, on OpenMP, cuts a scan
into blocks of filled entries (the slots of a block are written before the scan
reaches them, hence no step of the block induces into it); each thread reads
the symbols of its part of a block and counts its buckets, the counts are
summed in the order of the threads, and the threads then write their entries in
parallel. The steps are thus shared at the price of two barriers per block and
of a part of the work that stays sequential. The parallel SA-IS of [Lao, Nong,
Chan and Xie 2018](Z-bibliography.md#ref-lao2018) and the parallel DivSufSort
of [Labeit, Shun and Blelloch 2017](Z-bibliography.md#ref-labeit2017) share the
work in the same way, the latter by sorting the sample of the B$^*$-suffixes in
parallel and inducing the rest. Their speedup is bounded by the induction,
which remains a scan in a fixed order, while the doubling has no sequential
scan (but for the $O( n )$ initialization of the array that it returns) and
keeps its speedup as the threads grow; this is why the two are chosen
by the number of threads. [Kärkkäinen, Kempa and Puglisi
2015](Z-bibliography.md#ref-karkkainen2015) split the text into blocks sorted
independently and merged, which perhaps suits the external memory more than a
machine whose memory holds the text; the comparison of [Bahne et al.
2019](Z-bibliography.md#ref-bahne2019) runs the sequential and parallel
constructions on the same texts.

**The benchmarks.** The case `bfs` of the benchmark `parallel` runs the visit
on graphs at random and of Kronecker, against the visit of Ligra in ParlayLib.
The case `suffix array` runs the construction on a text of DNA and on one of
words, against the suffix array of ParlayLib and libsais on OpenMP. Both run
from 1 to all the threads of the machine, and also on one thread by the
sequential function ([§B.7](B-benchmarks.md#sec-B-7)); their ratios go in
[Table 25.5](25-parallel.md#tab-25-5), empty until the campaign. By (25.12) we
expect the suffix array of ADS to follow SA-IS up to `suffixDoublingThreads`
threads and to gain on it beyond, and libsais to stay ahead of both on few
threads.

<span id="tab-25-5"></span>**Table 25.5.** The time of each competitor
divided by that of ADS on its pool (above 1 when ADS is faster) in the cases
`bfs` and `suffix array` of `parallel`, at the largest number of threads and
the largest size of the campaign, as `bench/plots.py` writes it; a dash marks
a competitor that the case does not run.

| Case | ParlayLib | libsais |
|---|---|---|
| `bfs` uniform | | — |
| `bfs` Kronecker | | — |
| `suffix array` DNA | | |
| `suffix array` words | | |

## 25.10 Deterministic reservations {#sec-25-10}

A greedy algorithm scans its items in a fixed order and decides each of them on
the state that the earlier ones left; e.g., the algorithm of Kruskal keeps an
edge if no earlier edge joined its ends. The *deterministic reservations* of
[Blelloch, Fineman, Gibbons and Shun 2012](Z-bibliography.md#ref-blelloch2012a)
(`speculativeFor()` of `SpeculativeFor.h`) run such a loop of iterations $s ,
s + 1 , \ldots , e - 1$ on the threads of an executor. Each iteration $i$ is
split into two steps of an object `step`. Here the step $\mathrm{reserve}( i )$
reads the state, and either finds that $i$ has no work (it returns false, and
$i$ is done) or writes $i$ into a `Reservation` of each place that it would
change, by a priority write that keeps the least index there (`reserve( i )`, a
compare-and-swap; `check( i )` returns whether $i$ holds the place,
`reserved()` whether some iteration does, `reset()` frees it, and `checkReset(
i )` frees it only if $i$ holds it). Next, the step $\mathrm{commit}( i )$
changes the state and returns true if $i$ holds all its reservations, or
returns false to be tried in the next round; the holder of a reservation frees
it, and at the end of a round all of them are free. A round runs in parallel
the reserves of a prefix of $r$ iterations not yet done, then their commits. It
keeps the failed ones, in their order and by a parallel pack, at the head of
the next prefix ([Algorithm 25.27](25-parallel.md#alg-25-27)).

The loop, the concept of its step, the reservation of a place and the
counts of a run are declared as

```cpp
// declarations of <ADS/parallel/SpeculativeFor.h>
template< class S >
concept SpeculativeStep = requires( S & s , std::size_t i )
{
 { s.reserve( i ) } -> std::convertible_to< bool >;
 { s.commit( i ) } -> std::convertible_to< bool >;
 };

class Reservation
{
 public:
 static constexpr std::size_t NONE = std::numeric_limits< std::size_t >::max();
 void reserve( std::size_t i ) noexcept;
 bool check( std::size_t i ) const noexcept;
 bool reserved( void ) const noexcept;
 void reset( void ) noexcept;
 bool checkReset( std::size_t i ) noexcept;
 };

struct SpeculativeCounts
{
 long long rounds = 0;
 long long tried = 0;
 };

template< Executor E , SpeculativeStep S >
void speculativeFor( E & ex , S & step , std::size_t s , std::size_t e ,
                     std::size_t g = 50 , SpeculativeCounts * c = nullptr );
```

<span id="alg-25-27"></span>**Algorithm 25.27.** The deterministic
reservations ([Blelloch, Fineman, Gibbons and Shun
2012](Z-bibliography.md#ref-blelloch2012a)); $r_{\mathrm{max}} = \lfloor (
e - s ) / g \rfloor + 1$ for the grain $g$, 50 by default.

--8<-- "generated/SpeculativeFor-speculativeFor.pseudo.md"

<span id="lem-25-22"></span>**Lemma 25.22.** *Assume that (i) each
$\mathrm{reserve}( i )$ reserves every place that $\mathrm{commit}( i )$
may change, but for the places that no other iteration changes or
reserves; (ii) for each place
$p$ that $i$ reads and each other iteration $j$ that may change $p$, either
$i$ reserves $p$, or $j < i$; (iii) $\mathrm{commit}( i )$ changes the
state and returns true if $i$ holds all its reservations and every
iteration $j < i$ of the second case of (ii) was done before the round of
$i$, and otherwise it changes nothing and returns false. Then the least
iteration of each round commits, and the state at the end is the one of
the sequential loop, whatever the executor and the number of its
threads.*

*Proof.* A round takes the iterations not yet done in their order, the failed
ones first; hence every iteration before the least one of a round is done
before it, and an iteration $j > i$ is in a round only if $i$ is done or in the
same round. In particular, the least iteration of a round wins all its priority
writes, and therefore holds all its reservations; by (iii) it commits, and each
round makes progress. Now let $i$ commit in its round, and let $p$ be a place
that $i$ reads or changes and $j \ne i$ an iteration that may change $p$. If
$i$ reserves $p$, then $j$ reserves $p$ too whenever it is in a round, by (i);
an iteration $j < i$ in the round of $i$ would then hold $p$ in place of $i$,
and hence all the $j < i$ that may change $p$ are done before the round of $i$,
while a $j > i$ in a round with $i$ (this round or an earlier one) never holds
$p$ and changes nothing. If instead $i$ does not reserve $p$, then $i$ does not
change $p$ (by (i), since $j$ changes it), and hence $i$ reads it; by (ii) $j <
i$, and by (iii) $j$ was done before the round of $i$. In both cases, when $i$
reads $p$ (in its reserve or in its commit), $p$ holds the value that the
iterations before $i$ left and no later one has touched, i.e., the value of the
sequential loop before $i$; hence the commit of $i$ writes what the sequential
loop would write. Finally, the outcome of each step depends only on the state
and on the least index written in each reservation, not on the timing of the
threads; by induction on the rounds, the failures, the rounds and the sizes $r$
of their prefixes are deterministic too. $\square$

The maximal matching of [§25.11](25-parallel.md#sec-25-11) meets the
hypotheses with the first case of (ii) (an edge reserves the two ends that
it reads and changes), and the maximal independent set with the second (a
node reads only the states of its neighbors of earlier places, and waits
while one is undecided); the forests of Kruskal need a lemma of their own
([Lemma 25.23](25-parallel.md#lem-25-23)).

As to its size, a prefix starts with $r = r_{\mathrm{max}}$. It halves when
more than a fifth of a round fails, but not below $r_{\mathrm{max}} / 64 + 1$
nor below the failed iterations, and it doubles, up to $r_{\mathrm{max}}$,
when less than a tenth does; a round of fewer than 256 iterations runs on the
calling thread. Formally, the loop takes `step` as a model of the concept
`SpeculativeStep` (the two members `reserve( i )` and `commit( i )`, each
returning a value convertible to `bool`), and, given a pointer to a
`SpeculativeCounts`, it adds there its rounds and the iterations tried, the
failed ones counted again. With $W$ the work of the sequential loop and $R$
that of the iterations tried again, the work is $O( W + R )$, and the depth is
that of the rounds. A round of $r$ iterations has depth $O( r / 4096 + 2^{11}
)$ times that of a reserve or a commit, since its two loops and the pack of the
failures cut the iterations into at most 4096 blocks of at least 256 and 2048
iterations, respectively ([§25.6](25-parallel.md#sec-25-6)); the three
vectors of $r_{\mathrm{max}}$ items of the rounds are also initialized once,
in $O( r_{\mathrm{max}} )$ time on the calling thread.
A violated precondition (a round in which the least iteration fails) would
make the loop run forever; the loop checks it by `ADS_PRE`, which throws
`ADS::contract_violation` when the contracts are checked (from the level 1),
and otherwise returns with the iterations of that round left undone. [Table
25.6](25-parallel.md#tab-25-6) follows the rounds of the maximal matching of
[§25.11](25-parallel.md#sec-25-11) on a small path.

<span id="tab-25-6"></span>**Table 25.6.** The greedy maximal matching of a
path on the nodes $0 , \ldots , 6$, whose edges $e_j = [ j , j + 1 ]$ are
taken in the order $\pi = ( e_3 , e_0 , e_5 , e_1 , e_4 , e_2 )$, with a
round of all six iterations ($r = 6$); $R[ v ]$ is the reservation of the
node $v$ after the reserves of the round.

| Round | Iteration | Reserves | Holds | Outcome |
|---|---|---|---|---|
| 1 | 0: $e_3$ | $R[ 3 ] , R[ 4 ]$ | both | matched |
| 1 | 1: $e_0$ | $R[ 0 ] , R[ 1 ]$ | both | matched |
| 1 | 2: $e_5$ | $R[ 5 ] , R[ 6 ]$ | both | matched |
| 1 | 3: $e_1$ | $R[ 1 ] , R[ 2 ]$ | $R[ 2 ]$ only | tried again |
| 1 | 4: $e_4$ | $R[ 4 ] , R[ 5 ]$ | none | tried again |
| 1 | 5: $e_2$ | $R[ 2 ] , R[ 3 ]$ | none | tried again |
| 2 | 3: $e_1$ | none, 1 matched | | done |
| 2 | 4: $e_4$ | none, 4 matched | | done |
| 2 | 5: $e_2$ | none, 3 matched | | done |

We obtain $\{ e_3 , e_0 , e_5 \}$, the result of the sequential greedy
algorithm on $\pi$. In the order $e_0 , e_1 , \ldots , e_5$, instead, each
iteration of a round but the least would lose a node to its predecessor, and
the rounds would be as many as the edges taken. In that order the iterations
that wait for each other would form a chain as long as the path; for this
reason the algorithms of the next section are run on a random order.

## 25.11 Greedy algorithms on graphs {#sec-25-11}

`ParallelGreedy.h` builds on the reservations the greedy algorithms of
[Table 25.7](25-parallel.md#tab-25-7), each with the result of its
sequential version on the same order of the edges or of the nodes. On one
thread, or on fewer than 4096 items, the sequential algorithm runs instead.
`randomOrder( n , seed )` gives a random permutation, the same on all
machines (the shuffle of Fisher and Yates on a SplitMix64 generator), on
which the chains of [§25.10](25-parallel.md#sec-25-10) are short.

<span id="tab-25-7"></span>**Table 25.7.** The greedy algorithms of
`ParallelGreedy.h`, on $n$ nodes and $m$ edges.

| Function | Order | Work |
|---|---|---|
| `parallelKruskal()` | $( w( e ) , e )$, by the parallel sort | $O( m \log m )$ |
| `filterKruskal()` | as above, sorting only the edges not filtered | $O( m + n \log n \log( m / n ) )$ expected on random weights |
| `spanningForest()` | the order of the edges | $O( m \, \alpha( m , n ) )$ plus the retries |
| `maximalIndependentSet()` | a permutation $\pi$ of the nodes | $O( n + m )$ expected on a random $\pi$ |
| `maximalMatching()` | a permutation $\pi$ of the edges | $O( n + m )$ expected on a random $\pi$ |

**The forests.** In `parallelKruskal()` the edge $e_i = [ u , v ]$ of place
$i$ in the order reserves the roots $r_u$ and $r_v$ of its ends in a
union-find if they differ, and its commit hangs under the other root a root
that it holds ([Algorithm 25.28](25-parallel.md#alg-25-28)).

The algorithms of `ParallelGreedy.h` are declared as

```cpp
// declarations of <ADS/parallel/ParallelGreedy.h>
std::vector< int > randomOrder( int n , unsigned long long seed );
template< Executor E , class W >
std::vector< int >
parallelKruskal( E & ex , int n , const std::vector< WeightedEdge< W > > & A );
template< Executor E , class W >
std::vector< int > filterKruskal( E & ex , int n ,
                                  const std::vector< WeightedEdge< W > > & A );
template< Executor E >
std::vector< int >
spanningForest( E & ex , int n ,
                const std::vector< std::pair< int , int > > & A );
template< Executor E , class W , ArcLayout AL >
std::vector< int >
maximalIndependentSet( E & ex , const StaticGraph< W , AL > & g ,
                       const std::vector< int > & pi );
template< Executor E >
std::vector< int >
maximalMatching( E & ex , int n ,
                 const std::vector< std::pair< int , int > > & A ,
                 const std::vector< int > & pi );
```

<span id="alg-25-28"></span>**Algorithm 25.28.** The two steps of an edge in
`parallelKruskal()` ([Montresor 2025,
§14.3](Z-bibliography.md#ref-montresor2025), on the reservations of
[Blelloch, Fineman, Gibbons and Shun
2012](Z-bibliography.md#ref-blelloch2012a)).

--8<-- "generated/ParallelGreedy-reserve.pseudo.md"

The commit of [Algorithm 25.28](25-parallel.md#alg-25-28) needs one of the
two reservations, not both, and therefore does not meet the hypothesis of
[Lemma 25.22](25-parallel.md#lem-25-22) literally; the following lemma gives
what replaces it.

<span id="lem-25-23"></span>**Lemma 25.23.** *In each round of
`parallelKruskal()` the links form no cycle, and the edges taken are those
of the sequential algorithm of Kruskal on the same order.*

*Proof.* A commit changes only the parent of a root that its iteration
holds, and a root is held by at most one iteration, the least that reserved
it. Suppose that the links of a round close a cycle of roots $x_1 \to x_2
\to \cdots \to x_t \to x_1$, the link of $x_j$ made by the iteration $i_j$
that holds $x_j$ and reserved $x_{j+1}$. Now, the root $x_{j+1}$ is held by
$i_{j+1}$, which won the priority write against $i_j$; hence, $i_{j+1} <
i_j$ for all $j$ cyclically, a contradiction. As to the second statement,
we argue by induction on the rounds, the forest before a round being that
of the sequential algorithm before the least iteration of the round. Let
$i$ commit holding, say, $r_u$ (the case of $r_v$ is symmetric). No
iteration $j < i$ of the round reserved $r_u$, since it would hold it in
place of $i$; hence no such $j$, whether it commits in this round or
later, links the tree of $r_u$, and in the sequential algorithm the tree of
$r_u$ before $i$ is the one at the start of the round, distinct from that
of $r_v$. Thus the sequential algorithm takes $e_i$, and links the two
trees as the commit does. Conversely, the link of $i$ changes neither the
decision of a $j < i$ that fails in this round, since the two roots of $j$
differ from $r_u$ and the link only adds the tree of $r_u$ to that of $r_v$,
nor that of an iteration after $i$, which the sequential algorithm decides
after $i$ as well. An iteration that finds $r_u = r_v$ is refused by the
sequential algorithm too, since the trees only merge. $\square$

The union-find of the forests links two roots by a random order of the nodes,
the one of lower priority under the other, the priorities a hash of the node
and of a seed ([Goel et al. 2014](Z-bibliography.md#ref-goel2014), since
0.2.0); a commit that reserved one of its roots only links that root under
the other, as the proof above requires. Its `find()` halves the paths by
writing a node to its grandparent, which with the randomized linking keeps
the $O( m \, \alpha( m , n ) )$ expected of
[Table 25.7](25-parallel.md#tab-25-7) on one thread, where linking with no
rank costs $\Theta( m \log_{1 + m / n} n )$ in the worst case ([Tarjan and
van Leeuwen 1984](Z-bibliography.md#ref-tarjan1984)). Its finds run only in
the reserves, while no link happens; a concurrent `find()` thus reads either
value of a halved parent, and reaches the same root. `spanningForest()` runs
the same steps on the edges in their given order, with no sort.
`filterKruskal()` ([Osipov, Sanders and Singler
2009](Z-bibliography.md#ref-osipov2009)) splits the edges by a pivot $p$,
the median of 1023 evenly spaced edges, into the light ones $e < p$ and the
heavy ones. It solves the light ones first, and then drops by a parallel
filter the heavy edges whose ends the forest already joins, before their
recursion ([Algorithm 25.29](25-parallel.md#alg-25-29)). A heavy edge
dropped would be refused by Kruskal too, since the light edges come first in
the order and the forest only grows. Hence the forest is the same, and
the edges dropped are never sorted.

<span id="alg-25-29"></span>**Algorithm 25.29.** Filter-Kruskal ([Osipov,
Sanders and Singler 2009](Z-bibliography.md#ref-osipov2009)) and the
spanning forest in the order of the edges.

--8<-- "generated/ParallelGreedy-filterKruskal.pseudo.md"

--8<-- "generated/ParallelGreedy-spanningForest.pseudo.md"

**Independent sets and matchings.** In `maximalIndependentSet()` the reserve
of the node $v = \pi[ i ]$ looks at its neighbors of earlier places: one in
the set leaves $v$ out, and one undecided makes $v$ wait. A node never waits
for a later one, and therefore no reservation is needed; the commit only
publishes the state computed by the reserve. In `maximalMatching()` an edge
reserves its two ends if both are free, and is matched if it holds both
([Algorithm 25.30](25-parallel.md#alg-25-30)). On a random order, the
iterations that wait for each other form chains of length $O( \log n )$ with
high probability ([Blelloch, Fineman and Shun
2012](Z-bibliography.md#ref-blelloch2012b) gave $O( \log^2 n )$, and
[Fischer and Noever 2018](Z-bibliography.md#ref-fischer2018) the tight
bound). Hence, few iterations fail, and the rounds are few.

<span id="alg-25-30"></span>**Algorithm 25.30.** The two steps of a node of
the maximal independent set and of an edge of the maximal matching
([Blelloch, Fineman and Shun 2012](Z-bibliography.md#ref-blelloch2012b)).

--8<-- "generated/ParallelGreedy-reserve-2.pseudo.md"

--8<-- "generated/ParallelGreedy-reserve-3.pseudo.md"

## 25.12 Shortest paths by steps {#sec-25-12}

The shortest paths from $s$ with costs that are not negative are the least
solution of

$$
d( s ) = 0 , \qquad d( u ) = \min\bigl\{ d( u ) , \min_{( v , u ) \in E}
d( v ) \oplus w( v , u ) \bigr\} , \tag{25.13}
$$

where $\oplus$ is the sum of the computer, i.e., the sum for the integers and
the sum rounded for the floating point numbers. In both cases it is monotone,
$a \le b \Rightarrow a \oplus w \le b \oplus w$, and non-decreasing, $a \oplus
w \ge a$ for $w \ge 0$. In `ParallelShortestPaths.h`, the stepping algorithms
relax in parallel the *active* nodes whose distance is below a threshold, and
lower the distance of a head by an atomic minimum, `writeMin( x , v )`, which
reads $x$ and, while $v$ is smaller than the value $x'$ last read, tries
$\mathrm{CAS}( x , x' , v )$; it answers whether it lowered $x$, and a failed
compare-and-swap reads the new $x'$.

<span id="lem-25-24"></span>**Lemma 25.24.** *Start from $d( s ) = 0$ and
$d( v ) = \infty$ elsewhere, with $s$ active, and repeat, in any order and
with any number of threads, steps that take some active nodes, make them not
active, and relax their arcs, each relaxation atomic and making its head
active if it lowers its distance. When no node is active, $d$ is the least
solution of (25.13), i.e., the distances of the algorithm of Dijkstra.*

*Proof.* At any moment $d( u )$ is the value of a path from $s$, summed by
$\oplus$ from $s$, and therefore at least the least solution, which is the
least such value. When no node is active, each arc was relaxed after the last
decrease of its tail, which by the monotonicity left $d( u ) \le d( v ) \oplus
w( v , u )$ on it. Thus, $d$ solves (25.13), and it is the least solution.
Finally, the algorithm of Dijkstra computes the same solution, since by the two
properties of $\oplus$ its order of extraction never lowers the distance of a
node already extracted. $\square$

A node made active while it is being relaxed must be relaxed again. Where a
flag records whether a node is active, the flag is cleared before the distance
is read, and a relaxation that lowers the distance reads the flag after it;
both accesses are sequentially consistent, and therefore one of the two sees
the other. Stepping algorithms differ in the nodes that a step takes. For
instance, the algorithm of Dijkstra takes one, the least, and relaxes each arc
once; that of Bellman, Ford and Moore by rounds takes all the active nodes, and
relaxes an arc as many times as its tail improves.

**The $\Delta$-stepping.** `deltaStepping( ex , g , s , delta )` takes the
active nodes in the bucket $\lfloor d / \Delta \rfloor$ of the least active
distance, again and again while the bucket is not empty ([Meyer and Sanders
2003](Z-bibliography.md#ref-meyer2003)). A node of a later bucket has a
distance at least the end of the bucket and, the costs being not negative,
it lowers no distance within the bucket. Hence, the nodes of the bucket are
at their final distances when it is empty, and the extra work is that of the
nodes relaxed before they reached them. For costs independent and uniform in
$[ 0 , 1 ]$ and $\Delta$ of the order of the inverse of the largest degree
$d$, Meyer and Sanders bound the expected work by $O( n + m + d L )$ and the
depth by $O( d L \log n + \log^2 n )$, $L$ the largest distance. With
$\Delta$ at the least cost one has the algorithm of Dijkstra by buckets,
with the least work and the most steps.

The two stepping algorithms are declared as below, and both return a vector
of `g.bound()` places, indexed by the names of the nodes: on a graph whose
nodes were deleted the names run up to `bound()`, beyond `n()`, and a name left
unused holds `infinity()`, as a node not reached does.

```cpp
// declarations of <ADS/parallel/ParallelShortestPaths.h>
template< Executor E , Graph G >
std::vector< typename G::Weight > deltaStepping( E & ex , const G & g , int s ,
                                                 typename G::Weight delta );
template< Executor E , Graph G >
std::vector< typename G::Weight >
rhoStepping( E & ex , const G & g , int s ,
             std::size_t rho = std::size_t( 1 ) << 20 );
```

<span id="alg-25-31"></span>**Algorithm 25.31.** The $\Delta$-stepping
([Meyer and Sanders 2003](Z-bibliography.md#ref-meyer2003)) on the buckets
of each thread of the GAP benchmark suite ([Beamer, Asanović and Patterson
2015](Z-bibliography.md#ref-beamer2015)).

--8<-- "generated/ParallelShortestPaths-deltaStepping.pseudo.md"

We take the steps of the GAP benchmark suite. A thread appends the nodes that
it improves to private buckets, with no flag. A node is thus in a bucket once
per improvement, and it is skipped when its bucket comes if its distance has
meanwhile fallen below the bucket (it was then relaxed in an earlier bucket at
its last distance, which suffices by [Lemma 25.24](25-parallel.md#lem-25-24)).
A step relaxes the frontier of the bucket $c$, the threads claiming 64 nodes at
a time. Then each thread relaxes its bucket $c$ while it holds fewer than 1000
nodes (the fusion of the buckets of [Zhang et al.
2020](Z-bibliography.md#ref-zhang2020)). After that, the threads meet at a
barrier, vote the next bucket, copy their parts of it into the frontier at the
places that the counts of the others give them, and meet at a second barrier.
Two barriers per step keep cheap the steps of a graph of large diameter, where
most steps hold a few hundred nodes. As to the memory, the buckets of a thread
are a window of 1024 buckets from a base, plus an overflow past it. When the
least bucket voted is past the window, the threads spread the overflow over the
next window (the open buckets of Julienne, [Dhulipala, Blelloch and Shun
2017](Z-bibliography.md#ref-dhulipala2017)), and the memory does not grow with
$L / \Delta$. The price is in time: each opening of a window reads again the
whole overflow of each thread, and this adds $O( w N )$ work to the bound of
Meyer and Sanders above, for the $w \le \lceil L / ( 1024 \Delta ) \rceil + 1$
windows opened and the $N$ entries that the overflow holds at most (e.g., about
$n^2 / 2048$ reads on a star of $n$ leaves with costs uniform in $[ 0 , 1 ]$
and $\Delta = 1 / n$); that bound thus holds here only when the distances span
few windows. With $\Delta$ above the least costs a node may improve many times
within its bucket, and be put back into it each time. From the step where the
entries put back into the bucket of the step are more than a quarter of those
relaxed, each node keeps the distance at which it was last relaxed, and an
entry that finds its node at that distance relaxes no arc. This is safe
whatever the threads, since the arcs of a node at a distance are relaxed by the
thread that stored it, before the barrier that ends the step. It costs,
however, a read and a write per entry; for this reason it starts only when the
entries put back show that it pays.

In the code, the threads of the $\Delta$-stepping are those of the calls of one
`bulk()` of the executor, which run the whole computation and meet at a barrier
that a call may join late: a thread that joins is counted at the next release,
so that the barrier waits only for threads already in it ([Algorithm
25.32](25-parallel.md#alg-25-32)). A thread that waits spins for 1024 pauses
and then sleeps on the word of the generation, which the release wakes;
spinning alone, an executor with more threads than the free cores of a loaded
machine (e.g., a runtime that takes all the cores of the machine) passes each
of the two barriers of a step only when every thread has had its turn, and the
tests of the stepping, on a machine loaded by other jobs, did not end within
the hour that ctest grants them.

<span id="alg-25-32"></span>**Algorithm 25.32.** The barrier of the
$\Delta$-stepping, which a thread joins when the executor starts its call;
$c$ is the number of the threads counted, $a$ that of those arrived, $q$
that of those that joined since the last release, and $\gamma$ the
generation.

--8<-- "generated/ParallelShortestPaths-join.pseudo.md"

<span id="lem-25-25"></span>**Lemma 25.25.** *The $\Delta$-stepping ends on
any executor, also on one that runs the calls of its `bulk()` one after the
other on one thread.*

*Proof.* By [Algorithm 25.32](25-parallel.md#alg-25-32), the first call that
joins starts the computation at once, counted alone. A later call is counted at
the first release after its join, by the last thread that arrives, and waits
until then. A barrier therefore waits only for calls that are running and
counted, and these reach it, since between two barriers a thread waits for no
other thread. Finally, the calls that join after the end find the computation
over and return; in particular, on an executor that runs the calls in order,
the first call does all the work. $\square$

**The $\rho$-stepping.** `rhoStepping( ex , g , s , rho )` ([Dong, Gu, Sun and
Zhang 2021](Z-bibliography.md#ref-dong2021)) takes the $\rho$ active nodes of
least distance, or all of them when they are no more than $\rho$, the threshold
being estimated on a sample of 1024 of them ([Algorithm
25.33](25-parallel.md#alg-25-33)). In this way the steps have frontiers of
about the same size whatever the scale of the costs. A node is active when its
distance fell since its arcs were last relaxed, and it is made active once, by
a flag. Then the prefix sums of the degrees cut the arcs of a step into blocks
of equal numbers of arcs. Furthermore, the nodes that a block makes active
within the threshold are relaxed by the same block at once, up to 1024 of them,
as in the fusion of [Zhang et al. 2020](Z-bibliography.md#ref-zhang2020), which
saves the steps of the chains of light arcs. On a graph whose frontier stays
below $\rho$ (e.g., a grid or a road network) the algorithm is that of Bellman,
Ford and Moore by rounds, and a smaller $\rho$ is needed there. Each step
gathers its $a$ active nodes into those extracted and the others by up to 4096
blocks of at least 8192 nodes, in depth $O( a / 4096 + 2^{13} )$, and then
concatenates the lists of the blocks by `flatten()`, which initializes the two
vectors gathered on the calling thread, in $O( a )$ time; therefore the steps
should rather be few.

<span id="alg-25-33"></span>**Algorithm 25.33.** The $\rho$-stepping ([Dong,
Gu, Sun and Zhang 2021](Z-bibliography.md#ref-dong2021)).

--8<-- "generated/ParallelShortestPaths-rhoStepping.pseudo.md"

By [Lemma 25.24](25-parallel.md#lem-25-24), the distances of both algorithms
depend neither on the executor nor on the order of the relaxations, and they
are those of the algorithm of Dijkstra value for value, also on floating
point costs. They are sums in the type of the costs, not checked for
overflow, and `infinity()` marks the nodes not reached. A node is relaxed
once by Dijkstra, and here as many times as its distance falls after it was
relaxed; a smaller $\Delta$ or $\rho$ makes this rarer, at the price of more
steps.

## 25.13 Channels between workers {#sec-25-13}

The workers of `run()` ([§25.5](25-parallel.md#sec-25-5)) talk through
*channels*. Each of $p$ workers has an *inbox*, into which the others push
batches of messages and which only its owner drains. We require that the
messages of a sender to a receiver come out in the order in which they were
pushed, while those of different senders interleave in any order. A batch of
$k$ messages is pushed by one operation, and therefore the cost of the
synchronization (an atomic operation, a lock, a line of the cache that moves
between two cores) is paid once per batch. All the families of `Channels.h`
share one interface, the concept `ChannelFamily`. `tryPush( from , to , m )`
pushes the messages of the span $m$ and returns how many it pushed (all of
them, but in a bounded family); `drain( me , f )` calls $f$ on the messages of
the inbox of `me`, moved, and returns how many; and `port( i )` binds both to
the worker $i$, as a `ChannelPort` whose `tryPush( to , m )` and `drain( f )`
pass $i$ by themselves and whose `index()` gives it back. [Table
25.8](25-parallel.md#tab-25-8) compares the four families.

<span id="tab-25-8"></span>**Table 25.8.** The families of channels: the
cost of a push of a batch of $k$ messages and of a drain of $k$ messages,
whether a push may refuse messages, and the memory for $p$ workers.

| Family | Push | Drain | Bounded | Memory |
|---|---|---|---|---|
| `LockedChannels` | a lock, $k$ copies amortized (a growth of the vector copies its backlog), a store of the size | a load of the size; if not 0, a lock and a swap of two vectors, then $k$ calls | no | the messages |
| `InboxChannels` | a vector of $k$ copies, one place of the lane of the thread, one store of its count | the lanes of the senders in turn, a load of the count each, $k$ calls | no | the messages, a vector per batch, a lane per pair of a sending thread and an inbox that communicated |
| `LaneChannels` | $k$ stores with release, no read-modify-write | the $p$ lanes in turn, a read of the count per block, $k$ calls | no | $p^2$ lanes of blocks |
| `MeshChannels` | $k$ copies, one store of a tail, a fence and at most one read-modify-write on the doorbell | the $\lceil p / 64 \rceil$ words of the doorbell, then the queues of the senders that rang it, a load of a tail and a store of a head each, $k$ calls (with `NoDoorbell`, the $p$ queues) | yes, $c$ per pair | a pointer per pair, $c$ places per pair that communicated, $\lceil p / 64 \rceil$ words per worker |

The concept and the members that the four families share, here those of
`MeshChannels`, are

```cpp
// declarations of <ADS/parallel/Channels.h>
template< class C >
concept ChannelFamily = requires( C & c , const C & k , std::size_t i ,
                                  std::span< const typename C::Message > m ,
                                  void ( &f )( typename C::Message && ) )
{
 { k.size() } -> std::convertible_to< std::size_t >;
 { c.tryPush( i , i , m ) } -> std::convertible_to< std::size_t >;
 { c.drain( i , f ) } -> std::convertible_to< std::size_t >;
 };

struct Doorbell;
struct NoDoorbell;
struct FixedRing;
struct SegmentedRing;

template< class Msg , class Bell = Doorbell , class Ring = FixedRing >
class MeshChannels
{
 public:
 using Message = Msg;
 static constexpr bool bounded = true;
 explicit MeshChannels( std::size_t p , std::size_t c = 1024 );
 std::size_t size( void ) const;
 std::size_t tryPush( std::size_t from , std::size_t to ,
                      std::span< const Msg > m );
 template< class F >
 std::size_t drain( std::size_t me , F && f );
 ChannelPort< MeshChannels > port( std::size_t i );
 std::size_t queues( void ) const;
 };
```

The other families, `LockedChannels< Msg , Lock = std::mutex >`,
`InboxChannels< Msg >` and `LaneChannels< Msg , B = 256 >`, have
`bounded` false and a constructor of $p$ only, and `ChannelPort` binds a
family to the worker $i$, with `tryPush( to , m )`, `drain( f )` and
`index()`. Finally, `DefaultChannels< Msg , E >` is the family that
`ChannelsOf< E >` chooses for the executor `E`, `MeshChannels` unless an
executor specializes it.

<span id="alg-25-34"></span>**Algorithm 25.34.** The push and the drain of
the four families: under a lock, on an inbox of lanes per thread, on lanes
per sender, and on the mesh.

--8<-- "generated/Channels-LockedChannels-tryPush.pseudo.md"

--8<-- "generated/Channels-LockedChannels-drain.pseudo.md"

--8<-- "generated/Channels-InboxChannels-tryPush.pseudo.md"

--8<-- "generated/Channels-InboxChannels-drain.pseudo.md"

--8<-- "generated/Channels-LaneChannels-tryPush.pseudo.md"

--8<-- "generated/Channels-LaneChannels-drain.pseudo.md"

--8<-- "generated/Channels-MeshChannels-tryPush.pseudo.md"

--8<-- "generated/Channels-MeshChannels-drain.pseudo.md"

--8<-- "generated/Channels-MeshChannels-drain-2.pseudo.md"

<span id="lem-25-26"></span>**Lemma 25.26.** *Let a family of channels be
used under the contracts of `Channels.h`, i.e., only the worker `from` pushes
as `from` and only the worker `me` drains the inbox of `me`, and let $f$ not
throw. Then (i) `tryPush( from , to , m )` pushes a prefix of $m$, the whole
of it unless the family is bounded, and returns its length; (ii) each message
pushed is passed to $f$ by exactly one call of `drain( to , f )`, moved, and
a drain returns the number of its calls of $f$; (iii) the messages of one
sender to one receiver reach $f$ in the order in which they were pushed.*

*Proof.* In `LockedChannels` a push appends the batch to the vector of the
inbox under its lock, and a drain swaps that vector with an empty one under the
same lock; the lock orders the two, and hence each message is either in the
vector swapped out, once, or left for a later drain, and the appends of one
sender are in the order of its pushes. In `InboxChannels` a batch is one
message of the lane of the sending thread in the `MPSCInbox` of the receiver,
which the take returns once and in the order of sending ([Lemma
24.3](24-concurrent.md#lem-24-3)), and a drain calls $f$ on the batches of each
sender in that order and on the messages of a batch in their order. In
`LaneChannels` the sender pushes into its own lane of the `MPSCQueue` of the
receiver, a queue of one producer and one consumer
([§24.3](24-concurrent.md#sec-24-3)), and in `MeshChannels` into the
`SPSCQueue` of the pair, by `pushMany()`, which writes the first $\min\{ | m |
, \text{room} \}$ messages and publishes them by one store of the tail; in
both, [Lemma 24.1](24-concurrent.md#lem-24-1) gives each message to the
consumer once, whole and in the order of the pushes. The drain of
`LaneChannels` pops until the queue is empty, and that of `MeshChannels`
consumes what each of the $p$ queues of its worker holds when it reads its
tail. $\square$

The lemma does not say when a message pushed is seen by a drain that runs at
the same time: a drain may return before it, and the next drain gets it.
Since 0.2.0 the four families keep (ii) and (iii) also when $f$ throws
([§24.2](24-concurrent.md#sec-24-2-exceptions)): the message handed to the
call that throws counts as drained, as do those before it, and the others
are handed by the next drain, in their order; a push whose copy of a message
throws pushes none of the batch. `LaneChannels` no longer requires a default
constructor of the messages, since it pushes the batch by
`MPSCQueue::Producer::pushMany()` and drains by `MPSCQueue::consume()`.

Of the four, the inboxes under a lock are the baseline that any executor can
build with its `lock_type`, and the only family whose memory does not depend on
the pairs of workers; a sender meets the owner on the lock, and the senders
meet each other there. Its drain takes the lock only when the size published
with release is not 0, and swaps the vector with an empty one, and therefore
the messages are handled outside the lock. Instead, `InboxChannels` (an
`MPSCInbox`, [§24.4](24-concurrent.md#sec-24-4)) makes the push of a batch
wait-free in the common case, one store of a count whatever $k$ in the lane
that the inbox keeps for the sending thread, at the price of a vector per
batch, and its drain reads the count of each lane that ever sent to it. A lane
and its first block are made only at the first push of a thread into an inbox,
and `lanes( me )` (since 0.2.0) counts those of the inbox of `me`. Hence, if
$\ell$ pairs of a sending thread and an inbox have communicated, the channels
take $2^{11} p + \ell ( 512 + 16 + 64 s )$ bytes on a machine of 64 bits,
besides a few lines per inbox, the batches and the blocks of a backlog
([§24.4](24-concurrent.md#sec-24-4)). Here $s$ is the size of a `std::vector<
Msg >` (24 bytes in the usual libraries, i.e., 2064 bytes per lane), $2^{11} p$
the directories of the $p$ inboxes, 512 the four pairs of lines of a lane and
$16 + 64 s$ its first block; a chunk of $2^{11}$ bytes more is made for each
256 indices of threads that push into an inbox. The worst case is that of $p$
workers that all send to all, $\ell = p^2$, e.g., about 8.7 MB for $p = 64$
(with one chunk per inbox),
whereas a sparse pattern (each worker sending to a few others, as in a tree or
in a ring) pays only for the pairs that it uses.
Finally, the lanes of `LaneChannels` (an `MPSCQueue` with a lane per sender,
[§24.3](24-concurrent.md#sec-24-3)) and the mesh of `MeshChannels` give each
ordered pair of workers a separate queue, as in the farms and in the all-to-all
of FastFlow ([Aldinucci et al. 2012](Z-bibliography.md#ref-aldinucci2012)). Two
senders then never touch the same line, and a push needs no read-modify-write.
A drain, however, scans the $p$ queues of its worker, i.e., $O( p )$ loads even
when they are empty, starting from a sender that turns at each drain, unless
the doorbell below tells it which queues to visit. Also, the
memory grows as $p^2$, which on the threads of one machine (tens of workers) is
cheap ([Figure 25.7](25-parallel.md#fig-25-7)). The mesh makes the queue of a
pair at the first push of its sender (since 0.2.0; before, all the $p^2$ at
construction), which publishes it with release, and a drain skips the pairs
that have none; `queues()` counts those made. Hence $\ell$ pairs that
communicate take $\ell$ queues, of $c$ places each and a few lines, and the
others a pointer each, $8 p^2$ bytes in all: at $p = 384$ and messages of 16
bytes, 1.2 MB and the queues of the pairs used, where the $147456$ queues
made at once took about 2.4 GB. Unlike the others, the mesh is
bounded: a push that finds its queue (an `SPSCQueue` of capacity $c$, 1024 by
default) full pushes what fits and returns the number, and the mailbox of
[§25.15](25-parallel.md#sec-25-15) keeps the rest.

Since 0.2.0 the mesh rings a *doorbell* by default (the second parameter
`Bell`, `Doorbell`; `NoDoorbell` keeps the scan). Each receiver has
$\lceil p / 64 \rceil$ words on lines of their own, a bit per sender. A
push that put messages in its queue makes a fence sequentially consistent
and sets its bit, unless it reads it set already; a drain exchanges with 0
the words that are not 0, makes a fence sequentially consistent if it took
a bit, and consumes only the queues of the bits taken, from a sender that
turns at each drain (the second pseudocode of [Algorithm
25.34](25-parallel.md#alg-25-34)). A drain of a worker that $a$ senders
have rung then costs $\lceil p / 64 \rceil$ loads plus $a$ consumes,
instead of $p$ loads of tails, which matters when $p$ is large and few
senders are active, e.g., at the end of a search; a push pays a fence, and
a read-modify-write on a line of the receiver only when its bit was clear.
A call of $f$ that throws sets again, by a fetch-or, the bits of the queues
not drained, so that the next drain visits them.

<span id="lem-25-27"></span>**Lemma 25.27.** *With the doorbell, let a
push of the sender $f$ put the message $x$ into the queue of $f$ to the
receiver $t$. Then the first exchange of a drain of $t$ that takes the bit
of $f$ after the value of the bit that the push read (or wrote) is made by
a drain that reads the tail of that queue after $x$, and hands $x$ unless
an earlier drain did. Hence, if $t$ drains until its doorbell is clear,
[Lemma 25.26](25-parallel.md#lem-25-26) holds as it is.*

*Proof.* Let $F_p$ be the fence of the push, made after the store of the
tail that publishes $x$, and $r$ its read of the bit, after $F_p$. If $r$
reads the bit clear, the push sets it by a fetch-or, and the first exchange
$E$ that follows it in the order of the word takes the bit; $E$ reads the
fetch-or or a later read-modify-write, and since $F_p$ is a release fence
before the fetch-or and $E$ has acquire, $F_p$ synchronizes with $E$, and
the loads of the tail after $E$ see $x$. If $r$ reads the bit set, let $E$
be the first exchange after the value read by $r$ in the order of the word,
which takes the bit, and $F_d$ the fence of its drain. Were $F_d$ before
$F_p$ in the single total order $S$ of the fences, the rule of the fences
of [§24.1](24-concurrent.md#sec-24-1) (a write before a fence, that fence
before a second one in $S$, a read after the second) would make $r$ read
$E$ or a later value, against the choice of $E$; hence $F_p$ precedes
$F_d$ in $S$, and by the same rule the loads of the tail after $F_d$ see
the store of the tail of $x$. In both cases the drain of $E$ visits the
queue of $f$, since it took the bit, reads its tail after $x$ and consumes
the queue up to it. The bits not visited after a throw are set again before
the exception leaves the drain, and the drain after it takes them. Finally,
the pointer to the queue is published with release before the first push of
the pair, which happens before the fetch-or, and therefore the drain sees
it. $\square$

Without the doorbell, the drains find each message by the scan, and the
lemma is not needed.

The queue of a pair takes its $c$ places at the first push of its sender,
whether the pair then exchanges one message or a million. The third
parameter of the mesh (since 0.2.0) may make it grow instead: with
`SegmentedRing` the queue of a pair is a `SegmentedSPSCQueue`, a chain of
`SPSCQueue` of $s = 64$ places (or $c$, if smaller) that the producer
lengthens by a segment when the last one is full, up to $\lceil c / s
\rceil$ segments, after the unbounded queue of segments of [Aldinucci et
al. 2012](Z-bibliography.md#ref-aldinucci2012), here with a cap. The
consumer drains the first segment and passes to the next one only when it
finds the first empty and linked; the segment it leaves becomes the spare
of the producer, which links it again before it allocates another. A drain
calls the first segment once, as `SPSCQueue` does, and goes on only when it
finds a link; it visits at most $m$ segments, all those that held items
when it began, so that the doorbell of
[Lemma 25.27](25-parallel.md#lem-25-27) still finds every message that rang
before its exchange, and a producer that never stops does not keep it.

```cpp
// declarations of <ADS/concurrent/SPSCQueue.h>
template< class T >
class SegmentedSPSCQueue
{
 public:
 explicit SegmentedSPSCQueue( std::size_t c , std::size_t s = 64 );
 template< class It >
 std::size_t pushMany( It first , std::size_t n );
 bool push( const T & x );
 template< class F >
 std::size_t consume( F && f , std::size_t n = std::size_t( -1 ) );
 std::size_t segments( void ) const;
 std::size_t segment( void ) const;
 std::size_t capacity( void ) const;
 };
```

<span id="alg-25-35"></span>**Algorithm 25.35.** The push and the drain of
`SegmentedSPSCQueue`; $L$ is the last segment, of the producer, $F$ the
first, of the consumer, and $m = \lceil c / s \rceil$.

--8<-- "generated/SPSCQueue-SegmentedSPSCQueue-pushMany.pseudo.md"

--8<-- "generated/SPSCQueue-SegmentedSPSCQueue-consume.pseudo.md"

<span id="lem-25-28"></span>**Lemma 25.28.** *A `SegmentedSPSCQueue` used by
one producer and one consumer hands each item pushed once, in the order of
the pushes and never holds more than $m$ segments; a call of `pushMany()`
pushes a prefix of its items, and when building an item may throw, a prefix
that goes into one segment, all the items that fit there or, if a build
throws, none. Hence [Lemma 25.26](25-parallel.md#lem-25-26) holds
for the mesh on `SegmentedRing`.*

*Proof.* Each segment is an `SPSCQueue` of the same two threads, to which
[Lemma 24.1](24-concurrent.md#lem-24-1) applies. The producer pushes only
into the last segment, and it links a new one, with release, only after its
pushes into the old one, which therefore happen before any read of the
consumer that acquires the link. The consumer leaves a segment only after
it acquired the link and then found the segment empty by a call that read
its tail again; that read sees every push of the producer into it, so that
no item is left behind, and the items of a segment precede those of the
next in both orders. A segment left is not touched by the producer any
more (it is not the last), and it is reused only as the spare, handed over
by an exchange with acquire and release after the consumer drained it, so
that the producer sees it empty. The producer counts the segments it
linked and reads with acquire those that the consumer passed, which it
publishes with release after it left them; the difference is at least the
number of the segments alive, and the producer links a new one only when
it is below $m$. Finally, when a build may throw, `pushMany()` returns
after the first segment that took some items, and the contract of
`pushMany()` of that segment gives the last claim. $\square$

A pair that holds few messages takes then one segment instead of $c$
places: 2112 bytes against 17024 for a queue of 1024 messages of 16 bytes,
so that the $\ell$ pairs that communicate take about 8 times less memory.
The price is in the instructions: a push and a drain of 16 items cost 19.9
instructions per item against 17.9, of 256 items (four segments linked and
passed) 19.6 against 15.2, and of a single item 87.1 against 56.0, the
drain reading the link of its segment at each call (`callgrind`). The
default stays `FixedRing`, and `SegmentedRing` suits the meshes of many
workers whose pairs mostly hold few messages (test
`engineered_runtime.channels-segmented`).

The inbox of [§24.4](24-concurrent.md#sec-24-4) delivers the messages of
each producer in their order, but those of two producers in any order, even
when one push happens before the other through a third object (e.g., the
producer $a$ pushes $x$ and then raises a flag, on which the producer $b$
waits before pushing $y$). `OrderedMPSCInbox< T , B = 64 >` (since 0.2.0)
delivers them in an order consistent with happens-before. Each push takes a
stamp by one fetch-and-add sequentially consistent on a counter and sends
the message with its stamp into an `MPSCInbox`, whose publication and reads
are sequentially consistent; a take never waits for a push in flight, and
delivers only the messages whose stamp is at most the largest stamp of what
it had already taken before its second pass. Its public members are

```cpp
// declarations of <ADS/concurrent/MPSCInbox.h>
template< class T , std::size_t B = 64 >
class OrderedMPSCInbox
{
 public:
 using Item = T;
 OrderedMPSCInbox( void ) = default;
 void push( T v );
 template< class F >
 std::size_t consume( F && f );
 std::size_t takeInto( std::vector< T > & out );
 std::vector< T > take( void );
 bool empty( void ) const;
 std::size_t held( void ) const;
 };
```

where `held()` counts the messages that the takes keep for a later one.

<span id="alg-25-36"></span>**Algorithm 25.36.** The push and the take of
`OrderedMPSCInbox`; $H$ holds the messages taken and not delivered, with
their stamps.

--8<-- "generated/MPSCInbox-OrderedMPSCInbox-push.pseudo.md"

--8<-- "generated/MPSCInbox-OrderedMPSCInbox-consume.pseudo.md"

<span id="lem-25-29"></span>**Lemma 25.29.** *If a push of $y$ happens before
a push of $x$ and a take delivers $x$, then $y$ is delivered by that take,
before $x$, or by an earlier take; every message pushed is delivered once,
by the first take after its push and the one after it at the latest.*

*Proof.* Let the take deliver $x$; its stamp is at most $m$, the stamp of a
message $z$ that this take read in its first pass or that an earlier take
read and held (possibly $z = x$). The operations of the push of $y$, the
fetch-and-add of $x$ and of $z$, the publication of $z$ and the reads of
the two passes are all sequentially consistent, and hence they lie in the
single total order $S$, consistent with happens-before. Since the
publication of $y$ happens before the fetch-and-add of $x$, the stamp of
$x$ is at most $m$ only if the fetch-and-add of $x$ precedes or is that of
$z$ in the order of the counter, which is $S$; therefore, in $S$, the
publication of $y$ precedes the fetch-and-add of $z$, which precedes the
publication of $z$, which precedes its read, in the first pass of this take
or of an earlier one, which precedes every read of the second pass of this
take. A read sequentially consistent that follows in $S$ the publication of
$y$ sees it (or the take that removed it), so that $y$ was taken by this
take or an earlier one, i.e., delivered before or held. Its stamp is
smaller than that of $x$, since its fetch-and-add happens before that of
$x$; hence, if held, it is at most $m$, and the sort delivers it before
$x$. Finally, a message taken in a pass is either delivered or held, and a
held message has a stamp at most the largest stamp of the held messages,
which the next take uses as a lower bound of its $m$, and is then
delivered. $\square$

The orders are needed as stated: with a release publication and acquire
reads, the second pass could miss $y$ while the first sees $z$, the
store-buffering pattern of [§24.1](24-concurrent.md#sec-24-1). A push costs
that of `MPSCInbox` plus one fetch-and-add on a line that all the producers
share, and a take of $k$ messages two takes of the inbox and $O( k \log k )$
time for the sort; two pushes not ordered by happens-before come out in
any order (test `engineered_queues.ordered-mpsc-inbox`).

`DefaultChannels< Msg , E >` is the family to use on the executor `E`: the
mesh on all the executors, which a specialization of `ChannelsOf` may
change. We base the choice on the measures of `bench/runtime.cpp` on the pool,
on OpenMP and on FastFlow with one worker per core. There the mesh was the
fastest family when the workers exchange batches, and in the round trips of
one message, while the exploration of a tree spread over the workers, whose
work per message dominates, was a tie. We do not report the figures of that
comparison here; they belong to the campaign on an idle machine of the
appendix on the benchmarks. The inboxes under the lock of the executor
remain the portable choice, whose memory does not grow with $p^2$, and the
lanes and the inboxes of batches remain for the senders that cannot bound
what they push.

## 25.14 The farm with feedback {#sec-25-14}

A farm with feedback has a *master*, which emits tasks, and $w$ *workers*,
which turn each task into a result that goes back to the master; the master
may emit more tasks from each result, and decides when the farm ends. This is
the master and workers of FastFlow, i.e., a farm whose emitter receives the
results of its workers on a channel of feedback ([Aldinucci et
al. 2017](Z-bibliography.md#ref-aldinucci2017)).
`feedbackFarm< T , R >( ex , w , start , onResult , work )` of `Farm.h` calls
`start( emit )` once, and then `onResult( r , emit )` on each result $r$,
which returns false to stop the farm. Meanwhile the workers call `work( t )`
on the tasks, and the farm returns when all the calls have returned
([Algorithm 25.37](25-parallel.md#alg-25-37)).

The farm is declared as

```cpp
// declarations of <ADS/parallel/Farm.h>
template< class T , class R , WorkerExecutor E , class S , class O , class W >
void feedbackFarm( E & ex , std::size_t w , S && start , O && onResult ,
                   W && work );
```

with an overload for `FastFlowExecutor`, which runs the farm of FastFlow.

<span id="alg-25-37"></span>**Algorithm 25.37.** The farm with feedback on
the `run()` of an executor, and its emitter on a farm of FastFlow.

--8<-- "generated/Farm-feedbackFarm.pseudo.md"

--8<-- "generated/Farm-emitter.pseudo.md"

On `FastFlowExecutor` the farm is a farm of FastFlow (`ff_Farm`) with an
emitter, $w$ workers, no collector, the scheduling on demand and the channel
of feedback (`wrap_around()`); the tasks and the results are passed as
pointers, as FastFlow passes them. The nodes of FastFlow poll their queues
without leaving the processor, so that with fewer processors than the $w + 1$
threads of the farm a node that waits holds, until the end of its slice of
time, the processor of the node that it waits for; the farm then runs in the
blocking mode of FastFlow, whose nodes wait on a condition variable (since
0.2.0). The processors are those of `availableCpus()`
([§25.5](25-parallel.md#sec-25-5)): without hwloc they are all those of the
machine, and a process confined to fewer of them (by `taskset` or by the
`cpuset` of a container) keeps the polling mode; with `ADS_WITH_HWLOC` they
are those of its mask. On the other executors it runs on their
`run( w + 1 , f )`, the master being the call 0 and the worker $i$ the call
$i + 1$. There the tasks wait in a queue of many producers and many consumers
(`MPMCQueue`, [§24.4](24-concurrent.md#sec-24-4)) until a worker is free,
which balances tasks of different costs, and the results come back on a
queue with a lane per worker (`MPSCQueue`). Tasks that do not fit in the
queue wait in a list of the master, which never blocks. With $w = 0$, or on
`Sequential`, the master works out its tasks, in the order of their
emission.

The workers have the indices $0 , \ldots , w - 1$ and the master the index
$w$, which `work( t , i )` and `start( emit , w )` receive when they take
them. Each may thus keep a private state (an evaluator, a buffer, the
processor to which it is pinned) in a vector of $w + 1$ places without a
lock. An index stays on one thread for the whole farm, and distinct indices
on distinct threads ([Table 25.9](25-parallel.md#tab-25-9)). On FastFlow
each node of the farm is a thread of FastFlow; on the other executors [Lemma
25.5](25-parallel.md#lem-25-5) and its analogues of
[§25.5](25-parallel.md#sec-25-5) keep the calls of the run on distinct
threads.

<span id="tab-25-9"></span>**Table 25.9.** The thread of each index of the
farm.

| Executor | Master, index $w$ | Worker $i$ |
|---|---|---|
| `FastFlowExecutor` | the emitter, a thread of FastFlow | the node $i$, a thread of FastFlow |
| `ThreadPool`, `OpenMPExecutor`, `TBBExecutor` | the caller | the call $i + 1$ of the run, a thread of the executor |
| any, $w = 0$ | the caller, which is the master and the worker 0 | the caller |

<span id="lem-25-30"></span>**Lemma 25.30.** *If `work()` returns on each
task and the master emits finitely many tasks, the farm ends; when it ends
because no task is left, the master has seen the results of all the tasks it
emitted.*

*Proof.* We let the master count in $m$ the tasks emitted whose results have
not come back, adding 1 at each emission and subtracting 1 at each result. A
worker that takes a task always sends back a result (empty if the farm was
stopped or the work threw). Hence, $m$ is the number of the tasks in the list
of the master, in the queue or in the hands of a worker, plus that of their
results on their way back. While $m > 0$ some task or result exists. Since the
free workers take the tasks and `work()` returns, the master receives a result
in finite time; it emits finitely many tasks, and therefore $m$ reaches 0, and
then no result is left to receive. $\square$

When the master stops the farm instead, the tasks not yet taken are dropped,
and the workers end after the task they hold, whose result is dropped.
Similarly, the first exception of `onResult()` or of `work()` stops the farm in
the same way and is thrown again once all the calls have returned.

## 25.15 The mailbox and the detection of the termination {#sec-25-15}

In a computation by messages a worker is *active* while it has work, and
*passive* otherwise; a passive worker becomes active only by receiving a
message, and only an active worker sends. The computation has *terminated* when
all the workers are passive and no message is on its way. This state lasts
forever once reached, but no single worker sees it, since a worker with no work
does not know whether a message for it is still on its way. Detecting the
termination is the problem of [Dijkstra and Scholten
1980](Z-bibliography.md#ref-dijkstra1980), who solved it with an acknowledgment
of each message and a tree of the active processes, for a computation that
starts from one process. [Mattern 1987](Z-bibliography.md#ref-mattern1987)
instead counted the messages sent and received, by waves that read the counters
of all the processes.

`Mailbox.h` solves it for the $p$ workers of a `run()` on any family of
channels ([Algorithm 25.38](25-parallel.md#alg-25-38)). A worker `me` sends
by `send( me , to , x )`, which appends $x$ to its *outbox* for `to`, and
pushes the outbox as a batch when it holds `batch` messages (64 by default).
Then `flush( me )` pushes all its outboxes, and `poll( me , f )` drains its
inbox, calling $f$ on each message. Last, `quiescent( me )`, called by a
worker that has no work left, flushes its outboxes and returns whether the
computation has ended. `ownerOf( k , p )`, i.e., $h( k ) \bmod p$, is the
worker that owns the key $k$ when the keys (the nodes of a search, the
vertices of a graph) are spread by hashing.

The public members of the mailbox, with the policies of the coalescing of
[§25.15](25-parallel.md#sec-25-15) and the fourth and fifth parameters, the
policies of the termination and of the order (`MailboxTermination` and
`MailboxOrder`, both since 0.2.0, described in the same section), are

```cpp
// declarations of <ADS/parallel/Mailbox.h>
template< class K , class H = std::hash< K > >
std::size_t ownerOf( const K & k , std::size_t p , const H & h = H() );

struct NoCoalescing
{ };
template< class K , class M = void >
struct CoalesceBy
{
 using KeyOf = K;
 using Map = M;
 };

struct Unordered
{ };
template< class K , class L = std::less<> >
struct OrderBy
{
 using KeyOf = K;
 using Less = L;
 };

template< class Msg , ChannelFamily Ch = MeshChannels< Msg > ,
          class Co = NoCoalescing , MailboxTermination Te = SharedDeficit ,
          MailboxOrder< Msg > Or = Unordered >
class Mailbox
{
 public:
 template< class... A >
 explicit Mailbox( std::size_t p , std::size_t batch = 64 , A &&... args );
 std::size_t size( void ) const;
 void send( std::size_t me , std::size_t to , Msg x );
 bool flush( std::size_t me , std::size_t to );
 bool sendNow( std::size_t me , std::size_t to , Msg x );
 template< class K , class F , class H = std::hash< K > >
 bool route( std::size_t me , const K & k , Msg x , F && local ,
             const H & h = H() );
 bool flush( std::size_t me );
 template< class F >
 std::size_t poll( std::size_t me , F && f );
 bool quiescent( std::size_t me );
 bool terminated( void ) const;
 void stop( void );
 bool stopped( void ) const;
 void rearm( void );
 template< class F >
 std::size_t leftovers( F && f );
 std::uint64_t sent( std::size_t me ) const;
 std::uint64_t batches( std::size_t me ) const;
 std::uint64_t merged( std::size_t me ) const;
 std::uint64_t received( std::size_t me ) const;
 std::size_t pending( std::size_t me ) const;
 bool retained( std::size_t me ) const;
 void flushAt( std::size_t me , std::size_t to , std::size_t n );
 Ch & channels( void );
 };
```

besides the `send()` with a merge, `rearm( active )`, `audit()` and
`leftovers( me , f )` of [§25.15](25-parallel.md#sec-25-15) (the arguments
`args` go to the constructor of the channels). A worker of `run()` works
until `quiescent()` answers true, e.g., in a visit of a tree spread over
the workers by `ownerOf()`, each node $v < 2^{16}$ having the children
$2 v$ and $2 v + 1$:

```cpp
ADS::ThreadPool pool( 4 );
ADS::Mailbox< unsigned > mb( 4 );
std::atomic< long > nodes{ 0 };
pool.run( 4 , [ & ]( std::size_t me ) {
 std::vector< unsigned > S;
 if( ADS::ownerOf( 1u , 4 ) == me )
  S.push_back( 1 );
 for( ; ; ) {
  mb.poll( me , [ & ]( unsigned && v ) { S.push_back( v ); } );
  if( S.empty() ) {
   if( mb.quiescent( me ) )
    break;  // terminated
   continue;
   }
  const unsigned v = S.back();
  S.pop_back();
  ++nodes;
  if( v < ( 1u << 16 ) )
   for( unsigned c : { 2 * v , 2 * v + 1 } )
    mb.send( me , ADS::ownerOf( c , 4 ) , c );
  }
 } );  // nodes is 131071
```

<span id="alg-25-38"></span>**Algorithm 25.38.** The operations of
`Mailbox`; $O_{\mathit{to}}$ is the outbox of the worker for `to`,
$N_{\mathit{to}}$ its threshold, at first $\mathit{batch}$, and $C$ the
shared counter.

--8<-- "generated/Mailbox-send.pseudo.md"

--8<-- "generated/Mailbox-flush.pseudo.md"

--8<-- "generated/Mailbox-poll.pseudo.md"

--8<-- "generated/Mailbox-quiescent.pseudo.md"

--8<-- "generated/Mailbox-leftovers.pseudo.md"

--8<-- "generated/Mailbox-flushAt.pseudo.md"

In the shared memory the counters of the workers can be one. Therefore the
mailbox keeps a counter $C$ of the activities and of the messages, on separate
lines of the cache, which starts at $p$ (all the workers active). A worker adds
$k$ to $C$ before it pushes a batch of $k$ messages, and subtracts those that a
bounded channel refused ([Figure 25.7](25-parallel.md#fig-25-7)). A passive
worker that drains messages adds 1 before it handles the first of them, and
becomes active; it subtracts the $k$ messages it drained once it has handled
them. A worker that has no work and has pushed all its outboxes becomes
passive, and subtracts 1. Note that the messages still in an outbox are not
counted; their sender, however, is active, and it becomes passive only after it
has pushed them.

![Figure 25.7. `MeshChannels` for $p = 3$
workers, the queue $Q_{f t}$ of the sender $f$ to the receiver $t$ in the
row $t$, and a `Mailbox` on it: the outbox of the worker 0 for the worker 1
and the queue $Q_{01}$ (violet on the left) before and after the push of a
batch of three messages, which adds 3 to the counter $C$ (3 at the start,
all the workers active) before the messages enter the
queue.](../figures/parallel-mailbox.svg){#fig-25-7}

<span id="lem-25-31"></span>**Lemma 25.31.** *At any time*

$$
C \ge A + M , \tag{25.14}
$$

*with $A$ the number of the active workers and $M$ that of the messages
pushed but not yet handled; and $C = 0$ if and only if the computation has
terminated and each worker has seen it, i.e., has subtracted its activity.*

*Proof.* A change of $A + M$ is preceded by the change of $C$ that covers it: a
batch is added before it is pushed, an activity is added before the messages
that bring it are handled, and the messages and the activities are subtracted
only after they have ended. Being atomic, the operations on $C$ follow each
other in one order, after each of which (25.14) holds. If $C = 0$, (25.14)
gives $A = 0$ and $M = 0$, and no outbox holds a message, since its owner would
be active. Thus the computation has terminated, and $C$ stays at 0, since an
increase of $C$ is made by an active worker or for a message. Conversely, once
the computation has terminated, the messages have been handled and subtracted.
Each worker, finding no work, pushes its empty outboxes and subtracts its
activity, which brings $C$ to 0. $\square$

A worker that sees $C = 0$ therefore knows that the computation is over, and
a passive worker learns it by a load of $C$. In all, the detection costs one
atomic addition per batch at its sender, one per drain at its receiver, and
one per change of activity; the counter, which all the workers share, is
thus touched once per batch. It is the deficit counting of Dijkstra and
Scholten with the deficits of all the workers summed in one place, which the
shared memory allows. By contrast, the recovery of credits of [Mattern
1989](Z-bibliography.md#ref-mattern1989), which splits a unit of weight
among the messages and detects the end when the weight is back whole, also
needs no wave, but pays an arithmetic of fractions per message where the
counter pays one addition per batch.

The counter is the default policy of the fourth parameter of the mailbox,
`SharedDeficit` (since 0.2.0, in `Termination.h`), on a `PendingCounter`,
which the workers of a search on a relaxed queue may also use by
themselves: `add( k )`, `replace( k )` (an item processed replaced by the
$k$ it made, in one step, with no access when $k = 1$), `drop()`,
`none()`, `set( n )`, and `share( b )`, a share of one worker whose
`change( a , r )` applies at once a net increase and gathers the net
decreases up to $b$, which `flush()` applies and `settled()` flushes and
reads; the count then exceeds the items open by the decreases kept back,
never less, and $0$ read after a flush still means the end. Its other
value, `Waves`, is the method of the four counters of [Mattern
1987](Z-bibliography.md#ref-mattern1987) on words of the shared memory
that only their owners write, with no read-modify-write anywhere. Each
worker $w$ keeps the messages it pushed, $s_w$, raised by a store of the
owner before each push and lowered after it by the part refused, and the
messages it had handled when it last became passive, $d_w$, plus 1 if it
was active at the start (a virtual message that counts its first activity),
published with release at that moment; the messages handled since are a
count of its own. A worker that becomes passive reads all the $d_w$ with
acquire, then all the $s_w$, and decides that the computation has ended
when $\sum_w d_w = \sum_w s_w + V$, with $V$ the workers active at the
start, setting a flag that every later question reads first ([Algorithm
25.39](25-parallel.md#alg-25-39)).

<span id="alg-25-39"></span>**Algorithm 25.39.** The change of a share of
`PendingCounter`, with $d$ the decreases kept back, and the passive edge and
the two passes of `Waves`, with $h_w$ the messages handled by $w$ and
$v_w$ its virtual message.

--8<-- "generated/PendingCounter-change.pseudo.md"

--8<-- "generated/Termination-Waves-passive.pseudo.md"

<span id="lem-25-32"></span>**Lemma 25.32.** *Let the first pass of `Waves`
read the sum $D$ of the $d_w$ and the second the sum $S$ of the $s_w$.
Then $D \le S + V$, and if $D = S + V$ the computation has terminated.*

*Proof.* Let a message $x$ from $a$ to $b$ be counted in the $d_b$ read. It
was handled before the store with release that published that $d_b$, which
the read acquires; the store of $s_a$ that counts it is sequenced before the
push of $x$, which the drain of $b$ acquires, and hence it happens before
the read of $s_a$ in the second pass, which reads it or a later value. The
values after it only add the messages of later pushes, or take away a part
that a push did not push, so that every message counted in $D$, real or
virtual, is counted in $S + V$, and $D \le S + V$. Let now $D = S + V$, so
that the messages counted in $S$ and the virtual ones are exactly those
counted in $D$, and suppose that some message escapes the second pass;
let $x$ be one that is first in happens-before, sent by $u$. The worker
$u$ was active when it sent $x$, by a last message $y$ that it received
before $x$, or by its virtual one, and the push of $y$ happens before that
of $x$; hence the second pass sees $y$ (by the choice of $x$), and $y$ is
counted in the $d_u$ read. That $d_u$ was published at a passive edge of
$u$ after it handled $y$; since $u$ sends only while active and becomes
active only by receiving, that edge follows the send of $x$, whose store of
$s_u$ is thus sequenced before the release of $d_u$, which the first pass
acquires, and the second pass sees $x$, a contradiction. Thus every message
ever pushed is counted in $S$, and handled, since it is counted in $D$; no
message is on its way, every worker that was active has become passive
after its last message, and none can become active again. $\square$

`Waves` needs no order stronger than release and acquire, since the
inclusion rests on happens-before only. It costs, per batch, two stores to
a line of the sender (one when the channel takes the batch whole) and
nothing at the receiver, where `SharedDeficit` makes one read-modify-write
on the shared line at each end; a worker that becomes passive reads
instead $2 p$ lines that their owners write only at their pushes and at
their own passive edges, so that the policy suits computations with many
batches per passive edge, while the counter suits those whose workers
change activity often or whose $p$ is large (test
`engineered_runtime.mailbox-waves`).

The counter of `SharedDeficit` might be replaced by a scalable nonzero
indicator [Ellen et al. 2007](Z-bibliography.md#ref-ellen2007), a tree whose
root is nonzero while some leaf is, so that the workers of one leaf meet
only there. We kept it out of the library: an arrive and a depart on a leaf
that stays nonzero cost 14.3 instructions, against 4.3 for an addition and
a subtraction on the counter (`callgrind`, uncontended), and 18.3 when the
leaf empties and the root moves. The mailbox makes these operations once per
batch and per passive edge, not per message, so that the contention on the
counter is already divided by the batch, and `Waves` removes the shared
read-modify-writes altogether.

Nor does the mailbox carry a global virtual time, i.e., the least timestamp
of the messages not yet handled, which a simulation or a search by bound
would use as a watermark. A sound watermark must account for the messages
in flight, and therefore needs a timestamp on every message, read at each
drain, besides a cut of the counters such as that of `Waves`
[Mattern 1993](Z-bibliography.md#ref-mattern1993). The timestamp alone
costs 2.8 instructions and 8 bytes per message (51.6 against 48.8 on the
ring of 16 workers, `callgrind`), which every user would pay. A client that
needs it puts the timestamp in its message and computes the minimum at the
barriers of `rearm()`, where no message is in flight, at the same cost and
only when it uses it.

No operation of the mailbox waits for another worker. A bounded family (the
mesh) may take only part of a batch, when the queue of the pair is full; the
rest stays in the outbox, not counted, while its owner stays active. `send()`
tries it again only when a batch more has come for that destination, since the
threshold $N_{\mathit{to}}$ becomes the size of the outbox plus a batch. A full
queue thus costs the sender one push, i.e., two atomic additions on $C$, per
batch. Also, `flush()` tries all the outboxes, and returns false while one is
not empty, `flush( me , to )` (since 0.2.0) pushes one outbox, and
`sendNow( me , to , x )` appends $x$ and pushes its outbox at once, e.g.,
for a message that must not wait for its batch. Since 0.2.0 a push that
leaves part of an outbox moves nothing: a head passes the messages pushed,
and the outbox is emptied when the head reaches its end, or compacted when
the head passes its half, so that the messages that a channel refuses over
many pushes are moved a linear number of times in all, where the
erasure of the pushed prefix at each push moved the rest each time.
Finally, the constructor takes $p$, the batch and the arguments of
the channels it builds (`channels()` gives them back), `size()` gives $p$, and
`sent( me )`, `batches( me )` and `received( me )` count the messages that `me`
pushed, the pushes that the channels took at least one message of, and the
messages it drained.

<span id="lem-25-33"></span>**Lemma 25.33.** *Let each worker whose
`quiescent()` returns false poll its inbox before it calls `quiescent()`
again. Then each message retained in an outbox is pushed in finite time, and
[Lemma 25.31](25-parallel.md#lem-25-31) holds as it is.*

*Proof.* A worker with a message in an outbox fails its `flush()`, stays active
and holds its activity in $C$. Hence, (25.14) and the argument of [Lemma
25.31](25-parallel.md#lem-25-31) do not change: the retained messages are not
in $M$, but their sender is in $A$. A queue is full only of messages pushed but
not yet drained, and its receiver drains all its queues at each poll. By
hypothesis, the workers poll between two calls of `quiescent()`, and therefore
a full queue is emptied in finite time, after which the next `flush()` of the
sender pushes into it. A cycle of workers, each waiting to push into the queue
of the next, cannot block either, since none of them waits: each polls, which
empties the queue that its predecessor waits for. $\square$

A worker may go on with its work while its outboxes retain messages (e.g., with
more workers than cores, when its receiver does not run). It then piles up
behind the refused messages all those that it sends to that receiver, and the
messages of least priority may wait behind the others. We therefore let a
worker know what its outboxes hold (since 0.2.0); one can then usually keep
them short by a test at each turn of the loop of the worker. `pending( me )` is
the number of the messages in the outboxes of `me`, sent and not yet pushed, in
$O( d )$ time for the $d$ outboxes written since they were last empty.
`retained( me )` is true if some outbox holds messages that its last push left
there, a channel having refused part of the push; it takes $O( 1 )$ time, since
a count of such outboxes changes only at the pushes (and at `leftovers()`,
which empties them). A worker that checks it at each turn of its loop, and
expands no node while it is true (polling and flushing instead), keeps its
outboxes within about a batch per receiver. Furthermore, `flushAt( me , to , n
)` (since 0.2.0) sets the batch of one outbox to $n$, from then on and across
`rearm()`. With a larger $n$ a policy that merges keeps a message open to the
merges for longer, while $n = 1$ sends a message of high priority at once. The
messages that an outbox holds below its batch count in `pending()`, and
`flush()` pushes them whatever the batch. Hence a worker that tests its
termination by `quiescent()`, which flushes its outboxes before the worker
becomes passive, or by `pending()` and `retained()`, never ends with messages
held there (test `engineered_runtime.mailbox-flush-at-held`).

<span id="prop-25-1"></span>**Proposition 25.1.** *At any time between two
operations of `me`, `retained( me )` is true if and only if some outbox of `me`
holds a message and its last push, since it was last empty, took fewer messages
than the outbox held; `pending( me )` is the number of the messages in the
outboxes of `me`. Furthermore, the batches set by `flushAt()` leave [Lemma
25.31](25-parallel.md#lem-25-31), [Lemma 25.33](25-parallel.md#lem-25-33) and
[Lemma 25.36](25-parallel.md#lem-25-36) as they are.*

*Proof.* A push of $k > 0$ messages of the outbox $O_{\mathit{to}}$, of
which the channel takes $j$, marks the outbox if $j < k$ and unmarks it
otherwise, and it moves the count of the marked outboxes accordingly. The
marked outbox then holds $k - j > 0$ messages, and only a push or
`leftovers()` (which unmarks each outbox it empties) removes messages from
it, since a merge removes only the message being sent. Hence the count is
positive exactly when the claim holds. The outboxes with messages are among
those listed as written, which `pending()` sums. Finally, a batch $n$
changes only the threshold $N_{\mathit{to}}$ at which `send()` pushes, and
the proofs of the three lemmas use no property of the threshold: the
messages in an outbox are not counted in $C$, and their sender is active,
whatever the moment at which it pushes them. $\square$

A receiver may want the messages of a batch in an order of their own, e.g.,
the labels of a best-first search by their bound, so that it expands the
best one first without a heap of its own over the batch. The fifth
parameter of the mailbox (since 0.2.0) is `Unordered`, the default, or
`OrderBy< K , L >`, by which a push sorts the live part of its outbox
stably by the key `K()( x )` under `L` before it hands it to the channel;
the messages must move without throwing, and the key and the order must not
throw. The sort concerns one outbox at one push: the messages of one sender
to one receiver still arrive batch by batch in the order of the pushes, the
part of a batch that a channel refuses is sorted again with the messages
sent after it, and the batches of different senders interleave as before.
With a policy that merges, a sort moves the messages, and the merges start
again from the next send.

<span id="lem-25-34"></span>**Lemma 25.34.** *With `OrderBy< K , L >`,
each batch that a channel takes from an outbox is sorted by $L$ on the
keys, the messages of equal keys in the order of their sends, and
[Lemma 25.31](25-parallel.md#lem-25-31),
[Lemma 25.33](25-parallel.md#lem-25-33) and
[Lemma 25.36](25-parallel.md#lem-25-36) hold as they are.*

*Proof.* A push sorts the live part $O_{\mathit{to}}[ h , \ldots )$ by a
stable sort, and the channel takes a prefix of it, which is sorted; the
messages of equal keys keep their relative order, which is that of their
sends, since the live part holds them in that order before the first sort
and every later sort is stable and the sends append. The sort permutes
messages inside an outbox, which only the sender touches, before the push
counts them, so that no message enters or leaves an outbox, a channel or
$C$ in another way, and the three proofs see the same moves. $\square$

The sort costs $O( b \log b )$ comparisons on a batch of $b$ messages at
the sender, 78 instructions per message on a batch of 64 random keys of
8 bytes (160.3 against 82.4 for the unordered mailbox on the same ring,
`callgrind`), which the receiver saves when it would otherwise sort or heap
the batch itself.

A worker that drains a message whose key it does not own (because the
owners changed between two phases, or because a sender sent to a guess)
forwards it. `route( me , k , x , local )` (since 0.2.0) sends $x$ to
`ownerOf( k , p , h )` if that is not `me`, and hands it to `local( x )`
otherwise; it returns true if it sent. A handler of `poll()` may call it,
since the worker that drains is active.

<span id="lem-25-35"></span>**Lemma 25.35.** *Let a handler of `poll()`
route each message that it drains. Then each message reaches the owner of
its key after at most one forward, and [Lemma 25.31](25-parallel.md#lem-25-31)
holds as it is.*

*Proof.* `route()` sends to the owner of the key, which is fixed during a
phase, and the owner hands the message to `local()` without sending it
again; hence one forward at most. The forward is a `send()` of a worker
that is active, since it drains, and the received message stays counted in
$C$ until the poll that drains it returns, after the `send()` has counted
the forwarded copy in the outbox of an active worker; (25.14) then holds
at every moment, as in the proof of
[Lemma 25.31](25-parallel.md#lem-25-31). $\square$

A computation may also end before its termination, when one of its workers, or
another thread, knows that the rest of the work is useless (a limit on the work
done, or a bound that closes the search). `stop()` sets a flag that all the
operations read. From then on `quiescent()` and `terminated()` return true,
`poll()` drains no message, `send()` only appends to its outbox and `flush()`
pushes no batch. Note that the messages on their way are not lost. Once the
workers have returned from `run()`, `leftovers()` hands to a function those of
the outboxes and those of the inboxes (`leftovers( me , f )` those left to the
worker `me`, `leftovers( f )` those of all), which a search puts back into its
frontier, where they bound the optimum of what was not explored.

<span id="lem-25-36"></span>**Lemma 25.36.** *Whatever the moment of
`stop()`, also during the sends and the polls of the workers, each message
given to `send()` is handed to a function exactly once, by a `poll()` before
the stop or by `leftovers()` after the run.*

*Proof.* A message is at any time in one of three places: an outbox, which
only its sender touches; a channel, between a push and a drain; or handed to
a function. It moves from the first to the second only by a push of its
sender, which copies it into the channel and removes it from the outbox in
the same operation of that thread. It moves from the second to the third
only by a drain of its receiver, which moves it out of the queue and calls
the function on it. A push or a drain started before the flag is set runs to
its end, and none starts after the flag is seen. When the workers have
returned, no message is moving. Then `leftovers()` empties the outboxes and
drains the channels on the thread that called `run()`, which the end of the
run orders after the operations of the workers, and hands each message of
the first two places once. $\square$

The termination survives an exception too (since 0.2.0). A handler of
`poll()` that throws leaves the messages handed so far counted as received,
and taken out of $C$, as when `poll()` returns, while the others stay in the
channel for the next `poll()`; a push of `flush()` or of `send()` whose copy
of a message throws leaves the batch in the outbox and $C$ as it was before
the push, and `leftovers()` that meets a function that throws removes the
messages handed so far. Hence a worker that catches the exception of its
handler and polls again ends the computation as if the handler had
returned; before 0.2.0 the throw left in $C$ the messages that the drain had
taken, and the other workers waited for ever.

A mailbox also serves a sequence of computations separated by barriers, e.g.,
the phases of an episode of an incremental search, each of which ends by
quiescence before the next one starts. `rearm( active )`, called by one thread
at the barrier, sets the activity of each worker `me` to `active( me )` and
$C$ to the number of the active workers, and withdraws the stop; `rearm()`
makes them all active, as the constructor does ([Algorithm
25.40](25-parallel.md#alg-25-40)). We keep the channels and the outboxes,
i.e., the $p^2$ queues of the mesh with their buffers, so that a phase costs
$O( p )$ instead of their construction. Its precondition is the quiescence of
the computation before: the outboxes are empty, and either $C = 0$ or the
mailbox has stopped and `leftovers()` has emptied it (an audit drains the
inboxes to check it). We leave the barrier to the caller, e.g., the completion
function of a `std::barrier` or the end of a `run()`: every worker returns
from its last call of the computation before `rearm()`, and makes its first
call of the next one after it. Also, the counts of `sent()`, `batches()`,
`merged()` and `received()` go on across the computations.

<span id="alg-25-40"></span>**Algorithm 25.40.** `rearm()` of `Mailbox`,
with $\mathit{active}_{\mathit{me}}$ the activity of the worker
$\mathit{me}$.

--8<-- "generated/Mailbox-rearm.pseudo.md"

<span id="lem-25-37"></span>**Lemma 25.37.** *Let `rearm()` be called at a
barrier under its precondition. Then [Lemma 25.31](25-parallel.md#lem-25-31)
and [Lemma 25.36](25-parallel.md#lem-25-36) hold for the computation that
follows it, with $A$ the workers made active.*

*Proof.* Under the precondition no message exists: the outboxes are empty,
and the channels are empty too, since $C = 0$ gives $M = 0$ by (25.14),
while after a stop `leftovers()` has drained them. Hence, after `rearm()`,
$M = 0$ and $C = A$, and (25.14) holds with equality, as at the
construction. Then the barrier orders the writes of `rearm()` before every
operation of the next computation, which thus starts from the state of a
new mailbox with $A$ active workers; the arguments of the two lemmas do not
depend on how many workers are active at the start, provided each worker
that has work from the start is among them. $\square$

**Coalescing.** Between two pushes a worker of a search often sends several
messages for the same key (e.g., the relaxations of one state by its neighbors,
each with a distance), of which the receiver usually keeps only the least. A
mailbox of the policy `CoalesceBy< K , M >`, the third parameter of the
template, merges them in the outbox, before they take a place in the channel
and a call at the receiver; the default policy, `NoCoalescing`, adds no member
and no code. `send( me , to , x , merge )` looks up the key `K()( x )` in a map
`M` of the outbox (by default a `FlatHashTable`, which allocates no node per
new key, as a `DenseHashMap` does not, by their `try_emplace()` of
[§7.6](07-dictionary.md#sec-7-6), or a map of the standard; this default holds
since 0.2.0, before which it was a `std::unordered_map`), which gives the
place of the last message of that key sent with a merge since the last push. If
there is one, `merge( pending , x )` either merges $x$ into it and returns
true, or returns false; in the second case, as when the key is not found, $x$
is appended and becomes the last of its key ([Algorithm
25.41](25-parallel.md#alg-25-41)). A merge with no result always merges, and
one probe of the map serves both the search and the update. Note that a push
that the channel takes $j > 0$ messages of shifts the rest of the outbox by $j$
places, and therefore empties the map, while a push of which the channel takes
no message (the full queue of a mesh) keeps it. Last, `merged( me )` counts the
messages merged; with `sent( me )` and the messages still in the outboxes, it
accounts for the calls of `send()`. A plain `send( me , to , x )` of a mailbox
that merges closes the run of the key of $x$: by one probe of the same map it
marks the key closed ($\bot$), and the next message of that key sent with a
merge is then appended after $x$ (and recorded), so that no merge moves a
message of the key ahead of $x$; with `NoCoalescing` the plain `send()` makes
no probe, and its instructions are those it had before the policies existed.

<span id="alg-25-41"></span>**Algorithm 25.41.** `send()` with a merge, with
$S_{\mathit{to}}$ the map of the outbox for `to` and $\kappa$ the key, and
`audit()` of `Mailbox`.

--8<-- "generated/Mailbox-send-2.pseudo.md"

--8<-- "generated/Mailbox-audit.pseudo.md"

<span id="lem-25-38"></span>**Lemma 25.38.** *Let the merges be made by
`send()` with a merge whose function does not throw and does not change the
key of the message pending. Then (i) the map gives, for each key, either
the place of the last message of that key sent with a merge since the last
push that took a message, if it is still in the outbox and no message of
that key was sent without a merge after it, or $\bot$ if one was, and no
other place; hence, a message of a key is never merged into one sent before
a message of the same key sent without a merge. (ii)
[Lemma 25.31](25-parallel.md#lem-25-31), [Lemma
25.33](25-parallel.md#lem-25-33) and [Lemma 25.37](25-parallel.md#lem-25-37)
hold as they are, and [Lemma 25.36](25-parallel.md#lem-25-36) holds with
each message given to `send()` either handed once or merged into a message
handed once. (iii) A message $x$ merged into a pending message $y$ reaches
the receiver with $y$, in a batch pushed after the call that sent $x$.*

*Proof.* Only the owner touches the outbox and its map, and (i) holds at the
start, when both are empty. A merge removes the new message and moves no place;
an append with a merge records the last place of its key, past every place
recorded, and one without a merge also lies past them and marks its key $\bot$,
so that the next append with a merge of that key, which finds $\bot$ and merges
into nothing, lies past it. A push that takes $j > 0$ messages empties the map
before a shifted place can be read, one that takes none moves no message, and
`leftovers()` empties the outbox and the map together; hence, (i) is kept. For
(ii), recall that the counter $C$ counts a message only from the addition
before its push, so that the messages of an outbox are not in $C$ (cf.
(25.14)). A merge removes $x$ before it is counted, and leaves $y$ uncounted
where it was; $C$, $A$ and $M$ do not change, and the argument of [Lemma
25.31](25-parallel.md#lem-25-31) stays as it is. Also, a `flush()` faces an
outbox no longer than without the merge, and succeeds no later. After a stop
the merges go on in the outboxes, which `leftovers()` hands as they are. When
the outboxes are empty the maps are empty by (i), and `rearm()` thus leaves no
place of a past computation. For (iii), $y$ is still in the outbox when $x$ is
sent, and the push that later takes it is made by the same thread after that
call; the release of the push and the acquire of the drain then order the
writes made before the call with the handling of $y$. $\square$

The merged message keeps the place of $y$, and $x$ therefore overtakes the
messages of other keys sent between the two, but by (i) never a message of
its own key sent without a merge. Among the messages of one key the order
is that of the runs closed by a refused merge or by a plain send: once
refused, $x$ is the last of its key, and the later ones are merged into it
or placed after it, while after a plain send of that key they all go past
it. Whether the receiver may see one message in place of
two is a property of the consumer, which we do not check (it holds, e.g.,
for the relaxations of a search by the least distance, since a dominated
relaxation changes no distance; an invalidation between two relaxations of
a state, instead, is sent without a merge, or refused by the merge, and in
both cases stays between them).

**Audits at a quiescent point.** An incremental computation by messages keeps a
state that should equal the one we would compute from scratch. However, the
comparison is exact only where no message exists and no worker writes, and
`audit( pred )` gives such a point, at the level of the audits of `Contract.h`
([§1.7.1](01-introduction.md#sec-1-7-1)). Called by one thread where `rearm()`
may be called, it checks the precondition of `rearm()`, i.e., the outboxes
empty, $C = 0$ or the mailbox stopped, and the inboxes drained. Then it checks
`pred( me )` for each worker, or `pred()` once, a false value being a violated
audit. We leave the predicate to the consumer, e.g., that each distance of a
search is the least over its predecessors, or a `Shadow` of `Modification.h`
([§1.13](01-introduction.md#sec-1-13)) that compares the incremental state with
a recomputation. Below the level of the audits the call compiles to no code;
after a stop, `leftovers()` comes first, since the audit drains the inboxes to
check them.

<span id="lem-25-39"></span>**Lemma 25.39.** *Let `audit()` be called at a
barrier, after each worker has returned from its last call of the
computation and before any makes its first call of the next one. If its
precondition holds, the predicate reads the state that the workers left,
with no message in a channel or in an outbox, and no worker writes while it
runs.*

*Proof.* With the outboxes empty, a channel holds no message when $C = 0$, by
(25.14), and none after a stop once `leftovers()` has drained them, which the
drain of the precondition checks. Also, the barrier orders the operations of
the workers before the call, and the call before those of the next computation.
Hence, the thread of the audit reads the writes of all the workers, and none of
them races with its reads. $\square$

The predicate of a worker may thus read the state of the others, as the
minimum over the predecessors of a state does, which a worker cannot do
while the computation runs (at least, not without a lock).

Between two episodes, and within one of LPA* or of D* Lite, the value of a
state may rise as well as fall, whereas the relaxations of
[§25.12](25-parallel.md#sec-25-12) assume that a distance only falls: a
worker that reads the distance of a state owned by another, and its parent
with it, may then see a distance from one write and a parent from another.
A table of the states that declares `nonmonotone_values< T >`
([§1.14](01-introduction.md#sec-1-14)) reads each value whole, and
`ConcurrentCuckooTable` does, by the version of its region, so that a value
which holds the distance and the parent together needs no further
discipline; a table without it is read only at the barriers, where
[Lemma 25.39](25-parallel.md#lem-25-39) applies. The frontier of a worker,
over the states that it owns, may in turn be a `TableHeap`
([§1.15.5](01-introduction.md#sec-1-15-5)), which reads the keys from the
owned part of the table and gives a band of them by `extract()`, as the
stepping algorithms take theirs.

## 25.16 Groups of tasks {#sec-25-16}

The calls of `bulk( n , f )` are known when the job begins, and those of
`run( p , f )` are $p$ workers that live as long as the computation; neither
fits a computation that discovers its tasks one at a time and wants to act on
each as soon as it returns, e.g., a pool of evaluations of which the caller
takes the first result, starts another evaluation, and stops the others when
one suffices. For this purpose, since 0.2.0 the executors that can make a task
alone have a *group of tasks*, `E::task_group`, made on the executor, and the
concept `TaskExecutor` of `Executor.h` names them:

```cpp
// declarations of <ADS/parallel/Executor.h>
template< class E >
concept TaskExecutor =
  Executor< E > && std::constructible_from< typename E::task_group , E & > &&
  requires( typename E::task_group & g , void ( &f )( void ) ,
            void ( &h )( std::stop_token ) )
{
   { g.run( f ) } -> std::convertible_to< std::size_t >;
   { g.run( h ) } -> std::convertible_to< std::size_t >;
   g.wait();
   { g.wait_any() } -> std::convertible_to< std::size_t >;
   g.cancel();
   };
```

`run( f )` hands the group one task, a call `f()` or `f( token )` with the
`std::stop_token` of the group, from any thread (a task of the group
included), and returns its index, i.e., the number of the calls of `run()` on
the group before it. `wait()` returns when all the tasks handed to the group
have returned, and throws again the first exception of a task; that exception
also stops the group, as the first exception of a call stops the claims of
`bulk()`, and the group may be used again after the wait, its stop cleared.
`wait_any()` returns the index of the first task that has returned and that it
has not returned before (each task once, in the order in which they return),
or `npos` when no task is left, while the other tasks go on; a task that threw
counts as returned, and its exception is kept for `wait()`. After `cancel()` a
task not begun is never made (nor returned by `wait_any()`), and a task that
runs finds the stop on its token, which a long task reads to return early. The
end of a group not waited for cancels it and waits for its tasks, dropping
their exceptions. `ThreadPool`, `TBBExecutor`, `OpenMPExecutor` and
`Sequential` model the concept, while `FastFlowExecutor` (whose threads take
only the calls of its loops) does not; code that needs groups states
`TaskExecutor` as its constraint, and an executor without them is then refused
at compile time.

```cpp
ADS::ThreadPool pool( 4 );
ADS::ThreadPool::task_group g( pool );
std::vector< double > value( 8 , 0.0 );
for( std::size_t i = 0 ; i < 8 ; ++i )
 g.run( [ & , i ]( std::stop_token t ) {
  if( ! t.stop_requested() )
   value[ i ] = double( i * i );
  } );
const std::size_t first = g.wait_any();  // the first evaluation returned
g.cancel();                              // the others are not needed
g.wait();
( void )first;
```

All the executors share the state of a group (`detail::TaskGroupCore` of
`Executor.h`): the list $L_g$ of the tasks to make, in the order of `run()`,
the list $R_g$ of those returned, in the order in which they returned, and
the count $c_g$ of the tasks not returned. A thread makes a task by taking it
out of $L_g$ under a lock, hence each task is made once, by the first thread
that takes it; the thread then appends the task to $R_g$ and decrements $c_g$,
its last access to the group. The thread that waits for the group takes tasks
out of $L_g$ and makes them while any is left, and then waits for $c_g = 0$ by
a pause. It makes no other task: the wait of a group is *isolated*, in the
sense of the isolation of oneTBB ([Voss, Asenjo and Reinders
2019](Z-bibliography.md#ref-voss2019)). Unlike the wait of `bulk()`, which
runs the tasks that it steals from any deque, it never runs a task of another
group or a call of a job of `bulk()`, and therefore never runs, below its
wait, a task of another computation that needs a lock which the waiting
thread holds. The executors differ only in how their threads find the tasks.
On `ThreadPool`, a group with tasks to make stands in a list $G$ of the pool;
a worker idle in its loop (after the calls of a run and the tasks of the
deques) takes the first task of the first group, which then goes last in $G$,
and the groups thus share the idle workers in turn ([Algorithm
25.42](25-parallel.md#alg-25-42)). On `TBBExecutor`, each `run()` enqueues in
the arena a task of oneTBB that makes the first task of $L_g$ left, if any;
on `OpenMPExecutor`, inside a region, it makes a task of OpenMP that does the
same, which a thread of the team takes at a point of scheduling (e.g., the
barrier at the end of an `omp single`). These tasks share the state of the
group, which the last of them frees (a group may end before them), and the
thread that waits never enters a wait of the runtime, which would take any
task. On `Sequential`, outside a region of OpenMP, on an executor of one
thread, and on an OpenMP older than 3.0, the first with tasks (`_OPENMP` below
200805, e.g., the `/openmp` of MSVC; since 0.2.0), the thread that waits makes
all the tasks, `wait_any()` one at a time in the order of `run()`. For this
reason, with `ADS_WITH_OPENMP` on MSVC the CMake of ADS asks for the runtime
of LLVM, `/openmp:llvm`, which has the tasks (by `OpenMP_RUNTIME_MSVC` from
CMake 3.30, which `find_package(ADS)` sets too unless the client has set it),
and since its `_OPENMP` is still 200203 a program compiled at configure time
that makes a task defines `ADS_OPENMP_TASKS` on `ADS::ADS`, under which the
groups make their tasks of OpenMP (since 0.2.0).

<span id="alg-25-42"></span>**Algorithm 25.42.** A group of tasks on
`ThreadPool`: `run()`, the making of a task, the loop of a worker, `wait()`
and `wait_any()`; $L_g$ the tasks of the group $g$ to make, $G$ the groups of
the pool with tasks to make, $c_g$ the tasks of $g$ not returned and $R_g$
those returned.

--8<-- "generated/ThreadPool-runInGroup.pseudo.md"

A group takes no place of the pool: neither the slot of the $p$-th, which
`bulk()` and `invoke()` take on a thread outside the pool, nor the mutex of
the runs. Its lists, $L_g$, $R_g$ and $G$ of all the groups of a pool, are
under one lock of the pool, held only to link or unlink a task or a group,
under which no other lock is taken and no function of the user is called (as
the lock of the claims of a run). A task runs as a call of the thread that
makes it, with the mark of the caller of a run cleared (it is not a call of a
run, [§25.5](25-parallel.md#sec-25-5)) and the stack of the pools of the
thread kept; a `bulk()` that it calls thus enters the pool by the rules of
[§25.3](25-parallel.md#sec-25-3), on a worker by its own slot, and on a thread
that waits outside the pool by the slot of the $p$-th, taken if free.

<span id="lem-25-40"></span>**Lemma 25.40.** *Let every task of a group $g$
return once it has begun, provided that the waits that it makes return, and
let no task of $g$ wait for $g$. Then (i) each task handed to $g$ is made at
most once, and exactly once if $g$ is not asked to stop; (ii) `wait()` returns
once every task handed to $g$ has returned or has been dropped, `wait_any()`
returns as soon as a task has returned that it has not returned before, or
once no task is left, and the thread that waits makes no task but those of
$g$; and (iii) on `ThreadPool` the lock of the groups adds no cycle to the
waits among the threads, so that the rules of [§25.3](25-parallel.md#sec-25-3)
still exclude a deadlock on the locks of the pool.*

*Proof.* A task is made only by the thread that takes it out of $L_g$, under
the lock, and a task leaves $L_g$ once; hence (i), since the thread drops the
task only if $g$ has been asked to stop. For (ii), the thread that waits takes
out of $L_g$ only tasks of $g$, and makes them, and each of them returns, by
the hypothesis, if its own waits return; these are waits for other groups, or
for jobs, nested deeper than the wait of $g$, and they return by induction on
the depth of the nesting (which the second hypothesis makes well founded,
since a task of $g$ never waits for $g$). Once $L_g$ is empty, each task of $g$
not returned has been taken out of $L_g$ by a thread that is making it, and
returns as well. A task handed to $g$ by a task of $g$ is counted in $c_g$
before the latter returns; hence $c_g$ falls to 0 only once every task handed
to $g$ has returned or has been dropped, and then `wait()` exits its loop.
`wait_any()` returns as soon as $R_g$ is not empty, and otherwise makes the
tasks of $L_g$ and waits as `wait()` does, until either a task enters $R_g$ or
$c_g$ falls to 0; in the latter case it returns the first task of $R_g$, if
any, since a task enters $R_g$ before it decrements $c_g$. For (iii), a
thread that holds the lock of the groups waits for no lock and calls no
function of the user before it releases it, after a constant number of steps.
A thread that waits for that lock therefore waits for a thread that waits for
nothing, and the lock adds to a chain of waits one link at its end, never a
cycle; a group, in turn, takes neither the slot of the $p$-th nor the mutex of
the runs. $\square$

The lemma says that a wait returns, not how soon. The thread that waits makes
the tasks of $L_g$ itself, and `wait_any()` may thus return a task that another
thread finished while the waiting one made a long task of its own; a caller
that needs the first result at once hands the group short tasks, or gives the
executor enough threads to begin the tasks before it waits. On `ThreadPool` a
task costs its memory (from the pool of size classes shared by the threads,
[§5.8](05-memory.md#sec-5-8)), two sections under the lock and one
compare-and-swap, i.e., more than ten times the instructions of a call of a
`bulk()` of 64 calls, which allocates nothing (as counted by callgrind on
empty calls). Of course, `bulk()` remains the form of a loop whose calls are
known in advance, and a group pays off when its tasks are long, or are found
one at a time.

## 25.17 Teams, widths and contexts {#sec-25-17}

A run of `ThreadPool` waits for the slot of the $p$-th, for the mutex of the
runs and for its workers, and it is refused where such a wait could not end
([§25.5](25-parallel.md#sec-25-5)). This fits one computation that owns the
pool, but not a client that splits the threads among several computations,
each of which opens runs of its own (e.g., the subproblems of a decomposition,
each solved by a parallel search), or that wants a run only if the threads
are free at once and otherwise goes on alone. For this purpose, since 0.2.0
ADS has three tools, which a client may use together: a *context scope*,
which marks a region of a thread, a *width*, i.e., a run that never waits for
its workers and is granted all of them or none, and a *team*, a view of $q$
threads of a pool whose runs are its own.

A context scope (`ContextScope` of `Executor.h`) pushes an opaque label on a
stack of the running thread for the time of an object, and the nested calls
of ADS read it: `ContextScope::current()` is the label on top,
`contains( label )` looks for a label in the stack, and a scope made with
`held` true *holds* the thread, i.e., marks it as a thread that a
computation of a pool may be waiting for (a thread that the client made
inside a call of a pool and joins there, say). A held thread enters a pool
as a thread inside a call of another pool does
([§25.3](25-parallel.md#sec-25-3)): it never waits for the slot of the
$p$-th, so that its `bulk()` and `invoke()` run their calls on it when the
slot is taken, and its `run()` is refused at every level of the contracts.
The stack is a state of the thread, in `ADS::runtime` with
`ADS_SHARED_RUNTIME` ([§25.3](25-parallel.md#sec-25-3)), so that the
modules of a program see the same scopes.

```cpp
// declarations of <ADS/parallel/Executor.h>
enum class RunFallback : unsigned char { refuse , alone };
template< class E >
concept GangExecutor =
  WorkerExecutor< E > &&
  requires( E & e , std::size_t p , void ( &f )( std::size_t ) ,
	    void ( &g )( std::size_t , std::size_t ) , std::stop_token s )
{
   { e.try_run( p , f , s ) } -> std::convertible_to< bool >;
   {
    e.run_upto( p , g , RunFallback::alone , s )
    } -> std::convertible_to< std::size_t >;
   };
template< class E >
concept QuotaExecutor =
  Executor< E > && requires( E & e , std::size_t q )
{
   { e.split( q ) } -> Executor;
   };
```

`try_run( p , f , token )` makes the $p$ calls of `run( p , f )` if the
executor can give them $p - 1$ idle workers at once, and otherwise none, and
returns whether it made them; `run_upto( p , g , how , token )` makes the
calls $g( i , w )$, $i < w$, of a run of the width $w$ that it grants, i.e.,
$p$, or else 1 (the call $g( 0 , 1 )$ on the caller) if `how` is `alone` and
0 if it is `refuse`, and returns $w$. Neither waits for a worker, a mutex or
a slot, and a run nested where `run()` throws is refused by both, with no
call or with the call $g( 0 , 1 )$; a call whose worker finds the
`std::stop_token` set is never made. On `ThreadPool` each worker has a state,
which only the worker and, under the lock of the claims, an admission write:
busy (in a task or in a call), idle in its loop, held by an admission, or the
call of a run that it must make. The admission holds the idle workers one
after the other by a compare-and-swap from idle, and then gives each its
call, or lets them all go if they are fewer than $p - 1$; a worker takes a
task only by the same compare-and-swap from idle to busy, and puts back on its
deque a task that it stole meanwhile ([Algorithm
25.43](25-parallel.md#alg-25-43)). `Sequential` grants the width 1,
`TBBExecutor` always $p$, since its runs add the threads that they lack
([Table 25.3](25-parallel.md#tab-25-3)).

<span id="alg-25-43"></span>**Algorithm 25.43.** The runs of a given width
on `ThreadPool`; $m$ is the mutex of the runs of the team (of the pool, for
its own runs), and $\sigma_s$ the state of the worker $s$.

--8<-- "generated/ThreadPool-runUpto.pseudo.md"

A team (`split( q )`, the concept `QuotaExecutor`, `ThreadPool::Team` on
`ThreadPool`) is an executor on at most $q$ threads of a pool. Its `bulk()` and
`invoke()` give out at most $q - 1$ tokens at once, taken from a count of the
team by a compare-and-swap and given back when the call returns (by a job of
`bulk()`, as soon as each thread has made its share, see below), so that a
computation of one caller on the team, nested calls on the team included,
uses at most $q$ threads; and its runs are those of `run_upto()` under a mutex
of the team, so that the runs of two teams go on at once, while a run of a
team inside a run of the same team, on its caller or on one of its workers, is
refused at every level of the contracts. A team holds no thread: the teams of
one pool share its workers by the reservations of their runs, and may overlap
in their quotas. On `TBBExecutor` a team is an executor on a `task_arena` of
$q$ threads; `OpenMPExecutor` and `FastFlowExecutor`, whose teams of threads
are fixed when a region or a farm starts, model neither concept.

```cpp
// declarations of <ADS/parallel/ThreadPool.h>
class ThreadPool
{
 public:
 template< class F >
 bool try_run( std::size_t p , F && f , std::stop_token token = {} );
 template< class F >
 std::size_t run_upto( std::size_t p , F && f ,
                       RunFallback how = RunFallback::alone ,
                       std::stop_token token = {} );
 Team split( std::size_t q );
 };
```

```cpp
ADS::ThreadPool pool( 8 );
ADS::ThreadPool::Team a = pool.split( 4 ) , b = pool.split( 4 );
std::atomic< int > calls{ 0 };
auto call = [ & ]( std::size_t , std::size_t ) { ++calls; };
// two runs at once, each of width 3, or 1 if the workers are taken
pool.invoke( [ & ] { a.run_upto( 3 , call ); } ,
             [ & ] { b.run_upto( 3 , call ); } );
```

<span id="lem-25-41"></span>**Lemma 25.41.** *Let the calls of every run not
wait for a call that has not begun except through the run itself, and let the
tasks of the jobs nested in them not wait for a call that has not begun. Then
(i) every run admitted by `try_run()` or `run_upto()` of a pool or of a team
has its $p$ calls begun, each on its own thread, even while the others wait;
(ii) every `run()` of a team returns, provided that its calls return when the
calls of the run that they wait for have begun; and (iii) the waits of the
teams add no cycle to the waits among the threads, so that the rules of
[§25.3](25-parallel.md#sec-25-3) still exclude a deadlock.*

*Proof.* An admission gives a call only to a worker whose state it has turned
from idle, i.e., to a worker in its loop that holds no call and no task, and
the worker takes nothing else before the call, since it takes a task or a
call of `run()` only from the state idle and gives back a task stolen in the
meantime; the caller makes $f( 0 )$; hence (i), each worker being woken by
the event count of the pool. For (ii), a `run()` of a team waits for the mutex
of the team and for $p - 1$ idle workers only on a thread that holds nothing
of any pool, i.e., no place of a pool, no call of a run of a team and no
scope that holds it, and it waits for nothing else before it is admitted. No
call of a computation of a pool, therefore, waits for that thread: were the
thread inside a call, or the caller of a run of a team, it would not wait; a
held thread does not wait either. The mutex of the team is released by the
run that holds it, which returns by (i) and by the hypothesis, and a worker is
idle in its loop whenever it holds no task and no call, which happens once
the computations that hold it return, i.e., computations that do not wait
for the waiting thread; hence it is admitted. For (iii), a thread that waits
for the mutex of a team or for idle workers holds nothing that another thread
may wait for, so that it closes no cycle; a thread that holds something of a
pool never waits for them, and is refused instead; the lock of the claims is
held for one pass over the workers, without any wait or call of the user;
and a run of a team inside a run of the same team, which would wait for
itself, is refused. $\square$

Of course, a team bounds the threads of a caller, not the workers of its runs:
$p - 1$ workers are reserved from the whole pool, and two teams whose runs
together ask for more workers than the pool has are admitted one after the
other (by `run()`) or one at width 1 (by `run_upto()`). The width is fixed
when the run is admitted: a run of width 1 does not grow when workers return.

`ContextExecutor<E>` of `ContextExecutor.h` (since 0.2.0) is a decorator, an
executor around any executor `E`, which carries a context from the frame that
hands a task to the task. The context is the stack of the scopes, whole for
`bulk()`, `invoke()` and `run()`, whose frame outlives their calls, and its top
only for a task of a group, which may outlive its frame; and an opaque handle,
which the hooks of the client capture when the task is handed and restore
around its body, putting back the handle that the thread had before. ADS never
reads the handle; a task stolen by a thread that waits inside a call of
another context sees its own context, and the thread finds its own again
after the task, also when the task throws.

```cpp
// declarations of <ADS/parallel/ContextExecutor.h>
struct ContextHooks
{
 void * ( *capture )( void * user ) noexcept = nullptr;
 void * ( *restore )( void * user , void * h ) noexcept = nullptr;
 void * user = nullptr;
 };
template< Executor E >
class ContextExecutor
{
 public:
 explicit ContextExecutor( E & e , ContextHooks h = {} ) noexcept;
 E & inner( void ) const noexcept;
 };
```

The decorator models the concepts that `E` models (`TaskExecutor`,
`WorkerExecutor`, `GangExecutor`), and adds a constant number of steps per
task, i.e., one copy of the context when it is handed and two calls of the
hooks around its body: as counted by callgrind on empty calls, 11
instructions per call of a `bulk()` without hooks and 28 with them, about
70 and 100 per task of a group, whose closure holds the context; a pool
with no team, scope or decorator keeps the cost of its `bulk()` and
`run()` within 1 %.

Since 0.2.0 the waits of `ThreadPool` may also be *isolated*, as those of a
group are ([§25.16](25-parallel.md#sec-25-16)). By default a thread that waits
in `bulk()`, in `invoke()` or in a run steals any task of the pool, which keeps
its processor busy but may run, below the wait, a call of another computation;
if the waiting thread holds a lock that such a call asks for (e.g., the lock of
a part of a model that a parallel loop of the client updates), the thread waits
for itself. An `IsolationScope` of `Executor.h` marks the running thread, for
the time of the object, as a thread whose waits steal nothing: in the scope,
the caller of a job makes the calls that it claims and then waits for the
places taken by the other threads by pauses alone, the caller of `invoke()`
makes $f$, and $g$ if nobody took it, and the caller of a run makes
$f( 0 )$. The mark is a state of the thread (in `ADS::runtime` with
`ADS_SHARED_RUNTIME`), seen by every call made on the thread in the scope, its
own calls of a job included, so that their nested waits are isolated as well,
and by no call that another thread makes. On `TBBExecutor` the waits of
`bulk()` and `invoke()` in the scope are those of `this_task_arena::isolate()`
of oneTBB ([Voss, Asenjo and Reinders 2019](Z-bibliography.md#ref-voss2019)),
which may also run the tasks spawned by the calls of the job; an
`OpenMPExecutor`, whose points of scheduling run any task of its team, ignores
the scope. Isolation is not the default, since the help of a wait is worth its
throughput when no lock is held across it: the scope costs two stores to a
variable of the thread, and a wait in it saves the steals instead of making
them (as counted by callgrind on empty calls, 2 instructions more per
`bulk()` of two calls on a pool of two threads).

```cpp
// declarations of <ADS/parallel/Executor.h>
class IsolationScope
{
 public:
 IsolationScope( void ) noexcept;
 static bool active( void ) noexcept;
 };
template< class F >
decltype( auto ) isolate( F && f );
```

```cpp
ADS::ThreadPool pool( 4 );
std::mutex m;
std::vector< int > v( 64 , 0 );
{
 std::lock_guard< std::mutex > held( m );  // a lock held across the loop
 const ADS::IsolationScope scope;          // no task of another loop here
 pool.bulk( 64 , [ & ]( std::size_t i ) { v[ i ] = int( i ); } );
 }
```

<span id="lem-25-42"></span>**Lemma 25.42.** *Let the calls of the jobs and
of the runs return once their own waits return. Then, in an `IsolationScope`,
a thread that waits in `bulk()`, `invoke()`, `run()`, `try_run()` or
`run_upto()` of a `ThreadPool` or of one of its teams makes, below that wait,
only calls of the job, of `invoke()` or of the run that it waits for (and the
tasks of the groups that those calls wait for), and the wait returns, as it
does out of the scope.*

*Proof.* Out of a scope, a thread runs a task of another computation only in
`help()`, which the loops of the waits call between their pauses; in a scope
the four loops (that of a job, of `invoke()`, of `run()` and of an admitted
run) read the mark of the thread once and then only pause, and `help()` is
the only place where a wait takes a task from a deque or a seat from the
board. Before its loop, the thread makes only the calls that it claims from its
own job, or $f$ and $g$ of its own `invoke()`, or $f( 0 )$ of its own run, and
a wait of a group makes only the tasks of the group (Lemma 25.40); this is the
first part. For the second, the places of a job that other threads took, the
stolen $g$ and the calls of a run are made by threads that the waiting one
does not block, since it holds no place of theirs and makes no task while it
pauses; their calls return once their own waits return, which happens by
induction on the depth of the nesting of the waits, as out of a scope; and
the counts that the loops read ($\mathit{out}$, the flag of $g$, the calls of
the run returned) reach their final values when those calls return.
$\square$

The lemma excludes a cycle through a lock of the client only below the wait,
on the waiting thread; a call of the job that another thread makes and that
asks for a lock held by the caller still waits for it, as it would in any
executor. Of course, a thread in a scope makes nothing while it waits, so that
a job of $n$ calls on $p$ threads whose places are all taken ends with the
caller idle for the last calls of the others, and the bound of [Lemma
25.4](25-parallel.md#lem-25-4) holds with the cost of the steals of the
caller replaced by its pauses.

Teams nest since 0.2.0: `Team::split( q )` (or the constructor `Team( parent ,
q )`) makes a team of at most $q$ threads of a team, which takes each of its
tokens also from that team and from every team above it, so that the jobs of
the teams made from a team $T$ use together at most the quota of $T$, and those
of $T$ count in the quota of the team above $T$. Each team keeps the count of
its tokens out, and a call that wants $h$ tokens takes what it can on its own
team and asks the team above for as many, giving back on its own team the
tokens that the team above did not grant; a token comes back to every team of
the path at once. A team made from a team is thus the tree of counters of a
client that splits its threads among nested computations, with the counters
in ADS, and its `concurrency()` is its own quota, while the threads that it
gets at a given moment depend on the tokens that its ancestors have left.

The tokens of a job of a team also come back sooner than before: a thread that
runs a place of the job gives back its token as soon as it has made its share
of the calls (before the decrement of $\mathit{out}$, its last access to the
job), so that a sibling computation of the team that starts meanwhile finds
it; and the caller of the job, after each claim, publishes more places of the
job if tokens of the team are free and calls are left, up to $q - 1$ places
not returned, by adding seats to the board if the job holds it (a
compare-and-swap on the word, whose number of publication does not change) and
otherwise by pushing tokens on its deque, above the tokens of the job not
stolen. Hence a running `bulk()` of a team widens when another computation of
the team returns its tokens. A job of a team is made also with no token, by a
caller that holds a slot of the pool (a call or a task of the pool, which
enters the pool without waiting for a mutex, [§25.3](25-parallel.md#sec-25-3)),
so that it may widen later, while a caller outside the pool that finds no token
free makes the calls alone, as before. The places of a job still enter its
deque only above its own tokens, and the seats of the board belong to the
publication that the caller holds, so that
[Lemma 25.3](25-parallel.md#lem-25-3) holds as it is; the claims of a job of a
team follow the guided schedule on the $\min\{ q , n \}$ threads that it may
reach, i.e., on its $h + 1$ threads when it has all the tokens of its team.

A group of a team (`Team::task_group`) makes its tasks on the threads of the
team alone. Its tasks wait in a list of the group, as on the pool, but no
worker looks for them there: `run( f )`, once the task is in the list, takes a
token of the team (and of the teams above it) if one is free, and hands the
pool a *carrier*, a task of a hidden group of the pool that holds the token,
which a worker idle in its loop takes as it takes the tasks of a group of the
pool. A carrier makes the tasks of the list until none is left, then gives back
its token and looks at the list once more, taking a token again if a task has
come meanwhile ([Algorithm 25.44](25-parallel.md#alg-25-44)); the thread that
waits for the group, which holds no token, makes the tasks left in the list,
and only those.

<span id="alg-25-44"></span>**Algorithm 25.44.** A group of tasks on a team
$T$ of a `ThreadPool`: `run()` and the carrier of the tasks; $L_g$ the tasks of
the group $g$ to make and $C$ the hidden group of its carriers.

--8<-- "generated/ThreadPool-runInTeamGroup.pseudo.md"

<span id="lem-25-43"></span>**Lemma 25.43.** *(i) At any time, the threads
that make calls of the jobs of a team $T$, tasks of its groups and calls of
`invoke()` on it, besides the callers of those operations, are at most the
tokens of $T$ out, hence at most $q_T - 1$, and the same holds for $T$
together with the teams made from it. (ii) A group of a team satisfies
[Lemma 25.40](25-parallel.md#lem-25-40) under its hypotheses, and a task
handed to it while a token of the team is free, or while a carrier of the
group has not given back its token, is made by a worker or by the thread that
waits.*

*Proof.* A place of a job and a carrier exist only with a token taken from
every team of the path, a token comes back only after the last call or task
that it allowed has returned (a place gives it back after its share, a carrier
after its last look at the list), and the counts of the teams change only by
these takings and returns; a team takes for its descendants exactly what they
hold, and gives back on its own count what its ancestors refuse. Hence (i).
For (ii), a task is taken out of $L_g$ under the lock of the group, by a
carrier or by the waiting thread, and made once; the waiting thread makes the
tasks left, as on the pool, so that the proof of [Lemma
25.40](25-parallel.md#lem-25-40) applies with the carriers as the threads of
the executor. Let a task $t$ be appended while every carrier of $g$ is at its
last look: a carrier gives back its token, then reads $L_g$ under the lock;
if it reads $L_g$ after the append, it sees $t$ and takes a token again,
which is free unless another computation of the team took it; otherwise its
return of the token happens before the append, under the same lock, and the
token is free for the `run()` of $t$, which takes it after the append.
$\square$

The lemma does not promise that a task is begun while the tokens of the team
are all held by its jobs: such a task waits for a carrier of the group, or for
the thread that waits, which makes it. A task costs, besides those of a group
of the pool, a carrier when a token is free, i.e., about 1360 instructions
more per task on empty tasks (as counted by callgrind on a team of two
threads, against about 6500 for a task of a group of the pool),
and the memory of the carriers made comes back at each `wait()`.

Finally, `hold( k , f )` of `ThreadPool` and of a team runs the call
$f( w )$ while $w - 1$ workers of the pool, $w \le k$, are *parked*: a fourth
state of a worker, beside busy, idle and held, which an admission of `hold()`
gives by a compare-and-swap from idle, under the lock of the claims, to at
most $k - 1$ idle workers, and in which the worker sleeps on the event count
of the pool and takes no task, no seat and no call of a run, until the end of
`hold()` (also by an exception of $f$) turns $w - 1$ parked workers back to
idle and wakes them. The call $f$ starts a runtime with threads of its own,
e.g., a solver that runs its own threads or a region of OpenMP, with width
$w$, so that the pool and that runtime together keep about the threads of the
pool, while `hold()` never waits for a worker nor for a mutex, and grants fewer
workers when fewer are idle. On a team, the workers parked are also tokens of
the team, and of the teams above it, taken for the time of $f$, so that $w \le
\min\{ k , q \}$ and the jobs of the team give out fewer tokens meanwhile.

```cpp
// declarations of <ADS/parallel/ThreadPool.h>
class ThreadPool
{
 public:
 template< class F >
 std::invoke_result_t< F & , std::size_t > hold( std::size_t k , F && f );
 };
```

<span id="lem-25-44"></span>**Lemma 25.44.** *A call of `hold()` waits for no
thread, takes only the lock of the claims, which it holds for one pass over
the workers without any wait or call of the user, and leaves every worker that
it parked idle when it returns; a worker parked makes no task and no call
until then, and an admission of a run counts it as not idle, so that the
rules of [§25.3](25-parallel.md#sec-25-3) and [Lemma
25.41](25-parallel.md#lem-25-41) still exclude a deadlock.*

*Proof.* A worker leaves the state idle only by a compare-and-swap, its own
(to busy) or that of an admission (to held, or to parked), so that a worker
parked was idle, held no task and no call, and is parked by one `hold()`; it
takes a task, a seat or a call only from the state idle, and while parked it
only sleeps. The end of `hold()` turns back to idle as many parked workers as
it parked, by compare-and-swaps from parked under the same lock, and the
parked workers are alike, hence each `hold()` returns its own count, and none
is left parked once every `hold()` has returned. Since `hold()` takes only the
lock of the claims, which the admissions also hold for one pass and without
waiting, it adds to a chain of waits at most one link at its end, as in the
proof of [Lemma 25.41](25-parallel.md#lem-25-41); a run that needs the parked
workers waits for them (by `run()` on a thread that holds nothing) or is
refused, until $f$ returns, and $f$ waits for no call of the pool through
`hold()`. $\square$

Of course, `hold()` bounds only the workers of the pool: the threads that $f$
starts are outside it, and a thread of that runtime that calls back into the
pool enters as any thread outside the pool does, one at a time on the slot of
the $p$-th; and a `run()` with all the threads of the pool called meanwhile
waits for the end of $f$.

## 25.18 Discussion and references {#sec-25-18}

The model of work and depth and the greedy bound go back to [Graham
1969](Z-bibliography.md#ref-graham1969) and [Brent
1974](Z-bibliography.md#ref-brent1974); the scheduling by work stealing and its
bound are those of [Blumofe and Leiserson
1999](Z-bibliography.md#ref-blumofe1999), engineered in Cilk ([Frigo, Leiserson
and Randall 1998](Z-bibliography.md#ref-frigo1998)) and on the deque of [Chase
and Lev 2005](Z-bibliography.md#ref-chase2005), and the waiting that works
descends from the leapfrogging of [Wagner and Calder
1993](Z-bibliography.md#ref-wagner1993), though our join steals from any
deque rather than from the thief alone. In our
pool, the jobs of `bulk()` give out one seat or token per thread instead of
splitting a range recursively, which trades the logarithmic spread of the
tasks of a recursive split for a job that allocates nothing. [Lemma
25.4](25-parallel.md#lem-25-4) shows that the price is a startup linear in $p$,
which matters (arguably) only for loops of a few blocks per thread. The groups
of tasks of [§25.16](25-parallel.md#sec-25-16) follow the `task_group` of
oneTBB, and the isolation of its waits ([Voss, Asenjo and Reinders
2019](Z-bibliography.md#ref-voss2019)), and add `wait_any()`, which it lacks;
their tasks are begun in the order in which they are handed to the group, as
the tasks that oneTBB enqueues rather than those that it spawns, since a caller
that waits for the first result wants the oldest task begun first. The scan by
decoupled look-back is that of [Merrill and Garland
2016a](Z-bibliography.md#ref-merrill2016a), written there for the graphics
cards, against the two passes of [Blelloch
1990](Z-bibliography.md#ref-blelloch1990). Our parallel merge rests on the
multisequence selection of [Varman et al.
1991](Z-bibliography.md#ref-varman1991), as in the MCSTL ([Singler, Sanders and
Putze 2007](Z-bibliography.md#ref-singler2007)). Our sorts follow the super
scalar samplesort of [Sanders and Winkel
2004](Z-bibliography.md#ref-sanders2004) and the engineering of IPS4o and
IPS2Ra ([Axtmann et al. 2022](Z-bibliography.md#ref-axtmann2022)); the latter,
however, sorts in place, while the sorts of the library distribute through a
buffer kept between the calls. Their learned classifier is that of [Kristo et
al. 2020](Z-bibliography.md#ref-kristo2020). Our product of a sparse matrix by
a vector cuts the merge path of [Merrill and Garland
2016b](Z-bibliography.md#ref-merrill2016b) at whole rows, which keeps the
results bit for bit at the price of the balance on matrices with very long
rows. The direction-optimizing visit is that of [Beamer, Asanović and Patterson
2012](Z-bibliography.md#ref-beamer2012), with the queue buffers, the degrees
kept in the words of the nodes not reached and the bitmaps of the GAP benchmark
suite ([Beamer, Asanović and Patterson
2015](Z-bibliography.md#ref-beamer2015)); Ligra ([Shun and Blelloch
2013](Z-bibliography.md#ref-shun2013)) and GBBS ([Dhulipala, Blelloch and Shun
2021](Z-bibliography.md#ref-dhulipala2021)) generalize the two directions to
the sparse and dense maps of the edges of any frontier. On the graphs of large
diameter (e.g., the road networks), where the levels are many and small and the
barrier of each level dominates, the vertical granularity control of [Wang,
Dong, Gu and Sun 2023](Z-bibliography.md#ref-wang2023) lets each node of a
frontier visit a few levels on its own thread, at the price of distances that
are lowered more than once; we have not adopted it, since our visit is
level-synchronous. The components follow Afforest ([Sutton, Ben-Nun and Barak
2018](Z-bibliography.md#ref-sutton2018)) on the hooks of [Shiloach and Vishkin
1982](Z-bibliography.md#ref-shiloach1982), and the LCP array combines the
permuted array of [Kärkkäinen, Manzini and Puglisi
2009](Z-bibliography.md#ref-karkkainen2009) with the scan of [Kasai et al.
2001](Z-bibliography.md#ref-kasai2001). The primitives on sequences are those
of ParlayLib ([Blelloch, Anderson and Dhulipala
2020](Z-bibliography.md#ref-blelloch2020)), with the semisort of [Gu, Shun, Sun
and Blelloch 2015](Z-bibliography.md#ref-gu2015) replaced by a radix sort of
the hashes; the suffix array is the prefix doubling of [Manber and Myers
1993](Z-bibliography.md#ref-manber1993) with the discarding of [Dementiev et
al. 2008](Z-bibliography.md#ref-dementiev2008sa), as in PBBS ([Shun et al.
2012](Z-bibliography.md#ref-shun2012)), and its packing of the alphabet is that
of the distributed constructions of [Kurpicz, Mehnert, Sanders and Schimek
2024](Z-bibliography.md#ref-kurpicz2024) and [Haag, Kurpicz, Sanders and
Schimek 2025](Z-bibliography.md#ref-haag2025), which sort the suffixes by words
of packed characters (by prefix doubling and by DCX) on machines with
distributed memory.

The deterministic reservations are those of [Blelloch, Fineman, Gibbons and
Shun 2012](Z-bibliography.md#ref-blelloch2012a), and the analysis of the greedy
algorithms in a random order is that of [Blelloch, Fineman and Shun
2012](Z-bibliography.md#ref-blelloch2012b) and [Fischer and Noever
2018](Z-bibliography.md#ref-fischer2018). [Shun et al.
2015](Z-bibliography.md#ref-shun2015) extend it to the random permutation and
to the contraction of lists and trees. Furthermore, the phase-parallel
framework of [Shen, Wan, Gu and Sun 2022](Z-bibliography.md#ref-shen2022)
generalizes the scheme to the loops whose dependences are not conflicts on
places (e.g., the longest increasing subsequence). For the greedy algorithms on
graphs the reservations remain the method of the benchmark suites PBBS
([Anderson et al. 2022](Z-bibliography.md#ref-anderson2022)) and GBBS
([Dhulipala, Blelloch and Shun 2021](Z-bibliography.md#ref-dhulipala2021)), and
filter-Kruskal is that of [Osipov, Sanders and Singler
2009](Z-bibliography.md#ref-osipov2009). The $\Delta$-stepping is that of
[Meyer and Sanders 2003](Z-bibliography.md#ref-meyer2003) as implemented in the
GAP benchmark suite ([Beamer, Asanović and Patterson
2015](Z-bibliography.md#ref-beamer2015)), with the bucketing of Julienne
([Dhulipala, Blelloch and Shun 2017](Z-bibliography.md#ref-dhulipala2017)) and
the fusion of the buckets of GraphIt ([Zhang et al.
2020](Z-bibliography.md#ref-zhang2020)); the $\rho$-stepping is that of [Dong,
Gu, Sun and Zhang 2021](Z-bibliography.md#ref-dong2021). Our runtime of the
workers borrows from FastFlow ([Aldinucci et al.
2017](Z-bibliography.md#ref-aldinucci2017)) the mesh of single-producer queues
and the farm with feedback, and the counter of the mailbox is the deficit
counting of [Dijkstra and Scholten 1980](Z-bibliography.md#ref-dijkstra1980)
summed in one word, which the waves of [Mattern
1987](Z-bibliography.md#ref-mattern1987) replace across processes (cf. the next
chapter). Finally, we leave the comparisons between the executors, the families
of channels and the sorts, which this chapter describes without figures, to the
benchmark campaign of the appendix on the benchmarks.

## 25.19 Exercises {#sec-25-19}

Each exercise names the test of the library that solves it (run it with
`ctest -R <name>`).

1. Write the executor of the calling thread alone and check that the
   parallel algorithms give on it the results they give on a pool, also for
   empty and nested calls and for calls that throw. Test:
   `engineered_parallel.parallel-executors`.
2. Cut a loop into blocks that do not depend on the number of threads, and
   show that a reduction of doubles by blocks gives the same result on all
   the executors; then write the inclusive and exclusive scans by decoupled
   look-back and prove that they end on an executor that runs its calls in
   order. Test: `engineered_parallel.parallel-patterns`.
3. Pack, filter and flatten vectors, count keys, distribute and sort by
   integer keys stably, semisort by the hashes of the keys, and permute at
   random, with results that do not depend on the executor. Tests:
   `engineered_parallel.parallel-pack-flatten`,
   `engineered_parallel.parallel-integer-sort`,
   `engineered_parallel.parallel-semisort-shuffle`.
4. Run $p$ long-lived workers at the same time on $p$ distinct threads,
   also when they start nested jobs, and tell each worker whether it runs
   on the caller. Tests: `engineered_runtime.worker-run`,
   `engineered_runtime.run-caller`.
5. Give each executor a lock with `try_lock()` that never waits. Test:
   `engineered_runtime.worker-locks`.
6. Run `bulk()` on FastFlow with fewer indices than workers, and with a
   number of indices that changes from one call to the next, without the
   barrier of FastFlow hanging. Tests:
   `engineered_runtime.fastflow-bulk-sizes`,
   `engineered_runtime.fastflow-loops`.
7. Bind the workers of a pool to the processors given to the process, in
   their order, and leave the thread of the caller as it was. Test:
   `engineered_search.affinity`.
8. Find the split of $k$ sorted ranges at the rank $r$ of their stable
   merge in $O( k ( \log N + \log k ) \log N )$ comparisons, and merge the
   ranges in parallel. Test: `engineered_parallel.parallel-merge`.
9. Sort a vector in parallel by a stable distribution into buckets (the
   stable sort with the same result as the sequential one, the other with
   an order of the equivalent items that depends on the threads), on inputs
   already sorted, in few runs, with few distinct keys and with many; then
   distribute the numbers by a model of their distribution function. Tests:
   `engineered_parallel.parallel-sort`,
   `engineered_parallel.learned-parallel-sort`.
10. Multiply a sparse matrix by a vector and two dense matrices in parallel,
    with the results of the sequential products bit for bit, whatever the
    contraction of the compiler. Tests: `engineered_parallel.parallel-numeric`,
    `engineered_parallel.parallel-numeric-fma`.
11. Visit a graph in breadth in both directions, and label the connected
    components with their least nodes by the sampling of Afforest. Test:
    `engineered_parallel.parallel-graph`.
12. Compute the LCP array of a text in parallel from its permuted array.
    Test: `engineered_parallel.parallel-lcp`.
13. Build the suffix array of a text in parallel by the prefix doubling,
    with the array of SA-IS on every executor, on texts of one symbol, of
    Fibonacci and with long repeats. Test:
    `engineered_parallel.parallel-suffix-array`.
14. Run a loop of dependent iterations by deterministic reservations, with
    the result of the sequential loop on all the executors. Test:
    `engineered_speculative.speculative-for`.
15. Compute in parallel the forest of Kruskal, of filter-Kruskal and of the
    greedy algorithm in the order of the edges, and the greedy maximal
    independent set and maximal matching in a given order. Tests:
    `engineered_speculative.parallel-kruskal`,
    `engineered_speculative.parallel-mis-matching`.
16. Compute the distances of the algorithm of Dijkstra by the
    $\Delta$-stepping and by the $\rho$-stepping. Test:
    `engineered_parallel.parallel-stepping`.
17. Realize the four families of channels between workers with one
    interface. Test: `engineered_runtime.channels`.
18. Write the farm with feedback on the workers of any executor, with the
    indices of the master and of the workers on fixed threads, and stop it
    from the master. Tests: `engineered_runtime.feedback-farm`,
    `engineered_runtime.farm-indices`.
19. Detect the termination of a computation by messages with one shared
    counter, with sends that never wait on bounded queues, and stop it with
    each message handed exactly once. Tests:
    `engineered_runtime.mailbox-termination`,
    `engineered_runtime.mailbox-full`, `engineered_runtime.mailbox-stop`,
    `engineered_runtime.owner-of`.
20. Hand a group of tasks its tasks one at a time, from its own tasks too,
    return each task once as it ends, stop the tasks not begun, throw again
    the first exception, and refuse a wait inside a task of the group,
    whose wait makes no task of another group. Tests:
    `engineered_runtime.task-group`, `engineered_runtime.task-group-wait-any`,
    `engineered_runtime.task-group-cancel`,
    `engineered_runtime.task-group-exceptions`,
    `engineered_runtime.task-group-isolation`.
21. Split a pool into teams of $q$ threads whose runs go on at once, admit
    a run only when its workers are idle, at its whole width or at width 1,
    refuse a run of a team inside a run of the same team, and carry the
    scopes of the client and an opaque handle from the frame that hands a
    task to the task. Tests: `engineered_runtime.team-quota`,
    `engineered_runtime.team-runs-together`,
    `engineered_runtime.team-run-nested`, `engineered_runtime.try-run`,
    `engineered_runtime.context-scope-held`,
    `engineered_runtime.context-executor`.
