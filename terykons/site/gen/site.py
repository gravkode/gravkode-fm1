# SPDX-License-Identifier: MPL-2.0
"""The site as the builder sees it: its languages, its pages, where each is, and what the templates can call."""
import base64
import hashlib
import html
import json
import pathlib
import re
import shutil
import struct
import sys
import zlib

from . import tpl

HERE = pathlib.Path(__file__).resolve().parents[1]
APP, ROOT = HERE.parent, HERE.parents[1]
DOCS = ROOT / 'docs'
sys.path.insert(0, str(DOCS))
from lib import diagram, panel                    # noqa: E402  (docs/lib: the documentation's own converter and drawings)
from lib.blocks import Blocks                     # noqa: E402
from lib.md import Doc, slug                # noqa: E402,F401

THEME, CONTENT = HERE / 'theme', HERE / 'content'
TRACKS = ['S1', 'S2', 'S3', 'S4', 'D1', 'D2', 'D3', 'D4']


def load(f):
    try:
        return json.loads(pathlib.Path(f).read_text(encoding='utf-8'))
    except json.JSONDecodeError as e:
        raise SystemExit(f'{f}: {e}')


def merged(base, over):
    """over's words, base's (English) where it has none"""
    if isinstance(base, dict) and isinstance(over, dict):
        return {k: merged(base[k], over[k]) if k in over and k in base else over.get(k, base.get(k)) for k in {**base, **over}}
    if isinstance(base, list) and isinstance(over, list) and len(base) == len(over):
        return [merged(a, b) for a, b in zip(base, over)]
    return over


class SiteDoc(Doc):
    """the documentation's Markdown, its links the site's: page:live#morph, docs:effects, https://..."""
    def __init__(self, site, lang, here, blocks):
        super().__init__(blocks)
        self.site, self.lang, self.here = site, lang, here

    def cap(self, m):
        if 'OCT+' in m.group(1):                  # (a button whose name ends in the sign between two)
            m = re.match('(.+)', m.group(1).replace('OCT+', 'OCT＋'))
        h = super().cap(m).replace('＋', '+')
        return f'<span class="nb">{h}</span>' if '+' in m.group(1) and len(m.group(1)) < 24 else h

    def link(self, m):
        text, to = m.group(1), html.unescape(m.group(2))
        if to.startswith('#'):
            return f'<a href="{to}">{text}</a>'
        if re.match(r'https?:|mailto:', to):
            return f'<a href="{html.escape(to)}" rel="noopener">{text}</a>'
        return f'<a href="{self.site.to(to, self.lang, self.here)}">{text}</a>'


class SiteBlocks(Blocks):
    """docs/lib/blocks.py's, for a dark page: the drawings dark, the pictures the site's files"""
    def __init__(self, site, lang, here):
        super().__init__(lang)
        self.site, self.here = site, here

    def src(self, f):
        f = pathlib.Path(f)
        return self.site.up(self.here) + self.site.asset(f, 'art' if 'art' in f.parts else 'screens' if 'screen' in f.name or 'screens' in f.parts else 'img')

    def b_panel(self, name, text='', mode=''):
        cap = f'<figcaption>{html.escape(text)}</figcaption>' if text else ''
        return f'<figure class="wide drawing {mode}">{self.site.panel(name, self.lang)}{cap}</figure>'

    def b_press(self, what, text='', mode=''):
        cap = f'<figcaption>{html.escape(text)}</figcaption>' if text else ''
        return f'<figure class="press {mode}">{panel.press(what, self.lang, theme="dark")}{cap}</figure>'

    def b_qr(self, *_):
        return ''                                 # (a page needs no code to itself)


