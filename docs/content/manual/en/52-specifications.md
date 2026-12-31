# Specifications {#specifications}

The figures come from the firmware's code and from measurements on a first-batch FM-1. What the project has not measured is not here: the size of the case, its weight, the battery's running time.

![Two cores share one block of sound](diagram:36-two-cores)

## The instrument {#spec-music}

| | |
| --- | --- |
| Tracks | 8: S1–S4 synths, D1–D4 drums |
| Voices | 4 for the synths together, 1 for each drum |
| Engines | 21 on the synth tracks |
| Drum models | 6: `KICK`, `SYN KICK`, `SNARE`, `SYN SNARE`, `HI-HAT`, `RING HAT` |
| Factory sounds | 195: 147 for the synths, 48 for the drums |
| Sounds of your own | 64 |
| Patterns | 16 |
| Steps | up to 64 a track, up to 4 notes a step |
| Locks | 512 a pattern, and 16 steps with a sound of their own |
| Step speed | 1/16, 1/8, 1/4, 1/2 |
| Microtiming | up to half a sixteenth either way |
| Swing | 50–75 %, each track's own |
| Tempo | 30–300 BPM |
| Song | 64 rows, repeats 1–32, mutes for each row |
| LIVE | 8 effects under the keys, 4 knobs for the whole mix, mutes and solos |
| Undo | 1 step, until switch-off |

## Audio {#spec-audio}

| | |
| --- | --- |
| Sample rate | 44.1 kHz (44,117.6 Hz at the codec, 0.04 % faster) |
| Processing | 32-bit floating point |
| Speaker and headphone output | 24-bit, stereo |
| Block | 256 frames, 5.8 ms |
| Precision of events in a block | 24 frames, 0.54 ms |
| Key to sound | 12–17 ms |
| Effect | one reverb with echo for the whole mix, a `SEND` on every track |
| Echo | up to 1.11 s |
| Master | saturation, `GLUE` compressor, equaliser, `GAIN` up to +12 dB, limiter |

## USB {#spec-usb}

| | |
| --- | --- |
| Name | `Terykons FM-1` |
| Speed | Full Speed, 12 Mbit/s |
| Audio to the computer | 10 channels, 16-bit, 44.1 kHz: the mix on 1–2, the tracks on 3–10 |
| Audio from the computer | 2 channels, 16-bit, 44.1 kHz, about 23 ms of delay |
| Recording level | fixed, 6 dB below the speaker with [[MASTER]] full |
| MIDI | in and out |
| Network | an adapter for Ableton Link by cable |
| Driver | none needed |

## Radio {#spec-radio}

| | |
| --- | --- |
| Bluetooth MIDI | Low Energy, one connection; the FM-1 waits for a computer or phone |
| Bluetooth audio | A2DP, SBC, 44.1 kHz, stereo; one pair of headphones or one speaker, 0.15–0.3 s late; four remembered |
| Wi-Fi | 2.4 GHz, for Ableton Link |
| Networks remembered | 4 |
| `OWN WI-FI` | up to 4 devices |
| Ableton Link | up to 8 session members seen by the FM-1 |

## Hardware {#spec-hardware}

| | |
| --- | --- |
| Processor | JieLi AC79, 2 cores, 360 MHz (396 if you choose) |
| Flash memory | 1 MB |
| Screen | 240 × 240 |
| Keys | 27 with velocity and pressure, F3–G5 |
| Knobs | 7 endless encoders, 1 potentiometer |
| Buttons | 14 |
| Sockets | USB, MIDI IN (TRS), headphones |
| Built in | speaker, battery |

## Known limits {#spec-limits}

::: limits What Terykons does not do
- It does not play or record samples, and it has no microphone or memory card.
- It does not give tracks different effects: there is one, and only `SEND` differs.
- It does not put the effect on the separate USB channels: the mix on 1–2 has it, the tracks on 3–10 are without it, in mono and without pan.
- It does not work at 48 kHz.
- It does not send knob moves over MIDI, nor let you reassign CC numbers.
- It does not take USB devices: to a computer it is a device itself.
- It carries no audio over Wi-Fi, and takes none in over Bluetooth.
- It does not join 5 GHz networks.
- It does not promise every voice at the heaviest settings: when the processor falls behind, the tail of a released note fades early, or the oldest note if there is no tail.
- It does not empty a place with a sound of yours: you can only replace it.
:::

Not yet tried on real hardware: newer FM-1s with the UC25HQ80 chip, USB audio on Windows and Linux, Bluetooth MIDI with Windows and Android, Bluetooth sound with anything but Redmi Buds 6 Active.
