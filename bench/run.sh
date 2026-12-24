#!/bin/bash
###############################################################################
#                                  run.sh                                     #
#                                                                             #
# Runs all the benchmarks on one core and writes their lines, with a header   #
# that records the machine, the compiler, the load and the date, to           #
# results/<host>-<date>.tsv; then bench/tables.py turns the file into the     #
# tables of results/README.md. With ISOLATE=1, the default, each structure of #
# each benchmark runs in a process of its own (the binary lists its labels    #
# under ADS_BENCH_LIST=1, then runs once per label under ADS_BENCH_WHO), so   #
# that no cell depends on the structures run before it in the same process    #
# (the state of the heap, the caches, the layout of the code); ISOLATE=0 runs #
# each benchmark in one process. The core comes from CORE (default 0), the    #
# second one of the benchmark of two threads from CORE2 (default CORE + 1),   #
# the runs per cell from RUNS (default 11), the build directory from BUILD,   #
# the text of the compressors from ADS_BENCH_TEXT (a file, repeated up to     #
# each size), the cores of the parallel algorithms from PCORES (default       #
# CORE), the producers of the inbox of many producers from PRODUCERS (default #
# 4) and their cores, with that of the consumer, from MPSC_CORES (default     #
# CORE to CORE + PRODUCERS).                                                  #
#                                                                             #
#   bench/run.sh            after: make bench [GMP=<prefix>]                  #
#                           [HASHING=<dir>] [ABSL=<prefix>]                   #
#                           [LIBSAIS=<prefix>] [DIVSUFSORT=<prefix>]          #
#                           [EDLIB=<prefix>] [RAPIDFUZZ=<prefix>]             #
#                           (with the backends also bignum-own, matrix-own)   #
#                           [FLINT=<prefix>]                                  #
#                           [PRIORITY=<dir>] [MIMALLOC=<prefix>]              #
#                           [JEMALLOC=<prefix>] [OPT=<prefix>]                #
#                           [SORTING=<dir>] [HWY=<prefix>] [TLX=<dir>]        #
#                           [COMBI=<dir>] [MINISELECT=<dir>] [SDSL=<dir>]     #
#                           [PGM=<dir>] [LEMIRE=<prefix>] [ROARING=<prefix>]  #
#                           [HTRIE=<dir>] [LIBART=<prefix>]                   #
#                           [HYPERSCAN=<prefix>]                              #
#                           [TBB=1] [FASTFLOW=<dir>] [PARLAY=<dir>]           #
#                           [PAM=<dir>] (with PARLAY=<dir>)                   #
#                           [LIBSAIS_OMP=<prefix>] (libsais on OpenMP)        #
#                           [MULTIQUEUE=<dir>] [KLSM=<dir>] [GROWT=<dir>]     #
#                           [BTREEOLC=<dir>] (parallel)                       #
#                           [SPRAYLIST=<lib> GSL=<prefix>] (with KLSM=<dir>)  #
#                           [GAPBS=<dir>] [EIGEN=<dir>] [OPENBLAS=<prefix>]   #
#                           [LEMON=<prefix>] (flows, assignment, graphs:      #
#                           found by default, as for the tests; reopt and     #
#                           modifications take the abLEMON that the tests     #
#                           find)                                             #
#                           [CPMA=<dir>] (ordered and joins)                  #
#                           [BLOSSOM5=<dir>] (graphs)                         #
#                           [ADS_DIMACS=<dir>] (graphs: the road networks of  #
#                           the 9th DIMACS Challenge, by default in           #
#                           ~/.cache/ads-dimacs, fetched when missing)        #
#                           [FASTBCC=<dir>] (parallel)                        #
#                           [PASTA=<dir>] (succinct: pasta's bit_vector,      #
#                           utils and tlx)                                    #
#                           [ODS=<dir>] (ssets and ods: cpp/ of Open Data     #
#                           Structures, patched by bench/ods.patch)           #
###############################################################################

