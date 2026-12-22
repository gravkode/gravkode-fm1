# SPDX-License-Identifier: MPL-2.0
"""The site's little templates. A template is HTML with

  {{key}}            a text of the page's words, its inline Markdown made HTML (md.py's line: **bold**, [[HOME]], `LIVE`, links)
  {{@key}}           the same text plain, for an attribute;  {{&key}}  as it is, for HTML made by the builder
  {{#key}}...{{/key}}  for each of a list (inside, the item's own keys first), or once if it is there and not empty
  {{^key}}...{{/key}}  if it is not there or empty
  {{>name}}          theme/pages/_name.html
  {{!name args}}     what a function of the builder makes; $key in the args is a text of the words

A dot goes into an object (lang.code); {{.}} is the item itself, {{_n}} its number from 1. A key that no words have is an
error with the page's and the key's names: no half made page."""
import html
import re

TAG = re.compile(r'\{\{([#^/!>&@]?)\s*([^}]*?)\s*\}\}')


class Missing(Exception):
    pass


def parse(text, name='?'):
    root, stack, at = [], [], 0
    cur = root
    for m in TAG.finditer(text):
        if m.start() > at:
            cur.append(('text', text[at:m.start()]))
        at = m.end()
        kind, key = m.group(1), m.group(2)
        if kind in ('#', '^') and kind:
            node = (kind, key, [])
            cur.append(node)
            stack.append((key, cur))
            cur = node[2]
        elif kind == '/':
            if not stack or stack[-1][0] != key:
                raise SystemExit(f'{name}: {{{{/{key}}}}} closes nothing')
            cur = stack.pop()[1]
        else:
            cur.append((kind or 't', key))
    if stack:
        raise SystemExit(f'{name}: {{{{#{stack[-1][0]}}}}} is not closed')
    cur.append(('text', text[at:]))
    return root


class Tpl:
    def __init__(self, folder, line, functions):
        self.folder, self.line, self.fn, self.kept = folder, line, functions, {}

    def get(self, name):
        if name not in self.kept:
            self.kept[name] = parse((self.folder / f'{name}.html').read_text(encoding='utf-8'), name)
        return self.kept[name]

    def find(self, key, scopes, must=True):
        if key == '.':
            return scopes[-1].get('.')
        first, *rest = key.split('.')
        for s in reversed(scopes):
            if first in s:
                v = s[first]
                for k in rest:
                    v = v.get(k) if isinstance(v, dict) else None
                if v is None and must:
                    break
                return v
        if must:
            raise Missing(key)
        return None

    def run(self, nodes, scopes):
        out = []
        for n in nodes:
            k = n[0]
            if k == 'text':
                out.append(n[1])
            elif k == 't':
                out.append(self.line(str(self.find(n[1], scopes))))
            elif k == '@':
                out.append(plain(str(self.find(n[1], scopes))))
            elif k == '&':
                out.append(str(self.find(n[1], scopes)))
            elif k == '>':
                out.append(self.run(self.get('_' + n[1]), scopes))
            elif k == '!':
                name, _, args = n[1].partition(' ')
                args = re.sub(r'\$([\w.]+)', lambda m: str(self.find(m.group(1), scopes)), args)
                out.append(self.fn(name, args.strip(), scopes))
            else:
                v = self.find(n[1], scopes, False)
                if k == '^':
                    if not v:
                        out.append(self.run(n[2], scopes))
                elif isinstance(v, list):
                    for i, item in enumerate(v):
                        s = dict(item) if isinstance(item, dict) else {}
                        s.setdefault('.', item)
                        s['_n'] = i + 1
                        out.append(self.run(n[2], scopes + [s]))
                elif v:
                    out.append(self.run(n[2], scopes + ([v] if isinstance(v, dict) else [])))
        return ''.join(out)

    def page(self, name, scopes):
        try:
            return self.run(self.get(name), scopes)
        except Missing as e:
            raise SystemExit(f'theme/pages/{name}.html: no words for {e}  ({scopes[0].get("_what", "")})')


def plain(s):
    """a text without its marks, safe in an attribute"""
    s = re.sub(r'\[\[([^\]]+)\]\]', r'\1', s)
    s = re.sub(r'\[([^\]]+)\]\([^)]*\)', r'\1', s)
    s = re.sub(r'\*\*(.+?)\*\*', r'\1', s).replace('`', '')
    return html.escape(s, quote=True)
