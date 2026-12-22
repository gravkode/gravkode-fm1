# CLUB, UPDRAFT: notes

Written from figures, stems and spectrograms; the user took the second mixes of B, C and SONG on 2026-12-23. Load is studio.py's guess; measured on an FM-1: B 81.7 % at most, C 80.3, SONG 75.4,
no voice released. B, C and SONG are for the packs (`packs.py`) and were mixed again on 2026-12-23; A keeps the first, overloaded mix and is used by nothing.

| Piece | Key, tempo, swing | Length | LUFS | TP | Crest | LRA | Corr. all / low | Load | Locks |
|---|---|---|---|---|---|---|---|---|---|
| A | G minor, 126, 57 | 16 bars, 30 s | -15.3 | -4.5 | 12.0 | 0.5 | 0.93 / 0.99 | 80 | 357 |
| B | A minor, 124, 60 | 16 bars, 31 s | -15.4 | -4.2 | 12.6 | 0.4 | 0.97 / 1.00 | 83 | 354 |
| C | F sharp minor, 128, 54 | 24 bars, 45 s | -16.0 | -3.3 | 13.6 | 0.6 | 0.97 / 0.99 | 79 | 139 |
| SONG | G minor, 126, 57 | 98 bars, 3:07 | -16.2 | -3.6 | 13.9 | 2.9 | 0.95 / 0.99 | 83 | 14 to 460 |

**The second mix.** SYN KICK with a body (TONE 80, SWEEP 50, DRIVE 0), everything else 4 to 8 dB down around it, the bass least of all (C's CUTOFF 58 for 50). EQ +12, +12, +10 dB
became 0, MASTER's DRIVE 40 became 32, GAIN 10. Notes, instruments and arrangement as they were.

**A, deep tech house.** S1 chord stabs whose top notes are the tune (4 bars). S2 bass between the kicks, walking into each change. S3 electric
piano, question and answer over 8 bars. S4 string pad, 16 bars. D1 kick, D2 clap and rims, D3 hats and shaker, D4 open hats.
**B, soulful deep house.** S1 electric piano in falling thirds over Am9, Gm9 C13, Fmaj9, Em7 E7. S2 organ bass answering in the second half of the
bar. S3 pad, 8 bars. S4 empty. D1 kick, D2 clap and tuned congas, D3 shuffled shaker, D4 open hats.
**C, hypnotic and dubby.** S1 five notes in three beats, its FM opening and closing over 20 s. S2 bass on F sharp. S3 dub chord every 6 bars into the
echo. S4 noise rising into bars 8 and 16. D1 kick with a hole every 8 bars, D2 backbeat, D3 hats, D4 wood and low tom, 5 beats long.
**SONG, from A.** 0:00 drums and stabs, 0:15 bass, 0:30 theme, 0:46 with the piano, 1:01 breakdown (Cm9 to a suspended D), 1:16 build (noise, clap
roll, no kick for the last two beats), 1:31 drop with congas, 2:02 second theme from E flat, 2:17 drop, 2:32 outro, 3:03 last chord. STOP.
SEL held: a FILL break (the kick lets go, clap or rim rolls), run in the simulator for A, B and C. The song has it too, not run there, and not in its
breakdown and build.

**Recommended: A.** It has a tune from bar 1, the clearest middle, and the song grows from it. B is the one to take if a warmer demo is wanted.

By ear: does the tune in A's stabs read as a tune; is the hats' edge at 5 to 11 kHz pleasant (their attacks are the steepest in the mix); is the
low end one thing (SYN KICK at G, bass with a sine under it); B: is 700 Hz to 2 kHz too full; C: does the figure stay interesting for 45 s, is the
noise too quiet; SONG: do the breakdown and the build (2 and 4 dB under the drop) hold, is the empty beat before the drop long enough.

**LIVE (for A and the song).** Scene A: the piece as written. Scene B: S1 CUTOFF 50 to 64, RES 48 to 56, SEND 46 to 66; S2 CUTOFF 57 to 66; S3 VOL 76 to
90, SEND 62 to 74; D4 VOL 72 to 86; HALL 27 to 38, ECHO 44 to 54, FEEDBACK 44 to 56; MASTER DRIVE 40 to 46. A scene's change adds to the step locks.
- K1 MORPH: scene A to B, darker and drier to open and wet. K2 FILTER: DJ filter, 100, as by default.
- K3 SPACE: HALL +45, ECHO +35 (the default +65 / +45 is more than this groove needs). K4 HEAT: MASTER DRIVE +40, WARMTH +35 (default +85 / +40).
- Rendered with A by writing the values in: scene B -15.0 LUFS, TP -4.1; HEAT full -14.4, -4.4; SPACE full -15.2, -4.1; all three -14.0, -5.1.
- Groups by what is muted. DRUMS: S1 S2 S3 S4. BASS (drums and bass): S1 S3 S4. BREAK: S2 D1 D2 D4. FULL: nothing.
