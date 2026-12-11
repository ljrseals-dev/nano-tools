# mini-unix-tools

A small collection of educational/reference command-line utilities that reimplement selected public interfaces from coreutils and provide simplified GRUB-related helpers.

These are **not drop-in replacements** for the host operating system's coreutils or GRUB. Options and semantics are intentionally limited.

## Portability and dependencies

- C sources target C99 and POSIX interfaces; shell helpers target POSIX shell.
- Build dependencies: a POSIX-like environment, `make`, and a C compiler (for example GCC or Clang).
- Runtime dependencies: the platform C library and standard POSIX utilities used by the shell helpers.
- No distribution-specific package manager is required. The same Makefile install flow is used on supported Linux distributions.
- Linux architectures are supported only where the compiler and required POSIX interfaces are available; each architecture still needs its own build and test run.

## Build

```sh
make
```

This creates binaries in `bin/`. To run the repository's current smoke tests:

```sh
make test
```

A successful smoke test is not a substitute for the isolated safety/regression suite needed before production use.

## Isolated system installation

The default prefix is **`/opt/nano-tools`**. This is deliberate: the project includes names such as `cp`, `rm`, `chmod`, and `chown`, and must not overwrite or shadow the operating system's trusted utilities by default.

After reviewing the source and building/testing it, install with administrator privileges:

```sh
sudo make install
```

Installed executables are placed in `/opt/nano-tools/bin`; man pages, when present, go under `/opt/nano-tools/share/man/man1`. The installer does not edit shell profiles, change the system PATH, replace host commands, or modify bootloader configuration.

Run a tool explicitly, for example:

```sh
/opt/nano-tools/bin/ls
/opt/nano-tools/bin/grub-probe
```

To install into a different isolated prefix:

```sh
sudo make install PREFIX=/opt/nano-tools
```

For package staging, use `DESTDIR`:

```sh
make install DESTDIR=/tmp/nano-tools-package PREFIX=/opt/nano-tools
```

The Makefile refuses common host command directories (`/bin`, `/usr/bin`, `/sbin`, `/usr/sbin`, and `/usr/local/bin`) for direct installs. A non-empty `DESTDIR` is treated as package staging and does not write to the live host prefix.

Remove only the project's known installed executable and man-page files with:

```sh
sudo make uninstall
```

Use the same `PREFIX` and `DESTDIR` values used during installation. The uninstall target does not recursively delete the prefix and leaves non-empty directories and unrelated files untouched.

## Coreutils implemented

| Tool | Notes |
|---|---|
| `ls` | Basic listing, `-l`, `-a`, `-1` |
| `cp` | File and directory copy (recursive with `-r`) |
| `mv` | Rename / move |
| `rm` | Remove files/directories (`-r`, `-f`) |
| `cat` | Concatenate and print |
| `echo` | Print arguments |
| `mkdir` | Create directories (`-p`) |
| `rmdir` | Remove empty directories |
| `pwd` | Print working directory |
| `wc` | Word/line/byte count |
| `head` | First N lines (`-n`) |
| `tail` | Last N lines (`-n`) |
| `true`, `false` | Boolean commands |
| `test` / `[` | Basic file and string tests |
| `ln` | Hard and symbolic links |
| `chmod` | Change mode (octal) |
| `chown` | Change owner (numeric uid/gid) |
| `tee` | Read stdin, write to files and stdout |
| `sort` | Lexicographic sort |
| `uniq` | Report or omit repeated lines |
| `cut` | Cut fields by delimiter |
| `tr` | Translate or delete characters |
| `basename`, `dirname` | Path component utilities |

## GRUB-related tools

These are **educational/reference implementations only**. Full GRUB functionality (boot-sector writing, complete filesystem probing, EFI image generation, and GRUB environment-block compatibility) is not implemented. Do not point these tools at real boot disks or use them to manage a machine's bootloader.

## Design and safety notes

- C build flags default to `-std=c99 -Wall -Wextra -pedantic -O2`.
- No external C libraries are intentionally required.
- Error messages are intended for stderr and command output for stdout.
- This project does not claim full GNU/POSIX utility compatibility.
- Review the limitations of each command before using it on valuable data.

## License

See the repository's `LICENSE` file for the applicable license terms.

## Disclaimer

These tools are educational/reference software. Do not deploy them as production replacements for system utilities without comprehensive independent review, portability testing, and command-specific regression tests.
