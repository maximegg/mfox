@page home | mfox | Home

# The mfox documentation

mfox is a **general-purpose** language, **compiled to native code** (through LLVM), **statically typed** and **object-oriented**, with memory managed by **reference counting** and a **cycle detector**. It reads like Python, is as safe as Swift and Rust, and produces a standalone executable like a C program.

```mfox run
import io;

class Player {
    name: str;
    health: int = 100;

    def __init__(self, name: str) {
        self.name = name;
    }
}

def main() {
    team := [Player("Ayla"), Player("Bran")];
    for (p in team) {
        io.print(f"{p.name:<6} {p.health:>3} HP");
    }
}
```

```out
Ayla   100 HP
Bran   100 HP
```

This documentation is for **version 1.3.0** of the language. It has three parts:

- **The guide**: learn mfox chapter by chapter, with complete programs. Start with [Install and run](#getting-started).
- **The reference**: the exact rules of the language, to check a detail.
- **The standard library**: every module, every function.

Every complete program in this documentation (those followed by an output) was compiled and run with mfox 1.3.0, and its output is the one shown.

## The ideas behind the language

- **What can fail shows in the type.** A value that may be missing is written `T?`, a result that may fail `T!`, and the compiler makes you handle both cases.
- **One way to do each thing**, and it is the simplest to write: `str(x)` to get text, `f"…"` to build it, `for (x in t)` to go through a collection.
- **Familiar if you know Python or C**: `def`, `self`, `__init__`, `x: int`, braces and semicolons.
- **Bugs stop the program.** An index out of bounds, a division by zero or an integer overflow stop the program at the faulty line, instead of going on with a wrong value.

@page getting-started | Guide | 1. Install and run

# Install and run

## Install

You need `clang` (version 17 or later) and `make`. From the mfox repository:

```sh
cd compiler
make            # builds the compiler
make install    # installs it in ~/.local, without sudo
mfox --version  # mfox 1.3.0
```

`make install` puts the `mfox` command in `~/.local/bin`, and its library in `~/.local/lib/mfox`. If `~/.local/bin` is not in your `PATH`, add the line `export PATH="$HOME/.local/bin:$PATH"` to `~/.bashrc`. To uninstall: `make uninstall`, from the same folder.

## On Windows

mfox runs on Linux. On Windows 10 or 11, on an x86-64 PC, use WSL (Windows Subsystem for Linux), which runs a real Linux inside Windows. On a Windows PC with an ARM processor, WSL runs an aarch64 Linux, which mfox does not support.

1. In PowerShell, opened as administrator: `wsl --install`, then restart. This installs Ubuntu (24.04 or newer: its `clang` is recent enough).
2. Open Ubuntu from the Start menu, and install the tools: `sudo apt update && sudo apt install clang make git`.
3. In Ubuntu, clone the repository (`git clone https://github.com/maximegg/mfox.git`), then follow the steps above.

Keep your projects in the Linux files (`~/…`), not in `/mnt/c/…`, where compiling is much slower. For VS Code, install Microsoft's WSL extension, open your folder from Ubuntu with `code .`, then install the mfox extension in WSL.

The programs that mfox builds are Linux programs: they run in WSL, and the graphical ones (raylib, for example) open a window thanks to WSLg on recent versions of Windows. A native Windows version may come later.

## A first program

Write this text in a file named `hello.mfox`:

```mfox run
import io;

def main() {
    io.print("Hello, world!");
}
```

```out
Hello, world!
```

Then run it:

```sh
mfox run hello.mfox       # compiles and runs
mfox build hello.mfox     # produces the executable ./hello
```

- `import io;` gives access to the `io` module (input and output); its functions are written with the prefix: `io.print`.
- The program starts with the `main` function. Each statement ends with `;`.
- `main` can return an `int`, which becomes the program's **exit code**: `def main() -> int { … return 0; }`.
- The allowed forms: `def main()` (exit code 0), `def main() -> int`, `def main() -> Null!` and `def main() -> int!` (to use `try` directly; an unhandled error is printed and gives exit code 1). `main` **never** takes a parameter (the arguments come from `os.args()`) and is not generic. The program starts with the `main` of the file given to `mfox run` or `mfox build`.

## Compiler messages

The compiler checks many things before producing anything. Its messages show the faulty line:

```text
error: 'name' is not declared
 --> hello.mfox:4:14
  |
4 |     io.print(name);
  |              ^^^^
```

`mfox check hello.mfox` checks the file without producing anything. With `--strict`, warnings become errors: that is the right setting for a finished program.

## Command-line arguments

```mfox run
import io;
import os;

def main() {
    args := os.args();
    io.print(f"{args.len} argument(s)");
}
```

```out
1 argument(s)
```

`os.args()[0]` is the name of the program. With `mfox run prog.mfox -- a b`, the program also receives `a` and `b`.

@page basics | Guide | 2. Variables and types

# Variables and types

## Declaring a variable

```mfox run
import io;

def main() {
    health: int = 100;       // the type is written
    name := "Ayla";          // the type is inferred: str
    total := 0.0;            // float (writing 0 would give an int)
    health = health - 30;    // reassignment
    health += 5;             // also -=, *=, /=, %=
    io.print(f"{name}: {health} HP, total {total}");
}
```

```out
Ayla: 75 HP, total 0.0
```

- `name: type = value` declares with a written type; `name := value` takes exactly the type of the value. There is no `let` and no `var`.
- A variable can be declared **without a value**, if it receives one on every path before it is read. The compiler checks this.
- **Shadowing is forbidden**: declaring `health` in a block while a `health` exists around it is an error. So you never change a copy while believing you change the original.
- Constants are written `const MAX_HEALTH: int = 100;` and are replaced by their value at compile time.

## Basic types

| Type | Contents | Examples |
|---|---|---|
| `int` | signed 64-bit integer | `42`, `-7`, `1_000_000`, `0xFF` |
| `float` | floating-point number (64 bits) | `3.14`, `2.5e-3` |
| `bool` | true or false | `true`, `false` |
| `char` | a Unicode character | `'a'`, `'é'`, `'\n'`, `'\u{1F600}'` |
| `byte` | a byte from 0 to 255 | `byte(65)` |
| `i32`, `u32`, `f32` | fixed-size types, 32 bits: for C, or to save memory (see [Types](#ref-types)) | `x: f32 = 1.5` |
| `str` | UTF-8 text, immutable | `"Hello\n"` |

The basic types (`int`, `float`, `bool`, `char`, `byte`) are **copied** when assigned. Strings, arrays, dictionaries and objects are **references**: an assignment copies the reference, not the contents.

## No implicit conversion

mfox never converts a type into another unless you ask:

```mfox run
import io;

def main() {
    n := 7;
    x := 2.5;
    // n + x is refused: int and float do not mix
    sum := float(n) + x;
    io.print(sum);
    io.print(int(3.9));         // int(...) truncates
    io.print("value: " + str(n));  // "a" + 5 is refused
}
```

```out
9.5
3
value: 7
```

- `float(n)`, `int(x)` and `str(x)` cannot fail.
- Conversions that can fail return a `T!` (see [Errors](#errors)): `"42".to_int()` gives an `int!`.

## Arithmetic

```mfox run
import io;

def main() {
    io.print(7 / 2);       // integer division: truncates
    io.print(-7 / 2);      // toward zero
    io.print(-7 % 2);      // the remainder has the sign of the left side
    io.print(7.0 / 2.0);
    io.print(0.1 + 0.2);
    io.print(1 << 10);
}
```

```out
3
-3
-1
3.5
0.30000000000000004
1024
```

- **Integers panic** instead of giving a wrong result: division by zero, overflow (an `int` too large), a negative or too large shift. The program stops at the faulty line with exit code 101.
- **Floats never panic**: `1.0 / 0.0` gives infinity, `0.0 / 0.0` gives `nan` (IEEE 754).
- ⚠️ `-7 % 2` is `-1`, as in C, Rust or Java (in Python, `1`). To test that a number is odd: `x % 2 != 0`.
- There is **no `++` or `--`**: write `i += 1`.
- For a computation that **may** overflow without it being a bug: `a.checked_add(b)`, `checked_sub`, `checked_mul`, `checked_div`, `a.checked_neg()`, `a.checked_abs()` return an `int?`, `null` on overflow (or division by zero). The bounds are `math.INT_MIN` and `math.INT_MAX`.

```mfox run
import io;
import math;

def main() {
    io.print((40).checked_add(2) ?? -1);
    io.print(math.INT_MAX.checked_add(1) ?? -1);       // overflows: null
    io.print(math.INT_MIN.checked_div(-1) ?? -1);      // overflows too
    if (n := (7).checked_div(0)) {
        io.print(n);
    } else {
        io.print("division impossible");
    }
}
```

```out
42
-1
-1
division impossible
```

@page control-flow | Guide | 3. Conditions and loops

# Conditions and loops

## if and else

```mfox run
import io;

def main() {
    health := 15;
    if (health <= 0) {
        io.print("lost");
    } else if (health < 20) {
        io.print("careful");
    } else {
        io.print("ok");
    }
    if (health > 10) io.print("a single statement: braces are optional");
}
```

```out
careful
a single statement: braces are optional
```

- The condition is in parentheses and must be a `bool`: `if (n)` is refused, write `if (n != 0)`.
- Without braces, the body is **a single simple statement** (a call, an assignment, `return`, `break`, `continue`), on the same line or the next one. A badly indented line that *looks* like part of the `if` is refused.

## if as an expression

```mfox run
import io;

def main() {
    health := 0;
    state := if (health > 0) "alive" else "dead";
    sign := if (health < 0) -1 else if (health == 0) 0 else 1;
    io.print(f"{state} {sign}");
}
```

```out
dead 0
```

The `else` is required. There is no `c ? a : b` operator.

## while

```mfox run
import io;

def main() {
    n := 27;
    steps := 0;
    while (n != 1) {
        n = if (n % 2 == 0) n / 2 else 3 * n + 1;
        steps += 1;
    }
    io.print(f"{steps} steps");
}
```

```out
111 steps
```

## for

The loop over a collection is the usual form:

```mfox run
import io;

def main() {
    names := ["Ayla", "Bran", "Cyd"];
    for (name in names) io.print(name);
    for (k, name in names) io.print(f"{k}: {name}");   // index and element
    for (k in 0..3) io.write(f"{k} ");                 // 0, 1, 2
    for (k in 1..=3) io.write(f"{k} ");                // 1, 2, 3
    for (c in 'a'..='e') io.write(str(c));
    io.print("");
}
```

```out
Ayla
Bran
Cyd
0: Ayla
1: Bran
2: Cyd
0 1 2 1 2 3 abcde
```

- `a..b` goes from `a` to `b - 1`; `a..=b` includes `b`. The bounds are `int` or `char` values.
- You can loop over an array, a dictionary (`for (key, value in d)`), a range, the characters or bytes of a string (`for (c in s.chars())`, `for (b in s.bytes())`), the lines of a file (see [Files](#files)), or any `Iterable` object (see [Interfaces and generics](#interfaces)).
- A string is not iterated directly: `"été"` has 3 characters but 5 bytes, and the compiler refuses the ambiguity, offering `s.chars()` or `s.bytes()`.
- Adding or removing elements during the loop **panics** (`modified during the loop`). Changing a cell with `t[k] = …` is still allowed.

The C form also exists: `for (i := 0; i < 10; i += 1) { … }`.

`break` leaves the loop, `continue` goes to the next round.

## Declaring in the condition

`if (x := expr)` and `while (x := expr)` accept a value that may be `null`: the block runs only if it is not, and `x` is a real value inside it. This is explained in the [null](#null) chapter.

@page functions | Guide | 4. Functions and lambdas

# Functions and lambdas

## Declaring a function

```mfox run
import io;

def square(x: int) -> int {
    return x * x;
}

def greet(name: str) {              // no arrow: returns nothing
    io.print(f"Hi {name}");
}

def divmod(a: int, b: int) -> (q: int, r: int) {
    return (a / b, a % b);          // several results: a named tuple
}

def main() {
    io.print(square(9));
    greet("Ayla");
    q, r := divmod(17, 5);
    io.print(f"{q} remainder {r}");
}
```

```out
81
Hi Ayla
3 remainder 2
```

- Parameters are written `name: type` and cannot be reassigned in the body.
- Without `-> T`, the function returns nothing (its return type is `Null`).
- Every path of a function that returns a value must end with `return`: the compiler checks this.

## Default values and named arguments

```mfox run
import io;
import random;

enum Align { Left, Right }

def banner(text: str, width: int = 12, fill: char = '.', align: Align = Align.Left) -> str {
    pad := str(fill) * (width - text.len);
    return if (align == Align.Left) text + pad else pad + text;
}

def tagged(name: str, tags: str[] = []) -> str[] {
    tags.push(name);                // [] is a new array at each call
    return tags;
}

def main() {
    io.print(banner("menu"));
    io.print(banner("menu", 8));
    io.print(banner("menu", fill: '-', align: Align.Right));
    io.print(tagged("a"));
    io.print(tagged("b"));
    roll := random.int_between(low: 1, high: 6);
    io.print(roll >= 1 && roll <= 6);
}
```

```out
menu........
menu....
--------menu
["a"]
["b"]
true
```

- A parameter with a default value is written `name: type = value`; those parameters come after the others.
- A default value is a literal, a constant, an enumeration value, `null`, `[]` or `{}`: no computation, no call, no other parameter. For a value computed at the call, take a `T?` whose default is `null`, and compute it in the body.
- It is evaluated at each call, in the module of the function: `[]` is a new array each time, and a `static` constant of that module works even where the caller cannot see it.
- Named arguments come after the positional ones, in the order of the parameters, each once; a parameter with a default value can be skipped. An unknown name is an error, and the note lists the parameters.
- A named call follows the names of the variable's type: on a `Shape`, those of `Shape.area`, even when the object is a `Square`. An override keeps the default values of the method it redefines and does not write them again; with `--strict`, renaming a parameter in an override is reported.
- A call through a function value takes no names and no default values (a function type does not name its parameters); a lambda or a nested function has no default value. The methods of the base types (`s.find`, `t.push`…) and the conversions (`int(…)`) take their arguments by position.

## Functions are values

```mfox run
import io;

type Transform = (int) -> int;

def double(x: int) -> int { return x * 2; }

def apply(t: int[], f: Transform) -> int[] {
    result: int[] = [];
    for (x in t) result.push(f(x));
    return result;
}

def main() {
    io.print(apply([1, 2, 3], double));
    io.print(apply([1, 2, 3], def(x) => x + 10));
}
```

```out
[2, 4, 6]
[11, 12, 13]
```

- A function type is always written with an arrow: `(A, B) -> R`, and `(A) -> Null` for a function that returns nothing. An alias (`type Transform = …`) gives it a name.
- For an optional function or an array of functions, put the function type in parentheses: `(() -> int)?`, `((int, int) -> int)[]`. Parentheses group **only** a function type: `(int)?` is refused.
- Methods are not values: write `def(x) => object.method(x)`.

## Lambdas

```mfox run
import io;

def main() {
    limit := 10;
    big := def(x: int) -> bool { return x > limit; };    // block form
    triple := def(x: int) => x * 3;                       // expression form
    io.print(f"{big(12)} {triple(4)}");

    counter := [0];                                       // shared state that changes
    inc := def() { counter[0] += 1; };
    inc();
    inc();
    io.print(counter[0]);
}
```

```out
true 12
2
```

- A lambda starts with `def`. Its parameters are **all typed, or none**: without types, everything comes from the expected type (`apply(t, def(x) => x + 10)`).
- A lambda **captures** the variables it uses, as long as they are **never reassigned**. For shared state that changes, capture an object or an array and change its contents, like `counter[0]` above.
- A function can also be declared inside another one (`def helper(…) { … }` in a body): same capture rules.

@page collections | Guide | 5. Arrays, dictionaries, tuples

# Arrays, dictionaries, tuples

## Arrays

```mfox run
import io;

def main() {
    t := [3, 1, 2];
    t.push(5);
    t.sort(def(a: int, b: int) => a < b);
    io.print(t);
    io.print(f"{t.len} cells, the first is {t[0]}");
    io.print(t[1..3]);          // slice: a copy
    io.print(t.contains(5));
    empty: str[] = [];
    zeros := [0] * 4;
    io.print(f"{empty} {zeros}");
}
```

```out
[1, 2, 3, 5]
4 cells, the first is 1
[2, 3]
true
[] [0, 0, 0, 0]
```

- The type of an array of `T` is written `T[]`. The cells of an array all have the same type.
- `t[i]` out of bounds **panics**. `t.find(x)` gives the position (`int?`), `t.contains(x)` tells whether `x` is present.
- The methods: `push`, `pop`, `insert`, `remove`, `clear`, `extend`, `sort`, `reverse`, `contains`, `find` (details in [Arrays and dictionaries](#std-collections)).
- `==` compares the **contents**: `[1, 2] == [1, 2]` is true.
- ⚠️ `[[0] * 8] * 8` would give 8 times **the same** array (the compiler warns). For a grid: `array.generate(8, def(k: int) => [0] * 8)`.

## Dictionaries

```mfox run
import io;

def main() {
    ages := {"Ayla": 31, "Bran": 27};
    ages["Cyd"] = 40;                // add or replace
    io.print(ages["Ayla"]);          // panics if the key is missing
    io.print(ages.get("Zed") ?? -1); // get: null if the key is missing
    for (name, age in ages) io.print(f"{name} is {age}");
    io.print(ages.contains("Bran"));
    io.print(ages);
}
```

```out
31
-1
Ayla is 31
Bran is 27
Cyd is 40
true
{"Ayla": 31, "Bran": 27, "Cyd": 40}
```

- The type is written `{K: V}`. Keys keep their **insertion order**.
- `d[k]` gives the value directly and panics if the key is missing; `d.get(k)` gives a `V?` to check.
- Keys must be `Hashable`: `int`, `str`, `char`, `bool`, `byte`, enumerations, tuples of keys, and classes that implement `Hashable`. An array can never be a key.
- The hash is keyed at random when the program starts (SipHash): whoever sends the keys (a JSON document, the lines of a connection) cannot pick keys that all collide. So `s.__hash__()` of a `str` changes from one run to the next; the order of a dictionary does not, it is the insertion order.
- The `__eq__` and the `__hash__` of a key must not modify the dictionary being looked up (through a global variable): the program panics, `the dictionary was modified during a lookup, by the __eq__ of one of its keys` (or `by the __hash__`). The `__hash__` of every key also runs when the dictionary grows.
- Likewise, while a dictionary is converted to text (`str(d)`, `io.print(d)`, `f"{d}"`), the `__str__` of a key or a value must not add or remove a key (nor call `clear()`): the program panics, `the dictionary was modified while it was converted to text`, as it does in a `for (k, v in d)` loop.

## Named tuples

To keep a few values together without writing a class:

```mfox run
import io;
import math;

def bounds(t: int[]) -> (min: int, max: int) {
    lo := t[0];
    hi := t[0];
    for (x in t) {
        lo = math.min(lo, x);
        hi = math.max(hi, x);
    }
    return (lo, hi);
}

def main() {
    b := bounds([4, 9, 1, 7]);
    io.print(f"from {b.min} to {b.max}");
    lo, hi := bounds([5, 2]);              // destructuring
    io.print((min: lo, max: hi));
    a := 1;
    c := 2;
    a, c = (c, a);                         // swap
    io.print(f"{a} {c}");
}
```

```out
from 1 to 9
(min: 2, max: 5)
2 1
```

- A tuple has at least two fields, all named. It is a **value** (copied like an `int`).
- `a, b := f();` declares new variables; `a, b = …;` assigns existing targets: variables, fields (`p.x`), cells (`t[i]`, `d[k]`) or tuple fields (`v.x`). `_` ignores a field.
- A field is read by its name: `t.0` is refused, and the message gives the name of the field.
- A field can be assigned (`v.x = 5.0;`, `+=` too) when the tuple is held by a variable, a field, a cell or the value of a key: only that tuple changes, a copy keeps its value. A parameter, the variable of a `for (… in …)` loop, a captured variable, a readonly view and the result of a call are refused: copy the value into a local variable first.

```mfox run
import io;

type V = (x: float, y: float);

class Fox {
    at: V = (x: 0.0, y: 0.0);

    def jump(self) {
        self.at.y = 2.0;                   // only the field of this fox changes
        self.at.x += 0.5;
    }
}

def main() {
    v: V = (x: 1.0, y: 2.0);
    w := v;                                // a copy
    v.x = 5.0;
    io.print(f"{v} {w}");
    f := Fox();
    f.jump();
    io.print(f.at);
    t: V[] = [(x: 1.0, y: 1.0)];
    t[0].y *= 3.0;
    io.print(t);
}
```

```out
(x: 5.0, y: 2.0) (x: 1.0, y: 2.0)
(x: 0.5, y: 2.0)
[(x: 1.0, y: 3.0)]
```

```mfox run
import io;

def main() {
    t := [1, 2, 3];
    t[0], t[2] = (t[2], t[0]);             // swap two cells
    io.print(t);
    u := [0, 0];
    i := 0;
    i, u[i] = (1, 5);                      // u[i] uses the old i
    io.print(u);
}
```

```out
[3, 2, 1]
[5, 0]
```

- The order is fixed: first the whole right side, then the targets from left to right (objects and indices read **before** any assignment), then the writes. ⚠️ In Python, `i, u[i] = 1, 5` would give `[0, 5]`.

## Read-only views: readonly

A method that returns a private `str[]` field gives the array itself: the caller could empty it. `readonly T[]` (or `readonly {K: V}`) gives a **view**: you can read, not change, and nothing is copied.

```mfox run
import io;

class Account {
    __log: str[] = [];

    def add(self, line: str) { self.__log.push(line); }

    def log(self) -> readonly str[] { return self.__log; }   // no copy
}

def main() {
    a := Account();
    a.add("deposit 100");
    view := a.log();
    a.add("withdrawal 40");                 // the owner can still change it
    io.print(f"{view.len} lines: {view}");  // the view sees the change

    mine := a.log().copy();                 // a copy you can change
    mine.push("note");
    io.print(f"{mine.len} in the copy, {a.log().len} in the account");
}
```

```out
2 lines: ["deposit 100", "withdrawal 40"]
3 in the copy, 2 in the account
```

Changing through the view is refused at compile time:

```text
error: a.log() is a readonly str[]: push would change it
  note: change a copy: 'a.log().copy()' (mfox doc collections)
```

- **A view is not a freeze**: the owner can still change the array, and the view sees the changes.
- Allowed: everything that reads (`.len`, `t[i]`, `for`, `contains`, `find`, `==`, `str`, `t + u` which gives a new array). Refused: `push`, `pop`, `insert`, `remove`, `clear`, `extend`, `sort`, `reverse`, `t[i] = …`, `d[k] = …`.
- The protection goes through containers: in a `readonly int[][]`, each row is a `readonly int[]`, and a slice of a view is still a view (a slice shares its elements). It also goes into objects: in a `readonly Point[]`, `pts[0]` is a `readonly Point`, whose fields you can read but not change, and on which you can only call `readonly self` methods (see [Classes](#classes)).
- `T[]` becomes `readonly T[]` by itself (`def total(t: readonly int[])` promises to change nothing); the reverse is refused: `.copy()` gives a copy you can change, deep through containers. Objects are not copied: the copy of a `readonly Point[]` is a `(readonly Point)[]`, a new array whose objects are still views.
- A `Dog[]` can be passed where a `readonly Animal[]` is expected.
- A changeable array of views is written with parentheses: `(readonly int[])[]`.

## Fixed-size arrays: T[n]

When the size is part of the meaning (a matrix, a vector, a color), `T[n]` holds exactly `n` cells, without a separate allocation. Like a tuple, it is a **value**: each assignment, argument and `return` copies it.

```mfox run
import io;

type Mat = float[4][4];                    // 4 rows of float[4]
type Vec = float[4];

def identity() -> Mat {
    m: Mat = [[0.0] * 4] * 4;
    for (i := 0; i < 4; i += 1) m[i][i] = 1.0;
    return m;
}

def times(m: Mat, v: Vec) -> Vec {
    r: Vec = [0.0] * 4;
    for (i := 0; i < 4; i += 1) {
        for (j := 0; j < 4; j += 1) r[i] += m[i][j] * v[j];
    }
    return r;
}

def total(t: readonly float[]) -> float {
    s := 0.0;
    for (x in t) s += x;
    return s;
}

def main() {
    m := identity();
    m[0][3] = 10.0;                        // a translation of 10 along x
    v: Vec = [1.0, 2.0, 3.0, 1.0];
    io.print(times(m, v));
    w := v;                                // a copy
    w[0] = 0.0;
    io.print(f"{v} {w} {v == w}");
    io.print(f"{total(v)} {v.len}");
}
```

```out
[11.0, 2.0, 3.0, 1.0]
[1.0, 2.0, 3.0, 1.0] [0.0, 2.0, 3.0, 1.0] false
7.0 4
```

- **`T[n]` when the size is part of the meaning (a matrix, a vector), `T[]` otherwise.** `n` is an integer literal or an `int` constant (`float[N]`), at least 1; the whole value takes at most 4 KiB (a `float[512]`).
- `float[4][4]` is 4 cells of `float[4]`. A literal is a `T[n]` where that type is expected, and gives every cell: `[[0.0] * 4] * 4` gives 4 distinct rows, since each row is a value.
- A cell is changed in the place that holds the array, as the field of a tuple: `m[i][j] = 0.0`, `self.m[1][2] += 1.0`, `t[k][0] = 5`. A parameter, a loop variable, a captured variable and the result of a call are refused.
- Allowed: `a.len`, `for`, `==`, `str`, a slice `a[1..3]` (a new `T[]`), `contains`, `find`, `sort`, `reverse`, and `a.to_array()`, a `T[]` of the same cells. Refused: `push`, `pop`, `insert`, `remove`, `clear`, `extend`: the length is fixed.
- A `T[n]` is passed where a `readonly T[]` is expected: the function reads the values of the moment of the call. Nothing is copied unless the function may keep the array. A variable of type `T[]` or `readonly T[]` does not take a `T[n]`: write `a.to_array()`.

@page strings | Guide | 6. Strings and formatting

# Strings and formatting

## Strings

```mfox run
import io;

def main() {
    s := "  Hello, the world  ";
    clean := s.trim();
    io.print(clean.upper());
    io.print(clean.contains("world"));
    io.print(clean.replace("world", "mfox"));
    words := clean.split(", ");
    io.print(words);
    io.print("-".join(words));
    io.print("été".len);            // in bytes!
    io.print(clean[0..5]);          // slice, in bytes
}
```

```out
HELLO, THE WORLD
true
Hello, the mfox
["Hello", "the world"]
Hello-the world
5
Hello
```

A `str` is **immutable**: every operation gives a new string.

## Multiline strings: """…"""

```mfox run
import io;

def main() {
    help := """
        usage: mfox run file.mfox
          --strict   also refuses warnings
        """;
    io.print(help);
    name := "Ayla";
    io.print(f"""
        Hello {name},
        this line is \
        joined to the next one.
        """);
}
```

```out
usage: mfox run file.mfox
  --strict   also refuses warnings
Hello Ayla,
this line is joined to the next one.
```

- The opening `"""` ends its line; the closing ones are **alone on their line**, and their indentation is removed from every line of the text. So you indent the text with the code.
- The line break just before the closing `"""` is **not** part of the text (`io.print` already adds one). To end with `\n`, leave an empty line before them.
- Escapes work; a `\` at the end of a line joins the next line. `f"""…"""` inserts values, but an expression `{…}` stays on its line.
- Refused: a line less indented than the closing `"""`, a mix of spaces and tabs in the removed indentation, `"""abc"""` on one line (write `"abc"`), and an empty `"""` (write `""`).

- ⚠️ `s.len` counts UTF-8 **bytes**, and `s[i]` gives a `byte`: `"été".len` is 5. It is instant (as in Go and Rust), but different from Python. For characters: `s.chars()` (see below).
- `lower()` and `upper()` know all of Unicode: `"Élodie".upper()` gives `"ÉLODIE"`.
- The complete list is in [str and StrBuilder](#std-str).

## Characters: s.chars()

`s.len` and `s[i]` work in bytes. For **characters**, use `s.chars()`:

```mfox run
import io;

def main() {
    s := "Zoé 🦊";
    io.print(f"{s.len} bytes, {s.chars().len} characters");
    for (k, c in s.chars()) io.print(f"{k}: {c}");
    letters := s.chars();                  // a real char[]
    letters.reverse();
    io.print(str.from_chars(letters));
}
```

```out
9 bytes, 5 characters
0: Z
1: o
2: é
3:  
4: 🦊
🦊 éoZ
```

- `for (c in s.chars())` decodes as the loop goes, without building an array; `s.chars().len` counts without building it either. Outside these two forms, `s.chars()` gives a `char[]` that you can index, slice or reverse, and `str.from_chars(chars)` turns it back into a string.
- In `for (k, c in s.chars())`, `k` is the position **among the characters**, not in bytes. To cut a `str`, keep the byte positions given by `s.find(…)`.
- A `str` is **always** valid UTF-8: a slice cut in the middle of a character **panics** (`"été"[0..1]` gives `slice [0..1]: byte 1 is inside a character`). Cut at the positions given by `s.find(…)`, which always fall between two characters.
- ⚠️ A character is a Unicode code point: an `é` written as `e` followed by a combining accent counts as 2.

## f"…": inserting values in a text

```mfox run
import io;

def main() {
    name := "Ayla";
    health := 7;
    price := 3.14159;
    io.print(f"{name} has {health} HP");
    io.print(f"{health} li{if (health == 1) "fe" else "ves"}, price {price:.2} $");
    io.print(f"[{name:<8}] [{name:>8}] [{name:^8}]");
    io.print(f"[{health:4}] [{health:04}] [{health:+}] [{255:x}] [{5:b}]");
    io.print(f"{{braces}} {[1, 2, 3]}");
}
```

```out
Ayla has 7 HP
7 lives, price 3.14 $
[Ayla    ] [    Ayla] [  Ayla  ]
[   7] [0007] [+7] [ff] [101]
{braces} [1, 2, 3]
```

- Between the braces: **any expression**. After `:`, a **format** checked at compile time:
  - `.2`: two decimals; `e`: scientific notation (`.3e`);
  - a number: the width; `<`, `>`, `^`: align left, right, center;
  - `0`: leading zeros; `+`: always the sign;
  - `x`, `X`, `b`: hexadecimal, binary.
- `{{` and `}}` write a brace.
- Rounding follows the number as mfox prints it, as you would by hand: `f"{2.675:.2}"` gives `2.68`.
- A value that may be `null` is refused: write `{x ?? "none"}`.

## The text of a value: str(x)

`str(x)` works for basic types, arrays, dictionaries, tuples, enumerations and classes that implement `Printable` (see [Interfaces](#interfaces)). Inside a container, strings keep their quotes: `str(["a", ""])` gives `["a", ""]`. `io.print(x)` accepts everything `str(x)` accepts.

## Building a long text: StrBuilder

`s = s + x` in a loop copies the whole string at every round (the compiler warns). `StrBuilder` appends at the end without copying:

```mfox run
import io;

def main() {
    b := StrBuilder();
    for (k in 1..=5) {
        b.add(k);
        if (k < 5) b.add(", ");
    }
    b.add_line("");
    b.add(f"total: {15:>4}");
    io.print(b);
}
```

```out
1, 2, 3, 4, 5
total:   15
```

@page classes | Guide | 7. Classes and inheritance

# Classes and inheritance

## A class

```mfox run
import io;

class Account {
    owner: str;
    _balance: int = 0;                // protected: the class and its subclasses

    def __init__(self, owner: str) {
        self.owner = owner;
    }

    def deposit(self, amount: int) {
        self._balance += amount;
    }

    def balance(self) -> int {
        return self._balance;
    }

    def empty() -> Account {          // no self: a static method
        return Account("nobody");
    }
}

def main() {
    a := Account("Ayla");             // no new
    a.deposit(50);
    a.deposit(25);
    io.print(f"{a.owner}: {a.balance()} $");
    io.print(Account.empty().owner);
}
```

```out
Ayla: 75 $
nobody
```

- Fields are all declared at the top, with their type. Each one has a default value, or receives a value in `__init__` on every path.
- `Account("Ayla")` creates the object and calls `__init__`. There is no `new`.
- An instance method has `self` as its first parameter, without a type. A method without `self` is **static**: `Account.empty()`.
- **Visibility** comes from the name: `balance` is public, `_balance` protected (the class and its subclasses), `__balance` private (the class alone).

## Inheritance

```mfox run
import io;

class Player {
    name: str;
    _health: int = 100;

    def __init__(self, name: str) { self.name = name; }

    def take(self, damage: int) {
        self._health -= damage;
    }

    def state(self) -> str { return f"{self.name}: {self._health} HP"; }
}

class Mage(Player) {
    mana: int = 50;

    def take(self, damage: int) {       // overrides Player.take
        super.take(damage / 2);         // a shield: half the damage
    }
}

def main() {
    team: Player[] = [Player("Bran"), Mage("Ayla")];
    for (p in team) {
        p.take(40);
        io.print(p.state());
        if (p is Mage) io.print(f"  mana: {p.mana}");
    }
}
```

```out
Bran: 60 HP
Ayla: 80 HP
  mana: 50
```

- A class has **at most one** parent class, written in parentheses. It inherits its fields and methods.
- All methods are **virtual**: the version of the object's real class is called. The overriding method must have exactly the same signature.
- `super.method(…)` calls the parent's version; `super.__init__(…)` its constructor.
- `p is Mage` tests the real class. Inside the block, the compiler knows that `p` is a `Mage`: `p.mana` is allowed (*smart cast*).
- A `sealed` class cannot be created itself, and its subclasses are all in the same file: a `match` can then check that no case is forgotten (see [match](#enums)).

## Testing a type with is

`x is Class` is true if `x` is an object of that class or of one of its subclasses. After a true `is`, the compiler **narrows** the type of the variable: you can use what the subclass has without any conversion.

```mfox run
import io;

class Player {
    name: str;
    def __init__(self, name: str) { self.name = name; }
}

class Mage(Player) {
    mana: int;
    def __init__(self, name: str, mana: int) {
        super.__init__(name);
        self.mana = mana;
    }
}

def power(p: Player) -> int {
    if (!(p is Mage)) return 0;        // early exit
    return p.mana;                     // here p is a Mage
}

def describe(p: Player?) -> str {
    if (p is Mage && p.mana > 50) return f"{p.name}, powerful mage";
    if (p == null) return "nobody";
    return p.name;                     // here p is a Player
}

def main() {
    team: Player?[] = [Player("Ana"), Mage("Zed", 80), null];
    for (p in team) {
        io.print(f"{describe(p)}: {if (p != null) power(p) else -1}");
    }
}
```

```out
Ana: 0
Zed, powerful mage: 80
nobody: -1
```

- Narrowing holds inside the `if` block, on the right of `&&`, and **after an early exit** (`return`, `break`, `continue`) when the condition was false: that is the case in `power`.
- It holds only for **local variables and parameters**, not for fields (other code could change them): copy the field into a variable first.
- **Assigning** a variable gives it back the type of the assigned value: after `cur = cur.next;`, `cur` is a `Node?` again.
- A `while` is narrowed by its condition: in `while (cur != null) { … }`, `cur` is not `null`.
- An `is` that is always false (two unrelated classes) is an error.
- With an **interface** the type does not have, `x is Printable` gives a `Player & Printable`: the variable keeps everything `Player` has and gains the interface's methods (see [Interfaces](#interfaces)). This type exists only after an `is`: you cannot write it yourself.
- The same rules hold for `null` (`if (x != null)`, [Null](#null)) and for errors (`r is Error`, [Errors](#errors)).

## Methods that change nothing: readonly self

A method marked `readonly self` promises to change nothing in the object, and the compiler checks it. These are the only methods you can call on a **view** of an object (`readonly Counter`, see [Read-only views](#collections)), for example a parameter that promises to change nothing, or a capture in a thread.

```mfox run
import io;

class Counter(Printable) {
    n: int = 0;
    def add(self) { self.n += 1; }
    def value(readonly self) -> int { return self.n; }   // checked: changes nothing
    def __str__(readonly self) -> str { return f"Counter({self.n})"; }
}

def total(t: readonly Counter[]) -> int {
    s := 0;
    for (c in t) s += c.value();             // c is a readonly Counter
    return s;
}

def main() {
    t := [Counter(), Counter()];
    t[0].add();
    t[0].add();
    t[1].add();
    io.print(f"total {total(t)}, first {t[0]}");
}
```

```out
total 3, first Counter(2)
```

On a view, a method that is not marked is refused, with what it changes or how to mark it:

```text
error: c is a readonly Counter: add is not a readonly method (mfox doc ref-classes)
  note: add assigns self.n, line 5
```

- The special methods `__str__`, `__eq__`, `__hash__` and `__cmp__` are always `readonly`; for `__eq__` and `__cmp__`, the other object is a view too: `def __eq__(readonly self, other: readonly Point)`.
- The marker is written in **every** override and in every class that implements the interface; forgetting it is an error that gives the line to write. An override can add `readonly`, never remove it.
- A `readonly` accessor that returns a part of the object returns it **with the caller's rights**, like an array cell: changeable on a changeable object, a view on a view. A part declared `readonly`, or a parameter that is a view, is returned with `-> readonly T`.
- `__iter__` is not marked: a `for` over the view of an `Iterable` class is refused; expose its cells with a method `def items(readonly self) -> T[]`.
- Handles (`Channel`, `Shared`, `Thread`, `io.Reader`, `io.Writer`, `net.Conn`, `net.Listener`, `net.ConnReader`, `net.ConnWriter`) are never views: what they give is shared.

## Special methods

| Method | Used for | Interface to declare |
|---|---|---|
| `__init__(self, …)` | building the object | none |
| `__str__(readonly self) -> str` | `str(x)`, `f"{x}"` | `Printable` |
| `__eq__(readonly self, other: readonly Self) -> bool` | `==` and `!=` | `Equatable` |
| `__hash__(readonly self) -> int` | being a dictionary key | `Hashable` |
| `__cmp__(readonly self, other: readonly Self) -> int` | `<`, `<=`, `>`, `>=`, `t.sort()` without a function (negative, 0 or positive) | `Comparable` |
| `__iter__(self) -> Iterator[T]` | `for (x in object)` | `Iterable[T]` |
| `__next__(self) -> T?` | the next value, `null` at the end | `Iterator[T]` |

You cannot invent other `__x__` names. Without `__eq__`, `==` on two objects compares their **identity** (the same object).

@page interfaces | Guide | 8. Interfaces and generics

# Interfaces and generics

## Interfaces

An interface lists methods that a class promises to provide:

```mfox run
import io;

interface Shape {
    def area(self) -> float;
    def describe(self) -> str { return f"area {self.area():.1}"; }   // default
}

class Square(Shape) {
    side: float;
    def __init__(self, side: float) { self.side = side; }
    def area(self) -> float { return self.side * self.side; }
}

class Circle(Shape) {
    r: float;
    def __init__(self, r: float) { self.r = r; }
    def area(self) -> float { return 3.14159 * self.r * self.r; }
    def describe(self) -> str { return "a circle, " + f"area {self.area():.1}"; }
}

def main() {
    shapes: Shape[] = [Square(2.0), Circle(1.0)];
    for (s in shapes) io.print(s.describe());
}
```

```out
area 4.0
a circle, area 3.1
```

- A class **names** the interfaces it implements: `class Mage(Player, Shape)`, the parent class first. The compiler checks that no method is missing.
- A method can have a **default** body, which the class can override.
- An interface is used as a type: variable, parameter, array (`Shape[]`).

## Testing an interface with is

After `s is Named`, `s` keeps **everything** it had and gains the interface: its type becomes `Shape & Named`.

```mfox run
import io;

interface Named {
    def name(self) -> str;
}

class Shape {
    def area(self) -> float { return 0.0; }
}

class Circle(Shape, Named) {
    r: float = 1.0;
    def area(self) -> float { return 3.14 * self.r * self.r; }
    def name(self) -> str { return "circle"; }
}

class Square(Shape) {}

def label[U: Named](u: U) -> str {
    return f"<{u.name()}>";
}

def describe(s: Shape) {
    if (s is Named) {
        io.print(f"{s.name()}, area {s.area():.2} {label(s)}");   // Shape & Named
    } else {
        io.print(f"shape without a name, area {s.area():.2}");      // Shape
    }
}

def main() {
    shapes: Shape[] = [Circle(), Square()];
    for (s in shapes) describe(s);
}
```

```out
circle, area 3.14 <circle>
shape without a name, area 0.00
```

- You use the members of both types, and you pass the value where either one is expected, including to a generic function `[U: Named]`.
- The type `Shape & Named` appears in messages, but **is not written** in code: it exists only after an `is`.
- If both types have a member with the same name and different signatures, **using** it is refused; choose with a typed variable: `v: Shape = s;`.
- If the tested type is a subclass (`s is Circle`), it is a simple narrowing; an interface already gained stays (`Circle & Named`).
- In the `else`, and after an assignment, the variable gets its original type back.
- `is` on a generic parameter `T` is allowed only if `T` is constrained by an interface (`[T: Shape]`): otherwise `T` could be an `int`.

## Standard interfaces

```mfox run
import io;

class Point(Printable, Hashable) {
    x: int;
    y: int;
    def __init__(self, x: int, y: int) { self.x = x; self.y = y; }
    def __str__(readonly self) -> str { return f"({self.x}, {self.y})"; }
    def __eq__(readonly self, other: readonly Point) -> bool { return self.x == other.x && self.y == other.y; }
    def __hash__(readonly self) -> int { return self.x * 31 + self.y; }
}

def main() {
    p := Point(1, 2);
    io.print(f"p = {p}");
    io.print(p == Point(1, 2));
    names := {p: "start"};
    io.print(names[Point(1, 2)]);
}
```

```out
p = (1, 2)
true
start
```

| Interface | Method | Gives |
|---|---|---|
| `Printable` | `__str__(readonly self) -> str` | `str(x)`, `f"{x}"`, `b.add(x)` |
| `Equatable` | `__eq__(readonly self, other: readonly Self) -> bool` | `==`, `!=`, `t.contains(x)` |
| `Hashable` (includes `Equatable`) | `__hash__(readonly self) -> int` | dictionary key |
| `Comparable` | `__cmp__(readonly self, other: readonly Self) -> int` (built in for `int`, `str`, `char`, `byte`, `i32`, `u32`) | `<`, `>`, `math.max`, `t.sort()` without a function |
| `Iterable[T]` | `__iter__(self) -> Iterator[T]` | `for (x in object)` |
| `Iterator[T]` (includes `Iterable[T]`) | `__next__(self) -> T?` | one value after another; can also be looped over directly |

`int`, `str`, `char`, `bool`, `byte`, `i32`, `u32` and enumerations are `Printable` and `Hashable` by default. `float` and `f32` are only `Printable`: `NaN` equals nothing, it would break a dictionary.

## Generics

A function or a class can take **types as parameters**, written in square brackets:

```mfox run
import io;

class Stack[T] {
    cells: T[] = [];
    def push(self, x: T) { self.cells.push(x); }
    def pop(self) -> T? {
        if (self.cells.len == 0) return null;
        return self.cells.pop();
    }
}

def show_all[T: Printable](t: T[]) {
    for (x in t) io.write(f"<{x}> ");
    io.print("");
}

def main() {
    s := Stack[str]();
    s.push("a");
    s.push("b");
    io.print(s.pop() ?? "empty");
    show_all([1, 2, 3]);
    show_all(["x", "y"]);
}
```

```out
b
<1> <2> <3> 
<x> <y> 
```

- `[T: Printable]` is a **constraint**: `T` must implement `Printable`. Several constraints: `[T: Printable + Equatable]`.
- The compiler produces one copy per type used (*monomorphization*): no cost at run time.
- The type is often inferred from the arguments; otherwise write it: `Stack[str]()`.

## Generic interfaces: Iterable and Iterator

An interface can also take types as parameters: `interface Mapper[A, B] { def apply(self, a: A) -> B; }`, then `class Length(Mapper[str, int])`. The two most useful ones are in the prelude: **`Iterable[T]`** ("you can loop over it with `for`") and **`Iterator[T]`** ("gives one value after another").

```mfox run
import io;

class Stack[T](Iterable[T]) {
    cells: T[] = [];
    def push(self, x: T) { self.cells.push(x); }
    def __iter__(self) -> Iterator[T] { return self.cells.__iter__(); }   // delegates to the array
}

class Count(Iterator[int]) {           // 0, 1, …, end - 1
    k: int = 0;
    end: int;
    def __init__(self, end: int) { self.end = end; }
    def __next__(self) -> int? {
        if (self.k == self.end) return null;   // null: it is over
        self.k += 1;
        return self.k - 1;
    }
}

def sum(c: Iterable[int]) -> int {
    s := 0;
    for (x in c) s += x;
    return s;
}

def main() {
    s := Stack[int]();
    s.push(4);
    s.push(5);
    io.print(f"{sum([1, 2, 3])} {sum(s)} {sum(Count(4))}");

    c := Count(3);
    io.print(f"{sum(c)} then {sum(c)}");   // an iterator is looped over only once
    io.print(f"{sum(s)} then {sum(s)}");   // a Stack, as many times as you want
}
```

```out
6 9 6
3 then 0
9 then 9
```

- `for (x in object)` calls `__iter__()` once, then `__next__()` until `null`. So an `Iterable[int?]` is refused: a `null` would stop the loop.
- **Arrays**, **dictionaries** (their keys) and `thread.Channel` are `Iterable` by default: `sum([1, 2, 3])` works, and `self.cells.__iter__()` delegates to an array. A direct loop over an array does not pay for this detour.
- ⚠️ **An iterator is looped over only once**: the second loop over `c` is empty, it resumes where the first one stopped. A class whose `__iter__` creates a new iterator, like `Stack`, can be looped over as many times as you want.
- `for (k, x in object)` is refused on an `Iterable`: it has no position. Count yourself, or pass an array.
- A class implements only one instance of an interface: `class X(Iterable[int], Iterable[str])` is refused. And an `Iterable[Mage]` is not an `Iterable[Player]`.
- `x is Iterable[int]` is written with its types; `x is Iterable` alone is refused.
- With a view, the protection follows: a `readonly int[][]` gives an `Iterable[readonly int[]]`.

@page null | Guide | 9. The absence of a value: null

# The absence of a value: null

In mfox, an ordinary variable can **never** be `null`. To say "a value, or nothing", add `?` to the type:

```mfox run
import io;

class Player {
    name: str;
    weapon: str? = null;
    def __init__(self, name: str) { self.name = name; }
}

def find(team: Player[], name: str) -> Player? {
    for (p in team) {
        if (p.name == name) return p;
    }
    return null;
}

def main() {
    team := [Player("Ayla"), Player("Bran")];
    team[0].weapon = "bow";

    p := find(team, "Ayla");
    if (p != null) {
        io.print(p.name);                    // here p is a Player
    }
    io.print(find(team, "Zed")?.name ?? "nobody");
    io.print(p?.weapon ?? "none");

    if (b := find(team, "Bran")) {
        io.print(f"{b.name}: {b.weapon ?? "bare hands"}");
    }
}
```

```out
Ayla
nobody
bow
Bran: bare hands
```

- `T?` means "a `T` or `null`". Using a `T?` as a `T` is refused until you have checked it.
- After `if (p != null)`, the compiler knows that `p` is not `null` inside the block (*smart cast*). It also works after an early return: `if (p == null) return;`.
- `x?.field` gives `null` if `x` is `null`, otherwise the field. It chains: `p?.weapon?.len`.
- `x ?? default` gives `x`, or `default` if `x` is `null`.
- `if (x := expr)` enters the block only if the value is not `null`, and `x` is a real value inside it. It is the way to check a **field** (`if (w := self.weapon)`), because the compiler does not track fields, which could change between the check and the use.

@page errors | Guide | 10. Errors and panics

# Errors and panics

mfox tells two things apart:

- **an expected error** (a missing file, a text that is not a number): the function **returns** it, and its type says so: `T!`;
- **a bug** (an index out of bounds, a division by zero): the program **panics**, that is, stops at once and shows the line.

## T!: a result that can fail

```mfox run
import io;

class InvalidInput(Error) {
    value: int;
    def __init__(self, message: str, value: int) {
        super.__init__(message);
        self.value = value;
    }
}

def read_age(text: str) -> int! {
    age := try text.trim().to_int();        // an error goes up as it is
    if (age < 0) return InvalidInput("negative age", age);
    return age;
}

def main() {
    io.print(read_age("42") catch -1);
    io.print(read_age("abc") catch -1);

    r := read_age("-5");
    if (r is InvalidInput) {
        io.print(f"{r.message} ({r.value})");
    } else if (r is ParseError) {
        io.print(f"not a number: {r.text}");
    } else {
        io.print(f"age: {r}");
    }
}
```

```out
42
-1
negative age (-5)
```

- An error is an object of a class that inherits from `Error` (field `message`). The function **returns** it: `return InvalidInput(…)`.
- **`try f()`**: if `f()` fails, the error goes up to the caller (allowed only in a function that itself returns a `!`).
- **`f() catch value`**: a fallback value if `f()` fails.
- **`r is SomeError`**: examine the error. In each branch, `r` has the right type.
- Using an `int!` as an `int` without handling it is refused at compile time.

## The list of errors, inferred by the compiler

You only write `T!`, but the compiler **computes** which errors a function can return. Above, `read_age` can fail with `ParseError` (from `to_int`) or `InvalidInput`. If the `is` branches cover the whole list, there is no need for an "any other error" branch; if one is missing, the compiler names it:

```text
error: r can still be a ParseError: add 'r is ParseError' or 'r is Error'
```

And if a function starts producing a new error one day, every caller that thought it covered everything is reported. `mfox check --errors file.mfox` shows the list for each function; the VS Code extension shows it on hover.

## Errors of the standard library

| Class | Returned by | Fields |
|---|---|---|
| `io.FileError` | the file functions of `io` and `os` | `path`, `kind` (`io.FileProblem.NotFound`, `PermissionDenied`, `AlreadyExists`, `NotADirectory`, `IsADirectory`, `NotEmpty`, `InvalidUtf8`, `Other`), `line` |
| `ParseError` | `to_int`, `to_float`, `str.from_bytes` | `text` |
| `os.RunError` | `os.run`, `os.run_as` | `program` |

## Ignoring an error

```mfox run
import io;

def save(name: str) -> Null! {
    if (name.len == 0) return Error("no name");
    io.print(f"saved {name}");
}

def main() {
    save("game");              // warning; panics if the call fails
    save("") catch null;       // ignored on purpose: no warning, no panic
}
```

```out
saved game
warning: the result (Null!) is not used: if it is an error, the program will panic (mfox doc errors)
 --> main.mfox:9:5
  |
9 |     save("game");              // warning; panics if the call fails
  |     ^^^^^^^^^^^^ handle it (try, catch, 'is Error') or ignore it deliberately: '… catch null;'
```

An ignored error result never goes by silently: the compiler warns (refuses with `--strict`), and if the error really happens, the program panics.

## Stating that a call cannot fail: catch panic

When you **know** that an error is impossible, `catch panic` says so: the value is a `T`, and if the error happens anyway, it is a bug, so a panic that names the error.

```mfox run
import io;

def main() {
    n := "42".to_int() catch panic;       // a constant: cannot fail
    io.print(n + 1);
    m := "4x".to_int() catch panic;       // wrong assumption: panics
    io.print(m);
}
// code: 101
```

```out
43
main.mfox:6:10: panic: unexpected error, caught by 'catch panic' (ParseError): "4x" is not an int
```

- `catch null`: "I ignore this error on purpose". `catch panic`: "this error is impossible". They are not two ways of doing the same thing.
- For a fallback value, `catch value`; to pass the error on, `try`.

## main can return an error

```mfox run
// code: 1
import io;

def main() -> Null! {
    text := try io.read_file("config.txt");
    io.print(text);
}
```

```out
unhandled error (FileError): config.txt: file not found
```

An unhandled error in `main` is printed, and the program ends with exit code 1.

## Panics

```mfox run
import io;

def main() {
    t := [1, 2, 3];
    io.print("before");
    io.print(t[5]);
    io.print("never printed");
}
// code: 101
```

```out
before
main.mfox:6:14: panic: index 5 out of bounds (length 3)
```

A panic cannot be caught: it is a bug to fix. The exit code is **101**. Too deep a recursion gives `panic: stack overflow` (without a position). `panic("message")` causes one on purpose. When a function of the standard library panics (for example `random.choice` on an empty array), the message shows **your** line, not the library's.

@page enums | Guide | 11. Enumerations and match

# Enumerations and match

## Enumerations

```mfox run
import io;

enum Suit {
    Spades,
    Hearts,
    Diamonds,
    Clubs,
}

enum Code {
    Ok = 0,
    Failure = 1,
    Panic = 101,
}

def main() {
    s := Suit.Hearts;
    io.print(s);                         // the name
    io.print(int(Code.Panic));           // the number
    io.print(Code.from_int(1) ?? Code.Ok);
    io.print(s == Suit.Spades);
}
```

```out
Hearts
101
Failure
false
```

- A value is always written with the name of the type: `Suit.Hearts`. An enumeration is not an `int`: `s == 3` is refused.
- `int(e)` gives the number, `str(e)` the name, `Type.from_int(n)` does the reverse (a `Type?`).
- `Type.values()` gives all the values, in the order of declaration (a new `Type[]`): `for (s in Suit.values())`. An enumeration is a type, not a value: `for (s in Suit)` is refused.

## match

```mfox run
import io;

enum Suit { Spades, Hearts, Diamonds, Clubs }

def red(s: Suit) -> bool {
    match (s) {
        Suit.Hearts, Suit.Diamonds => return true;
        Suit.Spades, Suit.Clubs => return false;
    }
}

sealed class Shape {}
class Round(Shape) { r: int = 1; }
class Rect(Shape) { w: int = 2; h: int = 3; }

def area(s: Shape) -> int {
    match (s) {
        is Round => return 3 * s.r * s.r;
        is Rect => return s.w * s.h;
    }
}

def main() {
    io.print(red(Suit.Diamonds));
    io.print(area(Rect()));
    n := 7;
    match (n) {
        0 => io.print("zero");
        1, 2, 3 => io.print("small");
        else => io.print("big");
    }
}
```

```out
true
6
big
```

- The patterns are **constant values** (numbers, strings, characters, enumeration values, `true`, `false`, `null`) or class tests `is K`. Several patterns are separated by commas.
- A branch **never** falls through to the next one: there is no `break` to write.
- Without `else`, the compiler requires **every case**: every value of an enumeration, `true` and `false`, `null` for a `T?`, every subclass of a `sealed` class. The message names the forgotten cases.
- Exception: an **open** enumeration of the library, like `io.FileProblem`, may gain values in a later version. So a `match` on it always requires an `else`, even if it lists all of today's values.
- In an `is Rect` branch, the subject is a `Rect`.

@page modules | Guide | 12. Modules and projects

# Modules and projects

## One file = one module

A project with two files:

```mfox run
// file: geo/point.mfox
class Point {
    x: int;
    y: int;
    def __init__(self, x: int, y: int) { self.x = x; self.y = y; }
}

def distance2(a: Point, b: Point) -> int {
    dx := a.x - b.x;
    dy := a.y - b.y;
    return dx * dx + dy * dy;
}

static def helper() {}        // static: private to this file
```

```mfox run
import io;
import geo.point;
from geo.point import Point;

def main() {
    a := Point(0, 0);
    b := point.Point(3, 4);
    io.print(point.distance2(a, b));
}
```

```out
25
```

- `import geo.point;` loads `geo/point.mfox` (from the folder of the main file, or from `--root`), and its names are written `point.Name` (the last part of the path).
- `import geo.point as p;` chooses the prefix; `from geo.point import Point, distance2;` imports names without a prefix.
- Everything that is not `static` is public. `static` in front of a top-level declaration keeps it private to the file.
- Circular imports are allowed. There is no `import *`.
- The modules of the standard library (`io`, `os`, `math`, `time`, `random`, `json`, `thread`, `net`, `testing`, `term`) are imported the same way.
- A name declared by the program **hides** a name of the prelude in its module: a `class Error` of yours is the one of your module (`--strict` reports it). So a name added to the prelude in a later version never breaks a program.
- Likewise, a module of the project **hides** the standard module of the same name: with a `json.mfox` in the project, `import json;` takes it (`--strict` reports it). Rename the file to keep the standard module.

## Global variables

```mfox run
import io;

static games: int = 0;                   // a global private to the file
const VERSION: str = "1.2";              // a constant

def main() {
    games += 1;
    io.print(f"version {VERSION}, {games} game");
}
```

```out
version 1.2, 1 game
```

- A `const` is a basic type, a `str` or an enumeration. For an array or an object, use a global; a table that never changes is `readonly`, and may then be named in UPPER_CASE, as `PRIMES` below.
- A global can have **any value**, including an object built by a function. All of them are computed **before `main`**, in an order fixed at compile time: each module after the ones it imports, and each global after the ones it reads (even through the functions it calls).

```mfox run
import io;

class Registry {
    names: str[] = [];
}

static registry: Registry = fill();             // can be written before what it uses
static PRIMES: readonly int[] = [2, 3, 5, 7];

def fill() -> Registry {
    r := Registry();
    for (p in PRIMES) r.names.push(f"n{p}");
    return r;
}

def main() {
    io.print(registry.names);
}
```

```out
["n2", "n3", "n5", "n7"]
```

- Two globals that need each other are a **compile error**, which shows the path: `'a' reads 'b' through make_a; 'b' reads 'a' through make_b`.
- `try` is refused in the value of a global (handle the error with `catch`). A panic during the computation gives the position of the global.

@page files | Guide | 13. Files

# Files

## A whole file

```mfox run
import io;

def main() -> Null! {
    try io.write_file("scores.txt", "Ayla 85\nBran 40\n");
    try io.append_file("scores.txt", "Cyd 72\n");
    text := try io.read_file("scores.txt");    // the whole file, checked
    for (line in text.lines()) {
        parts := line.split(" ");
        io.print(f"{parts[0]:<5} {parts[1]:>3}");
    }
    io.print(f"{text.len} bytes");
}
```

```out
Ayla   85
Bran   40
Cyd    72
23 bytes
```

## Reading and writing as you go

For a large file, or to write little by little:

```mfox run
import io;

def main() -> Null! {
    w := try io.open_write("squares.txt");
    for (k in 1..=4) w.print(f"{k} {k * k}");
    try w.close();

    r := try io.open_read("squares.txt");
    total := 0;
    for (line in r) {
        l := try line;                           // each line can be an error
        total += try l.split(" ")[1].to_int();
    }
    io.print(f"sum of the squares: {total}");
}
```

```out
sum of the squares: 30
```

- `io.open_read` gives an `io.Reader`, `io.open_write` and `io.open_append` an `io.Writer`. Writing to a file opened for reading is a compile error.
- `for (line in r)` reads each line, without the line break. Each `line` is a `str!`: the compiler makes you handle it (`l := try line;`), and a line variable that is never read is refused, so that no error gets lost.
- For a small file, the simplest is still `try io.read_file(…)` then `.lines()`: a single error to handle.
- `w.write(x)` and `w.print(x)` accept everything `str(x)` accepts, without and with a line ending (the same names as `io.write` and `io.print`).
- A file **closes by itself** when nothing refers to it any more. `close()` is for closing earlier and getting a write error back (disk full…). An automatic close that fails panics: an error is never lost.

## Badly encoded text and bytes

A `str` is **always** valid UTF-8. So every text read is checked: a file in Latin-1, for example, gives an error that cites its line (`data.txt:12: invalid UTF-8 at byte 5`), never a panic. In a loop, you can skip the faulty lines and go on:

```mfox run
import io;

def main() -> Null! {
    try io.write_bytes("mixed.txt", [byte(97), byte(10), byte(233), byte(10), byte(98), byte(10)]);   // "a", an é in Latin-1, "b"
    r := try io.open_read("mixed.txt");
    for (line in r) {
        if (line is Error) {
            io.print(f"skipped: {line.message}");
            continue;
        }
        io.print(f"read: {line}");                 // here, line is a str
    }
    bytes := try io.read_bytes("mixed.txt");        // the bytes, unchecked
    io.print(f"{bytes.len} bytes");
}
```

```out
read: a
skipped: mixed.txt:2: invalid UTF-8 at byte 0
read: b
6 bytes
```

- After a badly encoded line, reading resumes at the next line. A **read error** (a failing disk) is given once, then the loop stops.
- `io.read_file` returns an `io.FileError` of kind `InvalidUtf8`, whose `line` field gives the line.
- Bytes are never checked: `io.read_bytes`, `io.write_bytes`, `r.read_bytes(limit)`, `w.write_bytes(data)`. To turn bytes into text: `str.from_bytes(data)`, which checks.
- On the terminal, the loop is written `while (line := try io.read_line()) { … }`, in a function that returns `Null!`.

## Files and folders

```mfox run
import io;
import os;

def main() -> Null! {
    try os.make_dir("trial/sub");            // also creates the parents
    try io.write_file("trial/a.txt", "x");
    io.print(try os.list_dir("trial"));      // sorted
    io.print(os.exists("trial/a.txt"));
    try os.rename("trial/a.txt", "trial/b.txt");
    r := os.remove("trial");
    if (r is io.FileError) io.print(f"refused: {r.kind}");
    try os.remove("trial/b.txt");
    try os.remove("trial/sub");
    try os.remove("trial");
}
```

```out
["a.txt", "sub"]
true
refused: NotEmpty
```

@page threads | Guide | 14. Threads and channels

# Threads and channels

`import thread;` starts **threads** of execution that work at the same time, on several cores. The mfox rule: **nothing is shared**. A thread receives a **copy** of what it captures, and a **channel** carries copies from one thread to another. So two threads never change the same object, and programs without threads pay nothing. When a value really must be shared, a `thread.Shared` keeps it behind a lock (see below).

```mfox run
import io;
import thread;
from thread import Channel, Thread;

class Order(Sendable) {
    item: str;
    quantity: int;
    def __init__(self, item: str, quantity: int) {
        self.item = item;
        self.quantity = quantity;
    }
}

def sum_of_squares(numbers: int[]) -> int {
    threads: Thread[int][] = [];
    middle := numbers.len / 2;
    for (half in [numbers[..middle], numbers[middle..]]) {
        threads.push(thread.start(def() -> int {  // half is copied into the thread
            s := 0;
            for (x in half) s += x * x;
            return s;
        }));
    }
    total := 0;
    for (t in threads) total += t.join();
    return total;
}

def prepare(incoming: Channel[Order], outgoing: Channel[str]) {
    for (o in incoming) outgoing.send(f"{o.quantity} × {o.item} ready");
    outgoing.close();
}

def main() {
    io.print(f"sum: {sum_of_squares([1, 2, 3, 4, 5, 6])}");

    orders := Channel[Order](8);
    ready := Channel[str](8);
    kitchen := thread.start(def() => prepare(orders, ready));
    orders.send(Order("coffee", 2));
    orders.send(Order("croissant", 3));
    orders.close();                              // otherwise the kitchen would wait forever
    for (l in ready) io.print(l);
    kitchen.join();
}
```

```out
sum: 91
2 × coffee ready
3 × croissant ready
```

## Starting and waiting

| Writing | Role |
|---|---|
| `t := thread.start(def() => …)` | starts the lambda (or a named function) in a new thread; gives a `Thread[T]` |
| `t.join() -> T` | waits for the end of the thread and gives what it returned (only once) |

- What the lambda **captures is copied** at the start: changing the original afterwards does not change the copy. Sharing and cycles inside the value are kept.
- A capture is **read-only** in the thread: a captured array or dictionary is seen as `readonly`, and changing a field, a cell or a key through a capture is refused, since only the copy would change. For a scratch copy, copy it: `l2 := l.copy();`. To report a result, return it (`join`) or send it on a channel.
- A nested function that captures something cannot be passed by its name to `thread.start`: write the lambda in place. A top-level function, which captures nothing, is still allowed.
- The result comes back **without a copy**: the thread is over.
- **A thread is always waited for.** Without `join`, it is waited for at the end of the block that holds its `Thread`: so a function that starts a thread without joining it waits when it exits. To make several work at once, keep the `Thread` values in an array, as `sum_of_squares` does.
- Ignoring the result of `thread.start(…)` is refused, and an error (`T!`) returned by a thread without being read by `join` panics.

## Channels

| Writing | Role |
|---|---|
| `ch := Channel[T](capacity)` | a channel; `capacity` values can wait to be received |
| `ch.send(x)` | sends a copy; waits while the channel is full |
| `ch.receive() -> T?` | the next value; `null` once the channel is closed and empty |
| `ch.close()` | no more sending; what was sent is still to be received |
| `for (x in ch)` | receives each value until the channel is closed |

- **Forgetting `close()`** makes a `for (x in ch)` wait forever. If every thread waits like this, the program panics: `deadlock: every thread is waiting (on a channel, a thread or a Shared)…`.
- With a capacity of 0, each `send` waits until its value is received (a rendezvous, slower): for many messages, prefer a capacity.
- A `Channel[int?]` is refused (`null` would mean "closed"): send a tuple or an object.
- Sending on a closed channel, or closing it twice, panics.

## What can be sent: Sendable

Basic types, `str`, `StrBuilder`, enumerations, `T?`, tuples, arrays and dictionaries of these values, `json.Json`, `Error`, a `Channel`, a `Shared`, a `net.Listener`. A **class** becomes one by declaring it, like `Order(Sendable)`: the compiler checks each of its fields. Never: a function, an `io.Reader` or `io.Writer`, a `Thread`.

```text
error: Log is Sendable, but its field 'out' is a Writer, which cannot be copied to another thread
```

## Sharing a value: Shared

When several threads must change **the same** value (a counter, a cache, a bank), put it in a `thread.Shared`: only one thread at a time has access to it, through `with`.

```mfox run
import io;
import thread;
from thread import Shared, Thread;

class Stats(Sendable) {
    seen: {str: int};
    def __init__(self) { self.seen = {}; }
}

def main() {
    stats := Shared(Stats());                  // the value is copied once into the Shared
    threads: Thread[Null][] = [];
    for (i := 0; i < 4; i += 1) {
        threads.push(thread.start(def() {
            for (j := 0; j < 1000; j += 1) {
                word := f"w{j % 3}";
                stats.with(def(s: Stats) { s.seen[word] = (s.seen.get(word) ?? 0) + 1; });
            }
        }));
    }
    for (t in threads) t.join();

    w0 := stats.with(def(s: Stats) => s.seen["w0"]);
    io.print(f"w0 seen {w0} times");
    copy := stats.with(def(s: Stats) => s.seen);  // a copy: changing it does not change stats
    copy["w0"] = 0;
    io.print(f"still {stats.with(def(s: Stats) => s.seen["w0"])}");
}
```

```out
w0 seen 1336 times
still 1336
```

| Writing | Role |
|---|---|
| `s := thread.Shared(value)` | copies the value once into the Shared; `T` is a `Sendable` object, array or dictionary |
| `s.with(def(v: T) { … })` | takes the lock, calls the lambda with the shared value itself, then gives the lock back |
| `r := s.with(def(v: T) => …)` | gives a **copy** of what the lambda returns (a `Sendable`) |

- **Nothing goes in or out without a copy**: the lambda follows the rules of `thread.start` (captures copied, no globals), and the result is copied. So the shared value is never reached outside a `with`.
- The lambda can return `R!` to use `try`; the error is copied to the caller.
- A `Shared` is `Sendable`: its copy (in a thread, a channel, a `serve`) is the same Shared.
- `thread.Shared(5)` is refused: the lambda would receive a copy of the integer and could not change it. Share an object: `class Counter(Sendable) { n: int; … }`. An interface value is refused too: share the object of the class.
- A `with` costs about 25 ns when no other thread is waiting.

Two rules keep a program from freezing:

- A `with` inside a `with` of the **same** Shared panics: `this Shared is already held by this thread`.
- Two Shareds taken in **both orders** (A then B in one place, B then A in another) panic at the first inversion, even if the two never ran at the same time: it is the classic deadlock of two crossed transfers. Put both values in a single Shared (a `Bank` that holds the accounts).

```text
prog.mfox:46:29: panic: these Shareds are taken in both orders (the Shared made at prog.mfox:40 then the one made at prog.mfox:41, taken at prog.mfox:42; the other order here): this can deadlock; share both values in one Shared (for example a Bank that holds the accounts)
```

## No global variable in a thread

The code of a thread, of a `with` or of a `serve` (the lambda and everything it calls) neither reads nor writes any global variable; a `const` is still allowed. The message gives the path:

```text
error: the code of this thread uses the global variable 'counter', through bump (mfox doc threads)
  note: a global variable belongs to the main thread: pass its value by a capture or a channel (a const can be read)
```

`io.print` is still allowed in a thread (each line is written in one piece), but not `io.stdout()`.

## Panics

A panic in a thread **stops the whole program**, with the place where the thread was started:

```text
prog.mfox:3:58: panic: index 5 out of bounds (length 2) (in the thread started at prog.mfox:3:10)
```

Each thread has its own `random` generator: after `random.seed(value)`, the program stays reproducible.

@page from-python | Guide | Coming from Python

# Coming from Python

mfox looks like Python, but a few differences catch you out at first.

| Python | mfox | Why |
|---|---|---|
| `x = 5` | `x := 5;` then `x = 6;` | declaring and reassigning are two different things |
| `if x:` | `if (x != 0) { … }` | a condition is always a `bool` |
| `len(s)` | `s.len` | |
| `len("été") == 3` | `"été".len == 5` | `len` counts UTF-8 bytes |
| `-7 % 2 == 1` | `-7 % 2 == -1` | remainder as in C, Rust, Java |
| `round(2.5) == 2` | `math.round(2.5) == 3` | "school" rounding |
| `"a" + str(5)` or `f"a{5}"` | the same, but `"a" + 5` is refused | no implicit conversion |
| `None` everywhere | an explicit `T?` | the compiler checks the `null` values |
| invisible exceptions | `T!` in the type | the possible errors show and are checked |
| `def f(x=1)`, `f(x=2)` | `def f(x: int = 1)`, `f(x: 2)` | a default value is evaluated at each call: `[]` is a new array each time |
| `for c in s:` | `for (c in s.chars())` | characters or bytes (`s.bytes()`): always explicit |
| `x += 1` / `i++` (C) | `x += 1` | no `++` |
| `class A(B):` | `class A(B) { … }` | a single parent class |
| `obj.new_field = 1` | refused | fields are declared in the class |
| an empty `{}` | `{}` with a type: `d: {str: int} = {};` | an empty value needs a type |
| `MAX = 100` or `MAX: Final = 100` | `const MAX: int = 100;` | the compiler refuses any change, not only a type checker like mypy |
| `def f(t: Sequence[float])` | `def f(t: readonly float[])` | the function cannot change the array: checked by the compiler |
| `Mapping[str, int]` | `readonly {str: int}` | the same, for a dictionary |
| `MappingProxyType(d)` | `v: readonly {str: int} = d;` | a view: it sees the changes of `d`, but cannot make any |
| `tuple`, `NamedTuple` | a named tuple: `type Point = (x: float, y: float);` | a value, copied like an `int`: `q := p; q.x = 5.0;` leaves `p` unchanged (a Python object would be shared) |

Constants in UPPER_CASE, as in Python, are a convention, not a rule: `const max: int = 100;` is accepted too, even with `--strict`. `mfox check` counts it as a **notice**, a hint that is never an error (see [The mfox command](#tools)). A table that a `const` cannot hold may be in UPPER_CASE too, if its type is `readonly`: `PRIMES: readonly int[] = [2, 3, 5, 7];`.

What you gain: a fast native executable (no interpreter to install), type errors found before running, and no `None` or surprise exception.

@page ref-lexical | Reference | Lexical structure

# Lexical structure

## Files and comments

- Files are in UTF-8, with the `.mfox` extension. A file is a module.
- `// to the end of the line` and `/* block */` (blocks do not nest).

## Identifiers

- An ASCII letter or `_`, then letters, digits or `_`. Accents are allowed in strings and comments, not in names.
- Conventions: `PascalCase` for types, `snake_case` for the rest, `UPPER_CASE` for constants (and for a global whose type is `readonly`). `mfox check` counts the names that break them: these are notices, never errors (see [The mfox command](#tools)).
- `_name` (protected) and `__name` (private) are allowed only in a class; `__name__` is reserved for special methods.

## Keywords

| Role | Words |
|---|---|
| Control | `if` `else` `while` `for` `in` `return` `break` `continue` `match` `yield` (reserved) |
| Errors and types | `try` `catch` `is` |
| Declarations | `def` `class` `enum` `type` `const` `static` `extern` `sealed` `interface` |
| Modules | `import` `from` `as` |
| Objects | `self` `super` |
| Constants | `true` `false` `null` |
| Types | `int` `float` `bool` `char` `byte` `i32` `u32` `f32` `str` `Null` |
| Raw types (C) | `ptr` `cstr` `i8` … `u64` `usize` `f32` `f64` |

`type`, `from`, `as`, `in`, `sealed`, `open` and `interface` are keywords only in their place: elsewhere, they are ordinary names (a field can be called `type`).

## Literals

| Kind | Examples |
|---|---|
| Integer | `42`, `1_000_000`, `0xFF` |
| Float | `3.14`, `0.5`, `1e10`, `2.5e-3` |
| String | `"text\n"`, `f"health {h}"` |
| Character | `'a'`, `'\n'`, `'\u{e9}'` |
| Array, dictionary | `[1, 2]`, `{"a": 1}` |
| Tuple | `(q: 7, r: 1)` |

Escapes: `\n` `\t` `\r` `\0` `\\` `\"` `\'` and `\u{…}` (1 to 6 hexadecimal digits). A `"…"` string fits on one line; for several lines, `"""…"""` (see [Strings](#strings)).

## Semicolons and blocks

Each statement ends with `;`. A `{ … }` block takes none after the brace.

@page ref-types | Reference | Types and conversions

# Types and conversions

## Writing a type

| Writing | Meaning |
|---|---|
| `int`, `str`, `Player` | a simple type |
| `T?` | a `T` or `null` |
| `T!` | a `T` or an `Error` (return values, local variables and parameters only) |
| `T?!` | both; never `T!?` |
| `T[]` | array of `T` |
| `{K: V}` | dictionary |
| `(a: A, b: B)` | named tuple (at least two fields) |
| `(A, B) -> R` | function; `(A) -> Null`: a function that returns nothing (the arrow is required) |
| `readonly T[]`, `readonly {K: V}`, `readonly C` | read-only view of an array, a dictionary or an object |
| `Stack[int]` | instantiated generic type |

Suffixes read from left to right: `Player?[]` is an array whose cells can be `null`, `Player[]?` is "an array, or nothing". For an array of functions or an optional function, put the function in parentheses: `((int, int) -> int)[]`, `(() -> str)?`. A changeable array of views: `(readonly int[])[]`. Parentheses group only a function type or a `readonly` type: `(int)?` is refused.

## Type aliases

```mfox run
import io;

type Transform = (int) -> int;
type Grid = int[][];

def apply(f: Transform, g: Grid) -> Grid {
    out: Grid = [];
    for (row in g) {
        cells: int[] = [];
        for (x in row) cells.push(f(x));
        out.push(cells);
    }
    return out;
}

def main() {
    io.print(apply(def(x) => x * 10, [[1, 2], [3]]));
}
```

```out
[[10, 20], [30]]
```

An alias is **another name** for the same type, not a new type: `Transform` and `(int) -> int` are interchangeable. It is used to name a long type or to say its role.

## Values and references

- `int`, `float`, `bool`, `char`, `byte`, enumerations and tuples are **values**, copied at every assignment.
- `str`, arrays, dictionaries, objects and functions are counted **references**.

## Conversions

| Conversion | Can it fail? |
|---|---|
| `float(n)`, `int(x)` (truncates), `str(x)` | never |
| `int(c)`, `int(b)`, `char(b)` | never |
| `char(n)` | panics outside `0..0x10FFFF` and on surrogates |
| `byte(n)`, `byte(c)` | panics outside `0..255` |
| `i32(x)`, `u32(x)` (from an `int`, a `float`, a `byte`…) | panics out of range |
| `f32(x)`, `float(f)` | never (`f32(x)` rounds; beyond its range, an infinity) |
| `s.to_int()`, `s.to_float()` | returns an `int!`, `float!` (`ParseError`) |
| `f.to_bits()`, `float.from_bits(n)` | never |

- `str(byte(65))` gives `"65"` (the number). For the character: `str(char(b))`.
- An integer literal becomes a `byte` if the context expects one: `b: byte = 200`, and so does an expression made only of literals: `b: byte = 255 - 1` (computed at compile time; `255 + 1` is refused).

## Fixed-size types: i32, u32, f32

**`int` and `float` by default; the fixed-size types for C or to save memory.** `i32`, `u32` and `f32` (32 bits) work like `byte`:

```mfox run
import io;

def main() {
    x: f32 = 0.1;            // a literal takes the expected type
    y := x * 3.0;            // an f32
    n: i32 = -5;
    c: u32 = 0xA9D6EEFF;
    io.print(f"{y} {float(x)} {n * 2} {c >> 24} {c:x}");
    io.print(int(n) + 1);    // an i32 does not mix with an int: convert it
}
```

```out
0.3 0.10000000149011612 -10 169 a9d6eeff
-4
```

- They are never chosen by inference: `y := 1.5` is a `float`. A literal takes the expected type (`x: f32 = 1.5`, `a + 1` with `a: i32`); out of range, it is refused: `3000000000 does not fit in an i32`.
- An expression made only of literals takes the expected type too, and is computed at compile time in that type: `a: f32 = 1.0 / 3.0` is rounded once, `m: u32 = ~0 >> 8`. An overflow is a compile error (`in a constant expression: i32 overflow (*)`). Without an expected type, nothing changes: `y := 1.0 / 3.0` is a `float`.
- No hidden conversion: `'+' between an f32 and a float: no implicit conversion`. Write `float(x)`, `f32(y)`, `int(n)`, `i32(m)`.
- An overflow panics (`i32 overflow (+)`); `-u` is refused on a `u32`; `>>` keeps the sign of an `i32` and fills a `u32` with zeros. An `f32` never panics.
- `str(f32(0.1))` gives `"0.1"`: the shortest text that gives back the same `f32`.
- An `i32[]` or an `f32[]` takes 4 bytes per cell. The standard library stays in `int` and `float`: `math.sqrt(float(x))`. JSON does not convert them yet.

## Default value

A `T?` declared without a value is `null`. Other variables must receive a value before they are read (checked by the compiler).

## The text of a value

`str(x)` gives the form of an mfox literal for containers: `[1, 2]`, `{"a": 1}`, `(q: 3, r: 1)`, with quotes around strings inside a container. Floats are written as in Python: `0.1`, `3.0`, `1e+16`.

@page ref-operators | Reference | Operators and precedence

# Operators and precedence

From the strongest to the weakest:

| Level | Operators | Associativity |
|---|---|---|
| 1 | call `f()`, index `t[i]`, member `a.b`, `a?.b` | left |
| 2 | `try`, unary `-`, `!`, `~` | prefix |
| 3 | `*` `/` `%` | left |
| 4 | `+` `-` | left |
| 5 | `<<` `>>` | left |
| 6 | `&` | left |
| 7 | `^` | left |
| 8 | `\|` | left |
| 9 | `<` `<=` `>` `>=` `is` | none |
| 10 | `==` `!=` | none |
| 11 | `&&` | left |
| 12 | `\|\|` | left |
| 13 | `??` | right |
| 14 | `catch` | left |
| — | `if (c) a else b` | weakest |

- "None": `a < b < c` is refused.
- `&`, `^` and `|` come **before** comparisons (as in Python and Rust): `b & 0xE0 == 0xC0` reads `(b & 0xE0) == 0xC0`.
- The order of evaluation is **always from left to right**. `&&` and `||` stop as soon as the result is known.
- Assignments (`=`, `+=`…) are **statements**, not expressions: `if (x = 5)` is impossible.

## Equality

- Basic types, `str`: by value. Objects: by identity, unless the class implements `Equatable`.
- Arrays, dictionaries (regardless of order), tuples: by contents.
- `T?`: equal if both are `null`, or if neither is and they are equal.
- `float`: `0.1 + 0.2 == 0.3` is false (binary rounding); use `math.is_close(a, b)`. With `--strict`, `==` between two floats is refused, except against `0.0` or `math.INF`.

## Repetition

`[0] * 5` creates a pre-filled array, `"-" * 20` repeats a string.

@page ref-statements | Reference | Statements

# Statements

| Statement | Form |
|---|---|
| Declaration | `x: T = e;`, `x := e;`, `a, b := f();` |
| Assignment | `x = e;`, `x += e;` (also `-=`, `*=`, `/=`, `%=`), `a, b = (b, a);` |
| Condition | `if (c) { … } else if (c2) { … } else { … }` |
| With a declaration | `if (x := e) { … }`, `while (x := e) { … }` (`e` is a `T?`) |
| Loops | `while (c) { … }`, `for (init; c; step) { … }`, `for (x in t)`, `for (k, x in t)`, `for (k in a..b)` |
| Leaving a loop | `break;`, `continue;` (no labels) |
| Return | `return e;`, `return;` |
| Choice | `match (e) { pattern => branch; … else => … }` |
| Expression | `f(x);` |

## Rules

- **Body without braces**: a single simple statement, on the same line or the next one. A next line indented as if it were part of the body is refused (*misleading indentation*).
- **`return`**: its value starts on the same line as the word. Every path of a function that returns a value ends with `return`.
- **No shadowing**: a local name cannot reuse the name of an enclosing variable, of an imported module or of a top-level declaration.
- **Loop over a collection**: the expression is evaluated once; a new variable at each round; changing the length of the container during the loop panics.
- **match**: never falls through from one branch to the next; exhaustive without `else` for enumerations, `bool`, `T?` and `sealed` classes; `else` required otherwise.

@page ref-classes | Reference | Classes: complete rules

# Classes: complete rules

## Fields and construction

- All fields are declared at the top, with their type. `self.x = …` never creates a field.
- Each field has a default value, or receives a value in `__init__` on every path.
- Until all fields are filled, `__init__` can neither call a method on `self` nor pass `self` elsewhere.
- `Name(args)` evaluates the arguments, creates the object, applies the default values, then calls `__init__`.
- A subclass without `__init__` uses its parent's. A class without `__init__` is created with `Name()`.

## Methods

- Instance method: `self` first, without a type. Static method: without `self` (the word `static` is forbidden in a class).
- All methods are virtual; an override has exactly the same signature. No overloading: one name, one method.

## Visibility

| Name | Accessible from |
|---|---|
| `health` | everywhere |
| `_health` | the class and its subclasses |
| `__health` | the class alone |
| `__init__` … | special method |

## Inheritance and interfaces

- `class A(Parent, Interface1, Interface2)`: at most one class, first.
- A subclass cannot redeclare a field of its parent.
- Arrays are invariant: a `Mage[]` is not a `Player[]` (you could put a `Warrior` in it). A **view** is covariant: a `Mage[]` can be passed where a `readonly Player[]` is expected (likewise for the values of a `readonly {K: V}`), from a subclass to its parent only.
- `sealed class`: direct subclasses in the same module, no direct instance, exhaustive `match` possible.
- Interfaces: no fields, public methods, default bodies possible, conformance checked at the declaration. `Self` means the implementing type.

## Generics

- `class Stack[T]`, `def f[T: Constraint](…)`. Constraints: interfaces, combined with `+`.
- No generic methods and no variance (for now). Interfaces can be generic: `interface Mapper[A, B]`, `Iterable[T]` (see [Interfaces](#interfaces)).
- `name[…]` is read as type arguments when `name` is a generic function or class, as indexing otherwise.

@page ref-memory | Reference | Memory

# Memory

## Reference counting

Each `str`, array, dictionary, object and closure has a counter. The compiler adds and removes references itself; when a counter drops to zero, the object is **freed at once**. There is no `free` to write, and no garbage-collector pause.

## The cycle detector

Two objects that refer to each other (a parent and its child, a lambda stored in a field of the object it captures) would never drop to zero. A **cycle detector** runs from time to time and frees these groups that have become unreachable. The compiler spots the classes that cannot form a cycle: their objects cost the detector nothing.

## What this means in practice

- No leaks, no dangling pointers, no double frees.
- Open files (`io.Reader`, `io.Writer`) close when their last reference disappears.
- The cost is low and steady: a few percent of the time, without pauses.
- The environment variables `MFOX_COLLECT_ALWAYS=1` and `MFOX_COLLECT_EVERY=N` force runs of the detector, for testing.

@page ref-ffi | Reference | Calling C

# Calling C

`extern def` declares a C function, which mfox calls directly:

```mfox run
extern def puts(s: cstr) -> i32;
extern def getenv as c_getenv(name: cstr) -> cstr?;

def main() {
    puts("from C");
    home := c_getenv("HOME") ?? "?";
    if (home.len == 0) puts("no home");
}
```

```out
from C
```

- **Raw types** (`ptr`, `cstr`, `i8` to `i64`, `u8` to `u64`, `usize`, `f32`, `f64`) are written only in `extern` declarations, except `ptr`, which can also be a field or a variable (to keep a C resource in an object).
- At the call, mfox converts: `str` → `cstr` (without a copy), `int` → `i32`… (panics if the value does not fit), `float` → `f32`/`f64`. On return: `cstr` → `str` (a copy).
- A parameter `i32`, `u32` or `f32` also takes the mfox type of the same name, as it is. A result stays as before: an `i32` or a `u32` returned by C is an `int`, an `f32` a `float`, wherever the call is; for an `i32`, write `i32(width())`.
- `-> cstr` promises a string: a returned `NULL` panics, as does a text that is not valid UTF-8 (a `str` always is). If the C function can return `NULL`, declare `-> cstr?`.
- A `ptr` is opaque: you keep it, compare it to `null`, pass it back to C.
- `extern def name as local(…)` gives the C function another local name.
- The C library and the math library are always linked. Give the rest of your C to `mfox build`, `run` or `test`: `.o` and `.a` files, `-lNAME` and `-LDIR`, as with clang. mfox does not compile C: build it into a `.o` first.

```sh
cc -c native/r3d.c -o build/r3d.o
mfox build main.mfox -o build/fox build/r3d.o build/libraylib.a -lX11 -lm
```
- The recommended use is to wrap the C code in safe mfox functions, as the standard library does.

## Tuples: C structs by value

A tuple is a C `struct`, passed and returned by value. Here, `DrawCube` of raylib, called directly:

```mfox
type Vector3 = (x: f32, y: f32, z: f32);
type Color = (r: byte, g: byte, b: byte, a: byte);

extern def DrawCube(position: Vector3, width: f32, height: f32, length: f32, color: Color);

def draw_box(at: Vector3) {
    DrawCube(at, 2.0, 2.0, 2.0, (r: 255, g: 140, b: 0, a: 255));
}
```

```sh
mfox build cube.mfox -o cube libraylib.a -lX11 -lm
```

- Fields: `i32`, `u32`, `f32`, `byte` (`uint8_t`), `bool`, `char` (an `int32_t`), `int` (an `int64_t`), `float` (a `double`), `ptr`, other tuples and fixed arrays of them (`params: f32[4]`). A `str` field is refused: declare it `ptr`.
- A literal written as the argument takes the types of the parameter, as for a mfox function: `(r: 255, g: 140, b: 0, a: 255)` is a `Color`, and `256` there is a compile error. A variable of another type is refused.
- The layout is the one of C, in the order of the fields. **It is up to you to match the C header**: mfox does not read it. A C struct with a single field cannot be written (a tuple has at least two).
- The convention is the one of clang on x86-64 Linux, the only platform for tuples in 1.2. A tuple does not go through `...`.
- A fixed array goes to C only as the field of a tuple: a `T[n]` parameter is refused (in C, it would be a pointer).

@page std-prelude | Standard library | Prelude (no import)

# Prelude

These names are available everywhere, without an import.

| Name | Role |
|---|---|
| `str(x)`, `int(x)`, `float(x)`, `char(x)`, `byte(x)` | conversions (see [Types](#ref-types)) |
| `panic(message)` | stops the program (exit code 101) |
| `Error` | base class of errors, field `message: str` |
| `ParseError` | error of `to_int`, `to_float`, `from_bytes`; field `text` |
| `StrBuilder` | build a string piece by piece ([details](#std-str)) |
| `Equatable`, `Hashable`, `Printable`, `Comparable`, `Iterable[T]`, `Iterator[T]`, `Sendable` | standard interfaces ([details](#interfaces), [Sendable](#threads)) |
| `array.generate(count, make)` | an array of `count` cells, cell `k` being `make(k)` |
| `str.from_bytes(data)` | a string made of UTF-8 bytes (`str!`) |
| `str.from_chars(chars)` | a string made of characters |
| `float.from_bits(n)` | a float made of its 64 bits |

The methods of the basic types are described in [str and StrBuilder](#std-str) and [Arrays and dictionaries](#std-collections).

@page std-str | Standard library | str and StrBuilder

# str and StrBuilder

## str

A `str` is **immutable** UTF-8 text. Positions and lengths are in **bytes**.

| Operation | Result |
|---|---|
| `s.len` | length in bytes |
| `s[i]` | byte `i` (`byte`); panics out of bounds |
| `s[a..b]`, `s[a..]`, `s[..b]` | slice of bytes; panics out of bounds or in the middle of a character |
| `a + b` | concatenation |
| `s * n` | `s` repeated `n` times |
| `s.find(part) -> int?` | position of the first occurrence |
| `s.contains(part) -> bool` | `part` appears in `s` |
| `s.starts_with(prefix)`, `s.ends_with(suffix)` | `bool` |
| `s.trim()` | without the ASCII spaces at the start and the end |
| `s.replace(old, new)` | every occurrence replaced |
| `s.split(separator) -> str[]` | `"a,b,,c".split(",")` gives `["a", "b", "", "c"]` |
| `separator.join(parts)` | `", ".join(["a", "b"])` gives `"a, b"` |
| `s.lines() -> str[]` | splits on `\n` and `\r\n` |
| `s.lower()`, `s.upper()` | lower case, upper case, Unicode |
| `s.to_int() -> int!`, `s.to_float() -> float!` | conversion; `ParseError` if the text does not fit |
| `s.chars() -> char[]` | the characters; `s.chars().len` counts them |
| `str.from_chars(cs) -> str` | the reverse: a string made of characters |
| `s.bytes() -> byte[]` | the bytes |
| `str.from_bytes(b) -> str!` | the reverse; `ParseError` if it is not valid UTF-8 |
| `<`, `<=`, `>`, `>=` | byte by byte order (`"Z" < "a"`) |

- `to_int` accepts a sign then decimal digits, without spaces or `_`. `to_float` accepts `1.5`, `.5`, `1e-3`, but neither `inf` nor `nan`.
- A string is not looped over directly with `for`: `for (c in s.chars())` or `for (b in s.bytes())`, both without a copy.

## StrBuilder

```mfox run
import io;

def main() {
    b := StrBuilder();                     // or StrBuilder.with_capacity(256)
    b.add("x = ");
    b.add(42);                             // everything str(x) accepts
    b.add_line("");                        // add, then a line break
    n := b.len;                            // in bytes
    text := str(b);                        // the string built; b can still be used
    b.clear();                             // empties it, keeping the memory
    io.write(text);
    io.print(f"{n} bytes, then {b.len}");
}
```

```out
x = 42
7 bytes, then 0
```

- A `StrBuilder` is `Printable`: pass it as it is to `f"{b}"`, `other.add(b)` or `w.print(b)`.
- `b.add(x)` writes numbers directly, without an intermediate string.

@page std-collections | Standard library | Arrays and dictionaries

# Arrays and dictionaries

## Arrays: T[]

| Operation | Result |
|---|---|
| `t.len` | number of cells |
| `t[i]`, `t[i] = x` | read, write; panics out of bounds |
| `t[a..b]`, `t[a..]`, `t[..b]` | slice (a copy) |
| `t.push(x)` | adds at the end |
| `t.pop() -> T` | removes and returns the last cell; panics if empty |
| `t.insert(index, value)` | inserts at position `index` (from 0 to `len`) |
| `t.remove(i) -> T` | removes cell `i`, keeping the order |
| `t.clear()` | empties the array |
| `t.extend(other)` | adds the cells of `other` |
| `t.sort(less)` | stable sort; `less(a, b)` says whether `a` comes before `b` |
| `t.sort()` | ascending sort, if `T` is `Comparable` |
| `t.reverse()` | reverses the order, in place |
| `t.contains(x) -> bool`, `t.find(x) -> int?` | search, with the cells' `==` |
| `t + u` | a new array |
| `[x] * n` | `n` copies of `x` |
| `array.generate(count, make)` | cell `k` is `make(k)` |
| `==`, `!=` | comparison of the contents |

## Fixed arrays: T[n]

| Operation | Result |
|---|---|
| `a.len` | `n`, known when compiling |
| `a[i]`, `a[i] = x` | read, write in the place that holds `a`; panics out of bounds |
| `a[i..j]` | a new `T[]` of some cells |
| `a.to_array() -> T[]` | a `T[]` of the same cells |
| `a.sort()`, `a.sort(less)`, `a.reverse()` | in place, as for a `T[]` |
| `a.contains(x) -> bool`, `a.find(x) -> int?` | search, with the cells' `==` |
| `[x] * n` | `n` copies of `x`; `n` is a constant |
| `==`, `!=` | comparison of the cells |

## Dictionaries: {K: V}

| Operation | Result |
|---|---|
| `d[k]` | the value; panics if the key is missing (the message shows it) |
| `d[k] = v` | adds or replaces |
| `d.get(k) -> V?` | the value, or `null` |
| `d.contains(k) -> bool` | the key is present |
| `d.remove(k) -> bool` | removes; `true` if the key was there |
| `d.len` | number of keys |
| `d.keys() -> K[]` | the keys, in insertion order |
| `d.clear()` | removes every key, for everyone who holds the dictionary (`d = {}` only changes `d`) |
| `for (k, v in d)` | loop in insertion order |
| `==`, `!=` | same contents, regardless of order |

An empty literal needs a type: `d: {str: int} = {};`.

@page std-io | Standard library | io

# io

`import io;`

## Terminal and whole files

| Function | Role |
|---|---|
| `io.print(value)` | writes `value` (everything `str(x)` accepts, except a `T?` or a `T!`) then a line break on standard output |
| `io.write(value)` | writes `value` without a line break |
| `io.eprint(value)` | writes `value` on standard error |
| `io.read_line() -> str?!` | a line of standard input, `null` at the end; an error if it is not valid UTF-8, or longer than 1 MiB (see below) |
| `io.read_file(path) -> str!` | the whole file, checked |
| `io.read_bytes(path) -> byte[]!` | all the bytes, unchecked |
| `io.write_file(path, text) -> Null!` | creates or replaces the file |
| `io.write_bytes(path, data) -> Null!` | creates or replaces, with bytes |
| `io.append_file(path, text) -> Null!` | adds at the end (creates it if needed) |

## Open files: io.Reader and io.Writer

| Function or method | Role |
|---|---|
| `io.open_read(path) -> io.Reader!` | opens for reading (a folder is refused) |
| `io.open_write(path) -> io.Writer!` | creates or empties the file |
| `io.open_append(path) -> io.Writer!` | writes at the end (creates it if needed) |
| `for (line in r)` | each line, without its line break, as a `str!`: a badly encoded line gives its error and the loop goes on; a read error is given once, then the loop stops |
| `r.read_line() -> str?!` | a line, `null` at the end; on a pipe or a device, an error past 1 MiB (see below) |
| `r.read_all() -> str!` | all the rest |
| `r.read_bytes(limit) -> byte[]?!` | at most `limit` bytes; `null` at the end |
| `w.write_bytes(data)` | writes bytes as they are |
| `w.write(x)`, `w.print(x)` | writes `x` (everything `str(x)` accepts), without or with a line break |
| `w.flush() -> Null!` | empties the buffer; returns the first write error |
| `r.close()`, `w.close() -> Null!` | closes; returns the first error |
| `io.stdin()`, `io.stdout()`, `io.stderr()` | the standard streams as a `Reader` and `Writer` |

- **Automatic close** when the last reference disappears. If it fails, the program panics, showing the line where the file was opened.
- **Write errors**: `write` and `print` return nothing; the first error is kept and returned by `flush()` or `close()`.
- Using a closed file panics; closing twice does nothing.
- **Long lines**: read by lines from something that is not a regular file (a pipe, a terminal, a device such as `/dev/zero`, standard input when it is one), a line is at most **1 MiB** (1 048 576 bytes, without its line break). Past it, the error `path: line longer than 1 MiB` (`stdin: …` for `io.read_line()`), of kind `Other`, which every read that follows returns too: the rest of the line is never taken as a line. A regular file is not limited, nor are `read_all` and `io.read_file`.
- `io.stdout()` is for writing a function that writes either to the screen or to a file: `def report(w: io.Writer)`.

## Errors

`io.FileError`: fields `path`, `kind` (`io.FileProblem.NotFound`, `PermissionDenied`, `AlreadyExists`, `NotADirectory`, `IsADirectory`, `NotEmpty`, `InvalidUtf8`, `Other`) and `line: int?` (the line of a badly encoded text, otherwise `null`). `io.FileProblem` is an **open** enumeration: a `match` on it always has an `else`.

- An `io.Reader` is not an `Iterable[str]`: its lines can fail. A function that wants lines takes an `io.Reader`, or the whole text (`(try r.read_all()).lines()`).

@page std-os | Standard library | os

# os

`import os;`

| Function | Role |
|---|---|
| `os.exists(path) -> bool` | the file or folder exists |
| `os.is_dir(path)`, `os.is_file(path)` | `bool` |
| `os.list_dir(path) -> str[]!` | the names, sorted (without `.` and `..`) |
| `os.make_dir(path) -> Null!` | creates the folder and its parents; nothing if already there |
| `os.remove(path) -> Null!` | removes a file or an empty folder (`NotEmpty` otherwise) |
| `os.rename(from, to) -> Null!` | renames or moves; **replaces** the destination |
| `os.args() -> str[]` | the program's arguments (`[0]`: its name); an invalid byte becomes `'\u{fffd}'` |
| `os.get_env(name) -> str?` | environment variable; an invalid byte becomes `'\u{fffd}'` |
| `os.real_path(path) -> str!` | absolute path, without `.`, `..` or links; `FileError` if it does not exist |
| `os.temp_dir() -> str` | temporary folder |
| `os.make_temp_dir() -> str!` | creates a private temporary folder |
| `os.run(command) -> int!` | runs `command[0]` (without a shell) and returns its exit code; the program inherits only standard input, output and error, never the files and connections your program has open |
| `os.run_as(program, command) -> int!` | the same, `command[0]` becomes the name seen by the program |

- **Saving a file safely**: write `config.tmp`, then `os.rename("config.tmp", "config")`. If the program stops in the middle, the old file stays intact.
- `os.rename` to another disk fails (it does not copy).
- Errors are `io.FileError` values (and `os.RunError` for `run`).

@page std-math | Standard library | math

# math

`import math;`

| Function | Role |
|---|---|
| `math.max(a, b)`, `math.min(a, b)` | for `int`, `float` and `Comparable` types; on a tie, the first |
| `math.clamp(x, low, high)` | `x` brought back between `low` and `high`, for three `int` or three `float`; panics if `low > high` or if a bound is NaN; a NaN `x` gives NaN |
| `math.abs(x)` | `int` or `float` |
| `math.floor(x)`, `math.ceil(x)`, `math.round(x)` | rounding of a `float` **to an `int`**; `round(2.5)` gives `3` |
| `math.sqrt`, `math.pow`, `math.exp`, `math.log`, `math.log10` | `float` |
| `math.sin`, `math.cos`, `math.tan`, `math.atan2`, `math.hypot` | `float` |
| `math.is_nan(x)` | `x` is NaN |
| `math.is_close(a, b)` | equal up to a tiny difference |
| `math.PI`, `math.E`, `math.INF`, `math.NAN` | constants |
| `math.INT_MIN`, `math.INT_MAX` | bounds of an `int` |

`math.clamp` is not a drop-in replacement for `math.max(low, math.min(x, high))`: when `low > high`, the old form quietly returns `low`, while `clamp` panics. This happens with a computed bound, for example a scroll position in a list shorter than the screen, `math.clamp(scroll, 0, count - visible)`. Keep the bounds in order: `math.clamp(scroll, 0, math.max(0, count - visible))`.

```mfox run
import io;
import math;

def main() {
    io.print(math.round(2.5));
    io.print(math.round(-2.5));
    io.print(math.max(3, 9));
    io.print(math.max("pear", "apple"));
    io.print(f"{math.sqrt(2.0):.4}");
    io.print(0.1 + 0.2 == 0.3);
    io.print(math.is_close(0.1 + 0.2, 0.3));
}
```

```out
3
-3
9
pear
1.4142
false
true
```

- `floor`, `ceil` and `round` panic on NaN or on a number too large for an `int`.
- On floats, `max` and `min` ignore a NaN.
- These functions exist for each type: they cannot be used as values (`f := math.max` is refused; write `def(a: int, b: int) => math.max(a, b)`).

@page std-time | Standard library | time

# time

`import time;` Durations are in **seconds** (`float`).

| Function | Role |
|---|---|
| `time.now() -> float` | seconds since January 1st, 1970 |
| `time.elapsed() -> float` | seconds since the program started (monotonic clock) |
| `time.sleep(seconds)` | waits; 0 or less returns at once |

```mfox check
import io;
import time;

def work() {
    total := 0;
    for (k := 0; k < 1000; k += 1) total += k;
}

def main() {
    start := time.elapsed();
    work();
    io.print(f"{time.elapsed() - start:.3} s");
    time.sleep(0.5);
}
```

Dates (calendar, time zones) will come later.

@page std-random | Standard library | random

# random

`import random;`

| Function | Role |
|---|---|
| `random.int_between(low, high) -> int` | an integer from `low` to `high`, **both included** |
| `random.float_between(low, high) -> float` | a number from `low` to `high` (`high` never reached) |
| `random.chance(probability) -> bool` | true with this probability (between 0 and 1) |
| `random.choice(items)` | an element at random; panics if `items` is empty |
| `random.shuffle(items)` | shuffles in place |
| `random.seed(value)` | replays exactly the same draws |

```mfox run
import io;
import random;

def main() {
    random.seed(42);
    a := random.int_between(1, 6);
    random.seed(42);
    b := random.int_between(1, 6);
    io.print(a == b);                    // same seed, same draw
    die := random.int_between(1, 6);
    io.print(die >= 1 && die <= 6);
}
```

```out
true
true
```

- **Promise**: after `random.seed(value)`, the draws are the same from one version of mfox to the next. A game world generated from a seed stays identical.
- Reversed bounds or a probability outside [0, 1] panic: they are bugs.
- ⚠️ This generator is **not** meant for security (passwords, tokens).

@page std-json | Standard library | json

# json

`import json;` Reads a JSON text into a tree of values, and writes it; converts the objects of a `json.Serializable` class to JSON and back.

```mfox run
import io;
import json;

def main() -> Null! {
    text := """
        {
          "name": "Zoé",
          "server": {"host": "localhost", "port": 8080},
          "scores": [12, 7.5, 9007199254740993]
        }
        """;
    cfg := try json.parse(text);
    port := cfg.get("server")?.get("port")?.as_int() ?? 80;
    io.print(f"port {port}, name {cfg.get("name")?.as_str() ?? "?"}");

    for (k in 0..3) {
        match (cfg.get("scores")?.at(k) ?? json.JNull()) {
            is json.JInt => io.print(f"  exact integer {k}");
            is json.JFloat => io.print(f"  floating-point number {k}");
            is json.JNull, is json.JBool, is json.JStr, is json.JArr, is json.JObj => io.print("  other");
        }
    }

    out := json.JObj({"ok": json.JBool(true), "total": json.JInt(3)});
    io.print(json.write(out));
    io.print(json.pretty(out));

    r := json.parse("{\"a\": 1, \"a\": 2}");
    if (r is json.JsonError) io.print(f"refused: {r.message}");
}
```

```out
port 8080, name Zoé
  exact integer 0
  floating-point number 1
  exact integer 2
{"ok":true,"total":3}
{
  "ok": true,
  "total": 3
}
refused: duplicate key "a" (line 1, column 10)
```

## The values

`json.Json` is a `sealed` class; a `match` on its subclasses checks that no case is forgotten.

| Class | Contents |
|---|---|
| `JNull()` | `null` |
| `JBool(value)` | `true`, `false` |
| `JInt(value)` | a number written without `.` or exponent, that fits in an `int` |
| `JFloat(value)` | any other number: `1.0`, `1e3`, an integer too large for an `int` |
| `JStr(value)` | a string |
| `JArr(items)` | an array, `items: Json[]` |
| `JObj(fields)` | an object, `fields: {str: Json}`; the keys keep their order |

- `Json` is `Printable` (`f"{v}"` gives the compact form) and `Equatable`: equality is deep, regardless of the order of the keys, and `JInt(1)` is not equal to `JFloat(1.0)`.
- `JArr` and `JObj` can be changed (`items.push(…)`, `fields["k"] = …`).
- These classes cannot be extended outside `json`: to add data to a value, keep it in a field of your own class.

## Reading and writing

| Function | Role |
|---|---|
| `json.parse(text) -> Json!` | one value, with blanks around it; a leading BOM is skipped |
| `json.write(value) -> str` | compact form |
| `json.pretty(value) -> str` | form indented by 2 spaces, keys in their order |

`json.parse` refuses, with a `json.JsonError` (a subclass of `ParseError`, fields `line` and `column`, columns in characters from 1):

- a duplicate key (`duplicate key "port"`): two readers that would not keep the same value are a known security hole;
- more than 512 levels of nesting;
- invalid UTF-8, a lone surrogate (`\ud800`), a number too large for a `float`.

`json.write` and `json.pretty` **panic** on a program bug: a NaN or infinite `float`, more than 512 levels (an array that contains itself).

⚠️ An integer too large for an `int` (`18446744073709551615`) becomes a `JFloat`, so it is rounded.

## Objects and JSON: json.Serializable

A class that implements `json.Serializable` converts to JSON and back, with no code to write: the compiler writes the conversion from the fields.

```mfox run
import io;
import json;

enum Team { Red, Blue }

sealed class Item(json.Serializable) {}
class Sword(Item) { damage: int = 3; }
class Potion(Item) { heal: int = 10; }

class Hero(json.Serializable) {
    name: str;
    level: int = 1;
    team: Team = Team.Red;
    bag: Item[] = [];
    def __init__(self, name: str) { self.name = name; }
}

def main() -> Null! {
    h := Hero("Zoé");
    h.bag = [Sword(), Potion()];
    text := json.pretty(json.encode(h));
    io.print(text);

    back := try json.decode[Hero](try json.parse(text));
    io.print(f"{back.name}, level {back.level}, {back.bag.len} items");

    r := json.decode[Hero](try json.parse("{\"name\": \"Max\", \"level\": \"high\"}"));
    if (r is json.DecodeError) io.print(f"refused at {r.path}: {r.message}");
}
```

```out
{
  "name": "Zoé",
  "level": 1,
  "team": "Red",
  "bag": [
    {
      "type": "Sword",
      "damage": 3
    },
    {
      "type": "Potion",
      "heal": 10
    }
  ]
}
Zoé, level 1, 2 items
refused at level: level: expected an int, found a string
```

| Function | Role |
|---|---|
| `json.encode(value) -> Json` | an object, one key per field |
| `json.decode[T](value) -> T!` | the object that `value` describes; error: `json.DecodeError` |

- **Fields**: all of them, `_x` and `__x` included, under their written names. Converted: `int`, `float`, `bool`, `str`; `byte` as a number; `char` as a one-character string; an enumeration by the **name** of its value; `T?` (`null`); `T[]`; `{str: V}`; a named tuple (an object); another `Serializable` class; a `json.Json`, **as it is** (free data in a save). A generic class is checked for each of its instances. An `i32`, `u32` or `f32` field is refused for now: use `float` or `int`.
- **Refused at compile time**, with a note: a function, an interface, a class that is not `Serializable`, `{int: V}` (JSON keys are strings), a subclass of `json.Json` such as `JObj` (use `json.Json`).
- **Reading** does not call `__init__`: the object gets the default values of its fields, then the values of the JSON. A missing field takes its default value; without one, it is an error. A key the class does not have is an error. The `DecodeError` says where, in its field `path` and at the start of its message: `bag[1].heal: expected an int, found a string`.
- **Sealed classes**: in a field whose type is a sealed class, the object gets the key `"type"`, the name of its class, which chooses the class when reading. For a class that is not sealed, the value must be of that exact class: a subclass panics, with the advice to make the class `sealed`.
- **An object is written once**: JSON has no references. A cycle, or the same object reached by two paths, panics: `json.encode: the same object is at units[0].ally and units[2].ally; JSON cannot keep sharing`. To share an object, save an id (a name, a number) and link the objects again after reading.

## Reading helpers

They return `null` when the value is not of the requested kind, so you can chain them with `?.` and end with `??`:

| Method | Gives a value for |
|---|---|
| `v.get(key) -> Json?` | a `JObj` that has this key |
| `v.at(index) -> Json?` | a `JArr`, `index` within bounds |
| `v.as_str() -> str?` | a `JStr` |
| `v.as_int() -> int?` | a `JInt` only: `8080.0` gives `null` (no hidden truncation) |
| `v.as_float() -> float?` | a `JFloat` or a `JInt` |
| `v.as_bool() -> bool?` | a `JBool` |

```mfox run
import io;
import json;

def main() -> Null! {
    cfg := try json.parse("{\"server\": {\"host\": \"localhost\"}}");
    port := cfg.get("server")?.get("port")?.as_int() ?? 8080;
    io.print(port);
}
```

```out
8080
```

@page std-net | Standard library | net

# net

`import net;` TCP connections: a client connects with `net.connect`, a server listens with `net.listen`, then `serve` handles each connection in a thread of its own (see [Threads and channels](#threads)).

This program is both a server, which doubles the numbers it is sent, and its client, started in another thread:

```mfox run
import io;
import net;
import thread;

def client(server: net.Listener, port: int) -> Null! {
    c := try net.connect("localhost", port);
    c.set_timeout(5.0);
    for (n in ["4", "21"]) {
        c.print(n);                          // buffered, sent before the read
        io.print(f"{n} -> {try c.read_line() ?? "?"}");
    }
    try c.close();
    server.close();                          // serve returns
}

def main() {
    server := net.listen("localhost", 0) catch panic;   // port 0: chosen by the system
    port := server.port();
    t := thread.start(def() -> Null! { try client(server, port); });
    server.serve(def(c: net.Conn) -> Null! {
        c.set_timeout(10.0);                 // a silent client does not keep its thread
        for (line in c) {
            l := try line;                   // each line can be an error
            n := try l.to_int();
            c.print(n * 2);
        }
    });
    t.join() catch panic;
    io.print("server stopped");
}
```

```out
4 -> 8
21 -> 42
server stopped
```

## Connecting and listening

| Function | Role |
|---|---|
| `net.connect(host, port) -> net.Conn!` | connects to a name or an IPv4 or IPv6 address: the first of its addresses that accepts, within 30 seconds at most |
| `net.listen(host, port) -> net.Listener!` | listens on `host` and `port` |
| `l.port() -> int` | the port listened on (the one chosen by the system for port `0`) |
| `l.serve(def(c: net.Conn) { … })` | runs the lambda for each connection, each in its own thread; returns when the server is closed and all its connections are over |
| `l.close()` | stops the server: a new connection is refused at once, the open ones go on |

The host of `listen` is always written out, so that a server is never open to the network unless you wrote it:

| Host | Who can connect |
|---|---|
| `"localhost"` | this computer only (`127.0.0.1` and `::1`, on the same port) |
| `"0.0.0.0"` | the whole network, over IPv4 |
| `"::"` | the whole network |

The lambda of `serve` follows the rules of `thread.start`: each capture is `Sendable` and copied **for each connection**, and a global variable is refused. A `net.Listener` is `Sendable`: its copy is the same server, so it can be closed from another thread. A `net.Conn` is not: it stays in its thread (to write to it from another thread: `c.split()`, below).

## Reading and writing

A `net.Conn` is read like an `io.Reader` and written like an `io.Writer`:

| Method | Role |
|---|---|
| `for (line in c)` | its lines, until the other side closes, as `str!` values (see [Files](#files)) |
| `c.read_line() -> str?!` | a line, without its `\n` (or `\r\n`), of at most 1 MiB; `null` when the other side has closed |
| `c.read_all() -> str!` | all the rest, until it closes |
| `c.read_bytes(limit) -> byte[]?!` | at most `limit` bytes, as soon as some arrive; `null` at the end |
| `c.write(x)`, `c.print(x)` | writes `x` (with a `\n` for `print`) into the buffer |
| `c.write_bytes(data)` | writes bytes as they are (a `readonly byte[]`) |
| `c.flush() -> Null!` | sends the buffer |
| `c.set_timeout(seconds)` | each read and each write waits at most this long, then fails with `timed out`; `0` (the default): no limit |
| `c.remote() -> str` | the address of the other side: `"1.2.3.4:5678"`, `"[::1]:5678"` |
| `c.close() -> Null!` | sends the buffer, closes, and returns the kept error; a second `close` does nothing |

- The write buffer is sent **before each read**: a question written then an answer read work without `flush`.
- Text is a `str`, binary data a `byte[]`: a `str` is always valid UTF-8, and a badly encoded line gives an error for that line (`1.2.3.4:5678: line 12: invalid UTF-8 at byte 5`), without touching the connection.
- A line is at most **1 MiB** (1 048 576 bytes, without its line break): past it, `read_line`, `for (line in c)` and those of a `ConnReader` give the error `1.2.3.4:5678: line longer than 1 MiB` without waiting for the end of the line. It is kept like a timeout: the connection is not read any further, the reads that follow return the same error, and `close` (or `serve`) closes it. `read_all` and `read_bytes` are not limited.
- ⚠️ There is no default timeout. A server should always call `c.set_timeout(…)`: without it, a client that says nothing keeps its thread forever.

## Pushing to a client

A connection's thread waits on `for (line in c)`: alone, it cannot send a message the client did not ask for. `c.split()` cuts the connection in two: a `net.ConnReader`, which stays in the thread, and a `net.ConnWriter`, which is `Sendable` and can go to another thread (through a channel, or into a `Shared`). Here another thread sends news to a client that writes nothing:

```mfox run
import io;
import net;
import thread;

def client(server: net.Listener) -> Null! {
    c := try net.connect("localhost", server.port());
    for (line in c) io.print("client got: " + (try line));   // it writes nothing
    try c.close();
    server.close();
}

def main() {
    server := net.listen("localhost", 0) catch panic;
    writers := thread.Channel[net.ConnWriter](1);
    pusher := thread.start(def() -> Null! {         // another thread writes to the client
        if (w := writers.receive()) {
            for (n in [1, 2, 3]) {
                w.print(f"news {n}");
                try w.flush();
            }
            try w.close();                          // the client reads the end
        }
    });
    t := thread.start(def() -> Null! { try client(server); });
    server.serve(def(c: net.Conn) -> Null! {
        c.set_timeout(10.0);
        reader, writer := c.split();
        writers.send(writer);                       // the writer goes to another thread
        for (line in reader) io.print("server read: " + (try line));   // the reader stays here
    });
    pusher.join() catch panic;
    t.join() catch panic;
}
```

```out
client got: news 1
client got: news 2
client got: news 3
```

| Method | Role |
|---|---|
| `c.split() -> (reader: net.ConnReader, writer: net.ConnWriter)` | sends what was written to `c`, then gives its two halves; `c` is then read and written only through them (otherwise a panic: `c.print: the connection to 1.2.3.4:5678 was split: write with its ConnWriter`) |
| `r.read_line()`, `r.read_all()`, `r.read_bytes(limit)`, `for (line in r)`, `r.remote()` | as on the `net.Conn` |
| `w.write(x)`, `w.print(x)`, `w.write_bytes(data)`, `w.flush() -> Null!`, `w.remote()` | as on the `net.Conn`, with a buffer of its own; its copies are the same writer, and one write at a time goes through: a message is never cut by another thread's |
| `w.close() -> Null!` | sends the buffer and ends the writing side only: the client reads the end, and can still write to the reader |

- The `net.Conn` stays the owner of the connection: `c.close()`, or the end of the lambda of `serve`, closes both halves. `c.set_timeout(…)` applies to both.
- Once the connection is closed, the writer's writes fail: `w.flush()` returns `1.2.3.4:5678: the connection is closed`. A server that keeps writers removes the one whose `flush` fails.
- An error of the writer never read is written on stderr for a connection of `serve` (`net: 1.2.3.4:5678: the connection is closed`), and panics for one of `net.connect`, when its last copy is freed.
- A `net.ConnReader` is not `Sendable`, and neither half is created directly.

## Errors

The first error of a connection (read, write, timeout, the other side cutting off) is **kept**: `for (line in c)` stops there, the reads that follow return it, and `close()` returns it if it was never read. What happens next depends on who owns the connection:

- **A `net.Conn` from `net.connect`** belongs to the program. An error never read **panics** when it is freed, at the place of the `connect`:

  ```
  prog.mfox:12:10: panic: this connection had an error that was never read (read it with close): [::1]:41234: timed out
  ```

- **A `net.Conn` from `serve`** belongs to `serve`, which closes it when the lambda is done. The lambda can return `Null!` to use `try`. An error never read, or returned by the lambda, is **written on stderr** with the client's address, then the server goes on: a client never brings the server down.

  ```
  net: 127.0.0.1:41236: timed out
  net: 127.0.0.1:41240: the peer closed the connection
  net: 127.0.0.1:41244: "x" is not an int
  ```

A **panic** in the lambda is still a program bug: as in any thread, it stops the whole program, naming the place of the `serve`.

The errors of `connect` and `listen` are ordinary `Error` values: `localhost:1: connection refused`, `address already in use`, a port outside `0` to `65535`, an empty host.

Planned for later: UDP, signals (stopping a server cleanly with Ctrl+C), kinds of network errors to test with `is`, limits for a server (number of connections).

@page std-term | Standard library | term

# term

The terminal: is the program in one, its size, clearing it and moving the cursor, colors, and the keys one at a time (arrows, Enter…), for menus and small games. A menu:

```mfox check
import io;
import term;

// Up and Down move the selection, Enter chooses, Escape or q leaves.
def show(items: str[], at: int) {
    term.clear();
    io.print("Choose a drink (arrows, Enter; q to quit)");
    for (i, item in items) {
        if (i == at) io.print(term.colored("> " + item, term.Color.Green));
        else io.print("  " + item);
    }
}

def main() -> Null! {
    if (!term.is_terminal()) {
        io.eprint("menu: run it in a terminal");
        return;
    }
    items := ["coffee", "tea", "water"];
    at := 0;
    while (true) {
        show(items, at);
        k := try term.read_key();
        match (k.key) {
            term.Key.Up => at = (at + items.len - 1) % items.len;
            term.Key.Down => at = (at + 1) % items.len;
            term.Key.Enter => {
                io.print("you chose " + items[at]);
                return;
            }
            term.Key.Escape => return;
            else => {
                if (k.character == 'q') return;
            }
        }
    }
}
```

| Function | Role |
|---|---|
| `term.is_terminal() -> bool` | `true` only when the input and the output are both a terminal (not a file, not a pipe); never an error. `false` under `mfox test` |
| `term.size() -> (columns: int, rows: int)` | the size of the terminal |
| `term.clear()` | clears the screen and puts the cursor at the top left |
| `term.move_to(column, row)` | puts the cursor there; `(0, 0)` is the top left, the last column is `columns - 1` |
| `term.colored(text, color) -> str` | `text` in the color, then the color put back |
| `term.read_key() -> term.KeyPress!` | waits for a key, without echo and without waiting for Enter |

- **Outside a terminal.** `size()`, `clear()` and `move_to()` panic when the output is not a terminal: `term.clear: the output is not a terminal (check term.is_terminal())`. `read_key()` returns an error when the input is not a terminal, and works when only the output is redirected. `colored()` always gives the text with its codes: check `is_terminal()` before using it, so that a file or a pipe gets plain text:

  ```mfox run
import io;
import term;

def main() {
    if (term.is_terminal()) io.print(term.colored("in a terminal", term.Color.Green));
    else io.print("not in a terminal: plain text");
}
  ```

  ```out
not in a terminal: plain text
  ```

- **Colors**: `term.Color` is `Black`, `Red`, `Green`, `Yellow`, `Blue`, `Magenta`, `Cyan`, `White`. It is an **open** enumeration: a `match` on it needs an `else`.
- **Keys**: a `term.KeyPress` has a `key` (a `term.Key`) and a `character` (a `char?`): the character for `Key.Char` (`'a'`, `'é'`), `null` for the other keys. `term.Key` is `Char`, `Up`, `Down`, `Left`, `Right`, `Enter`, `Escape`, `Backspace`, `Tab`, `Delete`, `Home`, `End`, `PageUp`, `PageDown`, and `Other` for a key that `read_key` does not name (F1, Insert, Ctrl or Alt with a letter, an arrow with Ctrl…). It is open too: a later version may name keys that `Other` gives today.
- **The terminal is never left broken.** `read_key` puts the terminal in raw mode for one read only, then puts it back as it was. It is put back too when the program stops during the read: a panic (in any thread), Ctrl+C, `kill`. Ctrl+Z puts it back while the program is stopped. Ctrl+C still stops the program during a read.
- What was written to the output is sent before `read_key` waits, so a prompt written with `io.write` is shown.
- At the end of input (the terminal closed), `read_key` returns an error.

@page tools | Tools | The mfox command

# The mfox command

| Command | Role |
|---|---|
| `mfox run f.mfox` | compiles and runs (`-- a b` passes arguments to the program) |
| `mfox build f.mfox` | produces an executable (`-o name` to name it) |
| `mfox check f.mfox` | checks without producing anything; counts the names that break the naming conventions (notices, below) |
| `mfox test [folder or file]` | runs the tests of the `_test.mfox` files (see [Tests](#testing)) |
| `mfox fmt [folder or file]` | lays out the code again: spaces, indentation, line breaks (see [Formatting](#fmt)); `--check` rewrites nothing; `mfox fmt -` reads the standard input and writes the standard output |
| `mfox doc [topic]` | opens this documentation: `mfox doc json`, `mfox doc threads`, `mfox doc catch panic` (search); `--list` gives the pages, `--url` prints the address; `--lang fr` for the French version |
| `mfox --version` | the version |
| `mfox <command> --help` | the usage and the options of a command (`mfox --help`, `mfox help`: all the commands) |

| Option | Role |
|---|---|
| `--strict` | warnings become errors |
| `--root <folder>` | root of the project for imports |
| `--emit-ll` | keeps the LLVM code produced |
| `--errors` (with `check`) | the list of possible errors of each function |
| `--json` (with `check` or `test`) | diagnostics, error lists and test results in JSON Lines, for tools |
| `--notices` (with `check`) | shows each notice (the naming conventions, see below), not only their count |
| `--allow-ignored-errors` | prototyping only: ignored errors no longer panic |
| `file.o`, `lib.a`, `-lNAME`, `-LDIR` (with `build`, `run` or `test`) | C to link with the program, in the order given (see [Calling C](#ref-ffi)); with `run`, before `--` |

## Notices

`mfox check` also reads the names. A name that breaks the naming conventions gets a **notice**, a third level below the warning:

- `PascalCase` for the classes, the enumerations, the interfaces, the type aliases (`type Vec = …`) and the type parameters (`[T]`);
- `snake_case` for the functions, the methods, the variables, the parameters and the fields;
- `UPPER_CASE` for the constants. A global variable may be in `UPPER_CASE` too, when its type is `readonly`: `PRIMES: readonly int[] = [2, 3, 5, 7];` is a table that a `const` cannot hold. Without `readonly`, the notice gives both ways out: `'PRIMES' is in UPPER_CASE but its type int[] is not readonly: write 'readonly int[]', or name it in snake_case`.

```mfox check
import io;

const limit: int = 3;

class player {
    name: str;
    def __init__(self, name: str) { self.name = name; }
}

def main() {
    for (turnCount := 0; turnCount < limit; turnCount += 1) io.print(player("Ada").name);
}
```

By default, `mfox check` gives only their count; `--notices` shows them one by one:

```console
$ mfox check game.mfox
3 notices (mfox check --notices to list them)
$ mfox check game.mfox --notices
notice: constants are written in UPPER_CASE: 'limit'
 --> game.mfox:3:7
  |
3 | const limit: int = 3;
  |       ^^^^^ write 'LIMIT'
notice: classes are written in PascalCase: 'player'
 --> game.mfox:5:7
  |
5 | class player {
  |       ^^^^^^ write 'Player'
notice: variables are written in snake_case: 'turnCount'
  --> game.mfox:11:10
   |
11 |     for (turnCount := 0; turnCount < limit; turnCount += 1) io.print(player("Ada").name);
   |          ^^^^^^^^^ write 'turn_count'
```

- A notice is never an error, even with `--strict`: the exit code does not change. Only `mfox check` gives them, never `build`, `run` or `test`.
- One notice per name, at its declaration, never at each use. A method that overrides one of a parent class or of an interface of the project gets none: the notice is on the parent's.
- Exempt: the names of `extern` functions and of their parameters (they come from C), the names that start with `_`, the values of an enumeration (they have their own rule, which is an error), and the names given with `as` in an import.
- With `--json`, each notice is a line whose `"kind"` is `"notice"`, with the keys of a diagnostic (`"severity"` is `"notice"`). The VS Code extension can show them as hints.

## Environment variables

| Variable | Role |
|---|---|
| `MFOX_LIB` | folder of the standard library |
| `MFOX_CLANG` | the clang to use |
| `MFOX_RUNTIME` | the runtime to link |

## Exit codes of a program

| Code | Meaning |
|---|---|
| what `main` returns | normal end (0 without a return value) |
| 1 | `main` returned an unhandled error |
| 101 | panic |

@page testing | Tools | Tests: mfox test

# Tests: mfox test

`mfox test` runs the tests of a project and shows each failure with its line. A test lives in a file whose name ends with `_test.mfox`, next to the code it tests:

```mfox run
// file: score.mfox
def score(word: str) -> int { return word.len * 10; }
def level() -> int { return 0; }
```

```mfox test
// score_test.mfox
import score;
import testing;

def test_two_letters() -> Null! {
    try testing.equal(score.score("XX"), 20);
}

def test_level() -> Null! {
    try testing.check(score.level() > 0, "the level starts above 0");
}
```

```console
$ mfox test
FAIL score_test.mfox:10: test_level: the level starts above 0
1 passed, 1 failed
```

## Writing a test

- A test is a function `test_…` of a `_test.mfox` file, without parameters, that returns nothing or `Null!`. The other functions of the file are helpers. A test file has no `main`.
- A failure is an **error returned by the test**. The module `testing` gives two checks, which return an error when they fail; the test lets it go up with `try`:

  | Function | Fails with |
  |---|---|
  | `testing.equal(got, expected) -> Null!` | `expected 20, got 10` |
  | `testing.check(condition, message) -> Null!` | the message |

  `equal` takes two values of the same type, comparable with `==` and printable (`int`, `str`, enumerations, arrays…). A `float` is not `Equatable` (NaN equals nothing): write `try testing.check(math.is_close(x, 0.3), "…")`.
- The line shown is that of the `try` in the test that let the error go up, or of the `return` that returned it: `return Error("…")` works too, and so does `try` on any function that returns a `T!`.
- Each test runs in a **process of its own**: a panic ends that test only, and is shown at the place of the panic (`FAIL score.mfox:2: test_x: panic: index 5 out of bounds (length 2)`). Tests do not share their state: what one test changes, the next does not see.
- Stopping `mfox test` (Ctrl-C, `kill`, an editor or a CI job that cancels it) also stops the test running: no test process is left behind.

## Running the tests

| Command | Runs |
|---|---|
| `mfox test` | every `_test.mfox` file of the current folder and its subfolders (not the hidden ones) |
| `mfox test game` | those of the folder `game` |
| `mfox test score_test.mfox` | one file |
| `mfox test --only level` | only the tests whose name contains `level` |

Hidden folders (their name starts with `.`) are never searched, and that is the only way to leave a folder out: a backup copy of your code goes in a hidden folder, such as `.backup/`, so that `mfox test` does not run its tests.

`--only <text>` keeps the tests whose name contains the text (capitals count); repeated, it keeps those that contain one of the texts (`--only level --only score`). A file without such a test is not compiled. When no test matches, it is an error, with the code 2:

```
error: no test matches --only 'levl' (23 tests in 5 files)
```

`--jobs <n>` runs `n` test files at the same time, each one in a process of its own (`--jobs 0`: one per processor; the default is 1). The tests of a file still run one after the other. The output is the same as with `--jobs 1`, in the same order: the output of each file is kept until the files before it are written. Use it when the tests of different files do not share a file or a port.

The imports of a test file are searched from its folder, as with `mfox run`; `--root <folder>` chooses another root. `--strict` turns warnings into errors.

`--timeout <seconds>` gives each test a limit, such as `--timeout 10` or `--timeout 2.5`. A test that runs longer is stopped and fails, at the line of its name, and the next tests run:

```
FAIL slow_test.mfox:8: test_loop: timed out after 2.5 s (--timeout 2.5)
```

The programs the test started (with `os.run`, and what they start in the background) are stopped with it: nothing is left running. There is no limit by default, nor with `--timeout 0`.

The output gives one line `FAIL file:line: test_name: message` per failure, then the counts. Exit code: **0** if every test passes, **1** if one fails, **2** if a file does not compile or the command line is wrong.

With `--json`, each test gives a JSON line, and errors of compilation are given as with `mfox check --json`:

```
{"kind":"test","file":"score_test.mfox","line":10,"name":"test_level","status":"failed","message":"the level starts above 0"}
```

`status` is `"passed"` or `"failed"`; `line` is that of the failure, or of the test when it passed; `message` is `null` when it passed.

@page fmt | Tools | Formatting: mfox fmt

# Formatting: mfox fmt

`mfox fmt` lays out mfox code again. It changes only the spaces, the indentation and the line breaks: it renames nothing, and the program keeps its meaning.

```console
$ mfox fmt game.mfox        # rewrites the file
$ mfox fmt src/             # the .mfox files of the folder and of its subfolders
$ mfox fmt                  # those of the current folder
$ mfox fmt --check .        # rewrites nothing
$ mfox fmt - < game.mfox    # reads the standard input, writes the standard output
```

- It finds the files as `mfox test` does, in each subfolder except the hidden ones (`.git`, `.backup`…), but it takes all the `.mfox` files, not only the `_test.mfox` ones.
- It names each file it rewrites. A file already laid out is not touched.
- `--check` rewrites nothing: it names each file that would change, and gives the exit code 1 if there is one, 0 otherwise. Use it before a commit, or in continuous integration.
- `mfox fmt -` reads the program on the standard input and writes it laid out on the standard output, without naming anything: this is for editors. With a syntax error, it writes nothing on the standard output, shows the error and gives the exit code 2.
- A file with a syntax error is left as it is: `mfox fmt` shows the error, goes on with the other files, and gives the exit code 2. It reads each file alone, without its imports: a type error does not stop it.
- Before it writes a file, `mfox fmt` checks that its tokens, comments included, are those of the original. Formatting a file a second time changes nothing.

## An example

Before:

```mfox unformatted
import io;
from math import min,max;
def clamp_all(values:int[],low:int,high:int)->int[]
{
    out:int[]=[];
    for(v in values) out.push(max(low,min(v,high)));  // one by one
    return out;
}
def main(){
    t := clamp_all([-5,3,12],0,
        10);
    names := ["Ada","Linus",];
    if (t.len>0)
    {
        io.print(str(t));
    }
    else
    {
        io.print(names[0]);
    }
}
```

After `mfox fmt`:

```mfox run
import io;
from math import max, min;

def clamp_all(values: int[], low: int, high: int) -> int[] {
    out: int[] = [];
    for (v in values) out.push(max(low, min(v, high))); // one by one
    return out;
}

def main() {
    t := clamp_all([-5, 3, 12], 0,
                   10);
    names := [
        "Ada",
        "Linus",
    ];
    if (t.len > 0) {
        io.print(str(t));
    } else {
        io.print(names[0]);
    }
}
```

```out
[0, 3, 10]
```

## The rules

- 4 spaces per level. The `{` of a block ends the line of its `if`, `while`, `for`, `def` or `class`, and `}` and `else` share a line: `} else {`.
- One space around the operators (`a + b`, `x := 1`, `-> int`, `=>`), after `,`, `:` and `;`, and between `if`, `while`, `for` or `match` and its `(`. None inside the brackets, around `.` and `..`, or after a `-`, `!` or `~` before a value (`-x`, `!done`).
- No maximum width: a long line stays on one line. `mfox fmt` never joins two lines, except to bring a `{` back to the line of its header and an `else` back to the line of its `}`.
- A line that continues an expression is aligned just after the bracket opened on a line above. When that bracket ends its line, the contents go 4 spaces further in; so does a line that continues an expression outside any bracket.
- A list, a call or parameters that end with a comma get one element per line, as `names` in the example. Without the final comma, they keep their lines. The values of an enumeration always keep their lines.
- At most one blank line in a row, and none right after a `{` or before a `}`. A blank line separates the declarations of the file that take several lines (a function, a class); the imports, the constants and the one-line functions stay together.
- The comments stay in their place, those at the end of a line included. A comment on its own line takes the indentation of the line that follows it.
- The `import` lines keep their order: it is the order in which the modules set their global variables (see [Modules](#modules)). Only the names of one `from m import b, a` are sorted, as isort does in Python: the names in UPPER_CASE first, then those that start with a capital, then the others, each group in alphabetical order. `from mind import Seen, WOUNDED, Mind, DESPERATE` becomes `from mind import DESPERATE, WOUNDED, Mind, Seen`. A name with `as` is sorted by its own name, not by the new one.

@page performance | Tools | Performance

# Performance

To make a program faster, first find where its time goes. Two Linux tools give the time of each function of an mfox program, built as usual with `mfox build`:

- **callgrind** (part of valgrind) counts the instructions run by each function. It needs no special rights and gives the same numbers on each run, but the program runs about 100 times slower: profile a shorter run.
- **perf** measures the real time, at almost full speed. On Debian it needs a system setting, and it has a few traps.

Start with callgrind.

## The example

A blur over a grid of 1000 × 1000 cells, repeated 1500 times (1.7 s); `./hot 20` repeats it 20 times only:

```mfox run
// hot.mfox
import io;
import os;

class Grid {
    w: int;
    h: int;
    cells: float[] = [];
    def __init__(self, w: int, h: int) {
        self.w = w;
        self.h = h;
        for (k in 0..w * h) self.cells.push(float(k % 7));
    }
    // Each cell takes the mean of its four neighbours.
    def blur(self) {
        next := self.cells.copy();
        for (y in 1..self.h - 1) {
            for (x in 1..self.w - 1) {
                k := y * self.w + x;
                next[k] = (self.cells[k - 1] + self.cells[k + 1] + self.cells[k - self.w] + self.cells[k + self.w]) / 4.0;
            }
        }
        self.cells = next;
    }
    def total(readonly self) -> float {
        s := 0.0;
        for (v in self.cells) s += v;
        return s;
    }
}

// ./hot runs 1500 passes; ./hot 20, only 20 (for callgrind, which is much slower)
def main() {
    passes := 1500;
    args := os.args();
    if (args.len > 1) passes = args[1].to_int() catch 1500;
    g := Grid(1000, 1000);
    for (i in 0..passes) g.blur();
    io.print(f"{g.total():.1}");
}
```

```out
3000020.4
```

```console
$ mfox build hot.mfox
$ ./hot
3000020.4
```

## Names in a profile

| Name | What it is |
|---|---|
| `hot:main`, `hot:Grid.blur` | a function or a method of the module `hot` (the file `hot.mfox`): `module:function`, `module:Class.method` |
| `hot:Grid#free`, `hot:Grid#copy` | written by the compiler for a class: freeing and copying its objects |
| `mfox_retain`, `mfox_release` | the reference counts of the runtime: +1 when a value is kept, −1 when it is let go |
| `mfox_array_copy`, `mfox_array_push`, `mfox_dict_…` | the operations of the runtime on arrays, dictionaries and strings |
| `main` | the entry point in C, which calls `hot:main` |

mfox compiles with optimizations: a small function can be merged into its caller, and its time then counts for the caller. In the example, the constructor `Grid.__init__` is merged into `hot:main`.

## With callgrind

Install valgrind (`sudo apt install valgrind`), then run the program under callgrind, and list its functions:

```console
$ valgrind --tool=callgrind --callgrind-out-file=callgrind.out ./hot 20
$ callgrind_annotate --auto=no callgrind.out
```

Each line gives the instructions counted in the function itself (`Ir`), the most first (paths shortened):

```
856,823,720 (89.34%)  ???:hot:Grid.blur [./hot]
 26,000,186 ( 2.71%)  ???:hot:main [./hot]
 25,002,397 ( 2.61%)  mfox_rt.c:mfox_release [./hot]
 17,731,615 ( 1.85%)  …/memmove-vec-unaligned-erms.S:__memcpy_avx_unaligned_erms [libc.so.6]
 11,000,216 ( 1.15%)  mfox_rt.c:mfox_array_push [./hot]
```

The numbers may change a little from one machine to another, with the version of the C library and of the compiler.

- `--inclusive=yes` counts each function with what it calls: `hot:Grid.blur` then has 92.10 %, and `mfox_array_copy` (the `self.cells.copy()` of each pass) 2.75 %.
- `--tree=caller` shows who calls each function, and how many times. Here, the lines with `<` are the callers of the line with `*`:

  ```
   25,001,051 ( 2.61%)  < ???:hot:main (1,000,004x) [./hot]
        7,187 ( 0.00%)  < ???:hot:Grid.blur (60x) [./hot]
           25 ( 0.00%)  < ???:hot:Grid.total (1x) [./hot]
           25 ( 0.00%)  < ???:os:args (1x) [./hot]
   25,002,397 ( 2.61%)  *  mfox_rt.c:mfox_release [./hot]
  ```

  `mfox_release` is called a million times by `hot:main` (its three other callers count for 0.00 %): by the constructor, merged into `main`, once for each `self.cells.push(…)`.
- `--auto=no` leaves out the source of the runtime, which `callgrind_annotate` prints otherwise.
- kcachegrind (`sudo apt install kcachegrind`) shows the same file in a window: `kcachegrind callgrind.out`.

callgrind counts instructions, not time: work that waits for the memory looks smaller than it is. Here the copy of the array is 2.75 % of the instructions, but 14 % of the time that perf measures below.

## With perf

perf measures the real time. Install it (`sudo apt install linux-perf` on Debian, `sudo apt install linux-tools-generic` on Ubuntu), and mind four traps:

1. **The permission.** Debian sets `kernel.perf_event_paranoid` to 3, which refuses `perf record` to an ordinary user. Run `sudo sysctl kernel.perf_event_paranoid=1` (until the next restart), or run perf with `sudo`.
2. **Always name the file**: `-o perf.data` for `perf record`, `-i perf.data` for `perf report`. Otherwise perf writes its data to the standard output, or reads the standard input, as soon as it is not a terminal (in a pipe, `| tail`).
3. **`--call-graph dwarf`, not `-g`.** The code that mfox produces has no frame pointers: with `-g`, the callers do not go up to `main`.
4. **The functions of the C library** show as addresses (`0x…`), unless the package `libc6-dbg` is installed. `--sort dso` groups them by library.

On the example, with its 1500 passes (perf hardly slows the program down):

```console
$ perf record --call-graph dwarf -o perf.data ./hot
[ perf record: Captured and wrote 65.546 MB perf.data (8141 samples) ]
$ perf report -i perf.data --stdio --children --sort symbol -g none --percent-limit 1
    99.99%     0.08%  [.] hot:main
    99.76%    85.78%  [.] hot:Grid.blur
    13.71%     0.02%  [.] mfox_array_copy
     4.18%     4.18%  [.] 0x000000000017b9df
     4.13%     0.00%  [.] mfox_array_new_refs
```

The first column (`--children`) is the time of the function with what it calls; the second, the function alone. 86 % of the time goes to the body of `Grid.blur`, and 14 % to `self.cells.copy()`: `mfox_array_copy`, then `memcpy` of the C library, the address `0x…17b9df`.

Who calls the hottest function, up to `main`:

```console
$ perf report -i perf.data --stdio --no-children --sort symbol -g caller --percent-limit 5
    85.78%  [.] hot:Grid.blur
            ---__libc_start_main
               main
               hot:main
               hot:Grid.blur
```

The time by library, the C library included:

```console
$ perf report -i perf.data --stdio --no-children --sort dso -g none
    85.74%  hot
    13.95%  libc.so.6
     0.31%  [kernel.kallsyms]
```

## What to look for

- **A function of your program at the top**: the work is in its own body, like `hot:Grid.blur` here. Look at its loops first.
- **`mfox_retain` and `mfox_release`, called once per turn of a loop**: the loop reads a field that holds an array (`self.cells[k] = …`), and each read keeps the array, then lets it go. Read the field into a local variable before the loop (`cells := self.cells;`), then use `cells[k]`: it is the same array, counted once.
- **`mfox_array_copy`, or `memcpy` and `malloc` in the C library**: copies and allocations. A `copy()` or a new array in each pass may be avoided by reusing an array.

@page vscode | Tools | VS Code extension

# VS Code extension

The **mfox** extension for Visual Studio Code is installed from the Extensions view (search for "mfox"), from the VS Code Marketplace or from Open VSX. It needs mfox itself to be installed. It provides:

- **syntax highlighting**, including the inside of `f"…"`, multiline strings `"""…"""` and `\u{…}` escapes;
- **compiler errors** underlined as you type (it runs `mfox check --json`);
- **hovers**: the signature of a function, the type of a variable, a link to the page of this documentation for keywords and types, and for a function that returns a `T!`, the list of errors it can produce;
- the **outline** of the file (classes, functions, methods) and snippets (`match`, `forin`, `lambda`…);
- the command *mfox: Open the documentation*, which runs `mfox doc`;
- a summary of mfox and this documentation for **Copilot**, so that it does not write Python in a `.mfox` file.

The setting `mfox.compiler.path` gives the compiler (by default, `mfox` from the `PATH`); `mfox.compiler.strict` turns on `--strict`; `mfox.doc.language` chooses the language of the documentation (`en` or `fr`).

@page stability | Tools | What 1.0 promises

# What 1.0 promises

From 1.0 on, mfox follows one rule: **a program that compiles with a 1.x version compiles with every later 1.x version, and keeps the same meaning.** Changes are made by **additions**. A change that would break code waits for an announced 2.0.

From 1.1 on, the promise also covers the names of the library's parameters and the `mfox test` command: they are marked *from 1.1* below. From 1.2 on, it also covers the C to link, `mfox test --timeout` and the C layout of the tuples passed to `extern`: they are marked *from 1.2*. From 1.3 on, it also covers `E.values()`, `math.clamp` and `d.clear()`, `--help` for each command, `mfox test --only` and `--jobs`, `mfox fmt`, and the notices of `mfox check`: they are marked *from 1.3*.

## What is promised

- **Your code.** A program accepted by 1.0 compiles with any 1.x and does the same thing. Four exceptions, each announced in the changelog: a **safety hole** fixed (code the language refuses, but that the compiler accepted by mistake), **new warnings** (a program built with `--strict` can stop compiling: `--strict` is not covered by the promise), one **security limit** in 1.1.1 (a line read from a connection, a pipe or a device is at most 1 MiB, see below), and a **dictionary changed while it is in use**: a program that modifies a dictionary from the `__eq__`, the `__hash__` or the `__str__` of its keys or its values, while the dictionary is in use (a lookup, a conversion to text), now panics (since 1.1.1 for `__eq__`, 1.2.1 for `__hash__` and the conversion to text). Before, it could read freed memory, crash or give a wrong result.
- **The behaviour the language fixes**: the text of `str(x)` for numbers and containers, the insertion order of dictionaries, the draws of `random` after `random.seed(value)`, the exit code **101** of a panic and its form `file:line:column: panic: …`, and the UTF-8 rules (a `str` is always valid UTF-8, a badly encoded text read is an error with its line, a slice that cuts a character panics).
- **The standard library**: its names and signatures are frozen; a version can **add** to it. *From 1.1*, the names of its parameters are frozen too, since a named call uses them (`random.int_between(low: 1, high: 6)`). A name of your program hides a prelude name, and a module of your project hides a standard module of the same name: a name or a module added to the library never clashes with your code. The standard interfaces (`Printable`, `Iterable`…) only ever gain `__x__` names, so they never clash with your methods. An `open enum` such as `io.FileProblem` can gain values: a `match` on it always has an `else`. *From 1.3*: `E.values()` on every enumeration (all its values, in the order of declaration, as a new `E[]`), `math.clamp(x, low, high)` for three `int` or three `float` (it panics when `low > high` or when a bound is NaN), and `d.clear()` on a dictionary.
- **The command line**: `build`, `run`, `check`, `doc`, *from 1.1* `test`, and their options (see [The mfox command](#tools)). *From 1.2*, the C to link given to `build`, `run` and `test` (`.o` and `.a` files, `-lNAME`, `-LDIR`), and `test --timeout <seconds>` (an integer or a decimal; `0` and no option: no limit). *From 1.3*: `--help` and `-h` after each command (`mfox build --help`…), which write its usage on the standard output with the exit code 0 (`mfox help` does what `mfox --help` does); `mfox test --only <text>`, which can be repeated (the tests whose name contains one of the texts), and `mfox test --jobs <n>` (`n` test files at a time, `0`: one per processor), whose output is the one of `--jobs 1`, byte for byte. When no test matches, `mfox test` stops with `no test matches --only 'save' (12 tests in 3 files)` and the exit code 2; a wrong value for `--jobs` gives the exit code 2 too. Commands and options can be added.
- **`mfox fmt`** (*from 1.3*): `mfox fmt [file or folder]`, `--check` and `mfox fmt -`, with their exit codes: **0** (nothing to change, or the files rewritten; with `-`, the result written on the standard output), **1** (with `--check`: a file would change, and it is named), **2** (a syntax error: the file is not touched, and with `-` nothing is written on the standard output; or the command line is wrong). `mfox fmt` **never changes the meaning of a program**: it changes only the spaces, the indentation, the line breaks and the order of the names of a `from m import …`, and it checks that the tokens are the same before it writes. **The layout itself is not promised**: a later 1.x can lay out some code differently, so `mfox fmt --check` can fail after an update on code that passed before. Run `mfox fmt` again, and commit its changes apart.
- **The notices of `mfox check`** (*from 1.3*): `--notices`, and the kind `"notice"` of `check --json`, with the keys of a diagnostic and `"severity":"notice"`. A notice is **never** an error, even with `--strict`: it never changes the exit code, and `build`, `run` and `test` never give one. **Which notices exist can change**: a version can add some or drop some, and that breaks nothing.
- **The output of `mfox test`** (*from 1.1*), which scripts and CI jobs rely on: one line `FAIL file:line: name: message` per failure, then `N passed, M failed`; with `--json`, one line per test with the keys `kind` (`"test"`), `file`, `line`, `name`, `status` (`"passed"` or `"failed"`) and `message` (`null` when it passed), as in [Tests](#testing); the exit codes **0** (every test passes), **1** (a test fails) and **2** (a file does not compile, or the command line is wrong). The `--json` lines only grow, like those of `check --json`. *From 1.2*, a test stopped by `--timeout` fails at the line of its name, with the message `timed out after 2.5 s (--timeout 2.5)` (the value as given), in the text line `FAIL …` and as `message` with the status `"failed"` in JSON.
- **The C layout of tuples passed to `extern`** (*from 1.2*): such a tuple is a C struct with the same fields in the same order, each of the C type given in [Calling C](#ref-ffi), with natural alignment, padding and a size rounded up to the largest alignment, passed and returned by the calling convention of clang on x86-64 Linux. Field types and platforms can be added.
- **The `check --json` format**: its kinds, keys, types and meaning. It only grows: a tool ignores what it does not know. The `"doc"` key gives the page of this documentation, with stable ids.
- **Errors stay errors.** Code that is refused can become accepted later, never the other way round.

## What is not promised

- the **text** of compiler messages and notes, which improves with each version;
- the text of **panics**, beyond their form and code 101;
- the text format of `--errors` (for a tool: `--json`);
- the **layout** produced by `mfox fmt` (that it keeps the meaning is promised, see above), and **which notices** `mfox check` gives;
- the language and contents of this documentation;
- the LLVM code produced by `--emit-ll`, the layout of values in memory (apart from the tuples passed to C), and **performance**;
- the behaviour of C code called through `extern` (see [Calling C](#ref-ffi)).

## Choices that are final

- **No default limit on the connections of a server**: `serve` accepts as many connections as the system allows. A limit you set yourself may be added later. 1.0 also promised that `read_line` reads a line of any length: since 1.1.1, a line read from a connection, a pipe or a device is at most 1 MiB, because the other side could make the memory grow without end. A limit you set for each connection may be added later.
- **Calling a function field on a view is allowed**: `view.compare(a, b)` is accepted.
- **Slices count bytes and panic if they cut a character**: it is a program bug, like an index out of bounds.
- **`os.args()` and `os.get_env` replace an invalid byte with `'\u{fffd}'`** instead of returning an error.

@page versions | Tools | Versions

# Versions

mfox follows the numbering `MAJOR.MINOR.PATCH`: **minor** for new features, **patch** for bug fixes only, **major** for a change that could break code. `-rc.N` marks a release candidate. Code written for `1.0` still compiles with every later `1.x` version (see [What 1.0 promises](#stability)). The details of each version are in the `CHANGELOG.md` file of the repository.

| Version | Main additions |
|---|---|
| **1.3.0** | comfort: `mfox fmt` (and `--check`, `mfox fmt -`), the notices of `mfox check` for the naming conventions, `mfox test --only` and `--jobs`, `--help` for each command, `E.values()`, `math.clamp`, `d.clear()`, a Performance page |
| **1.2.1** | security fixes: converting a dictionary to text while a `__str__` changes it, and a `__hash__` that changes its dictionary, no longer read freed memory; they panic |
| **1.2.0** | mfox talks to C: linking C code with `build`, `run` and `test`, tuples passed to C by value (C structs), the types `i32`, `u32` and `f32`, expressions of literals typed by the context, assigning a field of a tuple, fixed-size arrays `T[n]`, `mfox test --timeout` |
| **1.1.1** | security fixes: the descriptors are no longer inherited by the programs `os.run` starts, a line read from a connection or a pipe is at most 1 MiB, the hash of dictionaries is keyed at random for each process |
| **1.1.0** | default values and named arguments, `mfox test` and the `testing` module, JSON conversion of objects (`json.Serializable`), `c.split()` on a connection, the `term` module |
| **1.0.0** | **first stable release** |

Planned for later (to be decided): `mfox fmt`, generators (`yield`), dates, UDP, a package manager.
