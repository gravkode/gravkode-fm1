# SPDX-License-Identifier: MPL-2.0
"""DUB TECHNO, SMOULDER, the song: three minutes and fifty-six seconds at 122, grown from A. The chord alone in the crackle, the kick, the bass; the
groove opens over thirty-two bars and takes a clap; the kick goes, an electric piano answers from far off, the kick is heard through a
wall; it comes back with a ride; the harmony moves for once, G flat, A flat, B flat minor; then part after part is put out, and the echo stays."""
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import a                                                            # noqa: E402
from studio import *                                                # noqa: E402

CRACKLE = synth("PARTICLE", auto=1, timbre=46, morph=60, harm=100, attack=0, decay=90, short=0, sustain=100, release=30, cutoff=62, res=0,
                ftype="HP", extra={0: 20, 1: 0})
PIANO = synth("WINTRHODES", timbre=52, morph=60, attack=2, decay=74, exp=1, short=0, sustain=0, release=60, cutoff=62, res=10, ftype="LADDER", env=56,
              drive=24, dtype=TAPE, drift=36)
CLAP = dict(sound=("SNARE", "CLUB"), tune=30, decay=34, tone=56, snappy=100, sweep=44, click=30, color=44, body=0)


def fx(p, **v):
    f = p.fx
    for k, x in v.items():
        setattr(f, k, x)
    p.fx = f


def give(p, track, sound, vol, send, pan=50, width=0):
    """a track of the pattern with another sound and its place in the mixer"""
    t = ("S1", "S2", "S3", "S4").index(track)
    p.own.sounds[t] = sound
    m = p.own.mixer[t]
    m.vol, m.send, m.pan, m.width = vol, send, pan, width


def chord(p, strokes, up=0, longer=0):
    """the chord's strokes: (eighth, note, chord, velocity, cutoff, decay)"""
    c = p["S1"]
    c.clear()
    c.speed, c.length = "1/8", 64
    for i, n, ch, v, cut, dec in strokes:
        c.play(i, n, v, 1, harmonics=CHORD[ch], cutoff=cut + up, decay=min(100, dec + longer), pan=50 if v > 100 else 32 if i % 4 else 68)


def crackle(p, vol=46):
    s = p["S4"]
    s.clear()
    give(p, "S4", CRACKLE, vol, 16, 50, 100)
    s.speed, s.length = "1/2", 16
    s.play(0, "C8", 70, 16)


def clap(p, every=8):
    """the clap far back, on two and four where the rim was"""
    q = p["D2"]
    for i in range(4, 64, every):
        q.hit(i, 92, send=70, vol=57, **CLAP)


def ride(p, vel=60):
    for i in range(2, 16, 4):
        p["D3"].hit(i, vel, sound=("RING HAT", "WARM"), tone=80, decay=34, noise=76, sweep=36, pan=62)


def kick(p):
    """the same four beats, eight bars long: the last beat of the sixteenth bar is left to the echo"""
    k = p["D1"]
    k.clear()
    k.speed, k.length = "1/8", 64
    for i in range(0, 64, 2):
        k.play(i, "C2", 120)
    for i in (28, 30, 60):
        k.step[i].cond = "NOT FILL"
    k.step[62].cond = "1:2"


FAR = ((1, "A#3", "m9", 112, 30, 44), (11, "A#3", "m9", 96, 32, 48), (17, "A#3", "m9", 116, 36, 52), (27, "D#4", "m7", 108, 38, 56),
       (33, "A#3", "m9", 118, 42, 60), (43, "A#3", "m9", 102, 45, 62), (49, "D#4", "m7", 116, 47, 62), (59, "F3", "m7", 108, 44, 54))
