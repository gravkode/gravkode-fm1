# SPDX-License-Identifier: MPL-2.0
"""DUB TECHNO A, SMOULDER: warm and hypnotic, B flat minor, 122 BPM. One minor chord, struck a few times in eight bars and thrown into a
dotted echo and a long dark hall; its filter and its length open and close over the eight bars while a slow LFO goes round in ten, so
no two rounds are alike. A long sub bass one can sing, a dark pad over sixteen bars, hiss that breathes with the kick, a far rim."""
from studio import *


def piece():
    p = Pattern(bpm=122, swing=54, fx=Fx(hall=40, hall_time=74, tone=30, diffuse=86, mod=62, echo=78, echo_time="1/8.", feedback=70, quality="CLEAN TAPE"))
    own(p, {
        "S1": synth("CHORDS", auto=1, chord="m9", timbre=40, morph=42, attack=0, decay=46, exp=1, short=0, sustain=0, release=44, cutoff=46, res=48,
                    ftype="LP", env=70, vel=24, drive=50, dtype=TAPE, drift=34, lfo="cutoff", lfo_rate=0, lfo_depth=36, unison=1),
        "S2": synth("ANALOG", auto=1, timbre=50, morph=40, harm=50, attack=3, decay=84, exp=1, short=0, sustain=64, release=22, cutoff=42, res=10,
                    ftype="LADDER", env=54, vel=20, drive=64, dtype=TUBE, drift=8, sub=92, subwave=SINE, suboct=0),
        "S3": synth("STRING MCH", auto=1, chord="m7", timbre=50, morph=30, attack=40, decay=90, short=0, sustain=90, release=60, cutoff=40, res=14,
                    ftype="LADDER", env=50, lfo="cutoff", lfo_rate=1, lfo_depth=16, drift=40),
        "S4": synth("NOISE", "WARM", auto=1, timbre=96, morph=5, harm=100, attack=30, decay=90, short=0, sustain=100, release=40, cutoff=58, res=12,
                    ftype="HP", lfo="cutoff", lfo_rate=2, lfo_depth=24, drift=20),
        "D1": drum("SYN KICK", "WARM", tune=46, tone=66, decay=63, punch=58, sweep=44, drive=0, click=34, color=30, accent=100),
        "D2": drum("SNARE", "WARM", tune=84, decay=14, tone=60, snappy=42, sdrive=20, click=30, color=40),
        "D3": drum("HI-HAT", "WARM", tone=80, decay=20, clean=40, noise=92, sdrive=30, click=0, color=70),
        "D4": drum("HI-HAT", "WARM OPEN", tone=80, decay=38, clean=40, noise=92, sdrive=30),
    }, {"S1": (88, 94, 50, 90), "S2": (93, 0, 50), "S3": (66, 34, 50, 100), "S4": (62, 10, 50, 100),
        "D1": (100, 0, 50), "D2": (74, 78, 42), "D3": (82, 16, 58), "D4": (84, 20, 40)})
    p.own.mixer[0].filter = 60                                      # (the chord without its low end: the echo would heap it up)
    p.own.mixer[2].filter = 60                                      # (the pad out of the bass' way)
    p.own.mixer[4].filter = 51                                      # (the kick's offset off)

    # the chord: eight bars of eighths, eleven strokes; the echo makes the sixteenths between them
    c = p["S1"]
    c.speed, c.length = "1/8", 64
    for i, n, ch, v, cut, dec in ((1, "A#3", "m9", 116, 38, 34), (11, "A#3", "m9", 104, 42, 42), (17, "A#3", "m9", 118, 47, 52), (22, "A#3", "m9", 84, 44, 42),
                                  (27, "D#4", "m7", 112, 52, 62), (33, "A#3", "m9", 118, 59, 74), (43, "A#3", "m9", 106, 63, 82), (46, "A#3", "m9", 82, 55, 62),
                                  (49, "D#4", "m7", 118, 59, 70), (54, "D#4", "m7", 86, 50, 54), (59, "F3", "m7", 110, 43, 44)):
        c.play(i, n, v, 1, harmonics=CHORD[ch], cutoff=cut + 6, decay=dec, pan=50 if v > 100 else 32 if i % 4 else 68)
    c.sidechain = {"source": "D1", "depth": 40, "threshold": 36, "attack": 2, "release": 12, "ratio": 4}

    b = p["S2"]                                                     # four bars: the root held long, a turn at the end of every second
    for i, n, v, ln in ((2, "A#2", 112, 5), (10, "A#2", 98, 4), (18, "A#2", 112, 5), (26, "C#3", 104, 3), (29, "G#2", 92, 2),
                        (34, "A#2", 112, 5), (42, "A#2", 98, 4), (50, "A#2", 112, 5), (58, "G#2", 104, 3), (61, "F2", 100, 3)):
        b.play(i, n, v, ln)
    b.step[61].cond = "2:2"                                         # (F under the F minor of bar 8, E flat under bar 4)
    b.play(62, "D#3", 88, 2, cond="1:2")
    b.length = 64
    b.sidechain = {"source": "D1", "depth": 82, "threshold": 36, "attack": 1, "release": 9, "ratio": 5}

    s = p["S3"]                                                     # (a quarter a step: sixteen bars)
    s.speed, s.length = "1/4", 64
    for i, n, ch, ln, cut in ((0, "D#3", "5", 12, 36), (12, "D#3", "m7", 4, 39), (16, "D#3", "5", 8, 41), (24, "D#3", "m7", 5, 44), (29, "G#2", "5", 3, 44),
                              (32, "A#2", "m9", 12, 46), (44, "D#3", "m7", 4, 50), (48, "A#2", "m9", 8, 50), (56, "D#3", "m7", 5, 47), (61, "F2", "m7", 3, 42)):
        s.play(i, n, 96, ln, harmonics=CHORD[ch], cutoff=cut, slide=2)
    s.sidechain = {"source": "D1", "depth": 60, "threshold": 36, "attack": 3, "release": 20, "ratio": 5}

    n = p["S4"]                                                     # (hiss, pushed down by the kick)
    n.speed, n.length = "1/2", 32
    n.play(0, "C6", 96, 32)
    n.sidechain = {"source": "D1", "depth": 80, "threshold": 36, "attack": 1, "release": 16, "ratio": 6}

    p["D1"].hits("X...X...X...X..." * 4, loud=120)
    p["D1"].step[63].on = 0
    for k in (56, 60):                                              # (SEL held: the kick lets go, the rim runs into the echo)
        p["D1"].step[k].cond = "NOT FILL"
    q = p["D2"]
    q.hits("....x.......x..." "....x.......x..o" "....x.......x..." "....x..o....x...", soft=96, ghost=66)
    q.step[31].cond, q.step[39 + 16].cond = "1:2", "2:2"
    q.hit(57, 100, cond="FILL", ratchet=2, vol=92)
    q.hit(59, 92, cond="FILL", vol=92)
    q.hit(62, 104, cond="FILL", ratchet=3, vol=92)
    h = p["D3"]
    for i, v in enumerate((44, 62, 0, 78, 40, 58, 0, 70, 46, 64, 0, 82, 40, 56, 0, 74)):
        if v:
            h.hit(i, v, micro=(0, 6, 0, -3)[i % 4], decay=(16, 14, 0, 22)[i % 4])
    h.length = 16
    o = p["D4"]
    o.hits("..x...x...x...x." "..x...x...x...x." "..x...x...x...x." "..x...x...x..xx.", soft=92)
    o.step[61].cond = "2:2"
    return Piece("DUB TECHNO", "A", "SMOULDER", {1: p}, Master(drive=27, warmth=42, blend=80, glue=20, attack=54, release=100, mid=2, freq=58, gain=9), bars=24, about=__doc__)
