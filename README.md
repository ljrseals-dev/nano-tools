# mini-unix-tools

A small, clean set of command-line tools that reimplement the essential public interfaces of:

- GNU Core Utilities (coreutils) — the most commonly used everyday tools
- GRUB user-facing utilities

Designed according to classic Unix philosophy (The Unix Programming Environment, The Linux Programming Interface, traditional Linux textbook style):

- Extremely simple, composable, text-based tools
- Each tool does one thing well
- No telemetry, no analytics, no phone-home, no network calls by default
- No backdoors or hidden behavior
- Pure C (POSIX/C99) or pure POSIX shell
- Minimal dependencies (only libc + POSIX)
- Clear, short man-page style documentation
- Easy to pipe and script

These are **minimal but functional reference implementations** focused on correctness for common everyday use cases. They deliberately omit many obscure options and full feature parity with modern GNU versions.

## Directory Layout

```
mini-unix-tools/
├── README.md
├── Makefile
├── coreutils/          # C source for core utilities
├── grub/               # C + shell for GRUB-related tools
├── man/                # Short man-page style docs
└── scripts/            # Helper shell scripts
```

## Building

```sh
make
```

This produces binaries in `bin/`.

```sh
make install PREFIX=/usr/local
```

Installs to `$PREFIX/bin` (default `/usr/local`).

```sh
make clean
```

## Coreutils Implemented

| Tool     | Notes |
|----------|-------|
| `ls`     | Basic listing, `-l`, `-a`, `-1` |
| `cp`     | File and directory copy (recursive with `-r`) |
| `mv`     | Rename / move |
| `rm`     | Remove files/dirs (`-r`, `-f`) |
| `cat`    | Concatenate and print |
| `echo`   | Print arguments |
| `mkdir`  | Create directories (`-p`) |
| `rmdir`  | Remove empty directories |
| `pwd`    | Print working directory |
| `wc`     | Word/line/byte count |
| `head`   | First N lines (`-n`) |
| `tail`   | Last N lines (`-n`) |
| `true`   | Always succeed |
| `false`  | Always fail |
| `test` / `[` | Basic file and string tests |
| `ln`     | Hard and symbolic links |
| `chmod`  | Change mode (octal) |
| `chown`  | Change owner (numeric uid/gid) |
| `tee`    | Read stdin, write to files and stdout |
| `sort`   | Lexicographic sort |
| `uniq`   | Report or omit repeated lines |
| `cut`    | Cut fields by delimiter |
| `tr`     | Translate or delete characters |
| `basename` | Strip directory and suffix |
| `dirname`  | Strip last component |

## GRUB Tools Implemented

These are **minimal reference implementations**. Full GRUB functionality (boot sector writing, complex filesystem probing, EFI image generation, etc.) requires deep platform knowledge and is intentionally simplified.

| Tool              | Notes |
|-------------------|-------|
| `grub-install`    | Basic install stub with device checks and dry-run |
| `grub-mkconfig`   | Generate a minimal grub.cfg skeleton |
| `grub-mkimage`    | Create a minimal GRUB image placeholder |
| `grub-probe`      | Probe path / device type (basic) |
| `grub-editenv`    | Simple environment block editor |
| `grub-script-check` | Syntax check for GRUB scripts (basic) |
| `grub-file`       | File type / architecture probe helper |

## Design Notes

- All C tools compile with `-std=c99 -Wall -Wextra -pedantic`
- No external libraries beyond libc
- Error messages go to stderr; data to stdout
- Exit codes follow traditional conventions
- Safe defaults: refuse to overwrite without force where appropriate, refuse dangerous operations without explicit flags

## License

Public domain / CC0. Do whatever you want.

## Disclaimer

These tools are educational / reference implementations. Do **not** use them as drop-in replacements for production system utilities without thorough testing. Especially do not use the GRUB tools on real boot disks unless you understand exactly what they do.