# SPDX-License-Identifier: MPL-2.0
"""What a page needs beyond its words: rows out of docs/data, a widget's data."""
import html
import json
import re

from . import academy, article, docs, seo, widgets
from . import site as base
from .academy import page_academy
from .music import page_music, page_packs
from .parts import lessons, tidy
from .site import APP, CONTENT, DOCS, HERE, diagram, load


def crumbs(site, ctx, *_):
    p = site.pages.get(ctx['_page'], {})
    lang, here = ctx['_lang'], ctx['_here']
    way = [('home', site.s(lang, 'nav.home'))] + ([(p['under'], site.s(lang, 'nav.' + p['under']))] if p.get('under') else [])
    return f'<nav aria-label="{html.escape(site.s(lang, "ui.crumbs"))}"><ul class="crumbs">' + ''.join(f'<li><a href="{site.to(i, lang, here)}">{html.escape(t)}</a></li>' for i, t in way) + '</ul></nav>'


def page_lessons(site, ctx, *_):
    """{{!lessons}}: a page's own, under a heading"""
    a = lessons(site, ctx['_lang'], ctx['_here'], 'page', ctx['_page'])
    return f'<section class="sec tight" id="lessons"><div class="wrap"><div class="intro"><h2>{html.escape(site.words(ctx["_lang"], "academy")["here_h"])}</h2></div><p class="acts">{"".join(a)}</p></div></section>' if a else ''


def register(site):
    site.functions.update(crumbs=crumbs, lessons=page_lessons, lth=lambda st, c, a, x: html.escape(st.words(c['_lang'], 'academy')['th'][int(a)]))
    widgets.register(site)


def releases(site, lang):
    w = site.words(lang, 'changelog')['items']
    now = tuple(map(int, site.version.split('.')))
    out = []
    for r in load(CONTENT / 'changelog.json'):
        if not r['date'] or tuple(map(int, r['v'].split('.'))) <= now:          # (no date: not released yet, and said so)
            out.append({**r, 'h': w[r['v']][0], 't': w[r['v']][1], 'v': r['v']})
    if not any(r['v'] == site.version and r['date'] for r in out):
        site.notes.append(f'the changelog (content/changelog.json, content/*/changelog.json) has no {site.version} with a date yet')
    return out


def data(site, page, lang, here, w):
    f = globals().get('page_' + page)
    return f(site, lang, here, w) if f else article.data(site, page, lang, here, w) if 'sections' in w else {}


def page_home(site, lang, here, w):
    e, m = load(DOCS / 'data' / 'engines.json')['engines'], load(CONTENT / 'pieces.json')
    demos = [{'style': p['style'], 'name': p['title'].title(), 'bpm': p['bpm'], 'file': f'audio/{p["demo"]["file"]}'} for p in m['pieces']]
    for p in demos:
        site.asset_as(HERE / p['file'], p['file'])
    return {'demos': demos, 'latest': [r for r in releases(site, lang) if r['date']][:4],
            'engines': [{'name': html.escape(x['name']), 'kind': 'syn'} for x in e if x['tracks'] == 'synth'] + [{'name': html.escape(x['name']), 'kind': 'drum'} for x in e if x['tracks'] != 'synth'],
            'band': photo(site, here, 'snow', w['story']['alt']), 'band_by': photo_by(site, lang, 'snow', w['story']['cap'], w['story']['photo']), **arms(site, lang, here),
            'visuals_shot': shot(site, here, 'shaft', next(x['alt'] for x in site.words(lang, 'visuals')['scenes']['list'] if x['id'] == 'shaft')),
            'mit': html.escape((HERE / 'theme' / 'mit.txt').read_text(encoding='utf-8'))}


def places():
    """the names a sound can have, out of the firmware's presets/places.h: (as on the screen, in Ukrainian)"""
    return re.findall(r'^ +P\(\w+, "([A-Z\' -]+)"\)\s*/\* (.+?), \S+ \*/', (APP / 'presets' / 'places.h').read_text(encoding='utf-8'), re.M)


