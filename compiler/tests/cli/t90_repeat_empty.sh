# "" * n returns at once, whatever n (§7.2): before 1.2.0, the runtime looped n times copying
# nothing, and "" * 4000000000000000000 never ended. The program is stopped after 10 seconds.
cd "$WORK"
cat > repeat.mfox <<'MFOX'
import io;

def main() {
    huge := 4000000000000000000;
    io.print("[" + "" * huge + "]");
    io.print("[" + "ab" * 0 + "]");
    io.print("[" + "" * 0 + "]");
    io.print("[" + "ab" * 3 + "]");
    t: int[] = [];
    io.print(str((t * huge).len));
}
MFOX
"$MFOX" build repeat.mfox || exit 1
timeout 10 ./repeat
echo "[exit code: $?]"
