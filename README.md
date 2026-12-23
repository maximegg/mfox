# mfox

A general-purpose language compiled to native code through LLVM: the syntax of Python, the
null-safety of Swift (`T?`, `T!`), errors as values in the spirit of Zig, and memory managed by
reference counting with a cycle detector. No garbage-collector pauses, no `free` to write.

```mfox
import io;

class Player(Printable) {
    name: str;
    health: int = 100;

    def __init__(self, name: str) { self.name = name; }
    def __str__(readonly self) -> str { return f"{self.name} ({self.health} HP)"; }
}

def find(players: Player[], name: str) -> Player? {
    for (p in players) {
        if (p.name == name) return p;
    }
    return null;
}

def main() -> Null! {
    players := [Player("Zoé"), Player("Sam")];
    if (sam := find(players, "Sam")) sam.health -= 30;
    io.print(players[1]);

    level := try "12".to_int();          // an error is returned, never ignored
    io.print(f"level {level}");
    bad := "x2".to_int() catch 0;
    io.print(bad);
}
```

```
Sam (70 HP)
level 12
0
```

## Principles

- **One way to do it**, and it should be the most obvious one.
- **Better to refuse than to guess**: the compiler rejects what it cannot prove correct, and says why.
- **An error never passes silently**: `null` must be handled before use, a function that can fail
  returns `T!`, and ignoring that error is refused.

## What is inside

- Static typing with inference, classes, interfaces (generic ones too), generics, `sealed` classes
  and exhaustive `match`, enumerations, tuples, lambdas and closures.
- Read-only views (`readonly T[]`, `readonly self`) checked deeply through objects.
- Text is always valid UTF-8; reading a badly encoded file is an error with its line number.
- Threads with copied captures, channels, and `thread.Shared[T]` with lock-order checking.
- A standard library: `io`, `os`, `math`, `time`, `random`, `json`, `thread`, `net` (TCP).
- Calling C directly with `extern def`.
- The compiler is written in mfox and compiles itself, bit for bit.

## Install

You need `clang` (17 or newer) and `make`, on Linux.

```sh
cd compiler
make            # builds the compiler from its seed (seed/mfoxc.ll)
make install    # installs mfox into ~/.local, without sudo
mfox --version
```

If `~/.local/bin` is not in your `PATH`, add `export PATH="$HOME/.local/bin:$PATH"` to
`~/.bashrc`. To remove it: `make uninstall`.

## Use

```sh
mfox run hello.mfox              # compile and run
mfox build hello.mfox -o hello   # produce an executable
mfox check hello.mfox            # check without producing anything
mfox doc threads                 # open the documentation on a topic (--lang fr for French)
```

## Editor support

The [mfox extension for VS Code](https://github.com/maximegg/mfox-vscode) shows the compiler's errors as you type, hovers with the possible errors of each function, the outline of a file, and gives the mfox documentation to Copilot.

## Documentation

- `mfox doc` opens the full documentation: a guide, the language reference and every module of the
  standard library, in English and in French. Every program in it is compiled and run, and its
  output checked.

## Stability

From 1.0 on, a program that compiles with a 1.x version compiles with every later 1.x version and
keeps its meaning. What is promised, and what is not, is in `mfox doc stability`.

## Repository

- `compiler/`: the compiler, written in mfox, with its standard library, runtime and tests
- `doc/`: the documentation shown by `mfox doc`: its sources in English and in French (`source.en.md`, `source.fr.md`), the built pages, and the scripts that build them and check every example
- `CHANGELOG.md`: the changes of each version

## Licence

mfox is distributed under the [Apache License 2.0](LICENSE).
