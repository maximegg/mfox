# c.split() (§13.6): a reader that stays in the connection's thread, and a writer, Sendable, that
# another thread uses. A server pushes lines to a client that writes nothing, through the writer
# received on a channel; w.close() ends the writing side only (the client reads the end, then
# still writes to the reader). Once serve has closed the connection, a write of the writer fails:
# flush returns the error, and an error never read is written on stderr. A writer of net.connect
# whose error was never read panics when it is freed; the uses that panic; the refusals. The
# addresses (ports chosen by the system) are replaced by ADDR.
# no stress
cd "$WORK"
normalize() {
    sed -E 's/(\[::1\]|127\.0\.0\.1):[0-9]+/ADDR/g; s/connection reset by the peer/the peer closed the connection/'
}
cat > push.mfox <<'MFOX'
import io;
import net;
import thread;

// The client writes nothing until the server has ended its side.
def client(server: net.Listener) -> Null! {
    c := try net.connect("localhost", server.port());
    reader, writer := c.split();
    for (raw in reader) io.print("client got: " + (try raw));
    io.print("client: the server ended its side");
    writer.print("bye");
    try writer.close();
    try c.close();
    server.close();
}

def main() {
    server := net.listen("localhost", 0) catch panic;
    writers := thread.Channel[net.ConnWriter](1);
    pusher := thread.start(def() -> Null! {
        if (w := writers.receive()) {
            for (n in [1, 2, 3]) {
                w.print("pushed " + str(n));
                try w.flush();
            }
            try w.close();
        }
    });
    t := thread.start(def() -> Null! { try client(server); });
    server.serve(def(c: net.Conn) -> Null! {
        reader, writer := c.split();
        writers.send(writer);
        for (raw in reader) io.print("server read: " + (try raw));
        io.print("server: the client left");
    });
    pusher.join() catch panic;
    t.join() catch panic;
}
MFOX
"$MFOX" run push.mfox > out.txt 2> err.txt
echo "exit code: $?"
normalize < out.txt
normalize < err.txt
cat > late.mfox <<'MFOX'
import io;
import net;
import thread;

def main() {
    server := net.listen("localhost", 0) catch panic;
    writers := thread.Channel[net.ConnWriter](2);
    go := thread.Channel[bool](0);
    late := thread.start(def() {
        first := writers.receive();
        second := writers.receive();
        go.receive();
        if (first != null && second != null) {
            first.print("too late");
            r := first.flush();
            if (r is Error) io.print("flush: " + r.message);
            second.print("too late, never read");
        }
    });
    t := thread.start(def() -> Null! {
        for (k in [1, 2]) {
            c := try net.connect("localhost", server.port());
            io.print("client: " + (try c.read_line() ?? "closed by the server"));
            try c.close();
        }
        go.send(true);
        server.close();
    });
    server.serve(def(c: net.Conn) {
        _, writer := c.split();
        writers.send(writer);
    });
    late.join();
    t.join() catch panic;
    io.print("serve returned");
}
MFOX
"$MFOX" run late.mfox > out.txt 2> err.txt
echo "exit code: $?"
normalize < out.txt
normalize < err.txt
cat > unread.mfox <<'MFOX'
import io;
import net;

def main() {
    server := net.listen("localhost", 0) catch panic;
    c := net.connect("localhost", server.port()) catch panic;
    _, w := c.split();
    server.close();                 // the connection waiting to be accepted is reset
    for (i := 0; i < 50; i += 1) w.write("x" * 70000);
    io.print("written, never read");
}
MFOX
"$MFOX" run unread.mfox > out.txt 2> err.txt
echo "exit code: $?"
normalize < out.txt
normalize < err.txt
for use in 'c.print("x");' 'c.read_line() catch null;' 'for (x in c) { if (x is Error) break; }' 'c.split();' 'w.close() catch panic; w.print("x");'; do
    cat > misuse.mfox <<MFOX
import net;

def main() {
    server := net.listen("localhost", 0) catch panic;
    c := net.connect("localhost", server.port()) catch panic;
    r, w := c.split();
    $use
}
MFOX
    "$MFOX" run misuse.mfox > out.txt 2> err.txt
    echo "exit code: $?"
    normalize < err.txt
done
cat > refused.mfox <<'MFOX'
import net;
import thread;

def main() {
    server := net.listen("localhost", 0) catch panic;
    c := net.connect("localhost", server.port()) catch panic;
    r, w := c.split();
    t := thread.start(def() { r.read_line() catch null; });
    u := thread.start(def() { w.print("from another thread"); });
    x := net.ConnWriter(null);
}
MFOX
"$MFOX" check refused.mfox 2>&1
echo "exit code: $?"
