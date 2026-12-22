# SPDX-License-Identifier: MPL-2.0
"""AMBIENT SONG, FIRST LIGHT: down the shaft and to a stop, F minor at 66 BPM, sixty-four bars, grown from B. The mouth of the shaft: wind,
a pipe, the horn far off. B, whole. The engine stops, and for six bars there is no low note at all. It starts again and the chords climb over
F; at the deepest level the cable's note moves for the first time, to B flat, G flat, A flat and C, whose E is the way home. It runs down."""
import importlib.util
from studio import *

_spec = importlib.util.spec_from_file_location("ambient_b", Path(__file__).with_name("b.py"))
shaft = importlib.util.module_from_spec(_spec)
_spec.loader.exec_module(shaft)
wave = shaft.wave

F, FLAT, AFLAT, BFLAT, C = 36, 38, 42, 46, 50                       # (the engine's TUNE at F, G flat, A flat, B flat, C)
PIPE = {F: 35, FLAT: 37, AFLAT: 41, BFLAT: 45, C: 49}                # (a pipe's at the same roots)


def level(b, bars, **speeds):
    """a pattern of B's sounds with nothing in it, so many bars long; a track's speed is B's unless it is named"""
    q = b.copy()
    for t in q.tracks:
        t.clear()
        t.speed = speeds.get(t.name, {"S1": "1/2", "S2": "1/2", "S4": "1/2", "D3": "1/4"}.get(t.name, "1/8"))
        t.length = bars * {"1/2": 2, "1/4": 4, "1/8": 8}[t.speed]
    return q


def cable(p, *notes_):
    """the drone: step, note, length, then VOL, CUTOFF, TIMBRE, HARMONICS there and, over so many steps, where they glide to"""
    for at, n, ln, a, over, b in notes_:
        names = ("vol", "cutoff", "timbre", "harmonics")
        p["S1"].play(at, n, 100, ln, **dict(zip(names, a)))
        if over:
            p["S1"].lock(at + 1, slide=over, **dict(zip(names, b)))


def horn(p, *notes_, **locks):
    for i, n, v, ln in notes_:
        p["S3"].play(i, n, v, ln, **locks)


def chords(p, *notes_):
    for at, n, ch, v, ln, cut, inv in notes_:
        p["S2"].play(at, n, v, ln, harmonics=CHORD[ch], cutoff=cut, timbre=inv)
        p["S2"].lock(at + 2, timbre=inv + 12, slide=ln - 2)


def choir(p, *notes_):
    for at, n, v, ln, vowel in notes_:
        p["S4"].play(at, n, v, ln, morph=vowel)


def signal(p, at, **locks):
    """three strokes and two: haul"""
    for i, v in ((0, 74), (1, 66), (2, 80), (4, 62), (6, 72)):
        p["D2"].hit(at + i, v, sound=("SNARE", "INDUSTRIAL"), tone=100, snappy=0, body=100, tune=74, decay=64, pan=62, **locks)


def pipes(p, *hits):
    for i, tune, v, w in hits:
        p["D2"].hit(i, v, tune=tune, pan=w)


def chains(p, *hits):
    for i, v, tune, n, dec in hits:
        p["D4"].play(i, "C4", v, 1, tune=tune, ratchet=n, decay=dec, pan=(80, 66, 34)[i % 3])


