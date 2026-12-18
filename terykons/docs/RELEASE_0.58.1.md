# Terykons 0.58.1 — UNDO's tempo

Package: `terykons-0.58.1.fwsc`, identity `FM-1_73005801`. After 0.58.0 (`a396ca1`: the envelope whole).

A demo pasted into a pattern brings its tempo and its effect with it. Up to 0.58.0, UNDO (HOME held, SEQ) brought
the pattern back but left the demo's tempo playing. For example, HYPNOTIC TECHNO (132) pasted over DUB TECHNO (120)
and undone left DUB TECHNO at 132. The effect came back only when the pattern undone to had its own, a demo's.

Now UNDO and REDO swap the song's tempo and effect along with the pattern:

- **A pattern with its own tempo coming back** (a demo's) brings its own tempo and effect, as when it comes in.
- **A demo undone, a pattern without its own coming back**: the tempo and the effect are as they were before the
  paste.
- **Neither with its own:** the tempo and the effect stay as they are, as before. They are the song's settings, not
  the pattern's.

As with a paste, the settings are not marked changed: SAVE keeps them as they are when it is pressed.

Nothing else changes: the sound, the pages, the settings and the patterns are as in 0.58.0.

Inside: `app/patterns.c`:

- `undo_keep` keeps the song's tempo and effect too (`undo_bpm`, `undo_fx`, in `app/state.c`);
- `undo_song` swaps them as the patterns are swapped.

Validation on 18 December 2026:

- All 38 simulator scenarios. `tests/demos.txt` now ends with two cases:
  - HYPNOTIC TECHNO pasted into an empty pattern at TEMPO 100 with HALL off: 132 and its HALL; UNDO: 100 and HALL off
    again; REDO: 132 and its HALL.
  - Pasted over DUB TECHNO: UNDO gives 120 and DUB TECHNO's HALL.

  Without the fix the test fails on those tempos and that effect.
- The six demos recorded before and after: identical, sample for sample.
- The sequencer and bank tests, the presets test, the dual-core test (1130 bit-exact comparisons),
  `tests/companion_test.py`.

Not yet run on an FM-1.

Device build/compiler checks pass:

| Measure | 0.58.1 | 0.58.0 |
| --- | --- | --- |
| Image | **429724 B** | 429724 B |
| SRAM, as one budget | **445968 / 475136 B** | 445968 / 475136 B |
| `.data`+`.bss` | **107816 B** | 107816 B |
| Free (8192 kept spare) | **29168 B** | 29168 B |
| Package | **616895 B** | 616895 B |

The image is the same size: the few bytes added fit in the alignment's padding. The new variables are in the
firmware's ELF. The browser emulator builds too (604816 B of WebAssembly).

Package SHA-256: `34fdc18466694462dc7f41dfdd04575d94075662647263d57fc1e77b9b787e83`.
