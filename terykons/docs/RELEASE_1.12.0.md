# Terykons 1.12.0: scales and chords on the keys

One new page for the hands. **KEYS** lays a scale on the white keys, so every one of them fits the tune, and puts a whole chord under a single key.

## KEYS

Four chords, on a new FM-1:

1. Take an empty pattern: hold **HOME** and press white key 7. The `CHORDS` engine sits on S3 there. Pick S3 and tap **ARP** until **KEYS** is lit, the fifth page. From `ARP` it is also one **OCT-** away.
2. **K1**, `ROOT`, to A. **K2**, `SCALE`, to `MINOR`. **K3**, `CHORD`, one click right: `TRIAD`.
3. Play white keys 1, 6, 3, 7: A minor, F, C, G.
4. To write them, tap **REC** and play the same four, with SELECT three clicks right after each. **REC** again. In step mode, a step held and **K3** make a chord longer.

**The scale.** Ten of them: major, minor, Dorian, Phrygian, Lydian, Mixolydian, harmonic minor, two pentatonics and the blues. The first white key is `ROOT`, the next ones go up the scale in order. The black keys are silent. The keys with the first note glow at half light. The scale is one for S1 to S4; the drums keep their keys.

**The chord.** Each synth track has its own. `TRIAD`, `7TH`, `9TH`, `6TH` and `SUS4` are built from the notes of the scale, so they come out major or minor by themselves. `POWER`, `MINOR`, `MINOR 7` and `MINOR 9` keep one shape on any note.

**The voices.** `CHORDS`, `STRING MCH` and `CHIPTUNE` play the chord with one voice. Any other engine takes a voice a note, and the screen says when they are too few: `CHORD TRIAD, VOICES MONO`. **K4** adds them here. The arpeggiator takes all the notes of the chord, however many voices there are.

**The steps.** A step keeps what you heard. With a step held, `NOTE` goes along the scale and builds the chord again on each note.

## What changed under your fingers

- **ARP** has five pages on a synth track, and one more tap to come round. **OCT-** from `ARP` now opens `KEYS`, not `EUCLID`.
- Nothing else, until you turn `SCALE` or `CHORD`.

## Before you rely on it

- `ROOT`, `SCALE` and `CHORD` are settings of the FM-1, not of a pattern or a preset. A pattern already written does not change with them.
- The three engines with one voice take the nearest of their own eleven chords. They have no diminished chord and no major one with a minor seventh: there you hear something close.
- Notes that come in over MIDI play as they are, with no scale and no chord. The chords of your keys go out note by note; from those three engines, only the first note.
- On LIVE the white keys are scenes, groups and mutes. While a scale is on, no key plays notes there.

## What stays as it was

The sound, the engines, the demos, LIVE, songs, MIDI, Link and Bluetooth.

## Compatibility

- From 1.11.0 or older: patterns, songs, sounds, LIVE and settings stay.
- Back to 1.11.0, or to any version from 1.2: nothing is lost. The steps written with chords play the same. The keys go back to all their notes.
- Over Skiff, FMini-1 or another firmware: the package keeps the size they accept. Save your work with that firmware's own tools first. Terykons can write over it.

## Verification

Build **E2EE5736**. The image is 581,076 bytes of the 581,564 there is room for; the free SRAM is 5,672 bytes including the 4,096-byte reserve.

- The tests that need no FM-1 all pass, 127 of 127. With `SCALE` and `CHORD` off, the test scripts and the six demos give the same bits in the simulator as in 1.11.0.
- Every chord on every note in every scale was worked out and checked: 7,776 of them, on engines with a voice a note and on those with one.
- The scale and the chords stay after a power cycle in the simulator, and the settings load in 1.11.0 and back.
- The documentation's shortcuts were replayed in the simulator: 404 of 404 checks hold. So were the Academy's sixty lessons.

Not tried yet:

- **this version has not run on an FM-1**. Everything above comes from the simulator and the build;
- how the chords sound by ear: nobody has listened;
- a long session, and installing it over Skiff or FMini-1. Only the package's size was checked;
- what 1.10.0 left open about Bluetooth sound: other headphones, MIDI over Bluetooth at the same time, a phone or a router on the FM-1's Wi-Fi meanwhile.

[Install](https://gravkode.github.io/gravkode-fm1/install/) · [Manual, Quick Start and cheat sheet](https://gravkode.github.io/gravkode-fm1/en/docs/) · [Посібник українською](https://gravkode.github.io/gravkode-fm1/docs/) · [1.11.0](https://github.com/gravkode/gravkode-fm1/releases/tag/v1.11.0)
