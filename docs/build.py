#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
"""One command for the documentation (docs/DOCUMENTATION_PIPELINE.md):

    python3 docs/build.py                    everything, every language, into docs/dist/
    python3 docs/build.py manual quick cheat diagrams     those parts
    python3 docs/build.py manual --lang uk   one language;  --check: nothing missing, or it fails
    python3 docs/build.py manual --only 05   chapters whose file begins so (a quick look while writing)

Needs Python 3.10 and Chrome or Chromium. The version is terykons' (--version, else docs/content/version.txt)."""
import argparse
import fcntl
import html
import json
import pathlib
import re
import shutil
import subprocess
import sys

DOCS = pathlib.Path(__file__).resolve().parent
sys.path.insert(0, str(DOCS))
from lib import diagram, panel, pdf                      # noqa: E402
from lib.blocks import WORDS, Blocks              # noqa: E402
from lib.md import Doc                            # noqa: E402

ROOT, DIST = DOCS.parent, DOCS / 'dist'
CODE = {'en': 'EN', 'uk': 'UA', 'ru': 'RU', 'es': 'ES', 'fr': 'FR', 'de': 'DE'}
ROMAN = ['', 'I', 'II', 'III', 'IV', 'V', 'VI', 'VII', 'VIII', 'IX', 'X', 'XI', 'XII', 'XIII', 'XIV', 'XV']


def fonts():
    css = (ROOT / 'base' / 'web' / 'fonts' / 'fonts.css').read_text()
    return css.replace('url(', 'url(' + (ROOT / 'base' / 'web' / 'fonts').as_uri() + '/')


def word(k, lang):
    return WORDS[k].get(lang) or WORDS[k]['en']


def page(title, lang, css, body):
    return (f'<!doctype html><html lang="{lang}"><head><meta charset="utf-8"><title>{html.escape(title)}</title><meta name="author" content="GRAVCODE">'
            f'<style>{fonts()}\n{(DOCS / "theme" / "print.css").read_text()}\n{diagram.STYLE}\n{panel.STYLE}\n{css}</style></head><body>{body}</body></html>')


def cover(kind, lang, version, art):
    f = DOCS / 'art' / 'pick' / f'{art}.jpg'
    img = f'<img class="full" src="{f.as_uri()}" alt="">' if f.exists() else ''
    mark = (ROOT / 'terykons' / 'docs' / 'brand' / 'mark.svg').as_uri()
    return (f'<section class="cover">{img}<div class="shade"></div><div class="in"><img class="mark" src="{mark}" alt=""><h1>TERYKONS</h1>'
            f'<p class="kind">{word(kind, lang)}</p></div><div class="foot"><span>{word("for", lang)}</span><span>{word("firmware", lang)} {version}</span></div></section>')


def running(name, left):
    left = left.replace('\\', '').replace('"', '')
    return (f'@page {name} {{ @top-left {{ content:"{left}"; font:600 8pt "Barlow Semi Condensed"; color:#5d6675; }} '
            f'@top-right {{ content:"TERYKONS"; font:700 8pt "Barlow Semi Condensed"; letter-spacing:.12em; color:#d9730d; }} '
            f'@bottom-right {{ content:counter(page); font:700 9.5pt "Barlow Semi Condensed"; color:#14181f; }} }}\n')


def once(text, lang):
    """the book prints each table of combinations once, in the chapter that has them all: elsewhere the way there (the
    site's chapters keep theirs)"""
    names = dict(reversed(m) for m in re.findall(r'^## (.+?) \{#(keys-[a-z-]+)\}$', next(
        (DOCS / 'content' / 'manual' / lang).glob('*-shortcuts.md')).read_text(), re.M))

    def there(m):
        ids = [re.sub(r'[^a-z]+', '-', t.lower()) for t in re.findall(r'\{\{shortcuts (.+?)\}\}', m.group(0))]
        return word('all_keys', lang) + ' ' + ', '.join(f'[{names["keys-" + i]}](#keys-{i})' for i in ids) + '.\n'
    return re.sub(r'(?:^\{\{shortcuts .+?\}\}\s*)+', there, text, flags=re.M)


TAIL = 842 - 51 - 115                         # points: a chapter's last page with less than 40 mm on it


