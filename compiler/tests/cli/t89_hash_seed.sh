# The hash of the dictionaries is keyed at random for each process (§4.5): SipHash-1-3, for the
# str, the int and the tuples. Within a run, a str always has the same hash; from one run to the
# next, it changes (two runs give the same value with a probability of 2^-64). int.__hash__() is the
# int itself. A dictionary of str keys and one of tuple keys (their hash combines those of the
# fields, keyed too) find their 1000 keys. The order of a dictionary is that of insertion,
# whatever the hash. random.seed(42) gives the same draws in each run: its key is not the one of
# the hash.
cd "$WORK"
cat > hash.mfox <<'MFOX'
import io;
import random;

def main() {
    io.print(str("key".__hash__()));
    io.print("same in a run: " + str("key".__hash__() == ("k" + "ey").__hash__()));
    io.print("int: " + str((42).__hash__()));
    d: {str: int} = {};
    t: {(a: int, b: int): str} = {};
    for (i := 0; i < 1000; i += 1) {
        d["k" + str(999 - i)] = i;
        t[(i % 7, i)] = str(i);
    }
    keys := d.keys();
    io.print("order: " + keys[0] + " " + keys[1] + " " + keys[999] + " " + str(d["k0"]) + " " + t[(3, 500)]);
    random.seed(42);
    io.print("random: " + str(random.int_between(1, 1000000)) + " " + str(random.int_between(1, 1000000)));
}
MFOX
"$MFOX" build hash.mfox || exit 1
./hash > one.txt
./hash > two.txt
echo "str hash: $( [ "$(sed -n 1p one.txt)" != "$(sed -n 1p two.txt)" ] && echo "differs between runs" || echo "same in both runs")"
sed -n '2,$p' one.txt
cmp -s <(sed -n '2,$p' one.txt) <(sed -n '2,$p' two.txt) && echo "the rest: same in both runs"
