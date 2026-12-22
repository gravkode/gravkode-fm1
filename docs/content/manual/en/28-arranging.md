# Arranging {#arranging}

Everybody has a groove that holds up for eight bars. A track begins where something disappears and comes back. In this chapter we build a whole song, 3 minutes 6 seconds long, from empty patterns, and make each part with exact presses. All of it was entered just as written here, and played from beginning to end.

![An example of form: who plays and when](diagram:29-composition)

## Form {#arranging-form}

Dance music thinks in phrases of eight bars. A change at the start of a phrase feels natural; in the middle it is taken for a mistake. At 124 BPM a bar lasts 1.94 s, eight bars 15.5 s, and three minutes are about 96 bars, twelve phrases.

| Part | What it is for | Bars |
| --- | --- | --- |
| Intro | room for the DJ, a rhythm for the listener | 16 |
| Groove | show what the track is about | 8 |
| Theme | add what they will remember | 16 |
| Breakdown | take away the low end so it is missed | 12 |
| Build-up | promise that it returns | 4 |
| Drop | bring it back, with slightly more than before | 28 |
| Outro | take it apart piece by piece | 12 |

Each part differs from the last in one or two things. When everything changes, the listener hears another track. When nothing does, they stop listening.

::: tip Five patterns instead of ten
The song below fits in five patterns; its intro and outro are made with mutes. Whatever a mute can say, do not copy.
:::

## Sounds, tempo, mix {#arranging-sounds}

::: steps Laying the ground
1. [[HOME]] + white key 7. Patterns 7–11 should be empty, and so should the song.
2. [[K1]]: `TEMPO` 124. [[SEQ]] + [[K2]]: `SWING ALL 56%`.
3. [[S1]]: [[ALGORITHM]] right to `NOISE`, then [[PRESET]] to `SNIZHNE`. This is noise for splashes and the riser.
4. [[S2]] `C MAIORSK`, [[S3]] `C LUHANSKE`, [[S4]] `C TORSKE`.
5. [[D1]] `C HIRNYK`, [[D2]] `C YALTA`, [[D3]] `C SPIRNE`, [[D4]] `C SIVERSK`.
:::

The mixer is best set now, while things are simple. Kick and bass dry, chords and tune in a space:

| | [[S1]] | [[S2]] | [[S3]] | [[S4]] | [[D1]] | [[D2]] | [[D3]] | [[D4]] |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| `VOL` | 70 | 100 | 100 | 50 | 90 | 75 | 90 | 75 |
| `SEND` | 60 | 0 | 60 | 60 | 0 | 25 | 10 | 15 |
| `PAN` | C | C | C | C | C | C | L12 | R12 |

![The mix it all starts from](screen:arr-mix)

- On the `PAN` page give [[S3]] a `WIDTH` of 60 %.
- On `SIDECHAIN` pick [[S2]], `SOURCE` `D1`, `DEPTH` 50 %. The bass makes way for the kick.
- [[FX]]: `HALL` `AMOUNT` 30, `ECHO` `AMOUNT` 40.
- `MASTER` `DRIVE` 35, `GLUE` 50. On `EQ`: `LOW` +3, `MID` +5, `HIGH` +6 dB.

## The groove: pattern 7 {#arranging-groove}

A groove has to stand up without a tune. If it is dull now, a tune will only hide that.

![The drums: on step 16 of D2 a roll once in four bars](screen:arr-drums)

```grid
D1 X...X...X...X...
D2 ....X.......X..o
D3 xo.xxo.xxo.xxo.x
D4 ..X...X...X...X.
```

On [[D2]] step 16 gets `COND` `4:4` and `RATCHET` `X2`. Once in four bars the snare stumbles at the edge of the phrase.

The bass: octave −2, the first bar, then [[SEQ]] + [[K3]] twice to the right (`DOUBLE 64`). In the third bar bring everything but the last note down four semitones, in the fourth down five.

```grid
S2 A1 - . A1 . . A1 . . . A2 . . G1 . .
S2 A1 - . A1 . . A1 . . . A2 . . G1 . .
S2 F1 - . F1 . . F1 . . . F2 . . G1 . .
S2 E1 - . E1 . . E1 . . . E2 . . G1 . .
# A row for each bar
```

![Bars three and four have a chord type of their own](screen:arr-chords)

The chords: [[S3]], octave −1, doubled to 64 the same way. The `CHORDS` engine builds them out of one note, so one voice is enough.

