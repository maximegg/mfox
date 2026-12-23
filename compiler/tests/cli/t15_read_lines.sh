# while (line := try io.read_line()) (§6.3): reads until the end of the input, a new line each
# iteration. A line that is not valid UTF-8 is an error, with its line; the reading goes on after it.
cd "$WORK"
cat > t.mfox <<'MFOX'
import io;
def main() -> Null! {
    count := 0;
    while (line := try io.read_line()) {
        count += 1;
        io.print(str(count) + ": " + line + " (" + str(line.len) + ")");
    }
    io.print("lines: " + str(count));
}
MFOX
printf 'one\ntwo\n\nlast' | "$MFOX" run t.mfox
"$MFOX" run t.mfox < /dev/null
cat > bad.mfox <<'MFOX'
import io;
def main() {
    for (k := 0; k < 4; k += 1) {
        line := io.read_line();
        if (line is io.FileError) io.print(f"error: {line.message} (line {line.line ?? 0}, {line.kind})");
        else io.print(f"read: {line ?? "end"}");
    }
}
MFOX
printf 'one
t\xc3wo
\xe9\xe9
four' | "$MFOX" run bad.mfox
