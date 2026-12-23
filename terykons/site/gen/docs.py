# SPDX-License-Identifier: MPL-2.0
"""The documentation in the browser: the chapters of docs/content/manual (the same text the PDFs are made of, through the same
converter), each a page of its own; the PDFs' cards; the search's index, one file a language.

A chapter's address is docs/manual/NAME/, NAME its file's without the number, the same in every language. [text](#id) finds the
chapter that has the heading. A language that has not a chapter yet is given the English one, marked so, or none."""
import html
import json
import pathlib
import re

from . import seo
from . import site as base
from .parts import tidy
from .site import CONTENT, DOCS, SiteBlocks, SiteDoc, load

BOOK = DOCS / 'content' / 'manual'
KINDS = ['manual', 'quick', 'cheat']
NAMES = {'Terykons_User_Manual': 'manual', 'Terykons_Quick_Start': 'quick', 'Terykons_Cheat_Sheet': 'cheat'}
CODES = {'UA': 'uk'}


def once(h):
    """a heading's id that comes twice in a chapter: the second gets a number"""
    seen = {}

    def one(m):
        n = seen[m.group(2)] = seen.get(m.group(2), 0) + 1
        return m.group(0) if n == 1 else f'{m.group(1)}id="{m.group(2)}-{n}"'
    return re.sub(r'(<h[1-6] )id="([^"]+)"', one, h)


class ChapterDoc(SiteDoc):
    own = ()

    def link(self, m):
        text, to = m.group(1), html.unescape(m.group(2))
        if to.startswith(self.site.conf['url']):
            return f'<a href="{self.site.up(self.here)}{html.escape(to[len(self.site.conf["url"]):])}">{text}</a>'
        if to.startswith('#') and to[1:] not in self.own:
            at = self.site.chapters.get((self.lang, to[1:]))
            if not at:
                self.site.notes.append(f'{self.here}: {to} is in no chapter yet')
                return text
            return f'<a href="{self.site.up(self.here)}{at}{to}">{text}</a>'
        return super().link(m)


class ChapterBlocks(SiteBlocks):
    def b_diagram(self, name, text='', mode=''):
        if not name.startswith('engine-') or not (DOCS / 'diagrams' / f'{name}.json').exists():
            return super().b_diagram(name, text, mode)
        f = f'assets/dg/{name}.{self.lang}.img.svg'      # (27 of them on one page: files of their own, fetched as they come near)
        if f not in self.site.copied:
            s = base.diagram.svg(name, self.lang)
            self.site.write(f, s.replace('<defs>', f'<style>{base.diagram.STYLE}</style><defs>', 1))
            self.site.copied[f] = re.search(r'viewBox="[\d.-]+ [\d.-]+ ([\d.]+) ([\d.]+)"', s).groups()
        w, h = self.site.copied[f]
        t = re.search(r'<title[^>]*>(.*?)</title>', (self.site.out / f).read_text(encoding='utf-8'), re.S)
        return f'<figure class="wide drawing"><img class="dg" src="{self.site.up(self.here)}{f}" width="{float(w):.0f}" height="{float(h):.0f}" alt="{html.escape(html.unescape(t.group(1)) if t else name, quote=True)}" loading="lazy"></figure>'

    def b_qr(self, args, *_):
        to, _, text = args.partition(' ')
        if to.startswith(self.site.conf['url']):
            to = to[len(self.site.conf['url']):]
        if not to.startswith('http'):
            tool = to.strip('/').split('#')[0]
            to = self.site.to(tool, self.lang, self.here) if tool in self.site.tools else self.site.up(self.here) + to
        return f'<p class="acts"><a class="btn small" href="{html.escape(to)}">{html.escape(text)}</a></p>'


def plan(site):
    """which chapters there are, and which has each heading"""
    site.book, site.chapters, site.texts = load(BOOK / 'manual.json')['parts'], {}, {}
    for lang in site.langs:
        for part in site.book:
            for name in part['chapters']:
                f = BOOK / lang / f'{name}.md'
                if not f.exists():
                    continue
                t = f.read_text(encoding='utf-8')
                where = site.langs[lang]['lang']['prefix'] + 'docs/manual/' + name.split('-', 1)[1] + '/'
                heads = re.findall(r'^(#{1,4}) (.+?)\s*\{#([\w-]+)\}\s*$', re.sub(r'^```.*?^```', '', t, flags=re.S | re.M), re.M)
                if not heads or len(heads[0][0]) != 1:
                    raise SystemExit(f'{f}: does not begin with # Title {{#id}}')
                site.texts[lang, name] = (where, t, heads)
                for _, _, i in heads:
                    if (lang, i) in site.chapters:
                        site.notes.append(f'docs/content/manual/{lang}: #{i} is in two chapters')
                    site.chapters[lang, i] = where
                for i in re.findall(r'\{\{engine ([^}]+)\}\}', t):
                    site.chapters[lang, 'engine-' + i.strip().lower().replace(' ', '-')] = where


