# ACID TECHNO, BLACK GOLD

Figures from the simulator's USB mix (`studio.py render`); written and balanced by figures and spectrograms, not by ear.

| | Key, BPM | LUFS | TP | Crest | LRA | Corr. | Load guess |
| --- | --- | --- | --- | --- | --- | --- | --- |
| A | G# minor, flat second, 134 | -14.3 | -4.6 | 9.7 | 0.4 | 0.96 | 79 % |
| B | A minor, 130, swing 58 | -14.3 | -4.1 | 10.9 | 0.3 | 0.93 | 81 % |
| C | A# Phrygian, 138 | -14.0 | -5.2 | 10.3 | 0.7 | 0.98 | 81 % |
| SONG | G# minor, 134, 112 bars, 3:21 | -15.0 | -5.2 | 10.0 | 2.3 | 0.94 | 79 % |

- **A, hypnotic (recommended).** S1 the 303 line (ANALOG through ACID, slides of the pitch, accents in DIRTY), opening for three bars and closing in the fourth, more notes each pass over 16 bars; S2 the rolling sub; S3 minor stabs, three bars against four; S4 a drone over 16 bars (G#, E, G#, C#) and a noise riser; D1 kick, out for the last two beats of every eighth bar; D2 clap, tuned toms, roll; D3, D4 hats, a ride every other pass.
- **B, acid house.** S1 is the bass (VA VCF square and SUB, legato by held notes); S2 organ stabs (Am7) in its rests; S3 strings Am9, Fmaj9, Dm9, Gsus4, four bars each; S4 a vibraphone phrase of eight bars; D2 clap, tuned congas, rim.
- **C, two acids.** S1 low (VA VCF square, clip, ACID), S2 high (sliding ANALOG): a bar each, half a bar each, then in octaves; every other pass S2 breaks off into a two-octave siren; S3 the sub; S4 a metal pluck in seven steps; D2 snare and struck metal.
- **SONG** (from A, eight patterns, ends): intro 16 bars, theme 16, it moves to A and F# 8, theme 8, breakdown 8 (no kick, slow slides over G#m9, Amaj7, F#m9, Emaj9), climb 8 (roll, noise, siren), drop 16 with a second line, both move 8, a breath without kick 4, drop 8, close 12.

A is recommended: the clearest line and real slides, and the song grows from it. FILL plays in A, B and C (tried in the simulator); a song has no FILL, so its breaks are 1:2 and 2:2 steps.

**To check by ear:** the slides (one 16th long, an S-shaped curve); accents and the climb at 1 to 4 kHz, whether RESONANCE bites too much; kick against sub on small and on large speakers; A's drone, not too loud; C's siren; B's swing against its congas; in the song, whether the drop feels larger (it is only about 0.5 LU over the theme).

## LIVE

Offsets of CUTOFF and RESONANCE add to the step locks (`perf_value` in render.c), so a scene moves the whole automation. B's values were tried as pattern settings: LUFS -14.4 to -13.9, TP -4.7 or lower. Not tried on the LIVE page itself.

| | Scene A | Scene B |
| --- | --- | --- |
| A | the pattern as it is | S1 CUTOFF +18, RES +10, SEND 34; S3 CUTOFF +10; S4 CUTOFF +20; D2 SEND 40; D4 VOL 100; HALL 44, ECHO 44 |
| B | the pattern as it is | S1 CUTOFF +20, RES +10, SEND 30; S2 +12, S3 +14 CUTOFF; S3 VOL 76; S4 SEND 78; HALL 42, ECHO 40 |
| C | the pattern as it is | S1 CUTOFF +14, S2 CUTOFF +18, RES +8; S1 SEND 26, S2 44; S4 VOL 100; HALL 38, ECHO 46 |

- **K1 MORPH** scene A to B: the acid opens. Leave S1 TONE out in A, S2 TONE in C: TIMBRE brings in the square, which does not slide.
- **K2 FILTER** DJ filter, depth 100. **K3 SPACE** HALL 45, ECHO 45, S3 SEND 30 (HALL lower than the default 65: the kick stays dry).
- **K4 HEAT** S1 DRIVE 30, WARMTH 40, S1 RESONANCE 10; not MASTER DRIVE, it stands at 84 to 100 already.
- **Mute groups** (muted): DRUMS S1 S2 S3 S4; BASS S3 S4 D2 D4 (in B: S2 S3 S4 D2 D4); BREAK D1 D2 S2 (in B: D1 D2; in C: D1 D2 S3); FULL none.
