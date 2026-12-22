# The arpeggiator {#arp}

The arpeggiator takes the chord you hold and plays its notes one after another, in time. Your hand rests on three keys, and out comes a line you could not play so evenly for so long. Each synth has one of its own, so [[S1]] can run in triplets while [[S4]] chatters in sixteenths.

## Try it with your hands {#arp-hands}

![Three keys held, two octaves up](screen:seq-arp-play)

::: steps A first arpeggio
1. Pick [[S4]] and turn [[PRESET]] to `C TORSKE`. The short pluck of a string suits this better than a pad.
2. [[ARP]]. On the `ARP` page turn [[K1]]: `MODE UP`.
3. [[K3]] one click right: `OCTAVES 2`.
4. Hold white keys 3, 5 and 7. That is A minor. The bottom of the screen says `HELD 3`.
:::

The stairs on the screen show the order of the notes. The arpeggiator keeps the tempo even when the pattern stands still.

{{params ARP}}

`MODE` decides where to go: up, down, there and back, at random, in the order you took the keys (`AS PLAYED`), or the whole chord together (`CHORD`). `AS PLAYED` is underrated: it turns the order of your fingers into a tune.

## HOLD and note length {#arp-hold}

{{params ARP 2}}

![HOLD: the keys are up and it plays on](screen:seq-arp2)

`HOLD` keeps the chord after you take your hand away. A new chord replaces the old one. The free hand goes to the filter, and that is what `HOLD` is for.

`GATE` says how much of its time a note sounds: 20–30 % give a dry dot, 100 % leaves no gaps between notes.

## An arpeggio from the pattern {#arp-steps}

![Two chords, a bar each; the arpeggiator does the rest](screen:seq-arp-steps)

The arpeggiator listens to more than fingers. A step with a chord is the same to it as keys held down for the whole `DURATION`. One step can yield a whole bar of music.

::: example Two bars out of two steps
[[S4]], `LENGTH` 32. The chord `A3 C4 E4` on step 1, `F3 A3 C4` on step 17, both with `DURATION` 16. Arpeggiator `UP`, `1/16`, `OCTAVES` 2, `GATE` 30 %. Two steps in the pattern, thirty-two notes in the air, and two moves to change the harmony.
:::

The notes go one at a time, so three voices are not needed: a track with one voice takes the chord into a step and spreads it out. `CHORD` mode repeats the chord whole, and there you need as many voices as notes.

## Four parts it can play {#arp-roles}

- **An engine.** `UP`, `1/16`, `GATE` 30 %, the filter half shut and opening slowly. Techno and trance.
- **Triplets over straight time.** `RATE` `1/8T`, the kick stays on the beats. Three against two; after two bars you will want to go home.
- **Echo as a second player.** `1/8`, `GATE` 20 %, on `ECHO` `TIME` `1/8.` and `AMOUNT` 40. The repeats fall between the notes and the line thickens by itself.
- **Chance bells.** `RANDOM`, `OCTAVES` 3, a slow `1/4`, plenty of `HALL`. Enough for a breakdown.

::: limits Small things worth knowing
- It holds up to 8 notes. On a muted track it is silent, even under your hands.
- It belongs to the track's sound: it is saved with a preset and comes back with it.
- Over MIDI go the arpeggio's notes. `RATCHET` does nothing beside it.
:::
