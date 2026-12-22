# Where the manual and the code disagree: signal flow, effects, mixer, MIDI, USB, Link

Terykons 1.6.1 (commit 21cec54). Line numbers are of `terykons/docs/MANUAL.md` (EN) and `terykons/docs/MANUAL.uk.md` (UK) at that commit. The code is right in each case below; "measured" means in the simulator. The paths themselves are in `signal.md`.

## Wrong

| EN | UK | The manual says | The code does | Put instead |
| --- | --- | --- | --- | --- |
| 1652 | 1678 | Changing VOICES lets go of every note. | Only a track whose own voices move (its number, or its place in the row of four) loses its notes; the others sound on (terykons/synth/synth.c:189). Measured: a note held on S1 stayed while S2 went 1 to 0 and S3 1 to 2, and ended when S1 went 1 to 2. A comment in the code says the same as the manual (terykons/app/text.c:184). | Changing VOICES lets go of the notes of the tracks whose voices it moves; the others play on. |
| 789, 790 | 803 | The reverb's and the echo's tails spread over both sides. | Only the reverb is stereo. The echoes are the same on the left and the right (terykons/dsp/grav_fx.cpp:150). Measured with ECHO alone: no difference between the sides, sample for sample. | goes in unpanned, in the middle; the echoes come back in the middle and the reverb's tail spreads over both sides. |
| 802, 803 | 815, 816 | The effect's own width (HALL, TAPE, ECHO). | ECHO has no width; HALL has. TAPE is a colour and two knobs of the reverb; its wow moves both sides (terykons/dsp/grav_fx.cpp:295). | The reverb's own width is apart from it. |
| 1112 | 1131 | All tracks at one TEMPO and SWING. | One TEMPO; SWING is per track, or follows the pattern (terykons/seq/seq.c:517). Lines 1395 to 1397 of the manual say so themselves. | all at one TEMPO, each with its SWING |
| 627 | 634 | A drum's TUNE goes up to two octaves either way. | -25 to +25 semitones, 0.5 a detent: two octaves and a semitone (terykons/app/render.c:438). | up to 25 semitones either way |
| 1339 | 1360 | Only the first step after PLAY cannot be early. | The first step of a pattern that comes in from the queue, from a chain or from a row of a song cannot either: the look ahead stops at the end of the pattern while another waits (terykons/seq/seq.c:818). | The first step after PLAY, and of a pattern that comes in after another, cannot be early. |

## True in part, or easy to read wrongly

| EN | UK | The manual says | The code does | Put instead |
| --- | --- | --- | --- | --- |
| 748, 755, 1555, 1556 | 759, 766, 1581, 1582 | SEND is how much of the track goes through the effect; the rest goes past it, dry. | It reads as a crossfade. It is not: the dry sound is always whole and SEND sets only how much is added (terykons/dsp/grav_engine.c:1099), (terykons/dsp/grav_engine.c:1116). The code does split the sound in one path (terykons/dsp/grav_engine.c:1128), but the effect gives its input back with its own (terykons/dsp/grav_fx.cpp:300). Measured: SEND 0 is the dry sound sample for sample; from SEND 100 to 50 the echoes fall 6 dB and the dry sound does not move. | how much of it goes into the echo and the reverb. The track itself is always heard whole. |
| 104 | 105 | at the current master BLEND | The MASTER page calls this knob MIX (terykons/app/voices.c:174); only the MAP of LIVE calls it BLEND (terykons/app/live_controls.c:7). Nobody finds a BLEND on the MASTER page. | at the MIX of the MASTER page (BLEND in MAP) |
| 550 | 558 | SUB LEVEL, 0 to 100 % (as loud as the engine at full). | True at 100. The knob is squared, so 50 is a quarter, -12 dB (terykons/dsp/grav_engine.c:584). OUTPUT LEVEL does not turn the SUB down, as SUB is added after it (terykons/dsp/grav_engine.c:669). | add: 50 is a quarter as loud; OUTPUT LEVEL does not reach it |
| 1467, 1468 | 1489, 1490 | The notes and the clock sent leave about 12 ms before the own sound of the same step. | About 6 to 17 ms: what one block holds leaves together, once the render is over (base/device/main_fm1.c:363), so there is up to 5.8 ms of jitter (derived, not measured). | leave 6 to 17 ms before |
| 1649, 1650 | 1675, 1676 | MONO: back to the note held, without a new attack (legato). | Right as written (terykons/synth/synth.c:155), but it is the only legato there is: a new note played over a held one always starts a new attack (terykons/synth/synth.c:126). There is no LEGATO mode; a chapter must not promise one. | say that each new note starts its attack |
| 1850 | 1880 | The FM-1 runs at about 44,120 Hz by a Mac (0.045 % fast). | The clock is set to 24 MHz / 544 = 44,117.6 Hz, 0.040 % fast (base/bsp/boards/fm1/fm1_audio.h:54). The manual gives a measured figure, with the error of both crystals. Not a contradiction; use one figure and say which. | 44,117.6 Hz by design |
| 893, 908, 1821, 1822 | 913, 923, 1853 | The Bluetooth name is Terykons and four digits. | Four hexadecimal digits: letters A to F may be among them (base/device/radio.c:326). | four characters (0 to 9, A to F) |

## Bluetooth left out

