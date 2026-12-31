# SPDX-License-Identifier: MPL-2.0
"""The site's own pages: every page of site.json in every language that has its words, and what stands around them."""
import html
import json
import re

from . import academy, docs, extra, seo
from .site import APP, CONTENT, DOCS, HERE, THEME, diagram, load, panel


def facts(site):
    """numbers the pages say, counted from docs/data so that none is ever typed: {n_synth}, {n_drum} .. in the words"""
    e, p, c = (load(DOCS / 'data' / f'{n}.json') for n in ('engines', 'presets', 'controls'))
    synth = [x for x in e['engines'] if x['tracks'] in ('synth', 'both')]
    drum = [x for x in e['engines'] if x['tracks'] in ('drum', 'both')]
    here = [x for x in p['presets'] if x['in_browser']]
    site.facts.update(n_synth=len(synth), n_drum=len(drum), n_engines=len(e['engines']), n_sounds=len(here),
                      n_sounds_synth=sum(x['tracks'] == 'synth' for x in here) if 'tracks' in here[0] else 168,
                      n_shortcuts=len(c['shortcuts']), version=site.version,
                      n_named=sum(x['name'] != 'INIT' for x in here), n_places=len(extra.places()))
    for l, d in site.langs.items():
        d['navs'] = {k: re.sub(r'\{(n_\w+)\}', lambda m: str(site.facts[m.group(1)]), v) for k, v in d['navs'].items()}


def head(site, page, lang, here, title, description, langs, image=None):
    """canonical, hreflang, Open Graph. langs: {language: its page's address}"""
    url = site.conf['url']
    me = url + langs[lang]
    out = [f'<link rel="canonical" href="{me}">']
    if len(langs) > 1:
        out += [f'<link rel="alternate" hreflang="{l}" href="{url}{p}">' for l, p in langs.items()]
        x = langs.get(site.conf['x_default']) or langs.get(site.default)
        out.append(f'<link rel="alternate" hreflang="x-default" href="{url}{x}">')
    q = lambda t: html.escape(t, quote=True)
    own = site.pages.get(page, {}).get('card')      # (a page's own picture for the card: a photo of photos/, or a file's path)
    card = url + (image or (site.asset(HERE / own, 'stage') if own and '/' in own else site.asset(HERE / 'photos' / f'{own}.jpg', 'photos') if own else site.asset(APP / 'docs/img/card.png', 'img')))
    out += ['<meta property="og:type" content="website">', '<meta property="og:site_name" content="Terykons">', f'<meta property="og:title" content="{q(title)}">',
            f'<meta property="og:description" content="{q(description)}">', f'<meta property="og:url" content="{me}">', f'<meta property="og:image" content="{card}">',
            *(['<meta property="og:image:width" content="{}">\n<meta property="og:image:height" content="{}">'.format(*seo.size(site.copied[card[len(url):]]))] if card[len(url):] in site.copied else []),
            f'<meta property="og:locale" content="{site.langs[lang]["lang"]["og"]}">',
            *[f'<meta property="og:locale:alternate" content="{site.langs[l]["lang"]["og"]}">' for l in langs if l != lang],
            '<meta name="twitter:card" content="summary_large_image">']
    return '\n'.join(out)


def also(site, page, lang, here, langs):
    """the bar "this page is also in ...": its data, and the script (theme/also.js)"""
    a = {l: [site.up(here) + p or './', site.s(l, 'ui.also'), site.s(l, 'ui.also_open'), site.s(l, 'ui.also_stay')] for l, p in langs.items() if l != lang}
    return (THEME / 'also.js').read_text(encoding='utf-8').rstrip() + f'({json.dumps(a, ensure_ascii=False)}, {json.dumps(lang)});'


def put(site, path, lang, langs, page, title, description, main, more=None, robots=''):
    """one page written: the shell (theme/pages/page.html) around main. more: scripts, _preload; seo (the title a search result shows), day (its words'
    last change), way (the pages above it: [(name, address)]), name (its own there), ld (what else its structured data says)"""
    more = more or {}
    here = path if path.endswith('/') or not path else path.rsplit('/', 1)[0] + '/' if '/' in path else ''
    x = site.langs[lang]['lang']
    ctx = {'_lang': lang, '_here': here, '_page': page, '_langs': langs, '_what': f'{path} {lang}', '_up': site.up(here), '_title': more.get('seo') or title, '_description': description, '_short': site.short(lang),
           '_meta': head(site, page, lang, here, more.get('seo') or title, description, langs) + (robots or '\n<meta name="robots" content="max-image-preview:large">\n' + seo.data(site, page, lang, path, title.removesuffix(' · Terykons'), description, more)), '_css': site.v('site.css', here), '_js': site.v('site.js', here), '_also': also(site, page, lang, here, langs),
           '_fontcss': f'<link rel="stylesheet" href="{site.up(here)}{x["fonts"]}">' if x.get('fonts') else '',
           '_faces': ''.join(f'<link rel="preload" href="{site.up(here)}fonts/{n}.woff2" as="font" type="font/woff2" crossorigin>\n' for n in x['faces']),
           '_preload': '', '_main': main, '_scripts': '', '_consent': site.v('consent.js', here)}
    if '_preload' in more:
        ctx['_preload'] = more['_preload'].replace('{up}', site.up(here))
    ctx['_scripts'] = ''.join(f'<script src="{site.v(s, here)}" defer></script>\n' for s in ['consent.js', *more.get('scripts', [])])
    text = site.render('page', ctx)
    site.write(path + 'index.html' if path.endswith('/') or not path else path, text)
    site.made[path] = {'lang': lang, 'page': page, 'title': title, 'langs': langs, 'robots': bool(robots), 'day': more.get('day', '')}
    return ctx


