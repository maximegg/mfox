# A field of a tuple in a cell (§4.8): the key must be there and the index in range, for "=",
# "op=" and a destructuring.
cd "$WORK"
while IFS= read -r line; do
    printf 'import io;\nimport os;\ndef main() {\n    n := os.args().len;\n    d: {str: (x: int, y: int)} = {"a": (x: 1, y: 2)};\n    t := [(x: 1, y: 2)];\n    %s;\n    io.print("no panic");\n}\n' "$line" > p.mfox
    echo "\$ $line"
    "$MFOX" run p.mfox 2>&1
    echo "[exit $?]"
done <<'CASES'
d["b"].x = 3
d["b"].x += n
d["a"].y, d["b"].x = (3, 4)
t[n].x = 3
t[n].y -= 1
t[0].x, t[n].y = (3, 4)
d["a"].x += n; io.print(str(d))
CASES
