# mini-unix-tools Makefile
# Portable POSIX/C99 reference utilities. Install in isolation by default.

CC      ?= cc
CFLAGS  ?= -std=c99 -Wall -Wextra -pedantic -O2
LDFLAGS ?=

# Never shadow host coreutils by default.
PREFIX  ?= /opt/nano-tools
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

# GRUB tools (educational/reference implementations only)
GRUB_C_SRCS = \
	grub/grub-probe.c \
	grub/grub-editenv.c \
	grub/grub-file.c

GRUB_C_BINS = $(GRUB_C_SRCS:grub/%.c=bin/%)

.PHONY: all clean install install-man uninstall check-prefix dirs test

all: dirs $(COREUTILS_BINS) $(GRUB_C_BINS) bin/grub-install bin/grub-mkconfig bin/grub-mkimage bin/grub-script-check

dirs:
	@mkdir -p bin

bin/%: coreutils/%.c
	$(CC) $(CFLAGS) -o $@ $< $(LDFLAGS)

bin/%: grub/%.c
	$(CC) $(CFLAGS) -o $@ $< $(LDFLAGS)

# Shell scripts are copied as data and made executable.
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

# Refuse common command directories unless package staging is active.
check-prefix:
	@if test -z "$(BINDIR)"; then echo "BINDIR must not be empty" >&2; exit 1; fi
	@if test -z "$(DESTDIR)"; then \
		case "$(BINDIR)" in \
			/bin|/usr/bin|/sbin|/usr/sbin|/usr/local/bin) \
				echo "Refusing to install into host command directory: $(BINDIR)" >&2; exit 1 ;; \
		esac; \
	fi

# Install only under the isolated PREFIX. Use DESTDIR for package staging.
install: check-prefix all
	install -d $(DESTDIR)$(BINDIR)
	install -m 755 $(COREUTILS_BINS) $(GRUB_C_BINS) bin/grub-install bin/grub-mkconfig bin/grub-mkimage bin/grub-script-check $(DESTDIR)$(BINDIR)
	$(MAKE) install-man PREFIX="$(PREFIX)" BINDIR="$(BINDIR)" MANDIR="$(MANDIR)" DESTDIR="$(DESTDIR)"
	@echo "Installed nano-tools to $(DESTDIR)$(BINDIR)"
	@echo "No host commands, PATH entries, or bootloader configuration were changed."

install-man:
	@if test -d man; then \
		set -e; \
		install -d $(DESTDIR)$(MANDIR); \
		for page in man/*.1; do \
			if test -f "$$page"; then install -m 644 "$$page" $(DESTDIR)$(MANDIR)/; fi; \
		done; \
	fi

# Remove only this project's known executables and man pages.
uninstall: check-prefix
	@set -e; \
	for tool in $(notdir $(COREUTILS_BINS) $(GRUB_C_BINS)) grub-install grub-mkconfig grub-mkimage grub-script-check; do \
		rm -f "$(DESTDIR)$(BINDIR)/$$tool"; \
	done; \
	if test -d man; then \
		for page in man/*.1; do \
			if test -f "$$page"; then rm -f "$(DESTDIR)$(MANDIR)/$$(basename "$$page")"; fi; \
		done; \
	fi; \
	rmdir "$(DESTDIR)$(BINDIR)" 2>/dev/null || :; \
	rmdir "$(DESTDIR)$(MANDIR)" 2>/dev/null || :; \
	rmdir "$(DESTDIR)$(PREFIX)/share/man" 2>/dev/null || :; \
	rmdir "$(DESTDIR)$(PREFIX)/share" 2>/dev/null || :; \
	rmdir "$(DESTDIR)$(PREFIX)" 2>/dev/null || :; \
	echo "Removed nano-tools files from $(DESTDIR)$(PREFIX) where directories were empty."

test: all
	@echo "Running basic smoke tests..."
	@bin/true && echo "true: OK"
	@bin/false; test $$? -eq 1 && echo "false: OK"
	@echo "hello" | bin/cat && echo "cat: OK"
	@bin/echo "test" | bin/wc -l | grep -q 1 && echo "echo+wc: OK"
	@echo "Smoke tests passed."
	@sh tests/coreutils-safety.sh
