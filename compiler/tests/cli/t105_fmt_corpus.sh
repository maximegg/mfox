# mfox fmt (§16.6) on every program of tests/ and of the documentation, in a copy: their tokens do
# not change (--dump-tokens, without the positions; the names of a from … import are compared
# sorted), a file with a syntax error is not touched, a second pass changes nothing, and each test
# program it changes gives the same output, its positions and the source lines quoted in its
# messages aside. Sorted names can put messages in another order: those files are named.
# no stress
doc="$TESTS/../../doc"
[ -f "$doc/source.en.md" ] || { echo "skipped: no doc/source.en.md"; exit 0; }
cd "$WORK"
mkdir -p copy/tests docs
for d in "$TESTS"/*/; do
    case "$(basename "$d")" in cli|ll) ;; *) cp -r "$d" copy/tests/ ;; esac
done
cp "$TESTS"/*.mfox "$TESTS"/*.expected copy/tests/
for lang in en fr; do
    awk -v out="docs/$lang" '/^```mfox( |$)/ { n++; f = sprintf("%s_%03d.mfox", out, n); on = 1; next }
                             on && /^```/ { on = 0; next }
                             on { print > f }' "$doc/source.$lang.md"
done
find copy docs -name '*.mfox' | sort > files.txt
# the tokens, one per line without its position; after "from m import", the names sorted
tokens() {
    "$MFOX" check "$1" --dump-tokens 2>&1 | sed -E 's/^[0-9]+:[0-9]+ +//' | awk '
        $1 == "identifier" && $2 == "from" { from = 1 }
        $2 == ";" {
            for (i = 2; i <= n; i++) { v = names[i]; for (j = i - 1; j >= 1 && names[j] > v; j--) names[j + 1] = names[j]; names[j + 1] = v }
            for (i = 1; i <= n; i++) print names[i]
            n = 0; from = 0; names_on = 0
        }
        names_on { names[++n] = $0; next }
        { print }
        from && $1 == "keyword" && $2 == "import" { names_on = 1 }'
}
mkdir -p before
k=0
while read -r f; do
    k=$((k + 1))
    tokens "$f" > "before/$k"
    cp "$f" "before/$k.mfox"
done < files.txt

cd copy && "$MFOX" fmt . > ../changed.txt 2> ../errors.txt; echo "[fmt tests: $?]"; cd ..
cd docs && "$MFOX" fmt . >> ../changed.txt 2>> ../errors.txt; echo "[fmt doc: $?]"; cd ..
grep -a -q "internal error" errors.txt && grep -a "internal error" errors.txt

k=0
bad=0
untouched=0
while read -r f; do
    k=$((k + 1))
    if ! tokens "$f" | cmp -s - "before/$k"; then
        echo "tokens changed: $f"
        bad=1
    fi
    name=${f#copy/}
    name=${name#docs/}
    if grep -a -q -- "--> $name:" errors.txt; then
        if cmp -s "$f" "before/$k.mfox"; then untouched=$((untouched + 1)); else echo "touched despite its error: $f"; bad=1; fi
    fi
done < files.txt
[ "$bad" = 0 ] && echo "tokens: the same in every file"
[ "$untouched" -gt 0 ] && echo "the files with a syntax error: untouched"

cd copy && "$MFOX" fmt --check . > ../again.txt 2>/dev/null; cd ..
cd docs && "$MFOX" fmt --check . >> ../again.txt 2>/dev/null; cd ..
if [ -s again.txt ]; then echo "a second pass would change:"; cat again.txt; else echo "second pass: nothing more to change"; fi

# The test programs it changed: the same output as tests/x.expected, apart from the positions and
# the lines of source shown under a message.
normal() { grep -a -v -E '^ *[0-9]* *\|' | sed -E 's/[0-9]+/N/g; s/ +/ /g'; }
bad=0
cd copy
while read -r f; do
    case "$f" in tests/*.mfox) ;; *) continue ;; esac
    case "$f" in tests/*/*) continue ;; esac
    first=$(head -n 1 "$f")
    [[ "$first" == "// options:"* ]] && continue
    "$MFOX" run "$f" > ../out.txt 2>&1
    code=$?
    [ "$code" -ne 0 ] && echo "[exit code: $code]" >> ../out.txt
    if ! diff <(normal < ../out.txt) <(normal < "${f%.mfox}.expected") > /dev/null; then
        if diff <(normal < ../out.txt | sort) <(normal < "${f%.mfox}.expected" | sort) > /dev/null; then
            echo "the same messages, in another order (sorted import names): $f"
        else
            echo "another output: $f"
            bad=1
        fi
    fi
done < ../changed.txt
cd ..
[ "$bad" = 0 ] && echo "outputs: the same for every test program it changed"
exit 0
