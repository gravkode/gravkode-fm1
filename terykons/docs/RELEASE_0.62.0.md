# Terykons 0.62.0 — conditions and slides

Package: `terykons-0.62.0.fwsc`, identity `FM-1_73006200`. After 0.61.0 (`0a93e7c`: body and clean).

This release takes the rest of the list the demos left (0.57): the sequencer's locks and length, velocity on the filter,
mono synths, values shown as bare numbers, and no view of the load while composing.

For the player:

- **A step's condition** (step mode, a step held, ALGO): whether it plays this time through the track.
  - ALGO left: a chance, 95 % down to 5 %, drawn each time.
  - ALGO right: a ratio, 1:2 to 8:8. A:B plays on the A-th of every B passes (1:2 the first of two, 3:4 the third of
    four). Further right: 1ST (only the first pass after PLAY) and NOT 1ST (every pass but the first).
  - In the middle: ALWAYS, as before. A step that doesn't play this time leaves its locks too. The screen says COND 50%.
  - **Why:** a pattern was four bars at most and the same every time. A 1:8 fill on a 16-step track now comes back once
    every eight bars.
- **SLIDE** (a step held, K4): the step's locks are reached gliding over 1 to 64 of the track's steps, from the values
  sounding before, instead of at once. TYPE, CURVE, RANGE and a step's sound still change at once. The glide ends when
  it arrives or when the track's next step plays.
  - **Why:** automation went from note to note in jumps.
- **A lock without a note keeps the rest.** A step that is off and has locks changes only what it locks; the locks of
  the step that played before stay. Before, it replaced them all, so a filter move under a locked MORPH lost the MORPH.
- **ALL locks: every step at once.** SEQ held on a page that locks, a knob turned: the lock is on every step of the
  selected track (ALL FOLD 45). It is one lock, however long the track; a step's own lock goes over it.
  - SEQ held and PRESET: the track's sound for the whole pattern; a step's own sound goes over it.
  - SEQ held, then EDIT: the track's ALL locks cleared (HOME + SEQ undoes it).
  - **Why:** a lock lasted only to the next note, so a sound held over a pattern cost a lock on every step, and 512
    ran out.
- **16 step sounds** in a pattern instead of 8 (a 17th: 16 SOUNDS A PATTERN).
- **A track's SPEED** (SEQ held, K3 where LENGTH is): its step a 16th, an 8th, a quarter or a half. A 64-step track at
  1/2 lasts 32 bars. The pattern lasts as long as its slowest track.
