# Changelog

mfox follows `MAJOR.MINOR.PATCH`: **minor** for new features, **patch** for bug fixes only,
**major** for a change that could break code. Each version has a git tag `vX.Y.Z`. What 1.x
promises is described in `mfox doc stability`.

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
