# Changelog

mfox follows `MAJOR.MINOR.PATCH`: **minor** for new features, **patch** for bug fixes only,
**major** for a change that could break code. Each version has a git tag `vX.Y.Z`. What 1.x
promises is described in `mfox doc stability`.

## [1.3.0] — 2026-12-29

Comfort: new features, added without breaking anything. Every program that compiles with 1.2
compiles with 1.3 and does the same thing.

### Added

- **`mfox fmt [file or directory]`** lays out mfox code again. It changes only the spaces, the
  indentation and the line breaks, and the order of the names of a `from m import …`; it never
  changes the meaning of a program, and checks that the tokens, comments included, are the same
  before it writes a file. The rules: 4 spaces, `{` at the end of its line, `} else {`, no maximum
  width; a list, a call or parameters that end with a comma get one element per line; comments
  stay in place; the `import` lines are never reordered (their order is that of the
  initialization of the modules), and the names of one `from m import …` are sorted as isort
  does: UPPER_CASE first, then Capitalized, then the others.
  - It names each file it rewrites. `--check` rewrites nothing, names each file that would change
    and gives the exit code 1 if there is one, 0 otherwise.
  - `mfox fmt -` reads the program on the standard input and writes the result on the standard
    output, naming nothing: this is for editors.
  - A file with a syntax error is left as it is: its error, and the exit code 2 (with `-`, nothing
    on the standard output).
  - See `mfox doc fmt`.
- **Notices in `mfox check`**: a third level below the warning, for the naming conventions.
  `PascalCase` for classes, enumerations, interfaces, type aliases and type parameters
  (`[T]`); `snake_case` for functions, methods, variables, parameters and fields; `UPPER_CASE`
  for constants, and for a global whose type is `readonly` (`NAMES: readonly str[] = […]`, a
  table that a `const` cannot hold).
  - A notice is never an error, even with `--strict`, and never changes the exit code. Only
    `mfox check` gives them, never `build`, `run` or `test`.
  - `mfox check` prints their count: `3 notices (mfox check --notices to list them)`.
    `--notices` shows each one, at the declaration of the name, with the name to write
    (`notice: constants are written in UPPER_CASE: 'limit'`, `write 'LIMIT'`).
  - With `--json`, each notice is a line with `"kind":"notice"` and the keys of a diagnostic
    (`"severity":"notice"`).
  - Exempt: the names of `extern` functions and of their parameters (they come from C), the names
    that start with `_`, the values of an enumeration (they have their own rule), the names given
    with `as`, and a method that overrides one of the project.
- **`mfox test --only <text>`** runs only the tests whose name contains the text; it can be
  repeated. When no test matches, it is an error (exit code 2) that says how many tests there
  are: `no test matches --only 'save' (12 tests in 3 files)`.
- **`mfox test --jobs <n>`** runs `n` test files at the same time (`0`: one per processor; the
  default stays 1). The output is the same as with `--jobs 1`, byte for byte, in the same order;
  `--timeout` and `--json` work as before.
- **`--help` for each command**: `mfox build --help` (or `-h`), and the same for `run`, `check`,
  `test`, `fmt` and `doc`, prints the usage and the options of the command, with the exit code 0.
  `mfox help` prints the general usage, like `mfox --help`.
- **`E.values()`**: all the values of an enumeration, in the order of declaration, as a new `E[]`
  (`for (s in Season.values())`). `for (s in Season)` is still refused, and its message now says
  `use 'Season.values()'`.
- **`math.clamp(x, low, high)`**, for three `int` or three `float`. It panics when `low > high`
  (`math.clamp: low (5) is greater than high (3)`) and when a bound is NaN; a NaN `x` gives NaN.
- **`d.clear()`** on a dictionary, as on an array: every key is removed, for everyone who holds the
  dictionary. It is a change like the others: it panics in a loop over the dictionary, and from the
  `__eq__`, `__hash__` or `__str__` of a key or a value while the dictionary is in use.
