# net (§13.6): what a server writes on stderr, and goes on serving the others. A client that
# says nothing reaches the delay; a client that cuts the connection while the server writes to it;
# a line that is not valid UTF-8, whose error 'try' returns; a function that returns an error of
# its own. Then a loop of a client gives the delay once and ends; a Conn of net.connect whose
# write error was never read panics when it is freed, at the place of the connect. The addresses (ports chosen by the
# system) are replaced by ADDR; a cut connection may fail with EPIPE or ECONNRESET.
# No fixed delay orders anything: each client waits for an event (a line read, the end of the
# connection), and the short delay is set only for the client that says "mute" and then nothing,
# so a busy machine cannot make another client time out. The lines of stderr come from different
# connection threads: they are sorted (their order is not what this test checks).
# no stress
cd "$WORK"
normalize() {
    sed -E 's/(\[::1\]|127\.0\.0\.1):[0-9]+/ADDR/g; s/connection reset by the peer/the peer closed the connection/'
}
cat > served.mfox <<'MFOX'
import io;
import net;
import thread;

def clients(server: net.Listener, port: int) -> Null! {
    // a client that says nothing after "mute": the server times out, writes a line on stderr,
    // and goes on; read_line returns once the server has closed it
    mute := try net.connect("localhost", port);
    mute.print("mute");
    try mute.flush();
    other := try net.connect("localhost", port);
    other.print("hello");
    io.print("while the mute one waits: " + (try other.read_line() ?? "?"));
    try other.close();
    io.print("mute: " + (try mute.read_line() ?? "closed by the server"));
    try mute.close();

    // a client that cuts the connection while the server writes to it; serve waits for its
    // connection before it returns
    flood := try net.connect("localhost", port);
    flood.print("flood");
    try flood.close();

    // a line that is not valid UTF-8: 'try' returns its error, which serve writes on stderr
    garbled := try net.connect("localhost", port);
    garbled.write_bytes([byte(0x6F), byte(0xFF), byte(0x0A)]);
    io.print("garbled: " + (try garbled.read_line() ?? "closed by the server"));
    try garbled.close();

    // the function returns an error of its own
    bad := try net.connect("localhost", port);
    bad.print("bad");
    io.print("bad: " + (try bad.read_line() ?? "closed by the server"));
    try bad.close();

    last := try net.connect("localhost", port);
    last.print("still serving?");
    io.print("last: " + (try last.read_line() ?? "?"));
    try last.close();
    server.close();
}

def main() {
    server := net.listen("localhost", 0) catch panic;
    port := server.port();
    t := thread.start(def() -> Null! { try clients(server, port); });
    server.serve(def(c: net.Conn) -> Null! {
        c.set_timeout(60.0);             // never reached: a broken test does not hang forever
        for (raw in c) {
            line := try raw;
            if (line == "mute") {
                c.set_timeout(0.2);
                continue;
            }
            if (line == "flood") {
                chunk := "0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef";
                for (i := 0; i < 100000; i += 1) {
                    c.print(chunk);
                    try c.flush();
                }
            }
            if (line == "bad") c.print(str(try "x".to_int()));
            c.print("echo " + line);
        }
    });
    io.print("serve returned");
    t.join() catch panic;
}
MFOX
"$MFOX" run served.mfox > out.txt 2> err.txt
echo "exit code: $?"
echo "--- stdout"
normalize < out.txt
echo "--- stderr"
normalize < err.txt | LC_ALL=C sort
cat > unread.mfox <<'MFOX'
import io;
import net;

def main() {
    server := net.listen("localhost", 0) catch panic;
    c := net.connect("localhost", server.port()) catch panic;
    c.set_timeout(0.2);
    for (line in c) {
        if (line is Error) io.print("the loop gives the error once: " + line.message);
        else io.print(line);
    }
    io.print("the loop stopped at the delay");
    w := net.connect("localhost", server.port()) catch panic;
    server.close();                 // the connection waiting to be accepted is reset
    for (i := 0; i < 50; i += 1) w.write("x" * 70000);
    io.print("written, never read");
}
MFOX
"$MFOX" run unread.mfox > out.txt 2> err.txt
echo "exit code: $?"
normalize < out.txt
normalize < err.txt
cat > closed.mfox <<'MFOX'
import net;

def main() {
    server := net.listen("localhost", 0) catch panic;
    c := net.connect("localhost", server.port()) catch panic;
    c.close() catch panic;
    c.print("too late");
}
MFOX
"$MFOX" run closed.mfox > out.txt 2> err.txt
echo "exit code: $?"
normalize < err.txt
