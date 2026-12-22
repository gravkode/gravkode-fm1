# SPDX-License-Identifier: MPL-2.0
"""ELECTRO B, RELAY: a machine breakbeat in F sharp minor, 134 BPM. A terrain bass growls through long notes that open while they sound,
bare fourth chords move whole over it and an FM clavinet chatters in the holes. The fourth bar breaks the beat up and a robot takes
the baton."""
from studio import *

WORDS = {"CONTROL": 16, "MACHINE": 52, "ELECTRONIC": 25, "OPERATOR": 66}   # (SPEECH's bank SYNTH: MORPH picks the word)


def piece():
    p = Pattern(bpm=134, swing=57, fx=Fx(hall=50, hall_time=34, tone=60, diffuse=58, mod=40, echo=48, echo_time="1/8", feedback=40,
                                         quality="DIRTY TAPE"))
    own(p, {
        "S1": synth("CHORDS", auto=1, chord="sus4", timbre=44, morph=52, attack=0, decay=22, sustain=30, release=8, cutoff=72, res=30,
                    ftype="DIRTY", env=64, vel=24, drive=64, dtype=TUBE, drift=30),
        "S2": synth("TERRAIN", timbre=14, morph=50, harm=20, attack=0, decay=60, sustain=86, release=4, cutoff=55, res=26, ftype="LADDER",
                    env=54, key=20, vel=16, drive=62, dtype=DIRTY, drift=10, sub=84, subwave=SINE, suboct=0),
        "S3": synth("CLAV 3", timbre=52, morph=44, attack=0, decay=16, sustain=10, release=5, exp=0, cutoff=52, res=44, ftype="LADDER",
                    env=78, vel=60, drive=44, dtype=TAPE, drift=16),
        "S4": synth("SPEECH", auto=1, timbre=38, morph=16, harm=100, attack=0, decay=60, sustain=100, release=10, cutoff=88, res=20, drive=50,
                    dtype=DIRTY, extra={0: 66}),                   # (its words a third faster)
        "D1": drum("KICK", "CLUB", tune=51, tone=58, decay=34, punch=88, sweep=66, drive=66, click=84, color=48, accent=80),
        "D2": drum("SNARE", "CLUB", tune=58, decay=40, tone=52, snappy=66, sdrive=62, click=44, color=50, body=84),
        "D3": drum("HI-HAT", "INDUSTRIAL", tone=88, decay=18, clean=40, noise=50, click=20, color=78),
        "D4": drum("RING HAT", "CLUB", tone=84, decay=30, noise=40, click=0),
    }, {"S1": (53, 30, 60, 100), "S2": (62, 0, 50), "S3": (49, 34, 32, 80), "S4": (34, 34, 50, 60),
        "D1": (57, 6, 50), "D2": (54, 28, 50), "D3": (42, 14, 68), "D4": (41, 20, 28)})
    p.own.mixer[4].filter, p.own.mixer[4].resonance = 62, 60        # (the kick's body: a ring over its note, at 90 to 180 Hz)

    b = p["S2"]                                                     # (F sharp, F sharp, A, B, E; 0 is the low E)
    b.line("2-.2..2---..5.2." "2-.2..E---..C.9." "5-.5..5---..7.5." "7-.7..0---......", root="E2", vel=112)
    for i, v in {0: 124, 3: 88, 6: 118, 12: 96, 14: 90}.items():
        for k in (0, 16, 32, 48):
            if b.step[k + i].on:
                b.step[k + i].vel = v
    for i, a, z, n in ((6, 8, 54, 3), (22, 40, 10, 3), (38, 8, 66, 3), (54, 30, 80, 3)):      # (the long ones open under the finger)
        b.lock(i, timbre=a, cutoff=54)
        b.lock(i + 1, timbre=z, cutoff=78, slide=n)
    for i, t in {3: 26, 12: 34, 14: 22, 19: 30, 28: 40, 30: 28, 35: 24, 44: 36, 46: 24, 51: 36}.items():
        b.lock(i, timbre=t)
    b.sidechain = {"source": "D1", "depth": 82, "threshold": 36, "attack": 1, "release": 6, "ratio": 8}

    c = p["S1"]                                                     # (the fourths: F# B C# F#, moved whole)
    for i, n, v, m in ((11, "F#3", 112, 50), (14, "A3", 96, 54), (27, "F#3", 104, 50), (30, "E3", 98, 54), (43, "A3", 112, 50),
                       (45, "B3", 92, 56), (47, "C#4", 104, 60), (52, "B3", 90, 52), (54, "E3", 118, 62)):
        c.play(i, n, v, 1, morph=m)
    c.length = 64
    c.step[54].len = 2
    c.step[45].cond, c.step[30].cond = "2:2", "2:2"
    for i, x in {14: 60, 47: 70, 54: 90}.items():                   # (the ones that end a phrase fly into the room)
        c.lock(i, send=x)
    for i, x in {11: 66, 14: 74, 27: 70, 30: 64, 43: 70, 45: 74, 47: 80, 52: 66, 54: 86}.items():
        c.lock(i, cutoff=x)

    e = p["S3"]                                                     # (the clavinet: short, in the holes)
    for i, n, v in ((4, "F#4", 60), (5, "C#4", 104), (9, "E4", 62), (13, "F#4", 108), (15, "A4", 78), (17, "B4", 100), (18, "A4", 64), (20, "F#4", 90),
                    (25, "E4", 104), (29, "C#4", 70), (31, "E4", 92), (36, "A4", 60), (37, "E4", 104), (41, "G4", 66), (42, "A4", 90),
                    (49, "B4", 104), (50, "F#4", 66), (53, "E4", 92)):
        e.play(i, n, v, 1)
    e.length = 64
    for i, x in {5: 58, 13: 64, 17: 62, 25: 58, 31: 66, 37: 60, 42: 64, 49: 68, 53: 60}.items():
        e.lock(i, cutoff=x)
    for i in (4, 9, 18, 29, 36, 41, 50):
        e.step[i].micro = 8
    e.step[31].ratchet, e.step[42].ratchet = 2, 2
    e.step[18].cond, e.step[42].cond = "2:2", "2:2"

    s = p["S4"]
    s.length = 64
    pad = dict(sound=("STRING MCH", "WARM"), attack=22, release=30, resonance=16, vol=48, send=60, timbre=66)
    for i, n, ch, x, ln in ((0, "F#1", "m7", 40, 16), (16, "F#1", "m11", 50, 16), (32, "A1", "sus4", 58, 16), (48, "B1", "sus4", 66, 6)):
        s.play(i, n, 84, ln, harmonics=CHORD[ch], cutoff=x, **pad)  # (a dark chord behind, on the voice the robot takes)
    s.play(56, "F#2", 112, 8, morph=WORDS["CONTROL"], cond="1:2")
    s.play(57, "F#2", 112, 7, morph=WORDS["MACHINE"], cond="2:2")
    s.sidechain = {"source": "D1", "depth": 60, "threshold": 36, "attack": 2, "release": 14, "ratio": 5}

    k = p["D1"]
    k.hits("X..X......X....." "x.X.......X..x.." "X..X......X.x..." "X..X..X.....X...", loud=122, soft=104)
    k.hit(23, 88, cond="2:2")
    k.hit(47, 96, cond="4:4", ratchet=2)
    q = p["D2"]
    q.hits("....X..o.o..X..o" "....X..o.o..X.o." "....X..o.o..X..o" "....X..o..X...Xx", loud=118, soft=96, ghost=56)
    for x in q.on():
        if x.vel < 80:
            q.lock(x.index, decay=24, snappy=50, tone=40)
            x.micro = 7
        else:
            x.micro = 3
    q.step[63].ratchet = 2
    q.lock(58, send=80)
    for i, n, v in ((55, 2, 60), (61, 3, 84), (62, 4, 104)):         # (SEL held: the break rolls over)
        q.hit(i, v, cond="FILL", ratchet=n)
    k.step[51].cond, k.step[54].cond = "NOT FILL", "NOT FILL"
    h = p["D3"]
    h.hits("X.x.X.x.X.x.X.x." "X.x.X.x.X.x.X.xo" "X.x.X.x.X.x.X.x." "X.x.X.x.X...x.x.", loud=96, soft=74, ghost=44)
    for i in (6, 22, 38):
        h.lock(i, decay=48)
    h.hit(31, 84, ratchet=3, cond="2:2")
    h.hit(47, 92, ratchet=4, cond="4:4")
    r = p["D4"]
    r.hits(".o.o.o.x.o.o.o.x" ".o.o.o.x.o.o.oox" ".o.o.o.x.o.o.o.x" ".o.o.o.x.o......", loud=96, soft=70, ghost=46)
    return Piece("ELECTRO", "B", "RELAY", {1: p}, Master(drive=32, warmth=20, blend=90, glue=30, attack=44, release=100, gain=9),
                 bars=16, about=__doc__)
