# SPDX-License-Identifier: MPL-2.0
"""docs/diagrams/NAME.json -> SVG, its words as text, in one look for all of them. A drawing is data:

{"title": {"en": "...", "uk": "...", "ru": "..."}, "size": [1000, 420],
 "groups": [{"x":20,"y":20,"w":300,"h":200,"label":{...},"kind":"seq"}],
 "items": [{"type":"plot", ...}],
 "nodes": [{"id":"glue","x":40,"y":60,"w":160,"h":70,"kind":"dyn","label":"GLUE","sub":{"en":"compressor",...},"shape":"round","badge":2}],
 "edges": [{"from":"glue.r","to":"eq.l","kind":"audio","label":{...},"via":[[250,95]],"mid":250,"dash":true,"both":true,"plain":true}],
 "texts": [{"x":40,"y":400,"text":{...},"size":16,"anchor":"start","bold":true,"room":300,"kind":"dyn","in":"glue"}],
 "legend": true}

A group's label begins 14 from its left ("dx": where a line comes in there).
x, y, w, h in units of a 1000 wide page (168 mm in print: a letter of 16 is 7.6 pt, the smallest allowed). An edge leaves and enters at a side:
.l .r .t .b, or a place on it (.r25: a quarter down). Between them it turns at right angles, half way or at "mid", or goes by "via". Its label sits on
the longest piece or "at" [x, y]. Kinds (colour, line, legend): audio control mod midi seq fx dyn master net store; each has a line of its own too, so
that a grey print can be read. Texts are a string (the same in all languages: the screen's words) or {en, uk, ru, es, fr, de}. A label too long for its box is
set smaller, down to 16; what still does not fit, and lines over words or boxes, are said in warnings.

Shapes of a node: round (default), pill, sum (a circle), ask (a decision), knob, cyl (storage), key (a button of the FM-1), none; and pictures with
the label under them: fm1 computer phone router speaker phones midikeys. "solid": filled with its colour; "quiet": no tint, a thin line; "track": S1 .. D4, in the track's colour.

Items, drawn under the edges ("front": over the nodes), each with x, y and:
 plot    w h xr yr [logx] xt yt [[value, words], ..] xname yname  curves [{pts [[x, y], ..] kind dash fill w}]  marks [{x|y, label, kind}]
 cells   w h n on "X..x-o" (loud, none, softer, longer, a ghost; / cut by a mute) [track|kind] [label] [words [..]] [beat 4] [gap]   a row of steps
 axis    w ticks [[0..1, words], ..] [h] [below]          box  w h [kind|track] [label] [sub] [fill tint|solid|none|hatch] [size] [rx]
 line    pts [arrow end|both] [kind] [dash] [w]           brace  w [label] [up]            slider  w at 0..1 [kind] [ends [a, b]]
 table   cols [w..] rows [[words|{t, kind, bold}]..] [rh] [head] [left n]                  dial  r at 0..1 [kind] [label] [value]
 wave    w h of "sine|saw|square|noise|flat" [n] [kind] [amp]
 fm      w h algorithm n, mod [[from, to]..], out [..], fb [from, to]   (docs/data/fm_algorithms.json, terykons/vendor/plaits/dsp/fm/algorithms.cc)
 card    w label knobs [k1, k2, k3, k4] [kind]   a page of the FM-1
 dots    n of r gap [kind]                                keys  [on [1..16]] w h   the white keys"""
import html
import json
import math
import pathlib

HERE = pathlib.Path(__file__).resolve().parent.parent / 'diagrams'
#       line, the same darker (words, filled boxes), weight, dashes
LOOK = {'audio': ('#e07b12', '#a85500', 3.4, ''), 'control': ('#6b7789', '#465061', 1.8, ''), 'mod': ('#8a55e0', '#6d3cc4', 2.4, '9 6'),
        'midi': ('#0f9f89', '#0a7567', 3.4, '.1 7'), 'seq': ('#2f7fe0', '#1f60b4', 2.4, ''), 'fx': ('#0c93b8', '#086a86', 3, '22 7'),
        'dyn': ('#d63b2f', '#b02a20', 2.4, '14 5 2 5'), 'master': ('#b3541e', '#8a3d12', 4.6, ''), 'net': ('#4c9a2a', '#37711d', 2.4, '4 6'),
        'store': ('#8b6b4a', '#6b5136', 1.8, '')}
INK = {k: v[0] for k, v in LOOK.items()}
TRACK = {'S1': '#ff3d7f', 'S2': '#ff6a3d', 'S3': '#ffa62b', 'S4': '#e8c51a', 'D1': '#33c862', 'D2': '#1ec4aa', 'D3': '#3d9bff', 'D4': '#9b6bff'}
NAME = {
    'audio': {'en': 'audio', 'uk': 'звук', 'ru': 'звук', 'es': 'audio', 'fr': 'audio', 'de': 'Audio'},
    'control': {'en': 'control', 'uk': 'керування', 'ru': 'управление', 'es': 'control', 'fr': 'commande', 'de': 'Steuerung'},
    'mod': {'en': 'modulation', 'uk': 'модуляція', 'ru': 'модуляция', 'es': 'modulación', 'fr': 'modulation', 'de': 'Modulation'},
    'midi': {'en': 'MIDI', 'uk': 'MIDI', 'ru': 'MIDI', 'es': 'MIDI', 'fr': 'MIDI', 'de': 'MIDI'},
    'seq': {'en': 'sequencer', 'uk': 'секвенсор', 'ru': 'секвенсор', 'es': 'secuenciador', 'fr': 'séquenceur', 'de': 'Sequenzer'},
    'fx': {'en': 'effects', 'uk': 'ефекти', 'ru': 'эффекты', 'es': 'efectos', 'fr': 'effets', 'de': 'Effekte'},
    'dyn': {'en': 'dynamics', 'uk': 'динаміка', 'ru': 'динамика', 'es': 'dinámica', 'fr': 'dynamique', 'de': 'Dynamik'},
    'master': {'en': 'master', 'uk': 'майстер', 'ru': 'мастер', 'es': 'máster', 'fr': 'master', 'de': 'Master'},
    'net': {'en': 'network', 'uk': 'мережа', 'ru': 'сеть', 'es': 'red', 'fr': 'réseau', 'de': 'Netz'},
    'store': {'en': 'storage', 'uk': 'сховище', 'ru': 'хранение', 'es': 'memoria', 'fr': 'mémoire', 'de': 'Speicher'}}
# Barlow Semi Condensed 600 and 700 (Fira Sans Condensed for the Cyrillic): each letter's width in hundredths of its size, measured in Chrome
CHARS = (''' !"#$%&'()*+,-./0123456789:;<=>?@ABCDEFGHIJKLMNOPQRSTUVWXYZ[\\]^_`abcdefghijklmnopqrstuvwxyz{|}~·–—…×÷±°−’«»АБВГДЕЖЗИЙКЛМНОПРСТУФХЦЧШЩЪЫЬЭЮЯ'''
         'абвгдежзийклмнопрстуфхцчшщъыьэюяЁёІіЇїЄєҐґáéíóúñü¿¡ÁÉÍÓÚÑ'
         'äößÄÖÜàâçèêëîïôùûœÀÂÇÈÊËÎÏÔÙÛŒ„“\u00a0')
