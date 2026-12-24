# ADS User Manual — Maintenance Notes

*Internal document for whoever maintains this manual. It is excluded from
the MkDocs site and from the PDF build.*

---

## 1. What this is

A manual for ADS, the header-only C++20 library of algorithms and data
structures, written area by area (the plan is in `OUTLINE.md`). Single
source = Markdown under `manual/chapters/`, built to **both** a PDF
(Pandoc + LaTeX) and a web site (MkDocs Material), with the same
pipeline and the same conventions as the other manuals of its family, so
that they read as one.

---

## 2. Authoring conventions

- **Language:** scientific English, in the style of the papers of the
  group (long sentences built by subordination, hedges on the exact point
  of doubt, no marketing words, no bold for emphasis in the prose). Check
  a chapter on the PDF with the style checker before committing it.
- **Section numbering** is written by hand in the headings (`# 3. Stacks
  {#ch-3}`, `## 3.2 ... {#sec-3-2}`); LaTeX numbering is suppressed in
  `build/preamble.tex`. Number new sections by hand, without gaps.
- **Labeled items** carry an anchor, `<span id="..."></span>`, before
  their bold label, and are numbered by chapter: `lem-3-1` (Lemma 3.1),
  `alg-3-1`, `tab-3-1`, `rem-3-1`. Lemmas and theorems have separate
  counters, as in Morin's book (Lemma 3.1 and Theorem 3.1 can both exist),
  with the ids `lem-N-k` and `thm-N-k`. A figure instead takes its id on the
  image, in a paragraph of its own, `![Figure 3.1. caption](../figures/x.svg){#fig-3-1}`:
  a span in the same paragraph would stop Pandoc from making a figure, and
  the PDF would lose the caption. Equations are numbered with
  `\tag{3.1}` inside the display and cited as "(3.1)".
- **Cross-references** are Markdown links to `FILE.md#id`, from a chapter
  to a sibling file (`[§3.2](03-stack.md#sec-3-2)`); `build/crossref-link.lua`
  turns them into `\hyperref` in the PDF.
- **Citations** link to the anchor of the entry in
  `chapters/Z-bibliography.md`, as `[Morin 2013, §2.1](Z-bibliography.md#ref-morin2013)`;
  every entry has its DOI when it has one, and the entries are those of
  the `\see` lines of the headers.
- **No implementation code in a chapter.** An algorithm is shown by its
  pseudocode, which is never copied: it is included from `generated/` with
  a line `--8<-- "generated/<File>-<name>.pseudo.md"` alone in a paragraph,
  which MkDocs expands with `pymdownx.snippets` and Pandoc with
  `build/snippets.lua`. `build/snarf.py` writes these files from the
  `\class{pseudocode}` blocks of the comments of the headers (and writes
  `<File>-<name>.cpp` from the code between `//! [name]` markers, which only
  appendix A includes, in a fenced `cpp` block, since there the code itself
  is the subject); to change a pseudocode, change the header.
- **The only C++ of a chapter** is of two kinds, both written by hand and
  both checked mechanically against the headers by `build/declcheck.py`:
  (i) declaration blocks, the public members of a class or the signatures
  of the functions a user calls, whose first line is the marker
  `// declarations of <ADS/dir/File.h>` (more headers may follow in angle
  brackets, on further `//` lines past 79 columns), and whose declarations
  are copied from the named headers as they are there, defaults,
  `noexcept`, `constexpr` and `requires` clauses included (attributes, the
  macros that expand to them and `inline` may be dropped, a body may be
  written `{ ... }`, a base class may be omitted, an initializer list may
  not be shown); (ii) short examples of use, every other `cpp` block, which
  must compile as the body of a function (or, if they hold a `main()`, as a
  namespace) after the headers named by the declaration blocks of the same
  chapter, an example that uses a header of another chapter naming it in
  an `#include` line of its own. `make check` runs `declcheck.py`, which
  looks for each declaration in the body of its class (or of a base class
  of the same header) and compiles the examples of each chapter as one
  translation unit with `g++ -std=c++20 -fsyntax-only` (about 20 s for the
  whole manual, the examples of MPI through `mpicxx --showme:compile`);
  `python3 declcheck.py ../../include ../chapters 08-tree.md` checks one
  chapter, `--no-examples` the declarations alone, and `--require
  Boost,MPI` makes a library of the list that is not found an error instead
  of a skip. After a change of a public signature, `make check` names the
  blocks to update.
