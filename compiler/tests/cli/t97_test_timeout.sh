# mfox test --timeout (§16.5): a test that runs longer than the limit is killed and fails; the
# programs it started (os.run, and what they start in the background) are killed with it, as one
# process group, also when mfox test is stopped. 0 means no limit; a wrong value is refused.
# no stress
cd "$WORK"
cat > slow_test.mfox <<'MFOX'
import os;
import testing;

def test_quick() -> Null! {
    try testing.equal(2 + 2, 4);
}

def test_loop() {
    n := 0;
    while (true) n += 1;
}

// a program started by the test, which starts another one in the background, then waits
def test_spawn() -> Null! {
    try os.run(["sh", "-c", "echo $$ > child.pid; sleep 300 & echo $! > grandchild.pid; wait"]);
}
MFOX
# polled up to a minute: a killed program is gone once its new parent has collected it
gone() {
    for f in child.pid grandchild.pid; do
        p=$(cat "$f" 2>/dev/null)
        [ -n "$p" ] || { echo "$f: no pid"; continue; }
        for _ in $(seq 1200); do
            [ "$(ps -o stat= -p "$p" 2>/dev/null | tr -d ' ')" = "" ] && break
            case "$(ps -o stat= -p "$p" | tr -d ' ')" in Z*) break ;; esac
            sleep 0.05
        done
        case "$(ps -o stat= -p "$p" 2>/dev/null | tr -d ' ')" in
            ""|Z*) echo "$f: gone" ;;
            *) echo "$f: still running"; kill -KILL "$p" ;;
        esac
    done
    rm -f child.pid grandchild.pid
}
echo '$ mfox test slow_test.mfox --timeout 2'
"$MFOX" test slow_test.mfox --timeout 2
echo "[exit code: $?]"
gone
echo '$ mfox test slow_test.mfox --timeout 2 --json'
"$MFOX" test slow_test.mfox --timeout 2 --json
echo "[exit code: $?]"
gone
cat > spawn_test.mfox <<'MFOX'
import os;

def test_spawn() -> Null! {
    try os.run(["sh", "-c", "echo $$ > child.pid; sleep 300 & echo $! > grandchild.pid; wait"]);
}
MFOX
echo '$ mfox test spawn_test.mfox --timeout 60, then kill -TERM'
"$MFOX" test spawn_test.mfox --timeout 60 > out.txt 2>&1 &
driver=$!
for _ in $(seq 1200); do [ -s grandchild.pid ] && break; sleep 0.05; done
kill -TERM "$driver"
wait "$driver"
echo "[exit code: $?]"
gone
echo "output: [$(cat out.txt)]"
cat > quick_test.mfox <<'MFOX'
def test_a() {}
def test_b() {}
MFOX
for t in 0 10 1.5; do
    echo "\$ mfox test quick_test.mfox --timeout $t"
    "$MFOX" test quick_test.mfox --timeout "$t"
    echo "[exit code: $?]"
done
for t in -1 abc nan inf; do
    echo "\$ mfox test quick_test.mfox --timeout $t"
    "$MFOX" test quick_test.mfox --timeout "$t"
    echo "[exit code: $?]"
done
echo '$ mfox test quick_test.mfox --timeout'
"$MFOX" test quick_test.mfox --timeout
echo "[exit code: $?]"
