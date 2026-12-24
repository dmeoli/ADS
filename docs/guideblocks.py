#!/usr/bin/env python3
###############################################################################
#                               guideblocks.py                                #
#                                                                             #
# Extracts the blocks of code of a guide in Markdown that a comment marks for #
# the continuous integration, so that a job runs the commands that the guide  #
# gives to its readers instead of a copy of them. A block is marked by a      #
# comment on the line before its fence (blank lines between them allowed):    #
#                                                                             #
#   <!-- ci: <channel> -->             a shell block, run as it is            #
#   <!-- ci: <channel> <file> -->      a file that the reader writes, e.g.,   #
#                                      CMakeLists.txt or conanfile.txt        #
#                                                                             #
# The comment is invisible on GitHub, on the site of MkDocs and in the PDF.   #
# For the channels given, in their order, the files are written into the      #
# folder given and the shell blocks are joined into <folder>/guide.sh, each   #
# in a subshell (a "cd" of one block does not move the next one), which the   #
# job runs from that folder with bash -eux; it fails if a channel has no      #
# block, so that a channel renamed or dropped by the guide is noticed.        #
#                                                                             #
#   python3 docs/guideblocks.py <guide.md> <folder> <channel>...              #
#   python3 docs/guideblocks.py <guide.md> --list                             #
###############################################################################

import pathlib
import re
import sys

MARK = re.compile(r"^<!--\s*ci:\s*([\w.+-]+)(?:\s+([\w./+-]+))?\s*-->\s*$")
FENCE = re.compile(r"^(```+|~~~+)")


def blocks(path):
    """( channel , file or None , text ) of each marked block of the guide"""
    lines = pathlib.Path(path).read_text(encoding="utf-8").split("\n")
    out, i = [], 0
    while i < len(lines):
        m = MARK.match(lines[i].strip())
        i += 1
        if not m:
            continue
        while i < len(lines) and not lines[i].strip():
            i += 1
        f = FENCE.match(lines[i].lstrip()) if i < len(lines) else None
        if not f:
            sys.exit("%s:%d: the mark of %s is not followed by a block"
                     % (path, i, m.group(1)))
        indent = len(lines[i]) - len(lines[i].lstrip())
        fence, body = f.group(1), []
        i += 1
        while i < len(lines) and not lines[i].strip().startswith(fence):
            body.append(lines[i][indent:])
            i += 1
        i += 1
        out.append((m.group(1), m.group(2), "\n".join(body) + "\n"))
    return out


def main(argv):
    if len(argv) == 3 and argv[2] == "--list":
        for channel, name, _ in blocks(argv[1]):
            print(channel, name or "guide.sh")
        return 0
    if len(argv) < 4:
        sys.exit("usage: guideblocks.py <guide.md> <folder> <channel>...")
    found = blocks(argv[1])
    folder = pathlib.Path(argv[2])
    folder.mkdir(parents=True, exist_ok=True)
    script = []
    for channel in argv[3:]:
        mine = [b for b in found if b[0] == channel]
        if not mine:
            sys.exit("guideblocks.py: no block of %s in %s"
                     % (channel, argv[1]))
        for _, name, text in mine:
            if name:
                (folder / name).parent.mkdir(parents=True, exist_ok=True)
                (folder / name).write_text(text, encoding="utf-8")
            else:
                script.append("# %s\n(\n%s)\n" % (channel, text))
    (folder / "guide.sh").write_text("".join(script), encoding="utf-8")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))

###############################################################################
#                           End of guideblocks.py                             #
###############################################################################
