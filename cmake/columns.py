#!/usr/bin/env python3
###############################################################################
#                                 columns.py                                  #
#                                                                             #
# Checks that the lines which the commits after the revision BASE add (git    #
# diff BASE) stay within 79 columns, counted in characters. A line is let     #
# pass where it cannot be broken: a line with a URL, a line of one word, and  #
# in the Markdown a row of a table, a figure (whose caption is one line) and  #
# an include of --8<--; the files where long lines are the rule are skipped:  #
# the list of the tests, the results of the benchmarks, the TikZ sources of   #
# the figures, the rules of the shim of LEMON, the copied theme of Doxygen,   #
# the fonts and the files that the manuals share [see manual/MAINTENANCE.md]. #
# It prints each long line as FILE:LINE: and exits with 1 if there is any.    #
#                                                                             #
# Usage: python3 cmake/columns.py BASE                                        #
###############################################################################

import re
import subprocess
import sys

WIDTH = 79
SKIP = re.compile(r"^(test/tests\.txt|results/|manual/figures/.*\.tex$|"
                  r"manual/build/(fonts/|extra\.css|code-break\.js|"
                  r"text-size\.js|break-code\.lua)|docs/doxygen/awesome/|"
                  r"include/ADS/interop/lemon/shim/.*\.txt$)|"
                  r"\.(tsv|svg|pdf|png|jpg|ico|otf|ttf|woff2?)$")
FREE = re.compile(r"://|^\s*\S+\s*$")
FREE_MD = re.compile(r"^\s*(\||!\[|--8<--)")


def main():
    diff = subprocess.run(["git", "diff", "-U0", "--no-color",
                           "--no-ext-diff", sys.argv[1], "--"],
                          capture_output=True, check=True,
                          text=True, encoding="utf-8",
                          errors="replace").stdout
    name, line, long = None, 0, []
    for d in diff.split("\n"):
        if d.startswith("+++ "):
            name = d[6:] if d.startswith("+++ b/") else None
            continue
        m = re.match(r"^@@ -\S+ \+(\d+)", d)
        if m:
            line = int(m.group(1))
            continue
        if not d.startswith("+") or name is None:
            continue
        text = d[1:]
        if len(text) > WIDTH and not SKIP.search(name) and \
                not FREE.search(text) and \
                not (name.endswith(".md") and FREE_MD.match(text)):
            long.append("%s:%d: %d columns" % (name, line, len(text)))
        line += 1
    print("\n".join(long + ["columns.py: %d lines past %d columns"
                            % (len(long), WIDTH)]))
    return 1 if long else 0


if __name__ == "__main__":
    sys.exit(main())

###############################################################################
#                            End File columns.py                              #
###############################################################################
