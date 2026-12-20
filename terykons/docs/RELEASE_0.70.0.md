# Terykons 0.70.0

## Sound

- Bass notes on selected synth engines and both kick engines gain low end. The boost fades as you play higher synth notes.
- Two- and six-operator FM soften the top end as you raise TIMBRE or play higher notes. Operator ratios stay the same.
- The synth filter rounds off strong peaks at high resonance in low-pass and high-pass modes.
- Hall rolls off bass below 78 Hz on the effect send. Changes to time, tone, diffusion and modulation glide between settings.

Existing sounds use the new processing automatically. The pattern and preset formats are unchanged from 0.69. Back up patterns and settings before installing.

## Controls

K4 adjusts SPEED on HOME, RATE on ARP 2, track volume on PAN and the mixer filter page, and HALL on MASTER. In GLO it moves between tabs. Turning a knob now dismisses the terricon show reliably.

## Performance

Moving frequently used FM, modal and filter code to SRAM reduced peak load on a demanding development pattern. In a 45-second repeat with ten-channel USB recording, the test firmware averaged 70% load with no overloads, dropped USB buffers or voices lost to overload protection. Normal voice stealing still applies at the polyphony limit.

[Web installer](https://gravkode.github.io/gravkode-fm1/install/) · [Manual](https://gravkode.github.io/gravkode-fm1/manual/) · [Sound and hardware measurements](https://github.com/gravkode/gravkode-fm1/blob/v0.70.0/terykons/docs/PERFORMANCE_0.70.md)

Stable build **9921AD98** passed 63 simulator scripts and 1,188 dual-core comparisons. The hardware measurements use test build **8FF8830A**. Both builds use the same device identity.
