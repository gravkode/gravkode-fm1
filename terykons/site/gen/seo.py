# SPDX-License-Identifier: MPL-2.0
"""What a search engine reads of the site and a visitor does not see: a page's title and description cut to what a result
shows, its structured data (JSON-LD), the sitemap with the day each page's words last changed, robots.txt, llms.txt.

Nothing here says more than the page itself does. No rating is made up: Google shows a program's card only with one."""
import html
import json
import re
import struct
import subprocess

from .site import APP, CONTENT, DOCS, HERE, ROOT, load

TITLE, TEXT = 60, 158                             # (what a result shows of a title and of a description, in letters)


# ---- titles and descriptions
def fit(title, tails):
    """title with the first of the tails that leaves it whole in a result; the last one if none does"""
    return next((title + t for t in tails if len(title + t) <= TITLE), title + tails[-1])


def cut(text, n=TEXT):
    """as many whole sentences as go into n letters; when the first alone is too long, words and an ellipsis"""
    text = re.sub(r'\s+', ' ', text).strip()
    if len(text) <= n:
        return text
    ends = [m.end() for m in re.finditer(r'[.!?…](?= )', text) if m.end() <= n]
    if ends and ends[-1] >= 70:
        return text[:ends[-1]]
    return text[:n - 1].rsplit(' ', 1)[0].rstrip(',;:.(– ') + '…'


def size(f):
    """(width, height) of a PNG, a GIF or a JPEG"""
    b = f.read_bytes()
    if b[:4] == b'\x89PNG':
        return struct.unpack('>II', b[16:24])
    if b[:3] == b'GIF':
        return struct.unpack('<HH', b[6:10])
    at = 2
    while at < len(b):
        mark, n = b[at + 1], struct.unpack('>H', b[at + 2:at + 4])[0]
        if 0xC0 <= mark <= 0xCF and mark not in (0xC4, 0xC8, 0xCC):
            h, w = struct.unpack('>HH', b[at + 5:at + 9])
            return w, h
        at += 2 + n
    raise SystemExit(f'{f}: no size in it')


# ---- when a page's words last changed
def days():
    """{file: the day of its last commit}; nothing outside a git checkout"""
    r = subprocess.run(['git', '-C', str(ROOT), '-c', 'core.quotepath=off', 'log', '--format=%x00%cs', '--name-only', '--', 'docs', 'terykons'], capture_output=True, text=True)
    out, day = {}, ''
    for line in r.stdout.splitlines() if r.returncode == 0 else []:
        if line.startswith('\0'):
            day = line[1:]
        elif line:
            out.setdefault(line, day)
    return out


def day(site, files):
    if not hasattr(site, 'days'):
        site.days = days()
    return max((site.days.get(f.relative_to(ROOT).as_posix(), '') for f in files), default='')


SOURCES = {'home': ['content/changelog.json'], 'engines': [DOCS / 'data/engines.json', DOCS / 'content/words/engines.json'], 'music': ['content/pieces.json'], 'visuals': [*sorted((HERE / 'stage').glob('*.js'))], 'packs': ['content/packs.json', DOCS / 'data/presets.json'],
           'story': ['photos/photos.json'], 'midi': [DOCS / 'data/midi.json'], 'panel': [DOCS / 'data/controls.json', DOCS / 'content/words/shortcuts.json'], 'signal': [DOCS / 'data/params.json'], 'changelog': ['content/changelog.json']}


def sources(page, lang):
    return [CONTENT / lang / f'{page}.json', *(HERE / f if isinstance(f, str) else f for f in SOURCES.get(page, []))]


def released():
    return next((x['date'] for x in load(CONTENT / 'changelog.json') if x.get('date')), '')


# ---- structured data
def org(site):
    u = site.conf['url']
    return {'@type': 'Organization', '@id': f'{u}#gravcode', 'name': 'GRAVCODE', 'url': u, 'logo': f'{u}assets/icon.svg', 'sameAs': site.conf['same']}


def software(site, lang, description):
    u = site.conf['url']
    return {'@type': 'SoftwareApplication', '@id': f'{u}#terykons', 'name': 'Terykons', 'description': description, 'url': u + site.path('home', lang), 'applicationCategory': 'MultimediaApplication',
            'applicationSubCategory': 'Synthesizer firmware', 'operatingSystem': 'M-VAVE FM-1', 'softwareVersion': site.version, 'dateModified': released(), 'isAccessibleForFree': True,
            'offers': {'@type': 'Offer', 'price': '0', 'priceCurrency': 'USD'}, 'license': 'https://www.gnu.org/licenses/gpl-3.0.html', 'downloadUrl': u + site.tools['install'],
            'releaseNotes': u + site.path('changelog', lang), 'softwareHelp': {'@type': 'WebPage', 'url': u + site.path('docs', lang)}, 'sameAs': site.conf['repo'], 'image': f'{u}assets/img/card.png', 'author': {'@id': f'{u}#gravcode'}}


