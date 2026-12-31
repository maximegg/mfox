#!/usr/bin/env python3
"""Builds the mfox documentation in both languages: source.en.md -> index.html (the main one),
source.fr.md -> fr.html, with the page tables pages.tsv and pages.fr.tsv used by `mfox doc`.
Both sources have the same pages, in the same order, with the same number of checked programs.

    python3 build.py                builds, then installs into $MFOX_DOC or ~/.local/share/mfox/doc
                                    (the way `make install` does, for working on the documentation)
    python3 build.py --build-only   builds into this folder only (used by `make doc`)

Source format (reduced Markdown):
Pages: a line "@page id | Group | Title" opens a page.
Blocks: ```mfox (example), ```mfox run (complete program, compiled and run by verify.py),
        ```mfox check (complete program, compiled only), ```mfox test (a test file, run by mfox test),
        ```mfox unformatted (an example left unformatted on purpose: make test skips it in its
        mfox fmt --check),
        ```out (expected output of the previous program), ```sh, ```text.
The rest: # ## ###, paragraphs, lists "- " (two spaces = level 2), numbered steps "1. " (one level), tables "|",
> note, `code`, **bold**, *italic*, [text](#page).
"""
import html, os, pathlib, re, shutil, sys

HERE = pathlib.Path(__file__).parent

def inline(t):
    codes = []
    def keep(m):
        codes.append('<code>' + html.escape(m.group(1)) + '</code>')
        return f'\x00{len(codes) - 1}\x00'
    s = re.sub(r'`([^`]+)`', keep, t)
    s = html.escape(s, quote=False)
    s = re.sub(r'\*\*(.+?)\*\*', r'<strong>\1</strong>', s)
    s = re.sub(r'(?<![\w*])\*(?!\s)(.+?)(?<!\s)\*(?![\w*])', r'<em>\1</em>', s)
    s = re.sub(r'\[([^\]]+)\]\((#[\w-]+)\)', r'<a href="\2">\1</a>', s)
    s = re.sub(r'\[([^\]]+)\]\((https?://[^)]+)\)', r'<a href="\2">\1</a>', s)
    return re.sub(r'\x00(\d+)\x00', lambda m: codes[int(m.group(1))], s)

def slug(t):
    t = t.lower()
    for a, b in [('é','e'),('è','e'),('ê','e'),('à','a'),('â','a'),('ç','c'),('î','i'),('ô','o'),('û','u'),('ù','u')]:
        t = t.replace(a, b)
    return re.sub(r'[^a-z0-9]+', '-', t).strip('-')