W600 = '''20 30 32 64 50 80 64 15 30 30 38 46 23 36 24 42 51 31 49 48 52 48 48 44 48 48 30 27 46 46 46 46 79 55 54 53 54 51 49 54 56 24 51 55 49 63 59 54
 53 52 54 51 52 56 54 77 54 53 48 37 42 37 44 46 21 48 50 48 50 48 33 49 49 24 23 48 22 75 49 49 50 50 34 45 33 49 46 68 47 45 41 33 18 33 50 22 42 63
 76 41 46 46 37 46 17 49 49 54 54 56 46 57 48 80 49 60 60 56 59 72 60 63 60 54 52 48 52 76 52 62 56 82 84 64 77 54 49 84 55 50 52 51 39 51 50 67 45 54
 54 49 52 61 53 53 53 54 43 42 47 76 46 54 50 71 72 56 69 47 44 73 50 48 50 27 26 27 26 52 44 46 39 48 48 20 49 49 49 49 46 30 55 51 24 54 56 59
 48 49 51 55 54 56 48 48 48 48 48 48 21 21 49 49 49 77 55 55 53 51 51 51 24 24 54 56 56 81 33 32 20'''
W700 = '''20 31 35 65 51 80 65 17 33 33 38 46 24 37 25 44 51 32 50 49 54 49 49 45 49 48 32 27 46 46 46 48 79 58 54 54 55 51 49 54 55 25 52 56 50 63 59 55
 53 53 54 52 53 55 56 78 55 55 48 38 44 38 45 47 23 49 50 49 50 49 34 50 50 24 24 49 23 76 50 50 51 51 35 46 34 50 48 70 49 46 42 36 19 36 51 23 43 63
 78 42 46 46 37 46 20 48 48 54 54 56 46 58 47 82 49 60 60 57 59 72 60 63 60 54 52 49 52 77 53 62 56 82 85 65 78 54 49 85 56 50 52 51 39 51 51 68 45 54
 54 50 52 61 53 53 53 54 44 43 48 76 47 54 50 71 72 56 70 47 44 74 50 47 51 27 26 27 26 52 44 46 39 49 49 21 50 50 50 50 48 31 58 51 25 55 55 59
 49 50 52 58 55 55 49 49 49 49 49 49 21 21 50 50 50 78 58 58 54 51 51 51 25 25 55 55 55 81 37 36 20'''
ADV = {600: dict(zip(CHARS, map(int, W600.split()))), 700: dict(zip(CHARS, map(int, W700.split())))}
SMALL = 16                                        # units: 7.6 pt at 168 mm
warnings = []


def word(t, lang):
    if t is None:
        return ''
    if isinstance(t, (str, int, float)):
        return str(t)
    return t.get(lang) or t.get('en') or next(iter(t.values()))


def width(s, size, weight=700, spacing=0.):
    a = ADV[weight]
    return sum(a.get(c, 60) / 100 + spacing for c in s) * size


def wrap(s, size, room, weight=700):
    out = []
    for para in s.split('\n'):
        cur = ''
        for w in para.split(' '):
            t = (cur + ' ' + w).strip()
            if cur and width(t, size, weight) > room:
                out.append(cur)
                cur = w
            else:
                cur = t
        out.append(cur)
    return out


def side(n, s):
    x, y, w, h = n['x'], n['y'], n['w'], n['h']
    k = float(s[1:]) / 100 if len(s) > 1 else .5
    return {'l': (x, y + h * k), 'r': (x + w, y + h * k), 't': (x + w * k, y), 'b': (x + w * k, y + h)}[s[0]]


def route(a, sa, b, sb, via, mid=None):
    flat = {'l': 1, 'r': 1, 't': 0, 'b': 0}
    pts = [a]
    if via:
        pts += [tuple(p) for p in via]
    elif flat[sa[0]] and flat[sb[0]]:
        if abs(a[1] - b[1]) > .5:
            m = (a[0] + b[0]) / 2 if mid is None else mid
            pts += [(m, a[1]), (m, b[1])]
    elif not flat[sa[0]] and not flat[sb[0]]:
        if abs(a[0] - b[0]) > .5:
            m = (a[1] + b[1]) / 2 if mid is None else mid
            pts += [(a[0], m), (b[0], m)]
    else:
        pts.append((b[0], a[1]) if flat[sa[0]] else (a[0], b[1]))
    return pts + [b]


def path(pts, r=9):
    d = f'M{pts[0][0]:.1f} {pts[0][1]:.1f}'
    for p, q, s in zip(pts, pts[1:], pts[2:]):
        def step(a, b):
            n = ((b[0] - a[0]) ** 2 + (b[1] - a[1]) ** 2) ** .5 or 1
            k = min(r, n / 2) / n
            return a[0] + (b[0] - a[0]) * k, a[1] + (b[1] - a[1]) * k
        i, o = step(q, p), step(q, s)
        d += f'L{i[0]:.1f} {i[1]:.1f}Q{q[0]:.1f} {q[1]:.1f} {o[0]:.1f} {o[1]:.1f}'
    return d + f'L{pts[-1][0]:.1f} {pts[-1][1]:.1f}'


def pull(p, q, by):
    """p moved towards q (room for an arrow's head)"""
    n = ((p[0] - q[0]) ** 2 + (p[1] - q[1]) ** 2) ** .5 or 1
    k = min(by, n * .8) / n
    return p[0] + (q[0] - p[0]) * k, p[1] + (q[1] - p[1]) * k


HEAD = 10.5                                       # an arrow's head past the end of its line


