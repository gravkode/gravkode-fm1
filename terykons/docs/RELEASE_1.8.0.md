# Terykons 1.8.0: more room for the sound

Nothing new to press in this one. The sound engine does the same work in less time, and there is free memory again for what comes next.

## Faster

Measured on an FM-1, 13 seconds of each factory demo, the ENV page on the screen:

| Demo | 1.7.0 | 1.8.0 |
| --- | --- | --- |
| TECHNO | 70.6 % | 64.0 % |
| AMBIENT | 58.8 % | 52.1 % |
| ELECTRO | 74.5 % | 68.5 % |
| HARD TECHNO | 76.6 % | 69.5 % |
| ACID TECHNO | 71.7 % | 66.9 % |
| DUB TECHNO | 68.9 % | 62.2 % |
| Mean | 70.2 % | 63.9 % |
| Mean, ten USB channels recorded | 72.7 % | 66.9 % |

The six demos sound the same: 90 seconds of each are equal to 1.7.0 bit for bit in the simulator.

- The busiest 20 KB of the sound code moved from the flash into RAM: the voices, the effect, the envelopes, the sequencer and the 6-OP FM.
- The app has 33 KB of its part of the flash free (10 before), and 9.7 KB of RAM besides the reserve (0.4 before).

## Changed

- **`STRING`, `SPEECH` and `PARTICLE` sound on two voices at once**, over all the synth tracks together; it was four. These three need three times the memory of the other engines. A third note takes the place of an earlier one: a released one first, then the oldest held. If three begin at the same moment, the first two sound. `GLO` > `VOICES` turned past 2 on such a track says so. No factory pattern and no pack from the site plays more than two of them at once.
- The factory music is no longer inside the app. The installer writes it beside it, in the same update. If an update is cut off at its very end, `DEMOS` says `NOT HERE: INSTALL AGAIN`; everything else works, and installing once more brings the music.

## Compatibility

Patterns, songs, sounds, LIVE and settings load as before, and an update changes none of your patterns. Going back to 1.7.0 loses nothing.

## Verification

Build **463B6375**. The image is 564,116 bytes of the 597,948 the app has; 13,792 bytes of SRAM are free including the 4,096-byte reserve. The simulator passed 122 scripts, 381 checks of the control map and the Academy's 60 lessons.

On an FM-1: the six demos, alone and with ten USB channels recorded, no audio lost and no voice dropped; chords on `STRING` with four voices given to the track, two sounding, alone and over AMBIENT; UNDO after a cleared track; the demos loaded from their new place, equal byte for byte. The update from 1.7.0 was made with the code of the site's install page: 19 seconds, and the patterns and the song stayed as they were. With the factory music spoiled on purpose `DEMOS` said so, and the next update put it right.

Still not tested: pressing `SAVE` while the FM-1 plays, joining a router's Wi-Fi, a phone on the FM-1's own network, and the cable on Windows and Linux. Ableton Link and Bluetooth MIDI were not tried again on an FM-1 with this version; the simulator's tests of both pass.

[Install](https://gravkode.github.io/gravkode-fm1/install/) · [Manual, Quick Start and cheat sheet](https://gravkode.github.io/gravkode-fm1/en/docs/) · [Academy](https://gravkode.github.io/gravkode-fm1/en/academy/) · [Packs](https://gravkode.github.io/gravkode-fm1/en/packs/) · [Посібник українською](https://gravkode.github.io/gravkode-fm1/docs/) · [1.7.0](https://github.com/gravkode/gravkode-fm1/releases/tag/v1.7.0)
