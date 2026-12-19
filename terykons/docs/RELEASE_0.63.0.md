# Terykons 0.63.0 — Bluetooth MIDI

Package: `terykons-0.63.0.fwsc`, identity `FM-1_73006300`. After 0.62.0 (`5f96c56`: conditions and slides) and
`dd22e59` (the demos ELECTRO and HOUSE rebuilt).

This release adds Bluetooth MIDI. Room had to be made for it first: 0.62.0 had 16 KB of RAM free, and the radio takes
about 10. A pass over the whole firmware for that room also found a list of faults, fixed here.

For the player:

- **Bluetooth MIDI:** a computer or a phone plays the FM-1 without a cable, and gets its notes and its clock.
  - GLO's new **BT** page, after USB. K1 to the right turns it on, to the left off. It is off as it comes; SAVE keeps
    it for the next start.
  - The FM-1 shows among Bluetooth MIDI devices as TERYKONS and four digits, this FM-1's own. The page shows the name.
  - The page says where the link is (STARTING, WAITING, CONNECTING, CONNECTED, FAILED) and what to do next. BLUETOOTH
    CONNECTED and BLUETOOTH DISCONNECTED are said as it comes and goes.
  - Out: every message goes to USB and to Bluetooth alike: the keys' notes and pressure, the arp's and the sequencer's
    notes, Start, clock and Stop. In: notes, program changes and the clock from Bluetooth as from USB and the TRS jack.
  - One computer or phone at a time. The FM-1 does not pair: macOS and iOS connect without; a device that insists on
    pairing first does not connect. MIDI alone: no Bluetooth audio, and no Bluetooth keyboard into the FM-1.
  - **Why off as it comes:** an update changes nothing for a player who never asks for the radio.
- **GLO has seven pages:** GLO, MIDI, USB, BT, SCREEN, DEMOS, DEBUG (DEBUG is GLO seven times).
- **The demos ELECTRO and HOUSE are rebuilt** (`dd22e59`). The other four are sample for sample as on 0.62.0.
- **Fixed in the sequencer:**
  - Two steps put on with fingers overlapping: the first went off again when its key was let go. Both stay on.
  - A step stayed held after OCT- or OCT+ in step mode: the next knob edited a step no finger was on.
  - A track cleared while playing kept its locks, its steps' sounds and its slides.
  - A queued pattern coming in: a track with no step in it kept the old pattern's locks and sound for as long as the
    new one played.
  - A long note on a slow track (SPEED) ended at once: its length overflowed.
  - After a pattern of odd length, swing fell on the wrong 16ths.
  - A queued pattern with a tempo of its own played its first notes as long as the old tempo's.
  - A track's SPEED turned while playing stepped between the other tracks' 16ths until STOP.
  - A note recorded live on a slow track got its length in 16ths, not in the track's steps.
  - A ratio condition (1:2 to 8:8) lost its count after 65,536 passes of a track.
- **Fixed in the sound:**
  - 6-OP: a patch whose LFO the key does not reset could break after its voice had rested a while.
  - Sounds saved by 0.37 to 0.51 were refused since 0.58 and gone from their slots. They load again, as they were.
- **Fixed on the screen:**
  - An engine's splash (ALGO): its last two CPU bars stood where the icon is drawn alive, and the icon's next frame
    wiped them. A heavy engine showed three bars at most. The five stand left of the icon now.
  - The whole screen was drawn again on every frame for a tenth of a second after each knob turn.
  - The presets' browser, SEQ held (the pattern's sound): its title said STEP 256. It says ALL STEPS SOUND.
  - A chain of many patterns ran its numbers together; HOME's clouds jumped when the tempo changed.
- The manual's WIDTH: the copy is 4.5 to 9.5 ms late (it said 5 to 9).

Compatibility:

- Settings are the same 1520 B. Bluetooth's switch is a byte that was reserved; 0.62.0 and before leave it alone, and
  settings saved by them come up with Bluetooth off.