- **VEL** (FLT MOD, K3, 0 to 100 %, 2 a detent): the velocity on a synth track's filter.
  - VEL takes the cutoff down, up to four octaves at 100, and each note's velocity lifts it back, all the way at 127.
  - VEL alone brings the filter in. Locks on a step, kept by SAVE and in a user preset.
  - Measured in the simulator (S1, WAVESHAPE, the meter's peak): a note at velocity 20 peaks at 29 with VEL 0 and at 20
    with VEL 100; one at 127 peaks at 189 either way.
  - **Why:** velocity reached only the level, so accents had no brightness.
- **WIDTH** (the PAN page, K2, a synth track's, OFF or 1 to 100 %).
  - The track's sound is delayed 4.5 to 9.5 ms. The delay drifts at 0.31 Hz and up, a little faster for each next
    track. That copy is added to the left and taken from the right, scaled to the track's pan on each side.
  - In the centre the two sides sum back to the track as it was, so it is safe in mono. OFF is the track as it was,
    sample for sample.
  - Saved with the settings; not locked on a step.
  - In the simulator, S1 at WIDTH 60 differs between its sides by up to 2002 (of 32767) in a block; at OFF by 0.
  - **Why:** every synth voice was mono in the centre: the demos' mixes were about 10 dB narrower than the reference
    tracks.
- **Values by name.**
  - A 6-OP FM bank's HARMONICS (PATCH) shows the patch's name (SOLID BASS, CS 80) until its pages are edited.
  - SPEECH's HARMONICS shows the bank: VOWELS, SAM, LPC, COLORS, NUMBERS, LETTERS, NATO or SYNTH. In a word bank,
    MORPH shows the word (RED, ALPHA, MACHINE).
  - Locks and the screen reader show and say the same.
- **The load while composing.**
  - SELECT's list of the tracks shows each track's share of the block's time at its right, red from 25 %.
  - ALGO's splash shows the engine's weight in five bars (amber at four, red at five).
  - The weights come from the simulator's times for one voice and a held note, relative to the lightest:

    | Bars | Engines |
    | --- | --- |
    | 1 | SPEECH, SYN KICK |
    | 2 | ANALOG, NOISE, SNARE, HI-HAT, VA VCF, CHIPTUNE, SYN SNARE |
    | 3 | WAVESHAPE, GRAIN, WAVETABLE, CHORDS, SWARM, KICK, PHASE DIST, TERRAIN, STRING MCH, RING HAT |
    | 4 | MODAL, ADDITIVE, STRING, 6-OP FM 1, 2 and 3 |
    | 5 | FM 2-OP, PARTICLE |

- **Stopping** brings a track's own knobs back once its sound has died away, not at once. A ringing tail keeps the
  sound it began with.

From the same list, looked into:

- **SYN KICK at DECAY 75 "falling, then rising again after 100 ms"** (noted while the demos were built) is not in the
  sound. Measured as peaks over 25 ms, its envelope falls steadily at every TONE, DECAY, PUNCH, SWEEP and DRIVE tried,
  the HYPNOTIC demo's settings included. The rise was in the measure: windows of 10 ms are shorter than one period of
  its ~50 Hz body, so their level swung up and down.

Compatibility:

- Sounds, settings and patterns saved before load and sound as they did: VEL 0, WIDTH OFF, SPEED 1/16, no conditions,
  no slides, no ALL locks.
- The six demos are sample for sample as on 0.61.0. Each was recorded for 14 s, alone, from a fresh start, against
  0.61.0's simulator.
- A step that locks without a note now keeps the step before's locks, so a pattern that relied on such a step
  resetting the other knobs sounds different. None of the demos does.
- **Going back to an older Terykons:**
  - A pattern with a VEL lock, a condition, a SLIDE or an ALL lock loads there without any of its locks. A Terykons
    since 0.53 refuses locks on a parameter it doesn't know.
  - Every track plays at 1/16 there, whatever its SPEED: the two bits a track were the pattern's reserved bytes.
  - A sound saved with VEL is not loaded by 0.61 (the byte's top six bits must be 0 there).
  - Settings from 0.62 load; VEL and WIDTH are dropped, past the end of 0.61's settings.

Inside:

- `seq/`:
  - `SEQ_LK_VEL`, `SEQ_LK_COND`, `SEQ_LK_SLIDE` (`SEQ_LK_PARAMS` 31).
  - Conditions: `SEQ_COND_PROB` 1..19, `SEQ_COND_RATIO` 20..36, `SEQ_COND_FIRST`, `SEQ_COND_NOT_FIRST`;
    `seq_cond_pass` (a per-sequencer `rnd`; each track's passes in `rounds[]`), `seq_cond_text`.
  - ALL locks: params 64 and up of the same lock key (`SEQ_LK_ALL`), step `SEQ_STEP_ALL` in the API;
    `seq_lock_mask_all`, `seq_lock_clear_all`. `seq_lock_clear(track, -1)` leaves them.
  - SPEED: `pat.speed`, two bits a track, in the former `lock_rsv`; `seq_track_div`, `sub[]` for a slow track's 16ths,
    the gate as long as its steps, `seq_length` in the song's 16ths.
  - `SEQ_EV_LOCK` carries whether its step plays a note (`vel`).
- `app/render.c`: a step with a note sets its locks alone (the pattern's under them), and one without merges. A SLIDE
  glides the knobs it locks from `lock_now` over `len` samples (`slide[]`). The pattern's locks and sound are in
  `lock_pat` and `snd_pat`. A stopped track is unlocked once it no longer rings.
- `app/voices.c`: `STEP_SOUNDS` 16 (`STEP_SOUND_SLOTS` 32); the order of what a knob is: a slide, a step's lock, the
  pattern's, the track's own.
- `dsp/grav_engine.c`:
  - `flt_vel` (semitones added to a voice's cutoff by its velocity).
  - `width` and `width_run`: four 512-sample lines, `width_buf`, cleared when a track's WIDTH comes on. WIDTH forces
    the panned path.
  - `grav_track_load[8]`, each track's voices timed in the render.
- `dsp/grav_plaits.cpp`: `grav_fm_patch_name`, `grav_engine_cost`.
- `presets/`: VEL is stored as VEL/2 in bits 2..7 of `env_curve` (`preset_vel`, `preset_vel_put`). `preset_valid`
  takes up to 50 there.
- `app/state.c`: `settings_t` gains `trk_vel[4]` and `width[4]`, 1520 B (`SET_SIZE_061` 1512); they are set to 0 on
  loading anything shorter.
- `app/params.c`: `osc_name` gives the patch's, the bank's and the word's names; `SPEECH_WORDS` are LPC's word banks
  as Plaits has them.
- The simulator's queries: `lkallN`, `lkpatN`, `speed`, `sliding`, `width`, `trk_vel`, `load.N`, `seq_rounds`,
  `usb_diff`.

Validation on 19 December 2026:

- All 43 simulator scenarios.
  - The new `tests/cond.txt`:
    - 95 % and 5 % counted over passes, and the clamp at each end;
    - 1:2 hitting every other pass, 1ST and NOT 1ST, back to ALWAYS;
    - SPEED 1/8 hitting half as often;
    - an ALL lock (ALL FOLD 45) under a step's lock with a SLIDE 4, a lock without a note merged;
    - the slide heard between 45 and 80;
    - the locks after STOP, SEQ + EDIT clearing the ALL lock and leaving the step's.
  - The new `tests/vel.txt`:
    - VEL's soft and hard notes, the filter running on VEL alone, its lock;
    - WIDTH's sides apart over USB and none on a drum track, both kept by SAVE across a restart;
    - 6-OP FM 1's patch names, SPEECH's eight banks and their words;
    - a track's load measured.
  - `pan.txt` turns K2 (WIDTH) and back. `locks.txt` and `soundlock.txt` now expect the merged lock without a note
    and the tail kept after STOP.
- The sequencer test now also checks:
  - lock events with and without a note;
  - 1:2, 3:4, 1ST and NOT 1ST over eight passes, with no other notes;
  - 50 % about half of 400;
  - SPEED 1/8;
  - ALL locks: set, refused for COND and SLIDE, kept apart from the steps', last in the pool, cleared alone.
  Its checks after the count-in now count as failures too (they printed but passed before).
- The dual-core test: 1170 bit-exact comparisons (40 new, VEL and WIDTH on one core and two). WIDTH 60 puts the sides
  apart; WIDTH 0 leaves them alike.
- The presets test (VEL kept by `preset_env_put`, refused past 100), `tests/companion_test.py` (the settings' 1520 B).
- The screenshot script: new pictures of WIDTH, a step's COND and SPEECH's names. The FLT MOD, PAN, splash and tracks
  pictures changed with VEL, WIDTH, the CPU bars and the load column; the step's knobs show BANK SYNTH by name.

Not yet run on an FM-1. The load column is measured on the device's own clock, and the simulator shows dashes there.
The splash's bars are a fixed table.

Device build/compiler checks pass:

| Measure | 0.62.0 | 0.61.0 |
| --- | --- | --- |
| Image | **438764 B** | 432268 B |
| SRAM, as one budget | **459088 / 475136 B** | 446208 / 475136 B |
| `.data`+`.bss` | **120936 B** | 108056 B |
| Free (8192 kept spare) | **16048 B** | 28928 B |
| Package | **616895 B** | 616895 B |

The 12880 B more RAM:

- WIDTH's four lines, 8192 B;
- 16 more step sound slots, about 3 KB;
- the slides, the pattern's locks and the sequencer's passes.

The browser emulator builds too (621219 B of WebAssembly).

Package SHA-256: `756397ca949a4f21c9c4891000ecf60f04ed3efe3f8de36351cf5edd1723cf68`.
