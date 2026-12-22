# SPDX-License-Identifier: MPL-2.0
"""The documentation's Markdown -> HTML. Plain Markdown (headings, paragraphs, lists, tables, bold, italic, links,
rules) and a few things of our own:

  ## Title {#id}            a heading's id: the same in every language, so links and QR codes hold
  [[HOME]] [[K1]] [[S1]]    a button, a knob, a track, drawn as such;  `HALL` words as the screen shows them
  ![Text](screen:hall)      a screen of the FM-1, in the margin; "wide" after it: in the text;  "row": side by side
  ![Text](diagram:master)   a drawing of docs/diagrams, over the full width
  ![Text](art:furnace)      a picture of docs/art/pick, over the full width
  ::: tip Title ... :::     a box: tip, note, warning, example, steps, limits
  {{params HALL}}           a table made of docs/data/params.json;  {{shortcuts song}};  {{grid ...}} (see blocks.py)
  [text](#id)               a link inside; in print the page's number follows it
"""
import html
import re

KNOB = re.compile(r'^(K[1-4]|MASTER|SELECT|PRESET|ALGORITHM|ALGO)$')
TRACK = re.compile(r'^([SD][1-4])$')


def slug(text):
    return re.sub(r'[^\w]+', '-', text.lower(), flags=re.U).strip('-')


