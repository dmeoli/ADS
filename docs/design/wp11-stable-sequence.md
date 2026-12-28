<!-- Design note of WP11 of the ADS plan, not part of the manual: the
     structure, the invariants, the bounds and the interface of
     RankedList, SegmentedVector and KeptTree. Chapter 2 of the manual
     (section 2.18) holds the lemmas and their proofs. -->

# A stable sequence and a segmented vector

Three structures, written against the needs of a framework that keeps the
dynamic objects of a model in lists (whose elements must not move, since
other objects hold pointers to them) and of a best-first search that keeps
its tree of nodes in a store indexed by 32 bits.

## 1. `RankedList`: the treap by rank with parent links

`sequence/RankedList.h`, set `advanced`.

### Why not the other structures

`std::list` has stable addresses, splices in O(1) and O(n) for the rank of
an element; `TieredVector` (and every array of blocks) moves its items and
has no stable handle; a list of blocks indexed by a Fenwick tree over the
block sizes was rejected because its count update costs O(log B), a split
O(B) (the Fenwick tree is append-only), and `at()` and `rankOf()` O(b)
inside a block. The implicit treap of `TreapList` (section 2.15 of the
manual) has O(log n) expected time for `at()`, insertion, removal, split and
join, but its nodes are reached only from the root (owned by `unique_ptr`,
iterated by a stack of the path), so that a pointer to a node gives neither
its rank nor its neighbours. `RankedList` is that treap with a parent link in
each node, the nodes taken from an allocator (by default the shared
`ConcurrentPoolResource`), and the face of `std::list`. `TreapList` stays as
it is: an index-only user does not pay the 8 bytes and the writes of the
parent links.

### Representation

A node is the block

    struct Links { Links * left , * right , * parent;
                   std::uint64_t priority; std::size_t s; };
    struct Node { Links l; alignas( T ) std::byte item[ sizeof( T ) ]; };

i.e., 40 bytes of links on a 64-bit machine, then the item; `Node` is a
standard-layout class whatever `T` is, so that the node of an item is found
from the address of the item by `offsetof` (`iteratorOf( p )`). The list
holds a header `Links` (no item), whose left child is the root; the parent
of the root is the header, and the header has no parent. `end()` is the
header, and an iterator is a `Links *`: it stays valid until its element is
erased, across insertions, erasures of other elements, every splice (also
into another list) and every operation that relinks (`sort()`, `merge()`,
`reverse()`, `unique()`, `remove_if()`).

Invariants (checked in O(n) at the level 3 by `valid()`): (I1) symmetric
order = order of the sequence; (I2) heap order: no child has a priority
above its parent's; (I3) `s` of each node = 1 + sizes of its children;
(I4) `x->left->parent == x`, `x->right->parent == x`, the root's parent the
header, the header's left the root.

### Operations and bounds

With priorities drawn independently by `SplitMix64`, the treap is a random
binary search tree on the ranks (Lemma 8.34 of the manual), whose depth is
O(log n) expected (Lemma 8.35); a node kept across a splice keeps its
priority, still independent of the operations, so the bound survives
splices between lists.

| operation                              | cost (expected)         |
|----------------------------------------|-------------------------|
| `++it`, `--it`                         | O(1) amortized over a full scan, O(log n) one step |
| `rankOf( it )`                         | O(log n): the climb from the node, adding the left sizes passed on the right |
| `nth( i )`, `at( i )`                  | O(log n): the descent by sizes |
| `insert( pos , v )`, `emplace`, `push_*` | O(log n): the leaf next to `pos`, fewer than 2 rotations, sizes +1 up the path |
| `erase( pos )`, `pop_*`                | O(log n): fewer than 2 rotations down, sizes -1 up the path |
| `splice( pos , o )`                    | O(log n + log m): split at `rankOf( pos )`, two joins |
| `splice( pos , o , it )`               | O(log n + log m): unlink, link |
| `splice( pos , o , f , l )`            | O(log n + log m): two splits of `o`, a join of `o`, a split and two joins here; the count of the range from the two ranks, not by a walk |
| `insert( pos , first , last )`         | O(k + log n): a treap of the k items built in O(k), then split and join |
| `erase( S )` (a set of k iterators)    | O(k log n) if k log2 n < n, else O(n + k log k): the ranks sorted, one pass, the survivors relinked |
| `remove_if`, `unique`, `reverse`       | O(n): one pass, the survivors relinked |
| `sort`, `merge`                        | O(n log n), O(n + m): the nodes sorted or merged as pointers, relinked |

