#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
"""What the Sound Demos page knows of the pieces, and its sounds. Both need the simulator (TERYKONS_HOST, see docs/tools/patternfile.py)
and ffmpeg:

    pieces.py facts [--test]      plays the styles of terykons/music/factory.json, each one's demo and its whole song, into audio/ID.mp3 and
                                  audio/ID-song.mp3, and writes to content/pieces.json what they are: tempo, length, engines, what the
                                  sequencer does, the effect's and the master's settings, the loudness, the shape of the wave
    pieces.py notes               what the FM-1 sends over MIDI while each song plays, for the stage (stage/): stage/notes/ID.json
    pieces.py compare             the comparisons ("the same with and without"), brought to the same loudness: audio/cmp-*.mp3; the
                                  demos of 1.6 beside the present ones need terykons/music/out-1/STYLE-orig.wav (else they stay)

Under a minute each. What no page asks for goes out of audio/. With --test the page says "working versions" and publish.sh refuses."""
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
import pack                             # noqa: E402
import studio                           # noqa: E402
import patternfile                      # noqa: E402  (docs/tools, as studio finds it)

BINS = 240
BARS = {'TECHNO': 24, 'AMBIENT': 24, 'DUB TECHNO': 24}         # how long a demo goes before it is all heard (else 16): the composers' notes.md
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
            n['slide'] += sum(bool(s.slide) for s in t.step[:t.length])            # (a lock on a step without a note slides too)
            for s in t.on():
                c = str(s.cond or '')
                n['cond'] += c not in ('', 'ALWAYS', '100%', 'None')
                n['fill'] += 'FILL' in c
                n['micro'] += bool(s.micro)
                n['ratchet'] += (s.ratchet or 1) > 1
    return {**n, 'shapes': len(shapes), 'ducked': ducked}


def mp3(wav, to, extra=(), af='anull', q=3):
    subprocess.run(['ffmpeg', '-v', 'error', '-y', *extra, '-i', str(wav), '-af', af, '-c:a', 'libmp3lame', '-q:a', str(q), '-map_metadata', '-1', str(to)], check=True)


def ident(style):
    return style.lower().replace(' ', '-')


def factory():
    """{style: (its demo by itself, its song)}, as the image has them; made anew at every call: whoever asks may change them"""
    all_ = pack.factory()
    for _, _, song, _ in all_:
        for p in song.patterns.values():
            p.own.master = None                 # (render() turns the FX pages' knobs to it instead)
    return {name: (studio.Piece(name, 'DEMO', title, {1: song.patterns[demo]}, song.master, bars=BARS.get(name, 16)), song) for name, title, song, demo in all_}


def facts(o):
    d = json.loads(FILE.read_text(encoding='utf-8'))
    AUDIO.mkdir(exist_ok=True)

    def one(x):
        z, name, q = x
        with tempfile.TemporaryDirectory() as tmp:
            j = studio.render(z, tmp, fast=True)
            wav = Path(tmp) / f'{z.name}.wav'
            mp3(wav, AUDIO / f'{name}.mp3', q=q)
            return dict(file=f'{name}.mp3', seconds=round(j['seconds'], 1), bars=round(j['bars']), lufs=j['mix']['lufs_i'], wave=shape(wav))

    all_ = factory()
    with ThreadPoolExecutor(4) as pool:
        told = list(pool.map(one, [y for name, (demo, song) in all_.items() for y in ((demo, ident(name), 4), (song, ident(name) + '-song', 5))]))
    d['pieces'] = []
    for n, (name, (demo, song)) in enumerate(all_.items()):
        q = demo.patterns[1]
        said = str(q.fx)                        # (its names: 1/8., CLEAN TAPE)
        fx = {**q.fx.__dict__, 'echo_time': said.split("echo_time='")[1].split("'")[0], 'quality': said.split("quality='")[1].split("'")[0]}
        d['pieces'].append(dict(id=ident(name), style=name, title=demo.title, place=n + 1, bpm=round(q.bpm), swing=q.swing, engines=song.engines(), seq=sequencer(demo), fx=fx,
                                master=dict(song.master.__dict__), demo=told[2 * n], song={**told[2 * n + 1], 'patterns': len(song.patterns), 'rows': len(song.song.rows)}))
    d.pop('show', None)
    d['test'] = o.test
    for p in d['pieces']:
        print(f"{p['id']:12} " + ', '.join(f"{k} {p[k]['seconds']:.0f} s {p[k]['lufs']:.1f} LUFS {(AUDIO / p[k]['file']).stat().st_size // 1024} KB" for k in ('demo', 'song')))
    write(d)


