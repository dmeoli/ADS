#!/usr/bin/env python3
###############################################################################
#                              ods_report.py                                  #
#                                                                             #
# Turns the files of results/ written by bench/run.sh into the tables and     #
# the figures of the comparison of ADS with the code of Morin's book          #
# (bench/ssets.cpp and bench/ods.cpp, appendix B.6 of the manual): for each   #
# pair ( class of ADS , class of Morin ) of ODS_PAIRS and each case, the      #
# ratio of the time of Morin to that of ADS (above 1 when ADS is faster),     #
# as the range over the sizes, each cell the mean of the files given; and,    #
# with --figures DIR, one figure per pair, a panel per case with the time per #
# operation against n on logarithmic axes, ADS in the primary violet of the   #
# manual and Morin in the complementary ochre, written to DIR as              #
# ods-<pair>.svg and .pdf (matplotlib).                                       #
#                                                                             #
#   python3 bench/ods_report.py results/<run>.tsv [results/<run 2>.tsv]       #
#           [--figures manual/figures]                                        #
#                                                                             #
# The tables come out in Markdown, one per benchmark, in the order of the     #
# chapters of the manual that hold them; a cell that a file lacks, or marks   #
# -1 as wrong, is left empty, and a case that the pair does not run is a      #
# dash, as in the tables of the manual, which take the output as it is.       #
###############################################################################

import statistics
import sys

# ( benchmark , class of ADS , class of Morin ): the pairs of the headers of
# ADS that claim to be faster than the book, and the other classes of the
# book next to the class of ADS of the same interface
ODS_PAIRS = [
    ('ods lists', 'ADS::ArraySequence', 'ods::ArrayStack'),
    ('ods lists', 'ADS::ArraySequence', 'ods::FastArrayStack'),
    ('ods lists', 'ADS::RingDeque', 'ods::ArrayQueue'),
    ('ods lists', 'ADS::RingDeque', 'ods::ArrayDeque'),
    ('ods lists', 'ADS::DualArrayDeque', 'ods::DualArrayDeque'),
    ('ods lists', 'ADS::RootishArrayStack', 'ods::RootishArrayStack'),
    ('ods lists', 'ADS::SEList', 'ods::SEList'),
    ('ods lists', 'ADS::SkipListSequence', 'ods::SkiplistList'),
    ('ods lists', 'ADS::SinglyList', 'ods::SLList'),
    ('ods lists', 'ADS::List', 'ods::DLList'),
    ('ods hash', 'ADS::ChainedHashTable', 'ods::ChainedHashTable'),
    ('ods hash', 'ADS::OpenHashTable', 'ods::LinearHashTable'),
    ('ods hash', 'ADS::FlatHashTable', 'ods::LinearHashTable'),
    ('ssets', 'ADS::SkipList', 'ods::SkiplistSSet'),
    ('ssets', 'ADS::ScapegoatTree', 'ods::ScapegoatTree1'),
    ('ssets', 'ADS::Treap', 'ods::Treap1'),
    ('ssets', 'ADS::LeftLeaningRedBlackTree', 'ods::RedBlackTree1'),
    ('ssets', 'ADS::BinarySearchTree', 'ods::BinarySearchTree1'),
    ('ssets', 'ADS::BinaryTrie', 'ods::BinaryTrie1'),
    ('ssets', 'ADS::XFastTrie', 'ods::XFastTrie1'),
    ('ssets', 'ADS::YFastTrie', 'ods::YFastTrie'),
    ('ssets', 'ADS::BTree', 'ods::BTree'),
    ('ssets', 'ADS::BlockBTree', 'ods::BTree'),
    ('ods heaps', 'ADS::DaryHeap d=2', 'ods::BinaryHeap'),
    ('ods heaps', 'ADS::DaryHeap d=4', 'ods::BinaryHeap'),
    ('ods heaps', 'ADS::MeldableHeap', 'ods::MeldableHeap'),
    ('ods sort', 'ADS::mergeSort', 'ods::mergeSort'),
    ('ods sort', 'ADS::quickSort', 'ods::quickSort'),
    ('ods sort', 'ADS::heapsort', 'ods::heapSort'),
    ('ods sort', 'ADS::countingSort', 'ods::countingSort'),
    ('ods sort', 'ADS::radixSort', 'ods::radixSort'),
    ('ods graphs', 'ADS::ListGraph', 'ods::AdjacencyLists'),
    ('ods graphs', 'ADS::MatrixGraph', 'ods::AdjacencyMatrix'),
]

# the colors of the figures: the primary of the manual (tikz-ads.tex) and
# its complement
ADS_COLOR = '#7030A0'
MORIN_COLOR = '#D99600'

