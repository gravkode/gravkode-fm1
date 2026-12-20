# Terykons 0.68.0-test · sidechain

Development FM-1, 360 MHz setting, dual core, build 1D2E573C.
Image 519,576 bytes. Free SRAM 16,744 bytes including an 8,192-byte reserve.

## Reproduction

1. Copy Club at 120 BPM into a spare slot. For each S1–S4 select the
   matching D1–D4 as source. On each drum select its corresponding synth.
   Set depth 75%, threshold −32 dB, attack 5 ms, release 200 ms, ratio 4:1.
2. During playback cycle through SIDECHAIN, SC TIME and HOME at ten-second
   intervals. On S1 turn attack to 6 ms and back, depth to 80% and back.
   Record all ten USB channels for 70 seconds during the run.
3. Compare DEBUG counters before PLAY and after STOP. Sample DEBUG via
   tools/grav_debug.py during playback.

## Results

301 seconds, 1,936 snapshots, mean smoothed CPU 60%. Peak 5,167 µs of 5,804 µs.
No XRUN, SHED, overloads, failed worker jobs or queue overflows. STEAL increased
by 526 through ordinary voice reuse. CoreAudio received 3,086,848 frames at
44.1 kHz with signal on all channels and zero HAL gaps. The peak was only
56 µs below protection. Other patches may cross it. The first build, 13C83139,
shed two voices in 91 seconds before moving compression to SRAM.

The 59 host scripts include tests/sidechain.txt for the controller, metering,
pattern switch and persistence. The dual-core test also covers mutual routing,
shared sources, FX on/off, depth zero and unity ratio. Companion import accepts
6,192-byte legacy files. New files append 48 bytes and require 0.68 or later.

## USB comparison

The same 12 seconds of Club from the first kick, dry and with only S1
keyed from D1 at 90%, −36 dB, 3 ms, 160 ms and 6:1. S1 RMS changed from
−41.76 to −49.71 dBFS. D1 remained at −26.07 dBFS. No XRUN or SHED.
