# Terykons 0.61.0 — body and clean

Package: `terykons-0.61.0.fwsc`, identity `FM-1_73006100`. After 0.60.0 (`63ff997`: the click).

For the player:

- **A drum's CLICK page has a K3 now:** a snare's BODY and HI HAT's CLEAN. A kick's and RING HAT's stays empty.
- **BODY** (SNARE and SYN SNARE, 0 to 100 %): the drum under the snares.
  - **Why:** SNAPPY doesn't add the snares' noise to the drum, it trades one for the other. So a snappy snare had almost
    no drum left: ZALIZNE (SNAPPY 90) had its drum 23 dB under the snares' crack.
  - BODY gives back what SNAPPY took: half of it at 50, all of it at 100. The snares stay as loud as they were. Measured
    as the drum's band (120 to 350 Hz) against the crack's (3 to 6 kHz) over the hit's first 250 ms:

    | Snare | BODY 0 | BODY 50 | BODY 100 |
    | --- | --- | --- | --- |
    | ZALIZNE (SNAPPY 90) | -22.9 dB | -8.0 dB | -2.5 dB |
    | INIT (SNAPPY 75) | -13.0 dB | -4.6 dB | -0.5 dB |

  - At 0, as it comes, the snare sounds as it did.
- **CLEAN** (HI HAT, 0 to 100 %): its VCA linear.
  - **Why:** HI HAT is the 808's hat as Plaits models it, with a VCA that overdrives one half of the wave and all but
    silences the other. That puts a fizz over the whole top, the "dirty" hat.
  - At CLEAN 100 the fizz is gone: the energy above 8 kHz drops from 23 % of the hat's to 7 %. The hat stays as loud
    (its level matched within 0.1 dB at the kit's settings). At 0 it is the 808's, as before.
  - RING HAT's VCA is linear already, so it has no CLEAN.
- **The kit's hats are brighter and clean.** D3 (closed) and D4 (open) come at TONE 85 and CLEAN 100 (TONE 70 before,
  no CLEAN).
  - A hi-hat's TONE moves its band from 150 Hz to 10.8 kHz, so a hat lives in the top quarter of the knob. At TONE 70
    the band sat at 2.7 kHz: half of the hat's energy was under 3 kHz, and it clanged. At 85 its peak is at 4 to 6 kHz.
  - The factory hat presets (ZARICHNE, PAVLOPIL, BLAHODATNE, INIT) are as they were, CLEAN 0: the demos play them.
- **BODY and CLEAN are part of the drum's sound:**
  - kept by SAVE;
  - held by a user preset (a factory preset brings 0);
  - played by a step's own sound;
  - locked on a step (LOCK BODY 90, LOCK CLEAN 55).

Compatibility:

- Sounds, settings and patterns saved before load with BODY and CLEAN at 0 and sound as they did, the hats of a saved
  kit included. Only a new FM-1, or settings started afresh, get the new hats.
- The six demos, as they play, are sample for sample as on 0.60.0. Recorded through STOP, the tail of a ringing open
  hat differs: when the sequencer stops, a step's sound gives way to the track's own, and the kit's hats have new knobs.
- Where BODY and CLEAN are kept: in the drum track's third OSC byte. That byte was Plaits' HARMONICS and has been unread
  by the drums since 0.19 (their SHAPE knobs took over). A byte of the settings that was reserved, `drum_body`, now
  says the third byte is BODY or CLEAN. Settings saved before have it 0, and the third bytes are cleared as they load.
  A sound and the settings need no new room. The factory and user drum presets have kept 0 there since 0.21.
- The lock is OSC's third knob's lock, which a drum track never used. **Going back to an older Terykons:**
  - a pattern with a BODY or CLEAN lock loads with all its locks, and the lock does nothing there;
  - a drum saved with BODY or CLEAN plays without it there.

Inside:

- `vendor/plaits/dsp/drums/`:
  - `analog_snare_drum.h` and `synthetic_snare_drum.h` take a `body` (0 by default). It gives the shell (the drum)
    `1 - snappy + body * snappy`, against Plaits' `1 - snappy`.
  - `hi_hat.h` takes a `clean` (0 by default). It mixes the VCA's output towards a linear one, `kCleanGain` 1.2 for
    the same loudness. At 0 the code path is Plaits' own.
  - Plaits' own engines pass neither, so a synth track's SNARE or HI-HAT engine is untouched.
- `dsp/grav_drums.h`: the snares pass `body`, HI HAT `clean`, both the voice's HARMONICS.
- `app`:
  - `drum_k3()` (state.c) names a drum's K3: BODY, CLEAN or none;
  - `param_value`, `param_name`, `sound_param_turn` and `lock_param` give it the third OSC byte (`SEQ_LK_OSC2`);
  - `settings_t.drum_body`;
  - the kit: `DRUM_OSC` (the hats' TONE 85) and `DRUM_K3` (their CLEAN 100);
  - `save060` in the simulator: settings as 0.60 saved them; `save017` and `save018` now write the kit's HARMONICS
    there, as those versions did.

Validation on 19 December 2026:

- All 41 simulator scenarios.
  - The new `tests/body.txt` checks a snare's BODY: where K3 is BODY and where it is none, a factory preset's 0, a
    user preset, a lock on step 1, a restart, and settings as 0.60 saved them.
  - The new `tests/clean.txt` checks the kit's hats (TONE 85, CLEAN 100), CLEAN turned, RING HAT without it, a factory
    preset's 0, a lock, a restart, and settings as 0.60 saved them.
- The dual-core test now hears both. A snare's energy under 300 Hz:

  | Engine | BODY 0 | BODY 50 | BODY 100 |
  | --- | --- | --- | --- |
  | SNARE | 13.2 | 71.6 | 210.3 |
  | SYN SNARE | 87.1 | 233.1 | 496.4 |

  HI HAT's share above 8 kHz goes from 0.229 at CLEAN 0 to 0.073 at CLEAN 100, as loud within 1 dB. The kicks and RING
  HAT are unmoved by the byte, sample for sample. It also passes its 1130 bit-exact comparisons.
- The demos recorded against 0.60.0's:
  - with the old kit, identical sample for sample;
  - with the new one, identical until STOP.
- The hats measured on a 16th-note groove: the old kit, TONE 80, 85 and 90, CLEAN 0 and 100, and RING HAT's ZHELANNE
  (HYPNOTIC's clean hat) to compare.
- The sequencer and bank tests, the presets test, `tests/companion_test.py`.
- The screenshot script: the snare's CLICK page with BODY. The terricons of D3 and D4 changed with the kit's TONE, in
  HOME's, the tracks', the patterns' and the browser's pictures.

Not yet run on an FM-1.

Device build/compiler checks pass:

| Measure | 0.61.0 | 0.60.0 |
| --- | --- | --- |
| Image | **432268 B** | 431676 B |
| SRAM, as one budget | **446208 / 475136 B** | 446208 / 475136 B |
| `.data`+`.bss` | **108056 B** | 108056 B |
| Free (8192 kept spare) | **28928 B** | 28928 B |
| Package | **616895 B** | 616895 B |

The browser emulator builds too (608101 B of WebAssembly).

Package SHA-256: `5eba5e5b07846f961e896a0fb12a135415eefbfc5daa5c9024604c354d0d3072`.
