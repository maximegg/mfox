# mfox test stopped (§16.5): by SIGTERM or SIGINT, it kills the test running and stops as an
# interrupted program, without a summary; by SIGKILL, the test ends with it. No test process is
# left: the executable of the test file and the process of the test both end.
# no stress
cd "$WORK"
mkdir tmp
export TMPDIR="$WORK/tmp"    # the temporary directory of mfox test, left behind by SIGKILL only
cat > loop_test.mfox <<'MFOX'
static n: int[] = [0];
def test_loop() {
    while (true) n[0] += 1;
}
MFOX
stop() {
    sig=$1
    echo "\$ mfox test loop_test.mfox, then kill -$sig"
    if [ "$sig" = INT ]; then
        env --default-signal=INT "$MFOX" test loop_test.mfox > out.txt 2>&1 &   # not ignored in the background
    else
        "$MFOX" test loop_test.mfox > out.txt 2>&1 &
    fi
    driver=$!
    exe=; test=
    for _ in $(seq 1200); do         # polled up to a minute: the executable (argv[0]: the file), then the process of test_loop
        exe=$(pgrep -P "$driver" -f '^loop_test\.mfox ' | head -1)
        [ -n "$exe" ] && test=$(pgrep -P "$exe" | head -1)
        [ -n "$test" ] && break
        sleep 0.05
    done
    [ -n "$test" ] || echo "no test process"
    kill -"$sig" "$driver"
    wait "$driver" 2>/dev/null
    echo "[exit code: $?]"
    left=
    for _ in $(seq 1200); do         # polled up to a minute: SIGKILL from the end of the parent comes at once, or nearly
        left=$(ps -o pid= -p "$exe,$test" | tr -s ' \n' ' ')
        [ -z "${left// }" ] && break
        sleep 0.05
    done
    if [ -z "${left// }" ]; then echo "no test process left"; else echo "left:$left"; kill -KILL $left; fi
    echo "output: [$(cat out.txt)]"
}
stop TERM
stop INT
stop KILL
rm -rf tmp