class Sheet:
    def __init__(self, name, lang, g):
        self.name, self.lang, self.g, self.used, self.byline = name, lang, g, set(), set()
        self.words, self.lines, self.boxes = [], [], []      # what the checks look at

    def w(self, t):
        return word(t, self.lang)

    def warn(self, t):
        warnings.append(f'{self.name} ({self.lang}): {t}')

    def ink(self, k, deep=False, line=False):
        if k in LOOK:
            self.used.add(k)
            if line:
                self.byline.add(k)
            return LOOK[k][deep]
        return TRACK.get(k) or (k if k and k[0] == '#' else ('#465061' if deep else '#7b8594'))

    def say(self, x, y, lines, size, cls, anchor='middle', lead=1.18, fill=None, own=None, halo=False, spacing=0.):
        lines = [lines] if isinstance(lines, str) else lines
        y0 = y - (len(lines) - 1) * size * lead / 2 + size * .35
        weight = 700 if 'dg-nt' in cls or 'dg-gt' in cls or 'dg-on' in cls and 'dg-ns' not in cls else 600
        wide = max(width(t, size, weight, spacing) for t in lines)
        left = x - (wide / 2 if anchor == 'middle' else wide if anchor == 'end' else 0)
        if any(lines):
            self.words.append((left, y0 - size * .72, left + wide, y0 + (len(lines) - 1) * size * lead + size * .1, ' '.join(lines), own))
            if size < SMALL * self.g['size'][0] / 1000 - .01:
                self.warn(f'"{" ".join(lines)}" is set in {size}')
        paint = f' style="fill:{fill}"' if fill else ''
        return ''.join(f'<text x="{x:.1f}" y="{y0 + k * size * lead:.1f}" font-size="{size}" text-anchor="{anchor}" class="{cls}{" dg-halo" if halo else ""}"{paint}>'
                       f'{html.escape(t)}</text>' for k, t in enumerate(lines))

    def stroke(self, k, w=None, dash=None, line=True):
        """the attributes of a line of kind k"""
        c = self.ink(k, line=line)
        wide, dots = (LOOK[k][2], LOOK[k][3]) if k in LOOK else (2.2, '')
        dots = dash if isinstance(dash, str) else '7 6' if dash else dots
        return f'stroke="{c}" stroke-width="{w or wide}"' + (f' stroke-dasharray="{dots}"' if dots else '')

    def draw(self, pts, k, start=False, end=True, dash=None, w=None, r=9, cls='dg-edge'):
        """a line with its arrows; its points as they are kept for the checks"""
        p = [tuple(q) for q in pts]
        self.lines.append((p, k))
        if end:
            p[-1] = pull(p[-1], p[-2], HEAD)
        if start:
            p[0] = pull(p[0], p[1], HEAD)
        m = f'{self.name}-{k if k in LOOK else "ink"}'
        self.ink(k, line=True)
        return (f'<path class="{cls}" d="{path(p, r)}" {self.stroke(k, w, dash)}' + (f' marker-end="url(#{m})"' if end else '')
                + (f' marker-start="url(#{m})"' if start else '') + '/>')

    # ---- the parts of a drawing
    def group(self, b):
        c = LOOK[b['kind']][1] if b.get('kind') in LOOK else '#5f6b7c'
        s = f'<rect class="dg-group" x="{b["x"]}" y="{b["y"]}" width="{b["w"]}" height="{b["h"]}" rx="14" fill="{c}" stroke="{c}"/>'
        t = self.w(b.get('label'))
        if t:
            size = b.get('size', 16)
            if width(t, size, 700, .04) > b['w'] - 24:
                self.warn(f'group "{t}" is wider than its {b["w"]}')
            s += self.say(b['x'] + b.get('dx', 14), b['y'] + 19, [t], size, 'dg-gt', 'start', fill=c, spacing=.04)
        return s

    def node(self, n):
        x, y, w, h, shape, k = n['x'], n['y'], n['w'], n['h'], n.get('shape', 'round'), n.get('kind', 'control')
        c, deep = (TRACK[n['track']], TRACK[n['track']]) if n.get('track') else (self.ink(k), self.ink(k, True))
        solid, s = n.get('solid'), ''
        self.boxes.append((x, y, x + w, y + h, n['id']))
        if shape in PICTURES:
            s = f'<g transform="translate({x} {y})" fill="none" stroke="#12161d" stroke-width="2" stroke-linejoin="round" stroke-linecap="round">{PICTURES[shape](w, h)}</g>'
            if n.get('label'):
                lines, sub = self.w(n['label']).split('\n'), self.w(n.get('sub'))
                up = n.get('above')
                size, small = n.get('size', 18), n.get('small', 16)
                sub = sub.split('\n') if sub else []
                tall = len(lines) * size * 1.12 + len(sub) * small * 1.2
                top = y - 6 - tall if up else y + h + 6
                s += self.say(x + w / 2, top + len(lines) * size * .56, lines, size, 'dg-nt', lead=1.12, own=n['id'])
                if sub:
                    s += self.say(x + w / 2, top + len(lines) * size * 1.12 + len(sub) * small * .6, sub, small, 'dg-ns', lead=1.2, own=n['id'])
            return s
        line = f'stroke="{c}" stroke-width="{1.4 if n.get("quiet") else 2.2}"' + (' stroke-dasharray="6 5"' if n.get('dash') else '')
        fill = 'fill="none"' if n.get('quiet') or shape in ('sum', 'key') and not solid else f'fill="{deep if solid else c}"' + ('' if solid else ' fill-opacity=".5"' if n.get('track') else ' fill-opacity=".1"')

        def shell(f):                             # (on paper, then its tint)
            return f('class="dg-paper"') + f(f'{fill} {line}')
        if shape == 'none':
            pass
        elif shape == 'sum':
            s = shell(lambda a: f'<ellipse cx="{x + w / 2}" cy="{y + h / 2}" rx="{w / 2}" ry="{h / 2}" {a}/>')
        elif shape == 'ask':
            q = min(18, h / 2)
            s = shell(lambda a: f'<path d="M{x + q} {y}H{x + w - q}L{x + w} {y + h / 2}L{x + w - q} {y + h}H{x + q}L{x} {y + h / 2}Z" stroke-linejoin="round" {a}/>')
        elif shape == 'cyl':
            s = shell(lambda a: f'<path d="M{x} {y + 9}v{h - 18}a{w / 2} 9 0 0 0 {w} 0v{-(h - 18)}a{w / 2} 9 0 0 0 {-w} 0" {a}/>')
            s += f'<path d="M{x} {y + 9}a{w / 2} 9 0 0 0 {w} 0" fill="none" {line}/>'
        else:
            rx = {'pill': h / 2, 'key': 7}.get(shape, 9)
            s = shell(lambda a: f'<rect x="{x}" y="{y}" width="{w}" height="{h}" rx="{rx}" {a}/>')
            if shape == 'key':
                s += f'<path d="M{x + 6} {y + h - 4}H{x + w - 6}" {line} stroke-linecap="round"/>'
        main, sub, small = self.w(n.get('label')), self.w(n.get('sub')), n.get('small', 16)
        room, high = w - (24 if shape == 'ask' else 12), h - (20 if shape == 'cyl' else 2)
        for size in range(n.get('size', 19), min(n.get('size', 19), 16) - 1, -1):
            top = wrap(main, size, room) if main else []
            low = wrap(sub, small, room, 600) if sub else []
            tall = len(top) * size * 1.12 + (len(low) * small * 1.18 + 2 if low else 0)
            fits = tall <= high and all(width(t, size) <= room + 4 for t in top) and all(width(t, small, 600) <= room + 4 for t in low)
            if fits or shape == 'none':
                break
        else:
            self.warn(f'"{main}" / "{sub}" does not fit {w}x{h}')
        at = y + h / 2 - tall / 2 + (8 if shape == 'cyl' else -1 if shape == 'key' else 0)
        on = ' dg-on' if solid else ''
        if top:
            s += self.say(x + w / 2, at + len(top) * size * .56, top, size, 'dg-nt' + on, lead=1.12, own=n['id'])
        if low:
            s += self.say(x + w / 2, at + len(top) * size * 1.12 + 2 + len(low) * small * .59, low, small, 'dg-ns' + on, lead=1.18, own=n['id'])
        if n.get('badge') is not None:
            s += (f'<circle cx="{x + 3}" cy="{y + 3}" r="12.5" fill="{deep}" stroke="var(--dg-paper,#fff)" stroke-width="2"/>'
                  + self.say(x + 3, y + 3, str(n['badge']), 16, 'dg-nt dg-on', own=n['id']))
        return s

    def edge(self, e, nodes):
        k = e.get('kind', 'control')
        (na, _, sa), (nb, _, sb) = e['from'].partition('.'), e['to'].partition('.')
        for q in (na, nb):
            if q not in nodes:
                raise SystemExit(f'{self.name}: no node {q}')
        sa, sb = sa or 'r', sb or 'l'
        pts = route(side(nodes[na], sa), sa, side(nodes[nb], sb), sb, e.get('via'), e.get('mid'))
        s = self.draw(pts, k, bool(e.get('both')), not e.get('plain'), e.get('dash'))
        self.lines[-1] = (pts, k, na, nb)
        t, over = self.w(e.get('label')), ''
        if t:
            size = e.get('size', 16)
            lines = wrap(t, size, e.get('room', 170), 600)
            if e.get('at'):
                mx, my = e['at']
            else:
                a, b = max(zip(pts, pts[1:]), key=lambda s: abs(s[0][0] - s[1][0]) + abs(s[0][1] - s[1][1]))
                mx, my = (a[0] + b[0]) / 2, (a[1] + b[1]) / 2
                if abs(a[1] - b[1]) < 1:
                    my -= 6 + len(lines) * size * .59
            over = self.say(mx, my, lines, size, 'dg-el', e.get('anchor', 'middle'), fill=self.ink(k, True), own=(len(self.lines) - 1), halo=True)
        return s, over

    def text(self, t):
        size = t.get('size', 16)
        return self.say(t['x'], t['y'], wrap(self.w(t['text']), size, t.get('room', 10000), 700 if t.get('bold') else 600), size,
                        'dg-nt' if t.get('bold') else 'dg-ns', t.get('anchor', 'start'), fill=self.ink(t['kind'], True) if t.get('kind') else None,
                        own=t.get('in'), halo=bool(t.get('halo')))

    # ---- items
    def item(self, e):
        return getattr(self, 'i_' + e['type'])(e)

    def i_plot(self, e):
        x, y, w, h = e['x'], e['y'], e['w'], e['h']
        (xa, xb), (ya, yb) = e['xr'], e['yr']
        lx = math.log if e.get('logx') else float

        def px(v):
            return x + (lx(v) - lx(xa)) / (lx(xb) - lx(xa)) * w

        def py(v):
            return y + h - (min(max(v, min(ya, yb)), max(ya, yb)) - ya) / (yb - ya) * h
        s = f'<rect class="dg-paper" x="{x}" y="{y}" width="{w}" height="{h}"/>'
        for v, *t in e.get('xt', []):
            s += f'<path class="dg-grid" d="M{px(v):.1f} {y}V{y + h}"/>'
            if t and t[0]:
                s += self.say(px(v), y + h + 14, self.w(t[0]), 16, 'dg-ns')
        for v, *t in e.get('yt', []):
            s += f'<path class="dg-grid" d="M{x} {py(v):.1f}H{x + w}"/>'
            if t and t[0]:
                s += self.say(x - 8, py(v), self.w(t[0]), 16, 'dg-ns', 'end')
        for c in e.get('curves', []):
            k = c.get('kind', 'audio')
            q = [(px(a), py(b)) for a, b in c['pts']]
            d = 'M' + 'L'.join(f'{a:.1f} {b:.1f}' for a, b in q)
            if c.get('fill'):
                base = py(max(min(0, max(ya, yb)), min(ya, yb)) if c['fill'] is True else c['fill'])
                s += f'<path d="{d}L{q[-1][0]:.1f} {base:.1f}L{q[0][0]:.1f} {base:.1f}Z" fill="{self.ink(k)}" fill-opacity=".16"/>'
            if c.get('w') != 0:
                s += f'<path class="dg-edge" d="{d}" {self.stroke(k, c.get("w", 3), c.get("dash", ""), line=False)}/>'
        for m in e.get('marks', []):
            k = m.get('kind', 'control')
            if 'x' in m:
                s += f'<path class="dg-edge" d="M{px(m["x"]):.1f} {y}V{y + h}" {self.stroke(k, 1.6, m.get("dash", "4 4"), line=False)}/>'
            else:
                s += f'<path class="dg-edge" d="M{x} {py(m["y"]):.1f}H{x + w}" {self.stroke(k, 1.6, m.get("dash", "4 4"), line=False)}/>'
        s += f'<path class="dg-axis" d="M{x} {y}V{y + h}H{x + w}"/>'
        if e.get('xname'):
            s += self.say(x + w, y + h + (34 if any(len(t) > 1 and t[1] for t in e.get('xt', [])) else 14), self.w(e['xname']), 16, 'dg-ns', 'end')
        if e.get('yname'):
            s += self.say(x, y - 13, self.w(e['yname']), 16, 'dg-ns', 'start')
        return s

    def i_cells(self, e):
        x, y, w, h, on, gap = e['x'], e['y'], e['w'], e['h'], e['on'], e.get('gap', 4)
        n, beat = e.get('n', len(on)), e.get('beat', 4)
        step, k = (w + gap) / n, e.get('track') or e.get('kind', 'seq')
        c, s = self.ink(k), ''
        words = e.get('words') or []
        for i in range(n):
            v, a = on[i] if i < len(on) else '.', x + i * step
            back = '#dbe1e9' if beat and i % beat == 0 else '#eceff4'
            s += f'<rect x="{a:.1f}" y="{y}" width="{step - gap:.1f}" height="{h}" rx="3" fill="{back}"/>'
            if v == '-':
                s += f'<rect x="{a - gap - 2:.1f}" y="{y + h * .3:.1f}" width="{step + 2:.1f}" height="{h * .4:.1f}" fill="{c}"/>'
            elif v == '/':
                s += f'<rect x="{a + 1:.1f}" y="{y + 1}" width="{step - gap - 2:.1f}" height="{h - 2}" rx="3" fill="none" stroke="{c}" stroke-width="2" stroke-dasharray="3 3"/>'
            elif v != '.':
                o = {'x': .6, 'o': .3}.get(v, 1)
                s += f'<rect x="{a:.1f}" y="{y}" width="{step - gap:.1f}" height="{h}" rx="3" fill="{c}" fill-opacity="{o}"/>'
            t = self.w(words[i]) if i < len(words) else ''
            if t:
                s += self.say(a + (step - gap) / 2, y + h / 2, t, e.get('size', 16), 'dg-nt' + (' dg-on' if k in LOOK and v == 'X' else ''))
        if e.get('label'):
            s += self.say(x - 12, y + h / 2, self.w(e['label']), 17, 'dg-nt', 'end')
        return s

    def i_axis(self, e):
        x, y, w, h = e['x'], e['y'], e['w'], e.get('h', 8)
        s = f'<path class="dg-axis" d="M{x} {y}H{x + w}"/>'
        for p, *t in e['ticks']:
            a = x + p * w
            s += f'<path class="dg-{"axis" if h <= 12 else "grid"}" d="M{a:.1f} {y}V{y + h if e.get("below") else y - h}"/>'
            if t and t[0]:
                s += self.say(a, y + (h + 13 if e.get('below') else 14), self.w(t[0]), 16, 'dg-ns')
        return s

    def i_box(self, e):
        x, y, w, h, k, f = e['x'], e['y'], e['w'], e['h'], e.get('track') or e.get('kind', 'control'), e.get('fill', 'tint')
        c, deep, rx = self.ink(k), self.ink(k, True), e.get('rx', 5)
        self.used.discard(k) if e.get('mute') else None
        s = f'<rect class="dg-paper" x="{x}" y="{y}" width="{w}" height="{h}" rx="{rx}"/>' if f != 'none' else ''
        if f == 'hatch':
            s += (f'<rect x="{x}" y="{y}" width="{w}" height="{h}" rx="{rx}" fill="url(#{self.name}-hatch)" stroke="#aab2bf" stroke-width="1.4"/>')
        else:
            op = {'tint': ' fill-opacity=".14"', 'solid': '', 'none': ' fill-opacity="0"', 'mid': ' fill-opacity=".5"'}[f]
            s += (f'<rect x="{x}" y="{y}" width="{w}" height="{h}" rx="{rx}" fill="{deep if f == "solid" and k in LOOK else c}"{op} stroke="{c}" stroke-width="{e.get("line", 1.8)}"'
                  + (' stroke-dasharray="5 4"' if e.get('dash') else '') + '/>')
        t, sub, size, small = self.w(e.get('label')), self.w(e.get('sub')), e.get('size', 17), e.get('small', 16)
        if t or sub:
            left, room = e.get('anchor') == 'start', w - 10
            while size > 16 and any(width(q, size) > room for q in wrap(t, size, room)):
                size -= 1
            a, b = wrap(t, size, room) if t else [], wrap(sub, small, room, 600) if sub else []
            tall = len(a) * size * 1.12 + len(b) * small * 1.18
            if tall > h or any(width(q, size) > w - 2 for q in a) or any(width(q, small, 600) > w - 2 for q in b):
                self.warn(f'"{t}" / "{sub}" does not fit its {w}x{h}')
            cx, an, at = (x + 9, 'start', y + h / 2 - tall / 2) if left else (x + w / 2, 'middle', y + h / 2 - tall / 2)
            on = ' dg-on' if f == 'solid' and k in LOOK else ''
            if a:
                s += self.say(cx, at + len(a) * size * .56, a, size, 'dg-nt' + on, an, 1.12)
            if b:
                s += self.say(cx, at + len(a) * size * 1.12 + len(b) * small * .59, b, small, 'dg-ns' + on, an)
        return s

    def i_line(self, e):
        a = e.get('arrow')
        s = self.draw(e['pts'], e.get('kind', 'control'), a == 'both', a in ('end', 'both'), e.get('dash'), e.get('w'), e.get('r', 9))
        self.lines.pop()
        return s

    def i_brace(self, e):
        x, y, w, up = e['x'], e['y'], e['w'], -1 if e.get('up') else 1
        s = f'<path class="dg-axis" d="M{x} {y}v{7 * up}h{w}v{-7 * up}"/>'
        if e.get('label'):
            t = wrap(self.w(e['label']), 16, e.get('room', max(w, 60)), 600)
            s += self.say(x + w / 2, y + up * (12 + len(t) * 9.5), t, 16, 'dg-ns', fill=self.ink(e['kind'], True) if e.get('kind') else None)
        return s

    def i_slider(self, e):
        x, y, w, k = e['x'], e['y'], e['w'], e.get('kind', 'control')
        c, at = self.ink(k), x + e['at'] * w
        s = f'<path d="M{x} {y}H{x + w}" stroke="#c4cbd6" stroke-width="7" stroke-linecap="round"/>'
        s += f'<path d="M{x + e.get("zero", 0) * w} {y}H{at}" stroke="{c}" stroke-width="7" stroke-linecap="round"/><circle class="dg-paper" cx="{at}" cy="{y}" r="11"/>'
        s += f'<circle cx="{at}" cy="{y}" r="11" fill="{c}" fill-opacity=".25" stroke="{c}" stroke-width="3"/>'
        for t, a, an in zip(e.get('ends', []), (x - 20, x + w + 20), ('end', 'start')):
            s += self.say(a, y, self.w(t), 18, 'dg-nt', an)
        return s

    def i_dial(self, e):
        x, y, r, k = e['x'], e['y'], e['r'], e.get('kind', 'control')
        c = self.ink(k)

        def at(v, q):
            a = math.radians(135 + 270 * v)
            return x + q * math.cos(a), y + q * math.sin(a)

        def arc(a, b, q):
            (x0, y0), (x1, y1) = at(a, q), at(b, q)
            return f'M{x0:.1f} {y0:.1f}A{q} {q} 0 {int((b - a) * 270 > 180)} 1 {x1:.1f} {y1:.1f}'
        z, v = e.get('zero', 0), e['at']
        s = f'<path d="{arc(0, 1, r)}" fill="none" stroke="#c4cbd6" stroke-width="5" stroke-linecap="round"/>'
        if abs(v - z) > .01:
            s += f'<path d="{arc(min(v, z), max(v, z), r)}" fill="none" stroke="{c}" stroke-width="5" stroke-linecap="round"/>'
        (x0, y0), (x1, y1) = at(v, r * .25), at(v, r * .68)
        s += f'<circle class="dg-paper" cx="{x}" cy="{y}" r="{r - 7}" stroke="#12161d" stroke-width="2"/><path d="M{x0:.1f} {y0:.1f}L{x1:.1f} {y1:.1f}" stroke="#12161d" stroke-width="3" stroke-linecap="round"/>'
        if e.get('label'):
            s += self.say(x, y + r + 14, self.w(e['label']), 17, 'dg-nt')
        if e.get('value'):
            s += self.say(x, y + r + (33 if e.get('label') else 14), self.w(e['value']), 16, 'dg-ns')
        return s

    def i_table(self, e):
        x, y, rh, s = e['x'], e['y'], e.get('rh', 28), ''
        cols, wide = e['cols'], sum(e['cols'])
        for r, row in enumerate(e['rows']):
            hd, a = e.get('head') and r == 0, x
            top = y + r * rh
            if r % 2 == 0 and not hd:
                s += f'<rect x="{x}" y="{top}" width="{wide}" height="{rh}" fill="#eef1f5"/>'
            for i, (cell, cw) in enumerate(zip(row, cols)):
                q = cell if isinstance(cell, dict) and 't' in cell else {'t': cell}
                t = self.w(q['t'])
                if t:
                    left = i < e.get('left', 1)
                    bold = hd or q.get('bold')
                    if width(t, 16, 700 if bold else 600) > cw - 6:
                        self.warn(f'table: "{t}" is wider than its {cw}')
                    s += self.say(a + (9 if left else cw / 2), top + rh / 2, t, 16, 'dg-nt' if bold else 'dg-ns', 'start' if left else 'middle',
                                  fill=self.ink(q['kind'], True) if q.get('kind') else None)
                elif q.get('dot'):
                    s += f'<circle cx="{a + cw / 2}" cy="{top + rh / 2}" r="6.5" fill="{self.ink(q["dot"])}"/>'
                a += cw
            if hd:
                s += f'<path class="dg-axis" d="M{x} {top + rh}h{wide}"/>'
        return s + f'<path class="dg-grid" d="M{x} {y + rh * len(e["rows"])}h{wide}"/>'

    def i_wave(self, e):
        x, y, w, h, n, of, a = e['x'], e['y'], e['w'], e['h'], e.get('n', 2), e['of'], e.get('amp', 1) * .5
        f = {'sine': lambda p: math.sin(2 * math.pi * p), 'saw': lambda p: 1 - 2 * (p % 1), 'square': lambda p: 1 if p % 1 < .5 else -1,
             'triangle': lambda p: 1 - 4 * abs((p + .25) % 1 - .5), 'flat': lambda p: 0, 'noise': lambda p: math.sin(91.7 * p * p + 37 * p) * math.cos(57 * p)}[of]
        if e.get('fm'):
            ratio, index = e['fm']

            def f(p):
                return math.sin(2 * math.pi * p + index * math.sin(2 * math.pi * p * ratio))
        m = 160
        q = [(x + w * i / m, y + h / 2 - f(n * i / m) * h * a) for i in range(m + 1)]
        return ((f'<rect class="dg-paper" x="{x}" y="{y}" width="{w}" height="{h}" rx="6" stroke="#c4cbd6"/>' if e.get('frame') else '')
                + f'<path class="dg-edge" d="M' + 'L'.join(f'{a:.1f} {b:.1f}' for a, b in q) + f'" {self.stroke(e.get("kind", "audio"), e.get("line", 2.4), "", line=False)}/>')

    def i_card(self, e):
        """a page of the FM-1: its name, its four knobs from K1 down"""
        x, y, w, k = e['x'], e['y'], e['w'], e.get('kind', 'control')
        rows, c = e['knobs'], self.ink(k, True)
        h = 26 + 18.5 * len(rows) + 4
        s = (f'<rect class="dg-paper" x="{x}" y="{y}" width="{w}" height="{h}" rx="7" stroke="{c}" stroke-width="1.6"/>'
             f'<path d="M{x} {y + 24}V{y + 7}a7 7 0 0 1 7 -7H{x + w - 7}a7 7 0 0 1 7 7V{y + 24}z" fill="{c}"/>')
        t = self.w(e['label'])
        if width(t, 16) > w - 12:
            self.warn(f'card "{t}" is wider than its {w}')
        s += self.say(x + 8, y + 12, t, 16, 'dg-nt dg-on', 'start')
        for i, q in enumerate(rows):
            t, cy = self.w(q) if q else '–', y + 26 + 18.5 * (i + .5)
            if width(t, 16, 600) > w - 28:
                self.warn(f'card: "{t}" is wider than its {w}')
            s += self.say(x + 8, cy, str(i + 1), 16, 'dg-ns', 'start', fill='#9aa3b0') + self.say(x + 24, cy, t, 16, 'dg-ns', 'start', fill='#12161d' if q else '#9aa3b0')
        return s

    def i_dots(self, e):
        r, gap, c = e.get('r', 7), e.get('gap', 7), self.ink(e.get('track') or e.get('kind', 'control'))
        return ''.join(f'<circle cx="{e["x"] + r + i * (2 * r + gap)}" cy="{e["y"] + r}" r="{r}" fill="{c}" fill-opacity="{1 if i < e["n"] else .12}" stroke="{c}" stroke-width="1.6"/>'
                       for i in range(e.get('of', e['n'])))

    def i_keys(self, e):
        x, y, w, h, on = e['x'], e['y'], e['w'], e['h'], e.get('on', {})
        step, s = w / 16, ''
        for i in range(16):
            v = on.get(str(i + 1))
            k = v if isinstance(v, str) else 'seq'
            fill = f'fill="{self.ink(k, True)}"' if v else 'class="dg-paper"'
            s += f'<rect x="{x + i * step + 2:.1f}" y="{y}" width="{step - 4:.1f}" height="{h}" rx="{min(12, (step - 4) / 2.4):.1f}" {fill} stroke="#12161d" stroke-width="1.6"/>'
            s += self.say(x + (i + .5) * step, y + h - 15, str(i + 1), 16, 'dg-nt' + (' dg-on' if v else ''))
        return s

    def i_fm(self, e):
        """an algorithm of the six operators: who is heard stands on the bar (filled), who bends another one's phase above it, the loop is the feedback"""
        x, y, w, h, mod, out = e['x'], e['y'], e['w'], e['h'], e['mod'], e['out']
        ups = {o: sorted(a for a, b in mod if b == o) for o in range(1, 7)}
        to = {o: sorted(b for a, b in mod if a == o) for o in range(1, 7)}
        shared, col, row, nxt = [o for o in to if len(to[o]) > 1], {}, {}, 0.

        def tree(o):
            nonlocal nxt
            own = [u for u in ups[o] if u not in shared]
            if own:
                for u in own:
                    tree(u)
                col[o] = sum(col[u] for u in own) / len(own)
            else:
                col[o] = nxt
                nxt += 1

        def height(o):
            return 1 + max(height(t) for t in to[o]) if to[o] else 0
        for o in sorted(out):
            tree(o)
        for o in shared:
            col[o] = sum(col[t] for t in to[o]) / len(to[o])
            for u in ups[o]:
                col[u] = col[o]
        for o in range(1, 7):
            row[o] = height(o)
        f0, f1 = e['fb']                          # (out of f0, back into f1)
        span = range(min(row[f0], row[f1]), max(row[f0], row[f1]) + 1)

        def free(way):                            # is there room for the loop beside them?
            return not any(row[o] in span and 0 < (col[o] - col[f0]) * way < 1.4 for o in range(1, 7))
        way = 1 if free(1) or not free(-1) else -1
        b, dy = e.get('op', 22), e.get('dy', 34)
        dx = 27 if free(way) else 36
        x0, y0 = x + w / 2 - (nxt - 1) * dx / 2, y + h - b - 8

        def at(o):
            return x0 + col[o] * dx, y0 - row[o] * dy
        s, c, deep = '', self.ink('mod'), self.ink('audio', True)
        for a, t in mod:
            (ax, ay), (bx, by) = at(a), at(t)
            s += f'<path d="M{ax:.1f} {ay + b}' + (f'V{by}' if abs(ax - bx) < .5 else f'V{by - 4}H{bx:.1f}V{by}') + f'" fill="none" stroke="{c}" stroke-width="2.2"/>'
        ends = [at(o)[0] for o in out]
        s += ''.join(f'<path d="M{a:.1f} {y0 + b}v7" stroke="{deep}" stroke-width="2.6"/>' for a in ends)
        s += f'<path d="M{min(ends) - 9:.1f} {y0 + b + 8}H{max(ends) + 9:.1f}" stroke="{deep}" stroke-width="3" stroke-linecap="round"/>'
        (ax, ay), (bx, by) = at(f0), at(f1)
        r = ax + (b / 2 + 6) * way
        s += f'<path d="M{ax:.1f} {ay + b}v3.6H{r:.1f}V{by - 4:.1f}H{bx:.1f}v4" fill="none" stroke="{self.ink("dyn")}" stroke-width="2" stroke-linejoin="round"/>'
        for o in range(1, 7):
            a, q = at(o)
            car = o in out
            s += (f'<rect class="dg-paper" x="{a - b / 2:.1f}" y="{q}" width="{b}" height="{b}" rx="4"/>'
                  f'<rect x="{a - b / 2:.1f}" y="{q}" width="{b}" height="{b}" rx="4" ' + (f'fill="{deep}" stroke="{deep}"' if car else f'fill="{c}" fill-opacity=".12" stroke="{c}"') + ' stroke-width="1.8"/>'
                  + self.say(a, q + b / 2, str(o), 16, 'dg-nt' + (' dg-on' if car else ''), own='*'))      # (own='*': a drawing in a box is meant to be there)
        if e.get('n'):
            s += self.say(x + 2, y + 9, str(e['n']), 20, 'dg-nt', 'start')
        return s

    # ---- what a reader would stumble over
    def check(self, H):
        W = self.g['size'][0]

        def hit(a, b, by=1.):
            return min(a[2], b[2]) - max(a[0], b[0]) > by and min(a[3], b[3]) - max(a[1], b[1]) > by
        for i, a in enumerate(self.words):
            if a[0] < -1 or a[2] > W + 1 or a[1] < -1 or a[3] > H + 1:
                self.warn(f'"{a[4]}" leaves the page')
            for b in self.words[i + 1:]:
                if hit(a, b):
                    self.warn(f'"{a[4]}" over "{b[4]}"')
            for q in self.boxes:
                if a[5] != q[4] and hit(a, q[:4], 2) and not (a[5] == '*' and a[0] >= q[0] and a[1] >= q[1] and a[2] <= q[2] and a[3] <= q[3]):
                    self.warn(f'"{a[4]}" over the box {q[4]}')
        for i, a in enumerate(self.boxes):
            for b in self.boxes[i + 1:]:
                if hit(a[:4], b[:4]):
                    self.warn(f'box {a[4]} over {b[4]}')
        for i, (pts, k, *ends) in enumerate(self.lines):
            for p, q in zip(pts, pts[1:]):
                seg = (min(p[0], q[0]) - 1, min(p[1], q[1]) - 1, max(p[0], q[0]) + 1, max(p[1], q[1]) + 1)
                if abs(p[0] - q[0]) > 1 and abs(p[1] - q[1]) > 1:
                    self.warn(f'line {ends} goes askew at {p}')
                elif .5 < abs(p[0] - q[0]) + abs(p[1] - q[1]) < 8:
                    self.warn(f'line {ends} has a kink at {p}')
                for a in self.words:
                    if a[5] != i and hit(seg, a[:4], .5):
                        self.warn(f'line {ends} over "{a[4]}"')
                for b in self.boxes:
                    if hit(seg, (b[0] + 3, b[1] + 3, b[2] - 3, b[3] - 3), .5):
                        self.warn(f'line {ends} through the box {b[4]}')

    def legend(self, W, H):
        want = self.g.get('legend', True)
        if not want or want is True and len(self.used) < 2:
            return '', 0
        rows, x, y = '', 10., H + 22
        for k in [k for k in LOOK if (k in want if isinstance(want, list) else k in self.used)]:
            t = word(NAME[k], self.lang)
            wide = 46 + width(t, 16, 600) + 22
            if x + wide > W + 16:
                x, y = 10., y + 24
            if k in self.byline:
                rows += f'<path class="dg-edge" d="M{x:.0f} {y}h34" {self.stroke(k)}/>'
            else:
                rows += f'<rect x="{x + 6:.0f}" y="{y - 7}" width="24" height="14" rx="4" fill="{INK[k]}" fill-opacity=".14" stroke="{INK[k]}" stroke-width="2"/>'
            rows += self.say(x + 43, y, t, 16, 'dg-ns', 'start')
            x += wide
        return rows, y + 14 - H


