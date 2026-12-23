# Slice 8: the mfox command (§16.1): build, run, -o, --emit-ll, and the refused combinations.
cd "$WORK"
cat > hello.mfox <<'MFOX'
import io;
import os;
def main() -> int {
    a := os.args();
    for (i := 1; i < a.len; i += 1) io.print("arg " + str(i) + ": " + a[i]);
    io.print("hello from " + a[0]);
    return 7;
}
MFOX
step() { echo "\$ mfox $*"; "$MFOX" "$@"; echo "[exit $?]"; }

step build hello.mfox                      # executable: the file without .mfox
./hello; echo "[exit $?]"
ls
step build hello.mfox -o bin --emit-ll     # -o chooses the name; --emit-ll keeps bin.ll
./bin x; echo "[exit $?]"
grep -c 'define' bin.ll >/dev/null && echo "bin.ll holds the LLVM IR"
mkdir out
step build hello.mfox -o out/prog
./out/prog; echo "[exit $?]"
step run hello.mfox -- "a b" c             # arguments after --; the exit code of main
step run hello.mfox --emit-ll              # run keeps hello.ll in the current directory
test -f hello.ll && echo "hello.ll kept"
step check hello.mfox
step build hello.mfox -o missing/prog      # refused before compiling
step build hello.mfox -o out
step build hello.mfox -o hello.mfox
step run hello.mfox -o x
step check hello.mfox -o x
step check hello.mfox --emit-ll
step build hello.mfox --strict --allow-ignored-errors
step build
step build a.mfox b.mfox
step build hello.mfox --frob
step frob hello.mfox
step build nothing.mfox
