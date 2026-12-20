"""Compare old and new host executables at a note, preset or engine change."""
import array
from pathlib import Path
import subprocess
import sys
import tempfile
import wave


def render(host, folder, action, delay):
    script = folder / "input.txt"
    script.write_text(f"""wait 800
audition 0 1 2
wait 120
usbwav voice.wav
midi 90 24 64
wait {delay}
{action}
wait 160
usbwavstop
""")
    subprocess.run([host, script, folder], stdout=subprocess.DEVNULL, check=True)
    with wave.open(str(folder / "voice.wav")) as w:
        assert (w.getnchannels(), w.getframerate(), w.getsampwidth()) == (10, 44100, 2)
        return array.array("h", w.readframes(w.getnframes()))[2::10]


def test(before, after, folder):
    for action in ("midi 90 30 64", "midi 90 24 64", "audition 0 1 3", "audition 0 0 0"):
        for delay in (95, 189, 264):
            a, b = [render(host, folder, action, delay) for host in (before, after)]
            k = next(i for i, pair in enumerate(zip(a, b)) if pair[0] != pair[1])
            assert 0 <= k - delay * 44.1 < 256
            assert b[k] == b[k-1] and b[k+48:] == a[k+48:]
            peaks = [max(abs(x[i] - x[i-1]) for i in range(k, k+48)) for x in (a, b)]
            if action.startswith("midi"):
                assert peaks[1] < peaks[0] / 4
            print(action, delay, *peaks)


if __name__ == "__main__":
    with tempfile.TemporaryDirectory() as temp:
        test(*(Path(x).resolve() for x in sys.argv[1:]), Path(temp))
