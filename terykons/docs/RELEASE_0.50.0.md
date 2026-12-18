# Terykons 0.50.0 — the tabs

Package: `terykons-0.50.0.fwsc`, identity `FM-1_73005000`. After 0.49.0 (`cd24c90`: against losing work).

![GLO's page under its tabs: GLO, MIDI, USB, SCREEN, DEBUG, GLO filled; the voices, VOICES MONO, VELOCITY ON, METRONOME REC; ID FM-1_73005000](img/screen-glo.png)

For the player:

- **The tabs.** Under the header every page but HOME's terricons shows the pages of its button side by side, the one
  you are on filled in the theme's colour: EDIT's are the selected track's sound pages (OSC or DRUM, the engine's own,
  OUTPUT), GLO's GLO, MIDI, USB, SCREEN and DEBUG, FX's HALL, TAPE and ECHO, ARP's ARP and ARP 2, SEL's MIXER and PAN,
  HOME's HOME and TEMPO; LFO's and ENV's one each. Until 0.49 only the button's blink told which page was shown, slow
  on its first and faster on the next, and GLO's five pages had no name or number on the screen at all.
- **A 6-OP FM's 57 pages** do not fit as tabs: a window of them round the one you are on, `<` and `>` at its ends,
  its place of how many at the right (21/57). An engine with the most of its own (CHORDS: OSC, SHAPE, DETAIL, MIX,
  OUTPUT) fits whole.
- **The track's line** (S1 CHORDS) is small now, under the tabs; on the effect's pages over the sky, where the page's
  name was. GLO's, the mixer's and PAN show every track themselves. The sound pages' number of how many (1/3) is gone:
  the tabs say it.
- **Every page button alike.** GLO, FX and ARP now work as EDIT: from another page the button opens its own (the
  one shown last); on its pages a tap opens the next when let go, round; held, SELECT jumps through them either way,
  and letting go stays there. LFO and ENV have one page each. The bottom band's sound-page hint reads EDIT NEXT TAB,
  EDIT + SELECT JUMP.
- **The buttons' lights.** The open page's button is lit steady, no longer blinking at a speed for each of its pages.
  Blinking means something is going on: EDIT while LOCK mode is on, on every page (until 0.49 EDIT was lit in LOCK,
  and on the sound pages their blink took it over: LOCK on or off could not be told there), REC while recording. FX
  and ARP are half lit while the effect or the selected track's arp is on, on every page (lit until 0.49, and not
  at all on their own pages).
- **The bottom band** no longer says PAGE MIDI at each page change: the tabs show it. A screen reader hears the page
  and its place: PAGE MIDI, 2 OF 5.
- The sound, the patterns, the presets and the settings as saved are as in 0.49.0.

Inside:

- `app.c`: `tab_list` (each button's pages in its order; EDIT's `sound_pages`), `tab_count`, `tab_name`,
  `sound_tab_name` (a sound page's name by its index, `page_name`'s too); `draw_tabs` (all alike wide when every name
  fits, else a window as wide as the names round the open one, its place of how many) and `draw_tab`, at the page's
  top where `draw_track_line` was; `draw_track_line` small, at the knobs' and the arp's pages' top, and the lake's
  sky drawing the track instead of the page's name; `draw_knobs` without the page's name and number, its live icon
  at the right. `page_said` instead of `app_say("PAGE", ...)`: to a screen reader alone, with its place.
  `ui.page_down` and `ui.page_moved`: GLO, FX and ARP open their group as they go down from another page, the next
  page when let go on their own, SELECT a jump while held. `lights()`: the open page's button lit (`page_period`
  gone), LOCK's EDIT blinking at 500 ms, FX and ARP on half lit (`plat_lights_mid`). The simulator's `expect tab`,
  `tabs`, `led.BUTTON` (2 lit, 1 half lit, 0 not).
- `tests/nav.txt` (new): GLO's tabs and its next, GLO held with SELECT both ways and let go, FX round, GLO back to
  the page left, ARP's jump, SEL's and HOME's tabs, EDIT's, LOCK's EDIT lit and half lit in turn on a sound page and
  on GLO, a 6-OP FM's window (21 of 57); what a screen reader hears.

Validation on 18 December 2026: all 31 simulator scenarios (`nav.txt` new), the screenshot script,
`tests/companion_test.py`, the dual-core (1018 bit-exact comparisons), sequencer, pattern bank and preset tests. Not
yet run on an FM-1.

Device build/compiler checks pass: image **439904 B** (0.49.0: 438368), SRAM **441248 / 475136 B** as one budget: RAM
code **4592 B**, `.data`+`.bss` **103092 B** (0.49.0: 103060), pool **333560 B**, **33888 B** free (8192 kept
spare); package **616895 B**. The browser emulator builds too (562435 B of WebAssembly).

Package SHA-256: `fd3c1c99528a5a825220e8c2651b8c0f9d542059b51a8198aeeedfc36a334751`.
