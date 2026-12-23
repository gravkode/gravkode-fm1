#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
"""(1.8) The factory music lies in the flash beside the image, and the update loader puts it there (app/demos.c
factory_music). The simulator, told to read it as an FM-1 does (music_flash 1), with the very bytes the package carries: a
new FM-1 comes with its six demos, and a song loads whole. With none of it there (an update cut off before its end), or
one bit of it wrong: no demos, DEMOS says to install again, and the rest works.
    python3 terykons/tests/music_flash_test.py [OUTDIR]"""
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
HOST = ROOT / "terykons" / "build" / "host" / "terykons_host"
PACK = ROOT / "terykons" / "music" / "pack.py"

START = """wait 600
{data}
music_flash 1
demos_new 1
power
wait 9000
expect patterns_used {used}
tap GLO
wait 30
tap GLO
wait 30
tap GLO
wait 30
tap GLO
wait 30
tap GLO
wait 30
tap GLO
wait 30
tap GLO
wait 100
expect page 23
listen
"""
# the first style's song (K2, K1): its other patterns after the demos, its rows
GOOD = START + """turn K2 1
wait 50
turn K1 1
wait 6000
said SONG IN: SEE HOME, SONG
expect patterns_used 8191
"""
BAD = START + """turn K1 1
wait 300
said DEMOS NOT HERE: INSTALL AGAIN
shot {shot}
expect patterns_used 0
tap HOME
wait 50
tap SEQ
wait 30
tapkey w0
wait 30
expect step0 1
tap PLAY
wait 1000
expect seq_playing 1
"""


def main():
    out = Path(sys.argv[1] if len(sys.argv) > 1 else tempfile.mkdtemp())
    out.mkdir(parents=True, exist_ok=True)
    whole, wrong = out / "music.bin", out / "wrong.bin"
    subprocess.run([sys.executable, str(PACK), "region", str(whole)], check=True)
    raw = bytearray(whole.read_bytes())
    assert len(raw) == 24576, len(raw)
    raw[12345] ^= 0x10
    wrong.write_bytes(raw)
    failed = 0
    for name, script, data, used in (("there", GOOD, f"data {whole} 0xF1000", 63), ("not there", BAD, "", 0),
                                     ("one bit wrong", BAD, f"data {wrong} 0xF1000", 0)):
        stem = name.replace(" ", "_")
        f = out / f"{stem}.txt"
        f.write_text(script.format(data=data, used=used, shot=f"{stem}.png"))
        r = subprocess.run([str(HOST), str(f), str(out)], stdout=subprocess.PIPE, stderr=subprocess.STDOUT, errors="replace")
        bad = [x for x in r.stdout.splitlines() if "FAIL" in x or "rror" in x]
        print(f"{'FAIL' if r.returncode else 'ok'} the music {name}", *bad, sep="\n    ")
        failed += r.returncode != 0
    sys.exit(bool(failed))


if __name__ == "__main__":
    main()
