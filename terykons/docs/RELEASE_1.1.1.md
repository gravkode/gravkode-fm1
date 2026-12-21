# Terykons 1.1.1 — two fixes

## A LIVE scene keeps its values

A scene now holds the controls that differ between A and B until you bypass or reset LIVE. In 1.1.0 it kept only the distance from the values under it. A pattern with an effect of its own, a preset or a turned fader therefore shifted the scene, until the next turn of K1.

With a scene on, a fader of a control it holds is kept but not heard. Press **3** to bypass LIVE and hear it.

## Saving no longer interrupts USB audio

Terykons saves its settings by itself when stopped, and a pattern as you leave it. While a computer played or recorded through the FM-1, such a save could cut its sound for up to half a second. The flash is now written in short steps between the USB packets.

This corrects the 1.0 manual: the FM-1 itself was held for 17 ms, not half a second. The rest was the computer recovering its stream after the packets it had missed.

If the sound takes nearly all of the processor while you change patterns, a save may still lose a few packets.

## Compatibility

Patterns, presets and settings are saved as in 1.1.0. The new saving takes 2.9 KB of RAM.

## Verification

Stable build **C719E2E0** passed the stack checks with 29,856 bytes of free SRAM including the 8,192-byte reserve. The simulator passed 71 scripts, also under the address and undefined-behaviour sanitizers, and 1,228 single/dual-core comparisons. With LIVE off the sound matches 1.0.0 byte for byte. The base suite passed all 208 checks, among them a new model of the flash steps between USB packets.

On an FM-1, a Mac recorded ten channels and played two while changed patterns were left and saved, 25 times in four minutes: no packet was lost. In 1.1.0 the Mac's recording broke off at every one. A further run at nearly full processor load lost one packet in two and a half minutes. A LIVE scene kept a track's level with its fader pulled from 100 to 16.

[Install](https://gravkode.github.io/gravkode-fm1/install/) · [LIVE guide](https://gravkode.github.io/gravkode-fm1/manual/#live) · [Посібник](https://gravkode.github.io/gravkode-fm1/manual/uk/#live)
