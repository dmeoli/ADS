# 1. Introduction {#ch-1}

[Source: `include/ADS/ADT.h`, `Contract.h`, `Iterators.h`, `Portable.h`,
`Wide.h`, `Simd.h`, `SimdInline.h`, `Modification.h`, `Capabilities.h`,
`Algebra.h`, `ADS/sequence/IndexedList.h`, `ADS/sequence/ObservableArray.h`,
`ADS/sequence/Fenwick.h`, `ADS/queue/SlidingAggregate.h`,
`ADS/set/SetInterfaces.h`, `ADS/set/Bag.h`]

We are concerned in this manual with ADS, a header-only library of C++20 that
realizes the data structures and the algorithms of the textbooks, each in the
form in which a textbook presents it, together with the engineered variants
that the literature on algorithm engineering has proposed for many of them.
This chapter fixes what the other chapters take for granted. We first recall
why the organization of the data matters
([§1.1](01-introduction.md#sec-1-1)), how an abstract data type is specified
and how the library states it as a concept of C++20
([§1.2](01-introduction.md#sec-1-2)), and which interfaces the structures
realize ([§1.3](01-introduction.md#sec-1-3)), together with their simplest
realizations ([§1.4](01-introduction.md#sec-1-4)). Then come the mathematics
of the analyses ([§1.5](01-introduction.md#sec-1-5)), the model of
computation in which the costs are counted
([§1.6](01-introduction.md#sec-1-6)), and the meaning of correctness, time
and space for an operation, with the contracts by which the library checks
correctness ([§1.7](01-introduction.md#sec-1-7)). In the last sections we
describe the iterators ([§1.8](01-introduction.md#sec-1-8)), the two levels
of the library and its conventions ([§1.9](01-introduction.md#sec-1-9)), how
to build, test and use it ([§1.10](01-introduction.md#sec-1-10)), how this
manual is organized ([§1.11](01-introduction.md#sec-1-11)), the map of
all the classes of the library ([§1.12](01-introduction.md#sec-1-12)), the
typed modifications by which a structure tells its observers what changed
([§1.13](01-introduction.md#sec-1-13)), the capabilities that an
algorithm may ask of a structure ([§1.14](01-introduction.md#sec-1-14)), and
the first structures that tell their changes, with the aggregates that their
events feed ([§1.15](01-introduction.md#sec-1-15)).

## 1.1 The need for efficiency {#sec-1-1}

Each of the abstract data types of [§1.3](01-introduction.md#sec-1-3) can be
realized by a vector, or by a list, whose items are examined one by one at
each operation: a search scans them all, an insertion scans them to rule
out a duplicate, and a removal scans them to find its item. Such
realizations are "easy" to write correctly (those of
[§1.4](01-introduction.md#sec-1-4) are of this kind), and one may wonder
whether anything faster is needed on a machine that executes billions of
instructions per second, i.e., on a "fast" one; a rough count shows that it
usually is. Suppose that a program keeps $n = 10^6$ items and looks up each
of them once, i.e., makes $m = 10^6$ searches; if each search examines all
the items, the program makes $n m = 10^{12}$ examinations. A core of a
current processor runs at a few billion cycles per second and makes at most
a few simple operations per cycle, and each examination reads an item,
compares it and moves to the next. Hence, the core makes of the order of
$10^9$ examinations per second, and all the searches take of the order of
$10^3$ seconds, about a quarter of an hour. Doubling $n$ and $m$ makes it an
hour, and a data set of $10^9$ items (which is not "large" by today's
standards) would take decades. We remark that these figures are rather crude
orders of magnitude, not measures (the measures of the library are the
subject of [appendix B](B-benchmarks.md#app-B)); yet, no constant factor of
a faster machine changes the product $n m$.

A remedy (the "right" one, in most cases) is to organize the items so that an
operation need not examine all of them. A hash table (chapter
[7](07-dictionary.md#ch-7)) examines a constant number of items per search on
average, whatever $n$ is, and the $10^6$ searches above then take a few
million examinations, i.e., some milliseconds. A balanced search tree
(chapter [8](08-tree.md#ch-8)) keeps the items in order and examines at most
about $2 \log_2 n$ of them per operation, i.e., about 40 for $n = 10^6$ and
60 for $n = 10^9$. However, on a real machine the cost of an examination is
not uniform: a read that misses all the levels of the caches costs of the
order of a hundred nanoseconds, i.e., some hundreds of operations ([Drepper
2007](Z-bibliography.md#ref-drepper2007)). Two structures that examine the
same number of items may thus differ in running time by one order of
magnitude (typically, not more), according to how the items they examine lie
in memory. In ADS, the textbook structures are written to show the first
effect (the organization of the items), and the engineered ones also take the
second (somewhat harder to predict) into account
(cf. [§1.9](01-introduction.md#sec-1-9)).

## 1.2 Abstract data types {#sec-1-2}

A *specification* of an abstract data type is a triple $( D , F
, A )$ ([Montresor 2025,
§3.2](Z-bibliography.md#ref-montresor2025)). Here $D$ is a set
of domains, one of which is the *designated* domain, i.e., the
type being defined (e.g., the stacks), while the others are the
auxiliary ones (e.g., the items and the booleans). Then $F$ is
a set of operations, each a function among the domains of $D$;
$A$ is a set of axioms, which give the meaning of the
operations ([Liskov and Zilles
1974](Z-bibliography.md#ref-liskov1974); [Guttag and Horning
1978](Z-bibliography.md#ref-guttag1978)). The pair $( D , F )$
is the *syntactic* specification, and $A$ the *semantic* one.
The latter may be given in two ways: in the *algebraic* way, it
is a set of equations among the operations, in which those that
observe or remove are written on the terms built by those that
construct, as in $\mathrm{top}( \mathrm{push}( S , v ) ) = v$.
In the *constructive* way, it is the precondition and the
postcondition of each operation, written in terms of a type
already known (e.g., the finite sequences of items). As for the
operations, they are of four kinds: the *constructors*,
which make a value of the type (`create()`, `insert()`,
`push()`), the *modifiers*, which change it, the *observers*,
which return a property of it (`empty()`, `top()`, `read()`),
and the *iterators*, which visit its items.

A realization of the type meets the requirement of *abstraction* if a
program that uses the type does not depend on how it is realized, and that
of *protection* if only the operations of the type act on its values
([Parnas 1972](Z-bibliography.md#ref-parnas1972); [Liskov and Zilles
1974](Z-bibliography.md#ref-liskov1974)). In ADS we therefore write each
realization as a class whose data are private, and two realizations of the
same type can replace each other in a program. In C++20, the syntactic
specification is a *concept*, i.e., a predicate on types, checked at compile
time, which requires some expressions to be valid and to have some types
([Sutton
and Stroustrup 2012](Z-bibliography.md#ref-sutton2012)). That of the STACK,
in `ADS/ADT.h`, requires a type of the items, an observer `empty()` that
gives a `bool`, and the operations `push()`, `pop()` and `top()`:

```cpp
// declarations of <ADS/ADT.h>
template< class S >
concept Stack = requires( S s , const S cs , const typename S::Item & v )
{
 typename S::Item;
 { cs.empty() } -> std::same_as< bool >;
 s.push( v );
 { s.pop() } -> std::convertible_to< typename S::Item >;
 { cs.top() } -> std::convertible_to< typename S::Item >;
 };
```

A class models a concept by having its operations, with no declaration of
the fact. Hence, a realization written outside the library models the
concepts of the library as well as those inside it. A function template
constrained by the concept, e.g., `template< Stack S > void f( S & s )`,
takes any realization. A call that gives it a type that is not a stack
is rejected at the point of the call, with the name of the requirement that
fails. However, a concept checks the syntax and nothing more: two types with
the same operations and different axioms (say, a stack and a queue whose
operations had the same names) model the same concepts, and the compiler
cannot tell them apart. We therefore state the axioms of each type in the
comments of `ADS/ADT.h`, and the library checks them in two ways: the
tests check them on each realization (the tests `contract_*.*-axioms`), and
the code checks the constructive form, i.e., the preconditions and the
postconditions of the operations (cf. [§1.7](01-introduction.md#sec-1-7)).

We write the axioms of the STACK, with $\mathrm{create}$ the empty stack,
as

$$
\begin{array}{ll}
\mathrm{empty}( \mathrm{create} ) = \mathbf{true} , &
\mathrm{empty}( \mathrm{push}( S , v ) ) = \mathbf{false} , \\
\mathrm{top}( \mathrm{push}( S , v ) ) = v , &
\mathrm{pop}( \mathrm{push}( S , v ) ) = S ,
\end{array} \tag{1.1}
$$

while $\mathrm{top}( \mathrm{create} )$ and $\mathrm{pop}( \mathrm{create}
)$ are undefined, i.e., `top()` and `pop()` are partial operations, whose
precondition is that the stack is not empty. In ADS `pop()` also returns the
item it removes, and the last axiom is about the stack it leaves. As for the
QUEUE, it has `enqueue()`, which adds at the back, `dequeue()`, which
removes from the front, and `top()`, which reads the front; besides
$\mathrm{empty}( \mathrm{create} ) = \mathbf{true}$ and $\mathrm{empty}(
\mathrm{enqueue}( Q , v ) ) = \mathbf{false}$ for any $Q$, its axioms are,
for $Q$ not empty,

$$
\mathrm{top}( \mathrm{enqueue}( Q , v ) ) = \mathrm{top}( Q ) , \qquad
\mathrm{dequeue}( \mathrm{enqueue}( Q , v ) ) =
\mathrm{enqueue}( \mathrm{dequeue}( Q ) , v ) , \tag{1.2}
$$

with $\mathrm{top}( \mathrm{enqueue}( \mathrm{create} , v ) ) = v$ and
$\mathrm{dequeue}( \mathrm{enqueue}( \mathrm{create} , v ) ) =
\mathrm{create}$. Since the syntactic specifications of the two types are
the same up to the names of the operations, (1.1) and (1.2) are the whole
difference between a stack and a queue. Note that the axioms must also
decide the value of each observer on each value of the type, and they are
then *sufficiently complete*, in the terms of [Guttag and Horning
1978](Z-bibliography.md#ref-guttag1978), which makes them a specification
rather than a list of properties; for the stacks this follows from a normal
form of their terms.

<span id="lem-1-1"></span>**Lemma 1.1.** *By (1.1), each stack built by
$\mathrm{create}$, $\mathrm{push}$ and $\mathrm{pop}$, each $\mathrm{pop}$
applied to a stack that is not empty, is equal to a term*

$$
\mathrm{push}( \cdots \mathrm{push}( \mathrm{push}( \mathrm{create} ,
v_1 ) , v_2 ) \cdots , v_k ) , \quad k \ge 0 , \tag{1.3}
$$

*and the observers of a term (1.3) are determined: it is empty if and only
if $k = 0$, and its top is $v_k$.*

*Proof.* By induction on the number of operations of the term, since the
equations of (1.1) may be applied to any subterm. A term with no operation
is $\mathrm{create}$, i.e., (1.3) with $k = 0$. Otherwise, its outermost
operation is applied to a subterm that, by induction, is equal to a term
(1.3); a $\mathrm{push}$ applied to a term (1.3) is a term (1.3), and a
$\mathrm{pop}$ applied to a term (1.3), which has $k \ge 1$ by hypothesis,
is, by the last axiom of (1.1), the term (1.3) of $v_1 , \ldots , v_{k-1}$.
The values of $\mathrm{empty}$ and $\mathrm{top}$ on (1.3) are given by the
first three axioms of (1.1). $\square$

The same argument holds for the queues by (1.2), with a normal form
$\mathrm{enqueue}( \cdots \mathrm{enqueue}( \mathrm{create} , v_1 ) \cdots ,
v_k )$ made of $\mathrm{enqueue}$ only. A $\mathrm{dequeue}$ of such a term
with $k \ge 1$ is, by induction on $k$ (the second axiom of (1.2) for $k \ge
2$, and $\mathrm{dequeue}( \mathrm{enqueue}( \mathrm{create} , v ) ) =
\mathrm{create}$ for $k = 1$), the normal form of $v_2 , \ldots , v_k$. The
axioms on $\mathrm{empty}$ and $\mathrm{top}$ give that the term is empty if
and only if $k = 0$ and that its front is $v_1$. For the sets, the axioms
(1.6) below decide $\mathrm{contains}( x , A )$ for each item $x$ and each
term $A$, by induction on $A$. Hence, if we take two sets as equal when they
contain the same items (the only equality that (1.6) can define, since it has
no equation among sets), each term is equal to a term made of
$\mathrm{insert}$ only, on the distinct items that it contains, in any order.
Of course, the axioms do not fix the cost of the operations, which is
rather the business of the realizations; a stack on a vector and a stack on a
list satisfy (1.1) in the same way, and differ in time and space
(cf. [§3.2](03-stack.md#sec-3-2) and [§3.3](03-stack.md#sec-3-3)).

## 1.3 The interfaces {#sec-1-3}

An *interface* (i.e., an abstract data type, as a program sees it) states
what a structure does, and an *implementation* (or realization) how it does
it. There are typically several realizations of one interface, which differ
in the cost of the operations, and choosing among them is the first decision
in the use of a library ([Morin 2013,
§1.2](Z-bibliography.md#ref-morin-cpp)). ADS has the interfaces of two
textbooks. Those of [Montresor 2025](Z-bibliography.md#ref-montresor2025)
name the operations as its pseudocode does, and are the concepts of
`ADS/ADT.h`. Those of [Morin 2013, §1.2](Z-bibliography.md#ref-morin-cpp)
read the sequences by rank and the sets through the items they find, and are
the concepts of `ADS/sequence/IndexedList.h` and `ADS/set/SetInterfaces.h`,
the latter with two more concepts of the library that view the keys of a
dictionary as such a set. [Table 1.1](01-introduction.md#tab-1-1) lists them,
with the chapters where their realizations are described. The concepts of the
other areas (the PRIORITY QUEUE of `ADS/priority/PriorityQueue.h`, the GRAPH
of `ADS/graph/Graph.h`, the executors of `ADS/parallel/Executor.h`) are
described with their areas instead.

<span id="tab-1-1"></span>**Table 1.1.** The concepts of the interfaces of
chapter 1, their operations and the chapters of their realizations; M is
[Montresor 2025](Z-bibliography.md#ref-montresor2025), O is [Morin
2013](Z-bibliography.md#ref-morin-cpp), and ADS marks a concept of the
library.

| Concept | Interface | Operations | Source | Chapters |
|----------------|------------|-------------------------|-------|--------|
| `Sequence` | SEQUENCE | `empty()`, `finished()`, `head()`, `tail()`, `next()`, `prev()`, `insert()`, `remove()`, `read()`, `write()` | M, §3.2.1 | [2](02-sequence.md#ch-2) |
| `Set` | SET | `size()`, `contains()`, `insert()`, `remove()` | M, §3.2.2 | [10](10-set.md#ch-10) |
| `Dictionary` | DICTIONARY | `lookup()`, `insert()`, `remove()` | M, §3.2.3 | [7](07-dictionary.md#ch-7), [8](08-tree.md#ch-8) |
| `Stack` | STACK | `empty()`, `push()`, `pop()`, `top()` | M, §4.3.1 | [3](03-stack.md#ch-3) |
| `Queue` | QUEUE | `empty()`, `enqueue()`, `dequeue()`, `top()` | M, §4.3.1 | [4](04-queue.md#ch-4) |
| `IndexedList` | LIST | `size()`, `operator[]`, `insert( i , x )`, `erase( i )` | O, §1.2.2 | [2](02-sequence.md#ch-2), [4](04-queue.md#ch-4) |
| `IndexedDeque` | DEQUE | `size()`, `push_front()`, `push_back()`, `pop_front()`, `pop_back()`, `front()`, `back()` | O, §1.2.1 | [2](02-sequence.md#ch-2), [4](04-queue.md#ch-4) |
| `USet` | USet | `size()`, `insert()`, `remove()`, `find()` | O, §1.2.3 | [1](01-introduction.md#ch-1) |
| `SSet` | SSet | those of `USet` and `lowerBound()` | O, §1.2.4 | [1](01-introduction.md#ch-1) |
| `KeyedDictionary` | USet of keys | `findKey()`, `insert( k , v )`, `remove( k )` | ADS | [10](10-set.md#sec-10-4) |
| `OrderedDictionary` | SSet of keys | those of `KeyedDictionary` and `lowerBoundKey()` | ADS | [10](10-set.md#sec-10-4) |

### 1.3.1 Stacks, queues and deques {#sec-1-3-1}

A queue, in the wide sense of [Morin 2013,
§1.2.1](Z-bibliography.md#ref-morin-cpp), is a collection to which items are
added and from which the next item is removed, its *queueing discipline*
deciding which item is the next one. A first in, first out discipline (FIFO)
removes the items in the order in which they were added, and gives the QUEUE
of (1.2). A last in, first out discipline (LIFO) removes the item added last,
and gives the STACK of (1.1); a discipline of priorities removes the item of
least priority, and gives the PRIORITY QUEUE of chapter
[9](09-priority.md#ch-9). In ADS we keep the names of [Montresor 2025,
§4.3.1](Z-bibliography.md#ref-montresor2025), i.e., `push()`, `pop()` and
`top()` for the stack and `enqueue()`, `dequeue()` and `top()` for the queue,
while Morin calls both pairs `add()` and `remove()`. A DEQUE is a sequence
changed at both ends, by `push_front()`, `push_back()`, `pop_front()` and
`pop_back()`, and read by `front()` and `back()`; these are the names of
`std::deque` for the `addFirst()`, `addLast()`, `removeFirst()` and
`removeLast()` of Morin, and the concept is `IndexedDeque`. A deque realizes
both of the other two, since `push_front()` and `pop_front()` give a stack,
and `push_back()` with `pop_front()` a queue.

A stack is the "natural" structure of the nested computations, and [Morin
2013, exercises 1.2 and 1.3](Z-bibliography.md#ref-morin-cpp) make this
precise. A *Dyck word* is a sequence $w_1 , \ldots , w_n$ of $+1$ and $-1$
whose prefix sums $s_j = w_1 + \cdots + w_j$ are never negative (with no
condition on $s_n$, as in the exercise). If we read $+1$ as a
$\mathrm{push}$ and $-1$ as a $\mathrm{pop}$, $w$ becomes a sequence of
operations on a stack; by (1.1) each $\mathrm{push}$ adds one item and each
$\mathrm{pop}$ removes one, and hence the height of the stack after $j$
operations is $s_j$. Since the items pushed play no role, the function
`isDyckWord()` of `ADS/stack/StackAlgorithms.h` keeps the stack as its
height $h$ ([Algorithm 1.1](01-introduction.md#alg-1-1)).

<span id="lem-1-2"></span>**Lemma 1.2.** *The sequence $w$ is a Dyck word
if and only if the operations it encodes, applied to an empty stack, never
apply $\mathrm{pop}$ to the empty stack; the stack is empty at the end if
and only if, in addition, $s_n = 0$. Hence `isDyckWord()` decides whether
$w$ is a Dyck word in $O( n )$ time and $O( 1 )$ space.*

*Proof.* Let $h_j$ be the height of the stack after the first $j$
operations. As long as no $\mathrm{pop}$ is applied to the empty stack, one
has $h_j = s_j$, by induction on $j$ and (1.1). The first $\mathrm{pop}$
applied to the empty stack, if any, is thus the operation $j$ for the least
$j$ with $s_{j-1} = 0$ and $w_j = -1$, i.e., for the least $j$ with $s_j <
0$, since the prefix sums change by 1 at each step and the first negative
one is therefore $-1$, reached from 0. Hence no $\mathrm{pop}$ is applied to
the empty stack if and only if no prefix sum is negative, and in that case
the final height is $s_n$, which is 0 exactly when the stack is empty at the
end. Finally, `isDyckWord()` ([Algorithm 1.1](01-introduction.md#alg-1-1))
keeps $h = s_j$ and returns false at the first $j$ with $h = 0$ and $w_j =
-1$; it makes $O( 1 )$ operations per item, and its counter $h \le n$ takes
one word (cf. [§1.6](01-introduction.md#sec-1-6)). $\square$

<span id="alg-1-1"></span>**Algorithm 1.1.** The Dyck words and the
matched strings of brackets by a stack ([Morin 2013, exercises 1.2 and
1.3](Z-bibliography.md#ref-morin-cpp)).

--8<-- "generated/StackAlgorithms-isDyckWord.pseudo.md"

--8<-- "generated/StackAlgorithms-isMatched.pseudo.md"

A string of the brackets `()`, `[]` and `{}` is *matched* when the brackets
pair up properly. For instance, `{{()[]}}` is matched, while `{{()]}` is
not, since its second `{` faces a `]`. Similarly, `isMatched()`
([Algorithm 1.1](01-introduction.md#alg-1-1)) pushes each open bracket and
pops one at each closed bracket, which must be of the same kind, and answers
that the string is matched if no pop fails or mismatches and the stack is
empty at the end, in $O( 1 )$ time per character and $O( n )$ in all. In
fact, read with $+1$ for an open bracket and $-1$ for a closed one, a
matched string is a Dyck word with $s_n = 0$ by [Lemma
1.2](01-introduction.md#lem-1-2); the stack, which here keeps the brackets
themselves, also checks that each pair is of one kind. A third exercise
reverses a stack through a queue (`reverseWithQueue()`). We pop all the
items into the queue, and push them back in the order in which they leave
it. Indeed, the queue keeps the order of the pops, i.e., from the top down,
and the first item pushed back (the old top) ends at the bottom; hence, the
order is reversed, in $O( n )$ time
([Algorithm 3.8](03-stack.md#alg-3-8)).

### 1.3.2 Sequences and lists {#sec-1-3-2}

The SEQUENCE of [Montresor 2025,
§3.2.1](Z-bibliography.md#ref-montresor2025) is a dynamic sequence of items
$s_0 , \ldots , s_{n-1}$ reached through *positions*. Here $\mathit{pos}_i$
is the position of $s_i$, of the type `Pos` of the realization, and two more
positions, $\mathit{pos}_{-1}$ and $\mathit{pos}_n$, come before the first
item and after the last one, the observer `finished( p )` being true on
these two and only on them. The operations `head()`, `tail()`, `next()` and
`prev()` move among the positions, while `read()` and `write()` read and
change the item of a position. With $p = \mathit{pos}_i$, `insert( p , v )`
puts $v$ at the index $i$, the old items from the index $i$ on moving one
place on, and returns the position of the new item. Similarly, `remove( p )`
removes the item of index $i$ and returns the position of the new item of
index $i$; hence the axioms

$$
\mathrm{read}( \mathrm{insert}( p , v ) ) = v , \qquad
\mathrm{remove}( \mathrm{insert}( p , v ) ) = s , \qquad
\mathrm{read}( \mathrm{write}( p , v ) ) = v , \tag{1.4}
$$

the last one with the other items unchanged, together with
$\mathrm{empty}( s ) = \mathrm{finished}( \mathrm{head}( s ) )$, which makes
`empty()` redundant. What a position is depends on the realization (an
index of a vector, the address of a cell, a cursor in a vector of cells),
and so does the cost of each operation, while (1.4) holds on all of them.

The LIST of [Morin 2013, §1.2.2](Z-bibliography.md#ref-morin-cpp) reaches the
items by their *rank* instead: its `get( i )` and `set( i , x )` read and
write $x_i$, its `add( i , x )` sets $x_{j+1} \gets x_j$ for
$j = n - 1 , \ldots , i$, then $x_i \gets x$ and $n \gets n + 1$, and its
`remove( i )` sets $x_j \gets x_{j+1}$ for $j = i , \ldots , n - 2$ and
$n \gets n - 1$ ([Figure 1.1](01-introduction.md#fig-1-1)). The concept
`IndexedList` of `ADS/sequence/IndexedList.h` requires these operations with
the names of the standard library, i.e., `size()`, `operator[]` for both
`get()` and `set()`, `insert( i , x )` and `erase( i )`; it is not called
`List`, since that is the name of the doubly linked list of
`ADS/sequence/List.h`. A LIST realizes a DEQUE by

$$
\begin{array}{ll}
\mathrm{push\_front}( x ) = \mathrm{insert}( 0 , x ) , &
\mathrm{pop\_front}() = \mathrm{erase}( 0 ) , \\
\mathrm{push\_back}( x ) = \mathrm{insert}( n , x ) , &
\mathrm{pop\_back}() = \mathrm{erase}( n - 1 ) ,
\end{array} \tag{1.5}
$$

and a realization whose name contains "stack" or "deque" (e.g.,
`RootishArrayStack`, `DualArrayDeque`) is a LIST that is especially "fast" in
(1.5) at one end or at both. In ADS, the realizations of `IndexedList` are
`RingDeque` (chapter [4](04-queue.md#ch-4)), `DualArrayDeque`, `Treque`,
`ContiguousDeque`, `RootishArrayStack`, `TieredVector`, `CubishArrayStack`,
`SEList`, `SkipListSequence` and `TreapList` (chapter
[2](02-sequence.md#ch-2)), and those of `IndexedDeque` are the first four
of them, together with `TieredVector`, `SEList` and `XorList`. The test
program `ods_lists` checks at compile time that the first eight are models
of `IndexedList` and the seven realizations of the DEQUE models of
`IndexedDeque`, and its test `ods_lists.ods-1.2.interfaces` runs one
function template on those eight lists. Furthermore, the header has two
rotations of a LIST, `rotateArray()` and `rotate()`, which solve [Morin
2013, exercises 2.4 and 2.5](Z-bibliography.md#ref-morin-cpp) and are
described with the sequences in chapter [2](02-sequence.md#ch-2).

![Figure 1.1. A LIST of six items read by rank, `l[2]` reading `c` (in violet), and the same list after `insert(2, x)`, which writes `x` at the rank 2 (in orange) and moves the items from the rank 2 on by one rank; a DEQUE changes the two ends only.](../figures/intro-list.svg){#fig-1-1}

Note that the two interfaces differ somewhat in what is "cheap". A position
of a linked list is the address of its cell, and `insert()` and `remove()` at
a position take $O( 1 )$ time, while reaching the rank $i$ takes $O( 1 +
\min\{ i , n - i \} )$ steps from the nearer end. In a vector, on the other
hand, a rank is an index, reached in $O( 1 )$ time, while an insertion at the
rank $i$ moves $n - i$ items. Roughly speaking, a program that walks a
sequence and changes it where it stands had better use the positions of a
SEQUENCE, and one that jumps among ranks the LIST.

### 1.3.3 Sets, dictionaries and bags {#sec-1-3-3}

The SET of [Montresor 2025, §3.2.2](Z-bibliography.md#ref-montresor2025) is a
finite collection of distinct items, with `size()`, `contains( x )`,
`insert( x )` and `remove( x )`. Its axioms define the observer on each
constructor,

$$
\begin{aligned}
\mathrm{contains}( x , \mathrm{insert}( y , A ) ) & =
( x = y ) \lor \mathrm{contains}( x , A ) , \\
\mathrm{contains}( x , \mathrm{remove}( y , A ) ) & =
( x \ne y ) \land \mathrm{contains}( x , A ) ,
\end{aligned} \tag{1.6}
$$

with $\mathrm{contains}( x , \mathrm{create} ) = \mathbf{false}$; inserting an
item already there, or removing one that is not, thus leaves the set as it is,
and in this way the library relaxes the preconditions $x \notin A$ and
$x \in A$ that some specifications state. The DICTIONARY of [Montresor 2025,
§3.2.3](Z-bibliography.md#ref-montresor2025) is a univocal relation from keys
to values. Its `lookup( k )` gives the value of the key $k$ or nothing (the
nil of the book, `std::nullopt` in the code), `insert( k , v )` associates $v$
with $k$, replacing the value that $k$ had, and `remove( k )` removes $k$. Its
axioms are those of (1.6) with `lookup()` in place of `contains()`, and both
`lookup()` and `remove()` are total, i.e., the key need not be there.

The USet of [Morin 2013, §1.2.3](Z-bibliography.md#ref-morin-cpp) has `size()`
and three more operations. Its `insert( x )` (Morin's `add( x )`) adds $x$
unless an item equal to $x$ is there, and returns whether it did,
`remove( x )` returns whether it removed an item equal to $x$, and `find( x )`
gives the address of the item $y$ of the set equal to $x$, or nil. The
distinction between $x$ and $y$ matters, since two items may be equal without
being identical. If a pair $( k , v )$ is equal to another when the keys are
equal, the pair stored in a USet is found by $\mathrm{find}( ( k , \cdot ) )$
with any value, and the USet then serves as a dictionary. The SSet of [Morin
2013, §1.2.4](Z-bibliography.md#ref-morin-cpp) keeps items of a total order,
and adds the *successor search* of the least item $y \ge x$, which is
meaningful even when no item equals $x$. It is Morin's `find( x )` of an SSet,
and `lowerBound( x )` in ADS, where `find( x )` keeps the meaning it has in
the USet. Order usually costs something (perhaps more than one would like):
for instance, the search trees of chapter [8](08-tree.md#ch-8) answer a
successor search in $O( \log n )$ time, while a hash table gives the `find()`
of a USet in $O( 1 )$ expected time (chapter [7](07-dictionary.md#ch-7)); a
program had better use an SSet only when it needs the order.

In `ADS/set/SetInterfaces.h`, the concepts `USet` and `SSet` require these
operations, with `insert()` and `remove()` that give a `bool`, and `find()`
and `lowerBound()` that give something convertible to a pointer to a constant
item, nil when there is none; `SSet` refines `USet`, i.e., an `SSet` is also
a `USet`. The same header has two concepts of the library for the
dictionaries that show their keys as a set. A `KeyedDictionary` has the
`insert( k , v )` and the `remove( k )` of a DICTIONARY, and `findKey( k )`,
the address of the key equal to $k$ that it holds, or nil, a search that may
change the representation (as that of a splay tree does) but not the set of
the keys. An `OrderedDictionary` is a `KeyedDictionary` that also has
`lowerBoundKey( k )`, the address of the least key not smaller than $k$, or
nil. On a `KeyedDictionary`, the adaptor `DictionarySet` is a USet, and on
the second an SSet ([§10.4](10-set.md#sec-10-4)), which is how each hash
table, search tree, skip list and B-tree of the library, whose `lowerBound()`
gives a pair or an iterator rather than the address of an item, serves as a
set of Morin. Finally, a BAG is a USet that keeps all the items equal to one
another ([Morin 2013, exercise 1.5](Z-bibliography.md#ref-morin-cpp)). Its
`insert( x )` always adds $x$, `find( x )` gives one of the items equal to
$x$, and `findAll( x )` gives them all. Its realization `Bag` models `USet`,
with an `insert()` that is always true (cf.
[§1.4](01-introduction.md#sec-1-4)).

## 1.4 Reference realizations {#sec-1-4}

The simplest realizations of the USet and of the SSet keep
the items in a vector, as [Morin 2013, exercise
1.6](Z-bibliography.md#ref-morin-cpp) suggests. They are
rather "slow", but short enough to be evidently correct, and
the tests use them as oracles for the faster ones.
`ArrayUSet` keeps the $n$ items in the places $0 , \ldots ,
n - 1$ of a vector $A$, in no order, with no two of them equal
by its equality `Eq` (`std::equal_to<>` by default). Its
`find( x )` scans $A$, `insert( x )` appends $x$ after a
`find()` has ruled it out, and `remove( x )` moves the last
item into the place of the item it removes, which keeps $A$
without gaps ([Figure 1.2](01-introduction.md#fig-1-2) and
[Algorithm 1.2](01-introduction.md#alg-1-2)).

![Figure 1.2. An `ArrayUSet` of five items, and `remove(3)`: the scan reads the places 0 and 1 (in violet), and the last item, 8, moves into the place 1 (in orange); the free places are outlined.](../figures/intro-uset.svg){#fig-1-2}

<span id="alg-1-2"></span>**Algorithm 1.2.** The removal from an
`ArrayUSet` and the insertion into an `ArraySSet` ([Morin 2013, exercises
1.6 and 1.7](Z-bibliography.md#ref-morin-cpp)).

--8<-- "generated/SetInterfaces-ArrayUSet-remove.pseudo.md"

--8<-- "generated/SetInterfaces-ArraySSet-insert.pseudo.md"

In the code, we move the last item instead of copying it, and we do
not move it at all when the item removed is the last one.

`ArraySSet`, instead, keeps the items in strictly increasing order by the
order `C` (`std::less<>` by default), two items being equal when neither is
smaller than the other. This is the invariant that its contracts check at the
level 3 (cf. [§1.7](01-introduction.md#sec-1-7)), and both classes give their
vector, read-only, by `items()`. Hence we can make `lowerBound( x )` a binary
search, which [Morin 2013, exercise 1.7](Z-bibliography.md#ref-morin-cpp)
suggests among the improvements of the realization on a vector, and
`find( x )` is a `lowerBound( x )` followed by a test of equality. We search
for the place of an insertion (or of a removal) in the same way. Then we move
the items after that place by one place, as a single block, which is the other
improvement that the exercise suggests ([Figure
1.3](01-introduction.md#fig-1-3)); the `insert()` of `std::vector` makes the
move, and it becomes one `memmove()` when the items are trivially copyable.

![Figure 1.3. An `ArraySSet` of six items, and `insert(5)`: the binary search probes the places 3, 1 and 2 (in violet, in this order), the items 7, 8 and 9 move by one place as one block, and 5 is written in the place 3 (in orange).](../figures/intro-sset.svg){#fig-1-3}

<span id="lem-1-3"></span>**Lemma 1.3.** *On a set of $n$ items,
`ArrayUSet` takes $O( n )$ time for `find()`, `insert()` and `remove()`, and
`remove()` takes $O( 1 )$ time after its scan. `ArraySSet` takes at most
$\lceil \log_2 ( n + 1 ) \rceil$ comparisons for `lowerBound()` and
`find()` (one more for the test of equality), and $O( \log n + n - i )$
time for an `insert()` or a `remove()` at the place $i$. Each of the two
takes $\Theta( \hat{n} )$ space, where $\hat{n}$ is the largest size the set
has had (its vector never shrinks), and $O( 1 )$ amortized time for the
growth of its vector.*

*Proof.* In `ArrayUSet`, `find()` compares $x$ with at most the $n$ items
of $A$, `insert()` makes one `find()` and one append, and `remove()` makes
one `find()` and then moves at most one item and shortens $A$ by one, in
$O( 1 )$ time. In `ArraySSet`, `lowerBound()` is a binary search, which
keeps an interval of candidate places halved at each comparison
([Lemma 1.5](01-introduction.md#lem-1-5)), and `find()` adds one test of
equality; an `insert()` or a `remove()` at the place $i$ makes one binary
search and moves the $n - i$ items after the place (fewer by one for a
removal), as one block. Also, the vector is a
`std::vector`, whose growth by a constant factor costs $O( 1 )$ amortized
time per insertion ([Lemma 3.3](03-stack.md#lem-3-3)), and which never
shrinks on a removal. $\square$

A BAG is a USet of groups, as [Morin 2013, exercise
1.5](Z-bibliography.md#ref-morin-cpp) suggests. `Bag` keeps
the number $n$ of its items and a hash table $G$ (a
`FlatHashTable`, chapter [7](07-dictionary.md#ch-7)) from an
item to the vector of the items equal to it, in the order of
their insertions. Its invariant is that no group is empty and
that the groups hold $n$ items in all. An `insert( x )`
appends $x$ to the group of $x$, or makes a new group
$\langle x \rangle$ when there is none. A `remove( x )`
removes the last item of the group, and the group itself when
the item was its only one, and `find( x )` gives the first
item of the group, and `findAll( x )` a copy of the group
([Figure 1.4](01-introduction.md#fig-1-4) and [Algorithm
1.3](01-introduction.md#alg-1-3)). Also, the class gives
`count( x )`, the size of the group, and `distinct()`, the
number of groups, besides `size()` and `empty()`, which take
$O( 1 )$ time.

![Figure 1.4. A `Bag` of five items in three groups, before and after `insert(b3)`: the place of the table that the search reads (in violet) gives the group of `b`, to which `b3` is appended (in orange); the free places of the table are outlined.](../figures/intro-bag.svg){#fig-1-4}

<span id="alg-1-3"></span>**Algorithm 1.3.** The operations of `Bag`, with
$G$ the table of the groups ([Morin 2013, exercise
1.5](Z-bibliography.md#ref-morin-cpp)).

--8<-- "generated/Bag-insert.pseudo.md"

--8<-- "generated/Bag-remove.pseudo.md"

<span id="lem-1-4"></span>**Lemma 1.4.** *If the operations of the table
$G$ take $O( 1 )$ expected amortized time, then `insert()` and `remove()`
of `Bag` take $O( 1 )$ expected amortized time, `find()` and `count()`
$O( 1 )$ expected time, and `findAll( x )` $O( 1 + c )$ expected time,
where $c$ is the number of items equal to $x$; the space is $O( \hat{n} +
\sum_x \hat{c}_x )$, where $\hat{n}$ is the largest size the bag has had and
$\hat{c}_x$ the largest size of the group of $x$ since it was made, the sum
running over the groups present (hence at most the number of insertions).
After each operation no group is empty, and the groups hold $n$ items in
all.*

*Proof.* The invariant holds on the empty bag; an `insert()` adds one item
to a group, or a new group of one item, and increments $n$, while a
`remove()` that finds a group removes one of its items, or the group
itself when it has one item only, and decrements $n$. Each operation makes
one search in $G$. Besides, `insert()` and
`remove()` make at most one insertion or removal in $G$, and an append or a
removal at the end of one vector, whose amortized cost is $O( 1 )$ ([Lemma
3.3](03-stack.md#lem-3-3)); `findAll()` copies $c$ items. Finally, the groups
hold $n$ items, and there are at most $n$ of them, each with its key in $G$;
neither $G$ nor the vector of a group shrinks on a removal, so that $G$
keeps $O( \hat{n} )$ places and the vector of the group of $x$ the
$O( \hat{c}_x )$ places of its largest size, while the vector of a group
removed is freed. $\square$

The hypothesis of [Lemma 1.4](01-introduction.md#lem-1-4) is that of the
hash tables of chapter [7](07-dictionary.md#ch-7), where it is stated with
its assumptions on the hash function. We remark that a group keeps all the
items equal to $x$, not a counter, since equal items need not be identical
(in the test of the exercise they are records equal by their key), which
sets `Bag` apart from the multiset of counters `HashMultiset` of chapter
[10](10-set.md#ch-10).

In `ADS/set/SetInterfaces.h`, the declarations of `ArrayUSet` and
`ArraySSet` that a user calls are

```cpp
// declarations of <ADS/set/SetInterfaces.h>
template< class T , class Eq = std::equal_to<> >
class ArrayUSet
{
 public:
 using Item = T;
 explicit ArrayUSet( Eq eq = Eq() );
 std::size_t size( void ) const;
 const T * find( const T & x ) const;
 bool insert( const T & x );
 bool remove( const T & x );
 const std::vector< T > & items( void ) const;
 };
template< class T , class C = std::less<> >
class ArraySSet
{
 public:
 using Item = T;
 explicit ArraySSet( C less = C() );
 std::size_t size( void ) const;
 const T * find( const T & x ) const;
 const T * lowerBound( const T & x ) const;
 bool insert( const T & x );
 bool remove( const T & x );
 const std::vector< T > & items( void ) const;
 };
```

In `ADS/set/Bag.h`, the declarations of `Bag` that a user calls are

```cpp
// declarations of <ADS/set/Bag.h>
template< class T , class H = DefaultHash< T > ,
          class Eq = std::equal_to< T > >
class Bag
{
 public:
 using Item = T;
 explicit Bag( H h = H() , Eq eq = Eq() );
 std::size_t size( void ) const;
 bool empty( void ) const;
 std::size_t distinct( void ) const;
 bool insert( const T & x );
 bool remove( const T & x );
 const T * find( const T & x ) const;
 std::vector< T > findAll( const T & x ) const;
 std::size_t count( const T & x ) const;
 };
```

## 1.5 Mathematical background {#sec-1-5}

We recall here the notation and the few facts that the analyses of the
following chapters use, while the textbooks of [Graham, Knuth and Patashnik
1994](Z-bibliography.md#ref-graham1994) and of [Lehman, Leighton and Meyer
2018](Z-bibliography.md#ref-lehman2018) treat them at length, and [Knuth
1997, §1.2](Z-bibliography.md#ref-knuth1997) gathers those of the analysis
of algorithms.

### 1.5.1 Exponentials and logarithms {#sec-1-5-1}

For a real $b > 0$ and an integer $x > 0$, we denote by $b^x$ the product
of $x$ factors equal to $b$, while $b^0 = 1$ and $b^{-x} = 1 / b^x$; for a real
$x$, $b^x = e^{x \ln b}$, by the exponential function $e^x$. For $b > 1$
and $k > 0$, the logarithm $\log_b k$ is the unique real $x$ such that $b^x
= k$. Two manipulations recur in the analyses, i.e., the removal of a
logarithm from an exponent and the change of its base,

$$
b^{\log_b k} = k , \qquad \log_b k = \frac{\log_a k}{\log_a b} .
\tag{1.7}
$$

In this manual we write $\log k$ for the binary logarithm $\log_2 k$, and
$\ln k$ for the natural one, $\log_e k$, where $e = \lim_{n \to \infty} ( 1 +
1 / n )^n \approx 2.71828$; by (1.7), $\ln k = ( \ln 2 ) \log k \approx 0.693
\log k$. The natural logarithm appears as the integral $\int_1^k \mathrm{d}x
/ x = \ln k$, and the binary one as a number of halvings. Indeed, $\lceil
\log k \rceil$ is the least number of times that $k$ must be halved (rounding
up) to reach 1, and $\lfloor \log k \rfloor + 1$ is the number of bits of the
integer $k \ge 1$. On a word of the machine the latter is one instruction,
which C++20 gives as `std::bit_width( k )`. In ADS it is used wherever one
needs $\lfloor \log k \rfloor$ of an integer, e.g., in the codes of the
integers and in the rank and select of chapters [21](21-compression.md#ch-21)
and [22](22-succinct.md#ch-22).

<span id="lem-1-5"></span>**Lemma 1.5.** *A search that keeps a set of $a
\ge 1$ candidate answers and replaces it, after each comparison, with a set
of at most $\lceil a / 2 \rceil$ of them ends after at most $\lceil \log a
\rceil$ comparisons. Hence the binary search for the place of an item among
$n$ sorted items, which has $a = n + 1$ answers, takes at most $\lceil \log
( n + 1 ) \rceil$ comparisons.*

*Proof.* After $j$ comparisons at most $\lceil a / 2^j \rceil$ candidates
remain, by induction on $j$, since $\lceil \lceil a / 2^j \rceil / 2 \rceil
= \lceil a / 2^{j+1} \rceil$; for $j = \lceil \log a \rceil$ one has $a
\le 2^j$, and hence a single candidate, after which the search makes no more
comparisons. In fact, the search of `std::lower_bound()`, which `ArraySSet`
calls, keeps $c$ places, i.e., $a = c + 1$ answers, makes one comparison
while $c > 0$, and replaces them with $\lfloor c / 2 \rfloor$ or $c -
\lfloor c / 2 \rfloor - 1 \le \lfloor c / 2 \rfloor$ places, i.e., with at
most $\lfloor c / 2 \rfloor + 1 = \lceil a / 2 \rceil$ answers. $\square$

### 1.5.2 Factorials and binomial coefficients {#sec-1-5-2}

For an integer $n \ge 0$, $n! = 1 \cdot 2 \cdots n$ (with $0! = 1$) is the
number of the permutations of $n$ distinct items. Stirling's approximation,
with the bounds of [Robbins 1955](Z-bibliography.md#ref-robbins1955), is

$$
n! = \sqrt{2 \pi n} \left( \frac{n}{e} \right)^n e^{\alpha( n )} , \qquad
\frac{1}{12 n + 1} < \alpha( n ) < \frac{1}{12 n} , \tag{1.8}
$$

for $n \ge 1$. Hence $\ln( n! ) = n \ln n - n + \frac{1}{2} \ln( 2 \pi n ) +
\alpha( n )$, and $\log( n! ) = n \log n - n \log e + O( \log n )$, the form
that gives the lower bound on the comparisons of a sort. A sort by
comparisons must tell apart the $n!$ orders of its input, and each
comparison has two outcomes; hence it needs at least
$\lceil \log( n! ) \rceil$ comparisons in the worst case, which
[Theorem 12.1](12-sort.md#thm-12-1) proves by the comparison tree of the
sort. For integers $0 \le k \le n$, the binomial coefficient

$$
\binom{n}{k} = \frac{n!}{k! ( n - k )!} \tag{1.9}
$$

is the number of the subsets of $k$ items of a set of $n$ items (a
"small" number only when $k$ or $n - k$ is "small"), and our analyses use
the identity $\binom{n}{k} = \binom{n-1}{k-1} + \binom{n-1}{k}$
(the subsets with the item $n$ and those without it), together with $k
\binom{n}{k} = n \binom{n-1}{k-1}$ and $\sum_{k=0}^n \binom{n}{k} = 2^n$.
They also use the bounds $( n / k )^k \le \binom{n}{k} \le ( e n / k )^k$
for $1 \le k \le n$ ([Graham, Knuth and Patashnik 1994,
§5.1](Z-bibliography.md#ref-graham1994)). The functions of the library that
compute these numbers exactly, on integers of any length, are in chapter
[17](17-numeric.md#ch-17).

### 1.5.3 Asymptotic notation {#sec-1-5-3}

The running time of an operation depends on the machine, on the compiler
and on the run, and even its count of instructions is hard to compute
exactly. We therefore bound it up to a constant factor, by the
asymptotic notation of [Knuth 1976](Z-bibliography.md#ref-knuth1976). For a
function $f( n )$, one has

$$
O( f( n ) ) = \{ g( n ) : \text{there are } c > 0 \text{ and } n_0
\text{ such that } g( n ) \le c f( n ) \text{ for all } n \ge n_0 \} ,
\tag{1.10}
$$

and $\Omega( f( n ) )$ is defined in the same way with $g( n ) \ge c f( n
)$, while $\Theta( f( n ) ) = O( f( n ) ) \cap \Omega( f( n ) )$, and $o( f(
n ) )$ is the set of the $g( n )$ such that $g( n ) / f( n ) \to 0$. As
usual, we write $g( n ) = O( f( n ) )$ for $g( n ) \in O( f( n ) )$, and an
expression such as $T( n ) = 2 \log n + O( 1 )$ means that $T( n ) - 2 \log
n$ is a function of $O( 1 )$. For instance, $3 n \log n + 10 n + 50 = O( n
\log n )$, since for $n \ge 2$ one has $\log n \ge 1$ and $n \log n \ge 2$,
and hence $3 n \log n + 10 n + 50 \le 3 n \log n + 10 n \log n + 25 n \log n =
38 n \log n$; (1.10) thus holds with $c = 38$ and $n_0 = 2$. The inclusions

$$
O( 1 ) \subset O( \log n ) \subset O( n^b ) \subset O( n^b \log n )
\subset O( n^{b'} ) \subset O( c^n ) , \tag{1.11}
$$

for constants $0 < b < b'$ and $c > 1$, compare the usual costs.

<span id="lem-1-6"></span>**Lemma 1.6.** *Each inclusion of (1.11) is
strict, and it still holds, strictly, when both of its sides are
multiplied by the same positive function $h( n )$ (e.g., $h( n ) = n$ gives
$O( n ) \subset O( n \log n )$).*

*Proof.* For $\varepsilon > 0$ and $x \ge 1$ one has $\ln x = ( \ln
x^\varepsilon ) / \varepsilon \le ( x^\varepsilon - 1 ) / \varepsilon <
x^\varepsilon / \varepsilon$, since $\ln y \le y - 1$ for $y > 0$; hence
$\log n / n^\varepsilon < 1 / ( \varepsilon \ln 2 )$ for $n \ge 1$, and
by the same bound with $\varepsilon / 2$ the ratio tends to 0. Now let
$f_1 , f_2$ be two consecutive functions of (1.11), say $f_1( n ) = n^b
\log n$ and $f_2( n ) = n^{b'}$. We show that $f_1( n ) / f_2( n ) \to
0$, which gives both $f_1 = O( f_2 )$ (hence $O( f_1 ) \subseteq O( f_2 )$,
since $O( \cdot )$ is transitive) and $f_2 \notin O( f_1 )$. The ratios
are $1 / \log n$, $\log n / n^b$, $1 / \log n$ and $\log n /
n^{b' - b}$, which tend to 0 by the bound above with $\varepsilon = b$ and
$\varepsilon = b' - b$; the last one is $n^{b'} / c^n = 2^{b' \log n - n
\log c}$, whose exponent tends to $-\infty$, since $b' \log n / n \to
0$. A positive factor $h( n )$ common to $f_1$ and $f_2$ leaves their ratio
unchanged. $\square$

With more than one variable, as in the $O( n +
k )$ space of $k$ stacks of $n$ items in all (cf. [§3.4](03-stack.md#sec-3-4)),
$g = O( f )$ means that there are $c > 0$ and $z$ such that $g( n_1 ,
\ldots , n_k ) \le c f( n_1 , \ldots , n_k )$ whenever $g( n_1 , \ldots ,
n_k ) \ge z$, which agrees with (1.10) when $f$ increases, while other texts
define it otherwise ([Morin 2013, §1.3.3](Z-bibliography.md#ref-morin-cpp)).

Two costs of the same order cannot be ranked by their orders, since the
constants hidden by (1.10) depend on the machine. Two costs of different
orders can, but only for $n$ "large" enough, and the threshold may matter in
practice. [Figure 1.5](01-introduction.md#fig-1-5) compares $50 n \log n$,
the count of a sort of order $n \log n$ with a "large" constant, with $n^2$,
that of a quadratic sort with a small one. Here the quadratic sort is the
faster up to $n \approx 439$ (where $n = 50 \log n$), and the slower beyond.
This is why the quicksorts of chapter [12](12-sort.md#ch-12) switch to the
insertion sort on the "short" ranges, where its "small" constant usually
wins.

![Figure 1.5. The functions $50 n \log n$ and $n^2$ for $n \le 1000$: $n^2$ (in violet) is the smaller up to $n \approx 439$, where they cross, and the larger beyond, by a margin that grows with $n$.](../figures/intro-growth.svg){#fig-1-5}

### 1.5.4 Randomization and probability {#sec-1-5-4}

We call *randomized* the structures of the library that make random choices
that depend neither on the items they store nor on the operations they
receive (the levels of a skip list, the priorities of a treap, the function
of a universal hash), and the running time of an operation is then a random
variable. For a discrete random variable $X$ on a countable set $U$, its
*expected value* is

$$
\mathrm{E}[ X ] = \sum_{x \in U} x \Pr\{ X = x \} . \tag{1.12}
$$

In the analyses of this manual we take the probabilities over the random
choices of the structure, never over its input, unless the contrary is said
(as for the average cases of chapter [12](12-sort.md#ch-12)). The property
that the analyses use most is the *linearity of expectation*, i.e.,
$\mathrm{E}[ X_1 + \cdots + X_k ] = \mathrm{E}[ X_1 ] + \cdots + \mathrm{E}[
X_k ]$ for any random variables, independent or not ([Motwani and Raghavan
1995, §1.3](Z-bibliography.md#ref-motwani1995)). It is often applied to a
count written as a sum of *indicator variables*, each one 1 when an event
happens and 0 otherwise, whose expected value is the probability of its
event.

<span id="lem-1-7"></span>**Lemma 1.7.** *Let the $n$ distinct items of a
vector be in an order drawn uniformly among the $n!$ orders, and let a scan
keep the least item seen so far. The expected number of times that the
least item changes (the first item included) is the harmonic number $H_n =
1 + 1/2 + \cdots + 1/n$, and $\ln( n + 1 ) \le H_n \le 1 + \ln n$.*

*Proof.* Let $I_i$ be 1 when the item of the place $i$ is smaller than all
the items before it (the places counted from 1, so that $I_1 = 1$). In a
uniform order the relative order of the first $i$ items is uniform, and
their least is in any of the $i$ places with the same probability; hence
$\mathrm{E}[ I_i ] = \Pr\{ I_i = 1 \} = 1 / i$, and by the linearity of
expectation the number of changes $X = I_1 + \cdots + I_n$ has $\mathrm{E}[
X ] = H_n$. The bounds follow by summing $\int_k^{k+1} \mathrm{d}x / x \le 1
/ k$ for $k = 1 , \ldots , n$, which gives $\ln( n + 1 ) \le H_n$, and $1 /
k \le \int_{k-1}^k \mathrm{d}x / x$ for $k = 2 , \ldots , n$, which gives
$H_n - 1 \le \ln n$. $\square$

The proof needs neither the distribution of $X$ nor the independence of the
$I_i$ (which happen to be independent), and the same device also bounds the
expected depth of a node of a treap and the expected cost of a randomized
quicksort (chapters [8](08-tree.md#ch-8) and [12](12-sort.md#ch-12)). A bound
that holds *with high probability* holds with probability at least $1 -
n^{-c}$ for a constant $c > 0$, and it is stronger than a bound on the
expected value (when, as usual, the cost is also bounded in the worst case).
In ADS, the random choices come from the generators of
`ADS/numeric/RandomGenerators.h` (chapter [17](17-numeric.md#ch-17)), seeded
by the caller, and a run can thus be repeated exactly; the tests fix their
seeds.

We remark that a bound over the random choices holds only if the input is
chosen without knowing them: whoever knows the seed of a treap can insert
its keys in the order of their priorities and make it a path, and whoever
knows the key of a hash can write keys that all collide (cf.
[§7.3.6](07-dictionary.md#sec-7-3-6) and [§8.6](08-tree.md#sec-8-6)). Hence,
since 0.2.0, a structure constructed without a seed takes one of its own,
`instanceSeed()` of `ADS/dictionary/RandomHashing.h`: the treaps, the skip
lists and the other structures that draw their shape (`Treap`,
`FingerTreap`, `HashedTreap`, `JoinTree` on its treaps,
`RandomizedSearchTree`, `TreapList`, `SkipList`, `IndexedSkipList`,
`SkipListSequence`), and the randomized grid of `closestPairSweep()`, at
each call. These seeds come from the *seed of the process*,
`processSeed()`, drawn at random at its first use (from
`std::random_device`, the clock and an address), and from the number of
the seeds given before, so that two instances have different seeds and no
input can be prepared against them. A `FastHash` constructed without a seed
takes instead `processHashSeed()`, drawn from the seed of the process and
the same for all the hashes of a process, since two hashes made by default
must be the same function (a table that hashes a key by `H()( k )` in two
places finds it only so). A run is repeated exactly by fixing
the seed of the process, either in the variable `ADS_SEED` of the
environment (e.g., `ADS_SEED=42 ./program`, a number in decimal or in
hexadecimal with `0x`) or by `setProcessSeed( s )` before the structures
are made: the instances made in the same order then have the same seeds,
and hence the same hashes and shapes, in every run. The benchmarks set it
to their option `-s` and write it to the standard error, and a structure
that is given its seed (as the tests do) does not depend on it at all. The
sketches that merge with one another keep instead the same hash in every
process (cf. [§7.3.6](07-dictionary.md#sec-7-3-6)).

```cpp
// declarations of <ADS/dictionary/RandomHashing.h>
[[nodiscard]] std::uint64_t processSeed( void );
void setProcessSeed( std::uint64_t s );
[[nodiscard]] std::uint64_t instanceSeed( void );
[[nodiscard]] std::uint64_t processHashSeed( void );
```

## 1.6 The model of computation {#sec-1-6}

We count the costs in the *word-RAM* with words of $w$ bits ([Hagerup
1998](Z-bibliography.md#ref-hagerup1998); [Morin 2013,
§1.4](Z-bibliography.md#ref-morin-cpp)). This is a random access machine
([Cook and Reckhow 1973](Z-bibliography.md#ref-cook1973)) whose memory is a
sequence of cells of one word each, any of which is read or written in
constant time. All the operations on words take constant time, i.e., the
arithmetic ($+$, $-$, $\cdot$, the division and the remainder), the
comparisons, the bitwise operations (and, or, exclusive or, negation) and the
shifts. We assume that a block of $k$ words is allocated (and initialized) in
$O( k )$ time, and that its address fits in one word. Our only assumption on
$w$ is $w \ge \log n$, where $n$ is the number of items of the structure at
hand, since otherwise a word could not even count the items. A model in which
$w$ grows with $n$ in this way is called *transdichotomous* ([Fredman and
Willard 1993](Z-bibliography.md#ref-fredman1993)). The space is counted in
words, and an item counts as one word. In ADS an item is of any type `T`, and
the costs count each copy, move or comparison of an item as one operation.
Thus, the cost of a structure of strings, say, is its count of operations
multiplied by the cost of one operation on two strings.

On the machines that the library targets $w = 64$, and the model usually fits
them rather well. There is one exception, which the library meets quite often:
the product of two words is a number of $2 w$ bits, which the processors give
in one instruction and C++20 does not (the integers of 128 bits are an
extension of GCC and Clang). In ADS, the headers `ADS/Portable.h` and
`ADS/Wide.h` hide the difference behind a few tools in the namespace
`ADS::detail`, out of the API reference. These are `wideProduct( a , b , hi )`,
the product of two words of 64 bits, whose low word it returns and whose high
word it writes in `hi`, `wideDivide( u1 , u0 , v , r )`, the quotient of a
number of two words by one word (and the remainder in `r`), `byteSwap( x )`,
the 8 bytes of a word in the reverse order, and the signed integer `Int128`.
With `ADS_WITH_HIGHWAY` the product is `hwy::Mul128()` of Highway, which is
the instruction of the processor where there is one (one `mul` on x86-64), and
otherwise (and in a constant expression) a computation on halves of 32 bits
(since 0.2.0; before, the product of Boost.Multiprecision with
`ADS_WITH_BOOST`, whose `multiply()` takes about 5 instructions more), which is
also `wideProductHalves( a , b )`, which returns both words; the division is
the division of two digits of 32 bits by one, twice ([Warren 2012, section
9-4](Z-bibliography.md#ref-warren2012)). The swap is the builtin of GCC and
Clang, else the `std::byteswap()` of C++23, else the intrinsic of MSVC, and
else three exchanges by masks (of the bytes, of the pairs of bytes and of the
halves of the word). One type of `Wide.h` is public, `Word128` (since 0.2.0),
the unsigned integer of two words with the order, the shifts by fewer than 128
bits, the masks, and the sums and the differences modulo $2^{128}$ (and
`bitWidth()`, the number of bits of its value). It is the item of the sequences
of Elias-Fano whose universe exceeds $2^{64}$
([§22.6](22-succinct.md#sec-22-6)). With $a = a_1 2^{32} + a_0$ and $b = b_1
2^{32} + b_0$, where $0 \le a_0 , a_1 , b_0 , b_1 < 2^{32}$, one has

$$
a b = a_1 b_1 2^{64} + ( a_0 b_1 + a_1 b_0 ) 2^{32} + a_0 b_0 , \tag{1.13}
$$

i.e., four products of 32 bits, each of which fits in a word
([Figure 1.6](01-introduction.md#fig-1-6) and
[Algorithm 1.4](01-introduction.md#alg-1-4)).

<span id="alg-1-4"></span>**Algorithm 1.4.** The product of two words by
the products of their halves (after [Knuth 1998, Algorithm
4.3.1M](Z-bibliography.md#ref-knuth1998v2)).

--8<-- "generated/Portable-wideProductHalves.pseudo.md"

![Figure 1.6. The product of two words on halves of 32 bits, as in (1.13): the four partial products at their shifts, the three halves summed into $\mathit{mid}$ in violet, and the two halves of $\mathit{mid}$ in orange: its low half, the bits 32 to 63 of the product, and its high half, the carry into the high word.](../figures/intro-product.svg){#fig-1-6}

<span id="lem-1-8"></span>**Lemma 1.8.** *The computation of
`wideProductHalves()` ([Algorithm 1.4](01-introduction.md#alg-1-4)) gives
the product $a b$ exactly, i.e., its low word and its high word, with no
overflow of an intermediate word.*

*Proof.* Each partial product $p_{ij} = a_i b_j$ is below $( 2^{32} - 1 )^2
< 2^{64}$; write $p_{ij} = h_{ij} 2^{32} + l_{ij}$ with $0 \le h_{ij} ,
l_{ij} < 2^{32}$. The middle sum $\mathit{mid} = h_{00} + l_{01} + l_{10}$
adds three numbers below $2^{32}$, and is thus below $3 \cdot 2^{32} <
2^{64}$; write it as $\mathit{mid} = m_1 2^{32} + m_0$, with $0 \le m_0 <
2^{32}$. Substituting in (1.13), one has
$$
a b = ( p_{11} + h_{01} + h_{10} + m_1 ) 2^{64} + m_0 2^{32} + l_{00} ,
$$
where $m_0 2^{32} + l_{00} < 2^{64}$; hence $m_0 2^{32} + l_{00}$, which
line 5 returns, is the low word of $a b$, and $p_{11} + h_{01} + h_{10} +
m_1$, which line 4 writes in $\mathit{hi}$, is $\lfloor a
b / 2^{64} \rfloor < 2^{64}$, the high word. Since its terms are not
negative, each partial sum of the high word is below $2^{64}$ as well, and
no intermediate word overflows. $\square$

The signed integer of 128 bits is a pair of words in two's complement. It
is built from any integer by extending its sign, and it has the sums, the
differences and the products of the integers modulo $2^{128}$ (exact when
the result fits), its equality and its
order (the high words compared as signed and then the low ones as unsigned),
and an explicit conversion to `long double`.

<span id="lem-1-9"></span>**Lemma 1.9.** *Let $a = a_h 2^{64} + a_l$ and
$b = b_h 2^{64} + b_l$, with $0 \le a_h , a_l , b_h , b_l < 2^{64}$, be
the two pairs of words of two values of `Int128`, which stand for $a$ and
$b$ minus $2^{128}$ when the bit 63 of the high word is set. The low word of
$a + b$ is $r_l = ( a_l + b_l ) \bmod 2^{64}$, and the carry into the high
word is 1 if and only if $r_l < a_l$; the low word of $a - b$ is $( a_l -
b_l ) \bmod 2^{64}$, with a borrow if and only if $a_l < b_l$; and
$a b \bmod 2^{128} = a_l b_l + ( ( a_l b_h + a_h b_l ) \bmod 2^{64} )
2^{64} \bmod 2^{128}$. Moreover, the order of the high words read as
signed words, and then of the low words read as unsigned ones, is the order
of the values.*

*Proof.* Since $0 \le a_l + b_l < 2^{65}$, the sum of the low words is
either below $2^{64}$, and then $r_l = a_l + b_l \ge a_l$, or at least
$2^{64}$, and then $r_l = a_l + b_l - 2^{64} < a_l$, since $b_l < 2^{64}$;
the carry is 1 exactly in the second case. In the same way, $a_l - b_l$ is
negative, and is then increased by $2^{64}$, exactly when $a_l < b_l$. As
for the product, $a b = a_l b_l + ( a_l b_h + a_h b_l ) 2^{64} + a_h b_h
2^{128}$, and modulo $2^{128}$ the last term vanishes, while of the middle
one only $( a_l b_h + a_h b_l ) \bmod 2^{64}$ counts; the low word and the
part of $a_l b_l$ beyond it are those of `wideProduct()`
([Lemma 1.8](01-introduction.md#lem-1-8) for its portable form). Finally,
the value of a pair is $\hat{a}_h 2^{64} + a_l$, with $\hat{a}_h$ the high
word read as a signed word, and $0 \le a_l < 2^{64}$. If $\hat{a}_h <
\hat{b}_h$, then the value of $a$ is at most $\hat{b}_h 2^{64} - 2^{64} +
a_l < \hat{b}_h 2^{64} \le$ the value of $b$; if the high words are equal,
the order is that of the low words. $\square$

The sums, the differences and the products are thus those of the integers
modulo $2^{128}$, exact when the result fits. The random
queue of chapter [4](04-queue.md#ch-4) uses `wideProduct()` (for its draw of
an index), and the integers of any length of chapter
[17](17-numeric.md#ch-17) use it, or `wideProductHalves()` under
`ADS_BIGINT_PORTABLE`, for their products of digits; the learned index of
chapter [6](06-search.md#ch-6) and the branch
and bound of chapter [20](20-complexity.md#ch-20) use `Int128`, and the sorts
of strings of chapter [12](12-sort.md#ch-12) and the search of several
patterns of chapter [15](15-string.md#ch-15) use `byteSwap()`.

The word-RAM ignores the memory hierarchy, which may make two equal
counts of operations differ by one order of magnitude in time (cf.
[§1.1](01-introduction.md#sec-1-1)).
Instead, the *external-memory model* of [Aggarwal and Vitter
1988](Z-bibliography.md#ref-aggarwal1988) counts the transfers of
blocks of $B$ words between a memory of $M$ words and a disk.
Furthermore, the *cache-oblivious* model ([Frigo et al.
2012](Z-bibliography.md#ref-frigo2012)) requires algorithms that are
efficient in that model without knowing $B$ and $M$. Chapter
[23](23-external.md#ch-23) uses both, and the engineered structures
of the other chapters cite them where their design follows them,
while the models of the parallel computations (work and span, the
shared memory and the passing of messages) are introduced in
chapters [24](24-concurrent.md#ch-24) to
[26](26-distributed.md#ch-26).

## 1.7 Correctness, time and space {#sec-1-7}

Three properties of a realization matter ([Morin 2013,
§1.5](Z-bibliography.md#ref-morin-cpp)): the first is *correctness*, i.e.,
that it realizes its interface, the second is the *time* of its operations,
and the third its *space*, both of which should be as small as possible. Of
course, the three may conflict, since a structure may be faster in more
space, or smaller and slower. Some structures (e.g., the filters of chapter
[10](10-set.md#ch-10)) even trade a controlled probability of a wrong answer
for space. Apart from those, we take correctness for granted in the analyses,
and the library checks it at run time by contracts.

### 1.7.1 Correctness and contracts {#sec-1-7-1}

A *contract* of an operation $\mathit{op}$ is a pair of a precondition $P$
and a postcondition $Q$, written $\{ P \}\ \mathit{op}\ \{ Q \}$ after [Hoare
1969](Z-bibliography.md#ref-hoare1969). Here the caller ensures $P$, and the
operation, under $P$, ensures $Q$. A structure also has an *invariant* $I$, a
property of its representation that each operation which changes the
structure may assume at its start and must restore at its end, i.e., $\{ P
\land I \}\ \mathit{op}\ \{ Q \land I \}$. In the *design by contract* of
[Meyer 1992](Z-bibliography.md#ref-meyer1992), a violated precondition is a
defect of the caller, and a violated postcondition or invariant a defect of
the operation. In ADS, the header `ADS/Contract.h` checks the contracts at
run time by four macros. They mirror the `pre`, `post` and `contract_assert`
of the contracts of C++26 ([Berne et al.
2025](Z-bibliography.md#ref-berne2025)), by which they can be replaced when
the compilers have them. Among them, `ADS_PRE( c )` states a precondition,
`ADS_POST( c )` a postcondition, `ADS_INVARIANT( c )` the invariant of a
structure, and `ADS_AUDIT( c )` a precondition or a postcondition that costs
more than the operation (e.g., that a vector is sorted, before a binary
search).

Checking a contract costs time, and the costs may differ by orders of
magnitude. For instance, $\mathrm{empty}()$ before a $\mathrm{pop}()$ costs
$O( 1 )$, the order of a heap after an insertion $\Theta( n )$, and the order
of a vector before a binary search $\Theta( n )$ against the $O( \log n )$ of
the search. The library therefore sorts its checks by their cost with respect
to the operation, and the macro `ADS_CONTRACTS` chooses which are evaluated
([Table 1.2](01-introduction.md#tab-1-2)).

<span id="tab-1-2"></span>**Table 1.2.** The contracts of `Contract.h` and
the level of `ADS_CONTRACTS` from which each is evaluated; the default level
is 1, and 0 when `NDEBUG` is defined (as for `assert`). The last row is the
check of an input from outside the program, which is not a contract and is
evaluated at every level.

| Macro | Contract | Its cost | Level |
|---|---|---|---|
| `ADS_PRE` | a precondition | at most that of the operation | 1 |
| `ADS_POST` | a postcondition | at most that of the operation | 2 |
| `ADS_INVARIANT` | the invariant of a structure | usually $\Theta( n )$ | 3 |
| `ADS_AUDIT` | a precondition or a postcondition | more than the operation | 3 |
| `ADS_REQUIRE_INPUT` | a condition on an input (since 0.2.0) | the header, and at most a comparison per symbol | 0 |

<span id="lem-1-10"></span>**Lemma 1.10.** *A check of cost $g( n )$ added to
an operation of cost $t( n )$ makes it cost $O( t( n ) + g( n ) )$, which is
$O( t( n ) )$ if and only if $g( n ) = O( t( n ) )$. Hence at the levels 1
and 2 the bounds of the operations hold as stated, while at the level 3 a
sequence of $k$ operations of $O( 1 )$ time that each check an invariant of
$\Theta( n )$ takes $\Theta( k n )$ time.*

*Proof.* The first claim follows from the definition (1.10), since $t( n ) +
g( n ) \le 2 \max\{ t( n ) , g( n ) \}$. The second rests on the rule of
[Table 1.2](01-introduction.md#tab-1-2), which the library follows and its
tests cannot prove, i.e., a condition checked by `ADS_PRE` or `ADS_POST`
costs at most as much as its operation. The third follows from the first, with
$t(
n ) = O( 1 )$ and $g( n ) = \Theta( n )$, summed over the $k$ operations.
$\square$

A limit of a width is not a contract either (since 0.2.0). Several
structures store their sizes in fewer bits than those of `std::size_t` (the
positions of a text in 32 bits, the vertices of a graph in an `int`, the
quotient and the fingerprint of a filter in the 64 bits of a hash), so that
an input beyond that width would wrap without notice, and no caller can be
asked to know each of these widths; the constructors thus check them at
every level, as `std::vector::reserve` checks `max_size()`, and throw
`std::length_error`, whose message names the structure and the limit. The
helpers of `Contract.h` are `ADS_REQUIRE_LIMIT( c , what )`,
`checkLimit( n , m , what )`, for a size $n$ at most $m$, and
`narrow< U >( n , what )`, the conversion of $n$ to the narrower integer
type `U` that throws instead of wrapping, and `checkSum( A , what )` (since
0.2.0), for the sum of the positive numbers of a range within their type,
which the algorithms of chapters 13 and 20 that add their profits, volumes
and lengths in a `long` call first, a `long` having 32 bits on the LLP64
systems (Windows); each is a comparison done once per build (once per
number for the sum, below the cost of the algorithm), so that the bounds of
[Lemma 1.10](01-introduction.md#lem-1-10) hold at the level 0 too. These
algorithms take their numbers as `long` and are not templated on their
integer type, which would change about 25 signatures and would leave the
callers that pass braced lists of numbers with a type that cannot be
deduced; hence, in 0.2.0, a sum that does not fit in a `long` is refused by
`checkSum()` and not computed in a wider type (e.g., `long long` or
`Int128`). The
tests meet the limits on a few items by lowering `detail::limitCap`, a cap
of the sizes that `checkLimit()` and `narrow()` also apply. A condition on
an argument of a single operation (an index, a probability, a number of
bits asked for) stays a precondition.

The level 3 is thus meant for the tests, which are all compiled at it (both
the CMake files and the makefile define `ADS_CONTRACTS=3` for them, unless
`ADS_TEST_CONTRACTS` (since 0.2.0) gives a lower level, at which the tests
still pass but leave out the checks of the contracts themselves), since a
linear algorithm may become quadratic there. Each macro expands to one check,
`ADS_CONTRACT_CHECK( level , kind , ... )`, which calls `detail::violated()`
when the condition is false (the condition being all the arguments of the
macro, so that one with a comma outside parentheses, such as
`std::is_same_v< A , B >`, needs no parentheses of its own, since 0.2.0)
([Algorithm 1.5](01-introduction.md#alg-1-5)). The function is a rare path
that is never inlined (`ADS_COLD_PATH`, since 0.2.0), not even into a caller
that the compiler flattens (`[[gnu::flatten]]`), so that a contract adds to
its site only the test and a call, not the building of the message and the
throw; the test `contract_flatten.flattened-caller` compiles such a caller.

<span id="alg-1-5"></span>**Algorithm 1.5.** The check of a contract, the
body of the macro `ADS_CONTRACT_CHECK`.

--8<-- "generated/Contract-check.pseudo.md"

The test of the level is an `if constexpr`. A condition is therefore compiled
at each level, and stays correct C++ (a change of the code that breaks it is
noticed at once), but it is evaluated only from its level up. Hence a
condition must have no side effects, since a program must behave in the same
way at all the levels. A violated contract throws `ADS::contract_violation`,
a `std::logic_error` whose message names the kind of contract, the condition,
the function and the place in the source; a test can thus check that a
precondition is enforced. Before it throws, ADS calls the handler that the
program may set by `set_contract_violation_handler( h )` (since 0.2.0,
which returns the previous handler, while `get_contract_violation_handler()`
reads the current one, `nullptr` for none),
which gets the kind, the condition, the function, the file and the line
(`contract_violation_info`) and may log them and return, throw an exception
of its own, or end the program; these are the semantics *enforce* of the
contracts of C++26, while the semantics *observe* (log and go on past the
violation) are not offered, a violated precondition leaving the operation
with no defined result; furthermore, `detail::violated()` never returns
(`[[noreturn]]`), so that after each check the compiler may take the
condition as true, and a handler that went on past the violation would make
that assumption false (we do not lift this limit in 0.2.0, since doing so
would take the assumption off every contract of the library). One handler
serves the whole program, also across
the modules with `ADS_SHARED_RUNTIME`
([§1.10.3](01-introduction.md#sec-1-10-3)).
A violation inside a `noexcept` function cannot throw out of it, and ends
the program by `std::terminate()`, as under the contracts of C++26; hence a
function of ADS whose precondition the caller can violate is `noexcept` only
where it mirrors one of the standard library that is (the operations of the
hazard pointers of chapter 25) or where the precondition cannot be violated
(e.g., `ObjectPool::adopt()`, whose allocators must be equal, is `noexcept`
only for the allocators that are all equal), and its documentation says so.
Two helpers of the namespace `ADS::detail` serve
the conditions, and a third the comparisons of sums. The first,
`equal( a , b )`, is `a == b` when the items have
an equality, and true otherwise, two items unequal to themselves (as two NaN)
counting as equal, so that a postcondition on a stored NaN holds. The second,
`snapshot( x )`, is a copy of `x`, wrapped in a `std::optional`, made only at
the level 3 (below it, `std::nullopt`), for the audits that compare a
structure with its state before the operation.

The algorithms templated on their values (the dynamic programs and the
segments of chapter 13, the products of chapter 17, the schedules and the
local searches of chapter 20) follow one rule on floating
point values (since 0.2.0): they are exact on the integers and on the exact
types (`Rational`), and on `float` and `double` their contracts hold within
the rounding of the sums that they compare, since a postcondition or an
audit that recomputes a value in another order (the profit of the objects
read back against the value of the table, a product of Karatsuba against
the naive one) may differ from it by a few ulps on a correct result. The
third helper, `detail::sameValue( a , b , n , s )`, is that comparison:
`equal( a , b )` on the exact types, and
$| a - b | \le 4 n \varepsilon s$ on the floating point ones, for a sum of
$n$ terms whose absolute values sum to $s$, which bounds the rounding of
any order of the sum ([Higham 2002](Z-bibliography.md#ref-higham2002),
section 4.2), two NaN agreeing. An algorithm that indexes a table by a
value (the capacities and the volumes of the knapsacks, the coins) takes
integers only, as a constraint of its template, so that a volume of 0.5,
which the table would truncate to 0, is refused at compile time; one whose
guarantee needs an exact arithmetic (the test of Freivalds) refuses the
floating point and the unsigned types in the same way; and the shortest
paths on floating weights have no tolerance, so that a cycle of weight 0
in exact arithmetic may be found negative or not by the order of its sums.
The test `contract_optimization.exact-against-double` runs the dynamic
programs on the same random instances with `Rational` and with `double`, at
the level 3, and checks that no contract fails on `double` and that the two
optima agree.

A third class of checks is not a contract (since 0.2.0). A decoder, or a
reader of a format of text, takes bytes or lines that come from outside the
program (a file, a socket, the buffer of another process), which the caller
cannot tell from a right input without decoding them; a malformed input is
then not a defect of the caller but a value that the operation must reject,
as the safe decoder of LZ4 and the readers of the headers of Zstandard
([Collet and Kucherawy 2021](Z-bibliography.md#ref-collet2021)) do in their
release builds. The macro `ADS_REQUIRE_INPUT( c , what )` of `Contract.h`
tests such a condition at every level, `NDEBUG` included, and throws
`ADS::malformed_input`, whose message names the part of the input tested;
it derives from `contract_violation`, so that a program that caught the
preconditions that these checks were before 0.2.0 still catches them. The
class of a check follows from the source of the value it tests: a condition
on a value that the caller computes or chooses (an index, a parameter of a
constructor, the length of the output it asks for, the room of a buffer it
passes, the model of an arithmetic code) stays a precondition, while one on
the bytes of a code, the lines of a text or the items of a sequence whose
universe derives from them is a check of the input. The files of the
structures, read by `restore()` and `restoreMapped()`, reject a malformed
payload by `PersistError` ([section 23.7](23-external.md#sec-23-7)) for the
same reason. Lemma 1.10 does not bound these checks, since they are
evaluated at every level; their cost is that of reading the header of the
code, plus at most one comparison per symbol where a symbol of the code
indexes a table or a buffer (an exception of a patched block, a code of
FSST, the length and the distance of a phrase), which the decoder reads
anyway, so that the bounds of the decoders hold as stated at the level 0
too. The decoders of chapters 21 and 22 say which of their conditions are
checks of the input.
An argument of a mutator may be an item of the structure itself, as `std`
allows for its containers (`v.push_back( v[ 0 ] )`, `s.erase( *s.begin() )`),
and the rule of ADS for such *aliasing arguments* (since 0.2.0) is that a
mutator reads an argument taken by reference only before the first step that
can reallocate, destroy, move or overwrite an item, or else reads a copy of
it taken before that step. The copy is made where the step is: before the
growth of a vector (the entry of `IndexedDaryHeap::push()`), before the rare
split, borrow or merge of a node (`BTree`), or before a sorted run of a heap is
undone (`MinMaxHeap::push()`), so that the common path copies nothing. The
postconditions and the invariants that read the argument after the change
read it through a helper of the same namespace, `detail::Kept`, built at the
start of the operation, `const detail::Kept k0( k )`, and read as `*k0`. It
holds a copy of the argument from the level 2, where those checks are
evaluated, and the argument itself below it, where it costs nothing. The
program `aliasing` calls the mutators of the dictionaries (by `findKey()`),
of the sets (by `find()`), of the containers with iterators (by their first
item) and of the heaps (by `min()`, `max()` and `key()`) with an item of the
structure, and `FlatHashTable::remove( k )` with k in the value of the pair
removed (a `Bag` keeps its items in the values of a `FlatHashTable`), under
the sanitizer of addresses.

The level changes no layout, no base and no virtual function of a class, only
the checks that its inline code makes (a member kept for the audits, e.g., the
counts of the static observers or the text of `RIndex`, is there at every
level, and filled only at the level 3). The units of a program may therefore
have different levels, e.g., a library built with `NDEBUG` and a module of it
built without, sharing a `ThreadPool` and its containers. As with the modes of
hardening of libc++, each inline function whose body checks a contract carries
the level in the name that the linker sees (`ADS_LEVEL_TAG`, the `abi_tag` of
GCC and Clang, since 0.2.0), so that each unit keeps its own checks; a script
of the CI, `cmake/ads_level_tag.py`, checks that every such function carries
it. With MSVC, which has no such attribute, a call makes the checks of the
level of one of the units, the one whose copy the linker kept. The witness of
the runs of the executors takes the level as an argument of its template
([§25.5](25-parallel.md#sec-25-5)), so that a run is checked at the level of
the unit that made it on every compiler. The test `contract-units` (since
0.2.0) links a unit at the level 0 with one at the level 3 and checks both.

### 1.7.2 Running times {#sec-1-7-2}

We meet three kinds of bounds on the running time ([Morin 2013,
§1.5](Z-bibliography.md#ref-morin-cpp)). A *worst-case* bound $f( n )$ holds
for each single operation, which never takes longer. An *amortized* bound
$f( n )$ holds on average over each sequence of operations: any sequence of
$m$ operations that starts from an empty structure takes at most $m f( n )$
time, although some of its operations may take longer ([Tarjan
1985](Z-bibliography.md#ref-tarjan1985)). An *expected* bound $f( n )$
bounds the expected value of the running time, which is a random variable
over the choices of the structure (cf. [§1.5.4](01-introduction.md#sec-1-5-4)).
These kinds may combine; for instance, the insertion into a hash table that is
rebuilt when it grows takes $O( 1 )$ expected amortized time (chapter
[7](07-dictionary.md#ch-7), and the `Bag` of [Lemma
1.4](01-introduction.md#lem-1-4)).

We usually prove an amortized bound by a *potential*, i.e., a function $\Phi
\ge 0$ of the state of the structure, equal to $0$ on the empty one, and
then the $i$-th operation, of actual cost $c_i$, has the *amortized cost*
$c_i + \Phi_i - \Phi_{i-1}$, where $\Phi_{i-1}$ and $\Phi_i$ are the
potentials before and after it. Consider, for instance, a vector that
starts empty with capacity $c = 0$, and doubles its capacity when it is
full (from 0 to 1 at the first insertion), with the potential $\Phi = 2
n - c$ when it holds $n$ items.

<span id="lem-1-11"></span>**Lemma 1.11.** *If each operation of every
sequence that starts from the empty structure has amortized cost at most
$f( n )$, then any $m$ such operations cost at most $m f( n )$ in all. On
the vector that doubles, every sequence of $m$ insertions costs at most
$3 m$, counting one per item written or moved, and $n \le c \le 2 n$ after
the first insertion.*

*Proof.* Summing the amortized costs, the differences of $\Phi$
telescope, and $\sum_i c_i \le m f( n ) - \Phi_m + \Phi_0 \le m f( n )$,
since $\Phi_m \ge 0 = \Phi_0$. On the vector, $n \le c \le 2 n$ holds
after the first insertion, which leaves $n = c = 1$, and it is kept by
each insertion: one that finds $n < c$ makes $n + 1 \le c$, and one that
finds $n = c$ doubles $c$ to $2 n < 2 ( n + 1 )$; hence $\Phi \ge 0$. An
insertion that finds $n < c$ costs 1 and raises $\Phi$ by 2, i.e., it has
amortized cost 3. One that finds $n = c \ge 1$ moves the $n$ items and
writes one, at the cost $n + 1$, while $\Phi$ goes from $2 n - n = n$ to
$2 ( n + 1 ) - 2 n = 2$, i.e., the amortized cost is $n + 1 + 2 - n = 3$;
the first insertion costs 1 and leaves $\Phi = 1$. The first part, with
$f( n ) = 3$, gives the bound. $\square$

The growth of `std::vector` by any constant factor $\gamma > 1$ behaves in
the same way (cf. [Lemma 3.3](03-stack.md#lem-3-3)). A worst-case bound is
the strongest of the three, and the other two are accepted since they often
(but not always) give "simpler" structures, or a lower cost on average, or
both. An amortized bound suits a program that needs a bound on the total
time of its operations, not one with a deadline on each response. An
expected bound, on the other hand, may be exceeded by an "unlucky" run, with
a probability that the analysis bounds.

### 1.7.3 Space {#sec-1-7-3}

We count the space of a structure in words. It comprises the space of its
items and that of the data it adds (pointers, indices, capacities, the free
places of a vector), and the latter is its *overhead*. Typically, a list
with pointers takes one or two words per item besides the items, and a
vector that doubles its capacity up to twice the words of its items
(cf. [Lemma 1.11](01-introduction.md#lem-1-11)). In chapter
[2](02-sequence.md#ch-2) the
rootish and tiered arrays bring the "wasted" free places down to $O(
\sqrt{n} )$, and the blocked lists bring the overhead down to $O( b + n / b
)$, with blocks of $b$ items. On the other hand, the succinct structures of
chapter [22](22-succinct.md#ch-22) count the space in bits, against the
information-theoretic minimum $Z$ of the objects they represent, and take
$Z + o( Z )$ bits, while answering their queries in constant or almost
constant time.

## 1.8 Iterators and the standard interface {#sec-1-8}

Beside the operations of their interfaces, the containers of ADS have the
interface of the standard library, i.e., `begin()` and `end()` of the
same type, the usual member types, and iterators of the strongest
category that the representation allows. An *iterator* is a position in a
container that can be read and moved. The standard library sorts the
iterators into *categories* by the moves they allow in constant time
([Stroustrup 2013, ch. 33](Z-bibliography.md#ref-stroustrup2013)): a
forward iterator moves on, a bidirectional one also back, and a
random-access one by any number of places, while a contiguous one reads
items that lie one after the other in memory. An algorithm states the
category it needs (`std::sort()` a random-access iterator,
`std::reverse()` a bidirectional one). In ADS, the iterators of
`ADS/Iterators.h` give the containers of the library the category of
their representation. Hence the range-for, the algorithms of `std` and of
`std::ranges`, and those of Boost visit them as they visit the containers
of the standard library ([Table 1.3](01-introduction.md#tab-1-3)); the
tests `interop.*` check the category of each container at compile time
and run those algorithms on it.

<span id="tab-1-3"></span>**Table 1.3.** The iterators of `Iterators.h`,
what they walk, their categories and the cost of a step; $m$ is the number
of places of a table, $n$ the number of its occupied places and $h$ the
height of a tree.

| Iterator | Walks | Category | Cost of a step |
|---|---|---|---|
| `LinkedIterator` | cells linked by pointers | forward | $O( 1 )$ |
| `IndexIterator` | cells of a vector linked by indices | forward | $O( 1 )$ |
| `CircularIterator` | a circular vector | random access | $O( 1 )$ |
| `RankIterator` | a container read by rank, `c[ i ]` | random access | that of `c[ i ]` |
| `IndirectIterator` | a vector of pointers, read through them | random access | $O( 1 )$ |
| `SlotIterator` | the occupied places of a table | bidirectional | $O( m / n )$ amortized over a whole visit |
| `KeyIterator` | the keys of the pairs that another iterator reads | that of the other, up to bidirectional | that of the other |
| `PathIterator` | a binary tree in symmetric order, by the path from the root | bidirectional | $O( 1 )$ amortized over a whole visit, $O( h )$ at most (prefix steps; a copy costs $O( h )$) |
| `WalkIterator` | the nodes of a tree, by a policy | forward | that of the policy |

`LinkedIterator` walks cells linked by a pointer, its template parameters
naming the members of the link and of the item, with nil as the end. It is
the iterator of the singly linked lists, queues and stacks. In turn,
`IndexIterator` walks cells of a vector linked by an index (an `int`), with
$-1$ as the end, any two ends being equal; it is the iterator of the
structures whose cells are a vector with a free list (e.g., the stacks of
`MultiStack`, [§3.4](03-stack.md#sec-3-4)). `CircularIterator` reads a
circular vector of capacity $c$ whose first item is at the place
$\mathit{head}$, where the item of index $i$, counted from the head, is at
the place

$$
( \mathit{head} + i ) \bmod c , \quad 0 \le i < n \le c . \tag{1.14}
$$

It keeps $i$ instead of the place, and its moves, its differences
and its comparisons are thus those of the integers, and the order of
the items is that of the queue instead of that of the places
([Figure 1.7](01-introduction.md#fig-1-7)). `RankIterator` is a rank
with a pointer to its container, which computes the place of a rank,
as the rootish, dual and cubish arrays of chapter
[2](02-sequence.md#ch-2) do. `IndirectIterator` reads through a
random-access iterator on pointers, smart or not, as the heaps of
handles of chapter [9](09-priority.md#ch-9) need, and `KeyIterator`
reads the member `first` of what a forward iterator reads, i.e., the
keys of a dictionary as the items of a set, with the category of
that iterator up to bidirectional; the key is read by reference, or by
value when that iterator reads a temporary that holds it, to which a
reference would dangle (since 0.2.0). Each iterator also gives what it
keeps, i.e., `cell()` for `LinkedIterator`, `cells()` and `index()`
for `IndexIterator`, `base()`, `head()`, `capacity()` and `index()`
for `CircularIterator`, `owner()` and `rank()` for `RankIterator`,
`base()` for `IndirectIterator` and `place()` for `SlotIterator`.

![Figure 1.7. A circular vector of capacity $c = 8$ whose head is at the place 5, with the index $i$ of each item from the head; `*it`, with `it` on $i = 2$, reads the place 7, and `it[2]` the place $( 5 + 4 ) \bmod 8 = 1$ (both in violet).](../figures/intro-circular.svg){#fig-1-7}

`SlotIterator` walks the places $0 , \ldots , m - 1$ of a table, skipping
those that a policy declares empty (or deleted, for the open addressing with
lazy deletion), and reads each place through the policy. Since the static
functions `size()`, `occupied()` and `read()` of the policy take the owner
and the place, a policy nested in its owner can read its private fields
([Algorithm 1.6](01-introduction.md#alg-1-6)).

<span id="alg-1-6"></span>**Algorithm 1.6.** The steps of `SlotIterator`,
$i$ the place and $m$ the size of the table.

--8<-- "generated/Iterators-SlotIterator-next.pseudo.md"

--8<-- "generated/Iterators-SlotIterator-prev.pseudo.md"

<span id="lem-1-12"></span>**Lemma 1.12.** *On a table of $m$ places, $n
\ge 1$ of them occupied, a whole visit by `SlotIterator`, from the place 0
to the end, tests each place once, and takes $\Theta( m )$ time, i.e.,
$O( m / n )$ amortized time per item; a single step tests at most $m$
places.*

*Proof.* The constructor and each `next()` ([Algorithm
1.6](01-introduction.md#alg-1-6)) only increase $i$, by one at each test
of a place that is not occupied and by one at each step, and the visit
stops at $i = m$; hence each of the places $0 , \ldots , m - 1$ is tested
once, and the $n$ steps read $n$ items. A single step tests the places
between two consecutive occupied ones, at most $m$. $\square$

The bound is $O( 1 )$ per item when the load $n / m$ is bounded from below
by a constant, as in the hash tables that halve their table when they get
"too empty"; a single step, however, may test $\Theta( m )$ places, and
`prev()`, which tests the places backward, behaves in the same way.

`PathIterator` visits a binary tree in symmetric order keeping the
path $\pi$ from the root to the current node, the end being the
empty path. It therefore needs no link to the parent in the nodes,
and it goes both ways (a step back from the end reaching the last
node), and a policy gives the root, the children (nil for none) and
the reading of a node ([Algorithm 1.7](01-introduction.md#alg-1-7)
and [Figure 1.8](01-introduction.md#fig-1-8)).

<span id="alg-1-7"></span>**Algorithm 1.7.** The steps of `PathIterator`,
$\pi$ the path from the root to the current node.

--8<-- "generated/Iterators-PathIterator-next.pseudo.md"

--8<-- "generated/Iterators-PathIterator-prev.pseudo.md"

In the code, we write the two steps once, with the side as a parameter,
since `prev()` is `next()` with the two children exchanged.

![Figure 1.8. A `PathIterator` on a binary search tree of seven nodes: on the node 3, with the path $\pi$ from the root in violet; after one step, which pops 3 and 2 and stops on 4, the node from whose left subtree it came; after another, which pushes the right child 6 of 4 and the leftmost node 5 below it.](../figures/intro-path.svg){#fig-1-8}

<span id="lem-1-13"></span>**Lemma 1.13.** *The next node in symmetric order
is the leftmost node of the right subtree of the current node $x$ if $x$
has a right child, and otherwise the lowest ancestor of $x$ whose left
subtree contains $x$. A whole visit of a tree of $n$ nodes by `PathIterator`
costs $\Theta( n )$, i.e., $O( 1 )$ amortized per step, when the steps are
the prefix ones `++it` and `--it` (a postfix step, as any copy of the
iterator, also copies the path, in $O( h )$ time). A single step makes
at most $h + 1$ pushes or pops, and the path takes $O( h )$ space.*

*Proof.* In symmetric order the nodes of each subtree are consecutive, those
of the left subtree of a node $z$ before $z$ and those of its right subtree
after it. If $x$ has a right child, the nodes that follow $x$ within its
subtree are those of its right subtree, the leftmost first. Otherwise $x$ is
the last node of its own subtree. It stays the last node of the subtree
of each ancestor reached going up from a right child; the first ancestor $y$
reached from a left child has $x$ as the last node of its left subtree, and
hence follows $x$ (if there is no such ancestor, $x$ is the last node of the
tree). The code of `step()` does exactly this. It descends from the right
child pushing the left path (lines 4 and 5 of `next()`), or it pops $\pi$ as
long as the node popped is the right child of the new last node of $\pi$
(lines 7 to 9), leaving $y$ last, or $\pi$ empty at the end. Hence $\pi$ is
always the path from the root to the current node. In a whole visit, from
the first node to the end, each node is pushed once, when the visit first
reaches it going down from its parent (or as the root), and popped once,
when the visit leaves its subtree, and the visit therefore makes $n$ pushes
and $n$ pops. A single step pushes or pops nodes of one path from the root,
at most $h + 1$ of them, and $\pi$ never holds more. $\square$

The amortized bound holds for a whole visit (or for a visit of $s$
consecutive steps, at $O( s + h )$), not for any sequence of steps, since a
sequence that goes forward and back across the root of a tall subtree pays
$\Theta( h )$ at each step. We note that the path takes $O( h )$ space,
against the $\Theta( n )$ space of the links to the parents that an iterator
without a path needs, and on a balanced tree $h = O( \log n )$. Finally,
`WalkIterator` follows the nodes of a tree (pointers or indices) by a policy,
whose `next( o , n , root )`, with `o` a pointer to the owner (nil if the
nodes need none), gives the node after $n$ in a walk below $\mathit{root}$,
or the end `none`. Such policies give the children of a node, and the
preorder and the symmetric order by the links to the parents, with no stack.

`LinkedIterator`, `IndexIterator`, `CircularIterator` and `RankIterator`
have a constant and a mutable form, by the parameter `Const`, and the
mutable one converts to the constant one. `IndirectIterator`,
`SlotIterator`, `KeyIterator` and `PathIterator` read constant items, while
`WalkIterator` gives the nodes by value. Containers that keep an invariant
on their items (a heap, an ordered set, a dictionary) expose only the
constant form, since the operations of their interfaces are then the only
"safe" way to change them, and an iterator stays valid as long as the cells
(or the vector) it refers to do. In some containers the item read is built
on the fly (a pair of references, a key rebuilt along a trie, the number of
a node). Such an iterator models the concepts of C++20, but it declares
the category of an input iterator to the older algorithms, as the views of
the standard library do; with it, one should use `std::ranges::prev` and
the algorithms of `std::ranges`. Also, the iterators are adaptors with no
contracts, and the containers check theirs.

The pair that the iterators of a dictionary read is a `PairRef< A , B >`,
two references into the dictionary (or a key rebuilt and a reference),
while the `value_type` of the iterator and of the dictionary is the pair
of the copies, `std::pair< K , V >`, as in the containers of the standard
library, which also give `key_type` and `mapped_type`. A vector of
`std::ranges::range_value_t` of a dictionary, or the one that
`std::ranges::to< std::vector >()` builds from it, thus holds copies, which
neither a rebuilding nor the destruction of the dictionary invalidates
(with a pair of references as its value type, it would hold references
into the dictionary, left dangling by either). Where C++23 declares the
common reference of a pair of references and of a pair of values,
`PairRef` is the `std::pair` itself; otherwise it is a class derived from
the pair that declares that common reference, so that the iterators model
the concepts of C++20, and it is tuple-like as the pair, for the
structured bindings, `std::views::keys` (of C++20) and `std::format`.

### 1.8.1 Boost and the standard library {#sec-1-8-1}

We now describe the headers of `ADS/interop/`. By them, a program written
on Boost or on the standard library runs the algorithms of that library on
the structures of ADS, and those of ADS on the structures of that library,
usually by changing one type. The headers of `ADS/interop/boost/` are
compiled only with `ADS_WITH_BOOST` (the component `Boost` of
`find_package(ADS)`), and no other header of the library includes them.
There is one header per library of Boost, since some of these may not share
a translation unit; for instance, `boost/range/algorithm.hpp` declares a
function `boost::sort`, which clashes with the namespace that
`boost/sort/sort.hpp` opens under the same name.

`Graph.h` specializes `boost::graph_traits` and `boost::property_map` for
`StaticGraph` and `ArrayGraph`, which then model the incidence, adjacency,
vertex-list and edge-list graphs of Boost.Graph with no copy. An edge is
the pair of its tail and of its place in the compressed rows, which is also
its `edge_index` (stable, since the graph is static); a scan of the
out-arcs is the scan of a row, and a weight is read where it lies. Hence
the visits, the algorithms of Dijkstra and of Bellman and Ford, the strong
components, the topological order and the three maximum flows of
Boost.Graph run on these graphs. (The flows of Boykov and Kolmogorov and
the push-relabel one need a separate reverse for each arc.) The tests
`engineered_interop.bgl-row-graphs` and
`.bgl-max-flows` compare their results with those on
`compressed_sparse_row_graph` and with the algorithms of ADS. Also,
`ListGraph` and `ObservedGraph` on it are mutable graphs of Boost.Graph,
whose edge is the pair ( tail , head ) and whose weight is looked up in
$O( \deg u )$ time. Their `add_edge()`, `remove_edge()`, `add_vertex()`,
`clear_vertex()` and `remove_vertex()` are the operations of the graph;
hence, a program of Boost.Graph that edits an `ObservedGraph` sends the
events of [§1.13](01-introduction.md#sec-1-13) to its observers (e.g., to a
reoptimizing observer of the shortest paths, as in
`engineered_interop.bgl-list-graphs`).

Two choices of the adapter come from the graphs of ADS. First, the
orientation of an ADS graph is a flag at run time, and therefore each graph
is seen as oriented: an unoriented graph has both arcs of each edge, which
the oriented algorithms read correctly, while the algorithms that require
`undirected_tag` do not take it. Second, the names of the nodes are stable,
and a removed vertex leaves the other vertices with their names (unlike a
`boost::adjacency_list` on `vecS`); `num_vertices()` is then `bound()`,
which gives the maps of Boost indexed by `vertex_index` a place for each
name. The free functions are in the namespace `ADS`, where
argument-dependent lookup finds them whatever the order of the includes.
Note that `edges( g )` of the two graphs in compressed rows is then that of
Boost.Graph, which is more specialized than the function of
[§14.9](14-graph.md#sec-14-9) (written `ADS::edges< G >( g )` in this
case).

The other direction is `FromBGL< BG , WeightMap >` of `FromBGL.h`, a view
of a graph of Boost.Graph with a vertex index as a `Graph` of ADS, the
weights read from a property map. The test
`engineered_interop.bgl-from-bgl` runs the shortest paths and the strong
components of ADS on it. On
a `boost::adjacency_list` on `vecS` the view is also a dynamic graph, and
an `ObservedGraph` on it changes the graph of Boost while it sends its
events; a deleted node keeps its vertex, isolated, since `remove_vertex()`
on `vecS` would rename the vertices after it. On a multigraph the view
declares `parallel_arcs`, and `deleteEdge()` removes the edge that `edge()`
finds, whose weight the wrapper tells (since 0.2.0; before, all the
parallel edges, of which one was told; test
`engineered_interop.bgl-parallel`). In `Dijkstra.h`,
`UpdatableQueue` makes any queue of the frontier of the shortest paths
([§14.8](14-graph.md#sec-14-8)) the buffer of
`boost::breadth_first_visit()`. Since `boost::dijkstra_shortest_paths()`
does not let the caller replace its 4-ary heap, `dijkstraShortestPaths()`
is the algorithm of Dijkstra of Boost.Graph on such a buffer, i.e., the
visit with a visitor that relaxes the arcs. `Heap.h` makes the mutable
heaps of Boost.Heap queues that lower their keys natively, by the free
`queue_decrease()` of [§1.14](01-introduction.md#sec-1-14). This function
calls `increase()`: a heap of Boost has on top the largest item in the
order of its comparator, and with `std::greater` the fall of a distance
moves the item toward the top. Finally, `Iterator.h` gives Boost the
traversal of the iterators of ADS that build their item (that of their
concept of C++20, instead of the single pass of their legacy category),
and Boost.Range then takes the dictionaries and the search trees. It does
so only for the types of the namespace `ADS`, and it must be included
before the headers of Boost that read the traversal.

With the standard library, `TieredVector`, `RootishArrayStack`, `Treque`,
`CubishArrayStack` and `DualArrayDeque` have the members by iterator of a
sequence container (`insert( p , x )`, `emplace( p , ... )`, `erase( p )`
and `erase( first , last )`), each one operation by rank at the rank of the
iterator. Hence `std::flat_set` and `std::flat_map` of C++23 keep their
keys in them. `StdSequence< S >` of `interop/std/FlatMap.h` adds the same
members to another sequence that inserts by rank, such as
`ContiguousDeque`, whose iterators are pointers (with them, a member
`insert( 0 , x )` would be ambiguous between a rank and a null pointer). On
`TieredVector`, `TieredFlatMap` keeps the binary search of a flat map and
inserts in $O( \sqrt{n} )$ amortized time instead of the $O( n )$ of a
`std::vector`. Furthermore, `PmrResource` of `interop/std/Pmr.h` makes a
`PoolResource` ([chapter 5](05-memory.md#ch-5)) a
`std::pmr::memory_resource`, at the price of one virtual call per
allocation, and the sorts of [chapter 12](12-sort.md#ch-12) take any sized
random-access range beside `std::vector`, in place when the range is
contiguous (and, for the sorts of the book, also when it is not). With
`ADS_WITH_GMP`,
`BigInteger::fromGmp()`, `toGmp()` and the constructors from `mpz_class`
and `mpq_class` (and the same members of `Rational`) pass the numbers to
and from GMP without a string. The tests are `engineered_interop.*`; with
`ADS_WITH_BOOST` off, they check only the part of the standard library.
[Appendix C](C-libraries.md#app-C) shows these adapters at work, with those
of abLEMON and of the runtimes of a program, by examples.

## 1.9 The two levels of the library {#sec-1-9}

The library has two levels, written to be read and used side by side. At
the *textbook* level, ADS realizes each structure in the form of a
textbook. Our main one is [Montresor
2025](Z-bibliography.md#ref-montresor2025), whose exercises are tests of
the library, followed by [Morin 2013](Z-bibliography.md#ref-morin-cpp),
[Knuth 1997](Z-bibliography.md#ref-knuth1997), [Sedgewick
1998](Z-bibliography.md#ref-sedgewick1998) and [Cormen et al.
2022](Z-bibliography.md#ref-cormen2022) for what that book does not cover.
At this level the names of the operations, the pseudocode in the comments
and the code follow the text line by line, and the contracts state its
preconditions. Its code is written to be portable and readable rather than
"tuned". At the *engineered* level, ADS realizes the variants of the
literature on algorithm engineering ([Ferragina
2023](Z-bibliography.md#ref-ferragina2023); [Sanders et al.
2019](Z-bibliography.md#ref-sanders2019)). These keep the interface of a
textbook structure and change its representation to use the caches, the
instructions on several items at once and the cores of a machine. For
instance, the hash table with open addressing of [Montresor 2025,
§7.2.2](Z-bibliography.md#ref-montresor2025) is `OpenHashTable`. Its
engineered counterpart is `FlatHashTable`, after the tables of Boost, with
groups of 15 places and a byte of fingerprint per place, compared all at
once. Similarly, the quicksort of the book stands beside `ADS::sort`, which
is compared with the sorts of the standard library and of Boost. Each
engineered structure cites the work it follows, and the benchmarks of
`bench/` compare it with the best implementations available ([appendix
B](B-benchmarks.md#app-B)). Each chapter describes both levels, and states
what the second changes and why it is (usually) faster.

Also, the code follows a few conventions. We write each realization as one
header, included by its path (e.g., `#include "ADS/stack/ArrayStack.h"`), which
declares its classes and
functions with their contracts. At its end the header includes the
definitions of its templates, in the folder `impl/` next to it (e.g.,
`ADS/stack/impl/ArrayStack.tpp`). All the names are in the namespace `ADS`,
and the details of the implementation in `ADS::detail`, out of the API
reference. Each operation states its cost in its comment, and the operations
of the textbooks also give there their pseudocode, in the conventions of the
front matter of this manual, from which the manual extracts it. Members of
the classes are named `f_` followed by the name of the text, a `return( x );`
has its parentheses, and the code is formatted by the rules of the repository
`code-style`. In the code and in the text we always denote by $n$ the number
of items of the structure at hand.

We test the library with GCC and Clang on Linux, macOS and Windows, and with
MSVC on Windows (that of Visual Studio 2026 and, since 0.2.0, that of Visual
Studio 2022). Besides `ADS/Portable.h`, the few dependencies on the
platform are optional backends, each used only when it is found, i.e., GMP
for the integers of any length, a CBLAS for the products of matrices, the
headers of Boost for the four structures that delegate to it where it is
found (`PointerTable`, `FlatHashTable`, `SmallVector` and the generators
xoshiro256, [§7.6](07-dictionary.md#sec-7-6)) and for the product of two
words and the compare-and-swap of 16 bytes, hwloc for the placement of the
threads on the processors, OpenMP, oneTBB and FastFlow for the parallel
executors, the runtimes that a program
may already have (the parallel algorithms of the standard library, stdexec,
Taskflow, Kokkos and Boost.MPI) for the executors on them
([§25.4](25-parallel.md#sec-25-4)), and MPI for the distributed ones. The
library is also available as a module of C++20, `ads`, which exports all
the names that the headers declare in the namespace `ADS`, and as one
module for each of the sets that we describe next.

The flags of the compiler change some of the inline code of the library, and
in two classes the layout, through four options: the matching of the control
bytes of the hash tables (`ADS_FLAT_SIMD`), the set of vector instructions at
which Google Highway compiles the kernels inlined in the searches, the
compare-and-swap of 16 bytes of `ConcurrentFlatTable` (`ADS_FLAT_CAS16`, that
of Boost.Atomic, free of locks on x86-64 under `-mcx16` and
`-march=x86-64-v2`), and the pairs of `boost::unordered_flat_map` in
`FlatHashTable` (`ADS_FLATHASH_BOOST`). A program often compiles a hot file
with `-march=x86-64-v3` and the rest with the default, and the linker merges
the inline code of the two translation units without a word; if a class had
two layouts in them, an object of one unit could run the code of the other on
the wrong layout. For this reason (since 0.2.0) a class keeps one layout and
one name whatever the first two options, and takes the other two into its name
where they change its layout: `ConcurrentFlatTable` is declared in the inline
namespace `cfg_flat_cas16`$c$ of `ADS` ($c$ the value of `ADS_FLAT_CAS16`),
and `ADS_FLATHASH_BOOST` makes the default policy of `FlatHashTable` the
places of Boost (`BoostPlaces`), a distinct argument of the template, as the
following lemma states.

<span id="lem-1-14"></span>**Lemma 1.14.** *Let two translation units of a
program include the headers of ADS with values of `ADS_FLAT_SIMD`, of the set
of vector instructions of `ADS/SimdInline.h`, of `ADS_FLAT_CAS16` and of
`ADS_FLATHASH_BOOST` that may differ. Then (i) `FlatHashTable` on the places
of ADS, `DenseHashMap` and `FastHash` are the same class in the two units,
with the same layout, and each of their operations gives the same result
whichever unit's copy the linker keeps; (ii) `ConcurrentFlatTable` is the same
class exactly when the two values of `ADS_FLAT_CAS16` are equal, and
`FlatHashTable< K , V >` exactly when the two values of `ADS_FLATHASH_BOOST`
are; otherwise they are distinct types with distinct names for the linker,
while in each unit they are found by their names in `ADS`. Hence a function
defined in one unit on a class of (ii), called from the other unit on the
class of its own configuration, fails to link instead of running on the wrong
layout.*

*Proof.* (i) The members of the three classes do not depend on the two
options: a group of `FlatHashTable` is 16 control bytes, the places of a group
are the bits of a mask of 32 bits, the bit $j$ for the place $j$, and the
broadword matching declared in every unit; the two matchings give the same
mask, the bit $j$ set exactly when the control byte $j$ is equal to the
fingerprint, by the comparison of 16 bytes of Highway on one side and by the
carry of `zeros()` (which sets the bit 7 of a byte exactly when the byte is
0) on the other, and the stripes of `FastHash` give the same hash on the
vectors and without them. The inline functions of the two units therefore
compute the same function of the same bytes, and the copy of either may run
on the objects of the other. (ii) `ConcurrentFlatTable` is declared between
`ADS_CONFIG_BEGIN( flat_cas16 , ADS_FLAT_CAS16 )` and `ADS_CONFIG_END`, i.e.,
in the inline namespace `cfg_flat_cas16`$c$, whose name differs with $c$, and
`FlatHashTable< K , V >` is `FlatHashTable< K , V , H , Eq , A , P >` with $P$
the default policy, `NoObservers` or `BoostPlaces` by `ADS_FLATHASH_BOOST`;
the names of the linker include the namespaces and the arguments of the
templates, and differ too. The members of an inline namespace are found by the
lookup of the namespace around it (C++20, [namespace.def]), and a default
argument is supplied by the declaration, so that the names in `ADS` stay the
same. $\square$

The structures of ADS that hold a hash table hold
`detail::NativeFlatHashTable`, the table on the places of ADS whatever
`ADS_FLATHASH_BOOST`, so that by (i) their own layout does not change with any
of the four options. We remark that the copy of an inline function compiled
for a set of instructions wider than the processor's may then run in a unit
compiled for a narrower one, as in any C++ program whose units are compiled
with different values of `-march`; a program that mixes them must run where
the widest set is available. The level of the contracts, the other macro that
changes inline code, is treated in [§1.7.1](01-introduction.md#sec-1-7-1). We
check the lemma by the test `abi-units`, which links two units that differ in
`ADS_FLAT_SIMD` and `ADS_FLAT_CAS16` into one program and checks that the
tables of each hold what it put in them, that the tables filled by one unit
are read by the other, and that the names of `ConcurrentFlatTable` differ
exactly when the compare-and-swap does.

The vector kernels of ADS are written once on the portable operations of
Highway, with `ADS_WITH_HIGHWAY`, and the code of ADS has no branch on the
processor, the compiler or the system. The kernels that run on whole arrays
(the population counts, the intersections, the containers of `RoaringBitmap`,
the hash of the long strings, Stream VByte, the binary packing and the sort,
which is the quicksort of Highway) are those of `ADS/Simd.h`. By default (since
0.2.0) they are compiled, as all the others, for the set of instructions that
the flags of the compiler give, so that a program built with `-march=native`
(or `-march=x86-64-v3`) runs the wide vectors and one built with no flag runs
SSE2 on x86-64. With `ADS_SIMD_DISPATCH` Highway compiles them for every set of
instructions it knows and chooses one when the program starts, at the cost of
one call through a table, and a program built without any flag of the machine
thus runs the vectors of the processor it finds; each translation unit that
includes `Simd.h` then takes about twice the time and the memory of the
compiler (on GCC 15 at `-O2`, 1.88 GB and 63 s against 0.76 GB and 38 s for the
test `ods_trees`), which is why it is not the default. The kernels that run on
a few bytes in the middle of a search (the groups of the hash tables, the nodes
of `AdaptiveRadixTree` and of the B-trees, the blocks and the bins of the
filters, the rank in a line of a bit vector, the comparisons of `lce()` and of
`StringSearcher`) are inlined from `ADS/SimdInline.h` at the set given to the
compiler, which is why that set enters the name of the namespace above. Without
Highway every structure runs its scalar code, with the same results, and so it
does on Highway with `ADS_SIMD_SCALAR` (since 0.2.0) set to 1, which turns off
every vector branch at once (each is taken on `ADS_SIMD`, which `Simd.h`
defines), so that one build tests both codes. No kernel of ADS is written on
the intrinsics of a target, and also the strips of the edit distance, the
filter of the search of many patterns, the vector parts of the suffix sorting
and the back substitution of `RibbonFilter` are inlined from
`ADS/SimdInline.h`; the times of the kernels of Highway against those of the
intrinsics of each target are left to the campaign of `bench/simd.py` on an
idle machine, which also counts their instructions.

The two levels are also two sets of headers, which a program may take
apart; we divide them by the origin of the code, whatever its speed. In the
*base* set lies what follows a textbook or an academic source ([Montresor
2025](Z-bibliography.md#ref-montresor2025), [Knuth
1997](Z-bibliography.md#ref-knuth1997), [Morin
2013](Z-bibliography.md#ref-morin-cpp), and the book and the notes of
[Ferragina 2023](Z-bibliography.md#ref-ferragina2023)), even when the
result is fast. For instance, the Red-Black tree of `SearchTree.h`, the
B+-tree of `BPlusTree.h` and the hash tables of the book are base, and so
are `BigInteger` and `Rational` (which run on GMP where it is found), the
rank and select of `RankSelect.h` and the PGM-index. In the *advanced* set
lies what is written for speed beyond those sources (e.g., `UnionFind`,
`DaryHeap`, `StaticGraph`, `CompactRankSelect`, `FastBitwise` and
`MultiwayMerge`), with the concurrent and parallel structures, the
executors and the distributed layer. It also holds the typed modifications
and the observers (cf. [§1.13](01-introduction.md#sec-1-13)), which no
textbook treats. Hence a structure of a textbook and its engineered
counterpart lie in different sets (e.g., `MFSet` and `UnionFind`,
`HeapPriorityQueue` and `DaryHeap`, `ArrayGraph` and `StaticGraph`,
`DancingLinks` and `FastExactCover`). An advanced structure extends a base
one through the same concepts and by composition, i.e., by algorithms
written once on a concept and by members of the base types. We do not
derive one from the other, since a hierarchy of classes with virtual calls
would cost the speed for which the advanced set exists.

A third set, the *core*, holds the infrastructure that both sets include
(the contracts, the iterators, the primitives of `Portable.h`, the
capabilities and the concept of the executors). It also holds a few
helpers of both levels, i.e., the pool of the nodes with its huge pages,
the random hashing of the randomized structures, the checks of the sorts,
the bits of the coders and the files of records. A base header may also
use an advanced one inside (e.g., `SuffixArray.h` sorts the ranks by
`RadixSort.h`, and `ExternalSort.h` merges its runs on a `DaryHeap`). We
list each use of this kind, with its reason, in the file of the sets; the
advanced header is then compiled with the base one, but its names are not
part of the base set. Five headers have a part in each set, and each of
them is split into a base header and an advanced one, which the base header
includes; an include of the base header thus gives the names of both. Hence
the push-relabel of `MaxFlow.h` is in
`PushRelabel.h`, the blossoms of `Matching.h` in `BlossomMatching.h`, the
components by one visit of `Visit.h` in `StrongComponents.h`, the
quicksort of Peters of `EngineeredQuickSorts.h` in `PdqSort.h`, and the
customization points of the queues of `PriorityQueue.h` in
`QueueCustomization.h`.

Each set has an *entry point*, a header that includes all the headers of
the set and the core. Thus `#include "ADS/base.h"` gives the base set,
`ADS/advanced.h` the advanced one, `ADS/core.h` the core and `ADS/ADS.h`
the three. Also, one can include any header by itself. The modules follow the
same division: `ads.core`,
`ads.base` and `ads.advanced` export the names of the headers of their sets
(the last two also those of `ads.core`, without importing it), and `ads`
exports the three. A
program that writes `import ads;` gets all the names, whereas one
that writes `import ads.base;` compiles neither the concurrent structures
nor the executors of OpenMP, oneTBB and MPI. The headers of `ADS/interop/`
([§1.8.1](01-introduction.md#sec-1-8-1),
[§14.14](14-graph.md#sec-14-14) and [§25.4](25-parallel.md#sec-25-4)),
with `distributed/BoostMPI.h`, are a set of their own, *interop*, which no
entry point includes and no module exports, since each of them includes
the headers of another library and is included by the program that wants
it, next to them. The file `cmake/ads_sets.txt`
gives the set of each header, and from it the script `cmake/ads_sets.py`
writes the entry points. CMake, the
makefile and the continuous integration run the script, so a new header
with no set (or an include across the sets that the file does not allow)
stops the build. Finally, in [Table 1.5](01-introduction.md#tab-1-5) the
column Set gives the set of each header with classes, and the opening
paragraph of each chapter lists which of its headers are base and which are
advanced.

## 1.10 Building, testing and using the library {#sec-1-10}

The library is header-only, and `include/` is the whole of it. A program that
adds `include/` to its path of headers (`-I`) and is compiled as C++20 can
include any header. In this section we give the layout of the headers, how the
tests are built and run, how the library is installed and found by another
project, the optional libraries on which some structures run, and the C++20
module; the API reference, generated from the comments of the headers, is at
<https://dmeoli.github.io/ADS/>.

### 1.10.1 The layout of the headers {#sec-1-10-1}

The headers are grouped by abstract data type, one header per realization. In
`include/ADS/ADT.h` are the concepts of the book, next to the contracts
(`Contract.h`), the iterators (`Iterators.h`), the portable intrinsics
(`Portable.h`), the typed modifications by which a structure notifies its
observers of a change (`Modification.h`) and the capabilities that an algorithm
may require of a structure (`Capabilities.h`). The folders of the types also
hold the algorithms on them (e.g., the operations on sets or the visits of a
graph):

- `sequence/`, the SEQUENCE and the LIST (arrays, linked lists, cursors);
- `stack/`, the STACK and the algorithms that use it;
- `queue/`, the QUEUE and the deque;
- `tree/`, the TREE, the binary trees, the search trees and the B-trees;
- `dictionary/`, the DICTIONARY (hash tables, perfect hashing, tries);
- `set/`, the SET, the operations on sets and the filters;
- `priority/`, the PRIORITY QUEUE (heaps, bucket and radix queues);
- `mfset/`, the MFSET, i.e., the merge-find sets;
- `graph/`, the GRAPH, its visits, paths, spanning trees and flows.

The other folders group the algorithms by technique or by problem:

- `search/`, the searches;
- `sort/`, the sorts;
- `numeric/`, the products of integers, polynomials and matrices;
- `string/`, the algorithms on strings;
- `optimization/`, the problems of optimization (knapsack, intervals);
- `geometry/`, the convex hull, the closest pair, the interval tree and the
  range tree;
- `backtrack/`, the enumerations by backtrack;
- `complexity/`, the problems of NP and their reductions;
- `intractable/`, the techniques for the intractable problems;
- `memory/`, the allocators, the pools and the arena;
- `concurrent/`, the queues between threads, the concurrent hash table and the
  concurrent union-find;
- `parallel/`, the executors, the parallel algorithms on threads and the
  runtime of the long-lived workers;
- `distributed/`, the sort and the runtime over the processes of MPI;
- `interop/parallel/`, the executors on the runtimes of a program;
- `external/`, the two-level memory and the algorithms on it;
- `compression/`, the codes, the compressors and the compressed indexes;
- `succinct/`, the compressed data structures;
- `combinatorial/`, the broadword tricks and the combinatorial generation;
- `algorithm/`, the rest.

A header is included by its path (e.g., `#include "ADS/graph/ListGraph.h"`) and
includes what it needs. It declares its classes and functions with their
contracts, while the definitions of its templates are in the folder `impl/`
next to it (e.g., `ADS/graph/impl/ListGraph.tpp`) and are included at the end
of the header, as in Boost. The API reference lists the areas in this order,
each with the line above (`docs/apiref.py` reads the two lists from this
section).

### 1.10.2 Building and testing {#sec-1-10-2}

The tests and the benchmarks are built with CMake,

```sh
cmake -S . -B build
cmake --build build
ctest --test-dir build
```

or with the makefile, which builds and runs the same tests (with `-j4`, four
programs at a time) by `make -j4 test`. The file `test/tests.txt` lists the
tests, one per line, each with its program, its name and its source, and
`ctest` runs each one as `<program>.<name>`, e.g., `ctest -R ch04.ex4.4`. A
test program also runs one test by name (`build/test/ch04 ex4.4`) and lists its
tests (`-l`), and the test `<program>.registry` of each program checks that
`tests.txt` and the tests of the program agree. CMake builds in `Release` when
no build type is given, while the makefile builds in `BUILD` (`build-make`)
with `CXX` (`g++`) and `CXXFLAGS` (`-std=c++20 -O2 -Wall -Wextra` by default).
The continuous integration tests both with g++ and clang++ on Linux, macOS (the
clang++ of Xcode and the g++ of Homebrew) and Windows (those of MinGW-w64 in
MSYS2), and CMake also with MSVC ([§A.10](A-writing-structure.md#sec-A-10)).

Two groups of tests carry a label of `ctest` (since 0.2.0). The program
`complexity` checks by counts the bounds of the manual that a count can show,
one test per chapter (e.g., `complexity.ch08`): the comparisons, counted by a
key or a comparator that counts them, the probes, steps and relabelings that
the structures count, and the bytes that the program allocates are taken at two
or three sizes, and their ratio to the bound must not grow by more than a
stated tolerance, which `ctest -L complexity` runs on every build, since a
count does not depend on the load of the machine. The program `exhaustive` runs
`isPrime()` on every odd number below $2^{32}$ against a sieve, and on windows
around the bounds of its sets of bases of 64 bits
([§17.8](17-numeric.md#sec-17-8)); it takes about 4 minutes of a processor, so
it is built only with the CMake option `ADS_TEST_EXHAUSTIVE` (`make
test-exhaustive` with the makefile) and runs under `ctest -L exhaustive` in a
weekly job of the continuous integration.

The optional libraries follow one convention. Each is turned on by an option
`ADS_WITH_<X>`, of the same name for CMake and for the makefile, which is
`AUTO` (`auto` for the makefile) to turn the library on where it is found, `ON`
(`1`) to require it, with an error at configure time if it is missing, and
`OFF` (`0`) to leave it out. Most of these options are `AUTO` by default.
The exceptions are those of Hurchalla, libsais, OpenMP, oneTBB, FastFlow and
MPI, which are off ([§25.2](25-parallel.md#sec-25-2)), those of libsais,
OpenMP, oneTBB and FastFlow being plain switches of CMake (`ON` or `OFF`,
with no `AUTO`), and that of Highway, which is `ON` for CMake (`AUTO` meaning
the same), since a Highway that is not found is fetched and built with ADS
rather than reported as an error. The packages are built with Highway on and
all the other options off ([appendix D](D-installing.md#app-D)).

The makefile takes ADS from `lib/makefile-c`, which defines `ADSH` (the
headers), `ADSINC` (the `-I`, the `-D` and the options of the backends turned
on), `ADSLIB` (their libraries, `-pthread`, and `-latomic` where the compiler
needs it) and `ADSOBJ`, the object of the C++20 module when it is built. Of the
other files, `lib/makefile` gives only the headers, `lib/makefile-OS` the
settings of the operating system and of the compiler, and `lib/makefile-mod`
the module. GMP, a CBLAS, the headers of Boost and Highway are used wherever a
program that calls them compiles and links (`ADS_WITH_GMP`, `ADS_WITH_BLAS`,
`ADS_WITH_BOOST` and `ADS_WITH_HIGHWAY` are `auto`), and `make backends`
reports what was found. Instead, the other optional backends are turned on by
`ADS_WITH_OPENMP=1`, `ADS_WITH_TBB=1`, `ADS_WITH_FASTFLOW=1`,
`ADS_WITH_HURCHALLA=1` (with `HURCHALLA_ROOT=<dir>`) and `ADS_WITH_MPI=auto` or
`1` (whose flags come from `mpicxx`, or from `MPICXX`), as the CMake options of
the same names are. The runtimes of a program (`ADS_WITH_STDPAR`,
`ADS_WITH_STDEXEC`, `ADS_WITH_TASKFLOW`, with `STDEXEC_ROOT=<dir>` and
`Taskflow_ROOT=<dir>`) are `auto` and go into `ADSINTEROPINC` and
`ADSINTEROPLIB` only, whereas Kokkos is available only with CMake, whose
package carries its flags. In the same way, the archives of cereal for the
persistent structures (`ADS_WITH_CEREAL`, `cereal_ROOT=<dir>`) go into
`ADSCEREALINC`, and CRoaring and sdsl-lite (`ADS_WITH_CROARING` and
`ADS_WITH_SDSL`, `CRoaring_ROOT=<prefix>` and `sdsl_ROOT=<dir>`) into
`ADSCOLUMNARINC` and `ADSCOLUMNARLIB`, all of them `auto`. The libraries are
looked for where `extlib/makefile-default-paths-<os>` puts them, i.e., GMP,
oneTBB and libomp in the prefix of Homebrew on macOS and where the compiler
looks elsewhere, the CBLAS of Accelerate on macOS, and FastFlow in
`/opt/fastflow`, `/Library/fastflow` or `C:/fastflow`; a copy of that file as
`extlib/makefile-paths`, which git ignores, points them elsewhere.

### 1.10.3 Installing and using the library {#sec-1-10-3}

The channels that distribute ADS (the package managers, the registries of
Bazel and Meson, FetchContent and CPM.cmake), the command that installs it
from each of them, the line of the build of a program that takes it, and
the compilers and the backends of each system are given in [appendix
D](D-installing.md#app-D), which is also the guide to the installation on
the site of the manual. An installation, by any of them or by `cmake
--install build --prefix <dir>` (or `make install PREFIX=<dir>`), also
writes `ADS/ADSConfig.h`, whose `ADS_VERSION` (and `ADS_VERSION_MAJOR`,
`ADS_VERSION_MINOR`, `ADS_VERSION_PATCH`) is the version of git, i.e., the
last tag `vX.Y.Z` (that of `MODULE.bazel` in a clone without the tags).
Without CMake, the makefile of a program takes ADS from its sources, with
the backends requested on its command line
([§E.5](E-building.md#sec-E-5)); the options of the build are collected in
[appendix E](E-building.md#app-E), and the errors of the build, with their
cures, in [appendix F](F-troubleshooting.md#app-F).

The package also defines `ADS::core` (since 0.2.0), with the same headers, the
threads, libatomic (where the compiler needs it for the wide atomics) and
Highway, linked as by `ADS::ADS` whenever it is on, but none of the optional
backends of [§1.10.4](01-introduction.md#sec-1-10-4) that `ADS::ADS` links
when they are on (GMP, the CBLAS, Boost and hwloc whenever they are found,
Hurchalla and libsais only when asked for),
so that a program that needs only the executors
and the containers does not take their libraries, e.g., the threads of the
server of OpenBLAS. Such a program writes

```cmake
find_package(ADS REQUIRED COMPONENTS core)
target_link_libraries(<target> PRIVATE ADS::core)
```

where the component `core`, asked alone, looks for none of the backends but
Highway, and the package is thus found also where they are missing;
`ads-core.pc` gives the same flags to pkg-config, `@ads//:core` to Bazel and
`dependency('ads-core')` to Meson. The name is that of the link, not of the
set core of [§1.9](01-introduction.md#sec-1-9), since `ADS::core` has all the
headers.
Through it, each header that `ADS::ADS` would delegate to a backend runs the
code of ADS, with the same results (e.g., `BigInteger` without GMP, and
`pinThread()` of `parallel/Affinity.h`, which without hwloc pins nothing),
whereas the headers of `ADS/interop/boost/`, which have no code without Boost,
stop with an error that names `ADS::ADS` (both checked by the tests
`core-target` and `core-boost`). A program may hold units of both, e.g., a
library on `ADS::core` that hands a `ThreadPool` and its containers to modules
on `ADS::ADS`: a class keeps one layout whatever the backends, and is the same
class in both, but for those whose layout a backend changes, which are declared
in an inline namespace named after it (cf. `Namespace.h`), i.e., `PointerTable`
on the places of Boost (`cfg_pointertable_boost1`), `Xoshiro256` and
`Xoshiro256StarStar` on Boost.Random (`cfg_random_boost1`), `SmallVector` on
Boost (`cfg_smallvector_boost1`, with `ADS_SMALLVECTOR_BOOST`), and the
functions of `parallel/Affinity.h` on hwloc (`cfg_affinity_hwloc1`), while
`FlatHashTable` on Boost is the table of the policy `BoostPlaces`
([Lemma 1.14](01-introduction.md#lem-1-14)); a class whose code alone changes
keeps its layout and the same results, and where that code holds a function of
its own, as the mapping of `MappedFile` on Boost, only that code is in such a
namespace (`cfg_mappedfile_boost1`, with `ADS_MAPPEDFILE_BOOST`, which a
unit on `ADS::ADS` may define to 0 to read its files whole, as without
Boost, since 0.2.0). These are then distinct classes in the two
units, and a function of one unit that takes one from the other fails to link
instead of running on the wrong layout. The structures of ADS hold
`detail::InlineVector` and `detail::NativeFlatHashTable`, the vector and the
table of ADS whatever the backends, so that a structure (e.g., the subject of
an observed structure, with its chains of events) has the same layout and the
same name in every unit. The hashes of `FastHash` and the files of `store()`
are the same on both, the vectors of Highway and the level of the contracts
may also differ between the units ([§1.7.1](01-introduction.md#sec-1-7-1)),
and the tests `config-units`, `config-symbols` and `config-link` check all of
this on a unit of each linked into one program, the first without the vectors
at the level 0 of the contracts, the second at the level 3 with the vector and
the table of Boost. The modules of
[§1.10.5](01-introduction.md#sec-1-10-5) are compiled on `ADS::ADS` only.

The option `ADS_SHARED_RUNTIME` (since 0.2.0, `OFF` by default; the variable
of the same name of the makefile, 1 or 0, [§E.5](E-building.md#sec-E-5))
builds `ADS::runtime`, always a shared library (`ads_runtime`, a DLL on
Windows), which keeps the state of the threads of the runtime and the objects
of the process that go with it, whose copies the headers would otherwise give
to each shared library that hides its symbols (`-fvisibility=hidden`, every
DLL of Windows), so that a pool of threads used by the code of several such
modules keeps the protocol of its nested calls
([§25.3](25-parallel.md#sec-25-3)). `ADS::ADS` and `ADS::core` link it and
define `ADS_SHARED_RUNTIME=1` in every unit; the macro of its exported
functions, `ADS_RUNTIME_API` (empty with the headers alone), is in
`ADS/RuntimeExport.h`, which GenerateExportHeader of CMake
(or the makefile) writes; the package exposes it as the component `runtime`,
and `ads-runtime.pc`, which `ads.pc` and `ads-core.pc` then require, gives its
flags to pkg-config. The headers alone stay the default, and with it nothing
changes. The two modes are not mixed in one program: the classes whose code
reaches the state of the threads (`ThreadPool`, `Sequential`, the executors of
FastFlow and of oneTBB, the marks of the calls of a run, the groups of tasks,
`ConcurrentPoolResource`, the hazard pointers, the indices of the inboxes
and the handler of the violated contracts)
are in the inline namespace `cfg_shared_runtime0` or `cfg_shared_runtime1`,
so that a function of a unit of one mode that takes one of them from a unit of
the other fails to link (the test `runtime-link`), as for the backends above.

The recipes of `packaging/` for vcpkg (`ads`), conda-forge (`cpp-ads`),
Homebrew, Debian and Ubuntu (`libads-dev`), Conan, Spack, Nix, the AUR, MSYS2
and xmake build packages that install the same files; a channel serves them
once its index has accepted the recipe, which the table of
`packaging/README.md` says for each channel ([§D](D-installing.md#app-D)).
Without installing anything, a CMake project can also take ADS at configure
time, with FetchContent (CMake 3.24 or later) or with CPM.cmake, as the README
of the repository shows; as a subproject, ADS builds neither its tests nor its
benchmarks. With Bazel, `bazel_dep(name = "ads", version = ...)` in
`MODULE.bazel` and `deps = ["@ads"]` take it from the Bazel Central Registry,
and with Meson `meson wrap install ads` and `dependency('ads')` from WrapDB; in
both, the targets compile in C++20.

### 1.10.4 The optional backends {#sec-1-10-4}

`BigInteger` and `Rational` run on the backend of GMP, and `gemm()` of `double`
and `float` on that of a CBLAS (OpenBLAS, the reference CBLAS, or Accelerate on
macOS), whenever the library is found. GMP then performs any operation of both
at any length, and the CBLAS any product of `double` and `float`, with the
algorithms and the kernels that it chooses for the processor. Where neither is
found (e.g., with MSVC), the headers run the algorithms of the book, written to
be portable and readable rather than tuned. With CMake, `ADS_WITH_GMP` and
`ADS_WITH_BLAS` are `AUTO` (on when a program that calls the library compiles
and links), and when on they define the macro of the same name on `ADS::ADS`
and link the library, also for the projects that find the installed ADS
(`ads.pc` carries them too). The makefile does the same: `make test
ADS_WITH_GMP=0 ADS_WITH_BLAS=0` tests the code of the book, and `GMP=<prefix>`
and `BLAS=<prefix>` point to the libraries where they are not where the
compiler looks. By hand, one adds `-DADS_WITH_GMP` with `-lgmp`, and
`-DADS_WITH_BLAS` with the CBLAS (e.g., `-lopenblas`, or `-DADS_BLAS_ACCELERATE
-framework Accelerate`). As with the other backends, the packages are built
with both off, so that they depend on no library, and a project that has the
libraries may define the macros. Note that a multithreaded CBLAS (e.g.,
OpenBLAS, unless `OPENBLAS_NUM_THREADS=1`) runs its threads in `gemm()`, and
the parallel `gemm()` hands it the whole product in one call, leaving the
threads to it. GMP is under the LGPL v3 (or the GPL v2), whose terms apply to a
program that enables it; without the macros, no part of either library is
included.

With `ADS_WITH_HURCHALLA` (off by default, and `HURCHALLA_ROOT` the prefix of
the libraries util, modular_arithmetic and factoring of Hurchalla, or the
directory of their three source trees), `powMod()` of an odd modulus,
`isPrime()` and `factorize()` run on those header-only libraries (under the
Mozilla Public License 2.0), with the same results as the code of ADS, which
remains the default ([chapter 17](17-numeric.md#ch-17)).

With the headers of Boost 1.83 or later, `PointerTable` runs on
`boost::unordered_flat_set`, and from Boost 1.86 `Xoshiro256` and
`Xoshiro256StarStar` run on Boost.Random; `FlatHashTable` runs on
`boost::unordered_flat_map` only with `ADS_FLATHASH_BOOST` defined to 1, since
its own code is on a par with it, and `SmallVector` on
`boost::container::small_vector` only with `ADS_SMALLVECTOR_BOOST` defined to
1 (since 0.2.0); the structures of ADS hold the vector and the table of ADS
whatever the two macros, and keep their layout with and without Boost
([§1.10.3](01-introduction.md#sec-1-10-3)). They keep
the same names and members (the differences, e.g., the forward iterators of the
tables, are in the comments of the headers), and without Boost each runs the
code of ADS. `ADS_WITH_BOOST`
(with `BOOST=<prefix>` for the makefile) links no library, and
`ADS_POINTERTABLE_BOOST` or `ADS_RANDOM_BOOST` defined to 0 keeps the code of
ADS for one structure (the benchmarks do so for all of
them, since they compare it with Boost). The headers of `include/ADS/interop/`
that join ADS to Boost, to abLEMON and to the other libraries are found as
components of the package, e.g., `find_package(ADS REQUIRED COMPONENTS Boost)`
(`GMP` and `BLAS` are components in the same way), and [appendix
C](C-libraries.md#app-C) gives an example of each, with its option.

With Google Highway (1.0.7 or later, its libraries `hwy` and `hwy_contrib`),
the vector kernels of ADS are compiled for each set of vector instructions that
Highway knows. These kernels are the population counts, the intersections of
sorted arrays, the containers of `RoaringBitmap`, the hash of the long strings,
Stream VByte and the binary packing, and `vectorQuickSort()` on the quicksort
of Highway. The option `ADS_SIMD_DISPATCH` (since 0.2.0, `OFF` by default,
`ADS_SIMD_DISPATCH=1` for the makefile) chooses how: `OFF` compiles them for
the set of instructions that the flags of the compiler give, each translation
unit at the cost of one with no vectors, and `ON` compiles them for every set
that Highway knows, of which Highway chooses the best one of the processor when
the program starts, for one binary shipped to many machines. The targets of ADS
carry the option to every unit of a client, and the results (the hashes, the
files written) are the same either way; the units of a program may also mix the
two, each call running the kernels of one of them (the test
`simd-dispatch-units` links a unit of each, which share a `FastHash` and a
`FlatHashTable< std::string , int >`); ADS tests no processor, compiler or
system. Without Highway, each structure runs its scalar code, with the same
results, and `ADS::prefetch( p )` does nothing. With CMake, Highway is required
(since 0.2.0; before, it was used where it was found): `ADS_WITH_HIGHWAY` is
`ON` by default (`AUTO` means the same), and where no Highway is found CMake
fetches the release 1.4.0, builds it with ADS and installs it beside ADS (and
`ads.pc` and `ads-core.pc` then carry its defines and its two libraries,
since Highway puts its own `.pc` files with its libraries, where pkg-config
does not look for those of ADS), while `OFF` leaves it out, for the builds
that cannot have it. The makefile uses it
wherever it is found, and `ADS_WITH_HIGHWAY` takes `HWY=<prefix>` there, where
Highway is not where the compiler looks. The headers of Highway reach a client
as system headers (since 0.2.0), by the targets of CMake whether Highway is
found or fetched, and by `-isystem` in `ads.pc` and in the makefile, so that
the warnings of the client (e.g., `-Wpedantic` on the `__int128` of
`hwy/base.h`) are not raised in them; the test `highway-pedantic` compiles the
headers of ADS that include Highway with `-Wpedantic -Werror`. A translation
unit that includes ADS with Highway may neither include `hwy/highway.h` before
it nor run a separate dispatch of Highway, since Highway runs one per unit.

However, the kernels that run in the middle of a search (the groups of the hash
tables, the nodes of `AdaptiveRadixTree`, the bins of the filters, the searches
in the nodes of the B-trees) are inlined. These vector paths follow the flags
of the compilation of the program, with no dispatch at run time: a program
built for the baseline of x86-64 gets SSE2, and `-march=x86-64-v3` turns the
paths of AVX2 on. These flags change the inline code of the hash tables and of
`FastHash`, but neither their layout nor their results, and the classes are the
same in the two units of a program built with different flags (e.g., a "hot"
file with `-march=x86-64-v3` and the rest with the default); only the
compare-and-swap of 16 bytes changes the layout of `ConcurrentFlatTable`,
which is then declared in an inline namespace named after it
([Lemma 1.14](01-introduction.md#lem-1-14)). The test `abi-units` links two
such units into one program.

With hwloc (2.0 or later), `affinityCpus()`, `pinThread()` and `currentCpu()`
of `parallel/Affinity.h` and the count of the physical cores of the executor on
FastFlow read the topology of the machine from hwloc, which places the threads
on any system that it knows. Without it, the threads stay where the system puts
them, and the executors count the threads of the hardware. For
`ADS_WITH_HWLOC`, the hints are `HWLOC_INCLUDE_DIR` and `HWLOC_LIBRARY` with
CMake and `HWLOC=<prefix>` with the makefile.

### 1.10.5 The C++20 module {#sec-1-10-5}

The module `ads` (`src/ADS.cppm`) exports each name that the headers declare in
the namespace `ADS` and in those nested in it (but for the namespaces
`detail`). Hence, a translation unit can write `import ads;` in place of the
`#include` of the headers, which keep working as before. It does so by
exporting the modules of the three sets of [§1.9](01-introduction.md#sec-1-9),
`ads.core`, `ads.base` and `ads.advanced` (`src/ADSCore.cppm`,
`src/ADSBase.cppm`, `src/ADSAdvanced.cppm`), each of which exports the names of
the headers of its set; the last two also export those of `ads.core`, which
they do not import, since Clang 18 does not compile a module that imports
another one when both include Highway. Thus, `import ads.base;` compiles only
the base headers, the core and the few advanced headers that the base ones use
inside. With CMake 3.28 or later, the Ninja generator and Clang 16 (with
`clang-scan-deps`) or GCC 15 or later, `-DADS_BUILD_MODULE=ON` (off by default,
and turned off with a warning where one of these is missing) builds the target
`ADS::ADS_module`, and `ADS::ADS_module_core`, `ADS::ADS_module_base` and
`ADS::ADS_module_advanced` for the sets, installed with the package, which a
project links in place of `ADS::ADS`.

GCC rejects a module whose names expose an entity local to a translation unit,
and the functions of Highway are such entities, being static: those of the
macro `HWY_API` and some helpers at the scope of a namespace (e.g.,
`IsStaticCastable()` of `hwy/base.h` and the operators of `float16_t`), which
the inline code of ADS calls. Hence, with GCC the interfaces of the modules are
compiled (since 0.2.0) on copies of the headers of Highway with no such static,
which Highway itself states to be safe for the modules, written by
`cmake/ADSHighwayModule.cmake` into `hwy-module` in the build tree, again by
`find_package(ADS)` for the importer of the installed module, and by the same
rules into `build-make/hwy-module` with the makefile; only the interfaces see
the copies, and a unit that includes the headers of ADS compiles on Highway as
it is. GCC rejects as well the entities of Boost local to a unit (e.g., in
Boost.Unordered and Boost.Interprocess 1.83), and therefore, on Boost, it
compiles the interfaces of the modules without it, as where Boost is missing
(CMake and the makefile say so with a message), while the units that include
the headers keep it: a class whose code or layout follows Boost is declared in
a namespace named after its backend (e.g., `cfg_pointertable_boost0` and
`cfg_pointertable_boost1` for `PointerTable`), so that a program may mix the
units that import the module and those that include the headers, each with its
own class, while the classes that do not follow Boost (e.g., `FlatHashTable`,
the subjects of the events, `Pending`) are the same in both. Also, GCC 15.2
stops with an internal error on an importer that instantiates `FlatHashTable`,
with or without Highway, while GCC 16.2 compiles it.

Without CMake, `make test ADSMOD=1 CXX=clang++` (or `CXX=g++`) builds the
module in `build-make` and the test that imports it (the makefile of a program
that imports the module compiles it with `$(ADSMODSW)` and links `$(ADSOBJ)`;
cf. `lib/makefile-mod`). AppleClang does not build it, while the Clang of LLVM
on macOS does. GCC 14 stops on it with an internal error, and MSVC discards the
operators of the standard library (e.g., those of `std::complex`) that the
templates of the module use only in their instantiations, and therefore an
importer does not compile. Note that a module exports no macro, and therefore a
file that uses those of the contracts (e.g., `ADS_PRE`) still includes
`ADS/Contract.h`, and those that configure the headers (e.g., `ADS_CONTRACTS`,
`ADS_WITH_GMP`) take the value they have where the module is compiled. Also,
the executors of OpenMP, oneTBB and FastFlow and the sort on MPI are in the
module only when it is compiled with their library. The files of the modules
are written by `cmake/ads_module_exports.py` from the AST of the headers and
from `cmake/ads_sets.txt`, and they are written again when a header gains or
loses a name or changes its set. Of course, the gain in compile time is small,
since the library is made of templates, which an importer still instantiates
and compiles, while the memory of the compiler grows, since the importer loads
the module of the whole library.

A work that uses ADS may cite it by the metadata of `CITATION.cff`, at the
root of the repository (since 0.2.0), which give its title, its author, its
version and its license.

## 1.11 How this manual is organized {#sec-1-11}

In this manual we follow the order in which a course on data structures and
algorithms meets its subjects, in four parts and some appendices. Part I,
the foundations, has this chapter, the sequences (chapter
[2](02-sequence.md#ch-2)), the stacks (chapter [3](03-stack.md#ch-3)), the
queues and the deques (chapter [4](04-queue.md#ch-4)) and the management of
the memory (chapter [5](05-memory.md#ch-5)). Part II, on searching and
ordering, has the searches in sorted data and the learned indexes (chapter
[6](06-search.md#ch-6)), the hash tables, the tries and the structures on
integers (chapter [7](07-dictionary.md#ch-7)), and the trees (chapter
[8](08-tree.md#ch-8)). It goes on with the priority queues (chapter
[9](09-priority.md#ch-9)), the sets and the filters (chapter
[10](10-set.md#ch-10)), the disjoint sets (chapter [11](11-mfset.md#ch-11))
and the sorts (chapter [12](12-sort.md#ch-12)). Part III, on the
algorithms, has the design of algorithms (chapter
[13](13-algorithm.md#ch-13)), the graphs (chapter [14](14-graph.md#ch-14)),
the strings (chapter [15](15-string.md#ch-15)) and the geometry (chapter
[16](16-geometry.md#ch-16)), then the numerical algorithms (chapter
[17](17-numeric.md#ch-17)), the combinatorial generation (chapter
[18](18-combinatorial.md#ch-18)), the backtracking (chapter
[19](19-backtrack.md#ch-19)) and the intractable problems (chapter
[20](20-complexity.md#ch-20)). Part IV, on engineering, has the
compression (chapter [21](21-compression.md#ch-21)), the succinct
structures (chapter [22](22-succinct.md#ch-22)), the external memory
(chapter [23](23-external.md#ch-23)), the concurrency (chapter
[24](24-concurrent.md#ch-24)), the parallelism (chapter
[25](25-parallel.md#ch-25)) and the distributed computations (chapter
[26](26-distributed.md#ch-26)). Then six appendices describe how to write
a new structure ([appendix A](A-writing-structure.md#app-A)), the
benchmarks ([appendix B](B-benchmarks.md#app-B)), the use of ADS with
other libraries, by examples ([appendix C](C-libraries.md#app-C)), its
installation from each channel that distributes it ([appendix
D](D-installing.md#app-D)), the options of its build ([appendix
E](E-building.md#app-E)) and the errors of the build and of the run, with
their cures ([appendix F](F-troubleshooting.md#app-F)); the bibliography
closes the manual.

Part I is needed by all the others, and Part II by most of Part III. In turn,
the chapters of Part IV need the structures that they compress, store or
share, and say so at their start. Each chapter covers the headers of one area
of `include/ADS`, named under its title (this one covers the headers at the
root of `include/ADS` and the interfaces of Morin), and has the same form.
For each structure it gives the abstract data type and its axioms, the
representation and its invariants, and figures of its state in memory before
and after the operations. Then come the pseudocode of the operations,
extracted from the headers, the analysis of the costs as lemmas with their
proofs, the declarations that a user calls with short examples of their
use, and the engineered variants with what they change. A section of
discussion and references and one of exercises, each solved by a test of the
library, close the chapter.

## 1.12 The map of the structures {#sec-1-12}

In [Table 1.4](01-introduction.md#tab-1-4) we give the costs of the operations
of the realizations of the LIST, of the USet and of the SSet that correspond to
those of [Morin 2013, §1.7](Z-bibliography.md#ref-morin-cpp), as their headers
state them and their chapters prove them. [Table
1.5](01-introduction.md#tab-1-5) then maps each class of the library to the
chapter that describes it, one row per header, and [Table
1.6](01-introduction.md#tab-1-6) lists by chapter the headers that declare
functions only. Finally, [Table 1.7](01-introduction.md#tab-1-7) gives the few
names whose status differs from that of the rest of the library: those that are
deprecated, those that run on the engine of another library behind the
interface of ADS, and those that are kept as they are, with the reference
implementation for production use elsewhere. A script,
`manual/build/structmap.py`, writes the two tables from the headers. It lists a
class when the class is defined at the scope of the namespace `ADS`, or of a
namespace nested in it other than `ADS::detail`, outside the sections hidden
from the API reference, and lists an alias of such a class with it (e.g.,
`UnionFind`, the `DisjointSets` of the default parameters). It also checks that
each header and class of the tables appears in this chapter. The tables leave
out the concepts, the enumerations and the aliases of plain types, which are
described with their areas, and the helper structures `AVLTreeNodes`,
`JoinTreeNodes`, `SearchTreeNodes` and `TreapNodes`, which the trees of chapter
[8](08-tree.md#ch-8) define in their files `impl/` to hold the operations on
their nodes.

<span id="tab-1-4"></span>**Table 1.4.** The costs of the realizations of the
LIST, of the USet and of the SSet that correspond to those of [Morin 2013,
§1.7](Z-bibliography.md#ref-morin-cpp); A marks an amortized bound, E an
expected one, $b$ is the size of a block, $w$ the length of a word and $t
\ge 2$ the minimum degree of a B-tree (with $t$ a constant, both bounds are $O(
\log n )$), and
for the USet and the SSet the realizations are those of the DICTIONARY on
the same representation.

| Realization | Read, write | Insert, remove | Chapter |
|---|---|---|---|
| `ArraySequence` | $O( 1 )$ | $O( 1 + n - i )$ A | [2](02-sequence.md#ch-2) |
| `RingDeque` | $O( 1 )$ | $O( 1 + \min\{ i , n - i \} )$ A | [4](04-queue.md#ch-4) |
| `DualArrayDeque` | $O( 1 )$ | $O( 1 + \min\{ i , n - i \} )$ A | [2](02-sequence.md#ch-2) |
| `RootishArrayStack` | $O( 1 )$ | $O( 1 + n - i )$ A | [2](02-sequence.md#ch-2) |
| `List` | $O( 1 + \min\{ i , n - i \} )$ | $O( 1 + \min\{ i , n - i \} )$ | [2](02-sequence.md#ch-2) |
| `SEList` | $O( 1 + \min\{ i , n - i \} / b )$ | $O( b + \min\{ i , n - i \} / b )$ A | [2](02-sequence.md#ch-2) |
| `SkipListSequence` | $O( \log n )$ E | $O( \log n )$ E | [2](02-sequence.md#ch-2) |
| `ChainedHashTable` | $O( 1 )$ E | $O( 1 )$ A, E | [7](07-dictionary.md#ch-7) |
| `OpenHashTable` | $O( 1 )$ E | $O( 1 )$ A, E | [7](07-dictionary.md#ch-7) |
| `SkipList` | $O( \log n )$ E | $O( \log n )$ E | [7](07-dictionary.md#ch-7) |
| `Treap` | $O( \log n )$ E | $O( \log n )$ E | [8](08-tree.md#ch-8) |
| `ScapegoatTree` | $O( \log n )$ | $O( \log n )$ A | [8](08-tree.md#ch-8) |
| `RedBlackTree` | $O( \log n )$ | $O( \log n )$ | [8](08-tree.md#ch-8) |
| `BinaryTrie` | $O( w )$ | $O( w )$ | [7](07-dictionary.md#ch-7) |
| `XFastTrie` | $O( \log w )$ E | $O( w )$ A, E | [7](07-dictionary.md#ch-7) |
| `YFastTrie` | $O( \log w )$ E | $O( \log w )$ A, E | [7](07-dictionary.md#ch-7) |
| `BTree` | $O( t \log_t n )$ | $O( t \log_t n )$ | [8](08-tree.md#ch-8) |

<span id="tab-1-5"></span>**Table 1.5.** Every class of the library, by
header (relative to `include/ADS`), and the chapter that describes it.

| Header | Set | Classes | Chapter |
|-----------------|------|-------------------------------|-----|
| `Algebra.h` | advanced | `SumOf`, `MinOf`, `MaxOf` | [1](01-introduction.md#ch-1) |
| `Capabilities.h` | core | `forwarding_query`, `stable_references_t`, `thread_safe_reads_t`, `rank_complexity_t`, `event_set_t` | [1](01-introduction.md#ch-1) |
| `Contract.h` | core | `contract_violation`, `malformed_input` | [1](01-introduction.md#ch-1) |
| `Count.h` (since 0.2.0) | core | `NoCount` | [7](07-dictionary.md#ch-7), [14](14-graph.md#ch-14) |
| `Modification.h` | advanced | `Refused`, `no_rebuild_t`, `effect`, `Validity`, `Value`, `Key`, `Cost`, `Upper`, `Lower`, `Supply`, `last`, `min`, `max`, `sum`, `reduction_of`, `key_attribute`, `Arc`, `list`, `Inserted`, `Erased`, `Changed`, `Relocated`, `Permuted`, `BulkInserted`, `BulkErased`, `Shifted`, `Replaced`, `Cleared`, `Rebuilt`, `Group`, `Counts`, `Direct`, `Via`, `Unwrap`, `UnwrapAt`, `coalesce_traits`, `Inner`, `Labelled`, `Derived`, `Link`, `Pending`, `Chain`, `NoSummary`, `EffectSummary`, `ClassSummary`, `NoObservers`, `Static`, `Dynamic`, `Both`, `Relay`, `Batch`, `Quiet`, `Unheard`, `Channel`, `UndoLog`, `Shadow`, `RelaxationRelay`, `EventLog`, `Deferred`, `SubjectMember`, `Observed`, `DynamicTranslator`, `Rule`, `Assigned`, `KeyChanged`, `Raised`, `Lowered`, `LabelChanged`, `LabelRebuilt`, `Reopt`, `ReoptStats`, `RatioPolicy`, `CompetitivePolicy`, `EffectsPolicy`, `NeumaierSum` | [1](01-introduction.md#ch-1), [14](14-graph.md#ch-14) |
| `Wide.h` | core | `Word128` | [1](01-introduction.md#ch-1) |
| `Stopwatch.h` (since 0.2.0) | core | `Stopwatch` | [24](24-concurrent.md#ch-24) |
| `Iterators.h` | core | `LinkedIterator`, `IndexIterator`, `CircularIterator`, `RankIterator`, `IndirectIterator`, `SlotIterator`, `KeyIterator`, `PairRef`, `PathIterator`, `WalkIterator` | [1](01-introduction.md#ch-1) |
| `interop/boost/Dijkstra.h` | interop | `UpdatableQueue` | [1](01-introduction.md#ch-1) |
| `interop/boost/FromBGL.h` | interop | `FromBGL` | [1](01-introduction.md#ch-1) |
| `interop/boost/Graph.h` | interop | `Arc`, `RowWeightMap`, `ArcIndexMap`, `Edge`, `ListWeightMap` | [1](01-introduction.md#ch-1) |
| `interop/std/FlatMap.h` | interop | `StdSequence` | [1](01-introduction.md#ch-1) |
| `interop/std/Pmr.h` | interop | `PmrResource` | [1](01-introduction.md#ch-1) |
| `set/Bag.h` | base | `Bag` | [1](01-introduction.md#ch-1) |
| `set/CountMinSketch.h` (since 0.2.0) | advanced | `CountMinSketch`, `CountSketch` | [10](10-set.md#ch-10) |
| `set/MinHashSketch.h` (since 0.2.0) | advanced | `MinHashSketch` | [10](10-set.md#ch-10) |
| `set/SetInterfaces.h` | base | `ArrayUSet`, `ArraySSet` | [1](01-introduction.md#ch-1) |
| `sequence/ArraySequence.h` | base | `ArraySequence` | [2](02-sequence.md#ch-2) |
| `sequence/ContiguousDeque.h` | base | `ContiguousDeque` | [2](02-sequence.md#ch-2) |
| `sequence/CubishArrayStack.h` | base | `CubishArrayStack` | [2](02-sequence.md#ch-2) |
| `sequence/CursorList.h` | base | `CursorSpace`, `CursorList` | [2](02-sequence.md#ch-2) |
| `sequence/DualArrayDeque.h` | base | `DualArrayDeque` | [2](02-sequence.md#ch-2) |
| `sequence/Fenwick.h` | advanced | `Fenwick`, `FenwickObserver` | [1](01-introduction.md#ch-1) |
| `sequence/List.h` | base | `List` | [2](02-sequence.md#ch-2) |
| `sequence/ObservableArray.h` | advanced | `ObservableArray` | [1](01-introduction.md#ch-1) |
| `sequence/OrderMaintenanceList.h` | base | `OrderMaintenanceList` | [2](02-sequence.md#ch-2) |
| `sequence/PersistentChain.h` (since 0.2.0) | advanced | `PersistentChain` | [2](02-sequence.md#ch-2) |
| `sequence/RankedList.h` (since 0.2.0) | advanced | `RankedList` | [2](02-sequence.md#ch-2) |
| `sequence/RootishArrayStack.h` | base | `RootishArrayStack` | [2](02-sequence.md#ch-2) |
| `sequence/SEList.h` | base | `SEList` | [2](02-sequence.md#ch-2) |
| `sequence/SegmentedVector.h` (since 0.2.0) | advanced | `SegmentedVector` | [2](02-sequence.md#ch-2) |
| `sequence/SequenceRange.h` | base | `SequenceRange` | [2](02-sequence.md#ch-2) |
| `sequence/SinglyList.h` | base | `SinglyList` | [2](02-sequence.md#ch-2) |
| `sequence/SkipListSequence.h` | base | `SkipListSequence` | [2](02-sequence.md#ch-2) |
| `sequence/SmallVector.h` | advanced | `SmallVector` | [2](02-sequence.md#ch-2) |
| `sequence/TieredVector.h` | advanced | `TieredVector` | [2](02-sequence.md#ch-2) |
| `sequence/TreapList.h` | base | `TreapList` | [2](02-sequence.md#ch-2) |
| `sequence/Treque.h` | base | `Treque` | [2](02-sequence.md#ch-2) |
| `sequence/XorList.h` | base | `XorList` | [2](02-sequence.md#ch-2) |
| `stack/ArrayStack.h` | base | `ArrayStack` | [3](03-stack.md#ch-3) |
| `stack/MinStack.h` | base | `MinStack` | [3](03-stack.md#ch-3) |
| `stack/MultiStack.h` | base | `MultiStack` | [3](03-stack.md#ch-3) |
| `stack/SequenceStack.h` | base | `SequenceStack` | [3](03-stack.md#ch-3) |
| `queue/ArrayQueue.h` | base | `ArrayQueue` | [4](04-queue.md#ch-4) |
| `queue/Dequeue.h` | base | `Dequeue` | [4](04-queue.md#ch-4) |
| `queue/LinkedQueue.h` | base | `LinkedQueue` | [4](04-queue.md#ch-4) |
| `queue/MinDeque.h` | base | `MinDeque` | [4](04-queue.md#ch-4) |
| `queue/MinQueue.h` | base | `MinQueue` | [4](04-queue.md#ch-4) |
| `queue/RandomQueue.h` | base | `RandomQueue` | [4](04-queue.md#ch-4) |
| `queue/RealTimeMinDeque.h` | base | `RealTimeMinDeque` | [4](04-queue.md#ch-4) |
| `queue/RealTimeMinQueue.h` | base | `RealTimeMinQueue` | [4](04-queue.md#ch-4) |
| `queue/RingDeque.h` | advanced | `RingDeque` | [4](04-queue.md#ch-4) |
| `queue/SlidingAggregate.h` | advanced | `Amortized`, `WorstCase`, `SlidingAggregate` | [1](01-introduction.md#ch-1) |
| `queue/UniqueQueue.h` | base | `UniqueQueue` | [4](04-queue.md#ch-4) |
| `memory/Allocators.h` | base | `BoundaryTagAllocator`, `BuddyAllocator` | [5](05-memory.md#ch-5) |
| `memory/Arena.h` | advanced | `Arena`, `ArenaResource` | [5](05-memory.md#ch-5) |
| `memory/CellHeap.h` | base | `CellHeap` | [5](05-memory.md#ch-5) |
| `memory/ConcurrentPool.h` | advanced | `ConcurrentPoolResource` | [5](05-memory.md#ch-5) |
| `memory/HugePageAllocator.h` | core | `HugePageAllocator`, `ZeroPageAllocator` | [5](05-memory.md#ch-5) |
| `memory/ObjectPool.h` | core | `ObjectPool` | [5](05-memory.md#ch-5) |
| `memory/PoolAllocator.h` | advanced | `PoolResource`, `PoolAllocator` | [5](05-memory.md#ch-5) |
| `memory/Prefetch.h` | core | `Locality` | [5](05-memory.md#ch-5) |
| `memory/SizeClassAllocator.h` | advanced | `SizeClassAllocator` | [5](05-memory.md#ch-5) |
| `search/CompressedPGMIndex.h` | advanced | `CompressedPGMIndex` | [6](06-search.md#ch-6) |
| `search/DynamicPGMIndex.h` | advanced | `DynamicPGMIndex` | [6](06-search.md#ch-6) |
| `search/PGMIndex.h` | base | `PGMIndex` | [6](06-search.md#ch-6) |
| `search/PackedMemoryArray.h` (since 0.2.0) | advanced | `PackedMemoryArray`, `CompressedPackedMemoryArray` | [6](06-search.md#ch-6) |
| `search/RangeMinimum.h` | advanced | `SparseTable`, `PlusMinusOneRangeMinimum`, `RangeMinimum` | [6](06-search.md#ch-6) |
| `search/StaticSearch.h` | advanced | `SPlusTree` | [6](06-search.md#ch-6) |
| `search/WordRangeMinimum.h` | advanced | `WordRangeMinimum` | [6](06-search.md#ch-6) |
| `dictionary/AdaptiveRadixTree.h` | advanced | `AdaptiveRadixTree` | [7](07-dictionary.md#ch-7) |
| `dictionary/BinaryTrie.h` | base | `BinaryTrie`, `SimpleBinaryTrie` | [7](07-dictionary.md#ch-7) |
| `dictionary/BitmapTrie.h` | base | `BitmapTrie` | [7](07-dictionary.md#ch-7) |
| `dictionary/BucketCuckooTable.h` | advanced | `BucketCuckooTable` | [7](07-dictionary.md#ch-7) |
| `dictionary/ChainedHashTable.h` | base | `ChainedHashTable` | [7](07-dictionary.md#ch-7) |
| `dictionary/CompactKeyTable.h` (since 0.2.0) | advanced | `CompactKeyTable` | [7](07-dictionary.md#ch-7) |
| `dictionary/ConsensusRecSplit.h` (since 0.2.0) | advanced | `ConsensusRecSplit` | [7](07-dictionary.md#ch-7) |
| `dictionary/CuckooHashing.h` | base | `CuckooHashTable` | [7](07-dictionary.md#ch-7) |
| `dictionary/DenseHashMap.h` | advanced | `DenseHashMap` | [7](07-dictionary.md#ch-7) |
| `dictionary/DirectTable.h` | base | `DirectTable` | [7](07-dictionary.md#ch-7) |
| `dictionary/EpochTable.h` (since 0.2.0) | advanced | `EpochTable` | [7](07-dictionary.md#ch-7) |
| `dictionary/FastHash.h` | advanced | `Product128`, `HashKey`, `FastHash` | [7](07-dictionary.md#ch-7) |
| `dictionary/FingerprintPerfectHash.h` | advanced | `FingerprintPerfectHash` | [7](07-dictionary.md#ch-7) |
| `dictionary/FlatHashTable.h` | advanced | `FlatHashTable` | [7](07-dictionary.md#ch-7) |
| `dictionary/IndexedSkipList.h` | base | `IndexedSkipList` | [7](07-dictionary.md#ch-7) |
| `dictionary/KnuthHashing.h` | base | `CoalescedHashTable`, `BrentHashTable` | [7](07-dictionary.md#ch-7) |
| `dictionary/MinimalPerfectHash.h` | advanced | `MinimalPerfectHash` | [7](07-dictionary.md#ch-7) |
| `dictionary/OpenHashTable.h` | base | `Probing`, `OpenHashTable` | [7](07-dictionary.md#ch-7) |
| `dictionary/PatriciaTrie.h` | base | `PatriciaTrie` | [7](07-dictionary.md#ch-7) |
| `dictionary/PerfectHashing.h` | base | `PerfectHashTable`, `OrderedMinimalPerfectHash` | [7](07-dictionary.md#ch-7) |
| `dictionary/PointerTable.h` | advanced | `StateEqual`, `WidePlaces`, `IndexPlaces`, `PowerOfTwoSize`, `ExactSize`, `WithPlaces`, `PointerTable`, `SplitPointerTable` | [7](07-dictionary.md#ch-7) |
| `dictionary/PositionIndex.h` | advanced | `PositionIndex` | [7](07-dictionary.md#ch-7) |
| `dictionary/PtrHash.h` (since 0.2.0) | advanced | `PtrHash` | [7](07-dictionary.md#ch-7) |
| `dictionary/RandomHashing.h` | core | `SplitMix64`, `ZobristTable`, `TabulationHash` | [7](07-dictionary.md#ch-7) |
| `dictionary/RecSplit.h` | advanced | `RecSplit` | [7](07-dictionary.md#ch-7) |
| `dictionary/RowFingerprint.h` | advanced | `Quantization` (since 0.2.0) | [7](07-dictionary.md#ch-7) |
| `dictionary/SkipList.h` | base | `SkipList` | [7](07-dictionary.md#ch-7) |
| `dictionary/SortedArrayDictionary.h` | base | `SortedArrayDictionary` | [7](07-dictionary.md#ch-7) |
| `dictionary/SuccinctPatriciaTrie.h` | advanced | `SuccinctPatriciaTrie` | [7](07-dictionary.md#ch-7) |
| `dictionary/Trie.h` | base | `Trie`, `RadixTree` | [7](07-dictionary.md#ch-7) |
| `dictionary/TwoLevelDictionary.h` | base | `TwoLevelDictionary` | [7](07-dictionary.md#ch-7) |
| `dictionary/UniversalHashing.h` | base | `CarterWegmanHash`, `DotProductHash`, `MultiplyShiftHash`, `StringHash`, `MultiplicativeHash`, `CompoundHash`, `SequenceHash`, `DLeftHashTable` | [7](07-dictionary.md#ch-7) |
| `dictionary/XFastTrie.h` | base | `XFastTrie`, `ListXFastTrie` | [7](07-dictionary.md#ch-7) |
| `dictionary/YFastTrie.h` | base | `YFastTrie` | [7](07-dictionary.md#ch-7) |
| `tree/AVLTree.h` | base | `AVLTree` | [8](08-tree.md#ch-8) |
| `tree/ArrayBinaryTree.h` | base | `ArrayBinaryTree` | [8](08-tree.md#ch-8) |
| `tree/BPlusTree.h` | base | `BPlusTree` | [8](08-tree.md#ch-8) |
| `tree/BTree.h` | base | `BTree` | [8](08-tree.md#ch-8) |
| `tree/BTreeMap.h` | advanced | `BTreeMap` | [8](08-tree.md#ch-8) |
| `tree/BinaryTree.h` | base | `BinaryTree` | [8](08-tree.md#ch-8) |
| `tree/ChildListTree.h` | base | `ChildListTree` | [8](08-tree.md#ch-8) |
| `tree/CursorBinaryTree.h` | base | `CursorBinaryTree` | [8](08-tree.md#ch-8) |
| `tree/CursorTree.h` | base | `CursorTree` | [8](08-tree.md#ch-8) |
| `tree/FingerTreap.h` | base | `FingerTreap` | [8](08-tree.md#ch-8) |
| `tree/HashedTreap.h` | base | `HashedTreap` | [8](08-tree.md#ch-8) |
| `tree/JoinAlgorithms.h` | advanced | `AVLJoin`, `RedBlackJoin`, `WeightBalancedJoin`, `TreapJoin`, `JoinAlgorithms`, `TakeSecond`, `TakeFirst`, `Joinable` | [8](08-tree.md#ch-8) |
| `tree/JoinTree.h` | advanced | `AVLBalance`, `RedBlackBalance`, `WeightBalance`, `TreapBalance`, `NoAugmentation`, `SumAugmentation`, `MaxAugmentation`, `JoinTree`, `JoinAVLTree`, `JoinRedBlackTree`, `WeightBalancedTree`, `JoinTreap`, `AugmentedMap` | [8](08-tree.md#ch-8) |
| `tree/KeptTree.h` (since 0.2.0) | advanced | `KeptTree` | [8](08-tree.md#ch-8) |
| `tree/LeftLeaningRedBlackTree.h` | base | `LeftLeaningRedBlackTree` | [8](08-tree.md#ch-8) |
| `tree/LinkCutTree.h` | advanced | `LinkCutTree` | [8](08-tree.md#ch-8) |
| `tree/MaterializedAggregate.h` | advanced | `MaterializedAggregate` | [8](08-tree.md#ch-8) |
| `tree/MeasuredSearchTree.h` | base | `MeasuredSearchTree` | [8](08-tree.md#ch-8) |
| `tree/ParentTree.h` | base | `ParentTree` | [8](08-tree.md#ch-8) |
| `tree/PartialRebuildingTree.h` | base | `PartialRebuildingTree`, `WeightRebuildTree`, `CountdownTree`, `DynamiteTree` | [8](08-tree.md#ch-8) |
| `tree/PreorderArrayTree.h` | base | `PreorderArrayTree` | [8](08-tree.md#ch-8) |
| `tree/RandomizedSearchTree.h` | base | `RandomizedSearchTree` | [8](08-tree.md#ch-8) |
| `tree/ScapegoatTree.h` | base | `ScapegoatTree` | [8](08-tree.md#ch-8) |
| `tree/SearchTree.h` | base | `NotJoinable`, `SearchTree`, `BinarySearchTree`, `RedBlackTree` | [8](08-tree.md#ch-8) |
| `tree/SplayTree.h` | advanced | `SplayTree` | [8](08-tree.md#ch-8) |
| `tree/ThreadedTree.h` | base | `ThreadedTree` | [8](08-tree.md#ch-8) |
| `tree/Treap.h` | base | `Treap` | [8](08-tree.md#ch-8) |
| `tree/Tree.h` | base | `Tree` | [8](08-tree.md#ch-8) |
| `priority/BucketQueue.h` | advanced | `BucketQueue`, `BucketHeap`, `LargestSecondKey`, `LeastSecondKey` | [9](09-priority.md#ch-9) |
| `priority/DaryHeap.h` | advanced | `DaryHeap` | [9](09-priority.md#ch-9) |
| `priority/DialQueue.h` | advanced | `DialQueue` | [9](09-priority.md#ch-9) |
| `priority/FibonacciHeapPriorityQueue.h` | base | `FibonacciHeapPriorityQueue` | [9](09-priority.md#ch-9) |
| `priority/HeapPriorityQueue.h` | base | `HeapPriorityQueue` | [9](09-priority.md#ch-9) |
| `priority/IndexedDaryHeap.h` | advanced | `IndexedDaryHeap` | [9](09-priority.md#ch-9) |
| `priority/IndexedHeapPair.h` | advanced | `KeyIsBound`, `IndexedHeapPair`, `SlotHeapPair` | [9](09-priority.md#ch-9) |
| `priority/KeyShift.h` (since 0.2.0) | advanced | `NoShift`, `ShiftKeys` | [9](09-priority.md#ch-9) |
| `priority/LinkedHeapPriorityQueue.h` | advanced | `LinkedHeapPriorityQueue` | [9](09-priority.md#ch-9) |
| `priority/ListPriorityQueue.h` | base | `ListPriorityQueue` | [9](09-priority.md#ch-9) |
| `priority/LoserTree.h` | base | `LoserTree` | [9](09-priority.md#ch-9) |
| `priority/MeldableHeap.h` | base | `MeldableHeap` | [9](09-priority.md#ch-9) |
| `priority/MinMaxHeap.h` | advanced | `MinMaxHeap`, `IntervalHeap` | [9](09-priority.md#ch-9) |
| `priority/MultiwayMerge.h` | advanced | `FlatLoserTree` | [9](09-priority.md#ch-9) |
| `priority/PairingHeap.h` | advanced | `PairingHeap`, `IntrusivePairingHeap` | [9](09-priority.md#ch-9) |
| `priority/RadixHeap.h` | advanced | `RadixHeap` | [9](09-priority.md#ch-9) |
| `priority/SequenceHeap.h` | advanced | `SequenceHeap` | [9](09-priority.md#ch-9) |
| `priority/TreePriorityQueue.h` | base | `TreePriorityQueue` | [9](09-priority.md#ch-9) |
| `priority/WorkingSetHeap.h` (since 0.2.0) | advanced | `WorkingSetHeap` | [9](09-priority.md#ch-9) |
| `set/BinaryFuseFilter.h` | advanced | `BinaryFuseFilter` | [10](10-set.md#ch-10) |
| `set/BlockedBloomFilter.h` | advanced | `BlockedBloomFilter` | [10](10-set.md#ch-10) |
| `set/BloomFilter.h` | base | `BloomFilter` | [10](10-set.md#ch-10) |
| `set/BloomVariants.h` | base | `SpectralBloomFilter`, `PartitionedBloomFilter` | [10](10-set.md#ch-10) |
| `set/BoolSet.h` | base | `BoolSet`, `FixedBoolSet` | [10](10-set.md#ch-10) |
| `set/CountingQuotientFilter.h` (since 0.2.0) | advanced | `CountingQuotientFilter` | [10](10-set.md#ch-10) |
| `set/CuckooFilter.h` | advanced | `CuckooFilter` | [10](10-set.md#ch-10) |
| `set/DictionarySet.h` | base | `DictionarySet`, `ChainedHashSet`, `OpenHashSet`, `TreeSet` | [10](10-set.md#ch-10) |
| `set/GrafiteFilter.h` | advanced | `GrafiteFilter`, `BucketingFilter` | [10](10-set.md#ch-10) |
| `set/HashMultiset.h` | base | `HashMultiset` | [10](10-set.md#ch-10) |
| `set/LinkedHashSet.h` | base | `LinkedHashSet` | [10](10-set.md#ch-10) |
| `set/ListSet.h` | base | `ListSet` | [10](10-set.md#ch-10) |
| `set/MementoFilter.h` (since 0.2.0) | advanced | `MementoFilter` | [10](10-set.md#ch-10) |
| `set/PrefixFilter.h` | advanced | `PrefixFilter` (deprecated since 0.2.0) | [10](10-set.md#ch-10) |
| `set/RibbonFilter.h` | advanced | `RibbonFilter` | [10](10-set.md#ch-10) |
| `set/RoaringBitmap.h` | advanced | `BasicRoaringBitmap`, `RoaringBitmap` | [10](10-set.md#ch-10) |
| `set/SortedIntersection.h` | base | `PermutedBuckets` | [10](10-set.md#ch-10) |
| `set/SortedListSet.h` | base | `SortedListSet` | [10](10-set.md#ch-10) |
| `set/SpaceEfficientSortedSet.h` | base | `SpaceEfficientSortedSet` | [10](10-set.md#ch-10) |
| `set/UltraLogLog.h` (since 0.2.0) | advanced | `UltraLogLog` | [10](10-set.md#ch-10) |
| `set/VectorQuotientFilter.h` (since 0.2.0) | advanced | `VectorQuotientFilter` | [10](10-set.md#ch-10) |
| `mfset/ListMFSet.h` | base | `ListMFSet` | [11](11-mfset.md#ch-11) |
| `mfset/MFSet.h` | base | `MFSet` | [11](11-mfset.md#ch-11) |
| `mfset/RemUnionFind.h` | advanced | `RemUnionFind` | [11](11-mfset.md#ch-11) |
| `mfset/RollbackUnionFind.h` | advanced | `RollbackUnionFind`, `ConnectivityOp` | [11](11-mfset.md#ch-11) |
| `mfset/UnionFind.h` | advanced | `DisjointSets`, `UnionFind` | [11](11-mfset.md#ch-11) |
| `sort/QuicksortAdversary.h` | advanced | `QuicksortAdversary` | [12](12-sort.md#ch-12) |
| `algorithm/MasterTheorem.h` | base | `Growth` | [13](13-algorithm.md#ch-13) |
| `algorithm/MaximumSegments.h` | base | `Segment` | [13](13-algorithm.md#ch-13) |
| `optimization/GridPaths.h` | base | `GridSquare` | [13](13-algorithm.md#ch-13) |
| `optimization/OptimalSearchTree.h` | base | `OptimalSearchTree` | [13](13-algorithm.md#ch-13) |
| `optimization/WeightedIntervals.h` | base | `WeightedInterval` | [13](13-algorithm.md#ch-13) |
| `graph/AllPairsShortestPaths.h` | base | `AllPairs` | [14](14-graph.md#ch-14) |
| `graph/ArrayGraph.h` | base | `ArrayGraph` | [14](14-graph.md#ch-14) |
| `graph/Assignment.h` | advanced | `Assignment` | [14](14-graph.md#ch-14) |
| `graph/Biconnectivity.h` (since 0.2.0) | advanced | `BiconnectedComponents`, `BlockCutTree` | [14](14-graph.md#ch-14) |
| `graph/Graph.h` | base | `GraphNodes`, `NoCounts` | [14](14-graph.md#ch-14) |
| `graph/GraphBuilder.h` | advanced | `GraphBuilder` | [14](14-graph.md#ch-14) |
| `graph/GridGraph.h` | advanced | `GridGraph` | [14](14-graph.md#ch-14) |
| `graph/IncidenceGraph.h` | base | `IncidenceGraph` | [14](14-graph.md#ch-14) |
| `graph/ListGraph.h` | base | `ListGraph` | [14](14-graph.md#ch-14) |
| `graph/MatrixGraph.h` | base | `MatrixGraph` | [14](14-graph.md#ch-14) |
| `graph/MaxFlow.h` | base | `FlowNetwork`, `BoundedEdge` | [14](14-graph.md#ch-14) |
| `graph/MinimumSpanningTree.h` | base | `WeightedEdge`, `MergeCounts` | [14](14-graph.md#ch-14) |
| `graph/Observable.h` | advanced | `NodeKey`, `NodeInserted`, `NodeDeleted`, `EdgeInserted`, `EdgeDeleted`, `WeightChanged`, `ArcRaised`, `ArcLowered`, `GraphEvents`, `ObservedGraph`, `Observable`, `NotifyFrom` | [14](14-graph.md#ch-14) |
| `graph/PackedGraph.h` (since 0.2.0) | advanced | `PackedGraph` | [14](14-graph.md#ch-14) |
| `graph/PerfectMatching.h` (since 0.2.0) | advanced | `BlossomVOptions`, `PerfectMatchingResult` | [14](14-graph.md#ch-14) |
| `graph/PointerGraph.h` | advanced | `PointerGraph` | [14](14-graph.md#ch-14) |
| `graph/Reoptimization.h` | advanced | `EventQueue`, `ShortestPathsObserver`, `SpanningForestObserver`, `AugmentEngine`, `MaxFlowObserver`, `AssignmentObserver` | [14](14-graph.md#ch-14) |
| `graph/ShortestPaths.h` | base | `ShortestPathTree`, `FrontierCounts`, `PriorityFrontier`, `QueueFrontier`, `StackFrontier`, `DequeFrontier` | [14](14-graph.md#ch-14) |
| `graph/StaticGraph.h` | advanced | `WeightedArc`, `StaticGraph` | [14](14-graph.md#ch-14) |
| `graph/Visit.h` | base | `VisitCounts`, `DfsSchema` | [14](14-graph.md#ch-14) |
| `interop/Csr.h` | interop | `CsrInput`, `Partition` | [14](14-graph.md#ch-14) |
| `interop/graphblas/GraphBLAS.h` | interop | `Matrix` | [14](14-graph.md#ch-14) |
| `interop/kahip/KaHIP.h` | interop | `Options`, `Input` | [14](14-graph.md#ch-14) |
| `interop/lemon/Digraphs.h` | interop | `StaticDigraphBase`, `StaticDigraphView`, `GraphView` | [14](14-graph.md#ch-14) |
| `interop/lemon/Heaps.h` | interop | `CmpKey`, `DaryHeap`, `MonotoneHeap` | [14](14-graph.md#ch-14) |
| `interop/lemon/Maps.h` | interop | `DenseMap`, `IndexMap`, `ObservedMap` | [14](14-graph.md#ch-14) |
| `interop/lemon/Observers.h` | interop | `Ends`, `LemonTap`, `LemonMirror` | [14](14-graph.md#ch-14) |
| `interop/lemon/Warm.h` | interop | `PreflowEngine`, `NetworkSimplexAssignment`, `MinCostFlowObserver` | [14](14-graph.md#ch-14) |
| `interop/metis/Metis.h` | interop | `Options`, `Input` | [14](14-graph.md#ch-14) |
| `interop/networkit/NetworKit.h` | interop | `NetworKitMirror` | [14](14-graph.md#ch-14) |
| `string/AhoCorasick.h` | advanced | `AhoCorasick` | [15](15-string.md#ch-15) |
| `string/FrontCoding.h` | base | `FrontCodedDictionary` | [15](15-string.md#ch-15) |
| `string/LongestCommonExtension.h` | advanced | `LceIndex` | [15](15-string.md#ch-15) |
| `string/MultiSearch.h` | advanced | `MultiSearcher` | [15](15-string.md#ch-15) |
| `string/Palindromes.h` | base | `Eertree` | [15](15-string.md#ch-15) |
| `string/PrefixSearch.h` | base | `BinnedSearch`, `BinnedStringSearch` | [15](15-string.md#ch-15) |
| `string/RearCoding.h` | base | `RearCodedDictionary` | [15](15-string.md#ch-15) |
| `string/StringSearch.h` | advanced | `StringSearcher` | [15](15-string.md#ch-15) |
| `string/SuffixApplications.h` | base | `CopyPhrase` | [15](15-string.md#ch-15) |
| `string/SuffixArray.h` | base | `SuffixArray` | [15](15-string.md#ch-15) |
| `string/SuffixAutomaton.h` | advanced | `SuffixAutomaton` | [15](15-string.md#ch-15) |
| `string/SuffixTree.h` | base | `SuffixTree` | [15](15-string.md#ch-15) |
| `geometry/ConvexHull.h` | base | `Point` | [16](16-geometry.md#ch-16) |
| `geometry/IntervalTree.h` | advanced | `IntervalTree` | [16](16-geometry.md#ch-16) |
| `geometry/RangeTree.h` | advanced | `RangeTree` | [16](16-geometry.md#ch-16) |
| `numeric/BigInteger.h` | base | `BigInteger` | [17](17-numeric.md#ch-17) |
| `numeric/Combinatorics.h` | base | `FibonacciCache` | [17](17-numeric.md#ch-17) |
| `numeric/CsrMatrix.h` | advanced | `BasicCsrMatrix`, `CsrMatrix` | [17](17-numeric.md#ch-17) |
| `numeric/DenseMatrix.h` | advanced | `DenseMatrix` | [17](17-numeric.md#ch-17) |
| `numeric/DynamicCsr.h` | advanced | `DynamicCsr`, `DynamicCsc` | [17](17-numeric.md#ch-17) |
| `numeric/NumberTheory.h` | base | `Montgomery64` | [17](17-numeric.md#ch-17) |
| `numeric/RSA.h` | base | `RsaKey` | [17](17-numeric.md#ch-17) |
| `numeric/RandomGenerators.h` | advanced | `Xoshiro256T`, `WyRand`, `PhiloxT`, `AliasTable`, `Xoshiro256`, `Xoshiro256StarStar`, `Philox4x32`, `Philox4x64` | [17](17-numeric.md#ch-17) |
| `numeric/RandomNumbers.h` | base | `LinearCongruential`, `LinearCongruentialT`, `MinStd`, `Mmix` | [17](17-numeric.md#ch-17) |
| `numeric/Rational.h` | base | `Rational` | [17](17-numeric.md#ch-17) |
| `numeric/SellMatrix.h` | advanced | `SellMatrix` | [17](17-numeric.md#ch-17) |
| `numeric/SparseAssembly.h` | advanced | `AssemblyWorkspace` | [17](17-numeric.md#ch-17) |
| `numeric/SparseMatrix.h` | base | `SparseMatrix` | [17](17-numeric.md#ch-17) |
| `backtrack/DancingLinks.h` | base | `ExactCover` | [19](19-backtrack.md#ch-19) |
| `backtrack/FastExactCover.h` | advanced | `FastExactCover` | [19](19-backtrack.md#ch-19) |
| `backtrack/SatSolvers.h` | base | `BasicCdcl`, `Cdcl` | [19](19-backtrack.md#ch-19) |
| `complexity/Domino.h` | base | `Tile` | [20](20-complexity.md#ch-20) |
| `complexity/Nondeterminism.h` | base | `Chooser` | [20](20-complexity.md#ch-20) |
| `intractable/Heuristics.h` | base | `Buckets` | [20](20-complexity.md#ch-20) |
| `intractable/Pseudopolynomial.h` | base | `Piece` | [20](20-complexity.md#ch-20) |
| `compression/ArithmeticCoding.h` | base | `RangeEncoder`, `RangeDecoder` | [21](21-compression.md#ch-21) |
| `compression/BurrowsWheeler.h` | base | `BWT` | [21](21-compression.md#ch-21) |
| `compression/CanonicalHuffman.h` | base | `CanonicalHuffman` | [21](21-compression.md#ch-21) |
| `compression/DirectAccessCodes.h` | advanced | `DirectAccessCodes` | [21](21-compression.md#ch-21) |
| `compression/FMIndex.h` | base | `BasicFMIndex`, `FMIndex`, `WideFMIndex` | [21](21-compression.md#ch-21) |
| `compression/FSST.h` (since 0.2.0) | advanced | `FSSTTable`, `FSSTColumn` | [21](21-compression.md#ch-21) |
| `compression/HuffmanFMIndex.h` | advanced | `HuffmanFMIndex` | [21](21-compression.md#ch-21) |
| `compression/IntegerCodes.h` | base | `PForDeltaBlock` | [21](21-compression.md#ch-21) |
| `compression/LZBicriteria.h` (since 0.2.0) | advanced | `LZBicriteriaModel`, `LZBicriteriaPhrase`, `LZBicriteriaParse` | [21](21-compression.md#ch-21) |
| `compression/LempelZiv.h` | base | `LZ77Phrase`, `LZSSPhrase`, `LZ78Phrase` | [21](21-compression.md#ch-21) |
| `compression/MoveRIndex.h` | advanced | `MoveRIndex` | [21](21-compression.md#ch-21) |
| `compression/PPM.h` | base | `PPMModel` | [21](21-compression.md#ch-21) |
| `compression/PackedBits.h` | core | `PackedBitWriter`, `PackedBitReader` | [21](21-compression.md#ch-21) |
| `compression/RIndex.h` | advanced | `RIndex` | [21](21-compression.md#ch-21) |
| `interop/arrow/Arrow.h` | interop | `ArrowColumn` | [22](22-succinct.md#ch-22) |
| `succinct/BPTree.h` | base | `BPTree` | [22](22-succinct.md#ch-22) |
| `succinct/BVGraph.h` | base | `BVGraph` | [22](22-succinct.md#ch-22) |
| `succinct/BalancedParentheses.h` | base | `BalancedParentheses` | [22](22-succinct.md#ch-22) |
| `succinct/BitStream.h` | base | `BitWriter`, `BitReader` | [22](22-succinct.md#ch-22) |
| `succinct/BitVector.h` | base | `SubscriptIterator`, `BitVector` | [22](22-succinct.md#ch-22) |
| `succinct/CompactRankSelect.h` | advanced | `CompactRankSelect` | [22](22-succinct.md#ch-22) |
| `succinct/EliasFano.h` | base | `BasicEliasFano`, `EliasFano`, `LazyEliasFano`, `WideEliasFano`, `SelectEliasFano` | [22](22-succinct.md#ch-22) |
| `succinct/EliasFanoGraph.h` | base | `EliasFanoGraph` | [22](22-succinct.md#ch-22) |
| `succinct/HuffmanWaveletTree.h` | base | `HuffmanWaveletTree` | [22](22-succinct.md#ch-22) |
| `succinct/InterleavedRankSelect.h` | advanced | `InterleavedRankSelect` | [22](22-succinct.md#ch-22) |
| `succinct/JacobsonTree.h` | base | `JacobsonTree` | [22](22-succinct.md#ch-22) |
| `succinct/K2Tree.h` | base | `K2Tree` | [22](22-succinct.md#ch-22) |
| `succinct/LAVector.h` | advanced | `LAVector` | [22](22-succinct.md#ch-22) |
| `succinct/LoudsTree.h` | base | `LoudsTree` | [22](22-succinct.md#ch-22) |
| `succinct/MoveStructure.h` | advanced | `MoveStructure` | [22](22-succinct.md#ch-22) |
| `succinct/PackedArray.h` | advanced | `PackedArray`, `BasicTritArray`, `TritArray` | [22](22-succinct.md#ch-22) |
| `succinct/PartitionedEliasFano.h` | advanced | `PartitionedEliasFano` | [22](22-succinct.md#ch-22) |
| `succinct/RRRBitVector.h` | advanced | `RRRBitVector` | [22](22-succinct.md#ch-22) |
| `succinct/RankSelect.h` | base | `RankSelectOptions`, `BasicRankSelect`, `RankSelect`, `LazyRankSelect` | [22](22-succinct.md#ch-22) |
| `succinct/SelectDirectory.h` (since 0.2.0) | advanced | `SelectDirectory` | [22](22-succinct.md#ch-22) |
| `succinct/TinyRankSelect.h` (since 0.2.0) | advanced | `BasicTinyRankSelect` (deprecated since 0.2.0), `TinyRankSelect` (deprecated since 0.2.0) | [22](22-succinct.md#ch-22) |
| `succinct/WaveletMatrix.h` | advanced | `WaveletMatrix` | [22](22-succinct.md#ch-22) |
| `external/BlockBTree.h` | base | `BlockBTree` | [23](23-external.md#ch-23) |
| `external/BlockStore.h` | base | `BlockStore` | [23](23-external.md#ch-23) |
| `external/MappedFile.h` | core | `PersistError`, `MappedFile`, `MappableAllocator` | [23](23-external.md#ch-23) |
| `external/Persistence.h` | core | `PersistField`, `PersistWriter`, `PersistReader` | [23](23-external.md#ch-23) |
| `external/RecordFile.h` | core | `RecordFile`, `RecordWriter`, `TempDirectory` | [23](23-external.md#ch-23) |
| `external/TwoLevelMemory.h` | base | `TwoLevelMemory`, `MemoryLease`, `DiskFile`, `DiskReader`, `DiskWriter` | [23](23-external.md#ch-23) |
| `concurrent/Backoff.h` | advanced | `Backoff` | [24](24-concurrent.md#ch-24) |
| `concurrent/ConcurrentBTreeMap.h` (since 0.2.0) | advanced | `ConcurrentBTreeMap` | [24](24-concurrent.md#ch-24) |
| `concurrent/ConcurrentCuckooTable.h` | advanced | `ConcurrentCuckooTable` | [24](24-concurrent.md#ch-24) |
| `concurrent/ConcurrentFlatTable.h` | advanced | `ConcurrentFlatTable`, `ZeroingClear`, `EpochClear` | [24](24-concurrent.md#ch-24) |
| `concurrent/ConcurrentParetoMap.h` (since 0.2.0) | advanced | `ConcurrentParetoMap` | [24](24-concurrent.md#ch-24) |
| `concurrent/ConcurrentUnionFind.h` | advanced | `ConcurrentUnionFind` | [24](24-concurrent.md#ch-24) |
| `concurrent/DepthPool.h` (since 0.2.0) | advanced | `DepthPool` | [24](24-concurrent.md#ch-24) |
| `concurrent/EpochReclaim.h` (since 0.2.0) | advanced | `EpochDomain`, `FraserEpochs` | [24](24-concurrent.md#ch-24) |
| `concurrent/EventCount.h` | advanced | `EventCount` | [24](24-concurrent.md#ch-24) |
| `concurrent/HazardPointer.h` (since 0.2.0) | advanced | `HazardDomain`, `hazard_pointer`, `hazard_pointer_obj_base`, `HazardPointers` | [24](24-concurrent.md#ch-24) |
| `concurrent/Incumbent.h` (since 0.2.0) | advanced | `Incumbent` | [24](24-concurrent.md#ch-24) |
| `concurrent/LockFreePriorityQueue.h` | advanced | `LockFreePriorityQueue` | [24](24-concurrent.md#ch-24) |
| `concurrent/LockFreeQueue.h` (since 0.2.0) | advanced | `LockFreeQueue` | [24](24-concurrent.md#ch-24) |
| `concurrent/LockFreeStack.h` (since 0.2.0) | advanced | `LockFreeStack` | [24](24-concurrent.md#ch-24) |
| `concurrent/MPMCQueue.h` | advanced | `MPMCQueue` | [24](24-concurrent.md#ch-24) |
| `concurrent/MPSCInbox.h` | advanced | `MPSCInbox`, `OrderedMPSCInbox` | [24](24-concurrent.md#ch-24) |
| `concurrent/MPSCQueue.h` | advanced | `MPSCQueue` | [24](24-concurrent.md#ch-24) |
| `concurrent/MinBoard.h` | advanced | `MinBoard` | [24](24-concurrent.md#ch-24) |
| `concurrent/MultiQueue.h` | advanced | `MultiQueue`, `MultiQueueHeap` | [24](24-concurrent.md#ch-24) |
| `concurrent/PendingCounter.h` (since 0.2.0) | advanced | `PendingCounter` | [24](24-concurrent.md#ch-24) |
| `concurrent/Reclaim.h` (since 0.2.0) | advanced | `Retirable` | [24](24-concurrent.md#ch-24) |
| `concurrent/SPSCQueue.h` | advanced | `SPSCQueue`, `SegmentedSPSCQueue` | [24](24-concurrent.md#ch-24) |
| `concurrent/SingleWriterFlatTable.h` | advanced | `SingleWriterFlatTable` | [24](24-concurrent.md#ch-24) |
| `concurrent/SpinBarrier.h` (since 0.2.0) | advanced | `NoCompletion`, `SpinBarrier` | [24](24-concurrent.md#ch-24) |
| `concurrent/StealRequests.h` (since 0.2.0) | advanced | `StealRequests` | [24](24-concurrent.md#ch-24) |
| `concurrent/StealablePriorityQueue.h` | advanced | `StealablePriorityQueue`, `StealingFrontier` | [24](24-concurrent.md#ch-24) |
| `concurrent/StealableRanges.h` (since 0.2.0) | advanced | `StealableRanges` | [24](24-concurrent.md#ch-24) |
| `concurrent/WorkPool.h` (since 0.2.0) | advanced | `SharedWorkPool` | [24](24-concurrent.md#ch-24) |
| `concurrent/WorkStealingDeque.h` | advanced | `WorkStealingDeque` | [24](24-concurrent.md#ch-24) |
| `parallel/Channels.h` | advanced | `ChannelPort`, `LockedChannels`, `InboxChannels`, `LaneChannels`, `Doorbell`, `NoDoorbell`, `FixedRing`, `SegmentedRing`, `MeshChannels`, `ChannelsOf` | [25](25-parallel.md#ch-25) |
| `interop/parallel/KokkosExecutor.h` | interop | `KokkosExecutor` | [25](25-parallel.md#ch-25) |
| `interop/parallel/SenderExecutor.h` | interop | `SenderExecutor` | [25](25-parallel.md#ch-25) |
| `interop/parallel/StdParExecutor.h` | interop | `StdParExecutor` | [25](25-parallel.md#ch-25) |
| `interop/parallel/TaskflowExecutor.h` | interop | `TaskflowExecutor` | [25](25-parallel.md#ch-25) |
| `parallel/ContextExecutor.h` (since 0.2.0) | advanced | `ContextHooks`, `ContextExecutor` | [25](25-parallel.md#ch-25) |
| `parallel/Executor.h` | core | `exact_associative`, `ContextScope`, `IsolationScope`, `Sequential` | [25](25-parallel.md#ch-25) |
| `parallel/FastFlowExecutor.h` | advanced | `FastFlowLock`, `FastFlowExecutor` | [25](25-parallel.md#ch-25) |
| `parallel/Mailbox.h` | advanced | `Mailbox`, `NoCoalescing`, `CoalesceBy`, `Unordered`, `OrderBy` | [25](25-parallel.md#ch-25) |
| `parallel/OpenMPExecutor.h` | advanced | `OpenMPLock`, `OpenMPExecutor` | [25](25-parallel.md#ch-25) |
| `parallel/SpeculativeFor.h` | advanced | `Reservation`, `SpeculativeCounts` | [25](25-parallel.md#ch-25) |
| `parallel/TBBExecutor.h` | advanced | `TBBExecutor` | [25](25-parallel.md#ch-25) |
| `parallel/Termination.h` (since 0.2.0) | advanced | `SharedDeficit`, `Waves` | [25](25-parallel.md#ch-25) |
| `parallel/ThreadPool.h` | advanced | `ThreadPool` | [25](25-parallel.md#ch-25) |
| `distributed/MPIExecutor.h` | advanced | `MPIEnvironment`, `MPIExecutor`, `DistributedMin` | [26](26-distributed.md#ch-26) |
| `distributed/BoostMPI.h` | interop | `BoostMPICodec` | [26](26-distributed.md#ch-26) |
| `distributed/MPIMailbox.h` | advanced | `MPICodec`, `MPIByteMailbox`, `MPIMailbox` | [26](26-distributed.md#ch-26) |

<span id="tab-1-6"></span>**Table 1.6.** The headers that declare functions
only, by chapter.

| Chapter | Headers of functions |
|-----|-----------------------------------------------|
| [1](01-introduction.md#ch-1) | `ADT.h`, `Abi.h`, `Portable.h`, `Runtime.h` (since 0.2.0), `Simd.h`, `SimdInline.h`, `interop/boost/Heap.h`, `interop/boost/Iterator.h` |
| [2](02-sequence.md#ch-2) | `sequence/IndexedList.h`, `sequence/ListSort.h`, `sequence/Rearrangements.h`, `sequence/SequenceAlgorithms.h` |
| [3](03-stack.md#ch-3) | `stack/Expressions.h`, `stack/StackAlgorithms.h` |
| [4](04-queue.md#ch-4) | `queue/QueueAlgorithms.h` |
| [5](05-memory.md#ch-5) | `memory/AllocatorAware.h`, `memory/PageHeap.h` |
| [6](06-search.md#ch-6) | `search/BinarySearch.h`, `search/CountLess.h`, `search/InterpolationSearch.h`, `search/KnuthSearches.h`, `search/LocalOptima.h`, `search/Minimum.h`, `search/MonotoneSearch.h`, `search/NthElement.h`, `search/Selection.h`, `search/SortedSearches.h` |
| [7](07-dictionary.md#ch-7) | `dictionary/HashFunctions.h`, `dictionary/TableSize.h` |
| [8](08-tree.md#ch-8) | `tree/BinaryTreeAlgorithms.h`, `tree/ExpressionTree.h`, `tree/HeapByInsertion.h` |
| [9](09-priority.md#ch-9) | `priority/OrderKey.h`, `priority/PriorityQueue.h`, `priority/QueueCustomization.h` |
| [10](10-set.md#ch-10) | `interop/croaring/CRoaring.h`, `parallel/ParallelSketch.h` (since 0.2.0), `set/SetOperations.h`, `set/VectorIntersection.h` |
| [12](12-sort.md#ch-12) | `sort/CountingSort.h`, `sort/EngineeredQuickSorts.h`, `sort/ExchangeSorts.h`, `sort/ExternalSort.h`, `sort/Heapsort.h`, `sort/InsertionSort.h`, `sort/KnuthSorts.h`, `sort/LearnedSort.h`, `sort/MergeSort.h`, `sort/MultikeyQuickSort.h`, `sort/PdqSort.h`, `sort/PigeonholeSort.h`, `sort/QuickSort.h`, `sort/RadixSort.h`, `sort/RunSorts.h`, `sort/SampleSort.h`, `sort/SelectionSort.h`, `sort/ShellSort.h`, `sort/Sort.h`, `sort/Sorted.h`, `sort/SortingNetworks.h`, `sort/StrandSort.h`, `sort/StringSort.h`, `sort/TreeSort.h`, `sort/VectorQuickSort.h` |
| [13](13-algorithm.md#ch-13) | `algorithm/AkraBazzi.h`, `algorithm/BinaryCounter.h`, `algorithm/Hanoi.h`, `algorithm/MonteCarlo.h`, `algorithm/Paradigms.h`, `algorithm/SequenceQueries.h`, `algorithm/Subsequences.h`, `optimization/CoinChange.h`, `optimization/CoinGame.h`, `optimization/FractionalKnapsack.h`, `optimization/HouseProblems.h`, `optimization/IntervalCover.h`, `optimization/Intervals.h`, `optimization/Knapsack.h`, `optimization/KnapsackVariants.h`, `optimization/LinearPartition.h`, `optimization/SequenceProblems.h`, `optimization/ShortestJobFirst.h`, `optimization/StockTrading.h` |
| [14](14-graph.md#ch-14) | `graph/BlossomMatching.h`, `graph/EulerianCycle.h`, `graph/FlowApplications.h`, `graph/Grid.h`, `graph/Matching.h`, `graph/Paths.h`, `graph/Properties.h`, `graph/PushRelabel.h`, `graph/StrongComponents.h`, `interop/lemon/Parallel.h` |
| [15](15-string.md#ch-15) | `string/Alignment.h`, `string/Anagrams.h`, `string/ApproximateMatching.h`, `string/EditDistance.h`, `string/Huffman.h`, `string/LongestCommonSubsequence.h`, `string/Lyndon.h`, `string/Parentheses.h`, `string/Segmentations.h`, `string/StringBreaking.h`, `string/StringMatching.h`, `string/SubsequenceProblems.h`, `string/SuffixSorting.h`, `string/WordBreak.h` |
| [16](16-geometry.md#ch-16) | `geometry/ClosestPair.h` |
| [17](17-numeric.md#ch-17) | `interop/eigen/Eigen.h`, `numeric/BinaryInteger.h`, `numeric/Catalan.h`, `numeric/Matrix.h`, `numeric/MatrixChain.h`, `numeric/Polynomial.h`, `numeric/RandomSampling.h` |
| [18](18-combinatorial.md#ch-18) | `combinatorial/Bitwise.h`, `combinatorial/FastBitwise.h`, `combinatorial/FastGeneration.h`, `combinatorial/Generation.h` |
| [19](19-backtrack.md#ch-19) | `backtrack/Anagrams.h`, `backtrack/Enumeration.h`, `backtrack/KnightTour.h`, `backtrack/NQueens.h`, `backtrack/Sudoku.h` |
| [20](20-complexity.md#ch-20) | `complexity/EasyCases.h`, `complexity/Problems.h`, `complexity/Reductions.h`, `intractable/Approximation.h`, `intractable/BranchAndBound.h`, `intractable/FifteenPuzzle.h` |
| [21](21-compression.md#ch-21) | `compression/ALP.h` (since 0.2.0), `compression/BinaryPacking.h`, `compression/Entropy.h`, `compression/FastLanes.h` (since 0.2.0), `compression/HuffmanCoder.h`, `compression/LZ77Linear.h`, `compression/Rans.h`, `compression/StreamVByte.h`, `compression/Tans.h` |
| [22](22-succinct.md#ch-22) | `interop/sdsl/Sdsl.h` |
| [23](23-external.md#ch-23) | `external/ExternalSorting.h`, `external/ListRanking.h`, `interop/cereal/Cereal.h` |
| [24](24-concurrent.md#ch-24) | `concurrent/AtomicMinMax.h` (since 0.2.0) |
| [25](25-parallel.md#ch-25) | `parallel/Affinity.h`, `parallel/Farm.h`, `parallel/ParallelBiconnectivity.h` (since 0.2.0), `parallel/ParallelGraph.h`, `parallel/ParallelGreedy.h`, `parallel/ParallelMerge.h`, `parallel/ParallelNumeric.h`, `parallel/ParallelPrimitives.h` (since 0.2.0), `parallel/ParallelShortestPaths.h`, `parallel/ParallelSort.h`, `parallel/ParallelText.h`, `parallel/Scratch.h` |
| [26](26-distributed.md#ch-26) | `distributed/DistributedSort.h` |

<span id="tab-1-7"></span>**Table 1.7.** The names whose status differs from
that of the rest of the library: deprecated (to be removed in the next minor
release, with the name to use instead), on an engine (the engine of another
library behind the same interface, with the macro that chooses it), or frozen
(kept as they are, with the reference implementation for production use).

| Names | Header | Status | Instead, or the engine |
|-------------------|-------------------|------------------------|-------------------|
| `PrefixFilter` | `set/PrefixFilter.h` | deprecated since 0.2.0 | `CuckooFilter` ([§10.9](10-set.md#sec-10-9)) |
| `TinyRankSelect`, `BasicTinyRankSelect` | `succinct/TinyRankSelect.h` | deprecated since 0.2.0 | `CompactRankSelect` ([§22.4](22-succinct.md#sec-22-4)) |
| `kOptNeighbours()` | `intractable/Heuristics.h` | deprecated since 0.2.0 | `kOptNeighbors()` ([§20.9](20-complexity.md#sec-20-9)) |
| `RoaringBitmap` | `set/RoaringBitmap.h` | on an engine, with `ADS_ROARING_CROARING` = 1 (that of ADS by default) | CRoaring ([§10.5](10-set.md#sec-10-5)) |
| `BigInteger`, `Rational` | `numeric/BigInteger.h`, `numeric/Rational.h` | on an engine, with `ADS_WITH_GMP` (by default where GMP is found) | GMP ([§C.5](C-libraries.md#sec-C-5)) |
| `gemm()` | `numeric/DenseMatrix.h` | on an engine, with `ADS_WITH_BLAS` (by default where a CBLAS is found) | a CBLAS ([§C.6](C-libraries.md#sec-C-6)) |
| `huffmanCompress()`, `huffmanDecompress()` | `compression/HuffmanCoder.h` | frozen | huff0 of FiniteStateEntropy ([§21.3](21-compression.md#sec-21-3)) |
| `binaryPack()`, `patchedPack()` and their decoders | `compression/BinaryPacking.h` | frozen | FastPFor ([§21.8](21-compression.md#sec-21-8)) |
| `hazard_pointer`, `make_hazard_pointer()`, `hazard_pointer_obj_base` | `concurrent/HazardPointer.h` | to move onto the standard library once the compilers ship it | `std::hazard_pointer` of C++26 ([§24.14](24-concurrent.md#sec-24-14)) |

## 1.13 Typed modifications {#sec-1-13}

A structure often has dependents, i.e., objects derived from it that must
follow its changes (e.g., an index of its items, an aggregate of their values,
or a certificate that a solution computed on it is still optimal). The pattern
Observer ([Gamma et al. 1994](Z-bibliography.md#ref-gamma1994)) lets the
structure inform them, and `Modification.h` (beyond the book) gives the form in
which a structure of ADS does it, at no cost when nobody listens. The
structures that tell their changes are among the sequences, the dictionaries,
the trees, the priority queues, the sets, the MFSETs, the graphs and the
concurrent and parallel structures; those of chapters 15, 21, 22, 23 and 26
(the strings, the compressed and the succinct structures, the external memory
and the distributed layer) tell none. We call
*event* the value by which a change is sent, an aggregate of one of the
templates of the namespace `ADS::mod`. An event carries the state before the
change as well as the state after it; hence, an observer that reads the events,
without reading the structure, stays correct whatever happens to the structure
later. The events of the item of handle $h$ are `Inserted< H , K , V >` and
`Erased< H , K , V >`, with its key and its value (none when `V` is `void`),
and `Changed< A , H , V >`, a change of its attribute `A` from `from` to `to`.
The aliases `Assigned` and `KeyChanged` stand for the attributes `Value` and
`Key`, while `Cost`, `Upper`, `Lower`, `Supply`, `Parent` (since 0.2.0; the
parent of a node in a forest, $-1$ at a root) or any other tag name the others.
We call *global*
the events of the structure as a whole, i.e., `Relocated`, `Permuted`,
`BulkInserted`, `BulkErased`, `Shifted< A , D >` (each value of `A` moved by
`delta`), `Replaced< A >`, `Cleared` and `Rebuilt`, the last of which means
that anything may have changed. Each template has a static mask `effects`, a
subset of `effect::grows`, `shrinks`, `up` and `down` in which a bit not set is
a guarantee (e.g., an insertion makes no value decrease). Also, the changes and
the shifts have `direction()`, the subset of `up` and `down` that the event has
at run time (an event with it models the concept `directed< E >`, since
0.2.0), and `effects( e )` (since 0.2.0) gives the effects of $e$, i.e., its
direction when it has one (checked at the level of the audits to be a subset of
the static mask) and the static mask otherwise; `inverse( e )` gives the event
that undoes $e$. The change `Changed< A , H , V , Dir >` (since 0.2.0) takes
its directions as its fourth
parameter, both by default, and its aliases `Raised< A , H , V >` and `Lowered<
A , H , V >` have one direction each as their static `effects`, so that a list
may tell a rise from a fall at compile time (as the costs of the arcs of an
incremental search need); the inverse of a rise is a fall, and the coalescing
composes a rise and a fall of one item into the change of the net direction, or
into nothing when the value comes back. A structure declares the events it
emits as a list, `using modifications = mod::list< ... >`.

An observer of a structure is any object with an `on( e )` for at least one of
its events. Its other parts are optional, and the subject finds them at
compile time by the design by introspection of Alexandrescu. They are
`on( s )` for a `std::span` of one kind, or of the variant of all the kinds,
which a batch prefers to the events one by one, and the group hooks
`group_begin()` (possibly with the versions before and after the batch) and
`group_end()`. Furthermore, an observer may have `prepare( e )`, which may
refuse a change before it is made, `audit( s )`, a check of the observer
against the structure $s$, and `mask()`, a filter of the kinds at run time.
An event is delivered after its change, in a batch and out of one alike
(since 0.2.0; before, an erasure outside a batch was told before the
removal): an erasure finds the item gone, as an insertion finds it there,
and the event carries the state before (the key and the value erased, the
value before a change) for an observer that needs it. Hence, an observer that
must read the structure as it was before a change does so in `prepare( e )`,
which every emitter calls before the change; the one exception is the bridge
to the observers of LEMON (cf. [§C.4](C-libraries.md#sec-C-4)), whose graphs
call their own observers before an erasure, and which therefore tells
`Erased` before it.
Each of these members is tested by a concept of the namespace `mod`:
`observes< O , E >` for `on( e )` on the event `E`, `observes_span< O , E >`
for `on( s )` on a span, `groups`, `refuses`, `auditable< O , S >`,
`masked< O >`, `lazy< O >` for an observer that queues the events and works at
its next `flush()`, and `counted< O >` for one that reports counts of its own
by `counts()`; `observer_of< O , L >` holds when $O$ observes at least one
event of the list $L$, and an event with an inverse (cf. `UndoLog` below)
satisfies `invertible< E >`. The kinds of an event, as seen by the coalescing
of a batch, are the values of the enumeration `mod::Role`, and
`mod::variant_t< L >` is the `std::variant` of the events of $L$, i.e., the
type `Event` of a subject and the type of the buffer of a batch. A subject
policy (`NoObservers`, `Static< O... >`, `Dynamic< L >` or `Both`) gives the
subject of a structure of the events $L$ as its member template `bind< L >`.
Two lists complete it, `requires_modifications`, of the events without which
the observer cannot work, and `depends_on`, of the static observers that must
precede it. An `on()` may also return `Keep::Detach` to leave with no
exception. We remark that a wrong attachment does not compile. This is the
case of an object with an `on()` for none of the events, of one that requires
an event the structure never emits, and of one whose `on()` of an erasure, a
clearing, a rebuilding or a replacement may throw, since an observer left half
updated by these could not be repaired.

The observers that listen are a parameter of the type of the structure, its
*subject policy* ([Alexandrescu
2001](Z-bibliography.md#ref-alexandrescu2001)), which takes one of four forms.
`NoObservers`, the default, is an empty member, and `Static< O... >` holds
references to the observers, which are called directly in the order of the
arguments. `Dynamic<>` holds the observers attached at run time by `attach()`,
each kept as a pointer together with the pointers to the functions that
restore its type, while `Both< Static< O... > , Dynamic<> >` combines the two
and calls the static ones first. The number that `attach()` gives a dynamic
observer is given again, after its `detach()` (or its `Keep::Detach`), to the
next observer attached, and the subject tells the observers attached in the
order of their attachment, through a list of their numbers (since 0.2.0;
before, a detached observer left an empty slot that every later event
visited). Hence, the slots are at most the observers attached at once, and an
event costs the observers attached when it is told, however many came and
went before (one per query or per node of a search, say). Before a mutator
builds the event, or reads
the old state that only the event needs, it tests `listened< E >`, a constant
of the subject, and then `wants< E >()`, i.e., whether someone wants $E$ now
and no mute is open, and it sends the event by `tell( e )` (since 0.2.0). The
subject keeps `emit( e )` as a synonym of `tell( e )`, and two weaker tests:
`live< E >()`, true when a static observer wants $E$ or one attached at run
time wants it and no mute is open (a mute clears the word of the kinds of the
latter, as told below, so that a structure may test it on its hot path), and
`heard< E >()`, true when someone wants $E$ whatever the mutes (the test of
`now()` below). Every subject (that of each policy, that of an inner block
and the member below) has these names, so that a structure is written alike
whatever it holds. With `NoObservers`, and with static observers that do not
want $E$, the first test is false at compile time; hence, the change is the
code of the plain structure. With `Dynamic<>` and nobody attached, the change
costs a load and a test of the union of the masks, since the path that sends
the event is a function out of line, `ADS_TOLD_PATH`. That function is never
inlined but, since 0.2.0, not marked cold either: `gnu::cold` makes GCC
compile it for size, and with one observer attached, a program that takes
that path at every change, an insertion and an erasure of a `DenseHashMap`
of $2 \cdot 10^5$ keys cost 767 instructions instead of 449 on the scalar
code, and 284 instead of 262 with Highway; the rare paths
(the failure of a contract, the deferred events of a batch) stay cold,
`ADS_COLD_PATH`. We check both claims with the script
`bench/zerocost.py`, by the instructions that callgrind counts and by the code
of the changes, compared byte for byte (a jump or a call by its target, an
instruction of the function or another function, since its bytes depend on
where the two lie in the object, and with no padding), while the benchmark
`modifications` of
[§B.1](B-benchmarks.md#sec-B-1) times one change under each policy, with none,
one and four observers, in batches and under a mute, against the plain
structure (a time that depends on the machine, and is therefore left to a
campaign on an idle one). `GridGraph` takes the subject as a parameter of its
own, for the changes of the costs of its cells
([§14.13.3](14-graph.md#sec-14-13-3)). A structure whose code cannot change
(e.g., one of another library) is wrapped instead, as `ObservedGraph` wraps
the graphs of the other libraries ([§14.13.1](14-graph.md#sec-14-13-1)), while
those of ADS tell their changes themselves; `JoinTree`, instead, tells
its changes from inside its mutators ([§8.12.7](08-tree.md#sec-8-12-7)).

A subject belongs to its structure, since the observers attached to it follow
that structure, and the subject of a policy that holds references can be
neither copied nor assigned. However, a structure that is copied, moved or
assigned as a value (e.g., the model of a problem, which a search may copy
before it changes it) needs a subject that follows one rule in all these
operations. Such a structure holds `SubjectMember< Policy , L >` (since 0.2.0;
with `ADS_NO_UNIQUE_ADDRESS`, as its last data member), which is the subject
itself
(a class derived from it) with the following rule. A copy or a move of the
structure has no observer; an assignment, by copy or by move, keeps the
observers of the target, which are told `Rebuilt` (when $L$ has it), since
anything may have changed; and the source of a move keeps its observers, which
are told `Rebuilt` likewise, since the move may have emptied it. Every
structure of ADS that tells its changes holds its subject in this way (since
0.2.0; before, several of them could not be copied with `Dynamic<>`, and an
assignment or a move told the observers nothing) (cf.
[§1.15](01-introduction.md#sec-1-15)), so that the rule is the same for all of
them; a structure that empties the source of a move explicitly (e.g., the
Roaring bitmap and the dense map) tells it `Cleared` instead. Its `wants< E
>()` is true if someone may want $E$ at compile time and, at run time, if
someone wants it (and no mute is open), also inside a batch, which collects
only the events that someone wants. Its `tell( e )` and `tell( e , undo )`
emit $e$, with no code when nobody may want $E$, and its `wants()` answers as
that of the subject; `subject()` gives the subject, for `attach()`, `batch()`
and `quiet()` on the structure ([Figure 1.9](01-introduction.md#fig-1-9)). A
policy whose subject needs its observers to be built (`Static< O... >` with
some $O$, and `Both` with such a static part) gives no copy and no move at
all, since the compiler had better refuse them than drop the static observers
in silence; the subject of an inner block (cf. `Relay` below) is copied and
moved as it is.

![Figure 1.9. A structure $m$ of three values that holds a `SubjectMember` of `Dynamic<>` with one observer $o$ attached (violet), its copy, whose member has no observer (orange), and the same structure with `NoObservers`, whose member, held with `ADS_NO_UNIQUE_ADDRESS`, takes no byte.](../figures/intro-member.svg){#fig-1-9}

<span id="prop-1-1"></span>**Proposition 1.1.** *Let $m$ hold a `SubjectMember<
Policy , L >` as its last data member, with a policy that is not bound to
other objects (`NoObservers`, `Static<>`, `Dynamic<>`, or `Both` with no
static observer). (i) A copy or a move of $m$ has no observer; an assignment
to $m$, by copy or by move, keeps its observers, and those that want `Rebuilt`
receive it after the members of $m$ have been assigned; the source of a move
keeps its observers, and those that want `Rebuilt` receive it after the
members of the source have been moved. (ii) With `NoObservers`, the member is
an empty class, which adds no storage to the structure that holds it with
`ADS_NO_UNIQUE_ADDRESS`, and it is copied, moved and assigned trivially.
Furthermore, `wants< E >()` and `tell( e )` compile to no code for any event
$E$ of $L$, and so they do with `Static< O... >` for an $E$ that no $O$
observes.*

*Proof.* As for (i), the copy and the move constructor build the subject of
the new member with no argument, i.e., with no observer, and the move
constructor then emits `Rebuilt` on the subject of the source; the two
assignments touch no member of the subject and emit `Rebuilt` on that of the
target (and, for the move, on that of the source). Since the members of a
class are copied, moved and assigned in the order of their declaration, those
before the last one are in their final state when it is reached. As for (ii),
with `NoObservers` the subject is the empty `NoSubject`, held with
`ADS_NO_UNIQUE_ADDRESS`, and the special members are defaulted. The member has
thus no other data and is empty, and the structure gives it no storage.
Furthermore, `listened< E >` is false for each $E$, and the branches of
`wants()` and `tell()` that test the subject or emit are therefore discarded
at compile time. With `Static< O... >`, `listened< E >` is the disjunction
over the $O$ of whether $O$ has an `on()` for $E$. $\square$

We check (ii) on the code as for the other structures (cf.
[§1.15.1](01-introduction.md#sec-1-15-1)), by the functions
`zc_none_member_ref` and `zc_static_excl_member_ref` of
`bench/zerocost_asm.cpp`, which `bench/zerocost.py` compares byte for byte
with the write of a plain vector.

The members by which a client reaches the subject (`subject()`, for
`batch()`, `quiet()` and `as()`, and, when the subject takes observers at run
time, `attach()` and `detach()`) are written once, in `mod::Observed< Self >`
(since 0.2.0), a base of the structure `Self` with no data and no virtual
function, which
reaches the member `f_sub` of `Self` (a friend of it) by a static cast. The
subject stays a member, and not a base, for the reason given by the proof
above: a base is assigned before the members of the structure, and it would
tell `Rebuilt` before the content has changed. Since the base is empty and
the first base of its structure, it takes no storage, and its functions are
forwarders that the compiler inlines; hence the layout and the code of the
changes are those of the structure without it, which `bench/zerocost.py`
checks as above. Every structure of ADS that tells its changes derives from
it, except `JoinTree`, which already derives from its `Joinable` and has no
observers attached at run time, and the tap of LEMON (`LemonTap`), whose base
of LEMON has an `attach()` and a `detach()` of its own; a structure that
attaches in a special way (`ObservedGraph`, which takes the observers of
either form) declares its own `attach()`, which hides that of the base.

`batch( s )` opens a group of RAII on the structure $s$. Its events are
collected until the outermost group closes (the nested ones only count the
depth), and then they are sent coalesced into their *net effect*, as one span
per observer of the kinds that it wants, between its group hooks. We model the
structure as a partial map $\sigma$ from the handles to the states of the
items; the net effect of a batch $B$ is then a sequence that leads from the
state before $B$ to the state after it. The coalescing drops everything before
the last `Cleared` or `Rebuilt` and keeps the global events in place, adding
up consecutive shifts and merging consecutive replacements. Between two global
events, it reduces the events of each handle by pushing them on a list $N$ of
the handle, with the rules

$$
\begin{array}{rcl}
N \cdot \mathrm{Inserted}( h , s ) \cdot \mathrm{Erased}( h , s ) & \to & N , \cr
\mathrm{Inserted}( h , s ) \cdot \mathrm{Changed}_A( h , a , b ) & \to & \mathrm{Inserted}( h , s[ A := b ] ) , \cr
\mathrm{Changed}_A( h , a , b ) \cdot \mathrm{Changed}_A( h , b , c ) & \to & \mathrm{Changed}_A( h , a , c ) , \cr
\mathrm{Changed}_A( h , a , b ) \cdot \mathrm{Erased}( h , s ) & \to & \mathrm{Erased}( h , s[ A := a ] ) , \cr
\mathrm{Erased}( h , s ) \cdot \mathrm{Inserted}( h , t ) & \to & \textstyle\prod_{A : s_A \ne t_A} \mathrm{Changed}_A( h , s_A , t_A ) ,
\end{array} \tag{1.15}
$$

where the state $s$ of an item is its key and its value, the second rule
holds for the key and the value, the product of the fifth runs over these
two attributes (and has thus at most two factors), the third vanishes
when $a = c$, and a change with $a = b$ (a touch) is dropped. The changes of
different attributes of one handle commute. In a structure with no handles
(e.g., the monotone queues of [§1.15.5](01-introduction.md#sec-1-15-5)) the
item serves as the handle (since 0.2.0), and the same item may be there
several times with
different keys (the copies of a lazy decrease). The first rule then cancels
an erasure against the last insertion of the same state among those at the
end of $N$, i.e., against the last insertion of $N$ when the handle names one
item; when there is none, the erasure stays (its copy was there before the
batch). Note that the last rule applies
only when the structure emits the changes that it needs; otherwise, the
erasure and the insertion stay. In the third rule $c$ is the value of the
*reduction* of the attribute, which is the last value by default, and the
least, the largest or the sum of the differences for an attribute that declares
`reduce::min`, `reduce::max` or `reduce::sum`. These are the reductions of
the parallel Boost Graph Library ([Gregor and Lumsdaine
2005](Z-bibliography.md#ref-gregor2005)) and the duplicate operator of
GraphBLAS ([Davis 2019](Z-bibliography.md#ref-davis2019)). The key is the
attribute $\mathrm{Key}$ unless the handle names another one by the trait
`mod::key_attribute< H >` (since 0.2.0): the key of an arc `mod::Arc< S >`
(since 0.2.0) of a graph is its cost, so that an erasure and an insertion of an
arc become a change of `mod::Cost` (the events of the graphs,
[§14.13.1](14-graph.md#sec-14-13-1)). A structure with a rule of its own
specializes `coalesce_traits`.

<span id="lem-1-15"></span>**Lemma 1.15.** *Let $B$ be a history of a
structure (a sequence of events each of which starts from the state that
the previous ones leave) whose attributes have the reduction `last`, and $C$
its net effect by (1.15). Then $C$ is a history that leads from the state
before $B$ to the state after it, $\lvert C \rvert \le \lvert B \rvert$,
and $C$ is built in $O( \lvert B \rvert )$ expected time when the number of
kinds of event is a constant and each handle names one item, and in
$O( m \lvert B \rvert )$ expected time when a handle names up to $m$ items
at once.*

*Proof.* The events after the last `Cleared` or `Rebuilt` start from any
state; hence, the part before it does not change the state after $B$.
Between two global events, the events of different handles commute, since
each reads and writes the state of its handle only. Thus, it suffices
that each rule of (1.15) replace two steps at one handle by steps from the
same state to the same state, which one checks rule by rule. The first rule
goes from $\bot$ to $s$ and back, the second inserts the state after the
change, and the third composes two changes of one attribute; the fourth
erases from the state before the change, with the attribute restored, and
the fifth goes from $s$ to $t$ by one change per attribute that differs. No
rule leaves more events than it takes. When a handle names several items,
its state is the multiset of the states of its items, and the first rule
removes from it the state that it added, whichever copy the erasure took
(equal states cannot be told apart). If its handle names one item, a list
$N$ holds at most one insertion or erasure and one change per attribute,
plus an erasure and an insertion when the changes are missing, i.e., a
constant number of events. If it names $m$ items, $N$ holds at most $m$
insertions after its last erasure, which bounds the scan of an erasure.
Finally, a hash table on the handles finds the list of each event in
$O( 1 )$ expected time. $\square$

The hash table of the proof is a `FlatHashTable`
([§7.6](07-dictionary.md#sec-7-6)) from the hash of 64 bits of a handle (by
`DefaultHash`, i.e., `FastHash` for the integers and the pointers) to the last
list of the handles of that hash, the lists of one hash chained through an
index stored in each of them, so that two handles whose hashes collide, of the
same type or of two types, keep two lists; an event then costs one probe of a
group of control bytes, and a run allocates the table and its lists once, with
no node per handle while the list of each handle holds at most two events.
Since the proof bounds the list of a handle that names one item by a
constant, a list keeps up to two events inside itself (a `SmallVector`), which
covers the common cases of one net event per handle and
of a change of the key with one of the value; the order of the lists, that of
their first events, and the rules of (1.15) are those above. The table and the
lists are not a code of their own: they are the slots of the engine of the
consolidation, a `Pending` keyed by the handle whose composition pushes each
event on the list of its handle ([Lemma 1.21](01-introduction.md#lem-1-21)),
which the subject keeps from one batch to
the next ([§1.13.4](01-introduction.md#sec-1-13-4)). Since the table is kept
and only grows, the end of a run empties it key by key when the run touched
fewer handles than its places over 8, and by a `clear()` that zeroes its
control bytes otherwise, so that a batch of one event after a large one costs
$O( 1 )$ expected and not the places of the large one (since 0.2.0). The cells
of [§B.1](B-benchmarks.md#sec-B-1) in batches of 16 and of 256, on random
handles and on 64 hot ones, measure this path.

A run made only of changes of one kind (e.g., the writes of a batch on an
array), whose handles are integers and whose kind commutes with itself on
distinct handles, needs neither the chains nor the barriers: by the proof
above, its net events are, per handle and in the order of its first change,
the value before the first change and the value after the last one (by the
reduction of the attribute), none if the two are the same, and the first
event itself if the handle had no other. Such a run is coalesced with no
visit of a variant (since 0.2.0), each event costing one probe of a table of
open addressing on the handle, by Fibonacci hashing, with at least two places
per event and each place stamped by the run that wrote it, so that a new run
empties the table in $O( 1 )$ (as the sparse sets of [Briggs and Torczon
1993](Z-bibliography.md#ref-briggs1993)); the table, `RunTable`, is kept by
the subject across the runs and made smaller when 16 runs in a row use less
than 1/64 of it. The composed changes are told at the end as the list tells
them (`Raised` or `Lowered` by the net direction, when the list has them), and
a handle that meets more than 64 places of other handles (keys built against
the hash) sends the run to the engine above, so that the worst case stays that
of the engine. With the effects of a batch counted in one word of four fields
per event ([§1.13.4](01-introduction.md#sec-1-13-4)), a `set()` of an
`ObservableArray` with one dynamic observer costs 253 instructions in batches
of 256 and 299 in batches of 16, on random handles, against 501 and 545 before
(205 and 397 on 64 hot handles, in batches of 256); the rest is the event
collected as a variant, its copy among the net events, and the delivery.

The global events stay in place, instead of going last, since an item
inserted with an absolute key after a shift would otherwise be shifted
twice; for the same reason, a relocation and a permutation, which change the
meaning of the handles, bound the runs. The bulk events carry spans, which a
batch copies (into an arena of chunks of bytes that the subject keeps, when
the handles are trivially copyable, and into a vector held by a shared
pointer otherwise); hence, the caller may reuse its arrays.

A structure whose events are not of the items of (1.15), but have other keys
(e.g., the edges of a domain whose costs rise and fall, and its
states blocked and freed), writes its rule on `coalesceByKey< L >( B , key ,
compose )` (since 0.2.0). This is the net effect per key of the events $B$ of
the list
$L$. The first event of a key is its net event, and each later event $x$ of
that key replaces the net event $y$ by `compose( y , x )`. The composition
may give an event of another kind (e.g., a rise followed by a fall becomes a
change in the net direction), or no event when the two cancel (a state
blocked and then freed). In the latter case the next event of the key, if
any, takes the place of the first one. An event whose key is an empty
`std::optional` is kept as it is, in its place. However, an event joins the
net event of its key only if it commutes with every event placed after that
net event; otherwise (a *barrier* lies in between) it starts a new net event
of the key, after the barrier, so that no event moves across one with which
it does not commute. Which kinds commute is a property of the list, which
declares it once by specializing `commute_traits< L >` (since 0.2.0) with a
member
`commutes< X , Y >`, read in either order (so that a table may give only
its upper half); two events of one key never commute, since they compose.
With no declaration, two events with distinct keys commute and an event
with no key commutes with none, so that the events with no key are the
barriers. The commutation is the last argument (`commute_listed`, the
default, or `commute_all`, under which every event joins the net event of
its key, which is correct only when all the events of distinct keys and
with no key commute). For instance, the costs of two edges of a domain
commute, while the cost of an edge and a goal whose value reads that cost
do not, and the order "edge $e$, goal $g$, edge $e$" then gives three net
events instead of the edge before the goal. We find the keys by a
`FlatHashTable` from their hash of 64 bits, as above, and compare them by
`==`; the test of the barriers is one comparison with no declaration, and
one per kind that does not commute with the event with a declaration
(at most 64), while the place of an event is kept only if some kind does
not commute with its own. A third commutation, `commute_items` (since
0.2.0), is that of the list among its events of items alone, for a
`Pending` that holds nothing else, as the runs of the batches do; there a
write of an array, which commutes with every event of items of another
index, costs no test and keeps no place. The coalescing of the graphs
([§14.13.1](14-graph.md#sec-14-13-1)) is written on it with `commute_all`,
the events of an edge being composed by the weight before the first and the
weight after the last, while those of the nodes have no key and are put in
order by the rule of the graphs itself (cf. [Proposition
1.2](01-introduction.md#prop-1-2) below, and [Figure
1.10](01-introduction.md#fig-1-10), drawn with `commute_all`).

--8<-- "generated/Modification-coalesceByKey.pseudo.md"

![Figure 1.10. `coalesceByKey()` with `commute_all` on a history $B$ of eight events (`r` and `f` a rise and a fall of the cost of an edge, from a cost to another, `b` and `u` a state blocked and freed, `n` a note with no key): the places $N$ of the keys in the order of their first events, the events of the edge $( 0 , 1 )$ (violet) composed into one, which the fall back to 1 empties and the last rise fills again, the place of the state 3 emptied (blank), and the net effect $C$ (orange).](../figures/intro-coalesce.svg){#fig-1-10}

A table of kinds cannot express a commutation that depends on the events
themselves: for instance, the change of a cell and the map of a range of
cells commute exactly when the cell is out of the range, and a table either
lets every such pair cross (which is wrong for the cells in the range) or
stops every one of them, so that a finer barrier would need a kind per case.
The commutation `commute_by< P , B >` (since 0.2.0) adds to the table `B`
(`commute_listed` by default, or `commute_items`) a predicate `pred( x , y )`
on two events, and it is accepted by `coalesceByKey()`, `Pending` and
`pending()` wherever a commutation is (the concept `commute_policy`; the
concept `commute_predicate< P , L >` says that `P` is a predicate on two
events of the list $L$). Formally, let $T( X , Y )$ be the table on the kinds
$X$ and $Y$, read in either order as above, and let $p$ be the predicate;
then an event $x$ with a key and an event $y$ of another key, or with no key,
commute under `commute_by` if and only if
$$
T( \mathrm{kind}( x ) , \mathrm{kind}( y ) ) \lor p( x , y ) ,
$$
where the table is evaluated first and the predicate only when the table is
false, so that it is never asked for two kinds that the table lets commute,
nor for two events of one key (which compose). At a barrier the rule does
not change: an event $x$ joins the net event of its key only when it commutes
in this sense with each net event $y$ held in a slot after that of its key
(each event of the chain, with a composition that keeps one, and none for a
slot whose events cancelled), and it starts a new net event after them
otherwise. The test of the kinds is made first, as without the predicate,
and the predicate is asked only when that test stops $x$, and only on the
slots after that of its key that hold an event of a kind that the table does
not let $x$ cross: for each such kind the holder keeps the increasing list of
the slots that hold one, which a binary search enters after the slot of the
key, so that a push costs $O( K \log n )$ plus one call of the predicate
per such slot ($K$ the kinds of $L$, $n$ the slots), and nothing more when no
barrier stops $x$; hence, a holder that does not name `commute_by` keeps
exactly the code and the cost of its table.
The predicate must be symmetric, i.e., $p( x , y ) = p( y , x )$, which the
holder checks at the level of the audits on every pair that it asks
(`contract_violation` otherwise), and it must be true only for two events
that leave the same state in either order, also when $y$ is the composition of
several events of its key, since the holder asks it on the net events as they
stand and not on the events pushed. With the predicate always false the
commutation is that of `B`, and with the predicate always true it is that of
`commute_all`; the test `engineered_modification.mod-commute-by` checks both
equalities on random histories, a predicate that reproduces the table, the
pairs that the predicate is asked, and the final state of random histories of
cells under the exact predicate.

<span id="prop-1-2"></span>**Proposition 1.2.** *Let $B$ be a history, and let
`compose` satisfy the following. For two events $y$ and $x$ of one key, such
that $x$ starts from the state that $y$ leaves, `compose( y , x )` is an event
from the state before $y$ to the state after $x$, or no event, and in the
latter case the two states are equal. Let two events of distinct keys, or
with no key, commute whenever the commutation of the call says so (by
`commute_traits` with `commute_listed`, always with `commute_all`, and by the
table or the predicate with `commute_by`). Then the
result $C$ of `coalesceByKey()` is a history from the state before $B$ to the
state after it, in the order of the first events of its net events, in which a
key has at most one event between two consecutive barriers of that key (and
at most one event with `commute_all`). Furthermore, $\lvert C \rvert \le
\lvert B \rvert$, and $C$ is built in $O( \lvert B \rvert )$ expected time
when `key` and `compose` take constant time and the list declares at most a
constant number of kinds.*

*Proof.* Consider one key $k$ and its events $x_1 , \ldots , x_r$ in their
order in $B$. We show by induction on $j$ that after $x_j$ the place of $k$
holds an event from the state $\sigma_0$ of $k$ before $x_1$ to the state
$\sigma_j$ after $x_j$, or no event and $\sigma_j = \sigma_0$. This is
true for $j = 1$. If the place holds no event, $x_{j+1}$ starts from
$\sigma_j = \sigma_0$ and becomes the event of the place. Otherwise the
place holds $y$ from $\sigma_0$ to $\sigma_j$, and $x_{j+1}$ starts from
$\sigma_j$; hence the hypothesis on `compose` gives an event from
$\sigma_0$ to $\sigma_{j+1}$, or no event with $\sigma_{j+1} = \sigma_0$.
The same induction holds for each net event of $k$, starting from the
event that opens it after a barrier. An event $x_{j+1}$ joins the place of
$k$ only when it commutes, by the hypothesis, with every event placed after
that place (the test of the barriers, made on the kinds of the events placed
there, is sufficient, since a composition of events that commute with
$x_{j+1}$ commutes with it; with `commute_by` the predicate is asked on the
net events held there, each of which is, by the induction, an event of the
history between the same two states as the events that it replaces, so that
$x_{j+1}$ commuting with each of them suffices as well); hence, moving
$x_{j+1}$ back to that place
changes no state, and the claim on $C$ follows by induction on $B$. Each
event of $B$ adds at most one place, which bounds $\lvert C \rvert$, and it
costs one expected probe of the table, a scan of the places of its hash (of
expected constant length), the test of the barriers and one call of
`compose`. $\square$

In the domain of the example, `compose` of two changes of the cost of an edge
is the change from the cost before the first to the cost after the second,
typed by its direction (it is empty when the two costs are equal). Also,
`compose` of a block and a free of one state is empty. The hypothesis of
[Proposition 1.2](01-introduction.md#prop-1-2) then holds by construction. The
test `engineered_modification.mod-coalesce-by-key` checks the net effect of
random histories against their final state, also with a hash that sends all the
keys to one chain.

The events have three further uses, i.e., (i) the safety under exceptions,
(ii) the suppression of the events, and (iii) the versions and the audits. As
for (i), outside a batch an insertion and a change are sent after they are
made, and an erasure after the item is gone by the structures of ADS, before
it leaves by an emitter that declares `static constexpr mod::Timing
erasure_timing = mod::Timing::Before` (since 0.2.0), e.g., `LemonTap`, whose
notifiers of abLEMON tell an erasure before it; an observer that reads the
structure in its `on()` of an erasure declares the time it assumes by
`reads_erasures`, and attaching it to a structure that tells at the other
time does not compile (cf. `engineered_modification.mod-erasure-timing`).
Inside a batch every event is sent after its change. If an `on()` throws,
`tell( e , undo )` calls
the undo of the structure, then sends `inverse( e )` to the observers already
informed, in the reverse order (since 0.2.0 after the undo, as every event
after its change; before, the inverse came first), and lets the exception go
on. This is the strong guarantee of [Abrahams
2000](Z-bibliography.md#ref-abrahams2000), provided that the undo does not
throw; an observer whose `on()` of the inverse throws is marked as missed,
and it gets `Rebuilt` once the structure is undone, and so does (since 0.2.0)
an observer already informed that cannot hear the inverse, i.e., when the
event has none (`BulkInserted`, `Permuted`, an event of the user with no
`inverse()`), when the inverse is not an event of the list, or when the
observer has no `on()` for it (before, such an observer kept a change that
the undo had reverted, and nobody knew). `prepare()` gives the same guarantee
with no undo, since it refuses (by `Refused`) before anything changes, as the
indices of Boost.MultiIndex do. A batch sends its events only at its close;
hence, a batch left by an exception is discarded. The structure then goes back
to its checkpoint if it has `checkpoint()` and `rollback()` (also called by
`Batch::rollback()`), and otherwise the observers get `Rebuilt`. An event told
by `tell( e )`, with no undo, and the net events of a batch at its close have
no such guarantee, since the change is made; there, an observer that throws
does not keep the others from hearing (since 0.2.0; before, the observers
after it were told nothing, and nobody knew). The subject tells the next
observers all the same, then sends `Rebuilt` to each observer that threw, if
the structure has it, and lets the first exception go on; an observer that
does not hear `Rebuilt`, or that throws at it too, is marked as missed
(`missed( id )` of the subject for a dynamic observer, `missedStatic( i )`
for the static one $i$), is not audited, and is up to its client, which can
compare the versions (cf. (iii) below) and clear the mark by `clearMissed()`;
`slotCapacity()` gives the slots of the dynamic observers, attached and free
(all since 0.2.0).
Hence, the guarantees of a batch do not depend on the order in which the
observers were attached. The destructors of `Batch`, `Quiet` and `Channel`
throw nothing (since 0.2.0), so that a batch and a mute that unwind together
do not end the program by `std::terminate`; an exception of an observer at
the close goes on from `close()` (or `end()` of a mute), which a client calls
when it wants to see it, and it is dropped by the destructor, after the
observers have been told as above; an observer whose `on()` throws inside a
group gets its `group_end()` all the same (since 0.2.0; before, only inside a
channel), so that a group begun is always ended. A change made by an observer
from its
`on()`, i.e., inside a delivery, is not told at once (since 0.2.0; before, it
reached the observers not yet told before the event that caused it, and an
`attach()` after it could move the slots under the delivery): while a
delivery runs the subject collects the events as in a batch, and right after
it sends them, coalesced, to every observer, so that each observer hears a
change after the event that caused it, and the changes made while these are
sent follow in the same way. A batch that an observer opens and closes, or
rolls back, is part of this collection, and a change with its undo made
there has the guarantees of a batch, not the strong one. Hence, the order of
a queued design is kept, while an event told outside any delivery takes the
synchronous path above, with no queue (one counter more, i.e., one
instruction per event more or less, depending on the code that the compiler
makes). We remark that the events of `now()` are told at once also inside a
delivery, as they are inside a batch; an observer that leaves inside such a
nested delivery
keeps its slot until the outermost delivery ends, so that no observer of the
outer one is skipped or told twice, and `attach()`, `detach()` and
`inhibitAt()` are refused until then. Furthermore,
`UndoLog< L >` records the events, which carry the old states, and brings any
structure with `apply()` back to one of its checkpoints by the inverses in the
reverse order, in one batch (a hole in the log at an event with no inverse,
such as the deletion of a node of a graph); the graph wrapper is undoable in
this way within its batches ([§14.13.4](14-graph.md#sec-14-13-4)). If an
`apply()` throws during a rollback, the exception goes on and the log stays
exact (since 0.2.0; before, the event being undone had already left the log,
and a later rollback kept its change): on an undoable structure the batch of
the rollback goes back to its open and the log keeps every event, otherwise
only the events whose inverses were applied leave it. As for
(ii), `quiet( s )` suspends the events while it lives and sends `Rebuilt` at
its end, while `quiet( s , no_rebuild )` is the promise that nobody needs to
know, checked by the audits of the observers at its end. A mute clears the
word of the kinds wanted by the observers attached at run time, which
`live< E >()` reads, and the end of the outermost mute gives it back (since
0.2.0); hence, with no static observer that wants $E$, a change under a mute
takes the inline store of the plain structure and builds no event (10
instructions per `set()` of an `ObservableArray` with one dynamic observer,
as with none attached, against 73 before, when the event was built and
dropped by the subject), while `heard< E >()` keeps the test with the mutes
disregarded, which `now()` uses, since the events of the progress of an
algorithm are told also under a mute. A static observer that wants $E$ keeps
the told path, and the subject drops its events as before. Inside a batch, the
events collected before a mute are replaced by `Rebuilt`, also when the mute
ends inside a batch opened after it began (since 0.2.0; before, that
`Rebuilt` was lost, and nobody heard of the changes made under the mute). As
for (iii), the
subject keeps a revision per kind of event (the events of that kind sent to
someone) and `version()`, their sum, as a counter of its own that each revision
increases with it (one addition per event, or per kind at the close of a
batch), so that reading it is one load whatever the number of kinds; the sum is
the contract, and `engineered_modification.mod-revisions` checks it after
single events, a batch and a mute. A lazy observer, which queues the events and
works at its next query, can therefore tell by one comparison whether anything
it depends on changed. At the level 3 of the contracts (cf.
[§1.7.1](01-introduction.md#sec-1-7-1)), the subject calls `audit()` of each
observer after each event outside a batch and after each batch, and it counts
the events, the batches and the rebuildings that each observer receives.
The protocol as a whole is checked by the model-based tests of
`engineered_model.cpp` (since 0.2.0, label `model` of ctest), which run random
sequences of changes, nested batches closed or left by an exception, mutes,
attachments, `Keep::Detach`, guards of `as()`, observers that throw and
rollbacks of `UndoLog` on an `ObservableArray` and on a grid of inner blocks,
and compare after each step the copy that every observer keeps by the events
alone with the structure itself. They found two defects, which
`engineered_modification.mod-model-finds` keeps: an observer that asked to
leave by `Keep::Detach` and threw at a later event of the same batch stayed
attached and marked as missed, and is now gone; and the net events of a batch
of `ObservableArray` could erase an index before a later one, which is no
history of the array, since its insertions and erasures, all at its end, did
not declare that they do not commute (`commute_traits` of its list, since
0.2.0).
Finally, `Shadow< Inc , Scratch >` sends every event to an incremental observer
and to one that computes from scratch, and compares their answers at each
query, i.e., the audit by recomputation of [Frangioni and Manca
2006](Z-bibliography.md#ref-frangioni2006). An observer that keeps a solution
decides between a repair and a computation from scratch by a recompute policy
of its own (`ReoptPolicy`, `RatioPolicy` by default, and `CompetitivePolicy`
by the rule of ski rental, since 0.2.0), on counts of work and never on
times, and the subject sends it `Rebuilt` in place of a batch when the policy
asks so at the close; we describe it with the observers of the graphs, in
[§14.13.4](14-graph.md#sec-14-13-4).

A change of several structures that one observer follows, e.g., of the
costs, the upper bounds and the supplies of a network kept in three maps
(cf. `MinCostFlowObserver`, [§14.14.4](14-graph.md#sec-14-14-4)), is made under
`channel( s1 , ... , sk )` (since 0.2.0), which returns a `Channel`, a group of
RAII that opens a batch on each structure. At its close (or at the end of its
scope) the batches close in the order of the structures, and the outermost
batch of each structure sends its net effect, as above; however, each observer
gets one `group_begin()`, before the first events it receives from the channel,
and one `group_end()`, after the last batch has sent its events, however many
of the structures it observes. The channel tells the observers apart by their
addresses (a static observer of one structure and a dynamic one of another
are the same observer when they are the same object), and the `Group` of the
`group_begin()` is that of the first structure that sends it events. A
channel or a batch opened inside a channel only counts, as a batch inside a
batch does, while a structure that a batch already holds when the channel
opens sends its events at the close of that batch. The channel adds a test of
a pointer of the thread to the close of a batch, and nothing to a change; over
structures that all have `NoObservers` it holds nothing and does nothing, which
its constant `silent` states at compile time. Attaching or detaching an
observer while a channel is open violates the contract of the batches.

<span id="lem-1-16"></span>**Lemma 1.16.** *Let a channel over the structures
$s_1 , \ldots , s_k$ close with no exception, and let $o$ be an observer
with group hooks attached to some of them. Then $o$ receives one call of
`group_begin()` and one of `group_end()` if some $s_i$ sends it events, and
none otherwise; every event that the channel sends it comes between the two;
and the events from $s_i$ form, by [Lemma
1.15](01-introduction.md#lem-1-15), a history from the state of $s_i$ before
the channel to its state after it (unless a batch of $s_i$ opened before the
channel holds them).*

*Proof.* While the channel closes its batches it is the current channel of
the thread, and the subjects call the group hooks of an observer through it.
The first call of `group_begin()` for the address of $o$ is made and
recorded, and the later ones are dropped, as is every call of
`group_end()`; after the last batch the channel calls `group_end()` once for
each address recorded, the last first. Hence, $o$ gets the two calls exactly
when some batch sends it events, and all those events come after the first
call and before the end. A batch of $s_i$ closed by the channel is the
outermost one of $s_i$ unless an earlier batch holds $s_i$, in which case
its close only decreases the depth; otherwise it sends the net effect of
the events of $s_i$ since the channel opened, which is a history from the
state before to the state after by Lemma 1.15. $\square$

If the scope of the channel exits by an exception, each batch is abandoned
as a batch is: the structure goes back to its checkpoint if it can, and its
observers get `Rebuilt` otherwise (within one group). If an observer throws
while a batch sends its events, the batches not yet closed are abandoned in
the same way, the group hooks begun are ended, and the exception goes on
from `close()` of the channel (its destructor drops it, as that of a batch);
hence, the strong guarantee holds for the structures that can go back to a
checkpoint, as it does for a single batch. The test
`engineered_modification.mod-channel` checks each of these cases, and the
benchmark `modifications` times a channel over three structures against a
batch on each.

A mute is the blunt tool for a client that changes a structure it observes
itself, since it keeps every observer from hearing. An algorithm that observes
a model and changes it during its own run (a dive, a cut added by a
branch-and-bound) has no work of its own to repair, while the other observers
of the model must hear of the change, i.e., a client that does not want to hear
itself. `as( s , o )` (since 0.2.0) gives a group of RAII (`Unheard`) under
which the changes
of $s$ are not told to the observer $o$ and are told to all the others as
before, in a batch and out of one. A static observer is named by its address,
and must declare `static constexpr bool inhibitable = true` (the concept
`mod::inhibitable`), which gives it a bit of the subject, in a word of the kind
(`OffBits`) that marks the static observers that left; a dynamic observer
is named by the number that `attach()` gave it, and every dynamic observer may
be kept so, since the guard sets its mask aside and restores it at its end (the
guards of one observer nest, and an inner guard of a static observer does
nothing). A dynamic observer detached while a guard keeps it leaves at once,
but its number is given to no other observer until its last guard ends
(since 0.2.0; before, the end of the guard reached the observer that had
taken the number); `end()` of a guard may throw `std::bad_alloc`, the
observer still kept then, so that it may be called again. An observer kept from
hearing is not audited, since it is behind its
subject on purpose, while a `Rebuilt` sent by a mute in a batch goes to every
observer, since the events before the mute are gone.

<span id="rem-1-1"></span>**Remark 1.1.** *Let the observer $o$ of $s$ be kept
by guards of `as()` over some intervals of the changes of $s$, and call kept
the changes made inside them. (i) Outside a batch, $o$ receives the event of
each change that is not kept, and every other observer the event of each
change that it wants. (ii) At the close of an outermost batch with events
$B$, every other observer receives the net effect of $B$, and $o$ that of the
subsequence $B_o$ of the events of $B$ that are not kept, whether or not a
guard of $o$ is open at the close; hence, by [Lemma
1.15](01-introduction.md#lem-1-15), the events of $o$ lead from the state
before the batch to the state after the changes of $B_o$ alone. (iii) A
static observer whose type does not model `mod::inhibitable` costs nothing at
any delivery, and a subject with no such observer and no dynamic part holds
no member for the guards; a dynamic observer kept costs nothing at a
delivery either.*

*Proof.* As for (i), a static observer is told $E$ when its `wants< I , E
>()` holds, which for an inhibitable observer tests its bit, set by the
guard; a dynamic one is told when its mask has the kind of $E$, and the guard
sets its mask to zero and the union of the masks again, so that $o$ does not
count in `live< E >()` either. As for (ii), the subject tags each event that
it collects, once some observer has been kept in the batch, with the set of
the observers kept at that moment. At the close, if no event is tagged and
nobody is kept, the batch is sent as before. Otherwise, let $W$ be the
observers in some tag or kept now: the subject keeps all of $W$, sends the
net effect of $B$ to the others, gives each guard back its state, and then
sends to each $w \in W$ alone, with the mask that $w$ has when it is not
kept, the net effect of the events of $B$ whose tag does not hold $w$, i.e.,
of $B_w$. The net effect of a subsequence is a history from the state before
the batch to the state that the subsequence alone reaches, by Lemma 1.15
applied to it. As for (iii), the test of the bit is compiled only for the
types that model the concept, the word of the bits and the tags only when
some observer may be kept, and a dynamic observer kept is skipped by the test
of its mask, which the loop over the slots makes anyway. $\square$

The revisions count the net events of the whole batch for the kinds that
some observer wants, kept or not, and the `Group` that a kept observer
receives has the versions of that batch, with the size and the effects of
its own events. The test `engineered_emitters_rules.rule-as` keeps one
observer of an array, static, dynamic and static beside a dynamic one,
outside a batch, inside one, around one and open at its close, and with two
guards nested.

### 1.13.1 The tree of blocks {#sec-1-13-1}

We now consider a structure that owns other structures, e.g., a network that
owns a graph, a search that owns its table of distances, or a model that owns
an array of values. Its observers usually have to follow the changes of the
structures it owns as well as those of the structure. We call *inner block*
each owned structure and *outer* the structure that owns it. Since an outer
structure may in turn be the inner block of another one, the structures form a
tree, whose root is the structure that nobody owns. An inner block is named by
a *tag*, i.e., an empty type fixed at compile time; when the tag names an array
of blocks (`Tag::indexed` holds), an index given at run time tells the blocks
of the array apart. An event $e$ of type `E` of the block of tag `Tag` reaches
the observers of the outer structure as `Inner< Tag , E >` (since 0.2.0), which
holds $e$ and
the index `at` (an empty member when the tag names no array). Its role, its
effects and its direction are those of `E`; hence, the coalescing, the
contracts on the `noexcept` of `on()` (cf. `must_not_throw`) and the tests on
the effects treat it as they treat $e$. Also, the inverse of the event of a
block is the inverse of $e$ in the same block. A block of a block gives
`Inner< T1 , Inner< T2 , E > >`. Its *concern*, `concern_of< ... >`, is the
list of the tags from the outer structure to the block where the change
happened (here `mod::list< T1 , T2 >`), and `origin( x )`, of type
`origin_t< ... >`, is the event of that block. An outer structure declares the
events of a block by `inner_t< Tag , L >`, the list of `Inner< Tag , E >` for
each `E` of the list $L$ of the block, and joins the lists by
`concat_t< L1 , L2 , ... >`; `inner_v< E >` tells whether `E` is the event of
an inner block, and `indexed_v< Tag >` whether `Tag` names an array of blocks
(both since 0.2.0).

The inner structure knows of its owner its subject policy only,
`Relay< Out , Tag , P >` (since 0.2.0), where `Out` is the subject of the outer
structure and
`P` gives the observers of the block (`NoObservers` by default, or
`Static< O... >`). Its constructor takes the outer subject in place of the
observers of a policy (or `mod::link( out , i )` for the block of index $i$ of
an array), and then the observers of `P`. Let $L$ be the events of the block
and $L_{\mathit{out}}$ those of the outer structure. The relay sends an event
of type $E \in L$ to the outer subject when

$$
\ell_E \;=\; \bigl( \mathrm{Inner}\langle \mathit{Tag} , E \rangle \in
L_{\mathit{out}} \bigr) \;\wedge\; \mathrm{listened}_{\mathit{out}}\bigl(
\mathrm{Inner}\langle \mathit{Tag} , E \rangle \bigr) , \tag{1.16}
$$

i.e., when the outer structure declares the event and someone may listen to it
there. Note that $\ell_E$ is a constant of the type, which we test at compile
time: for a static outer subject it holds when an observer has an `on()` for
the event, and for a dynamic one when the event is declared. If $\ell_E$ is
false for each $E \in L$ and `P` has no observers, the subject of the block is
that of `NoObservers` (`RelayOff`, which takes the outer subject and forgets
it). The block then compiles to the code of the plain structure, with no
member; the test `engineered_blocks.mod-tree-relay` states it by
`static_assert` on `std::is_empty_v` and on the sizes. The script
`bench/zerocost.py` (workload `relay`, run also by the CI) checks it on the
code of a write of an `ObservableArray`. This code is compared byte for byte
with that of a plain vector, for three outer structures: one with no observers,
one whose static observer wants none of the events of the array, and one whose
dynamic subject declares none of them. Otherwise the subject of the block holds
a pointer to the outer subject, the index (if any), the static observers of `P`
and the count of the mutes of the block. A mutator then tests `live< E >()` of
the relay. The static observers on the path from the block to the root are
decided at compile time (an observer with no mask that never leaves wants $E$
always, one with no `on()` for it never). Those attached at run time to the
root, or to a block through the root (see below), are the bits of one word of
the root, whose address each relay keeps. Hence, at any depth, an emission that
nobody wants costs one load of that word and a test of a bit. The cells
`modifications relay` of [§B.1](B-benchmarks.md#sec-B-1) time an emission
through a relay at the depths one to four against a direct one and against
`NoObservers`. [Figure 1.11](01-introduction.md#fig-1-11) shows a tree of depth
two, and [Algorithm 1.8](01-introduction.md#alg-1-8) gives the emission and the
coalescing.

![Figure 1.11. A tree of blocks: a region owns a model (tag `Zone`) and a graph (tag `Arcs`), and the model owns an array (tag `Cells`) and three rows (the array of blocks of tag `Rows`, told apart by `at`); `set(1, 5)` of the array emits $e$, which goes up as `Inner< Cells , e >` to the model (in orange) and as `Inner< Zone , Inner< Cells , e > >` to the region (in violet). The observers $o_1$ of the array and $o_2$ of the model are told at once, while $o_3$, an observer of the root, gets the net effect at the close of a batch, if one is open; $o_4$, attached through the root to the row 1 by `attachAt< Rows >( 1 , o4 )`, gets the events of that row alone.](../figures/intro-blocks.svg){#fig-1-11}

Relays compose, since the subject of a block of depth $k$ is the outer subject
of its inner blocks; an event emitted at the depth $d$ is thus wrapped once per
level on its way to the root. Since `Inner` holds the event by value, each
wrapping copies it: this is cheap for the events of ADS, whose bulk changes
hold a span of the handles, but an event of a client that holds its values on
the heap is copied, and allocated, $d$ times (the cells `payload 8` of
[§B.1](B-benchmarks.md#sec-B-1) count it). The observers of `P` at each level
are told at once, before the event goes up, also while a batch is open. In
fact, a block keeps no buffer: `open()` and `close()` of a relay are those of
its outer subject, and therefore those of the root, whose depth counts the
batches open at any level of the tree. A batch opened on an inner block, on the
root or on a level in between is hence a batch of the root, and the batches
nest at whatever levels they are opened. A channel over several structures of
one tree counts as several batches of its root. A batch collects only the
events that someone wants when they are emitted, which is safe since nobody
attaches inside a batch and an observer that leaves only shrinks the masks.
Hence, an event of a block that nobody wants is never built, wrapped or stored.
At the close of the outermost batch the root coalesces what it collected *per
block*. First, it drops its own events before its last `Cleared` or `Rebuilt`,
while it keeps those of the blocks. Such an event of the root says nothing of
the state of its blocks (a structure that empties its blocks tells it through
them, as their `Cleared`), and an observer of a block that sees none of the
events of the root would otherwise lose the changes of the block. Then it
coalesces its events by (1.15). It coalesces the events of each block, by its
tag and its index, by `coalesce_traits` of the list of that block, i.e., of the
list of the `E` such that the root declares `Inner< Tag , E >` (the block of a
block recursively). This list is that of the inner structure when the root
declares `inner_t< Tag , L >` of the whole list $L$, as one can (and typically
does); the graphs, in particular, then keep their rule. The events are grouped
by their blocks by the engine of the consolidation, a `Pending` keyed by the
block whose composition appends each event to the chain of its block ([Lemma
1.21](01-introduction.md#lem-1-21) (c)), so that the blocks come in the order
of their first events, each with its events in their order. Each block is then
unwrapped into a vector of its tag that the next blocks of the tag reuse, and a
block of one event is copied as it is (dropped if it is a touch), with no
coalescing. This is the consolidation of a batch by its keys of the incremental
view maintenance of DBSP ([Budiu et al.
2023](Z-bibliography.md#ref-budiu2023)). With $B_b$ the events of the block $b$
in their order and $\beta$ the order of the blocks by their first events in $B$
(the inner blocks before those of the root when a block has observers of `P`,
see below), the net effect is

$$
C \;=\; \prod_{b \,\in\, \beta} \mathrm{Inner}_b\bigl( \mathrm{coalesce}_{L_b}(
B_b ) \bigr) , \tag{1.17}
$$

where $\mathrm{Inner}_b$ wraps each event in the tag and the index of $b$ (it
leaves the events of the root as they are), and the product is the
concatenation.

<span id="alg-1-8"></span>**Algorithm 1.8.** The emission of an event of an
inner block through `Relay`, and the coalescing of a batch per block (beyond
the book).

--8<-- "generated/Modification-RelaySubject-relay.pseudo.md"

--8<-- "generated/Modification-coalesce_traits-coalesceBlocks.pseudo.md"

<span id="lem-1-17"></span>**Lemma 1.17.** *Let $e$ be an event of a block at
the depth $d$ of a tree, on the path $T_1 , \ldots , T_d$ of tags (and indices)
from the root, emitted by `emit( e )` while no block on the path is muted. Then
(i) the observers of `P` at the depths $d , d - 1 , \ldots , 1$ that want the
event, wrapped in the tags below them, receive it at once and in this order.
(ii) If no batch is open, each observer of the root that wants
$\mathrm{Inner}\langle T_1 , \ldots \mathrm{Inner}\langle T_d , e \rangle
\rangle$ receives it after them, and then each observer attached to the block
$( T_1 , i_1 )$ that wants $\mathrm{Inner}\langle T_2 , \ldots e \rangle$ (and
no other observer of a block). Otherwise the root collects it, if someone wants
it. (iii) If no level may want it, no event is built and the change is the code
of the plain structure. Deciding it costs one load of the word of the root and
the tests of the static observers on the path whose wants are known only at run
time (none, when they have no mask and never leave).*

*Proof.* `emit( e )` of a relay calls `deliver()` of its static observers,
which calls those that want $E$, and then, when $\ell_E$ holds, `emit()` of the
outer subject with `Inner< Tag , E >` (cf. `RelaySubject::emit()` in
`Modification.h`). By induction on $d$ the event reaches the root wrapped in
$T_1 , \ldots , T_d$, after the observers of each level, and `Subject::emit()`
of the root sends it to its observers that want it, and to the slots of its
block, found by one probe of the table of the tag $T_1$ at the index $i_1$
(`BlockSlots::deliver()`), or collects it when its depth is positive and
`live()` holds. As for (iii), the mutator tests `listened< E >`, which is false
at compile time when no observer of `P` wants $E$ and $\ell_E$ is false, and
`RelayOff` has no member. Otherwise `RelaySubject::live()` returns true at
compile time when a static observer on the path wants $E$ always, and else
reads the bit of $\mathrm{Inner}\langle T_1 , \ldots e \rangle$ in the word of
the root, which `Subject::reword()` sets to the union of the masks of the
dynamic observers and of those of the blocks after each attachment, detachment
and delivery. $\square$

<span id="lem-1-18"></span>**Lemma 1.18.** *Let batches be opened and closed,
with no exception, at any levels of a tree whose root has the subject of a
policy of `Modification.h`. Then no observer of the root receives an event of
the batches before the close of the outermost of them. At that close, each
observer that wants some event of the net effect $C$ of (1.17) receives the
events of $C$ that it wants, in their order, as one span (or one run per kind),
between one call of each of its group hooks, and each observer attached to a
block receives in the same way the events of $C$ of that block, unwrapped.*

*Proof.* `open()` and `close()` of a relay call those of its outer subject.
Hence, by induction on the depth, each batch changes the depth of the root (and
no other), and the outermost close is the first one that brings it to zero.
While the depth is positive, `Subject::emit()` of the root collects the events
of the root and those relayed, with the spans of the bulk events copied (also
inside `Inner`). At zero, `flush()` coalesces them by `coalesce_traits` of the
list of the root, which is (1.17) when the list has events of blocks, and sends
each observer its events between its group hooks, as for a batch of one
structure. The events of each block are contiguous in $C$, and
`BlockSlots::deliverGroup()` gives each run to the slots of its block.
$\square$

The `Group` that an observer of a block receives at `group_begin()` has the
versions of the batch, while its size and its effects are those of the events
of its block alone (since 0.2.0; before, the effects were those of the whole
batch, which could make a policy ask `Rebuilt` for nothing). The events of
`now()` reach the observers of a block as well (since 0.2.0).

<span id="lem-1-19"></span>**Lemma 1.19.** *Let the state of a structure be
that of its items together with those of its blocks, let each event change only
the state of its block, and let $B$ be a history of the tree collected by the
root, whose blocks have traits that satisfy Lemma 1.15. Then $C$ of (1.17) is a
history that leads from the state of the tree before $B$ to the state after it,
$\lvert C \rvert \le \lvert B \rvert$, and its blocks follow the order of their
first events in $B$ (the inner ones first, when the root orders them by
height). Also, $C$ is built in $O( \lvert B \rvert )$ expected time plus the
time of the traits (among which that of a block whose list has blocks and the
default traits, coalesced again by this rule, so that a tree of depth $d$
costs $O( d \lvert B \rvert )$), with a number of allocations that does not
depend on the number of blocks, but for those of the traits and one for each
block of more than two events.*

*Proof.* The events of the root after its last `Cleared` or `Rebuilt` start
from any state of the root, as in Lemma 1.15, and by the hypothesis the state
of the blocks is not part of it. The events of two distinct blocks commute,
since each reads and writes only the state of its block; hence, $B$ and the
concatenation of the $B_b$ in any order lead to the same state. By Lemma 1.15,
each $\mathrm{coalesce}_{L_b}( B_b )$ is a history of the block $b$ from its
state before $B$ to its state after it, of at most $\lvert B_b \rvert$ events
(by (1.15) for the root). The blocks are grouped by the engine, keyed by the
tag and the index, at one expected probe of its `FlatHashTable` per event
([Lemma 1.21](01-introduction.md#lem-1-21) (c)), and the vectors of the tags
are reused, so that the allocations are those of the engine (its table, its
slots and the chains of the blocks of more than two events), of the grouped
events and of one vector per tag. Finally, a block whose list has blocks and
the default traits is coalesced by this rule on its own events, and the
blocks of one level have at most $\lvert B \rvert$ events in all, so that each
level of the tree adds
$O( \lvert B \rvert )$ expected time. $\square$

We remark that the order of the blocks is irrelevant only under the hypothesis
of Lemma 1.19. An observer whose state couples two blocks (e.g., a value of the
root that the root derives from a value of a block) may thus see the net events
of the two blocks one after the other, not interleaved as they happened. When a
block has observers of `P` (translators, see below), its relay tells the root
so at its construction. The root then puts the inner blocks before its own
events, i.e., the sources before what is derived from them, which is the order
by height of the glitch-free propagation of FrTime ([Cooper and Krishnamurthi
2006](Z-bibliography.md#ref-cooper2006)). With no batch open, each event is
told at once, the translator first (Lemma 1.17). Furthermore, the coalescing of
a block is that of the inner structure only when the root declares all its
events. With a part of them, the default rule of (1.15) applies to that part,
and it may keep an erasure and an insertion that the rule of the inner
structure would have merged.

An observer may also be attached to one block, through the root, by
`attachAt< Tag >( i , o )` (since 0.2.0; left by `detachAt()`, and
`attachedAt< Tag >( i , id )` tells whether it is still attached), or by
`attachAtVia< Tag , A >( i , o )`, which calls it through the adapter `A`
(e.g., `mod::UnwrapAt< Tag >` below). The root
keeps the slots
of the blocks of each tag in a table by index, and an event of a block reaches
the observers of that block alone, by one probe, as the event of its list
(Lemma 1.17 (ii) and Lemma 1.18). Hence, $N$ observers of $N$ blocks cost one
probe per emission, while $N$ observers of the root, each receiving the events
of all the blocks through `mod::UnwrapAt< Tag >` (which gives `o.on( e , at )`
with the index), cost $N$ calls. The cells `rows` of `modifications relay`
compare the two on 64 blocks. An observer of a block makes the kinds it wants
live for every block of the tag (in the word of the root of Lemma 1.17 (iii),
which `rootWord()` of the root gives to the relays of the blocks, since
0.2.0), whose events are then built and dropped at the
probe (or at the close of a batch). A tree is changed by one thread at a time,
as any structure of the layer. Its subjects, the word of the root and the
buffer of a batch are not synchronized, and a program that changes the blocks
of one tree from several threads serializes the changes (e.g., by a lock around
each batch). The other mechanisms of the layer follow the root. Outside a
batch, `emit( e , undo )` of a relay gives the strong guarantee across the
levels. If an observer of the root throws, the root sends the inverse of the
wrapped event to its observers already told. Then the relay sends the inverse
of $e$ to the observers of `P` already told and calls the undo of the block,
and the exception goes on. An exception at the close of a batch goes on after
the root is closed and its buffer emptied, the changes made (a batch sends its
events after the changes). A batch of a block abandoned by an exception sends
the `Rebuilt` of the block, which drops the events of the block collected
before it. For a block that can go back to its checkpoint, `discard()`
(since 0.2.0) drops
them from the buffer of the root instead, and those of the other blocks stay.
Similarly, `quiet()` of a block suspends the events of that block, and its end
sends the `Rebuilt` of the block, which inside a batch drops the events of the
block collected before the mute. The revision of a kind of a block is that of
`Inner< Tag , E >` at the root, over the blocks of the tag. Since the root
holds the buffer, a block whose checkpoints read it cannot go back to them
(`collects` is false for a relay, and `ObservedGraph` as an inner block has no
`checkpoint()`).

We remark that an outer structure may also *translate* the events of a block
into its own, as one derives an abstract change from a physical one (say, a
value of an array set to 0 told as the emptying of a cell). The translator is
an observer of `P`, told at once with the events of the block, which emits the
events of the outer structure on its subject; relay and translation then
coexist, the translator first, as the test
`engineered_blocks.mod-tree-translate` checks. A translator may also emit its
event with its provenance, `mod::Derived< E , S >` (since 0.2.0; made by
`mod::derive< Tag >( x , e , at )`). It carries the source $x$ as the outer
structure tells it, `Inner< Tag , X >` with the index of the block, and its
role and effects are those of $E$. An observer that receives both the source
and the derived event can then drop the one it has already applied
(`provenance_t< D >` is the concern of the source), as the test
`engineered_blocks.mod-tree-provenance` checks. An observer written for the
events of the inner structure is attached to the outer one through the adapter
`mod::Unwrap< Tag , A >` (since 0.2.0). The adapter gives it `Inner< Tag , E >`
as `E` (the
index left out) through the adapter `A` (`Direct` by default), with its group
hooks and its recompute policy. `NotifyFrom< Tag , W >` (since 0.2.0) does the
same for an observer of the first form of a graph (cf. `Observable.h`). Thus
`ShortestPathsObserver` ([§14.13.4](14-graph.md#sec-14-13-4)) keeps the
shortest paths of a graph that is the inner block of a network, with the same
distances and the same causes, step by step, as on the graph alone (the test
`engineered_blocks.mod-tree-reopt`). In the same way, `TableHeap`
([§1.15.1](01-introduction.md#sec-1-15-1)) keeps the frontier of a table of
distances that is the inner block of a search
(`engineered_blocks.mod-tree-frontier`). The other tests of `engineered_blocks`
check the depths one and two, the arrays of blocks with their index, the
coalescing per block, the batches at different levels and the channels, the
observers at several levels at once, the mutes and an observer that throws.

### 1.13.2 Events at each step of an algorithm {#sec-1-13-2}

This layer also carries the events that an algorithm emits about its own
progress, e.g., a search that sends to a monitor each node it expands and each
node it generates, which may come at the rate of one per step. Such an event is
an aggregate with no role, i.e., a global event (`Role::Other`, all the
effects). The algorithm holds its subject in a `SubjectMember` and emits the
event by `now( e )` (since 0.2.0), the immediate path: the event goes at once
to the
observers that want it, also inside a batch or a mute, with no revision and no
buffer, since batches and mutes are for the changes of a model and the progress
of an algorithm is not one. With `NoObservers`, and with `Static<>` (whose
subject is that of `NoObservers`, since no observer may listen), the member is
empty and `now()` is empty at compile time; hence, the step compiles to its
code with no event. With `Static< M >`, where the monitor $M$ has no mask and
never leaves, `now()` is a call of `on()` of $M$ with no test of liveness (a
constant), and the kinds that $M$ does not observe vanish at compile time;
the call is counted as a delivery (one counter, and a test after it), so
that a change that $M$ makes from its `on()` is told after the event, as
below. The script `bench/zerocost.py` checks the first claim byte for byte
against the step with no event (workload `hook`, run also by the CI), and
shows the second against the step that calls the monitor by hand. The test
`engineered_blocks.mod-tree-steps` checks that a batch does not hold these
events. The cells `modifications steps` of
[§B.1](B-benchmarks.md#sec-B-1) time an emission per call with `NoObservers`,
`Static<>` and one static observer against the step with no event.

### 1.13.3 Translating a hierarchy of classes {#sec-1-13-3}

A client may describe its changes by objects of a hierarchy of classes with a
virtual base (e.g., the changes of a modeling system, each a class derived from
one base), whose types are known only at run time. The class
`DynamicTranslator< Base , S , Fallback , R... >` (since 0.2.0) turns them into
the events of
a subject `S` by a table of rules that the client gives. Each rule is made by
`mod::rule< D >( f )`: an object whose dynamic class is `D` becomes the event
`f( d )`, of any kind of `S` (an event of an inner block too, whose concern and
role are those of its type). Whether an object is a `D` is found by
`dynamic_cast`, or by a test of the client on the base,
`mod::rule< D >( is , f )` (e.g., a type id that the base stores), after which
the object is reached by `static_cast`. Since the rules are tried in their
order, an object that two rules classify takes the event of the first, and one
that no rule classifies gives the event `Fallback` (`Rebuilt` by default).
`translator< Base >( s , r... )` makes the translator with this default. ADS
knows nothing of the client but the base, and the translator is generic over
it.

<span id="alg-1-9"></span>**Algorithm 1.9.** The translation of an object of a
hierarchy of classes by a table of rules (beyond the book).

--8<-- "generated/Modification-DynamicTranslator-translate.pseudo.md"

<span id="lem-1-20"></span>**Lemma 1.20.** *Let each rule of a translator map
an object of its class to an event that describes the change of the object, or
a change that contains it (with the same effects or more), and let `Fallback`
be `Rebuilt`. Then each object told to the translator gives one event: that of
the first rule whose class the object has, and `Rebuilt` when no rule
classifies it. Hence, an observer of `S` that keeps a state correct under the
events of the rules and recomputes its state at `Rebuilt` is correct after each
object, whatever classes the client adds later.*

*Proof.* `translate()` tries the rules in their order by a fold that stops at
the first match (cf. `DynamicTranslator::translate()` in `Modification.h`), and
emits `Fallback` when none matches; the emission goes to the observers of `S`
or to the open batch, as any emission does. After `Rebuilt` the observer
recomputes its state from the structure, which is then correct whatever the
change was, and after an event of a rule it is correct by the hypothesis on the
rule. $\square$

Furthermore, the groups of the client are preserved, since `ADS::batch( t )` on
a translator $t$ opens a batch of its subject. Also,
`translate( first , last )` translates a sequence (of objects or of pointers to
them) in one batch, so that the observers get the net effect of the group,
coalesced by the traits of `S`. Note that a `Rebuilt` inside a group drops the
events of the structure collected before it, by (1.15), since the change it
stands for may have undone them. The count `unclassified()` tells how often
this happened, which one may read as the measure of the rules that the client
still lacks. Finally, the test `engineered_blocks.mod-tree-dynamic` checks the
two forms of the rules, the fallback, the groups, a subject with no observers
(to which no event is built) and a subject that is the relay of an inner block.

Since 0.2.0, `remember()` keeps the rule of each dynamic class once found, by
the address of its `typeid` (the memoized type switch of Solodkyy, Dos Reis and
Stroustrup), so that an object of a class already seen costs one probe of a
table and one test, in place of a test of each rule before its own
(`tests()` counts them). A class is kept only when its rules up to the one it
has (all of them, when it has none) test by `dynamic_cast`, whose answer
depends on the class alone, while a test of the client may depend on the
object; and the index of the rule is kept, not the offset of the cast, so
that a class with a virtual base is reached by its `dynamic_cast` as before.
The test `engineered_blocks.mod-translator-remember` checks the counts, a
class with a virtual base and a rule of the client that stops the memory.

### 1.13.4 Consolidation and summaries of a batch {#sec-1-13-4}

We now consider what an observer does with the events between its queries. An
observer that works at its next query (cf. `lazy`) usually keeps the events in
a queue and consolidates them there; `Pending< L , KeyOf , Compose >` (since
0.2.0) is that
queue, consolidated online. Each event $x$ is pushed as it arrives (by `push( x
)`, or by `on()`, since the holder is an observer itself). Its key $\kappa( x
)$ is found by one probe of a `FlatHashTable`, the first event of a key becomes
its net event, and each later one replaces the net event $y$ of the key by $y
\circ x$, where $\circ$ may give an event of another kind or nothing. When it
gives nothing, the key vanishes until its next event (the *early cutoff* of
the build systems, which stop a change at a target rebuilt to its old value,
[Mokhov et al. 2018](Z-bibliography.md#ref-mokhov2018)), and
an event with no key is kept as it is, in its place; an event separated from
the net event of its key by a barrier, by the commutation of the holder (the
fifth argument, `commute_listed`, `commute_all` or `commute_by`, as for
`coalesceByKey()`),
starts a new net event instead. The key is called exactly once per pushed
event, in their order, so that a key with a state of its own (e.g., the number
of the current run of events) sees each event once. The call `take()` gives the
net events and empties the holder, in the order of their first events
(`Order::First`) or in that of the keys (`Order::Keys`, for the locality of the
observer that applies them). A holder thus replaces the queues that the
observers would otherwise keep and coalesce each on its own. [Algorithm
1.10](01-introduction.md#alg-1-10) gives the push. A slot of the holder keeps
its key, the next slot of the same hash, its net event and two flags, whether
the event has a key and whether the events of the key cancelled, instead of an
optional key and an optional event; the key is kept in an optional only when
its type has no default constructor, so that a probe compares the keys with no
test of presence.

The holder is also the one engine of consolidation of ADS. Its composition
takes one of two forms: it composes two events into one or into nothing, as
above, or it declares `static constexpr bool chains = true` and pushes each
event on a *chain* of the net events of its key (a `Chain< L >`, i.e., a
`SmallVector` of up to two events inside itself), which it may lengthen,
shorten or empty (the concept `chain_composition`); in the second form the
first event of a key, and an event with no key, are pushed on an empty chain,
and `take()` gives the events of the chains, each in its order. Three entry
points are written on it: `coalesceByKey( B , key , compose )` is a holder fed
the history $B$ and emptied once; the rule (1.15) of a batch reduces each run
of events of items by a holder keyed by the handle, whose composition pushes
an event by the rules of (1.15) and whose commutation is `commute_all` (in a
run, the events of distinct handles commute); and the coalescing of a tree of
blocks ([§1.13.1](01-introduction.md#sec-1-13-1)) groups the events by a
holder keyed by the tag and the index of their block, whose composition
appends each event to its chain, before each block is coalesced by the rule of
its list. [Lemma 1.21](01-introduction.md#lem-1-21) is proved once for the
holder, and the three entry points are its instances.

A holder keeps its slots and its table after `take()`, and a subject keeps,
from one batch to the next, the holder of the runs of (1.15), the vectors of
its flush (the events collected, the net events, those of the kinds that an
observer wants and those put in order for an observer with
`erasures_first`) and the arena of the copies of the bulk handles, which
`reset()` makes one chunk of the total size of its chunks. Hence, once a
batch has been sent, a later batch whose events need no more memory (as many
events, as many handles in a run, bulk copies of no more bytes) allocates
nothing in the steady state, as long as each handle has at most two net
events (the chains are slots of the holder, and a third event leaves the
`SmallVector` of its chain) and the observers take single events or spans of
the variant (an observer of spans of one kind receives a vector built for the
call). The memory is that of the largest batch seen, and the subject gives it
back by `shrink()` (since 0.2.0), after which the next batch allocates it again
(the
holder has its own `shrink()`). The coalescing of a tree of blocks and a rule
that a list writes itself (`coalesce_traits`) still return a new vector per
batch, and so does a batch that an observer closes on the same subject while
the subject sends, which uses vectors of its own instead of those in use.
The test `engineered_modification.mod-no-allocation` replaces the global
`operator new` with a counter around 1000 batches of the same shape (with
insertions, changes folded into them, erasures that cancel some of them and
two bulk insertions), observed by one static and one dynamic observer, and
counts no allocation after the first batch.

<span id="alg-1-10"></span>**Algorithm 1.10.** The online consolidation of an
event by `Pending` (beyond the book).

--8<-- "generated/Modification-push.pseudo.md"

<span id="lem-1-21"></span>**Lemma 1.21.** *Let $B$ be the events pushed into a
`Pending` since its last `take()`, in their order, and split the events of
each key into *groups*: a group opens at the first event of the key and at
each later event $x$ such that some event placed in a slot after the last
slot of the key does not commute with $x$ (a barrier; with `commute_by`, such
that some net event held there commutes with $x$ neither by the table nor by
the predicate), and it holds the
events of the key up to the next opening. Then (i) the holder has one slot per
group and one per event with no key, in the order of their first events;
(ii) the slot of a group $x_1 , \ldots , x_r$ holds the fold of the
composition on it, i.e., with two events composed into one, $x_1$ composed
with $x_2$, and so on, an event that follows nothing taking the place of the
net event, and, with a chain, the chain obtained by pushing $x_1 , \ldots ,
x_r$ in this order on an empty one; (iii) `take( Order::First )` gives the
contents of the slots in their order, and `take( Order::Keys )` the same in
the increasing order of the keys (those with no key last, in their order).
Each event costs one expected probe of the table, a scan of the slots of its
hash, the test of the barriers and one call of the composition. Hence: (a)
`coalesceByKey()` gives the net events of (iii), and under the hypothesis of
[Proposition 1.2](01-introduction.md#prop-1-2) they form a history from the
state before $B$ to the state after it, as `take( Order::Keys )` does when the
net events of distinct keys commute; (b) the reduction of a run of events of
items by (1.15), a holder keyed by the handle with `commute_all`, gives one
chain per handle, in the order of the first events of the handles, each made
by the rules of (1.15), which is what the proof of [Lemma
1.15](01-introduction.md#lem-1-15) assumes; (c) the grouping of a tree of
blocks, keyed by the block with `commute_all` and the chains appended, gives
the blocks in the order of their first events, each with its events in their
order.*

*Proof.* `Pending::push()` keeps, for each key, the last slot made for it,
and adds each later event of the key to that slot when the test of the
barriers allows it, i.e., when no event placed in a later slot has a kind
that does not commute with it, and makes a new slot otherwise; an event with
no key always makes a new slot. This is the definition of the groups, and
the slots are appended in the order in which they are made, which gives
(i). Adding an event to a slot composes it with the net event (or makes it the
net event when the slot holds none), or pushes it on the chain, by `into()`;
by induction on the events of the group this gives (ii). The call `take()`
reads the slots in their order, or in that of a stable sort of their keys,
moves their contents out and empties the slots, the table and the barriers,
which gives (iii). As for (a), `coalesceByKey()` is a holder fed $B$ and
emptied once, and the claim is [Proposition 1.2](01-introduction.md#prop-1-2).
As for (b) and (c), with `commute_all` there are no barriers, and therefore
each key has exactly one group, its events in their order. $\square$

A holder may also keep a summary of the events pushed since its last
`take()`, its sixth argument: none by default (`NoSummary`), and with
`EffectSummary` (since 0.2.0) the union of their effects, by `effects( e )`,
and the number
of the events with each effect, as the `Group` of a batch has them, at the
cost of one OR and at most four increments per event. These are the effects
of the events pushed, which contain those of the net events, since an event
whose key cancels still counts; hence, an observer that is told the changes
over several batches, and outside them, decides on the summary of all of
them at its next query. A client adds a classification of its own by
`ClassSummary< Classify , B >` (since 0.2.0), whose functor gives the classes
of each event
of the list as bits (e.g., what a change of a model means for a search, which
depends on the sense of the model, a state that the functor holds and that
the holder takes at its construction): the summary then also keeps the union
of the classes and the number of the events in each of the first $B$
classes, at the cost of one more OR and one increment per class of the event,
and `take()` empties it and keeps the functor, whose state the client may
change through `summary()` between two events. The summary of the queue of an
observer is thus the one place where the classes of the events of several
batches are gathered, which a summary at the close of each batch could not
be, since the observer would still have to join those of the batches; with
`NoSummary`, the default, the holder keeps nothing and does nothing per
event.

The same early cutoff holds for a batch: a block, or a whole batch, whose
events net to nothing sends nothing, i.e., no observer gets `group_begin()`,
`group_end()` or `on( s )` for it (cf. `engineered_blocks.mod-tree-pending`).
Furthermore, the `Group` that `group_begin()` receives summarizes the net
events of the batch. Its member `effects` (since 0.2.0) is the union of their
effects (of
each event, its direction when it has one, its static mask otherwise) and
`byEffect[ b ]` the number of events with the effect $b$ (`grows`, `shrinks`,
`up` and `down`, in this order). An observer can thus choose between a repair
and a computation from scratch in $O( 1 )$, before it reads any event. The
policies see the same summary at the close of a batch, in their `ReoptStats`
(since 0.2.0).
The policy `EffectsPolicy< P >` (since 0.2.0) computes from scratch (the
subject then sends
`Rebuilt` in place of the events) when the batch has an effect that the
observer does not repair, given by `repairs`, and decides as `P` otherwise.
Finally, an observer that declares
`static constexpr bool erasures_first = true` (since 0.2.0, the concept
`erasing_first< O >` tells it) receives, within
each run of
events of items that commute with each other (by the trait of the list
above), the erasures first, then the changes and then the insertions,
which is the order in which the batch-dynamic algorithms take their updates
(e.g., the deletions of a dynamic connectivity before its insertions, as in
[Acar et al. 2019](Z-bibliography.md#ref-acar2019)).
A structure may impose the same order on every observer (since 0.2.0): one
that declares `static constexpr mod::Linearization linearization =
mod::Linearization::ErasuresFirst` (or `InsertionsFirst`, the insertions,
then the changes, then the erasures) has the net events of each of its
batches sent in that order, since the order of their first events need not
be a valid history of the structure. On the forest $\{ [ 1 , 2 ] \}$ of
`LinkCutTree` the batch `link( 0 , 2 )`, `cut( 0 , 2 )`, `link( 0 , 1 )`,
`cut( 1 , 2 )`, `link( 0 , 2 )` has the net events $+[ 0 , 2 ]$,
$+[ 0 , 1 ]$, $-[ 1 , 2 ]$ in that order, whose second closes a cycle on a
copy of the forest; `LinkCutTree` declares `ErasuresFirst`, and
`engineered_emitters_forest.emit-linkcut-order` replays random batches on a
second link-cut tree with no cycle. The run engine of the batches follows
the commutation that the list declares by `commute_traits` (since 0.2.0;
before, it joined every event of a handle across the events it does not
commute with, as `commute_all` does), as `Pending` does.

An observer that wants only some kinds misses the others by design; one
that keeps a copy of its structure must hear them all. An observer that
declares `static constexpr bool view = true` (the concept `mod::view`, since
0.2.0) hears each kind of event of its structure that it has no `on()` for
as `Rebuilt`, but the kinds of no effect and those it lists in
`ignores_modifications`, and a view with no `on( Rebuilt )` does not
compile; hence, a new kind of event added to a structure reaches a view as
a rebuilding instead of being dropped. The observers of a block attached by
`attachAt()` hear the `Rebuilt` of the structure itself, outside a batch,
in one and at the end of a mute, since every block may have changed, and
are asked by `prepare()` and `audit()` as those of the root (since 0.2.0;
before, they heard none of the three); attaching one whose list has no
`Rebuilt` to a structure that has it does not compile. [Table
1.8](01-introduction.md#tab-1-8) gives what each observer of the library does
on each event of its structure.

<span id="tab-1-8"></span>**Table 1.8.** The observers of the library and
the events of their structures: ins., era., chg. an insertion, an erasure,
a change of an item, bulk the erasure of a set of places, view one that
hears as `Rebuilt` the kinds it has no `on()` for; a reoptimizing observer
queues every event of the graph and works at its next query.

| observer | structure | ins. | era. | chg. | bulk | `Cleared` | `Rebuilt` |
|----------|-----------|------|------|------|------|-----------|-----------|
| `FenwickObserver` (view) | `ObservableArray` | appended | the last removed | the value set | as `Rebuilt` | emptied | stale, built again from the array at the next query |
| `PositionIndex` | `ObservableArray` of pointers | indexed | removed | moved | places renumbered | emptied | emptied and stale until `assign()` |
| `TableHeap` | `ObservableArray` or a table | `update()` | removed from the heap | `update()` | not heard | emptied | the keys read again |
| `MaterializedAggregate` | `JoinTree`, `BTree`, `BTreeMap`, `DenseHashMap` | combined | inverted, or stale (monoid) | both, or stale (monoid) | | identity | stale, recomputed at `value()` |
| `LemonMirror` (view) | `ObservedGraph` | node or arc added | node or arc erased | weight set | | | dirty, built again at the next read |
| `NetworKitMirror` (view) | `ObservedGraph` | applied, and told to the dynamic algorithms | applied, told | applied, told | | | dirty, built again at `graph()` |
| `MinCostFlowObserver` | `ObservedMap`, `LemonTap` | reset at the next solve | reset | warm cost, capacity or supply | | reset | reset |
| `ShortestPathsObserver` | a graph | queued: a lighter arc a seed | queued: the subtree of a tree arc repaired | queued: raised tree arc repaired, lowered a seed | | | from scratch at the query |
| `SpanningForestObserver` | a graph | queued: a link or a swap on its cycle | queued: a replacement edge | queued: the cycle or cut rule | | | from scratch at the query |
| `MaxFlowObserver` | a graph | queued: capacity of the pair moved | queued, as ins. | queued: warm flow if the cut grows or the flow is cut | | | from scratch at the query |
| `AssignmentObserver` | a bipartite graph | queued: the cost set | queued: infinite cost | queued: the cost set | | | all the rows again |
| `UndoLog` | any with `apply()` | recorded | recorded | recorded | a hole | a hole | a hole |
| `Shadow` | any | forwarded to both | forwarded | forwarded | forwarded | forwarded | forwarded |

An empty cell is an event that the structure does not emit. On a graph with
parallel arcs (`StaticGraph`, a multigraph of Boost.Graph through `FromBGL`)
the reoptimizing observers keep for each pair the least weight of its arcs
(the forest and the assignment) or their total (the flow), as
[§14.13.2](14-graph.md#sec-14-13-2) says.

<span id="lem-1-22"></span>**Lemma 1.22.** *(i) The `effects` of the `Group` of
a batch contains the effects of every event that an observer of the batch
receives, and `byEffect` counts the events of the batch with each effect.
Hence, a decision of `EffectsPolicy` that the batch needs no computation from
scratch holds for the events of any observer. (ii) The events that an observer
with `erasures_first` receives form a history from the state before the batch
to the state after it, under the hypothesis of Lemma 1.15. (iii) If the
states that a structure allows are closed under subsets (e.g., the forests,
the matchings), every prefix of its net events in the order of
`ErasuresFirst` leaves an allowed state; dually for `InsertionsFirst` and
the states closed under supersets.*

*Proof.* (i) `summarize()` computes the union and the counts on the net events
$C$ of the batch, of which each observer receives a part (the kinds that it
wants); the union over a part is contained in that over $C$. (ii) `byRole()`
reorders only within a run of events of items, between two global events, which
it leaves in place, and a run also ends before an event whose kind does not
commute, by `commutes_v< L , X , Y >` (the trait of the list, or the roles with
no declaration), with the kind of an event already in it. In such a run the
events of distinct handles commute, and the net events of one handle, its
chain in the engine ([Lemma 1.21](01-introduction.md#lem-1-21) (b)), are, by
(1.15), at most an erasure followed by an
insertion, a change per attribute, or an insertion, whose order the partition
(erasures, changes, insertions) keeps, since it is stable within each part.
(iii) Let $S_0$ and $S_1$ be the allowed states before and after the batch,
$E$ the items erased and $I$ those inserted by its net events, so that
$S_1 = ( S_0 \setminus E ) \cup I$. After a prefix of the erasures the state
lies between $S_0 \setminus E$ and $S_0$, a subset of $S_0$; after the
erasures and a prefix of the insertions it is a subset of $S_1$; both are
allowed, since the allowed states are closed under subsets (the changes of
an item leave the set of items as it is). The dual statement follows by
exchanging the two roles. $\square$

We remark that the summary is an over-approximation for an observer that wants
only some kinds: its decisions are then conservative, i.e., it may compute from
scratch where a repair would have sufficed, never the other way round.

### 1.13.5 Events for searches and optimization {#sec-1-13-5}

An observer that searches or optimizes (a shortest path, a branch and bound, a
heuristic that bounds a distance) asks of a batch less than its events: whether
what it holds is still true. Since 0.2.0, `mod::validity( m , s )` answers it
in $O( 1 )$ from the union $m$ of the effects of a batch
(`mod::Group::effects`) and the sense $s$ of the problem
(`mod::Sense::minimize` or `maximize`), the values being those in which the
objective does not decrease (the costs of the items that a solution uses): a
solution stays feasible unless the structure may
shrink; the bound of a relaxation (from below when minimizing) stays valid
unless $m$ meets `mod::loosening( s )`, i.e., `grows` and `down` when
minimizing, since only a new item or a cheaper one can lower the optimum; and
the value of the incumbent stays a bound from the other side unless $m$ meets
`mod::tightening( s )`, i.e., `shrinks` and `up`. A batch of raises is thus
certified for a lower bound before one of its events is read. When a bound must
move, `mod::shiftedBound< s >( b , E , u )` moves the bound $b$ of an objective
$\sum_e c_e x_e$, with $0 \le x_e \le u$ and a feasible set that does not
change, by the changes $E$ of the costs in $O( |E| )$ time: it subtracts
$u \sum ( c_e - c'_e )$ over the costs lowered when minimizing (adds $u \sum (
c'_e - c_e )$ over those raised when maximizing), which is valid since $c' x
\ge c x - u \sum_{c'_e < c_e} ( c_e - c'_e )$ for every feasible $x$, the bound
of a stored certificate moved by weak duality, as the capability
`bound_certified` of [§14.13.2](14-graph.md#sec-14-13-2) asks.

Many items may share one cost, e.g., all the transitions of an operator of a
planning task, or all the arcs of a class. The event
`mod::LabelChanged< Lb , A , V >` (since 0.2.0) is the change of the attribute
$A$ of every item of the label $\ell$, of the kind `Lb`, told once instead of
once per item: it is the change of the handle $\ell$ in the inner block $\ell$
of the tag `mod::Labelled< Lb >`, an array of blocks numbered by the labels
(`mod::labelChanged< Lb , A >( l , from , to )` makes it). Hence, the machinery
of the blocks ([§1.13.1](01-introduction.md#sec-1-13-1)) routes it: an observer
attached to one label by `attachAt< mod::Labelled< Lb > >( l , o )` receives
the changes of that label alone, found by one probe of the table of the
blocks, and as their net effect at the close of a batch; one attached to the
structure receives them all; and a list that has `Rebuilt` also has
`mod::LabelRebuilt< Lb >`, by which the observers of a label hear it. An
abstraction that projects away most operators, say, attaches to the labels it
keeps and is never told of the others, so that the delivery of a change costs
the observers of its label and not all of them.

The class `RelaxationRelay< O , L , s , P >` (since 0.2.0) stands between a
structure and an observer $O$ that holds a relaxation of a problem of the sense
$s$ (an abstraction, a heuristic, a bound). An event that may loosen the
problem reaches $O$ at once, after the queue only when the queue holds an
event of the same item or of a kind with which it does not commute (by
`mod::commute_traits`), so that $O$ reads the values of each item in their
order, and a decrease of one cost does not send the raises of the others. The
items queued are kept in a filter of at least $n$ bits, exact on the integral
handles in $[ 0 , n )$; any other handle is hashed under a fixed seed, so that
a false positive only sends the queue first, at the same events in every run.
An event that cannot loosen the problem is queued, and the queue reaches $O$
as its net effect, by the traits of $L$, when the recompute policy $P$ finds
it too long for an instance of size $n$ (`scratch()` on the count of the
events queued), at `flush()`, or never, by `drop()`. The relaxation stays
valid throughout: a change that only tightens the problem cannot lower its
optimum, so that a bound valid before it is valid after it, and every change
that may lower the optimum reaches $O$ before it returns. Of course, the bound
grows looser while the queue grows, which is what the policy trades against
the work of $O$; an abstraction whose costs are the least over their preimages
(`mod::reduce::min`) is the case where a raise can be left out forever and a
decrease cannot. The bulk events and the permutations, whose spans live only
during the call that tells them, are never queued (`mod::self_contained_v`).

Three more pieces serve long runs and other threads. `Shadow` checks an
incremental observer against one that computes from scratch at each query,
about twice the work; with `every( k )` (since 0.2.0) the observer from scratch
hears no event and is told `Rebuilt` after one batch in $k$, the queries in
between are not compared (`counts().skipped`), and the audit costs about $1 +
1 / k$ times the work, so that it can stay on in a long run. `mod::EventLog< L
>` (since 0.2.0) is an observer that keeps the net events of each batch as a
record, 16 bytes per batch and $1 + \mathrm{sizeof}( E )$ per event of the kind
$E$, writes them to a file as a structure of [§23](23-external.md#ch-23)
(`Persistent`), and replays them by `replay()` into the `apply()` of a copy of
the structure, which gives every program that reads it the same trace of
changes; an event whose bytes are not its value (`mod::loggable_v` false) is
logged as `Rebuilt`, and a log is read on a machine of the byte order that
wrote it. Finally, `mod::Deferred< L , Inbox >` (since 0.2.0) is an observer
whose `on()` any thread may call: it stores the event in an inbox of many
producers and one consumer (`MPSCInbox` or `OrderedMPSCInbox` of
[§24](24-concurrent.md#ch-24)), at the cost of a push, and its consumer reads
by `take( f )` the net effect of the events stored since its last take. The
events of one producer keep their order, those of two producers only in an
`OrderedMPSCInbox`; and since the observer runs after the change, there is no
`prepare()`, no inverse and no strong guarantee, which the events need not
give, as they carry their old values. The tests
`engineered_modification.mod-validity`, `mod-relaxation-relay`,
`mod-shadow-every`, `mod-event-log` and `mod-deferred`, and
`engineered_blocks.mod-label-events`, check these pieces.

## 1.14 Capabilities {#sec-1-14}

An algorithm that takes a structure as a parameter of its type may choose its
faster path at compile time from what the structure offers, and
`Capabilities.h` (beyond the book) gives the vocabulary of these choices,
shared by all the areas. A concept of C++20 decides a matter of syntax but not
one of meaning, since a `rank()` that scans the items satisfies the same
concept as one that reads a counter. Hence we distinguish three kinds of
capability. A *syntactic* capability is a concept on members, e.g.,
`splittable< S >` and `joinable< S >` for `split()` and `join2()` of the trees
of [§8.12](08-tree.md#sec-8-12), `undoable< S >` for the `checkpoint()` and
`rollback( t )` that the batches of [§1.13](01-introduction.md#sec-1-13) use,
and `addressable< Q >` for the handles of a priority queue with `decrease()`,
`increase()` and `erase()`. The others of this kind are the bulk operations,
`rank()` and `select()`, `prefetch()`, the operations of the node tables of a
search (`erasable< T >`, `epoch_clearable< T >`) and those of the graphs
(`in_arcs< G >`, `batch_updatable< G >`). A *semantic* capability, which the
syntax cannot show, is an explicit opt-in of the structure, as
`std::ranges::enable_borrowed_range` is in the standard library. It is a
variable template that the structure specializes, such as
`enable_stable_references< S >` (the items keep their addresses, a handle may
be a pointer and the structure never emits `Relocated`) and
`nonmonotone_values< T >`, or a static member that it declares, such as
`S::monotone`, the only direction in which its values move, by which an
observer compiles out the path of the other direction. A structure that
declares none of them gets the conservative answer. We remark that a concept
whose members no structure of ADS has yet (at present
the bulk insertions and erasures, `range_actionable< S , A >`,
`snapshotable< S >`, `in_arcs< G >` and `stable_edge_ids< G >`) is defined
all the same, since it is the name under which the
next structure will be found.

The capabilities of the incremental searches have models of their own
(since 0.2.0), which [§1.15.5](01-introduction.md#sec-1-15-5) describes
with their events. `batch_extract< Q >` is modeled by `IndexedDaryHeap`,
`RadixHeap`, `DialQueue` and `BucketQueue` (by its first key):
`extract( theta , out )` removes the items of priority at most $\theta$ by
increasing priorities.
The two monotone queues read the least key without taking it for
extracted, and therefore the keys pushed after a band need only be not
smaller than its last one. `monotone_extract< Q >` is modeled by `RadixHeap`
and `DialQueue`, whose `rebase( k )` places the items again for the base
$k$ (a key below the last one extracted, but not below any key in the
queue). In turn, `rekeyable< Q >` is modeled by `IndexedDaryHeap`, whose
`rekey( f )` recomputes every key and makes the heap again from the bottom
in $O( s )$ time. The queue of the LaB-PQ of [Dong et al.
2021](Z-bibliography.md#ref-dong2021), which reads the keys from the table of
the search instead of holding them, is `TableHeap< T , D >`, a model of
`observes_values< Q >` and an observer of an observable table. As for the
opt-in `nonmonotone_values< T >`, `ConcurrentCuckooTable` declares it: its
lookups read each pair under the version of its region (a seqlock) or under
its lock, and a value that holds a distance and a parent together is thus
read whole even when the distance rises. The shift of all the keys in
$O( 1 )$ needs an offset that every insertion and every read of a key pays
for; hence `shiftable_keys< Q >` is modeled by `DaryHeap`, `IndexedDaryHeap`,
`BucketQueue` (by its first key) and `IndexedHeapPair` only with the shift
policy `ShiftKeys` of `KeyShift.h`, by which the queue stores each key less an
offset that `shift_all( delta )` moves, while with `NoShift`, their default,
the offset is an empty member and the code is that of the plain queue. In turn,
`filterable< Q >` (since 0.2.0) asks `drop_if( pred )`, the removal of the
items that a
predicate selects in $O( n )$ time by one pass and one construction of the
heap (a restriction of the open list of a search, at its next solve); the
three heaps model it ([§9.4](09-priority.md#sec-9-4) and
[§9.5](09-priority.md#sec-9-5)).

A third kind is a property that a wrapper must pass on without knowing it,
because a wrapper written today cannot list the properties of the structures
of tomorrow. We call it a *query*, `s.query( tag )`, after the environments of
P2300 ([Dominiak et al. 2024](Z-bibliography.md#ref-dominiak2024)). Its tag
derives from `forwarding_query` (`stable_references_t`, `thread_safe_reads_t`,
`rank_complexity_t` or `event_set_t`), the structure answers it by a static
member `query( tag )` if it has one, the tag gives the default otherwise, and
`query_v< S , Tag >` reads the answer at compile time. `ObservedGraph`
forwards every query to the graph it wraps, except the events, which are those
of the wrapper. In turn, `Shadow` composes the answers of its two observers by
the meet of the tag, i.e., the conjunction for the stable references and for
the reads that may run with writes, and the worse of the two classes of time
for `rank()`. The customization point objects in the form of [Niebler
2015](Z-bibliography.md#ref-niebler2015) serve only the operations that a type
which ADS does not own may lack, each with a default (e.g., `reserve( s , n )`
does not act on a `std::list`, and `insert_bulk( s , r )` inserts the items
one by one). Each of them calls the member if there is one, then a free
function found by argument-dependent lookup, and then the default.

Accordingly, we split the PRIORITY QUEUE of [chapter 9](09-priority.md#ch-9)
into two concepts. `PriorityQueue` requires the items, `empty()`, the item of
least priority read and removed, and an insertion with the keys of the order
of the queue (a priority, one or two keys, or none for items ordered by
themselves). It reads them through the customization points `queue_min()`,
`queue_deleteMin()` and `queue_insert()`, which try the members of the book
first and the spelling of the standard library last; hence `DaryHeap`,
`BucketQueue`, `RadixHeap` and `std::priority_queue` model it as they are.
`AddressablePriorityQueue` adds the handles of the book and `decrease()`, and
it is the former concept, with the same meaning for the queues with handles.
How a queue lowers a key is then a capability in its turn, which
`decrease_key_of< Q >()` returns: `native` when `queue_decrease( q , h , p )`
takes its handles (the member `decrease()` of a queue that declares a
`Handle`, else a free function found by argument-dependent lookup, the handle
type being `queue_handle_t< Q >`), `lazy` for a `PriorityQueue` without
them, and `none` otherwise. The customization point has no step on the
spelling of another library, since Boost.Heap calls `increase()` the move
of an item toward the top of its heap, i.e., what ADS calls a decrease
([§1.8.1](01-introduction.md#sec-1-8-1)). On a lazy
queue the item is inserted again with the lower key, and its stale copies are
skipped when they come out. An opt-in `Q::decrease_key` wins over the
inference, and `MultiQueue`, a relaxed queue with no exact `min()`, declares
by it that it is lazy ([Algorithm 1.11](01-introduction.md#alg-1-11)).

<span id="alg-1-11"></span>**Algorithm 1.11.** The capability of a queue to
lower a priority, computed at compile time.

--8<-- "generated/Capabilities-decrease_key_of.pseudo.md"

Neither form is better in general. A lazy queue needs no handles and no
table of positions, at the price of one copy per decrease instead of one
per item, and on sparse graphs it is often the faster of the two ([Chen et
al. 2007](Z-bibliography.md#ref-chen2007)). Hence the frontier of the
shortest paths ([§14.8](14-graph.md#sec-14-8)) and Prim's algorithm take
either form; in the lazy one they keep, for each node, whether it is in
the frontier, and they skip a copy of a node that is not.

<span id="lem-1-23"></span>**Lemma 1.23.** *Let the priorities of the
copies be the pairs $( d , v )$ of a distance and a node, where a copy of
$v$ is inserted at each fall of its distance. Then the lazy frontier extracts
the same nodes, in the same order and with the same counts, as a native
one.*

*Proof.* The distance of a node only falls, and therefore the copy of $v$
inserted last has the least priority among the copies of $v$ in the queue;
while $v$ is in the frontier, that copy carries the priority $( d_v , v )$
which the native queue holds. When $v$ leaves the frontier, its other
copies have larger priorities and are skipped, and if $v$ enters it again
(with negative weights) its new copy is again the least of its copies.
Hence, at each extraction, the least copy of a node in the frontier is the
least entry of the native queue (the pairs are distinct), and the stale
copies before it are skipped and not counted; the additions and the
decreases are the calls of the prototype, which are the same in both.
$\square$

[Table 1.9](01-introduction.md#tab-1-9) lists all the names of
`Capabilities.h`, with what each one requires or answers; the
customization points `reserve`, `prefetch` and `insert_bulk`, and the
object `query`, are in the namespace `ADS`, as the concepts are.

<span id="tab-1-9"></span>**Table 1.9.** The names of `Capabilities.h`:
S marks a syntactic capability (a concept on members), O an opt-in, Q a
query or its tools, T a type or a customization point; $S$ is a
structure, $Q$ a queue, $T$ a table of nodes and $G$ a graph.

| Name | Kind | Requires or gives |
|---|---|---|
| `mod::list<E...>` | T | a list of event types (cf. [§1.13](01-introduction.md#sec-1-13)) |
| `key_type_t<S>` | T | `S::Key`, else `S::key_type`, else `S::value_type`, else `std::size_t` |
| `modifications_of<S>` | T | `S::modifications`, else the empty list |
| `priority_t<Q>` | T | `Q::Priority`, else `Q::Key` (since 0.2.0), else the items of $Q$ |
| `enable_stable_references<S>` | O | the items keep their addresses (false by default) |
| `nonmonotone_values<T>` | O | the values of the nodes may also rise (false by default) |
| `monotone_of<S>()`, `declares_monotone<S>` | O | the bits `up` and `down` of `S::monotone`, all bits by default |
| `forwarding_query`, `forwarding_query_tag<T>` | Q | the base of the tags, and the concept of a tag |
| `stable_references_t`, `thread_safe_reads_t`, `rank_complexity_t`, `event_set_t` | Q | the four tags, and the objects `stable_references`, `thread_safe_reads`, `rank_complexity`, `event_set` |
| `complexity` | Q | `constant`, `logarithmic`, `linear`, the answer of `rank_complexity_t` |
| `query_v<S, T>`, `query` | Q | the answer of $S$ to the tag $T$, at compile time and as an object |
| `meetable_query<T>`, `query_meet_v<A, B, T>` | Q | a tag with a meet, and the answer of a composition |
| `reserve`, `prefetch`, `insert_bulk` | T | the member, else a free function found by ADL, else the default |
| `bulk_insertable<S>`, `bulk_erasable<S>` | S | `insert_bulk(r)`, `erase_bulk(r)` |
| `splittable<S>`, `joinable<S>` | S | `std::move( s ).split( k )`, `S::join2( l , r )` |
| `rankable<S>`, `selectable<S, G>` | S | `rank(k)`, `select(i)` (and `augSelect(p)` with an augmentation $G$) |
| `prefetchable<S>`, `reservable<S>` | S | `prefetch(k)`, `reserve(n)` |
| `augmented_by<S, G>`, `range_actionable<S, A>` | S | `augRange(lo, hi)` with `S::Augmented` equal to $G$, `applyRange(lo, hi, a)` |
| `decrease_key_kind`, `decrease_key_of<Q>()` | T | `none`, `lazy`, `native` ([Algorithm 1.11](01-introduction.md#alg-1-11)) |
| `addressable<Q>` | S | an `AddressablePriorityQueue` with `increase(h, p)` and `erase(h)` |
| `observes_values<Q>` | S | `update(id)`, the key of an item read again from the table |
| `batch_extract<Q>`, `shiftable_keys<Q>` | S | `extract(theta, out)`, `shift_all(delta)` |
| `filterable<Q>` | S | `drop_if(pred)`, with the number of the items removed |
| `monotone_extract<Q>`, `rekeyable<Q, F>` | S | a `PriorityQueue` with `rebase()`, `rekey(f)` |
| `erasable<T>`, `epoch_clearable<T>` | S | `erase(k)`, the policy `T::Clear` with `epoch()` |
| `undoable<S>`, `snapshotable<S>` | S | `rollback( s.checkpoint() )`, `snapshot()` |
| `in_arcs<G>`, `stable_edge_ids<G>`, `batch_updatable<G>` | S | `forEachIn(v, f)`, `arcId(u, v)`, `batch()` |

## 1.15 Structures that tell their changes {#sec-1-15}

We now describe the first structures of ADS that emit the events of
[§1.13](01-introduction.md#sec-1-13) from inside their mutators, namely the
indexed heap of [§9.5](09-priority.md#sec-9-5) and an array. Such events
feed aggregates, of which we give two, the prefix aggregates of an array and
the aggregate of a sliding window. Each aggregate is written once for any
associative operation, and the rule by which it absorbs a change is chosen
at compile time from the algebra of the operation, which `Algebra.h` names
by concepts in the manner of `Capabilities.h`
([§1.14](01-introduction.md#sec-1-14)).

### 1.15.1 The indexed heap and the observable array {#sec-1-15-1}

`IndexedDaryHeap< K , D , Policy >` takes a subject policy as its last
parameter, `NoObservers` by default, and declares the events
`Inserted< int , K >`, `Erased< int , K >`, `KeyChanged< int , K >`,
`Relocated< std::size_t >`, `Cleared` and `Rebuilt`. Its ids are the handles
of the events, which are stable while an id is in the heap. Hence, an observer
that needs the keys only (e.g., an index of the open nodes of a search,
usually by another order) may follow the heap through the first three events,
which `push()` sends, `erase()` and `pop()` send after the removal, and
`decrease()`, `increase()` and `update()` send. The places of the vector are
internal maintenance of the heap, which never travels on the optional channel;
`Relocated` carries them only to an observer that wants them, since otherwise
each level of a walk would build an event. We remark that a relocation is an
exchange, i.e., `Relocated( p , q )` swaps the contents of the places $p$ and
$q$, an empty place included. Also, the event of the item comes before those
of its walk: the new item is at the place $s$ after the last one, the key
changes where the item is, and an erased item leaves its place empty.

<span id="lem-1-24"></span>**Lemma 1.24.** *Let an observer keep a copy $M$ of
the vector of the ids of the heap, place an inserted id at the place $s$,
empty the place of an erased id and exchange $M[p]$ and $M[q]$ at each
`Relocated( p , q )`, dropping the empty places at the end. Then, after each
operation, $M$ is the vector of the ids of the heap, and the operation sends
at most $\lceil \log_D ( ( D - 1 ) s + 1 ) \rceil + 1$ events.*

*Proof.* A walk up from the place $i$ with the item $x$ moves the parent
$p$ of $i$ down to $i$ and goes on from $p$. If we think of $x$ as being at
$i$, this is the exchange of $x$ with its parent, and the walk down is the
same with the least child. `push()` puts $x$ at the place $s$ and walks up
from it, while a change of key walks from the place of the item. An erasure
(and `pop()`, the erasure of the root) empties the place $i$ of the item,
then moves the last item from the place $s - 1$ to $i$ and walks from
there. This move is the exchange of the last item with the empty place,
which the first `Relocated` carries. Hence the events of an operation are,
in order, the exchanges whose composition is the change of the vector, and
their number is that of the levels walked, i.e., at most the height of the
heap ([§9.4](09-priority.md#sec-9-4)), plus one. $\square$

The lemma covers the operations of one item. `rekey( f )` and `drop_if( pred
)`, which make the order of the whole heap again by the construction of
Floyd, send `Rebuilt` to an observer that wants `Relocated` (the latter after
the `Erased` of each id removed), and the observer then copies the vector
again; with the shift policy `ShiftKeys<>` the events carry the keys as they
are read, and `shift_all( delta )` sends `Shifted< Key , K >`, which moves the
keys and none of the places ([§9.5](09-priority.md#sec-9-5)).

The walk that emits is a second instance of the template of the walk, called
only on the path on which someone wants `Relocated`. As in the other
mutators, each operation of the heap tests `listened` of its events before it
tests `live`, and with `NoObservers` both tests vanish at compile time. By
the check of zero cost of `bench/zerocost.py` we compare the heap of today
with the heap of the tree before the subject policy. With `NoObservers` the
instructions that callgrind counts for one update, one `pop()` and one
`push()` are the same in the two trees (389.07 with GCC 13.3, 340.19 with
Clang 18.1), and the code of `push()`, `decrease()`, `increase()`, `erase()`
and `pop()` is the same byte for byte, the padding after the last instruction
excluded.

The simplest structure that emits is `ObservableArray< T , Policy >`, a vector
whose writes go through the subject policy, with the index as the handle and as
the key. `set(i, v)` and `add( i , d )` send `Assigned` with the value before
and the value after, `push_back()` sends `Inserted`, `pop_back()` sends
`Erased` after the removal, and `erase_bulk( I )` (since 0.2.0), which removes
the values of the strictly increasing indices $I$ and moves the others back in
one pass,
sends `BulkErased` of $I$ after the removal; `clear()` and `assign()` send
`Cleared` and `Rebuilt` ([Algorithm 1.12](01-introduction.md#alg-1-12)). Its
reads are those of the vector, and `apply( e )` makes the change of an event,
by which an `UndoLog` of the array brings it back to a checkpoint. The array
inserts and erases one value at its end only, and `BulkErased` bounds the runs
of the coalescing as the other global events do; hence, an index never changes
meaning within a run of a batch, and the coalescing of (1.15) applies as it
does to a structure with stable handles (cf. [Lemma
1.15](01-introduction.md#lem-1-15)). For instance, two writes of one index
become one `Assigned`, while an append and a removal cancel. An array of
pointers is followed by the `PositionIndex` of [§7.6](07-dictionary.md#sec-7-6)
attached to it, for which `BulkErased` is `renumber()`. The aliases of the
events of the array, as those of `FenwickObserver` and of the `LemonTap` of
[Appendix C](C-libraries.md#app-C), are spelled as in every other emitter
(`Assigned`, `Inserted`, `Erased` and `BulkErased`) (since 0.2.0), and the
names that they had before (`Assign`, `Insert`, `Erase` and `BulkErase`) are
kept as aliases marked `[[deprecated]]` (deprecated since 0.2.0 in favour of
the new names), so that a program written with them still compiles, with a
warning.

```cpp
// declarations of <ADS/sequence/ObservableArray.h>
template< class T , class Policy = NoObservers >
class ObservableArray
{
 public:
 using Assigned = mod::Assigned< std::size_t , T >;
 using Inserted = mod::Inserted< std::size_t , std::size_t , T >;
 using Erased = mod::Erased< std::size_t , std::size_t , T >;
 using BulkErased = mod::BulkErased< std::size_t >;
 template< class... O >
 explicit ObservableArray( std::size_t n = 0 , const T & v = T() , O &... o );
 std::size_t size( void ) const;
 const T & operator[]( std::size_t i ) const;
 const std::vector< T > & values( void ) const;
 void set( std::size_t i , const T & v );
 void add( std::size_t i , const T & d );
 void push_back( const T & v );
 void pop_back( void );
 void erase_bulk( std::span< const std::size_t > I );
 void clear( void );
 template< std::input_iterator I >
 void assign( I first , I last );
 void apply( const Assigned & e );
 // subject(), attach() and detach(): those of mod::Observed
 };
```

<span id="alg-1-12"></span>**Algorithm 1.12.** A write of the observable
array, in the pattern of the mutators of [§1.13](01-introduction.md#sec-1-13).

--8<-- "generated/ObservableArray-set.pseudo.md"

With `NoObservers` a write of the array is that of the vector it holds: the
check of zero cost counts 10 instructions per write with GCC and 6 with
Clang, as for a plain `std::vector`, the code of `set()` is the same byte
for byte, and the same holds with a static observer that does not want
`Assigned`; with `Dynamic<>` and nobody attached, a write costs 14 and 15
instructions, the load and the test of the union of the masks included.
The same holds under a mute with observers attached at run time, since the
mute clears that union (since 0.2.0, [§1.13](01-introduction.md#sec-1-13)),
and a batch of writes alone is coalesced by one probe per write, with no
chain per index.

### 1.15.2 The algebra of the aggregates {#sec-1-15-2}

An aggregate is the combination $a_1 \oplus \cdots \oplus a_n$ of some values
by an associative operation with an identity $e$, and its update after a
change depends on the algebra of $\oplus$ rather than on the structure that
keeps it. `Algebra.h` (beyond the book) names the algebras by concepts on the
static members of a type `G`; they refine the augmentations of `JoinTree`
([§8.12](08-tree.md#sec-8-12)), which are monoids as they are, and they are
those by which `assign()` of the tree and `MaterializedAggregate` choose their
updates ([§8.12.7](08-tree.md#sec-8-12-7)). A `Monoid` has `identity()` and
`combine()`, and a `CommutativeMonoid` declares the flag `commutative`. A
`Group` has `inverse()`, an `AbelianGroup` is both, and a `Selective` monoid
declares `selective`, the promise that $a \oplus b$ is always $a$ or $b$
(e.g., the least of two values). An `Action< A , G >` is a monoid of maps on
the values of $G$, with the identity map, the composition and the application
of a map to the aggregate of $n$ values, i.e., the ingredients of the lazy
updates of a range. Finally, `exact_v< G >` is false for the floating point
values, whose groups accumulate the rounding errors of the inverses. These
flags are opt-ins, since no syntax shows that an operation commutes or
selects. Of course, the concepts do not prove the laws; the tests check them
on `SumOf< T >` (an abelian group), on `MinOf< T >` and `MaxOf< T >`
(selective commutative monoids), and on operations that do not commute.

```cpp
// declarations of <ADS/Algebra.h>
template< class G >
concept Monoid = requires( const typename G::Value & a )
{ ... };
template< class G >
concept CommutativeMonoid = Monoid< G > && detail::commutativeFlag< G >();
template< class G >
concept Group = Monoid< G > && requires( const typename G::Value & a )
{ ... };
template< class G >
concept AbelianGroup = Group< G > && CommutativeMonoid< G >;
template< class G >
concept Selective = Monoid< G > && detail::selectiveFlag< G >();
template< class G >
inline constexpr bool exact_v =
  ! std::is_floating_point_v< typename G::Value >;
template< class T >
struct SumOf
{
 using Value = T;
 static constexpr bool commutative = true;
 static constexpr Value identity( void );
 static constexpr Value combine( const Value & a , const Value & b );
 static constexpr Value inverse( const Value & a );
 };
template< class T >
struct MinOf
{
 using Value = T;
 static constexpr bool commutative = true;
 static constexpr bool selective = true;
 static constexpr Value identity( void );
 static constexpr Value combine( const Value & a , const Value & b );
 };
template< class T >
struct MaxOf
{
 using Value = T;
 static constexpr bool selective = true;
 static constexpr Value identity( void );
 static constexpr Value combine( const Value & a , const Value & b );
 };
```

<span id="lem-1-25"></span>**Lemma 1.25.** *Let $c = x \oplus a \oplus y$
be an aggregate whose operand $a$ becomes $b$, and
$c' = x \oplus b \oplus y$. Then (i) in an abelian group,
$c' = c \oplus a^{-1} \oplus b$; (ii) in a commutative monoid, if
$b = a \oplus d$ then $c' = c \oplus d$; (iii) in a group, if $x = e$ then
$c' = b \oplus a^{-1} \oplus c$, and if $y = e$ then
$c' = c \oplus a^{-1} \oplus b$; (iv) in a selective monoid, the aggregate
of any values is one of them, or $e$ if there is none.*

*Proof.* (i) By commutativity $c = a \oplus x \oplus y$, and therefore
$c \oplus a^{-1} \oplus b = x \oplus y \oplus b = x \oplus b \oplus y$.
(ii) Likewise, $c \oplus d = x \oplus y \oplus a \oplus d = x \oplus ( a
\oplus d ) \oplus y$. (iii) With $x = e$, $b \oplus a^{-1} \oplus c = b
\oplus a^{-1} \oplus a \oplus y = b \oplus y$, by associativity alone, and
symmetrically with $y = e$. (iv) By induction on the number of operands,
since each combination is one of its two operands. $\square$

Lemma 1.25 is the dispatch of the structures that follow. Its first part is
the update of a prefix sum by its difference, and the second the `add()` of a
commutative monoid (e.g., a maximum that is raised). The third is the removal
of the first value of a window and the insertion of the last one
(subtract-on-evict), which needs no commutativity, and the fourth is the
monotone deque of a window of minima. A monoid with none of these properties
can only recombine the parts that a change touches. For a group whose values
are not exact, the inverse does not undo the rounding of the combination, and
the aggregate may drift. In this case the structures recompute it from the
values after `period()` updates, at a cost of $O( 1 )$ amortized per update
when the period is at least the number of values, while the audits of the
tests catch a drift beyond their tolerance.

### 1.15.3 Prefix aggregates {#sec-1-15-3}

`Fenwick< G >` keeps the values $a_0 , \ldots , a_{n-1}$ of a monoid $G$ and,
for $j = 1 , \ldots , n$, the nodes

$$
t_j = a_{j - \lambda( j )} \oplus \cdots \oplus a_{j - 1} , \tag{1.18}
$$

where $\lambda( j )$ is the lowest bit of $j$, i.e., the largest power of 2
that divides it ([Fenwick 1994](Z-bibliography.md#ref-fenwick1994)). For any
monoid the tree answers `prefix( r )`, the aggregate
$\pi_r = a_0 \oplus \cdots \oplus a_{r-1}$ ([Algorithm
1.13](01-introduction.md#alg-1-13)). For a group it also answers
`range( l , r )` $= \pi_l^{-1} \oplus \pi_r$, which needs no commutativity
since $\pi_r = \pi_l \oplus ( a_l \oplus \cdots \oplus a_{r-1} )$. A value
changes by `set()`, by `add()` in a commutative monoid, and at the end by
`push_back()` and `pop_back()`.

```cpp
// declarations of <ADS/sequence/Fenwick.h>
template< Monoid G >
class Fenwick
{
 public:
 using Value = typename G::Value;
 explicit Fenwick( std::size_t n = 0 );
 template< std::input_iterator I >
 Fenwick( I first , I last );
 std::size_t size( void ) const;
 const Value & get( std::size_t i ) const;
 Value prefix( std::size_t r ) const;
 Value range( std::size_t l , std::size_t r ) const
  requires Group< G >;
 void set( std::size_t i , const Value & v );
 void add( std::size_t i , const Value & d )
  requires CommutativeMonoid< G >;
 void push_back( const Value & v );
 void pop_back( void );
 template< std::input_iterator I >
 void assign( I first , I last );
 std::size_t period( void ) const;
 void period( std::size_t p );
 };
```

<span id="alg-1-13"></span>**Algorithm 1.13.** The prefix of length $r$, by
the nodes of the binary digits of $r$.

--8<-- "generated/Fenwick-prefix.pseudo.md"

<span id="lem-1-26"></span>**Lemma 1.26.** *(i) For $0 \le r \le n$, the
sequence $j_1 = r$, $j_{k+1} = j_k - \lambda( j_k )$ reaches 0 after at most
$\lfloor \log_2 r \rfloor + 1$ steps, and
$\pi_r = t_{j_m} \oplus \cdots \oplus t_{j_1}$. (ii) For $j \ge 1$, $t_j$ is
the combination of the nodes $t_{j - 2^k}$, $2^k < \lambda( j )$, by
decreasing $k$, and of $a_{j-1}$. (iii) The nodes that contain $a_i$ are
those of the sequence $j_1 = i + 1$, $j_{k+1} = j_k + \lambda( j_k )$, while
$j_k \le n$, and they are at most $\lfloor \log_2 n \rfloor + 1$.*

*Proof.* (i) Each step clears the lowest bit set of $j$, hence the steps are
at most the bits of $r$, and by (1.18) the node $t_{j_k}$ covers the indices
$[ j_{k+1} , j_k )$; these intervals are consecutive and, from $k = m$ down
to 1, they go from 0 to $r$, so that their combination in this order is
$\pi_r$ by associativity alone. (ii) The indices
$[ j - \lambda( j ) , j - 1 )$ split into the intervals
$[ j - 2^{k+1} , j - 2^k )$ for $2^k < \lambda( j )$, since the bits of $j$
below $\lambda( j )$ are zero, and $\lambda( j - 2^k ) = 2^k$, so that each
interval is that of $t_{j - 2^k}$; by decreasing $k$ they go from left to
right, and $a_{j-1}$ comes last. (iii) The value $a_i$ is in $t_j$ if and
only if $j - \lambda( j ) \le i < j$, and therefore the least such $j$ is
$i + 1$. Let $t_j$ contain $a_i$. For $j' = j + m$ with
$0 < m < \lambda( j )$ the lowest bit of $j'$ is that of $m$, and
$j' - \lambda( j' ) \ge j' - m = j > i$, so that $t_{j'}$ does not contain
$a_i$. For $j' = j + \lambda( j )$ the addition carries, hence
$\lambda( j' ) \ge 2 \lambda( j )$ and
$j' - \lambda( j' ) \le j - \lambda( j ) \le i$, so that $t_{j'}$ contains
it; since $\lambda$ at least doubles at each step, the steps are at most
$\lfloor \log_2 n \rfloor + 1$. $\square$

Thus `prefix( r )` takes $O( \log n )$ combinations, and the nodes are built
by (ii) in increasing order in $\sum_{j \le n} \log_2 \lambda( j ) = O( n )$
combinations. A value appended gets its node in $O( \log n )$, with no other
node changed, and the removal of the last value drops its node only.

<span id="alg-1-14"></span>**Algorithm 1.14.** The update of a value, by
the difference in an abelian group and by the parts of the nodes in any
other monoid.

--8<-- "generated/Fenwick-set.pseudo.md"

<span id="lem-1-27"></span>**Lemma 1.27.** *Let $a_i$ become $v$. (i) In an
abelian group, combining each node of [Lemma 1.26](01-introduction.md#lem-1-26)
(iii) with $\delta = a_i^{-1} \oplus v$ gives the nodes of the new values,
in $O( \log n )$ combinations. (ii) In a commutative monoid, if
$v = a_i \oplus d$, the same holds with $\delta = d$. (iii) In any monoid,
recomputing those nodes by [Lemma 1.26](01-introduction.md#lem-1-26) (ii) in
increasing order gives the new nodes, in $O( \log^2 n )$ combinations.*

*Proof.* A node that does not contain $a_i$ does not change, and one that
does is of the form $x \oplus a_i \oplus y$, which (i) and (ii) update by
[Lemma 1.25](01-introduction.md#lem-1-25) (i) and (ii). For (iii), the nodes
that $t_j$ combines have indices less than $j$; hence those among them that
contain $a_i$ are recomputed before $t_j$ when the nodes are taken in
increasing order, while the others are unchanged. Each recomputation takes
$O( \log n )$ combinations, for at most $\lfloor \log_2 n \rfloor + 1$
nodes. $\square$

`FenwickObserver< G >` is the tree of [Algorithm
1.14](01-introduction.md#alg-1-14) kept by the events of an `ObservableArray`
of the values of $G$. It applies `Assigned` by `set()`, `Inserted` and
`Erased` by `push_back()` and `pop_back()`, and `Cleared` by emptying the
tree. `Rebuilt` carries no values; on it the observer marks its tree stale and
ignores the events until its next query, at which it builds the tree again
from the vector of the array, in $O( n )$. For a static policy one builds the
observer before its array, and gives it the array by `rebuild( a )`.

<span id="lem-1-28"></span>**Lemma 1.28.** *After each event sent outside a
batch, and after each batch, the tree of `FenwickObserver` is, at its next
query, the tree of the values of the array.*

*Proof.* By induction on the events received. Outside a batch each event
starts from the state of the array that the observer knows, and Lemmas 1.26
and 1.21 keep the tree equal to that of the array. A batch delivers its net
effect, which by [Lemma 1.15](01-introduction.md#lem-1-15) leads from the
state before the batch to the state after it, with `Cleared` or `Rebuilt`
first if the batch had one. After `Rebuilt` the events are ignored, and at
the next query the tree is built from the array as it is then. This is the
state after the events delivered so far, i.e., the state that the ignored
events would have reached. $\square$

We check Lemma 1.28 by the test `engineered_emitters.fenwick-observer`, i.e.,
by the audit of [§1.13](01-introduction.md#sec-1-13). A `Shadow` sends each
event of an array to the observer and to one that recomputes each prefix by a
scan of its own copy of the values, and compares their answers at each query,
on random writes, appends, removals, batches, clearings and rebuildings. In
the example below, we attach the observer of the prefix sums at run time.

```cpp
ADS::ObservableArray< long long , ADS::Dynamic<> > a( 8 , 1 );
ADS::FenwickObserver< ADS::SumOf< long long > > p( a );
a.attach( p );
a.set( 3 , 10 );                       // Assigned( 3 , 1 , 10 )
a.push_back( 5 );                     // Inserted( 8 , 8 , 5 )
const long long s = p.prefix( 9 );    // 1 + 1 + 1 + 10 + 1 + 1 + 1 + 1 + 5
const long long r = p.range( 3 , 4 );  // 10
```

### 1.15.4 The aggregate of a sliding window {#sec-1-15-4}

`SlidingAggregate< G , Policy >` (in `queue/`) is a QUEUE of values
$x_1 , \ldots , x_n$ of a monoid $G$ with `aggregate()`, the combination
$\alpha = x_1 \oplus \cdots \oplus x_n$ from the front to the back, which the
queues with the minimum of [§4.8](04-queue.md#sec-4-8) and
[§4.9](04-queue.md#sec-4-9) compute for $\oplus = \min$. With the policy
`Amortized`, the default, the algebra chooses the algorithm, i.e.,
subtract-on-evict for a group, the monotone deque for a selective monoid whose
values compare by `==` ([Algorithm 1.15](01-introduction.md#alg-1-15)), and
Two-Stacks Lite ([Tangwongsan et
al. 2021](Z-bibliography.md#ref-tangwongsan2021)) for any other monoid
([Algorithm 1.16](01-introduction.md#alg-1-16)). With `WorstCase`, any monoid
takes the real-time queue of Hood and Melville of `RealTimeMinQueue`, on
stacks whose cells hold aggregates instead of places. Its constant `kind`
names the algorithm chosen.

```cpp
// declarations of <ADS/queue/SlidingAggregate.h>
struct Amortized
{ };
struct WorstCase
{ };
enum class window_kind {
 subtract_on_evict ,
 monotone_deque ,
 two_stacks ,
 real_time
 };
template< Monoid G , class Policy = Amortized >
class SlidingAggregate
{
 public:
 using Value = typename G::Value;
 static constexpr window_kind kind = detail::windowKindOf< G , Policy >();
 bool empty( void ) const;
 std::size_t size( void ) const;
 void enqueue( const Value & x );
 Value dequeue( void );
 const Value & top( void ) const;
 Value aggregate( void ) const;
 template< class F >
 void forEach( F && f ) const;
 void clear( void );
 };
```

<span id="alg-1-15"></span>**Algorithm 1.15.** The insertion into the
monotone deque $C$ of the candidates of a selective monoid.

--8<-- "generated/SlidingAggregate-enqueue.pseudo.md"

<span id="alg-1-16"></span>**Algorithm 1.16.** The removal of Two-Stacks
Lite, whose first part carries the aggregates of its suffixes.

--8<-- "generated/SlidingAggregate-dequeue.pseudo.md"

<span id="lem-1-29"></span>**Lemma 1.29.** *(i) In a group, the aggregate
kept as $s \gets s \oplus x$ at each insertion and $s \gets x_1^{-1} \oplus
s$ at each removal of $x_1$ is $\alpha$. (ii) In a selective monoid, let the
deque $C$ of the candidates lose from its back each $c$ with $c \oplus x =
x$ before $x$ is appended, and lose its front at the removal of the item it
is; then the combination of the candidates from the $l$-th item on is
$x_l \oplus \cdots \oplus x_n$ for each $l$, and the front of $C$ is
$\alpha$. (iii) In any monoid, if the first $m$ items carry the aggregates
$S_k = x_k \oplus \cdots \oplus x_m$ and $b$ is the aggregate of the others,
and a removal with $m = 0$ first makes all the items the first part, then
$\alpha = S_1 \oplus b$. Each operation of (i) costs $O( 1 )$ when the
values are exact (and $O( 1 + n / p )$ amortized otherwise, $p$ the
`period()` of the recomputation of $\alpha$), and those of (ii) and (iii) cost
$O( 1 )$ amortized.*

*Proof.* (i) By induction on the operations from $s = e$: an insertion of
$x$ makes $s = x_1 \oplus \cdots \oplus x_n \oplus x$, and a removal makes
$x_1^{-1} \oplus x_1 \oplus ( x_2 \oplus \cdots \oplus x_n )$, i.e., [Lemma
1.25](01-introduction.md#lem-1-25) (iii); when the values are not exact,
$\alpha$ is recomputed from the $n$ items once every $p$ removals. (ii) Let
$\Gamma_l$ be the
combination of the candidates from the $l$-th item on. At an insertion of
$x$ each candidate $c$ removed is the last one, so that
$\Gamma_l = \Gamma' \oplus c$ with $\Gamma'$ the candidates before it, and
$x_l \oplus \cdots \oplus x_n \oplus x = \Gamma' \oplus ( c \oplus x ) =
\Gamma' \oplus x$; once no candidate is removed, appending $x$ gives the new
suffix. At a removal, the suffixes from the second item on do not change,
and the first item goes from $C$ if it is there. Two candidates $c , c'$
became consecutive when $c'$ was appended with $c$ last, and then
$c \oplus c' \ne c'$, i.e., $c \oplus c' = c$ by selectivity. Hence,
combining from the back, $\Gamma_1$ is the front of $C$; also, each item
enters and leaves $C$ once. (iii) $S_1$ covers the first part and $b$ the
items after it, in the order of the queue; a removal drops $x_1$ and $S_1$,
and $S_2$ is the aggregate of the first part that remains, while an
insertion extends $b$ on the right. Each item enters the first part once, at
the cost of one combination, which the potential $n - m$ pays. $\square$

<span id="lem-1-30"></span>**Lemma 1.30.** *Let the queue be kept as
`RealTimeMinQueue` keeps it ([§4.9](04-queue.md#sec-4-9)), with the fronts
$F$ and $N$ and the backs $R$ and $R'$, where each cell of a front holds
$x \oplus \sigma$ and each cell of a back holds $\sigma \oplus x$, $x$ its
item and $\sigma$ the aggregate of the cells below it. Let $\hat P$ be the
aggregate in the top cell of the part $P$, $r_0$ the size of $R'$ when the
rotation started, and $\hat N_k$ the aggregate of the cell $k - 1$ of $N$,
$k = \min( r_0 , \lvert N \rvert )$. Then
$\alpha = \hat F \oplus \hat R' \oplus \hat N_k \oplus \hat R$, the empty
parts left out, and each operation costs $O( 1 )$ in the worst case.*

*Proof.* Indeed, the cost is that of the rotation of
[§4.9](04-queue.md#sec-4-9), with one combination more per move. The top cell
of $F$ holds the aggregate of the cells from 0 to its top, in the order of
the queue, since the aggregate was computed when the cells were pushed and a
move does not change it. This includes the bottom cells already moved into
$N$, whose items are still in the queue right after those that remain, and
excludes the items removed from the top. In turn, the top of $R'$ covers the
items of the frozen back not yet moved, which precede in the queue those that
were moved. The latter are the first $k$ cells of $N$, with the last item of
the back at the bottom; hence, the aggregate of the cell $k - 1$, with the
item first, combines them in the order of the queue. Note that the cells of
$N$ above $r_0$ hold items of $F$, already counted in $\hat F$, and the new
back $R$ follows. When the rotation ends, $N$ becomes the front, and its top
cell covers all its items. $\square$

The minimum of `RealTimeMinQueue` is Lemma 1.30 for the minima, where the
parts may overlap since $\min$ is idempotent; this is why it may read the
least place of $F$ in $N$. `MinQueue` and `RealTimeMinQueue` stay as they
are, since they also take an order that is an object, not a type, and give
the least item by reference, which a monoid whose combination returns a
value cannot do. We check by the test `engineered_emitters.sliding-minqueue`
that the windows of the minima agree with them. In the example below the monoid
of the concatenations does not commute, and the window takes Two-Stacks
Lite.

```cpp
struct Concat
{
 using Value = std::string;
 static Value identity( void ) { return( Value() ); }
 static Value combine( const Value & a , const Value & b ) { return( a + b ); }
 };
ADS::SlidingAggregate< Concat > w;
w.enqueue( "ab" );
w.enqueue( "c" );
w.dequeue();
w.enqueue( "d" );
const std::string s = w.aggregate();  // "cd"
static_assert( ADS::SlidingAggregate< Concat >::kind ==
               ADS::window_kind::two_stacks );
static_assert( ADS::SlidingAggregate< ADS::SumOf< int > >::kind ==
               ADS::window_kind::subtract_on_evict );
```

### 1.15.5 The other structures that tell their changes {#sec-1-15-5}

We now list the structures that emit (since 0.2.0) beyond the heap and the
array ([Table 1.10](01-introduction.md#tab-1-10)). Each follows the pattern of
[§1.13](01-introduction.md#sec-1-13), i.e., it takes a subject policy as the
last parameter of its type, `NoObservers` by default (hence, a spelling of the
type written before keeps its meaning), and it builds an event only after the
tests `listened` and `live`. Every change is sent after it is made (an
erasure too, as stated in [§1.13](01-introduction.md#sec-1-13)), and `Rebuilt`
at the end of a mute; each holds its subject as a `SubjectMember`, so that
its copies, moves and assignments follow [Proposition
1.1](01-introduction.md#prop-1-1). The handles are the
keys in the B-tree and in the dense map, the items in the Roaring bitmap (and
the sets $X$ of the items that an operation with another set inserts or
erases), the pointers in the table of pointers, the elements in the union-find
and the nodes (and the codes of the edges) in the link-cut trees, the nodes and
the arcs `mod::Arc` (whose key is the cost) in the graphs; the queues of
Dial, the radix heap and the bucket queue have no handles, and the item serves
as one.

<span id="tab-1-10"></span>**Table 1.10.** The structures that emit, besides
`IndexedDaryHeap`, `ObservableArray`, `JoinTree`, `GridGraph` and the graph
wrapper: the events and the operations that send them ($k$ a key, $v$ a
value, $x$ an item, $h$ a hash, $f$ and $g$ the two keys of the bucket
queue).

| Structure | Events | Sent by |
|---|---|---|
| `RadixHeap`, `DialQueue` | `Inserted( x , k )`, `Erased( x , k )`, `Cleared` | `push()`; `pop()`, `extract()` (and `extractBelow()` of the radix heap); `clear()` |
| `BucketQueue` | `Inserted( x , f , g )`, `Erased( x , f , g )`, `Cleared`, and with `ShiftKeys<>` `Shifted( delta )` | `push()`; `pop()`, `popEntry()`, `extract()`; `clear()`; `shift_all()` |
| `DisjointSets` (`UnionFind`) | `Changed< Parent >( r , -1 , r' )`, `Rebuilt` | `merge()` that links the root $r$ under the root $r'$; `reset()` |
| `LinkCutTree` | `Inserted( v , v , x )`, `Assigned( v , a , b )`, `Inserted( e , ( u , w ) )`, `Erased( e , ( u , w ) )` | `addNode()`; `setValue()`; `link()`; `cut()`, `cutParent()` |
| `BTree`, `DenseHashMap` | `Inserted( k , k , v )`, `Assigned( k , a , b )`, `Erased( k , k , v )`, `Cleared`, `Rebuilt` | `insert()` of a new key (and `try_emplace()` of the map); `insert()` of a key that is there; `remove()`; `clear()`; `swap()` of the map |
| `BTreeMap`, `FlatHashTable` (with a policy other than `NoObservers`) | `Inserted( k , k , v )`, `Assigned( k , a , b )`, `Erased( k , k , v )`, `Cleared`, `Rebuilt` | `insert()` of a new key (and `try_emplace()` of the table); `insert()` of a key that is there; `remove()`, `erase()`; `clear()`; `build()` of the map, `swap()` |
| `ConcurrentBTreeMap::Handle` | `Inserted( k , k , v )`, `Assigned( k , a , b )`, `Erased( k , k , v )`, `Rebuilt` | `insert()` and `assign()` of a new key; `assign()` of a key that is there; `erase()`; the handle moved from |
| `PointerTable` | `Inserted( p , h )`, `Cleared`, `Rebuilt` | `find_or_insert()` that inserts; `clear()`; the table moved into |
| `BasicRoaringBitmap` (`RoaringBitmap`) | `Inserted( x , x )`, `Erased( x , x )`, `BulkInserted( X )`, `BulkErased( X )`, `Cleared`, `Rebuilt` | `insert()` of a new item; `remove()` of an item there; `unionWith()`, `symmetricDifferenceWith()`; `intersectWith()`, `differenceWith()`, `symmetricDifferenceWith()`; `clear()`, the set moved from; `swap()` |
| `ListGraph` | `Inserted( u , {} )`, `Erased( u , {} )` of a node, `Inserted( ( u , v ) , w )`, `Erased( ( u , v ) , w )`, `Changed< Cost >( ( u , v ) , w , w' )` of an arc, `Rebuilt` | `insertNode()`; `deleteNode()`, after the erasures of the arcs of the node; `insertEdge()` of a new arc; `deleteEdge()`; `insertEdge()` of an arc that is there; the graph assigned |
| `ArrayGraph`, `StaticGraph` | `Changed< Cost >( ( u , v ) , w , w' )`, `Rebuilt` | `setWeight()`; the graph assigned (and loaded, for `StaticGraph`) |
| `bbTsp()`, `maxWeightClique()`, `knapsackBB()` | `Assigned( 0 , c , c' )` (`IncumbentChanged`) | each improvement of the best solution, in the overloads that take an observer |

A queue with no handles sends the changes of the multiset of its pairs,
since the same item may be in it several times (the stale copies of a lazy
decrease). Neither the moves of an item between the overflow and the
buckets of the queue of Dial nor `rebase()` change an item or its key, and
they send nothing. The radix heap and the queue of Dial give the least key
without taking it for extracted (`peekKey()`), and `extract( theta , out )`
reads it before each removal; hence, a key above $\theta$ does not raise
the bound below which no key may be pushed. In turn, `rebase( k )` places
the items again for the base $k$ ([Algorithm
1.17](01-introduction.md#alg-1-17)). As the next lemma shows, an
observer may thus keep the pairs of the queue without reading it.

<span id="alg-1-17"></span>**Algorithm 1.17.** The base of the queue of
Dial moved to $k$, between two episodes of a search.

--8<-- "generated/DialQueue-rebase.pseudo.md"

<span id="lem-1-31"></span>**Lemma 1.31.** *Let an observer of `RadixHeap`,
`DialQueue` or `BucketQueue` keep a multiset $M$ of pairs, adding the pair
of each `Inserted`, removing one copy of the pair of each `Erased` and
emptying $M$ at `Cleared`. Then, after each operation outside a batch and
after each batch, $M$ is the multiset of the pairs of the queue. Also, after
`rebase( k )` of the queue of Dial with no key below $k$, each item lies in
the bucket of its key for the base $k$, or in the overflow, with the key it
had before.*

*Proof.* `push()` sends the pair it inserts, after it, and `pop()` sends, after
the removal, the pair of the top that `topKey()` (`topEntry()` for the bucket
queue) read before it, while `extract()` removes by `pop()` and
`extractBelow()` sends each item with its key after the whole extraction. No
other operation adds or removes a pair, and `clear()` empties both. A batch
sends the net effect of these events, which by [Lemma
1.15](01-introduction.md#lem-1-15), for handles that name several items, leads
$M$ to the same multiset. As for `rebase()`, the window of the queue holds the
keys in $[ \ell , \ell + W )$, one key per bucket, and therefore the bucket $b$
holds the key $\ell + ( ( b - \ell ) \bmod W )$. The procedure reads each pair
with that key, or from the overflow with its own, and pushes it again for the
base $k$ (a legal push, since no key is below $k$). $\square$

The union-find sends only the links of the roots, since the halving and the
compression of the paths are internal maintenance that does not change the
partition, as the places of the heap are; hence, an observer that keeps a
parent per element, set at each `Changed< Parent >`, keeps a forest whose trees
are the components (with other roots and other shapes). The link-cut trees, in
turn, send the changes of the forest without its roots, since `evert()`, and
`aggregate()` through it, choose a root at each call. An edge has the handle
`edgeOf( u , w )`, the same for both orders of its ends, and the key `ends( u ,
w )`, the ends with the least first; hence, a link and a cut of the same edge
cancel in a batch. In both structures an observer that throws from the `on()`
of an insertion, a link or a change of value gets the change undone (the strong
guarantee of [§1.13](01-introduction.md#sec-1-13)).

<span id="lem-1-32"></span>**Lemma 1.32.** *(i) Let an observer of
`DisjointSets` keep a vector $q$ of parents, $q( x ) = -1$ for each element
at the start and after `Rebuilt`, and $q( r ) = r'$ at each
`Changed< Parent >( r , -1 , r' )`. Then two elements are in the same
component of the union-find if and only if their roots in $q$ are equal.
(ii) Let an observer of `LinkCutTree` keep a set $F$ of edges and the values
of the nodes, adding and removing the edge of each `Inserted` and `Erased`
of an edge and setting the value of each node inserted or assigned. Then
$F$ is the forest of the link-cut trees, without its roots, and the values
are theirs.*

*Proof.* (i) `merge( x , y )` sends its event only when the roots $r$ and
$r'$ of $x$ and $y$ differ, after it has made $r$ a child of $r'$, and the
union-find changes its partition only there; $r$ is a root of $q$ too,
since it was a root of the union-find, whose roots are those of $q$ by
induction, and therefore the trees of $q$ are joined as the components are.
(ii) `link()` and `cut()` send the edge they add or remove, `cutParent()`
the edge to the parent that it finds before the cut, and `addNode()` and
`setValue()` the node and the value. Also, `evert()` and the queries change
only the root, which $F$ does not hold. $\square$

The B-tree, the dense map and the table of pointers follow `JoinTree`
([§8.12.7](08-tree.md#sec-8-12-7)): an insertion of a key that is there is
an assignment, a removal of a key that is not there sends nothing, and the
writes through the pointer that `find()` or `try_emplace()` of the map
return are not told (as the writes of the vector of `ObservableArray` are not
possible). The table of pointers has no removal, and therefore no `Erased`.
The branch-and-bounds of [§20.8](20-complexity.md#sec-20-8) send, in the
overloads that take an observer as their last argument, each improvement
of the best solution found so far, from the old cost to the new one. The
costs that an observer receives thus decrease strictly, and the last one is
the optimum returned. We send no event per node, since the count of the
nodes is already returned and an event per node would usually cost more than
the bound.

Finally, the queue of the LaB-PQ of [Dong et al.
2021](Z-bibliography.md#ref-dong2021), `TableHeap< T , D >`, is an observer
of an observable table rather than a structure that emits. An `Assigned` or
an `Inserted` of the table makes the id enter the queue with its new key, or
move to it, and an `Erased` takes it out; `Cleared` empties the queue, and
`Rebuilt` reads the keys of its ids again (the ids that the table no longer
has leave). It differs from the tournament tree of the paper, whose update
only marks the leaf of the id for the next extraction, since each update
moves the id at once, in $O( D \log_D s )$ time (plus $O( 1 )$ amortized per
id by which the update extends the range of the ids).

<span id="lem-1-33"></span>**Lemma 1.33.** *Let a `TableHeap` $q$ be attached
to an `ObservableArray` $t$, with no event of $t$ in a batch. Then, after each
event of $t$, an id is in $q$ if and only if its value was written (by
`set()`, `add()` or `push_back()`) since it last left $q$ (by `deleteMin()`,
`extract()`, `erase()`, `pop_back()` of its value, `clear()` or `assign()`
to a shorter table), and the key of each id in $q$ is its value in $t$.*

*Proof.* A write sends `Assigned` or `Inserted` after it, and `update()` then
reads the value that the write left and inserts the id or moves it to that
key. In turn, `pop_back()` sends `Erased` after the removal, which takes the
id out, and `clear()` and `assign()` send `Cleared` and `Rebuilt`, which
empty the queue or read again the keys of the ids still in the table. No other
operation of $t$ changes a value, and the operations of $q$ that remove an
id are those listed. $\square$

Within a batch of $t$ the queue receives the net events at its close, and
the composition of the writes of an index into one `Assigned` of its last
value gives it the same ids and keys at that point.

With `NoObservers`, the code of the operations of these structures is the
code of the structures as they were before their events, which we compare
byte for byte by the option `--before` of the script `bench/zerocost.py`
on the headers of the two trees. With Clang 18 every function of the check
is the same. With GCC 13 the same holds, up to the names of the labels, when
each structure is compiled in a unit of its own, but for the caller of
`knapsackBB()`, which now runs the search of a template shared with the
overload that takes an observer and orders the setup of its arguments with
one instruction less; in the single unit of the check, instead, GCC inlines
some functions differently (among them the joins of `JoinTree`, whose source
did not change), and the comparison there is not conclusive.

## 1.16 Discussion and references {#sec-1-16}

The abstract data types go back to [Liskov and Zilles
1974](Z-bibliography.md#ref-liskov1974), after the principle
of the hiding of information of [Parnas
1972](Z-bibliography.md#ref-parnas1972). Their algebraic
specification, with the sufficient completeness of [Lemma
1.1](01-introduction.md#lem-1-1), goes back to [Guttag and
Horning 1978](Z-bibliography.md#ref-guttag1978). Our
specification by $( D , F , A )$ and the realization of the
types in C++, with the requirements of abstraction and
protection, follow [Montresor 2025,
§3.2](Z-bibliography.md#ref-montresor2025) and [Cadoli et al.
1997](Z-bibliography.md#ref-cadoli1997), while the generic
programming on which the concepts of C++20 rest is that of
[Musser and Stepanov 1989](Z-bibliography.md#ref-musser1989),
and the design of libraries of concepts that of [Sutton and
Stroustrup 2012](Z-bibliography.md#ref-sutton2012). The
interfaces LIST, USet and SSet of [Morin 2013,
§1.2](Z-bibliography.md#ref-morin-cpp) are simplified
versions of those of the Java Collections Framework, and ADS
names them as the standard library of C++ does. Our contracts
follow [Hoare 1969](Z-bibliography.md#ref-hoare1969) and
[Meyer 1992](Z-bibliography.md#ref-meyer1992), and their
levels the proposal of the contracts of C++26 ([Berne et al.
2025](Z-bibliography.md#ref-berne2025)). For the mathematics
of [§1.5](01-introduction.md#sec-1-5) one may see [Graham,
Knuth and Patashnik 1994](Z-bibliography.md#ref-graham1994)
and [Lehman, Leighton and Meyer
2018](Z-bibliography.md#ref-lehman2018), and, for the
probability in the analysis of algorithms, [Motwani and
Raghavan 1995](Z-bibliography.md#ref-motwani1995), while our
asymptotic notation is that of [Knuth
1976](Z-bibliography.md#ref-knuth1976). [Hagerup
1998](Z-bibliography.md#ref-hagerup1998) surveys the word-RAM
and its algorithms, the amortized analysis is that of [Tarjan
1985](Z-bibliography.md#ref-tarjan1985), and the models of
the memory hierarchy are those of [Aggarwal and Vitter
1988](Z-bibliography.md#ref-aggarwal1988) and [Frigo et al.
2012](Z-bibliography.md#ref-frigo2012). The
iterators and their categories are those of the standard
library ([Stroustrup 2013, ch.
33](Z-bibliography.md#ref-stroustrup2013)). Finally, the
typed modifications carry the old values in the events, as the
change propagation of [Acar et al.
2002](Z-bibliography.md#ref-acar2002) does with its traces;
their exception protocol is that of the notifier of abLEMON
([Dezső et al. 2011](Z-bibliography.md#ref-dezso2011)), with the
rollback of an observer that throws; the counts of each observer
follow the measures of the kinetic data structures of [Basch et
al. 1999](Z-bibliography.md#ref-basch1999); and the dispatch on
a closed set of events by its index replaces the cascade of casts
whose cost [Solodkyy et al. 2012](Z-bibliography.md#ref-solodkyy2012)
measured. The capabilities follow the customization points of [Niebler
2015](Z-bibliography.md#ref-niebler2015) and the forwarded queries of
[Dominiak et al. 2024](Z-bibliography.md#ref-dominiak2024), and the lazy
decrease of a key is compared with the native one in [Chen et al.
2007](Z-bibliography.md#ref-chen2007).

## 1.17 Exercises {#sec-1-17}

Each exercise names the test of the library that solves it (run it with
`ctest -R <name>`).

1. Solve the nine problems on the lines of a text of [Morin 2013, exercise
   1.1](Z-bibliography.md#ref-morin-cpp), each with the interface it calls
   for. They are (i) the lines in the reverse order, with a stack; (ii) the
   blocks of 50 lines each reversed, keeping at most 50 lines, with a stack
   of 50 places; (iii) at each blank line, the line 42 lines before it,
   keeping at most 43 lines, with a queue; (iv) the first occurrence of each
   line and (v) the later ones, in space proportional to the distinct
   lines, with a USet (here a `Bag`); (vi) the lines sorted by length and
   then in order, each once, with an SSet, and (vii) with their
   repetitions, with a bag; (viii) the lines of even rank and then those of
   odd rank, with two queues; (ix) the lines in a random order, with a
   random queue. Test: `ods_lists.ods-ex1.1.lines`.
2. Describe the relation between the Dyck words and the operations
   `push()` and `pop()` of a stack ([Morin 2013, exercise
   1.2](Z-bibliography.md#ref-morin-cpp); [Lemma
   1.2](01-introduction.md#lem-1-2)). Test: `ods_lists.ods-ex1.2.dyck`.
3. Decide with a stack whether a string of $n$ brackets `()`, `[]` and
   `{}` is matched, in $O( n )$ time ([Morin 2013, exercise
   1.3](Z-bibliography.md#ref-morin-cpp)). Test:
   `ods_lists.ods-ex1.3.matched`.
4. Reverse the order of the items of a stack that has only `push()` and
   `pop()`, using a queue and nothing else ([Morin 2013, exercise
   1.4](Z-bibliography.md#ref-morin-cpp)). Test:
   `ods_lists.ods-ex1.4.reverse-stack`.
5. Using a USet, realize a BAG, whose `find( x )` gives an item equal to
   $x$ and whose `findAll( x )` gives all of them ([Morin 2013, exercise
   1.5](Z-bibliography.md#ref-morin-cpp)). Test: `ods_lists.ods-ex1.5.bag`.
6. Write simple realizations of the LIST, of the USet and of the SSet on a
   vector, to be used as oracles for the faster ones ([Morin 2013, exercise
   1.6](Z-bibliography.md#ref-morin-cpp)). Test:
   `ods_lists.ods-ex1.6.reference-sets`; the LIST on a vector is the
   `ArraySequence` of chapter [2](02-sequence.md#ch-2), checked by
   `ods_lists.ods-2.1.array-stack`.
7. Improve the realizations of the previous exercise, i.e., the `find()`
   of the SSet by a binary search, and the insertions and the removals by
   moving the items as one block ([Morin 2013, exercise
   1.7](Z-bibliography.md#ref-morin-cpp)). Test:
   `ods_lists.ods-ex1.6.reference-sets`, which checks `ArraySSet` against
   `std::set`. Furthermore, the faster LISTs of chapter
   [2](02-sequence.md#ch-2), whose insertions and removals take $O( 1 + \min\{
   i , n - i \} )$ amortized
   time, are checked by `ods_lists.ods-2.4.array-deque` and
   `ods_lists.ods-2.5.dual-array-deque`.
8. Check that the realizations of the LIST and of the DEQUE model the
   concepts `IndexedList` and `IndexedDeque` (the `static_assert`s of the
   program `ods_lists`), and run one function template on all the
   realizations of the LIST. Test: `ods_lists.ods-1.2.interfaces`.
9. Check the axioms (1.1), (1.2) and (1.6), and those of the DICTIONARY, on
   all the realizations of the STACK, of the QUEUE, of the SET and of the
   DICTIONARY. Tests: `contract_stack.stack-axioms`,
   `contract_queue.queue-axioms`, `contract_set.set-axioms` and
   `contract_dictionary.dictionary-axioms`.
10. Run the algorithms of `std`, of `std::ranges` and of Boost on the
    containers of the library through their iterators, and check the
    category of each iterator at compile time. Tests: `interop.sequences`,
    `interop.restricted`, `interop.dictionaries`, `interop.trees` and
    `interop.nodes-and-graphs`.
11. Write a structure of items with a key, a value and a cost that tells its
    changes through a subject policy, and check that a batch delivers the
    net effect of (1.15), that an observer that throws leaves the structure
    and the observers already told as they were, and that `UndoLog` brings
    it back to a checkpoint ([Lemma 1.15](01-introduction.md#lem-1-15)).
    Tests: `engineered_modification.mod-coalesce`,
    `engineered_modification.mod-rollback` and
    `engineered_modification.mod-batch`.
12. Run the shortest paths and Prim's algorithm on a priority queue without
    handles, which lowers a key by a new insertion, and check that they
    give the distances, the trees, the order of extraction and the counts
    of a queue with handles, also with negative weights ([Lemma
    1.23](01-introduction.md#lem-1-23)); then check the capability concepts,
    the opt-ins and the queries on the structures of the library, and the
    forwarding of the queries by `ObservedGraph` and by `Shadow`. Tests:
    `engineered_capabilities.cap-lazy-frontier`,
    `engineered_capabilities.cap-queries` and
    `engineered_capabilities.cap-queue-points`.
13. Attach to an `IndexedDaryHeap` an observer that keeps a copy of its
    vector from the exchanges alone, and check it after every operation
    ([Lemma 1.24](01-introduction.md#lem-1-24)); then keep the prefix sums
    of an `ObservableArray` by `FenwickObserver` under a `Shadow` that
    recomputes them from scratch ([Lemma 1.28](01-introduction.md#lem-1-28)),
    and the aggregate of a sliding window of a monoid that does not commute
    by each algorithm of `SlidingAggregate` against a scan of the window
    (Lemmas [1.29](01-introduction.md#lem-1-29) and
    [1.30](01-introduction.md#lem-1-30)). Tests:
    `engineered_emitters.emit-heap-relocated`,
    `engineered_emitters.fenwick-observer` and
    `engineered_emitters.sliding-aggregate`.
