# SPDX-License-Identifier: MPL-2.0
"""ELECTRO SONG, RELAY: variant A grown to three minutes, 96 bars at 130 BPM. The kick and a tuned cowbell call first, the bass opens
under them, the theme comes over A, C and G and lifts to D, F and E. A breakdown without a kick hands the turn to a robot, a pedal bass
climbs, everything but the cowbell stops for one beat, and the theme returns with a busier bass and a higher lead."""
from studio import *

A = load(Path(__file__).with_name("a.py"))                          # (its sounds, mixer and effect are the whole song's)
OPERATOR = dict(sound=("SPEECH", "WARM"), harmonics=100, morph=66, timbre=38, attack=0, sustain=100, release=8, vol=48, send=60)
RISER = dict(sound=("NOISE", "INIT"), harmonics=100, timbre=100, morph=5, flt_type="BP", resonance=40, attack=0, sustain=100, release=2, send=60)


def blank(*keep):
    """variant A without its notes, but for the tracks named"""
    p = A.patterns[1].copy()
    for k in p.tracks:
        if k.name not in keep:
            k.clear()
    return p


def pad(p, chords, cut, vel=88):
    """strings: a chord a bar, each with its own light"""
    s = p["S4"]
    s.clear()
    s.speed, s.length = "1/4", 4 * len(chords)
    for i, ((n, ch), x) in enumerate(zip(chords, cut)):
        s.play(4 * i, n, vel, 4, harmonics=CHORD[ch], cutoff=x)


def rise(p, a, n, top=86, cond=None):
    """noise from S3, which rests there: from its step a for n steps, opening"""
    k = p["S3"]
    k.play(a, "C4", 110, n, cutoff=34, vol=44, **RISER, cond=cond)
    k.lock(a + 1, cutoff=top, vol=72, slide=n - 2, cond=cond)


def toms(p, steps, cond=None):
    for i, t, pan in steps:
        p["D4"].hit(i, 100, sound=("SYN KICK", "CLUB"), tune=t, decay=42, punch=92, vol=62, send=48, pan=pan, cond=cond)


