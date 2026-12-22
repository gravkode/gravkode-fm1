#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
"""The factory packs: music that is not in the firmware's image, to download from the site and to put into an FM-1 from
the browser (web/packs/, the site's packs page). The format, for whoever writes a pack: docs/content/packs.md.

    packs.py write             the packs named in PACKS into ../site/packs/, what the page says of them into
                               ../site/content/packs.json, and a recording of each into ../site/audio/packs/ (only of
                               those that changed; needs ffmpeg and the simulator, TERYKONS_HOST as docs/tools/patternfile.py)
    packs.py check             the packs there are what write would make, byte for byte; each is put into the simulator of
                               a new FM-1 as the browser does it, summed by the firmware, and played to its end
    packs.py open FILE         what is in a pack, checked as the page checks it (someone else's too)

To leave a pack out of the site: take its line out of PACKS and write; or only its line out of content/packs.json (one
line a pack): the page and the files it copies go by that list alone."""
import argparse
import hashlib
import io
import json
import subprocess
import sys
import tempfile
import wave
import zipfile
import zlib
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
SITE = HERE.parent / 'site'
sys.path[:0] = [str(HERE), str(ROOT / 'docs' / 'tools'), str(ROOT / 'base' / 'tools')]
import pack                             # noqa: E402
import patternfile as pf                # noqa: E402

FILES, LIST, AUDIO = SITE / 'packs', SITE / 'content' / 'packs.json', SITE / 'audio' / 'packs'
FORMAT, VERSION, MANIFEST = 'terykons-pack', 1, 'pack.json'
MADE = (2026, 12, 22)                   # the date in every zip: the same bytes from every build
NEEDS = '1.7.0'                         # the first firmware that plays a pattern's own MASTER
ROOM, SONG, FILES_CMD = 7936, 80, 0x61  # a pattern file at most; the song's index over USB; the companion's files

PACKS = [                               # one line a pack
    dict(id='updraft', title='UPDRAFT', style='CLUB', song='club/song.py'),
    dict(id='smoulder-warm', title='SMOULDER, WARM', style='DUB TECHNO', song='dub-techno/song_warm.py'),
    dict(id='redline-second', title='REDLINE, SECOND MIX', style='HARD TECHNO', song='hard-techno/song_second.py'),
    dict(id='first-light-long', title='FIRST LIGHT, IN E', style='AMBIENT', song='ambient/song.py'),
    dict(id='grooves', title='GROOVES', style='', grooves=['club/b.py', 'club/c.py', 'electro/b.py', 'electro/c.py', 'acid-techno/b.py', 'acid-techno/c.py',
                                                           'dub-techno/b.py', 'dub-techno/c.py', 'hard-techno/b.py', 'hard-techno/c.py', 'ambient/c.py']),
]
# the demos an FM-1 comes with, by the CRC-32 of the pattern: 1.6's (1.7's are counted from factory.json)
DEMOS_16 = ['1bce5c06', '03b9f3a6', '1652bf7a', '63fc92f4', 'ba764b9f']


class PackError(ValueError):
    pass


def crc(b):
    return f'{zlib.crc32(b):08x}'


# ------------------------------------------------------------------------------------------------- made
def gathered():
    """[(what PACKS says, [(id, name, Pattern)], Song or None, the pieces)]"""
    out = []
    for p in PACKS:
        z = [q for _, q in pack.pieces([p['song']] if 'song' in p else p['grooves'])]
        if 'song' in p:
            pats = [(str(n), f'{p["title"].split(",")[0]} {n}', q) for n, q in sorted(z[0].patterns.items())]
            out.append((p, pats, z[0].song, z))
        else:
            pats = [(Path(f).parent.name + '-' + Path(f).stem, f'{q.style} {q.variant}', q.patterns[1]) for f, q in zip(p['grooves'], z)]
            out.append((p, pats, None, z))
    return out


