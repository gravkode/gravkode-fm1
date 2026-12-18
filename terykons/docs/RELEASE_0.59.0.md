# Terykons 0.59.0 — short times

Package: `terykons-0.59.0.fwsc`, identity `FM-1_73005900`. After 0.58.1 (`7a238fa`: UNDO's tempo).

For the player:

- **ENV 2's K3 is RANGE.** It applies to the selected synth track's envelope:

  | RANGE | ATTACK, DECAY | RELEASE |
  | --- | --- | --- |
  | LONG (as before) | 0 to 2 s, in steps of 20 ms | 0 to 4 s, in steps of 40 ms |
  | SHORT | 0 to 200 ms, in steps of 2 ms | 0 to 400 ms, in steps of 4 ms |

  Before, the shortest decay after 0 was 20 ms, and an attack jumped from 0 to 20 ms.
- **A tick:** a pluck (SUSTAIN 0, CURVE EXP) with RANGE SHORT and DECAY 2 to 10, that is 4 to 20 ms. With FLT MOD's
  ENV AMT up, the filter snaps shut as fast. ATTACK 1 to 3 (2 to 6 ms) takes the click off a hard start.
- **ENV's knobs show the times in ms**, with MS under them, instead of 0 to 100:
  - for example ATTACK 10 reads 200, and in SHORT 20;
  - a lock reads the same way (LOCK DECAY 40);
  - a screen reader says the number.
- **RANGE is part of the track's sound:** kept in a user preset and in the settings, brought back as LONG by a factory
  preset, and locked on a step on ENV 2.

Compatibility:

- Sounds, settings and patterns saved before load at LONG and sound as they did. All six demos recorded sample for
  sample the same as on 0.58.1.
- Where RANGE is kept:
  - in a sound, bit 1 of the CURVE byte (`env_curve`). The 200 bytes of a sound have no other room;
  - in the settings, a byte of `mix_reserved` (`trk_range`, a bit for each synth track).
- **Going back to 0.58.x:**
  - It refuses a sound saved with RANGE SHORT, as it allows CURVE only 0 or 1. Its slot shows the sound saved there
    before, if the store still has it, or nothing, and 0.58 may drop the record when it tidies its store.
  - Sounds saved with LONG, and the settings, load there as they are.
  - Before going back, a sound with SHORT can be saved again at LONG.
- **Going back to 0.57.0 or older:** a sound with SHORT plays at LONG.
- A pattern with a RANGE lock loses all its locks on an older Terykons, as one with 0.58's SUSTAIN and CURVE locks
  does before 0.58. Patterns without them load as before.

Inside:

- `presets`: `PRESET_ENV_RANGE` (`PRESET_ENV_N` six), `PRESET_RANGES`. `preset_env` and `preset_env_put` pack RANGE
  into `env_curve`'s bit 1. `preset_valid` takes `env_curve` up to 3.
- `seq`: `SEQ_LK_RANGE`, in the second bank after `SEQ_LK_CURVE`.
- `app`:
  - `render.c` scales the three times by a tenth when RANGE is SHORT (the track's, its step's sound's, or a lock). The
    LONG arithmetic is unchanged.
  - `env_ms` and `env_range_shown` give the times in ms on the screen.
  - The simulator's `env5` reads RANGE.

Validation on 18 December 2026:

- All 38 simulator scenarios. `tests/env.txt` now:
  - hears SHORT: DECAY 25 a pluck gone by 60 ms, while LONG is still sounding there (-7 dB);
  - checks the screen's ms (DECAY 26: 52, not 520);
  - checks RANGE kept in a user preset, back to LONG with a factory one, locked on a step, and kept in the settings over
    a restart.

  `tests/envlfo.txt` checks ATTACK's text exactly (800 ms). The old check matched by chance as a substring.
- The six demos recorded before and after: identical, sample for sample.
- A bass phrase on S2 at DECAY 20 ms (LONG) and 10, 4 and 30 ms (SHORT): each note falls to -40 dB in 16, 8, 4 and
  24 ms.
- The screenshot script: ENV with its times in ms, and ENV 2 with RANGE.
- The presets test:
  - a factory sound at LONG;
  - SHORT with EXP saved (`env_curve` 3) and read back;
  - SHORT alone (2) valid;
  - a sound the same but for RANGE another;
  - 4 refused.
- The sequencer and bank tests, the dual-core test (1130 bit-exact comparisons), `tests/companion_test.py`.

Not yet run on an FM-1.

Device build/compiler checks pass:

| Measure | 0.59.0 | 0.58.1 |
| --- | --- | --- |
| Image | **430284 B** | 429724 B |
| SRAM, as one budget | **446000 / 475136 B** | 445968 / 475136 B |
| `.data`+`.bss` | **107848 B** | 107816 B |
| Free (8192 kept spare) | **29136 B** | 29168 B |
| Package | **616895 B** | 616895 B |

The browser emulator builds too (605780 B of WebAssembly).

Package SHA-256: `e420684765152e43f5210ee36e84c5860acdfde72c04dd2a6777520c6aca201e`.
