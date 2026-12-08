#!/usr/bin/env python3
###############################################################################
#                                 taxonomy.py                                 #
#                                                                             #
# Draws the class taxonomy of ADS from its headers, which it reads as text    #
# (nothing is compiled): the concepts and their refinements, the classes of   #
# each chapter of the manual with the concepts they model and the classes     #
# they derive from, hold or take by default (the executors among them), and   #
# the layer of the typed modifications (the policies, the subjects they bind, #
# the events and the structures that send them). It writes the graphs         #
# as SVG into docs/generated/taxonomy with the page that shows them, and the  #
# overview of the README into docs/images, in the colors of the palette of    #
# the Beamer theme lamalunga, with those of the dark mode in a media query.   #
# docs/pages.py calls it, and the workflow .github/workflows/docs.yml fails   #
# if the overview of the README differs from the one it draws again. It       #
# needs the dot of Graphviz and the font DejaVu Sans.                         #
#                                                                             #
#   python3 docs/taxonomy.py [--counts]                                       #
###############################################################################

import ast
import collections
import glob
import os
import re
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
INCLUDE = os.path.join(ROOT, 'include', 'ADS')
OUT = os.path.join(ROOT, 'docs', 'generated')
FIGURES = os.path.join(OUT, 'taxonomy')
OVERVIEW = os.path.join(ROOT, 'docs', 'images', 'taxonomy.svg')
FONT = 'DejaVu Sans'
DOT = os.environ.get('DOT', 'dot')

# the palette of lamalunga for the primary #7338a8, in light and dark mode:
# the canvas, the ink, the gray, the primary, the gold and the ochre, and
# the tints t1..t8 of the primary, of the ink and of the ochre towards the
# canvas, at the golden steps of the theme
LIGHT = {
    'canvas': '#fcfbfd', 'ink': '#1b0d28', 'muted': '#716879',
    'primary': '#7338a8', 'gold': '#b59a45', 'ochre': '#d99600',
    'primary-t1': '#a782c9', 'primary-t2': '#c8b0dd',
    'primary-t3': '#dccde9', 'primary-t4': '#e8def1',
    'primary-t5': '#f0e9f5', 'primary-t6': '#f4f0f8',
    'primary-t7': '#f7f4fa', 'primary-t8': '#f9f7fb',
    'ink-t2': '#a6a0ac', 'ink-t4': '#dbd8de', 'ink-t6': '#efeef1',
    'ochre-t1': '#e6bd61', 'ochre-t2': '#efd49c', 'ochre-t3': '#f4e3c1',
    'ochre-t4': '#f7ecd8', 'ochre-t5': '#f9f2e6', 'ochre-t6': '#faf5ef',
}
DARK = {
    'canvas': '#1a1424', 'ink': '#f2edf7', 'muted': '#a09aa7',
    'primary': '#996ebf', 'gold': '#6c5920', 'ochre': '#d99600',
    'primary-t1': '#684b84', 'primary-t2': '#4a365f',
    'primary-t3': '#382949', 'primary-t4': '#2c213b',
    'primary-t5': '#251c32', 'primary-t6': '#21192d',
    'primary-t7': '#1e1729', 'primary-t8': '#1d1627',
    'ink-t2': '#6d6775', 'ink-t4': '#3a3443', 'ink-t6': '#262030',
    'ochre-t1': '#90640e', 'ochre-t2': '#634616', 'ochre-t3': '#47331c',
    'ochre-t4': '#36271f', 'ochre-t5': '#2b2021', 'ochre-t6': '#251b22',
}


# --------------------------------------------------------------------------- #
#    Reading the headers                                                      #
# --------------------------------------------------------------------------- #

def blank(text):
    """the text with its comments and literals turned into spaces, the ends
    of the lines kept, and so the offsets"""
    return re.sub(r'//[^\n]*|/\*.*?\*/|"(?:\\.|[^"\\\n])*"'
                  r"|'(?:\\.|[^'\\\n]){1,4}'",
                  lambda m: re.sub(r'[^\n]', ' ', m.group(0)), text,
                  flags=re.S)


def close(code, i):
    """the index past the bracket that closes the one at code[i]; the
    angles inside parentheses, and those of ->, are not brackets"""
    op = code[i]
    cl = {'<': '>', '(': ')', '{': '}', '[': ']'}[op]
    depth = paren = 0
    for j in range(i, len(code)):
        c = code[j]
        if op == '<':
            if c == '(':
                paren += 1
            elif c == ')':
                paren -= 1
            elif paren == 0 and c == '<':
                depth += 1
            elif paren == 0 and c == '>' and code[j - 1] != '-':
                depth -= 1
                if depth == 0:
                    return j + 1
        elif c == op:
            depth += 1
        elif c == cl:
            depth -= 1
            if depth == 0:
                return j + 1
    return len(code)


def split(text, sep=','):
    """text split at sep where it is outside every bracket"""
    parts, depth, paren, start, i = [], 0, 0, 0, 0
    while i < len(text):
        c = text[i]
        if c in '([{':
            paren += 1
        elif c in ')]}':
            paren -= 1
        elif paren == 0 and c == '<':
            depth += 1
        elif paren == 0 and c == '>' and text[i - 1] != '-':
            depth -= 1
        elif paren == depth == 0 and text.startswith(sep, i):
            parts.append(text[start:i])
            start = i + len(sep)
            i += len(sep)
            continue
        i += 1
    parts.append(text[start:])
    return [p.strip() for p in parts if p.strip()]


def statement(code, i):
    """the index of the ; that ends the statement from i, outside every
    bracket"""
    depth = 0
    for j in range(i, len(code)):
        if code[j] in '([{':
            depth += 1
        elif code[j] in ')]}':
            depth -= 1
        elif code[j] == ';' and depth == 0:
            return j
    return len(code)


def flat(text):
    """the inside of the braces of text turned into spaces, so that only the
    statements at its own level are left"""
    out, depth = [], 0
    for c in text:
        if c == '}':
            depth -= 1
        out.append(c if depth <= 0 or c == '\n' else ' ')
        if c == '{':
            depth += 1
    return ''.join(out)


Decl = collections.namedtuple('Decl', 'kind name params requires bases body '
                                      'path line ns public spec')
DECL = re.compile(r'^[ \t]*(?:template\s*<|(?:class|struct)\s+\w)', re.M)
HEAD = re.compile(r'\s*(?:(requires\b[^\n]*(?:\n[ \t]+[^\n]*)??)\s*)?'
                  r'(?:(concept|using)\s+(\w+)\s*(?:\[\[[^\]]*\]\]\s*)?='
                  r'|(class|struct)\s+(?:alignas\s*\([^)]*\)\s*'
                  r'|\[\[[^\]]*\]\]\s*)*(\w+)\s*(?:final\s*)?'
                  r'(:(?!:)|[{;<]))')
COND = re.compile(r'///\s*\\(cond|endcond)\b')


def regions(raw, code):
    """the spans of the namespaces of a header, each with its names, and
    those of its sections hidden from the reference (\\cond)"""
    spaces = []
    for m in re.finditer(r'\bnamespace\s+([\w:]*)\s*\{', code):
        spaces.append((m.start(), close(code, m.end() - 1),
                       [n for n in m.group(1).split('::')] or ['']))
    hidden, depth, start = [], 0, 0
    for m in COND.finditer(raw):
        if m.group(1) == 'cond':
            depth += 1
            if depth == 1:
                start = m.start()
        elif depth:
            depth -= 1
            if depth == 0:
                hidden.append((start, m.end()))
    return spaces, hidden


