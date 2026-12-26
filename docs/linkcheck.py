#!/usr/bin/env python3
###############################################################################
#                                linkcheck.py                                 #
#                                                                             #
# Checks the links between the three parts of the documentation, so that a    #
# section, a lemma or a class renamed on one side fails the build instead of  #
# leaving a dead link on the other:                                           #
#                                                                             #
# - each \manual{<chapter>,<anchor>,<text>} of the theory pages, of the main  #
#   page of Doxygen and of the headers names a chapter of the manual that has #
#   the anchor (a heading {#anchor} or an id="anchor"), on one line;          #
# - with --doxygen <dir>, each class that the manual links (the map of        #
#   manual/build/hooks.py, from the XML of Doxygen) has its page in <dir>,    #
#   and each name of a class written as code in the chapters is a name of     #
#   ADS or one of the EXTERNAL names of hooks.py;                             #
# - with --site <html>, after the site of the manual has been published by    #
#   mike into <html>/manual, each page of manual/latest has at its old path   #
#   under manual/ the page that sends there [see docs/redirects.py], and      #
#   each link of the pages of manual/latest to the Doxygen site names a page  #
#   of <html>/doxygen.                                                        #
#                                                                             #
# docs/build.sh runs it with --doxygen at the end of the build, and with      #
# --site when called as `bash docs/build.sh --links`; it prints each broken   #
# link and exits with 1 if there is any.                                      #
###############################################################################

import glob
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, 'manual', 'build'))
import hooks  # noqa: E402

CHAPTERS = os.path.join(ROOT, 'manual', 'chapters')
MANUAL = re.compile(r'\\manual\{([^,{}]*),([^,{}]*),([^,{}]*)\}')
DOXYGEN = hooks.DOXYGEN


def anchors(chapter, cache={}):
    """the anchors of a chapter of the manual, or None if it does not
    exist"""
    if chapter not in cache:
        path = os.path.join(CHAPTERS, chapter + '.md')
        if not os.path.exists(path):
            cache[chapter] = None
        else:
            text = open(path, encoding='utf-8').read()
            cache[chapter] = set(re.findall(r'\{#([\w.-]+)', text)) | \
                set(re.findall(r'id="([\w.-]+)"', text))
    return cache[chapter]


def manual_links():
    """the broken \\manual of the theory pages, of the main page and of the
    headers"""
    files = glob.glob(os.path.join(ROOT, 'docs', 'theory', '*.dox'))
    files += [os.path.join(ROOT, 'docs', 'doxygen', 'mainpage.dox')]
    for ext in ('h', 'tpp'):
        files += glob.glob(os.path.join(ROOT, 'include', '**', '*.' + ext),
                           recursive=True)
    bad = []
    for f in sorted(files):
        rel = os.path.relpath(f, ROOT)
        for i, line in enumerate(open(f, encoding='utf-8'), 1):
            if '\\manual{' not in line:
                continue
            good = MANUAL.findall(line)
            if len(good) != line.count('\\manual{'):
                bad.append('%s:%d: \\manual not of the form '
                           '{chapter,anchor,text} on one line' % (rel, i))
            for chapter, anchor, _ in good:
                a = anchors(chapter.strip())
                if a is None:
                    bad.append('%s:%d: no chapter %s' % (rel, i, chapter))
                elif anchor.strip() not in a:
                    bad.append('%s:%d: no anchor %s in %s'
                               % (rel, i, anchor, chapter))
    return bad


def classes(doxygen):
    """the classes that the manual links with no page on the Doxygen site,
    and the names of classes of the chapters that ADS does not have"""
    bad = []
    if not os.path.exists(hooks.XML):
        return ['%s: no XML of Doxygen' % os.path.relpath(hooks.XML, ROOT)]
    for name, url in sorted(hooks.api().items()):
        if url and not os.path.exists(
                os.path.join(doxygen, url[len(DOXYGEN):])):
            bad.append('%s: no page %s' % (name, url))
    for chapter, name in hooks.unknown_names():
        bad.append('manual/chapters/%s.md: `%s` is no name of ADS (a class '
                   'renamed, or a name to add to EXTERNAL of hooks.py)'
                   % (chapter, name))
    return bad


def to(page, old):
    """the address of a page of latest from its old path, as
    docs/redirects.py writes it; the index.html of mike sends to the
    folder"""
    rel = os.path.relpath(page, os.path.dirname(old)).replace(os.sep, '/')
    return rel[:-len('index.html')] if rel == 'latest/index.html' else rel


def site(html):
    """the old addresses of the manual that send nowhere, and the links of
    the manual to the Doxygen site that name no page"""
    bad = []
    manual = os.path.join(html, 'manual')
    latest = os.path.join(manual, 'latest')
    if not os.path.isdir(latest):
        return ['%s: no version latest of the manual' % latest]
    href = re.compile(r'href="([^"#]*)')
    for d, _, files in os.walk(latest):
        for f in files:
            if not f.endswith('.html'):
                continue
            page = os.path.join(d, f)
            rel = os.path.relpath(page, latest)
            old = os.path.join(manual, rel)
            if f != '404.html':
                if not os.path.exists(old):
                    bad.append('manual/%s: missing' % rel)
                elif to(page, old) not in open(old, encoding='utf-8').read():
                    bad.append('manual/%s: does not send to latest' % rel)
            for url in href.findall(open(page, encoding='utf-8').read()):
                if url.startswith(DOXYGEN) and not os.path.exists(
                        os.path.join(html, 'doxygen', url[len(DOXYGEN):])):
                    bad.append('manual/latest/%s: no page %s' % (rel, url))
    return bad


def main(argv):
    bad = manual_links()
    if argv[1:2] == ['--doxygen'] and len(argv) == 3:
        bad += classes(argv[2])
    elif argv[1:2] == ['--site'] and len(argv) == 3:
        bad += site(argv[2])
    elif len(argv) != 1:
        sys.exit('usage: linkcheck.py [--doxygen <dir> | --site <html>]')
    for b in bad:
        print(b)
    print('linkcheck.py: %d broken links' % len(bad))
    return 1 if bad else 0


if __name__ == '__main__':
    sys.exit(main(sys.argv))

###############################################################################
#                             End of linkcheck.py                             #
###############################################################################
