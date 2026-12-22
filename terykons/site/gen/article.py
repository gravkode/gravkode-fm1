# SPDX-License-Identifier: MPL-2.0
"""A page told in sections (theme/pages/article.html), its words content/LANG/PAGE.json:

  sections: [{id, h, t (a lead), short (its name in the list on top), look: seam | fire | plain, b: [blocks]}]

A block has one or more of, shown in this order: sub (a heading), say (a paragraph), steps, ticks (lists), rows ([[cell, ..],
..], the first the headings, empty ones: none), shot ("live | what it shows": a screen of the FM-1; a list of them), pan (a
drawing of docs/panels), draw (one of docs/diagrams), tip and warn ({h, t}: boxes), qa ([{q, a, id}]), cells ([{h, t, to, b}]),
go ([{to, b, main}]: buttons); or w (an interactive drawing: gen/widgets.py); or left and right: such blocks side by side."""
import html

from .site import slug


def esc(t):
    return html.escape(str(t), quote=False)


def link(site, ctx, x):
    return f'<a href="{html.escape(site.to(x["to"], ctx["_lang"], ctx["_here"]))}"'


def table(site, ctx, rows):
    line = lambda t: site.line(ctx, str(t))
    head = f'<thead><tr>{"".join(f"<th scope=col>{line(c)}</th>" for c in rows[0])}</tr></thead>' if any(rows[0]) else ''
    body = ''.join('<tr>' + ''.join(f'<td>{line(c)}</td>' for c in r) + '</tr>' for r in rows[1:])
    return f'<div class="tablebox" tabindex="0" role="group"><table>{head}<tbody>{body}</tbody></table></div>'


def answers(site, ctx, qa, level=3):
    out = []
    for x in qa:
        a = x['a'] if isinstance(x['a'], list) else [x['a']]
        ident = x.get('id') or slug(x['q'])
        out.append(f'<details id="{ident}"><summary><h{level}>{site.line(ctx, x["q"])}</h{level}></summary><div>' + ''.join(f'<p>{site.line(ctx, p)}</p>' for p in a) + '</div></details>')
        site.found.append((ctx['_lang'], ctx['_here'], ident, x['q'], ' '.join(a)))
    return f'<div class="qas">{"".join(out)}</div>'


def block(site, ctx, b):
    line, fn, out = (lambda t: site.line(ctx, t)), site.functions, []
    if 'left' in b:
        side = lambda k: '<div class="stack">' + ''.join(block(site, ctx, y) for y in (b[k] if isinstance(b[k], list) else [b[k]])) + '</div>'
        return f'<div class="split{" top" if b.get("top", True) else ""}">{side("left")}{side("right")}</div>'
    if 'w' in b:
        return fn[b['w']](site, ctx, b.get('args', ''), [ctx])
    if 'sub' in b:
        out.append(f'<h3>{line(b["sub"])}</h3>')
    if 'say' in b:
        out += [f'<p>{line(t)}</p>' for t in (b['say'] if isinstance(b['say'], list) else [b['say']])]
    if 'steps' in b:
        out.append('<ol class="steps">' + ''.join(f'<li>{line(t)}</li>' for t in b['steps']) + '</ol>')
    if 'ticks' in b:
        out.append('<ul class="ticks">' + ''.join(f'<li>{line(t)}</li>' for t in b['ticks']) + '</ul>')
    if 'rows' in b:
        out.append(table(site, ctx, b['rows']))
    if 'shot' in b:
        out.append('<div class="shots">' + ''.join(fn['screen'](site, ctx, s, [ctx]) for s in (b['shot'] if isinstance(b['shot'], list) else [b['shot']])) + '</div>')
    if 'pan' in b:
        out.append(f'<div class="fm1box" tabindex="0" role="group" aria-label="FM-1">{fn["panel"](site, ctx, b["pan"])}</div>')
    if 'draw' in b:
        out.append(fn['dg'](site, ctx, b['draw']))
    for k, c in (('tip', 'tip'), ('warn', 'warning')):
        if k in b:
            out.append(f'<div class="box {c}"><p class="bt">{line(b[k]["h"])}</p><p>{line(b[k]["t"])}</p></div>')
    if 'qa' in b:
        out.append(answers(site, ctx, b['qa']))
    if 'cells' in b:
        out.append('<div class="cells">' + ''.join(f'<article class="cell"><h3>{line(c["h"])}</h3><p>{line(c["t"])}</p>' + (link(site, ctx, c) + f'>{esc(c["b"])}</a>' if c.get('to') else '') + '</article>' for c in b['cells']) + '</div>')
    if 'go' in b:
        out.append('<p class="acts">' + ' '.join(link(site, ctx, g) + f' class="btn{" go" if g.get("main") else ""}">{esc(g["b"])}</a>' for g in b['go']) + '</p>')
    return ''.join(out)


def data(site, page, lang, here, w):
    """what article.html needs of a page's words; its headings and answers go into the search (site.found)"""
    ctx = {**w, '_lang': lang, '_here': here, '_page': page, '_up': site.up(here)}
    out = []
    for i, s in enumerate(w['sections']):
        look = s.get('look') or ('seam' if i % 2 == 0 else '')
        out.append({'id': s['id'], 'h': s['h'], 't': s.get('t'), 'short': s.get('short') or s['h'], 'look': '' if look == 'plain' else look, 'body': '<div class="parts">' + '\n'.join(block(site, ctx, b) for b in s.get('b', [])) + '</div>'})
        site.found.append((lang, here, s['id'], s['h'], s.get('t') or ''))
    return {'sections': out, 'jump': w.get('jump')}
