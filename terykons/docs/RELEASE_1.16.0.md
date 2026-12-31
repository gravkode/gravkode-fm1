# Terykons 1.16.0: bugs fixed, memory freed

The whole code has been gone through: what was wrong is put right, what was dead is gone, and there is room again for the next versions. No new pages and no new knobs.

## Put right

**Playing**

- **The arpeggio after a pause.** With the song stopped, the arpeggiator's clock went on while you held nothing, and the next key played every note of the pause at once: about 40 after five seconds. It now starts from its first note.
- **WAVETABLE.** When it lost its place in memory to `STRING`, `SPEECH` or `PARTICLE`, most of its table of waves was left behind. In the simulator that stopped the firmware.
- **Pressure.** A MIDI note began with the last pressure of the same pitch, its filter already open.
- **A rare stuck note.** It took the arpeggiator turned on over a held key and the same pitch pressed on another key.
- **MIDI OUT.** With a key held while its track's `CHANNEL` was turned, letting it go could go unsaid on the old channel.

**Recording and patterns**

- **SEQ held to erase** takes every step it passes. While the screen was busy with a heavy pattern, some steps stayed.
- **HOME + SEQ** brings back what a held SEQ erased in a pattern that came in meanwhile.
- A pattern changed while it is being saved is saved again, whole.
- `RANDOM` and `EUCLID`, turned just as another pattern comes in, leave that one alone.

**An outside clock**

- A master that jumps while it plays sends STOP and START together. The FM-1 stopped; it now plays on from its first step.
- After a stop the tempo is right from the first beat. A clock at 120 could show as 80 or 107 at first.
- CONTINUE on the `SONG` page starts the row you chose, as START and PLAY do.

**Files from a computer**

- A pattern sent while the same one is waiting to come in: PLAY plays the new one.

**The screen**

- The panel's calibration (OCT- and OCT+ held at power-on) shows its buttons' names whole. Since 1.13 most of their letters were missing.
- The track's card no longer covers the list of sounds for a step.
- The clouds no longer leap when the tempo changes, and the tempo at the top no longer flickers as a pattern comes in.

## What changes under your hands

`SEL`, `GLO` or `ARP` held together with another button does only what that button does. Until now letting it go counted as a tap too: SEL + OCT+ changed the octave and then opened the mixer.

## Room

| | 1.15.0 | 1.16.0 |
| --- | --- | --- |
| The image, of 581,564 bytes | 580,748 | 551,036 |
| Free for the next versions | 816 | 30,528 |
| Free SRAM, the 4,096-byte reserve included | 7,008 | 13,264 |

Most of it comes from `SPEECH`: all six banks of its words now lie in the flash beside the image. The package writes them there in the same update. If an update was cut off and a bank is missing, SPEECH says vowels in its place and the FM-1 asks to be installed again.

## What stays as it was

The engines, the effects, LIVE, songs, USB, Link and Bluetooth. Every test recording was compared with 1.15.0's. Four of 114 differ. One is the arpeggio's, by the fix above. The other three have slides between locks, the demos among them, and differ by at most 7 steps of the 32,768 in 16-bit sound.

## Compatibility

- From 1.15.0 or older: patterns, songs, sounds and settings stay.
- Back to 1.15.0: nothing is lost. The formats have not changed.
- Over Skiff, FMini-1 or another firmware: the package keeps the size they accept. Save your work with that firmware's own tools first. Terykons can write over it.

## Verification

Build **4E9093E0**. The image is 551,036 bytes of the 581,564 there is room for; the free SRAM is 13,264 bytes including the 4,096-byte reserve.

- The tests that need no FM-1 all pass, 138 of 138. The simulator's 121 scripts ran again under the address and undefined-behaviour sanitizers, and so did random turns, keys and MIDI messages: no fault. Another 1,740 random scripts of notes left none on that should have ended.
- All 261 test pictures of the screen are the same as 1.15.0's, dot for dot.
- Flash images of fourteen versions, from 0.45 to 1.15.0, open with everything in them.
- The documentation's shortcuts were replayed in the simulator: 395 of 395 checks hold. So were the Academy's sixty lessons.
- The same code, before it had this number, ran for about three minutes on one FM-1 on 31 December, its sound recorded over USB. Two patterns played at 68 % load on average, 88 % at the peak, with no dropouts. `WAVETABLE` sounded on while `STRING`, `SPEECH` and `PARTICLE` took its place, SPEECH's banks and the four drum tracks sounded, erasing, HOME + SEQ and the arpeggio after a pause worked, and nothing crashed.

Not tried yet:

- the numbered package itself on an FM-1;
- Bluetooth, Wi-Fi and Link on an FM-1 with this version;
- erasing over a pattern change on an FM-1. It was checked in the simulator;
- whether the WAVETABLE fault stopped a real FM-1 as it did the simulator;
- a long session, and installing it over Skiff or FMini-1. Only the package's size was checked.

One thing is known and left: if a file from the computer breaks off half way and a MIDI START comes within three seconds, the old pattern plays one round before the song's row.

[Install](https://gravkode.github.io/gravkode-fm1/install/) · [Manual, Quick Start and cheat sheet](https://gravkode.github.io/gravkode-fm1/en/docs/) · [Посібник українською](https://gravkode.github.io/gravkode-fm1/docs/) · [1.15.0](https://github.com/gravkode/gravkode-fm1/releases/tag/v1.15.0)
