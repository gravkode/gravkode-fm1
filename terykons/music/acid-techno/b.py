# SPDX-License-Identifier: MPL-2.0
"""ACID TECHNO B, BLACK GOLD: acid house in A minor with an open, swung groove. The 303 is the bass here: a square with its sub, long
low notes held under short high ones, so the line falls back without an attack. Organ stabs answer in its rests, a
vibraphone phrase floats over eight bars, a string pad changes every four: Am9, Fmaj9, Dm9, Gsus4."""
import sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).parent))
from studio import *            # noqa: E402,F403


def sounds():
    return {
        "S1": synth("VA VCF", timbre=70, morph=50, harm=40, extra={0: 0, 1: 0, 2: 0, 3: 100, 4: 100}, attack=0, decay=40, sustain=34, exp=1,
                    release=5, cutoff=24, res=34, ftype="ACID", env=82, key=24, vel=28, drive=54, dtype=TUBE, drift=12, sub=74, subwave=SINE,
                    lfo="cutoff", lfo_rate=0, lfo_depth=10),
        "S2": synth("CHORDS", auto=1, chord="m7", timbre=30, morph=42, attack=0, decay=26, sustain=22, release=9, cutoff=62, res=20,
                    ftype="LADDER", env=62, vel=30, drive=40, dtype=TUBE, drift=16),
        "S3": synth("STRING MCH", "WARM", auto=1, chord="m9", timbre=64, morph=34, attack=30, decay=80, sustain=96, release=44, cutoff=58, res=8,
                    lfo="cutoff", lfo_rate=1, lfo_depth=14, drift=44, drive=24, dtype=TAPE),
        "S4": synth("VIBE 1", timbre=62, morph=56, attack=0, decay=60, sustain=70, release=26, drift=20, drive=24, dtype=TAPE),
        "D1": drum("KICK", "CLUB", tune=43, tone=60, decay=44, punch=78, sweep=56, drive=70, click=70, color=48),
        "D2": drum("SYN SNARE", "WARM", tune=52, decay=40, tone=58, snappy=84, sdrive=26, click=30, color=54, body=36),
        "D3": drum("HI-HAT", "CLUB", tone=90, decay=16, clean=80, noise=72, sdrive=8, click=14, color=84),
        "D4": drum("HI-HAT", "CLUB OPEN", tone=87, decay=54, clean=76, noise=76, sdrive=14)}


def bass(t, root="A2"):
    """n! an accent, n, a soft one; the held notes under the short ones after"""
    line = ("0! . 0, 0 . 12! . 10, . . 0 3! - . 0, 5 " "0! . 0, 0 . 12! . 5, . . 10 12! . 10, 5 3 "
            "0! . 0, 0 . 12! . 10, . . 0 3! - . 0, 5 " "0! . 0, 3 . 5! . 10, . 12! - 10, 5 3! - 0,").split()
    base = note(root)
    for i, c in enumerate(line):
        if c == "-":
            t.step[last].len += 1
        elif c != ".":
            hard, soft = c[-1] == "!", c[-1] == ","
            t.play(i, base + int(c.rstrip("!,")), 127 if hard else 88 if soft else 108)
            if hard:
                t.lock(i, env_amt=90, decay=28, resonance=60)
            last = i
    t.length = len(line)
    for i, ln in ((3, 4), (10, 3), (19, 4), (35, 4), (42, 3), (51, 4)):   # (held under the accent: the voice falls back to it)
        t.step[i].len = ln
    return t


