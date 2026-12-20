"""Compare two host builds through the actual FM-1 USB mix and stems."""
from pathlib import Path
import array
import math
import subprocess
import sys
import wave

FS = 44100
CASES = [
    # name, engine, preset, MIDI note, setup, USB channel, measured band
    ('bass', 1, 2, 36, '', 2, 'low'),
    ('kick', 13, 2, 36, '', 6, 'low'),
    ('filter', 0, 0, 60, 'soundpage 2\nturn K1 -60\nturn K2 95\nexpect page 20', 2, 'peak'),
    ('hall', 1, 2, 36, 'tap FX\nturn K1 90\nturn K2 38\nexpect fx0 90', 0, 'tail'),
    ('fm2', 1, 3, 76, '', 2, 'high'),
    ('fm6', 19, 1, 84, 'soundpage 0\nturn K1 50', 2, 'high'),
    ('modal', 3, 70, 48, '', 2, 'dry'),
    ('dry', 0, 0, 60, '', 2, 'dry'),
]


def capture(host, folder, case):
    name, engine, preset, note, setup, channel, _ = case
    t = 4 if channel == 6 else 0
    program = folder / 'input.txt'
    program.write_text(f"""wait 800
turn SELECT {t}
wait 80
audition {t} {engine} {preset}
wait 100
expect trk_engine{t} {engine}
{setup}
wait 80
usbwav tone.wav
midi 9{t} {note:02X} 64
wait 720
midi 8{t} {note:02X} 00
wait 1780
usbwavstop
""")
    subprocess.run([host, program, folder], check=True, stdout=subprocess.DEVNULL)
    with wave.open(str(folder / 'tone.wav')) as w:
        assert (w.getnchannels(), w.getframerate(), w.getsampwidth()) == (10, FS, 2)
        samples = array.array('h', w.readframes(w.getnframes()))[channel::10]
    assert max(map(abs, samples)) < 32767 and any(samples), name
    return samples


def measure(x, band):
    if band == 'peak':
        return max(map(abs, x))
    if band == 'tail':
        x = x[FS:]
    else:
        x = x[:int(FS * .7)]
    if band == 'high':
        # Second difference weights energy towards the top octave.
        x = [a - 2*b + c for a, b, c in zip(x, x[1:], x[2:])]
    if band == 'low':
        low = 0
        for i, v in enumerate(x):
            low += .021 * (v - low)
            x[i] = int(low)
    return math.sqrt(sum(v*v for v in x) / len(x))


def compare(before, after, folder):
    folder.mkdir(parents=True, exist_ok=True)
    with wave.open(str(folder / 'listen.wav'), 'wb') as out:
        out.setparams((1, 2, FS, 0, 'NONE', ''))
        for case in CASES:
            name, band = case[0], case[-1]
            a, b = [capture(host, folder, case) for host in (before, after)]
            delta = 20 * math.log10(measure(b, band) / measure(a, band))
            print(f'{name:8} {band:6} {delta:+.2f} dB')
            if band == 'low':
                assert .3 < delta < 2, name
            if band in ('peak', 'tail', 'high'):
                assert -4 < delta < -.1, name
            if band == 'dry':
                assert a == b
                continue
            for x in (a, b):
                if band != 'tail':
                    x = x[:FS]
                for i in range(512):
                    x[-1-i] = int(x[-1-i]*i/512)
                out.writeframes(x.tobytes() + bytes(17640))
            out.writeframes(bytes(35280))


if __name__ == '__main__':
    compare(*(Path(v).resolve() for v in sys.argv[1:]))
