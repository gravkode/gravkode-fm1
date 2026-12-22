# DUB TECHNO, SMOULDER: notes

A terricon burns inside for years under a cold skin: hence the title. Two rounds: the warm one (A, B, C, WARM) was too kind; E, raw and broken, was
chosen by ear, and SONG grew from it. SONG is written from figures, stems and spectrograms: its author has not listened; the user took it on 2026-12-23. Load is studio.py's guess.

| Piece | Key, tempo, swing | Length | LUFS | TP | Crest | LRA | Corr. all / low | Load | Locks |
|---|---|---|---|---|---|---|---|---|---|
| E | F sharp minor, 128, 50 | 24 bars, 45 s | -13.5 | -4.0 | 10.6 | 0.4 | 0.96 / 1.00 | 80 | 154 |
| SONG | the same | 116 bars, 3:38 | -13.9 | -3.3 | 11.4 | 2.5 | 0.95 / 0.99 | 82 | 62 to 233 |
| A | B flat minor, 122, 54 | 24 bars, 47 s | -15.1 | -3.6 | 12.5 | 0.6 | 0.94 / 1.00 | 71 | 109 |
| B | G sharp minor, 125, 57 | 24 bars, 46 s | -14.9 | -3.1 | 12.4 | 0.6 | 0.95 / 1.00 | 81 | 70 |
| C | G minor, 118, 54 | 32 bars, 65 s | -15.8 | -3.2 | 12.9 | 1.1 | 0.95 / 1.00 | 74 | 58 |
| WARM | B flat minor, 122, 54 | 120 bars, 3:56 | -15.8 | -3.8 | 13.4 | 5.5 | 0.93 / 1.00 | 76 | 9 to 239 |

**E.** D1 KICK INDUSTRIAL, never on the third beat. S2 the bass in front, TIMBRE sliding open on its long notes. S1 an FM cluster with a flat ninth, seven
strokes in four bars, torn by feedback 74 in a dirty tape. S3 a transformer, eight bars. D2 the shot, a girder. D3 ring hats in sevens. D4 open hats.
**SONG** (seven patterns; 2,294 bytes packed): 0:00 the kick behind a wall, transformer, rim (1), 0:15 ring hats, 0:30 the wall falls, the bass, no stab
(2, S1 muted), 1:00 E as it is (2), 1:30 the bass nearly alone, one stab and one shot thrown into the tape (3), 1:45 the bass a semitone up and back, another
stumble (4), 2:15 no floor: the transformer wails up two octaves over 16 bars, the shots close in, then one kick alone on the third beat (5), 2:45 on
all four, a ride, the stab open (6), 3:15 without stab and open hats, 3:30 hall and tape off, the bass opens its throat, a shot, cut (7). STOP.
SEL held: the kick drops a stroke, the shot rolls. Run in the simulator for E and every pattern but 5, TP -3.0 or lower.
**The warm round:** A one minor chord, B cold and broken, C the deepest; WARM (song_warm.py) grew from A. WARM was a pack, B and C were in GROOVES, till the user took them out on 2026-12-23; nothing uses them now.

**The demo: pattern 2**, which is E.

By ear: does the bass growl or mumble; is the wail (2:15 to 2:43) an alarm or a nuisance; does the kick on all four feel like an arrival (it is only
0.4 dB louder than E, 2.6 dB louder than the break); is the first half minute too bare.

**LIVE**, for pattern 2, in the form of ../live.json:

    "DUB TECHNO": {
     "A": {},
     "B": {"S1 CUTOFF": 12, "S1 RES": 8, "S2 TIMBRE": 12, "S2 CUTOFF": 6, "S3 VOL": 18, "D2 SEND": 20, "D3 VOL": 8, "HALL": 8, "FEEDBACK": 6},
     "FILTER": {"DJ": 100}, "SPACE": {"HALL": 28, "ECHO": 14, "FEEDBACK": 8, "D2 SEND": 30}, "HEAT": {"MASTER": 20, "WARMTH": 26, "S2 CUTOFF": 8},
     "DRUMS": "S1 S2 S3 S4", "BASS": "S1 S3 S4 D2 D4", "BREAK": "S2 D1 D3 D4", "FULL": ""
    }

Written into the values and rendered: B -13.3 LUFS, SPACE full -13.5, HEAT full -13.6, all three -13.4, TP -3.8 or lower. FILTER, the mute groups and
the LIVE page itself were not run.
