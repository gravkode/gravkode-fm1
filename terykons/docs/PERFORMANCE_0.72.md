# Terykons 0.72.0: sound and hardware measurements

The 0.71 work (voice choice, joins, easing, queued patterns) is measured in [PERFORMANCE_0.71.md](PERFORMANCE_0.71.md).
Everything here was measured on the development FM-1 (360 MHz, both cores, 44.1 kHz ten-channel USB recording) with
0.71.0-test builds of the 0.72 code, and in the simulator.

## At zero, nothing changes

With CHARACTER, SUB, UNISON and the filter models at 0 or OFF, eight patterns were rendered in the simulator and
recorded on all ten USB channels. They match the build before these features byte for byte. These controls also
cost nothing at 0, because their code does not run.

## CHARACTER and SUB

- **CPU:** one voice with CHARACTER and SUB on costs 0.4 to 1.2 % of an audio block. Their loops run from SRAM, one per
  TYPE and WAVE, and the square sub only works out its edges where they fall. Six patterns with all four synth tracks
  at full load ran the same with them on as with them off.
- **Loudness under DRIVE:** each synth track's level into DRIVE is measured as it plays (about 200 ms, a random one
  chunk in four). DRIVE's curve then gets the makeup that brings it back to that level.
  - In the simulator, nine engines stayed within 0.3 dB as DRIVE turned.
  - On the FM-1, a bass sound at DIRTY 100 went from 4.1 dB down to 0.2 dB up.
  - STRING plays about 1.5 dB softer, because DRIVE holds up its decay.

## UNISON

- **CPU:** a stack of four voices costs what a four-note chord does: 52 % average on S1's TERRAIN sound, with no
  overloads and no lost audio buffers.
- **Loudness:** each voice plays at 1/√n. Held notes on five engines (WAVESHAPE, FM 2-OP, ADDITIVE, WAVETABLE, SWARM)
  in the simulator, and on the FM-1, stayed within about 0.5 dB of a single voice. A note's first 0.1 s varies by a
  few dB, because the voices meet in a different phase each time.
- **Stereo:** at SPREAD 100 the side signal, against the mid signal, went from -34 dB to -1 to -3 dB.

## Filter models

Four voices, S1's TERRAIN bass, cutoff 1.2 kHz, RESONANCE 60, on the FM-1:

| TYPE | CPU average | Synth time, both cores (µs a block) | Level against LP |
| --- | --- | --- | --- |
| LP | 50 % | 3,326 | |
| LADDER | 52 % | 3,510 | -1.4 dB |
| ACID | 52 % | 3,496 | -2.4 dB |
| DIRTY | 51 % | 3,333 | -3.6 dB (before its 1.2 dB makeup) |

In the simulator, five engines (WAVESHAPE, ANALOG, PHASE DIST, CHORDS, NOISE) were held at cutoff 440 Hz and
RESONANCE 0, 50, 85 and 100:

- At RESONANCE 0, each model plays within about 1 dB of the LP. CHORDS is the exception: it has more sound above the
  cutoff, which the steeper models take away.
- With resonance, LADDER and ACID mostly stay within 0 to -5 dB, and DIRTY within +1 to -4 dB.
- The LP grows louder with resonance as its peak meets a harmonic.

The models' code runs from SRAM: 1.3 KB more of it. That leaves 9,280 bytes of SRAM free, including the 8,192-byte
reserve.

## Reproduction

- Run the simulator scripts, including `unison.txt` and `flt_models.txt`.
- Run `tests/run_dual_core_test.py`. It makes 1,228 single- and dual-core comparisons, 12 of them for UNISON and 12
  for the filter models.
- On the FM-1, measure with GLO's DEBUG page and `tools/grav_debug.py`.
