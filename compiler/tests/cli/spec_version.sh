# The title of the specification says the version of mfox --version. The specification is not
# published: without it, the test is skipped.
spec="$TESTS/../../spec/spec-v0.md"
[ -f "$spec" ] || { echo "skipped: no spec"; exit 0; }
version=$("$MFOX" --version | sed 's/^mfox //')
title=$(head -1 "$spec" | sed 's/.*version //')
[ "$version" = "$title" ] && echo "specification: same"