def declarations(path):
    """the concepts, the classes (and their specializations) and the
    aliases of a header at the scope of its namespaces, those inside a
    class or a function skipped; each with the namespaces in ADS that hold
    it and whether it is public, i.e., out of a namespace detail, out of a
    section hidden from the reference and out of the folders impl, as the
    map of the structures of chapter 1 of the manual has them"""
    raw = open(path, encoding='utf-8').read()
    code = blank(raw)
    rel = os.path.relpath(path, INCLUDE).replace(os.sep, '/')
    spaces, hidden = regions(raw, code)
    out, pos = [], 0

    def place(at):
        names = []
        for a, b, ns in spaces:
            if a <= at < b:
                names += ns
        public = (names[:1] == ['ADS'] and 'detail' not in names and
                  '/impl/' not in '/' + rel and
                  not any(a <= at < b for a, b in hidden))
        return tuple(names[1:]) if names[:1] == ['ADS'] else None, public

    while True:
        m = DECL.search(code, pos)
        if not m:
            return out
        params, i = '', m.start()
        line = code.count('\n', 0, m.start()) + 1
        if m.group(0).lstrip().startswith('template'):
            j = close(code, m.end() - 1)
            params, i = code[m.end():j - 1], j
        h = HEAD.match(code, i)
        if not h:                       # a function: its body skipped
            paren, j = 0, i
            while j < len(code) and not (paren == 0 and code[j] in '{;'):
                paren += (code[j] in '([') - (code[j] in ')]')
                j += 1
            pos = close(code, j) if code[j:j + 1] == '{' else j + 1
            continue
        ns, public = place(m.start())
        requires = h.group(1) or ''
        if h.group(2):                  # a concept or an alias
            end = statement(code, h.end())
            if ns is not None:
                out.append(Decl(h.group(2), h.group(3), params, requires, '',
                                code[h.end():end], rel, line, ns, public,
                                False))
            pos = end + 1
            continue
        kind, name, mark = h.group(4), h.group(5), h.group(6)
        if mark == ';':                 # a declaration
            pos = h.end()
            continue
        brace = code.find('{', h.end() - 1)
        if code.find(';', h.end() - 1, brace) >= 0 and mark == '<':
            pos = statement(code, h.end()) + 1  # a declared specialization
            continue
        end = close(code, brace)
        bases = ''
        if mark == ':':
            bases = code[h.end():brace]
        elif mark == '<':
            j = close(code, h.end() - 1)
            rest = code[j:brace].strip()
            bases = rest[1:] if rest.startswith(':') else ''
        if ns is not None:
            out.append(Decl(kind, name, params, requires, bases,
                            code[brace:end], rel, line, ns, public,
                            mark == '<'))
        pos = end


def parameters(params):
    """the parameters of a template as (kind, name, default) triples"""
    out = []
    for p in split(params):
        head = split(p, '=')
        names = re.findall(r'[A-Za-z_][\w:]*', head[0])
        if names:
            out.append((names[0], names[-1], head[1] if len(head) > 1
                        else ''))
    return out


NAME = re.compile(r'(?<![\w:])(?:::)?((?:\w+\s*::\s*)*\w+)')


