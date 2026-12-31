# terykons: the firmware

Terykons' app, on fm1-base (the repository's root). What it is and does: the root [README.md](../README.md) and
the manual, [docs/MANUAL.md](docs/MANUAL.md) (in Ukrainian [docs/MANUAL.uk.md](docs/MANUAL.uk.md)).

| File | What |
| --- | --- |
| `app.h` | The app's settings (name, block size, the store's objects, APP_OVERLOAD) and its half of the contract with the platform |
| `app.c` | The app: its headers, then its parts (`app/`, with `ui/icons.c`, `ui/scene.c` and `files.c` among them) included in order into one unit, after the platform in fm1-base's unity build: a part sees all that the parts before it declare. Their order is the code's: moving code from one part to another moves nothing in the firmware (0.56's split left it the same to the byte) |
| `app/` | The app's parts, in their order. The state: `state.c` (the constants, the settings record and its older layouts, the patterns' copy, undo and chain, the pages), `ui.c` (`ui`: the keys and knobs as read, messages, redraws, recording, step mode, hints). The sound: `voices.c` (the events to the audio interrupt, a step's sound and locks looked up), `midi.c` (0.76: controllers in kept for the main loop, pitch bend, pressure, the sustain pedal), `render.c` (the audio interrupt's side: `app_render`, `render_span`, the metronome's click), `demos.c` (the factory music, 1.7: six styles, a demo and a song each, unpacked a pattern at a time from `factory_packed.h`, which `music/pack.py` makes; the old demos' sums), `settings.c` (the defaults, older records brought up to date, `settings_load`, `app_init`: a new FM-1's demos), `sound.c` (a track's sound as its pages show it, `preset_apply`, `sound_keep` and `sound_put`), `browser.c` (the presets' browser, 1.14: by kind; a step's own sound chosen, a preset saved). The controls: `params.c` (the sound's pages and their knobs, a lock on a held step), `ble.c` (0.63: Bluetooth MIDI: whether it is on, the radio's record handed to `ble/rec.c`, GLO's BT: `bt_turn`, the link said as it changes: `bt_changes`), `bt_audio.c` (1.10: the mix to Bluetooth headphones, GLO's BT AUDIO: `phones_turn`, what the link does said: `phones_changes`, its buffers lent by ECHO's line), `beside.c` (1.10: the banks and pictures that lie in the flash beside the image, checked at power-on), `glo.c` (GLO's pages; the theme's `mono_set`, `app_blit_filter`), `steps.c` (step mode: `step_key`, the locks: `lock_turn`, `held_say`; SEQ's knobs; 0.77: a step copied and pasted, `step_copy`, `step_paste`, a track doubled, `length_double`), `patterns.c` (queue, copy, paste, clear, `pattern_undo`, chains; 0.77: a track copied and pasted, `track_copy`, `track_paste`, a pattern reloaded, `pattern_reload`; a pattern's own effect in as it comes, `pattern_fx_in`, kept as turned, `pattern_fx_keep`; GLO's DEMOS: `demos_turn`, each written as a save goes), `record.c` (recording: `chord_done`, `live_note`, `rec_keep`), `cc.c` (0.76: controllers in set the knobs, or lock the step playing while recording live: `midi_cc`), `own.c` (1.3: a pattern's own sounds and mixer, `pown`: the song's kept while they play, taken in at its first step, `pown_change`, a ringing track later, `pown_due`; into its slot and back, `pown_save`, `pown_load`), `pattern_own.c` (1.3: PATTERN's four parts turned, `part_turn`; the patterns with something of their own, `patterns_own`), `mixer.c`, `performance.c` and `live_controls.c` (1.14: LIVE, held open with FX: its four knobs and eight effects, its keys), `clear.c` (1.13: a track or a pattern cleared), `scale.c` and `keys_page.c` (1.12: scales and chords), `random.c` (1.2: RANDOM; 1.11: EUCLID), `song.c` (1.5: the song, its rows played, edited, recorded live and kept in two sectors of their own), `link.c` (1.6: Ableton Link: the steps put on the session's beat each block, starts at its bar, GLO's LINK, the networks' record), `keys.c` (a page opened, the lights, tap tempo, `key_down`), `buttons.c` (REC, PLAY, SAVE and SEQ let go; 0.77: the settings saved stopped and quiet, `settings_autosave`), `knobs.c` (ALGO, every encoder, `input`). The screen: `track_icons.c`, `text.c` (`app_say`, `speak`), `dials.c` (a knob as a dial, its own redraw), `home.c` (the tracks' look, the sky: `draw_sky`, `draw_moon`), `splash.c` (HOME drawn, the splash), `lake.c` (the FX pages' lake, ARP's ladder), `live_view.c` (LIVE's page), `grid.c` (SEQ's grid, roll and drum steps; the mixer's, PAN's and FILTER's strips), `overlays.c` (the hints, SAVE's slots, the presets' list), `glo_pages.c`, `pattern_page.c` (1.3: HOME's PATTERN; 1.5: SONG's rows), `bands.c` (the header and the bottom band, each page's), `draw.c` (`draw`, `frame_changes`: the least redrawn that shows a change, `ui.redraw_band` the band alone), `frame.c` (`app_frame`, DEBUG over SysEx). The simulator: `host.c` (its commands and what `expect` reads) |
| `synth/` | The voices (`synth.c`: four shared out among the synth tracks S1..S4, each MONO with legato, POLY or none, and one for each drum track D1..D4; 0.72 UNISON, a note a stack of the track's voices in a row, `uni` and `uni_n` its voice's place in it; the shedding), the envelope (`envelope.c`: 0.58 its SUSTAIN and CURVE EXP, the decay and the release falling by a factor, `envelope_curve`; SUSTAIN turned glides), the LFO, the event queue from the main loop to the audio interrupt |
| `sound/` | Engine control/page metadata, native FM byte mapping and validation; AUTO follows the original macros |
| `presets/` | 216 factory sounds (195 of them offered since 1.14: a synth track's KICK, SNARE and HI-HAT are for patterns from before) including Club, Warm and Industrial; a 64-slot expanded preset log (200-byte sounds since 0.52, with the filter; 0.71: 216 bytes with CHARACTER and SUB, 0.72 with UNISON and the filter's model too, kept in the same 15 bytes, a sound without any of them still saved in 200, as 0.70 reads it; 192- and 184-byte ones read as before), indexed in flash with a bounded pending queue, CRC/commit and compaction tests. (0.70) The three banks are edited in `three.h` and kept packed in `three_packed.h` (`three_pack.h`: each sound's control values only up to its last one set, 6 KB instead of 19); after a change to `three.h` run `python3 terykons/tools/pack_three.py` (`tests/three_pack_test.py` fails until then) |
| `seq/` | The sequencer (`seq.c`): 64 steps, length, chords, tempo, swing, MIDI clock out and in, a track put from another (0.77: `seq_track_put`) or doubled (`seq_track_double`), its locks with it, the next pattern in at the pattern's end (0.57: one with a tempo and an effect of its own, a demo's, plays with them, 1.3 the song's back after it, `song_bpm`: `SEQ_PAT_TEMPO`, `SEQ_PAT_FX`, the effect's values in the tracks' spare bytes, `seq_pat_fx`); each block's events at their sample offsets, on a 24-sample grid (`app.c` renders between them); the synth tracks' arpeggiators on the song's ticks (0.34); a pattern's parameter locks, a pool of 512, and each step's lock event before its notes (0.35); a step's sound one of them, `SEQ_LK_SOUND` (0.51: `seq_lock_set_sound`, `seq_lock_sound`); a synth track's CUTOFF, `SEQ_LK_CUTOFF` (0.52, the sixteenth); 0.53's seven more (RESONANCE, FLT_TYPE, ENV_AMT, KEY_TRACK, PAN, MIX_FLT, MIX_RES) in a second bank (0.58: SUSTAIN, CURVE after them; 0.59 RANGE; 0.60 a drum's CLICK, COLOR), the key's top three bits (`SEQ_LOCK_KEY`, `SEQ_LOCK_PARAM`, `SEQ_LOCK_TRACK`: param bits 0-3 and 13-15, step 4-9, track 10-12; a bank-0 key as before, and older firmware takes a bank-1 key for a track past 8 and drops the pattern's locks). The patterns' bank in the flash (`bank.c`): 16 patterns in 32 slots of 8 KiB, saved a page at a time into erased slots, the older copies erased when quiet, 1.3 a pattern's own sounds and mixer after it in its slot (`bank_own`, up to `BANK_OWN_MAX`; the pattern's own size in its head unchanged, so older versions read it); 0.62: a step's condition (`SEQ_LK_COND`: a chance, a ratio on the track's passes `rounds[]`, the first pass, `seq_cond_pass`), its SLIDE (`SEQ_LK_SLIDE`), a lock on every step (`SEQ_STEP_ALL`, kept as params 64 and up: `seq_lock_mask_all`, `seq_lock_clear_all`), a track's SPEED (`pat.speed`, two bits a track, `seq_track_div`; the pattern as long as its slowest track), and each lock event says whether its step plays a note |
| `ble/` | (0.63) What Bluetooth keeps (`rec.c`: fm1-base's `plat_ble_rec`, through `APP_BLE_STORE`): 256-byte records, each a magic and a CRC, one after another in a sector of its own, 0xD7000, the only one free between the patterns' bank and the store's objects. The newest whole record is the one read; one unchanged is not written again; a full sector is erased and begun again |
| `tools/` | `ir_same.py` (0.63): the build's IR pass, the IR as it is (`stack_check` reads each unit's optimised IR); `pack_three.py` (0.70): `presets/three_packed.h` from `three.h`, every sound unpacked again and compared byte for byte before the file is written |
| `dsp/grav_engine.c` | The render: each voice through its engine, a synth track's filter (0.52) and its envelope, the mixer's filter on its track (0.52: `svf_run`, a TPT state-variable filter, each voice its own state), the mix through the effect, MASTER, the soft limiter, sleeping voices; 0.62: a filter's VEL (`flt_vel`, the cutoff lifted by each voice's velocity), a synth track's WIDTH (`width_run`: its sound through a drifting 4.5..9.5 ms line, added to the left and taken from the right, at its pan), and each track's share of the block's time (`grav_track_load`); 0.71: a synth track's CHARACTER and SUB before its filter (`voice_character`: a band-limited sub-oscillator an octave or two down, then DRIVE's curve, WARM, TUBE, TAPE or DIRTY, its loops in SRAM, `chr_run`; its level made up to the undriven sound's, `chr_level`: the curve's makeup from the track's measured level, what is left measured out slowly; `drift_run`: each voice's slow random pitch, timbre and cutoff, worked out with the block, the same on one core or two), none at 0; 0.72: UNISON, each voice of a stack its DETUNE, its SPREAD about the track's pan and 1 / sqrt(the stack's voices) of the level; the filter's models, LADDER and ACID (`ladder_run`: four TPT one-pole stages in a ring solved without a sample's delay, their input through a soft clip at a headroom, the bass made up, ACID heard after three stages) and DIRTY (`dirty_run`: the SVF, its band's integrator clipped), in SRAM, each voice its own state; 0.73: DRIVE's curves, CHARACTER's and MASTER's, at twice the rate (`os_up`, `os_down`: Laurent de Soras' polyphase half-band IIR each way, 4 coefficients, each voice and each side its own state; DIRTY's clip through its antiderivative, `clip_adaa`; a curve turned on or off crossed from the dry sound over a chunk), MASTER's controls a chunk at a time (`color_gains` at its ends, straight between) |
| `dsp/grav_plaits.cpp` | Plaits' 24 engines: their table (names, trigger modes, levels), each voice its own (its track's; a drum voice's, in a small slot, one of the three drums), rendered 12 samples at a time; 0.62: a 6-OP patch's name (`grav_fm_patch_name`) and an engine's weight, 1 to 5, from the simulator's times (`grav_engine_cost`) |
| `dsp/grav_drums.h` | The drum voices' drums (0.19): Plaits' drum models, the one chosen rendered, with the DRUM and SHAPE pages' knobs (the kick's PUNCH, SWEEP and DRIVE apart, where Plaits folds them onto HARMONICS); 0.60: the CLICK page's CLICK and COLOR, a burst of noise the same on every hit, through a band pass, over the drum past the kick's TONE filter (`Drum::Click`; kept in the drum's `grav_controls_t` AUX and TUNE, which a drum had no use for); 0.61: its K3, a snare's BODY (the drum SNAPPY takes away given back) and HI HAT's CLEAN (its 808 VCA made linear), the voice's HARMONICS: the drum track's third OSC byte, Plaits' HARMONICS before and unread since 0.19 (`settings_t.drum_body` 1 says which; settings saved before load with it 0); the kit's hats TONE 85 and CLEAN 100 (`DRUM_OSC`, `DRUM_K3`) |
| `ui/icons.c` | The engines' icons (0.20), drawn by code from the time, the engine's knobs and its track's notes; one line on each engine (included by `app.c`, after `app/browser.c`) |
| `ui/scene.c` | HOME's scene (0.46): the sky, the mine (headframes, winding house, gallery, chimney, drawn from `ui/scene_sprites.h`, which `ui/gen_scene_sprites.py` makes from the brand book's sprites) and the terricons in two rows; the effect's pond (0.47, `scene_lake`): the same terricons and the mine far off, mirrored in the water (included by `app.c`, after `app/home.c`) |
| `files.c` | The companion's files (0.46): the patterns, the user sounds and the settings read and written by a computer over USB (fm1-base's `APP_FILES`; the site's companion page backs them up and puts them back) (included by `app.c`, after `app/draw.c`) |
| `dsp/cuts.inc` | LIVE's effects (1.14): the finished mix kept in ECHO's line and played back a sixteenth at a time while a key is held: four patterns of cuts two bars long, two loops, a reverse, a tape stop; the patterns' table and the counts are `cuts.h`'s |
| `dsp/grav_fx.cpp` | The effect (0.32): ECHO, a delay in time with the tempo, and HALL, Beads' reverb (`dsp/grav_reverb.h`), coloured by TAPE's QUALITY (Beads' media); in mono, the sends in, the dry round it; each part run only while it is used (0.55: `echo_live`, `hall_live`, `echo_chunk<E, H>`), off (and free) once nothing goes into it and its tail has died. It measures what is sent in and HALL's tail for the FX pages' lake (0.33) |
| `dsp/bus.h`, `dsp/bus.inc` | (1.4) The master bus after MASTER's saturation, for the stereo mix alone (included by `grav_engine.c`): GLUE, a stereo-linked compressor (the level read above 80 Hz, a soft knee, its makeup from what music of the usual level loses at that setting, AUTO's release a fast and a slow follower), and EQ, two shelves and a bell (TPT state-variable filters, both sides in one loop in SRAM); nothing run while GLUE is 0 and the bands are flat: the mix bit for bit |
| `dsp/grav_libc.c` | The C library functions the FM-1's link lacks (`fabsf`, `sqrtf`, `abs`, `memmove`) |
| `vendor/` | Plaits, Beads' reverb engine and tape, stmlib, libc++ and newlib headers: [vendor/README.md](vendor/README.md) |
| `fm1.toml` | Build and site settings: name, identity, the DSP units, their flags, the fonts trimmed (0.55: `font_trim`), the site's tagline and credits |
| `words.tsv` | The screen reader's words |
| `tests/` | `run_all.py` runs everything that needs no FM-1. The simulator's scripts (`*.txt`): what each checks is in its first lines; `screens.txt` and `icon_sheet.txt` make the manual's and the README's pictures. `seq_test.c` (the sequencer) and `bank_test.c` (the patterns' bank on a flash of its own: a save cut short, damage, wear), `presets_test.c`, `bus_test.c` (GLUE and EQ), `ble_rec_test.c` (Bluetooth's record), `dual_core_test.cpp` (the sound the same to the bit on one core and on two), each with its `run_*_test.py`; `companion_test.py` (the companion's files against `terykons_host --serve`); `migrate/` (`run_migrate_test.py`: flash images that 0.45.0 to 1.3.0 wrote, read as they read them; `make_images.py` makes them again from the tags). `live_audio.py`: LIVE's DJ filter on the mix and not on the tracks' inputs. By hand: `ram_audio.py`, `tone_check.py` and `transitions.py` (two builds compared), `sound_audit.py` (the factory sounds' levels); on the FM-1 `hardware_dual_core.py`, `hardware_env.py` |
| `docs/` | The manual, in English and Ukrainian (MANUAL.md, MANUAL.uk.md; the site shows both, manual/ and manual/uk/), and its pictures (`docs/img/compose.py` makes the README's from them; `docs/img/panel.py` draws the labelled panel, panel.png and panel.uk.png) |
| `site/` | The site in six languages: [site/README.md](site/README.md). `site/build.py` makes it, `site/publish.sh` puts it on the internet |
| `tools/` | `pack_three.py` (the factory banks packed), `pack_beside.py` (what lies in the flash beside the image), `ir_same.py` (a step of the device build: small helpers that the RAM code calls are made part of it) |

## Build, test, install

Version 0.14 renders on both cores, with the DEBUG page (GLO's last: GLO, MIDI, USB, BT, BT AUDIO, LINK, SCREEN, DEMOS, DEBUG; on them K4 goes to the next); since 0.14.1 the effect runs on the second core,
a chunk behind the voices.
K1 switches one/two-core processing; K2 clears peaks and counters. See
[the debug guide](docs/DUAL_CORE_DEBUG.md) for measurements, automated tests and the device checklist.

From the repository's root (cloned with its submodules: `git clone --recursive`):

    export JIELI_TOOLCHAIN="$HOME/.jieli/toolchain" AC79_SDK="$HOME/fw-AC79_AIoT_SDK"
    python3 base/tools/build.py terykons                     # terykons/build/terykons.fwsc (Bluetooth MIDI, Wi-Fi and Ableton Link on fm1-base's own stacks)
    python3 base/tools/build.py terykons --host              # the simulator
    python3 terykons/tests/run_all.py                        # every test that needs no FM-1, about half a minute
    python3 base/tools/build.py terykons --web               # the browser emulator: terykons/build/emu/
    python3 base/tools/fm1_install.py terykons/build/terykons.fwsc

The JieLi toolchain is Linux x86-64: on macOS each tool runs in Docker (Docker Desktop running). The build needs
Python with Pillow (the fonts).

## Release and site

    python3 base/tools/build.py terykons --release 0.52.0    # terykons/build/terykons-0.52.0.fwsc, identity FM-1_879005200
    python3 base/tools/build.py terykons --web
    sh terykons/site/publish.sh 0.52.0 terykons/build/terykons-0.52.0.fwsc   # built and checked, terykons/build/site-new; YES after it publishes
    node terykons/tests/install_page_test.mjs terykons/build/site-new        # its install page in Chrome, against a stand-in FM-1

The firmware hubs (0.74): the repository's root holds `fmhub.json`, the card The Firmware Hub reads from the default
branch (its `what` in English, at most 300 characters; `image` the 240 × 240 `terykons/docs/img/card.png`, retaken
by `tests/screens.txt`; `video` a minute of SMOULDER filmed in the simulator, `terykons/docs/video/terykons-minute.mp4`), and `firmware.json`, a copy of the release build's `terykons/build/firmware.json` for
RemoteFM1 and M-Flasher. A release on GitHub carries the `.fwsc` and that `firmware.json`; the hub takes each new
one by itself. fm1.toml's `id_prefix` is FM-1_879 (FM-1_73 until 0.73, shared with other firmwares) and
`usb_serial_id` keeps the old one in the USB serial number, so computers keep the FM-1 as the same device.

## The pictures

    python3 base/tools/build.py terykons --host --release 0.52.0   # (so GLO shows the version and identity)
    terykons/build/host/terykons_host terykons/tests/screens.txt terykons/docs/img
    python3 terykons/docs/img/compose.py
    python3 terykons/docs/img/panel.py         # the labelled panel (after screen-playing.png; macOS for its Cyrillic)

## USB audio on the bench

Terykons is an app on fm1-base (`base/`, gravkode/fm1-base's `terykons` branch: upstream with C++ units in the build,
`plat_audio_debug`, `APP_PALETTES` and the USB audio below; felucca-bsp inside it, gravkode/felucca-bsp's `terykons`
branch). USB audio is fm1.toml's `usb_audio_channels = 10` with `usb_audio_in_host_clock`: every channel the app's
(`PLAT_USB_CH_ALL`), the render's block resampled to the computer's clock by a job on the second core
(felucca-bsp `UA_MC_HC`; fm1-base's `tests/uac_mc_hc_test.c`). Since 0.64 `usb_serial = true`: a serial
number from the chip's ID, the USB audio configuration's digest mixed in, so a computer knows the FM-1 as a device of
its own (without one macOS knew it by its USB port and kept the first name it saw there, Felucca on many). A bench
build sends sawtooths on the tracks' inputs (3 to 10) instead of the tracks, each frame a value of its own; recorded
on a Mac, every frame is checked (lost, repeated or changed on the way):

    FM1B_UAC_SAW=1 python3 base/tools/build.py terykons
    python3 base/tools/fm1_install.py terykons/build/terykons.fwsc
    python3 tools/uac_check.py --record 20

`tools/uac_record.swift` records any input as the macOS driver hands it over (`uac_check.py` builds and runs it).

## Notes

- The FM-1 runs no C++ static constructors: a C++ object with a vtable can't be a static; `dsp/grav_plaits.cpp`
  builds the engines in place (placement new). Constant tables are fine.
- Plaits' engines run 12 samples at a time, always (the 6-op FM depends on it), through a FIFO per voice.
- (1.8) Only STRING, SPEECH and PARTICLE want 16 KB: `dsp/grav_plaits.h` `GRAV_BIG_PLACES` 2 such places are shared by the
  four synth voices with two small ones, which are enough for every other engine; `voices_room` (`dsp/grav_engine.c`)
  gives and takes them. 21,504 B less of the pool than four big ones.
- (1.8) `cache_ram_ways = 2`: 8 KB of the CPU's data cache as RAM, for the undo's two copies (`CACHE_RAM`, `app/state.c`).
  Without it (`plat_cache_ram()` not OK) no undo is kept and RANDOM says NO MEMORY; the rest works (`tests/cache_ram_test.py`).
- (1.8) The factory music is not in the image: `music/pack.py region` makes 24 KB of it, the package's `extras` put it at
  `0xF1000..0xF7000` (`app/demos.c` `factory_music`, checked by its CRC). The simulator and the browser have it compiled in
  (`app/factory_bits.h`); `tests/music_flash_test.py` reads it as an FM-1 does.
- (1.10) Nor are the 6-OP FM engines' three banks (`0x93000..0x97000`) and the factory banks with HOME's pictures
  (`0xF7000..0xFC000`), with SPEECH's six banks of words after them where they fit (1.11 one, 1.16 all):
  `tools/pack_beside.py` makes both regions and `app/beside_packed.h`, their places and CRCs (`write` after a change to
  `presets/three_packed.h`, `ui/scene_sprites.h` or the banks; `check`), `app/beside.c` finds them. 31 bytes are left over.
- (1.10) Bluetooth audio out: `bt_audio = true`, `bt_audio_mem = "app"`, on fm1-base's own stack. About 39 KB of the image.
  25,696 B of its RAM is the end of ECHO's line, lent while it is on (`grav_fx_echo_lend`, `plat_bta_mem`): the packets' queue,
  the receptions' ring, the SBC encoder's memory and the radio engine's table, which alone stays the radio's until the power goes
  (`APP_BTA_KEPT`, `plat_bta_mem_kept`). The rest, about 6.5 KB, is static. The SBC
  frames are encoded in the render, on the core with less to do (`bt_audio_jobs`, `dsp/grav_engine.c` `encode`), a frame
  the second core did not finish by the feed. `tests/bt_audio.txt`, `tests/dual_core_test.cpp`.
- The engines' RAM and each synth voice's slot are in the pool (`.pool`, PLAT_POOL): about 60 KB for four voices
  (0.63: 16 KB of RAM a big place, as much as Plaits gives its own; 20 KB before, 4 KB of each nothing took). The
  effect's echo (96 KiB) and reverb (64 KiB) are there too (0.32; Beads' delay and reverb before, its 25 KB
  processor in `.bss`).
- The SRAM is one budget (`ram_layout = "packed"`), 491,264 B once the main loop's stack has its 8,192 (0.63:
  24,320 by default; `stack_check` gives its static worst, 6,340, and the interrupts', 6,216 of 7,936). 0.63: RAM
  code 4,964 B, `.data`+`.bss` 123,432 B, the pool 317,176 B; 45,680 B free, 8,192 kept spare.
- Bluetooth MIDI (0.63): `ble = true`, `ble_stack = "own"`, fm1-base's own stack, nothing of JieLi's linked (the
  build checks). About 10 KB of RAM and 46 KB of the image. Off until GLO's BT turns it on (`set.ble`, the settings'
  former reserved byte; `APP_BLE_AT_BOOT`). Not built in: pairing and Bluetooth MIDI devices (central).
- Ableton Link (1.6): `wifi`, `wifi_stack = "own"`, `link`, `wifi_ap`, `usb_net`; the protocol is base/link/ (GPL-3.0-only: so
  is the firmware as a whole). About 46 KB of the image and 14 KB of RAM, paid for by `boot_pack` (the RAM code and `.data`
  LZMA-packed), `unity_opt = "z"` (the app for size; the DSP stays -O2) and, from 1.6 to 1.9, an app slot up to 0x97000.
  Since 1.9.1 the slot is the ordinary one, up to 0x93000: Skiff and FMini-1 take no other (`tests/package_test.py`). `pool_spare = 4096`: 4 KB
  kept free, not the usual 8. Its record (LINK, OVER, the networks) is in two sectors at `0xEF000`, 512-byte slots with a CRC;
  older versions never read it. The main loop reads and answers its packets, so a long frame gives it turns
  (`link_yield`: between a frame's strips and HOME's terricons; without them HOME answered a ping after 2 s, not 10 ms).
- Expanded user presets (0.22) use a 32 KiB log at `0xE5000..0xED000`, indexed in place.
  A sound is 216 bytes (184 until 0.71); each 256-byte record commits its CRC header last. Fifteen records per sector leave the
  final page erased for loader compatibility. Eight RAM pending slots; compaction evacuates before erasing.
  The old object 2 bank at `0xDE000/DF000` stays intact for resumable import. Settings append eight control
  blocks to the compatible 92-byte prefix (1,764 bytes in all by now). The controls themselves: the manual's
  [Advanced sound pages](docs/MANUAL.md#advanced-sound-pages).
- The patterns (0.18) are in the flash's data area, 0x97000..0xD7000 (`seq/bank.c`), read in place: the audio
  interrupt copies the next one in at the pattern's end, so RAM holds only the one playing. A save writes a page
  (256 bytes) at a time with the interrupts off for each, into a slot erased beforehand; erasing (tens of ms with
  the sound stopped) waits until nothing has sounded for 3 s.
- `-fdata-sections` (`fm1.toml`): each table its own section, so the link leaves out those nothing reads (Beads'
  synth mode's 100 KB of wavetables; 0.32 reads its sine alone).
