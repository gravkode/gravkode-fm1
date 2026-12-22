# How things are kept {#data}

There are four kinds of things in Terykons worth telling apart: sound, pattern, song and settings. Each is kept in its own way. Sort this out once, and the question "why did it change over there too?" will not come up again.

## What belongs to what {#data-owners}

![What is in a pattern, and what is shared](diagram:25-pattern)

**A track's sound** is its engine, the engine's knobs, the filter, the envelope, the LFO, the arpeggio. All patterns share it. Change the bass in pattern 3 and it is different in pattern 7 as well. That is useful: the track keeps its character while you build its parts.

**A pattern** is notes, steps, locks, conditions, each track's length, swing and speed, and the sidechain. There are 16.

**The song** is a list: which pattern, how many times, which tracks are silent. Up to 64 rows. It holds no notes, it points to patterns. Change a pattern and the song plays the change.

**The settings** are everything shared: the eight sounds, the mixer, the effect, the master, the tempo, the chain, LIVE, the theme, the metronome, the MIDI channels.

## When a pattern wants its own {#data-own}

![Four parts a pattern can have for itself](diagram:26-own-settings)

The chorus asks for a wider pad, the break for a slower tempo. That is what the `PATTERN` page is for: press [[HOME]] until the third tab and turn a knob right.

| Knob | The pattern gets its own |
| --- | --- |
| [[K1]] `SOUND` | All eight sounds |
| [[K2]] `MIXER` | Levels, pan, sends, the mixer's filters, width |
| [[K3]] `EFFECT` | `HALL`, `TAPE`, `ECHO`; further right, `+MASTER`, also `MASTER`, `GLUE` and `EQ` |
| [[K4]] `TEMPO` | The tempo |

A part of its own begins as a copy of the shared one, so at first nothing changes. Turn the knob left and the pattern takes the shared one again. Mutes and the level of [[MASTER]] are always shared.

![MIXER is shared, the rest is the pattern's own. The square by its number is the reminder](screen:pattern)

## What is written, and when {#data-saving}

![What lies where in the memory](diagram:35-storage)

[[SAVE]] writes it all at once: the pattern playing, the song, the settings. You can press it while playing.

Some things save themselves.

- **The settings, the song and Link's network** are written when the sequencer has stopped, you have touched nothing for 2 seconds and nothing has sounded for 3. Never while playing: the memory cannot write and read at once, and you might hear a click.
- **The pattern** is written by [[SAVE]], or when you go to another one. It does not save itself. That is why [[HOME]] with [[EDIT]] twice can bring it back as it was last saved.

::: warning Switched off without SAVE
The last changes to a pattern are lost if you never left it. One habit is enough: stop, press [[SAVE]], see `SAVED`. While the button is lit, there is something to save.
:::

If there is no room to write while playing, the screen says `STOP TO SAVE`. Stop and press it again.

## Your own sounds {#data-sounds}

![SAVE held: 64 places on four pages](screen:data-save-slots)

Found a good sound? Save it by itself, to use in another pattern or on another track.

::: steps Saving a sound
1. Select the track.
2. Hold [[SAVE]] until 16 places appear.
3. If you like, turn [[SELECT]] to choose a name. [[OCT-]] and [[OCT+]] turn the pages of places.
4. Press the white key of the place you want. The screen says `PRESET SAVED`.
:::

While playing, the sound waits in memory and is written once it is quiet: the screen says `PRESET QUEUED`. Do not switch off until you see `PRESET SAVED`.

A place in use can be replaced by another sound but not emptied. A saved sound is a copy: turn the track's knobs afterwards and it stays as it was, until you save again.

## The demos and the factory songs {#data-demos}

![DEMOS: where each demo is, or where it would go](screen:data-demos)

The styles are `TECHNO`, `AMBIENT`, `ELECTRO`, `HARD TECHNO`, `ACID TECHNO` and `DUB TECHNO`. Each has a demo, which is one pattern, and a whole song of about three to four minutes in six to eight patterns. The demo is the main pattern of its song, so a song adds five to seven more.

On a new FM-1 the demos are in patterns 1 to 6, in this order. A demo is an ordinary pattern. Everything in it is its own: sounds, mixer, effect, master and tempo, so it leaves the shared ones alone. Change demos and clear them as you like. The `DEMOS` page, the seventh of [[GLO]], brings them back.

- [[K2]] `PICK` chooses what to load: `ALL DEMOS`, as the page opens, or a song, from `TECHNO SONG` to `DUB TECHNO SONG`.
- [[K1]] `LOAD` puts what you picked into empty patterns. It never writes over a saved pattern, and what is there already is not put in twice. A song also gets its rows on the `SONG` page.
- [[K3]] `UPDATE` puts a new demo in the place of an old one. It works only on those that are exactly as they came and that no song or chain plays. The sequencer has to be stopped. `DUB TECHNO` had no old demo, so [[K1]] brings that one.

A song wants the `SONG` page empty, otherwise the screen says `SONG NOT EMPTY: CLEAR IT`. When there is not enough room, it says how many more empty patterns are needed: `NEEDS 3 MORE EMPTY`. To hear another song, press [[HOME+SEQ]] on the `SONG` page: the rows go (`UNDO SONG`), the patterns stay. Clear them too if the next song needs the room.

## Undo {#data-undo}

| What happened | What to press |
| --- | --- |
| You cleared, pasted or randomised a pattern | [[HOME+SEQ]]; once more brings it back |
| You browsed presets and lost your sound | [[OCT-]] while the list is open, or [[HOME+SEQ]] |
| The pattern is past saving | [[HOME]] with [[EDIT]] twice: as last saved |
| You deleted a row of the song | [[HOME+SEQ]] on the `SONG` page |

Undo remembers one step and lasts until switch-off. It does not record turns of the knobs.

## A copy on the computer {#data-backup}

The FM-1's memory is reliable, but there is only one of it. The Companion page on the site saves the whole instrument to one archive: 16 patterns, 64 sounds, the song, the settings. The same page puts a backup back, whole or file by file.

Before a backup, stop playback and press [[SAVE]]: it copies what is saved, and changes not saved yet are not in it. Make one before every firmware update and after every good evening.

{{qr companion/ Companion: backup, presets, patterns}}
