# Terykons 0.60.0 — the click

Package: `terykons-0.60.0.fwsc`, identity `FM-1_73006000`. After 0.59.0 (`5db6650`: short times).

For the player:

- **A drum track has a CLICK page**, EDIT after SHAPE: the tabs read DRUM, SHAPE, CLICK, OUTPUT.
  - **CLICK** (K1, 0 to 100 %): a short burst of noise on every hit, over the drum's own sound, about 3 ms. It is the
    same on each hit, as a sample's would be. At 0, as it comes, there is none.
  - **COLOR** (K2): the burst's pitch, shown in Hz, from 400 (a knock) to 10.0K (a tick); 2.0K in the middle.
  - K3 is empty. The hit's velocity and the drum's ACCENT reach the click too.
- **Why:** a kick's TONE filters its own attack away with its top, so a deep kick (TONE low) had almost no click.
  CLICK comes after that filter and after DRIVE. On a kick at TONE 20, measured as the energy above 2 kHz in the hit's
  first 20 ms against the whole hit's:

  | CLICK | Click | |
  | --- | --- | --- |
  | 0 | -49 dB | as before |
  | 25 | -46 dB | a touch |
  | 50 | -35 dB | a clear click |
  | 75 | -28 dB | as clicky as the clickiest of five club records measured (-27 to -42 dB) |
  | 100 | -25 dB | more than any of them; with COLOR at the top, -18 dB |

- On a snare or a hi-hat it is a sharper attack. SHAPE's DRIVE and LEVEL take it with the rest of the drum.
- **CLICK and COLOR are part of the drum's sound:**
  - kept by SAVE;
  - held by a user preset (a factory preset brings none);
  - played by a step's own sound;
  - locked on a step (LOCK CLICK 30, LOCK COLOR 7.2K).

Compatibility:

- Sounds, settings and patterns saved before load with CLICK 0 and sound as they did. All six demos recorded sample for
  sample the same as on 0.59.0.
- Where CLICK and COLOR are kept: in the drum's extra controls (`grav_controls_t`), in its AUX and TUNE, which a drum
  had no use for. A sound and the settings need no new room, and the preset record stays as it was.
- **Going back to an older Terykons:**
  - a drum saved with a click plays without it there; everything else in the sound loads as it is;
  - a pattern with a CLICK or COLOR lock loses all its locks, as one with 0.58's or 0.59's envelope locks does on an
    older Terykons. Patterns without them load as before.

Inside:

- `dsp/grav_drums.h`: `Drum::Click`, after each drum's render.
  - The burst: a fixed-seed noise generator, reset on each hit, falling by a factor to a third in 3 ms, through a band
    pass (Q 0.7) at COLOR's centre. Its level is CLICK squared, scaled by the accent.
  - CLICK 0 does nothing (not even the noise), so the drums are untouched sample for sample.
  - On the kick it comes after the overdrive; on the snare and the hi-hat before `DriveLevel`.
- `grav_sound_t` and `grav_plaits_params_t` carry `click[2]`. `render.c` fills them from the drum's controls, the step's
  sound's or a lock.
- `seq`: `SEQ_LK_CLICK` and `SEQ_LK_COLOR`, in the second bank after `SEQ_LK_RANGE` (`SEQ_LK_PARAMS` 28).
- `app`:
  - `PAGE_CLICK`, a drum's third sound page (`DRUM_PAGES` 4);
  - the knobs turned through `sound_param_turn`, as OUTPUT's;
  - COLOR's text in Hz (`hz_text`);
  - choosing a synth track from CLICK opens its OSC, and another drum stays on CLICK.

Validation on 18 December 2026:

- All 39 simulator scenarios. The new `tests/click.txt` checks:
  - the page and its tabs;
  - the kick heard 9 ms into the hit (its peak 305 without a click, 849 with CLICK 100);
  - COLOR in Hz;
  - D2's own CLICK, and S1 without the page;
  - CLICK and COLOR kept in a user preset;
  - locks on step 1, with the track's own values untouched;
  - both kept in the settings over a restart.

  `drums.txt`, `filter.txt` and `sound_pages.txt` now expect the drum's fourth page.
- The six demos recorded before and after: identical, sample for sample.
- A deep kick (TONE 10 and 50) measured on a grid of CLICK and COLOR, against five reference records (the table above).
- The dual-core test: 1130 bit-exact comparisons, the drums now with clicks of their own in the extended run.
- The sequencer and bank tests, the presets test, `tests/companion_test.py`.
- The screenshot script: DRUM and SHAPE with their four tabs, and the new CLICK page.

Not yet run on an FM-1.

Device build/compiler checks pass:

| Measure | 0.60.0 | 0.59.0 |
| --- | --- | --- |
| Image | **431676 B** | 430284 B |
| SRAM, as one budget | **446208 / 475136 B** | 446000 / 475136 B |
| `.data`+`.bss` | **108056 B** | 107848 B |
| Free (8192 kept spare) | **28928 B** | 29136 B |
| Package | **616895 B** | 616895 B |

The browser emulator builds too (607260 B of WebAssembly).

Package SHA-256: `29faa5ded6b7b96b5df103b98faccd81f3ce5bcf9930ee6c910315b7dce48e02`.
