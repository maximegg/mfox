# One number for the language and the compiler: mfox --version and the first entry of CHANGELOG.md
# say the same version. A development version (X.Y.Z-dev.N) or a release candidate (X.Y.Z-rc.N)
# matches the entry "## [X.Y.Z] — unreleased"; a release needs its entry, dated. The title of the
# specification: tests/cli/spec_version.
version=$("$MFOX" --version | sed 's/^mfox //')
entry=$(grep -m1 '^## \[' "$TESTS/../../CHANGELOG.md")
log=$(echo "$entry" | sed 's/^## \[\([^]]*\)\].*/\1/')
date=$(echo "$entry" | sed 's/^## \[[^]]*\] — //')
echo "$version" | grep -qE '^[0-9]+\.[0-9]+\.[0-9]+(-(dev|rc)\.[0-9]+)?$' && echo "form X.Y.Z, X.Y.Z-dev.N or X.Y.Z-rc.N: yes"
release=${version%%-*}
if [ "$release" = "$version" ]; then
    # a release: its entry, dated
    [ "$version" = "$log" ] && echo "$date" | grep -qE '^[0-9]{4}-[0-9]{2}-[0-9]{2}$' && echo "changelog: matches"
else
    # a development version or a release candidate: the entry of its release, not dated yet
    [ "$release" = "$log" ] && [ "$date" = "unreleased" ] && echo "changelog: matches"
fi
# The documentation says the version it describes: for a release candidate or a release, the same
# as mfox --version, in both languages (a development version may still show the previous one).
case "$version" in
    *-dev.*) echo "documentation: matches" ;;
    *)
        en=$(sed -n 's/.*\*\*version \([^*]*\)\*\* of the language.*/\1/p' "$TESTS/../../doc/source.en.md")
        fr=$(sed -n 's/.*\*\*version \([^*]*\)\*\* du langage.*/\1/p' "$TESTS/../../doc/source.fr.md")
        [ "$en" = "$version" ] && [ "$fr" = "$version" ] && echo "documentation: matches" ;;
esac