- **A Performance page** in the documentation (`mfox doc performance`): how to find where a
  program spends its time with callgrind, which needs no special rights, and with perf, with a real
  example, how to read the names of mfox functions, and the traps of perf on Debian.

### Changed

- **What 1.x promises** (`mfox doc stability`) now covers the additions of 1.3: `E.values()`,
  `math.clamp`, `d.clear()`, `--help` for each command, `mfox test --only` and `--jobs` with
  their exit codes, `mfox fmt` with its exit codes 0, 1 and 2, and the notices. Two things are
  not promised: the layout that `mfox fmt` produces can change in a later 1.x, so
  `mfox fmt --check` can fail after an update (the meaning of a program never changes); and
  which notices exist can change, which breaks nothing since a notice never blocks.
- The compiler and the standard library are laid out by `mfox fmt`, and `make test` checks that
  they stay so, with the programs of the documentation.
- The Tests page says how to keep a folder out of `mfox test`: hidden folders are never searched,
  so a backup copy of the code goes in a folder such as `.backup/`.
- The "On Windows" section of the documentation and the README say that WSL needs an x86-64 PC:
  on a Windows PC with an ARM processor, WSL runs an aarch64 Linux, which mfox does not support.

## [1.2.1] — 2026-12-27

Security fixes. No change to the language or the library's names: a program that compiles with
1.2.0 compiles with 1.2.1.

### Security

- Converting a dictionary to text (`str`, `io.print`, f-strings, `StrBuilder.add`) read the value
  of an entry after the `__str__` of its key: a key whose `__str__` removed that entry made it read
  freed memory (a crash). The key and the value are now read and held before any `__str__` runs,
  as `for (k, v in d)` does, and a change of the length during the conversion panics: `the
  dictionary was modified while it was converted to text`.
- The cells of an array were not held while they were converted to text: a tuple or a fixed-size
  array read from a cell was freed if a `__str__` emptied the array. They are now held.
- The `__hash__` of a custom key ran without the guard that `__eq__` has had since 1.1.1: a key
  removed by a `__hash__` while the dictionary grew was lost silently (the key stayed, the length
  was wrong), and a key could be freed while its own `__hash__` ran. Modifying the dictionary from
  a `__hash__` now panics: `the dictionary was modified during a lookup, by the __hash__ of one of
  its keys`. The hashes are computed before the entries move when the dictionary grows, so a lookup
  made from a `__hash__` finds every key, and a copy made from an `__eq__` or a `__hash__` is no
  longer locked by the guard.

### Changed

- What 1.x promises (`mfox doc stability`) lists a fourth exception, which also covers 1.1.1: a
  program that modifies a dictionary from the `__eq__`, the `__hash__` or the `__str__` of its keys
  or its values, while the dictionary is in use, now panics (1.1.1 for `__eq__`, 1.2.1 for
  `__hash__` and the conversion to text). Before, it could read freed memory, crash or give a wrong
  result.

## [1.2.0] — 2026-12-27

mfox talks to C: new features, added without breaking anything. Every program that compiles with
1.1 compiles with 1.2 and does the same thing.

### Added

- **Linking C code.** `mfox build`, `run` and `test` take C code on the command line, as clang
  does: `.o` and `.a` files, `-lNAME` and `-LDIR` (`mfox build main.mfox build/r3d.o
  build/libraylib.a -lX11 -lm`). mfox does not compile C: build it into a `.o` first.
- **Tuples passed to C by value.** A tuple is a C struct, as an `extern` parameter or result:
  `extern def DrawCube(position: Vector3, width: f32, height: f32, length: f32, color: Color);`.
  - Fields: `i32`, `u32`, `f32`, `byte`, `bool`, `char`, `int`, `float`, `ptr`, tuples, and
    fixed-size arrays of these. A `str` field, and any field C cannot hold, is refused with a
    message that names it.
  - The layout is C's, in the order of the fields: matching the C header is up to the program.
  - The calling convention is clang's on x86-64 Linux, the only platform supported for now. It is
    checked against `clang -emit-llvm`.
  - A literal written as the argument takes the types of the parameter:
    `ClearBackground((r: 255, g: 128, b: 0, a: 255))`.
  - Not accepted: a tuple through `...`. Pointers to structs and callbacks are not supported yet.
