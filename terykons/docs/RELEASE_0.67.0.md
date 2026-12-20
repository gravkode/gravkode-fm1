# Terykons 0.67.0

## More headroom for eight tracks

Terykons now measures the cost of each voice and assigns the heaviest voices first across the two cores. HALL, master saturation, several synth and drum engines and the ten-channel USB output use faster code paths. The default clock remains 360 MHz.

On the development FM-1, the [five-minute Club test](https://github.com/gravkode/gravkode-fm1/blob/v0.67.0/terykons/docs/PERFORMANCE_0.67.md) included page changes, HALL adjustments and 70 seconds of ten-channel USB recording. The test build averaged 56.8% CPU with no missed audio deadlines or voices cut by overload protection. Other patterns and effects can produce different loads.

## Playing and editing

- Short triggers near an internal synthesis block boundary now reach the engine.
- Manual track volume changes glide over about 2 ms. Volume locks still take effect immediately.
- Moving knobs get priority over background animation. Mixer and FX edits refresh smaller parts of the display.

## Reading the CPU meter

At 90% the display switches from average load to the peak. Yellow **PK** marks a peak, orange **SH** a voice cut by protection and red **XR** a missed audio deadline. Press GLO seven times to open DEBUG and turn K2 to reset peaks and counters.

## Installation

Back up your patterns and settings. Use the [web installer](https://gravkode.github.io/gravkode-fm1/install/) or download `terykons-0.67.0.fwsc` from this release. If you installed 0.67.0-test, the stable package shares its device identity. The stable build ID is `25240084`.
