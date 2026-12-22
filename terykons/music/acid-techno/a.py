# SPDX-License-Identifier: MPL-2.0
"""ACID TECHNO A, BLACK GOLD: hypnotic acid techno in G sharp minor with a flat second. One 303 line with real slides over a
rolling kick and sub, its cutoff opening over three bars and closing in the fourth; a minor stab goes round in three bars
against the line's four; tuned toms roll between the kicks; a dark drone turns over sixteen bars."""
import sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).parent))
from studio import *            # noqa: E402,F403
from acid303 import acid        # noqa: E402

LINE = ("0! . 0, 12! >0 . 3 . | 0! . 0, 10 >12 . 0, 1! |"
        "0! . 0, 12! >0 . 7 . | 0! 0, . 12! >19 >12 . 0, |"
        "0! . 0, 12! >0 . 3 . | 0! . 0, 10 >12 . 0, 1! |"
        "0! . 0, 3! >10 . 12 . | 1! . 0 1! - >0 . 10,")


def sounds():
    return {
        "S1": synth("ANALOG", timbre=14, morph=62, harm=50, extra={0: 100, 3: 100}, attack=0, decay=38, sustain=30, exp=1, release=4, cutoff=26,
                    res=36, ftype="ACID", env=84, key=20, vel=26, drive=72, dtype=TUBE, drift=8, lfo="cutoff", lfo_rate=0, lfo_depth=10),
        "S2": synth("ANALOG", timbre=0, morph=60, harm=50, extra={3: 100, 4: 0}, attack=0, decay=20, sustain=70, release=3, cutoff=48, res=8,
                    ftype="LADDER", env=56, vel=16, drive=70, dtype=TUBE, sub=76),
        "S3": synth("CHORDS", auto=1, chord="m7", timbre=40, morph=34, attack=0, decay=24, sustain=20, release=12, cutoff=56, res=34,
                    ftype="LADDER", env=66, vel=30, drive=52, dtype=TAPE, drift=30, lfo="cutoff", lfo_rate=1, lfo_depth=12),
        "S4": synth("STRING MCH", "WARM", auto=1, chord="5", timbre=60, morph=30, attack=60, decay=80, sustain=100, release=50, cutoff=52, res=20,
                    lfo="cutoff", lfo_rate=2, lfo_depth=16, drift=50, drive=50, dtype=TAPE),
        "D1": drum("SYN KICK", "CLUB", tune=42, tone=80, decay=62, punch=72, sweep=50, drive=0, click=64, color=56, level=100),
        "D2": drum("SYN SNARE", "CLUB", tune=52, decay=36, tone=56, snappy=82, sdrive=40, click=36, color=56, body=40),
        "D3": drum("HI-HAT", "CLUB", tone=91, decay=16, clean=70, noise=74, sdrive=10, click=16, color=86),
        "D4": drum("HI-HAT", "CLUB OPEN", tone=88, decay=48, clean=70, noise=76, sdrive=16)}


def drums(p):
    """the kit: the kick (it lets go of the last two beats every eighth bar), the clap with tuned toms between its beats, the hats, a
    ride every other pass; FILL in any bar: no fourth kick, a roll over it"""
    k = p["D1"]
    k.hits("X...X...X...X..." * 4, loud=122)
    for i in (12, 28, 44):
        k.step[i].cond = "NOT FILL"
    k.step[56].cond = k.step[60].cond = "1:2"
    q = p["D2"]
    q.hits("....X.......X..." * 4, loud=112)
    for i, t, v in ((7, 56, 92), (9, 66, 70), (15, 66, 80), (23, 56, 92), (25, 66, 70), (30, 73, 84), (39, 56, 92), (41, 66, 70), (47, 66, 80),
                    (55, 56, 96), (57, 66, 84), (58, 73, 76)):
        q.hit(i, v, sound=("SYN KICK", "WARM"), tune=t, decay=30, tone=46, send=18, pan=40 if t > 60 else 58, micro=4)
    for i, v, r in ((59, 72, 1), (61, 84, 2), (62, 96, 2), (63, 110, 4)):
        q.hit(i, v, cond="2:2", ratchet=r)
    for bar in (0, 16, 32):
        for i, v, r in ((11, 84, 2), (13, 98, 2), (15 if bar == 16 else 14, 112, 4)):
            q.hit(bar + i, v, cond="FILL", ratchet=r)
    h = p["D3"]
    h.hits("x.Xox.Xox.Xox.Xo" "x.Xox.Xoo.XoxoXo", loud=98, soft=60, ghost=40)
    for s in h.on():
        h.lock(s.index, decay=(16, 14, 28, 12)[s.index % 4])
        if s.index % 4 == 3:
            s.micro = -4
    o = p["D4"]
    o.hits("..X...X...X...X." * 4, loud=100)
    for i in range(0, 64, 4):
        o.hit(i, 84 if i % 8 else 70, sound=("RING HAT", "CLUB OPEN"), cond="2:2", decay=40, vol=38)


