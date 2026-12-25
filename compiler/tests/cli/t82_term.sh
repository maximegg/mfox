# term (§13.8), in a pseudo-terminal (python3's pty, 80x24): a menu driven by the arrows and
# Enter; every key of term.Key and their sequences; then the terminal put back as it was (the
# settings of tcgetattr compared before and after) after a panic of another thread during
# read_key, Ctrl+C, kill -TERM, and Ctrl+Z then SIGCONT. Outside a terminal: is_terminal, size,
# colored, read_key, and the panics of clear and move_to.
# Then each function with its input redirected (< file) and with its output redirected (| cat).
# The driver is a session leader, as a shell: the command (bash -c, with pipefail) runs in a
# process group of its own, in the foreground of the terminal, so that Ctrl+Z stops it.
# No fixed delay: the driver sends a key only once the program has written its prompt and the
# terminal is in raw mode (read_key waits); each wait is polled, up to a minute.
command -v python3 >/dev/null || { echo "skipped: no python3"; exit 0; }
cd "$WORK"
cat > drive.py <<'PY'
import codecs, fcntl, os, pty, select, signal, struct, subprocess, sys, termios, time

if os.getpgrp() == os.getpid():        # a group leader cannot start a session: a child does it
    child = os.fork()
    if child:
        _, status = os.waitpid(child, 0)
        sys.exit(os.waitstatus_to_exitcode(status))
os.setsid()
master, slave = pty.openpty()
fcntl.ioctl(slave, termios.TIOCSCTTY, 0)
fcntl.ioctl(slave, termios.TIOCSWINSZ, struct.pack("HHHH", 24, 80, 0, 0))
before = termios.tcgetattr(slave)
signal.signal(signal.SIGTTOU, signal.SIG_IGN)
# The child takes the foreground itself, before exec: set by the driver afterwards, it could come
# after the program has begun to read, which SIGTTIN would have stopped for good.
def child():
    os.setpgid(0, 0)
    os.tcsetpgrp(0, os.getpid())                     # SIGTTOU is ignored here (inherited)
    for sig in (signal.SIGTTOU, signal.SIGINT, signal.SIGQUIT):   # INT, QUIT: ignored in a background job of tests/run.sh
        signal.signal(sig, signal.SIG_DFL)
p = subprocess.Popen(["bash", "-c", "set -o pipefail; " + sys.argv[1]], stdin=slave, stdout=slave, stderr=slave,
                     preexec_fn=child)
out = b""

def drain(t=0.01):
    global out
    r, _, _ = select.select([master], [], [], t)
    if r:
        try: out += os.read(master, 65536)
        except OSError: pass

def raw():
    return not (termios.tcgetattr(slave)[3] & termios.ICANON)

def until(what, cond):
    end = time.time() + 60
    while not cond():
        drain()
        if time.time() > end:
            procs = subprocess.run(["ps", "-o", "pid,pgid,tpgid,stat,wchan:20,args", "-s", str(os.getsid(0))],
                                   capture_output=True, text=True).stdout
            sys.exit("timed out waiting for " + what + "; output so far: "
                     + out.decode("utf-8", "replace").replace("\x1b", "\\e").replace("\r", "") + "\n" + procs)

def state():
    with open(f"/proc/{p.pid}/stat") as f: return f.read().rsplit(")", 1)[1].split()[0]

prompt = sys.argv[2].encode()
n = 0
for a in sys.argv[3:]:
    if a.startswith("keys:"):           # the next read: its prompt written, then the raw mode
        n += 1
        until("read " + str(n), lambda: out.count(prompt) >= n and raw())
        os.write(master, codecs.decode(a[5:], "unicode_escape").encode("latin-1"))
    elif a.startswith("now:"):          # to the read already waiting (after raw or again)
        os.write(master, codecs.decode(a[4:], "unicode_escape").encode("latin-1"))
    elif a == "raw":
        n += 1
        until("read " + str(n), lambda: out.count(prompt) >= n and raw())
        print("raw during read_key:", raw())
    elif a.startswith("signal:"):
        os.killpg(p.pid, getattr(signal, "SIG" + a[7:]))
    elif a == "go":
        open("go", "w").close()
    elif a == "stopped":
        until("the stop", lambda: state() == "T")
        print("stopped; terminal put back:", termios.tcgetattr(slave) == before)
    elif a == "again":                  # the same read, raw again after SIGCONT
        until("the raw mode again", raw)
        print("raw again after SIGCONT:", raw())
end = time.time() + 60
while p.poll() is None and time.time() < end: drain(0.05)
for _ in range(5): drain(0.05)
code = p.returncode
if code is None:
    print(subprocess.run(["ps", "-o", "pid,pgid,tpgid,stat,wchan:20,args", "-s", str(os.getsid(0))],
                         capture_output=True, text=True).stdout)
if code is not None and code < 0: code = 128 - code       # killed by a signal (bash ran it with exec)
print("exit:", code if code is None or code < 128 else signal.Signals(code - 128).name)
print(out.decode("utf-8", "replace").replace("\x1b", "\\e").replace("\r", ""), end="")
print("terminal as before:", termios.tcgetattr(slave) == before)
PY
cat > menu.mfox <<'MFOX'
import io;
import term;

// Up and Down move the selection, Enter chooses, Escape or q leaves.
def show(items: str[], at: int) {
    term.clear();
    io.print("Choose (arrows, Enter; q to quit)");
    for (i, item in items) {
        if (i == at) io.print(term.colored("> " + item, term.Color.Green));
        else io.print("  " + item);
    }
}

