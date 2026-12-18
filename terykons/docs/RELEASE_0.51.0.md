# Terykons 0.51.0 — a step's own sound

Package: `terykons-0.51.0.fwsc`, identity `FM-1_73005100`. After 0.50.0 (`3bedf07`: the tabs).

![LOCK mode, CHORDS' step 3 held and PRESET turned: the browser for the step, STEP 3 SOUND, ALL ENGINES; SPEECH's SHYROKYNE, INIT, YALTA framed, HORLIVKA, SLOVIANSK; STEP YALTA in the bottom band](img/screen-step-sound.png)

For the player:

- **A step's own sound.** Hold a step (or several) and turn PRESET: the presets' browser opens for the step, not
  the track: STEP 3 SOUND at its top (STEP 3 +2 with three held), OWN SOUND first, then every sound the track can
  play, engine after engine, starting on the step's sound. Each one chosen is the step's at once and heard while the
  step is held. The step then plays that sound, another engine's too, until the track's next step that plays or
  locks, as a parameter lock does; its other locks apply over it. It works in LOCK mode (EDIT held 0.4 s) and in
  step mode (SEQ). Elektron's machines call this a sound lock.
- **Putting it back.** OCT- puts the held steps' sounds back as they were when the browser opened; OWN SOUND takes a
  step's sound off; EDIT held and the step's white key clears its locks, its sound with them. Letting the steps go
  closes the browser.
- **The track's own sound is untouched:** its knobs, its preset, SAVE, and the browser for the track (PRESET with no
  step held) are as before. VOL, SEND, PAN and the arp stay the track's on a step with a sound of its own.
- **Saved with the pattern**, a lock of its step. Up to 8 different sounds in one pattern (a ninth: 8 SOUNDS A
  PATTERN). A sound saved again in its user slot plays as saved. The next pattern's sounds are ready before it comes
  in, from its first step.
- **The step's sound's knobs.** While a step with a sound of its own is held, the sound pages show that sound: its
  engine in the header (lit) and under the tabs, its pages as the tabs, its knobs' names and values with the step's
  locks over them, its icon, and STEP and its name in the bottom band instead of PRESET. A knob that can lock locks
  from the sound's value; the others only show it (LOCK NOT ON THIS PAGE). EDIT still goes through the track's own
  pages; OSC and OUTPUT are the sound's, the engine's own pages by their place (one the sound lacks: --).
- A step held in LOCK mode says its sound: STEP 3 LOCKS 2 YALTA.
- The sound, the presets and the settings as saved are as in 0.50.0. **A pattern with a step's sound, loaded by a
  Terykons before 0.51, loads without any of its locks** (an older one does not know the new kind of lock).

![The step held again: SPEECH's OSC page, its tabs OSC, SHAPE, DETAIL, OUTPUT; SPECIES 35 and BANK 97 locked over it, PHONEME 20 its own](img/screen-step-knobs.png)

Inside:

- `seq/seq.h`, `seq/seq.c`: `SEQ_LK_SOUND`, a lock whose value is the preset's id (0..67) and its spare byte the
  engine; `seq_lock_set_sound`, `seq_lock_sound`. The pattern's layout and size are unchanged.
- `app.c`: `step_sound[8]`, the sounds the pattern's steps name (and the queued pattern's) read from the presets by
  `step_sounds_update` in the main loop (again when the pattern, its locks, the one queued or a user slot changes;
  each copied in under the lock); `snd_seq` set by the audio interrupt's lock event, `snd_heard` by `sound_hear`
  for the step held; `render_span` takes a step's sound's engine, OSC, tune, shapes, controls and (when it has them)
  LFO and envelope over the track's. The browser's step mode: `pb.step`, `PB_OWN` first, `step_sound_open`,
  `step_sound_set`, cancel per step. `sound_shown`, `engine_shown`, `controls_shown`, `osc_shown`, `pages_shown`,
  `sound_page_shown` for the pages (navigation stays on the track's `sound_pages`); `lock_own` from the step's
  sound. The simulator's `expect sound_lock.N`, `sound_lock_engine.N`, `snd`, `snd_ready`, `pb_step`, `pb_sel`,
  `engine_shown`, `shown.N`.
- `tests/soundlock.txt` (new): a sound chosen in LOCK mode and heard, on into another engine's, playing in turn with
  the track's own, OCT- back, OWN SOUND off, saved and rebooted, the queued pattern's sounds ready from its first
  step, step mode, cleared with EDIT and the key; the step's sound's knobs, tabs and pages. `seq_test.c`: the sound
  lock set, read, out of range, removed. `screens.txt`: `screen-step-sound.png`, `screen-step-knobs.png`.

Validation on 18 December 2026: all 32 simulator scenarios (`soundlock.txt` new, 74 checks), the screenshot script,
`tests/companion_test.py`, the dual-core (1018 bit-exact comparisons), sequencer, pattern bank and preset tests. Not
yet run on an FM-1: worth listening for a click when a step changes the engine as it plays, and for the CPU on a step
that brings in a 6-OP FM.

Device build/compiler checks pass: image **443788 B** (0.50.0: 439904), SRAM **442816 / 475136 B** as one budget: RAM
code **4592 B**, `.data`+`.bss` **104660 B** (0.50.0: 103092), pool **333560 B**, **32320 B** free (8192 kept
spare); package **616895 B**. The browser emulator builds too (574460 B of WebAssembly).

Package SHA-256: `a0d24a4b4a07b740624d5c4df7c24a3b565af9ab513c7ff03db00777d585da1a`.
