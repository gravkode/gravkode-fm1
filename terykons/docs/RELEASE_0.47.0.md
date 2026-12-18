# Terykons 0.47.0 — the pond

Package: `terykons-0.47.0.fwsc`, identity `FM-1_73004700`. After 0.46.0 (`c72b2a6`: the mine at night).

![The lake while the pattern plays, in the simulator: HALL, then ECHO; the terricons and the mine across the pond, mirrored in it, the notes dropping into the water, the echoes following, the tail rippling](img/fx-lake.gif)

For the player:

- **The effect's pages drawn as HOME.** HALL, TAPE and ECHO show a pond in HOME's mining town: HOME's rocky
  terricons in their places, smaller, the drum tracks' on the far bank and the synth tracks' in front on the shore,
  each growing as its track sounds, its colour on its rim. Far off on the horizon stands the mine, a chimney and
  HOME's headframe, its sheaves turning while the song plays. All of it is mirrored in the water, swaying with MOD
  while the water moves, and the horizon flares at each kick. SKY now holds here too: the moon and the stars by
  night, the sun and two clouds by day. The rings on the water are the effect's, as before (the drops, the echoes,
  the tail, QUALITY's medium); by day they are drawn darker than the bright water. Until 0.46 the lake had the
  terricons' outlines, at night only.
- **AMBER MONO first, and as it comes.** THEME (GLO's SCREEN) starts at AMBER MONO, then TEAL, AMBER, CYAN, ICE,
  GREEN, LIME, VIOLET, PINK, RED and MONO. A new FM-1, or settings whose THEME was never turned, come up in AMBER MONO;
  settings saved with a theme chosen keep it (TEAL chosen stays TEAL).
- The show and the logo at power-on are as in 0.46. Nothing else changes: the sound, the sequencer and the saved
  work are as in 0.46.0; the settings' record is the same.

Inside:

- `ui/scene.c`: `scene_lake` draws the pond (the sky, the far mine, the far bank, the two rows of terricons, the
  water's mirror row by row from the canvas itself, `cv_get`); `sc_far_mine` draws the mine far off, HOME's
  headframe sprite at half its size (each pixel the average of four), its two sheaves drawn turning;
  `sc_turn_follow` turns the sheaves for HOME and the pond alike. The terricons' places (`SC_BX`, `SC_FX`, `SC_VAR`)
  are shared with HOME.
- `app.c`: `draw_ridge` and the old lake's terricon tables are gone; the FX page draws its scene in a band of the
  canvas (`cv_band`). The rings by day blend into the water (`lake_px`); by night they glow as before.
- `APP_PALETTE` is 10 (AMBER MONO), first in `THEME_ORDER`. The simulator's script verb `theme N` sets the theme
  at once (the pictures: `tests/screens.txt` takes them in TEAL, each track in its colour).

Validation on 18 December 2026: all 30 simulator scenarios (`theme.txt` rewritten for the new order and the new
default), the screenshot script, `tests/companion_test.py`, the dual-core (1018 bit-exact comparisons), sequencer,
pattern bank and preset tests. The show and the logo are pixel for pixel 0.46.0's in the simulator. Not yet run on an
FM-1: the pond's drawing time there is not measured.

Device build/compiler checks pass: image **434224 B** (0.46.0: 431952), SRAM **432448 / 475136 B** as one budget: RAM
code **4592 B**, `.data`+`.bss` **94292 B**, pool **333560 B**, **42688 B** free (8192 kept spare); package
**616895 B**. The browser emulator builds too (550947 B of WebAssembly).

Package SHA-256: `c8ed9fb91c553f93114a3785903b55bf978b85d4fa4d05f528ea8d31c39cf3c3`.
