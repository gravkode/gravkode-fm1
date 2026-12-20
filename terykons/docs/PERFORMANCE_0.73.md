# Terykons 0.73.0: sound and hardware measurements

The 0.72 work (CHARACTER, SUB, UNISON, filter models) is measured in [PERFORMANCE_0.72.md](PERFORMANCE_0.72.md).
Everything here was measured on the development FM-1 (360 MHz, both cores) with 0.73.0-test builds, against the
released 0.72.0 on the same FM-1, and in the simulator.

## DRIVE at twice the rate

CHARACTER's DRIVE and MASTER's DRIVE work their curves at 88.2 kHz. The sound goes up through a half-band filter
(Laurent de Soras' polyphase IIR, 4 coefficients, flat to 20 kHz, about two samples' delay), through the curve, and
down through the same filter. DIRTY's hard clip also takes its antiderivative's slope between samples (first-order
ADAA). The dry part of MASTER's MIX goes through the same filters, so blending makes no comb. Turning DRIVE on or off
crosses from the dry sound over one chunk (24 samples).

### Aliasing

The share of the sound that is not on the note's harmonics, in the simulator, at the engine's defaults and DRIVE 100:

| Sound | C4: 0.72 → 0.73 | C5 | C6 |
| --- | --- | --- | --- |
| WAVESHAPE, WARM | -28.7 → -47.8 dB | -22.1 → -40.4 dB | -20.0 → -38.6 dB |
| WAVESHAPE, TUBE | -28.6 → -46.9 dB | -22.0 → -41.2 dB | -20.2 → -39.7 dB |
| WAVESHAPE, TAPE | -37.3 → -50.1 dB | -28.3 → -46.8 dB | -25.9 → -42.7 dB |
| WAVESHAPE, DIRTY | -21.4 → -44.4 dB | -16.9 → -40.2 dB | -15.5 → -39.2 dB |
| ANALOG, WARM | -28.0 → -33.0 dB | -25.2 → -32.9 dB | -22.9 → -34.3 dB |
| ANALOG, DIRTY | -24.5 → -33.0 dB | -21.8 → -32.6 dB | -19.2 → -34.3 dB |
| MASTER DRIVE 100, MIX 100, on WAVESHAPE | | -40.5 → -50.2 dB | -36.6 → -44.0 dB |

ANALOG stops near -33 dB because its own detuned oscillators are not on the harmonics either.

A filter with 2 coefficients cost about 30 % less of DRIVE's time, but left about 10 dB more (WAVESHAPE at C5: WARM
-29.9 dB, DIRTY -31.8 dB).

### Level and transitions

- **Loudness:** with DRIVE on, the RMS stayed within 0.1 dB of 0.72's on WAVESHAPE, ANALOG and WAVETABLE, at C2, C4 and
  C6, for all four TYPEs.
- **Peaks:** a driven sound's peaks are no higher than the undriven sound's. They no longer sit flat at the clip,
  because the filters smooth the corners, so they are 2 to 3 dB higher than 0.72's at C4 and the same at C2.
- **Clicks:** turning DRIVE on, off, or from one amount to another raised the sound above 14 kHz by at most 0.6 dB
  around the change, the same as 0.72. MASTER's DRIVE and MIX behave the same way.
- **A/B set:** held notes (C4, C5, C6) at DRIVE 100 were rendered by 0.72's and 0.73's engines. The two halves were
  brought to the same K-weighted loudness, and they already matched to 0.1 dB.

### CPU

Four voices on S1 (a four-note chord on the W UDACHNE preset: TERRAIN, HALL and ECHO on, MASTER DRIVE 52, WARMTH 79,
MIX 25), average load of an audio block:

| Setting | 0.72.0 | 0.73.0 |
| --- | --- | --- |
| CHARACTER DRIVE 0 | 53 % | 53 % |
| The same, MASTER MIX 0 | 48 % | 48 % |
| CHARACTER DRIVE 100, WARM | 52 % | 60 to 61 % |
| CHARACTER DRIVE 100, DIRTY | 52 % | 61 % |

- **A driven voice:** about 157 µs of a 5,804 µs block on top of the voice, against about 20 µs in 0.72.
- **MASTER's DRIVE:** about 370 µs a block, against about 140 µs. Its controls glide one chunk at a time, and its gains
  are worked out at the chunk's ends, straight in between. Worked out for every sample, they had cost as much as the
  curve itself.
- **Peak:** 3.75 ms of the 5.80 ms block, with no overloads and no lost buffers.
- **SRAM:** the filters' code and states take 848 bytes more of it (they run from SRAM). That leaves 8,432 bytes free,
  including the 8,192-byte reserve. The interrupt stack's worst case is 6,100 bytes of 7,936.

## Engine loudness

All 21 melodic engines were measured at their defaults (TIMBRE 65, MORPH 50, HARMONICS 75, velocity 100). The value is
their K-weighted loudness (ITU-R BS.1770's filter) while held, averaged over C3, C4 and C5, against the engines'
median:

- **Within 2 dB:** WAVESHAPE, GRAIN, ADDITIVE, WAVETABLE, CHORDS, SWARM, STRING, VA VCF, 6-OP FM 1, TERRAIN,
  STRING MCH, CHIPTUNE, and MODAL on average.
- **Louder:** FM 2-OP by 4.0 dB and PHASE DIST by 2.2 dB. Both are bright at these defaults.
- **Softer:** ANALOG by 2.9 dB, NOISE by 2.6 dB, 6-OP FM 3 by 4.6 dB, and PARTICLE by 9.4 dB (a sparse texture).
- **By pitch:** MODAL and STRING grow louder with the note, by about 13 dB and 10 dB from C3 to C5. That is their
  models, not their level.
- **Not measured this way:** SPEECH, and 6-OP FM 2's patch at these defaults, depend on the word or the patch's own
  envelope.

The engines' levels are unchanged. Each engine's level is still its RMS brought to the others' at these defaults
(dsp/grav_plaits.cpp). A trim would change every saved sound's loudness on that engine.

## At zero, nothing changes

With DRIVE and MASTER's DRIVE at 0, eight demo patterns rendered in the simulator match 0.72's byte for byte on all ten
USB channels.

## Reproduction

- Run the simulator scripts, including `character.txt`. Its DRIVE 100 peak check allows the filters' corners.
- Run `tests/run_dual_core_test.py`. It makes 1,228 single- and dual-core comparisons.
- On the FM-1, measure with GLO's DEBUG page and `tools/grav_debug.py`.
