# Terykons 0.44.1 — the newer FM-1s

Package: `terykons-0.44.1.fwsc`, identity `FM-1_73004401`. After 0.44.0 (`eea7653`: the show).

FM-1s sold since autumn 2026 (mostly on AliExpress; the FM-1 / M-VAVE logo under the screen) differ in two parts,
and Terykons up to 0.44.0 handled neither:

- **Their flash chip**, a UC25HQ80 (JEDEC `B3 60 14`) in place of the Puya P25Q80 (`85 60 14`), with the same
  commands. Terykons knew only the Puya, so on those units it kept nothing: SAVE stayed in RAM until power-off, the
  patterns could not be written, and an update could not start from Terykons. Both chips are known now
  (`device/fm1_flash_ok.h`, after fm1-base e75b072 by Laurens).
- **Their screen** needs M-VAVE's own setup of the ST7789V panel (porch, gate, VCOM, the supplies, 60 Hz, both gamma
  curves); with the reset's values it shows washed-out colours, no reds, or nothing. Terykons now sends the whole
  setup, in M-VAVE's order, on every FM-1 (`bsp/boards/fm1/fm1_lcd_init.h`, after felucca-bsp#54 by Drew Robinson,
  found by Jake Handy), and so does the update loader's screen (UPDATING, the bar). The first FM-1s look the same
  with it. The panel's clock is as before (60 MHz), as upstream keeps it.

Also `bsp/tools/fm1_rescue.py` (writing the stock firmware back over the chip's update mode) takes the UC25HQ80.

Nothing else changes: the sound, the pages and the settings are as in 0.44.0.

A newer FM-1 already on Terykons 0.44.0 or older may not start an update from Terykons: hold REC while switching it
on (the chip's update mode) and install from the browser.

Validation on 17 December 2026: all 29 simulator scenarios, the screenshot script, fm1-base's platform tests (the
template's Bluetooth expectations fail as before). Device build/compiler checks pass: image **409328 B**, RAM
**94244 / 98304 B**, pool **332968 / 344064 B**; the update loader 8421 B; package **611577 B**. Not tried on a newer
FM-1 (none at hand); on a first FM-1 the screen is to be checked after installing.

Package SHA-256: `2f4a9a8a9ddfc93a3b05f6aa6177215970f2f84bdc18bfe38c1f49b16e4ef16a`.
