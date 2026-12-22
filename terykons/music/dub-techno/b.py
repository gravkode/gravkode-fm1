# SPDX-License-Identifier: MPL-2.0
"""DUB TECHNO B, SMOULDER: colder and broken, G sharp minor, 125 BPM. The kick limps and leaves the third beat to the bass; thin
chords, most without a third, come out of the shadow on odd sixteenths and go round a dotted quarter apart through a twelve-bit echo.
The chord line is two and a half bars long, a metal tick seven sixteenths: they keep falling elsewhere on the four bars of the drums."""
from studio import *


def piece():
    p = Pattern(bpm=125, swing=57, fx=Fx(hall=38, hall_time=80, tone=24, diffuse=72, mod=50, echo=76, echo_time="1/4.", feedback=66, quality="VINTAGE"))
    own(p, {
        "S1": synth("STRING MCH", auto=1, chord="sus4", timbre=34, morph=66, attack=0, decay=40, exp=1, short=0, sustain=0, release=36, cutoff=44, res=52,
                    ftype="DIRTY", env=72, vel=28, drive=44, dtype=TUBE, drift=24, lfo="cutoff", lfo_rate=0, lfo_depth=36, unison=1),
        "S2": synth("S.BAS 27.7", timbre=40, morph=60, attack=2, decay=70, exp=1, short=0, sustain=60, release=16, cutoff=34, res=12,
                    ftype="LADDER", env=56, vel=24, drive=50, dtype=TUBE, sub=92, subwave=SINE, suboct=0),
        "S3": synth("JX-33-P", timbre=44, morph=56, attack=34, decay=90, short=0, sustain=80, release=70, cutoff=44, res=20,
                    ftype="LADDER", env=50, lfo="cutoff", lfo_rate=2, lfo_depth=18, drift=40),
        "S4": synth("PARTICLE", auto=1, timbre=44, morph=60, harm=100, attack=0, decay=90, short=0, sustain=100, release=30, cutoff=64, res=0,
                    ftype="HP", extra={0: 20, 1: 0}),
        "D1": drum("SYN KICK", "WARM", tune=42, tone=70, decay=68, punch=66, sweep=48, drive=0, click=46, color=40, accent=100),
        "D2": drum("SNARE", "CLUB", tune=30, decay=30, tone=56, snappy=100, sdrive=40, click=30, color=40, body=0),
        "D3": drum("RING HAT", "WARM", tone=78, decay=18, noise=70, sdrive=30, click=0, color=70),
        "D4": drum("HI-HAT", "WARM OPEN", tone=84, decay=46, clean=40, noise=92, sdrive=40),
    }, {"S1": (80, 94, 50, 80), "S2": (74, 0, 50), "S3": (48, 64, 50, 100), "S4": (44, 20, 50, 100),
        "D1": (100, 0, 50), "D2": (62, 60, 50), "D3": (78, 36, 36), "D4": (80, 30, 62)})
    p.own.mixer[0].filter = 64                                      # (the chords thin: what is under 200 Hz is the bass')
    p.own.mixer[2].filter = 62
    p.own.mixer[4].filter = 51                                      # (the kick's offset off)

    c = p["S1"]                                                     # (forty sixteenths: two and a half bars)
    for i, n, ch, v, cut, dec in ((3, "G#2", "sus4", 118, 44, 40), (13, "G#2", "sus4", 88, 40, 32), (19, "F#2", "sus4", 112, 48, 46), (26, "E2", "M9", 120, 54, 60),
                                  (35, "G#2", "5", 96, 46, 40)):
        c.play(i, n, v, 1, harmonics=CHORD[ch], cutoff=cut + 5, decay=dec, pan=(38, 60, 50, 42, 64)[i % 5])
    c.step[13].cond, c.step[35].cond = "2:3", "1:2"
    c.length = 40
    c.sidechain = {"source": "D1", "depth": 36, "threshold": 36, "attack": 2, "release": 10, "ratio": 4}

    b = p["S2"]                                                     # the third beat is its own
    for i, n, v, ln in ((3, "G#2", 104, 3), (8, "G#2", 118, 5), (14, "B2", 92, 2),
                        (19, "G#2", 104, 3), (24, "F#2", 116, 5), (30, "D#2", 96, 2),
                        (35, "E2", 106, 3), (40, "E2", 118, 5), (46, "F#2", 92, 2),
                        (51, "G#2", 104, 3), (56, "G#2", 116, 4), (61, "D#3", 88, 1), (62, "C#3", 92, 2)):
        b.play(i, n, v, ln)
    b.length = 64
    b.sidechain = {"source": "D1", "depth": 72, "threshold": 36, "attack": 1, "release": 8, "ratio": 5}

    s = p["S3"]                                                     # (a quarter a step, twelve bars: one far note at a time)
    s.speed, s.length = "1/4", 48
    for i, n, ln, cut in ((2, "D#4", 9, 40), (15, "C#4", 8, 46), (27, "B3", 8, 52), (38, "F#4", 7, 44)):
        s.play(i, n, 92, ln, cutoff=cut, slide=5)
    s.sidechain = {"source": "D1", "depth": 50, "threshold": 36, "attack": 3, "release": 16, "ratio": 4}

    n = p["S4"]                                                     # (the needle in the groove)
    n.speed, n.length = "1/2", 32
    n.play(0, "C8", 80, 32)

    p["D1"].hits("X.....X...X....." "X.....X..o......" "X.....X...X....." "X.....X..o...X..", loud=120, ghost=84)
    p["D1"].step[61].cond = "2:2"
    for k in (54,):                                                 # (SEL held: the kick lets go, the clap runs into the echo)
        p["D1"].step[k].cond = "NOT FILL"
    q = p["D2"]
    q.hits("....x..........." "....x.........o." "....x..........." "....x......o....", soft=100, ghost=60)
    q.step[59].cond = "2:2"
    for i in (12, 28, 44, 60):                                      # the rim where the clap is not
        q.hit(i, 92, sound=("SNARE", "WARM"), tune=76, decay=12, snappy=20, send=84, pan=58)
    for i, k in ((54, 2), (57, 1), (58, 3)):
        q.hit(i, 96, cond="FILL", ratchet=k)
    h = p["D3"]                                                     # (seven sixteenths)
    for i, v in ((0, 88), (2, 56), (3, 70), (5, 92)):
        h.hit(i, v, decay=(14, 0, 24, 18, 0, 30)[i], tone=(78, 0, 72, 84, 0, 80)[i])
    h.length = 7
    o = p["D4"]
    o.hits("..o...x...o...x." "..o...x...o..x..", soft=92, ghost=60)
    return Piece("DUB TECHNO", "B", "SMOULDER", {1: p}, Master(drive=22, warmth=30, blend=80, glue=20, attack=54, release=100, gain=10), bars=24, about=__doc__)
