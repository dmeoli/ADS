# Makefile for the ADS manual (single source -> web + PDF).
# Run from manual/build/.
#
#   make pdf       # PDF via Pandoc + pdflatex         -> ../ADS-manual.pdf
#   make html      # static MkDocs site                -> ../../manual-site/
#   make serve     # live MkDocs preview at 127.0.0.1:8000
#   make figures   # (re)build each figure .pdf and .svg from its TikZ source
#   make dark      # the variant of each .svg for the dark scheme of the site
#   make snippets  # extract the code and the pseudocode of the headers
#   make check     # the bibliography and the map of chapter 1 are complete,
#                  # every include of the chapters is extracted, the
#                  # numbering and the links hold, and the C++ blocks of the
#                  # chapters match the headers (DECLCHECK_ARGS, e.g.,
#                  # --require Boost,MPI, goes to declcheck.py)
#   make clean     # remove build artifacts
#
# Prerequisites:
#   pandoc, a LaTeX distribution (pdflatex + the usual packages),
#   python3 with mkdocs + mkdocs-material + pymdown-extensions +
#   mkdocs-glightbox,
#   poppler-utils (pdftocairo) for figure conversion.

MANUAL  := ..
FIGDIR  := $(MANUAL)/figures
GENDIR  := $(MANUAL)/generated
PDF_OUT := $(MANUAL)/ADS-manual.pdf
INCLUDE := $(MANUAL)/../include
# the tests that run the examples of appendix C [see declcheck.py]
CTESTS  := $(MANUAL)/../test/interop_examples.cpp
CTESTS  := $(CTESTS),$(MANUAL)/../test/interop_examples_mpi.cpp
# lamalunga (github.com/dmeoli/lamalunga), which computes the palette of the
# figures; set LAMALUNGA to its folder if it is elsewhere
LAMALUNGA ?= $(HOME)/GDrive/lamalunga
FIGTEX  := $(filter-out $(FIGDIR)/tikz-ads.tex,$(wildcard $(FIGDIR)/*.tex))

.PHONY: pdf html serve figures dark snippets check clean

# each chapter read by itself and the ASTs joined [see joinast.py]
pdf: figures snippets
	python3 joinast.py pandoc.yaml $(GENDIR)
	pandoc --defaults=$(GENDIR)/pandoc.yaml -o $(PDF_OUT)
	@echo "PDF written to $(PDF_OUT)"

html: figures dark snippets
	mkdocs build -f mkdocs.yml
	@echo "Static site written to ../../manual-site/"

serve: figures dark snippets
	mkdocs serve -f mkdocs.yml

# Each authored figure is a standalone TikZ file, built to .pdf (for the
# PDF) and converted to .svg (for the web) when its source is newer.
figures: $(FIGTEX:.tex=.pdf) $(FIGTEX:.tex=.svg)

.PRECIOUS: $(FIGDIR)/%.pdf

# SOURCE_DATE_EPOCH and FORCE_SOURCE_DATE make the PDF of a figure the same
# bytes at each build, so that rebuilding unchanged figures changes no file
$(FIGDIR)/%.pdf: $(FIGDIR)/%.tex $(FIGDIR)/tikz-ads.tex
	cd $(FIGDIR) && SOURCE_DATE_EPOCH=0 FORCE_SOURCE_DATE=1 \
	  TEXINPUTS=$(LAMALUNGA)//: pdflatex -interaction=nonstopmode -halt-on-error \
	  $*.tex > /dev/null && rm -f $*.aux $*.log

$(FIGDIR)/%.svg: $(FIGDIR)/%.pdf
	pdftocairo -svg $< $@

# The variant of each figure for the dark scheme of the site, written from
# its .svg [see svg-dark.py and hooks.py], never edited nor committed.
FIGSVG := $(filter-out %-dark.svg,$(wildcard $(FIGDIR)/*.svg))
dark: $(FIGSVG:.svg=-dark.svg)

$(FIGDIR)/%-dark.svg: $(FIGDIR)/%.svg svg-dark.py
	python3 svg-dark.py $< $@

# The code between the markers //! [name] and the pseudocode of the
# comments of the headers, which the chapters include with --8<--.
snippets:
	python3 snarf.py $(INCLUDE) $(GENDIR)

# every work the library cites is in the bibliography, every header and
# class of the library is in the map of the structures of chapter 1, every
# --8<-- of the chapters names a file that snarf.py writes, the numbers, the
# anchors and the links hold (numcheck.py), and every declaration block of a
# chapter is in its header and every example compiles against the headers,
# those of appendix C also being in the tests that run them (declcheck.py)
DECLCHECK_ARGS ?=

check:
	python3 snarf.py $(INCLUDE) $(GENDIR) --check $(MANUAL)/chapters
	python3 bibcheck.py $(MANUAL)/..
	python3 structmap.py $(INCLUDE) --check $(MANUAL)/chapters/01-introduction.md
	python3 numcheck.py $(MANUAL)
	python3 declcheck.py $(INCLUDE) $(MANUAL)/chapters \
	 --tests C-libraries.md:$(CTESTS) $(DECLCHECK_ARGS)

clean:
	rm -rf ../../manual-site $(GENDIR)
	rm -f $(FIGDIR)/*-dark.svg
	rm -f $(PDF_OUT)
