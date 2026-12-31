#!/usr/bin/env python3
"""The manual's moving pictures, and the few still ones tests/screens.txt does not take, from the simulator:

    python3 base/tools/build.py terykons --host
    python3 terykons/docs/img/moving.py [NAME ...]      (none: all of them)

Each starts as tests/screens.txt does (the pattern of its SEQ part) or on a new FM-1. Needs Pillow."""
import subprocess
import sys
import tempfile
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

from PIL import Image

HERE = Path(__file__).resolve().parent
APP = HERE.parents[1]
HOST = APP / "build" / "host" / "terykons_host"
SCREENS = (APP / "tests" / "screens.txt").read_text().split("\n")


def till(shot):
    """tests/screens.txt up to the picture of this name, without its pictures"""
    at = SCREENS.index(f"shot {shot}.png")
    return [l for l in SCREENS[:at] if not l.startswith("shot ")]


def run(lines, d):
    f = Path(d) / "s.txt"
    f.write_text("\n".join(lines) + "\n")
    r = subprocess.run([str(HOST), str(f), d], cwd=d, capture_output=True, text=True)
    bad = [l for l in r.stdout.split("\n") if l.startswith("FAIL") or "line " in l]
    if r.returncode or bad:
        raise SystemExit("\n".join(bad) or r.stderr)


def film(name, n, ms):
    return [x for i in range(n) for x in (f"shot {name}{i:03d}.png", f"wait {ms}")]


def tap(*b):
    return [x for k in b for x in (f"tap {k}", "wait 30")]


def key(k):
    return [f"key {k} down 100 0", "wait 30", f"key {k} up", "wait 30"]


def gif(out, frames, ms):
    """one palette for all the frames, and of each frame only what moved: the smallest of what Pillow writes"""
    w, h = frames[0].size
    all_ = Image.new("RGB", (w, h * len(frames)))
    for i, f in enumerate(frames):
        all_.paste(f, (0, h * i))
    pal = all_.quantize(colors=255, method=Image.Quantize.MEDIANCUT, dither=Image.Dither.NONE)
    p = [f.quantize(palette=pal, dither=Image.Dither.NONE) for f in frames]
    p[0].save(HERE / out, save_all=True, append_images=p[1:], duration=ms, loop=0, optimize=True, disposal=1)


def load(d, name, n):
    return [Image.open(Path(d) / f"{name}{i:03d}.png").convert("RGB") for i in range(n)]


def pair(a, b):
    g = []
    for x, y in zip(a, b):
        im = Image.new("RGB", (490, 240))
        im.paste(x, (0, 0))
        im.paste(y, (250, 0))
        g.append(im)
    return g


def seq_playing(d):                              # one bar at 120: HOME, and the grid
    run(till("screen-seq") + film("a", 50, 40) + ["tap SEQ", "wait 2000"] + film("b", 50, 40), d)
    gif("seq-playing.gif", pair(load(d, "a", 50), load(d, "b", 50)), 40)


def seq_notes(d):                                # one bar: S1's notes, and D1's steps
    s = till("screen-seq-drum")
    run(till("screen-seq-notes") + film("a", 50, 40), d)
    a = load(d, "a", 50)
    run(s + ["wait 400"] + film("b", 50, 40), d)
    gif("seq-notes.gif", pair(a, load(d, "b", 50)), 40)


def home(d, sky, out):
    run(till("screen-night") + [f"sky {sky}", "wait 600"] + film("a", 100, 60) + ["sky 1"], d)
    gif(out, load(d, "a", 100), 60)


def fx_lake(d):                                  # HALL, then ECHO, the pattern dropping into the water
    run(till("screen-fx-hall") + film("a", 60, 40) + tap("FX", "FX") + ["wait 1400"] + film("b", 60, 40), d)
    gif("fx-lake.gif", load(d, "a", 60) + load(d, "b", 60), 40)