def have(site, lang):
    """the book for a reader of a language: [(part's title, [(number, title, address, its language)])]"""
    out, n = [], 0
    for part in site.book:
        rows = []
        for name in part['chapters']:
            n += 1
            l = next((l for l in (lang, site.fallback) if (l, name) in site.texts), None)
            if l:
                where, _, heads = site.texts[l, name]
                rows.append((n, name, plain(site, l, heads[0][1]), where, l))
        if rows:
            out.append((part['title'].get(lang) or site.words(lang, 'docs')['parts'][site.book.index(part)], rows))
    return out


def plain(site, lang, t):
    return html.unescape(re.sub(r'<[^>]+>', '', SiteDoc(site, lang, '', SiteBlocks(site, lang, '')).line(t)))


def contents(site, lang, here, now=None, heads=()):
    """the book's list of chapters, the one that is open with its own headings"""
    out = []
    for title, rows in have(site, lang):
        li = ''
        for n, name, t, where, l in rows:
            me = name == now
            short = f' <small>{site.langs[l]["lang"]["short"]}</small>'
            sub = '<ul>' + ''.join(f'<li><a href="#{i}">{html.escape(x)}</a></li>' for k, i, x in heads if k == 2) + '</ul>' if me and heads else ''
            li += (f'<li><a href="{"#main" if me else site.up(here) + where}"{" aria-current=page" if me else ""}{f" hreflang={l}" if l != lang else ""}><i>{n}</i><span>{html.escape(t)}'
                   f'{short if l != lang else ""}</span></a>{sub}</li>')
        if now:
            out.append(f'<details class="part"{" open" if any(r[1] == now for r in rows) else ""}><summary>{html.escape(title)}</summary><ol>{li}</ol></details>')
        else:
            out.append(f'<section><h3>{html.escape(title)}</h3><ol>{li}</ol></section>')
    return ''.join(out)


def sections(h):
    """a chapter's HTML -> [(id, title, text)] by its headings, for the search"""
    h = re.sub(r'<svg\b.*?</svg>|<style.*?</style>|<figure class="grid.*?</figure>', ' ', h, flags=re.S)
    parts = re.split(r'<h[1-4] id="([\w-]+)">(.*?)</h[1-4]>', h, flags=re.S)
    clean = lambda t: re.sub(r'\s+', ' ', html.unescape(re.sub(r'<[^>]+>', ' ', re.sub(r'</?(?:kbd|span|b|i|a)\b[^>]*>', '', t)))).strip()
    return [(parts[k], clean(parts[k + 1]), clean(parts[k + 2])) for k in range(1, len(parts), 3)]


def chapters(site, put):
    order = [n for p in site.book for n in p['chapters']]
    for (lang, name), (where, text, heads) in site.texts.items():
        blocks = ChapterBlocks(site, lang, where)
        d = ChapterDoc(site, lang, where, blocks)
        d.own = {i for _, _, i in heads} | {i for i in ('engine-' + e.strip().lower().replace(' ', '-') for e in re.findall(r'\{\{engine ([^}]+)\}\}', text))}
        h = once(base.whole(tidy(d.convert(text))))
        for m in dict.fromkeys(blocks.missing):
            site.notes.append(f'chapter {lang}/{name}: no {m}')
        _, ident, title = d.heads[0]
        title = html.unescape(title)
        h = re.sub(r'^\s*<h1 id="[^"]+">.*?</h1>', '', h, count=1, flags=re.S)
        for i, t, x in sections(f'<h1 id="{ident}">{html.escape(title)}</h1>' + h):
            site.found.append((lang, where, i, t, x, title))
        first = re.search(r'<p>(.*?)</p>', h, re.S)
        lead = re.sub(r'\s+', ' ', html.unescape(re.sub(r'<[^>]+>', '', first.group(1)))) if first else title
        lead = seo.cut(lead)
        mine = [k for k in order if (lang, k) in site.texts]
        i = mine.index(name)
        near = lambda k: {'to': site.up(where) + site.texts[lang, k][0], 'h': plain(site, lang, site.texts[lang, k][2][0][1])}
        n = order.index(name) + 1
        k = next(k for k, p in enumerate(site.book) if name in p['chapters'])
        w = site.words(lang, 'docs')
        ctx = {'_lang': lang, '_here': where, '_page': 'chapter', '_what': f'{lang}/{name}', '_up': site.up(where), 'ident': ident, 'title': title, 'n': n, 'part': site.book[k]['title'].get(lang) or w['parts'][k],
               'body': h, 'list': contents(site, lang, where, name, [(k, a, html.unescape(b)) for k, a, b in d.heads[1:]]), 'contents': w['contents'], 'search': w['search'], 'find': w['find'],
               'home': site.to('home', lang, where), 'home_t': site.s(lang, 'nav.home'), 'docs': site.to('docs', lang, where), 'docs_t': site.s(lang, 'nav.docs'),
               'prev': near(mine[i - 1]) if i else None, 'next': near(mine[i + 1]) if i + 1 < len(mine) else None, 'prev_t': w['prev'], 'next_t': w['next']}
        langs = {l: site.texts[l, name][0] for l in site.langs if (l, name) in site.texts}
        put(site, where, lang, langs, 'chapter', f'{title} · {site.s(lang, "nav.docs")} · Terykons', lead, site.render('chapter', ctx),
            {'scripts': ['docs.js'], 'seo': seo.fit(title, site.s(lang, 'seo.chapter')), 'day': seo.day(site, [BOOK / lang / f'{name}.md']), 'name': title, 'way': seo.way(site, lang, 'docs')})