class Doc:
    def __init__(self, blocks, links=None):
        self.blocks = blocks                      # name -> function(args, body) for {{...}} and pictures
        blocks.line = self.line
        self.pages = links or {}                  # id -> page number (print's second pass)
        self.heads = []                           # (level, id, text)
        self.broken = []
        self.code = []

    # ---- in a line
    def cap(self, m):
        out = []
        for part in m.group(1).replace('OCT+', 'OCT\uff0b').split('+'):   # (the button's own plus stays)
            t = part.strip().replace('\uff0b', '+')
            kind = 'knob' if KNOB.match(t) else 'trk ' + t.lower() if TRACK.match(t) else 'key'
            out.append(f'<kbd class="{kind}">{html.escape(t)}</kbd>')
        return '<span class="plus">+</span>'.join(out)

    def link(self, m):
        text, to = m.group(1), m.group(2)
        if to.startswith('#'):
            page = self.pages.get(to[1:])
            if self.pages and page is None:
                self.broken.append(to)
            at = f'<span class="at">{page}</span>' if page else ''
            return f'<a class="in" href="{to}">{text}{at}</a>'
        return f'<a href="{html.escape(to)}">{text}</a>'

    def line(self, s):
        keep = []

        def hold(h):
            keep.append(h)
            return f'\x00{len(keep) - 1}\x00'
        s = re.sub(r'`([^`]+)`', lambda m: hold(f'<span class="scr">{html.escape(m.group(1))}</span>'), s)
        s = re.sub(r'\[\[([^\]]+)\]\]', lambda m: hold(self.cap(m)), s)
        s = re.sub(r'\{\{(\w+)([^}]*)\}\}', lambda m: hold(self.blocks[m.group(1)](m.group(2).strip(), '')), s)
        s = html.escape(s, quote=False)
        s = re.sub(r'!\[([^\]]*)\]\(([^)\s]+)(?:\s+"([^"]*)")?\)', lambda m: hold(self.picture(m)), s)
        s = re.sub(r'\[([^\]]+)\]\(([^)\s]+)\)', self.link, s)
        s = re.sub(r'\*\*(.+?)\*\*', r'<b>\1</b>', s)
        s = re.sub(r'(?<![\w*])\*([^*\s][^*]*?)\*(?![\w*])', r'<i>\1</i>', s)
        s = re.sub(r'&lt;br&gt;', '<br>', s)
        while '\x00' in s:
            s = re.sub('\x00(\\d+)\x00', lambda m: keep[int(m.group(1))], s)
        return s

    def picture(self, m):
        kind, _, name = m.group(2).partition(':')
        return self.blocks[kind](name, m.group(1), m.group(3) or '')

    # ---- blocks
    def convert(self, text):
        rows = text.replace('\r', '').split('\n')
        return self.body(rows)

    def body(self, rows):
        out, i, n = [], 0, len(rows)
        while i < n:
            r = rows[i]
            if not r.strip():
                i += 1
            elif r.startswith(':::'):
                kind, _, title = r[3:].strip().partition(' ')
                depth, j = 1, i + 1
                while j < n and depth:
                    depth += 1 if re.match(r':::\s*\w', rows[j]) else -1 if rows[j].strip() == ':::' else 0
                    j += 1
                inner = self.body(rows[i + 1:j - 1])
                name = title.strip() or self.blocks['word'](kind)
                head = f'<p class="bt">{self.line(name)}</p>' if name else ''
                out.append(f'<div class="box {kind}">{head}{inner}</div>')
                i = j
            elif re.match(r'#{1,4} ', r):
                level = len(r) - len(r.lstrip('#'))
                t = r[level:].strip()
                m = re.search(r'\s*\{#([\w-]+)\}\s*$', t)
                ident = m.group(1) if m else slug(t)
                t = t[:m.start()] if m else t
                shown = self.line(t)
                self.heads.append((level, ident, re.sub(r'<[^>]+>', '', shown)))
                out.append(f'<h{level} id="{ident}">{shown}</h{level}>')
                i += 1
            elif re.match(r'\s*(-{3,}|\*{3,})\s*$', r):
                out.append('<hr>')
                i += 1
            elif r.startswith('|') and i + 1 < n and re.match(r'\|[\s:|-]+\|\s*$', rows[i + 1]):
                j = i + 2
                while j < n and rows[j].startswith('|'):
                    j += 1
                out.append(self.table(rows[i:j]))
                i = j
            elif re.match(r'\s*([-*]|\d+[.)])\s+', r):
                j = i
                while j < n and (rows[j].strip() == '' and j + 1 < n and re.match(r'\s+\S|\s*([-*]|\d+[.)])\s', rows[j + 1])
                                 or rows[j].strip() and (rows[j].startswith(' ') or re.match(r'\s*([-*]|\d+[.)])\s+', rows[j])
                                                         or not re.match(r'(#|:::|\||\{\{|!\[)', rows[j]) and rows[j - 1].strip())):
                    j += 1
                out.append(self.items(rows[i:j]))
                i = j
            elif r.startswith('```'):
                j = i + 1
                while j < n and not rows[j].startswith('```'):
                    j += 1
                name = r[3:].strip().split(' ', 1)
                if name[0] in self.blocks:
                    out.append(self.blocks[name[0]](name[1] if len(name) > 1 else '', '\n'.join(rows[i + 1:j])))
                else:
                    out.append(f'<pre>{html.escape(chr(10).join(rows[i + 1:j]))}</pre>')
                i = j + 1
            else:
                j = i
                while j < n and rows[j].strip() and not re.match(r'(#{1,4} |:::|\||```)', rows[j]) and \
                        not (j > i and re.match(r'\s*([-*]|\d+[.)])\s+', rows[j])):
                    j += 1
                j = max(j, i + 1)
                s = self.line(' '.join(x.strip() for x in rows[i:j]))
                lone = re.fullmatch(r'\s*(<(figure|div|table|svg|section)\b.*</\2>\s*)+', s, re.S)
                out.append(s if lone else f'<p>{s}</p>')
                i = j
        return '\n'.join(out)

    def items(self, rows):
        first = re.match(r'(\s*)([-*]|\d+[.)])\s+', rows[0])
        base, tag = len(first.group(1)), 'ul' if first.group(2) in '-*' else 'ol'
        items, cur = [], None
        for r in rows:
            m = re.match(r'(\s*)([-*]|\d+[.)])\s+(.*)', r)
            if m and len(m.group(1)) <= base:
                cur = [m.group(3)]
                items.append(cur)
            else:
                cur.append(r)
        out = []
        for it in items:
            k = 1
            while k < len(it) and it[k].strip() and not re.match(r'\s*([-*]|\d+[.)])\s+', it[k]):
                k += 1
            lead = self.line(' '.join(x.strip() for x in it[:k]))
            rest = it[k:]
            pad = min((len(x) - len(x.lstrip()) for x in rest if x.strip()), default=0)
            out.append(f'<li>{lead}{self.body([x[pad:] for x in rest]) if any(x.strip() for x in rest) else ""}</li>')
        return f'<{tag}>' + ''.join(out) + f'</{tag}>'

    def table(self, rows):
        def cells(r):
            return [c.strip().replace('\\|', '|') for c in re.split(r'(?<!\\)\|', r.strip().strip('|'))]
        head, marks, body = cells(rows[0]), cells(rows[1]), [cells(r) for r in rows[2:]]
        al = ['right' if m.endswith(':') and not m.startswith(':') else 'center' if m.startswith(':') and m.endswith(':')
              else '' for m in marks]

        def row(cs, tag):
            return '<tr>' + ''.join(f'<{tag}{" class=" + chr(34) + al[k] + chr(34) if k < len(al) and al[k] else ""}>'
                                    f'{self.line(c)}</{tag}>' for k, c in enumerate(cs)) + '</tr>'
        th = f'<thead>{row(head, "th")}</thead>' if any(head) else ''
        return f'<table class="c{len(head)}">{th}<tbody>{"".join(row(b, "td") for b in body)}</tbody></table>'
