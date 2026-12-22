# Terykons 1.6.1: the audio and control paths as the code has them

Read from the source at commit 21cec54 and checked in the simulator where the code alone did not settle it. The same blocks and arrows are in `docs/data/diagrams.json`, made from one list with this file, so a drawing made from it shows what is written here. Paths are from the root of the repository; `base/` is the platform submodule.

Words used: a **block** is 256 frames (5.8 ms), a **chunk** 24 samples (0.54 ms), a **span** the part of a block between two sequencer events. "Measured" means in the simulator; nothing here was measured on an FM-1.

## Contents

- [Numbers](#numbers)
- [What was measured](#what-was-measured)
- [Things that look like faults](#things-that-look-like-faults)
- [1. Whole architecture](#d1)
- [2. Full signal flow](#d2)
- [3. Synth track, S1 to S4](#d3)
- [4. Drum track, D1 to D4](#d4)
- [5. Voice allocation](#d5)
- [6. Envelope routing](#d6)
- [7. LFO and modulation](#d7)
- [8. Synth filter](#d8)
- [9. CHARACTER, SUB, DRIFT, UNISON, WIDTH: where each acts](#d9)
- [10. Mixer](#d10)
- [11. SEND and RETURN](#d11)
- [12. Sidechain compressor](#d12)
- [13. HALL, TAPE, ECHO](#d13)
- [14. MASTER saturation (FX, MASTER page)](#d14)
- [15. GLUE compressor](#d15)
- [16. EQ](#d16)
- [17. Master chain](#d17)
- [18. USB audio](#d18)
- [19. Sequencer to voices and MIDI out](#d19)
- [20. Step evaluation: SPEED, COND, MICRO, RATCHET](#d20)
- [21. Parameter locks and step sounds](#d21)
- [22. The two cores](#d22)
- [23. MIDI routing](#d23)
- [24. Bluetooth MIDI](#d24)
- [25. Ableton Link](#d25)
- [26. FM-1 with a DAW](#d26)

## Numbers

| What | Value | From |
| --- | --- | --- |
| Audio sample rate | 44,117.647 Hz: 24 MHz / 544. The code computes as if it were 44,100 Hz, so pitch is 0.7 cent and tempo 0.04 % high on the FM-1. | derived from base/bsp/boards/fm1/fm1_audio.h:54, base/bsp/boards/fm1/fm1_audio.h:55 |
| Sample format | Signed 24-bit to the codec, stereo; 32-bit float inside; 16-bit on USB and in the lines of ECHO, HALL and WIDTH. | base/bsp/boards/fm1/fm1_audio.h:5, base/bsp/boards/fm1/fm1_audio.h:57, terykons/dsp/grav_engine.c:1629, terykons/dsp/grav_engine.c:1048, terykons/dsp/grav_fx.cpp:45, terykons/dsp/grav_engine.c:146 |
| Block | 256 frames, 5.80 ms. | terykons/app.h:40 |
| Chunk and event grid | 24 samples, 0.54 ms. The engines run 12 at a time. | terykons/dsp/grav_engine.c:18, terykons/seq/seq.c:5, terykons/dsp/grav_plaits.cpp:150 |
| Key or MIDI in to the DAC | 11.6 to 17.4 ms: the wait for the next block (0 to 5.8 ms), then two blocks. Add the codec; for a key, the scan and the turn of the main loop; for USB MIDI, up to 0.5 ms of polling. | derived from base/device/main_fm1.c:203, terykons/app/render.c:270, base/device/main_fm1.c:337; not measured here |
| A sequencer step to the DAC | Two blocks after its place in the block (11.6 ms), exact to 0.54 ms. | derived from base/device/main_fm1.c:214, terykons/app/render.c:311 |
| MIDI out against own sound | 6 to 17 ms ahead, up to 5.8 ms of jitter. | derived from base/device/main_fm1.c:363 |
| USB audio, FM-1 to computer | A block is on the cable about 10 ms after its render began, about 1.5 ms before the same block is at the DAC. The buffer of the computer comes on top. | derived from base/bsp/chip/usb.c:2916 |
| USB audio, computer to FM-1 | About 23 ms: a ring of 11.6 ms and the two blocks. | derived from base/bsp/chip/usb.c:565, base/device/main_fm1.c:214 |
| Voices | 8: four synth voices for S1 to S4 together, one for each drum track. | terykons/synth/synth.h:7, terykons/synth/synth.h:11 |
| ECHO | 96 KiB, 1.11 s at most; a longer TIME is halved until it fits. | terykons/dsp/grav_fx.cpp:40, terykons/dsp/grav_fx.cpp:187; halving measured |
| HALL | 43,264 bytes (21,632 samples of 16 bits). | terykons/dsp/grav_reverb.h:46 |
| WIDTH | 4 lines of 512 samples, 16-bit: 4 KiB. | terykons/dsp/grav_engine.c:146 |
| Headroom | Float throughout, so nothing clips between the voice and the limiter. A full-velocity voice is set to 0.25 of full scale (-12 dB) before VOL, times the level of its engine (a kick peaked at -7 dB, measured); the limiter bends from -6 dB and never reaches full scale. Two loud voices reach it. USB is 6 dB lower into the same curve, so it bends only from a mix at full scale. | terykons/dsp/grav_engine.c:10, terykons/dsp/grav_engine.c:12, terykons/dsp/grav_engine.c:1253 |
| Where sound can clip or fold | 1. CHARACTER DRIVE and MASTER DRIVE, on purpose. 2. The lines of ECHO and WIDTH, at 2.0 (6 dB over full scale). 3. The metronome sum, clamped (terykons/app/render.c:149). 4. The computer's audio added after the limiter, not clamped (base/bsp/chip/usb.c:4053). | terykons/dsp/grav_fx.cpp:143, terykons/dsp/grav_engine.c:170 |
| Overload | A voice is faded out in 2.9 ms. A block that comes too late is not put in at all: the DMA plays the old half again, whole (a crackle). | terykons/dsp/grav_engine.c:14, base/device/audio_commit.c:18, base/device/main_fm1.c:239 |

## What was measured

In the simulator (release 1.6.1), recording its ten USB channels (`usbwav`) and its main output (`wav`).

| Claim | How | Result |
| --- | --- | --- |
| Order: saturation, GLUE, EQ | USB recordings of the same chord with DRIVE; DRIVE + EQ HIGH -12; GLUE; GLUE + EQ. The shelf of the EQ applied to the first and third by a separate program gives the second and fourth. | -69 dB and -72 dB difference (16-bit noise) |
| Order: GLUE after saturation | The ratio of DRIVE + GLUE to DRIVE is a slow gain, under 0.1 of change inside 24 samples. | confirmed |
| Order: DJ filter last | The low-pass applied by hand to the GLUE recording gives GLUE + DJ. | -67 dB difference; the stem unchanged |
| MASTER and USB | USB 1-2 and the stems at MASTER 4096 and 1000. | identical samples; main output -24.5 dB |
| USB level | USB 1-2 against the main output at MASTER full. | -6.02 dB |
| SEND | Mix with SEND 0 against the dry sound; echoes at SEND 50 against 100. | identical; -6.04 dB |
| ECHO is mono | Left and right of the wet sound, ECHO alone. | identical; HALL: different |
| ECHO TIME halving | 1/2 at 100 BPM. | first echo after 0.60 s, not 1.20 s |
| Sidechain | S1 ducked by D1: gain of the S1 stem over time; then VOL of D1 at 0. | -15.6 dB at most; nothing |
| MUTE | S1 muted: a key and a MIDI note; then a key with the arpeggiator of S1 on. | both sound; silent through the arpeggiator |
| Metronome | Recording with an empty pattern. | on the main output, silent on USB |
| MIDI thru | A note in over USB. | not sent out |
| Sum with the computer | MASTER full, chord, a near full-scale square wave from the computer. | +1.4 dB over full scale |
| VOICES | S1 holds a note; S2 goes from 1 voice to 0, S3 from 1 to 2; then S1 itself from 1 to 2. | the S1 note stays through the first two, and ends with the third |

## Things that look like faults

- **The computer's audio is added after the limiter and not clamped** (base/bsp/chip/usb.c:4053), (base/device/main_fm1.c:143). With a loud mix, MASTER near full and loud playback the sum passes 24 bits (+1.4 dB measured in the simulator). The I2S takes the low 24 bits (base/bsp/boards/fm1/fm1_audio.h:5), so on the FM-1 it may wrap round into a loud crackle. Not confirmed on the hardware.
- **The first MIDI note after a step sound may use the old UNISON.** A key resets its track's UNISON once the step sound is let go (terykons/app/render.c:238); a MIDI note in does the same letting go (terykons/app/midi.c:236) but not that reset. Small; from the code only.
- **The LFO moves in steps** of up to 5.8 ms (terykons/app/render.c:409). A fast LFO on PITCH or CUTOFF is a staircase of about 172 steps a second.
- **MIDI clock out has up to 5.8 ms of jitter**, as it leaves a block at a time (base/device/main_fm1.c:363).
- **The meters read before the sidechain** (terykons/dsp/grav_engine.c:858), (terykons/dsp/grav_engine.c:1615): a ducked track does not show it.
- **Two names for one knob:** MIX on the MASTER page (terykons/app/voices.c:174), BLEND in the MAP of LIVE (terykons/app/live_controls.c:7).
- **A comment is wrong:** GLUE's ratio is said to reach 4:1 (terykons/dsp/bus.inc:12); it reaches 3:1 (terykons/dsp/bus.inc:56). Another, that ACID's headroom is 0.8 (terykons/dsp/grav_engine.c:234), where the code has 1.0 (terykons/dsp/grav_engine.c:239).
- **A leftover setting:** `usb_audio` (terykons/app/state.c:116) is saved with the settings and used by nothing.

<a id="d1"></a>

## 1. Whole architecture

Diagram `architecture`. What runs where and what each part hands to the next. The sound is made in the audio interrupt of the first core, 256 frames at a time; the keys, the knobs, the screen, the saved data and the network run in the main loop.

| # | Block | Kind | Mono or stereo | Parameters | What it does | Code |
| --- | --- | --- | --- | --- | --- | --- |
| 1 | Keys, buttons, knobs, encoders | input | - | - | Scanned at 10 kHz by TIMER5; the main loop turns the scan into presses, velocity and pressure. | base/device/main_fm1.c:295, terykons/app/knobs.c:458, terykons/app/knobs.c:469 |
| 2 | Main loop: pages, screen, recording | process | - | - | Draws the 240x240 screen, turns knobs into values, arms the next pattern or song row. | terykons/app/knobs.c:492, terykons/app/frame.c:17, terykons/app/frame.c:47 |
| 3 | Flash: settings, patterns, sounds, song, LINK record | storage | - | - | Written from the main loop only. | terykons/app/buttons.c:224, terykons/app/own.c:377, terykons/app/song.c:459, terykons/app/link.c:97 |
| 4 | Key event queue, 32 entries | process | - | - | Carries the keys from the main loop to the audio interrupt. Full: every note is let go. | terykons/synth/event_queue.h:4, terykons/app/render.c:230 |
| 5 | Sequencer and arpeggiators | process | - | - | Runs inside the audio interrupt; its events fall on a grid of 24 samples. | terykons/app/render.c:285, terykons/seq/seq.c:1319 |
| 6 | 8 voices: 4 synth, 4 drum | source | mono | - | - | terykons/synth/synth.h:7, terykons/synth/synth.h:11 |
| 7 | Mixer, effect, master bus | mixer | stereo | - | - | terykons/dsp/grav_engine.c:1076 |
| 8 | Second core | core | - | - | Renders part of the voices, runs the effect a chunk behind them, then resamples for USB audio. | terykons/dsp/grav_engine.c:1171, base/device/cpu2.c:35, base/device/plat_fm1.c:509 |
| 9 | MASTER and soft limiter | process | stereo | MASTER | - | terykons/dsp/grav_engine.c:1626 |
| 10 | I2S codec: speaker, headphones | output | stereo | - | 24-bit, 44,117.6 Hz. | base/bsp/boards/fm1/fm1_audio.h:54, base/device/main_fm1.c:203 |
| 11 | USB: audio, MIDI, network adapter | transport | - | - | - | base/bsp/chip/usb.c:1060, base/bsp/chip/usb.c:1033, terykons/app/link.c:140 |
| 12 | TRS MIDI jack (in only) | input | - | - | - | base/device/midi_uart.c:34, base/include/plat.h:120 |
| 13 | Bluetooth MIDI | transport | - | BLUETOOTH | Off until GLO, BT turns it on. | terykons/app/ble.c:25, base/device/radio.c:465 |
| 14 | Wi-Fi: router or own access point | transport | - | OVER | For Ableton Link only. | terykons/app/link.c:144 |
| 15 | Ableton Link | clock | - | LINK, OVER | - | terykons/app/link.c:278, terykons/app/link.c:372 |

| From | To | Signal | What | Code |
| --- | --- | --- | --- | --- |
| Keys, buttons, knobs, encoders | Main loop: pages, screen, recording | control | keys, knobs | terykons/app/knobs.c:458 |
| Main loop: pages, screen, recording | Key event queue, 32 entries | control | note on, note off, VOICES | terykons/app/keys.c:489, terykons/app/text.c:228 |
| Key event queue, 32 entries | 8 voices: 4 synth, 4 drum | control | notes | terykons/app/render.c:239 |
| Main loop: pages, screen, recording | Sequencer and arpeggiators | control | steps, tempo, next pattern | terykons/app/song.c:35 |
| Main loop: pages, screen, recording | Mixer, effect, master bus | control | knob values | terykons/app/render.c:391, terykons/app/render.c:184 |
| Sequencer and arpeggiators | 8 voices: 4 synth, 4 drum | control | notes, locks | terykons/app/render.c:44, terykons/app/render.c:68 |
| 8 voices: 4 synth, 4 drum | Mixer, effect, master bus | audio, mono | one row per voice | terykons/dsp/grav_engine.c:1097 |
| Mixer, effect, master bus | MASTER and soft limiter | audio, stereo | - | terykons/dsp/grav_engine.c:1629 |
| MASTER and soft limiter | I2S codec: speaker, headphones | audio, stereo | 24-bit | base/device/main_fm1.c:136, base/device/main_fm1.c:214 |
| Mixer, effect, master bus | USB: audio, MIDI, network adapter | audio, 10 mono | 10 channels, 16-bit | terykons/dsp/grav_engine.c:1165, base/device/plat_fm1.c:509 |
| USB: audio, MIDI, network adapter | I2S codec: speaker, headphones | audio, stereo | the computer's sound, at MASTER, added after the limiter | base/device/uac_mix.h:51, base/bsp/chip/usb.c:4053 |
| USB: audio, MIDI, network adapter | Sequencer and arpeggiators | midi | MIDI in: notes, clock | terykons/app/midi.c:223 |
| TRS MIDI jack (in only) | Sequencer and arpeggiators | midi | MIDI in | base/device/plat_fm1.c:598 |
| Bluetooth MIDI | Sequencer and arpeggiators | midi | MIDI in | base/device/plat_fm1.c:602 |
| USB: audio, MIDI, network adapter | 8 voices: 4 synth, 4 drum | midi | notes in | terykons/app/midi.c:239 |
| TRS MIDI jack (in only) | 8 voices: 4 synth, 4 drum | midi | notes in | terykons/app/midi.c:239 |
| Bluetooth MIDI | 8 voices: 4 synth, 4 drum | midi | notes in | terykons/app/midi.c:239 |
| Sequencer and arpeggiators | USB: audio, MIDI, network adapter | midi | notes, clock, start, stop | terykons/app/render.c:53, terykons/app/render.c:107 |
| Sequencer and arpeggiators | Bluetooth MIDI | midi | the same | terykons/app/state.c:54, base/device/plat_fm1.c:629 |
| Main loop: pages, screen, recording | USB: audio, MIDI, network adapter | midi | the keys' notes and pressure | terykons/app/keys.c:495, terykons/app/keys.c:551 |
| Main loop: pages, screen, recording | Bluetooth MIDI | midi | the same | terykons/app/keys.c:495 |
| Ableton Link | Sequencer and arpeggiators | clock | tempo, beat, start, stop | terykons/app/link.c:372 |
| USB: audio, MIDI, network adapter | Ableton Link | network | network adapter | terykons/app/link.c:155 |
| Wi-Fi: router or own access point | Ableton Link | network | - | terykons/app/link.c:156 |
| Ableton Link | USB: audio, MIDI, network adapter | network | - | terykons/app/link.c:155 |
| Ableton Link | Wi-Fi: router or own access point | network | - | terykons/app/link.c:156 |
| Main loop: pages, screen, recording | Flash: settings, patterns, sounds, song, LINK record | storage | save | terykons/app/buttons.c:224 |
| Flash: settings, patterns, sounds, song, LINK record | Main loop: pages, screen, recording | storage | load | terykons/app/settings.c:478 |
| 8 voices: 4 synth, 4 drum | Second core | control | part of the voices | terykons/dsp/grav_engine.c:1577 |
| Mixer, effect, master bus | Second core | control | the effect, while it runs | terykons/dsp/grav_engine.c:1591 |

- The metronome click is made in the audio interrupt and added after MASTER and the limiter (terykons/app/render.c:354). It is not a block here; see master_chain.
- There is no MIDI out jack (base/include/plat.h:120) and no MIDI thru: nothing received is sent on (measured: a note sent in over USB does not come back out).

<a id="d2"></a>

## 2. Full signal flow

Diagram `signal_flow`. Every audio block from a voice to the outputs, in the order the code runs them. A chunk is 24 samples (0.54 ms).

| # | Block | Kind | Mono or stereo | Parameters | What it does | Code |
| --- | --- | --- | --- | --- | --- | --- |
| 1 | Plaits engine or drum model | source | mono | - | 12 samples at a time, through a FIFO (up to 11 samples late). | terykons/dsp/grav_engine.c:919 |
| 2 | SUB | source | mono | LEVEL, WAVE, OCTAVE | Synth tracks only. Added to the engine. | terykons/dsp/grav_engine.c:669 |
| 3 | CHARACTER DRIVE | process | mono | DRIVE, TYPE | Synth tracks only. Runs at twice the sample rate. | terykons/dsp/grav_engine.c:685, terykons/dsp/grav_engine.c:746 |
| 4 | Fixed tone correction | process | mono | - | No knob: a low shelf for kicks and low notes of some engines, a softer top for FM. | terykons/dsp/grav_engine.c:822, terykons/dsp/grav_engine.c:103 |
| 5 | FILTER | process | mono | CUTOFF, RESONANCE, TYPE, ENV AMT, KEY TRACK, VEL | Synth tracks only; not run while it is fully open. | terykons/dsp/grav_engine.c:823 |
| 6 | ENV x velocity x VOL | process | mono | ATTACK, DECAY, SUSTAIN, RELEASE, CURVE, RANGE, VOL | Drums: velocity and VOL only. | terykons/dsp/grav_engine.c:826 |
| 7 | Mixer FILTER | process | mono | FILTER, RESONANCE | - | terykons/dsp/grav_engine.c:844 |
| 8 | SIDECHAIN | process | mono | SOURCE, DEPTH, THRESH, ATTACK, RELEASE, RATIO | - | terykons/dsp/grav_engine.c:1082 |
| 9 | PAN, SPREAD | mixer | mono to stereo | PAN, SPREAD | - | terykons/dsp/grav_engine.c:1099 |
| 10 | WIDTH | process | stereo | WIDTH | Synth tracks only. | terykons/dsp/grav_engine.c:1111 |
| 11 | SEND | mixer | mono | SEND | The sum of what every track sends. | terykons/dsp/grav_engine.c:1099, terykons/dsp/grav_engine.c:1127 |
| 12 | ECHO, then HALL | process | mono to stereo | HALL, TAPE and ECHO pages | The echoes are equal on both sides; the hall is stereo. | terykons/dsp/grav_engine.c:1114, terykons/dsp/grav_engine.c:1136 |
| 13 | Dry + effect | mixer | stereo | - | - | terykons/dsp/grav_engine.c:1115, terykons/dsp/grav_engine.c:1137 |
| 14 | MASTER saturation | process | stereo | DRIVE, WARMTH, MIX | - | terykons/dsp/grav_engine.c:1143 |
| 15 | GLUE | process | stereo | GLUE, ATTACK, RELEASE, MIX | - | terykons/dsp/grav_engine.c:1145, terykons/dsp/bus.inc:187 |
| 16 | EQ | process | stereo | LOW, MID, HIGH, MID FREQ | - | terykons/dsp/grav_engine.c:1145, terykons/dsp/bus.inc:202 |
| 17 | LIVE DJ FILTER | process | stereo | FILTER (LIVE K2) | - | terykons/dsp/grav_engine.c:1148 |
| 18 | MASTER volume and soft limiter | process | stereo | MASTER | Linear up to -6 dB of full scale. | terykons/dsp/grav_engine.c:1626 |
| 19 | Metronome click | source | mono | METRONOME | Added to both sides, clamped at full scale. | terykons/app/render.c:138 |
| 20 | Computer's audio added | mixer | stereo | MASTER | Not clamped. | base/bsp/chip/usb.c:4053 |
| 21 | Speaker, headphones | output | stereo | - | 24-bit. | base/device/main_fm1.c:214 |
| 22 | USB inputs 1-2 | output | stereo | - | 16-bit, 6 dB lower, own soft limiter, no MASTER. | terykons/dsp/grav_engine.c:1051 |
| 23 | USB inputs 3-10 | output | 8 mono | - | One track each. | terykons/dsp/grav_engine.c:1054 |
| 24 | USB playback from the computer | input | stereo | - | 16-bit. | base/bsp/chip/usb.c:4019 |

| From | To | Signal | What | Code |
| --- | --- | --- | --- | --- |
| Plaits engine or drum model | SUB | audio, mono | - | terykons/dsp/grav_engine.c:919, terykons/dsp/grav_engine.c:922 |
| SUB | CHARACTER DRIVE | audio, mono | - | terykons/dsp/grav_engine.c:669, terykons/dsp/grav_engine.c:685 |
| CHARACTER DRIVE | Fixed tone correction | audio, mono | - | terykons/dsp/grav_engine.c:922, terykons/dsp/grav_engine.c:923 |
| Fixed tone correction | FILTER | audio, mono | - | terykons/dsp/grav_engine.c:822, terykons/dsp/grav_engine.c:824 |
| FILTER | ENV x velocity x VOL | audio, mono | - | terykons/dsp/grav_engine.c:824, terykons/dsp/grav_engine.c:828 |
| ENV x velocity x VOL | Mixer FILTER | audio, mono | - | terykons/dsp/grav_engine.c:834, terykons/dsp/grav_engine.c:845 |
| Mixer FILTER | SIDECHAIN | audio, mono | - | terykons/dsp/grav_engine.c:1082 |
| SIDECHAIN | PAN, SPREAD | audio, mono | dry, whole | terykons/dsp/grav_engine.c:1099 |
| SIDECHAIN | SEND | audio, mono | - | terykons/dsp/grav_engine.c:1099 |
| SIDECHAIN | WIDTH | audio, mono | the track summed | terykons/dsp/grav_engine.c:1104 |
| SIDECHAIN | USB inputs 3-10 | audio, mono | the track's voices summed | terykons/dsp/grav_engine.c:1056 |
| PAN, SPREAD | Dry + effect | audio, stereo | - | terykons/dsp/grav_engine.c:1116 |
| WIDTH | Dry + effect | audio, stereo | + left, - right | terykons/dsp/grav_engine.c:1112 |
| SEND | ECHO, then HALL | audio, mono | - | terykons/dsp/grav_engine.c:1114 |
| ECHO, then HALL | Dry + effect | audio, stereo | wet only | terykons/dsp/grav_engine.c:1116 |
| Dry + effect | MASTER saturation | audio, stereo | - | terykons/dsp/grav_engine.c:1143 |
| MASTER saturation | GLUE | audio, stereo | - | terykons/dsp/grav_engine.c:1145 |
| GLUE | EQ | audio, stereo | - | terykons/dsp/bus.inc:198, terykons/dsp/bus.inc:223 |
| EQ | LIVE DJ FILTER | audio, stereo | - | terykons/dsp/grav_engine.c:1149 |
| LIVE DJ FILTER | MASTER volume and soft limiter | audio, stereo | - | terykons/dsp/grav_engine.c:1629 |
| LIVE DJ FILTER | USB inputs 1-2 | audio, stereo | - | terykons/dsp/grav_engine.c:1051 |
| MASTER volume and soft limiter | Metronome click | audio, stereo | - | terykons/app/render.c:354 |
| Metronome click | Computer's audio added | audio, stereo | - | base/device/main_fm1.c:143 |
| Computer's audio added | Speaker, headphones | audio, stereo | - | base/device/main_fm1.c:214 |
| USB playback from the computer | Computer's audio added | audio, stereo | - | base/bsp/chip/usb.c:4053 |

- Order confirmed in the simulator: the EQ curve applied by hand to a recording of DRIVE alone, and of GLUE alone, equals a recording of DRIVE + EQ and of GLUE + EQ to -69 and -72 dB; GLUE on a saturated mix is a slow gain; the DJ filter applied by hand to the GLUE recording equals GLUE + DJ to -67 dB (measured).
- USB inputs 1-2 at MASTER 4096 and at MASTER 1000 are sample for sample the same; the main output falls by 24.5 dB, (1000/4096) squared (measured).
- A block whose sound is muted (PANIC, an update) is zeroed on the outputs and on USB (terykons/app/render.c:357).

<a id="d3"></a>

## 3. Synth track, S1 to S4

Diagram `synth_track`. One voice of a synth track and what its track does with it. A track has 0 to 4 voices; everything up to the mixer FILTER is done for each voice apart.

| # | Block | Kind | Mono or stereo | Parameters | What it does | Code |
| --- | --- | --- | --- | --- | --- | --- |
| 1 | Note | control | - | - | The note + pitch bend + LFO on PITCH + OUTPUT TUNE + UNISON DETUNE + DRIFT. | terykons/dsp/grav_engine.c:1428 |
| 2 | ENGINE (24 of Plaits) | source | mono | OSC K1, OSC K2, OSC K3 | The three OSC knobs carry the names of the engine, FOLD, ASYMMETRY and CURVE for WAVESHAPE. | terykons/dsp/grav_plaits.cpp:69, terykons/dsp/grav_plaits.cpp:407 |
| 3 | AUX mix | mixer | mono | AUX | Crossfade from the engine's main to its second output. | terykons/dsp/grav_plaits.cpp:402, terykons/dsp/grav_plaits.cpp:421 |
| 4 | OUTPUT LEVEL | process | mono | LEVEL | - | terykons/dsp/grav_plaits.cpp:403, terykons/dsp/grav_plaits.cpp:417 |
| 5 | SUB | source | mono | LEVEL, WAVE, OCTAVE | One or two octaves under the note; LEVEL is squared. OUTPUT LEVEL does not reach it. | terykons/dsp/grav_engine.c:669, terykons/dsp/grav_engine.c:1484 |
| 6 | DRIVE | process | mono | DRIVE, TYPE | WARM, TUBE, TAPE, DIRTY; keeps the level. | terykons/dsp/grav_engine.c:685 |
| 7 | Fixed tone correction | process | mono | - | FM 2-OP, 6-OP FM, ANALOG, WAVESHAPE, VA VCF, WAVETABLE, PHASE DIST only. | terykons/dsp/grav_engine.c:103, terykons/dsp/grav_engine.c:1499 |
| 8 | FILTER | process | mono | CUTOFF, RESONANCE, TYPE | - | terykons/dsp/grav_engine.c:314 |
| 9 | ENV | modulator | - | ATTACK, DECAY, SUSTAIN, RELEASE, CURVE, RANGE | - | terykons/dsp/grav_engine.c:827, terykons/app/render.c:415 |
| 10 | Amplifier | process | mono | VOL | x ENV x 0.25 x velocity x UNISON share x VOL squared. | terykons/dsp/grav_engine.c:828 |
| 11 | Mixer FILTER | process | mono | FILTER, RESONANCE | One for each voice, all at the same setting. | terykons/dsp/grav_engine.c:845 |
| 12 | Join | process | mono | - | 48 samples from the old sound to the new on a retrigger or a change of sound. | terykons/dsp/grav_engine.c:847 |
| 13 | LFO | modulator | - | LFO RATE, LFO DEPTH, LFO DEST | One a track. | terykons/app/render.c:407 |
| 14 | DRIFT | modulator | - | DRIFT | Each voice its own. | terykons/dsp/grav_engine.c:1477 |
| 15 | Meter | detector | mono | - | Read before the sidechain. | terykons/dsp/grav_engine.c:858 |
| 16 | To the mixer | mixer | mono | SEND, PAN, WIDTH | - | terykons/dsp/grav_engine.c:1082 |

| From | To | Signal | What | Code |
| --- | --- | --- | --- | --- |
| ENGINE (24 of Plaits) | AUX mix | audio, mono | - | terykons/dsp/grav_plaits.cpp:421 |
| AUX mix | OUTPUT LEVEL | audio, mono | - | terykons/dsp/grav_plaits.cpp:422 |
| OUTPUT LEVEL | SUB | audio, mono | - | terykons/dsp/grav_engine.c:589 |
| SUB | DRIVE | audio, mono | - | terykons/dsp/grav_engine.c:685 |
| DRIVE | Fixed tone correction | audio, mono | - | terykons/dsp/grav_engine.c:923 |
| Fixed tone correction | FILTER | audio, mono | - | terykons/dsp/grav_engine.c:824 |
| FILTER | Amplifier | audio, mono | - | terykons/dsp/grav_engine.c:828 |
| Amplifier | Mixer FILTER | audio, mono | - | terykons/dsp/grav_engine.c:845 |
| Mixer FILTER | Join | audio, mono | - | terykons/dsp/grav_engine.c:852 |
| Join | Meter | audio, mono | - | terykons/dsp/grav_engine.c:859 |
| Join | To the mixer | audio, mono | - | terykons/dsp/grav_engine.c:1082 |
| Note | ENGINE (24 of Plaits) | control | pitch | terykons/dsp/grav_engine.c:1428 |
| Note | SUB | control | pitch | terykons/dsp/grav_engine.c:1486 |
| Note | FILTER | control | KEY TRACK | terykons/dsp/grav_engine.c:316 |
| ENV | Amplifier | modulation | - | terykons/dsp/grav_engine.c:828 |
| ENV | FILTER | modulation | ENV AMT | terykons/dsp/grav_engine.c:316 |
| LFO | ENGINE (24 of Plaits) | modulation | TIMBRE, MORPH | terykons/app/render.c:427 |
| LFO | Note | modulation | PITCH | terykons/app/render.c:439 |
| LFO | FILTER | modulation | CUTOFF | terykons/app/render.c:507 |
| DRIFT | Note | modulation | pitch | terykons/dsp/grav_engine.c:409 |
| DRIFT | ENGINE (24 of Plaits) | modulation | timbre | terykons/dsp/grav_engine.c:410 |
| DRIFT | FILTER | modulation | cutoff | terykons/dsp/grav_engine.c:411 |

- An engine that shapes its own level (SPEECH in its word modes) skips ENV on the amplifier (terykons/dsp/grav_plaits.cpp:406), (terykons/dsp/grav_engine.c:828); its filter still follows ENV.
- A voice whose samples stop being numbers is silenced for the chunk and its engine built anew; the others play on (terykons/dsp/grav_engine.c:924).

<a id="d4"></a>

## 4. Drum track, D1 to D4

Diagram `drum_track`. Each drum track has one fixed voice of its own. No FILTER of the synth kind, CHARACTER, SUB, DRIFT, UNISON, WIDTH, LFO or ENV acts on it.

| # | Block | Kind | Mono or stereo | Parameters | What it does | Code |
| --- | --- | --- | --- | --- | --- | --- |
| 1 | Hit: note, velocity | control | - | TUNE | TUNE -25 to +25 semitones, 0.5 a detent. | terykons/app/render.c:438, terykons/dsp/grav_engine.c:1437 |
| 2 | Drum model: KICK, SYN KICK, SNARE, SYN SNARE, HI-HAT, RING HAT | source | mono | TONE, DECAY, PUNCH, SWEEP, SNAPPY, BODY, NOISE, CLEAN | Its own decay. | terykons/dsp/grav_drums.h:107, terykons/dsp/grav_drums.h:136, terykons/dsp/grav_drums.h:165 |
| 3 | DRIVE | process | mono | DRIVE | - | terykons/dsp/grav_drums.h:113, terykons/dsp/grav_drums.h:146 |
| 4 | CLICK | source | mono | CLICK, COLOR | A 3 ms noise burst, band-passed at 400 Hz to 10 kHz. | terykons/dsp/grav_drums.h:64 |
| 5 | SHAPE LEVEL (snare, hat) | process | mono | LEVEL | - | terykons/dsp/grav_drums.h:146, terykons/dsp/grav_drums.h:177 |
| 6 | OUTPUT LEVEL | process | mono | LEVEL, ACCENT | - | terykons/dsp/grav_plaits.cpp:395, terykons/dsp/grav_plaits.cpp:403 |
| 7 | Fixed tone correction (KICK, SYN KICK) | process | mono | - | +1.1 dB low shelf near 155 Hz. | terykons/dsp/grav_engine.c:1495, terykons/dsp/grav_engine.c:1499 |
| 8 | Velocity x VOL | process | mono | VOL | - | terykons/dsp/grav_engine.c:828 |
| 9 | Mixer FILTER | process | mono | FILTER, RESONANCE | - | terykons/dsp/grav_engine.c:845 |
| 10 | To the mixer | mixer | mono | SEND, PAN | - | terykons/dsp/grav_engine.c:1082 |

| From | To | Signal | What | Code |
| --- | --- | --- | --- | --- |
| Hit: note, velocity | Drum model: KICK, SYN KICK, SNARE, SYN SNARE, HI-HAT, RING HAT | control | note, accent | terykons/dsp/grav_plaits.cpp:386, terykons/dsp/grav_plaits.cpp:395 |
| Hit: note, velocity | CLICK | control | accent | terykons/dsp/grav_drums.h:79 |
| Hit: note, velocity | Velocity x VOL | control | velocity | terykons/dsp/grav_engine.c:829 |
| Drum model: KICK, SYN KICK, SNARE, SYN SNARE, HI-HAT, RING HAT | DRIVE | audio, mono | KICK: DRIVE before CLICK | terykons/dsp/grav_drums.h:112, terykons/dsp/grav_drums.h:113 |
| DRIVE | CLICK | audio, mono | KICK | terykons/dsp/grav_drums.h:117 |
| Drum model: KICK, SYN KICK, SNARE, SYN SNARE, HI-HAT, RING HAT | CLICK | audio, mono | SYN KICK (its DRIVE is inside the model), snares, hats | terykons/dsp/grav_drums.h:115, terykons/dsp/grav_drums.h:145, terykons/dsp/grav_drums.h:176 |
| CLICK | DRIVE | audio, mono | snares, hats: CLICK before DRIVE | terykons/dsp/grav_drums.h:145, terykons/dsp/grav_drums.h:146 |
| DRIVE | SHAPE LEVEL (snare, hat) | audio, mono | snares, hats | terykons/dsp/grav_drums.h:146, terykons/dsp/grav_drums.h:177 |
| SHAPE LEVEL (snare, hat) | OUTPUT LEVEL | audio, mono | snares, hats | terykons/dsp/grav_plaits.cpp:417 |
| CLICK | OUTPUT LEVEL | audio, mono | kicks | terykons/dsp/grav_plaits.cpp:417 |
| OUTPUT LEVEL | Fixed tone correction (KICK, SYN KICK) | audio, mono | - | terykons/dsp/grav_engine.c:822 |
| Fixed tone correction (KICK, SYN KICK) | Velocity x VOL | audio, mono | - | terykons/dsp/grav_engine.c:828 |
| Velocity x VOL | Mixer FILTER | audio, mono | - | terykons/dsp/grav_engine.c:845 |
| Mixer FILTER | To the mixer | audio, mono | - | terykons/dsp/grav_engine.c:1082 |

- Velocity acts twice: as the accent the model hears (scaled by ACCENT) and as the level of the voice (terykons/dsp/grav_plaits.cpp:395), (terykons/dsp/grav_engine.c:829).
- Draw two variants of the middle (kicks; snares and hats): the order of CLICK and DRIVE differs. A single loop would be wrong.

<a id="d5"></a>

## 5. Voice allocation

Diagram `voice_allocation`. 8 voices at most: 4 synth voices shared out among S1 to S4 (GLO, VOICES: 0 to 4 each, 4 together, 1 each as it comes) and one fixed voice for each of D1 to D4. A track takes voices only from its own share.

| # | Block | Kind | Mono or stereo | Parameters | What it does | Code |
| --- | --- | --- | --- | --- | --- | --- |
| 1 | Note on | control | - | - | - | terykons/synth/synth.c:114 |
| 2 | Held notes, 32 a track | memory | - | - | The oldest is dropped when full. | terykons/synth/synth.c:123, terykons/synth/synth.h:6 |
| 3 | VOICES / UNISON | decision | - | VOICES, UNISON | VOICES divided by UNISON over 1: POLY. Else MONO. 0: the track is silent. | terykons/synth/synth.c:125 |
| 4 | MONO | process | - | - | The last note wins; every new note starts a new attack. | terykons/synth/synth.c:126 |
| 5 | POLY 1: the voice already on this note | decision | - | - | - | terykons/synth/synth.c:92 |
| 6 | POLY 2: a free voice | decision | - | - | Idle before one still fading out, the oldest first. | terykons/synth/synth.c:94 |
| 7 | POLY 3: the quietest released | decision | - | - | By envelope level x velocity. | terykons/synth/synth.c:100 |
| 8 | POLY 4: the oldest held | decision | - | - | Stolen; it does not come back when the new note ends. | terykons/synth/synth.c:108 |
| 9 | Voice, or a stack of 1 to 4 (UNISON) | process | - | UNISON | - | terykons/synth/synth.c:127 |
| 10 | Note off | control | - | - | - | terykons/synth/synth.c:133 |
| 11 | MONO: back to the note still held, no new attack | decision | - | - | - | terykons/synth/synth.c:155 |
| 12 | RELEASE | process | - | RELEASE | - | terykons/synth/synth.c:145, terykons/synth/synth.c:160 |
| 13 | Overload | detector | - | - | A render that ends over 1.35 blocks after it was due and took over 90 % of its time, or the smoothed load over 90 %. | base/device/audio_over.c:33, base/device/audio_over.c:35 |
| 14 | One voice faded out in 2.9 ms | process | - | - | Synth before drum; let go before held; then the oldest. Never the last one sounding. | terykons/synth/synth.c:252, terykons/dsp/grav_engine.c:1425 |

| From | To | Signal | What | Code |
| --- | --- | --- | --- | --- |
| Note on | Held notes, 32 a track | control | - | terykons/synth/synth.c:123 |
| Held notes, 32 a track | VOICES / UNISON | control | - | terykons/synth/synth.c:125 |
| VOICES / UNISON | MONO | control | 1 note at a time | terykons/synth/synth.c:126 |
| VOICES / UNISON | POLY 1: the voice already on this note | control | more | terykons/synth/synth.c:126 |
| POLY 1: the voice already on this note | POLY 2: a free voice | control | none | terykons/synth/synth.c:94 |
| POLY 2: a free voice | POLY 3: the quietest released | control | none | terykons/synth/synth.c:100 |
| POLY 3: the quietest released | POLY 4: the oldest held | control | none | terykons/synth/synth.c:108 |
| POLY 1: the voice already on this note | Voice, or a stack of 1 to 4 (UNISON) | control | found | terykons/synth/synth.c:93 |
| POLY 2: a free voice | Voice, or a stack of 1 to 4 (UNISON) | control | found | terykons/synth/synth.c:111 |
| POLY 3: the quietest released | Voice, or a stack of 1 to 4 (UNISON) | control | found | terykons/synth/synth.c:111 |
| POLY 4: the oldest held | Voice, or a stack of 1 to 4 (UNISON) | control | - | terykons/synth/synth.c:111 |
| MONO | Voice, or a stack of 1 to 4 (UNISON) | control | - | terykons/synth/synth.c:126 |
| Note off | MONO: back to the note still held, no new attack | control | MONO | terykons/synth/synth.c:151 |
| Note off | RELEASE | control | POLY | terykons/synth/synth.c:141 |
| MONO: back to the note still held, no new attack | RELEASE | control | no note held | terykons/synth/synth.c:160 |
| MONO: back to the note still held, no new attack | Voice, or a stack of 1 to 4 (UNISON) | control | another held: pitch and velocity only | terykons/synth/synth.c:156 |
| Overload | One voice faded out in 2.9 ms | control | - | terykons/app/render.c:554 |

- There is no LEGATO mode: the word is nowhere in app, synth, dsp or seq. The only note that starts without an attack is the return to a held note in MONO (terykons/synth/synth.c:155).
- Turning VOICES lets go only the tracks whose voices move (terykons/synth/synth.c:189); a note held on S1 stayed held while S2 went from 1 voice to 0 and S3 from 1 to 2; it was let go when S1 itself went from 1 to 2 (measured).
- With no overload no voice is ever taken from another track. The overload check stands still for 32 blocks after acting on the load (base/device/audio_over.c:17).
- The drums have priority: a synth voice is always shed before a drum (terykons/synth/synth.c:262).

<a id="d6"></a>

## 6. Envelope routing

Diagram `envelopes`. One envelope a voice, its settings a track. Synth tracks only; a drum decays inside its model.

| # | Block | Kind | Mono or stereo | Parameters | What it does | Code |
| --- | --- | --- | --- | --- | --- | --- |
| 1 | Gate, velocity | control | - | - | - | terykons/synth/synth.c:62 |
| 2 | ENV | modulator | - | ATTACK, DECAY, RELEASE, SUSTAIN, CURVE, RANGE | ATTACK and DECAY 0 to 2 s, RELEASE 0 to 4 s; RANGE SHORT: a tenth. Attack is linear; CURVE EXP: decay and release to -60 dB in their time. | terykons/app/render.c:415, terykons/synth/envelope.h:44 |
| 3 | Amplifier | process | mono | - | Worked out for every sample. | terykons/dsp/grav_engine.c:827 |
| 4 | ENV AMT | process | - | ENV AMT | -50 to +50: -8 to +8 octaves. | terykons/app/render.c:509 |
| 5 | VEL | process | - | VEL | Up to 4 octaves. | terykons/app/render.c:511 |
| 6 | Filter cutoff | control | - | CUTOFF | Worked out every 24 samples, smoothed every 8. | terykons/dsp/grav_engine.c:316 |
| 7 | Retrigger fade | process | - | - | 2 ms down to zero before a new attack, if the old note still sounds and ATTACK is over 0. | terykons/synth/envelope.c:74 |

| From | To | Signal | What | Code |
| --- | --- | --- | --- | --- |
| Gate, velocity | Retrigger fade | control | note on | terykons/synth/synth.c:74 |
| Retrigger fade | ENV | control | - | terykons/synth/envelope.c:80 |
| ENV | Amplifier | modulation | - | terykons/dsp/grav_engine.c:827 |
| Gate, velocity | Amplifier | control | velocity | terykons/dsp/grav_engine.c:829 |
| ENV | ENV AMT | modulation | - | terykons/dsp/grav_engine.c:316 |
| ENV AMT | Filter cutoff | modulation | - | terykons/dsp/grav_engine.c:316 |
| Gate, velocity | VEL | control | velocity | terykons/dsp/grav_engine.c:317 |
| VEL | Filter cutoff | modulation | - | terykons/dsp/grav_engine.c:317 |

- Locks and step sounds change an envelope at the step they are on (terykons/app/render.c:411).
- MODAL and STRING ring by their own model too; ENV is still on top of them (terykons/dsp/grav_plaits.cpp:73).

<a id="d7"></a>

## 7. LFO and modulation

Diagram `lfo_mod`. One LFO a synth track: a sine, free-running, never restarted by a note, sent to one destination.

| # | Block | Kind | Mono or stereo | Parameters | What it does | Code |
| --- | --- | --- | --- | --- | --- | --- |
| 1 | LFO (sine) | modulator | - | LFO RATE, LFO DEPTH | 0.05 to 20 Hz. | terykons/app/render.c:407, terykons/synth/lfo.c:24 |
| 2 | LFO DEST | decision | - | LFO DEST | One of four. | terykons/app/render.c:410, terykons/app/voices.c:141 |
| 3 | TIMBRE (OSC K1) | control | - | - | +-0.5 of the knob. | terykons/app/render.c:427 |
| 4 | MORPH (OSC K2) | control | - | - | +-0.5 of the knob. | terykons/app/render.c:429 |
| 5 | PITCH | control | - | - | +-2 semitones. | terykons/app/render.c:439 |
| 6 | CUTOFF | control | - | - | +-4 octaves; turns the filter on. | terykons/app/render.c:507 |
| 7 | Pitch bend (MIDI) | modulator | - | - | +-2 semitones, synth and drum tracks. | terykons/app/midi.c:307 |
| 8 | Pressure (keys, MIDI) | modulator | - | - | Up to +2 octaves of cutoff. | terykons/app/midi.c:95, terykons/app/keys.c:549 |
| 9 | DRIFT | modulator | - | DRIFT | Pitch, timbre, cutoff; each voice its own. | terykons/dsp/grav_engine.c:388 |
| 10 | Velocity | modulator | - | VEL | - | terykons/app/render.c:511 |
| 11 | ENV | modulator | - | ENV AMT | - | terykons/app/render.c:509 |

| From | To | Signal | What | Code |
| --- | --- | --- | --- | --- |
| LFO (sine) | LFO DEST | modulation | - | terykons/app/render.c:409 |
| LFO DEST | TIMBRE (OSC K1) | modulation | TIMBRE | terykons/app/render.c:427 |
| LFO DEST | MORPH (OSC K2) | modulation | MORPH | terykons/app/render.c:429 |
| LFO DEST | PITCH | modulation | PITCH | terykons/app/render.c:439 |
| LFO DEST | CUTOFF | modulation | CUTOFF | terykons/app/render.c:507 |
| Pitch bend (MIDI) | PITCH | modulation | - | terykons/app/render.c:439 |
| Pressure (keys, MIDI) | CUTOFF | modulation | - | terykons/app/render.c:508 |
| DRIFT | PITCH | modulation | - | terykons/dsp/grav_engine.c:409 |
| DRIFT | TIMBRE (OSC K1) | modulation | - | terykons/dsp/grav_engine.c:410 |
| DRIFT | CUTOFF | modulation | - | terykons/dsp/grav_engine.c:411 |
| Velocity | CUTOFF | modulation | - | terykons/dsp/grav_engine.c:317 |
| ENV | CUTOFF | modulation | - | terykons/dsp/grav_engine.c:316 |

- The LFO is read once a span (a block, or the part of a block between two sequencer events), so its value moves in steps of up to 5.8 ms (terykons/app/render.c:409), (terykons/app/render.c:540) (derived).
- A drum track has no LFO (terykons/app/render.c:404). Locks on LFO RATE and LFO DEPTH are heard (terykons/app/render.c:405); LFO DEST is not lockable, but comes with a step sound (terykons/app/render.c:410).
- Pressure is heard only while the filter runs (terykons/app/render.c:499).

<a id="d8"></a>

## 8. Synth filter

Diagram `filter`. FILTER and FLT MOD pages. One filter a voice, after DRIVE. It is skipped while TYPE is LP, CUTOFF 100 and nothing moves it.

| # | Block | Kind | Mono or stereo | Parameters | What it does | Code |
| --- | --- | --- | --- | --- | --- | --- |
| 1 | From DRIVE and the tone correction | input | mono | - | - | terykons/dsp/grav_engine.c:822 |
| 2 | Runs? | decision | - | - | TYPE not LP, or CUTOFF under 100, or ENV AMT, KEY TRACK, VEL or the LFO on CUTOFF. | terykons/app/render.c:499 |
| 3 | Cutoff sum | control | - | CUTOFF, ENV AMT, KEY TRACK, VEL, LFO, pressure, DRIFT | 20 Hz to 19.9 kHz on the knob; held between 16 Hz and 18 kHz. | terykons/app/render.c:507, terykons/dsp/grav_engine.c:316 |
| 4 | RESONANCE | control | - | RESONANCE | Q 0.5 to 32. | terykons/app/render.c:512 |
| 5 | LP, BP, HP | process | mono | TYPE | 12 dB an octave. | terykons/dsp/grav_engine.c:193 |
| 6 | Soft knee on resonant peaks (LP, HP) | process | mono | - | Only when RESONANCE is high (Q over 2). | terykons/dsp/grav_engine.c:354 |
| 7 | LADDER | process | mono | TYPE | 24 dB an octave, four stages in a ring. | terykons/dsp/grav_engine.c:236 |
| 8 | ACID | process | mono | TYPE | 18 dB: heard after the third of four stages, saturates sooner. | terykons/dsp/grav_engine.c:238, terykons/dsp/grav_engine.c:268 |
| 9 | DIRTY | process | mono | TYPE | 12 dB low-pass, its input and its ring clipped softly. | terykons/dsp/grav_engine.c:282 |
| 10 | To the amplifier | output | mono | - | - | terykons/dsp/grav_engine.c:828 |

| From | To | Signal | What | Code |
| --- | --- | --- | --- | --- |
| From DRIVE and the tone correction | Runs? | audio, mono | - | terykons/app/render.c:499 |
| Runs? | To the amplifier | audio, mono | open: passed by | terykons/dsp/grav_engine.c:823 |
| Runs? | LP, BP, HP | audio, mono | - | terykons/dsp/grav_engine.c:351 |
| Cutoff sum | LP, BP, HP | modulation | - | terykons/dsp/grav_engine.c:341 |
| RESONANCE | LP, BP, HP | control | - | terykons/dsp/grav_engine.c:351 |
| Runs? | LADDER | audio, mono | - | terykons/dsp/grav_engine.c:343 |
| Cutoff sum | LADDER | modulation | - | terykons/dsp/grav_engine.c:341 |
| RESONANCE | LADDER | control | - | terykons/dsp/grav_engine.c:331 |
| Runs? | ACID | audio, mono | - | terykons/dsp/grav_engine.c:343 |
| Cutoff sum | ACID | modulation | - | terykons/dsp/grav_engine.c:341 |
| RESONANCE | ACID | control | - | terykons/dsp/grav_engine.c:330 |
| Runs? | DIRTY | audio, mono | - | terykons/dsp/grav_engine.c:348 |
| Cutoff sum | DIRTY | modulation | - | terykons/dsp/grav_engine.c:341 |
| RESONANCE | DIRTY | control | - | terykons/dsp/grav_engine.c:348 |
| LP, BP, HP | Soft knee on resonant peaks (LP, HP) | audio, mono | - | terykons/dsp/grav_engine.c:354 |
| Soft knee on resonant peaks (LP, HP) | To the amplifier | audio, mono | - | terykons/dsp/grav_engine.c:360 |
| LADDER | To the amplifier | audio, mono | - | terykons/dsp/grav_engine.c:344 |
| ACID | To the amplifier | audio, mono | - | terykons/dsp/grav_engine.c:344 |
| DIRTY | To the amplifier | audio, mono | - | terykons/dsp/grav_engine.c:349 |

- KEY TRACK turns around C4 (note 60) (terykons/dsp/grav_engine.c:316). VEL lowers the cutoff by up to 4 octaves and the velocity lifts it back (terykons/app/render.c:507), (terykons/app/render.c:511).
- The mixer FILTER is another filter: 12 dB, linear, after the amplifier, on synth and drum tracks alike (terykons/dsp/grav_engine.c:844).

<a id="d9"></a>

## 9. CHARACTER, SUB, DRIFT, UNISON, WIDTH: where each acts

Diagram `character_unison_width`. These controls sit at different places. DRIFT and DETUNE change the note before the engine; SUB and DRIVE act on each voice after it; SPREAD and WIDTH act in the mixer.

| # | Block | Kind | Mono or stereo | Parameters | What it does | Code |
| --- | --- | --- | --- | --- | --- | --- |
| 1 | Note of the voice | control | - | - | - | terykons/dsp/grav_engine.c:1428 |
| 2 | UNISON 1 to 4 | control | - | UNISON | Voices of the same track, each quieter: 1/sqrt(n). | terykons/app/render.c:229, terykons/synth/synth.c:78 |
| 3 | DETUNE | control | - | DETUNE | Up to +-50 cents at the ends of the stack. | terykons/dsp/grav_engine.c:1474, terykons/app/render.c:532 |
| 4 | DRIFT | modulator | - | DRIFT | +-6 cents, up to 3 more a note; timbre; cutoff. | terykons/dsp/grav_engine.c:1477 |
| 5 | Engine | source | mono | - | - | terykons/dsp/grav_engine.c:919 |
| 6 | SUB | source | mono | LEVEL, WAVE, OCTAVE | SINE, TRIANGLE, SQUARE; -1 or -2. | terykons/dsp/grav_engine.c:669 |
| 7 | x2 oversampling | process | mono | - | - | terykons/dsp/grav_engine.c:431 |
| 8 | DRIVE curve | process | mono | DRIVE, TYPE | Gain up to 8 (WARM, TUBE), 6 (TAPE), 16 (DIRTY). | terykons/dsp/grav_engine.c:534 |
| 9 | Back to 44.1 kHz | process | mono | - | - | terykons/dsp/grav_engine.c:452 |
| 10 | TUBE: DC blocker; TAPE: low-pass | process | mono | - | TAPE 18 to 8 kHz as DRIVE rises. | terykons/dsp/grav_engine.c:785 |
| 11 | Filter, ENV, VOL, mixer FILTER, SIDECHAIN | process | mono | - | - | terykons/dsp/grav_engine.c:816 |
| 12 | SPREAD | mixer | mono to stereo | SPREAD | Around the track PAN, one place a voice. | terykons/dsp/grav_engine.c:1449 |
| 13 | WIDTH | process | stereo | WIDTH | A copy 4.5 to 9.5 ms late, + left, - right; mono sum unchanged. | terykons/dsp/grav_engine.c:151 |
| 14 | Stereo mix | mixer | stereo | - | - | terykons/dsp/grav_engine.c:1112 |

| From | To | Signal | What | Code |
| --- | --- | --- | --- | --- |
| Note of the voice | Engine | control | - | terykons/dsp/grav_engine.c:919 |
| UNISON 1 to 4 | DETUNE | control | place in the stack | terykons/dsp/grav_engine.c:1444 |
| DETUNE | Note of the voice | control | - | terykons/dsp/grav_engine.c:1474 |
| DRIFT | Note of the voice | modulation | - | terykons/dsp/grav_engine.c:409 |
| UNISON 1 to 4 | SPREAD | control | place in the stack | terykons/dsp/grav_engine.c:1449 |
| Engine | SUB | audio, mono | - | terykons/dsp/grav_engine.c:589 |
| SUB | x2 oversampling | audio, mono | - | terykons/dsp/grav_engine.c:758 |
| x2 oversampling | DRIVE curve | audio, mono | - | terykons/dsp/grav_engine.c:765 |
| DRIVE curve | Back to 44.1 kHz | audio, mono | - | terykons/dsp/grav_engine.c:780 |
| Back to 44.1 kHz | TUBE: DC blocker; TAPE: low-pass | audio, mono | - | terykons/dsp/grav_engine.c:785 |
| TUBE: DC blocker; TAPE: low-pass | Filter, ENV, VOL, mixer FILTER, SIDECHAIN | audio, mono | - | terykons/dsp/grav_engine.c:923 |
| Filter, ENV, VOL, mixer FILTER, SIDECHAIN | SPREAD | audio, mono | - | terykons/dsp/grav_engine.c:1100 |
| Filter, ENV, VOL, mixer FILTER, SIDECHAIN | WIDTH | audio, mono | the track's voices summed | terykons/dsp/grav_engine.c:1106 |
| SPREAD | Stereo mix | audio, stereo | - | terykons/dsp/grav_engine.c:1100 |
| WIDTH | Stereo mix | audio, stereo | - | terykons/dsp/grav_engine.c:178 |

- The level DRIVE keeps is measured a track at a time over about 200 ms (terykons/dsp/grav_engine.c:499), (terykons/dsp/grav_engine.c:871).
- At 0 each of them is not run (terykons/dsp/grav_engine.c:1488), (terykons/dsp/grav_engine.c:390), (terykons/dsp/grav_engine.c:157).

<a id="d10"></a>

## 10. Mixer

Diagram `mixer`. The eight tracks into one stereo mix. Shown for one track; all eight are the same but WIDTH (synth tracks only).

| # | Block | Kind | Mono or stereo | Parameters | What it does | Code |
| --- | --- | --- | --- | --- | --- | --- |
| 1 | The track's voices | input | mono | - | - | terykons/dsp/grav_engine.c:920 |
| 2 | VOL | process | mono | VOL | Squared: 100 is 0 dB, 50 is -12 dB. A turn of the knob glides 2 ms. | terykons/app/render.c:458 |
| 3 | FILTER | process | mono | FILTER, RESONANCE | Left of the middle a low-pass (17.6 kHz to 46 Hz), right a high-pass (22 Hz to 8.4 kHz), OFF in the middle. | terykons/app/render.c:447, terykons/dsp/grav_engine.c:845 |
| 4 | Meter | detector | mono | - | Before the sidechain and PAN. | terykons/dsp/grav_engine.c:1615 |
| 5 | SIDECHAIN | process | mono | SOURCE, DEPTH, THRESH, ATTACK, RELEASE, RATIO | - | terykons/dsp/grav_engine.c:1082 |
| 6 | PAN | mixer | mono to stereo | PAN | Constant power, 0 dB in the centre, +3 dB at a side. | terykons/dsp/grav_engine.c:1446 |
| 7 | WIDTH | process | stereo | WIDTH | - | terykons/dsp/grav_engine.c:1111 |
| 8 | SEND | mixer | mono | SEND | After VOL; not touched by PAN. | terykons/dsp/grav_engine.c:1099 |
| 9 | USB input 3 to 10 | output | mono | - | - | terykons/dsp/grav_engine.c:1054 |
| 10 | Effect | process | mono to stereo | RETURN | RETURN is the AMOUNT of HALL, nothing else. | terykons/app/mixer.c:55 |
| 11 | Stereo mix | mixer | stereo | - | - | terykons/dsp/grav_engine.c:1115 |
| 12 | MUTE, SOLO | control | - | - | They silence the sequencer and the arpeggio of the track, not its sound. | terykons/app/mixer.c:9, terykons/seq/seq.c:946 |
| 13 | Sequencer | control | - | - | - | terykons/seq/seq.c:946 |

| From | To | Signal | What | Code |
| --- | --- | --- | --- | --- |
| The track's voices | VOL | audio, mono | - | terykons/dsp/grav_engine.c:828 |
| VOL | FILTER | audio, mono | - | terykons/dsp/grav_engine.c:845 |
| FILTER | Meter | audio, mono | - | terykons/dsp/grav_engine.c:859 |
| FILTER | SIDECHAIN | audio, mono | - | terykons/dsp/grav_engine.c:1082 |
| SIDECHAIN | PAN | audio, mono | - | terykons/dsp/grav_engine.c:1100 |
| SIDECHAIN | WIDTH | audio, mono | - | terykons/dsp/grav_engine.c:1106 |
| SIDECHAIN | SEND | audio, mono | - | terykons/dsp/grav_engine.c:1099 |
| SIDECHAIN | USB input 3 to 10 | audio, mono | - | terykons/dsp/grav_engine.c:1056 |
| PAN | Stereo mix | audio, stereo | - | terykons/dsp/grav_engine.c:1116 |
| WIDTH | Stereo mix | audio, stereo | - | terykons/dsp/grav_engine.c:1112 |
| SEND | Effect | audio, mono | - | terykons/dsp/grav_engine.c:1114 |
| Effect | Stereo mix | audio, stereo | - | terykons/dsp/grav_engine.c:1116 |
| MUTE, SOLO | Sequencer | control | no new notes; those sounding end | terykons/app/mixer.c:14, terykons/seq/seq.c:737, terykons/seq/seq.c:1186 |

- A muted track still plays from the keys and from MIDI in, as long as its arpeggiator is off (measured: a key and a MIDI note both sounded on a muted S1; with its arpeggiator on, a key gave nothing) (terykons/seq/seq.c:1186).
- LIVE can move VOL, SEND and PAN of every track on top of the mixer (terykons/app/render.c:443), (terykons/app/render.c:455). Steps can lock VOL, SEND, PAN, FILTER and RESONANCE (terykons/app/render.c:443), (terykons/app/render.c:447); not WIDTH (terykons/app/render.c:445).

<a id="d11"></a>

## 11. SEND and RETURN

Diagram `send_return`. One effect for all tracks. SEND sets how much of a track goes in; the dry sound of the track is always whole.

| # | Block | Kind | Mono or stereo | Parameters | What it does | Code |
| --- | --- | --- | --- | --- | --- | --- |
| 1 | Track after the sidechain | input | mono | - | - | terykons/dsp/grav_engine.c:1097 |
| 2 | Dry, PAN and WIDTH | mixer | stereo | PAN, WIDTH | Not lowered by SEND. | terykons/dsp/grav_engine.c:1100 |
| 3 | SEND of each track, summed | mixer | mono | SEND | - | terykons/dsp/grav_engine.c:1099 |
| 4 | ECHO | process | mono | AMOUNT, TIME, FEEDBACK | Its own send: AMOUNT squared. | terykons/dsp/grav_fx.cpp:126 |
| 5 | HALL | process | mono to stereo | AMOUNT (= RETURN), TIME, TONE | Hears the send and the echoes. | terykons/dsp/grav_fx.cpp:245, terykons/dsp/grav_fx.cpp:288 |
| 6 | Wet | mixer | stereo | - | - | terykons/dsp/grav_fx.cpp:290 |
| 7 | Mix to MASTER | mixer | stereo | - | - | terykons/dsp/grav_engine.c:1116 |

| From | To | Signal | What | Code |
| --- | --- | --- | --- | --- |
| Track after the sidechain | Dry, PAN and WIDTH | audio, mono | whole | terykons/dsp/grav_engine.c:1100 |
| Track after the sidechain | SEND of each track, summed | audio, mono | x SEND | terykons/dsp/grav_engine.c:1099 |
| SEND of each track, summed | ECHO | audio, mono | x AMOUNT squared | terykons/dsp/grav_fx.cpp:139 |
| SEND of each track, summed | HALL | audio, mono | - | terykons/dsp/grav_fx.cpp:148 |
| ECHO | HALL | audio, mono | - | terykons/dsp/grav_fx.cpp:148 |
| ECHO | Wet | audio, mono | equal left and right | terykons/dsp/grav_fx.cpp:150 |
| HALL | Wet | audio, stereo | - | terykons/dsp/grav_fx.cpp:290 |
| Wet | Mix to MASTER | audio, stereo | - | terykons/dsp/grav_engine.c:1116 |
| Dry, PAN and WIDTH | Mix to MASTER | audio, stereo | - | terykons/dsp/grav_engine.c:1116 |

- Measured: with SEND 0 the mix is the dry sound, sample for sample; with SEND 50 instead of 100 the echoes are 6.0 dB lower and the dry sound the same.
- The code sends "the rest past the effect" in one of its two paths (terykons/dsp/grav_engine.c:1128), but the effect gives its input back whole (terykons/dsp/grav_fx.cpp:299), so the sum is the full dry sound in both.
- Mixer RETURN and HALL AMOUNT are one value (terykons/app/mixer.c:55). RETURN 0 does not silence ECHO.

<a id="d12"></a>

## 12. Sidechain compressor

Diagram `sidechain`. One a track, all in one place, before the mixer. Any track can be the source, itself too. The settings belong to the pattern.

| # | Block | Kind | Mono or stereo | Parameters | What it does | Code |
| --- | --- | --- | --- | --- | --- | --- |
| 1 | Source track, voices summed | input | mono | SOURCE | After its VOL and mixer FILTER, before any reduction. | terykons/dsp/sidechain.inc:52 |
| 2 | Peak detector | detector | mono | - | The peak of each 24 samples. | terykons/dsp/sidechain.inc:62 |
| 3 | Over THRESH | control | - | THRESH | -60 to 0 dB; 0 dB is full scale at MASTER full, a kick at full velocity peaked at -7 dB (measured). | terykons/dsp/sidechain.inc:77 |
| 4 | RATIO, DEPTH | control | - | RATIO, DEPTH | (1 - 1/ratio) x DEPTH of what is over. | terykons/dsp/sidechain.inc:35 |
| 5 | ATTACK, hold 10 ms, RELEASE | control | - | ATTACK, RELEASE | ATTACK 1 to 100 ms, RELEASE 10 to 1000 ms; the hold is fixed. | terykons/dsp/sidechain.inc:78, terykons/dsp/sidechain.inc:84 |
| 6 | Gain on the target | process | mono | - | On every voice of the target track, ramped over the 24 samples. | terykons/dsp/sidechain.inc:91 |
| 7 | Target track | input | mono | - | - | terykons/dsp/sidechain.inc:94 |
| 8 | Dry mix | output | stereo | - | - | terykons/dsp/grav_engine.c:1100 |
| 9 | SEND | output | mono | - | - | terykons/dsp/grav_engine.c:1099 |
| 10 | USB input of the target | output | mono | - | - | terykons/dsp/grav_engine.c:1056 |

| From | To | Signal | What | Code |
| --- | --- | --- | --- | --- |
| Source track, voices summed | Peak detector | audio, mono | - | terykons/dsp/sidechain.inc:56 |
| Peak detector | Over THRESH | control | dB | terykons/dsp/sidechain.inc:63 |
| Over THRESH | RATIO, DEPTH | control | - | terykons/dsp/sidechain.inc:77 |
| RATIO, DEPTH | ATTACK, hold 10 ms, RELEASE | control | - | terykons/dsp/sidechain.inc:85 |
| ATTACK, hold 10 ms, RELEASE | Gain on the target | control | dB to gain | terykons/dsp/sidechain.inc:90 |
| Target track | Gain on the target | audio, mono | - | terykons/dsp/sidechain.inc:98 |
| Gain on the target | Dry mix | audio, mono | - | terykons/dsp/grav_engine.c:1100 |
| Gain on the target | SEND | audio, mono | - | terykons/dsp/grav_engine.c:1099 |
| Gain on the target | USB input of the target | audio, mono | - | terykons/dsp/grav_engine.c:1056 |

- Defaults: SOURCE OFF, DEPTH 75 %, THRESH -30 dB, ATTACK 5 ms, RELEASE 200 ms, RATIO 4:1 (terykons/dsp/sidechain.h:7). Pages: SIDECHAIN K1 to K4 are SOURCE, DEPTH, THRESH, RELEASE; SC TIME K1 to K4 are ATTACK, RELEASE, RATIO, DEPTH (terykons/app/voices.c:172).
- Measured on S1 with SOURCE D1, DEPTH 100, the rest as it comes: -3.4 dB 5 ms after the kick, -10.6 dB at 10 ms, -15.6 dB at 40 ms, -5.4 dB at 400 ms. With the VOL of D1 at 0 nothing is ducked.
- A track with VOL 0, or whose steps are muted, gives no sidechain. There is no separate key input.

<a id="d13"></a>

## 13. HALL, TAPE, ECHO

Diagram `hall_tape_echo`. Three pages, one effect. ECHO comes first and feeds HALL. TAPE is not a stage of its own: it holds QUALITY, which acts at three places, and two knobs of the hall.

| # | Block | Kind | Mono or stereo | Parameters | What it does | Code |
| --- | --- | --- | --- | --- | --- | --- |
| 1 | Send | input | mono | - | - | terykons/dsp/grav_fx.cpp:123 |
| 2 | ECHO AMOUNT | process | mono | AMOUNT | Squared. | terykons/dsp/grav_fx.cpp:255 |
| 3 | Media in the loop | process | mono | QUALITY | VINTAGE: 12-bit. CLEAN TAPE: soft limit. DIRTY TAPE: soft limit and mu-law. DIGITAL: nothing. | terykons/dsp/grav_fx.cpp:141, terykons/dsp/grav_fx.cpp:72 |
| 4 | Echo line | process | mono | TIME | 16-bit, 49,152 samples: 1.11 s. A change of TIME glides about 0.1 s. | terykons/dsp/grav_fx.cpp:143, terykons/dsp/grav_fx.cpp:40 |
| 5 | Loop low-pass, 60 Hz low cut | process | mono | QUALITY | Darker from DIGITAL to DIRTY TAPE. | terykons/dsp/grav_fx.cpp:137, terykons/dsp/grav_fx.cpp:257 |
| 6 | FEEDBACK | process | mono | FEEDBACK | Up to 0.97; tapes up to 1.04. | terykons/dsp/grav_fx.cpp:256 |
| 7 | Media before the hall | process | mono | QUALITY | - | terykons/dsp/grav_fx.cpp:148 |
| 8 | HALL (the reverb of Beads) | process | mono to stereo | AMOUNT, TIME, TONE, DIFFUSE, MOD | 43,264 bytes. Low cut at 78 Hz. | terykons/dsp/grav_fx.cpp:243, terykons/dsp/grav_fx.cpp:247 |
| 9 | Echoes + hall | mixer | stereo | - | - | terykons/dsp/grav_fx.cpp:290 |
| 10 | Wow and flutter | process | stereo | QUALITY | CLEAN TAPE 0.35, DIRTY TAPE 1.0; else not run. | terykons/dsp/grav_fx.cpp:295 |
| 11 | Wet, to the mix | output | stereo | - | - | terykons/dsp/grav_fx.cpp:300 |

| From | To | Signal | What | Code |
| --- | --- | --- | --- | --- |
| Send | ECHO AMOUNT | audio, mono | - | terykons/dsp/grav_fx.cpp:139 |
| ECHO AMOUNT | Media in the loop | audio, mono | - | terykons/dsp/grav_fx.cpp:141 |
| Media in the loop | Echo line | audio, mono | - | terykons/dsp/grav_fx.cpp:143 |
| Echo line | Loop low-pass, 60 Hz low cut | audio, mono | - | terykons/dsp/grav_fx.cpp:137 |
| Loop low-pass, 60 Hz low cut | FEEDBACK | audio, mono | - | terykons/dsp/grav_fx.cpp:139 |
| FEEDBACK | Media in the loop | audio, mono | loop | terykons/dsp/grav_fx.cpp:139 |
| Send | Media before the hall | audio, mono | - | terykons/dsp/grav_fx.cpp:148 |
| Echo line | Media before the hall | audio, mono | echoes | terykons/dsp/grav_fx.cpp:148 |
| Media before the hall | HALL (the reverb of Beads) | audio, mono | - | terykons/dsp/grav_fx.cpp:288 |
| Echo line | Echoes + hall | audio, mono | echoes, equal on both sides | terykons/dsp/grav_fx.cpp:150 |
| HALL (the reverb of Beads) | Echoes + hall | audio, stereo | - | terykons/dsp/grav_fx.cpp:290 |
| Echoes + hall | Wow and flutter | audio, stereo | - | terykons/dsp/grav_fx.cpp:296 |
| Wow and flutter | Wet, to the mix | audio, stereo | - | terykons/dsp/grav_fx.cpp:300 |

- ECHO TIME: 1/32, 1/16T, 1/16, 1/8T, 1/16., 1/8, 1/4T, 1/8., 1/4, 1/2T, 1/4., 1/2 of the tempo playing (terykons/dsp/grav_fx.cpp:66). A time longer than the line is halved until it fits (terykons/dsp/grav_fx.cpp:187); measured: 1/2 at 100 BPM (1.2 s) sounds after 0.60 s.
- Measured: with ECHO alone, left and right of the wet sound are the same, sample for sample; with HALL they differ.
- HALL and ECHO each stop by themselves once their tail has been under 1e-5 for half a second (terykons/dsp/grav_fx.cpp:42), (terykons/dsp/grav_fx.cpp:318). As it comes: HALL 0, ECHO 0 (terykons/app/state.c:22).
- MOD on the TAPE page moves the delays of the hall, not the echoes (terykons/dsp/grav_fx.cpp:249).

<a id="d14"></a>

## 14. MASTER saturation (FX, MASTER page)

Diagram `master_saturation`. Distortion on the whole stereo mix, after HALL and ECHO, before GLUE. This is not the MASTER knob.

| # | Block | Kind | Mono or stereo | Parameters | What it does | Code |
| --- | --- | --- | --- | --- | --- | --- |
| 1 | Stereo mix | input | stereo | - | - | terykons/dsp/grav_engine.c:1143 |
| 2 | x2 oversampling | process | stereo | - | - | terykons/dsp/grav_engine.c:1010 |
| 3 | DRIVE | process | stereo | DRIVE | Gain x1 to x5.5 up to 65 %, then up to x17.5; a soft knee; level made up. | terykons/dsp/grav_engine.c:970, terykons/dsp/grav_engine.c:1016 |
| 4 | WARMTH | process | stereo | WARMTH | Blends in a low-passed copy of the driven sound, 72 % at most. | terykons/dsp/grav_engine.c:1018 |
| 5 | MIX | mixer | stereo | MIX | Dry and driven side by side, at the doubled rate. | terykons/dsp/grav_engine.c:1019, terykons/dsp/grav_engine.c:982 |
| 6 | Back to 44.1 kHz | process | stereo | - | - | terykons/dsp/grav_engine.c:1022 |
| 7 | To GLUE | output | stereo | - | - | terykons/dsp/grav_engine.c:1145 |

| From | To | Signal | What | Code |
| --- | --- | --- | --- | --- |
| Stereo mix | x2 oversampling | audio, stereo | - | terykons/dsp/grav_engine.c:1010 |
| x2 oversampling | DRIVE | audio, stereo | - | terykons/dsp/grav_engine.c:1016 |
| DRIVE | WARMTH | audio, stereo | - | terykons/dsp/grav_engine.c:1018 |
| WARMTH | MIX | audio, stereo | - | terykons/dsp/grav_engine.c:1019 |
| x2 oversampling | MIX | audio, stereo | dry | terykons/dsp/grav_engine.c:1019 |
| MIX | Back to 44.1 kHz | audio, stereo | - | terykons/dsp/grav_engine.c:1022 |
| Back to 44.1 kHz | To GLUE | audio, stereo | - | terykons/dsp/grav_engine.c:1030 |

- DRIVE 0 or MIX 0: passed by untouched (terykons/dsp/grav_engine.c:983). Below DRIVE 33 the wet share is also lowered, by 3 x DRIVE (terykons/dsp/grav_engine.c:981).
- Same knob, two names: MIX on the MASTER page (terykons/app/voices.c:174), BLEND in the MAP of LIVE (terykons/app/live_controls.c:7). The song keeps DRIVE 0, WARMTH 40, MIX 75 as it comes (read in the simulator).

<a id="d15"></a>

## 15. GLUE compressor

Diagram `glue`. A compressor on the whole mix: one gain for both sides.

| # | Block | Kind | Mono or stereo | Parameters | What it does | Code |
| --- | --- | --- | --- | --- | --- | --- |
| 1 | From MASTER saturation | input | stereo | - | - | terykons/dsp/bus.inc:198 |
| 2 | Lows held back, 110 Hz | detector | stereo | - | In the detector only. | terykons/dsp/bus.inc:67 |
| 3 | Peak of the louder side, every 8 samples | detector | mono | - | - | terykons/dsp/bus.inc:69 |
| 4 | ATTACK, hold, RELEASE | control | - | ATTACK, RELEASE | ATTACK 0.1 to 30 ms, RELEASE 0.1 to 1.2 s; AUTO: 80 ms, held up by a slow level of 0.3 s and 1.2 s. The hold is about 10 ms. | terykons/dsp/bus.inc:72 |
| 5 | Threshold, ratio, 10 dB knee | control | - | GLUE | GLUE 1 to 100: threshold -10.7 to -26.5 dB, ratio 2:1 to 3:1. | terykons/dsp/bus.inc:56, terykons/dsp/bus.inc:85 |
| 6 | Make-up, automatic | control | - | GLUE, ATTACK | - | terykons/dsp/bus.inc:59 |
| 7 | MIX | control | - | MIX | Mixed in the gain: 0 leaves the sound as it is. | terykons/dsp/bus.inc:87 |
| 8 | One gain, both sides | process | stereo | - | - | terykons/dsp/bus.inc:89 |
| 9 | Gauge (dB taken off) | output | - | - | - | terykons/dsp/bus.inc:101 |
| 10 | To EQ | output | stereo | - | - | terykons/dsp/bus.inc:202 |

| From | To | Signal | What | Code |
| --- | --- | --- | --- | --- |
| From MASTER saturation | Lows held back, 110 Hz | audio, stereo | - | terykons/dsp/bus.inc:67 |
| Lows held back, 110 Hz | Peak of the louder side, every 8 samples | audio, stereo | - | terykons/dsp/bus.inc:69 |
| Peak of the louder side, every 8 samples | ATTACK, hold, RELEASE | control | dB | terykons/dsp/bus.inc:71 |
| ATTACK, hold, RELEASE | Threshold, ratio, 10 dB knee | control | - | terykons/dsp/bus.inc:85 |
| Threshold, ratio, 10 dB knee | Make-up, automatic | control | - | terykons/dsp/bus.inc:59 |
| Make-up, automatic | MIX | control | - | terykons/dsp/bus.inc:87 |
| Threshold, ratio, 10 dB knee | Gauge (dB taken off) | control | - | terykons/dsp/bus.inc:86 |
| MIX | One gain, both sides | control | - | terykons/dsp/bus.inc:90 |
| From MASTER saturation | One gain, both sides | audio, stereo | - | terykons/dsp/bus.inc:91 |
| One gain, both sides | To EQ | audio, stereo | - | terykons/dsp/bus.inc:91 |

- The slope is 0.5 + 0.167 x GLUE (terykons/dsp/bus.inc:56), that is 2:1 rising to 3:1 (derived). The comment in the code says 2:1 to 4:1 (terykons/dsp/bus.inc:12); the comment is wrong.
- As it comes: OFF, ATTACK 10 ms, RELEASE AUTO, MIX 100 % (terykons/dsp/bus.h:13). OFF is not run (terykons/dsp/bus.inc:187).

<a id="d16"></a>

## 16. EQ

Diagram `eq`. Three bands in a row, after GLUE.

| # | Block | Kind | Mono or stereo | Parameters | What it does | Code |
| --- | --- | --- | --- | --- | --- | --- |
| 1 | From GLUE | input | stereo | - | - | terykons/dsp/bus.inc:202 |
| 2 | LOW | process | stereo | LOW | Shelf at 120 Hz. | terykons/dsp/bus.h:14, terykons/dsp/bus.inc:124 |
| 3 | MID | process | stereo | MID, MID FREQ | Bell, Q 0.8, 200 Hz to 5 kHz, 1 kHz as it comes. | terykons/dsp/bus.inc:117, terykons/dsp/bus.inc:8 |
| 4 | HIGH | process | stereo | HIGH | Shelf at 7 kHz. | terykons/dsp/bus.h:15, terykons/dsp/bus.inc:124 |
| 5 | To the DJ filter | output | stereo | - | - | terykons/dsp/grav_engine.c:1148 |

| From | To | Signal | What | Code |
| --- | --- | --- | --- | --- |
| From GLUE | LOW | audio, stereo | - | terykons/dsp/bus.inc:223 |
| LOW | MID | audio, stereo | - | terykons/dsp/bus.inc:223 |
| MID | HIGH | audio, stereo | - | terykons/dsp/bus.inc:223 |
| HIGH | To the DJ filter | audio, stereo | - | terykons/dsp/bus.inc:223 |

- Each band -12 to +12 dB in steps of 0.5 dB (terykons/dsp/bus.h:11); at 0 dB it is not run (terykons/dsp/bus.inc:204). The shelves are 12 dB an octave with Q 0.71 (terykons/dsp/bus.inc:124). A turn glides: 12 dB in about 0.12 s (terykons/dsp/bus.inc:212).

<a id="d17"></a>

## 17. Master chain

Diagram `master_chain`. Everything after the mix, in order, and where each output leaves it.

| # | Block | Kind | Mono or stereo | Parameters | What it does | Code |
| --- | --- | --- | --- | --- | --- | --- |
| 1 | Dry + effect | mixer | stereo | - | - | terykons/dsp/grav_engine.c:1115 |
| 2 | MASTER saturation | process | stereo | DRIVE, WARMTH, MIX | - | terykons/dsp/grav_engine.c:1143 |
| 3 | GLUE | process | stereo | GLUE, ATTACK, RELEASE, MIX | - | terykons/dsp/bus.inc:187 |
| 4 | EQ | process | stereo | LOW, MID, HIGH, MID FREQ | - | terykons/dsp/bus.inc:202 |
| 5 | LIVE DJ FILTER | process | stereo | FILTER | Low-pass to 46 Hz, high-pass to 8.4 kHz, 12 dB; centre: not run. | terykons/dsp/grav_engine.c:1148 |
| 6 | USB level and limiter | process | stereo | - | -6 dB, then the same curve as the main limiter. | terykons/dsp/grav_engine.c:1048 |
| 7 | USB 1-2 | output | stereo | - | - | terykons/dsp/grav_engine.c:1051 |
| 8 | MASTER knob | process | stereo | MASTER | Its position squared; glides. | base/device/main_fm1.c:108, terykons/dsp/grav_engine.c:1628 |
| 9 | Soft limiter | process | stereo | - | Straight up to -6 dB, then bends toward full scale and never reaches it. | terykons/dsp/grav_engine.c:1253 |
| 10 | Metronome click | source | mono | METRONOME | Louder on the first of the bar; at MASTER. | terykons/app/render.c:118 |
| 11 | Clamp at full scale | process | stereo | - | Only while a click sounds. | terykons/app/render.c:149 |
| 12 | Mute (PANIC, update) | process | stereo | - | - | terykons/app/render.c:357 |
| 13 | Computer's audio | input | stereo | - | - | base/bsp/chip/usb.c:4019 |
| 14 | MASTER (squared) | process | stereo | MASTER | - | base/device/uac_mix.h:51 |
| 15 | Sum, no clamp | mixer | stereo | - | - | base/bsp/chip/usb.c:4053 |
| 16 | One block kept ahead | process | stereo | - | 5.8 ms. | base/device/main_fm1.c:214 |
| 17 | DAC | output | stereo | - | - | base/bsp/boards/fm1/fm1_audio.h:54 |

| From | To | Signal | What | Code |
| --- | --- | --- | --- | --- |
| Dry + effect | MASTER saturation | audio, stereo | - | terykons/dsp/grav_engine.c:1143 |
| MASTER saturation | GLUE | audio, stereo | - | terykons/dsp/grav_engine.c:1145 |
| GLUE | EQ | audio, stereo | - | terykons/dsp/bus.inc:223 |
| EQ | LIVE DJ FILTER | audio, stereo | - | terykons/dsp/grav_engine.c:1149 |
| LIVE DJ FILTER | USB level and limiter | audio, stereo | - | terykons/dsp/grav_engine.c:1051 |
| USB level and limiter | USB 1-2 | audio, stereo | - | terykons/dsp/grav_engine.c:1051 |
| LIVE DJ FILTER | MASTER knob | audio, stereo | - | terykons/dsp/grav_engine.c:1629 |
| MASTER knob | Soft limiter | audio, stereo | - | terykons/dsp/grav_engine.c:1629 |
| Soft limiter | Clamp at full scale | audio, stereo | - | terykons/app/render.c:148 |
| Metronome click | Clamp at full scale | audio, mono | - | terykons/app/render.c:148 |
| Clamp at full scale | Mute (PANIC, update) | audio, stereo | - | terykons/app/render.c:357 |
| Mute (PANIC, update) | Sum, no clamp | audio, stereo | - | base/device/main_fm1.c:143 |
| Computer's audio | MASTER (squared) | audio, stereo | - | base/bsp/chip/usb.c:4019 |
| MASTER (squared) | Sum, no clamp | audio, stereo | - | base/bsp/chip/usb.c:4053 |
| Sum, no clamp | One block kept ahead | audio, stereo | - | base/device/main_fm1.c:215 |
| One block kept ahead | DAC | audio, stereo | - | base/device/audio_commit.c:18 |

- With MASTER full, a full-velocity voice is set to -12 dB (0.25 of full scale (terykons/dsp/grav_engine.c:10)) times the level of its engine; a kick peaked at -7 dB (measured). The limiter starts to bend at -6 dB (terykons/dsp/grav_engine.c:12).
- The last sum has no limiter. In the simulator a chord at MASTER full with a near full-scale square wave from the computer reached +1.4 dB over full scale (measured); the computer alone gave -0.2 dB. What the FM-1 does with a value over 24 bits is not confirmed: the I2S takes the low 24 bits (base/bsp/boards/fm1/fm1_audio.h:5), so it may wrap round.

<a id="d18"></a>

## 18. USB audio

Diagram `usb_audio`. There is one mode: always ten inputs to the computer and two outputs from it. 44,100 Hz, 16-bit, both ways.

| # | Block | Kind | Mono or stereo | Parameters | What it does | Code |
| --- | --- | --- | --- | --- | --- | --- |
| 1 | Mix after the DJ filter | input | stereo | - | - | terykons/dsp/grav_engine.c:1051 |
| 2 | Tracks after the sidechain, each summed | input | 8 mono | - | - | terykons/dsp/grav_engine.c:1054 |
| 3 | -6 dB and soft limiter, each channel | process | 10 mono | - | - | terykons/dsp/grav_engine.c:1048 |
| 4 | Block of 256 frames | memory | 10 mono | - | Filled only while a computer records. | base/bsp/chip/usb.c:3139 |
| 5 | Resampler to the computer's clock | process | 10 mono | - | 44,117.6 to 44,100 Hz, on the second core. | base/device/plat_fm1.c:509, base/bsp/chip/usb.c:2957 |
| 6 | Ring, about 10 ms | memory | 10 mono | - | - | base/bsp/chip/usb.c:455, base/bsp/chip/usb.c:2916 |
| 7 | USB, 44 or 45 frames a ms | transport | 10 mono | - | - | base/bsp/chip/usb.c:968, base/bsp/chip/usb.c:416 |
| 8 | Computer: inputs 1 to 10 | output | 10 mono | - | 1-2 the mix; 3 S1, 4 S2, 5 S3, 6 S4, 7 D1, 8 D2, 9 D3, 10 D4. | base/bsp/chip/usb.c:1065 |
| 9 | Computer: outputs 1-2 | input | stereo | - | - | base/bsp/chip/usb.c:1037 |
| 10 | Ring, about 11.6 ms | memory | stereo | - | - | base/bsp/chip/usb.c:565 |
| 11 | Resampler to the FM-1's clock | process | stereo | - | - | base/bsp/chip/usb.c:4039 |
| 12 | Speaker, headphones, at MASTER | output | stereo | MASTER | - | base/device/uac_mix.h:51 |

| From | To | Signal | What | Code |
| --- | --- | --- | --- | --- |
| Mix after the DJ filter | -6 dB and soft limiter, each channel | audio, stereo | - | terykons/dsp/grav_engine.c:1051 |
| Tracks after the sidechain, each summed | -6 dB and soft limiter, each channel | audio, 8 mono | - | terykons/dsp/grav_engine.c:1070 |
| -6 dB and soft limiter, each channel | Block of 256 frames | audio, 10 mono | - | terykons/app/render.c:330 |
| Block of 256 frames | Resampler to the computer's clock | audio, 10 mono | - | base/device/plat_fm1.c:515 |
| Resampler to the computer's clock | Ring, about 10 ms | audio, 10 mono | - | base/bsp/chip/usb.c:3507 |
| Ring, about 10 ms | USB, 44 or 45 frames a ms | audio, 10 mono | - | base/bsp/chip/usb.c:3863 |
| USB, 44 or 45 frames a ms | Computer: inputs 1 to 10 | audio, 10 mono | - | base/bsp/chip/usb.c:1065 |
| Computer: outputs 1-2 | Ring, about 11.6 ms | audio, stereo | - | base/bsp/chip/usb.c:1038 |
| Ring, about 11.6 ms | Resampler to the FM-1's clock | audio, stereo | - | base/bsp/chip/usb.c:4049 |
| Resampler to the FM-1's clock | Speaker, headphones, at MASTER | audio, stereo | - | base/bsp/chip/usb.c:4053 |

- On the tracks' inputs: VOL, mixer FILTER and SIDECHAIN are in; PAN, SPREAD, WIDTH, the effect, MASTER saturation, GLUE, EQ, the DJ filter and the MASTER knob are not. Measured: DRIVE, GLUE, EQ and the DJ filter change 1-2 and leave 3-10 as they were.
- Never on USB: the metronome (measured: silent on all ten while it clicks on the main output) and the sound the computer plays (base/bsp/chip/usb.c:3514).
- The settings still hold a byte called usb_audio from the time there were two modes (terykons/app/state.c:116); nothing uses it. Older texts that speak of STEREO and MULTI are out of date.

<a id="d19"></a>

## 19. Sequencer to voices and MIDI out

Diagram `sequencer_out`. Each block the sequencer writes a list of events, sorted by their place in the block. The render is cut at every note and lock, so the sound starts there. MIDI out is queued at the same moment but leaves in one go.

| # | Block | Kind | Mono or stereo | Parameters | What it does | Code |
| --- | --- | --- | --- | --- | --- | --- |
| 1 | Step clock | clock | - | TEMPO | Its own tempo, the MIDI clock in, or Link. | terykons/seq/seq.c:510, terykons/seq/seq.c:1360 |
| 2 | Pattern: steps, notes, locks | memory | - | - | - | terykons/seq/seq.c:842 |
| 3 | Arpeggiator (synth tracks) | process | - | MODE, RATE, OCTAVES, GATE, HOLD | - | terykons/seq/seq.c:1181, terykons/seq/seq.c:1230 |
| 4 | Event list, 24-sample grid | process | - | - | OFF, STOP, START, CLOCK, LOCK, ON, BEAT at the same place. | terykons/seq/seq.c:1319, terykons/seq/seq.h:173 |
| 5 | Render cut at each event | process | - | - | - | terykons/app/render.c:311 |
| 6 | Locks, step sound | control | - | - | - | terykons/app/render.c:68 |
| 7 | Voices | source | mono | - | - | terykons/app/render.c:44 |
| 8 | CHANNEL of the track | decision | - | CHANNEL | OFF: no notes out. | terykons/app/render.c:41 |
| 9 | CLOCK OUT or IN+OUT | decision | - | CLOCK | - | terykons/app/render.c:105 |
| 10 | USB MIDI out | output | - | - | - | base/device/plat_fm1.c:626 |
| 11 | Bluetooth MIDI out | output | - | - | - | base/device/plat_fm1.c:630 |
| 12 | Metronome | output | mono | METRONOME | - | terykons/app/render.c:349 |

| From | To | Signal | What | Code |
| --- | --- | --- | --- | --- |
| Step clock | Pattern: steps, notes, locks | clock | a 16th | terykons/seq/seq.c:1364 |
| Pattern: steps, notes, locks | Event list, 24-sample grid | control | notes, locks | terykons/seq/seq.c:691, terykons/seq/seq.c:718 |
| Pattern: steps, notes, locks | Arpeggiator (synth tracks) | control | notes held for the step | terykons/seq/seq.c:697 |
| Step clock | Arpeggiator (synth tracks) | clock | 24 ticks a quarter | terykons/seq/seq.c:1217 |
| Arpeggiator (synth tracks) | Event list, 24-sample grid | control | notes | terykons/seq/seq.c:1171 |
| Event list, 24-sample grid | Render cut at each event | control | - | terykons/app/render.c:320 |
| Render cut at each event | Locks, step sound | control | - | terykons/app/render.c:68 |
| Render cut at each event | Voices | control | - | terykons/app/render.c:44 |
| Render cut at each event | CHANNEL of the track | midi | note on, off | terykons/app/render.c:52 |
| CHANNEL of the track | USB MIDI out | midi | - | terykons/app/render.c:53 |
| CHANNEL of the track | Bluetooth MIDI out | midi | - | terykons/app/render.c:53 |
| Event list, 24-sample grid | CLOCK OUT or IN+OUT | clock | 24 clocks a quarter, start, stop | terykons/seq/seq.c:1392 |
| CLOCK OUT or IN+OUT | USB MIDI out | clock | - | terykons/app/render.c:107 |
| CLOCK OUT or IN+OUT | Bluetooth MIDI out | clock | - | terykons/app/render.c:107 |
| Event list, 24-sample grid | Metronome | control | a beat | terykons/app/render.c:349 |

- MIDI out is polled only outside the render (base/device/main_fm1.c:363), so what one block holds goes out together: up to 5.8 ms of jitter, about 6 to 17 ms before the same step is heard from the FM-1 (derived).
- While the FM-1 follows a MIDI clock in, it sends no clock, start or stop (terykons/seq/seq.c:973), (terykons/seq/seq.c:1389), (terykons/seq/seq.c:981).
- A step sends its velocity and notes, never its locks: no control change goes out (terykons/app/render.c:52).

<a id="d20"></a>

## 20. Step evaluation: SPEED, COND, MICRO, RATCHET

Diagram `step_timing`. What happens to one step of one track, in the order the code asks.

| # | Block | Kind | Mono or stereo | Parameters | What it does | Code |
| --- | --- | --- | --- | --- | --- | --- |
| 1 | Pattern end: next pattern or song row in | decision | - | - | At the length of the pattern. | terykons/seq/seq.c:873 |
| 2 | SPEED | decision | - | SPEED | A step every 1, 2, 4 or 8 sixteenths. | terykons/seq/seq.c:912 |
| 3 | Next step; round + 1 at the end | process | - | LENGTH | - | terykons/seq/seq.c:918 |
| 4 | Just recorded live? | decision | - | - | Heard already: skipped once. | terykons/seq/seq.c:926 |
| 5 | Played early by MICRO? | decision | - | MICRO | - | terykons/seq/seq.c:934 |
| 6 | No note and no locks, or muted? | decision | - | MUTE | Nothing happens. | terykons/seq/seq.c:946 |
| 7 | COND | decision | - | COND | 5 to 95 %, A:B, 1ST, NOT 1ST, FILL, NOT FILL. Not met: neither note nor locks. | terykons/seq/seq.c:948, terykons/seq/seq.c:392 |
| 8 | Time = 16th + SWING + MICRO | process | - | SWING, MICRO | - | terykons/seq/seq.c:770 |
| 9 | Wait until then | process | - | - | MUTE is asked again. | terykons/seq/seq.c:785, terykons/seq/seq.c:737 |
| 10 | Locks, step sound, SLIDE | process | - | SLIDE | - | terykons/seq/seq.c:691 |
| 11 | Arpeggiator on? | decision | - | MODE | RATCHET is off then. | terykons/seq/seq.c:696 |
| 12 | Note on | process | - | - | - | terykons/seq/seq.c:718 |
| 13 | RATCHET repeats | process | - | RATCHET | 2, 3, 4, 6 or 8 over the length; notes only, no locks again. | terykons/seq/seq.c:792, terykons/seq/seq.c:753 |
| 14 | Note off | process | - | - | An eighth of a 16th before the end. | terykons/seq/seq.c:778 |
| 15 | Look ahead one step | process | - | - | Finds steps that MICRO puts before their 16th. | terykons/seq/seq.c:955, terykons/seq/seq.c:815 |

| From | To | Signal | What | Code |
| --- | --- | --- | --- | --- |
| Pattern end: next pattern or song row in | SPEED | control | - | terykons/seq/seq.c:908 |
| SPEED | Next step; round + 1 at the end | control | due | terykons/seq/seq.c:918 |
| Next step; round + 1 at the end | Just recorded live? | control | - | terykons/seq/seq.c:926 |
| Just recorded live? | Played early by MICRO? | control | no | terykons/seq/seq.c:934 |
| Played early by MICRO? | No note and no locks, or muted? | control | no | terykons/seq/seq.c:946 |
| No note and no locks, or muted? | COND | control | no | terykons/seq/seq.c:948 |
| COND | Time = 16th + SWING + MICRO | control | met | terykons/seq/seq.c:953 |
| Time = 16th + SWING + MICRO | Wait until then | control | later | terykons/seq/seq.c:785 |
| Time = 16th + SWING + MICRO | Locks, step sound, SLIDE | control | now | terykons/seq/seq.c:791 |
| Wait until then | Locks, step sound, SLIDE | control | - | terykons/seq/seq.c:752 |
| Locks, step sound, SLIDE | Arpeggiator on? | control | - | terykons/seq/seq.c:696 |
| Arpeggiator on? | Note on | control | no | terykons/seq/seq.c:708 |
| Note on | RATCHET repeats | control | - | terykons/seq/seq.c:792 |
| RATCHET repeats | Note on | control | - | terykons/seq/seq.c:752 |
| Note on | Note off | control | - | terykons/seq/seq.c:721 |
| Look ahead one step | COND | control | next step, one 16th early | terykons/seq/seq.c:834 |

- MICRO: -50 to +50 % of a 16th, on top of SWING. A step cannot be earlier than the 16th before it, and the first step after PLAY, or of a queued pattern, a chain or a song row, not before its beat (terykons/seq/seq.c:818).
- A step with locks and no note changes the sound of the note ringing (terykons/seq/seq.c:691), (terykons/app/render.c:93).
- RANDOM (the third page of ARP) is not a part of playing: turning it rewrites the notes, velocities, locks and ratchets of the pattern once (terykons/app/random.c:59). It must not stand in this chain.

<a id="d21"></a>

## 21. Parameter locks and step sounds

Diagram `locks_and_sounds`. Where the value of a knob comes from, for each span of sound.

| # | Block | Kind | Mono or stereo | Parameters | What it does | Code |
| --- | --- | --- | --- | --- | --- | --- |
| 1 | The track's own knob | control | - | - | What the page shows. The pattern may have its own (PATTERN: SOUND, MIXER). | terykons/app/render.c:399 |
| 2 | MIDI control change | control | - | - | Turns that knob; recording live on the selected track: a lock on the step playing. | terykons/app/cc.c:83 |
| 3 | Step sound | control | - | - | Replaces the track's sound: held step, then the step, then the whole-pattern sound. | terykons/app/voices.c:264 |
| 4 | Whole-pattern lock (ALL) | control | - | - | - | terykons/app/voices.c:282 |
| 5 | Step lock, SLIDE | control | - | SLIDE | SLIDE glides from the value sounding. | terykons/app/voices.c:276 |
| 6 | Lock of the step held under a finger | control | - | - | - | terykons/app/voices.c:290 |
| 7 | LIVE: scenes and macros | modulator | - | MORPH, FILTER, SPACE, HEAT | An offset; the result stays in 0 to 100. | terykons/app/performance.c:131 |
| 8 | LFO, ENV, DRIFT, bend, pressure | modulator | - | - | - | terykons/app/render.c:427 |
| 9 | What the voice plays | output | - | - | - | terykons/app/render.c:537 |

| From | To | Signal | What | Code |
| --- | --- | --- | --- | --- |
| MIDI control change | The track's own knob | control | - | terykons/app/cc.c:84 |
| MIDI control change | Step lock, SLIDE | control | recording live | terykons/app/cc.c:73 |
| The track's own knob | Step sound | control | - | terykons/app/render.c:399 |
| Step sound | Whole-pattern lock (ALL) | control | replaced by | terykons/app/voices.c:304 |
| Whole-pattern lock (ALL) | Step lock, SLIDE | control | replaced by | terykons/app/voices.c:299 |
| Step lock, SLIDE | Lock of the step held under a finger | control | replaced by | terykons/app/voices.c:297 |
| Lock of the step held under a finger | LIVE: scenes and macros | control | + offset | terykons/app/performance.c:134 |
| LIVE: scenes and macros | LFO, ENV, DRIFT, bend, pressure | modulation | - | terykons/app/render.c:425 |
| LFO, ENV, DRIFT, bend, pressure | What the voice plays | modulation | - | terykons/app/render.c:428 |

- Strongest last: own knob, step sound, ALL lock, step lock, the lock of the held step, LIVE, modulation.
- LIVE reaches VOL, SEND, PAN, TIMBRE, MORPH and DRIVE of all tracks, CUTOFF and RES of S1 to S4, HALL, TIME, ECHO, FEEDBACK, DRIVE, WARMTH, BLEND and the DJ FILTER (terykons/app/live_controls.c:6); not GLUE, EQ, GLO.
- A pattern holds 512 locks and 16 step sounds (terykons/app/voices.c:239). A step sound that is not ready in memory plays as the own sound (terykons/app/render.c:94).
- After a step, its locks and sound stay until the next step of the track (terykons/app/voices.c:209); after STOP until the track has rung out (terykons/app/render.c:203).

<a id="d22"></a>

## 22. The two cores

Diagram `dual_core`. The first core renders in the audio interrupt. The second does nothing but the jobs it is given.

| # | Block | Kind | Mono or stereo | Parameters | What it does | Code |
| --- | --- | --- | --- | --- | --- | --- |
| 1 | Audio interrupt, every 5.8 ms | core | - | - | - | base/device/main_fm1.c:203 |
| 2 | 1. Copy the last block to the DAC buffer | process | stereo | - | - | base/device/main_fm1.c:214 |
| 3 | 2. Wait for the USB job of the last block | process | - | - | - | base/device/main_fm1.c:102, base/device/plat_fm1.c:522 |
| 4 | 3. Keys, MIDI in, Link, sequencer | process | - | - | - | terykons/app/render.c:200 |
| 5 | 4. Share out the voices by their measured cost | decision | - | - | The dearest first, each to the core with less to do. | terykons/dsp/grav_engine.c:1525 |
| 6 | 5. Voices, first core | source | mono | - | - | terykons/dsp/grav_engine.c:1594 |
| 7 | 5. Voices, second core | source | mono | - | - | terykons/dsp/grav_engine.c:1179 |
| 8 | 6. Mix and effect, second core, one chunk behind | mixer | stereo | - | While HALL or ECHO runs. | terykons/dsp/grav_engine.c:1586, terykons/dsp/grav_engine.c:1181 |
| 9 | 6. Mix, first core, after all voices | mixer | stereo | - | While neither runs. | terykons/dsp/grav_engine.c:1576 |
| 10 | 7. MASTER and limiter, first core | process | stereo | MASTER | - | terykons/dsp/grav_engine.c:1626 |
| 11 | 8. USB resampler, second core | process | 10 mono | - | - | base/device/plat_fm1.c:515 |
| 12 | Second core fails | decision | - | - | That block is silent; then one core until power-off. | terykons/dsp/grav_engine.c:1598 |

| From | To | Signal | What | Code |
| --- | --- | --- | --- | --- |
| Audio interrupt, every 5.8 ms | 1. Copy the last block to the DAC buffer | control | - | base/device/main_fm1.c:214 |
| 1. Copy the last block to the DAC buffer | 2. Wait for the USB job of the last block | control | - | base/device/main_fm1.c:215 |
| 2. Wait for the USB job of the last block | 3. Keys, MIDI in, Link, sequencer | control | - | base/device/main_fm1.c:136 |
| 3. Keys, MIDI in, Link, sequencer | 4. Share out the voices by their measured cost | control | - | terykons/app/render.c:537 |
| 4. Share out the voices by their measured cost | 5. Voices, first core | control | - | terykons/dsp/grav_engine.c:1594 |
| 4. Share out the voices by their measured cost | 5. Voices, second core | control | job | terykons/dsp/grav_engine.c:1577, terykons/dsp/grav_engine.c:1592 |
| 5. Voices, first core | 6. Mix and effect, second core, one chunk behind | audio, mono | one chunk of 24 | terykons/dsp/grav_engine.c:1591 |
| 5. Voices, second core | 6. Mix and effect, second core, one chunk behind | audio, mono | one chunk of 24 | terykons/dsp/grav_engine.c:1591 |
| 5. Voices, first core | 6. Mix, first core, after all voices | audio, mono | whole block | terykons/dsp/grav_engine.c:1582 |
| 5. Voices, second core | 6. Mix, first core, after all voices | audio, mono | whole block | terykons/dsp/grav_engine.c:1580 |
| 6. Mix and effect, second core, one chunk behind | 7. MASTER and limiter, first core | audio, stereo | - | terykons/dsp/grav_engine.c:1629 |
| 6. Mix, first core, after all voices | 7. MASTER and limiter, first core | audio, stereo | - | terykons/dsp/grav_engine.c:1629 |
| 7. MASTER and limiter, first core | 8. USB resampler, second core | control | job | base/device/main_fm1.c:162 |
| 5. Voices, second core | Second core fails | control | no answer | terykons/dsp/grav_engine.c:1595 |

- "Mix" is the whole of effect_chunk: sidechain, PAN, WIDTH, SEND, HALL and ECHO, MASTER saturation, GLUE, EQ, DJ filter and the ten USB channels (terykons/dsp/grav_engine.c:1076).
- The second core starts only at power-on (base/device/cpu2.c:27), (terykons/app/settings.c:527). Without it everything runs on the first.

<a id="d23"></a>

## 23. MIDI routing

Diagram `midi_routing`. In from three ports, out to two. Nothing that comes in goes out again.

| # | Block | Kind | Mono or stereo | Parameters | What it does | Code |
| --- | --- | --- | --- | --- | --- | --- |
| 1 | USB in | input | - | - | - | base/device/plat_fm1.c:598 |
| 2 | TRS in, 31,250 baud | input | - | - | SysEx is dropped. | base/device/midi_uart.c:34 |
| 3 | Bluetooth in | input | - | - | - | base/device/plat_fm1.c:602 |
| 4 | Read at the start of each block | process | - | - | USB and TRS in the order they came, then Bluetooth. | terykons/app/render.c:270, terykons/app/midi.c:223 |
| 5 | IN: SELECTED or CHANNELS | decision | - | IN | CHANNELS: every track on that channel; none: the selected one. | terykons/app/midi.c:36 |
| 6 | Arpeggiator, if on | process | - | - | - | terykons/app/midi.c:238 |
| 7 | Voices | output | - | - | - | terykons/app/midi.c:239 |
| 8 | Bend, pressure, sustain | control | - | - | - | terykons/app/midi.c:283, terykons/app/midi.c:307, terykons/app/midi.c:314 |
| 9 | 13 control changes to knobs | control | - | - | - | terykons/app/midi.c:293, terykons/app/cc.c:12 |
| 10 | Program change 0 to 15: pattern | control | - | - | Any channel, any port. | terykons/app/midi.c:279 |
| 11 | CLOCK IN, and LINK not leading? | decision | - | CLOCK | - | terykons/app/midi.c:270 |
| 12 | Sequencer: clock, start, continue, stop | clock | - | - | - | terykons/app/midi.c:272 |
| 13 | Keys | input | - | - | - | terykons/app/keys.c:481 |
| 14 | CHANNEL of the track | decision | - | CHANNEL | - | terykons/app/midi.c:25 |
| 15 | USB out | output | - | - | - | base/device/plat_fm1.c:626 |
| 16 | Bluetooth out | output | - | - | - | base/device/plat_fm1.c:630 |

| From | To | Signal | What | Code |
| --- | --- | --- | --- | --- |
| USB in | Read at the start of each block | midi | - | base/device/plat_fm1.c:589 |
| TRS in, 31,250 baud | Read at the start of each block | midi | - | base/device/plat_fm1.c:589 |
| Bluetooth in | Read at the start of each block | midi | - | base/device/plat_fm1.c:602 |
| Read at the start of each block | IN: SELECTED or CHANNELS | midi | notes | terykons/app/midi.c:232 |
| IN: SELECTED or CHANNELS | Arpeggiator, if on | midi | - | terykons/app/midi.c:238 |
| Arpeggiator, if on | Voices | control | - | terykons/app/midi.c:239 |
| Read at the start of each block | Bend, pressure, sustain | midi | by IN too | terykons/app/midi.c:309 |
| Bend, pressure, sustain | Voices | control | - | terykons/app/render.c:439, terykons/app/render.c:508 |
| Read at the start of each block | 13 control changes to knobs | midi | by IN too | terykons/app/midi.c:298 |
| Read at the start of each block | Program change 0 to 15: pattern | midi | - | terykons/app/midi.c:280 |
| Read at the start of each block | CLOCK IN, and LINK not leading? | clock | - | terykons/app/midi.c:268 |
| CLOCK IN, and LINK not leading? | Sequencer: clock, start, continue, stop | clock | - | terykons/app/midi.c:273 |
| Keys | Voices | control | - | terykons/app/keys.c:489 |
| Keys | CHANNEL of the track | midi | notes, polyphonic pressure | terykons/app/keys.c:495, terykons/app/keys.c:551 |
| Sequencer: clock, start, continue, stop | CHANNEL of the track | midi | notes, arpeggios | terykons/app/render.c:52 |
| Sequencer: clock, start, continue, stop | USB out | clock | clock, start, stop | terykons/app/render.c:107 |
| Sequencer: clock, start, continue, stop | Bluetooth out | clock | the same | terykons/app/render.c:107 |
| CHANNEL of the track | USB out | midi | - | base/device/plat_fm1.c:626 |
| CHANNEL of the track | Bluetooth out | midi | - | base/device/plat_fm1.c:630 |

- Who leads the tempo: Link, if LINK is on and its network is up (terykons/app/midi.c:270), (terykons/app/link.c:244); else a MIDI clock in, if CLOCK is IN or IN+OUT; else the TEMPO of the song or the pattern (terykons/seq/seq.c:510). Half a second without a clock and the own tempo takes over (terykons/seq/seq.c:1349).
- As it comes: S1 to S4 on channels 1 to 4, D1 to D4 on 5 to 8, IN SELECTED, CLOCK IN+OUT (terykons/app/settings.c:53). There is no choice of port: every port is always on (Bluetooth once BT is on).
- Control changes in: 1 LFO DEPTH, 7 VOL, 10 PAN, 16 to 18 OSC K1 to K3 (drums TUNE, DECAY, TONE), 71 RESONANCE, 72 RELEASE, 73 ATTACK, 74 CUTOFF, 75 DECAY, 76 LFO RATE, 91 SEND (terykons/app/cc.c:12). None goes out.
- A key goes out as it is pressed only while the arpeggiator of the track is off; else the notes of the arpeggio go out (terykons/app/keys.c:490).

<a id="d24"></a>

## 24. Bluetooth MIDI

Diagram `bluetooth_midi`. The FM-1 is the device; one computer or phone connects to it. The same messages as over USB, both ways. No sound goes over Bluetooth.

| # | Block | Kind | Mono or stereo | Parameters | What it does | Code |
| --- | --- | --- | --- | --- | --- | --- |
| 1 | GLO, BT: BLUETOOTH | control | - | BLUETOOTH | Off as it comes. | terykons/app/ble.c:24 |
| 2 | Radio | transport | - | - | - | base/device/radio.c:465 |
| 3 | Computer or phone | external | - | - | One at a time. | base/include/plat.h:73 |
| 4 | Notes, control changes: at once | process | - | - | - | base/device/radio.c:541 |
| 5 | Clock, start, stop: held to the time they were sent | process | - | - | Up to 120 ms, so that ticks bunched by the radio come evenly. | base/device/radio.c:522, base/device/ble_clock.c:20 |
| 6 | MIDI in | process | - | - | - | terykons/app/midi.c:223 |
| 7 | MIDI out | process | - | - | Keys, sequencer, arpeggios, clock. | base/device/plat_fm1.c:629 |

| From | To | Signal | What | Code |
| --- | --- | --- | --- | --- |
| GLO, BT: BLUETOOTH | Radio | control | on, off | terykons/app/ble.c:31 |
| Computer or phone | Radio | midi | - | base/device/radio.c:533 |
| Radio | Notes, control changes: at once | midi | - | base/device/radio.c:542 |
| Radio | Clock, start, stop: held to the time they were sent | clock | - | base/device/radio.c:538 |
| Notes, control changes: at once | MIDI in | midi | - | base/device/radio.c:556 |
| Clock, start, stop: held to the time they were sent | MIDI in | clock | - | base/device/radio.c:550 |
| MIDI out | Radio | midi | - | base/device/plat_fm1.c:630 |
| Radio | Computer or phone | midi | - | base/device/plat_fm1.c:540 |

- Name on the air: Terykons and four hexadecimal digits (base/device/radio.c:326). No pairing (terykons/app/ble.c:3).
- A MIDI clock over Bluetooth is steady but later than over USB; for tempo use the cable or Link (derived from the hold (base/device/ble_clock.c:11)).
- When the link drops, the notes it held are let go (terykons/app/midi.c:182).

<a id="d25"></a>

## 25. Ableton Link

Diagram `link`. Tempo, beat and start/stop shared on a network. No sound, no notes. OVER picks one of three networks; only one at a time.

| # | Block | Kind | Mono or stereo | Parameters | What it does | Code |
| --- | --- | --- | --- | --- | --- | --- |
| 1 | Ableton Live, apps | external | - | - | - | base/link/link.h:4 |
| 2 | Other FM-1s | external | - | - | - | terykons/app/link.c:2 |
| 3 | USB CABLE: network adapter | network | - | OVER | The FM-1 and the computer it is plugged into. | terykons/app/link.c:140, terykons/app/link.c:155 |
| 4 | WI-FI: a router, 2.4 GHz | network | - | OVER | Up to four networks kept; given from the site over USB. | terykons/app/link.c:146 |
| 5 | OWN WI-FI: the FM-1's access point | network | - | OVER | 192.168.4.1; up to four others join; their Link messages are passed on to one another. No Internet. | terykons/app/link.c:146, base/device/wifi_own_ap.c:26 |
| 6 | Link session: tempo, beat, start/stop, peers | clock | - | LINK | Up to 8 others are counted. | base/link/link.h:20, terykons/app/link.c:278 |
| 7 | TEMPO | control | - | TEMPO | Both ways. The FM-1 shows and sets whole BPM, 30 to 300; it plays the exact tempo of the session. | terykons/app/link.c:297 |
| 8 | Bar of 4 beats | clock | - | - | Steps are eased onto the beat, 1/16 of the error a block; a jump if over 1/8 of a step off. | terykons/app/link.c:19, terykons/app/link.c:372 |
| 9 | PLAY, STOP | control | - | PLAY | With others: at the next bar. Alone: at once. | terykons/app/link.c:191, terykons/app/link.c:309 |
| 10 | Sequencer | process | - | - | - | terykons/seq/seq.c:512 |
| 11 | MIDI clock out | output | - | CLOCK | Goes on, on the time of the session. | terykons/app/link.c:411 |

| From | To | Signal | What | Code |
| --- | --- | --- | --- | --- |
| Ableton Live, apps | USB CABLE: network adapter | network | - | terykons/app/link.c:155 |
| Ableton Live, apps | WI-FI: a router, 2.4 GHz | network | - | terykons/app/link.c:156 |
| Ableton Live, apps | OWN WI-FI: the FM-1's access point | network | - | base/device/wifi_own_ap.c:20 |
| Other FM-1s | WI-FI: a router, 2.4 GHz | network | - | terykons/app/link.c:156 |
| Other FM-1s | OWN WI-FI: the FM-1's access point | network | - | base/device/wifi_own_ap.c:20 |
| USB CABLE: network adapter | Link session: tempo, beat, start/stop, peers | network | UDP multicast 224.76.78.75:20808 | base/link/link.h:20 |
| WI-FI: a router, 2.4 GHz | Link session: tempo, beat, start/stop, peers | network | UDP multicast 224.76.78.75:20808 | base/link/link.h:20 |
| OWN WI-FI: the FM-1's access point | Link session: tempo, beat, start/stop, peers | network | UDP multicast 224.76.78.75:20808 | base/link/link.h:20 |
| Link session: tempo, beat, start/stop, peers | TEMPO | clock | - | terykons/app/link.c:303 |
| TEMPO | Link session: tempo, beat, start/stop, peers | clock | - | terykons/app/link.c:299 |
| Link session: tempo, beat, start/stop, peers | Bar of 4 beats | clock | - | terykons/app/link.c:256 |
| Link session: tempo, beat, start/stop, peers | PLAY, STOP | clock | - | terykons/app/link.c:318 |
| PLAY, STOP | Link session: tempo, beat, start/stop, peers | clock | - | terykons/app/link.c:203, terykons/app/link.c:336 |
| Bar of 4 beats | Sequencer | clock | - | terykons/app/link.c:415 |
| PLAY, STOP | Sequencer | clock | - | terykons/app/link.c:384 |
| TEMPO | Sequencer | clock | - | terykons/app/link.c:272 |
| Sequencer | MIDI clock out | clock | - | terykons/seq/seq.c:1392 |

- The FM-1 places a step 11.6 ms ahead, the two blocks its sound takes, so that it is heard on the beat (terykons/app/link.c:20).
- A MIDI clock coming in is not followed while Link leads (terykons/app/midi.c:270), (terykons/app/link.c:243).
- Several FM-1s: all on one router, or one with OWN WI-FI and the others joining it as WI-FI. USB CABLE reaches only the computer (from the code; whether the computer passes Link on between two cables is not confirmed).
- Only the simulator and the protocol were checked here. The notes of the project say Live itself, a router, a phone, Windows and Linux were still untested at 1.6.0.

<a id="d26"></a>

## 26. FM-1 with a DAW

Diagram `with_a_daw`. One USB cable carries sound, MIDI and, with LINK over USB CABLE, the network for Link.

| # | Block | Kind | Mono or stereo | Parameters | What it does | Code |
| --- | --- | --- | --- | --- | --- | --- |
| 1 | FM-1: tracks and mix | source | 10 mono | - | - | terykons/dsp/grav_engine.c:1046 |
| 2 | FM-1: sequencer | process | - | - | - | terykons/app/render.c:285 |
| 3 | FM-1: speaker, headphones | output | stereo | MASTER | - | base/device/uac_mix.h:51 |
| 4 | DAW: audio inputs 1 to 10 | input | 10 mono | - | 1-2 mix, 3 to 6 S1 to S4, 7 to 10 D1 to D4. | base/bsp/chip/usb.c:1065 |
| 5 | DAW: audio outputs 1-2 | output | stereo | - | - | base/bsp/chip/usb.c:1037 |
| 6 | DAW: MIDI to the FM-1 | output | - | IN, CLOCK | Notes, control changes, clock. | terykons/app/midi.c:223 |
| 7 | DAW: MIDI from the FM-1 | input | - | CHANNEL, CLOCK | Notes on 1 to 8, clock, start, stop. | terykons/app/render.c:53 |
| 8 | DAW: Link | clock | - | LINK | - | terykons/app/link.c:155 |

| From | To | Signal | What | Code |
| --- | --- | --- | --- | --- |
| FM-1: tracks and mix | DAW: audio inputs 1 to 10 | audio, 10 mono | 44.1 kHz, 16-bit | base/bsp/chip/usb.c:1065 |
| DAW: audio outputs 1-2 | FM-1: speaker, headphones | audio, stereo | 44.1 kHz, 16-bit | base/bsp/chip/usb.c:4053 |
| FM-1: tracks and mix | FM-1: speaker, headphones | audio, stereo | - | base/device/main_fm1.c:136 |
| FM-1: sequencer | DAW: MIDI from the FM-1 | midi | notes | terykons/app/render.c:53 |
| DAW: MIDI to the FM-1 | FM-1: tracks and mix | midi | notes, control changes | terykons/app/midi.c:239, terykons/app/cc.c:55 |
| DAW: MIDI to the FM-1 | FM-1: sequencer | clock | MIDI clock, unless LINK leads | terykons/app/midi.c:270 |
| FM-1: sequencer | DAW: MIDI from the FM-1 | clock | MIDI clock | terykons/app/render.c:107 |
| DAW: Link | FM-1: sequencer | clock | tempo, beat, start/stop, both ways | terykons/app/link.c:278 |

- Pick one clock: Link, or the MIDI clock one way. With CLOCK at IN+OUT a DAW that sends clock leads and the FM-1 sends none back (terykons/seq/seq.c:1389).
- If the DAW plays its FM-1 inputs back through the FM-1, that sound is not recorded again (base/bsp/chip/usb.c:3514).
