# SPDX-License-Identifier: MPL-2.0
"""AMBIENT C, FIRST LIGHT: bells that write themselves, D flat at 90 BPM. Bell lines of 13, 17 and 21 steps and a rain of
27 loop against each other on five notes that belong to every chord; chances decide which of them speak, and a high one grows round by round. An
airy pad turns three notes over seven bass notes in thirty-two bars, so the same bells mean something else each time. A glass voice sings one long line.
FILL silences the low bells and lets the high ones run."""
from studio import *

BELL = {"D1": 36, "D2": 55, "D3": 60, "D4": 60}                     # (a drum's own note: a snare without its noise is a sine bell)


def bell(t, step, n, vel=90, **locks):
    """a drum track's step at a note's pitch: TUNE is half a semitone a step"""
    return t.hit(step, vel, tune=50 + 2 * (note(n) - BELL[t.name]), **locks)


def piece():
    p = Pattern(bpm=90, fx=Fx(hall=74, hall_time=88, tone=78, diffuse=76, mod=60, echo=42, echo_time="1/8.", feedback=56, quality="VINTAGE"))
    ring = dict(snappy=0, body=100, sdrive=0, click=0)
    own(p, {
        "S1": synth("ETHERIAL5A", timbre=46, morph=66, attack=74, decay=60, sustain=100, release=92, cutoff=82, res=6, drift=36),
        "S2": synth("VA VCF", auto=1, timbre=50, morph=34, harm=10, attack=56, decay=60, sustain=92, release=74, cutoff=84, res=10, ftype="LADDER",
                    drive=60, dtype=TUBE, drift=20, sub=48, subwave=SINE, suboct=0, lfo="cutoff", lfo_rate=1, lfo_depth=8),
        "S3": synth("VIBE 1", timbre=52, morph=72, attack=0, decay=100, sustain=100, release=80, vel=30, cutoff=94, drift=14),
        "S4": synth("WINEGLASS", timbre=38, morph=84, attack=24, decay=100, sustain=100, release=90, vel=36, cutoff=86, res=6, drift=24),
        "D1": drum("SNARE", "WARM", tone=10, decay=86, **ring),
        "D2": drum("SNARE", "WARM", tone=36, decay=82, **ring),
        "D3": drum("SNARE", "WARM", tone=52, decay=74, **ring),
        "D4": drum("RING HAT", "WARM", tone=86, decay=14, noise=80, click=0),
    }, {"S1": (52, 60, 50, 70), "S2": (100, 0, 50), "S3": (48, 64, 38, 50), "S4": (42, 78, 62, 76),
        "D1": (100, 34, 50), "D2": (42, 74, 26), "D3": (56, 78, 60), "D4": (88, 60, 62)})

    p.own.mixer[0].filter = 66                                      # (the pad leaves the lows to the bass)

    # the harmony, four bars each: IV, I, II, VI, IV, flat VII, V, I (the first without its bass); the pad's D flat, A flat, G flat go round under other names
    a, b = p["S1"], p["S2"]
    a.speed = b.speed = "1/2"
    a.length = b.length = 64
    for i, (low, air, v, cut) in enumerate((("F#2", "C#4", 72, 70), ("F2", "G#3", 76, 72), ("D#2", "F#3", 82, 74), ("A#2", "C#4", 88, 78),
                                            ("F#2", "G#3", 96, 82), ("B2", "F#3", 112, 88), ("G#2", "C#4", 100, 82), ("C#2", "G#3", 104, 76))):
        if i:
            b.play(8 * i, low, 78 + 5 * min(i, 5), 8, cutoff=80 + 2 * min(i, 5))
        a.play(8 * i, air, v, 8, cutoff=cut, morph=60)
        a.lock(8 * i + 1, cutoff=min(100, cut + 18), morph=80, slide=4)         # (each opens for two bars and closes again)
        a.lock(8 * i + 5, cutoff=cut, morph=60, slide=3)

    # the figure one remembers: thirteen eighths, F E flat D flat, A flat
    f = p["S3"]
    f.speed, f.length = "1/8", 13
    for i, n, v, ln, c, m in ((0, "F5", 96, 3, None, 0), (3, "D#5", 78, 1, "85%", 8), (4, "C#5", 88, 4, None, 5), (6, "F6", 50, 2, "15%", 12), (8, "G#4", 80, 2, "75%", -6),
                              (10, "A#4", 66, 1, "40%", 10), (11, "C#5", 72, 2, "35%", 4)):
        f.play(i, n, v, ln, cond=c, micro=m)

    # low bells in 21, middle ones in 17, high ones in four rounds of eight bars, each fuller than the last
    g, h, k = p["D1"], p["D2"], p["D3"]
    g.speed, g.length = "1/8", 21
    for i, n, v, c in ((2, "C#3", 100, "NOT FILL"), (9, "G#2", 88, "70%"), (12, "G#3", 72, "45%"), (17, "D#3", 80, "50%")):
        bell(g, i, n, v, cond=c)
    h.speed, h.length = "1/8", 17
    for i, n, v, c, w in ((1, "G#4", 92, "NOT FILL", 24), (5, "F4", 74, "55%", 34), (6, "A#4", 82, "70%", 18), (10, "C#4", 76, "40%", 40),
                          (13, "D#4", 84, "65%", 22), (15, "G#4", 60, "30%", 12)):
        bell(h, i, n, v, cond=c, pan=w)
    k.speed, k.length = "1/8", 64
    rounds = {"1:4": ((13, "A#5", 62), (14, "G#5", 54), (44, "C#6", 60), (45, "A#5", 66), (46, "F5", 52)),
              "2:4": ((5, "G#5", 66), (6, "A#5", 72), (7, "C#6", 78), (19, "A#5", 70), (20, "G#5", 60), (39, "D#5", 62), (41, "G#5", 76), (53, "C#6", 80),
                      (54, "A#5", 70), (55, "G#5", 60)),
              "3:4": ((0, "C#6", 84), (10, "D#5", 66), (11, "F5", 74), (12, "A#5", 84), (24, "D#5", 70), (25, "F5", 78), (26, "G#5", 86), (27, "A#5", 94),
                      (28, "C#6", 104), (32, "C#6", 108), (34, "A#5", 88), (36, "G#5", 80), (37, "F5", 70), (47, "C#6", 90), (48, "A#5", 80), (49, "F5", 70),
                      (58, "G#5", 72), (59, "C#6", 84)),
              "4:4": ((1, "C#6", 94), (2, "A#5", 84), (3, "G#5", 76), (4, "F5", 68), (16, "G#5", 78), (17, "A#5", 86), (18, "C#6", 94), (29, "F5", 76),
                      (30, "G#5", 86), (31, "A#5", 96), (33, "C#6", 112), (35, "G#5", 90), (38, "F5", 80), (42, "A#5", 82), (43, "G#5", 72), (51, "C#6", 74),
                      (52, "G#5", 64), (61, "F5", 56))}
    for c, notes_ in rounds.items():
        for i, n, v in notes_:
            assert not k.step[i].on, i
            bell(k, i, n, v, cond=c, pan=50 + (note(n) - 73) * 3, micro=(0, 9, -6, 13, 4)[i % 5] if i else 0)
    for i, n in ((8, "C#6"), (9, "A#5"), (15, "G#5"), (21, "F5"), (22, "G#5"), (23, "A#5"), (40, "C#6"), (50, "A#5"), (56, "G#5"), (57, "F5"), (62, "D#5"), (63, "F5")):
        bell(k, i, n, 90, cond="FILL", ratchet=2, pan=50 + (note(n) - 73) * 3)

    # pebbles: twenty-seven sixteenths of hiss
    t = p["D4"]
    t.speed, t.length = "1/16", 27
    for i, v, c, w, n in ((0, 60, "60%", 30, 1), (3, 40, "35%", 70, 1), (7, 52, "50%", 56, 1), (8, 36, "25%", 44, 3), (14, 58, "55%", 74, 1), (18, 34, "30%", 24, 1),
                          (21, 46, "40%", 36, 1), (22, 30, "15%", 64, 4), (25, 44, "35%", 80, 1)):
        t.hit(i, 2 * v, cond=c, pan=w, ratchet=n, tone=90 - i, micro=(5, -12, 18)[i % 3])

    # the glass voice: one line for the whole round, highest over the borrowed chord
    s = p["S4"]
    s.speed, s.length = "1/2", 64
    for i, n, v, ln in ((9, "G#4", 70, 4), (13, "A#4", 72, 3), (18, "C#5", 82, 5), (24, "F5", 88, 4), (28, "D#5", 82, 3), (33, "D#5", 90, 3), (36, "F5", 98, 3),
                        (40, "A#5", 116, 6), (46, "G#5", 100, 3), (50, "D#5", 90, 5), (56, "F5", 104, 7)):
        s.play(i, n, v, ln)
    return Piece("AMBIENT", "C", "FIRST LIGHT", {1: p}, Master(drive=14, warmth=20, blend=60, low=2, mid=-3, high=2, freq=20, gain=10),
                 bars=32, about=__doc__, tail=6)
