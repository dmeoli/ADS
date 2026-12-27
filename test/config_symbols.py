#!/usr/bin/env python3
###############################################################################
#                              config_symbols.py                              #
#                                                                             #
# The symbols that the two units of config_units.cpp share [see               #
# config_unit.cpp]: the external symbols that both objects define, read by nm #
# and demangled, which are those that the linker merges, since the program    #
# links (weak on ELF, coalesced on Mach-O, COMDAT on COFF, whose nm write     #
# them with different letters). A class of a backend must appear in them only #
# inside the inline namespace of its configuration (PointerTable,             #
# SmallVector, Xoshiro256T and the mapping of MappedFile), so that two units  #
# that differ in the backend never merge the code of two layouts, and the     #
# ThreadPool that the two units share (in the namespace of the place of the   #
# state of the threads, the same in both [see Runtime.h]) must be among them, #
# so that a reading of nm that finds nothing fails. It prints the counts and  #
# exits with 1 on a symbol of a class of a backend outside its namespace or   #
# on no symbol of the ThreadPool.                                             #
#                                                                             #
# Usage: python3 config_symbols.py NM OBJECT OBJECT                           #
###############################################################################

import re
import subprocess
import sys

# a class of a backend, and the inline namespace that must qualify it
KEYED = {"PointerTable<": "cfg_pointertable_boost",
         "SmallVector<": "cfg_smallvector_boost",
         "Xoshiro256T<": "cfg_random_boost",
         "mapRegion<": "cfg_mappedfile_boost"}
# the classes that the two units share, at least one symbol each
SHARED = {"ThreadPool": "::ThreadPool::",
          "InlineVector": "cfg_smallvector_boost0::SmallVector<",
          "NativeFlatHashTable": "ADS::NoObservers>::"}


def defined(nm, obj):
    """The demangled external symbols that the object `obj` defines."""
    out = subprocess.run([nm, "-g", "--defined-only", "-C", obj],
                         capture_output=True, text=True, check=True).stdout
    names = set()
    for line in out.splitlines():
        m = re.match(r"^\S*\s+([A-Za-z])\s+(.*)$", line)
        if m and m.group(1) not in "Uw":
            names.add(m.group(2))
    return names


def main():
    nm, a, b = sys.argv[1:4]
    common = defined(nm, a) & defined(nm, b)
    bad = []
    for s in common:
        for cls, ns in KEYED.items():
            for m in re.finditer(re.escape(cls), s):
                if not re.search(re.escape(ns) + r"[01]::$",
                                 s[:m.start()]):
                    bad.append(s)
    counts = {k: sum(1 for s in common if v in s)
              for k, v in SHARED.items()}
    print(f"{len(common)} symbols shared; " +
          ", ".join(f"{k} {n}" for k, n in counts.items()))
    for s in sorted(set(bad))[:20]:
        print(f"a class of a backend outside its namespace: {s}")
    ok = not bad and counts["ThreadPool"] > 0
    print(("PASSED" if ok else "FAILED") + " config-symbols")
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())