def photo(site, here, k, alt, lazy=True):
    """a photo of photos/, whose authors and licences are in photos/photos.json; a small screen takes NAME-800.jpg, the same photo 800 wide,
    or NAME-tall.jpg, its left part, where the photo fills a phone's whole height"""
    p = load(HERE / 'photos' / 'photos.json')[k]
    src, small = site.up(here) + site.asset(HERE / 'photos' / p.get('file', f'{k}.jpg'), 'photos'), HERE / 'photos' / f'{k}-800.jpg'
    more = f' srcset="{site.up(here)}{site.asset(small, "photos")} 800w, {src} {p["w"]}w" sizes="(min-width: 900px) 640px, 100vw"' if small.exists() else ''
    tall = HERE / 'photos' / f'{k}-tall.jpg'
    pic = (f'<picture><source media="(max-width: 480px)" srcset="{site.up(here)}{site.asset(tall, "photos")}">', '</picture>') if tall.exists() else ('', '')
    return (f'{pic[0]}<img src="{src}"{more} width="{p["w"]}" height="{p["h"]}" alt="{html.escape(alt, quote=True)}"'
            f'{" loading=lazy" if lazy else " fetchpriority=high"} decoding="async">{pic[1]}')


def photo_by(site, lang, k, cap, said):
    p = load(HERE / 'photos' / 'photos.json')[k]
    of = lambda names: html.escape(names.get(lang) or names[site.fallback])
    return (f'{html.escape(cap)} <span class="st-by">{html.escape(said)} <a href="{html.escape(p["page"])}" rel="noopener">{of(p["by"])}</a>{", " + of(p["via"]) if p.get("via") else ""}, '
            f'<a href="{html.escape(p["licurl"])}" rel="noopener license">{p["lic"]}</a></span>')


def arms(site, lang, here):
    """the town's coat of arms, for the corner of its photo; its words are the story page's"""
    w = load(HERE / 'content' / lang / 'story.json')
    return {'arms_img': photo(site, here, 'toretsk', w['arms_alt']), 'arms_page': load(HERE / 'photos' / 'photos.json')['toretsk']['page'], 'arms_cap': w['arms']}


def shot(site, here, k, alt):
    """a picture of the stage (stage/shots/), taken from its own canvas"""
    f = HERE / 'stage' / 'shots' / f'{k}.jpg'
    w, h = seo.size(f)
    return f'<img src="{site.up(here)}{site.asset(f, "stage")}" width="{w}" height="{h}" alt="{html.escape(alt, quote=True)}" loading="lazy" decoding="async">'


def page_visuals(site, lang, here, w):
    """the stage (stage/*.js): its scenes, its songs with their notes (pieces.py notes), the words its script says"""
    latin, up, songs = lang not in ('uk', 'ru'), site.up(here), []
    for p in load(CONTENT / 'pieces.json')['pieces']:
        f, sound = HERE / 'stage' / 'notes' / f'{p["id"]}.json', HERE / 'audio' / p['song']['file']
        if not f.exists() or not sound.exists() or load(f)['title'].upper() != p['title'].upper():
            site.problems.append(f'stage/notes: not the notes of {p["title"]} ({p["id"]}): run pieces.py notes')
            continue
        site.asset_as(sound, 'audio/' + sound.name)
        songs.append({'id': p['id'], 'label': f'{p["style"]} · {p["title"]}', 'notes': up + site.asset(f, 'stage/notes'), 'audio': up + 'audio/' + sound.name})
    for i, h, t in (('how', w['how']['h'], ' '.join(w['how']['steps'] + w['how']['t'])), ('scenes', w['scenes']['h'], ' '.join(x['name'] + ': ' + x['t'] for x in w['scenes']['list'])),
                    ('keys', w['keys']['h'], ' '.join(' '.join(x) for x in w['keys']['list']))):
        site.found.append((lang, here, i, h, t))
    say = {'latin': latin, 'ui': w['ui'], 'songs': songs, 'poster': up + site.asset(HERE / 'stage/shots/flight.jpg', 'stage')}
    return {'songs': songs, 'say': json.dumps(say, ensure_ascii=False).replace('</', '<\\/'), 'keys_list': [{'k': html.escape(k), 't': t} for k, t in w['keys']['list']],
            'cards': [{**x, 'shot': shot(site, here, 'towns-latin' if latin and x['id'] == 'towns' else x['id'], x['alt'])} for x in w['scenes']['list']]}