- **Numbering**, the anchors and the links are checked by
  `build/numcheck.py` (run by `make check`): in each chapter the sections
  of each level, and the lemmas, the theorems, the corollaries, the remarks,
  the algorithms, the tables, the figures and the equations, each kind by a
  counter of its own, must run 1, 2, ... in the order of the text; each
  anchor must be the number of its item (`lem-8-37`, `sec-8-12-7`), whatever
  attributes follow that of a figure; no anchor may occur twice in the
  manual; every link must reach its anchor, and a link that names an item
  (`[Lemma 8.37](...)`, `[§8.12.7](...)`) must point to that item.
  An equation cited in the prose as "(2.9)" is not a link, and after a
  renumbering it is found by searching the chapter.
- **Lemmas and theorems** are paragraphs: `**Lemma 3.1.** *statement*`,
  then `*Proof.* ... $\square$`.
- **Exercises** close each chapter, each one naming the ctest that solves
  it; a name that does not exist in `test/` is an error.
- **Status admonitions** as defined in `index.md` (four forms).
- **Math delimiters:** `$...$` and `$$...$$` only; KaTeX renders the site,
  so no `@{}` in array column specifications (`snarf.py` rewrites the
  `r@{\quad}l` of the headers as `rl`).

---

## 3. Source of truth

The headers of the library and the tests. The theory pages in `docs/theory`
keep only the notation, the tables of the costs and one paragraph per
algorithm, each linked to the section or the lemma of the manual that proves
it by the alias `\manual` [see `docs/STYLE.md`]: a proof is written once, in
the chapter, and a section or a lemma renumbered here is a link to fix
there, which `docs/build.sh` reports [see `docs/linkcheck.py`]. Every
claim of a chapter on a cost, a bound or a behavior is checked against the
code before it is written; every number of a
benchmark table comes from a file of results of a campaign on an idle
machine, cited in the caption.

---

## 4. Layout

```
manual/
  OUTLINE.md          # the plan: one chapter per area
  MAINTENANCE.md      # this file
  index.md            # front matter (title, abstract, conventions, ToC)
  ADS-manual.pdf      # built PDF (commit it)
  chapters/           # NN-<area>.md, A-.. appendices, Z-bibliography.md
  guide/              # guides included whole by an appendix (installing.md,
                      # building.md and troubleshooting.md, appendices D,
                      # E and F)
  figures/            # <name>.tex (TikZ, standalone) + .pdf + .svg
    tikz-ads.tex      # the styles shared by the figures of the memory
  generated/          # written by snarf.py, not committed
  build/
    Makefile  pandoc.yaml  preamble.tex  mkdocs.yml  snarf.py  declcheck.py
    snippets.lua  figure-ext.lua  crossref-link.lua  break-code.lua
    katex-init.js  figcaption.js   # the second shows the captions on the site
    extra.css  code-break.js  text-size.js  # shared with the other manuals
```

---

## 5. Building locally

From `manual/build/`:

```sh
make pdf       # -> ../ADS-manual.pdf    (Pandoc + pdflatex)
make html      # -> ../../manual-site/   (MkDocs Material)
make serve     # live preview at 127.0.0.1:8000
make figures   # rebuild the .pdf and .svg of each changed figure
make snippets  # rerun snarf.py on ../../include
make check     # extracts, bibliography, map of chapter 1, numbering and
               # links (numcheck.py), C++ blocks (declcheck.py)
```

PDF acceptance check: zero `Overfull \hbox` and zero undefined
references. `pandoc.yaml` lists the input files in reading order: keep it
in sync with the `nav` of `mkdocs.yml` and the table of contents of
`index.md`. `build/preamble.tex` differs from the common one in three points:
figures keep their natural size, since the TikZ figures are drawn at it;
figure captions have no LaTeX label, since they carry their hand-written
number; and code blocks are framed by a breakable `tcolorbox`, since the
`framed` package overran the text height when it split a block.

