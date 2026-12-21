# Terykons 1.6.1 — fixes

A review of the whole firmware after 1.6.0. No new pages and no new knobs: what was there works as it should, and 5 KB more of the memory is free. Worth installing for everyone on 1.6.0 or earlier.

## Fixed

**Patterns and songs**

- Pasting a track, or doubling its length, with many parameter locks in the pattern could write past the locks' memory.
- In a chain, recording or turning a knob filled the free pattern places and stopped the chain. RELOAD works in a chain too.
- SPEED keeps its place in the bar after a paste, an UNDO and a RELOAD.
- A step with a sound of its own keeps it to its end when the next pattern comes in. A key held while recording over that change no longer changes the length of a step in the new pattern.
- The arpeggiator lets its notes go when HOLD is turned off with keys still down.
- The mixer's mutes are saved while a song plays.
- After a pattern is written from the computer, UNDO no longer puts an older one over it.

**MIDI**

- When the computer goes (the cable out, Bluetooth lost) with notes, the pedal or the bend held, they are let go.

**Sound**

- STRING MCH no longer goes silent with RESONANCE near 0.
- SPEECH: the last of Terykons' own words ends instead of droning on, and a short tap no longer cuts a word off.
- WAVETABLE at the very end of its knobs no longer reads past its waves.
- A drum's tail after STOP keeps the sound its step gave it.
- Changing VOICES lets go only that track's notes. Before, a voice could stay busy for good, and nothing was saved by itself from then on.

**Saving and the screen**

- Settings that can't be saved are tried again a minute later, not at every pass of the main loop. A LINK setting whose save failed is saved with the next change or SAVE.
- Long messages no longer run over the effect, the CPU meter and the level. LIVE's knob names go dark again after a turn.

**The site**

- The Wi-Fi page finds the FM-1 again by itself after LINK turns the cable's network on or off.

## Compatibility

Patterns, songs, presets and settings load as before, and going back to 1.6.0 is safe: nothing in what is stored has changed. Four of the five demos sound bit for bit as in 1.6.0; in ELECTRO the spoken words now end in silence.

## Verification

Stable build **332C7647** passed the build's checks with 13,216 bytes of free SRAM including the 6,144-byte reserve (8,128 in 1.6.0); the image is 566,368 bytes of the 597,948 the app has. The simulator passed 97 scripts, 16 of them new for these fixes, again under the address and undefined-behaviour sanitizers, with random songs, random Link sessions and random turns of the knobs besides; the Link and Wi-Fi tests, the companion's file test and 1,228 single/dual-core comparisons passed too.

On an FM-1 the five demos played with no dropouts, at the same load as 1.6.0. Every page opened while a demo played, with Bluetooth and LINK turned on and off, and the main stack kept 1,948 of its 6,144 bytes free.

Still not tested: Ableton Live itself, joining a router's Wi-Fi, a phone on the FM-1's own network, and the cable on Windows and Linux.

[Install](https://gravkode.github.io/gravkode-fm1/install/) · [Guide](https://gravkode.github.io/gravkode-fm1/manual/) · [Посібник](https://gravkode.github.io/gravkode-fm1/manual/uk/) · [1.6.0: Ableton Link](https://github.com/gravkode/gravkode-fm1/releases/tag/v1.6.0)