def write(d):
    FILE.write_text('{\n' + ',\n'.join(f' {json.dumps(k)}: ' + (json.dumps(v, ensure_ascii=False) if not isinstance(v, list) or not v or isinstance(v[0], str) else
                    '[\n' + ',\n'.join('  ' + json.dumps(x, ensure_ascii=False) for x in v) + ']') for k, v in d.items()) + '\n}\n', encoding='utf-8')
    asked = {x['file'] for p in d['pieces'] for x in (p['demo'], p['song'])} | {s['file'] for c in d.get('compare', []) for s in c['sides']}
    for f in AUDIO.glob('*.mp3'):
        if f.name not in asked:
            f.unlink()
            print('gone:', f.name)


# ------------------------------------------------------------------------------------------- the notes, for the stage
PRESS = 3                               # ms from a note on MIDI to its sound in the recording (measured on the kicks and hats of three demos)


def notes(o):
    """stage/notes/ID.json: what the FM-1 sends over MIDI while the song of audio/ID-song.mp3 plays, as the simulator logs it: [ms into the sound,
    track 0..7, note, velocity, ms it is held], and the bars' length. The sound itself is not made again"""
    to = HERE / 'stage' / 'notes'
    to.mkdir(parents=True, exist_ok=True)

    def one(x):
        name, song = x
        with tempfile.TemporaryDirectory() as tmp:
            studio.render(song, tmp, fast=True)
            log = (Path(tmp) / 'midi_out.txt').read_text().splitlines()
        rows = [(int(l.split(' ms: ')[0]), *(int(v, 16) for v in l.split(' ms: ')[1].split()[:3])) for l in log if ' ms: ' in l]
        start = next(r[0] for r in rows if r[1] == 0xFA) - PRESS          # (the recording begins as PLAY is pressed)
        out, on = [], {}
        for ms, st, a, b in rows:
            t, kind = st & 15, st & 0xF0
            if st < 0xF0 and t < 8 and kind in (0x80, 0x90) and ms >= start:
                if (t, a) in on:                # (its end, or struck again before it)
                    e = on.pop((t, a))
                    e[4] = ms - start - e[0]
                if kind == 0x90 and b:
                    on[t, a] = e = [ms - start, t, a, b, 200]
                    out.append(e)
        bpm = song.patterns[song.song.rows[0].pattern].bpm
        (to / f'{ident(name)}.json').write_text(json.dumps(dict(id=ident(name), style=name, title=song.title, bpm=bpm, file=f'{ident(name)}-song.mp3', notes=out), separators=(',', ':')) + '\n')
        return f'{ident(name):12} {bpm} BPM, {len(out)} notes, tracks ' + ' '.join(str(sum(e[1] == t for e in out)) for t in range(8)) + f', to {out[-1][0] / 1000:.1f} s'

    with ThreadPoolExecutor(4) as pool:
        for l in pool.map(one, [(name, song) for name, (_, song) in factory().items()]):
            print(l)


# ------------------------------------------------------------------------------------------- the comparisons
def only(p, *tracks):
    for t in p.tracks:
        if t.name not in tracks:
            t.clear()
    return p


def acid(kind=None, drive=None, dtype=None):
    """the acid demo's line by itself (with its kick), its filter or its drive another"""
    z = factory()['ACID TECHNO'][0]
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


def demo(style, fx=None, duck=True, **master):
    z = factory()[style][0]
    p = z.patterns[1]
    if fx is not None:
        p.fx = fx
    if not duck:
        for t in p.tracks:
            t.sidechain = {'source': None}
    z.master = studio.Master(**{**z.master.__dict__, **master})
    return z


DRY = studio.Fx(hall=0, echo=0)


def fm(index):
    """a bass of one engine: FM 2-OP, only its INDEX another"""
    p = studio.Pattern(bpm=120, fx=studio.Fx(hall=0, echo=0))
    studio.own(p, {'S1': studio.synth('FM 2-OP', timbre=index, morph=50, harm=28, attack=0, decay=44, sustain=40, release=8, cutoff=100)}, {'S1': (100, 0, 50)})
    p['S1'].line('0..0..7.0.C...A.' '0..0..7.3...5...', root='C2', vel=110)
    return studio.Piece('CMP', 'FM', 'FM', {1: p}, studio.Master(), bars=4)


