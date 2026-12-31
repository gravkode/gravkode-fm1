# Steps, notes and chords {#steps}

The Terykons sequencer cuts a bar into sixteen equal steps. A step is either silent or plays something: a hit, a note, a chord. Eight tracks run side by side and start over when they reach their end. That covers a kick on every beat, and it covers a line that comes round once in thirty-two bars.

The FM-1 has sixteen white keys, so steps and keys match one to one: the first white key switches on the first step, the fifth key the fifth. When musicians say "snare on two and four", here that means steps 5 and 13.

![The buttons and knobs that work the steps](panel:sequencer)

## The grid {#steps-grid}

![An empty grid: a row for each track, four steps to a beat](screen:seq-empty)

Press [[SEQ]]. The grid appears and the screen says `STEP ON`. From now on the white keys stop playing notes and switch steps of the picked track. Black keys 1–8 pick the track: [[S1]]–[[S4]], then [[D1]]–[[D4]].

[[SEQ]] has three positions, one after another:

1. **The grid** of all eight tracks. This is where a rhythm gets built.
2. **One track**: for a synth, its notes by pitch, like the paper roll of a player piano; for a drum, all 64 steps at once.
3. **Off.** The screen goes back to where you came from.

From the grid you can walk to any other page, the filter for example. Step mode stays on, and a strip of steps appears at the bottom of the screen. That is how [locks](#locks) are made. One press of [[SEQ]] brings the grid back, [[HOME]] switches step mode off altogether.

## A first beat {#steps-first}

Take an empty pattern: hold [[HOME]] and press white key 7. On a new FM-1 the patterns from seven up are free.

![Four tracks, one bar](screen:seq-first-2)

::: steps A bar of house in twenty presses
1. [[SEQ]]. Black key 5 picks [[D1]], the kick.
2. White 1, 5, 9, 13. A kick on every beat.
3. Black 6 is [[D2]]. White 5 and 13.
4. Black 7 is [[D3]]. White 1, 3, 5, 7, 9, 11, 13: a closed hi-hat in eighths, minus the last one.
5. Black 8 is [[D4]]. White 15: an open hat in place of the last closed one.
6. [[PLAY]].
:::

```grid
D1 X...X...X...X...
D2 ....X.......X...
D3 X.x.X.x.X.x.X...
D4 ..............X.
# A bright step is loud, a paler one is softer
```

Wrong key? Press it again and the step is gone. All of this works on the move: [[PLAY]] does not wait for you to finish, and each new step is heard as soon as its turn comes.

In the grid above the hats on steps 3, 7 and 11 are softer. A key cannot do that. A knob can.

## Inside a step {#steps-inside}

![Step 5 held: three knobs now belong to it](screen:seq-step-held)

Hold the key of a step that is on. While you hold it, the first three knobs are its own:

| Knob | On the screen | What it changes |
| --- | --- | --- |
| [[K1]] | `NOTE` | Pitch, a semitone at a time, or along the [scale](#arp-keys) if one is on. A chord moves as a whole |
| [[K2]] | `VELOCITY` | How hard the note is struck, 1–127 |
| [[K3]] | `DURATION` | Length in steps, 1–64 |

A short press, up to 0.4 s, switches a step on or off. A longer one only shows it and spoils nothing, so you can take your time looking.

For the hats above: hold white 3 and turn [[K2]] left to 60, then the same for 7 and 11. The beats stay loud, the eighths between them step back, and a flat row starts to rock. It is the cheapest way to bring drums to life, and the [chapter on groove](#groove) starts right there.

### Length, ties and rests {#steps-length}

A note sounds for as long as `DURATION` says, and lets go an eighth of a step before the end, so the next one can start clean. A step of length 1 sounds for 87.5 % of a sixteenth.

A long note is the length of one step. Several steps in a row are something else: four steps with the same note mean four attacks. If `DURATION` reaches past the next step on a track with one voice, the new note cuts the old one off.

A note cannot be shorter than a step: there is no separate "gate" setting here. Staccato is a job for the envelope. Open [[ENV]], bring down `DECAY` and `SUSTAIN`, and the note ends by itself however long the step holds it.

On a drum `DURATION` does not make the sound longer, since a hit dies away by its own `DECAY`. It comes into play with [ratchets](#timing-ratchet), where it says how much time the repeats fill.

## A bassline, step by step {#steps-bass}

![The track on its own: six notes](screen:seq-bass)

A new step takes **the last note you played**, and its strength too. That gives you a quick way to write a bass: play the root, lay out the rhythm, then fix a few notes.

::: steps Six notes that hold up a bar
1. Press [[HOME]] to leave the grid. [[SELECT]] to track [[S2]].
2. [[OCT-]] twice. The screen says `OCTAVE -2`.
3. [[PRESET]] right to `C MAIORSK`, a soft bass on the VA VCF engine with a quick attack.
4. Play white key 3. That is a low A, `A1`.
5. [[SEQ]], then white 1, 4, 7, 9, 12, 14. Each step says `A1`.
6. [[SEQ]] once more: the track on its own, notes laid out by pitch.
7. Hold 7: [[K1]] three clicks right (`C2`), [[K3]] one click (`DURATION 2`).
8. Hold 12: [[K1]] two clicks left (`G1`), [[K3]] one click right.
:::

```grid
S2 A1 . . A1 . . C2 - A1 . . G1 - A1 . .
# The number beside a note is its octave, a bar carries the note on
```

The rhythm moves in threes: 1, 4, 7. The kick walks in fours, they meet only on steps 1 and 9, and so the line keeps leaning forward. Two long notes let it catch its breath.

::: tip The bass's level does not live in the steps
If the whole bass is too quiet, turn up `VOL` in the mixer. Save `VELOCITY` for what sets one note apart from another.
:::

## Chords and voices {#steps-chords}

![Voices shared out: S3 has three](screen:seq-voices)

One step remembers up to four notes. To sound together they need voices. There are four voices for all four synths, and a new FM-1 deals them out evenly, one each. A chord of three notes asks for three.

Voices are dealt again in [[GLO]] with [[K1]]: first take one from a track that is silent (`OFF`), then give it to the one that plays chords. If none are free the screen says `NO VOICE FREE` and nothing changes.

Then play the chord on the keys **before** you enter step mode, enter it, and press a step. The screen shows `STEP 1 A3+2`: the lowest note and two more. One key can take such a chord too: `CHORD` on [the `KEYS` page](#arp-keys).

There is another road. The `CHORDS` engine builds a whole chord out of one note and spends one voice. On a new FM-1 it already sits on [[S3]], and its `CHORD` knob picks the kind of chord. For house, dub and anything where the chord follows the bass around, this is the easy way. Keep chords of your own for music where the notes inside change every time.

## Four pages, 64 steps {#steps-pages}

![Hats on 12 steps, everything else on 16](screen:seq-length12)

A track has up to 64 steps and there are sixteen keys, so the steps come in four pages. [[OCT+]] and [[OCT-]] turn them, the screen says `PAGE 2`, and the marks under the grid show where you are.

`LENGTH` says how many steps a track plays before it starts over. There are two ways to set it:

- Hold [[SEQ]] and press a white key. That becomes the last step. On page two, key 4 means step 20.
- Turn [[K3]] on the grid, on `HOME` or on `TEMPO`. Up to 16 it goes a step at a time, then straight to 32 and 64. For 20 or 48 steps use the first way.

Each track has a length **of its own**. Give the hats 12 steps against the kick's 16 and they slip by a beat every bar, coming home after three. This is called polymeter. Nobody listening counts it; they only notice that the loop does not wear thin.

Steps past the end are kept. Make a track shorter, make it longer again, and they are back.

::: example Percussion that varies itself
[[D3]], `LENGTH` 12, steps 1, 4, 6, 9, 11. [[D2]], `LENGTH` 16, steps 5 and 13. For three bars the hat finds a new way around the snare, and on the fourth it all lines up.
:::

## Limits {#steps-limits}

::: limits How many of what
- 8 tracks, up to 64 steps in each, up to 4 notes in a step.
- 4 voices for all synths together. Drums have their own.
- The shortest note is 1 step, the longest 64.
- There is no legato mode: every new step starts an attack. For gliding knobs there is [SLIDE](#locks-slide).
:::

{{shortcuts steps}}
