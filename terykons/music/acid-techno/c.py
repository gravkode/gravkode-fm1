# SPDX-License-Identifier: MPL-2.0
"""ACID TECHNO C, BLACK GOLD: two acid lines talk in B flat Phrygian, hard and driven. The low one is a square through two resonant
filters with a clip between them; the high one slides over an octave and two. A bar each, half a bar each, then both in octaves;
a metal pluck goes round in seven steps over the four."""
import sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).parent))
from studio import *            # noqa: E402,F403
from acid303 import acid        # noqa: E402

LOW = ("0! . 0, 0 . 3! 0, . 0 . 12! . 0, 0 1! . |"
       "0, . . . . . 0, . . . 0, . . 0, . . |"
       "0! . 0, 3! . 5 0, . . . . . 0, . 0, . |"
       "0! 0, . 1! . 3! . 6! . 5! . 3 1! . 0! .")
HIGH = (". . . . . . . . . . . . . . 10 >12 |"
        "7! . 0, 12! >7 . 3 . 10! >12 . 0, 1! >0 . 3, |"
        ". . . . . . . . 12! >24 >12 . 7, 10! >7 . |"
        "0! 0, . 1! . 3! . 6! . 5! . 3 1! >0 - .")


def sounds():
    return {
        "S1": synth("VA VCF", timbre=36, morph=50, harm=92, extra={0: 0, 1: 0, 2: 0, 3: 100, 4: 100}, attack=0, decay=36, sustain=36, exp=1,
                    release=4, cutoff=40, res=26, ftype="ACID", env=82, key=20, vel=24, drive=86, dtype=DIRTY, drift=6),
        "S2": synth("ANALOG", timbre=14, morph=64, harm=50, extra={0: 100, 3: 100}, attack=0, decay=40, sustain=32, exp=1, release=5, cutoff=34,
                    res=44, ftype="ACID", env=82, key=30, vel=24, drive=70, dtype=TUBE, drift=8, lfo="cutoff", lfo_rate=0, lfo_depth=10),
        "S3": synth("ANALOG", timbre=0, morph=40, harm=50, extra={3: 100, 4: 0}, attack=0, decay=18, sustain=74, release=3, cutoff=46, res=10,
                    ftype="LADDER", env=58, vel=16, drive=84, dtype=TUBE, sub=100),
        "S4": synth("RING DING", timbre=52, morph=40, attack=0, decay=24, sustain=20, exp=1, release=10, cutoff=70, res=20, ftype="BP", drive=50,
                    dtype=DIRTY, drift=10, lfo="cutoff", lfo_rate=2, lfo_depth=20),
        "D1": drum("KICK", "CLUB", tune=45, tone=74, decay=40, punch=86, sweep=60, drive=96, click=84, color=54),
        "D2": drum("SYN SNARE", "INDUSTRIAL", tune=52, decay=36, tone=58, snappy=82, sdrive=50, click=40, color=58, body=44),
        "D3": drum("HI-HAT", "INDUSTRIAL", tone=92, decay=16, clean=60, noise=76, sdrive=14, click=18, color=88),
        "D4": drum("RING HAT", "INDUSTRIAL OPEN", tone=90, decay=44, noise=70, sdrive=14)}


