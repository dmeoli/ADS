# --------------------------------------------------------------------------- #
#                                 hooks.py                                    #
#                                                                             #
# The hooks of MkDocs for the web site of the manual. Before the Markdown of  #
# a page is converted, (i) each displayed formula between two lines $$ gets   #
# a blank line before and after, so that pymdownx.arithmatex takes it as a    #
# block and hands it to KaTeX untouched (Pandoc, which builds the PDF, also   #
# takes a display inside a paragraph, and the Markdown of MkDocs would read   #
# \{, * and _ in it), and (ii) the name of a file or folder of the            #
# repository written as code, e.g., `include/ADS/tree/BTree.h`,               #
# `tree/BTree.h` or `BTree.h`, becomes a link to it on GitHub, as             #
# build/source-links.lua does in the PDF with the map that                    #
# `python3 hooks.py --tsv` prints. A name is taken as a path from the root,   #
# from include/, include/ADS/ or manual/, then as the end of a single path    #
# of the repository; when more paths end with it, the one in the folder of    #
# the area of the chapter wins, else the table AMBIGUOUS decides.             #
# Also (iii) each figure, written once as ![caption](../figures/x.svg){...},  #
# appears twice, as x.svg#only-light and as x-dark.svg#only-dark, which the   #
# theme shows on its light and on its dark scheme, after an empty span that   #
# carries its id, so that a link to it scrolls there on both schemes;         #
# x-dark.svg is written by svg-dark.py, from x.svg, before the site is built. #
# And (iv) the name of a class, a struct or a concept of ADS written as code, #
# e.g., `ArrayStack` or `ADS::ArrayStack`, becomes a link to its page on the  #
# Doxygen site, read from the index of the XML of Doxygen that docs/build.sh  #
# writes into build-docs/xml (no link when that index is missing); a class    #
# nested in another one has no page of its own, and is not linked. `python3   #
# hooks.py --names` prints the names of code of the chapters that are neither #
# of ADS nor in EXTERNAL, and docs/linkcheck.py fails on them, so that a      #
# class renamed in the headers and not in the manual stops the build.         #
# --------------------------------------------------------------------------- #

import os
import re
import subprocess
import sys
import xml.etree.ElementTree as ET

REPO = 'https://github.com/dmeoli/ADS'  # the repository
BRANCH = 'main'                         # the branch published
ROOT = os.path.dirname(os.path.dirname(os.path.dirname(
    os.path.abspath(__file__))))
CHAPTERS = os.path.join(ROOT, 'manual', 'chapters')
SPAN = re.compile(r'(?<![\[`])`([A-Za-z0-9_.][A-Za-z0-9_./-]*)`(?![`\]])')
FILE = re.compile(r'\.(h|tpp|cpp|cppm|py|sh|tex|dox|md|txt|tsv|yml|lua|'
                  r'cmake|bazel|nix)$')
PREFIXES = ('', 'include/', 'include/ADS/', 'manual/')
DOXYGEN = 'https://dmeoli.github.io/ADS/doxygen/'  # the Doxygen site
XML = os.path.join(ROOT, 'build-docs', 'xml', 'index.xml')
NAMESPACE = 'ADS::'
# a name of the code that may be that of a class: one capital, then at least
# a second word with its capital, e.g., ArrayStack, not List nor INF
CAMEL = re.compile(r'^(ADS::)?[A-Z][a-z0-9]+(?:[A-Z][A-Za-z0-9]*)+$')
API = re.compile(r'(?<![\[`])`((?:ADS::)?[A-Za-z_][A-Za-z0-9_]*)`(?![`\]])')

# the names of the code that the chapters write and that are not of the C++
# reference of ADS: those of other libraries (LEMON, Boost, the bridges of
# appendix C), of Morin's book, of the tests and the benchmarks, of the
# package of Python, and the parameters of the templates
EXTERNAL = {
    'AdjacencyLists', 'AdjacencyMatrix', 'ArcIndexMap', 'ArrayDeque',
    'BinHeap', 'BinaryHeap', 'BinarySearchTree1', 'BinaryTrie1', 'BitRuns',
    'BoostMPI', 'BoostPlaces', 'BottomUp', 'CapacityScaling',
    'ConcurrentSkipList', 'ConstMap', 'ContractViolation', 'CostScaling',
    'CycleCanceling', 'DancingLinks', 'FastArrayStack', 'FastBitwise',
    'FibHeap', 'FromBGL', 'GraphBLAS', 'GraphNotify', 'IndexError',
    'IsNumberPair', 'JumpTrie', 'KaHIP',
    'LinearHashTable', 'ListDigraph', 'ListWeightMap', 'MaskIterator',
    'MaxMatching', 'MaxWeightedMatching', 'MeldableHeap1',
    'MinCostAssignment', 'MontgomeryForm', 'MultiwayMerge', 'NetworKit',
    'NetworkSimplex', 'NoSubject', 'OffBits', 'OrderKeyed', 'OutArcIt',
    'PageHeap', 'ParallelFor', 'QuotientTable', 'RangePolicy',
    'ReadWriteMap', 'RecSplitSequence', 'RecSplitTables', 'RedBlackTree1',
    'ReferenceMap', 'RelayOff', 'RowWeightMap', 'ScapegoatTree1',
    'ScratchRoom', 'SetDistMap', 'SetHeap', 'SetPredMap', 'SkiplistList',
    'SkiplistSSet', 'SmartGraph', 'StdPar', 'StorageIndex', 'StoredSizes',
    'TieredFlatMap', 'TrieIterator', 'TrieTables',
    'UniformRandomBitGenerator', 'UpdatableQueue', 'ValueError',
}

