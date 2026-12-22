# SPDX-License-Identifier: MPL-2.0
"""The interactive parts. Each is whole without a script: a drawing and its list; the script (theme/widgets.js) lets a finger,
a mouse or the arrow keys move it. Words: content/LANG/widgets.json."""
import html
import json
import re

from .site import DOCS, load

T = {'S1': '#ff3d7f', 'S2': '#ff6a3d', 'S3': '#ffa62b', 'S4': '#f2cf1d', 'D1': '#33c862', 'D2': '#1ec4aa', 'D3': '#3d9bff', 'D4': '#9b6bff'}


def esc(t):
    return html.escape(str(t), quote=True)


def register(site):
    site.functions.update(morph=morph, macros=macros, song=songline, stepflow=steps, usbmap=usbmap, net=linknet, cctable=cctable)


def words(site, ctx, name):
    return site.words(ctx['_lang'], 'widgets')[name]


def heap(x, base, w, h, cls=''):
    """a terricon: its outline with two gullies"""
    return (f'<g class="{cls}"><path class="hb" d="M{x - w} {base}L{x - 8} {base - h + 5}Q{x} {base - h - 4} {x + 8} {base - h + 5}L{x + w} {base}Z"/>'
            f'<path class="hg" d="M{x - 4} {base - h + 16}L{x - w * .46:.0f} {base}M{x + 5} {base - h + 18}L{x + w * .3:.0f} {base}M{x + 1} {base - h + 30}L{x - w * .1:.0f} {base}"/></g>')


# what the example's two scenes hold: page, knob, A, B (0..100, but where the FM-1 shows otherwise), its shown words
SCENES = [('S2 FILTER', 'CUTOFF', 30, 85, ''), ('FX HALL', 'AMOUNT', 15, 70, ''), ('MIXER S3', 'VOL', 0, 90, ''), ('CHARACTER S1', 'DRIVE', 10, 60, '')]


def morph(site, ctx, args, *_):
    """the mine cart between scene A and scene B: one slider, four values"""
    w = words(site, ctx, 'morph')
    small = args == 'small'
    rows = ''.join(f'<li><span class="nm"><i>{esc(p)}</i><b class="scr">{esc(k)}</b></span><span class="lane"><i class="ab" style="left:{a}%"></i><i class="ab b" style="left:{b}%"></i><i class="now" data-a="{a}" data-b="{b}" style="left:{a}%"></i></span>'
                   f'<output data-a="{a}" data-b="{b}">{a}</output></li>' for p, k, a, b, _ in SCENES)
    art = (f'<svg viewBox="0 0 560 190" class="mine" aria-hidden="true">{heap(96, 150, 92, 108, "ha")}{heap(464, 150, 92, 108, "hb2")}<path class="rail" d="M60 156H500M60 164H500"/>'
           + ''.join(f'<path class="tie" d="M{x} 153v14"/>' for x in range(74, 500, 26)) +
           '<text x="96" y="30" class="ab">A</text><text x="464" y="30" class="ab">B</text>'
           '<g class="cart" style="--x:0"><path class="load" d="M-24 -26Q-14 -42 0 -36 14 -46 25 -26z"/><path class="tub" d="M-31 -27H31L23 -7H-23z"/><circle cx="-13" cy="-2" r="7"/><circle cx="13" cy="-2" r="7"/></g></svg>')
    return (f'<figure class="w-morph{" small" if small else ""}" data-w="morph">{art}'
            f'<label><span>{esc(w["label"])}</span><input type="range" min="0" max="100" value="0" aria-describedby="mw{ctx.setdefault("_n", 0)}"></label><ul class="vals">{rows}</ul>'
            f'<figcaption id="mw{ctx["_n"]}">{site.line(ctx, w["note"])}</figcaption></figure>')


def lines(site, ctx, t):
    return site.line(ctx, t)