# ---- the PDFs
def pdfs(site):
    """[{file, kind, lang, version, bytes, pages, cover}]: docs/dist/pdf.json, or without it what lies in docs/dist"""
    d = DOCS / 'dist'
    f = d / 'pdf.json'
    if f.exists():
        rows = load(f)
        rows = rows['files'] if isinstance(rows, dict) else rows
    else:
        site.notes.append('no docs/dist/pdf.json yet: the PDFs are read from docs/dist themselves')
        from lib import pdf
        rows, v = [], (DOCS / 'content' / 'version.txt').read_text().strip()
        for p in sorted(d.glob('Terykons_*.pdf')):
            name, _, code = p.stem.rpartition('_')
            if name in NAMES:
                x = pdf.facts(p)
                rows.append({'file': p.name, 'kind': NAMES[name], 'lang': CODES.get(code, code.lower()), 'version': v, 'bytes': x['bytes'], 'pages': x['pages'], 'cover': f'../art/pick/cover-{NAMES[name]}.jpg'})
    out = []
    for r in rows:
        p = d / r['file']
        if not p.exists() or r['kind'] not in KINDS:
            site.notes.append(f'pdf.json: {r["file"]} is not there, or its kind {r["kind"]} is not known')
            continue
        site.asset_as(p, 'docs/pdf/' + p.name)
        c = next((q for q in ((d / r['cover']), DOCS / r['cover'], DOCS.parent / r['cover']) if r.get('cover') and q.is_file()), None)
        out.append({**r, 'href': 'docs/pdf/' + p.name, 'img': site.asset(c, 'covers') if c else ''})
    return out


def halves(rows):
    return {'first': rows[:1], 'more': {'list': rows[1:]} if rows[1:] else None}


def page(site, lang, here, w):
    """what theme/pages/docs.html asks for"""
    cards, order, up = [], list(dict.fromkeys([lang, site.fallback, *site.langs])), site.up(here)
    rows = pdfs(site)
    dec = site.langs[lang]['lang'].get('comma', '.')
    for kind in KINDS:
        have_ = sorted((r for r in rows if r['kind'] == kind and r['lang'] in order), key=lambda r: order.index(r['lang']))
        if not have_:
            continue
        r = have_[0]
        name = w['pdf'][kind][0]
        cards.append({'name': name, 't': w['pdf'][kind][1], 'img': up + r['img'] if r['img'] else '', 'wh': 'width="{}" height="{}"'.format(*seo.size(site.copied[r['img']])) if r['img'] else '', 'mine': r['lang'] == lang, 'kind': kind,
                      **halves([{'href': up + x['href'], 'file': x['file'], 'l': site.langs[x['lang']]['lang']['name'], 'lc': x['lang'],
                                 'facts': w['facts'].replace('{v}', str(x['version'])).replace('{n}', str(x['pages'])).replace('{mb}', f'{x["bytes"] / 1e6:.1f}'.replace('.', dec)), 'name': name} for x in have_])})
    if not cards:
        site.notes.append('no PDF for the documentation page yet')
    return {'cards': cards, 'book': contents(site, lang, here), 'index': f'{up}assets/search.{lang}.json', 'top_': up}


def index(site):
    """assets/search.LANG.json: [[address, title, whose, text], ..], a language's own pages and chapters, then the English chapters it has not"""
    for lang in site.langs:
        rows, own = [], {name for l, name in site.texts if l == lang}
        lent = {site.texts[l, n][0] for l, n in site.texts if l == site.fallback and n not in own}
        for l, here, ident, title, text, *whose in site.found:
            if l == lang or lang != site.fallback and here in lent:
                t = html.unescape(re.sub(r'\[\[([^\]]+)\]\]|`([^`]+)`|\*\*(.+?)\*\*|\[([^\]]+)\]\([^)]*\)', lambda m: next(g for g in m.groups() if g), text))
                name = whose[0] if whose else site.made.get(here, {}).get('title', '').replace(' · Terykons', '')
                rows.append([f'{here}#{ident}', re.sub(r'[`\[\]*]', '', title), name if name != title else '', t[:1500], *([l.upper()] if l != lang else [])])
        site.write(f'assets/search.{lang}.json', json.dumps(rows, ensure_ascii=False, separators=(',', ':')))