class Site:
    def __init__(self, out, version, pkg=''):
        self.out, self.version, self.pkg = pathlib.Path(out), version, pkg
        self.conf = load(HERE / 'site.json')
        s = [load(f) for f in sorted((HERE / 'strings').glob('*.json'))]
        self.langs = {x['lang']['code']: x for x in sorted(s, key=lambda x: x['lang']['order'])}
        self.default, self.fallback = self.conf['default'], self.conf['x_default']
        self.pages = {p['id']: p for p in self.conf['pages']}
        self.tools = self.conf['tools']
        self.made, self.problems, self.notes, self.functions = {}, [], [], {}
        self.before, self.dropped = {}, set()          # (the old site's files, each page with its anchors; those left out on purpose)
        self.facts, self.used, self.copied = {}, set(), {}
        self.words_kept = {}
        self.found = []                           # for the search: (language, page's address, anchor, title, text)
        self.tpl = tpl.Tpl(THEME / 'pages', None, self.call)
        self.stamp = {}

    # ---- words
    def words(self, lang, name, must=True):
        """content/LANG/name.json, English where a word is missing (and said so)"""
        k = (lang, name)
        if k not in self.words_kept:
            f = CONTENT / lang / f'{name}.json'
            en = CONTENT / self.fallback / f'{name}.json'
            if not f.exists() and not en.exists():
                if must:
                    raise SystemExit(f'no words: {f.relative_to(ROOT)}')
                return None
            base = load(en) if en.exists() else {}
            own = load(f) if f.exists() else {}
            for miss in gaps(base, own):
                self.problems.append(f'content/{lang}/{name}.json: no {miss}' if own else f'no content/{lang}/{name}.json')
                if not own:
                    break
            self.words_kept[k] = merged(base, own) if own else base
        return self.words_kept[k]

    def exists(self, page, lang):
        """whether a page is there in a language: its own words, or one made without any"""
        p = self.pages.get(page)
        return bool(p) and (CONTENT / lang / f'{page}.json').exists()

    def short(self, lang):
        """the language's name on the small window's button: none for an unlisted one, a globe stands there"""
        return '' if lang in self.conf['unlisted'] else self.langs[lang]['lang']['short']

    def s(self, lang, key):
        v = self.langs[lang]
        for k in key.split('.'):
            v = v.get(k) if isinstance(v, dict) else None
        if v is None:
            self.problems.append(f'strings/{lang}.json: no {key}')
            return self.s(self.fallback, key) if lang != self.fallback else key
        return v

    # ---- places
    def path(self, page, lang):
        p = self.pages[page]
        return self.langs[lang]['lang']['prefix'] + p['path']

    @staticmethod
    def up(here):
        return '../' * here.count('/') or './'

    def to(self, target, lang, here):
        """page:live#morph, tool ids, docs:ID (a chapter's heading), manual: a relative address, from the page at here"""
        target, _, anchor = target.partition('#')
        anchor = '#' + anchor if anchor else ''
        kind, _, name = target.partition(':') if ':' in target else ('page', '', target)
        root = self.up(here)
        if kind == 'manual':
            return root + ('manual/uk/' if lang == 'uk' else 'manual/') + anchor
        if kind == 'docs':
            c = self.chapters.get((lang, name)) or self.chapters.get((self.fallback, name))
            if not c:
                self.notes.append(f'{here or "/"}: no chapter with #{name} in {lang} or {self.fallback} yet: a link to the documentation in its place')
                return self.to('docs', lang, here)
            return root + c + '#' + name
        if kind == 'file':
            return root + name
        if name in self.tools:
            return f'{root}{self.tools[name]}?lang={lang}{anchor}'
        if name not in self.pages:
            raise SystemExit(f'{here}: no page {name!r}')
        l = lang if self.exists(name, lang) else self.fallback
        return (root + self.path(name, l) or './') + anchor

    # ---- files
    def asset(self, f, folder):
        """a file of the repository into assets/, once; its address from the site's top"""
        f = pathlib.Path(f)
        name = f'assets/{folder}/{f.name}'
        if name not in self.copied:
            if not f.exists():
                raise SystemExit(f'no {f}')
            (self.out / name).parent.mkdir(parents=True, exist_ok=True)
            (self.out / name).write_bytes(squeezed(f.read_bytes()) if folder == 'screens' else f.read_bytes())
            self.copied[name] = f
        elif self.copied[name] != f:
            raise SystemExit(f'two files want to be {name}: {self.copied[name]}, {f}')
        return name

    def asset_as(self, f, name):
        """a file at an address of its own"""
        (self.out / name).parent.mkdir(parents=True, exist_ok=True)
        shutil.copy(f, self.out / name)

    def write(self, path, text):
        f = self.out / path
        f.parent.mkdir(parents=True, exist_ok=True)
        f.write_text(text, encoding='utf-8')

    def theme_file(self, name, text=None):
        """a file of theme/ (or its text made here) into assets/, with its content's stamp for the address"""
        t = text if text is not None else (THEME / name).read_text(encoding='utf-8')
        self.write(f'assets/{name}', t)
        self.stamp[name] = hashlib.sha256(t.encode()).hexdigest()[:8]

    def v(self, name, here):
        return f'{self.up(here)}assets/{name}?{self.stamp[name]}'

    # ---- drawings
    def panel(self, name, lang):
        miss = []
        out = panel.svg(name, lang if f'"{lang}": ' in json.dumps(load(DOCS / 'panels' / f'{name}.json')) else 'en', miss, theme='dark')
        self.notes += [f'panel {name}: {m}' for m in miss]
        return lighter(out)

    def screen(self, name):
        for f in (DOCS / 'screens' / f'{name}.png', APP / 'docs' / 'img' / f'screen-{name}.png'):
            if f.exists():
                return self.asset(f, 'screens')
        raise SystemExit(f'no screen {name}')

    # ---- what a template calls: {{!name args}}
    def call(self, name, args, scopes):
        f = self.functions.get(name)
        if not f:
            raise SystemExit(f'no function {name} for a template ({args})')
        return f(self, scopes[0], args, scopes)

    def doc(self, ctx):
        if '_doc' not in ctx:
            ctx['_doc'] = SiteDoc(self, ctx['_lang'], ctx['_here'], SiteBlocks(self, ctx['_lang'], ctx['_here']))
        return ctx['_doc']

    def line(self, ctx, text):
        text = re.sub(r'\{(\w+)\}', lambda m: str(self.facts[m.group(1)]) if m.group(1) in self.facts else m.group(0), text)
        return whole(self.doc(ctx).line(text))

    def render(self, template, ctx):
        self.tpl.line = lambda t: self.line(ctx, t)
        return self.tpl.page(template, [ctx])


