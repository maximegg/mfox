# The C to link (§16.1): .o and .a files, -lNAME and -LDIR for build, run and test, in the order
# given; the refused forms; a failed link is an error of the program, not of mfox.
cd "$WORK"
CC=${MFOX_CLANG:-$(command -v clang || command -v clang-19 || command -v clang-18 || command -v clang-17)}
mkdir -p lib
cat > add.c <<'C'
#include <stdint.h>
int32_t c_add(int32_t a, int32_t b) { return a + b; }
C
cat > mul.c <<'C'
#include <stdint.h>
int32_t c_mul(int32_t a, int32_t b) { return a * b; }
C
"$CC" -c add.c -o add.o
"$CC" -c mul.c -o mul.o
ar rcs lib/libmul.a mul.o
cat > main.mfox <<'MFOX'
import io;
import os;
static extern def c_add(a: i32, b: i32) -> i32;
static extern def c_mul(a: i32, b: i32) -> i32;
def main() {
    io.print(str(c_add(2, 3)) + " " + str(c_mul(4, 5)) + " " + str(os.args()[1..]));
}
MFOX
cat > calc_test.mfox <<'MFOX'
import testing;
static extern def c_mul(a: i32, b: i32) -> i32;
def test_mul() -> Null! { try testing.equal(c_mul(6, 7), 42); }
MFOX
step() { echo "\$ mfox $*"; "$MFOX" "$@"; echo "[exit $?]"; }
quiet() { echo "\$ mfox $*"; "$MFOX" "$@" 2>&1 | grep '^error\|^internal'; echo "[exit ${PIPESTATUS[0]}]"; }

step build main.mfox add.o lib/libmul.a -o prog
./prog
step build main.mfox add.o -Llib -lmul -o prog2
./prog2
step run main.mfox -Llib add.o -lmul -- x y
step test calc_test.mfox -Llib -lmul
quiet build main.mfox add.o                # c_mul is missing: the link fails
quiet test calc_test.mfox
step build main.mfox -l
step build main.mfox -L
step build main.mfox -Lnothing
step build main.mfox nothing.o
step build main.mfox add.c
step build main.mfox lib/libmul.so
step build main.mfox notes.txt
mkdir dir.o
step build main.mfox dir.o
step check main.mfox add.o
step check main.mfox -lm
step test calc_test.mfox -l
ls
