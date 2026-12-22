# SPDX-License-Identifier: MPL-2.0
"""CLUB SONG, UPDRAFT: variant A grown to three minutes, G minor, 126 BPM. The chords' tune comes in alone over the drums, the bass
and the pad join it, a breakdown gives the harmony to the electric piano (C minor to a suspended D), a build of stabs and rising
noise lands on the drop; a second theme climbs from E flat, the drop returns, and the parts leave one by one to a last chord."""
from studio import *

FX = dict(hall=27, hall_time=44, tone=50, diffuse=78, mod=55, echo=44, echo_time="1/8.", feedback=44)
MASTER = dict(drive=40, warmth=14, blend=90, glue=34, attack=72, release=100, low=12, mid=12, high=10, freq=56)
# the stabs' chords by what their top note sings over the bass
G_A, G_C, G_D = ("G3", "m9"), ("G3", "m11"), ("A#3", "69")
E_G, E_B = ("D#3", "69"), ("C4", "m7")
F_A, F_C, F_D = ("F3", "69"), ("D4", "m7"), ("A#3", "69")
HIGH_G = ("D4", "m11")


def sounds(**other):
    s = {
        "S1": synth("CHORDS", auto=1, chord="m9", timbre=40, morph=44, attack=0, decay=74, exp=1, sustain=0, release=48, cutoff=50, res=48,
                    ftype="LP", env=78, vel=30, drive=56, dtype=TUBE, drift=20, lfo="cutoff", lfo_rate=1, lfo_depth=12),
        "S2": synth("MORHOL TB1", "CLUB", timbre=60, morph=48, attack=0, decay=56, exp=1, sustain=52, release=9, cutoff=57, res=22,
                    ftype="LADDER", env=66, key=30, vel=26, drive=60, dtype=TUBE, drift=8, sub=72, subwave=SINE, suboct=0),
        "S3": synth("WINTRHODES", "CLUB", timbre=60, morph=52, attack=0, decay=60, sustain=66, release=24, drift=26, drive=26, dtype=TAPE),
        "S4": synth("STRING MCH", "WARM", auto=1, chord="m7", timbre=50, morph=16, attack=20, decay=80, sustain=94, release=40, cutoff=52, res=10,
                    ftype="LADDER", env=54, lfo="cutoff", lfo_rate=1, lfo_depth=10, drift=40),
        "D1": drum("SYN KICK", "CLUB", tune=40, tone=54, decay=62, punch=86, sweep=74, drive=34, click=60, color=46, accent=100),
        "D2": drum("SNARE", "CLUB", tune=30, decay=40, tone=60, snappy=100, sdrive=56, click=46, color=56, body=0),
        "D3": drum("HI-HAT", "CLUB", tone=85, decay=26, clean=80, noise=86, sdrive=44, click=12, color=84),
        "D4": drum("HI-HAT", "CLUB OPEN", tone=86, decay=44, clean=90, noise=80, sdrive=44),
    }
    s.update(other)
    return s


def start(fx=None, noise=False):
    """a pattern with the song's sounds, mixer and sidechains; noise: the pad goes to S3 and S4 is a riser"""
    p = Pattern(bpm=126, swing=57, fx=Fx(**{**FX, **(fx or {})}))
    pad, riser = sounds()["S4"], synth("NOISE", "WARM", auto=1, timbre=94, morph=6, harm=100, attack=60, decay=90, sustain=100, release=8, cutoff=30, res=34,
                                       ftype="LP", drift=20)
    piano, strings = (76, 62, 62, 60), (100, 30, 50, 90)
    own(p, sounds(**({"S3": pad, "S4": riser} if noise else {})),
        {"S1": (100, 46, 50, 70), "S2": (100, 0, 50), "S3": strings if noise else piano, "S4": (58, 40, 50, 100) if noise else strings,
         "D1": (100, 0, 50), "D2": (74, 24, 50), "D3": (82, 8, 38), "D4": (72, 14, 64)})
    p.own.mixer[2 if noise else 3].filter = 56                      # (the pad out of the bass' way)
    p.own.mixer[4].filter = 51                                      # (SYN KICK's DRIVE leaves an offset: 22 Hz takes it)
    p["S1"].sidechain = {"source": "D1", "depth": 46, "threshold": 38, "attack": 2, "release": 9, "ratio": 4}
    p["S2"].sidechain = {"source": "D1", "depth": 86, "threshold": 36, "attack": 1, "release": 10, "ratio": 6}
    p["S3" if noise else "S4"].sidechain = {"source": "D1", "depth": 80, "threshold": 37, "attack": 3, "release": 20, "ratio": 6}
    for t in ("S1", "S2", "D1", "D2", "D3", "D4"):
        p[t].length = 64
    return p


