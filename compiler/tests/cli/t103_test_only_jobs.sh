# mfox test --only <text> and --jobs <n> (§16.5). --only keeps the tests whose name contains one
# of the texts; a file without such a test is not compiled; none: an error, code 2. --jobs runs
# the files in child processes and writes their outputs in the order of the files: the same bytes
# as --jobs 1, on stdout, on stderr, both together, and in JSON, with --timeout. A hidden folder is
# not searched. SIGTERM stops every child and its tests.
# no stress
cd "$WORK"
mkdir -p sub .backup
for name in alpha beta gamma; do
cat > ${name}_test.mfox <<MFOX
import io;
import time;
import testing;

def test_${name}_slow() {
    time.sleep(0.2);
    io.print("${name}: on stdout");
    io.eprint("${name}: on stderr");
}

def test_${name}_level() -> Null! {
    try testing.equal(1 + 1, 2);
}

def test_${name}_fails() -> Null! {
    try testing.equal("${name}", "other");
}
MFOX
done
cat > sub/delta_test.mfox <<'MFOX'
import time;

def test_delta_panic() {
    t := [1, 2];
    x := t[5];
}

def test_delta_loop() {
    while (true) time.sleep(0.05);
}
MFOX
cp alpha_test.mfox .backup/alpha_test.mfox
for j in 1 4 0; do
    "$MFOX" test --timeout 1 --jobs $j > out$j.txt 2> err$j.txt; echo "--jobs $j: [exit code: $?]"
    "$MFOX" test --timeout 1 --jobs $j > both$j.txt 2>&1
    "$MFOX" test --timeout 1 --jobs $j --json > json$j.txt 2> /dev/null
done
for f in out err both json; do
    cmp -s ${f}1.txt ${f}4.txt && cmp -s ${f}1.txt ${f}0.txt && echo "$f: the same with --jobs 1, 4 and 0"
done
cat both1.txt
echo "--- --only"
"$MFOX" test --only level --jobs 4; echo "[exit code: $?]"
"$MFOX" test --only gamma --only delta_panic; echo "[exit code: $?]"
"$MFOX" test --only gamma --json; echo "[exit code: $?]"
"$MFOX" test --only levl; echo "[exit code: $?]"
"$MFOX" test sub --only levl --only nope; echo "[exit code: $?]"
printf 'def test_x() { y := ; }\n' > broken_test.mfox
"$MFOX" test --only level --jobs 3 2>&1; echo "[exit code: $?]"
rm broken_test.mfox
echo "--- wrong values"
"$MFOX" test --only; echo "[exit code: $?]"
"$MFOX" test --only ""; echo "[exit code: $?]"
"$MFOX" test --jobs x; echo "[exit code: $?]"
"$MFOX" test --jobs -2; echo "[exit code: $?]"
echo "--- SIGTERM"
mkdir stop && cd stop
for k in 1 2 3; do
cat > s${k}_test.mfox <<MFOX
import io;
import os;
import time;

// its pid, from /proc/self: "/proc/1234"
def test_wait() {
    me := os.real_path("/proc/self") catch "/proc/0";
    io.write_file("started$k", me[6..]) catch null;
    time.sleep(300.0);
}
MFOX
done
"$MFOX" test --jobs 3 > /dev/null 2>&1 &
p=$!
for _ in $(seq 600); do [ -e started1 ] && [ -e started2 ] && [ -e started3 ] && break; sleep 0.1; done
kill -TERM $p
wait $p
echo "[exit code: $?]"
# polled up to a minute: a killed process is gone once its parent has collected it
left=0
for k in 1 2 3; do
    p=$(cat started$k)
    for _ in $(seq 600); do [ -z "$(ps -o stat= -p "$p" 2>/dev/null | tr -d ' ')" ] && break; sleep 0.1; done
    [ -n "$(ps -o stat= -p "$p" 2>/dev/null | tr -d ' ')" ] && left=$((left + 1))
done
echo "test processes left: $left of 3"
