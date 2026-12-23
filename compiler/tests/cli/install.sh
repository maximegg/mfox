# make install: into a PREFIX given here, then mfox run, mfox build, mfox --version and mfox doc
# (installed from ../doc) from any directory, with nothing from the repository in the environment;
# make uninstall removes what it put.
# no stress
prefix="$WORK/prefix"
make -s -C "$TESTS/.." install PREFIX="$prefix" | sed "s|$prefix|PREFIX|g"
mkdir -p "$WORK/elsewhere/deep"
cd "$WORK/elsewhere/deep"
printf 'import io;\nimport math;\ndef main() { io.print(f"hello from {math.max(1, 2)} directories down"); }\n' > hello.mfox
installed() { env -u MFOX_LIB -u MFOX_RUNTIME -u MFOX_DOC PATH="$prefix/bin:$PATH" "$@"; }
[ "$(installed mfox --version)" = "$("$MFOX" --version)" ] && echo "--version: the same as the compiler"
installed mfox run hello.mfox
installed mfox build hello.mfox -o hello && ./hello
installed mfox doc --url json | sed "s|$prefix|PREFIX|g"
installed mfox doc --lang fr --url json | sed "s|$prefix|PREFIX|g"
(cd "$prefix" && find . | sort)
make -s -C "$TESTS/.." uninstall PREFIX="$prefix" | sed "s|$prefix|PREFIX|g"
(cd "$prefix" && find . | sort)
