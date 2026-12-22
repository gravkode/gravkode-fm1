# SPDX-License-Identifier: MPL-2.0
"""ELECTRO C, RELAY: raw machine funk in C minor with a flat fifth, 138 BPM, straight and dry. A driven FM brass bass stutters in short
words and leaves whole beats empty; a kit of FM drums turns every bar and a half against it, a chip arpeggio comes in bursts, a robot
trips over its own word. Lines of 64, 48 and 24 steps meet again only after twelve bars."""
from studio import *

K = {n: PATCH[n][1] for n in ("WOOD 6", "LATN DRM 4", "SYNDM 25.8", "KETTLE 6", "XYLOPHONE", "ORI DRUM 1", "MID DRM 3", "KOTO", "GLOKENSPL")}


def piece():
    p = Pattern(bpm=138, swing=51, fx=Fx(hall=42, hall_time=36, tone=70, diffuse=40, mod=30, echo=48, echo_time="1/16.", feedback=52,
                                         quality="VINTAGE"))
    own(p, {
        "S1": synth("CHIPTUNE", auto=1, chord="m11", timbre=50, morph=30, attack=0, decay=30, sustain=60, release=20, cutoff=70, res=40, ftype="LADDER",
                    env=60, vel=30, drive=30, dtype=TAPE, extra={0: 1, 1: 80, 3: 0, 4: 1}),
                                                                    # (CLOCK on: every strike the chord's next note; ENVELOPE its decay)
        "S2": synth("PRC SYNTH1", timbre=56, morph=46, attack=0, decay=30, sustain=62, release=3, cutoff=52, res=42, ftype="DIRTY", env=68, key=30,
                    vel=40, drive=72, dtype=DIRTY, drift=6, sub=92, subwave=SQUARE, suboct=0),
        "S3": synth("WOOD 6", timbre=62, morph=46, attack=0, decay=40, sustain=60, release=8, drive=34, dtype=DIRTY),
        "S4": synth("SPEECH", auto=1, timbre=30, morph=20, harm=100, attack=0, decay=60, sustain=100, release=5, cutoff=92, res=20, drive=60,
                    dtype=DIRTY, extra={0: 62}),
        "D1": drum("KICK", "INDUSTRIAL", tune=49, level=86, tone=60, decay=38, punch=92, sweep=70, drive=70, click=86, color=46, accent=80),
        "D2": drum("SNARE", "INDUSTRIAL", tune=54, decay=36, tone=56, snappy=78, sdrive=64, click=60, color=58, body=80, level=100),
        "D3": drum("RING HAT", "INDUSTRIAL", tone=92, decay=14, noise=40, sdrive=30, click=20, color=88),
        "D4": drum("HI-HAT", "INDUSTRIAL", tone=60, decay=12, clean=60, noise=10, tune=40, click=0),
    }, {"S1": (47, 40, 64, 100), "S2": (51, 4, 50), "S3": (55, 34, 36), "S4": (27, 30, 50, 60),
        "D1": (54, 4, 50), "D2": (35, 22, 50), "D3": (46, 10, 60), "D4": (30, 40, 32)})

    p.own.mixer[2].filter = 61                                      # (the kit of S3 leaves the low end to the kick and the bass)
    p.own.mixer[4].filter, p.own.mixer[4].resonance = 62, 58        # (the kick's body: a ring over its note, at 90 to 180 Hz)

    b = p["S2"]                                                     # (short words, then nothing: C, its flat fifth, E flat, D flat)
    b.line("0-.0.0....C..A.." "0-.0..6-5......." "0-.0.0....C.F.3." "3-.3..1-0.......", root="C3", vel=104)
    for i, v in {0: 122, 3: 84, 5: 98, 10: 118, 13: 104, 16: 122, 19: 84, 22: 116, 24: 100, 32: 122, 35: 84, 37: 98, 42: 118, 44: 110, 46: 88,
                 48: 122, 51: 88, 54: 116, 56: 104}.items():
        b.step[i].vel = v
    for i, x in {5: 62, 10: 70, 13: 66, 22: 74, 24: 58, 37: 64, 42: 72, 44: 80, 54: 78, 56: 60}.items():
        b.lock(i, timbre=x)
    b.sidechain = {"source": "D1", "depth": 72, "threshold": 38, "attack": 1, "release": 5, "ratio": 6}
    b.step[13].ratchet, b.step[44].ratchet = 2, 3
    b.play(29, "A#2", 84, 1, cond="2:2")
    b.play(62, "A#2", 100, 1, cond="2:2")

    a = p["S1"]
    a.length = 48
    for i, v, n in ((7, 96, 1), (8, 80, 2), (22, 104, 3), (23, 90, 2), (36, 96, 1), (37, 84, 1), (39, 104, 4)):
        a.play(i, "C4", v, 1, ratchet=n)

    d = p["S3"]
    d.length = 24
    for i, (n, name, v) in {2: ("C4", "WOOD 6", 100), 5: ("D#4", "WOOD 6", 84), 7: ("C3", "SYNDM 25.8", 88), 9: ("F#4", "WOOD 6", 104), 12: ("C3", "KETTLE 6", 96),
                            14: ("C4", "LATN DRM 4", 92), 17: ("A#3", "WOOD 6", 100), 19: ("C5", "XYLOPHONE", 88), 22: ("D#3", "ORI DRUM 1", 100)}.items():
        d.play(i, n, v, 1, harmonics=K[name], pan=32 if i % 2 else 68)

    s = p["S4"]
    s.length = 64
    for i, v, n in ((24, 92, 1), (25, 100, 1), (27, 112, 5)):      # (di- di- digital)
        s.play(i, "C2", v, n, cond="2:2")
    for i, v, n in ((56, 92, 1), (57, 96, 1), (58, 104, 1), (59, 96, 1)):
        s.play(i, "C2", v, n, cond="1:2", timbre=(30, 38, 46, 54)[i - 56])
    s.play(32, "C2", 96, 15, sound=("STRING MCH", "WARM"), harmonics=CHORD["m11"], timbre=70, attack=50, sustain=100, release=1, cutoff=26, resonance=30,
           vol=52, send=70)                                        # (a cold swell, cut off as it opens)
    s.lock(33, cutoff=88, slide=13)

    k = p["D1"]
    k.hits("X......X..X....." "X..x.....X......" "X......X..X....." "X..x..X..X...x..", loud=122, soft=100)
    q = p["D2"]
    q.hits("....X.......X..o" "....X......X...." "....X.o.....X..o" "....X......X..xX", loud=118, soft=90, ghost=50)
    q.step[59].ratchet = 3
    q.lock(27, send=100)                                            # (into the hall, over the empty beats)
    q.lock(59, send=70)
    for i, n in ((53, 2), (57, 3), (61, 4)):                        # (SEL held: the machine jams)
        q.hit(i, 84 + i - 53, cond="FILL", ratchet=n)
    for i in (54, 57):
        k.step[i].cond = "NOT FILL"
    h = p["D3"]
    h.hits("x.oXx.oXx.oXx.oX" "x.oXx.oXx.oX...." "x.oXx.oXx.oXx.oX" "x.oXx.oXx.oX....", loud=96, soft=70, ghost=44)
    for i, n in ((11, 2), (23, 3), (47, 4), (55, 6)):
        h.step[i].ratchet = n
    g = p["D4"]
    g.length = 64
    for i, (t, u) in {1: (60, 40), 14: (52, 60), 25: (70, 30), 34: (46, 70), 41: (64, 52), 57: (56, 44)}.items():
        g.hit(i, 88, tone=t, tune=u, pan=20 + u, cond="60%")
    for i, t, n, c in ((30, 84, 1, None), (28, 74, 2, "2:2"), (59, 88, 1, "1:2"), (61, 70, 2, "2:2")):     # (the zaps: a kick's fall, far up)
        g.hit(i, 112, sound=("SYN KICK", "CLUB"), tune=t, tone=76, decay=24, punch=100, sweep=70, vol=45, send=50, ratchet=n, cond=c)
    return Piece("ELECTRO", "C", "RELAY", {1: p}, Master(drive=32, warmth=20, blend=90, glue=30, attack=44, release=100, gain=9),
                 bars=20, about=__doc__)
