# ads-python

The structures of [ADS](https://github.com/dmeoli/ADS), a header-only C++20
library of algorithms and data structures, from Python: an extension module
`ads`, on nanobind, with the structures that NumPy, SciPy and NetworkX lack
(static graphs and their sequential and parallel algorithms, sparse
matrices, succinct structures, Roaring bitmaps, filters, indexed heaps, and
a dynamic graph that reports its changes), and `nx-ads`, a backend of
NetworkX that runs the algorithms of ADS behind its functions.

## Installation

The wheels of Linux (x86_64 and aarch64), macOS (arm64 and x86_64) and
Windows (x86_64 and ARM64), for CPython 3.12 and later, are attached to each
[release of ADS](https://github.com/dmeoli/ADS/releases), and `pip install
<wheel>` installs the package with no compiler; it depends on NumPy only
(`ads-python[networkx]` adds NetworkX). From a clone of the repository,
`pip install python/` builds it with the compiler of the system.

## Use

```python
import ads
import numpy as np

offsets = np.array([0, 2, 3, 4, 4], dtype=np.int32)
heads = np.array([1, 2, 3, 3], dtype=np.int32)
weights = np.array([1.0, 4.0, 2.0, 1.0])
g = ads.static_graph(offsets, heads, weights, layout="interleaved")
g.store("g.ads")                                    # once
h = ads.InterleavedStaticGraph.restore_mapped("g.ads")  # O(1), no copy
d, parent = ads.shortest_paths(h, 0)                # [0, 1, 4, 3]
```

and, with NetworkX 3,

```python
import networkx as nx

G = nx.grid_2d_graph(30, 30)
d = nx.single_source_dijkstra_path_length(G, (0, 0), backend="ads")
```

The examples `examples/structures.py` and `examples/networkx_backend.py`
show the rest, and section C.22 of the [manual of
ADS](https://dmeoli.github.io/ADS/manual/latest/chapters/C-libraries.html#sec-C-22)
describes the package: what it binds and why, the views of NumPy over the
memory of a structure, the files opened in place, the GIL, the checks of the
arguments, and what the backend of NetworkX runs and what it leaves to
NetworkX.

## License

Boost Software License, version 1.0, as ADS.
