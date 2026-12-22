# Balance, low end and dynamics {#balance}

A mix inside the FM-1 rests on three decisions: who leads, who lives at the bottom, and how much room is left at the top. Make them before the effects and before the master, because no compressor settles a quarrel between kick and bass better than a fader.

## Where the level lives {#gain-staging}

Loudness builds up in several places, one after another. Overdo it in one and the next cannot put it right.

| Place | What it does to the level | Aim for |
| --- | --- | --- |
| The sound's `LEVEL` (`OUTPUT` page) | The voice's level before the mixer | Leave it as in the preset |
| A synth's `DRIVE` | Thickens the sound, the level hardly moves | As much character as you need |
| The `DRIVE` of a `KICK` | Louder at the same peak | 25–60 |
| `VOL` on the mixer | Only down from 100 | `KICK` 65–80, `SYN KICK` 100 |
| `DRIVE` on the `MASTER` page | Smooths the peaks, the level is evened out | 15–30 |
| `GLUE` | Squeezes, and makes up the level itself | Needle at 1–2 dB |
| `EQ` | Corrects the tone | Up to ±3 dB |
| `GAIN` on the `MASTER` page | The one place where level is raised on purpose | Last, +6 to +10 dB |
| The [[MASTER]] knob | How loud the headphones and speakers are | A soft limiter comes after it |

A synth at its default level peaks at −23 to −16 dB, a `KICK` at about −10. Hence the main rule: **turn down what sticks out instead of turning the rest up**. The loudness of it all comes from `GAIN`.

## A balance in six steps {#balance-steps}

![Every fader at 100](screen:mix-loud "row")
![After the balance](screen:mix-balance "row")

::: steps From the kick to the air
1. All `VOL` at 100, effects off, `PAN` in the centre. Turn the kick down until its column stands slightly over the middle: in the loop that is D1 80.
2. Add the bass and settle it against the kick until the two are music already.
3. The snare is quieter than it seems in solo: D2 70.
4. Lower the pad or chord until it is quieter than the bass: S3 85.
5. Bring in the hi-hat last, D3 90, and move it to `L15`. Give the pad `WIDTH` 60 %.
6. Turn everything down with the [[MASTER]] knob, almost to a whisper. What vanishes first is too quiet; what sticks out is too loud.
:::

| The loop at USB 1–2 | Loudness | Peak | Crest factor |
| --- | --- | --- | --- |
| Every `VOL` at 100 | −23.2 LUFS | −8.1 dB | 15.8 dB |
| After the balance | −25.3 LUFS | −11.6 dB | 14.4 dB |
| And the bass ducks under the kick | −27.3 LUFS | −12.2 dB | 16.0 dB |

The mix got 4 dB quieter, and that is good news: the peaks are lower too, and the mix is cleaner. The loudness comes back at the end, with [`GAIN`](#gain).

## Which kick: KICK or SYN KICK {#kick-body}

![SYN KICK: SWEEP 48, DRIVE 0](screen:synkick-shape)

`KICK` is nearly a bare sine at its own note: deep, round, at its best on a subwoofer. Between 90 and 180 Hz, where small speakers play, there is almost nothing in it, and no knob changes that. `SYN KICK` has a body there.

| Share of the kick's own energy | 45–90 Hz | 90–180 Hz |
| --- | --- | --- |
| `KICK`, preset `C HIRNYK` | −0.5 dB | −14.2 dB |
| `SYN KICK`, `C LYMAN`, set up | −1.6 dB | −6.4 dB |

On D1 turn [[ALGORITHM]] one click right of `KICK`, [[PRESET]] to `C LYMAN`, `TONE` 80, `SWEEP` 48, `DRIVE` 0 (it adds no body here). Leave its `VOL` at 100 and settle everything else around it. This model leaves a constant offset in the signal, which eats headroom: take it out with the mixer's filter, D1 one click right, `HP 22`.

## Kick and bass {#kick-and-bass}

Both live between 40 and 120 Hz. Together their waves add up, the peaks grow and the clarity goes. There are two remedies, and they mix well.

| Remedy | What was done in the loop | Peak of everything below 150 Hz |
| --- | --- | --- |
| None | Bass on all 16 steps | −15.2 dB |
| Take out notes | S2 without steps 1, 5, 9, 13 | −17.6 dB |
| Sidechain | S2 from D1, 100 %, −36 dB, 1 ms, 120 ms | −18.8 dB |

Taking out notes costs nothing, and the groove is often better for it. The sidechain gives more room and leaves the line whole.

- **Pitch.** Tune the kick to the bass: on the `DRUM` page `TUNE` moves by half a semitone. One shared note at the bottom is far tighter than two neighbours.
- **Length.** A long, driven kick holds the bass down for most of the beat. Shorten its `DECAY` and the bass gets to have its say.
- **Harmonics.** Small speakers do not play 50 Hz; there the bass lives between 90 and 250. `DRIVE` 50–70 of the `TUBE` type on the `CHARACTER` page and a slightly higher `CUTOFF` add overtones, and the ear fills in the bottom from them. Weight comes from `SUB` at `OCTAVE -1`, an octave below the note.
- **The middle.** Bass and kick in the centre, `WIDTH OFF`, `SPREAD` 0. A stereo low end falls apart in mono and gives nothing in return.
- **Neighbours.** The mixer filter at `HP 120` on the pad does not change the loudness of the mix (0.1 dB in the loop), but it clears the hum that gets in the bass's way.

## Dynamics {#dynamics}

Dynamics are the difference between quiet and loud. They make the groove, and they eat loudness. On the FM-1 four things govern them.

- **The strength of a step.** `VEL` locks make the accents, and `VELOCITY` on [[GLO]] says how much they weigh. With `VELOCITY OFF` every step is the same.
- **The envelope.** A shorter `DECAY` on the drums frees the space between hits better than any compressor.
- **Compressing one track.** A sidechain from the track itself: [examples](#self-sidechain).
- **Compressing the mix.** The master's `DRIVE` rounds off peaks within a fraction of a millisecond, `GLUE` holds the whole mix more slowly. See the chapter on the [master](#master).

Keep an eye on the crest factor. The raw loop gives 14–16 dB, lively but quiet. A club mix after the master stands at 10–13. Under 8 there is nothing left to breathe with.

## When something is wrong {#mix-trouble}

| You hear | Try first |
| --- | --- |
| The kick is lost in the mix | Bass under the sidechain, pad at `HP 120` |
| No kick on small speakers | [`SYN KICK`](#kick-body) instead of `KICK` |
| The mix is muddy | `SEND` 0 on kick and bass, a shorter hall `TIME` |
| Everything is narrow | `WIDTH` on the pad, `PAN` on the hi-hat, never on the lows |
| The hi-hat hurts | `LP` 9.6K on the mixer's filter rather than `VOL` |
| Loud but flat | Less master `DRIVE`, more difference between the `VOL`s |
| Something pumps that should not | Look at the pistons: who is listening to D1 |
| The pad disappears in mono | Not `WIDTH`, it cancels cleanly: look at the sound's `SPREAD` |