def photos(site):
    """the story's photos, each with its author and licence, as the page prints them"""
    u, out = site.conf['url'], []
    for k, p in load(HERE / 'photos' / 'photos.json').items():
        name = f'assets/photos/{p.get("file", k + ".jpg")}'
        if name in site.copied and p.get('by'):
            by = p['by']['en'] if isinstance(p['by'], dict) else p['by']
            out.append({'@type': 'ImageObject', 'contentUrl': u + name, 'creator': {'@type': 'Organization', 'name': by}, 'creditText': by, **({'license': p['licurl']} if p.get('licurl') else {}), 'acquireLicensePage': p['page']})
    return out


def pieces(site, lang):
    u, w = site.conf['url'], load(CONTENT / 'pieces.json')['pieces']
    iso = lambda s: f'PT{int(s // 60)}M{round(s % 60)}S'
    return {'@type': 'ItemList', 'itemListElement': [{'@type': 'ListItem', 'position': i + 1, 'item': {'@type': 'MusicRecording', 'name': f'{p["title"]} ({p["style"]})', 'genre': p['style'].capitalize(),
            'duration': iso(p['song']['seconds']), 'byArtist': {'@id': f'{u}#gravcode'}, 'audio': {'@type': 'AudioObject', 'contentUrl': f'{u}audio/{p["song"]["file"]}', 'encodingFormat': 'audio/mpeg'}}} for i, p in enumerate(w)]}


def answers(site, ctx, w):
    """the questions of a page told in sections, as they stand on it"""
    plain = lambda t: html.unescape(re.sub(r'<[^>]+>', '', site.line(ctx, t)))
    return [{'@type': 'Question', 'name': plain(x['q']), 'acceptedAnswer': {'@type': 'Answer', 'text': ' '.join(plain(t) for t in (x['a'] if isinstance(x['a'], list) else [x['a']]))}}
            for s in w['sections'] for b in s.get('b', []) for x in b.get('qa', [])]


KINDS = {'story': 'Article', 'chapter': 'TechArticle', 'lesson': 'LearningResource', 'faq': 'FAQPage', **{k: 'CollectionPage' for k in ('docs', 'guide', 'academy', 'music', 'packs')}}


def data(site, page, lang, path, title, description, more):
    """the page's JSON-LD: what it is, where it stands (the crumbs), whose it is; the front page has the program itself"""
    u = site.conf['url']
    me, kind, title = u + path, KINDS.get(page, 'WebPage'), more.get('name', title)
    x = {'@type': kind, '@id': me, 'url': me, 'name': title, 'description': description, 'inLanguage': lang, 'isPartOf': {'@id': f'{u}#site'}, 'publisher': {'@id': f'{u}#gravcode'}}
    if more.get('day'):
        x['dateModified'] = more['day']
    if 'Article' in kind:
        x.update(headline=title, author={'@id': f'{u}#gravcode'}, image=f'{u}assets/img/card.png', mainEntityOfPage=me)
    x.update(more.get('ld', {}))
    out = [x, {'@type': 'WebSite', '@id': f'{u}#site', 'name': 'Terykons', 'url': u, 'inLanguage': list(site.langs), 'publisher': {'@id': f'{u}#gravcode'}}, org(site)]
    if page in ('home', 'install'):
        out.append(software(site, lang, description))
        x['about' if page == 'home' else 'mainEntity'] = {'@id': f'{u}#terykons'}
    way = more.get('way', [])
    if way:
        x['breadcrumb'] = {'@id': f'{me}#way'}
        out.append({'@type': 'BreadcrumbList', '@id': f'{me}#way', 'itemListElement': [{'@type': 'ListItem', 'position': i + 1, 'name': n, 'item': u + p} for i, (n, p) in enumerate([*way, (title, path)])]})
    return '<script type="application/ld+json">' + json.dumps({'@context': 'https://schema.org', '@graph': out}, ensure_ascii=False, separators=(',', ':')).replace('</', '<\\/') + '</script>'


def more(site, page, lang, ctx, w):
    """what only one page has to say"""
    if page == 'faq':
        return {'mainEntity': answers(site, ctx, w)}
    if page == 'music':
        return {'mainEntity': pieces(site, lang)}
    if page == 'story':
        return {'image': photos(site)}
    if page == 'academy':
        u, prefix = site.conf['url'], site.langs[lang]['lang']['prefix']
        return {'mainEntity': {'@type': 'ItemList', 'numberOfItems': len(site.lessons), 'itemListElement': [{'@type': 'ListItem', 'position': n, 'url': u + prefix + x['path']} for n, x in sorted(site.lessons.items())]}}
    return {}


def lesson(site, lang, x, w, goal):
    return {'learningResourceType': 'lesson', 'educationalLevel': w['levels'][x.data['level'] - 1]['h'], 'timeRequired': f'PT{x.data["minutes"]}M', 'isAccessibleForFree': True, 'teaches': goal, 'author': {'@id': f'{site.conf["url"]}#gravcode'}}


def way(site, lang, *pages):
    """[(name, address)]: the front page and those between it and the page"""
    return [(site.s(lang, 'nav.' + p), site.path(p, lang)) for p in ('home', *pages)]


