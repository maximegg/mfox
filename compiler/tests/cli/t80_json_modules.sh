# json.Serializable across modules (§13.4): a parent class in another module, its private and
# protected fields saved under their written names, a default value that names a constant of its
# module; the errors of an enumeration, a byte, a char; NaN panics as with json.write.
cd "$WORK"
cat > base.mfox <<'MFOX'
import json;
const START: int = 10;
class Base(json.Serializable) {
    __hidden: int = START + 1;
    _prot: str = "p";
    def hidden(readonly self) -> int { return self.__hidden; }
}
MFOX
cat > main.mfox <<'MFOX'
import io;
import json;
import base;
enum Mood { Happy, Sad }
class Kid(base.Base) {
    mood: Mood = Mood.Sad;
    b: byte = 0;
    c: char = 'x';
    f: float = 0.0;
}
def main() -> Null! {
    k := try json.decode[Kid](try json.parse("{\"mood\": \"Happy\", \"f\": 2}"));
    io.print(f"{k.hidden()} {k.mood} {k.f}");
    io.print(json.write(json.encode(k)));
    for (t in ["{\"b\": 300}", "{\"c\": \"ab\"}", "{\"mood\": \"Angry\"}", "{\"mood\": 1}", "{\"__hidden\": 1.5}"]) {
        r := json.decode[Kid](try json.parse(t));
        if (r is Error) io.print(r.message);
    }
    k.f = 0.0 / 0.0;
    io.print(json.write(json.encode(k)));
}
MFOX
"$MFOX" run main.mfox 2>&1
echo "[exit code: $?]"
