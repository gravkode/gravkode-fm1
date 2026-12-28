# Terykons 1.10.0: the sound to Bluetooth headphones

The whole mix now goes to Bluetooth headphones or a speaker. It comes 0.15 to 0.3 s late, so it is for listening: playing the keys by it does not work.

## How to use it

1. Put the headphones in pairing mode.
2. Tap **GLO** until **BT AUDIO** is lit, the page after BT. Turn **K1** right: `SEARCHING`.
3. Pick yours with **K2** and turn **K3** right: `CONNECTING`, a few seconds later `PLAYS`.

Next time K1 is enough: `ON` calls the last device. The FM-1 remembers four. K3 left disconnects; left twice on one that is not connected forgets it.

## What to expect

- While it plays, the FM-1's own speaker and headphone jack are silent. MASTER sets the volume, as always.
- BT AUDIO is off after every power-on, so the FM-1 never starts silent.
- It takes about a tenth of the processor.
- ECHO lends it memory. While it is on, a `1/2` is halved under 146 BPM; normally that is under 108. After it is turned off, and until the FM-1 is switched off, under 114.
- One pair of headphones or one speaker at a time. There is no microphone and no sound in over Bluetooth.

## What stays as it was

The sound, the engines, the patterns and MIDI over Bluetooth, on its own page, BT. In GLO, LINK, SCREEN, DEMOS and DEBUG each moved one page on: there are nine pages now.

## Compatibility

- From 1.9.1 or older: patterns, songs, sounds, LIVE and settings stay.
- Back to 1.9.1: nothing is lost. It does not read the remembered headphones.
- Over Skiff, FMini-1 or another firmware: the package keeps the size they accept. Save your work with that firmware's own tools first. Terykons can write over it.

## Verification

Build **789B4ED8**. The image is 579,844 bytes of the 581,564 there is room for; the free SRAM is 5,832 bytes including the 4,096-byte reserve.

- The tests that need no FM-1 all pass, 125 of 125, and so do fm1-base's own Bluetooth tests. The render on two cores gives the same bits as on one, the encoder included.
- The package keeps the ordinary size, the one Skiff and FMini-1 accept.

On an FM-1 with one pair of headphones, Redmi Buds 6 Active (the same code, before it got its version number):

- The headphones are found, connect, are remembered and called back within 2 seconds. The FM-1 reports that it streams to them.
- Six factory patterns with the sound going to the headphones: the processor at 72 % on average, from 58 to 78 by the pattern. Without it: about 62.
- Three of the heaviest for 48 seconds: no overloads.
- With the FM-1's own Wi-Fi network on as well: 79 to 82 % on three patterns, no overloads in 42 seconds. A single peak over 100 % came outside the measured stretches.

Not tried yet:

- how it sounds by ear: nobody has reported on clicks or gaps. The delay of 0.15 to 0.3 s is fm1-base's figure, not measured here;
- other headphones and speakers. A contributor of fm1-base reports the same Bluetooth code playing on a JBL Flip 6, in another firmware;
- MIDI over Bluetooth at the same time as the sound;
- a phone or a computer joined to the FM-1's Wi-Fi, a router, or a Link partner while the sound plays;
- recording over USB while the sound plays: the code keeps it going, nobody has measured it;
- a long session: the runs were minutes, not hours.

## Thanks

Bluetooth audio comes from fm1-base and Optimist: Henri David wrote the radio side, Charles Vestal the agreement with each device, curist a faster encoder, Thomas Jansson its place in the render on two cores. The SBC encoder is from the Android Open Source Project (Broadcom, Apache-2.0).

[Install](https://gravkode.github.io/gravkode-fm1/install/) · [Manual, Quick Start and cheat sheet](https://gravkode.github.io/gravkode-fm1/en/docs/) · [Посібник українською](https://gravkode.github.io/gravkode-fm1/docs/) · [1.9.1](https://github.com/gravkode/gravkode-fm1/releases/tag/v1.9.1)