class Library:
    """the concepts, the classes and the events of the headers"""

    def __init__(self, include=INCLUDE):
        self.decls = []
        for path in sorted(glob.glob(os.path.join(include, '**', '*.h'),
                                     recursive=True) +
                           glob.glob(os.path.join(include, '**', '*.tpp'),
                                     recursive=True)):
            self.decls += declarations(path)
        # each entity by its name in ADS (e.g., mod::Inserted), the first
        # definition kept
        self.entity = {}
        for d in self.decls:
            key = '::'.join(d.ns + (d.name,))
            if d.kind == 'using' and not d.public:
                continue
            if not d.spec:
                self.entity.setdefault(key, d)
        self.specs = collections.defaultdict(list)
        for d in self.decls:
            if d.spec:
                self.specs['::'.join(d.ns + (d.name,))].append(d)
        # a class whose public definition is only a specialization (e.g.,
        # the one with no observers) is its primary template, defined in a
        # hidden section or in impl/, in the header and the chapter of the
        # specialization
        for d in self.decls:
            key = '::'.join(d.ns + (d.name,))
            s = [x for x in self.specs.get(key, []) if x.public]
            if not d.spec and d.kind in ('class', 'struct') and s and \
                    'detail' not in d.ns and (key not in self.entity or
                                              not self.entity[key].public):
                self.entity[key] = d._replace(public=True, path=s[0].path)
        self.concepts = {k: d for k, d in self.entity.items()
                         if d.kind == 'concept' and d.public}
        self.classes = {k: d for k, d in self.entity.items()
                        if d.kind in ('class', 'struct') and d.public}
        # an alias of a class names that class (UnionFind, the DisjointSets
        # of the default parameters)
        self.alias = {}
        for k, d in self.entity.items():
            if d.kind == 'using' and d.public:
                m = NAME.match(d.body.strip())
                t = m and self.resolve(m.group(1), d.ns)
                if t in self.classes:
                    self.alias[k] = t
        self.read_concepts()
        self.read_classes()
        self.read_modifications()

    def key(self, d):
        return '::'.join(d.ns + (d.name,))

    def resolve(self, name, ns=()):
        """the entity that name denotes from the namespaces ns, as the
        lookup of C++ finds it from the innermost one out; None for a name
        out of ADS"""
        name = re.sub(r'\s+', '', name)
        if name.startswith('ADS::'):
            name, ns = name[5:], ()
        elif name.startswith(('std::', 'boost::', 'lemon::')):
            return None
        for k in range(len(ns), -1, -1):
            key = '::'.join(ns[:k] + (name,))
            if key in self.entity or key in self.specs:
                return key
        return None

    def mentions(self, text, ns, kinds=('class', 'struct')):
        """the entities of the given kinds that text names, aliases of
        classes made the classes, in their order"""
        out = []
        for m in NAME.finditer(text):
            k = self.resolve(m.group(1), ns)
            k = self.alias.get(k, k)
            if k in self.entity and self.entity[k].kind in kinds and \
                    k not in out:
                out.append(k)
        return out

    # ---- the concepts ---------------------------------------------------- #

    def read_concepts(self):
        """a concept refines another when it requires it of its own
        parameter as a term of its definition, and uses it when it names it
        elsewhere"""
        self.refines, self.uses = [], []
        for c in sorted(self.concepts):
            d = self.concepts[c]
            own = {n for _, n, _ in parameters(d.params)}
            refined = []
            for term in split(d.body, '&&'):
                m = re.match(r'([\w:]+)\s*<(.*)>$', term.strip(), re.S)
                if not m:
                    continue
                r = self.resolve(m.group(1), d.ns)
                if r in self.concepts and r != c:
                    first = (split(m.group(2)) or [''])[0]
                    if own & set(re.findall(r'\w+', first)):
                        refined.append(r)
            for r in refined:
                self.refines.append((r, c))
            for u in self.mentions(d.body, d.ns, ('concept',)):
                if u != c and u not in refined and u in self.concepts:
                    self.uses.append((u, c))
        self.parents = collections.defaultdict(list)
        for a, b in self.refines:
            self.parents[b].append(a)
        self.depth = {}

        def depth(c, seen=()):
            if c not in self.depth:
                self.depth[c] = 1 + max((depth(p, seen + (c,))
                                         for p in self.parents[c]
                                         if p not in seen), default=-1)
            return self.depth[c]
        for c in self.concepts:
            depth(c)

    def requirements(self, c, seen=()):
        """the members that the concept c, with those it refines, requires
        of its first parameter: the names called on an object of it and the
        types named in it"""
        d = self.concepts[c]
        ps = parameters(d.params)
        if not ps:
            return set()
        t = ps[0][1]
        names = set()
        m = re.search(r'\brequires\s*\(', d.body)
        if m:
            args = d.body[m.end() - 1:close(d.body, m.end() - 1)]
            objs = {x.group(1) for x in re.finditer(
                r'(?<![\w:])(?:const\s+)?%s\s*[&*]*\s*(\w+)' % t, args)}
            rest = d.body[m.end():]
            for o in objs:
                names |= set(re.findall(r'\b%s\s*(?:\.|->)\s*(\w+)' % o,
                                        rest))
            names |= set(re.findall(r'\b%s\s*::\s*(\w+)' % t, rest))
        for p in self.parents[c]:
            if p not in seen:
                names |= self.requirements(p, seen + (c,))
        return names

    def ancestors(self, c):
        """the concepts that c refines, directly or not"""
        out, todo = set(), list(self.parents[c])
        while todo:
            p = todo.pop()
            if p not in out:
                out.add(p)
                todo += self.parents[p]
        return out

    def concept_chapter(self, c, man):
        """the chapter of the concept c: that of its header, but for the
        abstract data types of ADT.h, which go to the chapter of the area
        named after them"""
        d = self.concepts[c]
        ch = man.chapter(d.path)
        if d.path == 'ADT.h' and c.lower() in man.chapter_of_area:
            return man.chapter_of_area[c.lower()]
        return ch

    # ---- the classes ----------------------------------------------------- #

    def members(self, d):
        """the names that the class d declares at its own level: its member
        functions, its types, its data members and the members of a base
        it brings in by a using-declaration"""
        body = flat(d.body[1:-1])
        names = set(re.findall(r'(\w+)\s*\(', body))
        names |= set(re.findall(r'\busing\s+(\w+)\s*=', body))
        names |= set(re.findall(r'\busing\s+[^;=]*::\s*(\w+)\s*;', body))
        names |= set(re.findall(r'\b(?:class|struct)\s+(\w+)', body))
        return names

    def data(self, d):
        """the declarations of the data members of the class d, those at its
        own level that declare no function, no type and no static member"""
        out = []
        for s in flat(d.body[1:-1]).split(';'):
            s = re.sub(r'^\s*(?:(?:public|protected|private)\s*:\s*)*', '',
                       s)
            s = re.sub(r'\[\[[^\]]*\]\]|\bADS_\w+\b', '', s).strip()
            if not s or re.match(r'(using|typedef|friend|static|template|'
                                 r'enum|class|struct|union|return)\b', s):
                continue
            # a member function has its parentheses out of every template
            # argument list, a data member at most in an initializer
            head = s.split('=')[0].split('{')[0]
            depth = 0
            call = False
            for c in head:
                depth += c == '<'
                depth -= c == '>'
                call = call or (c == '(' and depth == 0)
            if not call:
                out.append(head)
        return out

    def read_classes(self):
        """for each public class: the classes it derives from (those of
        ADS, CRTP marked, and those of the standard library or of another
        library by their names), those it holds as data members and those
        its parameters default to"""
        self.bases = collections.defaultdict(list)   # (base, crtp)
        self.external = collections.defaultdict(list)
        self.hidden_bases = collections.defaultdict(list)
        self.holds = collections.defaultdict(list)
        self.defaults = collections.defaultdict(list)
        for k, d in sorted(self.classes.items()):
            own = {k} | {a for a, t in self.alias.items() if t == k}
            for b in split(d.bases):
                b = re.sub(r'^(?:(?:public|protected|private|virtual)\s+)*',
                           '', b.strip())
                m = NAME.match(b)
                if not m:
                    continue
                target = self.resolve(m.group(1), d.ns)
                args = b[m.end():]
                if re.sub(r'\s+', '', m.group(1)) == 'std::conditional_t':
                    # a base chosen at compile time: each of the two
                    inner = args.strip()
                    for a in split(inner[1:close(inner, 0) - 1])[1:]:
                        h = NAME.match(a.strip())
                        t = h and self.resolve(h.group(1), d.ns)
                        if t in self.classes and t not in own:
                            self.bases[k].append((t, bool(re.search(
                                r'\b%s\b' % d.name, a[h.end():]))))
                    continue
                crtp = bool(set(self.mentions(args, d.ns)) & own) or \
                    re.search(r'\b%s\b' % d.name, args) is not None
                if target in self.classes:
                    self.bases[k].append((target, crtp))
                elif target:
                    self.hidden_bases[k].append(target)
                elif m.group(1).split('::')[0] in ('std', 'boost', 'lemon',
                                                   ''):
                    self.external[k].append(re.sub(r'\s+', '',
                                                   m.group(1)).lstrip(':'))
            based = {b for b, _ in self.bases[k]}
            for s in self.data(d):
                for t in self.mentions(s, d.ns):
                    if t in self.classes and t not in own | based and \
                            t not in self.holds[k]:
                        self.holds[k].append(t)
            for _, _, default in parameters(d.params):
                for t in self.mentions(default, d.ns):
                    if t in self.classes and t not in own and \
                            t not in self.defaults[k] + self.holds[k]:
                        self.defaults[k].append(t)

    def models(self, k, c):
        """whether the class k declares every member that the concept c
        requires of its first parameter, two at least"""
        req = self.requirements(c)
        return len(req) >= 2 and req <= self.members(self.classes[k])

    # ---- the typed modifications ----------------------------------------- #

    def read_modifications(self):
        """the policies of the subjects (the classes with a member template
        bind) and the subjects each one binds, through the metafunctions of
        mod::detail; the events of mod (the classes that a list of
        modifications may hold); and the structures that send events, i.e.,
        the classes with a list `modifications`, with the events of it"""
        self.policies = sorted(
            k for k, d in self.classes.items()
            if re.search(r'\busing\s+bind\s*=', d.body)) + sorted(
            k for k in self.specs if k not in self.classes and any(
                re.search(r'\busing\s+bind\s*=', s.body)
                for s in self.specs[k]))
        self.binds = {}
        for p in self.policies:
            d = self.classes.get(p) or self.specs[p][0]
            bodies = [d.body] + [s.body for s in self.specs.get(p, [])]
            out = []
            for b in bodies:
                for m in re.finditer(r'\busing\s+bind\s*=([^;]*);', b):
                    for t in self.subjects(m.group(1), d.ns):
                        if t not in out:
                            out.append(t)
            self.binds[p] = out
        self.emitters = {}
        for k, d in sorted(self.classes.items()):
            body = flat(d.body[1:-1])
            m = re.search(r'\busing\s+modifications\s*=([^;]*);', body)
            if not m:
                continue
            local = dict((a, b) for a, b in re.findall(
                r'\busing\s+(\w+)\s*=\s*([^;]*);', body))
            events = []
            for x in self.list_of(m.group(1), d, local):
                if x not in events:
                    events.append(x)
            if events:
                self.emitters[k] = events
        # the events: the classes that declare their effects or their role
        fx = re.compile(r'\bstatic\s+constexpr\b[^;]*\b(effects|role)\s*=')
        self.events = sorted(k for k, d in self.classes.items()
                             if fx.search(flat(d.body[1:-1])))
        # the classes of the layer, which the graphs of the chapters leave
        # out, and its attributes, the empty classes of mod
        self.layer = {k for k, d in self.classes.items()
                      if d.path == 'Modification.h'}
        self.attributes = [k for k, d in self.classes.items()
                           if d.ns == ('mod',) and not d.params and
                           not d.body[1:-1].strip()]
        # the alias templates of mod name the events they spell
        mod = ('mod',)
        self.mod_aliases = collections.defaultdict(list)
        for k, d in self.entity.items():
            if d.kind == 'using' and d.ns == mod and d.public:
                m = NAME.match(d.body.strip())
                t = m and self.resolve(m.group(1), d.ns)
                if t in self.classes:
                    self.mod_aliases[t].append(k)
        # and those that wrap a list of events in an event of an inner block
        wrappers = [e for e in self.events if re.search(
            r'\busing\s+event\s*=', self.classes[e].body)]
        self.inner_aliases = {}
        for k, d in self.entity.items():
            if d.kind == 'using' and d.ns == mod and d.public and \
                    not any(k in v for v in self.mod_aliases.values()):
                for t in self.subjects(d.body, d.ns):
                    if t in wrappers:
                        self.inner_aliases[k] = t

    def subjects(self, text, ns, seen=()):
        """the classes that a type names, metafunctions followed: a class
        whose body, or that of one of its specializations, defines a member
        type stands for the classes named there"""
        out = []
        for m in NAME.finditer(text):
            k = self.resolve(m.group(1), ns)
            d = k and (self.entity.get(k) or self.specs[k][0])
            if not k or k in seen or d.kind not in ('class', 'struct'):
                continue
            bodies = [d.body] + [s.body for s in self.specs.get(k, [])]
            types = [t for b in bodies
                     for t in re.findall(r'\busing\s+type\s*=([^;]*);',
                                         flat(b[1:-1]))]
            if not types and any(re.search(r'\bconstexpr\s+bool\s+value\b',
                                           b) for b in bodies):
                continue                # a trait, not a type
            if types:
                for t in types:
                    for x in self.subjects(t, d.ns, seen + (k,)):
                        if x not in out:
                            out.append(x)
            elif k not in out:
                out.append(k)
        return out

    def list_of(self, text, d, local, seen=()):
        """the events of a list of modifications, the local aliases of the
        class followed to the events of mod, or to its own events"""
        m = re.match(r'\s*(?:typename\s+)?([\w:]+)\s*<', text)
        if not m:
            return []
        head = self.resolve(m.group(1), d.ns)
        if m.group(1) == 'std::conditional_t':  # the events of both lists
            head = 'mod::concat_t'
            text = 'c<' + ','.join(
                split(text[m.end():close(text, m.end() - 1) - 1])[1:]) + '>'
            m = re.match(r'c<', text)
        if head == 'mod::concat_t':     # the events of the lists in order
            out = []
            for a in split(text[m.end():close(text, m.end() - 1) - 1]):
                for x in self.list_of(a, d, local, seen):
                    if x not in out:
                        out.append(x)
            return out
        if head != 'mod::list':
            # an alias of a list, such as GraphModifications< W >
            a = self.entity.get(head)
            if a and a.kind == 'using':
                return self.list_of(a.body, a, {}, seen + (head,))
            return []
        args = split(text[m.end():close(text, m.end() - 1) - 1])
        out = []
        for a in args:
            h = NAME.match(a)
            if not h:
                continue
            name = re.sub(r'\s+', '', h.group(1))
            if name in local and name not in seen:
                inner = local[name]
                if re.match(r'\s*(?:typename\s+)?(?:ADS::)?mod::list\s*<',
                            inner):
                    out += self.list_of(inner, d, local, seen + (name,))
                    continue
                g = NAME.match(inner.strip())
                k = g and self.resolve(g.group(1), d.ns)
                if k:
                    name = re.sub(r'\s+', '', g.group(1))
            k = self.resolve(name, d.ns)
            k = self.alias.get(k, k)
            if k is None:
                # an event of the class itself, whose type ADS spells in a
                # namespace detail
                k = self.key(d) + '::' + name
            out.append(k)
        return out