- Patterns, sounds and the panel's setup are untouched.
- One more sector of the flash is used, 0xD7000, for what the radio keeps. It was the one free sector between the
  patterns' bank and the store's objects; nothing before 0.63.0 reads or writes it.
- Everything saved before sounds as it did.

Inside:

- **RAM freed, 39,648 B** (16,048 B free on 0.62.0; 55,696 B before the radio went in):
  - `dsp/grav_plaits.cpp`: `kVoiceRam` 16 KB a synth voice, as much as Plaits gives its own (20 KB before: 4 KB of
    each nothing took). 16,384 B of the pool.
  - `fm1.toml`: `main_stack = 8192` (24,320 by default). 16,128 B more in the one budget. `stack_check = true` gives
    the static worst of each stack at every build: the main loop's 6,340 B, the interrupts' 6,216 B of 7,936.
    `ir_pass = "tools/ir_same.py"` (the IR as it is) because the check reads each unit's optimised IR.
  - About 7 KB of `.data` and `.bss`: the store's RAM is one 256-byte page instead of an object's 3,840 B
    (`APP_STORE_BOUNCE`); the copy of the settings as stored (1,520 B) is a checksum (`set_stored_sum`); Beads'
    `lut_ulaw_f` (1 KB) and the lake's sine table are `const`, in the flash; an LFO nothing read is gone; tables
    nothing reads are left out by the link again (below, fm1-base).
- **Bluetooth, 10,016 B of RAM and 45.6 KB of the image:**
  - `fm1.toml`: `ble = true`, `ble_stack = "own"`: fm1-base's own stack, nothing of JieLi's radio libraries linked
    (the build checks it). `ble_pairing`, `ble_central` and `bt_audio` are not set: the three together left 12 KB
    free and wanted the interrupts' stack raised.
  - `app/ble.c`: `app_ble_on` (`APP_BLE_AT_BOOT`, after the settings are read), `bt_turn` (K1), `bt_changes` (the
    link said as it changes), `bt_link`. `set.ble` is the settings' former `rsv_ble`; `BLE_SET_ON` is 2 (1 was 0.8's
    value, kept unread since).
  - `ble/rec.c` (`APP_BLE_STORE`): fm1-base's `plat_ble_rec` in 256-byte records, a magic and a CRC each, one after
    another in the sector 0xD7000. The newest whole one is read; one unchanged is not written; a full sector, or one
    holding something else, is erased first. A static assert keeps the sector clear of the bank and the objects.
  - `MIDI_OUT` is `TO_USB | TO_BLE` wherever the app sent to USB (`app/render.c`, `keys.c`, `midi.c`, `glo.c`); the
    room asked for is the smaller of the links listened to.
  - `app/glo_pages.c` `draw_bt_page`; `app/params.c` `TABS_GLO`; `PAGE_BLE` is 26, after `PAGE_CLICK`.
- **The sequencer** (`seq/seq.c`): a gate summed in 64 bits and capped; swing by the pattern's own 16ths
  (`pat_steps`); the step's length taken again after a queued pattern loads; `rounds` 32 bits. `app/steps.c`:
  `grid_keys`, `grid_was_on` (each key pressed on the grid, and whether its step was on); `speed_turn` sets `sub`
  under the lock. `app/render.c`: `lock_stale` (a pattern came in: each track's locks are dropped once it has rung
  out or its own step comes). `app/keys.c` `track_clear`; `app/record.c` `live_release`, `rec_pos`.
- **Smaller faults:** `app/patterns.c`: an edit's undo is not kept while the demos are being written (`demo_writing`),
  a copy taken while the pattern changed under it is taken again (`copy_gen`), GLO's DEMOS counts all six;
  `app/frame.c`: REC's kept take forgotten with the undo it belonged to; `app/knobs.c` `algo_back` under one lock;
  `app/settings.c`: the 0.16 to 0.18 record's bounds; `app/browser.c`: the pattern's sound cleared with the track's;
  `app/dials.c`: SCREEN's K3 dial, a step's fraction by the track's SPEED; `app/params.c`: 6-OP's COARSE label by the
  controls shown (`controls_shown`); `app/render.c`: a MIDI OFF track no longer goes through its 128 notes at every
  note in the audio interrupt; `dsp/grav_engine.c`: a block that is not a number is silenced (`finite_chunk`), WIDTH's
  lines cleared as it goes off.
