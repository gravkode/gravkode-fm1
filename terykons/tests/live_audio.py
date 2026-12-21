"""Run from terykons with a freshly built host. Check both sides of the DJ filter."""
import subprocess
import tempfile
import wave
from pathlib import Path


def render(folder, position):
    script = folder / 'sweep.txt'
    script.write_text(f"""demos_new 1
power
wait 1900
press HOME
wait 60
tap SEL
release HOME
wait 150
expect page 33
turn K2 -1
wait 50
spin K2 {position+1}
wait 450
usbwav mix.wav
tap PLAY
wait 2800
tap PLAY
wait 300
usbwavstop
""")
    subprocess.run(['build/host/terykons_host', script, folder], check=True, stdout=subprocess.DEVNULL)
    with wave.open(str(folder / 'mix.wav')) as audio:
        assert audio.getnchannels() == 10 and audio.getsampwidth() == 2
        data = audio.readframes(audio.getnframes())
        return [data[i::20] for i in range(20)]


with tempfile.TemporaryDirectory() as tmp:
    base, low, high = (render(Path(tmp), n) for n in (0, -36, 36))
    assert any(map(any, base[4:]))
    assert base[4:] == low[4:] == high[4:]
    for ch in (0, 2):
        channels = [tuple(x[ch:ch+2]) for x in (base, low, high)]
        assert len(set(channels)) == 3 and all(any(map(any, c)) for c in channels)
    print('PASS: distinct stereo LP / dry / HP, eight identical stems')
