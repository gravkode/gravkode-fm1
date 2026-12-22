# SPDX-License-Identifier: MPL-2.0
"""HARD TECHNO, REDLINE, the song: three minutes and twenty seconds at 148, grown from A. The floor and its steel, the rumble, the FM stab,
the alarm; a breakdown without a kick where the alarm's two notes become a melody over G sharp minor, A, E and C sharp minor;
a roll, a held breath, and the melody comes back as a wide stab over the whole machine; a broken bar, a last round, and the
hall is left alone."""
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import a                                                            # noqa: E402
from studio import *                                                # noqa: E402

CLANG = a.CLANG


def drone(s, notes, length, cut):
    """S4 a beat a step: held notes, their cutoffs"""
    s.clear()
    s.speed, s.length = "1/4", length
    for (i, n, ln), c in zip(notes, cut):
        s.play(i, n, 96, ln, cutoff=c)


def bass(b, bars, vel=(0, 90, 114, 104)):
    """the rumble on each bar's root"""
    b.clear()
    b.length = 16 * len(bars)
    for k, n in enumerate(bars):
        for i in range(16):
            if i % 4:
                b.play(16 * k + i, n, vel[i % 4])


def theme(s, cut=70):
    """the melody as a stab: a chord's bar each of G sharp minor, A, E, C sharp minor"""
    s.clear()
    s.speed, s.length = "1/16", 64
    s.lock_all(attack=0, decay=34, sustain=44, release=14, resonance=22, env_amt=62, vel=30)
    for bar, line in enumerate(("D#5 D#5 E5 D#5 B4", "C#5 C#5 D#5 C#5 A4", "B4 B4 C#5 D#5 F#5", "E5 E5 D#5 C#5 A4")):
        for i, n, v, ln in zip((0, 3, 6, 10, 13), line.split(), (122, 100, 116, 120, 106), (2, 1, 3, 2, 3)):
            s.play(16 * bar + i, n, v, ln, cutoff=cut + (4 if i in (6, 10) else 0))