# --------------------------------------------------------------------------- #
#    Drawing                                                                  #
# --------------------------------------------------------------------------- #

def quote(s):
    return '"%s"' % s.replace('\\', '\\\\').replace('"', '\\"')


def html(s):
    return s.replace('&', '&amp;').replace('<', '&lt;').replace('>', '&gt;')


class Graph:
    """a graph of dot in the colors of the palette, light mode, whose
    colors are mapped to those of the dark mode in the SVG"""

    def __init__(self, rankdir='LR', size=11, **attrs):
        self.used = set()
        self.lines = []
        ink = self.c('ink')
        a = dict(rankdir=rankdir, bgcolor=self.c('canvas'), pad='0.15',
                 fontname=FONT, fontsize=size + 1, fontcolor=ink,
                 nodesep='0.15', ranksep='0.5', newrank='true',
                 compound='true')
        a.update(attrs)
        self.lines.append('graph [%s];' % self.attrs(a))
        self.lines.append('node [%s];' % self.attrs(dict(
            shape='box', style='rounded,filled', fontname=FONT,
            fontsize=size, fontcolor=ink, color=self.c('primary'),
            penwidth='0.8', margin='0.08,0.03', height='0.2')))
        self.lines.append('edge [%s];' % self.attrs(dict(
            color=self.c('muted'), arrowsize='0.6', penwidth='0.7',
            fontname=FONT, fontsize=size - 2, fontcolor=self.c('muted'))))

    def c(self, key):
        self.used.add(key)
        return LIGHT[key]

    @staticmethod
    def attrs(a):
        """the attributes, an HTML label <...> as it is"""
        return ', '.join('%s=%s' % (k, v if str(v).startswith('<<') else
                                    quote(str(v)))
                         for k, v in a.items() if v is not None)

    def node(self, name, **a):
        self.lines.append('%s [%s];' % (quote(name), self.attrs(a)))

    def edge(self, a, b, **attrs):
        """an edge from a to b, each a node or a pair (node, port)"""
        def end(x):
            return ':'.join(map(quote, x)) if isinstance(x, tuple) else \
                quote(x)
        self.lines.append('%s -> %s [%s];' % (end(a), end(b),
                                              self.attrs(attrs)))

    def cluster(self, name, label, **a):
        a = dict(dict(label=label, style='rounded', color=self.c('ink-t4'),
                      labeljust='l'), **a)
        self.lines.append('subgraph %s {' % quote('cluster_' + name))
        self.lines.append('graph [%s];' % self.attrs(a))

    def end(self):
        self.lines.append('}')

    def dot(self):
        return 'digraph G {\n%s\n}\n' % '\n'.join(self.lines)

    def svg(self):
        dot = self.dot()
        svg = subprocess.run([DOT, '-Tsvg'], input=dot, text=True,
                             capture_output=True, check=True).stdout
        svg = re.sub(r'<!-- Generated by graphviz[^>]*-->\n', '', svg)
        rules = []
        for key in sorted(self.used):
            if LIGHT[key] != DARK[key]:
                rules.append('[fill="%s"]{fill:%s}[stroke="%s"]{stroke:%s}'
                             % (LIGHT[key], DARK[key], LIGHT[key],
                                DARK[key]))
        style = ('<style>@media (prefers-color-scheme: dark) {\n%s\n}'
                 '</style>\n' % '\n'.join(rules))
        return re.sub(r'(<svg[^>]*>\n)', lambda m: m.group(1) + style, svg,
                      count=1), dot


