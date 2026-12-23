# The text read by io is checked (§4.2, §13.3): a file that is not valid UTF-8 gives a
# FileError (InvalidUtf8) with its line, never a panic; a line read alone is an error for that line
# only, and the reading goes on. Bytes are written and read as they are with write_bytes and
# read_bytes.
cd "$WORK"
cat > t.mfox <<'MFOX'
import io;

def show(what: str, e: Error) {
    if (e is io.FileError) io.print(f"{what}: {e.message} (line {e.line ?? 0}, {e.kind}, {e.path})");
    else io.print(f"{what}: {e.message}");
}

// The bytes of an ASCII text, with `bad` put in place of each '#'.
def bytes_of(text: str, bad: byte) -> byte[] {
    out: byte[] = [];
    for (b in text.bytes()) out.push(if (char(b) == '#') bad else b);
    return out;
}

def main() -> Null! {
    try io.write_bytes("bad.txt", bytes_of("one\nt#wo\nthree\nfour\n#\n", 0xC3));
    w := try io.open_write("crlf.txt");
    w.write("a\r\n");
    w.write_bytes(bytes_of("b#\r\n", 0xE9));
    try w.close();
    try io.write_bytes("seven.bin", "abcdefg".bytes());

    whole := io.read_file("bad.txt");
    if (whole is Error) show("read_file", whole);
    crlf := io.read_file("crlf.txt");
    if (crlf is Error) show("read_file crlf", crlf);
    missing := io.read_file("missing.txt");
    if (missing is io.FileError) io.print(f"missing: line {missing.line ?? 0}, {missing.kind}");

    // line by line: the bad line is an error, the next read goes on
    r := try io.open_read("bad.txt");
    for (k := 0; k < 3; k += 1) {
        line := r.read_line();
        if (line is Error) show("read_line", line);
        else io.print("line: " + (line ?? "end"));
    }
    rest := r.read_all();
    if (rest is Error) show("read_all", rest);

    // for (line in r): each line is a str!; a bad line is an error, and the loop goes on
    each := try io.open_read("bad.txt");
    for (line in each) {
        if (line is Error) {
            io.print("skipped: " + line.message);
            continue;
        }
        io.print("for: " + line);
    }
    count := 0;
    for (line in try io.open_read("crlf.txt")) {
        l := line catch "?";
        count += 1;
        io.print(f"{count}: {l}");
    }

    // a small file: read at once, then its lines (no try on each line)
    text := try io.read_file("seven.bin");
    for (l in text.lines()) io.print("small: " + l);

    // bytes, as they are
    io.print(str(try io.read_bytes("bad.txt")));
    b := try io.open_read("seven.bin");
    while (part := try b.read_bytes(3)) io.print(str(part));
    io.print(str((try b.read_bytes(3)) == null));

    // the check of a read follows the rules of str.from_bytes: no overlong form, no surrogate,
    // nothing past U+10FFFF, no sequence cut at the end
    cases: byte[][] = [[0xC0, 0x80], [0xC1, 0xBF], [0xC2, 0x80], [0xE0, 0x9F, 0x80], [0xE0, 0xA0, 0x80], [0xED, 0x9F, 0xBF],
                       [0xED, 0xA0, 0x80], [0xEF, 0xBF, 0xBF], [0xF0, 0x8F, 0xBF, 0xBF], [0xF0, 0x90, 0x80, 0x80],
                       [0xF4, 0x8F, 0xBF, 0xBF], [0xF4, 0x90, 0x80, 0x80], [0xF5, 0x80, 0x80, 0x80], [0xE2, 0x82], [0x80]];
    agree := 0;
    for (c in cases) {
        try io.write_bytes("case.bin", c);
        if ((io.read_file("case.bin") is Error) == (str.from_bytes(c) is Error)) agree += 1;
        else io.print("disagree: " + str(c));
    }
    io.print(f"{agree} of {cases.len} agree with str.from_bytes");

    // standard input: io.read_line() and io.stdin() count the same lines
    in := io.stdin();
    for (k := 0; k < 3; k += 1) {
        a := io.read_line();
        if (a is Error) show("io.read_line", a);
        else io.print("io.read_line: " + (a ?? "end"));
        s := in.read_line();
        if (s is Error) show("stdin", s);
        else io.print("stdin: " + (s ?? "end"));
    }
    return null;
}
MFOX
printf 'a\n\xe9\nb\n\xe9t\xe9' | "$MFOX" run t.mfox
