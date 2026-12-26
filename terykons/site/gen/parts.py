# SPDX-License-Identifier: MPL-2.0
"""What the templates call: words, addresses, screens, drawings, icons, a chapter's text."""
import hashlib
import html
import json
import re

from .site import APP, CONTENT, DOCS, THEME, diagram, panel

ICON = {                                          # 24 x 24, a line of 2
    'install': '<path d="M12 3v12m0 0-5-5m5 5 5-5M4 20h16"/>', 'play': '<path d="M7 4.5v15l12-7.5z"/>', 'pause': '<path d="M8 5v14M16 5v14"/>',
    'globe': '<circle cx="12" cy="12" r="9"/><path d="M3 12h18M12 3c4.500 5 4.500 13 0 18c-4.500-5-4.500-13 0-18"/>',
    'arrow': '<path d="M4 12h15m0 0-6-6m6 6-6 6"/>', 'menu': '<path d="M3 6h18M3 12h18M3 18h18"/>',
    'instagram': '<rect x="3" y="3" width="18" height="18" rx="5"/><circle cx="12" cy="12" r="4.2"/><circle cx="17.4" cy="6.6" r="1.1" fill="currentColor" stroke="none"/>', 'close': '<path d="M5 5l14 14M19 5 5 19"/>',
    'down': '<path d="m6 9 6 6 6-6"/>', 'link': '<path d="M9.5 14.5l5-5M8 11l-2.6 2.6a3.8 3.8 0 0 0 5.4 5.4L13.4 16M16 13l2.6-2.6a3.8 3.8 0 0 0-5.4-5.4L10.6 8"/>',
    'search': '<circle cx="11" cy="11" r="6.5"/><path d="m16 16 5 5"/>', 'book': '<path d="M12 6c-2-1.6-5-2-9-2v15c4 0 7 .4 9 2 2-1.6 5-2 9-2V4c-4 0-7 .4-9 2zm0 0v15"/>',
    'file': '<path d="M6 3h8l5 5v13H6zM14 3v5h5"/>', 'check': '<path d="m4 12.5 5 5L20 6.5"/>', 'usb': '<path d="M12 21V4m0 0-2.5 3h5zM12 17l-5-3v-3M12 14l5-3V8M5.5 8h3v3h-3zM15.500 5h3v3h-3z"/>',
    'wifi': '<path d="M3 9.500a13 13 0 0 1 18 0M6 13a8.700 8.700 0 0 1 12 0M9 16.500a4.300 4.300 0 0 1 6 0"/><circle cx="12" cy="20" r=".6"/>',
    'phone': '<rect x="7" y="2.500" width="10" height="19" rx="2"/><path d="M11 18.500h2"/>', 'laptop': '<path d="M5 5h14v10H5zM2 19h20"/>',
    'fm1': '<rect x="2" y="5" width="20" height="14" rx="2"/><rect x="8" y="7.500" width="5" height="5"/><path d="M4.500 15.500h15M5 9h.01M16 9h.01M19 9h.01"/>',
    'warn': '<path d="M12 3 2 20.500h20zM12 10v5M12 17.800v.01"/>', 'github': ''}
GITHUB = ('<path fill="currentColor" stroke="none" d="M12 .5a11.5 11.5 0 0 0-3.64 22.41c.58.1.79-.25.79-.56v-2c-3.2.7-3.88-1.37-3.88-1.37-.53-1.33-1.28-1.69-1.28-1.69-1.05-.72.08-.7.08-.7 1.16.08 1.77 1.19 1.77 '
          '1.19 1.03 1.77 2.71 1.26 3.37.96.1-.75.4-1.26.73-1.55-2.55-.29-5.24-1.28-5.24-5.68 0-1.25.45-2.28 1.19-3.08-.12-.29-.52-1.46.11-3.04 0 0 .97-.31 3.17 1.18a11 11 0 0 1 5.77 0c2.2-1.49 3.17-1.18 3.17-1.18.63 '
          '1.58.23 2.75.11 3.04.74.8 1.19 1.83 1.19 3.08 0 4.41-2.69 5.39-5.26 5.67.41.36.78 1.06.78 2.14v3.17c0 .31.21.67.8.56A11.5 11.5 0 0 0 12 .5Z"/>')