def short(k):
    """the name of an entity in ADS, with the namespaces nested in it"""
    return k


def wrapped(k, br='\n'):
    """the name of a class, its namespaces other than mod on a line of their
    own"""
    ns, _, name = k.rpartition('::')
    return k if not ns or ns == 'mod' else ns + '::' + br + name


def concept_style(g, lib, c):
    """the tint of the primary of a concept by its level of refinement, the
    canvas and a gray border for a concept with no refinement"""
    if not lib.parents[c] and not any(a == c for a, _ in lib.refines):
        return dict(fillcolor=g.c('canvas'), color=g.c('muted'))
    return dict(fillcolor=g.c('primary-t%d' % min(6, 2 + 2 * lib.depth[c])))




# --------------------------------------------------------------------------- #
#    The chapters of the manual                                               #
# --------------------------------------------------------------------------- #

def literals(path, names):
    """the dictionaries of literals that the script path assigns to names,
    read without running it"""
    tree = ast.parse(open(path, encoding='utf-8').read())
    out = {}
    for node in tree.body:
        if isinstance(node, ast.Assign) and len(node.targets) == 1 and \
                getattr(node.targets[0], 'id', None) in names:
            out[node.targets[0].id] = ast.literal_eval(node.value)
    return out


class Manual:
    """the chapter of each header, as the map of the structures of chapter 1
    gives it (manual/build/structmap.py), the title of each chapter and the
    part that holds it (manual/OUTLINE.md)"""

    def __init__(self):
        build = os.path.join(ROOT, 'manual', 'build')
        d = literals(os.path.join(build, 'structmap.py'),
                     ('CHAPTER', 'EXCEPT', 'FILE'))
        self.chapter_of_area, self.exceptions = d['CHAPTER'], d['EXCEPT']
        self.title, self.part = {}, {}
        for ch, f in d['FILE'].items():
            with open(os.path.join(ROOT, 'manual', 'chapters', f + '.md'),
                      encoding='utf-8') as h:
                m = re.match(r'#\s*\d+\.\s*(.*?)\s*(\{|$)', h.readline())
            self.title[ch] = m.group(1)
        part = ''
        with open(os.path.join(ROOT, 'manual', 'OUTLINE.md'),
                  encoding='utf-8') as h:
            for line in h:
                m = re.match(r'\* \*\*(Part \w+)\W+([^*]*?)\.?\*\*', line)
                if m:
                    part = '%s, %s' % (m.group(1), m.group(2))
                m = re.match(r'\s+(\d+)\. ', line)
                if m and part:
                    self.part[int(m.group(1))] = part
        self.parts = list(dict.fromkeys(self.part[c]
                                        for c in sorted(self.part)))

    def chapter(self, path):
        """the chapter that describes the header path"""
        return self.exceptions.get(path, self.chapter_of_area.get(
            os.path.dirname(path), 1))

    def name(self, ch):
        return '%d. %s' % (ch, self.title[ch])


# --------------------------------------------------------------------------- #
#    The graphs                                                               #
# --------------------------------------------------------------------------- #

# the columns of a table of classes
COLUMNS = 4


def table(g, key, cells, color, columns=COLUMNS, title=None):
    """a node of the cells (port, text, tooltip, background), a table of
    rows of columns cells, under an optional title"""
    rows = []
    if title:
        rows.append('<TR><TD COLSPAN="%d" BORDER="0" ALIGN="LEFT">'
                    '<I>%s</I></TD></TR>' % (min(columns, len(cells)),
                                             html(title)))
    for k in range(0, len(cells), columns):
        row = []
        for port, text, tip, bg in cells[k:k + columns]:
            row.append('<TD PORT="%s" BGCOLOR="%s" TITLE="%s">%s</TD>'
                       % (port, bg, html(tip), text))
        rows.append('<TR>%s</TR>' % ''.join(row))
    g.node(key, shape='plain', style='', label='<<TABLE BORDER="0" '
           'CELLBORDER="1" CELLSPACING="3" CELLPADDING="3" COLOR="%s">%s'
           '</TABLE>>' % (color, ''.join(rows)))


def tip(d):
    return '%s (%s:%d)' % ('::'.join(d.ns + (d.name,)), d.path, d.line)


def draw_concepts(lib, man):
    """the concepts, a cluster per chapter, the refined and the refining
    ones as nodes with an edge from a concept to each one that refines it
    (solid) or names it (dashed), the others in a table"""
    g = Graph(rankdir='LR', ranksep='0.35')
    chapters = collections.defaultdict(list)
    for c, d in lib.concepts.items():
        chapters[lib.concept_chapter(c, man)].append(c)
    linked = {x for e in lib.refines + lib.uses for x in e}
    for ch in sorted(chapters, reverse=True):
        g.cluster('c%d' % ch, man.name(ch))
        alone = []
        for c in sorted(chapters[ch], key=str.lower):
            if c in linked:
                g.node(c, label=short(c), tooltip=tip(lib.concepts[c]),
                       **concept_style(g, lib, c))
            else:
                alone.append(('a%d' % len(alone), html(short(c)),
                              tip(lib.concepts[c]), g.c('canvas')))
        if alone:
            table(g, 'alone%d' % ch, alone, g.c('muted'), columns=3)
        g.end()
    for a, b in sorted(lib.refines):
        g.edge(a, b, color=g.c('primary'))
    for a, b in sorted(lib.uses):
        g.edge(a, b, style='dashed', constraint='false')
    return g


def class_cell(g, lib, k, port):
    """the cell of the class k: on the violet the structures that send
    typed modifications, its aliases under it"""
    d = lib.classes[k]
    names = [short(k)] + sorted(short(a) for a, t in lib.alias.items()
                               if t == k)
    text = html(wrapped(names[0], '\x00')).replace('\x00', '<BR/>') + (
        '<BR/>(%s)' % html(', '.join(names[1:])) if len(names) > 1 else '')
    return (port, text, tip(d), g.c('primary-t4' if k in lib.emitters
                                    else 'ochre-t5'))


def class_node(g, lib, k, key=None, foreign=None):
    """the class k as a node; a class of another chapter on the canvas, with
    square corners and the number of its chapter"""
    d = lib.classes[k]
    if foreign:
        g.node(key or k, label='%s\n(ch. %d)' % (wrapped(k), foreign),
               style='filled', fillcolor=g.c('canvas'), color=g.c('muted'),
               tooltip=tip(d))
    else:
        g.node(key or k, label=wrapped(k), tooltip=tip(d),
               fillcolor=g.c('primary-t4' if k in lib.emitters
                             else 'ochre-t5'), color=g.c('ochre'))


