# Master: DRIVE, GLUE, EQ, GAIN {#master}

The master works on a mix that is already balanced. The last three pages of [[FX]] do four different things: `DRIVE` on the `MASTER` page rounds the peaks and warms, `GLUE` holds the mix together, `EQ` corrects the tone, and `GAIN`, on `MASTER` as well, makes everything louder. On a new FM-1 all four stand at zero.

![The last stretch: the order and the outputs](diagram:ch-master-gain)

The order is fixed: `DRIVE`, `GLUE`, `EQ`, `GAIN`, then the effects and the filter of [LIVE](#live), and only after that the [[MASTER]] knob on the case and the soft limiter. So `GAIN` shares a page with `DRIVE` but works after `EQ`.

::: warning Two different MASTERs
The `MASTER` page is processing: you hear its `DRIVE` and `GAIN` on USB as well. The [[MASTER]] knob on the case is the volume of the headphones and speakers. It does nothing to USB, so a recording does not depend on how loud you listen.
:::

## MASTER: drive and warmth {#master-drive}

{{params MASTER}}

![The harder it is pushed, the angrier the miner](screen:master-drive)

`DRIVE` saturates the whole mix and evens out the level itself. So the first thing it changes is the peaks, and only then the loudness.

`MIX` blends the saturation with the clean sound. At `DRIVE` 50 the crest factor is 14.2 with `MIX` 40, 12.7 with 75 and 11.6 with 100.

`WARMTH` mixes a darker copy into the saturation. At 100 the top above 10 kHz goes down by 6 dB and the region near 3 kHz by 3, while the lows do not move. At 0 the mix stays sharp.

Here is the [training loop](#training-loop) with a balance, a sidechain and a small hall, `WARMTH` 40, `MIX` 75:

| `DRIVE` | 0 | 20 | 35 | 50 | 65 | 80 | 100 |
| --- | --- | --- | --- | --- | --- | --- | --- |
| Loudness, LUFS | −27.2 | −27.0 | −26.5 | −26.2 | −25.9 | −24.7 | −23.1 |
| Peak, dB | −12.2 | −12.9 | −13.8 | −14.2 | −14.6 | −15.9 | −17.2 |
| Crest factor, dB | 15.9 | 14.9 | 13.4 | 12.7 | 12.0 | 9.5 | 6.6 |

Work at 15–30: the peaks fall by about a decibel and the mix gets no quieter. That is where the room for loudness comes from. Up to 65 it is warmth and density. Above that the gain climbs more steeply, you hear the distortion for its own sake, and the kick goes flat.

![The saturation curves: quiet parts are straight, loud ones bend](diagram:15-saturation)

## GLUE: holding it together {#glue}

`GLUE` is a compressor on the whole mix. It listens to both sides together and turns them by the same amount, so the picture does not sway. The lows are turned down in its ears (under 110 Hz), so that the kick does not tug at the whole mix.

{{params GLUE}}

![The needle: how many decibels are taken off](screen:master-glue)

One knob, [[K1]], moves both the threshold and the ratio. The threshold goes down from −10.7 to −26.5 dB, the ratio up from 2:1 to 3:1. It gives the level back after squeezing by itself. A needle at 1–2 dB is glue; at 4–5 dB you hear it as a style.

On our loop (`ATTACK` 10 ms, `RELEASE AUTO`):

| `GLUE` | 20 | 40 | 60 | 80 | 100 |
| --- | --- | --- | --- | --- | --- |
| The needle on the kick | 0 | 0.4 dB | 1.4 dB | 3.0 dB | 5.4 dB |
| Loudness, LUFS | −26.9 | −26.3 | −25.5 | −24.9 | −24.7 |

- **`ATTACK`** decides whether the hit gets through. At 0.1 ms the compressor catches it too: the mix is louder (−24.9 LUFS) and more even (crest factor 14.4). At 10–30 ms the hits jump forward (16.2). For glue take 1.5–3 ms or more.
- **`RELEASE AUTO`** is quick after a single hit and slow when things stay loud. It suits almost everything. A short time set by hand (100 ms) makes the whole mix pump.
- **`MIX`** below 100 % is parallel compression. `GLUE` 100, `ATTACK` 1 ms and `MIX` 50 % add density (−25.9 LUFS, crest factor 15.0) and keep the clean hit on top.

![Compression at different GLUE settings, and the needle's scale](diagram:16-glue)

::: tip A dense mix does not need GLUE
A compressor needs something to squeeze. On the [club mix](#recipe-club) `GLUE` 64 adds 1.1 dB while `DRIVE` is at 25, 0.8 dB at 60 and only 0.1 dB at 85. Listen without it first, with `GLUE OFF`.
:::

## EQ: tone {#eq}

{{params EQ}}

![The curve on the screen is the curve you hear](screen:master-eq)

Three bands, from −12 to +12 dB in steps of 0.5. `LOW` is a shelf under 120 Hz, `HIGH` a shelf over 7 kHz. `MID` is a bell, narrower than you might think: it touches some two octaves, and `MID FREQ` sets where. Each band has a stop at 0 dB: turn through it and the knob rests there until you make a short pause. You can go back to a flat line without looking.

| `MID FREQ`, the knob | 0 | 20 | 40 | 50 | 60 | 70 | 80 | 100 |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| Frequency | 200 | 380 | 730 | 1.0K | 1.4K | 1.9K | 2.6K | 5.0K |

The number by [[K4]] is the real frequency, not a position. To find what the mix lacks, set `MID` to +12, turn [[K4]] slowly, and when you hear the place bring `MID` back to what you need. That is nearly always within ±3 dB. If it asks for more, go back to the mixer: one sound is at fault, and the mix as a whole is fine.

**Loudness does not live here.** Lifting all three bands together is tempting. But between the `LOW` shelf and the `MID` bell a hole is left, from 120 to 500 Hz, and that is where the body of the kick and the bass is. Here is the club mix raised in two ways. The second came out quieter, and lost six decibels between 180 and 350 Hz. The figures are each band's share of all the energy, dB:

| Band, Hz | 45–90 | 90–180 | 180–350 | 350–700 | Loudness |
| --- | --- | --- | --- | --- | --- |
| `EQ` flat, `GAIN` +9 | −2.3 | −8.2 | −9.8 | −15.4 | 9.0 dB more |
| `LOW`, `MID`, `HIGH` at +9 | −1.3 | −11.0 | −16.2 | −21.6 | 6.6 dB more |

## GAIN: loudness, last of all {#gain}

![GAIN +9 on the club mix](screen:master-gain)

`GAIN` is the fourth knob of the `MASTER` page, from 0 to +12 dB in half decibels. It is clean: tone and balance stay as they are and everything goes up together.

Three decibels on the knob are three decibels in the mix. Once the peaks pass −6 dB the soft limiter begins to bend them, and the crest factor shrinks. At +9 it touches only the tips of the kick, at +12 it flattens every hit. So turn `GAIN` last, when the balance, `DRIVE`, `GLUE` and `EQ` are done, and stop while the kick still hits: mostly that is +6 to +10.

The club mix at USB 1–2:

| `GAIN`, dB | 0 | +3 | +6 | +9 | +12 |
| --- | --- | --- | --- | --- | --- |
| Loudness, LUFS | −24.7 | −21.7 | −18.7 | −15.7 | −12.8 |
| Peak, dB | −11.5 | −8.6 | −5.6 | −3.5 | −2.3 |
| Crest factor, dB | 13.6 | 13.4 | 13.4 | 12.6 | 10.9 |

## What belongs where {#master-notes}

- `MASTER`, `GLUE` and `EQ` cannot be locked on a step and have no MIDI CC. `HEAT` on [LIVE](#live) adds to `DRIVE` and `WARMTH`. It works through `MIX`: at 0 you hear nothing of it.
- The master is shared by all patterns. To give a pattern its own, `GAIN` included, set [[K3]] on the `PATTERN` page to `+MASTER`. It is a handy way to level patterns with each other.
- `HALL` comes before the saturation, so the tail is warmed as well. If it makes mud, turn the hall down and leave `WARMTH` alone.
