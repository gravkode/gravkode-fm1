# Locks: a sound for every step {#locks}

A lock ties a knob's position to one step. The track plays its own sound, but on step five the filter is suddenly open, on nine the chord is a different one, and on the last the snare flies off into the reverb. One track begins to sound like three.

![What belongs to the track and what to the step](diagram:24-locks)

## A first lock {#locks-first}

![Step 4 held, the cutoff locked](screen:seq-lock-cutoff)

::: steps A bass that opens its mouth
1. [[S2]] already has a line. Press [[SEQ]].
2. [[EDIT]] until the `FILTER` tab opens. A strip of steps has appeared below: step mode is still on.
3. Hold white 4 and turn [[K1]] right until the screen says `LOCK CUTOFF 667`.
4. Hold white 14 and open it further, to `1.3K`.
5. [[PLAY]].
:::

![A dot on a step means a lock](screen:seq-locks)

A step whose knob you turned does not switch off, however short you held it. A step with a lock wears a light dot. Hold it again: the knobs show the locked values and the screen says how many there are, `STEP 14 LOCKS 1`.

Hold several steps and turn a knob, and the lock goes to all of them. That is how to make even accents, `CUTOFF` on 3, 7, 11 and 15 for instance.

## What can be locked {#locks-what}

- **A synth.** The first three knobs of `OSC` (so the kind of chord in `CHORDS` too), everything on `FILTER` and `FLT MOD`, both envelope pages, and `MOD` except where the LFO goes.
- **A drum.** `DRUM`, `SHAPE` and `CLICK`: pitch, decay, tone, click.
- **The mixer.** `VOL`, `SEND`, `PAN`, and the track's `FILTER` and `RESONANCE`.

`LEVEL`, `WIDTH`, the effect return, the sidechain, the arpeggiator and anything that concerns the whole instrument cannot be locked. On such pages the screen says `LOCK NOT ON THIS PAGE`.

### A throw into the reverb {#locks-throw}

![The last snare flies into HALL](screen:seq-lock-send)

In the mixer the white keys are busy with mutes, so take hold of the step before you get there. Set `SEND` on [[D2]] to 0, and `AMOUNT` on `HALL` to 35. Enter step mode, open any page of the sound, hold step 13, press [[SEL]] without letting go, and turn [[K2]] right to 80. A dry bar ends with one hit in a big hall. Few locks earn their keep better.

## A lock without a note {#locks-empty}

A silent step can carry a lock too. No note appears, but when playback gets there the sound changes. That is how a filter opens in the middle of a long pad: step 1 plays for 16 steps, and steps 5, 9 and 13 hold nothing but `CUTOFF` locks.

## Slide {#locks-slide}

![SLIDE 3: the step's value is reached over three steps](screen:seq-slide)

A lock switches the value at once. `SLIDE` stretches the move: hold the step, hold [[EDIT]], turn [[K4]]. The number says in how many steps the knob arrives at the locked value, from 1 to 64.

::: example A four-bar riser
A track 64 steps long, a note of noise on step 1 with `DURATION` 60. On step 1 a lock, `CUTOFF` at 440 Hz. On step 2 a lock without a note, `CUTOFF` 15.1K, `SLIDE` 58. The filter opens smoothly, without a stop, for the whole pattern.
:::

The next step that is on in this track breaks the slide off and starts with its own sound. So make long moves on a track where notes are few.

::: note SLIDE is for knobs and leaves pitch alone
Terykons has no legato mode: every new note from a step starts the envelope afresh. To make bass notes flow together, set the attack to 1–2 ms, `SUSTAIN` high, and `DURATION` right up to the next note.
:::

## A lock on every step {#locks-all}

![DECAY for a whole pattern](screen:seq-all)

Hold [[SEQ]] and turn a knob: `ALL DECAY 6`. The value holds on every step of the track, but only in this pattern. The hat gets short here and stays as it was next door. Locks on single steps are stronger: they lie on top.

On the mixer's pages, while the pattern plays, a small square marks such a lock. The strip shows the value you hear, and the knob below keeps the track's own, in grey.

[[SEQ+EDIT]] takes the lock off all steps. For bigger differences between patterns there are [settings of their own](#own-sounds).

## Another sound for one step {#locks-sound}

![Step 11 plays another preset](screen:seq-step-sound)

Hold a step and turn [[PRESET]]. The [list of sounds](#presets-browse) opens, and what you pick goes to this step alone. [[OCT-]] and [[OCT+]] turn the kinds here too. The first line, `OWN SOUND`, brings back the track's own, and [[HOME+SEQ]] puts back what the step had. That way one drum track plays a click, a tom and a cymbal in turn while the other seven are busy elsewhere.

[[SEQ]] + [[PRESET]] changes the sound for the whole pattern, and the track's own sound stays untouched.

## Taking a lock off {#locks-clear}

- [[EDIT]] + a white key: the step loses its locks, its own sound, condition, slide, shift and ratchet. The note stays.
- A step switched off takes its locks along.
- [[HOME+SEQ]] brings back what was taken.

::: limits How much a pattern holds
- 512 locks across all tracks. After that the screen says `LOCKS FULL`.
- 16 different sounds on steps.
- Locks do not go out over MIDI: only notes do.
:::

{{shortcuts locks}}
