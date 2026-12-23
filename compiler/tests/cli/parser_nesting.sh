# Nesting limit (§16.2): 1000 levels are read, at 1001 a single error, and the parser does not crash
# at 100000. The body of the function counts as one level.
# no stress
cd "$WORK"
repeat() { local r=""; for ((k = 0; k < $2; k++)); do r+=$1; done; printf '%s' "$r"; }
for n in 1000 1001 100000; do
    m=$((n - 1))
    printf 'def f() { x := %s2%s; y := 3; }\n' "$(repeat '{1: ' $m)" "$(repeat '}' $m)" > dict_$n.mfox
    printf 'def f() %s%s\ndef g() { }\n' "$(repeat '{' $n)" "$(repeat '}' $n)" > block_$n.mfox
done
for f in dict_1000 dict_1001 block_1000 block_1001; do
    echo "== $f"
    "$MFOX" check --dump-ast $f.mfox 2>&1 >/dev/null | cut -c 1-80
    echo "[exit ${PIPESTATUS[0]}]"
done
for f in dict_100000 block_100000; do
    echo "== $f"
    "$MFOX" check --dump-ast $f.mfox 2>&1 >/dev/null | grep -c '^error'
done
