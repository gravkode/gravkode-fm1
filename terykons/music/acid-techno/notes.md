# ACID TECHNO, BLACK GOLD

Figures from the simulator's USB mix (`studio.py render`); written and balanced by figures and spectrograms, not by ear.

| | Key, BPM | LUFS | TP | Crest | LRA | Corr. | Load guess |
| --- | --- | --- | --- | --- | --- | --- | --- |
| A | G# minor, flat second, 134 | -14.6 | -3.3 | 12.1 | 0.7 | 0.98 | 75 % |
| B | A minor, 130, swing 58 | -15.1 | -4.4 | 11.7 | 0.3 | 0.97 | 81 % |
| C | A# Phrygian, 138 | -15.4 | -5.1 | 11.6 | 0.4 | 0.99 | 81 % |
| SONG | G# minor, 134, 112 bars, 3:21 | -15.7 | -3.3 | 13.1 | 4.4 | 0.98 | 75 % |
| its pattern 6 alone | the drop | -14.5 | -3.3 | 11.8 | | | 75 % |

A and SONG were mixed again (SYN KICK, MASTER DRIVE 26, GAIN 8, EQ within 2.5 dB, S2 with more saw and less SUB); B and C, for the pack GROOVES, on 2026-12-23 (the user took them): KICK through its own mixer filter (61 and 63, RESONANCE 55 and 60): a ring over its note is the body at 90 to 180 Hz, its DRIVE stays. MASTER DRIVE 84 and 100 became 32, EQ 0, GAIN 8.5; the 303s have kept their own DRIVE. On an FM-1: B 83.0 % at most, C 88.7, no voice released.

- **A, hypnotic.** S1 the 303 line (ANALOG through ACID, slides of the pitch, accents in DIRTY), opening for three bars and closing in the fourth, more notes each pass over 16 bars; S2 the rolling sub; S3 minor stabs, three bars against four; S4 a drone over 16 bars (G#, E, G#, C#) and a noise riser; D1 kick, out for the last two beats of every eighth bar; D2 clap, tuned toms, roll; D3, D4 hats, a ride every other pass.
- **B, acid house.** S1 is the bass (VA VCF square and SUB, legato by held notes); S2 organ stabs (Am7) in its rests; S3 strings Am9, Fmaj9, Dm9, Gsus4, four bars each; S4 a vibraphone phrase of eight bars; D2 clap, tuned congas, rim.
- **C, two acids.** S1 low (VA VCF square, clip, ACID), S2 high (sliding ANALOG): a bar each, half a bar each, then in octaves; every other pass S2 breaks off into a two-octave siren; S3 the sub; S4 a metal pluck in seven steps; D2 snare and struck metal.
- **SONG** (from A, eight patterns, ends): intro 16 bars, theme 16, it moves to A and F# 8, theme 8, breakdown 8 (no kick, slow slides over G#m9, Amaj7, F#m9, Emaj9), climb 8 (roll, noise, siren), drop 16 with a second line, both move 8, a breath without kick 4, drop 8, close 12.

The user chose SONG. As the one-pattern demo: its **pattern 6**, the drop: the theme's whole line opening over four bars, the second line answering, all eight tracks, a roll and a dropped kick every other pass; within the records' balance from 45 Hz to 11 kHz. Second choice: pattern 8, the same with both lines moving to A and F#. FILL plays in A, B and C (tried in the simulator); a song has no FILL, so its breaks are 1:2 and 2:2 steps.

**To check by ear:** the slides (one 16th long, an S-shaped curve); accents and the climb at 1 to 4 kHz, whether RESONANCE bites too much; the kick's body on small and on large speakers; whether the 303 has kept its dirt without MASTER's (S1 DRIVE 60 to 72); A's drone, not too loud; C's siren; B's swing against its congas; in the song, whether the drop feels larger (0.8 LU over the theme, 4 over the breakdown and the climb).

## LIVE

Offsets of CUTOFF and RESONANCE add to the step locks (`perf_value` in render.c), so a scene moves the whole automation. Everything for A and the song's pattern 6 is an offset, tried as pattern settings on pattern 6, not on the LIVE page: scene B LUFS -14.5, TP -3.3; with HEAT full -14.3, -4.3, crest 10.6. B's and C's were tried on the first mix: their VOLs are too high for the second.

| | Scene A | Scene B |
| --- | --- | --- |
| A, pattern 6 | the pattern as it is | S1 CUTOFF +12, RES +6, SEND +20; S3 CUTOFF +10; S4 CUTOFF +20; D2 SEND +14; D4 VOL +6; HALL +14, ECHO +10 |
| B | the pattern as it is | S1 CUTOFF +20, RES +10, SEND 30; S2 +12, S3 +14 CUTOFF; S3 VOL 76; S4 SEND 78; HALL 42, ECHO 40 |
| C | the pattern as it is | S1 CUTOFF +14, S2 CUTOFF +18, RES +8; S1 SEND 26, S2 44; S4 VOL 100; HALL 38, ECHO 46 |

- **K1 MORPH** scene A to B: the acid opens. Leave S1 TONE out in A, S1 and S3 TONE in pattern 6, S2 TONE in C: TIMBRE brings in the square, which does not slide.
- **K2 FILTER** DJ filter, depth 100. **K3 SPACE** HALL 45, ECHO 45, S3 SEND 30 (HALL lower than the default 65: the kick stays dry).
- **K4 HEAT** S1 DRIVE 28, WARMTH 30, MASTER DRIVE 12 (26 to 38, no more: beyond it the mix is overloaded again). In B and C no MASTER DRIVE.
- **Mute groups** (muted): DRUMS S1 S2 S3 S4; BASS S3 S4 D2 D4 (in B: S2 S3 S4 D2 D4); BREAK D1 D2 S2 (in B: D1 D2; in C: D1 D2 S3); FULL none.
