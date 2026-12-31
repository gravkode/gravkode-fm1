# SPDX-License-Identifier: MPL-2.0
"""The Academy: the overview of its six levels and a page for each lesson that is written.

A lesson is docs/content/academy/NN-slug.json (six languages, its actions) with what the simulator said of it, docs/content/academy/made/
(docs/tools/lesson.py makes that and checks both; the format: docs/DOCUMENTATION_PIPELINE.md). Its page is academy/SLUG/ in every language; what the
interactive lesson needs (web/lesson/player.js) goes to assets/academy/SLUG.json, the same for all. Everything here is on the page without a script."""
import base64
import html
import json
import re
import sys
import zlib

from . import docs, seo
from . import site as base
from .site import DOCS, HERE, TRACKS

sys.path.insert(0, str(DOCS / 'tools'))
import lesson as tool                             # noqa: E402  (the one reader of an action's words)

KNOBS = {'K1', 'K2', 'K3', 'K4'}
AUDIO = HERE / 'audio' / 'academy'


def colon(lang):
    """between a word and what it names: French has a space before it"""
    return '\u00a0: ' if lang == 'fr' else ': '


def plural(n, forms):
    """"click|clicks", or one|few|many for the Slavic languages"""
    forms = forms.split('|')
    if len(forms) == 2:
        return forms[n != 1]
    return forms[0 if n % 10 == 1 and n % 100 != 11 else 1 if n % 10 in (2, 3, 4) and n % 100 not in (12, 13, 14) else 2]


# ---- a step's actions as rows: what one hand does in one go
def rows(x, made):
    """[[row, ..] a step]: {acts, held, ops, wait, times, until, said}; the same button several times running is one row"""
    out, start, have = [], [], made['first']
    for step, done in zip(x.steps, made['acts']):
        start.append(have)
        mine = []
        for a, d in zip([a for a in step['acts'] if not isinstance(a, str)], done):
            act = {'held': a.held, 'ops': [[o[1], o[2]] if o[0] == 'turn' else [o[1]] for o in a.ops]}
            if a.wait:
                act['wait'] = round(a.wait[0] if a.wait[1] == 'ms' else a.wait[0] * 240000 / x.data['bpm'])
            last = mine[-1] if mine else None
            if last and not a.held and not a.wait and act == last['acts'][-1] and len(a.ops) == 1 and a.keys and a.keys[0] in tool.BUTTONS and a.keys[0] not in ('PLAY', 'REC', 'SAVE'):
                last['acts'].append(act)
                last.update(until=d['until'], said=d['said'], **({'now': d['now']} if 'now' in d else {}))
                have = d.get('now', have)
                continue
            row = {'acts': [act], 'until': d['until'], 'said': d['said'], 'a': a}
            have = d.get('now', have)             # (the steps on after it, every track's: what another pattern, a paste, x2 change at once)
            if 'grid' in d['until']:
                row['all'] = have.get(d['until']['track'], [])
            elif 'now' in d:
                row['now'] = have
            mine.append(row)
        out.append(mine)
    return out, start


def left(site, n):
    """the patterns lesson N leaves in the FM-1, its own and those of the lessons it starts from"""
    if n is None:
        return []
    l = site.lessons[n]
    return sorted({l['x'].data.get('pattern', 7), *map(int, l['made'].get('more', {})), *left(site, l['x'].data.get('from'))})


