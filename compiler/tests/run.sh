#!/usr/bin/env bash
# Runs the tests of the language with the compiler (build/mfox).
#
#  - tests/*.mfox    : `build/mfox run x.mfox`; the output (stdout + stderr) is compared with x.expected.
#                      Optional compiler options on the 1st line: `// options: --dump-tokens`
#                      A line `// no stress` runs it without MFOX_COLLECT_ALWAYS (make stress): for
#                      a test of the threshold of the cycle detector, which that mode does not use.
#  - tests/ll/*.ll   : hand-written .ll files, compiled with clang + runtime (basic chain).
#  - tests/cli/*.sh  : scripts that drive the mfox command (build, run, -o, --emit-ll…), run with
#                      MFOX (absolute path) and a temporary working directory WORK; output in x.expected.
#                      A line `# no stress` runs it without MFOX_COLLECT_ALWAYS.
#                      A script whose output starts with "skipped: reason" is skipped (a file it
#                      reads is not in this copy of the repository: spec/, CHANGELOG, python3).
#
# If the exit code is not 0, the last expected line is "[exit code: N]".
# Usage: tests/run.sh [filter]   (runs only the tests whose name contains the filter)

set -u
cd "$(dirname "$0")/.."

CLANG=${CLANG:-clang}
MFOX=build/mfox
RT=${MFOX_RUNTIME:-build/mfox_rt.o}
TMP=$(mktemp -d)
trap 'rm -rf "$TMP"' EXIT
FILTER=${1:-}

passed=0
skipped=0
failed=0
failed_names=()

# Runs a command and writes its normalized output to $1.
capture() {
    local output=$1; shift
    "$@" >"$output" 2>&1
    local code=$?
    if [ "$code" -ne 0 ]; then
        echo "[exit code: $code]" >>"$output"
    fi
}

check() {
    local name=$1 expected=$2 actual=$3
    if [ ! -f "$expected" ]; then
        echo "MISSING $name (no file $expected)"
        failed=$((failed + 1)); failed_names+=("$name")
    elif diff -u --label expected --label actual "$expected" "$actual" >"$TMP/diff"; then
        passed=$((passed + 1))
    else
        echo "FAILED  $name"
        sed 's/^/        /' "$TMP/diff"
        failed=$((failed + 1)); failed_names+=("$name")
    fi
}

shopt -s nullglob

for ll in tests/ll/*.ll; do
    name=${ll%.ll}
    [[ -n "$FILTER" && "$name" != *"$FILTER"* ]] && continue
    exe="$TMP/$(basename "$name")"
    if ! "${MFOX_CLANG:-$CLANG}" -Wno-override-module -o "$exe" "$ll" "$RT" 2>"$TMP/clang"; then
        echo "FAILED  $name (clang did not compile the .ll)"
        sed 's/^/        /' "$TMP/clang"
        failed=$((failed + 1)); failed_names+=("$name")
        continue
    fi
    capture "$TMP/actual" "$exe"
    check "$name" "$name.expected" "$TMP/actual"
done

for src in tests/*.mfox; do
    name=${src%.mfox}
    [[ -n "$FILTER" && "$name" != *"$FILTER"* ]] && continue
    options=()
    first=$(head -n 1 "$src")
    if [[ "$first" =~ ^//\ options:\ (.*)$ ]]; then
        read -r -a options <<<"${BASH_REMATCH[1]}"
    fi
    if grep -q '^// no stress$' "$src"; then
        capture "$TMP/actual" env -u MFOX_COLLECT_ALWAYS "$MFOX" run "$src" "${options[@]}"
    else
        capture "$TMP/actual" "$MFOX" run "$src" "${options[@]}"
    fi
    check "$name" "$name.expected" "$TMP/actual"
done

for script in tests/cli/*.sh; do
    name=${script%.sh}
    [[ -n "$FILTER" && "$name" != *"$FILTER"* ]] && continue
    work="$TMP/work-$(basename "$name")"
    mkdir -p "$work"
    unset_stress=()
    if grep -q '^# no stress$' "$script"; then unset_stress=(-u MFOX_COLLECT_ALWAYS); fi
    capture "$TMP/actual" env "${unset_stress[@]}" MFOX="$PWD/$MFOX" WORK="$work" TESTS="$PWD/tests" bash "$script"
    if first=$(head -n 1 "$TMP/actual") && [[ "$first" == skipped:* ]]; then
        echo "SKIPPED $name (${first#skipped: })"
        skipped=$((skipped + 1))
        continue
    fi
    check "$name" "$name.expected" "$TMP/actual"
done

total=$((passed + failed))
if [ "$skipped" -ne 0 ]; then
    echo "$passed/$total tests passed ($skipped skipped)"
else
    echo "$passed/$total tests passed"
fi
if [ "$failed" -ne 0 ]; then
    printf '  failed: %s\n' "${failed_names[@]}"
    exit 1
fi
