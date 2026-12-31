# The panics of the additions of 1.3, at the place of the call. math.clamp: bounds in the wrong
# order (int and float), a NaN bound (a NaN x is not one: it gives NaN). d.clear() is a change like
# the others: it panics in a loop over the dictionary, from the __eq__ or the __hash__ of a key
# during a lookup, and from a __str__ while the dictionary is converted to text.
cd "$WORK"
for call in "math.clamp(5, 10, 3)" "math.clamp(0.5, 1.0, 0.0)" "math.clamp(0.5, math.NAN, 1.0)" "math.clamp(0.5, 0.0, math.NAN)" "math.clamp(math.NAN, 0.0, 1.0)"; do
cat > clamp.mfox <<MFOX
import io;
import math;

def main() {
    io.print($call);
}
MFOX
echo "$call:"
"$MFOX" run clamp.mfox 2>&1
echo "[exit code: $?]"
done
for mode in loop eq hash str; do
cat > $mode.mfox <<MFOX
import io;

class K(Printable, Hashable) {
    n: int;
    def __init__(self, n: int) { self.n = n; }
    def __eq__(readonly self, other: readonly K) -> bool {
        if ("$mode" == "eq" && armed) {
            armed = false;
            table.clear();
        }
        return self.n == other.n;
    }
    def __hash__(readonly self) -> int {
        if ("$mode" == "hash" && armed) {
            armed = false;
            table.clear();
        }
        return 7;
    }
    def __str__(readonly self) -> str {
        if ("$mode" == "str") table.clear();
        return "k" + str(self.n);
    }
}

table: {K: int} = {};
armed: bool = false;

def main() {
    table[K(1)] = 1;
    table[K(2)] = 2;
    armed = true;
    mode := "$mode";
    if (mode == "loop") {
        for (k, v in table) table.clear();
    } else if (mode == "str") {
        io.print(table);
    } else {
        io.print(table.contains(K(2)));
    }
}
MFOX
echo "clear, $mode:"
"$MFOX" run $mode.mfox 2>&1
echo "[exit code: $?]"
done
