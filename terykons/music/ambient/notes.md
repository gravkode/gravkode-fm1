# AMBIENT, FIRST LIGHT

**The user chose B** and likes its arrangement and instruments; they heard overload and too little readable bass. B is remixed, `song_b.py` grows from it.
A, C and `song.py` (grown from A) are for the packs FIRST LIGHT, IN E and GROOVES; mixed again on 2026-12-23 towards B's balance; the user took them.
Nobody has listened to the remix or the song: they were made from figures, stems, the notes that sound together and spectrograms.

| | key, tempo | length | LUFS | TP | crest | LRA | corr, lows | load guess | locks |
|---|---|---|---|---|---|---|---|---|---|
| B | F Phrygian, 66 | 24 bars, 87 s | -20.2 | -5.5 | 16.6 | 6.9 | 0.86, 0.98 | 78 % | 409 |
| SONG | F minor, 66 | 64 bars, 3:53 | -20.7 | -5.5 | 17.0 | 10.7 | 0.84, 0.98 | 78 % | 409 at most |
| A | E, 72 | 24 bars, 80 s | -19.9 | -5.7 | 16.1 | 7.1 | 0.84, 0.99 | 78 % | 351 |
| C | D flat, 90 | 32 bars, 85 s | -19.0 | -4.7 | 15.3 | 5.3 | 0.80, 0.97 | 76 % | 333 |
| `song.py` | E, 72 | 70 bars, 3:53 | -19.9 | -3.6 | 18.1 | 7.9 | 0.85, 0.98 | 78 % | 176 at most |

**A, C and `song.py`, the second mix.** The bass opened (CUTOFF +14 and +24) so that 90 to 180 Hz speaks, the heart through its mixer filter at 61 with RESONANCE 60, keys, pads
and bells 3 to 7 dB down, EQ +2 / -3 / +2 for +3.5 / +1 / +7. 700 Hz to 1.4 kHz stays 7 dB over the records: the tune's own notes, E5 to C6, are there. On an FM-1: `song.py` 89.7 % at most (the hymn), C 58.9, no voice released.

**B, the shaft.** An F drone under Fm9, D flat, G flat, B flat minor, F and C. S1 bowed string (the drone), S2 chords, S3 horn call with six answers,
S4 vowels, D1 winding engine in five eighths, D2 tuned pipes and a signal bell, D3 wind, D4 chains. SEL held (FILL): the engine stops, the chains run.
**The remix** (notes and voices as they were): EQ +2 / -3 / +2 instead of +2 / +5 / +8, gain by GAIN 2. The engine through its mixer filter at 62 with
RESONANCE 60: its 90 to 180 Hz from 15 dB under to 5. The drone darker and nearer, its VOL rising to bar 15 and falling. Chords opened (CUTOFF +16), wider.

**SONG** (six patterns, STOP). 0:00 the mouth: wind, a pipe, a far horn. 0:29 B whole. 1:56 the engine has stopped: no low note for six bars, a call without
an answer, the signal. 2:18 going down: a chord every two bars, each higher over F. 2:47 the deepest level, the loudest: the cable's note moves for the
first time (B flat, G flat, A flat, C) and F falls to E over C major. 3:16 the engine runs down, each stroke later than the last.

By ear: the engine's ring (a body, or a hum); B's drone, one note for 87 s; whether B's vowels sound like voices or a filter; the wind (a hat rolled
eight to a step: breath or flutter); whether 1:56 holds as silence; the cable's move at 2:47; the drone's new attack where a pattern begins.

**LIVE for B**, in the form of `live.json` (pack.py's `live_set` takes it; not played on the LIVE page). Rendered with the same offsets in the pattern: scene B
-20.4 LUFS, all of it at once -19.4, TP -7.4 or lower, 350 Hz +6 at most. FILTER was not rendered. BREAK is what the song does at 1:56.

    "ambient/b.py": {
     "A": {},
     "B": {"D1 VOL": -34, "S2 VOL": -12, "S3 VOL": -12, "S3 SEND": 20, "D2 SEND": 16, "D4 VOL": -20, "HALL": 6, "ECHO": 14, "FEEDBACK": 8},
     "FILTER": {"DJ": 70}, "SPACE": {"HALL": 12, "ECHO": 30, "FEEDBACK": 14, "D2 SEND": 16},
     "HEAT": {"MASTER": 20, "WARMTH": 20, "S1 DRIVE": 24, "S1 CUTOFF": 6},
     "DRUMS": "S1 S2 S3 S4", "BASS": "S2 S3 S4 D2 D4", "BREAK": "S1 D1 D4", "FULL": ""
    }

Scene A is the pattern as written, near the engine; B is the same place from further off. Leave D3 VOL out of a scene: the wind is VOL locks over 0.
