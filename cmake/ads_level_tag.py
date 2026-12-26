#!/usr/bin/env python3
###############################################################################
#                              ads_level_tag.py                               #
#                                                                             #
# Checks that every inline function of include/ADS whose body checks a        #
# contract (ADS_PRE, ADS_POST, ADS_AUDIT, ADS_INVARIANT, ADS_CONTRACT_CHECK)  #
# or reads the level ADS_CONTRACTS carries ADS_LEVEL_TAG [see Contract.h] on  #
# its first declaration, and that no other function carries it; with --fix it #
# writes the missing tags, each in front of its declaration as an attribute,  #
# to be laid out by the format of the style, which knows the macro [see       #
# .clang-format], and removes those left over. Each header is parsed alone by #
# libclang (the module clang of pip, package libclang) at the level 3, with   #
# the headers of the clang++ on the PATH and the flags after --, and once     #
# more for each --with FLAGS (e.g., --with "-DADS_WITH_BOOST"), since a       #
# backend hides the code that it replaces; a header that parses in no         #
# configuration is named and skipped, and is an error with --strict. A        #
# function first declared by a friend declaration, which may carry no         #
# attribute, is named and left without the tag.                               #
#                                                                             #
# Usage: python3 cmake/ads_level_tag.py [--fix] [--strict] [-j N]             #
#                                       [--with FLAGS ...] [-- FLAGS]         #
###############################################################################

import argparse
import concurrent.futures
import os
import pathlib
import shlex
import shutil
import subprocess
import sys

import clang.cindex as ci

ROOT = pathlib.Path(__file__).resolve().parent.parent
INCLUDE = ROOT / "include"
TAG = "ADS_LEVEL_TAG"
CHECKS = {"ADS_PRE", "ADS_POST", "ADS_AUDIT", "ADS_INVARIANT",
          "ADS_CONTRACT_CHECK", "ADS_CONTRACTS"}
KINDS = {ci.CursorKind.FUNCTION_DECL, ci.CursorKind.CXX_METHOD,
         ci.CursorKind.CONSTRUCTOR, ci.CursorKind.DESTRUCTOR,
         ci.CursorKind.CONVERSION_FUNCTION, ci.CursorKind.FUNCTION_TEMPLATE}
# the files that define the macros of the contracts, and none of their uses
SKIP = {"ADS/Contract.h"}


def inside(path):
    """The path relative to include/, if the file is a header of ADS."""
    try:
        rel = pathlib.Path(path).resolve().relative_to(INCLUDE)
    except ValueError:
        return None
    rel = rel.as_posix()
    return rel if rel.startswith("ADS/") else None


def checked(cursor):
    """True if the body of the definition `cursor` names a check."""
    seen = False
    for t in cursor.get_tokens():
        if t.kind == ci.TokenKind.PUNCTUATION and t.spelling == "{":
            seen = True
        if seen and t.kind == ci.TokenKind.IDENTIFIER and \
           t.spelling in CHECKS:
            return True
    return False


def friendDecl(cursor):
    """True if `cursor` is a friend declaration that is not a definition."""
    if cursor.is_definition():
        return False
    lex, sem = cursor.lexical_parent, cursor.semantic_parent
    return (lex is not None and sem is not None and lex != sem and
            lex.kind in (ci.CursorKind.CLASS_DECL, ci.CursorKind.STRUCT_DECL,
                         ci.CursorKind.CLASS_TEMPLATE,
                         ci.CursorKind.CLASS_TEMPLATE_PARTIAL_SPECIALIZATION))


