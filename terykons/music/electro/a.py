# SPDX-License-Identifier: MPL-2.0
"""ELECTRO A, RELAY: deep Detroit electro in A minor, 130 BPM. The kick leaves the third beat and the bass takes it over; one cold
minor ninth chord moves whole from A to C to G and answers the bass into a dotted echo. A lead sings eight bars, strings turn over
sixteen, a tom and a cowbell run between them."""
from studio import *


def piece():
    p = Pattern(bpm=130, swing=55, fx=Fx(hall=50, hall_time=48, tone=60, diffuse=70, mod=60, echo=62, echo_time="1/8.", feedback=54,
                                         quality="VINTAGE"))
    own(p, {
        "S1": synth("CHORDS", auto=1, chord="m9", timbre=46, morph=50, attack=0, decay=30, sustain=36, release=14, cutoff=66, res=34,
                    ftype="LADDER", env=72, vel=26, drive=56, dtype=TAPE, drift=26),
        "S2": synth("SYN-BASS 2", timbre=52, morph=46, attack=0, decay=38, sustain=60, release=4, cutoff=36, res=9, ftype="LADDER",
                    env=60, key=30, vel=30, drive=52, dtype=TUBE, drift=8, sub=80, subwave=SINE, suboct=0),
        "S3": synth("CS 80", timbre=50, morph=50, attack=2, decay=70, sustain=66, release=18, cutoff=72, res=14, ftype="LADDER", env=58,
                    lfo="pitch", lfo_rate=29, lfo_depth=5, drive=30, dtype=TAPE, drift=30),
        "S4": synth("STRING MCH", "WARM", auto=1, chord="m9", timbre=60, morph=46, attack=28, decay=80, sustain=92, release=40, cutoff=62,
                    res=12, lfo="cutoff", lfo_rate=1, lfo_depth=16, drift=40),
        "D1": drum("SYN KICK", "CLUB", tune=44, tone=80, decay=74, punch=80, sweep=54, drive=0, click=62, color=52, accent=80),
        "D2": drum("SYN SNARE", "CLUB", tune=54, decay=42, tone=56, snappy=72, sdrive=44, click=46, color=56, body=64),
        "D3": drum("HI-HAT", "CLUB", tone=91, decay=14, clean=70, noise=64, click=14, color=86),
        "D4": drum("HI-HAT", "CLUB", tune=30, tone=40, decay=34, clean=100, noise=0, click=0),      # (the metal low: a cowbell)
    }, {"S1": (92, 44, 40, 100), "S2": (96, 0, 50), "S3": (51, 56, 60, 80), "S4": (52, 36, 50, 80),
        "D1": (100, 0, 50), "D2": (64, 26, 50), "D3": (66, 8, 38), "D4": (40, 34, 66)})
    p.own.mixer[0].filter = 76                                      # (the stab without what is under it)
    p.own.mixer[3].filter = 60                                      # (the strings out of the bass' way)
    p.own.mixer[4].filter = 51                                      # (the kick's offset off)

    b = p["S2"]                                                     # (A, A, C, G; 0 is the low G)
    b.line("2..2.E..2-.C..E." "2..2..E.2-.5.7.9" "5..5.H..5-.C.H.." "0..0.C..0-....3.", root="G2", vel=108)
    for i, v in {0: 118, 3: 92, 5: 104, 8: 126, 11: 90, 14: 100}.items():
        for k in (0, 16, 32, 48):
            if b.step[k + i].on:
                b.step[k + i].vel = v
    b.sidechain = {"source": "D1", "depth": 78, "threshold": 36, "attack": 1, "release": 7, "ratio": 6}
    for i, x in {5: 62, 8: 58, 22: 66, 24: 58, 29: 60, 31: 68, 37: 66, 40: 60, 45: 72, 53: 68, 56: 62, 62: 46}.items():
        b.lock(i, timbre=x)
    b.step[31].cond = "1:2"

    c = p["S1"]                                                     # (the answer: after the bass, never with it)
    for i, n, v, ln in ((7, "A3", 112, 1), (13, "A3", 82, 1), (21, "A3", 88, 1), (23, "A3", 114, 1), (39, "C4", 112, 1), (47, "C4", 88, 1),
                        (54, "G3", 100, 1), (58, "G3", 120, 3)):
        c.play(i, n, v, ln)
    c.length = 64
    for i, x, m in ((7, 64, 48), (13, 56, 52), (21, 58, 52), (23, 70, 48), (39, 72, 48), (47, 60, 56), (54, 66, 50), (58, 78, 58)):
        c.lock(i, cutoff=x, morph=m)
    c.step[21].cond, c.step[47].cond = "2:2", "2:2"

    e = p["S3"]                                                     # (an eighth a step: eight bars)
    e.speed, e.length = "1/8", 64
    for i, n, v, ln in ((5, "E5", 84, 1), (6, "B5", 98, 5), (12, "G5", 80, 1), (13, "A5", 90, 2), (15, "E5", 78, 1),
                        (19, "G5", 82, 1), (20, "A#5", 96, 3), (23, "F5", 80, 1), (24, "D5", 86, 2), (27, "F5", 82, 1), (28, "A5", 92, 4),
                        (37, "E5", 82, 1), (38, "B5", 92, 2), (40, "C6", 100, 2), (43, "B5", 86, 1), (44, "G5", 82, 1), (45, "E5", 88, 3),
                        (51, "D5", 80, 1), (52, "G5", 94, 3), (55, "F5", 80, 1), (57, "D5", 88, 1), (58, "F5", 90, 1), (59, "A5", 98, 5)):
        e.play(i, n, v, ln)

    s = p["S4"]                                                     # (a quarter a step: sixteen bars)
    s.speed, s.length = "1/4", 64
    for i, (n, ch) in enumerate((("A1", "m7"), ("A1", "m9"), ("C2", "m7"), ("G1", "m9"), ("A1", "m9"), ("F1", "M7"), ("C2", "m9"),
                                 ("G1", "m11"), ("A1", "m11"), ("A1", "m9"), ("C2", "m9"), ("G1", "m7"), ("F1", "M9"), ("A1", "m7"),
                                 ("C2", "m11"), ("G1", "m9"))):
        s.play(4 * i, n, 88, 4, harmonics=CHORD[ch], cutoff=(40, 46, 52, 58, 50, 56, 62, 68, 58, 64, 70, 76, 80, 70, 60, 50)[i])
    s.sidechain = {"source": "D1", "depth": 70, "threshold": 37, "attack": 3, "release": 18, "ratio": 5}

    k = p["D1"]
    k.hits("X.....X...X....." "X..x......X...x." "X.....X...X....." "X..x...x.....x..", loud=122, soft=100)
    k.step[61].cond = "1:2"                                         # (every second time the toms have the turn)
    k.step[55].cond = "NOT FILL"
    q = p["D2"]
    q.hits("....X..o....X..." "....X....o..X..o" "....X..o....X..." "....X..o....X.oo", loud=118, ghost=48)
    for x in q.on():
        if x.vel < 100:
            q.lock(x.index, sound=("SNARE", "WARM"), tune=70, decay=12, snappy=30, send=40, pan=60 if x.index % 4 == 3 else 40)
            x.micro = 9
        else:
            x.micro = 4
    for i, n in ((57, 2), (59, 3), (61, 4)):                        # (SEL held: a roll into the turn)
        q.hit(i, 88 + 2 * (i - 57), cond="FILL", ratchet=n)
    h = p["D3"]
    h.hits("xoXoxoXxxoXoxoXo" "xoXoxoXxxoXoxxXo" "xoXoxoXxxoXoxoXo" "xoXoxoXxxoX...Xx", loud=100, soft=68, ghost=40)
    for x in h.on():
        h.lock(x.index, decay=(11, 8, 18, 9)[x.index % 4])
        x.micro = (0, 0, -3, 4)[x.index % 4]
    for i in (10, 26, 42, 58):                                      # (the open one, choked by the next)
        h.lock(i, decay=44)
    h.step[31].ratchet, h.step[63].ratchet = 2, 3
    z = p["D4"]                                                     # (the cowbell, tuned with the chords; toms on every second turn)
    z.hits("..x..x....x....." "..x..x....xx...." "..x..x....x....." "..x..x.....xxxx.", loud=100, soft=88)
    for i in (2, 5, 10, 18, 21, 26, 27, 34, 37, 42, 50, 53):
        z.lock(i, tune=26 if i < 32 else 32)
    for i, t in {59: 72, 60: 64, 61: 68, 62: 56}.items():
        z.lock(i, sound=("SYN KICK", "CLUB"), tune=t, decay=42, punch=92, vol=62, send=44, pan=(70, 56, 44, 30)[i - 59])
    for i in (2, 10, 18, 27, 42, 59, 60, 61, 62):
        z.step[i].cond = "2:2"
    z.step[62].ratchet = 2
    return Piece("ELECTRO", "A", "RELAY", {1: p}, Master(drive=16, warmth=26, blend=90, glue=24, attack=50, release=100, low=2, mid=3, high=0.5, freq=70, gain=7),
                 bars=16, about=__doc__)