set -e
BUILD=${BUILD:-build-make}
CORE=${CORE:-0}
RUNS=${RUNS:-11}
ISOLATE=${ISOLATE:-1}
mkdir -p results
out=results/$(hostname -s)-$(date +%Y%m%d-%H%M).tsv
# the road networks of graphs, those of the 9th DIMACS Challenge in the
# directory ADS_DIMACS, fetched there when they are missing; without them
# the cells of road are those of a geometric graph, named so
export ADS_DIMACS=${ADS_DIMACS:-${XDG_CACHE_HOME:-$HOME/.cache}/ads-dimacs}
dimacs=http://www.diag.uniroma1.it/challenge9/data/USA-road-d
mkdir -p "$ADS_DIMACS"
for r in NY FLA; do
 f=$ADS_DIMACS/USA-road-d.$r.gr
 [ -s "$f" ] && continue
 { curl -fsSL "$dimacs/USA-road-d.$r.gr.gz" ||
   wget -qO- "$dimacs/USA-road-d.$r.gr.gz"; } 2>/dev/null |
  gunzip > "$f.part" 2>/dev/null && [ -s "$f.part" ] && mv "$f.part" "$f" ||
  rm -f "$f.part"
done
{
 echo "# machine	$(lscpu | sed -n 's/^Model name: *//p')"
 echo "# cores	$(nproc)"
 echo "# compiler	$(${CXX:-g++} --version | head -1)"
 echo "# load	$(cut -d' ' -f1-3 /proc/loadavg)"
 echo "# date	$(date -Iseconds)"
 echo "# core	$CORE"
 echo "# runs	$RUNS"
 echo "# processes	$([ "$ISOLATE" = 1 ] && echo one per structure ||
                       echo one per benchmark)"
 echo "# text	${ADS_BENCH_TEXT:-words of a Zipf law}"
 echo "# road	$([ -s "$ADS_DIMACS/USA-road-d.NY.gr" ] &&
                 [ -s "$ADS_DIMACS/USA-road-d.FLA.gr" ] &&
                 echo "DIMACS in $ADS_DIMACS" ||
                 echo "geometric (no DIMACS files in $ADS_DIMACS)")"
} > "$out"
# the lines of the benchmark $2 on the cores $1, its arguments after them,
# with ISOLATE a process per structure
cells() {
 local cores=$1 b=$2 whos who
 shift 2
 if [ "$ISOLATE" != 1 ]; then
  taskset -c "$cores" "$BUILD/bench-$b" -r "$RUNS" "$@"
  return
 fi
 whos=$(ADS_BENCH_LIST=1 taskset -c "$cores" "$BUILD/bench-$b" -r "$RUNS" \
        "$@")
 while IFS= read -r who; do
  [ -n "$who" ] || continue
  ADS_BENCH_WHO=$who taskset -c "$cores" "$BUILD/bench-$b" -r "$RUNS" "$@" \
   < /dev/null
 done <<< "$whos"
}
# the cells alone, five fields of which the third an integer, and the lines
# of the header that a benchmark prints ("# <key>\t<value>", the version of
# mimalloc): the lines a library prints by itself (BBHash the sizes of its
# levels) left out; the
# filters write each line as they read it, so that a run stopped halfway
# leaves in $out whole lines only, all those printed before the stop
only() { awk -F'\t' '( NF == 5 && $3 ~ /^[0-9]+$/ ) || /^# [^\t]+\t/ {
  print; fflush() }' ; }
run() { cells "$CORE" "$@" | only >> "$out"; }
# the sorts print a header and a table per type: "sort <type>" is the
# benchmark of each type, the pattern its case
cells "$CORE" sort 100000 1000000 |
 awk -F'\t' -v OFS='\t' '$1 != "type" || $2 != "pattern" {
  print "sort " $1 , $2 , $3 , $4 , $5; fflush() }' >> "$out"
