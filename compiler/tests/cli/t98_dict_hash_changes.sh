# The __hash__ of a custom key runs during a lookup of the dictionary, and for every key when it
# grows (§4.5). Before 1.2.1 it had no guard: a removal from __hash__ while the dictionary grew was
# lost (the key stayed, the length went wrong), and an insertion could reach a key freed while its
# own __hash__ ran. It now panics at the place of the change, as for __eq__ since 1.1.1. A lookup
# from __hash__ stays allowed, and sees the whole dictionary even while it grows (the hashes are
# computed before the entries move). A copy made in __hash__ is not locked.
cd "$WORK"
for change in insert remove read copy; do
cat > $change.mfox <<MFOX
import io;

class Key(Hashable) {
    n: int;
    def __init__(self, n: int) { self.n = n; }
    def __eq__(readonly self, other: readonly Key) -> bool { return self.n == other.n; }
    def __hash__(readonly self) -> int {
        if (armed && self.n == 3) meddle();
        return self.n;
    }
}

table: {Key: int} = {};
armed: bool = false;

def meddle() {
    armed = false;
    mode := "$change";
    if (mode == "insert") {
        for (j in 200..240) table[Key(j)] = j;
    } else if (mode == "remove") {
        table.remove(Key(3));
    } else if (mode == "read") {
        io.print("  inside __hash__: " + str(table.contains(Key(5))) + " " + str(table.get(Key(6)) ?? -1));
    } else {
        c := table.copy();
        c[Key(50)] = 50;
        c.remove(Key(0));
        io.print("  the copy: " + str(c.len));
    }
}

def main() {
    for (i in 0..8) table[Key(i)] = i;      // full: the next insertion makes it grow
    io.print("$change:");
    armed = true;
    table[Key(100)] = 100;
    n := 0;
    for (k, v in table) n += 1;
    io.print("  " + str(table.len) + " " + str(n) + " " + str(table.contains(Key(3))));
}
MFOX
"$MFOX" run $change.mfox 2>&1
echo "[exit code: $?]"
done