def stabs(p, hits, up=0):
    for i, (root, ch), v, cut in hits:
        p["S1"].play(i, root, v, 2 if v > 100 else 1, harmonics=CHORD[ch], cutoff=cut + up)
        if v < 90:
            p["S1"].step[i].micro = 8                               # (the soft ones lie back)


TUNE = ((3, G_A, 116, 50), (6, G_A, 84, 44), (11, G_C, 104, 52), (19, G_D, 118, 56), (22, G_C, 86, 46), (25, G_A, 100, 50),
        (35, E_G, 116, 54), (38, E_G, 84, 47), (43, E_B, 106, 56), (51, F_A, 118, 58), (54, F_A, 82, 48), (57, F_C, 106, 56), (60, F_D, 112, 62))
CLIMB = ((3, E_G, 116, 54), (6, E_G, 84, 47), (11, E_B, 106, 57), (19, F_A, 118, 57), (22, F_A, 84, 49), (27, F_C, 108, 60),
         (35, G_D, 118, 60), (38, G_C, 86, 50), (43, HIGH_G, 114, 66), (51, F_C, 116, 60), (54, F_C, 82, 50), (57, F_A, 104, 56), (60, F_C, 110, 60))


def bass(p, notes):
    for i, n, v, ln in notes:
        p["S2"].play(i, n, v, ln)


WALK = ((2, "G2", 124, 2), (6, "G2", 98, 1), (10, "G2", 114, 2), (13, "F2", 90, 1), (15, "G2", 104, 1),
        (18, "G2", 122, 2), (22, "G2", 96, 1), (25, "A#2", 110, 1), (27, "C3", 100, 1), (29, "D3", 116, 2),
        (34, "D#2", 124, 2), (38, "D#2", 98, 1), (42, "D#2", 114, 2), (45, "G2", 88, 1), (47, "D#2", 104, 1),
        (50, "F2", 122, 2), (54, "F2", 96, 1), (57, "A2", 108, 1), (59, "C3", 100, 1), (61, "D3", 116, 1), (63, "F2", 96, 1))
WALK_CLIMB = ((2, "D#2", 124, 2), (6, "D#2", 98, 1), (10, "D#2", 114, 2), (13, "G2", 90, 1), (15, "D#2", 104, 1),
              (18, "F2", 122, 2), (22, "F2", 96, 1), (26, "F2", 114, 2), (29, "A2", 92, 1), (31, "F2", 106, 1),
              (34, "G2", 124, 2), (38, "G2", 98, 1), (41, "A#2", 108, 1), (43, "C3", 100, 1), (45, "D3", 114, 1), (47, "G2", 98, 1),
              (50, "D2", 122, 2), (54, "D2", 96, 1), (57, "F2", 108, 1), (59, "A2", 100, 1), (61, "C3", 114, 1), (63, "D3", 98, 1))


def keys(p, notes):
    e = p["S3"]
    e.speed, e.length = "1/8", 64
    for i, n, v, ln in notes:
        e.play(i, n, v, ln)


REPLY = ((14, "D5", 82, 1), (15, "F5", 94, 4), (20, "G5", 80, 1), (21, "D5", 88, 4), (30, "C5", 78, 2),
         (46, "D5", 84, 1), (47, "A#5", 98, 4), (52, "A5", 82, 1), (53, "G5", 90, 4), (59, "F5", 84, 1), (60, "D5", 88, 1), (62, "C5", 80, 2))


