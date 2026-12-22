# SPDX-License-Identifier: MPL-2.0
"""HARD TECHNO A, REDLINE: a warehouse at 148 in G sharp Phrygian. The kick on G#1, driven hard; a rumble that breathes on the
three sixteenths between its beats; an FM stab in threes leaning on the flat second; struck steel and clangs in the hall;
from the ninth bar an alarm on two notes that comes nearer until the kick lets go for a beat."""
from studio import *

CLANG, TICK = ("HI-HAT", "INDUSTRIAL"), ("RING HAT", "INDUSTRIAL")


def piece():
    p = Pattern(bpm=148, swing=50, fx=Fx(hall=26, hall_time=54, tone=42, diffuse=74, mod=40, echo=28, echo_time="1/8.", feedback=44,
                                         quality="VINTAGE"))
    own(p, {
        "S1": synth("FM 2-OP", auto=1, timbre=50, morph=60, harm=28, attack=0, decay=20, sustain=14, release=8, cutoff=70, res=30,
                    ftype="LADDER", env=68, vel=34, drive=72, dtype=DIRTY, drift=14, lfo="timbre", lfo_rate=1, lfo_depth=24),
        "S2": synth("SYN-BASS 2", timbre=46, morph=60, attack=0, decay=26, sustain=78, release=3, cutoff=49, res=16,
                    ftype="LADDER", env=58, vel=34, drive=80, dtype=TUBE),
        "S3": synth("MODAL", auto=1, timbre=72, morph=58, harm=88, attack=0, decay=26, sustain=4, release=16),
        "S4": synth("SWARM", auto=1, timbre=52, morph=88, harm=14, attack=2, decay=60, sustain=92, release=8, cutoff=44, res=34,
                    ftype="DIRTY", env=50, drive=0, drift=30),
        "D1": drum("SYN KICK", "INDUSTRIAL", tune=45, tone=80, decay=66, punch=70, sweep=48, drive=0, click=62, color=60, accent=100, level=100),
        "D2": drum("SYN SNARE", "INDUSTRIAL", tune=50, decay=32, level=64),
        "D3": drum("HI-HAT", "INDUSTRIAL", tone=88, decay=18, noise=62, sdrive=50, level=100),
        "D4": drum("RING HAT", "INDUSTRIAL OPEN", tone=88, decay=46, level=100),
    }, {"S1": (56, 42, 46, 50), "S2": (94, 10, 50), "S3": (42, 56, 62, 40), "S4": (56, 36, 50, 90),
        "D1": (100, 0, 50), "D2": (58, 26, 50), "D3": (40, 6, 40), "D4": (50, 10, 58)})

    p.own.mixer[4].filter = 51                                      # (SYN KICK leaves an offset: 22 Hz takes it)
    p.own.mixer[0].filter, p.own.mixer[1].filter = 64, 54           # (the stab and the rumble without what is under them)
    b = p["S2"]                                                     # the rumble: up through each beat, the flat second into the turn
    b.line(".000.000.000.000" ".000.000.000.001" ".000.000.000.000" ".000.000.033.331", root="G#1", vel=108)
    for s in b.on():
        s.vel = (0, 90, 114, 104)[s.index % 4]
    for i in (61, 62, 63):
        b.step[i].cond = "1:2"
    b.sidechain = {"source": "D1", "depth": 88, "threshold": 40, "attack": 0, "release": 5, "ratio": 8}

    t = p["S1"]                                                     # the stab: threes against the four, its answer a semitone up
    t.line("...0..0..0......" "...0..0..0...1.." "...0..0..0......" "...0..0..1..3.1.", root="G#3", vel=112)
    for i, v, c in ((3, 118, 74), (6, 96, 68), (9, 108, 78), (19, 118, 74), (22, 96, 70), (25, 108, 80), (29, 124, 86),
                       (35, 118, 76), (38, 98, 72), (41, 110, 82), (51, 120, 78), (54, 100, 76), (57, 114, 86),
                       (60, 122, 92), (62, 126, 96)):
        t.step[i].vel = v
        t.lock(i, cutoff=c)
    t.step[29].len = 2
    t.step[41].cond, t.step[62].cond = "NOT 1ST", "1:2"
    t.play(45, "G#3", 104, 1, cutoff=78, ratchet=3, cond="2:2")
    t.play(61, "B3", 118, 1, cutoff=84, ratchet=4, cond="FILL")
    t.sidechain = {"source": "D1", "depth": 40, "threshold": 42, "attack": 1, "release": 8, "ratio": 4}

    m = p["S3"]                                                     # the steel: long bars of it, far off
    for i, n, v in ((4, "G#4", 116), (15, "D#5", 96), (20, "G#4", 118), (30, "A4", 106), (36, "G#4", 116), (47, "D#5", 98), (52, "G#4", 120),
                    (59, "C#5", 112), (61, "A4", 124)):
        m.play(i, n, v)
    m.length = 64
    m.step[61].cond = "2:2"

    s = p["S4"]                                                     # (a beat a step: sixteen bars) the drone, then the alarm
    s.speed, s.length = "1/4", 64
    for i, n, ln, c in ((0, "G#2", 16, 40), (16, "G#2", 8, 48)):
        s.play(i, n, 96, ln, cutoff=c)
    s.play(24, "G#4", 84, 7, sound=("NOISE", "INIT"), timbre=100, morph=14, harmonics=85, attack=60, sustain=100, release=2, cutoff=40)
    s.lock(25, cutoff=94, slide=6)
    for k, n in enumerate("D#5 E5 D#5 E5 D#5 E5 F#5 E5 D#5 E5 F#5 E5".split()):
        s.play(32 + 2 * k, n, 84 + 2 * k, 2, cutoff=46 + 2 * k)
    for k, n in enumerate("D#5 E5 F#5 E5 D#5 E5 F#5 A5".split()):   # (closer: a note a beat)
        s.play(56 + k, n, 104 + 2 * k, 1, cutoff=70 + 3 * k)
    s.sidechain = {"source": "D1", "depth": 70, "threshold": 40, "attack": 1, "release": 12, "ratio": 6}

    k = p["D1"]
    k.hits("X...X...X...X..." "X...X...X...X..." "X...X...X...X..." "X...X...X...X.oo", loud=124, ghost=84)
    k.step[60].cond = "1:2"                                         # (the hole: every eighth bar)
    k.step[62].cond, k.step[63].cond = "4:4", "4:4"
    k.step[52].cond = k.step[56].cond = "NOT FILL"

    q = p["D2"]                                                     # the clap, and between its beats clangs of three pitches
    q.hits("....X.......X..." "....X.......X..." "....X.......X..." "....X.......X...", loud=118)
    for i, v, tone, pan in ((2, 100, 60, 34), (7, 116, 66, 66), (10, 106, 60, 34), (15, 96, 70, 62), (18, 100, 60, 34), (23, 116, 66, 66), (26, 110, 60, 34),
                            (30, 122, 72, 62), (34, 100, 60, 34), (39, 116, 66, 66), (42, 106, 60, 34), (47, 96, 70, 62), (50, 102, 60, 34), (55, 118, 66, 66),
                            (58, 112, 62, 34), (59, 118, 70, 62)):
        q.hit(i, v, sound=CLANG, tone=tone, decay=26, pan=pan, send=34)
    q.hit(61, 112, cond="2:2", ratchet=2)
    q.hit(62, 118, cond="2:2", ratchet=3)
    q.hit(63, 124, cond="2:2", ratchet=4)
    for i, n in ((53, 2), (54, 3), (57, 4)):
        q.hit(i, 108 + i - 53, cond="FILL", ratchet=n)

    h = p["D3"]
    h.hits("oxXxoxXxoxXxoxXx" * 4, loud=104, soft=76, ghost=54)
    for s in h.on():
        if s.index % 4 == 3:
            s.micro = -4
    h.step[31].ratchet, h.step[47].ratchet = 2, 3
    o = p["D4"]
    o.hits("..X...X...X...X." "..X...X...X...X." "..X...X...X...X." "..X...X...X..xX.", loud=116, soft=96)
    o.hit(0, 112, cond="3:4", decay=92, tone=80, send=60, pan=50, vol=46)   # (a crash as the alarm comes)
    for t, d in (("D3", 40), ("D4", 30)):
        p[t].sidechain = {"source": "D1", "depth": d, "threshold": 42, "attack": 0, "release": 6, "ratio": 4}
    return Piece("HARD TECHNO", "A", "REDLINE", {1: p}, Master(drive=24, warmth=24, blend=90, glue=30, attack=44, release=100, low=1.5, gain=7.5),
                 bars=16, about=__doc__)
