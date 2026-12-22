# SPDX-License-Identifier: MPL-2.0
"""DUB TECHNO, SMOULDER, the song: three and a half minutes at 128, grown from E, whose kick never lands on the third beat. A transformer, a kick
behind a wall, a rim; the wall falls and the bass is in front; all of E; the desk is played, the bass left alone with a shot in the tape; the bass
climbs a semitone and back; the floor goes, the transformer wails up two octaves; one kick alone, on the third beat; then on all four of them,
the hardest; the room is switched off and the bass has the last word, dry."""
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import e                                                            # noqa: E402
from studio import *                                                # noqa: E402

T = ("S1", "S2", "S3", "S4", "D1", "D2", "D3", "D4")


def fx(p, **v):
    f = p.fx
    for k, x in v.items():
        setattr(f, k, x)
    p.fx = f


def vol(p, **v):
    for t, x in v.items():
        p.own.mixer[T.index(t)].vol = x


def stab(p, strokes):
    """(step, note, velocity, cutoff, decay[, ratchet[, condition]])"""
    c = p["S1"]
    c.clear()
    c.length = 64
    for i, n, v, cut, dec, *r in strokes:
        c.play(i, n, v, 1, cutoff=cut, decay=dec, ratchet=r[0] if r else 1, cond=r[1] if len(r) > 1 else None)


