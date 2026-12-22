# Character {#character}

The engine and the filter give you a correct sound. These three pages give you a living one: a little dirt, a little bottom, a little inaccuracy. All of them are for synth tracks only.

## DRIVE {#drive}

![DRIVE 35, TUBE: a bass's first stop](screen:character-tube)

Drive squeezes the peaks of the wave, and new harmonics appear. The sound gets denser and closer, and the level stays almost the same, because the knob makes up for it. So turn `DRIVE` boldly: the mix won't jump.

{{params CHARACTER}}

![Four ways to bend a sine](diagram:ch-drive)

| `TYPE` | Character | What for |
| --- | --- | --- |
| `WARM` | Soft, symmetrical | All-round, good on a bass |
| `TUBE` | The same with even harmonics | Basses, leads, electric pianos |
| `TAPE` | Rounds off the top | Pads, digital engines |
| `DIRTY` | Cuts hard | Industrial, acid leads |

The knob is uneven: careful up to 30, serious after 60. Drive comes **before** the filter, so when the sound gets prickly, close `CUTOFF` a little and leave `DRIVE` alone.

::: tip Chords and DRIVE
Each voice is saturated on its own, so a chord of four voices stays clean. `CHORDS` plays the whole chord in one voice, and a quiet growl appears under it. Sometimes that is exactly what you want.
:::

## DRIFT {#drift}

Old synthesizers wandered a little as they warmed up, each voice in its own way. `DRIFT` does the same: it slowly moves pitch, colour and cutoff, separately in every voice. At 100 that is up to six cents of pitch, plus up to three random ones on each note: warm, but in tune.

Use 0 for crisp digital basses and bells, 20–40 for nearly everything else, 70–100 for pads that should age before your eyes.

## SUB {#sub}

One more oscillator, an octave or two below the note.

![Half the knob is a quarter of the loudness](screen:sub-50)

The knob is a square law: 25 is barely there, 50 is easy to hear, 100 is as loud as the note itself. A thin lead is happy with 30, a bass around `C3` with 40–60. If the bass is already playing `C2`, an octave below is 33 Hz: a small speaker won't show it, and it will eat your headroom. Then 20 is enough, or nothing.

`SINE` adds only weight, `SQUARE` can be heard even on a phone.

{{params SUB}}

## UNISON {#unison}

Several voices play one note, slightly out of tune with each other. That is where the thickness of an ensemble comes from.

![Two copies, 8 cents apart](screen:unison-2)

The voices have to be there: first give the track `VOICES` 2 or more ([how to share them](#voices)). When there are too few, the screen says `UNISON 2, VOICES MONO`, and nothing gets thicker. Many factory leads and synths of the `Club`, `Warm` and `Industrial` banks are made with `UNISON` 2, so on one voice they are thinner than they could be.

`DETUNE` is a square law too: 25 is three cents, 50 twelve, 75 twenty-eight. Up to 40 it is thickness, past 70 a choir of drunken trumpets. `SPREAD` moves the copies left and right.

{{params UNISON}}

## WIDTH {#width}

You can make a wide sound from a single voice too. In the mixer, on the `PAN` page, the second knob `WIDTH` adds a copy a few milliseconds late: plus on the left, minus on the right. In mono it vanishes without a trace, so a club mix won't fall apart. Pads like 40–70; leave the bass at `OFF`.

## How hard you play {#velocity}

The FM-1's keys hear how hard you hit them (velocity). Loudness always follows, the filter follows when `VEL` on `FLT MOD` is up, and in `STRING`, `MODAL`, the drums and FM the strike itself changes. `VELOCITY OFF` on [[GLO]] makes all notes equally strong.

## Putting it together {#character-recipes}

| Sound | `DRIVE` | `DRIFT` | `SUB` | `UNISON` | `WIDTH` |
| --- | --- | --- | --- | --- | --- |
| Club bass on `C3` | 35 `TUBE` | 0 | 50 `SINE` | `OFF` | `OFF` |
| Warm pad | 20 `TAPE` | 40 | 0 | `OFF` | 60 |
| Fat lead | 30 `WARM` | 20 | 30 `SQUARE` | 2, `DETUNE` 40 | 30 |
| Industrial | 60 `DIRTY` | 0 | 40 `SQUARE` | `OFF` | `OFF` |
