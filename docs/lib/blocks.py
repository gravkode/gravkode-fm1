# SPDX-License-Identifier: MPL-2.0
"""What {{name args}}, ```name and ![](kind:name) of the documentation's Markdown (md.py) become."""
import html
import json
import pathlib
import re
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


def words(book):
    f = DOCS / 'content' / 'words' / f'{book}.json'
    if f not in _BOOKS:
        _BOOKS[f] = json.loads(f.read_text()) if f.exists() else {}
    return _BOOKS[f]


_BOOKS = {}


def keys(k):
    """a button, a knob, a track as the text shows it (as md.py's [[...]])"""
    c = 'knob' if k[:1] == 'K' and k[1:].isdigit() else f'trk {k.lower()}' if k[:1] in 'SD' and k[1:].isdigit() else ''
    return f'<kbd{f" class={chr(34)}{c}{chr(34)}" if c else ""}>{html.escape(k)}</kbd>'


def shown(p):
    """a knob's range as short as it can be"""
    t = str(p.get('shown', '')).replace(' .. ', '–')
    return html.escape(t)


def png_size(f):
    return struct.unpack('>II', f.read_bytes()[16:24])


class Blocks(dict):
    def __init__(self, lang, base=''):
        super().__init__()
        self.lang, self.base, self.missing, self.used = lang, base, [], set()
        for k in ('screen', 'diagram', 'art', 'img', 'word', 'qr', 'params', 'shortcuts', 'grid', 'icon', 'engine', 'presets', 'cc', 'panel', 'press'):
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
        at = url = to if to.startswith('http') else SITE + to.lstrip('/')
        if at.startswith(SITE):                   # (the code opens the page in the book's language; what is printed to be typed stays short)
            url = f'{at}?lang={self.lang}' if at != SITE else at if self.lang == 'uk' else f'{at}{self.lang}/'
        return f'<figure class="qrbox">{qr.svg(url)}<figcaption>{html.escape(text)}<br><a href="{html.escape(url)}">{html.escape(at.replace("https://", ""))}</a></figcaption></figure>'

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

    # ---- what the firmware's own data says (docs/data), with the words of docs/content/words ----
    def say(self, book, key, what=''):
        """the words of docs/content/words/BOOK.json for key in this language; missing: noted, the English (or nothing) shown"""
        t = words(book).get(key)
        t = t.get(self.lang) if isinstance(t, dict) else t
        if t is None:
            self.missing.append(f'words {book}: {key[:60]}')
            return what
        return t

    def text(self, t):
        """a short line in the documentation's own marks (md.py's Doc gives itself: line)"""
        return self.line(t) if self.line else html.escape(t)

    line = None

    def b_params(self, args, *_):
        """{{params HALL}} a page's knobs; {{params OSC ANALOG}} an engine's page; {{params CLICK drum}} the drums' where both
        kinds of tracks have a page of the name"""
        d = data('params')['params']
        page, tracks, engine = args, None, None
        for e in sorted({n for p in d for n in p.get('engines', [])}, key=len, reverse=True):
            if args.endswith(' ' + e):
                page, engine = args[:-len(e) - 1], e
                break
        else:
            for t in ('synth', 'drum'):
                if args.endswith(' ' + t):
                    page, tracks = args[:-len(t) - 1], t
        rows = [p for p in d if p['page'] == page and (engine in p['engines'] if engine and 'engines' in p else not p.get('engines') or not engine and tracks)
                and (not tracks or p['tracks'] in (tracks, 'both', None))]
        if not rows:
            self.missing.append('params ' + args)
            return f'<mark>?params {html.escape(args)}?</mark>'
        return self.table(rows)

    def table(self, rows, pages=False):
        """rows of params.json; pages: with each page's name over its knobs"""
        tr, page = '', None
        for p in rows:
            if pages and p['page'] != page:
                page = p['page']
                tr += f'<tr class="page"><th colspan="6"><span class="scr">{html.escape(page)}</span></th></tr>'
            at = p.get('default_shown') or p.get('default')
            at = self.w('patchs') if at == "the patch's" else at
            marks = (f'<i class="m lock" title="{self.w("locks")}">L</i>' if p.get('lock') else '') + \
                    (f'<i class="m live" title="LIVE">A/B</i>' if p.get('live_target') else '') + \
                    (f'<i class="m cc">CC {p["midi_cc"]}</i>' if p.get('midi_cc') is not None else '')
            tr += (f'<tr><td>{keys(p["knob"])}</td><td><span class="scr">{html.escape(p["name"])}</span></td><td>{shown(p)}</td>'
                   f'<td class="usual" data-h="{self.w("default")}">{html.escape("" if at is None else str(at) + (" " + p["unit"] if p.get("unit") else ""))}</td>'
                   f'<td>{self.text(self.say("params", p["id"]))}</td>' + f'<td class="marks">{marks}</td>' + '</tr>')
        return (f'<table class="params"><thead><tr><th></th><th>{self.w("parameter")}</th><th>{self.w("range")}</th><th>{self.w("default")}</th>'
                f'<th>{self.w("does")}</th><th></th></tr></thead><tbody>{tr}</tbody></table>')

    def b_shortcuts(self, theme, *_):
        """{{shortcuts locks}} every combination of a theme out of docs/data/controls.json"""
        rows = [s for s in data('controls')['shortcuts'] if s['theme'] == theme]
        if not rows:
            self.missing.append('shortcuts ' + theme)
        tr = ''
        for s in rows:
            do = ' <span class="then">→</span> '.join(self.gesture(g) for g in s['gesture'])
            where = '' if s['context'] == 'any page' else self.say('shortcuts', s['context'], s['context'])
            tr += f'<tr><td class="do">{do}</td><td>{self.text(self.say("shortcuts", s["result"], s["result"]))}</td><td class="where">{self.text(where)}</td></tr>'
        return (f'<table class="shortcuts"><thead><tr><th>{self.w("press")}</th><th>{self.w("happens")}</th><th>{self.w("where")}</th></tr></thead><tbody>{tr}</tbody></table>')

    def gesture(self, g):
        t = self.say('shortcuts', g, g)
        t = html.escape(t)
        names = 'HOME|SEL|EDIT|SEQ|FX|GLO|ARP|ENV|LFO|SAVE|REC|PLAY|OCT[-+−]|K[1-4]|SELECT|PRESET|ALGORITHM|MASTER'
        return re.sub(rf'(?<![\w-])({names})(?![\w])', lambda m: keys(m[1]), t)

    def b_engine(self, name, *_):
        """{{engine VA VCF}} an engine's whole card: what it is, how it works, its knobs, its sounds, what to try"""
        e = next((e for e in data('engines')['engines'] if e['name'] == name), None)
        t = words('engines').get(name, {}).get(self.lang)
        if not e or not t:
            self.missing.append('engine ' + name)
            return f'<mark>?engine {html.escape(name)}?</mark>'
        slug = 'engine-' + name.lower().replace(' ', '-')
        cost = ''.join(f'<i class="{"on" if k < e["cost"] else ""}"></i>' for k in range(5))
        track = {'synth': 'S1–S4', 'drum': 'D1–D4', 'both': 'S1–S4, D1–D4'}[e['tracks']]
        chips = (f'<span>{track}</span><span>{self.w("load")} <b class="cost">{cost}</b></span>'
                 f'<span>{self.w("rings_alone" if e["notes"].get("own_envelope") else "rings_env")}</span>')
        out = [f'<div class="engine"><div class="head"><h3 id="{slug}">{html.escape(name)}</h3><p class="kind">{self.text(t["kind"])}</p><p class="chips">{chips}</p></div>',
               f'<p>{self.text(t["how"])}</p>']
        if (DOCS / 'diagrams' / f'{slug}.json').exists():
            out.append(self.b_diagram(slug))
        else:
            self.missing.append('diagram ' + slug)
        out.append(f'<p><b>{self.w("sound")}.</b> {self.text(t["sound"])}</p><p><b>{self.w("good_for")}.</b> {self.text(t["use"])}</p>')
        d = [p for p in data('params')['params'] if name in p.get('engines', []) and not p['page'].startswith('OP ')]
        order = list(dict.fromkeys(p['page'] for p in d))                 # (a page's knobs together)
        d.sort(key=lambda p: order.index(p['page']))
        if name in ('6-OP FM 2', '6-OP FM 3'):                            # (the rest is word for word the first one's)
            d = [p for p in d if p['page'] == 'OSC']
        out.append(self.table(d, True))
        if name in ('6-OP FM 2', '6-OP FM 3'):
            out.append(f'<p>{self.text(self.w("as_fm1"))}</p>')
        ideas = [(k, t[k]) for k in ('lfo', 'locks', 'chain', 'try') if t.get(k)]
        out.append('<dl class="ideas">' + ''.join(f'<dt>{self.w("idea_" + k)}</dt><dd>{self.text(v)}</dd>' for k, v in ideas) + '</dl>')
        banks = {}
        for s in e.get('factory_sounds', {}).values():
            for b, n in s['by_bank'].items():
                banks.setdefault(b, []).extend(x for x in n if x not in banks.get(b, []))
        out.append(f'<p class="bank"><b>{self.w("factory_sounds")}.</b> ' + ' · '.join(f'{b}: ' + ', '.join(f'<span class="scr">{html.escape(x)}</span>' for x in n) for b, n in banks.items()) + '</p></div>')
        return ''.join(out)

    def b_presets(self, category, *_):
        """{{presets BASS}} the factory's sounds of a category: name, engine, bank"""
        rows = [p for p in data('presets')['presets'] if p['category'] == category and p['in_browser']]
        if not rows:
            self.missing.append('presets ' + category)
        return ('<p class="library">' + ' '.join(f'<span class="p {(p["bank"] or "").lower()}"><b>{html.escape(p["name"])}</b> {html.escape(p["engine"])}</span>' for p in rows) + '</p>')

    def b_cc(self, *_):
        """{{cc}} the control changes that come in, out of docs/data/midi.json"""
        m = data('midi')
        tr = ''.join(f'<tr><td><b>{c["cc"]}</b></td><td>{self.text(self.say("midi", "cc " + str(c["cc"])))}</td></tr>' for c in m['cc_in']['map'] + m['other_cc_in'])
        return f'<table class="cc"><thead><tr><th>CC</th><th>{self.w("does")}</th></tr></thead><tbody>{tr}</tbody></table>'
