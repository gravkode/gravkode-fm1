#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
"""(1.8) The factory music lies in the flash beside the image, and the update loader puts it there (app/demos.c
factory_music). The simulator, told to read it as an FM-1 does (music_flash 1), with the very bytes the package carries: a
new FM-1 comes with its six demos, and a song loads whole. With none of it there (an update cut off before its end), or
one bit of it wrong: no demos, DEMOS says to install again, and the rest works.
(1.10) The 6-OP FM banks, the factory banks and HOME's pictures lie there too (app/beside.c): all there, everything is as
compiled in; the FM banks missing or wrong, 6-OP FM is silent and WAVESHAPE plays; the sounds missing or wrong, the
browser has 4 sounds an engine, not 7; either way the FM-1 says to install again.
(1.16) SPEECH's six banks of words too (1.11: one of them), two in the FM banks' region, four in the sounds': read there
each sounds as compiled in, sample for sample; missing or wrong, SPEECH says vowels in its place.
    python3 terykons/tests/music_flash_test.py [OUTDIR]"""
import subprocess
import sys
import tempfile
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
HOST = ROOT / "terykons" / "build" / "host" / "terykons_host"
PACK = ROOT / "terykons" / "music" / "pack.py"
BESIDE = ROOT / "terykons" / "tools" / "pack_beside.py"

