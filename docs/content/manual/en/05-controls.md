# Buttons and knobs {#controls}

The panel has 14 buttons, eight knobs and 27 keys, and there are more than three hundred parameters. Three rules make that fit. Learn them, and you will guess most combinations by yourself.

![The whole panel](panel:overview)

## Three rules {#controls-rules}

**1. A button opens a page, the knobs change what the page says.** Tabs at the top of the screen, four values at the bottom: from left to right [[K1]] to [[K4]]. The same button again turns to the next page. [[OCT+]] and [[OCT-]] turn them too, forwards and back.

**2. A button held changes what the others do.** While you hold [[HOME]], the white keys are patterns. While you hold [[SEQ]], they are the track's length. Let go, and everything is as before.

**3. It is all about the selected track.** [[SELECT]] picks it, and its name stands large at the top left of every page: `S2`.

One more small kindness. If you pressed or turned something while holding [[HOME]], [[SEQ]] or [[EDIT]], letting that button go does nothing more. [[SEL]], [[GLO]] and [[ARP]] do the same when you press another button meanwhile. So hold, turn and let go without worry: the page will not jump.

## The twelve buttons {#controls-buttons}

![The page buttons and the transport](panel:buttons)

| Button | Press | Hold |
| --- | --- | --- |
| [[HOME]] | HOME, `TEMPO`, `PATTERN`, `SONG` | The white keys pick a pattern. Copy, clear, undo |
| [[SEL]] | The mixer: `MIXER`, `PAN`, `FILTER`, `SIDECHAIN`, `SC TIME` | A fill for as long as you hold it (only while playing) |
| [[EDIT]] | The track's sound pages, 6 to 18 of them depending on the engine | Clears a step's locks, jumps through pages, shows microtiming and condition |
| [[ENV]] | The envelope: `ENV`, `ENV 2` | |
| [[LFO]] | `MOD`: the LFO, slow movement of a parameter | |
| [[ARP]] | `ARP`, `ARP 2`, `RANDOM`, `EUCLID`, `KEYS` | With [[SELECT]] jumps through its pages |
| [[FX]] | `HALL`, `TAPE`, `ECHO`, `MASTER`, `GLUE`, `EQ` | [LIVE](#live) for as long as you hold it. With [[SELECT]] jumps through its pages |
| [[GLO]] | Settings, nine pages | With [[SELECT]] jumps through its pages |
| [[SEQ]] | Steps: the grid, then one track, then out | Length, copying and clearing a track, one lock for all steps |
| [[SAVE]] | Saves everything | 64 places for sounds |
| [[PLAY]] | Start and stop | |
| [[REC]] | Records: step by step when stopped, live when playing | In a live recording, locks the knobs |

The buttons remember where you were. [[EDIT]], [[FX]], [[ENV]], [[ARP]] and [[GLO]] open the page of theirs you saw last. [[HOME]] always takes you home, from anywhere.

![Which page is where](diagram:34-page-map)

### What the lights say {#controls-lights}

- A button is lit while one of its pages is open.
- [[SEQ]] is lit on the grid and blinks when the steps are on but another page is open. The keys then set steps and play no notes.
- [[FX]] and [[ARP]] glow at half light while the effect, or the selected track's arpeggiator, is working.
- [[SAVE]] is lit while something is not saved.
- [[PLAY]] is green on every beat, longer on the first of the bar. While recording it is red.
- [[REC]] blinks on the beat in a live recording and steadily in a step recording.

## Eight knobs {#controls-knobs}

![The page's knobs, and the choice of track, sound and engine](panel:encoders)

[[K1]] to [[K4]] are endless. A knob does not know where it "stands", so no value ever jumps. Turn slowly and the steps are fine. Spin it and it runs through the whole range. Switches such as `THEME` or `SOURCE` always go one at a time.

- [[SELECT]] picks the track. As you turn, the track's card fills the screen: all eight in a row, the chosen one large, with its engine, sound, voices and steps. It stops at the ends: all the way left is always [[S1]].
- [[PRESET]] opens the list of sounds, sorted by kind. While it is open, [[OCT-]] and [[OCT+]] go to another kind, and [[HOME+SEQ]] brings back the sound you had before. [[EDIT+PRESET]] goes straight to the next kind.
- [[ALGORITHM]] changes the engine. There are 21 on [[S1]]–[[S4]] and six drum models on [[D1]]–[[D4]].
- [[MASTER]] sets the speaker and the headphones. The sound that goes to a computer over USB does not depend on it.

::: note Getting an engine's knobs back
Turn [[ALGORITHM]] one click away and back: the engine returns with its knobs as you left them. The list of presets works differently: the first sound of each engine, `INIT`, sets the engine's factory values.
:::

## The keys {#controls-keys}

![White and black keys and their notes](panel:keyboard)

In no special mode the keys play the selected track. The first white key is F3 in the middle octave. On HOME [[OCT-]] and [[OCT+]] shift them by up to two octaves either way. On a page with tabs those two turn the pages, so hold [[EDIT]] and press them: the octave changes and the page stays. Leaning on a key already down opens a synth's filter.

With a `SCALE` on, a synth's white keys go up that scale and the black ones are silent. Where to choose it: [the `KEYS` page](#arp-keys).

In the other modes the white keys count to sixteen, and the first eight black keys are always the tracks: S1–S4, D1–D4.

| Where you are | White keys | Black keys |
| --- | --- | --- |
| Ordinary pages | Notes | Notes |
| Steps on | Steps 1–16 of the page | Pick the track |
| Holding [[HOME]] | Patterns 1–16 | |
| Holding [[SEQ]] | The track's length | |
| Mixer | 1–8 mute | 1–8 solo |
| `TEMPO` | Tap the tempo | Tap the tempo |
| `SONG` | A pattern for the row | Mute a track in the row |
| `LIVE` | 1–8 mute, 9–16 an effect while held | 1–8 solo |
| Holding [[SAVE]] | A place for the sound | |

## Steps on top of any page {#controls-step-mode}

Step mode is a layer of its own. Turn it on with [[SEQ]], go to a page of the sound, and the keys will still set steps. That is how locks are made: one hand holds a step, the other turns a knob.

There are two ways out. [[HOME]] always turns the steps off. [[SEQ]] goes round: the grid, one track, and out to the page you came from.

## The screen {#controls-screen}

![A sound page: tabs, a drawing, four knobs, a hint](screen:filter)

At the top: the selected track, large, its engine, the tempo, the pattern's number, playing or stopped, the battery. A small square by the pattern's number means that it has something of its own: sound, mix, effect or tempo.

The track's name stands on a filled shape: a square for a synth, a disc for a drum. When only the outline is left, the track is silent: it is muted, or another one is soloed.

![SELECT turned: the card of S2](screen:tracks)

Then the tabs of this button's pages. The drawing in the middle shows the real values: the shape of the envelope, the filter's curve, the LFO moving. Under it are the four knobs with their names and values.

At the bottom: the octave, the preset, the [[MASTER]] knob's level as `VOL`, the processor's load as `CPU`. When something changes, a word appears there for a moment: `STEP ON`, `LOCK CUTOFF 1.8K`, `SAVED`. Those are the words this book quotes in its examples.

## Forgotten? Hold it {#controls-hints}

![The hint you get by holding SEQ](screen:hint-seq)

Hold [[HOME]], [[SEQ]] or [[EDIT]] for about half a second. The screen shows what they do together with other buttons. [[HOME]] and [[SEQ]] then still act as an ordinary press, [[EDIT]] does nothing.

All combinations, by subject, are in the [reference](#shortcuts).
