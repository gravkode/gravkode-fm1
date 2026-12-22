# SPDX-License-Identifier: MPL-2.0
"""AMBIENT SONG, FIRST LIGHT: one night and one morning over the mine, E major at 72 BPM, seventy bars. Night, the theme, the climb and
the light are variant A's three thirds; then the way goes down the shaft (C sharp minor, an engine in five against four), bells are left
alone, the climb comes back and opens into a hymn, a chord a bar, where the theme's falling fifth turns up. A coda, and the heart stops."""
from studio import *

BELL = {"D1": 36, "D2": 55, "D3": 60, "D4": 60}                     # (a drum's own note: a snare without its noise is a sine bell)


def bell(t, step, n, vel=90, **locks):
    """a drum track's step at a note's pitch: TUNE is half a semitone a step"""
    return t.hit(step, vel, tune=50 + 2 * (note(n) - BELL[t.name]), **locks)


def wave(t, at, levels, tone=(60, 60), pan=(50, 50), cond=None):
    """wind on a hat's noise: a roll of eight every two steps, its VOL (the track's own is 0) and TONE gliding from one level to the next"""
    n = len(levels)
    for i, v in enumerate(levels):
        x = i / max(n - 1, 1)
        t.play(at + 2 * i, "C4", 90, 2, vol=v, tone=round(tone[0] + (tone[1] - tone[0]) * x), pan=round(pan[0] + (pan[1] - pan[0]) * x),
               slide=2, ratchet=8, cond=cond)
    if at + 2 * n < 64 and not t.step[at + 2 * n].on:
        t.lock(at + 2 * n, vol=0, slide=3, cond=cond)


STEP = {"1/16": 1, "1/8": 2, "1/4": 4, "1/2": 8}


