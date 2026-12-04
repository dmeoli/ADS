#!/usr/bin/env python3
###############################################################################
#                                 boxscan.py                                  #
#                                                                             #
# Checks the boxes of the comments of the files tracked by git (or of the     #
# files given): in a box opened by a rule (e.g., the line of # of the head of #
# this file), each line ends with its border in the column where the rule     #
# ends, and no line of a box goes past 80 columns; the banners of C++         #
# (/*---- ... ----*/) of a file all have the width that most of them have.    #
# The Markdown files, whose tables look like boxes, the results of the        #
# benchmarks and the files that are not text are skipped. It prints each      #
# fault as FILE:LINE: and exits with 1 if there is any.                       #
#                                                                             #
# Usage: python3 cmake/boxscan.py <root of the repository> [file ...]         #
###############################################################################

import collections
import os
import re
import subprocess
import sys

SKIP = ("results/", "build/", "extlib/src", "docs/doxygen/awesome/")
RULE = set("-=*~_#+")


def split_line(s):
    """( indentation , opener , body ) of a line of comment, or None"""
    ind = re.match(r"^([ \t]*)", s).group(1)
    rest = s[len(ind):]
    for op in ("/*", "//", "#", "*", "|"):
        if rest.startswith(op):
            return ind, op, rest[len(op):]
    return None


def is_rule(body):
    """whether the body of a line of comment is a rule"""
    b = body.strip()
    for cl in ("*/", "#", "*", "|", "//"):
        if b.endswith(cl):
            b = b[:-len(cl)].rstrip()
            break
    if len(b) < 10:
        return False
    rc = sum(1 for c in b if c in RULE)
    return rc >= 8 and b[0] in RULE and b[-1] in RULE and \
        rc >= 0.25 * len(b.replace(" ", ""))


def closer_of(line, opener):
    """( border , text before it ) of a line, or ( None , None )"""
    s = line.rstrip()
    for cl in (["*/"] if opener == "/*" else []) + ["#", "*", "|"]:
        if s.endswith(cl) and len(s) > len(cl):
            return cl, s[:-len(cl)]
    return None, None


def scan_lines(lines):
    """( line , kind , message ) of each fault of the boxes"""
    issues, n, i = [], len(lines), 0
    info = [split_line(line) for line in lines]
    while i < n:
        if info[i] is None:
            i += 1
            continue
        ind, op = info[i][0], info[i][1]
        j = i
        while j < n and info[j] is not None and info[j][0] == ind and \
                info[j][1] == op:
            j += 1
        rules = []
        for k in range(i, j):
            cl, _ = closer_of(lines[k], op)
            if is_rule(info[k][2]) and cl and (op != "/*" or cl == "*/"):
                if op == "#" and cl != "#":
                    continue
                if op == "*" and cl not in ("*", "|"):
                    continue
                rules.append((k, cl, len(lines[k].rstrip())))
        if rules and (j - i >= 2 or op == "/*"):
            cl0, col = rules[0][1], rules[0][2]
            for k in range(rules[0][0], rules[-1][0] + 1):
                s = lines[k].rstrip()
                cl, pre = closer_of(lines[k], op)
                if cl == cl0 and (pre.endswith((" ", "\t")) or
                                  is_rule(info[k][2]) or
                                  pre.rstrip() == ind + op):
                    if len(s) != col:
                        issues.append((k + 1, "border", "end col %d != box "
                                       "col %d" % (len(s), col)))
                    elif len(s) > 80:
                        issues.append((k + 1, "long", "box at %d" % col))
                elif len(rules) >= 2 and op != "/*":
                    issues.append((k + 1, "noborder",
                                   "line in box without border"))
        i = j
    return issues


def banner_widths(lines):
    """( line , width ) of each banner /*---...---*/"""
    out = []
    for k, line in enumerate(lines):
        s = line.rstrip()
        if re.match(r"^[ \t]*/\*[-= ]*.*?[-= ]*\*/$", s) and \
                s.lstrip().startswith("/*-") and s.endswith("-*/"):
            out.append((k + 1, len(s)))
    return out


def main():
    root = sys.argv[1]
    files = sys.argv[2:] or subprocess.run(
        ["git", "-C", root, "ls-files", "-z"], capture_output=True,
        check=True).stdout.decode().split("\0")
    faults = 0
    for f in files:
        if not f or f.endswith(".md") or f.startswith(SKIP):
            continue
        p = os.path.join(root, f)
        if not os.path.isfile(p) or os.path.islink(p):
            continue
        data = open(p, "rb").read()
        if b"\0" in data[:8000]:
            continue
        try:
            text = data.decode("utf-8")
        except UnicodeDecodeError:
            continue
        lines = text.replace("\r\n", "\n").split("\n")
        for ln, kind, msg in scan_lines(lines):
            print("%s:%d: %s: %s" % (f, ln, kind, msg))
            faults += 1
        widths = banner_widths(lines)
        if widths:
            common, count = collections.Counter(
                w for _, w in widths).most_common(1)[0]
            for ln, w in widths:
                if w != common:
                    print("%s:%d: banner: width %d != prevailing %d (%dx)"
                          % (f, ln, w, common, count))
                    faults += 1
    return 1 if faults else 0


if __name__ == "__main__":
    sys.exit(main())

###############################################################################
#                            End File boxscan.py                              #
###############################################################################
