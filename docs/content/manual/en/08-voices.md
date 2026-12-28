# Voices {#voices}

A voice is one complete chain from the last chapter: engine, filter, envelope. One note takes one voice. The FM-1 has eight: four synth voices, which tracks S1–S4 share, and one for each drum track.

![Four synth voices can be dealt out in different ways](diagram:05-voices)

## Sharing four {#voices-share}

On a new FM-1 every synth track has one voice. That is enough for a bass or a lead line; a chord needs more.

Pick a track, press [[GLO]] and turn [[K1]], `VOICES`: `OFF`, `MONO`, `2`, `3`, `4`. The line at the top shows who has how many and how many are left (`FREE`). A track never loses a voice behind your back: if none is free, the screen says `NO VOICE FREE`.

::: steps Give one track all four voices
1. Press [[GLO]].
2. [[SELECT]] to `S2`, [[K1]] left to `OFF`. The same for `S3` and `S4`. The top line says `FREE 3`.
3. [[SELECT]] to `S1`, [[K1]] right to `4`.
4. Play a four-note chord.
:::

![All dealt out: nothing left to take](screen:voices-full "row")
![S1 has all four](screen:voices-four "row")

A track on `OFF` is silent: the notes in its steps stay, but there is nobody to play them. If a track has suddenly gone quiet, look here first.

| What you play | S1 | S2 | S3 | S4 |
| --- | --- | --- | --- | --- |
| Bass, lead and two layers | `MONO` | `MONO` | `MONO` | `MONO` |
| Chords, bass, lead | `2` | `MONO` | `MONO` | `OFF` |
| Keys on their own | `4` | `OFF` | `OFF` | `OFF` |
| A fat lead with `UNISON` 2, and a bass | `2` | `MONO` | `MONO` | `OFF` |

::: tip A chord for one voice
[`CHORDS`](#engine-chords), [`STRING MCH`](#engine-string-mch) and [`CHIPTUNE`](#engine-chiptune) play a whole chord from one note and take one voice. Put the harmony on `S3`, and the other three are free. Which chord a key plays is easiest to choose with `CHORD` on [the `KEYS` page](#arp-keys).
:::

::: limits STRING, SPEECH and PARTICLE: two notes at once
These three engines need much more memory than the rest, and it is enough for two voices over all the tracks. A third note takes the place of an earlier one, a released note first, then the oldest held. If three begin at the same moment, the first two sound. For a wide chord take another engine: [`STRING MCH`](#engine-string-mch) or [`CHORDS`](#engine-chords).
:::

## MONO {#voices-mono}

On `MONO` the last note always wins. Every new note starts the envelope again. Let it go while the previous key is still down, and the sound goes back to the old note without a new attack. That is how trills and quick basses are played: hold one note and tap another.

`MONO` by itself doesn't glide between notes. The `SLIDE` of locks does that, in the [chapter on locks](#locks).

## With more than one voice {#voices-poly}

A new note looks for its voice in this order:

1. a voice already playing this very note;
2. a free voice;
3. the quietest of those whose key has been let go;
4. the oldest of those still held.

So a long `RELEASE` is polite: tails go first, and what you are holding plays on. If you still hear a tail cut off, shorten `RELEASE` or add a voice.

When you change `VOICES`, only the tracks whose voices moved go quiet. The rest play on.

## UNISON takes voices {#voices-unison}

`UNISON` gives one note several voices and spreads them slightly in pitch. It takes them from the track's own. With two voices and `UNISON` 2 you play one fat note, with four voices two. If there are too few, the screen says so: `UNISON 2, VOICES MONO`. More in the chapter [Character](#character).

## When the processor struggles {#voices-load}

Engines weigh different amounts: the bar on each card in [chapter 9](#engines) shows how much. When the FM-1 can't keep up, it quietly takes a voice away: from synths before drums, released notes before held ones, the quietest tail first, then the oldest held. The music doesn't stop, but a tail may end early. The cure is easy: fewer voices on the track with the heavy engine, `UNISON` off, or a lighter engine in the background. The load is at the bottom of every page, next to `CPU`.
