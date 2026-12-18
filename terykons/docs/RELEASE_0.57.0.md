# Terykons 0.57.0 — demos

Package: `terykons-0.57.0.fwsc`, identity `FM-1_73005700`. After 0.56.0 (`67d9909`: the code in order).

For the player:

- **A new FM-1 starts with six demos** in patterns 1 to 6. A new FM-1 here means one with nothing saved yet. Each
  demo is another style, with a tempo and an effect of its own:

  | Pattern | Demo | Tempo | What it shows |
  | --- | --- | --- | --- |
  | 1 | DUB TECHNO | 120 | A Dm9 stab and its echoes written into the steps, dust, a sub, a pad the LFO sways |
  | 2 | HYPNOTIC TECHNO | 132 | A kick swept down to 50 Hz, a rumble after it, a vibraphone's motif in threes through a band pass, a blip and its echoes, wood in sevens |
  | 3 | BREAKBEAT | 120 | Electro breaks: a break off the grid, a plucked DX bass over a held sub, a brassy lead its filter opening, a riser |
  | 4 | ELECTRO | 126 | A robot's words answering a melody sung on vowels, an acid bass, an 808-like kit |
  | 5 | HOUSE | 122 | Chords through a resonant filter sweeping over the bars, a DX e-piano, bass and pad |
  | 6 | AMBIENT | 120 | Long notes, slow envelopes, no drums |

  In the first five demos, every note plays a step's sound of its own: a factory preset, its knobs locked over it.
  Their filter sweeps are a lock on each note. So the demos sound as made whatever sounds the tracks have. HYPNOTIC
  TECHNO and BREAKBEAT were measured against two reference tracks: their tempo, the balance of their bands, the kick's
  pitch and decay. Then the demos were rebuilt to match. The demos are ordinary patterns: play them, change them, clear
  them.
- **GLO's DEMOS page**, after SCREEN, shows each demo with the pattern it is in (IN 3), or the pattern K1 would put it
  into (INTO 7).
  - K1 puts the demos that are missing into the empty patterns, one after another, while the sound goes on.
  - It never touches a pattern with a step on. It also skips the pattern playing while it has unsaved changes, and the
    one queued.
  - A demo that is already there, untouched, is not put in twice.
- **A demo's tempo and effect become the song's as it comes in.** This happens when it is loaded, queued, pasted or
  undone. The effect means HALL, TAPE and ECHO.
  - Turned while the demo plays, with TEMPO, tap tempo or FX's knobs, the demo keeps the new values.
  - Your own patterns play at the tempo and through the effect that the last demo left.
- **A queued pattern's step sounds are ready from its first step.** There is room for 16 step sounds: the playing
  pattern's 8 and the queued one's 8.
- **GLO has six tabs now.** When all of a button's pages fit, each tab is as wide as its name and the room left over
  is shared out among them.

Inside:

- `app/demos.c` builds the demos from a few lines, a character a step: notes, hits, locks, an envelope, a ramp from
  one value to another over the notes (`demo_ramp`), the tempo (`demo_tempo`) and the effect (`demo_fx`).
- `seq_pattern_t` keeps its layout:
  - The byte that was `rsv` is now `flags`: `SEQ_PAT_TEMPO` and `SEQ_PAT_FX`.
  - The two spare bytes of each track hold the pattern's own effect (`seq_pat_fx`: the effect's eight knobs and TAPE's
    QUALITY).
  - Patterns saved before load as they did.
  - A pattern saved by 0.57 plays on an older Terykons at the song's tempo, through the song's effect.
- The sequencer makes a pattern's own tempo the song's as it comes in (`own_tempo`).
- The app makes a pattern's own effect the song's as it comes in (`pattern_fx_in`), and keeps the effect turned while
  the pattern plays (`pattern_fx_keep`, checked under the lock against a pattern just come in).
- A new FM-1 is found at the start, with no settings saved: the demos are written into the bank, then the settings are
  saved. The simulator starts without them, as its tests expect; `demos_new 1` and a power-on make it a new FM-1.

Validation on 18 December 2026:

- All 37 simulator scenarios. The new one is `tests/demos.txt`:
  - a new FM-1's demos;
  - GLO's DEMOS: none overwritten, none twice, one cleared put into an empty pattern;
  - each demo's tempo and effect as it comes in;
  - the effect turned and kept, and an empty pattern after it;
  - a power-on;
  - the queued demo's sounds.
- The screenshot script. The pictures of GLO's pages (six tabs) and DEBUG changed, and DEMOS is new.
- `tests/companion_test.py`.
- The dual-core test (1130 bit-exact comparisons).
- The sequencer test (a pattern's own tempo as it is loaded, queued and replaced), and the pattern bank and preset
  tests.

Not yet run on an FM-1. The demos' load on its processor is estimated from the simulator only.

Device build/compiler checks pass:

| Measure | 0.57.0 | 0.56.0 |
| --- | --- | --- |
| Image | **427580 B** | 419244 B |
| SRAM, as one budget | **445648 / 475136 B** | 444080 / 475136 B |
| RAM code | **4592 B** | 4592 B |
| `.data`+`.bss` | **107496 B** | 105928 B |
| Pool | **333560 B** | 333560 B |
| Free (8192 kept spare) | **29488 B** | 31056 B |
| Package | **616895 B** | 616895 B |

The browser emulator builds too (601209 B of WebAssembly, 0.56.0: 575381).

Package SHA-256: `d0c1f7924c075b19a85fa9acc7fe92694ba552d82ec8eee37f8dedf750d01c5b`.
