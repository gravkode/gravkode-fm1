# Terykons 1.9.0: OCT turns the pages

`OCT-` and `OCT+` go through a menu's pages, back and on, round. Tapping the page's own button again goes on to the next page, as it always did.

## Where they turn pages

| Button | Its pages |
| --- | --- |
| `EDIT` | all the pages of the sound, from `OSC` or `DRUM` to `OUTPUT` |
| `ENV` | `ENV`, `ENV 2` |
| `ARP` | `ARP`, `ARP 2`, `RANDOM`, on a synth track |
| `FX` | `HALL`, `TAPE`, `ECHO`, `MASTER`, `GLUE`, `EQ` |
| `GLO` | `GLO`, `MIDI`, `USB`, `BT`, `LINK`, `SCREEN`, `DEMOS`, `DEBUG` |
| `SEL` | `MIXER`, `PAN`, `FILTER`, `SIDECHAIN`, `SC TIME`, in step mode too |
| `HOME` + `SEL` | `LIVE`, `MAP` |
| `HOME` | `TEMPO` and `PATTERN`; `OCT-` on `TEMPO` goes back to HOME |

## Where the octave went

- On HOME, on `LFO` and on a drum track's `RANDOM` they change the octave, as before.
- On any other page hold `EDIT` and press `OCT-` or `OCT+`: the octave changes, the page stays. The hint shown while `EDIT` is held says so.

## What stays as it was

- In step mode they turn the pages of sixteen steps. With a step held they copy and paste it.
- On `SONG` they delete and add rows, so from `PATTERN` only `HOME` goes on to `SONG`: a row is not added by accident.
- In the list of sounds `OCT-` takes the old sound back and `OCT+` shows one engine or all.
- `HOME`, `SEQ` or `SAVE` held with them: the pattern, the track, the places for sounds.

One small thing besides: on a drum track `ARP` held and `SELECT` turned stays on `RANDOM`, the only one of these pages a drum has.

## The manual

The manual, the Quick Start, the cheat sheet and four lessons of the Academy follow the new buttons. Two recipes had the sound chosen first and the octave right after it. `OCT-` within three seconds of `PRESET` takes the chosen sound back, so the octave now comes first.

## Compatibility

Patterns, songs, sounds, LIVE and settings load as before. Going back to 1.8.0 loses nothing.

## Verification

Build **68762711**. The image is 564,404 bytes of the 597,948 the app has, 288 more than 1.8.0; the free SRAM is the same, 13,792 bytes including the 4,096-byte reserve. The simulator passed 123 scripts, one of them new and only about these buttons, 382 checks of the control map and the Academy's 60 lessons.

Run on an FM-1 with the Puya flash on 2026-12-24, after the release: installed over 1.8.0 with every pattern, the song and the settings unchanged, over M-VAVE's stock V16 and over LOOM-8 0.43, and from it the stock V16 and LOOM-8 0.43 installed again. The buttons turned the pages as written above, also while it played, with no crash in the log. The stock firmware and LOOM-8 erase patterns: keep yours as files with the companion page first.

[Install](https://gravkode.github.io/gravkode-fm1/install/) · [Manual, Quick Start and cheat sheet](https://gravkode.github.io/gravkode-fm1/en/docs/) · [Academy](https://gravkode.github.io/gravkode-fm1/en/academy/) · [Packs](https://gravkode.github.io/gravkode-fm1/en/packs/) · [Посібник українською](https://gravkode.github.io/gravkode-fm1/docs/) · [1.8.0](https://github.com/gravkode/gravkode-fm1/releases/tag/v1.8.0)
