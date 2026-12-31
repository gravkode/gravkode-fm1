# Terykons cheat sheet {#cheat}

::: side
::: rule
**Tap** a button and its page opens; tap again for the next one. **Hold** it, and the keys and knobs do something else. [[K1]] [[K2]] [[K3]] [[K4]] change the four values at the foot of the screen.
:::
::: tracks
[[S1]] [[S2]] [[S3]] [[S4]] synths

[[D1]] [[D2]] [[D3]] [[D4]] drums
:::
::: main
::: c-pages The buttons' pages
| | |
| --- | --- |
| [[HOME]] | `HOME` `TEMPO` `PATTERN` `SONG` |
| [[SEL]] | `MIXER` `PAN` `FILTER` `SIDECHAIN` `SC TIME` |
| [[EDIT]] | Synth: `OSC` `SHAPE` and a few more by the engine, `FILTER` `FLT MOD` `CHARACTER` `SUB` `UNISON` `OUTPUT` |
| | Drum: `DRUM` `SHAPE` `CLICK` `OUTPUT` |
| [[ENV]] | `ENV` `ENV 2` |
| [[LFO]] | `MOD` |
| [[ARP]] | `ARP` `ARP 2` `RANDOM` `EUCLID` `KEYS` |
| [[FX]] | `HALL` `TAPE` `ECHO` `MASTER` `GLUE` `EQ` |
| [[GLO]] | `GLO` `MIDI` `USB` `BT` `BT AUDIO` `LINK` `SCREEN` `DEMOS` `DEBUG` |

[[OCT-]] [[OCT+]] turn these pages back and on. With [[EDIT]] held they change the octave, as on HOME.
:::
![](panel:overview)

::: stack
::: c-sound Track and sound
| | |
| --- | --- |
| [[SELECT]] | the track |
| [[ALGORITHM]] | the engine: 21 synths, 6 drums |
| [[PRESET]] | sounds, each heard at once |
| [[OCT-]] [[OCT+]] | in the list: another kind |
| [[EDIT+PRESET]] | the next kind at once |
| [[HOME+SEQ]] | in the list: the old sound back |
:::
::: c-keep Save and take back
| | |
| --- | --- |
| [[SAVE]] | save everything |
| [[SAVE]] + white | the sound in one of 64 places |
| [[HOME+SEQ]] | undo; again, redo |
| [[HOME+EDIT]] ×2 | the saved pattern back |

Sounds, mix and song save themselves when it is quiet. The pattern waits for [[SAVE]]. With [[SAVE]] held, [[SELECT]] changes the sound's name and [[OCT+]] leafs through the places.
:::
:::
:::
::: row
::: c-steps Steps
| | |
| --- | --- |
| [[SEQ]] | the grid, one track, out |
| white | the step on or off |
| black 1–8 | choose the track |
| [[OCT-]] [[OCT+]] | another 16 steps |
| step + [[K1]] [[K2]] [[K3]] | `NOTE` `VELOCITY` `DURATION` |
| step + [[EDIT]] | `MICRO` `RATCHET` `COND` `SLIDE` |
| step + [[ALGORITHM]] | `COND`: chance, turn, fill |
| step + [[OCT-]] [[OCT+]] | copy, paste |
| [[SEQ]] + white | the track's length |
| [[SEQ+K3]] | twice as long or half |
:::
::: c-locks Locks: a step's own value
| | |
| --- | --- |
| step + knob | a lock on this step |
| step + [[PRESET]] | a sound of its own |
| [[SEQ]] + knob | an `ALL` lock: every step |
| [[SEQ+PRESET]] | a sound for this pattern |
| [[REC]] + knob | a lock live, while recording |
| [[EDIT]] + white | the step without locks |
| [[SEQ+EDIT]] | clear the `ALL` locks |

In order: [[SEQ]], then the page with the knob you want, then hold the step and turn. The keys stay steps as long as [[SEQ]] is lit or blinks.
:::
::: c-patterns Patterns
| | |
| --- | --- |
| [[HOME]] + white | pattern 1–16 |
| [[HOME]] + a few | a chain |
| [[HOME+K4]] | the one next to it |
| [[HOME+OCT-]] | copy |
| [[HOME+OCT+]] ×2 | paste |
| [[HOME+REC]] | clear; held: sounds too |
| [[SEQ+OCT-]] | copy the track |
| [[SEQ+OCT+]] ×2 | paste the track |
| [[SEQ+REC]] | clear the track; held: its sound too |

