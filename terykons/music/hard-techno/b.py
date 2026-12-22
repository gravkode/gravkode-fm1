# SPDX-License-Identifier: MPL-2.0
"""HARD TECHNO B, REDLINE: schranz at 154 on A. A short dry kick and a galloping bass on the two sixteenths before each beat;
a chopped loop of drum-machine toms, snares and clangs squeezed by the kick; one filtered minor chord, cut up and swept over
eight bars, with a tritone at the turn; steam rising out of the pipes, a ride on the beats in
every other round."""
from studio import *

CLANG, SNAP, RIM = ("HI-HAT", "INDUSTRIAL"), ("SNARE", "INDUSTRIAL"), ("SNARE", "WARM")


def piece():
    p = Pattern(bpm=154, swing=50, fx=Fx(hall=16, hall_time=34, tone=50, diffuse=60, mod=30, echo=20, echo_time="1/8", feedback=36,
                                         quality="DIRTY TAPE"))
    own(p, {
        "S1": synth("STRING MCH", auto=1, chord="m9", timbre=70, morph=50, attack=0, decay=15, sustain=30, release=5, cutoff=62, res=44,
                    ftype="DIRTY", env=60, vel=30, drive=78, dtype=DIRTY, drift=12, lfo="cutoff", lfo_rate=2, lfo_depth=34),
        "S2": synth("MORHOL TB1", timbre=56, morph=50, attack=0, decay=26, sustain=80, release=3, cutoff=62, res=26,
                    ftype="LADDER", env=60, vel=36, drive=84, dtype=DIRTY),
        "S3": synth("SYNDM 25.8", timbre=62, morph=44, attack=0, decay=10, sustain=0, release=8, drive=60, dtype=DIRTY),
        "S4": synth("NOISE", auto=1, timbre=100, morph=12, harm=85, attack=6, decay=40, sustain=100, release=6, cutoff=40, res=44,
                    ftype="LP", env=50),
        "D1": drum("KICK", "INDUSTRIAL", tune=43, tone=96, decay=36, punch=100, sweep=86, drive=90, click=100, color=66, level=100),
        "D2": drum("SNARE", "INDUSTRIAL", tune=54, decay=30, level=84),
        "D3": drum("HI-HAT", "INDUSTRIAL", tone=90, decay=14, noise=62, sdrive=56, level=100),
        "D4": drum("HI-HAT", "INDUSTRIAL OPEN", tone=86, decay=44, level=100),
    }, {"S1": (61, 26, 46, 60), "S2": (100, 0, 50), "S3": (65, 20, 56, 20), "S4": (48, 30, 50, 90),
        "D1": (58, 0, 50), "D2": (61, 18, 50), "D3": (49, 0, 42), "D4": (60, 6, 58)})
    p.own.mixer[1].filter, p.own.mixer[2].filter = 56, 63           # (the bass and the toms off the kick)
    p.own.mixer[4].filter, p.own.mixer[4].resonance = 62, 58        # (the kick's body: a ring over its note, at 90 to 180 Hz)

    b = p["S2"]                                                     # the gallop
    b.line("..00..00..00..00" "..00..00..00..03" "..00..00..00..00" "..00..00..06..63", root="A1", vel=100)
    for s in b.on():
        s.vel = 118 if s.index % 4 == 2 else 94
    b.sidechain = {"source": "D1", "depth": 70, "threshold": 46, "attack": 0, "release": 3, "ratio": 8}

    c = p["S1"]                                                     # the loop, cut up: A minor, F over A, the turn on C minor over A
    for bar, (n, ch) in enumerate((("A3", "m9"), ("A3", "m9"), ("F3", "M7"), ("A3", "m9"))):
        for i, v, tb in ((2, 114, 70), (5, 94, 70), (7, 106, 84), (10, 118, 70), (13, 92, 56), (14, 108, 84)):
            if bar < 3 or i < 10:
                c.play(16 * bar + i, n, v, 1, harmonics=CHORD[ch], timbre=tb)
    for i, v, r in ((58, 118, 1), (60, 112, 1), (62, 124, 2)):
        c.play(i, "C4", v, 1, harmonics=CHORD["m"], timbre=84, ratchet=r)
    c.length = 64
    for i, cd in ((13, "NOT 1ST"), (21, "1:2"), (29, "2:2"), (37, "1:2"), (39, "2:2"), (45, "2:2")):
        c.step[i].cond = cd
    c.play(24, "A3", 100, 1, harmonics=CHORD["m9"], timbre=70, ratchet=2, cond="4:4")
    c.sidechain = {"source": "D1", "depth": 60, "threshold": 42, "attack": 0, "release": 7, "ratio": 6}

    t = p["S3"]                                                     # the toms: three bars in threes, a fourth that falls
    for i, n, v in ((3, "A3", 104), (6, "C4", 92), (9, "A3", 110), (11, "D#4", 86), (14, "C4", 98)):
        for bar in range(4):
            t.play(16 * bar + i, n, v)
    for i, n, v, r in ((59, "D#4", 104, 1), (60, "C4", 108, 2), (62, "A3", 116, 2)):
        t.play(i, n, v, 1, ratchet=r)
    for i, n, v, cd in ((13, "A3", 84, "2:2"), (24, "D#4", 96, "3:4"), (29, "A3", 100, "2:2"), (40, "C4", 92, "4:4")):
        t.play(i, n, v, 1, cond=cd)
    t.length = 64
    t.sidechain = {"source": "D1", "depth": 60, "threshold": 44, "attack": 0, "release": 5, "ratio": 6}

    w = p["S4"]                                                     # the steam (a beat a step, sixteen bars): a short rise, a long one
    w.speed, w.length = "1/4", 64
    w.play(22, "A4", 92, 8, cutoff=34)
    w.lock(23, cutoff=78, slide=7)
    w.play(46, "A4", 106, 16, cutoff=26)
    w.lock(47, cutoff=100, slide=15)
    w.sidechain = {"source": "D1", "depth": 80, "threshold": 38, "attack": 0, "release": 9, "ratio": 8}

    k = p["D1"]
    k.hits("X...X...X...X..." "X...X...X...X..." "X...X...X...X..." "X...X...X...X.xx", loud=124, soft=104)
    k.step[62].cond = k.step[63].cond = "2:2"
    k.step[56].cond = k.step[60].cond = "1:2"                       # (every eighth bar two beats without it)
    k.step[48].cond = k.step[52].cond = "NOT FILL"

    q = p["D2"]                                                     # the chopped snare: a rim on every gap, the backbeat over it
    q.hits("..o.X.oo..o.X..o" "..o.X.oo.oo.X.o." "..o.X.oo..o.X..o" "..o.X.oo.xo.X.xX", loud=118, soft=100, ghost=74)
    for s in q.on():
        if s.vel < 80:
            q.lock(s.index, sound=CLANG if s.index % 8 in (2, 6) else RIM, pan=36 if s.index % 8 == 2 else 62)
    for i, n in ((54, 2), (57, 3), (59, 4), (61, 6)):
        q.hit(i, 112, cond="FILL", ratchet=n)

    h = p["D3"]
    h.hits("xoXoxoXoxoXoxoXo" * 4, loud=106, soft=84, ghost=62)
    h.step[15].ratchet, h.step[47].ratchet = 2, 2
    p["D4"].hits("..X...X...X...X." "..X...X...X...X." "..X...X...X...X." "..X...X...X...XX", loud=118)
    p["D4"].hit(0, 108, cond="1:2", decay=94, tone=80, send=50, pan=50)
    for i in range(4, 48, 4):                                       # (a ride on the beats: every other round)
        p["D4"].hit(i, 100, cond="2:2", sound=("RING HAT", "INDUSTRIAL"), tone=62, decay=40, pan=64)
    for n, d in (("D2", 30), ("D3", 45), ("D4", 45)):
        p[n].sidechain = {"source": "D1", "depth": d, "threshold": 42, "attack": 0, "release": 5, "ratio": 4}
    return Piece("HARD TECHNO", "B", "REDLINE", {1: p}, Master(drive=44, warmth=22, blend=90, glue=44, attack=26, release=100, gain=7.5),
                 bars=16, about=__doc__)
