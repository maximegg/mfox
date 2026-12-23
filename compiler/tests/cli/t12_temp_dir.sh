# os.temp_dir (§13.1): TMPDIR, otherwise /tmp (an empty TMPDIR counts as unset). mfox run builds
# in a private directory made in it (os.make_temp_dir) and leaves nothing behind; mfox build leaves
# only the executable (and name.ll with --emit-ll).
cd "$WORK"
mkdir tmp
cat > t.mfox <<'MFOX'
import io;
import os;
def main() { io.print(os.temp_dir()); }
MFOX
TMPDIR="$WORK/tmp" "$MFOX" run t.mfox | sed "s|$WORK|WORK|"
TMPDIR= "$MFOX" run t.mfox
env -u TMPDIR "$MFOX" run t.mfox
ls tmp | wc -l
"$MFOX" build t.mfox && ls
"$MFOX" build t.mfox --emit-ll && ls
# The temporary directory cannot be created: said once, nothing is built.
TMPDIR=/no/such "$MFOX" run t.mfox; echo "[exit $?]"
TMPDIR=/no/such "$MFOX" build t.mfox -o u; echo "[exit $?]"
ls
# Without --emit-ll, a file name.ll of the user is left alone.
echo "my own file" > u.ll
"$MFOX" build t.mfox -o u && cat u.ll
