"""Compare ten-channel audio from the reference and compact builds.
Run python3 tests/ram_audio.py OLD_HOST NEW_HOST from terykons.
"""
import filecmp
from pathlib import Path
import subprocess
import sys
import tempfile
import wave


def check(hosts, root, name, script):
    outputs = []
    for index, host in enumerate(hosts):
        folder = root / str(index)
        folder.mkdir(exist_ok=True)
        program = folder / 'input.txt'
        program.write_text(script)
        output = folder / 'out.wav'
        output.unlink(missing_ok=True)
        subprocess.run([host, program, folder], check=True, stdout=subprocess.DEVNULL)
        with wave.open(str(output)) as w:
            assert (w.getnchannels(), w.getframerate(), w.getsampwidth()) == (10, 44100, 2)
            assert w.getnframes() > 350000 and any(w.readframes(88200))
        outputs.append(output)
    assert filecmp.cmp(*outputs, shallow=False), name
    print(name, 'identical', flush=True)


def main(before, after):
    with tempfile.TemporaryDirectory() as tmp:
        for slot, key in enumerate([0, 2, 4, 6, 7]):
            check([before, after], Path(tmp), f'demo {slot+1}', f"""demos_new 1
power
wait 1900
press HOME
wait 50
key {key} down 100 0
wait 50
key {key} up
release HOME
wait 350
expect pattern {slot}
usbwav out.wav
tap PLAY
wait 8150
tap PLAY
wait 1800
usbwavstop
""")
        for engine in [18, 19, 20, 15, 26]:
            track = 4 if engine in (15, 26) else 0
            notes = ''.join(f'midi 9{track} 3C 68\nwait 190\nmidi 8{track} 3C 00\nwait 100\n'
                            for _ in range(30))
            check([before, after], Path(tmp), f'engine {engine}', f"""wait 800
audition {track} {engine} 0
wait 100
expect trk_engine{track} {engine}
usbwav out.wav
{notes}usbwavstop
""")
        for quality in range(4):
            check([before, after], Path(tmp), f'hall {quality}', f"""wait 800
tap FX
turn K1 100
turn K2 60
expect fx0 100
tap FX
turn K1 {quality}
turn K2 40
turn K3 100
expect quality {quality}
expect fx4 100
usbwav out.wav
midi 90 30 78
wait 300
midi 80 30 00
wait 3800
turn K3 -100
wait 850
midi 90 3C 6A
wait 210
midi 80 3C 00
wait 3400
turn K3 100
wait 7000
usbwavstop
""")


if __name__ == '__main__':
    main(*(Path(arg).resolve() for arg in sys.argv[1:]))
