# SPDX-License-Identifier: MPL-2.0
"""CLUB A, UPDRAFT: deep tech house in G minor. Short open chords carry a tune of their own over four bars (A A C, D C A, G G B flat,
A C D), a round bass answers each between the kicks and walks up into every change. An electric piano replies over eight bars, a
string pad breathes with the kick and turns over sixteen."""
from studio import *


def piece():
    p = Pattern(bpm=126, swing=57, fx=Fx(hall=27, hall_time=44, tone=50, diffuse=78, mod=55, echo=44, echo_time="1/8.", feedback=44))
    own(p, {
        "S1": synth("CHORDS", auto=1, chord="m9", timbre=40, morph=44, attack=0, decay=74, exp=1, sustain=0, release=48, cutoff=50, res=48,
                    ftype="LP", env=78, vel=30, drive=56, dtype=TUBE, drift=20,
                    lfo="cutoff", lfo_rate=1, lfo_depth=12),
        "S2": synth("MORHOL TB1", "CLUB", timbre=60, morph=48, attack=0, decay=56, exp=1, sustain=52, release=9, cutoff=57, res=22,
                    ftype="LADDER", env=66, key=30, vel=26, drive=60, dtype=TUBE, drift=8, sub=72, subwave=SINE, suboct=0),
        "S3": synth("WINTRHODES", "CLUB", timbre=60, morph=52, attack=0, decay=60, sustain=66, release=24, drift=26, drive=26, dtype=TAPE),
        "S4": synth("STRING MCH", "WARM", auto=1, chord="m7", timbre=50, morph=16, attack=20, decay=80, sustain=94, release=40, cutoff=52, res=10,
                    ftype="LADDER", env=54, lfo="cutoff", lfo_rate=1, lfo_depth=10, drift=40),
        "D1": drum("SYN KICK", "CLUB", tune=40, tone=54, decay=62, punch=86, sweep=74, drive=34, click=60, color=46, accent=100),
        "D2": drum("SNARE", "CLUB", tune=30, decay=40, tone=60, snappy=100, sdrive=56, click=46, color=56, body=0),
        "D3": drum("HI-HAT", "CLUB", tone=85, decay=26, clean=80, noise=86, sdrive=44, click=12, color=84),
        "D4": drum("HI-HAT", "CLUB OPEN", tone=86, decay=44, clean=90, noise=80, sdrive=44),
    }, {"S1": (100, 46, 50, 70), "S2": (100, 0, 50), "S3": (76, 62, 62, 60), "S4": (100, 30, 50, 90),
        "D1": (100, 0, 50), "D2": (74, 24, 50), "D3": (82, 8, 38), "D4": (72, 14, 64)})
    p.own.mixer[3].filter = 56                                      # (the pad out of the bass' way)
    p.own.mixer[4].filter = 51                                      # (SYN KICK's DRIVE leaves an offset: 22 Hz takes it)

    # the chords: a tune in their top notes. Each shape is open: a third, a fifth, a third, or two fifths
    c = p["S1"]
    for i, root, ch, v, cut in ((3, "G3", "m9", 116, 50), (6, "G3", "m9", 84, 44), (11, "G3", "m11", 104, 52),
                                (19, "A#3", "69", 118, 56), (22, "G3", "m11", 86, 46), (25, "G3", "m9", 100, 50),
                                (35, "D#3", "69", 116, 54), (38, "D#3", "69", 84, 47), (43, "C4", "m7", 106, 56),
                                (51, "F3", "69", 118, 58), (54, "F3", "69", 82, 48), (57, "D4", "m7", 106, 56), (60, "A#3", "69", 112, 62)):
        c.play(i, root, v, 2 if v > 100 else 1, harmonics=CHORD[ch], cutoff=cut)
    c.length = 64
    c.play(30, "A#3", 80, 1, harmonics=CHORD["69"], cutoff=50, cond="2:2", micro=8)
    for i in (6, 22, 38, 54):
        c.step[i].micro = 8
    c.sidechain = {"source": "D1", "depth": 46, "threshold": 38, "attack": 2, "release": 9, "ratio": 4}

    # the bass, played an octave up with its sub under it: a figure and its lower neighbour, then a walk into the next chord
    b = p["S2"]
    for i, n, v, ln in ((2, "G2", 124, 2), (6, "G2", 98, 1), (10, "G2", 114, 2), (13, "F2", 90, 1), (15, "G2", 104, 1),
                        (18, "G2", 122, 2), (22, "G2", 96, 1), (25, "A#2", 110, 1), (27, "C3", 100, 1), (29, "D3", 116, 2),
                        (34, "D#2", 124, 2), (38, "D#2", 98, 1), (42, "D#2", 114, 2), (45, "G2", 88, 1), (47, "D#2", 104, 1),
                        (50, "F2", 122, 2), (54, "F2", 96, 1), (57, "A2", 108, 1), (59, "C3", 100, 1), (61, "D3", 116, 1), (63, "F2", 96, 1)):
        b.play(i, n, v, ln)
    b.play(21, "G3", 76, 1, cond="2:2")
    b.length = 64
    b.sidechain = {"source": "D1", "depth": 86, "threshold": 36, "attack": 1, "release": 10, "ratio": 6}

    e = p["S3"]                                                     # (an eighth a step: eight bars, a question and an answer)
    e.speed, e.length = "1/8", 64
    for i, n, v, ln in ((14, "D5", 82, 1), (15, "F5", 94, 4), (20, "G5", 80, 1), (21, "D5", 88, 4), (30, "C5", 78, 2),
                        (46, "D5", 84, 1), (47, "A#5", 98, 4), (52, "A5", 82, 1), (53, "G5", 90, 4), (59, "F5", 84, 1), (60, "D5", 88, 1), (62, "C5", 80, 2)):
        e.play(i, n, v, ln)

    s = p["S4"]                                                     # (a quarter a step: sixteen bars)
    s.speed, s.length = "1/4", 64
    for i, (n, ch) in enumerate((("G3", "m7"), ("G3", "m7"), ("D#3", "69"), ("F3", "69"), ("G3", "m7"), ("G3", "m7"), ("D#3", "69"), ("D3", "m11"),
                                 ("G3", "m11"), ("G3", "m7"), ("C3", "m11"), ("F3", "69"), ("G3", "m9"), ("G3", "m7"), ("D#3", "69"), ("F3", "69"))):
        s.play(4 * i, n, 88, 4, harmonics=CHORD[ch], cutoff=(36, 40, 44, 48, 44, 48, 52, 56, 52, 56, 60, 64, 58, 52, 46, 42)[i])
    s.sidechain = {"source": "D1", "depth": 80, "threshold": 37, "attack": 3, "release": 20, "ratio": 6}

    p["D1"].hits("X...X...X...X..." "X...X...X...X..." "X...X...X...X..." "X...X...X...X.o.", loud=122)
    p["D1"].step[62].cond = "2:2"
    for k in (56, 60):                                              # (SEL held: the kick lets go and the clap rolls into the turn)
        p["D1"].step[k].cond = "NOT FILL"
    q = p["D2"]
    q.hits("....X..o.o..X..." "....X..o....X.o." "....X..o.o..X..." "....X..o..o.X..x", loud=116, ghost=46)
    for k in q.on():
        if k.vel < 100:                                             # (the ghosts: a dry rim, high)
            q.lock(k.index, sound=("SNARE", "WARM"), tune=74, decay=10, snappy=26, send=40, pan=62 if k.index % 4 == 1 else 40)
            k.micro = 9
        else:
            k.micro = 5
    q.step[63].ratchet, q.step[63].cond = 2, "2:2"
    for k, n in ((57, 2), (59, 3), (61, 4)):
        q.hit(k, 96 + k - 57, cond="FILL", ratchet=n)
    h = p["D3"]                                                     # (hats on the swung 16ths, a shaker's ghosts between them)
    for bar in range(4):
        for i, v in ((0, 58), (1, 40), (3, 100), (4, 50), (5, 38), (7, 90), (8, 60), (9, 42), (11, 104), (12, 50), (13, 66 if bar % 2 else 40), (15, 92)):
            h.hit(16 * bar + i, v, micro=(0, 6, 0, -4)[i % 4])
            if i % 4 < 2:
                h.lock(16 * bar + i, sound=("RING HAT", "WARM"), decay=22 if i % 8 else 28, tone=82, sweep=40, pan=60)
            else:
                h.lock(16 * bar + i, decay=(26, 20, 30, 18)[i // 4])
    h.length = 64
    h.step[31].ratchet = 2
    o = p["D4"]
    o.hits("..X...X...X...X." "..X...X...X...X." "..X...X...X...X." "..X...X...X..x..", loud=104, soft=88)
    o.lock(58, decay=66)
    return Piece("CLUB", "A", "UPDRAFT", {1: p}, Master(drive=40, warmth=14, blend=90, glue=34, attack=72, release=100, low=12, mid=12, high=10, freq=56),
                 bars=16, about=__doc__)