While music plays, the new pattern waits for the old one to end. On `PATTERN`, turn a knob right to give it sounds, a mix, effects or a tempo of its own.
:::
::: c-record Tempo and recording
| | |
| --- | --- |
| [[K1]] on `HOME` | tempo |
| [[K2]] on `HOME` | swing; with [[SEQ]] for all |
| `TEMPO` | tap the tempo on a key |
| [[REC]] stopped | record step by step |
| [[REC]] playing | record live |
| [[REC]] [[PLAY]] | live from the first step |
| [[SEQ]] | hold while recording: erase |
| [[SEL]] | hold while playing: a fill |

Click and count-in: `METRONOME` on `GLO`. Off the grid: `QUANTIZE` `OFF` there.
:::
:::
:::

::: side
## The white keys, when they don't play notes {#cheat-keys}

::: site
Terykons {version}. Manual, sounds and emulator: **gravkode.github.io/gravkode-fm1**
:::

| | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 | 9 | 10 | 11 | 12 | 13 | 14 | 15 | 16 |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| Mixer, mute | [[S1]] | [[S2]] | [[S3]] | [[S4]] | [[D1]] | [[D2]] | [[D3]] | [[D4]] | | | | | | | | |
| `LIVE` | [[S1]] | [[S2]] | [[S3]] | [[S4]] | [[D1]] | [[D2]] | [[D3]] | [[D4]] | `CUT 1` | `CUT 2` | `CUT 3` | `CUT 4` | `LOOP 1/8` | `LOOP 1/16` | `REV` | `TAPE STOP` |

::: under
**The key's number** is the step in step mode, the pattern with [[HOME]], the track's length with [[SEQ]], the place for a sound with [[SAVE]], the row's pattern on `SONG`. **Black 1–8** are the tracks from [[S1]] to [[D4]]: chosen in step mode, soloed in the mixer and on `LIVE`, muted in the row on `SONG`.
:::
::: map What the knobs do
::: k4

| [[HOME]] | [[K1]] | [[K2]] | [[K3]] | [[K4]] |
| --- | --- | --- | --- | --- |
| `TEMPO` | `TEMPO` | `SWING` | `LENGTH` | `SPEED` |
| `PATTERN` | `SOUND` | `MIXER` | `EFFECT` | `TEMPO` |
| `SONG` | `PATTERN` | `REPEAT` | `AT END` | `MOVE` |
| [[FX]] | | | | |
| `HALL` | `AMOUNT` | `TIME` | `TONE` | `DIFFUSE` |
| `TAPE` | `QUALITY` | `DIFFUSE` | `MOD` | `HALL` |
| `ECHO` | `AMOUNT` | `TIME` | `FEEDBACK` | `HALL` |
| `MASTER` | `DRIVE` | `WARMTH` | `MIX` | `GAIN` |
| `GLUE` | `GLUE` | `ATTACK` | `RELEASE` | `MIX` |
| `EQ` | `LOW` | `MID` | `HIGH` | `MID FREQ` |
:::
::: k4

| [[EDIT]] | [[K1]] | [[K2]] | [[K3]] | [[K4]] |
| --- | --- | --- | --- | --- |
| `OSC` | its own | its own | its own | `LEVEL` |
| `FILTER` | `CUTOFF` | `RESONANCE` | `TYPE` | `ENV AMT` |
| `FLT MOD` | `ENV AMT` | `KEY TRACK` | `VEL` | `CUTOFF` |
| `CHARACTER` | `DRIVE` | `TYPE` | `DRIFT` | `SUB` |
| `SUB` | `LEVEL` | `WAVE` | `OCTAVE` | `DRIVE` |
| `UNISON` | `UNISON` | `DETUNE` | `SPREAD` | `VOICES` |
| `OUTPUT` | `TUNE` | `LEVEL` | `AUX MIX` | `CUTOFF` |
| [[EDIT]] drum | | | | |
| `DRUM` | `TUNE` | `DECAY` | `TONE` | `LEVEL` |
| `OUTPUT` | `LEVEL` | `ACCENT` | `HOLD` | `CLICK` |
:::
::: k4

| [[SEL]] | [[K1]] | [[K2]] | [[K3]] | [[K4]] |
| --- | --- | --- | --- | --- |
| `MIXER` | `VOL` | `SEND` | `RETURN` | `PAN` |
| `PAN` | `PAN` | `WIDTH` |  | `VOL` |
| `FILTER` | `FILTER` | `RESONANCE` |  | `VOL` |
| `SIDECHAIN` | `SOURCE` | `DEPTH` | `THRESH` | `RELEASE` |
| `SC TIME` | `ATTACK` | `RELEASE` | `RATIO` | `DEPTH` |
| [[ARP]] | | | | |
| `ARP` | `MODE` | `RATE` | `OCTAVES` | `GATE` |
| `ARP 2` | `GATE` | `HOLD` |  | `RATE` |
| `RANDOM` | `NOTES` | `VELOCITY` | `SOUND` | `ROLL` |
| `EUCLID` | `HITS` | `STEPS` | `ROTATE` | `ACCENT` |
| `KEYS` | `ROOT` | `SCALE` | `CHORD` | `VOICES` |
:::
::: k4