def main() -> Null! {
    items := ["coffee", "tea", "water"];
    at := 0;
    while (true) {
        show(items, at);
        k := try term.read_key();
        match (k.key) {
            term.Key.Up => at = (at + items.len - 1) % items.len;
            term.Key.Down => at = (at + 1) % items.len;
            term.Key.Enter => {
                io.print("you chose " + items[at]);
                return;
            }
            term.Key.Escape => return;
            else => {
                if (k.character == 'q') return;
            }
        }
    }
}
MFOX
cat > keys.mfox <<'MFOX'
import io;
import term;

def main() -> Null! {
    s := term.size();
    io.print(f"terminal: {term.is_terminal()}, {s.columns}x{s.rows}");
    term.move_to(4, 2);
    io.write("moved");
    term.move_to(0, 3);
    for (i := 0; i < 26; i += 1) {
        io.write("key? ");
        k := try term.read_key();
        if (c := k.character) io.print(f"{k.key} '{c}'");
        else io.print(f"{k.key}");
    }
}
MFOX
cat > wait.mfox <<'MFOX'
import io;
import os;
import term;
import thread;
import time;

// Waits for a key; with "panic", another thread panics once the file "go" exists.
def main() -> Null! {
    panics := os.args().len > 1 && os.args()[1] == "panic";
    t := thread.start(def() {
        if (panics) {
            while (!os.exists("go")) time.sleep(0.01);
            panic("a panic in another thread, during read_key");
        }
    });
    io.print("waiting");
    k := try term.read_key();
    io.print(f"key: {k.key}");
}
MFOX
for f in menu keys wait; do "$MFOX" build $f.mfox || exit 1; done
echo '$ menu: Down, Down, Up, Enter'
python3 -I drive.py ./menu Choose 'keys:\x1b[B' 'keys:\x1bOB' 'keys:\x1b[A' 'keys:\r'
echo '$ menu: q'
python3 -I drive.py ./menu Choose 'keys:q'
echo '$ keys'
python3 -I drive.py ./keys 'key?' 'keys:a' 'keys:\xc3\xa9' 'keys:\xf0\x9f\x8d\x95' 'keys:\x1b[A' 'keys:\x1bOB' 'keys:\x1b[C' 'keys:\x1b[D' \
    'keys:\r' 'keys:\n' 'keys:\x1b' 'keys:\x7f' 'keys:\x08' 'keys:\t' 'keys:\x1b[3~' 'keys:\x1b[H' 'keys:\x1b[1~' 'keys:\x1b[F' \
    'keys:\x1b[4~' 'keys:\x1b[5~' 'keys:\x1b[6~' 'keys:\x1bOP' 'keys:\x01' 'keys:\x1b[1;5A' 'keys:\x1bx' 'keys:\x1b[2~' 'keys:\xff'
echo '$ a panic of another thread during read_key'
python3 -I drive.py './wait panic' waiting raw go
echo '$ Ctrl+C during read_key'
python3 -I drive.py ./wait waiting raw 'now:\x03'
echo '$ kill -TERM during read_key'
python3 -I drive.py ./wait waiting raw signal:TERM
echo '$ Ctrl+Z, SIGCONT, then a key'
python3 -I drive.py ./wait waiting raw 'now:\x1a' stopped signal:CONT again 'now:x'
cat > each.mfox <<'MFOX'
import io;
import os;
import term;

// One function of term, named by the argument.
def main() -> Null! {
    match (os.args()[1]) {
        "is_terminal" => io.print(f"is_terminal: {term.is_terminal()}");
        "size" => {
            s := term.size();
            io.print(f"size: {s.columns}x{s.rows}");
        }
        "clear" => {
            term.clear();
            io.print("cleared");
        }
        "move_to" => {
            term.move_to(2, 1);
            io.print("moved");
        }
        "colored" => io.print("colored: " + term.colored("text", term.Color.Blue));
        "read_key" => {
            io.write("key? ");
            k := try term.read_key();
            io.print(f"read_key: {k.key}");
        }
        else => io.print("?");
    }
}
MFOX
"$MFOX" build each.mfox || exit 1
echo x > input.txt
for f in is_terminal size clear move_to colored read_key; do
    echo "\$ each $f < input.txt"
    python3 -I drive.py "./each $f < input.txt" 'key?'
    echo "\$ each $f | cat"
    if [ $f = read_key ]; then python3 -I drive.py "./each $f | cat" 'key?' 'keys:\x1b[B'
    else python3 -I drive.py "./each $f | cat" 'key?'; fi
done
echo '$ mfox test in a terminal: is_terminal() is false in a test'
cat > tty_test.mfox <<'MFOX'
import io;
import term;

def test_terminal() { io.print(f"is_terminal: {term.is_terminal()}"); }
MFOX
python3 -I drive.py "$MFOX test tty_test.mfox" 'key?'
echo '$ outside a terminal'
cat > plain.mfox <<'MFOX'
import io;
import term;

def main() {
    io.print(f"is_terminal: {term.is_terminal()}");
    io.print("colored: [" + term.colored("text", term.Color.Red) + "]");
    k := term.read_key();
    if (k is Error) io.print(k.message);
    term.clear();
}
MFOX
"$MFOX" run plain.mfox < /dev/null > out.txt 2>&1
echo "exit code: $?"
sed 's/\x1b/\\e/g' out.txt
cat > moved.mfox <<'MFOX'
import term;

def main() { term.move_to(-1, 0); }
MFOX
"$MFOX" run moved.mfox 2>&1
echo "exit code: $?"