def page_feedback(site, lang, here, w):
    """a bug or an idea: where it goes is the count's own address (web/install_app.js), the versions are the changelog's"""
    m = re.findall(r"var COUNT = '([^']+)', SITE = '([^']+)';", (APP / 'web/install_app.js').read_text(encoding='utf-8'))
    if len(m) != 1:
        raise SystemExit('web/install_app.js: not one COUNT')
    say = {k: w[k] for k in ('bug', 'idea', 'log', 'send', 'sending', 'bad')}
    return {'to': m[0][0], 'host': m[0][1], 'releases': [r for r in releases(site, lang) if r['date']][:10], 'say': json.dumps(say, ensure_ascii=False).replace('</', '<\\/')}


ABC = 'абвгґдеєжзиіїйклмнопрстуфхцчшщьюя'


def page_story(site, lang, here, w):
    """the photos with their authors under them; every name of places.h, in Ukrainian where the page's letters are Cyrillic"""
    fig = lambda x: {**x, 'photo': f'<figure class="st-ph">{photo(site, here, x["p"], x["alt"])}<figcaption>{photo_by(site, lang, x["p"], x["cap"], w["photo"])}</figcaption></figure>'}
    cyr = lang in ('uk', 'ru')
    names = sorted(places(), key=lambda x: [ABC.find(c) for c in x[1].lower() if c.isalpha()]) if cyr else sorted(places())
    for i, h, t in (('toretsk', w['home']['h'], ' '.join(w['home']['t'])), ('heaps', w['why']['h'], ' '.join(w['why']['t'])), ('names', w['names']['h'], ' '.join(x['h'] for x in w['towns']))):
        site.found.append((lang, here, i, h, t))
    return {'hero': photo(site, here, 'snow', w['hero_alt'], False), 'hero_by': photo_by(site, lang, 'snow', w['hero_cap'], w['photo']),
            **arms(site, lang, here), 'years': [fig(x) for x in w['years']], 'towns': [fig(x) for x in w['towns']],
            'wall_lang': 'uk' if cyr else 'uk-Latn', 'places': [{'name': html.escape(u if cyr else a.title()), 'home': a == 'TORETSK'} for a, u in names]}


def page_features(site, lang, here, w):
    return {'groups': [{**g, 'seam': i % 2 == 0} for i, g in enumerate(w['groups'])]}


def slug(name):
    return name.lower().replace(' ', '-')


