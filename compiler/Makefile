# The mfox compiler, written in mfox (§16.4). It starts from its seed, seed/mfoxc.ll: the LLVM IR of
# the compiler itself, with its own copy of the runtime (seed/runtime/). clang turns the seed into a
# first compiler (s1); s1 compiles the sources (s2); s2 compiles them again (s3), and s2 and s3 must
# be identical byte for byte.
# s1 and s2 are linked with the runtime of the seed: the code of s2 comes from the code generator of
# the seed, so it follows the memory layout of the seed (class descriptor, header). s3 and the
# programs compiled by s2 use the current runtime. A layout change thus never breaks the bootstrap;
# s2 and s3 differ until make seed.
#   make          build/mfox (s2), the compiler; the library is lib/, the runtime build/mfox_rt.o
#   make test     s3 = s2, then the tests of the language (tests/run.sh)
#   make asan     the tests with the runtime and the test programs under AddressSanitizer and UBSan
#   make stress   the same, with a pass of the cycle detector at each new candidate
#   make stress-full  the compiler compiles itself under ASan, a pass every 1000 candidates (by hand,
#                 before large changes: it is not part of make test)
#   make seed     regenerates the seed (and its runtime) from the sources
#   make install  installs mfox for the user, without sudo (PREFIX, ~/.local by default): the
#                 command in PREFIX/bin, the rest in PREFIX/lib/mfox, the documentation in
#                 PREFIX/share/mfox/doc; make uninstall removes it
#   make doc      rebuilds the documentation (../doc, committed built) from its sources: python3
# A new feature comes in two steps: (1) add it to the compiler, then make seed; (2) only then can the
# code of the compiler use it.

CC      ?= cc
CFLAGS  ?= -std=c11 -Wall -Wextra -Wpedantic -g -O2
# clang compiles the generated .ll; on Debian it is often called clang-19.
CLANG   ?= $(shell for c in clang clang-19 clang-18 clang-17; do command -v $$c >/dev/null 2>&1 && { echo $$c; break; }; done)

