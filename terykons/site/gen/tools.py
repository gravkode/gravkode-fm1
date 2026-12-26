# SPDX-License-Identifier: MPL-2.0
"""The tool pages (installer, Wi-Fi, emulator, companion) and the one-page manual, as base's own builder makes them, then with
this site's header, colours and languages. base/ is not touched: a string is looked for in the page made, exactly once, or the
build stops and says which. Their words: content/LANG/tools/NAME.json (English: the page's own)."""
import html
import json
import re
import shutil

from . import pages, seo
from .pages import between, once
from .site import APP, CONTENT, THEME, load


def take(site, old):
    """everything but the old front page and what no page asks for (faults 9 and 10 of docs/audit/web.md)"""
    manual = ''.join((old / f).read_text(encoding='utf-8') for f in ('manual/index.html', 'manual/uk/index.html') if (old / f).exists())
    seen = set(re.findall(r'img/([\w.-]+)', manual))
    left = 0
    for f in sorted(old.rglob('*')):
        if not f.is_file():
            continue
        r = f.relative_to(old).as_posix()
        site.before[r] = re.findall(r'\sid="([^"]+)"', re.sub(r'<script.*?</script>|<svg.*?</svg>', '', f.read_text(encoding='utf-8'), flags=re.S)) if f.suffix == '.html' else []
        junk = r == 'index.html' or r.startswith(('emu/o2/', 'emu/web/')) or r.startswith('manual/img/') and f.name not in seen
        if junk:
            left += f.stat().st_size if r != 'index.html' else 0
            site.dropped.add(r) if r != 'index.html' else None
            continue
        (site.out / r).parent.mkdir(parents=True, exist_ok=True)
        shutil.copy(f, site.out / r)
    site.notes.append(f'{left / 1e6:.1f} MB of what no page asks for left out (emu/o2, emu/web, manual pictures)')
    lesson = APP / 'web' / 'lesson'               # the bridge between a lesson and the emulator (the Academy's)
    if lesson.exists():
        shutil.copytree(lesson, site.out / 'lesson')


def words(site, name):
    """{language: content/LANG/tools/NAME.json}; a language without it reads English, and it is said"""
    out = {}
    for l in site.langs:
        f = CONTENT / l / 'tools' / f'{name}.json'
        if f.exists():
            out[l] = load(f)
        else:
            site.problems.append(f'no content/{l}/tools/{name}.json: {name} is in English there')
            out[l] = {**out.get(site.fallback, load(CONTENT / site.fallback / 'tools' / f'{name}.json')), 't': {}}
    return out


