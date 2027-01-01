# 10. Sets and filters {#ch-10}

[Source: `include/ADS/set/BoolSet.h`, `ListSet.h`, `SortedListSet.h`,
`DictionarySet.h`, `SetOperations.h`, `LinkedHashSet.h`, `HashMultiset.h`,
`RoaringBitmap.h`, `SortedIntersection.h`, `VectorIntersection.h`,
`BloomFilter.h`, `BloomVariants.h`, `BlockedBloomFilter.h`,
`CuckooFilter.h`, `PrefixFilter.h`, `CountingQuotientFilter.h`,
`VectorQuotientFilter.h`, `BinaryFuseFilter.h`, `RibbonFilter.h`,
`GrafiteFilter.h`, `MementoFilter.h`, `SpaceEfficientSortedSet.h`,
`UltraLogLog.h`, `CountMinSketch.h`, `MinHashSketch.h`,
`include/ADS/parallel/ParallelSketch.h`; `SetInterfaces.h` and
`Bag.h` are described in [Chapter 1](01-introduction.md#ch-1)]

We are concerned in this chapter with the SET, i.e., a finite collection of
distinct items of a universe $U$, queried for membership and combined with
other sets by the union, the intersection and the differences. The
headers of `ADS/set` realize the SET of [Montresor 2025, chapter
8](Z-bibliography.md#ref-montresor2025) on a boolean vector
([§10.2](10-set.md#sec-10-2)), on an unsorted and on a sorted list
([§10.3](10-set.md#sec-10-3)) and on any dictionary
([§10.4](10-set.md#sec-10-4)), where the sets of Morin and his
space-efficient sorted set on blocks also find their place. Beyond the
book, they add three families that the engineering of the sets has
produced: (i) the compressed bitmaps of Roaring
([§10.5](10-set.md#sec-10-5)), (ii) the intersections of sorted sequences
of [Ferragina 2023, chapter 6](Z-bibliography.md#ref-ferragina2023)
([§10.6](10-set.md#sec-10-6)), and (iii) the *filters*, i.e., the sets
that may answer yes for an item that they do not hold, in exchange for a
space that does not depend on the items ([§10.7](10-set.md#sec-10-7) to
[§10.10](10-set.md#sec-10-10)), together with the filters of ranges of
[§10.11](10-set.md#sec-10-11) and the sketches of streams of
[§10.12](10-set.md#sec-10-12), which estimate the distinct items, the
frequencies and the similarity of a stream in a space that grows at most with
the logarithm of its length. In the sets of
[§1.9](01-introduction.md#sec-1-9), `BinaryFuseFilter.h`,
`BlockedBloomFilter.h`, `CountMinSketch.h`, `CountingQuotientFilter.h`,
`CuckooFilter.h`, `GrafiteFilter.h`, `MementoFilter.h`, `MinHashSketch.h`,
`PrefixFilter.h`, `RibbonFilter.h`, `RoaringBitmap.h`, `UltraLogLog.h`,
`VectorIntersection.h`, `VectorQuotientFilter.h` and `ParallelSketch.h` are
advanced and the other headers of this chapter are base.

## 10.1 The interface {#sec-10-1}

The operations of the SET are those of the concept `Set` of `ADS/ADT.h`:
`contains( x )`, `insert( x )` and `remove( x )`, together with
`forEach( f )`, which calls `f` on each item, and the four operations of two
sets, the union $A \cup B$, the intersection $A \cap B$, the difference
$A \setminus B$ and the symmetric difference
$A \triangle B = ( A \setminus B ) \cup ( B \setminus A )$. They are called
`setUnion()`, `setIntersection()`, `setDifference()` and
`setSymmetricDifference()`, since `union` is a keyword of C++ ([Montresor
2025, §8.1](Z-bibliography.md#ref-montresor2025)). Their meaning is fixed by
the axioms

$$
\mathrm{contains}( \mathrm{insert}( S , x ) , x ) , \qquad
\lnot \mathrm{contains}( \mathrm{remove}( S , x ) , x ) , \tag{10.1}
$$

together with the two axioms by which `insert( x )` and `remove( x )`
leave the answers for $y \ne x$ as they were, which the contracts of the
realizations check as postconditions. A *multiset* may hold an item more than
once, and the number of its occurrences is its *multiplicity*. Throughout the
chapter $n$ and $m$ are the sizes of the two sets of an operation (with
$m \le n$ for the intersections), $N$ the dimension of a boolean vector, and,
in a hash table, $n_X$ and $m_X$ the items and the size of the table of the
set $X$. [Table 10.1](10-set.md#tab-10-1) summarizes the realizations of the
SET; the bounds of the hash tables are expected, over the choice of the hash
function.

<span id="tab-10-1"></span>**Table 10.1.** The realizations of the SET
and the cost of their operations; $c$ is the number of the containers of a
Roaring bitmap, and ‡ marks the bounds that need the table built with the
restructuring on.

| Realization | Space | `contains`, `insert`, `remove` | `forEach` | Two sets |
|-----|---|---|---|----|
| `BoolSet` | $\Theta( N )$ bits | $O( 1 )$ | $O( N )$ | $\Theta( N )$ |
| `ListSet` | $\Theta( n )$ | $O( n )$ | $O( n )$ | $O( n m )$ |
| `SortedListSet` | $\Theta( n )$ | $O( n )$ | $O( n )$ | $O( n + m )$ |
| `ChainedHashSet` | $\Theta( n_X + m_X )$ | $O( 1 )$ expected amortized‡ | $O( n_X + m_X )$ | $O( \max( m_A , n_A ) + \max( m_B , n_B ) )$ |
| `OpenHashSet` | $\Theta( m_X )$ | $O( 1 )$ expected amortized‡ | $O( m_X )$ | as above |
| `LinkedHashSet` | $\Theta( n_X + m_X )$ | $O( 1 )$ expected amortized | $O( n )$ | as above |
| `TreeSet` | $\Theta( n )$ | $O( \log n )$ | $O( n )$, in order | $O( ( n + m ) \log( n + m ) )$ |
| `SpaceEfficientSortedSet` | $n + O( n / b + b )$ items | $O( \log n )$ expected, $O( \log n + b )$ amortized expected for the changes | $O( n )$, in order | as `TreeSet` |
| `RoaringBitmap` | $\lesssim \min( 2 n , \vert U \vert / 8 )$ bytes | $O( \log c )$ plus a container, $O( c )$ for an insertion that opens a container or a removal that empties one | $O( n + c )$ | merge of the containers |

The costs of the table are those of the code compiled with the contracts of
level 1, the default. At the level 2 an operation of two `BoolSet` also
checks its result bit by bit, in $\Theta( N )$ tests instead of the
$\Theta( N / 64 )$ words of the operation, and at the level 3 each change
of `ListSet`, `SortedListSet`, `SpaceEfficientSortedSet` and `LinkedHashSet`
checks the invariant of its class, in time linear in $n$ (quadratic for
the distinct items of `ListSet`).

A *filter* of a set $S$ of $n$ keys answers a query $\mathrm{maybe}( x )$
with no *false negative*, i.e., $\mathrm{maybe}( x )$ is true for each
$x \in S$, and with a *false positive*, i.e., true for an $x \notin S$,
with a probability $\varepsilon$ over the choice of its hash functions,
the *false positive rate*. A filter is *static* when it is built once from
$S$, *incremental* when it takes insertions one at a time, and *dynamic*
when it takes removals too.

## 10.2 A set on a boolean vector {#sec-10-2}

`BoolSet` holds a set of the integers of $[ 0 , N )$ as a vector of $N$
booleans: the item $x$ is in the set if and only if its boolean is true
([Montresor 2025, §8.1](Z-bibliography.md#ref-montresor2025)). The
booleans are the bits of words of 64 bits, the item $x$ in the bit
$x \bmod 64$ of the word $\lfloor x / 64 \rfloor$; a counter of the items,
kept by `insert()` and `remove()`, makes `size()` cost $O( 1 )$, and its
invariant (the counter equals the number of bits set) is checked at the
contract level 3. Hence `contains()`, `insert()` and `remove()` read or
write one bit, in $O( 1 )$ time ([Figure 10.1](10-set.md#fig-10-1)), and
`contains()` answers false for an $x$ out of $[ 0 , N )$, whereas
`insert()` requires one in it; `dim()` gives $N$.

We give the declarations of `ADS/set/BoolSet.h` below, in the namespace
`ADS` as all those of the chapter. The example after them intersects two
sets of the universe $[ 0 , 100 )$.

```cpp
// declarations of <ADS/set/BoolSet.h>
class BoolSet
{
 public:
 using Item = long;
 explicit BoolSet( long N );
 std::size_t size( void ) const;
 bool empty( void ) const;
 long dim( void ) const;
 bool contains( long x ) const;
 void insert( long x );
 void remove( long x );
 std::optional< long > min( void ) const;
 std::optional< long > max( void ) const;
 template< class F >
 void forEach( F && f ) const;
 bool intersects( const BoolSet & B ) const;
 std::size_t intersectionSize( const BoolSet & B ) const;
 };
BoolSet setUnion( const BoolSet & A , const BoolSet & B );
// and setIntersection(), setDifference(), setSymmetricDifference() alike
```

```cpp
ADS::BoolSet A( 100 ) , B( 100 );
for( long x : { 3 , 7 , 64 } )
 A.insert( x );
for( long x : { 7 , 64 , 99 } )
 B.insert( x );
const ADS::BoolSet C = setIntersection( A , B );  // { 7 , 64 }
const auto lo = C.min();                         // 7
```

![Figure 10.1. A `BoolSet` of dimension $N = 16$ holding $\{ 1 , 3 , 4 , 9 , 14 \}$, before and after `insert(6)`, which sets one bit (in color) and increments the size.](../figures/set-bool.svg){#fig-10-1}

Scans go one word at a time: `min()` returns $64 k$ plus the trailing
zeros of the first word $W[ k ] \ne 0$, `max()` does the same from the last
word with the leading zeros, and `forEach()` visits the bits set of each
word from the lowest, clearing it at each step by
$w \gets w \,\&\, ( w - 1 )$ (cf. (18.1) of
[Chapter 18](18-combinatorial.md#ch-18)):

--8<-- "generated/BoolSet-forEach.pseudo.md"

The bounds stay $O( N )$, but the loop runs $\lceil N / 64 \rceil$ times plus
once per item; hence the iterations fall by the factor $N / ( \lceil N / 64
\rceil + n )$, i.e., by up to 64 when $n$ is small with respect to $N / 64$.
The operations of two sets are one operation on each pair of words: $\vee$ for
the union, $\wedge$ for the intersection, $\wedge \lnot$ for the difference and
$\oplus$ for the symmetric difference, where a word missing in the shorter
vector counts as 0 (the dimension of the result is the larger one for the union
and the symmetric difference, the smaller one for the intersection, and that of
$A$ for the difference).

--8<-- "generated/BoolSet-setUnion.pseudo.md"

<span id="lem-10-1"></span>**Lemma 10.1.** *On a `BoolSet` of dimension
$N$ and $n$ items, `forEach()` makes $\lceil N / 64 \rceil + n$
iterations, `min()` and `max()` read at most $\lceil N / 64 \rceil$ words,
and an operation of two sets of dimensions $N_A$ and $N_B$ makes
$O( \lceil \max( N_A , N_B ) / 64 \rceil )$ word operations and gives a
result whose counter equals its number of items.*

*Proof.* The outer loop of `forEach()` visits each of the $\lceil N / 64
\rceil$ words once, and the inner loop runs once per bit set, since $w \,\&\, (
w - 1 )$ clears the lowest bit set of $w$ (cf. (18.1)); the trailing zeros of a
nonzero word give its lowest bit set, and hence the item visited. Also, the
scans of `min()` and `max()` stop at the first nonzero word from either end. An
operation of two sets writes each word of the result once, by one operation of
$\vee$, $\wedge$, $\wedge \lnot$ or $\oplus$ on the two words at its place (0
for a word past the end of the shorter vector), and by De Morgan each bit of
the result is the operation on the two bits. The bits past the dimension of the
result are cleared in its last word, and the counter is the sum of the
populations of the words written, i.e., the number of the bits set. $\square$

Two details of the engineering may be worth remarking. First, the size of the
result is counted in the same pass that writes its words; with
`ADS_WITH_HIGHWAY`, a vector of the processor at a time, by the kernel of
`Simd.h` and the count of the lanes of Highway described in
[§18.3](18-combinatorial.md#sec-18-3). Second, the words of the result are
written once, with no filling by zeros before, since its vector uses an
allocator that leaves the items uninitialized; the bits past the dimension of
the result are cleared in its last word, which keeps the invariant. In
practice, the boolean vector is usually preferable when $N$ is not much larger
than the sets (say, a few times their size); otherwise its cost, which depends
on the universe rather than on the items, makes the realizations below better.

Two queries of two sets make no set (since 0.2.0): `intersects( B )` tells
whether the two sets share an item, a pair of words at a time until the first
conjunction that is not zero (e.g., whether a vertex is adjacent to some vertex
of a clique), and `intersectionSize( B )` counts the items in common, the bits
of the conjunction of each pair of words, which is the size of
`setIntersection()` without its words; both read the
$\lceil \min( N , N_B ) / 64 \rceil$ words that the two vectors share, since
a word missing in the shorter one counts as 0. The fixed form
`FixedBoolSet< W >` (since 0.2.0) is the same vector of $W$ words held in the
object, for the universe $[ 0 , 64 W )$: a value of $8 W$ bytes, trivially
copyable, with no memory of the heap and no counter, so that the sets of a
search (the candidates of the nodes of a branch-and-bound on a graph of at most
$64 W$ vertices) are copied as their words and combined in place. Since it
keeps no counter, `size()` and `empty()` read the $W$ words, while the
operations of two sets are the operators `&=`, `|=`, `-=` and `^=` in place and
`&`, `|`, `-` and `^` by value, each one operation per word.

```cpp
// declarations of <ADS/set/BoolSet.h>
template< std::size_t W >
class FixedBoolSet
{
 public:
 using Item = long;
 static constexpr long N = long( 64 * W );
 static constexpr long dim( void );
 constexpr std::size_t size( void ) const;
 constexpr bool empty( void ) const;
 constexpr bool contains( long x ) const;
 constexpr void insert( long x );
 constexpr void remove( long x );
 constexpr void clear( void );
 constexpr std::optional< long > min( void ) const;
 constexpr std::optional< long > max( void ) const;
 template< class F >
 constexpr void forEach( F && f ) const;
 constexpr bool intersects( const FixedBoolSet & B ) const;
 constexpr std::size_t intersectionSize( const FixedBoolSet & B ) const;
 constexpr FixedBoolSet & operator&=( const FixedBoolSet & B );
 constexpr const std::array< std::uint64_t , W > & words( void ) const;
 };
```

## 10.3 Sets on lists {#sec-10-3}

`ListSet` holds the items in an unsorted LIST, and needs of them only an
equality ([Montresor 2025, §8.2](Z-bibliography.md#ref-montresor2025)).
Thus, `contains()` scans the list, `insert()` scans it and adds the item at the
head if it is not there, and `remove()` scans it and unlinks the item, each
in $O( n )$ time; `insertNew()` adds at the head an item known to be absent,
in $O( 1 )$, which the operations of two sets use whenever the item is new
by construction. For instance, the union copies $B$ and adds the items of
$A$ not in $B$, the intersection takes the items of $A$ found in $B$, and
the symmetric difference adds to $A \setminus B$ the items of $B$ not in
$A$, all with $n$ (or $m$) scans of the other list:

--8<-- "generated/ListSet-setUnion.pseudo.md"

--8<-- "generated/ListSet-setIntersection.pseudo.md"

We declare the class and its operations of two sets as follows.

```cpp
// declarations of <ADS/set/ListSet.h>
template< std::equality_comparable T >
class ListSet
{
 public:
 using Item = T;
 ListSet( void ) = default;
 ListSet( std::initializer_list< T > items );
 std::size_t size( void ) const;
 bool empty( void ) const;
 bool contains( const T & x ) const;
 void insert( const T & x );
 void insertNew( const T & x );
 void remove( const T & x );
 std::optional< T > min( void ) const
  requires std::totally_ordered< T >;
 template< class F >
 void forEach( F && f ) const;
 using const_iterator = typename List< T >::const_iterator;
 };
template< class T >
ListSet< T > setUnion( const ListSet< T > & A , const ListSet< T > & B );
// and setIntersection(), setDifference(), setSymmetricDifference() alike
```

We remark that their cost $O( n m )$ cannot be improved when the items
can only be compared for equality.

<span id="lem-10-2"></span>**Lemma 10.2.** *If the items can only be
compared for equality, each algorithm that computes $A \cap B$ makes $n m$
comparisons in the worst case; the same holds for the union, the
difference and the symmetric difference.*

*Proof.* Let an adversary answer "different" to each comparison. If the
algorithm stops without having compared some $a \in A$ with some $b \in B$, the
input in which $a = b$ (and all the other items are distinct) agrees with each
answer given, and the algorithm therefore returns the same result on it; yet,
the intersections of the two inputs differ by $a$. The same argument holds for
the other operations, whose results also change with $a = b$. $\square$

`SortedListSet` keeps the list in increasing order, and needs a total order
of the items ([Montresor 2025, §8.3](Z-bibliography.md#ref-montresor2025)).
A search stops at the first item not smaller than $x$, and `insert()` puts
$x$ before that item ([Figure 10.2](10-set.md#fig-10-2)); the three
operations still cost $O( n )$, but `min()` and `max()` read the ends of
the list in $O( 1 )$.

![Figure 10.2. An insertion into a `ListSet`, at the head after a scan that does not find the item, and into a `SortedListSet`, before the first item not smaller than it (in color).](../figures/set-lists.svg){#fig-10-2}

--8<-- "generated/SortedListSet-insert.pseudo.md"

--8<-- "generated/SortedListSet-remove.pseudo.md"

With the lists sorted, the four operations are merges: the two lists are
scanned together, the smaller of their two current items is examined and
passed, and an item of $A$ only, of $B$ only, or of both goes to the
result if the operation takes it (`merge()`, whose three flags select the
operation, [Algorithm 10.1](10-set.md#alg-10-1)); for instance,
`setUnion()` is `merge( A , B , true , true , true )`, and the flags of
`setIntersection()`, `setDifference()` and `setSymmetricDifference()` are
(false, false, true), (true, false, false) and (true, true, false).

<span id="alg-10-1"></span>**Algorithm 10.1.** The merge of two sorted
lists ([Montresor 2025, §8.3](Z-bibliography.md#ref-montresor2025)); the
flags $a$, $b$ and $\mathit{both}$ take the items of $A$ only, of $B$ only
and of both.

--8<-- "generated/SortedListSet-merge.pseudo.md"

<span id="lem-10-3"></span>**Lemma 10.3.** *The merge makes at most
$n + m$ steps of one or two comparisons each (at most $2 ( n + m )$
comparisons, $n + m$ if a three-way comparison counts as one), writes the
result in increasing order in $O( n + m )$ time, and is optimal on lists, which
allow no access but a scan.*

*Proof.* Each step passes at least one item, and the result is
written in increasing order since each item written is the smallest of
those not yet passed. A list must be scanned up to its last item to know
it, which takes $\Omega( n + m )$ steps. $\square$

Note that the result is written by `insertLast()`, which appends after
the tail. We remark that the `C.insert( C.tail() , x )` of the book, with the
`insert()` of the LIST of section 4.1 that puts $x$ before the item in the
given position, would put $x$ before the last item; we append at
$\mathrm{next}( \mathrm{tail}() )$, the position past the end, instead.
The class also gives `list()`, i.e., the sorted LIST, read only.

Its declarations are the following.

```cpp
// declarations of <ADS/set/SortedListSet.h>
template< std::totally_ordered T >
class SortedListSet
{
 public:
 using Item = T;
 SortedListSet( void ) = default;
 SortedListSet( std::initializer_list< T > items );
 std::size_t size( void ) const;
 bool empty( void ) const;
 bool contains( const T & x ) const;
 void insert( const T & x );
 void insertLast( const T & x );
 void remove( const T & x );
 std::optional< T > min( void ) const;
 std::optional< T > max( void ) const;
 template< class F >
 void forEach( F && f ) const;
 const List< T > & list( void ) const;
 using const_iterator = typename List< T >::const_iterator;
 };
template< class T >
SortedListSet< T > merge( const SortedListSet< T > & A ,
                          const SortedListSet< T > & B , bool a , bool b ,
                          bool both );
template< class T >
SortedListSet< T > setUnion( const SortedListSet< T > & A ,
                             const SortedListSet< T > & B );
// and setIntersection(), setDifference(), setSymmetricDifference() alike
```

## 10.4 Sets on dictionaries {#sec-10-4}

Any DICTIONARY with a `forEach()` (e.g., a hash table or a search tree)
realizes the SET: the items are its keys, and the values are ignored
([Montresor 2025, §8.4 and §8.5](Z-bibliography.md#ref-montresor2025)).
`DictionarySet< D >` does so for a dictionary `D` of Chapter 7 and Chapter 8,
and three aliases name its usual forms: `ChainedHashSet` on a hash table with
lists of overflow, `OpenHashSet` on one with open addressing, and `TreeSet` on
a Red-Black tree. The three operations on single items cost $O( 1 )$ expected
amortized time on the hash tables, when these are built with the
restructuring on (the second argument of their constructors, false by
default, without which a table of size $m$ costs $O( 1 + n / m )$ with lists
and fills up with open addressing), and $O( \log n )$ on the tree (cf. [Chapter
7](07-dictionary.md#ch-7) and [Chapter 8](08-tree.md#ch-8)); `forEach()` costs
$O( n + m )$ on the table with lists, since it reads the $m$ heads and the $n$
cells, $O( m )$ on the table with open addressing, and $O( n )$, in order, on
the tree.

In this way, the adaptor makes every dictionary of the library a set of Morin
([Morin 2013, §1.2.3 and §1.2.4](Z-bibliography.md#ref-morin-cpp)), whose
interfaces `USet` and `SSet` are the concepts of `SetInterfaces.h` described
in [§1.3](01-introduction.md#sec-1-3), with their realizations on a vector,
`ArrayUSet` and `ArraySSet`, and the multiset `Bag` (with its `findAll()`) of
[§1.4](01-introduction.md#sec-1-4). Two more concepts of the same header state
what the adaptor needs of a dictionary `D`. A `KeyedDictionary` has the types
`D::Key` and `D::Value`, an `insert( k , v )`, a `remove( k )` and a
`findKey( k )` that gives the address of the key equal to $k$ that it holds
(nil if there is none). Its search may change the dictionary, but not the set
of its keys. An `OrderedDictionary` is a `KeyedDictionary` with
`lowerBoundKey( k )`, the address of the smallest key not smaller than $k$,
nil if none. On the first `DictionarySet< D >` is a `USet`, whose `find( x )`
is `findKey( x )`, and on the second also an `SSet`, whose `lowerBound( x )`
is `lowerBoundKey( x )`, i.e., the successor search; both members are
constrained by `requires`, and hence a hash table, which has no order, gives
no `lowerBound()`. Hash tables are of the first kind, and the search trees,
the skip lists, the B-trees and the sorted array of the second, each at the
cost of its search. Trees keep their `lowerBound()`, which gives the key with
its value as a map does (a pair or an iterator), and the adaptor reads the
address instead, which is the item of the interfaces of Morin. The dictionary
is a `mutable` member of the adaptor; hence a splay tree, whose searches move
its nodes, still splays in the constant `find()` of a `USet` and keeps the
amortized bound of the tree. The item of `remove( x )` may be one of the set,
`s.remove( *s.find( x ) )`, on every realization: the postcondition that $x$
is gone reads a copy of $x$ taken before the removal destroyed, moved or
overwrote it (since 0.2.0, [§1.7.1](01-introduction.md#sec-1-7-1)), and the
test `aliasing.usets` runs it on the sets of Morin, on `Bag` and on the sets
on dictionaries.

Both concepts `USet` and `SSet` require `insert()` and `remove()` to return
whether they changed the set. Hence the adaptor takes the answer of the
dictionary when its `insert()` and `remove()` return a `bool`, and otherwise
first checks whether the item is there ([Algorithm 10.2](10-set.md#alg-10-2));
a new key gets the value `true` when the values are `bool`, and the value made
by default otherwise. Its `contains( x )` is `findKey( x )` on a
`KeyedDictionary`, and the `contains()` of the dictionary on any other, while
`size()` and `empty()` are those of the dictionary, which `dictionary()`
gives, and `forEach( f )` calls $f$ on the keys in the order of the dictionary
(by its `forEach()` when it has one, by its iterators otherwise). When the
dictionary is a range, `begin()` and `end()` make the set a constant range of
its keys, in the same order.

We declare the adaptor and its three aliases as follows, and the example uses
the set on the Red-Black tree as an `SSet`.

```cpp
// declarations of <ADS/set/DictionarySet.h>
template< class D >
class DictionarySet
{
 public:
 using Item = typename D::Key;
 template< class... A >
  requires std::constructible_from< D , A... >
 explicit DictionarySet( A &&... a );
 std::size_t size( void ) const;
 bool empty( void ) const;
 bool contains( const Item & x ) const;
 bool insert( const Item & x );
 bool remove( const Item & x );
 const Item * find( const Item & x ) const
  requires KeyedDictionary< D >;
 const Item * lowerBound( const Item & x ) const
  requires OrderedDictionary< D >;
 template< class F >
 void forEach( F && f ) const;
 const D & dictionary( void ) const;
 auto begin( void ) const
  requires std::ranges::forward_range< const D >;
 auto end( void ) const
  requires std::ranges::forward_range< const D >;
 };
template< class T , class H = std::hash< T > >
using ChainedHashSet =
  DictionarySet< ChainedHashTable< T , bool , Chain::FRONT , H , NoCount > >;
template< class T , class H = std::hash< T > >
using OpenHashSet = DictionarySet< OpenHashTable< T , bool , H > >;
template< std::totally_ordered T >
using TreeSet = DictionarySet< RedBlackTree< T , bool > >;
```

```cpp
ADS::TreeSet< int > S;
for( int x : { 40 , 10 , 30 } )
 S.insert( x );
const int * y = S.lowerBound( 25 );  // *y == 30
const bool fresh = S.insert( 10 );   // false
```

<span id="alg-10-2"></span>**Algorithm 10.2.** The insertion and the
removal of `DictionarySet` ([Montresor 2025,
§8.4](Z-bibliography.md#ref-montresor2025)); "$D.\mathrm{insert}$ answers"
means that the `insert()` of the dictionary returns whether it added the
key.

--8<-- "generated/DictionarySet-insert.pseudo.md"

--8<-- "generated/DictionarySet-remove.pseudo.md"

<span id="lem-10-4"></span>**Lemma 10.4.** *Each operation of
`DictionarySet< D >` costs one operation of `D`, plus one search of `D`
for an `insert()` or a `remove()` of a dictionary that does not say
whether it changed its keys; hence the set has the bounds of the
dictionary, up to a factor of at most 2.*

*Proof.* The operations of the adaptor are those of
[Algorithm 10.2](10-set.md#alg-10-2) and calls of a single member of `D`,
whose answers they pass on; the dictionary keeps its invariant, and
the postconditions of `insert()` and `remove()` hold since the key was
added, or removed, by `D` or was already there, or already absent. $\square$

The operations of two sets of `SetOperations.h` take any SET that can be
copied and has a `forEach()` (the concept `IterableSet` of the header).
Thus, the union copies $A$ and inserts the items of $B$, and the
intersection copies the smaller set and removes its items not
in the other one; the difference copies $A$ and removes its items in $B$,
and the symmetric difference adds to $A \setminus B$ the items of $B$ not
in $A$.

--8<-- "generated/SetOperations-setIntersection.pseudo.md"

In `SetOperations.h` the concept and the four templates are declared as
follows.

```cpp
// declarations of <ADS/set/SetOperations.h>
template< class S >
concept IterableSet =
  Set< S > && std::copy_constructible< S > &&
  requires( const S s )
{ s.forEach( []( const typename S::Item & ) { } ); };
template< IterableSet S >
S setUnion( const S & A , const S & B );
template< IterableSet S >
S setIntersection( const S & A , const S & B );
template< IterableSet S >
S setDifference( const S & A , const S & B );
template< IterableSet S >
S setSymmetricDifference( const S & A , const S & B );
```

Each is a copy, a scan and $n$ or $m$ queries. Hence, on the hash tables
it costs $O( \max( m_A , n_A ) + \max( m_B , n_B ) )$ expected time
(exercise 8.6 of [Montresor 2025](Z-bibliography.md#ref-montresor2025)),
the scans paying the sizes of the tables, and on the trees
$O( ( n + m ) \log( n + m ) )$, $n$ and $m$ the sizes of $A$ and $B$, since
the queries or the insertions may be those of the larger set (cf. exercise
8.7). Realizations that do better
have specific operations, which overload the generic ones (`BoolSet`,
`ListSet`, `SortedListSet` and `RoaringBitmap`). At the contract level 3 a
result is checked item by item against the definition of its operation.

`LinkedHashSet` is a hash table whose `forEach()` follows the order of
insertion (exercise 8.9). A LIST keeps the items in that order, and a table
with lists of overflow (which starts with 7 lists and grows by restructuring)
maps each item to its position in the list ([Figure 10.3](10-set.md#fig-10-3)).
An insertion appends the item to the list and indexes its position, and a
removal looks the position up and unlinks it, both in $O( 1 )$ expected time,
while `forEach()` scans the list in $O( n )$ instead of the $O( n + m )$ of the
table.

![Figure 10.3. A `LinkedHashSet` after the insertions of `c`, `a`, `b` and `d` (in color, the last): the list of the order, whose positions are $p_1 , \ldots , p_4$, and the table of lists that maps each item to its position, drawn with 5 lists for brevity (the class starts with 7).](../figures/set-linked.svg){#fig-10-3}

--8<-- "generated/LinkedHashSet-insert.pseudo.md"

--8<-- "generated/LinkedHashSet-remove.pseudo.md"

Its class is declared as follows (its copy assignment is deleted).

```cpp
// declarations of <ADS/set/LinkedHashSet.h>
template< class T , class H = std::hash< T > >
class LinkedHashSet
{
 public:
 using Item = T;
 LinkedHashSet( void );
 LinkedHashSet( const LinkedHashSet & o );
 std::size_t size( void ) const;
 bool empty( void ) const;
 bool contains( const T & x ) const;
 void insert( const T & x );
 void remove( const T & x );
 template< class F >
 void forEach( F && f ) const;
 using const_iterator = typename List< T >::const_iterator;
 };
```

<span id="lem-10-5"></span>**Lemma 10.5.** *A `LinkedHashSet` keeps
the invariant that each item of the set is once in its list, indexed by
the table at its own position, and that the table has no other item. Its
list holds the items in the order in which they entered the set (an item
removed and inserted again goes to the end, one inserted again while in
the set keeps its place). Under the simple uniformity of the hash function
(cf. [§7.1](07-dictionary.md#sec-7-1)), `contains()`, `insert()` and
`remove()` cost $O( 1 )$ expected amortized time, and `forEach()`, as the
scan by the iterators, costs $O( n )$ time.*

*Proof.* `insert( x )` adds a cell to the list only if the table does not
hold $x$, at the position past the tail, and indexes that position (lines
2 to 4 of the insertion above). In turn, `remove( x )` takes the position
from the table and removes both the key and the cell (line 3 of the
removal). Each keeps the invariant (which `indexed()` checks at the
contract level 3), and the list, only appended to or unlinked, keeps the
order of entry. The table with lists of overflow starts with 7 lists and
doubles or halves at the loads 2 and $1 / 2$; hence its operations cost
$O( 1 )$ expected time, with the restructurings amortized (cf.
[§7.4](07-dictionary.md#sec-7-4)), and the list inserts and unlinks a cell
at a known position in $O( 1 )$ time (cf. [Chapter 2](02-sequence.md#ch-2)).
Finally, `forEach()` follows the $n$ cells of the list and never reads the
table. $\square$

Finally, `HashMultiset` realizes a multiset on a hash table with lists of
overflow that maps each item to its multiplicity (exercise 8.10): the insertion
of a new item sets its counter to 1 and that of an item already there
increments it, while a removal decrements the counter and removes the item when
it reaches 0. Each operation costs $O( 1 )$ expected amortized time,
`count( x )` gives
the multiplicity of $x$, and the invariant is that the size equals the sum of
the counters, none of which is 0. We remark that `ListSet`, `SortedListSet`,
`LinkedHashSet`, `HashMultiset` (whose items are the pairs of an item and its
count), `BoolSet` and `RoaringBitmap` are also constant ranges, with `begin()`
and `end()` (and `cbegin()` and `cend()`), which visit the items in the order
of their `forEach()`.

--8<-- "generated/HashMultiset-insert.pseudo.md"

--8<-- "generated/HashMultiset-remove.pseudo.md"

Its declarations follow; `distinct()` gives the number of the distinct items,
and `size()` the sum of their multiplicities.

```cpp
// declarations of <ADS/set/HashMultiset.h>
template< class T , class H = std::hash< T > >
class HashMultiset
{
 public:
 using Item = T;
 HashMultiset( void );
 std::size_t size( void ) const;
 std::size_t distinct( void ) const;
 bool empty( void ) const;
 bool contains( const T & x ) const;
 std::size_t count( const T & x ) const;
 void insert( const T & x );
 void remove( const T & x );
 template< class F >
 void forEach( F && f ) const;
 };
```

Finally, `SpaceEfficientSortedSet` is the space-efficient sorted set of [Morin
2013, exercise 4.13](Z-bibliography.md#ref-morin-cpp) (his `SESSet`), an
`SSet` of ordered items that needs only the space of its $n$ items and
$O( n / b + b )$ more places, $b \ge 3$ a parameter of the constructor (32 by
default, with the seed of the skip list). The items are kept in increasing
order in a list of *blocks*, as in the `SEList` of [Morin 2013,
§3.3](Z-bibliography.md#ref-morin-cpp) (cf. [Chapter 2](02-sequence.md#ch-2)).
Each block is a circular buffer of $b + 1$ places, and each block but the last
holds from $b - 1$ to $b + 1$ items. A `SkipList` ([Chapter
7](07-dictionary.md#ch-7)) indexes the blocks, the key of a block being its
largest item, read in the block at each comparison. The blocks partition the
sorted items into intervals; hence their order never changes when items move
between neighbors, and the skip list sees only the creation and the removal
of a block (and of a largest item of the last one, which is indexed again).
Its `lowerBound( x )` finds the first block whose largest item is not smaller
than $x$ and then $x$ in it by a binary search, and `find( x )` and
`contains( x )` are a `lowerBound( x )` followed by a test of equality:

--8<-- "generated/SpaceEfficientSortedSet-lowerBound.pseudo.md"

An insertion into a block with room moves the shorter side of the block by one
place, at most $b / 2$ items. If the block of $x$ is full, the insertion looks
for a block with room among the next $b - 1$ ones. It then moves the last item
of each full block before it to the front of the next one, in $O( 1 )$ time per
block in a circular buffer, after which the block of $x$ has room ([Figure
10.4](10-set.md#fig-10-4)); if the list of the blocks ends before a block with
room, a new last block takes the last item of the old one. If those $b - 1$
blocks are all full too, a new block follows them, and the $b ( b + 1 )$ items
of the $b$ full blocks are spread over the $b + 1$ blocks, $b$ each. A removal
that leaves a block with $b - 2$ items borrows one item from the next blocks in
the same way, up to the first one with more than $b - 1$ items or to the last
one. If the next $b - 1$ blocks hold $b - 1$ items each, the items of the $b$
blocks are gathered into the first $b - 1$ of them and the last one is freed
([Algorithm 10.3](10-set.md#alg-10-3)). This class has no copy, since its
blocks are linked by pointers; `capacity()` gives its places, `size()`,
`empty()` and `forEach()` the rest.

Its declarations are the following.

```cpp
// declarations of <ADS/set/SpaceEfficientSortedSet.h>
template< std::totally_ordered T >
 requires std::semiregular< T >
class SpaceEfficientSortedSet
{
 public:
 using Item = T;
 explicit SpaceEfficientSortedSet( std::size_t b = 32 ,
                                   std::uint64_t seed = 1 );
 ~SpaceEfficientSortedSet();
 std::size_t size( void ) const;
 bool empty( void ) const;
 std::size_t capacity( void ) const;
 bool contains( const T & x ) const;
 const T * find( const T & x ) const;
 const T * lowerBound( const T & x ) const;
 bool insert( const T & x );
 bool remove( const T & x );
 template< class F >
 void forEach( F && f ) const;
 };
```

![Figure 10.4. A `SpaceEfficientSortedSet` with $b = 4$, i.e., blocks of 5 places, and above each block its key in the skip list, its largest item, before and after `insert(9)`: the block $B_0$ of 9 is full, the last items 14 and 31 of the full blocks $B_0$ and $B_1$ move to the front of the next blocks (violet), and 9 then takes its place in $B_0$ (orange).](../figures/set-sesset.svg){#fig-10-4}

<span id="alg-10-3"></span>**Algorithm 10.3.** The insertion and the
removal of `SpaceEfficientSortedSet` ([Morin 2013, exercise
4.13](Z-bibliography.md#ref-morin-cpp)); $B_0 , B_1 , \ldots$ are the
blocks from that of $x$ on.

--8<-- "generated/SpaceEfficientSortedSet-insert.pseudo.md"

--8<-- "generated/SpaceEfficientSortedSet-remove.pseudo.md"

<span id="lem-10-6"></span>**Lemma 10.6.** *A `SpaceEfficientSortedSet`
of $n$ items has at most $n / ( b - 1 ) + 1$ blocks and at most
$2 ( n / ( b - 1 ) + 1 ) + b + 1$ empty places, i.e., it takes the space
of $n + O( n / b + b )$ items; a search costs $O( \log n )$ expected time,
and any sequence of $m$ insertions and removals from the empty set costs
$O( m ( \log n + b ) )$ expected time, $n$ being the largest size reached.*

*Proof.* The blocks but the last hold at least $b - 1$ items each, which
bounds their number; each of them has at most 2 empty places, and the last
at most $b + 1$ (as the test `ods_trees.ods-ex4.13.sesset` checks). A search
is one search of the skip list on at most $n / ( b - 1 ) + 1$ keys, in
$O( \log n )$ expected time, and a binary search in a block, in
$O( \log b )$. An insertion or a removal costs a search, $O( b )$ for the
moves inside a block and the shifts along at most $b$ blocks, $O( 1 )$
operations of the skip list, and possibly a spread or a gather, each of
$O( b^2 )$ moves. To bound the latter, we follow the proof of [Morin 2013,
Lemma 3.1](Z-bibliography.md#ref-morin-cpp) and call a block *fragile* if
it is not the last and holds $b - 1$ or $b + 1$ items. An operation with no
spread or gather changes the number of items only of the blocks at the
ends of its shifts, plus possibly a new last block. There are at most two
rounds of shifts, since after a round the item may belong to the next
block, which is then full; hence it increases the number $\Phi$ of fragile
blocks by at most a constant $c$. A
spread finds $b$ fragile blocks (full), and leaves $b + 1$ blocks of $b$
items; a gather finds $b - 1$ fragile blocks (of $b - 1$ items) after the
one of $b - 2$, and leaves $b - 2$ blocks of $b$ items and one of $b - 1$.
Each thus decreases $\Phi$ by at least $b - 2 \ge b / 3$. Since
$\Phi \ge 0$ starts at 0, the spreads and the gathers are at most
$3 c m / b$, at the cost of $O( b^2 )$ each, i.e., $O( b m )$ in all.
$\square$

Hence $b$ trades space for time: with $b = \Theta( \log n )$ the set takes
the space of its items plus $O( n / \log n )$, and its operations keep the
bound $O( \log n )$ of a skip list, with $n / b$ nodes of the skip list
instead of $n$ (each with its links and its allocation). Whether the
binary search in a block of contiguous items makes the search faster than
that of a skip list on all the items, which misses the cache at each step,
belongs to the campaign of [Appendix B](B-benchmarks.md#app-B).

## 10.5 Compressed bitmaps {#sec-10-5}

A boolean vector takes a bit per integer of the universe, which is usually too
much for a large universe (e.g., the integers of 32 bits), and the sorted list
takes a word per item, which is too much for the dense sets. The Roaring bitmap
of [Chambi et al. 2016](Z-bibliography.md#ref-chambi2016) interpolates between
the two. It cuts the universe into *chunks* of $2^{16}$ integers by their top
16 bits. Each chunk that holds some item is a *container* of the low 16 bits of
its items, and the containers are kept in a vector sorted by the chunks
([Figure 10.5](10-set.md#fig-10-5)). A container is

* an *array container*, the sorted array of the low bits, when the chunk
  holds at most 4096 items (2 bytes per item, at most 8 KB);
* a *bitmap container*, the $2^{16}$ bits of the chunk in 1024 words
  (8 KB), when it holds more.

Note that the two forms take the same space at 4096 items ($4096 \cdot 16 =
2^{16}$ bits), and the threshold chooses the smaller one in either case.

![Figure 10.5. A `RoaringBitmap` with three containers: the chunks $K$, kept apart for the searches, an array container of 3 items, a bitmap container of 5000 items, and the array into which `insert`$( 5 \cdot 2^{16} + 7 )$ puts the low bits 7 (in color).](../figures/set-roaring.svg){#fig-10-5}

<span id="lem-10-7"></span>**Lemma 10.7.** *No container of a
`RoaringBitmap` takes more than 8 KB, and a set of $n$ items in $c$
containers takes at most $\min( 2 n , 2^{29} ) + O( c )$ bytes, i.e., about
the smaller of the space of a sorted array of 16 bits per item and that of
a boolean vector on the universe, counting the items held (an array grows
geometrically and does not shrink, and its capacity may thus be up to 8 KB
whatever it holds).*

*Proof.* An array container of $k \le 4096$ items takes $2 k \le 8192$ bytes,
while a bitmap container takes 8192 bytes and holds $k > 4096$ items, i.e.,
fewer than $2 k$ bytes. Hence each container takes at most $\min( 2 k , 8192 )$
bytes for its $k$ items, and summing over the containers gives at most $2 n$
bytes and at most $2^{16} \cdot 8192 = 2^{29}$ bytes, the bits of the universe.
Finally, the keys and the counts of the containers add $O( c )$. $\square$

We keep the chunks apart in an array, and a search finds the container
by a binary search on them, which therefore reads 2 bytes per step. It
has no branch, since the comparison chooses the half by a conditional move
([Algorithm 10.4](10-set.md#alg-10-4)); the halves are not equal when the
number of chunks is not a power of 2, and the following lemma shows that
the search is still exact.

<span id="lem-10-8"></span>**Lemma 10.8.** *On a sorted array $K$ of $c \ge 1$
chunks, `find()` of $\kappa$ returns the first place of $K$ whose chunk is not
smaller than $\kappa$ ($c$ if there is none), after $\lceil \log_2 c \rceil$
iterations.*

*Proof.* We show that the loop keeps the invariant that the chunks before
the place $\beta$ are smaller than $\kappa$ and those from the place
$\beta + n$ on are not (the places past the end counting as not smaller),
which holds at the start with $\beta = 0$ and $n = c$. Let
$h = \lfloor n / 2 \rfloor$. If $K[ \beta + h ] < \kappa$, all the chunks
up to $\beta + h$ are smaller, since $K$ is sorted, and the new
$\beta + h$ and $n - h$ have the same end $\beta + n$. Otherwise the chunks
from $\beta + h$ on are not smaller, and so are those from
$\beta + n - h \ge \beta + h$ on, which is the new end. When $n = 1$ the
answer is $\beta$ or $\beta + 1$, and the last test chooses between them.
Since $n$ becomes $\lceil n / 2 \rceil$ at each iteration, there are
$\lceil \log_2 c \rceil$ of them. $\square$

Furthermore, the search then tests a bit, or searches the array in the same
way, in $O( \log c )$ time plus $O( \log 4096 )$ in an array ([Algorithm
10.4](10-set.md#alg-10-4)). An insertion sets a bit, or shifts the array to
make room (at most 4096 items, a few lines of cache), and an array that passes
4096 items becomes a bitmap (an insertion that opens a container shifts the
$c$ containers and chunks after it, in $O( c )$); a removal clears a bit or
shifts the array, removes a container left empty (again in $O( c )$), and
turns into an array a bitmap that falls to
4096 items.

<span id="alg-10-4"></span>**Algorithm 10.4.** The search of a chunk,
and the search, the insertion and the removal of a Roaring bitmap
([Chambi et al. 2016](Z-bibliography.md#ref-chambi2016)).

--8<-- "generated/RoaringBitmap-RoaringContainers-find.pseudo.md"

--8<-- "generated/RoaringBitmap-RoaringContainers-contains.pseudo.md"

--8<-- "generated/RoaringBitmap-RoaringContainers-insert.pseudo.md"

--8<-- "generated/RoaringBitmap-RoaringContainers-remove.pseudo.md"

The operations of two sets merge the two vectors of the containers by
their chunks, as in [Algorithm 10.1](10-set.md#alg-10-1), and combine the
containers of the same chunk; a chunk of one set only is copied, or
dropped, according to the operation.

--8<-- "generated/RoaringBitmap-setIntersection.pseudo.md"

We combine two containers according to their forms. Two bitmaps are combined
word by word, with the bits of the result counted in the same pass (a vector at
a time with Highway, as in `BoolSet`), and a result of at most 4096 items is
written as an array. Otherwise, the pair is (ii) a bitmap and an array, by
testing, setting, clearing or flipping the bits of the array in a copy of the
bitmap; (iii) two arrays, with Highway, by blocks of $L \le 8$ items, the lanes
of 16 bits of the vectors of the processor. For the intersection and the
difference, a block of each array is compared all against all by the
comparisons with the $L$ rotations of the other block (the method of [Schlegel
et al. 2011](Z-bibliography.md#ref-schlegel2011), who use one comparison of
strings of SSE4.2), the items found (or not found in any block of the other
array) are compressed and stored, and the block that ends first moves on. For
the union, the two blocks are merged by the network of minima and maxima of
[Inoue and Taura 2015](Z-bibliography.md#ref-inoue2015), the $L$ smallest are
written but those equal to the one before them, and the next block comes from
the array with the smaller head; a union or a symmetric difference of more than
4096 items becomes a bitmap. Each pair of containers thus costs $O( 4096 )$
word operations at most (and usually much less, e.g., $O( k_A + k_B )$ for two
arrays of $k_A$ and $k_B$ items).

The class also has `rank( x )`, the number of items smaller than $x$,
which sums the counts $| X_j |$ of the containers $X_j$ before that of $x$
and adds the place of $x$ in it, in $O( c )$ time plus a search or the
counts of at most 1024 words; `select( i )` gives the item of rank $i$, by
the same counts, and `lowerBound( x )` an iterator on the first item not
smaller than $x$.

--8<-- "generated/RoaringBitmap-RoaringContainers-rank.pseudo.md"

--8<-- "generated/RoaringBitmap-RoaringContainers-select.pseudo.md"

--8<-- "generated/RoaringBitmap-RoaringContainers-lowerBound.pseudo.md"

We declare it as follows. Besides the members above, `containers()` and
`bitmaps()` count the containers and those of them that are bitmaps,
`bytes()` gives the space and `items()` the sorted items. The constructor
from an array builds the bitmap of $n$ sorted items, and the example makes
a bitmap container of 5000 even integers.

```cpp
// declarations of <ADS/set/RoaringBitmap.h>
template< class E = detail::RoaringEngine , class Policy = NoObservers >
class BasicRoaringBitmap
{
 public:
 using Item = std::uint32_t;
 using Engine = E;
 static constexpr std::uint32_t ARRAY = 4096;
 using Inserted = mod::Inserted< std::uint32_t , std::uint32_t >;
 using Erased = mod::Erased< std::uint32_t , std::uint32_t >;
 using BulkInserted = mod::BulkInserted< std::uint32_t >;
 using BulkErased = mod::BulkErased< std::uint32_t >;
 BasicRoaringBitmap( void ) = default;
 BasicRoaringBitmap( const BasicRoaringBitmap & o );
 BasicRoaringBitmap( const std::uint32_t * a , std::size_t n );
 bool contains( std::uint32_t x ) const;
 bool insert( std::uint32_t x );
 bool remove( std::uint32_t x );
 std::size_t size( void ) const;
 bool empty( void ) const;
 void clear( void );
 void swap( BasicRoaringBitmap & o ) noexcept;
 template< class Q >
 void unionWith( const BasicRoaringBitmap< E , Q > & o );
 template< class Q >
 void intersectWith( const BasicRoaringBitmap< E , Q > & o );
 template< class Q >
 void differenceWith( const BasicRoaringBitmap< E , Q > & o );
 template< class Q >
 void symmetricDifferenceWith( const BasicRoaringBitmap< E , Q > & o );
 std::size_t containers( void ) const;
 std::size_t bitmaps( void ) const;
 std::size_t bytes( void ) const;
 template< class F >
 void forEach( F && f ) const;
 std::vector< std::uint32_t > items( void ) const;
 std::size_t rank( std::uint32_t x ) const;
 const E & engine( void ) const;
 using const_iterator = typename E::const_iterator;
 const_iterator lowerBound( std::uint32_t x ) const;
 const_iterator select( std::size_t i ) const;
 };
using RoaringBitmap = BasicRoaringBitmap<>;
template< class E , class P >
BasicRoaringBitmap< E , P > setUnion( const BasicRoaringBitmap< E , P > & A ,
				      const BasicRoaringBitmap< E , P > & B );
// and setIntersection(), setDifference(), setSymmetricDifference() alike
```

```cpp
ADS::RoaringBitmap R;
for( std::uint32_t x = 0 ; x < 5000 ; ++x )
 R.insert( 2 * x );
const std::size_t r = R.rank( 101 );      // 51 items below
const std::uint32_t z = *R.select( 10 );  // 20
const std::size_t b = R.bitmaps();        // 1: 5000 > 4096
```

It is fair to remark that the library of Roaring has a third form of
container, for the runs of consecutive integers, and the lazy unions of
many bitmaps whose counts are computed at the end ([Lemire et al.
2018](Z-bibliography.md#ref-lemire2018)); our containers have neither. The
bitmaps of the other families (WAH, Concise, EWAH) compress runs of words,
and are reported by [Chambi et al. 2016](Z-bibliography.md#ref-chambi2016)
to be slower to combine.

**The engines and the changes.** The containers above are the *engine* of
ADS, `detail::RoaringContainers`, and `RoaringBitmap` is
`BasicRoaringBitmap< E , Policy >` (since 0.2.0) on the default engine, with no
observer. With `ADS_ROARING_CROARING` (since 0.2.0) defined to 1 in a program
that links CRoaring (`ADS_WITH_CROARING`, which the target `ADS::CRoaring` of
CMake defines), the default engine is instead `detail::CRoaringContainers`, a
`roaring_bitmap_t` kept by value on which each operation calls the function of
CRoaring that does it. Since CRoaring has the containers of runs and the
kernels of [Lemire et al. 2018](Z-bibliography.md#ref-lemire2018), it may well
be the faster engine for the operations of two sets; ours, the one this section
describes, stays the default, and the library thus needs no other library for
its bitmaps. The interface, the contracts and the events are the same on both
engines, but for three counts: on CRoaring `containers()` includes the
containers of runs, `bitmaps()` does not, and `bytes()` is the sum that
CRoaring reports. We remark that the engine is part of the type, hence two
translation units built with different values of the macro cannot share a
`RoaringBitmap` by mistake, and a program that wants both engines names the one
it wants as the first parameter.

The changes are told through the policy `Policy` of
[§1.13](01-introduction.md#sec-1-13), the last parameter, `NoObservers` by
default, with which each operation compiles to the call of the engine (e.g.,
`BasicRoaringBitmap< RoaringBitmap::Engine , Dynamic<> >` takes observers at
run time on the default engine). `Inserted` follows an insertion and `Erased`
a removal (the rule of every emitter), both only when the set changes; the
test of `contains()` comes first, hence an observer that refuses the change
by `prepare()` finds the set as it was. The operations in place with
another set (`unionWith()`, `intersectWith()`, `differenceWith()` and
`symmetricDifferenceWith()`, since 0.2.0) send, after the operation,
`BulkErased` with the items that left and `BulkInserted` with those that came.
These items are computed by the operations of two sets above only when some
observer listens; without one, an operation in place costs that of the engine.
Finally, `clear()` sends `Cleared`, a swap (hence an assignment) sends
`Rebuilt` to the observers of both sets, and a set moved from sends `Cleared`
to its observers, whereas a copy or a move has no observer.

## 10.6 Intersections of sorted sequences {#sec-10-6}

The intersection of two sorted sequences is the core of the answer to a
query of several words by an inverted index, each word having the sorted
list of the documents that contain it ([Ferragina 2023, chapter
6](Z-bibliography.md#ref-ferragina2023)). There $m \le n$, and the two
lists may differ in length by orders of magnitude; `SortedIntersection.h`
gives the algorithms of that chapter, on vectors of any type with a strict
order, strictly increasing, and [Table 10.2](10-set.md#tab-10-2)
summarizes them.

<span id="lem-10-9"></span>**Lemma 10.9.** *An algorithm that intersects
by comparisons a sorted array of $n$ items with one of $m \le n$ items
makes, in the worst case, at least*

$$
\log_2 \binom{n}{m} \ge m \log_2 \frac{n}{m} \tag{10.2}
$$

*comparisons.*

*Proof.* When $B \subseteq A$, the algorithm must find out which of the
$\binom{n}{m}$ subsets of $A$ of $m$ items $B$ is. A tree of binary
comparisons with that many leaves has depth at least the logarithm of
their number, and the inequality follows from $\binom{n}{m} \ge
( n / m )^m$. $\square$

In `intersectMerge()`, the merge (the procedure of [Algorithm
10.1](10-set.md#alg-10-1) on arrays) makes at most $n + m$ steps of one or
two comparisons each, i.e., fewer than $2 ( n + m )$ comparisons, and is
optimal when $m$ and $n$ are close, since then (10.2) is of the order of $n +
m$; it is far from (10.2) when $m \ll n$. A binary search in $A$ of each item
of $B$ (`intersectBinarySearch()`) costs $O( m \log n )$, which is better than
the merge when $m = o( n / \log n )$. The mutual partition of [Baeza-Yates
2004](Z-bibliography.md#ref-baezayates2004) (`intersectMutualPartition()`)
searches the median of the shorter list in the longer one, which splits both
lists into two pairs of shorter lists, and recurs on each pair, with the roles
swapped when the part of the longer list is the shorter; its cost $O( m ( 1 +
\log( n / m ) ) )$ meets (10.2).

--8<-- "generated/SortedIntersection-partition.pseudo.md"

The doubling reaches the same bound with no recursion
([Algorithm 10.5](10-set.md#alg-10-5)). Each item of $B$ is searched in
$A$ from the place of the previous one, by probes at the distances
$1 , 2 , 4 , \ldots$ and then a binary search in the last gap (the
exponential search of [Bentley and Yao
1976](Z-bibliography.md#ref-bentley1976)).

<span id="alg-10-5"></span>**Algorithm 10.5.** The intersection by
doubling ([Ferragina 2023, chapter 6](Z-bibliography.md#ref-ferragina2023);
[Bentley and Yao 1976](Z-bibliography.md#ref-bentley1976)).

--8<-- "generated/SortedIntersection-intersectDoubling.pseudo.md"

<span id="lem-10-10"></span>**Lemma 10.10.** *Let the $j$-th item of $B$ be
found (or placed) $\Delta_j \ge 0$ places after the previous one in $A$.
Then the intersection by doubling makes
$O( \sum_j ( 1 + \log_2 ( 1 + \Delta_j ) ) )$ comparisons, and*

$$
\sum_{j=1}^m \bigl( 1 + \log_2 ( 1 + \Delta_j ) \bigr) \le
m + m \log_2 \frac{n + m}{m} \le 2 m + m \log_2 \frac{n}{m} ;
\tag{10.3}
$$

*hence it costs $O( m ( 1 + \log( n / m ) ) )$ time, which meets (10.2).*

*Proof.* The probes at the distances $1 , 2 , \ldots , 2^i$ stop at the
first $i$ with $2^i \ge \Delta_j$, i.e., after at most
$1 + \lceil \log_2 ( 1 + \Delta_j ) \rceil$ comparisons, and the binary
search in the last gap, of at most $2^{i-1}$ places, takes at most as
many. Since the places found do not decrease, the gaps $\Delta_j$ sum to
at most $n$, and hence the numbers $1 + \Delta_j$ sum to at most $n + m$.
Since the logarithm is concave, the sum of the logarithms of $m$ positive
numbers of a given sum is largest when they are equal (the inequality of
Jensen). This gives the first inequality of (10.3), and the
second follows from $n + m \le 2 n$. $\square$

The *two-level storage* keeps in an array $A'$ the first item of each
block of $L$ items of $A$; a merge of $A'$ with $B$ finds the block where
each item of $B$ may be, and each block met is merged with its items of
$B$ (`intersectTwoLevel()`), in $O( n / L + m L )$ time, i.e.,
$O( \sqrt{n m} )$ for $L = \sqrt{n / m}$. On the disk, with blocks of $B$
items (cf. Chapter 23), a block of $A$ met costs at most
$\lceil L / B \rceil + 1$ reads. Hence
`intersectTwoLevelExternal()`, after `twoLevelHeaders()` has written the
first item of each block of $A$ into a separate file $H$ by one scan, takes
$O( n / L B + m L / B + m )$ I/Os,
against the $\lceil n / B \rceil + \lceil m / B \rceil$ of
`intersectMergeExternal()`.

--8<-- "generated/SortedIntersection-intersectTwoLevel.pseudo.md"

--8<-- "generated/SortedIntersection-intersectTwoLevelExternal.pseudo.md"

Finally, the *permuted buckets* of [Sanders and Transier
2007](Z-bibliography.md#ref-sanders2007) map the universe $[ 0 , 2^w )$ by
the permutation $\pi( x ) = ( a x + c ) \bmod 2^w$, with $a$ odd so that
$\pi$ is invertible, and split each list by the top
$\ell = \lceil \log_2( n / L ) \rceil$ bits of its images into buckets of
about $L$ items, sorted and addressed by a table of offsets. An image of
the shorter list is looked for in the bucket of the longer one named by
its top bits; hence a bucket of $A$ is read only if $B$ has an item in
it, at most once, and the time is $O( m + \min\{ n , m L \} + k \log k )$,
$k$ the size of the result, in expectation over images of the keys that are
uniform and independent (the map $\pi$ is fixed by the $a$ and $c$ of the
caller, and keys chosen in one bucket make it $O( m + n + k \log k )$).
Note that the lists need not be sorted beforehand, only their images are.

--8<-- "generated/SortedIntersection-PermutedBuckets-build.pseudo.md"

--8<-- "generated/SortedIntersection-PermutedBuckets-intersect.pseudo.md"

The sequences of a compressed index are not vectors, and they are read by
cursors that move forward rather than by subscripts. `intersectCursors( c ,
emit )` (since 0.2.0) intersects $k \ge 1$ such sequences, each read by a
cursor of the concept `SeekCursor` (`valid()`, `value()`, `next()`, and
`advance_to( x )`, on the first item $\ge x$ from the current one, as the
cursor of `EliasFano` of [§22.6](22-succinct.md#sec-22-6)), and passes the
common items in increasing order to `emit`. It is the adaptive algorithm of
[Demaine et al. 2000](Z-bibliography.md#ref-demaine2000): a candidate $x$ is
sought in each sequence in turn, and the item found replaces it when it is
larger, so that each step either moves a cursor past an item that cannot be
in the result or confirms $x$ in one more sequence. The work is therefore
that of the seeks, which the cursor of `EliasFano` answers by a scan of the
words near its place and by a select farther, and no item is decoded but
those met; passing the shortest sequence first gives the order of the SvS
algorithm of [Barbay et al. 2009](Z-bibliography.md#ref-barbay2009).

--8<-- "generated/SortedIntersection-intersectCursors.pseudo.md"

<span id="lem-10-11"></span>**Lemma 10.11.** *The two-level intersection
takes $O( n / L + m + \min( n , m L ) )$ time, and
`intersectTwoLevelExternal()` $O( n / ( L B ) + m ( L / B + 2 ) )$ reads
of blocks of $B$ items. The permuted buckets take
$O( m + \min( n , m \lambda ) + k \log k )$ time, where $\lambda$ is the
largest bucket of the longer list and $k$ the size of the result; if the
images of the keys are uniform and independent, a bucket has on the
average at most $L$ items.*

*Proof.* In the pseudocode of `intersectTwoLevel()` above, the index $h$ only
increases and walks $A'$ once, in $O( n / L )$ steps. Also the pointer $p$ only
increases, which bounds its steps by $n$; moreover, for each $b \in B$ it stays
in the block $[ h L , ( h + 1 ) L )$, which bounds its steps by $L$ per item of
$B$. Each item of $B$ costs $O( 1 )$ more, and the result is correct since $b$
can be in $A$ only in the last block whose first item is not larger than $b$.
On the disk, the headers are read once, in $\lceil n / ( L B ) \rceil$ reads,
and each item of $B$ reads at most the $\lceil L / B \rceil + 1$ blocks of the
disk that its block of $A$ meets. In the permuted buckets, the images of the
shorter list are visited once, and for each of them the pointer $j$ scans its
bucket of the longer list from the place of the previous image; $j$ only
increases, which bounds its steps by $n$, and in a bucket it scans at most
$\lambda$ places per image. Sorting the result at the end costs $O( k \log k )$
time. Finally, with $\ell = \lceil \log_2 ( n / L ) \rceil$ top bits there are
$2^\ell \ge n / L$ buckets, and $n$ uniform images give a bucket at most $n /
2^\ell \le L$ items on the average. $\square$

<span id="tab-10-2"></span>**Table 10.2.** The intersections of a sorted
list of $n$ items and one of $m \le n$ items ([Ferragina 2023, chapter
6](Z-bibliography.md#ref-ferragina2023)).

| Algorithm | Function | Time | Preferable |
|---|---|---|---|
| merge | `intersectMerge()` | $O( n + m )$ | $m$ close to $n$ |
| binary searches | `intersectBinarySearch()` | $O( m \log n )$ | $m = o( n / \log n )$ |
| mutual partition | `intersectMutualPartition()` | $O( m ( 1 + \log( n / m ) ) )$ | optimal by (10.2), recursive |
| doubling | `intersectDoubling()` | $O( m ( 1 + \log( n / m ) ) )$ | optimal, no recursion |
| two levels | `intersectTwoLevel()` | $O( n / L + m L )$ | on the disk, few reads |
| permuted buckets | `PermutedBuckets` | $O( m + \min\{ n , m L \} + k \log k )$ expected over uniform images | similar lengths, unsorted lists |
| adaptive, on cursors | `intersectCursors()` | the seeks of the cursors | compressed sequences, $k \ge 2$ lists |

We declare the functions of `SortedIntersection.h` as follows; the constructor
of `PermutedBuckets` takes the list, the width $w$ of the universe, the length
$L$ and the constants $a$ and $c$ of $\pi$; `intersect()` stores in `*scanned`,
when given, the places scanned, and `values()` gives the list back.

```cpp
// declarations of <ADS/set/SortedIntersection.h>
class PermutedBuckets
{
 public:
 PermutedBuckets( const std::vector< std::uint64_t > & A , unsigned w ,
                  std::size_t L , std::uint64_t a , std::uint64_t c );
 std::size_t size( void ) const;
 std::size_t buckets( void ) const;
 std::vector< std::uint64_t >
 intersect( const PermutedBuckets & other ,
            std::size_t * scanned = nullptr ) const;
 std::vector< std::uint64_t > values( void ) const;
 };
template< SeekCursor C , class F >
void intersectCursors( std::span< C > c , F emit );
template< class T , class C = std::less<> >
std::vector< T > intersectMerge( const std::vector< T > & A ,
                                 const std::vector< T > & B , C less = C() );
template< class T , class C = std::less<> >
std::vector< T > intersectBinarySearch( const std::vector< T > & A ,
                                        const std::vector< T > & B ,
                                        C less = C() );
template< class T , class C = std::less<> >
std::vector< T > intersectMutualPartition( const std::vector< T > & A ,
                                           const std::vector< T > & B ,
                                           C less = C() );
template< class T , class C = std::less<> >
std::vector< T > intersectDoubling( const std::vector< T > & A ,
                                    const std::vector< T > & B ,
                                    C less = C() );
template< class T , class C = std::less<> >
std::vector< T > intersectTwoLevel( const std::vector< T > & A ,
                                    const std::vector< T > & B ,
                                    std::size_t L ,
                                    C less = C() );
template< class T >
void twoLevelHeaders( const DiskFile< T > & A , std::size_t L ,
                      DiskFile< T > & H );
template< class T , class C = std::less<> >
void intersectMergeExternal( const DiskFile< T > & A ,
                             const DiskFile< T > & B ,
                             DiskFile< T > & out , C less = C() );
template< class T , class C = std::less<> >
void intersectTwoLevelExternal( const DiskFile< T > & A ,
                                const DiskFile< T > & H , std::size_t L ,
                                const DiskFile< T > & B , DiskFile< T > & out ,
                                C less = C() );
```

These bounds count comparisons. On a modern processor, however,
the branches that the comparisons decide may cost more than the
comparisons, since those of a merge of two lists that interleave at random
are mispredicted half of the time. `VectorIntersection.h` therefore
engineers the two regimes. On lists of similar lengths (the longer at most
4 times the shorter, since 0.2.0; before, 32 times) it merges with no
branch: an item is written whatever happens, the count of the output
advances on equality, and each list
advances when its item is not larger, three additions in place of the
jumps of the merge (lines 4 to 8 of
[Algorithm 10.6](10-set.md#alg-10-6)).

<span id="lem-10-12"></span>**Lemma 10.12.** *The merge with no branch writes
in $\mathit{out}[ 0 , k )$ exactly the items common to $a$ and $b$, in
increasing order, after at most $n + m$ iterations.*

*Proof.* At each iteration $x = a[ i ]$ and $y = b[ j ]$. If $x < y$, only
$i$ advances and $k$ stays, so that the $x$ just written is overwritten by
the next write; if $y < x$, only $j$ advances, with the same effect; if
$x = y$, both advance and $k$ grows by 1, which keeps $x$ in the output.
These are the moves of the merge of [Algorithm 10.1](10-set.md#alg-10-1)
with only the flag $\mathit{both}$ set, and by
[Lemma 10.3](10-set.md#lem-10-3) the items kept are the common ones, in
increasing order. Each iteration advances $i$ or $j$, which gives the
bound. $\square$

On the integers of 32 bits with Highway the merge goes a block of $L \le 8$
items at a time on each side, $L$ the lanes of the vectors of the processor, in
at most $( n + m ) / L$ steps. The block of $A$ is compared with the $L$
rotations of the block of $B$, i.e., $L$ comparisons of vectors that find all
the equal pairs; the items found are compressed to the front of a vector, and
the block whose last item is not larger moves on (both, on a tie). On lists of
very different lengths each item of the shorter one is looked for in the longer
one from the place of the previous one. On any type this is done by galloping
and a binary search with no branch; on the integers of 32 bits with Highway,
through a window of 64 items that moves by strides of 1024 and then of 64
items, and the item is compared with the 64 of the window at once. An item at a
gap of $g$ places then costs $\lfloor g / 1024 \rfloor + \min( 16 , \lfloor g /
64 \rfloor ) + O( 1 )$ steps, which the processor predicts.

<span id="alg-10-6"></span>**Algorithm 10.6.** The intersection of
`VectorIntersection.h`, on any type: galloping for lists of very different
lengths, the merge with no branch otherwise.

--8<-- "generated/VectorIntersection-intersect.pseudo.md"

Both functions write the common items into `out`, returning their number, or
return them in a vector; the example compares them with the doubling.

```cpp
// declarations of <ADS/set/VectorIntersection.h>
template< class T >
std::size_t intersect( const T * a , std::size_t n , const T * b ,
                       std::size_t m ,
                       T * out );
template< class T >
std::vector< T > intersect( const std::vector< T > & A ,
                            const std::vector< T > & B );
```

```cpp
const std::vector< int > A = { 1 , 3 , 5 , 7 , 9 , 11 } , B = { 3 , 9 };
const auto C = ADS::intersectDoubling( A , B );  // { 3 , 9 }
const auto D = ADS::intersect( A , B );          // { 3 , 9 }
```

Comparing blocks all against all is the method of [Schlegel et al.
2011](Z-bibliography.md#ref-schlegel2011) and of [Lemire et al.
2016](Z-bibliography.md#ref-lemire2016), whose library switches to
galloping when the longer list is 50 times the shorter, where `intersect()`
switches at 4 times. The bounds stay those of
[Table 10.2](10-set.md#tab-10-2) (but the window of Highway, used on the
integers of 32 bits when $n > 4 m$, takes $O( m + n / 1024 )$ steps
in all, against the $O( m \log( n / m ) )$ of the galloping), and one can
only expect the time to fall by a constant factor (the comparison belongs to
the campaign of [Appendix B](B-benchmarks.md#app-B)).

## 10.7 Filters and the filter of Bloom {#sec-10-7}

We now turn to the filters, which trade exactness for space: a filter does
not store its keys, and can therefore take fewer bits than any exact set,
but no fewer than the following bound allows.

<span id="lem-10-13"></span>**Lemma 10.13.** *Let a filter of $s$ bits
map each set $S$ of $n$ keys of a universe $U$ to a state that answers yes
on all of $S$ and on at most $\varepsilon ( | U | - n )$ other keys. Then*

$$
s \ge n \log_2 \frac{1}{\varepsilon} - \frac{n^2 \log_2 e}{\varepsilon | U |} ,
\tag{10.4}
$$

*i.e., $n \log_2 ( 1 / \varepsilon )$ bits up to a term that vanishes when
$n \ll \varepsilon | U |$ ([Carter et al.
1978](Z-bibliography.md#ref-carter1978)).*

*Proof.* There are at most $2^s$ states, and a state answers yes on a set
of at most $M = n + \varepsilon ( | U | - n ) \le n + \varepsilon | U |$
keys, which contains at most $\binom{M}{n}$ sets of $n$ keys. Since each of
the $\binom{| U |}{n}$ sets of $n$ keys is contained in the yes set of its
own state,

$$
2^s \ge \binom{| U |}{n} \Big/ \binom{M}{n} = \prod_{i=0}^{n-1}
\frac{| U | - i}{M - i} \ge \Bigl( \frac{| U |}{M} \Bigr)^n ,
$$

where each factor is at least $| U | / M$ since $| U | \ge M$. Hence
$s \ge n \log_2 ( | U | / ( n + \varepsilon | U | ) ) = n \log_2
( 1 / \varepsilon ) - n \log_2 ( 1 + n / ( \varepsilon | U | ) )$, and
$\log_2 ( 1 + z ) \le z \log_2 e$ gives (10.4). $\square$

A filter whose rate $\varepsilon$ holds on the average over its random hash
functions is covered as well, up to $O( n )$ bits: for some fixed choice
of the hash functions the rate averaged over the sets is at most
$\varepsilon$, at least half of the sets then have a rate at most
$2 \varepsilon$ by the inequality of Markov, and the argument above
applied to them loses $n + 1$ bits.

Filters differ by how close they come to (10.4), by the
operations that they take, and by the lines of cache that a query reads;
[Table 10.3](10-set.md#tab-10-3) in [§10.10](10-set.md#sec-10-10) compares
them. Of these, the oldest is the filter of [Bloom
1970](Z-bibliography.md#ref-bloom1970): `BloomFilter` keeps $m$ bits, an
insertion sets the bits of $k$ places of the key, and a query answers yes
when the $k$ bits of its key are all set
([Algorithm 10.7](10-set.md#alg-10-7) and
[Figure 10.6](10-set.md#fig-10-6)).

![Figure 10.6. A `BloomFilter` of $m = 16$ bits: `insert(x)` sets the $k = 3$ bits $2 , 7 , 12$, i.e., $h_1 + i h_2 \bmod m$ with $h_1 = 2$ and $h_2 = 5$, and `maybe(y)`, whose places are $7 , 12 , 1$, answers false at the bit 1.](../figures/set-bloom.svg){#fig-10-6}

<span id="alg-10-7"></span>**Algorithm 10.7.** The insertion and the query
of the filter of Bloom ([Bloom 1970](Z-bibliography.md#ref-bloom1970);
[Kirsch and Mitzenmacher 2006](Z-bibliography.md#ref-kirsch2006)).

--8<-- "generated/BloomFilter-insert.pseudo.md"

--8<-- "generated/BloomFilter-maybe.pseudo.md"

<span id="lem-10-14"></span>**Lemma 10.14.** *Let a filter of $m$ bits set,
for each of $n$ keys, the bits of $k$ hash functions taken as independent
and uniform. A bit is still 0 with probability
$p = ( 1 - 1 / m )^{k n} \approx e^{-k n / m}$, and the false positive
rate is*

$$
\varepsilon = ( 1 - p )^k \approx \bigl( 1 - e^{-k n / m} \bigr)^k ,
\tag{10.5}
$$

*least for $k = ( m / n ) \ln 2$, where $\varepsilon = 2^{-k} \approx
0.6185^{m / n}$; the filter then takes $m = n \log_2( 1 / \varepsilon ) /
\ln 2 \approx 1.44 \, n \log_2( 1 / \varepsilon )$ bits, i.e., 1.44 times
(10.4).*

*Proof.* A bit stays 0 if none of the $k n$ independent uniform places
hits it, with probability $p = ( 1 - 1 / m )^{k n}$. A key out of $S$ is a
false positive when its $k$ bits are all set, each with probability
$1 - p$. This gives (10.5) up to the dependence of the bits, negligible
for large $m$ (`bloomFalsePositive()` computes the exact rate). We
take $p \approx e^{-k n / m}$, i.e., $k = - ( m / n ) \ln p$, as the
variable, and have $\ln \varepsilon = k \ln ( 1 - p ) = - ( m / n ) f( p )$
with $f( p ) = \ln p \, \ln ( 1 - p ) > 0$; hence $\varepsilon$ is least
where $f$ is largest. One has $f'( p ) = ( \varphi( 1 - p ) - \varphi( p ) )
/ ( p ( 1 - p ) )$ with $\varphi( x ) = x \ln x$. The function
$\psi( p ) = \varphi( p ) - \varphi( 1 - p )$ tends to 0 at $0^+$, is 0 at
$1 / 2$, and has the derivative $2 + \ln( p ( 1 - p ) )$, which is negative
and then positive on $( 0 , 1 / 2 )$; hence $\psi < 0$ there, $f$
increases on $( 0 , 1 / 2 )$, and by the symmetry
$f( p ) = f( 1 - p )$ it is largest at $p = 1 / 2$, i.e., when half of the
bits are set. Then $\varepsilon = 2^{-k}$ with $k = ( m / n ) \ln 2$, and
solving $\log_2 ( 1 / \varepsilon ) = ( m / n ) \ln 2$ for $m$ gives the
space. $\square$

For $\varepsilon = 0.01$ the filter takes about 9.6 bits per key (cf.
the 6.6 of (10.4)), and
`forItems( n , p )` builds the filter of the lemma for $n$ keys and the
rate $p$, with $m = \lceil - n \ln p / ( \ln 2 )^2 \rceil$ and $k$ the
nearest integer to $( m / n ) \ln 2$. Here the $k$ places of a key are
$h_1 + i h_2 \bmod m$, $i = 0 , \ldots , k - 1$, of two hashes only, both
derived from the hash of the key by `splitmix64()`. In fact, [Kirsch and
Mitzenmacher 2006](Z-bibliography.md#ref-kirsch2006) show that this leaves
(10.5) unchanged asymptotically. Also, both $h_1$ and $h_2$ are first
reduced modulo $m$, so that each place follows from the previous one by an
addition and a conditional subtraction, with no remainder, and the step
$h_2$ is made odd before its reduction. When $m$ is a power of 2 the step
thus stays odd, hence not 0, and the first $m$ places are distinct, since an
odd $h_2$ is invertible modulo a power of 2 and $i h_2 \equiv j h_2
\pmod{m}$ then gives $i \equiv j$. For other $m$ the reduction may give 0
(when $m$ divides the odd step), and the step is then 1 instead. The $k$
places are thus never all the same for $m \ge 2$, but they may repeat
when $h_2$ and $m$ have a common factor.

We declare the class as follows; `falsePositiveRate()` gives (10.5) at the
current number of keys, and `bits()` and `hashes()` give $m$ and $k$. Its
example also uses the cuckoo filter of [§10.9](10-set.md#sec-10-9).

```cpp
// declarations of <ADS/set/BloomFilter.h>
template< class T , class H = std::hash< T > >
class BloomFilter
{
 public:
 BloomFilter( std::size_t m , int k , H h = H() );
 static BloomFilter forItems( std::size_t n , double p );
 void insert( const T & x );
 bool maybe( const T & x ) const;
 double falsePositiveRate( void ) const;
 std::size_t bits( void ) const;
 int hashes( void ) const;
 };
```

```cpp
auto F = ADS::BloomFilter< std::string >::forItems( 1000 , 0.01 );
F.insert( "apple" );
const bool yes = F.maybe( "apple" );  // true, always
const int k = F.hashes();             // 7
ADS::CuckooFilter< std::uint64_t > G( 1000 );
const bool in = G.insert( 42 ) && G.maybe( 42 );  // true
G.remove( 42 );
```

In `BloomVariants.h`, each variant changes one assumption at a time.
`PartitionedBloomFilter` gives each of its $r$ hashes a part of $w = m / r$
bits, and hence the $r$ bits of a key are distinct: a bit of a part is 0 with
probability $( 1 - r / m )^n \approx e^{-r n / m}$, and (10.5) holds with a
slightly smaller variance ([Grandi 2018](Z-bibliography.md#ref-grandi2018)).
`SpectralBloomFilter`, the filter of [Cohen and Matias
2003](Z-bibliography.md#ref-cohen2003), keeps $m$ counters instead of bits,
adds the multiplicity of a key to its $r$ counters, and estimates the
multiplicity by the least of them. Each counter of $x$ has received all the
occurrences of $x$; hence the estimate is never below the multiplicity, and it
is above it only if each counter of $x$ is shared with another key, i.e., with
the probability (10.5). A removal subtracts the multiplicity, and a counter
that reaches its largest value sticks there (`stuck()` counts them), so that a
removal never makes a false negative (the counting filter of [Fan et al.
2000](Z-bibliography.md#ref-fan2000)).

--8<-- "generated/BloomVariants-PartitionedBloomFilter-insert.pseudo.md"

--8<-- "generated/BloomVariants-SpectralBloomFilter-insert.pseudo.md"

--8<-- "generated/BloomVariants-SpectralBloomFilter-count.pseudo.md"

--8<-- "generated/BloomVariants-SpectralBloomFilter-remove.pseudo.md"

<span id="lem-10-15"></span>**Lemma 10.15.** *Let each removal of a
`SpectralBloomFilter` remove occurrences that were inserted, and let
$\mathit{top}$ be the largest value of a counter. Then `count( x )` is at
least $\min( \mathit{top} , \mu( x ) )$, $\mu( x )$ the multiplicity of $x$,
and in particular the filter has no false negative.*

*Proof.* We show that each counter $C[ j ]$ is $\mathit{top}$ or at least
the sum $\sigma_j$ of the multiplicities of the keys that have $j$ among
their places (counted once per such place). An insertion of $f$
occurrences of $x$ adds $f$ to $\sigma_j$ and to $C[ j ]$ for each place
$j$ of $x$, or sets $C[ j ]$ to $\mathit{top}$ if the sum would exceed it.
A removal subtracts $f$ from $\sigma_j$ and from each $C[ j ] \ne
\mathit{top}$, and leaves a counter at $\mathit{top}$ as it is. Both keep
the claim, which holds at the start, when all is 0. Since
$\sigma_j \ge \mu( x )$ for every place $j$ of $x$, the least counter of
$x$ is at least $\min( \mathit{top} , \mu( x ) )$, which is positive for
$x$ in the multiset. $\square$

Its other functions are the analysis and two applications:
`bloomFalsePositive()` computes (10.5) exactly, `bloomBestHashes()` the
number of hashes that minimizes it (the better of the two integers around
$( m / n ) \ln 2$), `bloomLowerBound()` the bound (10.4), and `bloomBits()`
the bits of the optimal filter. The compressed filter of [Mitzenmacher
2002](Z-bibliography.md#ref-mitzenmacher2002) is sent through a channel
compressed by an arithmetic coder, in $m \, H( p )$ bits, $H$ the binary
entropy; `compressedBloom()` shows that, for a given number of bits sent, a
larger filter with fewer hashes, whose bits are sparser, gives fewer false
positives than the filter of the optimal $k$.

--8<-- "generated/BloomVariants-bloomBestHashes.pseudo.md"

--8<-- "generated/BloomVariants-compressedBloom.pseudo.md"

Finally, `bloomIntersection()` intersects two sets held by two machines
([Broder and Mitzenmacher 2004](Z-bibliography.md#ref-broder2004)): the
first one sends the filter of $A$, the second one sends back the keys $Q$
of $B$ that the filter accepts, with $A \cap B \subseteq Q$, and the first
one computes $A \cap Q$. About $| A \cap B | + 0.6185^{m_A / | A |} | B |$
keys travel back, instead of the whole of $A$.

--8<-- "generated/BloomVariants-bloomIntersection.pseudo.md"

We declare them as follows; `counters()` and `hashes()` give $m$ and $r$, and
`ones()` the bits set of a partitioned filter.

```cpp
// declarations of <ADS/set/BloomVariants.h>
template< class T , class C = std::uint32_t , class H = std::hash< T > >
class SpectralBloomFilter
{
 public:
 SpectralBloomFilter( std::size_t m , int r , H h = H() );
 void insert( const T & x , C f = 1 );
 void remove( const T & x , C f = 1 );
 C count( const T & x ) const;
 bool maybe( const T & x ) const;
 std::size_t stuck( void ) const;
 std::size_t counters( void ) const;
 int hashes( void ) const;
 };
template< class T , class H = std::hash< T > >
class PartitionedBloomFilter
{
 public:
 PartitionedBloomFilter( std::size_t m , int r , H h = H() );
 void insert( const T & x );
 bool maybe( const T & x ) const;
 std::size_t ones( void ) const;
 std::size_t bits( void ) const;
 };
double bloomFalsePositive( double m , double n , int r );
int bloomBestHashes( double m , double n );
double bloomLowerBound( double n , double epsilon );
double bloomBits( double n , double epsilon );
std::pair< double , double > compressedBloom( double bitsPerKey , int r );
template< class T , class H = std::hash< T > >
std::pair< std::vector< T > , std::vector< T > >
bloomIntersection( const std::vector< T > & A , const std::vector< T > & B ,
                   std::size_t mA );
```

## 10.8 The blocked filter of Bloom {#sec-10-8}

The $k$ bits of a key of `BloomFilter` are in $k$ lines of cache anywhere,
and a query of a key of $S$ therefore misses the cache $k$ times. The
blocked filter of [Putze et al. 2009](Z-bibliography.md#ref-putze2009)
puts them in one block of 256 bits, one line of cache. Thus
`BlockedBloomFilter` cuts its bits into blocks of 8 words of 32 bits, and a
key sets 8 bits of one block, one in each word
([Figure 10.7](10-set.md#fig-10-7)). The block
is $\lfloor h_1 B / 2^{32} \rfloor$ for $B$ blocks (a product instead of a
remainder, as in [Lemire 2019](Z-bibliography.md#ref-lemire2019)), and the
bit of the word $i$ is the top 5 bits of $h_0 s_i \bmod 2^{32}$ for 8 odd
constants $s_i$, where $h_1$ and $h_0$ are the high and the low halves of
the hash of the key.

![Figure 10.7. A block of a `BlockedBloomFilter`, 8 words of 32 bits, and the 8 bits (in color) that a key sets, one per word.](../figures/set-blocked.svg){#fig-10-7}

--8<-- "generated/BlockedBloomFilter-insertHash.pseudo.md"

--8<-- "generated/BlockedBloomFilter-maybeHash.pseudo.md"

With Highway, the 8 bits are made by one product, one shift and one
variable shift of the vectors of 8 words, and a query tests them by an
and-not and one test of the vectors; on any machine, by 8 products of 32
bits, with the same result
(the mask $M$ of line 2 of the algorithm above has in its word $i$ the
single bit $\lfloor ( h_0 s_i \bmod 2^{32} ) / 2^{27} \rfloor$).

In fact, putting the bits of a key in one block costs some false positives. The
blocks get a Poisson number of keys of mean $\lambda = 256 n / m$, and a block
of $j$ keys, which sets one bit of each of its 8 words per key, answers yes
with probability $( 1 - ( 1 - 1 / 32 )^j )^8$; hence

$$
\varepsilon = \sum_{j \ge 0} e^{-\lambda} \frac{\lambda^j}{j!}
\Bigl( 1 - \Bigl( 1 - \frac{1}{32} \Bigr)^j \Bigr)^8 , \tag{10.6}
$$

which `falsePositiveRate()` computes by the terms of the Poisson law
summed from its mode both ways, until they fall below $10^{-18}$ times the
largest:

--8<-- "generated/BlockedBloomFilter-falsePositiveRate.pseudo.md"

Crowded blocks answer yes more
often than the sparse ones save, and (10.6) is above (10.5) with the same
bits: 1.26 per cent against 0.82 (with 7 hashes) at 10 bits per key, and
0.31 against 0.15 per cent at 13.5 bits, the price of one miss of the cache
per query. Splitting the 8 bits into 8 words is that of the filters of
Impala and of the format Parquet ([Apache Parquet
2019](Z-bibliography.md#ref-parquet2019)); the number of blocks is any up
to $2^{32}$ (the block of a hash comes from its high 32 bits), not a power
of 2, so that the bits per key are those asked. The filter
also takes the union with a filter of the same number of blocks, by an or
of the blocks (`unite()`), and serves as the spare of the prefix filter of
[§10.9](10-set.md#sec-10-9).

<span id="lem-10-16"></span>**Lemma 10.16.** *(i) Until `clear()`, a
`BlockedBloomFilter` answers yes for each hash given to its `insertHash()`
or to that of a filter united into it; hence it has no false negative.
(ii) `insertHash()` and `maybeHash()` read or write one block of 32 bytes,
which lies in one line of cache of 64 bytes, in $O( 1 )$ time, and
`unite()` costs $O( B )$ time. (iii) Let the hashes of the $n$ keys and of
a key $y$ out of $S$ be independent and uniform, and let the bit that a
hash sets in a word be uniform among the 32 and independent of the other
words. Then $y$ is a false positive with probability
$\sum_j \Pr[ J = j ] \, ( 1 - ( 31 / 32 )^j )^8$, where $J$, the number of
the keys in the block of $y$, is binomial of $n$ trials of probability
$1 / B \pm 2^{-32}$; for $B$ large, its law tends to the Poisson law of
mean $\lambda = n / B = 256 n / m$ of (10.6).*

*Proof.* (i) `insertHash()` sets the 8 bits of the mask of $h$ in the block
of $h$ (line 3 of `insertHash()`). The bits of a block are set only by
`insertHash()` and by the or of `unite()`, whose two filters have the same
$B$ and hence give a hash the same block, and they are cleared only by
`clear()`; `maybeHash()` computes the same block and mask from $h$, and
answers yes when no bit of the mask is 0 in the block (line 3 of
`maybeHash()`). (ii) A block is a structure of 8 words of 32 bits aligned
to 32 bytes, and 32 bytes aligned to 32 never cross a multiple of 64; the
block is found by one product ([Lemire
2019](Z-bibliography.md#ref-lemire2019)), and the mask by 8 products (or by
one product of vectors). (iii) The block of $y$ is
$\lfloor h_1 B / 2^{32} \rfloor$ for a uniform $h_1$ of 32 bits, and hence
each key falls into it with probability within $2^{-32}$ of $1 / B$,
independently of the others. Given $J = j$, each of the 8 words of the
block has a bit set by each of the $j$ keys, and the bit of $y$ in it is
already set with probability $1 - ( 31 / 32 )^j$, independently over the
words. Summing over $j$ gives the claim, and the binomial law tends to the
Poisson one when $B$ grows with $n / B$ fixed. $\square$

Its constructor takes the number $n$ of the keys and the bits per key (10 by
default); `insertHash()` and `maybeHash()` take a hash already computed,
`blocks()` gives $B$, and `clear()` empties the filter.

```cpp
// declarations of <ADS/set/BlockedBloomFilter.h>
template< class T , class H = DefaultHash< T > >
class BlockedBloomFilter
{
 public:
 explicit BlockedBloomFilter( std::size_t n , double bitsPerItem = 10 ,
                              H h = detail::fixedHash< H >() );
 void insert( const T & x );
 bool maybe( const T & x ) const;
 void insertHash( std::uint64_t h );
 bool maybeHash( std::uint64_t h ) const;
 void unite( const BlockedBloomFilter & o );
 void clear( void );
 std::size_t size( void ) const;
 bool empty( void ) const;
 std::size_t bits( void ) const;
 std::size_t blocks( void ) const;
 double falsePositiveRate( void ) const;
 };
```

## 10.9 Filters of fingerprints {#sec-10-9}

A filter of fingerprints keeps, for each key, a *fingerprint* of $f$ bits
of its hash, and a key out of $S$ is a false positive when its fingerprint
equals one of those that it is compared with. Two of them take insertions
one at a time, and the two quotient filters at the end of the section also
take removals and, the first, counts.

**The cuckoo filter.** `CuckooFilter` is the filter of [Fan et al.
2014](Z-bibliography.md#ref-fan2014): a cuckoo table (cf. [Pagh and Rodler
2004](Z-bibliography.md#ref-pagh2004) and Chapter 7)
of $2^\ell$ buckets of 4 places, which keeps of each key only a
fingerprint of $f = 8$ or 16 bits, never 0, so that 0 marks a free place.
A key with the hash $h$ has the fingerprint $t$, the high $f$ bits of
$h a \bmod 2^{64}$ for an odd constant $a$ (which depend on each bit of
$h$), and the two buckets

$$
b_1 = h_1( h ) \bmod 2^\ell , \qquad
b_2 = b_1 \oplus g( t ) \bmod 2^\ell , \tag{10.7}
$$

where $h_1( h )$ is the high half of $h$ and $g( t )$ the high half of a
product of $t$ by an odd constant (the *partial-key cuckoo hashing*). The
other bucket of a fingerprint is thus known from the fingerprint and
either bucket, $b_1 = b_2 \oplus g( t )$, and a fingerprint can be moved
with no key at hand. An insertion puts $t$ in a free place of $b_1$ or of
$b_2$; if both are full, it evicts the fingerprint of a random place of one
of them and moves it to its other bucket, and so on, at most 500 times
([Figure 10.8](10-set.md#fig-10-8)). If the last fingerprint evicted finds
no place, it is kept in a stash of one entry, the *victim*, that the
queries read too ([Kirsch et al. 2009](Z-bibliography.md#ref-kirsch2009)),
and the next insertion fails: a filter keeps no key and cannot be rehashed,
so an insertion into a full filter returns false and changes nothing.

![Figure 10.8. A `CuckooFilter` of 8 buckets of 4 places: the fingerprint $t$ has the buckets 1 and 6, both full, and takes the place of $u$ in the bucket 1, which moves to its other bucket 3.](../figures/set-cuckoo.svg){#fig-10-8}

--8<-- "generated/CuckooFilter-insertHash.pseudo.md"

Together, the 4 fingerprints of a bucket are one word (32 bits for $f = 8$, 64
for $f = 16$). A query compares $t$ with the 8 fingerprints of its two buckets
by broadword operations: with $u = w \oplus t \cdot \mathbf{1}$, $\mathbf{1}$
the word with the bit 0 of each lane set, a lane of $u$ is 0 where the
fingerprint equals $t$, and the test of a zero lane is that of `hasZeroByte()`
(cf. [Lemma 18.6](18-combinatorial.md#lem-18-6)). A borrow may mark a lane
above a zero one, but never a word with no zero lane; the test is therefore
exact. The victim $v$ is read only when there is one, a branch taken only once
the filter is full.

--8<-- "generated/CuckooFilter-maybeHash.pseudo.md"

An insertion and a removal also need the place of the fingerprint, and use
the exact form $\lnot( ( ( u \,\&\, \mu ) + \mu ) \mid u \mid \mu )$, with
$\mu$ the word whose lanes have all the bits but the top one set. At the
load $\alpha$ (the fraction of the places taken) a query of a key out of
$S$ compares $t$ with $8 \alpha$ fingerprints on the average, each equal to
$t$ with probability $1 / ( 2^f - 1 )$; hence, since $1 - ( 1 - p )^X$
is concave in the number $X$ of the fingerprints compared, whose mean is $8
\alpha$ (the inequality of Jensen),

$$
\varepsilon \le 1 - \Bigl( 1 - \frac{1}{2^f - 1} \Bigr)^{8 \alpha} \le
\frac{8 \alpha}{2^f - 1} , \tag{10.8}
$$

at most 3.1 per cent for $f = 8$ and 0.012 per cent for $f = 16$, in
$f / \alpha$ bits per key. With 2 choices and buckets of $d$ places each
key finds a place with high probability up to the load
$1 / ( 1 + \delta )$ for any $\delta > ( 2 / e )^{d-1}$ ([Dietzfelbinger
and Weidling 2007](Z-bibliography.md#ref-dietzfelbinger2007)), i.e., 0.71
for $d = 4$; the bound is far from tight, and the insertions by 500
evictions reach about 0.95 in practice ([Fan et al.
2014](Z-bibliography.md#ref-fan2014)), from 0.97 at $2^{10}$ buckets to
0.95 at $2^{22}$ in the tests of the library. The constructor for $n$ keys
takes the fewest buckets, a power of 2, that hold them at the load 0.94. A
removal clears one place holding $t$ in $b_1$ or $b_2$, and then, if there
is a victim, puts it back from its bucket by the evictions of an insertion,
since a place is now free (at most 500 evictions again, after which the
last fingerprint evicted is the new victim). If neither bucket holds $t$
but the victim is $t$ with one of the two buckets, the removal clears the
victim instead. (The members
`insertHash()` and `removeHash()` take a hash already computed, as
`maybeHash()` does, and `capacity()`, `load()` and `bits()` give the
places, $\alpha$ and the space.) The removal must concern a
key that was inserted, which no contract can check, since the removal of
another key may clear the fingerprint of a key of $S$, a false negative.

--8<-- "generated/CuckooFilter-removeHash.pseudo.md"

<span id="lem-10-17"></span>**Lemma 10.17.** *Let each removal of a
`CuckooFilter` concern a key whose insertion returned true and that is
still in the filter. (i) An insertion that returns false changes nothing,
and `maybe( x )` is true for each key $x$ still in the filter; hence the
filter has no false negative. (ii) A query reads the two words of its
buckets (and the victim, if there is one) in $O( 1 )$ time, and an
insertion or a removal makes at most 500 evictions. (iii) Let the
fingerprint and the buckets of a key out of $S$ be independent of the
content of the table, with the fingerprint distributed as those of the
keys of $S$. The key is then a false positive with probability at most
$( 8 \alpha + [ v \ne \textbf{nil} ] ) \, q$, $q$ the probability that
two such fingerprints are equal; if the high $f$ bits of the product of a
hash by $a$ are uniform, $q = ( 2^f + 2 ) / 4^f$, since the value 0 is
replaced by 1.*

*Proof.* We show that the multiset of the pairs
$( t , \{ b , b \oplus g( t ) \} )$ of the fingerprints stored, in a place
of the bucket $b$ or as the victim $( b , t )$, is that of the pairs
$( t , \{ b_1 , b_2 \} )$ of the keys still in the filter. Since
$b \mapsto b \oplus g( t ) \bmod 2^\ell$ is an involution, the pair of a
fingerprint is the same from either of its buckets. An insertion that
returns false stops at line 2 of `insertHash()`, before any write. One that
returns true puts $t$ in $b_1$ or $b_2$, or swaps it into a place of $b$
and moves the fingerprint evicted to its other bucket (lines 7 and 8),
which changes its bucket but not its pair, possibly ending with the
victim; hence it adds the pair of the new key. A removal clears a place of
$b_1$ or $b_2$ that holds $t$, whose pair is therefore $\{ b_1 , b_2 \}$,
that of the key removed, and then places the victim again as an insertion
does (or it clears a victim $( b_1 , t )$ or $( b_2 , t )$). Either way it
removes one copy of the pair of the key, which by the hypothesis is
there. Thus a key $x$ still in the filter has its fingerprint in $b_1$, in
$b_2$ or as the victim, where `maybeHash()` looks (line 3), and the test of
a zero lane is exact (cf. [Lemma 18.6](18-combinatorial.md#lem-18-6)),
which gives (i). (ii) follows from the two words read and from the bound
of 500 on the loop of the evictions, which also bounds the placement of the
victim in a removal. (iii) Each of $b_1$ and $b_2$ is uniform, and holds
$4 \alpha$ fingerprints on the average; the query compares $t$ with at
most $8 \alpha$ of them on the average, and with the victim, and the union
bound gives the first claim. Two fingerprints agree with probability
$\sum_v \Pr[ t = v ]^2 = ( 2^f - 2 ) / 4^f + ( 2 / 2^f )^2$, since the
value 1 has the probability $2 / 2^f$ and each other nonzero value
$1 / 2^f$. $\square$

Hence (10.8), which takes the fingerprints uniform on the $2^f - 1$ values
other than 0, is slightly optimistic: $q$ is $1 / 254.0$ instead of
$1 / 255$ for $f = 8$, a difference of about 0.4 per cent of the bound.

Its parameter `F` is `std::uint8_t` or `std::uint16_t`, i.e., $f = 8$ or 16.

```cpp
// declarations of <ADS/set/CuckooFilter.h>
template< class T , class F = std::uint8_t , class H = DefaultHash< T > >
class CuckooFilter
{
 public:
 explicit CuckooFilter( std::size_t n , H h = H() );
 bool insert( const T & x );
 bool remove( const T & x );
 bool maybe( const T & x ) const;
 bool insertHash( std::uint64_t h );
 bool removeHash( std::uint64_t h );
 bool maybeHash( std::uint64_t h ) const;
 void clear( void );
 std::size_t size( void ) const;
 bool empty( void ) const;
 std::size_t capacity( void ) const;
 double load( void ) const;
 std::size_t bits( void ) const;
 };
```

**The prefix filter.** `PrefixFilter` is the incremental filter of [Even et al.
2022](Z-bibliography.md#ref-even2022), for at most $n$ keys, $n$ fixed when it
is built. We remark at once that it is deprecated since 0.2.0 in favour of
`CuckooFilter`, and that it will be removed in the next minor release. The
cuckoo filter above takes its place, and it also
takes removals. With fingerprints of 8 bits it is faster on the benchmark of
the filters, both to build and to query, in fewer bits per key but at a higher
rate of false positives than the one below; with fingerprints of 16 bits,
`CuckooFilter< T , std::uint16_t >`, its rate is the lower one. Until the
removal, the class is `ADS::detail::PrefixFilter` and `ADS::PrefixFilter` an
alias of it marked `[[deprecated]]`, hence a program that names it compiles
with a warning that points to `CuckooFilter`; we describe the filter as it is.
Its first level is a table of $m$ *bins*, each a pocket dictionary of [Bercea
and Even 2020](Z-bibliography.md#ref-bercea2020) of 32 bytes (half a line of
cache) holding at most $k = 25$ fingerprints; its second level, the *spare*, is
a blocked filter of Bloom ([§10.8](10-set.md#sec-10-8)) that takes the
fingerprints for which the bins have no room. A key with the hash $h$ goes to
the bin $b = \lfloor h_1 m / 2^{32} \rfloor$, and has the mini-fingerprint $x =
\lfloor h_0 s / 2^{32} \rfloor$ in $[ 0 , s )$, $s = 25 \cdot 2^8$, cut into a
quotient $q = \lfloor x / 2^8 \rfloor < 25$ and a remainder $r = x \bmod 2^8$.
A bin has a header of 50 bits, 6 more bits and a body of 25 bytes. Its header
writes in unary the number $c_q$ of the remainders of each quotient, $1^{c_0} 0
\, 1^{c_1} 0 \cdots 1^{c_{24}} 0$ from the low bit. Also, the 6 bits hold the
quotient of the largest fingerprint of the bin once it has overflowed, and the
body holds the remainders in the order of their quotients, those of one
quotient (its *run*) in increasing order ([Figure 10.9](10-set.md#fig-10-9)).

![Figure 10.9. A bin of a `PrefixFilter`, with 4 quotients instead of 25 for brevity: the header writes the counts 2, 0, 3, 1 of the runs in unary from the low bit, and the body holds the remainders; the run of the quotient 2 (in color) is the slots $\lbrack z_1 + 1 - 2 , z_2 - 2 )$, $z_q$ the place of the zero of rank $q$ of the header.](../figures/set-prefix.svg){#fig-10-9}

The run of $q$ is the slots $[ z_{q-1} + 1 - q , z_q - q )$ of the body,
where $z_q$ is the place of the zero of rank $q$ of the header (and
$z_{-1} = -1$). With a zero put below the header, i.e., in $u = 2 H$ for
the header $H$, the zero of rank $q$ is at $z_{q-1} + 1$; we find it by
the broadword select of `selectInWord()`
([§22.2](22-succinct.md#sec-22-2)) on the complement of $u$, with no loop
over its bits, and the end of the run by the trailing zeros of that
complement past it, i.e., the $c_q$ ones that follow. A query compares the
32 bytes of the bin with $r$ at once (by the vectors of Highway, a byte at
a time without it) and stops if no byte of the body is equal, as happens
for about 91 per cent of the keys out of $S$. If a single byte $i$ is
equal, as for most of the others, the query needs no select, since the slot
$i$ is in the run of $q$ if and only if the bit $i + q$ of $H$ is 1 and $H$
has $i$ ones below it ([Lemma 10.18](10-set.md#lem-10-18)). If more bytes
are equal, it checks whether one of them is in the slots of the run.

--8<-- "generated/PrefixFilter-maybeHash.pseudo.md"

Bins keep the *prefix* of their fingerprints. Each bin holds the
smallest, in the order of $x = 2^8 q + r$, of the fingerprints that came to
it, at most 25. An insertion into a full bin with $x$ not below the
maximum $x_{\max}$ of the bin sends $( b , x )$ to the spare, and one with
$x < x_{\max}$ evicts $x_{\max}$ to the spare and takes its place; either
way the bin is marked as overflowed. Each fingerprint in the spare is then
at least the maximum of its bin, and a query looks in the spare only if its
bin has overflowed and $x > x_{\max}$. Hence a query of a key of $S$ is
always answered yes ([Lemma 10.18](10-set.md#lem-10-18)), and a query
typically reads one line of cache, against the two of the cuckoo filter.

--8<-- "generated/PrefixFilter-insertHash.pseudo.md"

<span id="lem-10-18"></span>**Lemma 10.18.** *(i) A slot $i$ of a bin
is in the run of $q$ if and only if the bit $i + q$ of its header $H$ is 1
and $H$ has $i$ ones below it. (ii) The run of $q$ is the slots $[ z - q ,
z + c - q )$, with $z$ the zero of rank $q$ of $u = 2 H$ and $c$ the ones
of $u$ that follow it. (iii) At any time, each fingerprint of a bin $b$
sent to the spare is at least the largest fingerprint $x_{\max}$ that $b$
holds; hence the prefix filter has no false negative.*

*Proof.* (i) The body holds the remainders in the order of their quotients,
and the header writes the run of each quotient as its ones, from the low
bit, each run closed by a zero. Hence the remainder of the slot $i$ is
written by the one of rank $i$ of the header, and its quotient is the
number of the zeros below that one. If this one is at the place $p$, these
zeros are $p - i$, and the slot $i$ is in the run of $q$ if and only if $p
= i + q$. A slot past the last remainder of the bin has no one of its
rank, and it fails the test whatever byte it holds. (ii) In $u = 2 H$ the
zero of rank $q$ precedes the run of $q$ (it is the zero put below for $q
= 0$), at the place $z = z_{q-1} + 1$, and the ones of the run follow it up
to the zero of rank $q + 1$, at $z_q + 1 = z + c + 1$; the run is
therefore the slots $[ z_{q-1} + 1 - q , z_q - q ) = [ z - q , z + c - q
)$. (iii) A bin sends a fingerprint to the spare only when it is full,
either the new $x \ge x_{\max}$ or its old maximum $x_{\max} > x$, which it
replaces by $x$; in both cases the fingerprint sent is at least the new
maximum of the bin. Later insertions into $b$ never raise its maximum
(a full bin only replaces its maximum by a smaller fingerprint), and the
claim holds by induction. Let now $x$ be the fingerprint of a key of $S$
in the bin $b$. If $b$ holds $x$, the query finds it in its run, by (i)
and (ii). Otherwise
$x$ went to the spare, $b$ has overflowed, and $x \ge x_{\max}$ by the
claim, with $x \ne x_{\max}$ since $b$ does not hold $x$; hence the query
queries the spare, a blocked filter of Bloom, which has no false negative.
$\square$

<span id="lem-10-19"></span>**Lemma 10.19.** *Let $n$ keys fall into
$m = n / ( \alpha k )$ bins, so that the load $B$ of a bin is binomial of
mean $\alpha k$. The fingerprints sent to the spare are, on the average,*

$$
\mathrm{E}[ X ] = n - m \, \mathrm{E}[ \min( B , k ) ] , \qquad
\mathrm{E}[ X ] \le \frac{n}{\sqrt{2 \pi k}} \ \text{for } \alpha = 1 ,
\tag{10.9}
$$

*i.e., at most 8.0 per cent of the keys at $\alpha = 1$, and the false
positive rate is at most $\alpha k / s + \varepsilon' / \sqrt{2 \pi k}$,
$\varepsilon'$ that of the spare.*

*Proof.* A bin keeps $\min( B , k )$ of its $B$ fingerprints, which gives
the first identity. For $m = n / k$ the excess equals
$n ( 1 - 1 / m ) \Pr[ B = k ]$, and the bound of Stirling on the binomial
at its mean gives $\Pr[ B = k ] \le 1 / \sqrt{2 \pi k}$ ([Even et al.
2022](Z-bibliography.md#ref-even2022), Theorem 5). A key out of $S$ is a
false positive if its fingerprint is among those of its bin, at most
$\alpha k$ on the average and each equal with probability $1 / s$. It is
also one if the spare answers yes to it, which is queried only when the bin
has overflowed, and the union bound gives the second claim (Theorem 2 of
the same paper).
$\square$

Here we take $\alpha = 0.95$, where $\mathrm{E}[ X ]$ is 5.9 per cent of the
keys, and build the spare for $1.1 \, \mathrm{E}[ X ]$ fingerprints at 12 bits
each, as in the paper; when the spare holds $\mathrm{E}[ X ]$ fingerprints,
i.e., 13.2 bits each, (10.6) gives $\varepsilon' \approx 0.34$ per cent. A
blocked filter never fails: a spare that gets more fingerprints only answers
yes more often, and each insertion succeeds until $n$ keys are in. When the
filter is full, the false positive rate is 0.39 per cent (0.37 from the
fingerprints and 0.02 from the spare), about the $1 / 256$ of a filter of
fingerprints of 8 bits. The bins take $256 / ( \alpha k ) = 10.78$ bits per key
and the spare about 0.77, i.e., 11.55 in all. These quantities are reported by
the class: its `capacity()` is $n$, `bins()` is $m$, `load()` the fraction of
the $25 m$ places taken, `spareSize()` the fingerprints sent to the spare,
`expectedSpareSize()` the $\mathrm{E}[ X ]$ of (10.9), `bits()` the space and
`falsePositiveRate()` the expected rate at the current load, the sum over the
loads of a bin that [Lemma 10.19](10-set.md#lem-10-19) bounds.

Its declarations are the following.

```cpp
// declarations of <ADS/set/PrefixFilter.h>
template< class T , class H = DefaultHash< T > >
class PrefixFilter
{
 public:
 explicit PrefixFilter( std::size_t n , H h = H() );
 bool insert( const T & x );
 bool maybe( const T & x ) const;
 bool insertHash( std::uint64_t h );
 bool maybeHash( std::uint64_t h ) const;
 void clear( void );
 std::size_t size( void ) const;
 bool empty( void ) const;
 std::size_t capacity( void ) const;
 double load( void ) const;
 std::size_t bits( void ) const;
 std::size_t bins( void ) const;
 std::size_t spareSize( void ) const;
 double expectedSpareSize( void ) const;
 double falsePositiveRate( void ) const;
 };
template< class T , class H = DefaultHash< T > >
using PrefixFilter [[deprecated( "PrefixFilter will be removed in the next "
                                 "minor release: use CuckooFilter" )]] =
  detail::PrefixFilter< T , H >;
```

**The counting quotient filter.** `CountingQuotientFilter` (since 0.2.0) is the
filter of [Pandey et al. 2017](Z-bibliography.md#ref-pandey2017b), which counts
the copies of each key of a multiset $S$ and takes insertions and removals of
any number of them. It is built on `QuotientTable`, the table of the
rank-and-select quotient filter of the same paper, which the range filter of
[§10.11](10-set.md#sec-10-11) uses as well. This table is an engineering of the
quotient filter of [Bender et al. 2012](Z-bibliography.md#ref-bender2012),
whose quotients by the place go back to [Cleary
1984](Z-bibliography.md#ref-cleary1984b). A key has the fingerprint $y$ of $p =
\ell + r$ bits, the high $p$ bits of its hash, which we split into the quotient
$q = \lfloor y / 2^r \rfloor < m = 2^\ell$ and the remainder $y \bmod 2^r$. The
table has $m$ slots and, past them, the spare slots of $\lceil 10 \sqrt m / 64
\rceil$ blocks (which take the overflow of the last quotients). The remainders
of one quotient, its *run*, are in consecutive slots, and the runs follow the
order of their quotients. In particular, the run of $q$ starts at the slot $q$,
or just after the runs before it if these reach that slot, as in the hashing of
Robin Hood of [Celis et al. 1985](Z-bibliography.md#ref-celis1985) (cf. the
linear probing of [§7.5](07-dictionary.md#sec-7-5)).
A count, and the number of keys of the filter, saturate at $2^{64} - 1$
instead of wrapping (since 0.2.0), so that a key inserted $2^{63}$ times twice
is still there.
We remark at once that, on the benchmark of the filters of `bench/hashing.cpp`,
which times it against cqf, the implementation of its authors, at the same
slots and remainders, this filter has not been faster than cqf in the
measurements made so far; the comparison will be repeated by the campaign of
[Appendix B](B-benchmarks.md#app-B), and until then we give no number.

Two bits per slot describe the runs: $\mathrm{occ}( q )$ is set when the
quotient $q$ has a run, and $\mathrm{end}( i )$ when the slot $i$ is the last
of a run. Hence the run of the quotient of rank $j$ among those with the bit
occ set ends at the slot of the end bit of rank $j$. In the table, the slots
are cut into blocks of 64. A block also keeps a byte, its *offset* $o_b$, i.e.,
the number of its slots, from the first, that the runs of the quotients of the
blocks before it take (saturated at 255, and then computed again from the
blocks before). Thus, the end of the run of $q$ is found by one rank on the
word occ of its block and one select on the words end from the slot $64 b +
o_b$, which usually stays in the block. A block is made of the offset, the two
words and the 64 slots, in $17 + 64 s$ bytes for slots of $s$ bytes, i.e., $8
s + 2.125$ bits per slot (the layout of the paper).

--8<-- "generated/CountingQuotientFilter-QuotientTable-runEnd.pseudo.md"

Both this filter and that of [§10.11](10-set.md#sec-10-11) change the table
through one operation, `replace()`, which turns the $o$ slots of a run from a
place into $k$ others. When $k > o$, it opens $k - o$ slots, each by shifting
by one slot the slots from the place up to the first free one, and adds 1 to
the offsets of the blocks crossed. As in the paper, the distance to the free
slot has a lower bound in the offset and in the two words of a block. When $k <
o$, it moves back the slots of the runs that follow, each run no further than
its quotient (the removal of the linear probing), and computes again the
offsets of the blocks after it until one does not change. An insertion that
would take the slots in use past $0.95 \, m$, or that finds no free slot in the
table, is refused before any write. Indeed, the mean length of a cluster (a
maximal sequence of slots in use) grows as $( 1 - \alpha )^{-2}$ at the load
$\alpha$, and so does the cost of the operations.

--8<-- "generated/CountingQuotientFilter-QuotientTable-replace.pseudo.md"

A run holds its remainders in increasing order. A remainder $x$ inserted $c \le
2$ times takes the slots $x$ or $x x$. Otherwise it takes the slots $x \,
d_{k-1} \cdots d_0 \, x$, the digits of $c - 3$ in base $2^r - 2$, each shifted
to avoid 0 and $x$, with a 0 before them if the first is not below $x$. (For $x
= 0$, the slots are $0 0 0$ for $c = 3$ and, for more copies, $0 \, d \cdots d
\, 0 0$ in base $2^r - 1$ with no digit 0.) In an increasing run a slot below
the one before it thus opens a counter. The counter of $c$ copies takes $O( 1 +
\log c / r )$ slots, which `code()` writes and `decode()` reads from its first
slot. An insertion of $c$ copies looks for the counter of its remainder in the
run of its quotient, and replaces it by that of the new count (or inserts the
counter of $c$ before the first larger remainder, or at the end of the run). A
removal of $c$ copies replaces the counter by that of the count less $c$, or by
no slot, and it is refused if fewer copies are counted.

--8<-- "generated/CountingQuotientFilter-insertHash.pseudo.md"

--8<-- "generated/CountingQuotientFilter-countHash.pseudo.md"

--8<-- "generated/CountingQuotientFilter-removeHash.pseudo.md"

<span id="lem-10-20"></span>**Lemma 10.20.** *Let the table of a
`CountingQuotientFilter` be changed only by its operations. (i) For each hash
$h$, `countHash( h )` is the number of copies inserted, by the insertions that
returned true, of the hashes with the fingerprint of $h$, less those removed by
the removals that returned true. Hence the filter has no false negative, and a
removal of more copies than counted returns false and changes the table in no
way. (ii) If the fingerprint of a hash with no copy in the filter is uniform on
$[ 0 , 2^p )$ and independent of the content of the table, the hash is counted
more than 0 with probability at most $D / 2^p$, where $D$ is the number of the
distinct fingerprints in the filter.*

*Proof.* We first show that the table keeps the invariant of the quotient
filter. The slots in use are the runs of the quotients with the bit occ set, in
the order of the quotients. The run of $q$ starts at the slot $\max( q , e' + 1
)$, $e'$ the end of the runs before it, and ends at the end bit of its rank.
Finally, the offset of a block, unless saturated, is the number of its slots
taken by the runs of the quotients before it. Under the invariant, `runEnd( q
)` returns the end of the run of the last quotient up to $q$ that has one: at
line 3 if no quotient of the block up to $q$ has a run, and otherwise at line
4, as the end bit of rank $j - 1$ from $64 b + o_b$, the first slot that the
blocks before do not take. Hence `runStart( q )`, the slot after `runEnd( q - 1
)`, is the first slot of the run of $q$, or the slot where it would start. A
slot opened by `replace()` at $p$ shifts by one the slots from $p$ to the first
free one with their end bits, which keeps the order and the ranks of the runs.
Furthermore, in each block between the block of $q$ and that of the free slot
the runs of the quotients before it take one more slot, and its offset grows by
1 (line 3). Also, a new run gets its bits occ and end together, and a run that
grows at its end moves its end bit. When slots are removed, the runs after them
move back one slot at a time, each no further than its quotient. The offsets
are then computed again from the block of $q$ up to the first that does not
change, past which no slot has moved. Hence the invariant holds after each
operation, and an operation that returns false has checked, before any write,
the free slots that it needs (line 2).

In a run, the counters are decoded in order, since the remainders increase. A
counter starts with its remainder $x$, and its digits are neither 0 nor $x$,
but they come after a 0 when the first of them is not below $x$; hence
`decode()` distinguishes $x$, $x x$, $x 0 x$ and the longer forms, and finds
the last slot of each. Thus `countHash()` reads the counter of the remainder of
$h$ in the run of its quotient, i.e., that of its fingerprint, which the
insertions and the removals change by their counts. A removal of more copies
than counted stops at line 3 of `removeHash()`, which proves (i). For (ii), a
hash with no copy in the filter is counted more than 0 only if its fingerprint
is one of the $D$ in the filter, each equal to it with probability $2^{-p}$,
and the claim follows by the union bound. $\square$

By Lemma 10.20, the false positive rate is $D / 2^p \le \alpha \, 2^{-r}$ at
the load $\alpha$ of the slots, in $( r + 2.125 ) / \alpha$ bits per key for
distinct keys, as for the filter of [Pandey et al.
2017](Z-bibliography.md#ref-pandey2017b). For $n$ keys, the constructor takes
the least power of 2 of slots, at least 64, with $0.95 \, m \ge n$, and
remainders of 8 or 16 bits (the type `F`). Of course, a key whose fingerprint
is shared with another key of $S$ is counted with the copies of both; this is
the only error of the counts.

`resize()` takes the table to $m' = 2^{\ell'}$ slots with the same
fingerprints, i.e., with remainders of $r' = p - \ell'$ bits; doubling the
slots thus takes one bit from the remainders, and doubles the false positives
at the same load. It inserts each fingerprint with its count, in order, into a
new table. Also, `merge()` adds to a filter the counts of another with the same
hash and the same $p$. It merges their two sequences of fingerprints and
inserts them, in order, into a new table, which is doubled while the slots of
both pass $0.95$ of it and more than 2 bits of remainder are left (i.e., while
$p - \log_2 m' > 2$, $m'$ the slots of the new table); past that, the merge
returns false and changes nothing. A fingerprint inserted in order goes after
all the others, at the end of its run or in a free slot; hence both operations
take a time linear in the slots in the expected case.

--8<-- "generated/CountingQuotientFilter-merge.pseudo.md"

Its declarations are the following.

```cpp
// declarations of <ADS/set/CountingQuotientFilter.h>
template< class T , class F = std::uint8_t , class H = DefaultHash< T > >
class CountingQuotientFilter
{
 public:
 explicit CountingQuotientFilter( std::size_t n ,
                                  H h = detail::fixedHash< H >() );
 bool insert( const T & x , std::uint64_t c = 1 );
 bool remove( const T & x , std::uint64_t c = 1 );
 std::uint64_t count( const T & x ) const;
 bool maybe( const T & x ) const;
 bool insertHash( std::uint64_t h , std::uint64_t c = 1 );
 bool removeHash( std::uint64_t h , std::uint64_t c = 1 );
 std::uint64_t countHash( std::uint64_t h ) const;
 bool maybeHash( std::uint64_t h ) const;
 bool merge( const CountingQuotientFilter & o );
 bool resize( std::size_t m );
 void clear( void );
 std::uint64_t size( void ) const;
 std::size_t distinct( void ) const;
 bool empty( void ) const;
 std::size_t capacity( void ) const;
 std::size_t slotsUsed( void ) const;
 double load( void ) const;
 int remainderBits( void ) const;
 int fingerprintBits( void ) const;
 double falsePositiveBound( void ) const;
 std::size_t bits( void ) const;
 };
```

**The vector quotient filter.** `VectorQuotientFilter` (since 0.2.0) is the
filter of [Pandey et al. 2021](Z-bibliography.md#ref-pandey2021vqf). Its
blocks of one line of
the cache are small quotient filters, with the quotients written in a word or
two of bits, and each key chooses between two blocks; hence no key moves once
placed, and an operation reads two lines at any load. A block of 64 bytes has
$s$ slots of fingerprints of $f$ bits for $c$ buckets ($s = 48$ and $c = 80$
for $f = 8$, $s = 28$ and $c = 36$ for $f = 16$) and, in front of them, $s + c$
bits of metadata (128 and 64). From the low bit, the metadata hold a 0 for each
fingerprint of the bucket $j = 0 , 1 , \ldots , c - 1$ followed by a 1, and the
free slots as 1s at the top. The fingerprints of the bucket $j$ are therefore
the slots $[ \sigma_{j-1} - j + 1 , \sigma_j - j )$, where $\sigma_j$ is the
place of the 1 of rank $j$ (the slots $[ 0 , \sigma_0 )$ for $j = 0$). This is
much as the bits occ and end of the counting quotient filter would write them,
with one bit per slot and one per bucket. An insertion into the bucket $j$ puts
a 0 at $\sigma_j$, shifting up the bits above (the top one, a free slot, is
lost) and the slots from $\sigma_j - j$ on. A removal does the opposite, with a
1 entering at the top.

A key with the hash $h$ has the fingerprint $t$, the high $f$ bits of $h a
\bmod 2^{64}$ for an odd constant $a$. Its two buckets, among the $R = c B$
buckets of the $B$ blocks, are

$$
b_1 = \lfloor h_1( h ) \, R / 2^{32} \rfloor , \qquad
b_2 = ( g( t ) - b_1 ) \bmod R ,
$$

where $h_1( h )$ is the high half of $h$ and $g( t )$ a hash of $t$ onto $[ 0 ,
R )$. Since $b \mapsto ( g( t ) - b ) \bmod R$ is an involution, each bucket of
a fingerprint determines the other, as in the partial-key cuckoo hashing; the
bucket $j$ is the bucket $j \bmod c$ of the block $\lfloor j / c \rfloor$. An
insertion puts $t$ in $b_1$ if the block of $b_1$ has at most $3 s / 4$ slots
in use, and otherwise in the bucket of the block with fewer, by the power of
two choices of [Azar et al. 1999](Z-bibliography.md#ref-azar1999) with the
shortcut of the paper. It fails, and changes nothing, when both blocks are
full.
As for the counting quotient filter, the benchmark of the filters times it
against vqf, the implementation of its authors, at the same slots, and it has
not been faster than vqf in the measurements made so far; the campaign of
[Appendix B](B-benchmarks.md#app-B) will repeat the comparison, and we give no
number until then.

--8<-- "generated/VectorQuotientFilter-insertHash.pseudo.md"

A query compares $t$ with all the slots of each of its two blocks at once,
i.e., with the bytes or the words of 16 bits of the line, by the vectors of
Highway (cf. `firstEqualIn()` of `SimdInline.h`, since 0.2.0). Only when a
slot equals $t$
(which for an absent key has probability at most $s \alpha 2^{-f}$ per block)
does it find the slots of the bucket, by one select on the metadata and the 1
just below the place found; meanwhile, the second block is prefetched. The word
of the metadata that holds the 1 of rank $j$ is chosen with no branch. Indeed,
about half of the buckets of a block have it in each word, and a branch would
be mispredicted about half of the times. Without the vectors, a query finds the
slots of the bucket first and compares them one by one. A removal finds $t$ in
$b_1$ or in $b_2$ in the same way, and removes its slot and its 0.

--8<-- "generated/VectorQuotientFilter-maybeHash.pseudo.md"

--8<-- "generated/VectorQuotientFilter-removeHash.pseudo.md"

<span id="lem-10-21"></span>**Lemma 10.21.** *Let each removal of a
`VectorQuotientFilter` concern a key whose insertion returned true and that is
still in the filter. (i) An insertion that returns false changes nothing, and
`maybe( x )` is true for each key $x$ still in the filter. (ii) An operation
reads two blocks and makes $O( 1 )$ operations on words and vectors. (iii) If
the fingerprint and the first bucket of a key out of $S$ are uniform and
independent of the content of the table, the key is a false positive with
probability at most $2 n / ( R \, 2^f )$, where $n$ is the number of the keys
in the filter.*

*Proof.* As for Lemma 10.17, we show that the multiset of the pairs $( t , \{ b
, ( g( t ) - b ) \bmod R \} )$ of the fingerprints stored, $b$ the bucket of
their slot, is that of the pairs $( t , \{ b_1 , b_2 \} )$ of the keys in the
filter (by the involution, a pair is the same from either bucket). Each block
keeps its metadata in the form described above. Indeed, an insertion into a
block that is not full puts a 0 at the place of the 1 of its bucket, which
moves neither the 0s of the buckets before it nor the slots of their
fingerprints. It also puts $t$ in the slot $\sigma_j - j$, the first after the
fingerprints of the bucket $j$. In turn, a removal deletes a 0 of the bucket
and its slot, both found among the slots $[ \sigma_{j-1} - j + 1 , \sigma_j - j
)$ of the bucket. An insertion that returns false finds both blocks full before
any write (line 5 of `insertHash()`). A removal removes a slot of $b_1$ or of
$b_2$ that holds $t$, i.e., one copy of the pair of the key removed, which by
the hypothesis is there. Hence a key in the filter has $t$ in a slot of $b_1$
or $b_2$, which `maybeHash()` finds, since the comparison of the whole block
contains that of the bucket (lines 3 and 6 of `maybeHash()`). This proves (i),
and (ii) holds since a select on a word and the comparison of a line are $O( 1
)$ operations. For (iii), $b_1$ is uniform on $[ 0 , R )$, and so is $b_2$
given $t$; hence each bucket holds $n / R$ fingerprints on the average, each
equal to $t$ with probability $2^{-f}$, and the union bound over the
fingerprints of the two buckets yields the claim. $\square$

At the load $\alpha$ of the slots, $n = \alpha s B$, and the bound of Lemma
10.21 is $2 \alpha ( s / c ) 2^{-f}$, i.e., $1.2 \alpha / 256$ for $f = 8$ and
$1.56 \alpha / 65536$ for $f = 16$, in $512 / ( s \alpha )$ bits per key (11.9
and 20.3 at $\alpha = 0.9$). By the two choices the most loaded block typically
stays close to the mean. In the tests of the library the blocks fill to a load
of about 0.95 for $f = 8$, and of about 0.9 for $f = 16$ (whose blocks are
smaller), before an insertion fails; for $n$ keys, the constructor therefore
takes the blocks that hold them at the load 0.9 for $f = 8$ and 0.85 for $f =
16$. A key inserted $j$ times takes $j$ slots, and is removed once by each
removal. As for `CuckooFilter`, the removal of a key that was not inserted may
clear the fingerprint of another, which no contract can check.

Its declarations are the following.

```cpp
// declarations of <ADS/set/VectorQuotientFilter.h>
template< class T , class F = std::uint8_t , class H = DefaultHash< T > >
class VectorQuotientFilter
{
 public:
 explicit VectorQuotientFilter( std::size_t n , H h = H() );
 bool insert( const T & x );
 bool remove( const T & x );
 bool maybe( const T & x ) const;
 bool insertHash( std::uint64_t h );
 bool removeHash( std::uint64_t h );
 bool maybeHash( std::uint64_t h ) const;
 void clear( void );
 std::size_t size( void ) const;
 bool empty( void ) const;
 std::size_t capacity( void ) const;
 double load( void ) const;
 double falsePositiveBound( void ) const;
 std::size_t bits( void ) const;
 };
```

## 10.10 Static filters {#sec-10-10}

Since a static filter is built once from $S$, one can make it the
solution of a linear system over $\mathbb{F}_2$ whose unknowns are its
cells: each key gives an
equation, and a key out of $S$ meets its equation with the probability that
a fixed value equals its fingerprint.

<span id="lem-10-22"></span>**Lemma 10.22.** *Let a filter answer
$\mathrm{maybe}( x )$ by testing whether a value $v( x )$, computed from
the cells of the filter at places given by the hash of $x$, equals a
fingerprint $f( x )$ of $b$ bits, and let $f( x )$, for a key $x$ out of
$S$, be uniform on the $2^b$ values and independent of the places of $x$
and of the cells. If the filter satisfies the equations of the keys of
$S$, it has no false negative, and its false positive rate is $2^{-b}$.*

*Proof.* A key of $S$ meets its equation by construction. For a key out of
$S$, the value $v( x )$ is determined by the cells and the places, and the
fingerprint is uniform on the $2^b$ values and independent of them; hence
the two are equal with probability $2^{-b}$. $\square$

Note that the hypothesis is one of the model, since the places and the
fingerprint are functions of the same hash of 64 bits: in `RibbonFilter` the
coefficients $( h a \bmod 2^{64} ) \vee 1$, for an odd $a$, fix $h$ but for one
bit, and no function of $h$ is then independent of them. Both filters therefore
take the fingerprint from the high $b$ bits of the product of $h$ by another
odd constant (since 0.2.0; before, from $h \oplus ( h \gg 32 )$), which depend
on every bit of $h$ through the carries, and neither
on a group of bits that gives a place (as the bits $0 , \ldots , b - 1$ and $32
, \ldots , 31 + b$ of $h \oplus ( h \gg 32 )$ would, which overlap the bits of
$h_1$ and $h_2$ of the binary fuse filter once $L \ge 2^{15}$) nor linearly on
the coefficients, and the mixes are modeled as independent random functions (a
filter read from a file written by the release 0.1.0 keeps the fingerprints $h
\oplus ( h \gg 32 )$ of that release, see [§23.7](23-external.md#sec-23-7)).
The test `hashing.filters-fingerprint-rate` checks the consequence on $10^6$
keys and $10^6$ keys out of $S$ for both filters and both widths: the false
positives stay within 3 standard deviations of $10^6 \cdot 2^{-b}$.

**The binary fuse filter.** `BinaryFuseFilter` is the filter of [Graf and
Lemire 2022](Z-bibliography.md#ref-graf2022), the successor of their xor
filter ([Graf and Lemire 2020](Z-bibliography.md#ref-graf2020)). A key
with the hash $h$ has 3 places $h_0 , h_1 , h_2$ of an array $F$ of
fingerprints of $b = 8$ or 16 bits, and is maybe in $S$ if
$F[ h_0 ] \oplus F[ h_1 ] \oplus F[ h_2 ] = f( h )$. The array is cut into
segments of $L$ places, a power of 2: $h_0$ is a place of the first $C L$
ones, and $h_1$, $h_2$ are in the two segments that follow
([Figure 10.10](10-set.md#fig-10-10)). This *spatial coupling* lets the
array have only about $1.125 n$ places for large $n$, against the
$1.23 n$ of 3 places anywhere ([Dietzfelbinger and Walzer
2019a](Z-bibliography.md#ref-dietzfelbinger2019a)); we take
$L = 2^{\lfloor \log_{3.33} n + 2.25 \rfloor}$ (at most $2^{18}$) and
about $\max( 1.125 , 0.875 + 0.25 \ln 10^6 / \ln n ) \, n$ places, the
choices of the paper, but we halve $L$ while it exceeds 256 and the array
would have fewer than 34 segments.

![Figure 10.10. The array of a `BinaryFuseFilter`, in segments of $L = 4$ places, and the 3 places of a key (in color) in 3 consecutive segments.](../figures/set-fuse.svg){#fig-10-10}

--8<-- "generated/BinaryFuseFilter-maybe.pseudo.md"

The build solves the system by *peeling* ([Algorithm
10.8](10-set.md#alg-10-8)): a place reached by one key only is solved last for
that key, which is then removed from its other two places, and so on. Each
place keeps the number of its keys, the exclusive or of their hashes and the
exclusive or of the indices (0, 1 or 2) by which they reach it. A place left
with one key therefore gives the hash of that key and which of its places it
is, and the peeling reads and writes only these arrays. If all the keys are
peeled, the fingerprints are assigned in the reverse order of the peeling,
since the place of each key is still free when its key is reached; otherwise
the build draws a new seed (and gives up with an exception after 1000 seeds). A
seed also fails as soon as a place reaches 63 keys, the most that its count
holds, which happens only on degenerate hashes. Before the counts, the hashes
are sorted by their segment by a counting sort, so that the counts and the
peeling walk the arrays in order and stay in the cache; a key repeated in the
input has twice the same hash and cannot be peeled. The first failed build
therefore removes, once, the keys whose hashes before the seed are equal, and
sizes the array again for the keys left, before it draws a new seed; such keys
have the same places and the same fingerprint under every seed, and one of them
stands for all.

<span id="alg-10-8"></span>**Algorithm 10.8.** The build of the binary
fuse filter by peeling ([Graf and Lemire
2022](Z-bibliography.md#ref-graf2022)).

--8<-- "generated/BinaryFuseFilter-build.pseudo.md"

<span id="lem-10-23"></span>**Lemma 10.23.** *If the peeling puts all
the keys on the stack $P$, the fingerprints assigned in the reverse order
satisfy $F[ h_0 ] \oplus F[ h_1 ] \oplus F[ h_2 ] = f( h )$ for each key,
and the filter has no false negative.*

*Proof.* The 3 places of a key are in 3 distinct segments, and hence
distinct. A place $p$ with $c[ p ] = 1$ holds in $x[ p ]$ the hash of its
only key and in $s[ p ]$ the index $i$ by which it reaches $p$, since the
exclusive or of a single term is that term. Let the keys be peeled in the
order $k_1 , \ldots , k_n$, by the places $p_1 , \ldots , p_n$. When $k_t$
is peeled, $p_t$ belongs to no other key still unpeeled, i.e., to none of
$k_{t+1} , \ldots , k_n$. Then the assignment pops $k_n$ first and sets
$F[ p_t ]$ so that the equation of $k_t$ holds; the later assignments
write only $p_{t-1} , \ldots , p_1$, and $p_s$, $s < t$, is not a place of
$k_t$, which was unpeeled when $k_s$ was peeled. Hence the equation of $k_t$
still holds at the end, and [Lemma 10.22](10-set.md#lem-10-22) gives no
false negative. $\square$

**The Ribbon filter.** `RibbonFilter` is the standard Ribbon filter of
[Dillinger and Walzer 2021](Z-bibliography.md#ref-dillinger2021). The filter is
the solution $Z$, a matrix of $m$ rows of $r$ bits, of the system of the $n$
keys. A key with the hash $h$ has a start $s( h )$, coefficients $c( h )$ (a
word of 64 bits whose bit 0 is 1) and a fingerprint $f( h )$ of $r$ bits, and
its equation is

$$
\bigoplus_{j=0}^{63} c_j( h ) \, Z_{s( h ) + j} = f( h ) . \tag{10.10}
$$

The build solves the system by Gauss elimination *on the fly*: the
equations are kept in echelon form, the row $i$ holding either no equation
or one whose first coefficient is in the column $i$
([Figure 10.11](10-set.md#fig-10-11)). A new equation goes to the row of
its start if it is free; otherwise it is reduced by the equation of that
row and shifted to the first column of the result that is 1, until it
finds a free row. An equation that becomes 0 is redundant if its right side
is 0 too (a repeated key), and makes the system unsolvable otherwise, in
which case the build draws a new seed.

![Figure 10.11. The system of a `RibbonFilter` in echelon form, with windows of 4 coefficients instead of 64: each row holds an equation, whose window of 4 coefficients is written from the column of the row, its first coefficient, always 1, in violet, or none (outlined), and $f$ is the right side.](../figures/set-ribbon.svg){#fig-10-11}

--8<-- "generated/RibbonFilter-build.pseudo.md"

<span id="lem-10-24"></span>**Lemma 10.24.** *If no equation is
unsolvable, the back substitution of lines 11 and 12 gives a solution $Z$
of (10.10) for each key, and each insertion of an equation ends after at
most 64 reductions.*

*Proof.* Each row $s$ holding an equation has its first coefficient in the
column $s$, i.e., $C[ s ]$ has the bit 0 set. A reduction replaces an equation
by its exclusive or with the equation of the row of its start, which clears its
bit 0, and the shift then moves its start to its first coefficient left,
strictly to the right; since the coefficients span 64 columns, at most 64
reductions empty them or reach a free row. The equations stored and those
inserted thus differ by exclusive ors of equations, and each inserted equation
is the exclusive or of stored ones (or is redundant, with $c = f = 0$).
Finally, the back substitution solves the rows from the last: the row $i$ with
an equation sets $Z_i$ from the $Z_{i+j}$, $j \ge 1$, already fixed, and hence
satisfies its equation, and a free row takes any value. Every stored equation
holds, and therefore every inserted one. $\square$

Then the rows are solved from the last, keeping for each of the $r$
columns the word of the 64 rows below, so that a row costs $r$ parities of
a word; with Highway the back substitution takes 4 rows at a time, the 8
parities of each line of columns taken from the same words at once and the
bits of the 4 new rows shifted in after, and a query takes the 8 parities
of a line in the same vectors.
We store the solution interleaved, $r$ words per block of 64 rows. A
query reads the consecutive words of the two blocks of its 64 rows and
makes each bit of its result by a parity. Also, it compares the 8 bits of
each line of cache with those of $f( h )$ before reading the next line,
and a key out of $S$ reads 2 lines in most cases.

--8<-- "generated/RibbonFilter-maybe.pseudo.md"

A system of $n = ( 1 - \delta ) m$ equations with random windows of length $O(
\log n / \delta )$ has full rank with high probability ([Dietzfelbinger and
Walzer 2019b](Z-bibliography.md#ref-dietzfelbinger2019b)). With windows of 64
fixed, one can therefore expect the overhead needed to grow with $\log n$.
Thus, the build takes $m = n ( 1 + \delta )$ rows with $\delta = \max( 0.01 ,
0.0083 \log_2 n - 0.025 )$, i.e., about 11 per cent at $10^5$ keys and 14 per
cent at $10^6$, or 8.9 and 9.1 bits per key for $r = 8$. The number of rows is
rounded up to a multiple of 64 (and is at least 64), and after each 4 failed
seeds the build adds $2$ per cent of $n$ rows, at least 64. It gives up with an
exception after 1000 seeds, and `trials()` gives the seeds drawn, here and in
`BinaryFuseFilter`.

Both static filters are declared as follows, `F` giving $b$ (or $r$) bits and
`rows()` the $m$ rows; the example also builds the range filter of
[§10.11](10-set.md#sec-10-11).

```cpp
// declarations of <ADS/set/BinaryFuseFilter.h>
template< class T , class F = std::uint8_t , class H = DefaultHash< T > >
 requires( std::is_unsigned_v< F > && ( sizeof( F ) <= 4 ) )
class BinaryFuseFilter
{
 public:
 explicit BinaryFuseFilter( const std::vector< T > & keys ,
                            std::uint64_t seed = 1 , H h = H() );
 bool maybe( const T & x ) const;
 std::size_t size( void ) const;
 bool empty( void ) const;
 std::size_t bits( void ) const;
 std::size_t trials( void ) const;
 };
```

```cpp
// declarations of <ADS/set/RibbonFilter.h>
template< class T , class F = std::uint8_t , class H = DefaultHash< T > >
class RibbonFilter
{
 public:
 explicit RibbonFilter( const std::vector< T > & keys ,
                        std::uint64_t seed = 1 ,
                        H h = H() );
 bool maybe( const T & x ) const;
 std::size_t size( void ) const;
 bool empty( void ) const;
 std::size_t bits( void ) const;
 std::size_t rows( void ) const;
 std::size_t trials( void ) const;
 };
```

```cpp
const std::vector< std::uint64_t > keys = { 2 , 3 , 5 , 7 , 11 , 13 };
const ADS::BinaryFuseFilter< std::uint64_t > F( keys );
const bool yes = F.maybe( 7 );  // true, always
const ADS::GrafiteFilter<> G( keys , 16 );
const bool empty = ! G.mayContain( 20 , 30 );  // true, but for a
                                              // false positive
```

<span id="tab-10-3"></span>**Table 10.3.** The filters of the library,
their operations, their space and the lines of cache that a query reads,
at about 8 bits of fingerprint.

| Filter | Operations | Bits per key | Lines per query |
|---|---|---|---|
| `BloomFilter` | insertions | $1.44 \log_2( 1 / \varepsilon )$ | $k$ |
| `BlockedBloomFilter` | insertions, union | above, by (10.6) | 1 |
| `SpectralBloomFilter` | insertions, removals, multiplicities | a counter per bit | $r$ |
| `CuckooFilter` | insertions, removals | $f / \alpha$, $\varepsilon$ by (10.8) | 2 |
| `PrefixFilter` (deprecated) | insertions, up to $n$ keys | about 11.55, $\varepsilon \approx 0.39$ % | 1, rarely 2 |
| `BinaryFuseFilter` | static | $1.125 b$ for $n \ge 10^6$, $\max( 1.125 , 0.875 + 0.25 \ln 10^6 / \ln n ) \, b$ in general, $\varepsilon = 2^{-b}$ | 3 |
| `RibbonFilter` | static | $r ( 1 + \delta )$, $\varepsilon = 2^{-r}$ | 2 for a key out of $S$ |

## 10.11 Range filters {#sec-10-11}

A *range filter* of a set $S$ of $n$ keys of the universe $[ 0 , 2^{64} )$
answers whether a range $[ a , b ]$ may hold a key of $S$: it answers true for
each range that holds one, and for an empty range of length $\ell = b - a + 1$
with probability $\varepsilon( \ell )$. Of course, a filter of points can
answer a range by asking its $\ell$ points, i.e., with $\ell$ queries and up to
$\ell$ times their false positives. The filters of ranges built on tries (SuRF,
[Zhang et al. 2018](Z-bibliography.md#ref-zhang2018)), on filters of prefixes
(Rosetta, [Luo et al. 2020](Z-bibliography.md#ref-luo2020)) or on learned
models (SNARF, [Vaidya et al. 2022](Z-bibliography.md#ref-vaidya2022); Proteus,
[Knorr et al. 2022](Z-bibliography.md#ref-knorr2022)) answer in fewer steps,
but they may fail on the *correlated* queries, the empty ranges close to a key,
where their false positives go to 1. `GrafiteFilter`, the filter of [Costa et
al. 2024](Z-bibliography.md#ref-costa2024), has a bound that holds for any set
and any query, since its only randomness is that of a hash.

With $B$ bits per key, Grafite reduces the universe to $[ 0 , r )$,
$r = n \, 2^{B-2}$, by the hash

$$
h( x ) = \bigl( q( \lfloor x / r \rfloor ) + x \bigr) \bmod r , \tag{10.11}
$$

where $q$ is a pairwise independent hash of the blocks of $r$ consecutive
keys into $[ 0 , r )$, and keeps the codes $h( S )$ by Elias-Fano
(Chapter 22) in $n B$ bits. Inside a block, (10.11)
is a rotation; hence a range of $\ell \le r$ keys, which meets at most two
blocks, has for image at most two cyclic ranges of $[ 0 , r )$ of $\ell$
codes in all ([Figure 10.12](10-set.md#fig-10-12)), and a successor query
of Elias-Fano answers each in $O( 1 + B )$ time (a select and a binary
search in a bucket of up to $2^{B - 2}$ codes), i.e., in $O( 1 )$ for a
constant $B$.

![Figure 10.12. A range $[ a , b ]$ that meets two blocks of $r$ keys, each rotated into $\lbrack 0 , r )$ by the hash $q$ of its block, and its image, two cyclic ranges of the same total length.](../figures/set-grafite.svg){#fig-10-12}

--8<-- "generated/GrafiteFilter-build.pseudo.md"

--8<-- "generated/GrafiteFilter-mayContain.pseudo.md"

A query (the second procedure above, where $m$ is the number of the codes
and $\mathrm{nextGEQ}( x )$ the place of the first code not smaller than
$x$) maps the two ends of the range and checks whether a code lies in each
cyclic range of the image.

<span id="lem-10-25"></span>**Lemma 10.25.** *For every set $S$ and every
range of $\ell$ keys,*

$$
\varepsilon( \ell ) \le \min\Bigl( 1 , \frac{n \ell}{r} \Bigr) =
\min\Bigl( 1 , \frac{\ell}{2^{B-2}} \Bigr) . \tag{10.12}
$$

*Proof.* A key of $S$ in the range has its code in the image of the
range, and there is no false negative. Let the range be empty, and split it
into its at most two parts $P_1$ and $P_2$, each inside one block, of
$\ell_1 + \ell_2 = \ell$ keys; the image of $P_i$ is a cyclic range of
$\ell_i$ codes, determined by $q$ of the block $Y_i$ of $P_i$. Let $x$ be a
key of $S$ in the block $X$. If $X = Y_i$, the code of $x$ is out of the
image of $P_i$, since (10.11) is one to one on a block and $x \notin P_i$.
If $X \ne Y_i$, the values $q( X )$ and $q( Y_i )$ are independent and
uniform on $[ 0 , r )$, since $q$ is pairwise independent; hence the code
$( q( X ) + x ) \bmod r$ is uniform and independent of the image of $P_i$,
and it falls in it with probability $\ell_i / r$. Summing over the two
parts and over the $n$ keys (the union bound) gives at most
$n \ell / r$, and a probability is at most 1, which is (10.12) ([Costa et
al. 2024](Z-bibliography.md#ref-costa2024), Theorem 3.4). $\square$

This lemma generalizes the construction of [Goswami et al.
2015](Z-bibliography.md#ref-goswami2015) to the ranges of any length, and
the lower bound of [Costa et al. 2024](Z-bibliography.md#ref-costa2024),
$n \log_2( \ell / \varepsilon ) - O( n )$ bits, is within 2 bits per key of
Grafite. In the header, we take for $q$ the multiply-add-shift of
[Dietzfelbinger 1996](Z-bibliography.md#ref-dietzfelbinger1996) on 128 bits,
pairwise independent, mapped onto $[ 0 , r )$ by a product, whose values
have probabilities within $1 / r \pm 2^{-64}$; this adds at most
$n \ell 2^{-64}$ to (10.12). Instead, the paper uses the hash of [Wegman and
Carter 1981](Z-bibliography.md#ref-wegman1981) modulo a prime, which would
need a prime above the $2^{64} / r$ blocks. Keys may be of any type that
`radixKey()` maps in order onto unsigned words, floating point numbers
included.

Besides `mayContain( a , b )` and `maybe( x )`, i.e., `mayContain( x , x )`,
`GrafiteFilter` gives `falsePositiveBound( l )`, the bound (10.12) for a range
of $\ell$ keys, `reduced()`, i.e., $r$, `codes()`, the distinct codes, and
`sizeInBits()`, the bits of the codes and of the directory of `select()` of
Elias-Fano.

`BucketingFilter`, the heuristic of the same paper, cuts the universe into
buckets of $s = \lceil 2^{64} / ( n \, 2^{B-2} ) \rceil$ keys and keeps by
Elias-Fano the buckets that hold a key of $S$; a range may hold a key if a kept
bucket meets it. It needs no hash, and it is typically faster to build and to
query. On keys and queries drawn independently at random, a range of $\ell$
keys meets at most $\ell / s + 2$ buckets, each kept with probability at most
about $n s / 2^{64} \approx 2^{-(B-2)}$. Hence it is a false positive with
probability at most about $( \ell / s + 2 ) \, 2^{-(B-2)}$ by the union bound;
however, an empty range inside the bucket of a key, at distance below $s$ from
it, is always a false positive, and no bound like (10.12) holds for every query
(`bucketWidth()` gives $s$, `buckets()` the kept buckets and `sizeInBits()` the
space). Its build, where $w$ is the width of the words of `radixKey()` (64 on
the keys of 64 bits), and its query are the following.

--8<-- "generated/GrafiteFilter-BucketingFilter-build.pseudo.md"

--8<-- "generated/GrafiteFilter-BucketingFilter-mayContain.pseudo.md"

Both range filters are declared as follows ($B = 16$ bits per key by default).

```cpp
// declarations of <ADS/set/GrafiteFilter.h>
template< RadixKey T = std::uint64_t >
class GrafiteFilter
{
 public:
 explicit GrafiteFilter( const std::vector< T > & keys , int B = 16 ,
                         std::uint64_t seed = 1 );
 bool mayContain( const T & a , const T & b ) const;
 bool maybe( const T & x ) const;
 double falsePositiveBound( double l ) const;
 std::size_t size( void ) const;
 bool empty( void ) const;
 std::size_t codes( void ) const;
 std::uint64_t reduced( void ) const;
 std::size_t sizeInBits( void ) const;
 };
template< RadixKey T = std::uint64_t >
class BucketingFilter
{
 public:
 explicit BucketingFilter( const std::vector< T > & keys , int B = 16 );
 bool mayContain( const T & a , const T & b ) const;
 bool maybe( const T & x ) const;
 std::uint64_t bucketWidth( void ) const;
 std::size_t buckets( void ) const;
 std::size_t sizeInBits( void ) const;
 };
```

**The Memento filter.** `MementoFilter` (since 0.2.0), the filter of [Eslami
and Dayan 2024](Z-bibliography.md#ref-eslami2024), keeps a bound of the same
kind as (10.12) for each set and each range of at most $2^r$ keys. Furthermore,
it takes insertions and removals of keys one at a time and the growth of its
table, which Grafite, a static structure, does not. The universe is cut into
*partitions* of $2^r$ consecutive keys: a key $x$ has the *prefix* $\pi( x ) =
\lfloor x / 2^r \rfloor$ and the *memento* $\mu( x ) = x \bmod 2^r$, its place
in its partition. Each prefix is hashed into the table of the counting quotient
filter of [§10.9](10-set.md#sec-10-9), whose slots hold $f + r$ bits, a
fingerprint and a memento. The high $\ell + f$ bits $y$ of the hash of $\pi( x
)$ give the quotient $\lfloor y / 2^f \rfloor$ and the fingerprint $\phi = y
\bmod 2^f$. The latter is replaced by 1 if it is 0, and hence no fingerprint
is 0. Since $y$ comes from a hash of 64 bits, $\ell + f \le 64$; the default
$f$ is the room of a slot, $8 s - r$ bits for slots of $s$ bytes, but at most
$64 - \ell$ (since 0.2.0), and a larger $f$ asked for throws
`std::length_error` ([§1.7.1](01-introduction.md#sec-1-7-1)).

A run holds its *keepsake boxes*, one per fingerprint, in increasing order of
the fingerprints. The box of $\phi$ holds the mementos $\mu_1 \le \cdots \le
\mu_k$ of the keys in the filter with that quotient and that fingerprint, in
one of three forms. For $k = 1$ it is the slot $( \phi , \mu_1 )$, and for $k =
2$ the slots $( \phi , \mu_1 ) ( \phi , \mu_2 )$. Otherwise it is the slots $(
\phi , \mu_1 ) ( 0 , \mu_k )$, followed by the length $k - 2$, in chunks of $r$
bits, and by $\mu_2 , \ldots , \mu_{k-1}$ in $r$ bits each, packed in the $f +
r$ bits of the next slots. In an increasing run, the fingerprint 0, below that
of the box, marks the third case. Its length is written in one chunk when it is
below $2^r - 1$, and otherwise in base $2^r - 1$ after as many chunks $2^r - 1$
as its digits but one; hence one finds from it the last slot of the box. Thus
the smallest and the largest memento of a box are in its first two slots, and a
box of $k \le 2^r$ keys takes at most $k$ slots when $r \le f$.

A range $[ a , b ]$ with $b - a < 2^r$ meets the partition of $\pi( a )$ and,
if it differs, that of $\pi( b ) = \pi( a ) + 1$. In the first case it may hold
a key if the box of $\pi( a )$ has a memento in $[ \mu( a ) , \mu( b ) ]$. This
is decided by the first two slots of the box unless $\mu_1 < \mu( a )$ and
$\mu_k > \mu( b )$ (and otherwise by a binary search on the list). In the
second case it may hold a key if the box of $\pi( a )$ has $\mu_k \ge \mu( a )$
or that of $\pi( b )$ has $\mu_1 \le \mu( b )$. For a longer range, the library
also checks whether a partition between the two has a box, up to $m$ of them.
Beyond them, the result is true if the filter is not empty, a choice of the
library that bounds the time of a query. An insertion adds its memento to the
box of its prefix, or makes a box of one slot in the place of its fingerprint,
both by `replace()`. A removal takes one equal memento out of the box, and it
is refused if there is none.
The case `ranges` of `bench/hashing.cpp` times it against Memento_Filter, the
implementation of its authors, at the same slots, mementos and fingerprints;
in the measurements made so far it has not been faster, and, as for the two
quotient filters of [§10.9](10-set.md#sec-10-9), the campaign of [Appendix
B](B-benchmarks.md#app-B) will repeat the comparison before any number is
given.

--8<-- "generated/MementoFilter-mayContain.pseudo.md"

--8<-- "generated/MementoFilter-insert.pseudo.md"

<span id="lem-10-26"></span>**Lemma 10.26.** *Let each removal of a
`MementoFilter` concern a key whose insertion returned true and that is still
in the filter. (i) `mayContain( a , b )` is true for each range that holds a
key in, whatever its length. (ii) Let the high $\ell + f$ bits of the hash of
each prefix be uniform and independent of those of the other prefixes, and $P$
be the number of partitions that hold a key in. Then an empty range with $b - a
< 2^r$ is a false positive with probability at most $2 P \rho / m$, and an
absent point with probability at most $P \rho / m$, $\rho = ( 2^f + 2 ) / 4^f$,
whatever the keys and the range.*

*Proof.* By the proof of Lemma 10.20 the table keeps its invariant, and by
construction a run holds boxes of distinct fingerprints in increasing order,
each in one of the three forms. Since no fingerprint is 0, the form of a box is
known from the slot after its first: a larger fingerprint starts another box,
an equal one is the second slot, and a 0 is the third form. In the latter, the
length (with a first chunk $2^r - 1$ only when more digits follow) determines
the last slot, and thus `box()` reads the mementos of each box. The box of $( q
, \phi )$ holds, in order, the mementos of the keys in the filter whose
prefixes have the quotient $q$ and the fingerprint $\phi$. Indeed, an insertion
adds its memento there, and a removal takes away one equal memento, which by
the hypothesis belongs to the key removed or to one with the same box and the
same memento.

Let a key $x$ in the filter lie in $[ a , b ]$. If $\pi( a ) = \pi( b )$, the
box of $\pi( a )$ holds $\mu( x ) \in [ \mu( a ) , \mu( b ) ]$, and lines 4 to
6 of `mayContain()` find a memento in that range. If the range meets two
partitions or more, $x$ is either in that of $\pi( a )$, whose largest memento
is then at least $\mu( x ) \ge \mu( a )$ (line 7), or in that of $\pi( b )$,
whose smallest is at most $\mu( x ) \le \mu( b )$ (line 8). Otherwise it is in
a partition between them, which has a box (line 9, or the result true of a
filter that is not empty); this proves (i). For (ii), the box consulted for a
partition $\pi$ holds the mementos of keys out of $\pi$ only if another
partition $\pi'$ that holds a key has the same quotient and the same
fingerprint. This happens with probability $( 1 / m ) \sum_v \Pr[ \phi = v ]^2
= \rho / m$, since the fingerprint takes the value 1 with probability $2^{1-f}$
and each other nonzero value with $2^{-f}$; the mementos of $\pi$ itself, in
turn, lie out of an empty range. A range of fewer than $2^r$ keys consults at
most two boxes, and a point one; the union bound over the $P$ partitions then
yields the claim. $\square$

Since $P \le n$, the bound of Lemma 10.26 is at most $2 n \rho / m \approx ( n
/ m ) \, 2^{1-f}$, which `falsePositiveBound()` returns. The mementos lower the
rate further on most keys, and the bound also holds for the correlated queries,
since its only randomness is that of the hash. The table takes $8 s + 2.125$
bits per slot for slots of $s$ bytes (the type `S`), i.e., $f + r + 2.125$ bits
when $f + r$ fills them. The paper writes this as $( 3.125 + \log_2( R /
\varepsilon ) ) / \alpha$ bits per key, for $\varepsilon = \alpha 2^{1-f}$ and
$R = 2^r$.

`resize()` doubles the quotients $k$ times by taking the $k$ high bits of the
fingerprints into the quotients, as the counting quotient filter does. Hence
the fingerprints lose $k$ bits, the bound doubles each time at the same load,
and the new keys get the same shorter fingerprints. The paper instead keeps
fingerprints of $f$ bits for the new keys, by an age counter in each slot (the
fluid fingerprints of InfiniFilter, [Dayan et al.
2023](Z-bibliography.md#ref-dayan2023)), which the library does not have. Among
the later range filters, Diva ([Eslami et al.
2025](Z-bibliography.md#ref-eslami2025)) takes keys and queries of any length.
Also, Oasis ([Chen et al. 2024](Z-bibliography.md#ref-chen2024)) is a learned
filter of segments, which shares the weakness of the learned filters on
correlated queries; neither is in the library.

Its declarations are the following ($r = 8$, and $f$ the bits of `S` left by
$r$, by default).

```cpp
// declarations of <ADS/set/MementoFilter.h>
template< RadixKey T = std::uint64_t , class S = std::uint16_t >
class MementoFilter
{
 public:
 explicit MementoFilter( std::size_t n , int r = 8 , int f = 0 ,
                         std::uint64_t seed = 1 );
 bool insert( const T & x );
 bool remove( const T & x );
 bool mayContain( const T & a , const T & b ) const;
 bool maybe( const T & x ) const;
 bool resize( std::size_t m );
 double falsePositiveBound( void ) const;
 void clear( void );
 std::size_t size( void ) const;
 bool empty( void ) const;
 std::size_t boxes( void ) const;
 std::size_t capacity( void ) const;
 double load( void ) const;
 int mementoBits( void ) const;
 int fingerprintBits( void ) const;
 std::size_t bits( void ) const;
 };
```

## 10.12 Sketches of streams {#sec-10-12}

A filter answers a question about one item; a *sketch* answers instead a
question about the stream that went into it (e.g., how many distinct items it
holds, how often an item occurred, or how similar two sets are). Its space
typically grows with the accuracy required and (at most) with the logarithm of
the length of the stream. We are concerned with
sketches that are *mergeable* in the sense of [Agarwal et al.
2013](Z-bibliography.md#ref-agarwal2013), i.e., two sketches of two streams
combine into a sketch of their concatenation with the guarantee of one built on
it. The library uses this property in two ways. First, the sketches of the
parts of a dataset kept on different machines, or written to files
([§23.7](23-external.md#sec-23-7)), may be merged later; also, a large stream
may be cut into blocks, whose sketches are built in parallel and then merged
(cf. [§10.12.4](10-set.md#sec-10-12-4)). We follow the survey of [Cormode and
Yi 2020](Z-bibliography.md#ref-cormode2020) for the common setting, in which
the items are hashed to independent uniform words of 64 bits. A hash of the
library meets this assumption on random keys, but not necessarily on structured
ones. In fact, the folded product of `FastHash`
([§7.3.6](07-dictionary.md#sec-7-3-6)) maps consecutive integers to the
multiples of a constant modulo $2^{64}$, whose top bits form a sequence of low
discrepancy; an UltraLogLog fed with them overestimates the distinct items
by tens of per cent. Hence, all the sketches of this section finish the hash of
`FastHash` by the mixer of SplitMix64 ([§7.3.4](07-dictionary.md#sec-7-3-4)),
which costs a few cycles and makes those sequences look random.

### 10.12.1 Distinct items: UltraLogLog {#sec-10-12-1}

The HyperLogLog of [Flajolet et al. 2007](Z-bibliography.md#ref-flajolet2007)
cuts the range of the hash into $m = 2^p$ registers by its top $p$ bits, and
keeps in each register the largest *level* that it has seen. The level $\ell
\ge 1$ of a hash is one plus the number of zeros that lead its other $64 - p$
bits, and therefore $\Pr[ \ell ] = 2^{-\ell}$. Thus, a register of $n / m$
items holds about $\log_2( n / m )$, and the harmonic mean of the $2^{-u}$ of
the registers estimates $n$ with a relative standard error of about $1.04 /
\sqrt{m}$. The UltraLogLog of [Ertl 2024](Z-bibliography.md#ref-ertl2024)
keeps, besides the largest level $u$, whether the levels $u - 1$ and $u - 2$
were also seen. These are the top bit and the two bits below it of the set of
the levels of the register, written as a word in which the level $\ell$ is the
bit $\ell + p - 2$. One byte holds them, as $4 ( u + p - 2 )$ plus the two
bits, or 0 for an empty register. Thus, `UltraLogLog` (since 0.2.0) inserts a
hash by an or and a repacking of its register. When the register changes, lines
5 to 7 also update the martingale estimate, which we describe after the other
two:

--8<-- "generated/UltraLogLog-insertHash.pseudo.md"

The two bits cost two bits per register; however, they carry enough information
on the lower levels to reduce the relative variance of the estimate by more
than they cost. Ertl compares the sketches by the *Memory Variance Product*
(MVP), i.e., the bits of the sketch times the relative variance of its
estimate. The product is $6 \cdot 1.04^2 \approx 6.49$ for HyperLogLog with
registers of 6 bits, and $4.895$ and $4.631$ for the two estimators of
UltraLogLog below that read its registers, which therefore need about 24 and 28
per cent less space at the same error (the martingale estimator of a sketch
that is never merged, also below, reaches $3.466$). However, the registers of 4
bits of DataSketches (with a table for the few registers that overflow them)
have a product of about $4 \cdot 1.04^2 \approx 4.33$ before the table.
Appendix B compares the two both at the same precision, i.e., at the same
number $m$ of registers, and at about the same error. Since $\sqrt{0.6119 / m}$
exceeds $1.04 / \sqrt{2 m}$ by about 6 per cent, the latter pairs an
UltraLogLog of $m$ registers with a HyperLogLog of $2 m$, whose registers of 4
bits then take the same bytes, before the table.

A register holds the top three bits of the set of its levels, and the top three
bits of the union of two sets are among the top three bits of the two. Hence,
two sketches of the same precision merge register by register by the union of
their unpacked words, which gives the sketch of the union of their streams (cf.
Lemma 10.27 below). From a sketch of precision $p$ one can also obtain the one
of any precision $q < p$. With $d = p - q$, the register $j$ of precision $q$
gathers the $2^d$ registers $2^d j + k$, whose hashes carry $k$ in the $d$ bits
that follow their top $q$ bits. Their levels at the precision $q$ are those at
$p$ for $k = 0$, and one plus the number of the leading zeros of $k$ in $d$
bits for $k > 0$, whatever the other bits; one has

--8<-- "generated/UltraLogLog-downsize.pseudo.md"

--8<-- "generated/UltraLogLog-merge.pseudo.md"

<span id="lem-10-27"></span>**Lemma 10.27.** *(i) The registers of an
`UltraLogLog` depend only on the set of the distinct hashes inserted into it,
not on their order nor on their repetitions. (ii) If $A$ and $B$ have the same
precision, `A.merge( B )` gives the registers of the sketch of the union of the
two sets of hashes. (iii) `downsize( q )` gives the registers of the sketch of
precision $q$ of the same hashes, and `merge()` of a sketch of a higher
precision equals the merge of its downsizing. (iv) `insertHash()` costs $O( 1
)$ time, `merge( o )` and `downsize()` $O( 2^{p_o} )$ and $O( 2^p )$.*

*Proof.* (i) Line 4 of `insertHash()` ors one bit into the word of the levels
of the register and keeps its top three bits. Let $\tau( x )$ denote the top
three bits of a word $x$ (no relation to the constant $\tau$ below). Then
$\tau( \tau( x ) \vee y ) = \tau( x \vee y )$, since the top bit of $x \vee y$
is the higher of the top bits of $x$ and $y$. Also, each of the two bits below
it is set in $x \vee y$ only by a word whose top bit is at most two places
above it, i.e., by $\tau( x )$ when it is set in $x$. Hence, the register is
$\tau$ of the or of the bits of its hashes, an expression in which the order
and the repetitions do not matter. (ii) Line 3 of `merge()` computes $\tau(
\tau( x ) \vee \tau( y ) ) = \tau( x \vee y )$ by the identity of (i) applied
twice. (iii) A hash in the register $2^d j + k$ at precision $p$ is in the
register $j$ at precision $q$, and its $64 - q$ bits after the top $q$ are the
$d$ bits of $k$ followed by its $64 - p$ bits after the top $p$. For $k > 0$
their leading zeros are those of $k$ in $d$ bits, which give the bit of line 4
of `downsize()`. For $k = 0$ they are $d$ more than at precision $p$, which
moves the bit $z + p - 1$ to $( z + d ) + q - 1$, i.e., to the same bit (and
the last level, when the $64 - p$ bits are all 0, is the bit 63 at both
precisions). A register $k > 0$ that is not empty has seen at least one hash,
and all its hashes give that bit; hence its test of line 4 suffices, and (i)
gives the rest. Also, `merge()` of a higher precision runs the same block of
lines 3 and 4 of `downsize()` on each register. (iv) The loops are over the
registers, and `block()` scans each register of `o` once. $\square$

We analyze the estimators in the model of Poisson, where the number of the
items is itself a Poisson variable. Then the registers are independent, and
each level $\ell$ of a register is seen by a Poisson number of items of mean
$\lambda 2^{-\ell}$, with $\lambda = n / m$. We extend the model to the levels
of every integer, $\ell \le 0$ included, whose registers are never empty. A
register of largest level $u$ has then its two bits $b = ( b_1 , b_0 )$ with
probability $e^{-x} ( 1 - e^{-x} ) \beta_1 \beta_0$, where $x = \lambda
2^{-u}$. Here $\beta_1$ is $1 - e^{-2 x}$ or $e^{-2 x}$ as the level $u - 1$
was seen or not, and $\beta_0$ is $1 - e^{-4 x}$ or $e^{-4 x}$ for the level
$u - 2$. The Further Generalized Remaining Area (FGRA) estimator of Ertl, which
extends the remaining area of [Pettie and Wang
2021](Z-bibliography.md#ref-pettie2021), sums $g( u , b ) = \eta_b 2^{-\tau u}$
over the registers, with the constants $\tau = 0.8194911\ldots$ and $\eta_0 ,
\ldots , \eta_3$ that Ertl found to minimize its variance. One writes the
probabilities of the two bits as sums of the powers $e^{-c x}$, $c = 0 , 2 , 4
, 6$, of coefficients $a_0 = \eta_3$, $a_2 = \eta_1 - \eta_3$, $a_4 = \eta_2 -
\eta_3$ and $a_6 = \eta_0 - \eta_1 - \eta_2 + \eta_3$. Replacing the sum over
$u$ by the integral over $\log_2 x$, one then gets

$$
\mathrm{E}[ g ] \, \lambda^\tau \approx \xi = \frac{\Gamma( \tau )}{\ln 2}
\sum_{c \in \{ 0 , 2 , 4 , 6 \}} a_c \bigl( ( 1 + c )^{-\tau} - ( 2 + c
)^{-\tau} \bigr) , \tag{10.13}
$$

which is 1 at the constants of Ertl (they are normalized so). Similarly, the
same formula with $\eta_b^2$ and $2 \tau$ gives $\mathrm{E}[ g^2 ] \lambda^{2
\tau}$, and hence the relative variance $v = 0.4109\ldots$ of $g$; the
constructor of the constants computes both. The estimate is then $m ( m \xi / S
)^{1 / \tau}$, divided by $1 + ( 1 / \tau ) ( 1 / \tau + 1 ) v / ( 2 m )$,
i.e., by the first term of the bias that the power $-1 / \tau$ of the sum adds
by the inequality of Jensen. However, the registers of level at most 2 have not
seen some of the levels that the model assumes (the levels $\ell \le 0$, which
do not exist). They enter the sum by their conditional expectations given what
they show, in the way [Ertl 2017](Z-bibliography.md#ref-ertl2017) corrects
HyperLogLog, with $z = e^{-\lambda}$ estimated by the fraction of the empty
registers. Thus, an empty register counts as $e_0( z ) = z^{-1} \sum_{j \ge 0}
2^{\tau j} q_j ( 1 - q_j ) H( q_j )$, $q_j = z^{2^j}$, where $H$ is the sum of
the $\eta_b$ weighted by the probabilities of the two bits. A register of level
1 counts as the expectation of $g$ over its two unknown bits, which are seen
with probabilities $1 - z$ and $1 - z^2$. Similarly, one of level 2 counts as
the expectation over the bit of the level 0, which is seen with probability
$1 - z$. Note that the insertions that change a register keep the counts of
these registers, and the sum of the others, by two changes of counters and one
of the sum; hence, the estimate costs $O( 1 )$ time:

--8<-- "generated/UltraLogLog-estimateFGRA.pseudo.md"

<span id="lem-10-28"></span>**Lemma 10.28.** *In the model of Poisson with the
levels of every integer, let $S_\infty = \sum_i g( u_i , b_i )$ over the $m$
registers. (i) $\mathrm{E}[ S_\infty ] = m \lambda^{-\tau} ( \xi + \omega(
\log_2 \lambda ) )$, where $\xi$ is (10.13) and $\omega$ is a periodic function
of period 1 and mean 0. (ii) If the $z$ of `estimate()` is replaced by
$e^{-\lambda}$, the sum $S$ of its line 3 has the expectation of $S_\infty$ and
at most its variance. (iii) Under the hypothesis of (ii), the estimate of line
4 is $m \lambda ( 1 + \epsilon )^{-1 / \tau} / ( 1 + ( 1 / \tau ) ( 1 / \tau +
1 ) v / ( 2 m ) )$ with $\epsilon = S / \mathrm{E}[ S ] - 1$ of mean 0 and
variance at most $v / m$ (up to $\omega$); hence, when no register is of level
2 or less, its relative bias is $O( m^{-2} ) + O( \omega )$ and its relative
variance tends to $v / ( \tau^2 m ) = 0.6119 / m$, while otherwise its bias is
$O( 1 / m )$ and its variance at most that.*

*Proof.* (i) One has $\mathrm{E}[ S_\infty ] = m \sum_{u \in \mathbb{Z}} \sum_b
\eta_b 2^{-\tau u} \Pr[ u , b ]$, and $2^{-\tau u} = ( x / \lambda )^\tau$ with
$x = \lambda 2^{-u}$. Let $F( x ) = \sum_b \eta_b \Pr[ u , b ]$, written in
$x$. The sum over $u$ of the function $x^\tau F( x )$ at the points $\lambda
2^{-u}$ is a periodic function of $\log_2 \lambda$ whose mean is $( 1 / \ln 2 )
\int_0^\infty x^{\tau - 1} F( x ) \, dx$; furthermore, $F$ is the sum of $a_c (
e^{-( 1 + c ) x} - e^{-( 2 + c ) x} )$, whose integrals against $x^{\tau - 1}$
are $\Gamma( \tau ) ( ( 1 + c )^{-\tau} - ( 2 + c )^{-\tau} )$. (ii) In the
extended model, a register shows empty exactly when its largest level is at
most 0, which has probability $z = e^{-\lambda}$. Also, $z e_0( z )$ is the sum
of $g$ times the probability of each of the states $u = -j$, $j \ge 0$, with $x
= \lambda 2^j$, i.e., $e^{-x} = q_j$; thus, $e_0( z )$ is the conditional
expectation of $g$ given an empty register. A register of level 1 or 2 is of
the same level in the extended model, whose levels 0 and $-1$ are seen with
probabilities $1 - e^{-\lambda}$ and $1 - e^{-2 \lambda}$ independently of the
rest. Then $e_1$ and $e_2$ are the conditional expectations of $g$ given what
these registers show, while the other registers count by $g$ itself. A
conditional expectation has the mean of its variable and at most its variance,
and the registers are independent. (iii) The expansion of $( 1 + \epsilon )^{-1
/ \tau}$ to the second order gives the mean $1 + ( 1 / \tau ) ( 1 / \tau + 1 )
\mathrm{Var}( \epsilon ) / 2 + O( m^{-2} )$, which the divisor removes when the
variance is $v / m$, and the relative variance $\mathrm{Var}( \epsilon ) /
\tau^2$. By (ii) and by the independence of the registers, $\mathrm{Var}(
\epsilon ) \le v / m$. $\square$

At the constants of Ertl the amplitude of $\omega$ is about $4 \cdot 10^{-6}$
of $\xi$, far below the error of any practical $m$. The lemma does not cover
the case $z \ne e^{-\lambda}$, which is the one of the code. In fact, the
fraction of the empty registers is a noisy estimate of $e^{-\lambda}$, and its
noise may add to the variance in the range where many registers are empty. We
have therefore checked this range by experiment. In the test
`sketches.ultraloglog-estimates`, the errors of 200 streams of each size from 1
to $10^5$, at $m = 64$, 1024 and 4096, are within the tolerances stated by the
test, the small sizes included.

A second estimator maximizes the likelihood of the registers. We use again the
model of Poisson, now with the levels $1 , \ldots , L$, $L = 65 - p$ (the last
of rate $2^{1 - L}$, since it takes the hashes of $64 - p$ zeros). Each level
of each register is then seen with probability $1 - e^{-\lambda w_\ell}$
independently, where $w_\ell = 2^{-\ell}$ for $\ell < L$ and $w_L = 2^{1 - L}$.
A register shows of each level that it was seen, or that it was not, or nothing
(the levels below $u - 2$); hence, the logarithm of the likelihood is

$$
\log \mathcal{L}( \lambda ) = -\alpha \lambda + \sum_{\ell = 1}^{L}
\beta_\ell \log\bigl( 1 - e^{-\lambda w_\ell} \bigr) , \tag{10.14}
$$

where $\beta_\ell$ counts the registers that have seen the level $\ell$. In
turn, $\alpha$ sums the rates of the levels that are known not to have been
seen in a register (all the levels of an empty register, of total rate 1, those
above $u$, of total rate $2^{-u}$, and the levels $u - 1$ and $u - 2$ whose
bits are 0).

--8<-- "generated/UltraLogLog-estimateML.pseudo.md"

<span id="lem-10-29"></span>**Lemma 10.29.** *Let $B = \sum_\ell \beta_\ell >
0$, $W = \sum_\ell \beta_\ell w_\ell$ and $\alpha > 0$. Then (10.14) is
strictly concave, its derivative $f( \lambda ) = \sum_\ell \beta_\ell w_\ell /
( e^{\lambda w_\ell} - 1 ) - \alpha$ is decreasing and convex, its maximum
$\lambda^*$ lies in $[ B / ( \alpha + W / 2 ) , B / \alpha ]$, and the steps of
Newton on $f$ from $\lambda_0 = B / ( \alpha + W / 2 )$ increase monotonically
to $\lambda^*$. For $B = 0$ the maximum is at $\lambda = 0$.*

*Proof.* Each term $\log( 1 - e^{-\lambda w} )$ is strictly concave in $\lambda
> 0$, and $w / ( e^{\lambda w} - 1 )$ is decreasing and convex. The
inequalities $1 / y - 1 / 2 \le 1 / ( e^y - 1 ) \le 1 / y$ for $y > 0$ give $B
/ \lambda - W / 2 - \alpha \le f( \lambda ) \le B / \lambda - \alpha$, hence
$f( \lambda_0 ) \ge 0$ and $f( B / \alpha ) \le 0$. From a point $\lambda_k \le
\lambda^*$, where $f( \lambda_k ) \ge 0$ and $f'( \lambda_k ) < 0$, the step of
Newton $\lambda_{k + 1} = \lambda_k - f( \lambda_k ) / f'( \lambda_k )$ does
not decrease $\lambda$. By the convexity, $f( \lambda_{k + 1} ) \ge f(
\lambda_k ) + f'( \lambda_k ) ( \lambda_{k + 1} - \lambda_k ) = 0$, i.e.,
$\lambda_{k + 1} \le \lambda^*$. A monotone bounded sequence converges, and its
limit is a root of $f$. With $B = 0$, (10.14) is $-\alpha \lambda$. $\square$

The estimate by maximum likelihood is $m \lambda^*$, whose relative variance
tends to the inverse of the information of Fisher of the registers, $0.5789 /
m$ (a product of $4.631$). Its bias is of order $1 / m$, and we do not correct
it. At $m = 8$ the bias is already a few per cent, as the test
`sketches.ultraloglog-edges` records for one item at $p = 3$. Each step of
Newton costs $O( L )$ time after one pass over the registers, and the estimate
thus costs $O( m )$ time, against the $O( 1 )$ of `estimateFGRA()`.

The two estimators above read only the registers, which do not depend on the
order of the insertions (Lemma 10.27 (i)). A third one uses that order, and it
is the estimate that `estimate()` returns. The martingale estimator of [Ting
2014](Z-bibliography.md#ref-ting2014), also called the historic inverse
probability (HIP) estimator after [Cohen
2014](Z-bibliography.md#ref-cohen2014), keeps the probability $\mu$ that the
hash of an item not yet inserted changes the registers, and adds $1 / \mu$ to
the estimate $\hat{n}$ at each insertion that changes them; [Ertl
2024](Z-bibliography.md#ref-ertl2024) gives it for UltraLogLog. A new hash
falls into a given register with probability $2^{-p}$. It changes the register
when its level is one that the register records and has not seen: a level
above $u$, of total probability $2^{-u}$ (none when $u = L$), or one of the
levels $u - 1$ and $u - 2$ that exist and whose bits are 0, of probabilities
$2^{1 - u}$ and $2^{2 - u}$. The levels below $u - 2$ leave it as it is.
Hence, for a register of top level $u$ and bits $b_1$ and $b_0$ of the levels
$u - 1$ and $u - 2$,

$$
\chi( R ) = 2^{-p} \bigl( [ u < L ] \, 2^{-u} + [ u \ge 2 ] ( 1 - b_1 ) \,
2^{1 - u} + [ u \ge 3 ] ( 1 - b_0 ) \, 2^{2 - u} \bigr) , \qquad \mu =
\sum_{i = 0}^{m - 1} \chi( R[ i ] ) , \tag{10.15}
$$

with $\chi( 0 ) = 2^{-p}$ for an empty register, and an insertion that
changes the register $i$ from $R$ to $R'$ adds $1 / \mu$ to $\hat{n}$ and
then sets $\mu \gets \mu - \chi( R ) + \chi( R' )$ ([Figure
10.13](10-set.md#fig-10-13)). The tally of the registers keeps $\mu$
as the number of the empty registers and the sum of $2^{64} \chi$ over the
others. The terms of the sum are integers, since $2^{64} \chi = 2^{62 - k} ( [
k < 63 ] + 2 ( 1 - b_1 ) + 4 ( 1 - b_0 ) )$ for a register of top bit $k = u +
p - 2$ (with the terms of the levels that do not exist removed), and at $k =
63$ the factor in parentheses is even. Moreover, $\chi \le ( 7 / 8 ) 2^{-p}$
for a register that is not empty, so that the sum stays below $2^{64}$ and is
kept exactly in a word; $\mu$ is then rounded once, when it is converted to a
double. Note that the change of the tally costs two lookups and an integer
addition more than the FGRA tally alone, and the division by $\mu$ is paid only
on the changes of the registers, whose number is of the order of $m \log( n / m
)$ for $n \gg m$ distinct items.

![Figure 10.13. The registers of an `UltraLogLog` of precision $p = 2$, each a byte of its top level $u$ (stored as $u + p - 2$, here $u$) and of the bits $b_1$ and $b_0$ of the levels $u - 1$ and $u - 2$. A hash whose top 2 bits are 10 falls into $R[ 2 ]$, and its level, one plus the 2 zeros that lead its other bits, is $3 = u - 1$, which $R[ 2 ]$ had not seen: the insertion adds $1 / \mu$ to the estimate, sets $b_1$, and lowers $\mu$ by the probability $2^{-p} 2^{1 - u}$ of that level, by (10.15).](../figures/sets-ultraloglog.svg){#fig-10-13}

<span id="lem-10-30"></span>**Lemma 10.30.** *Let the hashes of the distinct
items be independent and uniform words of 64 bits. (i) The $\mu$ of
`insertHash()` is the probability that the hash of an item not yet inserted
changes the registers. (ii) For a sketch built from the empty one by insertions
alone, the estimate $\hat{n}$ of a stream of $n$ distinct items has
$\mathrm{E}[ \hat{n} ] = n$. (iii) After a `merge()` that changes the
registers, $\hat{n} - n$ is the error of `estimateFGRA()` on the merged
registers plus a sum, over the distinct items inserted later and absent from
both merged streams, of terms of conditional mean 0, uncorrelated with each
other and with that error; a merge into an empty sketch of the same precision
gives the estimate of the other sketch, and one that changes no register leaves
the estimate as it is. (iv) `insertHash()` and `estimate()` cost $O( 1 )$
time.*

*Proof.* (i) Given the registers, a new hash falls into the register $i$ with
probability $2^{-p}$, independently of its level, which is $\ell$ with
probability $2^{-\ell}$ ($2^{1 - L}$ for $\ell = L$). By the proof of Lemma
10.24 (i), the register becomes $\tau( x \vee 2^{\ell + p - 2} )$, $x$ its word
of levels, which differs from $\tau( x )$ exactly when $\ell$ exceeds its top
level $u$ or is $u - 1$ or $u - 2$ with its bit 0. The sum of these
probabilities is $\chi( R[ i ] )$ (all of $\ell$ for an empty register), and
the events of the different registers are disjoint. (ii) Let $D_k$ be what the
$k$-th distinct item adds to $\hat{n}$; the repetitions of an item change no
register (Lemma 10.27 (i)) and add 0. Its hash is independent of the registers
before it, which determine $\mu$; by (i) it adds $1 / \mu$ with probability
$\mu$ and 0 otherwise. Hence $\mathrm{E}[ D_k \mid \text{the registers} ] = 1$
when $\mu > 0$, while $\mu = 0$ forbids any change, and hence any division.
Thus $\mathrm{E}[ \hat{n} ] = \sum_k \mathrm{E}[ D_k ] = n$. (iii) The merge
sets $\hat{n}$ to `estimateFGRA()` of the registers of the union. An item of
either merged stream is already in them and changes nothing, while an item
absent from both adds $D_k$ with $\mathrm{E}[ D_k - 1 \mid \text{the past} ] =
0$, as in (ii); differences of a martingale are uncorrelated with each other
and with what is known when they begin. If this sketch was empty, its registers
become those of the other one, and the estimate of the other one is that of its
stream. If no register changes, the estimate is the one that the insertions of
the items of the other stream, none of which changes a register, would have
left. (iv) Lines 5 to 7 of `insertHash()` and the lookups of the tally are a
constant number of operations, and `estimate()` returns a member. $\square$

The relative variance of $\hat{n}$ tends to $( 5 / 8 ) \ln 2 / m \approx 0.4332
/ m$ for a sketch built by insertions only, i.e., a product of $8 \cdot ( 5 / 8
) \ln 2 \approx 3.466$, which [Ertl 2024](Z-bibliography.md#ref-ertl2024)
derives (Lemma 18 of his paper) and which we do not prove here. This is 25 per
cent less than the $4.631$ of maximum likelihood. Ertl also remarks that the
martingale estimator is optimal for a sketch that is never merged, after
[Pettie et al. 2021](Z-bibliography.md#ref-pettie2021b); however, it cannot be
computed from the registers, which is why a merge falls back to the FGRA
estimate. After a merge, by (iii), the variance of $\hat{n}$ is that of the
FGRA estimate at the merge plus that of the martingale over the later items. In
the model of Poisson the latter grows as $0.4332 ( n^2 - n_0^2 ) / m$ from
$n_0$ to $n$ distinct items, and the sum is therefore at most the $0.6119 n^2 /
m$ of the FGRA estimate at the end. Furthermore, the estimate is written to the
files with the registers ([§23.7](23-external.md#sec-23-7)), while a sketch
read from a file of the first version, which lacks it, restarts from the FGRA
estimate as after a merge. In the test `sketches.ultraloglog-estimates`, the
martingale estimate is checked with the other two over the same streams. The
benchmark `hashing` sets the sketch against the HyperLogLog of DataSketches on
the build, the estimate and the merge, at the same number of registers and at
about the same error ([§B.7](B-benchmarks.md#sec-B-7)); its ratios go in [Table
10.4](10-set.md#tab-10-4), empty until the campaign.

<span id="tab-10-4"></span>**Table 10.4.** The time of the HyperLogLog of
DataSketches (its fastest form of registers) divided by that of
`UltraLogLog` (above 1 when the sketch of ADS is faster) in the cases of the
sketches of distinct items of `hashing`, at the largest size of the
campaign, as `bench/plots.py` writes it.

| Case | `datasketches::hll_sketch` |
|---|---|
| build | |
| estimate | |
| merge | |

```cpp
// declarations of <ADS/set/UltraLogLog.h>
template< class T , class H = DefaultHash< T > >
class UltraLogLog
{
 public:
 explicit UltraLogLog( unsigned p = 12 , H h = detail::fixedHash< H >() );
 void insert( const T & x );
 void insertHash( std::uint64_t h );
 void merge( const UltraLogLog & o );
 UltraLogLog downsize( unsigned q ) const;
 double estimate( void ) const;
 double estimateFGRA( void ) const;
 double estimateML( void ) const;
 double relativeStandardError(
   UltraLogLogEstimator e = UltraLogLogEstimator::martingale ) const;
 void clear( void );
 bool empty( void ) const;
 unsigned precision( void ) const;
 const std::vector< std::uint8_t > & state( void ) const;
 bool operator==( const UltraLogLog & o ) const;
 };
```

### 10.12.2 Frequencies: the Count-Min and the Count sketch {#sec-10-12-2}

The Count-Min sketch of [Cormode and Muthukrishnan
2005](Z-bibliography.md#ref-cormode2005) (`CountMinSketch`, since 0.2.0) keeps
$d$ rows of $w$ counters, and an item adds its count to one counter per row,
chosen by a hash of the row. Since the counters of an item are also raised by
the other items that fall on them, each one overestimates the frequency $f_x$
of the item, and the least of them is the estimate. The Count sketch of
[Charikar et al. 2004](Z-bibliography.md#ref-charikar2004) (`CountSketch`,
since 0.2.0) adds instead $\pm c$, by a random sign of the row, and the other
items cancel in expectation. It estimates $f_x$ by the median of the $d$ signed
counters, with an error relative to the norm $\| f \|_2$ instead of $N = \| f
\|_1$ (much smaller on flat streams, and close to it on skewed ones, at the
price of the counters of any sign). The conservative update of [Estan and
Varghese 2002](Z-bibliography.md#ref-estan2002) raises each counter of an item
only up to the new estimate. Furthermore, the $d$ counters of an item come from
one hash $h$ by the double hashing of [Kirsch and Mitzenmacher
2006](Z-bibliography.md#ref-kirsch2006). In particular, the row $i$ takes $g_i
= h + i h'$ modulo $2^{64}$, with $h'$ an odd hash of $h$, and its counter is
the high half of $g_i w$ on 128 bits (the reduction of [Lemire
2019](Z-bibliography.md#ref-lemire2019)); the sign of the Count sketch is the
top bit of the low half.

--8<-- "generated/CountMinSketch-insertHash.pseudo.md"

--8<-- "generated/CountMinSketch-CountSketch-insertHash.pseudo.md"

<span id="lem-10-31"></span>**Lemma 10.31.** *Let $f$ be the frequencies of the
stream and $N = \sum_x f_x$. (i) The plain and the conservative estimates of
`CountMinSketch` are at least $f_x$, and each counter of the conservative
update is at most the same counter of the plain one. (ii) If the counters of an
item in the $d$ rows are independent and each is uniform and pairwise
independent of those of the other items, then with $w = \lceil e / \varepsilon
\rceil$ and $d = \lceil \ln( 1 / \delta ) \rceil$ (the shape of `forError()`)
the estimate exceeds $f_x + \varepsilon N$ with probability at most $\delta$,
for either update. (iii) Under the same hypotheses, with the signs uniform and
pairwise independent, each row of `CountSketch` gives $f_x$ in expectation,
with a variance of at most $\sum_{y \ne x} f_y^2 / w$, and the median of $d$
rows differs from $f_x$ by more than $\sqrt{3 / w} \, \| f \|_2$ with
probability at most $e^{-d / 18}$. (iv) The merge of two plain Count-Min
sketches, or of two Count sketches, gives the counters of the sketch of the
concatenation of their streams; that of two conservative ones gives counters
between the frequencies and the plain counters of the concatenation.*

*Proof.* (i) By induction on the insertions: a plain counter is the sum of the
counts of the items that fall on it, and that of $x$ is among them. In the
conservative update of $x$ by $c$ (line 4), $e = \min_i C[ i ][ j_i ] + c$ is
at least the old $f_x$ plus $c$ by the induction. Each counter of $x$ then
becomes at least $e$, while the counters of the other items do not decrease.
Also, $e \le C[ i ][ j_i ] + c$ for each row $i$, and hence a conservative
counter grows by at most the $c$ by which the plain one grows. (ii) The excess
of the counter of a row is the sum of the counts of the other items on it,
whose expectation is at most $N / w \le \varepsilon N / e$. By the inequality
of Markov it exceeds $\varepsilon N$ with probability at most $1 / e$, and the
least of $d$ independent rows does so with probability at most $e^{-d} \le
\delta$; (i) extends the bound to the conservative update. (iii) The error of a
row is $\sum_{y \ne x} s( x ) s( y ) f_y [ j( y ) = j( x ) ]$, of mean 0 by the
signs, and its variance is $\sum_{y \ne x} f_y^2 / w$ by the pairwise
independence. By the inequality of Chebyshev, a row errs by more than $\sqrt{3
/ w} \, \| f \|_2$ with probability at most $1 / 3$. The median errs only if
half of the rows do, which by the inequality of Hoeffding has probability at
most $e^{-2 d ( 1 / 2 - 1 / 3 )^2} = e^{-d / 18}$. (iv) The plain and the
signed counters are sums of the counts (signed in the Count sketch), and the
sum of two such sums is the sum over the concatenation. For the conservative
update, (i) bounds each sketch, and the bounds add. $\square$

Note that the double hashing gives rows that are pairwise distinct with high
probability, but not independent ones. Hence, the lemma holds for it only in
the measure in which its counters behave as independent ones (which [Kirsch and
Mitzenmacher 2006](Z-bibliography.md#ref-kirsch2006) show for the filters of
Bloom). In the library, the tests `sketches.count-min` and
`sketches.count-sketch` check the bounds of (ii) and (iii) on a stream of a
Zipf law. The Count sketch also estimates the second moment $\| f \|_2^2$
(`secondMoment()`) by the median over the rows of the sums of the squares of
their counters. Each of these sums is the estimator of Alon, Matias and Szegedy
with the signs of the row.

```cpp
// declarations of <ADS/set/CountMinSketch.h>
template< class T , class C = std::uint64_t , class H = DefaultHash< T > >
class CountMinSketch
{
 public:
 CountMinSketch( std::size_t w , std::size_t d ,
                 CountMinUpdate u = CountMinUpdate::plain ,
                 H h = detail::fixedHash< H >() );
 static CountMinSketch
 forError( double epsilon , double delta ,
           CountMinUpdate u = CountMinUpdate::plain ,
           H h = detail::fixedHash< H >() );
 void insert( const T & x , C c = 1 );
 void insertHash( std::uint64_t h , C c = 1 );
 C estimate( const T & x ) const;
 C estimateHash( std::uint64_t h ) const;
 void merge( const CountMinSketch & o );
 C total( void ) const;
 std::size_t width( void ) const;
 std::size_t depth( void ) const;
 CountMinUpdate update( void ) const;
 double errorBound( void ) const;
 void clear( void );
 bool empty( void ) const;
 };
```

```cpp
// declarations of <ADS/set/CountMinSketch.h>
template< class T , class C = std::int64_t , class H = DefaultHash< T > >
class CountSketch
{
 public:
 CountSketch( std::size_t w , std::size_t d ,
              H h = detail::fixedHash< H >() );
 void insert( const T & x , C c = 1 );
 void insertHash( std::uint64_t h , C c = 1 );
 double estimate( const T & x ) const;
 double estimateHash( std::uint64_t h ) const;
 double secondMoment( void ) const;
 void merge( const CountSketch & o );
 std::size_t width( void ) const;
 std::size_t depth( void ) const;
 void clear( void );
 };
```

### 10.12.3 Similarity: minwise hashing by one permutation {#sec-10-12-3}

The minwise hashing of [Broder 1997](Z-bibliography.md#ref-broder1997)
estimates the similarity of Jaccard $J = | A \cap B | / | A \cup B |$ of two
sets by the fraction of $K$ independent hashes whose least values over the two
sets agree, since each of them agrees with probability $J$. Its cost is $K$
hashes per item. The hashing by one permutation of [Li et al.
2012](Z-bibliography.md#ref-li2012) cuts the range of one hash into $K$ bins
and keeps the least value of each bin, at one hash per item. However, a set of
fewer items than about $K \ln K$ usually leaves some bins empty, and an empty
bin has no value to compare. The optimal densification of [Shrivastava
2017](Z-bibliography.md#ref-shrivastava2017) fills each empty bin $i$ with the
value of the first nonempty bin of a sequence $\pi( i , 1 ) , \pi( i , 2 ) ,
\ldots$ of random bins, the same for all the sets of a seed. In
`MinHashSketch` (since 0.2.0), the bin of a hash $h$ is the high half of $h K$
on 128 bits, and its value is the top 63 bits of the low half; an empty bin
holds $2^{64} - 1$, which no value equals. It keeps the raw bins, which merge
by their least values, and densifies them only in `signature()`.

--8<-- "generated/MinHashSketch-insertHash.pseudo.md"

--8<-- "generated/MinHashSketch-signature.pseudo.md"

<span id="lem-10-32"></span>**Lemma 10.32.** *(i) The bins of a `MinHashSketch`
depend only on the set of the distinct hashes inserted, and `A.merge( B )`
gives the bins of the sketch of $A \cup B$. (ii) Let the bins and the values of
the distinct items be independent and uniform, let the sequences $\pi$ be
independent of them, and let no two items of $A \cup B$ have the same value.
Then for each place $i$ the signatures of two nonempty sets $A$ and $B$ of the
same seed agree with probability exactly $J$. (iii) `insertHash()` costs $O( 1
)$ time, `merge()` $O( K )$, and `signature()` $O( K + E K / F )$ expected time
for $E$ empty and $F$ nonempty bins.*

*Proof.* (i) A bin holds the least of the values of the hashes that fall into
it (line 3 of `insertHash()`), and the least of a union is the least of the two
least values. (ii) Let $j_0 = i$ and $j_a = \pi( i , a )$, and let $t$ be the
first index for which the bin $j_t$ is nonempty in $A \cup B$, which exists
since the sets are not empty. The bins $j_0 , \ldots , j_{t - 1}$ are empty in
both sets. Let $y$ be the item of $A \cup B$ of least value in the bin $j_t$.
If $y \in A \cap B$, the bin $j_t$ is nonempty in both sets with the value of
$y$ in both, and both signatures take it at the place $i$. If $y \in A
\setminus B$, $A$ takes the value of $y$, and $B$ takes the value of another
item (from $j_t$ or a later bin), which differs by the hypothesis; likewise for
$y \in B \setminus A$. By the symmetry of the uniform hashes among the items of
$A \cup B$, given the bins of the union and the sequence, $y$ is uniform over
$A \cup B$, and it lies in $A \cap B$ with probability $J$. (iii) Each probe of
an empty bin finds a nonempty one with probability $F / K$, and hence the
densification of an empty bin takes $K / F$ probes in expectation. $\square$

Two distinct items of 63 random bits have the same value with probability
$2^{-63}$, and the hypothesis of (ii) fails with probability at most $| A \cup
B |^2 / 2^{64}$. Of course, when many bins are empty the variance of the
estimate is somewhat larger than that of $K$ independent minima, $J ( 1 - J ) /
K$, since these bins copy their values from few nonempty ones. [Shrivastava
2017](Z-bibliography.md#ref-shrivastava2017) shows that his choice of
independent bins keeps it below that of the earlier densifications, which
borrow from the next nonempty bin in a fixed direction. The test
`sketches.minhash-jaccard` checks the mean of 300 estimates against $J$ for
sets of 20 to $10^4$ items, and their spread against $J ( 1 - J ) / K$ at
$10^4$ items.

```cpp
// declarations of <ADS/set/MinHashSketch.h>
template< class T , class H = DefaultHash< T > >
class MinHashSketch
{
 public:
 static constexpr std::uint64_t kEmpty = ~std::uint64_t( 0 );
 explicit MinHashSketch( std::size_t K = 256 , std::uint64_t seed = 0 ,
                         H h = detail::fixedHash< H >() );
 void insert( const T & x );
 void insertHash( std::uint64_t h );
 void merge( const MinHashSketch & o );
 std::vector< std::uint64_t > signature( void ) const;
 double jaccard( const MinHashSketch & o ) const;
 std::size_t bins( void ) const;
 std::size_t filled( void ) const;
 bool empty( void ) const;
 const std::vector< std::uint64_t > & state( void ) const;
 void clear( void );
 };
```

### 10.12.4 Parallel construction {#sec-10-12-4}

A sketch whose merge gives the sketch of the concatenation of two streams may
be built in parallel by cutting the stream into blocks, filling one copy of the
empty sketch per block, and merging the copies. `parallelSketch()` (since
0.2.0) does so on the blocks of `parallelReduce()`
([§25.6](25-parallel.md#sec-25-6)), which depend only on the number of the
items and on the grain:

--8<-- "generated/ParallelSketch-parallelSketch.pseudo.md"

<span id="lem-10-33"></span>**Lemma 10.33.** *For `UltraLogLog`, for
`CountMinSketch` with the plain update, for `CountSketch` and for
`MinHashSketch`, `parallelSketch()` returns the sketch that the insertions of
the items in their order make, register by register, on every executor.*

*Proof.* The merge of these sketches is the union, the sum or the least value,
counter by counter (cf. Lemmas 10.27, 10.31 and 10.32), and these operations
are associative and commutative. $\square$

A conservative Count-Min sketch built in parallel gets counters between the
frequencies and those of the plain update (cf. Lemma 10.31 (iv)). Hence, it
keeps the bound of the plain update, although its counters may differ from
those of the sequential sketch. A randomized sketch with a method `reseed()`
gets in each block a copy reseeded by the index of its first item, since
copies of one generator would flip the same coins on all the blocks.

```cpp
// declarations of <ADS/parallel/ParallelSketch.h>
template< Executor E , std::random_access_iterator I , class S >
 requires MergeableSketch< S , I >
S parallelSketch( E & ex , I first , I last , const S & s ,
                  std::size_t grain = kGrain );
```

```cpp
ADS::UltraLogLog< std::uint64_t > U( 12 );
ADS::CountMinSketch< std::uint64_t > C( 2719 , 5 );
ADS::MinHashSketch< std::uint64_t > A( 256 ) , B( 256 );
for( std::uint64_t i = 0 ; i < 100000 ; ++i ) {
 U.insert( i );
 C.insert( i % 1000 );
 A.insert( i );
 B.insert( i + 50000 );
 }
const double distinct = U.estimate();  // about 100000
const auto often = C.estimate( 7 );    // at least 100
const double J = A.jaccard( B );       // about 1 / 3
( void )distinct;
( void )often;
( void )J;
```

## 10.13 Discussion and references {#sec-10-13}

The realizations of [§10.2](10-set.md#sec-10-2) to [§10.4](10-set.md#sec-10-4),
with their exercises, are those of chapter 8 of [Montresor
2025](Z-bibliography.md#ref-montresor2025). The Roaring bitmaps are due to
[Chambi et al. 2016](Z-bibliography.md#ref-chambi2016), and their library is
described by [Lemire et al. 2018](Z-bibliography.md#ref-lemire2018). The
intersections of sorted sequences follow chapter 6 of [Ferragina
2023](Z-bibliography.md#ref-ferragina2023); the experiments of [Sanders and
Transier 2007](Z-bibliography.md#ref-sanders2007) and of [Barbay et al.
2009](Z-bibliography.md#ref-barbay2009) find the lookup by buckets best up to
lists of similar length, and the two-level skipping better than the mutual
partition for all but the most unequal lists, whose recursion costs more than
its bound suggests. The adaptive algorithms of [Demaine et al.
2000](Z-bibliography.md#ref-demaine2000) extend the galloping to $k$ lists, and
[Ding and König 2011](Z-bibliography.md#ref-ding2011) replace the buckets by
bitmaps of a word. The lower bound on the space of the filters is that of
[Carter et al. 1978](Z-bibliography.md#ref-carter1978); the filter of [Bloom
1970](Z-bibliography.md#ref-bloom1970) and its variants are surveyed by [Broder
and Mitzenmacher 2004](Z-bibliography.md#ref-broder2004), and chapter 8 of
[Ferragina 2023](Z-bibliography.md#ref-ferragina2023) has their analysis. The
quotient filters of [Bender et al. 2012](Z-bibliography.md#ref-bender2012),
counting in [Pandey et al. 2017](Z-bibliography.md#ref-pandey2017b) and in
blocks of a line in [Pandey et al. 2021](Z-bibliography.md#ref-pandey2021vqf),
are the dynamic filters of fingerprints of [§10.9](10-set.md#sec-10-9) that
also count, merge and grow. A comparison of the realizations, of the
intersections and of the filters with the best implementations available
(CRoaring, the libraries of the filters of their authors, among them cqf, vqf
and Memento) belongs to the
campaign of Appendix B; we give no number here.

The sketches of [§10.12](10-set.md#sec-10-12) and their analyses are surveyed
by [Cormode and Yi 2020](Z-bibliography.md#ref-cormode2020). The HyperLogLog of
[Flajolet et al. 2007](Z-bibliography.md#ref-flajolet2007) has many engineered
descendants, among which the sketch of DataSketches ([Apache
DataSketches](Z-bibliography.md#ref-datasketches)), with registers of 4 bits
and a table of the few registers that overflow them, and the UltraLogLog of
[Ertl 2024](Z-bibliography.md#ref-ertl2024), whose reference implementation is
the library hash4j, in Java. Furthermore, the SetSketch of [Ertl
2021](Z-bibliography.md#ref-ertl2021), which the library does not have, fills
the gap between the minwise hashing and HyperLogLog: its registers estimate
both the cardinality of a set and the joint quantities of two sets, at a space
between theirs. In turn, the theta sketches of DataSketches estimate the
similarity of Jaccard, and the unions, the intersections and the differences of
sets, from the least hashes of each set below a threshold. The comparison of
the sketches with those of DataSketches (its HyperLogLog, theta and Count-Min
sketches) and with a plain HyperLogLog belongs to Appendix B. There, the
UltraLogLog of hash4j enters by the error that [Ertl
2024](Z-bibliography.md#ref-ertl2024) reports, since it does not run in the
same process.

The filters of [§10.7](10-set.md#sec-10-7) to
[§10.11](10-set.md#sec-10-11) and the sketches of
[§10.12](10-set.md#sec-10-12) are persistent
([§23.7](23-external.md#sec-23-7)). Thus a filter built once on the keys of
a database may be written by `store()` and opened by `restoreMapped()`,
with its blocks, buckets, lines and fingerprints viewed in the mapping;
the seed of its hash function is in the file. However, a filter on
`std::hash` (the default of the filters of Bloom of
[§10.7](10-set.md#sec-10-7)) is readable only by a program on the same
standard library, since the values of `std::hash` depend on its
implementation. Those on `FastHash` are read in the same way on any
machine.

## 10.14 Exercises {#sec-10-14}

Each exercise names the test of the library that solves it (run it with
`ctest -R <name>`).

1. Realize the SET on a boolean vector, with the operations of two sets in
   $\Theta( N )$ time. Test: `ch08.sec8.1.boolean`.
2. Keep the boolean vector in words of 64 bits, and make the scans and the
   operations of two sets go a word at a time, counting the size of the
   result in the same pass. Test: `ordered.bool-set-words`.
3. Realize the SET on an unsorted list, and compute the intersection and
   the union of two such sets in $O( n m )$ time. Tests:
   `ch08.sec8.2.unsorted-list`, `ch08.ex8.1`, `ch08.ex8.2`.
4. Realize the SET on a sorted list, and compute the union and the
   difference of two such sets by a merge in $O( n + m )$ time. Tests:
   `ch08.sec8.3.sorted-list`, `ch08.ex8.3`, `ch08.ex8.4`.
5. Compute the symmetric difference of two sets in each realization. Test:
   `ch08.ex8.5`.
6. Realize the SET on a hash table and on a Red-Black tree, and bound the
   cost of their operations of two sets. Tests: `ch08.sec8.4.hash`,
   `ch08.sec8.5.tree`, `ch08.ex8.6`, `ch08.ex8.7`.
7. Realize a set whose iteration follows the order of insertion, with each
   operation in $O( 1 )$ expected time. Test: `ch08.ex8.9`.
8. Realize a multiset on a hash table, with a counter per item. Test:
   `ch08.ex8.10`.
9. Make each dictionary of the library a USet, and each ordered one an
   SSet, of Morin through one adaptor, and check it against `std::set`.
   Test: `ods_trees.ods1.2.dictionary-sets`.
10. Realize the sorted set of Morin on a list of blocks of $b \pm 1$ items
   indexed by a skip list, in the space of $n + O( n / b + b )$ items
   ([Morin 2013, exercise 4.13](Z-bibliography.md#ref-morin-cpp)). Test:
   `ods_trees.ods-ex4.13.sesset`.
11. Realize the compressed bitmaps of Roaring, with the conversions between
   arrays and bitmaps at 4096 items, `rank()` and `select()`. Test:
   `ordered.roaring-bitmap`.
12. Intersect two sorted lists by the merge, the binary searches, the
    mutual partition, the doubling and the two-level storage, and check the
    numbers of comparisons against the bounds. Tests:
    `pearls_io.ch6.intersection-example`,
    `pearls_io.ch6.intersection-random`.
13. Intersect two lists by the permuted buckets of Sanders and Transier,
    and on the disk by the two-level storage. Tests:
    `pearls_io.ch6.permuted-buckets`, `pearls_io.ch6.intersection-ios`.
14. Intersect two sorted lists with no branch, by blocks of 8 items and
    through a window of 64 items. Test: `ordered.vector-intersection`.
15. Build the filter of Bloom and check its false positives against
    (10.5), and its places $h_1 + i h_2 \bmod m$. Tests:
    `pearls_hashing.bloom-analysis`, `taocp.bloom-filter`,
    `taocp.bloom-probes`.
16. Estimate the multiplicities of a multiset by a spectral filter, and
    intersect two sets on two machines by sending a filter. Tests:
    `pearls_hashing.spectral-bloom`, `pearls_hashing.bloom-intersection`.
17. Build the blocked filter of Bloom and compare its false positives with
    (10.6). Test: `hashing.blocked-bloom`.
18. Build the cuckoo filter, with insertions by evictions and removals, and
    measure its largest load. Test: `hashing.cuckoo-filter`.
19. Build the prefix filter, with its pocket dictionaries and its spare.
    Test: `hashing.prefix-filter`.
20. Build the binary fuse filter by peeling and the Ribbon filter by
    banding, and check that their false positives are about $2^{-b}$.
    Tests: `hashing.binary-fuse`, `hashing.ribbon-filter`.
21. Build the range filter Grafite, and check its bound on correlated
    queries, where the bucketing filter fails. Tests:
    `hashing.grafite-filter`, `hashing.bucketing-filter`.
22. Build UltraLogLog, merge two sketches into the sketch of the union, and
    downsize a sketch into the one of a lower precision, register by
    register. Tests: `sketches.ultraloglog-merge`,
    `sketches.ultraloglog-edges`.
23. Estimate the distinct items by the martingale estimator, by the FGRA
    estimator and by maximum likelihood, and check their errors over many
    streams against $\sqrt{ 0.4332 / m }$, $\sqrt{ 0.6119 / m }$ and
    $\sqrt{ 0.5789 / m }$; then restart the martingale by a merge and check
    it on the items inserted after it. Tests:
    `sketches.ultraloglog-estimates`, `sketches.ultraloglog-merge`.
24. Estimate the frequencies of a stream of a Zipf law by the Count-Min
    sketch, with the plain and the conservative update, and by the Count
    sketch, and check the bounds of Lemma 10.31. Tests: `sketches.count-min`,
    `sketches.count-sketch`.
25. Estimate the similarity of Jaccard by the minwise hashing of one
    permutation with the optimal densification, and check that the estimate
    has no bias on sets with many empty bins. Tests:
    `sketches.minhash-jaccard`, `sketches.minhash-edges`.
26. Build the sketches of a stream in parallel by the merges of the sketches
    of its blocks, equal to the sequential ones. Test:
    `sketches.parallel-sketch`.