def fm1(w, h):
    """the FM-1's top, by the project's own drawing of it (docs/data/controls.json, layout)"""
    k, j = w / 1000, h / 640
    q = f'<g transform="scale({k:.4f} {j:.4f})" stroke-width="{2 / k:.1f}"><rect class="dg-paper" x="6" y="6" width="988" height="628" rx="46"/>'
    q += '<rect x="300" y="44" width="236" height="236" rx="22" fill="#12161d"/><path d="M340 200l60-60 50 38 46-56" stroke="#ff9d3d" stroke-width="14"/>'
    q += ''.join(f'<circle cx="{a}" cy="{b}" r="{r}"/>' for a, b, r in [(105, 100, 25), (215, 100, 25), (105, 200, 25), (215, 200, 25)] + [(610 + 104 * i, 98, 23) for i in range(4)])
    q += ''.join(f'<rect x="{582 + 63 * i}" y="{b}" width="50" height="44" rx="9" fill="#12161d" stroke="none"/>' for i in range(6) for b in (176, 238))
    q += ''.join(f'<rect x="{a}" y="268" width="82" height="38" rx="9" fill="#12161d" stroke="none"/>' for a in (72, 170))
    q += ''.join(f'<rect x="{54 + 56.5 * i:.1f}" y="456" width="42" height="140" rx="20" fill="#c9d0da" stroke="none"/>' for i in range(16))
    return q + ''.join(f'<rect x="{82.5 + 56.5 * i:.1f}" y="354" width="42" height="88" rx="20" fill="#12161d" stroke="none"/>' for i in (0, 1, 2, 4, 5, 7, 8, 9, 11, 12, 14)) + '</g>'


