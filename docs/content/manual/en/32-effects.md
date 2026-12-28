# Effects: HALL, TAPE, ECHO {#effects}

The FM-1 has one effect for all eight tracks: an echo, and a reverb after it. Drums and synths end up in the same space, and that holds a mix together. How much each track gives to that space is decided by its [`SEND`](#send) on the mixer.

Press [[FX]]. The page you were on last time opens: `HALL`, `TAPE`, `ECHO`, `MASTER`, `GLUE` or `EQ`. Every further press goes to the next one. The first three are this chapter, the other three are the [master](#master).

![From the send to the master: first the echo, then the hall](diagram:14-hall-echo)

The echo is mono and sits in the centre. Its repeats then go into the hall along with the direct signal, so every repeat has a tail of its own. The hall is stereo, and it is what makes the space wide. The lake on the screen shows this quite literally: the repeats fall as drops and spread in rings, the tail shivers in small ripples.

## HALL: the space {#hall}

{{params HALL}}

![The lake while it plays](screen:mix-fx-hall)

`AMOUNT` grows fast at the start. At 20 you can already hear the tail under a solo, at 40 it is 6 dB under the full one, and above 60 almost nothing is added. All the work is done between 15 and 50.

| `AMOUNT` | 10 | 20 | 30 | 40 | 60 | 100 |
| --- | --- | --- | --- | --- | --- | --- |
| The tail against the full one | −31 dB | −19 dB | −12 dB | −6 dB | −2.5 dB | 0 |

`TIME` is the length. We measured how long a snare's tail takes to fall by 60 dB with `QUALITY DIGITAL`:

| `TIME` | 0 | 20 | 40 | 60 | 80 | 100 |
| --- | --- | --- | --- | --- | --- | --- |
| Tail | 1.5 s | 2.0 s | 2.7 s | 3.9 s | 7.3 s | 28 s |

The shortest hall is still a second and a half long, so do not look for a room full of blankets here. A drier sound comes from `SEND` and `AMOUNT`, not from `TIME`. At 100 the tail hardly dies: throw a chord in, take the notes away and play over it.

`TONE` is the brightness. At 0 all that is left of the tail is a hum centred near 400 Hz, at 55 it sits near 2 kHz, at 100 near 3.6 kHz. A dark hall hides behind the mix. A bright one makes it shine and takes the hi-hat's place.

::: tip Time from the tempo
The tail should be over before you need the space again. At 124 BPM a bar lasts 1.9 s. With `TIME` 20 the tail is nearly gone within a bar, with 60 it covers two.
:::

## TAPE: the character {#tape}

{{params TAPE}}

![The quality of the effect and the movement of the tail](screen:mix-fx-tape)

`QUALITY` changes everything that comes back from the effect. The dry sound of the tracks is not touched.

| `QUALITY` | What it does | Where |
| --- | --- | --- |
| `DIGITAL` | The brightest repeats, the pitch stands still | A clean modern mix |
| `VINTAGE` | Darker repeats, as in old digital reverbs | Warmth without wobble |
| `CLEAN` | Tape: the pitch drifts a little, the tail is longer (3.2 s against 2.7 at `TIME` 40) | Pads, dub |
| `DIRTY` | Worn tape: the pitch drifts more, the repeats are darkest and saturated | Dub, industrial |

`DIFFUSE` decides what the tail is made of. With little of it you hear separate reflections, a rattle on drums. With a lot it is an even cloud. `MOD` moves the tail slowly so that it does not ring on one note; it leaves the echo alone.

## ECHO: repeats in tempo {#echo}

{{params ECHO}}

![One ring on the water, one repeat](screen:mix-fx-echo)

The echo's time is always a fraction of the tempo. Under the picture it is written both as a note and in milliseconds.

| `TIME` | 1/16 | 1/8T | 1/16. | 1/8 | 1/4T | 1/8. | 1/4 | 1/4. | 1/2 |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| 120 BPM, ms | 125 | 167 | 188 | 250 | 333 | 375 | 500 | 750 | 1000 |

A dot makes it half as long again, `T` is a triplet. `1/8.` is the default for a good reason: the repeat falls between the eighths, and a straight line starts to syncopate.

The tape holds 1.1 s. At a slow tempo the long times do not fit, and then the FM-1 takes exactly half: `1/2` under 108 BPM sounds as `1/4`, and `1/4.` is halved under 81 BPM. The rhythm stays right. Turn `TIME` while it plays and the repeats slide to the new time with a bend in pitch, as tape does.

While [BT AUDIO](#bt-audio) sends the sound to headphones, the tape holds 0.8 s, and `1/2` is halved under 146 BPM.

`AMOUNT` follows a square, like a fader: 35 is −18 dB, 50 is −12, 70 is −6. `FEEDBACK` says how much each repeat leaves for the next.

| `FEEDBACK` | 35 | 50 | 70 | 90 | 100 |
| --- | --- | --- | --- | --- | --- |
| Each repeat is quieter by | 10 dB | 6.6 dB | 3.7 dB | 1.4 dB | 0.7 dB |
| Repeats you hear | 3–4 | 5–6 | about 10 | over 20 | a long time |

::: warning FEEDBACK 100 does not die on tape
With `CLEAN` and `DIRTY` the repeats at 100 go on for as long as you like: the saturation of the tape lets them neither fade nor blow up. That is a drone, ready to use. To silence it, turn `FEEDBACK` below 90.
:::

## Four spaces {#spaces}

Each was tried on a snare with `SEND` 100, starting from a new FM-1. The numbers are a place to begin.

| | `HALL` `AMOUNT` / `TIME` / `TONE` | `QUALITY`, `DIFFUSE` | `ECHO` `AMOUNT` / `TIME` / `FEEDBACK` | Tail |
| --- | --- | --- | --- | --- |
| **Room** | 30 / 0 / 45 | `DIGITAL`, 85 | 0 | 1.4 s |
| **Hall for a loop** | 40 / 45 / 50 | `DIGITAL`, 70 | 0 | 2.7 s |
| **Dub** | 25 / 40 / 45 | `DIRTY`, 70 | 55 / 1/8. / 65 | 11 s with the repeats |
| **Cathedral** | 50 / 80 / 35 | `VINTAGE`, 80 | 0 | 7.9 s |

## Keeping the space in hand {#space-control}

- **A dry low end.** `SEND` 0 on kick and bass. The hall cuts everything under 78 Hz by itself and the echo under 60, and long lows still make mud. `KICK` or [`SYN KICK`](#kick-body) makes no difference: both leave the same tail.
- **The snare in the hall, the hi-hat hardly.** `SEND` 30–50 and 10–20.
- **An echo on one step.** Set the track's `SEND` to 0 and lock 100 on the last hit of the phrase: hold the step, press [[SEL]], turn [[K2]]. The repeats start from that hit and the rest stays dry.
- **A space that breathes.** A track under a sidechain sends an already ducked signal to the effect, while the tail holds steady.
- **An effect of the pattern's own.** On the `PATTERN` page turn [[K3]] to `OWN`: the chorus in a hall, the verse dry.

::: limits Good to know
There is one effect, so there are no two different halls at once. The knobs of `HALL`, `TAPE` and `ECHO` cannot be locked; each track's `SEND` can. On USB 3–10 the tracks go without the effect. You find it in the mix on USB 1–2 and at the output.
:::
