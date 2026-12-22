#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
"""What the Sound Demos page knows of the pieces, and its sounds. Both need the simulator (TERYKONS_HOST, see docs/tools/patternfile.py)
and ffmpeg:

    pieces.py facts [--final]     renders the pieces named in content/pieces.json's "show" (terykons/music/STYLE/*.py, by studio.py) into
                                  audio/ID.mp3 and writes to content/pieces.json what they are: tempo, length, engines, what the
                                  sequencer does, the effect's and the master's settings, the loudness, the shape of the wave
    pieces.py compare             the comparisons ("the same with and without"), brought to the same loudness: audio/cmp-*.mp3; a
                                  quarter of a minute

The page says "working versions" and the front page keeps the old demos until facts is run with --final."""
import argparse
import array
import json
import subprocess
import sys
import tempfile
import wave
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

HERE = Path(__file__).resolve().parent
MUSIC = HERE.parent / 'music'
FILE = HERE / 'content' / 'pieces.json'
AUDIO = HERE / 'audio'
sys.path.insert(0, str(MUSIC))
import studio                           # noqa: E402

BINS = 240
LOUD = -17.0                            # LUFS: what every sound of a comparison is brought to (down, never up over its peak)


def shape(wav):
    """BINS heights 0..99 of a 16 bit wav: the loudest sample of each part"""
    with wave.open(str(wav)) as w:
        a = array.array('h', w.readframes(w.getnframes()))
        ch = w.getnchannels()
    n = len(a) // ch // BINS * ch
    tops = [max(max(p), -min(p)) for p in (a[i * n:(i + 1) * n] for i in range(BINS))]
    top = max(tops) or 1
    return [round(99 * t / top) for t in tops]


def sequencer(piece):
    """what is used, counted: steps with a condition, off the grid, repeated; locks; slides; tracks of another length or speed"""
    n = dict(locks=0, cond=0, fill=0, micro=0, ratchet=0, slide=0, sounds=0)
    shapes, ducked, chords = set(), {}, 0
    for p in piece.patterns.values():
        n['locks'] = max(n['locks'], len(p.locks))
        n['sounds'] = max(n['sounds'], len({v for (t, s, k), v in p.locks.items() if k == 'sound'}))
        for t in p.tracks:
            if t.on():
                shapes.add((t.length, t.speed))
            if t.sidechain['source'] and t.sidechain['depth'] and t.on():
                ducked[t.name] = t.sidechain['source']
            for s in t.on():
                c = str(s.cond or '')
                n['cond'] += c not in ('', 'ALWAYS', '100%', 'None')
                n['fill'] += 'FILL' in c
                n['micro'] += bool(s.micro)
                n['ratchet'] += (s.ratchet or 1) > 1
                n['slide'] += bool(s.slide)
    return {**n, 'shapes': len(shapes), 'ducked': ducked}


def mp3(wav, to, extra=(), af='anull'):
    subprocess.run(['ffmpeg', '-v', 'error', '-y', *extra, '-i', str(wav), '-af', af, '-c:a', 'libmp3lame', '-q:a', '3', '-map_metadata', '-1', str(to)], check=True)


def facts(o):
    d = json.loads(FILE.read_text(encoding='utf-8'))
    AUDIO.mkdir(exist_ok=True)

    def one(f):
        p = studio.load(MUSIC / f)
        with tempfile.TemporaryDirectory() as tmp:
            j = studio.render(p, tmp, fast=True)
            wav = Path(tmp) / f'{p.name}.wav'
            mp3(wav, AUDIO / f'{p.name}.mp3')
            tops = shape(wav)
        q = p.patterns[min(p.patterns)]
        said = str(q.fx)                        # (its names: 1/8., CLEAN TAPE)
        fx = {**q.fx.__dict__, 'echo_time': said.split("echo_time='")[1].split("'")[0], 'quality': said.split("quality='")[1].split("'")[0]}
        return dict(id=p.name, file=f, style=p.style, title=p.title, song=bool(p.song), bpm=round(q.bpm), swing=q.swing, seconds=round(j['seconds'], 1), bars=round(j['bars']),
                    patterns=len(p.patterns), engines=p.engines(), seq=sequencer(p), fx=fx, master=dict(p.master.__dict__), lufs=j['mix']['lufs_i'], wave=tops)

    with ThreadPoolExecutor(3) as pool:
        d['pieces'] = list(pool.map(one, d['show']))
    d['test'] = not o.final
    for p in d['pieces']:
        print(f"{p['id']:16} {p['lufs']:6.1f} LUFS, {(AUDIO / (p['id'] + '.mp3')).stat().st_size // 1024} KB, {p['seq']}")
    write(d)


