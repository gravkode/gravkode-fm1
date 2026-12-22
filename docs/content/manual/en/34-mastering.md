# Mastering: three ready recipes {#mastering}

Loud club, soft analogue, angry industrial: three recipes from the [training loop](#training-loop) on a new FM-1, with exact values and figures. Take the closest one and then turn knobs, because your track is not this loop. The order is the same in all three: a balance on the mixer, a little `DRIVE`, `GLUE` if the mix asks for it, `EQ` for colour and [`GAIN`](#gain) last.

::: steps How not to spoil the loop
1. Copy the pattern: hold [[HOME]] and press [[OCT-]].
2. Go to another: [[HOME]] and white 7. Paste: [[HOME]] and [[OCT+]] twice (the first press asks).
3. The copy brings its sounds, mixer, effect and master along. You can keep the recipes side by side in patterns 7, 8 and 9.
:::

## What the FM-1 shows and what it does not {#master-meters}

The FM-1 has no LUFS meter. The hints are the columns on `MIXER` (each track's level before the master), the miner on `MASTER` (how hard the saturation is pushed) and the needle on `GLUE`. For exact numbers, record USB 1–2 and measure the loudness there.

| What the recording from USB 1–2 shows | How to read it |
| --- | --- |
| Loudness −13.5 to −16 LUFS | A club track for the dance floor |
| −18 to −21 LUFS | A concert, ambient, material for more mastering |
| Crest factor 10–13 dB | Dense, and the kick hits |
| Crest factor under 8 dB | Loud but flat |

## A loud club mix {#recipe-club}

Tempo 124, sounds from bank `C`. The aim is a balance and not a number: a kick with a body, a bass you hear on small speakers, a limiter that only touches the peaks.

| Stage | Loudness | Peak | Crest factor |
| --- | --- | --- | --- |
| The raw loop, every `VOL` at 100 | −23.2 LUFS | −8.1 dB | 15.8 dB |
| After steps 1–5 | −25.6 | −10.8 | 15.3 |
| `DRIVE` 25 | −25.2 | −12.3 | 13.3 |
| `GLUE` 25 | −25.0 | −12.7 | 12.6 |
| `EQ` | −24.7 | −11.5 | 13.6 |
| `GAIN` +9 | −15.7 | −3.5 | 12.6 |

Up to the last row the mix is quiet, as it should be. `DRIVE` and `GLUE` took two decibels off the peaks, `EQ` added some shine, and `GAIN` lifted it all.

::: example From the loop to the dance floor
1. D1: [[ALGORITHM]] one click right (`ALGO SYN KICK`), [[PRESET]] to `C LYMAN`. `DRUM`: `TONE` 80. `SHAPE`: `SWEEP` 48, `DRIVE` 0.
2. S2: `FILTER` `CUTOFF` 766 Hz, `CHARACTER` `DRIVE` 70, `SUB` `LEVEL` 60 and `OCTAVE -1`.
3. `VOL` D1 100, S2 100, S3 80, D2 72, D3 80. `SEND` D2 30, D3 10, S3 50, the others 0. D3 `L15`, S3 `WIDTH 60%`. The mixer's filter on D1 one click right: `HP 22`.
4. Sidechain on S2: D1, 75 %, −36 dB, 1 ms, 100 ms, 4:1.
5. `HALL` 40 / 45 / 50, `ECHO` 35 / `1/8.` / 35.
6. `MASTER`: `DRIVE` 25, `WARMTH` 40, `MIX` 100. `GLUE` 25, `ATTACK` 3.1 ms.
7. `EQ`: `LOW` 0, `MID` +3 at 1.9 kHz, `HIGH` +3.
8. `MASTER`, [[K4]]: `GAIN` +9.
:::

![The mixer: kick and bass at 100, the rest around them](screen:club-mixer "row")
![The bass ducks under the kick](screen:club-sidechain "row")
![A calm miner, GAIN +9](screen:club-master "row")

### A balance to aim at {#balance-target}

The average of nine club records: how much energy each band holds when everything together is zero. Beside it, our mix after step 8.

| Band, Hz | What lives there | Records, average | Our mix |
| --- | --- | --- | --- |
| 20–45 | The very bottom, felt in the body | −9 dB | −10.7 dB |
| 45–90 | The foundation of kick and bass | −3 | −2.4 |
| 90–180 | The kick's body, the bass on small speakers | −8 | −8.2 |
| 180–350 | The body of bass and snare | −12 | −9.8 |
| 350–700 | Chords, the low part of a melody | −15 | −15.1 |
| 700–1400 | Melody, overtones of the bass | −16.5 | −17.9 |
| 1400–2800 | Clarity, attack | −16.5 | −18.5 |
| 2800–5600 | Click, snare | −18.5 | −18.5 |
| 5600–11000 | Hi-hat | −19.5 | −21.6 |
| over 11000 | Air | −27 | −27.9 |

Up to 3 dB away is character. More than that, and in neighbouring bands, is a reason to go back to the mixer.

## Soft analogue warmth {#recipe-warm}

No hurry, a dark top, a wavering background. Tempo 100.

| Stage | Loudness | Peak | Crest factor |
| --- | --- | --- | --- |
| Before the master | −27.3 LUFS | −11.9 dB | 15.0 dB |
| `DRIVE` 20 | −27.1 | −13.2 | 13.5 |
| `GLUE` 50 | −25.8 | −12.6 | 12.8 |
| `EQ` | −25.5 | −11.7 | 13.5 |
| `GAIN` +7 | −18.5 | −5.0 | 13.1 |

Here `GLUE` really works: the mix is open and there is something to hold. The warmth comes from `WARMTH` 70, `VINTAGE` and the dark sounds of bank `W`: above 1.4 kHz this mix is 4–6 dB lower than the club records, and that is intended. For something softer still, try `WARMTH` 90 and `HIGH` 0.

::: example From the loop to the warmth
1. S2 `W MAIORSK`, S3 `W LUHANSKE`, D2 `W YALTA`, D3 `W SPIRNE`. D1: [[ALGORITHM]] one click right, [[PRESET]] to `W LYMAN`, `TONE` 70, `DRIVE` 0. Tempo 100.
2. `VOL` D1, S2 and S3 100, D2 74, D3 84. `SEND` D2 45, D3 20, S3 70, the others 0. D3 `L12`, S3 `WIDTH 50%`. Filter on D1 `HP 22`.
3. Sidechain on S2: D1, 60 %, −36 dB, 5 ms, 160 ms, 3:1.
4. `HALL` 45 / 55 / 35. `TAPE` `VINTAGE`. `ECHO` 35 / `1/8.` / 40.
5. `MASTER`: `DRIVE` 20, `WARMTH` 70, `MIX` 100. `GLUE` 50, `ATTACK` 3.1 ms.
6. `EQ`: `LOW` 0, `MID` +3 at 1.4 kHz, `HIGH` +3.
7. `MASTER`, [[K4]]: `GAIN` +7.
:::

![The mixer of the warm recipe](screen:warm-mixer "row")
![The needle swings around 1–2 dB](screen:warm-glue "row")
![A small DRIVE, a large WARMTH](screen:warm-master "row")

## Angry industrial {#recipe-industrial}

Hard, fast, dirty. Tempo 138. The anger is made on the tracks: `DRIVE` 65 on the bass and 80 on the synth. The master only presses it all together, so the kick still hits through the dirt. `WARMTH` is almost zero on purpose: the darker copy would smooth the sharp edges. The 1/4 triplet in the echo gives a stumbling movement over a straight kick. The hall is short and dark, to keep the noise inside the walls.

| Stage | Loudness | Peak | Crest factor |
| --- | --- | --- | --- |
| Before the master | −25.7 LUFS | −10.5 dB | 15.9 dB |
| `DRIVE` 45 | −24.7 | −13.5 | 12.0 |
| `EQ` | −24.6 | −13.2 | 12.2 |
| `GAIN` +9 | −15.6 | −4.3 | 11.8 |

::: example From the loop to the factory floor
1. S2 `I MAIORSK`, S3 `I LUHANSKE`, D2 `I YALTA`, D3 `I SPIRNE`. D1: [[ALGORITHM]] one click right, [[PRESET]] to `I LYMAN`, `DECAY` 66, `SWEEP` 60, `DRIVE` 0. Tempo 138.
2. S2 and S3, the `CHARACTER` page: `DRIVE` 65 and 80.
3. `VOL` D1 and S2 100, S3 85, D2 65, D3 60. `SEND` S2 20, S3 60, D2 60, D3 20, the others 0. D3 `R10`, S3 `WIDTH 40%`. Filter on S3 `HP 220`, on D1 `HP 22`.
4. Sidechain on S2: D1, 75 %, −36 dB, 1 ms, 90 ms, 4:1.
5. `HALL` 35 / 20 / 40, `QUALITY DIRTY`, `ECHO` 40 / `1/4T` / 55.
6. `MASTER`: `DRIVE` 45, `WARMTH` 10, `MIX` 100. `GLUE OFF`.
7. `EQ`: `LOW` 0, `MID` +2 at 1.2 kHz, `HIGH` 0.
8. `MASTER`, [[K4]]: `GAIN` +9.
:::

![The mixer of the industrial recipe](screen:industrial-mixer "row")
![The miner grits his teeth](screen:industrial-master "row")

## Where the limit is {#clipping}

At the output of the FM-1 there is a soft limiter. Up to −6 dB it is a straight line; above that it bends and never reaches full level, so there is no digital clipping. The bend is still heard as distortion. With the club recipe:

| The [[MASTER]] knob | Loudness at the output | Peak | Crest factor |
| --- | --- | --- | --- |
| Fully right | −10.0 LUFS | −1.2 dB | 8.8 dB |
| Four fifths | −13.6 LUFS | −2.6 dB | 11.4 dB |
| Two thirds | −16.7 LUFS | −4.1 dB | 13.1 dB |
| Half | −21.7 LUFS | −8.5 dB | 13.6 dB |

The output on the case is 6 dB louder than USB, so the limiter speaks up sooner there. With a high `GAIN`, keep the [[MASTER]] knob at four fifths or lower: the hit comes back.

- **The speakers rasp but USB is clean.** Turn down the [[MASTER]] knob. It does not change a recording.
- **USB rasps too.** Lower `GAIN` by 2–3 dB. If that does not cure it, lower the master's `DRIVE`, then the `DRIVE` of the sound itself.
- **Sound from the computer** is added after the limiter, with nothing to hold it. Leave the computer's volume 6 dB of headroom.
- **A file for more mastering.** `GAIN` 0, `EQ` flat, `DRIVE` 0, `GLUE OFF`, and record USB 1–2 with peaks near −8 dB. Take separate tracks from USB 3–10: they go without effects and master.

## Before you finish {#master-check}

Compare with a reference at the same loudness: louder always seems better. Listen quietly: the kick and the main theme should remain. Listen in mono, from one speaker. And press [[SAVE]].
