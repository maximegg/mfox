# Each section of the spec that a message of the compiler cites, "(§X)" in a string of src/, has its
# page of mfox doc in doc-pages.tsv (§16.2): otherwise the message would show the § as it is. The
# table has one line per section, and each line a page.
# no stress
cd "$TESTS/.."
table=doc-pages.tsv
grep -v '^#' "$table" | awk -F '\t' 'NF != 2 || $2 == "" { print "doc-pages.tsv: bad line: " $0 }'
grep -v '^#' "$table" | cut -f1 | sort | uniq -d | sed 's/^/doc-pages.tsv: twice: /'
grep -hv '^[[:space:]]*//' $(ls src/*.mfox | grep -v 'src/doc_pages.mfox') \
    | grep -o '"[^"]*"' | grep -o '(§[^()"]*)' | tr -d '()' | sed 's/, /\n/g' | sort -u > "$WORK/cited.txt"
missing=0
while IFS= read -r section; do
    if ! cut -f1 "$table" | grep -qxF "$section"; then
        echo "cited but not in doc-pages.tsv: $section"
        missing=1
    fi
done < "$WORK/cited.txt"
test -s "$WORK/cited.txt" || echo "no section found in src/"
[ $missing = 0 ] && echo "every section cited by a message has a page"
# Each page of the table exists in the documentation of the repository (doc/), in both languages,
# and the two languages have the same pages in the same order (the same ids: §16.1).
for pages in ../doc/pages.tsv ../doc/pages.fr.tsv; do
    [ -f "$pages" ] || { echo "$pages is missing"; continue; }
    grep -v '^#' "$table" | while IFS=$'\t' read -r section page; do
        [ -z "$section" ] && continue
        cut -f1 "$pages" | grep -qxF "$page" || echo "$table: $section -> $page: no such page in $pages"
    done
done
if [ -f ../doc/pages.tsv ] && [ -f ../doc/pages.fr.tsv ]; then
    cmp -s <(cut -f1 ../doc/pages.tsv) <(cut -f1 ../doc/pages.fr.tsv) || echo "doc/pages.tsv and doc/pages.fr.tsv do not have the same pages"
    echo "every page of the table is in the documentation, in en and fr"
fi
