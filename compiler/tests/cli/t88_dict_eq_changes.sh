# The __eq__ of a custom key runs during a lookup of the dictionary (§4.5): if it modifies that
# dictionary (an insertion that makes it grow, an assignment, a removal), the entries and the
# index would move under the lookup, which then read freed memory (or looped forever). It now
# panics, at the place of the change, like a change during a loop. A lookup of the same
# dictionary from __eq__ (it changes nothing) stays allowed. Every key hashes to 7: each lookup
# compares with the keys already there.
cd "$WORK"
for change in insert remove read; do
cat > $change.mfox <<MFOX
import io;

class Key(Hashable) {
    n: int;
    def __init__(self, n: int) { self.n = n; }
    def __eq__(readonly self, other: readonly Key) -> bool {
        meddle();
        return self.n == other.n;
    }
    def __hash__(readonly self) -> int { return 7; }
}

table: {Key: int} = {};
busy: bool = false;

def meddle() {
    if (busy) return;
    busy = true;
    mode := "$change";
    if (mode == "insert") {
        for (i := 100; i < 200; i += 1) table[Key(i)] = i;
    } else if (mode == "remove") {
        table.remove(Key(1));
    } else {
        io.print("  inside __eq__: " + str(table.contains(Key(1))));
    }
    busy = false;
}

def main() {
    table[Key(1)] = 1;
    io.print("$change:");
    table[Key(2)] = 2;
    io.print("  " + str(table.get(Key(1)) ?? -1) + " " + str(table.len));
}
MFOX
"$MFOX" run $change.mfox 2>&1
echo "[exit code: $?]"
done
