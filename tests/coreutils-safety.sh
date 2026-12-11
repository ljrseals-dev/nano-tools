#!/bin/sh
# Focused regression checks for filesystem and expression utilities.
# All filesystem mutations are confined to a temporary directory.
set -eu

ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
TMP=$(mktemp -d "${TMPDIR:-/tmp}/nano-tools-coreutils.XXXXXX")
BIN="$ROOT/bin"

cleanup() {
    rm -rf "$TMP"
}
trap cleanup 0
trap 'exit 1' HUP INT TERM

fail() {
    echo "FAIL: $*" >&2
    exit 1
}

# cp: ordinary copy and same-inode protections.
printf '%s\n' "copy-source" > "$TMP/source"
"$BIN/cp" "$TMP/source" "$TMP/copied"
cmp "$TMP/source" "$TMP/copied" || fail "cp did not preserve file contents"

if "$BIN/cp" "$TMP/source" "$TMP/source"; then
    fail "cp accepted identical source and destination"
fi
[ "$(cat "$TMP/source")" = "copy-source" ] || fail "cp changed source during same-file rejection"

ln "$TMP/source" "$TMP/hardlink"
if "$BIN/cp" "$TMP/source" "$TMP/hardlink"; then
    fail "cp accepted hard-linked source and destination"
fi
[ "$(cat "$TMP/source")" = "copy-source" ] || fail "cp changed source during hard-link rejection"

mkdir -p "$TMP/tree/child"
printf '%s\n' "nested-data" > "$TMP/tree/data"
if "$BIN/cp" -r "$TMP/tree" "$TMP/tree/child/copy"; then
    fail "cp accepted recursive copy into its own descendant"
fi
[ ! -e "$TMP/tree/child/copy" ] || fail "cp left a destination directory after descendant rejection"

"$BIN/cp" -r "$TMP/tree" "$TMP/tree-copy"
cmp "$TMP/tree/data" "$TMP/tree-copy/data" || fail "cp recursive copy did not preserve contents"

# rm: root/current-directory/ancestor protections and normal scoped removal.
if "$BIN/rm" -rf /; then
    fail "rm accepted recursive removal of root"
fi
mkdir -p "$TMP/rm-root/child"
printf '%s\n' "keep" > "$TMP/rm-root/child/keep"
if (cd "$TMP/rm-root/child" && "$BIN/rm" -rf "$TMP/rm-root"); then
    fail "rm accepted recursive removal of an ancestor of the current directory"
fi
[ -f "$TMP/rm-root/child/keep" ] || fail "rm removed data under a protected ancestor"
if (cd "$TMP/rm-root/child" && "$BIN/rm" -rf .); then
    fail "rm accepted recursive removal of the current directory"
fi
printf '%s\n' "remove" > "$TMP/remove-me"
"$BIN/rm" "$TMP/remove-me"
[ ! -e "$TMP/remove-me" ] || fail "rm did not remove a regular file"
printf '%s\n' "dash" > "$TMP/-remove-me"
(cd "$TMP" && "$BIN/rm" -- -remove-me)
[ ! -e "$TMP/-remove-me" ] || fail "rm -- did not handle a leading-dash filename"

# chmod: valid octal mode plus malformed, signed, whitespace, and out-of-range values.
printf '%s\n' "mode" > "$TMP/mode-file"
"$BIN/chmod" 600 "$TMP/mode-file"
for mode in -1 +600 888 10000 " 600" "600 "; do
    if "$BIN/chmod" "$mode" "$TMP/mode-file"; then
        fail "chmod accepted invalid mode '$mode'"
    fi
done

# chown: reject malformed numeric IDs before attempting any ownership change.
for owner in -1 +1 " 1" ":" "1:2:3" 18446744073709551616; do
    if "$BIN/chown" "$owner" "$TMP/mode-file"; then
        fail "chown accepted invalid owner/group '$owner'"
    fi
done

# test: unary, comparison, precedence, grouping, false, and malformed integer behavior.
"$BIN/test" -n alpha -a 5 -gt 3
"$BIN/test" -z ""
"$BIN/test" -f "$TMP/mode-file"
"$BIN/test" "(" alpha = alpha ")" -a 4 -ge 4
"$BIN/test" 1 -eq 2 -o 3 -gt 2
if "$BIN/test" 1 -eq 2; then
    fail "test returned true for a false integer comparison"
else
    rc=$?
    [ "$rc" -eq 1 ] || fail "test returned unexpected false status $rc"
fi
if "$BIN/test" 1 -eq x; then
    fail "test accepted a non-numeric integer operand"
else
    rc=$?
    [ "$rc" -eq 2 ] || fail "test returned unexpected syntax status $rc"
fi

echo "Coreutils safety regression tests passed."