def piece():
    p = Pattern(bpm=134, swing=53, fx=Fx(hall=30, hall_time=52, tone=46, diffuse=78, mod=40, echo=34, echo_time="1/8.", feedback=48))
    own(p, sounds(), {"S1": (94, 14, 50), "S2": (90, 0, 50), "S3": (80, 44, 36, 70), "S4": (48, 44, 50, 100),
                      "D1": (100, 0, 50), "D2": (58, 26, 52), "D3": (54, 6, 40), "D4": (48, 12, 62)})
    p.own.mixer[0].filter = 56
    p.own.mixer[4].filter = 51                                      # (SYN KICK leaves an offset: 22 Hz, high-pass)
    p.own.mixer[3].filter = 58

    a = p["S1"]
    on = acid(a, LINE, "G#2", accent=dict(env_amt=90, flt_type="DIRTY"), slid=dict(timbre=0), vel=108, soft=88)
    for i in on:                                                    # (three bars opening: cutoff, resonance, the envelope's length)
        up = min(i, 47) / 47 if i < 48 else 1 - (i - 48) / 18
        hard = a.step[i].vel > 120
        a.lock(i, cutoff=round(18 + 20 * up), resonance=round((44 if hard else 24) + 22 * up),
               decay=(78 if a.step[i].len > 1 else 26 if hard else 30) + round(14 * up))
    for i, n, v, c in ((13, 12, 90, "2:2"), (30, 7, 92, "4:4"), (37, 10, 96, "3:4"), (41, 12, 100, "4:4"), (45, 12, 92, "2:2"), (62, 12, 104, "4:4")):
        a.play(i, note("G#2") + n, v, 1, cutoff=36, env_amt=88, cond=c)   # (more of it every pass, for sixteen bars)
    for i, n in ((5, 12), (21, 19), (53, 24)):
        a.play(i, note("G#2") + n, 118, 1, cutoff=44, cond="FILL", ratchet=3)
    a.sidechain = {"source": "D1", "depth": 24, "threshold": 36, "attack": 1, "release": 4, "ratio": 4}

    b = p["S2"]
    b.line(".000.000.000.000" ".000.000.000.00A", root="G#2", vel=100)
    for s in b.on():
        s.vel = (0, 84, 98, 112)[s.index % 4]
    b.step[31].notes = "F#2"
    b.sidechain = {"source": "D1", "depth": 88, "threshold": 32, "attack": 1, "release": 3, "ratio": 8}

    c = p["S3"]                                                     # (three bars against four)
    for i, r, ch, v in ((3, "G#3", "m7", 116), (6, "G#3", "m7", 90), (19, "G#3", "m7", 110), (22, "A3", "M7", 100), (35, "G#3", "m7", 116),
                        (41, "G#3", "m7", 84), (46, "F#3", "m7", 96)):
        c.play(i, r, v, 1, harmonics=CHORD[ch])
    c.length = 48
    c.sidechain = {"source": "D1", "depth": 40, "threshold": 36, "attack": 2, "release": 8, "ratio": 4}

    d = p["S4"]                                                     # (a quarter a step: sixteen bars)
    d.speed, d.length = "1/4", 64
    for i, n, ln in ((0, "G#2", 16), (16, "G#2", 16), (32, "E3", 8), (40, "G#2", 12), (52, "C#3", 8)):
        d.play(i, n, 96, ln)
    d.play(60, "F#4", 104, 4, sound=("NOISE", "CLUB"), attack=80, sustain=100, timbre=20, cutoff=24, flt_type="LP", resonance=40, vol=60)
    d.lock(61, timbre=86, cutoff=88, slide=3)
    d.sidechain = {"source": "D1", "depth": 80, "threshold": 32, "attack": 2, "release": 14, "ratio": 6}

    drums(p)
    return Piece("ACID TECHNO", "A", "BLACK GOLD", {1: p}, Master(drive=26, warmth=20, blend=90, glue=0, low=1, mid=2.5, freq=66, gain=8),
                 bars=24, about=__doc__)
