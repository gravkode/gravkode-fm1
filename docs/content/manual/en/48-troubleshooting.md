# When something is wrong {#troubleshooting}

It is nearly always one of three things: another track is selected, step mode is on, or something stands at zero. Check those first, then look for your case below.

![What the screen says when all is well, and when it is not: the DEBUG page](screen:debug)

## Sound {#trouble-sound}

| What happens | Why, and what to do |
| --- | --- |
| Silence everywhere | [[MASTER]] is at zero. Or something is in the headphone jack: a plug mutes the speaker |
| One track is silent | Muted, or another one is soloed: [[SEL]], look at the track's column. `VOL` at 0. `VOICES` at `OFF`: [[GLO]], [[K1]] |
| A chord gives one note | The track has one voice. [[GLO]], [[K1]] `VOICES`: 2, 3 or 4. The four synths share four voices |
| Notes cut each other off | The voices have run out: a new note takes one that has been let go, or else the oldest. Shorten `RELEASE` or give the track more voices |
| The sound goes on after you let go | It is the tail: `TIME` in `HALL` or `FEEDBACK` in `ECHO`. Or a long `RELEASE` |
| The effect is not heard | The effect's `AMOUNT` is at 0, or the track's `SEND` is |
| The keys play no notes | Steps are on, [[SEQ]] is lit or blinking. Press [[HOME]]. On `TEMPO` the keys tap the tempo, on the mixer they mute tracks |
| Only the black keys are silent | A scale is on, and it is all on the white ones. [[ARP]], the `KEYS` tab, [[K2]] left to `SCALE OFF` |
| The tune is an octave off | [[OCT-]] and [[OCT+]] keep their shift. Look at `OCT` at the foot of the screen. Set it on HOME, or on any page with [[EDIT]] held |
| Crackle, with `SH` or `XR` at the foot | The processor cannot keep up. Fewer voices, a lighter engine, the effect off. More in chapter 45 |
| `PK 96%` at the foot | One block of sound was heavy. By itself it spoils nothing |
| The mix sounds rough | Many loud tracks at once push into the limiter. Lower every `VOL` by the same amount |

## Patterns and the song {#trouble-patterns}

| What happens | Why, and what to do |
| --- | --- |
| The sequencer stands still | `CLOCK` takes someone else's clock, and that one leads: start from there, or choose `OUT` or `OFF` on the `MIDI` page. With Link, the start waits for the session's bar |
| Steps are there but do not sound | They are past `LENGTH`: the grid shows such steps as dots. Or the step has a condition |
| One track drifts from the rest | Its `SPEED` or `LENGTH` is different: the `TEMPO` page |
| The pattern does not change at once | While playing it waits for the longest track to finish |
| One pattern sounds unlike the others | A square by its number: it has its own `SOUND`, `MIXER`, `EFFECT` or `TEMPO`. The `PATTERN` page, that knob left |
| I changed a sound and it changed everywhere | That is how it is meant to be: the sound is shared. If you want one apart, set `SOUND` to `OWN` |
| `SONG NOT EMPTY: CLEAR IT` on `DEMOS` | A factory song does not go over yours. Save yours with the Companion page, open `SONG` and hold [[OCT-]] for a second |
| No room for a factory song | `NEEDS` says how many more empty patterns it wants. Clear those you do not need: [[HOME+REC]] |
| I want to start from nothing | [[HOME]], and [[REC]] held for a second: the steps, the sounds and the mixer of this pattern as on a new FM-1. One track: [[SEQ]] with [[REC]] held |
| `DEMOS NOT HERE: INSTALL AGAIN` | The update was cut off at its very end, before the factory music was written. Everything else works. Install the same version once more |
| `SOUNDS NOT HERE: INSTALL AGAIN` when switching on | The same, but the factory sounds, the pictures on [[HOME]], the banks of `6-OP FM` or the words of `SPEECH` are missing. Install the same version once more |
| The demos sound as in the old version | An update does not change them by itself. `DEMOS`, [[K3]], with the sequencer stopped |
| The chain is gone | One pattern picked by hand ends it |
| Cleared by mistake | [[HOME+SEQ]] at once, before the next change |