- **Plaits** (`vendor/README.md`): `dsp/fm/lfo.h`, the phase of a voice with no patch yet wrapped whole (the 6-OP
  fault's cause); `dsp/fm/dx_units.*` and `dsp/speech/lpc_speech_synth_*`: two tables one entry longer, where Plaits
  read past the last; `Pow2Fast`'s shift in unsigned arithmetic.
- **fm1-base** (the `base/` submodule, branch `terykons`): `tools/build.py` gives the units built through IR their
  `-f` flags at the codegen step too (`-fdata-sections` was lost there, and with it the link's leaving out of unread
  tables); `include/fastmath.h`: a shift in unsigned arithmetic.
- **Leftovers gone:** an empty `usb_turn`, the synth's unused `mod_lfo`, DEBUG's legend drawn below the screen, stale
  comments (LOCK mode, the old GLO order).

Validation on 19 December 2026:

- All 45 simulator scripts pass. New: `tests/bluetooth.txt` (off as it comes, K1, the radio starting, a computer
  connected, the keys', the sequencer's and the clock's messages out to USB and Bluetooth alike, MIDI in from
  Bluetooth, SAVE and a power-on) and `tests/fixes063.txt` (overlapping fingers, a step after OCT+, a track cleared
  while playing). On 0.62.0's code `fixes063.txt` fails six checks.
- The sequencer test: a long slow note's gate, swing after an odd-length pattern, a queued pattern's own tempo. On
  0.62.0's `seq.c` the three fail five checks.
- `tests/ble_rec_test.c` (`run_ble_test.py`): no record, one kept, the newest of several, one unchanged not written,
  a write cut short, the sector full, something else's in it, a failed erase, damage.
- The dual-core test: 1170 bit-exact comparisons, and a 6-OP voice after a rest (`six_op_idle_lfo`). The presets
  test: a 192-byte record read. `tests/companion_test.py`: the settings' 1520 B.
- DUB TECHNO, HYPNOTIC TECHNO, BREAKBEAT and AMBIENT are sample for sample as on 0.62.0.
- AddressSanitizer and UndefinedBehaviorSanitizer: the 45 scripts and the screenshots' script, the unit tests, 24 runs
  of 2,500 random actions each, and 8 more with Bluetooth on, a computer connecting and disconnecting and MIDI coming
  in from it. No report.
- fm1-base's storage test passes, with `APP_STORE_BOUNCE` and without.
- The screens of 0.62.0 and 0.63.0 were compared picture by picture and the sound of the script sample by sample.
  The differences: GLO's seven tabs; three steps the script enters with fingers overlapping, lost on 0.62.0; the
  splash's bars; which frame a picture falls in.
- The screenshot script: a new picture of BT. The pictures of GLO's pages, the splash and the sequencer changed.

Not yet run on an FM-1. That covers the radio itself (the simulator stands in for it), the time its interrupts take
from the sound, the 8 KB main stack (checked statically, not measured), and the store's one-page RAM. Windows and
Android are not tested with it either.

Device build/compiler checks pass:

| Measure | 0.63.0 | 0.62.0 |
| --- | --- | --- |
| Image | **487008 B** | 438764 B |
| SRAM, as one budget | **445584 / 491264 B** | 459088 / 475136 B |
| `.data`+`.bss` | **123432 B** | 120936 B |
| Free (8192 kept spare) | **45680 B** | 16048 B |
| Package | **616895 B** | 616895 B |

The image's 48,244 B more: Bluetooth 45,588 B, the demos 1,456 B, the rest 1,200 B. The app's slot is 581,564 B.

The browser emulator builds too (628536 B of WebAssembly).

Package SHA-256: `55d47d91a02403d7d8989e2e6936cffc25f7b25d6ec3eb6e0d5c5eb52c45edb7`.
