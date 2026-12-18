# Terykons 0.53.0 — locks

Package: `terykons-0.53.0.fwsc`, identity `FM-1_73005300`. After 0.52.0 (`53e7420`: filters).

![Step mode on CHORDS' OSC page: four squares in the header; S1's step 3 held, INVERSION 35 and CHORD 97 locked on it; the 16 steps and STEP in the bottom band](img/screen-lock.png)

For the player:

- **Locks in step mode, on every page.** SEQ's step mode no longer ends when another page opens: on EDIT's sound pages,
  LFO, ENV and the mixer the white keys are still the selected track's steps (OCT- and OCT+ the pages of 16, the black
  keys the tracks). Hold a step and turn a knob: it locks on that step, as LOCK mode's did. A tap puts the step on
  or off, as on the grid; held longer than 0.4 s, or with a knob turned, it stays as it was. On the grid the knobs are
  still the step's notes, VELOCITY and DURATION.
- **LOCK mode is gone.** EDIT held for 0.4 s now says LOCKS: SEQ, HOLD A STEP. Step mode on another page shows four
  squares in the header (the padlock's place) and SEQ blinks; SEQ there goes back to the grid, HOME ends it.
- **More knobs lock:** the filter's RESONANCE and TYPE, FLT MOD's ENV AMT and KEY TRACK, and on the mixer PAN, FILTER and
  RESONANCE, next to VOL and SEND. 23 knobs in all.
- **The mixer's keys always mute and solo**, in step mode too. To lock the mixer's knobs, hold the step on another page
  and press SEL with it held: its locks show on the selected track's strip (LOCK PAN L20, LOCK FILTER LP 4.6K).
- **Recording the knobs:** recording live, hold REC and turn a knob: it locks the step playing, each step a move
  passes. Let REC go and recording goes on; a tap on REC stops it, as before. A knob turned without REC held only
  changes the sound (in 0.52 every knob turned in LOCK mode locked).
- **Undo:** clearing a step's locks (EDIT and its key) and tapping a step with locks off are undone by HOME + SEQ, as
  clearing a track is.
- **Older and newer:** patterns saved before keep their locks. **A Terykons before 0.53** loads a pattern with one of
  the new locks (RESONANCE, TYPE, ENV AMT, KEY TRACK, PAN, the mixer's FILTER and RESONANCE) without any of its locks.

![A step's own sound: the browser for step 3, opened in step mode on the OSC page](img/screen-step-sound.png)

Inside:

- `seq/seq.h`, `seq/seq.c`: `SEQ_LK_RESONANCE`, `SEQ_LK_FLT_TYPE`, `SEQ_LK_ENV_AMT`, `SEQ_LK_KEY_TRACK`, `SEQ_LK_PAN`,
  `SEQ_LK_MIX_FLT`, `SEQ_LK_MIX_RES` (16 to 22). A lock's key keeps its 16 bits: the parameter's low four at 0-3 as
  before, its bank (param >> 4) in bits 13-15, where the track had room for eight; `SEQ_LOCK_KEY`, `SEQ_LOCK_PARAM`,
  `SEQ_LOCK_TRACK`. A bank-0 key is 0.52's, so old patterns read as they were; `seq_locks_valid` checks the parameter,
  and an older firmware, seeing a track past 8, drops the pattern's locks rather than misread them. `seq_lock_clear`,
  `seq_lock_mask` over both banks; the masks 32 bits.
- `app.c`: `ui.lock_mode`, `lock_mode_toggle`, `lock_key` and `ui.mixer_step` gone; `step_key` the white keys in step
  mode on every page but the mixer's (down: held, `held_at`; up: a tap toggles, `STEP_TAP_MS`, unless
  `lock_touched`), `step_put_on`, `step_take_off` (its locks first, kept for UNDO), `held_say`. `lock_param` the new
  pages' knobs, `lock_flt_field`, `lock_top` (TYPE's 0..2), `lock_own` and `render_span` the new locks; `mix_shown` the
  mixer's strips with the held step's locks. Step mode no longer ends on a page change (`input`); `seq_let_go` SEQ
  back to the grid; REC's `rec_down`, `rec_used`, `rec_stop` (a stop on release while recording, a knob with it held a
  lock). The header's four squares; SEQ's blink; EDIT held's hint.
- `tests/locks.txt` rewritten for step mode (114 checks: the grid, OSC, a tap, a hold, EDIT's clear and UNDO, a tap off
  and UNDO, FILTER, FLT MOD, the mixer's five, REC held, a reboot). `soundlock.txt`, `nav.txt`, `safety.txt`,
  `seq.txt`, `tap.txt`, `envlfo.txt`, `filter.txt` and `screens.txt` from LOCK mode to step mode; `seq_test.c` the
  second bank (set, mask, clear, an old firmware's refusal).

Validation on 18 December 2026: all 34 simulator scenarios, the screenshot script, `tests/companion_test.py`, the
dual-core (1130 bit-exact comparisons), sequencer, pattern bank and preset tests. Not yet run on an FM-1: worth
trying a step held across a page change and REC held while recording.

Device build/compiler checks pass: image **450444 B** (0.52.0: 449548), SRAM **443856 / 475136 B** as one budget: RAM
code **4592 B**, `.data`+`.bss` **105700 B** (0.52.0: 105476), pool **333560 B**, **31280 B** free (8192 kept
spare); package **616895 B**. The browser emulator builds too (585216 B of WebAssembly).

Package SHA-256: `c076411a21181429abde2f63db88e543d982c78cefd50787340fd985e8f9cce9`.
