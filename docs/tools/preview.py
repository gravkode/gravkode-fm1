#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
"""One page to look at all of a version before it is public, for the owner, in Russian: docs/dist/index.html.

    python3 docs/build.py && python3 docs/tools/preview.py [--site http://localhost:8772] [--music http://localhost:8770]

The books, the pictures, the drawings, the lessons, the packs and the reports are taken as they lie in docs/; the music and the site are played
from their own local servers. What waits for the owner's word is docs/content/questions.json. Nothing here goes to the public site."""
import argparse
import html
import json
import re
import shutil
import sys
from pathlib import Path

DOCS = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(DOCS))
from lib.md import Doc                                    # noqa: E402

ROOT, DIST = DOCS.parent, DOCS / 'dist'
STYLES = [('techno', 'TECHNO'), ('dub-techno', 'DUB TECHNO'), ('ambient', 'AMBIENT'), ('electro', 'ELECTRO'), ('hard-techno', 'HARD TECHNO'), ('acid-techno', 'ACID TECHNO')]
REPORTS = [('docs/PROGRESS_1.7.0.md', 'Журнал работы'), ('docs/TEST_REPORT_1.7.0.md', 'Отчёт о тестах'), ('docs/PERFORMANCE_1.7.0.md', 'Память и нагрузка, 1.6 и 1.7'),
           ('docs/SOUND_REPORT_1.7.0.md', 'Отчёт о звуке'), ('docs/FACTORY_SOUND_DESIGN.md', 'Как сделаны демо'), ('docs/AUDIT_1.6.0.md', 'Аудит 1.6'), ('terykons/docs/RELEASE_1.7.0.md', 'Черновик новости о выпуске')]
KIND = {'manual': 'Руководство', 'quick': 'Быстрый старт', 'cheat': 'Шпаргалка'}
esc = html.escape
whole = lambda t: esc(t).replace('FM-1', '<span class="nb">FM-1</span>')
said = lambda t: t.get('ru') or t.get('en') if isinstance(t, dict) else t
load = lambda f: json.loads(Path(f).read_text(encoding='utf-8'))
CSS = """
:root{color-scheme:dark;--bg:#0c0b0f;--card:#17141a;--line:#3a333c;--ink:#f4ead7;--dim:#b9ae9f;--amber:#ffb03a;--good:#7fd6a0}
*{box-sizing:border-box}body{margin:0;background:var(--bg);color:var(--ink);font:18px/1.55 "Barlow",system-ui,sans-serif}
main,header>div,nav>div{max-width:1240px;margin:0 auto;padding:0 24px}h1,h2,h3{font-family:"Barlow Semi Condensed",sans-serif;line-height:1.15;margin:0}
header{padding:56px 0 28px}h1{font-size:clamp(34px,5vw,54px)}header p{max-width:760px;margin:12px 0 0;color:var(--dim)}h2{font-size:32px;margin:0 0 18px}h3{font-size:22px}
nav{position:sticky;top:0;z-index:2;background:rgba(12,11,15,.96);border-block:1px solid var(--line)}nav>div{display:flex;flex-wrap:wrap}nav a{padding:12px 16px 12px 0;color:var(--ink);text-decoration:none;font-weight:600}nav a:hover{color:var(--amber)}
section{padding:44px 0 8px;scroll-margin-top:50px}a{color:var(--amber);text-underline-offset:.18em}:focus-visible{outline:3px solid var(--amber);outline-offset:3px;border-radius:6px}
ul.q{list-style:none;margin:0;padding:0;border-top:1px solid var(--line)}ul.q li{display:grid;grid-template-columns:minmax(0,1fr) auto;gap:6px 28px;align-items:center;padding:16px 0;border-bottom:1px solid var(--line)}ul.q p{margin:4px 0 0;color:var(--dim);grid-column:1}ul.q h3{grid-column:1}ul.q .go{grid-row:1/3;grid-column:2}
.go{display:inline-block;padding:11px 18px;border:2px solid var(--amber);border-radius:12px;color:var(--ink);text-decoration:none;font-weight:600;white-space:nowrap}.go:hover{background:var(--amber);color:#1a1005}
.row{display:flex;flex-wrap:wrap;gap:12px}.books{display:grid;grid-template-columns:repeat(auto-fill,minmax(170px,1fr));gap:28px 22px}.books img{width:100%;border-radius:6px;display:block;margin-bottom:10px}.books a{text-decoration:none;color:var(--ink)}.books span{display:block;color:var(--dim);font-size:16px}
.music{display:grid;gap:0;border-top:1px solid var(--line)}.music>div{display:grid;grid-template-columns:170px repeat(2,minmax(0,1fr));gap:8px 24px;align-items:center;padding:14px 0;border-bottom:1px solid var(--line)}.music label{display:grid;gap:4px;color:var(--dim);font-size:16px}audio{width:100%;height:40px}
.art{columns:3 300px;column-gap:16px}.art a{display:block;margin:0 0 16px;break-inside:avoid}.art img{width:100%;display:block;border-radius:8px}
.dg{display:grid;grid-template-columns:repeat(auto-fill,minmax(270px,1fr));gap:18px}.dg a{display:block;color:var(--ink);text-decoration:none}.dg img{width:100%;height:170px;object-fit:contain;background:#fff;border-radius:8px;padding:10px;display:block;margin-bottom:6px}.dg span{font-size:16px;color:var(--dim)}
details{border-top:1px solid var(--line)}details:last-of-type{border-bottom:1px solid var(--line)}summary{cursor:pointer;padding:14px 0;font:600 21px/1.3 "Barlow Semi Condensed",sans-serif}.rep{max-width:980px;padding:0 0 24px}.rep h1,.rep h2,.rep h3{font-size:22px;margin:22px 0 8px}.rep table{border-collapse:collapse;margin:12px 0;font-size:16px;display:block;overflow-x:auto}.rep :is(td,th){text-align:left;vertical-align:top;padding:7px 14px 7px 0;border-bottom:1px solid var(--line)}
code,.scr{font-family:"Barlow Semi Condensed",sans-serif;font-weight:600;color:var(--amber)}kbd{font:600 15px/1 "Barlow Semi Condensed",sans-serif;border:1px solid var(--dim);border-radius:5px;padding:2px 6px}.dim{color:var(--dim)}.nb{white-space:nowrap}
@media(max-width:760px){ul.q li,.music>div{grid-template-columns:minmax(0,1fr)}ul.q .go{grid-row:auto;grid-column:1;justify-self:start}}
"""