def computer(w, h):
    return (f'<rect class="dg-paper" x="{w * .12:.1f}" y="1" width="{w * .76:.1f}" height="{h * .78:.1f}" rx="6"/><rect x="{w * .17:.1f}" y="{h * .08:.1f}" width="{w * .66:.1f}" height="{h * .62:.1f}" rx="2" fill="#e7ebf1" stroke="none"/>'
            f'<path class="dg-paper" d="M{w * .02:.1f} {h * .86:.1f}h{w * .96:.1f}v{h * .04:.1f}q0 {h * .1 - 1:.1f} -10 {h * .1 - 1:.1f}H{w * .02 + 10:.1f}q-10 0 -10 -{h * .1 - 1:.1f}z"/>')


def phone(w, h):
    return f'<rect class="dg-paper" x="1" y="1" width="{w - 2}" height="{h - 2}" rx="9"/><rect x="6" y="11" width="{w - 12}" height="{h - 24}" rx="2" fill="#e7ebf1" stroke="none"/><path d="M{w / 2 - 6} {h - 7}h12"/>'


def router(w, h):
    t = h * .56
    return (f'<rect class="dg-paper" x="1" y="{t:.1f}" width="{w - 2}" height="{h - t - 1:.1f}" rx="7"/><path d="M{w * .2:.1f} {t:.1f}V6M{w * .8:.1f} {t:.1f}V6"/>'
            + ''.join(f'<circle cx="{w * .24 + 12 * i:.1f}" cy="{(h + t) / 2:.1f}" r="2.4" fill="#12161d" stroke="none"/>' for i in range(4))
            + ''.join(f'<path d="M{w / 2 - r * .8:.1f} {t - 8 - r * .5:.1f}a{r} {r} 0 0 1 {r * 1.6:.1f} 0" stroke="#4c9a2a"/>' for r in (7, 15, 23) if r * 1.6 < w * .56))


