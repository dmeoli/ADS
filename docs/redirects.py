#!/usr/bin/env python3
###############################################################################
#                                redirects.py                                 #
#                                                                             #
# Writes the pages that keep the addresses of the site of the manual from     #
# before its versions working: the manual was published once at manual/, so   #
# that a link to manual/chapters/03-stack.html#sec-3-2 is now in the wild,    #
# while mike publishes it at manual/latest/chapters/03-stack.html. For each   #
# page of manual/latest, this writes at the same path under manual/ a page    #
# that sends the browser there, the fragment (#sec-3-2) and the query kept,   #
# by a script, with a refresh of HTML and a link for a browser without        #
# scripts. A file already at that path (the index.html of mike, which sends   #
# manual/ to latest, and versions.json) is left as it is, and so is the page  #
# 404.html. The workflow docs.yml runs it on the folder of the site after     #
# mike, and docs/linkcheck.py --site checks the pages it writes.              #
#                                                                             #
#   python3 docs/redirects.py <site>/manual [latest]                          #
###############################################################################

import os
import sys

PAGE = """<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="utf-8">
<title>Redirecting to the manual</title>
<link rel="canonical" href="{to}">
<meta name="robots" content="noindex">
<script>location.replace("{to}" + location.search + location.hash);</script>
<meta http-equiv="refresh" content="0; url={to}">
</head>
<body><p>The manual is now at <a href="{to}">{to}</a>.</p></body>
</html>
"""


def pages(root, version):
    """the pages of the version, as paths relative to it"""
    top = os.path.join(root, version)
    for d, _, files in os.walk(top):
        for f in files:
            if f.endswith('.html') and f != '404.html':
                yield os.path.relpath(os.path.join(d, f), top)


def target(rel, version):
    """the address of the page of the version, relative to the page that
    sends there"""
    return os.path.relpath(os.path.join(version, rel),
                           os.path.dirname(rel) or '.').replace(os.sep, '/')


def main(argv):
    if len(argv) not in (2, 3):
        sys.exit('usage: redirects.py <site>/manual [version]')
    root = argv[1]
    version = argv[2] if len(argv) == 3 else 'latest'
    n = 0
    for rel in sorted(pages(root, version)):
        out = os.path.join(root, rel)
        if os.path.exists(out):
            continue
        os.makedirs(os.path.dirname(out), exist_ok=True)
        with open(out, 'w', encoding='utf-8') as f:
            f.write(PAGE.format(to=target(rel, version)))
        n += 1
    print('redirects.py: %d pages to %s' % (n, version))
    return 0


if __name__ == '__main__':
    sys.exit(main(sys.argv))

###############################################################################
#                             End of redirects.py                             #
###############################################################################
