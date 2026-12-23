# net (§13.6): when accept lacks open files, the server waits and tries again; it says so
# on stderr once for each episode, not at each try, then serves again. The server runs with few
# file descriptors (ulimit -n), the clients in another process; two episodes give two lines.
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

// More connections than the server has files for: it retries about twelve times meanwhile.
def episode(port: int) -> Null! {
    held: net.Conn[] = [];
    for (i := 0; i < 12; i += 1) {
        c := try net.connect("127.0.0.1", port);
        c.print("hi");
        try c.flush();
        held.push(c);
    }
    time.sleep(0.6);
    for (c in held) try c.close();
    time.sleep(0.3);
    last := try net.connect("127.0.0.1", port);
    last.print("ping");
    io.print("after the episode: " + (try last.read_line() ?? "?"));
    try last.close();
}

def main() -> Null! {
    port := try os.args()[1].to_int();
    try episode(port);
    try episode(port);
    stop := try net.connect("127.0.0.1", port);
    stop.print("stop");
    try stop.close();
}
MFOX
"$MFOX" build server.mfox && "$MFOX" build clients.mfox || exit 1
(ulimit -n 14; exec ./server) > out.txt 2> err.txt &
for i in $(seq 100); do [ -s port.txt ] && break; sleep 0.1; done
./clients "$(cat port.txt)"
echo "clients: $?"
wait $!
echo "server: $?"
echo "--- stdout"
cat out.txt
echo "--- stderr"
cat err.txt