def lessons(site, lang, here, kind, key):
    """the lessons of content/lessons.json that are written: links with their titles, so that nobody has to open one to know what it is"""
    w, out = site.words(lang, 'academy') if site.exists('academy', lang) else None, []
    for n in json.loads((CONTENT / 'lessons.json').read_text(encoding='utf-8'))[kind].get(key, []) if w else []:
        if l := site.lessons.get(n):
            title = html.escape(l['x'].data['text'][lang]['title'])
            out.append(f'<a class="btn small" href="{site.up(here)}{site.langs[lang]["lang"]["prefix"]}{l["path"]}">{html.escape(w["lesson"].replace("{n}", str(n)))}. {title}</a>')
    return out


def icon(site, ctx, name, *_):
    if name not in ICON:
        raise SystemExit(f'no icon {name}')
    return f'<svg class="ic" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true">{GITHUB if name == "github" else ICON[name]}</svg>'


def s(site, ctx, key, *_):
    """words of strings/; on a tool page, which holds every language, a span its script fills"""
    if ctx.get('_tool'):
        site.used.add(key)
        return f'<span data-s="{key}">{html.escape(site.s(ctx["_lang"], key))}</span>'
    return html.escape(str(site.s(ctx['_lang'], key)), quote=False)


def sa(site, ctx, args, *_):
    """an attribute of strings/' words: {{!sa aria-label ui.menu}}"""
    name, key = args.split()
    t = f'{name}="{html.escape(site.s(ctx["_lang"], key), quote=True)}"'
    if ctx.get('_tool'):
        site.used.add(key)
        t += f' data-s-{name}="{key}"'
    return t


def href(site, ctx, to, *_):
    """an address as an attribute: a page's (features#sound), a tool's, manual:#live, file:firmware/..."""
    if ctx.get('_tool'):
        name, _, anchor = to.partition('#')
        up = site.up(ctx['_here'])
        if name in site.pages:
            return f'href="{html.escape(site.to(to, ctx["_lang"], ctx["_here"]))}" data-h="{site.pages[name]["path"]}{"#" + anchor if anchor else ""}"'
        if name in site.tools:
            return f'href="{up}{site.tools[name]}" data-h="?"'
        if name == 'manual:':
            return f'href="{up}manual/" data-h="manual"'
    here = to.partition('#')[0]
    now = ' aria-current="page"' if here == ctx.get('_page') and '#' not in to else ''
    return f'href="{html.escape(site.to(to, ctx["_lang"], ctx["_here"]))}"{now}'


def screen(site, ctx, args, scopes):
    """a screen of the FM-1: {{!screen live | what it shows}}"""
    name, _, alt = args.partition('|')
    name, *mode = name.split()
    from .tpl import plain
    return (f'<span class="lcd {" ".join(mode)}"><img src="{site.up(ctx["_here"])}{site.screen(name)}" width="240" height="240" '
            f'alt="{plain(alt.strip())}"{"" if "now" in mode else " loading=" + chr(34) + "lazy" + chr(34)} decoding="async"></span>')


def drawing(site, ctx, args, *_):
    name, _, theme = args.partition(' ')
    return site.panel(name, ctx['_lang'])


def press(site, ctx, args, *_):
    return panel.press(args, ctx['_lang'], theme='dark')