def draw_family(lib, man, ch):
    """the classes of the chapter ch: its concepts with their refinements,
    and a table per set of them that its classes model, the classes that
    derive from, hold or default to another class as nodes, with the
    classes of other chapters they reach, and the other classes in a last
    table; the classes of the typed modifications, drawn in their own
    graph, left out"""
    g = Graph(rankdir='LR', ranksep='0.4', nodesep='0.12')
    mine = sorted(k for k, d in lib.classes.items()
                  if man.chapter(d.path) == ch and k not in lib.layer)
    concepts = sorted(c for c in lib.concepts
                      if lib.concept_chapter(c, man) == ch)
    edges = []
    for k in mine:
        for b, crtp in lib.bases[k]:
            edges.append((k, b, 'crtp' if crtp else 'base'))
        for x in lib.external[k]:
            edges.append((k, 'x:' + x, 'base'))
        for t in lib.holds[k]:
            if t not in lib.layer:
                edges.append((k, t, 'holds'))
        for t in lib.defaults[k]:
            if t not in lib.layer:
                edges.append((k, t, 'default'))
    related = {x for a, b, _ in edges for x in (a, b)}
    modeled = {}
    for k in mine:
        ms = [c for c in concepts if lib.models(k, c)]
        # the most refined ones only
        ms = [c for c in ms if not any(c in lib.ancestors(o) for o in ms)]
        if ms:
            modeled[k] = tuple(ms)
    # the concepts, those that no class models and that refine none of the
    # chapter, in a table
    used = {c for ms in modeled.values() for c in ms}
    shown = set(used)
    for c in list(used):
        shown |= lib.ancestors(c) & set(concepts)
    for a, b in lib.refines:
        if a in concepts and b in concepts:
            shown |= {a, b}
    for c in sorted(shown, key=str.lower):
        g.node('c:' + c, label=short(c), tooltip=tip(lib.concepts[c]),
               **concept_style(g, lib, c))
    for a, b in sorted(lib.refines):
        if a in shown and b in shown:
            g.edge('c:' + a, 'c:' + b, color=g.c('primary'))
    rest = [c for c in concepts if c not in shown]
    if rest:
        table(g, 'concepts', [('k%d' % i, html(short(c)),
                               tip(lib.concepts[c]), g.c('canvas'))
                              for i, c in enumerate(rest)], g.c('muted'),
              title='the other concepts')
    # the classes related to others as nodes, an edge from each concept
    # they model; the others in a table per set of concepts they model
    keys = {}
    for k in mine:
        if k in related:
            class_node(g, lib, k)
            keys[k] = k
            for c in modeled.get(k, ()):
                g.edge('c:' + c, k, color=g.c('primary-t1'))
    sets = collections.defaultdict(list)
    for k in mine:
        if k in modeled and k not in related:
            sets[modeled[k]].append(k)
    for i, ms in enumerate(sorted(sets)):
        box = 'm%d' % i
        table(g, box, [class_cell(g, lib, k, 'p%d' % j)
                       for j, k in enumerate(sets[ms])], g.c('ochre'),
              columns=2)
        for k in sets[ms]:
            keys[k] = box
        for c in ms:
            g.edge('c:' + c, box, color=g.c('primary-t1'))
    for x in sorted(related - set(mine)):
        if x.startswith('x:'):
            g.node(x, label=x[2:], style='filled', fillcolor=g.c('canvas'),
                   color=g.c('muted'))
        else:
            class_node(g, lib, x, foreign=man.chapter(lib.classes[x].path))
        keys[x] = x
    for a, b, kind in edges:
        style = dict(
            base=dict(arrowhead='onormal', color=g.c('primary'),
                      penwidth='1'),
            crtp=dict(arrowhead='onormal', color=g.c('primary'),
                      style='dashed'),
            holds=dict(dir='back', arrowtail='diamond',
                       color=g.c('ochre')),
            default=dict(style='dashed', arrowhead='vee',
                         color=g.c('muted')))[kind]
        g.edge(keys[a], keys[b], **style)
    others = [k for k in mine if k not in keys]
    if others:
        table(g, 'others', [class_cell(g, lib, k, 'o%d' % j)
                            for j, k in enumerate(others)], g.c('ochre'),
              title='the other classes' if keys else None)
    return g, dict(classes=len(mine), concepts=len(concepts),
                   modeled=len(modeled), relations=len(edges))


def effects_label(lib, e):
    """the role of the event e and its effects, as its static members
    declare them"""
    body = flat(lib.classes[e].body[1:-1])
    out = []
    m = re.search(r'\brole\s*=([^;]*);', body)
    if m:
        out += re.findall(r'Role::(\w+)', m.group(1))
    m = re.search(r'\beffects\s*=([^;]*);', body)
    if m:
        fx = re.findall(r'effect::(\w+)', m.group(1))
        out.append(' | '.join(fx) if fx else (
            'none' if re.search(r'\b0u?\b', m.group(1)) else 'as its event'))
    return ', '.join(out)


def draw_layer(lib):
    """the layer of the typed modifications: the policies and the subjects
    they bind, the events of mod with their aliases, their attributes and
    the wrappers of the events of inner blocks, and the other classes of
    the layer"""
    g = Graph(rankdir='LR', ranksep='0.4', nodesep='0.14')
    # the policies in a table, a row each: the policy and the subjects of
    # mod::detail that it binds, by the number of its observers
    subjects, cells = [], []
    for i, p in enumerate(lib.policies):
        d = lib.classes.get(p) or lib.specs[p][0]
        subjects += [x for x in lib.binds[p] if x not in subjects]
        cells += [('p%d' % i, html(short(p)), tip(d), g.c('ochre-t3')),
                  ('b%d' % i, html(', '.join(x.split('::')[-1]
                                             for x in lib.binds[p])),
                   tip(d), g.c('canvas'))]
    table(g, 'policies', cells, g.c('ochre'), columns=2,
          title='the policies and the subjects they bind')
    events = [e for e in lib.events if e.startswith('mod::')]
    events.sort(key=lambda e: lib.classes[e].line)
    wrappers = [e for e in events
                if re.search(r'\busing\s+event\s*=', lib.classes[e].body)]
    plain = [e for e in events if e not in wrappers]
    attrs = list(lib.attributes)
    # the events in a table, a row each: the event and its aliases, its
    # role and its effects, an asterisk on those of an attribute
    cells = []
    for i, e in enumerate(plain):
        names = [short(e)] + sorted(short(a) for a in lib.mod_aliases[e])
        star = re.search(r'\busing\s+attribute\s*=', lib.classes[e].body)
        role, _, fx = effects_label(lib, e).partition(', ')
        cells += [('e%d' % i, html(names[0]) + ('*' if star else '') + (
                       '<BR/><FONT POINT-SIZE="9">%s</FONT>'
                       % html(', '.join(names[1:])) if len(names) > 1
                       else ''), tip(lib.classes[e]), g.c('primary-t5')),
                  ('r%d' % i, role, tip(lib.classes[e]), g.c('canvas')),
                  ('f%d' % i, html(fx), tip(lib.classes[e]), g.c('canvas'))]
    table(g, 'events', cells, g.c('primary'), columns=3,
          title='the events of mod: role, effects')
    for e in wrappers:
        g.node(e, label=short(e), fillcolor=g.c('primary-t3'),
               tooltip=tip(lib.classes[e]))
    for a in sorted(lib.inner_aliases):
        g.node(a, label=short(a), fillcolor=g.c('primary-t6'),
               style='rounded,filled,dashed',
               tooltip=tip(lib.entity[a]))
    for a, t in sorted(lib.inner_aliases.items()):
        g.edge(a, t, style='dashed', arrowhead='vee', color=g.c('primary'))
    for e in wrappers:
        g.edge(e, 'events', color=g.c('primary'), label=' event')
    for i, p in enumerate(lib.policies):
        for e in wrappers:
            if any(e in lib.mentions((lib.entity.get(x) or
                                      lib.specs[x][0]).body, ('mod',))
                   for x in lib.binds[p]):
                g.edge(('policies', 'b%d' % i), e, color=g.c('ochre'),
                       label=' sends')
    if attrs:
        table(g, 'attributes', [('a%d' % i, short(a), tip(lib.classes[a]),
                                 g.c('canvas'))
                                for i, a in enumerate(attrs)],
              g.c('muted'), columns=2, title='the attributes A')
        g.edge('events', 'attributes', arrowhead='vee', style='dashed',
               color=g.c('muted'), label=' *')
    rest = [k for k in sorted(lib.layer, key=lambda k: short(k).lower())
            if k not in events and k not in lib.policies and
            k not in attrs and k in lib.classes]
    table(g, 'rest', [('r%d' % i, html(short(k)), tip(lib.classes[k]),
                       g.c('ochre-t5'))
                      for i, k in enumerate(rest)], g.c('ochre'),
          title='the other classes of Modification.h', columns=4)
    return g, dict(policies=len(lib.policies), subjects=len(subjects),
                   events=len(plain), wrappers=len(wrappers),
                   attributes=len(attrs), rest=len(rest))


