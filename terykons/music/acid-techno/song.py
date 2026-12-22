# SPDX-License-Identifier: MPL-2.0
"""ACID TECHNO SONG, BLACK GOLD: 112 bars at 134 BPM in G sharp minor, grown from A. The line is heard through a closed filter, opens
into the theme, moves to A and F sharp, sings slowly over chords without a kick, climbs eight bars, drops with a second line
answering an octave up, and closes again. It ends."""
import importlib.util
import sys
from pathlib import Path
FOLDER = Path(__file__).parent
sys.path.insert(0, str(FOLDER))
from studio import *            # noqa: E402,F403
from acid303 import acid        # noqa: E402

_spec = importlib.util.spec_from_file_location("acid_techno_a", FOLDER / "a.py")
theme = importlib.util.module_from_spec(_spec)
_spec.loader.exec_module(theme)

R = note("G#2")
TEASE = ("0! . 0, . . . 3 . | 0 . . 10 >12 . 0, . |" * 3 + "0! . 0, . . . 3 . | 1! . 0, 3 >0 . -2, .")
MOVE = ("0! . 0, 12! >0 . 3 . | 0! . 0, 10 >12 . 0, 7! |"
        "0! . 0, 12! >0 . 7 . | 3! 0, . 12! >19 >12 . 0, |"
        "1! . 1, 13! >1 . 5 . | 1! . 1, 8 >13 . 1, 5! |"
        "-2! . -2, 10! >-2 . 1 . | -2! . 3 5! >3 . 1 -2,")
SING = ("0 - - >7 - - >3 - | 0 - >12 - - >10 - . |"                  # (an eighth a step: G sharp minor, two bars a chord)
        "1 - - >8 - - >5 - | 1 - >13 - - >8 - . |"                  # (A)
        "-2 - - >5 - - >1 - | -2 - >10 - - >5 - . |"                 # (F sharp minor)
        "3 - - >8 - - >3 - | 8 - >15 - - >12 - .")                   # (E)
ANSWER = (". . . . . . . . . . . . . 7! >10 . |"
          ". . . . . 0! >12 . . . 10! >7 . 3 . 0! |"
          ". . . . . . . . . . . . . 7! >10 . |"
          ". 12! . . 10! . 7! >3 . 1! . . 3 >0 - .")

TURN = (". . . . . . . . . . . . . 7! >10 . |"
        ". . . . . 0! >12 . . . 10! >7 . 3 . 0! |"
        ". . . . . . . . . 5! >8 . . 13! >8 . |"
        ". 10! . . 8! . 5! >1 . -2! . . 1 >5 - .")


def line(p, text, low, high, back=0, res=(24, 44), decay=30):
    """S1's line with the cutoff from low to high over the pattern, back over the last back steps"""
    a = p["S1"]
    a.clear()
    a.speed = "1/16"
    on = acid(a, text, "G#2", accent=dict(env_amt=90, flt_type="DIRTY"), slid=dict(timbre=0), vel=108, soft=88)
    turn = 63 - back
    for i in on:
        up = i / turn if i <= turn else 1 - (i - turn) / (back + 2)
        hard = a.step[i].vel > 120
        a.lock(i, cutoff=round(low + (high - low) * up), resonance=round((res[1] if hard else res[0]) + 20 * up),
               decay=(76 if a.step[i].len > 1 else 26 if hard else decay) + round(14 * up))
    return a


def bass(p, roots):
    """the rolling sub on a root a bar"""
    b = p["S2"]
    b.clear()
    b.length = 16 * len(roots)
    for bar, r in enumerate(roots):
        for i in range(16):
            if i % 4:
                b.play(16 * bar + i, r, (0, 84, 98, 112)[i % 4], 1)


