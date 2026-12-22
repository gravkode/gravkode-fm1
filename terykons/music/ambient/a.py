# SPDX-License-Identifier: MPL-2.0
"""AMBIENT A, FIRST LIGHT: the sun over the mine, E major at 72 BPM. Twenty-four bars under one arch: a string pad starts on A and
does not reach E before bar 17; over it an inner voice climbs an octave from B, and an electric piano's four notes sink against it.
Bars 13 to 17 are the turn: A major, A minor, home. A mono bass, sine bells, wind, a slow heart from
bar 9. FILL stops the heart and lets the bells fall."""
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
    if not t.step[at + 2 * n].on:
        t.lock(at + 2 * n, vol=0, slide=3, cond=cond)


def piece():
    p = Pattern(bpm=72, fx=Fx(hall=76, hall_time=92, tone=70, diffuse=86, mod=44, echo=28, echo_time="1/8.", feedback=46, quality="CLEAN TAPE"))
    own(p, {
        "S1": synth("STRING MCH", auto=1, chord="m7", timbre=34, morph=13, attack=62, decay=60, sustain=92, release=84, cutoff=56, res=8,
                    ftype="LADDER", drive=30, dtype=TAPE, drift=42, lfo="cutoff", lfo_rate=1, lfo_depth=8),
        "S2": synth("WAVESHAPE", auto=1, timbre=16, morph=45, harm=20, attack=28, decay=60, sustain=90, release=52, cutoff=76, res=6,
                    ftype="LADDER", drive=26, dtype=TUBE, drift=16, lfo="timbre", lfo_rate=1, lfo_depth=3),
        "S3": synth("E.PIANO 1", timbre=48, morph=66, attack=1, decay=80, sustain=90, release=54, cutoff=84, res=4, vel=34, drive=22, dtype=TAPE,
                    drift=24),
        "S4": synth("STRINGS 7", timbre=46, morph=62, attack=88, decay=60, sustain=100, release=90, cutoff=62, res=6, drift=36),
        "D1": drum("SYN KICK", "WARM", tone=18, decay=72, punch=6, sweep=8, drive=0, click=0),
        "D2": drum("SNARE", "WARM", tone=34, decay=82, snappy=0, body=100, sdrive=0, click=0),
        "D3": drum("HI-HAT", "WARM", tone=72, decay=92, noise=100, clean=100, click=0),
        "D4": drum("SNARE", "WARM", tone=22, decay=88, snappy=0, body=100, sdrive=0, click=0),
    }, {"S1": (72, 58, 46, 60), "S2": (96, 0, 50), "S3": (51, 72, 55, 40), "S4": (58, 72, 56, 70),
        "D1": (94, 8, 50), "D2": (36, 84, 26), "D3": (0, 70, 50), "D4": (40, 80, 74)})

    p.own.mixer[0].filter = p.own.mixer[3].filter = 68              # (the pads leave the lows to the bass: those stay in the middle)
    p.own.mixer[4].filter, p.own.mixer[4].resonance = 61, 60        # (the heart's body: a ring over its note, or it is only felt)

    # the harmony, two bars a chord: the strings' chord, the bass under it, the strings' velocity and cutoff, the bass' velocity
    arch = (("C#3", "m7", "A1", 62, 49, 60), ("B2", "M", "G#1", 64, 51, 62), ("A2", "M7", "F#1", 68, 53, 66), ("C#3", "m", "C#2", 72, 56, 70),
            ("E3", "69", "A1", 82, 60, 80), ("F#3", "m7", "B1", 90, 63, 86), ("A3", "M", "A1", 104, 69, 98), ("A3", "m", "A1", 78, 55, 74),
            ("E3", "M", "E1", 127, 84, 127), ("E3", "69", "E1", 116, 77, 118), ("C#3", "m7", "C#2", 92, 65, 92), ("A2", "M7", "F#1", 76, 56, 76))
    s, b = p["S1"], p["S2"]
    s.speed = b.speed = "1/2"                                       # (a half note a step: 24 bars)
    s.length = b.length = 48
    for i, (n, ch, low, v, cut, bv) in enumerate(arch):
        s.play(4 * i, n, v, 4, harmonics=CHORD[ch], cutoff=cut + 6)
        b.play(4 * i, low, bv, 4)
    b.step[28].len = 3                                              # (the shadow: the bass leaves a breath before E)
    b.step[44].len = s.step[44].len = 2
    s.play(46, "F#2", 72, 2, harmonics=CHORD["m7"], cutoff=58)
    b.play(46, "B1", 84, 2)

    # the inner voice: a bar late, on what two chords share; an octave up by bar 16, down again after it
    q = p["S4"]
    q.speed, q.length = "1/2", 48
    for i, (n, v) in enumerate((("B3", 62), ("C#4", 66), ("E4", 72), ("F#4", 80), ("F#4", 90), ("A4", 104), ("A4", 78), ("B3", 94), ("G#4", 112),
                                ("G#4", 92), ("E4", 78), ("C#4", 66))):
        q.play(4 * i + 2, n, v, 4)
    q.lock(26, harmonics=PATCH["CARLOS 2"][1], cutoff=54)           # (the shadow: A held on, darker; then light, a patch an octave over its note)
    q.lock(30, harmonics=PATCH["SOUNDTRACK"][1], cutoff=76)

    # the theme: E G# F# B, three times lower, then up; an eighth a step, three rounds of eight bars
    e = p["S3"]
    e.speed, e.length = "1/8", 64
    lines = {"1:3": ((2, "E5", 62, 2), (4, "G#5", 76, 5), (10, "F#5", 58, 2), (12, "B4", 66, 4),
                     (18, "D#5", 58, 2), (20, "F#5", 72, 5), (26, "E5", 56, 2), (28, "B4", 64, 4),
                     (34, "C#5", 58, 2), (36, "E5", 74, 6), (44, "G#4", 64, 4), (50, "D#5", 60, 2), (52, "E5", 76, 8)),
             "2:3": ((3, "E5", 70, 2), (5, "G#5", 82, 4), (9, "B5", 92, 7), (19, "A5", 78, 2), (21, "F#5", 88, 5), (27, "E5", 74, 4),
                     (35, "E5", 80, 2), (37, "G#5", 92, 4), (41, "C#6", 106, 7), (49, "C6", 90, 6), (55, "A5", 72, 3), (58, "B5", 76, 6)),
             "3:3": ((0, "G#5", 122, 10), (14, "E5", 92, 1), (15, "G#5", 108, 6), (22, "F#5", 90, 2), (24, "B4", 96, 6),
                     (33, "D#5", 82, 2), (38, "E5", 86, 2), (40, "G#4", 88, 7), (51, "F#4", 78, 2), (53, "C#5", 82, 5))}
    for c, notes_ in lines.items():
        for i, n, v, ln in notes_:
            assert not e.step[i].on, i
            e.play(i, n, v, ln, cond=c, micro=(6, -4, 11, 3, 14, -7, 9)[i % 7] if i else 0)

    # sine bells: D4 answers the theme and blooms at bar 17; D2 drips on its own eleven eighths, on notes every chord has
    d = p["D4"]
    d.speed, d.length = "1/8", 64
    for c, notes_ in {"1:3": ((30, "F#5", 60), (31, "B5", 74), (59, "F#5", 58), (61, "B5", 70)),
                      "2:3": ((13, "F#5", 66), (14, "B5", 80), (29, "F#5", 70), (32, "B5", 78), (44, "F#5", 72), (46, "E5", 82), (62, "E5", 70),
                              (63, "F#5", 84)),
                      "3:3": ((0, "B5", 112), (2, "E5", 84), (3, "F#5", 90), (4, "B5", 100), (7, "G#5", 92), (8, "E5", 78), (10, "B5", 98), (12, "F#5", 82),
                              (17, "B5", 92), (19, "F#5", 80), (20, "G#5", 84), (26, "B5", 86), (28, "F#5", 72), (35, "B5", 78), (43, "F#5", 70),
                              (56, "B5", 64))}.items():
        for i, n, v in notes_:
            assert not d.step[i].on, i
            bell(d, i, n, v, cond=c, pan=(76, 66, 84, 60)[i % 4])
    g = p["D2"]
    g.speed, g.length = "1/8", 11
    for i, n, v, c in ((1, "B4", 72, "60%"), (4, "F#5", 60, "40%"), (6, "F#3", 74, "30%"), (8, "F#4", 66, "50%")):
        bell(g, i, n, v, cond=c, micro=(12, -9, 20, 6)[i % 4])
    for i in (0, 2, 3, 5, 7, 9, 10):
        bell(g, i, ("B4", "F#5", "F#4", "F#3")[i % 4], 70 + 4 * i, cond="FILL", ratchet=2 + i % 2)

    # the heart: from bar 9, the bass' root as a soft sine; the wind: a hat's hiss that swells into E
    k = p["D1"]
    k.speed, k.length = "1/2", 48
    for i in range(16, 48):
        low = "A1 A1 B1 B1 A1 A1 A1 A1 E1 E1 E1 E1 C#2 C#2 F#1 B1".split()[(i - 16) // 2]
        if i in (31, 45, 47):
            continue
        bell(k, i, low, (58 + 3 * (i - 16) if i < 31 else 118 - 5 * (i - 32)) if i % 2 == 0 else (40 + i if i < 40 else 60), cond="NOT FILL")
    h = p["D3"]
    h.speed, h.length = "1/4", 48
    wave(h, 1, (44, 30, 12), (62, 52), (40, 60), "1:2")
    wave(h, 15, (24, 46, 30), (54, 70), (66, 40), "1:2")
    wave(h, 35, (28, 52, 34), (58, 74), (34, 62), "1:2")
    wave(h, 6, (16, 28, 42, 60, 82, 96, 66, 36), (52, 86), (40, 56), "2:2")
    wave(h, 34, (26, 44, 22), (66, 54), (64, 44), "2:2")
    return Piece("AMBIENT", "A", "FIRST LIGHT", {1: p}, Master(drive=14, warmth=20, blend=60, low=2, mid=-3, high=2, freq=20, gain=5),
                 bars=24, about=__doc__, tail=5)