def manifest(p, pats, song):
    for i, name, q in pats:
        q.check()
        if q.user_presets():
            raise PackError(f'{p["id"]}: {name} plays the owner\'s sounds {q.user_presets()}, which a pack cannot bring')
    m = dict(format=FORMAT, version=VERSION, id=p['id'], title=p['title'], author='GRAVCODE', licence='MPL-2.0', needs=NEEDS, made='%04d-%02d-%02d' % MADE,
             patterns=[dict(id=i, name=name, file=f'patterns/{i}', size=len(b), crc32=crc(b)) for i, name, q in pats for b in [q.to_bytes()]])
    if song:
        m['song'] = dict(at_end=song.at_end, rows=[dict(pattern=str(r.pattern), repeats=r.repeats, **({'mute': r.mute} if r.mute else {})) for r in song.rows])
    return m


def packed(m, pats):
    """the zip: its entries as they are (another zlib would compress them to other bytes), one date"""
    f = io.BytesIO()
    head = json.dumps({k: v for k, v in m.items()}, ensure_ascii=False, indent=1) + '\n'
    with zipfile.ZipFile(f, 'w', zipfile.ZIP_STORED) as z:
        for name, data in [(MANIFEST, head.encode()), *((f'patterns/{i}', q.to_bytes()) for i, _, q in pats)]:
            e = zipfile.ZipInfo(name, (*MADE, 0, 0, 0))
            e.create_system, e.external_attr = 3, 0o644 << 16
            z.writestr(e, data)
    return f.getvalue()


# ------------------------------------------------------------------------------------------------- read
def opened(data):
    """a pack's bytes -> (its pack.json, {id: bytes}); a PackError says what is wrong. The page's own check: web/packs/logic.js"""
    try:
        z = zipfile.ZipFile(io.BytesIO(data))
        if (bad := z.testzip()) is not None:
            raise PackError(f'{bad} is damaged')
        m = json.loads(z.read(MANIFEST))
    except (zipfile.BadZipFile, KeyError, ValueError) as e:
        raise PackError(f'not a pack: {e}') from e
    if m.get('format') != FORMAT:
        raise PackError('not a pack: its format')
    if m.get('version') != VERSION:
        raise PackError(f'version {m.get("version")} of the format, and only {VERSION} is known')
    out = {}
    for p in m['patterns']:
        b = z.read(p['file']) if p['file'] in z.namelist() else b''
        if p['id'] in out or len(b) != p['size'] or crc(b) != p['crc32'] or not 0 < len(b) <= ROOM:
            raise PackError(f'pattern {p["id"]}: not what pack.json says')
        q = pf.Pattern.parse(b)
        q.check()
        if q.user_presets():
            raise PackError(f'pattern {p["id"]} plays the owner\'s sounds {q.user_presets()}')
        out[p['id']] = b
    if not 1 <= len(out) <= 16:
        raise PackError('from 1 to 16 patterns')
    if m.get('song') is not None:
        song_bytes(m, {i: 1 for i in out})
    return m, out


def song_bytes(m, places):
    """the song's 200 bytes with the patterns in these places (1..16)"""
    s = m['song']
    if not s['rows']:
        raise PackError('a song without rows')
    return pf.Song([pf.Row(places[r['pattern']], r['repeats'], r.get('mute', 0)) for r in s['rows']], s['at_end']).to_bytes()


# ------------------------------------------------------------------------------------------------- in the simulator
def frame(cmd, body):
    import fm1_install
    return fm1_install.frame(cmd, bytes(body)).hex().upper()


