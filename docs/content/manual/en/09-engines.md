# All the engines {#engines}

The engine makes a track's raw sound. [[ALGO]] chooses it: turn, and at every click the track sounds like something else. There are 27 of them. Twenty-four play on synth tracks and six on drum tracks; `KICK`, `SNARE` and `HI-HAT` are in both lists.

![A new engine introduces itself: a picture, a name, its three main knobs](screen:engine-splash)

Every engine has three main knobs on the `OSC` page and two to nine of its own on `SHAPE`, `DETAIL` and `MIX`. When you change the engine, the main knobs stay where they were, and its own start at `AUTO`: the engine decides. A track remembers its last two engines with all their knobs, so you can hesitate between two for as long as you like, until you switch the FM-1 off.

## Where to start {#engines-choose}

| I want | Take |
| --- | --- |
| A bass that sits in the mix at once | [`VA VCF`](#engine-va-vcf), [`ANALOG`](#engine-analog) |
| A clean sub | [`FM 2-OP`](#engine-fm-2-op) with `INDEX` 0 |
| An acid line | [`VA VCF`](#engine-va-vcf) and `FILTER` `ACID` |
| A lead that changes under your hand | [`WAVESHAPE`](#engine-waveshape), [`PHASE DIST`](#engine-phase-dist) |
| An electric piano, bells | [`6-OP FM 2`](#engine-6-op-fm-2) |
| A pluck, a guitar, a harp | [`STRING`](#engine-string) |
| A marimba, glass, a gong | [`MODAL`](#engine-modal) |
| A chord from one key | [`CHORDS`](#engine-chords), [`STRING MCH`](#engine-string-mch) |
| A big pad | [`SWARM`](#engine-swarm), [`STRING MCH`](#engine-string-mch), [`WAVETABLE`](#engine-wavetable) |
| An organ | [`ADDITIVE`](#engine-additive), [`6-OP FM 3`](#engine-6-op-fm-3) |
| A voice or a word | [`SPEECH`](#engine-speech), [`GRAIN`](#engine-grain) |
| Wind, rain, a shaker | [`NOISE`](#engine-noise), [`PARTICLE`](#engine-particle) |
| The music of an old console | [`CHIPTUNE`](#engine-chiptune) |
| Something you haven't heard yet | [`TERRAIN`](#engine-terrain) |

::: note How to read a card
The strip at the top says which tracks the engine works on and how much it weighs for the processor. **L** by a knob: it can be locked on a step. **A/B**: LIVE scenes remember it. **CC**: its number for MIDI. An engine's own knobs change only for the whole track. In the examples the other pages are as `INIT` leaves them.
:::

## The analogue family {#engines-analog}

Familiar waves, a filter, warmth. The easiest place to start and the hardest to spoil.

{{engine ANALOG}}

{{engine VA VCF}}

{{engine WAVESHAPE}}

{{engine PHASE DIST}}

## FM {#engines-fm}

Sines shaking one another. `FM 2-OP` has two of them and fits on three knobs. The three six-operator engines are the same inside; each has its own bank of 32 patches.

{{engine FM 2-OP}}

{{engine 6-OP FM 1}}

{{engine 6-OP FM 2}}

{{engine 6-OP FM 3}}

## Harmonics, tables, formants {#engines-spectrum}

Engines whose colour is a place on a map. A slow LFO or a lock does more here than a filter.

{{engine ADDITIVE}}

{{engine WAVETABLE}}

{{engine TERRAIN}}

{{engine GRAIN}}

## Chords from one note {#engines-chords}

`CHORD` is divided the same way in all three. The screen shows a number from 0 to 100; this table says what is behind it:

| `CHORD` | Chord | `CHORD` | Chord |
| --- | --- | --- | --- |
| 0–9 | octaves | 55–63 | m11 |
| 10–18 | fifth | 64–71 | 6/9 |
| 19–27 | sus4 | 72–80 | maj9, where it starts |
| 28–36 | minor | 81–89 | maj7 |
| 37–45 | m7 | 90–100 | major |
| 46–54 | m9 | | |

{{engine CHORDS}}

{{engine STRING MCH}}

{{engine CHIPTUNE}}

## Voice and clouds {#engines-textures}

{{engine SPEECH}}

{{engine SWARM}}

{{engine NOISE}}

{{engine PARTICLE}}

## Physical models {#engines-physical}

Both die away by themselves, even with the key still down. `ENV` on top can only make them shorter, so for a long tail set `DECAY` to 2000 ms.

{{engine STRING}}

{{engine MODAL}}

## Drums {#engines-drums}

Six models live on tracks D1–D4: two for the kick, two for the snare, two for the hat. The first of each pair comes from analogue machines and sounds rounder; the second (`SYN` or `RING`) comes from digital ones and sounds sharper.

`KICK`, `SNARE` and `HI-HAT` can go on a synth track as well. The models are the same, the hands are different:

| | D1–D4 | S1–S4 |
| --- | --- | --- |
| The drum's knobs | `TUNE`, `DECAY`, `TONE` and the `SHAPE` page | three on `OSC`, the rest its own |
| Filter, `DRIVE`, LFO, envelope | the mixer's filter only | all the synth pages |
| What sets the length | the model's `DECAY` | the model's `DECAY`, with `ENV` on top |
| Voice | its own, always free | one of the four synth voices |

Why put a kick on S1? To run it through `LADDER`, to give it an LFO, or to play a bass line with it. How to build each drum step by step is in [chapter 12](#drums).

{{engine KICK}}

{{engine SYN KICK}}

{{engine SNARE}}

{{engine SYN SNARE}}

{{engine HI-HAT}}

{{engine RING HAT}}
