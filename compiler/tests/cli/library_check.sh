# mfox check on a file of the standard library, from the repository: the file is recognized by its
# module (lib/<module>.mfox, a module of the library), wherever the library used by mfox lives,
# so the file the editor opens gives no false error. A file of a project in a lib/ directory,
# whose name is not a module of the library, has no such rights.
# no stress
mkdir -p "$WORK/installed"
cp -r "$TESTS/../lib" "$WORK/installed/lib"
cd "$TESTS/.."
for f in lib/*.mfox; do
    if MFOX_LIB="$WORK/installed/lib" "$MFOX" check "$f" > "$WORK/out.txt" 2>&1; then
        echo "check $f: clean"
    else
        echo "check $f: FAILED"; cat "$WORK/out.txt"
    fi
done
cd lib && MFOX_LIB="$WORK/installed/lib" "$MFOX" check thread.mfox && echo "check thread.mfox from lib/: clean"
mkdir -p "$WORK/project/lib"
cd "$WORK/project"
printf 'class Raw(Sendable) {\n    p: ptr;\n    def __init__(self) { self.p = null; }\n}\n' > lib/tool.mfox
MFOX_LIB="$WORK/installed/lib" "$MFOX" check lib/tool.mfox 2>&1 | sed "s|$WORK|WORK|g" | head -1
