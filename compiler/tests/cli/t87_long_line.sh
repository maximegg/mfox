# A line is at most 1 MiB (1 048 576 bytes, without its '\n') when it is read by lines from a
# connection, a pipe or a device (§13.3, §13.6). Past it, an error "…: line longer than 1 MiB",
# kept: the reads that follow return it too (the rest of the line is never taken as a line). A
# connection: read_line, for (line in c) and the ConnReader of c.split(), and 3 MiB sent without
# '\n' (the server does not wait for the end of the line). Standard input on a pipe: io.read_line()
# and io.stdin(). A device: /dev/zero, which never ends a line. A regular file is not limited.
cd "$WORK"
cat > server.mfox <<'MFOX'
import io;
import net;
import thread;

def say(c: net.Conn, r: str?!) {
    if (r is Error) io.print("  error: " + r.message.replace(c.remote(), "CLIENT"));
    else if (r == null) io.print("  end");
    else io.print("  line of " + str(r.len) + " bytes");
}

// A line of for (line in …), which is never null.
def said(c: net.Conn, r: str!) {
    if (r is Error) say(c, r);
    else say(c, r);
}

def handle(c: net.Conn) -> Null! {
    mode := try c.read_line() ?? "";
    io.print(mode + ":");
    if (mode == "read") {
        for (k := 0; k < 3; k += 1) say(c, c.read_line());
    } else if (mode == "loop") {
        for (line in c) said(c, line);
        say(c, c.read_line());
    } else {
        parts := c.split();
        for (k := 0; k < 3; k += 1) say(c, parts.reader.read_line());
    }
}

def send(port: int, mode: str, lines: str[], tail: str) -> Null! {
    c := try net.connect("127.0.0.1", port);
    c.print(mode);
    for (line in lines) c.print(line);
    c.write(tail);
    c.flush() catch null;
    c.read_line() catch null;      // until the server closes
    c.close() catch null;
}

def clients(server: net.Listener, port: int) -> Null! {
    mib := 1024 * 1024;
    try send(port, "read", ["a" * mib, "b" * (mib + 1), "c"], "");
    try send(port, "loop", ["a" * mib + "\r", "b" * mib + "\r", "c"], "x" * (3 * mib));
    try send(port, "split", ["a", "b" * (2 * mib)], "");
    server.close();
}

def main() {
    server := net.listen("127.0.0.1", 0) catch panic;
    port := server.port();
    t := thread.start(def() { clients(server, port) catch panic; });
    server.serve(handle);
    t.join();
}
MFOX
cat > stdin.mfox <<'MFOX'
import io;
import os;

def say(r: str?!) {
    if (r is Error) io.print("  error: " + r.message);
    else if (r == null) io.print("  end");
    else io.print("  line of " + str(r.len) + " bytes");
}

def said(r: str!) {
    if (r is Error) say(r);
    else say(r);
}

def main() {
    mode := os.args()[1];
    io.print(mode + ":");
    if (mode == "read_line") {
        for (k := 0; k < 3; k += 1) say(io.read_line());
    } else if (mode == "stdin") {
        input := io.stdin();
        for (line in input) said(line);
        say(input.read_line());
    } else if (mode == "device") {
        zero := io.open_read("/dev/zero") catch panic;
        for (line in zero) said(line);
    } else {
        f := io.open_read("big.txt") catch panic;
        for (line in f) said(line);
    }
}
MFOX
"$MFOX" build server.mfox || exit 1
"$MFOX" build stdin.mfox || exit 1
./server
echo "[exit code: $?]"
# 1 MiB of 'a', 1 MiB + 1 of 'b', then "c"
lines() { head -c 1048576 /dev/zero | tr '\0' a; echo; head -c 1048577 /dev/zero | tr '\0' b; echo; echo c; }
lines | ./stdin read_line
echo "[exit code: $?]"
lines | ./stdin stdin
echo "[exit code: $?]"
./stdin device
echo "[exit code: $?]"
{ head -c 3145728 /dev/zero | tr '\0' a; echo; echo c; } > big.txt
./stdin file
echo "[exit code: $?]"