def write(d):
    FILE.write_text('{\n' + ',\n'.join(f' {json.dumps(k)}: ' + (json.dumps(v, ensure_ascii=False) if not isinstance(v, list) or not v or isinstance(v[0], str) else
                    '[\n' + ',\n'.join('  ' + json.dumps(x, ensure_ascii=False) for x in v) + ']') for k, v in d.items()) + '\n}\n', encoding='utf-8')


# ------------------------------------------------------------------------------------------- the comparisons
def only(p, *tracks):
    for t in p.tracks:
        if t.name not in tracks:
            t.clear()
    return p


def acid(kind=None, drive=None, dtype=None):
    """the acid demo's line by itself (with its kick), its filter or its drive another"""
    z = studio.load(MUSIC / 'acid-techno/a.py')
    p = only(z.patterns[1], 'S1', 'D1') if kind is None else only(z.patterns[1], 'S1')
    s = p.own.sounds[0]
    p.fx = studio.Fx(hall=0, echo=0)
    p.tracks[0].sidechain = {'source': None}
    for k in [k for k in p.locks if k[2] in ('flt_type',)]:
        del p.locks[k]
    if kind:
        t = ('LP', 'BP', 'HP', 'LADDER', 'ACID', 'DIRTY').index(kind)
        s.flt[2], s.chr[9] = (t, 0) if t < 3 else (0, t - 2)
    if drive is not None:
        s.chr[0] = drive
    if dtype is not None:
        s.chr[1] = dtype
    z.master = studio.Master()
    return z


def club(fx=None, duck=True, **master):
    z = studio.load(MUSIC / 'club/a.py')
    p = z.patterns[1]
    if fx is not None:
        p.fx = fx
    if not duck:
        for t in p.tracks:
            t.sidechain = {'source': None}
    z.master = studio.Master(**{**z.master.__dict__, **master})
    return z


def dub(wet):
    z = studio.load(MUSIC / 'electro/a.py')
    if not wet:
        z.patterns[1].fx = studio.Fx(hall=0, echo=0)
    return z


def fm(index):
    """a bass of one engine: FM 2-OP, only its INDEX another"""
    p = studio.Pattern(bpm=120, fx=studio.Fx(hall=0, echo=0))
    studio.own(p, {'S1': studio.synth('FM 2-OP', timbre=index, morph=50, harm=28, attack=0, decay=44, sustain=40, release=8, cutoff=100)}, {'S1': (100, 0, 50)})
    p['S1'].line('0..0..7.0.C...A.' '0..0..7.3...5...', root='C2', vel=110)
    return studio.Piece('CMP', 'FM', 'FM', {1: p}, studio.Master(), bars=4)


FLAT = dict(low=0, mid=0, high=0)
PAIRS = {
    'wet': (4, {'dry': lambda: dub(0), 'wet': lambda: dub(1)}),
    'sidechain': (4, {'off': lambda: club(duck=False), 'on': lambda: club()}),
    'glue': (4, {'off': lambda: club(glue=0), 'on': lambda: club(glue=60, attack=61, release=100, mix=100)}),
    'eq': (4, {'before': lambda: club(**FLAT), 'after': lambda: club(low=2, mid=-4, high=2, freq=22)}),
    'drive': (4, {'clean': lambda: acid(drive=0), 'tube': lambda: acid(drive=60, dtype=studio.TUBE), 'dirty': lambda: acid(drive=80, dtype=studio.DIRTY)}),
    'filter': (4, {'lp': lambda: acid('LP'), 'ladder': lambda: acid('LADDER'), 'acid': lambda: acid('ACID'), 'dirty': lambda: acid('DIRTY')}),
    'fm': (4, {'i0': lambda: fm(0), 'i40': lambda: fm(40), 'i80': lambda: fm(80)}),
}


