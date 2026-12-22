# SPDX-License-Identifier: MPL-2.0
"""The FM-1 from above, as a vector drawing: its panel from docs/data/controls.json (layout: the emulator's own geometry), and
what a mode does with each control. docs/panels/NAME.json is a variant:

{"title": {en, uk, ru}, "alt": {..}, "screen": "live", "theme": "line" | "dark",
 "crop": [x, y, w, h],                      a part of it (the panel is 1000 x 640); "only": ["K1", ..]: nothing but these and the screen
 "light": ["HOME", "K1", "key 3", "whites", "blacks"],       lit in amber, the rest quiet when there are any
 "roles": {"K1": {en, uk, ru}, "OCT-,OCT+": ..},             a word under a control (a list of them: one word, centred)
 "white": [16 words or null], "black": [11 words or null],    on the keys; "colors": true: the tracks' colours on S1..D4
 "marks": [{"at": "K1", "n": 1, "text": {..}}],               a number at a control, its text in the legend under the drawing
 "ports": [{"icon": "usb" | "midi" | "phones" | "wifi" | "bt", "text": {..}}],      a row beside it: a connection, not a place
 "note": {..}}

press("HOME+SEL, K1", lang) is the little one a lesson shows beside a step: what to press lit, a hand's order in numbers."""
import base64
import html
import json
import pathlib

from .diagram import word, wrap, width

DOCS = pathlib.Path(__file__).resolve().parent.parent
DATA = json.loads((DOCS / 'data' / 'controls.json').read_text())
LAY = DATA['layout']
AT = {c['control']: c for c in LAY['controls']}
WHITE = [f"key {k['key']}" for k in DATA['keys'] if k['colour'] == 'white']
BLACK = [f"key {k['key']}" for k in DATA['keys'] if k['colour'] == 'black']
TRACK = {'S1': '#ff3d7f', 'S2': '#ff6a3d', 'S3': '#ffa62b', 'S4': '#f2cf1d', 'D1': '#33c862', 'D2': '#1ec4aa', 'D3': '#3d9bff', 'D4': '#9b6bff'}
NAME = {'KNOB1': 'K1', 'KNOB2': 'K2', 'KNOB3': 'K3', 'KNOB4': 'K4', 'ALGORITHM': 'ALGORITHM', 'PRESETS': 'PRESET'}
STYLE = '''
.fm1{--body:#fff;--tray:#f3f1ec;--line:#1b2028;--thin:#8b93a0;--key:#fff;--cap:#fff;--ink:#14181f;--mute:#6d7685;--on:#ff9d1e;--onink:#1b1204;--role:#b4570a;font-family:"Barlow Semi Condensed","Avenir Next Condensed",sans-serif}
.fm1.dark{--body:#30343a;--tray:#22252a;--line:#0d0f12;--thin:#565c66;--key:#dcdde0;--cap:#2b2e33;--ink:#eceae4;--mute:#9aa3b1;--role:#ffb84d}
.fm1 .b{fill:var(--body);stroke:var(--line);stroke-width:3}.fm1 .t{fill:var(--tray);stroke:var(--thin);stroke-width:1.2}
.fm1 .c{fill:var(--cap);stroke:var(--line);stroke-width:2}.fm1 .k{fill:var(--key);stroke:var(--line);stroke-width:2}
.fm1 .on{fill:var(--on)}.fm1 .p{stroke:var(--line);stroke-width:4;stroke-linecap:round}.fm1.dark .p{stroke:#eceae4}.fm1 .on+.p,.fm1.dark .on+.p{stroke:var(--onink)}
.fm1 text{fill:var(--ink);text-anchor:middle}.fm1 .onx{fill:var(--onink)}.fm1 .kx{fill:#1b2028}.fm1 .n{font-weight:600;font-size:16px}.fm1 .bn{font-weight:700;font-size:15px}
.fm1 .r{font-weight:700;font-size:14px;fill:var(--role)}.fm1 .kn{font-weight:700;font-size:14px;fill:#1b2028}.fm1 .q{opacity:.36}
.fm1 .m circle{fill:#14181f}.fm1.dark .m circle{fill:#ffb84d}.fm1 .m text{fill:#fff;font-weight:700;font-size:16px}.fm1.dark .m text{fill:#1b1204}
.fm1 .lg{font-size:17px;text-anchor:start}.fm1 .lgn{font-weight:700;font-size:17px;text-anchor:start}.fm1 .pt{fill:none;stroke:var(--ink);stroke-width:2.4;stroke-linecap:round;stroke-linejoin:round}.fm1 .sc{fill:#0a0c10;stroke:var(--line);stroke-width:2}
'''
PORT = {'usb': '<path class="pt" d="M20 34V8M20 8l-5 6M20 8l5 6M20 27l-9-6v-5M20 23l9-6v-4M8 13h6v5H8zM26 9h6v5h-6z"/>',
        'midi': '<circle class="pt" cx="20" cy="20" r="14"/><circle class="pt" cx="20" cy="20" r="7"/><circle cx="20" cy="20" r="2.4" fill="var(--ink)"/>',
        'phones': '<path class="pt" d="M7 24v-4a13 13 0 0 1 26 0v4M7 23h5v10H7zM28 23h5v10h-5z"/>',
        'wifi': '<path class="pt" d="M6 16a20 20 0 0 1 28 0M11 22a13 13 0 0 1 18 0M16 28a6 6 0 0 1 8 0"/><circle cx="20" cy="32" r="2" fill="var(--ink)"/>',
        'bt': '<path class="pt" d="M12 13l16 14-8 7V6l8 7-16 14"/>'}