OPEN = ((1, "A#3", "m9", 118, 52, 52), (4, "A#3", "m9", 80, 46, 40), (11, "A#3", "m9", 106, 55, 58), (17, "A#3", "m9", 118, 58, 62), (22, "A#3", "m9", 86, 52, 48),
        (27, "D#4", "m7", 116, 61, 68), (30, "D#4", "m7", 84, 54, 50), (33, "A#3", "m9", 118, 64, 72), (43, "A#3", "m9", 108, 66, 76), (46, "A#3", "m9", 84, 58, 62),
        (49, "D#4", "m7", 118, 62, 70), (54, "D#4", "m7", 88, 55, 56), (59, "F3", "m7", 114, 54, 54), (62, "F3", "m7", 90, 50, 44))
GLOW = ((1, "F#3", "M9", 118, 52, 60), (6, "F#3", "M9", 84, 47, 46), (11, "F#3", "M9", 108, 55, 64), (17, "G#3", "69", 118, 58, 66), (22, "G#3", "69", 86, 52, 50),
        (27, "G#3", "69", 110, 61, 70), (33, "A#3", "m9", 118, 64, 76), (38, "A#3", "m9", 86, 58, 60), (43, "A#3", "m9", 110, 66, 78),
        (49, "A#3", "m9", 118, 60, 70), (54, "D#4", "m7", 90, 56, 58), (59, "D#4", "m7", 114, 54, 60))