def piece():
    p = Pattern(bpm=130, swing=58, fx=Fx(hall=28, hall_time=44, tone=58, diffuse=74, mod=45, echo=26, echo_time="1/8.", feedback=36))
    own(p, sounds(), {"S1": (96, 8, 50), "S2": (82, 46, 38, 70), "S3": (49, 54, 50, 100), "S4": (50, 60, 62, 60),
                      "D1": (50, 0, 50), "D2": (69, 28, 50), "D3": (75, 6, 40), "D4": (75, 12, 60)})
    p.own.mixer[2].filter = 60
    p.own.mixer[4].filter, p.own.mixer[4].resonance = 61, 55        # (the kick's body: a ring over its note, at 90 to 180 Hz)

    a = bass(p["S1"])
    for s in a.on():                                                # (two bars low, one open, one closing again)
        k = s.index
        a.lock(k, cutoff=round(24 + 10 * k / 31 if k < 32 else 38 + 10 * (k - 32) / 15 if k < 48 else 48 - 24 * (k - 48) / 15))
    for i, n, v, c in ((13, 12, 96, "2:2"), (45, 10, 100, "2:2"), (52, 12, 108, "2:2"), (56, 15, 112, "2:2")):
        a.play(i, note("A2") + n, v, 1, cutoff=40, env_amt=88, cond=c)
    for i, n in ((4, 12), (29, 15), (33, 12)):
        a.play(i, note("A2") + n, 118, 1, cutoff=44, cond="FILL", ratchet=3)
    a.sidechain = {"source": "D1", "depth": 50, "threshold": 34, "attack": 1, "release": 4, "ratio": 5}

    c = p["S2"]                                                     # (Am7: at home over all four of the pad's chords)
    for i, v in ((6, 112), (9, 88), (22, 108), (25, 92), (29, 78), (38, 112), (41, 88), (54, 108), (57, 96), (62, 84)):
        c.play(i, "A3", v, 1, cutoff=54 + (i * 7) % 16)
    c.step[29].cond, c.step[62].cond = "2:2", "1:2"
    c.length = 64
    c.sidechain = {"source": "D1", "depth": 40, "threshold": 36, "attack": 2, "release": 8, "ratio": 4}

    d = p["S3"]
    d.speed, d.length = "1/4", 64
    for i, n, ch in ((0, "A3", "m9"), (16, "F3", "M9"), (32, "D3", "m9"), (48, "G3", "sus4")):
        d.play(i, n, 96, 16, harmonics=CHORD[ch])
    d.sidechain = {"source": "D1", "depth": 78, "threshold": 34, "attack": 2, "release": 18, "ratio": 6}

    e = p["S4"]                                                     # (an eighth a step: eight bars, twice over the pad's round)
    e.speed, e.length = "1/8", 64
    for i, n, v, ln in ((3, "E5", 88, 1), (5, "G5", 96, 2), (9, "A5", 104, 3), (19, "E5", 84, 1), (21, "D5", 94, 2), (25, "A4", 88, 4),
                        (35, "E5", 88, 1), (37, "G5", 98, 2), (41, "A5", 108, 3), (51, "G5", 86, 1), (53, "E5", 92, 2), (57, "D5", 90, 4)):
        e.play(i, n, v, ln)

    k = p["D1"]
    k.hits("X...X...X...X..." * 4, loud=120)
    for i in (12, 28, 44):
        k.step[i].cond = "NOT FILL"
    k.step[60].cond = "1:2"                                         # (the congas have the last beat of every eighth bar)
    s = p["D2"]                                                     # (the clap; tuned congas and a rim between its beats)
    s.hits("....X.......X..." * 4, loud=114)
    for i, t, v in ((3, 92, 84), (7, 82, 96), (10, 92, 70), (19, 92, 84), (22, 97, 92), (23, 92, 70), (35, 92, 84), (39, 82, 96), (42, 92, 70),
                    (51, 92, 84), (54, 97, 90), (55, 82, 96), (58, 92, 78)):
        s.hit(i, v, sound=("SYN KICK", "WARM"), tune=t, decay=26, tone=54, send=22, pan=62 if t > 90 else 38, micro=3)
    for i, v in ((15, 52), (31, 62), (47, 52)):
        s.hit(i, v, sound=("SNARE", "WARM"), tune=72, decay=12, snappy=30, send=36, pan=44, micro=3)
    for i, t, v in ((61, 82, 88), (62, 92, 96), (63, 97, 108)):
        s.hit(i, v, sound=("SYN KICK", "WARM"), tune=t, decay=26, tone=54, send=30, pan=62 if t > 90 else 38, cond="2:2", ratchet=2 if i == 63 else 1)
    for bar in (0, 16, 32):
        for i, v, r in ((11, 84, 1), (13, 98, 2), (14, 112, 2)):
            s.hit(bar + i, v, cond="FILL", ratchet=r)
    h = p["D3"]
    h.hits("x.XxxoXox.XxxoXo" "x.XxxoXox.XxooXx", loud=100, soft=70, ghost=46)
    for e in h.on():
        h.lock(e.index, decay=(16, 14, 24, 13)[e.index % 4])
    o = p["D4"]
    o.hits("..X...X...X...X." * 4, loud=106)
    o.lock(62, decay=74)
    return Piece("ACID TECHNO", "B", "BLACK GOLD", {1: p}, Master(drive=32, warmth=20, blend=90, glue=30, attack=44, release=100, gain=8.5),
                 bars=24, about=__doc__)
