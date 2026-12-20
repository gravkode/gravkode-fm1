# Terykons 0.67.0-test

FM-1, build EEF08258. Two cores at 360 MHz unless explicitly marked.
The image occupies 517,392 bytes. Free SRAM is 18,112 bytes including the
8,192-byte reserve, leaving 9,920 bytes available. The linker checks 20
application functions in RAM. Keep the RAM budget and stack checks enabled.

## What changed

- The scheduler estimates each voice separately, longest first, and accounts
  for FX on CPU1. The mix still sums in voice order. DEBUG accumulates
  synthesis, wait and effect times across sequencer splits. Those times
  overlap and should not be added.
- HALL and selected Plaits kernels run from SRAM. USB stems bypass the
  temporary mix for single-voice tracks. Polyphonic tracks still sum before
  limiting. The protection threshold remains at 90% of a 5,804 µs block.
- A strike inside leftover Plaits samples is kept with its controls until
  the next synthesis call. The engine can represent one attack per 12 samples.
- Manual track gain glides for 88 samples. Note starts and volume locks set
  gain immediately. Background animation adapts to load. Moving dials have
  a separate 30 ms update interval. This interval is not a measured frame rate.
- The load readout switches to peak at 90%. PK indicates a peak, SH a voice
  dropped under load, XR a missed audio deadline. DEBUG K2 resets the counters.
  Normal voice reuse (STEAL) is separate.

## Checks

Run the host scripts in tests/*.txt and tests/run_dual_core_test.py after
building the host. The latter covers a split volume ramp, 144 combinations
of FIFO position and short strike length and 1,188 single/dual comparisons.
The 58 scripts, pattern, preset, BLE and companion tests passed. Twelve
10-channel simulator WAVs matched eab0ddd byte for byte (the four factory
demos, four bars each with tail, drive 0/35/100). This comparison does not
cover every patch or the analogue output.

## Hardware protocol

Compare about 13 s per slot on HOME. Sample DEBUG repeatedly via USB MIDI.
Report means of smoothed CPU readings and counter deltas. The 0.66 baseline
included transitions, while 0.67 takes readings before PLAY and after STOP.
Slots 2 and 4 on the development unit differ from the factory bank.
For the extended Club test use 120 BPM, HALL 21, ECHO 17, saved MASTER.
Cycle through FX, HOME, GLO, HOME, MIXER and HOME at ten-second intervals,
turning HALL from 21 to 22 and back. Record the ten USB channels for 70 s
during the run. Check HAL continuity separately from device counters.

## Club stress test at 360 MHz

301 s, 1,806 snapshots, both cores active. Mean CPU 56.8% including the USB
recording. In seconds 0–50, 57–120 and 130–301 the means were 55.4%, 61.2%
and 55.5%. Peak 5,097 µs, 707 µs before the deadline. Zero OVER, SHED,
XRUN, worker failures and queue overflows. STEAL increased by 526, including
normal sequencer retriggers. Voice reuse can still change a release tail.

CoreAudio recorded 3,086,848 frames at 44.1 kHz, 16-bit, in 6,029 callbacks.
All ten channels had signal. HAL reported zero gaps. The longest run of
simultaneous zeros in the stereo pair was one frame. This checks continuity.
It cannot rule out audible discontinuities in nonzero samples or measure
physical knob-to-display latency.

## Short HOME runs on the original device slots

| Slot | BPM | 0.66 CPU | 0.66 SHED / XRUN | 0.67 CPU at 360 MHz | 0.67 CPU at 396 MHz |
| --- | ---: | ---: | ---: | ---: | ---: |
| 1 Club | 120 | 66.1% | 37 / 6 | 54% | 49% |
| 2 edited | 120 | 68.2% | 14 / 4 | 70% | 64% |
| 3 Electro | 126 | 56.0% | 5 / 1 | 42% | 38% |
| 4 edited | 80 | 53.9% | 4 / 0 | 39% | 35% |

Both 0.67 passes had zero SHED and XRUN. More voices can finish when
protection intervenes less often. Average CPU did increase on slot 2.
The extra 36 MHz reduced average load by 4–6 percentage points on this unit.
DEBUG confirmed 360 MHz again after comparison. Keep the stock clock.

## Factory bank at 360 MHz

Club 120 BPM averaged 55%, Ambient 82 BPM 54%, Electro 126 BPM 42% and
Hard Techno 152 BPM 44%. Peak across the pass was 4,381 µs. Zero SHED
and XRUN in all four runs. Original slots 2 and 4 were restored. All five
saved patterns and settings matched the pre-test backup byte for byte.
