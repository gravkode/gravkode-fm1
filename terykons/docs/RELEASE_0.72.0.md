# Terykons 0.72.0

0.72.0 also brings the 0.71 work, which was not released on its own.

## Sound

- **CHARACTER** (EDIT, after FLT MOD) drives each synth voice before its filter. Pick a TYPE: WARM, TUBE, TAPE or DIRTY. Turning DRIVE changes the colour, not the volume. DRIFT makes each voice's pitch, timbre and cutoff wander slowly, like an analogue synth's.
- **SUB** adds a sub-oscillator one or two octaves under each note: SINE, TRIANGLE or SQUARE. It goes in before DRIVE and the filter.
- **UNISON** plays each note on 2, 3 or 4 of the track's own voices. DETUNE spreads their pitch up to 50 cents and SPREAD places them across the stereo. A stack plays about as loud as one voice. Free voices first by lowering another track's VOICES on GLO, or turn K4 on the UNISON page.
- **FILTER's TYPE** goes past LP, BP and HP to three low-pass models. LADDER (24 dB an octave) is round and deep. ACID (18 dB) is brighter, its resonance saturates into a squelch and thins the bass. DIRTY (12 dB) has a clipped resonance that growls. Each plays about as loud as the LP, and a step can lock any of the six.
- **Smoother playing:**
  - With no free voice, a POLY track takes the quietest released one.
  - A sounding synth joins a new note, preset or engine over about 1 ms instead of clicking.
  - CUTOFF and RESONANCE ease while a note rings.
  - A queued pattern's effects, delay tempo and sidechain come in on its first step, and the header shows the queued pattern's number.

CHARACTER, SUB, UNISON and the filter models at 0 or OFF leave a sound exactly as it was. Existing sounds and settings load with all of them off.

## Controls

On a synth track, EDIT now steps through FILTER, FLT MOD, CHARACTER, SUB, UNISON and OUTPUT. K4 turns SUB's LEVEL on CHARACTER, DRIVE on SUB, and the track's VOICES on UNISON. A user preset keeps all of these settings. DEBUG gains FPS, KNOB and MAX MS.

## Compatibility

- The pattern format is unchanged from 0.70.
- A sound saved with CHARACTER, SUB, UNISON or a filter model takes 216 bytes. Terykons 0.70 and earlier do not load it. A sound with all of them at 0 is still saved in 200 bytes, as before.
- A filter model is kept as LP plus the model: 0.70 reads such a track in its settings as LP, and a step locked to LADDER, ACID or DIRTY plays as HP there.
- Back up patterns and settings before installing.

## Performance

These figures come from the FM-1 at 360 MHz with both cores:

- CHARACTER and SUB cost 0.4–1.2 % of an audio block per voice.
- A UNISON stack of four voices costs the same as a four-note chord (52 % on the test sound).
- Four voices through LADDER or ACID cost about 2 % more than through LP, and through DIRTY about 1 % more.
- SRAM: 9,280 bytes free, including the 8,192-byte reserve.

[Web installer](https://gravkode.github.io/gravkode-fm1/install/) · [Manual](https://gravkode.github.io/gravkode-fm1/manual/) · [Sound and hardware measurements](https://github.com/gravkode/gravkode-fm1/blob/v0.72.0/terykons/docs/PERFORMANCE_0.72.md)

Stable build **79AC0552** passed 65 simulator scripts and 1,228 dual-core comparisons. The hardware measurements use test builds of the same code (0.71.0-test). Both use the same device identity.
