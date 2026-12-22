# Terykons 1.6.1: engines, parameters and factory sounds as the code has them

Every line number, of the code and of the manuals, is of commit 21cec54, the release; the tree has moved on since (`git show 21cec54:FILE` shows what is meant). Paths are from the repository's root. "Measured" means in the simulator (`terykons_host` built from that commit); nothing here was tried on an FM-1. The signal path, the effects, the mixer and MIDI routing are in `signal.md`; this file is about what makes and shapes a track's sound, and about the data files.

## Contents

- Findings that need a decision
- How the data is made
- Counts
- All engines
- What a note does to an engine
- What the OSC knobs do
- The engines' own controls, and AUTO
- The drums on D1 to D4
- Six-operator FM
- The synth filter
- CHARACTER, SUB, UNISON
- What modulates what
- Factory sounds
- Checks in the simulator
- Where MANUAL.md disagrees
- Not confirmed

## Findings that need a decision

1. **A note that never ends, CHIPTUNE.** With CLOCK ON and ENVELOPE at AUTO (one detent on the SHAPE page, from the engine as it comes) a note goes on after its key is let go. Measured: the same level 13.5 s later; CLOCK back to OFF ended it. The engine says that it has shaped the sound itself whenever it is clocked (terykons/vendor/plaits/dsp/engine2/chiptune_engine.cc:85), so ENV is not applied (terykons/dsp/grav_engine.c:828) and the voice sleeps only when it is silent (terykons/dsp/grav_engine.c:1675); but its own envelope runs only when ENVELOPE is not AUTO (terykons/vendor/plaits/dsp/engine2/chiptune_engine.cc:129). With ENVELOPE turned up it dies away (at its middle, 0, it would not, by the code; not played). No factory sound has CLOCK ON.
2. **The same, SPEECH.** REPLAY ON together with WORD BANK at VOWEL: a note goes on for good (measured 5 s after the key, no quieter). The cause is the same (terykons/vendor/plaits/dsp/engine/speech_engine.cc:129): phonemes have no envelope to replay. No factory sound does this.
3. **AUTO is easy to miss.** A control of an engine starts at AUTO. Turned left past 0 it is AUTO again, as the manual says; one detent more and it is at 49 (measured), because a turn from AUTO starts in the middle (terykons/app/params.c:597). A quick turn left to "reset" a knob therefore lands on a value more often than on AUTO.
4. **CHIPTUNE's arpeggio does not follow the tempo.** With CLOCK ON it moves one note for every note struck (terykons/vendor/plaits/dsp/engine2/chiptune_engine.cc:97). It is not a second ARP, and a lesson must not promise one.

A manual or a lesson that sends a beginner to CLOCK ON or REPLAY ON should wait until 1 and 2 are fixed. For CHIPTUNE it can say to turn ENVELOPE up first; for SPEECH, to choose a bank of words.

## How the data is made

`python3 docs/tools/dump_data.py` writes `docs/data/engines.json`, `params.json`, `presets.json`, `midi.json` and `fm_algorithms.json` (about 15 s; nothing else in the tree is touched). `--check` writes nothing and fails if the files are not what the firmware says; it passes. `--host PATH` also tries 21 knobs in a simulator that is already built.

- `docs/tools/dump_data.c` is compiled with the whole app as the simulator is, so it sees the firmware's own tables and functions. It taps the panel's buttons to reach each page, turns each knob to both its ends, writes down what the screen shows, and compares the state before and after to say what the knob belongs to (the track's sound, the pattern, the mixer, the effect, the settings). Each knob starts from a clean boot.
- Locks, CC numbers and LIVE targets come from the functions the firmware itself asks. The CC map was tried through the simulated MIDI input: 0, 64 and 127 set 0, 50 and 100.
- The 32 FM algorithms are run by a second small program over the vendored table, with the firmware's own opcodes.
- What no table holds (the kind of synthesis, what a message does, how far the LFO reaches) is written by hand in `dump_data.py`, nearly all of it tied to a pattern in the source: a pattern gone stops the run. That catches a line that was changed or removed, not a new one elsewhere that makes a statement untrue, and the short descriptions in `belongs_to` are tied only where they say what a pattern can have of its own. Read the hand-written part again for each release.

The files are of the tree as it stood on 2026-12-22, on its way to 1.7, not of 1.6.1. The generator took the changes in by itself: a snare's and a hat's SHAPE LEVEL is DRIVE OUT, LEFT DEPTH, RIGHT DEP, LEFT CURVE and RIGHT CURV are L DEPTH, R DEPTH, L CURVE and R CURVE (their `id` changed with them), and PATTERN's EFFECT has a third place, +MASTER. One hand-written statement had gone stale without stopping the run (that MASTER, GLUE and EQ are always the song's); it is corrected and tied to the source now. Run the generator again before the manual is closed.

Two things to know when using the files:

- The page name is what the screen shows, with one exception: FILTER is on the screen twice, so the mixer's is `MIXER FILTER` in `params.json` (`page_shown` has `FILTER`). HOME's four knobs are the TEMPO page's.
- `default` is a new FM-1 without the demos. A new FM-1 comes with the demos loaded, and their patterns bring sounds, effect and tempo of their own. For the drums and the MIDI channel the default depends on the track: `default_by_track`.

## Counts

