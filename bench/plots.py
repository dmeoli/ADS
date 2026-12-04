#!/usr/bin/env python3
###############################################################################
#                                 plots.py                                    #
#                                                                             #
# Turns the files of results/ written by bench/run.sh into the figures of the #
# manual that compare its concurrent and parallel structures, and             #
# UltraLogLog, with their competitors: for each entry of PLOTS, one figure    #
# with a panel per case (and per size, the largest of each case when the x    #
# axis is the number of threads), the time per operation against the threads  #
# or against the size on logarithmic axes, the rows of ADS in the primary     #
# violet of the manual and the others in the complementary ochre and in       #
# grays, written to DIR as bench-<name>.svg and .pdf (matplotlib); and, on    #
# the standard output, a Markdown table per entry with, for each panel and    #
# each competitor, the ratio of the time of its fastest structure to that of  #
# the first structure of ADS (above 1 when ADS is faster) at the largest      #
# number of threads, or the largest size, of the panel. Each point is the     #
# mean of the files given; a cell marked -1 as wrong in any of them is left   #
# out.                                                                        #
#                                                                             #
#   python3 bench/plots.py results/<run>.tsv [results/<run 2>.tsv]            #
#           [--figures manual/figures] [--only <name>]                        #
###############################################################################

import re
import statistics
import sys

# ( name , chapter section , regular expression of the benchmark whose
# groups are the case and the threads (None when the x axis is the size),
# the structures by their prefixes, ADS first )
PLOTS = [
    ('omap', '24.15', r'^parallel (omap .+) t(\d+)$',
     ['ADS::ConcurrentBTreeMap', 'tbb::concurrent_map', 'BTreeOLC']),
    ('hash', '24.8', r'^parallel (hash .+) t(\d+)$',
     ['ADS::ConcurrentFlatTable', 'ADS::ConcurrentCuckooTable',
      'boost::concurrent_flat_map', 'tbb::concurrent_hash_map',
      'tbb::concurrent_unordered_map', 'parlay::hashtable']),
    ('inbox', '24.4', r'^(mpsc)()$',
     ['ADS::MPSCInbox', 'ADS::MPSCQueue', 'boost::lockfree::queue',
      'moodycamel::ConcurrentQueue']),
    ('spmv', '25.8', r'^parallel (spmv) t(\d+)$',
     ['ADS::CsrMatrix', 'ADS::SellMatrix', 'Eigen::SparseMatrix',
      'parlay::parallel_for rows', 'tbb::parallel_for rows']),
    ('bfs', '25.9', r'^parallel (bfs|bfs-insert) t(\d+)$',
     ['ADS::bfsDistances', 'ADS::bfsInsertArcs', 'parlay BFS_ligra']),
    ('sa', '25.9', r'^parallel (suffix array) t(\d+)$',
     ['ADS::suffixArray', 'parlay suffix_array', 'libsais_omp']),
    ('ultraloglog', '10.12.1', r'^(sketches)()$',
     ['ADS::UltraLogLog', 'datasketches::hll']),
]

# the colors of the manual (tikz-ads.tex): the primary for ADS, its
# complement for the first competitor, grays for the others
ADS_COLOR = '#7030A0'
OTHER_COLORS = ['#D99600', '#555555', '#888888', '#AAAAAA', '#CCCCCC']


def read(paths):
    """the mean of each cell ( benchmark , case , n , structure ) over the
    files, a cell marked wrong in any of them left out"""
    cells, wrong = {}, set()
    for path in paths:
        for line in open(path):
            f = line.rstrip('\n').split('\t')
            if line.startswith('#') or len(f) != 5 or not f[2].isdigit():
                continue
            key = (f[0], f[1], int(f[2]), f[3])
            try:
                v = float(f[4])
            except ValueError:
                continue
            if v < 0:
                wrong.add(key)
            else:
                cells.setdefault(key, []).append(v)
    return {k: statistics.mean(v) for k, v in cells.items()
            if k not in wrong}


def family(who, prefixes):
    """the prefix of PLOTS that names the structure who, or None; the rows
    A/A of the noise are left out"""
    if who.endswith(' A/A'):
        return None
    for p in prefixes:
        if who.startswith(p):
            return p
    return None


