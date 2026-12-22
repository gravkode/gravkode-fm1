# Sidechain {#sidechain}

A sidechain is a compressor steered by another track. The kick hits, the bass ducks; the kick is gone, the bass stands up again. They share the low end by taking turns instead of pushing each other about in it. When the duck is deep and slow you hear it as a rhythm of its own: the pump that half of house and techno stands on.

On the FM-1 every track has a sidechain, and each one chooses whom to listen to. The settings live in the pattern. There are two pages: `SIDECHAIN` (the fourth press of [[SEL]]) and `SC TIME` (the fifth).

{{params SIDECHAIN}}

{{params SC TIME}}

`RELEASE` and `DEPTH` are on both pages, so that you can turn them next to the attack.

![60 ms after the kick](screen:sc-hit "row")
![190 ms](screen:sc-half "row")
![350 ms, the bass almost free](screen:sc-open "row")

The screen shows it with pistons: the track is pressed down, the piston is at the bottom. Under it `SIDECHAIN` shows the source, and `SC TIME` how many decibels are being taken off right now. The level on the `MIXER` page does not show the sidechain, because it is measured earlier.

::: limits What the sidechain does not do
It cannot be locked on a step, it is not among the targets of `LIVE`, and it has no filter of its own at the input. Two tracks may pump each other: there is no feedback, because each compressor listens to the signal before any squeezing.
:::

## How it counts {#sidechain-math}

![The level the compressor answers to, and the shape of the duck](diagram:13-sidechain)

The compressor watches the source's peaks. Whatever is over `THRESH` is multiplied by the share `RATIO` gives, and then by `DEPTH`. An example: the kick hits at −16 dB and `THRESH` is −36, so it is 20 dB over. `RATIO` 4:1 takes three quarters of that, which is 15 dB. `DEPTH` 100 % keeps all 15, `DEPTH` 60 % keeps 9.

- **`THRESH`** depends on the source's level. If you turn the kick down on the mixer, lower the threshold too, or the pump will vanish.
- **`RATIO`** over 6:1 adds little: 4:1 is already 75 % of all there is, 6:1 is 83 %, 20:1 is 95 %.
- **`ATTACK`** says how fast the level drops. 1–3 ms clears the way for the hit itself, 10–20 ms leaves the bass its click at the start.
- **`RELEASE`** says how long it takes to come back. The compressor waits 10 ms before that, and this does not change.
- **`DEPTH`** is the knob for the ear. Set up the rest at 100 %, then back off.

## Kick against bass {#kick-bass-sidechain}

