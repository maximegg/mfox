# The documentation cannot go stale: doc/verify.py compiles and runs each program of
# doc/source.en.md and doc/source.fr.md with the compiler just built (found first in PATH), and
# compares its output with the documentation. Skipped without python3, needed only here.
# no stress
doc="$TESTS/../../doc"
command -v python3 >/dev/null || { echo "skipped: no python3"; exit 0; }
[ -f "$doc/verify.py" ] || { echo "doc/verify.py is missing"; exit 1; }
mkdir -p "$WORK/bin"
ln -s "$MFOX" "$WORK/bin/mfox"
if PATH="$WORK/bin:$PATH" python3 "$doc/verify.py" > "$WORK/out.txt" 2>&1; then
    echo "each program of the documentation gives the output it shows"
else
    cat "$WORK/out.txt"
    exit 1
fi
