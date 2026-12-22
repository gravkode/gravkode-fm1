# SPDX-License-Identifier: MPL-2.0
"""TECHNO, NIGHT SHIFT, the song: three and a quarter minutes at 132, grown from A. Kick, steam and a stab behind a door; the hats; the bass that
growls; all of A; the kick loses its step for eight bars; then no floor at all, a hum, and the stab alone, opening for sixteen bars until it
screams; half a bar of nothing; the hardest kick, the ride, the stab chopped in threes; the hall is switched off and it is cut dry."""
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import a                                                            # noqa: E402
from studio import *                                                # noqa: E402

N, F, L = ("A3", "A#4"), ("A3", "D#4"), ("A3", "C4")                # (the ninth, the tritone, the low third)


def fx(p, **v):
    f = p.fx
    for k, x in v.items():
        setattr(f, k, x)
    p.fx = f


def vol(p, **v):
    for t, x in v.items():
        p.own.mixer[("S1", "S2", "S3", "S4", "D1", "D2", "D3", "D4").index(t)].vol = x


def stab(p, strokes, speed="1/8", length=64):
    """(step, notes, velocity, cutoff, decay[, ratchet])"""
    c = p["S1"]
    c.clear()
    c.speed, c.length = speed, length
    for i, n, v, cut, dec, *r in strokes:
        c.play(i, n, v, 1, cutoff=cut, decay=dec, ratchet=r[0] if r else 1)


def heavy(p):
    """the harder kick, the one with a peak where its body is"""
    p.own.sounds[4] = drum("KICK", "INDUSTRIAL", tune=43, tone=92, decay=37, punch=100, sweep=84, drive=95, click=96, color=64, level=100)
    m = p.own.mixer[4]
    m.vol, m.filter, m.resonance = 65, 62, 60


def ride(p, vel=104):
    """a ride on every beat, all the time"""
    for i in range(0, 64, 4):
        p["D4"].step[i].cond = None                                 # (A has it every other time)
        p["D4"].hit(i, vel, decay=30, tone=94, pan=66)


