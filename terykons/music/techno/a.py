# SPDX-License-Identifier: MPL-2.0
"""TECHNO A, NIGHT SHIFT: 132 BPM, A minor with the flat second, no swing. A hard short kick, a bass that growls through
every sixteenth between its beats; two notes a minor ninth apart, driven till they snarl, thrown into a torn tape echo; metal hats in front,
arguing with the stab; a shot on two and four, steel struck far off, steam."""
from studio import *


def piece():
    p = Pattern(bpm=132, swing=50, fx=Fx(hall=50, hall_time=62, tone=40, diffuse=66, mod=40, echo=66, echo_time="1/8.", feedback=68, quality="DIRTY TAPE"))
    own(p, {
        "S1": synth("VA VCF", auto=1, timbre=62, morph=60, harm=50, attack=0, decay=34, exp=1, short=0, sustain=0, release=26, cutoff=50, res=56,
                    ftype="DIRTY", env=78, vel=30, drive=84, dtype=DIRTY, drift=26, lfo="cutoff", lfo_rate=0, lfo_depth=40),
        "S2": synth("SYN-BASS 2", timbre=50, morph=60, attack=0, decay=30, sustain=70, release=4, short=0, cutoff=46, res=34, ftype="LADDER", env=60, vel=34,
                    drive=84, dtype=TUBE, sub=90, subwave=SINE, suboct=0, lfo="cutoff", lfo_rate=8, lfo_depth=26),
        "S4": synth("NOISE", "INDUSTRIAL", auto=1, timbre=96, morph=10, harm=100, attack=0, decay=44, exp=1, short=0, sustain=0, release=40, cutoff=60, res=30,
                    ftype="HP", drive=40, dtype=DIRTY),
        "D1": drum("SYN KICK", "INDUSTRIAL", tune=44, tone=84, decay=60, punch=92, sweep=60, drive=0, click=92, color=64, accent=100, level=100),
        "D2": drum("SNARE", "CLUB", tune=34, decay=30, tone=66, snappy=100, sdrive=70, click=80, color=70, body=10),
        "D3": drum("HI-HAT", "INDUSTRIAL", tone=86, decay=16, noise=60, sdrive=60, click=40, color=90, level=100),
        "D4": drum("RING HAT", "INDUSTRIAL OPEN", tone=86, decay=44, sdrive=60, level=100),
    }, {"S1": (90, 90, 50, 100), "S2": (77, 0, 50), "S4": (74, 60, 40, 90),
        "D1": (100, 0, 50), "D2": (72, 36, 50), "D3": (52, 10, 40), "D4": (56, 20, 64)}, voices=(2, 1, 0, 1))
    p.own.mixer[0].filter = 62
    p.own.mixer[4].filter = 51                                      # (the kick's offset off)

    c = p["S1"]                                                     # the stab: a minor ninth, eight bars of eighths; the echo makes the threes
    c.speed, c.length = "1/8", 64
    N, F = ("A3", "A#4"), ("A3", "D#4")                             # (the ninth; the tritone answers it)
    for i, n, v, cut, dec in ((1, N, 122, 40, 28), (6, N, 104, 44, 30), (11, N, 120, 48, 32), (17, N, 124, 50, 34), (22, F, 112, 54, 36), (27, N, 118, 52, 34),
                              (30, F, 106, 56, 30), (33, N, 126, 58, 42), (38, N, 108, 56, 34), (43, N, 122, 62, 46), (46, F, 112, 60, 34), (49, N, 126, 66, 52),
                              (54, F, 114, 64, 40), (57, F, 118, 68, 44), (59, N, 124, 70, 50), (62, F, 120, 74, 34)):
        c.play(i, n, v, 1, cutoff=cut, decay=dec)
    c.sidechain = {"source": "D1", "depth": 36, "threshold": 40, "attack": 1, "release": 8, "ratio": 4}

    b = p["S2"]                                                     # the growl: every sixteenth but the kick's, the flat second into the turn
    b.line(".000.000.000.000" ".000.000.000.010" ".000.000.000.000" ".000.030.000.111", root="A1", vel=108)
    for s in b.on():
        s.vel = (0, 92, 118, 104)[s.index % 4]
    for k, cut in enumerate((44, 46, 50, 48, 46, 52, 56, 50, 46, 48, 52, 50, 50, 56, 60, 66)):
        for i in range(4 * k + 1, 4 * k + 4):
            b.lock(i, cutoff=cut - 3 + (4 if i % 4 == 2 else 0))
    b.sidechain = {"source": "D1", "depth": 86, "threshold": 40, "attack": 0, "release": 5, "ratio": 8}

    s = p["S4"]                                                     # steam: a jet now and then, a long one into the turn
    s.length = 64
    s.play(14, "C6", 110, 2, pan=30)
    s.play(39, "C6", 96, 1, pan=70, cond="2:2")
    s.play(52, "C6", 116, 10, decay=80, cutoff=48, cond="2:2", pan=50)

    k = p["D1"]
    k.hits("X...X...X...X..." "X...X...X...X..." "X...X...X...X..." "X...X...X...X.o.", loud=124, ghost=90)
    k.step[60].cond, k.step[62].cond = "1:2", "1:2"
    k.step[52].cond = k.step[56].cond = "NOT FILL"
    q = p["D2"]                                                     # the shot, and steel far off between
    q.hits("....X.......X..." "....X.......X..x" "....X.......X..." "....X..x....X...", loud=122, soft=84)
    for i, t, pan in ((7, 44, 24), (26, 50, 78), (42, 38, 30), (58, 56, 74)):
        q.hit(i, 112, sound=("RING HAT", "INDUSTRIAL"), tune=t, tone=44, decay=54, noise=10, vol=54, send=90, pan=pan, cond="1:2" if i in (7, 42) else "2:2")
    for i, r in ((53, 2), (55, 3), (57, 2), (59, 4)):
        q.hit(i, 100 + i - 53, cond="FILL", ratchet=r)
    h = p["D3"]                                                     # the hats in front: accents in threes, begun again with every bar; each step its own length and tone
    for i in range(16):
        acc = i in (2, 5, 8, 11, 14)
        h.hit(i, 122 if acc else (70, 52, 88, 58)[i % 4], micro=(0, 7, 0, -5)[i % 4], decay=26 if acc else (12, 10, 16, 11)[i % 4], tone=90 if acc else (80, 74, 84, 78)[i % 4],
              pan=(30, 62, 44, 24)[i % 4])
    o = p["D4"]                                                     # the open one on the offbeat; from the fifth bar a ride on every eighth
    o.hits("..X...X...X...X." "..X...X...X...X." "..X...X...X...X." "..X...X...X...X.", loud=122)
    for i in range(0, 64, 4):
        o.hit(i, 100, cond="2:2", decay=30, tone=94, pan=66)
    o.sidechain = {"source": "D1", "depth": 30, "threshold": 42, "attack": 0, "release": 6, "ratio": 4}
    return Piece("TECHNO", "A", "NIGHT SHIFT", {1: p}, Master(drive=46, warmth=18, blend=90, glue=34, attack=44, release=100, high=-2, gain=8.5), bars=24, about=__doc__)