def panels(cells, regex, prefixes):
    """{ panel : { structure : [ ( x , ns ) ] } }, a panel being ( case of
    the benchmark , case , n ) when the x axis is the threads (the largest n
    of each) and ( case of the benchmark , case ) when it is the size"""
    rx = re.compile(regex)
    by = {}
    for (b, c, n, who), v in cells.items():
        m = rx.match(b)
        if not m or family(who, prefixes) is None:
            continue
        threads = m.group(2)
        if threads:
            by.setdefault((m.group(1), c, n), {}).setdefault(
                who, []).append((int(threads), v))
        else:
            by.setdefault((m.group(1), c), {}).setdefault(
                who, []).append((n, v))
    if any(len(k) == 3 for k in by):
        largest = {}
        for k in by:
            largest[k[:2]] = max(largest.get(k[:2], 0), k[2])
        by = {k: v for k, v in by.items() if k[2] == largest[k[:2]]}
    return {k: {w: sorted(p) for w, p in v.items()}
            for k, v in sorted(by.items())}


def ratios(series, prefixes):
    """for each competitor of prefixes (the ones not of ADS), the time of
    its fastest structure over that of the first structure of ADS at the
    largest x they share, or None"""
    ads = [w for w in series if w.startswith('ADS::')]
    if not ads:
        return {}
    # the first family of ADS, by preference its form on the pool of ADS
    # or its plain name, then the shortest name
    a = min(ads, key=lambda w: (prefixes.index(family(w, prefixes)),
                                not (w == family(w, prefixes) or
                                     w.endswith(' pool') or
                                     re.fullmatch(r'.* p=\d+', w)), len(w)))
    xa = dict(series[a])
    out = {}
    for w in series:
        f = family(w, prefixes)
        if f.startswith('ADS::'):
            continue
        xw = dict(series[w])
        common = set(xa) & set(xw)
        if common:
            x = max(common)
            r = xw[x] / xa[x]
            out[f] = r if f not in out else min(out[f], r)
    return out


def figure(name, P, prefixes, out):
    import matplotlib
    matplotlib.use('Agg')
    import matplotlib.pyplot as plt
    k = len(P)
    cols = min(k, 3)
    rows = (k + cols - 1) // cols
    fig, axes = plt.subplots(rows, cols, figsize=(4.2 * cols, 3.2 * rows),
                             squeeze=False)
    for ax, (panel, series) in zip(axes.flat, P.items()):
        others = 0
        for who in sorted(series, key=lambda w: (not w.startswith('ADS::'),
                                                 w)):
            xs, ys = zip(*series[who])
            if who.startswith('ADS::'):
                color, z = ADS_COLOR, 3
            else:
                color = OTHER_COLORS[min(others, len(OTHER_COLORS) - 1)]
                others, z = others + 1, 2
            ax.plot(xs, ys, marker='o', markersize=3, color=color,
                    linewidth=1.2, label=who, zorder=z)
        ax.set_xscale('log', base=2)
        ax.set_yscale('log')
        ax.set_title(' '.join(str(p) for p in panel), fontsize=8)
        ax.set_xlabel('threads' if len(panel) == 3 else 'n', fontsize=8)
        ax.set_ylabel('ns per operation', fontsize=8)
        ax.tick_params(labelsize=7)
        ax.legend(fontsize=6, frameon=False, loc='best')
    for ax in list(axes.flat)[k:]:
        ax.axis('off')
    fig.tight_layout()
    for ext in ('svg', 'pdf'):
        fig.savefig('%s/bench-%s.%s' % (out, name, ext))
    plt.close(fig)


def main():
    args = sys.argv[1:]
    out = only = None
    if '--figures' in args:
        i = args.index('--figures')
        out = args[i + 1]
        del args[i:i + 2]
    if '--only' in args:
        i = args.index('--only')
        only = args[i + 1]
        del args[i:i + 2]
    if not args:
        sys.exit(__doc__ or 'usage: plots.py results/<run>.tsv ...')
    cells = read(args)
    for name, section, regex, prefixes in PLOTS:
        if only and name != only:
            continue
        P = panels(cells, regex, prefixes)
        if not P:
            continue
        print('\n%s (section %s of the manual)\n' % (name, section))
        rivals = [f for f in prefixes if not f.startswith('ADS::')]
        print('| case | ' + ' | '.join(rivals) + ' |')
        print('|---|' + '---|' * len(rivals))
        for panel, series in P.items():
            r = ratios(series, prefixes)
            print('| %s | %s |' % (' '.join(str(p) for p in panel),
                                   ' | '.join('' if f not in r else
                                              '%.2f' % r[f] for f in rivals)))
        if out:
            figure(name, P, prefixes, out)


if __name__ == '__main__':
    main()
