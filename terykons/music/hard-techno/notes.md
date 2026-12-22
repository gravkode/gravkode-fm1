# HARD TECHNO, REDLINE: notes

Figures from the simulator's USB mix; nobody has listened to these. Load is studio.py's guess, not a measurement on an FM-1.

| | BPM, key | length | LUFS | S-max | TP | crest | LRA | corr / low | load | locks |
|---|---|---|---|---|---|---|---|---|---|---|
| A | 148, G# Phrygian | 16 bars, 26 s | -13.5 | -13.0 | -3.8 | 10.7 | 0.8 | .92 / .98 | 84 | 180 |
| B | 154, A minor | 16 bars, 25 s | -14.6 | -14.3 | -4.1 | 11.9 | 0.3 | .98 / 1.00 | 82 | 187 |
| C | 145, G minor | 16 bars, 26 s | -14.3 | -14.0 | -4.6 | 10.7 | 0.4 | .96 / 1.00 | 81 | 142 |
| SONG | 148, G# minor | 124 bars, 3:21 | -13.9 | -12.6 | -3.2 | 10.9 | 3.2 | .91 / .99 | 84 | 80 to 359 a pattern |

**A, the warehouse.** S1 FM stab in threes, answers on the flat second. S2 rumble (SYN-BASS 2) on the three sixteenths after each kick, held by D1.
S3 struck steel. S4 at 1/4: drone (bars 1 to 6), noise riser (7, 8), alarm D#-E (9 to 16) that closes in. D1 kick on G#1, a beat out every eighth
bar. D2 clap and clangs of three pitches, a roll each eighth bar. D3 sixteenths. D4 open hats, a crash at bar 9.
**B, schranz.** S1 one chord loop, cut up (Am9, Am9, F over A, Am9 to C minor over A). S2 gallop. S3 FM toms in threes. S4 steam. D1 short kick, two beats out
every eighth bar. D2 chopped snare, rims, clangs. D3 hats. D4 open hats, a ride every other round.
**C, industrial.** S1 the melody on detuned saws over Gm, Eb, Cm, D (its end falls, then climbs). S2 growling FM bass in the kick's holes. S3 iron. S4 strings.
D1, D2: four bars broken with the snare on 3, four bars straight. D3, D4 hats.
**SONG** (bars): floor 1, rumble 5, stab 17, turn 29, alarm 33, breakdown 49 (the melody whole, no kick), build 65, two beats of nothing, drop 73,
broken kicks 89, drop 97, alarm 105, floor 113, steel and drone 121 to the end. STOP. Eight patterns, one set of sounds; 5 has its own effect.
FILL (SEL held) has a break in A, B and C; tried in the simulator: the kick leaves, rolls come in, TP stays under -3.3.

**B and C mixed again** (2026-12-23, for the pack GROOVES; the user took them). The user chose A's first, dirty mix, so these keep more of it: MASTER DRIVE 44 (62 and 58 before), GLUE 44.
KICK through its own mixer filter (62 and 61, RESONANCE 58 and 55): a ring over its note is the body at 90 to 180 Hz, its DRIVE stays. EQ 0, GAIN 7.5. On an FM-1: B 81.2 % at most, C 87.4, no voice released.

**Recommended: A** for the demo. It is the plainest reading of the style, its rumble and kick are the most even, and the song grows from it. C is the
one with a tune, if a second is wanted. B is the most static.

**To check by ear:** the kick's click against the hats (HIGH is +11 dB, is it harsh?); the rumble on a large system (S2 VOL, D1 DECAY); the flat-second
stab in A (tense or wrong?); the SWARM lead's roughness in the drop and in C; the clangs' level; whether the noise riser hisses; on the FM-1, the real load of A.

**LIVE proposal** (for A; not rendered). S1 and S4 have CUTOFF locked on their steps, so scenes should not use it there.
- Scene A, the floor: S1 VOL 70, TONE 36, DECAY 14; S2 CUTOFF 46; S3 SEND 40; S4 VOL 60; D1 DECAY 43; D3 VOL 60; HALL 20, ECHO 16.
- Scene B, the red line: S1 VOL 100, TONE 66, DECAY 34; S2 CUTOFF 62; S3 SEND 80; S4 VOL 92; D1 DECAY 46; D3 VOL 80; HALL 34, ECHO 36, FEEDBACK 56.
- K1 MORPH: A to B, over 8 bars into the hole. K2 FILTER: the whole mix; right (HP) takes the kick away before a drop, back to the centre on the one.
- K3 SPACE: HALL +45, ECHO +30, FEEDBACK +15 (the default 65 and 45 on top of A's own would drown the kick). S2 sends only 10, so the bass stays dry.
- K4 HEAT: MASTER DRIVE +35, WARMTH +25 (DRIVE is at 60 already). It thickens more than it gets louder; check the peak.
- Mute groups (muted): DRUMS = S1 S2 S3 S4; BASS = S1 S3 S4 D2; BREAK = S2 D1 D2 D3 D4; FULL = none.