## Saving {#trouble-saving}

| What happens | Why, and what to do |
| --- | --- |
| The pattern was not saved | It is written by [[SAVE]], or when you go to another pattern |
| `STOP TO SAVE` | No room while playing. Stop and press [[SAVE]] again |
| `PRESET QUEUED` | The sound is waiting for silence. Do not switch off until you see `PRESET SAVED` |
| [[SAVE]] leaves nothing after switch-off, the colours are pale | A newer FM-1 with a version of Terykons older than 0.44.1. [Install the current one](#install) |

## Computer, MIDI, network {#trouble-computer}

| What happens | Why, and what to do |
| --- | --- |
| The installer does not see the FM-1 | A data cable, Chrome or Edge, other programs with MIDI closed. The rest is in [Installing](#install-trouble) |
| A Mac shows the port under an old name | macOS remembers the first name it saw. Unplug the FM-1, open Audio MIDI Setup, Window, MIDI Studio, delete the grey device and plug it in again |
| The DAW complains of the sample rate | The FM-1 works at 44.1 kHz. Set 44100 in the project and on the output device |
| On a Mac the recorded mix is torn, the tracks are clean | The program's Mic Mode has to be Standard: Voice Isolation takes a synth for noise. See [Audio over USB](#usb-mac) |
| Everything is heard twice | You hear both the FM-1 and the DAW's monitoring. Turn one of them off |
| [[MASTER]] does not change the recording level | As it should be: the computer gets a fixed level |
| Notes land on the wrong track | `IN` at `SELECTED` plays the selected track. To spread them by channel, choose `CHANNELS` |
| Bluetooth: the FM-1 is not in the list | Look among the MIDI devices of your music program, not the system's. The FM-1 takes one connection. See [Bluetooth](#bluetooth-trouble) |
| Link: `ALONE` or `CONNECTING` | Nobody answers. Give the cable 20 seconds. In Live turn on Link and Start Stop Sync, check the firewall. Over Wi-Fi you need the same network, on 2.4 GHz |

## Hardware {#trouble-hardware}

| What happens | Why, and what to do |
| --- | --- |
| Knobs or keys read wrong | Switch the FM-1 off. Hold [[OCT-]] and [[OCT+]] and switch it on: the panel's calibration opens |
| `TERYKONS SAFE MODE` | The firmware failed to start twice. [Install it again](#install-trouble) |
| The FM-1 froze or restarted by itself | Do not switch it off. The installer's page can [read the crash report](#install-crash) |

## Frequent questions {#faq}

**Can I go back to the stock firmware?** Yes, from the same page in the browser: [Back to the stock firmware](#install-stock).

**Do I need a computer to play?** No. You need it to install, to back up and to record.

**Does Terykons play samples?** No. Every sound, the drums included, is computed as you hear it. You cannot load a WAV of your own.

**How many notes sound at once?** Four voices for S1–S4 together and one for each drum, eight in all. The `CHORDS` engine takes a whole chord with one voice, and `CHIPTUNE` can play an arpeggio.

**Can I plug a USB keyboard into the FM-1?** Not directly. Use the MIDI IN jack, or go through a computer.

**Is there a MIDI output jack?** No. Notes and clock leave over USB and Bluetooth.

**Do Bluetooth headphones work?** Yes, for listening: the sound comes 0.15 to 0.3 s late. Open `BT AUDIO` under [[GLO]]: [Sound to headphones](#bt-audio).

**The FM-1 plays, but its speaker is silent.** See whether `BT AUDIO` is `ON`. While the sound goes to Bluetooth, the speaker and the headphone jack are silent.

**Why is there one effect for all tracks?** Reverb and echo cost a lot of processor and memory. `SEND` gives each track its own share of the space, and a pattern can have an `EFFECT` of its own.

**Can I have more than 16 patterns?** Not in the FM-1's memory. Save the others to files with the Companion page and bring them back when you need them.

**What does it cost?** Nothing. The firmware is open, under GPL-3.0: [Licences and thanks](#licences).