def draw_emitters(lib, man):
    """the structures that send events, by chapter, in a table with a column
    per event of mod they send, in the order of the declarations, and the
    events of their own in the last column"""
    g = Graph(rankdir='LR')
    rows = sorted(lib.emitters, key=lambda k: (
        man.chapter(lib.classes[k].path), short(k)))
    used = {e for es in lib.emitters.values() for e in es}
    events = sorted((e for e in used if e.startswith('mod::')),
                    key=lambda e: lib.classes[e].line)
    head = ''.join('<TD BGCOLOR="%s" TITLE="%s"><FONT POINT-SIZE="9">%s'
                   '</FONT></TD>' % (g.c('primary-t5'),
                                     tip(lib.classes[e]), html(short(e)[5:]))
                   for e in events)
    out = ['<TR><TD BORDER="0" ALIGN="LEFT"><I>structure (chapter)</I></TD>'
           '%s<TD BGCOLOR="%s" ALIGN="LEFT"><FONT POINT-SIZE="9">its own '
           'events</FONT></TD></TR>' % (head, g.c('canvas'))]
    for k in rows:
        es = lib.emitters[k]
        own = [e.split('::')[-1] for e in es if not e.startswith('mod::')]
        cells = ''.join('<TD>%s</TD>' % ('&#9679;' if e in es else '')
                        for e in events)
        own = ('<FONT POINT-SIZE="9">%s</FONT>' % html(', '.join(own))
               if own else '')
        out.append('<TR><TD BGCOLOR="%s" ALIGN="LEFT" TITLE="%s">%s (%d)'
                   '</TD>%s<TD ALIGN="LEFT">%s</TD></TR>'
                   % (g.c('primary-t4'), html(tip(lib.classes[k])),
                      html(short(k)), man.chapter(lib.classes[k].path),
                      cells, own))
    g.node('emitters', shape='plain', style='', fontcolor=g.c('primary'),
           label='<<TABLE BORDER="0" CELLBORDER="1" CELLSPACING="0" '
           'CELLPADDING="4" COLOR="%s">%s</TABLE>>'
           % (g.c('ink-t4'), ''.join(out)))
    return g, dict(structures=len(rows), events=len(events),
                   own=len(used) - len(events))


def plural(n, one, many=None):
    return '%d %s' % (n, one if n == 1 else many or one + 's')


def draw_overview(lib, man):
    """the overview of the README: the abstract data types, the chapters by
    part with the number of their classes and of those that send events,
    and the layer of the typed modifications"""
    g = Graph(rankdir='LR', size=11, ranksep='0.6', nodesep='0.1')
    count = collections.Counter(man.chapter(d.path)
                                for k, d in lib.classes.items()
                                if k not in lib.layer)
    sends = collections.Counter(man.chapter(lib.classes[k].path)
                                for k in lib.emitters)
    adt = [c for c in sorted(lib.concepts)
           if lib.concepts[c].path == 'ADT.h' and
           lib.concept_chapter(c, man) != 1]
    g.cluster('adt', 'the abstract data types')
    for c in adt:
        n = sum(lib.models(k, c) for k, d in lib.classes.items()
                if man.chapter(d.path) == lib.concept_chapter(c, man))
        g.node('c:' + c, label='%s\n%s' % (c, plural(n, 'model')),
               fillcolor=g.c('primary-t3'))
    g.end()
    # the chapters in one table, by part, so that their order is that of the
    # manual and every edge reaches a row from its own side
    rows = []
    for part in man.parts:
        rows.append('<TR><TD BORDER="0" ALIGN="LEFT"><I>%s</I></TD></TR>'
                    % html(part))
        for ch in sorted(c for c in man.part if man.part[c] == part):
            rows.append(
                '<TR><TD PORT="ch%d" BGCOLOR="%s" ALIGN="LEFT" TITLE="%s">'
                '%s <FONT POINT-SIZE="9">(%s%s)</FONT></TD></TR>'
                % (ch, g.c('primary-t4') if sends[ch] else g.c('ochre-t5'),
                   html(man.name(ch)), html(man.name(ch)),
                   plural(count[ch], 'class', 'classes'),
                   ', %d %s events' % (sends[ch], 'sends' if sends[ch] == 1
                                       else 'send') if sends[ch] else ''))
    g.node('chapters', shape='plain', style='', label='<<TABLE BORDER="0" '
           'CELLBORDER="1" CELLSPACING="2" CELLPADDING="3" COLOR="%s">%s'
           '</TABLE>>' % (g.c('ochre'), ''.join(rows)))
    for c in adt:
        ch = lib.concept_chapter(c, man)
        g.edge('c:' + c, ('chapters', 'ch%d' % ch, 'w'),
               color=g.c('primary-t1'))
    g.cluster('layer', 'the typed modifications')
    g.node('policies', label='%s\n%s' % (
        plural(len(lib.policies), 'policy', 'policies'),
        ', '.join(short(p) for p in lib.policies[:3]) + ', ...'),
        fillcolor=g.c('ochre-t3'), color=g.c('ochre'))
    g.node('events', label='%s of mod\n%s that send events' % (
        plural(len([e for e in lib.events if e.startswith('mod::')]),
               'event'), plural(len(lib.emitters), 'structure')),
        fillcolor=g.c('primary-t5'))
    g.edge('policies', 'events', color=g.c('ochre'))
    g.end()
    for ch in sorted(sends):
        g.edge(('chapters', 'ch%d' % ch, 'e'), 'events', color=g.c('gold'),
               penwidth='1')
    return g


