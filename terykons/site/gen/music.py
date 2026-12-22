# SPDX-License-Identifier: MPL-2.0
"""Sound demos and factory packs. content/pieces.json (written by pieces.py) has what was measured and counted, content/LANG/music.json
and packs.json the words. A piece is a style: its demo (audio/ID.mp3) and its song (audio/ID-song.mp3), its cover
docs/art/pick/ID.jpg (a pack's: pack-ID.jpg, else its style's), else a drawing of terricons made of its own wave."""
import html
import json

from .parts import lessons
from .site import APP, CONTENT, DOCS, HERE, load

LOOK = {'TECHNO': ('#ff8a2a', '#3a1a10', '#0d0a10'), 'DUB TECHNO': ('#e9775c', '#33141c', '#0b0709'), 'AMBIENT': ('#a9c4e8', '#1a2740', '#090c14'), 'ELECTRO': ('#4fd2e6', '#10303a', '#070d12'), 'HARD TECHNO': ('#ff4a2a', '#4a120a', '#0f0807'),
        'ACID TECHNO': ('#b6ec3a', '#203a10', '#090d07'), 'CLUB': ('#ff7fb0', '#3b1230', '#0e0710'), '': ('#f3e4c6', '#3a3128', '#0c0a09')}      # ('': a pack of several styles)


def ridge(wave, h=100, floor=6):
    """a wave as terricons: one line of heights over a base"""
    n = len(wave)
    return f'M0 {h}' + ''.join(f'L{i + .5:g} {h - floor - v * (h - floor - 4) / 99:.0f}' for i, v in enumerate(wave)) + f'L{n} {h}z'


def picture(site, here, *names):
    """the cover drawn for it: the first of these names there is in docs/art/pick, or nothing"""
    art = next((f for n in names for f in [DOCS / 'art' / 'pick' / f'{n}.jpg'] if f.exists()), None)
    return f'<img class="cover" src="{site.up(here)}{site.asset(art, "covers")}" width="300" height="300" loading="lazy" alt="">' if art else ''