def render(lines, page, ui):
    h = []
    i = 0
    n = len(lines)
    while i < n:
        l = lines[i]
        if not l.strip():
            i += 1; continue
        m = re.match(r'^```(\w+)?\s*(\w+)?', l)
        if m:
            lang, mode = m.group(1) or 'text', m.group(2) or ''
            j = i + 1; code = []
            while j < n and not lines[j].startswith('```'):
                code.append(lines[j]); j += 1
            text = html.escape('\n'.join(code))
            cls = {'out': 'out', 'sh': 'sh', 'text': 'txt'}.get(lang, 'code')
            label = {'out': ui['output'], 'sh': ui['terminal']}.get(lang, '')
            attrs = f' class="{cls}"' + (f' data-l="{label}"' if label else '')
            if lang == 'mfox':
                attrs += ' data-lang="mfox"'
            h.append(f'<pre{attrs}><code>{text}</code></pre>')
            i = j + 1; continue
        m = re.match(r'^(#{1,3}) (.*)', l)
        if m:
            lvl = len(m.group(1))
            anchor = page + '-' + slug(m.group(2)) if lvl > 1 else ''
            h.append(f'<h{lvl}' + (f' id="{anchor}"' if anchor else '') + f'>{inline(m.group(2))}</h{lvl}>')
            i += 1; continue
        if l.startswith('|'):
            rows = []
            while i < n and lines[i].startswith('|'):
                cells = [c.strip().replace('\x01', '|') for c in lines[i].replace('\\|', '\x01').strip().strip('|').split('|')]
                if not all(re.fullmatch(r':?-+:?', c) for c in cells):
                    rows.append(cells)
                i += 1
            t = ['<div class="scroll"><table class="stack"><thead><tr>' + ''.join(f'<th>{inline(c)}</th>' for c in rows[0]) + '</tr></thead><tbody>']
            for r in rows[1:]:
                t.append('<tr>' + ''.join(f'<td>{inline(c)}</td>' for c in r) + '</tr>')
            t.append('</tbody></table></div>')
            h.append(''.join(t)); continue
        if l.startswith('> '):
            q = []
            while i < n and lines[i].startswith('>'):
                q.append(lines[i][1:].strip()); i += 1
            h.append('<aside class="note">' + inline(' '.join(q)) + '</aside>'); continue
        if re.match(r'^\s*- ', l):
            items = []
            while i < n and (re.match(r'^\s*- ', lines[i]) or (lines[i].startswith('    ') and items)):
                m2 = re.match(r'^(\s*)- (.*)', lines[i])
                if m2:
                    items.append([len(m2.group(1)) // 2, m2.group(2)])
                else:
                    items[-1][1] += ' ' + lines[i].strip()
                i += 1
            out, depth = [], -1
            for level, text in items:
                while depth < level:
                    out.append('<ul><li>'); depth += 1
                    if depth == level: break
                else:
                    while depth > level:
                        out.append('</li></ul>'); depth -= 1
                    out.append('</li><li>')
                out.append(inline(text))
            while depth >= 0:
                out.append('</li></ul>'); depth -= 1
            h.append(''.join(out).replace('<ul><li></li><li>', '<ul><li>')); continue
        if re.match(r'^\d+\. ', l):
            items = []
            while i < n and (re.match(r'^\d+\. ', lines[i]) or (lines[i].startswith('    ') and items)):
                m2 = re.match(r'^\d+\. (.*)', lines[i])
                if m2:
                    items.append(m2.group(1))
                else:
                    items[-1] += ' ' + lines[i].strip()
                i += 1
            h.append('<ol>' + ''.join(f'<li>{inline(t)}</li>' for t in items) + '</ol>'); continue
        p = []
        while i < n and lines[i].strip() and not re.match(r'^(```|#|\||> |\s*- |\d+\. )', lines[i]):
            p.append(lines[i].strip()); i += 1
        h.append('<p>' + inline(' '.join(p)) + '</p>')
    return '\n'.join(h)

def pages(name):
    src = (HERE / name).read_text(encoding='utf-8').split('\n')
    res, cur = [], None
    for l in src:
        m = re.match(r'^@page ([\w-]+) \| ([^|]+) \| (.*)$', l)
        if m:
            cur = {'id': m.group(1), 'group': m.group(2).strip(), 'title': m.group(3).strip(), 'l': []}
            res.append(cur)
        elif cur:
            cur['l'].append(l)
    return res

LANGUAGES = {
    'en': {'source': 'source.en.md', 'output_file': 'index.html', 'pages': 'pages.tsv',
           'version': r'\*\*version ([0-9.]+(?:-(?:rc|dev)\.?[0-9]+)?)\*\* of the language',
           'ui': {'lang': 'en', 'doc_title': 'mfox documentation', 'ver_label': 'documentation · version',
                  'meta': 'Complete documentation of the mfox programming language, in the style of the Python or Rust documentation: a guide with checked programs, the language reference, and every module of the standard library. Side menu, search and highlighted code examples. Also available in French.',
                  'other_file': 'fr.html', 'other_lang': 'fr', 'other_label': 'Français',
                  'search': 'Search (e.g. catch, slice, sort)', 'search_label': 'Search the documentation',
                  'toc': 'Contents', 'results': 'Results', 'no_results': 'No results.',
                  'copy': 'Copy', 'copied': 'Copied', 'copy_failed': 'Failed', 'output': 'Output', 'terminal': 'Terminal'}},
    'fr': {'source': 'source.fr.md', 'output_file': 'fr.html', 'pages': 'pages.fr.tsv',
           'version': r'\*\*version ([0-9.]+(?:-(?:rc|dev)\.?[0-9]+)?)\*\* du langage',
           'ui': {'lang': 'fr', 'doc_title': 'Documentation mfox', 'ver_label': 'documentation · version',
                  'meta': 'Documentation complète en français du langage de programmation mfox, à la manière de la documentation de Python ou de Rust : un guide avec des programmes vérifiés, la référence du langage et chaque module de la bibliothèque standard. Menu latéral, recherche et exemples de code colorés. Aussi en anglais.',
                  'other_file': 'index.html', 'other_lang': 'en', 'other_label': 'English',
                  'search': 'Rechercher (ex. : catch, tranche, sort)', 'search_label': 'Rechercher dans la documentation',
                  'toc': 'Sommaire', 'results': 'Résultats', 'no_results': 'Aucun résultat.',
                  'copy': 'Copier', 'copied': 'Copié', 'copy_failed': 'Impossible', 'output': 'Sortie', 'terminal': 'Terminal'}},
}

def build(code):
    L = LANGUAGES[code]
    ps = pages(L['source'])
    sections = []
    for p in ps:
        body = render(p['l'], p['id'], L['ui'])
        sections.append(f'<section id="{p["id"]}" data-group="{html.escape(p["group"])}" data-title="{html.escape(p["title"])}">\n{body}\n</section>')
    out = (HERE / 'template.html').read_text(encoding='utf-8')
    for k, v in L['ui'].items():
        out = out.replace('{{' + k + '}}', html.escape(v))
    assert '{{' not in out, 'template.html: a key without a translation'
    out = out.replace('<!--SECTIONS-->', '\n'.join(sections))
    text = (HERE / L['source']).read_text(encoding='utf-8')
    out = out.replace('<!--VERSION-->', re.search(L['version'], text).group(1))
    (HERE / L['output_file']).write_text(out, encoding='utf-8')
    rows = []
    for p in ps:
        assert '\t' not in p['group'] + p['title'], p['id']
        rows.append(f"{p['id']}\t{p['group']}\t{p['title']}\n")
    (HERE / L['pages']).write_text(''.join(rows), encoding='utf-8')
    print(f"{code}: {len(ps)} pages -> {L['output_file']}, {L['pages']}")
    return ps

def main():
    build_only = '--build-only' in sys.argv[1:]
    unknown = [a for a in sys.argv[1:] if a != '--build-only']
    if unknown:
        sys.exit(f'unknown option {unknown[0]} (usage: build.py [--build-only])')
    built = {code: build(code) for code in LANGUAGES}
    # Parity: same pages, same order, same number of checked programs
    en, fr = built['en'], built['fr']
    ids_en, ids_fr = [p['id'] for p in en], [p['id'] for p in fr]
    if ids_en != ids_fr:
        sys.exit(f'the two languages have different pages:\n  en only: {sorted(set(ids_en) - set(ids_fr))}\n  fr only: {sorted(set(ids_fr) - set(ids_en))}\n  or a different order')
    runs = lambda p: sum(bool(re.match(r'```mfox (run|check|test)\b', l)) for l in p['l'])
    gaps = [p['id'] for p, q in zip(en, fr) if runs(p) != runs(q)]
    if gaps:
        sys.exit('different number of programs in: ' + ', '.join(gaps))
    print('en/fr parity: same pages, same programs')
    if build_only:
        return
    # Install for `mfox doc`: $MFOX_DOC, otherwise ~/.local/share/mfox/doc
    dest = pathlib.Path(os.environ.get('MFOX_DOC') or pathlib.Path.home() / '.local' / 'share' / 'mfox' / 'doc')
    dest.mkdir(parents=True, exist_ok=True)
    for L in LANGUAGES.values():
        for f in (L['output_file'], L['pages']):
            shutil.copyfile(HERE / f, dest / f)
    print('installed for mfox doc:', dest)

if __name__ == '__main__':
    main()