# --------------------------------------------------------------------------- #
#    The page                                                                 #
# --------------------------------------------------------------------------- #

INTRO = """# Class taxonomy

The structures of ADS are class templates over the types of their items and
over their policies, and its abstract data types are C++20 concepts, which a
class satisfies by the members it declares rather than by a base. Hence the
library has few classes derived from others, and its structure is mostly
that of (i) the concepts and their refinements, (ii) the classes that a
class holds or takes as the default of a parameter and (iii) the layer of
the typed modifications, by which a structure tells its changes to its
observers. The graphs below draw it from the headers of `include/ADS`,
which `docs/taxonomy.py` reads as text (nothing is compiled) at each build
of this site; a concept or a class added to a header appears in them with
no further change. A graph opened alone (by clicking it) gives, with the
pointer over a node, the header and the line that declare it.

We remark that the reading is syntactic, and therefore approximate. A class
is drawn as a model of a concept when it declares every member (two at
least) that the concept requires of its first parameter: this is what the
compiler checks for most concepts of ADS, but not for all of them (e.g.,
the type of a result is not checked). Also, only the public classes are
drawn, i.e., those of the namespace `ADS` and of the namespaces nested in
it other than `detail`, out of the folders `impl` and of the sections hidden
from this reference, as in the map of the structures of chapter 1 of the
manual. Hence a base in `detail` (e.g., the one that `BinaryTrie` and
`XFastTrie` share) is not drawn.

## The concepts

:::{{figure}} taxonomy/taxonomy-concepts.svg
:target: ../_images/taxonomy-concepts.svg
:alt: The concepts of ADS and their refinements

The {concepts} concepts, a box per chapter of the manual (the abstract data
types of `ADT.h` in the chapter of their area). A solid arrow goes from a
concept to one that refines it, i.e., that requires it of its own parameter
as a term of its definition ({refines} arrows), and a dashed one goes to a
concept that names it otherwise ({uses} arrows). The darker the violet, the
less refined the concept; the concepts that neither refine another nor are
refined are in the table of their chapter.
:::

## The classes by chapter

Each graph below holds the public classes that a chapter of the manual
describes ({classes} in all, those of the typed modifications apart). The
concepts of the chapter are on the violet, as in the graph above, with an
arrow to each class that models them (only the most refined ones of a
class), and the classes that model the same concepts and relate to no other
class share a table. A hollow triangle goes from a class to a class it
derives from (dashed when the base takes the derived class as a parameter,
i.e., CRTP), a diamond from a class to a class it holds as a data member,
and a dashed arrow to a class that a parameter of its template takes by
default. A class of another chapter has square corners and the number of
its chapter, and a base of the standard library or of LEMON is named alone.
The classes on the violet send typed modifications (see below), and those
that relate to no other class and model no concept of the chapter are in a
last table.

"""

LAYER = """## The typed modifications

:::{{figure}} taxonomy/taxonomy-modifications.svg
:target: ../_images/taxonomy-modifications.svg
:alt: The policies, the subjects and the events of Modification.h

The layer of `Modification.h`. On the left, the {policies} policies that a
structure takes as the parameter of its subject, each with the classes of
`mod::detail` that its member `bind` names ({subjects} in all), through the
metafunctions that choose among them (e.g., `Static<>` with no observer
binds the empty `NoSubject`). On the right, the {events} events of `mod`
with their aliases, their role and their effects, an asterisk on those that
carry an attribute (one of the {attributes} empty classes beside them). In
the middle, the {wrappers} events of an inner block, which wrap an event of
`mod`, with an arrow from the policy whose subjects send them to the outer
structure. The other {rest} classes of the header (the batches, the
channels, the adapters of the observers, the policies of the
reoptimization, and so on) are in the table.
:::

:::{{figure}} taxonomy/taxonomy-emitters.svg
:target: ../_images/taxonomy-emitters.svg
:alt: The structures that send events and the events of each one

The {structures} structures that send events, with the chapter that
describes them, and the events of their list `modifications`: a dot for each
of the {mod} events of `mod` they send, and by name those of their own (the
events of a graph, or those whose type a bridge spells in a namespace
`detail`).
:::

## The executors

The executors and the runtime of the long-lived workers form no hierarchy
of their own. They are among the classes of chapter 25, in its graph above:
the models of `Executor` and of `WorkerExecutor` (`ThreadPool` holds an
`EventCount` of chapter 24), and those of `ChannelFamily`, one of which
`Mailbox` takes by default.
"""


def page(lib, man, families, layer, emit):
    out = INTRO.format(
        concepts=len(lib.concepts), refines=len(lib.refines),
        uses=len(lib.uses),
        classes=sum(n['classes'] for n in families.values()))
    for ch, n in families.items():
        if not n['classes']:
            continue
        out += ('### %s\n\n:::{figure} taxonomy/taxonomy-chapter-%d.svg\n'
                ':target: ../_images/taxonomy-chapter-%d.svg\n:alt: The '
                'classes of chapter %d\n\n%s, %s and %s.\n:::\n\n'
                % (man.name(ch), ch, ch, ch,
                   plural(n['classes'], 'class', 'classes'),
                   plural(n['concepts'], 'concept'),
                   plural(n['relations'], 'relation')))
    return out + LAYER.format(mod=emit['events'],
                              structures=emit['structures'], **layer)


def write_svg(name, g, counts):
    svg, dot = g.svg()
    with open(os.path.join(FIGURES, 'taxonomy-%s.svg' % name), 'w',
              encoding='utf-8') as f:
        f.write(svg)
    if counts:
        print('%-14s %4d nodes %4d edges %s' % (
            name, len(re.findall(r'^"[^"]*" \[', dot, re.M)),
            len(re.findall(r'^"[^"]*"(?::"[^"]*")? -> ', dot, re.M)),
            re.search(r'<svg width="(\w+)" height="(\w+)"', svg).groups()))


def main(counts=False):
    lib, man = Library(), Manual()
    os.makedirs(FIGURES, exist_ok=True)
    os.makedirs(os.path.dirname(OVERVIEW), exist_ok=True)
    write_svg('concepts', draw_concepts(lib, man), counts)
    families = {}
    for ch in sorted(man.title):
        g, n = draw_family(lib, man, ch)
        families[ch] = n
        if n['classes']:
            write_svg('chapter-%d' % ch, g, counts)
    g, layer = draw_layer(lib)
    write_svg('modifications', g, counts)
    g, emit = draw_emitters(lib, man)
    write_svg('emitters', g, counts)
    svg, dot = draw_overview(lib, man).svg()
    with open(OVERVIEW, 'w', encoding='utf-8') as f:
        f.write(svg)
    if counts:
        print('overview', re.search(r'<svg width="(\w+)" height="(\w+)"',
                                    svg).groups())
        for ch, n in families.items():
            print(ch, n)
        print(layer, emit)
    with open(os.path.join(OUT, 'taxonomy.md'), 'w', encoding='utf-8') as f:
        f.write(page(lib, man, families, layer, emit))


if __name__ == '__main__':
    main('--counts' in sys.argv[1:])

###############################################################################
#                             End of taxonomy.py                              #
###############################################################################