def pad(p, chords, vol, cutoff):
    """S4's chords, a quarter a step"""
    d = p["S4"]
    d.clear()
    d.speed, at = "1/4", 0
    for n, ch, ln in chords:
        d.play(at, n, 96, ln, harmonics=CHORD[ch], cutoff=cutoff[0] + (cutoff[1] - cutoff[0]) * at // 32)
        at += ln
    d.length = at
    p.own.mixer[3].vol = vol


def piece():
    base = theme.piece()
    master = base.master

    p2 = base.patterns[1]                                           # the theme: A's own pattern, its drone four bars long
    pad(p2, (("G#2", "5", 16),), 58, (50, 50))
    for t, vol in ((0, 90), (4, 42), (5, 72), (6, 86), (7, 76)):    # (room left over it for the drop)
        p2.own.mixer[t].vol = vol

    p1 = p2.copy()                                                  # the line seen through a closed filter
    line(p1, TEASE, 2, 24, res=(34, 50), decay=26)
    p1["S1"].step[60].cond = "2:2"
    p1["S3"].clear()
    p1["S3"].play(22, "G#3", 96, 1, harmonics=CHORD["m7"], cutoff=40)
    p1["S3"].play(54, "A3", 92, 1, harmonics=CHORD["M7"], cutoff=44)
    p1["S3"].length = 64

    p3 = p2.copy()                                                  # the same line moving: G sharp, A, F sharp
    line(p3, MOVE, 28, 42, 8)
    bass(p3, ("G#2", "G#2", "A2", "F#2"))
    pad(p3, (("G#2", "5", 8), ("A2", "5", 4), ("F#2", "5", 4)), 62, (54, 60))
    c = p3["S3"]
    c.clear()
    c.length = 64
    for i, r, ch, v in ((3, "G#3", "m7", 112), (6, "G#3", "m7", 90), (14, "G#3", "m7", 78), (19, "G#3", "m9", 112), (22, "G#3", "m9", 92),
                        (35, "A3", "M7", 116), (38, "A3", "M7", 92), (46, "A3", "M7", 80), (51, "F#3", "m7", 116), (54, "F#3", "m7", 92), (57, "F#3", "m9", 100)):
        c.play(i, r, v, 1, harmonics=CHORD[ch])

    p4 = p2.copy()                                                  # no kick: the line sings over four chords, eight bars
    for t in ("D1", "D2", "D4"):
        p4[t].clear()
    a = p4["S1"]
    a.clear()
    a.speed = "1/8"
    for i in acid(a, SING, "G#2", vel=112, slid=dict(timbre=0, decay=100, sustain=70, release=16, env_amt=66), micro=0):
        a.lock(i, cutoff=36 + i // 3, resonance=40 + i // 3)
    b = p4["S2"]
    b.clear()
    b.speed, b.length = "1/4", 32
    for t, vol in ((0, 70), (1, 46), (2, 80)):                      # (quieter: the drop is the loud place)
        p4.own.mixer[t].vol = vol
    for i, n in ((0, "G#2"), (8, "A2"), (16, "F#2"), (24, "E2")):
        b.play(i, n, 90, 7, sustain=90, attack=6)
    pad(p4, (("G#3", "m9", 8), ("A3", "M7", 8), ("F#3", "m9", 8), ("E3", "M9", 8)), 60, (50, 78))
    c = p4["S3"]
    c.clear()
    c.speed, c.length = "1/8", 64
    for i, n, ch, v in ((11, "G#3", "m7", 84), (27, "A3", "M7", 96), (43, "F#3", "m7", 88), (59, "E3", "M7", 100), (61, "E3", "M7", 76)):
        c.play(i, n, v, 1, harmonics=CHORD[ch], send=80)
    q = p4["D2"]
    q.length = 64
    for i, t, v in ((7, 56, 74), (15, 66, 62), (23, 56, 78), (30, 73, 66), (39, 56, 74), (47, 66, 66), (55, 56, 84), (58, 73, 72), (62, 66, 80)):
        q.hit(i, v, sound=("SYN KICK", "WARM"), tune=t, decay=30, tone=46, send=50, pan=36 if t > 60 else 62)
    p4.own.mixer[6].vol = 66

    p5 = p4.copy()                                                  # the climb, eight bars: sixteenths made of eighths struck twice
    a = p5["S1"]
    a.clear()
    a.speed, a.length = "1/8", 64
    up = ("0 0 0 0 0 0 0 0 0 0 0 12 0 0 0 12 0 0 12 0 0 12 0 0 3 0 12 0 3 0 12 1 "
          "0 12 0 3 0 12 0 7 0 12 0 10 0 12 7 10 0 12 0 15 0 12 0 19 12 24 12 24").split()
    for i, n in enumerate(up):
        a.play(i, R + int(n), 100 + i * 27 // 60, 1, ratchet=2, cutoff=6 + 40 * i // 60, resonance=30 + 40 * i // 60, decay=26 + 30 * i // 60)
    a.play(60, R + 12, 124, 3, timbre=0, decay=100, sustain=90, cutoff=44)   # (and the last note runs off two octaves up)
    a.lock(61, harmonics=98, cutoff=70, slide=2)
    b = p5["S2"]                                                    # (the sub waits: noise rises in its place)
    b.clear()
    b.speed, b.length = "1/4", 32
    b.play(12, "F#4", 100, 18, sound=("NOISE", "CLUB"), attack=70, sustain=100, timbre=20, cutoff=24, flt_type="LP", resonance=40, vol=100)
    for i in range(14, 30, 2):
        b.lock(i, timbre=20 + 4 * (i - 12), cutoff=24 + 4 * (i - 12), slide=2)
    pad(p5, (("G#3", "m7", 8), ("E3", "M7", 8), ("G#3", "m9", 8), ("A3", "M9", 6)), 58, (56, 84))
    p5["S4"].length = 32
    c = p5["S3"]
    c.clear()
    c.speed, c.length = "1/16", 64
    for bar in range(4):
        for i, v in ((3, 90), (6, 78), (11, 84)):
            c.play(16 * bar + i, "G#3" if bar < 2 else "C#4", v + 8 * bar, 1, harmonics=CHORD["m7" if bar < 2 else "m"], cutoff=50 + 6 * bar, send=60 + 6 * bar)
    q = p5["D2"]
    q.clear()
    q.speed, q.length = "1/8", 64
    for i in range(60):
        if i >= 32 or i % 4 == 2 or (i >= 16 and i % 2 == 0):
            q.hit(i, 56 + 68 * i // 60, tune=46 + 16 * i // 60, ratchet=1 if i < 48 else 2 if i < 56 else 4)
    k = p5["D1"]
    k.speed, k.length = "1/8", 64
    for i in range(0, 56, 2):
        if i < 32 and i % 8 == 0 or i >= 32:
            k.hit(i, 116, mix_filter=52 + 14 * i // 56)
    p5["D4"].speed, p5["D4"].length = "1/4", 32                     # (a ride swelling under it)
    for i in range(16, 30):
        p5["D4"].hit(i, 60 + 4 * (i - 16), sound=("RING HAT", "CLUB OPEN"), decay=60)
    p5.own.mixer[6].vol = 90
    for t, vol in ((0, 80), (1, 54), (2, 88), (5, 40)):
        p5.own.mixer[t].vol = vol

    p6 = p2.copy()                                                  # the drop: the theme wide open, a second line answers it
    line(p6, theme.LINE, 32, 50, 6, res=(30, 48), decay=32)
    p6.own.sounds[2] = synth("ANALOG", timbre=14, morph=66, harm=50, extra={0: 100, 3: 100}, attack=0, decay=40, sustain=30, exp=1, release=5,
                                 cutoff=38, res=46, ftype="ACID", env=82, key=30, vel=24, drive=66, dtype=DIRTY, drift=10)
    p6.own.mixer[2] = Mix(96, 34, 62, 62)
    c = p6["S3"]
    c.clear()
    for i in acid(c, ANSWER, "G#3", vel=108, soft=88, accent=dict(env_amt=88), slid=dict(timbre=0, decay=84)):
        c.lock(i, cutoff=34 + i // 5)
    o = p6["D4"]
    for i in range(0, 64, 4):
        o.step[i].cond = None

    for t, vol in ((0, 100), (1, 68), (4, 48), (5, 82), (6, 100), (7, 94)):
        p6.own.mixer[t].vol = vol

    p8 = p6.copy()                                                  # both lines moving: G sharp, A, F sharp
    line(p8, MOVE, 34, 50, 6, res=(30, 48), decay=32)
    bass(p8, ("G#2", "G#2", "A2", "F#2"))
    pad(p8, (("G#2", "5", 8), ("A2", "5", 4), ("F#2", "5", 4)), 62, (54, 60))
    c = p8["S3"]
    c.clear()
    for i in acid(c, TURN, "G#3", vel=108, soft=88, accent=dict(env_amt=88), slid=dict(timbre=0, decay=84)):
        c.lock(i, cutoff=36 + i // 5)

    p7 = p1.copy()                                                  # and closes
    line(p7, TEASE, 26, 2, res=(40, 50), decay=26)

    rows = [Row(1, 1, "S1 S2 S3 D2 D4"), Row(1, 1, "S3 D2"), Row(1, 2),                 # the kick and the drone; the line; the stab
            Row(2, 4), Row(3, 2), Row(2, 2),                                           # the theme; it moves; home
            Row(4), Row(5),                                                            # it sings; it climbs
            Row(6, 4), Row(8, 2), Row(6, 1, "S2 D1 D2"), Row(6, 2),                    # the drop, two lines; they move; a breath; again
            Row(7, 1, "S3"), Row(7, 1, "S3 D2 D4"), Row(7, 1, "S2 S3 D2 D3 D4")]       # it closes
    return Piece("ACID TECHNO", "SONG", "BLACK GOLD", {1: p1, 2: p2, 3: p3, 4: p4, 5: p5, 6: p6, 7: p7, 8: p8}, master, Song(rows, at_end="STOP"),
                 about=__doc__, tail=4.0)