def headStart(cursor):
    """The (line, column) of the first token after the template header and
    the requires-clause of the declaration `cursor`, 1-based."""
    toks = list(cursor.get_tokens())
    i = 0
    while i < len(toks) and toks[i].spelling == "template":
        i += 1
        depth = 0
        while i < len(toks):
            s = toks[i].spelling
            if s == "<":
                depth += 1
            elif s == ">":
                depth -= 1
            elif s == ">>":
                depth -= 2
            elif s in "([{":
                j, d = i, 0
                while j < len(toks):
                    if toks[j].spelling in "([{":
                        d += 1
                    elif toks[j].spelling in ")]}":
                        d -= 1
                        if d == 0:
                            break
                    j += 1
                i = j
            i += 1
            if depth <= 0:
                break
        if i < len(toks) and toks[i].spelling == "requires":
            i += 1
            while i < len(toks):
                if toks[i].spelling == "!":
                    i += 1
                if toks[i].spelling == "requires":  # a requires-expression
                    i += 1
                    for o, c in (("(", ")"), ("{", "}")):
                        if i < len(toks) and toks[i].spelling == o:
                            d = 0
                            while i < len(toks):
                                d += (toks[i].spelling == o) - \
                                     (toks[i].spelling == c)
                                i += 1
                                if d == 0:
                                    break
                elif toks[i].spelling == "(":
                    d = 0
                    while i < len(toks):
                        if toks[i].spelling == "(":
                            d += 1
                        elif toks[i].spelling == ")":
                            d -= 1
                            if d == 0:
                                break
                        i += 1
                    i += 1
                else:
                    while i < len(toks) and (
                            toks[i].kind == ci.TokenKind.IDENTIFIER or
                            toks[i].spelling in ("::", "true", "false")):
                        i += 1
                    if i < len(toks) and toks[i].spelling == "<":
                        d = 0
                        while i < len(toks):
                            s = toks[i].spelling
                            d += {"<": 1, ">": -1, ">>": -2}.get(s, 0)
                            i += 1
                            if d <= 0:
                                break
                if i < len(toks) and toks[i].spelling in ("&&", "||"):
                    i += 1
                    continue
                break
    if i >= len(toks) or toks[i].spelling == "#":
        return None  # past the tokens, or in the definition of a macro
    loc = toks[i].location
    return loc.line, loc.column


def resourceDir():
    """The headers of the compiler (stddef.h, ...), which the wheel of
    libclang lacks: those of the clang++ found, as -resource-dir."""
    cxx = shutil.which("clang++")
    if cxx is None:
        return []
    d = subprocess.run([cxx, "-print-resource-dir"], capture_output=True,
                       text=True).stdout.strip()
    return [f"-resource-dir={d}"] if d else []


def visit(header, flags):
    """The functions of ADS that `header` defines: a dictionary from the
    place (file, line, column) of the first declaration to (name, need),
    `need` true if the body checks a contract, the friend declarations
    found, and the errors of the parse."""
    index = ci.Index.create()
    args = ["-x", "c++", "-std=c++20", f"-I{INCLUDE}", "-DADS_CONTRACTS=3",
            "-Wno-everything"] + flags
    src = f'#include "{header}"\n'
    try:
        tu = index.parse("unit.cpp", args=args,
                         unsaved_files=[("unit.cpp", src)],
                         options=ci.TranslationUnit.PARSE_INCOMPLETE)
    except ci.TranslationUnitLoadError as e:
        return {}, [], [str(e)]
    errors = [str(d) for d in tu.diagnostics
              if d.severity >= ci.Diagnostic.Error]
    found, friends = {}, []
    stack = [tu.cursor]
    while stack:
        c = stack.pop()
        for k in c.get_children():
            f = k.location.file
            if f is None or inside(f.name) is None:
                continue
            stack.append(k)
            if k.kind not in KINDS or not k.is_definition():
                continue
            ef = k.extent.start.file
            if ef is None or k.location.file.name != ef.name:
                continue  # a definition written by a macro
            canon = k.canonical
            cf = canon.location.file
            if cf is None or inside(cf.name) is None:
                continue
            name = f"{inside(cf.name)}:{canon.location.line}: " \
                   f"{k.displayname}"
            if friendDecl(canon):
                if checked(k):
                    friends.append(name)
                continue
            head = headStart(canon)
            if head is None:
                continue
            key = (inside(cf.name), head[0], head[1])
            found[key] = (name, found.get(key, (name, False))[1] or
                          checked(k))
    return found, friends, errors