def told(w, row):
    """a row in words: "Hold [[HOME]] and press [[W7]]", and what the FM-1 shows then"""
    d, a, u, n = w['do'], row['a'], row['until'], len(row['acts'])
    said = row['said']
    caps = lambda ks: ' '.join(f'[[{k}]]' for k in ks)
    shows = '' if any(k in u for k in ('grid', 'playing', 'played', 'hold', 'wait', 'rec')) else u['page'] if 'page' in u and 'heard' not in u else said
    shows = re.sub(r'^(PRESET|ALGO) ', '', shows) if u.get('heard') in ('PRESET', 'ALGO') else ', '.join(u['said']) if len(u.get('said', [])) > 1 else shows
    shows = re.sub(r'^PAGE (.+), \d+ OF \d+$', r'\1', shows)
    if a.wait and 'hold' in u:
        return d['hold_for'].replace('{c}', caps(a.held)).replace('{s}', f'{row["acts"][0]["wait"] / 1000:g}'), '', ''
    if a.wait:
        k = max(1, round(a.wait[0])) if a.wait[1] == 'bars' else 0
        return (d['listen'].replace('{n}', f'{k} {plural(k, d["bars"])}') if k else d['listen_ms']), '', ''
    if 'playing' in u:
        return d['play' if u['playing'] else 'stop'].replace('{c}', caps(a.keys)), '', ''
    if 'rec' in u and a.kind == 'turn':
        return d['rest'].replace('{c}', caps([a.knob])).replace('{n}', f'{abs(a.n)} {plural(abs(a.n), d["clicks"])}'), '', ''
    if a.kind == 'turn' and not a.held:
        t = d['turn_r' if a.n > 0 else 'turn_l'].replace('{c}', caps([a.knob])) + ' ' + d['to'].replace('{v}', f'`{shows}`')
        return t[0].upper() + t[1:], '', f'{abs(a.n)} {plural(abs(a.n), d["clicks"])}' if a.knob not in KNOBS else ''
    parts = [d['hold'].replace('{c}', caps(a.held))] if a.held else []
    ops, keys = [], []
    for o in a.ops:
        if o[0] == 'turn':
            ops += [d['press'].replace('{c}', caps(keys))] if keys else []
            keys = []
            ops.append(d['turn_r' if o[2] > 0 else 'turn_l'].replace('{c}', caps([o[1]])))
        else:
            keys.append(o[1])
    ops += [d['play_notes' if ('played' in u or 'rec' in u) and not a.held else 'press'].replace('{c}', caps(keys))] if keys else []
    parts += ops
    t = parts[0] if len(parts) == 1 else ', '.join(parts[:-1]) + d['and'] + parts[-1]
    if n > 1:
        t += f' {n} {plural(n, d["times"])}'
    return t[0].upper() + t[1:], shows, ''


# ---- grids
def grids(site, lang, here, tracks):
    """the pattern as it is, a grid for each length"""
    b, out = docs.ChapterBlocks(site, lang, here), []
    for n in sorted({g['length'] for g in tracks.values()}):
        lines = []
        for t in TRACKS:
            g = tracks.get(t)
            if not g or g['length'] != n:
                continue
            cells = ['.'] * n
            for at, notes, vel, length, _ in g['steps']:
                cells[at - 1] = notes[0] if notes else 'X' if vel >= 90 else 'x' if vel >= 60 else 'o'
                for k in range(at, min(n, at - 1 + length)):
                    cells[k] = '-' if cells[k] == '.' else cells[k]
            lines.append(f'{t} ' + ' '.join(cells))
        out.append(b.b_grid('', '\n'.join(lines)).replace('<figure class="grid', '<figure tabindex="0" class="grid'))
    return ''.join(out)


def trk(t):
    return f'<kbd class="trk {t.lower()}">{t}</kbd>' if t else ''


# ---- every lesson once
def plan(site):
    site.lessons = {}
    for n, x in tool.lessons().items():
        f = tool.MADE / f'{x.slug}.json'
        if not f.exists():
            site.problems.append(f'docs/content/academy/made/{x.slug}.json is not there: docs/tools/lesson.py check --make {n}')
            continue
        made = base.load(f)
        if [len([a for a in s['acts'] if not isinstance(a, str)]) for s in x.steps] != [len(r) for r in made['acts']]:
            raise SystemExit(f'{f} is not of this lesson as it is now: docs/tools/lesson.py check --make {n}')
        name = x.slug.split('-', 1)[1]
        site.lessons[n] = {'x': x, 'made': made, 'name': name, 'path': f'academy/{name}/'}
    for n, l in site.lessons.items():
        l['sounds'], y = dict(l['made']['sounds']), l
        while (k := y['x'].data.get('from')) is not None:           # (a track's sound is as an earlier lesson left it)
            y = site.lessons[k]
            l['sounds'] = {**y['made']['sounds'], **l['sounds']}
        was, more = l['made']['before'], l['made'].get('more', {})
        grid = lambda t: l['made']['tracks'].get(t) != was.get(t) or any(g.get(t) and g[t] != was.get(t) for g in more.values())
        l['tracks'] = [t for t in TRACKS if grid(t) or t in l['made']['sounds'] or any(v[0] == t for v in l['made']['values'])]


