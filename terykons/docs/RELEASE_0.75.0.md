# Terykons 0.75.0

## Sound

- **The factory banks have character.** The Club, Warm and Industrial sounds of the synth engines now bring their own
  CHARACTER (DRIVE, TYPE, DRIFT), SUB, UNISON and filter model, each bank in its own way:
  - **Club** is clean and tight: a little WARM or TUBE drive on the basses, leads and synths, LADDER on most of them,
    and a little DRIFT on the pads and keys.
  - **Warm** is analogue: TAPE drive on the basses, leads and synths, plenty of DRIFT, and LADDER almost everywhere.
  - **Industrial** is hard: DIRTY drive and the DIRTY filter, with ACID on its VA-VCF's acid line.
- **SUB and UNISON.** Most leads and synths add a SUB an octave down and a UNISON of two. Club's and Warm's CHORDS do
  too. You hear the unison once the track has two VOICES or more.
- **About the same level.** Each sound stays within 1.5 dB (K-weighted) of 0.74 in its register. The exceptions are
  the basses and leads that gained a SUB, whose low end is fuller on purpose.
- **CPU kept in check.** Club's and Warm's pads, keys and plucks have no DRIVE. A driven voice costs about 2 % more of
  the FM-1's time, and a chord costs that many times over.
- **The rest is unchanged.** Each engine's four original sounds, the drums and the user presets are as they were.

## Demos

- **A fifth demo: ACID TECHNO · Black Gold**, 134 BPM, in pattern 5. It is dark and hypnotic, in A Phrygian:
  - a 303-style line through ACID, whose cutoff opens over three bars and closes in the fourth;
  - a drone under it;
  - a bare fifth stabbing into the echo;
  - noise rising into the turn.
- **Hold HOME and press white key 5** to play it.
- **The four other demos** now play the new bank sounds. They stay within 0.25 dB of 0.74's loudness. REDLINE's acid
  line is a little louder, to make up for ACID's thinner bass.
- **The site** has new recordings of all five.

## Compatibility

- The formats of patterns, sounds and settings are unchanged from 0.74, and 0.74 reads everything 0.75 saves.
- **A Club, Warm or Industrial sound already on a track keeps 0.74's version.** It shows as CUSTOM and plays as it
  did. Loading the preset again gives the new one.
- **Steps and demos play the new sounds.** A pattern whose steps play these bank sounds plays the new versions, and so
  do the demos.
- **REDLINE has changed.** An FM-1 holding 0.74's REDLINE sees it as missing. GLO → DEMOS → K1 puts the new one into an
  empty pattern, along with ACID TECHNO, and keeps the old one where it is.
- Back up patterns and settings before installing.

## Performance

These figures come from an FM-1 at 360 MHz with both cores. Nine patterns each played for 9 s: the five demos and four
of the owner's own.

| Pattern | Mean load | Highest | 0.74 |
| --- | --- | --- | --- |
| CLUB | 63 % | 72 % | 59 % / 69 % |
| AMBIENT | 61 % | 62 % | — |
| ELECTRO | 50 % | 57 % | 42 % / 49 % |
| HARD TECHNO | 53 % | 60 % | — |
| ACID TECHNO | 54 % | 69 % | — |
| The heaviest user pattern | 73 % | 74 % | 68 % / 69 % |

- **No overloads and no dropouts** in any of the nine patterns.
- **The longest audio block** took 5,209 µs of the 5,804 µs budget (0.74: 4,972 µs).
- **An earlier test build lost voices.** It had DRIVE on the pads too and overloaded 26 times in 9 s on that user
  pattern, so the pads lost their DRIVE.
- **Memory:** SRAM has 8,432 bytes free, including the 8,192-byte reserve. The factory banks take 7,050 bytes of flash
  (0.74: 5,994).

[Web installer](https://gravkode.github.io/gravkode-fm1/install/) · [Manual](https://gravkode.github.io/gravkode-fm1/manual/)

Stable build **70A201D3** passed 65 simulator scripts and 1,228 dual-core comparisons. The hardware measurements used
test builds of the same code (0.75.0-test2). Both use the same device identity.