def md(site, ctx, name, *_):
    """content/LANG/NAME.md; English, and said so, where a language has none"""
    for l in (ctx['_lang'], site.fallback):
        f = CONTENT / l / f'{name}.md'
        if f.exists():
            break
        site.problems.append(f'no content/{l}/{name}.md')
    else:
        raise SystemExit(f'no content/{ctx["_lang"]}/{name}.md')
    text = re.sub(r'\{(\w+)\}', lambda m: str(site.facts[m.group(1)]) if m.group(1) in site.facts else m.group(0), f.read_text(encoding='utf-8'))
    d = site.doc(ctx)
    out = d.convert(text)
    ctx.setdefault('_heads', []).extend(d.heads)
    d.heads = []
    site.anchors.setdefault((f'{name}.md'), {})[ctx['_lang']] = [i for _, i, _ in ctx['_heads']]
    return tidy(out)


def tidy(h):
    """tables that may be wider than a phone in a box of their own"""
    return re.sub(r'(<table class="(?:c\d+|params|shortcuts|cc)">.*?</table>)', r'<div class="tablebox" tabindex="0" role="group">\1</div>', h, flags=re.S)


def heads(site, ctx, args, *_):
    """the headings of the text put in last ({{!md}}), as a list of links"""
    return ''.join(f'<li><a href="#{i}">{html.escape(html.unescape(t))}</a></li>' for l, i, t in ctx.get('_heads', []) if l == 2)


def num(site, ctx, key, *_):
    if key not in site.facts:
        raise SystemExit(f'no fact {key}')
    return str(site.facts[key])


# a page's picture in its head: the book's plate of the same subject, or a wide one of its own (docs/art/pick)
ART = {'features': 'part-01', 'engines': 'part-02', 'signal': 'part-02', 'packs': 'packs', 'sequencer': 'part-04', 'song': 'part-05', 'live': 'part-08', 'usb': 'part-09', 'midi': 'part-09',
       'link': 'part-10', 'docs': 'part-12', 'faq': 'part-12', 'trouble': 'part-11', 'guide': 'part-06', 'panel': 'part-03', 'academy': 'academy', 'changelog': 'card', 'music': 'part-07'}
LOW = {'part-12': 88, 'part-07': 84, 'part-01': 82}     # where its scene lies, in % from the top, when not at the usual 74


def headart(site, ctx, args='', *_):
    f = DOCS / 'art' / 'pick' / f'{ART.get(ctx.get("_page"), "-")}.jpg'
    if not f.exists():
        return ''
    if args == 'class':
        return ' art'
    wide = not f.stem.startswith('part-')
    low = f' style="object-position:50% {LOW[f.stem]}%"' if f.stem in LOW else ''
    return f'<img class="phart{" wide" if wide else ""}" src="{ctx["_up"]}{site.asset(f, "art")}" width="{1600 if wide else 1240}" height="{900 if wide else 1754}" alt="" decoding="async"{low}>'


def ridge(site, ctx, *_):
    """a page's skyline: eight terricons, the tracks', of heights its name gives; one of them alight"""
    seed = hashlib.sha256(ctx.get('_page', 'x').encode()).digest()
    lit, out, x = seed[9] % 8, [], -30
    for i in range(8):
        h, w = 46 + seed[i] % 66, 0
        w = h * 1.55
        cx = 40 + i * 160 + seed[i + 10] % 50
        top = 140 - h
        pts = f'M{cx - w:.0f} 140 L{cx - 7:.0f} {top + 4:.0f} Q{cx} {top - 3:.0f} {cx + 7:.0f} {top + 4:.0f} L{cx + w:.0f} 140Z'
        g = ''.join(f'<path d="M{cx + dx * .12:.0f} {top + 12:.0f}L{cx + dx:.0f} 140"/>' for dx in (-w * .55, -w * .2, w * .18, w * .5))
        out.append((h, f'<g class="t{" lit" if i == lit else ""}"><path class="b" d="{pts}"/>{g}</g>'))
    out.sort(key=lambda t: -t[0])
    return f'<svg class="ridge" viewBox="0 0 1240 142" preserveAspectRatio="xMidYMax slice" aria-hidden="true">{"".join(t for _, t in out)}<path class="g" d="M0 140.500H1240"/></svg>'