def page_engines(site, lang, here, w):
    """the cards: docs/data/engines.json, params.json, presets.json; this page's own words and, where it has them, docs/content/words/engines.json"""
    params, sounds = load(DOCS / 'data' / 'params.json')['params'], [p for p in load(DOCS / 'data' / 'presets.json')['presets'] if p['in_browser']]
    book = DOCS / 'content' / 'words' / 'engines.json'
    book = load(book) if book.exists() else {}
    out = []
    for e in load(DOCS / 'data' / 'engines.json')['engines']:
        name, own, deep = e['name'], w['e'].get(e['name']), json.loads(json.dumps(book.get(e['name'], {}).get(lang, {})).replace('](#', '](docs:'))   # (a link there is a chapter's heading)
        if not own:
            site.problems.append(f'content/{lang}/engines.json: no words for {name}')
            continue
        mine = [p for p in sounds if p['engine'] == name]
        rows, page = '', None
        for p in params:
            if name in p.get('engines', []) and not p['page'].startswith('OP '):
                if p['page'] != page:
                    page = p['page']
                    rows += f'<tr class="page"><th colspan="4" scope="colgroup"><span class="scr">{html.escape(page)}</span></th></tr>'
                at = p.get('default_shown') or p.get('default')
                rows += (f'<tr><td><kbd class="knob">{p["knob"]}</kbd></td><td><span class="scr">{html.escape(p["name"])}</span></td><td>{html.escape(str(p.get("shown") or "").replace(" .. ", "–"))}</td>'
                         f'<td>{html.escape("" if at is None else str(at) + (" " + p["unit"] if p.get("unit") else ""))}</td></tr>')
        table = (f'<div class="tablebox" tabindex="0" role="group" aria-label="{html.escape(name)}"><table><thead><tr><th>{site.s(lang, "ui.knob")}</th><th>{site.s(lang, "ui.parameter")}</th><th>{site.s(lang, "ui.range")}</th>'
                 f'<th>{site.s(lang, "ui.default")}</th></tr></thead><tbody>{rows}</tbody></table></div>') if rows else ''
        d = 'engine-' + slug(name)
        svg = ''
        if (DOCS / 'diagrams' / f'{d}.json').exists():
            svg = f'assets/dg/{d}.{lang}.svg'
            site.write(svg, diagram.svg(d, lang))
        out.append({**own, 'name': html.escape(name), 'slug': slug(name), 'tracks': e['tracks'], 'dg': site.up(here) + svg if svg else '', 'dg_name': name, 'table': table,
                    'marks': ' '.join(sorted({'synth': {'synth'}, 'drum': {'drum'}, 'both': {'synth', 'drum'}}[e['tracks']] | {p['category'].lower() for p in mine if p['category'] != 'DRUM'})),
                    'tr': [{'n': t, 'c': t.lower()} for t in {'synth': ['S1', 'S2', 'S3', 'S4'], 'drum': ['D1', 'D2', 'D3', 'D4'], 'both': ['S1', 'S2', 'S3', 'S4', 'D1', 'D2', 'D3', 'D4']}[e['tracks']]],
                    'bars': ''.join(f'<b{" class=on" if k < e["cost"] else ""}></b>' for k in range(5)), 'said': html.escape(w['load_of'].replace('{n}', str(e['cost']))),
                    'how_t': deep.get('how'), 'use_t': deep.get('use'), 'try_t': deep.get('try'),
                    'presets': ''.join(f'<li><span class="scr">{html.escape(n)}</span></li>' for n in dict.fromkeys(p['name'] for p in mine))})
    cats = [c for c in ('BASS', 'LEAD', 'SYNTH', 'PLUCK', 'KEYS', 'PAD', 'FX') if any(p['category'] == c for p in sounds)]
    f = [('all', w['f_all']), ('synth', w['f_synth']), ('drum', w['f_drum'])] + [(c.lower(), c) for c in cats]
    return {'engines': out, 'filters': [{'id': i, 'name': html.escape(n), 'on': 'true' if i == 'all' else 'false'} for i, n in f]}


def page_changelog(site, lang, here, w):
    return {'items': releases(site, lang)}


def page_docs(site, lang, here, w):
    return docs.page(site, lang, here, w)


def shelf(site, lang, here):
    """docs/lib/blocks.py's tables with this site's links and marks"""
    b = docs.ChapterBlocks(site, lang, here)
    d = base.SiteDoc(site, lang, here, b)
    b.line = lambda t: base.whole(d.line(t))
    return b


def page_signal(site, lang, here, w):
    """the blocks of the signal path, each with its knobs out of docs/data/params.json"""
    b, out = shelf(site, lang, here), []
    for g, group in zip(w['groups'], w['blocks']):
        rows = []
        for x in group:
            links = f'<a class="btn small" href="{site.to("docs:" + x["doc"], lang, here)}">{html.escape(w["more"])}</a>' + (f' <a class="btn small" href="{site.to("engines", lang, here)}">{html.escape(w["cards"])}</a>' if x['id'] == 'osc' else '') + ''.join(lessons(site, lang, here, 'signal', x['id']))
            rows.append({**x, 'try_h': w['try'], 'links': links, 'table': tidy(''.join(b.b_params(p) for p in x['pages'])) if x['pages'] else ''})
            site.found.append((lang, here, x['id'], f'{x["n"]}: {x["h"]}', x['t'] + ' ' + x['try']))
        out.append({'g': g, 'list': rows})
    site.notes += [f'signal {lang}: no {m}' for m in dict.fromkeys(b.missing)]
    return {'blocks': out}


