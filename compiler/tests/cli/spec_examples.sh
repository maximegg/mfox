# Examples of the specification that must stay correct, taken from spec-v0.md itself.
# Annex E.1, "Traiter chaque erreur précisément": the first code block after that title. Its
# function goes at the top level, its statements into main, after a class Player; it runs on a
# missing file, a file that holds no number, and a good file.
# no stress
spec="$TESTS/../../spec/spec-v0.md"
[ -f "$spec" ] || { echo "skipped: no spec"; exit 0; }    # the specification is not published
cd "$WORK"
awk '
    /^\*\*Traiter chaque erreur précisément\.\*\*/ { found = 1; next }
    found && /^```/ { if (inside) exit; inside = 1; next }
    inside { print }
' "$spec" > example.txt
[ -s example.txt ] || { echo "the example of annex E.1 was not found"; exit 1; }
{
    echo "import io;"
    echo "class Player {"
    echo "    level: int;"
    echo "    def __init__(self, level: int) { self.level = level; }"
    echo "}"
    awk '!done { print } /^}/ && !done { done = 1 }' example.txt
    echo "def main() {"
    awk 'done { print "    " $0 } /^}/ && !done { done = 1 }' example.txt
    echo "}"
} > e1.mfox
echo "== missing file"
"$MFOX" run e1.mfox
echo "== not a number"
printf 'twelve\n' > save.txt
"$MFOX" run e1.mfox
echo "== a level"
printf ' 12\n' > save.txt
"$MFOX" run e1.mfox