def esc(s):
    return html.escape(str(s), quote=True)


def fit(s, size, room):
    """a font size at which s fits"""
    w = width(s, size)
    return size if w <= room else max(8, size * room / w)


def names(l):
    out = set()
    for x in l or []:
        out |= set(WHITE) if x == 'whites' else set(BLACK) if x == 'blacks' else {WHITE[int(x[5:]) - 1]} if x.startswith('step ') else {x}
    return out


def screen_uri(name, missing=None):
    for f in (DOCS / 'screens' / f'{name}.png', DOCS.parent / 'terykons' / 'docs' / 'img' / f'screen-{name}.png'):
        if f.exists():
            return 'data:image/png;base64,' + base64.b64encode(f.read_bytes()).decode()
    if missing is not None:
        missing.append('screen ' + name)
    return None


def middle(c):
    return (c['x'], c['y']) if c['shape'] == 'circle' else (c['x'] + c['w'] / 2, c['y'] + c['h'] / 2)


def draw(v, lang, missing=None, small=False):
    """the panel itself: a list of SVG elements in the panel's own units"""
    o, lit = [], names(v.get('light'))
    dim = bool(lit)
    q = lambda n: '' if not dim or n in lit else ' q'                    # noqa: E731  (quiet: not what this is about)
    only = names(v.get('only'))
    b = LAY['body']
    if not only:
        o.append(f'<rect class="b" x="{b["x"]}" y="{b["y"]}" width="{b["w"]}" height="{b["h"]}" rx="{b["rx"]}"/>')
    for t in [] if only else LAY['trays']:
        o.append(f'<rect class="t" x="{t["x"]}" y="{t["y"]}" width="{t["w"]}" height="{t["h"]}" rx="{t["rx"]}"/>')
    z, p = LAY['screen']['bezel'], LAY['screen']['picture']
    o.append(f'<rect class="sc" x="{z["x"]}" y="{z["y"]}" width="{z["w"]}" height="{z["h"]}" rx="{z["rx"]}"/>')
    uri = screen_uri(v['screen'], missing) if v.get('screen') else None
    if uri:
        o.append(f'<image href="{uri}" x="{p["x"]}" y="{p["y"]}" width="{p["w"]}" height="{p["h"]}" style="image-rendering:pixelated"/>')
    words = dict(zip(WHITE, v.get('white') or [None] * 16)) | dict(zip(BLACK, v.get('black') or [None] * 11))
    for n, c in AT.items():
        if only and n not in only:
            continue
        on = n in lit
        if c['shape'] == 'circle':
            o.append(f'<g class="ctl{q(n)}"><circle class="c{" on" if on else ""}" cx="{c["x"]}" cy="{c["y"]}" r="{c["r"]}"/>'
                     f'<path class="p" d="M{c["x"]} {c["y"] - c["r"] + 5}v9"/><text class="n" x="{c["x"]}" y="{c["y"] - c["r"] - 9}">{esc(NAME.get(c["label"], c["label"]))}</text></g>')
            continue
        key = n.startswith('key ')
        x, y = middle(c)
        o.append(f'<g class="ctl{q(n)}"><rect class="{"k" if key else "c"}{" on" if on else ""}" x="{c["x"]}" y="{c["y"]}" width="{c["w"]}" height="{c["h"]}" rx="{c["rx"]}"/>')
        if key:
            w = words.get(n)
            if w is not None:
                w = word(w, lang)
                col = TRACK.get(w.split()[-1]) if v.get('colors', True) else None
                bottom = c['y'] + c['h'] - 20
                if col and not on:
                    o.append(f'<circle cx="{x}" cy="{bottom - 4.5}" r="15" fill="{col}"/>')
                for i, part in enumerate(reversed(w.split('\n'))):
                    o.append(f'<text class="kn" x="{x}" y="{bottom - i * 15:.1f}" style="font-size:{fit(part, 15, c["w"] - 5):.1f}px">{esc(part)}</text>')
        else:
            t = c['label']
            role = next((word(r, lang) for k, r in (v.get('roles') or {}).items() if n == k), None)
            y0 = y + (-3 if role else 5)
            o.append(f'<text class="bn{" onx" if on else ""}" x="{x}" y="{y0}" style="font-size:{fit(t, 15, c["w"] - 6):.1f}px">{esc(t)}</text>')
            if role:
                o.append(f'<text class="r{" onx" if on else ""}" x="{x}" y="{y + 15}" style="font-size:{fit(role, 13.5, c["w"] - 5):.1f}px">{esc(role)}</text>')
        o.append('</g>')
    for k, r in (v.get('roles') or {}).items():                         # words under knobs, or under several controls
        l = [AT[n.strip()] for n in k.split(',')]
        if len(l) == 1 and l[0]['shape'] != 'circle':
            continue
        x = sum(middle(c)[0] for c in l) / len(l)
        y = max(c['y'] + (c['r'] + 20 if c['shape'] == 'circle' else c['h'] + 24) for c in l)
        room = 96 if len(l) == 1 else abs(middle(l[-1])[0] - middle(l[0])[0]) + 110
        s = word(r, lang)
        o.append(f'<text class="r" x="{x}" y="{y}" style="font-size:{fit(s, 15, room):.1f}px">{esc(s)}</text>')
    for m in v.get('marks') or []:
        c = AT.get(m['at'])
        if m['at'] == 'screen':
            x, y = z['x'] + z['w'] - 6, z['y'] + 6
        elif m['at'] in ('whites', 'blacks'):
            g = AT[(WHITE if m['at'] == 'whites' else BLACK)[0]]
            x, y = g['x'] - 6, g['y'] + g['h'] / 2
        elif c['shape'] == 'circle':
            x, y = c['x'] + c['r'] * .8 + 6, c['y'] - c['r'] * .8 - 2
        else:
            x, y = c['x'] + c['w'] - 2, c['y'] + 2
        o.append(f'<g class="m"><circle cx="{x}" cy="{y}" r="13"/><text x="{x}" y="{y + 5.5}">{esc(m["n"])}</text></g>')
    return o


