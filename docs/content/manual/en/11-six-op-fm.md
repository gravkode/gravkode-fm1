# FM with six operators {#six-op-fm}

FM has a name for being difficult. The idea itself is not to blame: old synthesizers hid a hundred and fifty numbers behind two lines of display. Here they are laid out on pages, and the idea fits in a paragraph.

## The whole idea {#fm-idea}

Take a sine and sway its pitch slowly: you get vibrato. Now sway it faster. When the swaying gets as fast as the note itself, your ear stops hearing movement. It hears a new colour.

The sine you hear is called the **carrier**. The sine that sways it is called the **modulator**. Either of them, with an envelope of its own, is called an **operator**. There are six operators here.

![An operator: a sine, its level and its envelope](diagram:06-fm-operator)

Two rules follow, and everything else rests on them:

- the level of a **carrier** is loudness;
- the level of a **modulator** is brightness.

No filter needed. The modulator fades, and the note grows darker by itself.

## The ratio: a tone or a bell {#fm-ratio}

The other thing the modulator decides is which overtones appear. That depends on how many times higher it is than the carrier.

![The ratio decides: a tone or a bell](diagram:ch-ratios)

A whole number gives a **harmonic** sound: every overtone is a multiple of the note, and the ear hears one tone. A fraction gives an **inharmonic** one: the overtones fall in between, and you get a bell, metal, glass. On the `OP n OSC` page this is `COARSE` (the whole part) and `FINE` (adds hundredths): `COARSE` 2 and `FINE` 75 make 2.75.

Try it on the simple engine `FM 2-OP`, `INDEX` 45, `FEEDBACK` 50. `RATIO` 24 is 1 to 1, 48 is 1 to 2, 65 is 1 to 3. And 60 is about 2.75: a bell.

## The modulator's level {#fm-level}

This is what one modulator at `COARSE` 1 does to a clean `C3`:

| `LEVEL` | What you hear |
| --- | --- |
| 0–40 | Nothing: a pure sine |
| 50 | A touch warmer |
| 60 | Soft, a breathy flute |
| 70 | Full and bright: the second harmonic has nearly caught the first |
| 80 | The second harmonic is louder than the note itself |
| 90–99 | Hard and wide, with a sharp top |

All the music lives between 50 and 85. In there you can hear one or two steps.

**Feedback** is an operator swaying itself. At `FEEDBACK` 0 it stays a sine, at 4–5 it comes close to a sawtooth, at 7 it approaches noise. Each algorithm has one operator that can do this.

## How to read an algorithm {#fm-algorithms}

An algorithm says who sways whom. There are 32, with the same numbers as on the Yamaha DX7.

![32 algorithms: you hear the bottom row, everything above it sways it](diagram:07-fm-algorithms)

Look from the bottom. The operators in the lowest row are carriers: you hear them. Whatever stands above sways them. The loop beside an operator is `FEEDBACK`.

- **A pile** (algorithms 16, 17, 18): five modulators over a single carrier. Many overtones, one dense voice. Basses, brass.
- **Pairs** (5, 6): three small separate sounds side by side. One makes the body, one the strike, one a slight detuning. Keys, bells.
- **A fan** (22–25): one modulator colours several carriers. Warm strings.
- **A row** (31, 32): nearly all carriers. You stack harmonics by hand and get an organ.

Two numbers are enough to start with: 5 and 17.

## The pages {#fm-pages}

![EDIT + K4 to the right opens all eighteen](screen:fm-routing)

While the track is in `QUICK` there are nine pages, and only `ROUTING` and `OP n OSC` are about FM. Hold [[EDIT]] and turn [[K4]] right: `FM DEEP`, eighteen pages. Left brings you back.

{{params ROUTING 6-OP FM 1}}

