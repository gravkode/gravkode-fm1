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

## A scale and chords under the keys {#arp-keys}

`KEYS` is the fifth tab of [[ARP]]; from the first one it is one [[OCT-]] away. Nothing starts playing here. The page decides what your keys play: a scale in place of all the notes, a chord in place of one.

{{params KEYS}}

![A minor on the white keys; the fourth is down, and its chord is above](screen:seq-keys)

`SCALE` lays a scale on the white keys in order. The first key is `ROOT`, the second is the next note of the scale, and so on up. In A minor that is A B C D E F G, with A again on the eighth. The black keys are silent, so a wrong note has nowhere to come from. The keys with the first note of the scale glow at half light.

There are ten scales: major, minor, `DORIAN`, `PHRYGIAN`, `LYDIAN`, `MIXOLYD`, harmonic minor, two pentatonics and the blues. The scale is one for all four synths. The drums keep their keys.

`CHORD` puts a chord under every key, and each synth has a choice of its own. From `TRIAD` to `SUS4` the chord is built from the notes of the scale, so it comes out major or minor by itself. `POWER`, `MINOR`, `MINOR 7` and `MINOR 9` keep one shape on any note. House was built on that: one minor chord walking up and down the keys. With `SCALE OFF` the first five chords are those of a major key, and the black keys play too.

::: steps Four chords with one finger
1. Take an empty pattern: hold [[HOME]] and press white key 7. On a new FM-1 the `CHORDS` engine sits on [[S3]] there. Pick that track, press [[ARP]], then [[OCT-]]: `KEYS`.
2. [[K1]] to `ROOT A`, [[K2]] to `SCALE MINOR`, [[K3]] one click right: `CHORD TRIAD`.
3. Play white keys 1, 6, 3, 7. That is A minor, F, C, G.
4. Now into the steps. [[REC]], then the same four keys, with [[SELECT]] three clicks right after each. [[REC]] again. The chords stand on steps 1, 5, 9 and 13.
5. To make them long, press [[SEQ]], hold each of the four steps and turn [[K3]] to `DURATION 4`.
:::

![Four chords from four keys; step 5 is held](screen:seq-keys-steps)

`CHORDS`, `STRING MCH` and `CHIPTUNE` play the whole chord with one voice. Any other engine wants a voice a note, and when there are too few the screen says so: `CHORD TRIAD, VOICES MONO`. Turn `VOICES` down on a track that is silent, come back and add here with [[K4]]. On three voices `7TH` leaves out its fifth and keeps its colour; `9TH` would lose the ninth itself, so give it all four.

The arpeggiator takes all the notes of the chord, however many voices there are. One finger, and a whole arpeggio runs.

A step keeps what you heard. Hold it and turn [[K1]]: `NOTE` walks along the scale, and the chord is built again on every note. Change `SCALE` later, and the steps already written stay as they are.

::: limits Before you rely on it
- `ROOT`, `SCALE` and `CHORD` are settings of the FM-1, not of a pattern or a preset. They stay when you switch it off.
- The three engines with one voice take the nearest of [their own chords](#engines-chords). A diminished one and a major with a minor seventh are not among them: you hear something close.
- What comes in over MIDI plays as it is, with no scale and no chord. Out go the notes of your chord; from those three engines, only its first.
- On `LIVE` the white keys are scenes and mutes. While a scale is on, no key plays notes there.
:::
