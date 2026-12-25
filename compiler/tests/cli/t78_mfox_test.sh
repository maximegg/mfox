# mfox test (§16.5) and the module testing (§13.7): the files *_test.mfox, their functions test_…,
# each in a process of its own; a failure at the line of the try or return of the test, a panic at
# its place; the counts, the exit codes (0, 1, 2), --json, and what is refused.
# no stress
cd "$WORK"
mkdir -p game/deep .hidden empty
cat > game/score.mfox <<'MFOX'
def score(s: str) -> int { return s.len * 10; }
def item(n: int) -> int { t := [1, 2]; return t[n]; }
MFOX
cat > game/score_test.mfox <<'MFOX'
import io;
import score;
import testing;
static count: int[] = [0];
def test_ok() -> Null! {
    try testing.equal(score.score("XX"), 20);
    try testing.equal([1, 2], [1, 2]);
}
def test_bad() -> Null! {
    try testing.equal(score.score("XX"), 20);
    try testing.equal(score.score("X"), 20);
}
def test_check() -> Null! {
    try testing.check(1 > 2, "one is not above two");
}
def test_return() -> Null! {
    count[0] += 1;
    return Error("returned by hand");
}
def test_panic() {
    io.print(score.item(5));
}
def test_alone() {
    io.print(f"each test has its own globals: {count[0]}");
}
def helper() -> Null! { try testing.equal("a", "b"); }
def test_helper() -> Null! {
    try helper();
}
def test_file() -> Null! {
    text := try io.read_file("missing.txt");
}
MFOX
cat > game/deep/more_test.mfox <<'MFOX'
def deep(n: int) -> int { return deep(n + 1) + 1; }
def test_overflow() { r := deep(0); }
def test_fine() {}
MFOX
printf 'def test_hidden() {}\n' > .hidden/h_test.mfox
run() { echo "\$ mfox test $*"; "$MFOX" test "$@" 2>&1; echo "[exit code: $?]"; }
run                                        # every file below, sorted, not the hidden folder
run game/deep                              # a folder
run game/deep/more_test.mfox --json        # one file, as JSON Lines
# the file of a test passes: code 0
printf 'import testing;\ndef test_one() -> Null! { try testing.check(true, "never"); }\n' > one_test.mfox
run one_test.mfox
# refused: a main, a test with a parameter, returning an int, generic, a file without test
cat > bad_test.mfox <<'MFOX'
def main() {}
def test_p(x: int) {}
def test_r() -> int { return 1; }
def test_g[T](x: T) {}
MFOX
printf 'def helper() {}\n' > none_test.mfox
run bad_test.mfox
run none_test.mfox --json
# the command line
run empty
run one.mfox
run score.mfox
cp one_test.mfox other.mfox
run other.mfox
run --fast
run one_test.mfox none_test.mfox
run --root no-such-dir one_test.mfox