![K4 picks the operator. Its number is in the tab's name](screen:fm-op)

{{params OP n OSC 6-OP FM 1}}

The chosen operator is the same on all the `OP` pages. On the screen it is the second, with `COARSE` 14: the "tine" of an electric piano.

![An operator's envelope: four rates and four levels](screen:fm-rates)

An operator's envelope walks between four points. `RATE` is speed: 99 is instant, 0 takes ages. `LEVEL` is where to arrive. While you hold the key it goes 1, 2, 3 and stops at the third. Let go, and it walks to the fourth.

{{params OP n RATES 6-OP FM 1}}

{{params OP n LEVELS 6-OP FM 1}}

{{params OP n TUNE 6-OP FM 1}}

The remaining pages are for fine work: the patch's own LFO, an envelope for pitch, scaling along the keyboard. Their knobs are in [chapter 50](#parameters).

The track's ordinary pages work on top of all this. `BRIGHTNESS` on `OSC` raises all the modulators together, and 50 means "as written". `ENVELOPE` speeds all the envelopes up or slows them down. `ENV` can make a patch shorter but not longer.

::: warning PATCH wipes your edits
As soon as you change a single number the preset is called `CUSTOM`. Turning `PATCH` loads another patch, and your edits are gone. Save the sound first: hold [[SAVE]].
:::

## A blank page {#fm-blank}

There is no empty patch as such, but an organ patch with flat envelopes makes a good one.

::: steps One sine
1. [[S1]], [[ALGO]] to `6-OP FM 3`. On `OSC`: `BRIGHTNESS` 50, `ENVELOPE` 50, `PATCH` `60-S ORGAN`.
2. [[EDIT]] and [[K4]] right: `FM DEEP`.
3. `ROUTING`: `ALGORITHM` 5, `FEEDBACK` 0.
4. `OP n OSC`: [[K4]] to 2, `LEVEL` 0. The same for 3, 4, 5 and 6.
5. [[K4]] to 1: `LEVEL` 99, `COARSE` 1, `FINE` 0.
6. `FM DEPTH`: `PITCH MOD` 0, to take the patch's vibrato away.
:::

Play a note. A pure sine and nothing else. Save it in slot 1: all three sounds below start from it.

## An electric piano {#fm-epiano}

Algorithm 5 is three pairs. The first will give the tine, the second the body, the third keeps quiet. Play around `C4`.

| Operator | `LEVEL` | `COARSE` | `RATE` 1–4 | `LEVEL` 1–4 | Also |
| --- | --- | --- | --- | --- | --- |
| 1, carrier | 99 | 1 | as it is | as it is | `DETUNE` +3 |
| 2, tine | 62 | 14 | 99 60 40 60 | 99 60 0 0 | `VEL SENSE` 6 |
| 3, carrier | 99 | 1 | as it is | as it is | `DETUNE` −3 |
| 4, body | 78 | 1 | 99 40 25 50 | 99 80 0 0 | `VEL SENSE` 3 |
| 5 and 6 | 0 | | | | |

![VEL SENSE: how closely the operator listens to your touch](screen:fm-tune)

[[ENV]]: `ATTACK` 0, `DECAY` 2000 ms, `RELEASE` 400 ms, `SUSTAIN` 20. [[GLO]] must say `VELOCITY ON`. Touch a key softly, then hard: softly you hear the warm body, hard and a tine flashes over it, around 3.5 kHz.

Why 14? A modulator fourteen times higher than the note gives a thin band of overtones far up. It fades quickly, and the ear says: "a little hammer on metal".

## A bass {#fm-bass}

Algorithm 17: one carrier with three branches over it. Start from the blank page, `ROUTING`: `ALGORITHM` 17, `FEEDBACK` 5. Play `C2`.

| Operator | `LEVEL` | `COARSE` | `RATE` 1–4 | `LEVEL` 1–4 | What for |
| --- | --- | --- | --- | --- | --- |
| 1, carrier | 99 | 1 | as it is | as it is | The note itself |
| 2 | 80 | 1 | 99 55 35 60 | 99 75 60 0 | A growl that stays |
| 3 | 65 | 1 | 99 45 30 60 | 99 60 0 0 | Warmth that melts |
| 5 | 62 | 5 | 99 70 50 60 | 99 40 0 0 | A click at the start |
| 4 and 6 | 0 | | | | |

[[ENV]]: `ATTACK` 0, `DECAY` 600 ms, `RELEASE` 120 ms, `SUSTAIN` 50. The knob to play with is the `LEVEL` of operator 2: round at 70, angry at 88. Or leave the patch alone and turn `BRIGHTNESS`: the same thought with one hand.

## A bell {#fm-bell}

Algorithm 5 again, `FEEDBACK` 0, but the modulators stand on fractional ratios. Play `C5` and above.

| Operator | `LEVEL` | `COARSE` and `FINE` | `RATE` 1–4 | `LEVEL` 1–4 | Also |
| --- | --- | --- | --- | --- | --- |
| 1, carrier | 99 | 1 and 0 | as it is | as it is | `DETUNE` +2 |
| 2 | 78 | 2 and 75 | 99 25 20 20 | 99 60 0 0 | |
| 3, carrier | 88 | 2 and 0 | as it is | as it is | `DETUNE` −2 |
| 4 | 72 | 2 and 75 | 99 35 20 20 | 99 40 0 0 | |
| 5 and 6 | 0 | | | | |

[[ENV]]: `ATTACK` 0, `DECAY` 2000 ms, `RELEASE` 4000 ms, `SUSTAIN` 0. The bell starts bright, and three seconds later a soft tone is left: the modulators faded before the carriers. Two `DETUNE`s in opposite directions beat slowly, as real bronze does. `SEND` 50 into `HALL`, and you can write an intro.

::: tip Read other people's patches
Take `E.PIANO 1` in `6-OP FM 2` and, on `OP n TUNE`, switch the operators off one at a time with `ENABLE`. In two minutes you will hear which of the six does what. There is no quicker way to learn FM.
:::