def piece():
    groove = a.piece().patterns[1]
    groove["S4"].clear()
    drone(groove["S4"], ((0, "G#2", 14), (14, "A2", 2)), 16, (44, 58))
    groove["D4"].step[0].cond = "1:4"

    floor = groove.copy()                                           # 1: the floor: no stab, no clap, the clangs alone
    floor["S1"].clear()
    drone(floor["S4"], ((0, "G#2", 16),), 16, (38,))
    for i in (4, 12, 20, 28, 36, 44, 52, 60):
        floor["D2"].step[i].cond = "4:4"
    floor["S2"].lock_all(cutoff=44)

    turn = groove.copy()                                            # 3: noise up into the hole
    turn["S4"].clear()
    turn["S4"].speed, turn["S4"].length = "1/4", 16
    turn["S4"].play(0, "G#4", 88, 15, sound=("NOISE", "INIT"), timbre=100, morph=14, harmonics=85, attack=40, sustain=100, release=2, cutoff=36)
    turn["S4"].lock(1, cutoff=96, slide=14)
    for t, i in (("D1", 60), ("S2", 61), ("S2", 62), ("S2", 63), ("S1", 60), ("S1", 62), ("D4", 61), ("D4", 62)):
        turn[t].step[i].on = 0
    for t in ("D1", "D2", "S1", "S2", "D3", "D4", "S3"):
        for st in turn[t].step:
            if st.cond in ("2:2", "1:2"):
                st.cond = None if st.cond == "2:2" else "NOT 1ST"
    turn["S3"].step[61].cond = None

    alarm = groove.copy()                                           # 4: the alarm, eight bars
    s = alarm["S4"]
    alarm.own.mixer[3].vol = 76
    s.clear()
    s.speed, s.length = "1/4", 32
    for k, n in enumerate("D#5 E5 D#5 E5 D#5 E5 F#5 E5 D#5 E5 F#5 E5".split()):
        s.play(2 * k, n, 86 + 2 * k, 2, cutoff=48 + 2 * k)
    for k, n in enumerate("D#5 E5 F#5 E5 D#5 E5 F#5 A5".split()):
        s.play(24 + k, n, 104 + 2 * k, 1, cutoff=72 + 3 * k)

    down = groove.copy()                                            # 5: the breakdown, eight bars: the melody whole, its roots held
    for t in ("S1", "S2", "S3", "D1", "D2", "D3", "D4"):
        down[t].clear()
    for t, v in ((0, 66), (1, 70), (3, 54)):                        # (it steps back, so that the drop is the louder)
        down.own.mixer[t].vol = v
    down.fx = Fx(hall=36, hall_time=68, tone=48, diffuse=80, mod=50, echo=30, echo_time="1/8.", feedback=50, quality="VINTAGE")
    s = down["S4"]
    s.clear()
    s.speed, s.length = "1/4", 32
    s.lock_all(attack=3, sustain=90, release=26, resonance=16, send=60)
    for i, n, v, ln, c in ((0, "D#5", 104, 3, 52), (3, "E5", 96, 1, 56), (4, "D#5", 100, 2, 54), (6, "B4", 96, 2, 50),
                           (8, "C#5", 104, 3, 54), (11, "D#5", 98, 1, 58), (12, "C#5", 100, 2, 56), (14, "A4", 96, 2, 52),
                           (16, "B4", 106, 3, 58), (19, "C#5", 100, 1, 60), (20, "D#5", 106, 2, 64), (22, "F#5", 112, 2, 70),
                           (24, "E5", 112, 3, 72), (27, "D#5", 106, 1, 70), (28, "C#5", 108, 2, 72), (30, "A4", 110, 2, 76)):
        s.play(i, n, v, ln, cutoff=c)
    b = down["S2"]
    b.speed, b.length = "1/4", 32
    b.lock_all(attack=6, decay=80, sustain=88, release=14, cutoff=50)
    for i, n in ((0, "G#1"), (8, "A1"), (16, "E1"), (24, "C#2")):
        b.play(i, n, 100, 8)
    f = down["S1"]                                                  # (the FM voice as a bell, its ratio a whole one)
    f.speed, f.length = "1/8", 64
    f.lock_all(harmonics=24, decay=44, sustain=0, release=30, send=70)
    for bar, line in enumerate(("G#4 D#4 B4", "G#4 D#4 B3", "A4 E4 C#5", "A4 E4 C#4", "G#4 E4 B4", "G#4 E4 B3", "G#4 E4 C#5", "A4 E4 C#5")):
        for i, n, v in zip((1, 4, 6), line.split(), (96, 84, 104)):
            f.play(8 * bar + i, n, v, 1, cutoff=52 + 3 * bar, pan=(36, 50, 64)[(1, 4, 6).index(i)])
    m = down["S3"]
    m.speed, m.length = "1/8", 64
    for i, n, v in ((8, "G#4", 112), (23, "E5", 104), (40, "G#4", 116), (55, "C#5", 108)):
        m.play(i, n, v)
    h = down["D3"]                                                  # (for its second round: the hats and a clap come back)
    h.speed, h.length = "1/16", 64
    h.hits("..x...x...x...x." * 3 + "..x...x.x.x.xxxx", loud=104, soft=78)
    down["D2"].hits("............X..." * 4, loud=108)
    down["D2"].lock_all(send=60)

    build = down.copy()                                             # 6: eight bars of roll, a note a beat, the breath held
    build.fx = groove.fx
    q = build["D2"]
    q.clear()
    q.speed, q.length = "1/8", 64
    for i in range(60):
        bar = i // 8
        if bar < 2 and i % 2 or bar == 7 and i % 8 > 3:
            continue
        q.hit(i, 80 + i * 45 // 60, tune=44 + i // 3, decay=34 - i // 5, vol=66,
              ratchet=1 if bar < 4 else 2 if bar < 6 else 4 if bar < 7 else 6)
    k = build["D1"]
    k.speed, k.length = "1/8", 64
    for i in range(0, 48):
        if i % 2 == 0 or i >= 32:
            k.hit(i, 100 + i // 2, tone=min(92, 40 + i), decay=30, vol=54)
    h = build["D3"]
    h.clear()
    h.length = 1
    s = build["S4"]                                                 # (the melody's rising half, then noise)
    s.clear()
    s.speed, s.length = "1/4", 32
    s.lock_all(attack=0, sustain=80, release=10, send=50)
    for k_, n in enumerate("D#5 E5 D#5 E5 F#5 E5 D#5 E5 D#5 E5 F#5 A5".split()):
        s.play(2 * k_ if k_ < 8 else 8 + k_, n, 100 + 2 * k_, 2 if k_ < 8 else 1, cutoff=52 + 3 * k_, vol=56 + 2 * k_)
    s.play(20, "G#4", 100, 10, sound=("NOISE", "INIT"), timbre=100, morph=14, harmonics=85, attack=60, sustain=100, release=2, cutoff=44, vol=58)
    s.lock(21, cutoff=100, slide=8)
    b = build["S2"]
    b.clear()
    b.speed, b.length = "1/4", 32
    b.lock_all(attack=2, decay=80, sustain=88, release=4)
    for i, n, ln, c in ((0, "C#2", 8, 46), (8, "C#2", 8, 52), (16, "A1", 8, 58), (24, "A1", 6, 66)):
        b.play(i, n, 104, ln, cutoff=c, vol=72 + i // 2)
    f = build["S1"]
    f.clear()
    f.speed, f.length = "1/16", 64
    f.lock_all(harmonics=28)
    for i in range(64):
        if i % 16 in (0, 3, 6, 9, 12, 14):
            f.play(i, "G#3" if i < 48 else "A3", 84 + i // 2, 1, cutoff=48 + i // 2)
    f.step[57].cond = f.step[60].cond = f.step[62].cond = "1:2"

    drop = groove.copy()                                            # 7: the drop: the melody as a stab, the rumble on its roots
    s = drop["S4"]
    drop.own.mixer[3].vol = 98
    theme(s)
    s.step[58].cond = s.step[61].cond = "1:2"                       # (its end: down, then up)
    s.play(57, "F#5", 116, 2, cutoff=76, cond="2:2")
    s.play(60, "G#5", 124, 3, cutoff=82, cond="2:2")
    for i in range(4, 64, 4):                                       # (a ride on the beats from the second round)
        drop["D4"].hit(i, 102, cond="NOT 1ST", sound=a.TICK, tone=62, decay=40, pan=62)
    bass(drop["S2"], ("G#1", "A1", "E2", "C#2"))
    for i in (61, 62, 63):
        drop["S2"].step[i].cond = "1:2"
    for i, n in ((20, "C#5"), (47, "B4"), (61, "G#4")):             # (the steel on the chords)
        drop["S3"].step[i].notes = n
    f = drop["S1"]
    f.clear()
    f.length = 64
    for bar, n in enumerate(("G#3", "A3", "E3", "C#4")):
        for i, v, c in ((2, 104, 66), (8, 116, 76), (15, 98, 70)):
            f.play(16 * bar + i, n, v, 1, cutoff=c)
    f.lock_all(harmonics=24)

    broken = drop.copy()                                            # 8: the kick broken, the bass in its holes
    k = broken["D1"]
    k.clear()
    k.length = 64
    for bar in range(4):
        for i, v in ((0, 124), (3, 116), (10, 120)) if bar < 3 else ((0, 124), (4, 120), (8, 120), (10, 112), (12, 122), (14, 116), (15, 120)):
            k.hit(16 * bar + i, v)
    q = broken["D2"]
    for bar in range(3):
        for i in (4, 12):
            q.step[16 * bar + i].on = 0
        q.hit(16 * bar + 8, 124)
    pats = {1: floor, 2: groove, 3: turn, 4: alarm, 5: down, 6: build, 7: drop, 8: broken}
    song = Song([Row(1, 1, "S2 S4 D2 D4"), Row(1, 1, "S4 D4"), Row(1, 2), Row(2, 2, "S4"), Row(2, 1), Row(3, 1), Row(4, 2),
                 Row(5, 1, "D2 D3"), Row(5, 1), Row(6, 1), Row(7, 4), Row(8, 2), Row(7, 2), Row(4, 1), Row(1, 2), Row(1, 1, "S2 D1 D3 D4")], at_end="STOP")
    master = a.piece().master
    master.attack = 14
    return Piece("HARD TECHNO", "SONG", "REDLINE", pats, master, song=song, about=__doc__, tail=5.0)