FLAT = dict(low=0, mid=0, high=0)
PAIRS = {
    'wet': (8, {'dry': lambda: demo('DUB TECHNO', DRY), 'wet': lambda: demo('DUB TECHNO')}),
    'sidechain': (4, {'off': lambda: demo('HARD TECHNO', duck=False), 'on': lambda: demo('HARD TECHNO')}),
    'glue': (4, {'off': lambda: demo('TECHNO', glue=0), 'on': lambda: demo('TECHNO', glue=60, attack=61, release=100, mix=100)}),
    'eq': (4, {'before': lambda: demo('TECHNO', **FLAT), 'after': lambda: demo('TECHNO', low=2, mid=-4, high=2, freq=22)}),
    'drive': (4, {'clean': lambda: acid(drive=0), 'tube': lambda: acid(drive=60, dtype=studio.TUBE), 'dirty': lambda: acid(drive=80, dtype=studio.DIRTY)}),
    'filter': (4, {'lp': lambda: acid('LP'), 'ladder': lambda: acid('LADDER'), 'acid': lambda: acid('ACID'), 'dirty': lambda: acid('DIRTY')}),
    'fm': (4, {'i0': lambda: fm(0), 'i40': lambda: fm(40), 'i80': lambda: fm(80)}),
}
SINCE = {'AMBIENT': (82, 10, 16, 8), 'ELECTRO': (126, 8, 0, 8), 'HARD TECHNO': (152, 8, 0, 8), 'ACID TECHNO': (134, 8, 0, 8)}     # 1.6's tempo, how many bars; the present one from which bar, how many
ORDER = ['wet', 'sidechain', 'glue', 'eq', 'drive', 'filter', 'fm', 'live', 'song'] + ['was-' + ident(s) for s in SINCE]


# LIVE played over ACID TECHNO (HOME and white 5): how many bars, and what is done at which beat of them
PLAYED = {'plain': (4, []),
          'cuts': (4, [(6, 'key w8 down 100'), (7.98, 'key w8 up'), (14, 'key w12 down 100'), (14.98, 'key w13 down 100'), (15, 'key w12 up'), (15.98, 'key w13 up')]),
          'break': (8, [(6, 'key w15 down 100'), (7.9, 'tap OCT-'), (7.98, 'key w15 up'), *[(8.5 + i / 2, 'turn K2 3 8') for i in range(10)], (15, 'key w13 down 100'), (15.94, 'tap OCT+'), (15.98, 'key w13 up')])}


def played_live(tmp, side):
    """one of them through the simulator: its mix as a WAV, and its length"""
    bars, does = PLAYED[side]
    beat = 60000 / next(p['bpm'] for p in json.loads(FILE.read_text(encoding='utf-8'))['pieces'] if p['style'] == 'ACID TECHNO')
    s = ['demos_new 1', 'power', 'wait 1500', 'press HOME', 'wait 40', 'tapkey w4 100', 'wait 40', 'release HOME', 'wait 1500', 'press HOME', 'wait 40', 'tap SEL', 'wait 40', 'release HOME', 'wait 600',
         'expect page 33', f'expect bpm {60000 / beat:.0f}', 'usbwav take.wav', 'press PLAY', 'wait 60', 'release PLAY']
    clock = 60
    for at, do in does + [(bars * 4, '')]:
        s.append(f'wait {max(1, round(at * beat) - clock)}')
        clock = max(clock + 1, round(at * beat))
        w = do.split()
        s += [do] if do else []
        clock += {'tap': 30, 'turn': abs(int(w[2])) * int(w[3]) if w[:1] == ['turn'] else 0}.get(w[0], 0) if w else 0
    out = tmp / f'live-{side}'
    out.mkdir()
    (out / 'go.txt').write_text('\n'.join(s + ['usbwavstop']) + '\n')
    r = subprocess.run([patternfile.host(), str(out / 'go.txt'), str(out)], capture_output=True, text=True)
    if r.returncode or not (out / 'take.wav').exists():
        raise SystemExit(f'live, {side}: {r.stdout[-600:]}{r.stderr[-600:]}')
    subprocess.run(['ffmpeg', '-v', 'error', '-y', '-i', str(out / 'take.wav'), '-af', 'pan=stereo|c0=c0|c1=c1', '-c:a', 'pcm_s16le', str(out / 'mix.wav')], check=True)
    return out / 'mix.wav', bars * 4 * beat / 1000


