# LIVE: four knobs and two scenes {#live}

In `LIVE` the mix becomes an instrument. Four knobs move many parameters at once, two scenes hold two states of the sound, and the white keys switch tracks off in groups. The song underneath is not rewritten: turn a knob back and everything is as it was.

![The LIVE page at the start](screen:live-empty)

Hold [[HOME]] and press [[SEL]]. The same press takes you out. The mine cart runs between terricons A and B, below it you see which tracks are sounding, and lower still the four knobs. `ACTIVE` or `BYPASS` at the top right says whether `LIVE` is at work. While it is, it works on every page and not only on its own.

{{params LIVE}}

On this page the white keys are controls. The black ones go on playing the picked sound.

## The knobs as they come {#live-knobs}

![The filter to the left, space and heat added](screen:live-macros)

Three of the knobs work even without scenes. Let them go back to zero and the mix is clean. To have scenes and groups at once, take a demo and the [ready set](#ready-sets) that goes with it.

- **`FILTER`** is a filter on the whole mix, 12 dB an octave, the last thing in the chain. At −20 it cuts everything over 1.8 kHz, at −30 over 591 Hz, at +10 under 65 Hz, at +20 under 220 Hz. What you hear also goes to USB 1–2; the separate tracks on USB 3–10 do not get it.
- **`SPACE`** means more `HALL` (up to +65) and more `ECHO` (up to +45). It pulls only the tracks that have some `SEND`. If the kick and the bass are at 0, they stay dry even at `SPACE` 100.
- **`HEAT`** means more `DRIVE` (up to +85) and `WARMTH` (up to +40) on the master. If `MIX` on the `MASTER` page is 0, this knob does nothing.

The values are added to what the pages say and never leave 0–100. On the club recipe `HEAT` 45 adds 0.8 dB of loudness, and density. At 60 the hits are going flat (crest factor 8.3 instead of 12.6), and from 88 everything is at its maximum.

## Scenes A and B {#scenes}

A scene is a snapshot of 63 values: `VOL`, `SEND` and `PAN` of every track, the first two knobs of its sound, `DRIVE`, the synths' `CUTOFF` and `RES`, the hall's `AMOUNT` and `TIME`, the echo's `AMOUNT` and `FEEDBACK`, and the three knobs of `MASTER`. Engines, notes, `GLUE`, `EQ`, tempo and sidechain are not in it.

![A, B and the morph between them](diagram:30-scenes-morph)

The easiest way is to make the scenes out of two patterns. Then nothing has to be turned back.

::: steps Two scenes from two patterns
1. Take the [club recipe](#recipe-club) in pattern 8. [[HOME]] + [[OCT-]] copies it.
2. [[HOME]] + white 7, then [[HOME]] and [[OCT+]] twice: pattern 7 is now a copy.
3. In pattern 7 press [[HOME]] to the `PATTERN` tab and set [[K2]] `MIXER` and [[K3]] `EFFECT` to `OWN`. Without that [volumes and effects are shared](#own-sounds), and the break would change both patterns.
4. Make the break: `VOL` D1 0 and S2 50, `SEND` S3 100. `HALL` 60, `TIME` 70. `FEEDBACK` 55.
5. [[HOME]] + [[SEL]]. Hold [[EDIT]] and press white 2: `SCENE B CAPTURED`.
6. [[HOME]] + white 8, [[EDIT]] + white 1: `SCENE A CAPTURED`.
:::

![Both scenes captured](screen:live-ready "row")
![The morph halfway](screen:live-half "row")
![Scene B](screen:live-b "row")

Now white 1 goes to A, white 2 to B, and [[K1]] travels between them. Capturing always takes what the pages say, without macros and locks, and afterwards all four knobs of `LIVE` are at rest. While only one scene is captured, the screen asks you to `CAPTURE BOTH`.

## What MORPH does {#morph}

`MORPH` works out every value on its own: A plus the difference times the position of the knob. Only the values that differ move. In our pair there are six:

| `MORPH` | 0 (A) | 25 | 50 | 75 | 100 (B) |
| --- | --- | --- | --- | --- | --- |
| D1 `VOL` | 100 | 75 | 50 | 25 | 0 |
| S2 `VOL` | 100 | 88 | 75 | 63 | 50 |
| S3 `SEND` | 50 | 63 | 75 | 88 | 100 |
| `HALL` `AMOUNT` | 40 | 45 | 50 | 55 | 60 |
| `HALL` `TIME` | 45 | 51 | 58 | 64 | 70 |
| `ECHO` `FEEDBACK` | 35 | 40 | 45 | 50 | 55 |

The path is straight in the knobs' numbers, not in loudness. `VOL` follows a square, so halfway along the kick is already 12 dB quieter than in A, and it vanishes nearer the beginning than the end. To keep it longer, leave its `VOL` at 20 in B instead of 0.

::: warning A scene holds its values
While `LIVE` is at work, everything that differs between the scenes stands where the scene says. You turn the fader of D1 and hear nothing: the scene is stronger. The same goes for another pattern or preset. Your change is not lost, and you will hear it when you press 3 (`LIVE BYPASS`). So put into the pair only what really has to move.
:::

## Together with locks {#live-locks}

Locks stay alive under a scene. `LIVE` shifts the value, and the lock counts from the new place. We checked it on a kick with `VOL` 100 and a lock of 50 on the fifth step. In A that hit is 12 dB quieter than its neighbours. In B, where `VOL` is 60, the ordinary hits stand at 60 and the locked one at 10, which is barely heard. The difference of 50 clicks is still there, and in decibels it is larger down at the bottom.

- Locks do not change when you turn `LIVE`, and once it is off they sound as recorded.
- A macro that lowers `VOL` hits the quiet steps hardest. Ghost notes go first.
- `LIVE` does not touch locks on the mixer's `FILTER`: that filter is not among its targets.

## MAP: what a knob moves {#map}

White 4 opens `MAP` and takes you back. Each of the four knobs of `LIVE` has four slots.

{{params MAP}}

![What a macro moves and where it is added](diagram:31-macros)

`TARGET` is long: 64 targets. The order is this, counting clicks from `S1 VOL`:

| Clicks | Target |
| --- | --- |
| 0–7, 8–15, 16–23 | `VOL`, `SEND`, `PAN` of tracks S1–D4 |
| 24–31 | `TIMBRE` S1–S4, `TONE` D1–D4 |
| 32–39 | `MORPH` S1–S4, `DECAY` D1–D4 |
| 40–47 | `DRIVE` S1–D4 |
| 48–51, 52–55 | `CUTOFF`, `RES` S1–S4 |
| 56–59 | `HALL`, `TIME`, `ECHO`, `FEEDBACK` |
| 60–63 | The master's `DRIVE`, `WARMTH`, `MIX`, then `DJ FILTER` |

**Depth with a sign.** `DEPTH` +50 adds 50 clicks with the knob fully up, −50 takes 50 away. A knob moves all its slots at once, so one thing can grow while another falls. `FILTER` goes both ways: left of the centre its depths change sign. A scene and a macro on the same target add up.

![Four slots of one knob](screen:live-map-space)

::: example A SPACE that clears the kick away
1. `MAP` (white 4). [[K1]] to `3 SPACE`. [[K2]] to slot 3.
2. [[K3]] 59 clicks right: `FEEDBACK`. [[K4]] `DEPTH 35`.
3. [[K2]] to slot 4. [[K3]] 4 clicks right: `D1 VOL`. [[K4]] `DEPTH -100`.
4. White 4. Turn [[K3]]: the space grows and the kick steps back.
:::

At `SPACE` 100 the kick is gone, the hall and the echo are full, the repeats are long. The sidechain goes with the kick, so the bass is set free and gets a little louder. If you do not want that, set `D1 VOL` to −50: the kick steps back by 12 dB and stays.

`DEPTH` 0 switches a slot off (`OFF`) but keeps its target. The slots are shared by all patterns and are saved with the settings.

## Mute groups {#mute-groups}

![Another plan: groups 5–8 build a track one after another](diagram:32-mute-groups)

A group is a remembered picture of the mutes: white 5–8 call it up, [[EDIT]] + 5–8 store what is muted right now. White 9–16 mute one track each, S1–D4.

::: steps Four groups for the loop
1. Everything sounds: [[EDIT]] + 5. Group 1 is "all".
2. White 10 and 13 (S2, D1): [[EDIT]] + 6. Group 2 is "no low end".
3. Also 14 and 15 (D2, D3): [[EDIT]] + 7. Group 3 is "chords alone".
4. White 5, then 10 and 11: [[EDIT]] + 8. Group 4 is "drums alone".
:::

A group switches at once, without waiting for the end of the bar: press a touch before the beat. It clears the solos, and an empty one says `EMPTY`.

## Ready sets for the demos {#ready-sets}

![Over scenes of your own the FM-1 asks first](screen:live-ask)

The FM-1 has a ready set for each demo: scenes A and B, the slots of the knobs and four groups.

::: steps Playing a demo by hand
1. Pick a demo: [[HOME]] + white 1–6. Open `LIVE`: [[HOME]] + [[SEL]].
2. Hold [[EDIT]] and press white 9 for the first demo, 10 for the second, and so on to 14 for the sixth. The screen says `LIVE SET` and the name.
3. The sound is still the same: `LIVE` is in `BYPASS` and the knobs are at rest. [[PLAY]], white 1, and take [[K1]] from A to B.
4. The groups follow one plan in every set. White 5 is drums alone, 6 bass and drums, 7 a break without bass and kick, 8 everything.
:::

The scenes of a set are counted from what the pages say at the moment of the press, so it suits a demo you have changed as well. Hence the order: first the pattern, then the set.

If `LIVE` already holds something of yours, the FM-1 asks: `OVER YOUR SCENES? KEY AGAIN`. Keep [[EDIT]] down and press the same key once more. Let go, or press another one, and nothing has changed. [[EDIT]] + white 16 brings yours back (`LIVE SET AS BEFORE`) until the power goes off. Go through the ready sets one after another as you like: yours are still the ones that come back. A ready set you have altered is asked about too before it is replaced. 16 still brings back the scenes you made yourself; if there were none, the altered set.

## LIVE, patterns and the song {#live-song}

- **Patterns.** Scenes, slots and groups are one set for the whole FM-1. [[HOME]] + a white key changes the pattern on the `LIVE` page too, and everything a scene holds stays at its values: even with a pattern that has its own mixer, the levels do not change.
- **The song.** Every row of a song has mutes of its own. A group from `LIVE` adds to them and takes none away: if the row keeps D1 silent, the group "all" will not bring it back. A song's start lifts the mixer's mutes, so press your group after it.
- **Saving.** [[SAVE]] keeps scenes, slots and groups, and when the FM-1 is stopped it does this by itself. After power-on `LIVE` is always in `BYPASS`, the knobs are at rest and the scenes are in place.
- **Limits.** `LIVE` does not move `GLUE`, `EQ`, `GAIN`, the hall's `TONE`, the echo's `TIME`, the mixer's filter, `WIDTH`, the sidechain or the tempo. Movements of its knobs are not recorded into the pattern; [locks](#locks) are there for that.

## Every press {#live-keys}

{{shortcuts LIVE}}

{{shortcuts MUTE groups}}
