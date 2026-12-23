# A str may hold NUL bytes (A.2): io writes them, reads them back from a file and from standard input.
cd "$WORK"
cat > nul.mfox <<'MFOX'
import io;
def main() -> int! {
    io.write_file("data.bin", "a\0b\0\0c\n") catch null;
    t := io.read_file("data.bin") catch "?";
    io.print(str(t.len) + " " + str(t == "a\0b\0\0c\n") + " " + str(t.split("\0").len));
    io.print(str((io.read_file("data.bin") catch "?") == t));
    n := 0;
    while (line := try io.read_line()) {
        n += 1;
        io.print(str(n) + ": " + str(line.len) + " bytes, " + str(line.split("\0").len) + " parts");
    }
    return 0;
}
MFOX
"$MFOX" build nul.mfox || exit 1
printf 'x\0y\n\0\n\n\0\0\r\nend' | ./nul
od -c data.bin | head -2
