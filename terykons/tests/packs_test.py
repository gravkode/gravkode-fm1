#!/usr/bin/env python3
"""(1.7) The factory packs. First the files as they are (music/packs.py check --quick): the packs are what it writes, byte for
byte, and the site's list and words fit them. Then the packs page's own code (web/packs/logic.js) puts them into the
simulator and takes them out, over the companion's protocol: a new FM-1, a full one, one with its owner's song, a failure
and a pulled cable in the middle, undo, undo after the owner worked on the pack's patterns (packs_test.mjs says what else).
That part needs node; without it the test says so and checks the files alone. About ten seconds.
    python3 terykons/tests/packs_test.py [OUTDIR]     the simulator: TERYKONS_HOST, else terykons/build/host/terykons_host"""
import json
import os
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
APP = ROOT / "terykons"
os.environ.setdefault("TERYKONS_HOST", str(APP / "build" / "host" / "terykons_host"))
sys.path.insert(0, str(APP / "music"))
import packs                             # noqa: E402
import patternfile as pf                 # noqa: E402


def images(to):
    """the FM-1s: new (its six demos, as the firmware lays them), full, and one with patterns 7 and 9 and a song of its owner's"""
    to.mkdir()
    rc, text = pf.simulate(pf.FlashImage(), "wait 600\ndemos_new 1\npower\nwait 6000\nexpect patterns_used 63\nflash_dump out:new.bin\n", to)
    if rc or not (to / "new.bin").exists():
        sys.exit(f"FAIL {pf.host()} is not a new FM-1 of 1.7 with its six demos (build it anew?):\n{text[-600:]}")
    new = pf.FlashImage.load(to / "new.bin")
    own = pf.Pattern(bpm=99)
    own["D1"].hits("X...x...X...x...")
    full = pf.FlashImage(new.b)
    for n in range(7, 17):
        own.tracks[0].line("0" + "." * n, root="C3")
        full.put_pattern(n, own)
    full.save(to / "full.bin")
    owner = pf.FlashImage(new.b)
    for n in (7, 9):
        owner.put_pattern(n, own)
    owner.put_song(pf.Song([pf.Row(7, 4), pf.Row(9, 2, "D1"), pf.Row(12, 1)], "STOP"))      # (12 is empty: theirs all the same)
    owner.save(to / "owner.bin")


def main(out):
    quick = subprocess.run([sys.executable, str(APP / "music" / "packs.py"), "check", "--quick"], capture_output=True, text=True)
    print(("ok   " if not quick.returncode else "FAIL ") + (quick.stdout + quick.stderr).strip(), flush=True)
    node = shutil.which("node")
    if not node:
        print("no node here: the page's code was not run")
        sys.exit(quick.returncode)
    site = out / "site"                      # (the modules where the site has them: each finds the others by its address)
    for src, name in ((ROOT / "base/web/companion", "companion"), (APP / "web/packs", "packs")):
        shutil.copytree(src, site / name)
    shutil.copy(ROOT / "base/web/fm1ports.js", site / "fm1ports.js")
    (site / "package.json").write_text('{"type": "module"}')
    images(out / "images")
    ids = [p["id"] for p in packs.PACKS]
    songs = {}
    for i in ids:
        m, pats = packs.opened((packs.FILES / f"{i}.zip").read_bytes())
        if m.get("song"):
            songs[i] = list(packs.song_bytes(m, {p: 7 + k for k, p in enumerate(pats)}))
    (out / "job.json").write_text(json.dumps(dict(host=str(pf.host()), out=str(out), site=str(site), images=str(out / "images"), packs=str(packs.FILES), ids=ids, songs=songs,
                                                  demos=json.loads(packs.LIST.read_text(encoding="utf-8"))["demos"])))
    r = subprocess.run([node, str(APP / "tests" / "packs_test.mjs"), str(out / "job.json")], timeout=120)
    sys.exit(bool(quick.returncode or r.returncode))


if __name__ == "__main__":
    if len(sys.argv) > 1:
        work = Path(sys.argv[1]) / "packs"
        shutil.rmtree(work, ignore_errors=True)
        work.mkdir(parents=True)
        main(work)
    with tempfile.TemporaryDirectory() as tmp:
        main(Path(tmp))