def shell(site, name, text, w, analytics=False):
    """the header, the footer and the language, round a page of base's"""
    path = site.tools[name]
    here = path
    what = path + 'index.html'
    up = site.up(here)
    first = site.fallback                         # (the page as it lies there is in English, its own words; tool.js puts it into the visitor's language)
    ctx = {'_lang': first, '_here': here, '_tool': name, '_page': '', '_short': site.langs[first]['lang']['short'], '_up': up, '_what': what}
    site.used = set()
    head = site.render('_head', ctx).replace('<a class="skip" href="#main">', '<a class="skip" href="#tk-main">')
    foot = site.render('_foot', ctx)
    css = (THEME / 'bar.css').read_text(encoding='utf-8')
    top = site.conf['url']
    langs = {l: x['lang'] for l, x in site.langs.items()}
    table = {'langs': list(langs), 'default': site.default, 'fallback': site.fallback, 'up': up, 'prefix': {l: x['prefix'] for l, x in langs.items()}, 'short': {l: x['short'] for l, x in langs.items()},
             'have': {p['path']: [l for l in langs if site.exists(p['id'], l)] for p in site.conf['pages']}, 'title': {l: w[l]['title'] for l in langs}, 'analytics': analytics,
             'words': {l: {k: site.s(l, k) for k in sorted(site.used)} for l in langs}}
    js = once((THEME / 'tool.js').read_text(encoding='utf-8'), '/*WORDS*/null', json.dumps(table, ensure_ascii=False), 'theme/tool.js')
    site.theme_file(f'tool-{name}.js', js)
    d = w[first]
    q = lambda t: html.escape(t, quote=True)
    meta = '\n'.join([f'<link rel="canonical" href="{top}{path}">',
                      '<meta property="og:type" content="website">', '<meta property="og:site_name" content="Terykons">', f'<meta property="og:title" content="{q(d["title"])}">',
                      f'<meta property="og:description" content="{q(d["description"])}">', f'<meta property="og:url" content="{top}{path}">', f'<meta property="og:image" content="{top}{site.asset(APP / "docs/img/card.png", "img")}">',
                      '<meta name="twitter:card" content="summary_large_image">', '<meta name="robots" content="max-image-preview:large">',
                      seo.data(site, name, first, path, d['title'].removesuffix(' · Terykons'), d['description'], {'way': seo.way(site, first), 'name': site.s(first, 'nav.' + name), 'day': seo.released()}),
                      '<meta name="theme-color" content="#0b0a0c">', f'<link rel="icon" href="{up}assets/icon.svg" type="image/svg+xml">'])
    text = re.sub(r'<title>.*?</title>', lambda _: f'<title>{html.escape(d["title"])}</title>', text, count=1, flags=re.S)
    if '<meta name="description"' in text:
        text = re.sub(r'<meta name="description" content="[^"]*">', lambda _: f'<meta name="description" content="{q(d["description"])}">', text, count=1)
    else:
        meta = f'<meta name="description" content="{q(d["description"])}">\n' + meta
    text = once(text, '<html lang="en">', f'<html lang="{first}">', what)
    style = (THEME / 'faces.css').read_text(encoding='utf-8') + (THEME / 'tool.css').read_text(encoding='utf-8') + ((THEME / 'tool-text.css').read_text(encoding='utf-8') if name != 'emu' else '')
    own = THEME / f'tool-{name}.css'
    style += own.read_text(encoding='utf-8') if own.exists() else ''
    fonts = '' if 'fonts/fonts.css' in text else f'<link rel="stylesheet" href="{up}fonts/fonts.css">\n'
    head_js = f'<script src="{up}assets/tool-{name}.js?{site.stamp[f"tool-{name}.js"]}"></script>'
    text = once(text, '</head>', f'{meta}\n{fonts}<style>\n{style}</style>\n{head_js}\n<script src="{site.v("site.js", here)}"></script>\n</head>', what)
    shadow = lambda i, inner: f'<div id="{i}" data-tk><template shadowrootmode="open"><style>{css}</style>{inner}</template></div>\n<script>TKL.head(document.getElementById("{i}"))</script>\n'
    text = once(text, '<body>', '<body>\n' + shadow('tk-head', head), what)
    text = once(text, '<main>', '<main id="tk-main" tabindex="-1">', what)
    i = text.rindex('</body>')
    site.made[path] = {'lang': first, 'page': name, 'title': d['title'], 'langs': {}, 'robots': True}    # (its own languages are in it)
    return text[:i] + shadow('tk-foot', foot) + text[i:]


def patch(site, old):
    for name, f in (('install', install), ('wifi', wifi), ('emu', emu), ('companion', companion)):
        p = site.out / site.tools[name] / 'index.html'
        text = p.read_text(encoding='utf-8')
        w = words(site, name)
        p.write_text(f(site, shell(site, name, text, w, name == 'install'), w), encoding='utf-8')
    manual(site)


def keys(text, lang, what):
    """the keys of const TEXT = { lang: {...} } in a page"""
    m = re.search(rf'^  {lang}: \{{\n(.*?)^  \}},$', text, re.S | re.M)
    if not m:
        raise SystemExit(f'{what}: no table of words for {lang}')
    bare = re.sub(r'"(?:[^"\\]|\\.)*"', '""', m.group(1))
    return set(re.findall(r'(\w+):\s*""', bare))


def tables(site, w, have, what):
    """the languages' words as a script: every key the page's English has, or the build says so"""
    out = {}
    for l in site.langs:
        t = dict(w[l]['t'])
        for k in sorted(set(t) - have):
            site.problems.append(f'content/{l}/tools: {what} has no word {k!r}')
        if l != site.fallback:
            for k in sorted(have - set(t) - {'other'}):
                site.problems.append(f'content/{l}/tools: {what} needs {k!r}')
        out[l] = t
    return json.dumps(out, ensure_ascii=False, indent=1)