def sent(i, data):
    """the lines that write file i over USB as the browser does, and the firmware's own sum of it after"""
    le = lambda v: int(v).to_bytes(4, 'little')
    head = bytes((0, i, 0))
    ask = [bytes((3, i, 0)) + le(len(data)) + le(zlib.crc32(data))]
    ask += [bytes((4, i, 0)) + le(at) + data[at:at + 512] for at in range(0, len(data), 512)]
    ask += [bytes((5, i, 0))]
    out = []
    for a in ask:
        out += [f'sysex {frame(FILES_CMD, a)}', 'wait 4']
    out += ['wait 20', 'sysex_out', f'sysex {frame(FILES_CMD, bytes((2, i, 0)))}', 'wait 4',
            f'expect_sysex {frame(FILES_CMD, bytes((2, *head)) + le(len(data)) + le(zlib.crc32(data)))}']
    return out


def installed(m, pats, wav=''):
    """the script of a new FM-1, its six demos in patterns 1 to 6, that the pack is put into (from pattern 7), and played
    whole: the song from the SONG page, or each groove by itself its bars long -> (lines, [(wav, seconds)])"""
    at = {p['id']: 7 + k for k, p in enumerate(m['patterns'][:10])}
    out = ['wait 600', 'demos_new 1', 'power', 'wait 6000', 'expect patterns_used 63']
    for p in m['patterns'][:10]:
        out += sent(at[p['id']] - 1, pats[p['id']][0])
    out += [f'expect patterns_used {63 | sum(1 << n - 1 for n in at.values())}']
    rec = []
    if m.get('song'):
        s = song_bytes(m, at)
        out += [*sent(SONG, s), 'tap HOME', 'tap HOME', 'tap HOME', 'wait 60', 'expect page 39', f'expect song_n {len(m["song"]["rows"])}']
        secs = pf.Song.parse(s).seconds({n: pats[i][1] for i, n in at.items()})
        out += [f'usbwav {wav}.wav'] * bool(wav) + ['tap PLAY', 'wait 500', 'expect song_on 1', f'wait {int(secs * 1000) - 3500}', 'expect seq_playing 1', 'expect song_on 1', 'wait 6000',
                'expect seq_playing ' + '01'[m['song']['at_end'] == 'LOOP']] + ['usbwavstop'] * bool(wav)
        rec = [(f'{wav}.wav', secs + 2.5)]
    else:
        for i, n in at.items():
            q, bars = pats[i][1], pats[i][2]
            k = pack_key(n - 1)
            secs = bars * q.seconds() / q.bars()
            out += ['press HOME', 'wait 60', *k, 'wait 60', 'release HOME', 'wait 400', f'expect pattern {n - 1}', *([f'usbwav {wav}-{i}.wav'] * bool(wav)), 'tap PLAY',
                    f'wait {int(secs * 1000)}', 'expect seq_playing 1', 'tap PLAY', 'wait 400', *(['usbwavstop'] * bool(wav))]
            rec.append((f'{wav}-{i}.wav', secs))
    return out + ['expect seq_skip 0'], rec


def pack_key(n):
    """white key n: it picks pattern n + 1 while HOME is held"""
    k = (0, 2, 4, 6, 7, 9, 11, 12, 14, 16, 18, 19, 21, 23, 24, 26)[n]
    return [f'key {k} down 100 0', 'wait 30', f'key {k} up']


def simulated(m, pats, out=None, wav=''):
    lines, rec = installed(m, pats, wav)
    rc, text = pf.simulate(pf.FlashImage(), '\n'.join(lines) + '\n', out)
    if rc:
        raise PackError(f'{m["id"]}: the simulator refused:\n' + '\n'.join([x for x in text.splitlines() if 'FAIL' in x][:6] or text.splitlines()[-6:]))
    return rec


# ------------------------------------------------------------------------------------------------- heard
def ffmpeg(*a):
    subprocess.run(['ffmpeg', '-v', 'error', '-y', *map(str, a)], check=True)


