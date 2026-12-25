# Out of descriptors (ulimit -n 16): the functions that return an error say the real reason,
# "too many open files" (§13.3, §13.6). net.listen kept 40 times (its wake pipe used to panic with
# "out of memory"); net.connect kept 40 times (the lookup of "localhost" cannot read /etc/hosts and
# said "Name or service not known" or another errno); io.open_read kept 40 times, then
# io.read_file, io.write_file and os.list_dir (the text of the system, "Too many open files").
# Each program handles the error and goes on.
cd "$WORK"
cat > listen.mfox <<'MFOX'
import io;
import net;

def main() {
    kept: net.Listener[] = [];
    for (k := 0; k < 40; k += 1) {
        r := net.listen("localhost", 0);
        if (r is Error) {
            io.print("net.listen: " + r.message);
            break;
        }
        kept.push(r);
    }
    io.print("handled");
}
MFOX
cat > connect.mfox <<'MFOX'
import io;
import net;

def main() {
    server := net.listen("localhost", 0) catch panic;
    kept: net.Conn[] = [];
    for (k := 0; k < 40; k += 1) {
        r := net.connect("localhost", server.port());
        if (r is Error) {
            io.print("net.connect: " + r.message.replace(str(server.port()), "PORT"));
            break;
        }
        kept.push(r);
    }
    io.print("handled");
}
MFOX
cat > files.mfox <<'MFOX'
import io;
import os;

def main() {
    kept: io.Reader[] = [];
    for (k := 0; k < 40; k += 1) {
        r := io.open_read("files.mfox");
        if (r is Error) {
            io.print("io.open_read: " + r.message);
            break;
        }
        kept.push(r);
    }
    t := io.read_file("files.mfox");
    if (t is Error) io.print("io.read_file: " + t.message);
    w := io.write_file("out.txt", "x");
    if (w is Error) io.print("io.write_file: " + w.message);
    d := os.list_dir(".");
    if (d is Error) io.print("os.list_dir: " + d.message);
    io.print("handled");
}
MFOX
for p in listen connect files; do
    "$MFOX" build $p.mfox -o $p 2>&1
    (ulimit -n 16; ./$p 2>&1)
    echo "[exit code: $?]"
done