def piece():
    full = e.piece().patterns[1]                                    # 2: E as it is; without its stab too, by the song's mute

    wall = full.copy()                                              # 1: the kick behind a wall, the transformer near
    wall["S1"].clear()
    wall["S2"].clear()
    wall["D4"].clear()
    wall.own.mixer[4].filter, wall.own.mixer[4].resonance = 30, 20
    vol(wall, S3=60, D1=70)
    fx(wall, hall=60)

    desk = full.copy()                                              # 3: the desk is played: the bass alone, one stroke and one shot thrown into the tape
    desk["D1"].clear()
    desk["D1"].hits("X..............." "................" "X.....X........." "................", loud=124)
    desk["D4"].clear()
    stab(desk, ((3, "F#3", 126, 74, 50), (38, "F#3", 126, 80, 56, 1, "1:2"), (35, "G3", 126, 84, 40, 3, "2:2")))
    q = desk["D2"]
    for i in (12, 20, 28, 36, 44, 52, 60, 63, 27):
        q.step[i].on = 0
    q.lock(4, send=100)
    fx(desk, echo=84, feedback=82)

    climb = full.copy()                                             # 4: two bars on the root, two a semitone over it; a denser stab, another stumble
    for x in climb["S2"].on():
        if x.index >= 32:
            x.notes = [n + 1 for n in x.notes]
    climb["D1"].clear()
    climb["D1"].hits("X..X..X....X..X." "X.....X...X..X.." "X..X..X....X..X." "X..X..X...X..xX.", loud=124, soft=104)
    climb["D1"].step[61].cond = "NOT FILL"
    stab(climb, ((3, "F#3", 126, 62, 34), (9, "F#3", 108, 58, 24), (13, "F#3", 116, 64, 26, 2), (22, "F#3", 124, 68, 40), (29, "C4", 116, 66, 26), (35, "G3", 126, 72, 42),
                 (41, "G3", 110, 64, 24), (45, "G3", 118, 70, 28, 2), (54, "G3", 126, 78, 44), (60, "F#3", 126, 84, 30, 4)))

    wail = full.copy()                                              # 5: no floor; the transformer wails, sixteen bars, a beat a step
    for t in ("S1", "S2", "D1", "D2", "D3", "D4"):
        wail[t].clear()
    wail.own.sounds[2] = synth("ANALOG", auto=1, timbre=80, morph=80, harm=52, attack=6, decay=90, sustain=100, release=12, short=0, cutoff=46, res=66, ftype="DIRTY",
                               env=50, drive=92, dtype=DIRTY, lfo="cutoff", lfo_rate=38, lfo_depth=46)
    s = wail["S3"]
    s.clear()
    s.speed, s.length = "1/4", 64
    s.sidechain = {"source": None}
    for i, n, ln in ((0, "F#2", 24), (24, "G2", 8), (32, "F#3", 12), (44, "G3", 4), (48, "F#4", 8), (56, "G4", 5)):
        s.play(i, n, 116, ln)
    s.lock(0, cutoff=36, mix_filter=56, send=20)
    s.lock(1, cutoff=88, mix_filter=70, send=70, slide=59)
    vol(wail, S1=88, S3=74)
    c = wail["S1"]                                                  # (pieces of the stab in the tape)
    c.speed, c.length = "1/4", 64
    for i, n in ((3, "F#3"), (14, "F#3"), (21, "C4"), (30, "G3"), (37, "F#3"), (43, "C4"), (51, "F#3"), (55, "G3")):
        c.play(i, n, 126, 1, cutoff=62 + i // 3, decay=44, ratchet=1 if i < 40 else 3)
    c.sidechain = {"source": None}
    q = wail["D2"]                                                  # the shots: every other bar, every bar, every beat, then in rolls
    q.speed, q.length = "1/4", 64
    for i in list(range(2, 32, 8)) + list(range(34, 48, 4)) + list(range(48, 60)):
        q.hit(i, 104 + i // 3, send=84 if i < 48 else 50, ratchet=1 if i < 52 else 2 if i < 56 else 4)
    q.hit(0, 124, sound=("RING HAT", "INDUSTRIAL"), tune=24, tone=36, decay=70, noise=6, vol=66, send=96, pan=70)
    k = wail["D1"]                                                  # the kick, once, where it has never been
    k.speed, k.length = "1/4", 64
    k.hit(62, 126)
    fx(wail, hall=62, hall_time=76, feedback=78)

    four = full.copy()                                              # 6: on all four; a ride; the stab wide open
    four["D1"].clear()
    four["D1"].hits("X...X...X...X..." "X...X...X...X..." "X...X...X...X..." "X...X...X...X.X.", loud=126)
    four["D1"].step[62].cond = "2:2"
    four["D1"].step[56].cond = "NOT FILL"
    vol(four, D1=90, D4=66, S1=100)
    for i in range(0, 64, 4):
        four["D4"].hit(i, 104, sound=("RING HAT", "INDUSTRIAL OPEN"), decay=30, tone=94, pan=66)
    stab(four, ((3, "F#3", 126, 74, 44), (6, "F#3", 108, 66, 26), (11, "F#3", 122, 74, 34), (13, "F#3", 116, 70, 26, 2), (19, "F#3", 126, 78, 46), (22, "F#3", 112, 70, 28),
                (28, "G3", 124, 80, 32, 3), (35, "F#3", 126, 80, 48), (38, "F#3", 112, 72, 28), (43, "C4", 122, 78, 34), (46, "C4", 116, 74, 26), (51, "F#3", 127, 84, 50),
                (54, "F#3", 116, 78, 30), (60, "G3", 127, 90, 30, 4)))

    dry = four.copy()                                               # 7: no hall, no tape: two bars of it, one of the kick, the bass opens its throat and is cut
    fx(dry, hall=0, echo=0, feedback=0)
    for t in ("S1", "S3"):
        dry[t].clear()
        dry[t].speed, dry[t].length = "1/16", 64
    for t, a in (("S2", 32), ("D1", 48), ("D2", 48), ("D4", 32)):
        for x in dry[t].step[a:]:
            x.on = 0
    dry["D3"].length = 64
    for i in range(14, 48):
        dry["D3"].hit(i, dry["D3"].step[i % 14].vel, decay=24 if i % 14 in (0, 3, 7, 9, 12) else 11)
    dry["D1"].hit(48, 127)
    dry["S2"].play(48, "F#2", 126, 8, timbre=26, cutoff=42)
    dry["S2"].lock(49, timbre=96, cutoff=72, slide=7)
    dry["D2"].step[56].cond, dry["D2"].step[56].ratchet = None, 1
    dry["D2"].hit(56, 122)

    patterns = {1: wall, 2: full, 3: desk, 4: climb, 5: wail, 6: four, 7: dry}
    song = Song([Row(1, 1, mute="D3"), Row(1, 1), Row(2, 2, mute="S1"), Row(2, 2), Row(3, 1), Row(4, 2), Row(5, 1), Row(6, 2), Row(6, 1, mute="S1 D4"), Row(7, 1)], at_end="STOP")
    return Piece("DUB TECHNO", "SONG", "SMOULDER", patterns, e.piece().master, song=song, about=__doc__, tail=2.0)
