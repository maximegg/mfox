# The panics of i32, u32 and f32 (§4.1, §4.6): overflows, conversions out of range, shifts. The
# values come from os.args(), so that nothing is computed at compile time.
cd "$WORK"
while IFS= read -r line; do
    printf 'import io;\nimport os;\nimport math;\ndef main() {\n    n := os.args().len;\n    %s;\n    io.print("no panic");\n}\n' "$line" > p.mfox
    echo "\$ $line"
    "$MFOX" run p.mfox 2>&1
    echo "[exit $?]"
done <<'CASES'
a := i32(2147483647); a = a + i32(n)
a := i32(-2147483648); a = a - i32(n)
a := i32(65536); a = a * 65536 * i32(n)
x: i32 = -2147483648; y := x / i32(-n)
x: i32 = -2147483648; y := -(x * i32(n))
u: u32 = 0; u = u - u32(n)
u: u32 = 4294967295; u = u + u32(n)
u: u32 = 65536; u = u * 65536 * u32(n)
a := i32(7); b := a / i32(n - 1)
u := u32(7); b := u % u32(n - 1)
a := i32(1); s := a << i32(31 + n)
u := u32(1); s := u >> u32(31 + n)
k := i32(3000000000 * n)
k := u32(-1 * n)
k := i32(1e10 * float(n))
k := u32(-1.5 * float(n))
k := i32(math.NAN)
k := i32(u32(4000000000) / u32(n))
k := u32(i32(-n))
b := byte(u32(7) * 100 * u32(n))
f := f32(1e30) * f32(1e10) * f32(n); io.print(str(f) + " " + str(-f) + " " + str(f - f))
CASES
