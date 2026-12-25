# Default values across modules (§8.1): evaluated in the module of the function, so a default
# value may name a constant or an enumeration that the caller does not see; a named call of a
# function of another module; an unknown name.
cd "$WORK"
cat > shapes.mfox <<'MFOX'
static const HIDDEN: str = "hidden";
const SIZE: int = 7;
enum Unit { Cm, Inch }
def describe(n: int = SIZE, label: str = HIDDEN, unit: Unit = Unit.Inch) -> str {
    return f"{n} {label} {unit}";
}
MFOX
cat > main.mfox <<'MFOX'
import io;
import shapes;
def main() {
    io.print(shapes.describe());
    io.print(shapes.describe(label: "shown"));
    io.print(shapes.describe(1, label: "x"));
}
MFOX
"$MFOX" run main.mfox 2>&1
echo "[exit code: $?]"
cat > bad.mfox <<'MFOX'
import shapes;
def main() {
    shapes.describe(size: 1);
}
MFOX
"$MFOX" check bad.mfox 2>&1
echo "[exit code: $?]"
