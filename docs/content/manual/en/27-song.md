# Song mode {#song}

A chain goes round in circles. A song has a beginning, a middle and an end. Song mode is a list of rows, and each row says three things: which pattern, how many times, who keeps quiet. Press [[PLAY]] and the FM-1 plays the whole track by itself, which leaves your hands free for the filter.

![The buttons of the SONG page](panel:song)

## The page {#song-page}

![An empty song: the cursor on END](screen:seq-song-empty)

[[HOME]] to the fourth tab. While there are no rows there is only `END`. The words beside it say what to do: `WHITE KEYS ADD PATTERNS`.

![Four rows, four presses](screen:seq-song-rows)

Press white keys 7, 6, 8, 6 and the song has four rows. As long as the cursor stands on `END`, every key adds a row. [[SELECT]] walks the cursor up.

{{params SONG}}

On the row under the cursor:

- [[K1]] or a white key changes the pattern;
- [[K2]] says how many times to play it, from 1 to 32;
- black keys 1–8 mute tracks **in this row only**: an empty square means silence;
- [[K4]] moves the row up or down;
- [[OCT+]] copies the row below itself, [[OCT-]] removes it.

![The first row without bass, the fourth four times](screen:seq-song-edit)

`AT END` concerns the whole song: `LOOP` goes back to the start, `STOP` stops. For a live set choose `STOP`, or the intro will pop up again after your last chord.

## How it plays {#song-play}

![Row four plays, second time out of four](screen:seq-song-play)

[[PLAY]] on the `SONG` page starts the song from the row under the cursor. From `END` it starts at the beginning. That makes it easy to listen to a change: stand on the row before it and let it run.

While a song plays you see `PLAY SONG`, and a triangle shows the row and the round: `2/4`. On other pages [[PLAY]] plays the pattern, as ever.

A few rules worth knowing beforehand:

- The mixer's mutes and solos are put aside for the length of the song and come back after it. In a song the rows' mutes hold. More mutes by hand work on top of them.
- Two rows in a row with the same pattern play as one long one: the rounds count on, and a step with the condition `1ST` will not sound again.
- A row has no tempo or effect of its own. The pattern brings them if it has [its own](#own-sounds).
- [[HOME]] + a white key in the middle of a song ends it: the pattern you picked comes in and plays on.
- A fill ([[SEL]]) works, but only by hand: a row cannot hold it.

![A song's row and what it brings](diagram:28-song-mode)

## Mutes instead of patterns {#song-mutes}

The most useful thing on this page hides in the black keys. One full pattern and four rows with different mutes already make an intro:

```grid
D1 ........XXXXXXXXXXXXXXXXXXXXXXXX
D3 XXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXX
S2 ................XXXXXXXXXXXXXXXX
S3 ........................XXXXXXXX
# One pattern, four rows of 8 bars. A cell is a bar
```

The first thought is always "I'll copy the pattern and take out the kick". Hold back: correct the bass later and you will have five copies to correct. A mute in a row needs no correcting.

## Recording a song by hand {#song-recording}

![Recording: the first row is in](screen:seq-song-rec)

If thinking in rows bores you, play the arrangement.

::: steps A song from an improvisation
1. On `SONG` clear the old one: hold [[OCT-]] for nearly a second, until you see `SONG CLEARED`.
2. Pick the pattern it should start with, using [[HOME]].
3. [[REC]]: `SONG REC PLAY STARTS`. Then [[PLAY]].
4. White keys pick the next patterns, black keys mute tracks. The queue is the usual one: a pattern plays to its end.
5. [[REC]]: `SONG REC 4 ROWS`. Done, and now you edit the rows as always.
:::

A mute pressed in the first half of a pattern counts for that pattern, in the second half for the next one. So press a little early and do not worry.

![What came out: the repeat folded into X2](screen:seq-song-take)

[[HOME+SEQ]] on this page undoes the last removal, a clearing or a whole take.

## The factory songs {#song-factory}

There are finished songs in the firmware, one for each style of the demos. [[GLO]] to the `DEMOS` tab, [[K2]] picks a song, [[K1]] right loads it: `SONG LOADING`, then `SONG IN: SEE HOME, SONG`. The `SONG` page has to be empty, and a few empty patterns are needed too; `DEMOS` says how many. If something is missing the screen tells you: `SONG NOT EMPTY: CLEAR IT`, or `NEEDS` and a number.

Listen to one once with your eyes: the `SONG` page shows who keeps quiet in each row and when they come in. It is the shortest lesson in arranging that fits in a pocket. In the next chapter we take this work apart.

::: limits Limits
- One song, up to 64 rows.
- One pattern to a row, up to 32 repeats.
- A song points to patterns and does not copy them. Change a pattern and the song changes.
- It is saved by itself when everything stands still, or with [[SAVE]].
:::

{{shortcuts song}}