def compare(o):
    AUDIO.mkdir(exist_ok=True)
    d = json.loads(FILE.read_text(encoding='utf-8'))
    with tempfile.TemporaryDirectory() as tmp:
        tmp = Path(tmp)

        def one(x):
            name, side, make, bars = x
            z = make()
            z.style, z.variant, z.bars, z.tail = 'cmp', f'{name}-{side}', bars, .4
            j = studio.render(z, tmp / f'{name}-{side}')
            return x, tmp / f'{name}-{side}' / f'{z.name}.wav', j['mix'], bars * 240 / z.patterns[min(z.patterns)].bpm

        jobs = [(n, s, m, bars) for n, (bars, sides) in PAIRS.items() for s, m in sides.items()]
        with ThreadPoolExecutor(3) as pool:
            done = list(pool.map(one, jobs))
        bar = 240 / 126

        def cut(name, side, src, at, sec):
            to = tmp / f'{name}-{side}.wav'
            subprocess.run(['ffmpeg', '-v', 'error', '-y', '-ss', f'{at:.4f}', '-t', f'{sec:.4f}', '-i', str(src), '-c:a', 'pcm_s16le', str(to)], check=True)
            done.append(((name, side, None, 0), to, studio.measure(to), sec))

        for side, f, at in (('loop', 'club/a.py', 0), ('song', 'club/song.py', 40 * bar)):
            z = studio.load(MUSIC / f)
            studio.render(z, tmp / side, fast=True)
            cut('song', side, tmp / side / f'{z.name}.wav', at, 30.4)
        # what live_play.py played on the LIVE page: its bars 1..4 are scene A, 9..16 the cart's way, 17..20 scene B
        live = MUSIC / 'out' / 'club-live.wav'
        if live.exists():
            for side, at, sec in (('a', 0, 4), ('b', 16, 4), ('ride', 8, 8)):
                cut('morph', side, live, at * bar, sec * bar)
        else:
            print('no terykons/music/out/club-live.wav (music/live_play.py play): the comparison of LIVE stays as it was')
        out = {}
        for (name, side, *_), wav, m, sec in done:
            level = min([LOUD] + [q['lufs_i'] for (n, *_), _, q, _ in done if n == name])
            gain = level - m['lufs_i']
            to = AUDIO / f'cmp-{name}-{side}.mp3'
            mp3(wav, to, ('-t', f'{sec:.3f}'), f'pan=stereo|c0=c0|c1=c1,volume={gain:.2f}dB,afade=t=out:st={sec - .05:.3f}:d=0.05')
            out.setdefault(name, []).append(dict(side=side, file=to.name, seconds=round(sec, 2), gain=round(gain, 1)))
            print(f'{name:10} {side:7} {m["lufs_i"]:6.1f} LUFS, {gain:+.1f} dB, {to.stat().st_size // 1024} KB')
    was = {c['id']: c['sides'] for c in d.get('compare', [])}
    order = ['wet', 'sidechain', 'glue', 'eq', 'drive', 'filter', 'fm', 'morph', 'song']
    d['compare'] = [dict(id=k, sides=v) for k in order if (v := out.get(k) or was.get(k))]
    write(d)


def main():
    a = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    a.add_argument('what', choices=['facts', 'compare'])
    a.add_argument('--final', action='store_true')
    o = a.parse_args()
    {'facts': facts, 'compare': compare}[o.what](o)


if __name__ == '__main__':
    main()
