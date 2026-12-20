# Terykons 0.76.0

## MIDI controllers in

- **Controllers turn the knobs.** A control change goes where a note on its channel would go: the selected track, or,
  with GLO's MIDI page at IN CHANNELS, the tracks on that channel. It sets the knob as if it had been turned on the
  FM-1, from 0..127 to 0..100.
- **The controllers:**

  | CC | Sets | CC | Sets |
  | --- | --- | --- | --- |
  | 1 (mod wheel) | LFO DEPTH | 71 | RESONANCE |
  | 7 | VOL | 72 | RELEASE |
  | 10 | PAN | 73 | ATTACK |
  | 16, 17, 18 | the OSC page's K1..K3 (a drum's TUNE, DECAY, TONE) | 74 | CUTOFF |
  | 91 | SEND | 75 | DECAY |
  | | | 76 | LFO RATE |

- **Recorded as locks.** Recording live, a controller on the selected track locks the step playing, as a knob turned
  with REC held does. A DAW's automation or a controller's moves go into the pattern.
- **Pitch bend:** up to 2 semitones either way, on every track it reaches. Switching the selected track hands the bend
  over, so no track is left bent.
- **Pressure opens the filter.** It opens a synth track's filter by up to 2 octaves. The pressure can come from
  channel pressure, a held note's polyphonic aftertouch, or the FM-1's own keys pressed harder (until now they only
  sent it out).
- **The sustain pedal (CC 64)** holds the notes let go while it is down, on its own channel. **All notes off**
  (CC 123 and 120) lets go of a channel's notes. **Reset all controllers** (CC 121) resets bend, pressure and the pedal.
- **The screen stays calm.** Nothing is said for a controller, and the screen is redrawn only when the page shows the
  knob that changed. A DAW's stream of controllers leaves the rest of the screen alone.

## Memory

- **3.9 KB more SRAM is free:** 12,304 bytes, against 8,432 in 0.75. WIDTH's line is kept in 16 bits, as ECHO's is,
  instead of floats. That saves 4 KB, and the controllers take 224 bytes of it back.
- **The sound is the same.** A chord with WIDTH at 100 % differs from 0.75's by at most 1 in the 16-bit output's last
  bit (−101 dBFS). The demos, which don't use WIDTH, are identical sample for sample.

## Compatibility

- The formats of patterns, sounds and settings are unchanged, and 0.75 reads everything 0.76 saves.
- **A controller changes the knob, not the saved sound.** A sound whose knob a controller changed is marked *, as one
  whose knob was turned. SAVE keeps it.
- Back up patterns and settings before installing.

## Performance

These were measured on an FM-1 (360 MHz, both cores) playing CLUB while a script sent 670 messages a second for 10 s:
CUTOFF and LFO DEPTH sweeps, pitch bend and channel pressure.

- **No overloads and no dropouts.**
- **The longest audio block** took 5,199 µs of 5,804 µs, as without the stream.
- **Checked on the FM-1 over USB:**
  - pitch bend +2 moved a note from 262 Hz to 294 Hz;
  - the sustain pedal held a note let go;
  - polyphonic pressure on a nearly closed filter brought the note up by 6.9 dB.

[Web installer](https://gravkode.github.io/gravkode-fm1/install/) · [Manual](https://gravkode.github.io/gravkode-fm1/manual/)

Stable build **AE7EB0AB** passed 66 simulator scripts and 1,228 dual-core comparisons. The hardware measurements used
a test build of the same code (0.76.0-test). Both use the same device identity.
