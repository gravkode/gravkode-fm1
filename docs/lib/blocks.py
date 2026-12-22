# SPDX-License-Identifier: MPL-2.0
"""What {{name args}}, ```name and ![](kind:name) of the documentation's Markdown (md.py) become."""
import html
import json
import pathlib
import struct

from . import diagram, panel, qr

DOCS = pathlib.Path(__file__).resolve().parent.parent
ROOT = DOCS.parent
SITE = 'https://gravkode.github.io/gravkode-fm1/'
COLOR = {'S1': '#ff3d7f', 'S2': '#ff6a3d', 'S3': '#ffa62b', 'S4': '#f2cf1d', 'D1': '#33c862', 'D2': '#1ec4aa', 'D3': '#3d9bff', 'D4': '#9b6bff'}
WORDS = json.loads((DOCS / 'content' / 'words.json').read_text())


def data(name):
    f = DOCS / 'data' / f'{name}.json'
    return json.loads(f.read_text()) if f.exists() else None


def png_size(f):
    return struct.unpack('>II', f.read_bytes()[16:24])


class Blocks(dict):
    def __init__(self, lang, base=''):
        super().__init__()
        self.lang, self.base, self.missing, self.used = lang, base, [], set()
        for k in ('screen', 'diagram', 'art', 'img', 'word', 'qr', 'params', 'shortcuts', 'grid', 'icon', 'engine', 'panel', 'press'):
            self[k] = getattr(self, 'b_' + k)

    def __missing__(self, k):
        self.missing.append('block ' + k)
        return lambda *a: f'<mark>?{html.escape(k)}?</mark>'

    def w(self, k):
        t = WORDS.get(k, {})
        return t.get(self.lang) or t.get('en') or ''

    def b_word(self, args, *_):
        return self.w(args)

    def src(self, f):
        self.used.add(f)
        return (self.base + str(f.relative_to(ROOT))) if self.base else f.as_uri()

    def b_screen(self, name, text='', mode=''):
        for f in (DOCS / 'screens' / f'{name}.png', ROOT / 'terykons' / 'docs' / 'img' / f'screen-{name}.png'):
            if f.exists():
                break
        else:
            self.missing.append('screen ' + name)
            return f'<figure class="screen {mode}"><div class="gap">{html.escape(name)}</div></figure>'
        cap = f'<figcaption>{html.escape(text)}</figcaption>' if text else ''
        return f'<figure class="screen {mode}"><img src="{self.src(f)}" alt="{html.escape(text or name, quote=True)}" width="240" height="240">{cap}</figure>'

    def b_diagram(self, name, text='', mode=''):
        if not (DOCS / 'diagrams' / f'{name}.json').exists():
            self.missing.append('diagram ' + name)
            return f'<figure class="wide"><div class="gap">{html.escape(name)}</div></figure>'
        cap = f'<figcaption>{html.escape(text)}</figcaption>' if text else ''
        return f'<figure class="wide drawing {mode}">{diagram.svg(name, self.lang)}{cap}</figure>'

    def b_panel(self, name, text='', mode=''):
        """the FM-1 as docs/panels/NAME.json has it"""
        if name not in panel.variants():
            self.missing.append('panel ' + name)
            return f'<figure class="wide"><div class="gap">{html.escape(name)}</div></figure>'
        cap = f'<figcaption>{html.escape(text)}</figcaption>' if text else ''
        return f'<figure class="wide drawing {mode}">{panel.svg(name, self.lang, self.missing)}{cap}</figure>'

    def b_press(self, what, text='', mode=''):
        """the little FM-1 beside a step: ![Hold HOME, tap SEL](press:HOME+SEL)"""
        cap = f'<figcaption>{html.escape(text)}</figcaption>' if text else ''
        return f'<figure class="press {mode}">{panel.press(what, self.lang)}{cap}</figure>'

    def picture(self, d, name, text, mode):
        for e in ('.jpg', '.png', '.webp', '.svg'):
            f = d / (name + e)
            if f.exists():
                cap = f'<figcaption>{html.escape(text)}</figcaption>' if text else ''
                return f'<figure class="wide {mode}"><img src="{self.src(f)}" alt="{html.escape(text, quote=True)}">{cap}</figure>'
        self.missing.append(f'picture {name}')
        return f'<figure class="wide"><div class="gap">{html.escape(name)}</div></figure>'

    def b_art(self, name, text='', mode=''):
        return self.picture(DOCS / 'art' / 'pick', name, text, mode or 'art')

    def b_img(self, name, text='', mode=''):
        return self.picture(DOCS / 'img', name, text, mode)

    def b_icon(self, name, *_):
        return f'<span class="ic">{html.escape(name)}</span>'

    def b_qr(self, args, *_):
        to, _, text = args.partition(' ')
        url = to if to.startswith('http') else SITE + to
        return f'<figure class="qrbox">{qr.svg(url)}<figcaption>{html.escape(text)}<br><a href="{html.escape(url)}">{html.escape(url.replace("https://", ""))}</a></figcaption></figure>'

    def b_grid(self, args, body):
        """a step grid: a line a track, "D1 X...X...X...X...": X loud, x softer, o a ghost, . none, - longer; or notes with
        spaces, "S2 C2 . . E2 - ."; "# text" a line under it"""
        rows, notes = [], []
        for r in body.split('\n'):
            r = r.strip()
            if not r:
                continue
            if r.startswith('#'):
                notes.append(r[1:].strip())
                continue
            name, _, cells = r.partition(' ')
            cells = cells.split() if ' ' in cells.strip() else list(cells.strip())
            c = COLOR.get(name, '#7b8594')
            td = ''
            for i, v in enumerate(cells):
                cls = {'X': 'hi', 'x': 'mid', 'o': 'lo', '.': '', '-': 'tie'}.get(v, 'hi note')
                td += f'<td class="{cls}{" beat" if i % 4 == 0 else ""}">{html.escape(v) if cls == "hi note" else ""}</td>'
            rows.append(f'<tr style="--c:{c}"><th>{html.escape(name)}</th>{td}</tr>')
        n = max((r.count('<td') for r in rows), default=16)
        head = '<tr class="num"><th></th>' + ''.join(f'<td>{i + 1 if i % 4 == 0 else ""}</td>' for i in range(n)) + '</tr>'
        foot = ''.join(f'<figcaption>{html.escape(t)}</figcaption>' for t in notes)
        return f'<figure class="grid n{n}"><table>{head}{"".join(rows)}</table>{foot}</figure>'

    def b_params(self, page, *_):
        d = data('params')
        rows = [p for p in (d or {}).get('params', []) if p.get('page') == page]
        if not rows:
            self.missing.append('params ' + page)
            return f'<mark>?params {html.escape(page)}?</mark>'
        tr = ''.join(f'<tr><td><kbd class="knob">{html.escape(str(p.get("knob", "")))}</kbd></td><td><span class="scr">{html.escape(p["name"])}</span></td>'
                     f'<td>{html.escape(str(p.get("shown", "")))}</td><td>{html.escape(str(p.get("default_shown", p.get("default", ""))))}</td></tr>' for p in rows)
        return (f'<table class="params"><thead><tr><th></th><th>{self.w("parameter")}</th><th>{self.w("range")}</th><th>{self.w("default")}</th></tr></thead>'
                f'<tbody>{tr}</tbody></table>')

    def b_shortcuts(self, theme, *_):
        d = data('controls')
        rows = [s for s in (d or {}).get('shortcuts', []) if s.get('theme') == theme]
        if not rows:
            self.missing.append('shortcuts ' + theme)
        return ''.join(f'<p>{html.escape(str(s))}</p>' for s in rows)

    def b_engine(self, name, *_):
        self.missing.append('engine ' + name)
        return ''
