# ELECTRO, RELAY: notes

Figures from the simulator's USB mix (firmware built from the 1.7.0 work tree). Nobody has listened to the second mix. Load is studio.py's
guess, not a measurement on an FM-1. A and SONG were mixed again after the user had listened to the first round and chosen the SONG:
its arrangement and instruments were liked, the mix was overloaded. B and C, for the pack GROOVES, were mixed again on 2026-12-23, and the user took them. The song needs the 1.7.0 simulator: with 1.6.1's, studio.py stops at `expect page 39`.

| | BPM, swing, key | Length | LUFS | TP | Crest | LRA | Corr. all / low | Load | Locks |
|---|---|---|---|---|---|---|---|---|---|
| A | 130, 55, A minor | 16 bars, 30 s | -15.0 | -4.1 | 12.1 | 1.0 | 0.95 / 0.99 | 78 | 272 |
| B | 134, 57, F# minor | 16 bars, 29 s | -14.2 | -4.3 | 11.2 | 0.7 | 0.98 / 1.00 | 84 | 180 |
| C | 138, 51, C minor, flat fifth | 20 bars, 35 s | -16.1 | -4.8 | 12.7 | 1.3 | 0.97 / 1.00 | 84 | 135 |
| SONG | 130, 55, A minor | 96 bars, 2:57 | -15.3 | -3.9 | 12.6 | 3.6 | 0.94 / 0.99 | 80 | 142 to 357 a pattern |

**A, deep Detroit.** S1 minor ninth stabs after the bass (4 bars). S2 FM bass on A, A, C, G; it takes the third beat the kick leaves. S3 lead, 8 bars.
S4 strings, 16 bars. D1 kick, D2 snare and ghosts, D3 hats, D4 a cowbell from HI-HAT, tuned with the chords, and toms every second turn.
**B, breakbeat.** S1 fourths moved whole, phrase ends into the hall. S2 TERRAIN over a sine; its long notes open by SLIDE. S3 clavinet in the
holes. S4 dark strings, then CONTROL or MACHINE in bar 4. D1, D2 the break, D3 hats, D4 ring hats off the beat.
**C, machine funk.** S1 chip arpeggio, 48 steps. S2 driven FM brass with a square under it, short words and empty beats. S3 FM drums, 24 steps.
S4 DIGITAL, stuttered, and a swell. D1 kick, D2 snare, D3 ring hats with ratchets, D4 metal by chance and zaps.
**SONG, from A.** 0:00 kick, cowbell, strings; 0:07 bass opens, snare; 0:15 groove; 0:30 theme; 0:44 second part (D, D, F, E); 0:59 theme; 1:14 breakdown,
no kick, OPERATOR at its end; 1:29 build (pedal bass, noise, roll; two beats without bass, the last with the cowbell only); 1:43 drop without the
lead; 1:58 with a new lead; 2:13 second part; 2:28 drop; 2:42 outro. STOP. Eight patterns, one set of sounds.
SEL held: a snare roll and fewer kicks in A, B and C; run in the simulator, no clipping.

**The second mix.** Kick: SYN KICK for KICK (it has 90 to 180 Hz). Bass: a sine SUB, CUTOFF 36 for 55, so its 700 Hz to 1.4 kHz is the lead's.
Everything else down round the kick, the stab's lowest part cut. EQ +11, +12, +11 dB became +2, +3, +0.5; DRIVE 48 became 16; GAIN 7 dB.
B and C: KICK through its own mixer filter (62, RESONANCE 60 and 58): a ring over its note is the body at 90 to 180 Hz, its DRIVE stays. B's is tuned to C#, the key's fifth (TUNE 51), C's to C. EQ 0, MASTER's DRIVE 32, GAIN 9; the voices
4 to 11 dB down, the bass least. On an FM-1: B 82.2 % at most, C 72.3, no voice released.
**Chosen by the user: the SONG. The demo of one pattern: its pattern 7, the drop** (A's groove, a busier bass, the second lead, toms every turn).

**To check by ear:** A: is the cowbell too loud or too plain, does the lead sit over the stabs, is the bass read on small
speakers, are the strings (much quieter now) missed; how much HALL and ECHO. B: do 20 to 45 Hz and the growl stay clean on a large
system, are the words understood. C: is 700 Hz to 1.4 kHz too full, is the bass harsh, is the stutter a gimmick. SONG: is the noise riser loud
enough, does the drop lift (it is 2 dB over the build, 3 over the breakdown), is the second lead better than the first.

**LIVE (for pattern 7, A and the song).** Scene A: as written. Scene B: S1 CUTOFF, RES +10, SEND +20; S2 CUTOFF +4, TIMBRE +5, RES +8; S3 SEND +14;
D4 VOL +8, SEND +14; HALL +4, ECHO +8, FEEDBACK +6. What a scene changes adds to the step locks (app/render.c).
- K1 MORPH: A to B, dark to open. K2 FILTER: DJ filter, 100, as by default. K3 SPACE: HALL +35, ECHO +25, S3 SEND +20, D2 SEND +25.
- K4 HEAT: MASTER DRIVE +14, WARMTH +20 (+30 took the crest from 11.5 to 9.1, +14 to 10.4).
- Pattern 7 with these written in: B -14.3 LUFS, TP -4.1; SPACE -14.2, -4.2; HEAT -14.1, -4.8; all -13.8, -5.2, 700 Hz 4 dB over the records.
- Mute groups, by what is muted. DRUMS: S1 S2 S3 S4. BASS (with drums): S1 S3 S4. BREAK: S2 D1 D2. FULL: nothing.
