# The tests

The tests of ADS are the programs of this folder, listed in
[`tests.txt`](tests.txt) with their source and run by `ctest` or by `make
test` (section 1.10.2 of the manual); appendix A.6 of the manual describes
how they are written. The folder [`genmc`](genmc) holds, apart, the
harnesses in C that the model checker GenMC verifies (`genmc/run.sh`, the
job `genmc` of the workflow; appendix A.10 of the manual). This page
tells, for each section of the textbook of A. Montresor and for the other
sources, which header realizes it and which tests check it.

## Where each test comes from

Each header and each test cites the section, the example or the exercise of
the book that it implements, and [`test/tests.txt`](tests.txt) lists
the tests with their source. The solutions of the exercises are in the
tests, one function per exercise. Each implementation is checked on the
example of the book, on its edge cases and (where an enumeration is
possible) on random instances against the enumeration. The license of the
book (CC BY-NC 4.0) does not allow its text in a repository under a license
that permits commercial use. Hence, ADS cites the book as the source of the
abstract data types and of each algorithm, without reproducing it. The
pseudocode of the comments and of the manual, like their prose, is written
anew from the code of ADS, and is therefore no translation of the book.

| Chapter | Section | What | Header | Tests |
|---|---|---|---|---|
| [1](https://algoritmicamente.it/materiali/libro/capitoli/cap01.pdf) | 1.2 | minimum, binary search | [`search/Minimum.h`](../include/ADS/search/Minimum.h), [`search/BinarySearch.h`](../include/ADS/search/BinarySearch.h) | `ch01.sec1.2.*` |
| | 1.4 | multiplication of Ahmes | [`numeric/BinaryInteger.h`](../include/ADS/numeric/BinaryInteger.h) | `ch01.sec1.4.ahmes` |
| [2](https://algoritmicamente.it/materiali/libro/capitoli/cap02.pdf) | 2.6 | sum and products of binary integers, Karatsuba | [`numeric/BinaryInteger.h`](../include/ADS/numeric/BinaryInteger.h) | `ch02.sec2.6.*` |
| | 2.7 | Selection, Insertion, Merge, Counting Sort, lower bound | [`sort/`](../include/ADS/sort) | `ch02.sec2.7.*` |
| | 2.9 | solutions of the recurrences (Teoremi 2.2–2.5) | [`algorithm/MasterTheorem.h`](../include/ADS/algorithm/MasterTheorem.h) | `ch02.sec2.9.recurrences` |
| [3](https://algoritmicamente.it/materiali/libro/capitoli/cap03.pdf) | 3.2 | SEQUENCE, SET, DICTIONARY | [`ADT.h`](../include/ADS/ADT.h) | `ch03.*` |
| [4](https://algoritmicamente.it/materiali/libro/capitoli/cap04.pdf) | 4.1 | LIST, bidirectional circular with sentinel | [`sequence/List.h`](../include/ADS/sequence/List.h) | `ch04.spec.List` |
| | 4.2 | sequence on a vector that doubles | [`sequence/ArraySequence.h`](../include/ADS/sequence/ArraySequence.h) | `ch04.spec.ArraySequence`, `ch04.sec4.2.doubling` |
| | 4.2.1 | binary counter, amortized analysis | [`algorithm/BinaryCounter.h`](../include/ADS/algorithm/BinaryCounter.h) | `ch04.sec4.2.1.counter` |
| | 4.3 | STACK, QUEUE | [`ADT.h`](../include/ADS/ADT.h) | |
| | 4.3.1 | stack simulated with a sequence | [`stack/SequenceStack.h`](../include/ADS/stack/SequenceStack.h) | `ch04.sec4.3.1.stack-on-list` |
| | 4.3.2 | stack on a vector | [`stack/ArrayStack.h`](../include/ADS/stack/ArrayStack.h) | `ch04.spec.ArrayStack` |
| | 4.3.3 | queue on a circular vector | [`queue/ArrayQueue.h`](../include/ADS/queue/ArrayQueue.h) | `ch04.spec.ArrayQueue` |
| | 4.4 | towers of Hanoi, recursive and iterative | [`algorithm/Hanoi.h`](../include/ADS/algorithm/Hanoi.h) | `ch04.sec4.4.hanoi` |
| | 4.6 | exercises 4.1–4.11; the singly linked list of 4.6 and the linked queue of 4.10 | [`test/ch04.cpp`](ch04.cpp), [`sequence/SinglyList.h`](../include/ADS/sequence/SinglyList.h), [`queue/LinkedQueue.h`](../include/ADS/queue/LinkedQueue.h) | `ch04.ex4.*` |
| [5](https://algoritmicamente.it/materiali/libro/capitoli/cap05.pdf) | 5.1, 5.3 | ordered TREE, parent/first child/sibling | [`tree/Tree.h`](../include/ADS/tree/Tree.h) | `ch05.spec.Tree` |
| | 5.2 | previsit, postvisit, invisit, by levels | [`tree/Tree.h`](../include/ADS/tree/Tree.h) | `ch05.sec5.2.visits` |
| | 5.4 | vector of parents | [`tree/ParentTree.h`](../include/ADS/tree/ParentTree.h) | `ch05.sec5.4.parents` |
| | 5.5 | binary TREE and its visits, ordered tree as binary | [`tree/BinaryTree.h`](../include/ADS/tree/BinaryTree.h) | `ch05.spec.BinaryTree`, `ch05.sec5.5.*` |
| | 5.6 | complete d-ary tree in a vector | [`tree/BinaryTree.h`](../include/ADS/tree/BinaryTree.h) | `ch05.sec5.6.dary` |
| | 5.8 | exercises 5.1–5.13 | [`test/ch05.cpp`](ch05.cpp) | `ch05.ex5.*` |
| [6](https://algoritmicamente.it/materiali/libro/capitoli/cap06.pdf) | 6.1 | binary search tree (ABR), DICTIONARY | [`tree/SearchTree.h`](../include/ADS/tree/SearchTree.h) | `ch06.sec6.1.*` |
| | 6.2 | Red-Black tree, Teoremi 6.1–6.3 | [`tree/SearchTree.h`](../include/ADS/tree/SearchTree.h) | `ch06.spec.RedBlackTree`, `ch06.sec6.2.*` |
| | 6.3 | B+-tree, insertion, search, interval | [`tree/BPlusTree.h`](../include/ADS/tree/BPlusTree.h) | `ch06.sec6.3.*` |
| | 6.4 | exercises 6.1–6.10 | [`test/ch06.cpp`](ch06.cpp) | `ch06.ex6.*` |
| [7](https://algoritmicamente.it/materiali/libro/capitoli/cap07.pdf) | 7 | table with direct access | [`dictionary/DirectTable.h`](../include/ADS/dictionary/DirectTable.h) | `ch07.sec7.direct-access` |
| | 7.1 | extraction, XOR, division, multiplication, middle square | [`dictionary/HashFunctions.h`](../include/ADS/dictionary/HashFunctions.h) | `ch07.sec7.1.*` |
| | 7.2 | lists of overflow, open addressing, deleted places | [`dictionary/ChainedHashTable.h`](../include/ADS/dictionary/ChainedHashTable.h), [`dictionary/OpenHashTable.h`](../include/ADS/dictionary/OpenHashTable.h) | `ch07.sec7.2.*` |
| | 7.3 | I(α) and S(α) measured against the formulas | [`dictionary/OpenHashTable.h`](../include/ADS/dictionary/OpenHashTable.h) | `ch07.sec7.3.complexity` |
| | 7.4 | restructuring, amortized cost | [`dictionary/TableSize.h`](../include/ADS/dictionary/TableSize.h) | `ch07.sec7.4.restructure` |
| | – | exercises 7.1–7.10 | [`test/ch07.cpp`](ch07.cpp) | `ch07.ex7.*` |
| [8](https://algoritmicamente.it/materiali/libro/capitoli/cap08.pdf) | 8.1 | SET on a boolean vector | [`set/BoolSet.h`](../include/ADS/set/BoolSet.h) | `ch08.sec8.1.boolean` |
| | 8.2 | SET on an unsorted list | [`set/ListSet.h`](../include/ADS/set/ListSet.h) | `ch08.sec8.2.unsorted-list` |
| | 8.3 | SET on a sorted list, operations by merging | [`set/SortedListSet.h`](../include/ADS/set/SortedListSet.h) | `ch08.sec8.3.sorted-list` |
| | 8.4 | SET on hash tables | [`set/DictionarySet.h`](../include/ADS/set/DictionarySet.h), [`set/SetOperations.h`](../include/ADS/set/SetOperations.h) | `ch08.sec8.4.hash` |
| | 8.5 | SET on Red-Black trees | [`set/DictionarySet.h`](../include/ADS/set/DictionarySet.h) | `ch08.sec8.5.tree` |
| | 8.7 | exercises 8.1–8.10, LinkedHashSet, multiset | [`set/LinkedHashSet.h`](../include/ADS/set/LinkedHashSet.h), [`set/HashMultiset.h`](../include/ADS/set/HashMultiset.h), [`test/ch08.cpp`](ch08.cpp) | `ch08.ex8.*` |
| [9](https://algoritmicamente.it/materiali/libro/capitoli/cap09.pdf) | 9.1 | definitions, the case of the duke McPollock | [`test/ch09.cpp`](ch09.cpp) | `ch09.sec9.1.*` |
| | 9.2, 9.4 | GRAPH, lists and vectors of adjacency | [`graph/Graph.h`](../include/ADS/graph/Graph.h), [`graph/ListGraph.h`](../include/ADS/graph/ListGraph.h), [`graph/ArrayGraph.h`](../include/ADS/graph/ArrayGraph.h) | `ch09.spec.ListGraph`, `ch09.sec9.3.matrices` |
| | 9.3 | adjacency matrix, incidence matrix | [`graph/MatrixGraph.h`](../include/ADS/graph/MatrixGraph.h) | `ch09.spec.MatrixGraph`, `ch09.sec9.3.matrices` |
| | 9.5 | bfs, distances, dfs, components, dfs schema, cycles, topological order, strong components | [`graph/Visit.h`](../include/ADS/graph/Visit.h), [`graph/StrongComponents.h`](../include/ADS/graph/StrongComponents.h) | `ch09.sec9.5.*` |
| | 9.7 | exercises 9.1–9.11 | [`test/ch09.cpp`](ch09.cpp) | `ch09.ex9.*` |
| [10](https://algoritmicamente.it/materiali/libro/capitoli/cap10.pdf) | 10.1 | PRIORITYQUEUE on a d-ary heap, on lists, on a Red-Black tree | [`priority/`](../include/ADS/priority) | `ch10.spec.*PriorityQueue`, `ch10.sec10.1.3.heap` |
| | 10.1.4 | heapBuild(), heapsort() | [`sort/Heapsort.h`](../include/ADS/sort/Heapsort.h) | `ch10.sec10.1.4.heapsort` |
| | 10.2 | MFSET on a forest (rank, compression of the paths) and on lists, incremental components | [`mfset/`](../include/ADS/mfset) | `ch10.sec10.2.*` |
| | 10.4 | exercises 10.1–10.9 | [`test/ch10.cpp`](ch10.cpp) | `ch10.ex10.*` |
| [11](https://algoritmicamente.it/materiali/libro/capitoli/cap11.pdf) | 11.1–11.2 | shortest paths, theorem of Bellman, the prototype | [`graph/ShortestPaths.h`](../include/ADS/graph/ShortestPaths.h) | `ch11.sec11.1.bellman`, `ch11.sec11.2.prototype` |
| | 11.3–11.5 | Dijkstra, Johnson, Fredman-Tarjan on a Fibonacci heap | [`graph/ShortestPaths.h`](../include/ADS/graph/ShortestPaths.h), [`priority/FibonacciHeapPriorityQueue.h`](../include/ADS/priority/FibonacciHeapPriorityQueue.h) | `ch11.sec11.3.dijkstra`, `ch11.dijkstra-hot-path`, `ch11.sec11.5.fibonacci` |
| | 11.6–11.8 | Bellman-Ford-Moore, the stack, Pape-D'Esopo on a dequeue | [`graph/ShortestPaths.h`](../include/ADS/graph/ShortestPaths.h), [`queue/Dequeue.h`](../include/ADS/queue/Dequeue.h) | `ch11.sec11.6.*`, `ch11.sec11.7.stack`, `ch11.sec11.8.pape` |
| | 11.10 | exercises 11.1–11.10 | [`test/ch11.cpp`](ch11.cpp) | `ch11.ex11.*` |
| [12](https://algoritmicamente.it/materiali/libro/capitoli/cap12.pdf) | 12.1 | search by interpolation | [`search/InterpolationSearch.h`](../include/ADS/search/InterpolationSearch.h) | `ch12.sec12.1.interpolation` |
| | 12.2 | Quicksort, its improvements, on lists | [`sort/QuickSort.h`](../include/ADS/sort/QuickSort.h) | `ch12.sec12.2.*` |
| | 12.3 | products of polynomials, Karatsuba | [`numeric/Polynomial.h`](../include/ADS/numeric/Polynomial.h) | `ch12.sec12.3.polynomials` |
| | 12.4 | Strassen | [`numeric/Matrix.h`](../include/ADS/numeric/Matrix.h) | `ch12.sec12.4.strassen` |
| | 12.6 | exercises 12.1–12.13 | [`test/ch12.cpp`](ch12.cpp) | `ch12.ex12.*` |
| [13](https://algoritmicamente.it/materiali/libro/capitoli/cap13.pdf) | 13 | binomial coefficients, Fibonacci | [`numeric/Combinatorics.h`](../include/ADS/numeric/Combinatorics.h) | `ch13.sec13.binomial`, `ch13.sec13.4.fibonacci` |
| | 13.1 | approximate string matching, edit distance | [`string/ApproximateMatching.h`](../include/ADS/string/ApproximateMatching.h) | `ch13.sec13.1.matching` |
| | 13.2 | weighted independent intervals | [`optimization/WeightedIntervals.h`](../include/ADS/optimization/WeightedIntervals.h) | `ch13.sec13.2.intervals` |
| | 13.3 | chain of matrices | [`numeric/MatrixChain.h`](../include/ADS/numeric/MatrixChain.h) | `ch13.sec13.3.matrix-chain` |
| | 13.5 | Floyd-Warshall, insertion of an edge | [`graph/AllPairsShortestPaths.h`](../include/ADS/graph/AllPairsShortestPaths.h) | `ch13.sec13.5.floyd-warshall` |
| | 13.6 | knapsack, by a table and by memoization | [`optimization/Knapsack.h`](../include/ADS/optimization/Knapsack.h) | `ch13.sec13.6.knapsack` |
| | 13.7 | LCS, diff, longest common substring, alignments | [`string/`](../include/ADS/string) | `ch13.sec13.7.lcs` |
| | 13.8 | exercises 13.1–13.13 | [`test/ch13.cpp`](ch13.cpp), [`algorithm/Subsequences.h`](../include/ADS/algorithm/Subsequences.h) | `ch13.ex13.*` |
| [14](https://algoritmicamente.it/materiali/libro/capitoli/cap14.pdf) | 14 | change with coins | [`optimization/CoinChange.h`](../include/ADS/optimization/CoinChange.h) | `ch14.sec14.change` |
| | 14.1 | real knapsack | [`optimization/FractionalKnapsack.h`](../include/ADS/optimization/FractionalKnapsack.h) | `ch14.sec14.1.real-knapsack` |
| | 14.2 | independent set of intervals, coloring, towers | [`optimization/Intervals.h`](../include/ADS/optimization/Intervals.h) | `ch14.sec14.2.intervals` |
| | 14.3 | Kruskal and Prim, Theorem 14.1 | [`graph/MinimumSpanningTree.h`](../include/ADS/graph/MinimumSpanningTree.h) | `ch14.sec14.3.*` |
| | 14.4 | code of Huffman | [`string/Huffman.h`](../include/ADS/string/Huffman.h) | `ch14.sec14.4.huffman` |
| | 14.5 | exercises 14.1–14.10, Shortest Job First | [`test/ch14.cpp`](ch14.cpp), [`optimization/ShortestJobFirst.h`](../include/ADS/optimization/ShortestJobFirst.h) | `ch14.ex14.*` |
| [15](https://algoritmicamente.it/materiali/libro/capitoli/cap15.pdf) | 15 | local search of the minimum spanning tree | [`test/ch15.cpp`](ch15.cpp) | `ch15.sec15.local-search` |
| | 15.1 | Shell Sort, four sequences of gaps | [`sort/ShellSort.h`](../include/ADS/sort/ShellSort.h) | `ch15.sec15.1.*` |
| | 15.2 | maximum flow (Ford-Fulkerson, Edmonds-Karp, Dinic, and the push-relabel of Goldberg and Tarjan beyond the book), from the flow there is after any change of the capacities, minimum cut, circulations | [`graph/MaxFlow.h`](../include/ADS/graph/MaxFlow.h), [`graph/PushRelabel.h`](../include/ADS/graph/PushRelabel.h) | `ch15.sec15.2.max-flow` |
| | 15.4 | exercises 15.1–15.10, Eulerian cycle | [`test/ch15.cpp`](ch15.cpp), [`graph/EulerianCycle.h`](../include/ADS/graph/EulerianCycle.h) | `ch15.ex15.*` |
| [16](https://algoritmicamente.it/materiali/libro/capitoli/cap16.pdf) | 16.1 | convex hull, O(n³) and Graham | [`geometry/ConvexHull.h`](../include/ADS/geometry/ConvexHull.h) | `ch16.sec16.1.*` |
| | 16.2 | enumeration: subsets, permutations, derangements, subset sum | [`backtrack/Enumeration.h`](../include/ADS/backtrack/Enumeration.h) | `ch16.sec16.2.subsets` |
| | 16.3 | Sudoku | [`backtrack/Sudoku.h`](../include/ADS/backtrack/Sudoku.h) | `ch16.sec16.3.sudoku` |
| | 16.4 | exercises 16.1–16.8, n queens, tour of the knight, anagrams | [`backtrack/`](../include/ADS/backtrack), [`test/ch16.cpp`](ch16.cpp) | `ch16.ex16.*` |
| [17](https://algoritmicamente.it/materiali/libro/capitoli/cap17.pdf) | 17 | Monte Carlo: null polynomial, Freivalds, half-satisfiability | [`algorithm/MonteCarlo.h`](../include/ADS/algorithm/MonteCarlo.h) | `ch17.sec17.monte-carlo`, `ch17.ex17.4`, `ch17.ex17.5` |
| | 17.1 | selection of Hoare, median of medians | [`search/Selection.h`](../include/ADS/search/Selection.h) | `ch17.sec17.1.selection` |
| | 17.2 | Euclid, powers, Miller-Rabin, primality on 64 bits | [`numeric/NumberTheory.h`](../include/ADS/numeric/NumberTheory.h) | `ch17.sec17.2.primality`, `ch17.ex17.1`–`ex17.3` |
| | 17.3 | RSA | [`numeric/RSA.h`](../include/ADS/numeric/RSA.h) | `ch17.sec17.3.rsa` |
| [18](https://algoritmicamente.it/materiali/libro/capitoli/cap18.pdf) | 18 | the problems in NP, certificates and enumerations | [`complexity/Problems.h`](../include/ADS/complexity/Problems.h), [`complexity/Domino.h`](../include/ADS/complexity/Domino.h) | `ch18.sec18.examples` |
| | 18.2–18.3 | nondeterminism simulated by enumeration | [`complexity/Nondeterminism.h`](../include/ADS/complexity/Nondeterminism.h) | `ch18.sec18.2.nondeterminism` |
| | 18.5–18.7 | reductions, linear tiling in P, Teoremi 18.2–18.9 | [`complexity/Reductions.h`](../include/ADS/complexity/Reductions.h) | `ch18.sec18.5.*`, `ch18.sec18.7.*` |
| | 18.9 | exercises 18.1–18.16 | [`test/ch18.cpp`](ch18.cpp) | `ch18.ex18.*` |
| [19](https://algoritmicamente.it/materiali/libro/capitoli/cap19.pdf) | 19.1 | pseudopolynomial algorithms, scheduling | [`intractable/Pseudopolynomial.h`](../include/ADS/intractable/Pseudopolynomial.h) | `ch19.sec19.1.subset-sum` |
| | 19.2 | approximation: ff, ffd, triangular salesman, apSubsetSum | [`intractable/Approximation.h`](../include/ADS/intractable/Approximation.h) | `ch19.sec19.2.*` |
| | 19.3 | branch-&-bound: bbTsp, 1-tree, Little, clique, knapsack | [`intractable/BranchAndBound.h`](../include/ADS/intractable/BranchAndBound.h) | `ch19.sec19.3.bb-tsp` |
| | 19.4 | heuristics: greedyTsp, min-max-greedy, local search | [`intractable/Heuristics.h`](../include/ADS/intractable/Heuristics.h) | `ch19.sec19.4.*` |
| | 19.5 | the fifteen puzzle | [`intractable/FifteenPuzzle.h`](../include/ADS/intractable/FifteenPuzzle.h) | `ch19.sec19.5.fifteen` |
| | 19.6 | exercises 19.1–19.19 | [`test/ch19.cpp`](ch19.cpp) | `ch19.ex19.*` |
| Conclusion | Tab. 19.1 | easy twins of NP-hard problems, interval graphs | [`complexity/EasyCases.h`](../include/ADS/complexity/EasyCases.h) | `conclusion.*` |

## Beyond the book

Several structures and algorithms that the book does not describe, but
that a course on the subject usually covers (e.g., the realizations with
cursors, the parenthesized lists of trees, the general schemes of the
techniques), are written on the same classes and tested in
[`test/beyond.cpp`](beyond.cpp).

| What | Header | Test |
|---|---|---|
| binary tree in a positional vector | [`tree/ArrayBinaryTree.h`](../include/ADS/tree/ArrayBinaryTree.h) | `beyond.array-binary-tree` |
| binary and ordered trees with cursors | [`tree/CursorBinaryTree.h`](../include/ADS/tree/CursorBinaryTree.h), [`tree/CursorTree.h`](../include/ADS/tree/CursorTree.h) | `beyond.cursor-*` |
| ordered tree in a vector in preorder | [`tree/PreorderArrayTree.h`](../include/ADS/tree/PreorderArrayTree.h) | `beyond.preorder-array-tree` |
| heap on a binary tree with pointers | [`priority/LinkedHeapPriorityQueue.h`](../include/ADS/priority/LinkedHeapPriorityQueue.h) | `beyond.linked-heap` |
| graph of node objects with pointers | [`graph/PointerGraph.h`](../include/ADS/graph/PointerGraph.h) | `beyond.pointer-graph` |
| graph whose arcs are the keys of one compressed packed memory array (F-Graph) | [`graph/PackedGraph.h`](../include/ADS/graph/PackedGraph.h) | `engineered_graph.packed-graph` |
| k stacks in one vector | [`stack/MultiStack.h`](../include/ADS/stack/MultiStack.h) | `beyond.multistack` |
| search, order, bubble and natural merge sort on sequences | [`sequence/SequenceAlgorithms.h`](../include/ADS/sequence/SequenceAlgorithms.h) | `beyond.sequence-*` |
| palindromes and sorting with a stack | [`stack/StackAlgorithms.h`](../include/ADS/stack/StackAlgorithms.h) | `beyond.stack-algorithms` |
| naive and Knuth-Morris-Pratt string matching | [`string/StringMatching.h`](../include/ADS/string/StringMatching.h) | `beyond.string-matching` |
| exercises on lists, strings, trees and arrays | [`test/beyond.cpp`](beyond.cpp) | `beyond.*-exercises`, `beyond.even-odd-strings` |
| list with cursors in a shared space with a free list | [`sequence/CursorList.h`](../include/ADS/sequence/CursorList.h) | `beyond.cursor-list`, `ch04.spec.CursorList` |
| range of C++ over any sequence | [`sequence/SequenceRange.h`](../include/ADS/sequence/SequenceRange.h) | `beyond.sequence-range` |
| search with the place of insertion and sublists of a sorted sequence | [`sequence/SequenceAlgorithms.h`](../include/ADS/sequence/SequenceAlgorithms.h) | `beyond.sorted-list` |
| postfix expressions, infix to postfix (shunting-yard) | [`stack/Expressions.h`](../include/ADS/stack/Expressions.h) | `beyond.postfix` |
| queue with no duplicates, positive items of a queue | [`queue/UniqueQueue.h`](../include/ADS/queue/UniqueQueue.h), [`queue/QueueAlgorithms.h`](../include/ADS/queue/QueueAlgorithms.h) | `beyond.queue-algorithms` |
| dictionary on a sorted vector, pseudo-random inspection | [`dictionary/SortedArrayDictionary.h`](../include/ADS/dictionary/SortedArrayDictionary.h), [`dictionary/OpenHashTable.h`](../include/ADS/dictionary/OpenHashTable.h) | `beyond.sorted-array-dictionary`, `beyond.hashing` |
| decision tree of the binary search | [`search/BinarySearch.h`](../include/ADS/search/BinarySearch.h) | `beyond.decision-tree` |
| trees as parenthesized lists, tree of an expression, tree with lists of children | [`tree/BinaryTree.h`](../include/ADS/tree/BinaryTree.h), [`tree/ExpressionTree.h`](../include/ADS/tree/ExpressionTree.h), [`tree/ChildListTree.h`](../include/ADS/tree/ChildListTree.h) | `beyond.list-forms`, `beyond.expression-tree`, `beyond.child-list-tree` |
| union by size in the MFSET | [`mfset/MFSet.h`](../include/ADS/mfset/MFSet.h) | `contract_mfset.mfset` |
| general visit of a graph, unilateral connection | [`graph/Visit.h`](../include/ADS/graph/Visit.h) | `beyond.generic-visit`, `beyond.unilateral-incidence` |
| general schemes of the techniques (enumeration, backtracking, greedy, divide et impera) | [`algorithm/Paradigms.h`](../include/ADS/algorithm/Paradigms.h) | `beyond.paradigms` |
| Knuth's strong failure function, Hibbard's gaps, sentinels, minimum and maximum together | [`string/StringMatching.h`](../include/ADS/string/StringMatching.h), [`sort/`](../include/ADS/sort), [`search/Minimum.h`](../include/ADS/search/Minimum.h) | `beyond.kmp-strong`, `beyond.slide-sorts` |
| greedy and backtracking knapsack, eight puzzle by breadth and depth | [`intractable/BranchAndBound.h`](../include/ADS/intractable/BranchAndBound.h), [`intractable/FifteenPuzzle.h`](../include/ADS/intractable/FifteenPuzzle.h) | `beyond.knapsack-heuristics`, `beyond.eight-puzzle` |

## From The Art of Computer Programming

ADS also has the structures and the algorithms of Knuth's *The Art of
Computer Programming* that the book leaves out, from volumes 1, 2, 3, 4A and
4B, with a few relatives from the later literature. They are tested in
[`test/taocp.cpp`](taocp.cpp) against the standard library, against a
slower method that is obviously correct (the definition of the transform,
the enumeration of the subsets, the backtrack of chapter 16) and against the
counts and the bounds of their analysis.

| What | Header | Test |
|---|---|---|
| Fibonacci search and uniform binary search (6.2.1) | [`search/KnuthSearches.h`](../include/ADS/search/KnuthSearches.h) | `taocp.knuth-searches` |
| AVL tree (6.2.3) and B-tree with removal (6.2.4) | [`tree/AVLTree.h`](../include/ADS/tree/AVLTree.h), [`tree/BTree.h`](../include/ADS/tree/BTree.h) | `taocp.balanced-trees` |
| skip list, treap, splay tree | [`dictionary/SkipList.h`](../include/ADS/dictionary/SkipList.h), [`tree/Treap.h`](../include/ADS/tree/Treap.h), [`tree/SplayTree.h`](../include/ADS/tree/SplayTree.h) | `taocp.balanced-trees` |
| trie and compact trie (Patricia) (6.3) | [`dictionary/Trie.h`](../include/ADS/dictionary/Trie.h) | `taocp.tries` |
| coalesced hashing with a cellar and Brent's double hashing (6.4) | [`dictionary/KnuthHashing.h`](../include/ADS/dictionary/KnuthHashing.h) | `taocp.knuth-hashing` |
| binary and list insertion, address calculation, radix exchange, tournament sort, Ford-Johnson merge insertion (5.2, 5.3.1) | [`sort/KnuthSorts.h`](../include/ADS/sort/KnuthSorts.h) | `taocp.knuth-sorts` |
| replacement selection and polyphase merge (5.4) | [`sort/ExternalSort.h`](../include/ADS/sort/ExternalSort.h) | `taocp.external-sort` |
| threaded binary tree (2.3.1) | [`tree/ThreadedTree.h`](../include/ADS/tree/ThreadedTree.h) | `taocp.threaded-tree` |
| boundary-tag allocator with first, best and next fit, buddy system (2.5) | [`memory/Allocators.h`](../include/ADS/memory/Allocators.h) | `taocp.allocators` |
| heap of cells with the marking of Deutsch, Schorr and Waite (2.3.5) | [`memory/CellHeap.h`](../include/ADS/memory/CellHeap.h) | `taocp.cell-heap` |
| sparse matrix on orthogonal lists, pivot step (2.2.6) | [`numeric/SparseMatrix.h`](../include/ADS/numeric/SparseMatrix.h) | `taocp.sparse-matrix` |
| broadword tricks: sideways sum, ruler, Gray code, Gosper, Morton code (7.1.3) | [`combinatorial/Bitwise.h`](../include/ADS/combinatorial/Bitwise.h) | `taocp.bitwise` |
| tuples, permutations, combinations, partitions, nested parentheses, with the Gray orders (7.2.1) | [`combinatorial/Generation.h`](../include/ADS/combinatorial/Generation.h) | `taocp.generation` |
| linear congruential generators, chi-square, Kolmogorov-Smirnov, serial and spectral tests, shuffling and sampling (3.2-3.4) | [`numeric/RandomNumbers.h`](../include/ADS/numeric/RandomNumbers.h) | `taocp.random-numbers` |
| integers of any length: Algorithms A, S, M and D, Karatsuba and the NTT, the conversions of 4.4, the gcd of Lehmer, or GMP where it is found (4.3, 4.4, 4.5.2) | [`numeric/BigInteger.h`](../include/ADS/numeric/BigInteger.h) | `taocp.big-integer*` |
| exact rationals (4.5.1) | [`numeric/Rational.h`](../include/ADS/numeric/Rational.h) | `taocp.rational` |
| exact cover by dancing links, Algorithm X (7.2.2.1) | [`backtrack/DancingLinks.h`](../include/ADS/backtrack/DancingLinks.h) | `taocp.dancing-links` |
| SAT by DPLL and by conflict-driven clause learning (7.2.2.2) | [`backtrack/SatSolvers.h`](../include/ADS/backtrack/SatSolvers.h) | `taocp.sat-solvers` |

## From Ferragina's algorithm engineering

The algorithms of P. Ferragina's *Pearls of Algorithm Engineering*, from the
maximum sub-array sum to the compressed data structures, are in ADS as well.
Beside the algorithms of its chapter, each header gives the variants of the
later literature (e.g., SA-IS beside the skew algorithm, or the sampled
select of the practical libraries beside Clark's scheme). Their tests, in
`test/pearls_*.cpp`, check them against brute force, against the standard
library and against the examples of the notes, with their numbers. A class
simulates the two-level memory of chapters 3 to 6 and counts the reads and
the writes of blocks, and therefore the tests can check the bounds on the
I/Os that those chapters prove.

| What | Headers | Tests |
|---|---|---|
| maximum sub-array sum, with lengths in a range and maximum density (2) | [`algorithm/MaximumSegments.h`](../include/ADS/algorithm/MaximumSegments.h) | `pearls_io.ch2.*` |
| random sampling, on disk and on streams, Vitter's skips (3) | [`numeric/RandomSampling.h`](../include/ADS/numeric/RandomSampling.h) | `pearls_io.ch3.*` |
| list ranking by pointer jumping and independent sets, in memory and on disk (4) | [`external/ListRanking.h`](../include/ADS/external/ListRanking.h) | `pearls_io.ch4.*` |
| two-level memory, binary and multiway mergesort, distribution sort, loser tree, I/O lower bounds, the quicksort with the three-way partition, the dual-pivot quicksort (5) | [`external/`](../include/ADS/external), [`priority/LoserTree.h`](../include/ADS/priority/LoserTree.h), [`sort/EngineeredQuickSorts.h`](../include/ADS/sort/EngineeredQuickSorts.h) | `pearls_io.ch5.*`, `sorting.engineered-quicksorts` |
| sorted set intersection: merge, binary search, mutual partition, doubling, two-level (6) | [`set/SortedIntersection.h`](../include/ADS/set/SortedIntersection.h) | `pearls_io.ch6.*` |
| multikey quicksort of strings (7) | [`sort/MultikeyQuickSort.h`](../include/ADS/sort/MultikeyQuickSort.h) | `sorting.radix-sorts` |
| universal hashing, d-left, FKS, minimal ordered perfect hashing, cuckoo hashing, Bloom filter and its variants (8) | [`dictionary/`](../include/ADS/dictionary), [`set/BloomFilter.h`](../include/ADS/set/BloomFilter.h), [`set/BloomVariants.h`](../include/ADS/set/BloomVariants.h) | `pearls_hashing.*`, `taocp.bloom-filter` |
| prefix search, front coding, Patricia trie, two-level dictionary (9) | [`string/PrefixSearch.h`](../include/ADS/string/PrefixSearch.h), [`string/FrontCoding.h`](../include/ADS/string/FrontCoding.h), [`dictionary/PatriciaTrie.h`](../include/ADS/dictionary/PatriciaTrie.h) | `pearls_hashing.*` |
| suffix arrays (six constructions), LCP, range minimum queries, suffix trees and their applications (10) | [`string/SuffixArray.h`](../include/ADS/string/SuffixArray.h), [`string/SuffixTree.h`](../include/ADS/string/SuffixTree.h), [`search/RangeMinimum.h`](../include/ADS/search/RangeMinimum.h) | `pearls_suffix.*` |
| integer codes: gamma, delta, Rice, Golomb, PForDelta, variable-byte, (s,c)-dense, interpolative, Elias-Fano (11) | [`compression/IntegerCodes.h`](../include/ADS/compression/IntegerCodes.h), [`succinct/EliasFano.h`](../include/ADS/succinct/EliasFano.h) | `pearls_succinct.*` |
| canonical Huffman, arithmetic coding, PPM (12), LZ77, LZSS, LZ78, LZW (13), Burrows-Wheeler, bzip, FM-index (14) | [`compression/`](../include/ADS/compression) | `pearls_compression.*` |
| bit vectors with rank and select, succinct trees (Jacobson, LOUDS, balanced parentheses) and graphs (k2-tree, Boldi-Vigna) (15) | [`succinct/`](../include/ADS/succinct) | `pearls_succinct.*` |

## The exercises and the exams of the course

Beyond the exercises of the book, the tests cover the material of the course
on which the book is based: the chapter collections, the thematic
collections, more than 80 exams from 2011 to 2026 with their official
solutions, the exercise sessions and the laboratory projects. Each problem
is implemented after its official solution and checked on the examples of
its statement. In addition, it is checked on random instances against an
independent oracle (brute force, a simpler algorithm, the standard library),
which usually exposes the slips of the official solutions. In such a case,
the test implements the correct version and shows the counterexample. All
these tests are in `test/exam_*.cpp`, one program per theme (e.g.,
backtracking, dynamic programming, flows) or per source, and the name of a
test gives the problem and the date of its exam.
