#!/usr/bin/env python3
###############################################################################
#                                 numcheck.py                                 #
#                                                                             #
# Checks the numbering of the manual, which is written by hand [see           #
# MAINTENANCE.md, section 2]: in each chapter (and appendix), the sections of #
# each level, and the lemmas, the theorems, the corollaries, the remarks, the #
# algorithms, the tables, the figures and the equations (\tag), each kind by  #
# a counter of its own, numbered 1, 2, ... in the order of the text, with     #
# the number of the chapter in front; the anchor of each item equal to its    #
# number (lem-8-37 for Lemma 8.37, fig-8-37 for Figure 8.37, sec-8-12-7 for   #
# the section 8.12.7), whatever attributes follow the anchor of a figure;     #
# every anchor of the manual unique, since the PDF joins the chapters into    #
# one document; every link to FILE.md#id or to #id resolved; and the text of  #
# a link that names an item ("Lemma 8.37", "Figure 8.36", "§8.12.7") equal    #
# to the item that the link points to. The fenced code blocks are skipped.    #
# A page that a chapter includes whole by --8<-- (e.g., the guide             #
# guide/installing.md of appendix D) is read in the place of its line, while  #
# the snippets of generated/ are not.                                         #
# It prints each fault as FILE:LINE: and exits with 1 if there is any.        #
#                                                                             #
# Usage: python3 numcheck.py <folder of the manual>                           #
###############################################################################

import pathlib
import re
import sys

# the label of a numbered item, by the prefix of its anchor
KIND = {"lem": "Lemma", "thm": "Theorem", "cor": "Corollary",
        "rem": "Remark", "alg": "Algorithm", "tab": "Table",
        "fig": "Figure"}
WORD = {w: k for k, w in KIND.items()}
WORD.update({"Lemmas": "lem", "Theorems": "thm", "Figures": "fig",
             "Tables": "tab", "Algorithms": "alg"})

FENCE = re.compile(r"^(```|~~~)")
PAGE = re.compile(r'^--8<--\s+"((?!generated/)[^"]+\.md)"\s*$')
HEADING = re.compile(r"^(#{1,6})\s+(.*?)\s*(?:\{#([\w-]+)[^}]*\})?\s*$")
CHAPTER = re.compile(r"^(?:Appendix\s+)?([0-9]+|[A-Z])\.\s")
SECTION = re.compile(r"^((?:[0-9]+|[A-Z])(?:\.[0-9]+)+)\s")
SPAN = re.compile(r'<span id="([\w-]+)"></span>')
ITEM = re.compile(r'<span id="((lem|thm|cor|rem|alg|tab)-[\w-]+)"></span>'
                  r'\s*\*\*(Lemma|Theorem|Corollary|Remark|Algorithm|Table)'
                  r'\s+([0-9A-Z]+\.[0-9]+)\b')
FIGURE = re.compile(r"^!\[Figure\s+([0-9A-Z]+\.[0-9]+)\.")
FIGID = re.compile(r"\]\([^)]*\)\{#(fig-[\w-]+)")
ATTR = re.compile(r"\{#([\w-]+)[^}]*\}")
TAG = re.compile(r"\\tag\{([0-9A-Z]+\.[0-9]+)\}")
LINK = re.compile(r"(?<!!)\[((?:[^\[\]]|\[[^\[\]]*\])*)\]"
                  r"\(([\w.-]*\.md)?#([\w-]+)\)")
NAMED = re.compile(r"^(Lemmas?|Theorems?|Corollary|Remark|Algorithms?|"
                   r"Tables?|Figures?)\s+([0-9A-Z]+\.[0-9]+)$|"
                   r"^§\s*((?:[0-9]+|[A-Z])(?:\.[0-9]+)*)$")


def lines_of(path):
    """( number , line ) of the lines outside the fenced code blocks, with
    the lines of a page that the file includes whole (a guide written once,
    e.g., guide/installing.md) in place of its line --8<--, each numbered as
    that line; the snippets of generated/ are left out"""
    out, fenced = [], False
    for n, line in enumerate(path.read_text(encoding="utf-8").split("\n"),
                             1):
        if FENCE.match(line.lstrip()):
            fenced = not fenced
            continue
        if fenced:
            continue
        m = PAGE.match(line)
        if m:
            root = path.parent.parent if path.parent.name == "chapters" \
                else path.parent
            out += [(n, x) for _, x in lines_of(root / m.group(1))]
        else:
            out.append((n, line))
    return out


def joined(lines):
    """the text of the lines, and the line of each offset"""
    text, starts = "", []
    for n, line in lines:
        starts.append((len(text), n))
        text += line + "\n"
    return text, starts


def line_at(starts, offset):
    lo, hi = 0, len(starts) - 1
    while lo < hi:
        mid = (lo + hi + 1) // 2
        if starts[mid][0] <= offset:
            lo = mid
        else:
            hi = mid - 1
    return starts[lo][1]


def dashed(number):
    return number.replace(".", "-")


