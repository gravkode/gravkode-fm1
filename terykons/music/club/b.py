# SPDX-License-Identifier: MPL-2.0
"""CLUB B, UPDRAFT: soulful deep house in A minor, 124 BPM and well swung. An electric piano calls in thirds, the same three steps
down over Am9, Gm9 with C13, F major 9 and E7; an organ bass answers in the second half of every bar and climbs into the next chord.
A string pad pumps under them; claps, congas in the key, shaker and shuffled hats."""
from studio import *


def piece():
    p = Pattern(bpm=124, swing=60, fx=Fx(hall=32, hall_time=48, tone=46, diffuse=80, mod=58, echo=34, echo_time="1/8.", feedback=30))
    own(p, {
        "S1": synth("WINTRHODES", "WARM", timbre=58, morph=54, attack=0, decay=88, exp=1, sustain=34, release=34, cutoff=74, res=8, env=58, vel=34,
                    drive=34, dtype=TAPE, drift=22),
        "S2": synth("*HAMMOND 1", "CLUB", timbre=62, morph=50, attack=0, decay=46, exp=1, sustain=62, release=8, cutoff=64, res=18, ftype="LP",
                    env=62, key=30, vel=24, drive=60, dtype=TUBE, drift=8, sub=88, subwave=SINE, suboct=0),
        "S3": synth("STRING MCH", "WARM", auto=1, chord="m9", timbre=54, morph=14, attack=10, decay=90, sustain=88, release=26, cutoff=50, res=12,
                    ftype="LADDER", env=56, lfo="cutoff", lfo_rate=1, lfo_depth=10, drift=40),
        "D1": drum("SYN KICK", "WARM", tune=44, tone=50, decay=60, punch=80, sweep=70, drive=30, click=46, color=34, accent=100),
        "D2": drum("SNARE", "CLUB", tune=33, decay=46, tone=58, snappy=100, sdrive=56, click=44, color=50, body=0),
        "D3": drum("RING HAT", "WARM", tone=80, decay=26, noise=86, sdrive=36, click=8, color=84),
        "D4": drum("HI-HAT", "WARM OPEN", tone=85, decay=40, clean=100, noise=84, sdrive=44),
    }, {"S1": (78, 46, 52, 70), "S2": (100, 0, 50), "S3": (96, 30, 50, 100),
        "D1": (100, 0, 50), "D2": (76, 34, 50), "D3": (90, 10, 40), "D4": (74, 14, 62)}, voices=(2, 1, 1, 0))
    p.own.mixer[2].filter = 56
    p.own.mixer[4].filter = 51                                      # (SYN KICK's DRIVE leaves an offset: 22 Hz takes it)

    # the call: three thirds down, on the "and", the "e" and the "a"; the fourth bar turns it upwards
    e = p["S1"]
    for i, n, v, ln in ((2, "C5 E5", 108, 2), (5, "B4 D5", 84, 1), (7, "G4 B4", 100, 3),
                        (18, "A#4 D5", 108, 2), (21, "A4 C5", 84, 1), (23, "F4 A4", 100, 2), (26, "E4 A4", 88, 4),
                        (34, "A4 C5", 106, 2), (37, "G4 B4", 84, 1), (39, "E4 G4", 100, 3),
                        (50, "G4 B4", 104, 2), (53, "A4 D5", 88, 1), (55, "B4 E5", 104, 3), (59, "G#4 D5", 92, 3)):
        e.play(i, n, v, ln)
    for i, n, v, ln in ((13, "E5", 74, 1), (14, "G5", 86, 2), (46, "C5 E5", 82, 2), (63, "B4 D5", 88, 1)):
        e.play(i, n, v, ln, cond="2:2")
    e.length = 64
    e.sidechain = {"source": "D1", "depth": 40, "threshold": 38, "attack": 3, "release": 10, "ratio": 4}

    b = p["S2"]                                                     # the answer: up through the chord, into the next root
    for i, n, v, ln in ((1, "A2", 114, 1), (3, "A2", 84, 1), (10, "A2", 108, 1), (11, "C3", 92, 1), (13, "E3", 104, 1), (15, "D3", 92, 1),
                        (17, "G2", 114, 1), (19, "G2", 84, 1), (26, "C3", 110, 1), (27, "C3", 80, 1), (29, "G2", 100, 1), (31, "E2", 94, 1),
                        (33, "F2", 114, 1), (35, "F2", 84, 1), (42, "F2", 108, 1), (43, "A2", 92, 1), (45, "C3", 104, 1), (47, "F2", 90, 1),
                        (49, "E2", 114, 1), (51, "E2", 84, 1), (58, "E2", 106, 1), (59, "G#2", 94, 1), (61, "B2", 104, 1), (63, "E3", 96, 1)):
        b.play(i, n, v, ln)
    b.length = 64
    b.sidechain = {"source": "D1", "depth": 78, "threshold": 36, "attack": 1, "release": 9, "ratio": 5}

    s = p["S3"]                                                     # (an eighth a step: eight bars)
    s.speed, s.length = "1/8", 64
    for i, n, ch, ln, cut in ((0, "A3", "m7", 8, 44), (8, "G3", "m7", 4, 46), (12, "G3", "m", 4, 48), (16, "F3", "M9", 8, 50), (24, "E3", "m7", 5, 48), (29, "E3", "5", 3, 46),
                              (32, "A3", "m7", 8, 50), (40, "G3", "m7", 4, 53), (44, "G3", "m", 4, 56), (48, "F3", "M9", 8, 58), (56, "E3", "m7", 5, 54), (61, "E3", "5", 3, 48)):
        s.play(i, n, 92, ln, harmonics=CHORD[ch], cutoff=cut)
    s.sidechain = {"source": "D1", "depth": 84, "threshold": 36, "attack": 2, "release": 18, "ratio": 6}

    p["D1"].hits("X...X...X...X..." "X...X...X...X..." "X...X...X...X..." "X...X...X...X..o", loud=122, ghost=58)
    p["D1"].step[63].cond = "2:2"
    for k in (56, 60):                                              # (SEL held: the kick lets go, the clap and the congas run into the turn)
        p["D1"].step[k].cond = "NOT FILL"
    q = p["D2"]
    conga = lambda i, n, v, **k: q.play(i, n, v, 1, sound=("KICK", "WARM"), tune=39, decay=24, tone=62, punch=20, sweep=8, drive=20, click=34, color=30, vol=100, send=26, **k)
    for bar in range(4):
        q.hit(16 * bar + 4, 112, micro=4)
        q.hit(16 * bar + 12, 118, micro=4)
        conga(16 * bar + 3, "E3", 58, pan=60)
        conga(16 * bar + 6, "A3", 96, pan=42)
        conga(16 * bar + 9, "E3", 80, pan=60)
        conga(16 * bar + 14, ("A3", "G3", "A3", "B3")[bar], 100, pan=42)
        if bar % 2:
            conga(16 * bar + 15, "E3", 84, pan=60)
    q.length = 64
    q.hit(55, 96, cond="FILL", ratchet=2)
    for i, n in ((56, "A3"), (58, "E3"), (59, "D3")):
        conga(i, n, 104, pan=50, cond="FILL")
    q.hit(61, 112, cond="FILL", ratchet=3)
    h = p["D3"]
    h.swing = 62
    for bar in range(2):
        for i, v in enumerate((70, 40, 96, 58, 62, 38, 100, 66, 70, 42, 98, 56, 62, 40, 104, 74)):
            h.hit(16 * bar + i, v, micro=(3, 6, -3, 0)[i % 4], decay=(20, 14, 30, 22)[i % 4])
    h.length = 32
    o = p["D4"]
    o.hits("..X...X...X...X." "..X...X...X..xX.", loud=106, soft=70)
    return Piece("CLUB", "B", "UPDRAFT", {1: p}, Master(drive=40, warmth=22, blend=90, glue=36, attack=72, release=100, low=11.5, mid=11.5, high=9.5, freq=60),
                 bars=16, about=__doc__)
