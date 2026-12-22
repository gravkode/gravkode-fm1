# Envelope and LFO {#envelopes-lfo}

A sound that doesn't change slips out of your attention within seconds. The envelope changes it once a note. The LFO changes it all the time, round and round.

## The envelope {#envelope}

![Four stretches: ATTACK, DECAY, SUSTAIN, RELEASE](diagram:08-envelope)

An envelope describes how loud a note is from the moment you press the key until silence. `ATTACK` is the way up. `DECAY` is the fall to the level `SUSTAIN`, where the note lives while you hold it. `RELEASE` is the tail after you let go. Three of them are times, and `SUSTAIN` is a level. That is the one people mix up.

![The picture on the screen changes with the knobs](screen:env)

{{params ENV}}

{{params ENV 2}}

Only synth tracks have an envelope. Drums die away by themselves.

### Five shapes {#envelope-shapes}

![Five shapes worth knowing](diagram:ch-envelopes)

Set them one after another on any sound, and you get five different instruments out of one engine. The numbers under the pictures are `ATTACK`, `DECAY`, `RELEASE`, `SUSTAIN`.

- `CURVE` `EXP` falls fast at first and takes its time at the end, the way strings and cymbals die. `LIN` is even and suits pads.
- `RANGE` `SHORT` divides all the times by ten. The knob then moves in steps of 2 ms, fine enough for an exact tick or a short thump.

::: tip A click at the start?
`ATTACK` 0 clicks on a low sound. Sometimes you want that. If you don't, set `ATTACK` to 20 ms, or `RANGE` to `SHORT` and 4–10 ms.
:::

### The envelope and the filter {#envelope-filter}

The same envelope can move the filter: that is the knob `ENV AMT`. Plus opens the filter on the hit and closes it along with the decay, minus does the opposite. +25 is four octaves at the peak. It is the shortest way to a sound that talks, and there is more about it in the [chapter on the filter](#filter).

## The LFO {#lfo}

![One slow wave and four places to send it](diagram:09-lfo)

An LFO (low frequency oscillator) is a slow sine which you don't hear, but which turns a knob for you. A track has one, shared by all its voices. It never stops, and a new note doesn't restart it, so each note catches it in a different place.

![The MOD page: the LFO button](screen:lfo-cutoff)

{{params MOD}}

### Four places {#lfo-destinations}

| `LFO DEST` | What it moves | `LFO DEPTH` 100 | What for |
| --- | --- | --- | --- |
| `TIMBRE` | [[K1]] of the `OSC` page | ±50 of the knob | The engine's colour: folds, index, formant |
| `MORPH` | [[K2]] of the `OSC` page | ±50 of the knob | The engine's second dimension |
| `PITCH` | the pitch | ±2 semitones | Vibrato, a siren |
| `CUTOFF` | the filter's cutoff | ±4 octaves | Breathing, wah, wobble |

The third knob of `OSC` doesn't listen to the LFO: use locks for that one.

### How fast {#lfo-rate}

![A lock in place of the LFO: movement in strict time](screen:lock-cutoff)

The LFO doesn't follow the tempo, but the number you need is easy to find. At 120 BPM:

| `LFO RATE` | One turn | What it feels like |
| --- | --- | --- |
| 0 | 20 s | A change in the weather |
| 1 | 4 s | Two bars |
| 2 | 2.2 s | About a bar |
| 5 | 1 s | A half note |
| 10 | 0.5 s | A quarter note |
| 20 | 0.25 s | An eighth |
| 25–30 | about 0.2 s | Vibrato |
| 50 | 0.1 s | A tremble |
| 100 | 0.05 s | Roughness already |

It will still drift a little against the grid. For movement that keeps strict time use locks: there every step stays where you put it.

### Four recipes {#lfo-recipes}

| Sound | `LFO RATE` | `LFO DEPTH` | `LFO DEST` |
| --- | --- | --- | --- |
| Vibrato on a long note | 28 | 4–8 | `PITCH` |
| A pad that breathes | 1 | 15–25 | `CUTOFF` |
| Wobble bass | 10 or 20 | 40 | `CUTOFF`, `FILTER` `LADDER` 440 Hz |
| A wandering colour | 1–2 | 20–40 | `TIMBRE` |

`LFO RATE` and `LFO DEPTH` can be locked. Vibrato on the last note of a phrase only, a wobble that speeds up in the fourth bar: these are ordinary locks. And the modulation wheel of a MIDI keyboard (CC 1) turns `LFO DEPTH`.

## Movement you don't have to ask for {#motion-other}

Besides these two, a sound is moved by how hard you play (`VEL` on `FLT MOD`), by pressing on a key you are holding (it opens the filter by up to two octaves, if the filter is working) and by `DRIFT` on [`CHARACTER`](#character).