def svg(name, lang, missing=None, standalone=False, theme=None):
    v = json.loads((DOCS / 'panels' / f'{name}.json').read_text())
    o = draw(v, lang, missing)
    x, y, w, h = v.get('crop', [0, 0, 1000, 640])
    if v.get('ports'):                                                  # connections: a row under the drawing, no place claimed
        h0, n = y + h + 14, len(v['ports'])
        col = (w - 20) / n
        tall = 0
        for i, p in enumerate(v['ports']):
            px = x + 10 + i * col
            o.append(f'<g transform="translate({px:.0f} {h0:.0f})">{PORT[p["icon"]]}</g>')
            for j, l in enumerate(wrap(word(p['text'], lang), 16, col - 60)):
                o.append(f'<text class="{"lgn" if j == 0 and p.get("bold") else "lg"}" x="{px + 48:.0f}" y="{h0 + 17 + j * 20:.0f}">{esc(l)}</text>')
                tall = max(tall, 17 + j * 20 + 14)
        h = h0 + max(tall, 44) - y
    marks = [m for m in v.get('marks') or [] if m.get('text')]
    if marks:                                                           # the legend: two columns
        h0, half, cols = y + h + 30, (len(marks) + 1) // 2, [0, 0]
        for c in (0, 1):
            yy = h0
            for m in marks[half * c:half * (c + 1)]:
                px = x + 16 + c * w / 2
                o.append(f'<g class="m"><circle cx="{px}" cy="{yy - 6}" r="13"/><text x="{px}" y="{yy - .5}">{esc(m["n"])}</text></g>')
                for l in wrap(word(m['text'], lang), 17, w / 2 - 60):
                    o.append(f'<text class="lg" x="{px + 24}" y="{yy}">{esc(l)}</text>')
                    yy += 22
                yy += 9
            cols[c] = yy
        h = max(cols) - y - 6
    t = theme or v.get('theme', 'line')
    head = f'<title>{esc(word(v.get("title"), lang))}</title><desc>{esc(word(v.get("alt"), lang))}</desc>'
    style = f'<style>{STYLE}</style>' if standalone else ''
    ns = ' xmlns="http://www.w3.org/2000/svg"' if standalone else ''
    return f'<svg{ns} class="fm1 {t}" viewBox="{x} {y} {w} {h:.0f}" role="img" lang="{lang}">{head}{style}{"".join(o)}</svg>'


def press(what, lang, screen=None, theme='line', standalone=False):
    """'HOME+SEL, K1': pressed together joined by +, in turn by commas"""
    turns = [[a.strip() for a in s.split('+')] for s in what.replace('OCT+', 'OCT＋').split(',')]
    turns = [[a.replace('＋', '+') for a in s] for s in turns]
    v = dict(light=[a for s in turns for a in s], screen=screen)
    if len(turns) > 1:
        v['marks'] = [dict(at=(WHITE[int(a[5:]) - 1] if a.startswith('step ') else a), n=i + 1) for i, s in enumerate(turns) for a in s]
    o = draw(v, lang)
    ns = ' xmlns="http://www.w3.org/2000/svg"' if standalone else ''
    style = f'<style>{STYLE}</style>' if standalone else ''
    return f'<svg{ns} class="fm1 {theme} press" viewBox="0 0 1000 640" role="img"><title>{esc(what)}</title>{style}{"".join(o)}</svg>'


def variants():
    return sorted(f.stem for f in (DOCS / 'panels').glob('*.json') if not f.stem.startswith('_'))