def speaker(w, h):
    return f'<path class="dg-paper" d="M2 {h * .34:.1f}h{w * .26:.1f}l{w * .28:.1f} -{h * .3:.1f}v{h * .92:.1f}l-{w * .28:.1f} -{h * .3:.1f}H2z"/><path d="M{w * .7:.1f} {h * .32:.1f}q{w * .12:.1f} {h * .18:.1f} 0 {h * .36:.1f}M{w * .82:.1f} {h * .18:.1f}q{w * .24:.1f} {h * .32:.1f} 0 {h * .64:.1f}"/>'


def phones(w, h):
    return f'<path d="M{w * .12:.1f} {h * .62:.1f}V{h * .5:.1f}a{w * .38:.1f} {h * .44:.1f} 0 0 1 {w * .76:.1f} 0V{h * .62:.1f}"/><rect class="dg-paper" x="{w * .04:.1f}" y="{h * .56:.1f}" width="{w * .2:.1f}" height="{h * .4:.1f}" rx="5"/><rect class="dg-paper" x="{w * .76:.1f}" y="{h * .56:.1f}" width="{w * .2:.1f}" height="{h * .4:.1f}" rx="5"/>'


def midikeys(w, h):
    n = 10
    q = f'<rect class="dg-paper" x="1" y="1" width="{w - 2}" height="{h - 2}" rx="7"/><circle cx="{w * .1:.1f}" cy="{h * .2:.1f}" r="3.4"/><circle cx="{w * .2:.1f}" cy="{h * .2:.1f}" r="3.4"/><path d="M{w * .3:.1f} {h * .2:.1f}h{w * .3:.1f}"/>'
    a, b, t = 7, w - 7, h * .38
    q += f'<path d="M{a} {t:.1f}H{b}M{a} {t:.1f}V{h - 6}H{b}V{t:.1f}"/>' + ''.join(f'<path d="M{a + (b - a) * i / n:.1f} {t:.1f}V{h - 6}" stroke-width="1.4"/>' for i in range(1, n))
    return q + ''.join(f'<rect x="{a + (b - a) * i / n - 3.4:.1f}" y="{t:.1f}" width="6.8" height="{h * .3:.1f}" fill="#12161d" stroke="none"/>' for i in (1, 2, 4, 5, 6, 8, 9))


