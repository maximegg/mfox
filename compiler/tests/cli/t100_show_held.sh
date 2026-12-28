# Converting a tuple or a T[n] to text does not retain it (codegen.mfox, show_function): the
# caller holds it. A __str__ that replaces the global being shown (a tuple, a T[n]) shows the old
# value: the conversion got a copy that is held. The cells of an array and the values of a
# dictionary are held while they are shown (before 1.2.1 a tuple read from a cell was not: an array
# emptied by a __str__ crashed). Every case is checked under ASan by make asan.
cd "$WORK"
cat > held.mfox <<'MFOX'
import io;

class P(Printable) {
    name: str;
    def __init__(self, name: str) { self.name = name; }
    def __str__(readonly self) -> str {
        if (self.name == "first") {
            cells = [P("x" + str(1)), P("y" + str(1))];
            pair = (a: P("z" + str(1)), b: P("w" + str(1)));
        } else if (self.name == "row") {
            rows.clear();
            grid.clear();
        } else if (self.name == "slot") {
            slots[0] = (a: P("other" + str(1)), b: P("other" + str(2)));
        }
        return self.name;
    }
}

static cells: P[2] = [P("first" + ""), P("second" + str(1))];
static pair: (a: P, b: P) = (a: P("fir" + "st"), b: P("second" + str(2)));
static rows: (a: P, b: P)[] = [];
static grid: P[2][] = [];
static slots: {int: (a: P, b: P)} = {};

def main() {
    io.print(pair);
    io.print(cells);
    rows.push((a: P("ro" + "w"), b: P("after" + str(1))));
    io.print(rows);
    io.print(rows.len);
    grid.push([P("ro" + "w"), P("after" + str(2))]);
    rows.push((a: P("x" + ""), b: P("y" + "")));
    io.print(grid);
    slots[0] = (a: P("sl" + "ot"), b: P("kept" + str(1)));
    io.print(slots);
    io.print(slots);
}
MFOX
"$MFOX" run held.mfox 2>&1
echo "[exit code: $?]"
