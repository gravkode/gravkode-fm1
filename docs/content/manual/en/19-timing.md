# Swing, micro timing, ratchets {#timing}

A straight grid sounds right. Music more often sounds slightly wrong, and that is what keeps you there. This chapter has everything that shifts, speeds up and splits the steps.

## Tempo {#timing-tempo}

![A tempo tapped with a finger](screen:seq-tap)

[[K1]] on `HOME`, on `TEMPO` or on the grid sets the tempo, from 30 to 300 BPM. All patterns share it until one of them gets [its own](#own-tempo).

You hear the song but do not know the number? Open `TEMPO` ([[HOME]] again) and tap the beats on any key. At first the screen asks to `TAP AGAIN`; from the third tap it tells you the tempo: `TAP TEMPO 95`. It averages the last four.

One step at a speed of `1/16` lasts 15000 / BPM milliseconds. At 120 that is 125 ms, at 140 it is 107 ms. The number will come in handy.

## Swing {#timing-swing}

![A track's SWING: K2 on the TEMPO page](screen:seq-swing)

`SWING` holds back every second step. The first sixteenth stands, the second comes late, the third stands. At 50 % everything is even, at 67 % you get triplets, at 75 % the delay reaches half a step.

| `SWING` | Late by, at 120 BPM | Where it lives |
| --- | --- | --- |
| 50 % | 0 ms | techno, electro, all things machine |
| 54 % | 10 ms | barely felt: the groove has lost its iron |
| 56–58 % | 15–20 ms | house |
| 60–62 % | 25–30 ms | hip-hop, garage, slow breaks |
| 66–67 % | 40–42 ms | a triplet shuffle |

- [[K2]] changes the swing of the **picked** track.
- [[SEQ]] + [[K2]] changes the swing of **all** at once: `SWING ALL 56%`.

Start with one value for all. Then try giving the hats 2–4 % more than the kick and bass. Ten milliseconds of difference do not read as a mistake. They read as a drummer.

A track that plays only odd steps does not hear swing: a kick on 1, 5, 9, 13 is deaf to it. For swing to work something has to sound on 2, 4, 6… Quiet hats usually do the job.

::: note Swing and slow tracks
The even sixteenths are the ones held back. A track at `SPEED` 1/8 or slower stands only on odd ones, so swing passes it by.
:::

## The speed of a track {#timing-speed}

`SPEED`, on [[K4]], says what note value hides behind one step: `1/16`, `1/8`, `1/4` or `1/2`. The number of steps stays the same, and they take two, four or eight times as long.

It is a cheap road to long forms. A pad at `SPEED` 1/2 with sixteen steps lasts eight bars; with 64 steps, thirty-two. The drums meanwhile run on in sixteenths.

## Micro timing {#timing-micro}

![Step 13 is late by 12 %](screen:seq-micro)

Swing moves all even steps alike. `MICRO` moves a single one: hold it, hold [[EDIT]] and turn [[K1]]. The range is −50…+50 % of a step, left for early, right for late. At 120 BPM one per cent weighs 1.25 ms. Notes [recorded with `QUANTIZE` `OFF`](#recording-quantize) bring their `MICRO` with them.

![Where the hit moves to](diagram:21-microtiming)

- **Snare +8…+12 %.** The bar leans back in its chair. The root of slow hip-hop.
- **Snare −5…−8 %.** The song is in a hurry though the tempo has not moved.
- **Off-beat hat +5 %, on-beat hat 0.** Swing that shows in no setting.
- **A flam by hand.** A ready one [comes further on](#timing-flam). For a wider gap: step 4 soft (`VELOCITY` 45) with `MICRO` +50, step 5 loud with `MICRO` −20. That leaves 30 % of a step between them, and the ear hears one hit with a run-up.

::: note Nothing comes before the beginning
The very first step after [[PLAY]] cannot be played early: there was nothing before it. The same goes for the first step of a pattern that has just come in. On the next time round the shift works.
:::

## Ratchets {#timing-ratchet}

![RATCHET X3 on the last hat](screen:seq-ratchet)

`RATCHET` repeats a step's note 2, 3, 4, 6 or 8 times, spread evenly over its whole length. With the step held and [[EDIT]] held, turn [[K2]]. The first click is `FLAM`, [about it below](#timing-flam); after it come `X2`, `X3` and the rest.

![One step cut into parts](diagram:22-ratchet)

Its strength comes from `DURATION`:

| `DURATION` | `RATCHET` | What you get |
| --- | --- | --- |
| 1 | `X2` | two thirty-seconds: the classic hat stutter before a kick |
| 1 | `X3` | three hits in a sixteenth, as in trap |
| 2 | `X3` | sixteenth triplets |
| 4 | `X3` | eighth triplets across a whole beat |
| 4 | `X8` | a long roll of thirty-seconds |

Leave the steps the roll runs over empty, or both will talk at once. On a track with the arpeggiator on, `RATCHET` does nothing: the step sounds once and the arpeggiator does the splitting.

::: example A fill at the end of the bar
Snare, step 13, `DURATION` 4, `RATCHET` `X6`, `VELOCITY` 80. A roll of sixteenth triplets takes the last beat. Give it the condition `4:4` and it will sound once in four bars. Conditions come next.
:::

## Flam {#timing-flam}

![RATCHET FLAM on the snare](screen:seq-flam)

A flam is a drummer's trick: two sticks land almost together, the soft one a hair before the loud one. The hit sounds wider and heavier than one stick can make it. Hold a step, hold [[EDIT]] and turn [[K2]] one click right: `RATCHET FLAM`.

The soft hit has half the strength of the step and comes 25 ms before it. The gap is the same at 80 BPM and at 170, so a flam stays a flam and never falls apart into two notes. The loud hit stands where the step stood, `MICRO` included.

- **Snare on 13, plain on 5.** The second backbeat weighs more, and the bar leans on it.
- **Snare on 16 with `COND` `4:4`.** A heavy full stop at the end of every fourth bar.
- **A synth stab.** The chord gets a short bite in front.

The very first step after [[PLAY]], and the first of a pattern that has just come in, play without the soft hit: there is no time before them. With the arpeggiator on there is no flam either.

{{shortcuts timing}}