| What | How many |
| --- | --- |
| Engines | 27: 24 on S1 to S4, 6 on D1 to D4, 3 of them on both |
| Synth voices | 4 for S1 to S4 together, and 1 for each drum track |
| Parameters | 337: 113 that are not an engine's own, 224 that are (168 on OSC and the extra pages, 42 of six-operator FM with an operator's counted once, 14 of the drums) |
| Can be locked on a step | 105 (an engine's K1 to K3 counted for each engine) |
| Have a CC | 85, through 13 CC numbers |
| Targets of LIVE's MAP | 64 |
| Factory sounds | 216 in the browser (168 for synth tracks, 48 for drum tracks) and 1 used by a step only (SHEVCHENKO, SPEECH) |
| Six-operator patches | 96, 32 in each of the three FM engines |
| User sounds | 64 slots |

## All engines

In ALGO's order (terykons/dsp/grav_plaits.cpp:104), then the three that only a drum track has. Cost is the firmware's own guide, 1 light to 5 heavy, measured on the simulator against WAVESHAPE's 3 (terykons/dsp/grav_plaits.cpp:536). Gain is what brings the engines to one loudness at their defaults (terykons/dsp/grav_plaits.cpp:61). Own controls are the ones on SHAPE, DETAIL and MIX.

| Engine | Tracks | Notes | Cost | Gain | Pages | Own controls | Factory sounds | Row |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| ANALOG | S1-S4 | free | 2 | 1 | 9 | 6 | synth 7 | terykons/dsp/grav_plaits.cpp:72 |
| WAVESHAPE | S1-S4 | free | 3 | 1 | 8 | 2 | synth 7 | terykons/dsp/grav_plaits.cpp:70 |
| FM 2-OP | S1-S4 | free | 5 | 1 | 8 | 4 | synth 7 | terykons/dsp/grav_plaits.cpp:71 |
| GRAIN | S1-S4 | free | 3 | 1.75 | 9 | 6 | synth 7 | terykons/dsp/grav_plaits.cpp:74 |
| ADDITIVE | S1-S4 | free | 4 | 1.55 | 8 | 3 | synth 7 | terykons/dsp/grav_plaits.cpp:75 |
| WAVETABLE | S1-S4 | free | 3 | 1.7 | 8 | 3 | synth 7 | terykons/dsp/grav_plaits.cpp:76 |
| CHORDS | S1-S4 | free | 3 | 1 | 9 | 7 | synth 7 | terykons/dsp/grav_plaits.cpp:77 |
| SPEECH | S1-S4 | gate | 1 | 2 | 8 | 4 | synth 7 | terykons/dsp/grav_plaits.cpp:78 |
| SWARM | S1-S4 | free | 3 | 4.5 | 8 | 3 | synth 7 | terykons/dsp/grav_plaits.cpp:79 |
| NOISE | S1-S4 | free | 2 | 0.72 | 8 | 3 | synth 7 | terykons/dsp/grav_plaits.cpp:80 |
| PARTICLE | S1-S4 | gate | 5 | 3 | 8 | 3 | synth 7 | terykons/dsp/grav_plaits.cpp:81 |
| STRING | S1-S4 | struck, sounds on | 4 | 0.62 | 9 | 6 | synth 7 | terykons/dsp/grav_plaits.cpp:82 |
| MODAL | S1-S4 | struck, sounds on | 4 | 0.16 | 8 | 4 | synth 7 | terykons/dsp/grav_plaits.cpp:73 |
| KICK | S and D | gate, own envelope | 3 | 2.5 | 9, drum 4 | 8 | synth 7, drum 7 | terykons/dsp/grav_plaits.cpp:83 |
| SNARE | S and D | gate, own envelope | 2 | 1.5 | 8, drum 4 | 3 | synth 7, drum 7 | terykons/dsp/grav_plaits.cpp:84 |
| HI-HAT | S and D | gate, own envelope | 2 | 2.2 | 8, drum 4 | 3 | synth 7, drum 10 | terykons/dsp/grav_plaits.cpp:85 |
| VA VCF | S1-S4 | free | 2 | 0.85 | 9 | 5 | synth 7 | terykons/dsp/grav_plaits.cpp:86 |
| PHASE DIST | S1-S4 | free | 3 | 0.73 | 8 | 4 | synth 7 | terykons/dsp/grav_plaits.cpp:87 |
| 6-OP FM 1 | S1-S4 | gate | 4 | 1.8 | 9 (DEEP 18) | 42 of the patch | synth 7 | terykons/dsp/grav_plaits.cpp:89 |
| 6-OP FM 2 | S1-S4 | gate | 4 | 1.8 | 9 (DEEP 18) | 42 of the patch | synth 7 | terykons/dsp/grav_plaits.cpp:90 |
| 6-OP FM 3 | S1-S4 | gate | 4 | 1.8 | 9 (DEEP 18) | 42 of the patch | synth 7 | terykons/dsp/grav_plaits.cpp:91 |
| TERRAIN | S1-S4 | free | 3 | 1.65 | 8 | 4 | synth 7 | terykons/dsp/grav_plaits.cpp:92 |
| STRING MCH | S1-S4 | free | 3 | 3.3 | 10 | 9 | synth 7 | terykons/dsp/grav_plaits.cpp:93 |
| CHIPTUNE | S1-S4 | free | 2 | 1 | 9 | 6 | synth 7 | terykons/dsp/grav_plaits.cpp:94 |
| SYN KICK | D1-D4 | gate, own envelope | 1 | 1.62 | drum 4 | - | drum 7 | terykons/dsp/grav_plaits.cpp:97 |
| SYN SNARE | D1-D4 | gate, own envelope | 2 | 1.84 | drum 4 | - | drum 7 | terykons/dsp/grav_plaits.cpp:98 |
| RING HAT | D1-D4 | gate, own envelope | 3 | 1.21 | drum 4 | - | drum 10 | terykons/dsp/grav_plaits.cpp:99 |

The knobs' names, all pages, the synthesis in words, RAM and the sounds by bank are in `engines.json`.

## What a note does to an engine

Three ways (terykons/dsp/grav_plaits.cpp:50), (terykons/dsp/grav_plaits.cpp:370):

- **Free:** the engine sounds all the time and ENV alone makes the note.
- **Struck, sounds on (MODAL, STRING):** struck as the note begins, excited with a random crackle while it is held, left to ring when it is let go.
- **Gate:** a rising edge and a gate as long as the note: the drums, the 6-OP banks, SPEECH, PARTICLE.

An engine can say that it has shaped the sound itself; then ENV does not touch the level (terykons/dsp/grav_engine.c:828). These do: KICK, SNARE, HI-HAT and the drum tracks' models (terykons/dsp/grav_drums.h:119), SPEECH when it speaks a word (terykons/vendor/plaits/dsp/engine/speech_engine.cc:129), and CHIPTUNE with CLOCK ON (terykons/vendor/plaits/dsp/engine2/chiptune_engine.cc:85). The 6-OP banks do not: their operators' envelopes run and ENV shapes the result (terykons/dsp/grav_plaits.h:74).

## What the OSC knobs do

K1 is Plaits' TIMBRE, K2 MORPH, K3 HARMONICS. They start at 65, 50 and 75 and stay where they are when ALGO changes the engine. AUX is the engine's second output, heard through OUTPUT's AUX MIX, which fades from the first output to it (terykons/dsp/grav_plaits.cpp:421).

### ANALOG

- **K1 SQUARE.** The square wave: up to the middle its pulse goes from 0.5 % to 50 % wide (terykons/vendor/plaits/dsp/engine/virtual_analog_engine.cc:199); above the middle it stays square and is hard-synced to a pitch up to 48 semitones higher (terykons/vendor/plaits/dsp/engine/virtual_analog_engine.cc:203). In the lowest eighth it fades out (terykons/vendor/plaits/dsp/engine/virtual_analog_engine.cc:208).
- **K2 SAW.** The second wave: triangle to saw up to the middle, then a saw with a notch that widens (terykons/vendor/plaits/dsp/engine/virtual_analog_engine.cc:210), and at the very top it nearly disappears (terykons/vendor/plaits/dsp/engine/virtual_analog_engine.cc:220).
- **K3 DETUNE.** The saw's pitch against the square's, pulled towards musical intervals (terykons/vendor/plaits/dsp/engine/virtual_analog_engine.cc:169).
- **AUX.** Two synced waves subtracted from each other, shaped by K2, synced by K1 (terykons/vendor/plaits/dsp/engine/virtual_analog_engine.cc:191).

### WAVESHAPE

- **K1 FOLD.** How hard the wave goes into the wavefolder, less on high notes so that it stays clean (terykons/vendor/plaits/dsp/engine/waveshaping_engine.cc:100).
- **K2 ASYMMETRY.** The slope of the wave before folding, 50 % to 95 % (terykons/vendor/plaits/dsp/engine/waveshaping_engine.cc:76).
- **K3 CURVE.** Glides through the waveshaper's four curves; high notes are pulled to the middle ones (terykons/vendor/plaits/dsp/engine/waveshaping_engine.cc:96).
- **AUX.** A sine that folds with a second curve (AUX FOLD) (terykons/vendor/plaits/dsp/engine/waveshaping_engine.cc:105).

### FM 2-OP

- **K1 INDEX.** The depth of the modulation, by its square; reduced once the modulator is high, so that it stays clean (terykons/vendor/plaits/dsp/engine/fm_engine.cc:93).
- **K2 FEEDBACK.** None in the middle. To the left the carrier bends the modulator's frequency, to the right its phase (terykons/vendor/plaits/dsp/engine/fm_engine.cc:108), (terykons/vendor/plaits/dsp/engine/fm_engine.cc:114).
- **K3 RATIO.** The modulator's pitch against the carrier's, through a table that rests at musical ratios (terykons/vendor/plaits/dsp/engine/fm_engine.cc:74).
- **AUX.** A sine an octave down, modulated a little by the carrier (terykons/vendor/plaits/dsp/engine/fm_engine.cc:124).

### GRAIN

- **K1 FORMANT.** The first formant, from note 24 to note 108 whatever the key (terykons/vendor/plaits/dsp/engine/grain_engine.cc:74).
- **K2 WIDTH.** The shape and width of the grains, less on high notes (terykons/vendor/plaits/dsp/engine/grain_engine.cc:80).
- **K3 RATIO.** The second formant against the first, 24 semitones either way; in the left half the plain tone also comes through (terykons/vendor/plaits/dsp/engine/grain_engine.cc:84), (terykons/vendor/plaits/dsp/engine/grain_engine.cc:76).
- **AUX.** Another kind of formant tone (the Z controls) (terykons/vendor/plaits/dsp/engine/grain_engine.cc:92).

### ADDITIVE

- **K1 PEAK.** Which harmonic is the strongest (terykons/vendor/plaits/dsp/engine/additive_engine.cc:128).
- **K2 SHAPE.** How sharply the others fall away from it: at 0 all sound, at 100 almost one (terykons/vendor/plaits/dsp/engine/additive_engine.cc:130).
- **K3 BUMPS.** How many peaks the spectrum has, by its square (terykons/vendor/plaits/dsp/engine/additive_engine.cc:132).
- **AUX.** The same over eight organ harmonics; the first output has 24 (terykons/vendor/plaits/dsp/engine/additive_engine.cc:150).

### WAVETABLE

- **K1 ROW, K2 COLUMN, K3 BANK.** The place in a grid of 8 by 8 waves by 8 banks (terykons/vendor/plaits/dsp/engine/wavetable_engine.cc:124). The lower half of BANK blends smoothly from wave to wave, the upper half jumps (terykons/vendor/plaits/dsp/engine/wavetable_engine.cc:132).
- **AUX.** The same wave in 32 coarse steps (terykons/vendor/plaits/dsp/engine/wavetable_engine.cc:226).

### CHORDS

- **K1 INVERSION.** The chord's notes turn over upwards, one after the other (terykons/vendor/plaits/dsp/engine/chord_engine.cc:130).
- **K2 WAVE.** Left half: a string and organ sound from divided pulses, its registers changing; from the middle up: a wavetable (terykons/vendor/plaits/dsp/engine/chord_engine.cc:124), (terykons/vendor/plaits/dsp/engine/chord_engine.cc:139).
- **K3 CHORD.** Eleven: octaves, 5, sus4, m, m7, m9, m11, 69, M9, M7, M (terykons/vendor/plaits/dsp/chords/chord_bank.cc:73). The screen shows 0 to 100, not the chord.
- **AUX.** Only the notes that the inversion put there, louder (terykons/vendor/plaits/dsp/engine/chord_engine.cc:177).

STRING MCH and CHIPTUNE take their chords from the same table (terykons/vendor/plaits/dsp/engine2/string_machine_engine.cc:109), (terykons/vendor/plaits/dsp/engine2/chiptune_engine.cc:89).

### SPEECH

- **K1 SPECIES.** The size of the mouth: every formant up or down together.
- **K2 PHONEME.** The vowel or sound; in a bank of words, the word.
- **K3 BANK.** Three ways of speaking one after another: vowels from formant filters, SAM, then LPC (terykons/vendor/plaits/dsp/engine/speech_engine.cc:74), and in the upper part LPC's banks of words (terykons/vendor/plaits/dsp/engine/speech_engine.cc:122). The banks and their words, with the value where each begins, are in `engines.json`. TERYKONS' own four words can be reached only with WORD BANK at 6.
- **AUX.** The voice's source without its formants (terykons/vendor/plaits/dsp/speech/naive_speech_synth.h:57).

### SWARM

- **K1 DENSITY.** How often a grain starts, by pitch: 120 semitones over the knob (terykons/vendor/plaits/dsp/engine/swarm_engine.cc:61).
- **K2 LENGTH.** Low: short grains; high: long ones that overlap into a drone (terykons/vendor/plaits/dsp/engine/swarm_engine.cc:65).
- **K3 RANDOM.** How far the grains' pitches scatter, by its cube: little happens in the lower half (terykons/vendor/plaits/dsp/engine/swarm_engine.cc:63).
- **AUX.** The same swarm of sines; the first output is of saws (terykons/vendor/plaits/dsp/engine/swarm_engine.h:227).

### NOISE

- **K1 CLOCK.** The rate at which the noise takes a new value, from a rumble to white noise (terykons/vendor/plaits/dsp/engine/noise_engine.cc:73).
- **K2 RESONANCE.** From none to a whistle at the note (terykons/vendor/plaits/dsp/engine/noise_engine.cc:75).
- **K3 FILTER.** Low-pass, band-pass, high-pass, without steps (terykons/vendor/plaits/dsp/engine/noise_engine.cc:84).
- **AUX.** Two band-passes, the second 24 semitones either side as K3 turns (terykons/vendor/plaits/dsp/engine/noise_engine.cc:69).

### PARTICLE

- **K1 DENSITY.** Impulses a second, steeply (terykons/vendor/plaits/dsp/engine/particle_engine.cc:60).
- **K2 FILTER.** Left of the middle the impulses blur as in a small reverb (terykons/vendor/plaits/dsp/engine/particle_engine.cc:72), right of it each rings at its pitch (terykons/vendor/plaits/dsp/engine/particle_engine.cc:64).
- **K3 RANDOM.** How far their pitches scatter, up to 48 semitones (terykons/vendor/plaits/dsp/engine/particle_engine.cc:69).
- **AUX.** The bare impulses (terykons/vendor/plaits/dsp/noise/particle.h:78).

### STRING and MODAL

- **K1 EXCITE.** What strikes them: dull and sparse to bright and dense (terykons/vendor/plaits/dsp/physical_modelling/string_voice.cc:80), (terykons/vendor/plaits/dsp/physical_modelling/modal_voice.cc:77). STRING squares the knob, so its lower half is darker than MODAL's (terykons/vendor/plaits/dsp/engine/string_engine.cc:85).
- **K2 DECAY.** How long they ring.
- **K3 MATERIAL.** STRING: near 25 a plain string; below, a curved bridge makes it buzz; above, it stiffens towards a bell (terykons/vendor/plaits/dsp/physical_modelling/string_voice.cc:114). MODAL: from strings to plates and bells, by where the partials lie.
- **AUX.** The exciter alone (terykons/vendor/plaits/dsp/physical_modelling/string_voice.cc:111), (terykons/vendor/plaits/dsp/physical_modelling/modal_voice.cc:101).
- STRING strikes its strings in turn, so a note rings on under the next one (terykons/vendor/plaits/dsp/engine/string_engine.cc:68).

### KICK, SNARE and HI-HAT on a synth track

- **KICK.** K1 TONE brightness, K2 DECAY, K3 PUNCH does three things in turn: 0 to 25 the pitch jumps at the hit, 25 to 50 the body sweeps, 50 to 100 overdrive (terykons/vendor/plaits/dsp/engine/bass_drum_engine.cc:59). AUX is a second, digital kick.
- **SNARE.** K1 TONE the balance of the drum's modes, K2 DECAY, K3 SNAPPY the noise against the drum (terykons/vendor/plaits/dsp/engine/snare_drum_engine.cc:58). AUX is a second model.
- **HI-HAT.** K1 TONE the band and the high-pass, 150 Hz to 9.6 kHz (terykons/vendor/plaits/dsp/drums/hi_hat.h:212), K2 DECAY, K3 NOISE noise against metal, by its square. AUX is a ring-modulated hat.

### VA VCF

- **K1 CUTOFF.** The engine's own low-pass, 24 semitones under the note to 96 over it (terykons/vendor/plaits/dsp/engine2/virtual_analog_vcf_engine.cc:93).
- **K2 WAVE.** A saw up to 25, a square at 50, a narrow pulse at 75, a square again at 100 (terykons/vendor/plaits/dsp/engine2/virtual_analog_vcf_engine.cc:76); below 20 and above 80 a sub-oscillator an octave down comes in (terykons/vendor/plaits/dsp/engine2/virtual_analog_vcf_engine.cc:87).
- **K3 RESONANCE.** Resonant at both ends, none in the middle (terykons/vendor/plaits/dsp/engine2/virtual_analog_vcf_engine.cc:100). To the left of 40 the filter is steep (24 dB), to the right of 65 gentle (12 dB) (terykons/vendor/plaits/dsp/engine2/virtual_analog_vcf_engine.cc:96), and the drive into it rises.
- **AUX.** The high-pass side of the same filter (terykons/vendor/plaits/dsp/engine2/virtual_analog_vcf_engine.cc:139).

This filter is not the FILTER page's: a track on VA VCF has two in a row.

### PHASE DIST

- **K1 AMOUNT.** How far the phase is bent, by its square (terykons/vendor/plaits/dsp/engine2/phase_distortion_engine.cc:69).
- **K2 ASYMMETRY.** The shape of the modulating wave, even to one-sided (terykons/vendor/plaits/dsp/engine2/phase_distortion_engine.cc:68).
- **K3 FREQUENCY.** The modulator's pitch, through FM 2-OP's table of ratios (terykons/vendor/plaits/dsp/engine2/phase_distortion_engine.cc:65).
- **AUX.** The same with a modulator that runs free; the first output's is synced to the note.

### TERRAIN

- **K1 RADIUS.** The size of the path over the terrain: the smaller, the plainer the tone (terykons/vendor/plaits/dsp/engine2/wave_terrain_engine.cc:201).
- **K2 OFFSET.** Where the path lies, side to side; it shrinks towards the edges (terykons/vendor/plaits/dsp/engine2/wave_terrain_engine.cc:209).
- **K3 TERRAIN.** Eight, blended (terykons/vendor/plaits/dsp/engine2/wave_terrain_engine.cc:210).
- **AUX.** The same, bent once more through a sine.

### STRING MCH

- **K1 CHORUS.** Two things at once: the low-pass opens over 120 semitones (terykons/vendor/plaits/dsp/engine2/string_machine_engine.cc:133), and the chorus is least in the middle and full at both ends (terykons/vendor/plaits/dsp/engine2/string_machine_engine.cc:148).
- **K2 WAVE.** The registers of the string organ (terykons/vendor/plaits/dsp/engine2/string_machine_engine.cc:112).
- **K3 CHORD.** As CHORDS.
- **AUX.** The other side of the stereo chorus: AUX MIX at 50 gives both.

### CHIPTUNE

- **K1 ARPEGGIO.** As it comes, the inversion of a chord that sounds whole (terykons/vendor/plaits/dsp/engine2/chiptune_engine.cc:110). With CLOCK ON, the pattern: up, down, up and down, random, each over one, two or four octaves (terykons/vendor/plaits/dsp/engine2/chiptune_engine.cc:92).
- **K2 PULSE.** Up to the middle the width of the pulse, above it hard sync (terykons/vendor/plaits/dsp/oscillator/super_square_oscillator.h:63).
- **K3 CHORD.** As CHORDS.
- **AUX.** A triangle bass an octave under the note (terykons/vendor/plaits/dsp/engine2/chiptune_engine.cc:126).

## The engines' own controls, and AUTO

Up to nine an engine, four to a page, on SHAPE, DETAIL and MIX (terykons/sound/controls.c:11). Each stands at AUTO and then follows K1 to K3 as in Plaits; a value replaces its part of them (terykons/vendor/plaits/dsp/engine/engine.h:65). From AUTO a turn right begins at 51, left at 49; a switch at ON or OFF; a list at its first or its last (terykons/app/params.c:597). None can be locked on a step, reached by a CC, or moved by the LFO or LIVE.

What some of them mean where the name does not say:

- **WAVETABLE, SLEW:** how fast the place in the table follows; 0 holds it (terykons/vendor/plaits/dsp/engine/wavetable_engine.cc:135).
- **CHORDS and STRING MCH, VOICE n:** that note's level (terykons/vendor/plaits/dsp/engine/chord_engine.cc:145), (terykons/vendor/plaits/dsp/engine2/string_machine_engine.cc:127).
- **SPEECH, REPLAY:** ON replays the word's own melody and length (terykons/vendor/plaits/dsp/engine/speech_engine.cc:126) (and see finding 2).
- **SWARM, BURST:** ON gives one burst of grains a note in place of a steady swarm (terykons/vendor/plaits/dsp/engine/swarm_engine.cc:68).
- **VA VCF, POLES:** how much of the filter's second half: 0 is 12 dB, 100 is 24 dB (terykons/vendor/plaits/dsp/engine2/virtual_analog_vcf_engine.cc:98).
- **STRING, NONLINEAR ±:** left the curved bridge, right the stiff string, in place of MATERIAL's part in it (terykons/vendor/plaits/dsp/physical_modelling/string_voice.cc:117).
- **TERRAIN, ROTATE and ASPECT:** the path turned, and flattened (terykons/vendor/plaits/dsp/engine2/wave_terrain_engine.cc:216).
- **CHIPTUNE, ENVELOPE ±:** the engine's own decay, shorter the further from the middle; to the right the bass falls with it (terykons/vendor/plaits/dsp/engine2/chiptune_engine.cc:133). **BASS TUNE** shows ±50 and moves ±24 semitones (terykons/vendor/plaits/dsp/engine2/chiptune_engine.cc:126).

ALGO keeps the own controls of the two engines left last, for each track, until power-off (terykons/app/knobs.c:163).

## The drums on D1 to D4

Six models, in ALGO's order KICK, SYN KICK, SNARE, SYN SNARE, HI-HAT, RING HAT: Plaits' two of each kind, taken apart into knobs (terykons/dsp/grav_drums.h:98), (terykons/dsp/grav_drums.h:127), (terykons/dsp/grav_drums.h:156).

| Page | K1 | K2 | K3 | K4 |
| --- | --- | --- | --- | --- |
| DRUM | TUNE ±25 semitones | DECAY | TONE | LEVEL |
| SHAPE, kicks | PUNCH | SWEEP | DRIVE | LEVEL |
| SHAPE, snares | SNAPPY | DRIVE | LEVEL (DRIVE OUT from 1.7) | LEVEL |
| SHAPE, hats | NOISE | DRIVE | LEVEL (DRIVE OUT from 1.7) | LEVEL |
| CLICK | CLICK | COLOR 400 Hz to 10 kHz | BODY (snares), CLEAN (HI-HAT), none (kicks, RING HAT) | LEVEL |
| OUTPUT | LEVEL | ACCENT | HOLD | CLICK |

That is 11 knobs, or 12 with BODY or CLEAN. SHAPE's K3 and OUTPUT's LEVEL (which is K4 on the other pages) are two: the first comes right after the drum's DRIVE (terykons/dsp/grav_drums.h:51), the second is the sound's (terykons/dsp/grav_plaits.cpp:403).

- **CLICK** is a noise burst that falls to a third in 3 ms through a band-pass at COLOR, the same on every hit; its level goes by the square (terykons/dsp/grav_drums.h:64). It comes before a snare's or a hat's DRIVE and after a kick's.
- **HOLD** keeps the drum sounding while the note is held (terykons/dsp/grav_plaits.cpp:396). **ACCENT** is how much of the velocity reaches the hit (terykons/dsp/grav_plaits.cpp:395).
- **SHAPE is remembered for each of the six models**, for each track, until power-off (terykons/app/state.c:247). A model not used yet starts at 75, 75, 0 (kicks) or 75, 0, 100 (terykons/app/knobs.c:202), which is not what the kit of a new FM-1 has (D1: 100, 60, 0; D2 to D4: 50, 0, 100).

## Six-operator FM

**6-OP FM 1, 2 and 3 are one engine with three banks of 32 patches** (terykons/dsp/grav_plaits.cpp:89). Their pages and controls are the same (compared in the dump).

**The engine's knobs.** K1 BRIGHTNESS raises or lowers all modulators together, none of the carriers (terykons/vendor/plaits/dsp/fm/voice.h:219). K2 ENVELOPE makes every operator's attack and decay faster (left) or slower (right), up to 16 times either way (terykons/vendor/plaits/dsp/fm/voice.h:165), (terykons/vendor/plaits/dsp/fm/envelope.h:143); the release is quickest near 30 and longer towards both ends (terykons/vendor/plaits/dsp/fm/voice.h:167). K3 PATCH picks one of the bank's 32, by name; all 32 can be reached (terykons/vendor/plaits/dsp/engine2/six_op_engine.cc:135). Turning PATCH drops every edit of the operators (terykons/app/knobs.c:124).

**QUICK and DEEP.** QUICK has 9 pages: OSC, ROUTING, OP n OSC, FILTER, FLT MOD, CHARACTER, SUB, UNISON, OUTPUT. DEEP has 18: nine more between OP n OSC and FILTER, FM LFO, FM DEPTH, PITCH RATE, PITCH LEVEL, OP n TUNE, OP n RATES, OP n LEVELS, OP n KEYS, OP n CURVES. EDIT held and K4 turned right is DEEP, left QUICK, for the selected track, until power-off (terykons/app/knobs.c:275). On OP n OSC K4 picks the operator the OP pages show; it changes nothing in the sound.

**ALGORITHM is not the ALGO knob.** ALGO on the panel picks the engine. The FM algorithm is K1 on ROUTING, 1 to 32, and by hand every one can be reached (measured: 1 to 32 and no further). The factory patches use 29 of them: none has 13, 20 or 32.

**An operator:** LEVEL 0 to 99; COARSE 0 to 31, 0 being a ratio of 0.5; FINE 0 to 99, a hundredth each; DETUNE ±7; MODE RATIO or FIXED (terykons/vendor/plaits/dsp/fm/dx_units.h:190). In FIXED COARSE gives the decade (1, 10, 100, 1000 Hz, and round again) and FINE the place in it. Then an envelope of four rates and four levels, the keyboard's scaling (BREAKPOINT, two depths, two curves, RATE SCALE), VEL SENSE, AM SENSE and ENABLE. FEEDBACK 0 to 7 is the patch's. Bytes and limits: (terykons/sound/controls.c:43), (terykons/sound/controls.c:50).

**Notes.** Each voice of the FM-1 holds two of the engine's voices and strikes them in turn, so the old note's tail rings under the new one (terykons/vendor/plaits/dsp/engine2/six_op_engine.cc:172). Velocity and the keyboard's scaling are read when the note begins (terykons/vendor/plaits/dsp/fm/voice.h:189); an edited knob reaches a held note (terykons/vendor/plaits/dsp/engine2/six_op_engine.cc:166). The sum goes through a soft clip (terykons/vendor/plaits/dsp/engine2/six_op_engine.cc:215). ENV then shapes the level: it can shorten a patch, not lengthen it.

**The first edit** copies the factory patch into the track's sound (156 bytes (terykons/sound/controls.h:4)) and the patch reads CUSTOM; a user sound keeps the whole of it.

### The algorithms

Read from the opcodes (terykons/vendor/plaits/dsp/fm/algorithms.cc:111) by running them. `6>5` means that operator 6 modulates 5; `(6>5+4)>3` that 5 (with 6 over it) and 4 both modulate 3. Checked by hand against the table for 1, 5, 7, 22 and 32: the same.

| No. | Stacks, each ending in a carrier | Carriers | Feedback | Factory patches |
| --- | --- | --- | --- | --- |
| 1 | 2>1, 6>5>4>3 | 2 | OP6 | 3 |
| 2 | 2>1, 6>5>4>3 | 2 | OP2 | 8 |
| 3 | 3>2>1, 6>5>4 | 2 | OP6 | 10 |
| 4 | 3>2>1, 6>5>4 | 2 | OP4 into OP6 | 3 |
| 5 | 2>1, 4>3, 6>5 | 3 | OP6 | 12 |
| 6 | 2>1, 4>3, 6>5 | 3 | OP5 into OP6 | 6 |
| 7 | 2>1, (6>5+4)>3 | 2 | OP6 | 6 |
| 8 | 2>1, (6>5+4)>3 | 2 | OP4 | 4 |
| 9 | 2>1, (6>5+4)>3 | 2 | OP2 | 4 |
| 10 | 3>2>1, (6+5)>4 | 2 | OP3 | 1 |
| 11 | 3>2>1, (6+5)>4 | 2 | OP6 | 2 |
| 12 | 2>1, (6+5+4)>3 | 2 | OP2 | 2 |
| 13 | 2>1, (6+5+4)>3 | 2 | OP6 | 0 |
| 14 | 2>1, (6+5)>4>3 | 2 | OP6 | 1 |
| 15 | 2>1, (6+5)>4>3 | 2 | OP2 | 2 |
| 16 | (6>5+4>3+2)>1 | 1 | OP6 | 7 |
| 17 | (6>5+4>3+2)>1 | 1 | OP2 | 4 |
| 18 | (6>5>4+3+2)>1 | 1 | OP3 | 2 |
| 19 | 3>2>1, 6>4, 6>5 | 3 | OP6 | 1 |
| 20 | 3>1, 3>2, (6+5)>4 | 3 | OP3 | 0 |
| 21 | 3>1, 3>2, 6>4, 6>5 | 4 | OP3 | 1 |
| 22 | 2>1, 6>3, 6>4, 6>5 | 4 | OP6 | 2 |
| 23 | 1, 3>2, 6>4, 6>5 | 4 | OP6 | 2 |
| 24 | 1, 2, 6>3, 6>4, 6>5 | 5 | OP6 | 1 |
| 25 | 1, 2, 3, 6>4, 6>5 | 5 | OP6 | 2 |
| 26 | 1, 3>2, (6+5)>4 | 3 | OP6 | 1 |
| 27 | 1, 3>2, (6+5)>4 | 3 | OP3 | 1 |
| 28 | 2>1, 5>4>3, 6 | 3 | OP5 | 4 |
| 29 | 1, 2, 4>3, 6>5 | 4 | OP6 | 2 |
| 30 | 1, 2, 5>4>3, 6 | 4 | OP5 | 1 |
| 31 | 1, 2, 3, 4, 6>5 | 5 | OP6 | 1 |
| 32 | 1, 2, 3, 4, 5, 6 | 6 | OP6 | 0 |

Feedback is an operator into itself in all but 4 and 6, where it goes round a stack. That is as on the DX7.

## The synth filter

One for each voice, after SUB and DRIVE and before ENV (terykons/dsp/grav_engine.c:314). CUTOFF 0 to 100 covers notes 15 to 135, 19 Hz to 19.9 kHz; RESONANCE is Q 0.5 to 32 (terykons/app/render.c:503). With TYPE LP, CUTOFF at 100, no ENV AMT, KEY TRACK or VEL and no LFO on it the filter does not run at all (terykons/app/render.c:499).

| TYPE | What it is |
| --- | --- |
| LP, BP, HP | A state-variable filter, 12 dB an octave; a soft knee on resonant peaks, not on BP (terykons/dsp/grav_engine.c:352) |
| LADDER | Four stages in a ring, 24 dB an octave, with a saturating input; most of the bass that the resonance takes is given back (terykons/dsp/grav_engine.c:232) |
| ACID | The same ring heard after its third stage, 18 dB; it resonates and saturates sooner and gives back less bass (terykons/dsp/grav_engine.c:233) |
| DIRTY | The 12 dB low-pass with its input and its ring clipped: more resonance, more growl, the same level (terykons/dsp/grav_engine.c:279) |

The drum tracks have only the mixer's FILTER.

## CHARACTER, SUB, UNISON

- **DRIVE** 0 to 100, by its square: up to 8 times into the curve with WARM and TUBE, 6 with TAPE, 16 with DIRTY (terykons/dsp/grav_engine.c:534). WARM is an even soft clip, TUBE the same off centre (even harmonics), TAPE rounds the highs off from 18 to 8 kHz as it is driven (terykons/dsp/grav_engine.c:554), DIRTY a hard clip. The loudness is held (terykons/dsp/grav_engine.c:499), and the curve runs at twice the rate.
- **DRIFT:** at 100 each voice wanders up to 6 cents, and up to 3 more drawn at each note; timbre ±2 of 100, cutoff ±1.5 semitones; a new goal every 0.25 to 0.75 s (terykons/dsp/grav_engine.c:366).
- **SUB:** a sine, triangle or square one or two octaves down, added before DRIVE; LEVEL by its square (terykons/dsp/grav_engine.c:585).
- **UNISON:** OFF, 2, 3 or 4 of the track's own voices a note. DETUNE by its square, the outer voices up to 50 cents away (terykons/app/render.c:532); turned on with DETUNE at 0, it sets DETUNE to 40 (terykons/app/knobs.c:126). More than the track has VOICES cannot sound: the FM-1 says how many there are (terykons/app/knobs.c:134).

CHARACTER, SUB, UNISON and OUTPUT cannot be locked on a step. A step can still have a whole sound of its own, with its own CHARACTER.

## What modulates what

| Source | Reaches | How far |
| --- | --- | --- |
| LFO, one a synth track, a sine | TIMBRE or MORPH (K1 or K2 of OSC) | ±50 of 100 at DEPTH 100 (terykons/app/render.c:428) |
| | PITCH | ±2 semitones (terykons/app/render.c:439) |
| | CUTOFF | ±4 octaves (terykons/app/render.c:507) |
| ENV, through ENV AMT | CUTOFF | ±8 octaves (terykons/app/render.c:509) |
| The key, through KEY TRACK | CUTOFF | an octave for an octave at 100, from C4 (terykons/dsp/grav_engine.c:316) |
| Velocity, through VEL | CUTOFF | up to 4 octaves (terykons/app/render.c:511) |
| Pressure, of the keys or MIDI | CUTOFF, only while the filter runs | up to 2 octaves up (terykons/app/render.c:508) |
| Pitch bend | the pitch of every track, drums too | ±2 semitones (terykons/app/midi.c:53) |
| LIVE's macros | 64 targets | set in MAP; the list is in `params.json` |

K3 (HARMONICS) has no LFO and no LIVE target; it can be locked and has CC 18. The drum tracks have no LFO.

## Factory sounds

Seven for each engine, four originals and one each of Club, Warm and Industrial; HI-HAT and RING HAT on a drum track have ten, with an open hat in each bank. By kind: DRUM 69 (21 of them on synth tracks), KEYS 31, FX 28, PAD 28, LEAD 21, PLUCK 14, SYNTH 14, BASS 11. Banks: Factory 120, Club 32, Warm 32, Industrial 32.

The originals change K1 to K3 only (nine also have a faster ATTACK, and SHAKHTARSK an envelope of its own). The banks' 72 synth sounds bring much more: all have an ENV of their own, 63 their filter's settings, 33 one of the filter models, 31 their own LFO settings.

## Checks in the simulator

- `dump_data.py --host` turned 21 knobs of 21 pages in the simulator built from the release, by hand as a player would, and compared what `listen` says with `params.json`: range and default the same for all 21 (ENV ATTACK, ENV 2 CURVE, LFO DEST, HALL TIME, QUALITY, ECHO TIME, GLUE RELEASE, EQ LOW, PAN, THRESH, TEMPO, ARP RATE, METRONOME, SHOW, WAVESHAPE FOLD, CUTOFF, CHARACTER TYPE, SUB OCTAVE, OUTPUT TUNE, a drum's COLOR, ALGORITHM).
- The number of EDIT pages was counted for every engine by tapping until OSC came back.
- Each factory sound of CHIPTUNE and SPEECH was played: all end after the key is let go.
- Findings 1 to 3 above were played out with scripts.

## Where MANUAL.md disagrees

About engines, their parameters and the factory sounds, in the manual of 1.6.1 (commit 21cec54). The manual is being rewritten: find a place by its words, not its number. The Ukrainian manual (UK) was looked at only in the lines given; it says the same. What concerns the signal path, the effects, the mixer, MIDI and TUNE's range (line 627) is in `signal-vs-manual.md`.

### Wrong

| EN | UK | The manual says | The code does |
| --- | --- | --- | --- |
| 7, 1111 | 7, 1130 | The drums have six knobs each. | 11, or 12 with BODY or CLEAN: DRUM 3, SHAPE 3, CLICK 2 or 3, OUTPUT 3 (`engines.json`, `drum_pages`). |
| 515 | 523 | A factory preset brings the filter open. | True of the four originals. 63 of the 72 Club, Warm and Industrial synth sounds set it. Line 1691 says so itself. |
| 672, 673 | 682 | A factory preset brings the LFO at RATE 50, DEPTH 0. | 31 of those 72 have their own. |
| 714 | 724 | A factory preset brings ENV as it starts. | All 72 have their own, and nine of the 96 originals too. |
| 650, 651 | 660 | A factory preset has no CLICK, COLOR, BODY or CLEAN. | True of the originals. All 24 drum sounds of the banks have a CLICK; the snares' have BODY and HI-HAT's CLEAN. |
| 648 | 658 | A hi-hat's TONE moves its band from 150 Hz to 10.8 kHz. | To 9.6 kHz: 150 Hz and six octaves (terykons/vendor/plaits/dsp/drums/hi_hat.h:212). The 2.7 kHz at 70 is right. |
| 178, 179 | 178, 179 | Knobs that start from the middle: DENSITY, PITCH, TUNE. | There is no PITCH knob, and no DENSITY starts from the middle. TUNE, ENV AMT and the ± controls do (terykons/app/params.c:221), and PAN, the mixer's FILTER, EQ's bands and MICRO. |
| 385 | 392 | Where a knob picks one of a list, the screen shows what it picks, not a number. | True of PATCH, SPEECH and the lists. CHORD (three engines), WAVETABLE's BANK, TERRAIN and the RATIOs show 0 to 100. |
| 1520 to 1522 | 1545 to 1547 | 6-OP FM's MORPH stretches envelopes and modulation. | Only the envelopes' times (terykons/vendor/plaits/dsp/fm/voice.h:165). (Plaits also scrubs the modulation, with nothing in its trigger input; Terykons always has a gate there.) |
| 727, 728 | 738 | Engines with an envelope of their own: KICK, SNARE, HI-HAT and SPEECH while it speaks. | CHIPTUNE with CLOCK ON too (finding 1). |

### True in part, or left out

| EN | UK | The manual says | The code does |
| --- | --- | --- | --- |
| 401 | 409 | Turn it left past its lowest value to restore AUTO. | Right, but the next detent leaves AUTO again, at 49 (finding 3). Say: stop when it reads AUTO. |
| 493 | 501 | CUTOFF 20 Hz to 19.9 kHz. | The screen shows 19 at the bottom. |
| 1484 to 1487 | 1508 | ALGO remembers two engines a track; one not kept comes fresh. | For the drums SHAPE is kept for all six models (terykons/app/state.c:247), and a new model's SHAPE is not the kit's. |
| 1525 | 1550 | CHIPTUNE's TIMBRE: arpeggio, or the chord's inversion. | The inversion, until CLOCK is ON; then a note of the arpeggio for each note struck, in no tempo. |
| 1508 | 1533 | CHORDS' HARMONICS: chord type. | Eleven chords, named nowhere in the manual (listed above). |
| 1692 | 1717 | Club: a little WARM or TUBE drive on the basses, leads and synths. | TUBE on all of those (and on SPEECH and KICK); WARM only on NOISE and SNARE. |
| 1694 | 1718 | Warm: LADDER almost everywhere. | On 15 of its 24 synth sounds. |

Checked and right: the engines' order and number, the table of extra controls (406 to 428), the 151 controls of six-operator FM and the table of its pages, the K4 shortcuts, the splash's bars, ENV's, LFO's and FLT MOD's ranges, seven sounds an engine and ten for the hats, 145 place names, the four originals without CHARACTER, the CC table.

## Not confirmed

- Nothing was tried on an FM-1. The costs are the firmware's own guide from the simulator, and the RAM figures are the simulator's (8-byte pointers).
- What the knobs do to the sound was read from the code, not judged by ear, and no spectra were measured.
- Whether the note that never ends (1 and 2) is also cut by the overload protection or the settings' autosave was not looked into. While it sounds, the FM-1 is not quiet.
- The Ukrainian manual was not read as a whole against the code.
