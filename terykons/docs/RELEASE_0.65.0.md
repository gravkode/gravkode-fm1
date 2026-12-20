# Terykons 0.65.0 — Club, Warm and Industrial

Turn PRESET past the original four sounds on any engine. C, W and I mark three new banks of 32 sounds each. The 216 factory choices include 168 for synth tracks and 48 for drums. All 64 user slots remain available. Each new synth patch has its own envelope and filter settings. Both dedicated hat engines offer CLOSED and OPEN versions.

## Play Club

On a fresh instrument, hold HOME and press white key 5, then PLAY. CLUB takes HOUSE’s place in the demo list. Eight tracks build up over four bars at 120 BPM, from kick and FM bass to chord stabs, six-operator keys and a WAVESHAPE lead.

Updating keeps saved patterns, including HOUSE. Turn K1 on GLO → DEMOS to load missing demos into unused slots. All saved slots are protected, even ones containing only locks or steps beyond the current length. Back up with Companion before updating. Older firmware lacks the new sounds referenced by patterns made with these banks.

## Fixes

- Switching from a kick to a snare or hat restores the model’s SHAPE settings. Zero DRIVE no longer becomes zero LEVEL.
- Live REC respects SEQ gestures used for locks. UNDO captures the first actual deletion. Ending a take closes recorded note lengths.
- A rejected seventeenth step sound keeps the existing assignment. Companion replacements refresh cached step sounds.
- MIDI notes after STOP clear old locks. Independent slides on empty steps can overlap. Resonant mixer filters can ring out after release.
- LFO RATE and DEPTH now reject values above 100. DEST still accepts 101 for cutoff.

## Package and checks

`terykons-0.65.0.fwsc` · `FM-1_73006500` · application 507,344 bytes · 43,472 bytes of SRAM free.

The simulator covers all eight Club tracks. The other five demo patterns match 0.64.0 byte for byte. Presets, sequencer, storage, Bluetooth records, Companion and 1,170 single/dual-core comparisons passed. The hardware check covers installation and saved file readback. Audio previews come from the simulator.
