# SPDX-License-Identifier: MPL-2.0
"""What build.py --check looks for in the finished folder: links and anchors that lead nowhere, addresses of the old site that are
gone, words missing in a language or left in English, marks of a template that nothing filled."""
import json
import re
from collections import Counter
from html.parser import HTMLParser
from pathlib import Path
from urllib.parse import unquote, urldefrag, urlsplit

from .site import CONTENT, HERE

VOID = {'area', 'base', 'br', 'col', 'embed', 'hr', 'img', 'input', 'link', 'meta', 'source', 'track', 'wbr'}
LINKS = ('href', 'src', 'data-src', 'data-audio', 'data-img', 'poster')
MADE_BY_SCRIPT = {'emu/reader/index.html'}                      # (base's own reader pages build their anchors as they run)


class Page(HTMLParser):
    def __init__(self, text):
        super().__init__(convert_charrefs=True)
        self.ids, self.links, self.h1, self.title, self.lang, self.bad, self.robots = [], [], 0, '', '', [], ''
        self.stack, self.canon = [], ''
        self.feed(text)

    def handle_starttag(self, tag, attrs):
        a = dict(attrs)
        if tag not in VOID:
            self.stack.append(tag)
        if tag == 'html':
            self.lang = a.get('lang', '')
        if a.get('id') is not None and 'svg' not in self.stack[:-1]:
            self.ids.append(a['id'])
        elif a.get('id'):
            self.ids.append(None)
        self.h1 += tag == 'h1'
        if tag == 'link' and a.get('rel') == 'canonical':
            self.canon = a.get('href', '')
        if tag == 'meta' and a.get('name') == 'robots':
            self.robots = a.get('content', '')
        if tag == 'img' and 'alt' not in a:
            self.bad.append(f'an image without alt: {a.get("src", "")[:60]}')
        for k in LINKS:
            if a.get(k) and not (tag == 'link' and a.get('rel') == 'alternate' and 0):
                self.links.append(a[k])

    def handle_endtag(self, tag):
        if tag in self.stack:
            while self.stack.pop() != tag:
                pass

    def handle_data(self, d):
        if self.stack and self.stack[-1] == 'title' and 'svg' not in self.stack:
            self.title += d


def shape(v, at=''):
    """every place of a JSON value that holds a text"""
    if isinstance(v, dict):
        for k, x in v.items():
            yield from shape(x, f'{at}.{k}')
    elif isinstance(v, list):
        for i, x in enumerate(v):
            yield from shape(x, f'{at}[{i}]')
    else:
        yield at, v


def words(site):
    """each language has every word English has; none is still English"""
    out, langs = [], list(site.langs)
    plain = lambda t: re.sub(r'`[^`]*`|\[\[[^\]]*\]\]|\]\([^)]*\)|\{[^}]*\}|https?://\S+', ' ', t)
    for f in [Path(f'strings/{langs[0]}.json')] + sorted(x.relative_to(HERE) for x in (CONTENT / langs[0]).rglob('*.json')):
        have = {}
        for l in langs:
            g = HERE / (f'strings/{l}.json' if f.parts[0] == 'strings' else str(f).replace(f'content/{langs[0]}/', f'content/{l}/', 1))
            if not g.exists():
                out.append(f'{g.relative_to(HERE)}: not there')
                continue
            have[l] = {k: v for k, v in shape(json.loads(g.read_text(encoding='utf-8'))) if not k.startswith('.lang.')}
        en = have.get('en', {})
        theirs = 'tools' in f.parts                              # (.t there: the words of base's page, whose English is the page itself)
        every = {k for l, d in have.items() for k in d if not theirs or l != 'en' or not k.startswith('.t.')}
        for l, d in have.items():
            out += [f'{f.name} {l}: no words for {k[1:]}' for k in sorted(every - d.keys()) if not (theirs and l == 'en')]
            for k, t in d.items():
                if l != 'en' and isinstance(t, str) and t == en.get(k) and len(re.findall(r'(?<![A-Za-z])[a-z]{3,}', plain(t))) > 3:
                    out.append(f'{f.name} {l}: {k[1:]} is still English: {t[:50]}')
                if l in ('uk', 'ru') and isinstance(t, str) and re.search('[ыэъё]' if l == 'uk' else '[іїєґ]', t.lower()):
                    out.append(f'{f.name} {l}: {k[1:]} has letters of another language: {t[:50]}')
    return out


