# A str is always valid UTF-8, also when its text comes from C (§4.2): os.args() and os.get_env give
# each invalid byte as U+FFFD; os.list_dir gives a FileError (InvalidUtf8) that names the directory;
# so does os.real_path (a path through a link to such a name); an extern '-> cstr' of the program
# panics at the call.
cd "$WORK"
mkdir -p names
touch "names/ok.txt" "names/caf$(printf '\xe9').txt"
ln -s "caf$(printf '\xe9').txt" names/link
cat > t.mfox <<'MFOX'
import io;
import os;

extern def getenv(name: cstr) -> cstr?;
extern def secure_getenv(name: cstr) -> cstr;

def main() {
    args := os.args();
    io.print(f"argument: {args[1]} ({args[1].chars().len} characters)");
    io.print(f"get_env: {os.get_env("MFOX_BAD") ?? "?"}");
    listed := os.list_dir("names");
    if (listed is io.FileError) io.print(f"list_dir: {listed.message} ({listed.kind}, line {listed.line ?? 0})");
    here := os.real_path(".") catch "?";
    linked := os.real_path("names/link");
    if (linked is io.FileError) io.print(f"real_path: {linked.message.replace(here, "<work>")} ({linked.kind}, {linked.path})");
    ok := os.real_path("names/ok.txt") catch "?";
    io.print(f"real_path: {ok.replace(here, "<work>")}");
    io.print(f"valid from C: {getenv("MFOX_GOOD") ?? "?"}");
    io.print(f"absent: {getenv("MFOX_NOT_SET") ?? "null"}");
    io.print(secure_getenv("MFOX_BAD"));
}
MFOX
"$MFOX" build t.mfox -o t || exit 1
MFOX_BAD="b$(printf '\xff')d" MFOX_GOOD="été" ./t "caf$(printf '\xe9')"
