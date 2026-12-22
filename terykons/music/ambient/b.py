# SPDX-License-Identifier: MPL-2.0
"""AMBIENT B, FIRST LIGHT: the shaft at night, an F drone at 66 BPM. One bowed cable note holds for twenty-four bars and only changes
its colour; dark chords (F minor, D flat, G flat, B flat minor) and a low choir pass over it, never the bass. A horn calls F every
four bars and gets another answer each time. The winding engine turns in five against four, tuned pipes and chains ring in the
distance; FILL stops the engine and lets the chains run."""
from studio import *


def wave(t, at, levels, tone=(60, 60), pan=(50, 50), cond=None):
    """wind on a hat's noise: a roll of eight every two steps, its VOL (the track's own is 0) and TONE gliding from one level to the next"""
    n = len(levels)
    for i, v in enumerate(levels):
        x = i / max(n - 1, 1)
        t.play(at + 2 * i, "C4", 90, 2, vol=v, tone=round(tone[0] + (tone[1] - tone[0]) * x), pan=round(pan[0] + (pan[1] - pan[0]) * x),
               slide=2, ratchet=8, cond=cond)
    if not t.step[at + 2 * n].on:
        t.lock(at + 2 * n, vol=0, slide=3, cond=cond)


def piece():
    p = Pattern(bpm=66, fx=Fx(hall=80, hall_time=95, tone=44, diffuse=80, mod=56, echo=30, echo_time="1/4", feedback=50, quality="DIRTY TAPE"))
    own(p, {
        "S1": synth("STRING", auto=1, timbre=30, morph=90, harm=20, extra={0: 40}, attack=70, decay=60, sustain=100, release=90, cutoff=38, res=10,
                    ftype="LADDER", drive=34, dtype=TUBE, drift=30, sub=62, subwave=SINE, suboct=0),
        "S2": synth("CHORDS", auto=1, chord="m9", timbre=40, morph=34, attack=96, decay=60, sustain=100, release=92, cutoff=62, res=14,
                    ftype="DIRTY", drive=36, dtype=TAPE, drift=50, lfo="cutoff", lfo_rate=1, lfo_depth=10),
        "S3": synth("CS 80", timbre=34, morph=60, attack=34, decay=70, sustain=84, release=66, cutoff=58, res=12, ftype="LADDER", vel=30,
                    drive=30, dtype=TAPE, drift=30),
        "S4": synth("SPEECH", auto=1, timbre=30, morph=34, harm=5, attack=100, decay=60, sustain=100, release=94, cutoff=58, res=0, drift=60,
                    lfo="pitch", lfo_rate=22, lfo_depth=3),
        "D1": drum("KICK", "INDUSTRIAL", tune=36, tone=42, decay=64, punch=40, sweep=30, drive=76, click=12, color=20),
        "D2": drum("SYN SNARE", "INDUSTRIAL", tone=92, tune=44, decay=92, snappy=0, body=100, sdrive=10, click=0),
        "D3": drum("HI-HAT", "WARM", tone=50, decay=92, noise=100, clean=100, click=0),
        "D4": drum("HI-HAT", "INDUSTRIAL", tone=52, tune=36, decay=22, noise=10, clean=100, click=0),
    }, {"S1": (62, 0, 50), "S2": (88, 64, 44, 76), "S3": (74, 68, 52, 36), "S4": (74, 84, 42, 80),
        "D1": (100, 0, 50), "D2": (94, 84, 30), "D3": (0, 66, 50), "D4": (100, 80, 72)})

    for t, hp in ((1, 68), (2, 62), (3, 70), (5, 60)):              # (only the cable and the engine have the lows, and those in the middle)
        p.own.mixer[t].filter = hp
    p.own.mixer[4].filter, p.own.mixer[4].resonance = 62, 60        # (the engine's body: a ring over its note, or it is a bare 44 Hz)

    # the cable: one note for all the pattern; what changes is its brightness, its material, how near it is
    c = p["S1"]
    c.speed, c.length = "1/2", 48
    c.play(0, "F2", 100, 48)
    for at, over, cut, bright, stuff, vol in ((2, 14, 42, 40, 20, 70), (18, 10, 50, 52, 24, 74), (28, 5, 60, 66, 33, 80), (34, 3, 52, 50, 20, 74),
                                              (38, 9, 34, 26, 20, 60)):
        c.lock(at, cutoff=cut, timbre=bright, harmonics=stuff, vol=vol, slide=over)

    # the chords, two bars after each call; and the choir's slow line under them
    s, v = p["S2"], p["S4"]
    s.speed = v.speed = "1/2"
    s.length = v.length = 48
    for at, n, ch, vel, cut, inv, n2, vow, v2 in ((4, "F3", "m9", 84, 50, 40, "C3", 34, 96), (12, "C#3", "M7", 92, 54, 46, "G#2", 16, 82),
                                                  (20, "F#3", "M7", 104, 58, 38, "C#3", 34, 112), (28, "A#3", "m9", 116, 66, 44, "F3", 60, 88),
                                                  (36, "F3", "5", 88, 48, 36, "C3", 34, 96)):
        s.play(at, n, vel, 7, harmonics=CHORD[ch], cutoff=cut + 16, timbre=inv)
        s.lock(at + 3, timbre=inv + 14, slide=4)
        v.play(at + 1, n2, v2, 6, morph=vow)
        v.lock(at + 4, morph=vow + 8, slide=3)

    # the call: F, and an answer
    h = p["S3"]
    h.speed, h.length = "1/8", 64
    calls = ((0, "1:3", (("F3", 0, 88, 4), ("C4", 4, 76, 8))), (32, "1:3", (("F3", 0, 90, 4), ("C4", 4, 84, 3), ("D#4", 7, 74, 7))),
             (1, "2:3", (("F3", 0, 96, 4), ("C4", 4, 88, 3), ("G#3", 7, 80, 7))), (33, "2:3", (("F4", 0, 92, 4), ("C#4", 4, 100, 4), ("A#3", 8, 86, 6))),
             (2, "3:3", (("F3", 0, 114, 4), ("D#4", 4, 118, 3), ("C#4", 7, 104, 2), ("C4", 9, 96, 7))),
             (34, "3:3", (("F3", 0, 92, 4), ("C4", 4, 80, 5), ("G3", 9, 66, 10))))
    for at, cond, line in calls:
        for n, i, vel, ln in line:
            i += at + 1
            assert not h.step[i].on, i
            h.play(i, n, vel, ln, cond=cond)

    # the winding engine: five quarters a turn, from the second round; before it only every other stroke
    k = p["D1"]
    k.speed, k.length = "1/8", 64
    for turn in range(7):
        for i, vel in ((0, 116), (3, 70), (5, 88)):
            i += 10 * turn
            if i < 64:
                k.hit(i, vel - (10 if turn % 2 else 0), cond="NOT FILL" if turn % 2 == 0 and vel > 100 else "NOT 1ST", decay=66 if vel > 100 else 44)
    k.play(62, "C2", 90, 1, ratchet=3, cond="FILL")

    # rails and pipes, tuned to F, B flat and E flat with their fifths; the signal bell (three strokes and two) before the engine starts
    r = p["D2"]
    r.speed, r.length = "1/8", 64
    for i, tune, vel, cond, pan in ((6, 35, 104, None, 24), (15, 59, 72, "45%", 70), (21, 31, 96, None, 36), (30, 69, 66, "35%", 66), (41, 45, 100, None, 26),
                                    (47, 59, 70, "55%", 74), (54, 21, 112, "NOT 1ST", 40), (61, 45, 72, "50%", 60)):
        r.hit(i, vel, tune=tune, cond=cond, pan=pan)
    for i, vel in ((56, 74), (57, 66), (58, 80), (60, 62), (62, 72)):
        r.hit(i, vel, sound=("SNARE", "INDUSTRIAL"), tone=100, snappy=0, body=100, tune=74, decay=64, cond="1:3", pan=62, send=96)

    # chains and steam (FILL: the engine stops, the chains run), and the wind down the shaft
    d = p["D4"]
    d.speed, d.length = "1/8", 44
    for i, vel, tune, n, dec, cond in ((9, 60, 36, 4, 14, "60%"), (10, 44, 34, 6, 10, "60%"), (24, 70, 44, 1, 46, None), (25, 50, 44, 3, 16, "50%"),
                                       (37, 54, 30, 6, 10, "50%"), (38, 66, 28, 4, 20, "50%")):
        d.play(i, "C4", vel, 1, tune=tune, ratchet=n, decay=dec, cond=cond, pan=(80, 66, 34)[i % 3])
    for i in (1, 4, 6, 12, 15, 18, 28, 31, 34, 41, 43):
        d.play(i, "C4", 60 + i, 1, tune=52 - i // 2, ratchet=(3, 6, 4)[i % 3], decay=16, cond="FILL", pan=30 + i)
    w = p["D3"]
    w.speed, w.length = "1/4", 48
    wave(w, 1, (60, 44, 20), (40, 34), (40, 60), "1:2")
    wave(w, 13, (26, 50, 62, 34), (36, 56), (70, 34), "1:2")
    wave(w, 33, (30, 56, 70, 50, 26), (40, 60), (30, 66), "1:2")
    wave(w, 0, (30, 50, 70, 86, 92, 64, 30), (38, 72), (60, 42), "2:2")
    wave(w, 28, (30, 52, 60, 40, 20), (54, 32), (40, 62), "2:2")
    for t, depth in (("S1", 26), ("S2", 46), ("S4", 40)):
        p[t].sidechain = {"source": "D1", "depth": depth, "threshold": 34, "attack": 12, "release": 70, "ratio": 4}
    return Piece("AMBIENT", "B", "FIRST LIGHT", {1: p}, Master(drive=14, warmth=20, blend=60, low=2, mid=-3, high=2, freq=20, gain=2),
                 bars=24, about=__doc__, tail=6)
