# SPDX-License-Identifier: MPL-2.0
"""CLUB C, UPDRAFT: a hypnotic, dubby tool in F sharp minor, 128 BPM. One figure of five notes in three beats goes round against the four
of the kick; its FM opens and closes over about eleven bars and never lands in the same place. A dub chord comes back every six bars
through a tape echo, the bass stays on F sharp, percussion of five beats turns under it all."""
from studio import *


def piece():
    p = Pattern(bpm=128, swing=54, fx=Fx(hall=38, hall_time=62, tone=38, diffuse=84, mod=62, echo=66, echo_time="1/8.", feedback=60, quality="CLEAN TAPE"))
    own(p, {
        "S1": synth("FM 2-OP", "CLUB", auto=1, timbre=42, morph=50, harm=24, attack=0, decay=40, exp=1, short=0, sustain=0, release=26, cutoff=74, res=24,
                    ftype="DIRTY", env=64, vel=44, drive=34, dtype=TUBE, drift=16, lfo="timbre", lfo_rate=0, lfo_depth=60),
        "S2": synth("ANALOG", "WARM", timbre=40, morph=50, harm=50, attack=0, decay=60, exp=1, short=0, sustain=50, release=9, cutoff=50, res=22, ftype="LADDER",
                    env=64, key=20, vel=20, drive=66, dtype=TUBE, drift=8, sub=62, subwave=SINE, suboct=0, unison=1),
        "S3": synth("CHORDS", "WARM", auto=1, chord="m9", timbre=40, morph=34, attack=0, decay=88, exp=1, sustain=0, release=64, cutoff=48, res=50, ftype="LP",
                    env=74, vel=20, drive=50, dtype=TAPE, drift=36, lfo="cutoff", lfo_rate=2, lfo_depth=16, unison=1),
        "S4": synth("NOISE", "WARM", auto=1, timbre=94, morph=6, harm=100, attack=90, decay=90, sustain=100, release=30, cutoff=30, res=34, ftype="LP", drift=20),
        "D1": drum("SYN KICK", "WARM", tune=38, tone=50, decay=62, punch=80, sweep=70, drive=34, click=52, color=36, accent=100),
        "D2": drum("SNARE", "WARM", tune=60, decay=24, tone=60, snappy=92, sdrive=40, click=40, color=50, body=30),
        "D3": drum("HI-HAT", "WARM", tone=88, decay=22, noise=84, sdrive=40, click=8, color=88),
        "D4": drum("RING HAT", "WARM", tone=70, decay=26, noise=60, sdrive=40, click=20, color=60),
    }, {"S1": (92, 44, 46, 40), "S2": (100, 0, 50), "S3": (100, 78, 56, 90), "S4": (46, 40, 50, 100),
        "D1": (100, 0, 50), "D2": (90, 30, 50), "D3": (78, 8, 56), "D4": (84, 36, 34)})
    p.own.mixer[4].filter = 51                                      # (SYN KICK's DRIVE leaves an offset: 22 Hz takes it)

    f = p["S1"]                                                     # (three beats: 3 2 3 2 2; the last note changes every fourth time)
    for k in range(4):
        for i, n, v in ((0, "F#3", 120), (3, "F#3", 82), (5, "A3", 108), (8, "F#3", 78), (10, ("E3", "E3", "E3", "C#4")[k], 100)):
            f.play(12 * k + i, n, v, 1, timbre={5: 50, 10: 46}.get(i, 40), pan=(46, 58, 40, 60, 50)[(0, 3, 5, 8, 10).index(i)])
    f.step[46].vel = 116
    f.lock(46, harmonics=48, timbre=58, send=80)                    # (the odd one out: hollow, and thrown into the echo)
    f.length = 48
    f.sidechain = {"source": "D1", "depth": 40, "threshold": 38, "attack": 1, "release": 7, "ratio": 4}

    b = p["S2"]
    for i, n, v, ln in ((2, "F#2", 118, 2), (6, "F#2", 96, 1), (7, "F#2", 74, 1), (10, "F#2", 114, 2), (14, "F#2", 98, 1),
                        (18, "F#2", 118, 2), (22, "F#2", 96, 1), (23, "F#2", 74, 1), (26, "A2", 112, 1), (29, "E2", 104, 1), (30, "F#2", 92, 1)):
        b.play(i, n, v, ln)
    b.length = 32
    b.sidechain = {"source": "D1", "depth": 88, "threshold": 36, "attack": 1, "release": 9, "ratio": 6}

    c = p["S3"]                                                     # (an eighth a step: six bars)
    c.speed, c.length = "1/8", 48
    for i, n, ch, v, cut in ((1, "F#3", "m9", 118, 46), (4, "F#3", "m9", 78, 40), (11, "F#3", "m11", 100, 50), (25, "D3", "M9", 116, 52), (28, "D3", "M9", 78, 44), (35, "E3", "69", 104, 56), (38, "F#3", "m11", 92, 60)):
        c.play(i, n, v, 2 if v > 90 else 1, harmonics=CHORD[ch], cutoff=cut + 4)
    c.sidechain = {"source": "D1", "depth": 60, "threshold": 37, "attack": 2, "release": 14, "ratio": 4}

    n = p["S4"]                                                     # (half a bar a step: sixteen bars, air rising into the eighth and the sixteenth)
    n.speed, n.length = "1/2", 32
    n.play(8, "C#6", 90, 8, cutoff=26); n.lock(9, cutoff=70, slide=7)
    n.play(24, "C#6", 104, 8, cutoff=26); n.lock(25, cutoff=80, slide=7)
    n.sidechain = {"source": "D1", "depth": 70, "threshold": 37, "attack": 2, "release": 16, "ratio": 6}

    p["D1"].hits("X...X...X...X..." * 4, loud=122)
    p["D1"].step[60].cond = "1:2"                                   # (every eighth bar the last kick is a hole)
    p["D1"].step[52].cond = p["D1"].step[56].cond = "NOT FILL"      # (SEL held: a longer hole, the rim rolling through it)
    q = p["D2"]
    q.hits("....X.......X..." "....X..o....X..." "....X.......X..." "....X..o....X.oo", loud=104, ghost=52)
    q.step[62].cond = q.step[63].cond = "2:2"
    q.step[62].vel, q.step[63].vel = 84, 100
    for i, n in ((53, 2), (55, 3), (57, 2), (58, 4)):
        q.hit(i, 90 + i - 53, cond="FILL", ratchet=n)
    h = p["D3"]
    for i, v in enumerate((64, 38, 112, 52, 60, 36, 108, 58, 66, 40, 114, 50, 60, 44, 108, 72)):
        h.hit(i, v, micro=(2, 5, -2, 0)[i % 4])
        if i % 4 == 2:
            h.lock(i, sound=("HI-HAT", "WARM OPEN"), decay=38, tone=86, clean=100, sweep=44)
    h.length = 16
    t = p["D4"]                                                     # (five beats: wood and a low tom)
    for i, n, v in ((0, 60, 70), (3, 60, 96), (6, 0, 100), (9, 60, 58), (11, 60, 100), (13, 0, 84), (16, 60, 74), (18, 60, 104)):
        if n:
            t.hit(i, v, tone=(70, 74, 78)[i % 3], decay=(18, 24, 30)[i % 3])
        else:
            t.play(i, "C#3" if i == 6 else "F#3", v, 1, sound=("KICK", "WARM"), tune=39, decay=30, tone=56, punch=24, sweep=10, drive=20, click=20, color=30, pan=62)
    t.length = 20
    return Piece("CLUB", "C", "UPDRAFT", {1: p}, Master(drive=42, warmth=30, blend=90, glue=40, attack=66, release=100, low=11.5, mid=12, high=9.5, freq=53),
                 bars=24, about=__doc__)