def bells(p, text, cond=(), high=()):
    """the cowbell: E and G over A minor, G and B flat over the rest"""
    z = p["D4"]
    z.hits(text, loud=100, soft=88)
    for k in z.on():
        z.lock(k.index, tune=32 if k.index // 16 in high else 26)
        if k.index in cond:
            k.cond = "2:2"


def roll(p, steps, cond=None):
    for i, v, n in steps:
        p["D2"].hit(i, v, ratchet=n, cond=cond, micro=0)


def intro():
    p = blank()
    p.own.mixer[3].vol = 62
    p["D1"].hits("X.....X...X....." "X.....X...X...x." "X.....X...X....." "X.....X.........", loud=122, soft=100)
    p["D1"].lock_all(mix_filter=62)                                 # (the kick without its bottom: that comes with the groove)
    p["D2"].hits("............X..." "....X.......X..." "....X.......X..o" "....X....o..X...", loud=116, ghost=48)
    h = p["D3"]
    h.hits("..x...x...x...xo" "..x...x...x.o.xo" "..x.o.x...x.o.xo" "..x.o.x.xoX.xxXx", loud=100, soft=74, ghost=42)
    for k in h.on():
        h.lock(k.index, decay=20 if k.index % 4 == 2 else 9)
    bells(p, "..X..X....X....." "..X..X....XX...." "..X..X....X....." "..X..X....XX....", high=(2, 3))
    toms(p, ((60, 64, 60), (61, 68, 44), (62, 56, 34)), "2:2")
    pad(p, (("A1", "m7"), ("A1", "m11"), ("C2", "m9"), ("G1", "m9")), (24, 34, 44, 56), 84)
    b = p["S2"]
    b.line("2..2.E..2-.C..E." "2..2..E.2-.5.7.9" "5..5.H..5-.C.H.." "0..0.C..0-......", root="G2", vel=104)
    b.ramp("cutoff", 18, 38).ramp("timbre", 40, 56)
    p["S1"].play(58, "G3", 112, 3, cutoff=70, morph=58, send=80, cond="2:2")
    p["S1"].length = 64
    p["S3"].speed, p["S3"].length = "1/8", 32
    rise(p, 20, 11, 80, "2:2")
    return p


def groove():
    p = blank("S1", "S2", "D1", "D2", "D3", "D4")
    pad(p, (("A1", "m7"), ("A1", "m9"), ("C2", "m7"), ("G1", "m9"), ("A1", "m11"), ("A1", "m9"), ("C2", "m9"), ("G1", "m11")),
        (36, 40, 44, 50, 46, 52, 56, 62))
    for i in (47, 54):                                              # (the answer still shy: more of it the second time)
        p["S1"].step[i].cond = "2:2"
    p["S3"].speed, p["S3"].length = "1/8", 64
    rise(p, 52, 11)
    return p


def theme():
    p = blank("S1", "S2", "S3", "D1", "D2", "D3", "D4")
    pad(p, (("A1", "m9"), ("A1", "m7"), ("C2", "m9"), ("G1", "m9"), ("A1", "m11"), ("F1", "M7"), ("C2", "m9"), ("G1", "m9")),
        (52, 56, 62, 68, 58, 64, 70, 74))
    return p


def lift():
    """the other place: D, D, F, E, each a minor ninth; the lead comes down by semitones over it"""
    p = blank("D2", "D3")
    p["D1"].hits("X.....X...X....." "X..x......X..x.." "X.....X...X....." "X..x...x..X...x.", loud=122, soft=100)
    b = p["S2"]
    b.line("A..A.M..A-.K..H." "A..A..M.A-.H.F.D" "1..1.D..1-.8..D." "0..0.C..0-..3.7.", root="E2", vel=106)
    for k in b.on():
        k.vel = {0: 118, 3: 92, 5: 104, 6: 104, 8: 126, 9: 126}.get(k.index % 16, 98)
        b.lock(k.index, timbre=66 if k.vel == 104 else 58 if k.index % 16 == 8 else 54)
    c = p["S1"]
    for i, n, v, x, m in ((7, "D4", 112, 62, 50), (13, "D4", 86, 56, 52), (23, "D4", 114, 66, 50), (39, "F4", 114, 66, 50), (45, "F4", 86, 58, 54),
                          (54, "E4", 100, 62, 52), (59, "E4", 118, 72, 58)):
        c.play(i, n, v, 2 if i == 59 else 1, cutoff=x, morph=m, harmonics=CHORD["m9" if i < 32 else "m7"])      # (the lead has their ninths)
    c.length = 64
    e = p["S3"]
    e.speed, e.length = "1/8", 64
    for i, n, v, ln in ((2, "F5", 80, 1), (3, "A5", 96, 5), (11, "C6", 90, 1), (12, "A5", 86, 3), (16, "G#5", 98, 4), (21, "D#5", 80, 2),
                        (24, "G5", 96, 4), (29, "B5", 88, 3), (34, "E5", 80, 1), (35, "G5", 82, 1), (36, "A5", 94, 5), (43, "C6", 88, 1),
                        (44, "D6", 100, 4), (48, "C6", 98, 4), (53, "G#5", 88, 2), (56, "B5", 100, 5), (62, "G5", 82, 1), (63, "D5", 80, 1)):
        e.play(i, n, v, ln)
    pad(p, (("D2", "m7"), ("D2", "m9"), ("F1", "m7"), ("E1", "m7"), ("D2", "m9"), ("D2", "m11"), ("F2", "m7"), ("E2", "m11")),
        (56, 60, 66, 62, 60, 66, 72, 78))
    z = p["D4"]
    z.hits("..x..x....x....." "..x..x....xx...." "..x..x....x....." "..x..x..........", soft=88)
    for k in z.on():
        z.lock(k.index, tune=36 if k.index < 32 else 28 if k.index < 48 else 26)
    toms(p, ((58, 74, 66), (60, 66, 50), (61, 70, 40), (62, 58, 32)), "2:2")
    return p


def breakdown():
    p = blank()
    p.own.mixer[2].vol, p.own.mixer[3].vol = 47, 66                 # (no kick: the strings may be the room)
    pad(p, (("F1", "M9"), ("F1", "M7"), ("E1", "m9"), ("E1", "m7"), ("D2", "m9"), ("D2", "m11"), ("E1", "m7"), ("E1", "sus4")),
        (50, 60, 56, 66, 64, 74, 80, 90), 96)
    b = p["S2"]                                                     # (long notes that open and close: one a bar)
    b.speed, b.length = "1/8", 64
    for i, n, ln, a, z in ((0, "F2", 7, 24, 50), (11, "F2", 5, 28, 54), (16, "E2", 7, 24, 52), (27, "E2", 5, 30, 58), (32, "D3", 7, 26, 56),
                           (43, "D3", 5, 30, 62), (48, "E2", 7, 26, 64), (57, "E2", 1, 40, 40), (58, "E3", 1, 48, 48)):
        b.play(i, n, 100, ln, timbre=a, cutoff=34, sustain=90, vol=76)
        if ln > 1:
            b.lock(i + 1, timbre=z, cutoff=52, slide=ln - 2)
    c = p["S1"]
    c.speed, c.length = "1/8", 64
    for i, n, ch, x in ((3, "F3", "M9", 60), (10, "F3", "M9", 52), (19, "E3", "m9", 64), (26, "E3", "m9", 56), (35, "D4", "m9", 66), (42, "D4", "m9", 58),
                        (51, "E4", "m7", 74), (54, "E4", "m7", 64)):
        c.play(i, n, 104, 1, harmonics=CHORD[ch], cutoff=x, morph=56, send=86)
    e = p["S3"]
    e.speed, e.length = "1/8", 64
    for i, n, v, ln in ((4, "E5", 86, 2), (6, "A5", 96, 6), (12, "G5", 88, 4), (18, "D5", 82, 1), (19, "B5", 98, 6), (28, "G5", 86, 4),
                        (34, "E5", 82, 1), (35, "C6", 100, 6), (41, "A5", 88, 3), (44, "F5", 86, 3), (49, "G5", 90, 3), (52, "B5", 98, 3)):
        e.play(i, n, v, ln, send=80, attack=5)
    e.play(56, "A2", 112, 8, **OPERATOR)
    h = p["D3"]
    h.hits("o...x...o...x.o." "o...x...o.x.x..." "o...x...o...x.o." "o...x...o.x.x.xx", soft=70, ghost=46)
    for k in h.on():
        h.lock(k.index, send=46, decay=10 if k.vel < 60 else 22)
    q = p["D2"]
    q.hit(0, 122, send=100, cond="1ST")                             # (one stroke into the hall, and the floor is gone)
    for i, v in ((28, 96), (60, 112)):
        q.hit(i, v, send=100)
    for i in (7, 23, 39, 55):
        q.hit(i, 66, sound=("SNARE", "WARM"), tune=74, decay=14, snappy=10, send=90, pan=66 if i % 32 == 7 else 34)
    toms(p, ((14, 68, 66), (30, 60, 34), (46, 72, 60), (47, 64, 40)))
    bells(p, "..X..X.........." "................" "..X..X.........." "................", high=())
    p["D1"].hit(62, 100, cond="2:2")
    return p


def build():
    p = blank()
    for t, v in ((1, 76), (4, 84), (5, 52), (6, 44)):               # (bass and drums: under the drop that follows)
        p.own.mixer[t].vol = v
    b = p["S2"]                                                     # (an eighth a step, struck twice: sixteenths for eight bars, opening)
    b.speed, b.length = "1/8", 64
    for i in range(60):
        n, v = (("A2", 118), ("A2", 92), ("A3", 104), ("A2", 92), ("A2", 122), ("A3", 100), ("G2", 104), ("C3" if 32 <= i < 48 else "E3", 98))[i % 8]
        b.play(i, n, v, 1, ratchet=2, cutoff=round(20 + 40 * i / 59), timbre=round(40 + 28 * i / 59))
    pad(p, (("A1", "m7"), ("A1", "m11"), ("A1", "m9"), ("A1", "m11"), ("F1", "M9"), ("F1", "M7"), ("E1", "m7"), ("E1", "sus4")),
        (34, 42, 50, 58, 66, 74, 84, 96))
    p["S4"].step[28].len = 3
    k = p["D1"]
    k.hits("X...x.X...X.x..." "X...x.X...X.x..." "X...X...X...X..." "X..x..X...X.....", loud=120, soft=108)
    k.lock_all(mix_filter=60)
    for i, s in {4: "2:2", 12: "2:2", 20: "2:2", 28: "2:2", 36: "2:2", 44: "2:2", 6: "1:2", 10: "1:2", 22: "1:2", 26: "1:2",
                 40: "2:2", 51: "1:2", 54: "1:2", 58: "1:2"}.items():
        k.step[i].cond = s
    q = p["D2"]
    for i in (4, 12, 20, 28, 36, 44, 52):
        q.hit(i, 116)
    q.hit(60, 116, cond="1:2")
    roll(p, [(i, 70 + i // 2, 1) for i in (34, 38, 40, 42, 46)] + [(48, 96, 1), (50, 100, 1), (51, 90, 1), (54, 104, 2), (55, 106, 2),
                                                                     (56, 110, 3), (57, 112, 3), (58, 116, 4), (59, 122, 4)], "2:2")
    h = p["D3"]
    h.hits("xoXoxoXoxoXoxoXo" "xoXoxoXoxoXoxoXx" "xoXoxoXoxoXoxoXo" "xoXoxoXoxoX.....", loud=98, soft=70, ghost=44)
    for i in h.on():
        h.lock(i.index, decay=(10, 8, 20, 8)[i.index % 4])
    c = p["S1"]
    for i, v, x, s in ((7, 100, 46, None), (23, 104, 50, None), (39, 108, 56, "1:2"), (38, 100, 60, "2:2"), (45, 100, 64, "2:2"), (50, 104, 68, "2:2"),
                       (53, 108, 74, "2:2"), (55, 112, 60, "1:2"), (56, 116, 82, "2:2")):
        c.play(i, "E4" if s == "2:2" else "A3", v, 1, cutoff=x, morph=54, harmonics=CHORD["m7" if s == "2:2" else "m9"], cond=s)
    c.length = 64
    e = p["S3"]
    e.speed, e.length = "1/8", 64
    rise(p, 20, 40, 88)
    bells(p, "..X..X....X....." "..X..X....X....." "..X..X....X....." "..X..X......X.XX", cond=(60, 62, 63))
    return p


def drop():
    p = theme()
    b = p["S2"]                                                     # (its ghosts fill the sixteenths)
    for i, n in ((2, "A2"), (7, "A2"), (13, "A2"), (18, "A2"), (23, "A2"), (34, "C3"), (39, "C3"), (50, "G2"), (55, "G2"), (58, "G2"), (59, "A#2"),
                 (61, "D3")):
        b.play(i, n, 66, 1, timbre=48)
    b.step[62].vel = 104
    p["D1"].hits("X..x..X...X....." "X..x..X...X...x." "X..x..X...X....." "X..x...x..X...x.", loud=124, soft=100)
    p["D1"].step[55].cond = p["D1"].step[58].cond = "NOT FILL"      # (SEL held, the snare's roll has the turn)
    c = p["S1"]
    for i, n, v, x in ((15, "A3", 80, 60), (31, "A3", 92, 66), (37, "C4", 84, 62)):
        c.play(i, n, v, 1, cutoff=x, morph=52)
    for i in (21, 47):
        c.step[i].cond = None
    e = p["S3"]                                                     # (the theme once more, wider: it reaches the high E)
    e.clear()
    e.speed, e.length = "1/8", 64
    for i, n, v, ln in ((3, "E5", 82, 1), (4, "G5", 86, 1), (5, "E5", 80, 1), (6, "B5", 100, 5), (12, "G5", 82, 1), (13, "A5", 88, 1), (14, "B5", 92, 1),
                        (15, "E5", 80, 1), (18, "F5", 80, 1), (19, "G5", 86, 1), (20, "A#5", 98, 3), (23, "G5", 82, 1), (24, "F5", 86, 1), (25, "D5", 88, 2),
                        (27, "F5", 84, 1), (28, "A5", 92, 2), (30, "G5", 88, 2), (35, "D5", 80, 1), (36, "E5", 84, 1), (37, "G5", 88, 1), (38, "B5", 96, 2),
                        (40, "C6", 100, 2), (43, "A5", 84, 1), (44, "C6", 92, 1), (45, "E6", 106, 3), (48, "D6", 102, 3), (51, "C6", 86, 1), (52, "A#5", 94, 2),
                        (54, "G5", 88, 2), (56, "F5", 84, 1), (57, "A5", 88, 1), (58, "D6", 102, 4), (62, "F5", 86, 1), (63, "D5", 82, 1)):
        e.play(i, n, v, ln)
    h = p["D3"]
    for i in (3, 7, 19, 23, 35, 39, 51):
        h.step[i].vel = 58
    for i, n in ((15, 2), (31, 3), (47, 2)):
        h.hit(i, 76, ratchet=n, decay=9)
    for k in p["D4"].on():
        k.cond = None
    p["D4"].step[62].cond = "2:2"
    p["D4"].hit(0, 112, sound=("RING HAT", "CLUB OPEN"), decay=92, vol=64, send=70, cond="1ST")
    return p


def outro():
    p = blank("S2", "D1", "D2", "D3")
    for t, a in (("S2", 0), ("D2", 0), ("D3", 32)):                 # (the second half: what goes away)
        for k in p[t].on():
            if k.index >= a:
                k.cond = "1:2"
    for i in (48, 51, 55, 61):
        p["D1"].step[i].cond = "1:2"
    pad(p, (("A1", "m9"), ("A1", "m7"), ("C2", "m9"), ("G1", "m9"), ("A1", "m11"), ("A1", "m9"), ("C2", "m7"), ("A1", "m9")),
        (70, 64, 60, 54, 50, 44, 38, 30))
    p["S4"].step[28].len = 3
    c = p["S1"]
    for i, n, v, x, s in ((7, "A3", 112, 64, None), (23, "A3", 108, 60, None), (39, "C4", 108, 60, None), (54, "G3", 100, 58, "1:2"), (58, "G3", 116, 70, "1:2"),
                          (52, "A3", 118, 62, "2:2")):
        c.play(i, n, v, 3 if i in (52, 58) else 1, cutoff=x, morph=52, send=80, cond=s)
    c.length = 64
    e = p["S3"]
    e.speed, e.length = "1/8", 64
    for i, n, v, ln in ((5, "E5", 84, 1), (6, "B5", 96, 5), (12, "G5", 80, 1), (13, "A5", 88, 3), (20, "A#5", 92, 3), (23, "F5", 80, 1), (24, "D5", 86, 5),
                        (37, "E5", 82, 1), (38, "B5", 90, 8)):
        e.play(i, n, v, ln, send=76)
    bells(p, "..X..X....X....." "..X..X....XX...." "..X..X....X....." "..X..X..........", high=(2,))
    return p


def piece():
    pats = dict(enumerate((intro(), groove(), theme(), lift(), breakdown(), build(), drop(), outro()), 1))
    rows = [Row(1, 1, mute="S1 S2 D2"), Row(1, 1), Row(2), Row(3), Row(4), Row(3), Row(5), Row(6), Row(7, 1, mute="S3"), Row(7), Row(4), Row(7), Row(8)]
    return Piece("ELECTRO", "SONG", "RELAY", pats, A.master, song=Song(rows, at_end="STOP"), about=__doc__, tail=4.0)