SCRIPTS = {'home': ['hero.js', 'widgets.js'], 'music': ['player.js'], 'visuals': [f'stage/{n}.js' for n in ('music', 'stage', 'flight', 'shaft', 'dust', 'fern', 'scope', 'page')], 'packs': ['player.js'], 'docs': ['search.js'], 'faq': [], 'link': ['widgets.js'], 'live': ['widgets.js'], 'song': ['widgets.js'], 'usb': ['widgets.js'],
           'signal': ['widgets.js'], 'panel': ['widgets.js'], 'sequencer': ['widgets.js'], 'engines': ['engines.js'], 'features': [], 'guide': [], 'academy': ['academy.js'], 'feedback': ['feedback.js']}


def make(site):
    facts(site)
    css = (THEME / 'faces.css').read_text(encoding='utf-8') + (THEME / 'bar.css').read_text(encoding='utf-8') + (THEME / 'site.css').read_text(encoding='utf-8') + ''.join(f.read_text(encoding='utf-8') for f in sorted(THEME.glob('part-*.css'))) + diagram.STYLE + panel.STYLE
    site.theme_file('site.css', css)
    for f in sorted(THEME.glob('*.js')):
        if f.name not in ('also.js', 'consent.js', 'tool.js'):
            site.theme_file(f.name)
    for f in SCRIPTS['visuals']:                    # (stage/towns.js waits: the scene is off the page for now)
        site.theme_file(f, (HERE / f).read_text(encoding='utf-8'))
    site.theme_file('icon.svg')
    site.theme_file('consent.js', consent(site))
    docs.plan(site)
    academy.plan(site)
    site.facts['n_lessons'] = len(site.lessons)
    extra.register(site)
    for p in site.conf['pages']:
        for lang in site.langs:
            if not site.exists(p['id'], lang):
                site.problems.append(f'no content/{lang}/{p["id"]}.json')
                continue
            w = site.words(lang, p['id'])
            path, x = site.path(p['id'], lang), site.langs[lang]['lang']
            langs = {l: site.path(p['id'], l) for l in site.langs if site.exists(p['id'], l)}
            ctx = {**w, '_lang': lang, '_here': path, '_page': p['id'], '_what': f'{p["id"]} {lang}', '_short': site.short(lang), '_up': site.up(path)}
            ctx.update(extra.data(site, p['id'], lang, path, w))
            main = site.render(p.get('template') or ('article' if 'sections' in w else p['id']), ctx)
            title = site.line(ctx, w['title'])
            title = html.unescape(re.sub(r'<[^>]+>', '', title))
            full = title if p['id'] == 'home' else f'{title} · Terykons'
            put(site, path, lang, langs, p['id'], full, html.unescape(re.sub(r'<[^>]+>', '', site.line(ctx, w['description']))), main,
                {'scripts': SCRIPTS.get(p['id'], []), 'seo': html.unescape(re.sub(r'<[^>]+>', '', site.line(ctx, w['seo']))), 'day': seo.day(site, seo.sources(p['id'], lang)), 'name': 'Terykons' if p['id'] == 'home' else title,
                 'way': seo.way(site, lang, *([p['under']] if p.get('under') else [])) if p['id'] != 'home' else [], 'ld': seo.more(site, p['id'], lang, ctx, w)})
    docs.chapters(site, put)
    academy.lessons(site, put)
    for lang in site.langs:                       # 404: GitHub Pages serves the one at the top; each language's own beside it
        here = site.langs[lang]['lang']['prefix']
        main = site.render('404', {'_lang': lang, '_here': here, '_page': '404', '_what': '404', '_up': site.up(here)})
        put(site, here + '404.html', lang, {l: site.langs[l]['lang']['prefix'] + '404.html' for l in site.langs}, '404', site.s(lang, 'ui.error404') + ' · Terykons', site.s(lang, 'ui.error404_t'), main,
            robots='<meta name="robots" content="noindex">')
    f = site.out / '404.html'                     # (it answers for any address: its own are from the top, the places on it too)
    top = '/' + site.conf['url'].split('/', 3)[3]
    f.write_text(re.sub(r'<meta charset="utf-8">', f'<meta charset="utf-8">\n<script>if (location.hostname.slice(-10) === ".github.io") document.write(\'<base href="{top}">\'); else document.write(\'<base href="/">\')</script>', f.read_text(encoding='utf-8'), count=1).replace('href="#', 'href="404.html#'), encoding='utf-8')


