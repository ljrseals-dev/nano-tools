# mini-unix-tools Makefile
# Classic Unix style: simple, portable, no frills.

CC      ?= cc
CFLAGS  ?= -std=c99 -Wall -Wextra -pedantic -O2
LDFLAGS ?=

PREFIX  ?= /usr/local
BINDIR  ?= $(PREFIX)/bin
MANDIR  ?= $(PREFIX)/share/man/man1

# Coreutils sources
COREUTILS_SRCS = \
	coreutils/ls.c \
	coreutils/cp.c \
	coreutils/mv.c \
	coreutils/rm.c \
	coreutils/cat.c \
	coreutils/echo.c \
	coreutils/mkdir.c \
	coreutils/rmdir.c \
	coreutils/pwd.c \
	coreutils/wc.c \
	coreutils/head.c \
	coreutils/tail.c \
	coreutils/true.c \
	coreutils/false.c \
	coreutils/test.c \
	coreutils/ln.c \
	coreutils/chmod.c \
	coreutils/chown.c \
	coreutils/tee.c \
	coreutils/sort.c \
	coreutils/uniq.c \
	coreutils/cut.c \
	coreutils/tr.c \
	coreutils/basename.c \
	coreutils/dirname.c

COREUTILS_BINS = $(COREUTILS_SRCS:coreutils/%.c=bin/%)

# GRUB tools (mix of C and shell)
GRUB_C_SRCS = \
	grub/grub-probe.c \
	grub/grub-editenv.c \
	grub/grub-file.c

GRUB_C_BINS = $(GRUB_C_SRCS:grub/%.c=bin/%)

GRUB_SH = \
	grub/grub-install \
	grub/grub-mkconfig \
	grub/grub-mkimage \
	grub/grub-script-check

.PHONY: all clean install dirs

all: dirs $(COREUTILS_BINS) $(GRUB_C_BINS) bin/grub-install bin/grub-mkconfig bin/grub-mkimage bin/grub-script-check

dirs:
	@mkdir -p bin

bin/%: coreutils/%.c
	$(CC) $(CFLAGS) -o $@ $< $(LDFLAGS)

bin/%: grub/%.c
	$(CC) $(CFLAGS) -o $@ $< $(LDFLAGS)

# Shell scripts are just copied and made executable
bin/grub-install: grub/grub-install
	cp $< $@ && chmod 755 $@

bin/grub-mkconfig: grub/grub-mkconfig
	cp $< $@ && chmod 755 $@

bin/grub-mkimage: grub/grub-mkimage
	cp $< $@ && chmod 755 $@

bin/grub-script-check: grub/grub-script-check
	cp $< $@ && chmod 755 $@

clean:
	rm -rf bin

install: all
	install -d $(DESTDIR)$(BINDIR)
	install -m 755 bin/* $(DESTDIR)$(BINDIR)/
	@echo "Installed to $(DESTDIR)$(BINDIR)"

# Convenience: install man pages if present
install-man:
	install -d $(DESTDIR)$(MANDIR)
	-install -m 644 man/*.1 $(DESTDIR)$(MANDIR)/ 2>/dev/null || true

.PHONY: test
test: all
	@echo "Running basic smoke tests..."
	@bin/true && echo "true: OK"
	@bin/false; test $$? -eq 1 && echo "false: OK"
	@echo "hello" | bin/cat && echo "cat: OK"
	@bin/echo "test" | bin/wc -l | grep -q 1 && echo "echo+wc: OK"
	@echo "Smoke tests passed."