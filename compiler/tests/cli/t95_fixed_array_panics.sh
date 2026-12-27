# A cell of a fixed array (§4.10) out of range: read in place or from a value, assigned, "op=",
# in a destructuring, in a cell of an array, and the index of the cell of a cell; a valid index too.
cd "$WORK"
while IFS= read -r line; do
    printf 'import io;\nimport os;\ndef three() -> int[3] {\n    return [1, 2, 3];\n}\ndef main() {\n    n := os.args().len + 2;\n    a: int[3] = [1, 2, 3];\n    m: int[2][2] = [[1, 2], [3, 4]];\n    l: int[3][] = [a];\n    %s;\n    io.print("no panic");\n}\n' "$line" > p.mfox
    echo "\$ $line"
    "$MFOX" run p.mfox 2>&1
    echo "[exit $?]"
done <<'CASES'
io.print(a[n])
io.print(three()[n])
io.print(a[0 - n])
a[n] = 0
a[n] += 1
a[0], a[n] = (5, 6)
m[0][n - 1] = 7
io.print(m[n - 2][n])
l[0][n] = 1
l[n][0] = 1
a[n - 1] *= 10; m[1][n - 2] = 9; io.print(f"{a} {m}")
CASES
