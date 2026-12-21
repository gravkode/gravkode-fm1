# SPDX-License-Identifier: MPL-2.0
"""docs/diagrams/NAME.json -> SVG, its words as text, in one look for all of them. A drawing is data:

{"title": {"en": "...", "uk": "...", "ru": "..."}, "size": [1000, 420],
 "groups": [{"x":20,"y":20,"w":300,"h":200,"label":{...},"kind":"seq"}],
 "nodes": [{"id":"glue","x":40,"y":60,"w":160,"h":70,"kind":"dyn","label":"GLUE","sub":{"en":"compressor",...},"shape":"round"}],
 "edges": [{"from":"glue.r","to":"eq.l","kind":"audio","label":{...},"via":[[250,95]],"dash":true,"both":true,"plain":true}],
 "texts": [{"x":40,"y":400,"text":{...},"size":15,"anchor":"start","color":"muted"}],
 "legend": true}

x, y, w, h in units of a 1000 wide page (170 mm in print). An edge leaves and enters at a side: .l .r .t .b, or a place on it
(.r25: a quarter down). Between them it turns at right angles, or goes by "via". Kinds (colour and legend): audio control mod midi seq fx dyn master net store.
Texts are a string (the same in all languages: the screen's words) or {en, uk, ru, es}. Shapes: round (default), pill, sum (a
circle), knob, cyl (storage), key, none."""
import html
import json
import pathlib

HERE = pathlib.Path(__file__).resolve().parent.parent / 'diagrams'
INK = {'audio': '#e07b12', 'control': '#5f6b7c', 'mod': '#8a55e0', 'midi': '#0f9f89', 'seq': '#2f7fe0', 'fx': '#0c93b8',
       'dyn': '#d63b2f', 'master': '#b3541e', 'net': '#4c9a2a', 'store': '#8b6b4a'}
NAME = {
    'audio': {'en': 'audio', 'uk': 'звук', 'ru': 'звук', 'es': 'audio'},
    'control': {'en': 'control', 'uk': 'керування', 'ru': 'управление', 'es': 'control'},
    'mod': {'en': 'modulation', 'uk': 'модуляція', 'ru': 'модуляция', 'es': 'modulación'},
    'midi': {'en': 'MIDI', 'uk': 'MIDI', 'ru': 'MIDI', 'es': 'MIDI'},
    'seq': {'en': 'sequencer', 'uk': 'секвенсор', 'ru': 'секвенсор', 'es': 'secuenciador'},
    'fx': {'en': 'effects', 'uk': 'ефекти', 'ru': 'эффекты', 'es': 'efectos'},
    'dyn': {'en': 'dynamics', 'uk': 'динаміка', 'ru': 'динамика', 'es': 'dinámica'},
    'master': {'en': 'master', 'uk': 'майстер', 'ru': 'мастер', 'es': 'máster'},
    'net': {'en': 'network', 'uk': 'мережа', 'ru': 'сеть', 'es': 'red'},
    'store': {'en': 'storage', 'uk': 'сховище', 'ru': 'хранение', 'es': 'memoria'}}
WIDE, SLIM = set('MWmw@ШЩЖЮФМшщжюфмЫы—'), set("iljtfrI.,:;'|()[]!іїІЇ- ")
warnings = []


def word(t, lang):
    if t is None:
        return ''
    if isinstance(t, str):
        return t
    return t.get(lang) or t.get('en') or next(iter(t.values()))


def width(s, size):
    return sum(.8 if c in WIDE else .3 if c in SLIM else .6 if c.isupper() or c.isdigit() else .52 for c in s) * size


def wrap(s, size, room):
    out = []
    for para in s.split('\n'):
        cur = ''
        for w in para.split(' '):
            t = (cur + ' ' + w).strip()
            if cur and width(t, size) > room:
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


