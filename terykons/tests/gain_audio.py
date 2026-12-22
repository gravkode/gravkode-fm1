# SPDX-License-Identifier: MPL-2.0
"""(1.7) MASTER's GAIN: +6 dB is twice the mix, clean; it stays through a restart, and 0 leaves the mix as it is"""
import struct
import subprocess
import tempfile
import wave
from pathlib import Path

HOST = Path(__file__).resolve().parents[1] / "build/host/terykons_host"


def render(folder, steps):
    (folder / "t.txt").write_text(f"""wait 600
tap FX
tap FX
tap FX
tap FX
expect page 27
{f"spin K4 {steps}" if steps else ""}
wait 200
expect master.11 {steps}
tap SAVE
wait 2500
power
wait 1500
expect master.11 {steps}
usbwav g.wav
key 12 down 90 0
wait 700
key 12 up
wait 300
usbwavstop
""")
    subprocess.run([HOST, folder / "t.txt", folder], check=True, stdout=subprocess.DEVNULL)
    with wave.open(str(folder / "g.wav")) as w:
        d = struct.unpack(f"<{w.getnframes() * w.getnchannels()}h", w.readframes(w.getnframes()))
        return [d[c::w.getnchannels()] for c in range(w.getnchannels())]


with tempfile.TemporaryDirectory() as t:
    a, b = render(Path(t), 0), render(Path(t), 12)
assert a[2:] == b[2:], "the tracks alone are before MASTER"
for c in (0, 1):
    top = max(map(abs, a[c]))
    assert 300 < top < 6000, top
    worst = max(abs(y - 1.99526 * x) for x, y in zip(a[c], b[c]))
    assert worst < 3 + 0.003 * top, (worst, top)
print("PASS: GAIN +6 dB twice the mix, the tracks as they were")