# the names that more paths end with and that the area of the chapter does
# not settle: (chapter, name) -> path
AMBIGUOUS = {
    ('A-writing-structure', 'hashing.cpp'): 'test/hashing.cpp',
    ('A-writing-structure', 'ordered.cpp'): 'test/ordered.cpp',
    ('A-writing-structure', 'CMakeLists.txt'): 'CMakeLists.txt',
}

# the names written as code that stand for a kind of file or folder, not
# for one of them
GENERIC = {'impl/'}

# a figure of a page: the image (its caption, with any [link](...) in it,
# and its path without .svg), then its attributes
FIGURE = re.compile(r'(!\[((?:[^\[\]]|\[[^\[\]]*\])*)\]'
                    r'\(([^()\s#]*figures/[^()\s#]+)\.svg\))(\{[^}]*\})?')


def figure(m):
    """a figure as its id, then its two variants, for the light and for the
    dark scheme, each with the other attributes"""
    attrs = (m[4] or '{}')[1:-1].split()
    ids = [a[1:] for a in attrs if a.startswith('#')]
    rest = ' '.join(a for a in attrs if not a.startswith('#'))
    rest = '{' + rest + '}' if rest else ''
    span = f'<span id="{ids[0]}"></span>' if ids else ''
    return (f'{span}![{m[2]}]({m[3]}.svg#only-light){rest}'
            f'![{m[2]}]({m[3]}-dark.svg#only-dark){rest}')


def figures(markdown):
    """each figure of a page as its id and its two variants"""
    return FIGURE.sub(figure, markdown)


_tracked = None


def tracked():
    """the files and the folders of the repository, and the paths that end
    with each name"""
    global _tracked
    if _tracked is None:
        files = subprocess.run(['git', '-C', ROOT, 'ls-files'],
                               capture_output=True, text=True,
                               check=True).stdout.split('\n')
        files = [f for f in files if f]
        paths = set(files)
        for f in files:
            p = f.split('/')
            for i in range(1, len(p)):
                paths.add('/'.join(p[:i]) + '/')
        ends = {}
        for q in paths:
            p = q.rstrip('/').split('/')
            for i in range(len(p)):
                e = '/'.join(p[i:]) + ('/' if q.endswith('/') else '')
                ends.setdefault(e, set()).add(q)
        _tracked = (paths, ends)
    return _tracked


def area(chapter):
    """the folder of include/ADS of a chapter, e.g., string for 15-string"""
    return re.sub(r'^\d+-', '', chapter)


def resolve(name, chapter):
    """the path of the repository that a name written as code stands for in
    a chapter, or None"""
    if '..' in name or '*' in name or name in GENERIC:
        return None
    if not FILE.search(name) and '/' not in name:
        if chapter == 'B-benchmarks':  # a program of bench/
            return resolve('bench/' + name + '.cpp', chapter)
        return None
    paths, ends = tracked()
    if (chapter, name) in AMBIGUOUS:
        return AMBIGUOUS[(chapter, name)]
    for pre in PREFIXES:
        for q in (pre + name, pre + name + '/'):
            if q in paths:
                return q
    if '/' not in name.rstrip('/') and name.endswith('/'):
        return None  # a bare folder, e.g., `impl/`, names no single place
    cand = ends.get(name, set()) | ends.get(name + '/', set())
    if len(cand) == 1:
        return next(iter(cand))
    inarea = [q for q in cand
              if q.startswith(f'include/ADS/{area(chapter)}/')]
    if len(inarea) == 1:
        return inarea[0]
    return None


def source_url(path):
    kind = 'tree' if path.endswith('/') else 'blob'
    return f'{REPO}/{kind}/{BRANCH}/{path.rstrip("/")}'


def link_sources(line, chapter):
    def repl(m):
        path = resolve(m.group(1), chapter)
        if not path:
            return m.group(0)
        return f'[`{m.group(1)}`]({source_url(path)})'
    return SPAN.sub(repl, line)


_api = None


