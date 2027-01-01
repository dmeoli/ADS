# 9. Priority queues {#ch-9}

[Source: `include/ADS/priority/PriorityQueue.h`, `QueueCustomization.h`,
`ListPriorityQueue.h`, `TreePriorityQueue.h`, `HeapPriorityQueue.h`,
`DaryHeap.h`, `IndexedDaryHeap.h`, `IndexedHeapPair.h`,
`LinkedHeapPriorityQueue.h`, `MeldableHeap.h`,
`FibonacciHeapPriorityQueue.h`, `PairingHeap.h`, `RadixHeap.h`,
`DialQueue.h`, `BucketQueue.h`, `MinMaxHeap.h`, `LoserTree.h`,
`MultiwayMerge.h`, `SequenceHeap.h`, `WorkingSetHeap.h`, `OrderKey.h`]

We are concerned in this chapter with the *priority queue*, i.e., a multiset of
items, each with a priority taken from a totally ordered set, from which the
item of least priority is read and removed, while new items come in at any time
and, in some realizations, the priority of an item already in the queue may be
lowered. A computation needs one when it must always proceed from the "most
urgent" of a set of candidates that changes as it proceeds, as with the nodes
of a graph in the algorithms of Dijkstra and Prim (cf. [chapter
14](14-graph.md#ch-14)), the events of a simulation in the order of their
times, the open nodes of a best-first search, or the first items of $k$ sorted
sequences in a merge. In `ADS/priority` we realize it on lists and on a
balanced search tree ([§9.2](09-priority.md#sec-9-2)), on the heap in a vector,
with two or with $d$ children per node ([§9.3](09-priority.md#sec-9-3) and
[§9.4](09-priority.md#sec-9-4)), on heaps whose items are named by an index or
linked by pointers ([§9.5](09-priority.md#sec-9-5)), and on three heaps of
trees whose bounds are amortized or expected: the randomized meldable heap
([§9.6](09-priority.md#sec-9-6)), the Fibonacci heap
([§9.7](09-priority.md#sec-9-7)) and the pairing heap
([§9.8](09-priority.md#sec-9-8)). We then treat the queues whose keys are small
integers that never go below the last one extracted
([§9.9](09-priority.md#sec-9-9)), the queues that give both the least and the
greatest item ([§9.10](09-priority.md#sec-9-10)), the merge of $k$ sorted
sequences by a tournament ([§9.11](09-priority.md#sec-9-11)), and a priority
queue built for the caches of a real machine
([§9.12](09-priority.md#sec-9-12)) and a heap whose deletions cost the
logarithm of the number of the insertions made since that of the item deleted,
on which the algorithm of Dijkstra is universally optimal
([§9.13](09-priority.md#sec-9-13)), and [§9.14](09-priority.md#sec-9-14)
compares the realizations on what each one is meant for. Our first two heaps,
the binary heap and the meldable heap, follow [Morin 2013, chapter
10](Z-bibliography.md#ref-morin-cpp) section by section, with all the exercises
of that chapter, and the heaps with decrease-key follow [Montresor 2025, §10.1
and §11.5](Z-bibliography.md#ref-montresor2025). In the sets of
[§1.9](01-introduction.md#sec-1-9), `FibonacciHeapPriorityQueue.h`,
`HeapPriorityQueue.h`, `ListPriorityQueue.h`, `LoserTree.h`, `MeldableHeap.h`,
`PriorityQueue.h` (the concepts of the book) and `TreePriorityQueue.h` are base
and the other headers of this chapter are advanced, among them
`QueueCustomization.h` (the customization points of the queues, which
`PriorityQueue.h` includes).

## 9.1 The interface {#sec-9-1}

The PRIORITYQUEUE of [Montresor 2025,
§10.1](Z-bibliography.md#ref-montresor2025) holds a multiset of $n$ items,
each item $x$ with a priority $p( x )$, and has five operations:
`insert( x , p )` adds the item $x$ with the priority $p$ and returns a
*handle* $y$ of it (a cell, a node, an index: what the realization needs to
find the item again), `min()` reads an item of least priority, `deleteMin()`
removes it and returns it, `empty()` is true when there is no item, and
`decrease( y , p )` lowers to $p$ the priority of the item of the handle $y$.
Writing $Q$ for the multiset of the pairs $( x , p( x ) )$, their meaning is
fixed by

$$
p( \mathrm{min}( Q ) ) = \min_{( x , q ) \in Q} q , \qquad
\mathrm{deleteMin}( Q ) = Q \setminus \{ ( \mathrm{min}( Q ) , p(
\mathrm{min}( Q ) ) ) \} , \tag{9.1}
$$

together with $\mathrm{insert}( Q , x , p ) = Q \cup \{ ( x , p ) \}$ and with
$\mathrm{decrease}( y , p )$ replacing the pair of the item of $y$ by
$( x , p )$ under the precondition $p \le p( x )$; `min()` and `deleteMin()`
are undefined on the empty queue. Items of equal priority leave in no given
order unless a realization fixes one (only the merges of
[§9.11](09-priority.md#sec-9-11) and the bucket queue of
[§9.9](09-priority.md#sec-9-9) fix one). In `ADS/priority/PriorityQueue.h`,
the concept `AddressablePriorityQueue` requires these operations and the three
types `Item`, `Priority` and `Handle`, and its models are `ListPriorityQueue`,
`TreePriorityQueue`, `HeapPriorityQueue`, `IndexedDaryHeap`,
`FibonacciHeapPriorityQueue` and `PairingHeap`. The concept `PriorityQueue`
drops the handles and `decrease()`, and reads the queue through the
customization points `queue_insert()`, `queue_min()` and `queue_deleteMin()`
of `ADS/priority/QueueCustomization.h` (which `PriorityQueue.h` includes),
which call the members of the book when the queue has them and otherwise the
free functions of the same names found by the lookup of the arguments, and
which also take the spelling of the standard library
([§1.14](01-introduction.md#sec-1-14)), with `queue_item_t< Q >` the type of
its items; hence `LinkedHeapPriorityQueue`, `DaryHeap`, `BucketQueue`,
`DialQueue`, `RadixHeap` and `std::priority_queue` model it as well. The
algorithms that take a priority queue (the shortest paths and the minimum
spanning trees of [chapter 14](14-graph.md#ch-14)) are written once for both
kinds, a decrease being a new insertion on a queue without handles. The
customization points choose their branch when the call is compiled, as in
the pseudocode of `queue_deleteMin()`, the longest of them:

--8<-- "generated/QueueCustomization-deleteMin.pseudo.md"

<span id="lem-9-1"></span>**Lemma 9.1.** *Let $q$ be a queue of a type $Q$.
Then each of `queue_min( q )`, `queue_deleteMin( q )` and
`queue_insert( q , x , a... )` calls one operation of $q$, the first that
is well formed among the member of the book (`min()`, `deleteMin()`,
`insert( x , a... )`), the free function of the same name found by the
lookup of the arguments and the spelling of the standard library
(`top()`; `pop()` if it returns an item, else `top()` and then `pop()`;
`push( x , a... )`), and returns what that operation gives, by value for
`queue_deleteMin()` (an item of `queue_item_t< Q >` in its last two
cases). Also, `queue_decrease( q , h , p )` calls `q.decrease( h , p )` if
$Q$ declares a `Handle`, and otherwise the free function. Hence, on a model of
`AddressablePriorityQueue`, `queue_min()`, `queue_deleteMin()` and
`queue_insert( q , x , p )` are its `min()`, `deleteMin()` and
`insert( x , p )`, and an algorithm written on the customization points has
on it the meaning (9.1) of its operations.*

*Proof.* Each of the four objects of `QueueCustomization.h` tests its
cases by `if constexpr`, in the order above (lines 2, 3 and 5 of the
pseudocode for `queue_deleteMin()`), and instantiates only the branch of
the first case that holds. The free functions are found only by the lookup
of the arguments, since those of the same names in `ADS::detail` are
deleted. A model of `AddressablePriorityQueue` has `min()`, `deleteMin()`
and `insert( x , p )` among the requirements of the concept (cf.
`PriorityQueue.h`), and the first case holds. $\square$

We remark that the lemma gives nothing on a queue whose members do not keep
(9.1) (e.g., a `std::priority_queue` under `std::less`, which gives the
greatest item first): the customization points only read the queue, and
its order is the one it has. The
*priority `Queue`* of [Morin 2013, §10](Z-bibliography.md#ref-morin-cpp) is
the same type without handles and without `decrease()`: `add( x )` and
`remove()`, which the heaps of plain items in this chapter call `push( x )`
and `pop()`, with `top()` for the least item. Thus the realizations with
handles share the interface of the book, e.g., for
`HeapPriorityQueue< T , P >` of capacity $c$ (`capacity()`),

```cpp
// declarations of <ADS/priority/HeapPriorityQueue.h>
template< class T , std::totally_ordered P = int , int D = 2 >
 requires( D >= 2 )
class HeapPriorityQueue
{
 public:
 using Handle = PriorityItem *;
 explicit HeapPriorityQueue( int n );
 bool empty( void ) const;
 int size( void ) const;
 int capacity( void ) const;
 const T & min( void ) const;
 const P & minPriority( void ) const;
 T deleteMin( void );
 Handle insert( const T & x , const P & p );
 void decrease( Handle y , const P & p );
 std::vector< P > priorities( void ) const;
 static int parent( int i );
 static int child( int i , int j );
 };
```

while the heaps of plain items, e.g., `DaryHeap< T , Better , D >`, take the
names of [Morin 2013](Z-bibliography.md#ref-morin-cpp) and of the standard
library:

```cpp
// declarations of <ADS/priority/DaryHeap.h>
template< class T , class Better = std::less< T > , unsigned D = 4 ,
          bool BottomUp = false , class A = HugePageAllocator< T > ,
          class Sh = NoShift >
class DaryHeap
{
 public:
 static constexpr bool shifts = Off::on;
 using Read = std::conditional_t< shifts , T , const T & >;
 using Second = std::conditional_t< shifts , std::optional< T > ,
                                    const T * >;
 using Offset = typename Off::type;
 explicit DaryHeap( Better better = Better() , const A & alloc = A() );
 void push( const T & x );
 void push( T && x );
 Read top( void ) const;
 T pop( void );
 T erase( std::size_t i );
 Second secondTop( void ) const;
 std::vector< T > smallest( std::size_t k ) const;
 bool empty( void ) const;
 std::size_t size( void ) const;
 void reserve( std::size_t n );
 std::size_t bytes( void ) const;
 void clear( void );
 void shift_all( const Offset & delta )
  requires shifts
 { ... }
 const Offset & offset( void ) const
  requires shifts
 { ... }
 template< class P >
 std::size_t drop_if( P pred );
 template< std::input_iterator I , std::sentinel_for< I > S >
 void assign( I first , S last );
 static constexpr std::size_t parent( std::size_t i );
 static constexpr std::size_t child( std::size_t i , std::size_t j );
 };
```

Here `bytes()` (since 0.2.0) gives the memory of the items, in bytes, i.e.,
the vector at its capacity.

For instance, a search A* that keeps its open nodes as triples
$( f , g , v )$ with lazy deletion (the default `std::less` puts the least
triple on top) reads

```cpp
ADS::DaryHeap< std::tuple< long , long , int > > open;  // least f first
open.push( { 9 , 2 , 1 } );
open.push( { 7 , 0 , 0 } );
auto [ f , g , v ] = open.pop();  // f == 7 , v == 0
```

The pairing heap and the Fibonacci heap also declare
`enable_stable_references` true (cf. `Capabilities.h`,
[§1.14](01-introduction.md#sec-1-14)), since their items stay in their
nodes, which the handles point to.

A queue without handles (`DaryHeap`, `MeldableHeap` without its handles,
`MinMaxHeap`, `SequenceHeap` and the queues of integer keys) has no
`decrease()`, and an item whose priority improves is then pushed again, while
its stale copy is skipped when it comes out. This *lazy deletion* keeps up to
$m$ items in the queue for $m$ decreases instead of $n$, but it makes the
items plain values, which can be compared without following a pointer and
moved without updating a handle, and it is what a search on a large graph
typically does. Several of these queues are ordered by a predicate
`better( a , b )`, true if $a$ must come out before $b$, with `std::less`
giving the least item first and `std::greater` the greatest. A queue is
*monotone* if no priority pushed is smaller than the last one extracted,
$\ell$: Dijkstra's algorithm with nonnegative costs is monotone, since the
distance of a node extracted is not smaller than that of the node extracted
before it, and so is the simulation of discrete events, whose events never
schedule others in the past. In [§9.9](09-priority.md#sec-9-9), the monotone
queues use this property to find the minimum without comparisons.

Throughout the chapter, $n$ is the number of items, $d$ (or $D$, as a
parameter of a template) the number of children of a node of a heap, $h$
the height of a heap (the number of its levels less one), $m$ a number of
operations, and $k$ the number of sequences merged. A cost is *amortized*
when it bounds the average over any sequence of operations from the empty
queue, a single operation possibly costing more; we prove such costs by a
potential $\Phi \ge 0$, zero on the empty queue ([Tarjan
1985](Z-bibliography.md#ref-tarjan1985)). [Table 9.1](09-priority.md#tab-9-1)
summarizes the costs. As for the names of the types, each class gives
`Item` and, when it has them, `Priority` and `Handle`. The handle is a
pointer to the `PriorityItem` of `HeapPriorityQueue` or to the `Node` of
the heaps with pointers, the position of a cell in `ListPriorityQueue` and
an integer elsewhere. The queues of integer keys and of indices name their
keys `Key` (and `Bound`, in `IndexedHeapPair`), and their pairs of a key
and an item `Entry`. The other types of the headers (e.g., the `Run` and
the `Group` of `SequenceHeap`, the `Layer`, `Run`, `Runs`, `Cell` and
`Index` of `BucketQueue`, the unsigned word `U` of the radix keys, the
allocator traits of `MeldableHeap`) are private details of the
representations, which we name only where a representation is described.
Finally, every queue with a view has `begin()`, `end()`, `cbegin()`,
`cend()` and the member types of a constant container of the standard
library (`value_type`, `size_type`, `difference_type`, `reference`,
`const_reference`, and `iterator` equal to `const_iterator`). The order of
each view is given with its queue.

<span id="tab-9-1"></span>**Table 9.1.** The realizations of the priority
queues in `ADS/priority` and the costs of their operations ($^*$ amortized,
$^\dagger$ expected, $^\ddagger$ amortized when each layer is filled and then
emptied and the first keys are monotone, plus $\Theta( F )$ in all for the
outer vector, $F$ the largest first key, and $\Theta( G_f )$ for each
filling of a layer $f$ that more than $R = 64$ distinct second keys
$g \ge D = 256$ turn dense, $G_f$ its largest second key, by Lemmas
[9.17](09-priority.md#lem-9-17) and [9.18](09-priority.md#lem-9-18)); $n$ is
the number of items, $d$ the arity of a heap, $W$ the bits of an integer key,
$B$ those of a digit, $N$ the buckets of the window of `DialQueue` and
$\mathit{ws}$ the working set of the item deleted
([§9.13](09-priority.md#sec-9-13)).

| Realization | `min()` | `insert()` | `deleteMin()` | `decrease()` |
|------------------------|----------|---------|--------------|--------------|
| `ListPriorityQueue`, sorted | $O( 1 )$ | $O( n )$ | $O( 1 )$ | $O( n )$ |
| `ListPriorityQueue`, unsorted | $O( n )$ | $O( 1 )$ | $O( n )$ | $O( 1 )$ |
| `TreePriorityQueue` | $O( \log n )$ | $O( \log n )^*$ | $O( \log n )$ | $O( \log n )$ |
| `HeapPriorityQueue`, `IndexedDaryHeap` | $O( 1 )$ | $O( \log_d n )$ ($^*$ for `IndexedDaryHeap`) | $O( d \log_d n )$ | $O( \log_d n )$ |
| `LinkedHeapPriorityQueue` | $O( 1 )$ | $O( \log n )$ | $O( \log n )$ | none |
| `IndexedHeapPair` (key and bound) | $O( 1 )$, both | $O( \log_d n )^*$ | $O( d \log_d n )$ | $O( d \log_d n )$ |
| `DaryHeap` | $O( 1 )$ | $O( \log_d n )^*$ | $O( d \log_d n )$ | none |
| `MeldableHeap` | $O( 1 )$ | $O( \log n )^\dagger$ | $O( \log n )^\dagger$ | none (`erase()` $O( \log n )^\dagger$) |
| `FibonacciHeapPriorityQueue` | $O( 1 )$ | $O( 1 )$ | $O( \log n )^*$ | $O( 1 )^*$ |
| `PairingHeap` (`Aux` false) | $O( 1 )$ | $O( 1 )^*$ with no `decrease()`, $O( 2^{2 \sqrt{\log \log n}} )^*$ otherwise | $O( \log n )^*$ | $O( 2^{2 \sqrt{\log \log n}} )^*$ |
| `WorkingSetHeap` | $O( 1 )$ | $O( 1 )^*$ | $O( 1 + \log \mathit{ws} )^*$ | $O( 1 )^*$ |
| `RadixHeap` (monotone, every item popped) | as `pop()` | $O( 1 )^*$ | $O( W / B + 2^B W / ( 64 B ) )^*$ | none |
| `DialQueue` (monotone, band $C < N$) | as `pop()` | $O( 1 )^*$ | $O( 1 + N / 64 )$ | none |
| `BucketQueue` (two small keys) | $O( 1 )^\ddagger$ | $O( 1 )^\ddagger$ | $O( 1 )^\ddagger$ | none |
| `MinMaxHeap`, `IntervalHeap` | $O( 1 )$, and the max | $O( \log n )^*$ | $O( \log n )^*$, and the max | none |
| `SequenceHeap` (with no compaction, in expectation for the bulk) | $O( 1 )^*$ | $O( \log n )^*$ | $O( \log n )^*$ | none |

Each list pays a scan at one of the two operations, and we may therefore prefer
it only for a few items, or when one operation is much rarer than the other
(e.g., a queue that is filled once and emptied once). A tree has the bounds of
a heap with larger constants, but it also visits the items in order. Usually, a
heap in a vector is the realization of choice; the heaps of trees lower the
cost of `decrease()` or add the merge of two queues, which a heap in a vector
makes in linear time only.

## 9.2 Lists and trees {#sec-9-2}

`ListPriorityQueue` keeps the pairs $( p , x )$ in a doubly linked `List` (cf.
[chapter 2](02-sequence.md#ch-2)), and its third parameter `Sorted` chooses
between the two lists of [Montresor 2025,
§10.1.1](Z-bibliography.md#ref-montresor2025). On the sorted list the least
item is the head, and `min()` and `deleteMin()` cost $O( 1 )$. Instead,
`insert()` scans from the head for the first cell of larger priority and
inserts before it, which keeps the items of equal priority in the order of
their insertions; `decrease()` takes the cell out and inserts it again, both in
$O( n )$ time, and since the item then lies in a new cell it writes the new
position into the handle, which it takes by reference. On the unsorted list
`insert()` puts the new cell at the head and `decrease()` changes the priority
in place, in $O( 1 )$, while `min()` and `deleteMin()` scan the whole list for
the first cell of least priority ([Figure 9.1](09-priority.md#fig-9-1)). In
both, the handle is the position of the cell, which the list keeps valid while
the cell is in it (on the sorted list, until a `decrease()` moves the item and
updates the handle).

![Figure 9.1. The two lists of `ListPriorityQueue` with the pairs (priority, item) (2,a), (5,c), (7,b), (9,d), before and after `insert(e,4)`: the sorted list inserts the new cell (orange) before the first cell of larger priority, the unsorted one at its head; the least item is in violet.](../figures/prio-list.svg){#fig-9-1}

The public members of `ListPriorityQueue` are the following:

```cpp
// declarations of <ADS/priority/ListPriorityQueue.h>
template< class T , std::totally_ordered P = int , bool Sorted = true >
class ListPriorityQueue
{
 public:
 using Handle = typename List< Pair >::Pos;
 bool empty( void ) const;
 int size( void ) const;
 const T & min( void ) const;
 T deleteMin( void );
 Handle insert( const T & x , const P & p );
 void decrease( Handle & y , const P & p );
 };
```

<span id="alg-9-1"></span>**Algorithm 9.1.** The operations of
`ListPriorityQueue` ([Montresor 2025,
§10.1.1](Z-bibliography.md#ref-montresor2025)); $L$ is the list.

--8<-- "generated/ListPriorityQueue-insert.pseudo.md"

--8<-- "generated/ListPriorityQueue-min.pseudo.md"

--8<-- "generated/ListPriorityQueue-deleteMin.pseudo.md"

--8<-- "generated/ListPriorityQueue-decrease.pseudo.md"

`TreePriorityQueue` keeps the items in a Red-Black tree (cf. [chapter
8](08-tree.md#ch-8)) under the keys $( p , i )$, where $i$ is the number of the
insertion of the item ([Montresor 2025,
§10.1.2](Z-bibliography.md#ref-montresor2025)). Indeed, the number makes the
keys distinct, since a search tree is a dictionary and two items of the same
priority would otherwise collide, and it orders the items of equal priority by
their insertions. Its handle is $i$, and a vector $\mathit{pr}$ of the
priorities by number gives the key under which `decrease()` finds the node,
removes it and inserts it again with the new priority. Since the least item is
the leftmost node and the height of the tree is $O( \log n )$, each operation
takes $O( \log n )$ time (`min()` included, since the tree does not cache its
leftmost node), amortized for `insert()`, which appends to the vector of the
priorities; that vector never shrinks, and holds one priority per insertion.

The public members of `TreePriorityQueue` are the following:

```cpp
// declarations of <ADS/priority/TreePriorityQueue.h>
template< class T , std::totally_ordered P = int >
class TreePriorityQueue
{
 public:
 using Handle = long;
 bool empty( void ) const;
 int size( void ) const;
 const T & min( void ) const;
 T deleteMin( void );
 Handle insert( const T & x , const P & p );
 void decrease( Handle y , const P & p );
 };
```

--8<-- "generated/TreePriorityQueue-insert.pseudo.md"

--8<-- "generated/TreePriorityQueue-deleteMin.pseudo.md"

--8<-- "generated/TreePriorityQueue-decrease.pseudo.md"

Of the realizations of the chapter, only the tree and the sorted list
have a view (i.e., the range `begin()`, `end()` of the standard interface)
that gives the items in increasing order of priority. The views of the
heaps give the items "in no useful order" but for the first.

## 9.3 The binary heap {#sec-9-3}

A *complete* binary tree is one whose levels are full but for the last,
whose nodes are as far to the left as possible. Such a tree needs no
pointer: its nodes can be laid out in a vector by levels, from the root and
from left to right within a level (the breadth-first order), and the
place of a node then determines the places of its parent and of its
children. We name the layout after Eytzinger, who used it in 1590 for
the family trees of the princes of Europe ([Eytzinger
1590](Z-bibliography.md#ref-eytzinger1590); [Morin 2013,
§10.1](Z-bibliography.md#ref-morin-cpp)), and it is shown in
[Figure 9.2](09-priority.md#fig-9-2).

![Figure 9.2. The layout of Eytzinger of a complete binary tree of 15 nodes: the node in the place $i$ of the vector $A$ has its children in the places $2 i + 1$ and $2 i + 2$ (in orange for $i = 1$) and its parent in the place $\lfloor ( i - 1 ) / 2 \rfloor$; the path from the root to the node 1 is in violet.](../figures/prio-eytzinger.svg){#fig-9-2}

<span id="lem-9-2"></span>**Lemma 9.2.** *In the layout of Eytzinger of a
complete $d$-ary tree, the children of the place $i$ are the places
$d i + 1 , \ldots , d i + d$, and the parent of the place $i > 0$ is
$\lfloor ( i - 1 ) / d \rfloor$; for $d = 2$, the left child is $2 i + 1$,
the right one $2 i + 2$ and the parent $\lfloor ( i - 1 ) / 2 \rfloor$.*

*Proof.* In the breadth-first order the children of a node come after
those of the nodes before it. Hence the places before the first child of
$i$ hold the root and the children of the places $0 , \ldots , i - 1$,
i.e., $1 + d i$ places, and the first child of $i$ is the place $d i + 1$,
followed by the others. Conversely, the place $c = d i + j$
with $1 \le j \le d$ gives $\lfloor ( c - 1 ) / d \rfloor = i$, since
$0 \le j - 1 < d$. $\square$

A *heap* is a tree whose nodes are *heap-ordered*: no node has a priority
smaller than that of its parent, and hence the root holds a minimum. In
the binary heap of [Williams 1964](Z-bibliography.md#ref-williams1964), a
complete binary tree in the layout of Eytzinger is heap-ordered. It is
thus a vector $A[ 0 .. n - 1 ]$ with

$$
A[ \lfloor ( i - 1 ) / 2 \rfloor ] \le A[ i ] , \qquad 0 < i < n .
\tag{9.2}
$$

Note that (9.2) is much weaker than the order of a sorted vector: it puts
no constraint on two items neither of which is an ancestor of the other. It can
therefore be restored, after a change, along a single path from the root,
which is short since the tree is complete.

<span id="lem-9-3"></span>**Lemma 9.3.** *A heap of $n \ge 1$ items with
$d$ children per node has height*

$$
h = \lceil \log_d ( ( d - 1 ) n + 1 ) \rceil - 1 , \tag{9.3}
$$

*i.e., $h = \lfloor \log_2 n \rfloor$ for $d = 2$ and
$h = \Theta( \log_d n )$ in general.*

*Proof.* The levels $0 , \ldots , h - 1$ are full and hold
$1 + d + \cdots + d^{h - 1} = ( d^h - 1 ) / ( d - 1 )$ items, fewer than
$n$, while the levels $0 , \ldots , h$, if full, would hold
$( d^{h + 1} - 1 ) / ( d - 1 ) \ge n$ items. Hence
$d^h < ( d - 1 ) n + 1 \le d^{h + 1}$, and taking the logarithms gives
(9.3). For $d = 2$ this reads $2^h \le n < 2^{h + 1}$. $\square$

We can now describe the operations. An item pushed goes to the first free
place, $A[ n ]$, which is a leaf and keeps the tree complete; (9.2) can then
fail only between the new item and its parent, and the item is moved up,
swapping it with its parent while it is smaller ([Figure
9.3](09-priority.md#fig-9-3)). To remove the minimum, the last item $A[ n - 1
]$ is moved to the root, which keeps the tree complete, and is then moved down,
swapping it with the smaller of its children while that child is smaller than
it ([Figure 9.4](09-priority.md#fig-9-4)). [Algorithm
9.2](09-priority.md#alg-9-2) gives both for $d$ children per node as
`HeapPriorityQueue` makes them, the walk down being the `minHeapRestore()` of
[Montresor 2025, §10.1.3](Z-bibliography.md#ref-montresor2025).

![Figure 9.3. `push(6)` on the binary heap 4, 9, 8, 17, 26, 50, 16, 19, 69, 32, 93, 55: the new item enters the leaf $A[ 12 ]$ (orange) and moves up past 50 and 8 (violet), stopping below 4; the tree and the vector before and after the walk.](../figures/prio-heap-push.svg){#fig-9-3}

![Figure 9.4. `pop()` on the heap of [Figure 9.3](09-priority.md#fig-9-3) after `push(6)`: the root 4 is removed and the last leaf 50 takes its place (orange), then moves down past 6 and 8, the smaller child at each level (violet), until its only child 55 is not smaller.](../figures/prio-heap-pop.svg){#fig-9-4}

<span id="alg-9-2"></span>**Algorithm 9.2.** The operations of
`HeapPriorityQueue` ([Montresor 2025,
§10.1.3](Z-bibliography.md#ref-montresor2025)): $H[ 0 .. n - 1 ]$ is the
vector of the items, each of which records its place $\mathit{pos}$.

--8<-- "generated/HeapPriorityQueue-insert.pseudo.md"

--8<-- "generated/HeapPriorityQueue-deleteMin.pseudo.md"

--8<-- "generated/HeapPriorityQueue-decrease.pseudo.md"

<span id="lem-9-4"></span>**Lemma 9.4.** *If (9.2) holds before them,
`insert()`, `decrease()` and `deleteMin()` leave a heap, the first two
after at most $h$ swaps of one comparison each and the third after at most
$h$ swaps of $d$ comparisons each; hence they cost $O( \log_d n )$,
$O( \log_d n )$ and $O( d \log_d n )$ time.*

*Proof.* During the walk up from the place $i$, (9.2) holds everywhere but
possibly between $A[ i ]$ and its parent; moreover, the parent of $i$ is not
larger than the children of $i$, since the item at $i$ is the only one that
changed and it only decreased. A swap of $A[ i ]$ with its larger parent moves
the only violation one level up, and the walk stops at the root or where the
parent is not larger. In the walk down, (9.2) holds everywhere but possibly
between $A[ i ]$ and its children; the smaller child, moved up, is not larger
than its sibling and not smaller than the old parent of $i$, and the violation
moves one level down. A level costs one comparison up and $d$ down ($d - 1$
among the children, one with the item), and there are at most $h$ levels
([Lemma 9.3](09-priority.md#lem-9-3)). $\square$

The handle that `insert()` returns is the item itself, allocated once, which
records its place in the vector; each swap updates the places of the two items
it moves, and thus `decrease()` finds its item in $O( 1 )$ and moves it up as
`insert()` does ([Montresor 2025, exercise
10.6](Z-bibliography.md#ref-montresor2025) for $d > 2$). Beyond the book, the
items come from an `ObjectPool` of the queue (cf. [chapter
5](05-memory.md#ch-5)), which takes back the item of `deleteMin()` for the next
`insert()`, so that an item costs no call to the allocator once the pool has
grown to the largest size of the queue (it takes its blocks, of doubling
sizes, as it grows), and the items in use stay close in memory. As in the book,
the capacity $c$ is fixed when the queue is built, and an `insert()` into a
full queue violates its precondition. Its template takes the item, the priority
and $d$, 2 by default; `priorities()` gives the priorities in the order of the
vector, against which the tests compare the figures of the book.

We can now summarize the binary heap in the form of [Morin 2013, Theorem
10.1](Z-bibliography.md#ref-morin-cpp).

<span id="thm-9-1"></span>**Theorem 9.1.** *A binary heap realizes the
priority queue with `push()` and `pop()` in $O( \log n )$ time and `top()`
in $O( 1 )$; on a vector that doubles when full, any sequence of $m$
pushes and pops from the empty heap spends $O( m )$ time in all the
enlargements.*

*Proof.* The first part is [Lemma 9.4](09-priority.md#lem-9-4) with
$d = 2$. The second is the argument of [Lemma 3.3](03-stack.md#lem-3-3),
since a push adds one place and an enlargement moves the items of a full
vector. $\square$

Since a heap holds its items in a vector, it can be built from $n$ given
items faster than by $n$ pushes: the construction of [Floyd
1964](Z-bibliography.md#ref-floyd1964), the `heapBuild()` of [Montresor
2025, §10.1.4](Z-bibliography.md#ref-montresor2025), takes the items in
any order and moves each internal node down, from the last one to the
root, since the leaves are heaps of one item already. This is the
`assign()` of `DaryHeap` ([§9.4](09-priority.md#sec-9-4)), whose
pseudocode follows, and the first phase of heapsort (cf.
[chapter 12](12-sort.md#ch-12)).

--8<-- "generated/DaryHeap-assign.pseudo.md"

<span id="lem-9-5"></span>**Lemma 9.5.** *The construction of Floyd makes
a heap of $n$ items with $d$ children per node in $O( n )$ time, with at
most $d^2 n / ( d - 1 )$ comparisons, i.e., $4 n$ for $d = 2$.*

*Proof.* When the node $i$ is moved down, its subtrees are heaps, since
their roots have larger places and were moved down before it; the walk
down of [Lemma 9.4](09-priority.md#lem-9-4) then makes the subtree of $i$
a heap. A node of height $j$ (the length of the longest path from it to a
leaf) costs at most $d j$ comparisons. Its subtree is full down to the
depth $j - 1$ below it and has a node at the depth $j$, i.e., it holds at
least $( d^j - 1 ) / ( d - 1 ) + 1 \ge d^j / ( d - 1 )$ nodes, and the
subtrees of the nodes of height $j$ are disjoint; hence at most
$( d - 1 ) n / d^j$ nodes have height $j$, and the comparisons are at
most $\sum_{j \ge 1} d j ( d - 1 ) n / d^{j} = d ( d - 1 ) n \cdot ( 1 /
d ) / ( 1 - 1 / d )^2 = d^2 n / ( d - 1 )$. $\square$

A heap of $n$ items is thus built in linear time, whereas reading the items
of a heap in order costs $\Omega( n \log n )$ comparisons (cf.
[chapter 12](12-sort.md#ch-12)): the order of a heap holds much less
information than that of a sorted vector, which is also why a heap can be
kept up to date with a logarithmic number of comparisons per operation.

Two exercises of [Morin 2013, §10.3](Z-bibliography.md#ref-morin-cpp)
illustrate a binary heap. We solve them in
[Figure 9.5](09-priority.md#fig-9-5) and
[Figure 9.6](09-priority.md#fig-9-6), on the heaps that end
[Figure 9.3](09-priority.md#fig-9-3) and
[Figure 9.4](09-priority.md#fig-9-4).

![Figure 9.5. Exercise 10.1 of Morin: `push(7)` and then `push(3)` on the heap that ends [Figure 9.3](09-priority.md#fig-9-3); 7 enters the place 13 and moves up once, 3 enters the place 14 and moves up to the root, past 7, 6 and 4 (violet the places it passes, orange where it stops).](../figures/prio-heap-ex1.svg){#fig-9-5}

![Figure 9.6. Exercise 10.2 of Morin: the next two `pop()` on the heap that ends [Figure 9.4](09-priority.md#fig-9-4), which remove 6 and 8; the last leaf, 55 and then 93, moves down from the root along the smaller children (violet) to the place in orange.](../figures/prio-heap-ex2.svg){#fig-9-6}

## 9.4 Heaps with d children and plain items {#sec-9-4}

`DaryHeap< T , Better , D , BottomUp >` is the heap of
[§9.3](09-priority.md#sec-9-3) with $D$ children per node, $D = 4$ by default,
whose items are plain values ordered by `better()`, with no handle and no
`decrease()`. Its items are meant to be "small" and to carry their keys (e.g.,
the two costs of a node of a search and a pointer to it), and a comparison
then never follows a pointer. Also, the vector of a large heap is on huge
pages (cf. [chapter 5](05-memory.md#ch-5)), and a walk from the root to a leaf
does not miss the translation buffer at each level. With $D = 2$ it is the
`BinaryHeap` of [Morin 2013, §10.1](Z-bibliography.md#ref-morin-cpp), with any
$D$ it is the `DaryHeap` of [Morin 2013, exercise
10.5](Z-bibliography.md#ref-morin-cpp), and its static functions `parent( i )`
and `child( i , j )` are the formulae of [Lemma 9.2](09-priority.md#lem-9-2),
which solve [Morin 2013, exercise 10.4](Z-bibliography.md#ref-morin-cpp).

--8<-- "generated/DaryHeap-push.pseudo.md"

--8<-- "generated/DaryHeap-pop.pseudo.md"

Our code differs from that of [Morin 2013,
§10.1](Z-bibliography.md#ref-morin-cpp) in three points, each of which usually
saves work on a real machine. First, the walks move a *hole* instead of
swapping the item at each level: the item is kept aside, each step copies one
item into the hole and moves the hole, and the item is written once where the
walk stops, one write per level instead of the three of a swap. Second, the
item travels as a value, never stored in the vector and read back, which would
stall the forwarding of the store to the load at each level. Third, the vector
is not shrunk when it is a third full, as in the book, so that a heap keeps the
memory of its largest size and never copies its items to shrink. The walk down
(the core of `pop()` and of the construction) compares the children with each
other and the best of them with the item, $D$ comparisons per level (lines 4 to
7 of the pseudocode of `pop()` above). The $D - 1$ comparisons among the
children are a loop that keeps the index of the best one so far, the first on
a tie, and the compiler keeps them out of the branches at `-O2` and `-O3`. A
fixed sequence of $D - 1$ selects of the index, with no loop and no test of the
end of the vector, takes about a third fewer instructions with $D = 4$ and
pairs of integers, but its code ends in branches on the order of the items,
which the data make unpredictable: in the drain of `bench/priority.cpp` it
mispredicts 3.7 times as many branches under the simulation of cachegrind, and
on Zen 4 its drain and its hold took 1.5 to 1.85 times as long. We expect the
loop to take somewhat fewer instructions per level than the walk of
`boost::heap::d_ary_heap`, which in addition swaps the item at each level. The
cell `open` of `bench/bestfirst.cpp` (the OPEN list of an A* with lazy
deletion) compares the two, and `std::priority_queue`, and we leave the counts
to a campaign.

The choice of $D$ trades the comparisons of `pop()` against the levels
that both operations walk, which is the analysis that [Morin 2013,
exercise 10.5](Z-bibliography.md#ref-morin-cpp) is about.

<span id="lem-9-6"></span>**Lemma 9.6.** *A `push()` into a $D$-ary heap of
$n$ items makes at most $\log_D( ( D - 1 ) n + 1 )$ comparisons, and a
`pop()` at most $D$ times as many; hence a `pop()` makes about
$D \log_D n = ( D / \log_2 D ) \log_2 n$ comparisons, which is least for
$D = 3$ among the integers, and is the same for $D = 4$ as for $D = 2$.*

*Proof.* The bounds are those of [Lemma 9.4](09-priority.md#lem-9-4) with
the height of [Lemma 9.3](09-priority.md#lem-9-3). The function
$D / \log_2 D$ takes the values 2, $3 / \log_2 3 \approx 1.89$, 2 and
$5 / \log_2 5 \approx 2.15$ for $D = 2 , 3 , 4 , 5$, and it increases for
$D \ge 3$, since its derivative has the sign of $\ln D - 1$. $\square$

This is why we take $D = 4$ as the default. A heap of four children per node is
half as deep as a binary one: a push walks half as many levels, and a pop
makes no more comparisons than in the binary heap. Furthermore, the four
children of a node are consecutive, 64 bytes for items of 16 bytes, and
they span at most two lines of the cache. Note that the code does not
align them: the children of $i$ start at the place $4 i + 1$, i.e., at 16
bytes past a multiple of 64 when the vector starts on a line, so that with
items of 16 bytes they always straddle two lines; the analyses of the
caches that count one miss per level shift the array by three places to
align them ([LaMarca
and Ladner 1996](Z-bibliography.md#ref-lamarca1996); [Larkin, Sen and
Tarjan 2014](Z-bibliography.md#ref-larkin2014)). When the decreases
dominate, as in the algorithm of Dijkstra with a heap that has
`decrease()`, the best $D$ is typically larger (cf.
[Lemma 9.7](09-priority.md#lem-9-7)).

<span id="lem-9-7"></span>**Lemma 9.7.** *With $m$ decreases and $n$
extractions, a $d$-ary heap costs*

$$
O( m \log_d n + n d \log_d n ) , \tag{9.4}
$$

*which for $m \ge n$ and $d = \max\{ 2 , \lceil m / n \rceil \}$ is
$O( m \log_{2 + m / n} n )$, i.e., $O( m )$ on the graphs with
$m = \Omega( n^{1 + \varepsilon} )$ for a constant $\varepsilon > 0$
([Johnson 1975](Z-bibliography.md#ref-johnson1975b)).*

*Proof.* (9.4) is [Lemma 9.4](09-priority.md#lem-9-4) summed over the
operations. With $d$ as stated, $n d \le m + 2 n$, and both terms are $O( ( m +
n ) \log_d n ) = O( m \log_d n )$, while $\log_d n \le 2 \log_{2 + m / n} n$
since $2 + m / n \le 2 d \le d^2$; if $m = \Omega( n^{1 + \varepsilon} )$, then
$\log_d n = O( 1 / \varepsilon )$. $\square$

With `BottomUp`, `pop()` takes the walk from the bottom up of [Floyd
1964](Z-bibliography.md#ref-floyd1964) and [Wegener
1993](Z-bibliography.md#ref-wegener1993). The hole of the root moves down
to a leaf along the best children, with $D - 1$ comparisons per level and
none with the item that will fill it; the last item then moves up from
that leaf as in `push()`. Since it was a leaf, the last item usually
belongs near the bottom, the climb is short, and the walk saves about one
comparison per level. It may lose when the item would have stopped halfway
down, as in the hold model of the simulations, where the item removed is
followed by a push of a similar key. Both walks are checked by the test
`heaps.dary-heap-bottom-up`, against
`std::priority_queue`.

Beyond the book, `DaryHeap` solves three exercises of [Morin 2013,
§10.3](Z-bibliography.md#ref-morin-cpp), which we take in his order. We begin
with the removal of the item in a given place, `erase( i )` (exercise 10.3).

--8<-- "generated/DaryHeap-erase.pseudo.md"

<span id="lem-9-8"></span>**Lemma 9.8.** *Let the item at the place $i$ of a
heap be removed and the last item $x$ be put in its place. If $x$ is smaller
than the parent of $i$, the walk up from $i$ restores the heap, and otherwise
the walk down does; only one walk is needed, and `erase( i )` costs
$O( D \log_D n )$ time.*

*Proof.* The items below $i$ are not smaller than the item removed, which
is not smaller than the parent of $i$. If $x$ is smaller than that parent,
it is smaller than all the items below $i$, and (9.2) fails only between
$x$ and its ancestors, which the walk up mends as in `push()`. Otherwise
$x$ is not smaller than its parent, and (9.2) fails only between $x$ and
its children: $x$ may come from another subtree, where it was larger than
the items below $i$, and the walk down mends it as in `pop()`. $\square$

[Figure 9.7](09-priority.md#fig-9-7) shows a heap with $D = 3$ and the case of
the walk down. As for why `erase( i )` is of little use, the places of the
items change at each operation and the heap gives no handle to follow them. A
caller must thus first search for the place of an item, in $O( n )$ time, more
than any operation of the heap costs. In `IndexedDaryHeap`
([§9.5](09-priority.md#sec-9-5)) the items know their places, and the same
removal costs $O( D \log_D n )$ in all.

![Figure 9.7. A heap with $D = 3$: the children of the place $i = 1$ are the places $3 i + 1 , 3 i + 2 , 3 i + 3 = 4 , 5 , 6$ (orange). `erase(1)` removes 5 and puts the last item 9 in its place; since 9 is not smaller than the parent 1, it moves down by the best child, 6.](../figures/prio-dary.svg){#fig-9-7}

Exercise 10.9 is about the second least item, which `secondTop()` gives as the
best of the children of the root in $O( D )$ time (a null pointer if the heap
has fewer than two items): any other item has one of the children of the root
as an ancestor, and is not smaller than it. Exercise 10.10 is about the $k$
least items in order, which `smallest( k )` gives without changing the heap,
by a second heap $Q$ of places that starts with the root and receives the
children of each place it gives.

--8<-- "generated/DaryHeap-smallest.pseudo.md"

<span id="lem-9-9"></span>**Lemma 9.9.** *`smallest( k )` gives the $k$ least
items of a $D$-ary heap in order, in $O( k D \log ( k D ) )$ time, i.e.,
$O( k \log k )$ for a constant $D$; its heap $Q$ never holds more than
$k ( D - 1 ) + 1$ places.*

*Proof.* By induction on the items given: $Q$ always holds the places
whose parent has been given but which have not been given themselves (the
root at the start). Any item not yet given has an ancestor in $Q$, which
is not larger than it, and therefore the least item of $Q$ is the least
item not yet given. A step removes one place from $Q$ and puts in at most
$D$; hence $|Q| \le 1 + k ( D - 1 )$, and an operation of $Q$ costs
$O( \log ( k D ) )$. $\square$

[Figure 9.8](09-priority.md#fig-9-8) shows the answer for $k = 4$ on the
binary heap of [Figure 9.3](09-priority.md#fig-9-3), and the five places left
in $Q$, which are exactly $k ( D - 1 ) + 1$. Of course, the $k$-th least item
of the exercise is the last item that `smallest( k )` gives.

![Figure 9.8. The 4 least items of the binary heap of [Figure 9.3](09-priority.md#fig-9-3), 4, 6, 8 and 9, in violet, and the places left in the heap $Q$ of `smallest(4)`, in orange: each of them is a child of an item given, and the least of them, 16, would be the fifth item.](../figures/prio-smallest.svg){#fig-9-8}

The merge of $k$ sorted lists of [Morin 2013, exercise
10.11](Z-bibliography.md#ref-morin-cpp) is another use of the heap of plain
items. A heap of the pairs (first item, list) gives the next item of the merge
at each `pop()`, which is followed by a `push()` of the next item of the same
list. Since the heap holds at most $k$ pairs, the merge of $n$ items costs
$O( n \log k )$. In the test `ods_ints.ods.ex10.11.k-way-merge` we make it
with a `DaryHeap` and compare the result with that of `multiwayMerge()`, which
does it with fewer comparisons per item ([§9.11](09-priority.md#sec-9-11)).
Finally, `assign( first , last )` replaces the items of the heap by those of a
range, arranged by the construction of Floyd ([Lemma
9.5](09-priority.md#lem-9-5)), and leaves the heap unchanged if a copy throws.
A push, too, leaves the heap unchanged if the copy of its item or the growth
of the vector throws, since the parent that opens the place of the item moves
into the new leaf only once the vector has room for it; `push( x )` of an
rvalue (since 0.2.0) moves $x$ into the heap, and does not throw at all when
the vector has room for one more item and the moves and the order of the items
do not throw (test `engineered_allocators.alloc-heap-push-throws`).
`reserve( n )` and `clear()` are those of the vector, and the view gives the
items in the order of the vector, the root first.

Two operations serve an incremental search that keeps its open list between
two solves (cf. `shiftable_keys` and `filterable`,
[§1.14](01-introduction.md#sec-1-14)). With the last parameter
`ShiftKeys< Proj >` (since 0.2.0; `NoShift` by default, see `KeyShift.h`), the
heap keeps
an offset $o$, stores the item pushed with the key $k$ with the key $k - o$
(the key being `Proj` of the item, the item itself by default), and adds $o$
to the key of every item that it gives (`top()`, `pop()`, `erase()`,
`secondTop()`, `smallest()`), so that `shift_all( delta )` moves every key by
$\delta$ in $O( 1 )$ time, as the term $k_m$ of D* Lite moves the keys of its
queue. The order of the stored keys is that of the keys, since $a < b$ if and
only if $a - o < b - o$ for the integers within their range (for the floating
point numbers, up to the rounding of the two additions); the price is an
addition per key read or written, and with `NoShift` the offset is an empty
member and the code is that of the plain heap. When the keys shift, `top()`
and `secondTop()` give copies (the latter an empty `std::optional` with fewer
than two items; its type is the member `Second`, since 0.2.0), and the view
gives the stored keys; `clear()` and `assign()` set $o$ to zero. In turn,
`drop_if( pred )` (since 0.2.0) removes the items for which a predicate holds,
in one pass that keeps the others in their order and one construction of
Floyd on them, and returns their number:

--8<-- "generated/DaryHeap-drop_if.pseudo.md"

By [Lemma 9.5](09-priority.md#lem-9-5) it costs $O( n )$ time for $n$ items,
against the $O( r D \log_D n )$ of $r$ calls of `erase( i )`, each after a
search of its place; it is therefore the better choice once $r$ exceeds about
$n / ( D \log_D n )$, which holds for a restriction of the model applied to
the open list at the next solve, once per batch of changes. The predicate
must not throw, since the heap is not in order between the pass and the
construction (test `heaps.open-list-shift-drop`, against a heap built on the
keys shifted and against a filter of the content).

## 9.5 Heaps of indices and heaps with pointers {#sec-9-5}

The algorithms on graphs know their items by number: the nodes
$0 , \ldots , n - 1$. `IndexedDaryHeap< K , D >` is a $D$-ary heap of such
ids, $D = 4$ by default, whose items are the pairs `Entry` of a key and an id.
With the key inline, a comparison never leaves the vector of the heap. A
second vector $\mathit{pos}$ holds the places of the ids ($-1$ for an id that
is not in the heap), and takes the place of the handles of
`HeapPriorityQueue`: each move of an item updates the place of its id, and the
operations on an id start from its place, read in $O( 1 )$. With $s$ items in
the heap, `push( id , k )` and `decrease( id , k )` move the item up in
$O( \log_D s )$ time, while `pop()` and `top()` work as in `DaryHeap`.
`increase( id , k )` moves the item down as `pop()` moves the last item, in
$O( D \log_D s )$, and `update( id , k )` takes either way as the new key
requires. Finally, `erase( id )` puts the last item in the place of the id and
moves it up or down by [Lemma 9.8](09-priority.md#lem-9-8) ([Figure
9.9](09-priority.md#fig-9-9)). The key of `push( id , k )` may be the key of
another id, as in a shortest path along an arc of weight 0,
`q.pushOrDecrease( v , q.key( u ) )`: the entry is built before the vector
grows, and the sift moves the entry stored, so that $k$ is not read after the
growth has freed it (since 0.2.0, [§1.7.1](01-introduction.md#sec-1-7-1)).

The public members of `IndexedDaryHeap` are the following:

```cpp
// declarations of <ADS/priority/IndexedDaryHeap.h>
template< class K , unsigned D = 4 , class Policy = NoObservers ,
          class A = std::allocator< K > , class Sh = NoShift >
class IndexedDaryHeap
{
 public:
 struct Entry
 {
  K key;
  int id;
  };
 using Handle = int;
 static constexpr bool shifts = Off::on;
 using Read = std::conditional_t< shifts , Entry , const Entry & >;
 using KeyRead = std::conditional_t< shifts , K , const K & >;
 using Offset = typename Off::type;
 template< class... O >
 explicit IndexedDaryHeap( int n = 0 , O &... o );
 void reset( int n );
 void grow( int n );
 int ids( void ) const;
 bool empty( void ) const;
 std::size_t size( void ) const;
 bool contains( int id ) const;
 KeyRead key( int id ) const;
 void push( int id , const K & k );
 void decrease( int id , const K & k );
 void increase( int id , const K & k );
 void update( int id , const K & k );
 void erase( int id );
 bool pushOrDecrease( int id , const K & k );
 Read top( void ) const;
 Entry pop( void );
 template< class F >
 std::size_t forEachUpTo( std::size_t k , F && f ) const;
 void clear( void );
 void shift_all( const Offset & delta )
  requires shifts
 ;
 const Offset & offset( void ) const
  requires shifts
 { ... }
 template< class Pr >
 std::size_t drop_if( Pr pred );
 Handle insert( int id , const K & k );
 int min( void ) const;
 int deleteMin( void );
 // subject(), attach() and detach(): those of mod::Observed
 };
```

--8<-- "generated/IndexedDaryHeap-push.pseudo.md"

--8<-- "generated/IndexedDaryHeap-decrease.pseudo.md"

--8<-- "generated/IndexedDaryHeap-pop.pseudo.md"

--8<-- "generated/IndexedDaryHeap-increase.pseudo.md"

--8<-- "generated/IndexedDaryHeap-erase.pseudo.md"

![Figure 9.9. An `IndexedDaryHeap` drawn with $D = 2$ for brevity: the vector $A$ of the pairs key:id and the vector $\mathit{pos}$ of the places of the ids 0 to 7, $-1$ for the ids not in the heap; `decrease(2,1)` reads the place 5 of the id 2 and moves it up past 3:7 and 2:5 (violet), updating the places of the three ids it moves (orange the new place of the id 2).](../figures/prio-indexed.svg){#fig-9-9}

Its space is that of the $s$ entries and of the $n$ places, i.e., $e s + 4 n$
bytes for entries of $e$ bytes and ids of 4 bytes: $e = 8$ for keys of 4 bytes
and $e = 16$ for keys of 8, the entry being padded to the alignment of its key.
With 32-bit keys and $D = 4$, the four children of a node take half a line of
the cache. `pushOrDecrease( id , k )` pushes an id that is not in the heap and
lowers the key of one that is (the relaxation of an edge in the algorithm of
Dijkstra), and returns whether the key changed. `contains()`, `key()`, `ids()`,
`reset( n )` (the heap of $n$ ids emptied, its memory kept), `grow( n )` and
`clear()` complete the interface. `grow( n )` raises the range of the ids to $[
0 , n )$ keeping the items, the new ids absent; the vector $\mathit{pos}$ at
least doubles when it is full, so that a search that numbers its nodes as it
generates them grows the heap with them in $O( 1 )$ amortized time per node
(test `engineered_search.indexed-heap-grow`). Also, the heap models the concept
`PriorityQueue`, the ids being their own handles: `insert()` is `push()`,
`min()` the id of `top()` and `deleteMin()` that of `pop()`. Hence the
algorithms of [chapter 14](14-graph.md#ch-14) run on it unchanged (test
`engineered_graph.indexed-dary-heap`). A search may also need to take a node
out of its frontier, or to make it worse when a bound prunes it, which
`erase()` and `increase()` do (test `engineered_search.indexed-heap-erase`).
The third parameter, `Policy`, is the subject policy of
[§1.13](01-introduction.md#sec-1-13), by which the heap notifies its observers
of its insertions, erasures and changes of key, and on demand of the moves of
its items ([§1.15.1](01-introduction.md#sec-1-15-1)); with `NoObservers`, the
default, its code is that of the plain heap. The shift policy `Sh`
(since 0.2.0), the fifth
parameter, and `drop_if( pred )` are those of `DaryHeap`
([§9.4](09-priority.md#sec-9-4)), the predicate taking the entry with its key
as `top()` gives it, and `extract( theta , out )`, `pushOrDecrease()` and
`update()` comparing the keys stored with $\theta$ and $k$ less the offset.
The events carry the keys as they are read, `shift_all( delta )` tells
`Shifted< Key , K >` (in the list of the events only when the keys shift), and
`rekey( f )` sets the offset to zero. After a `drop_if()` that removes some
ids, the heap tells `Erased` for each of them, after the whole change; since
the construction of Floyd moves the places of the items in no way that a
sequence of exchanges would describe at a lower cost, an observer of
`Relocated` gets `Rebuilt` after them, as it does after `rekey()`. Every
event of an operation is told after the whole of it (since 0.2.0; before,
`KeyChanged` and `Erased` came before the sift and the `Relocated` during
it): `top()` and `key()` read in an `on()` are those after the change, the
`Relocated` of a sift follow the event of its item in their order, and an
observer that throws leaves the heap ordered (test
`engineered_emitters.emit-heap-after`).

--8<-- "generated/IndexedDaryHeap-drop_if.pseudo.md"

Some searches choose a node by one key and must know at each moment the least
of a second key over the whole frontier. A bounded suboptimal search expands
by an inflated cost or by the estimated distance to the goal, and needs the
least lower bound $f_{\min}$ of the open nodes to stop or to certify its
factor of suboptimality ([Pearl and Kim
1982](Z-bibliography.md#ref-pearl1982); [Thayer and Ruml
2011](Z-bibliography.md#ref-thayer2011)). Similarly, a branch and bound by
best estimate selects by an estimate and prunes by the least bound.
`IndexedHeapPair< K , Bd , D >` keeps the same ids in two `IndexedDaryHeap`,
$H_K$ by the keys and $H_B$ by the bounds. `top()` and `topKey()` read the
root of $H_K$, `minBound()` and `minBoundId()` that of $H_B$, and `bound()`
the bound of an id. Also, `push( id , k , b )` pushes into both heaps,
`update( id , k , b )` and `erase( id )` change both, and `pop()` (resp.
`popMinBound()`) pops from one heap and erases the same id from the other by
[Lemma 9.8](09-priority.md#lem-9-8). The other members, `contains()`, `key()`,
`size()`, `ids()`, `reset( n )` and `clear()`, are those of `IndexedDaryHeap`,
read or applied to both heaps. The shift policy `Sh` (since 0.2.0) goes to the
two heaps, and
the shift is per heap: `shiftKeys( delta )` moves the keys and
`shiftBounds( delta )` the bounds, since the heap by the bounds of a branch
and bound shifts at each constant correction of the bounds while the heap by
the keys shifts only when the key is the bound (a best-first search, in which
case `shift_all( delta )` moves both). `drop_if( pred )` (since 0.2.0) calls
$\mathit{pred}( \mathit{id} , k , b )$ on each id with its key and its bound,
removes the ids selected from the heap by the keys by its `drop_if()`, and
then those of the heap by the bounds that are no longer in the first, in
$O( s )$ time. `grow( n )` (since 0.2.0) raises the range of the ids to $[ 0
, n )$ by `grow()` of the two heaps, which keeps every id in its place, so
that a frontier whose ids are made one by one (the nodes of a search, as they
are generated) grows with them in $O( 1 )$ amortized time per new id, instead
of pushing its ids again into a queue twice as large.

When the key of selection is the bound, as in a best-first search or in a
branch and bound by the least bound, the second heap repeats the first.
`IndexedHeapPair< K , KeyIsBound >` (since 0.2.0) keeps one heap: the member
`single` is true, `Bound` is `K`, `push( id , k )` and `update( id , k )` take
the key alone, `bound()`, `minBound()` and `minBoundId()` read the heap by the
keys, `popMinBound()` is `pop()`, and the three-argument `push()` and
`update()` and `shiftBounds()` are not declared. An id then costs one entry
and one place instead of two, and each change one walk instead of two.

`SlotHeapPair< T , K , Bd , D , Sh , S , A >` (since 0.2.0) is the frontier
with its items: the items of type `T` in the slots of a `SegmentedVector< T
, S , A >` ([chapter 2](02-sequence.md#ch-2)), whose handles are the ids of an
`IndexedHeapPair< K , Bd , D , Sh >`. `emplace( k , b , args... )` (or
`emplace( k , args... )` with `KeyIsBound`) builds the item in the slot of the
last one removed, or in a new slot at the end, grows the queue by `grow()`
when the handle is past its range, pushes the handle and returns it; if a
step throws, the slot is freed and the frontier is as it was. `pop()` and
`popMinBound()` move out the item of least key (resp. bound), take its handle
out of the queue and free its slot, and `erase( h )`, `update()`, `key( h
)`, `bound( h )` and `operator[]( h )` work on the item of a handle. The
handles in use are those of the items held plus the tombstones, which
`emplace()` takes first, so that the ids of the queue never exceed the
largest number of items held at once, and neither a growth of the slots nor
one of the queue copies an item or a place (test
`engineered_search.slot-heap-pair`).

The public members of `IndexedHeapPair` are the following:

```cpp
// declarations of <ADS/priority/IndexedHeapPair.h>
struct KeyIsBound
{
 };
template< class K , class Bd = K , unsigned D = 4 , class Sh = NoShift >
class IndexedHeapPair
{
 public:
 static constexpr bool single = std::same_as< Bd , KeyIsBound >;
 using Bound = std::conditional_t< single , K , Bd >;
 using KeyHeap = IndexedDaryHeap< K , D , NoObservers , std::allocator< K > ,
                                  Sh >;
 using BoundHeap = IndexedDaryHeap< Bound , D , NoObservers ,
                                    std::allocator< Bound > , Sh >;
 static constexpr bool shifts = KeyHeap::shifts;
 explicit IndexedHeapPair( int n = 0 );
 void reset( int n );
 void grow( int n );
 int ids( void ) const;
 bool empty( void ) const;
 std::size_t size( void ) const;
 bool contains( int id ) const;
 typename KeyHeap::KeyRead key( int id ) const;
 typename BoundHeap::KeyRead bound( int id ) const;
 void push( int id , const K & k , const Bd & b )
  requires( ! single );
 void push( int id , const K & k )
  requires single;
 void update( int id , const K & k , const Bd & b )
  requires( ! single );
 void update( int id , const K & k )
  requires single;
 void erase( int id );
 int top( void ) const;
 typename KeyHeap::KeyRead topKey( void ) const;
 typename BoundHeap::KeyRead minBound( void ) const;
 int minBoundId( void ) const;
 int pop( void );
 int popMinBound( void );
 template< class F >
 std::size_t forEachUpTo( std::size_t k , F && f ) const;
 void clear( void );
 void shiftKeys( const typename KeyHeap::Offset & delta )
  requires shifts
 { ... }
 void shiftBounds( const typename BoundHeap::Offset & delta )
  requires( shifts && ! single )
 { ... }
 void shift_all( const typename KeyHeap::Offset & delta )
  requires( shifts && ( single || std::same_as< K , Bd > ) )
 { ... }
 template< class Pr >
 std::size_t drop_if( Pr pred ) { ... }
 };
template< class T , class K , class Bd = K , unsigned D = 4 ,
          class Sh = NoShift , unsigned S = 10 ,
          class A = std::allocator< T > >
class SlotHeapPair
{
 public:
 using Queue = IndexedHeapPair< K , Bd , D , Sh >;
 using Slots = SegmentedVector< T , S , A >;
 using Bound = typename Queue::Bound;
 using Handle = typename Slots::Handle;
 explicit SlotHeapPair( const A & a = A() );
 std::size_t size( void ) const;
 bool empty( void ) const;
 bool contains( Handle h ) const;
 T & operator[]( Handle h );
 const T & operator[]( Handle h ) const;
 template< class... Args >
 Handle emplace( const K & k , const Bound & b , Args &&... args )
  requires( ! single );
 template< class... Args >
 Handle emplace( const K & k , Args &&... args )
  requires single;
 void update( Handle h , const K & k , const Bound & b )
  requires( ! single );
 void update( Handle h , const K & k )
  requires single;
 void erase( Handle h );
 Handle top( void ) const;
 Handle minBoundId( void ) const;
 T pop( void );
 T popMinBound( void );
 template< class Pr >
 std::size_t drop_if( Pr pred );
 void clear( void );
 const Queue & queue( void ) const;
 const Slots & slots( void ) const;
 };
```

--8<-- "generated/IndexedHeapPair-push.pseudo.md"

--8<-- "generated/IndexedHeapPair-update.pseudo.md"

--8<-- "generated/IndexedHeapPair-erase.pseudo.md"

--8<-- "generated/IndexedHeapPair-pop.pseudo.md"

--8<-- "generated/IndexedHeapPair-popMinBound.pseudo.md"

<span id="lem-9-10"></span>**Lemma 9.10.** *If no copy of a key or of a
bound and no allocation throws, then after each operation of an
`IndexedHeapPair` the heaps $H_K$ and $H_B$ hold the same $s$ ids, each
with the key and the bound of its last `push()` or `update()`. Hence
`top()` and `topKey()` give an id of least key and its key, and
`minBound()` and `minBoundId()` the least bound of the ids in the queue
and an id that has it, in $O( 1 )$ time; `push()` costs $O( \log_D s )$
time (amortized over the growth of the vectors of the heaps), and
`update()`, `erase()`, `pop()` and `popMinBound()` cost
$O( D \log_D s )$.*

*Proof.* Each operation applies to $H_K$ and to $H_B$ the operation of
`IndexedDaryHeap` on the same id (line 2 of each pseudocode above), which
by induction on the operations keeps the ids of the two heaps equal; the
postconditions of `push()`, `erase()`, `pop()` and `popMinBound()` check
that the two sizes agree. The four reads are those of the roots of $H_K$
and of $H_B$, which hold a least key and a least bound by the order (9.2)
of a heap, with $D$ children per node. Finally, an operation of the pair makes
two walks of `IndexedDaryHeap`
([§9.5](09-priority.md#sec-9-5)): two walks up for `push()`, of
$O( \log_D s )$ each, and for the others walks up or down, of
$O( D \log_D s )$ each, by [Lemma 9.4](09-priority.md#lem-9-4) and,
for `erase()`, by [Lemma 9.8](09-priority.md#lem-9-8). $\square$

The alternative is a heap of the bounds with lazy deletion, in which the ids
popped by the key stay until they reach its top. It saves the second walk of
`pop()`; however, it may keep $O( m )$ stale entries for $m$ operations, which
`minBound()` must skip, and an id pushed again needs a stamp to tell its copies
apart. Instead, the pair keeps $s$ entries in each heap, and the bound of an id
is always the one it has (test `engineered_search.indexed-heap-pair`). We
remark that a frontier read in order from its least item and changed anywhere
is better kept in an ordered dictionary with iterators, such as the B-tree of
[chapter 8](08-tree.md#ch-8). A frontier that is only popped is better kept in
a heap, whose items need no order beyond the least one.

A search may select among the first nodes of its frontier instead of taking the
first one. For instance, a branch-and-bound may take, among the nodes of the
least keys whose bounds are close to the least one, the node nearest to the
last one it expanded, whose data are likely still in the cache. Popping $k$
nodes and pushing back all but one costs $2 ( k - 1 )$ walks. Instead,
`forEachUpTo( k , f )` (since 0.2.0) of `IndexedDaryHeap` and of
`IndexedHeapPair` visits the
entries (the ids, for the pair) of the $k$ least keys in nondecreasing order of
the keys, with the heap unchanged. It stops after a call of `f` that returns
`false`, and the caller then erases the id it chose. This is the selection of
the $k$ smallest of [Morin 2013, exercise
10.10](Z-bibliography.md#ref-morin-cpp) on the heap of $D$ children, as in
`smallest()` of `DaryHeap`, by a binary heap $Q$ of places, in which a place
enters when its parent leaves.

--8<-- "generated/IndexedDaryHeap-forEachUpTo.pseudo.md"

<span id="prop-9-1"></span>**Proposition 9.1.** *Let an `IndexedDaryHeap`
hold $s$ items. Then `forEachUpTo( k , f )` calls `f` on $m = \min\{ k , s
\}$ entries (fewer if a call returns `false`), in nondecreasing order of the
keys and each at most once, and each entry not visited has a key not less
than that of the last entry visited. The visit takes $O( m D \log ( m D ) )$
time and leaves the heap unchanged.*

*Proof.* We show that, after each extraction from $Q$, the places in $Q$
are the children of the places visited that have not been visited, and that
the place extracted has the least key among the places not visited. Each
place not visited is in $Q$ or has an ancestor in $Q$, since the root enters
first and a place enters when its parent is visited. By the order of a heap,
its key is not less than that of that ancestor, and hence not less than the
least key of $Q$, which is extracted next. A place enters $Q$ once, at the
visit of its parent; hence no entry is visited twice, and $Q$ holds at most
$m ( D - 1 ) + 1$ places, which bounds by $O( \log ( m D ) )$ the cost of
each of its $O( m D )$ operations. The heap is only read. $\square$

Note that equal keys may come in an order other than that of `pop()`, which
breaks the ties by the places of the entries. A caller that needs the order of
`pop()` makes its keys distinct, e.g., by the number of the push, as the
frontiers of branch-and-bound usually do (test
`engineered_search.indexed-heap-pair-visit`).

`LinkedHeapPriorityQueue< T , P , L >` keeps the shape of the binary heap on
nodes linked to their parent and to their two children, instead of on a
vector. In the numbering by levels from 1 (that of Eytzinger shifted by one),
the node $k$ has the children $2 k$ and $2 k + 1$. Hence the path from the
root to the node $k$ is spelled by the bits of $k$ after the leading one, 0
for the left child and 1 for the right one ([Figure
9.10](09-priority.md#fig-9-10)). In $O( \log n )$ steps, `insert()` finds the
parent of the new leaf $n + 1$ and `deleteMin()` the last leaf $n$. Items move
up and down by swapping the contents of the nodes, as in the vector, and each
operation takes $O( \log n )$ time; there is no `decrease()`, which would need
a handle that follows the contents.

![Figure 9.10. A linked heap of 12 nodes numbered by levels from 1, and the new leaf of an `insert()`, the node $13 = 1101_2$, reached from the root by the bits after the leading 1, i.e., right, left, right (violet the path, orange the new node).](../figures/prio-linked.svg){#fig-9-10}

The public members of `LinkedHeapPriorityQueue` are the following:

```cpp
// declarations of <ADS/priority/LinkedHeapPriorityQueue.h>
template< class T , std::totally_ordered P = int , bool L = false >
class LinkedHeapPriorityQueue
{
 public:
 LinkedHeapPriorityQueue( void );
 bool empty( void ) const;
 int size( void ) const;
 const T & min( void ) const;
 const P & minPriority( void ) const;
 void insert( const T & x , const P & p );
 T deleteMin( void );
 };
```

--8<-- "generated/LinkedHeapPriorityQueue-insert.pseudo.md"

--8<-- "generated/LinkedHeapPriorityQueue-deleteMin.pseudo.md"

With `L` true the heap keeps instead a pointer to the last leaf and finds the
place of the next one by walking the tree (`nextParent()` above). The new leaf
is the right sibling of the last one if this is a left child. Otherwise one
goes up while on a right child, then, unless at the root, to the right sibling,
and down along the left children. After `deleteMin()` the new last leaf is
found symmetrically. Both walks take $O( \log n )$ steps and need no count of
the nodes, which is the form of the exercise of the linked heap (test
`beyond.linked-heap`). The nodes come from an `ObjectPool` of the queue, as in
`HeapPriorityQueue` (test `heaps.linked-heap-pool`). Its view walks the tree in
symmetric order by a `PathIterator`, to which the class `Shape` gives the root,
the children (`left()` and `right()`) and the contents of a node (`read()`);
this order is of no use but for visiting all the items.

## 9.6 The randomized meldable heap {#sec-9-6}

A heap in a vector cannot merge with another heap faster than by rebuilding
it, in linear time, and one may well need such merges (e.g., in the algorithms
that join the queues of two components). `MeldableHeap< T , Less , A >` is the
randomized meldable heap of [Gambin and Malinowski
1998](Z-bibliography.md#ref-gambin1998), as [Morin 2013,
§10.2](Z-bibliography.md#ref-morin-cpp) presents it: a heap-ordered binary
tree of nodes with pointers, of any shape, whose only structural operation is
the merge of two such trees. Given the roots $h_1$ and $h_2$, the merge keeps
the smaller root on top (say $h_1$, after exchanging the two if needed) and
merges $h_2$, recursively, with one of the two subtrees of $h_1$, chosen by a
fair coin ([Figure 9.11](09-priority.md#fig-9-11)). Then `push( x )` merges
the heap with a tree of one node, `pop()` merges the two subtrees of the root,
`meld( o )` merges a whole heap `o` into this one, leaving `o` empty. Finally,
`erase( h )` removes the node of the handle $h$ that `push()` returned. Each
of these operations makes a constant number of merges.

The public members of `MeldableHeap` are the following:

```cpp
// declarations of <ADS/priority/MeldableHeap.h>
template< class T , class Less = std::less< T > ,
          class A = std::allocator< T > >
class MeldableHeap
{
 public:
 using Handle = Node *;
 explicit MeldableHeap( Less less = Less() , std::uint64_t seed = 1 ,
                        const A & alloc = A() );
 Handle push( T x );
 const T & top( void ) const;
 const T * secondTop( void ) const;
 T pop( void );
 T erase( Handle h );
 void meld( MeldableHeap & o );
 std::vector< T > smallest( std::size_t k ) const;
 std::size_t size( void ) const;
 bool empty( void ) const;
 void clear( void );
 static const T & get( Handle h );
 };
```

<span id="alg-9-3"></span>**Algorithm 9.3.** The merge of `MeldableHeap`
([Morin 2013, §10.2](Z-bibliography.md#ref-morin-cpp)), its recursion
made a loop that hangs each node by the link that will hold it.

--8<-- "generated/MeldableHeap-merge.pseudo.md"

![Figure 9.11. The two heaps $h_1$ and $h_2$ of [Morin 2013, Figure 10.4](Z-bibliography.md#ref-morin-cpp) and their merge with the coins right, left, right, right: $h_2$ goes down the right subtree of 4, takes the place of 50 below 8, and 50 goes down the right side of $h_2$, below 20 (violet the nodes of $h_1$ on the walk, orange those of $h_2$).](../figures/prio-meld-merge.svg){#fig-9-11}

Our analysis rests on the length of a random walk in a binary tree: a walk
that starts at the root, goes at each step to the left or to the right
child by a fair coin, and ends when it leaves the tree. Rather surprisingly,
one can bound its length independently of the shape of the tree.

<span id="lem-9-11"></span>**Lemma 9.11.** *In a binary tree of $n$ nodes,
the expected length of a random walk from the root is at most
$\log_2( n + 1 )$ ([Morin 2013, Lemma
10.1](Z-bibliography.md#ref-morin-cpp)).*

*Proof.* By induction on $n$; for $n = 0$ the walk has length
$0 = \log_2 1$. With $n_1$ and $n_2 = n - 1 - n_1$ nodes in the two
subtrees of the root, the walk takes one step and continues in one of them
with probability $1 / 2$ each, so that its expected length $E$ is

$$
E \le 1 + \tfrac{1}{2} \log_2( n_1 + 1 ) + \tfrac{1}{2} \log_2( n_2 + 1 )
\le 1 + \log_2 \frac{n_1 + n_2 + 2}{2} = \log_2( n + 1 ) ,
$$

by the concavity of the logarithm, $( \log a + \log b ) / 2 \le \log ( (
a + b ) / 2 )$. $\square$

A second proof, also in [Morin 2013, §10.2](Z-bibliography.md#ref-morin-cpp),
goes through the entropy. A binary tree of $n$ nodes has $n + 1$ external
nodes (the empty subtrees), and the walk ends at the external node $i$, of
depth $d_i$, with probability $p_i = 2^{-d_i}$; hence its expected length
is $\sum_i p_i d_i = \sum_i p_i \log_2( 1 / p_i )$, the entropy of a
distribution over $n + 1$ outcomes, which is at most $\log_2( n + 1 )$.

<span id="lem-9-12"></span>**Lemma 9.12.** *The merge of two heaps of $n_1$
and $n_2$ nodes takes $O( \log n_1 + \log n_2 )$ expected time, whatever
their shapes ([Morin 2013, Lemma 10.2](Z-bibliography.md#ref-morin-cpp)).*

*Proof.* Each step of the merge takes one step of a random walk in one of
the two heaps, the one whose root is on top, from that root to one of its
children, and the merge ends as soon as one of the two walks leaves its
tree. Since the coins of the two walks are
independent of the shapes, the expected number of steps is
at most $\log_2( n_1 + 1 ) + \log_2( n_2 + 1 )$ by
[Lemma 9.11](09-priority.md#lem-9-11). $\square$

<span id="thm-9-2"></span>**Theorem 9.2.** *`MeldableHeap` realizes the
priority queue with `push()`, `pop()`, `meld()` and `erase()` in
$O( \log n )$ expected time and `top()` in $O( 1 )$, for a sequence of
operations that does not depend on the coins ([Morin 2013, Theorem
10.2](Z-bibliography.md#ref-morin-cpp)).*

*Proof.* Each of the four operations makes one merge of two trees of at
most $n$ nodes ([Lemma 9.12](09-priority.md#lem-9-12)). $\square$

The removal of the node $u$ of a handle ([Morin 2013, exercise
10.8](Z-bibliography.md#ref-morin-cpp)) merges the two subtrees of $u$ and
hangs the result where $u$ was, since the order holds between the parent of
$u$ and each node below $u$; the walk of the merge starts at the subtrees
of $u$, with fewer than $n$ nodes.

--8<-- "generated/MeldableHeap-erase.pseudo.md"

The second least item ([Morin 2013, exercise
10.9](Z-bibliography.md#ref-morin-cpp)) is the smaller of the two children of
the root, which `secondTop()` gives in $O( 1 )$. The $k$ least items in order
([Morin 2013, exercise 10.10](Z-bibliography.md#ref-morin-cpp)) come from
`smallest( k )`, the algorithm of [Lemma 9.9](09-priority.md#lem-9-9) on the
nodes instead of the places. Its heap of nodes holds at most $k + 1$ of them,
since each step takes one and puts two, and it costs $O( k \log k )$ time
without changing the heap. `get( h )` reads the item of a handle.

--8<-- "generated/MeldableHeap-smallest.pseudo.md"

This code differs from that of [Morin 2013,
§10.2](Z-bibliography.md#ref-morin-cpp) in four points. First, the merge is a
loop, with no recursion, which hangs each node by a pointer to the link that
will hold it. A heap of $10^6$ items pushed in increasing order (whose expected
depth is logarithmic, but whose worst depth is not) thus never overflows the
stack of the calls; the destructor and `clear()` are iterative as well. Second,
the coins are the bits of one word of SplitMix64 (cf. [chapter
7](07-dictionary.md#ch-7)), used one at a time, 64 coins per word, where the
book calls `rand()` for each; the seed of the generator is an argument of the
constructor (1 by default), so that a heap is reproducible. Third, the nodes
come from the allocator `A` (e.g., a `PoolAllocator`, cf. [chapter
5](05-memory.md#ch-5)), and two heaps meld only if their allocators are equal:
each node must go back to the allocator that gave it. Fourth, the items are
moved, not copied, into the nodes and out of them.

Two exercises of [Morin 2013, §10.3](Z-bibliography.md#ref-morin-cpp)
illustrate the meldable heap with a coin; we solve them in
[Figure 9.12](09-priority.md#fig-9-12), with the coins written in its
caption. Since the shape of the heap depends on the coins, the
test `ods_ints.ods10.2.meldable-heap`, whose coins are those of a seeded
generator, checks instead the items that come out and the second least
item, which do not depend on them.

![Figure 9.12. Exercises 10.6 and 10.7 of Morin on the heap $h_1$ of [Figure 9.11](09-priority.md#fig-9-11), each step with its coins (left or right at each node of the walk): `push(17)` and `push(82)`, then the two `pop()` that remove 4 and 8; violet the nodes of the walk, orange the node that a step hangs in a new place.](../figures/prio-meld-ex.svg){#fig-9-12}

## 9.7 Fibonacci heaps {#sec-9-7}

On a graph of $n$ nodes and $m$ edges, the algorithms of Dijkstra and Prim
make up to $m$ decreases and $n$ extractions, and on a dense graph the
decreases dominate. The Fibonacci heap of [Fredman and Tarjan
1987](Z-bibliography.md#ref-fredman1987), which [Montresor 2025,
§11.5](Z-bibliography.md#ref-montresor2025) names for the shortest paths
without describing it, lowers the cost of `decrease()` to $O( 1 )$ amortized
by doing almost nothing at each operation and tidying the heap only in
`deleteMin()`. `FibonacciHeapPriorityQueue< T , P >` is a collection of
heap-ordered trees whose roots lie in a circular doubly linked list, with a
pointer $\mathit{min}$ to the least root; the children of each node lie in a
circular list as well, and each node records its parent, its degree (the
number of its children) and a *mark*, set when the node, not a root, loses a
child.

`insert()` adds a tree of one node to the list of the roots. `decrease()`
lowers the priority of a node and, if the node became smaller than its
parent, *cuts* it, making it a root with its subtree; a parent that loses
a second child since it became a child is cut in turn, and so on upwards
(the *cascading cut*), the mark recording the first loss. `deleteMin()`
removes the least root, moves its children among the roots, and then
*consolidates* the roots, linking two roots of equal degree, the larger
under the smaller, until all the degrees differ
([Figure 9.13](09-priority.md#fig-9-13)).

The public members of `FibonacciHeapPriorityQueue` are the following:

```cpp
// declarations of <ADS/priority/FibonacciHeapPriorityQueue.h>
template< class T , std::totally_ordered P = int ,
          class A = HugePageAllocator< T > >
class FibonacciHeapPriorityQueue
{
 public:
 using Handle = Node *;
 FibonacciHeapPriorityQueue( void );
 explicit FibonacciHeapPriorityQueue( const A & alloc );
 bool empty( void ) const;
 int size( void ) const;
 const T & min( void ) const;
 const P & minPriority( void ) const;
 Handle insert( const T & x , const P & p );
 T deleteMin( void );
 void decrease( Handle x , const P & p );
 };
```

<span id="alg-9-4"></span>**Algorithm 9.4.** The operations of
`FibonacciHeapPriorityQueue` ([Fredman and Tarjan
1987](Z-bibliography.md#ref-fredman1987)).

--8<-- "generated/FibonacciHeapPriorityQueue-insert.pseudo.md"

--8<-- "generated/FibonacciHeapPriorityQueue-deleteMin.pseudo.md"

--8<-- "generated/FibonacciHeapPriorityQueue-decrease.pseudo.md"

![Figure 9.13. `deleteMin()` on a Fibonacci heap: the least root 3 is removed, its children 18, 52 and 38 join the roots 17, 23 and 7 right after it, and the consolidation, taking the roots from its first child, in the order 18, 52, 38, 17, 23, 7, links 38 under 18, 52 under 23, then 23 and 18 under 17 (orange the nodes linked, violet the new minimum), leaving two roots of degrees 0 and 3.](../figures/prio-fib.svg){#fig-9-13}

We first bound the degrees of the trees, which keep the consolidation short; in
fact, it is the cascading cut that keeps them logarithmic. Let $F_k$ be the
$k$-th number of Fibonacci, $F_0 = 0$, $F_1 = 1$, $F_{k + 2} = F_{k + 1} +
F_k$, and $\phi = ( 1 + \sqrt{5} ) / 2$ the golden ratio.

<span id="lem-9-13"></span>**Lemma 9.13.** *A node of degree $k$ in a
Fibonacci heap has at least $F_{k + 2} \ge \phi^k$ nodes in its subtree,
itself included; hence the largest degree $D( n )$ of a heap of $n$ nodes
is at most $\log_\phi n$.*

*Proof.* Take the children of a node $x$ in the order in which they were
linked to it. When the $i$-th child $y_i$ was linked, $x$ had at least
$i - 1$ children, and $y_i$ had the same degree as $x$, since only roots of
equal degree are linked. Since then $y_i$ has lost at most one child, or
it would have been cut, and hence its degree is at least $i - 2$. Let $s_k$ be
the least size of a subtree whose root has degree $k$; then $s_0 = 1$,
$s_1 = 2$ and $s_k \ge 2 + \sum_{i = 2}^{k} s_{i - 2}$, counting $x$ and
its first child. Since $F_{k + 2} = 1 + \sum_{i = 0}^{k} F_i$, induction
gives $s_k \ge F_{k + 2}$, and $F_{k + 2} \ge \phi^k$ by induction from
$\phi^2 = \phi + 1$. $\square$

<span id="thm-9-3"></span>**Theorem 9.3.** *Starting from an empty
Fibonacci heap, `insert()` and `min()` cost $O( 1 )$, `decrease()` costs
$O( 1 )$ amortized and `deleteMin()` $O( \log n )$ amortized; the
algorithm of Dijkstra thus runs in $O( m + n \log n )$ time ([Fredman and
Tarjan 1987](Z-bibliography.md#ref-fredman1987)).*

*Proof.* Let $t$ be the number of trees and $\mu$ that of the marked
nodes, and take the potential

$$
\Phi = t + 2 \mu . \tag{9.5}
$$

`insert()` raises $\Phi$ by 1 and costs $O( 1 )$. A `decrease()` that makes
$c$ cuts costs $O( c )$. It adds $c$ trees, clears the marks of at least
$c - 1$ nodes (each cut of the cascade but the first is of a marked node)
and sets at most one; hence $\Phi$ changes by at most
$c + 2 ( 2 - c ) = 4 - c$, and the amortized cost is $O( 1 )$. In
`deleteMin()`, the children of the minimum (at most $D( n )$) join the
roots, and the consolidation of $t + D( n )$ roots costs
$O( t + D( n ) )$, since each link removes a root. It leaves at most
$D( n ) + 1$ trees, of distinct degrees, and $\Phi$ decreases by at least
$t - D( n ) - 1$, which pays for the term $t$. Thus the amortized cost of
`deleteMin()` is $O( D( n ) ) = O( \log n )$ by
[Lemma 9.13](09-priority.md#lem-9-13). Finally, the algorithm of Dijkstra
makes $n$ insertions and extractions and at most $m$ decreases. $\square$

Beyond the book, the nodes come from an `ObjectPool` of the heap, which takes
back the node of `deleteMin()` for the next `insert()`. Also, the children of
the minimum join the roots in $O( 1 )$, by splicing their circular list into
that of the roots. Furthermore, the consolidation walks the roots where they
lie, with the trees by degree in an array of 64 entries on the stack (a degree
is at most $\log_\phi n$, below 64 for $n < \phi^{64} \approx 2.4 \cdot
10^{13}$ nodes, i.e., more than a memory holds at the size of a node). Its
handle is the node; `min()` and `minPriority()` read the least root, and the
view visits the nodes in preorder over the circular lists. In practice the
constants of the Fibonacci heap are larger than those of a heap in a vector,
which is usually faster but (possibly) on "large" and dense graphs (tests
`ch11.sec11.5.fibonacci`, `ch11.sec11.5.fibonacci-pool` and, for the algorithm
of Prim, `ch14.ex14.4`).

## 9.8 Pairing heaps {#sec-9-8}

The pairing heap of [Fredman, Sedgewick, Sleator and Tarjan
1986](Z-bibliography.md#ref-fredman1986) is the simplest of the heaps with an
efficient `decrease()`, and in the experiments of [Stasko and Vitter
1987](Z-bibliography.md#ref-stasko1987) and of [Larkin, Sen and Tarjan
2014](Z-bibliography.md#ref-larkin2014) the fastest one with pointers in
practice. `PairingHeap< T , P , Aux >` is one heap-ordered tree in the form
child-sibling. Each node points to its leftmost child and to its right
sibling, and back to its left sibling (or to its parent, if it is the leftmost
child); a node is thus cut from its tree in $O( 1 )$. Two trees are *linked*
by making the root of larger priority the leftmost child of the other one,
with one comparison and $O( 1 )$ updates of the links.

`insert()` links a tree of one node with the root, and `decrease()` cuts the
node with its subtree (unless it is the leftmost child and still not smaller
than its parent) and links it with the root. `deleteMin()` removes the root and
joins its children by two passes. Its first pass links them in pairs from the
left, and its second links the results from the right into one tree ([Figure
9.14](09-priority.md#fig-9-14)). No balance is kept, and hence the analysis is
that of a self-adjusting structure.

The public members of `PairingHeap` are the following:

```cpp
// declarations of <ADS/priority/PairingHeap.h>
template< class T , std::totally_ordered P = int , bool Aux = false ,
          class A = HugePageAllocator< T > >
class PairingHeap
{
 public:
 using Handle = Node *;
 PairingHeap( void );
 explicit PairingHeap( const A & alloc );
 bool empty( void ) const;
 int size( void ) const;
 const T & min( void ) const;
 const P & minPriority( void ) const;
 Handle insert( const T & x , const P & p );
 T deleteMin( void );
 void decrease( Handle x , const P & p );
 T erase( Handle x );
 void increase( Handle x , const P & p );
 void update( Handle x , const P & p );
 };
```

<span id="alg-9-5"></span>**Algorithm 9.5.** The operations of
`PairingHeap` ([Fredman et al. 1986](Z-bibliography.md#ref-fredman1986);
[Stasko and Vitter 1987](Z-bibliography.md#ref-stasko1987) for `Aux`).

--8<-- "generated/PairingHeap-insert.pseudo.md"

--8<-- "generated/PairingHeap-deleteMin.pseudo.md"

--8<-- "generated/PairingHeap-decrease.pseudo.md"

![Figure 9.14. `deleteMin()` on a pairing heap whose root 2 has the children 9, 4, 8, 5, 7, 3 (the leftmost first): the first pass links them in pairs from the left into 4, 5 and 3, the second links the results from the right, 5 under 3 and then 4 under 3 (orange the roots that lose a link).](../figures/prio-pairing.svg){#fig-9-14}

The bounds known for the two passes are $O( \log n )$ amortized for
`deleteMin()` ([Fredman et al. 1986](Z-bibliography.md#ref-fredman1986)), $O( 1
)$ amortized for `insert()` on the sequences with no `decrease()` ([Iacono
2000](Z-bibliography.md#ref-iacono2000)), and $O( 2^{2 \sqrt{\log \log n}}
)$ amortized for `decrease()` and, with it, for `insert()` ([Pettie
2005](Z-bibliography.md#ref-pettie2005)). However, [Fredman
1999](Z-bibliography.md#ref-fredman1999) proved that `decrease()` needs
$\Omega( \log \log n )$ amortized in this family of heaps, against the $O( 1 )$
of the Fibonacci heap, and a variant of [Elmasry
2009](Z-bibliography.md#ref-elmasry2009) attains $O( \log \log n )$. We do not
reproduce these analyses, which take a potential on the sizes of the subtrees
(in the spirit of the splay trees of [chapter 8](08-tree.md#ch-8)) and are well
beyond the scope of a manual.

With `Aux` true the heap is the auxiliary two-pass variant of [Stasko and
Vitter 1987](Z-bibliography.md#ref-stasko1987). Here the trees of `insert()`
and of `decrease()` go to a list beside the root, with a pointer to the least
of the roots, and each costs one comparison. Then `deleteMin()` first joins
that list by the multipass pairing (the trees linked in pairs from the front of
a queue, each result put at its back, until one tree is left) and links it with
the root. It typically pays when the insertions outnumber the extractions;
the bounds above are those of the two passes alone, and we give none for
this variant. Both
passes run in place on the sibling pointers, with no stack and no vector, and
the nodes come from an `ObjectPool` (test `heaps.pairing-heap`).

Beyond the PRIORITYQUEUE, `erase()` removes the node of any handle. First, the
node is cut from its siblings, its children are joined by the two passes
in its place, and the tree that results is linked with the root (or put in
the list beside it, with `Aux`). Hence `erase()` costs as a `deleteMin()`
on the subtree of the node, $O( \log n )$ amortized. A raise of a priority
by `increase()` cannot leave the node in its place, since its children may
now be smaller than it: the node is taken out in the same way and inserted
again alone, with the same handle, at the same cost. Finally, `update()`
takes `decrease()` or `increase()` as the new priority requires (test
`engineered_search.pairing-heap-erase`).

--8<-- "generated/PairingHeap-erase.pseudo.md"

--8<-- "generated/PairingHeap-increase.pseudo.md"

The same trees serve a program that keeps many small heaps of the nodes of
one array and moves the nodes among them, e.g., the edges of a graph, each in
the heap of its class, in the perfect matchings of
[§14.11.4](14-graph.md#sec-14-11-4): `IntrusivePairingHeap< N >` (since 0.2.0,
beyond the book) is the two-pass heap of a node type $N$ of the caller, with
the members `priority`, `child`, `next` and `prev` of the nodes above, and is
only its root, with no pool and no item. A node is in at most one heap at a
time, and moves from one to another by `erase()` and `insert()`, with no
allocation; the linking, the two passes and the cut are those of `PairingHeap`,
shared by the two classes, and so are the costs (test
`engineered_search.intrusive-pairing-heap`). Its public members are

```cpp
// declarations of <ADS/priority/PairingHeap.h>
template< class N >
class IntrusivePairingHeap
{
 public:
 [[nodiscard]] bool empty( void ) const;
 [[nodiscard]] N * min( void ) const;
 void insert( N * x );
 void erase( N * x );
 void clear( void );
 };
```

where `clear()` forgets all the nodes, whose links the caller resets before
it inserts them again.

## 9.9 Monotone queues of integer keys {#sec-9-9}

On a monotone queue whose keys are "small" integers, the least key can be found
by the position of the keys in an array instead of by comparisons. The three
queues of this section have no `decrease()`, as in the lazy deletion of
[§9.1](09-priority.md#sec-9-1), and a key pushed must not be smaller than the
last one extracted, $\ell$, which is the precondition that their contracts
check.

The radix heap of [Ahuja, Mehlhorn, Orlin and Tarjan
1990](Z-bibliography.md#ref-ahuja1990), `RadixHeap< T , K , B >`, splits a key
$x$ of $W$ bits into $\lceil W / B \rceil$ digits of $B$ bits, $B = 4$ by
default (a signed key has its sign bit flipped, which keeps the order). It
puts the item in the bucket

$$
( r , x_r ) , \text{ of index } 2^B r + x_r , \qquad r \text{ the digit of
the highest bit in which } x \text{ and } \ell \text{ differ} , \tag{9.6}
$$

where $x_r$ is the digit $r$ of $x$, and $r = 0$ if $x = \ell$
([Figure 9.15](09-priority.md#fig-9-15)). Its buckets are vectors used as
stacks, a mask of bits marks the buckets in use, and each bucket records
the least key it holds.

<span id="lem-9-14"></span>**Lemma 9.14.** *Let $x , y \ge \ell$. If the
bucket of $x$ has a smaller index than that of $y$, then $x < y$; and the
keys of a bucket of the row $r = 0$ are all equal.*

*Proof.* The key $x$ agrees with $\ell$ above its digit $r$, and when
$r > 0$ its digit $r$ is larger than that of $\ell$, since $x > \ell$. If
$y$ lies in a higher row $r' > r$, then $x$ agrees with $\ell$ on the digit
$r'$ and above, while $y$ agrees with $\ell$ above $r'$ and exceeds it on
the digit $r'$; hence $y > x$. If $y$ lies in the same row, both agree with
$\ell$ above the digit $r$, and their digits $r$, i.e., the indices of the
buckets, decide. In the row 0, $x$ and $\ell$ differ at most in the last
digit, which is the index of the bucket, and two keys of one bucket are
therefore equal. $\square$

Hence the least key is in the first bucket in use, which the mask gives by its
lowest bit. If that bucket lies in the row $r > 0$, its least key becomes the
new $\ell$, and its items move to the buckets that (9.6) gives for it, all in
rows below $r$. The other buckets, all of larger index, keep their items: a key
of a row $r' \ge r$ agrees with the new $\ell$ on the same digits as with the
old one.

The public members of `RadixHeap` are the following:

```cpp
// declarations of <ADS/priority/RadixHeap.h>
template< class T , std::integral K = std::uint32_t , unsigned B = 4 ,
          class A = std::allocator< T > , class Policy = NoObservers >
class RadixHeap
{
 public:
 void push( const T & x , K k );
 const T & top( void );
 K topKey( void );
 K peekKey( void ) const;
 T pop( void );
 template< class F >
 void extractBelow( K limit , F && f );
 bool empty( void ) const;
 std::size_t size( void ) const;
 void clear( void );
 };
```

--8<-- "generated/RadixHeap-push.pseudo.md"

--8<-- "generated/RadixHeap-pop.pseudo.md"

![Figure 9.15. A radix heap with $W = 8$ and $B = 2$: the buckets $( r , x_r )$, the row $r$ being the digit of the highest bit in which a key differs from $\ell$. With $\ell = 20 = 00\,01\,01\,00_2$ the key 26 differs from it first in the digit 1, whose value is 2, and goes to the bucket $( 1 , 2 )$ with 25; once 20, 21 and 23 are out, the first bucket in use is $( 1 , 2 )$, its least key 25 becomes $\ell$, and its two keys move to the row 0 (orange), while 45 and 100 stay where they are.](../figures/prio-radix.svg){#fig-9-15}

<span id="lem-9-15"></span>**Lemma 9.15.** *Starting from an empty radix
heap, any sequence of $p$ pushes and $q$ pops costs
$O( p \, W / B + q \, 2^B W / ( 64 B ) )$ time; hence, when every item
pushed is also popped, `push()` costs $O( 1 )$ and `pop()`
$O( W / B + 2^B W / ( 64 B ) )$ amortized. If every key pushed lies in
$[ \ell , \ell + C ]$ for the $\ell$ of its push, an item moves at most
$1 + \lceil \log_2 C \rceil / B$ times, and with $B = 1$ a `pop()` costs
$O( \log C + W / 64 )$ amortized.*

*Proof.* An item only moves to lower rows, hence at most $\lceil W / B \rceil -
1$ times. With the potential $\Phi = \sum_x \mathrm{row}( x )$, a push raises
$\Phi$ by at most $\lceil W / B \rceil - 1$, each move lowers it by at least 1
and thus costs nothing amortized, and what is left of a `pop()` is the scan of
the mask, $2^B \lceil W / B \rceil$ bits in words of 64; when every item pushed
is popped, the rise of $\Phi$ at its push can be charged to its pop instead. In
a band, a key may still lie in a high row, since a carry changes high bits:
with $B = 1$, $\ell = 7$ and $x = 8$ differ in the bit 3. Let $x$ be moved for
the first time from the bucket $( r , x_r )$, $r > 0$, and let $Q$ be $x$ with
its digits below $r$ set to zero, a multiple of $2^{B r}$. The old $\ell$ has
the digit $r$ smaller than that of $x$ and the same digits above it, and hence
$\ell < Q$ and $x \le \ell + C < Q + C$. The new $\ell$ is a key of that
bucket, and so is not smaller than $Q$; it and every later $\ell$ while $x$ is
in the heap lie in $[ Q , x ]$. Let $c = \lceil \log_2 C \rceil$. If $C \le
2^{B r}$, $Q$ is also a multiple of $2^c$, and $x$ and every later $\ell$ lie
in one aligned block of $2^c$ integers. They thus differ only in their lowest
$c$ bits, and the row of $x$ is at most $c / B$. If $C > 2^{B r}$, its new row
is below $r < c / B$. Each later move lowers the row by at least 1, which gives
at most $1 + c / B$ moves in all. $\square$

The precondition of `push()` is that the key is not smaller than any key
extracted, by `pop()` or by `extractBelow()` (below), or read by `top()`
and `topKey()`; the heap keeps the largest of these keys apart from $\ell$,
which `extractBelow()` does not raise to the keys that it extracts, and
checks the key pushed against it (the structure itself needs only a key
not smaller than $\ell$). `peekKey()` reads the least key from the first
bucket in use without moving any bucket, and does not count as a read, so
that the keys pushed next need only be not smaller than the keys
extracted. Instead, `top()` and `topKey()` make the first bucket one of
the row 0, and therefore raise $\ell$; the heap remembers that bucket for
the next read, and `extractBelow()`, which may move $\ell$ and refill the
row 0, makes the next `top()` look for the first bucket again (since 0.2.0;
before, a `top()` after it could return a key of the bucket of the last
top that was not the least, and `topKey()` a key already extracted). Its
digits of $B$ bits are the two-level heap of the paper, which trades fewer
moves for more buckets; with $B = 1$ it is the radix heap of the paper.

`DialQueue< T , K >` is the queue of [Dial
1969](Z-bibliography.md#ref-dial1969) on a circular window of $N$ buckets (the
$W$ of the header, renamed here since $W$ is the width of a key). $N$ is the
least power of two above the argument $c$ of the constructor, 1023 by default,
and 64 at least. A key $k$ with $k - \ell < N$ goes to the bucket $k \bmod N$,
a vector used as a stack, and a key beyond the window goes to an overflow,
which is a `RadixHeap` ([Figure 9.16](09-priority.md#fig-9-16)). A bit per
bucket records whether it is in use, so that the next key in use is found by a
scan of $N / 64$ words at most, from the bucket of $\ell$ around the circle.

The public members of `DialQueue` are the following:

```cpp
// declarations of <ADS/priority/DialQueue.h>
template< class T , std::integral K = std::uint32_t ,
          class Policy = NoObservers >
class DialQueue
{
 public:
 explicit DialQueue( std::size_t c = 1023 );
 void push( const T & x , K k );
 const T & top( void );
 K topKey( void );
 T pop( void );
 bool empty( void ) const;
 std::size_t size( void ) const;
 void clear( void );
 std::size_t window( void ) const;
 };
```

--8<-- "generated/DialQueue-push.pseudo.md"

--8<-- "generated/DialQueue-pop.pseudo.md"

![Figure 9.16. The queue of Dial with a window of $N = 8$ buckets (drawn smaller than the 64 at least of the code) and $\ell = 13$: two items of key 13 and the keys 14, 17 and 20 lie in the buckets of their residues modulo 8, the keys 30 and 41, beyond $\ell + N$, in the overflow; the bits of \textit{used} give the next bucket in use by a scan of words.](../figures/prio-dial.svg){#fig-9-16}

<span id="lem-9-16"></span>**Lemma 9.16.** *If every key pushed lies in
$[ \ell , \ell + C ]$ with $C < N$, the overflow is never used, two keys in
one bucket are equal, and the least key is in the first bucket in use from
that of $\ell$ around the circle; `push()` then takes $O( 1 )$ time and
`pop()` $O( 1 + N / 64 )$.*

*Proof.* Since $\ell$ never decreases, the keys in the queue lie in
$[ \ell , \ell + N )$. The residues modulo $N$ of these $N$ consecutive
integers are distinct, and come in the order of the keys from the residue
of $\ell$ around the circle. $\square$

When the overflow holds a key smaller than the first bucket in use (or the
buckets are empty), its least key becomes $\ell$. Its items in the new window
then move to the buckets, each once, a bucket of the radix heap at a time
(`RadixHeap::extractBelow()`, whose pseudocode follows). Thus a key pushed far
beyond the window costs its moves in the radix heap and one move into the
window. In this way, the scan by words replaces the scan of the buckets one by
one of the original queue, $O( 1 + C )$, and `window()` gives $N$ ([Cherkassky,
Goldberg and Radzik 1996](Z-bibliography.md#ref-cherkassky1996) compare these
queues for the shortest paths).

--8<-- "generated/RadixHeap-extractBelow.pseudo.md"

`BucketQueue< T , K >` applies the scan of Dial to two keys: the first, $f$,
orders the items, and the second, $g$, breaks the ties toward the largest,
the last item pushed first among equal pairs, which is the order of the search
A* (least $f$, ties toward the deeper nodes). It is the two-level queue of
the search code of [Burns, Hatem, Leighton and Ruml
2012](Z-bibliography.md#ref-burns2012), with no monotonicity required. Its
outer level is a vector of *layers* indexed by $f$, scanned forward from a
lazy least $f$ that only moves forward between two pushes of a smaller $f$. A
layer, i.e., the items of one $f$, keeps a LIFO list per $g$ in one of two
ways ([Figure 9.17](09-priority.md#fig-9-17)). The lists of $g < D$
($D = 256$) are *dense*: an array of heads indexed by $g$, the first $S = 4$
in the layer itself and the others in a vector, scanned backward from a bound
that only moves down between two pushes of a larger $g$. The lists of
$g \ge D$ are *runs* while they are at most $R = 64$: a vector of pairs
$( g , h )$, $h$ the head of the list of $g$, sorted by increasing $g$, whose
last pair is the top of the layer. A push of any $g \ge D$ (new or not) into a
layer of $R$ runs turns the layer dense on all its $g$, by moving the heads of
the runs (not the items) into an array as long as the largest $g$. The layer
stays dense until it empties; it then frees the array and is sparse again.

The order among the items of one $f$ is a policy, the third parameter of
`BucketQueue< T , K , Tie >` (`Ties` in the class). `LargestSecondKey`, the
default, is the order above, while `LeastSecondKey` takes the least $g$ first,
and among equal pairs the last item pushed, i.e., the lexicographic order of
the pairs $( f , g )$, which is that of the keys $( k_1 , k_2 )$ of LPA*
([Koenig, Likhachev and Furcy 2004](Z-bibliography.md#ref-koenig2004)), $k_1$
the estimate of the cost through a node and $k_2$ its cost from the start. The
two policies are mirror images: with the least $g$ first, the bound of the
dense lists is scanned forward and moves only up between two pushes of a
smaller $g$, the runs are kept by decreasing $g$, so that their last one is
still the top, and a layer gives its dense lists, all of $g < D$ while it has
runs, before its runs. The costs of [Lemma 9.17](09-priority.md#lem-9-17) hold
for both, and the policy is read by `if constexpr`, so that neither order
tests the other one at run time (test
`engineered.bucket-queue-lexicographic`). The last parameter (since 0.2.0) is
the shift policy of `DaryHeap` ([§9.4](09-priority.md#sec-9-4)) on the first
key: with
`ShiftKeys<>` the queue keeps the layer of $f$ at the index $f - o$, adds $o$
to every $f$ that it gives (`topF()`, `topEntry()`, `popEntry()` and the
events, the comparison of `extract()` included), and `shift_all( delta )`
moves $o$ and tells `Shifted< Key , K >`; a push of $f$ needs $f \ge o$, so
that the index of its layer is not negative, which holds for the keys of a
search that only rise after a shift.

The public members of `BucketQueue` are the following:

```cpp
// declarations of <ADS/priority/BucketQueue.h>
template< class T , std::integral K = int , BucketTie Tie = LargestSecondKey ,
          class Policy = NoObservers , class Sh = NoShift >
class BucketQueue
{
 public:
 static constexpr bool shifts = Off::on;
 using Offset = typename Off::type;
 struct Entry
 {
  T item;
  K f , g;
  };
 void push( const T & x , K f , K g );
 const T & top( void );
 K topF( void );
 K topG( void );
 T pop( void );
 Entry popEntry( void );
 struct TopEntry
 {
  const T & item;
  K f , g;
  };
 TopEntry topEntry( void );
 bool empty( void ) const;
 std::size_t size( void ) const;
 void clear( void );
 void shift_all( const Offset & delta )
  requires shifts
 ;
 const Offset & offset( void ) const
  requires shifts
 { ... }
 void prefetch( std::size_t d = 1 );
 template< class F >
 void prefetch( std::size_t d , F && f );
 std::size_t bytes( void ) const;
 static constexpr std::size_t cellBytes( void );
 };
```

--8<-- "generated/BucketQueue-push.pseudo.md"

--8<-- "generated/BucketQueue-top.pseudo.md"

--8<-- "generated/BucketQueue-pop.pseudo.md"

![Figure 9.17. A `BucketQueue`: the layers by $f$, the least in use $f = 5$ (violet), with its dense heads by $g$, and the layer $f = 7$ with two runs of $g \ge 256$; `top()` is the head of the list of the largest $g$ of the least layer, the last item pushed with that pair of keys.](../figures/prio-bucket.svg){#fig-9-17}

<span id="lem-9-17"></span>**Lemma 9.17.** *Between two times at which a
layer is empty, let it receive $m$ pushes and as many pops, and let $u$
be the sum, over the pushes into its dense lists, of the amount by which
each push raises the bound of the scan ($g$ minus the bound, when
positive, the bound being 0 at a push into the empty layer). Then the
operations on the layer cost $O( m + u )$ if no push of a $g \ge D$ meets
the layer with $R$ runs (which holds, e.g., when its items have fewer than
$R$ distinct $g \ge D$), and $O( m + u + G )$ otherwise, $G$ the largest
$g$ pushed into it. Furthermore, $u < D$ in the first case, and $u \le G$
in the second, when all the pushes come before all the pops; with the
pushes and the pops interleaved, $u$ may reach $\Theta( m D )$.*

*Proof.* A push to the runs costs $O( 1 )$ when its $g$ is not below the
last, and $O( \log R + R ) = O( 1 )$ otherwise, since $R$ is a constant and
the shift moves at most $R$ runs; a pop takes the head of the last run in
$O( 1 )$. A step of the scan of the dense lists lowers the bound by one,
the bound is never negative, and only a push raises it; hence the steps
are at most $u$, and the rest of a push or a pop on the dense lists costs
$O( 1 )$. The conversion and the array that follows it cost $\Theta( G )$
more, to allocate and to set, and the conversion needs $R$ runs, i.e.,
more than $R$ pushes. When the pushes come before the pops, the bound only
grows while they last, from 0 to the largest $g$ of the dense lists, which
is below $D$ without conversion and at most $G$ with it, and $u$ is that
largest $g$. Finally, with $m / 2$ items of $g = 0$ pushed first, each
round of a push of $g = D - 1$ and two pops raises the bound by $D - 1$
and costs a scan of $D - 1$ steps at its second pop, which gives
$\Theta( m D )$ over $m / 2$ rounds. $\square$

In particular, a layer that is filled and then emptied costs $O( m + D )$,
or $O( m + D + G )$ after a conversion, i.e., $O( 1 + ( D + G ) / R )$ per
push in the second case, which is the use of the least layer by a search
A* that pops the nodes of one $f$ before it pushes any other of that $f$;
the queue gives no such bound when it alternates pushes of large $g$ with
pops in the same layer. Note that a dense array by itself would
cost $\Theta( G )$ at each filling of a layer,
even of one item, which is the case of the least layer of a search whose
nodes come in small batches. A binary heap per layer would cost
$O( \log m )$ per operation, more than the dense lists on a layer of many
items, and would lose the order of the lists, which the view walks (the
layers by increasing $f$, then the lists by decreasing $g$, each from its
last item). The items lie in cells (the `Cell`, with the index of the next
cell of its list), kept in blocks of $2^{16}$; the first block grows as a
vector up to that size, and the others are allocated whole, so that a full
block never moves and a growth past the first block copies no cell, where a
vector that doubles holds the old cells and the new ones at once. The price
is a load of the address of the block at each access to a cell. Freed by the
pops, the cells form a
list that the pushes take first, and no operation calls the allocator once
the cells have grown to the largest size of the queue; the vectors of runs
of the layers that empty are kept for the next layers that need one. The
memory is

$$
O\Bigl( n + F + \sum_f H_f + R L \Bigr) \text{ words,} \tag{9.7}
$$

$F$ the largest $f$ pushed, $H_f$ the heads of the layer $f$ while it is in
use (at most $D$ if it is sparse, its largest $g$ if it is dense) and $L$
the most layers that had runs at the same time. `topF()` and `topG()` read
the keys of the top, `topEntry()` returns the top with both keys as a
`TopEntry`, whose item is a reference into the queue valid up to its next
change, and `popEntry()` removes the top and returns it with both keys as
an `Entry`; both find the top once instead of three times (tests
`engineered.bucket-queue`, `engineered.bucket-queue-sparse`,
`heaps.bucket-queue-cells` and `heaps.bucket-queue-blocks`).

A cell holds the item and the index of 32 bits of the next cell, in
`cellBytes()` (since 0.2.0) bytes. These are 8 for an item of 4 bytes (e.g.,
the index of a
node in an arena, cf. [§5.4](05-memory.md#sec-5-4)), and 16 for a pointer on a
machine of 64 bits, where the alignment of the pointer pads the index.
`bytes()` (since 0.2.0) is the memory of the queue, i.e., the blocks of the
cells and the
vectors of the layers, of their dense heads and of the runs at their capacity,
in $O( F + L )$ time, which a search adds to its count of the memory per node.
We give the queue a prefetch too (since 0.2.0). `prefetch( d )` issues the
prefetch of the
first $d$ items of the list of `top()`, i.e., of the next items of `pop()` as
long as that list lasts. It asks for the objects that they point to when `T` is
a pointer, and for their cells otherwise, while `prefetch( d , f )` calls `f`
on those items, for the caller to prefetch what an item refers to (e.g.,
`at( i )` of the arena of the nodes). A search calls it after a pop, and the
node of the next top, which the test of a stale entry reads at the next pop, is
then on its way from the memory during the expansion. Both forms move the lazy
bounds of the scans as `top()` does, and are otherwise reads of the queue;
hence the costs of [Lemma 9.17](09-priority.md#lem-9-17) hold with each call
counted as a `top()` plus $O( d )$ (test `heaps.bucket-queue-prefetch`).

The outer level adds the scan for the least $f$, which a bound of the same
kind covers. Let $\varphi$ be the least $f$ known to the queue: a push sets
it to its $f$ when the queue is empty or when $f < \varphi$, and `top()`
and `pop()` move it forward to the first layer in use.

<span id="lem-9-18"></span>**Lemma 9.18.** *Over any sequence of
operations, the scans of the outer level make at most
$F + \sum ( \varphi - f )$ steps, $F$ the largest $f$ pushed and the sum
over the pushes of an $f < \varphi$; hence
at most $2 F$ steps in all when no push has an $f$ smaller than the last
$f$ popped.*

*Proof.* A step of a scan raises $\varphi$ by 1, a push lowers it by
$\varphi - f$ when $f < \varphi$ and otherwise leaves it or, into an empty
queue, raises it, and $\varphi$ stays between 0 and $F$, since a scan stops
at a layer in use. The steps are thus at most $F$ plus the total of the
lowerings. A pop leaves $\varphi$ at the $f$ that it
popped, and pushes only lower it; hence, when no push has an $f$ smaller
than the last $f$ popped, no push after the first pop lowers $\varphi$,
and those before it lower it by at most $F$ in all, from the $f$ of the
first push down to the least $f$ pushed. $\square$

In the search A* with a consistent estimate, whose pops come by
nondecreasing $f$ and whose pushes are not below the $f$ of the node
expanded, the outer level thus costs $O( F )$ in all, i.e., $O( 1 )$
amortized per operation when the operations are $\Omega( F )$.

`BucketHeap< E , C >` puts a `BucketQueue` behind the interface of a heap
of pairs $( k , x )$, whose key $k$ of 64 bits is made by `packFG( f , g )`
from two keys of 32 bits: $f$ in the high half and the complement of $g$ in
the low one, so that the keys under `std::less` come by least $f$ and then
by largest $g$, the order of `LargestSecondKey`, and `keyF()` and `keyG()`
give the two keys back. The queue keeps the items with their $f$ and $g$,
and the pair is made again when it comes out. It is the inner queue of a
`MultiQueue` over such keys ([§24.9](24-concurrent.md#sec-24-9)), whose
pushes and pops then take $O( 1 )$ amortized time with bounded keys, where
those of a heap take $O( \log m )$ (test
`engineered_queues.multi-queue-buckets`).

## 9.10 Double-ended queues {#sec-9-10}

A double-ended priority queue has both the best and the worst item at hand,
and removes either in logarithmic time, which a heap cannot do since its worst
item may be any of its leaves. `MinMaxHeap.h` has two realizations of plain
items ordered by `better()`, with `push()`, `min()`, `max()`, `popMin()` and
`popMax()`, besides `empty()`, `size()`, `reserve( n )` and `clear()`.

`MinMaxHeap< T , Better >` is the min-max heap of [Atkinson, Sack, Santoro and
Strothotte 1986](Z-bibliography.md#ref-atkinson1986): a binary heap in a
vector whose levels alternate, a node of an even level (the root's) being not
worse than any item of its subtree and a node of an odd level not better
([Figure 9.18](09-priority.md#fig-9-18)). Hence the best item is the root, and
the worst is the worse of its children, or the root if it is alone. An item
pushed is swapped at most once with its parent, to reach a level of the right
kind, and then moved up by its grandparents. A removal leaves a hole at the
root (or at the child that held the worst), which is filled from the bottom
up, as in the heapsort of Floyd and Wegener (since 0.2.0): while the hole has
4 grandchildren it takes the best of them, 3 comparisons per two levels, since
each child of the hole, on the other kind of level, is not better than its own
children; at the last level it takes the best grandchild, or a child better
than all of them, and is then a leaf, where the last item goes and moves up
as a push. The walk from the top of the paper compares the item with its up
to 2 children and 4 grandchildren, and with the parent of the grandchild it
lands on; as counted by cachegrind, the hold model on $2^{16}$ items at both
ends takes half the instructions and a third of the mispredicted branches of
it.

The public members of `MinMaxHeap` are the following:

```cpp
// declarations of <ADS/priority/MinMaxHeap.h>
template< class T , class Better = std::less< T > >
class MinMaxHeap
{
 public:
 explicit MinMaxHeap( Better better = Better() );
 void push( const T & x );
 const T & min( void ) const;
 const T & max( void ) const;
 T popMin( void );
 T popMax( void );
 bool empty( void ) const;
 std::size_t size( void ) const;
 void reserve( std::size_t n );
 void clear( void );
 };
```

--8<-- "generated/MinMaxHeap-push.pseudo.md"

--8<-- "generated/MinMaxHeap-popMin.pseudo.md"

--8<-- "generated/MinMaxHeap-popMax.pseudo.md"

`IntervalHeap< T , Better >` is the interval heap of [van Leeuwen and Wood
1993](Z-bibliography.md#ref-vanleeuwen1993): the items two by two in the nodes
of a complete binary tree, each node an interval
$[ \mathit{lo} , \mathit{hi} ]$ with

$$
\mathit{lo}( q ) \preceq \mathit{lo}( j ) \preceq \mathit{hi}( j )
\preceq \mathit{hi}( q ) , \qquad q \text{ the parent of } j , \tag{9.8}
$$

where $\preceq$ is the order of `better()`. The $\mathit{lo}$ of the nodes
form a heap for the best item, the $\mathit{hi}$ a heap for the worst, and
the root holds both ends. A walk of either kind costs at most two
comparisons per level, on a tree of half the height of a binary heap, with
the two items of a node in one line of the cache.

The public members of `IntervalHeap` are the following:

```cpp
// declarations of <ADS/priority/MinMaxHeap.h>
template< class T , class Better = std::less< T > >
class IntervalHeap
{
 public:
 explicit IntervalHeap( Better better = Better() );
 void push( const T & x );
 const T & min( void ) const;
 const T & max( void ) const;
 T popMin( void );
 T popMax( void );
 bool empty( void ) const;
 std::size_t size( void ) const;
 void reserve( std::size_t n );
 void clear( void );
 };
```

--8<-- "generated/MinMaxHeap-IntervalHeap-push.pseudo.md"

The item of `push( x )` of both heaps may be one of the heap, e.g.,
`h.push( h.min() )`: on a sorted run, whose undoing shifts or frees the
items, the heap copies $x$ first, and `IntervalHeap` compares the item
stored instead of $x$ after the vector grows (since 0.2.0,
[§1.7.1](01-introduction.md#sec-1-7-1)).

--8<-- "generated/MinMaxHeap-IntervalHeap-popMin.pseudo.md"

--8<-- "generated/MinMaxHeap-IntervalHeap-popMax.pseudo.md"

![Figure 9.18. The same 13 items in a min-max heap (top), whose levels alternate between the order for the least item and that for the greatest, the least 2 at the root and the greatest 70 among its children, and in an interval heap (bottom), whose nodes are intervals contained in the interval of their parent.](../figures/prio-minmax.svg){#fig-9-18}

<span id="lem-9-19"></span>**Lemma 9.19.** *In a min-max heap the best item
is the root and the worst is the worse of the children of the root; in an
interval heap both are in the root. A push makes $O( \log n )$
comparisons in either heap, and so does a removal of either end, as long as
the items are kept as a heap.*

*Proof.* In a min-max heap each item is in the subtree of the root, whose
level is even, and in the subtree of one of the children of the root, whose
level is odd. In an interval heap, (9.8) gives by induction
$\mathit{lo}( \mathrm{root} ) \preceq x \preceq \mathit{hi}( \mathrm{root} )$
for each item $x$. Each walk visits one node per level, or per two levels
with the grandchildren, and looks at a constant number of items there.
$\square$

In both heaps, a run of removals with no push in between sorts the items once
it is as long as $\max\{ 64 , n / 8 \}$ (by the radix sort of [chapter
12](12-sort.md#ch-12) for the numbers and the pairs of numbers in the order of
`std::less` or `std::greater`, through `OrderKey.h`). Then the rest of the run
takes them from the two ends of the sorted array in $O( 1 )$ each, as a
balanced tree would. In turn, the next push makes the array a heap again in $O(
n )$ time: an interval heap straight from the sorted items, the node $j$
holding the $j$-th best and the $j$-th worst, and a min-max heap by the
construction from the bottom up of the paper.

<span id="lem-9-20"></span>**Lemma 9.20.** *With the sort of the runs of
removals, each removal and each push of a min-max heap or of an interval
heap costs $O( \log n )$ amortized (the first push after a sort costs
$\Theta( n )$ by itself).*

*Proof.* A sort costs $O( n \log n )$, and the construction of a heap that
follows it $O( n )$. We charge both to the removals of the run that caused
the sort, which are at least $n / 8$, i.e., $O( \log n )$ each. $\square$

The tests `heaps.double-ended-heaps` and `heaps.large-heap-audits` check
both heaps against a multiset, through runs of removals on sorted items and
the pushes that make them heaps again.

These heaps (and the sequence heap of [§9.12](09-priority.md#sec-9-12)) take
the keys of the numbers from `OrderKey.h`, whose functions and constants lie
in the namespace `ADS::detail`, since they serve the realizations and are not
meant for the user. There `orderKey( x )` maps a number of at most 8 bytes, or
a pair of numbers of at most 8 bytes in all (`IsNumberPair`, the concept
`OrderKeyed`), to an unsigned word whose order is that of the items. For a
number, it is the key of the radix sort: the sign bit flipped for a signed
integer, all the bits flipped for a negative floating point number and the
sign bit otherwise. For a pair, it is the key of its first item followed by
that of the second, and `orderKeyBy< C >( x )` complements it for
`std::greater` (the constants `kAscending`, `kDescending` and `kKeyed` of the
header tell, at compile time, whether an order is one of the two and has
keys). A comparison of two keys is then a comparison of two words, which the
compiler usually makes with no jump (a comparison of two pairs takes two),
and the keys give the radix sort its digits. Two items equal in the order have
the same key, but for the floating point zeros, $-0$ before $+0$, which only
breaks a tie and refines the order. The first item of a pair is the exception:
it takes the key of `orderedBits()` of `RadixSort.h`, where $-0$ has the key
of $+0$ (since 0.2.0), since a key that put $-0$ first would let the first item
of a pair override the second, and a `SequenceHeap`, which compares some items
by their keys and others by the comparator, would then follow two orders; a
NaN, which has no place in the order, has one among the keys.

## 9.11 Merging sorted sequences {#sec-9-11}

The merge of $k$ sorted sequences extracts at each step the least of their
first items. A heap of the $k$ first items does it with a `pop()` and a
`push()`, up to $3 \lfloor \log_2 k \rfloor$ comparisons, or with a
replacement of its top in one walk down, up to $2 \lfloor \log_2 k \rfloor$,
as in [Morin 2013, exercise 10.11](Z-bibliography.md#ref-morin-cpp)
([§9.4](09-priority.md#sec-9-4)). The *tree of losers* of a tournament ([Knuth
1998, §5.4.1](Z-bibliography.md#ref-knuth1998v3)) does it with half as many.
`LoserTree< T , C >` has the $k$ players (the sequences) as the leaves of a
complete binary tree laid out as a heap: the leaf of the player $i$ is the
node $k + i$, and the parent of the node $v$ is $\lfloor v / 2 \rfloor$. Each
internal node keeps the *loser* of the match played there, and the node 0 the
overall winner, i.e., the player of least key and, among equal keys, of least
index. A merge through the tree is thus stable; a player that ran out loses
all its matches ([Figure 9.19](09-priority.md#fig-9-19)).

The public members of `LoserTree` are the following:

```cpp
// declarations of <ADS/priority/LoserTree.h>
template< class T , class C = std::less<> >
class LoserTree
{
 public:
 explicit LoserTree( std::vector< std::optional< T > > keys , C less = C() );
 std::size_t players( void ) const;
 bool empty( void ) const;
 std::size_t winner( void ) const;
 const T & top( void ) const;
 void replace( std::optional< T > key );
 };
```

--8<-- "generated/LoserTree-build.pseudo.md"

When the winner gets its next key, or runs out, `replace()` replays only
the matches on the path from its leaf to the root, each against the loser
stored there.

--8<-- "generated/LoserTree-replace.pseudo.md"

![Figure 9.19. A tree of losers of 8 players: the internal nodes hold the losers of their matches (player:key), the node above the root the winner p1. `replace(11)` gives p1 the key 11 and replays the three matches of its path: p1 beats p0 (12), loses to p3 (9), which in turn loses to p5 (7), the new winner (violet the path, orange the new key and the new winner).](../figures/prio-loser.svg){#fig-9-19}

<span id="lem-9-21"></span>**Lemma 9.21.** *A replay makes
$\lfloor \log_2 k \rfloor$ or $\lceil \log_2 k \rceil$ comparisons, and the
merge of $n$ items in all through `kWayMerge()` makes at most*

$$
n \lceil \log_2 k \rceil + k \tag{9.9}
$$

*comparisons, the term $k$ for the construction.*

*Proof.* Its construction plays each of the $k - 1$ matches once, after
which each internal node holds the loser of the match between the winners
of its two subtrees, and the node 0 the winner. When the winner changes its
key, only the matches on its path can change. At each node of the path the
new candidate meets the winner of the other subtree, which did not change,
and this winner is the loser stored there; the winner of the match goes up
and the loser stays. Also, the path from a leaf $k + i$ to the root has
$\lfloor \log_2( k + i ) \rfloor$ internal nodes, i.e.,
$\lfloor \log_2 k \rfloor$ or $\lceil \log_2 k \rceil$, and a match on
equal keys is decided by the indices with the same single call of the
order. $\square$

--8<-- "generated/LoserTree-kWayMerge.pseudo.md"

`players()` gives $k$, `empty()` whether all the players have run out,
`winner()` the index of the winner and `top()` its key. In external memory the
same merge, fed by one block per sequence, is the step of the multiway
mergesort (cf. [chapter 23](23-external.md#ch-23)), and the tests
`pearls_io.ch5.loser-tree` and `pearls_io.ch5.merge-sorts` follow the notes of
[Ferragina 2023, chapter 5](Z-bibliography.md#ref-ferragina2023), which use a
heap of $k$ pairs for the same purpose.

`MultiwayMerge.h` engineers the merge in two ways. `FlatLoserTree< T , C >`
keeps in each of its $K - 1$ internal nodes ($K$ the power of two not below
$k$) the key of the loser together with its source, instead of the index of the
player. A replay thus reads only the array of the tree, and never the sequence
of a loser. A key of at most 16 bytes copied as bytes is kept by value, a
larger one by its address. On integers in their natural order (the constant
`kNaturalOrder`) a match compares the pairs (key, source) by two flags of the
keys and one of the sources, an exhausted source having the largest key and its
index with the highest bit set. Its matches are then made of flags, and the
swaps of the winner with the loser of a node of masks, with no jump. This
matters since the matches of a merge of random keys are won by either side with
probability $1 / 2$, which a predictor of branches gets wrong about half of the
time. The sources are given by `start( s , x )` before `build()`, and
`replaceTop( x )` and `exhaustTop()` replay the path of the winner, $\log_2 K =
\lceil \log_2 k \rceil$ matches; `sources()`, `empty()`, `winner()` and `top()`
read the tree. As in `LoserTree`, equal keys are won by the lower source, and a
merge through the tree is stable.

The public members of `FlatLoserTree` are the following:

```cpp
// declarations of <ADS/priority/MultiwayMerge.h>
template< class T , class C = std::less<> >
class FlatLoserTree
{
 public:
 explicit FlatLoserTree( std::size_t k , C less = C() );
 std::size_t sources( void ) const;
 void start( std::size_t s , const T & x );
 void build( void );
 bool empty( void ) const;
 std::size_t winner( void ) const;
 const T & top( void ) const;
 void replaceTop( const T & x );
 void exhaustTop( void );
 };
```

--8<-- "generated/MultiwayMerge-FlatLoserTree-build.pseudo.md"

--8<-- "generated/MultiwayMerge-FlatLoserTree-replaceTop.pseudo.md"

`multiwayMerge( R , out , less )` merges $k$ sorted ranges into an output
iterator. On contiguous ranges of items copied as bytes it builds a tree of
binary mergers (the halves of the sources below each node), with a buffer of 4
KiB at each internal node, filled lazily. A node merges its two children into
its buffer when the buffer runs out, a child being refilled when it runs out
in turn. This is the $k$-merger of the cache-oblivious funnelsort of [Frigo,
Leiserson, Prokop and Ramachandran 2012](Z-bibliography.md#ref-frigo2012),
made of binary mergers as [Brodal, Fagerberg and Vinther
2008](Z-bibliography.md#ref-brodal2008) engineered it. A merge of two goes by
stretches as long as the least of the room left in its two inputs and in its
output, $\min\{ | X | , | Y | , | O | \}$. Since each step takes one item from
one input, the steps of a stretch check no end. Each step is a comparison, a
store of the item picked by a mask and the advance of an input by the flag,
with no jump.

--8<-- "generated/MultiwayMerge-multiwayMerge.pseudo.md"

An item climbs $\lceil \log_2 k \rceil$ mergers, $O( n \log k )$ time in
all with the constant of a merge of two sequences, and the buffers take
$4 ( k - 1 )$ KiB, which fit in the cache for the fan-ins of the external
sorts. Items of more than 16 bytes in 3 or 4 ranges are merged by
computing at each step the least head of each pair and the least of the
two, with no jump, and an item is copied once. The input that gives the item
advances by its address; on ranges that share items, whose addresses then
match for two inputs at once, it advances by the outcomes of the
comparisons instead, so that each range gives each of its items once (since
0.2.0).
Two ranges are merged by
the step with no jump, one range is copied, and the other iterators and
types go through `FlatLoserTree`, in $O( n \log k + k )$ time. Such a tree of
losers with the keys in the nodes is that of [Knuth 1998,
§5.4.1](Z-bibliography.md#ref-knuth1998v3), whose cache behavior [Sanders
2000](Z-bibliography.md#ref-sanders2000) analyzed. Also the multiway merge of
the MCSTL ([Singler, Sanders and Putze
2007](Z-bibliography.md#ref-singler2007)) has the same tree, with branches
on the matches (tests `engineered_pearls.flat-loser-tree`,
`engineered_pearls.multiway-merge` and
`engineered_pearls.multiway-merge-large`).

## 9.12 A priority queue for the caches {#sec-9-12}

In the model of the cache, with $M$ items in the cache and $B$ in a block (a
line or a page), a heap of $n \gg M$ items misses the cache at almost each
level of a walk below the levels that fit, i.e., $\Theta( \log( n / M ) )$
times per operation, and the misses (not the comparisons) then typically
dominate its cost. The sequence heap of [Sanders
2000](Z-bibliography.md#ref-sanders2000), `SequenceHeap< T , Better >`, keeps
instead its items in sorted sequences, merged in large batches, so that its
memory is read and written in order ([Figure 9.20](09-priority.md#fig-9-20)).
New items go to an insertion heap $I$ of at most $m$ items, small enough to
stay in the first level of the cache, and the best items wait, sorted, in a
deletion buffer $D$. When $I$ is full, its items are sorted into a sequence
that joins the group 1. In general, the group $i$ holds up to $k$ sorted
sequences of at most $m k^{i - 1}$ items each, and a buffer of its best items,
refilled by merging its sequences; when a group is full, its sequences and the
buffer of the group $i + 1$ are merged into one sequence that joins the group
$i + 1$. Finally, the deletion buffer is refilled by merging the buffers of
the groups.

The public members of `SequenceHeap` are the following:

```cpp
// declarations of <ADS/priority/SequenceHeap.h>
template< class T , class Better = std::less< T > >
class SequenceHeap
{
 public:
 explicit SequenceHeap( Better better = Better() );
 void push( const T & x );
 const T & top( void );
 T pop( void );
 bool empty( void ) const;
 std::size_t size( void ) const;
 void clear( void );
 };
```

--8<-- "generated/SequenceHeap-push.pseudo.md"

--8<-- "generated/SequenceHeap-pop.pseudo.md"

![Figure 9.20. The parts of a sequence heap: the insertion heap I, the deletion buffer D, the groups of sorted runs with their buffers, and the bulk of the pushes into an empty heap with its buffer; the best item is the better of the top of I and the first item of D, and a full group merges its runs into one run of the next group.](../figures/prio-seqheap.svg){#fig-9-20}

Two invariants hold: the deletion buffer holds items not worse than any
other item but those of the insertion heap, and the buffer of a group holds
items not worse than those of the sequences of its group. To keep them, a
new sequence from the insertion heap is first merged with the deletion
buffer and with the buffer of the group 1, which keep the best items of
the three. If its best item is not better than the last items of both,
however, it joins the group with no merge. The best item is then the
better of the top of the insertion heap and of the first item of the
deletion buffer.

<span id="thm-9-4"></span>**Theorem 9.4.** *([Sanders 2000, Theorem
1](Z-bibliography.md#ref-sanders2000).) Let a sequence heap have an
insertion heap of $m$ items, groups of at most $k$ sequences, the group $i$
with sequences of at most $m k^{i - 1}$ items, and the two invariants
above, and let its merges be made by trees of losers that read and write
their sequences in order. With $R = \lceil \log_k( n / m ) \rceil$ groups,
`push()` and `pop()` then make $O( \log m + R \log k ) = O( \log n )$
amortized comparisons, and with $m = \Theta( M )$ and
$k = \Theta( M / B )$ they cause*

$$
O\Bigl( \frac{1}{B} \log_{M / B} \frac{n}{M} \Bigr) \tag{9.10}
$$

*amortized misses of the cache per item.*

We do not reproduce the proof, whose amortization over the merges of the
full groups charges to each item the merges of the groups that it crosses
and the refills of their buffers. The hypotheses hold for the code as far
as the scheme of the paper goes: the sizes of the groups and the two
invariants are those above, and the merges are those of the trees of
losers of [§9.11](09-priority.md#sec-9-11), which read and write in order.
However, the theorem covers neither the compaction of a full group that is
half empty, which the code adds and for which we give no bound, nor the
bulk of the pushes into an empty heap, whose incremental quicksort has the
bound of Navarro and Paredes given below.

Note that the bound (9.10) is that of the sorting in external memory (cf.
[chapter 23](23-external.md#ch-23)) divided by the number of the items. In the
code $m = 4096$ (the public constant `M`), and the insertion heap of pairs of
two words fills (roughly) the first level of the cache and its sequences the
second; also, $k = 16$ (the constant `K`). Its merges are made by trees of
losers whose matches are decided by conditional moves, and the numbers and the
pairs of numbers are compared in the merges by their keys of `OrderKey.h`, and
their sequences sorted by the radix sort. Its insertion heap is 4-ary and
compares by `better()`, whose jumps the processor may predict ahead, where the
conditional moves would chain the loads of the walk down. A group that is full
but holds at most half of its room is first compacted into fewer full sequences
instead of being pushed to the next group.

The pushes into an empty heap, before any `top()` or `pop()`, go to a bulk,
an array in the order of the pushes, where an insertion is a store. The
first look at a large bulk finds its best item by a scan, which serves a
`top()` or a `pop()` after a load with one read per item; at the next one
the bulk becomes an incremental quicksort ([Paredes and Navarro
2006](Z-bibliography.md#ref-paredes2006)), which splits the array by the
median of three into the better items, the pivot and the others, keeps
the places of the pivots on a stack and splits again only the leftmost
part, until it holds at most $m$ items, which are sorted into the buffer
of the bulk, one more source of the deletion buffer. This costs
$O( n + j \log j )$ expected time for the $j$ best items of $n$, and
$O( \log n )$ amortized per extraction ([Navarro and Paredes
2010](Z-bibliography.md#ref-navarro2010)). The items equal to a pivot that
has no better one are split off with it, and many equal keys thus cost no
quadratic time. A small bulk goes to the insertion heap, made a heap only
when a `top()` or a `pop()` needs it (test `heaps.sequence-heap`).

## 9.13 Heaps with the working-set bound {#sec-9-13}

The bounds of the heaps of [§9.3](09-priority.md#sec-9-3) to
[§9.8](09-priority.md#sec-9-8) depend on the number $n$ of the items in the
heap. Yet, in many computations the item extracted was inserted only "shortly"
before, and most of the items in the heap are older than it and need not be
compared with it. Consider the algorithm of Dijkstra on the graph of [Haeupler
et al. 2024, Figure 1](Z-bibliography.md#ref-haeupler2024), whose source $s$
has an arc to the first node of a path $v_1 , \ldots , v_r$ of "short" arcs and
$t$ arcs of larger costs to the nodes $u_1 , \ldots , u_t$. Each $v_j$ is
inserted and extracted while the $t$ nodes $u_i$ wait in the heap; hence, a
heap of [§9.4](09-priority.md#sec-9-4) pays $\Theta( \log t )$ for each of the
$r$ extractions of the path, whereas the distances can be ordered in
$O( r + t \log t )$ time. Following [Haeupler, Hladík, Rozhoň, Tarjan and Tětek
2024](Z-bibliography.md#ref-haeupler2024), we call *working set* of an item $x$
the set of the items inserted from the insertion of $x$ to its deletion, $x$
included, and we denote by $\mathit{ws}( x )$ its size (an item that is deleted
and inserted again counts as a new item). A heap has the *working-set bound* if
each of its operations but `deleteMin()` takes $O( 1 )$ amortized time, and a
`deleteMin()` that returns $x$ takes $O( 1 + \log \mathit{ws}( x ) )$ amortized
time. This is never more than the $O( \log n )$ of a Fibonacci heap, and it is
$O( 1 )$ for each $v_j$ in the example above.

[Iacono 2000](Z-bibliography.md#ref-iacono2000) proved that the pairing heap of
[§9.8](09-priority.md#sec-9-8) has (a form of) this bound when there is no
`decrease()`. The heap of Haeupler et al., which
`WorkingSetHeap< K , Policy , A >` (since 0.2.0) realizes, is to our knowledge
the first one that also has a `decrease()` in $O( 1 )$ amortized time (the
lemmas and the sections of their paper that we cite are numbered as in its
extended version).
Its items are the ids $[ 0 , n )$ with their keys, as in `IndexedDaryHeap`
([§9.5](09-priority.md#sec-9-5)), whose interface it has, the subject policy of
the events included. The items are split among the *inner heaps*
$H_1 , \ldots , H_k$ by the order of their insertions, the latest in $H_1$,
with $| H_i | \le 2^{2^i}$. An insertion makes a heap $H_0$ of one item, melds
$H_j$ into $H_{j + 1}$ for the least $j$ with
$| H_j | + | H_{j + 1} | \le 2^{2^{j + 1}}$ (an $H_{k + 1}$ that does not exist
counts as empty), and moves the heaps before $H_j$ one place up.

Each inner heap has its least key at hand, and a bit $b_i$ records whether the
least key of $H_i$ is below those of all the heaps after it (a *suffix
minimum*). The minimum of the heap is then in the heap of the lowest bit set,
from which `pop()` takes it, setting again the bits up to that heap. When the
key of a `decrease()` becomes the least one of its heap $H_i$, in turn, $b_i$
is set if the key is below the least key of the next suffix minimum, and the
bits of the suffix minima before $H_i$ whose keys it beats are cleared.
Haeupler et al. find the inner heap of an item, which `decrease()` needs, by a
union-find on the items (§10.3 of [Haeupler et al.
2024](Z-bibliography.md#ref-haeupler2024)). Since the inner heaps hold
intervals of insertions, we number the insertions instead and keep the first
number of each heap, so that the heap of an item is found by comparing its
number with those of the at most 5 heaps ([Lemma
9.22](09-priority.md#lem-9-22)). This takes 7 comparisons of integers and no
branch, i.e., constant time on a word of 64 bits, the same assumption under
which the bits $b_i$ fit in a word and the next and the previous bit set are
found in $O( 1 )$ time (§10.4 of the paper).

The inner heaps are type-1 rank-pairing heaps ([Haeupler, Sen and Tarjan
2011](Z-bibliography.md#ref-haeupler2011)) on one vector of nodes indexed by
the ids, whose operations other than the deletion of the minimum take $O( 1 )$
amortized time. In particular, a meld concatenates two circular lists of roots.
Each inner heap is a list of *half-trees*, i.e., binary trees whose roots have
no right child and in which each node is not greater than the nodes of its left
subtree. A link of two roots of equal rank makes the greater one the left child
of the other, with the old left subtree of the winner as its right subtree, and
raises the rank of the winner by one. A deletion makes a root of each node on
the right spine of the left child of the deleted root, and then links in one
pass the roots of equal rank. Finally, a decrease cuts the node with its left
subtree, puts its right child in its place and lowers the ranks above it until
the rule of type 1 holds again (each child has the rank differences 1 and 1, or
0 and a positive one).

The public members of `WorkingSetHeap` are the following:

```cpp
// declarations of <ADS/priority/WorkingSetHeap.h>
template< class K , class Policy = NoObservers ,
          class A = std::allocator< K > >
class WorkingSetHeap
{
 public:
 struct Entry
 {
  K key;
  int id;
  };
 using Handle = int;
 template< class... O >
 explicit WorkingSetHeap( int n = 0 , O &... o );
 void reset( int n );
 void grow( int n );
 int ids( void ) const;
 bool empty( void ) const;
 std::size_t size( void ) const;
 int heaps( void ) const;
 bool contains( int id ) const;
 const K & key( int id ) const;
 void push( int id , const K & k );
 void decrease( int id , const K & k );
 void increase( int id , const K & k );
 void update( int id , const K & k );
 void erase( int id );
 bool pushOrDecrease( int id , const K & k );
 Entry top( void ) const;
 Entry pop( void );
 void clear( void );
 void extract( const K & theta , std::vector< int > & out );
 Handle insert( int id , const K & k );
 int min( void ) const;
 int deleteMin( void );
 };
template< Graph G >
auto universalDijkstra( const G & g , int r );
```

<span id="alg-9-6"></span>**Algorithm 9.6.** The insertion, the decrease and
the deletion of the minimum of `WorkingSetHeap` ([Haeupler et al.
2024](Z-bibliography.md#ref-haeupler2024), §10; [Haeupler, Sen and Tarjan
2011](Z-bibliography.md#ref-haeupler2011), §3 and §4 for the inner heaps).

--8<-- "generated/WorkingSetHeap-push.pseudo.md"

--8<-- "generated/WorkingSetHeap-decrease.pseudo.md"

--8<-- "generated/WorkingSetHeap-pop.pseudo.md"

The first lemma collects the invariants of the partition. Only an insertion
changes the partition, since the other operations remove items from an inner
heap or reorder it, but never move an item to another inner heap.

<span id="lem-9-22"></span>**Lemma 9.22.** *In a `WorkingSetHeap`, at the end
of each operation: (i) if $i < j$, every item of $H_i$ was inserted after every
item of $H_j$; (ii) $| H_i | \le 2^{2^i}$ for each $i$; (iii) if the heap holds
the inner heaps $H_1 , \ldots , H_k$, then more than $2^{2^{k - 1}}$ items were
in the heap at once at some time (for $k > 1$), and hence $k \le 5$ when the
ids are those of an `int`.*

*Proof.* (i) and (ii) are Lemmas 10.1 and 10.2 of [Haeupler et al.
2024](Z-bibliography.md#ref-haeupler2024), by induction on the operations: a
meld joins two heaps adjacent in the order of the insertions, the moves keep
that order, and the meld chosen by line 3 of `push()` leaves $H_{j + 1}$ with
at most $2^{2^{j + 1}}$ items, while each moved heap $H_i$ goes to the place
$i + 1$, whose bound is larger. For (iii), the insertion that created the place
$k > 1$ did not meld $H_{k - 2}$ and $H_{k - 1}$ (in the numbering before the
moves), which therefore held together more than $2^{2^{k - 1}}$ items at that
time (Lemma 10.3 of the paper). An `int` has fewer than $2^{31}$ nonnegative
values, and $2^{2^{k - 1}} < 2^{31}$ gives $k \le 5$; in the code, the places
of the heaps are 8, and `push()` checks $k < 7$ among its postconditions.
$\square$

The second lemma is the reason why a deletion from an "old" inner heap is paid
by the working set of the item deleted.

<span id="lem-9-23"></span>**Lemma 9.23.** *If $i > 1$, each item $x$ of $H_i$
has $\mathit{ws}( x ) > 2^{2^{i - 2}} - 2^{2^{i - 3}}$, and hence
$\log_2 \mathit{ws}( x ) \ge 2^{i - 3}$ if $i \ge 3$.*

*Proof.* An item enters $H_i$, $i > 1$, only during an insertion that changes
$H_i$, by a meld or a move, and such an insertion changes $H_{i - 1}$ as well.
By Lemma 10.4 of [Haeupler et al. 2024](Z-bibliography.md#ref-haeupler2024),
applied to $H_{i - 1}$, at the beginning of the insertion (after $H_0$ is made)
$| H_{i - 2} | > 2^{2^{i - 2}} - 2^{2^{i - 3}}$: indeed, the insertion does not
meld $H_{i - 3}$ with $H_{i - 2}$, which hold together more than
$2^{2^{i - 2}}$ items, and $| H_{i - 3} | \le 2^{2^{i - 3}}$ by (ii) of [Lemma
9.22](09-priority.md#lem-9-22) (for $i = 2$, $H_0$ holds one item, more than
$2 - \sqrt{2}$). The insertion moves $H_{i - 2}$ to the place $i - 1$, and by
(i) of [Lemma 9.22](09-priority.md#lem-9-22) its items were inserted after
every item of $H_i$, $x$ included, while $x$ was in the heap; they are thus in
the working set of $x$ (Corollary 10.5 of the paper), and $x$ stays in $H_i$ or
moves up until its deletion. Finally, if $i \ge 3$, then $2^{2^{i - 3}} \ge 2$,
and $2^{2^{i - 2}} = ( 2^{2^{i - 3}} )^2 \ge 2 \cdot 2^{2^{i - 3}}$ gives
$\mathit{ws}( x ) > 2^{2^{i - 3}}$. $\square$

<span id="thm-9-5"></span>**Theorem 9.5.** *Starting from an empty
`WorkingSetHeap`, `min()` and `top()` cost $O( 1 )$, `push()` and `decrease()`
cost $O( 1 )$ amortized, a `pop()` that returns $x$ costs
$O( 1 + \log \mathit{ws}( x ) )$ amortized, and `erase()` and `increase()` cost
$O( 1 + \log s )$ amortized on a heap of $s$ items; the same bounds hold for
the comparisons of keys. Hence the algorithm of Dijkstra on this heap,
`universalDijkstra( g , r )`, runs in $O( n + m + \log D )$ time ($n$ for
the heap and the frontier on all the nodes of $g$, and $O( m + \log D )$
when every node is reachable from $r$) and makes $O( m + \log D )$
comparisons, $D$ being the number of the orders of the nodes
reachable from $r$ by their distance that some nonnegative costs of the arcs
give; since every algorithm that computes such an order needs
$\Omega( m + \log D )$ time on some costs, the algorithm is universally optimal
in time ([Haeupler et al. 2024](Z-bibliography.md#ref-haeupler2024), Theorems
6.5 and 7.4).*

*Proof.* The bounds of the inner heaps are those of the type-1 rank-pairing
heaps, $O( 1 )$ amortized for an insertion, a meld and a decrease and
$O( \log | H_i | )$ amortized for a deletion from $H_i$ ([Haeupler, Sen and
Tarjan 2011](Z-bibliography.md#ref-haeupler2011), Theorem 5.2). The operations
of the outer heap are those of §10.1 and §10.4 of [Haeupler et al.
2024](Z-bibliography.md#ref-haeupler2024), with two changes that cost $O( 1 )$:
the inner heap of an item is found by its number in constant time (and not by a
union-find), and an insertion that melds $H_0$ into $H_1$ sets the bits as a
`decrease()` on $H_1$ would, which leaves them as the recomputation of the
paper does, since only the least key of $H_1$ may have changed. Theorem 10.6
and Lemma 10.8 of the paper then give the amortized bounds of `push()`,
`decrease()` and `pop()`: the cost $O( j )$ of an insertion that changes $j$
inner heaps is charged to their items, each of which moves to a higher place,
and the deletion of $x$ from $H_i$ costs $O( \log | H_i | + i ) = O( 2^i )$ by
(ii) of [Lemma 9.22](09-priority.md#lem-9-22), i.e.,
$O( 1 + \log \mathit{ws}( x ) )$ by [Lemma 9.23](09-priority.md#lem-9-23) when
$i \ge 3$, and $O( 1 )$ when $i \le 2$. `erase()` is a cut and a deletion from
$H_i$, which cost $O( \log | H_i | + i ) = O( \log s + k )$ amortized, with
$k \le 5$ by [Lemma 9.22](09-priority.md#lem-9-22), and `increase()` is
`erase()` followed by `push()`. The comparisons of the numbers of the
insertions are not comparisons of keys, and the analyses above count each step
that compares keys. Finally, the run of Dijkstra makes $n$ insertions, at most
$m$ decreases and $n$ deletions, and
$\sum_v \log \mathit{ws}( v ) = O( \log D )$ (Lemma 7.3 of the paper), which
gives the time and, by Theorem 6.5 of the paper, its optimality. $\square$

We remark that [Theorem 9.5](09-priority.md#thm-9-5) bounds the comparisons of
the algorithm of Dijkstra by $O( m + \log D )$, whereas the paper shows that
$\Omega( F - n + 1 + \log D )$ are needed, $F$ being the number of the arcs
that may lie forward in an order of the distances. The two algorithms that
close this gap of $O( n )$, Dijkstra with lookahead and the recursive Dijkstra
of sections 8 and 9 of the paper, are not realized in ADS.

As for the pairing heap of [§9.8](09-priority.md#sec-9-8), [Iacono
2000](Z-bibliography.md#ref-iacono2000) proved that, if only `insert()` and
`deleteMin()` are used, the two-pass pairing heap has the working-set bound, in
a form that is no weaker than ours (§2.3 of [Haeupler et al.
2024](Z-bibliography.md#ref-haeupler2024)). His analysis takes the insertion
that links the new node with the root, i.e., that of `PairingHeap` with `Aux`
false; the auxiliary variant defers the links to `deleteMin()`, and it is not
covered by his result. The run of Dijkstra with the lazy deletion of
[§9.1](09-priority.md#sec-9-1) makes only these two operations, but its items
are the copies of the nodes, one for each decrease of a distance. The working
set of a copy then counts all the copies inserted meanwhile, and a stale copy,
which may be extracted long after a newer copy of its node, may have a large
one; thus, the bound gives $O( m + \sum \log \mathit{ws} )$ over up to $m$
copies, which (as far as we know) is not known to be $O( m + \log D )$. With
the native `decrease()` of `PairingHeap`, which the shortest paths of [chapter
14](14-graph.md#ch-14) use, no working-set bound is known at all. Furthermore,
the lower bound of [Fredman 1999](Z-bibliography.md#ref-fredman1999),
$\Omega( \log \log n )$ amortized for `decrease()` in this family of heaps,
already excludes the $O( m + \log D )$ of [Theorem 9.5](09-priority.md#thm-9-5)
on the graphs where the decreases dominate. On the sequences that the bound is
about, however, the two heaps typically behave alike. In the rounds of the test
`heaps.working-set-bound`, each an insertion and a deletion of a key below the
$t$ items already in the heap, one comparison of keys per round is made by both
the pairing heap and `WorkingSetHeap` for $t$ from $2^{11}$ to $2^{18}$ (with
the contracts off, whose checks compare keys too). On `IndexedDaryHeap` with
$D = 4$, instead, a round costs from 29 to 44 comparisons, about 4 more for
each level that the heap gains.

`WorkingSetHeap` thus trades constants for the bound, since a node holds the
key, three links, the rank and the number of its insertion, the inner heaps are
trees of pointers, and the bits of the suffix minima cost a few comparisons
more per operation. On graphs whose working sets are "large" (e.g., grids and
road networks, in which the nodes leave the frontier in little relation to
their age) we therefore expect the 4-ary heap of [§9.5](09-priority.md#sec-9-5)
to remain faster, and the heap of this section to pay off only on graphs such
as the one of Figure 1 of the paper, where most extractions have small working
sets. Also, beyond the paper, the heap is addressable in full, as
`IndexedDaryHeap` is. `erase()` cuts the id from its half-tree as a
`decrease()` does, and removes it from the roots of its inner heap as a
deletion does; `increase()` takes the id out and inserts it again (as a new
item, for the working sets), and `extract( theta , out )` removes the ids of
key at most $\theta$ (tests `heaps.working-set-heap`,
`engineered_graph.working-set-dijkstra` and
`engineered_emitters.emit-working-set-heap`).

## 9.14 The realizations compared {#sec-9-14}

We choose among the realizations first by the operations that a computation
needs, and only then by their constants. A queue that is only pushed and
popped, with "small" items that carry their keys, is typically best served by
`DaryHeap` with $D = 4$ ([Lemma 9.6](09-priority.md#lem-9-6)), or, when it
holds many more items than the cache, by `SequenceHeap` ([Theorem
9.4](09-priority.md#thm-9-4)); the lazy deletion makes either one serve the
algorithms that would decrease a key. When the items are the nodes of a graph
and the decreases are real, `IndexedDaryHeap` keeps the keys in the heap and
the places in a vector, and is usually preferable to the heaps with pointers,
whose `decrease()` is "cheaper" in the amortized sense but whose nodes are
scattered in memory: among those, the pairing heap is typically faster than the
Fibonacci heap in practice ([Stasko and Vitter
1987](Z-bibliography.md#ref-stasko1987); [Larkin, Sen and Tarjan
2014](Z-bibliography.md#ref-larkin2014)), although only the latter has the
bound of [Theorem 9.3](09-priority.md#thm-9-3). When most of the items
extracted were inserted shortly before, `WorkingSetHeap` bounds each extraction
by the logarithm of its working set ([Theorem 9.5](09-priority.md#thm-9-5)), at
the price of larger constants. A merge of two queues calls for `MeldableHeap`,
the only realization of ADS with a merge, in $O( \log n )$ expected time (the
pairing and the Fibonacci heaps have a merge in $O( 1 )$ in the literature,
which `PairingHeap` and `FibonacciHeapPriorityQueue` do not provide), and the
extraction of both
ends for `IntervalHeap`, usually faster than `MinMaxHeap` in practice, since
its tree is half as deep and the two items of a node share a line of the cache.
When the keys are small integers and the queue is monotone, `DialQueue` and
`RadixHeap` find the least key by the position of the keys, without
comparisons, and `BucketQueue` does it on the two keys of a search A*. Finally,
we keep the lists and the tree of [§9.2](09-priority.md#sec-9-2) for teaching
and for the few cases (a handful of items, or the need for the items in order)
where their costs do not matter.

A comparison of the times of these realizations belongs to the campaign of
measurements on an idle machine of appendix B, and we give none here. We
only remark that the asymptotic bounds of [Table 9.1](09-priority.md#tab-9-1)
are a poor guide between the heaps with logarithmic operations, whose
differences come from the misses of the cache, the mispredicted branches
and the calls of the allocator, which the engineered variants of the
chapter address one by one: the plain items and the hole of `DaryHeap`, the
pools of the heaps with handles, the keys without jumps of `OrderKey.h`
and of `FlatLoserTree`, and the sequences in order of `SequenceHeap`.

The heaps that have a counterpart in the code of [Morin 2013, chapter
10](Z-bibliography.md#ref-morin-cpp), `DaryHeap` against his `BinaryHeap`
and `MeldableHeap` against his `MeldableHeap`, are compared with it by the
part `heaps` of `bench/ods.cpp`, on the cases and with the outcome
expected of [§B.6](B-benchmarks.md#sec-B-6) and [Table
B.2](B-benchmarks.md#tab-B-2): the hole of `DaryHeap`, one write per level
where the book swaps, and the merge of `MeldableHeap` by a loop with 64
coins per random word, where the book recurses and calls `rand()` for each
coin. [Table 9.2](09-priority.md#tab-9-2) receives the ratios that the
campaign measures, and is empty until then.

<span id="tab-9-2"></span>**Table 9.2.** The heaps of ADS against those
of [Morin 2013](Z-bibliography.md#ref-morin-cpp) (the part `heaps` of
`bench/ods.cpp`, keys below $2^{30}$): each cell is the time of the class
of Morin divided by that of the class of ADS (above 1 when ADS is faster),
as the range over the sizes $10^5$ and $10^6$ of the campaign, written by
`bench/ods_report.py`.

| ADS | Morin | add | remove | hold |
|---|---|---|---|---|
| `DaryHeap` ($D = 2$) | `BinaryHeap` | | | |
| `DaryHeap` ($D = 4$) | `BinaryHeap` | | | |
| `MeldableHeap` | `MeldableHeap` | | | |

## 9.15 Discussion and references {#sec-9-15}

The binary heap is due to [Williams 1964](Z-bibliography.md#ref-williams1964),
as the structure of heapsort, and its construction in linear time to [Floyd
1964](Z-bibliography.md#ref-floyd1964); the representation of a complete tree
in a vector goes back to [Eytzinger 1590](Z-bibliography.md#ref-eytzinger1590),
as [Morin 2013, §10.3](Z-bibliography.md#ref-morin-cpp) recalls. The $d$-ary
heap and the choice of $d$ for the shortest paths are due to [Johnson
1975](Z-bibliography.md#ref-johnson1975b), the walk from the bottom up to
[Floyd 1964](Z-bibliography.md#ref-floyd1964) and [Wegener
1993](Z-bibliography.md#ref-wegener1993), and the effect of the caches on the
heaps was studied by [LaMarca and Ladner
1996](Z-bibliography.md#ref-lamarca1996) and, with the conclusion that a 4-ary
heap of plain items is hard to beat, by [Larkin, Sen and Tarjan
2014](Z-bibliography.md#ref-larkin2014). Also the randomized meldable heap is
due to [Gambin and Malinowski 1998](Z-bibliography.md#ref-gambin1998); other
meldable heaps are the leftist heaps ([Knuth 1998,
§5.2.3](Z-bibliography.md#ref-knuth1998v3)), the binomial queues of [Vuillemin
1978](Z-bibliography.md#ref-vuillemin1978), the skew heaps of [Sleator and
Tarjan 1986](Z-bibliography.md#ref-sleator1986), and the Fibonacci and pairing
heaps of [§9.7](09-priority.md#sec-9-7) and [§9.8](09-priority.md#sec-9-8),
none of which is as simple as the randomized one ([Morin 2013,
§10.3](Z-bibliography.md#ref-morin-cpp)). As for the heaps with decrease-key,
the Fibonacci heap is due to [Fredman and Tarjan
1987](Z-bibliography.md#ref-fredman1987), the pairing heap to [Fredman,
Sedgewick, Sleator and Tarjan 1986](Z-bibliography.md#ref-fredman1986), with
the variants and the experiments of [Stasko and Vitter
1987](Z-bibliography.md#ref-stasko1987), the lower bound of [Fredman
1999](Z-bibliography.md#ref-fredman1999) and the upper bounds of [Iacono
2000](Z-bibliography.md#ref-iacono2000), [Pettie
2005](Z-bibliography.md#ref-pettie2005) and [Elmasry
2009](Z-bibliography.md#ref-elmasry2009). The smooth and the slim heaps of
[Hartmann, Kozma, Sinnamon and Tarjan
2021](Z-bibliography.md#ref-hartmann2021), in the same family, reach
$O( \log \log n )$ amortized for a decrease, which matches the lower bound
of Fredman, with $O( 1 )$ for an insertion and a merge and $O( \log n )$
for an extraction, and the multipass pairing of [Sinnamon and Tarjan
2023](Z-bibliography.md#ref-sinnamon2023) has $O( \log n )$ for an
extraction and $O( \log \log n \cdot \log \log \log n )$ for a
decrease. The working-set bound of a heap
with decrease-key, and the universal optimality of the algorithm of Dijkstra
that it gives, are due to [Haeupler, Hladík, Rozhoň, Tarjan and Tětek
2024](Z-bibliography.md#ref-haeupler2024), whose inner heaps may be the
rank-pairing heaps of [Haeupler, Sen and Tarjan
2011](Z-bibliography.md#ref-haeupler2011). In turn, the monotone queues are due
to [Dial 1969](Z-bibliography.md#ref-dial1969) and to [Ahuja, Mehlhorn, Orlin
and Tarjan 1990](Z-bibliography.md#ref-ahuja1990), and were compared for the
shortest paths by [Cherkassky, Goldberg and Radzik
1996](Z-bibliography.md#ref-cherkassky1996); the two-level bucket queue for the
search A* is that of [Burns et al. 2012](Z-bibliography.md#ref-burns2012).
Finally, the double-ended heaps are those of [Atkinson et al.
1986](Z-bibliography.md#ref-atkinson1986) and of [van Leeuwen and Wood
1993](Z-bibliography.md#ref-vanleeuwen1993), the tree of losers is in [Knuth
1998, §5.4.1](Z-bibliography.md#ref-knuth1998v3), the funnel in [Frigo et al.
2012](Z-bibliography.md#ref-frigo2012) and [Brodal et al.
2008](Z-bibliography.md#ref-brodal2008), and the sequence heap in [Sanders
2000](Z-bibliography.md#ref-sanders2000), with the incremental quicksort of
[Paredes and Navarro 2006](Z-bibliography.md#ref-paredes2006); [Sanders et al.
2019, chapter 6](Z-bibliography.md#ref-sanders2019) is a modern survey of most
of them. The algorithms on graphs of [chapter 14](14-graph.md#ch-14) take the
heaps of this chapter that support `decrease()`, and heapsort and the multiway
merges reappear in [chapter 12](12-sort.md#ch-12).

## 9.16 Exercises {#sec-9-16}

Each exercise names the test of the library that solves it (run it with
`ctest -R <name>`). The first eleven are those of [Morin 2013,
§10.3](Z-bibliography.md#ref-morin-cpp), in his order.

1. Illustrate the insertion of 7 and then of 3 into the binary heap that
   ends [Figure 9.3](09-priority.md#fig-9-3) ([Morin 2013, exercise
   10.1](Z-bibliography.md#ref-morin-cpp)); the solution is
   [Figure 9.5](09-priority.md#fig-9-5). Test:
   `ods_ints.ods10.1.binary-heap`.
2. Illustrate the next two removals, of 6 and of 8, from the binary heap
   that ends [Figure 9.4](09-priority.md#fig-9-4) ([Morin 2013, exercise
   10.2](Z-bibliography.md#ref-morin-cpp)); the solution is
   [Figure 9.6](09-priority.md#fig-9-6). Test:
   `ods_ints.ods10.1.binary-heap`.
3. Remove the item in the place $i$ of a binary heap in $O( \log n )$
   time, and explain why the operation is of little use ([Morin 2013,
   exercise 10.3](Z-bibliography.md#ref-morin-cpp);
   [Lemma 9.8](09-priority.md#lem-9-8)). Test:
   `ods_ints.ods.ex10.3.remove-place`.
4. Give the places of the parent and of the $d$ children of the place $i$
   in the layout of Eytzinger of a complete $d$-ary tree ([Morin 2013,
   exercise 10.4](Z-bibliography.md#ref-morin-cpp);
   [Lemma 9.2](09-priority.md#lem-9-2)). Tests:
   `ods_ints.ods.ex10.3.remove-place`, `ch10.ex10.5`.
5. Realize the $d$-ary heap, analyze its operations and compare it with
   the binary heap ([Morin 2013, exercise
   10.5](Z-bibliography.md#ref-morin-cpp);
   [Lemma 9.6](09-priority.md#lem-9-6)). Tests:
   `ods_ints.ods.ex10.5.dary-heap`, `ch10.ex10.6`.
6. Illustrate the insertion of 17 and then of 82 into the meldable heap
   $h_1$ of [Figure 9.11](09-priority.md#fig-9-11), with a coin for the
   random bits ([Morin 2013, exercise 10.6](Z-bibliography.md#ref-morin-cpp));
   a solution is in [Figure 9.12](09-priority.md#fig-9-12). Test:
   `ods_ints.ods10.2.meldable-heap`.
7. Illustrate the next two removals, of 4 and of 8, from the same heap
   ([Morin 2013, exercise 10.7](Z-bibliography.md#ref-morin-cpp)); a
   solution is in [Figure 9.12](09-priority.md#fig-9-12). Test:
   `ods_ints.ods10.2.meldable-heap`.
8. Remove the node $u$ from a meldable heap in $O( \log n )$ expected time
   ([Morin 2013, exercise 10.8](Z-bibliography.md#ref-morin-cpp)). Test:
   `ods_ints.ods10.2.meldable-heap`.
9. Find the second least item of a binary heap and of a meldable heap in
   constant time ([Morin 2013, exercise
   10.9](Z-bibliography.md#ref-morin-cpp)). Tests:
   `ods_ints.ods.ex10.3.remove-place`, `ods_ints.ods10.2.meldable-heap`.
10. Find the $k$-th least item of a binary heap or of a meldable heap in
    $O( k \log k )$ time, with the help of a second heap ([Morin 2013,
    exercise 10.10](Z-bibliography.md#ref-morin-cpp);
    [Lemma 9.9](09-priority.md#lem-9-9)). Test:
    `ods_ints.ods.ex10.10.k-smallest`.
11. Merge $k$ sorted lists of $n$ items in all into one sorted list in
    $O( n \log k )$ time with a heap ([Morin 2013, exercise
    10.11](Z-bibliography.md#ref-morin-cpp)); compare with the merge of the
    $k$ lists one after the other, $O( n k )$. Tests:
    `ods_ints.ods.ex10.11.k-way-merge`, `ch10.ex10.3`,
    `exam_collezionia.collezioni-10-heap-1-7-2`.
12. Realize the PRIORITYQUEUE on a sorted list, on an unsorted list, on a
    balanced search tree and on a heap, and check them against its
    axioms (9.1). Tests: `ch10.spec.ListPriorityQueue`,
    `ch10.spec.TreePriorityQueue`, `ch10.spec.HeapPriorityQueue`,
    `contract_priority.priority-axioms`.
13. Build the heap of the vector 5, 10, 8, 11, 13, 12, 9, 18, 3, 6 of
    [Montresor 2025, Figure 10.1](Z-bibliography.md#ref-montresor2025),
    delete its minimum and insert 4, following the figures of the book.
    Test: `ch10.sec10.1.3.heap`.
14. Show that the symmetric visit of a heap is not sorted, and that the
    order of $n$ items cannot be read from a heap in $O( n )$ time,
    although a heap is built in $O( n )$ ([Lemma 9.5](09-priority.md#lem-9-5)).
    Test: `ch10.ex10.1`.
15. Write the walk down of a max-heap iteratively, with $O( 1 )$ extra
    space. Test: `ch10.ex10.4`.
16. Give the level of the last place of a ternary heap of $n$ items, and
    check it by the parents of the library. Test:
    `exam_collezionia.collezioni-10-heap-1-8-2`.
17. Show that the greatest item of a min-heap is in a leaf, and decide
    whether a vector is a max-heap. Tests:
    `exam_collezionia.collezioni-10-heap-1-9`,
    `exam_collezionia.collezioni-10-heap-1-10`.
18. Realize the heap on a binary tree with pointers, finding the last leaf
    by the bits of $n$ and by a walk from the previous one
    ([§9.5](09-priority.md#sec-9-5)). Tests: `beyond.linked-heap`,
    `heaps.linked-heap-pool`.
19. Give the items of the heap with handles a pool of their own, so that an
    insertion after a deletion calls no allocator. Test:
    `heaps.heap-priority-queue-pool`.
20. Realize the $d$-ary heap of the ids $[ 0 , n )$ with `decrease()`,
    `increase()`, `update()` and `erase()`. Tests:
    `engineered_graph.indexed-dary-heap`,
    `engineered_search.indexed-heap-erase`.
21. Keep a frontier by one key and know at each moment the least of a
    second key over it. Test: `engineered_search.indexed-heap-pair`.
22. Realize the walk from the bottom up of `pop()` and check it against
    `std::priority_queue` for $D = 2 , 3 , 4 , 8$. Tests:
    `heaps.dary-heap-bottom-up`, `engineered.dary-heap`.
23. Realize the Fibonacci heap and use it in the algorithms of Dijkstra and
    Prim ([Theorem 9.3](09-priority.md#thm-9-3)). Tests:
    `ch11.sec11.5.fibonacci`, `ch11.sec11.5.fibonacci-pool`, `ch14.ex14.4`,
    `contract_priority.fibonacci-heap-priority-queue`.
24. Realize the pairing heap with two passes and its auxiliary variant, and
    add to it the removal and the raise of any item. Tests:
    `heaps.pairing-heap`, `engineered_search.pairing-heap-erase`.
25. Realize the radix heap with digits of $B$ bits and the queue of Dial
    with an overflow, and check that a key below the last one extracted
    violates their contracts ([Lemma 9.15](09-priority.md#lem-9-15) and
    [Lemma 9.16](09-priority.md#lem-9-16)). Tests: `heaps.radix-heap`,
    `heaps.dial-queue`.
26. Realize the two-level bucket queue of the search A*, dense for the
    small second keys and sparse for the large ones
    ([Lemma 9.17](09-priority.md#lem-9-17)). Tests:
    `engineered.bucket-queue`, `engineered.bucket-queue-sparse`,
    `heaps.bucket-queue-cells`, `contract_priority.bucket-dary-loser`.
27. Realize the min-max heap and the interval heap, with the sort of the
    runs of removals ([Lemma 9.20](09-priority.md#lem-9-20)), and audit the
    order of large heaps in linear total time. Tests:
    `heaps.double-ended-heaps`, `heaps.large-heap-audits`.
28. Merge $k$ sorted runs through a tree of losers with
    $\lceil \log_2 k \rceil$ comparisons per item, stably
    ([Lemma 9.21](09-priority.md#lem-9-21)), and through the tree with the
    keys in its nodes and the funnel of binary mergers. Tests:
    `pearls_io.ch5.loser-tree`, `engineered_pearls.flat-loser-tree`,
    `engineered_pearls.multiway-merge`,
    `engineered_pearls.multiway-merge-large`.
29. Realize the sequence heap of Sanders with the incremental quicksort of
    the pushes into an empty heap. Test: `heaps.sequence-heap`.
30. Draw a sample of $n$ items from a stream of unknown length by a heap of
    random keys, and compare it with the reservoir. Test:
    `pearls_io.ch3.heap-sampling`.
31. Realize the heap with the working-set bound on type-1 rank-pairing
    heaps, check that the comparisons of a round of an insertion and a
    deletion of a recent item do not grow with the size of the heap, and
    run on it the algorithms of Dijkstra and Prim ([Theorem
    9.5](09-priority.md#thm-9-5)). Tests: `heaps.working-set-heap`,
    `heaps.working-set-bound`, `engineered_graph.working-set-dijkstra`,
    `engineered_emitters.emit-working-set-heap`.