class Plain:
    """the reports are plain Markdown: no pictures of ours in them"""
    def __getattr__(self, name):
        if name.startswith('b_'):
            return lambda *a: ''
        raise AttributeError(name)


def table(rows):
    cells = [[c.strip() for c in re.split(r'(?<!\\)\|', r.strip().strip('|'))] for r in rows if not re.fullmatch(r'\|?[\s:|-]+\|?', r.strip())]
    line = Doc(Plain()).line
    tr = lambda r, t: '<tr>' + ''.join(f'<{t}>{line(c)}</{t}>' for c in r) + '</tr>'
    return '<table>' + tr(cells[0], 'th') + ''.join(tr(r, 'td') for r in cells[1:]) + '</table>'


def report(f):
    out, line, text = [], Doc(Plain()).line, re.sub(r'<!--.*?-->', '', f.read_text(encoding='utf-8'), flags=re.S)
    text = re.sub(r'!\[[^\]]*\]\([^)]*\)', '', text)
    text = re.sub(r'\[([^\]]+)\]\((?!https?:)[^)]*\)', r'\1', text)           # (a link to another file of the repository leads nowhere here)
    for b in re.split(r'\n\s*\n', text):
        b = b.strip('\n')
        if not b.strip():
            continue
        if m := re.match(r'(#+) (.*)', b):
            out.append(f'<h3>{line(m.group(2))}</h3>')
            b = b[m.end():].strip('\n')
            if not b:
                continue
        if b.lstrip().startswith('|'):
            out.append(table(b.split('\n')))
        elif re.match(r'\s*([-*]|\d+\.) ', b):
            out.append('<ul>' + ''.join(f'<li>{line(" ".join(x.split()))}</li>' for x in re.split(r'(?m)^\s*(?:[-*]|\d+\.) ', b) if x.strip()) + '</ul>')
        elif b.startswith('```'):
            out.append(f'<pre>{esc(b.strip("`"))}</pre>')
        else:
            out.append(f'<p>{line(" ".join(b.split()))}</p>')
    return '\n'.join(out)