NOTES = ['C', 'C#', 'D', 'D#', 'E', 'F', 'F#', 'G', 'G#', 'A', 'A#', 'B']


def views(data):
    """the panel in each of its modes: what docs/lib/panel.py is to draw; the words on the keys are the screen's own, so the same in every language"""
    T = ['S1', 'S2', 'S3', 'S4', 'D1', 'D2', 'D3', 'D4']
    note = lambda c: [k['note'] for k in data['keys'] if k['colour'] == c]
    n16 = [str(i) for i in range(1, 17)]
    k4 = ['K1', 'K2', 'K3', 'K4']
    b8 = [f'key {k["key"]}' for k in data['keys'] if k['colour'] == 'black'][:8]
    return {'play': dict(screen='home-day', light=['whites', 'blacks'], white=note('white'), black=note('black')),
            'steps': dict(screen='seq-steps', light=['SEQ', 'whites'], white=n16, black=T),
            'patterns': dict(screen='hint-home', light=['HOME', 'whites'], white=['P' + n for n in n16]),
            'mixer': dict(screen='mixer', light=['SEL', 'whites'], white=['MUTE\n' + t for t in T], black=['SOLO\n' + t for t in T]),
            'live': dict(screen='live-main', light=['FX', 'OCT-', 'OCT+', 'whites', *b8, *k4],
                         white=[*['MUTE\n' + t for t in T], *[f'CUT\n{i}' for i in range(1, 5)], 'LOOP\n1/8', 'LOOP\n1/16', 'REV', 'TAPE\nSTOP'], black=['SOLO\n' + t for t in T]),
            'song': dict(screen='song', light=['HOME', 'whites', *k4], white=['P' + n for n in n16], black=['MUTE\n' + t for t in T]),
            'save': dict(screen='save-slots', light=['SAVE', 'whites'], white=n16)}


