# Terykons 0.49.0 — against losing work

Package: `terykons-0.49.0.fwsc`, identity `FM-1_73004900`. After 0.48.0 (`b981848`: the names).

![HOME held: the sixteen patterns, under them OCT- COPY, OCT+ PASTE, REC CLEAR and SEQ UNDO](img/screen-patterns.png)

For the player:

- **ALGO remembers.** Until 0.48 one ALGO detent set the track's extra controls (EDIT's pages after OSC) back to AUTO,
  and turning back did not bring them. Now an engine left with its extra controls turned or a preset on keeps them,
  two engines a track, the latest; ALGO back on it brings them back, and its preset's name (OLHYNKA, or OLHYNKA* if the
  sound was edited). Engines turned through on the way, left as they came, are not kept and push nothing out. An
  engine not kept comes as before: its extra controls AUTO, the preset CUSTOM. Kept in RAM, not across a restart.
- **SAVE: the slots first.** SAVE held and a white key pressed before the slots show (300 ms) no longer saves unseen:
  it shows them and says KEY AGAIN TO SAVE; pressed again, it saves.
- **Paste and clear ask first.** HOME held, OCT+ (PASTE) or REC (CLEAR) now says PASTE INTO 2? OCT+ AGAIN or CLEAR
  PATTERN 1? REC AGAIN, its hint lit at the grid's foot; pressed again, HOME still held, it acts. HOME let go or a
  pattern picked in between, nothing is done. COPY (OCT-) is as it was.
- **Undo.** HOME held, SEQ brings the pattern back as it was before its last paste, clear or a track's clear (SEQ held,
  REC): UNDO PATTERN 1; again, it is done again (REDO), and so on. SEQ UNDO at the grid's foot is lit while there is
  something to undo. It lasts while that pattern plays: another pattern picked, or a chain moving on, and it is gone
  (UNDO NOTHING). Kept in RAM, not across a restart.
- **LOCK in the header.** While LOCK mode is on, a padlock in the theme's colour sits in the header between PLAY or
  STOP and the battery, on every page: the mixer's, PAN, the effect's and the arp's too, where the bottom band has no
  room for LOCK.
- The sound, the patterns, the presets and the settings as saved are as in 0.48.0.

Inside:

- `app.c`: `algo_kept` (each track's two engines left, their controls, preset and its *), `algo_keep` and `algo_back`
  around `algo_turn`; `key_down` saves a slot only once `ui.preset_shown`; `ui.confirm` (the button asking),
  `pattern_paste(ask)` and `pattern_clear(ask)`; `undo_pat` (6192 B), `undo_keep` before a paste, a clear or
  `track_clear`, `pattern_undo` swapping it with the pattern (so again is REDO), `undo_of` dropped once another
  pattern plays; `draw_patterns`' foot four hints in the small font; `draw_header`'s padlock. Both kept things are
  cleared at power-on (the simulator's `reboot` too). The simulator's `expect controls_auto`, `undo`, `confirm`.
- `tests/safety.txt` (new): ALGO away and back (an extra control, three engines through, a factory sound, an edited
  one), SAVE's key before the slots, CLEAR asked and let go, cleared, UNDO, REDO, PASTE asked, UNDO NOTHING on another
  pattern, a track's clear undone, the padlock on HOME and the mixer. `copy.txt` presses PASTE and CLEAR twice.

Validation on 18 December 2026: all 30 simulator scenarios (`safety.txt` new), the screenshot script,
`tests/companion_test.py`, the dual-core (1018 bit-exact comparisons), sequencer, pattern bank and preset tests. Not
yet run on an FM-1.

Device build/compiler checks pass: image **438368 B** (0.48.0: 436656), SRAM **441216 / 475136 B** as one budget: RAM
code **4592 B**, `.data`+`.bss` **103060 B** (0.48.0: 94292; the undo's pattern and ALGO's two engines a track),
pool **333560 B**, **33920 B** free (8192 kept spare); package **616895 B**. The browser emulator builds too (557823 B of WebAssembly).

Package SHA-256: `77e65cab096fa8b4be8581f2bc4d39e16e70a0796b2892b5e130817cc47b1f94`.
