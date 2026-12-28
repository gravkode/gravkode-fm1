# Settings: the GLO button {#settings}

Whatever concerns the whole instrument, and not a sound or a pattern, lives under [[GLO]]. There are nine pages, and most of them you will open once and forget.

| Page | What for | Where to read more |
| --- | --- | --- |
| `GLO` | Voices, how the keys feel, the metronome | below |
| `MIDI` | Channels, who plays incoming notes, clock | [MIDI](#midi) |
| `USB` | A reminder of what each channel carries | [Sound over USB](#usb-audio) |
| `BT` | Bluetooth MIDI | [Bluetooth](#bluetooth) |
| `BT AUDIO` | Sound to Bluetooth headphones | [Sound to headphones](#bt-audio) |
| `LINK` | Ableton Link | [Link](#link) |
| `SCREEN` | Colours, the sky, the show | below |
| `DEMOS` | The factory demos and songs | below |
| `DEBUG` | The processor's load | [The processor](#cpu) |

Each tap of [[GLO]] opens the next page, and after the ninth comes the first. There is a faster way: hold [[GLO]] and turn [[SELECT]]. On most pages [[K4]] turns them too. Come back to [[GLO]] later and it opens where you left it.

## GLO: voices, keys, metronome {#settings-glo}

**Voices.** The synth tracks share four voices. A new FM-1 gives one to each. For a chord on [[S3]], take voices from the others: select a track that is silent and turn `VOICES` down to `OFF`, then go back to [[S3]] and add. The top of the page shows how many each track has and how many are `FREE`. When there are none to take, the screen says `NO VOICE FREE`.

![S1 and S2 gave up their voices, S3 has three](screen:settings-voices)

::: example A chord of three notes
1. [[GLO]], the `GLO` page. Select [[S1]], [[K1]] left to `OFF`.
2. The same with [[S2]]. At the top: `FREE 2`.
3. Select [[S3]], [[K1]] right to `3`. Hold three keys: all of them sound.
:::

{{params GLO}}

**The keys.** `VELOCITY` `ON` listens to how hard you play. `OFF` gives every note 100, however you touch it. Good for an even bass line and for tired hands.

**The metronome.** `REC` clicks while you record; `COUNT` also counts a bar in first. The click never gets into a USB recording.

## SCREEN: colours and sky {#settings-screen}

{{params SCREEN}}

`THEME` has eleven palettes. `AMBER MONO` repaints the whole screen in shades of one amber, like an old terminal: the terricons, the icons and the track colours too. The other ten change only the two brightest colours: values, the selected track, the steps. Greys stay grey and [[REC]] stays red. The pictures in this book were taken in `TEAL`, where every track has its own colour.

`SKY` picks the sky over the mine. By day the sun flares on every kick and the clouds drift with the tempo. By night the stars twinkle on every hi-hat. It does nothing to the sound and quite a lot to the mood.

![AMBER MONO: the whole screen in amber](screen:theme-amber-mono "row")
![DAY: the sun flares on the kick](screen:home-day "row")
![NIGHT: how a new FM-1 comes](screen:home-night "row")

## The show {#settings-show}

![The show: each step adds a row of terricons](screen:show)

When the FM-1 plays and nobody touches it, the screen turns into a picture: each step draws a new row of terricons, and the old ones recede to the horizon. Their height follows what is sounding.

`SHOW` says how long to wait: 10 or 30 seconds, a minute, two, or never. Any button or knob brings the page back and does its own job at once, so no press is wasted. The keys play during the show as well. It stays away in step mode, while recording and on the `DEBUG` page.

The picture never takes time from the sound. When the processor is busy, the screen is drawn less often.

## DEMOS {#settings-demos}

![The demos and the patterns they will go into](screen:demos)

[[K2]] `PICK` chooses what to load: all the demos, as the page opens, or one factory song. [[K1]] `LOAD` puts it into empty patterns. It leaves your saved patterns alone, and what is already there is not added twice. [[K3]] `UPDATE` replaces old demos nobody has changed with the new ones.

If nothing is empty, the screen says so: `NO EMPTY PATTERN`, or for a song `NEEDS` and how many are missing. While playing it may ask you to stop: `STOP TO LOAD`. All about them is in [The demos and the factory songs](#data-demos).

::: warning HOME + SEQ will not help afterwards
Loading demos or a song uses the undo's memory. If you have just erased something and want it back, do that before you turn [[K1]].
:::

## What the FM-1 remembers {#settings-keep}

All these settings save themselves when the sequencer has been still for a few seconds, or at once with [[SAVE]]. One thing is not kept: the choice of one or two cores on `DEBUG` lasts until you switch off.

There is one more setting outside [[GLO]], the panel's calibration. If knobs or keys feel wrong, switch the FM-1 off and on again holding [[OCT-]] and [[OCT+]] together.