START = """wait 600
{data}
{beside}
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


# the regions beside the image: S1's engine by ALGO (18: 6-OP FM 1), a note's loudness; the browser's sounds
SOUNDS = """wait 600
{beside}
music_flash 1
listen
power
wait 100
{told} SOUNDS NOT HERE
wait 900
expect beside_gone {gone}
turn ALGO 14
wait 30
expect wave 18
midi 90 3C 64
wait 10
peakreset
wait 600
expect {fm}
midi 80 3C 00
wait 900
turn ALGO -14
wait 30
expect wave 0
midi 90 3C 64
wait 10
peakreset
wait 600
expect peak_db_min -45
midi 80 3C 00
wait 300
turn ALGO 6
wait 30
expect wave 8
tap EDIT
wait 100
turn K3 100
wait 30
said BANK SYNTH
midi 90 3C 64
wait 10
peakreset
wait 600
expect peak_db_min -45
midi 80 3C 00
wait 300
turn PRESET 1
wait 30
expect browser_n {sounds}
wait 4000
tap HOME
wait 200
shot {shot}
"""

# one word of a bank on S1 (SPEECH, its WORD BANK on the sound's first page), recorded
WORDS = """wait 600
{beside}
listen
power
wait 900
turn ALGO 6
wait 30
expect wave 8
tap EDIT
wait 100
turn K3 100
wait 30
said BANK SYNTH
tap EDIT
wait 100
expect sound_page 1
turn K4 {turns}
wait 30
said WORD BANK {bank}
wav {wav}
midi 90 3C 64
wait 900
midi 80 3C 00
wait 100
"""
WORDS_IN = {"fm": (2, 3), "sounds": (0, 1, 4, 5)}   # tools/pack_beside.py WORDS


def main():
    out = Path(sys.argv[1] if len(sys.argv) > 1 else tempfile.mkdtemp())
    out.mkdir(parents=True, exist_ok=True)
    whole, wrong = out / "music.bin", out / "wrong.bin"
    subprocess.run([sys.executable, str(PACK), "region", str(whole)], check=True)
    raw = bytearray(whole.read_bytes())
    assert len(raw) == 24576, len(raw)
    raw[12345] ^= 0x10
    wrong.write_bytes(raw)
    subprocess.run([sys.executable, str(BESIDE), "check"], check=True)   # (beside_packed.h is what the sources give now)
    region = {}
    for part, at in (("fm", "0x93000"), ("sounds", "0xF7000")):
        for bad in (0, 1):
            f = out / f"beside_{part}{'_wrong' * bad}.bin"
            subprocess.run([sys.executable, str(BESIDE), "region", part, str(f)], check=True)
            if bad:
                raw = bytearray(f.read_bytes())
                raw[4321] ^= 0x10
                f.write_bytes(raw)
            region[part, bad] = f"data {f} {at}"
    beside = region["fm", 0] + "\n" + region["sounds", 0]
    failed = 0
    for name, script, data, used in (("there", GOOD, f"data {whole} 0xF1000", 63), ("not there", BAD, "", 0),
                                     ("one bit wrong", BAD, f"data {wrong} 0xF1000", 0)):
        stem = name.replace(" ", "_")
        f = out / f"{stem}.txt"
        f.write_text(script.format(data=data, beside=beside, used=used, shot=f"{stem}.png"))
        r = subprocess.run([str(HOST), str(f), str(out)], stdout=subprocess.PIPE, stderr=subprocess.STDOUT, errors="replace")
        bad = [x for x in r.stdout.splitlines() if "FAIL" in x or "rror" in x]
        print(f"{'FAIL' if r.returncode else 'ok'} the music {name}", *bad, sep="\n    ")
        failed += r.returncode != 0
    loud, quiet, dead = "peak_db_min -45", "peak 0", ""
    shots = {}
    for name, fm, sounds in (("all there", region["fm", 0], region["sounds", 0]), ("no FM banks", dead, region["sounds", 0]),
                             ("a wrong bit in the FM banks", region["fm", 1], region["sounds", 0]),
                             ("no sounds", region["fm", 0], dead), ("a wrong bit in the sounds", region["fm", 0], region["sounds", 1])):
        fm_ok, sounds_ok = fm == region["fm", 0], sounds == region["sounds", 0]
        stem = "beside_" + name.replace(" ", "_")
        f = out / f"{stem}.txt"
        f.write_text(SOUNDS.format(beside=fm + "\n" + sounds, told="unsaid" if fm_ok and sounds_ok else "said",
                                   gone=int(not (fm_ok and sounds_ok)), fm=loud if fm_ok else quiet,
                                   sounds=147 if sounds_ok else 84, shot=f"{stem}.png"))
        r = subprocess.run([str(HOST), str(f), str(out)], stdout=subprocess.PIPE, stderr=subprocess.STDOUT, errors="replace")
        bad = [x for x in r.stdout.splitlines() if "FAIL" in x or "rror" in x]
        print(f"{'FAIL' if r.returncode else 'ok'} beside the image: {name}", *bad, sep="\n    ")
        failed += r.returncode != 0
    fm, sounds, wrong_fm, wrong_sounds = (region[k] for k in (("fm", 0), ("sounds", 0), ("fm", 1), ("sounds", 1)))
    cases = (("compiled in", "", "fm sounds"), ("there", f"{fm}\n{sounds}\nmusic_flash 1", "fm sounds"),
             ("no FM banks' region", f"{sounds}\nmusic_flash 1", "sounds"), ("no sounds' region", f"{fm}\nmusic_flash 1", "fm"),
             ("one bit wrong in each", f"{wrong_fm}\n{wrong_sounds}\nmusic_flash 1", ""))

    def speak(job):
        k, bank = job
        stem = f"words_{k}_{bank + 1}"
        f = out / f"{stem}.txt"
        f.write_text(WORDS.format(beside=cases[k][1], turns=bank + 2, bank=bank + 1, wav=f"{stem}.wav"))
        r = subprocess.run([str(HOST), str(f), str(out)], stdout=subprocess.PIPE, stderr=subprocess.STDOUT, errors="replace")
        return job, (out / f"{stem}.wav").read_bytes(), [x for x in r.stdout.splitlines() if "FAIL" in x or "rror" in x], r.returncode
    with ThreadPoolExecutor(4) as pool:
        spoken = {job: rest for job, *rest in pool.map(speak, [(k, b) for k in range(len(cases)) for b in range(6)])}
    for k, (name, _, there) in enumerate(cases):
        bad = []
        for bank in range(6):
            wav, lines, code = spoken[k, bank]
            here = any(bank in WORDS_IN[r] for r in there.split())
            bad += lines
            if code or (wav == spoken[0, bank][0]) != here:
                bad.append(f"WORD BANK {bank + 1}: {'another sound' if here else 'its words, which are not there'}")
        print(f"{'FAIL' if bad else 'ok'} SPEECH's words: {name}", *bad, sep="\n    ")
        failed += bool(bad)
    sys.exit(bool(failed))


if __name__ == "__main__":
    main()