| EN | UK | The manual says | The code does | Put instead |
| --- | --- | --- | --- | --- |
| 183, 184 | 184 | The last MIDI message, and where from (USB or TRS). | USB, BLE or TRS (terykons/app/text.c:107). | add Bluetooth |
| 1268 | 1290 | MIDI in's notes (USB or TRS) are recorded. | Bluetooth too (base/device/plat_fm1.c:602), (terykons/app/midi.c:232). | add Bluetooth |
| 1413 | 1436 | A MIDI program change (USB or TRS). | Any port, Bluetooth too (terykons/app/midi.c:279). | add Bluetooth |
| 1459, 1460 | 1481, 1482, 1483 | Over USB MIDI the sequencer sends its notes. | To USB and to Bluetooth at once (terykons/app/state.c:54), (terykons/app/render.c:53). | add Bluetooth |
| 1462 | 1484 | A MIDI clock coming in (USB or TRS) leads. | Bluetooth too (terykons/app/midi.c:268). Section 10 has it right. | add Bluetooth |

## Not in the manual, and worth knowing for the chapters and the diagrams

- **The computer's sound is added after the limiter and has no limiter of its own** (base/bsp/chip/usb.c:4053). The manual says it plays "at MASTER" (line 1848) and that a loud chord bends rather than clips (line 1652); with a DAW playing loudly on top, the sum can go over (+1.4 dB in the simulator). Worth a line: leave the DAW some room.
- **Where the DJ FILTER of LIVE sits:** last, after GLUE and EQ, and on USB 1-2 too, not on 3-10 (terykons/dsp/grav_engine.c:1148), (terykons/dsp/grav_engine.c:1165). Line 103 says only "the stereo master".
- **The order MASTER, GLUE, EQ** is told in two places (lines 1007 and 1013) but not as one chain, and the MASTER knob, the last in the chain, shares its name with the MASTER page. The manual should keep the two apart.
- **USB 1-2 does not follow the MASTER knob but has its own soft limiter** (terykons/dsp/grav_engine.c:1048); it starts to bend once the mix is at full scale, 6 dB later than the speaker does at MASTER full. The same limiter is on each track's input.
- **GLUE's figures:** 2:1 to 3:1, threshold -10.7 to -26.5 dB, a 10 dB knee, make-up by itself (terykons/dsp/bus.inc:56). The manual gives none.
- **The meters of the mixer read before the SIDECHAIN** (terykons/dsp/grav_engine.c:858): a ducked track's meter does not dip.
- **A silent (muted) track plays from the keys** (line 764), but not through its arpeggiator (terykons/seq/seq.c:1186): with ARP on, its keys are silent too. Measured both ways.
- **RETURN and ECHO:** RETURN is the AMOUNT of HALL (line 756, right), so RETURN at 0 leaves the echoes (terykons/app/mixer.c:55). Nothing in the mixer turns the echoes down for all tracks.
- **A fixed tone correction** sits between DRIVE and FILTER for some engines and the kicks (terykons/dsp/grav_engine.c:103). No knob; it need not be in the manual, but a diagram that claims to be complete has it.
- **Bluetooth clock in** is held back up to 120 ms so that it comes evenly (base/device/ble_clock.c:11). The manual says that messages come in bursts and a DAW smooths the clock (lines 1833 and 1834); for a clock coming in, the FM-1 smooths it, and is late by that much.
- **OWN WI-FI takes four others at most** (base/device/wifi_own_ap.c:26); LINK counts up to 8 (base/link/link.h:23). The manual gives neither.
- **The LFO is never restarted by a note** (terykons/synth/lfo.c:24) and moves in steps of up to 5.8 ms (terykons/app/render.c:409). The manual (lines 662 to 670) says neither.
- **Velocity on a drum acts twice,** on the hit (ACCENT) and on the level (terykons/dsp/grav_plaits.cpp:395), (terykons/dsp/grav_engine.c:829).

## Checked and right

Lines of the English manual that the code bears out:

- the order engine, SUB, DRIVE, FILTER, ENV (541 to 543)
- DETUNE 25, 50, 75 as 3, 12, 28 cents (590)
- the ranges of the LFO (664 to 670)
- PAN: constant power, +3 dB at a side (791)
- the mixer FILTER: 17.6 kHz to 46 Hz, 22 Hz to 8.4 kHz, after VOL, before PAN (822 to 827)
- SIDECHAIN: ranges, detection after VOL and FILTER, its effect on the mix, sends and USB inputs (840 to 848)
- MASTER after HALL and ECHO, then GLUE, then EQ, on 1-2 only (1007 to 1014)
- GLUE and EQ ranges (1018 to 1035)
- the click after the effect, at MASTER (1279)
- 12 to 17 ms from a key to its sound (1467)
- the echo's 1.1 s and the halving (1625)
- the effect as it comes: 0, 40, 55, DIGITAL, 70, 60, 0, 1/8., 35 (1629)
- POLY's order of taking voices (1647)
- the control changes, bend, pressure, pedal, 120, 121, 123 (1795 to 1812)
- no thru, no control changes out, no MIDI out jack (1815 to 1818)
- ten inputs and what each carries, 6 dB under, the click and the computer's sound left out (1839 to 1848)
- the four networks, FM1- and four characters, whole BPM, PLAY at the bar (942 to 956)
- the two cores (1886 to 1890) and which voice an overload takes (1911 to 1917)

## Not checked

- The Ukrainian manual was compared only at the lines given above; it has the same mistakes there. The rest of it was not read against the code.
- What the manual says of Macs, Live, routers and phones was not tried here.
- Latencies on a real FM-1 were not measured.