def number(site, l):
    """what the interactive lesson needs, in one file for all languages"""
    x, made = l['x'], l['made']
    steps, start = rows(x, made)
    l['rows'] = steps
    unpack = lambda t: base64.b64encode(zlib.decompress(base64.b64decode(t))).decode()
    st = made.get('state')
    d = {'n': x.n, 'slug': l['name'], 'from': {'settings': unpack(st['settings']), 'files': {k: unpack(v) for k, v in st['files'].items()}, 'pattern': st['pattern']} if st else None,
         'steps': [{'id': s['id'], 'grid': g, 'rows': [{**{k: v for k, v in r.items() if k not in ('a', 'said')}, 'held': r['acts'][0]['held'], 'ops': r['acts'][0]['ops'], **({'wait': r['acts'][0]['wait']} if 'wait' in r['acts'][0] else {})} for r in rs]}
                   for s, g, rs in zip(x.steps, start, steps)]}
    site.write(f'assets/academy/{l["name"]}.json', json.dumps(d, separators=(',', ':')))


def takes(site, l, lang, here, w):
    """{name: {n: its name, src, secs}} and the pairs that are compared"""
    x, up = l['x'], site.up(here)

    def one(f, name, secs):
        if not f.exists():
            site.problems.append(f'no {f.relative_to(HERE)}: docs/tools/lesson.py audio {x.n}')
            return None
        site.asset_as(f, f'audio/academy/{f.name}')
        return {'n': x.data['text'][lang]['takes'][name], 'src': f'{up}audio/academy/{f.name}', 'secs': f'{secs:.2f}'}
    bar = 240 / x.data['bpm']
    alike = {k for p in x.data.get('compare') or [] for k in p} - {'result'}      # (compared: heard as loops alone, below)
    all_ = {k: one(AUDIO / f'{x.slug}-{k}.mp3', k, t['bars'] * bar + t.get('tail', 1200) / 1000) for k, t in x.data.get('takes', {}).items() if k not in alike}
    pairs = []
    for p in x.data.get('compare') or []:
        secs = max(x.data['takes'][k]['bars'] for k in p) * bar
        s = [one(AUDIO / f'{x.slug}-{k}-loop.mp3', k, secs) for k in p]
        if all(s):
            pairs.append({'list': s})
    return {k: v for k, v in all_.items() if v}, pairs


