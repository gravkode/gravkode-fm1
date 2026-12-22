# The filter {#filter}

A filter takes some of the frequencies away. It sounds like a loss, but this is where a sound gets its face: what is left stands out.

## Two main knobs {#filter-basics}

`CUTOFF` is the place where the filter begins to work. `RESONANCE` lifts a narrow strip right at that place: first it is a shine, then a voice, then a whistle.

![The curve on the screen shows both the cutoff and the resonance](screen:filter)

Landmarks for `CUTOFF`: 180 Hz leaves only the sub, 300–600 is a dark bass, 1–2K a warm middle, 5K takes the gloss off, and `LP` at 19.9K is switched off altogether and costs the processor nothing.

{{params FILTER}}

## Two filters a track {#filter-two}

There is another, simpler one in the mixer: left cuts the top, right cuts the bottom, off in the middle. Drums have it too. The filter on the `FILTER` page makes the colour; the mixer's filter clears space and closes a track before a drop. It is in the [chapter on the mixer](#mixer).

## Six models {#filter-types}

![What each model leaves](diagram:10-filters)

| `TYPE` | What it does | How its resonance behaves | What for |
| --- | --- | --- | --- |
| `LP` | Takes the top off, 12 dB an octave | Ringing, gets louder itself | Anything, transparent |
| `BP` | Leaves a band around the cutoff | Narrows the band, the sound gets quieter | A telephone, vocal lines, percussion |
| `HP` | Takes the bottom off | Underlines the edge | Hats, pads that keep out of the bass |
| `LADDER` | Takes the top off, 24 dB an octave | Soft, the low end stays | Basses, warm pads |
| `ACID` | 18 dB, overdrives early | Squeals and growls, the low end thins | Acid lines |
| `DIRTY` | 12 dB, its peak clipped | Hoarse, the level doesn't jump | Industrial, aggressive leads |

You hear the difference best on a sawtooth. Set `ANALOG` (`SQUARE` 0, `SAW` 50, `DETUNE` 50), `CUTOFF` 622 Hz, `RESONANCE` 60, and turn `TYPE`.

::: warning BP and resonance
The narrower the band, the less gets through it. At `RESONANCE` 85 `BP` is 16 dB quieter than without it. Raise `VOL`, and remember to bring it back when you change the model.
:::

## A filter that moves {#filter-motion}

![Three ways to open the filter without your hands](screen:flt-mod)

**`ENV AMT`** ties the filter to the envelope. +10 makes the hit noticeable, +25 already talks, +40 quacks. Negative numbers close the filter on the hit and let it go afterwards: the note seems to bloom.

**`KEY TRACK`** leads the filter along the keyboard. At 100 it follows octave for octave from `C4`, and the colour is the same on every key. At 0 high notes are darker than low ones.

**`VEL`** listens to how hard you play: soft notes are darker, by up to four octaves. 100 is strong, 30 is natural.

{{params FLT MOD}}

All of this is added to `CUTOFF`. When you give a lot of `ENV AMT`, bring `CUTOFF` down: movement needs somewhere to open from.

## Five settings to start from {#filter-recipes}

| Sound | `TYPE` | `CUTOFF` | `RESONANCE` | `ENV AMT` | [[ENV]] `DECAY`, `SUSTAIN` |
| --- | --- | --- | --- | --- | --- |
| A round bass | `LADDER` | 179 Hz | 5 | +10 | 600 ms, 60 |
| A bass that talks | `LADDER` | 311 Hz | 25 | +25 | 400 ms, 40 |
| Acid | `ACID` | 156 Hz | 75 | +30 | 240 ms, 0 |
| A pluck | `LP` | 440 Hz | 30 | +25 | 300 ms, 0 |
| A pad behind the window | `LP` | 1.2K | 5 | 0 | `ATTACK` 800 ms, 80 |

## The filter and locks {#filter-locks}

`CUTOFF`, `RESONANCE`, `TYPE`, `ENV AMT`, `KEY TRACK` and `VEL` can be locked on a step. Start with `CUTOFF` on three steps out of sixteen. To make it glide instead of jumping, add `SLIDE` ([the chapter on locks](#locks)).