def run(site):
    out, root, own = [], site.out, site.conf['url']
    pages = {}
    for f in sorted(root.rglob('*.html')):
        t = f.read_text(encoding='utf-8')
        name = str(f.relative_to(root))
        p = pages[name] = Page(t)
        out += [f'{name}: {b}' for b in dict.fromkeys(p.bad)]
        for m in dict.fromkeys(re.findall(r'\{\{[^}]{1,40}\}\}|<mark>\?[^<]*', re.sub(r'<script.*?</script>|<!--.*?-->', '', t, flags=re.S))):
            out.append(f'{name}: left over: {m}')
        twice = [i for i, n in Counter(i for i in p.ids if i).items() if n > 1]
        if twice:
            out.append(f'{name}: the same id twice: {", ".join(twice[:6])}')
    for path in site.made:
        name = path + 'index.html' if path.endswith('/') or not path else path
        p = pages.get(name)
        if not p:
            out.append(f'{name}: not written')
            continue
        if p.h1 != 1:
            out.append(f'{name}: {p.h1} h1')
        if not p.title.strip() or not p.lang:
            out.append(f'{name}: no title or language')
        if p.canon and p.canon != own + path:
            out.append(f'{name}: canonical is {p.canon}')
    titles = Counter((v['lang'], pages[n].title) for k, v in site.made.items() if (n := k + 'index.html' if k.endswith('/') or not k else k) in pages)
    out += [f'the same title {n} times: {t}' for t, n in titles.items() if n > 1]

    def file_of(url, name):
        u = urlsplit(url)
        if u.scheme or u.netloc:
            if not url.startswith(own):
                return None
            at = root / unquote(urlsplit(url[len(own):]).path)
        elif not u.path:
            return root / name
        elif u.path.startswith('/'):
            at = root / unquote(u.path).removeprefix(urlsplit(own).path)
        else:
            at = (root / name).parent / unquote(u.path)
        return Path(str(at) + '/index.html') if at.is_dir() or str(url).split('#')[0].split('?')[0].endswith('/') else at

    for name, p in pages.items():
        for url in dict.fromkeys(p.links):
            if re.match(r'(data|mailto|javascript|blob|about):', url) or '${' in url or "'" in url:
                continue
            f, frag = file_of(url, name), unquote(urldefrag(url)[1])
            if f is None:
                continue
            f = Path(f).resolve()
            if not f.exists():
                out.append(f'{name}: {url} is not there')
            elif frag and f.suffix == '.html':
                to = str(f.relative_to(root.resolve()))
                if to not in MADE_BY_SCRIPT and frag not in pages[to].ids and not frag.startswith((':', '/')):
                    out.append(f'{name}: {url}: no such place on {to}')
    # the old site: each of its pages and their anchors
    for name, ids in site.before.items():
        if not (root / name).exists():
            if name not in site.dropped:
                out.append(f'the old address {name} is gone')
        elif ids:
            t = (root / name).read_text(encoding='utf-8')
            gone = [i for i in ids if not i.startswith('tk-') and i not in pages[name].ids and f'id="{i}"' not in t]
            if gone:
                out.append(f'{name}: old anchors gone: {", ".join(gone[:12])}{" .." if len(gone) > 12 else ""}')
    listed = re.findall(r'<loc>([^<]+)</loc>', (root / 'sitemap.xml').read_text(encoding='utf-8'))
    for u in listed:
        if not file_of(u, '').exists():
            out.append(f'sitemap.xml: {u} is not there')
    for l in site.langs:
        for id_, *_ in json.loads((root / f'assets/search.{l}.json').read_text(encoding='utf-8')):
            f, frag = file_of(id_, 'index.html'), urldefrag(id_)[1]
            if not f.exists() or frag and frag not in pages[str(f.resolve().relative_to(root.resolve()))].ids:
                out.append(f'search {l}: {id_} leads nowhere')
    return out + words(site)
