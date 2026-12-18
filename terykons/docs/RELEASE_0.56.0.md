# Terykons 0.56.0 — the code in order

Package: `terykons-0.56.0.fwsc`, identity `FM-1_73005600`. After 0.55.0 (`fa0aefb`: sturdier and lighter).

For the player: nothing heard or seen changes. The FM-1 plays, shows and saves as with 0.55.0. Patterns, sounds and
settings carry over both ways.

Inside:

- **`app.c` split into parts.** It held the whole app, 8732 lines. Now it holds the app's headers and then 30 parts
  in `terykons/app/`, each about one thing. `ui/icons.c`, `ui/scene.c` and `files.c` are included in their place
  among them. The parts are included in the code's order into one unit, so a part sees all that the ones before it
  declare, and no header is needed between them.

  | Group | Parts |
  | --- | --- |
  | The state | `state.c`, `ui.c` |
  | The sound | `voices.c`, `midi.c`, `render.c`, `settings.c`, `sound.c`, `browser.c` |
  | The controls | `params.c`, `glo.c`, `steps.c`, `patterns.c`, `record.c`, `mixer.c`, `keys.c`, `buttons.c`, `knobs.c` |
  | The screen | `track_icons.c`, `text.c`, `dials.c`, `home.c`, `show.c`, `lake.c`, `grid.c`, `overlays.c`, `glo_pages.c`, `bands.c`, `draw.c`, `frame.c` |
  | The simulator | `host.c` |

  [terykons/README.md](../README.md) says what each holds. The parts are 65 to 608 lines long.
- **The proof.** Split, with the comments' clean-up and the two code fixes below, the FM-1's image was the same as
  0.55's byte for byte. The only change was the build's own number (`FM1B_BUILD`, a hash of the sources, at 0x25d3c
  and 0x25d4c).
- **Comments:**
  - 377 bare version marks ("(0.46)") are gone. Marks with a note ("(0.51: ...)") and the history ("until 0.47 ...")
    stay, as they say why the code is as it is.
  - Thirty comments that were only a mark are gone with it.
  - The head of `app.c` describes the app as it is now.
- **Dead code:** `cell`, unused.
- **Warnings:** `memmove` is declared (`dsp/grav_libc.c` gives it on the FM-1, whose C library declares none; the
  name in brackets, as macOS makes it a macro). The app now compiles for the FM-1 without a warning.
- **The mixer's three strips share their code:** `strip_name`, `strip_dial`, `strip_mute_solo`, for the mixer, PAN
  and FILTER. The image is 640 B smaller, and every screenshot is the same as 0.55's to the pixel.
- Left as they were:
  - A table of the pages: of 110 checks of the page open, nearly all are one page's own behaviour.
  - The browser emulator's ten warnings of `track_sel` read twice in one expression. They are harmless, as the main
    loop alone writes it.

Validation on 18 December 2026:

- All 36 simulator scenarios and the screenshot script: every picture is the same as 0.55's but DEBUG's (its times)
  and GLO's (the identity).
- `tests/companion_test.py`.
- The dual-core test (1130 bit-exact comparisons), and the sequencer, pattern bank and preset tests.
- The FM-1's image compared with 0.55's, as above.

Not yet run on an FM-1.

Device build/compiler checks pass:

| Measure | 0.56.0 | 0.55.0 |
| --- | --- | --- |
| Image | **419244 B** | 419884 B |
| SRAM, as one budget | **444080 / 475136 B** | 444080 / 475136 B |
| RAM code | **4592 B** | 4592 B |
| `.data`+`.bss` | **105928 B** | 105928 B |
| Pool | **333560 B** | 333560 B |
| Free (8192 kept spare) | **31056 B** | 31056 B |
| Package | **616895 B** | 616895 B |

The browser emulator builds too (575381 B of WebAssembly, 0.55.0: 578709).

Package SHA-256: `9239b020baf28ca471afc0c068e7198ecf6df36d892f6bde94f5b9fd9b2c5aea`.