- **The fixed-size types `i32`, `u32` and `f32`**, for C and for compact data; `int` and `float`
  stay the defaults.
  - A literal takes the expected type (`x: f32 = 1.5`). There is no hidden conversion (`f32(x)`,
    `float(y)`), and an overflow panics.
  - An `extern` parameter of these types takes them as they are, or an `int` or a `float` as
    before; results are still `int` and `float`.
- **Expressions of literals typed by the context**, as in Go: an expression made only of literals
  takes the expected type and is computed at compile time in that type (`a: f32 = 1.0 / 3.0` is
  rounded once, `b: byte = 255 - 1`). An overflow is a compile error; without an expected type,
  nothing changes.
- **Assigning a field of a tuple**: `v.x = 5.0;`, `self.at.y += 1.0;`, `t[k].pos.x = 0.0;`, also as
  a target of a destructuring.
  - Only the tuple held by that variable, field, cell or key changes.
  - Parameters, `for (… in …)` loop variables, captured variables, readonly views and call results
    are refused, with a message that names the field.
- **Fixed-size arrays `T[n]`**: a value of `n` cells, without a separate allocation, copied whole by
  each assignment, argument and `return` (`type Mat = float[4][4];`).
  - `n` is a literal or an `int` constant, and the value takes at most 4 KiB.
  - A cell is changed in the place that holds the array (`m[i][j] = 0.0`), with the refusals of
    tuple fields.
  - Allowed: `.len`, `for`, `==`, `str`, dictionary keys, slices, `contains`, `find`, `sort`,
    `reverse`, `to_array()`. `push` and the other methods that change the length are refused.
  - A `T[n]` is passed where a `readonly T[]` is expected, with the values of the moment of the
    call: it is copied only when the function may keep it.
  - A `T[n]` goes to C as the field of a tuple.
- **`mfox test --timeout <seconds>`** (such as `10` or `2.5`): a test that runs longer is killed and
  fails, `timed out after 2.5 s (--timeout 2.5)`, with the status `failed` in JSON.
  - The programs it started (`os.run`, and what they start in the background) are killed with it,
    as one process group, also when `mfox test` is stopped.
  - There is no limit by default, nor with `--timeout 0`.
- **On Windows**: a section of the documentation, after the installation, and three lines in the
  README explain how to use mfox in WSL on Windows 10 or 11 (Ubuntu, VS Code, graphical programs
  through WSLg).

### Changed

- The promise of 1.x (`mfox doc stability`) also covers the C to link (`.o`, `.a`, `-l`, `-L`),
  `mfox test --timeout` with its text and JSON output, and the C layout of the tuples passed to
  `extern`.
- A failed link is reported as an error of the program (`the link failed: see the messages of the
  linker above`), no longer as an internal error of mfox.
- When a captured variable had a field or a cell changed, the error says so, with the line of the
  change (`'w' is captured, and its field 'y' is changed on line 41`); it spoke of a reassignment.

### Fixed

- An array kept in a `readonly T[]` field could be left out of the cycle detector, and a cycle
  through it was never freed; arrays and their readonly views are now one kind of object for it.
- `mfox build prog`, for a source file without `.mfox`, wrote the executable over the source; it
  is now refused, with a note to choose another name with `-o`.

### Security

- `"" * n` with a huge `n` looped without end; it now returns at once.

## [1.1.1] — 2026-12-24

Security fixes. No change to the language or the library's names: a program that compiles with
1.1.0 compiles with 1.1.1.

### Security

