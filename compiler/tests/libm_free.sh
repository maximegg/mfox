#!/usr/bin/env bash
# The runtime is linked into every program, and some links have no -lm (tests/ll, the seed): it
# must not call a function of libm. Two objects are checked with nm: build/mfox_rt.o, made by $CC,
# and the runtime compiled by clang, which keeps calls that gcc turns into instructions (ceil, in
# 1.2.0-rc.1). An undefined symbol that libm defines, and libc does not, is an error.
set -u
cd "$(dirname "$0")/.."
CC=${CC:-cc}
CLANG=${CLANG:-clang}
find_lib() {
    for c in "$CC" "$CLANG"; do
        p=$("$c" -print-file-name="$1" 2>/dev/null)
        [ -f "$p" ] && { echo "$p"; return; }
    done
}
libm=$(find_lib libm.so.6)
libc=$(find_lib libc.so.6)
if [ -z "$libm" ] || [ -z "$libc" ]; then
    echo "libm-free runtime: skipped (libm.so.6 or libc.so.6 not found)"
    exit 0
fi
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
exports() { nm -D --defined-only "$1" | awk '{ sub(/@.*/, "", $3); print $3 }' | sort -u; }
exports "$libm" > "$tmp/libm"
exports "$libc" > "$tmp/libc"
comm -23 "$tmp/libm" "$tmp/libc" > "$tmp/only_libm"
if ! "$CLANG" -std=c11 -O2 -c runtime/mfox_rt.c -o "$tmp/clang.o" 2> "$tmp/err"; then
    echo "FAILED  libm-free runtime: clang does not compile runtime/mfox_rt.c"
    sed 's/^/        /' "$tmp/err"
    exit 1
fi
status=0
for pair in "build/mfox_rt.o:$CC" "$tmp/clang.o:$CLANG"; do
    object=${pair%%:*}
    compiler=${pair#*:}
    nm "$object" | awk '$1 == "U" { print $2 }' | sort -u > "$tmp/undefined"
    bad=$(comm -12 "$tmp/only_libm" "$tmp/undefined" | tr '\n' ' ')
    if [ -n "$bad" ]; then
        echo "FAILED  libm-free runtime: the runtime built by $compiler calls libm: $bad"
        status=1
    fi
done
[ "$status" = 0 ] && echo "libm-free runtime: no function of libm in build/mfox_rt.o ($CC) nor in the runtime built by $CLANG"
exit "$status"