def install(site, text, w):
    what = 'install/index.html'
    have = keys(text, 'en', what) | {'refused'}
    text = once(text, 'TEXT.en.other = LANG_NAME[LANG2];', 'TEXT.en.other = "";\n/* the site\'s languages (terykons/site/content/LANG/tools/install.json) over the page\'s own */\n'
                f'for (const [l, t] of Object.entries({tables(site, w, have, what)})) TEXT[l] = {{ ...TEXT.en, ...t }};', what)
    text = once(text, 'let lang = "en";\n', 'let lang = TKL.lang;\n', what)
    text = once(text, 'const t = (k) => TEXT[lang][k];', 'const t = (k) => TEXT[lang][k] ?? TEXT.en[k];', what)
    text = once(text, '$("lang").addEventListener("click", () => { lang = lang === LANG2 ? "en" : LANG2; applyLang(); });', 'addEventListener("tk-lang", (e) => { lang = e.detail; applyLang(); });', what)
    text = once(text, 'if (LANG2 !== "ja" && (navigator.languages || []).some((l) => l.toLowerCase().startsWith(LANG2))) lang = LANG2;\n', '', what)
    # (1.9.1) the running firmware took the header and asked no further: a file it does not take. A replug alone will not help
    text = once(text, 'else if (e && e.code && TEXT[lang][e.code])',
                'else if (!isStock && e && e.code === "stopped" && /nothing was written$/.test(e.message)) sayK("refused");\n    else if (e && e.code && TEXT.en[e.code])', what)
    text = once(text, 'const FAILS = new Set([', 'const FAILS = new Set(["refused", ', what)
    text = once(text, 'class="lang" id="lang" lang="ja">日本語<', 'class="lang" id="lang" hidden><', what)
    # the backup: the companion's (the site has no backup/), so its link shows
    if text.count('href="../backup/"') != 2:
        raise SystemExit(f'{what}: not two links to ../backup/')
    text = text.replace('href="../backup/"', 'href="../companion/"')
    text = once(text, 'document.querySelectorAll(".baklink").forEach((a) => { a.hidden = !meta.backup; });',
                'const bakLang = () => document.querySelectorAll(".baklink").forEach((a) => { a.hidden = false; a.href = "../companion/?lang=" + TKL.lang; });\nbakLang(); addEventListener("tk-lang", bakLang);', what)
    # what to do when an FM-1 will not start goes below, to the stock firmware's part: the way in is short
    rows = ['  <p class="small"><span data-t="brick"></span>\n    <a href="https://github.com/hugelton/felucca-bsp/tree/main/tools" data-t="bricklink">recovering an FM-1 that won\'t start</a></p>\n',
            '  <p class="small" data-t="back"></p>\n',
            re.search(r'  <p class="small"><a href="https://www\.m-vave\.com/download".*?</p>\n', text, re.S).group(0)]
    for r in rows:
        text = once(text, r, '', what)
    text = once(text, '  <h2 data-t="reporth">', ''.join(rows[1:] + rows[:1]) + '  <h2 data-t="reporth">', what)
    text = once(text, '  <p data-t="warn">', '  <p class="mind" data-t="warn">', what)
    # the credits' English stays English; the analytics bar in the site's languages, what it does as it is
    text = once(text, '<footer>\n  <p class="small">', '<footer>\n  <p class="small" lang="en">', what)
    m = re.findall(r'/\* analytics:.*?/\* :analytics \*/', text, re.S)
    if len(m) != 1:
        raise SystemExit(f'{what}: {len(m)} analytics blocks, not one')
    text = text.replace(m[0], pages.bar(site, m[0]) + '\n  addEventListener("tk-ask", function () { TK_GA.ask(); });')
    return text


def wifi(site, text, w):
    what = 'wifi/index.html'
    have = keys(text, 'en', what)
    m = re.search(r'^let lang = LANG2 === "uk".*\n', text, re.M)
    if not m:
        raise SystemExit(f'{what}: no line "let lang = LANG2 ..."')
    text = once(text, m.group(0), f'for (const [l, t] of Object.entries({tables(site, w, have, what)})) TEXT[l] = {{ ...TEXT.en, ...t }};\nlet lang = TKL.lang;\n', what)
    text = once(text, '$("lang").hidden = LANG2 !== "uk";', '$("lang").hidden = true;', what)
    text = once(text, '$("lang").addEventListener("click", () => { lang = lang === "uk" ? "en" : "uk"; applyLang(); });', 'addEventListener("tk-lang", (e) => { lang = e.detail; applyLang(); });', what)
    return text


