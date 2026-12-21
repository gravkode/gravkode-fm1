# terykons: the firmware

Terykons' app, on fm1-base (the repository's root). What it is and does: the root [README.md](../README.md) and
the manual, [docs/MANUAL.md](docs/MANUAL.md) (in Ukrainian [docs/MANUAL.uk.md](docs/MANUAL.uk.md)).

| File | What |
| --- | --- |
| `app.h` | The app's settings (name, block size, the store's objects, APP_OVERLOAD) and its half of the contract with the platform |
| `app.c` | The app: its headers, then its parts (`app/`, with `ui/icons.c`, `ui/scene.c` and `files.c` among them) included in order into one unit, after the platform in fm1-base's unity build: a part sees all that the parts before it declare. Their order is the code's: moving code from one part to another moves nothing in the firmware (0.56's split left it the same to the byte) |
| `app/` | The app's parts, in their order. The state: `state.c` (the constants, the settings record and its older layouts, the patterns' copy, undo and chain, the pages), `ui.c` (`ui`: the keys and knobs as read, messages, redraws, recording, step mode, hints). The sound: `voices.c` (the events to the audio interrupt, a step's sound and locks looked up), `midi.c` (0.76: controllers in kept for the main loop, pitch bend, pressure, the sustain pedal), `render.c` (the audio interrupt's side: `app_render`, `render_span`, the metronome's click), `demos.c` (five factory demos built from step grids and sounds, each with its tempo and its effect, its filter sweeps a lock a note; their sums), `settings.c` (the defaults, older records brought up to date, `settings_load`, `app_init`: a new FM-1's demos), `sound.c` (a track's sound as its pages show it, `preset_apply`, `sound_keep` and `sound_put`), `browser.c` (the presets' browser, a step's own sound chosen, a preset saved). The controls: `params.c` (the sound's pages and their knobs, a lock on a held step), `ble.c` (0.63: Bluetooth MIDI: whether it is on, the radio's record handed to `ble/rec.c`, GLO's BT: `bt_turn`, the link said as it changes: `bt_changes`), `glo.c` (GLO's pages; the theme's `mono_set`, `app_blit_filter`), `steps.c` (step mode: `step_key`, the locks: `lock_turn`, `held_say`; SEQ's knobs; 0.77: a step copied and pasted, `step_copy`, `step_paste`, a track doubled, `length_double`), `patterns.c` (queue, copy, paste, clear, `pattern_undo`, chains; 0.77: a track copied and pasted, `track_copy`, `track_paste`, a pattern reloaded, `pattern_reload`; a pattern's own effect in as it comes, `pattern_fx_in`, kept as turned, `pattern_fx_keep`; GLO's DEMOS: `demos_turn`, each written as a save goes), `record.c` (recording: `chord_done`, `live_note`, `rec_keep`), `cc.c` (0.76: controllers in set the knobs, or lock the step playing while recording live: `midi_cc`), `own.c` (1.3: a pattern's own sounds and mixer, `pown`: the song's kept while they play, taken in at its first step, `pown_change`, a ringing track later, `pown_due`; into its slot and back, `pown_save`, `pown_load`), `pattern_own.c` (1.3: PATTERN's four parts turned, `part_turn`; the patterns with something of their own, `patterns_own`), `mixer.c`, `song.c` (1.5: the song, its rows played, edited, recorded live and kept in two sectors of their own), `link.c` (1.6: Ableton Link: the steps put on the session's beat each block, starts at its bar, GLO's LINK, the networks' record), `keys.c` (a page opened, the lights, tap tempo, `key_down`), `buttons.c` (REC, PLAY, SAVE and SEQ let go; 0.77: the settings saved stopped and quiet, `settings_autosave`), `knobs.c` (ALGO, every encoder, `input`). The screen: `track_icons.c`, `text.c` (`app_say`, `speak`), `dials.c` (a knob as a dial, its own redraw), `home.c` (the tracks' look, the sky: `draw_sky`, `draw_moon`), `show.c` (HOME drawn, the show, the splash), `lake.c` (the FX pages' lake, ARP's ladder), `grid.c` (SEQ's grid, roll and drum steps; the mixer's, PAN's and FILTER's strips), `overlays.c` (the hints, SAVE's slots, the presets' list), `glo_pages.c`, `pattern_page.c` (1.3: HOME's PATTERN; 1.5: SONG's rows), `bands.c` (the header and the bottom band, each page's), `draw.c` (`draw`, `frame_changes`: the least redrawn that shows a change, `ui.redraw_band` the band alone), `frame.c` (`app_frame`, DEBUG over SysEx). The simulator: `host.c` (its commands and what `expect` reads) |
| `synth/` | The voices (`synth.c`: four shared out among the synth tracks S1..S4, each MONO with legato, POLY or none, and one for each drum track D1..D4; 0.72 UNISON, a note a stack of the track's voices in a row, `uni` and `uni_n` its voice's place in it; the shedding), the envelope (`envelope.c`: 0.58 its SUSTAIN and CURVE EXP, the decay and the release falling by a factor, `envelope_curve`; SUSTAIN turned glides), the LFO, the event queue from the main loop to the audio interrupt |
| `sound/` | Engine control/page metadata, native FM byte mapping and validation; AUTO follows the original macros |
| `presets/` | 216 factory sounds including Club, Warm and Industrial; a 64-slot expanded preset log (200-byte sounds since 0.52, with the filter; 0.71: 216 bytes with CHARACTER and SUB, 0.72 with UNISON and the filter's model too, kept in the same 15 bytes, a sound without any of them still saved in 200, as 0.70 reads it; 192- and 184-byte ones read as before), indexed in flash with a bounded pending queue, CRC/commit and compaction tests. (0.70) The three banks are edited in `three.h` and kept packed in `three_packed.h` (`three_pack.h`: each sound's control values only up to its last one set, 6 KB instead of 19); after a change to `three.h` run `python3 terykons/tools/pack_three.py` (`tests/three_pack_test.py` fails until then) |
| `seq/` | The sequencer (`seq.c`): 64 steps, length, chords, tempo, swing, MIDI clock out and in, a track put from another (0.77: `seq_track_put`) or doubled (`seq_track_double`), its locks with it, the next pattern in at the pattern's end (0.57: one with a tempo and an effect of its own, a demo's, plays with them, 1.3 the song's back after it, `song_bpm`: `SEQ_PAT_TEMPO`, `SEQ_PAT_FX`, the effect's values in the tracks' spare bytes, `seq_pat_fx`); each block's events at their sample offsets, on a 24-sample grid (`app.c` renders between them); the synth tracks' arpeggiators on the song's ticks (0.34); a pattern's parameter locks, a pool of 512, and each step's lock event before its notes (0.35); a step's sound one of them, `SEQ_LK_SOUND` (0.51: `seq_lock_set_sound`, `seq_lock_sound`); a synth track's CUTOFF, `SEQ_LK_CUTOFF` (0.52, the sixteenth); 0.53's seven more (RESONANCE, FLT_TYPE, ENV_AMT, KEY_TRACK, PAN, MIX_FLT, MIX_RES) in a second bank (0.58: SUSTAIN, CURVE after them; 0.59 RANGE; 0.60 a drum's CLICK, COLOR), the key's top three bits (`SEQ_LOCK_KEY`, `SEQ_LOCK_PARAM`, `SEQ_LOCK_TRACK`: param bits 0-3 and 13-15, step 4-9, track 10-12; a bank-0 key as before, and older firmware takes a bank-1 key for a track past 8 and drops the pattern's locks). The patterns' bank in the flash (`bank.c`): 16 patterns in 32 slots of 8 KiB, saved a page at a time into erased slots, the older copies erased when quiet, 1.3 a pattern's own sounds and mixer after it in its slot (`bank_own`, up to `BANK_OWN_MAX`; the pattern's own size in its head unchanged, so older versions read it); 0.62: a step's condition (`SEQ_LK_COND`: a chance, a ratio on the track's passes `rounds[]`, the first pass, `seq_cond_pass`), its SLIDE (`SEQ_LK_SLIDE`), a lock on every step (`SEQ_STEP_ALL`, kept as params 64 and up: `seq_lock_mask_all`, `seq_lock_clear_all`), a track's SPEED (`pat.speed`, two bits a track, `seq_track_div`; the pattern as long as its slowest track), and each lock event says whether its step plays a note |
| `ble/` | (0.63) What Bluetooth keeps (`rec.c`: fm1-base's `plat_ble_rec`, through `APP_BLE_STORE`): 256-byte records, each a magic and a CRC, one after another in a sector of its own, 0xD7000, the only one free between the patterns' bank and the store's objects. The newest whole record is the one read; one unchanged is not written again; a full sector is erased and begun again |
| `tools/` | `ir_same.py` (0.63): the build's IR pass, the IR as it is (`stack_check` reads each unit's optimised IR); `pack_three.py` (0.70): `presets/three_packed.h` from `three.h`, every sound unpacked again and compared byte for byte before the file is written |
| `dsp/grav_engine.c` | The render: each voice through its engine, a synth track's filter (0.52) and its envelope, the mixer's filter on its track (0.52: `svf_run`, a TPT state-variable filter, each voice its own state), the mix through the effect, MASTER, the soft limiter, sleeping voices; 0.62: a filter's VEL (`flt_vel`, the cutoff lifted by each voice's velocity), a synth track's WIDTH (`width_run`: its sound through a drifting 4.5..9.5 ms line, added to the left and taken from the right, at its pan), and each track's share of the block's time (`grav_track_load`); 0.71: a synth track's CHARACTER and SUB before its filter (`voice_character`: a band-limited sub-oscillator an octave or two down, then DRIVE's curve, WARM, TUBE, TAPE or DIRTY, its loops in SRAM, `chr_run`; its level made up to the undriven sound's, `chr_level`: the curve's makeup from the track's measured level, what is left measured out slowly; `drift_run`: each voice's slow random pitch, timbre and cutoff, worked out with the block, the same on one core or two), none at 0; 0.72: UNISON, each voice of a stack its DETUNE, its SPREAD about the track's pan and 1 / sqrt(the stack's voices) of the level; the filter's models, LADDER and ACID (`ladder_run`: four TPT one-pole stages in a ring solved without a sample's delay, their input through a soft clip at a headroom, the bass made up, ACID heard after three stages) and DIRTY (`dirty_run`: the SVF, its band's integrator clipped), in SRAM, each voice its own state; 0.73: DRIVE's curves, CHARACTER's and MASTER's, at twice the rate (`os_up`, `os_down`: Laurent de Soras' polyphase half-band IIR each way, 4 coefficients, each voice and each side its own state; DIRTY's clip through its antiderivative, `clip_adaa`; a curve turned on or off crossed from the dry sound over a chunk), MASTER's controls a chunk at a time (`color_gains` at its ends, straight between) |
| `dsp/grav_plaits.cpp` | Plaits' 24 engines: their table (names, trigger modes, levels), each voice its own (its track's; a drum voice's, in a small slot, one of the three drums), rendered 12 samples at a time; 0.62: a 6-OP patch's name (`grav_fm_patch_name`) and an engine's weight, 1 to 5, from the simulator's times (`grav_engine_cost`) |
| `dsp/grav_drums.h` | The drum voices' drums (0.19): Plaits' drum models, the one chosen rendered, with the DRUM and SHAPE pages' knobs (the kick's PUNCH, SWEEP and DRIVE apart, where Plaits folds them onto HARMONICS); 0.60: the CLICK page's CLICK and COLOR, a burst of noise the same on every hit, through a band pass, over the drum past the kick's TONE filter (`Drum::Click`; kept in the drum's `grav_controls_t` AUX and TUNE, which a drum had no use for); 0.61: its K3, a snare's BODY (the drum SNAPPY takes away given back) and HI HAT's CLEAN (its 808 VCA made linear), the voice's HARMONICS: the drum track's third OSC byte, Plaits' HARMONICS before and unread since 0.19 (`settings_t.drum_body` 1 says which; settings saved before load with it 0); the kit's hats TONE 85 and CLEAN 100 (`DRUM_OSC`, `DRUM_K3`) |
| `ui/icons.c` | The engines' icons (0.20), drawn by code from the time, the engine's knobs and its track's notes; one line on each engine (included by `app.c`, after `app/browser.c`) |
| `ui/scene.c` | HOME's scene (0.46): the sky, the mine (headframes, winding house, gallery, chimney, drawn from `ui/scene_sprites.h`, which `ui/gen_scene_sprites.py` makes from the brand book's sprites) and the terricons in two rows; the effect's pond (0.47, `scene_lake`): the same terricons and the mine far off, mirrored in the water (included by `app.c`, after `app/home.c`) |
| `files.c` | The companion's files (0.46): the patterns, the user sounds and the settings read and written by a computer over USB (fm1-base's `APP_FILES`; the site's companion page backs them up and puts them back) (included by `app.c`, after `app/draw.c`) |
| `dsp/grav_fx.cpp` | The effect (0.32): ECHO, a delay in time with the tempo, and HALL, Beads' reverb (`dsp/grav_reverb.h`), coloured by TAPE's QUALITY (Beads' media); in mono, the sends in, the dry round it; each part run only while it is used (0.55: `echo_live`, `hall_live`, `echo_chunk<E, H>`), off (and free) once nothing goes into it and its tail has died. It measures what is sent in and HALL's tail for the FX pages' lake (0.33) |
| `dsp/bus.h`, `dsp/bus.inc` | (1.4) The master bus after MASTER's saturation, for the stereo mix alone (included by `grav_engine.c`): GLUE, a stereo-linked compressor (the level read above 80 Hz, a soft knee, its makeup from what music of the usual level loses at that setting, AUTO's release a fast and a slow follower), and EQ, two shelves and a bell (TPT state-variable filters, both sides in one loop in SRAM); nothing run while GLUE is 0 and the bands are flat: the mix bit for bit |
| `dsp/grav_libc.c` | The C library functions the FM-1's link lacks (`fabsf`, `sqrtf`, `abs`, `memmove`) |
| `vendor/` | Plaits, Beads' reverb engine and tape, stmlib, libc++ and newlib headers: [vendor/README.md](vendor/README.md) |
| `fm1.toml` | Build and site settings: name, identity, the DSP units, their flags, the fonts trimmed (0.55: `font_trim`), the site's tagline and credits |
| `words.tsv` | The screen reader's words |
| `tests/` | The simulator's scripts: `basic.txt`, `engines.txt`, `voices.txt`, `fx.txt`, `arp.txt`, `locks.txt`, `envlfo.txt`, `tap.txt`, `midi.txt`, `usb.txt`, `copy.txt`, `chain.txt`, `dual_core.txt`, `six_op_controls.txt`, `seq.txt`, `rec.txt`, `theme.txt`, `mixer.txt`, `pan.txt`, `show.txt`, `browser.txt`, `playback.txt`, `tracks.txt`, `drums.txt`, `patterns.txt`, `icons.txt`, `presets.txt`, `sound_pages.txt`, `names.txt` (0.48: the places' names, SEQ while recording, a step's DURATION, SEL back), `safety.txt` (0.49: ALGO back, SAVE's slots first, paste and clear asked, undo, the step mode's squares in the header (0.53; LOCK's padlock until 0.52)), `nav.txt` (0.50: the tabs, a page button held with SELECT, the buttons' lights, SEQ's blink in step mode (0.53; LOCK's until 0.52)), `soundlock.txt` (0.51: a step's own sound, chosen with PRESET, heard, played, put back, taken off, saved, the next pattern's ready, its knobs shown), `character.txt` (0.71: a synth track's CHARACTER and SUB pages, DRIVE's types, SUB's waves and octaves, K4 between them, no locks, a preset, the settings and those before), `unison.txt` (0.72: the UNISON page, stacks from the track's VOICES, K4 its VOICES, DETUNE on as it comes on, SPREAD in stereo, a preset, the settings), `flt_models.txt` (0.72: FILTER's TYPE past HP, LADDER, ACID, DIRTY, each run and about as loud, kept as LP and its model, a step's lock, a preset, the settings), `filter.txt` and `mix_filter.txt` (0.52: a synth track's filter, its pages, envelope, key tracking, LFO, CUTOFF lock, preset; the mixer's FILTER on each track, its centre, RESONANCE, saving; older settings), `hints.txt` (0.54: SEQ's and EDIT's hints, where they show and not, gone when used; SEQ's length on every page), `undo.txt` (0.55: HOME + SEQ after a step turned off, a take recorded step by step and live, an erase, the sound a preset replaced; SEQ held briefly while recording erases nothing), `demos.txt` (0.57: a new FM-1's demos in 1..4, each its tempo and its effect as it comes in, the effect turned kept, GLO's DEMOS putting those missing into the empty patterns, none overwritten, none twice; `demos_new 1` and a power-on: a new FM-1, the simulator starting without them; the queued demo's sounds ready from its first step, 16 kept; 0.58.1: a demo pasted and undone, the song's tempo and effect back as they were, REDO the demo's again), `env.txt` (0.58: ENV 2, SUSTAIN and CURVE heard (the track's peak), kept in a preset and the settings, locked on a step; 0.59: RANGE SHORT heard, ENV's times in ms, RANGE kept and locked too), `click.txt` (0.60: a drum's CLICK page heard, its COLOR in Hz, kept in a preset and the settings, locked on a step; a synth track without it), `body.txt` and `clean.txt` (0.61: a snare's BODY, HI HAT's CLEAN and the kit's hats: the K3 where it is and not, kept in a preset and the settings, locked on a step, 0 in settings as 0.60 saved them; heard in `dual_core_test.cpp`), `cond.txt` (0.62: a step's conditions, chance and ratios counted over passes, 1ST and NOT 1ST, 1.2 FILL and NOT FILL, a track's SPEED, an ALL lock under a step's, a lock without a note merged, a SLIDE between them, the locks after STOP, SEQ + EDIT), `micro.txt` (1.2: a step held and EDIT, its MICRO, RATCHET, COND and SLIDE on K1 to K4, two steps at once, copied, cleared), `fill.txt` (1.2: SEL held while playing, FILL and NOT FILL steps; a tap still the mixer), `random.txt` (1.2: RANDOM's amounts, back to 0 the track as it was, ROLL and back, undone and redone, a drum track's HITS), `own.txt` (1.3: PATTERN's parts on and off, a detent too far, copied, pasted, reloaded, undone, after a restart), `link.txt` (1.6: LINK off, over the cable, the router's Wi-Fi and the FM-1's own; the tempo both ways, starts at the bar and called off, a peer's start and stop, joining a session that plays, the network lost and back, MIDI clock out on the steps), `song.txt` (1.5: SONG's rows made, repeats, mutes, LOOP and STOP, the row waiting, a MIDI start, rows changed and deleted as it plays, undo and redo, OCT- held, saved and after a restart, recorded live, the mixer's mutes put by and back, a pattern picked by hand, the chain after it), `song_store.txt` (1.5: the song's record through both sectors, the newest damaged, both erased), `own_play.txt` (1.3: the same as a chain plays), `own_cc.txt` (1.3: MIDI's controllers turn the pattern's own, the song's stay), `vel.txt` (0.62: VEL on the filter, soft and hard notes, its lock, WIDTH apart on USB's two sides, saved; 6-OP patches and SPEECH's banks and words by name; a track's load), and `screens.txt` and `icon_sheet.txt` (the manual's and the README's pictures); `seq_test.c` (the sequencer's timing) and `bank_test.c` (the patterns' bank on a flash of its own: a save cut short, damage, wear), `run_seq_test.py`; `presets_test.c` (`run_presets_test.py`); `dual_core_test.cpp` (`run_dual_core_test.py`; 0.52: the filters too; 0.61: a snare's BODY and HI HAT's CLEAN heard; 0.62: VEL and WIDTH the same on one core or two, WIDTH's sides apart); `companion_test.py` (0.46: the companion's files against `terykons_host --serve`: a backup and its restore, the librarian, refusals); 0.63: `bluetooth.txt` (GLO's BT, off as it comes, K1 on and off, the radio starting, a computer connected: the keys', the sequencer's and the clock's messages out to USB and Bluetooth alike, MIDI in from Bluetooth; SAVE keeps it over a power-on), `fixes063.txt` (two steps pressed with fingers overlapping both stay on; a step is not left held after OCT+; a track cleared while playing loses its locks), `bus.txt` and `bus_test.c` (`run_bus_test.py`; 1.4: GLUE and EQ, their pages, saving, the song's in every pattern; EQ against its curve, GLUE's levels and times, no steps as knobs turn, at rest bit for bit, random knobs), `migrate/` (`run_migrate_test.py`, 0.90: flash images that 0.45.0 .. 0.77.0 and 1.3.0 wrote, each made by `make.txt` in that tag's own simulator, and what each read back, so today's must read the same; `make_images.py` makes them again from the tags), `ble_rec_test.c` (`run_ble_test.py`: Bluetooth's record: none, kept, the newest, one unchanged not written, a write cut short, the sector full, something else's in it, a failed erase, damage), the sequencer test's long slow note, swing after an odd-length pattern and a queued pattern's own tempo, the dual-core test's 6-OP voice after a rest |
| `docs/` | The manual, in English and Ukrainian (MANUAL.md, MANUAL.uk.md; the site shows both, manual/ and manual/uk/), and its pictures (`docs/img/compose.py` makes the README's from them; `docs/img/panel.py` draws the labelled panel, panel.png and panel.uk.png) |
| `site/index.html` | The site's front page, as it is (`make_site.py` takes it over `site/landing.md`, the Markdown one): the logo the FM-1's power-on, the hero HOME's scene drawn live in AMBER MONO (snowing from the 10th of December to the 15th of January; `?snow=1` / `?snow=0` to see it or not), its sprites put in by `site/gen_site_sprites.py` from `ui/scene_sprites.h` |

## Build, test, install

Version 0.14 renders on both cores, with the DEBUG page (GLO seven times since 0.63: GLO, MIDI, USB, BT, SCREEN, DEMOS, DEBUG); since 0.14.1 the effect runs on the second core,
a chunk behind the voices.
K1 switches one/two-core processing; K2 clears peaks and counters. See
[the debug guide](docs/DUAL_CORE_DEBUG.md) for measurements, automated tests and the device checklist.

From the repository's root (cloned with its submodules: `git clone --recursive`):

    export JIELI_TOOLCHAIN="$HOME/.jieli/toolchain" AC79_SDK="$HOME/fw-AC79_AIoT_SDK"
    python3 base/tools/build.py terykons                     # terykons/build/terykons.fwsc (Bluetooth MIDI, Wi-Fi and Ableton Link on fm1-base's own stacks)
    python3 base/tools/build.py terykons --host              # the simulator, then each script:
    terykons/build/host/terykons_host terykons/tests/basic.txt terykons/build/host
    terykons/build/host/terykons_host terykons/tests/engines.txt terykons/build/host
    terykons/build/host/terykons_host terykons/tests/voices.txt terykons/build/host
    terykons/build/host/terykons_host terykons/tests/fx.txt terykons/build/host
    terykons/build/host/terykons_host terykons/tests/seq.txt terykons/build/host
    terykons/build/host/terykons_host terykons/tests/rec.txt terykons/build/host
    terykons/build/host/terykons_host terykons/tests/theme.txt terykons/build/host
    terykons/build/host/terykons_host terykons/tests/mixer.txt terykons/build/host
    terykons/build/host/terykons_host terykons/tests/browser.txt terykons/build/host
    terykons/build/host/terykons_host terykons/tests/playback.txt terykons/build/host
    terykons/build/host/terykons_host terykons/tests/tracks.txt terykons/build/host
    terykons/build/host/terykons_host terykons/tests/drums.txt terykons/build/host
    terykons/build/host/terykons_host terykons/tests/patterns.txt terykons/build/host
    terykons/build/host/terykons_host terykons/tests/icons.txt terykons/build/host
    terykons/build/host/terykons_host terykons/tests/presets.txt terykons/build/host
    terykons/build/host/terykons_host terykons/tests/sound_pages.txt terykons/build/host
    terykons/build/host/terykons_host terykons/tests/names.txt terykons/build/host
    terykons/build/host/terykons_host terykons/tests/safety.txt terykons/build/host
    terykons/build/host/terykons_host terykons/tests/nav.txt terykons/build/host
    terykons/build/host/terykons_host terykons/tests/soundlock.txt terykons/build/host
    terykons/build/host/terykons_host terykons/tests/filter.txt terykons/build/host
    terykons/build/host/terykons_host terykons/tests/mix_filter.txt terykons/build/host
    terykons/build/host/terykons_host terykons/tests/character.txt terykons/build/host
    terykons/build/host/terykons_host terykons/tests/unison.txt terykons/build/host
    terykons/build/host/terykons_host terykons/tests/flt_models.txt terykons/build/host
    terykons/build/host/terykons_host terykons/tests/hints.txt terykons/build/host
    terykons/build/host/terykons_host terykons/tests/undo.txt terykons/build/host
    python3 terykons/tests/run_presets_test.py
    python3 terykons/tests/run_dual_core_test.py
    python3 terykons/tests/run_seq_test.py
    python3 terykons/tests/run_ble_test.py
    python3 terykons/tests/run_migrate_test.py               # what 0.45..0.77 saved, read by today's (the host first)
    python3 terykons/tests/three_pack_test.py                # the packed factory banks are three.h's
    python3 base/tools/build.py terykons --web               # the browser emulator: terykons/build/emu/
    python3 base/tools/fm1_install.py terykons/build/terykons.fwsc

The JieLi toolchain is Linux x86-64: on macOS each tool runs in Docker (Docker Desktop running). The build needs
Python with Pillow (the fonts).

## Release and site

    python3 base/tools/build.py terykons --release 0.52.0    # terykons/build/terykons-0.52.0.fwsc, identity FM-1_879005200
    python3 base/tools/build.py terykons --web
    python3 base/tools/make_site.py terykons terykons/build/terykons-0.52.0.fwsc 0.52.0 terykons/build/site

The firmware hubs (0.74): the repository's root holds `fmhub.json`, the card The Firmware Hub reads from the default
branch (its `what` in English, at most 300 characters; `image` the 240 × 240 `terykons/docs/img/card.png`, retaken
by `tests/screens.txt`), and `firmware.json`, a copy of the release build's `terykons/build/firmware.json` for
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
- The engines' RAM and each synth voice's slot are in the pool (`.pool`, PLAT_POOL): about 82 KB for four voices
  (0.63: 16 KB of RAM a voice, as much as Plaits gives its own; 20 KB before, 4 KB of each nothing took). The
  effect's echo (96 KiB) and reverb (64 KiB) are there too (0.32; Beads' delay and reverb before, its 25 KB
  processor in `.bss`).
- The SRAM is one budget (`ram_layout = "packed"`), 491,264 B once the main loop's stack has its 8,192 (0.63:
  24,320 by default; `stack_check` gives its static worst, 6,340, and the interrupts', 6,216 of 7,936). 0.63: RAM
  code 4,964 B, `.data`+`.bss` 123,432 B, the pool 317,176 B; 45,680 B free, 8,192 kept spare.
- Bluetooth MIDI (0.63): `ble = true`, `ble_stack = "own"`, fm1-base's own stack, nothing of JieLi's linked (the
  build checks). About 10 KB of RAM and 46 KB of the image. Off until GLO's BT turns it on (`set.ble`, the settings'
  former reserved byte; `APP_BLE_AT_BOOT`). Not built in: pairing, Bluetooth MIDI devices (central) and Bluetooth
  audio; the three together leave about 12 KB free and want the interrupts' stack raised.