def main():
    root = pathlib.Path(sys.argv[1])
    files = [root / "index.md"] + sorted((root / "chapters").glob("*.md"))
    errors = []
    anchors = {}  # name of the file -> { anchor: line }
    where = {}  # anchor -> ( name of the file , line ), the first one
    items = {}  # ( name of the file , anchor ) -> text of the item

    def fault(f, n, msg):
        errors.append("%s:%d: %s" % (f.relative_to(root), n, msg))

    def anchor(f, n, a):
        anchors.setdefault(f.name, {})
        if a in where:
            g, m = where[a]
            fault(f, n, "anchor %s also at %s:%d" % (a, g, m))
        else:
            where[a] = (f.name, n)
        anchors[f.name][a] = n

    for f in files:
        lines = lines_of(f)
        anchors.setdefault(f.name, {})
        chapter = None
        counters = {}
        sections = []  # the number of the last section of each level
        for j, (n, line) in enumerate(lines):
            h = HEADING.match(line)
            if h:
                level, title, a = len(h.group(1)), h.group(2), h.group(3)
                if level == 1:
                    m = CHAPTER.match(title)
                    chapter = m.group(1) if m else None
                    if chapter and a not in ("ch-" + chapter,
                                             "app-" + chapter):
                        fault(f, n, "chapter %s with the anchor %s"
                              % (chapter, a))
                    sections, counters = [], {}
                elif chapter:
                    m = SECTION.match(title)
                    if m:
                        number = m.group(1).split(".")
                        depth = len(number) - 1
                        want = [chapter] + sections[:depth - 1]
                        want += [str(int(sections[depth - 1]) + 1)
                                 if len(sections) >= depth else "1"]
                        if number != want:
                            fault(f, n, "section %s after %s, expected %s"
                                  % (m.group(1),
                                     ".".join([chapter] + sections),
                                     ".".join(want)))
                        sections = number[1:]
                        if a != "sec-" + dashed(m.group(1)):
                            fault(f, n, "section %s with the anchor %s"
                                  % (m.group(1), a))
                        items[(f.name, a)] = "§" + m.group(1)
                if a:
                    anchor(f, n, a)
            for m in SPAN.finditer(line):
                anchor(f, n, m.group(1))
            if not h:
                for m in ATTR.finditer(line):
                    anchor(f, n, m.group(1))
            found = []
            for m in ITEM.finditer(line):
                found.append((m.group(2), m.group(4), m.group(1)))
            fig = FIGURE.match(line)
            if fig:
                # the caption may go on over the next lines of its paragraph
                para = line
                for _, more in lines[j + 1:]:
                    if not more.strip():
                        break
                    para += " " + more
                i = FIGID.search(para)
                found.append(("fig", fig.group(1), i.group(1) if i else None))
            for kind, number, a in found:
                c, k = number.split(".")
                if chapter is None or c != chapter:
                    fault(f, n, "%s %s in chapter %s"
                          % (KIND[kind], number, chapter))
                    continue
                counters[kind] = counters.get(kind, 0) + 1
                if int(k) != counters[kind]:
                    fault(f, n, "%s %s, expected %s.%d"
                          % (KIND[kind], number, chapter, counters[kind]))
                    counters[kind] = int(k)
                if a != kind + "-" + dashed(number):
                    fault(f, n, "%s %s with the anchor %s"
                          % (KIND[kind], number, a))
                if a:
                    items[(f.name, a)] = KIND[kind] + " " + number
            for m in TAG.finditer(line):
                c, k = m.group(1).split(".")
                if chapter is None or c != chapter:
                    fault(f, n, "equation (%s) in chapter %s"
                          % (m.group(1), chapter))
                    continue
                counters["eq"] = counters.get("eq", 0) + 1
                if int(k) != counters["eq"]:
                    fault(f, n, "equation (%s), expected (%s.%d)"
                          % (m.group(1), chapter, counters["eq"]))
                    counters["eq"] = int(k)

    # the links, read on the text joined, since their text may span lines
    for f in files:
        text, starts = joined(lines_of(f))
        for m in LINK.finditer(text):
            name = m.group(2) or f.name
            if name == "index.md" or name.startswith("../"):
                name = pathlib.Path(name).name
            n = line_at(starts, m.start())
            if name not in anchors:
                fault(f, n, "link to the missing file %s" % name)
                continue
            if m.group(3) not in anchors[name]:
                fault(f, n, "link to the missing anchor %s#%s"
                      % (name, m.group(3)))
                continue
            label = " ".join(m.group(1).split())
            t = NAMED.match(label)
            item = items.get((name, m.group(3)))
            if not t or item is None:
                continue
            if t.group(3):
                said = "§" + t.group(3)
            else:
                said = KIND[WORD[t.group(1)]] + " " + t.group(2)
            if said != item:
                fault(f, n, "link [%s] to %s#%s, which is %s"
                      % (label, name, m.group(3), item))

    for e in errors:
        print(e)
    print("numcheck: %d files, %d anchors, %d faults"
          % (len(files), len(where), len(errors)), file=sys.stderr)
    return 1 if errors else 0


if __name__ == "__main__":
    sys.exit(main())

###############################################################################
#                            End File numcheck.py                             #
###############################################################################