def recorded(m, pats):
    """audio/packs/ID.mp3 from the pack as it plays when installed: a song whole, of the grooves the last eight bars of each"""
    import pieces
    to = AUDIO / f'{m["id"]}.mp3'
    AUDIO.mkdir(parents=True, exist_ok=True)
    parts, marks, t = [], [], 0.
    with tempfile.TemporaryDirectory() as tmp:
        tmp = Path(tmp)
        rounds = [m] if m.get('song') else [{**m, 'patterns': m['patterns'][k:k + 6]} for k in range(0, len(m['patterns']), 6)]
        for n, r in enumerate(rounds):
            for (f, secs), p in zip(simulated(r, pats, tmp, f'r{n}'), r['patterns']):
                w = tmp / f'{len(parts)}.wav'
                if m.get('song'):
                    ffmpeg('-i', tmp / f, '-t', f'{secs:.3f}', '-af', 'pan=stereo|c0=c0|c1=c1', w)
                    t = secs
                else:
                    q = pats[p['id']][1]
                    cut = 8 * 240 / q.bpm
                    ffmpeg('-ss', f'{secs - cut:.4f}', '-t', f'{cut:.4f}', '-i', tmp / f, '-af', f'pan=stereo|c0=c0|c1=c1,afade=t=in:d=0.01,afade=t=out:st={cut - .25:.3f}:d=0.25', w)
                    marks.append(dict(id=p['id'], at=round(t, 1)))
                    t += cut
                parts.append(w)
                (tmp / f).unlink()
        whole = parts[0]
        if len(parts) > 1:
            whole = tmp / 'whole.wav'
            with wave.open(str(whole), 'wb') as o:
                for k, w in enumerate(parts):
                    with wave.open(str(w)) as i:
                        if not k:
                            o.setparams(i.getparams())
                        o.writeframes(i.readframes(i.getnframes()))
        pieces.mp3(whole, to, q=7)
        return dict(file='packs/' + to.name, seconds=round(t, 1), wave=pieces.shape(whole), **({'marks': marks} if marks else {}))


# ------------------------------------------------------------------------------------------------- the commands
def made():
    """[(pack.json, the zip, {id: (bytes, Pattern, bars)}, the page's line)]"""
    out = []
    for p, pats, song, z in gathered():
        m = manifest(p, pats, song)
        data = packed(m, pats)
        bars = {i: q.bars() if song else z[k].bars for k, (i, _, q) in enumerate(pats)}
        line = dict(id=p['id'], title=p['title'], style=p['style'], file=f'{p["id"]}.zip', bytes=len(data), sha256=hashlib.sha256(data).hexdigest(), needs=NEEDS,
                    patterns=[dict(id=i, name=n, bpm=round(q.bpm)) for i, n, q in pats], **({'rows': len(song.rows)} if song else {}))
        out.append((m, data, {i: (q.to_bytes(), q, bars[i]) for i, _, q in pats}, line))
    return out


def demos():
    return DEMOS_16 + [crc(song.patterns[n].to_bytes()) for _, _, song, n in pack.factory()]


def listed(lines, known):
    return '{\n "demos": ' + json.dumps(known) + ',\n "packs": [\n' + ',\n'.join('  ' + json.dumps(x, ensure_ascii=False) for x in lines) + '\n ]\n}\n'


def write(o):
    was = {x['id']: x for x in json.loads(LIST.read_text(encoding='utf-8'))['packs']} if LIST.exists() else {}
    all_, known = made(), demos()
    FILES.mkdir(exist_ok=True)

    def heard(x):
        m, _, pats, line = x
        old = was.get(m['id'], {})
        if o.again or old.get('sha256') != line['sha256'] or 'audio' not in old or not (AUDIO / f'{m["id"]}.mp3').exists():
            return recorded(m, pats)
        return old['audio']

    with ThreadPoolExecutor(5) as pool:
        told = list(pool.map(heard, all_))
    for (m, data, _, line), a in zip(all_, told):
        line['audio'] = a
        (FILES / line['file']).write_bytes(data)
        print(f'{line["file"]:24} {len(data):7} bytes, {len(m["patterns"]):2} patterns, {line.get("rows", 0):2} rows; {a["seconds"]:.0f} s, {(AUDIO / f"{m["id"]}.mp3").stat().st_size // 1024} KB')
    LIST.write_text(listed([x[3] for x in all_], known), encoding='utf-8')
    for f in [*FILES.glob('*.zip'), *AUDIO.glob('*.mp3')]:
        if f.stem not in {x[0]['id'] for x in all_}:
            f.unlink()
            print('gone:', f.name)