def lessons(site, put):
    """the pages"""
    order = sorted(site.lessons)
    for l in site.lessons.values():
        number(site, l)
    for lang in site.langs:
        if not site.exists('academy', lang):
            continue
        w = site.words(lang, 'academy')
        for i, n in enumerate(order):
            l, prefix = site.lessons[n], site.langs[lang]['lang']['prefix']
            x, made, here = l['x'], l['made'], prefix + l['path']
            t, up = x.data['text'][lang], site.up(here)
            ctx = {'_lang': lang, '_here': here, '_page': 'lesson', '_what': f'lesson {n} {lang}', '_up': up}
            line = lambda s: site.line(ctx, s)
            plain = lambda s: html.unescape(re.sub(r'<[^>]+>', '', line(s)))
            shots = {f.stem[len(x.slug) + 1:]: f for f in tool.SCREENS.glob(f'{x.slug}-*.png')}
            steps = []
            for s, rs in zip(x.steps, l['rows']):
                q = t['steps'][s['id']]
                do = []
                for r in rs:
                    a, shows, clicks = told(w, r)
                    do.append({'t': line(a), 'shows': f'<span class="to" aria-hidden="true">→</span><span class="sr">: </span><span class="scr">{html.escape(shows)}</span>' if shows else '', 'clicks': html.escape(clicks)})
                shot = shots.get(s['id'])
                steps.append({'id': s['id'], 'h': q['h'], 't': q['t'], 'pc': {'h': w['pc_h'], 'list': q['pc']} if q.get('pc') else None, 'tip': q.get('tip'), 'do': do, 'img': up + site.asset(shot, 'screens') if shot else '', 'alt': html.escape(w['shot'].replace('{h}', plain(q['h'])), quote=True)})
            all_, pairs = takes(site, l, lang, here, w)
            src = x.data.get('from')
            level = w['levels'][x.data['level'] - 1]
            facts = [(w['f']['minutes'], w['f']['min'].replace('{n}', str(x.data['minutes']))), (w['f']['hard'], w['f']['hards'][x.data['hard'] - 1]), (w['f']['bpm'], f'{x.data["bpm"]} BPM')]
            if x.data['key']:
                facts.append((w['f']['key'], w['f']['keys'][x.data['key']]))
            facts = [{'k': k, 'v': html.escape(v)} for k, v in facts] + ([{'k': w['f']['tracks'], 'v': ' '.join(trk(q) for q in l['tracks'])}] if l['tracks'] else [])
            near = lambda k: {'to': site.up(here) + prefix + site.lessons[k]['path'], 'h': f'{k}. {plain(site.lessons[k]["x"].data["text"][lang]["title"])}'} if k is not None else None
            values = ''.join(f'<tr><td>{trk(a) or html.escape(w["all_t"])}</td><td><span class="scr">{html.escape("HOME" if b == "TEMPO" else b)}</span></td><td><span class="scr">{html.escape(c)}</span></td><td><span class="scr">{html.escape(v)}</span></td></tr>' for a, b, c, v in made['values'])
            sounds = ''.join(f'<tr><td>{trk(q)}</td><td><span class="scr">{html.escape(l["sounds"][q]["engine"])}</span></td><td><span class="scr">{html.escape(l["sounds"][q]["preset"])}</span></td></tr>' for q in l['tracks'] if q in l['sounds'])
            after = grids(site, lang, here, made['tracks']) if made['tracks'] != made['before'] else ''
            more = {str(x.data.get('pattern', 7)): after, **{p: grids(site, lang, here, g) for p, g in made.get('more', {}).items()}} if made.get('more') else {}
            if more:                              # (several patterns: each under its number)
                after = ''.join(f'<h3 class="pno"><span class="scr">PATTERN {p}</span></h3>{g}' for p, g in sorted(more.items(), key=lambda q: int(q[0])) if g)
            song = ''.join(f'<tr><td>{i + 1}</td><td><span class="scr">PATTERN {p}</span></td><td>{k}</td><td>{" ".join(trk(q) for q in m)}</td></tr>' for i, (p, k, m) in enumerate(made.get('song', [])))
            ctx.update(t=t, w=w, n=n, title=t['title'], short=t['short'], goal=t['goal'], lead=t['lead'], result=t['result'], mistakes=t['mistakes'], more=t['more'], steps=steps, facts=facts,
                       level=w['level'].replace('{n}', str(x.data['level'])) + colon(lang) + level['h'], lesson=w['lesson'].replace('{n}', str(n)),
                       crumbs_=[{'to': site.to(p, lang, here), 't': site.s(lang, 'nav.' + p)} for p in ('home', 'academy')],
                       main_take={**all_['result'], 'tt': html.escape(f'{plain(t["title"])}: {all_["result"]["n"]}', quote=True)} if 'result' in all_ else None,
                       others={'list': [{**v, 'tt': html.escape(f'{plain(t["title"])}: {v["n"]}', quote=True)} for k, v in all_.items() if k != 'result']} if any(k != 'result' for k in all_) else None,
                       pairs={'list': pairs} if pairs else None,
                       before={'t': (w['from_ns'].replace('{p}', ', '.join(map(str, left(site, src)))) if len(left(site, src)) > 1 else w['from_n']).replace('{n}', str(src)).replace('{to}', f'file:{prefix}{site.lessons[src]["path"]}'), 'grid': grids(site, lang, here, made['before'])} if src is not None else None, empty=src is None,
                       after=after, song=song, needs={'list': t['need']} if t.get('need') else None, values=values, sounds=sounds, prev=near(order[i - 1] if i else None), next=near(order[i + 1] if i + 1 < len(order) else None),
                       overview=site.to('academy', lang, here), say=json.dumps({'play': site.s(lang, 'ui.play'), 'stop': site.s(lang, 'ui.stop'), 'fail': w['fail']}, ensure_ascii=False).replace("'", '&#39;'),
                       lab=json.dumps({'name': x.slug, 'data': f'{up}assets/academy/{l["name"]}.json', 'player': f'{up}lesson/player.js', 'compare': src is not None, 'w': w['lab']}, ensure_ascii=False).replace('&', '&amp;').replace("'", '&#39;'))
            langs = {k: site.langs[k]['lang']['prefix'] + l['path'] for k in site.langs if site.exists('academy', k)}
            tail = ' ' + site.s(lang, 'seo.lesson_d').replace('{n}', str(n)).replace('{min}', w['f']['min'].replace('{n}', str(x.data['minutes'])))
            about = lambda s: s + tail if len(s + tail) <= seo.TEXT else seo.cut(s)
            put(site, here, lang, langs, 'lesson', f'{plain(t["title"])} · {site.s(lang, "nav.academy")} · Terykons', about(plain(t['short'])), site.render('lesson', ctx),
                {'scripts': ['player.js', 'academy.js'], 'seo': seo.fit(plain(t['title']), site.s(lang, 'seo.lesson')), 'day': seo.day(site, [tool.SRC / f'{x.slug}.json']), 'name': plain(t['title']), 'way': seo.way(site, lang, 'academy'),
                 'ld': seo.lesson(site, lang, x, w, plain(t['goal']))})
            site.found.append((lang, here, 'main', plain(t['title']), ' '.join([t['short'], t['goal'], t['lead'], *(f'{q["h"]} {q["t"]}' for q in t['steps'].values())]), site.s(lang, 'nav.academy')))


