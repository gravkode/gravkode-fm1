# Terykons 1.14.0: LIVE by holding one button

LIVE is made anew. Hold FX on any page, and the whole mix is under your hands; let go, and you are back on that page. Sounds now come sorted by kind, synth and drum tracks have shapes of their own, and the FM-1 no longer clicks when it is switched on.

## LIVE

| Hold FX and | What it does |
| --- | --- |
| white 1 to 8 | mutes S1 to S4, D1 to D4 |
| black 1 to 8 | solos the same tracks |
| white 9 to 12, held | `CUT 1` to `CUT 4`: four patterns of two bars that repeat, reverse and shift the sixteenths of the mix, more of them each time |
| white 13, 14, held | `LOOP 1/8` and `LOOP 1/16`, from the moment you press |
| white 15, held | `REVERSE`: every sixteenth backwards |
| white 16, held | `TAPE STOP`: the mix slows down and stands still after two beats |
| OCT- | the drums out |
| OCT+ | every track in, the solos off, the four knobs at rest |
| K1 | `CUT`: how finely the effects cut |
| K2 | `FILTER` on the whole mix: left takes the highs, right the lows |
| K3 | `SPACE`: more `HALL` and `ECHO` |
| K4 | `HEAT`: more `DRIVE` and `WARMTH` |

- A key, a knob or OCT pressed with FX held works at once, before the page is there.
- **FX + HOME** keeps LIVE open for both hands, and so does HOME + SEL. HOME leaves it.
- An effect goes on while its key is down, even with FX let go. The song runs on underneath, and is where it should be when the effect ends.
- The knobs go on working after you leave the page; the header says `LIVE` then.
- With a screen reader the FM-1 says what LIVE's keys and knobs do.

## Sounds by kind

- **Synth tracks are square, drum tracks round**: in the header, on the track's card and in SEQ's grid.
- **PRESET opens the list on the kind of the sound playing**: `BASS`, `LEAD`, `PAD`, `PLUCK`, `KEYS`, `SYNTH`, `FX`; on a drum track `KICK`, `SNARE`, `HAT`, `OPEN HAT`; and `MINE`, the sounds you saved. PRESET goes through one kind, OCT- and OCT+ change it. HOME + SEQ puts back the sound that was there.
- S1 to S4 are no longer offered the drum engines. A pattern or a sound saved with one there plays as before.

## Smaller things

- `LENGTH` goes step by step to 16, then straight to 32 and 64. Any other length: SEQ held and a white key.
- **No click at power-on.** Every release up to 1.13.0 had it. The sound chip's data line was raised a moment too early.

## What is gone

- LIVE's scenes A and B, `MORPH`, `MAP`, `BYPASS`, mute groups and ready sets. Your saved scenes stay in the settings, unread.
- `SHOW`, the picture that came while the music played by itself, and its knob on `SCREEN`. The new LIVE needed the room.

## Before you rely on it

- FX tapped still opens `HALL`, `TAPE`, `ECHO`, `MASTER`, `GLUE` and `EQ`, but when you let it go, not when you press it.
- `ECHO` is silent while an effect is held: the two share their memory.
- The effects and the filter are on the output and on USB 1–2. The separate tracks on USB 3–10 leave without them.
- Nothing you do with LIVE's effects and knobs is recorded into the pattern or saved. The mutes are the mixer's own, and SAVE keeps them.
- `SPACE` is heard on tracks that have some `SEND`, `HEAT` when `MIX` on the `MASTER` page is above 0.

## What stays as it was

The engines and their sounds, the demos, songs, MIDI, USB, Link and Bluetooth. With LIVE's knobs at rest and no effect held, the mix is the same to the last bit.

## Compatibility

- From 1.13.0 or older: patterns, songs, sounds and settings stay.
- Back to 1.13.0, or to any version from 1.2: nothing is lost, and the scenes saved there are back. The formats have not changed.
- Over Skiff, FMini-1 or another firmware: the package keeps the size they accept. Save your work with that firmware's own tools first. Terykons can write over it.

## Verification

Build **4F148112**. The image is 579,096 bytes of the 581,564 there is room for; the free SRAM is 7,264 bytes including the 4,096-byte reserve.

- The tests that need no FM-1 all pass, 126 of 126. Each effect is compared there with the untouched mix.
- The same code, before it had this number and before LIVE spoke to a screen reader, ran on one FM-1 on 31 December: LIVE came with FX held and went when it was let go, nothing crashed, and the click at power-on was gone.
- The documentation's shortcuts were replayed in the simulator: 394 of 394 checks hold. So were the Academy's sixty lessons.

Not tried yet:

- the numbered package itself on an FM-1;
- LIVE's effects by ear: they were measured in the simulator. How long its page takes to draw on the FM-1 was not measured either;
- a long session, and installing it over Skiff or FMini-1. Only the package's size was checked;
- what 1.10.0 left open about Bluetooth sound: other headphones, MIDI over Bluetooth at the same time, a phone or a router on the FM-1's Wi-Fi meanwhile.

[Install](https://gravkode.github.io/gravkode-fm1/install/) · [Manual, Quick Start and cheat sheet](https://gravkode.github.io/gravkode-fm1/en/docs/) · [Посібник українською](https://gravkode.github.io/gravkode-fm1/docs/) · [1.13.0](https://github.com/gravkode/gravkode-fm1/releases/tag/v1.13.0)