def cut(p, first, bars):
    """bars of a pattern as a pattern of their own: its long tracks from bar first on, their rounds' conditions worked out; short ones as they are"""
    q = p.copy()
    for t, k in zip(q.tracks, p.tracks):
        n, whole = bars * 16 // STEP[k.speed], k.length * STEP[k.speed]
        if not k.on() or whole % 64:
            continue
        t.clear()
        t.length = n
        for i in range(n):
            turn, j = divmod(first * 16 // STEP[k.speed] + i, k.length)
            s, d = k.step[j], t.step[i]
            c = s.cond
            if c and ":" in c:
                a, b = map(int, c.split(":"))
                if turn % b != a - 1:
                    continue
                c = None
            d.on, d.notes, d.vel, d.len = s.on, list(s.notes), s.vel, s.len
            for (tt, at, name), v in p.locks.items():
                if tt == k.index and at == j:
                    q.locks[(tt, i, name)] = v
            d.cond = c
    return q


def empty(p, *lengths):
    """a pattern of the same sounds with nothing in it: (track, speed, length)"""
    q = p.copy()
    for t in q.tracks:
        t.clear()
    for name, speed, length in lengths:
        q[name].speed, q[name].length = speed, length
    return q


def play(t, *notes_, **locks):
    for i, n, v, ln in notes_:
        t.play(i, n, v, ln, **locks)


def pads(p, half, *chords):
    """strings and bass: a chord every so many half notes: root, kind, bass, strings' velocity, cutoff, bass' velocity"""
    for i, (n, ch, low, v, cut_, bv) in enumerate(chords):
        if v:
            p["S1"].play(half * i, n, v, half, harmonics=CHORD[ch], cutoff=cut_ + 6)
        if bv:
            p["S2"].play(half * i, low, bv, half)


def drips(p, a, seed=0):
    """variant A's drips on their eleven eighths"""
    for i, n, v, c in ((1, "B4", 72, "60%"), (4, "F#5", 60, "40%"), (6, "F#3", 74, "30%"), (8, "F#4", 66, "50%")):
        bell(p["D2"], i, n, v, cond=c, micro=(12, -9, 20, 6)[i % 4])


def piece():
    a = load(Path(__file__).with_name("a.py")).patterns[1]
    halves, eighths, quarters = [(t, "1/2", 16) for t in ("S1", "S2", "S4", "D1")], [(t, "1/8", 64) for t in ("S3", "D4")], [("D3", "1/4", 32), ("D2", "1/8", 11)]

    # 1 night, six bars: wind, drips, a far blast; two notes of the theme, then three
    n = empty(a, *[(t, s, 12) for t, s, _ in halves], ("S3", "1/8", 48), ("D4", "1/8", 48), ("D3", "1/4", 24), ("D2", "1/8", 11))
    wave(n["D3"], 0, (58, 44, 26, 14), (46, 62), (36, 62))
    wave(n["D3"], 13, (18, 40, 52, 34, 16), (48, 70), (66, 40))
    drips(n, a)
    bell(n["D1"], 0, "A1", 112, decay=92, send=60)
    bell(n["D1"], 6, "A1", 84, decay=88, send=60)
    play(n["S4"], (1, "E4", 58, 5), (6, "B3", 64, 7))
    n["S2"].play(4, "A1", 48, 8)
    n["S1"].play(8, "C#3", 48, 4, harmonics=CHORD["m7"], cutoff=44)
    play(n["S3"], (18, "E5", 48, 2), (20, "G#5", 58, 8), (34, "E5", 52, 2), (36, "G#5", 64, 5), (42, "F#5", 50, 5))
    bell(n["D4"], 30, "B5", 52, pan=80)

    # 2 to 4 variant A: the theme, the climb, the light
    theme, climb, light = (cut(a, 8 * i, 8) for i in range(3))
    light["S4"].lock(0, harmonics=PATCH["SOUNDTRACK"][1], cutoff=76)     # (the note held into it keeps its patch)

    # 5 the shaft: C sharp minor, D major over the same bass, F sharp minor, G sharp; the engine turns in five
    s = empty(a, *halves, *eighths, ("D3", "1/4", 32), ("D2", "1/8", 64))
    pads(s, 4, ("C#3", "m", "C#2", 74, 48, 88), ("D3", "M7", "C#2", 84, 52, 92), ("A2", "M7", "F#1", 92, 56, 98), ("G#2", "sus4", "G#1", 96, 60, 104))
    play(s["S4"], (1, "G#3", 78, 4), (5, "A3", 84, 4), (9, "C#4", 92, 4), (13, "D#4", 90, 4), harmonics=PATCH["CARLOS 2"][1], cutoff=58)
    play(s["S3"], (2, "C#4", 78, 2), (4, "E4", 92, 5), (10, "D#4", 76, 2), (12, "G#3", 84, 5), (19, "A3", 78, 2), (21, "C#4", 94, 5), (27, "B3", 76, 2),
         (29, "E3", 86, 6), (37, "A3", 80, 2), (39, "C#4", 96, 5), (45, "B3", 80, 2), (47, "F#3", 88, 6), (56, "D#4", 74, 3), (59, "C#4", 82, 6))
    e = s["D1"]
    e.speed, e.length = "1/8", 64
    for turn in range(6):
        low = ("C#2", "C#2", "C#2", "F#1", "F#1", "G#1")[turn]
        for i, v in ((0, 118), (3, 72), (5, 94)):
            bell(e, 10 * turn + i, low, v, decay=70 if i == 0 else 46, send=10)
    for i, n_, v, w in ((8, "G#4", 70, 24), (23, "C#5", 62, 74), (31, "F#4", 74, 30), (42, "G#4", 64, 70), (52, "C#5", 72, 22), (53, "G#4", 58, 34)):
        bell(s["D2"], i, n_, v, pan=w, tone=92, decay=66)
    for i, n_, v, w in ((14, "C#4", 66, 78), (36, "E4", 60, 20), (55, "G#4", 70, 80), (61, "D#5", 60, 70)):
        bell(s["D4"], i, n_, v, pan=w, tone=84)
    wave(s["D3"], 2, (22, 44, 56, 40, 20), (34, 50), (66, 34))
    wave(s["D3"], 18, (24, 46, 66, 74, 58, 34), (36, 66), (36, 62))

    # 6 bells alone: thirteen, seventeen and twenty-one eighths; the bass only for its second half
    b = empty(a, *halves, ("S3", "1/8", 13), ("D4", "1/8", 64), ("D3", "1/4", 32), ("D2", "1/8", 17), ("D1", "1/8", 21))
    b["D1"].speed = "1/8"
    play(b["S4"], (0, "A3", 74, 8), (8, "B3", 86, 7), harmonics=PATCH["ETHERIAL5A"][1], cutoff=72)
    b["S2"].play(8, "F#1", 70, 4)
    b["S2"].play(12, "A1", 78, 4)
    b["S1"].play(8, "A2", 58, 4, harmonics=CHORD["M7"], cutoff=50)
    b["S1"].play(12, "E3", 70, 4, harmonics=CHORD["69"], cutoff=58)
    for i, n_, v, ln, c in ((0, "G#5", 78, 3, None), (3, "F#5", 62, 1, "85%"), (4, "E5", 70, 4, None), (8, "B4", 64, 2, "75%"), (10, "C#5", 52, 1, "40%"),
                            (11, "E5", 58, 2, "35%")):
        b["S3"].play(i, n_, v, ln, cond=c, micro=(0, 8, 5, -6, 10)[i % 5])
    for i, n_, v, c in ((2, "E3", 84, None), (9, "B2", 76, "70%"), (12, "C#3", 66, "45%"), (17, "F#3", 70, "50%")):
        bell(b["D1"], i, n_, v, cond=c, decay=84, send=34)
    for i, n_, v, c, w in ((1, "B4", 88, None, 24), (5, "G#4", 72, "55%", 34), (6, "C#5", 80, "70%", 18), (10, "E4", 74, "40%", 40), (13, "F#4", 82, "65%", 22),
                           (15, "B4", 60, "30%", 12)):
        bell(b["D2"], i, n_, v, cond=c, pan=w)
    for i, n_, v in ((7, "B5", 60), (15, "C#6", 70), (16, "B5", 62), (25, "F#5", 58), (26, "B5", 68), (33, "C#6", 84), (34, "B5", 76), (35, "F#5", 66),
                     (43, "E5", 62), (44, "F#5", 70), (45, "B5", 80), (46, "C#6", 88), (55, "F#5", 72), (56, "B5", 82), (57, "C#6", 92), (62, "E5", 70), (63, "F#5", 78)):
        bell(b["D4"], i, n_, v, pan=50 + (note(n_) - 78) * 4)
    wave(b["D3"], 9, (14, 30, 36, 22, 10), (60, 74), (30, 66))

    # 7 the hymn: a chord a bar, the bass down from E, the inner voice up from it; the theme rises where it fell
    h = empty(a, *halves, *eighths, *quarters)
    pads(h, 2, ("E3", "M", "E2", 122, 80, 118), ("F#3", "sus4", "D#2", 116, 78, 112), ("E3", "69", "C#2", 118, 80, 114), ("A3", "M7", "A1", 122, 82, 118),
         ("E3", "M", "G#1", 120, 82, 118), ("A3", "M", "F#1", 122, 84, 120), ("C#4", "m7", "A1", 124, 84, 122), ("B3", "M", "B1", 127, 86, 124))
    play(h["S4"], *[(2 * i, n_, 104 + 2 * i, 2) for i, n_ in enumerate(("E4", "F#4", "G#4", "A4", "B4", "A4", "G#4", "F#4"))], cutoff=72)
    play(h["S3"], (0, "E5", 100, 1), (1, "G#5", 116, 4), (6, "F#5", 98, 2), (8, "B5", 122, 6), (15, "A5", 96, 1), (16, "G#5", 112, 4), (21, "F#5", 92, 1),
         (22, "E5", 96, 2), (24, "C#6", 124, 6), (31, "B5", 98, 1), (32, "B5", 114, 4), (36, "G#5", 104, 3), (40, "A5", 116, 4), (44, "F#5", 102, 3),
         (48, "G#5", 116, 4), (52, "E5", 100, 3), (56, "F#5", 112, 5), (61, "D#5", 92, 3))
    tones = (("B5", "E5", "G#5"), ("B5", "F#5", "C#6"), ("G#5", "E5", "B5"), ("C#6", "E5", "A5"), ("B5", "G#5", "E5"), ("C#6", "A5", "E5"), ("B5", "C#6", "E5"),
             ("B5", "F#5", "D#5"))
    for bar, t3 in enumerate(tones):
        for j, i in enumerate((2, 4, 5, 7)):
            n_ = t3[j % 3]
            bell(h["D4"], 8 * bar + i, n_, (92, 78, 84, 70)[j] + bar, pan=50 + (note(n_) - 78) * 4, micro=(0, 8, -6, 12)[j])
    drips(h, a)
    for i, low in enumerate(("E2", "D#2", "C#2", "A1", "G#1", "F#1", "A1", "B1")):
        bell(h["D1"], 2 * i, low, 112)
        bell(h["D1"], 2 * i + 1, low, 82)
    wave(h["D3"], 0, (92, 60, 34), (84, 60), (50, 40))
    wave(h["D3"], 17, (20, 34, 48, 60, 74, 84), (52, 84), (38, 60))

    # 8 the coda: the theme at half its pace, the minor chord once more as a shadow, the heart slower and gone
    c = empty(a, *halves, *eighths, *quarters)
    pads(c, 4, ("E3", "M", "E1", 118, 78, 122), ("E3", "69", "E1", 92, 66, 96), ("A3", "m", "A1", 58, 46, 62), ("E3", "M", "E1", 72, 52, 84))
    play(c["S4"], (0, "B3", 100, 5), harmonics=PATCH["SOUNDTRACK"][1], cutoff=74)
    play(c["S4"], (5, "G#4", 80, 4), (10, "E4", 60, 6), cutoff=58)
    play(c["S3"], (0, "E5", 104, 2), (3, "G#5", 112, 10), (15, "F#5", 86, 3), (19, "B4", 90, 10), (36, "C6", 58, 4), (41, "A5", 52, 5), (49, "G#5", 66, 12))
    for i, n_, v in ((1, "B5", 96), (4, "F#5", 78), (6, "E5", 72), (9, "B5", 86), (14, "G#5", 70), (22, "B5", 74), (29, "F#5", 60), (50, "B5", 62), (54, "E5", 50)):
        bell(c["D4"], i, n_, v, pan=(76, 66, 84, 60)[i % 4])
    drips(c, a)
    for i, low, v in ((0, "E1", 118), (2, "E1", 100), (4, "E1", 88), (7, "E1", 74), (12, "E1", 92)):
        bell(c["D1"], i, low, v, decay=80)
    wave(c["D3"], 0, (88, 56, 28), (84, 58), (50, 62))
    wave(c["D3"], 19, (16, 32, 40, 30, 18, 8), (60, 40), (40, 60))

    for q in (s, h):                                                # (the low theme and the full chords: a little drier and narrower)
        q.own.mixer[0].width, q.own.mixer[2].send, q.own.mixer[2].width = 50, 60, 24
    h.own.mixer[1].vol, h.own.mixer[2].vol, h.own.mixer[3].vol = 90, 47, 52
    pats = dict(enumerate((n, theme, climb, light, s, b, h, c), 1))
    rows = [Row(1), Row(2), Row(3, mute="D1"), Row(4), Row(5), Row(6), Row(3), Row(7), Row(8)]
    m = load(Path(__file__).with_name("a.py")).master
    return Piece("AMBIENT", "SONG", "FIRST LIGHT", pats, m, song=Song(rows, at_end="STOP"), about=__doc__, tail=7)