def squeezed(png):
    """a screen's PNG as the simulator writes it (8-bit RGB, no filters, not compressed) with its colours in a table and its
    rows compressed: 173 KB -> about 3; any other PNG as it is"""
    w, h, bits, kind = struct.unpack('>IIBB', png[16:26])
    at, idat = 8, b''
    while at < len(png):
        n, name = struct.unpack('>I4s', png[at:at + 8])
        idat += png[at + 8:at + 8 + n] if name == b'IDAT' else b''
        at += 12 + n
    rows = zlib.decompress(idat)
    if (bits, kind) != (8, 2) or any(rows[y * (3 * w + 1)] for y in range(h)):
        return png
    px = b''.join(rows[y * (3 * w + 1) + 1:(y + 1) * (3 * w + 1)] for y in range(h))
    dots = [px[i:i + 3] for i in range(0, len(px), 3)]
    table = {c: i for i, c in enumerate(dict.fromkeys(dots))}
    chunk = lambda name, d: struct.pack('>I', len(d)) + name + d + struct.pack('>I', zlib.crc32(name + d))
    if len(table) > 256:
        body, head = zlib.compress(rows, 9), chunk(b'IHDR', struct.pack('>IIBBBBB', w, h, 8, 2, 0, 0, 0))
    else:
        flat = bytes(table[c] for c in dots)
        body = zlib.compress(b''.join(b'\0' + flat[y * w:(y + 1) * w] for y in range(h)), 9)
        head = chunk(b'IHDR', struct.pack('>IIBBBBB', w, h, 8, 3, 0, 0, 0)) + chunk(b'PLTE', b''.join(table))
    return png[:8] + head + chunk(b'IDAT', body) + chunk(b'IEND', b'')


KEPT = {}


def lighter(svg):
    """a drawing's screens (data:image/png;base64) squeezed"""
    def one(m):
        if m.group(1) not in KEPT:
            KEPT[m.group(1)] = base64.b64encode(squeezed(base64.b64decode(m.group(1)))).decode()
        return 'data:image/png;base64,' + KEPT[m.group(1)]
    return re.sub(r'data:image/png;base64,([A-Za-z0-9+/=]+)', one, svg)


def whole(h):
    """names with a hyphen (FM-1) that a line's end must not cut: outside tags only, and never in a drawing (a <span> ends an
    <svg> for the browser: every label after it fell out of the picture)"""
    def one(part):
        # (1.13: a comma or a full stop after a button's name goes to the next line with the button, not alone)
        part = re.sub(r'(<kbd\b[^>]*>[^<]*</kbd>)([,.;:!?])', r'<span class="nb">\1\2</span>', re.sub(r'(</kbd>)(</span>)([,.;:!?])', r'\1\3\2', part))
        return re.sub(r'(>|^)([^<>]*)', lambda m: m.group(1) + re.sub(r'(?<![\w-])(FM-1|M-VAVE|Wi-Fi|WI-FI|M-UPGRADE|m-bootloader)(?![\w])', r'<span class="nb">\1</span>', m.group(2)), part)
    return ''.join(p if p.startswith('<svg') else one(p) for p in re.split(r'(<svg\b.*?</svg>)', h, flags=re.S))


def gaps(a, b, at=''):
    """what a (English) has and b has not"""
    if isinstance(a, dict):
        if not isinstance(b, dict):
            yield at or 'words'
            return
        for k in a:
            if k not in b:
                yield f'{at}{k}'
            else:
                yield from gaps(a[k], b[k], f'{at}{k}.')
    elif isinstance(a, list):
        if not isinstance(b, list) or len(a) != len(b):
            yield f'{at[:-1]} (a list of {len(a)}, here {len(b) if isinstance(b, list) else "none"})'
        else:
            for i, (x, y) in enumerate(zip(a, b)):
                yield from gaps(x, y, f'{at}{i}.')
