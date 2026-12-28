# Drums by hand {#drums}

The FM-1's drums are not samples: a model works them out at every hit. So you can tune a kick to the key of the track, or open a hat with a single lock. Here are three recipes. Each step changes one thing, so that you can hear which.

## Before you turn anything {#drums-before}

A drum played from a key sounds at that key's pitch. The steps of a pattern play its own note: D1 `C2`, D2 `G3`, D3 and D4 `C4`. So shape the sound while the pattern is running.

::: steps The workbench
1. Pick an empty pattern: [[HOME]] and a white key.
2. [[SELECT]] to `D1`, [[SEQ]], white keys 1, 5, 9 and 13.
3. [[EDIT]] opens the drum's pages: `DRUM`, `SHAPE`, `CLICK`, `OUTPUT`.
4. [[PLAY]].
:::

```grid
D1 X...X...X...X...
D2 ....X.......X...
D3 ..X...X...X...X.
D4 ..........x.....
# Four tracks that are handy for hearing everything together
```

## A kick {#drums-kick}

![A kick is three things at once](diagram:ch-kick)

Three things happen in a kick at the same time. The click says "now". The falling pitch punches you in the chest. The level decides how long it goes on. We start with the bare body and add the rest.

![Step 5: pitch, length, top](screen:kick-drum)

::: steps D1, the KICK model
1. `SHAPE`: `PUNCH` 0, `SWEEP` 0, `DRIVE` 0. What is left is a soft push at 65 Hz, the note `C2`.
2. `DRUM`: `TUNE` −3. Now 55 Hz, the note `A1`. Tune the kick to the key of your track.
3. `DECAY` 45. A shorter tail, and room for the bass.
4. `SHAPE`: `PUNCH` 70. There is the punch: the average level goes up by 12 dB.
5. `SWEEP` 60: a slight bend down after the hit. `TONE` 55: a little more top.
6. `CLICK`: `CLICK` 50, `COLOR` stays at `2.0K`. Now you can hear the kick on a phone.
7. `SHAPE`: `DRIVE` 30. Denser, and 4 dB louder.
:::

![Step 7: PUNCH hits, SWEEP bends, DRIVE thickens](screen:kick-shape "row")
![Step 6: the click is separate from the body](screen:kick-click "row")

| I want | Turn |
| --- | --- |
| A long hip-hop sub | `DECAY` 70, `DRIVE` 0, `CLICK` 30 |
| A tight techno kick | `DECAY` 30, `PUNCH` 80, `DRIVE` 60 |
| A dull one, through a wall | `TONE` 20, `DECAY` 65, `CLICK` 60 so that the attack survives |
| A toy, digital | the `SYN KICK` model, `DECAY` 60, `TONE` 30 |

`DRIVE` 100 makes almost a square wave of the kick, 14 dB denser than it began. Beautiful and frightening. Turn `LEVEL` down.

## A snare {#drums-snare}

A snare is two things: a shell, which has a pitch, and wires under it, which hiss. `SNAPPY` decides who gets more.

![SNAPPY 70: the wires in front](screen:snare-shape)

::: steps D2, the SNARE model
1. `SHAPE`: `SNAPPY` 0, `DRIVE` 0. The bare shell, a tom at 196 Hz.
2. `DRUM`: `TUNE` −2, that is 175 Hz. `TONE` 40: fewer overtones, thicker wood.
3. `DECAY` 45: shorter.
4. `SNAPPY` 70. The wires step forward, and the shell has all but gone.
5. `CLICK`: `BODY` 50 brings the shell back over the wires. `CLICK` 40 adds the stick.
6. `SHAPE`: `DRIVE` 25 sews it into one hit.
:::

`BODY` is the secret here. Without it you have to choose between hiss and hum; with it you have both.

| I want | Turn |
| --- | --- |
| A rimshot | `SNAPPY` 10, `DECAY` 20, `TUNE` +7, `CLICK` 70 |
| A loud techno snare | the `SYN SNARE` model, `DECAY` 45, `TONE` 40, `SNAPPY` 60, `BODY` 30 |
| A tom | `SNAPPY` 0, `DECAY` 65, its notes by locking `TUNE` |
| Room around it | mixer, `SEND` 30; `HALL` with `TIME` up to 1 second |

## A hi-hat {#drums-hat}

A hat is metal and noise through a narrow slot at the top of the spectrum.

![A closed hat: short DECAY, high TONE](screen:hat-drum)

::: steps D3, the HI-HAT model
1. `SHAPE`: `NOISE` 0. Pure metal: six square waves that don't get along.
2. `DRUM`: `TONE` 75. The band sits near 3.3 kHz, and the hat is made of tin. `TONE` 85 lifts it to 5.6 kHz: better.
3. `DECAY` 20: closed.
4. `NOISE` 60: air, and the cymbal stops ringing on one note.
5. `CLICK`: `CLEAN`. At 100 it is clean, at 0 dirt is added on top and the level drops by 3 dB.
:::

An open hat is the same sound with `DECAY` 70. Keep it on D4, or make it on the same track with a lock: hold a step and turn `DECAY`. For a ride take `RING HAT`, `DECAY` 60, `TONE` 80, `NOISE` 20.

## A living beat {#drums-alive}

```grid
D1 X.....x.X.....x.
D2 ....X..o.o..X...
D3 X.o.X.o.X.o.X.oo
# The same three drums. A full square is loud, a paler one softer
```

Three things make a machine feel human, and all three are free.

- **Strength.** Steps have a `VELOCITY` of their own. On a drum it works twice: on the volume and on the hit itself. `ACCENT` on `OUTPUT` decides how much the colour changes.
- **Locks.** `TUNE`, `DECAY`, `TONE`, `SNAPPY`, `NOISE` and `CLICK` can be locked on every step. Two kicks at different pitches are already halfway to a bass line.
- **Chance.** The track's `RANDOM` page moves and adds hits a little, once, and writes them into the steps. For a part that changes from round to round give the steps a `COND`. Both are in [chapter 20](#chance), next to `EUCLID`, which spreads the hits for you.

## All the knobs {#drums-knobs}

The knobs of `SHAPE` and `CLICK` are described on the [models' cards](#engines-drums), since each model has its own. These are common to all:

{{params OUTPUT drum}}

::: tip Drums from the keys
On a drum track the keys play the model at their own pitch. `HI-HAT` on low keys turns into a cowbell, `SNARE` with `SNAPPY` 0 into toms. If you want the pitch in a recording, lock `TUNE`: recording from the keys always takes the drum's own note.
:::
