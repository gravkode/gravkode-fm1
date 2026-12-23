# Synthesis from nothing {#synthesis}

This chapter is for someone who has never made a sound. By the end you will have a bass you like, and you will know why it sounds the way it does. You need the FM-1, headphones and half an hour. The small speaker won't show you the low end.

## Three questions {#synthesis-questions}

![Every sound asks three questions](diagram:ch-three-parts)

What is sounding? How bright is it? How long does it last? Nearly all synthesis, from the analogue cabinets of the seventies to your FM-1, is answers to these three. The first lives on the `OSC` page, the second on `FILTER`, the third on `ENV`.

## A wave and its harmonics {#synthesis-waves}

A note is a vibration that repeats. The A above middle C (`A4`) repeats 440 times a second, the one an octave below half as often. That is pitch.

Colour depends on the shape of the vibration. The plainest shape, a sine, sounds like a tuning fork. Any more complicated one can be taken apart into sines at twice, three times, four times the frequency of the note and so on. They are called **harmonics** (or overtones), and it is their mixture that your ear reads as "violin", "clarinet", "sawtooth".

![Four waves and what they are made of](diagram:ch-waves)

Hear it for yourself. On [[S1]] turn [[ALGO]] to `ANALOG` and press [[EDIT]].

![A plain sawtooth: SQUARE 0, SAW 50, DETUNE 50](screen:osc-analog)

| Set | You hear |
| --- | --- |
| `SQUARE` 0, `SAW` 0 | A triangle: soft, almost no overtones |
| `SQUARE` 0, `SAW` 50 | A sawtooth: every harmonic, bright and sharp |
| `SQUARE` 50, `SAW` 0 | A square: only the odd harmonics, hollow like a clarinet |

Keep `DETUNE` at 50: both waves at the same pitch. For a sine take another engine, `FM 2-OP`, with `INDEX` 0 and `FEEDBACK` 50. Noise lives in the engine `NOISE`.

## Your first bass {#synthesis-bass}

Start with the sawtooth. It has everything in it, and what you are about to do is called subtractive synthesis: take something rich and remove what you don't need.

::: steps From a sawtooth to a bass
1. [[ALGO]] to `ANALOG`. [[EDIT]], the `OSC` page: `SQUARE` 0, `SAW` 50, `DETUNE` 50.
2. Hold [[EDIT]] and press [[OCT-]] twice. The fifth white key now plays `C2`. The sound grows slowly and takes ages to fade: no bass yet.
3. [[ENV]]: `ATTACK` 0, `DECAY` 400 ms, `RELEASE` 120 ms. [[ENV]] again, `SUSTAIN` 40. Now the note hits at once, sinks, and stops when your hand does.
4. [[EDIT]] to `FILTER`: `TYPE` `LADDER`, `CUTOFF` 311 Hz. Dark, but it means business.
5. `RESONANCE` 25. A light voice appears at the edge of the cut.
6. `ENV AMT` +25. The filter opens at the start of every note and closes along with the envelope. The bass begins to talk.
7. [[EDIT]] to `CHARACTER`: `TYPE` `TUBE`, `DRIVE` 35. Closer and denser, at almost the same level.
:::

![Steps 4–6: the filter nearly closed, the envelope opening it](screen:filter-ladder "row")
![Step 3: a sharp start, a quick fall to 40](screen:env-2-bass "row")

Now play something with it. [[SEQ]] and a few steps:

```grid
S1 C2 . . C2 . . C2 . . . D#2 . C2 . A#1 .
# 120–126 BPM. The gaps matter as much as the notes
```

## Four roads from here {#synthesis-roads}

Save your bass in a free slot ([chapter 16](#presets)) and change one thing at a time. All the numbers below were tried on this very sound.

| I want it | Change |
| --- | --- |
| Deep and round | `CUTOFF` 179 Hz, `RESONANCE` 5, `ENV AMT` +10, `SUB` `LEVEL` 60, `SUSTAIN` 60 |
| Acid | `TYPE` `ACID`, `CUTOFF` 156 Hz, `RESONANCE` 75, `ENV AMT` +30, `DECAY` 240 ms, `SUSTAIN` 0 |
| Fat and wide | `SQUARE` 45, `DETUNE` 52, `CUTOFF` 622 Hz, `RESONANCE` 10, `ENV AMT` +10 |
| A short pluck | play two octaves up, `TYPE` `LP`, `CUTOFF` 440 Hz, `RESONANCE` 30, `DECAY` 300 ms, `SUSTAIN` 0 |

`ACID` loses its low end at high `RESONANCE`. Play it an octave up and give the weight back with `SUB` on the `CHARACTER` page: 40.

## A phrase book {#synthesis-words}

People talk about sound in words, and knobs have names. Here is a bridge between them.

| The sound is | Turn |
| --- | --- |
| muddy | `CUTOFF` up, less `SUB` |
| harsh, prickly | `CUTOFF` down, less `RESONANCE`, `ATTACK` 20–40 ms |
| thin | `SUB` 30–50, an octave down, `UNISON` 2 |
| limp, no punch | `ATTACK` 0, more `ENV AMT`, shorter `DECAY` |
| dry, lonely | longer `RELEASE`, `SEND` 20–40 |
| dead, frozen | `DRIFT` 30, a slow [[LFO]] |

A good exercise: on a factory sound take `SUB` off, open `CUTOFF`, set `SUSTAIN` 100, and you will see what it is made of.

## Other ways to make a tone {#synthesis-methods}

Subtractive synthesis is only one road. The FM-1's engines know several more, and the three questions stay the same.

- **FM**: one sine shakes another so fast that overtones appear out of nowhere. All of [chapter 11](#six-op-fm) is about it.
- **Wavetable**: a point travels over a map of shapes. [`WAVETABLE`](#engine-wavetable).
- **Additive**: you put the harmonics together by hand. [`ADDITIVE`](#engine-additive).
- **Physical modelling**: a string or a bell, and you do the hitting. [`STRING`](#engine-string), [`MODAL`](#engine-modal).
- **Grains**: a cloud of short scraps. [`SWARM`](#engine-swarm), [`GRAIN`](#engine-grain), [`PARTICLE`](#engine-particle).
