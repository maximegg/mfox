#!/usr/bin/env python3
"""Compiles and runs each ```mfox run block of the documentation with `mfox run` (the first mfox
in PATH). If the next block is ```out, the output (stdout then stderr) must be identical to it.
A ```mfox check block (a complete program whose output cannot be shown: a duration, keys read from
the terminal) is compiled with `mfox check`, which must succeed. Followed by a ```console block, each
"$ mfox check name [options]" of it is run, and must write the lines below it. A ```mfox test block is a test
file whose first line is "// name_test.mfox": it is run with `mfox test name_test.mfox`, and its
output must be the next ```console block, without its "$ " lines.
A line "// code: N" in the program sets the expected exit code (101 for a panic).
A line "// file: name.mfox" (or "// fichier: name.mfox") stores the block in that file without
running it: a module imported by the programs that follow.

    python3 verify.py                       checks source.en.md and source.fr.md
    python3 verify.py source.fr.md          checks only the given sources
"""
import pathlib, re, subprocess, sys, tempfile

HERE = pathlib.Path(__file__).parent
SOURCES = sys.argv[1:] or ['source.en.md', 'source.fr.md']

def blocks_of(name):
    lines = (HERE / name).read_text(encoding='utf-8').split('\n')
    blocks, page, i = [], '?', 0
    while i < len(lines):
        m = re.match(r'^@page ([\w-]+)', lines[i])
        if m:
            page = m.group(1)
        m = re.match(r'^```(\w+)?\s*(\w+)?', lines[i])
        if m:
            j = i + 1
            code = []
            while not lines[j].startswith('```'):
                code.append(lines[j])
                j += 1
            blocks.append((m.group(1), m.group(2), '\n'.join(code), page, i + 1))
            i = j
        i += 1
    return blocks

def check_console(f, console):
    """A ```mfox check block followed by a ```console block: each "$ mfox check name [options]" of
    the console is run on the program (named name in the output), and gives the lines below it."""
    parts, current = [], None
    for l in console.split('\n'):
        if l.startswith('$ '):
            current = [l[2:].split(), []]
            parts.append(current)
        elif current is not None:
            current[1].append(l)
    if not parts:
        return 'a console block after a check block runs mfox check'
    for words, lines in parts:
        if words[:2] != ['mfox', 'check'] or len(words) < 3:
            return f'a console block after a check block only runs mfox check: {" ".join(words)}'
        shown = words[2]
        r = subprocess.run(['mfox', 'check', f.name] + words[3:], cwd=f.parent, capture_output=True, text=True, timeout=60)
        output = (r.stdout + r.stderr).replace(f.name, shown)
        expected = '\n'.join(lines)
        if r.returncode != 0 or output.rstrip('\n') != expected.rstrip('\n'):
            return f'$ {" ".join(words)} (exit code {r.returncode})\n{output}--- expected:\n{expected}'
    return None

def verify(name):
    blocks = blocks_of(name)
    failures, count = 0, 0
    with tempfile.TemporaryDirectory() as d:
        d = pathlib.Path(d)
        for k, (lang, mode, code, page, line) in enumerate(blocks):
            if lang != 'mfox' or mode not in ('run', 'check', 'test'):
                continue
            fm = re.search(r'^// (?:file|fichier): (\S+)', code, re.M)
            if fm:
                (d / fm.group(1)).parent.mkdir(parents=True, exist_ok=True)
                (d / fm.group(1)).write_text(code + '\n')
                continue
            count += 1
            f = d / f'ex{k}.mfox'
            expected_code = int((re.search(r'// code: (\d+)', code) or [0, 0])[1])
            expected = blocks[k + 1][2] if k + 1 < len(blocks) and blocks[k + 1][0] == 'out' else None
            if mode == 'test':
                tm = re.match(r'// (\w+_test\.mfox)', code)
                if tm is None:
                    print(f'--- FAILED: {name}, page {page}, line {line}: a test block starts with "// name_test.mfox"')
                    failures += 1
                    continue
                f = d / tm.group(1)
                console = blocks[k + 1][2] if k + 1 < len(blocks) and blocks[k + 1][0] == 'console' else ''
                expected = '\n'.join(l for l in console.split('\n') if not l.startswith('$ '))
                expected_code = 1 if re.search(r'^FAIL ', expected, re.M) else 0
            f.write_text(code + '\n')
            if mode == 'check' and k + 1 < len(blocks) and blocks[k + 1][0] == 'console':
                bad = check_console(f, blocks[k + 1][2])
                if bad:
                    failures += 1
                    print(f'--- FAILED: {name}, page {page}, line {line}')
                    print(bad)
                continue
            command = {'run': 'run', 'check': 'check', 'test': 'test'}[mode]
            r = subprocess.run(['mfox', command, f.name], cwd=d, capture_output=True, text=True, timeout=60)
            output = r.stdout + r.stderr
            if mode != 'test':
                output = output.replace(f.name, 'main.mfox')
            if mode == 'check' and output.strip():
                expected = ''           # compiled without a warning
            ok = r.returncode == expected_code
            if expected is not None and output.rstrip('\n') != expected.rstrip('\n'):
                ok = False
            if not ok:
                failures += 1
                print(f'--- FAILED: {name}, page {page}, line {line} (exit code {r.returncode})')
                print(output)
                if expected is not None:
                    print('--- expected:')
                    print(expected)
    print(f'{name}: {count} programs, {failures} failed')
    return failures

if __name__ == '__main__':
    sys.exit(1 if sum(verify(name) for name in SOURCES) else 0)