`build/extra.css`, `build/code-break.js`, `build/text-size.js` and
`build/break-code.lua` are byte-identical copies of the files shared by
the manuals of the family and are never tuned here: a text of 16 px (18
px on a screen of 95em or more) in a column of about 110 characters, the
line of the PDF, and code within the prose broken only after / . _ , ( and
:: (`\emergencystretch` in `preamble.tex` stretches a line that cannot be
broken otherwise). A table or block that does not fit is fixed in the
Markdown: a table whose code column overflows in the PDF gets a wider
first column through the dashes of its separator row.

---

## 6. Adding or updating a figure

1. Write `figures/<chapter>-<name>.tex` as a `standalone` TikZ file that
   loads `lmodern`, `tikz` and `lamalunga` and then `\input`s `tikz-ads`
   (see `stack-array.tex`). The style is flat, one color per role, with
   the palette that lamalunga computes from the primary (`7030A0`): what
   the operation reads or follows is in the primary (`touched`,
   `node-touched`, `vertex-touched`, `edge-touched`), what it adds in the
   first color of its triad (`added`, `node-added`, `vertex-added`), the
   rest in golden tints of the primary (`cell`, `node`, `vertex`, `edge`,
   and `free` for a free place, the only shape with a hairline of ink, so
   that an empty place shows on the white page); no other outlines, no
   gradients or shadows, and no color outside the palette. The Makefile
   finds lamalunga in `~/GDrive/lamalunga` (variable `LAMALUNGA`).
2. `make figures` writes the `.pdf` and the `.svg`.
3. Reference it as `![Figure N.M. caption](../figures/<name>.svg){#fig-N-M}`,
   a paragraph of its own (see section 2).
4. Commit the `.tex`, the `.pdf` and the `.svg`.

Figures are drawn dark on a transparent page; the build derives the
dark-theme variant with `build/svg-dark.py` (never recolor by hand, no
`currentColor`), and the site shows the variant of the theme; a click opens
the figure enlarged (glightbox), with a menu to zoom it
(`build/figure-zoom.js`). A figure and its caption name an element by its
hue, its pattern or its legend entry, never by its lightness, which the dark
variant reverses. The variant, `figures/<name>-dark.svg`, is written by
`make dark` (and by `make html` and `make serve`) and is not committed;
`build/hooks.py` puts both variants in the page.

---

## 7. Deployment

`.github/workflows/docs.yml` builds the site of the manual into the folder
`manual` of the pages of the repository, next to the Sphinx and Doxygen
sites, one version per folder, kept by mike in the branch `gh-pages`:
`manual/X.Y.Z/` at each tag `vX.Y.Z`, the alias `manual/latest/` moved to
it, and `manual/dev/` at each push to `main`. A link from outside the
manual (the README, the wiki, the headers) goes to `manual/latest/`, and a
link of the manual to itself is relative, so that it stays in its version.
The pages of the manual published before the versions keep their addresses
(`manual/chapters/<chapter>.html`), each a page that sends to the same page
of `manual/latest/` [see `docs/redirects.py`], and `bash docs/build.sh
--links` checks them after each deployment, together with the links of the
chapters to the classes on the Doxygen site: the name of a class written as
code is such a link [see `build/hooks.py`], and a name of the code that is
no class of ADS and not in the list `EXTERNAL` there fails the build of the
two sites, so that a class renamed in the headers is renamed here too.
The guide to the installation (`guide/installing.md`) is a page of each
version, and its blocks marked `<!-- ci: <channel> -->` are commands that
`.github/workflows/packaging.yml` runs [see `docs/guideblocks.py`]: a
command changed there is a command that the CI runs;
`.github/workflows/release.yml` attaches `manual/ADS-manual.pdf` to each
release. The job `checks` of `.github/workflows/ci.yml` runs `make check`
at every push and pull request, with the libraries of the examples
installed and required (all but C++23, Kokkos, KaHIP, GraphBLAS and
NetworKit, whose examples it skips); a red job names the block, the number
or the link to fix. The prose is not checked there: one checks it on the
PDF before committing a chapter (section 2). The root `.gitignore`
excludes `build/`, with the exception `!manual/build/` (without it the
build files are not tracked).

---

## 8. Updating for a new ADS version

1. Bump the version in `index.md`, in the subtitle of `build/pandoc.yaml`
   and in the `site_description` of `build/mkdocs.yml`; the versions in the
   commands of `guide/installing.md` are written by `packaging/bump.sh`.
2. Rebuild both outputs; check that every `--8<--` still resolves
   (`check_paths` stops MkDocs, `snippets.lua` stops Pandoc) and that the
   ctest names of the exercises still exist.
3. Revisit each Status admonition.
4. Commit the refreshed `ADS-manual.pdf`.