def macros(site, ctx, *_):
    """LIVE's knobs K2..K4 and what a new FM-1 has on them (docs/data/params.json: live), the target's value as the knob goes"""
    w, live = words(site, ctx, 'macros'), load(DOCS / 'data' / 'params.json')['live']
    base = {'WARMTH': 40}                         # (MASTER's WARMTH as it comes; the others 0)
    out = []
    for k, name in (('K2', 'FILTER'), ('K3', 'SPACE'), ('K4', 'HEAT')):
        two = name == 'FILTER'
        rows = ''
        for r in live['routes_of_a_new_fm1']:
            if r['macro'] == name:
                b, d = base.get(r['target'], 0), r['depth']
                rows += (f'<li><span class="nm"><b class="scr">{esc(r["target"])}</b><i>{esc(w["depth"].replace("{n}", f"+{d}"))}</i></span><span class="lane{" mid" if two else ""}"><i class="now"></i></span><output data-base="{b}" data-depth="{d}"></output></li>')
        out.append(f'<div class="mac"><label><span><kbd class="knob">{k}</kbd> {name}</span><input type="range" min="{-50 if two else 0}" max="{50 if two else 100}" value="0" data-two="{int(two)}"></label><ul class="vals">{rows}</ul></div>')
    return f'<figure class="w-mac" data-w="macros" role="group" aria-label="{esc(w["label"])}">{"".join(out)}<figcaption>{lines(site, ctx, w["note"])}</figcaption></figure>'


#        part  pattern times  tracks resting
SONG = [(0, 1, 2, 'S1 S3 S4 D2 D4'), (1, 1, 4, 'S3 S4 D2'), (2, 2, 4, ''), (3, 3, 2, 'D1 D2 D3 S2'), (4, 2, 8, ''), (5, 1, 2, 'S1 S3 D2 D4')]


def songline(site, ctx, *_):
    """a song of six rows: eight lanes over time, a slider for the place in it, the same as a table"""
    w = words(site, ctx, 'song')
    bars = sum(n for _, _, n, _ in SONG)
    cols = ' '.join(f'{n}fr' for _, _, n, _ in SONG)
    blocks = ''.join(f'<div class="blk p{p}" data-n="{n}"><b>P{p}</b><small>X{n}</small>' + ''.join(f'<i class="{t.lower()}{" off" if t in m.split() else ""}"></i>' for t in T) + f'<span>{esc(w["parts"][a])}</span></div>' for a, p, n, m in SONG)
    data = [[p, n, m.split()] for _, p, n, m in SONG]
    rows = ''.join(f'<tr><td>{i}</td><td>{esc(w["parts"][a])}</td><td><span class="scr">P{p}</span></td><td><span class="scr">X{n}</span></td><td>{" ".join(f"<kbd class={chr(34)}trk {t.lower()}{chr(34)}>{t}</kbd>" for t in m.split()) or esc(w["none"])}</td></tr>' for i, (a, p, n, m) in enumerate(SONG, 1))
    say = {k: w[k] for k in ('said', 'muted', 'all', 'play', 'stop')}
    return (f'<figure class="w-song" data-w="song" data-song="{esc(json.dumps(data))}" data-say="{esc(json.dumps(say, ensure_ascii=False))}"><div class="songbox"><div class="lanes" style="grid-template-columns:{cols}" aria-hidden="true">{blocks}<em></em></div></div>'
            f'<div class="ctl"><button type="button" class="btn small" aria-pressed="false">{esc(w["play"])}</button><label><span>{esc(w["label"])}</span><input type="range" min="1" max="{bars}" value="1"></label></div><p class="said" role="status"></p>'
            f'<figcaption>{lines(site, ctx, w["note"])}</figcaption><details><summary>{esc(w["list"])}</summary><div><div class="tablebox" tabindex="0" role="group" aria-label="{esc(w["list"])}"><table><thead><tr><th>{esc(w["row"])}</th><th>{esc(w["part"])}</th><th>{esc(w["pattern"])}</th><th>{esc(w["times"])}</th><th>{esc(w["mutes"])}</th></tr></thead><tbody>{rows}</tbody></table></div></div></details></figure>')


