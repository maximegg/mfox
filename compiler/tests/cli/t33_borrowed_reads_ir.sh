# Borrowed reads (§15.2): the number of retain and release in the code of small functions. A field
# or a cell is read without +1 when nothing calls, allocates or releases before its use; otherwise
# with +1, as before.
cd "$WORK"
cat > ir.mfox <<'MFOX'
class C { name: str = "c"; }
class B { c: C = C(); }
class A {
    b: B = B();
    name: str = "a";
    items: str[] = ["x"];
}

def other() -> str { return "o"; }

// Borrowed: a chain of fields, a comparison, a cell compared, identity, is, null.
def chain_len(a: A) -> int { return a.b.c.name.len; }
def same_name(a: A, b: A) -> bool { return a.name == b.b.c.name; }
def first_is(a: A, s: str) -> bool { return a.items[0] == s; }
def cell_len(a: A, k: int) -> int { return a.items[k + 1].len; }
def same_c(a: A, b: A) -> bool { return a.b.c == b.b.c; }
def is_c(a: A) -> bool { return a.b.c is C; }

// Not borrowed: a concatenation allocates, a call may change the field, the value is kept.
def concat(a: A) -> str { return a.name + "!"; }
def before_call(a: A) -> bool { return a.name == other(); }
def kept(a: A) -> str { return a.name; }
def cell_kept(a: A) -> str {
    x := a.items[0];
    a.items.push("y");
    return x;
}
def main() {}
MFOX
"$MFOX" build ir.mfox --emit-ll -o ir || exit 1
awk '/^define/ { match($0, /@"ir:[a-z_]+"/); name = substr($0, RSTART + 5, RLENGTH - 6); r = 0; l = 0 }
     /call void @mfox_retain/ { r++ }
     /call void @mfox_release/ { l++ }
     /^}/ && name != "" && name != "main" && name != "other" { printf "%-12s retain %d release %d\n", name, r, l; name = "" }' ir.ll