def manual(lang, version, only, check):
    plan = json.loads((DOCS / 'content' / 'manual' / 'manual.json').read_text())
    src = DOCS / 'content' / 'manual' / lang
    out = DIST / f'Terykons_User_Manual_{CODE[lang]}.pdf'
    pages, seen, tight = {}, None, {}         # tight: the chapters that would end in a few lines on a page of their own: 1, 2
    for turn in range(7):
        blocks, css, body, toc, n = Blocks(lang), running('front', word('contents', lang)) + '.toc{page:front}', [], [], 0
        broken = []
        for k, part in enumerate(plan['parts'], 1):
            title, chapters, items = part['title'].get(lang, part['title']['en']), [], []
            for name in part['chapters']:
                n += 1
                f = src / f'{name}.md'
                if only and not name.startswith(only):
                    continue
                if not f.exists():
                    blocks.missing.append(f'chapter {lang}/{name}')
                    continue
                d = Doc(blocks, pages)
                h = d.convert(f.read_text() if name.endswith('-shortcuts') else once(f.read_text(), lang))
                broken += [f'{name}: {b}' for b in d.broken]
                level, ident, head = d.heads[0]
                h = h.replace(f'<h1 id="{ident}">', f'<h1 id="{ident}"><span class="n">{n}</span>', 1)
                css += running(f'c{n}', f'{ROMAN[k]} · {title} · {head}') + f'section.c{n}{{page:c{n}}}'
                chapters.append(f'<section class="chapter c{n}{["", " tight", " tight more"][tight.get(n, 0)]}">{h}<i class="end" id="end-{n}"></i></section>')
                items.append((n, ident, head))
            if not chapters:
                continue
            art = DOCS / 'art' / 'pick' / f'part-{k:02d}.jpg'
            img = f'<img class="full" src="{art.as_uri()}" alt=""><div class="shade"></div>' if art.exists() else ''
            body.append(f'<section class="plate">{img}<div class="in"><p class="num">{ROMAN[k]}</p><h1 id="part-{k}">{html.escape(title)}</h1><ol>'
                        + ''.join(f'<li><a href="#{i}"><span class="n">{c}</span>{html.escape(t)}</a></li>' for c, i, t in items) + '</ol></div></section>' + ''.join(chapters))
            toc.append(f'<section><h2>{ROMAN[k]} · {html.escape(title)}</h2>' + ''.join(
                f'<a href="#{i}"><span class="t">{c}. {html.escape(t)}</span><span class="d"></span><span class="p">{pages.get(i, "")}</span></a><a class="end" href="#end-{c}"></a>' for c, i, t in items) + '</section>')
        whole = (cover('manual', lang, version, 'cover-manual') + f'<nav class="toc"><h1 id="contents">{word("contents", lang)}</h1><div class="cols">{"".join(toc)}</div></nav>' + ''.join(body))
        DIST.mkdir(parents=True, exist_ok=True)
        f = DIST / f'manual-{lang}.html'
        f.write_text(page(f'Terykons {version} · {word("manual", lang)}', lang, css, whole))
        pdf.make(f, out)
        facts = pdf.facts(out)
        tails = {int(i[4:]) for i, y in facts['tops'].items() if i.startswith('end-') and y > TAIL and tight.get(int(i[4:]), 0) < 2}
        tight.update({c: tight.get(c, 0) + 1 for c in tails})
        if facts['dests'] == seen and not tails:  # (the numbers put in moved nothing: done)
            break
        pages = seen = facts['dests']
    if not only:
        finish(out, facts, 'manual', lang, version)
    report(out, facts, blocks, broken, check)


def single(kind, name, lang, version, check, css=''):
    f = DOCS / 'content' / kind / f'{lang}.md'
    if not f.exists():
        print(f'-- no {f.relative_to(DOCS)}')
        return
    out = DIST / f'Terykons_{name}_{CODE[lang]}.pdf'
    pages, seen = {}, None
    for turn in range(3):
        blocks = Blocks(lang)
        d = Doc(blocks, pages)
        h = d.convert(f.read_text().replace('{version}', version))   # (the cheat sheet names its version)
        own = DOCS / 'theme' / f'{kind}.css'
        look = running('q', word(kind, lang)) + '.chapter{page:q}' + (own.read_text() if own.exists() else '') + css
        body = (cover(kind, lang, version, f'cover-{kind}') if kind == 'quick' else '') + f'<section class="chapter {kind}">{h}</section>'
        DIST.mkdir(parents=True, exist_ok=True)
        p = DIST / f'{kind}-{lang}.html'
        p.write_text(page(f'Terykons {version} · {word(kind, lang)}', lang, look, body))
        pdf.make(p, out)
        facts = pdf.facts(out)
        if facts['dests'] == seen:
            break
        pages = seen = facts['dests']
    finish(out, facts, kind, lang, version)
    report(out, facts, blocks, d.broken, check)