def api():
    """the names of ADS in the index of the XML of Doxygen, each with the
    URL of its page if it is that of a class, a struct or a concept of the
    namespace ADS itself, and None for the others (members, nested classes,
    which have no page of their own, and files); an empty map when Doxygen
    has not run"""
    global _api
    if _api is None:
        _api = {}
        if not os.path.exists(XML):
            return _api
        pages = {}
        for c in ET.parse(XML).getroot().findall('compound'):
            name = c.find('name').text
            _api.setdefault(name.split('::')[-1], None)
            for m in c.findall('member'):
                _api.setdefault(m.find('name').text, None)
            if c.get('kind') not in ('class', 'struct', 'union', 'concept') \
               or not name.startswith(NAMESPACE) or '<' in name or \
               name.count('::') != 1:
                continue
            pages.setdefault(name.split('::')[-1], set()).add(
                (name, c.get('refid')))
        for short, where in pages.items():
            if len(where) == 1:
                name, refid = next(iter(where))
                _api[short] = _api[name] = DOXYGEN + refid + '.html'
    return _api


def api_url(name):
    """the page of the Doxygen site of the class written as code, or None"""
    return api().get(name)


def link_api(line):
    def repl(m):
        url = api_url(m.group(1))
        return f'[`{m.group(1)}`]({url})' if url else m.group(0)
    return API.sub(repl, line)


def unknown_names():
    """( chapter , name ) of each name of a class written as code in the
    chapters that is neither a name of ADS nor in EXTERNAL"""
    names = api()
    out = []
    for md in sorted(os.listdir(CHAPTERS)):
        if not md.endswith('.md'):
            continue
        chapter = os.path.splitext(md)[0]
        text = open(os.path.join(CHAPTERS, md), encoding='utf-8').read()
        for line, free in lines_out_of_code(text):
            if not free:
                continue
            for m in API.finditer(line):
                n = m.group(1)
                short = n[len(NAMESPACE):] if n.startswith(NAMESPACE) else n
                if CAMEL.match(n) and short not in names and \
                   short not in EXTERNAL and (chapter, n) not in out:
                    out.append((chapter, n))
    return out


def lines_out_of_code(markdown):
    """the lines of a page with, for each, whether it is out of the fenced
    blocks and of the displays"""
    fence, disp = None, False
    for line in markdown.split('\n'):
        s = line.strip()
        m = re.match(r'(`{3,}|~{3,})', s)
        if fence:
            if m and s.startswith(fence):
                fence = None
            yield line, False
            continue
        if m:
            fence = m.group(1)
            yield line, False
            continue
        if not disp and len(s) > 4 and s.startswith('$$') and \
           s.endswith('$$'):
            yield line, False
            continue
        if s == '$$':
            disp = not disp
            yield line, False
            continue
        yield line, not disp


def on_page_markdown(markdown, page=None, **kwargs):
    chapter = ''
    if page is not None:
        chapter = os.path.splitext(os.path.basename(page.file.src_path))[0]
    out, disp = [], False
    for line, free in lines_out_of_code(figures(markdown)):
        s = line.strip()
        ind = line[:len(line) - len(line.lstrip())]
        if not free and len(s) > 4 and s.startswith('$$') and \
           s.endswith('$$') and not disp:
            if out and out[-1].strip():
                out.append(ind)
            out += [line, ind]
            continue
        if not free and s == '$$':
            if not disp:
                if out and out[-1].strip():
                    out.append(ind)
                out.append(line)
            else:
                out.append(line)
                out.append(ind)
            disp = not disp
            continue
        out.append(link_api(link_sources(line, chapter)) if free else line)
    return '\n'.join(out)


def tsv():
    """the map for build/source-links.lua: a line H <id> <chapter> for the
    first heading of each chapter, and a line <chapter> <name> <url> for
    each name written as code that is a link"""
    for md in sorted(os.listdir(CHAPTERS)) + ['../index.md']:
        if not md.endswith('.md'):
            continue
        chapter = os.path.splitext(os.path.basename(md))[0]
        text = open(os.path.join(CHAPTERS, md), encoding='utf-8').read()
        h = re.search(r'^# .*\{#([^}\s]+)', text, re.M)
        if h:
            print(f'H\t{h.group(1)}\t{chapter}')
        seen = set()
        for line, free in lines_out_of_code(text):
            if not free:
                continue
            for m in SPAN.finditer(line):
                path = resolve(m.group(1), chapter)
                if path and m.group(1) not in seen:
                    seen.add(m.group(1))
                    print(f'{chapter}\t{m.group(1)}\t{source_url(path)}')
            for m in API.finditer(line):
                url = api_url(m.group(1))
                if url and m.group(1) not in seen:
                    seen.add(m.group(1))
                    print(f'{chapter}\t{m.group(1)}\t{url}')


if __name__ == '__main__' and sys.argv[1:] == ['--tsv']:
    tsv()
elif __name__ == '__main__' and sys.argv[1:] == ['--names']:
    for chapter, name in unknown_names():
        print(f'{chapter}\t{name}')
