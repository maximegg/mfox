# mfox <command> --help (or -h) prints the usage and the options of the command on standard
# output, with the code 0, whatever the other arguments; after 'run … --' it belongs to the
# program. mfox --help, -h and help print the general usage.
cd "$WORK"
for c in build run check test doc; do
    "$MFOX" $c --help > out.txt 2> err.txt
    echo "mfox $c --help: [exit code: $?], $(wc -l < out.txt) lines, stderr $(wc -c < err.txt) bytes"
    head -2 out.txt
done
"$MFOX" check -h | head -1
"$MFOX" test nowhere --timeout x --help | head -1
echo "[exit code: ${PIPESTATUS[0]}]"
for g in --help -h help; do
    "$MFOX" $g > out.txt 2> err.txt
    echo "mfox $g: [exit code: $?], $(head -1 out.txt | cut -c1-40)"
done
cat > args.mfox <<'MFOX'
import io;
import os;

def main() { io.print(os.args()[1..]); }
MFOX
"$MFOX" run args.mfox -- --help
echo "[exit code: $?]"
