# The tokens '..' and '..=' (§6.4, §7.6) do not change '1.5', 'x.y' nor '...'.
cd "$WORK"
cat > tokens.mfox <<'MFOX'
a := 1..3; b := 0..=n; c := 1.5; d := x.y; e := ...; f := 2.0..=3;
MFOX
"$MFOX" check tokens.mfox --dump-tokens