def pad(p, chords, vel=88, track="S4"):
    """(1/8 step, note, chord, length, cutoff)"""
    s = p[track]
    s.speed, s.length = "1/8", 64
    for i, n, ch, ln, cut in chords:
        s.play(i, n, vel, ln, harmonics=CHORD[ch], cutoff=cut)


def hats(p, opened=1., shaker_only=False):
    h = p["D3"]
    for bar in range(4):
        for i, v in ((0, 58), (1, 40), (3, 100), (4, 50), (5, 38), (7, 90), (8, 60), (9, 42), (11, 104), (12, 50), (13, 66 if bar % 2 else 40), (15, 92)):
            if shaker_only and i % 4 > 1:
                continue
            h.hit(16 * bar + i, v, micro=(0, 6, 0, -4)[i % 4])
            if i % 4 < 2:
                h.lock(16 * bar + i, sound=("RING HAT", "WARM"), decay=22 if i % 8 else 28, tone=82, sweep=40, pan=60)
            else:
                h.lock(16 * bar + i, decay=(26, 20, 30, 18)[i // 4])
    if opened:
        o = p["D4"]
        o.hits("..X...X...X...X." "..X...X...X...X." "..X...X...X...X." "..X...X...X..x..", loud=round(104 * opened), soft=88)
        o.lock(58, decay=66)


def beat(p, clap=True, turn=True):
    """four on the floor, the clap and its rims; turn: bar 8 lets the kick go and rolls the clap into what comes"""
    p["D1"].hits("X...X...X...X..." "X...X...X...X..." "X...X...X...X..." "X...X...X...X.o.", loud=122)
    p["D1"].step[62].cond = "1:2"
    q = p["D2"]
    if clap:
        q.hits("....X..o.o..X..." "....X..o....X.o." "....X..o.o..X..." "....X..o..o.X..x", loud=116, ghost=46)
    for k in q.on():
        if k.vel < 100:
            rim(q, k.index)
        else:
            k.micro = 5
    if clap:
        q.step[63].ratchet, q.step[63].cond = 2, "2:2"
    p["D1"].step[56].cond = "NOT FILL"                              # (SEL held: a hole and a roll before the bar's end)
    for i, n in ((57, 2), (59, 3)):
        q.hit(i, 96 + i - 57, cond="FILL", ratchet=n)
    if turn:
        p["D1"].step[60].cond = "1:2"
        for k, v, n in ((61, 92, 2), (62, 104, 2)):
            q.hit(k, v, cond="2:2", ratchet=n)


def rim(q, i):
    q.lock(i, sound=("SNARE", "WARM"), tune=74, decay=10, snappy=26, send=40, pan=62 if i % 4 == 1 else 40)
    q.step[i].micro = 9


def conga(q, i, n):
    q.play(i, n, 96 if i % 2 else 84, 1, sound=("KICK", "WARM"), tune=39, decay=24, tone=62, punch=20, sweep=8, drive=20, click=34, color=30, vol=96,
           send=28, pan=62 if i % 4 == 1 else 40)
    q.step[i].micro = 6


def crash(p):
    """on the section's first beat; the open hat waits a bar for it to ring"""
    p["D4"].hit(0, 112, cond="1ST", decay=96, tone=74, vol=80, send=50, pan=50)
    for i in (2, 6, 10):
        if p["D4"].step[i].on:
            p["D4"].step[i].cond = "NOT 1ST"


def intro():
    p = start()
    beat(p)
    hats(p, .86)
    stabs(p, TUNE, -10)
    for k in p["S1"].on():                                          # (the tune with its last bar held back the first time)
        if k.index > 50:
            k.cond = "2:2"
    bass(p, WALK)
    return p


PAD = ((0, "G3", "m7", 16, 40), (16, "D#3", "69", 8, 44), (24, "F3", "69", 8, 48), (32, "G3", "m7", 16, 48), (48, "D#3", "69", 8, 54), (56, "F3", "69", 8, 60))


def theme():
    p = start()
    beat(p)
    hats(p)
    stabs(p, TUNE)
    p["S1"].play(30, "A#3", 80, 1, harmonics=CHORD["69"], cutoff=50, cond="2:2", micro=8)
    bass(p, WALK)
    p["S2"].play(21, "G3", 76, 1, cond="2:2")
    keys(p, REPLY)
    pad(p, PAD)
    crash(p)
    return p


BREAK = ((0, "C3", "m9", 8, 40), (8, "G3", "m7", 8, 43), (16, "D#3", "M9", 8, 46), (24, "F3", "69", 8, 49),
         (32, "C3", "m9", 8, 50), (40, "D3", "m7", 8, 53), (48, "D#3", "M9", 8, 56), (56, "D3", "sus4", 4, 60), (60, "D3", "M", 4, 64))


def breakdown():
    p = start(dict(hall=44, hall_time=62))
    hats(p, 0, shaker_only=True)
    crash(p)
    q = p["D2"]
    for i in (7, 23, 26, 39, 55, 58):
        q.hit(i, 50)
        rim(q, i)
    keys(p, ((0, "G5", 92, 3), (3, "F5", 80, 1), (4, "D5", 88, 4), (10, "A#4", 76, 1), (11, "C5", 82, 1), (12, "D5", 90, 4),
             (16, "F5", 94, 3), (19, "D5", 80, 1), (20, "A#4", 86, 4), (26, "C5", 78, 1), (27, "D5", 84, 1), (28, "A4", 88, 4),
             (32, "G5", 96, 3), (35, "A#5", 90, 1), (36, "G5", 92, 2), (38, "F5", 84, 2), (40, "F5", 92, 3), (43, "D5", 82, 1), (44, "C5", 88, 4),
             (48, "D5", 90, 3), (51, "C5", 84, 1), (52, "F5", 96, 4), (56, "G5", 100, 4), (60, "F#5", 96, 4)))
    pad(p, BREAK, 100)
    b = p["S2"]                                                     # (one long soft root a bar: the floor stays warm)
    b.speed = "1/8"
    for i, n, v, ln in ((0, "C3", 96, 7), (8, "G2", 96, 7), (16, "D#2", 100, 7), (24, "F2", 98, 7), (32, "C3", 98, 7), (40, "D3", 98, 7), (48, "D#2", 102, 7), (56, "D2", 104, 7)):
        b.play(i, n, v, ln, cutoff=34)
    return p


def build():
    p = start(dict(hall=36, hall_time=56), noise=True)
    c = p["S1"]
    c.speed = "1/8"
    line = ((1, G_C), (3, G_C), (6, G_D), (9, G_C), (11, G_C), (14, G_A), (17, E_G), (19, E_G), (22, E_B), (25, F_A), (27, F_C), (30, F_D),
            (33, G_C), (35, G_D), (37, G_C), (39, G_D), (41, F_A), (43, F_C), (45, F_A), (47, F_C), (49, E_G), (50, E_B), (51, E_G), (52, E_B), (53, E_G), (54, E_B), (55, E_B),
            (56, ("D4", "sus4")), (58, ("D4", "sus4")), (60, ("D4", "M")))
    for k, (i, (root, ch)) in enumerate(line):
        c.play(i, root, min(127, 92 + k), 1, harmonics=CHORD[ch], cutoff=round(34 + 40 * i / 60), send=round(40 + 45 * i / 60))
    n = p["S4"]                                                     # (the noise opens over eight bars and stops a beat before the drop)
    n.speed, n.length = "1/8", 64
    n.play(0, "C6", 110, 60, cutoff=24, vol=30)
    n.lock(1, cutoff=88, vol=78, slide=58)
    pad(p, [(i, n, "69" if n == "D#3" else ch, ln, cut + 4) for i, n, ch, ln, cut in BREAK[:-1]] + [(60, "D3", "M", 3, 70)], 96, "S3")
    d, q = p["D1"], p["D2"]
    for i in range(0, 56, 4):
        d.hit(i, 112, cond="2:2")
        d.lock(i, mix_filter=60)
    for i in range(0, 32, 4):
        q.hit(i, 70 + i, cond="2:2" if i % 8 == 0 else None)
    for i in range(32, 48, 2):
        q.hit(i, 84 + i // 2, cond="2:2" if i % 8 != 4 else None)
    for i in range(48, 60):
        q.hit(i, 66 + 4 * (i - 48) + (12 if i % 4 == 0 else 0), cond="2:2", tune=30 + 2 * (i - 48))
    for i in (4, 12, 20, 28):
        q.step[i].vel = 104
    q.lock(59, ratchet=2)
    hats(p, 0)
    for k in p["D3"].on():
        if k.index >= 56:
            k.cond = "1:2"
    return p


def drop():
    p = theme()
    for k in p["S1"].on():                                          # (brighter, and the bass jumps an octave where it had room)
        p["S1"].lock(k.index, cutoff=p["S1"].locks(k.index)["cutoff"] + 5)
    b = p["S2"]
    for i, n, v in ((5, "G3", 84), (9, "G2", 74), (37, "D#3", 84), (41, "D#2", 74)):
        b.play(i, n, v, 1)
    b.step[21].cond = None
    q = p["D2"]                                                     # (congas in the key where the rims were, a soft ride beside the open hat)
    for k in q.on():
        if k.vel < 60 and k.cond != "FILL":
            conga(q, k.index, ("G3", "D3", "F3")[k.index % 3])
    for i in (30, 45, 47):
        q.play(i, "G3", 80)
        conga(q, i, "D3" if i % 2 else "G3")
    for i in range(5, 64, 8):
        p["D4"].hit(i, 66, sound=("RING HAT", "CLUB"), decay=36, tone=84, sweep=30, pan=70)
    return p


def climb():
    p = start()
    beat(p)
    hats(p)
    stabs(p, CLIMB, 4)
    bass(p, WALK_CLIMB)
    pad(p, ((0, "D#3", "69", 8, 50), (8, "F3", "69", 8, 53), (16, "G3", "m7", 8, 56), (24, "D3", "m7", 8, 60),
            (32, "D#3", "69", 8, 56), (40, "F3", "69", 8, 60), (48, "G3", "m7", 8, 64), (56, "D3", "m7", 8, 68)))
    keys(p, ((46, "D5", 84, 1), (47, "F5", 92, 1), (48, "G5", 98, 5), (59, "F5", 84, 1), (60, "D5", 88, 1), (62, "C5", 80, 2)))
    crash(p)
    return p


def outro():
    p = start()
    beat(p)
    hats(p, .86)
    stabs(p, [h for h in TUNE if h[0] in (3, 6, 11, 35, 38, 43)], -6)
    for k in p["S1"].on():
        p["S1"].lock(k.index, send=66)
    bass(p, [n for n in WALK if n[2] > 100])
    pad(p, PAD)
    keys(p, REPLY[:5])
    crash(p)
    return p


def last():
    p = start(dict(hall=40, hall_time=66))
    p["S1"].play(0, "G3", 112, 24, harmonics=CHORD["m9"], cutoff=52, send=80, decay=100)
    p["S2"].play(0, "G2", 108, 24, cutoff=40, decay=100, sustain=0)
    p["S3"].play(0, "D5", 84, 24, decay=100, sustain=20)
    p["D1"].hit(0, 118)
    p["D4"].hit(0, 100, decay=96, tone=74, vol=76, send=50, pan=50)
    for t in ("S1", "S2", "S3", "D1", "D4"):
        p[t].length = 32
    return p


def piece():
    patterns = {1: intro(), 2: theme(), 3: breakdown(), 4: build(), 5: drop(), 6: climb(), 7: outro(), 8: last()}
    song = Song([Row(1, 2, mute="S2"), Row(1, 2), Row(2, 1, mute="S3"), Row(2, 1), Row(3, 1), Row(4, 1), Row(5, 2), Row(6, 1), Row(5, 1),
                 Row(7, 1), Row(7, 1, mute="S2 S3 S4 D4"), Row(8, 1)], at_end="STOP")
    return Piece("CLUB", "SONG", "UPDRAFT", patterns, Master(**MASTER), song=song, about=__doc__, tail=4.0)