def piece():
    B = shaft.piece()
    b = B.patterns[1]

    # 1 the mouth of the shaft, eight bars: everything far, the cable's note rises out of nothing
    m = level(b, 8)
    wave(m["D3"], 0, (80, 96, 78, 48, 22), (38, 60), (60, 36))
    wave(m["D3"], 17, (18, 42, 66, 76, 52, 24), (44, 64), (34, 64))
    pipes(m, (1, PIPE[F], 116, 28), (13, PIPE[F] + 24, 76, 70), (21, PIPE[BFLAT], 96, 40), (45, PIPE[F] + 24, 72, 60))
    cable(m, (1, "F2", 15, (36, 24, 22, 20), 12, (60, 36, 30, 20)))
    horn(m, (17, "F3", 78, 4), (21, "C4", 68, 10), vol=54, send=96)
    horn(m, (49, "F3", 84, 10), vol=60, send=90)
    choir(m, (5, "C3", 84, 5, 34))
    chains(m, (34, 54, 34, 6, 10), (56, 60, 36, 4, 14))

    # 3 the engine has stopped, six bars: the choir, a pipe, a call that nobody answers; then the signal, near
    q = level(b, 6)
    q.own.mixer[3].vol, q.own.mixer[5].vol = 100, 100
    choir(q, (0, "C3", 112, 4, 34), (4, "C#3", 116, 4, 16), (8, "C3", 108, 4, 50))
    pipes(q, (2, PIPE[F] + 24, 104, 70), (15, PIPE[BFLAT], 112, 30), (31, PIPE[F] + 24, 84, 64))
    horn(q, (20, "F3", 104, 9), vol=82, send=88)
    chains(q, (11, 52, 30, 6, 10))
    wave(q["D3"], 4, (22, 48, 60, 40, 18), (30, 42), (66, 30))
    signal(q, 40, send=70)

    # 4 going down, eight bars: a chord every two bars, each a step higher over the same F; the horn's answer climbs with it
    d = level(b, 8)
    d.own.mixer[1].vol, d.own.mixer[2].vol = 82, 68
    cable(d, (0, "F2", 16, (62, 36, 26, 20), 14, (80, 50, 62, 32)))
    chords(d, (0, "F3", "m9", 90, 4, 66, 40), (4, "F#3", "M7", 98, 4, 70, 38), (8, "G#3", "69", 106, 4, 74, 42), (12, "A#3", "m9", 114, 4, 80, 44))
    choir(d, (1, "C3", 90, 4, 34), (5, "C#3", 96, 4, 16), (9, "D#3", 102, 4, 34), (13, "F3", 108, 3, 60))
    horn(d, (1, "F3", 88, 4), (5, "C4", 82, 9), (17, "F3", 94, 4), (21, "C#4", 98, 3), (24, "A#3", 84, 6), (33, "F3", 100, 4), (37, "D#4", 108, 4),
         (41, "C4", 92, 6), (49, "F4", 104, 4), (53, "C#4", 104, 3), (56, "A#3", 98, 7))
    for turn in range(7):
        for i, v in ((0, 90 + 5 * turn), (3, 56 + 4 * turn), (5, 74 + 4 * turn), (8, 40 + 5 * turn if turn > 2 else 0)):
            if v and 10 * turn + i < 64:
                d["D1"].hit(10 * turn + i, v, decay=66 if i == 0 else 44, cond="NOT FILL")
    pipes(d, (6, PIPE[F], 92, 24), (22, PIPE[BFLAT] - 14, 84, 66), (31, PIPE[F] + 24, 60, 40), (38, PIPE[BFLAT], 96, 30), (47, PIPE[F] + 24, 66, 72), (57, PIPE[F], 104, 36))
    chains(d, (12, 54, 34, 4, 14), (27, 60, 38, 1, 40), (43, 60, 34, 6, 10), (44, 66, 36, 4, 16), (59, 70, 40, 3, 16), (61, 78, 44, 6, 12))
    wave(d["D3"], 2, (24, 40, 26), (36, 46), (40, 60))
    wave(d["D3"], 12, (18, 30, 42, 54, 66, 78, 88, 96, 100), (40, 74), (66, 46))

    # 5 the deepest level, eight bars: the cable's note moves, and the engine and the pipes with it; F falls to E over C
    e = level(b, 8)
    cable(e, (0, "A#2", 4, (76, 46, 58, 26), 3, (76, 50, 64, 30)), (4, "F#2", 4, (82, 48, 56, 24), 3, (82, 52, 64, 28)),
          (8, "G#2", 4, (80, 48, 58, 24), 3, (80, 52, 66, 30)), (12, "C3", 4, (72, 46, 60, 28), 3, (68, 38, 40, 20)))
    chords(e, (0, "A#3", "m9", 118, 4, 80, 42), (4, "F#3", "M7", 118, 4, 82, 40), (8, "C#4", "M7", 116, 4, 80, 38))
    e["S2"].play(12, "C4", 116, 4, harmonics=CHORD["sus4"], cutoff=80, timbre=40)
    e["S2"].lock(13, cutoff=68, slide=3)
    e["S2"].lock(14, harmonics=CHORD["M"])                          # (without a SLIDE: that would pass through every chord between)
    choir(e, (0, "F3", 110, 8, 60), (8, "G#3", 108, 4, 34), (12, "G3", 104, 4, 50))
    horn(e, (0, "F4", 116, 4), (4, "C#4", 108, 4), (8, "A#3", 98, 2), (10, "G#3", 100, 6), (16, "C#4", 112, 4), (20, "A#3", 100, 4), (24, "F4", 116, 8),
         (32, "G#3", 104, 4), (36, "F4", 120, 4), (40, "D#4", 112, 4), (44, "C#4", 104, 4), (48, "C4", 104, 3), (51, "F4", 112, 5), (56, "E4", 104, 8))
    e.own.mixer[1].vol, e.own.mixer[2].vol = 78, 66
    root = (BFLAT, FLAT, AFLAT, C)
    near = {BFLAT: 78, FLAT: 100, AFLAT: 92, C: 68}                  # (its ring is loudest on C: VOL levels the four)
    for turn in range(7):
        for i, v in ((0, 120), (3, 74), (5, 98), (8, 62)):
            at = 10 * turn + i
            if at < 64:
                e["D1"].hit(at, v, decay=66 if i == 0 else 44, tune=root[at // 16], vol=near[root[at // 16]], cond="NOT FILL")
    pipes(e, *[(i, PIPE[root[i // 16]] + up, v, w) for i, up, v, w in ((2, 0, 108, 26), (11, 24, 70, 70), (18, 0, 104, 34), (29, 24, 68, 64), (34, 0, 108, 24),
                                                                      (45, 24, 74, 72), (50, 0, 104, 36))])
    chains(e, (6, 66, 40, 4, 14), (22, 70, 44, 1, 46), (23, 54, 44, 3, 16), (39, 62, 34, 6, 10), (54, 60, 30, 4, 20))
    wave(e["D3"], 0, (100, 84, 60, 36, 18), (76, 48), (46, 60))
    wave(e["D3"], 16, (24, 44, 62, 54, 34, 14), (44, 62), (36, 64))

    # 6 the engine runs down, ten bars: each stroke later than the last; the first call again, and once more from far off
    z = level(b, 10, S3="1/4", D1="1/4", D2="1/4", D4="1/4")
    cable(z, (0, "F2", 18, (76, 48, 44, 22), 16, (34, 24, 22, 20)))
    for i, v in ((0, 120), (3, 100), (7, 92), (12, 84), (18, 74), (25, 62)):
        z["D1"].hit(i, v, decay=70)
    chords(z, (1, "F3", "5", 104, 7, 80, 36), (11, "F3", "5", 70, 6, 64, 34))
    choir(z, (3, "C3", 96, 6, 34), (12, "C3", 70, 5, 34))
    horn(z, (3, "F3", 92, 2), (5, "C4", 84, 6))
    horn(z, (25, "F3", 74, 2), (27, "C4", 64, 8), vol=48, send=96)
    pipes(z, (9, PIPE[BFLAT], 90, 30), (16, PIPE[F] + 24, 64, 70), (34, PIPE[F], 100, 40))
    chains(z, (14, 50, 32, 6, 14), (22, 40, 30, 3, 20))
    wave(z["D3"], 6, (20, 44, 50, 30, 14), (56, 40), (60, 40))
    wave(z["D3"], 24, (18, 40, 56, 44, 26, 12, 6), (50, 34), (40, 62))

    for t in (d["D4"], e["D4"]):                                    # (FILL as in B: the engine stops, the chains run)
        for i in (1, 4, 9, 15, 18, 28, 31, 34, 41, 47, 51, 57):
            t.play(i, "C4", 60 + i // 2, 1, tune=52 - i // 3, ratchet=(3, 6, 4)[i % 3], decay=16, cond="FILL", pan=26 + i)

    rows = [Row(1), Row(2), Row(3), Row(4), Row(5), Row(6)]
    return Piece("AMBIENT", "SONG", "FIRST LIGHT", {1: m, 2: b, 3: q, 4: d, 5: e, 6: z}, B.master, song=Song(rows, at_end="STOP"), about=__doc__, tail=8)
