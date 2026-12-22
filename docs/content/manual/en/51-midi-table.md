# MIDI tables {#midi-table}

For setting up a controller, a DAW or another instrument. How to use all this is told in the chapter [MIDI](#midi).

![Where the messages go](diagram:37-midi-routing)

## Ports {#mt-ports}

| Port | In | Out | SysEx |
| --- | --- | --- | --- |
| USB, `Terykons FM-1` | yes | yes | yes |
| Bluetooth, `Terykons` and four characters | yes | yes | no |
| MIDI IN jack, TRS, 31,250 baud | yes | none | no |

Bluetooth is off on a new FM-1. All inputs work at the same time.

## Channels {#mt-channels}

| Track | [[S1]] | [[S2]] | [[S3]] | [[S4]] | [[D1]] | [[D2]] | [[D3]] | [[D4]] |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| Channel on a new FM-1 | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 |

`CHANNEL` on the `MIDI` page changes each track's channel, 1 to 16 or `OFF`. With `IN` at `SELECTED`, any incoming channel plays the selected track. With `IN` at `CHANNELS`, a channel plays every track set to it, and a channel nobody has goes to the selected one.

## Messages {#mt-messages}

| Message | Bytes | Received | Sent |
| --- | --- | --- | --- |
| Note On, Note Off | 9n, 8n | Yes, with velocity. Recorded while recording | Keys, sequencer, arpeggio |
| Polyphonic Pressure | An | Opens that note's filter, up to 2 octaves, S1–S4 | Pressure on a held key |
| Control Change | Bn | The table below | No |
| Program Change | Cn | 0–15: pattern 1–16, on any channel | No |
| Channel Pressure | Dn | Opens the track's filter, up to 2 octaves, S1–S4 | No |
| Pitch Bend | En | ±2 semitones | No |
| SysEx | F0 | Service messages only, over USB | Answers to those only |
| Song Position | F2 | No | No |
| Clock | F8 | With `CLOCK` at `IN` or `IN+OUT` | With `CLOCK` at `OUT` or `IN+OUT`, 24 a quarter |
| Start | FA | The same | The same |
| Continue | FB | The same | No |
| Stop | FC | The same | The same |

A new FM-1 has `CLOCK` at `IN+OUT`. While Ableton Link leads the tempo, incoming MIDI clock is ignored.

## Control Change {#mt-cc}

{{cc}}

Values 0–127 are spread over a knob's 0–100: 0 gives 0, 64 gives 50, 127 gives 100. The numbers are fixed and cannot be reassigned on the FM-1. If your controller sends others, change them in the controller or in the DAW.

A message acts as a turn of the knob: the value stays and is saved with the sound. In a live recording, a CC for the selected track becomes a lock on the step playing.

## Delay {#mt-latency}

From a key going down to its sound takes 12–17 ms. The sequencer's notes leave by MIDI 6–17 ms ahead of the FM-1's own sound. If an outside synth runs ahead of the FM-1, delay it in the DAW by that much.

## Service SysEx {#mt-sysex}

For programmers. All of it is over USB only.

| Begins with | What for |
| --- | --- |
| `F0 7D 47 44` | The `DEBUG` page's figures, read only |
| `F0 7D 53 52` | What the screen says, as text: for people who cannot see it, and for tests |
| `F0 7D 4C 43` | Buttons, keys and knobs worked from a computer |
| `F0 7D 4C 57` | A Wi-Fi network from the page on the site |
| The updater's frames, commands 60–6F | Companion: patterns, sounds, the song and the settings as files |
