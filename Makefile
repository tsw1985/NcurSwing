# NcurSwing - Makefile
CC      ?= cc
CFLAGS  ?= -O2 -g
override CFLAGS += -std=c11 -Wall -Wextra -Wno-unused-parameter -D_XOPEN_SOURCE=700 -D_DEFAULT_SOURCE -Iinclude -fPIC
# relative paths in the debug information: the binaries do not contain the build folder
override CFLAGS += -ffile-prefix-map=$(CURDIR)=.
NCURSES_CFLAGS := $(filter-out -D_XOPEN_SOURCE%,$(shell pkg-config --cflags ncursesw 2>/dev/null))
NCURSES_LIBS   := $(shell pkg-config --libs ncursesw 2>/dev/null || echo -lncursesw)
override CFLAGS += $(NCURSES_CFLAGS)
override LDLIBS += $(NCURSES_LIBS) -lpthread -lm

SRC  := $(wildcard src/*.c)
OBJ  := $(SRC:src/%.c=build/obj/%.o)
LIB  := build/libnswing.a

# Version from the header. Since 1.0 the API and ABI are stable inside a major version
# (see "Compatibility" in README.md): every 1.x library is libnswing.so.1, so a program built
# against 1.0 runs with any later 1.x without being rebuilt.
VERSION := $(shell sed -n 's/^\#define NSWING_VERSION "\(.*\)"/\1/p' include/nswing.h)
VERSION_MAJOR := $(word 1,$(subst ., ,$(VERSION)))
SONAME  := libnswing.so.$(VERSION_MAJOR)
SOLIB   := build/libnswing.so.$(VERSION)
EXAMPLES_SRC := $(wildcard examples/*.c)
EXAMPLES     := $(EXAMPLES_SRC:examples/%.c=build/%)
TESTS_SRC    := $(wildcard tests/test_*.c)
TESTS        := $(TESTS_SRC:tests/%.c=build/tests/%)

# Installation (like any autotools library): PREFIX, LIBDIR and DESTDIR can be changed.
PREFIX  ?= /usr/local
LIBDIR  ?= $(PREFIX)/lib
INCDIR  ?= $(PREFIX)/include
PCDIR   ?= $(LIBDIR)/pkgconfig
DOCDIR  ?= $(PREFIX)/share/doc/ncurswing
HEADERS := include/nswing.h include/nswing_ext.h include/nswing_test.h

# Every C file of the project (library, examples, tests): used by format and check-style
SOURCES := $(wildcard src/*.c src/*.h include/*.h tests/*.c tests/*.h examples/*.c \
                      examples/*/*.c examples/*/*.h examples/*/tests/*.c)
CLANG_FORMAT ?= clang-format

.PHONY: all lib shared examples clean install uninstall deb test test-asan \
        format check-format check-style check valgrind analyze coverage \
        check-abi abi-baseline freeze-api screenshots

all: lib examples

lib: $(LIB) $(SOLIB)

shared: $(SOLIB)

$(LIB): $(OBJ)
	ar rcs $@ $^

$(SOLIB): $(OBJ)
	$(CC) -shared -Wl,-soname,$(SONAME) $(LDFLAGS) $^ -o $@ $(LDLIBS)
	ln -sf $(notdir $(SOLIB)) build/$(SONAME)
	ln -sf $(SONAME) build/libnswing.so

build/obj/%.o: src/%.c src/nsw_internal.h include/nswing.h include/nswing_ext.h | build/obj
	$(CC) $(CFLAGS) -c $< -o $@

examples: $(EXAMPLES)

build/%: examples/%.c $(LIB)
	$(CC) $(CFLAGS) $(LDFLAGS) $< -o $@ $(LIB) $(LDLIBS)

build/obj build/tests:
	mkdir -p $@

# Tests: headless (virtual screen), no terminal needed. "make test-asan" adds sanitizers.
build/tests/%: tests/%.c tests/check.h $(LIB) | build/tests
	$(CC) $(CFLAGS) $(LDFLAGS) $< -o $@ $(LIB) $(LDLIBS)

test: $(TESTS)
	@fail=0; for t in $(TESTS); do echo "== $$t"; ./$$t || fail=1; done; \
	if [ $$fail = 0 ]; then echo "ALL TESTS PASSED"; else echo "SOME TESTS FAILED"; exit 1; fi

test-asan:
	$(MAKE) clean
	$(MAKE) test CFLAGS="-O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer" LDFLAGS="-fsanitize=address,undefined"

# "sudo make install" -> /usr/local; "make PREFIX=$$HOME/.local install" -> no sudo needed.
# Valgrind: every test under memcheck. Any memory error or any byte not freed at exit
# (except ncurses' own data, see tools/valgrind.supp) makes it fail.
VALGRIND := valgrind --tool=memcheck --leak-check=full --show-leak-kinds=all \
            --errors-for-leak-kinds=all --track-origins=yes --error-exitcode=1 \
            --suppressions=tools/valgrind.supp --quiet
valgrind:
	$(MAKE) clean
	$(MAKE) $(TESTS) CFLAGS="-O0 -g"
	@fail=0; for t in $(TESTS); do \
	    if $(VALGRIND) --log-file=$$t.valgrind ./$$t >/dev/null 2>&1; then echo "ok        $$t"; \
	    else echo "PROBLEMS  $$t:"; cat $$t.valgrind; fail=1; fi; done; \
	if [ $$fail = 0 ]; then echo "VALGRIND: NO ERRORS, NO LEAKS"; else echo "VALGRIND FOUND PROBLEMS"; exit 1; fi

# Static analysis (gcc -fanalyzer): looks at every path of the code without running it.
# 14 known false positives remain (constructors that return &x->base, tab_at in loops).
analyze:
	$(MAKE) clean
	$(MAKE) lib CFLAGS="-O0 -g -fanalyzer" 2>&1 | grep -E "warning:" || true
	$(MAKE) clean

# Coverage (gcov): which percentage of the library lines the tests run.
coverage:
	$(MAKE) clean
	$(MAKE) test CFLAGS="-O0 -g --coverage" LDFLAGS="--coverage" >/dev/null
	@cd build/obj && for f in ../../src/*.c; do b=$$(basename $$f); \
	    gcov -n -o . $$f 2>/dev/null | grep -A1 "^File 'src/$$b'" | grep -oE "[0-9.]+% of [0-9]+" | \
	    sed "s|^|$$b |"; done | sort -k2 -n

install: lib
	install -d $(DESTDIR)$(LIBDIR) $(DESTDIR)$(INCDIR) $(DESTDIR)$(PCDIR) $(DESTDIR)$(DOCDIR)
	install -m 644 $(LIB) $(DESTDIR)$(LIBDIR)/
	install -m 755 $(SOLIB) $(DESTDIR)$(LIBDIR)/
	ln -sf $(notdir $(SOLIB)) $(DESTDIR)$(LIBDIR)/$(SONAME)
	ln -sf $(SONAME) $(DESTDIR)$(LIBDIR)/libnswing.so
	install -m 644 $(HEADERS) $(DESTDIR)$(INCDIR)/
	sed -e 's|@PREFIX@|$(PREFIX)|' -e 's|@LIBDIR@|$(LIBDIR)|' -e 's|@VERSION@|$(VERSION)|' \
	    ncurswing.pc.in > $(DESTDIR)$(PCDIR)/ncurswing.pc
	install -m 644 README.md LICENSE doc/NcurSwing-Manual.pdf $(DESTDIR)$(DOCDIR)/
	@if [ -z "$(DESTDIR)" ] && [ -w /etc/ld.so.cache ]; then ldconfig; fi

uninstall:
	rm -f $(DESTDIR)$(LIBDIR)/libnswing.a $(DESTDIR)$(LIBDIR)/libnswing.so*
	rm -f $(addprefix $(DESTDIR)$(INCDIR)/,$(notdir $(HEADERS)))
	rm -f $(DESTDIR)$(PCDIR)/ncurswing.pc
	rm -rf $(DESTDIR)$(DOCDIR)
	@if [ -z "$(DESTDIR)" ] && [ -w /etc/ld.so.cache ]; then ldconfig; fi

# Debian/Ubuntu package: build/ncurswing_<version>_<arch>.deb ("sudo apt install ./build/ncurswing_*.deb")
DEB_ARCH := $(shell dpkg --print-architecture 2>/dev/null)
DEB_ROOT := build/deb
deb:
	rm -rf $(DEB_ROOT)
	$(MAKE) install PREFIX=/usr DESTDIR=$(CURDIR)/$(DEB_ROOT)
	install -d $(DEB_ROOT)/DEBIAN
	printf '%s\n' 'Package: ncurswing' 'Version: $(VERSION)' 'Architecture: $(DEB_ARCH)' \
	  'Maintainer: TSW1985 <nobody@localhost>' 'Section: libdevel' 'Priority: optional' \
	  'Depends: libncursesw6, libncurses-dev, pkg-config' \
	  'Description: Java Swing-style TUI toolkit for C on ncurses' \
	  ' Library, headers, pkg-config file (ncurswing) and manual.' > $(DEB_ROOT)/DEBIAN/control
	echo 'activate-noawait ldconfig' > $(DEB_ROOT)/DEBIAN/triggers
	dpkg-deb --build --root-owner-group $(DEB_ROOT) build/ncurswing_$(VERSION)_$(DEB_ARCH).deb

# ---- compatibility (README.md, "Compatibility") ----
# Inside a major version a program built against an older 1.x must keep compiling and running.
#  - tests/test_api_<major>_<minor>.c (part of "make test") freezes the source API;
#  - abi/libnswing-<major>.<minor>.so.xz is the library of that release (with its debug
#    information): "make check-abi" compares the new library with every one of this major
#    version (abidiff, package abigail-tools). Structs, parameters and removals are checked.
# When releasing a new minor version: "make freeze-api abi-baseline" saves its snapshots once.
ABI_BASELINES := $(wildcard abi/libnswing-$(VERSION_MAJOR).*.so.xz)
check-abi: $(SOLIB)
	@sh tools/check_abi.sh $(SOLIB) $(ABI_BASELINES)

abi-baseline: $(SOLIB)
	@mkdir -p abi
	@target=abi/libnswing-$(VERSION_MAJOR).$(word 2,$(subst ., ,$(VERSION))).so.xz; \
	if [ -e $$target ]; then echo "$$target exists: a baseline is never changed"; exit 1; fi; \
	xz -9 -c $(SOLIB) > $$target && echo "wrote $$target"

freeze-api: $(LIB)
	python3 tools/freeze_api.py

# The pictures of the README (doc/screenshots/), taken from the examples in a real terminal
# (needs tmux and Google Chrome or Chromium).
screenshots:
	sh tools/screenshots.sh

# ---- code rules (CODING_STYLE.md) ----
# "make format" fixes the layout, "make check" verifies everything before a commit.
format:
	$(CLANG_FORMAT) -i $(SOURCES)

check-format:
	@$(CLANG_FORMAT) --dry-run --Werror $(SOURCES) && echo "check-format: OK"

check-style:
	@python3 tools/check_style.py $(SOURCES) && echo "check-style: OK"

check: check-format check-style test check-abi

clean:
	rm -rf build
