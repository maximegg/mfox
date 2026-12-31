# The notices of mfox check (§16.7): the naming conventions, one notice per name at its declaration.
# By default a count line, --notices each one, --json "kind":"notice"; never an error, even with
# --strict; only mfox check. Exempt: extern names, names with a leading _, enumeration values, a
# method that overrides one of the project, the standard library, the names given with as. A global
# in UPPER_CASE is fine when its type is readonly. Type aliases and type parameters are PascalCase.
cd "$WORK"
mkdir -p shapes
cat > shapes/geometry.mfox <<'MFOX'
class Shape {
    def Area(self) -> float { return 0.0; }
}
MFOX
cat > main.mfox <<'MFOX'
import io;
import shapes.geometry;
from shapes.geometry import Shape as base_shape;

const limit: int = 3;
const MAX_SIZE: int = 3;
maxSpeed: float = 1.5;
TABLE: readonly int[] = [1, 2];
static NAMES: str[] = ["a"];
COUNT: int = 0;
TOTAL := 4;

enum mood { Calm, Angry }

class my_point(Printable) {
    X: int = 0;
    _hidden: int = 0;
    def Norm(self) -> int { return self.X; }
    def __str__(readonly self) -> str { return "p"; }
}

class Point3(my_point) {
    def Norm(self) -> int { return 0; }
}

class Square(geometry.Shape) {
    def Area(self) -> float { return 1.0; }
}

interface drawable {
    def drawIt(self);
}

extern def getenv(Name: cstr) -> cstr;

def countItems(itemList: int[]) -> int {
    totalCount := 0;
    const localMax: int = 9;
    for (oneItem in itemList) totalCount += oneItem;
    f := def(xVal: int) => xVal + 1;
    def innerFn(a: int) -> int { return a; }
    lowPart, highPart := (1, 2);
    if (gotIt := find()) totalCount += gotIt;
    return f(totalCount) + innerFn(lowPart + highPart + localMax);
}

def find() -> int? { return null; }

type vec = (x: float, y: float);
type Pair = (a: int, b: int);

def first_of[elem](items: elem[]) -> elem { return items[0]; }

class Stack[T] {
    items: T[] = [];
}

class Box[item_type] {
    items: item_type[] = [];
}

def main() {
    v: vec = (x: 1.0, y: 2.0);
    s: base_shape = base_shape();
    io.print(str(first_of([v.x])) + str(Stack[int]().items.len + Box[int]().items.len) + str(countItems([1, 2])) + str(limit + MAX_SIZE + TABLE[0] + NAMES.len + COUNT + TOTAL) + str(maxSpeed));
}
MFOX
"$MFOX" check main.mfox
echo "[check: $?]"
"$MFOX" check main.mfox --notices
echo "[--notices: $?]"
"$MFOX" check main.mfox --strict
echo "[--strict: $?]"
"$MFOX" check main.mfox --notices --strict 2>&1 | grep -c "^notice:"
"$MFOX" check main.mfox --json | grep '"kind":"notice"' | head -3
"$MFOX" check main.mfox --json | grep -c '"kind":"notice"'
"$MFOX" check main.mfox --json --strict | grep -c '"severity":"notice"'
echo "--- only mfox check"
"$MFOX" run main.mfox
echo "[run: $?]"
"$MFOX" build main.mfox --notices
echo "[$?]"
"$MFOX" run main.mfox --notices
echo "[$?]"
"$MFOX" test main.mfox --notices
echo "[$?]"
echo "--- one notice, none, with an error"
printf 'const limit: int = 1;\ndef main() {}\n' > one.mfox
"$MFOX" check one.mfox
echo "[$?]"
printf 'import io;\nconst LIMIT: int = 1;\ndef main() { io.print(str(LIMIT)); }\n' > none.mfox
"$MFOX" check none.mfox
echo "[$?]"
printf 'def main() {\n    badName: int = "x";\n}\n' > broken.mfox
"$MFOX" check broken.mfox
echo "[$?]"
"$MFOX" check --help