def main():
    a = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    a.add_argument('--site', default='http://localhost:8772')
    a.add_argument('--music', default='http://localhost:8770')
    o = a.parse_args()
    version = (DOCS / 'content/version.txt').read_text().strip()
    at = {'site': o.site, 'music': o.music}
    see = DIST / 'preview'
    shutil.rmtree(see, ignore_errors=True)
    (see / 'art').mkdir(parents=True)
    fonts = ROOT / 'base/web/fonts'
    shutil.copytree(fonts, see / 'fonts')
    css = (fonts / 'fonts.css').read_text().replace('url(', 'url(preview/fonts/')
    out = []
    sec = lambda i, h, body: out.append((i, h, f'<section id="{i}"><h2>{h}</h2>{body}</section>'))
    q = load(DOCS / 'content/questions.json')
    sec('ask', 'Ждёт твоего слова', '<ul class="q">' + ''.join(f'<li><h3>{esc(x["h"])}</h3><p>{whole(x["t"])}</p>' + (f'<a class="go" href="{esc(x["to"].format(**at))}">{esc(x["see"])}</a>' if x.get('to') else '') + '</li>' for x in q) + '</ul>')
    go = lambda to, t: f'<a class="go" href="{esc(to)}">{esc(t)}</a>'
    sec('site', 'Сайт', '<div class="row">' + ''.join(go(o.site + p, t) for p, t in (('/', 'Українська'), ('/en/', 'English'), ('/ru/', 'Русский'), ('/es/', 'Español'), ('/fr/', 'Français'), ('/de/', 'Deutsch'), ('/emu/?lang=ru', 'Эмулятор'), ('/ru/packs/', 'Наборы музыки'), ('/ru/docs/', 'Документация'))) + '</div>')
    books = load(DIST / 'pdf.json')
    order = {'uk': 0, 'en': 1, 'ru': 2}
    books.sort(key=lambda b: (list(KIND).index(b['kind']), order[b['lang']]))
    sec('books', 'Книги', '<div class="books">' + ''.join(f'<a href="{b["file"]}"><img src="{b["cover"]}" alt="" loading="lazy">{KIND[b["kind"]]}, {({"uk": "украинский", "en": "английский", "ru": "русский"})[b["lang"]]}<span>{b["pages"]} стр., {b["bytes"] / 1e6:.1f} МБ</span></a>' for b in books) + '</div>')
    song = lambda s, n: f'<label>{n}<audio controls preload="none" src="{o.site}/audio/{s}.mp3"></audio></label>'
    sec('music', 'Музыка', '<div class="music">' + ''.join(f'<div><h3>{t}</h3>{song(s, "Демо")}{song(s + "-song", "Песня")}</div>' for s, t in STYLES) + f'</div><p style="margin-top:18px">{go(o.music + "/", "Было и стало, все варианты")}</p>')
    les = [load(f) for f in sorted((DOCS / 'content/academy').glob('[0-9][0-9]-*.json'))]
    made = {f.stem for f in (DOCS / 'content/academy/made').glob('*.json')}
    names = {int(f.name[:2]): f.stem for f in (DOCS / 'content/academy').glob('[0-9][0-9]-*.json')}
    les = [x for x in les if names[x['n']] in made]
    sec('academy', 'Академия', f'<p class="dim">Готово {len(les)} уроков из 60. Каждый можно пройти в браузере.</p><div class="row">{go(o.site + "/ru/academy/", "Все уровни")}</div>' + ''.join(f'<details><summary>Уровень {k}: {sum(x["level"] == k for x in les)}</summary><ul>' + ''.join(f'<li><a href="{o.site}/ru/academy/{names[x["n"]][3:]}/">{x["n"]}. {esc(x["text"]["ru"]["title"])}</a></li>' for x in les if x['level'] == k) + '</ul></details>' for k in range(1, 7) if any(x['level'] == k for x in les)))
    pics = []
    for f in sorted((DOCS / 'art/pick').glob('*.jpg')):
        shutil.copy(f, see / 'art' / f.name)
        pics.append(f'<a href="preview/art/{f.name}"><img src="preview/art/{f.name}" alt="{esc(f.stem)}" loading="lazy"></a>')
    spent = sum(x['price'] for x in load(DOCS / 'art/ledger.json'))
    sec('art', 'Картинки', f'<p class="dim">{len(pics)} картинок. Потрачено {spent:.2f} $ из 10.</p><div class="art">{"".join(pics)}</div>')
    fig = [(f'diagrams/{f.stem}.ru.svg', said(load(f).get('title'))) for f in sorted((DOCS / 'diagrams').glob('[0-9][0-9]-*.json'))]
    view = [(f'panels/{f.stem}.ru.line.svg', said(load(f).get('title')) or f.stem) for f in sorted((DOCS / 'panels').glob('*.json'))]
    cards = lambda x: '<div class="dg">' + ''.join(f'<a href="{s}"><img src="{s}" alt="" loading="lazy"><span>{esc(t or s)}</span></a>' for s, t in x if (DIST / s).exists()) + '</div>'
    sec('drawings', 'Схемы и рисунок FM-1', cards(view) + f'<h3 style="margin:34px 0 16px">{len(fig)} схем</h3>' + cards(fig))
    sec('reports', 'Отчёты', ''.join(f'<details><summary>{t}</summary><div class="rep">{report(ROOT / f)}</div></details>' for f, t in REPORTS if (ROOT / f).exists()))
    nav = ''.join(f'<a href="#{i}">{h}</a>' for i, h, _ in out)
    page = (f'<!doctype html><html lang="ru"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><meta name="robots" content="noindex"><title>Terykons {version}: всё на одной странице</title>'
            f'<style>{css}{CSS}</style></head><body><header><div><h1>Terykons {version}</h1><p>Всё, что готово к выпуску, на одной странице. Наружу ничего не ушло: сайт и релиз остались на 1.6.1. На твоём <span class="nb">FM-1</span> стоит тестовая сборка 1.7.0.</p></div></header><nav aria-label="Разделы"><div>{nav}</div></nav>'
            f'<main>{"".join(b for _, _, b in out)}</main><footer style="height:80px"></footer>'
            '<script>document.addEventListener("play",e=>document.querySelectorAll("audio").forEach(a=>{if(a!==e.target)a.pause()}),true)</script></body></html>')
    (DIST / 'index.html').write_text(page, encoding='utf-8')
    print(f'{DIST / "index.html"}: {len(books)} books, {len(les)} lessons, {len(pics)} pictures, {len(fig)} drawings, {len(q)} questions')


if __name__ == '__main__':
    main()