- Ableton Link (1.6): `wifi`, `wifi_stack = "own"`, `link`, `wifi_ap`, `usb_net`; the protocol is base/link/ (GPL-3.0-only: so
  is the firmware as a whole). About 46 KB of the image and 14 KB of RAM, paid for by `boot_pack` (the RAM code and `.data`
  LZMA-packed), `unity_opt = "z"` (the app for size; the DSP stays -O2) and the app slot up to 0x97000. `pool_spare = 6144`: 6 KB
  kept free, not the usual 8. Its record (LINK, OVER, the networks) is in two sectors at `0xEF000`, 512-byte slots with a CRC;
  older versions never read it. The main loop reads and answers its packets, so a long frame gives it turns
  (`link_yield`: between a frame's strips and HOME's terricons; without them HOME answered a ping after 2 s, not 10 ms).
- Expanded user presets (0.22) use a 32 KiB log at `0xE5000..0xED000`, indexed in place.
  A sound is 184 bytes; each 256-byte record commits its CRC header last. Fifteen records per sector leave the
  final page erased for loader compatibility. Eight RAM pending slots; compaction evacuates before erasing.
  The old object 2 bank at `0xDE000/DF000` stays intact for resumable import. Settings append eight control
  blocks to the compatible 92-byte prefix (1404 bytes total). The controls themselves: the manual's
  [Advanced sound pages](docs/MANUAL.md#advanced-sound-pages).
- The patterns (0.18) are in the flash's data area, 0x97000..0xD7000 (`seq/bank.c`), read in place: the audio
  interrupt copies the next one in at the pattern's end, so RAM holds only the one playing. A save writes a page
  (256 bytes) at a time with the interrupts off for each, into a slot erased beforehand; erasing (tens of ms with
  the sound stopped) waits until nothing has sounded for 3 s.
- `-fdata-sections` (`fm1.toml`): each table its own section, so the link leaves out those nothing reads (Beads'
  synth mode's 100 KB of wavetables; 0.32 reads its sine alone).
