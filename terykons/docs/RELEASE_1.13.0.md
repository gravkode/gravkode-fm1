# Terykons 1.13.0: which track you are on, and how to start over

Two things about working with eight tracks. The screen now shows the selected track large, on every page. And a track, or a whole pattern, is back to nothing in one gesture, the sound included if you want.

## The track

- **Its name stands at the top left of every page**: `S2`, black on a filled square, its engine beside it. Only a frame is left when the track is silent: muted, or another one is soloed.
- **Turn SELECT, and its card fills the screen.** The eight tracks in a row, the selected one filled, a mark under those that have steps. Below, the name as large as the screen allows, the engine with its icon, the preset, the voices and the steps. While the music plays, the track's share of the processor too. A moment later the page is back.
- HOME's bottom line says `S2` where it said `TRK 02`.

## Starting over

| Hold | Then REC | What goes |
| --- | --- | --- |
| **SEQ** | a press | the selected track's steps and automation (its locks) |
| **SEQ** | kept down for a second | its sound too: engine, knobs, filter, envelopes, LFO, `LENGTH`, `SWING`, `SPEED`, chord and voices, all as on a new FM-1 |
| **HOME** | a press | the steps and automation of all eight tracks of this pattern |
| **HOME** | kept down for a second | the eight sounds and the mixer too |

The screen ticks what is gone, and a bar fills until the sound goes. Let REC go before that, and the sound stays.

**HOME + SEQ** brings all of it back, the sound included. Once more, and it is cleared again.

## What changed under your fingers

- **HOME + REC no longer asks.** The first press clears the pattern. It used to say `REC AGAIN` and wait. HOME + SEQ brings it back.
- REC kept down with SEQ or HOME held does more than a press. A press shorter than a fifth of a second does not even start the bar.
- Pasting and going back to the saved version ask as before.

## Before you rely on it

- The sounds belong to the song, and all patterns share them. Clearing a pattern with its sounds changes them in every pattern that has none of its own. If this pattern has its own `SOUND` or `MIXER`, only its own change.
- Undo is one step. A second thing done after the clear, another clear for instance, takes its place. After a change to another pattern, HOME + SEQ still brings back the sound, but the steps stay gone.
- Undo does not outlive the power. A pattern cleared and then saved with SAVE is cleared.

## What stays as it was

The sound, the engines, the demos, LIVE, songs, MIDI, USB, Link and Bluetooth.

## Compatibility

- From 1.12.0 or older: patterns, songs, sounds, LIVE and settings stay.
- Back to 1.12.0, or to any version from 1.2: nothing is lost. The formats have not changed.
- Over Skiff, FMini-1 or another firmware: the package keeps the size they accept. Save your work with that firmware's own tools first. Terykons can write over it.

## Verification

Build **9D96585C**. The image is 579,968 bytes of the 581,564 there is room for; the free SRAM is 5,672 bytes including the 4,096-byte reserve.

- The tests that need no FM-1 all pass, 128 of 128.
- The same code, before it had this number, ran on one FM-1 on 31 December. A press, the hold, undo and redo were tried there on a synth track, a drum track and a whole pattern, stopped and playing. The heaviest block took 85 % of its time before and after, with no overload and no crash.
- The documentation's shortcuts were replayed in the simulator: 406 of 406 checks hold. So were the Academy's sixty lessons.

Not tried yet:

- the numbered package itself on an FM-1;
- a long session, and installing it over Skiff or FMini-1. Only the package's size was checked;
- what 1.10.0 left open about Bluetooth sound: other headphones, MIDI over Bluetooth at the same time, a phone or a router on the FM-1's Wi-Fi meanwhile.

[Install](https://gravkode.github.io/gravkode-fm1/install/) · [Manual, Quick Start and cheat sheet](https://gravkode.github.io/gravkode-fm1/en/docs/) · [Посібник українською](https://gravkode.github.io/gravkode-fm1/docs/) · [1.12.0](https://github.com/gravkode/gravkode-fm1/releases/tag/v1.12.0)
