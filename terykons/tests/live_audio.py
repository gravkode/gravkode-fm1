#!/usr/bin/env python3
"""LIVE's sound, on USB's channels 1 and 2 (the mix) and 3..10 (the tracks), from the simulator (run_all.py runs it in
terykons/): FILTER's two sides; (1.14) each effect against the same song with none, sample for sample: CUT 1..4 do what
their patterns say, LOOP repeats, REVERSE plays each sixteenth's sound before it backwards, TAPE STOP ends in silence; let go,
the mix is the song's again to the last bit; the tracks' own channels never change."""
import array
import re
import subprocess
import tempfile
import wave
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

HOST = Path('build/host/terykons_host').resolve()
RATE, STEP = 44100, 44100 * 15 / 132           # the demo TECHNO: 132 BPM
KEYS = {'CUT 1': 14, 'CUT 2': 16, 'CUT 3': 18, 'CUT 4': 19, 'LOOP 1/8': 21, 'LOOP 1/16': 23, 'REVERSE': 24, 'TAPE STOP': 26}
EDGE = 600                                     # a jump's step dies away in these samples: not compared


def render(body):
    with tempfile.TemporaryDirectory() as tmp:
        script = Path(tmp) / 's.txt'
        script.write_text(body)
        r = subprocess.run([HOST, script, tmp], stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
        assert r.returncode == 0, r.stdout[-600:]
        with wave.open(f'{tmp}/mix.wav') as f:
            assert f.getnchannels() == 10 and f.getsampwidth() == 2
            a = array.array('h', f.readframes(f.getnframes()))
        return [a[i::10] for i in range(10)]


def filtered(position):
    return render(f"""demos_new 1
power
wait 1900
press FX
turn K2 -1
wait 50
spin K2 {position + 1}
wait 450
expect page 33
usbwav mix.wav
tap PLAY
wait 2800
tap PLAY
wait 300
usbwavstop
""")


def played(key, cut=0):                        # ECHO off (an effect silences it); the key down 1.6 s in, for 3 s
    held = f'key {key} down 100 0\nwait 3000\nkey {key} up\nwait 900\n' if key else 'wait 3900\n'
    return render(f"""demos_new 1
power
wait 1500
tap FX
wait 50
tap FX
wait 50
tap FX
wait 50
expect page 6
spin K1 -100
wait 300
press FX
{f'turn K1 {cut}' if cut else 'wait 1'}
wait 300
tap HOME
release FX
tap PLAY
wait 500
usbwav mix.wav
wait 1100
expect page 33
{held}usbwavstop
""")


def apart(a, b):
    return sum(abs(x - y) for x, y in zip(a, b)) / max(1, min(len(a), len(b)))


def heard(o, dry, t, n):
    """which mark a sixteenth from t, n samples long, sounds like"""
    def d(a, b):
        return dry[t + a:t + b]
    h, q = n // 2 + 1, n // 4 + 1              # (as cuts.inc rounds them)
    e = {'.': apart(o[t + EDGE:t + n], d(EDGE, n)),
         'r': apart(o[t + EDGE:t + h] + o[t + h + EDGE:t + n], d(EDGE, h) + d(EDGE, n - h)),
         'R': apart(o[t + q + EDGE:t + h], d(EDGE, q)) / 2 + apart(o[t + 3 * q + EDGE:t + n], d(EDGE, q)) / 2,
         'b': apart(o[t + EDGE:t + n], dry[t - 1 - EDGE:t - 1 - n:-1]),
         'g': apart(o[t + EDGE:t + h], d(EDGE, h)) / 2 + apart(o[t + h + EDGE:t + n], array.array('h', bytes(2 * h))) / 2,
         'u': apart(o[t + EDGE:t + n], dry[t - n - 8 + 2 * EDGE:t - 8 + n:2]),
         'd': apart(o[t + EDGE:t + n], array.array('h', (dry[t + i // 2] for i in range(EDGE, n))))}
    return min(e, key=e.get)


def main():
    source = (HOST.parents[2] / 'dsp' / 'cuts.inc').read_text()
    marks = re.findall(r'"([.rRbudg]{32})"', source)
    assert len(marks) == 4
    with ThreadPoolExecutor(4) as pool:
        base, low, high = pool.map(filtered, (0, -36, 36))
        dry, *cuts = pool.map(played, (0, *KEYS.values()))
        short, long_ = pool.map(played, (KEYS['LOOP 1/16'], KEYS['LOOP 1/8']), (30, -40))
    assert any(map(any, base[2:])) and base[2:] == low[2:] == high[2:]
    for ch in (0, 1):
        assert base[ch] != low[ch] != high[ch] != base[ch] and any(low[ch]) and any(high[ch])
    print('PASS: distinct stereo LP / dry / HP, eight identical stems')

    n = round(STEP + 0.5)
    d, wet = dry[0], dict(zip(KEYS, (c[0] for c in cuts)))
    for name, c in zip(KEYS, cuts):
        size = min(len(c[0]), len(d))
        assert all(c[i][:size] == dry[i][:size] for i in range(2, 10)), name
        differ = [i for i in range(size) if c[0][i] != d[i] or c[1][i] != dry[1][i]]
        first, last = differ[0], differ[-1]
        assert first > 1.0 * RATE and last < 4.25 * RATE, (name, first, last)
        assert max(map(abs, c[0])) < 32700
    print('PASS: before the key and 0.1 s after it the mix is the song\'s to the last bit, the tracks\' channels always')

    r = wet['REVERSE']
    start = 2 * RATE
    beat = min(range(start, start + n), key=lambda t: apart(r[t + EDGE:t + n:9], d[t - 1 - EDGE:t - 1 - n:-9]))
    at = [round(beat + k * STEP) for k in range(-3, 24)]
    at = [t for t in at if t > 1.75 * RATE and t + n < 4.05 * RATE]
    assert all(heard(r, d, t, n) == 'b' for t in at), 'REVERSE'
    kick = [apart(dry[6][t:t + 1500], array.array('h', bytes(3000))) for t in at]
    phase = max(range(4), key=lambda p: sum(kick[p::4]) / len(kick[p::4]))   # (the kick on each beat: a step of 0, 4, 8...)
    for k, name in enumerate(list(KEYS)[:4]):
        got = ''.join(heard(wet[name], d, t, n) for t in at)
        fits = [p for p in range(32) if all(marks[k][(p + i) % 32] == m for i, m in enumerate(got))]
        assert fits and any((p + phase) % 4 == 0 for p in fits), (name, got, marks[k], phase)
    print(f'PASS: CUT 1..4 as written, {len(at)} sixteenths of each, the beat where the kick is; REVERSE')

    def looped(a, steps):
        t, p = 3 * RATE, round(steps * STEP)
        return min(max(abs(a[i] - a[i + q]) for i in range(t, t + RATE // 2, 3)) for q in range(p - 1, p + 2))
    assert looped(wet['LOOP 1/8'], 2) < 4 and looped(wet['LOOP 1/16'], 1) < 4
    assert looped(short[0], 0.5) < 4 < looped(wet['LOOP 1/16'], 0.5) and looped(long_[0], 4) < 4 < looped(wet['LOOP 1/8'], 0.5)
    print('PASS: LOOP 1/8 and 1/16 repeat; CUT makes them shorter and longer')
    s = wet['TAPE STOP']
    assert max(map(abs, s[int(2.7 * RATE):int(4.0 * RATE)])) < 8 < max(map(abs, s[int(1.9 * RATE):int(2.1 * RATE)]))
    print('PASS: TAPE STOP, two beats, then silence')


main()
