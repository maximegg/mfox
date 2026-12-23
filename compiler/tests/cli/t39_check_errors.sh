# check --errors lists what each function can return (§11.6); check --json gives the diagnostics and
# the lists as JSON Lines (§16.1): escapes (quotes, backslash, newline, non-ASCII) in a message and
# a path, a diagnostic with its note, a function that can return any Error with its reason.
cd "$WORK"
mkdir -p 'dir "é"'
cat > 'dir "é"/save.mfox' <<'MFOX'
class SaveError(Error) {}

class Player {
    name: str;
    def __init__(self, name: str) { self.name = name; }
    def load(self, path: str) -> Player! {
        if (path.len == 0) return SaveError("empty");
        n := try path.to_int();
        return Player(str(n));
    }
}

def read(path: str) -> int! {
    if (path == "") return SaveError("empty");
    return 1;
}

def call(f: () -> int!) -> int! {
    return try f();
}

def never() -> int! { return 1; }

def main() {
    x: int = "text";
    p := Player("a").load("1");
    if (p is SaveError) return;
    n := p.name;
}
MFOX
echo "== --errors"
"$MFOX" check --errors 'dir "é"/save.mfox'
echo "[exit $?]"
echo "== --json"
"$MFOX" check --json 'dir "é"/save.mfox'
echo "[exit $?]"
echo "== the JSON parses"
"$MFOX" check --json 'dir "é"/save.mfox' | python3 -c '
import json, sys
for line in sys.stdin:
    o = json.loads(line)
    print(o["kind"], o.get("message", o.get("function")), o.get("notes", o.get("errors")))'
echo "== escapes: a token with quotes, a backslash and an accent, a path with a newline"
mkdir -p "$(printf 'new\nline')"
printf 'def main() {\n    x := 1 "a\\"b\\\\é";\n}\n' > "$(printf 'new\nline')/bad.mfox"
cat "$(printf 'new\nline')/bad.mfox"
"$MFOX" check --json "$(printf 'new\nline')/bad.mfox" | tee bad.json
"$MFOX" check --json "$(printf 'new\nline')/bad.mfox" | python3 -c '
import json, sys
for line in sys.stdin:
    o = json.loads(line)
    print(repr(o["file"]), o["message"])'
echo "== any_reason from another module: the function and its place"
mkdir -p two
cat > two/util.mfox <<'MFOX'
def call(f: () -> int!) -> int! {
    return try f();
}
MFOX
cat > two/main.mfox <<'MFOX'
import util;
def twice() -> int! {
    a := try util.call(def() -> int! => 1);
    return a * 2;
}
def main() {
    r := twice();
    if (r is ParseError) return;
    x := r;
}
MFOX
"$MFOX" check --json two/main.mfox
echo "[exit $?]"
"$MFOX" check --errors two/main.mfox
echo "[exit $?]"
echo "== --json without error"
printf 'def f() -> int! { return Error("no"); }\ndef main() {}\n' > ok.mfox
"$MFOX" check --json ok.mfox
echo "[exit $?]"
echo "== a file that cannot be read"
"$MFOX" check --json missing.mfox
echo "[exit $?]"
echo "== --errors only applies to check"
"$MFOX" build --errors ok.mfox
echo "[exit $?]"
