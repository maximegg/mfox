# A module of the project masks the standard module of the same name (§12.1, §17.1): a module added
# to the library later never breaks a project. A name the standard module has is then missing, and
# the error says why; with --strict, the import itself is a warning (an error).
cd "$WORK"
cat > json.mfox <<'MFOX'
def size() -> int { return 3; }
MFOX
cat > app.mfox <<'MFOX'
import io;
import json;
def main() { io.print(json.size()); }
MFOX
"$MFOX" run app.mfox
"$MFOX" check --strict app.mfox; echo "[exit $?]"
cat > bad.mfox <<'MFOX'
import io;
import json;
from json import parse;
def main() { io.print(json.parse("1")); }
MFOX
"$MFOX" check bad.mfox; echo "[exit $?]"
# A module of the project with another name, or a standard module not masked: no warning.
cat > other.mfox <<'MFOX'
import io;
import math;
def main() { io.print(math.abs(-2)); }
MFOX
"$MFOX" check --strict other.mfox; echo "[exit $?]"
