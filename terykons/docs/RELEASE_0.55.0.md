# Terykons 0.55.0 — sturdier and lighter

Package: `terykons-0.55.0.fwsc`, identity `FM-1_73005500`. After 0.54.0 (`aeb6983`: hints) and the manual rewritten,
in Ukrainian too (`fbad587`).

![HOME held and SEQ after PRESET: UNDO S1 SOUND in the band, SEQ REDO in the grid's foot, the preset CUSTOM again](img/screen-undo.png)

For the player:

- **HOME + SEQ undoes more.** Besides a paste, a clear and a track's clear (0.49) and a step's locks cleared (0.53):
  - a step turned off, a plain one too;
  - a take recorded, step by step or live: all of it, the pattern as it was before its first note (or its first lock,
    REC held);
  - an erase while recording (SEQ held);
  - the steps' sounds chosen with PRESET;
  - the sound a preset replaced: PRESET turned and the browser closed, HOME + SEQ brings the track's sound back as it
    was (UNDO S1 SOUND), again the preset (REDO). While the browser is open, OCT- still does it.

  SEQ UNDO in the grid's foot is lit while there is something to undo.
- **SEQ held while recording erases after 300 ms** (0.54: 150), so a quick press of SEQ no longer takes a step.
- **SAVE let go with nothing chosen saves the settings**, as a tap does. Until 0.54, SAVE held until the slots showed
  and then let go saved nothing and said nothing. A page turned or a name chosen and no slot: PRESET NOT SAVED.
- **Tap tempo needs three even taps.**
  - The first two say TAP AGAIN.
  - Keys within 200 ms of each other are one tap (a chord).
  - A beat a quarter longer or shorter than the last starts the count again from the last tap.

  A tune played on TEMPO by mistake no longer sets 300 BPM.
- **SEQ held and a white key outside step mode set the length from step 1's page** (1–16), as the manual says. 0.54
  took the page step mode had last shown, so the first key could set 33.
- **Messages fit.**
  - A long message (PRESET QUEUE FULL, STOP TO SAVE) fills the bottom band, with the CPU readout hidden while it shows.
    Until 0.54 its second half, the instruction, was cut.
  - A long preset name in the band is set smaller, or cut, instead of running into VOL.

Faster, with nothing heard changed:

- **The effect runs ECHO and HALL each only while it is used.** With one AMOUNT at 0 nothing goes into that part, and
  once its tail has died it is off.

  On the host, nanoseconds per 256-sample block:

  | Part on | DIGITAL (0.54 → 0.55) | DIRTY TAPE (0.54 → 0.55) |
  | --- | --- | --- |
  | ECHO alone | 5991 → 1284 | 11068 → 5197 |
  | HALL alone | 5952 → 5141 | 10725 → 8008 |
  | both | as before | as before |

  From a cold start, the output of ECHO, HALL, both and TAPE is the same as 0.54's, byte for byte.
- **MIDI clock and the metronome's beat no longer split the render.** A block is cut only at notes and locks; CLOCK,
  START, STOP and the beat are taken at the next cut.
- **The bottom band is redrawn alone** for the load, MIDI in, the volume and a message's end, not the whole screen.
- **The fonts take 34 KB less flash** (`font_trim`: only the glyphs Terykons draws). The screen is the same pixel for
  pixel.

Inside:

- `app.c`:
  - LENGTH: `held_page`.
  - SAVE: `ui.preset_saved` in `save_let_go`.
  - Messages: `band_wide`, `BAND_ROOM` (224 px), `text_fit`.
  - Undo:
    - the browser's snapshot is a `track_sound_t` (`sound_keep`, `sound_put`);
    - the replaced sound: `undo_snd` and `undo_sound`, set by `pb_apply` and swapped by `pattern_undo`;
    - a take: `rec_keep` (`ui.rec_kept`);
    - an erase: `undo_keep` at its start, `ERASE_MS` 300;
    - a plain step off: `step_take_off`.
  - Tap tempo: `TAP_MIN_MS`, the count restarted past ×1.25 or ×0.8, the tempo from the third tap.
  - The render's spans end at `SEQ_EV_ON`, `SEQ_EV_OFF` and `SEQ_EV_LOCK`.
  - `ui.redraw_band`: `draw_bottom` alone.
  - The simulator's `say` and `redraw`, and `expect undo_sound`, `band_frames`, `drawn_since`, `fx_parts`.
- `dsp/grav_fx.cpp`: `echo_live`, `hall_live`, `echo_start`, `hall_start`, `still_live`; the sample loop is
  `echo_chunk<E, H>`, one copy for each part on. `grav_fx_parts` is for the tests.
- `fm1.toml`: `font_trim = true`.
- Tests:
  - `undo.txt` (new, 45 checks): a step off; a take recorded step by step and live; an erase, and a short SEQ that erases nothing; the sound a preset replaced, undone and redone, OCT- clearing it.
  - `tap.txt`: a chord, two taps, an uneven tune, the fastest and slowest.
  - `fx.txt`: each part on and off.
  - `safety.txt`: SAVE let go, PRESET NOT SAVED, the long messages.
  - `hints.txt`: the length outside step mode.
  - `midi.txt`: the band redrawn alone.
  - `screens.txt`: `preset-slots.png` (the current screen) and `screen-undo.png`.
- The manual, in English and Ukrainian: quick start (a new FM-1's HOME has no terricons yet), tap tempo, the erase and
  a take's undo, Undo, the browser's OCT-, SAVE, the effect on and off.

Validation on 18 December 2026:

- All 36 simulator scenarios (`undo.txt` new) and the screenshot script.
- `tests/companion_test.py`.
- The dual-core test (1130 bit-exact comparisons), and the sequencer, pattern bank and preset tests.
- The effect's output compared with 0.54's.

Not yet run on an FM-1: the effect's time on the device (DEBUG) is still to measure.

Device build/compiler checks pass:

| Measure | 0.55.0 | 0.54.0 |
| --- | --- | --- |
| Image | **419884 B** | 451628 B |
| SRAM, as one budget | **444080 / 475136 B** | 443856 / 475136 B |
| RAM code | **4592 B** | 4592 B |
| `.data`+`.bss` | **105928 B** | 105700 B |
| Pool | **333560 B** | 333560 B |
| Free (8192 kept spare) | **31056 B** | 31280 B |
| Package | **616895 B** | 616895 B |

The browser emulator builds too (578709 B of WebAssembly).

Package SHA-256: `221ae943ee5e6c25c2ddd3972cc14bdf65126e677b661175eed11909397bf083`.