def arp_ladder(d):                               # one turn up and down: C E G over two octaves, 1/16
    run(till("screen-arp") + film("a", 25, 50), d)
    gif("arp-ladder.gif", load(d, "a", 25), 50)


def sound_dials(d):                              # the sound page: a knob after a knob easing to its value
    run(["theme 7", "wait 600", "tap EDIT", "wait 900"] + film("a", 10, 30) + ["turn K1 25"] + film("b", 20, 30) +
        ["turn K2 -30"] + film("c", 20, 30) + ["turn K3 -45"] + film("d", 20, 30), d)
    gif("sound-dials.gif", load(d, "a", 10) + load(d, "b", 20) + load(d, "c", 20) + load(d, "d", 20), 30)


# a new FM-1's TECHNO on LIVE, playing
LIVE = ["wait 600"] + tap(*["GLO"] * 8) + ["turn K1 1", "wait 1600", "tap HOME", "wait 60", "press HOME", "wait 60", "tap SEL",
                                           "wait 60", "release HOME", "wait 300", "tap PLAY"]


def live(d):                                     # two bars at 132: the pattern as it is, then CUT 3 held
    run(LIVE + ["wait 7212"] + film("a", 30, 60) + ["key w10 down 100"] + film("b", 31, 60) + ["key w10 up"], d)
    gif("live.gif", load(d, "a", 30) + load(d, "b", 31), 60)


def stills(d):
    kick = ["tap SEQ", "wait 30"] + key(10) + key(0) + key(7) + key(14) + key(21) + key(3) + key(1) + ["tap HOME", "wait 30"]
    duck = ["tap SEL", "wait 200"] + ["tap SEL", "wait 60"] * 3
    d1 = ["turn K1 5", "wait 60", "turn K2 15", "wait 60", "turn K3 -6", "wait 60", "turn K4 -4", "wait 60"]   # the manual's:
    time = ["turn K1 -2", "wait 60", "turn K3 2", "wait 60"]     # DEPTH 90, THRESH -36, RELEASE 160; ATTACK 3, RATIO 6:1
    run(["wait 600", "tap EDIT", "wait 900", "turn K1 5", "wait 160", "shot sound-dials.png"], d)
    run(["wait 600", "turn ALGO 15", "wait 5000", "tap EDIT", "wait 100", "tap EDIT", "wait 100", "tap EDIT", "wait 5000",
         "shot sound-op1.png"], d)
    run(["wait 600"] + kick + duck + d1 + ["turn SELECT 1", "wait 60"] + d1 + ["turn SELECT -1", "wait 60", "tap PLAY",
         "wait 5060", "shot sidechain.png", "tap SEL", "wait 100"] + time + ["wait 4900", "shot pressure.png"], d)
    run(LIVE + ["wait 5000", "key w1 down 100", "wait 60", "key w1 up", "key w4 down 100", "wait 60", "key w4 up",
         "wait 3060", "shot screen-live.png", "tap OCT+", "wait 3000", "key w12 down 100", "wait 500", "shot screen-live-loop.png"], d)
    for n in ("sound-dials", "sound-op1", "sidechain", "pressure", "screen-live", "screen-live-loop"):
        Image.open(Path(d) / f"{n}.png").convert("RGB").save(HERE / f"{n}.png", optimize=True)


ALL = {"seq-playing": seq_playing, "seq-notes": seq_notes, "home-night": lambda d: home(d, 1, "home-night.gif"),
       "home-day": lambda d: home(d, 3, "home-day.gif"), "fx-lake": fx_lake, "arp-ladder": arp_ladder,
       "sound-dials": sound_dials, "live": live, "stills": stills}


def one(n):
    with tempfile.TemporaryDirectory() as d:
        ALL[n](d)
    return n


if __name__ == "__main__":
    with ThreadPoolExecutor(4) as ex:
        for n in ex.map(one, sys.argv[1:] or ALL):
            print(n)
