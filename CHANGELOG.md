# Changelog

mfox follows `MAJOR.MINOR.PATCH`: **minor** for new features, **patch** for bug fixes only,
**major** for a change that could break code. Each version has a git tag `vX.Y.Z`. What 1.x
promises is described in `mfox doc stability`.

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