def read(paths):
    # the mean of each cell ( benchmark , case , n , structure ) over the
    # files, a cell marked wrong in any of them left out
    cells, wrong = {}, set()
    for path in paths:
        for line in open(path):
            f = line.rstrip('\n').split('\t')
            if line.startswith('#') or len(f) != 5 or not f[2].isdigit():
                continue
            key = (f[0], f[1], int(f[2]), f[3])
            if float(f[4]) < 0:
                wrong.add(key)
            else:
                cells.setdefault(key, []).append(float(f[4]))
    return {k: statistics.mean(v) for k, v in cells.items()
            if k not in wrong}

def cases(cells, bench):
    # the cases of a benchmark in the order of their first cell
    seen = []
    for (b, c, _, _) in cells:
        if b == bench and c not in seen:
            seen.append(c)
    return seen

def ratio(x):
    return '%.2f' % x if x < 9.95 else '%.0f' % x

def name(bench, who):
    # the name of a class as the tables of the manual write it: the sorts
    # as functions, the arity of a d-ary heap in mathematics
    base, _, d = who[5:].partition(' d=')
    if d:
        return '`%s` ($D = %s$)' % (base, d)
    return '`%s()`' % base if bench == 'ods sort' else '`%s`' % base

def tables(cells):
    out = []
    for bench in dict.fromkeys(p[0] for p in ODS_PAIRS):
        cs = cases(cells, bench)
        if not cs:
            continue
        out.append('| ADS | Morin | ' + ' | '.join(cs) + ' |')
        out.append('|' + '---|' * (len(cs) + 2))
        for (b, ads, morin) in ODS_PAIRS:
            if b != bench:
                continue
            row = []
            for c in cs:
                if not any((bb, cc, w) == (b, c, who) for (bb, cc, _, w)
                           in cells for who in (ads, morin)):
                    row.append('\u2014')  # a case that the pair does not run
                    continue
                r = sorted(cells[(b, c, n, morin)] / cells[(b, c, n, ads)]
                           for (bb, cc, n, w) in cells
                           if (bb, cc, w) == (b, c, ads) and
                           (b, c, n, morin) in cells)
                row.append('' if not r else ratio(r[0]) if len(r) == 1 else
                           ratio(r[0]) + ' to ' + ratio(r[-1]))
            out.append('| %s | %s | %s |' % (name(b, ads), name(b, morin),
                                             ' | '.join(row)))
        out.append('')
    return '\n'.join(out)

def figures(cells, folder):
    import matplotlib
    matplotlib.use('Agg')
    import matplotlib.pyplot as plt
    for (b, ads, morin) in ODS_PAIRS:
        cs = [c for c in cases(cells, b)
              if all(any((bb, cc, w) == (b, c, who)
                         for (bb, cc, _, w) in cells) for who in (ads, morin))]
        if not cs:
            continue
        cols = min(4, len(cs))
        rows = (len(cs) + cols - 1) // cols
        fig, axes = plt.subplots(rows, cols, figsize=(2.6 * cols, 2.2 * rows),
                                 squeeze=False)
        for k, c in enumerate(cs):
            ax = axes[k // cols][k % cols]
            for who, color in ((ads, ADS_COLOR), (morin, MORIN_COLOR)):
                pts = sorted((n, t) for (bb, cc, n, w), t in cells.items()
                             if (bb, cc, w) == (b, c, who))
                if pts:
                    ax.plot([p[0] for p in pts], [p[1] for p in pts],
                            marker='o', color=color, label=who[5:])
            ax.set_xscale('log')
            ax.set_yscale('log')
            ax.set_title(c, fontsize=9)
            ax.tick_params(labelsize=7)
            ax.set_xlabel('n', fontsize=8)
            if k % cols == 0:
                ax.set_ylabel('ns per operation', fontsize=8)
        for k in range(len(cs), rows * cols):
            axes[k // cols][k % cols].axis('off')
        axes[0][0].legend(fontsize=7, frameon=False)
        fig.tight_layout()
        name = 'ods-%s-%s' % (ads[5:], morin[5:])
        name = ''.join(ch if ch.isalnum() or ch == '-' else '-' for ch in name)
        for ext in ('svg', 'pdf'):
            fig.savefig('%s/%s.%s' % (folder, name, ext))
        plt.close(fig)

def main(argv):
    folder = None
    if '--figures' in argv:
        i = argv.index('--figures')
        folder = argv[i + 1]
        argv = argv[:i] + argv[i + 2:]
    if not argv:
        sys.exit(__doc__ or 'usage: ods_report.py <run>.tsv [<run 2>.tsv] '
                 '[--figures DIR]')
    cells = read(argv)
    print(tables(cells))
    if folder:
        figures(cells, folder)

if __name__ == '__main__':
    main(sys.argv[1:])

###############################################################################
#                            End of ods_report.py                             #
###############################################################################
