# Converting a dictionary to text (str, io.print, f-strings, StrBuilder.add) runs the __str__ of
# its keys and values (§4.6). Before 1.2.1 the value was read after the __str__ of the key: a key
# that removed an entry left a freed value to show (a crash). Now, as for (k, v in d) does, the key
# and the value are read and held before any __str__ runs, and a change of the length panics at
# the place of the conversion (for a dictionary inside another container, the outermost one). A
# change that keeps the length (a new value for a key) shows the value read before.
cd "$WORK"
for change in object str last assign nested fstring builder; do
cat > $change.mfox <<MFOX
import io;

class V(Printable) {
    name: str;
    def __init__(self, name: str) { self.name = name; }
    def __str__(readonly self) -> str { return self.name; }
}

class K(Printable, Hashable) {
    n: int;
    def __init__(self, n: int) { self.n = n; }
    def __eq__(readonly self, other: readonly K) -> bool { return self.n == other.n; }
    def __hash__(readonly self) -> int { return self.n; }
    def __str__(readonly self) -> str {
        mode := "$change";
        if (mode == "str" && self.n == 1) words.remove(K(1));
        else if (mode == "last" && self.n == 2) table.remove(K(0));
        else if (mode == "assign" && self.n == 1) table[K(1)] = V("new" + str(1));
        else if (mode != "str" && self.n == 1) table.remove(K(1));
        return "k" + str(self.n);
    }
}

table: {K: V} = {};
words: {K: str} = {};

def main() {
    for (i in 0..3) {
        table[K(i)] = V("v" + str(i));
        words[K(i)] = "w" + str(i);
    }
    io.print("$change:");
    mode := "$change";
    if (mode == "str") {
        io.print(words);
    } else if (mode == "nested") {
        all := [table];
        io.print(all);
    } else if (mode == "fstring") {
        io.print(f"table {table}");
    } else if (mode == "builder") {
        b := StrBuilder();
        b.add(table);
        io.print(b);
    } else {
        io.print(table);
        io.print(table);
    }
}
MFOX
"$MFOX" run $change.mfox 2>&1
echo "[exit code: $?]"
done
