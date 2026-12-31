# Terykons 1.15.0: record off the grid

Live recording always put a note on the nearest step. Now you choose: GLO's fourth knob is `QUANTIZE`, and at `OFF` a note stays where you played it.

## QUANTIZE

GLO, K4:

| | What a note recorded live does |
| --- | --- |
| `ON`, right, as it comes | goes straight on the nearest step, as before |
| `OFF`, left | is written on the nearest step and keeps your timing: how far from the step you played becomes its `MICRO`, up to half a 16th sooner or later |

- A chord takes the timing of its first note.
- To put one step back on the grid, turn `QUANTIZE` to `ON` and play that step again, or set its `MICRO` to 0: hold the step, then EDIT, and turn K1.
- SAVE keeps the setting with the others.

## Recording, put right

- **Notes from a MIDI keyboard land where you played them.** Until now their step was chosen when the FM-1 got round to writing them, and under a busy screen that could be a step or two late. Their place is now taken the moment they come.
- **A note recorded on a step that plays late sounds once.** On a step moved by `SWING` or a late `MICRO`, you could hear the note twice: from your key, and again from the step.

## What changes under your hands

K4 stays on GLO's first page. It used to go on to `MIDI` from there. Tap GLO, press OCT- or OCT+, or hold GLO and turn SELECT to change the page. On GLO's other pages K4 still turns them, from `MIDI` to `DEBUG`.

## Before you rely on it

- `MICRO` reaches half a 16th at any `SPEED`. On a track at 1/8 or slower the steps are longer than that, so a note from the middle between two steps is moved closer to one of them.
- A recorded `MICRO` takes a place among the pattern's 512 locks, one for each step off the grid. When there are none left, the note goes straight on its step and the screen says `LOCKS FULL`.
- The first step after PLAY cannot be early.
- The arpeggio's notes are not recorded, only the keys you hold.

## What stays as it was

The engines and their sounds, the effects, LIVE, songs, USB, Link and Bluetooth. The six demos play the same to the last bit as in 1.14.0.

## Compatibility

- From 1.14.0 or older: patterns, songs, sounds and settings stay, and `QUANTIZE` is at `ON`.
- Back to 1.14.0, or to any version from 1.2: nothing is lost. Steps recorded off the grid play there as you played them, and new notes go to the nearest step. The formats have not changed.
- Over Skiff, FMini-1 or another firmware: the package keeps the size they accept. Save your work with that firmware's own tools first. Terykons can write over it.

## Verification

Build **5477630B**. The image is 580,748 bytes of the 581,564 there is room for; the free SRAM is 7,008 bytes including the 4,096-byte reserve.

- The tests that need no FM-1 all pass, 127 of 127. One of them records notes at 170 moments with `QUANTIZE` at `OFF`, at three swings, at `SPEED` 1/8 and to an outside clock, and checks that they come back where they were played.
- A MIDI note sent while the simulator's screen was held up for 200 ms: placed as 1.14.0 did it, it went two steps late. It now goes to its own.
- The documentation's shortcuts were replayed in the simulator: 395 of 395 checks hold. So were the Academy's sixty lessons.
- The same code, before it had this number, started on one FM-1 on 31 December, and nothing crashed.

Not tried yet:

- the numbered package itself on an FM-1;
- recording with `QUANTIZE` at `OFF` on an FM-1, from its keys or from a MIDI keyboard. It was measured in the simulator;
- a long session, and installing it over Skiff or FMini-1. Only the package's size was checked;
- what 1.10.0 left open about Bluetooth sound: other headphones, MIDI over Bluetooth at the same time, a phone or a router on the FM-1's Wi-Fi meanwhile.

[Install](https://gravkode.github.io/gravkode-fm1/install/) · [Manual, Quick Start and cheat sheet](https://gravkode.github.io/gravkode-fm1/en/docs/) · [Посібник українською](https://gravkode.github.io/gravkode-fm1/docs/) · [1.14.0](https://github.com/gravkode/gravkode-fm1/releases/tag/v1.14.0)