- File descriptors leaked into the programs started by `os.run` and `os.run_as`: a file opened with
  `io.open_read`, for example, was descriptor 3 in the child. Every descriptor of the runtime (files,
  sockets, accepted connections, internal pipes) is now close-on-exec from its creation, so that an
  `os.run` started by another thread at the same moment cannot inherit it either. The child gets
  only standard input, output and error.
- A line read by `read_line` or `for (line in …)` had no length limit: a peer that never sends
  `\n` made the memory grow without end. A line read from a connection, a pipe or a device (not a
  regular file) is now at most 1 MiB. Past it, the read returns the error `…: line longer than 1 MiB`
  without waiting for the end of the line, and keeps it: the following reads return it too (a
  connection is no longer read, and `close` or `serve` closes it). This is an exception to the 1.0
  promise that a line could have any length; `read_all` and `read_bytes` are not limited.
- The hash of dictionary keys was predictable (FNV-1a without a seed for strings, a multiplicative
  hash for integer keys): keys could be crafted so that they all collide, for example in a JSON
  document, and make each insertion slow. Strings, integer keys, the `__hash__` of custom keys and
  the fields of tuple keys now go through SipHash-1-3 with a key drawn at random for each process.
  The order of a dictionary is still the insertion order; `str.__hash__()` now changes from one run
  to the next, and `random.seed` stays reproducible.
- A key whose `__eq__` modified the dictionary during a lookup caused a use-after-free; it now
  panics: `the dictionary was modified during a lookup, by the __eq__ of one of its keys`.

## [1.1.0] — 2026-12-24

New features, added without breaking anything: every program that compiles with 1.0 compiles with
1.1 and does the same thing.

### Added

- **Default values and named arguments.** `def banner(text: str, width: int = 40, fill: char =
  '*')` is called `banner("hi")`, `banner("hi", 10)` or `banner("hi", fill: '-')`; the library
  takes names too: `random.int_between(low: 1, high: 6)`.
  - A default value is a literal, a constant, an enumeration value, `null`, `[]` or `{}`. It is
    evaluated at each call, in the module of the function: `[]` is a new array every time.
  - Named arguments come after the positional ones, in the order of the parameters, each once.
    The compiler names the parameter that is unknown, given twice or missing.
  - A named call follows the names of the variable's static type. An override keeps the default
    values of the method it redefines and does not write them again.
  - Not accepted: names or default values through a function value, default values on a lambda
    or a nested function, names for the methods of the base types (`s.find`, `t.push`…) and for
    the conversions.
- **`mfox test` and the module `testing`.**
  - `mfox test` runs the functions `test_…` of the files `*_test.mfox`, each in a process of its
    own. A panic fails only its test.
  - Each failure is shown as `FAIL file:line: test_name: message`, at the line of the `try` that
    let the error go up. `--json` gives one line per test.
  - Exit code 0, 1 (a test failed) or 2 (a file does not compile).
  - `testing.equal(got, expected)` and `testing.check(condition, message)` return an error when the
    check fails.
- **JSON conversion of objects.** A class that implements `json.Serializable` converts with
  `json.encode(value)` and `json.decode[T](value)`, with no code to write.
  - Every field is converted: numbers, strings, enumerations by name, `T?`, `T[]`, `{str: V}`,
    named tuples, other Serializable classes, and `json.Json` as it is. A field that cannot be
    converted is refused at compile time, with a note.
  - A field of a sealed class gets the key `"type"`.
  - Errors are `json.DecodeError`, with the path of the faulty value (`path`). A cycle or a
    shared object panics.
- **`c.split()` on a `net.Conn`**, so that a server can send a message to a client that did not
  ask for it.
  - It gives a `net.ConnReader`, which stays in the connection's thread, and a `net.ConnWriter`,
    which can go to another thread.
  - The writer's copies are the same writer, and one write at a time goes through. `w.close()`
    ends the writing side only.
- **The module `term`**, for menus and small games: `is_terminal()`, `size()`, `clear()`,
  `move_to(column, row)`, `colored(text, color)` and `read_key()`.
  - `read_key()` reads one key (arrows, Enter, Escape…, or a character) without waiting for
    Enter.
  - The terminal is always put back as it was, even after a panic, Ctrl+C or `kill`.
