# SPDX-License-Identifier: MPL-2.0
"""DUB TECHNO C, SMOULDER: the deepest, G minor, 118 BPM, almost ambient but for the kick. One wide chord every other bar, struck and
let go into worn tape, its colour turning over sixteen bars; a bass of two long notes; a glass tone far off, a dotted quarter away
from itself; the hiss comes in like weather. Four soft beats under it, and very little else."""
from studio import *


def piece():
    p = Pattern(bpm=118, swing=54, fx=Fx(hall=52, hall_time=86, tone=36, diffuse=92, mod=66, echo=74, echo_time="1/4.", feedback=72, quality="DIRTY TAPE"))
    own(p, {
        "S1": synth("STRING MCH", auto=1, chord="m9", timbre=58, morph=34, attack=1, decay=70, exp=1, short=0, sustain=0, release=66, cutoff=42, res=40,
                    ftype="LP", env=72, vel=20, drive=40, dtype=TAPE, drift=40, lfo="cutoff", lfo_rate=0, lfo_depth=34, unison=1),
        "S2": synth("ANALOG", auto=1, timbre=50, morph=46, harm=50, attack=6, decay=90, exp=1, short=0, sustain=74, release=34, cutoff=41, res=8,
                    ftype="LADDER", env=52, vel=16, drive=66, dtype=TUBE, drift=10, sub=88, subwave=SINE, suboct=0),
        "S3": synth("WINEGLASS", timbre=40, morph=60, attack=20, decay=86, exp=1, short=0, sustain=30, release=70, cutoff=56, res=10, ftype="LADDER", env=54, drift=40),
        "S4": synth("NOISE", "WARM", auto=1, timbre=96, morph=5, harm=100, attack=70, decay=90, short=0, sustain=100, release=80, cutoff=50, res=16,
                    ftype="BP", lfo="cutoff", lfo_rate=1, lfo_depth=30, drift=20),
        "D1": drum("SYN KICK", "WARM", tune=40, tone=60, decay=72, punch=58, sweep=42, drive=0, click=24, color=26, accent=100),
        "D2": drum("SNARE", "WARM", tune=80, decay=12, tone=54, snappy=38, sdrive=20, click=20, color=36),
        "D3": drum("HI-HAT", "WARM", tone=76, decay=18, clean=40, noise=92, sdrive=44, click=0, color=70),
        "D4": drum("RING HAT", "WARM", tone=74, decay=34, noise=80, sdrive=30, click=0, color=60),
    }, {"S1": (90, 90, 50, 100), "S2": (86, 0, 50), "S3": (60, 90, 50, 80), "S4": (72, 20, 50, 100),
        "D1": (100, 0, 50), "D2": (80, 80, 58), "D3": (86, 14, 44), "D4": (92, 40, 62)})
    p.own.mixer[0].filter = 58
    p.own.mixer[4].filter = 51                                      # (the kick's offset off)

    c = p["S1"]                                                     # (a quarter a step, sixteen bars)
    c.speed, c.length = "1/4", 64
    for i, n, ch, v, cut, dec in ((1, "G2", "m9", 116, 36, 60), (9, "G2", "m9", 110, 39, 66), (14, "D#2", "M9", 84, 38, 58), (17, "G2", "m9", 118, 43, 72), (25, "D#2", "M9", 114, 47, 78),
                                  (33, "G2", "m9", 118, 52, 84), (41, "C3", "m9", 112, 50, 82), (46, "C3", "m9", 82, 46, 70), (49, "G2", "m9", 118, 48, 76), (57, "D3", "m7", 110, 42, 68)):
        c.play(i, n, v, 1, harmonics=CHORD[ch], cutoff=cut + 7, decay=dec)
    c.sidechain = {"source": "D1", "depth": 44, "threshold": 36, "attack": 3, "release": 14, "ratio": 4}

    b = p["S2"]                                                     # (an eighth a step, eight bars)
    b.speed, b.length = "1/8", 64
    for i, n, v, ln in ((1, "G2", 112, 6), (9, "G2", 104, 5), (15, "F2", 88, 1), (17, "G2", 112, 6), (25, "A#2", 106, 4), (30, "A2", 90, 2),
                        (33, "G2", 112, 6), (41, "G2", 104, 5), (47, "F2", 88, 1), (49, "D#2", 114, 7), (57, "F2", 108, 5), (63, "D2", 90, 1)):
        b.play(i, n, v, ln)
    b.sidechain = {"source": "D1", "depth": 70, "threshold": 36, "attack": 2, "release": 12, "ratio": 5}

    s = p["S3"]                                                     # (a quarter a step, twelve bars)
    s.speed, s.length = "1/4", 48
    for i, n, v, ln in ((6, "D5", 96, 2), (22, "A4", 90, 2), (29, "A#4", 84, 3), (42, "G4", 92, 3)):
        s.play(i, n, v, ln, pan=(34, 66)[i // 2 % 2])

    n = p["S4"]                                                     # (half a bar a step, sixteen bars: weather)
    n.speed, n.length = "1/2", 32
    n.play(0, "C6", 88, 32, cutoff=50, vol=66)
    n.lock(1, cutoff=68, vol=92, slide=15)
    n.lock(17, cutoff=50, vol=66, slide=14)
    n.sidechain = {"source": "D1", "depth": 70, "threshold": 36, "attack": 2, "release": 20, "ratio": 5}

    p["D1"].hits("X...X...X...X..." * 4, loud=116)
    for k in (56, 60):                                              # (SEL held: two beats without the kick, the rim into the echo)
        p["D1"].step[k].cond = "NOT FILL"
    q = p["D2"]
    for i, v, cd in ((12, 92, None), (31, 70, "2:2"), (44, 92, None), (59, 76, "1:2"), (57, 98, "FILL"), (62, 92, "FILL")):
        q.hit(i, v, cond=cd, vol=96 if cd == "FILL" else 80)
    q.length = 64
    h = p["D3"]
    for i, v in ((2, 84), (3, 40), (6, 78), (9, 44), (10, 86), (14, 80), (15, 50)):
        h.hit(i, v, micro=6 if i % 2 else 0)
    h.length = 16
    o = p["D4"]                                                     # (twelve sixteenths against sixteen)
    o.hit(4, 72)
    o.hit(11, 52, decay=22)
    o.length = 12
    return Piece("DUB TECHNO", "C", "SMOULDER", {1: p}, Master(drive=18, warmth=46, blend=80, glue=20, attack=54, release=100, high=1.5, gain=9), bars=32, about=__doc__)
