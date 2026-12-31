# mfox fmt (§16.6): one case per rule, each shown before and after, and the command itself.
# A list, a call or parameters that end with a comma get one element per line, without it they
# keep their lines; the import lines keep their order, the names of a from … import are sorted
# (as isort does: UPPER_CASE, then Capitalized, then the others; a name with as by its own name);
# the comments stay in place, those at the end of a line included. --check rewrites nothing, names
# each file that would change, code 1; a syntax error leaves the file untouched, code 2. mfox fmt -
# reads the standard input and writes the standard output; a syntax error writes nothing there.
cd "$WORK"
show() {
    echo "--- $1 before"
    cat "$1"
    "$MFOX" fmt "$1"
    echo "[fmt: $?]"
    echo "--- $1 after"
    cat "$1"
    "$MFOX" fmt --check "$1"
    echo "[second pass, --check: $?]"
}

cat > comma.mfox <<'MFOX'
def total(a: int, b: int, c: int,) -> int { return a + b + c; }
def main() {
    long := total(1,
                  2,
                  3);
    split := total(
        1, 2,
        3,
    );
    one_line := [1, 2, 3,];
    kept := [1, 2,
             3];
    d := {"a": [1, 2,], "b": [3]};
}
enum Season {
    Spring, Summer,
    Autumn, Winter,
}
MFOX
show comma.mfox

mkdir -p m
echo 'x: int = 1; y: int = 2; z: int = 3; def w() {} const LIMIT: int = 1; const MAX: int = 2; class Mind {} class Seen {}' > m/b.mfox
cp m/b.mfox m/a.mfox
cat > imports.mfox <<'MFOX'
import m.b;
import m.a;
from m.b import z, Seen, x as first, MAX, y, Mind, LIMIT as top, w;
from m.a import y,
    x;
from m.a import z, /* kept as it is */ w;
def main() {}
MFOX
show imports.mfox

cat > comments.mfox <<'MFOX'
// at the top
class Token {
  kind: int;          // the kind
  offset: int;        // in bytes
  length: int = 0; // one space: kept at one
      // takes the indentation of the next line
  def size(self) -> int {
    return self.length;   /* a block comment */
          // before the closing brace: the indentation of the contents
  }
}
def main() {} // after a declaration
// at the end
MFOX
show comments.mfox

cat > layout.mfox <<'MFOX'
import io;
def sign(x:int)->int
{
    if(x<0) return -1;
    else if (x==0)
        return 0;
    if (x > 100) {
        return 2;
    }
    else {
        return 1;
    }
}
def check(c: bool) {
    if (c) { io.print("yes"); }
    else { io.print("no"); }


    n := 3;
    {
        inner := n - -1;
        io.print(str(inner));
    }
}
def main() {

    t := (q: 1, r: 2);
    f := (run: def() => 1, name: "f");
    x: int? = null;
    for (k := 0; ; k += 1) { if (k > 2) break; }
    total := sign(4) + sign(-4) +
        sign(0);
    message := "a long text " + str(total)
            + " on two lines";
    values := [
      t.q, t.r,
      f.run()];
    check(values.len > 2 && !(x != null));
    io.print(message);
}
MFOX
show layout.mfox
"$MFOX" run layout.mfox

# fmt reads the syntax only: a type error does not stop it
cat > types.mfox <<'MFOX'
def main() {
    x: int??=null;
    f := (run: def() => 1, name: "f");
    n := f.0()+1;
}
MFOX
show types.mfox

echo "--- the command"
mkdir -p dir/sub dir/.hidden
printf 'def main() {}\n' > dir/ok.mfox
printf 'def main(){}\n' > dir/sub/messy.mfox
printf 'def main(){}\n' > dir/.hidden/skipped.mfox
printf 'def main(){}\n' > dir/notes.txt
printf 'def main( {}\n' > dir/broken.mfox
cp dir/broken.mfox broken.orig
"$MFOX" fmt --check dir/ok.mfox
echo "[--check, formatted: $?]"
"$MFOX" fmt --check dir
echo "[--check, a directory: $?]"
cmp -s dir/broken.mfox broken.orig && echo "broken.mfox: untouched"
"$MFOX" fmt --check dir/sub
echo "[--check, unformatted: $?]"
cat dir/sub/messy.mfox
"$MFOX" fmt dir
echo "[fmt: $?]"
cat dir/sub/messy.mfox dir/.hidden/skipped.mfox dir/notes.txt
cmp -s dir/broken.mfox broken.orig && echo "broken.mfox: untouched"
rm dir/broken.mfox
"$MFOX" fmt dir
echo "[fmt again: $?]"
cd dir/sub && "$MFOX" fmt && cd ../..
echo "[fmt in the current directory: $?]"
mkdir -p empty
"$MFOX" fmt empty
echo "[$?]"
"$MFOX" fmt nothing.mfox
echo "[$?]"
"$MFOX" fmt dir/notes.txt
echo "[$?]"
"$MFOX" fmt --width 80 dir
echo "[$?]"
"$MFOX" fmt dir dir/ok.mfox
echo "[$?]"
echo "--- mfox fmt -"
printf 'from m.b import y, MAX, Mind;\ndef main() {\nif(MAX>1){\nx:=[1,2];\n}\n}\n' | "$MFOX" fmt -
echo "[fmt -: $?]"
printf 'def main( {}\n' | "$MFOX" fmt - > stdout.txt
echo "[fmt -, a syntax error: $?, $(wc -c < stdout.txt) bytes on the standard output]"
printf 'def main() {}\n' | "$MFOX" fmt - --check
echo "[$?]"
"$MFOX" fmt --help
echo "[$?]"
