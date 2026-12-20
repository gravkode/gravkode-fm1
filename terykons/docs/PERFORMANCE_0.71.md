# Terykons 0.71.0-test

## Playing and automation

- Polyphonic tracks keep the existing same-note, free-voice and oldest-held rules.
  Among releasing voices, the lowest envelope level multiplied by velocity wins.
  Age breaks ties. This estimates loudness without an extra audio analysis pass.
- A sounding synth joins the previous sample to the new waveform with a
  48-sample smoothstep (1.09 ms) on a strike, manual preset replacement
  or engine change. Starts from sleep and drum tracks bypass the join.
- Base cutoff and resonance ease while the synth rings. A fresh strike, a
  step sound or automation of the corresponding control bypasses the easing.
  LFO and envelope modulation follow the base value. MASTER DRIVE already
  smooths at sample rate, so its response is unchanged.
- A queued pattern's effect controls, delay tempo and sidechain settings take
  effect on its first step on the 24-sample event grid. The header shows
  the queued number below the current one. Existing files need no conversion.

## Reproduction

Run the simulator scripts including playability.txt. Compile tests/voice_choice.c
as shown in its first line. Run tests/run_seq_test.py, tests/run_dual_core_test.py
and `python3 tests/transitions.py OLD_HOST NEW_HOST` from terykons with 0.70 and
0.71 host executables.

On the FM bass example the largest neighboring sample differences in the
first 48 samples after a pitch change went from 546, 420 and 325 to 60, 45
and 33 in the 16-bit USB stem. Retriggering the same pitch went from 543,
417 and 322 to 49, 37 and 25. The test also changes preset and engine.
All twelve cases rejoin the reference signal after 48 samples. This tests
discontinuities in these examples only.

All 64 simulator scenarios and 1,188 single/dual-core comparisons passed.
After the DSP optimizations, ten-channel host renders of the four factory
demos at DRIVE 0, 35 and 100 still matched the first 0.71 build byte for byte.

## Development FM-1

Both cores active, 360 MHz setting, 44.1 kHz ten-channel USB recording.
Slots 2 and 4 have local edits. For the live test play slot 1, queue 2,
turn K1 on ENV by one detent and back eight times, then queue 3.
Read the UI via `tools/grav_debug.py --ui` and audio via the original GD read.
FPS includes partial updates. KNOB starts when firmware reads the input and
ends at draw submission. It excludes scanning, USB transport and panel latency.

### Device build 0757D82F

The sequencer now stages a queued pattern in SRAM while the bank is idle.
The 6-op voices share one routing table initialized before playback and
unpack patches on demand. Engine selection clears only the scratch slices
requested by the new engine. The image is 511,728 bytes, with 14,080 bytes
of SRAM free including the 8,192-byte reserve.

On the first 0.71 test build the live sequence peaked at 5,672 µs and
triggered two protective voice fades. On 0757D82F the first pass peaked
at 5,190 µs with no protective fades. The audio deadline remains 5,804 µs
and the overload check remains above 5,223 µs. HOME readings for slots
1/2/3 went from 8/6/11 to 10/8/12 updates per second. ENV showed 37
updates per second during edits. The median of 16 remote knob changes
was 11.5 ms, maximum 18 ms. These are snapshots, not guaranteed rates.