def finish(out, facts, kind, lang, version):
    """the finished PDF made smaller, its first page as a picture, and its line in dist/pdf.json (the site's page of documents)"""
    facts['odd'] = []
    facts['bytes'] = pdf.squeeze(out, (DIST / f'{kind}-{lang}.html').read_text(), facts['odd'])
    cover = DIST / 'covers' / f'{kind}-{lang}.jpg'
    cover.parent.mkdir(exist_ok=True)
    cover.unlink(missing_ok=True)
    if shutil.which('sips'):                  # (macOS; elsewhere the site draws a cover)
        subprocess.run(['sips', '-s', 'format', 'jpeg', '-s', 'formatOptions', '82', '--resampleWidth', '900' if kind == 'cheat' else '640', str(out), '--out', str(cover)], capture_output=True)
    row = {'file': out.name, 'kind': kind, 'lang': lang, 'version': version, 'bytes': facts['bytes'], 'pages': facts['pages'],
           'cover': f'covers/{cover.name}' if cover.exists() else None}
    with open(DIST / 'pdf.lock', 'w') as lock:   # (the languages may be built at once)
        fcntl.flock(lock, fcntl.LOCK_EX)
        f = DIST / 'pdf.json'
        rows = [r for r in (json.loads(f.read_text()) if f.exists() else []) if r['file'] != out.name and (DIST / r['file']).exists()]
        f.write_text(json.dumps(sorted(rows + [row], key=lambda r: (['manual', 'quick', 'cheat'].index(r['kind']), r['lang'])), indent=1) + '\n')


def report(out, facts, blocks, broken, check):
    miss = sorted(set(blocks.missing))
    print(f'{out.name}: {facts["pages"]} pages, {facts["bytes"] / 1e6:.1f} MB, {facts["marks"]} bookmarks, {len(facts["fonts"])} fonts inside'
          + (f'; ODD BOOKMARKS: {facts["odd"][:6]}' if facts.get('odd') else '')
          + (f'; MISSING {len(miss)}: {", ".join(miss[:12])}' if miss else '') + (f'; BROKEN LINKS: {", ".join(sorted(set(broken))[:12])}' if broken else ''))
    if check and (miss or broken or facts.get('odd')):
        sys.exit(1)


def diagrams(langs):
    d = DIST / 'diagrams'
    d.mkdir(parents=True, exist_ok=True)
    names = sorted(f.stem for f in (DOCS / 'diagrams').glob('*.json') if f.stem != 'index')
    for n in names:
        for lang in langs:
            s = diagram.svg(n, lang)
            (d / f'{n}.{lang}.svg').write_text(s.replace('<defs>', f'<style>{diagram.STYLE}</style><defs>', 1))
    print(f'{len(names)} drawings x {len(langs)} languages in {d}')
    d = DIST / 'panels'
    d.mkdir(parents=True, exist_ok=True)
    for n in panel.variants():
        for lang in langs:
            for theme in ('line', 'dark'):
                (d / f'{n}.{lang}.{theme}.svg').write_text(panel.svg(n, lang, standalone=True, theme=theme))
    print(f'{len(panel.variants())} views of the FM-1 x {len(langs)} languages x 2 in {d}')
    for w in sorted(set(diagram.warnings)):
        print('  !', w)


def main():
    global DIST
    a = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    a.add_argument('parts', nargs='*', default=[])
    a.add_argument('--lang', default='uk,en,ru')
    a.add_argument('--only', default='')
    a.add_argument('--version', default=(DOCS / 'content' / 'version.txt').read_text().strip())
    a.add_argument('--dist', help='another folder for the result (several builds at once)')
    a.add_argument('--check', action='store_true')
    o = a.parse_args()
    DIST = pathlib.Path(o.dist).resolve() if o.dist else DIST
    parts, langs = o.parts or ['diagrams', 'manual', 'quick', 'cheat'], o.lang.split(',')
    if 'diagrams' in parts:
        diagrams(langs)
    for lang in langs:
        if 'manual' in parts:
            manual(lang, o.version, o.only, o.check)
        if 'quick' in parts:
            single('quick', 'Quick_Start', lang, o.version, o.check)
        if 'cheat' in parts:
            single('cheat', 'Cheat_Sheet', lang, o.version, o.check)


if __name__ == '__main__':
    main()
