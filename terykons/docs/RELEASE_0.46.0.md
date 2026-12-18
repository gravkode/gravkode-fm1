# Terykons 0.46.0 — the mine at night

Package: `terykons-0.46.0.fwsc`, identity `FM-1_73004600`. After 0.45.0 (`6c4df1e`: the new base).

![HOME at night, in the simulator: the moon, the stars, a ribbon of light waving, the sheaves turning, the winding house's windows lit](img/home-night.gif) ![HOME by day, in the simulator: a blue sky, the sun, clouds drifting, smoke from the chimney](img/home-day.gif)

For the player:

- **HOME redrawn: a Donbas mining town.** The terricons stand in two rows on a plain, the four drum tracks behind
  (smaller, in the haze), the four synth tracks in front, bigger than before; rocky spoil heaps, each its own height
  and shape, growing as their tracks sound. Behind them the mine: a headframe whose two sheaves turn while the song
  plays (an eighth of a turn a beat), a smaller headframe and a gallery up to the big one, a chimney smoking by day,
  and the winding house, its windows lighting up at night a few at a time. At night a yellow ribbon of light waves
  across the sky with the synth tracks' sound, and the horizon flares rose at each kick. The drawings are in the brand
  book, `docs/brand`, after the language of Yan Ptushko's murals (credited there).
- **HOME is home, EDIT is the sound.** HOME goes to the terricons from every page, and from them to TEMPO and back:
  two pages, no longer five or more. EDIT opens the selected track's sound pages (OSC, the engine's other pages,
  OUTPUT; a drum's DRUM, SHAPE, OUTPUT), on the one shown last; EDIT again the next, held with SELECT a jump. LOCK mode
  is EDIT held for 0.4 s; EDIT held with a white key still clears that step's locks. HOME held with a white key still
  picks the pattern.
- **AMBER MONO,** an eleventh THEME (GLO's SCREEN): the whole screen in shades of one amber, an old terminal's, the
  scene, the icons and the tracks' colours too, each by its brightness. The other ten change only the theme's colours
  as before.
- **SKY is DAY or NIGHT.** SKY OFF (black) is gone; settings that had it come back NIGHT.
- **A backup over USB, and a librarian.** The sixteen patterns, the 64 user sounds and the settings are files a
  computer can read and write: the site's companion page (<https://gravkode.github.io/gravkode-fm1/companion/>,
  Chrome or Edge) backs them all up in one zip and puts them back, or one at a time (a pattern to another number, a
  sound to another FM-1). Only while stopped. A file comes in whole or not at all; the pattern on screen is loaded
  again; settings restart the FM-1 once the computer has been quiet for 3 s. Manual, section 9.
- **396 MHz, by choice.** DEBUG's K3 picks the CPU's clock from the next start: 360 (as it comes) or 396, a tenth
  more time for a heavy patch; SAVE keeps it. It is past JieLi's rating for mass production and not yet measured with
  Terykons on an FM-1, so it is off unless chosen. A start that fails is followed by one at 360 (fm1-base's boot
  guard). DEBUG shows the clock (MHZ) and the scene's drawing time (HOME, in µs).
- Nothing else changes: the sound, the sequencer and the saved work are as in 0.45.0. The settings' record is the
  same size; a byte reserved before holds the clock's choice (0.45's settings load at 360).

Inside:

- `ui/scene.c`: HOME's scene, the sky and the plain drawn by code, the mine from sprites (`ui/scene_sprites.h`, made
  by `ui/gen_scene_sprites.py` from `docs/brand/sprites`), the terricons in two rows, the tallest of each row first.
- AMBER MONO through a new fm1-base hook, `APP_BLIT_FILTER`: `app_blit_filter(px, n)` gets each strip's pixels just
  before they go to the screen (`device/gfx.c`'s `cv_blit` and `cv_blit_from`).
- `ram_layout = "packed"`: the RAM code, `.data`/`.bss` and the pool share one budget (`base/device/app_packed.ld`),
  so what one leaves the others can use: 42688 B free now, with 8 KB kept spare.
- `files.c`: fm1-base's companion files (`companion = true`, `APP_FILES`): `pattern01`..`pattern16` (6192 B, or 4140
  for a pattern saved by 0.18..0.34 and not since), `preset01`..`preset64` (192 B), `settings` (1476 B). A pattern
  comes into a free slot of the patterns' bank and counts only once its CRC over the flash matches (`bank_ext_*`), the
  older copy then stale; a sound through the presets' log (`preset_store_write`); settings checked (size, magic,
  engines, octave, brought up to date on a copy) before they are stored, then `plat_restart`. Refused while playing
  or while the bank writes (`app_file_busy`). Deleting a pattern empties it (and a backup's empty pattern is
  deleted so); a sound slot can't be emptied, and a backup's empty slot is left as it is. fm1-base's own backup (`backup = true`) can't hold them: it takes store
  objects up to 3840 B, and Terykons keeps its patterns and sounds in its own flash areas.
- `APP_CPU_396`: `app_cpu_396()` reads the settings' clock byte at the start, before fm1-base's set-up.
- `audio_ahead` stays off: no dropout seen that needed it, and it would add 5.8 ms of latency.
- fm1-base's site: an app's own front page (`site/index.html`, Terykons' designed page) in place of the text one, the
  installer in English and Ukrainian (`site_language = "uk"`), Fira Sans' Cyrillic for it.

Validation on 18 December 2026: all 30 simulator scenarios (`basic.txt`: DEBUG's K3 saved and read back as the start
reads it), the screenshot script, `tests/companion_test.py` (new: the 81 files listed and read, a pattern copied to
another number, the pattern on screen loaded again, a wrong CRC, a damaged pattern, a bad engine and a wrong size
refused, busy while playing, a pattern deleted, a whole backup taken and put back, settings in and the restart after
3 s of quiet, the patterns and sounds as put back after it), the dual-core (1018 bit-exact comparisons), sequencer,
pattern bank and preset tests; fm1-base's installer, companion page and site tests. On an FM-1 with macOS (a build of
the same code before its version number): it runs; `fm1_companion.py` lists the 81 files; a whole backup read (seven
files with data: five patterns, a sound, the settings), every file's CRC matching the FM-1's, and put back into the
simulator, every file read back the same after its restart (140 BPM, pattern 7, the night scene). 396 MHz is not
measured on the FM-1 yet.

Device build/compiler checks pass: image **431952 B** (0.45.0: 413120), SRAM **432448 / 475136 B** as one budget: RAM
code **4592 B**, `.data`+`.bss` **94292 B**, pool **333560 B**, **42688 B** free (8192 kept spare); package
**616895 B**. The browser emulator builds too (540686 B of WebAssembly).

Package SHA-256: `7452990c7115a25cc6182e3d4cb22d6c3720e80e93138cb18724aa8e9fcd0897`.
