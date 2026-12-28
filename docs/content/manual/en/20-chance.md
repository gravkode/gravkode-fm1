# Conditions, fills and chance {#chance}

A one-bar pattern tires you in a minute. You could write eight bars that are almost alike. Or you could tell a step **when** to play. One bar begins to live like eight, and you still have only one to edit.

![A step's condition: a count, a chance, a fill](diagram:23-fill-random)

## A condition {#chance-cond}

![Fills on steps 14 and 15](screen:seq-cond-fill)

Hold a step and turn [[ALGORITHM]]. ([[K3]] does the same if you hold [[EDIT]] as well.) In the middle stands `ALWAYS`: the step always plays.

**To the right lies counting:**

| `COND` | The step sounds |
| --- | --- |
| `1:2`, `2:2` | once in two rounds: on the first or on the second |
| `1:3` … `3:3` | once in three |
| `1:4` … `4:4` | once in four |
| `1:8` … `8:8` | once in eight |
| `1ST` | on the very first round only |
| `NOT 1ST` | on all but the first |
| `FILL` | only while you ask for a fill |
| `NOT FILL` | only while you do not |

**To the left lies chance:** `95%`, `90%` and on down to `5%`. The coin is tossed anew each time.

A round here is one pass of the track. A track of 32 steps takes two bars over it, so `4:4` there comes up once in eight.

![A step that plays six times out of ten](screen:seq-chance)

What it is good for:

- **`4:4` on an extra kick** (step 15 or 16): every fourth bar tells you by itself that the phrase is over.
- **`1:2` and `2:2` on two neighbouring bass notes.** The line asks in the first bar and answers in the second, and only one is written.
- **`60%` on a soft hat.** Nobody notices a quiet hit that need not be there, until it goes missing.
- **`1ST` on a cymbal.** It strikes when the pattern comes in and does not nag on the repeats.

::: tip Chance for small things, counting for big ones
A listener forgives a missing hat. The kick on the first beat they are waiting for. Put chance on what is quiet, and tie the events that stand out to a count, so they arrive when they are expected.
:::

## A fill {#chance-fill}

![While SEL is held, the fills sound](screen:seq-fill)

A fill lives in the same pattern and keeps quiet until called. Write a break on steps 14, 15 and 16 and give all three the condition `FILL`. While playing, hold [[SEL]]: the screen says `FILL ON` and the break sounds. Let go and everything is back.

`NOT FILL` completes the pair. Put it on the ordinary hit that the break should replace: while you hold [[SEL]], that hit steps aside.

```grid
D1 X...X...X...X...
D2 ....X.......Xxxx
D3 X.x.X.x.X.x.X.x.
# Steps 14, 15 and 16 on D2 have COND FILL: without SEL you do not hear them
```

A short press of [[SEL]] opens the mixer, so for a fill hold it a little longer than 0.2 s. The page on the screen does not change.

## Rolling the dice {#chance-random}

![The bass after a roll: new notes over old](screen:seq-random)

The `RANDOM` page opens with [[ARP]], third tab. On a drum track [[ARP]] goes straight to it. It takes what the track already has and spoils it a little, to good effect.

{{params RANDOM}}

On a drum the first knob is a different one: `HITS` adds quiet hits on empty steps. The other three work the same.

Notes are taken only from those that already sound, so the harmony stays whole. An empty synth track gets nothing from `RANDOM`: `NO STEPS YET`. Write something first.

![Quiet hits between the main ones](screen:seq-random-hits)

::: steps A second version in ten seconds
1. Pick the bass, open `RANDOM`.
2. [[K1]] to 25 %, [[K2]] to 30 %.
3. Turn [[K4]] a click at a time and listen. Each number is a new version.
4. If you like it, move on: it is already written into the steps. If not, [[HOME+SEQ]] brings the track back as it was before `RANDOM`.
:::

The result lands in ordinary steps, visible on the grid and open to your hands. Once you change the track some other way, the `RANDOM` knobs begin at zero again: what came out is now the starting point.

On hats try `HITS` 30 % and `VELOCITY` 20 %. On a bass keep `VELOCITY` under 40 %, or the quiet notes will leave holes in the low end.

## Euclid: hits spread evenly {#chance-euclid}

![Five hits over eight steps, twice a bar](screen:seq-euclid)

`EUCLID` is the tab after `RANDOM`. There is no chance in it, only arithmetic. You say how many hits and over how many steps, and the page spreads them as evenly as they go. Four over sixteen is a straight kick. Three over eight does not divide, so the gaps come out uneven, and that limp is the tresillo, the rhythm under reggaeton.

{{params EUCLID}}

The ring on the screen is one round: a square for a hit, a dot for an empty step. The round repeats to the end of the track.

| Track | `HITS` | `STEPS` | `ROTATE` | What you get |
| --- | --- | --- | --- | --- |
| Kick | 4 | 16 | 0 | steps 1, 5, 9, 13 |
| Snare | 2 | 16 | 4 | steps 5 and 13 |
| Open hat | 4 | 16 | 2 | off the beat: 3, 7, 11, 15 |
| Closed hat | 5 | 8 | 0 | `X.X.XX.X` twice a bar |
| Bass | 3 | 8 | 0 | `X..X..X.` twice a bar |

On a synth track the notes stay yours: each hit takes the next note the track had, in the same order. An empty track gets the chord you played last. `ACCENT` leaves the first hit of the round as it is and quiets the others, so you hear where the round begins.

![A bass in a new rhythm, three over eight](screen:seq-euclid-bass)

::: example A hat that walks round the kick
Set the hat's `LENGTH` to 12, open `EUCLID`, and `STEPS` is 12 already. `HITS` 5, `ACCENT` 40 %. The hat goes round in three quarters of a bar and meets the kick again once in three bars.
:::

`HITS` 0 brings the track back as it was, and so does [[HOME+SEQ]]. What you hear is ordinary steps: set the rhythm, then move, lock and erase by hand. A step that falls silent loses its locks.