Take the [training loop](#training-loop) with a balance: `VOL` D1 80, D2 70, D3 90, S3 85.

::: example A bass that makes room
1. Pick S2 and press [[SEL]] until you reach `SIDECHAIN`.
2. [[K1]] `SOURCE D1`, [[K2]] `DEPTH 100%`, [[K3]] `THRESH -36 DB`.
3. [[SEL]]: `ATTACK 1 MS`, `RELEASE 120 MS`, `RATIO 4:1`.
4. [[PLAY]]. The piston of S2 drops by 16 dB with every kick.
:::

![Time and ratio for the bass](screen:sc-time)

The bass gives up 16 dB in a few milliseconds. After 80 ms 12 of them are left, after 200 ms 7, and before the next kick a single decibel. The peak of everything below 150 Hz falls by 3.6 dB: that is how much room their collision was eating. The average loudness of the mix slips too, by 2 dB, and that is fine. Now there is somewhere to raise it.

| Character | `DEPTH` | `THRESH` | `ATTACK` | `RELEASE` | `RATIO` | The bass ducks by |
| --- | --- | --- | --- | --- | --- | --- |
| Not noticed | 60 % | −36 | 5 | 120 | 4:1 | 9 dB |
| Tight and fast | 100 % | −36 | 1 | 120 | 4:1 | 16 dB |
| Heard as a pump | 90 % | −36 | 3 | 160 | 6:1 | 16 dB, slower to return |

Count `RELEASE` from the tempo. At 124 BPM there are 484 ms between kicks. With `RELEASE` 120 there are 5 dB of ducking left on the third sixteenth after the kick and 2 on the fourth. With 160 it is 6 and 3. If the bass never gets up, go shorter.

## Kick against pad {#kick-pad-sidechain}

A pad needs something else: breath more than room. Here `RELEASE` is long, so that the level floats between the kicks.

S3: `SOURCE D1`, `DEPTH 70%`, `THRESH -36 DB`, `ATTACK 5 MS`, `RELEASE 260 MS`, `RATIO 4:1`. The pad drops by 11 dB, halfway to the next kick it is 6 dB under its level, and just before the kick it is still 3 dB short. It never reaches full level, so the movement never stops.

Its send to the reverb pumps too, together with the dry sound. The tail already ringing in the hall stays even, because the effect comes after.

## A noise that breathes {#pumping-noise}

A bed of noise under a loop gives it air, and with a sidechain it also works as a second hi-hat.

::: example Pumping noise
1. Pick S4. [[ALGORITHM]] two clicks left: `ALGO NOISE`. [[PRESET]] one click right.
2. [[SEQ]], white 1, then hold it and turn [[K3]] to `DURATION 16`. [[HOME]].
3. [[SEL]] to `SIDECHAIN`: `SOURCE D1`, `DEPTH 100%`, `THRESH -40 DB`.
4. [[SEL]]: `ATTACK 1 MS`, `RELEASE 300 MS`, `RATIO 10:1`.
5. On `MIXER` set the `VOL` of S4 to 70.
:::

On the kick the noise all but disappears (minus 24 dB). A quarter of a second later it is 13 dB down, and before the next kick 8. The result is an even rise into every beat. For a steeper rise lengthen `RELEASE`; to let the noise open fully, shorten it.

## The ghost trigger {#ghost}

![D4 is barely heard, D1 is off, and the pad still pumps](screen:sc-ghost-mixer)

The sidechain has no separate key input: it listens to one of the eight tracks. When you want the pump without the kick, in a break for instance, make the source almost silent and put the threshold at the very bottom.

::: example A ghost on D4
1. Pick D4. [[ALGORITHM]] two clicks right: `ALGO KICK`.
2. [[SEQ]], steps 1, 5, 9, 13. [[HOME]].
3. [[SEL]]: D4 `VOL` 12. That is −37 dB, and its peak in the mix is under −50 dB.
4. Pick S3, [[SEL]] to `SIDECHAIN`: `SOURCE D4`, `DEPTH 100%`, `THRESH -60 DB`. `SC TIME`: 5 ms, 260 ms, 4:1.
5. On `MIXER` mute D1 with white 5. The pad goes on ducking by 6–8 dB.
:::

Watch two things. At `VOL` 0 the ghost is gone altogether, because the sidechain hears what comes after the fader. And a `RATIO` over 4:1 is useful here, since little is left over the threshold: at 20:1 the duck gets deeper. The ghost needs no [SEND](#send) and no place in the hall, so set it to 0.

## A track against itself {#self-sidechain}

`SOURCE` may point to the same track. Then this is an ordinary compressor: the loud gets quieter, the quiet stays.

- **A drier kick.** D1: `SOURCE D1`, `DEPTH 100%`, `THRESH -30`, `ATTACK 20 MS`, `RELEASE 100 MS`, `RATIO 4:1`. The first 20 ms get through and the body is pressed down. The peak fell by 0.7 dB and the crest factor rose from 14.6 to 20: the same hit, less tail.
- **A snap out of the snare.** D2: `THRESH -40`, `ATTACK 20 MS`, `RELEASE 60 MS`. A crest factor of 23.8 becomes 29.3.
- **A more even track.** `ATTACK` 1–3 ms presses the hit down as well. Then add level with the fader, if there is any left.
