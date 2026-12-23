# One number for the language and the compiler: mfox --version and the last entry of CHANGELOG.md
# say the same version. The title of the specification: tests/cli/spec_version.
version=$("$MFOX" --version | sed 's/^mfox //')
log=$(grep -m1 '^## \[' "$TESTS/../../CHANGELOG.md" | sed 's/^## \[\([^]]*\)\].*/\1/')
echo "$version" | grep -qE '^[0-9]+\.[0-9]+\.[0-9]+(-rc[0-9]+)?$' && echo "form MAJOR.MINOR.PATCH, or -rcN: yes"
[ "$version" = "$log" ] && echo "changelog: same"
