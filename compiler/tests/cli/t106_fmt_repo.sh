# The code of the repository is laid out by mfox fmt (§16.6): the compiler, the standard library and
# the programs of the documentation, except its ```mfox unformatted blocks (the "before" example of
# the fmt page). tests/ is not checked: some of its programs are left as they were written.
doc="$TESTS/../../doc"
cd "$TESTS/.."
"$MFOX" fmt --check src
echo "[src: $?]"
"$MFOX" fmt --check lib
echo "[lib: $?]"
[ -f "$doc/source.en.md" ] || { echo "skipped: no doc/source.en.md"; exit 0; }
mkdir -p "$WORK/doc"
for lang in en fr; do
    awk -v out="$WORK/doc/$lang" '/^```mfox( |$)/ { on = 1; n++; if ($2 == "unformatted") { skip++; on = 2 } else f = sprintf("%s_%03d.mfox", out, n); next }
                                  on && /^```/ { on = 0; next }
                                  on == 1 { print > f }
                                  END { print skip " block(s) unformatted on purpose" > "/dev/stderr" }' "$doc/source.$lang.md"
done 2>&1
cd "$WORK"
"$MFOX" fmt --check doc
echo "[doc: $?]"