def langs(site, ctx, *_):
    """the languages: links to the same page, or on a tool page buttons. site.json's unlisted ones have their pages, and
    no place here"""
    out = []
    page = ctx.get('_page')
    for l, x in site.langs.items():
        if l in site.conf['unlisted']:
            continue
        i = x['lang']
        now = ' aria-current="true"' if l == ctx['_lang'] else ''
        inner = f'<b>{i["short"]}</b><span>{i["name"]}</span>'
        if ctx.get('_tool'):
            out.append(f'<li><button type="button" lang="{l}" data-lang="{l}"{now}>{inner}</button></li>')
        elif page in site.pages:
            here = site.exists(page, l)
            to = site.to(page if here else 'home', l, ctx['_here'])
            out.append(f'<li><a href="{to}" lang="{l}" hreflang="{l}" data-lang="{l}"{now}{"" if here else " data-none"}>{inner}</a></li>')
        else:
            to = ctx.get('_langs', {}).get(l)
            out.append(f'<li><a href="{site.up(ctx["_here"])}{to}" lang="{l}" hreflang="{l}" data-lang="{l}"{now}>{inner}</a></li>' if to is not None else
                       f'<li><a href="{site.to("docs", l, ctx["_here"])}" lang="{l}" hreflang="{l}" data-lang="{l}" data-none>{inner}</a></li>')
    return f'<ul class="langs{" many" if len(out) > 5 else ""}" id="tk-langs">{"".join(out)}</ul>'


def nav(site, ctx, where, *_):
    """the menu's groups (site.json), each a button and its list; in the footer lists alone"""
    out = []
    for g in site.conf['menu']:
        items = []
        for i in g['items']:
            if i in site.conf['later'] and not site.exists(i, ctx['_lang']):
                items.append(f'<li><span class="later">{s(site, ctx, "nav." + i)} <i>{s(site, ctx, "ui.soon")}</i>'
                             + (f'<small>{s(site, ctx, "navs." + i)}</small>' if where != 'foot' else '') + '</span></li>')
                continue
            note = f'<small>{s(site, ctx, "navs." + i)}</small>' if where != 'foot' else ''
            items.append(f'<li><a {href(site, ctx, i)}>{s(site, ctx, "nav." + i)}{note}</a></li>')
        name = s(site, ctx, 'nav.' + g['id'])
        if where == 'foot':
            out.append(f'<div><h2>{name}</h2><ul>{"".join(items)}</ul></div>')
        else:
            on = ctx.get('_page') in g['items'] or site.pages.get(ctx.get('_page'), {}).get('under') in g['items'] or ctx.get('_tool') in g['items']
            out.append(f'<li class="grp{" on" if on else ""}"><button type="button" aria-expanded="false" aria-controls="tk-m-{g["id"]}">{name}{icon(site, ctx, "down")}</button>'
                       f'<ul id="tk-m-{g["id"]}">{"".join(items)}</ul></li>')
    return ''.join(out)


def mail(site, ctx, *_):
    m = site.conf.get('mail')
    return f'<li><a href="mailto:{m}">{s(site, ctx, "foot.contact")}</a></li>' if m else ''


def dg(site, ctx, name, *_):
    if not (DOCS / 'diagrams' / f'{name}.json').exists():
        site.notes.append(f'no diagram {name} yet')
        return ''
    return f'<div class="dgbox" tabindex="0">{diagram.svg(name, ctx["_lang"])}</div>'


def register(site):
    site.functions.update(icon=icon, s=s, sa=sa, href=href, screen=screen, panel=drawing, press=press, md=md, heads=heads, num=num,
                          ridge=ridge, headart=headart, langs=langs, nav=nav, mail=mail, dg=dg,
                          repo=lambda st, c, a, x: st.conf['repo'] + a, version=lambda st, c, a, x: st.version, pkg=lambda st, c, a, x: st.pkg)
    site.anchors = {}
