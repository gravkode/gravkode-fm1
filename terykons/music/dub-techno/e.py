# SPDX-License-Identifier: MPL-2.0
"""DUB TECHNO E, SMOULDER: broken and heavier, 128 BPM, F sharp minor. The kick stumbles and never lands on the third beat; a bass in front that
opens its throat on every long note; an FM cluster with a flat ninth struck seven times in four bars and torn to pieces by a dirty tape;
a transformer hums under it, short ring hats run in sevens, a rim cracks like a shot, a girder falls somewhere in the hall."""
from studio import *


def piece():
    p = Pattern(bpm=128, swing=50, fx=Fx(hall=48, hall_time=70, tone=34, diffuse=60, mod=44, echo=72, echo_time="1/8.", feedback=74, quality="DIRTY TAPE"))
    own(p, {
        "S1": synth("FM 2-OP", auto=1, timbre=56, morph=66, harm=28, attack=0, decay=30, exp=1, short=0, sustain=0, release=26, cutoff=60, res=56,
                    ftype="DIRTY", env=74, vel=30, drive=88, dtype=DIRTY, drift=20, lfo="timbre", lfo_rate=0, lfo_depth=50),
        "S2": synth("SYN-BASS 2", timbre=30, morph=60, attack=0, decay=70, sustain=84, release=6, short=0, cutoff=46, res=36, ftype="LADDER",
                    env=58, vel=30, drive=88, dtype=TUBE, sub=90, subwave=SINE, suboct=0),
        "S3": synth("ANALOG", auto=1, timbre=80, morph=80, harm=52, attack=30, decay=90, sustain=100, release=30, short=0, cutoff=52, res=50, ftype="DIRTY",
                    env=50, drive=80, dtype=DIRTY, lfo="cutoff", lfo_rate=1, lfo_depth=30),
        "D1": drum("KICK", "INDUSTRIAL", tune=37, tone=90, decay=46, punch=100, sweep=80, drive=95, click=94, color=60, level=100),
        "D2": drum("SNARE", "INDUSTRIAL", tune=60, decay=22, tone=80, snappy=80, sdrive=80, click=100, color=80),
        "D3": drum("RING HAT", "INDUSTRIAL", tone=88, decay=14, sdrive=60, click=30, level=100),
        "D4": drum("HI-HAT", "INDUSTRIAL OPEN", tone=88, decay=40, noise=70, sdrive=60, level=100),
    }, {"S1": (100, 94, 50, 100), "S2": (96, 0, 50), "S3": (44, 20, 50, 80),
        "D1": (88, 0, 50), "D2": (86, 54, 50), "D3": (64, 8, 40), "D4": (62, 12, 62)}, voices=(1, 1, 1, 0))
    p.own.mixer[0].filter = 62
    p.own.mixer[2].filter = 60
    p.own.mixer[4].filter, p.own.mixer[4].resonance = 62, 60        # (the kick's body: a peak where it has none)

    c = p["S1"]                                                     # the cluster: seven strokes, the last ones stuttered
    for i, n, v, cut, dec, r in ((3, "F#3", 124, 50, 30, 1), (13, "F#3", 104, 54, 24, 1), (22, "F#3", 122, 58, 36, 1), (28, "G3", 116, 62, 26, 2), (38, "F#3", 126, 66, 44, 1),
                                 (51, "F#3", 120, 72, 34, 1), (60, "G3", 126, 78, 28, 3)):
        c.play(i, n, v, 1, cutoff=cut + 6, decay=dec, ratchet=r)
    c.step[13].cond, c.step[60].cond = "1:2", "2:2"
    c.play(46, "C4", 112, 1, cutoff=60, decay=26, cond="2:2")
    c.length = 64
    c.sidechain = {"source": "D1", "depth": 30, "threshold": 38, "attack": 1, "release": 7, "ratio": 4}

    b = p["S2"]                                                     # the bass in front; on its long notes TIMBRE slides open
    for i, n, v, ln in ((2, "F#2", 118, 1), (3, "F#2", 96, 1), (7, "F#2", 124, 3), (12, "F#2", 104, 1), (14, "G2", 116, 2),
                        (18, "F#2", 118, 1), (19, "F#2", 96, 1), (23, "F#2", 124, 5), (30, "E2", 112, 2),
                        (34, "F#2", 118, 1), (35, "F#2", 96, 1), (39, "F#2", 124, 3), (44, "F#2", 104, 1), (46, "G2", 116, 2),
                        (50, "F#2", 118, 1), (51, "A2", 104, 1), (55, "F#2", 124, 5), (61, "C3", 116, 1), (62, "G2", 120, 2)):
        b.play(i, n, v, ln, timbre=26, cutoff=42)
        if ln > 2:
            b.lock(i + 1, timbre=88, cutoff=62, slide=ln - 1)
    b.length = 64
    b.sidechain = {"source": "D1", "depth": 80, "threshold": 38, "attack": 0, "release": 6, "ratio": 8}

    s = p["S3"]                                                     # the transformer: eight bars on one note, the ninth a moment
    s.speed, s.length = "1/2", 16
    s.play(0, "F#2", 100, 14)
    s.play(14, "G2", 100, 2)
    s.sidechain = {"source": "D1", "depth": 60, "threshold": 38, "attack": 1, "release": 10, "ratio": 6}

    k = p["D1"]
    k.hits("X.....X...X....." "X..X......X..x.." "X.....X...X....." "X..X......X.x.X.", loud=124, ghost=90, soft=104)
    k.step[60].cond, k.step[62].cond = "1:2", "2:2"
    k.step[58].cond = "NOT FILL"
    q = p["D2"]                                                     # the shot on two and four, held back once; the girder
    q.hits("....X.......X..." "....X.......X..." "....X.......X..." "....X.......X..x", loud=124, soft=88)
    q.step[28].cond = "1:2"
    q.hit(27, 118, cond="2:2")
    for i, t, pan, cd in ((9, 30, 26, "1:2"), (40, 24, 76, "2:2")):
        q.hit(i, 120, sound=("RING HAT", "INDUSTRIAL"), tune=t, tone=36, decay=70, noise=6, vol=60, send=96, pan=pan, cond=cd)
    for i, r in ((54, 2), (56, 3), (58, 4)):
        q.hit(i, 108 + i - 54, cond="FILL", ratchet=r)
    h = p["D3"]                                                     # (fourteen sixteenths: sevens against the bar)
    for i, v in enumerate((124, 60, 84, 120, 56, 90, 62, 122, 58, 118, 70, 88, 124, 64)):
        h.hit(i, v, micro=(0, 6, -4, 0)[i % 4], decay=24 if v > 110 else 11, tone=92 if v > 110 else (78, 84, 72)[i % 3], pan=(40, 34, 62)[i % 3])
    h.step[10].ratchet = 2
    h.length = 14
    o = p["D4"]                                                     # the open hat on the offbeat, choked and let go
    o.hits("..X...X...X...X." "..X...X...X..xX." "..X...X...X...X." "..X...X..xX...X.", loud=122, soft=90)
    for i in (6, 22, 38, 54):
        o.lock(i, decay=62)
    o.sidechain = {"source": "D1", "depth": 30, "threshold": 38, "attack": 0, "release": 6, "ratio": 4}
    return Piece("DUB TECHNO", "E", "SMOULDER", {1: p}, Master(drive=48, warmth=20, blend=90, glue=34, attack=44, release=100, mid=2, freq=60, gain=7), bars=24, about=__doc__)