BUILD   := build
# src/doc_pages.mfox is made from doc-pages.tsv (§16.2): it is never written by hand.
DOC_PAGES := src/doc_pages.mfox
SRC     := $(filter-out $(DOC_PAGES),$(wildcard src/*.mfox)) $(DOC_PAGES)
LIB     := $(wildcard lib/*.mfox)
RT_OBJ  := $(BUILD)/mfox_rt.o
SEED_RT := $(BUILD)/seed_rt.o

# While the compiler compiles itself: the library by a relative path (it is written into the LLVM
# IR, which must not depend on where the repository is), the runtime and clang of this Makefile.
STAGE_ENV = MFOX_LIB=lib MFOX_RUNTIME=$(abspath $(RT_OBJ)) MFOX_CLANG=$(CLANG)
SEED_ENV  = MFOX_LIB=lib MFOX_RUNTIME=$(abspath $(SEED_RT)) MFOX_CLANG=$(CLANG)

.PHONY: all test selfhost asan asan-runtime stress stress-full seed clean check-clang install uninstall doc

# The documentation, opened by mfox doc (§16.1): its sources and the files built from them are in
# ../doc, all committed, so that make install needs no python3. English: index.html and pages.tsv;
# French: fr.html and pages.fr.tsv.
DOC_DIR   := ../doc
DOC_FILES := index.html fr.html pages.tsv pages.fr.tsv

all: $(BUILD)/mfox

check-clang:
	@test -n "$(CLANG)" || { echo "error: clang not found (tried clang, clang-19, clang-18, clang-17)"; exit 1; }

# The table of the pages of mfox doc, as a constant of the compiler: one line "§section<TAB>page"
# of doc-pages.tsv per line of the string, the comments left out.
$(DOC_PAGES): doc-pages.tsv
	@awk -F '\t' 'BEGIN { printf "// Made by the Makefile from doc-pages.tsv: do not edit it (spec §16.2).\nconst PAGES: str = \"" } \
	    /^#/ || NF == 0 { next } NF != 2 { print "doc-pages.tsv:" NR ": expected §section<TAB>page" > "/dev/stderr"; exit 1 } \
	    { printf "%s\\t%s\\n", $$1, $$2 } END { printf "\";\n" }' $< > $@.tmp && mv $@.tmp $@

$(RT_OBJ): runtime/mfox_rt.c $(wildcard runtime/*.h)
	@mkdir -p $(BUILD)
	$(CC) $(CFLAGS) -c -o $@ $<

# Its paths are written as those of runtime/: the same sources give the same object.
$(SEED_RT): seed/runtime/mfox_rt.c $(wildcard seed/runtime/*.h)
	@mkdir -p $(BUILD)
	$(CC) $(CFLAGS) -ffile-prefix-map=seed/runtime/=runtime/ -c -o $@ $<

# The .ll names its source file (source_filename = "main.mfox"): clang writes that name into the
# executable, whatever the path of the .ll, so that s2 and s3 can be identical.
$(BUILD)/s1/mfox: seed/mfoxc.ll $(SEED_RT) | check-clang
	@mkdir -p $(BUILD)/s1
	$(CLANG) -O1 -Wno-override-module -o $@ seed/mfoxc.ll $(SEED_RT) -lm

$(BUILD)/s2/mfox: $(BUILD)/s1/mfox $(SRC) $(LIB) $(SEED_RT)
	@mkdir -p $(BUILD)/s2
	$(SEED_ENV) $(BUILD)/s1/mfox build src/main.mfox -o $@

# s3 keeps its LLVM IR (build/s3/mfox.ll): the IR that the current compiler gives for itself.
$(BUILD)/s3/mfox: $(BUILD)/s2/mfox $(RT_OBJ)
	@mkdir -p $(BUILD)/s3
	$(STAGE_ENV) $(BUILD)/s2/mfox build src/main.mfox --emit-ll -o $@

$(BUILD)/s4/mfox: $(BUILD)/s3/mfox
	@mkdir -p $(BUILD)/s4
	$(STAGE_ENV) $(BUILD)/s3/mfox build src/main.mfox -o $@

# The compiler, next to its runtime (build/mfox_rt.o) and below its library (lib/, found as
# <directory of the executable>/../lib).
$(BUILD)/mfox: $(BUILD)/s2/mfox $(RT_OBJ)
	cp $< $@

# The proof of the fixpoint holds at any time (§16.4). With the seed up to date (the IR of s3 is the
# seed, and seed/runtime/ is runtime/), s2 and s3 must be identical. Otherwise s2 still comes from
# the code generator of the seed: one more generation, and s3 and s4 must be identical.
selfhost: $(BUILD)/s3/mfox
	@if cmp -s $(BUILD)/s3/mfox.ll seed/mfoxc.ll && diff -rq runtime seed/runtime >/dev/null; then \
	    cmp $(BUILD)/s2/mfox $(BUILD)/s3/mfox && echo "s2 = s3" || { echo "s2 and s3 differ"; exit 1; }; \
	else \
	    $(MAKE) -s $(BUILD)/s4/mfox && cmp $(BUILD)/s3/mfox $(BUILD)/s4/mfox && echo "s3 = s4 (seed out of date: run make seed)" || \
	        { echo "s3 and s4 differ"; exit 1; }; \
	fi

test: all selfhost
	@CC=$(CC) CLANG=$(CLANG) ./tests/libm_free.sh
	@CLANG=$(CLANG) ./tests/run.sh

# Rebuilds the files of ../doc from source.en.md and source.fr.md, without installing them (make
# install does); then make test checks each of their programs (tests/cli/doc_programs).
doc:
	@command -v python3 >/dev/null || { echo "error: make doc needs python3"; exit 1; }
	python3 $(DOC_DIR)/build.py --build-only

# Installed apart from the rest: PREFIX/lib/mfox/bin/mfox next to its runtime, below its library
# (PREFIX/lib/mfox/lib, found as <directory of the executable>/../lib); PREFIX/bin/mfox is a link to
# it (the compiler finds its directory through the link: /proc/self/exe).
PREFIX      ?= $(HOME)/.local
INSTALL_DIR := $(PREFIX)/lib/mfox
DOC_DIR_INSTALLED := $(PREFIX)/share/mfox/doc

install: all
	@test -n "$(PREFIX)" || { echo "error: PREFIX is empty"; exit 1; }
	@mkdir -p $(INSTALL_DIR)/bin $(INSTALL_DIR)/lib $(PREFIX)/bin
	cp $(BUILD)/mfox $(RT_OBJ) $(INSTALL_DIR)/bin/
	cp $(LIB) $(INSTALL_DIR)/lib/
	ln -sfn ../lib/mfox/bin/mfox $(PREFIX)/bin/mfox
	@for f in $(DOC_FILES); do test -f $(DOC_DIR)/$$f || { echo "error: $(DOC_DIR)/$$f is missing (make doc builds it)"; exit 1; }; done
	@mkdir -p $(DOC_DIR_INSTALLED)
	cp $(addprefix $(DOC_DIR)/,$(DOC_FILES)) $(DOC_DIR_INSTALLED)/
	@echo "mfox installed: $(PREFIX)/bin/mfox"
	@case ":$$PATH:" in *":$(PREFIX)/bin:"*) ;; *) echo "note: add $(PREFIX)/bin to PATH (in ~/.bashrc)";; esac

# Removes only what make install put: the link, if it leads to PREFIX/lib/mfox, and the files of
# that directory.
uninstall:
	@test -n "$(PREFIX)" || { echo "error: PREFIX is empty"; exit 1; }
	@if [ -L $(PREFIX)/bin/mfox ] && [ "$$(readlink $(PREFIX)/bin/mfox)" = ../lib/mfox/bin/mfox ]; then unlink $(PREFIX)/bin/mfox; fi
	@for f in $(INSTALL_DIR)/bin/mfox $(INSTALL_DIR)/bin/mfox_rt.o $(addprefix $(INSTALL_DIR)/,$(LIB)); do \
	    if [ -f $$f ]; then unlink $$f; fi; done
	@for f in $(addprefix $(DOC_DIR_INSTALLED)/,$(DOC_FILES)); do if [ -f $$f ]; then unlink $$f; fi; done
	@for d in $(INSTALL_DIR)/bin $(INSTALL_DIR)/lib $(INSTALL_DIR) $(DOC_DIR_INSTALLED) $(PREFIX)/share/mfox; do \
	    if [ -d $$d ]; then rmdir $$d; fi; done
	@echo "mfox removed from $(PREFIX)"

# allow_user_segv_handler: the runtime handles SIGSEGV (stack overflow, §11.4) and passes any
# other fault on to the handler of ASan.
ASAN_BUILD := build-asan
ASAN_ENV = CLANG=$(CLANG) MFOX_CLANG=$(abspath $(ASAN_BUILD))/clang.sh MFOX_RUNTIME=$(abspath $(ASAN_BUILD))/mfox_rt.o \
    ASAN_OPTIONS=detect_leaks=1:allow_user_segv_handler=1 MFOX_COLLECT_AT_EXIT=1

asan-runtime: all
	@mkdir -p $(ASAN_BUILD)
	$(CLANG) -std=c11 -g -O1 -fsanitize=address,undefined -fno-sanitize-recover=undefined -fno-omit-frame-pointer \
	    -c -o $(ASAN_BUILD)/mfox_rt.o runtime/mfox_rt.c
	printf '#!/bin/sh\nexec %s -fsanitize=address,undefined "$$@"\n' "$(CLANG)" > $(ASAN_BUILD)/clang.sh
	chmod +x $(ASAN_BUILD)/clang.sh

# MFOX_COLLECT_AT_EXIT=1: passes of the cycle detector at exit, so that the leak check only reports
# what the detector misses (§15.2).
asan: asan-runtime
	@$(ASAN_ENV) ./tests/run.sh

# Every borrow must be covered by a counted root (§15.2): a pass at each new candidate checks it.
stress: asan-runtime
	@$(ASAN_ENV) MFOX_COLLECT_ALWAYS=1 ./tests/run.sh

# The compiler built under ASan compiles itself with a pass every 1000 candidates (§15.2): clean, and
# the same IR as the compiler (build/s3/mfox.ll).
stress-full: asan-runtime $(BUILD)/s3/mfox
	@mkdir -p $(ASAN_BUILD)/full
	$(ASAN_ENV) $(BUILD)/mfox build src/main.mfox -o $(ASAN_BUILD)/full/mfox
	MFOX_LIB=lib MFOX_RUNTIME=$(abspath $(RT_OBJ)) MFOX_CLANG=true MFOX_COLLECT_EVERY=1000 MFOX_COLLECT_AT_EXIT=1 ASAN_OPTIONS=detect_leaks=1 \
	    $(ASAN_BUILD)/full/mfox build src/main.mfox --emit-ll -o $(ASAN_BUILD)/full/self
	@cmp $(ASAN_BUILD)/full/self.ll $(BUILD)/s3/mfox.ll && echo "stress-full: clean, same IR"

# The seed: the LLVM IR of the compiler, produced by the compiler built from the current sources.
seed: $(BUILD)/s2/mfox
	@mkdir -p $(BUILD)/seed
	$(STAGE_ENV) $(BUILD)/s2/mfox build src/main.mfox --emit-ll -o $(BUILD)/seed/mfox
	cp $(BUILD)/seed/mfox.ll seed/mfoxc.ll
	@mkdir -p seed/runtime
	cp runtime/mfox_rt.c runtime/*.h seed/runtime/

clean:
	rm -rf $(BUILD) $(ASAN_BUILD)
