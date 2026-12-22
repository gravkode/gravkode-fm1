#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
"""The demos of factory.json with their LIVE sets (live.json), played on the LIVE page of the simulator as hands would:

    live_play.py check               each scene and macro alone, eight bars of each: loudness, peak, low correlation
    live_play.py play [--out DIR]    a performance of 32 bars for each, for the page to listen to (studio.py page)

The demos come from the image itself (a new FM-1), so build the simulator after pack.py write."""
import argparse
import json
import sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import pack
import studio
from studio import FlashImage, measure, simulate

WHITE = (0, 2, 4, 6, 7, 9, 11, 12, 14, 16, 18, 19, 21, 23, 24, 26)
MORPH, FILTER, SPACE, HEAT = "K1", "K2", "K3", "K4"


def key(n):
    return [f"key {WHITE[n]} down 100 0", "wait 30", f"key {WHITE[n]} up"]


def start(d):
    """a new FM-1 with its demos, demo d (0..4) picked, its LIVE set taken, scene A"""
    return ["wait 600", "demos_new 1", "power", "wait 6000", "press HOME", "wait 60", *key(d), "wait 60", "release HOME", "wait 1500",
            f"expect pattern {d}", "press HOME", "wait 60", "tap SEL", "release HOME", "wait 200", "expect page 33",
            "press EDIT", "wait 50", *key(8 + d), "wait 60", "release EDIT", "wait 100", "expect live_scenes 3", *key(0), "wait 500",
            "expect live_on 1"]


class Hands:
    """what is done at which bar, to the millisecond: a spin takes one, a key 30"""

    def __init__(self, bar):
        self.bar, self.at, self.lines = bar, 0, []

    def until(self, bars):
        n = round(bars * self.bar) - self.at
        assert n >= 0, f"late for bar {bars}"
        if n:
            self.lines.append(f"wait {n}")
            self.at += n
        return self

    def key(self, n):
        self.lines += key(n)
        self.at += 30
        return self

    def spin(self, knob, by):
        self.lines.append(f"spin {knob} {by}")
        self.at += 1
        return self

    def ramp(self, knob, by, since, to, step=2):
        n = abs(by) // step
        for i in range(n):
            self.until(since + (to - since) * (i + 1) / n - 0.002).spin(knob, step if by > 0 else -step)
        return self


def run(lines, out, name):
    rc, text = simulate(FlashImage(), "\n".join(lines) + "\n", out)
    if rc:
        raise SystemExit(f"{name}: the simulator refused\n{text[-1500:]}")
    return text


def check(files, out):
    states = {"A": [], "B": key(1), "SPACE": ["spin K3 100"], "HEAT": ["spin K4 100"], "B, SPACE, HEAT": key(1) + ["spin K3 100", "spin K4 100"],
              "FILTER -40": ["spin K2 -40"], "FILTER +40": ["spin K2 40"]}
    jobs = []
    for d, (f, p) in enumerate(files):
        bar = 240000 / next(iter(p.patterns.values())).bpm
        for s, do in states.items():
            jobs.append((d, p, s, start(d) + do + ["wait 900", f"usbwav live{d}{len(jobs)}.wav", "tap PLAY", f"wait {round(8 * bar)}",
                                                  "tap PLAY", "wait 300", "usbwavstop"], f"live{d}{len(jobs)}.wav"))

    def one(j):
        run(j[3], out, j[1].name)
        m = measure(out / j[4])
        (out / j[4]).unlink()
        return m
    with ThreadPoolExecutor(6) as pool:
        for (d, p, s, _, _), m in zip(jobs, pool.map(one, jobs)):
            print(f"{p.style:12} {s:15} LUFS {m['lufs_i']:6.1f}  TP {m['true_peak_db']:5.1f}  low corr {m['correlation_low']:.2f}  clip {m['clipped']}")


def play(files, out):
    def one(j):
        d, p = j
        q = next(iter(p.patterns.values()))
        bar = 240000 / q.bpm
        name = f"{p.style.lower().replace(' ', '-')}-live"
        h = Hands(bar)
        h.ramp(MORPH, 100, 8, 16)                                          # A to B
        h.until(20).key(6).ramp(FILTER, 36, 20, 22).ramp(SPACE, 60, 22, 24)   # BREAK
        h.until(24).key(7).spin(FILTER, -36).spin(SPACE, -60).ramp(HEAT, 80, 24, 28)   # FULL, warmer
        h.ramp(HEAT, -80, 28, 30).ramp(MORPH, -100, 30, 32).until(32)
        lines = start(d) + [f"usbwav {name}.wav", "tap PLAY", *h.lines, "tap PLAY", "wait 2500", "usbwavstop", "expect seq_skip 0"]
        text = run(lines, out, name)
        raw = out / f"{name}.wav"
        wav = out / f"{name}.2ch.wav"
        studio.subprocess.run(["ffmpeg", "-v", "error", "-y", "-i", str(raw), "-af", "pan=stereo|c0=c0|c1=c1", "-c:a", "pcm_s16le", str(wav)], check=True)
        wav.replace(raw)
        m = measure(raw)
        info = dict(style=p.style, variant="LIVE", title=p.title, about="", bpm=q.bpm, seconds=round(32 * bar / 1000, 2), bars=32,
                    engines=p.engines(), master=p.master.__dict__, patterns=1, load=studio.load_guess(p), mix=m, song=False, stems={},
                    swing=q.swing, locks=[len(q.locks)])
        (out / f"{name}.json").write_text(json.dumps(info))
        return f"{name}: LUFS {m['lufs_i']:.1f}, TP {m['true_peak_db']:.1f}, clip {m['clipped']}; {text.strip().splitlines()[-1]}"
    with ThreadPoolExecutor(5) as pool:
        for line in pool.map(one, enumerate(p for _, p in files)):
            print(line)


def main():
    a = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    a.add_argument("what", choices=["check", "play"])
    a.add_argument("--out", default=str(studio.HERE / "out"))
    o = a.parse_args()
    out = Path(o.out)
    out.mkdir(parents=True, exist_ok=True)
    files = []
    for name, title, song, demo in pack.factory():       # (the demo alone, out of its song)
        files.append((name, studio.Piece(name, "LIVE", title, {1: song.patterns[demo]}, song.master)))
    (check if o.what == "check" else play)(files, out)


if __name__ == "__main__":
    main()
