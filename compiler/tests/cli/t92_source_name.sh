# The source file can have any name, as in 1.1 (§16.1, §17): mfox build, run and check take the first
# argument that is neither an option nor C to link; a second one is refused. mfox test only runs
# the files *_test.mfox. An executable that would replace the source is refused.
cd "$WORK"
cat > prog <<'MFOX'
import io;
import os;
def main() -> int {
    io.print("hello from " + os.args()[0] + " " + str(os.args()[1..]));
    return 3;
}
MFOX
step() { echo "\$ mfox $*"; "$MFOX" "$@"; echo "[exit $?]"; }
step build prog -o hello
./hello; echo "[exit $?]"
step run prog -- a b
step check prog
step build prog                 # the executable would be prog itself
head -c 11 prog; echo
step build prog notes.txt
step run main.mfox prog
step test prog