def cover(p):
    """a cover for a piece that has none yet: a disc over three ridges, all out of its wave"""
    hot, mid, dark = LOOK.get(p['style'], LOOK['TECHNO'])
    w, out = p['song']['wave'], ''
    n = len(w)
    for k, (step, base, high, fill) in enumerate(((60, 236, 104, mid), (48, 268, 84, dark), (34, 300, 62, '#050407'))):
        at = [max(w[i:i + step]) * .6 + 40 * ((i // step + k) % 2) for i in range(0, n - step + 1, step)]
        d = f'M0 300L0 {base}' + ''.join(f'L{(i + .5) * 300 / len(at):.0f} {base - v * high / 100:.0f}L{(i + 1) * 300 / len(at):.0f} {base - 6 * ((i + k) % 3)}' for i, v in enumerate(at)) + 'L300 300z'
        out += f'<path d="{d}" fill="{fill}" stroke="{hot}" stroke-width="2" stroke-opacity="{(.9, .5, .3)[k]}"/>'
    return (f'<svg class="cover" viewBox="0 0 300 300" aria-hidden="true"><rect width="300" height="300" fill="{dark}"/><circle cx="{70 + p["bpm"] % 160}" cy="96" r="{34 + p["song"]["bars"] % 23}" fill="{hot}"/>{out}</svg>')


def audio(site, here, f, name):
    if not f.exists():
        site.notes.append(f'no {f.name}: shown without a player')
        return ''
    site.asset_as(f, 'audio/' + name)
    return site.up(here) + 'audio/' + name


def clock(s):
    return f'{int(s) // 60}:{int(s) % 60:02d}'


def page_music(site, lang, here, w):
    d = load(CONTENT / 'pieces.json')
    comma = site.s(lang, 'lang.comma')
    num = lambda x: f'{x:+g}'.replace('.', comma).replace('-', '−')
    out = []
    for p in d['pieces']:
        own = w['pieces'].get(p['id'])
        if not own:
            site.problems.append(f'music {lang}: no words of {p["id"]}')
            continue
        s, fx, m = p['seq'], p['fx'], p['master']
        seq = [(w['n'][k], v) for k, v in (('locks', s['locks']), ('cond', s['cond']), ('fill', s['fill']), ('micro', s['micro']), ('ratchet', s['ratchet']),
                                           ('slide', s['slide']), ('sounds', s['sounds']), ('swing', f'{p["swing"]} %' if p['swing'] != 50 else 0)) if v]
        proc = []
        if s['ducked']:
            for src in sorted(set(s['ducked'].values())):
                proc.append((f'{w["duck"]} {src}', ', '.join(sorted((t for t, x in s['ducked'].items() if x == src), key=lambda t: 'SD'.index(t[0]) * 4 + int(t[1])))))
        if fx['hall']:
            proc.append(('`HALL`', f'{fx["hall"]}, `TIME` {fx["hall_time"]}, `TONE` {fx["tone"]}' + (f', `{fx["quality"].split()[0]}`' if fx['quality'] != 'DIGITAL' else '')))
        if fx['echo']:
            proc.append(('`ECHO`', f'{fx["echo"]}, `TIME` {fx["echo_time"]}, `FEEDBACK` {fx["feedback"]}'))
        if m['drive']:
            proc.append(('`MASTER`', f'`DRIVE` {m["drive"]}, `WARMTH` {m["warmth"]}' + (f', `GAIN` {num(m["gain"])}' if m.get('gain') else '')))
        if m['glue']:
            proc.append(('`GLUE`', str(m['glue'])))
        if m['low'] or m['mid'] or m['high']:
            proc.append(('`EQ`', ', '.join(f'`{k.upper()}` {num(m[k])}' for k in ('low', 'mid', 'high') if m[k])))
        decks = [{'name': w[k], 'about': w[k + '_t'].replace('{bars}', str(x['bars'])).replace('{place}', str(p['place'])).replace('{patterns}', str(x.get('patterns'))).replace('{rows}', str(x.get('rows'))),
                  'secs': x['seconds'], 'src': audio(site, here, HERE / 'audio' / x['file'], x['file']), 'shape': ridge(x['wave']), 'n': len(x['wave']), 'tt': f'{p["title"]}, {w[k]}'}
                 for k in ('song', 'demo') for x in [p[k]]]
        out.append({**own, 'id': p['id'], 'title': p['title'], 'style': p['style'], 'bpm': p['bpm'], 'decks': decks, 'hot': LOOK.get(p['style'], LOOK['TECHNO'])[0],
                    'cover': picture(site, here, p['id']) or cover(p),
                    'eng': [{'track': t, 'names': ''.join(f'<span class="scr">{html.escape(x)}</span> ' for x in e)} for t, e in p['engines'].items()],
                    'seq': [{'k': k, 'v': str(v)} for k, v in seq], 'proc': [{'k': k, 'v': v} for k, v in proc], 'docto': 'docs:' + own['doc'], 'lessons': ''.join(lessons(site, lang, here, 'piece', p['id']))})
        site.found.append((lang, here, p['id'], f'{p["title"]}: {p["style"]}', own['t']))
    cmp, was = [], []
    for c in d.get('compare', []):
        old = c['id'].startswith('was-')
        p = next((p for p in d['pieces'] if 'was-' + p['id'] == c['id']), None)
        own = {'h': p['style'], 't': w['was']['t'].get(p['id'], ''), 'to': 'music#' + p['id'], 'sides': w['was']['sides']} if old and p else w['cmp'].get(c['id'])
        if not own or not own['t']:
            site.problems.append(f'music {lang}: no words of the comparison {c["id"]}')
            continue
        sides = [{'n': own['sides'][s['side']], 'src': audio(site, here, HERE / 'audio' / s['file'], s['file']), 'secs': s['seconds'], 'on': i == 0} for i, s in enumerate(c['sides'])]
        (was if old else cmp).append({**own, 'id': c['id'], 'list': sides})
    return {'pieces': out, 'compare': cmp, 'since': {'h': w['was']['h'], 'lead': w['was']['lead'], 'list_': was} if was else None, 'test_now': [1] if d.get('test') else [], 'say': json.dumps({k: w[k] for k in ('play', 'stop', 'fail')}, ensure_ascii=False)}


def page_packs(site, lang, here, w):
    p = [x for x in load(DOCS / 'data' / 'presets.json')['presets'] if x['in_browser']]
    banks = [{**b, 'n': sum(x['bank'] == b['id'] for x in p), 'low': b['id'].lower()} for b in w['banks']]
    cats = [{'id': k.lower(), 'h': v, 'n': sum(x['category'] == k for x in p),
             'list': [{'n': x['name'], 'e': x['engine'], 'b': x['bank'].lower()} for x in p if x['category'] == k]} for k, v in w['cats'].items()]
    dl, say = packs_dl(site, lang, here, w)
    shot = site.functions['screen'](site, {'_lang': lang, '_here': here}, f'data-demos | {w["demos_h"]}', [w])
    return {'banks': banks, 'cats_list': cats, 'dl': dl, 'dl_any': [1] if dl else [], 'say': say, 'demos_shot': shot}


def packs_dl(site, lang, here, w):
    """the packs to download: content/packs.json (music/packs.py; a line taken out there is a pack left out), each with its words, its
    recording, its zip at packs/files/, and what web/packs/ needs to put it into an FM-1: its script and its words"""
    f, m = CONTENT / 'packs.json', site.words(lang, 'music')
    d, up, dl = load(f) if f.exists() else {'packs': [], 'demos': []}, site.up(here), []
    ctx = {'_lang': lang, '_here': here, '_page': 'packs', '_what': f'packs {lang}'}
    for x in d['packs']:
        own, a = w['packs'].get(x['id']), x['audio']
        if not own:
            site.problems.append(f'packs {lang}: no words of {x["id"]}')
            continue
        site.asset_as(HERE / 'packs' / x['file'], 'packs/files/' + x['file'])
        bpm, names = [p['bpm'] for p in x['patterns']], {p['id']: p for p in x['patterns']}
        dl.append({**own, 'id': x['id'], 'title': x['title'], 'style': x['style'] or w['mixed'], 'href': up + 'packs/files/' + x['file'], 'hot': LOOK.get(x['style'], LOOK[''])[0],
                   'cover': picture(site, here, 'pack-' + x['id'], x['style'].lower().replace(' ', '-')) or cover({'style': x['style'], 'bpm': bpm[0], 'song': {'wave': a['wave'], 'bars': len(bpm) * 3}}),
                   'tags': [f'{bpm[0]} BPM' if len(set(bpm)) == 1 else f'{min(bpm)}–{max(bpm)} BPM', *([own['key']] if own['key'] else []), w['tag_patterns'].replace('{n}', str(len(bpm))),
                            *([w['tag_song'].replace('{n}', str(x['rows']))] if x.get('rows') else [])],
                   'src': audio(site, here, HERE / 'audio' / a['file'], a['file']), 'secs': a['seconds'], 'shape': ridge(a['wave']), 'n': len(a['wave']),
                   'marks': {'list': [{'at': clock(k['at']), 'name': names[k['id']]['name'], 'bpm': names[k['id']]['bpm']} for k in a['marks']]} if a.get('marks') else None})
        site.found.append((lang, here, 'pack-' + x['id'], f'{x["title"]}: {w["dl_h"]}', own['t']))
    if dl:
        for n in ('logic.js', 'page.js'):
            site.asset_as(APP / 'web' / 'packs' / n, 'packs/' + n)
    words = json.dumps({'ins': {k: site.line(ctx, v) for k, v in w['ins'].items()}, 'demos': d['demos']}, ensure_ascii=False).replace('</', '<\\/')
    return dl, {'player': json.dumps({k: m[k] for k in ('play', 'stop', 'fail')}, ensure_ascii=False), 'seek': m['seek'], 'none': m['none'], 'words': words, 'js': up + 'packs/page.js'}