def route(a, sa, b, sb, via):
    pts = [a]
    if via:
        pts += [tuple(p) for p in via] + [b]
    else:
        flat = {'l': 1, 'r': 1, 't': 0, 'b': 0}
        if flat[sa[0]] and flat[sb[0]]:
            if abs(a[1] - b[1]) > .5:
                m = (a[0] + b[0]) / 2
                pts += [(m, a[1]), (m, b[1])]
        elif not flat[sa[0]] and not flat[sb[0]]:
            if abs(a[0] - b[0]) > .5:
                m = (a[1] + b[1]) / 2
                pts += [(a[0], m), (b[0], m)]
        else:
            pts.append((b[0], a[1]) if flat[sa[0]] else (a[0], b[1]))
        pts.append(b)
    return pts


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


def say(x, y, lines, size, cls, anchor='middle', lead=1.18, extra=''):
    y0 = y - (len(lines) - 1) * size * lead / 2 + size * .35
    return ''.join(f'<text x="{x:.1f}" y="{y0 + k * size * lead:.1f}" font-size="{size}" text-anchor="{anchor}" class="{cls}"{extra}>'
                   f'{html.escape(t)}</text>' for k, t in enumerate(lines))


def svg(name, lang='en', spec=None):
    g = spec or json.loads((HERE / f'{name}.json').read_text())
    W, H = g['size']
    title, used, out, front = word(g['title'], lang), [], [], []
    nodes = {n['id']: n for n in g.get('nodes', [])}

    def seen(k):
        if k in INK and k not in used:
            used.append(k)
        return INK.get(k, '#5f6b7c')
    for b in g.get('groups', []):
        c = INK.get(b.get('kind'), '#7b8594')
        out.append(f'<rect class="dg-group" x="{b["x"]}" y="{b["y"]}" width="{b["w"]}" height="{b["h"]}" rx="14" stroke="{c}"/>')
        out.append(say(b['x'] + 14, b['y'] + 18, [word(b.get('label'), lang)], 14, 'dg-gt', 'start', extra=f' fill="{c}"'))
    for e in g.get('edges', []):
        c = seen(e.get('kind', 'control'))
        (na, _, sa), (nb, _, sb) = e['from'].partition('.'), e['to'].partition('.')
        for q in (na, nb):
            if q not in nodes:
                raise SystemExit(f'{name}: no node {q}')
        sa, sb = sa or 'r', sb or 'l'
        pts = route(side(nodes[na], sa), sa, side(nodes[nb], sb), sb, e.get('via'))
        k = e.get('kind', 'control')
        out.append(f'<path class="dg-edge" d="{path(pts)}" stroke="{c}"{" stroke-dasharray=" + chr(34) + "7 6" + chr(34) if e.get("dash") else ""}'
                   f'{"" if e.get("plain") else f" marker-end=" + chr(34) + f"url(#{name}-{k})" + chr(34)}'
                   f'{f" marker-start=" + chr(34) + f"url(#{name}-{k})" + chr(34) if e.get("both") else ""}/>')
        t = word(e.get('label'), lang)
        if t:
            if e.get('at'):
                mx, my = e['at']
            else:
                seg = max(zip(pts, pts[1:]), key=lambda s: abs(s[0][0] - s[1][0]) + abs(s[0][1] - s[1][1]))
                mx, my = (seg[0][0] + seg[1][0]) / 2, (seg[0][1] + seg[1][1]) / 2
                if abs(seg[0][1] - seg[1][1]) < 1:
                    my -= 11
            front.append(say(mx, my, wrap(t, 13.5, e.get('room', 170)), 13.5, 'dg-el', e.get('anchor', 'middle'), extra=f' fill="{c}"'))
    for n in nodes.values():
        x, y, w, h, c, shape = n['x'], n['y'], n['w'], n['h'], seen(n.get('kind', 'control')), n.get('shape', 'round')
        if shape == 'none':
            pass
        elif shape == 'sum':
            out.append(f'<ellipse class="dg-node" cx="{x + w / 2}" cy="{y + h / 2}" rx="{w / 2}" ry="{h / 2}" stroke="{c}"/>')
        elif shape == 'cyl':
            out.append(f'<path class="dg-node" stroke="{c}" d="M{x} {y + 9}v{h - 18}a{w / 2} 9 0 0 0 {w} 0v{-(h - 18)}"/>'
                       f'<ellipse class="dg-node" stroke="{c}" cx="{x + w / 2}" cy="{y + 9}" rx="{w / 2}" ry="9"/>')
        else:
            rx = {'pill': h / 2, 'key': 5}.get(shape, 9)
            fill = f' style="fill:{n["fill"]}"' if n.get('fill') else ''
            out.append(f'<rect class="dg-node{" dg-solid" if n.get("solid") else ""}" x="{x}" y="{y}" width="{w}" height="{h}" rx="{rx}" stroke="{c}"'
                       f'{fill or (f" style={chr(34)}fill:{c}{chr(34)}" if n.get("solid") else "")}/>')
        size, small = n.get('size', 17), n.get('small', 13)
        main, sub = wrap(word(n.get('label'), lang), size, w - 14), wrap(word(n.get('sub'), lang), small, w - 14) if n.get('sub') else []
        tall = len(main) * size * 1.12 + (len(sub) * small * 1.2 + 3 if sub else 0)
        if shape != 'none' and (tall > h - 4 or max(width(t, size) for t in main) > w - 4 or sub and max(width(t, small) for t in sub) > w - 2):
            warnings.append(f'{name} ({lang}): "{word(n.get("label"), lang)}" / "{word(n.get("sub"), lang)}" does not fit {w}x{h}')
        top = y + h / 2 - tall / 2 + (4 if shape == 'cyl' else 0)
        solid = ' dg-on' if n.get('solid') else ''
        out.append(say(x + w / 2, top + len(main) * size * 1.12 / 2, main, size, 'dg-nt' + solid, lead=1.12))
        if sub:
            out.append(say(x + w / 2, top + len(main) * size * 1.12 + 3 + len(sub) * small * 1.2 / 2, sub, small, 'dg-ns' + solid, lead=1.2))
    for t in g.get('texts', []):
        out.append(say(t['x'], t['y'], wrap(word(t['text'], lang), t.get('size', 14), t.get('room', 10000)), t.get('size', 14),
                       'dg-' + ('nt' if t.get('bold') else 'ns'), t.get('anchor', 'start')))
    out += front
    if g.get('legend', True) and len(used) > 1:
        x = 14.
        H += 34
        for k in used:
            t = NAME[k].get(lang, NAME[k]['en'])
            out.append(f'<path d="M{x:.0f} {H - 14}h22" stroke="{INK[k]}" stroke-width="3.5" stroke-linecap="round"/>'
                       + say(x + 30, H - 14, [t], 13, 'dg-ns', 'start'))
            x += 48 + width(t, 13)
    marks = ''.join(f'<marker id="{name}-{k}" viewBox="0 0 10 10" refX="8.5" refY="5" markerWidth="7" markerHeight="7" orient="auto-start-reverse">'
                    f'<path d="M0 .8 9.5 5 0 9.2z" fill="{INK[k]}"/></marker>' for k in used)
    return (f'<svg class="dg" xmlns="http://www.w3.org/2000/svg" viewBox="0 0 {W} {H}" role="img" aria-label="{html.escape(title, quote=True)}">'
            f'<title>{html.escape(title)}</title><defs>{marks}</defs>{"".join(out)}</svg>')


STYLE = """.dg{display:block;width:100%;height:auto;font-family:'Barlow Semi Condensed',sans-serif}
.dg-node{fill:var(--dg-paper,#fff);stroke-width:2.2}.dg-group{fill:none;stroke-width:1.4;stroke-dasharray:3 5}
.dg-edge{fill:none;stroke-width:2.6;stroke-linejoin:round;stroke-linecap:round}
.dg-nt{font-weight:700;fill:var(--dg-ink,#12161d)}.dg-ns{font-weight:600;fill:var(--dg-mute,#5d6675)}.dg-gt{font-weight:700;letter-spacing:.06em}
.dg-el{font-weight:600;paint-order:stroke;stroke:var(--dg-paper,#fff);stroke-width:5px;stroke-linejoin:round}.dg-on{fill:#fff}"""