def page_panel(site, lang, here, w):
    """the control map: every entry of docs/data/controls.json, in the words of docs/content/words/shortcuts.json"""
    d, b = load(DOCS / 'data' / 'controls.json'), shelf(site, lang, here)
    said, params = load(DOCS / 'content' / 'words' / 'shortcuts.json'), load(DOCS / 'data' / 'params.json')['params']
    view = views(d)
    modes = []
    for i, m in enumerate(w['modes']):
        svg = base.lighter(f'<svg class="fm1 dark" viewBox="0 0 1000 640" aria-hidden="true">{"".join(base.panel.draw(view[m["id"]], "en"))}</svg>')
        modes.append({**m, 'now': i == 0, 'on': 'true' if i == 0 else 'false', 'svg': svg, 'enter_l': w['enter']})
    ident = lambda c: 'c-' + {'OCT-': 'oct-down', 'OCT+': 'oct-up'}.get(c, c.lower().replace('_', '-'))
    label = lambda c: {'white_keys': html.escape(w['white']), 'black_keys': html.escape(w['black'])}.get(c['id']) or html.escape(c['manual_name'] if c['id'] != 'ALGORITHM' else 'ALGORITHM')
    by = {e['id']: e for c in d['controls'] for e in c['entries']}
    group = lambda e, own: 'key' if e['kind'] == 'key' else 'turn' if e['kind'] == 'turn' else 'tap' if own and e['kind'].startswith('tap') else 'hold' if own and e['kind'] in ('hold', 'by itself') else 'combo'
    controls, dropped = [], 0
    for c in d['controls']:
        rows = {k: [] for k in ('tap', 'hold', 'turn', 'key', 'combo')}
        for e, own in [(e, True) for e in c['entries']] + [(by[i], False) for i in c.get('also', []) if i in by]:
            named = set(re.findall(r'K[1-4]', ' '.join(e['gesture'])))
            if c['id'] in ('K1', 'K2', 'K3', 'K4') and named and c['id'] not in named and not any('-K' in g for g in e['gesture']):
                continue
            if e['result'] not in said:                                    # (a page's knob: in the table of the pages below)
                dropped += own and c['id'] not in ('K1', 'K2', 'K3', 'K4')
                continue
            do = ' <span class="then">→</span> '.join(b.gesture(g) for g in e['gesture'])
            where = '' if e['context'] == 'any page' else b.text(b.say('shortcuts', e['context'], e['context']))
            r = f'<tr><td class="do">{do}</td><td>{b.text(b.say("shortcuts", e["result"]))}</td><td class="where">{where}</td></tr>'
            if r not in rows[group(e, own)]:
                rows[group(e, own)].append(r)
        t = ''
        head = f'<thead><tr><th>{w["th"]["do"]}</th><th>{w["th"]["res"]}</th><th>{w["th"]["where"]}</th></tr></thead>'
        for k, l in rows.items():
            if l:
                t += f'<h3>{html.escape(w["g"][k])}</h3><div class="tablebox" tabindex="0" role="group" aria-label="{html.escape(w["g"][k], quote=True)}"><table class="shortcuts">{head}<tbody>{"".join(l)}</tbody></table></div>'
        if c['id'] in ('K1', 'K2', 'K3', 'K4'):
            p = [x for x in params if x['knob'] == c['id'] and not x.get('engines')]
            tr = ''.join(f'<tr><td><span class="scr">{html.escape(x["page"])}</span></td><td><span class="scr">{html.escape(x["name"])}</span></td><td>{html.escape(str(x.get("shown") or "").replace(" .. ", "–"))}</td><td>{b.text(b.say("params", x["id"]))}</td></tr>' for x in p)
            t += (f'<h3>{html.escape(w["g"]["pages"])}</h3><div class="tablebox" tabindex="0" role="group" aria-label="{html.escape(w["g"]["pages"], quote=True)}"><table class="params4"><thead><tr><th>{site.s(lang, "ui.page")}</th><th>{site.s(lang, "ui.parameter")}</th><th>{site.s(lang, "ui.range")}</th><th>{w["th"]["res"]}</th></tr></thead><tbody>{tr}</tbody></table></div>')
        own = w['c'][c['id']]
        controls.append({'id': ident(c['id']), 'label': label(c), 't': own['t'], 'doc': 'docs:' + own['doc'], 'tables': t})
        site.found.append((lang, here, ident(c['id']), html.unescape(label(c)), own['t']))
    if dropped:
        site.notes.append(f'the control map, {lang}: {dropped} actions have no words')
    site.notes += [f'the control map, {lang}: no {m}' for m in dict.fromkeys(b.missing)]
    hits = ''
    for x in d['layout']['controls']:
        c = x['control']
        if c.startswith('key'):
            continue
        l, t, wd, h = (x['x'] - 40, x['y'] - 46, 80, 78) if x['shape'] == 'circle' else (x['x'] - 5, x['y'] - 8, x['w'] + 10, x['h'] + 16)
        name = next((q for q in d['controls'] if c in (q['id'], q['manual_name'])), None)
        if name:
            hits += f'<a class="hit" href="#{ident(name["id"])}" data-b="{ident(name["id"])}" aria-label="{label(name)}" style="left:{l / 10:.2f}%;top:{t / 6.4:.2f}%;width:{wd / 10:.2f}%;height:{h / 6.4:.2f}%"></a>'
    for c, y, h in (('black_keys', 348, 100), ('white_keys', 452, 156)):
        name = next(q for q in d['controls'] if q['id'] == c)
        hits += f'<a class="hit" href="#{ident(c)}" data-b="{ident(c)}" aria-label="{label(name)}" style="left:4%;top:{y / 6.4:.2f}%;width:92%;height:{h / 6.4:.2f}%"></a>'
    return {'modes': modes, 'controls': controls, 'hits': hits}