run dictionaries 100000 1000000
run priority 100000 1000000
run sequences 100000 10000000
run memory 100000 1000000
run bignum 16 256 1024 4096 32768
[ -x "$BUILD/bench-bignum-own" ] && run bignum-own 16 256 1024 4096 32768
run hashing 100000 1000000
run search 100000 1000000 10000000
run multi 1000000 10000000
run suffix 100000 1000000 10000000
run lce 100000 1000000 10000000
run edit 100 1000 10000 100000
run numeric 100000 1000000
run queues 100000 1000000
run geometry 100000 1000000
run matrix 64 256 1024 2048 4096
[ -x "$BUILD/bench-matrix-own" ] && run matrix-own 64 256 1024 2048 4096
run sparse 100000 1000000
run graphs 100000 1000000
# the queues between threads on the core and the next one allowed
cells "$CORE,${CORE2:-$((CORE + 1))}" concurrent 1000000 10000000 |
 only >> "$out"
# the inbox of PRODUCERS threads (4 by default), on the cores of MPSC_CORES
# (by default CORE and the PRODUCERS after it)
(
 export ADS_BENCH_PRODUCERS=${PRODUCERS:-4}
 cells "${MPSC_CORES:-$CORE-$((CORE + ADS_BENCH_PRODUCERS))}" concurrent \
       1000000 10000000 | only >> "$out"
)
run succinct 100000 1000000 10000000 100000000
run compression 100000 1000000 10000000
run external merge 1000000 10000000
run external book 1000000 10000000
run external sampling 1000 100000 1000000
run combinatorial 100000 1000000
run backtrack
run ordered 100000 1000000
run arrays 100000 1000000 10000000
run sets 100000 1000000
run tries 100000 1000000
run learned 100000 1000000 10000000
run stringdicts 100000 1000000
# the allocators, whose case cross-thread frees in a second thread
cells "$CORE,${CORE2:-$((CORE + 1))}" allocators 100000 1000000 |
 only >> "$out"
run positions 100000 1000000
run assembly 100000 1000000
run fingerprints 100000 1000000
run dynamic 10000 100000
run flows 10000 100000
run assignment 300 1000
run modifications 100000 1000000
# the minimum cost flows on smaller networks, whose solves from scratch by
# the network simplex would take most of the campaign at 10^5 nodes
export ADS_REOPT=sssp,mst,flow,assign
run reopt 10000 100000
export ADS_REOPT=mcf
run reopt 1000 10000
unset ADS_REOPT
run bestfirst 100000 1000000 10000000
# the structures of Open Data Structures, against the code of Morin when
# make bench was given it (ODS=<dir>): the sorted sets, then the lists, the
# hash tables, the heaps, the sorts and the graphs
run ssets 100000 1000000
run ods lists 10000 100000
run ods hash 100000 1000000
run ods heaps 100000 1000000
run ods sort 100000 1000000
run ods graphs 1000 10000
# the parallel algorithms and the runtime of the workers on the cores
# PCORES (default the core CORE alone), on 1, 2, 4, ... threads up to their
# number; the GAP benchmark suite prints lines of its own, left out
PCORES=${PCORES:-$CORE}
np=$(taskset -c "$PCORES" nproc)
for t in 1 2 4 8 16 32 64 128; do
 [ "$t" -le "$np" ] || break
 cells "$PCORES" parallel -t "$t" 1000000 10000000 |
  grep --line-buffered '^parallel' >> "$out" || true
 cells "$PCORES" joins -t "$t" 1000000 | only >> "$out"
 cells "$PCORES" greedy -t "$t" 1000000 10000000 | only >> "$out"
 cells "$PCORES" runtime -t "$t" 1000000 | only >> "$out"
done
echo "# load at the end	$(cut -d' ' -f1-3 /proc/loadavg)" >> "$out"
echo "$out"
###############################################################################
#                              End of run.sh                                  #
###############################################################################
