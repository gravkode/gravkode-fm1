# TECHNO, NIGHT SHIFT: notes

A began as the fourth take of DUB TECHNO and was chosen by ear for a style of its own; it is byte for byte the mix that was heard. The song grew from
it and is written from figures, stems and spectrograms: its author has not listened. Load is studio.py's guess, not a measurement on an FM-1.

| Piece | Key, tempo, swing | Length | LUFS | TP | Crest | LRA | Corr. all / low | Load | Locks |
|---|---|---|---|---|---|---|---|---|---|
| A | A minor with a flat second, 132, 50 | 24 bars, 44 s | -13.9 | -3.8 | 11.8 | 0.2 | 0.96 / 1.00 | 77 | 255 |
| SONG | the same | 108 bars, 3:16 | -14.1 | -3.1 | 12.1 | 3.4 | 0.95 / 1.00 | 81 | 194 to 308 |

**A.** S1 a stab of two notes a minor ninth apart (A, B flat), a tritone answers; CUTOFF and DECAY climb over eight bars of locks; DIRTY filter, DIRTY
drive, echo 1/8., feedback 68, dirty tape. S2 growls on the three sixteenths between the kicks, ducked by them, the flat second into the turn. S3 is
free. S4 jets of steam. D1 SYN KICK. D2 the shot on two and four, struck steel in the hall. D3 one bar of sixteenths, accents in threes. D4 the open
hat on the offbeat, a ride every other four bars.
**SONG** (patterns; 2,927 bytes packed): 0:00 kick, steam, the stab behind a door (1), 0:14 hats, 0:29 the bass (2), 0:58 A as it is (3), 1:27 the kick
loses its step (4), 1:41 no floor, a hum, the stab alone opens for 16 bars, the last four an octave up, RESONANCE to 82, half a bar without a stroke
(5), 2:10 the drop: KICK INDUSTRIAL, a ride on every beat, hats in threes over two bars (6), 2:40 the stab in threes (7), 2:54 without the shot (6), 3:09
hall and tape off, three dry bars and one last blow (8). STOP.
SEL held: the kick leaves a beat and a half before the turn, the shot rolls. Run in the simulator for A and every pattern with a kick, TP -3.2 or lower.

**The demo: pattern 3**, which is A.

By ear: do the hats bite or hurt (2.8 kHz and up is 4 to 5 dB over the records); does the stab scream or whistle at 1:58; is the drop a drop (it is
0.8 dB louder than A, 3 dB louder than the break); do the two kicks belong to one song.

**LIVE**, for pattern 3, in the form of ../live.json:

    "TECHNO": {
     "A": {},
     "B": {"S1 CUTOFF": 14, "S1 RES": 8, "S2 CUTOFF": 7, "S4 VOL": 8, "D2 SEND": 18, "D4 VOL": 8, "HALL": 8, "ECHO": 6, "FEEDBACK": 6},
     "FILTER": {"DJ": 100}, "SPACE": {"HALL": 28, "ECHO": 16, "FEEDBACK": 8, "D2 SEND": 30}, "HEAT": {"MASTER": 20, "WARMTH": 26, "S2 CUTOFF": 8},
     "DRUMS": "S1 S2 S3 S4", "BASS": "S1 S3 S4 D2 D4", "BREAK": "S2 D1 D3", "FULL": ""
    }

Written into the values and rendered: B -13.6 LUFS, SPACE full -13.6, HEAT full -13.7, all three -13.2, TP -3.8 or lower. FILTER, the mute groups and
the LIVE page itself were not run.
