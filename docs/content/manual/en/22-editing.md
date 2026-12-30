# Copy, double, undo {#editing}

Being fast on a sequencer mostly means not writing the same thing twice. This is a short chapter about the eraser, the carbon paper and the way back, which you should use without shame.

## One step {#editing-step}

![Step 5 copied](screen:seq-copy)

In step mode hold a step and press [[OCT-]]: `COPY STEP 5`. Everything is copied: notes, strength, length, locks, condition, slide, shift, ratchet and its own sound.

Then hold one or more steps and press [[OCT+]]: `PASTE 2 STEPS`. Empty steps will do as well. A synth step goes to synth tracks, a drum step to drums.

![The same step pasted on 8 and 14](screen:seq-paste)

The best use of this: polish **one** step, a soft hit with a lock and some `MICRO`, say, and then scatter it over the bar.

## Doubling a track {#editing-double}

![It was 16 steps, now it is 32](screen:seq-double)

You have a good bar and want two that are nearly the same? [[SEQ]] + [[K3]] right: `DOUBLE 32`. The track becomes twice as long and its first half repeats in the second, locks and all. Change two notes in the second bar and the line breathes. Once more and there are four: `DOUBLE 64`.

To the left it halves: `HALF 32`. Steps past the end are not erased, only out of earshot. Longer than 64 it does not go, and the screen says so.

::: steps Four bars out of one
1. Write a bar of bass. [[SEQ]] + [[K3]] twice to the right: `DOUBLE 64`.
2. On the grid press [[OCT+]] twice: `PAGE 3`. Bring the notes of the third bar down four semitones, each with [[K1]]. Leave the last one.
3. [[OCT+]]: `PAGE 4`. Down five here, and leave the last one again.
:::

```grid
S2 A1 - . A1 . . A1 . . . A2 . . G1 . .
S2 A1 - . A1 . . A1 . . . A2 . . G1 . .
S2 F1 - . F1 . . F1 . . . F2 . . G1 . .
S2 E1 - . E1 . . E1 . . . E2 . . G1 . .
# A row for each bar: two bars of A, one of F, one of E. The last G1 is the same throughout and leads back
```

## A whole track {#editing-track}

- [[SEQ+OCT-]] copies the picked track: `COPY S2`. Steps and locks are copied, the sound stays at home.
- Pick another and press [[OCT+]] twice while holding [[SEQ]]. The first press asks: `PASTE S2 INTO S4? OCT+ AGAIN`. The second does it.
- [[SEQ+REC]] clears the track.

A bass pasted into the synth next door, an octave up and quiet, makes two engines play in unison. A hat pattern pasted into a second drum turns into a conversation.

## Start over {#editing-clear}

![S1 cleared: the steps and the locks are gone, the sound is next](screen:clear)

Hold [[SEQ]] and press [[REC]]: `CLEAR S1`. The track's steps and locks are gone at once. Its sound stays, and so do `LENGTH`, `SWING` and `SPEED`.

Keep [[REC]] down for a second. A bar fills on the screen, and the sound goes too: `S1 EMPTY`. The engine, the knobs, the filter and the envelopes are now as on a new FM-1, and `LENGTH` is 16. The track's place in the mixer does not change.

[[HOME]] with [[REC]] does the same to the whole pattern. A press takes the steps and locks of all eight tracks. [[REC]] kept down takes the eight sounds and the mixer as well. These sounds are shared, so they change in every pattern that has none of its own.

The FM-1 does not ask whether you mean it. [[HOME+SEQ]] brings back everything, the sound included.

## Undo and redo {#editing-undo}

![With HOME held you see if there is something to bring back](screen:seq-undo)

[[HOME+SEQ]] undoes the last thing that took something out of the pattern or replaced it: a step erased, a paste, locks cleared, a doubling, `RANDOM`, `EUCLID`, a whole live take, a pattern cleared or pasted. Press again and the change returns: `REDO`. Handy for comparing: before, after, before.

What [[HOME+SEQ]] does not hold:

- a step added or a knob turned, both easy to take back by hand;
- steps changed in another pattern: there is one memory, for the pattern that plays now. Only the sound taken by a clear comes back from there;
- anything after the power goes off.

## Back to what was saved {#editing-reload}

Gone too far? Hold [[HOME]] and press [[EDIT]] twice: the pattern becomes what it was when last saved. A good habit follows from this: when you reach a place you like, press [[SAVE]], and experiment after that. Even this return can be undone with [[HOME+SEQ]].

{{shortcuts undo}}
