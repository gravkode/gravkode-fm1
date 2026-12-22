# ELECTRO, RELAY: notes

Figures from the simulator's USB mix (firmware built from the 1.7.0 work tree). Nobody has listened to these. Load is studio.py's
guess, not a measurement on an FM-1. The song needs the 1.7.0 simulator: with 1.6.1's, studio.py stops at `expect page 39`.

| | BPM, swing, key | Length | LUFS | TP | Crest | LRA | Corr. all / low | Load | Locks |
|---|---|---|---|---|---|---|---|---|---|
| A | 130, 55, A minor | 16 bars, 30 s | -15.2 | -4.2 | 12.5 | 0.4 | 0.89 / 0.96 | 82 | 272 |
| B | 134, 57, F# minor | 16 bars, 29 s | -15.2 | -4.3 | 12.1 | 0.4 | 0.95 / 0.99 | 84 | 180 |
| C | 138, 51, C minor, flat fifth | 20 bars, 35 s | -15.1 | -5.3 | 12.0 | 0.6 | 0.93 / 0.98 | 84 | 135 |
| SONG | 130, 55, A minor | 96 bars, 2:57 | -15.4 | -3.4 | 13.5 | 3.5 | 0.88 / 0.96 | 83 | 142 to 357 a pattern |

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

**Recommended: A.** It has the tune, the most room, and the song grows from it. B if the demo should hit harder. C is the driest and oddest.

**To check by ear:** A: is the cowbell too loud or too plain, does the lead sit over the stabs, is 1.4 to 2.8 kHz sharp (EQ MID +12 dB at about 1.8 kHz)
and is 2.8 to 5.6 kHz thin; how much HALL and ECHO (raised late, by figures only). B: do 20 to 45 Hz and the growl stay clean on a large
system, are the words understood. C: is 700 Hz to 1.4 kHz too full, is the bass harsh, is the stutter a gimmick. SONG: is the noise riser loud
enough, does the drop lift (it is 2 to 3 dB over the end of the build), is the second lead better than the first.

**LIVE (for A and the song).** Scene A: as written. Scene B: S1 CUTOFF, RES +10, SEND +20; S2 CUTOFF +8, TIMBRE +5, RES +8; S3 VOL +6, SEND +14;
D4 VOL +14, SEND +14; HALL +4, ECHO +8, FEEDBACK +6. What a scene changes adds to the step locks (app/render.c).
- K1 MORPH: A to B, dark to open. K2 FILTER: DJ filter, 100, as by default. K3 SPACE: HALL +35, ECHO +25, S3 SEND +20, D2 SEND +25.
- K4 HEAT: MASTER DRIVE +30, WARMTH +30 (DRIVE is 48 here already: the default +85 reaches its end at 60 % of the turn).
- A rendered with these written in: B -15.2 LUFS, TP -4.0; SPACE -15.2, -4.4; HEAT -14.9, -5.2; all -14.7, -5.8. Low correlation 0.94 in B and in all.
- Mute groups, by what is muted. DRUMS: S1 S2 S3 S4. BASS (with drums): S1 S3 S4. BREAK: S2 D1 D2. FULL: nothing.
