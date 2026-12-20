"""Measure factory patches through the host's USB stems. Run after --host."""
from pathlib import Path
import array
import csv
import math
import subprocess
import sys
import wave

ROOT = Path(__file__).resolve().parents[1]
HOST = ROOT / 'build/host/terykons_host'


def db(x):
    return round(20 * math.log10(max(x, 1e-7) / 32768), 2)


def rms(samples):
    return math.sqrt(sum(x*x for x in samples) / len(samples))


def measure(folder, t, engine, preset, note):
    name = f'{t}-{engine}-{preset}-{note}'
    program = folder / 'render.txt'
    program.write_text(f"""wait 800
turn SELECT {t}
wait 80
expect track {t}
audition {t} {engine} {preset}
wait 100
expect trk_engine{t} {engine}
usbwav render.wav
midi 9{t} {note:02X} 64
wait 610
midi 8{t} {note:02X} 00
wait 390
usbwavstop
""")
    subprocess.run([HOST, program, folder], stdout=subprocess.DEVNULL, check=True)
    with wave.open(str(folder / 'render.wav')) as w:
        assert (w.getnchannels(), w.getframerate(), w.getsampwidth()) == (10, 44100, 2)
        samples = array.array('h', w.readframes(w.getnframes()))[2+t::10]
    with wave.open(str(folder / (name + '.wav')), 'wb') as w:
        w.setparams((1, 2, 44100, 0, 'NONE', ''))
        w.writeframes(samples.tobytes())
    held = samples[:26901]
    assert max(map(abs, held)) > 0, name
    return [t, engine, preset, note, db(rms(held)), db(max(map(abs, samples))),
            db(rms(held[:2205])), db(rms(held[4410:13230])), db(rms(samples[30870:]))]


def main(folder):
    folder.mkdir(parents=True, exist_ok=True)
    with (folder / 'audit.csv').open('w') as f:
        writer = csv.writer(f)
        writer.writerow('track engine preset note rms peak attack body tail'.split())
        for t, engines in [(0, range(24)), (4, [13, 14, 15, 24, 25, 26])]:
            for e in engines:
                extras = [72, 73, 74] if t and e in (15, 26) else [68] if e == 8 else []
                for p in [0, 1, 2, 3, 69, 70, 71] + extras:
                    for note in ([33, 36, 40] if t and e in (13, 24) else [36, 48, 60, 72]):
                        writer.writerow(measure(folder, t, e, p, note))
                f.flush()


if __name__ == '__main__':
    main(Path(sys.argv[1]).resolve())