def consent(site):
    """the analytics bar out of web/install_app.js (what tests/site_analytics_test.py checks), every language's words and this site's look in place of its two; what it does is not touched"""
    src = (APP / 'web/install_app.js').read_text(encoding='utf-8')
    m = re.findall(r'/\* analytics:.*?/\* :analytics \*/', src, re.S)
    if len(m) != 1:
        raise SystemExit('web/install_app.js: not one analytics block')
    return '/* SPDX-License-Identifier: MPL-2.0 */\n' + bar(site, m[0]) + '''
(function () {                               /* the footer's Analytics: the bar again */
  var a = document.getElementById('tk-analytics');
  if (!a || !TK_GA.on()) return;
  document.getElementById('tk-analytics-li').hidden = false;
  a.addEventListener('click', function (e) { e.preventDefault(); TK_GA.ask(); });
})();
'''


def once(text, a, b, what):
    if text.count(a) != 1:
        raise SystemExit(f'{what}: {text.count(a)} of {a[:90]!r}, not one')
    return text.replace(a, b)


def between(text, a, b, new, what):
    """what is between a and b (both kept) replaced"""
    if text.count(a) != 1 or text.find(b, text.index(a) + len(a)) < 0:
        raise SystemExit(f'{what}: {text.count(a)} of {a[:90]!r}, not one, or no {b[:60]!r} after it')
    i = text.index(a) + len(a)
    return text[:i] + new + text[text.index(b, i):]


def bar(site, block):
    what = 'the analytics block'
    spans = lambda key: ''.join(f'<span lang="{l}">{html.escape(site.s(l, key), quote=False)}</span>' for l in site.langs)
    js = lambda t: json.dumps(t, ensure_ascii=False)
    block = between(block, "b.innerHTML =", 'Array.prototype', '\n      ' + js(f'<p>{spans("consent.text")}</p>') + ' +\n      ' + js(f'<div><button type="button" data-a="yes">{spans("consent.yes")}</button><button type="button" data-a="no">{spans("consent.no")}</button></div>') + ';\n      ', what)
    show = ''.join(f'html[lang="{l}"] .tk-consent [lang="{l}"],' for l in site.langs)[:-1]
    css = ('.tk-consent{position:fixed;left:12px;right:12px;bottom:12px;z-index:1000;max-width:860px;margin:0 auto;display:flex;flex-wrap:wrap;gap:10px 20px;align-items:center;padding:14px 18px;background:#1b181d;color:#ddd3c1;'
           'border:2px solid #f3e4c6;border-radius:18px;box-shadow:0 18px 50px rgba(0,0,0,.6);font:400 16px/1.45 Barlow,"Fira Sans",system-ui,sans-serif;text-align:left}'
           '.tk-consent p{margin:0;flex:1 1 340px}.tk-consent div{display:flex;gap:10px;flex-wrap:wrap}'
           '.tk-consent button{font:600 16px/1.2 Barlow,"Fira Sans",system-ui,sans-serif;margin:0;min-height:44px;padding:8px 18px;border-radius:12px;border:1px solid #8d8389;background:#2b262f;color:#f8edd6;cursor:pointer;width:auto}'
           '.tk-consent button:hover{background:#3a343f}.tk-consent button:focus-visible{outline:3px solid #ffab2e;outline-offset:2px}'
           '@media (max-width:600px){.tk-consent{padding:10px 12px;gap:8px 12px;font-size:14.5px;line-height:1.35;left:8px;right:8px;bottom:8px}.tk-consent p{flex-basis:100%}.tk-consent button{font-size:15px;padding:6px 16px}}'
           f'.tk-consent [lang]{{display:none}}{show}{{display:inline}}')
    return between(block, 'st.textContent =', 'document.head.appendChild(st);', '\n        ' + js(css) + ';\n      ', what)


MOVED = {'two-scenes': 51, 'musical-morph': 52, 'macros': 53, 'mute-groups': 54}      # (lessons whose place another has taken in 1.14.0)


def moved(site):
    """a lesson's old address, in every language: a page that leads on to the one there now"""
    for old, n in MOVED.items():
        for lang in site.langs:
            here = f'{site.langs[lang]["lang"]["prefix"]}academy/{old}/'
            to, x = '../' + site.lessons[n]['path'].removeprefix('academy/'), html.escape(re.sub('[`*]', '', site.lessons[n]['x'].data['text'][lang]['title']))
            site.write(here + 'index.html', f'<!doctype html>\n<html lang="{lang}"><head><meta charset="utf-8"><title>{x} · Terykons</title><meta name="viewport" content="width=device-width">'
                       f'<meta name="robots" content="noindex"><meta http-equiv="refresh" content="0; url={to}"></head><body><p><a href="{to}">{x}</a></p></body></html>\n')


def finish(site):
    """the search's index, sitemap, robots; the addresses that were"""
    moved(site)
    docs.index(site)
    seo.finish(site)
    site.write('.nojekyll', '')