def piece():
    p = Pattern(bpm=138, swing=50, fx=Fx(hall=24, hall_time=40, tone=44, diffuse=70, mod=30, echo=32, echo_time="1/8.", feedback=44, quality="DIRTY TAPE"))
    own(p, sounds(), {"S1": (82, 8, 42), "S2": (79, 24, 60), "S3": (83, 0, 50), "S4": (72, 50, 34),
                      "D1": (48, 0, 50), "D2": (59, 22, 50), "D3": (77, 5, 42), "D4": (70, 10, 58)})
    p.own.mixer[4].filter, p.own.mixer[4].resonance = 63, 60        # (the kick's body: a ring over its note, at 90 to 180 Hz)
    p.own.mixer[0].filter = 58
    p.own.mixer[1].filter = 62

    a = p["S1"]                                                     # (its first filter climbs with the talk: TIMBRE; it closes to listen)
    for i in acid(a, LOW, "A#2", vel=108, soft=86, slides=False, accent=dict(env_amt=90, decay=26)):
        a.lock(i, timbre=(30 + i // 3 if i < 16 else 24 if i < 32 else 34 + (i - 32) // 2 if i < 48 else 38 + (i - 48)))
    for i, n, v, c in ((20, 0, 92, "2:2"), (23, 1, 100, "2:2"), (41, 3, 104, "2:2")):
        a.play(i, note("A#2") + n, v, 1, timbre=30, cond=c)
    a.sidechain = {"source": "D1", "depth": 30, "threshold": 36, "attack": 1, "release": 4, "ratio": 4}

    b = p["S2"]
    on = acid(b, HIGH, "A#3", vel=106, soft=84, accent=dict(env_amt=90, resonance=62, flt_type="DIRTY"), slid=dict(decay=82, timbre=0))
    for i in on:
        b.lock(i, cutoff=(30 if i < 16 else 28 + (i - 16) if i < 32 else 42 if i < 48 else 34 + (i - 48)))
    for i in on:                                                    # (every other pass the riff breaks off into a siren: two octaves up)
        if i > 56:
            b.step[i].cond = "1:2"
    b.step[61].cond = "1:2"
    b.play(56, "A#3", 124, 8, timbre=0, decay=100, sustain=90, cutoff=40, cond="2:2")
    b.lock(58, harmonics=98, cutoff=66, slide=6, cond="2:2")
    for t, i, n in ((a, 7, 12), (a, 39, 12), (b, 23, 19), (b, 43, 19)):
        t.play(i, note("A#2" if t is a else "A#3") + n, 120, 1, cutoff=44, cond="FILL", ratchet=3)
    b.sidechain = {"source": "D1", "depth": 24, "threshold": 36, "attack": 1, "release": 4, "ratio": 4}

    c = p["S3"]
    c.line(".000.000.000.000", root="A#2", vel=100)
    for s in c.on():
        s.vel = (0, 88, 100, 114)[s.index % 4]
    c.sidechain = {"source": "D1", "depth": 88, "threshold": 32, "attack": 1, "release": 3, "ratio": 8}

    d = p["S4"]                                                     # (seven steps over the four)
    for i, n, v, k in ((0, "A#4", 112, 74), (3, "F4", 88, 60), (5, "G#4", 100, 68)):
        d.play(i, n, v, 1, cutoff=k)
    d.length = 7

    k = p["D1"]
    k.hits("X...X...X...X..." "X...X...X...X.o." "X...X...X...X..." "X...X...X...X...", loud=124, ghost=70)
    for i in (12, 28, 44):
        k.step[i].cond = "NOT FILL"
    k.step[56].cond = k.step[60].cond = "1:2"
    q = p["D2"]
    q.hits("....X.......X..." * 3 + "....X.......X.xx", loud=116, soft=84)
    for i, t, v in ((3, 78, 74), (7, 88, 92), (10, 78, 70), (19, 78, 74), (23, 88, 92), (25, 82, 66), (26, 78, 84), (35, 78, 74), (39, 88, 96),
                    (42, 78, 70), (47, 82, 84), (51, 78, 78), (55, 88, 100)):   # (struck metal between its beats)
        q.hit(i, v, sound=("RING HAT", "INDUSTRIAL"), tune=t, decay=22, send=34, pan=38 if t < 80 else 64, micro=3, vol=62)
    for i, v, r in ((57, 70, 1), (59, 82, 2), (61, 94, 2), (63, 112, 4)):
        q.hit(i, v, cond="2:2", ratchet=r)
    for bar in (0, 16, 32):
        for i, v, r in ((11, 84, 2), (13, 98, 2), (14, 112, 4)):
            q.hit(bar + i, v, cond="FILL", ratchet=r)
    h = p["D3"]
    h.hits("xoXoxoXoxoXoxoXo" * 2, loud=104, soft=70, ghost=50)
    for s in h.on():
        h.lock(s.index, decay=(14, 10, 32, 10)[s.index % 4])
    h.step[31].ratchet = 2
    o = p["D4"]
    o.hits("..X...X...X...X." * 4, loud=108)
    for s in o.on():
        o.lock(s.index, decay=34 + (s.index // 16) * 7)
    o.step[62].cond = "1:2"
    return Piece("ACID TECHNO", "C", "BLACK GOLD", {1: p}, Master(drive=32, warmth=20, blend=90, glue=30, attack=44, release=100, gain=8.5),
                 bars=24, about=__doc__)