def check(o):
    wrong, all_ = [], made()
    for m, data, pats, line in all_:
        f = FILES / line['file']
        if not f.exists() or f.read_bytes() != data:
            wrong.append(f'{f}: not what write makes')
            continue
        if opened(data) != (m, {i: b for i, (b, *_) in pats.items()}):
            wrong.append(f'{line["file"]}: read back, it is not what went in')
    now = json.loads(LIST.read_text(encoding='utf-8'))
    here = {x['id']: x for x in now['packs']}
    for *_, line in all_:                           # (a pack without its line in the list is left out: no fault)
        x = here.pop(line['id'], None)
        if x and {k: v for k, v in x.items() if k != 'audio'} != line:
            wrong.append(f'content/packs.json: {line["id"]} is not what write makes')
        if x and not (SITE / 'audio' / x['audio']['file']).exists():
            wrong.append(f'no audio/{x["audio"]["file"]}')
    wrong += [f'content/packs.json: {i} is in no line of PACKS' for i in here]
    if now['demos'] != demos():
        wrong.append('content/packs.json: the demos are not factory.json\'s')
    for lang in sorted(p.name for p in (SITE / 'content').iterdir() if (p / 'packs.json').exists()):
        said = json.loads((SITE / 'content' / lang / 'packs.json').read_text(encoding='utf-8')).get('packs', {})
        wrong += [f'content/{lang}/packs.json: no words of {x["id"]}' for x in now['packs'] if x['id'] not in said]
    if not o.quick:
        def one(x):
            m, _, pats, _ = x
            try:
                for k in range(0, len(m['patterns']), 10):          # (a new FM-1 has ten places)
                    simulated({**m, 'patterns': m['patterns'][k:k + 10]}, pats)
                return []
            except PackError as e:
                return [str(e)]
        with ThreadPoolExecutor(5) as pool:
            wrong += [w for r in pool.map(one, all_) for w in r]
    print('\n'.join(wrong) or f'{len(all_)} packs: as written, put into a new FM-1' + ('' if o.quick else ', played to the end') + ', ok')
    sys.exit(bool(wrong))


def show(o):
    try:
        m, pats = opened(Path(o.file).read_bytes())
    except (PackError, pf.FormatError, KeyError, TypeError) as e:
        sys.exit(f'{o.file}: {e}')
    print(f'{m["title"]} by {m.get("author", "?")}, licence {m.get("licence", "?")}, needs Terykons {m["needs"]}')
    for p in m['patterns']:
        q = pf.Pattern.parse(pats[p['id']])
        print(f'  {p["id"]:16} {p["name"]:20} {q.bpm:g} BPM, {q.bars():g} bars, {len(pats[p["id"]])} bytes')
    if m.get('song'):
        print(f'  a song of {len(m["song"]["rows"])} rows, at the end {m["song"]["at_end"]}')


def main():
    a = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    s = a.add_subparsers(dest='what', required=True)
    w = s.add_parser('write')
    w.add_argument('--again', action='store_true', help='record every pack anew')
    c = s.add_parser('check')
    c.add_argument('--quick', action='store_true', help='the files alone, nothing played')
    s.add_parser('open').add_argument('file')
    o = a.parse_args()
    sys.path.insert(0, str(SITE))
    {'write': write, 'check': check, 'open': show}[o.what](o)


if __name__ == '__main__':
    main()
