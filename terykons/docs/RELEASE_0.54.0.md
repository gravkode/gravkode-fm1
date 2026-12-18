# Terykons 0.54.0 — hints

Package: `terykons-0.54.0.fwsc`, identity `FM-1_73005400`. After 0.53.0 (`0b9a79a`: locks).

![SEQ held on TEMPO: SEQ HELD, LET GO STEP MODE; KEY LENGTH, REC CLEAR S1, K2 SWING, ALL TRACKS](img/screen-hint-seq.png) ![EDIT held on CHORDS' FILTER page: EDIT HELD; KEY CLEAR ITS LOCKS, SELECT THE SOUND'S PAGES, LOCKS SEQ, HOLD A STEP](img/screen-hint-edit.png)

For the player:

- **SEQ and EDIT tell what they do held.** Hold either for 0.4 s with nothing else pressed: a frame over the page's
  foot lists its keys, and a screen reader hears them once. It goes as soon as one is used, or the button let go; a
  tap shows nothing.
  - **SEQ HELD:** KEY LENGTH, REC CLEAR (the selected track), K2 SWING, ALL TRACKS (where TEMPO, SWING and LENGTH are:
    HOME, the grid, TEMPO), and what letting go does: STEP MODE, THE TRACK, STEP MODE OFF, or THE GRID. None while
    recording live: SEQ held erases there, and the band says ERASE.
  - **EDIT HELD:** KEY CLEAR ITS LOCKS, SELECT THE SOUND'S PAGES, and where the locks are: SEQ, HOLD A STEP (in step
    mode: HOLD A STEP, TURN). Let go after it, nothing happens; 0.53's LOCKS: SEQ, HOLD A STEP on letting go is gone.
  - HOME and SAVE had theirs already (HOME: the patterns, OCT- COPY, OCT+ PASTE, REC CLEAR, SEQ UNDO; SAVE: the slots,
    SELECT NAME, OCT-/+ PAGE, KEY SAVE).
- **SEQ held and a white key sets the LENGTH on every page.** Until 0.53 only in step mode; elsewhere the key played a
  note, or on the mixer muted a track.

Inside:

- `app.c`: `ui.hint` (`HINT_SEQ`, `HINT_EDIT`), set in the main loop's poll once SEQ or EDIT has been held `HINT_MS`
  (400) unused (not with HOME or SAVE held, not SEQ recording live); `hint_rows` its title, LET GO and rows,
  `hint_say` to the reader, `draw_hint` over the page; `list_open` counts it (the page's animations wait under it).
  The length moved from `step_key` to `key_down` (`ui.key_lock` for its key's release); `EDIT_HOLD_MS` gone. The
  simulator's `expect hint`.
- `tests/hints.txt` (new, 59 checks): SEQ's hint on HOME, the grid, the track alone and OSC, gone with a length, with
  K2; the length from HOME's pages and the mixer; EDIT's, gone with SELECT; none for a tap, none recording live, none
  under HOME. `locks.txt`: EDIT held, its hint; `screens.txt`: `screen-hint-seq.png`, `screen-hint-edit.png`.

Validation on 18 December 2026: all 35 simulator scenarios (`hints.txt` new), the screenshot script,
`tests/companion_test.py`, the dual-core (1130 bit-exact comparisons), sequencer, pattern bank and preset tests. Not
yet run on an FM-1.

Device build/compiler checks pass: image **451628 B** (0.53.0: 450444), SRAM **443856 / 475136 B** as one budget: RAM
code **4592 B**, `.data`+`.bss` **105700 B** (as 0.53.0), pool **333560 B**, **31280 B** free (8192 kept spare);
package **616895 B**. The browser emulator builds too (588082 B of WebAssembly).

Package SHA-256: `23910645fe34bb967fffbc4c4badbed612a2bc029715f86c61e04a020226341e`.