# ---- the files at the top
def finish(site):
    u, rows = site.conf['url'], []
    row = lambda path, d, langs: rows.append(f'<url><loc>{u}{path}</loc>' + (f'<lastmod>{d}</lastmod>' if d else '') + (''.join(
        f'<xhtml:link rel="alternate" hreflang="{l}" href="{u}{p}"/>' for l, p in {**langs, 'x-default': langs.get(site.fallback) or langs.get(site.default)}.items()) if len(langs) > 1 else '') + '</url>')
    for path, m in site.made.items():
        if not m['robots']:
            row(path, m.get('day'), m['langs'])
    for t in site.tools.values():                 # (each is one page in all the languages; made with the version)
        row(t, released(), {})
    pair = {'en': 'manual/', 'uk': 'manual/uk/'}
    for l, p in pair.items():
        row(p, day(site, [APP / 'docs' / ('MANUAL.md' if l == 'en' else f'MANUAL.{l}.md')]), pair)
    site.write('sitemap.xml', '<?xml version="1.0" encoding="UTF-8"?>\n<urlset xmlns="http://www.sitemaps.org/schemas/sitemap/0.9" xmlns:xhtml="http://www.w3.org/1999/xhtml">\n' + '\n'.join(rows) + '\n</urlset>\n')
    site.write('robots.txt', f'# Read only at the top of a host: the one that counts is https://gravkode.github.io/robots.txt (terykons/site/root/)\nUser-agent: *\nAllow: /\nSitemap: {u}sitemap.xml\n')
    site.write(f'{site.conf["google"]}.html', f'google-site-verification: {site.conf["google"]}.html')      # (Search Console: the site is ours as long as this lies there)
    llms(site)


def llms(site):
    """llms.txt (llmstxt.org): what Terykons is and where to read on, in English; llms-full.txt: the manual and the answers as plain text"""
    l, u = site.fallback, site.conf['url']
    ctx = {'_lang': l, '_here': '', '_up': './'}
    plain = lambda t: html.unescape(re.sub(r'<[^>]+>', '', site.line(ctx, t)))
    item = lambda t, p, d='': f'- [{t}]({u}{p})' + (f': {d}' if d else '')
    out = [plain_facts(site, (HERE / 'llms.md').read_text(encoding='utf-8')).rstrip(), '']
    page = lambda i: item(plain(site.words(l, i)['title']), site.path(i, l), plain(site.words(l, i)['description']))
    for h, ids in (('The instrument', ['features', 'engines', 'live', 'song', 'link', 'usb', 'music', 'visuals', 'packs']), ('Help', ['faq', 'trouble', 'midi', 'panel', 'signal', 'sequencer'])):
        out += [f'## {h}', '', *map(page, ids), '']
    tools = {t: load(CONTENT / l / 'tools' / f'{t}.json') for t in site.tools}
    out += ['## In the browser', '', *(item(w['title'].removesuffix(' · Terykons').removesuffix(' · Companion'), site.tools[t], w['description']) for t, w in tools.items()), '']
    out += ['## The manual', '', item('The whole manual as plain text', 'llms-full.txt'), item('The manual on one page', 'manual/')]
    rows = [(p, r) for part in site.book for p in [part['title'][l]] for r in part['chapters'] if (l, r) in site.texts]
    out += [item(plain(site.texts[l, r][2][0][1]), site.texts[l, r][0], p) for p, r in rows] + ['']
    out += ['## Academy: lessons', '']
    out += [item(plain(x['x'].data['text'][l]['title']), site.langs[l]['lang']['prefix'] + x['path'], plain(x['x'].data['text'][l]['short'])) for _, x in sorted(site.lessons.items())] + ['']
    out += ['## Optional', '', page('changelog'), page('story'), item('Українською', ''), item('Русский', 'ru/'), item('Español', 'es/'), item('Français', 'fr/'), item('Deutsch', 'de/'), '']
    site.write('llms.txt', '\n'.join(out))
    full, last = [f'# Terykons {site.version}: the manual\n\nFirmware for the M-VAVE FM-1. The same text by chapters: {u}{site.path("docs", l)}\n'], ''
    order = {site.texts[l, r][0]: i for i, (_, r) in enumerate(rows)}
    faq = site.path('faq', l)
    mine = [r for r in site.found if r[0] == l and (r[1] in order or r[1] == faq)]
    for _, here, ident, title, text, *_ in sorted(mine, key=lambda r: order.get(r[1], len(order))):
        full.append(f'{"#" if here != last else "##"} {title}\n{u}{here}#{ident}\n\n{text}\n' if text else f'{"#" if here != last else "##"} {title}\n')
        last = here
    text = '\n'.join(full)
    site.write('llms-full.txt', re.sub(r'\[\[([^\]]+)\]\]|\*\*(.+?)\*\*|\[([^\]]+)\]\([^)]*\)', lambda m: next(g for g in m.groups() if g), text))


def plain_facts(site, text):
    return re.sub(r'\{(\w+)\}', lambda m: str(site.facts[m.group(1)]) if m.group(1) in site.facts else m.group(0), text)