PICTURES = {'midikeys': midikeys, 'fm1': fm1, 'computer': computer, 'phone': phone, 'router': router, 'speaker': speaker, 'phones': phones}


def svg(name, lang='en', spec=None):
    g = spec or json.loads((HERE / f'{name}.json').read_text())
    if isinstance(g, list):                       # index.json: the list of the drawings, no drawing
        return '<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 1 1"/>'
    s, (W, H) = Sheet(name, lang, g), g['size']
    title, nodes = word(g['title'], lang), {n['id']: n for n in g.get('nodes', [])}
    items = g.get('items', [])
    out = [s.group(b) for b in g.get('groups', [])] + [s.item(e) for e in items if not e.get('front')]
    edges = [s.edge(e, nodes) for e in g.get('edges', [])]
    out += [e for e, _ in edges] + [s.node(n) for n in nodes.values()] + [s.item(e) for e in items if e.get('front')]
    out += [s.text(t) for t in g.get('texts', [])] + [t for _, t in edges]
    s.check(H)
    rows, more = s.legend(W, H)
    H = math.ceil(H + more)
    marks = ''.join(f'<marker id="{name}-{k}" viewBox="0 0 10 10" refX="1" refY="5" markerWidth="12.4" markerHeight="12.4" markerUnits="userSpaceOnUse" orient="auto-start-reverse">'
                    f'<path d="M0 .6 9.6 5 0 9.4z" fill="{INK.get(k, "#7b8594")}"/></marker>' for k in [*sorted(s.byline), 'ink'])
    marks += (f'<pattern id="{name}-hatch" width="8" height="8" patternUnits="userSpaceOnUse" patternTransform="rotate(45)"><rect width="8" height="8" fill="#f1f3f6"/>'
              '<path d="M0 0V8" stroke="#c4cbd6" stroke-width="3"/></pattern>')
    return (f'<svg class="dg" xmlns="http://www.w3.org/2000/svg" viewBox="0 0 {W} {H}" role="img" aria-label="{html.escape(title, quote=True)}">'
            f'<title>{html.escape(title)}</title><defs>{marks}</defs>{"".join(out)}{rows}</svg>')


STYLE = """.dg{display:block;width:100%;height:auto;font-family:'Barlow Semi Condensed','Fira Sans Condensed','Roboto Condensed','Arial Narrow',sans-serif}
.dg-paper{fill:var(--dg-paper,#fff)}.dg-group{fill-opacity:.055;stroke-width:1.2;stroke-opacity:.4}
.dg-edge{fill:none;stroke-linejoin:round;stroke-linecap:round}.dg-grid{fill:none;stroke:#d5dae2;stroke-width:1.2}.dg-axis{fill:none;stroke:#5d6675;stroke-width:1.8;stroke-linecap:square}
.dg-nt{font-weight:700;fill:var(--dg-ink,#12161d)}.dg-ns{font-weight:600;fill:var(--dg-mute,#4f5867)}.dg-gt{font-weight:700;letter-spacing:.04em}
.dg-el{font-weight:600}.dg-halo{paint-order:stroke;stroke:var(--dg-paper,#fff);stroke-width:5px;stroke-linejoin:round}.dg .dg-on{fill:#fff}"""
