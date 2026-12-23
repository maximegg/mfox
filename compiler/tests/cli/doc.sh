# mfox doc [--lang fr] [topic] (§16.1): the documentation, installed apart, found in MFOX_DOC here; --url writes
# the address instead of opening it. Each rule of the search, in its order, with a pages.tsv made up.
# no stress
doc="$WORK/share/mfox/doc"
mkdir -p "$doc"
echo '<!DOCTYPE html><title>doc</title>' > "$doc/index.html"
printf 'home\tAccueil\tBienvenue\n' > "$doc/pages.tsv"
printf 'threads\tGuide\tPlusieurs fils en même temps\n' >> "$doc/pages.tsv"
printf 'std-json\tBibliothèque standard\tjson\n' >> "$doc/pages.tsv"
printf 'ref-operators\tRéférence\tOpérateurs et priorités\n' >> "$doc/pages.tsv"
printf 'ref-erreurs\tRéférence\tErreurs et paniques\r\n' >> "$doc/pages.tsv"
printf 'guide-erreurs\tGuide\tGérer les erreurs\n' >> "$doc/pages.tsv"
printf 'std-io\tBibliothèque standard\tio : fichiers et terminal\n' >> "$doc/pages.tsv"
printf 'guide-fichiers\tGuide\tLire et écrire des fichiers\n' >> "$doc/pages.tsv"
printf '\n' >> "$doc/pages.tsv"
url() { echo "\$ mfox doc --url $*"; MFOX_DOC="$doc" "$MFOX" doc --url "$@" 2>&1 | sed "s|$WORK|WORK|g"; echo "[exit code: ${PIPESTATUS[0]}]"; }
url                                 # the home page
url threads                         # a. an exact id
url STD-JSON                        # a. without case
url json                            # b. std-<topic>
url operators                       # b. ref-<topic>
url Opérateurs                      # c. a title, without accents
url terminal                        # c. a word of a single title
url priorites                       # c. without accents
url erreurs                         # b. before c: ref-erreurs, though two titles hold the word
url fichiers                        # a word of two titles: the search
url gerer erreurs                   # c. several words, all in one title
url catch panic                     # d. several words: the search, joined
url "été à Noël"                    # d. an encoded search
echo "\$ mfox doc --list"
MFOX_DOC="$doc" "$MFOX" doc --list
# opening: $BROWSER receives the address; when nothing works, the address is written
printf '#!/bin/sh\necho "browser got: $1" | sed "s|%s|WORK|g"\n' "$WORK" > "$WORK/browser.sh"
chmod +x "$WORK/browser.sh"
echo "\$ BROWSER=browser.sh mfox doc json"
MFOX_DOC="$doc" BROWSER="$WORK/browser.sh" "$MFOX" doc json
echo "[exit code: $?]"
echo "\$ BROWSER=no-such-browser mfox doc json (no xdg-open in PATH)"
MFOX_DOC="$doc" BROWSER=no-such-browser PATH=/nonexistent "$MFOX" doc json 2>&1 | sed "s|$WORK|WORK|g"
echo "[exit code: ${PIPESTATUS[0]}]"
# without MFOX_DOC: PREFIX/share/mfox/doc, next to PREFIX/lib/mfox/bin/mfox (make install)
mkdir -p "$WORK/prefix/lib/mfox/bin" "$WORK/prefix/share/mfox"
cp "$MFOX" "$WORK/prefix/lib/mfox/bin/mfox"
cp -r "$doc" "$WORK/prefix/share/mfox/doc"
echo "\$ mfox doc --url json (installed)"
env -u MFOX_DOC "$WORK/prefix/lib/mfox/bin/mfox" doc --url json | sed "s|$WORK|WORK|g"
rm -r "$WORK/prefix/share"
echo "\$ mfox doc (installed, without its documentation)"
env -u MFOX_DOC "$WORK/prefix/lib/mfox/bin/mfox" doc 2>&1 | sed "s|$WORK|WORK|g"
# errors: the documentation missing, a pages.tsv missing or malformed, a wrong option
echo "\$ mfox doc json (not installed)"
MFOX_DOC="$WORK/nothing" "$MFOX" doc json 2>&1 | sed "s|$WORK|WORK|g"; echo "[exit code: ${PIPESTATUS[0]}]"
mkdir -p "$WORK/half"
cp "$doc/index.html" "$WORK/half/"
echo "\$ mfox doc json (no pages.tsv)"
MFOX_DOC="$WORK/half" "$MFOX" doc json 2>&1 | sed "s|$WORK|WORK|g"; echo "[exit code: ${PIPESTATUS[0]}]"
printf 'std-json\tjson\n' > "$WORK/half/pages.tsv"
echo "\$ mfox doc --list (a line without its title)"
MFOX_DOC="$WORK/half" "$MFOX" doc --list 2>&1 | sed "s|$WORK|WORK|g"; echo "[exit code: ${PIPESTATUS[0]}]"
echo "\$ mfox doc --open"
MFOX_DOC="$doc" "$MFOX" doc --open 2>&1; echo "[exit code: $?]"
# --lang fr (§16.1): fr.html and pages.fr.tsv, the same ids; English is the default. With --list and
# --url too. Without fr.html, an error: never English instead. An unknown language is refused.
echo '<!DOCTYPE html><title>doc fr</title>' > "$doc/fr.html"
printf 'threads\tGuide\tPlusieurs fils\nstd-json\tBibliothèque\tjson\n' > "$doc/pages.fr.tsv"
url --lang fr                       # the home page in French
url --lang fr json                  # b. std-<topic>, in pages.fr.tsv
url fils --lang fr                  # c. a French title; --lang anywhere
url --lang en fils                  # --lang en: the default table
url --lang fr "été"                 # d. the search, in French
echo "\$ mfox doc --lang fr --list"
MFOX_DOC="$doc" "$MFOX" doc --lang fr --list
echo "\$ mfox doc --lang de json"
MFOX_DOC="$doc" "$MFOX" doc --lang de json 2>&1; echo "[exit code: $?]"
echo "\$ mfox doc --lang"
MFOX_DOC="$doc" "$MFOX" doc --lang 2>&1; echo "[exit code: $?]"
echo "\$ mfox doc --lang fr --lang en"
MFOX_DOC="$doc" "$MFOX" doc --lang fr --lang en 2>&1; echo "[exit code: $?]"
echo "\$ mfox doc --lang fr json (no fr.html)"
MFOX_DOC="$WORK/half" "$MFOX" doc --lang fr json 2>&1 | sed "s|$WORK|WORK|g"; echo "[exit code: ${PIPESTATUS[0]}]"
cp "$doc/fr.html" "$WORK/half/"
echo "\$ mfox doc --lang fr json (no pages.fr.tsv)"
MFOX_DOC="$WORK/half" "$MFOX" doc --lang fr json 2>&1 | sed "s|$WORK|WORK|g"; echo "[exit code: ${PIPESTATUS[0]}]"
