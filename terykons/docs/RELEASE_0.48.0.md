# Terykons 0.48.0 — the names

Package: `terykons-0.48.0.fwsc`, identity `FM-1_73004800`. After 0.47.0 (`06423a6`: the pond).

![The presets' browser over HOME: CHORDS' BAKHMUT, CHASIV YAR, INIT framed, OLEKSANDRIVKA, MARINKA](img/screen-browser.png)

For the player:

- **The sounds named after Donetsk oblast.** Every sound is named after a place of Donetsk oblast, Ukraine: a town,
  a settlement or a village, its Ukrainian name in Latin letters (Ukraine's official transliteration). The factory
  sounds have theirs: WAVESHAPE's OLHYNKA, KRAMATORSK and MAKIIVKA, FM's SVIATOHIRSK, SHAKHTARSK and MARIUPOL, CHORDS'
  OLEKSANDRIVKA, MARINKA and SHYROKYNE, and so on, 81 places for 27 engines; each engine's first stays INIT.
- **SAVE names the sound.** With SAVE held, SELECT picks the name from 145 places, AMVROSIIVKA to ZUHRES, round; the
  slots' top shows it (SAVE AS BAKHMUT, its footer SELECT NAME). The white key saves under that name, and the next
  place is offered for the next save. SAVE held and let go after turning SELECT saves nothing. Sounds saved before
  0.48 keep their names (USER 01 to USER 64).
- **SEQ while recording.** Recording live, a tap on SEQ no longer ends it (until 0.47 it did, into step mode):
  recording goes on, and the bottom band says HOLD SEQ TO ERASE while playing, REC ON REC TO STOP while stopped. SEQ
  held while playing erases, as before.
- **DURATION.** A step held in step mode, K3 is its DURATION, how many steps its notes last; the knob and the bottom
  band said LENGTH, the name of the track's own length on HOME.
- **HOME is HOME.** The page of the terricons is called HOME everywhere (until 0.47 its name was SEQ). Step mode is
  still called SEQ.
- **SEL back where you were.** SEL from step mode, then through the mixer and PAN, comes back to step mode as it
  was. From a track's sound page (a drum's SHAPE, say) with another track chosen in the mixer, it comes back to that
  track's sound page, not to the first track's.
- The sound, the patterns and the settings are as in 0.47.0; the presets' record is the same size.

Inside:

- `presets/places.h` (new): the 145 places, A to Z, each with its Ukrainian name and its kind in a comment. A saved
  sound keeps its place's number, so new places go at the end once released.
- `presets/presets.h`: the record's spare byte `mod_rsv` is `place` now (places.h's number + 1; 0 none; 0xFF in
  records from before 0.37, whose tail was erased, also none). `preset_places` and `preset_place` give the list;
  `preset_title` names a user sound by its place when it has one, else by its stored name (the place's first ten
  letters are stored as the name too).
- `presets/presets.c`: the factory table names each sound after a place; the bass sounds are marked in it (`FB`)
  instead of found by name (BASS, SUB).
- `app.c`: `ui.place` (SELECT with SAVE held in `select_turn`, drawn in `draw_preset_slots`, saved by
  `preset_save_slot`); `seq_let_go` leaves recording alone; `sel_follow` keeps `ui.mixer_step` and returns to the
  track's sound page (`sound_activate`); PAGE_SEQ renamed PAGE_HOME, `page_name` says SEQ for step mode. The
  simulator's `expect place`.
- `tests/names.txt` (new): the factory names, SAVE with SELECT, the wrap, saving nothing, PAGE HOME, DURATION, SEL from
  step mode and from a drum's SHAPE, SEQ tapped while recording. `presets.txt` and `browser.txt` hear OLHYNKA.

Validation on 18 December 2026: all 29 simulator scenarios (`names.txt` new), the screenshot script,
`tests/companion_test.py`, the dual-core (1018 bit-exact comparisons), sequencer, pattern bank and preset tests (120
factory sounds). Not yet run on an FM-1.

Device build/compiler checks pass: image **436656 B** (0.47.0: 434224), SRAM **432448 / 475136 B** as one budget: RAM
code **4592 B**, `.data`+`.bss` **94292 B**, pool **333560 B**, **42688 B** free (8192 kept spare); package
**616895 B**. The browser emulator builds too (553756 B of WebAssembly).

Package SHA-256: `ef102d9db8651dcef3a342ed602b00ba48c314e18d25fb49955557b21e42e1b8`.
