# Terykons 1.11.0: Euclidean rhythms and flams

Two new ways to a rhythm. **EUCLID** spreads hits evenly over a track, 3 over 8 or 5 over 16. **FLAM** puts a soft hit just before the loud one.

## EUCLID

1. Pick a track and tap **ARP** until **EUCLID** is lit: the fourth page on a synth, the second on a drum.
2. Turn **K1**, `HITS`: how many hits. **K2**, `STEPS`: over how many steps, up to the track's length.
3. **K3**, `ROTATE`, moves the figure later. **K4**, `ACCENT`, makes every hit but the first of the round softer.

A synth track keeps its notes: each hit takes the next one, in the order they were. An empty track gets the chord you played last.

What it writes are ordinary steps, to move, lock and erase by hand. A step that falls silent loses its locks. `HITS` 0 or **HOME + SEQ** brings the track back as it was.

## FLAM

Hold a step, hold **EDIT** too, and turn **K2** one click right: `RATCHET FLAM`. The step is played at its own strength, and 25 ms before it comes a hit half as strong, at any tempo.

- There is no soft hit on the first step after PLAY, nor on the first step of a pattern that has just come in: nothing was playing before them.
- With the arpeggiator on, a flam does nothing, as the other ratchets.

## What changed under your fingers

- `FLAM` stands between `OFF` and `X2`, so every other `RATCHET` value is one click further than before. Steps you saved keep theirs.
- On a drum track **OCT-** and **OCT+** now turn `RANDOM` and `EUCLID` while one of them is open. The octave there is **EDIT** held with OCT-/OCT+, as on every page with others beside it.

## What stays as it was

The sound, the engines, LIVE, songs, MIDI, Link and Bluetooth.

The manual's Quick Start had a mistake, in every version with the PDF: it told you to hold four hats together and turn their velocity down. `VELOCITY` and `DURATION` change one step, the one pressed last. The text now takes them one at a time.

## Compatibility

- From 1.10.0 or older: patterns, songs, sounds, LIVE and settings stay.
- Back to 1.10.0, or to any version from 1.2: nothing is lost. A step with `FLAM` plays there as one hit. What `EUCLID` wrote plays the same.
- Over Skiff, FMini-1 or another firmware: the package keeps the size they accept. Save your work with that firmware's own tools first. Terykons can write over it.

## Verification

Build **32FF196C**. The image is 577,072 bytes of the 581,564 there is room for; the free SRAM is 5,832 bytes including the 4,096-byte reserve.

- The tests that need no FM-1 all pass, 126 of 126. In the simulator the demos and the engines give the same bits as in 1.10.0.
- The package keeps the ordinary size, the one Skiff and FMini-1 accept.
- The documentation's shortcuts were replayed in the simulator: 395 of 395 checks hold. So were the Academy's sixty lessons.

On an FM-1 (the same code, before it got its version number):

- A flam on the snare, recorded over USB: the soft hit comes 24.9 to 25.9 ms before the loud one.
- EUCLID, 5 over 8 with `ACCENT` 50 %: the hits fall where they should, at velocities 100 and 60, and HOME + SEQ brings the track back.
- The six factory patterns: the processor at 50 to 73 % on average, no overloads and no gaps in the sound.
- SPEECH, whose words moved to another place in the flash, says the same as in the simulator.

Not tried yet:

- how a flam and the new rhythms sound by ear: nobody has reported;
- a long session: the runs were minutes, not hours;
- installing it over Skiff or FMini-1. Only the package's size was checked;
- what 1.10.0 left open about Bluetooth sound: other headphones, MIDI over Bluetooth at the same time, a phone or a router on the FM-1's Wi-Fi meanwhile.

[Install](https://gravkode.github.io/gravkode-fm1/install/) · [Manual, Quick Start and cheat sheet](https://gravkode.github.io/gravkode-fm1/en/docs/) · [Посібник українською](https://gravkode.github.io/gravkode-fm1/docs/) · [1.10.0](https://github.com/gravkode/gravkode-fm1/releases/tag/v1.10.0)