def english(site, text, w, not_in, what):
    """a page whose words are English in it: put into the language as they appear (theme/tool.js, TKL.tr)"""
    table = {l: w[l]['t'] for l in site.langs if w[l]['t']}
    first = {l: set(t) for l, t in table.items()}
    whole = set().union(*first.values()) if first else set()
    for l, t in first.items():
        for k in sorted(whole - t):
            site.problems.append(f'content/{l}/tools: {what} has no {k[:50]!r}')
    return f'<script>TKL.tr({json.dumps(table, ensure_ascii=False)}, {json.dumps(not_in)})</script>\n'


def emu(site, text, w):
    what = 'emu/index.html'
    text = once(text, 'id="tk-main" tabindex="-1">', 'id="tk-main" tabindex="-1">', what)
    near = once(text, '</main>\n', '</main>\n' + english(site, text, w, '#said,#live-p,#live-a,svg,#log', what), what)
    css = ''.join(f'html[lang="{l}"] #said:empty::before {{ content: {json.dumps(w[l]["nothing"], ensure_ascii=False)}; }}\n' for l in site.langs if w[l].get('nothing'))
    if not (site.out / 'emu/reader/words.js').exists():          # (made without fm1-reader: its voice could not say anything, its words are not there to be asked for)
        near = once(near, '<label><input type="radio" name="speak" value="voice"> Built-in voice</label>', '<label hidden><input type="radio" name="speak" value="voice"> Built-in voice</label>', what)
        near = once(near, 'const wordsLib = import("./reader/words.js").then(', 'const wordsLib = Promise.reject().then(', what)
    return once(near, '</head>', f'<style>{css}</style>\n</head>', what)


def companion(site, text, w):
    what = 'companion/index.html'
    return once(text, '</main>\n', '</main>\n' + english(site, text, w, '#params .param', what), what)


def manual(site):
    """the one-page manual: where it stands on the site, its other language, the way back"""
    top = site.conf['url']
    pair = {'en': 'manual/', 'uk': 'manual/uk/'}
    for l, path in pair.items():
        p = site.out / path / 'index.html'
        if not p.exists():
            continue
        what = path + 'index.html'
        text = p.read_text(encoding='utf-8')
        q = lambda t: html.escape(t, quote=True)
        t, d = site.s(l, 'seo.manual'), site.s(l, 'seo.manual_d')
        text = re.sub(r'<title>.*?</title>', lambda _: f'<title>{html.escape(t)}</title>', text, count=1, flags=re.S)
        text = re.sub(r'<meta name="description" content="[^"]*">', lambda _: f'<meta name="description" content="{q(d)}">', text, count=1)
        links = '\n'.join([f'<link rel="canonical" href="{top}{path}">', *[f'<link rel="alternate" hreflang="{k}" href="{top}{v}">' for k, v in pair.items()], f'<link rel="alternate" hreflang="x-default" href="{top}{pair[site.fallback]}">',
                           '<meta property="og:type" content="website">', '<meta property="og:site_name" content="Terykons">', f'<meta property="og:title" content="{q(t)}">', f'<meta property="og:description" content="{q(d)}">', f'<meta property="og:url" content="{top}{path}">',
                           f'<meta property="og:image" content="{top}{site.asset(APP / "docs/img/card.png", "img")}">', '<meta name="twitter:card" content="summary_large_image">', '<meta name="robots" content="max-image-preview:large">',
                           seo.data(site, 'manual', l, path, t, d, {'way': seo.way(site, l, 'docs'), 'name': site.s(l, 'foot.manual'), 'day': seo.day(site, [APP / 'docs' / ('MANUAL.md' if l == 'en' else f'MANUAL.{l}.md')])}),
                           f'<link rel="icon" href="{site.up(path)}assets/icon.svg" type="image/svg+xml">'])
        text = once(text, '</head>', links + '\n</head>', what)
        pic = lambda m: m.group(0)[:-1] + ' width="{}" height="{}">'.format(*seo.size((p.parent / m.group(1)).resolve())) if ' width=' not in m.group(0) else m.group(0)
        text = re.sub(r'<img src="([^":]+\.(?:png|gif))"[^>]*>', pic, text)      # (their sizes: the text does not jump as they come)
        p.write_text(text, encoding='utf-8')
