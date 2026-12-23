# A panic raised two calls deep in the standard library (§11.4): it shows the call in the user's
# program, never a line of lib/, whether the functions of lib/ call each other directly, through a
# static function, or through a function value made in lib/. The library here is a copy of lib/
# with a small module of its own (probe), for the test only.
cd "$WORK"
mkdir lib
cp "$TESTS"/../lib/*.mfox lib/
cat > lib/probe.mfox <<'MFOX'
// Test module: outer() calls inner(), which panics.
def inner(n: int) -> int {
    if (n < 0) panic("probe.inner: " + str(n) + " is negative");
    t := [1, 2, 3];
    return t[n];                       // an index out of bounds is a panic too
}

def outer(n: int) -> int { return middle(n) + 1; }

static def middle(n: int) -> int { return inner(n); }

def through_value(n: int) -> int {
    f := inner;
    return f(n);
}
MFOX
cat > main.mfox <<'MFOX'
import io;
import probe;

def main() {
    io.print(str(probe.outer(1)));
    io.print(str(probe.outer(-4)));
}
MFOX
cat > index.mfox <<'MFOX'
import probe;
def main() { x := probe.outer(7); }
MFOX
cat > value.mfox <<'MFOX'
import probe;
def main() {
    x := probe.through_value(-1);
}
MFOX
MFOX_LIB="$WORK/lib" "$MFOX" run main.mfox; echo "[exit $?]"
MFOX_LIB="$WORK/lib" "$MFOX" run index.mfox; echo "[exit $?]"
MFOX_LIB="$WORK/lib" "$MFOX" run value.mfox; echo "[exit $?]"
