# Terykons 0.70.0-test · sound

Development FM-1, build 8FF8830A on top of f75dc2e. Both cores active,
360 MHz setting. Image 509,568 bytes. Free SRAM 12,664 bytes including
the 8,192-byte reserve. The audio deadline and overload protection are unchanged.

## Listening comparison

From the terykons directory, run
`python3 tests/tone_check.py OLD_HOST NEW_HOST build/tone` with the 0.69
and 0.70 host executables. The resulting listen.wav alternates old then new
for each row, without loudness matching. The examples use fixed MIDI notes
and velocity. These values describe the examples only.

| Example | Measurement | Change |
| --- | --- | ---: |
| FM bass | Low-pass RMS around 150 Hz | +1.20 dB |
| Kick | Same low-pass RMS | +0.96 dB |
| Resonant filter | Peak | −0.52 dB |
| Hall | Wet tail RMS after one second | −2.16 dB |
| FM 2-op | Second difference RMS | −2.65 dB |
| FM 6-op | Second difference RMS | −1.77 dB |

The second difference emphasizes treble. It cannot isolate aliasing.
Dry Modal and midrange Waveshaping control renders matched byte for byte.
The near-peak soft knee acts on the synth's resonant low-pass and high-pass
outputs. The mixer filter and band-pass keep their original response.
Hall rolls off bass on the send and smooths changes to time, tone,
diffusion and modulation. No new preset fields are required.

All four factory demos rendered with master drive 0, 35 and 100.
None of the twelve stereo mixes reached 99% of full scale. The USB WAVs
matched the first 0.70 sound build byte for byte after moving voice processing,
the filter, FM and modal loops into SRAM. The dual-core suite passed all
1,188 comparisons.

## Device

Play slots 1 through 4 for 13 seconds each with ten-channel USB capture at
44.1 kHz. Slots 2 and 4 contain local edits. Compare DEBUG counters at start
and stop. The peak counter retains the maximum across slots.

| Build | Peak through slot 2, µs | Voices shed on slot 2 | XRUN |
| --- | ---: | ---: | ---: |
| 6DF25D71 initial sound pass, older base | 5,472 | 10 | 0 |
| 010D6859 updated main and voice processing in SRAM | 5,305 | 6 | 0 |
| 8FF8830A FM and modal loops in SRAM | 5,003 | 0 | 0 |

On 8FF8830A the sampled CPU averages in slot order were 60%, 71%, 46%
and 45%. Peak block time was 5,003 of 5,804 µs. Across the four slots
there were no overloads, voices shed, XRUNs, bad jobs, queue overflows
or USB capture gaps. Ordinary voice stealing at the polyphony limit
still occurred (21, 27, 11 and 10 respectively).

A second 45-second run on slot 2 averaged 70% across 226 DEBUG reads.
The peak did not increase. No overload, shedding, XRUN, bad job, queue
overflow or USB gap was recorded. There were 99 normal voice steals.
All six saved patterns and settings matched their pre-install backups
byte for byte. These counters cannot rule out audible clicks within a block.
