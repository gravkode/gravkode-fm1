# SPDX-License-Identifier: MPL-2.0
"""HARD TECHNO C, REDLINE: industrial at 145 in G minor. Four bars of broken kicks with a slow snare, four of straight ones; a
wide stab of detuned saws carries the melody through i, VI, iv and a dominant with its F sharp; a growling FM bass speaks in
the holes of the kick; struck iron and a string machine far behind."""
from studio import *

CLANG, RIM = ("HI-HAT", "INDUSTRIAL"), ("SNARE", "INDUSTRIAL")


def piece():
    p = Pattern(bpm=145, swing=50, fx=Fx(hall=32, hall_time=60, tone=48, diffuse=78, mod=50, echo=24, echo_time="1/8.", feedback=38))
    own(p, {
        "S1": synth("SWARM", auto=1, timbre=56, morph=88, harm=18, attack=0, decay=30, sustain=34, release=12, cutoff=66, res=18,
                    ftype="LADDER", env=66, vel=34, drive=70, dtype=DIRTY, drift=16, sub=72, subwave=SQUARE, suboct=0),
        "S2": synth("S.BAS 27.7", timbre=60, morph=52, attack=0, decay=26, sustain=74, release=4, cutoff=60, res=30,
                    ftype="DIRTY", env=62, vel=36, drive=84, dtype=DIRTY, lfo="cutoff", lfo_rate=30, lfo_depth=8),
        "S3": synth("MODAL", auto=1, timbre=78, morph=44, harm=74, attack=0, decay=22, sustain=6, release=14, drive=0),
        "S4": synth("STRING MCH", "WARM", auto=1, chord="m", timbre=60, morph=44, attack=16, decay=80, sustain=94, release=30, cutoff=64, res=10,
                    drive=0, drift=36),
        "D1": drum("KICK", "INDUSTRIAL", tune=39, tone=94, decay=46, punch=100, sweep=84, drive=90, click=94, color=56, level=100),
        "D2": drum("SNARE", "INDUSTRIAL", tune=48, decay=44, level=100),
        "D3": drum("HI-HAT", "INDUSTRIAL", tone=88, decay=16, noise=60, sdrive=44, level=100),
        "D4": drum("RING HAT", "INDUSTRIAL OPEN", tone=86, decay=50, level=100),
    }, {"S1": (52, 46, 50, 70), "S2": (87, 0, 50), "S3": (35, 50, 62, 40), "S4": (50, 40, 50, 100),
        "D1": (60, 0, 50), "D2": (55, 34, 50), "D3": (45, 6, 40), "D4": (52, 12, 60)})
    p.own.mixer[1].filter, p.own.mixer[3].filter = 56, 61
    p.own.mixer[4].filter, p.own.mixer[4].resonance = 61, 55        # (the kick's body: a ring over its note, at 90 to 180 Hz)

    # i, VI, iv, V: the melody in threes, each bar's last note leaning on the next bar's first
    c = p["S1"]
    for i, n, v, ln in ((0, "G4", 122, 2), (3, "G4", 100, 1), (6, "A#4", 116, 2), (10, "D5", 120, 2), (13, "C5", 104, 1), (14, "A#4", 98, 2),
                        (16, "D#4", 122, 2), (19, "G4", 102, 1), (22, "A#4", 116, 2), (26, "D5", 122, 3), (30, "A#4", 100, 2),
                        (32, "C5", 122, 2), (35, "C5", 100, 1), (38, "D#5", 118, 2), (42, "G5", 126, 3), (46, "D#5", 104, 2),
                        (48, "D5", 124, 2), (51, "C5", 104, 1), (54, "A4", 116, 2), (57, "F#4", 118, 3), (61, "A4", 108, 1), (62, "C5", 114, 2),
                        (58, "D5", 116, 2), (60, "F#5", 124, 1), (63, "A5", 118, 1)):
        c.play(i, n, v, ln)
    for i in (57, 61, 62):                                          # (its end: down the first time, up the second)
        c.step[i].cond = "1:2"
    for i in (58, 60, 63):
        c.step[i].cond = "2:2"
    for i, n in ((49, 2), (53, 3), (55, 4)):
        c.play(i, "D4", 116, 1, cutoff=80, ratchet=n, cond="FILL")
    c.length = 64
    c.sidechain = {"source": "D1", "depth": 50, "threshold": 42, "attack": 0, "release": 8, "ratio": 4}

    b = p["S2"]
    b.line("..0..0-.0..0..0-" "..8..8-.8..8..A-" "..5..5-.5..5..5-" "..7..7-.7..7.9B.", root="G1", vel=108)
    for s in b.on():
        s.vel = 118 if s.index % 16 in (5, 14) else 100
    b.sidechain = {"source": "D1", "depth": 78, "threshold": 44, "attack": 0, "release": 4, "ratio": 8}

    m = p["S3"]
    for bar, n in enumerate(("D5", "D5", "G5", "F#5")):
        for i, v in ((2, 110), (7, 122), (11, 112), (15, 104)):
            m.play(16 * bar + i, n, v)
    m.step[50].notes = m.step[55].notes = "A5"                      # (off the F sharp while the strings hold a fourth)
    m.length = 64

    s = p["S4"]                                                     # (a beat a step)
    s.speed, s.length = "1/4", 32
    for i, n, ch, cu in ((0, "G2", "m", 56), (4, "D#3", "M", 58), (8, "C3", "m", 62), (12, "D3", "M", 66),
                         (16, "G2", "m7", 64), (20, "D#3", "M7", 68), (24, "C3", "m9", 74), (28, "D3", "sus4", 78), (30, "D3", "M", 82)):
        s.play(i, n, 96, 2 if i >= 28 else 4, harmonics=CHORD[ch], cutoff=cu)
    s.sidechain = {"source": "D1", "depth": 70, "threshold": 40, "attack": 0, "release": 14, "ratio": 6}

    k = p["D1"]                                                     # 1:2 the broken bars, 2:2 the straight ones
    for bar in range(4):
        for i, v, cd in ((0, 124, None), (3, 116, "1:2"), (4, 122, "2:2"), (8, 122, "2:2"), (10, 120, "1:2"), (12, 122, "2:2")):
            k.hit(16 * bar + i, v)
            k.step[16 * bar + i].cond = cd
    for i, v, cd in ((29, 112, "1:2"), (54, 116, "1:2"), (62, 110, "1:2")):
        k.hit(i, v, cond=cd)
    k.length = 64
    k.step[48].cond = "NOT FILL"

    q = p["D2"]
    for bar in range(4):
        q.hit(16 * bar + 4, 116, cond="2:2")
        q.hit(16 * bar + 8, 124, cond="1:2")
        q.hit(16 * bar + 12, 118, cond="2:2")
        for i, v, tone in ((6, 84, 62), (11, 92, 70), (14, 78, 66)):
            q.hit(16 * bar + i, v, sound=CLANG, tone=tone, decay=26, pan=36 if i == 6 else 64, send=40)
    for i, n in ((49, 1), (50, 2), (53, 2), (55, 3), (57, 4), (58, 6)):
        q.hit(i, 104 + i - 49, cond="FILL", ratchet=n)
    q.length = 64
    q.hit(61, 112, ratchet=2)
    q.hit(63, 122, ratchet=4)

    h = p["D3"]
    h.hits("X.oxX.oxX.oxX.xx" * 4, loud=108, soft=84, ghost=60)
    o = p["D4"]
    o.hits("..X...X...X...X." * 4, loud=114)
    for n, d in (("D3", 40), ("D4", 35)):
        p[n].sidechain = {"source": "D1", "depth": d, "threshold": 42, "attack": 0, "release": 6, "ratio": 4}
    return Piece("HARD TECHNO", "C", "REDLINE", {1: p}, Master(drive=44, warmth=22, blend=90, glue=44, attack=26, release=100, gain=7.5),
                 bars=16, about=__doc__)