```grid
S3 . . A3 - . . . . . A3 - . . . . .
S3 . . A3 - . . . . . A3 - . . . . .
S3 . . F3 - . . . . . F3 - . . . . .
S3 . . E3 - . . . . . E3 - . . . . .
```

The preset stands on a minor ninth, `CHORD` 50. The F needs a major one: on page three hold steps 3 and 10 and turn [[K3]] on `OSC` to 76. On page four the same to 40, a minor seventh. That makes A minor, A minor, F major, E minor. [[SAVE]].

## The theme: pattern 8 {#arranging-theme}

![A four-bar tune, its first page](screen:arr-hook)

Copy pattern 7 into 8. The tune lives on [[S4]], octave 0, `LENGTH` 64. It has few notes, and each phrase ends in a rest where the echo gets to speak.

```grid
S4 . . E4 . . G4 . . A4 - . . G4 . . .
S4 . . E4 . . D4 . . C4 - . . . . . .
S4 . . E4 . . G4 . . A4 - . . C5 . . .
S4 . . B4 . . G4 . . E4 - - - . . . .
```

The first two bars ask, the other two answer: the same beginning, a higher end. It is the oldest trick there is, and it still works.

Add a splash: [[S1]], play `C4`, step 1, condition `1ST`. It sounds only when the pattern comes in. [[SAVE]].

## The breakdown: pattern 9 {#arranging-breakdown}

A breakdown takes away what the feet stood on. The kick first, then the low end of the bass. Leave one thing they know, here the tune and the hat, or the thread will snap.

