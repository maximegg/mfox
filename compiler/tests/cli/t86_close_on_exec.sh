# The descriptors of the runtime are close-on-exec from their creation (§13.1, §13.3, §13.6): a
# program started by os.run inherits only 0, 1 and 2. Open at the time of os.run: a file of
# io.open_read, a Listener (its sockets and its internal pipe), a connection of net.connect, and the
# connection accepted by serve, in whose handler os.run lists /proc/self/fd with ls -l. The line of
# the directory that ls reads (/proc/N/fd) is left out; each other descriptor is shown with what it
# is (a file, a socket, a pipe). Before 1.1.1, the file was descriptor 3 in the child, and so on.
cd "$WORK"
cat > fds.mfox <<'MFOX'
import io;
import net;
import os;
import thread;

def client(server: net.Listener, port: int) -> Null! {
    c := try net.connect("127.0.0.1", port);
    c.print("go");
    io.print("client: " + (try c.read_line() ?? "end"));
    try c.close();
    server.close();
}

def main() {
    f := io.open_read("fds.mfox") catch panic;
    server := net.listen("127.0.0.1", 0) catch panic;
    port := server.port();
    t := thread.start(def() { client(server, port) catch panic; });
    server.serve(def(c: net.Conn) -> Null! {
        try c.read_line();
        code := try os.run(["ls", "-l", "/proc/self/fd"]);
        c.print("ls ended with " + str(code));
    });
    t.join();
    io.print("first line of the file: " + ((f.read_line() catch panic) ?? "end"));
}
MFOX
"$MFOX" build fds.mfox || exit 1
./fds | awk '
    / -> / {
        target = $NF; fd = $(NF - 2);
        if (target ~ /^\/proc\/[0-9]+\/fd$/) next;
        if (fd <= 2) { print "inherited: " fd; next; }
        kind = target; sub(/:.*/, "", kind);
        if (kind !~ /^(socket|pipe)$/) kind = "file";
        print "leaked: " fd " (" kind ")";
        next;
    }
    !/^total / { print }'
echo "[exit code: ${PIPESTATUS[0]}]"