def tagged(lines, line, col):
    """True if the declaration whose head is at (line, col) carries the tag:
    on the line of the head (which is the tag itself once written), or on
    the lines just above it that are not a comment, a blank line or the end
    of another declaration."""
    if TAG in lines[line - 1]:
        return True
    k = line - 2
    while k >= 0:
        t = lines[k].strip()
        if not t or t.startswith("//") or t.endswith((";", "{", "}", ":")):
            return False
        if TAG in t:
            return True
        if t.startswith("template") or t.startswith("[["):
            k -= 1
            continue
        return False
    return False


def fix(path, need, drop):
    """Writes the tags `need`, a list of (line, col), into the file `path`
    and removes those of `drop`."""
    lines = path.read_text(encoding="utf-8").split("\n")
    for line, col in sorted(need, reverse=True):
        text = lines[line - 1]  # in front of the head, as an attribute
        lines[line - 1] = text[:col - 1] + TAG + " " + text[col - 1:]
    for line, col in sorted(drop, reverse=True):
        text = lines[line - 1]
        if TAG in text[:col - 1]:
            lines[line - 1] = text.replace(TAG + " ", "", 1)
            continue
        k = line - 2
        while k >= 0 and TAG not in lines[k]:
            k -= 1
        if k >= 0 and lines[k].strip() == TAG:
            del lines[k]
        elif k >= 0:
            lines[k] = lines[k].replace(TAG + " ", "", 1)
    path.write_text("\n".join(lines), encoding="utf-8")


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--fix", action="store_true")
    ap.add_argument("--strict", action="store_true")
    ap.add_argument("--with", dest="configs", action="append", default=[])
    ap.add_argument("-j", type=int, default=os.cpu_count() or 1)
    ap.add_argument("flags", nargs="*")
    a = ap.parse_args()
    headers = sorted(inside(p) for p in (INCLUDE / "ADS").rglob("*.h"))
    headers = [h for h in headers if h not in SKIP]
    base = resourceDir() + a.flags
    configs = [base] + [base + shlex.split(w) for w in a.configs]
    found, friends, parsed, broken = {}, set(), set(), {}
    with concurrent.futures.ProcessPoolExecutor(a.j) as ex:
        for flags in configs:
            for h, (f, fr, err) in zip(headers,
                                       ex.map(visit, headers,
                                              [flags] * len(headers))):
                if err:  # an incomplete tree: its declarations not trusted
                    broken.setdefault(h, err[0])
                    continue
                parsed.add(h)
                friends.update(fr)
                for key, (name, need) in f.items():
                    old = found.get(key, (name, False))
                    found[key] = (name, old[1] or need)
    broken = {h: e for h, e in broken.items() if h not in parsed}
    need, drop = {}, {}
    cache = {}
    for (rel, line, col), (name, want) in sorted(found.items()):
        if rel not in cache:
            cache[rel] = (INCLUDE / rel).read_text(
                encoding="utf-8").split("\n")
        has = tagged(cache[rel], line, col)
        if want and not has:
            need.setdefault(rel, []).append((line, col, name))
        elif has and not want:
            drop.setdefault(rel, []).append((line, col, name))
    for h, e in sorted(broken.items()):
        print(f"{h}: not parsed ({e})", file=sys.stderr)
    for n in sorted(friends):
        print(f"{n}: first declared as a friend, left without {TAG}")
    count = sum(len(v) for v in need.values())
    extra = sum(len(v) for v in drop.values())
    if a.fix:
        for rel in sorted(set(need) | set(drop)):
            fix(INCLUDE / rel, [(l, c) for l, c, _ in need.get(rel, [])],
                [(l, c) for l, c, _ in drop.get(rel, [])])
        print(f"{count} tags written, {extra} removed, "
              f"{len(found)} functions seen")
        return 0
    for rel in sorted(need):
        for _, _, name in need[rel]:
            print(f"{name}: checks a contract without {TAG}")
    for rel in sorted(drop):
        for _, _, name in drop[rel]:
            print(f"{name}: {TAG} without a check")
    print(f"{len(found)} functions seen, {count} without {TAG}, "
          f"{extra} with it and no check, {len(broken)} headers not parsed")
    bad = count or extra or (a.strict and broken)
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