![This pattern's sound, mixer and effect are its own](screen:arr-own)

::: steps The same thing in fog
1. Copy pattern 8 into 9. [[SEQ+REC]] on [[D1]], [[D2]], [[D4]], [[S1]], [[S2]] and [[S3]].
2. The `PATTERN` page: `SOUND`, `MIXER` and `EFFECT` to `OWN`. From here on nothing touches the groove.
3. Mixer: [[S2]] `VOL` 65, [[S3]] `VOL` 80.
4. [[S3]]: [[PRESET]] left to `OLEKSANDRIVKA`. The same engine, but the chord swells in. On `OSC` turn `CHORD` to 50.
5. [[S2]] in octave −1 and [[S3]]: one note to a bar, `DURATION` 16.
6. [[S3]], `FILTER`: on the four notes lock `CUTOFF` at 311, 880, 2.5K and 7.0K. Each chord is brighter than the last.
7. [[FX]]: `HALL` `AMOUNT` 55, `TIME` 75.
:::

```grid
S2 A2 - - - - - - - - - - - - - - -
S2 A2 - - - - - - - - - - - - - - -
S2 F2 - - - - - - - - - - - - - - -
S2 E2 - - - - - - - - - - - - - - -
# S3 does the same an octave higher: A3, A3, F3, E3. The CHORD locks are the same: 76 on page three, 40 on four
```

![The breakdown on the grid: two long notes, a tune, a hat](screen:arr-brk1)

By measurement this breakdown is 3 dB quieter than the drop and has about 10 dB less low end. The force of the return lies in that difference.

## The build-up: pattern 10 {#arranging-buildup}

A build-up makes a promise. It works when one thing gets faster, another gets brighter, and at the very end everything stops for a moment.

![Quarters, eighths, sixteenths, a roll, silence](screen:arr-roll)

Copy pattern 9 into 10. Give the kick ([[D1]], `LENGTH` 64) quarters for the first three bars. Give the snare, `LENGTH` 64 too, a roll that thickens:

| Page | Steps on [[D2]] | `VELOCITY` |
| --- | --- | --- |
| 1 | 1, 5, 9, 13 | 45 |
| 2 | 1, 5, 9, 13 | 60 |
| 3 | all odd ones | 75 |
| 4 | 1–8 | 90 |
| 4 | 9–12, `RATCHET` `X2` | 100 |
| 4 | 13–16 | empty |

Do not enter every hit by itself. Make the first step of a page, set its strength, copy it ([[OCT-]]) and paste it on all the others, held down together ([[OCT+]]).

![The noise opens over 58 steps](screen:arr-slide)

Now the noise. [[S1]], `LENGTH` 64, `C4` on step 1, `DURATION` 60. On `FILTER` hold step 1 and lock `CUTOFF` at 440. Hold the empty step 2, lock 15.1K, then with [[EDIT]] turn [[K4]]: `SLIDE 58`. In the mixer set [[S1]] `VOL` to 55, so the noise lifts and does not smother.

The last beat stays nearly empty: no kick, no roll, no noise. One beat of silence before the blow weighs more than any effect.

## The drop and a variation: patterns 8 and 11 {#arranging-drop}

The drop adds nothing here: it is pattern 8. Kick and bass are back, the reverb is small again, the chords are short, and the `1ST` splash marks the moment. After the breakdown the same groove sounds twice its size.

![RANDOM shuffles the tune](screen:arr-rnd)

Go round and round without a change and it will sag within sixteen bars. Make a variation for the second half: copy 8 into 11, open `RANDOM` on [[S4]], `NOTES` 40 %, `VELOCITY` 30 %. If you do not like the first throw, turn [[K4]]. The notes are the same, the order is new. On [[D4]] step 15 gets `RATCHET` `X2`. [[SAVE]].

## Intro and outro with mutes {#arranging-intro}

An intro adds one thing at a time, an outro takes one away. Both are made of pattern 7.

- **The first eight bars:** kick and closed hat. No tune, no promises, the DJ is matching tempos.
- **The second eight:** chords and open hat. The harmony is here already, with nothing under it.
- **After that:** bass and snare. The groove is complete, though you wrote nothing new.
- **The outro:** bass and chords keep quiet, the drums stay. An ending that mixes easily into the next track.

## Putting the song together {#arranging-rows}

[[HOME]] to the `SONG` page. Press white keys 7, 7, 7, 8, 9, 10, 8, 11, 7, 7. The rows are there. Now walk through them with [[SELECT]]: [[K2]] sets repeats, black keys mute.

![The first seven rows of ten](screen:arr-rows2)

| Row | Pattern | `REPEAT` | Silent | Part | Starts at |
| --- | --- | --- | --- | --- | --- |
| 1 | 7 | `X2` | [[S2]] [[S3]] [[D2]] [[D4]] | intro | 0:00 |
| 2 | 7 | `X2` | [[S2]] [[D2]] | intro | 0:15 |
| 3 | 7 | `X2` | | groove | 0:31 |
| 4 | 8 | `X4` | | theme | 0:46 |
| 5 | 9 | `X3` | | breakdown | 1:17 |
| 6 | 10 | `X1` | | build-up | 1:41 |
| 7 | 8 | `X4` | | drop | 1:48 |
| 8 | 11 | `X3` | | variation | 2:19 |
| 9 | 7 | `X1` | | groove | 2:43 |
| 10 | 7 | `X2` | [[S2]] [[S3]] | outro | 2:50 |

[[K3]] right: `AT END STOP`. Cursor to the first row, [[SAVE]], [[PLAY]]. 96 bars, 3 minutes 6 seconds.

Listen and catch the places where your hand reaches out to do something: a change is wanted there.

## Transitions {#arranging-transitions}

The seam between two parts is easier to hear than the parts. Some ways to cover it, cheapest first:

- **Take out the last kick** of the bar before the change. Step 13, condition `NOT FILL`, and while playing [[SEL]] does it.
- **Throw the snare into the hall**: [a lock on `SEND`](#locks-throw) on the last hit, with the condition `4:4`.
- **A splash at the start**: step 1, `1ST`, noise or a cymbal.
- **A roll in the last beat**: `DURATION` 4, `RATCHET` `X6`, `VELOCITY` 80.
- **A filter curve**: a lock without a note and a [slide](#locks-slide) in the last bar.

One to a seam is enough. The same trick twice running becomes a habit, and the listener sees it coming.

## Take someone else's apart {#arranging-factory}

[[GLO]] to `DEMOS`, [[K2]] picks, [[K1]] loads: [a factory song](#song-factory) goes into the free patterns. Do it before you write your own, or when yours is already [backed up on a computer](#data-backup): there is one song in memory.

Start it and watch the rows. At each one ask yourself: what has just appeared? What has gone? How many bars to the next change? Then mute one track in the mixer and hear what the part was resting on. After two passes like that your own rows get written twice as fast.

## Saving and bringing back {#arranging-save}

Memory holds one song with its patterns: 16 patterns and 64 rows. [[SAVE]] writes it all. To start the next, save this one to a computer: the Companion page on the site takes patterns, song, sounds and settings in one archive and puts them back. First the archive, then the clean sheet: undo remembers only one step. More in the chapter [on data](#data-backup).