def steps(site, ctx, *_):
    """sixteen steps of a bass track: the one pressed, taken through what the sequencer asks of it"""
    w = words(site, ctx, 'step')
    keys = ('time', 'cond', 'sound', 'rat', 'note')
    said, cells, items = {}, '', ''
    for i in range(1, 17):
        s = w['s'].get(str(i))
        cls = ' '.join(['on'] * bool(s and i != 13) + ['lk'] * bool(s and 'sound' in s) + ['cd'] * bool(s and 'cond' in s) + ['rt'] * bool(s and 'rat' in s) + ['mv'] * bool(s and 'time' in s))
        cells += f'<button type="button" class="{cls}" data-i="{i}" aria-pressed="false" aria-label="{esc(w["step"])} {i}"><i></i><span>{i}</span></button>'
        if s:
            said[i] = [[lines(site, ctx, s.get(k) or w['plain'][k]), k in s] for k in keys]
            items += f'<li><b>{esc(w["step"])} {i}.</b> ' + '. '.join(f'{esc(w["names"][k])}: {lines(site, ctx, s.get(k) or w["plain"][k])}' for k in keys if k in s) + '.</li>'
    flow = ''.join(f'<li><b>{esc(w["names"][k])}</b><span></span></li>' for k in keys)
    return (f'<figure class="w-step" data-w="step" data-s="{esc(json.dumps(said, ensure_ascii=False))}" data-off="{esc(w["off"])}" data-run="{esc(w["run"])}" data-stop="{esc(w["stop"])}"><p class="wl">{esc(w["label"])}</p><div class="cellsx" role="group" aria-label="{esc(w["label"])}">{cells}</div>'
            f'<div class="flow" aria-live="polite"><p class="offsay" hidden>{esc(w["off"])}</p><ol>{flow}</ol></div><p class="acts"><button type="button" class="btn small run" aria-pressed="false">{esc(w["run"])}</button></p><figcaption>{lines(site, ctx, w["note"])}</figcaption>'
            f'<details><summary>{esc(w["list"])}</summary><div><ul class="plain">{items}</ul></div></details></figure>')


def usbmap(site, ctx, *_):
    """the cable's ten channels to the computer and two back"""
    w = words(site, ctx, 'usb')
    rows = [('mix', w['mix'], w['in'].replace('{n}', '1–2'), w['d_mix'], '#f3e4c6')] + [(t, t, w['in'].replace('{n}', str(i)), w['d_trk'].replace('{t}', f'[[{t}]]'), c) for i, (t, c) in enumerate(T.items(), 3)] + [('back', w['spk'], w['out'], w['d_back'], '#ffab2e')]
    btn = ''.join(f'<li><button type="button" data-i="{i}" aria-pressed="{"true" if i == "mix" else "false"}" style="--c:{c}"{" class=back" if i == "back" else ""}><b>{esc(a)}</b><i aria-hidden="true"></i><span>{esc(b)}</span></button></li>' for i, a, b, _, c in rows)
    txt = ''.join(f'<p data-i="{i}"{"" if i == "mix" else " hidden"}>{lines(site, ctx, d)}</p>' for i, _, _, d, _ in rows)
    tr = ''.join(f'<tr><td>{esc(b)}</td><td>{esc(a)}</td><td>{lines(site, ctx, d)}</td></tr>' for _, a, b, d, _ in rows)
    return (f'<figure class="w-usb" data-w="pick"><p class="wl">{esc(w["label"])}</p><div class="ends" aria-hidden="true"><b>{esc(w["fm1"])}</b><b>{esc(w["daw"])}</b></div><ul class="wires" role="group" aria-label="{esc(w["label"])}">{btn}</ul><div class="told" aria-live="polite">{txt}</div>'
            f'<details><summary>{esc(w["list"])}</summary><div><div class="tablebox" tabindex="0" role="group" aria-label="{esc(w["list"])}"><table><thead><tr><th>{esc(w["ch"])}</th><th></th><th>{esc(w["what"])}</th></tr></thead><tbody>{tr}</tbody></table></div></div></details></figure>')


DEV = {'fm1': '<rect x="-62" y="-40" width="124" height="80" rx="9"/><rect class="scrn" x="-18" y="-32" width="32" height="32" rx="3"/><path d="M-50 -26h.1M-34 -26h.1M-50 -10h.1M-34 -10h.1M24 -26h.1M34 -26h.1M44 -26h.1M54 -26h.1" class="dots"/><path d="M-50 12v18M-38 12v18M-26 12v18M-14 12v18M-2 12v18M10 12v18M22 12v18M34 12v18M46 12v18" class="keys"/>',
       'pc': '<rect x="-54" y="-42" width="108" height="66" rx="6"/><rect class="scrn" x="-47" y="-35" width="94" height="52" rx="2"/><path d="M-72 34H72L62 24H-62z"/>',
       'phone': '<rect x="-20" y="-40" width="40" height="80" rx="8"/><rect class="scrn" x="-15" y="-31" width="30" height="58" rx="2"/><path d="M-4 33h8"/>',
       'router': '<rect x="-46" y="2" width="92" height="28" rx="7"/><path d="M-32 2v-34M32 2v-34M-30 16h.1M-18 16h.1M-6 16h.1"/>'}


def dev(kind, x, y, name):
    return f'<g transform="translate({x} {y})" class="dv">{DEV[kind]}<circle class="led" cx="0" cy="-60" r="9"/><text y="66">{esc(name)}</text></g>'


