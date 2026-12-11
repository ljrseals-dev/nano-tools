#!/bin/sh
set -eu
ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
TMP=$(mktemp -d /tmp/nano-tools-install-test.XXXXXX)
STAGE="$TMP/stage"
PREFIX=/opt/nano-tools
BINDIR="$STAGE$PREFIX/bin"
cleanup() { rm -rf "$TMP"; }
trap cleanup EXIT HUP INT TERM
cd "$ROOT"
make clean
make test
make install DESTDIR="$STAGE" PREFIX="$PREFIX"
for tool in ls cp rm cat true false grub-probe grub-install; do
    if [ ! -x "$BINDIR/$tool" ]; then
        echo "FAIL: missing installed executable: $tool" >&2
        exit 1
    fi
done
mkdir -p "$BINDIR"
printf '%s\n' "keep-me" > "$BINDIR/unrelated-sentinel"
make uninstall DESTDIR="$STAGE" PREFIX="$PREFIX"
if [ ! -f "$BINDIR/unrelated-sentinel" ]; then
    echo "FAIL: uninstall removed an unrelated file" >&2
    exit 1
fi
if [ -e "$BINDIR/ls" ]; then
    echo "FAIL: uninstall left a project executable behind" >&2
    exit 1
fi
if make check-prefix PREFIX=/usr; then
    echo "FAIL: protected /usr/bin prefix was accepted" >&2
    exit 1
fi
echo "Install safety tests passed."