- `--strict` reports an override that renames a parameter: `'f' renames parameter 'x' to 'y': a
  named call would depend on the variable's type`.

### Changed

- **Parameter names in the standard library**, chosen for named arguments. No 1.0 program breaks:
  all calls were positional.
  - Functions: `value` (`io.print`, `io.write`, `io.eprint`, `random.seed`, `json.write`,
    `json.pretty`), `data` (`write_bytes`), `limit` (`read_bytes`),
    `low` and `high` (`random.int_between`, `random.float_between`), `probability`
    (`random.chance`), `items` (`random.choice`, `random.shuffle`), `base` and `exponent`
    (`math.pow`), `work` (`thread.start`), `action` (`Shared.with`), `command` (`os.run`,
    `os.run_as(program, command)`), `index` (`j.at`).
  - The methods of the base types, in the documentation and the compiler's messages:
    `s.find(part)`, `s.contains(part)`, `s.starts_with(prefix)`, `s.ends_with(suffix)`,
    `s.split(separator)`, `separator.join(parts)`, `t.insert(index, value)`, `t.extend(other)`,
    `array.generate(count, make)`, `str.from_bytes(data)`, `str.from_chars(chars)`.
- The message of `read_bytes` with a limit below 1 is now `limit must be at least 1`.
- The French documentation shows the real parameter names in its tables, the ones a named call
  uses: `io.read_file(path)`, not `io.read_file(chemin)`.

### Fixed

- `net.listen(host, 0)` on a host with two addresses (`localhost`: `::1` and `127.0.0.1`) could
  fail with "address already in use" when the port chosen for the first address was taken on the
  second; it now tries another port.
- Running out of file descriptors gave `panic: out of memory` in `net.listen`, and a wrong reason
  in `net.connect` ("Name or service not known" or another one). `net.listen`, `net.connect`,
  opening a file and the other functions that return an error now return `…: too many open
  files`, which the program can handle.
- Every example of the documentation is now compiled by the documentation's check, fragments
  included: the example of `main() -> Null!` lacked `import io;`.

## [1.0.0] — 2026-12-23

First stable release.

### The language

- Static typing with inference (`x := 5`), `int`, `float`, `bool`, `char`, `byte`, `str`, arrays
  `T[]`, dictionaries `{K: V}`, named tuples, type aliases.
- Null-safety: `T?` must be checked before use (`if (x := …)`, `?.`, `??`), with smart casts.
- Errors as values: a function that can fail returns `T!`; `try`, `catch`, `is`; an ignored error
  is refused, and `mfox check --errors` lists the errors each function can produce. `panic` for
  bugs (exit code 101).
- Classes with single inheritance, interfaces (generic ones too), generics with constraints,
  `sealed` classes, enumerations, exhaustive `match`.
- Lambdas and closures; functions as values.
- Read-only views (`readonly T[]`, `readonly {K: V}`, `readonly self`), checked deeply through
  objects.
- Text is always valid UTF-8: reading badly encoded text is an error with its line, a slice that
  cuts a character panics; `f"…"` strings and multiline `"""…"""` strings.
- Memory by reference counting with a cycle detector; files and connections close themselves.
- Calling C with `extern def`.

### The standard library

- `io` (terminal, files, `Reader`/`Writer`), `os`, `math`, `time`, `random` (reproducible with a
  seed), `json`, `thread` (threads, channels, `Shared[T]` with lock-order checking) and `net`
  (TCP clients and servers).

### The tools

- `mfox run`, `build`, `check` (with `--strict`, `--errors`, `--json`) and `doc` (the full
  documentation, in English and in French).
- The compiler is written in mfox and rebuilds itself bit for bit from its seed.
- An extension for VS Code (and editors that use Open VSX), in its own repository
  `maximegg/mfox-vscode`: the compiler's errors as you type, hovers, outline, snippets.
