# Terykons 0.90.0

The first release candidate for 1.0. It is about reliability only: nothing new to learn, and the patterns, sounds
and settings are saved as in 0.77.

## Fixed

- **The browser for every step keeps its own buttons.** Hold SEQ and turn PRESET: the browser opens for the whole
  pattern's sound of the track (ALL STEPS). With SEQ still held, OCT- puts the steps' sounds back and OCT+ shows every
  engine's sounds, as everywhere else in the browser. In 0.77 these two copied and pasted the track instead.

## Checked

- **What older versions saved loads as they read it.** Ten versions (0.45, 0.52, 0.58, 0.62, 0.67, 0.70, 0.72, 0.75,
  0.76, 0.77) each saved two patterns and the settings in the simulator. The patterns have steps, notes and lengths,
  engines, a user sound, the tempo and the mixer. Where the version had them, they also have locks, a condition,
  an ALL lock and a chain. 0.90 reads each flash image and finds every value as that version itself read it. The one
  exception is the manual's: a drum's BODY / CLEAN from settings before 0.61 starts at 0. The check is part of the
  repository (`terykons/tests/run_migrate_test.py`, ten images of about 1.5 KB).
- **34 simulated hours of random playing** in a build with AddressSanitizer and UndefinedBehaviorSanitizer. It covered
  keys and chords with velocity and pressure, buttons tapped and held, every knob, MIDI notes, controllers, bend,
  pressure and program changes, recording, and restarts. There was no memory error, no undefined behaviour and no
  failed check.
- **Three hours on an FM-1** playing a chain of nine of a user's patterns made from the demos, on 0.77.0 (its sound
  engines and sequencer are 0.90's but for the change below). It never restarted, the sound never broke up (no
  buffer missed) and the second core had no error; the longest block took 5,612 of its 5,804 µs. The overload
  protection took a voice about twice a minute, always around one pattern near the limit (the AMBIENT demo at 120
  BPM with drums added): at its changes and on its densest steps. Each pattern played alone for a minute, it took
  none. Ten more minutes of the chain on 0.90.0-test went the same way (17 voices taken, no buffer missed).

## The manual

- **Checked against the code, in English and Ukrainian.** About 45 places were corrected in both languages. A few of
  them: there are five demos, not four; a 6-OP FM bank has 18 DEEP pages; GLO has seven pages; SEL's pages keep
  their mute and solo keys in step mode; and the list of what SAVE keeps now includes the chain, MASTER, CHARACTER,
  SUB, UNISON, WIDTH, METRONOME and BT. Three DX sentences missing from the Ukrainian text are back.
- **Pictures:** the HALL and TAPE pages, which showed MASTER and HALL; the lake animation in today's look; a picture of
  the presets from 0.36 removed.
- **Newer FM-1s** (the M-VAVE logo under the screen): the manual and the site now say that their flash and screen
  are supported in the code, but Terykons has been tried on a first FM-1 only.

## Compatibility

- **Nothing changes in the files.** Patterns, sounds and settings are as in 0.77, so 0.77 reads everything 0.90 saves
  and going back is safe.
- Back up patterns and settings before installing.

## Performance and memory

- **A silent voice gets a new engine when it next plays.** When a track's engine changes (a preset, a step's sound,
  a pattern with sounds of its own), its sounding voices are built anew at once, as before; the silent ones now wait
  until they next play instead of all being built in the same block. The sound is the same, bit for bit: the five
  demos chained were recorded in the simulator before and after. Chaining the demos, the most voices built in one
  block went from 6 to 3. On the FM-1 chain above it did not change how often the protection took a voice.
- The effect and the sequencer are as in 0.77.0.
- **SRAM free: 12,240 bytes**, as in 0.77.

[Web installer](https://gravkode.github.io/gravkode-fm1/install/) · [Manual](https://gravkode.github.io/gravkode-fm1/manual/)

Stable build **D8E91B7D** passed 67 simulator scripts, the migration check and 1,228 dual-core comparisons. On the
FM-1, 0.77.0 played for three hours and a test build of this code (0.90.0-test, the same device identity) for ten
minutes.