def page_academy(site, lang, here, w):
    """the overview: six levels, sixty lessons; one that is not written yet is a line without a link"""
    out, n = [], 0
    prefix = site.langs[lang]['lang']['prefix']
    for k, lv in enumerate(w['levels']):
        rows_ = []
        for title in lv['list']:
            n += 1
            l = site.lessons.get(n)
            if l:
                t = l['x'].data['text'][lang]
                rows_.append({'n': n, 'on': {'to': site.up(here) + prefix + l['path'], 'slug': l['x'].slug, 'steps': len(l['x'].steps), 'title': t['title'], 'short': t['short'], 'min': w['f']['min'].replace('{n}', str(l['x'].data['minutes']))}, 'title': t['title']})
            else:
                rows_.append({'n': n, 'on': None, 'title': title})
        out.append({**lv, 'n': k + 1, 'level': w['level'].replace('{n}', str(k + 1)), 'rows': rows_, 'seam': k % 2 == 1, 'soon': site.s(lang, 'ui.soon')})
        site.found.append((lang, here, f'level-{k + 1}', f'{w["level"].replace("{n}", str(k + 1))}{colon(lang)}{lv["h"]}', lv['t'] + ' ' + ' '.join(r['title'] for r in rows_)))
    first = site.lessons[min(site.lessons)]
    return {'levels_': out, 'first': site.up(here) + prefix + first['path'], 'say_': json.dumps(w['prog'], ensure_ascii=False).replace("'", '&#39;')}