def piece():
    full = a.piece().patterns[1]                                    # 3: A as it is

    door = full.copy()                                              # 1: behind a door: no bass
    door["S2"].clear()
    door["S2"].length = 64
    stab(door, ((1, N, 118, 30, 30), (11, N, 104, 32, 30), (17, N, 120, 35, 34), (27, F, 112, 37, 34), (33, N, 122, 40, 38), (43, N, 110, 43, 38), (49, N, 124, 46, 42),
                (59, F, 118, 50, 46), (62, N, 122, 56, 30, 2)))
    for i in range(0, 64, 4):
        door["D4"].step[i].on = 0
    fx(door, hall=58)
    vol(door, D3=46, D4=48)

    growl = full.copy()                                             # 2: the bass, the stab still half shut, no ride
    stab(growl, ((1, N, 120, 38, 26), (6, N, 100, 40, 26), (17, N, 122, 42, 28), (22, F, 108, 44, 28), (33, N, 122, 46, 32), (38, N, 104, 47, 28), (49, N, 124, 50, 36),
                 (54, F, 112, 52, 32), (57, F, 114, 54, 32), (62, N, 120, 60, 28, 2)))
    for i in range(0, 64, 4):
        growl["D4"].step[i].on = 0

    limp = full.copy()                                              # 4: the kick loses its step; the stab in pieces, the tape near its edge
    k = limp["D1"]
    k.clear()
    k.hits("X..X..X...X....." "X..X..X....X..X." "X..X..X...X....." "X..X..X.X..X..x.", loud=124, soft=104)
    k.step[56].cond = "NOT FILL"
    stab(limp, ((2, N, 126, 58, 40), (13, N, 112, 54, 28, 2), (18, N, 126, 62, 44), (30, F, 118, 60, 30, 3), (34, N, 126, 66, 48), (45, N, 114, 60, 30, 2), (50, N, 127, 70, 52),
                (61, F, 122, 74, 34, 4)))
    fx(limp, feedback=75)

    alone = full.copy()                                             # 5: the stab alone, a beat a step, sixteen bars
    fx(alone, hall=62, hall_time=76, tone=56, feedback=75)
    for t in ("S2", "S4", "D1", "D2", "D3", "D4"):
        alone[t].clear()
    at = (1, 5, 9, 12, 17, 20, 23, 25, 28, 31, 33, 35, 37, 39, 41, 43, 45, 47, 48, 49, 50, 51, 52, 53, 54, 55, 56, 57, 58, 59, 60, 61)
    stab(alone, [(i, N if k % 4 != 3 else F, 116 + min(11, i // 5), 34 + round(50 * (i / 61) ** 1.2), 36 + round(50 * i / 61), 1 if i < 48 else 2 if i < 56 else 4)
                 for k, i in enumerate(at)], "1/4")
    for i in at:
        alone["S1"].lock(i, resonance=56 + round(26 * i / 61), mix_filter=58 + round(18 * i / 61))
        if i >= 48:                                                 # (the last four bars an octave up)
            alone["S1"].step[i].notes = [n + 12 for n in alone["S1"].step[i].notes]
    alone["S1"].sidechain = {"source": None}
    alone.own.sounds[1] = synth("ANALOG", auto=1, timbre=80, morph=80, harm=52, attack=30, decay=90, sustain=100, release=6, short=0, cutoff=40, res=40, ftype="DIRTY",
                                env=50, drive=80, dtype=DIRTY, sub=80, subwave=SINE, suboct=0, lfo="cutoff", lfo_rate=1, lfo_depth=30)
    vol(alone, S1=92, S2=60, S4=84)
    s = alone["S2"]                                                 # the transformer
    s.speed, s.length = "1/4", 64
    s.sidechain = {"source": None}
    s.play(0, "A1", 100, 48, cutoff=36)
    s.play(48, "A#1", 104, 13, cutoff=48)
    s = alone["S4"]                                                 # steam, all of it
    s.speed, s.length = "1/4", 64
    s.play(32, "C6", 110, 29, decay=100, sustain=100, attack=50, release=2, flt_type="LP", cutoff=26, vol=40, send=40)
    s.lock(33, cutoff=94, vol=96, slide=28)
    q = alone["D2"]
    q.length = 64
    for i, t, pan, cd in ((0, 30, 26, "1ST"), (36, 24, 76, "2:4"), (4, 38, 60, "3:4")):
        q.hit(i, 120, sound=("RING HAT", "INDUSTRIAL"), tune=t, tone=40, decay=66, noise=8, vol=62, send=94, pan=pan, cond=cd)
    h = alone["D3"]
    h.length = 64
    for i in range(0, 56, 2):
        h.hit(i, 60 + i, cond="4:4", decay=12 + i // 5, tone=84)

    drop = full.copy()                                              # 6: the hardest: the other kick, the ride, the stab wide open
    heavy(drop)
    ride(drop)
    stab(drop, ((1, N, 126, 64, 44), (4, N, 108, 58, 30), (6, N, 118, 66, 36), (11, N, 126, 68, 46), (14, F, 118, 64, 32), (17, N, 126, 68, 48), (20, N, 108, 60, 30),
                (22, F, 122, 72, 40), (27, N, 126, 72, 50), (30, F, 120, 70, 34, 3), (33, N, 127, 74, 52), (36, N, 110, 64, 32), (38, N, 120, 72, 40), (43, N, 126, 76, 54),
                (46, F, 120, 70, 34), (49, N, 127, 78, 56), (52, N, 112, 68, 34), (54, F, 122, 78, 44), (57, F, 124, 80, 46), (59, N, 127, 82, 52), (62, N, 127, 88, 34, 4)))
    for x in drop["S2"].on():
        drop["S2"].lock(x.index, cutoff=min(100, drop["S2"].locks(x.index)["cutoff"] + 4))
    h = drop["D3"]                                                  # (the hats' threes now run over two bars, and stumble at the end of them)
    h.clear()
    h.length = 32
    for i in range(32):
        acc = i in (2, 5, 8, 11, 14, 18, 21, 24, 27, 30)
        h.hit(i, 124 if acc else (74, 56, 92, 62)[i % 4], micro=(0, 7, 0, -5)[i % 4], decay=26 if acc else (12, 10, 16, 11)[i % 4], tone=90 if acc else (80, 74, 84, 78)[i % 4],
              pan=(30, 62, 44, 24)[i % 4])
    h.step[31].ratchet = 3
    fx(drop, feedback=62)

    saw = drop.copy()                                               # 7: the stab in sixteenths, threes against the four, two bars open and two shut
    c = []
    for k, i in enumerate(range(2, 62, 3)):
        c.append((i, (N, N, F, N, L)[k % 5], 126 if k % 3 == 0 else 108, 56 + round(26 * (1 - abs(i - 32) / 32)), 24 + (12 if k % 3 == 0 else 0), 1))
    stab(saw, c + [(62, N, 127, 90, 24, 3)], "1/16")
    saw["S1"].step[62].cond = "2:2"
    for i, n in ((13, "C2"), (14, "A#1"), (29, "D#2"), (45, "C2"), (46, "A#1")):
        saw["S2"].step[i].notes = n
    fx(saw, echo=52, feedback=50)

    cut = drop.copy()                                               # 8: the hall switched off: four dry bars, one last blow
    fx(cut, hall=0, echo=0, feedback=0)
    for t in ("S1", "S4"):
        cut[t].clear()
        cut[t].speed, cut[t].length = "1/16", 64
    for t in ("S2", "D1", "D2", "D3", "D4"):
        cut[t].length = 64
        for x in cut[t].step[48:]:
            x.on = 0
    for t in ("D1", "D2", "D4"):
        for x in cut[t].on():
            x.cond = None if x.cond != "FILL" else x.cond
    cut["S1"].play(48, N, 127, 1, cutoff=84, decay=34)
    cut["S2"].play(48, "A1", 124, 1, cutoff=60)
    cut["D1"].hit(48, 126)
    cut["D2"].hit(48, 124)

    patterns = {1: door, 2: growl, 3: full, 4: limp, 5: alone, 6: drop, 7: saw, 8: cut}
    song = Song([Row(1, 1, mute="D3 D4"), Row(1, 1), Row(2, 2), Row(3, 2), Row(4, 1), Row(5, 1), Row(6, 2), Row(7, 2), Row(6, 1, mute="D2"), Row(8, 1)], at_end="STOP")
    return Piece("TECHNO", "SONG", "NIGHT SHIFT", patterns, a.piece().master, song=song, about=__doc__, tail=2.0)