Linear relinking (`build()`): the nodes in sequence order are linked into
the unique treap with their priorities by the stack construction of the
Cartesian tree (Vuillemin 1980), O(n), sizes set when a node is popped
(its right subtree is then complete). No node moves, no item is copied, and
the priorities are those the nodes had, so (I2) and the expected bounds hold
after it.

`splice( pos , o , f , l )`, with r1 = rank of f, r2 = rank of l in `o`:
`o` is split at r2 and at r1, giving A, M, B; `o` becomes join(A, B); if
`&o == this` the rank of `pos` is read after that; then this list is split
at it into C, D and becomes join(join(C, M), D). Each split and join walks
one path (split) or two spines (join), O(log n) expected.

Allocation: the nodes come from `A` rebound to `Node`; the default
`PoolAllocator< T , ConcurrentPoolResource<> >` uses the shared
`global()` pool, which takes concurrent allocations from several threads
(lists built in parallel) and frees a node from any thread, returning it to
the heap of the thread that made it. A list itself is not thread-safe.

Exception safety: insertions are strong (the node is allocated and the item
constructed before any link changes); `sort()`, `merge()`, `remove_if()`,
`unique()` call the comparator or predicate on the old structure and relink
only after the last call, so a throw leaves the list as it was.

### Interface

The members of `std::list` (C++20): constructors from an allocator, a count,
a range, an initializer list; copy and move; `assign`, `get_allocator`,
`front`, `back`, the iterators and reverse iterators, `empty`, `size`,
`max_size`, `clear`, `insert` (4 forms), `emplace`, `erase` (2 forms),
`push_back`, `emplace_back`, `pop_back`, `push_front`, `emplace_front`,
`pop_front`, `resize`, `swap`, `merge`, the three `splice` (with the
rvalue overloads), `remove`, `remove_if`, `reverse`, `unique`, `sort`;
`==` and `<=>`. In addition: `at( i )`, `nth( i )`, `rankOf( it )`,
`iteratorOf( const T * )`, `erase( std::span< const const_iterator > )`,
the seed of the priorities in the constructor, `nodeBytes()` (the bytes of
a node, 40 + the item, padded).

## 2. `SegmentedVector`: fixed segments, 32-bit handles, tombstones

`sequence/SegmentedVector.h`, set `advanced`.

The slots are in segments of 2^K items (K a template parameter, default
10), allocated by `A` and never moved; a directory of segment pointers
grows as a `std::vector` of pointers, so growth copies 8 bytes per segment,
never an item, and the peak of a growth is one segment, not a second copy of
the whole array (no reallocation peak). A handle is the `std::uint32_t`
`segment << K | slot`, valid until the item is erased or the vector
compacted. `erase( h )` destroys the item and sets a bit of the tombstone
bitmap of its segment (one word per 64 slots); `emplace()` reuses the last
tombstone (a stack of free handles), `emplace_back()` always appends.
`compact( f )` moves the live items down to the lowest slots, in order,
calling `f( old , new )` for each item that moves, frees the segments left
empty and clears the tombstones: O(slots) time, no extra memory but the
remap the caller keeps. Iteration skips the tombstones by the bitmaps
(`std::countr_zero` on the live words). Invariants: `live + tombstones ==
slots`, the bitmap and the free stack agree.

| operation                | cost |
|--------------------------|------|
| `operator[]( h )`, `alive( h )` | O(1): a shift, a mask, two loads |
| `emplace_back`, `emplace`| O(1) (amortized for the directory) |
| `erase( h )`             | O(1) |
| `compact( f )`           | O(slots) |
| iteration                | O(slots / 64 + live) |

## 3. `KeptTree`: a tree kept over the segmented vector

`tree/KeptTree.h`, set `advanced`.

The nodes of a search tree, each with a value and a bound, kept in a
`SegmentedVector` of records {value, bound, parent, first child, next
sibling, previous sibling} with 32-bit indices (`kNone` = 2^32 - 1);
`prune( h )` erases a whole subtree (tombstones), unlinking it from its
parent in O(1) and then visiting it, O(size of the subtree); a parent that
loses its last child becomes a leaf again. The leaves are also indexed by
(bound, handle) in a `BPlusTree`, so that `leaves( lo , hi )` gives the
leaves with bound in [lo, hi] in bound order in O(log n + k), and
`visit( keep , f )` walks the tree top-down and skips the subtree of every
node whose record `keep` rejects (a monotone test: if a node is rejected,
so are its descendants), costing O(1 + the nodes visited). `compact()`
compacts the store and renumbers the links and the index through the remap.
Invariants: every link is to a live record, the parent of each child is the
node, the leaf index holds exactly the live childless nodes.
