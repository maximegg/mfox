# net (§13.6): when accept lacks open files, the server waits and tries again; it says so
# on stderr once for each episode, not at each try, then serves again. The server runs with few
# file descriptors (ulimit -n), the clients in another process; two episodes give two lines.
# No fixed delay: the clients wait for the server's line on stderr (the episode has begun), then
# free the connections; the next connection waits in the queue of the system until it is accepted.
# no stress
cd "$WORK"
cat > server.mfox <<'MFOX'
import io;
import net;

def main() {
    server := net.listen("127.0.0.1", 0) catch panic;
    io.write_file("port.txt", str(server.port())) catch panic;
    server.serve(def(c: net.Conn) {
        for (raw in c) {
            line := raw catch "";
            if (line == "ping") c.print("pong");
            if (line == "stop") server.close();
        }
    });
    io.print("serve returned");
}
MFOX
cat > clients.mfox <<'MFOX'
import io;
import net;
import os;
import time;

// Waits until the server has written `n` lines on stderr: polled, up to a minute (a broken
// server must not hang the test).
def lines_written(err: str, n: int) -> Null! {
    for (i := 0; i < 6000; i += 1) {
        if ((try io.read_file(err)).lines().len >= n) return;
        time.sleep(0.01);
    }
    return Error("the server never wrote line " + str(n) + " on stderr");
}

// More connections than the server has files for: it waits for files, and says so once.
def episode(port: int, err: str, n: int) -> Null! {
    held: net.Conn[] = [];
    for (i := 0; i < 12; i += 1) {
        c := try net.connect("127.0.0.1", port);
        c.print("hi");
        try c.flush();
        held.push(c);
    }
    try lines_written(err, n);
    for (c in held) try c.close();
    last := try net.connect("127.0.0.1", port);
    last.print("ping");
    io.print("after the episode: " + (try last.read_line() ?? "?"));
    try last.close();
}

def main() -> Null! {
    port := try os.args()[1].to_int();
    err := os.args()[2];
    try episode(port, err, 1);
    try episode(port, err, 2);
    stop := try net.connect("127.0.0.1", port);
    stop.print("stop");
    try stop.close();
}
MFOX
"$MFOX" build server.mfox && "$MFOX" build clients.mfox || exit 1
(ulimit -n 14; exec ./server) > out.txt 2> err.txt &
for i in $(seq 600); do [ -s port.txt ] && break; sleep 0.1; done    # an event, polled up to a minute
./clients "$(cat port.txt)" err.txt
echo "clients: $?"
wait $!
echo "server: $?"
echo "--- stdout"
cat out.txt
echo "--- stderr"
cat err.txt
