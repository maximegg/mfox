# net.listen(host, 0) (§13.6): when the port the system chose for the first address of host is
# taken on a next one (localhost: ::1, then 127.0.0.1), everything is closed and another port is
# tried, at most 10 times. The conflict is made deterministic by MFOX_TEST_LISTEN_TAKEN=N, for
# the tests only: the last address answers "address already in use" in the first N tries of each
# listen on port 0. A new try succeeds and the server answers; 10 conflicts give the error, which
# says so; no descriptor leaks between the tries (a low limit of open files, many listens, each
# keeping 5 real tries: a real collision may still happen on a busy machine); a
# precise port is tried once, as before (the first listen of precise.mfox, on port 0, goes
# through one conflict).
cd "$WORK"
cat > retry.mfox <<'MFOX'
import io;
import net;
import os;
import thread;

def client(port: int) -> Null! {
    c := try net.connect("localhost", port);
    c.print("ping");
    try c.flush();
    io.print("client got: " + ((try c.read_line()) ?? "nothing"));
    try c.close();
}

def main() -> Null! {
    rounds := (try os.args()[1].to_int());
    // many listens, each after its failed tries: a leaked descriptor would exhaust the limit
    for (k := 0; k < rounds; k += 1) {
        l := try net.listen("localhost", 0);
        l.close();
    }
    server := try net.listen("localhost", 0);
    io.print(f"listening: {server.port() > 0}");
    t := thread.start(def() -> Null! {
        try client(server.port());
        server.close();
    });
    server.serve(def(c: net.Conn) -> Null! {
        line := (try c.read_line()) ?? "";
        c.print("pong to " + line);
        try c.flush();
    });
    try t.join();
}
MFOX
cat > fail.mfox <<'MFOX'
import io;
import net;

// 30 listens, each failing its 10 tries: the last message would say "too many open files" if
// the failed tries left a descriptor open.
def main() {
    for (k := 0; k < 30; k += 1) {
        r := net.listen("localhost", 0);
        if (r is Error && k == 29) io.print(r.message);
    }
}
MFOX
cat > precise.mfox <<'MFOX'
import io;
import net;

def main() {
    first := net.listen("localhost", 0) catch panic;
    r := net.listen("localhost", first.port());
    if (r is Error) io.print(r.message.replace(str(first.port()), "PORT"));
    first.close();
}
MFOX
"$MFOX" build retry.mfox -o retry 2>&1 && "$MFOX" build fail.mfox -o fail 2>&1 && "$MFOX" build precise.mfox -o precise 2>&1
echo "--- 3 conflicts, then a new port"
MFOX_TEST_LISTEN_TAKEN=3 ./retry 0 2>&1
echo "[exit code: $?]"
echo "--- 5 conflicts for each of 100 listens, at most 32 open files"
(ulimit -n 32; MFOX_TEST_LISTEN_TAKEN=5 ./retry 100 2>&1)
echo "[exit code: $?]"
echo "--- 10 conflicts: the error, 30 times, at most 32 open files"
(ulimit -n 32; MFOX_TEST_LISTEN_TAKEN=10 ./fail 2>&1)
echo "[exit code: $?]"
echo "--- a precise port that is taken: an error at once, without a new try"
MFOX_TEST_LISTEN_TAKEN=1 ./precise 2>&1
echo "[exit code: $?]"
