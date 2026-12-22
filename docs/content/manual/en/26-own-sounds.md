# A pattern's own settings {#own-sounds}

Sounds, mixer, effect and tempo in Terykons are shared by all patterns. Tweak the bass in the verse and it is the same in the chorus. That keeps a track in one piece. Now and then, though, a pattern asks for something of its own: a slower tempo, an enormous hall, a pad where there was a pluck. The `PATTERN` page is there for that.

![The four parts a pattern may own](diagram:26-own-settings)

## Four switches {#own-switches}

![Sound and effect its own, the rest from the song](screen:seq-pattern-own)

[[HOME]] to the third tab. A knob to the left says `SONG`: shared by the song. A knob to the right says `OWN`: the pattern's.

{{params PATTERN}}

What it owns starts out as what you hear now. You turn the knob and nothing changes, but from here on every change to the sound stays in this pattern. Turn it back and the pattern takes the song's again. Changed your mind right away? Turn it once more, and your own part returns as it was.

::: note Always shared, always its own
**Always shared:** mutes, solos, the [[MASTER]] volume.
**Always its own:** steps, locks, `LENGTH`, `SWING`, `SPEED` and all of `SIDECHAIN`. Copy a pattern and its sidechain comes along.
:::

## When you need it {#own-when}

**Sound.** A breakdown where the same chord turns from a short pluck into a pad, with no separate track for it.

**Mixer.** A quieter bass in the intro, wider percussion in the chorus. If only one thing differs, a [lock on every step](#locks-all) will do: [[SEQ]] + `VOL` in the mixer.

**Effect.** Reverb at 25 in the groove and at 60 in the breakdown. The most noticeable change for the least effort.

![+MASTER: the pattern has a master of its own too](screen:seq-pattern-master)

**Master.** Turn [[K3]] right once more, to `+MASTER`. Now the pattern also has its own `MASTER`, `GLUE` and `EQ`. For a breakdown: less `DRIVE`, `LOW` on `EQ` down. When the drop returns with its full low end, it will seem louder than it is.

### A pattern's tempo {#own-tempo}

[[K4]] on the `PATTERN` page gives the pattern its own tempo; after that set the tempo as usual. For a set made of different tracks this is the easiest way. Within one song be careful: a jump in tempo in the middle of a dance is noticed by the feet. If [Link](#link) is on, the pattern's tempo becomes the tempo of everyone in the session.

::: example A breakdown in a minute
Copy the groove into a new pattern. `SOUND` and `EFFECT` to `OWN`. Take out the kick and the bass ([[SEQ+REC]] on each). On `HALL` set `AMOUNT` 55, `TIME` 75. On the synth raise `ATTACK` to 200 ms and `SUSTAIN` to 70. Chain it with the old one: the groove is dry and tight, the breakdown sinks in fog, and it all comes back by itself.
:::

## Locks or its own {#own-or-locks}

Choose by the size of the change:

| What differs | What to use |
| --- | --- |
| One step | [A lock on the step](#locks-first) |
| One or two knobs of a track | [A lock on every step](#locks-all) |
| Another preset on a track | [[SEQ]] + [[PRESET]] |
| Several tracks, the whole character | `OWN` on the `PATTERN` page |