def piece():
    groove = a.piece().patterns[1]                                  # 2: A as it is

    kick(groove)
    for x in groove["D4"].on():                                     # (the open hat a little later than the bass)
        x.cond = x.cond or "NOT 1ST"

    mist = groove.copy()                                            # 1: the chord far off, crackle
    chord(mist, FAR)
    mist["S3"].clear()
    mist["S3"].length = 16
    crackle(mist)
    fx(mist, hall=46, tone=24)
    for i in (2, 6, 10, 14):
        mist["D4"].step[i].on = 0
    mist["S2"].lock_all(cutoff=34)

    lit = groove.copy()                                             # 3: more light, the clap, a fifth over the bass
    chord(lit, OPEN, -2)
    clap(lit)
    for x in lit["D4"].on():
        x.cond = "2:2" if x.index == 61 else None
    lit.own.mixer[3].vol = 56
    lit["S2"].play(38, "C#3", 84, 2)
    lit["S2"].play(22, "G#2", 82, 2, cond="2:2")

    wall = groove.copy()                                            # 4: no floor: the piano, and a kick behind a wall
    fx(wall, hall=52, hall_time=84, tone=36, feedback=77)
    chord(wall, FAR, 10, 14)
    give(wall, "S4", PIANO, 72, 92, 58, 60)
    wall.own.mixer[0].vol, wall.own.mixer[1].vol, wall.own.mixer[2].vol = 76, 78, 60
    s = wall["S4"]
    s.clear()
    s.speed, s.length = "1/4", 64
    s.sidechain = {"source": None}
    for i, n, v in ((2, "F5", 96), (4, "D#5", 88), (10, "C#5", 92), (12, "A#4", 86), (18, "F5", 98), (20, "G#5", 92), (26, "F#5", 96), (28, "D#5", 88),
                    (34, "F5", 100), (36, "D#5", 92), (42, "C#5", 96), (44, "A#4", 90)):
        s.play(i, n, v, 2)
    s.play(50, "C6", 100, 13, sound=("NOISE", "WARM"), timbre=94, morph=6, harmonics=100, attack=60, sustain=100, release=10, cutoff=26, vol=34, send=40, flt_type="LP")
    s.lock(51, cutoff=92, vol=100, slide=11)
    b = wall["S2"]
    b.clear()
    b.speed, b.length = "1/8", 64
    for i, n, ln in ((0, "A#2", 14), (16, "A#2", 8), (26, "D#3", 5), (32, "A#2", 14), (48, "D#3", 8), (58, "F2", 5)):
        b.play(i, n, 92, ln, cutoff=33)
    wall["D4"].clear()
    k = wall["D1"]
    for x in k.on():
        x.cond, x.vel = "2:2" if x.index < 40 else "FILL", 104      # (bars nine to thirteen, then nothing)
        k.lock(x.index, mix_filter=32, vol=74)
    q = wall["D2"]
    q.clear()
    for i, v in ((12, 92), (28, 80), (44, 96), (59, 84)):
        q.hit(i, v)
    q.length = 64
    for x in wall["D3"].on():
        x.vel = max(20, x.vel - 24)

    floor = lit.copy()                                              # 5: the kick is back, all of it
    chord(floor, OPEN, 2, 6)
    ride(floor)
    floor.own.mixer[0].vol, floor.own.mixer[1].vol, floor.own.mixer[3].vol = 92, 95, 60
    for i in (14, 46):
        floor["D2"].hit(i, 88, tune=70)
    floor["D4"].lock_all(decay=46)

    glow = floor.copy()                                             # 6: the harmony moves, for once
    chord(glow, GLOW, 2, 4)
    s = glow["S3"]
    s.clear()
    s.length = 32
    for i, n, ch, ln, cut in ((0, "F#2", "M9", 8, 46), (8, "G#2", "69", 8, 49), (16, "A#2", "m9", 10, 52), (26, "D#3", "m7", 6, 48)):
        s.play(i, n, 96, ln, harmonics=CHORD[ch], cutoff=cut, slide=2)
    b = glow["S2"]
    b.clear()
    b.speed, b.length = "1/8", 64
    for bar, (n, m) in enumerate((("F#2", "F#2"), ("F#2", "C#3"), ("G#2", "G#2"), ("G#2", "D#3"), ("A#2", "A#2"), ("A#2", "C#3"), ("A#2", "A#2"), ("D#3", "C#3"))):
        b.play(8 * bar + 1, n, 112, 3)
        b.play(8 * bar + 5, m, 100, 2)
    give(glow, "S4", PIANO, 66, 92, 60, 60)
    glow.own.mixer[0].vol, glow.own.mixer[2].vol = 84, 58
    s = glow["S4"]
    s.clear()
    s.speed, s.length = "1/8", 64
    s.sidechain = {"source": "D1", "depth": 40, "threshold": 36, "attack": 2, "release": 12, "ratio": 4}
    for i, n, v in ((4, "F5", 96), (7, "C#5", 84), (20, "D#5", 96), (23, "C5", 84), (36, "F5", 100), (39, "G#5", 92), (52, "F5", 92), (55, "C#5", 84), (60, "A#4", 88)):
        s.play(i, n, v, 2)

    ash = groove.copy()                                             # 7: put out, part by part
    chord(ash, tuple(x for x in FAR if x[3] > 100), 4, 6)
    crackle(ash)
    ash["S3"].clear()
    ash["S3"].length = 16
    fx(ash, hall=46, feedback=74)
    for i in (18, 34, 50):
        ash["D4"].step[i].on = 0

    last = groove.copy()                                            # 8: the last stroke, and what the echo does with it
    for t in ("S2", "S3", "D1", "D2", "D3", "D4"):
        last[t].clear()
        last[t].speed, last[t].length = "1/16", 64
    fx(last, hall=54, hall_time=88, feedback=78)
    chord(last, ((1, "A#3", "m9", 116, 48, 84), (17, "A#3", "m9", 84, 36, 70)))
    crackle(last)
    last["D1"].hit(0, 116, cond="1ST")

    patterns = {1: mist, 2: groove, 3: lit, 4: wall, 5: floor, 6: glow, 7: ash, 8: last}
    song = Song([Row(1, 1, mute="S2 D1 D2 D3 D4"), Row(1, 1, mute="S2"), Row(2, 1), Row(3, 1), Row(4, 1), Row(5, 1), Row(6, 2), Row(7, 1), Row(7, 1, mute="S2 D2 D4"),
                 Row(8, 1)], at_end="STOP")
    return Piece("DUB TECHNO", "SONG", "SMOULDER", patterns, a.piece().master, song=song, about=__doc__, tail=5.0)
