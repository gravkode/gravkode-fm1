# The path of a sound {#sound-path}

On its way from the key to the speaker a sound passes a dozen places, and each does something to it. Once you know the order, "why is it dull?" and "why does it rasp?" turn into a short walk: start at the beginning and see where it changed.

## A synth track {#path-synth}

![One voice of tracks S1–S4. Orange is sound, violet is movement](diagram:03-synth-track)

It starts with the **engine**, which makes the raw tone. Synth tracks have 21 of them, and [chapter 9](#engines) describes each. After that, always in the same order:

1. **OUTPUT** takes the engine's main output, its second one (`AUX MIX`) or a blend, and sets the level.
2. **SUB** adds an octave or two below.
3. **DRIVE** saturates what came out, SUB included.
4. **FILTER** takes away what you don't need and gives movement.
5. **ENV** decides how long the note lives. How hard you played works here too.
6. **The mixer** puts the track in its place: volume, a simple filter of its own, sidechain, pan, send to the effect.

The order has consequences. `DRIVE` comes before the filter, so the filter also cuts the dirt that drive has added: if you want the edge, open `CUTOFF`. `SUB` comes before `DRIVE`, so a lot of sub with a lot of drive will growl together. `LEVEL` on `OUTPUT` turns the engine down and leaves SUB alone: that is how you keep only the bottom.

Movement comes in from the side. [[LFO]] sways one of four places, the envelope can open the filter as well as the volume, and `DRIFT` quietly shifts pitch, colour and cutoff, a little differently in every voice.

## A drum track {#path-drum}

![A drum's path is shorter: what it needs is inside the model](diagram:04-drum-track)

Tracks D1–D4 have a different set. A drum dies away by its own `DECAY`, so it has no `ENV`, `LFO`, `FILTER`, `CHARACTER`, `SUB` or `UNISON` pages. It has `SHAPE` and `CLICK` instead, and its filter waits in the mixer: [[SEL]] to the `FILTER` page.

In kicks `CLICK` sounds after `DRIVE`, so it stays clean. In snares and hats it is the other way round: the click goes through the drive with everything else.

## Where to find it {#path-pages}

| Question | Page | How to get there |
| --- | --- | --- |
| What is sounding? | `OSC`, `SHAPE` | [[EDIT]] |
| What colour is it? | `FILTER`, `FLT MOD` | [[EDIT]] again |
| How much dirt and bottom? | `CHARACTER`, `SUB` | [[EDIT]] again |
| Is it wide? | `UNISON`, `PAN` in the mixer | [[EDIT]], [[SEL]] |
| How long does it live? | `ENV`, `ENV 2` | [[ENV]] |
| Does it move? | `MOD` | [[LFO]] |
| Where is it in the mix? | `MIXER` | [[SEL]] |

[[EDIT]] opens the page you were on last time and then steps on. Hold [[EDIT]] and turn [[SELECT]] to jump several tabs at once.

## Three volumes {#path-levels}

A sound has three level knobs, and they do different things.

- `LEVEL` (the fourth knob on `OSC`) is the engine's level **before** `DRIVE`. Less `LEVEL`, less dirt.
- `VOL` in the mixer is the track's place among the others. The character stays the same.
- [[MASTER]] is the volume of the speaker and the headphones. It doesn't touch a recording over USB.

::: tip Rasping?
Walk from the beginning. First the track's `DRIVE` and `RESONANCE`, then its `VOL`, then `DRIVE` on the `MASTER` page. The last thing in the chain is a limiter. It looks after your ears, but with every track at full it flattens the mix. Bring all the `VOL`s down by a third and get the loudness back with [[MASTER]].
:::

From key to sound takes 12 to 17 milliseconds, about as long as sound needs to reach you from a guitar amp five metres away.
