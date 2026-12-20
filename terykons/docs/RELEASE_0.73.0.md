# Terykons 0.73.0

## Sound

- **Cleaner DRIVE.** CHARACTER's DRIVE (EDIT, after FLT MOD) now works its curve at twice the sample rate. What the curve makes above the highest pitch the FM-1 can play is filtered away before it can fold back as tones that are not in the note. High notes driven hard keep their harmonics without the digital grit. On WAVESHAPE at C5 with DRIVE at 100, those tones drop from -22 dB to -40 dB with WARM, and from -17 dB to -40 dB with DIRTY. DIRTY's hard clip also smooths its corners between samples.
- **Cleaner MASTER.** MASTER's DRIVE (FX, the fourth page) works the same way, and the dry part of its MIX goes through the same filters, so blending makes no comb.
- **The same level.** DRIVE still keeps the sound's loudness, within 0.1 dB of 0.72. A driven sound's peaks are no higher than the undriven sound's. Turning DRIVE or MIX on, off or across makes no click.
- **The rest is unchanged.** With DRIVE at 0, the sound is exactly 0.72's: eight demo patterns render the same on all ten USB channels, byte for byte. The engines keep their levels.

## Compatibility

- Patterns, sounds and settings are unchanged from 0.72, and 0.72 reads everything 0.73 saves.
- A sound with DRIVE sounds a little cleaner on high notes. Its level does not change.
- Back up patterns and settings before installing.

## Performance

These figures come from the FM-1 at 360 MHz with both cores, on four voices of the W UDACHNE preset:

- With DRIVE at 0, the load is 0.72's: 53 % on the test chord.
- A voice with DRIVE costs about 2.7 % of an audio block, against about 0.3 % in 0.72. Four voices at DRIVE 100 run at 61 %, against 52 %.
- MASTER's DRIVE costs about 6 % of a block, against about 2.4 %.
- SRAM: 8,432 bytes free, including the 8,192-byte reserve.

[Web installer](https://gravkode.github.io/gravkode-fm1/install/) · [Manual](https://gravkode.github.io/gravkode-fm1/manual/) · [Sound and hardware measurements](https://github.com/gravkode/gravkode-fm1/blob/v0.73.0/terykons/docs/PERFORMANCE_0.73.md)

Stable build **CDA26FF4** passed 65 simulator scripts and 1,228 dual-core comparisons. The hardware measurements use test builds of the same code (0.73.0-test). Both use the same device identity.