| [[ENV]] | [[K1]] | [[K2]] | [[K3]] | [[K4]] |
| --- | --- | --- | --- | --- |
| `ENV` | `ATTACK` | `DECAY` | `RELEASE` | `SUSTAIN` |
| `ENV 2` | `SUSTAIN` | `CURVE` | `RANGE` | `RELEASE` |
| [[LFO]] | | | | |
| `MOD` | `LFO RATE` | `LFO DEPTH` | `LFO DEST` | `CUTOFF` |
| [[GLO]] | | | | |
| `GLO` | `VOICES` | `VELOCITY` | `METRONOME` | `QUANTIZE` |
| `MIDI` | `CHANNEL` | `IN` | `CLOCK` |  |
| `SCREEN` | `THEME` | `SKY` |  |  |
| `DEMOS` | `LOAD` | `PICK` | `UPDATE` |  |
:::
:::
::: row
::: c-live LIVE: hold [[FX]]
| | |
| --- | --- |
| [[FX]] + [[HOME]] | stays open; [[HOME]] leaves |
| white 1–8 | a track out, and in again |
| black 1–8 | solo |
| white 9–12 | `CUT`: the beat in pieces |
| white 13, 14 | a loop: 1/8, 1/16 |
| white 15, 16 | backwards, the tape stops |
| [[OCT-]] | all the drums out |
| [[OCT+]] | all in, the knobs at rest |
| [[K1]] `CUT` | coarser, finer |
| [[K2]] `FILTER` | left dark, right thin |
| [[K3]] `SPACE` | more `HALL` and `ECHO` |
| [[K4]] `HEAT` | more `DRIVE` and `WARMTH` |
:::
::: c-song Song: `SONG`
| | |
| --- | --- |
| white on `END` | a new row with that pattern |
| [[SELECT]] | the cursor |
| [[K1]] [[K2]] | the pattern, how many times |
| [[K3]] | at the end `LOOP` or `STOP` |
| [[K4]] | the row up, down |
| black 1–8 | mute a track in this row |
| [[OCT+]] | copy the row |
| [[OCT-]] | delete it; held, all of them |
| [[PLAY]] | play from the cursor |
| [[REC]] [[PLAY]] | record the song by hand |

Music to start from, on `DEMOS`: [[K2]] picks all the demos or one song, [[K1]] loads it into empty patterns, [[K3]] puts new demos in place of old ones nobody has changed.
:::
::: c-midi MIDI and USB
| | |
| --- | --- |
| Channels | [[S1]]–[[S4]] 1–4, [[D1]]–[[D4]] 5–8 |
| In | USB, Bluetooth, TRS socket |
| Out | USB, Bluetooth |
| Sound to Bluetooth | [[GLO]] `BT AUDIO`: [[K1]] `ON`, [[K2]] picks, [[K3]] connects |
| Program 0–15 | pattern 1–16 |
| CC 7, 10, 91 | `VOL` `PAN` `SEND` |
| CC 16, 17, 18 | [[K1]] [[K2]] [[K3]] on `OSC` or `DRUM` |
| CC 74, 71 | `CUTOFF` `RESONANCE` |
| CC 73, 75, 72 | `ATTACK` `DECAY` `RELEASE` |
| CC 76, 1 | `LFO RATE` `LFO DEPTH` |
| USB 1–2 | the mix |
| USB 3–10 | [[S1]]–[[S4]], [[D1]]–[[D4]] apart |
:::
::: c-aid No sound? Something off?
| | |
| --- | --- |
| Silence | [[MASTER]] up; [[FX]] + [[OCT+]]; `BT AUDIO` `OFF` |
| A silent track | a mute, another's solo, `VOL`, `VOICES` at `OFF` |
| No notes | steps are on: [[HOME]] ends them |
| Steps missing | a short `LENGTH`, or `COND` at work |
| A late start | `LINK` waits for the session's bar |
| Never fades | `ARP 2` `HOLD`; `ECHO` `FEEDBACK` |
| Not what you meant | [[HOME+SEQ]] undoes it |
| Knobs misread | switch on with [[OCT-]] and [[OCT+]] |
:::
:::
:::
