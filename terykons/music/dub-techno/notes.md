# DUB TECHNO, SMOULDER: notes

A terricon burns inside for years under a cold skin: hence the title. Written from figures, stems and spectrograms; nobody has listened yet.
Load is studio.py's guess, not a measurement on an FM-1.

| Piece | Key, tempo, swing | Length | LUFS | TP | Crest | LRA | Corr. all / low | Load | Locks |
|---|---|---|---|---|---|---|---|---|---|
| A | B flat minor, 122, 54 | 24 bars, 47 s | -15.1 | -3.6 | 12.5 | 0.6 | 0.94 / 1.00 | 71 | 109 |
| B | G sharp minor, 125, 57 | 24 bars, 46 s | -14.9 | -3.1 | 12.4 | 0.6 | 0.95 / 1.00 | 81 | 70 |
| C | G minor, 118, 54 | 32 bars, 65 s | -15.8 | -3.2 | 12.9 | 1.1 | 0.95 / 1.00 | 74 | 58 |
| SONG | B flat minor, 122, 54 | 120 bars, 3:56 | -15.8 | -3.8 | 13.4 | 5.5 | 0.93 / 1.00 | 76 | 9 to 239 |

**A, the classic.** S1 a minor chord, eleven strokes in eight bars, CUTOFF 38 to 63 and DECAY 34 to 82 opening and closing over them, an LFO of ten
bars across that; echo 1/8., feedback 70, clean tape. S2 a long bass, root, D flat, A flat, F. S3 dark strings, 16 bars. S4 hiss ducked by the kick.
**B, cold and broken.** Kick on 1, 7, 11; the bass takes beat three. S1 chords of 2.5 bars, mostly without a third, echo 1/4., 12 bits. S3 one far
note at a time, 12 bars. S4 needle crackle. D2 clap on two, a rim in the echo on four. D3 a metal tick of 7 sixteenths.
**C, the deepest.** One chord every other bar over 16 bars, a bass of long notes over 8, a glass tone over 12, hiss that swells and goes over 16; dirty
tape, echo 1/4., feedback 72. Four soft kicks.
**SONG, from A.** 0:00 chord and crackle, 0:15 kick, 0:31 bass and hiss, 1:02 open chord and clap, 1:34 no kick, electric piano, from 1:50 the kick
behind a wall, a swell of noise, 2:05 all of it with a ride, 2:37 G flat, A flat, B flat minor with the piano, 3:08 and 3:24 part after part goes,
3:40 the last chord in its echo. STOP. Every sixteenth bar leaves its last beat to the echo.
SEL held: every pattern with a kick loses it for one or two beats and the rim (B: the clap) runs into the echo. Run in the simulator: A, B, C, song 5, 6.

**Best: A, and the song.** Alone, the song's pattern 6 stands best: eight bars, the harmony moves, the piano answers (-14.8 LUFS in its place, none of
the bands from 45 Hz to 11 kHz too far). Pattern 5 is the purer groove if the demo should be only that.

By ear: can the bass be sung on small speakers (it is 1 to 5 dB under the kick, its second harmonic at 116 Hz); is the echo long enough or too long
(FEEDBACK 70); does the hiss breathe or hiss; is the rim too far; B: is the limp a groove; SONG: does the first half minute hold without a bass.

**LIVE** is in live.json here, in the form of ../live.json: one set for A, one for the song's patterns 5 and 6. Written into the values and rendered,
scene B is -14.6 to -14.8 LUFS, SPACE full and HEAT full -14.4 to -14.8, all together -14.1 to -14.2, TP -5.0, with 350 to 700 Hz 5 to 7 dB over
the records (the echo heaps up there).
The bass keeps its place in all of them. FILTER is the DJ filter, 100. The LIVE page itself was not driven.