def compare(o):
    AUDIO.mkdir(exist_ok=True)
    d = json.loads(FILE.read_text(encoding='utf-8'))
    with tempfile.TemporaryDirectory() as tmp:
        tmp = Path(tmp)

        def one(x):
            name, side, z, bars = x
            z.style, z.variant, z.bars, z.tail = 'cmp', f'{name}-{side}', bars, .4
            j = studio.render(z, tmp / f'{name}-{side}')
            return x, tmp / f'{name}-{side}' / f'{z.name}.wav', j['mix'], bars * 240 / z.patterns[min(z.patterns)].bpm

        jobs = [(n, s, m(), bars) for n, (bars, sides) in PAIRS.items() for s, m in sides.items()]
        with ThreadPoolExecutor(3) as pool:
            done = list(pool.map(one, jobs))

        def cut(name, side, src, at, sec):
            to = tmp / f'{name}-{side}.wav'
            subprocess.run(['ffmpeg', '-v', 'error', '-y', '-ss', f'{at:.4f}', '-t', f'{sec:.4f}', '-i', str(src), '-c:a', 'pcm_s16le', str(to)], check=True)
            done.append(((name, side, None, 0), to, studio.measure(to), sec))

        played, waves = factory(), {}
        for style in {'TECHNO', *SINCE}:
            z = played[style][0]
            studio.render(z, tmp / ident(style), fast=True)
            waves[style] = tmp / ident(style) / f'{z.name}.wav'
        song = played['TECHNO'][1]
        studio.render(song, tmp / 'song', fast=True)
        bar = 240 / 132                          # NIGHT SHIFT: the floor is gone from bar 57, all of it is back at bar 73
        cut('song', 'loop', waves['TECHNO'], 0, 12 * bar)
        cut('song', 'song', tmp / 'song' / f'{song.name}.wav', 66 * bar, 16 * bar)
        for style, (bpm, was, at, n) in SINCE.items():
            old = MUSIC / 'out-1' / f'{ident(style)}-orig.wav'
            if not old.exists():
                print(f'no {old}: the comparison with 1.6 stays as it was')
                continue
            bar = 240 / played[style][0].patterns[1].bpm
            cut('was-' + ident(style), 'old', old, 0, was * 240 / bpm)
            cut('was-' + ident(style), 'new', waves[style], at * bar, n * bar)
        for side in PLAYED:
            wav, sec = played_live(tmp, side)
            done.append((('live', side, None, 0), wav, studio.measure(wav), sec))
        out = {}
        for (name, side, *_), wav, m, sec in done:
            level = min([LOUD] + [q['lufs_i'] for (n, *_), _, q, _ in done if n == name])
            gain = level - m['lufs_i']
            if name == 'live':                   # (one performance: what it does to the level is heard)
                gain = min(0, LOUD - next(q['lufs_i'] for (n, z, *_), _, q, _ in done if (n, z) == ('live', 'plain')))
            to = AUDIO / f'cmp-{name}-{side}.mp3'
            mp3(wav, to, ('-t', f'{sec:.3f}'), f'pan=stereo|c0=c0|c1=c1,volume={gain:.2f}dB,afade=t=out:st={sec - .05:.3f}:d=0.05', q=5 if sec > 14 else 4)
            out.setdefault(name, []).append(dict(side=side, file=to.name, seconds=round(sec, 2), gain=round(gain, 1)))
            print(f'{name:10} {side:7} {m["lufs_i"]:6.1f} LUFS, {gain:+.1f} dB, {to.stat().st_size // 1024} KB')
    before = {c['id']: c['sides'] for c in d.get('compare', [])}
    d['compare'] = [dict(id=k, sides=v) for k in ORDER if (v := out.get(k) or before.get(k))]
    write(d)


def main():
    a = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    a.add_argument('what', choices=['facts', 'compare', 'notes'])
    a.add_argument('--test', action='store_true')
    o = a.parse_args()
    {'facts': facts, 'compare': compare, 'notes': notes}[o.what](o)


if __name__ == '__main__':
    main()