def wire(d, cls, i):
    """a line of the network; a dot runs along it on every beat (never on the sound's: that is a stream)"""
    dots = f'<circle class="dot" r="7"><animateMotion dur="2s" repeatCount="indefinite" keyPoints="0;1;1" keyTimes="0;.42;1" calcMode="linear" path="{d}"/></circle><circle class="dot" r="7"><animateMotion dur="2s" repeatCount="indefinite" begin="-1s" keyPoints="1;0;0" keyTimes="0;.42;1" calcMode="linear" path="{d}"/></circle>' if cls == 'net' else ''
    return f'<path class="{cls}" d="{d}"/>{dots}'


def linknet(site, ctx, *_):
    """Link's three ways: each a drawing with the beat going round it and the sound, where there is any, on a line of its own"""
    w = words(site, ctx, 'net')
    draw = [
        wire('M210 150H550', 'net', 0) + '<path class="snd" d="M210 176H550"/>' + f'<text class="ln" x="380" y="132">{esc(w["link_l"])}</text><text class="ls" x="380" y="204">{esc(w["usb_l"])}</text>' + dev('fm1', 130, 160, 'FM-1') + dev('pc', 630, 160, w['pc']),
        wire('M200 230Q250 120 330 96', 'net', 0) + wire('M560 230Q510 120 430 96', 'net', 1) + wire('M380 210V120', 'net', 2) + f'<text class="ln" x="380" y="24">{esc(w["link_l"])}</text>' + dev('router', 380, 82, '').replace('<circle class="led" cx="0" cy="-60" r="9"/>', '') + f'<text x="470" y="72" class="st">{esc(w["router"])}</text>'
        + dev('fm1', 130, 250, 'FM-1') + dev('phone', 380, 260, w['phone']) + dev('pc', 630, 250, w['pc']),
        '<ellipse class="air" cx="380" cy="150" rx="350" ry="136"/>' + wire('M318 150H190', 'net', 0) + wire('M442 150H560', 'net', 1) + wire('M400 194Q440 224 470 232', 'net', 2) + f'<text class="ln" x="380" y="44">{esc(w["own"])}</text>' + dev('fm1', 380, 150, 'FM-1') + dev('phone', 150, 150, w['phone']) + dev('pc', 630, 150, w['pc']).replace('scale(1)', '') ]
    draw[2] = ('<ellipse class="air" cx="380" cy="160" rx="366" ry="146"/>' + wire('M312 150H196', 'net', 0) + wire('M448 150H548', 'net', 1) + f'<text class="ln" x="380" y="52">{esc(w["own"])}</text>' + dev('fm1', 380, 160, 'FM-1') + dev('phone', 160, 160, w['phone']) + dev('fm1', 616, 160, w['fm2']))
    tabs = ''.join(f'<button type="button" role="tab" id="ln-t{i}" aria-controls="ln-p{i}" aria-selected="{"true" if not i else "false"}"{"" if not i else " tabindex=-1"}>{esc(s["n"])}</button>' for i, s in enumerate(w['s']))
    pan = ''.join(f'<div role="tabpanel" id="ln-p{i}" aria-labelledby="ln-t{i}" class="pan"><svg viewBox="{("56 64 648 196", "56 0 648 340", "0 0 760 320")[i]}" aria-hidden="true">{draw[i]}</svg><div><h3>{lines(site, ctx, s["h"])}</h3><p>{lines(site, ctx, s["t"])}</p><p>{lines(site, ctx, s["k"])}</p></div></div>' for i, s in enumerate(w['s']))
    return (f'<figure class="w-net" data-w="net"><div class="tabs" role="tablist" aria-label="{esc(w["label"])}">{tabs}</div>{pan}<div class="beat"><span class="beats" aria-hidden="true"><i></i><i></i><i></i><i></i></span><span>{esc(w["beat"])}</span><button type="button" class="btn small" data-stop="{esc(w["stop"])}" data-go="{esc(w["go"])}">{esc(w["stop"])}</button></div></figure>')


def cctable(site, ctx, *_):
    """the control changes that come in: docs/data/midi.json with the words of docs/content/words/midi.json"""
    from .parts import tidy
    from .site import SiteBlocks
    b = SiteBlocks(site, ctx['_lang'], ctx['_here'])
    b.line = lambda t: site.line(ctx, t)
    h = tidy(b.b_cc())
    site.notes += [f'the CC table, {ctx["_lang"]}: no {m}' for m in b.missing]
    return h
